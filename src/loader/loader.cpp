#include "loader/loader.hpp"

#include <fstream>
#include <stdexcept>


using namespace isa; 

namespace loader {

    Program load_program(const std::string& file_path){

        // leave raw bytes without translating newlines
        // move to end of file after opening
        std::ifstream f(file_path, std::ios::binary | std::ios::ate);
        if (!f) { throw std::runtime_error("cannot open eBPF binary " + file_path); }

        const auto bytes = static_cast<std::size_t>(f.tellg());

        // check fits instruction length
        if (bytes <= 0 || bytes % sizeof(Instruction) != 0){
            throw std::runtime_error(
                file_path + ": size " + std::to_string(bytes) + " is not non-zero multiple of 8"
            );
        }

        // stack alloc
        Program prog(bytes / sizeof(Instruction));

        // return to beginning of file before reading
        f.seekg(0, std::ios::beg);

        if (!f.read(reinterpret_cast<char*>(prog.data()), static_cast<std::streamsize>(bytes))){
            throw std::runtime_error("failed to read " + file_path);
        }
        return prog;

    }


}