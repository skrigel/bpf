#include "interpreter/switch_interpreter.hpp"
#include "interpreter/common.hpp"

#include <cstdint>
#include <format>

using interp::fail;
using interp::access_size;

std::uint64_t SwitchInterpreter::run(const Runner& runner, std::uint8_t* data) {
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
                const std::size_t size   = 1;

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
