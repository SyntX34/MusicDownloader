#include "musicdl/warp.hpp"
#include "musicdl/network.hpp"
#include "musicdl/process.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <unordered_map>

namespace musicdl {

namespace {

std::string Trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return {};
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string ToLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

/* Extracts a simple JSON string field value without pulling in a JSON library. */
std::string ExtractJsonString(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) {
        return {};
    }
    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) {
        return {};
    }
    pos = json.find('"', pos + 1);
    if (pos == std::string::npos) {
        return {};
    }
    ++pos;
    std::string result;
    while (pos < json.size()) {
        char c = json[pos++];
        if (c == '\\' && pos < json.size()) {
            char next = json[pos++];
            if (next == '"' || next == '\\' || next == '/') {
                result.push_back(next);
            }
        } else if (c == '"') {
            break;
        } else {
            result.push_back(c);
        }
    }
    return result;
}

} /* namespace */

NetworkInfo WarpDetector::InspectNetwork() {
    NetworkInfo info;
    info.refreshed = true;

    /* 1. Check local warp-cli if installed (read-only status check). */
    WarpStatus cli_status = WarpStatus::Unknown;
    std::string warp_cli = ProcessRunner::FindExecutable("warp-cli");
    if (!warp_cli.empty()) {
        auto proc = ProcessRunner::Run(warp_cli, {"status"});
        if (proc.started && proc.exit_code == 0) {
            std::string lower = ToLower(proc.output);
            info.warp_cli_detail = Trim(proc.output);
            if (lower.find("disconnected") != std::string::npos) {
                cli_status = WarpStatus::Disconnected;
            } else if (lower.find("connected") != std::string::npos) {
                cli_status = WarpStatus::Connected;
            }
        }
    }

    /* 2. Verify with Cloudflare's trace endpoint. */
    WarpStatus trace_status = WarpStatus::Unknown;
    auto trace_resp = NetworkClient::HttpGet("https://www.cloudflare.com/cdn-cgi/trace", 6000);
    if (trace_resp.ok) {
        std::unordered_map<std::string, std::string> kv;
        std::istringstream iss(trace_resp.body);
        std::string line;
        while (std::getline(iss, line)) {
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                kv[Trim(line.substr(0, eq))] = Trim(line.substr(eq + 1));
            }
        }

        if (kv.count("warp")) {
            info.trace_warp = kv["warp"];
            std::string w = ToLower(info.trace_warp);
            if (w == "on" || w == "plus") {
                trace_status = WarpStatus::Connected;
            } else if (w == "off") {
                trace_status = WarpStatus::Disconnected;
            }
        }
        if (kv.count("loc") && info.country.empty()) {
            info.country = kv["loc"];
        }
        if (kv.count("ip")) {
            const std::string& ip = kv["ip"];
            if (ip.find(':') != std::string::npos) {
                info.ipv6 = ip;
            } else if (!ip.empty()) {
                info.ipv4 = ip;
            }
        }
    } else {
        info.error_message = "Unable to reach Cloudflare trace endpoint.";
    }

    /* Prefer live trace verification; fall back to local warp-cli status when offline/blocked. */
    if (trace_status != WarpStatus::Unknown) {
        info.warp_status = trace_status;
    } else {
        info.warp_status = cli_status;
    }

    /* 3. Query public IPv4 and IPv6 endpoints. */
    if (info.ipv4.empty()) {
        auto v4 = NetworkClient::HttpGet("https://api4.ipify.org", 5000);
        if (v4.ok) {
            info.ipv4 = Trim(v4.body);
        }
    }
    if (info.ipv6.empty()) {
        auto v6 = NetworkClient::HttpGet("https://api6.ipify.org", 4000);
        if (v6.ok) {
            std::string candidate = Trim(v6.body);
            if (candidate.find(':') != std::string::npos) {
                info.ipv6 = candidate;
            }
        }
    }

    /* 4. Query approximate country and ISP. */
    auto geo = NetworkClient::HttpGet("https://ipwho.is/", 6000);
    if (geo.ok) {
        std::string country = ExtractJsonString(geo.body, "country");
        std::string isp = ExtractJsonString(geo.body, "isp");
        if (!country.empty()) {
            info.country = country;
        }
        if (!isp.empty()) {
            info.isp = isp;
        }
    }

    if (info.ipv4.empty()) {
        info.ipv4 = "Unavailable";
    }
    if (info.ipv6.empty()) {
        info.ipv6 = "Unavailable";
    }
    if (info.country.empty()) {
        info.country = "Unknown";
    }
    if (info.isp.empty()) {
        info.isp = "Unknown";
    }

    return info;
}

} /* namespace musicdl */
