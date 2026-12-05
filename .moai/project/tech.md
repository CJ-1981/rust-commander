# Rust Commander — Technology

## Stack Overview

| Layer | Choice | Notes |
|---|---|---|
| Language | C++20 (`CMAKE_CXX_STANDARD 20`, required) | `CMakeLists.txt` |
| Build system | CMake ≥ 3.21 (`cmake_minimum_required(VERSION 3.21)`) | single `CMakeLists.txt`, no presets, no install rules |
| Generator / IDE | Ninja + Xcode Command Line Tools clang (macOS); Visual Studio 2022 MSVC (Windows) | VS 2022 is the documented local requirement. CI's `windows-latest` runner ships Visual Studio 2026, whose toolset is binary compatible with the `msvc2022_64` Qt package; CI sets up the MSVC environment before configuring |
| UI framework | Qt 6 Widgets (`find_package(Qt6 6.5 REQUIRED ...)`) | minimum 6.5; CI pins 6.10.3 |
| Qt modules | `Widgets`, `Concurrent`, `Svg`, `Network`; `Test` for tests only | linked `PUBLIC` from `app_core` |
| Concurrency | `QtConcurrent::run` + `QFutureWatcher`, `QThreadPool`, `std::atomic`, `std::mutex`/`condition_variable` | see structure.md §Threading Model |
| Settings | `QSettings` | no database |
| Networking | `QNetworkAccessManager` (GitHub Releases API only) | used by `Updater` |
| Tests | Qt Test (`QTEST_MAIN`), run through CTest | `QT_QPA_PLATFORM=offscreen` |
| Packaging | `macdeployqt` + `codesign` + `hdiutil` (macOS); `windeployqt` + NSIS (Windows) | CI only |
| CI | GitHub Actions | `.github/workflows/ci.yml` |

Version: **0.3.1** (`project(rust-commander VERSION 0.3.1)` — the single source; the app and the macOS `Info.plist` take it from there). Licence: MIT (`LICENSE`). Qt is used as dynamic libraries under LGPL v3 (`resources/licenses/`); Lucide icons under ISC (`resources/icons/LICENSE.lucide`).

## Framework Choices and Rationale

- **Qt 6 Widgets over Qt Quick / QML.** The app is a dense, keyboard-driven desktop tool (tables, model/view, drag and drop, `QSortFilterProxyModel`, `QFileSystemModel`). Widgets gives that with `QAbstractTableModel` / `QTableView` and no JavaScript layer. (Rationale inferred from the code; not recorded in the repository.)
- **A single external dependency.** Qt is the only `find_package`; hashing uses `QCryptographicHash`, networking `QNetworkAccessManager`, settings `QSettings`, threading `QtConcurrent`. No vcpkg / Conan manifest; Qt is installed out of band.
- **Everything in one static library (`app_core`).** Every `.cpp` except `main.cpp` is in `app_core` so the test programs link the real code. Adding a file means adding it to that list.
- **Viewer highlighting is a rule-based `QSyntaxHighlighter`.** `src/viewer/Highlighter.cpp` colors the files of known types with ordered regular expressions; the Qt class lives in the GUI module, which the app reaches through Widgets, so highlighting adds nothing to the link line.
- **The thumbnail engine is UI-free.** `src/ops/Thumbnails.{h,cpp}` holds image detection (the suffixes the process's `QImageReader`s report), keying (SHA-256 over path, size, modification time, edge, pixel ratio), the bounded decode (256 MiB decoded-size guard; an SVG that names a file outside itself is refused), `ThumbnailStore` (a 64 MiB memory cache and a 200 MiB disk cache under the user's cache location, written atomically, made at the first write) and `ThumbnailProvider` (its own two-thread pool; results delivered on the GUI thread). No widgets; the view paints from the store.
- **Dialog abstraction for testability.** `Dialogs` (abstract) / `GuiDialogs` lets tests script answers to prompts (`tests/helpers.h`), so operations with confirmations can be tested off screen.
- **UI-free operation layer.** `ops/FileOps` and `ops/Shell` are namespaces without widget dependencies; `OperationRunner` supplies threading and progress.
- **Offscreen tests and `--render`.** Tests run with `QT_QPA_PLATFORM=offscreen`; `main.cpp --render <png>` renders the window off screen for look checks from scripts, `--tiles` rendering the tile view.

## Dev Environment Requirements

- CMake ≥ 3.21, a C++20 compiler, Ninja.
- Qt 6.5 or newer with the `Widgets`, `Concurrent`, `Svg`, `Network` and `Test` modules (CI uses 6.10.3; one `QT_VERSION >= 6.10` guard at `src/panels/FileProxyModel.cpp:35`).
- macOS: Xcode Command Line Tools (`clang`, `sips`, `iconutil` — the last two generate the app icon at configure time); deployment target macOS 13.0.
- Windows: Visual Studio 2022 with MSVC, Desktop development with C++ workload; Qt `msvc2022_64`.
- Optional: `scripts/upgrade.sh` uses `gh` when installed, otherwise `curl` to fetch; its digest step always needs `curl` and `/usr/bin/python3` (to parse the Releases API), both shipped with macOS; NSIS only in CI.

## Build

macOS:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH="$HOME/Qt/6.10.3/macos"
cmake --build build
```

Windows (from an MSVC developer prompt):

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.10.3\msvc2022_64
cmake --build build
```

Outputs go to `build/bin/`: `rust-commander.app` (macOS) or `rust-commander.exe`, plus `test_<name>` binaries when `BUILD_TESTING` is on (default with `include(CTest)`).

Running the packaged macOS bundle from CI needs the offscreen platform plugin, which `macdeployqt` leaves out; CI adds it. For a local `--render` run use the build-tree binary directly.

## Test

```bash
RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120
```

- 20 CTest entries (`filemodel`, `fileview`, `fileops`, `shell`, `operationrunner`, `pathbar`, `panewidget`, `mainwindow`, `viewer`, `multirename`, `duplicates`, `checksum`, `clipboard`, `filesearch`, `compare`, `dialogs`, `commandline`, `operationswindow`, `thumbnails`, `imageviewer`), 404 declared test functions (409 registered private slots, five of them fixture slots), in about 17.7k lines (`tests/*.cpp`; `tests/helpers.h` adds 132 more).
- `RC_TEST_TRASH=1` enables the Trash test in `tests/fileops.cpp` (skipped otherwise). Other `QSKIP`s guard platform conditions.
- A single program: `build/bin/test_fileops` (offscreen is set by CTest; set `QT_QPA_PLATFORM=offscreen` when running by hand).
- `CTEST_TEST_TIMEOUT` is 60 in `CMakeLists.txt`; the command above passes 120.
- No lint or format configuration exists in the repository (no `.clang-format`, `.clang-tidy`, or CI lint step).

## Packaging (CI only)

No install rules; packaging happens in `.github/workflows/ci.yml`:

**macOS** (`macos-latest`, universal arm64 + x86_64):
1. Configure with both architectures, build, test.
2. `macdeployqt` into `rust-commander.app`; add the `offscreen` platform plugin.
3. Codesign with the `MACOS_SIGNING_IDENTITY` secret (certificate imported from `MACOS_CERT_P12` / `MACOS_CERT_PASSWORD`; see `scripts/gen-cert.sh`), or ad hoc (`codesign --sign -`) when absent; verify; check `otool` rpaths so both slices load Qt only from the bundle; check `lipo` for both slices.
4. Zip with `ditto` (keeps the signature), then smoke-test the app from the zip off screen.
5. DMG via `hdiutil` (drag-to-Applications window, UDZO), named with the version, verified by mounting.
6. Upload artifact `rust-commander-<version>-macos` (`macos.zip`, `macos.dmg`).

**Windows** (`windows-latest`, x64):
1. Configure (`win64_msvc2022_64`), build, test.
2. `choco install nsis`; `windeployqt --release --no-translations` into a stage folder.
3. `makensis /DVERSION=... /DSTAGE=... /DSETUP=... installer/windows.nsi` → `rust-commander-<version>-windows-setup.exe`.
4. Zip the stage folder; upload artifact `rust-commander-<version>-windows`.

## CI Configuration

`.github/workflows/ci.yml`:
- **Triggers:** push to `main` / `qt`, tags `v*`, pull requests to `main` / `qt`, manual dispatch.
- **Env:** `RC_QT_VERSION: '6.10.3'` (used by `jurplel/install-qt-action@v4` with archives `qtbase qtsvg` and the module `qtimageformats`, which brings the WebP and TIFF plugins; the `modules`-beside-`archives` form is not yet confirmed by a CI run — the fallback is `modules: 'qtsvg qtimageformats'` without `archives`).
- **Image-format plugin gate:** after each deployer, a step lists `imageformats` in the packaged output (macOS: `Contents/PlugIns/imageformats`; Windows: `dist/rust-commander/imageformats`) and fails the job unless the WebP, the TIFF and the SVG plugins are all there.
- **Jobs:** `macos` (universal), `windows` (x64), each: install Qt → read version from the project → configure → build → test → package → upload.
- **`release`** job: `needs: [macos, windows]`, only on `refs/tags/v*`, runs on `ubuntu-latest`, downloads this run's artifacts, checks that exactly two zips exist and that all four packages are present (`macos.zip`, `windows.zip`, `macos.dmg`, `windows-setup.exe`) under the tag's version, then attaches them with `gh release upload` and checks all four are on the release.
- No Linux build or test job. Linux is not built or tested; only macOS and Windows are supported.

## External Services

- GitHub Releases API: `https://api.github.com/repos/CJ-1981/rust-commander/releases/latest` — queried by `Updater::check()` / `checkQuietly()` and by `scripts/upgrade.sh` / `upgrade.ps1`. The updater picks the `.zip` asset matching `-macos` / `-windows`, compares versions, downloads, verifies SHA-256 against the asset digest, unpacks to a temp `rust-commander-update` folder, and starts a detached helper (`/bin/bash` on macOS, `powershell` on Windows) that swaps the app in after it quits.
- No database, no accounts, no telemetry.

## Configuration Files

| Path | Purpose |
|---|---|
| `CMakeLists.txt` | All build definition: `app_core`, `rust-commander`, macOS bundle/icon, tests |
| `resources/Info.plist` | macOS bundle metadata (id `io.github.CJ-1981.rust-commander`, `LSMinimumSystemVersion` 13.0; the two version keys are `${MACOSX_BUNDLE_*}` placeholders filled from the project version) |
| `resources/resources.qrc` | Embedded icons and licence texts |
| `.github/workflows/ci.yml` | Build, test, package, release |
| `installer/windows.nsi` | Windows installer script |
| `.gitignore` | Ignores build output |
