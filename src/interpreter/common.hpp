#pragma once

#include <cstddef>
#include <cstdint>
#include <format>
#include <stdexcept>
#include <string>

// helpers shared by the interpreter variants
namespace interp {

    [[noreturn]] inline void fail(std::size_t pc, const std::string& msg) {
        throw std::invalid_argument(std::format("pc {}: {}", pc, msg));
    }

    // load/store width in bytes, from the opcode's size bits
    constexpr std::size_t access_size(std::uint8_t opcode) {
        constexpr std::size_t sizes[] = {4, 2, 1, 8};   // indexed by Size: W, H, B, DW
        return sizes[(opcode >> 3) & 0x3];
    }

}
