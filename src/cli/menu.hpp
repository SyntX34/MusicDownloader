#pragma once

#include "musicdl/types.hpp"
#include <string>
#include <vector>

namespace musicdl {

class CliApp {
public:
    static int RunInteractive();
    static int RunDownload(
        const std::vector<std::string>& urls,
        bool is_playlist,
        const std::string& output_dir,
        const std::string& media_type_override = "",
        const std::string& format_override = "",
        const std::string& quality_override = "",
        int subs_override = -1,
        const std::string& sub_lang_override = "",
        int jobs_override = 0);
    static int RunBenchmark();
    static int RunNetwork();
    static int RunHistory();
    static int RunUpdate();
    static void PrintHelp();
    static void PrintVersion();
};

} /* namespace musicdl */
