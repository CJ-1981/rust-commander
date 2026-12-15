# Rust Commander

A dual-pane file manager for macOS and Windows, in the spirit of Total Commander: two file lists side by side, driven by the keyboard, with a viewer, an editor and a set of tools — search, multi-rename, duplicate finder, checksums, file comparison — built in.

The name has stayed, although this version is not written in Rust: it is C++20 with Qt 6. The earlier Rust/egui version — the releases up to and including v0.1.9 — is in the repository's history; nothing on `main` uses Rust.

## Install and update

Installers are on the [releases page](https://github.com/CJ-1981/rust-commander/releases):
a DMG for macOS (drag the app to where you keep your apps) and an NSIS
installer for Windows (`rust-commander-<version>-windows-setup.exe`), plus
plain zip archives for both platforms. Releases are published when a `v*` tag is pushed; every push to
`main` also produces per-commit artifacts on the workflow run.

The app **updates itself**: Help → *Check for updates…* asks GitHub's
releases for the newest version, and — after you press *Install now* —
downloads it, checks it against the release's own SHA-256 digest, swaps it
in and relaunches. For an unattended update from the command line:
`scripts/upgrade.sh` on macOS, `scripts/upgrade.ps1` on Windows.

### Signing

The macOS builds are signed with a **self-signed certificate** ("Rust
Commander"), so the signature — and macOS's permission grants — survive
updates. Make one on your machine and hand it to CI:

```bash
scripts/gen-cert.sh        # creates and trusts the identity, prints the base64 P12
```

Put the printed base64 in the repository secrets `MACOS_CERT_P12`,
`MACOS_CERT_PASSWORD` and `MACOS_SIGNING_IDENTITY` (= the identity name the
script printed). CI signs every build with it. Without the secrets, builds
are ad-hoc signed: macOS then calls the app *"unidentified developer"* the
first time (right-click → **Open**, or allow it under Privacy & Security),
and asks again after each update. If it ever says *"damaged"*:
`xattr -rd com.apple.quarantine /Applications/rust-commander.app`.

## Screenshots

The main window, in the dark and the light theme:

![Main window, dark theme](docs/screenshots/main-dark.png)
![Main window, light theme](docs/screenshots/main-light.png)

The tree of folders beside the file list (`Ctrl+Shift+T`):

![Folder tree](docs/screenshots/folder-tree.png)

The tools — Compare files, Multi-rename with its preview, Checksums:

![Compare files](docs/screenshots/compare.png)
![Multi-rename](docs/screenshots/multirename.png)
![Checksums](docs/screenshots/checksums.png)

## Status

**The Qt version is released.** The builds on the [releases page](https://github.com/CJ-1981/rust-commander/releases) from v0.2.13 up are this version — macOS (Apple Silicon and Intel) and Windows. The releases up to v0.1.9 are the older Rust/egui version, which lives in the repository's history. Building from source as described below still works, of course.

## Features

### What's new in v0.5.0

- **Embedded terminal pane (`SPEC-TERM-001`):** Integrated terminal dock (`Ctrl+\``) at the bottom or right with active-pane `cd` sync, PTY support on macOS/POSIX, and Windows fallback.
- **Brief view (`SPEC-BRIEF-001`):** Compact multi-column name-only view (`Ctrl+F1`) and Full/Details view (`Ctrl+F2`).
- **Branch view on selected folders (`SPEC-BRANCH-001`):** Flat view scoped to only the currently selected folders (`Ctrl+Shift+B`).
- **Quick-search jump (`SPEC-QUICKJUMP-001`):** Total Commander-style `Alt+Letter` quick-search jump without hiding rows, plus `quickSearchAltOnly` preference.
- **Portable settings export/import (`SPEC-PORTABLE-001`):** One-file JSON backup and restore of all preferences, shortcuts, workspaces, and layouts via **File** or **Settings**.

### What's new in v0.4.x

- **Total Commander `Ctrl+Arrow` folder opening (`SPEC-CTRLARROW-001`):** `Ctrl+Left` opens the cursor folder in the left pane, `Ctrl+Right` in the right pane, and `Ctrl+Up` in a new tab.

- **SFTP folders (`SPEC-SFTP-001`):** Browse, copy, move, rename, and delete on SFTP servers (`sftp://...`) using `libssh2`, system `~/.ssh/config`, `ssh-agent`, identity files, TOFU host-key prompts, and atomic temp-file uploads.
- **File basket (`SPEC-BASKET-001`):** Collect files and folders from different locations into a session-scoped basket and run file operations on them together.
- **Compare folders (`SPEC-DIRCMP-001`):** Non-recursive folder comparison with optional content comparison, summary window, and one-click selection in both panes.
- **Clipboard history (`SPEC-CLIPHIST-001`):** In-memory history (`Ctrl+Shift+V`) for text, files, and images with search, privacy filters, pause, and paste into the active pane.
- **Command palette (`SPEC-PALETTE-001`):** Quick action launcher (`Ctrl+Shift+P`) across all menus and context actions with MRU ordering.
- **Settings dialog & shortcut editor (`SPEC-SETTINGS-001`):** Searchable preferences (`Ctrl+,`), custom shortcut editor with conflict detection, and terminal app selector.
- **Tool bar & context menu customization (`SPEC-BARS-001`):** Reorder, hide, or restore tool bar buttons and context menu items, plus a toggle for the function-key row.
- **Single panel & stacked layout (`SPEC-PANELS-001`):** Toggle the second pane (`Ctrl+Shift+U`) or stack panes vertically.
- **Hex viewer (`SPEC-HEX-001`):** Lazy-loading hex viewer (`Shift+F3`) for binary and multi-gigabyte files.
- **Editor upgrades (`SPEC-EDIT-001`):** Line numbers, find & replace (`Ctrl+F`), and automatic reload on external file changes.
- **Sort order & empty-folder message (`SPEC-SORT-001`):** Natural vs. alphabetical sort, folders-first toggle, and an empty-folder indicator.

### Two panes

- Two file panes side by side, with a divider that can be dragged. A double-click on the divider gives both panes the same width; `Ctrl+U` swaps them.
- Folder tabs in each pane: `+` or `Ctrl+T` opens a tab on the folder shown, tabs can be dragged into order, a double-click on a tab gives it a name, and `×` closes it (the last one stays). The tabs of both panes are back at the next start.
- A right-click on a tab opens its menu: New tab, Rename…, *Lock tab*, *Keep tab open*, *Reopen closed tab*, Close tab and *Close other tabs*. A locked tab stays on its folder: any move to another folder opens in a new tab beside it, and Back and Forward have nothing to offer. A kept tab shows a pin instead of `×`, and Close tab and Close other tabs leave it alone; clicking the pin gives the `×` back. Both are remembered between starts. *Reopen closed tab* brings back the last tab you closed, with its name and its ticks, up to ten per pane while the app runs.
- A line over the tabs marks the active pane, which is the one the shortcuts act on. Clicking in a pane, or pressing `Tab`, makes it the active one.
- `Alt+Left` and `Alt+Right` go back and forward through the folder history of the tab. Coming back to a folder brings back its cursor and selection, as far as they still exist.

### Selecting

- With the mouse: a click selects one row, `Ctrl`+click adds or removes a row, and `Shift`+click selects a range. Pressing an unselected row and moving the pointer selects the rows in between; pressing empty space draws a rubber band over the rows it touches.
- With the keyboard: the arrow keys, `Shift`+arrows, `Ctrl`+arrows, `Insert` or `Space`, and `Ctrl+A`. The reference below has them all.

### Copying, moving and deleting

- Drag and drop between the panes, in both directions, to copy or to move. Release and choose *Copy here* or *Move here*, or hold `Ctrl` to copy and `Shift` or `Alt` to move. Dropping onto a folder row puts the files into that folder.
- Files can also be dropped on a tab of either pane: they go into that tab's folder by the same rule, and the tab is not switched to. A drag held over a tab for a moment switches to it.
- A tab can be dragged out of its bar into the other pane: it moves there with its folder, name and ticks. Hold `Ctrl` to copy it instead. A pane's last tab is not moved.
- Files dragged in from Finder or Explorer are copied. Dragging out to Finder or Explorer copies too: nothing is ever taken away from where it was. A folder cannot be dropped into itself or into its own contents.
- `F5` copies and `F6` moves the selection to the other pane. `F7` creates a folder, `Ctrl+N` a file, and `F2` renames.
- File operations run on a worker thread, one at a time, and show one *operations window*: the running operation with a bar, its speed and about how long is left, and the operations waiting behind it, each with a *Cancel* that drops it without touching the running one. *Stop* stops the running operation, held or not. *Pause* holds it and *Resume* lets it go on; *Pause all* also starts the waiting operations held, and *Resume all* releases them. Closing the window or pressing `Esc` only closes it: the work goes on, and *Window > Operations* brings it back while operations exist. The window opens by itself for an operation that takes a moment, closes by itself when the last one ends, and a move to the Trash is listed with no bar. When something with that name is already there, the choice is *Replace*, *Skip*, *Keep both*, *Rename*, *Replace all*, *Skip all* or *Cancel*; *Replace all* and *Skip all* are offered only when the job can ask more than once, which is several items or a folder. *Keep both* writes the item under the next free numbered name (`report 2.pdf`, then `report 3.pdf`) and touches nothing; *Rename* asks for a name and refuses one that is taken or not allowed. When a folder meets a folder of the same name, the question is *Merge*, *Replace*, *Skip* or *Cancel*: *Merge* puts the contents in, asking about each file; *Replace* moves the folder that is there to the Trash first, and Undo brings it back. Folders deeper inside merge without a question. A move within one volume is a rename; across volumes it is a copy and a delete.
- `F8` or `Del` moves the selection to the Trash, after a confirmation. `Shift+Del` deletes it for good, also after a confirmation. The home folder, and everything above it up to the root of the volume, are never deleted.
- When an operation is over, both panes show what is there now.

### Copy, cut and paste

- `Ctrl+C` copies the marked rows to the clipboard, or the row under the cursor when nothing is marked. `Ctrl+X` cuts them: their icons are dimmed until the cut is over. `Ctrl+V` pastes into the folder under the cursor when that folder is the only thing selected, otherwise into the folder shown.
- The three keys act on the active pane, and only while the keyboard is in a file list. In a text field they edit text, as they do everywhere. The same commands are in the Edit menu (Cut, Copy, Paste), in the context menu of a file list, and *Paste* is a button in each pane's tool bar.
- A Copy stays on the clipboard and can be pasted again and again, until something else is copied or cut. A Cut is over once it is pasted, whatever becomes of the move, and cannot be pasted a second time. `Esc` in a file list calls a cut off; a copy it leaves as it is.
- Files copied in Finder or Explorer can be pasted in. A Copy made here can be pasted into Finder or Explorer as well. A Cut works inside the app only: no system agrees on what a cut file is.
### Copying a path as text

- The Edit menu has three more commands, which have no key: *Copy path and name* puts the full path of each marked item on the clipboard as text, one to a line, or of the row under the cursor when nothing is marked; *Copy name* puts only the names; *Copy path* puts the folder shown in the active pane. They are also in the context menu of a file list, under *Copy to clipboard*.
- The text is pasted into a terminal, an editor or a message as it is: paths as the app spells them, names without quotes around them.
- The clipboard holds one thing. After `Ctrl+C` on files, a *Copy path and name* ends that copy, and there is nothing to paste until `Ctrl+C` is pressed again. A cut is not affected.

- A paste runs like `F5` and `F6`: on a worker thread, in the operations window, with *Stop* and the same question as `F5` when something with that name is already there. A folder is never pasted into itself or into its own contents. What has vanished since it was copied, or is already in the folder, is left out, and a message says how many; when everything was left out, nothing runs.

### Undo and redo

- `Ctrl+Z` / `Ctrl+Shift+Z` (at the top of the Edit menu) undo and redo file operations in the active window: copy, move, rename, multi-rename, new folder, and trash (`F8`). The keys work while the cursor is in a file list; in a text field or the editor they undo the text. The history holds the last 10 operations and lasts until the app quits.
- Undo never deletes for good and never overwrites. A file or folder that *Replace* overwrote went to the Trash first and comes back with the undo; undoing a copy moves the copies to the Trash. An item whose place has been taken again is not touched, and a message says which.
- Permanent delete (`Shift+F8`), a new file and a save in the editor are not recorded. Where the Trash is not available, *Replace* deletes as before and that one operation cannot be undone; Undo then says so and skips it.

### Looking at files

- `F3` opens the item under the cursor in the built-in viewer, read-only. `F4` opens it in the editor, where `Ctrl+S` saves and closing with unsaved changes asks first. A picture opens in the image viewer instead, from either key — there is nothing in a picture to edit. It opens fitted to the window; `+` or `=` zooms in, `-` zooms out, `0` is 100 %, and `Enter` fits again. Dragging or the arrow keys pan while the picture is larger than the window. `N` or `PgDn` shows the next picture of the folder and `P` or `PgUp` the previous one; an animated GIF plays; `Esc` closes. A picture that cannot be shown says so and offers to open it with its application. The formats are the ones Qt reads on your machine: `PNG`, `JPEG`, `GIF`, `BMP`, `ICO` and `SVG` are always there, `WebP` and `TIFF` wherever Qt's image-format plugins are installed; HEIC and camera RAW are not supported. `Esc` closes the text viewer and the editor (the editor asks about changes first, as closing with the mouse does). `Tab` indents in the editor. Files are saved in the encoding they had (a file that isn't UTF-8 is taken byte for byte, so nothing is replaced), with the line endings they had. Text typed in an encoding that can't hold it turns the file into UTF-8, and the window says so. A file that is not text is not shown; a button opens it with its application instead. A file of a known type (C/C++, CMake, Markdown, JSON, INI/TOML, shell, Python, JavaScript/TypeScript, Rust, HTML, CSS, XML, YAML, Dockerfile) is shown in color, in the colors of the theme.
- `Enter` or a double-click enters a folder. A file opens with the application the system uses for it.
- Columns for name, size, type, date modified, created and extension; click a header to sort. A right-click on a header opens a menu with a tick per column, *Move left* and *Move right*, and *Hide extensions*, which shows the names without their extensions. The Name column has no tick: it is always shown, and always first. Each pane keeps its own choice between starts. In a narrow pane the columns give way: Created and Extension first, then Type, the date modified and the size; Name always stays. `Ctrl+H` shows hidden files. `Ctrl+L` computes the sizes of folders in the background for as long as the switch is on; a size that was measured stays measured, and marking a folder with `Space` measures it on the spot.
- Each pane has a *Thumbnails* switch — a button in its tool bar and an item in the View menu (`Ctrl+Shift+1`) — that holds for the session only. A pane starts with it off and looks exactly as before; nothing is made or stored for it. On, the detailed list shows a small picture of every image file in the place of its type icon, and the rows are 40 px high. The pictures are made in the background, for the rows on screen, and kept — in memory for the session, in a folder of the user cache for good — so a folder of pictures is fast the second time.
- With the switch on, `Ctrl+1` (*Tiles* in the View menu) swaps the pane between the detailed list and the tile view: the files as a grid of pictures with their names below, on up to two lines cut with an ellipsis (without the extension where *Hide extensions* is set); a folder or a file that has no picture shows its icon at the tile's size. `Ctrl+wheel` over the tiles sizes them, between 48 and 256 px, and the size is remembered. Everything the list does works on the tiles too — marking, the rubber band, quick search, the live filter, drag and drop, the context menu, the dimming of cut and hidden items — and turning the switch off from the tiles brings the detailed list back with the cursor and the marks where they were.
- A live filter (`Ctrl+F`): only the names containing all the typed words are listed.
- Quick search: typing letters while the list has the keyboard opens a small field over the list, and the cursor jumps to what answers — plain text or `*`/`?` wildcards. `Enter` keeps what it found, `Esc` puts the cursor back where the search began.
- The path bar shows the folder as buttons to click through. Clicking empty space in it, or typing, turns it into a field: `~` and paths relative to the folder shown are understood, folder names are completed while typing, `Enter` goes there and `Esc` gives up.
- Each pane's tool bar carries the tools at hand: the theme menu, bigger and smaller text, the tree of folders, the directory hotlist, Compare files, and the navigation and file buttons.
- A folder refreshes by itself when other programs change it.

### The tools

The File menu gathers the tools. Each works on the folder shown and the selection of the active pane.

- **Search files** (`Ctrl+F3`): finds files and folders by name, and on request by what is in them — plain text or a regular expression — with limits on size and on the date modified, hidden files included or not, and a cap on how much is found. The search runs on a worker thread; results arrive while it goes. From the results: open, show the file in its folder, copy.
- **Multi-rename** (`Ctrl+M`): renames many files at once. A mask says what the new name is made of — the old name and extension in ranges (`[N2-5]`), a counter (`[C10+5:3]`), the parts of the file's date (`[Y][M][D]`), and upper, lower or capitalized from a point on (`[U]`, `[L]`, `[F]`) — then find and replace (regular expressions with groups), underscores, and the case. A preview lists what every name will become before anything is applied.
- **Find duplicate files** (`Ctrl+Shift+D`): files with the same content are grouped, told apart first by size, then by a taste of their bytes, then by a full hash. Marking chooses what stays; the marked files are removed, to the Trash or for good, and only while they are still what was scanned.
- **Checksums**: hashes files and folders — MD5, SHA-1, SHA-256, SHA-512 or CRC32 — and checks files against a checksum file in the shape `sha256sum` writes: the sum, two spaces, the name.
- **Compare files**: two texts side by side with the lines that differ tinted and the parts that differ marked. *Next* and *Previous difference* walk the changes, the sides can be swapped, and spaces at the end of a line, line endings and blank lines can be ignored. Two files selected in a pane are compared right away; with less chosen, the window opens with the fields to fill in.

### Around it

- A theme from the View → Theme menu: the light and the dark of the system, or a famous scheme of its own — Solarized Light, Solarized Dark, Monokai, Gruvbox Dark, Dracula, Nord and One Dark. *Like the system* follows the system when it changes; an explicit choice takes the window frame — the title bar — with it. The same menu hangs off the theme button in each pane's tool bar.
- The size of the text: `Ctrl+wheel` over the app zooms in and out (over the tiles of the tile view it sizes the tiles instead), View has *Bigger text* (`Ctrl+Alt+=`), *Smaller text* (`Ctrl+Alt+-`) and *Normal size*, and the choice is remembered.
- Favorites (Go → Favorites; `Ctrl+D` adds the folder shown) and the volumes of the computer (Go → Volumes).
- Workspaces (Go → Workspaces): *Save tabs as workspace…* stores the tabs of both panes — each folder and the name you gave its tab — under a name. The submenu then lists the saved workspaces; picking one brings both panes back in one step, and *Remove workspace* takes one off the list. A workspace holds the tabs only: not which tab is active, not the filter, not the divider.
- A terminal in the folder shown: `Ctrl+Alt+T` or the *Terminal* button. On Windows it starts Windows Terminal when that is installed, and Command Prompt otherwise.
- A command line in the bottom row (`Ctrl+K` brings the cursor there): `cd` goes to a folder, `view` and `edit` open the viewer and the editor, a path that is there is opened or entered, and anything else starts as a program with the rest as its arguments. `~` and relative paths are understood, names complete while typing, the arrow keys walk what was run, and `Esc` gives the keyboard back to the files.
- The function keys as buttons along the bottom of the window, for anyone who would rather click: `F3` View, `F4` Edit, `F5` Copy, `F6` Move, `F7` New folder, `Shift+F6` Rename, `F8` Delete and `Shift+F8` Delete for good.
- The window size and position, the divider, the theme, the favorites, the tabs with their names and their Lock and Keep tab open ticks, and the workspaces are remembered between starts. A tab you named keeps its name after a restart.

## Keyboard reference

The shortcuts act on the active pane. `Ctrl` below is the Command key on macOS. Hidden files are `Ctrl+Shift+H` there, because `Ctrl+H` hides the app. The tab keys are `Ctrl+Alt+→` and `Ctrl+Alt+←` there (and `Ctrl+Alt+Space` marks the row under the cursor), because the system keeps `Ctrl+Tab` and `Ctrl+Space` for itself.

### In the file list

| Key | Action |
| --- | --- |
| `Up`, `Down` | Move to the row above or below, which becomes the selection |
| `Shift`+`Up`, `Shift`+`Down` | Extend the selection |
| `Ctrl`+`Up`, `Ctrl`+`Down` | Move the cursor without changing the selection |
| `PgUp`, `PgDn` | One page up or down |
| `Home`, `End` | First or last row |
| `Insert`, `Space` | Mark or unmark the row under the cursor; the cursor stays where it is. A folder also gets its size measured. The arrows walk the cursor over the marks without touching them |
| letters | Quick search: jump to what answers; `Enter` keeps it, `Esc` puts the cursor back |
| `Ctrl`+`Space` | Mark or unmark the row under the cursor, and stay on it |
| `Enter` | Enter the folder, or open the file with its application |
| `Backspace` | Go to the parent folder |
| `F2`, `Shift`+`F6` | Rename the item under the cursor |
| `F5` | Copy the selection to the other pane |
| `F6` | Move the selection to the other pane |
| `Ctrl`+`C` | Copy the marked rows, or the row under the cursor, to the clipboard. In a text field it copies text |
| `Ctrl`+`X` | Cut them, for a later paste. In a text field it cuts text |
| `Ctrl`+`V` | Paste into the folder under the cursor when it is the only thing selected, otherwise into the folder shown. In a text field it pastes text |
| `Esc` | Call a cut off (a copy stays). While the quick search is open, it closes that first |
| `F7` | New folder |
| `Ctrl`+`N` | New file |
| `F8`, `Del`, `Cmd`+`Del` (macOS), `Option`+`Del` (macOS) | Move the selection to the Trash, after asking |
| `Shift`+`F8`, `Shift`+`Del` | Delete the selection for good, after asking |
| `Ctrl`+`A` | Select everything |
| Menu key, right-click | Context menu |

### Going places

| Key | Action |
| --- | --- |
| `Alt`+`Left`, `Alt`+`Right` | Back and forward in the history of the tab |
| `Alt`+`Up` | To the parent folder |
| `Alt`+`Home` | To the home folder |
| `Ctrl`+`G` | Type a path: the path bar becomes a field with the whole path selected |
| `Ctrl`+`R` | Refresh |

In the path field, `Enter` goes to the typed path and `Esc` returns to the folder buttons, dropping what was typed.

### Tabs, panes and the view

| Key | Action |
| --- | --- |
| `Ctrl`+`T` | New tab, on the folder shown |
| `Ctrl`+`Tab`, `Ctrl`+`Shift`+`Tab` | Next tab, previous tab |
| `Ctrl`+`W` | Close the tab |
| `Ctrl`+`Shift`+`W` | Reopen the tab closed last |
| `Tab`, `Shift`+`Tab` | Switch to the other pane. Not in a text field, where `Tab` moves on to the next control. |
| `Ctrl`+`U` | Swap the two panes |
| Double-click on the divider | Give both panes the same width |
| `Ctrl`+`F` | Go to the filter |
| `Ctrl`+`H` | Show or hide hidden files |
| `Ctrl`+`L` | Show or hide the sizes of folders |
| `Ctrl`+`Shift`+`1` | Thumbnails on or off in the active pane, for the session |
| `Ctrl`+`1` | Tiles in the active pane: the detailed list and the tile view swap while Thumbnails is on |
| `Ctrl`+`D` | The directory hotlist: the favorites pop up over the pane; picking one goes there, and adding the folder shown is in the list |
| `Ctrl`+`Alt`+`T` | Open a terminal in the folder shown |
| `F3`, `F4` | View, edit: the item under the cursor |
| `Ctrl`+`S` | Save in the editor |
| `+`, `-`, `0` | In the image viewer: bigger, smaller, 100 %; `Enter` fits the picture to the window again |
| `N`, `P`, `PgDn`, `PgUp` | In the image viewer: the next or the previous picture of the folder |
| `Ctrl`+`F3` | Search files |
| `Ctrl`+`M` | Multi-rename the selection |
| `Ctrl`+`Shift`+`D` | Find duplicate files in the folder shown |
| `Ctrl`+`+` | Select group: mark every name that answers to the patterns (* and ? wildcards, several separated by spaces), files, folders or both |
| `Ctrl`+`-` | Unselect group: the same, taking the marks away |
| `Alt`+`Enter`, `Cmd`+`I` (macOS) | Properties of the selection |
| `Ctrl`+`Shift`+`C` | Compare two marked files (or fill the window's fields) |
| `Ctrl`+`wheel` | Bigger or smaller text; over the tiles of the tile view it sizes the tiles instead (48–256 px, remembered); also `Ctrl`+`Alt`+`=` and `Ctrl`+`Alt`+`-` |
| `Ctrl`+`Q` | Quit |

### With the mouse

| Mouse | Action |
| --- | --- |
| Click | Move the cursor to the row; the marks stay as they are |
| `Ctrl`+click | Mark or unmark a row |
| `Shift`+click | Mark the range between the two rows |
| Press an unmarked row and move the pointer | Mark the rows in between |
| Press empty space and move the pointer | Rubber band over the rows it touches |
| Press a marked row and move the pointer | Drag the marked files |
| `Ctrl`, or `Shift` or `Alt`, held when dropping | Copy, or move, without asking |
| Double-click | Enter the folder, or open the file |

## Building from source

### Requirements

- CMake 3.21 or newer, and Ninja.
- Qt 6.10 with its base (which has Widgets, Concurrent and Test) and `qtsvg`. The CMake files accept Qt 6.5 or newer, but the project is tested with Qt 6.10.3.
- On macOS, the Xcode command line tools. On Windows, Visual Studio 2022 with its C++ tools (MSVC).

### Getting Qt

Qt can be fetched with [aqtinstall](https://github.com/miurahr/aqtinstall):

```sh
python3 -m pip install aqtinstall
aqt install-qt mac desktop 6.10.3 clang_64 --outputdir ~/Qt                 # into ~/Qt/6.10.3/macos
aqt install-qt windows desktop 6.10.3 win64_msvc2022_64 --outputdir C:\Qt   # into C:\Qt\6.10.3\msvc2022_64
```

`qtsvg` is among what these commands install by default; `--archives qtbase qtsvg` limits the download to what this project needs, which is what CI does. Qt's package for macOS is universal, for Apple Silicon and Intel.

### macOS

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$HOME/Qt/6.10.3/macos"
cmake --build build
open build/bin/rust-commander.app
```

The result is `build/bin/rust-commander.app`, which needs macOS 13 or newer. Adding `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` builds it for both kinds of Mac at once, as CI does.

### Windows

In a prompt where the MSVC tools are set up, such as *x64 Native Tools Command Prompt for VS 2022*:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=C:\Qt\6.10.3\msvc2022_64"
cmake --build build
.\build\bin\rust-commander.exe
```

The result is `build\bin\rust-commander.exe`. A build uses the Qt it was built with, so on Windows Qt's `bin` folder has to be on the `PATH` to start it from the build folder.

To give a build to someone else, let Qt's tools put the libraries next to it: `macdeployqt build/bin/rust-commander.app` on macOS, `windeployqt build\bin\rust-commander.exe` on Windows.

## Tests

```sh
ctest --test-dir build --output-on-failure --timeout 120
```

The tests run on Qt's offscreen platform, which CMake sets for them, so no window appears. There are twenty test programs, for the file model, the file view, the file operations, the system hooks, the operation runner, the operations window, the clipboard, the path bar, the pane, the main window, the viewer, the file search, multi-rename, the duplicate finder, checksums, file comparison, the dialogs, the command line, the thumbnails and the image viewer.

One test, `TestFileOps::trash`, is left out unless `RC_TEST_TRASH=1` is set, because it puts files into the real Trash (the Recycle Bin on Windows). CI sets it:

```sh
RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120
```

`--render <file.png> [--theme light|dark] [--path <folder>] [--tiles]` makes the program draw its window to a PNG file and exit, with nothing appearing on screen; with `--tiles` the panes show the tile view. It uses the offscreen platform and keeps its settings apart from the real ones, so it is safe to run from scripts.

## Continuous integration

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) builds, tests and packages on every push to `main` or `qt` and on every pull request: a macOS app bundle for Apple Silicon and Intel, and a Windows folder with its Qt libraries, both as zip archives attached to the run — along with a DMG for macOS and an NSIS installer for Windows. On macOS the packaged program is also started from its archive, without a window, to check that it runs with only what the package holds.

A GitHub Release with those four packages is created only when a tag of the form `v<number>` is pushed. Pushing a branch publishes nothing.

## License

The application is under the MIT license; see [LICENSE](LICENSE).

Qt is linked dynamically and used under the GNU LGPL v3. The Qt libraries are not part of this repository's source; the packaging puts them next to the program.

The icons come from [Lucide](https://lucide.dev), under the ISC license.
