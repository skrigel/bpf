#pragma once 

#include <stdint.h>
#include "runtime/runtime.hpp"
#include "isa/instructions.hpp"

using namespace runtime;
using namespace isa;

class Interpreter: public Executor { 

    public: 
        Runner prepare(const Program&, std::size_t data_length) override;
        // run bpf
        std::uint64_t run(const Runner& runner, std::uint8_t* data) override;

};