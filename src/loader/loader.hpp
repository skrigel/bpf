#pragma once

#include <string>
#include "isa/instructions.hpp"

namespace loader {
    isa::Program load_program(const std::string& file_path);
}