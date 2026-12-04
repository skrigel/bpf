#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include "isa/instructions.hpp"

#define BPF_REGS 11
#define STACK_SIZE 512

namespace runtime {

    struct Program {
        isa::InstructionList instructions;
    };


    struct Context {
        std::uint8_t *data;
        std::size_t data_length;
    };

    struct ExecutionState {
        // NOTE: r10 points to top of stack 
        // i.e. regs[10] = <stack data + stack size>
        std::array<std::uint64_t, BPF_REGS> regs{};
        // force stack alignment
        alignas(8) std::array<std::uint8_t, STACK_SIZE> stack{};
    };

    class Executor {
    public:
        virtual ~Executor() = default;
        // prepare structs for running
        virtual void prepare(const Program&) {}  
        // run bpf
        virtual std::uint64_t run(Context ctx) = 0;
    };

} // namespace runtime