#include "interpreter.hpp"
#include "runtime/runtime.hpp"
#include "isa/instructions.hpp"
#include <format>
#include <cstdint>
#include <stdexcept>
#include <string>


namespace {
    [[noreturn]] void fail(std::size_t pc, const std::string& msg) {
        throw std::invalid_argument(std::format("pc {}: {}", pc, msg));
    }

    void check_reg(std::size_t pc, std::uint8_t reg) {
        if (reg >= num_regs) fail(pc, std::format("register r{} out of range", reg));
    }

    // r10 is the read-only frame pointer
    void check_writable(std::size_t pc, std::uint8_t reg) {
        check_reg(pc, reg);
        if (reg == frame_reg) fail(pc, "write to read-only r10");
    }

    // eBPF jump target is relative to the next instruction; may be negative
    void check_jump(std::size_t pc, std::int16_t offset, std::size_t n) {
        const auto target = static_cast<std::int64_t>(pc) + 1 + offset;
        if (target < 0 || target >= static_cast<std::int64_t>(n))
            fail(pc, std::format("jump target {} outside program", target));
    }

    // load/store width in bytes, from the opcode's size bits
    constexpr std::size_t access_size(std::uint8_t opcode) {
        constexpr std::size_t sizes[] = {4, 2, 1, 8};   // indexed by Size: W, H, B, DW
        return sizes[(opcode >> 3) & 0x3];
    }
}


Runner Interpreter::prepare(const Program& prog, std::size_t data_length) {
    const std::size_t n = prog.size();

    // Check that the last instruction is an exit
    if (n == 0) fail(0, "empty program");
    if (static_cast<Opcode>(prog[n - 1].opcode) != Opcode::EXIT)
        fail(n - 1, "last instruction is not EXIT");

    for (std::size_t i = 0; i < n; i++) {
        const Instruction& ins = prog[i];
        switch (static_cast<Opcode>(ins.opcode)) {
            case Opcode::ADD64_IMM:
            case Opcode::MOV64_IMM:
                check_writable(i, ins.dst_reg());
                break;

            case Opcode::ADD64_REG:
            case Opcode::MOV64_REG:
                check_writable(i, ins.dst_reg());
                check_reg(i, ins.src_reg());
                break;

            case Opcode::LDXB:
                check_writable(i, ins.dst_reg());
                check_reg(i, ins.src_reg());
                break;

            case Opcode::LDDW:
                // 16-byte instruction
                // carries the high 32 bits
                check_writable(i, ins.dst_reg());
                if (i + 1 >= n || prog[i + 1].opcode != 0)
                    fail(i, "LDDW missing second slot");
                i++;  
                break;

            case Opcode::JA:
                check_jump(i, ins.offset, n);
                break;

            case Opcode::JEQ_IMM:
                check_reg(i, ins.dst_reg());
                check_jump(i, ins.offset, n);
                break;

            case Opcode::EXIT:
                break;

            default:
                fail(i, std::format("unknown opcode 0x{:02x}", ins.opcode));
        }
    }

    return Runner{prog, data_length};
}


std::uint64_t Interpreter::run(const Runner& runner, std::uint8_t* data) {
    ExecutionState state{};
    auto& regs = state.regs;
    const auto& instrs = runner.program;

    regs[1] = reinterpret_cast<std::uint64_t>(data);  // r1 = ctx
    // frame pointer - points to the top (highest address) of the stack
    regs[frame_reg] = reinterpret_cast<std::uint64_t>(state.stack.data() + state.stack.size());
    std::size_t pc = 0;

    while (true) {
        if (pc >= instrs.size()) fail(pc, "pc out of range");

        const Instruction& instr = instrs[pc++];
#ifdef BPF_OPCODE_STATS
        opcode_counts[instr.opcode]++;
#endif
        const auto dst = instr.dst_reg();
        const auto src = instr.src_reg();
        const auto imm = static_cast<std::uint64_t>(static_cast<std::int64_t>(instr.imm)); // sign extend

        switch (static_cast<Opcode>(instr.opcode)) {
            case Opcode::ADD64_IMM: regs[dst] += imm;       break;
            case Opcode::ADD64_REG: regs[dst] += regs[src]; break;
            case Opcode::MOV64_IMM: regs[dst]  = imm;       break;
            case Opcode::MOV64_REG: regs[dst]  = regs[src]; break;

            case Opcode::LDXB: {
                const std::uint64_t addr = regs[src] + instr.offset;
                const std::uint64_t k    = addr - reinterpret_cast<std::uint64_t>(data); 
                const std::size_t size   = access_size(instr.opcode);

                // addr below data wraps k to large val
                if (k + size > runner.data_length || k + size < k)
                    fail(pc - 1, "out of bounds load");
                regs[dst] = *reinterpret_cast<const std::uint8_t*>(addr);
                break;
            }

            case Opcode::JA: pc += instr.offset; break;
            case Opcode::JEQ_IMM:
                if (regs[dst] == imm) pc += instr.offset;
                break;

            case Opcode::EXIT: return regs[0];

            // TODO: LDDW
            default:
                fail(pc - 1, std::format("unknown opcode 0x{:02x}", instr.opcode));
        }
    }
}
