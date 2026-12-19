#pragma once

#include "musicdl/types.hpp"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace musicdl {

class Downloader {
public:
    using TaskCallback = std::function<void(const DownloadTask&)>;
    using LogCallback = std::function<void(uint64_t, const std::string&)>;

    explicit Downloader(const AppSettings& settings);
    ~Downloader();

    Downloader(const Downloader&) = delete;
    Downloader& operator=(const Downloader&) = delete;

    void UpdateSettings(const AppSettings& settings);
    void SetTaskCallback(TaskCallback cb);
    void SetLogCallback(LogCallback cb);

    /* Enqueues a single URL or playlist and returns the assigned task ID. */
    uint64_t Enqueue(
        const std::string& url,
        bool is_playlist = false,
        const std::string& custom_output_dir = "",
        const std::string& prefilled_title = "",
        const std::string& prefilled_thumb = "");
    std::vector<uint64_t> EnqueueMultiple(const std::vector<std::string>& urls, bool is_playlist = false, const std::string& custom_output_dir = "");

    /* Extracts individual {url, title, thumbnail_url} entries from a playlist URL using yt-dlp --flat-playlist. */
    struct PlaylistItem {
        std::string url;
        std::string title;
        std::string thumbnail_url;
    };
    static std::vector<PlaylistItem> ExpandPlaylist(const std::string& playlist_url);

    bool CancelTask(uint64_t task_id);
    void CancelAll();
    bool RetryTask(uint64_t task_id);

    /* Blocks until all queued and active tasks finish. Useful for CLI commands. */
    void WaitUntilIdle();

    std::vector<DownloadTask> GetTasks() const;
    bool HasActiveTasks() const;

    /* Detects platform name for UI display (YouTube, Spotify, Facebook, Instagram, etc.). */
    static std::string DetectPlatform(const std::string& url);

    /* Resolves Spotify oEmbed metadata into a yt-dlp search query when applicable. */
    static std::string ResolveSourceUrl(const std::string& url, std::string& out_title);

private:
    void WorkerLoop();
    void ProcessTask(uint64_t task_id);
    void ParseProgressLine(DownloadTask& task, const std::string& line);
    void NotifyTask(const DownloadTask& task);

    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::condition_variable idle_cv_;

    AppSettings settings_;
    TaskCallback task_callback_;
    LogCallback log_callback_;

    uint64_t next_id_ = 1;
    std::deque<uint64_t> queue_;
    std::vector<DownloadTask> tasks_;
    std::unordered_map<uint64_t, std::shared_ptr<std::atomic<bool>>> cancel_flags_;

    bool stop_worker_ = false;
    int active_count_ = 0;
    std::vector<std::thread> workers_;
};

} /* namespace musicdl */
