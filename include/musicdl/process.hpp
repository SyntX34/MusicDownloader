#pragma once

#include <atomic>
#include <functional>
#include <string>
#include <vector>

namespace musicdl {

struct ProcessResult {
    int exit_code = -1;
    std::string output;
    bool started = false;
    bool cancelled = false;
};

class ProcessRunner {
public:
    using LineCallback = std::function<void(const std::string&)>;

    /* Executes a program directly via argv without invoking a system shell. */
    static ProcessResult Run(
        const std::string& executable,
        const std::vector<std::string>& args,
        const LineCallback& on_line = nullptr,
        const std::atomic<bool>* cancel_flag = nullptr);

    /* Locates an executable in PATH and returns its full UTF-8 path, or empty if not found. */
    static std::string FindExecutable(const std::string& name);
};

} /* namespace musicdl */
