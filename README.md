# goScreenAddendum

Companion for [goScreen](https://www.goscreen.info/) that restores **numbered screen-page buttons in the system tray** (notification area).

Older goScreen builds could show one clickable page button per virtual desktop in the tray, next to the clock. That capability is no longer available in current goScreen. This project recreates it as a separate small app that talks to a running goScreen instance.

## Copyright and no reverse engineering

**goScreen** is Copyright (c) 1998-2026 Andrei Gourianov. All rights in goScreen remain with its author. This project is an independent companion; it is not affiliated with or endorsed by Andrei Gourianov, and it does not redistribute goScreen.

**goScreen Addendum** is Copyright (c) 2026 Brent B. Powers. See `NOTICE` for the full attribution text.

**License:** [PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0) (see `LICENSE`). Noncommercial use and redistribution under that license only; copyright and required notices must be preserved. Commercial use, or use in a closed-source product outside those terms, needs a separate written permission from the copyright holder.

**There has been no reverse engineering of goScreen.** This addendum was built only from:

- Public goScreen documentation (including the documented `-page=N` command line)
- Ordinary inspection of goScreen’s user settings in the current-user registry
- Standard Windows APIs (find the running process, tray icons, start the documented CLI)

No goScreen binary was disassembled, decompiled, or otherwise reverse engineered. No goScreen source, resources, or private protocols are included or reused here.

## What it looks like

Reference behavior (legacy goScreen): one small numbered button icon per page (`1` … `N`) in the **system tray / notification area**. The active page is highlighted.

There is **no** floating strip or other on-screen window. The addendum is tray-only. goScreen’s Control bar / Window map remain unchanged.

On modern Windows, tray icons may sit in the overflow (`^`). Pin them to “Always show” if you want them visible on the taskbar. The first time you run the addendum, drag the page icons into left-to-right `1` … `N` if needed; Explorer keeps that order afterward.

## How it works

1. On startup, refuse to run (modal dialog) if goScreen Addendum is already running.
2. If `goScreen.exe` is not running yet (common when both are set to start at logon), show a single **greyed** tray icon and poll until goScreen appears; then continue as below. Tooltip: “waiting for goScreen”. Left-click or **Restart** retries immediately. **Exit** still quits.
3. Locate a running `goScreen.exe`, read its command line, and load page count / Control bar appearance from the **same** settings store that instance uses (default registry, `-profile=NAME`, or a configuration file — see below).
4. Add one `Shell_NotifyIcon` entry per page, with an icon painted to resemble Control bar buttons.
5. On left-click, switch pages by launching that same executable with `-page=N`, preserving the config file / profile arguments when present.
6. **Highlighting:** no button is highlighted at startup. After the first click in this addendum, the last page selected here stays highlighted. Switches made inside goScreen (Window map, Control bar, hotkeys, etc.) are **not** detected.
7. Right-click a tray icon:
   - **Restart goScreen Addendum** — reload page count and appearance from the running goScreen instance (use this after changing the number of screens in goScreen).
   - **Exit goScreen Addendum**

### Finding `goScreen.exe`

goScreen is often under `C:\Program Files\goScreen\`, but it can be installed elsewhere. The addendum uses the path of a **running** `goScreen.exe` process (Win32 `QueryFullProcessImageName`). If goScreen is not running at startup, the addendum waits in the tray (greyed icon) instead of failing.

### Configuration source (registry, profile, or INI)

By default goScreen stores settings under:

```text
HKEY_CURRENT_USER\Software\Andrew Guryanov\goScreen
```

goScreen’s documented CLI also allows:

| How goScreen was started | Settings the addendum reads |
|--------------------------|-----------------------------|
| (no config / profile args) | Default registry tree above |
| `-profile=NAME` (e.g. `-profile=remote`) | `HKCU\Software\Andrew Guryanov\goScreen\NAME\...` |
| First argument is a settings file (e.g. `t.goscreenini`) | That INI file (`[Main]` / `[WndMap]`), not the registry |

Examples (from goScreen’s public docs):

```text
"C:\Program Files\goScreen\goScreen.exe" -profile=remote
"C:\Program Files\goScreen\goScreen.exe" "D:\configs\t.goscreenini"
```

The addendum inspects the running process command line and follows the same choice. Page switches keep that config file or `-profile=` so goScreen targets the correct instance settings.

| Purpose | Location | Notes |
|--------|----------|--------|
| Page count (preferred) | `Main\NumScreens` or `[Main] NumScreens` | Integer page count |
| Page count (fallback) | `WndMap\Layout` or `[WndMap] Layout` | Two integers (rows cols); product = page count |
| Appearance | `Main` Font / FontDpi / ButtonColors / IconWidth | Painted into tray icons |

Do **not** rely on legacy values such as `Main\SysTrayButtons`, `TrayIcons`, or `Main\Attach`.

There is no known value for the **currently active** page. Active state is tracked only inside this addendum (last tray icon clicked here).

### Multiple goScreen instances

**goScreen Addendum does not support multiple instantiations of goScreen** (for example one instance per monitor with different `-profile=` / `-monitor=` arguments). It attaches to a single running `goScreen.exe` (the first one found) and ignores any others. Use one goScreen instance with this addendum.

## Architecture

**Stack:** C++ / Win32, CMake, MSVC (x64), Unicode build.

```text
goScreenAddendum/
  README.md
  LICENSE
  NOTICE
  CMakeLists.txt
  src/
    main.cpp                 # wmain; -h/-v/-x/-r; detached --tray-worker
    App.hpp / App.cpp        # app lifetime
    TrayPageIcons.*          # one NotifyIcon per page; click → -page=N
    LegacyGoScreenTray.*     # clear leftover goScreen numbered tray tips
    GoScreenConfig.*         # NumScreens, Font, ButtonColors
    GoScreenProcess.*        # find running exe, launch -page=N
    Appearance.*             # registry font/colors → GDI
    Version.hpp
```

| Module | Responsibility |
|--------|----------------|
| `GoScreenProcess` | Find running `goScreen.exe` + command line; `CreateProcess` with config/`-profile=`/`-page=N` |
| `GoScreenConfig` | Read `NumScreens` / appearance from default registry, named profile, or INI |
| `Appearance` | Turn font/color strings into GDI objects |
| `TrayPageIcons` | Hidden tray-host HWND; page icons; Restart / Exit menu |
| `LegacyGoScreenTray` | Remove leftover goScreen page-tip tray entries; set `SysTrayButtons=0` |
| `App` / `main` | Single-instance lock; require goScreen; detached tray worker |

**Highlighting:** none at startup; after a click in this app, highlight the last selected page only.

## Build

Requirements: Visual Studio with MSVC (2022 or newer) and CMake 3.20+.

```bat
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

Use `"Visual Studio 17 2022"` instead if that is what you have installed.

Output: `build\Release\GoScreenAddendum.exe` (single native EXE, no extra runtime).

To pack a release zip (`dist\GoScreenAddendum-<version>-win64.zip` with the EXE, `LICENSE`, `NOTICE`, and `README.md`):

```bat
powershell -NoProfile -File scripts\package-release.ps1
```

## Requirements

- Windows (same machine as goScreen)
- goScreen available on the same machine (may start after the addendum; see waiting icon above)
- Exactly one goScreen instance once active (see [Multiple goScreen instances](#multiple-goscreen-instances))
- Permission to start that same `goScreen.exe` with `-page=N` (and its config/`-profile=` args)
- MSVC + CMake to build from source

## Version

Current version: **1.1.0** (`src/Version.hpp`).

```bat
GoScreenAddendum.exe -h
GoScreenAddendum.exe -v
GoScreenAddendum.exe -x
GoScreenAddendum.exe -r
```

| Flag | Also accepted | Effect |
|------|---------------|--------|
| `-h` | `--help`, `/h`, `/?` | Print brief help and exit |
| `-v` | `--version`, `/v` | Print version and exit |
| `-x` | `--exit`, `/x` | Exit the running addendum (same as tray **Exit**). No-op with a short message if it is not running |
| `-r` | `--restart`, `/r` | Reload page count / appearance in the running instance (same as tray **Restart**). If it is not running, start it |

Starting without those flags spawns a detached tray worker and returns to the shell immediately (no hung prompt). Do not pass `--tray-worker` yourself; that is an internal flag.

### Release binary

GitHub Releases ship a zip with `GoScreenAddendum.exe` plus `LICENSE`, `NOTICE`, and `README.md`. Download the latest release, unzip, run the EXE while goScreen is running.

Tray icons are registered as pages 1..N with a stable per-page GUID (`NIF_GUID`)
so Explorer can remember order and “always show” (`IsPromoted`) across Exit /
restart. This app does not force tray order or promotion: drag them into
`1` … `N` once if the initial order is wrong, and set “always show” yourself
if you want them on the taskbar. Leftover goScreen numbered tray entries
(tips `1`..`N`) are cleared once; the main goScreen icon is left alone.
Older addendum builds without GUIDs left orphan settings entries that could
make promote toggles appear to do nothing; those orphans are removed on startup.

## Status

v1.1.0: tray page buttons; single-instance; follows goScreen config file / `-profile=`; Restart menu / `-r`; Exit via tray or `-x`; waits with a greyed icon if goScreen starts later.

## Non-goals (for now)

- Any on-screen strip, AppBar, or floating toolbar
- Detecting page changes made outside this addendum
- Replacing Control bar, Window map, or other goScreen UI
- **Multiple simultaneous goScreen instances** (multi-monitor / multi-profile setups)
- Reading or writing goScreen page names/icons (numbers only in v1)
