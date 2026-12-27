#include <array>
#include <cstdint>
#include <iostream>
#include <numeric>

#include "interpreter/interpreter.hpp"
#include "loader/loader.hpp"

int main() {
    std::array<std::uint8_t, 1000> data;
    for (std::size_t i = 0; i < data.size(); i++) data[i] = static_cast<std::uint8_t>(i * 7);
    const std::uint64_t expected = std::accumulate(data.begin(), data.end(), std::uint64_t{0});

    Interpreter vm;
    const auto runner = vm.prepare(loader::load_program("programs/sum.bin"), data.size());
    const auto got    = vm.run(runner, data.data());

    std::cout << "sum: got " << got << ", expected " << expected << "\n";
    return got == expected ? 0 : 1;
}