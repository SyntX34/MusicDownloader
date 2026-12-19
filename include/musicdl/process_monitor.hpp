#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace musicdl {

struct ProcessStats {
    uint64_t pid = 0;
    std::string name;
    uint64_t private_memory_bytes = 0;
    uint64_t working_set_bytes = 0;
    uint64_t commit_bytes = 0;
    uint64_t peak_working_set_bytes = 0;
    double cpu_percent = 0.0;
    double cpu_time_seconds = 0.0;
    uint32_t thread_count = 0;
    uint32_t handle_count = 0;
    uint64_t uptime_seconds = 0;
};

class ProcessMonitor {
public:
    static ProcessStats GetSelfStats();
    static std::vector<ProcessStats> GetTrackedChildrenStats();

    /* Hands unused heap/working-set memory back to the OS. */
    static bool FreeUnusedMemory();

    /* Internal RAII helpers used by ProcessRunner to register/unregister active child helpers. */
    static void RegisterChild(uint64_t pid, const std::string& name);
    static void UnregisterChild(uint64_t pid);
};

} /* namespace musicdl */
