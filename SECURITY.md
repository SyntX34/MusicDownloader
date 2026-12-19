# Security Policy

## Supported Versions

Security updates are provided for the latest release series tracked in `version.txt`.

| Version | Supported |
| ------- | --------- |
| 1.0.x   | Yes       |
| < 1.0.0 | No        |

## Security Design Principles

- **No Shell Concatenation:** External binaries (`yt-dlp`, `ffmpeg`, `warp-cli`) are invoked directly using OS process APIs (`CreateProcessW` on Windows, `fork`/`execvp` on POSIX) with explicit argument vectors.
- **No Network Modification:** Cloudflare WARP and IP detection are strictly read-only. The application never modifies system VPN, DNS, firewall, or proxy settings.
- **No Telemetry or Elevated Privileges:** All settings and history remain local in the user's configuration directory, and administrator privileges are never required.

## Reporting a Vulnerability

Please do not open public GitHub issues for security vulnerabilities. Instead:

1. Use GitHub's **Security Advisories** feature on this repository (`https://github.com/SyntX34/MusicDownloader/security/advisories/new`) to report the issue privately.
2. Include the affected version, operating system, reproduction steps, and any suggested mitigation.

We aim to acknowledge reports within 48 hours and provide a fix or mitigation plan promptly.
