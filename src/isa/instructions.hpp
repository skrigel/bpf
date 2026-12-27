#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace isa
{
    enum class InstructionClass : std::uint8_t {
        // non-standard load operations
        LD = 0x0,
        // load into register operations
        LDX = 0x1,
        // store from immediate operations
        ST = 0x2,
        // store from register operations
        STX = 0x3,

        // 32-bit arithmetic operations
        ALU = 0x4,

        // 64-bit jump operations
        JMP = 0x5,

        // 32-bit jump operations
        JMP32 = 0x6,

        // 64-bit arithmetic operations
        ALU64 = 0x7
    };

    using IC = InstructionClass;

    // opcode layout:
    //   ALU/ALU64/JMP/JMP32:  | code (4) | source (1) | class (3) |
    //   LD/LDX/ST/STX:        | mode (3) | size (2)   | class (3) |
    // See: https://docs.kernel.org/bpf/standardization/instruction-set.html#id24
    enum class AluOp : std::uint8_t {
        ADD = 0x0,
        SUB = 0x1,
        MUL = 0x2,
        // NOTE: SDIV = 0x3, with offset 1
        DIV = 0x3,
        OR = 0x4,
        AND = 0x5,
        LSH = 0x6,
        RSH = 0x7,
        NEG = 0x8,
        // SMOD same but offset = 1
        MOD = 0x9,
        XOR = 0xA,
        // MOVSX = offset 8/16/32
        MOV = 0xB,
        ARSH = 0xC,
        END = 0xD
    };

    enum class JmpOp : std::uint8_t {
        JA = 0x0,
        JEQ = 0x1,
        JGT = 0x2,
        JGE = 0x3,
        JSET = 0x4,
        JNE = 0x5,
        JSGT = 0x6,
        JSGE = 0x7,
        CALL = 0x8,
        EXIT = 0x9,
        JLT = 0xA,
        JLE = 0xB,
        JSLT = 0xC,
        JSLE = 0xD,
    };

    enum class Size : std::uint8_t { W = 0, H = 1, B = 2, DW = 3 };

    enum class Mode : std::uint8_t { IMM = 0, ABS = 1, IND = 2, MEM = 3, MEMSX = 4, ATOMIC = 6 };
    // K = 32 bit imm, X = src_reg
    enum class Source : std::uint8_t { K = 0x0, X = 0x1 };

    // compose a full opcode byte from its fields
    template <typename Op>
    constexpr std::uint8_t op(IC c, Op o, Source s) {
        return std::uint8_t(o) << 4 | std::uint8_t(s) << 3 | std::uint8_t(c);
    }
    constexpr std::uint8_t mem(IC c, Size sz, Mode m) {
        return std::uint8_t(m) << 5 | std::uint8_t(sz) << 3 | std::uint8_t(c);
    }

    constexpr IC op_class(std::uint8_t opcode) { return IC(opcode & 0x07); }
    constexpr Source op_source(std::uint8_t opcode) { return Source((opcode >> 3) & 0x1); }


    constexpr std::uint64_t combine_imm64(std::int32_t imm, std::int32_t next_imm) {
        return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(next_imm)) << 32) |
        static_cast<std::uint32_t>(imm);
    }

    using IC = InstructionClass;

    enum class Opcode : std::uint8_t {
        ADD64_IMM = op(IC::ALU64, AluOp::ADD, Source::K),    // 0x07
        ADD64_REG = op(IC::ALU64, AluOp::ADD, Source::X),    // 0x0f
        MOV64_IMM = op(IC::ALU64, AluOp::MOV, Source::K),    // 0xb7
        MOV64_REG = op(IC::ALU64, AluOp::MOV, Source::X),    // 0xbf
        LDXB      = mem(IC::LDX, Size::B,  Mode::MEM),       // 0x71
        LDDW      = mem(IC::LD,  Size::DW, Mode::IMM),       // 0x18
        JA        = op(IC::JMP, JmpOp::JA,   Source::K),     // 0x05
        JEQ_IMM   = op(IC::JMP, JmpOp::JEQ,  Source::K),     // 0x15
        EXIT      = op(IC::JMP, JmpOp::EXIT, Source::K),     // 0x95
    };

    // dense handler index (0..COUNT-1), assigned per instruction by prepare
    // used as an index, not an opcode
    enum class Op : std::uint8_t { ADD64_IMM, ADD64_REG, MOV64_IMM, MOV64_REG, LDXB, JA, JEQ_IMM, EXIT, COUNT };

    constexpr std::string_view opcode_name(std::uint8_t opcode) {
        switch (static_cast<Opcode>(opcode)) {
            case Opcode::ADD64_IMM: return "ADD64_IMM";
            case Opcode::ADD64_REG: return "ADD64_REG";
            case Opcode::MOV64_IMM: return "MOV64_IMM";
            case Opcode::MOV64_REG: return "MOV64_REG";
            case Opcode::LDXB:      return "LDXB";
            case Opcode::LDDW:      return "LDDW";
            case Opcode::JA:        return "JA";
            case Opcode::JEQ_IMM:   return "JEQ_IMM";
            case Opcode::EXIT:      return "EXIT";
        }
        return "?";
    }

    /*
    Instruction format:

    -+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
    |    opcode     |     regs      |            offset             |
    +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
    |                              imm                              |
    +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

    regs:
    +-+-+-+-+-+-+-+-+
    |src_reg|dst_reg|
    +-+-+-+-+-+-+-+-+
    */
    struct Instruction {
        std::uint8_t opcode;
        std::uint8_t regs;
        std::int16_t offset;
        std::int32_t imm;

        std::uint8_t dst_reg() const { return regs & 0x0F; }
        std::uint8_t src_reg() const { return regs >> 4; }
    };

    static_assert(sizeof(Instruction) == 8, "eBPF instructions are 8 bytes");
    static_assert(std::endian::native == std::endian::little, "regs nibble order assumes little-endian");

    using Program = std::vector<Instruction>;
} // namespace isa
