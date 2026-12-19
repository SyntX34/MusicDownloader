#include "musicdl/settings.hpp"
#include "musicdl/benchmark.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace musicdl {

namespace {

std::string Trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return {};
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

} /* namespace */

std::string SettingsManager::GetConfigDir() {
    std::filesystem::path base;
#ifdef _WIN32
    const char* appdata = std::getenv("APPDATA");
    if (appdata && *appdata) {
        base = std::filesystem::path(appdata) / "MusicDownloader";
    } else {
        base = std::filesystem::current_path() / ".musicdl";
    }
#elif defined(__APPLE__)
    const char* home = std::getenv("HOME");
    if (home && *home) {
        base = std::filesystem::path(home) / "Library" / "Application Support" / "MusicDownloader";
    } else {
        base = std::filesystem::current_path() / ".musicdl";
    }
#else
    const char* xdg = std::getenv("XDG_CONFIG_HOME");
    const char* home = std::getenv("HOME");
    if (xdg && *xdg) {
        base = std::filesystem::path(xdg) / "MusicDownloader";
    } else if (home && *home) {
        base = std::filesystem::path(home) / ".config" / "MusicDownloader";
    } else {
        base = std::filesystem::current_path() / ".musicdl";
    }
#endif
    std::error_code ec;
    std::filesystem::create_directories(base, ec);
    return base.u8string();
}

std::string SettingsManager::GetDefaultMusicDir() {
    std::filesystem::path base;
#ifdef _WIN32
    const char* userprofile = std::getenv("USERPROFILE");
    if (userprofile && *userprofile) {
        base = std::filesystem::path(userprofile) / "Music" / "MusicDownloader";
    } else {
        base = std::filesystem::current_path() / "Music";
    }
#else
    const char* home = std::getenv("HOME");
    if (home && *home) {
        base = std::filesystem::path(home) / "Music" / "MusicDownloader";
    } else {
        base = std::filesystem::current_path() / "Music";
    }
#endif
    return base.u8string();
}

std::string SettingsManager::GetSettingsPath() {
    return (std::filesystem::u8path(GetConfigDir()) / "settings.ini").u8string();
}

std::string SettingsManager::GetHistoryPath() {
    return (std::filesystem::u8path(GetConfigDir()) / "history.tsv").u8string();
}

std::string SettingsManager::GetArchivePath() {
    return (std::filesystem::u8path(GetConfigDir()) / "downloaded_archive.txt").u8string();
}

AppSettings SettingsManager::Load() {
    AppSettings settings;
    settings.output_dir = GetDefaultMusicDir();
    settings.max_concurrent_downloads = SystemBenchmark::Run(false).recommended_concurrency;
    std::ifstream in(std::filesystem::u8path(GetSettingsPath()));
    if (!in.is_open()) {
        EnsureOutputDirectory(settings.output_dir);
        return settings;
    }

    std::string line;
    while (std::getline(in, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        size_t eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        std::string key = Trim(line.substr(0, eq));
        std::string val = Trim(line.substr(eq + 1));

        if (key == "output_dir" && !val.empty()) {
            settings.output_dir = val;
        } else if (key == "media_type" && (val == "audio" || val == "video")) {
            settings.media_type = val;
        } else if (key == "audio_format" && !val.empty()) {
            settings.audio_format = val;
        } else if (key == "audio_bitrate_kbps") {
            try { settings.audio_bitrate_kbps = std::stoi(val); } catch (...) {}
        } else if (key == "video_format" && !val.empty()) {
            settings.video_format = val;
        } else if (key == "video_quality" && !val.empty()) {
            settings.video_quality = val;
        } else if (key == "download_subtitles") {
            settings.download_subtitles = (val == "1" || val == "true");
        } else if (key == "subtitle_lang" && !val.empty()) {
            settings.subtitle_lang = val;
        } else if (key == "filename_template" && !val.empty()) {
            settings.filename_template = val;
        } else if (key == "strip_quality_tags") {
            settings.strip_quality_tags = (val == "1" || val == "true");
        } else if (key == "custom_artist") {
            settings.custom_artist = val;
        } else if (key == "custom_album") {
            settings.custom_album = val;
        } else if (key == "custom_genre") {
            settings.custom_genre = val;
        } else if (key == "custom_year") {
            settings.custom_year = val;
        } else if (key == "prevent_duplicates") {
            settings.prevent_duplicates = (val == "1" || val == "true");
        } else if (key == "embed_metadata") {
            settings.embed_metadata = (val == "1" || val == "true");
        } else if (key == "embed_thumbnail") {
            settings.embed_thumbnail = (val == "1" || val == "true");
        } else if (key == "max_retries") {
            try { settings.max_retries = std::stoi(val); } catch (...) {}
        } else if (key == "max_concurrent_downloads") {
            try {
                int v = std::stoi(val);
                if (v >= 1 && v <= 10) {
                    settings.max_concurrent_downloads = v;
                }
            } catch (...) {}
        } else if (key == "network_refresh_seconds") {
            try { settings.network_refresh_seconds = std::stoi(val); } catch (...) {}
        } else if (key == "auto_start") {
            settings.auto_start = (val == "1" || val == "true");
        } else if (key == "background_service") {
            settings.background_service = (val == "1" || val == "true");
        } else if (key == "require_system_auth") {
            settings.require_system_auth = (val == "1" || val == "true");
        } else if (key == "theme" && (val == "dark" || val == "light")) {
            settings.theme = val;
        }
    }

    EnsureOutputDirectory(settings.output_dir);
    return settings;
}

bool SettingsManager::Save(const AppSettings& settings) {
    std::string dir = settings.output_dir;
    EnsureOutputDirectory(dir);
    std::ofstream out(std::filesystem::u8path(GetSettingsPath()), std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << "output_dir=" << settings.output_dir << "\n";
    out << "media_type=" << settings.media_type << "\n";
    out << "audio_format=" << settings.audio_format << "\n";
    out << "audio_bitrate_kbps=" << settings.audio_bitrate_kbps << "\n";
    out << "video_format=" << settings.video_format << "\n";
    out << "video_quality=" << settings.video_quality << "\n";
    out << "download_subtitles=" << (settings.download_subtitles ? "true" : "false") << "\n";
    out << "subtitle_lang=" << settings.subtitle_lang << "\n";
    out << "filename_template=" << settings.filename_template << "\n";
    out << "strip_quality_tags=" << (settings.strip_quality_tags ? "true" : "false") << "\n";
    out << "custom_artist=" << settings.custom_artist << "\n";
    out << "custom_album=" << settings.custom_album << "\n";
    out << "custom_genre=" << settings.custom_genre << "\n";
    out << "custom_year=" << settings.custom_year << "\n";
    out << "prevent_duplicates=" << (settings.prevent_duplicates ? "true" : "false") << "\n";
    out << "embed_metadata=" << (settings.embed_metadata ? "true" : "false") << "\n";
    out << "embed_thumbnail=" << (settings.embed_thumbnail ? "true" : "false") << "\n";
    out << "max_retries=" << settings.max_retries << "\n";
    out << "max_concurrent_downloads=" << settings.max_concurrent_downloads << "\n";
    out << "network_refresh_seconds=" << settings.network_refresh_seconds << "\n";
    out << "auto_start=" << (settings.auto_start ? "true" : "false") << "\n";
    out << "background_service=" << (settings.background_service ? "true" : "false") << "\n";
    out << "require_system_auth=" << (settings.require_system_auth ? "true" : "false") << "\n";
    out << "theme=" << settings.theme << "\n";
    return out.good();
}

bool SettingsManager::EnsureOutputDirectory(std::string& path) {
    auto try_create_writable = [](const std::string& candidate) -> bool {
        if (candidate.empty()) {
            return false;
        }
        std::error_code ec;
        std::filesystem::path dir = std::filesystem::u8path(candidate);
        if (!std::filesystem::exists(dir, ec)) {
            std::filesystem::create_directories(dir, ec);
        }
        if (!std::filesystem::is_directory(dir, ec)) {
            return false;
        }
        /* Verify directory is actually writable (handles Program Files / read-only cwd). */
        auto probe = dir / ".musicdl_write_test";
        std::ofstream test(probe, std::ios::trunc);
        if (!test.is_open()) {
            return false;
        }
        test.close();
        std::filesystem::remove(probe, ec);
        return true;
    };

    if (try_create_writable(path)) {
        return true;
    }

    /* Fallback to user's Music/MusicDownloader directory if relative or protected path fails. */
    std::string fallback = GetDefaultMusicDir();
    if (fallback != path && try_create_writable(fallback)) {
        path = fallback;
        return true;
    }
    return false;
}

} /* namespace musicdl */
