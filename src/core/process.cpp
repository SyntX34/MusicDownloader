#include "musicdl/process.hpp"
#include "musicdl/process_monitor.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#else
#include <csignal>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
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

/* Follows Windows CommandLineToArgvW escaping rules so no shell is ever involved. */
std::wstring QuoteWindowsArg(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        return arg;
    }
    std::wstring out = L"\"";
    size_t backslashes = 0;
    for (wchar_t ch : arg) {
        if (ch == L'\\') {
            ++backslashes;
        } else if (ch == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
            out.push_back(L'"');
            backslashes = 0;
        } else {
            out.append(backslashes, L'\\');
            out.push_back(ch);
            backslashes = 0;
        }
    }
    out.append(backslashes * 2, L'\\');
    out.push_back(L'"');
    return out;
}
#endif

void EmitLines(std::string& buffer, const ProcessRunner::LineCallback& on_line) {
    if (!on_line) {
        return;
    }
    size_t pos = 0;
    while (true) {
        size_t nl = buffer.find_first_of("\r\n", pos);
        if (nl == std::string::npos) {
            break;
        }
        std::string line = buffer.substr(pos, nl - pos);
        if (!line.empty()) {
            on_line(line);
        }
        pos = nl + 1;
        while (pos < buffer.size() && (buffer[pos] == '\r' || buffer[pos] == '\n')) {
            ++pos;
        }
    }
    if (pos > 0) {
        buffer.erase(0, pos);
    }
}

} /* namespace */

std::string ProcessRunner::FindExecutable(const std::string& name) {
    if (name.empty()) {
        return {};
    }

    std::error_code ec;
    std::filesystem::path direct(name);
    if (direct.has_parent_path() && std::filesystem::is_regular_file(direct, ec)) {
        return direct.u8string();
    }

#ifdef _WIN32
    std::wstring wname = Utf8ToWide(name);
    wchar_t found[MAX_PATH * 4] = {};
    DWORD len = SearchPathW(nullptr, wname.c_str(), L".exe", static_cast<DWORD>(std::size(found)), found, nullptr);
    if (len > 0 && len < std::size(found)) {
        return WideToUtf8(std::wstring(found, len));
    }
    len = SearchPathW(nullptr, wname.c_str(), nullptr, static_cast<DWORD>(std::size(found)), found, nullptr);
    if (len > 0 && len < std::size(found)) {
        return WideToUtf8(std::wstring(found, len));
    }
    return {};
#else
    const char* path_env = std::getenv("PATH");
    if (!path_env) {
        return {};
    }
    std::stringstream ss(path_env);
    std::string dir;
    while (std::getline(ss, dir, ':')) {
        if (dir.empty()) {
            continue;
        }
        std::filesystem::path candidate = std::filesystem::path(dir) / name;
        if (std::filesystem::is_regular_file(candidate, ec) && ::access(candidate.c_str(), X_OK) == 0) {
            return candidate.string();
        }
    }
    return {};
#endif
}

ProcessResult ProcessRunner::Run(
    const std::string& executable,
    const std::vector<std::string>& args,
    const LineCallback& on_line,
    const std::atomic<bool>* cancel_flag) {

    ProcessResult result;
    std::string resolved = FindExecutable(executable);
    if (resolved.empty()) {
        resolved = executable;
    }

#ifdef _WIN32
    /* Ensure Python-based helpers (yt-dlp) emit pure UTF-8 instead of cp1252 '?' replacements. */
    SetEnvironmentVariableW(L"PYTHONUTF8", L"1");
    SetEnvironmentVariableW(L"PYTHONIOENCODING", L"utf-8");

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE read_pipe = nullptr;
    HANDLE write_pipe = nullptr;
    if (!CreatePipe(&read_pipe, &write_pipe, &sa, 0)) {
        return result;
    }
    SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = write_pipe;
    si.hStdError = write_pipe;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    std::wstring cmdline = QuoteWindowsArg(Utf8ToWide(resolved));
    for (const auto& arg : args) {
        cmdline.push_back(L' ');
        cmdline.append(QuoteWindowsArg(Utf8ToWide(arg)));
    }

    PROCESS_INFORMATION pi{};
    std::vector<wchar_t> mutable_cmd(cmdline.begin(), cmdline.end());
    mutable_cmd.push_back(L'\0');

    BOOL ok = CreateProcessW(
        nullptr,
        mutable_cmd.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &si,
        &pi);

    CloseHandle(write_pipe);

    if (!ok) {
        CloseHandle(read_pipe);
        return result;
    }

    result.started = true;
    ProcessMonitor::RegisterChild(
        static_cast<uint64_t>(pi.dwProcessId),
        std::filesystem::u8path(resolved).filename().u8string());
    std::string line_buf;
    char chunk[4096];

    while (true) {
        if (cancel_flag && cancel_flag->load()) {
            TerminateProcess(pi.hProcess, 1);
            result.cancelled = true;
            break;
        }

        DWORD available = 0;
        if (PeekNamedPipe(read_pipe, nullptr, 0, nullptr, &available, nullptr) && available > 0) {
            DWORD bytes_read = 0;
            DWORD to_read = std::min<DWORD>(available, sizeof(chunk));
            if (ReadFile(read_pipe, chunk, to_read, &bytes_read, nullptr) && bytes_read > 0) {
                result.output.append(chunk, bytes_read);
                line_buf.append(chunk, bytes_read);
                EmitLines(line_buf, on_line);
            }
        } else {
            DWORD wait_rc = WaitForSingleObject(pi.hProcess, 35);
            if (wait_rc == WAIT_OBJECT_0) {
                /* Drain remaining buffered bytes after process exit. */
                DWORD bytes_read = 0;
                while (PeekNamedPipe(read_pipe, nullptr, 0, nullptr, &available, nullptr) && available > 0) {
                    DWORD to_read = std::min<DWORD>(available, sizeof(chunk));
                    if (!ReadFile(read_pipe, chunk, to_read, &bytes_read, nullptr) || bytes_read == 0) {
                        break;
                    }
                    result.output.append(chunk, bytes_read);
                    line_buf.append(chunk, bytes_read);
                    EmitLines(line_buf, on_line);
                }
                break;
            }
        }
    }

    if (!line_buf.empty() && on_line) {
        on_line(line_buf);
    }

    WaitForSingleObject(pi.hProcess, 3000);
    DWORD exit_code = 1;
    if (GetExitCodeProcess(pi.hProcess, &exit_code)) {
        result.exit_code = static_cast<int>(exit_code);
    }

    CloseHandle(read_pipe);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    ProcessMonitor::UnregisterChild(static_cast<uint64_t>(pi.dwProcessId));
    return result;
#else
    int pipefd[2];
    if (::pipe(pipefd) != 0) {
        return result;
    }

    pid_t pid = ::fork();
    if (pid < 0) {
        ::close(pipefd[0]);
        ::close(pipefd[1]);
        return result;
    }

    if (pid == 0) {
        ::close(pipefd[0]);
        ::dup2(pipefd[1], STDOUT_FILENO);
        ::dup2(pipefd[1], STDERR_FILENO);
        ::close(pipefd[1]);

        std::vector<char*> argv;
        argv.reserve(args.size() + 2);
        argv.push_back(const_cast<char*>(resolved.c_str()));
        for (const auto& arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }
        argv.push_back(nullptr);

        ::execvp(resolved.c_str(), argv.data());
        ::_exit(127);
    }

    ::close(pipefd[1]);
    int flags = ::fcntl(pipefd[0], F_GETFL, 0);
    ::fcntl(pipefd[0], F_SETFL, flags | O_NONBLOCK);

    result.started = true;
    ProcessMonitor::RegisterChild(
        static_cast<uint64_t>(pid),
        std::filesystem::path(resolved).filename().string());
    std::string line_buf;
    char chunk[4096];
    int status = 0;

    while (true) {
        if (cancel_flag && cancel_flag->load()) {
            ::kill(pid, SIGTERM);
            ::usleep(100000);
            ::kill(pid, SIGKILL);
            result.cancelled = true;
            break;
        }

        ssize_t n = ::read(pipefd[0], chunk, sizeof(chunk));
        if (n > 0) {
            result.output.append(chunk, static_cast<size_t>(n));
            line_buf.append(chunk, static_cast<size_t>(n));
            EmitLines(line_buf, on_line);
            continue;
        }

        pid_t w = ::waitpid(pid, &status, WNOHANG);
        if (w == pid) {
            while ((n = ::read(pipefd[0], chunk, sizeof(chunk))) > 0) {
                result.output.append(chunk, static_cast<size_t>(n));
                line_buf.append(chunk, static_cast<size_t>(n));
                EmitLines(line_buf, on_line);
            }
            break;
        }
        ::usleep(30000);
    }

    if (!line_buf.empty() && on_line) {
        on_line(line_buf);
    }

    if (result.cancelled) {
        ::waitpid(pid, &status, 0);
    }
    ::close(pipefd[0]);
    ProcessMonitor::UnregisterChild(static_cast<uint64_t>(pid));

    if (WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    } else {
        result.exit_code = 1;
    }
    return result;
#endif
}

} /* namespace musicdl */
