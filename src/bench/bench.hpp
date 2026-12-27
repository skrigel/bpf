#pragma once

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <string>
#include "runtime/runtime.hpp"

namespace bench {

    struct Config {
        std::size_t sets       = 100;
        std::size_t iters      = 0;     // runs per set; 0 = calibrate so a set lasts >= min_set_ns
        double      min_set_ns = 2e6;   // long enough that clock resolution/overhead is negligible
    };

    // statistics over the per-set ns-per-run values
    struct Stats {
        std::size_t iters;
        double mean, median, stddev, min;
    };

    // Times `sets` x `iters` calls of ex.run; writes one CSV row per set to `csv`.
    Stats run(runtime::Executor& ex, const runtime::Runner& runner, std::uint8_t* data,
              const Config& cfg, const std::string& program, const std::string& engine,
              std::ostream& csv);

}
