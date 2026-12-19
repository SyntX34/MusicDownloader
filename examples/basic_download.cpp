/*
 * Example: Basic single-track download using the MusicDownloader C++17 API.
 * Demonstrates clean filename templates (no "320k" tags) and custom artist/album metadata.
 */

#include "musicdl/api.hpp"

#include <iomanip>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: example_basic_download <URL>\n";
        return 1;
    }

    musicdl::AppSettings settings = musicdl::SettingsManager::Load();
    settings.output_dir = "./Music";
    settings.audio_bitrate_kbps = 320;
    settings.filename_template = "%(artist)s - %(title)s";
    settings.strip_quality_tags = true;
    settings.custom_album = "My Custom Collection";

    musicdl::Downloader downloader(settings);
    downloader.SetTaskCallback([](const musicdl::DownloadTask& task) {
        if (task.status == musicdl::DownloadStatus::Downloading) {
            std::cout << "\rProgress: " << std::fixed << std::setprecision(1)
                      << task.progress_percent << "% (" << task.speed << ", ETA " << task.eta << ")   "
                      << std::flush;
        } else if (task.status == musicdl::DownloadStatus::Completed) {
            std::cout << "\nCompleted: " << task.title << "\n";
        } else if (task.status == musicdl::DownloadStatus::Failed) {
            std::cerr << "\nFailed: " << task.error_message << "\n";
        }
    });

    downloader.Enqueue(argv[1], false);
    downloader.WaitUntilIdle();
    return 0;
}
