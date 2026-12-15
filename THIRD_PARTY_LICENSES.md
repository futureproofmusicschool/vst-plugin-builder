# Third-Party Licenses & Acknowledgements

This repository is MIT-licensed (see [LICENSE](LICENSE)), but it builds on, bundles, or downloads several third-party components with their own license terms. **Anyone distributing plugins built with this repo must comply with these terms** — most importantly JUCE's.

## JUCE (git submodule at `JUCE/`, or downloaded into `build/juce-<version>/`)

- Upstream: https://github.com/juce-framework/JUCE
- License: dual-licensed under the **AGPLv3** and the **JUCE licence** (JUCE 8 End User Licence Agreement), per `JUCE/LICENSE.md`.
- What this means for you:
  - If you ship a plugin built against JUCE under the AGPLv3, your plugin must also be AGPLv3-licensed and you must provide its source.
  - To ship a closed-source plugin, use JUCE under the JUCE licence instead, in the tier that fits you: https://juce.com/legal/juce-8-licence/
  - Open-source projects can use the AGPLv3 path. The JUCE licence has a free Starter tier for individuals and companies with up to $20,000 a year in revenue or funding, and paid Indie and Pro tiers above that (per juce.com in December 2026); read it before choosing.
- Full text: `JUCE/LICENSE.md` after `git submodule update --init --recursive`, or `build/juce-<version>/LICENSE.md` after `juce-setup.cmake` downloads it.

## JUCE Docs MCP server (`.mcp-servers/juce-docs/`)

- Optional and off by default. A local Node.js subprocess that fetches and parses public JUCE documentation HTML. Source code under this directory is MIT-licensed as part of this repo.
- npm dependencies: see `.mcp-servers/juce-docs/juce-docs-mcp-server/package.json`. Run `npm ls --all` in that directory for a full transitive list. Each dependency is governed by its own license (predominantly MIT / Apache-2.0 / ISC).

## Bundled fonts (`resources/fonts/`)

- **Satoshi** (Regular, Bold) — Indian Type Foundry. Free for personal and commercial use under the [ITF Free Font License](https://www.fontshare.com/licenses/itf-ffl).
- **Panchang** (Medium) — Indian Type Foundry. Free for personal and commercial use under the [ITF Free Font License](https://www.fontshare.com/licenses/itf-ffl).
- These fonts are bundled for convenience; verify the current ITF license terms before redistribution.

## Example plugins (`plugins/`)

The DSP and UI code under `plugins/` is original to this project and MIT-licensed alongside the rest of the repo. No third-party impulse responses, sample data, or presets are bundled.

## Tools invoked at build / CI time

These are not redistributed by this repo but are referenced by scripts and CI:

- **CMake** — BSD 3-Clause
- **pluginval**: GPLv3 (https://github.com/Tracktion/pluginval), downloaded by CI from the official release
- **Inno Setup** — Free, with its own license (https://jrsoftware.org/isinfo.php)
- **GitHub Actions** used in `.github/workflows/`: see each action's repo for its license.

---

If you spot a missing attribution or believe this file is inaccurate, please open an issue or PR.
