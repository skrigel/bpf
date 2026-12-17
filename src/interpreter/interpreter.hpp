#pragma once 

#include <stdint.h>
#include "runtime/runtime.hpp"
#include "isa/instructions.hpp"

using namespace runtime;
using namespace isa;

class Interpreter: public Executor { 

    public: 
        struct Runner prepare(const Program&, std::size_t data_length);
        // run bpf
        std::uint64_t run(Runner runner, uint8_t *data);

};