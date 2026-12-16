# Debug — Plugin Diagnosis

Walk a user from symptom to fix when something's wrong with a plugin. Six common categories: it won't build, won't load, makes the wrong sound, loses state, crashes, or doesn't respond to automation.

## Teach as you go

Before each diagnostic step, say in 1–2 sentences what you're checking and why. Debugging is the place users learn the most about how plugins actually work — they're staring at concrete failure modes. Don't waste the moment.

Specific moments to teach:

- **When checking the audio thread:** "Audio runs on a separate, real-time thread. Anything that can block — `new`, mutex locks, file I/O — causes audible clicks or dropouts. That's the first thing we check on click/pop reports."
- **When checking an AU on a Mac:** "macOS only loads code that carries a signature. A plugin built on this Mac gets a basic one automatically from Apple's tools, which is enough here; full Xcode is not needed. A plugin downloaded from somewhere else needs a proper Developer ID signature, or macOS blocks it."
- **When checking parameter IDs:** "APVTS keys state by parameter ID. If an ID was renamed between sessions, the old saved state can't find a home — values look 'lost' but the data is still in the project file."

## Trigger

Common phrasings: "/debug", "/debug <PluginName>", "plugin won't load", "I'm getting clicks", "state isn't saving", "crashes when I open the editor", "Logic doesn't see it".

## Process

### Step 1: Identify the symptom category

Ask (or infer):

1. **What do you see?** (compile error, "failed to load" in DAW, silence, distortion, clicks/pops, wrong sound, parameter values reset, crash)
2. **When does it happen?** (always, only on first load, only under CPU load, only on close, only after change X)
3. **Which DAW, format and computer?** (Logic+AU, Ableton+VST3, Reaper+VST3, Standalone; Mac or Windows)
4. **What changed recently?** (new code, JUCE submodule update, macOS update, new parameter)

Classify into one of these categories — pick the dominant one if it's mixed:

| Category | Example symptoms |
|----------|------------------|
| **BUILD** | CMake error, compiler error, linker error, missing header |
| **LOAD** | Build succeeds, DAW says "failed to load" or silently doesn't show plugin |
| **AUDIO** | Plugin loads, but: silence, distortion, clicks/pops, wrong frequency response, latency |
| **STATE** | Parameter values don't persist after closing/reopening project |
| **CRASH** | Plugin loads then crashes — on insert, on edit, on close, under load |
| **AUTOMATION** | Parameters don't move when automation plays back, or move but don't affect sound |

### Step 2: Consult `rules/known-issues.yaml`

Read `rules/known-issues.yaml`. For each entry, check whether any of its `detect` substrings appear in the user's error output, build log, or symptom description.

If a match is found:
- Tell the user which entry matched and why.
- Apply the listed `fix`.
- Increment the entry's `frequency` counter and update `last_seen` to today's date.
- Verify the fix worked (rebuild, reload, retest).

If no entry matches, proceed to Step 3.

### Step 3: Walk structured diagnostics by category

Pick the category from Step 1. Walk these checks in order. Stop when the symptom is gone.

#### BUILD

1. Read the actual error output, not just "it failed". Ask for the last 30–50 lines.
2. JUCE: `juce-setup.cmake` uses `JUCE/` when it contains `CMakeLists.txt`, and otherwise downloads the pinned JUCE into `build/juce-<version>/` at the repo root. If the download failed, check the internet connection, delete that folder and configure again. A git clone can also run `git submodule update --init --recursive`.
3. Verify CMake version: `cmake --version` should be 3.22 or newer. On Windows, CMake comes with Visual Studio Build Tools and may need its full path (see `START-HERE.md`).
4. Look up unfamiliar JUCE class names in the JUCE header files in `JUCE/modules/` (or `build/juce-<version>/modules/` in a copy that had no JUCE folder) before assuming the API is correct.
5. Try a clean rebuild: delete the plugin's `build` folder (Mac: `rm -rf build`; Windows PowerShell: `Remove-Item -Recurse -Force build`), then `cmake -B build -DCMAKE_BUILD_TYPE=Release` and `cmake --build build --config Release`.
6. Windows only: errors about paths that are too long mean the project folder is too deep. Move it somewhere short such as `C:\Plugins\`.

#### LOAD

1. Confirm the artifact exists at the install path:
   - Mac VST3: `ls ~/Library/Audio/Plug-Ins/VST3/[DisplayName].vst3`
   - Mac AU: `ls ~/Library/Audio/Plug-Ins/Components/[DisplayName].component`
   - Windows VST3: `Get-ChildItem "$env:LOCALAPPDATA\Programs\Common\VST3\[DisplayName].vst3"` (the per-user folder the build installs to; if the DAW doesn't scan it, add it as a custom VST3 folder)
2. Check the two 4-character codes in `CMakeLists.txt` are not shared with another installed plugin.
3. Restart the DAW and trigger a rescan (Logic: Plug-in Manager > Reset & Rescan Selection; Ableton: Settings > Plug-Ins > Rescan, holding Option on Mac or Alt on Windows for a full rescan).
4. Run `pluginval --strictness-level 5 --validate <path>` — many "won't load" issues surface here.
5. For AU specifically (Mac): `auval -a` lists the Audio Units macOS can see, and `auval -v aufx <PLUGIN_CODE> <MANUFACTURER_CODE>` validates an effect (use `aumu` for an instrument).

#### AUDIO

1. **Silence:** confirm `processBlock` is being called (add a temporary `juce::Logger::writeToLog` outside the audio thread or set a counter member). Confirm the buffer isn't being cleared after processing.
2. **Clicks/pops:** look for allocations or locks in `processBlock`. Common offenders: `std::vector::push_back`, `juce::String` construction, `DBG()` calls, `std::lock_guard`. Move them all to `prepareToPlay`.
3. **Distortion at unity:** confirm wet/dry mix isn't double-applying gain. Check that the input buffer isn't being summed into itself.
4. **Wrong frequency response:** verify filter coefficients are recomputed when sample rate changes (in `prepareToPlay`, not just the constructor).
5. **Latency:** if DSP introduces delay, the processor must call `setLatencySamples()` so the DAW can compensate.

#### STATE

1. Compare the parameter IDs in `createParameterLayout()` against what's stored in the saved project. Renames break restore.
2. Verify `getStateInformation` and `setStateInformation` are using APVTS's serialization — ad-hoc serialization usually has the bug.
3. For non-parameter state: that's not handled by APVTS automatically. Add it to a child ValueTree node and serialize manually.
4. Check the saved project file (XML for Reaper; binary for Ableton — extract via `als2xml`) to see what's actually stored.

#### CRASH

1. Build a Debug version: `cmake -B build-debug -DCMAKE_BUILD_TYPE=Debug -DPLUGIN_AUTO_INSTALL=OFF` then `cmake --build build-debug --config Debug`.
2. Run the Standalone under a debugger to get a stack trace on the crash:
   - Mac: `lldb "build-debug/[PluginName]_artefacts/Debug/Standalone/[DisplayName].app/Contents/MacOS/[DisplayName]"` then `run` (lldb comes with the Command Line Tools).
   - Windows: open `build-debug\[PluginName]_artefacts\Debug\Standalone\[DisplayName].exe` in a debugger such as Visual Studio, or read the crash details in Event Viewer.
3. Common offenders: dangling pointer in editor (processor outlives editor — make sure listeners are removed in editor destructor), null dereference on first call, unguarded UI update from audio thread.
4. Run pluginval at strictness 10 — it stresses concurrent edit/process patterns.

#### AUTOMATION

1. Verify APVTS is wired correctly — every parameter has an entry in `createParameterLayout()` and the editor uses `SliderAttachment` (not manual listeners).
2. Confirm the parameter ID strings are identical between processor (where the parameter is created) and editor (where the attachment is made).
3. Check whether the DAW shows the parameter at all — if it doesn't, the issue is in `createParameterLayout()`. If it does but doesn't react, the issue is in the DSP code reading the parameter.
4. Trigger a DAW rescan — DAWs cache parameter lists.

### Step 4: Record new findings

If the resolution wasn't already in `rules/known-issues.yaml`, append a new entry. Use this shape (see existing entries for examples):

```yaml
- id: <short-kebab-case-id>
  symptom: <one line>
  detect:
    - <substring 1>
    - <substring 2>
  fix: |
    <multi-line fix>
  frequency: 1
  last_seen: <YYYY-MM-DD>
```

Pick a `detect` pattern that's specific enough to not false-match but general enough to catch the same error in different builds. The next person to hit this saves time.

### Step 5: Verify and report

After applying a fix:

1. Clean rebuild: delete the `build` folder, then `cmake -B build -DCMAKE_BUILD_TYPE=Release` and `cmake --build build --config Release`, then `ctest --test-dir build -C Release --output-on-failure` if the plugin has tests.
2. Re-test the original failure mode. Don't trust "it should be fixed now" — confirm.
3. Update `plugins/[PluginName]/status.json`: update `last_build` with the new result. (Schema in `rules/status-schema.md`.)
4. Tell the user what was wrong, what fixed it, and whether you added a new entry to `known-issues.yaml`.

## Notes

- If three diagnostic attempts in a category don't move the needle, stop and reassess. Ask the user whether the symptom changed, or whether you've been chasing the wrong category.
- When an API name is in doubt, read the JUCE header files in `JUCE/modules/` (or `build/juce-<version>/modules/` in a copy that had no JUCE folder). Fabricated APIs cause errors that look like new bugs.
- Reference `plugins/underwater/Source/` and `plugins/ReverbATron/Source/` for known-good patterns when comparing against broken code.
