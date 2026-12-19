#include "musicdl/dependencies.hpp"
#include "musicdl/process.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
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

std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::string DetectInstallSourceFromPath(const std::string& exe_path) {
    std::string lower = ToLower(exe_path);
    if (lower.find("pipx") != std::string::npos) return "pipx";
    if (lower.find("/uv/") != std::string::npos || lower.find("\\uv\\") != std::string::npos) return "uv";
    if (lower.find("scoop") != std::string::npos) return "scoop";
    if (lower.find("winget") != std::string::npos) return "winget";
    if (lower.find("chocolatey") != std::string::npos) return "choco";
    if (lower.find("homebrew") != std::string::npos || lower.find("cellar") != std::string::npos || lower.find("linuxbrew") != std::string::npos) return "brew";
    if (lower.find("python") != std::string::npos ||
        lower.find("\\scripts\\") != std::string::npos ||
        lower.find("site-packages") != std::string::npos ||
        lower.find("venv") != std::string::npos ||
        lower.find("conda") != std::string::npos) {
        return "pip";
    }
    return "standalone";
}

bool RunPipUpgrade(const std::string& ytdlp_path, bool is_nightly, const std::function<void(const std::string&)>& on_output) {
    /* Try python next to yt-dlp first (e.g. Scripts/.. -> python.exe), then PATH python/python3/pip. */
    std::vector<std::string> py_candidates;
    std::filesystem::path p = std::filesystem::u8path(ytdlp_path);
    auto parent = p.parent_path();
    auto grand = parent.parent_path();
#ifdef _WIN32
    auto local_py = grand / "python.exe";
    if (std::filesystem::is_regular_file(local_py)) {
        py_candidates.push_back(local_py.u8string());
    }
    auto same_py = parent / "python.exe";
    if (std::filesystem::is_regular_file(same_py)) {
        py_candidates.push_back(same_py.u8string());
    }
    py_candidates.push_back("python");
    py_candidates.push_back("py");
#else
    auto same_py = parent / "python3";
    if (std::filesystem::is_regular_file(same_py)) {
        py_candidates.push_back(same_py.string());
    }
    py_candidates.push_back("python3");
    py_candidates.push_back("python");
#endif

    for (const auto& py : py_candidates) {
        std::string found = ProcessRunner::FindExecutable(py);
        if (found.empty()) {
            continue;
        }
        std::vector<std::string> args = {"-m", "pip", "install", "-U"};
        if (is_nightly) {
            args.push_back("--pre");
        }
        args.push_back("yt-dlp");
        if (on_output) {
            on_output("Detected pip installation. Running: " + py + " -m pip install -U" + (is_nightly ? " --pre" : "") + " yt-dlp");
        }
        auto res = ProcessRunner::Run(found, args, on_output);
        if (res.started && res.exit_code == 0) {
            return true;
        }
    }

    std::string pip = ProcessRunner::FindExecutable("pip");
    if (pip.empty()) {
        pip = ProcessRunner::FindExecutable("pip3");
    }
    if (!pip.empty()) {
        std::vector<std::string> args = {"install", "-U"};
        if (is_nightly) {
            args.push_back("--pre");
        }
        args.push_back("yt-dlp");
        auto res = ProcessRunner::Run(pip, args, on_output);
        return res.started && res.exit_code == 0;
    }
    return false;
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
        info.install_source = DetectInstallSourceFromPath(info.path);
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
        info.install_source = DetectInstallSourceFromPath(info.path);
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
        info.install_source = "system";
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
    DependencyInfo info = CheckYtDlp();
    if (!info.found || info.path.empty()) {
        if (on_output) {
            on_output("yt-dlp was not found in PATH.");
        }
        return false;
    }

    if (on_output) {
        on_output("Detected yt-dlp source: " + info.install_source + " (" + info.path + ")");
    }

    auto run_pkg_mgr = [&](const std::string& bin, const std::vector<std::string>& args) -> bool {
        std::string found = ProcessRunner::FindExecutable(bin);
        if (found.empty()) {
            return false;
        }
        auto res = ProcessRunner::Run(found, args, on_output);
        return res.started && res.exit_code == 0;
    };

    if (info.install_source == "pip") {
        bool is_nightly = (ToLower(info.version).find("nightly") != std::string::npos);
        return RunPipUpgrade(info.path, is_nightly, on_output);
    }
    if (info.install_source == "pipx") {
        return run_pkg_mgr("pipx", {"upgrade", "yt-dlp"});
    }
    if (info.install_source == "uv") {
        return run_pkg_mgr("uv", {"tool", "upgrade", "yt-dlp"});
    }
    if (info.install_source == "scoop") {
        return run_pkg_mgr("scoop", {"update", "yt-dlp"});
    }
    if (info.install_source == "winget") {
        return run_pkg_mgr("winget", {"upgrade", "yt-dlp.yt-dlp"});
    }
    if (info.install_source == "choco") {
        return run_pkg_mgr("choco", {"upgrade", "yt-dlp", "-y"});
    }
    if (info.install_source == "brew") {
        return run_pkg_mgr("brew", {"upgrade", "yt-dlp"});
    }

    /* Standalone binary: try built-in yt-dlp -U, and fall back to pip/brew if yt-dlp reports a package manager. */
    auto res = ProcessRunner::Run(info.path, {"-U"}, on_output);
    if (res.started && res.exit_code == 0) {
        return true;
    }

    std::string lower_out = ToLower(res.output);
    if (lower_out.find("pip") != std::string::npos || lower_out.find("pypi") != std::string::npos) {
        bool is_nightly = (lower_out.find("nightly") != std::string::npos);
        return RunPipUpgrade(info.path, is_nightly, on_output);
    }
    if (lower_out.find("homebrew") != std::string::npos || lower_out.find("brew") != std::string::npos) {
        return run_pkg_mgr("brew", {"upgrade", "yt-dlp"});
    }
    return false;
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
