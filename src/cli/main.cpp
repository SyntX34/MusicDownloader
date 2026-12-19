#include "menu.hpp"

#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    if (argc <= 1) {
        return musicdl::CliApp::RunInteractive();
    }

    std::string cmd = argv[1];
    std::string output_dir;
    std::vector<std::string> positional;

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            output_dir = argv[++i];
        } else {
            positional.push_back(arg);
        }
    }

    if (cmd == "--help" || cmd == "-h" || cmd == "help") {
        musicdl::CliApp::PrintHelp();
        return 0;
    }
    if (cmd == "--version" || cmd == "-v") {
        musicdl::CliApp::PrintVersion();
        return 0;
    }
    if (cmd == "download") {
        return musicdl::CliApp::RunDownload(positional, false, output_dir);
    }
    if (cmd == "playlist") {
        return musicdl::CliApp::RunDownload(positional, true, output_dir);
    }
    if (cmd == "network") {
        return musicdl::CliApp::RunNetwork();
    }
    if (cmd == "history") {
        return musicdl::CliApp::RunHistory();
    }
    if (cmd == "update") {
        return musicdl::CliApp::RunUpdate();
    }

    std::cerr << "Unknown command: " << cmd << "\n\n";
    musicdl::CliApp::PrintHelp();
    return 1;
}
