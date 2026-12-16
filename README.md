# VST Plugin Builder

[![Plugin CI](https://github.com/futureproofmusicschool/vst-plugin-builder/actions/workflows/plugin-ci.yml/badge.svg)](https://github.com/futureproofmusicschool/vst-plugin-builder/actions/workflows/plugin-ci.yml)
[![Build Plugin Installers](https://github.com/futureproofmusicschool/vst-plugin-builder/actions/workflows/build-installer.yml/badge.svg)](https://github.com/futureproofmusicschool/vst-plugin-builder/actions/workflows/build-installer.yml)
[![Repository maintenance](https://github.com/futureproofmusicschool/vst-plugin-builder/actions/workflows/maintenance.yml/badge.svg)](https://github.com/futureproofmusicschool/vst-plugin-builder/actions/workflows/maintenance.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![JUCE](https://img.shields.io/badge/JUCE-8-blue.svg)](https://juce.com)

Make your own audio plugin (an effect or an instrument for your DAW) by
describing it to an AI. You say what it should sound like and how it should
look. The AI writes the code, builds the plugin and puts it where your DAW can
find it. It works on Mac and Windows and makes VST3 plugins (plus Audio Units
on a Mac, for Logic and GarageBand), built on the [JUCE](https://juce.com)
audio framework.

## Start here if you've never coded

You need a Mac or a Windows PC, and the Claude or ChatGPT desktop app.

1. Make an empty folder for this project, for example `Plugin Builder`
   inside a folder called `Music Tools` in your home folder. Don't put it
   in Desktop, Documents, or a folder that syncs to iCloud, OneDrive,
   Dropbox or Google Drive.
2. Open that empty folder in the desktop app. In the Claude app this is
   Claude Code; in the ChatGPT app it is Codex. Both let you pick a folder
   to work in.
3. Paste this and press Enter:

   > Download a fresh copy of
   > https://github.com/futureproofmusicschool/vst-plugin-builder into this
   > folder, without its Git history, so its files sit directly in this
   > folder and not in a subfolder (the ZIP is at
   > https://github.com/futureproofmusicschool/vst-plugin-builder/archive/refs/heads/main.zip).
   > Then read START-HERE.md and guide me one step at a time. I have never
   > written code, and I want to make my own audio plugin for my DAW.

   Or download the ZIP yourself (green **Code** button, **Download ZIP**),
   unzip it into that folder, open it in the app, and ask it to read
   START-HERE.md and guide you.

The AI checks your computer, explains anything it needs to install (and how
big it is) before asking you, then builds a working starter plugin you can
load in your DAW. From there you describe the changes you want, one at a
time. You don't type any commands; the app will ask before it runs things,
and you can say no. To keep a safe copy of your progress, say "Save a
checkpoint of this project"; to undo everything since then, say "Go back to
the last checkpoint".

Good to know:

- It starts from one of two small, working plugins: **StarterEffect** (a
  tape-style saturator with Drive, Tone and Mix) or **StarterSynth** (an
  8-voice synth with waveform, filter, attack, release and volume). Your
  plugin gets its own name and its own codes, so it won't clash with anyone
  else's.
- Both starters have a safety stage: if the sound breaks or runs away, the
  plugin mutes itself for a moment instead of blasting you, and the synth
  never goes above -1 dBFS. Effects keep your track's level as it is, so
  they can still be loud. Turn your speakers down before you load a plugin
  for the first time.
- On a Mac you need Apple's free Command Line Tools (about 2 GB) and CMake (a
  free build tool, under 300 MB). Full Xcode is not needed. On a standard
  Mac account, Apple's installer may ask for an administrator's password. On Windows you need Microsoft's free Visual
  Studio Build Tools (about 6 to 8 GB), and **installing them needs an
  administrator**. After that, building and installing your plugin doesn't.
  The AI installs only what is missing.
- The guide is new and written for both apps; it has not yet been tried with
  students in either. The repo's longer workflow has mostly been used with
  Claude, so expect ChatGPT to be the less tested of the two. The Mac steps
  were checked on a Mac with only Apple's Command Line Tools. The project's
  automatic checks build and test it on Windows too, but the Windows steps
  have not yet been tried on a student's PC. If something goes wrong,
  please open an issue.
- Can't install the developer tools? START-HERE.md also covers building on
  GitHub's computers for free. That needs a GitHub account and makes your
  plugin's code public.

## The developer path

If you code, or once your first plugin works and you want something bigger,
use the five-phase workflow. It is written as plain markdown in `prompts/`,
so any coding agent can follow it:

1. **`prompts/dream.md`**: describe the plugin; get a creative brief,
   parameter spec and UI concept.
2. **`prompts/plan.md`**: DSP architecture, JUCE modules and a
   `CMakeLists.txt` that compiles as an empty shell.
3. **`prompts/implement.md`**: build it in three verified stages
   (foundation, DSP, UI).
4. **`prompts/deploy.md`**: clean Release build and install.
5. **`prompts/installer.md`**: signed and notarized Mac `.pkg`, and Windows
   `.exe` via CI.

In Claude Code these are `/dream`, `/plan`, `/implement`, `/deploy`,
`/installer` and `/debug`. Full walkthrough in [WORKFLOW.md](WORKFLOW.md);
other agents in [AGENTS.md](AGENTS.md).

### Build from the command line

```bash
git clone --recurse-submodules https://github.com/futureproofmusicschool/vst-plugin-builder
cd vst-plugin-builder/plugins/StarterEffect
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

- JUCE is a git submodule pinned to JUCE 8.0.18-security. Without it (a ZIP
  download, or a clone without submodules), `juce-setup.cmake` downloads the
  same pinned commit once, checks its SHA-256, and shares it between all
  plugins.
- The build installs the plugin for the current user, with no administrator
  rights: on a Mac into `~/Library/Audio/Plug-Ins/`, on Windows into
  `%LOCALAPPDATA%\Programs\Common\VST3` (Steinberg's per-user VST3 folder).
  Turn that off with `-DPLUGIN_AUTO_INSTALL=OFF`.
- A configure-time check stops plugins that keep a starter's codes, clash
  with another plugin's codes or name, or use unsupported characters.
- Formats: VST3, AU (Mac only) and Standalone. JUCE 8 has no CLAP support.

| Tool | Mac | Windows |
|------|-----|---------|
| Compiler | Xcode Command Line Tools (`xcode-select --install`) | Visual Studio Build Tools, "Desktop development with C++" |
| CMake 3.22+ | Any install (Homebrew, or Kitware's download) | Included with the Build Tools |
| pluginval | Optional, [official releases](https://github.com/Tracktion/pluginval/releases) | Same |
| Node.js | Only for the optional JUCE Docs MCP server | Same |

Agents are told to check JUCE APIs by reading the JUCE headers on disk,
which match the pinned version. An optional MCP server that searches the
online JUCE docs lives in `.mcp-servers/juce-docs/`; it is off by default.

### What's in the repo

- `plugins/StarterEffect`, `plugins/StarterSynth`: beginner starters, with
  unit tests and offline render tests.
- `plugins/underwater` (modulation effect) and `plugins/ReverbATron`
  (pitch-tracking reverb): larger examples.
- `shared/SafeAudioProcessor.h` and `shared/OutputSafety.h`: the base class
  and safety stage every starter-based plugin uses. A fault (NaN, infinity,
  or a runaway above +12 dBFS for instruments or 4 x the input peak for
  effects) mutes the output, resets the DSP, and fades back in; repeated
  faults keep it muted until reload. Instruments also have a -1 dBFS
  ceiling.
- `prompts/`, `rules/`, `templates/`: the five-phase workflow.

## CI and distribution

- **Plugin CI** builds and tests every plugin on macOS and Windows, runs
  [pluginval](https://github.com/Tracktion/pluginval) at strictness 5 on each
  VST3, and checks that a ZIP-style copy (no `.git`, no JUCE) builds
  StarterEffect, on macOS and Windows, from a path with a space. It only
  runs in this repository, not in forks.
- **Build Plugin Installers** builds a Mac `.pkg` and a Windows `.exe` for
  one plugin, and also uploads the plain plugin files, which install without
  administrator rights. Run it from the Actions tab with the plugin's folder name, or
  push a tag like `v1.0.0-YourPlugin` to attach installers to a GitHub
  Release. These installers are not code-signed; see
  `prompts/installer.md` for signing on a Mac.

## Project maintenance

- Every pull request runs repository checks, builds and tests the optional
  JUCE Docs MCP server, audits its production npm dependencies, and reviews
  dependency changes for known high-severity vulnerabilities.
- Dependabot checks weekly and groups updates. Patch updates auto-merge after
  all required checks pass; minor and major updates wait for review.
- CodeQL scans the MCP server's JavaScript and TypeScript.

## Licences

This repo is released under the [MIT License](LICENSE).

JUCE has its own licence. It is dual-licensed: under the AGPLv3 open-source
licence, which has conditions when you share or sell a plugin built with it
(in short, you must share your plugin's source code under the same licence),
or under JUCE's own licence, which has a free Starter tier for individuals
and companies with up to $20,000 a year in revenue or funding, and paid
tiers above that (per juce.com in December 2026). Read
[JUCE's licence](https://juce.com/legal/juce-8-licence/) before sharing or
selling a plugin. The fonts in `resources/fonts/` are from
Indian Type Foundry under their own terms. All bundled third-party
components are listed in [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

Pull requests, bug reports and showcases are welcome: see
[CONTRIBUTING.md](CONTRIBUTING.md) and [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md).
For security issues, see [SECURITY.md](SECURITY.md).
