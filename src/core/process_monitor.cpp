#include "musicdl/process_monitor.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <unordered_map>

#ifdef _WIN32
#include <windows.h>
#include <malloc.h>
#include <psapi.h>
#include <tlhelp32.h>
#elif defined(__APPLE__)
#include <mach/mach.h>
#include <sys/resource.h>
#include <unistd.h>
#else
#include <sys/resource.h>
#include <unistd.h>
#ifdef __GLIBC__
#include <malloc.h>
#endif
#endif

namespace musicdl {

namespace {

std::mutex g_monitor_mutex;
std::unordered_map<uint64_t, std::string> g_children;
const auto g_start_time = std::chrono::steady_clock::now();

double g_last_cpu_seconds = 0.0;
auto g_last_sample_time = std::chrono::steady_clock::now();
bool g_has_prev_sample = false;

#ifdef _WIN32
uint64_t FileTimeToU64(const FILETIME& ft) {
    ULARGE_INTEGER uli{};
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    return uli.QuadPart;
}

uint32_t CountProcessThreadsWindows(DWORD pid) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return 0;
    }
    THREADENTRY32 te{};
    te.dwSize = sizeof(te);
    uint32_t count = 0;
    if (Thread32First(snap, &te)) {
        do {
            if (te.th32OwnerProcessID == pid) {
                ++count;
            }
        } while (Thread32Next(snap, &te));
    }
    CloseHandle(snap);
    return count;
}

ProcessStats QueryWindowsProcess(HANDLE proc, DWORD pid, const std::string& name, bool is_self) {
    ProcessStats s;
    s.pid = static_cast<uint64_t>(pid);
    s.name = name;

    PROCESS_MEMORY_COUNTERS_EX pmc{};
    pmc.cb = sizeof(pmc);
    if (GetProcessMemoryInfo(proc, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc), sizeof(pmc))) {
        s.private_memory_bytes = static_cast<uint64_t>(pmc.PrivateUsage);
        s.working_set_bytes = static_cast<uint64_t>(pmc.WorkingSetSize);
        s.commit_bytes = static_cast<uint64_t>(pmc.PagefileUsage);
        s.peak_working_set_bytes = static_cast<uint64_t>(pmc.PeakWorkingSetSize);
    }

    FILETIME ct{}, et{}, kt{}, ut{};
    if (GetProcessTimes(proc, &ct, &et, &kt, &ut)) {
        double total_sec = static_cast<double>(FileTimeToU64(kt) + FileTimeToU64(ut)) / 10000000.0;
        s.cpu_time_seconds = total_sec;

        if (is_self) {
            std::lock_guard<std::mutex> lock(g_monitor_mutex);
            auto now = std::chrono::steady_clock::now();
            if (g_has_prev_sample) {
                double dt = std::chrono::duration<double>(now - g_last_sample_time).count();
                if (dt > 0.05) {
                    SYSTEM_INFO si{};
                    GetSystemInfo(&si);
                    DWORD cpus = std::max<DWORD>(1, si.dwNumberOfProcessors);
                    double dcpu = std::max(0.0, total_sec - g_last_cpu_seconds);
                    s.cpu_percent = std::clamp((dcpu / (dt * cpus)) * 100.0, 0.0, 100.0);
                }
            }
            g_last_cpu_seconds = total_sec;
            g_last_sample_time = now;
            g_has_prev_sample = true;
        }
    }

    DWORD handles = 0;
    if (GetProcessHandleCount(proc, &handles)) {
        s.handle_count = static_cast<uint32_t>(handles);
    }
    s.thread_count = CountProcessThreadsWindows(pid);
    return s;
}
#endif

} /* namespace */

void ProcessMonitor::RegisterChild(uint64_t pid, const std::string& name) {
    if (pid == 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_monitor_mutex);
    g_children[pid] = name;
}

void ProcessMonitor::UnregisterChild(uint64_t pid) {
    std::lock_guard<std::mutex> lock(g_monitor_mutex);
    g_children.erase(pid);
}

ProcessStats ProcessMonitor::GetSelfStats() {
    auto uptime = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now() - g_start_time).count();

#ifdef _WIN32
    ProcessStats s = QueryWindowsProcess(GetCurrentProcess(), GetCurrentProcessId(), "MusicDownloader", true);
    s.uptime_seconds = static_cast<uint64_t>(std::max<long long>(0, uptime));
    return s;
#elif defined(__APPLE__)
    ProcessStats s;
    s.pid = static_cast<uint64_t>(::getpid());
    s.name = "MusicDownloader";
    s.uptime_seconds = static_cast<uint64_t>(std::max<long long>(0, uptime));

    mach_task_basic_info_data_t info{};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&info), &count) == KERN_SUCCESS) {
        s.working_set_bytes = info.resident_size;
        s.private_memory_bytes = info.resident_size;
        s.peak_working_set_bytes = info.resident_size_max;
        s.commit_bytes = info.virtual_size;
    }

    struct rusage ru{};
    if (::getrusage(RUSAGE_SELF, &ru) == 0) {
        double total = (ru.ru_utime.tv_sec + ru.ru_stime.tv_sec) +
                       (ru.ru_utime.tv_usec + ru.ru_stime.tv_usec) / 1e6;
        s.cpu_time_seconds = total;
    }
    s.thread_count = 1;
    return s;
#else
    ProcessStats s;
    s.pid = static_cast<uint64_t>(::getpid());
    s.name = "MusicDownloader";
    s.uptime_seconds = static_cast<uint64_t>(std::max<long long>(0, uptime));

    std::ifstream status("/proc/self/status");
    std::string line;
    while (std::getline(status, line)) {
        auto parse_kb = [&](const std::string& prefix, uint64_t& out) {
            if (line.rfind(prefix, 0) == 0) {
                std::istringstream iss(line.substr(prefix.size()));
                uint64_t kb = 0;
                if (iss >> kb) {
                    out = kb * 1024ULL;
                }
            }
        };
        parse_kb("VmRSS:", s.working_set_bytes);
        parse_kb("RssAnon:", s.private_memory_bytes);
        parse_kb("VmHWM:", s.peak_working_set_bytes);
        parse_kb("VmSize:", s.commit_bytes);
        if (line.rfind("Threads:", 0) == 0) {
            std::istringstream iss(line.substr(8));
            iss >> s.thread_count;
        }
    }
    if (s.private_memory_bytes == 0) {
        s.private_memory_bytes = s.working_set_bytes;
    }

    std::error_code ec;
    uint32_t fd_count = 0;
    for (const auto& entry : std::filesystem::directory_iterator("/proc/self/fd", ec)) {
        (void)entry;
        ++fd_count;
    }
    s.handle_count = fd_count;

    struct rusage ru{};
    if (::getrusage(RUSAGE_SELF, &ru) == 0) {
        double total = (ru.ru_utime.tv_sec + ru.ru_stime.tv_sec) +
                       (ru.ru_utime.tv_usec + ru.ru_stime.tv_usec) / 1e6;
        s.cpu_time_seconds = total;

        std::lock_guard<std::mutex> lock(g_monitor_mutex);
        auto now = std::chrono::steady_clock::now();
        if (g_has_prev_sample) {
            double dt = std::chrono::duration<double>(now - g_last_sample_time).count();
            if (dt > 0.05) {
                long cpus = std::max(1L, ::sysconf(_SC_NPROCESSORS_ONLN));
                double dcpu = std::max(0.0, total - g_last_cpu_seconds);
                s.cpu_percent = std::clamp((dcpu / (dt * cpus)) * 100.0, 0.0, 100.0);
            }
        }
        g_last_cpu_seconds = total;
        g_last_sample_time = now;
        g_has_prev_sample = true;
    }
    return s;
#endif
}

std::vector<ProcessStats> ProcessMonitor::GetTrackedChildrenStats() {
    std::vector<std::pair<uint64_t, std::string>> snapshot;
    {
        std::lock_guard<std::mutex> lock(g_monitor_mutex);
        for (const auto& kv : g_children) {
            snapshot.push_back(kv);
        }
    }

    std::vector<ProcessStats> results;
    for (const auto& item : snapshot) {
#ifdef _WIN32
        HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, static_cast<DWORD>(item.first));
        if (h) {
            results.push_back(QueryWindowsProcess(h, static_cast<DWORD>(item.first), item.second, false));
            CloseHandle(h);
        }
#else
        ProcessStats s;
        s.pid = item.first;
        s.name = item.second;
        s.thread_count = 1;
        results.push_back(s);
#endif
    }
    return results;
}

bool ProcessMonitor::FreeUnusedMemory() {
#ifdef _WIN32
    _heapmin();
    BOOL ok1 = EmptyWorkingSet(GetCurrentProcess());
    BOOL ok2 = SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
    return ok1 || ok2;
#elif defined(__GLIBC__)
    return ::malloc_trim(0) == 1;
#else
    return true;
#endif
}

} /* namespace musicdl */
