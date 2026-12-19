#include "musicdl/system.hpp"
#include "musicdl/process.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <objbase.h>
#include <wincred.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

namespace musicdl {

namespace {

#ifdef _WIN32
std::wstring Utf8ToWide(const std::string& input) {
    if (input.empty()) {
        return {};
    }
    int size = MultiByteToWideChar(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), nullptr, 0);
    if (size <= 0) {
        return {};
    }
    std::wstring out(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), &out[0], size);
    return out;
}

std::string WideToUtf8(const std::wstring& input) {
    if (input.empty()) {
        return {};
    }
    int size = WideCharToMultiByte(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0) {
        return {};
    }
    std::string out(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, input.data(), static_cast<int>(input.size()), &out[0], size, nullptr, nullptr);
    return out;
}

const wchar_t* kRunKeyPath = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
const wchar_t* kAutoStartValue = L"MusicDownloader";
const wchar_t* kServiceValue = L"MusicDownloaderService";
#endif

} /* namespace */

std::string SystemIntegration::GetCurrentExecutablePath() {
#ifdef _WIN32
    wchar_t buf[MAX_PATH * 4] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    if (len > 0 && len < std::size(buf)) {
        return WideToUtf8(std::wstring(buf, len));
    }
    return {};
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buf(size);
    if (_NSGetExecutablePath(buf.data(), &size) == 0) {
        return std::string(buf.data());
    }
    return {};
#else
    char buf[4096] = {};
    ssize_t len = ::readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len > 0) {
        return std::string(buf, static_cast<size_t>(len));
    }
    return {};
#endif
}

bool SystemIntegration::IsAutoStartEnabled() {
#ifdef _WIN32
    HKEY hkey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_READ, &hkey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD size = 0;
    LONG rc = RegQueryValueExW(hkey, kAutoStartValue, nullptr, &type, nullptr, &size);
    RegCloseKey(hkey);
    return rc == ERROR_SUCCESS;
#elif defined(__APPLE__)
    const char* home = std::getenv("HOME");
    if (!home) return false;
    auto plist = std::filesystem::path(home) / "Library/LaunchAgents/com.syntx34.musicdownloader.plist";
    return std::filesystem::exists(plist);
#else
    const char* home = std::getenv("HOME");
    if (!home) return false;
    auto desktop = std::filesystem::path(home) / ".config/autostart/musicdownloader.desktop";
    return std::filesystem::exists(desktop);
#endif
}

bool SystemIntegration::SetAutoStart(bool enabled, const std::string& executable_path) {
    std::string exe = executable_path.empty() ? GetCurrentExecutablePath() : executable_path;
#ifdef _WIN32
    HKEY hkey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_SET_VALUE, &hkey) != ERROR_SUCCESS) {
        return false;
    }
    LONG rc = ERROR_SUCCESS;
    if (enabled) {
        std::wstring val = L"\"" + Utf8ToWide(exe) + L"\"";
        rc = RegSetValueExW(
            hkey,
            kAutoStartValue,
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(val.c_str()),
            static_cast<DWORD>((val.size() + 1) * sizeof(wchar_t)));
    } else {
        rc = RegDeleteValueW(hkey, kAutoStartValue);
        if (rc == ERROR_FILE_NOT_FOUND) {
            rc = ERROR_SUCCESS;
        }
    }
    RegCloseKey(hkey);
    return rc == ERROR_SUCCESS;
#elif defined(__APPLE__)
    const char* home = std::getenv("HOME");
    if (!home) return false;
    auto dir = std::filesystem::path(home) / "Library/LaunchAgents";
    auto plist = dir / "com.syntx34.musicdownloader.plist";
    std::error_code ec;
    if (!enabled) {
        std::filesystem::remove(plist, ec);
        return true;
    }
    std::filesystem::create_directories(dir, ec);
    std::ofstream out(plist, std::ios::trunc);
    if (!out.is_open()) return false;
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
        << "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
        << "<plist version=\"1.0\"><dict>\n"
        << "  <key>Label</key><string>com.syntx34.musicdownloader</string>\n"
        << "  <key>ProgramArguments</key><array><string>" << exe << "</string></array>\n"
        << "  <key>RunAtLoad</key><true/>\n"
        << "</dict></plist>\n";
    return out.good();
#else
    const char* home = std::getenv("HOME");
    if (!home) return false;
    auto dir = std::filesystem::path(home) / ".config/autostart";
    auto desktop = dir / "musicdownloader.desktop";
    std::error_code ec;
    if (!enabled) {
        std::filesystem::remove(desktop, ec);
        return true;
    }
    std::filesystem::create_directories(dir, ec);
    std::ofstream out(desktop, std::ios::trunc);
    if (!out.is_open()) return false;
    out << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Name=MusicDownloader\n"
        << "Comment=Cross-platform audio downloader by SyntX34\n"
        << "Exec=" << exe << "\n"
        << "X-GNOME-Autostart-enabled=true\n";
    return out.good();
#endif
}

bool SystemIntegration::IsBackgroundServiceEnabled() {
#ifdef _WIN32
    HKEY hkey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_READ, &hkey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD type = 0;
    DWORD size = 0;
    LONG rc = RegQueryValueExW(hkey, kServiceValue, nullptr, &type, nullptr, &size);
    RegCloseKey(hkey);
    return rc == ERROR_SUCCESS;
#elif defined(__APPLE__)
    return IsAutoStartEnabled();
#else
    const char* home = std::getenv("HOME");
    if (!home) return false;
    auto unit = std::filesystem::path(home) / ".config/systemd/user/musicdownloader.service";
    return std::filesystem::exists(unit);
#endif
}

bool SystemIntegration::SetBackgroundService(bool enabled, const std::string& executable_path) {
    std::string exe = executable_path.empty() ? GetCurrentExecutablePath() : executable_path;
#ifdef _WIN32
    HKEY hkey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKeyPath, 0, KEY_SET_VALUE, &hkey) != ERROR_SUCCESS) {
        return false;
    }
    LONG rc = ERROR_SUCCESS;
    if (enabled) {
        std::wstring val = L"\"" + Utf8ToWide(exe) + L"\" --minimized";
        rc = RegSetValueExW(
            hkey,
            kServiceValue,
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(val.c_str()),
            static_cast<DWORD>((val.size() + 1) * sizeof(wchar_t)));
    } else {
        rc = RegDeleteValueW(hkey, kServiceValue);
        if (rc == ERROR_FILE_NOT_FOUND) {
            rc = ERROR_SUCCESS;
        }
    }
    RegCloseKey(hkey);
    return rc == ERROR_SUCCESS;
#elif defined(__APPLE__)
    return SetAutoStart(enabled, exe);
#else
    const char* home = std::getenv("HOME");
    if (!home) return false;
    auto dir = std::filesystem::path(home) / ".config/systemd/user";
    auto unit = dir / "musicdownloader.service";
    std::error_code ec;
    if (!enabled) {
        std::filesystem::remove(unit, ec);
        return true;
    }
    std::filesystem::create_directories(dir, ec);
    std::ofstream out(unit, std::ios::trunc);
    if (!out.is_open()) return false;
    out << "[Unit]\n"
        << "Description=MusicDownloader Background Service (SyntX34)\n"
        << "After=network-online.target\n\n"
        << "[Service]\n"
        << "Type=simple\n"
        << "ExecStart=" << exe << " --minimized\n"
        << "Restart=on-failure\n\n"
        << "[Install]\n"
        << "WantedBy=default.target\n";
    return out.good();
#endif
}

bool SystemIntegration::AuthenticateUser(const std::string& reason) {
#ifdef _WIN32
    CREDUI_INFOW info{};
    info.cbSize = sizeof(info);
    std::wstring wcaption = L"MusicDownloader - System Authentication";
    std::wstring wmsg = Utf8ToWide(reason.empty() ? "Authenticate to modify protected settings." : reason);
    info.pszCaptionText = wcaption.c_str();
    info.pszMessageText = wmsg.c_str();

    ULONG auth_pkg = 0;
    LPVOID out_buf = nullptr;
    ULONG out_size = 0;
    BOOL save = FALSE;

    DWORD rc = CredUIPromptForWindowsCredentialsW(
        &info,
        0,
        &auth_pkg,
        nullptr,
        0,
        &out_buf,
        &out_size,
        &save,
        CREDUIWIN_GENERIC);

    if (out_buf) {
        SecureZeroMemory(out_buf, out_size);
        CoTaskMemFree(out_buf);
    }
    return rc == ERROR_SUCCESS;
#else
    (void)reason;
    return true;
#endif
}

} /* namespace musicdl */
