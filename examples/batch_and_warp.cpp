/*
 * Example: Check Cloudflare WARP status, verify dependencies, and enqueue multiple URLs.
 */

#include "musicdl/api.hpp"

#include <iostream>
#include <vector>

int main(int argc, char* argv[]) {
    std::cout << "=== Dependencies ===\n";
    for (const auto& dep : musicdl::DependencyManager::CheckAll()) {
        std::cout << "  " << dep.name << ": "
                  << (dep.found ? dep.version : ("MISSING (" + dep.install_hint + ")")) << "\n";
    }

    std::cout << "\n=== Cloudflare WARP & Network ===\n";
    musicdl::NetworkInfo net = musicdl::WarpDetector::InspectNetwork();
    std::cout << "  WARP Status : " << musicdl::WarpStatusToString(net.warp_status) << "\n"
              << "  Public IPv4 : " << net.ipv4 << "\n"
              << "  Public IPv6 : " << net.ipv6 << "\n"
              << "  Country     : " << net.country << "\n"
              << "  ISP         : " << net.isp << "\n";

    if (argc < 2) {
        std::cout << "\nPass one or more URLs as arguments to enqueue batch downloads.\n";
        return 0;
    }

    std::vector<std::string> urls;
    for (int i = 1; i < argc; ++i) {
        urls.emplace_back(argv[i]);
    }

    musicdl::AppSettings settings = musicdl::SettingsManager::Load();
    musicdl::Downloader downloader(settings);
    downloader.SetTaskCallback([](const musicdl::DownloadTask& task) {
        if (task.status == musicdl::DownloadStatus::Completed ||
            task.status == musicdl::DownloadStatus::Failed ||
            task.status == musicdl::DownloadStatus::Skipped) {
            std::cout << "[" << musicdl::DownloadStatusToString(task.status) << "] "
                      << task.title << "\n";
        }
    });

    downloader.EnqueueMultiple(urls, false);
    downloader.WaitUntilIdle();
    return 0;
}
