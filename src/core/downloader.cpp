#include "musicdl/downloader.hpp"
#include "musicdl/dependencies.hpp"
#include "musicdl/history.hpp"
#include "musicdl/network.hpp"
#include "musicdl/process.hpp"
#include "musicdl/settings.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iomanip>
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

std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::string UrlEncode(const std::string& value) {
    std::ostringstream escaped;
    escaped.fill('0');
    escaped << std::hex;
    for (unsigned char c : value) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            escaped << c;
        } else {
            escaped << std::uppercase << '%' << std::setw(2) << static_cast<int>(c) << std::nouppercase;
        }
    }
    return escaped.str();
}

std::string ExtractJsonField(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) {
        return {};
    }
    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) {
        return {};
    }
    pos = json.find('"', pos + 1);
    if (pos == std::string::npos) {
        return {};
    }
    ++pos;
    std::string out;
    while (pos < json.size()) {
        char c = json[pos++];
        if (c == '\\' && pos < json.size()) {
            char next = json[pos++];
            if (next == '"' || next == '\\' || next == '/') {
                out.push_back(next);
            }
        } else if (c == '"') {
            break;
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::vector<std::string> Split(const std::string& s, char delim) {
    std::vector<std::string> parts;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, delim)) {
        parts.push_back(Trim(item));
    }
    return parts;
}

std::string DeriveYouTubeThumb(const std::string& url) {
    auto extract_id = [](const std::string& s, const std::string& marker) -> std::string {
        size_t pos = s.find(marker);
        if (pos == std::string::npos) return {};
        pos += marker.size();
        size_t end = s.find_first_of("&?/#", pos);
        std::string id = (end == std::string::npos) ? s.substr(pos) : s.substr(pos, end - pos);
        return (id.size() == 11) ? id : std::string{};
    };
    std::string id = extract_id(url, "v=");
    if (id.empty()) id = extract_id(url, "youtu.be/");
    if (id.empty()) id = extract_id(url, "/shorts/");
    if (!id.empty()) {
        return "https://i.ytimg.com/vi/" + id + "/mqdefault.jpg";
    }
    return {};
}

} /* namespace */

Downloader::Downloader(const AppSettings& settings)
    : settings_(settings) {
    constexpr int kPoolSize = 10;
    workers_.reserve(kPoolSize);
    for (int i = 0; i < kPoolSize; ++i) {
        workers_.emplace_back(&Downloader::WorkerLoop, this);
    }
}

Downloader::~Downloader() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_worker_ = true;
        for (auto& kv : cancel_flags_) {
            if (kv.second) {
                kv.second->store(true);
            }
        }
    }
    cv_.notify_all();
    for (auto& w : workers_) {
        if (w.joinable()) {
            w.join();
        }
    }
}

void Downloader::UpdateSettings(const AppSettings& settings) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        settings_ = settings;
    }
    cv_.notify_all();
}

void Downloader::SetTaskCallback(TaskCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    task_callback_ = std::move(cb);
}

void Downloader::SetLogCallback(LogCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    log_callback_ = std::move(cb);
}

std::string Downloader::DetectPlatform(const std::string& url) {
    std::string lower = ToLower(url);
    if (lower.find("youtube.com") != std::string::npos || lower.find("youtu.be") != std::string::npos) {
        return "YouTube";
    }
    if (lower.find("open.spotify.com") != std::string::npos || lower.find("spotify.com") != std::string::npos) {
        return "Spotify";
    }
    if (lower.find("facebook.com") != std::string::npos || lower.find("fb.watch") != std::string::npos) {
        return "Facebook";
    }
    if (lower.find("instagram.com") != std::string::npos) {
        return "Instagram";
    }
    if (lower.find("soundcloud.com") != std::string::npos) {
        return "SoundCloud";
    }
    if (lower.find("tiktok.com") != std::string::npos) {
        return "TikTok";
    }
    if (lower.find("bandcamp.com") != std::string::npos) {
        return "Bandcamp";
    }
    if (lower.find("vimeo.com") != std::string::npos) {
        return "Vimeo";
    }
    if (lower.find("twitter.com") != std::string::npos || lower.find("x.com") != std::string::npos) {
        return "X / Twitter";
    }
    return "Web Audio";
}

std::string Downloader::ResolveSourceUrl(const std::string& url, std::string& out_title) {
    std::string lower = ToLower(url);
    if (lower.find("open.spotify.com/track/") != std::string::npos) {
        std::string oembed_url = "https://open.spotify.com/oembed?url=" + UrlEncode(url);
        auto resp = NetworkClient::HttpGet(oembed_url, 6000);
        if (resp.ok) {
            std::string title = ExtractJsonField(resp.body, "title");
            if (!title.empty()) {
                out_title = title;
                return "ytsearch1:" + title + " audio";
            }
        }
    }
    return url;
}

std::vector<Downloader::PlaylistItem> Downloader::ExpandPlaylist(const std::string& playlist_url) {
    std::vector<PlaylistItem> items;
    auto ytdlp = DependencyManager::CheckYtDlp();
    if (!ytdlp.found || playlist_url.empty()) {
        return items;
    }

    auto res = ProcessRunner::Run(ytdlp.path, {
        "--flat-playlist",
        "--yes-playlist",
        "--ignore-errors",
        "--no-warnings",
        "--encoding", "utf-8",
        "--print", "%(webpage_url)s|%(title)s|%(thumbnail)s",
        playlist_url
    });

    if (!res.started) {
        return items;
    }

    std::istringstream iss(res.output);
    std::string line;
    while (std::getline(iss, line)) {
        line = Trim(line);
        if (line.empty()) {
            continue;
        }
        auto parts = Split(line, '|');
        if (parts.empty()) continue;
        std::string track_url = parts[0];
        std::string track_title = (parts.size() >= 2 && parts[1] != "NA") ? parts[1] : "";
        std::string track_thumb = (parts.size() >= 3 && parts[2] != "NA") ? parts[2] : "";
        if (track_thumb.empty()) {
            track_thumb = DeriveYouTubeThumb(track_url);
        }
        if (track_url.rfind("http://", 0) == 0 || track_url.rfind("https://", 0) == 0) {
            items.push_back({track_url, track_title, track_thumb});
        }
    }
    return items;
}

uint64_t Downloader::Enqueue(
    const std::string& url,
    bool is_playlist,
    const std::string& custom_output_dir,
    const std::string& prefilled_title,
    const std::string& prefilled_thumb) {
    std::string clean_url = Trim(url);
    if (clean_url.empty()) {
        return 0;
    }

    DownloadTask task;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        task.id = next_id_++;
        task.url = clean_url;
        task.title = prefilled_title.empty()
            ? ("[" + DetectPlatform(clean_url) + "] " + clean_url)
            : prefilled_title;
        task.thumbnail_url = prefilled_thumb.empty() ? DeriveYouTubeThumb(clean_url) : prefilled_thumb;
        task.output_dir = custom_output_dir.empty() ? settings_.output_dir : custom_output_dir;
        task.is_playlist = is_playlist;
        task.status = DownloadStatus::Queued;
        task.max_retries = settings_.max_retries;

        tasks_.push_back(task);
        queue_.push_back(task.id);
        cancel_flags_[task.id] = std::make_shared<std::atomic<bool>>(false);
    }

    NotifyTask(task);
    cv_.notify_one();
    return task.id;
}

std::vector<uint64_t> Downloader::EnqueueMultiple(
    const std::vector<std::string>& urls,
    bool is_playlist,
    const std::string& custom_output_dir) {
    std::vector<uint64_t> ids;
    for (const auto& url : urls) {
        if (is_playlist) {
            auto tracks = ExpandPlaylist(url);
            if (!tracks.empty()) {
                for (const auto& t : tracks) {
                    uint64_t id = Enqueue(t.url, false, custom_output_dir, t.title, t.thumbnail_url);
                    if (id != 0) {
                        ids.push_back(id);
                    }
                }
                continue;
            }
        }
        uint64_t id = Enqueue(url, is_playlist, custom_output_dir);
        if (id != 0) {
            ids.push_back(id);
        }
    }
    return ids;
}

bool Downloader::CancelTask(uint64_t task_id) {
    DownloadTask snapshot;
    bool updated = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cancel_flags_.find(task_id);
        if (it != cancel_flags_.end() && it->second) {
            it->second->store(true);
        }
        for (auto& t : tasks_) {
            if (t.id == task_id &&
                (t.status == DownloadStatus::Queued ||
                 t.status == DownloadStatus::Downloading ||
                 t.status == DownloadStatus::Converting)) {
                t.status = DownloadStatus::Cancelled;
                snapshot = t;
                updated = true;
                break;
            }
        }
    }
    if (updated) {
        NotifyTask(snapshot);
    }
    return updated;
}

void Downloader::CancelAll() {
    std::vector<DownloadTask> snapshots;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.clear();
        for (auto& kv : cancel_flags_) {
            if (kv.second) {
                kv.second->store(true);
            }
        }
        for (auto& t : tasks_) {
            if (t.status == DownloadStatus::Queued ||
                t.status == DownloadStatus::Downloading ||
                t.status == DownloadStatus::Converting) {
                t.status = DownloadStatus::Cancelled;
                snapshots.push_back(t);
            }
        }
    }
    for (const auto& s : snapshots) {
        NotifyTask(s);
    }
}

bool Downloader::RetryTask(uint64_t task_id) {
    DownloadTask snapshot;
    bool queued = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& t : tasks_) {
            if (t.id == task_id &&
                (t.status == DownloadStatus::Failed || t.status == DownloadStatus::Cancelled)) {
                t.status = DownloadStatus::Queued;
                t.progress_percent = 0.0;
                t.speed.clear();
                t.eta.clear();
                t.error_message.clear();
                t.retries_used = 0;
                cancel_flags_[task_id] = std::make_shared<std::atomic<bool>>(false);
                queue_.push_back(task_id);
                snapshot = t;
                queued = true;
                break;
            }
        }
    }
    if (queued) {
        NotifyTask(snapshot);
        cv_.notify_one();
    }
    return queued;
}

void Downloader::WaitUntilIdle() {
    std::unique_lock<std::mutex> lock(mutex_);
    idle_cv_.wait(lock, [this]() { return queue_.empty() && active_count_ == 0; });
}

std::vector<DownloadTask> Downloader::GetTasks() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return tasks_;
}

bool Downloader::HasActiveTasks() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return active_count_ > 0 || !queue_.empty();
}

void Downloader::NotifyTask(const DownloadTask& task) {
    TaskCallback cb;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        cb = task_callback_;
    }
    if (cb) {
        cb(task);
    }
}

void Downloader::WorkerLoop() {
    while (true) {
        uint64_t task_id = 0;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this]() {
                int limit = std::clamp(settings_.max_concurrent_downloads, 1, 10);
                return stop_worker_ || (!queue_.empty() && active_count_ < limit);
            });
            if (stop_worker_) {
                break;
            }
            task_id = queue_.front();
            queue_.pop_front();
            ++active_count_;
        }

        ProcessTask(task_id);

        {
            std::lock_guard<std::mutex> lock(mutex_);
            --active_count_;
            if (queue_.empty() && active_count_ == 0) {
                idle_cv_.notify_all();
            }
        }
        cv_.notify_one();
    }
}

void Downloader::ParseProgressLine(DownloadTask& task, const std::string& line) {
    const std::string prefix = "MUSICDL_PROGRESS|";
    if (line.rfind(prefix, 0) == 0) {
        auto parts = Split(line.substr(prefix.size()), '|');
        if (parts.size() >= 4) {
            std::string pct = parts[0];
            if (!pct.empty() && pct.back() == '%') {
                pct.pop_back();
            }
            try {
                task.progress_percent = std::clamp(std::stod(pct), 0.0, 100.0);
            } catch (...) {}

            if (parts[1] != "NA" && !parts[1].empty()) {
                task.speed = parts[1];
            }
            if (parts[2] != "NA" && !parts[2].empty()) {
                task.file_size = parts[2];
            }
            if (parts[3] != "NA" && !parts[3].empty()) {
                task.eta = parts[3];
            }
            if (parts.size() >= 5 && parts[4] != "NA" && !parts[4].empty()) {
                task.title = parts[4];
            }
            if (parts.size() >= 6 && parts[5] != "NA" && !parts[5].empty() && task.thumbnail_url.empty()) {
                task.thumbnail_url = parts[5];
            }
        }
        return;
    }

    if (line.find("[ExtractAudio]") != std::string::npos ||
        line.find("[Metadata]") != std::string::npos ||
        line.find("[EmbedThumbnail]") != std::string::npos) {
        task.status = DownloadStatus::Converting;
        task.progress_percent = 99.0;
    } else if (line.find("has already been recorded in the archive") != std::string::npos) {
        task.status = DownloadStatus::Skipped;
        task.progress_percent = 100.0;
    }
}

void Downloader::ProcessTask(uint64_t task_id) {
    DownloadTask task;
    AppSettings cfg;
    std::shared_ptr<std::atomic<bool>> cancel_flag;
    LogCallback log_cb;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        cfg = settings_;
        log_cb = log_callback_;
        cancel_flag = cancel_flags_[task_id];
        for (const auto& t : tasks_) {
            if (t.id == task_id) {
                task = t;
                break;
            }
        }
    }

    if (task.id == 0 || (cancel_flag && cancel_flag->load())) {
        return;
    }

    auto ytdlp = DependencyManager::CheckYtDlp();
    auto ffmpeg = DependencyManager::CheckFfmpeg();
    if (!ytdlp.found || !ffmpeg.found) {
        task.status = DownloadStatus::Failed;
        task.error_message = !ytdlp.found ? "yt-dlp not found in PATH" : "ffmpeg not found in PATH";
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (auto& t : tasks_) {
                if (t.id == task_id) {
                    t = task;
                    break;
                }
            }
        }
        NotifyTask(task);
        return;
    }

    if (!SettingsManager::EnsureOutputDirectory(task.output_dir)) {
        task.status = DownloadStatus::Failed;
        task.error_message = "Failed to create output directory: " + task.output_dir;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (auto& t : tasks_) {
                if (t.id == task_id) {
                    t = task;
                    break;
                }
            }
        }
        NotifyTask(task);
        return;
    }

    if (cfg.prevent_duplicates && !task.is_playlist && HistoryManager::ContainsUrl(task.url)) {
        task.status = DownloadStatus::Skipped;
        task.progress_percent = 100.0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (auto& t : tasks_) {
                if (t.id == task_id) {
                    t = task;
                    break;
                }
            }
        }
        NotifyTask(task);
        return;
    }

    std::string resolved_title;
    task.resolved_source = ResolveSourceUrl(task.url, resolved_title);
    if (!resolved_title.empty()) {
        task.title = resolved_title;
    }

    std::string tmpl = cfg.filename_template.empty() ? "%(title)s" : cfg.filename_template;
    if (tmpl.find(".%(ext)s") == std::string::npos) {
        tmpl += ".%(ext)s";
    }
    std::string out_template = (std::filesystem::u8path(task.output_dir) / tmpl).u8string();
    std::vector<std::string> args;
    if (cfg.media_type == "video") {
        std::string fmt_sel = "bestvideo+bestaudio/best";
        if (cfg.video_quality == "2160p") {
            fmt_sel = "bestvideo[height<=2160]+bestaudio/best[height<=2160]/best";
        } else if (cfg.video_quality == "1440p") {
            fmt_sel = "bestvideo[height<=1440]+bestaudio/best[height<=1440]/best";
        } else if (cfg.video_quality == "1080p") {
            fmt_sel = "bestvideo[height<=1080]+bestaudio/best[height<=1080]/best";
        } else if (cfg.video_quality == "720p") {
            fmt_sel = "bestvideo[height<=720]+bestaudio/best[height<=720]/best";
        } else if (cfg.video_quality == "480p") {
            fmt_sel = "bestvideo[height<=480]+bestaudio/best[height<=480]/best";
        } else if (cfg.video_quality == "360p") {
            fmt_sel = "bestvideo[height<=360]+bestaudio/best[height<=360]/best";
        }
        args.push_back("-f");
        args.push_back(fmt_sel);
        args.push_back("--merge-output-format");
        args.push_back(cfg.video_format.empty() ? "mp4" : cfg.video_format);
    } else {
        args.push_back("-x");
        args.push_back("--audio-format");
        args.push_back(cfg.audio_format.empty() ? "mp3" : cfg.audio_format);
        args.push_back("--audio-quality");
        args.push_back(std::to_string(cfg.audio_bitrate_kbps) + "K");
    }

    args.insert(args.end(), {
        "--continue",
        "--part",
        "--concurrent-fragments", "4",
        "--fragment-retries", "10",
        "--retries", "10",
        "--newline",
        "--no-color",
        "--encoding", "utf-8",
        "--ignore-errors",
        "--progress-template",
        "download:MUSICDL_PROGRESS|%(progress._percent_str)s|%(progress._speed_str)s|%(progress._total_bytes_str)s|%(progress._eta_str)s|%(info.title)s|%(info.thumbnail)s",
        "-o", out_template
    });

    if (cfg.strip_quality_tags) {
        args.push_back("--replace-in-metadata");
        args.push_back("title");
        args.push_back("(?i)\\s*[\\(\\[](320k|320kbps|128k|256k|mp3|hq|hd|official\\s+(music\\s+)?video|official\\s+audio|lyrics?|audio)[\\)\\]]");
        args.push_back("");
    }

    if (task.is_playlist) {
        args.push_back("--yes-playlist");
    } else {
        args.push_back("--no-playlist");
    }

    if (cfg.embed_metadata) {
        args.push_back("--embed-metadata");
    }
    if (cfg.embed_thumbnail && cfg.audio_format != "wav") {
        args.push_back("--embed-thumbnail");
    }

    if (cfg.download_subtitles) {
        std::string lang = cfg.subtitle_lang.empty() ? "en" : cfg.subtitle_lang;
        args.push_back("--write-subs");
        args.push_back("--write-auto-subs");
        args.push_back("--sub-langs");
        args.push_back(lang);
        args.push_back("--convert-subs");
        args.push_back("srt");
        if (cfg.media_type == "video") {
            args.push_back("--embed-subs");
        }
    }

    std::string ff_meta;
    auto append_meta = [&](const std::string& key, const std::string& val) {
        if (!val.empty()) {
            if (!ff_meta.empty()) {
                ff_meta += " ";
            }
            ff_meta += "-metadata " + key + "=\"" + val + "\"";
        }
    };
    append_meta("artist", cfg.custom_artist);
    append_meta("album", cfg.custom_album);
    append_meta("genre", cfg.custom_genre);
    append_meta("date", cfg.custom_year);
    if (!ff_meta.empty()) {
        args.push_back("--postprocessor-args");
        args.push_back("Metadata:" + ff_meta);
    }

    if (cfg.prevent_duplicates) {
        args.push_back("--download-archive");
        args.push_back(SettingsManager::GetArchivePath());
    }

    args.push_back(task.resolved_source);

    int attempts = std::max(1, task.max_retries + 1);
    for (int attempt = 0; attempt < attempts; ++attempt) {
        if (cancel_flag && cancel_flag->load()) {
            task.status = DownloadStatus::Cancelled;
            break;
        }

        task.status = DownloadStatus::Downloading;
        task.retries_used = attempt;
        task.error_message.clear();
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (auto& t : tasks_) {
                if (t.id == task_id) {
                    t = task;
                    break;
                }
            }
        }
        NotifyTask(task);

        bool skipped_in_archive = false;
        auto res = ProcessRunner::Run(
            ytdlp.path,
            args,
            [&](const std::string& line) {
                if (log_cb) {
                    log_cb(task_id, line);
                }
                ParseProgressLine(task, line);
                if (task.status == DownloadStatus::Skipped) {
                    skipped_in_archive = true;
                }
                {
                    std::lock_guard<std::mutex> lock(mutex_);
                    for (auto& t : tasks_) {
                        if (t.id == task_id) {
                            t = task;
                            break;
                        }
                    }
                }
                NotifyTask(task);
            },
            cancel_flag.get());

        if (res.cancelled || (cancel_flag && cancel_flag->load())) {
            task.status = DownloadStatus::Cancelled;
            break;
        }

        if (skipped_in_archive) {
            task.status = DownloadStatus::Skipped;
            task.progress_percent = 100.0;
            break;
        }

        if (res.started && res.exit_code == 0) {
            task.status = DownloadStatus::Completed;
            task.progress_percent = 100.0;
            task.eta = "00:00";
            break;
        }

        task.status = DownloadStatus::Failed;
        task.error_message = "yt-dlp exited with code " + std::to_string(res.exit_code);
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& t : tasks_) {
            if (t.id == task_id) {
                t = task;
                break;
            }
        }
    }

    HistoryEntry entry;
    entry.timestamp = HistoryManager::CurrentTimestamp();
    entry.url = task.url;
    entry.title = task.title;
    entry.output_dir = task.output_dir;
    entry.status = DownloadStatusToString(task.status);
    HistoryManager::Append(entry);

    NotifyTask(task);
}

} /* namespace musicdl */
