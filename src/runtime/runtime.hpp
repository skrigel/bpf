#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include "isa/instructions.hpp"

namespace runtime {

    inline constexpr std::size_t num_regs   = 11;
    inline constexpr std::size_t stack_size = 512;
    inline constexpr std::uint8_t frame_reg = 10;

    // Input to one run: the ctx buffer passed in r1.   
     struct Context {
        std::uint8_t* data;
        std::size_t   len;
    };
    struct Runner {
        isa::Program         program;
        std::vector<isa::Op> ops;          // ops[i] = handler for program[i]; filled by prepare()
        std::size_t          data_length;
    };


    /*
    VM Execution State:
    1. General-purpose registers (R0–R9)
    - Ten 64-bit registers (which also support 32-bit subregister operations) used for computations, function arguments, and return values:
	- R0: Stores the return value from helper functions and the final exit code of the BPF program.
	- R1–R5: Hold arguments passed to BPF helper functions or subprograms. On program entry, R1 is initialized with a pointer to the execution context.
	- R6–R9: Callee-saved registers preserved across helper function calls.
    2. Read-only frame pointer (R10). A dedicated 64-bit register pointing to the top (highest address) of the program's stack frame
    3. Stack memory. A fixed 512-byte local byte array 
    - remember to set to 0
    - used for local variables and register spilling
    */
    struct ExecutionState {
        // NOTE: r10 points to top of stack 
        // requires 64bit reg file
        std::array<std::uint64_t, num_regs> regs{};
        // force stack alignment
        alignas(8) std::array<std::uint8_t, stack_size> stack{};
    };

    class Executor {
    public:
        virtual ~Executor() = default;
        // prepare structs for running
        virtual Runner prepare(const isa::Program&, std::size_t data_length) = 0;
        // run bpf
        virtual std::uint64_t run(const Runner&, std::uint8_t* data) = 0;
    };

} // namespace runtime