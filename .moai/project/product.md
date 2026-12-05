# Rust Commander — Product

## Overview

| Item | Value |
|---|---|
| Name | Rust Commander (executable and CMake project `rust-commander`) |
| Version | 0.3.1 (written once, in `CMakeLists.txt`; the bundle plist takes it from there) |
| Kind | Desktop GUI application (Qt Widgets, C++20) |
| Platforms | macOS 13.0+ (universal arm64 + x86_64), Windows x64 |
| Licence | MIT (`LICENSE`); Qt 6 under LGPL v3; Lucide icons under ISC |
| Maintainers | Solo maintainer (`CJ-1981`) |
| Status | Active product under continued development |
| Distribution | GitHub Releases: `macos.zip`, `macos.dmg`, `windows-setup.exe` (plus the Windows zip) |

> Scope note: this document covers the C++/Qt application. An earlier Rust/egui implementation exists elsewhere in the project's history and is out of scope here.

## Description

Rust Commander is a keyboard-driven, dual-pane file manager in the spirit of Total Commander. Two file panes sit side by side behind a draggable divider; every command acts on the pane that was used last, and the common ones are bound to shortcuts so that a user can work without touching the mouse. Alongside the file management it carries a set of built-in tools — content search, multi-rename, duplicate finder, checksums, line diff — and a text viewer/editor, so that the tasks that normally mean switching to a terminal or a second program stay inside one window.

## Target Audience

- Power users who prefer keyboard-first file management (orthodox-file-manager users).
- Developers who want file search, checksums, diffs and a terminal at hand while browsing folders.
- Users on macOS or Windows who need one app for file operations plus small everyday utilities.

## Core Features

### File management
- Dual panes with tabs per pane, per-tab Back/Forward history, a draggable divider, and pane swap (Ctrl+U). Each tab has a menu with Lock tab (the tab stays on its folder; another folder opens in a new tab beside it), Keep tab open (a pin replaces the ×; Close tab and Close other tabs spare it), Close other tabs and Reopen closed tab (Ctrl+Shift+W, ten deep per pane); the two ticks are remembered. Files dropped on a tab go into its folder, a drag held over a tab switches to it, and a tab dragged into the other pane moves there (copied with Ctrl) (`TabBar`, `src/panels/TabBar.{h,cpp}`).
- Folder tree beside the file list (optional), favourites (hotlist), volumes menu, home, and path bar with completion.
- Copy and move between panes or to any folder, with clash prompts (Replace / Skip / Keep both / Rename / Replace all / Skip all / Cancel, and Merge / Replace / Skip / Cancel when a folder meets a folder of the same name) and an operations window that shows the queue with the speed and the time left, where an operation can be stopped, paused and resumed (Pause all holds the waiting operations too) and a waiting one dropped; the window can be closed while the work goes on.
- Rename, multi-rename, create folder, create file, move to Trash, permanent delete (with protection of the home folder and everything above it).
- Clipboard: Ctrl+C copies and Ctrl+X cuts the marked items (or the row under the cursor), Ctrl+V pastes into the folder under the cursor or the folder shown; a copy is shared with Finder or Explorer through the system clipboard, a cut is app-internal (`FileClipboard`, `src/ops/Clipboard.{h,cpp}`). The Edit menu also copies text: *Copy path and name*, *Copy name* and *Copy path* put the paths of the marked items, their names, or the folder shown on the system clipboard (`PaneWidget::copyPaths`, `copyNames`, `copyDirectoryPath`).
- Marking: rubber-band selection, mark/unmark, select / unselect group by wildcard, select all.
- Quick search, live filter, optional hidden-file display, optional folder sizes, a per-pane choice of which columns the file list shows and in which order (with a per-pane hiding of name extensions), and folder listings refreshed automatically when another program changes the folder.
- Thumbnails: a per-pane switch, for the session only (`Ctrl+Shift+1`, a toolbar button and a View-menu item; every pane starts with it off), that shows a small picture (32 px) in the place of the type icon in the detailed list. While it is on, `Ctrl+1` swaps that pane between the list and the tile view — the files as a grid of pictures with their names below — and `Ctrl+wheel` over the tiles sizes them (48–256 px; the edge is remembered under `files/thumbnailEdge`). The engine (`src/ops/Thumbnails.{h,cpp}`) detects images by the suffixes the process's image readers report, decodes on its own two worker threads only for the rows on screen, and keeps the pictures in a 64 MiB memory cache and a 200 MiB disk cache under the user's cache location, made at the first write; a pane with the switch off never touches the cache (`GridProxyModel` lays the tiles out).

### Viewer and editor
- A text viewer and editor (`src/viewer/ViewerWindow.{h,cpp}`) opened from a pane; a file of a known type opens in color (`src/viewer/Highlighter.{h,cpp}` colors keywords, strings, comments, numbers and preprocessor lines by rule, in the syntax colors of the scheme in use). The coloring is rule-based, not a parser; there is no on/off switch, and a window that is already open keeps its colors when the theme changes.
- An image viewer (`src/viewer/ImageViewerWindow.{h,cpp}`): `F3` or `F4` on an image file opens the picture there instead (`Enter` and a double-click still open it with the system's application). It opens fitted to the window; `+`/`=`/`-` zoom and `0` is 100 %, `Enter` fits again, dragging and the arrow keys pan, `N`/`P`/`PgDn`/`PgUp` walk the folder's pictures (the pane's order; by name when the path was typed), an animated GIF plays, `Esc` closes, and the window closes with the main window. The file is read and decoded off the GUI thread under a 256 MiB bound; a picture that cannot be shown gets a message and an *Open it with its application* button. The formats are what Qt reads (PNG, JPEG, GIF, BMP, ICO, SVG always; WebP and TIFF where the image-format plugins are installed); HEIC and camera RAW are not supported.

### Tools (`src/tools`)
- **Content search** — regex search in file names and contents, results shown in a table (`SearchWindow`, `FileSearch`).
- **Multi-rename** — rule-based renaming with a live preview (`MultiRenameWindow`, `RenameRules`).
- **Duplicate finder** — scan by size, then partial hash, then full hash (`DuplicatesWindow`, `DuplicateFinder`).
- **Checksums** — MD5, SHA-1, SHA-256, SHA-512 and CRC32; compute and verify against checksum files (`ChecksumWindow`, `Checksums`).
- **Compare and line diff** — side-by-side comparison of two files with a line diff (`CompareWindow`, `LineDiff`).
- **Properties** — size and item counts for the selection (`PropertiesWindow`).

### Shell integration
- Open files with their default application, open the current folder in a terminal (`src/ops/Shell`), per-OS terminal selection.

### Appearance and command line
- Nine colour schemes in `src/app/Theme.cpp`: `default`, `default-dark`, `solarized-light`, `solarized-dark`, `monokai`, `gruvbox-dark`, `dracula`, `nord`, `one-dark`; light / dark / follow-system mode; text scaling.
- An Edit menu with Cut, Copy and Paste (the clipboard commands above) and, after a separator, Copy path and name, Copy name and Copy path; the context menu of a file list offers the same, the last three under *Copy to clipboard*, and a Paste button in each pane's tool bar as well.
- A command line inside the window (`src/app/CommandLine`) with history.

### Update and packaging
- Self-updater (`src/app/Updater`): checks the GitHub Releases API, picks the platform archive, verifies its SHA-256 digest against the release's digest, and swaps the app in after it quits. The Help menu has a "Check for updates at startup" toggle, but no check runs at startup today (`Updater::checkQuietly()` has no caller).
- Off-screen rendering mode (`--render <png>`; `--tiles` renders the tile view) for checking the look from scripts and tests.

## Use Cases

1. **Reorganise a folder tree** — open two tabs, mark files with the keyboard, copy or move them to the other pane with one shortcut; stop or skip on conflicts.
2. **Clean up downloads** — find duplicates by content hash, check sizes in Properties, send groups to the Trash.
3. **Bulk rename photos or logs** — define a rename rule, preview the new names, apply.
4. **Verify a download** — compute a checksum and compare against a published `.sha256` / `.md5` file.
5. **Find where a string occurs** — search file contents by regex across a folder tree, open a hit in the editor.
6. **Compare two config files** — open them in Compare and read the line diff.
7. **Copy files between any two folders** — copy in one tab, paste in another, or to and from Finder or Explorer.
8. **Headless look check** — `rust-commander --render shot.png --theme dark --path <folder>` to render the main window to a PNG without showing it.

## Roadmap

The following are **candidate** follow-up ideas collected during project documentation. They are not planned work, have no SPEC, and are listed here so a later `/moai plan` can pick from them.

1. **Updater hardening** — make the release digest mandatory, use a unique temp directory, quote paths in the generated helper scripts, and stream the download; the network and install parts of `Updater` have no tests (only `Updater::isNewer` is covered, by `tests/mainwindow.cpp`).
2. **Restore the `panewidget` test slots** — done (uncommitted at the time of writing): the 25 tests are slots again and 24 run; the 25th, the folder-tree test, is skipped until item 3 is fixed.
3. **Folder tree cannot follow hidden-flag folders** — done (uncommitted at the time of writing, SPEC-UI-001): the tree model keeps hidden folders and a proxy hides them unless they are on the path to the folder shown.
3. **Wire up the startup update check** — call `Updater::checkQuietly()` when `Settings::updatesAtStart()` is set, or remove the toggle and the unused method.
4. **Remove the unconditional `qWarning() << "PROBE selectGroup"`** in `src/app/MainWindow.cpp` (`selectGroup`), which prints on every Select group.
5. **Pinned, reproducible toolchain** — CMake presets with the Qt version pinned (as CI does with `RC_QT_VERSION`); add `clang-format` and `clang-tidy` configuration.
6. **Linux** — either a Linux build and CI job, or an explicit "not supported" statement in the README.
7. **Version bump procedure** — done: the version is written once, in `project(... VERSION ...)` of `CMakeLists.txt`; `APP_VERSION` and the macOS `Info.plist` (`CFBundleVersion`, `CFBundleShortVersionString`, via `${MACOSX_BUNDLE_*}` placeholders) both derive from it. CI reads it from the same call.
8. **Windows hard-link identity in DuplicateFinder** — the duplicate scan uses Unix `stat` identity to tell hard links apart; review the Windows behaviour.
9. **README refresh** — done in the working tree (uncommitted at the time of writing): the branch description, the test count (eighteen programs) and the CI artifacts (DMG and NSIS installer alongside the two zips) now match the code, and the untrue "checks at startup" sentence is gone.
