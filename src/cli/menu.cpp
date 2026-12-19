#include "menu.hpp"

#include "musicdl/benchmark.hpp"
#include "musicdl/dependencies.hpp"
#include "musicdl/downloader.hpp"
#include "musicdl/history.hpp"
#include "musicdl/settings.hpp"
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
    std::string media_summary = (settings.media_type == "video")
        ? ("VIDEO / " + settings.video_format + " / " + settings.video_quality)
        : ("AUDIO / " + settings.audio_format + " / " + std::to_string(settings.audio_bitrate_kbps) + " kbps");
    std::cout << "\n========================================\n"
              << "           MUSIC DOWNLOADER\n"
              << "========================================\n"
              << " WARP Status : " << WarpStatusToString(net.warp_status) << "\n"
              << " Public IPv4 : " << net.ipv4 << "\n"
              << " Public IPv6 : " << ipv6_display << "\n"
              << " Country     : " << net.country << "\n"
              << " Media       : " << media_summary << "\n"
              << " Output      : " << settings.output_dir << "\n"
              << "========================================\n\n";
}

void PrintSettingsMenu(AppSettings& settings) {
    while (true) {
        std::cout << "\n--- Settings ---\n"
                  << "[1]  Output directory     : " << settings.output_dir << "\n"
                  << "[2]  Media mode           : " << settings.media_type << " (audio / video)\n"
                  << "[3]  Audio format         : " << settings.audio_format << " (mp3/m4a/flac/opus/wav/aac/ogg)\n"
                  << "[4]  Audio bitrate (kbps) : " << settings.audio_bitrate_kbps << " (320/256/192/128/96/64)\n"
                  << "[5]  Video format         : " << settings.video_format << " (mp4/mkv/webm/mov)\n"
                  << "[6]  Video quality        : " << settings.video_quality << " (best/2160p/1440p/1080p/720p/480p/360p)\n"
                  << "[7]  Filename template    : " << settings.filename_template << "\n"
                  << "[8]  Strip 320k/junk tags : " << (settings.strip_quality_tags ? "Enabled" : "Disabled") << "\n"
                  << "[9]  Custom Artist tag    : " << (settings.custom_artist.empty() ? "(source default)" : settings.custom_artist) << "\n"
                  << "[10] Custom Album tag     : " << (settings.custom_album.empty() ? "(source default)" : settings.custom_album) << "\n"
                  << "[11] Prevent duplicates   : " << (settings.prevent_duplicates ? "Enabled" : "Disabled") << "\n"
                  << "[12] Download subtitles   : " << (settings.download_subtitles ? "Enabled" : "Disabled") << "\n"
                  << "[13] Subtitle language    : " << settings.subtitle_lang << " (e.g. en, en,es, all)\n"
                  << "[14] Concurrent downloads : " << settings.max_concurrent_downloads << " (1-10)\n"
                  << "[15] Benchmark & auto-set concurrency\n"
                  << "[16] Check dependencies\n"
                  << "[17] Back\n"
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
            settings.media_type = (settings.media_type == "audio") ? "video" : "audio";
            SettingsManager::Save(settings);
        } else if (choice == "3") {
            std::cout << "Enter audio format (mp3, m4a, flac, opus, wav, aac, ogg): ";
            std::string fmt = ReadLineTrimmed();
            if (!fmt.empty()) {
                settings.audio_format = fmt;
                SettingsManager::Save(settings);
            }
        } else if (choice == "4") {
            std::cout << "Enter audio bitrate in kbps (320, 256, 192, 128, 96, 64): ";
            std::string br = ReadLineTrimmed();
            try {
                int v = std::stoi(br);
                if (v >= 32 && v <= 512) {
                    settings.audio_bitrate_kbps = v;
                    SettingsManager::Save(settings);
                }
            } catch (...) {}
        } else if (choice == "5") {
            std::cout << "Enter video format (mp4, mkv, webm, mov): ";
            std::string fmt = ReadLineTrimmed();
            if (!fmt.empty()) {
                settings.video_format = fmt;
                SettingsManager::Save(settings);
            }
        } else if (choice == "6") {
            std::cout << "Enter video quality (best, 2160p, 1440p, 1080p, 720p, 480p, 360p): ";
            std::string q = ReadLineTrimmed();
            if (!q.empty()) {
                settings.video_quality = q;
                SettingsManager::Save(settings);
            }
        } else if (choice == "7") {
            std::cout << "Enter filename template (e.g. %(title)s or %(artist)s - %(title)s): ";
            std::string tmpl = ReadLineTrimmed();
            if (!tmpl.empty()) {
                settings.filename_template = tmpl;
                SettingsManager::Save(settings);
            }
        } else if (choice == "8") {
            settings.strip_quality_tags = !settings.strip_quality_tags;
            SettingsManager::Save(settings);
        } else if (choice == "9") {
            std::cout << "Enter custom artist (leave empty for source default): ";
            settings.custom_artist = ReadLineTrimmed();
            SettingsManager::Save(settings);
        } else if (choice == "10") {
            std::cout << "Enter custom album (leave empty for source default): ";
            settings.custom_album = ReadLineTrimmed();
            SettingsManager::Save(settings);
        } else if (choice == "11") {
            settings.prevent_duplicates = !settings.prevent_duplicates;
            SettingsManager::Save(settings);
        } else if (choice == "12") {
            settings.download_subtitles = !settings.download_subtitles;
            SettingsManager::Save(settings);
        } else if (choice == "13") {
            std::cout << "Enter subtitle language(s) (e.g. en, en,es, hi, ne, all): ";
            std::string lang = ReadLineTrimmed();
            if (!lang.empty()) {
                settings.subtitle_lang = lang;
                SettingsManager::Save(settings);
            }
        } else if (choice == "14") {
            std::cout << "Enter max concurrent downloads (1-10): ";
            std::string val = ReadLineTrimmed();
            try {
                int j = std::stoi(val);
                if (j >= 1 && j <= 10) {
                    settings.max_concurrent_downloads = j;
                    SettingsManager::Save(settings);
                }
            } catch (...) {}
        } else if (choice == "15") {
            std::cout << "Running CPU, RAM, and network benchmark...\n";
            auto bm = SystemBenchmark::Run(true);
            settings.max_concurrent_downloads = bm.recommended_concurrency;
            SettingsManager::Save(settings);
            std::cout << "  " << bm.summary << "\n";
        } else if (choice == "16") {
            auto deps = DependencyManager::CheckAll();
            std::cout << "\n--- Dependencies ---\n";
            for (const auto& d : deps) {
                std::cout << "  " << std::left << std::setw(10) << d.name << " : "
                          << (d.found ? ("Found (" + d.version + ", source: " + d.install_source + ")") : ("Missing - " + d.install_hint)) << "\n";
            }
        } else if (choice == "17" || choice.empty()) {
            break;
        }
    }
}

} /* namespace */

void CliApp::PrintHelp() {
    std::cout << "MusicDownloader v" << MUSICDL_VERSION << " - Cross-platform audio & video downloader (yt-dlp + FFmpeg)\n\n"
              << "Usage:\n"
              << "  musicdl                                Launch interactive menu\n"
              << "  musicdl download <URL> [URL2 ...]      Download audio or video\n"
              << "  musicdl playlist <URL>                 Download an entire playlist\n"
              << "  musicdl network                        Show Cloudflare WARP and network info\n"
              << "  musicdl history                        Show download history\n"
              << "  musicdl update                         Update yt-dlp (auto-detects install source)\n"
              << "  musicdl benchmark                      Benchmark CPU/RAM/network and auto-set concurrency\n\n"
              << "Options:\n"
              << "  --audio | --video                      Select audio or video mode\n"
              << "  --format <ext>                         Audio: mp3/m4a/flac/opus/wav/aac/ogg | Video: mp4/mkv/webm/mov\n"
              << "  --quality <val>                        Audio: 320/256/192/128/96/64 | Video: best/2160p/1440p/1080p/720p/480p/360p\n"
              << "  --subs | --no-subs                     Enable or disable subtitle download (.srt)\n"
              << "  --sub-lang <lang>                      Subtitle language code(s), e.g. en, en,es, all\n"
              << "  -j, --jobs <1-10>                      Max simultaneous downloads (1-10)\n"
              << "  -o, --output <DIR>                     Override output directory\n"
              << "  --version | --help                     Show version or help\n\n"
              << "Note: Download only content you are authorized to download.\n";
}

void CliApp::PrintVersion() {
    std::cout << "MusicDownloader " << MUSICDL_VERSION << "\n";
}

int CliApp::RunBenchmark() {
    std::cout << "Running hardware and network speed benchmark...\n";
    auto bm = SystemBenchmark::Run(true);
    AppSettings settings = SettingsManager::Load();
    settings.max_concurrent_downloads = bm.recommended_concurrency;
    SettingsManager::Save(settings);
    std::cout << bm.summary << "\n";
    std::cout << "Saved max_concurrent_downloads = " << settings.max_concurrent_downloads << "\n";
    return 0;
}

int CliApp::RunDownload(
    const std::vector<std::string>& urls,
    bool is_playlist,
    const std::string& output_dir,
    const std::string& media_type_override,
    const std::string& format_override,
    const std::string& quality_override,
    int subs_override,
    const std::string& sub_lang_override,
    int jobs_override) {
    if (urls.empty()) {
        std::cerr << "Error: No URL provided.\n";
        return 1;
    }

    AppSettings settings = SettingsManager::Load();
    if (!output_dir.empty()) {
        settings.output_dir = output_dir;
    }
    if (!media_type_override.empty()) {
        settings.media_type = media_type_override;
    }
    if (!format_override.empty()) {
        if (settings.media_type == "video") {
            settings.video_format = format_override;
        } else {
            settings.audio_format = format_override;
        }
    }
    if (!quality_override.empty()) {
        if (settings.media_type == "video") {
            settings.video_quality = quality_override;
        } else {
            try { settings.audio_bitrate_kbps = std::stoi(quality_override); } catch (...) {}
        }
    }
    if (subs_override >= 0) {
        settings.download_subtitles = (subs_override == 1);
    }
    if (!sub_lang_override.empty()) {
        settings.subtitle_lang = sub_lang_override;
    }
    if (jobs_override >= 1 && jobs_override <= 10) {
        settings.max_concurrent_downloads = jobs_override;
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
            bool has_list_param = false;
            while (iss >> u) {
                if (u.find("list=") != std::string::npos) {
                    has_list_param = true;
                }
                urls.push_back(u);
            }
            if (!urls.empty()) {
                bool download_playlist = false;
                if (has_list_param) {
                    std::cout << "URL contains a playlist parameter. Download [1] Single track only or [2] Entire playlist? (default 1): ";
                    std::string mode = ReadLineTrimmed();
                    download_playlist = (mode == "2");
                }
                RunDownload(urls, download_playlist, settings.output_dir);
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
