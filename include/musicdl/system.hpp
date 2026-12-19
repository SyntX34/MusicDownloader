#pragma once

#include <string>

namespace musicdl {

class SystemIntegration {
public:
    static std::string GetCurrentExecutablePath();

    /* User-scoped auto-startup (no administrator privileges required). */
    static bool IsAutoStartEnabled();
    static bool SetAutoStart(bool enabled, const std::string& executable_path = "");

    /* User-scoped background service registration. */
    static bool IsBackgroundServiceEnabled();
    static bool SetBackgroundService(bool enabled, const std::string& executable_path = "");

    /* Prompts the OS user authentication dialog when system auth protection is enabled. */
    static bool AuthenticateUser(const std::string& reason);
};

} /* namespace musicdl */
