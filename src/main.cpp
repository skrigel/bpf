#include <algorithm>
#include <array>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <numeric>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "bench/bench.hpp"
#include "interpreter/interpreter.hpp"
#include "interpreter/switch_interpreter.hpp"
#include "loader/loader.hpp"

namespace fs = std::filesystem;

namespace {
    constexpr std::size_t ctx_len = 5000;  // largest ctx any program in programs/ reads

    using Ctx = std::array<std::uint8_t, ctx_len>;

    [[noreturn]] void usage() {
        throw std::invalid_argument(
            "usage: ebpf-vm bench [--engine switch|jumptable] [--sets K] [--iters N] [--out FILE.csv]\n"
            "                     (--all | NAME | PROG.bin)...\n"
            "       ebpf-vm stats (--all | NAME | PROG.bin)...   (needs a make STATS=1 build)");
    }

    // "--all" -> every programs/*.bin; bare "sum" -> programs/sum.bin; explicit paths pass through
    void add_program(std::vector<fs::path>& progs, const std::string& a) {
        if (a == "--all") {
            for (const auto& e : fs::directory_iterator("programs"))
                if (e.path().extension() == ".bin") progs.push_back(e.path());
        } else {
            progs.push_back(fs::path(a).has_extension() ? fs::path(a) : fs::path("programs") / (a + ".bin"));
        }
    }

    // same deterministic input for every program and every mode, so results are comparable
    Ctx make_ctx() {
        Ctx data;
        for (std::size_t i = 0; i < data.size(); i++) data[i] = static_cast<std::uint8_t>(i * 7);
        return data;
    }

    std::unique_ptr<runtime::Executor> make_engine(const std::string& name) {
        if (name == "jumptable") return std::make_unique<Interpreter>();
        if (name == "switch")    return std::make_unique<SwitchInterpreter>();
        throw std::invalid_argument("unknown engine '" + name + "' (expected switch|jumptable)");
    }

    int cmd_bench(std::span<char*> args) {
        bench::Config cfg;
        std::string engine = "jumptable";
        fs::path out;  // default depends on engine, so runs of different engines don't overwrite each other
        std::vector<fs::path> progs;

        for (std::size_t i = 0; i < args.size(); i++) {
            const std::string a = args[i];
            auto value = [&]() -> std::string { if (++i >= args.size()) usage(); return args[i]; };

            if      (a == "--engine") engine   = value();
            else if (a == "--sets")  cfg.sets  = std::stoul(value());
            else if (a == "--iters") cfg.iters = std::stoul(value());
            else if (a == "--out")   out       = value();
            else if (a == "--all" || !a.starts_with("--")) add_program(progs, a);
            else usage();
        }
        if (progs.empty()) usage();
        std::sort(progs.begin(), progs.end());

        const auto vm = make_engine(engine);
        if (out.empty()) out = "bench/results-" + engine + ".csv";
        if (out.has_parent_path()) fs::create_directories(out.parent_path());
        std::ofstream csv(out);
        if (!csv) throw std::runtime_error("cannot open " + out.string());
        csv << "program,engine,set,iters,ns_per_run\n";

        auto data = make_ctx();
        std::cerr << "[bench] engine: " << engine << "\n";
        std::cout << std::format("{:<12}{:>10}{:>12}{:>12}{:>12}{:>12}\n",
                                 "program", "iters/set", "mean ns", "median ns", "stddev ns", "min ns");
        for (const auto& p : progs) {
            const auto name = p.stem().string();
            try {
                const auto runner = vm->prepare(loader::load_program(p.string()), ctx_len);
                std::cerr << std::format("[bench] {}: {} sets...\n", name, cfg.sets);
                const auto s = bench::run(*vm, runner, data.data(), cfg, name, engine, csv);
                std::cout << std::format("{:<12}{:>10}{:>12.1f}{:>12.1f}{:>12.1f}{:>12.1f}\n",
                                         name, s.iters, s.mean, s.median, s.stddev, s.min);
            } catch (const std::exception& e) {
                // unsupported opcodes are expected while the interpreter is incomplete
                std::cerr << std::format("[bench] skip {}: {}\n", name, e.what());
            }
        }
        std::cerr << "[bench] per-set results written to " << out << "\n";
        return 0;
    }

#ifdef BPF_OPCODE_STATS
    void print_histogram(const std::string& name, std::uint64_t ret,
                         const std::array<std::uint64_t, 256>& counts) {
        const auto total = std::accumulate(counts.begin(), counts.end(), std::uint64_t{0});
        std::vector<std::size_t> ops;
        for (std::size_t op = 0; op < counts.size(); op++) if (counts[op]) ops.push_back(op);
        std::sort(ops.begin(), ops.end(), [&](auto a, auto b) { return counts[a] > counts[b]; });

        std::cout << std::format("{}: returned {}, {} instructions executed\n", name, ret, total);
        for (const auto op : ops)
            std::cout << std::format("  {:<10} 0x{:02x} {:>10} {:>7.1f}%\n",
                                     isa::opcode_name(static_cast<std::uint8_t>(op)), op, counts[op],
                                     100.0 * static_cast<double>(counts[op]) / static_cast<double>(total));
    }
#endif

    // one run per program; counts are deterministic so repeating would add nothing
    int cmd_stats(std::span<char*> args) {
#ifndef BPF_OPCODE_STATS
        (void)args;
        throw std::runtime_error("stats needs the counting build: run `make stats PROG=...`");
#else
        std::vector<fs::path> progs;
        for (const std::string a : args) {
            if (a.starts_with("--") && a != "--all") usage();
            add_program(progs, a);
        }
        if (progs.empty()) usage();
        std::sort(progs.begin(), progs.end());

        auto data = make_ctx();
        for (const auto& p : progs) {
            const auto name = p.stem().string();
            try {
                Interpreter vm;  // fresh counters per program
                const auto ret = vm.run(vm.prepare(loader::load_program(p.string()), ctx_len), data.data());
                print_histogram(name, ret, vm.opcode_counts);
            } catch (const std::exception& e) {
                std::cerr << std::format("[stats] skip {}: {}\n", name, e.what());
            }
        }
        return 0;
#endif
    }
}

int main(int argc, char** argv) {
    try {
        const std::span<char*> args(argv + 1, static_cast<std::size_t>(argc - 1));
        if (args.empty()) usage();
        const std::string cmd = args[0];
        if (cmd == "bench") return cmd_bench(args.subspan(1));
        if (cmd == "stats") return cmd_stats(args.subspan(1));
        usage();
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
}
