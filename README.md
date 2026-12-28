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

1. On startup, locate a running `goScreen.exe` and read the number of screen pages from the goScreen registry (see below).
2. Add one `Shell_NotifyIcon` entry per page, with an icon painted to resemble Control bar buttons.
3. On left-click, switch pages by launching that same executable with:

   ```text
   "<path-to>\goScreen.exe" -page=N
   ```

   A second goScreen process finds the already-running instance, sends the switch command, and exits.

4. **Highlighting:** no button is highlighted at startup. After the first click in this addendum, the last page selected here stays highlighted. Switches made inside goScreen (Window map, Control bar, hotkeys, etc.) are **not** detected; that is intentional for v1.

5. Right-click a tray icon → **Exit goScreen Addendum**.

### Finding `goScreen.exe`

goScreen is often under `C:\Program Files\goScreen\`, but it can be installed elsewhere (portable installs, custom directories). Prefer the path of a **running** goScreen process:

- Enumerate processes named `goScreen` (or `goScreen.exe`)
- Use the process image path (e.g. Win32 `QueryFullProcessImageName`) as the executable to invoke with `-page=N`

If goScreen is not running, the addendum cannot switch pages. Do not assume Program Files unless used only as a last-resort fallback.

## Registry

Base key:

```text
HKEY_CURRENT_USER\Software\Andrew Guryanov\goScreen
```

| Purpose | Key | Notes |
|--------|-----|--------|
| Page count (preferred) | `Main\NumScreens` | DWORD / integer reserved page count |
| Page count (fallback) | `WndMap\Layout` | Two integers (rows cols); product = page count in a full grid |
| Switch command | (none) | Use CLI `-page=N` against the running process’s `goScreen.exe` path |

Do **not** rely on legacy values such as `Main\SysTrayButtons`, `TrayIcons`, or `Main\Attach`. They may be leftovers from older installs and are not a supported way to restore the tray buttons.

There is no known registry value for the **currently active** page. Active state is tracked only inside this addendum (last tray icon clicked here).

## Appearance

Icon look should match goScreen’s **Control bar** for now. Read styling from:

```text
HKCU\Software\Andrew Guryanov\goScreen\Main
```

Useful values include `Font`, `FontDpi`, `ButtonColors`, and `IconWidth`. Those are painted into small tray icons (system small-icon size).

## Architecture

**Stack:** C++ / Win32, CMake, MSVC (x64), Unicode build.

```text
goScreenAddendum/
  README.md
  LICENSE
  NOTICE
  CMakeLists.txt
  src/
    main.cpp                 # wmain; -v; detached --tray-worker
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
| `GoScreenProcess` | Find running `goScreen.exe` image path; `CreateProcess` with `-page=N` |
| `GoScreenConfig` | Read `NumScreens` (and `WndMap\Layout` fallback) plus Control bar appearance keys |
| `Appearance` | Turn registry font/color strings into GDI objects |
| `TrayPageIcons` | Hidden tray-host HWND; `Shell_NotifyIcon` per page; local highlight; Exit menu |
| `LegacyGoScreenTray` | Remove leftover goScreen page-tip tray entries; set `SysTrayButtons=0` |
| `App` / `main` | Init, message loop, shutdown; detached tray worker launch |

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
- goScreen running (used both to resolve `goScreen.exe`’s path and to receive `-page=N`)
- Permission to start another instance of that same executable with `-page=N`
- MSVC + CMake to build from source

## Version

Current version: **1.0.0** (`src/Version.hpp`).

```bat
GoScreenAddendum.exe -v
```

Prints `goScreen Addendum 1.0.0` and exits (`--version` and `/v` also work).

### Release binary

GitHub Releases ship a zip with `GoScreenAddendum.exe` plus `LICENSE`, `NOTICE`, and `README.md`. Download the latest release, unzip, run the EXE while goScreen is running.

Tray icons are registered as pages 1..N. This app does not force tray order or
`IsPromoted`: drag them into `1` … `N` once if the initial order is wrong, and
set “always show” yourself if you want them on the taskbar. Explorer remembers
both across restarts. Leftover goScreen numbered tray entries (tips `1`..`N`)
are cleared once; the main goScreen icon is left alone.

Starting without `-v` spawns a detached tray worker and returns to the shell immediately (no hung prompt). Do not pass `--tray-worker` yourself; that is an internal flag.

## Status

v1.0.0: tray-only page buttons for a running goScreen instance.

## Non-goals (for now)

- Any on-screen strip, AppBar, or floating toolbar
- Detecting page changes made outside this addendum
- Replacing Control bar, Window map, or other goScreen UI
- Multi-monitor goScreen profiles beyond a single default instance
- Reading or writing goScreen page names/icons (numbers only in v1)
