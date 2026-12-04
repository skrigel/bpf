#pragma once

#include <vector>
#include <cstdint>

namespace isa
{

    enum class InstructionClass {
        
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

    constexpr std::uint8_t value(InstructionClass ic) noexcept {
        return static_cast<std::uint8_t>(ic);
    };


    // opcode layout:
    //   ALU/ALU64/JMP/JMP32:  | code (4) | source (1) | class (3) |
    //   LD/LDX/ST/STX:        | mode (3) | size (2)   | class (3) |

    // See: https://docs.kernel.org/bpf/standardization/instruction-set.html#id24
    enum class AluOp {
        // todo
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

    enum class JmpOp {
        // todo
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

    enum class Size: std::uint8_t {W = 0, H = 1, B = 2, DW = 3};

    enum class Mode: std::uint8_t { IMM = 0, ABS = 1, IND = 2, MEM = 3, MEMSX = 4, ATOMIC = 6};
    // K = 32 bit imm, X = src_reg
    enum class Source: std::uint8_t { K = 0x0, X = 0x1 };

  

  /*
    
    Instruction format:

    Every eBPF instruction is 8 bytes:
    an 8-bit opcode
    a 4-bit destination register and a 4-bit source register
    a 16-bit signed offset (used by jumps and memory accesses)
    a 32-bit signed immediate


    -+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
    |    opcode     |     regs      |            offset             |
    +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
    |                              imm                              |
    +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

    opcode:
    +-+-+-+-+-+-+-+-+
    |specific |class|
    +-+-+-+-+-+-+-+-+



    regs:
    +-+-+-+-+-+-+-+-+
    |src_reg|dst_reg|
    +-+-+-+-+-+-+-+-+
    NOTE: ARM uses little endian encoding

   */
  struct Instruction
  {
    std::uint8_t opcode;
    std::uint8_t regs;
    // start with signed offset but do only forward jumps
    std::int16_t offset;
    std::int32_t imm;

    std::uint8_t dst_reg()  const { return regs & 0x0F; }
    std::uint8_t src_reg()  const {  return regs >> 4; }

    AluOp  alu_op() const { return AluOp(opcode >> 4); }
    JmpOp  jmp_op() const { return JmpOp(opcode >> 4); }
    Source source() const { return Source((opcode >> 3) & 0x1); }
    Size   size()   const { return Size((opcode >> 3) & 0x3); }
    Mode   mode()   const { return Mode(opcode >> 5); }
    InstructionClass cls() const { return InstructionClass(opcode & 0x07); }
  };

  typedef std::vector<Instruction> InstructionList;
} // namespace isa