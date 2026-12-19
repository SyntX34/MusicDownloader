# MusicDownloader

A cross-platform C++17 audio downloader with a modern Qt desktop GUI and an interactive/scriptable CLI sharing a single native backend powered by `yt-dlp` and `FFmpeg`.

> **Authorized Use Only:** Use MusicDownloader only to download audio content that you own or are legally authorized to download.

## Features

- **Multi-Platform Audio Downloads:** Supports YouTube, Spotify (track metadata resolved via oEmbed), Facebook, Instagram, SoundCloud, TikTok, Bandcamp, Vimeo, X/Twitter, and other `yt-dlp`-supported sources.
- **320 kbps MP3 Output:** Extracts audio and converts to 320 kbps MP3 with FFmpeg, preserving artist, title, album metadata, and embedded cover artwork when available.
- **Playlists & Batch Queue:** Supports single tracks, full playlists, and multiple URLs without restarting, with real-time progress, speed, file size, ETA, cancellation, and retries.
- **Duplicate Prevention:** Tracks completed downloads in a persistent archive and history file to avoid re-downloading existing tracks.
- **Cloudflare WARP & Network Dashboard:** Read-only detection via local `warp-cli` (when installed) and Cloudflare's trace endpoint (`https://www.cloudflare.com/cdn-cgi/trace`), plus public IPv4/IPv6, approximate country, and ISP. Never modifies VPN, DNS, or proxy settings.
- **Modern Qt GUI & Standalone CLI:** Dark/light themes, sidebar navigation, responsive layout, and independent CMake build flags (`-DBUILD_GUI=OFF` builds the CLI with zero Qt dependency).
- **Safe Process Execution:** Launches external tools directly via `CreateProcessW` (Windows) and `fork`/`execvp` (Linux/macOS) with full Unicode path support and zero shell concatenation.

## Audio Quality Note

MusicDownloader defaults to **MP3 at 320 kbps**. Note that transcoding a lower-bitrate source stream (for example, 128 kbps AAC or Opus) into a 320 kbps MP3 does **not** restore lost frequencies or improve the original source audio quality; it only avoids further perceptible compression loss during conversion.

## Prerequisites

Runtime dependencies (auto-detected from `PATH`):
- **yt-dlp**: `winget install yt-dlp.yt-dlp` (Windows) | `brew install yt-dlp` (macOS) | `sudo apt install yt-dlp` (Linux)
- **FFmpeg**: `winget install Gyan.FFmpeg` (Windows) | `brew install ffmpeg` (macOS) | `sudo apt install ffmpeg` (Linux)
- **Cloudflare WARP CLI** *(optional)*: `warp-cli` from [1.1.1.1](https://one.one.one.one/)

Build dependencies:
- CMake 3.16+
- C++17 compiler (MSVC, MinGW-w64, GCC, or Clang)
- Qt 6 (64-bit) or Qt 5.15 (32-bit and 64-bit) — *optional if building CLI-only*
- `libcurl` *(optional on Linux/macOS; falls back to `curl` binary if absent)*

## Build Instructions

### CLI-Only Build (No Qt Required)

```bash
cmake -S . -B build-cli -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF -DBUILD_CLI=ON
cmake --build build-cli --config Release
```

### Windows x64 (MSVC + Qt 6)

```powershell
cmake -S . -B build-win64 -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_PREFIX_PATH="C:\Qt\6.7.2\msvc2019_64"
cmake --build build-win64 --config Release
```

### Windows x86 / 32-bit (MSVC + Qt 5.15)

```powershell
cmake -S . -B build-win32 -G "Visual Studio 17 2022" -A Win32 `
  -DCMAKE_PREFIX_PATH="C:\Qt\5.15.2\msvc2019"
cmake --build build-win32 --config Release
```

### Linux x64

```bash
sudo apt update && sudo apt install -y build-essential cmake qt6-base-dev libcurl4-openssl-dev
cmake -S . -B build-linux64 -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux64 -j$(nproc)
```

### Linux x86 / 32-bit

```bash
sudo apt update && sudo apt install -y g++-multilib cmake qtbase5-dev:i386 libcurl4-openssl-dev:i386
cmake -S . -B build-linux32 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS="-m32" -DCMAKE_EXE_LINKER_FLAGS="-m32"
cmake --build build-linux32 -j$(nproc)
```

### macOS (Intel x86_64 & Apple Silicon arm64)

```bash
brew install cmake qt@6
cmake -S . -B build-macos -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)"
cmake --build build-macos -j$(sysctl -n hw.ncpu)
```

For a universal binary (Intel + Apple Silicon, requires universal Qt):

```bash
cmake -S . -B build-macos-universal -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64" \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)"
cmake --build build-macos-universal -j$(sysctl -n hw.ncpu)
```

## Platform & 32-Bit Limitations

- **Qt 6 vs Qt 5:** Official Qt 6 prebuilt binaries are 64-bit only on Windows, Linux, and macOS. For 32-bit (x86) GUI builds, `CMakeLists.txt` automatically falls back to **Qt 5.15**.
- **FFmpeg on 32-bit:** Official 32-bit Windows/Linux FFmpeg builds are increasingly rare; users on 32-bit systems should install FFmpeg from their distribution's 32-bit repository or archived 32-bit builds.
- **macOS:** Modern macOS versions dropped 32-bit support; Intel (`x86_64`) and Apple Silicon (`arm64`) 64-bit builds are supported.

## Parallel Downloads & Hardware/Network Auto-Benchmark

MusicDownloader runs a multi-threaded download worker pool supporting **1 to 10 simultaneous downloads** (plus 4 concurrent fragment connections per download for IDM-style speed and resumable recovery):

- **Automatic Hardware Tuning:** On first launch, MusicDownloader inspects CPU cores and system RAM to pick a safe default concurrency level.
- **Full Benchmark & Auto-Configure:** Click **Benchmark & Auto-Set** in GUI **Settings** (or run `musicdl benchmark` / Settings option `[15]` in CLI) to measure CPU cores, RAM, and live download throughput (Mbps) and automatically set the optimal `max_concurrent_downloads` (1–10).
- **Manual Override:** Adjust `Concurrent Downloads` anytime in GUI Settings, CLI Settings, or per command with `-j` / `--jobs`:
  ```bash
  musicdl download "URL1" "URL2" "URL3" --jobs 8
  musicdl benchmark
  ```

## Clean Filenames & Metadata Controls

Unlike downloader apps that pollute filenames with `320k`, `[320kbps]`, or `(Official Video)` suffixes, MusicDownloader gives you full control in both the GUI **Settings** page and CLI settings menu:

- **Filename Template:** Defaults to `%(title)s` (produces clean `Song Name.mp3`). Customize with any `yt-dlp` field such as `%(artist)s - %(title)s` or `%(album)s/%(title)s`.
- **Strip Quality & Video Junk Tags:** Enabled by default (`strip_quality_tags=true`) to strip `(320k)`, `[320kbps]`, `(Official Video)`, `(Official Audio)`, `[HQ]`, etc. from track titles.
- **Custom Metadata Overrides:** Optionally override `Artist`, `Album`, `Genre`, and `Year` ID3 tags per configuration, or leave them empty to preserve the original source metadata and cover artwork.

## System Startup, Background Service & Auth

All system integration features are user-scoped (no administrator privileges required) and configurable directly inside the GUI **Settings** page:

- **Auto-Start on Login:** Registers in `HKCU\...\Run` (Windows), `~/.config/autostart/musicdownloader.desktop` (Linux), or `~/Library/LaunchAgents/com.syntx34.musicdownloader.plist` (macOS).
- **User Background Service:** Launches minimized (`--minimized`) or installs a user-level systemd unit (`packaging/linux/musicdownloader.service`).
- **System Authentication:** Optional OS-level user credential verification (`CredUIPromptForWindowsCredentialsW` on Windows) before modifying protected settings.

## Process Viewer & Memory Management

The Qt GUI includes a built-in **Process Viewer** page showing live per-second metrics for `MusicDownloader` and any active helper processes (`yt-dlp`, `ffmpeg`):
- Private memory, working set (in RAM with shared), CPU %, thread count, handles, commit size, peak RAM, and uptime.
- Live 1-minute Memory and CPU sparkline graphs using fixed-size 60-sample ring buffers (strictly bounded memory, zero leaks).
- **Free unused memory** button (plus automatic idle trimming) to hand unused heap/working-set pages back to the OS (`EmptyWorkingSet` / `_heapmin` on Windows, `malloc_trim` on Linux).

## C++17 Public API & Examples

Link against `musicdl_core` and include `<musicdl/api.hpp>` to embed the downloader, WARP detector, process monitor, and settings manager in your own C++17 application.

```cpp
#include "musicdl/api.hpp"
#include <iostream>

int main() {
    musicdl::AppSettings settings = musicdl::SettingsManager::Load();
    settings.output_dir = "./Music";
    settings.filename_template = "%(artist)s - %(title)s";
    settings.strip_quality_tags = true;   /* No "320k" or "(Official Video)" junk */
    settings.custom_album = "My Playlist";

    musicdl::NetworkInfo net = musicdl::WarpDetector::InspectNetwork();
    std::cout << "WARP: " << musicdl::WarpStatusToString(net.warp_status)
              << " | IPv4: " << net.ipv4 << "\n";

    musicdl::Downloader downloader(settings);
    downloader.SetTaskCallback([](const musicdl::DownloadTask& task) {
        if (task.status == musicdl::DownloadStatus::Completed) {
            std::cout << "Done: " << task.title << "\n";
        }
    });

    downloader.Enqueue("https://www.youtube.com/watch?v=dQw4w9WgXcQ", false);
    downloader.WaitUntilIdle();
    return 0;
}
```

Build the included examples:

```bash
cmake -S . -B build-cli -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF -DBUILD_EXAMPLES=ON
cmake --build build-cli --parallel
```

Included examples in `examples/`:
- [`examples/basic_download.cpp`](examples/basic_download.cpp) — Single-track download with custom filename template (`%(artist)s - %(title)s`), clean title stripping, custom album metadata, and live progress callback.
- [`examples/batch_and_warp.cpp`](examples/batch_and_warp.cpp) — Dependency checks, Cloudflare WARP / IP inspection, and batch multi-URL queueing.

## Packaging & Windows `.exe` Installer

- **Windows `.exe` Installer (Inno Setup):**
  1. Build `musicdl.exe` and `musicdl-gui.exe` (both embed `resources/app.rc` with the `SyntX34` developer/copyright metadata and `resources/icons/app_icon.ico`).
  2. Run `windeployqt` on `musicdl-gui.exe` and place binaries in `dist/windows-x64/`.
  3. Compile [`installer/windows/MusicDownloader.iss`](installer/windows/MusicDownloader.iss) with Inno Setup (`iscc installer/windows/MusicDownloader.iss`) to generate `dist/installer/MusicDownloader-Setup-1.0.0.exe`.
- **Linux:** Package `musicdl` and `musicdl-gui` into a tarball or AppImage, and optionally install [`packaging/linux/musicdownloader.service`](packaging/linux/musicdownloader.service) to `~/.config/systemd/user/`.
- **macOS:** Run `macdeployqt build-macos/musicdl-gui.app -dmg` to produce a distributable `.dmg`.

## VS Code Workspace

This repository includes ready-to-use VS Code workspace files under `.vscode/`:
- `settings.json` — C++17 defaults and save-safety (`editor.formatOnSave: false`).
- `extensions.json` — Recommended C++, CMake, Qt, and Git extensions.
- `tasks.json` — One-click CMake configure & build tasks for CLI + Examples and Full GUI.
- `launch.json` & `c_cpp_properties.json` — Debugger and IntelliSense configurations.

## Usage Examples

### Interactive CLI

```bash
musicdl
```

### Direct CLI Commands

```bash
musicdl download "https://www.youtube.com/watch?v=dQw4w9WgXcQ"
musicdl download "URL1" "URL2" --output ./MySongs
musicdl playlist "https://www.youtube.com/playlist?list=..."
musicdl network
musicdl history
musicdl update
musicdl --help
```

### Desktop GUI

```bash
musicdl-gui
```

## Developer & License

Developed by **SyntX34**.  
Copyright (C) 2026 SyntX34. Released under the [MIT License](LICENSE).
