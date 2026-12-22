# Mira Downloader

[![Release](https://github.com/jimedranddotorg/mira-downloader/actions/workflows/release.yml/badge.svg)](https://github.com/jimedranddotorg/mira-downloader/actions/workflows/release.yml)
[![Debug CI](https://github.com/jimedranddotorg/mira-downloader/actions/workflows/debug.yml/badge.svg)](https://github.com/jimedranddotorg/mira-downloader/actions/workflows/debug.yml)
[![License: GPL-2.0-or-later](https://img.shields.io/badge/License-GPL--2.0--or--later-blue.svg)](LICENSE)

A native cross-platform desktop video and music downloader built with **C++20** and **Qt 6** (hybrid Qt Widgets + embedded QML), powered by `yt-dlp`.

Mira Downloader follows a **rolling release** schedule versioned as **`yymmdd-<6-char commit>`**.

---

## Features

- **Native Desktop Feel**: Adapts cleanly to KDE Plasma (Breeze), Windows, macOS, and BSD with working **System / Light / Dark** themes and rounded native cards.
- **Auto Title & Format Detection**: Automatically fetches track/video details and lists exact available formats via `yt-dlp -F <url>`.
- **YouTube Music Workflow**: Auto-detects `music.youtube.com` links, defaults to audio conversion (`m4a`, `mp3`, `opus`, `flac`, `ogg`, `wav`), crops cover art to square, embeds metadata, and saves synced `.lrc` lyrics via LRCLIB after download finishes.
- **Video Conversion**: Choose containers (`mp4`, `mkv`, `webm`, `flv`, `avi`, `gif`), recode or use H.264/MP4 compatibility mode, embed/write subtitles, and embed chapters/SponsorBlock marks.
- **Queue & History**: Unlimited parallel downloads, live progress, right-click queue actions (Cancel / Retry / Open Folder), searchable download history with Re-download, Open Folder, and Copy URL.
- **Power-User Tools**: Command Templates, Cookies (SQLite profiles or `--cookies-from-browser`), Observe Sources (`QTimer` watcher), built-in `yt-dlp` Terminal viewer, and a separate **About** window with system/path diagnostics.

---

## External Dependencies (Not Bundled)

Mira Downloader packages **only the application and its Qt runtime libraries**. It does **not** bundle `yt-dlp`, `FFmpeg`, or any other downloadable third-party binaries.

Please install them via your system package manager or place portable binaries in your app data `bin/` folder (or point to them in **Settings**):

- **Linux (Debian/Ubuntu)**: `sudo apt install yt-dlp ffmpeg`
- **Linux (Fedora)**: `sudo dnf install yt-dlp ffmpeg`
- **Linux (openSUSE)**: `sudo zypper install yt-dlp ffmpeg`
- **Linux (Arch)**: `sudo pacman -S yt-dlp ffmpeg`
- **FreeBSD**: `pkg install yt-dlp ffmpeg`
- **OpenBSD**: `pkg_add yt-dlp ffmpeg`
- **NetBSD**: `pkgin install yt-dlp ffmpeg`
- **macOS**: `brew install yt-dlp ffmpeg`
- **Windows**: `winget install yt-dlp.yt-dlp Gyan.FFmpeg`

---

## Downloads

Pre-built rolling releases are published on the [GitHub Releases](https://github.com/jimedranddotorg/mira-downloader/releases) page:

- **Linux**: AppImage (`x86_64`), `.deb`, `.rpm`, compiled `.tar.gz` (`x86_64` & `arm64`), and Arch `PKGBUILD`
- **Windows**: Interactive `.msi` installer and Inno Setup `.exe` installer
- **macOS**: Build from source using [packaging/macos/BUILD_NOTES.md](packaging/macos/BUILD_NOTES.md)
- **BSD**: Build from source using [packaging/bsd/PORTS_NOTES.md](packaging/bsd/PORTS_NOTES.md)

---

## Building from Source

### Prerequisites
- CMake `>= 3.24` and Ninja
- C++20 compiler (GCC, Clang, or MSVC)
- Qt `6.5+` (`Core`, `Gui`, `Widgets`, `Network`, `Sql`; optional `Qml`, `Quick`, `QuickWidgets`, `Test`, `LinguistTools`)

### Commands

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Optional CMake flags:
- `-DMIRA_HTTP_BACKEND=qt|curl` (default: `qt`)
- `-DMIRA_JSON_BACKEND=qt|nlohmann` (default: `qt`)
- `-DMIRA_BUILD_QML_CARDS=ON|OFF` (default: `ON`)
- `-DMIRA_BUILD_TESTS=ON|OFF` (default: `ON`)

---

## License & Credits

Mira Downloader is licensed under **[GPL-2.0-or-later](LICENSE)**.
External tools (`yt-dlp`, `FFmpeg`) retain their original upstream licenses.
Inspired by [YTDLnis](https://github.com/deniscerri/ytdlnis) and `ytdlnipc-desktop`.
