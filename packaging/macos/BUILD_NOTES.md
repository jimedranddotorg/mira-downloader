# Building Mira Downloader on macOS

GitHub-hosted macOS runners are not included in automated releases, so macOS users can build Mira Downloader locally in a few commands.

## Prerequisites

Install Xcode Command Line Tools and Homebrew packages:

```sh
xcode-select --install
brew install cmake ninja qt@6 yt-dlp ffmpeg
```

> **Note:** On macOS 26 (Tahoe) or newer, use **Qt 6.10+** (earlier Qt 6 releases link against the removed `AGL.framework`).

## Build & Test (Native Architecture)

```sh
git clone https://github.com/jimedranddotorg/mira-downloader.git
cd mira-downloader

cmake -B build/release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)" \
  -DMIRA_BUILD_TESTS=ON

cmake --build build/release
ctest --test-dir build/release --output-on-failure
```

## Universal Binary (`arm64` + `x86_64`)

If your Qt 6 installation includes both architectures:

```sh
cmake -B build/release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6)" \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DMIRA_BUILD_TESTS=OFF

cmake --build build/release
```

## Bundle Qt Runtime & Create `.dmg` (No `yt-dlp`/`ffmpeg`)

```sh
QT_BIN="$(brew --prefix qt@6)/bin"
APP="$(find build/release -maxdepth 3 -name 'mira-downloader.app' -type d | head -n 1)"

"$QT_BIN/macdeployqt" "$APP" -qmldir=src/ui/qml -always-overwrite
codesign --force --deep --sign - "$APP"
"$QT_BIN/macdeployqt" "$APP" -qmldir=src/ui/qml -dmg -always-overwrite
```

The resulting `.dmg` will be created next to `mira-downloader.app`.
`yt-dlp` and `ffmpeg` are not bundled—install them with `brew install yt-dlp ffmpeg` or set custom paths in **Settings**.
