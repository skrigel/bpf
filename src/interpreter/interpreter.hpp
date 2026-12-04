#pragma once 

#include <stdint.h>
#include "runtime/runtime.hpp"
#include "isa/instructions.hpp"

using namespace runtime;
using namespace isa;

class Interpreter: public runtime::Executor { 

    public: 
        void prepare(const Program&);
        std::uint64_t run(Context ctx);

    private: 
        int pc;
        struct ExecutionState;

};