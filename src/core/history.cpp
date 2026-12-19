#include "musicdl/history.hpp"
#include "musicdl/settings.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace musicdl {

namespace {

std::string SanitizeField(const std::string& input) {
    std::string out = input;
    std::replace(out.begin(), out.end(), '\t', ' ');
    std::replace(out.begin(), out.end(), '\r', ' ');
    std::replace(out.begin(), out.end(), '\n', ' ');
    return out;
}

} /* namespace */

std::string HistoryManager::CurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm_val{};
#ifdef _WIN32
    localtime_s(&tm_val, &tt);
#else
    localtime_r(&tt, &tm_val);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_val, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::vector<HistoryEntry> HistoryManager::Load() {
    std::vector<HistoryEntry> entries;
    std::ifstream in(std::filesystem::u8path(SettingsManager::GetHistoryPath()));
    if (!in.is_open()) {
        return entries;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::stringstream ss(line);
        HistoryEntry entry;
        std::getline(ss, entry.timestamp, '\t');
        std::getline(ss, entry.url, '\t');
        std::getline(ss, entry.title, '\t');
        std::getline(ss, entry.output_dir, '\t');
        std::getline(ss, entry.status, '\t');
        if (!entry.url.empty()) {
            entries.push_back(std::move(entry));
        }
    }
    return entries;
}

bool HistoryManager::Append(const HistoryEntry& entry) {
    std::ofstream out(std::filesystem::u8path(SettingsManager::GetHistoryPath()), std::ios::app);
    if (!out.is_open()) {
        return false;
    }
    out << SanitizeField(entry.timestamp.empty() ? CurrentTimestamp() : entry.timestamp) << '\t'
        << SanitizeField(entry.url) << '\t'
        << SanitizeField(entry.title) << '\t'
        << SanitizeField(entry.output_dir) << '\t'
        << SanitizeField(entry.status) << '\n';
    return out.good();
}

bool HistoryManager::Clear() {
    std::ofstream out(std::filesystem::u8path(SettingsManager::GetHistoryPath()), std::ios::trunc);
    return out.good();
}

bool HistoryManager::ContainsUrl(const std::string& url) {
    auto entries = Load();
    for (const auto& entry : entries) {
        if (entry.url == url && entry.status == "Completed") {
            return true;
        }
    }
    return false;
}

} /* namespace musicdl */
