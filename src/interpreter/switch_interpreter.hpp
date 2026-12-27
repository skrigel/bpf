#pragma once

#include "interpreter/interpreter.hpp"

class SwitchInterpreter : public Interpreter {

    public:
        std::uint64_t run(const Runner& runner, std::uint8_t* data) override;

};
