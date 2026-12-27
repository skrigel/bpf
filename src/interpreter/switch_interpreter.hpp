#pragma once

#include "interpreter/interpreter.hpp"

// Baseline dispatch: sparse switch on raw opcode bytes (compiles to a compare chain) with a
// per-instruction pc check. Kept to benchmark against Interpreter's dense jump table;
// reuses Interpreter::prepare() and ignores Runner::ops.
class SwitchInterpreter : public Interpreter {

    public:
        std::uint64_t run(const Runner& runner, std::uint8_t* data) override;

};
