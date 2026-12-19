#pragma once

#include "musicdl/types.hpp"
#include <functional>
#include <string>
#include <vector>

namespace musicdl {

class DependencyManager {
public:
    static DependencyInfo CheckYtDlp();
    static DependencyInfo CheckFfmpeg();
    static DependencyInfo CheckWarpCli();
    static std::vector<DependencyInfo> CheckAll();

    static bool UpdateYtDlp(const std::function<void(const std::string&)>& on_output = nullptr);
    static std::string GetInstallGuidance();
};

} /* namespace musicdl */
