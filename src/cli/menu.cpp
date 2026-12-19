#include "menu.hpp"

#include "musicdl/dependencies.hpp"
#include "musicdl/downloader.hpp"
#include "musicdl/history.hpp"
#include "musicdl/settings.hpp"
#include "musicdl/system.hpp"
#include "musicdl/warp.hpp"

#include <iomanip>
#include <iostream>
#include <sstream>

namespace musicdl {

namespace {

std::string ReadLineTrimmed() {
    std::string line;
    if (!std::getline(std::cin, line)) {
        return {};
    }
    size_t start = line.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return {};
    }
    size_t end = line.find_last_not_of(" \t\r\n");
    return line.substr(start, end - start + 1);
}

void PrintHeader(const NetworkInfo& net, const AppSettings& settings) {
    std::string ipv6_display = (net.ipv6.empty() || net.ipv6 == "Unavailable") ? "Unavailable" : "Available";
    std::cout << "\n========================================\n"
              << "           MUSIC DOWNLOADER\n"
              << "========================================\n"
              << " WARP Status : " << WarpStatusToString(net.warp_status) << "\n"
              << " Public IPv4 : " << net.ipv4 << "\n"
              << " Public IPv6 : " << ipv6_display << "\n"
              << " Country     : " << net.country << "\n"
              << " Audio       : " << "MP3 / " << settings.audio_bitrate_kbps << " kbps\n"
              << " Output      : " << settings.output_dir << "\n"
              << "========================================\n\n";
}

void PrintSettingsMenu(AppSettings& settings) {
    while (true) {
        std::cout << "\n--- Settings ---\n"
                  << "[1]  Output directory     : " << settings.output_dir << "\n"
                  << "[2]  Filename template    : " << settings.filename_template << "\n"
                  << "[3]  Strip 320k/junk tags : " << (settings.strip_quality_tags ? "Enabled" : "Disabled") << "\n"
                  << "[4]  Custom Artist tag    : " << (settings.custom_artist.empty() ? "(source default)" : settings.custom_artist) << "\n"
                  << "[5]  Custom Album tag     : " << (settings.custom_album.empty() ? "(source default)" : settings.custom_album) << "\n"
                  << "[6]  Prevent duplicates   : " << (settings.prevent_duplicates ? "Enabled" : "Disabled") << "\n"
                  << "[7]  Embed metadata       : " << (settings.embed_metadata ? "Enabled" : "Disabled") << "\n"
                  << "[8]  Embed cover art      : " << (settings.embed_thumbnail ? "Enabled" : "Disabled") << "\n"
                  << "[9]  Auto-start on login  : " << (settings.auto_start ? "Enabled" : "Disabled") << "\n"
                  << "[10] Background service   : " << (settings.background_service ? "Enabled" : "Disabled") << "\n"
                  << "[11] Check dependencies\n"
                  << "[12] Back\n"
                  << "Select option: ";

        std::string choice = ReadLineTrimmed();
        if (choice == "1") {
            std::cout << "Enter output directory: ";
            std::string dir = ReadLineTrimmed();
            if (!dir.empty()) {
                settings.output_dir = dir;
                SettingsManager::Save(settings);
            }
        } else if (choice == "2") {
            std::cout << "Enter filename template (e.g. %(title)s or %(artist)s - %(title)s): ";
            std::string tmpl = ReadLineTrimmed();
            if (!tmpl.empty()) {
                settings.filename_template = tmpl;
                SettingsManager::Save(settings);
            }
        } else if (choice == "3") {
            settings.strip_quality_tags = !settings.strip_quality_tags;
            SettingsManager::Save(settings);
        } else if (choice == "4") {
            std::cout << "Enter custom artist (leave empty for source default): ";
            settings.custom_artist = ReadLineTrimmed();
            SettingsManager::Save(settings);
        } else if (choice == "5") {
            std::cout << "Enter custom album (leave empty for source default): ";
            settings.custom_album = ReadLineTrimmed();
            SettingsManager::Save(settings);
        } else if (choice == "6") {
            settings.prevent_duplicates = !settings.prevent_duplicates;
            SettingsManager::Save(settings);
        } else if (choice == "7") {
            settings.embed_metadata = !settings.embed_metadata;
            SettingsManager::Save(settings);
        } else if (choice == "8") {
            settings.embed_thumbnail = !settings.embed_thumbnail;
            SettingsManager::Save(settings);
        } else if (choice == "9") {
            settings.auto_start = !settings.auto_start;
            SystemIntegration::SetAutoStart(settings.auto_start);
            SettingsManager::Save(settings);
        } else if (choice == "10") {
            settings.background_service = !settings.background_service;
            SystemIntegration::SetBackgroundService(settings.background_service);
            SettingsManager::Save(settings);
        } else if (choice == "11") {
            auto deps = DependencyManager::CheckAll();
            std::cout << "\n--- Dependencies ---\n";
            for (const auto& d : deps) {
                std::cout << "  " << std::left << std::setw(10) << d.name << " : "
                          << (d.found ? ("Found (" + d.version + ")") : ("Missing - " + d.install_hint)) << "\n";
            }
        } else if (choice == "12" || choice.empty()) {
            break;
        }
    }
}

} /* namespace */

void CliApp::PrintHelp() {
    std::cout << "MusicDownloader v" << MUSICDL_VERSION << " - Cross-platform audio downloader (yt-dlp + FFmpeg)\n\n"
              << "Usage:\n"
              << "  musicdl                              Launch interactive menu\n"
              << "  musicdl download <URL> [URL2 ...]    Download one or more tracks\n"
              << "  musicdl playlist <URL>               Download an entire playlist\n"
              << "  musicdl network                      Show Cloudflare WARP and network info\n"
              << "  musicdl history                      Show download history\n"
              << "  musicdl update                       Update yt-dlp\n"
              << "  musicdl --output <DIR> ...           Override output directory\n"
              << "  musicdl --version                    Show version\n"
              << "  musicdl --help                       Show this help message\n\n"
              << "Note: Download only content you are authorized to download.\n";
}

void CliApp::PrintVersion() {
    std::cout << "MusicDownloader " << MUSICDL_VERSION << "\n";
}

int CliApp::RunDownload(const std::vector<std::string>& urls, bool is_playlist, const std::string& output_dir) {
    if (urls.empty()) {
        std::cerr << "Error: No URL provided.\n";
        return 1;
    }

    AppSettings settings = SettingsManager::Load();
    if (!output_dir.empty()) {
        settings.output_dir = output_dir;
    }

    auto ytdlp = DependencyManager::CheckYtDlp();
    auto ffmpeg = DependencyManager::CheckFfmpeg();
    if (!ytdlp.found || !ffmpeg.found) {
        std::cerr << "Missing required dependencies:\n" << DependencyManager::GetInstallGuidance() << "\n";
        return 1;
    }

    Downloader downloader(settings);
    int failures = 0;

    downloader.SetTaskCallback([&](const DownloadTask& task) {
        if (task.status == DownloadStatus::Downloading) {
            std::cout << "\r[" << std::fixed << std::setprecision(1) << std::setw(5) << task.progress_percent << "%] "
                      << (task.speed.empty() ? "..." : task.speed)
                      << " | Size: " << (task.file_size.empty() ? "?" : task.file_size)
                      << " | ETA: " << (task.eta.empty() ? "--:--" : task.eta)
                      << "    " << std::flush;
        } else if (task.status == DownloadStatus::Converting) {
            std::cout << "\r[99.0%] Converting to 320 kbps MP3 & embedding metadata...          " << std::flush;
        } else if (task.status == DownloadStatus::Completed) {
            std::cout << "\r[100.0%] Completed: " << task.title << "                                \n";
        } else if (task.status == DownloadStatus::Skipped) {
            std::cout << "\r[SKIP] Already downloaded: " << task.url << "                         \n";
        } else if (task.status == DownloadStatus::Failed) {
            ++failures;
            std::cout << "\r[FAIL] " << task.url << " (" << task.error_message << ")              \n";
        } else if (task.status == DownloadStatus::Cancelled) {
            std::cout << "\r[CANCELLED] " << task.url << "                                        \n";
        }
    });

    downloader.EnqueueMultiple(urls, is_playlist, settings.output_dir);
    downloader.WaitUntilIdle();
    return failures == 0 ? 0 : 1;
}

int CliApp::RunNetwork() {
    std::cout << "Checking Cloudflare WARP and network information...\n";
    NetworkInfo net = WarpDetector::InspectNetwork();
    std::cout << "\n--- Network Information ---\n"
              << " WARP Status : " << WarpStatusToString(net.warp_status) << "\n"
              << " Trace Field : " << (net.trace_warp.empty() ? "N/A" : net.trace_warp) << "\n"
              << " Public IPv4 : " << net.ipv4 << "\n"
              << " Public IPv6 : " << net.ipv6 << "\n"
              << " Country     : " << net.country << "\n"
              << " ISP         : " << net.isp << "\n";
    if (!net.error_message.empty()) {
        std::cout << " Note        : " << net.error_message << "\n";
    }
    return 0;
}

int CliApp::RunHistory() {
    auto entries = HistoryManager::Load();
    if (entries.empty()) {
        std::cout << "No download history recorded yet.\n";
        return 0;
    }
    std::cout << "\n--- Download History (" << entries.size() << ") ---\n";
    for (const auto& e : entries) {
        std::cout << "[" << e.timestamp << "] [" << e.status << "] " << e.title << "\n"
                  << "    URL: " << e.url << " -> " << e.output_dir << "\n";
    }
    return 0;
}

int CliApp::RunUpdate() {
    std::cout << "Updating yt-dlp...\n";
    bool ok = DependencyManager::UpdateYtDlp([](const std::string& line) {
        std::cout << "  " << line << "\n";
    });
    std::cout << (ok ? "yt-dlp is up to date.\n" : "Failed to update yt-dlp.\n");
    return ok ? 0 : 1;
}

int CliApp::RunInteractive() {
    AppSettings settings = SettingsManager::Load();
    NetworkInfo net = WarpDetector::InspectNetwork();

    while (true) {
        PrintHeader(net, settings);
        std::cout << "[1] Download Music\n"
                  << "[2] Download Playlist\n"
                  << "[3] Network Information\n"
                  << "[4] Download History\n"
                  << "[5] Update yt-dlp\n"
                  << "[6] Settings\n"
                  << "[7] Exit\n\n"
                  << "Select option: ";

        std::string choice = ReadLineTrimmed();
        if (choice == "1") {
            std::cout << "Enter one or more URLs (separated by spaces): ";
            std::string input = ReadLineTrimmed();
            std::istringstream iss(input);
            std::vector<std::string> urls;
            std::string u;
            while (iss >> u) {
                urls.push_back(u);
            }
            if (!urls.empty()) {
                RunDownload(urls, false, settings.output_dir);
            }
        } else if (choice == "2") {
            std::cout << "Enter playlist URL: ";
            std::string url = ReadLineTrimmed();
            if (!url.empty()) {
                RunDownload({url}, true, settings.output_dir);
            }
        } else if (choice == "3") {
            net = WarpDetector::InspectNetwork();
            RunNetwork();
        } else if (choice == "4") {
            RunHistory();
        } else if (choice == "5") {
            RunUpdate();
        } else if (choice == "6") {
            PrintSettingsMenu(settings);
        } else if (choice == "7" || std::cin.eof()) {
            std::cout << "Goodbye.\n";
            break;
        }
    }
    return 0;
}

} /* namespace musicdl */
