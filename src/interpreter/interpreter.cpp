#include "interpreter.hpp"
#include "interpreter/common.hpp"
#include "runtime/runtime.hpp"
#include "isa/instructions.hpp"
#include <format>
#include <cstdint>
#include <stdexcept>
#include <string>


namespace {
    using interp::fail;
    using interp::access_size;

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

    // sparse opcode byte -> dense handler index; also where prepare() rejects opcodes run() can't execute
    Op to_op(std::size_t pc, std::uint8_t opcode) {
        switch (static_cast<Opcode>(opcode)) {
            case Opcode::ADD64_IMM: return Op::ADD64_IMM;
            case Opcode::ADD64_REG: return Op::ADD64_REG;
            case Opcode::MOV64_IMM: return Op::MOV64_IMM;
            case Opcode::MOV64_REG: return Op::MOV64_REG;
            case Opcode::LDXB:      return Op::LDXB;
            case Opcode::JA:        return Op::JA;
            case Opcode::JEQ_IMM:   return Op::JEQ_IMM;
            case Opcode::EXIT:      return Op::EXIT;
            case Opcode::LDDW:      fail(pc, "LDDW not implemented in run() yet");
        }
        fail(pc, std::format("unknown opcode 0x{:02x}", opcode));
    }

    using Regs = decltype(ExecutionState::regs);

    // inline functions for profiling per instruction
    [[gnu::always_inline]] inline std::uint64_t imm64(const Instruction& in) {
        return static_cast<std::uint64_t>(static_cast<std::int64_t>(in.imm));  // sign extend
    }

    [[gnu::always_inline]] inline void exec_add64_imm(Regs& r, const Instruction& in) { r[in.dst_reg()] += imm64(in); }
    [[gnu::always_inline]] inline void exec_add64_reg(Regs& r, const Instruction& in) { r[in.dst_reg()] += r[in.src_reg()]; }
    [[gnu::always_inline]] inline void exec_mov64_imm(Regs& r, const Instruction& in) { r[in.dst_reg()]  = imm64(in); }
    [[gnu::always_inline]] inline void exec_mov64_reg(Regs& r, const Instruction& in) { r[in.dst_reg()]  = r[in.src_reg()]; }

    // pc is the index of this instruction, for the error message
    [[gnu::always_inline]] inline void exec_ldxb(Regs& r, const Instruction& in, const std::uint8_t* data,
                                                 std::size_t data_length, std::size_t pc) {
        const std::uint64_t addr = r[in.src_reg()] + in.offset;
        const std::uint64_t k    = addr - reinterpret_cast<std::uint64_t>(data);
        const std::size_t size   = access_size(in.opcode);

        if (k + size > data_length || k + size < k) fail(pc, "out of bounds load");
        r[in.dst_reg()] = *reinterpret_cast<const std::uint8_t*>(addr);
    }

    [[gnu::always_inline]] inline void exec_ja(std::size_t& pc, const Instruction& in) { pc += in.offset; }
    [[gnu::always_inline]] inline void exec_jeq_imm(const Regs& r, std::size_t& pc, const Instruction& in) {
        if (r[in.dst_reg()] == imm64(in)) pc += in.offset;
    }
}


Runner Interpreter::prepare(const Program& prog, std::size_t data_length) {
    const std::size_t n = prog.size();

    // Check that the last instruction is an exit
    if (n == 0) fail(0, "empty program");
    if (static_cast<Opcode>(prog[n - 1].opcode) != Opcode::EXIT)
        fail(n - 1, "last instruction is not EXIT");

    std::vector<Op> ops(n);
    for (std::size_t i = 0; i < n; i++) {
        const Instruction& ins = prog[i];
        ops[i] = to_op(i, ins.opcode);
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

    return Runner{prog, std::move(ops), data_length};
}


// Trusts prepare(): every op is known, jump targets are in range and the program ends in
// EXIT, so pc can never run off the end and the loop needs no per-instruction bounds check.
std::uint64_t Interpreter::run(const Runner& runner, std::uint8_t* data) {
    if (runner.ops.size() != runner.program.size())
        throw std::invalid_argument("run: Runner was not built by prepare()");

    ExecutionState state{};
    auto& regs = state.regs;
    const Instruction* prog = runner.program.data();
    const Op* ops = runner.ops.data();

    regs[1] = reinterpret_cast<std::uint64_t>(data);  // r1 = ctx
    // frame pointer - points to the top (highest address) of the stack
    regs[frame_reg] = reinterpret_cast<std::uint64_t>(state.stack.data() + state.stack.size());
    std::size_t pc = 0;

    while (true) {
        const Instruction& instr = prog[pc];
#ifdef BPF_OPCODE_STATS
        opcode_counts[instr.opcode]++;
#endif
        switch (ops[pc++]) {
            case Op::ADD64_IMM: exec_add64_imm(regs, instr); break;
            case Op::ADD64_REG: exec_add64_reg(regs, instr); break;
            case Op::MOV64_IMM: exec_mov64_imm(regs, instr); break;
            case Op::MOV64_REG: exec_mov64_reg(regs, instr); break;
            case Op::LDXB:      exec_ldxb(regs, instr, data, runner.data_length, pc - 1); break;
            case Op::JA:        exec_ja(pc, instr); break;
            case Op::JEQ_IMM:   exec_jeq_imm(regs, pc, instr); break;
            case Op::EXIT:      return regs[0];
            case Op::COUNT:     __builtin_unreachable();  // sentinel, never assigned by to_op
        }
    }
}
