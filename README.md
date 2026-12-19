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

## Packaging

- **Windows:** Run `windeployqt build-win64/Release/musicdl-gui.exe` to bundle Qt DLLs alongside `musicdl.exe` and `musicdl-gui.exe`, then zip the folder.
- **Linux:** Package `musicdl` and `musicdl-gui` into a tarball or use `linuxdeployqt` to create an AppImage.
- **macOS:** Run `macdeployqt build-macos/musicdl-gui.app -dmg` to produce a distributable `.dmg`.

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

## License

Released under the [MIT License](LICENSE).
