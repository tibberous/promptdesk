# PromptDesk

A desktop prompt workbench for LLM users. PromptDesk turns a workflow written in
plain markdown into clickable controls (checkboxes, radios, inline inputs), then
assembles a clean, ready-to-paste prompt. Build, version, and ship prompts from a
real native app instead of retyping the same scaffolding into every chat.

Website: https://promptdesk.top

## Features

- **Markdown to prompt** - write a workflow in markdown; PromptDesk compiles it
  into a form. Tick what you need and the prompt builds itself.
- **Workflows and doctypes** - reusable workflow templates plus response-format
  doctypes so every prompt follows a consistent house style.
- **Multi-model, multi-account** - built for people who juggle several models.
- **Native Windows app** - fast, and your prompts stay local on your machine.

## Build

Requirements: a C++17 compiler (MSVC), CMake 3.21+, and Qt 6 (Widgets + Svg).

```
cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.6.3/msvc2019_64
cmake --build build --config Release
```

The executable is produced at `build/Release/PromptGen.exe`. Starter content
(prompts, workflows, doctypes, fonts) lives in `content/` and is laid down next
to the installed app.

## Repository layout

- `src/` - C++/Qt sources (UI panes, prompt generator engine, localization).
- `content/` - sample prompts, workflows, doctypes, and assets.
- `prompt_cpp_installer.iss` - Inno Setup script for the Windows installer.

## License

MIT - see [LICENSE](LICENSE).
