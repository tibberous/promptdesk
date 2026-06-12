# Prompt — Python → C++/Qt6 Port Status

**Repo:** `C:\prompt_cpp` (CMake + Qt6 Widgets, MSVC, C++17)
**Source (read-only):** `C:\prompt` — original PySide6 app (`start.py` → `prompt_app.py`)
**Last updated:** 2026-06-09 (session 2 — parity pass)
**Build state:** ✅ Compiles clean · ✅ Runs (installed exe round-trip verified) · ✅ `Prompt-Setup.exe` produced (Qt + VC runtime bundled)

### Session 3 changes (generator + language bar)
- **Prompt generator now renders + works.** The Prompts tab previously showed a
  static read-only HTML card instead of the interactive generator. `PromptPane`
  was rebuilt as a native generator surface (port of `_build_live_prompt_generator_html`
  + `prompt_generator.js`): a Title/Task/Context/Extra-Instruction form on the
  left and a dark "Prompt Generator" output dock on the right with **Generate**
  and **Copy** buttons + a `ready lines=N chars=N` status line. `buildPromptNow()`
  in `MainWindow` is a native port of the JS assembler (task + Instructions block
  + context + Doctype block, joined by blank lines). Root cause of the "missing"
  generator: the QTextBrowser fallback path can't run `prompt_generator.js`, so
  the shell rendered a placeholder; rebuilt as native widgets so it works without
  WebEngine. Home overview moved onto a `QStackedWidget` second page.
- **Language bar fixed (right-aligned + rounded + SVG flags).** `_build_toolbar`
  parity: an Expanding spacer pushes the language label + combo to the far right;
  the combo carries per-language **SVG flag icons** (base64 blobs copied verbatim
  from `LANGUAGE_FLAG_SVG_BLOBS`, decoded via `QPixmap::loadFromData(..,"SVG")`)
  plus native language names; a stylesheet gives the picker rounded corners. Menu
  language actions also show the flag + name. Added `Qt6::Svg` to the build.

### Session 2 changes (parity pass)
Closed the most visible user-facing gaps the shell was missing:
- **SoundManager** (`SoundManager.{h,cpp}`) — ported PromptSoundManager. Uses the
  Win32 `PlaySound` API (winmm) instead of QtMultimedia because the local Qt 6.6.3
  install ships no Multimedia module; needs no extra DLL. Startup sound + per-event
  sounds (save/enable/disable/open_modal). Enable flag dual-writes to settings +
  config.ini like the Python `set_enabled()`. 16 `.wav` events bundled under
  `content/assets/sounds` (ship to `{app}/assets/sounds`).
- **Language menu** — checkable, exclusive `QActionGroup` (File / Language / Help),
  kept in sync with the toolbar combo (`syncLanguageControls`).
- **Settings DB form** — fields now load on startup (`loadDbSettingsFields`) and the
  Save DB button persists host/port/name/user/password + the sound flag and plays a
  tick (`onSaveDbSettings`). Sound checkbox toggles + persists (`onSoundEffectsToggled`).
- **Open Font / Export Font** — File-menu + Fonts-tab actions: copy a font into the
  bundled fonts dir / export the selected one.
- **Installer** — explicit prior-version uninstall in `InitializeSetup` (runs the
  recorded uninstaller silently) on top of Inno's same-AppId in-place upgrade; sounds
  added to the shipped content. Round-trip install/launch/uninstall re-verified.

Still NOT ported (deep, out-of-scope for shell parity): the prompt-engine /
builder core, the SQLite debugger contracts + remote-debugger proxy/heartbeat
threads, WorkflowCompiler cache compile, and the fontTools glyph-atlas builder.
These are large internal subsystems, not part of the visible shell.

---

## TL;DR — brutally honest

- The C++ build is a **working application shell**, not a feature-complete port. It
  opens, shows the tabbed UI (Prompts / Doctypes / Fonts / Help / Settings), loads
  and renders prompt/workflow/doctype content, saves files, switches language, and
  taskkills its prior instance. That is what `_verify_shot.png` shows.
- The original `prompt_app.py` is **9,930 lines**. The C++ `MainWindow` (~464 lines)
  ports the **outer shell + data-load pipeline**, which is a small fraction of the
  original's full feature surface. Most of the deep prompt-engine behavior inside
  `prompt_app.py` is **not yet ported** (see ❌ rows).
- The infrastructure modules (DebugLog, Localization, File/Files, PhaseProcess,
  Lifecycle, the data layer) are **meaningfully ported** — those are real, not stubs.

**Meaningfully ported app modules: 8** (DebugLog, Localization, PromptData [= AppPaths +
PromptDocument + discovery + settings], File, Files, PhaseProcess, Lifecycle, plus the
MainWindow/Panes shell).
**Partial: 1** (`prompt_app.py` — shell ported, engine not).
**Stubbed/N-A: the rest** (entry shims, asset-zip loader, debugger contracts, build tools,
92 vendored `vendor/claude/*` files that are third-party and out of scope).

---

## Build / package commands (verified)

```bat
:: 1. Configure (once, or after adding sources)
"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
cmake -S C:\prompt_cpp -B C:\prompt_cpp\build -DCMAKE_PREFIX_PATH=C:/Qt/6.6.3/msvc2019_64

:: 2. Build Release
cmake --build C:\prompt_cpp\build --config Release
::  -> C:\prompt_cpp\build\Release\PromptGen.exe

:: 3. Deploy Qt runtime DLLs + plugins next to the exe
"C:\Qt\6.6.3\msvc2019_64\bin\windeployqt.exe" --release --no-translations --no-compiler-runtime ^
    C:\prompt_cpp\build\Release\PromptGen.exe

:: 4. (clean-machine) copy the MSVC CRT DLLs beside the exe so it runs without a
::    pre-installed VC++ redist. Source folder is the VS x64 CRT redist:
::    ...\VC\Redist\MSVC\<ver>\x64\Microsoft.VC143.CRT\*.dll  ->  build\Release\

:: 5. Compile the installer
"C:\Program Files (x86)\Inno Setup 6\ISCC.exe" C:\prompt_cpp\prompt_cpp_installer.iss
::  -> C:\prompt_cpp\dist\Prompt-Setup.exe
```

### Verification performed this session
- ✅ Rebuilt from scratch (Release) — `PromptGen.exe` produced.
- ✅ Launched the exe — window stays up; screenshot in `_verify_shot.png`.
- ✅ `windeployqt` deployed Qt6 Core/Gui/Widgets/Network/Svg + plugin folders
  (platforms, styles, tls, imageformats, iconengines, generic, networkinformation).
- ✅ Bundled the MSVC CRT (`vcruntime140*.dll`, `msvcp140*.dll`, `concrt140.dll`,
  `vccorlib140.dll`) so the installer works on a clean machine.
- ✅ Compiled `Prompt-Setup.exe` (~17 MB).
- ✅ **Round-trip tested the installer**: silent-installed to
  `%LOCALAPPDATA%\Programs\PromptGen`, launched the *installed* exe (proving bundled
  DLLs are sufficient), then uninstalled. App name "Prompt", per-user (no UAC,
  `PrivilegesRequired=lowest`), Start-Menu + optional desktop shortcut, taskkill of
  prior instance on launch (both in the installer `[Run]` and in `main.cpp`).

---

## Module status table

Legend: ✅ ported (real behavior) · 🟡 partial (shell/subset ported, gaps noted) ·
❌ stubbed / not ported · N-A not applicable to the C++ build.

### Application modules (`C:\prompt\*.py`)

| Python module | Lines | Status | C++ landing site | Notes |
|---|---:|:--:|---|---|
| `DebugLog.py` | 426 | ✅ | `DebugLog.{h,cpp}` | trace/exception transport + runtime-root resolution ported. Rich SQLite exception table NOT ported (uses log file). |
| `Localization.py` | 160 | ✅ | `Localization.{h,cpp}` | string table + language switching ported. |
| `File.py` | 601 | ✅ | `FileOps.{h,cpp}` → `prompt::fs::File` | read/write/append, copy2/copytree/copyTo/moveTo, delete/zeroOut/deleteSecure, md5/sha1/sha256/base64, size/mtime/name/stem/suffix. `setMtime(arbitrary)` and `who_locks`/RestartManager lock-probing are TODO-stubbed. |
| `Files.py` | 391 | ✅ | `FileOps.{h,cpp}` → `prompt::fs::Files` | glob/fromDir, filter/map/existing/missing/withSuffix, totalSize/allExist/anyExist, deleteAll/copyAllTo/moveAllTo/touchAll, md5/sha1 manifest, `zip()` (via system `tar.exe`). `tar()`/`rar()` TODO-stubbed. |
| `PhaseProcess.py` | 534 | 🟡 | `PhaseProcess.{h,cpp}` | core `run()`/`runOk()` gateway over QProcess with DebugLog tracing ported. Window-monitor policy, descendant-PID discovery, env gating TODO-stubbed (Qt GUI parent already suppresses child consoles). |
| `Lifecycle.py` | 28 | ✅ | `Lifecycle.{h,cpp}` | `runtimeQtExecPhase` (templated) + `runMenuExecPhase` traced Qt-exec wrappers ported. |
| `data.py` | 381 | 🟡 | covered by `FileOps` + `DebugLog` | `File` was just an alias of `File.py` (now `prompt::fs::File`); `captureException` maps to `DebugLog::exception`. The **assets.zip + manifest loader** is N-A — the C++ build ships `content/` as plain folders, not a base64/zip blob. |
| `prompt_app.py` | 9930 | 🟡 | `MainWindow.{h,cpp}`, `Panes.{h,cpp}`, `PromptData.{h,cpp}` | **Shell ported:** tabbed window, menu, toolbar, language combo, `reload_all` data-load, prompt/workflow/doctype discovery + parse/serialize (`PromptDocument`), HTML preview render, new/open/save. **NOT ported:** the bulk of the prompt-engine logic, builders, debugger UI, and the hundreds of helper methods inside the 9.9k-line original. This is the single biggest remaining gap. |
| `start.py` | 24k+ | N-A | `main.cpp` (boot only) | `start.py` is an 870 KB launcher/bootstrapper bundle (frozen-entry plumbing). Only the **boot sequence** (install DebugLog → taskkill prior instance → QApplication → resolve paths → show window) is ported into `main.cpp`. The launcher/self-update/bundle machinery is N-A for the native build. |
| `frozen_prompt_entry.py` | 5.2k | N-A | — | PyInstaller frozen-exe entry shim. Native build has no frozen entry. |
| `prompt_pyapp_entry.py` | 72 | N-A | — | 1-line PyApp entry shim. N-A. |
| `PromptDebuggerContracts.py` | 6.1k | ❌ | — | SQLite-backed debugger contract layer. Not ported — the C++ build has no debugger panel yet. // TODO: port from PromptDebuggerContracts.py. |
| `_rezip_bundles.py` | 1.1k | N-A | — | Dev tool that re-zips asset bundles. N-A for the native build. |

### Tools (`C:\prompt\tools\*.py`)

| Python module | Status | Notes |
|---|:--:|---|
| `tools/image_to_ico.py` | N-A | Build-time icon converter. The C++ repo already ships `icon.ico` / `favicon.ico`. |
| `tools/run_prompt_release.py` | N-A | Python release orchestrator → replaced by the CMake + windeployqt + ISCC flow documented above. |
| `tools/run_claude_detector.py` | N-A | Runs the project's Python AST detectors over the Python source. N-A for C++. |
| `tools/check_auto_deployers.py` | N-A | Python-source CI check. N-A. |
| `tools/__init__.py` | N-A | Package marker. |

### Vendored (`C:\prompt\vendor\claude\**` — 92 files)

| Group | Count | Status | Notes |
|---|---:|:--:|---|
| `vendor/claude/**` | 92 | N-A | Third-party vendored Python (Claude tooling). Out of scope for the native port — not application code. |

---

## What's real vs stubbed (one-line honesty)

- **Real:** the build, the installer, the window, content discovery + render +
  save, language switching, prior-instance taskkill, and the File/Files/
  PhaseProcess/Lifecycle/DebugLog/Localization infrastructure.
- **Stubbed / not yet ported:** `setMtime(arbitrary)`, file-lock RestartManager
  probing, `Files.tar/rar`, the assets.zip loader, the debugger contracts, and —
  most importantly — the **deep prompt-engine surface inside the 9.9k-line
  `prompt_app.py`** beyond the shell.

## Suggested next port targets (in priority order)
1. The prompt-builder / generation core inside `prompt_app.py` (the actual product).
2. `PromptDebuggerContracts.py` + a debugger pane (if the debugger UX is in scope).
3. `File.py:setMtime` arbitrary timestamp + `Files.tar` (cheap, self-contained).
