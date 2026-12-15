# Plugin Conventions

Standards for audio plugins built in this workspace.

---

## Naming

| Element | Convention | Example |
|---------|-----------|---------|
| Plugin name | PascalCase (code), Display Name (UI) | `Underwater`, "Underwater" |
| Plugin code | 4 chars: one capital, then 3 lowercase; unique per plugin | `Udwt`, `Qzrk` |
| Bundle ID | `com.[yourcompany].[lowercase]` | `com.mycompany.underwater` |
| Source files | `PluginProcessor.cpp/h`, `PluginEditor.cpp/h` | Standard JUCE names |

## Directory Structure

Each plugin follows this layout:

```
plugins/[PluginName]/
├── .ideas/                    <- Plugin concept and specs
│   ├── creative-brief.md      <- What the plugin does, who it's for
│   ├── parameter-spec.md      <- All parameters with ranges and defaults
│   ├── architecture.md        <- DSP signal flow and technical design
│   └── ui-mockup.md           <- UI layout description
├── Source/
│   ├── PluginProcessor.h
│   ├── PluginProcessor.cpp
│   ├── PluginEditor.h
│   └── PluginEditor.cpp
├── CMakeLists.txt
└── build/                     <- Build output (gitignored)
```

## Company Info

Company info is set per plugin — there are no defaults. The `/dream` skill will ask the user for:

| Field | Example |
|-------|---------|
| Company Name | `MyCompany` |
| Manufacturer Code | `Mcmp` (4 chars: one capital, then 3 lowercase; unique per developer) |
| Bundle ID Pattern | `com.mycompany.[pluginname]` |

See `brand.md` for visual styling notes.

### Identity rules

`juce-setup.cmake` checks these when configuring and stops with a "PLUGIN IDENTITY PROBLEM" message if one is broken:

- The folder name and the `project()` name match: letters and digits, starting with a letter.
- `PRODUCT_NAME`: letters, digits, spaces, hyphens, underscores. No two plugins in `plugins/` share one.
- `COMPANY_NAME`: letters, digits, spaces, dots, hyphens, underscores.
- `BUNDLE_ID`: lowercase, like `com.yourname.pluginname`.
- A plugin copied from a starter must not keep the starter's codes (`Ycmp`, `Stfx`, `Stsy`), and no two plugins share a manufacturer and plugin code pair.

Never change these without warning the user once the plugin has been used in a project: the codes, the product name, and the saved-state name (the ValueTree type passed to `AudioProcessorValueTreeState`, `"StarterEffect"` or `"StarterSynth"` in a starter copy, which stays as it is even after renaming the plugin). Changing the codes or product name makes DAWs treat it as a different plugin; changing the state name makes saved projects lose its settings. Parameter IDs are fixed for the same reason.

Codes follow JUCE's documented rule for AU and GarageBand compatibility: the first character upper case, the other three lower case. Two plugins with the same manufacturer and plugin code pair clash in a DAW's plugin list, so for students pick the letters randomly (`START-HERE.md` shows how) rather than from the name.

## Plugin Formats

Build these formats by default:
- **AU** (Audio Unit): Mac only (Logic Pro, GarageBand). Skipped automatically on Windows.
- **VST3**: Mac and Windows (Ableton, FL Studio, etc.)
- **Standalone**: for testing without a DAW

JUCE 8 has no CLAP support, so CLAP is not offered.

## CMake Settings

Set these per plugin based on the user's company/project:

```cmake
COMPANY_NAME             "YourCompany"
PLUGIN_MANUFACTURER_CODE Xxxx    # 4-char unique code
FORMATS                  AU VST3 Standalone
COPY_PLUGIN_AFTER_BUILD  ${PLUGIN_AUTO_INSTALL}   # set by juce-setup.cmake: per-user install, Mac and Windows
```

## Parameter Guidelines

- Use `juce::AudioProcessorValueTreeState` for all parameters
- Parameter IDs: lowercase with underscores (`filter_cutoff`, `mix_amount`)
- Display names: Title Case ("Filter Cutoff", "Mix Amount")
- Always specify sensible defaults
- Group related parameters with `juce::AudioProcessorParameterGroup`

## UI Guidelines

- Default plugin window size: 600x400 (adjustable per plugin)
- Use stock JUCE `LookAndFeel_V4` unless the user supplies their own brand
- Readable at standard DPI and Retina
- See `rules/brand.md` for notes on adding a custom brand (colours, fonts, LookAndFeel)
