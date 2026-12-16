# VST Plugin Builder Workflow

How to go from idea to installed plugin with the five phases. This is the long path, for experienced users and for ambitious plugins.

**New to coding?** Start with [START-HERE.md](START-HERE.md) instead: open this folder in the Claude or ChatGPT desktop app and ask for help making a plugin. The AI follows that guide.

---

## Quick Start

Open this folder in Claude Code (terminal or desktop app) and run the phases below. Other agents: see [AGENTS.md](AGENTS.md).

---

## Phase 1: Dream

```
/dream
```

or

```
/dream "shimmer reverb with pitch-shifted tails"
```

**What happens:** You describe what you want the plugin to do in plain language. Claude asks follow-up questions about the sound, parameters, and UI. No technical knowledge needed.

**What you get:**
- `plugins/YourPlugin/.ideas/creative-brief.md` — What, who, why
- `plugins/YourPlugin/.ideas/parameter-spec.md` — Every knob and slider with ranges
- `plugins/YourPlugin/.ideas/ui-mockup.md` — Layout description

**Tips:**
- Describe sounds, not code. "I want it to sound like playing guitar underwater" is perfect.
- Reference plugins you like. "Similar to Valhalla Shimmer but with a darker tone."
- Don't overthink it. You can always come back and revise.

**When you're done:** Review the specs. If something's off, say so. Once you're happy, move to Phase 2.

---

## Phase 2: Plan

```
/plan YourPlugin
```

**What happens:** Claude reads your specs and designs the technical architecture: signal flow, DSP blocks, JUCE modules needed, and a CMakeLists.txt.

**What you get:**
- `plugins/YourPlugin/.ideas/architecture.md` — Signal flow and DSP design
- `plugins/YourPlugin/CMakeLists.txt` — Build configuration
- `plugins/YourPlugin/Source/` — Starter source files that compile

**Important:** At the end of this phase, the plugin should compile as an empty shell (passes audio through, no processing yet). Claude will verify the build before finishing.

**Tips:**
- If you have opinions about specific DSP approaches, share them.
- Claude checks real JUCE class signatures in the JUCE headers on disk, so the architecture references actual JUCE classes.

**When you're done:** You have a compiling project. Move to Phase 3.

---

## Phase 3: Implement

```
/implement YourPlugin
```

or resume a specific stage:

```
/implement YourPlugin stage2
```

**What happens:** Claude builds the plugin in three stages, checking the build after each one.

### Stage 1: Foundation
- Project compiles and loads as a plugin
- Audio passes through unchanged
- Build verified

### Stage 2: DSP
- Audio processing implemented
- All parameters connected to DSP
- Plugin state saves and restores
- Build verified

### Stage 3: UI
- Custom editor (stock JUCE LookAndFeel, or your own brand if supplied during /dream)
- All controls wired to parameters
- Build verified

**Claude will ask for confirmation between stages.** This is your chance to test in a DAW and give feedback before moving on.

**Tips:**
- After Stage 2, load the plugin in your DAW and test the sound. If something's wrong, say so before moving to UI work.
- If a build fails 3 times on the same error, Claude will stop and reassess rather than keep patching.

**When you're done:** You have a fully functional plugin with a branded UI.

---

## Phase 4: Deploy

```
/deploy YourPlugin
```

**What happens:** Clean Release build, then install into your plugin folders.

**What you get:**
- Mac: VST3 copied to `~/Library/Audio/Plug-Ins/VST3/` and AU to `~/Library/Audio/Plug-Ins/Components/` (the Command Line Tools are enough; full Xcode is not needed)
- Windows: VST3 copied to `%LOCALAPPDATA%\Programs\Common\VST3`, the per-user VST3 folder (no administrator needed). If your DAW doesn't scan it, add it as a custom VST3 folder (in Ableton Live: "Use VST3 Plug-In Custom Folder")
- Quit your DAW before building: on Windows the install fails while the plugin is open
- Standalone app in the build directory

**After deploying:**
1. Turn your monitors down, then open (or restart) your DAW
2. Rescan plugins if needed
3. Find your plugin under your company name (set in `CMakeLists.txt`)
4. Test on a track

---

## Validation (Optional but Recommended)

pluginval is free from https://github.com/Tracktion/pluginval/releases (on a Mac the program is inside `pluginval.app/Contents/MacOS/`; on Windows it is `pluginval.exe`). Validate at any point after a successful build:

```bash
pluginval --strictness-level 5 --validate "plugins/YourPlugin/build/YourPlugin_artefacts/Release/VST3/Your Plugin.vst3"
```

This catches issues that might not show up in normal use:
- Parameter edge cases
- State save/restore bugs
- Thread safety violations
- Unusual buffer sizes

**When to validate:**
- After Stage 1 (basic load test)
- After Stage 2 (DSP stress test)
- After Stage 3 (full validation before release)
- After any significant changes

---

## Iterating on an Existing Plugin

You don't have to start from scratch each time. To modify an existing plugin:

1. Describe the change you want in plain language
2. Claude reads the existing source and specs
3. Makes the change, rebuilds, and verifies

For example:
- "Add a low-pass filter to the Underwater plugin"
- "Change the reverb tail to be longer by default"
- "Make the UI wider and add a waveform display"

---

## Rebuilding After Manual Edits

If you edit source files directly (outside of Claude), rebuild with:

```bash
cd plugins/YourPlugin
cmake --build build --config Release
```

For a clean rebuild, delete the plugin's `build` folder first, then:

```bash
cd plugins/YourPlugin
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

These work on Mac and Windows. On Windows, CMake comes with Visual Studio Build Tools and may need its full path (see START-HERE.md).

---

## Typical Session

A full plugin build usually goes like this:

```
You:    /dream "tape delay with wow and flutter"
Claude: [asks about character, parameters, UI]
You:    [describe what you want]
Claude: [saves specs to .ideas/]

You:    /plan TapeDelay
Claude: [designs DSP, creates CMakeLists, verifies build]

You:    /implement TapeDelay
Claude: [Stage 1: foundation — builds ✓]
Claude: [Stage 2: DSP — builds ✓] "Try it in your DAW"
You:    "The flutter is too subtle"
Claude: [adjusts, rebuilds ✓]
Claude: [Stage 3: UI — builds ✓]

You:    /deploy TapeDelay
Claude: [clean build, installs to plugin directories]
```

Total time depends on complexity, but a simple effect can go from idea to installed in one session.

---

## Troubleshooting

### Plugin doesn't show up in DAW
- Quit and reopen the DAW, then rescan plugins in its settings
- Mac: check the `.vst3` exists in `~/Library/Audio/Plug-Ins/VST3/`
- Windows: check you copied the `.vst3` into `C:\Program Files\Common Files\VST3\`

### AU doesn't show up in Logic
- Full Xcode is not needed. Check `auval -a` lists the plugin, then use Logic's Plug-in Manager > Reset & Rescan Selection
- See `rules/known-issues.yaml`, entry `au-not-loading-mac`

### Build fails with CMake errors
- JUCE: if the `JUCE` folder is empty, the first build downloads JUCE automatically (needs internet). If that failed, delete `build/juce-*` at the repo root and try again
- Check CMake version: `cmake --version` (need 3.22+)

### Plugin crashes in DAW
- Run pluginval to identify the issue
- Check that `processBlock` doesn't allocate memory or do I/O
- Try the Standalone build first (easier to debug)
