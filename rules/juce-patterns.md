# JUCE 8 Patterns and Best Practices

Technical reference for building audio plugins with JUCE in this workspace.

---

## Build System: CMake Only

This workspace uses CMake, not Projucer. Every plugin has its own `CMakeLists.txt`.

### Standard Build Commands

```bash
cd plugins/[PluginName]
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
```

The same commands work on Windows with CMake from Visual Studio Build Tools (it may need its full path; see `START-HERE.md`).

### CMakeLists.txt Structure

Every plugin CMakeLists.txt follows this pattern:

```cmake
cmake_minimum_required(VERSION 3.22)
project(PluginName VERSION 1.0.0)

# Finds JUCE (./JUCE if present, otherwise a shared pinned download) and
# sets PLUGIN_AUTO_INSTALL. See juce-setup.cmake at the repo root.
include(${CMAKE_CURRENT_SOURCE_DIR}/../../juce-setup.cmake)

# Define the plugin
juce_add_plugin(PluginName
    COMPANY_NAME             "YourCompany"
    PLUGIN_MANUFACTURER_CODE Ymfg    # 4-char unique manufacturer code
    PLUGIN_CODE              Xxxx    # 4-char unique plugin code
    FORMATS                  AU VST3 Standalone
    PRODUCT_NAME             "Plugin Name"
    BUNDLE_ID                "com.yourcompany.pluginname"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    COPY_PLUGIN_AFTER_BUILD  ${PLUGIN_AUTO_INSTALL}   # per-user install, see juce-setup.cmake
)

juce_generate_juce_header(PluginName)

target_sources(PluginName PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(PluginName PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(PluginName
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
```

---

## Core Architecture

### PluginProcessor (Audio Engine)

The processor handles all DSP. Key methods:

```cpp
// Called before playback starts
void prepareToPlay(double sampleRate, int samplesPerBlock);

// Process audio - this is the hot path
void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&);

// Save/restore plugin state
void getStateInformation(juce::MemoryBlock& destData);
void setStateInformation(const void* data, int sizeInBytes);
```

### PluginEditor (UI)

The editor handles the GUI. Key methods:

```cpp
// Constructor - set up components
PluginEditor(PluginProcessor&);

// Draw custom graphics
void paint(juce::Graphics&);

// Handle window resize
void resized();
```

### Parameter System

Use `juce::AudioProcessorValueTreeState` (APVTS) for parameters:

```cpp
// In processor header
juce::AudioProcessorValueTreeState apvts;

// Create parameters
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "gain", "Gain", 0.0f, 1.0f, 0.5f));
    return { params.begin(), params.end() };
}
```

---

## Common JUCE Modules

| Module | Purpose | When to Use |
|--------|---------|-------------|
| `juce_audio_utils` | Audio plugin basics | Always |
| `juce_dsp` | DSP building blocks (filters, oscillators, etc.) | Most plugins |
| `juce_gui_basics` | UI components | Always (for UI plugins) |
| `juce_graphics` | Drawing, fonts, colors | Always (for UI plugins) |
| `juce_audio_processors` | Plugin format support | Included by juce_audio_utils |

### Adding Modules

Add to `target_link_libraries` in CMakeLists.txt:

```cmake
target_link_libraries(PluginName
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_opengl          # Add for OpenGL rendering
)
```

---

## Plugin Formats

The default `FORMATS` line is `AU VST3 Standalone`:

| Format | Hosts | Notes |
|--------|-------|-------|
| `AU` | Logic Pro, GarageBand | Mac only; skipped automatically on Windows. Builds and passes `auval` with the Command Line Tools alone (no full Xcode). |
| `VST3` | Ableton, FL Studio, Cubase, Reaper, Bitwig, and more | Mac and Windows. |
| `Standalone` | (no host, runs as an app) | Useful for testing and live use. |

**No CLAP.** JUCE 8, the version this repo pins, has no CLAP support; `CLAP` is not a valid `FORMATS` value here. Don't add it, and don't move the JUCE pin to get it.

---

## Common Gotchas

### 1. JUCE_WEB_BROWSER and JUCE_USE_CURL

Always disable unless needed. They add unnecessary dependencies:

```cmake
target_compile_definitions(PluginName PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)
```

### 2. Plugin Code Must Be Unique

The 4-character `PLUGIN_CODE` must be unique across all your plugins. Use meaningful codes:
- Underwater: `Udwt`
- Reverb plugin: `Rvrb`
- Delay plugin: `Dlay`

### 3. COPY_PLUGIN_AFTER_BUILD

Set it to `${PLUGIN_AUTO_INSTALL}`, never a plain `TRUE`. `juce-setup.cmake` installs into per-user folders so no administrator is needed: on a Mac `~/Library/Audio/Plug-Ins/`, on Windows `%LOCALAPPDATA%\Programs\Common\VST3` (it sets `JUCE_VST3_COPY_DIR`, because JUCE's Windows default, `C:\Program Files\Common Files\VST3`, needs administrator rights and a copying build would fail for a normal user). Turn it off with `-DPLUGIN_AUTO_INSTALL=OFF`. On Windows the copy fails while a DAW has the plugin open, so quit the DAW before building.

### 4. Build Directory

Always use out-of-source builds:
```bash
cmake -B build    # Creates build/ directory
cmake --build build
```

Never build in the source directory.

### 5. Xcode vs Command Line Tools

The Command Line Tools are enough for VST3, AU and Standalone. Observed on macOS 15 with no Xcode installed: all three built, the linker ad-hoc signed them, and both starter AUs passed `auval -strict`. Full Xcode is only needed for the Xcode generator (`-G Xcode`) and AUv3. Distributing to other people needs an Apple Developer ID signature (see `prompts/installer.md`), which is about certificates, not Xcode.

### 6. DSP in processBlock

- Never allocate memory in `processBlock` (no `new`, no `std::vector` resize)
- Never lock mutexes
- Never do I/O (file, network, logging)
- Pre-allocate everything in `prepareToPlay`

---

## Looking up JUCE APIs

Don't guess JUCE APIs. Check class names, method signatures, constructors and base classes in the JUCE headers on disk:

- `JUCE/modules/` when the JUCE submodule is checked out, or
- `build/juce-<version>/modules/` at the repo root, which `juce-setup.cmake` creates on the first build of a copy that had no JUCE folder.

Search the modules folder for the class definition, for example `class AudioBuffer` (found in `juce_audio_basics/buffers/juce_AudioSampleBuffer.h`), then read the methods you need. These headers match the exact JUCE version this repo builds with.

An optional JUCE Docs MCP server (`.mcp-servers/juce-docs/`) can look up the online docs instead. It is off by default and needs Node.js; see its README.

---

## Plugin Validation

pluginval is free from Tracktion's official releases: https://github.com/Tracktion/pluginval/releases (CI pins v1.0.4 with SHA-256 checks). On a Mac the program is `pluginval.app/Contents/MacOS/pluginval`; on Windows it is `pluginval.exe`. Validate after building:

```bash
pluginval --strictness-level 5 --validate "plugins/[PluginName]/build/[PluginName]_artefacts/Release/VST3/[DisplayName].vst3"
```

This catches common issues:
- Parameter range violations
- Thread safety problems
- State save/restore failures
- Audio buffer handling errors

CI runs pluginval at strictness 5 against every plugin's VST3 on macOS and Windows: see `.github/workflows/plugin-ci.yml` and `.github/workflows/build-installer.yml`.

---

## Testing (DSP unit tests)

Plugins can opt into unit tests by adding a `tests/` directory next to `Source/`. CI runs `ctest` on every plugin that has `tests/CMakeLists.txt`.

Two patterns exist in this repo:

- **Starters** (`plugins/StarterEffect/tests/`, `plugins/StarterSynth/tests/`): plain C++ tests with the tiny `shared/MiniTest.h` helper, so nothing is downloaded. `DspTests` exercises the DSP classes, `SafetyTests` the shared output safety stage, and `RenderTest` loads the whole processor and renders audio at extreme settings and sample rates. Copy this pattern for beginners.
- **Template** (`templates/tests/`): Catch2, fetched with git on first configure. The plugin's main `CMakeLists.txt` includes `tests/CMakeLists.txt` automatically when the file exists.

### Making DSP testable

To unit-test DSP, extract algorithms into standalone classes that don't depend on `juce::AudioProcessor`:

```cpp
// Source/dsp/MyFilter.h
class MyFilter
{
public:
    void prepare(double sampleRate, int blockSize);
    void process(float* buffer, int numSamples);
private:
    // ...
};
```

`PluginProcessor::processBlock` instantiates and uses these; tests instantiate them directly with synthetic input. Anything that takes a `juce::AudioBuffer` is harder to test cleanly — keep the algorithmic core in plain functions/classes.

### Setting up tests for a plugin

Copy the scaffold:

```bash
mkdir -p plugins/[PluginName]/tests
cp templates/tests/CMakeLists.txt.template plugins/[PluginName]/tests/CMakeLists.txt
cp templates/tests/sample-test.cpp.template plugins/[PluginName]/tests/sample-test.cpp
```

Replace `[PluginName]` in both files. Then build and run:

```bash
cd plugins/[PluginName]
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

The first build pulls Catch2 v3.5.0 via FetchContent, which needs git and adds about 30 seconds. Subsequent builds are fast.

### What to test

Good DSP unit tests:
- **Identity**: silence in → silence out (margin for denormals)
- **Stability**: unit impulse in → bounded output (no NaN, no explosion)
- **Frequency response**: known sine at known frequency → expected gain
- **Parameter sweep**: smoothly varying parameter → no clicks in output (sample-by-sample diff stays bounded)
- **State**: same input twice → same output twice (after `prepare`)

What pluginval already covers (so tests don't need to): parameter ranges, state save/restore round-trip, audio buffer handling, threading behavior.
