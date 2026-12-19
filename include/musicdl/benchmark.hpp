#pragma once

#include <cstdint>
#include <string>

namespace musicdl {

struct BenchmarkResult {
    uint32_t cpu_cores = 1;
    uint64_t total_ram_mb = 0;
    double download_speed_mbps = 0.0;
    bool network_tested = false;
    int recommended_concurrency = 4;
    std::string summary;
};

class SystemBenchmark {
public:
    /* Measures CPU cores, RAM, and optionally network speed to recommend 1..10 concurrent downloads. */
    static BenchmarkResult Run(bool include_network = true);
};

} /* namespace musicdl */
