#include "musicdl/network.hpp"
#include "musicdl/process.hpp"

#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#elif defined(MUSICDL_HAS_LIBCURL)
#include <curl/curl.h>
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
#elif defined(MUSICDL_HAS_LIBCURL)
size_t CurlWriteCallback(char* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* body = static_cast<std::string*>(userdata);
    body->append(ptr, size * nmemb);
    return size * nmemb;
}
#endif

} /* namespace */

HttpResponse NetworkClient::HttpGet(const std::string& url, int timeout_ms) {
    HttpResponse resp;

#ifdef _WIN32
    std::wstring wurl = Utf8ToWide(url);
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    wchar_t host[256] = {};
    wchar_t path[2048] = {};
    uc.lpszHostName = host;
    uc.dwHostNameLength = static_cast<DWORD>(std::size(host));
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = static_cast<DWORD>(std::size(path));

    if (!WinHttpCrackUrl(wurl.c_str(), static_cast<DWORD>(wurl.size()), 0, &uc)) {
        resp.error = "Invalid URL";
        return resp;
    }

    HINTERNET session = WinHttpOpen(
        L"MusicDownloader/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0);
    if (!session) {
        resp.error = "WinHttpOpen failed";
        return resp;
    }

    WinHttpSetTimeouts(session, timeout_ms, timeout_ms, timeout_ms, timeout_ms);

    HINTERNET connect = WinHttpConnect(session, host, uc.nPort, 0);
    if (!connect) {
        WinHttpCloseHandle(session);
        resp.error = "WinHttpConnect failed";
        return resp;
    }

    DWORD flags = (uc.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET request = WinHttpOpenRequest(
        connect,
        L"GET",
        path,
        nullptr,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        flags);

    if (!request) {
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        resp.error = "WinHttpOpenRequest failed";
        return resp;
    }

    BOOL sent = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (sent && WinHttpReceiveResponse(request, nullptr)) {
        DWORD status_code = 0;
        DWORD status_size = sizeof(status_code);
        if (WinHttpQueryHeaders(
                request,
                WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &status_code,
                &status_size,
                WINHTTP_NO_HEADER_INDEX)) {
            resp.status_code = static_cast<int>(status_code);
        }

        DWORD available = 0;
        while (WinHttpQueryDataAvailable(request, &available) && available > 0) {
            std::vector<char> buf(available);
            DWORD read_bytes = 0;
            if (!WinHttpReadData(request, buf.data(), available, &read_bytes) || read_bytes == 0) {
                break;
            }
            resp.body.append(buf.data(), read_bytes);
        }
        resp.ok = (resp.status_code >= 200 && resp.status_code < 300);
    } else {
        resp.error = "HTTP request failed";
    }

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return resp;

#elif defined(MUSICDL_HAS_LIBCURL)
    CURL* curl = curl_easy_init();
    if (!curl) {
        resp.error = "curl_easy_init failed";
        return resp;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, static_cast<long>(timeout_ms));
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, static_cast<long>(timeout_ms));
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "MusicDownloader/1.0");
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, CurlWriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp.body);

    CURLcode res = curl_easy_perform(curl);
    if (res == CURLE_OK) {
        long code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
        resp.status_code = static_cast<int>(code);
        resp.ok = (resp.status_code >= 200 && resp.status_code < 300);
    } else {
        resp.error = curl_easy_strerror(res);
    }
    curl_easy_cleanup(curl);
    return resp;

#else
    std::string curl_bin = ProcessRunner::FindExecutable("curl");
    if (curl_bin.empty()) {
        resp.error = "Neither libcurl nor curl binary is available";
        return resp;
    }
    int secs = timeout_ms / 1000;
    if (secs < 1) {
        secs = 1;
    }
    auto proc = ProcessRunner::Run(curl_bin, {
        "-sS", "-L", "--max-time", std::to_string(secs), url
    });
    if (proc.started && proc.exit_code == 0) {
        resp.ok = true;
        resp.status_code = 200;
        resp.body = proc.output;
    } else {
        resp.error = "curl request failed";
    }
    return resp;
#endif
}

} /* namespace musicdl */
