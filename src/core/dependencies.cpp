#include "musicdl/dependencies.hpp"
#include "musicdl/process.hpp"

#include <sstream>

namespace musicdl {

namespace {

std::string FirstLine(const std::string& text) {
    size_t pos = text.find_first_of("\r\n");
    std::string line = (pos == std::string::npos) ? text : text.substr(0, pos);
    while (!line.empty() && (line.back() == ' ' || line.back() == '\t')) {
        line.pop_back();
    }
    return line;
}

} /* namespace */

DependencyInfo DependencyManager::CheckYtDlp() {
    DependencyInfo info;
    info.name = "yt-dlp";
#ifdef _WIN32
    info.install_hint = "winget install yt-dlp.yt-dlp  (or place yt-dlp.exe in PATH)";
#elif defined(__APPLE__)
    info.install_hint = "brew install yt-dlp";
#else
    info.install_hint = "sudo apt install yt-dlp  (or pipx install yt-dlp)";
#endif
    info.path = ProcessRunner::FindExecutable("yt-dlp");
    if (!info.path.empty()) {
        auto res = ProcessRunner::Run(info.path, {"--version"});
        if (res.started && res.exit_code == 0) {
            info.found = true;
            info.version = FirstLine(res.output);
        }
    }
    return info;
}

DependencyInfo DependencyManager::CheckFfmpeg() {
    DependencyInfo info;
    info.name = "ffmpeg";
#ifdef _WIN32
    info.install_hint = "winget install Gyan.FFmpeg  (or place ffmpeg.exe in PATH)";
#elif defined(__APPLE__)
    info.install_hint = "brew install ffmpeg";
#else
    info.install_hint = "sudo apt install ffmpeg";
#endif
    info.path = ProcessRunner::FindExecutable("ffmpeg");
    if (!info.path.empty()) {
        auto res = ProcessRunner::Run(info.path, {"-version"});
        if (res.started && res.exit_code == 0) {
            info.found = true;
            info.version = FirstLine(res.output);
        }
    }
    return info;
}

DependencyInfo DependencyManager::CheckWarpCli() {
    DependencyInfo info;
    info.name = "warp-cli";
    info.install_hint = "Optional: install Cloudflare WARP from https://one.one.one.one/";
    info.path = ProcessRunner::FindExecutable("warp-cli");
    if (!info.path.empty()) {
        auto res = ProcessRunner::Run(info.path, {"--version"});
        if (res.started && res.exit_code == 0) {
            info.found = true;
            info.version = FirstLine(res.output);
        }
    }
    return info;
}

std::vector<DependencyInfo> DependencyManager::CheckAll() {
    return {CheckYtDlp(), CheckFfmpeg(), CheckWarpCli()};
}

bool DependencyManager::UpdateYtDlp(const std::function<void(const std::string&)>& on_output) {
    std::string path = ProcessRunner::FindExecutable("yt-dlp");
    if (path.empty()) {
        if (on_output) {
            on_output("yt-dlp was not found in PATH.");
        }
        return false;
    }
    auto res = ProcessRunner::Run(path, {"-U"}, on_output);
    return res.started && res.exit_code == 0;
}

std::string DependencyManager::GetInstallGuidance() {
    std::ostringstream oss;
    oss << "Required dependencies:\n"
        << "  1. yt-dlp  : https://github.com/yt-dlp/yt-dlp/releases\n"
        << "  2. FFmpeg  : https://ffmpeg.org/download.html\n\n"
        << "Quick install:\n"
        << "  Windows : winget install yt-dlp.yt-dlp Gyan.FFmpeg\n"
        << "  macOS   : brew install yt-dlp ffmpeg\n"
        << "  Linux   : sudo apt install yt-dlp ffmpeg  (or use your distro package manager)\n";
    return oss.str();
}

} /* namespace musicdl */
