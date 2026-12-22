# BSD Ports / Packaging Notes

Mira Downloader builds on **FreeBSD**, **OpenBSD**, and **NetBSD** with CMake 3.24+, Ninja, and Qt 6.5+.

## FreeBSD
```sh
pkg install cmake ninja qt6-base qt6-declarative qt6-tools yt-dlp ffmpeg
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure
```

## OpenBSD
```sh
pkg_add cmake ninja qt6-qtbase qt6-qtdeclarative qt6-qttools yt-dlp ffmpeg
cmake --preset release
cmake --build --preset release
```

## NetBSD (pkgsrc)
```sh
pkgin install cmake ninja-build qt6-qtbase qt6-qtdeclarative yt-dlp ffmpeg
cmake --preset release
cmake --build --preset release
```
