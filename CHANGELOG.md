# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- `START-HERE.md`: a beginner guide written to the AI, for producers with no coding experience using the Claude or ChatGPT desktop app on Mac or Windows. `CLAUDE.md` and `AGENTS.md` route beginners to it.
- Starter plugins `StarterEffect` (tape-style saturation: Drive, Tone, Mix) and `StarterSynth` (8-voice synth: waveform, cutoff, resonance, attack, release, volume), with resizable dark UIs and DSP, safety and offline render tests run by ctest.
- `shared/OutputSafety.h`: output safety stage that turns NaN or infinite samples into silence and holds every sample at or below -1 dBFS.
- `juce-setup.cmake`: every plugin uses `./JUCE` when present and otherwise downloads the same pinned JUCE commit once (SHA-256 checked), shared by all plugins. A Download ZIP copy now builds.
- Plugin CI builds and tests every plugin on macOS and Windows, runs pluginval at strictness 5 on each VST3, and checks that a copy with no `.git` and no JUCE builds StarterEffect.
- `CONTRIBUTING.md`, `CODE_OF_CONDUCT.md`, `CHANGELOG.md`, `THIRD_PARTY_LICENSES.md`.
- GitHub issue and pull request templates.
- Dependabot config for GitHub Actions and the JUCE Docs MCP server's npm dependencies.
- CodeQL workflow scanning the JUCE Docs MCP server (JavaScript/TypeScript).
- README badges and a third-party-licensing note covering JUCE.

### Changed
- Copy-after-build is on for Mac and off for Windows (`PLUGIN_AUTO_INSTALL`), because the Windows VST3 folder needs administrator rights.
- CLAP removed from default formats, docs and the status schema: JUCE 8 has no CLAP support.
- Docs no longer say full Xcode is needed for AU. With only the Command Line Tools, the starters' AUs built and passed `auval -strict` on macOS 15.
- Every prompt and rule gives Windows commands and paths next to the Mac ones.
- The JUCE Docs MCP server is optional and no longer starts automatically (`.mcp.json` became `.mcp.example.json`). Agents check JUCE APIs in the local JUCE headers instead. Its dependencies were updated so `npm audit --omit=dev --audit-level=high` passes.
- `.claude/settings.json` pre-approves only configure, build and test commands.
- pluginval in CI comes from the pinned official v1.0.4 release with SHA-256 checks, replacing an unpinned Homebrew install on macOS.
- README top section rewritten for beginners, with the developer path after it.
- JUCE licence notes corrected: JUCE 8 is dual-licensed under the AGPLv3 and the JUCE licence, not GPLv3.
- Example plugins now use a generic `ExampleCo` / `com.example.*` publisher identity instead of a specific brand, so they read clearly as templates.
- `build-installer.yml` and `codeql.yml` workflows: third-party Actions pinned to commit SHAs (Dependabot keeps them current).
- LICENSE copyright line now reads `Futureproof Music School and contributors`.

### Removed
- Example plugin `RoomCorrection` (was untested and not ready for distribution).

## [0.1.0] - 2026-05-05

### Added
- Initial public release of the conversational plugin-building workflow.
- Five-phase prompts: `dream`, `plan`, `implement`, `deploy`, `installer`, plus the `debug` helper.
- JUCE Docs MCP server at `.mcp-servers/juce-docs/`.
- Example plugins: `underwater`, `ReverbATron`, `RoomCorrection`.
- CI workflow `build-installer.yml` producing Mac `.pkg` and Windows `.exe` installers, with `pluginval --strictness-level 5` and optional `ctest`.

[Unreleased]: https://github.com/futureproofmusicschool/vst-plugin-builder/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/futureproofmusicschool/vst-plugin-builder/releases/tag/v0.1.0
