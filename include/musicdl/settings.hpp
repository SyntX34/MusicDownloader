#pragma once

#include "musicdl/types.hpp"
#include <string>

namespace musicdl {

class SettingsManager {
public:
    static std::string GetConfigDir();
    static std::string GetDefaultMusicDir();
    static std::string GetSettingsPath();
    static std::string GetHistoryPath();
    static std::string GetArchivePath();

    static AppSettings Load();
    static bool Save(const AppSettings& settings);
    static bool EnsureOutputDirectory(std::string& path);
};

} /* namespace musicdl */
