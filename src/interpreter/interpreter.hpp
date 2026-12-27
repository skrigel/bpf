#pragma once 

#include <array>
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

#ifdef BPF_OPCODE_STATS
        // executions per opcode byte, summed over run() calls; STATS builds only so the
        // extra store never lands in the timed dispatch loop
        std::array<std::uint64_t, 256> opcode_counts{};
#endif

};