# VST Plugin Builder: notes for the AI

## First: who are you talking to?

If the person is new to coding, or just says something like "help me make a
plugin", follow **[START-HERE.md](START-HERE.md)**. It is the beginner path:
plain words, one step at a time, starting from a working starter plugin. Most
people who open this folder in the Claude or ChatGPT desktop app want that.

Use the five-phase workflow below only for an experienced user, or for a
beginner who has already finished a first plugin and wants something bigger.

## Five-phase workflow (the long path)

The workflow is agent-agnostic: the source of truth for each phase is a
markdown file in `prompts/`. Claude Code wraps them as slash commands via thin
shims in `.claude/skills/`. See [AGENTS.md](AGENTS.md) for other agents.

| Phase | Claude Code | Source of truth | What it does |
|-------|-------------|-----------------|--------------|
| 1 | `/dream` | `prompts/dream.md` | Concept: creative brief, parameter spec, UI concept |
| 2 | `/plan` | `prompts/plan.md` | DSP architecture, CMakeLists.txt, source stubs that compile |
| 3 | `/implement` | `prompts/implement.md` | Three verified stages: foundation, DSP, UI |
| 4 | `/deploy` | `prompts/deploy.md` | Clean Release build, install to plugin folders |
| 5 | `/installer` | `prompts/installer.md` | Signed, notarized macOS `.pkg` for distribution |
| any | `/debug` | `prompts/debug.md` | Diagnose build, load, audio, state, crash and automation failures |

The prompts tell the agent to teach as it builds. Each plugin can have a
`status.json` tracking its lifecycle (`rules/status-schema.md`).

## Plugin conventions

| Setting | Value |
|---------|-------|
| Identity (name, company, codes) | The marked block at the top of each plugin's `CMakeLists.txt` |
| Codes | 4 characters, one capital then three lowercase; unique per plugin |
| Bundle ID pattern | `com.[yourcompany].[pluginname]` |
| Formats | AU (Mac only), VST3, Standalone. JUCE 8 has no CLAP support. |
| Build system | CMake (not Projucer) |
| Output safety | Starter-based plugins derive from `shared/SafeAudioProcessor.h`: sound code goes in `processAudio()`; the `final` `processBlock()` always runs `shared/OutputSafety.h` after it. Don't bypass it. |
| Identity check | `juce-setup.cmake` stops the configure if a plugin keeps a starter's codes, clashes with another plugin, or uses unsupported characters |

Each plugin lives in `plugins/[PluginName]/` with its own `CMakeLists.txt`,
`Source/`, and optionally `tests/`, `.ideas/` and `NOTES.md`. The folder name,
the `project()` name and the CMake target name are the same.

## Build commands

```bash
cd plugins/[PluginName]
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

Windows uses the same commands (CMake from Visual Studio Build Tools; see
START-HERE.md for where to find it). Clean build: delete the plugin's `build`
folder, then run the commands again.

Builds install the plugin for the current user, with no administrator
rights: on a Mac into `~/Library/Audio/Plug-Ins/`, on Windows into
`%LOCALAPPDATA%\Programs\Common\VST3` (Steinberg's per-user VST3 folder).
Add `-DPLUGIN_AUTO_INSTALL=OFF` to the first command to turn that off. Quit
the DAW before building: on Windows the install fails while a DAW has the
plugin open.

## JUCE

`juce-setup.cmake` at the repo root finds JUCE for every plugin:

- If `JUCE/` contains JUCE (a clone with `git submodule update --init`), it
  uses that.
- Otherwise it downloads the same pinned JUCE commit (8.0.18-security, about
  23 MB) once into `build/juce-8.0.18/`, checks its SHA-256, and every plugin
  shares it.

**Don't guess JUCE APIs.** Check class and function signatures by reading the
header files in `JUCE/modules/` (or `build/juce-8.0.18/modules/`). They match
the exact version this repo builds with.

The JUCE Docs MCP server in `.mcp-servers/juce-docs/` is optional and off by
default; see its README to turn it on.

## Prerequisites

| Tool | Mac | Windows |
|------|-----|---------|
| C++ compiler | Xcode Command Line Tools (`xcode-select --install`). Full Xcode is not needed, including for AU. | Visual Studio Build Tools, "Desktop development with C++" |
| CMake 3.22+ | Kitware's download (see START-HERE.md) or any other install | Included with the Build Tools |
| pluginval | Optional, from github.com/Tracktion/pluginval releases | Same |
| Node.js | Only for the optional MCP server | Same |

## Project structure

```
vst-plugin-builder/
├── START-HERE.md          <- Beginner guide (written to the AI)
├── README.md              <- Public intro
├── AGENTS.md              <- Same routing for other agents (Codex, Cursor, ...)
├── CLAUDE.md              <- This file
├── WORKFLOW.md            <- The five phases in detail
├── juce-setup.cmake       <- Finds or downloads JUCE; install location; identity check
├── shared/                <- SafeAudioProcessor.h, OutputSafety.h, tests, tiny test helper
├── scripts/               <- Signed Mac installer script, installer template filler
├── plugins/
│   ├── StarterEffect/     <- Beginner starter: tape-style saturation
│   ├── StarterSynth/      <- Beginner starter: 8-voice synth
│   ├── underwater/        <- Example (modulation effect)
│   └── ReverbATron/       <- Example (pitch-tracking reverb)
├── prompts/               <- The five phases, agent-agnostic
├── rules/                 <- JUCE conventions referenced by prompts
├── templates/             <- CMake, test and installer templates
├── resources/fonts/       <- Optional bundled fonts
├── JUCE/                  <- JUCE (git submodule; empty in a ZIP download)
├── .mcp-servers/juce-docs <- Optional JUCE Docs MCP server
└── .github/workflows/     <- Plugin CI, installers, maintenance
```

## CI and installers

- **Plugin CI** (`.github/workflows/plugin-ci.yml`) builds every plugin on
  macOS and Windows, runs its tests and runs pluginval at strictness 5 on
  the VST3. It also checks that a copy with no `.git` and no JUCE builds
  StarterEffect, on both systems. It only runs in this repository, not in
  forks.
- **Build Plugin Installers** (`.github/workflows/build-installer.yml`):
  Actions, "Build Plugin Installers", Run workflow with the plugin's folder
  name, or push a tag like `v1.0.0-ReverbATron`. It builds, tests and
  validates, then uploads the plain plugin files (install without admin
  rights) plus an unsigned Mac `.pkg` and Windows `.exe`.

## Reference files

| File | Contents |
|------|----------|
| `START-HERE.md` | Beginner path |
| `prompts/*.md` | Instructions for each phase |
| `rules/juce-patterns.md` | CMake workflow, modules, common gotchas, testing |
| `rules/plugin-conventions.md` | Naming, structure, formats |
| `rules/brand.md` | Visual branding notes |
| `rules/status-schema.md` | Per-plugin `status.json` schema |
| `rules/known-issues.yaml` | Recurring failures and fixes |
