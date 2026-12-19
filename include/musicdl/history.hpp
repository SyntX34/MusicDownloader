#pragma once

#include "musicdl/types.hpp"
#include <string>
#include <vector>

namespace musicdl {

class HistoryManager {
public:
    static std::vector<HistoryEntry> Load();
    static bool Append(const HistoryEntry& entry);
    static bool Clear();
    static bool ContainsUrl(const std::string& url);
    static std::string CurrentTimestamp();
};

} /* namespace musicdl */
