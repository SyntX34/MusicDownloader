#pragma once

#include "musicdl/types.hpp"
#include <string>
#include <vector>

namespace musicdl {

class CliApp {
public:
    static int RunInteractive();
    static int RunDownload(const std::vector<std::string>& urls, bool is_playlist, const std::string& output_dir);
    static int RunNetwork();
    static int RunHistory();
    static int RunUpdate();
    static void PrintHelp();
    static void PrintVersion();
};

} /* namespace musicdl */
