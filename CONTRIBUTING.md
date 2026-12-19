# Contributing to MusicDownloader

Thank you for your interest in contributing to MusicDownloader.

## Getting Started

1. Fork the repository and clone your fork.
2. Create a feature branch from `dev`:
   ```bash
   git checkout dev
   git pull origin dev
   git checkout -b feat/your-feature-name
   ```
3. Build locally using CMake (see [README.md](README.md) for platform instructions).

## Coding Guidelines

- Follow C++17 standards and keep code portable across Windows, Linux, and macOS (32-bit and 64-bit).
- Never use `system()`, `popen()`, or shell command string concatenation when executing external binaries; always use `musicdl::ProcessRunner`.
- Keep backend logic in `src/core/` so both GUI and CLI benefit equally.
- Avoid introducing heavy third-party dependencies.

## Commit Messages

Use Conventional Commits:
- `feat(core): add ...`
- `fix(gui): resolve ...`
- `docs: update build instructions`
- `refactor(cli): simplify ...`

## Pull Requests

- Target the `dev` branch for new features and bug fixes.
- Ensure your changes compile cleanly without new warnings.
- Describe what changed and how you tested it.
