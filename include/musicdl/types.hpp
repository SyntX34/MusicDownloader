#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace musicdl {

enum class WarpStatus {
    Connected,
    Disconnected,
    Unknown
};

enum class DownloadStatus {
    Queued,
    Downloading,
    Converting,
    Completed,
    Skipped,
    Failed,
    Cancelled
};

struct NetworkInfo {
    WarpStatus warp_status = WarpStatus::Unknown;
    std::string warp_cli_detail;
    std::string trace_warp;
    std::string ipv4;
    std::string ipv6;
    std::string country;
    std::string isp;
    std::string error_message;
    bool refreshed = false;
};

struct DependencyInfo {
    std::string name;
    bool found = false;
    std::string path;
    std::string version;
    std::string install_source;
    std::string install_hint;
};

struct DownloadTask {
    uint64_t id = 0;
    std::string url;
    std::string resolved_source;
    std::string title;
    std::string thumbnail_url;
    std::string output_dir;
    bool is_playlist = false;
    DownloadStatus status = DownloadStatus::Queued;
    double progress_percent = 0.0;
    std::string speed;
    std::string file_size;
    std::string eta;
    std::string error_message;
    int retries_used = 0;
    int max_retries = 2;
};

struct HistoryEntry {
    std::string timestamp;
    std::string url;
    std::string title;
    std::string output_dir;
    std::string status;
};

struct AppSettings {
    std::string output_dir = "./Music";
    std::string media_type = "audio";
    std::string audio_format = "mp3";
    int audio_bitrate_kbps = 320;
    std::string video_format = "mp4";
    std::string video_quality = "1080p";
    bool download_subtitles = false;
    std::string subtitle_lang = "en";
    std::string filename_template = "%(title)s";
    bool strip_quality_tags = true;
    std::string custom_artist;
    std::string custom_album;
    std::string custom_genre;
    std::string custom_year;
    bool prevent_duplicates = true;
    bool embed_metadata = true;
    bool embed_thumbnail = true;
    int max_retries = 2;
    int max_concurrent_downloads = 4;
    int network_refresh_seconds = 60;
    bool auto_start = false;
    bool background_service = false;
    bool require_system_auth = false;
    std::string theme = "dark";
};

inline std::string WarpStatusToString(WarpStatus status) {
    switch (status) {
        case WarpStatus::Connected: return "Connected";
        case WarpStatus::Disconnected: return "Disconnected";
        case WarpStatus::Unknown: return "Unknown";
    }
    return "Unknown";
}

inline std::string DownloadStatusToString(DownloadStatus status) {
    switch (status) {
        case DownloadStatus::Queued: return "Queued";
        case DownloadStatus::Downloading: return "Downloading";
        case DownloadStatus::Converting: return "Converting";
        case DownloadStatus::Completed: return "Completed";
        case DownloadStatus::Skipped: return "Skipped (Duplicate)";
        case DownloadStatus::Failed: return "Failed";
        case DownloadStatus::Cancelled: return "Cancelled";
    }
    return "Unknown";
}

} /* namespace musicdl */
