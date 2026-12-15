# Deploy — Build and Install

Build the plugin in Release mode, install it to the system plugin directories, and provide the user with verification steps.

## Teach as you go

Briefly explain what's happening at each step. The user should finish this phase understanding what the three plugin formats are, where they live on disk, and why a DAW might need to rescan.

Specific moments to teach:

- **Plugin formats:** "AU is Apple's format, Mac only: Logic Pro and GarageBand only load AU. VST3 works in most other DAWs on Mac and Windows (Ableton, FL Studio, Cubase, Reaper and more). Standalone is a regular app you can run without a DAW, useful for testing on its own."
- **Install locations:** "DAWs look for plugins in specific folders. We install into your personal folders, so no admin password is needed: on a Mac `~/Library/Audio/Plug-Ins/`, on Windows `%LOCALAPPDATA%\Programs\Common\VST3`, the per-user VST3 folder Steinberg defines. The all-users folders (`/Library/Audio/Plug-Ins/`, `C:\Program Files\Common Files\VST3`) need an administrator."
- **Rescanning:** "DAWs load plugins when they start, and many keep a list of what they found. After a rebuild, quit and reopen the DAW, and rescan if the plugin is new."
- **Signing on a Mac:** "macOS only runs signed code. Plugins built on this Mac get a basic signature from Apple's tools automatically, which is enough on this computer; full Xcode is not needed. To give the plugin to other people you need an Apple Developer ID signature, covered in `/installer`."

Keep each note short.

## Trigger

Common phrasings: "/deploy", "/deploy <PluginName>", "install it", "let's get it into my DAW".

## Process

### Step 1: Clean build

Delete the plugin's `build` folder first (Mac: `rm -rf build`; Windows PowerShell: `Remove-Item -Recurse -Force build`), then:

```bash
cd plugins/[PluginName]
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure   # if the plugin has tests
```

On Windows use `cmake.exe` and `ctest.exe` from Visual Studio Build Tools if they are not on the path (see `START-HERE.md`).

Tell the user why we do a clean Release build (vs incremental Debug): we want optimization on, and we want to make sure no stale artifacts are around.

**On build failure:** Consult `rules/known-issues.yaml` *before* trying fresh diagnosis. Grep the build output against each entry's `detect` patterns. If you find a match, apply the listed fix and increment that entry's `frequency` counter. If no match, diagnose normally — and once resolved, append a new entry to `known-issues.yaml` with a `detect` pattern future runs can match on.

### Step 2: Verify artifacts

Check that the plugin binaries were created:

```bash
ls -la build/[PluginName]_artefacts/Release/VST3/
ls -la build/[PluginName]_artefacts/Release/AU/          # Mac only
ls -la build/[PluginName]_artefacts/Release/Standalone/
```

On Windows: `Get-ChildItem build\[PluginName]_artefacts\Release -Recurse -Depth 1`.

### Step 3: Verify installation

**Mac:** with `PLUGIN_AUTO_INSTALL` on (the default on Mac), the build copies the plugins to:

- **VST3:** `~/Library/Audio/Plug-Ins/VST3/[DisplayName].vst3`
- **AU:** `~/Library/Audio/Plug-Ins/Components/[DisplayName].component`

Verify:
```bash
ls -la ~/Library/Audio/Plug-Ins/VST3/ | grep "[DisplayName]"
ls -la ~/Library/Audio/Plug-Ins/Components/ | grep "[DisplayName]"
```

**Windows:** with `PLUGIN_AUTO_INSTALL` on (the default), the build copies the VST3 to the per-user folder, no administrator needed:

- **VST3:** `%LOCALAPPDATA%\Programs\Common\VST3\[DisplayName].vst3`

Verify: `Get-ChildItem "$env:LOCALAPPDATA\Programs\Common\VST3\[DisplayName].vst3"`. The copy fails if a DAW has the plugin open: quit the DAW first. If the DAW doesn't scan that folder, add it as a custom VST3 folder (Ableton Live: "Use VST3 Plug-In Custom Folder"). Last resort: copy it into `C:\Program Files\Common Files\VST3`, which needs an administrator password on a standard account.

### Step 4: Pre-shipping checklist

Walk every item below in order. Each is a hard gate — do not skip any. If an item can't be verified now (e.g. user can't open their DAW right now), say so explicitly and mark it pending; don't silently skip.

1. **Release build succeeded** with no errors. (From Step 1.)
2. **Every requested format produced an artifact.** Check the `formats` list in `status.json`. Verify each: `.vst3`, `.component` (Mac), and the Standalone `.app` (Mac) or `.exe` (Windows).
3. **Plugins installed to system directories.** (From Step 3.)
4. **pluginval at strictness 5 passes** — or has an explicit reason for skipping. Run:
   ```bash
   pluginval --strictness-level 5 --validate "build/[PluginName]_artefacts/Release/VST3/[DisplayName].vst3"
   ```
   On a Mac, pluginval's program is inside the app: `pluginval.app/Contents/MacOS/pluginval`. On Windows it is `pluginval.exe`. Get it from the official releases at https://github.com/Tracktion/pluginval/releases.
   On failure, see `rules/known-issues.yaml` (entry `pluginval-strictness-5-fail`). Tell the user what `pluginval` checks: parameter range violations, threading bugs, state save/restore failures, audio buffer handling.
5. **Plugin loads in the target DAW** (user confirms). For AU plugins: Logic Pro. For VST3: Ableton, Reaper, or whatever the user has. Remind them to turn their monitors down before the first load.
6. **All parameters automate.** User moves each control, records automation, scrubs the timeline, and confirms the parameter follows.
7. **Plugin state persists across reload.** User closes and reopens the DAW project; parameter values are intact.
8. **No crash on plugin window close/reopen.** User opens the plugin's editor, closes it, reopens it, repeats 3x.

If any item fails, stop and fix before reporting success. Surface what was checked vs. what's pending in the report.

### Step 5: Report

Print:
```
[PluginName] deployed successfully.

Installed to:
  Mac VST3:     ~/Library/Audio/Plug-Ins/VST3/[DisplayName].vst3
  Mac AU:       ~/Library/Audio/Plug-Ins/Components/[DisplayName].component
  Windows VST3: %LOCALAPPDATA%\Programs\Common\VST3\[DisplayName].vst3

To test:
  1. Open your DAW (Ableton, Logic, etc.)
  2. Rescan plugins if needed
  3. Find "[DisplayName]" under the manufacturer name set in CMakeLists.txt
  4. Insert on a track and test

To rebuild after changes:
  cd plugins/[PluginName] && cmake --build build --config Release
  (quit the DAW first, then reopen it after the build)
```

### Step 6: Update `status.json`

If all items in Step 4 passed, update `plugins/[PluginName]/status.json`:

- Set `phase` to `"deployed"`.
- Update `last_build` (result, timestamp, config: "Release").
- Update `last_validation` with the pluginval result and strictness.

If any checklist item is pending or failed, leave `phase` at its previous value and record the failure in `last_build` or `last_validation`.

## Notes

- Full Xcode is not required. On macOS 15 with only the Command Line Tools, the starters' AU builds passed `auval -strict`. Loading in Logic Pro itself was not part of that check.
- After deploying, restart the DAW, and rescan if the plugin is new.
- The Standalone version can be run directly for quick testing without a DAW.
