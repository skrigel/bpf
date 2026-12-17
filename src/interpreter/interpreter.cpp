#pragma once 

#include <stdint.h>
#include "interpreter.hpp"
#include "runtime/runtime.hpp"


// TODOs:
// 1. figure out dispatch mechanism for basic interpeter (inline cpp code or lookup table)
// 2. implement whole thing lol
// 3. actually make benchmark


// very simple - no extra processing/analysis
struct Runner Interpreter::prepare(const Program& program , std::size_t data_length) {
    struct Runner runner; // stack allocated
    runner.data_length = data_length;
    runner.program = program;
    return runner;
}  


std::uint64_t Interpreter::run(Runner runner,  uint8_t *data){
    runtime::ExecutionState state {};

    auto regs = state.regs;
    auto instrs = runner.program;
    // exec context
    regs[1]  = reinterpret_cast<std::uint64_t>(data);    
    // frame pointer - point to highest stack frame                       // r1 = ctx
    regs[10] = reinterpret_cast<std::uint64_t>(state.stack.data() + state.stack.size());
    std::size_t pc = 0;

    while (1){

        if (pc > instrs.size()){
            break;
        }
        Instruction instr = instrs[pc];
        const auto dst = instr.dst_reg();
        const auto src = instr.src_reg();

        const auto imm = static_cast<std::uint64_t>(static_cast<std::int64_t>(instr.imm)); // sign-extend

        switch (static_cast<Opcode>(instr.opcode)) {

            case Opcode::ADD64_IMM:
                regs[dst] += imm;
                break;
            case Opcode::ADD64_REG:
                regs[dst] += regs[src];

        // TODO: complete
        }

    }

}
