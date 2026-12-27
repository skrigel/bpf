#include "bench/bench.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>
#include <ostream>
#include <stdexcept>
#include <vector>

namespace bench {

    namespace {
        volatile std::uint64_t sink;  // stops -O2 from discarding run() as dead code

        // average ns per run over `iters` back-to-back runs
        double time_set(runtime::Executor& ex, const runtime::Runner& runner, std::uint8_t* data,
                        std::size_t iters) {
            const auto start = std::chrono::steady_clock::now();
            for (std::size_t i = 0; i < iters; i++) sink = ex.run(runner, data);
            const std::chrono::duration<double, std::nano> elapsed = std::chrono::steady_clock::now() - start;
            return elapsed.count() / static_cast<double>(iters);
        }

        // doubles iters until one set lasts min_set_ns; also serves as warmup (caches, branch predictor)
        std::size_t calibrate(runtime::Executor& ex, const runtime::Runner& runner, std::uint8_t* data,
                              double min_set_ns) {
            std::size_t iters = 1;
            while (time_set(ex, runner, data, iters) * static_cast<double>(iters) < min_set_ns) iters *= 2;
            return iters;
        }
    }

    Stats run(runtime::Executor& ex, const runtime::Runner& runner, std::uint8_t* data,
              const Config& cfg, const std::string& name, std::ostream& csv) {
        if (cfg.sets == 0) throw std::invalid_argument("bench: sets must be >= 1");

        const std::size_t iters = cfg.iters ? cfg.iters : calibrate(ex, runner, data, cfg.min_set_ns);

        std::vector<double> ns(cfg.sets);
        for (std::size_t s = 0; s < cfg.sets; s++) {
            ns[s] = time_set(ex, runner, data, iters);
            csv << name << ',' << s << ',' << iters << ',' << ns[s] << '\n';
        }

        std::sort(ns.begin(), ns.end());
        const auto n    = static_cast<double>(ns.size());
        const double mean = std::accumulate(ns.begin(), ns.end(), 0.0) / n;
        const double var  = std::accumulate(ns.begin(), ns.end(), 0.0,
                                [&](double acc, double x) { return acc + (x - mean) * (x - mean); });
        const std::size_t mid = ns.size() / 2;
        const double median = ns.size() % 2 ? ns[mid] : (ns[mid - 1] + ns[mid]) / 2;

        return Stats{iters, mean, median, ns.size() > 1 ? std::sqrt(var / (n - 1)) : 0.0, ns.front()};
    }

}
