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

    enum class AluOp {
        // todo
    };

    enum class JmpOp {
        // todo
    };

    // todo
    enum class Size: std::uint8_t;
    enum class Mode: std::uint8_t;
    enum class Source: std::uint8_t;
  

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
    Instruction(const std::uint8_t opcode,
    const std::uint8_t regs, const std::uint16_t offset,std::uint32_t imm)
        : opcode(opcode), regs(regs), offset(offset), imm(imm) {}

    std::uint8_t opcode;
    std::uint8_t regs;
    // start with signed offset but do only forward jumps
    std::int16_t offset;
    std::int32_t imm;

    std::uint8_t cls()     const { return opcode & 0x07; }
    std::uint8_t dst_reg()  const { return regs & 0x0F; }
    std::uint8_t src_reg()  const {  return regs >> 4; }
  };

  typedef std::vector<Instruction> InstructionList;
} // namespace isa