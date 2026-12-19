#include "musicdl/benchmark.hpp"
#include "musicdl/network.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>

#ifdef _WIN32
#include <windows.h>
#elif defined(__APPLE__)
#include <sys/sysctl.h>
#endif

namespace musicdl {

namespace {

uint64_t DetectTotalRamMb() {
#ifdef _WIN32
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        return static_cast<uint64_t>(ms.ullTotalPhys / (1024ULL * 1024ULL));
    }
    return 4096;
#elif defined(__APPLE__)
    uint64_t mem = 0;
    size_t len = sizeof(mem);
    if (sysctlbyname("hw.memsize", &mem, &len, nullptr, 0) == 0) {
        return mem / (1024ULL * 1024ULL);
    }
    return 4096;
#else
    std::ifstream in("/proc/meminfo");
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("MemTotal:", 0) == 0) {
            std::istringstream iss(line.substr(9));
            uint64_t kb = 0;
            if (iss >> kb) {
                return kb / 1024ULL;
            }
        }
    }
    return 4096;
#endif
}

} /* namespace */

BenchmarkResult SystemBenchmark::Run(bool include_network) {
    BenchmarkResult res;
    res.cpu_cores = std::max<uint32_t>(1, std::thread::hardware_concurrency());
    res.total_ram_mb = DetectTotalRamMb();

    int hw_cap = 2;
    if (res.cpu_cores >= 10 && res.total_ram_mb >= 8192) {
        hw_cap = 10;
    } else if (res.cpu_cores >= 6 && res.total_ram_mb >= 6144) {
        hw_cap = 8;
    } else if (res.cpu_cores >= 4 && res.total_ram_mb >= 4096) {
        hw_cap = 6;
    } else if (res.cpu_cores >= 2 && res.total_ram_mb >= 2048) {
        hw_cap = 4;
    }

    int net_cap = hw_cap;
    if (include_network) {
        auto t0 = std::chrono::steady_clock::now();
        auto resp = NetworkClient::HttpGet("https://speed.cloudflare.com/__down?bytes=2000000", 8000);
        auto t1 = std::chrono::steady_clock::now();

        if (resp.ok && resp.body.size() >= 100000) {
            double secs = std::chrono::duration<double>(t1 - t0).count();
            if (secs > 0.01) {
                res.download_speed_mbps = (static_cast<double>(resp.body.size()) * 8.0) / (secs * 1000000.0);
                res.network_tested = true;

                if (res.download_speed_mbps >= 150.0) {
                    net_cap = 10;
                } else if (res.download_speed_mbps >= 80.0) {
                    net_cap = 8;
                } else if (res.download_speed_mbps >= 35.0) {
                    net_cap = 6;
                } else if (res.download_speed_mbps >= 12.0) {
                    net_cap = 4;
                } else {
                    net_cap = 2;
                }
            }
        }
    }

    res.recommended_concurrency = std::clamp(std::min(hw_cap, net_cap), 1, 10);

    std::ostringstream oss;
    oss << res.cpu_cores << " cores, "
        << std::fixed << std::setprecision(1) << (static_cast<double>(res.total_ram_mb) / 1024.0) << " GB RAM";
    if (res.network_tested) {
        oss << ", " << std::fixed << std::setprecision(1) << res.download_speed_mbps << " Mbps";
    }
    oss << " -> Recommended: " << res.recommended_concurrency << " concurrent downloads";
    res.summary = oss.str();

    return res;
}

} /* namespace musicdl */
