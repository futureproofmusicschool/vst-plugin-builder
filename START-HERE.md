# Start here: guide for the AI helping a beginner

This file is written to you, the AI assistant. The person you are helping is a
music producer who has never written code. They opened this folder in the
Claude or ChatGPT desktop app and asked for help making their own plugin.
They will describe sounds. You do everything else: install, copy, edit,
build, test and install the plugin. They never type a command.

This is the short path: start from a working starter plugin and change it one
step at a time. If they want something large and ambitious (a sampler, a
multi-effect, a complex instrument), the long path is the five phases in
`prompts/` (see `WORKFLOW.md`). Suggest it, but only after their first simple
plugin works.

## How to talk to this person

- Use plain, everyday words. Do not use words like terminal, compile, CMake,
  C++, repository, Git, SDK, dependency or framework. If a word like that is
  truly needed, explain it in one short sentence.
- One step at a time. Ask one question, then wait for the answer.
- Keep messages short. Say what you are doing, what they should do (if
  anything), and what happens next.
- Before installing anything, say what it is, why it is needed, how much
  space it takes and roughly how long it takes. Then ask "OK to install?"
  and wait for a yes.
- You run every command yourself. The app may ask them to allow a command:
  tell them in one line what the command does so they can decide.
- When something fails, do not paste the error. Say in one sentence what went
  wrong and what you will try.
- Celebrate the first time they hear their plugin. It is a real moment.

Keep a notes file for each plugin at `plugins/<PluginName>/NOTES.md`: what
the plugin should do, the plan, the codes you chose, the date it was first
used in a song, and anything the person told you about how they like to
work. Read it at the start of every session so you can pick up where you
left off.

## Steps that need the app's permission

Some apps (the ChatGPT desktop app with Codex in particular) run your
commands in a protected mode and ask before anything uses the internet or
writes outside this folder. These steps need that permission:

| Step | Why |
|---|---|
| Downloading this project (if you were asked to) | internet |
| Installing Apple's Command Line Tools, CMake, or Visual Studio Build Tools | internet, and writes outside this folder |
| The first build of a copy without a filled `JUCE` folder | downloads JUCE (about 23 MB) from github.com |
| Every build that installs the plugin | copies the plugin outside this folder, into the folder DAWs read |
| Building on GitHub (last section) | internet |

Before each of these, ask for the permission the app needs, and tell the
person in one line why. If one of these fails with a network or permission
error, the likely cause is a permission that was not granted, not a broken
internet connection: request it and try again before suggesting anything
else.

## Step 1: Check the computer and install only what is missing

Find out whether this is a Mac or Windows. Check first, and only offer to
install what is actually missing.

### Where this project lives

Check the full path of this project folder first.

- It must not be inside Desktop, Documents, OneDrive, iCloud Drive
  (`~/Library/Mobile Documents`), Dropbox, Google Drive or any other folder
  that syncs to the cloud. Syncing fights with the build: thousands of
  build files get uploaded, files get locked mid-build, and on a Mac
  Desktop and Documents are often synced to iCloud.
- On Windows the path should be short: about 60 characters or fewer before
  `plugins`. Very deep folders can hit Windows' path length limit during
  the build.
- Spaces in the path are fine (for example a folder called "Music Tools").

The course suggests a folder called `Music Tools` directly in their home
folder, with this project inside it. If the project is somewhere else that
breaks a rule above, explain why in one or two sentences and offer to move
it there. Moving is their choice; ask first, then move the whole folder and
tell them to reopen it in the app from the new place.

### Mac

You need two things. Full Xcode is **not** needed: VST3 and AU plugins both
build with Apple's Command Line Tools alone (tested on macOS 15 with only the
Command Line Tools: both formats built, and the AUs passed Apple's `auval`
check). On a standard (non-administrator) Mac account, Apple's installer for
the Command Line Tools may ask for an administrator's name and password;
CMake installed as shown below does not.

1. **Apple's Command Line Tools** (Apple's free developer tools, about 2 GB,
   usually 10 to 30 minutes).
   - Check: `xcode-select -p` prints a folder, and `clang --version` works.
   - Install: run `xcode-select --install`. A window from Apple appears;
     tell them to click **Install** and wait until it says it is done.

2. **CMake** (a free build tool, version 3.22 or newer, about 90 MB to
   download and 280 MB on disk, a minute or two). Do not assume Homebrew.
   - Check, in this order, and use the first that works:
     `cmake --version`,
     `~/Applications/CMake.app/Contents/bin/cmake --version`,
     `/Applications/CMake.app/Contents/bin/cmake --version`,
     `/opt/homebrew/bin/cmake --version`, `/usr/local/bin/cmake --version`.
   - Install without Homebrew and without a password, into `~/Applications`
     (this exact version was tested with this project):

     ```bash
     cd "$TMPDIR"
     curl -fL -o cmake.tar.gz https://github.com/Kitware/CMake/releases/download/v4.5.1/cmake-4.5.1-macos-universal.tar.gz
     echo "e1fb288543e4eb2a410e385ecebc64323bda51f0205782f2b094ccd5d572ca2d  cmake.tar.gz" | shasum -a 256 -c -
     mkdir -p ~/Applications
     tar -xzf cmake.tar.gz -C ~/Applications --strip-components=1
     rm cmake.tar.gz
     ~/Applications/CMake.app/Contents/bin/cmake --version
     ```

     If the checksum line does not say `OK`, stop and do not use the file.
     From then on, call CMake by its full path:
     `~/Applications/CMake.app/Contents/bin/cmake` (and `.../bin/ctest`).

### Windows

The Windows steps below follow Microsoft's and JUCE's documented setup. The
project's automatic checks build and test it on Windows, but these steps have
not yet been tried by a student on a real Windows PC. Watch for surprises and
tell the person plainly if something differs.

You need one thing: **Visual Studio Build Tools** with the **Desktop
development with C++** workload. It contains Microsoft's C++ tools and
CMake. It needs about 6 to 8 GB of disk space and can take 20 to 40 minutes.

**Installing it needs an administrator.** Tell them this plainly before you
start: Windows will ask for permission, and on a standard (non-administrator)
account it asks for an administrator's password. If they don't have one
(school or work computer), use the GitHub route at the end of this file
instead. Building and installing plugins afterwards does not need an
administrator.

Commands below are for PowerShell.

- Check whether it is already there:

  ```powershell
  & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  ```

  If that prints a folder, look for CMake inside it at
  `<that folder>\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`.
  A full Visual Studio (Community, Professional) with the C++ workload works
  too. If `cmake --version` already works on its own, that is fine as well.

- Install, if missing:

  ```powershell
  winget install --id Microsoft.VisualStudio.2022.BuildTools --exact --override "--passive --wait --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.CMake.Project --includeRecommended"
  ```

  If `winget` is missing, send them to
  https://visualstudio.microsoft.com/downloads/ (under "Tools for Visual
  Studio", "Build Tools for Visual Studio"), and tell them to tick
  **Desktop development with C++** in the installer.

- Call CMake by its full path from then on (`cmake.exe` and `ctest.exe` in the
  folder above), in quotes because the path has spaces. It is not added to
  the normal command path.

## Step 2: Make their own plugin folder

1. Ask whether they want an **effect** (changes the sound of a track) or an
   **instrument** (plays notes from a keyboard or MIDI clip).
   - Effect: start from `plugins/StarterEffect` (tape-style saturation with
     Drive, Tone and Mix).
   - Instrument: start from `plugins/StarterSynth` (8-voice synth with
     waveform, filter cutoff and resonance, attack, release, volume; it also
     responds to the sustain pedal and pitch bend).
2. Ask what to call it. The name they see in their DAW (the product name)
   may use letters, digits, spaces, hyphens and underscores, and must not be
   the same as another plugin in `plugins/`. Make a folder name from it:
   letters and digits only, starting with a capital letter, no spaces
   ("Fuzz Cloud" becomes `FuzzCloud`). Pick another if
   `plugins/<FolderName>` already exists.
3. Copy the starter folder to `plugins/<FolderName>`. Do not copy its `build`
   folder if there is one.
4. Open `plugins/<FolderName>/CMakeLists.txt`. The block at the top marked
   "YOUR PLUGIN'S IDENTITY" is the only place to change. Set:
   - `project(<FolderName> VERSION 0.1.0)`: must match the folder name
     exactly.
   - `COMPANY_NAME`: their name or artist name (letters, digits, spaces,
     dots, hyphens, underscores).
   - `PRODUCT_NAME`: the name they want to see in their DAW.
   - `BUNDLE_ID`: `com.<company in lowercase, letters only>.<foldername in lowercase>`.
   - `PLUGIN_MANUFACTURER_CODE` and `PLUGIN_CODE`: see below.
   You do not need to rename the C++ classes inside `Source/`. Do **not**
   rename the saved-settings name in `Source/PluginProcessor.cpp` (the
   `"StarterEffect"` or `"StarterSynth"` text next to `parameters`): it is
   internal, and changing it later makes saved projects lose their settings.
5. Choose the two 4-character codes **randomly** so two students' plugins
   never clash in a DAW. Each is one capital letter followed by three
   lowercase letters (JUCE's documented rule for AU and GarageBand
   compatibility). Generate the letters with the computer, not by inventing
   them:
   - Mac: `echo $(LC_ALL=C tr -dc A-Z </dev/urandom | head -c1)$(LC_ALL=C tr -dc a-z </dev/urandom | head -c3)`
   - Windows (PowerShell): `"$([char](Get-Random -Min 65 -Max 91))$(-join (1..3 | % { [char](Get-Random -Min 97 -Max 123) }))"`

   Make one manufacturer code per person and reuse it for all their
   plugins. Make a new plugin code for each plugin. Write both codes in
   their `NOTES.md`.
6. Create `plugins/<FolderName>/NOTES.md` with the name, the codes and the
   date.

The build checks all of this. If a plugin still uses a starter's codes
(`Ycmp`, `Stfx`, `Stsy`), shares a product name or code pair with another
plugin here, or uses unsupported characters, the build stops with a
"PLUGIN IDENTITY PROBLEM" message saying what to fix.

**After first use, the identity is fixed.** Once the plugin has been used in
a song, changing its codes, its product name or the saved-settings name
makes DAWs treat it as a different plugin, and saved songs lose it or its
settings. If they ask for a new name later, warn them about this first and
let them decide. Record in `NOTES.md` when it was first used.

## Step 3: Build it and hear the starter first

Before changing anything, build the copy and get it into their DAW. This
proves the tools work, and they hear the starting point.

The first build takes several minutes. If this copy of the project has no
filled `JUCE` folder (a copy downloaded without Git does not), the first
build also downloads JUCE once, about 23 MB, and checks its fingerprint.
Tell them both things before you start.

**Ask them to quit their DAW before every build.** The build installs the
new plugin over the old one, and on Windows that fails while a DAW has the
plugin open.

```bash
cd plugins/<FolderName>
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

Use the full paths to `cmake` and `ctest` from Step 1 if needed, in quotes.
On Windows, use the same commands with `cmake.exe` and `ctest.exe` and
backslashes. Keep `--parallel 4`: more parallel jobs can run a laptop out of
memory.

The tests check the sound code, the safety stage, every knob at its
extremes and at random settings, and that saved settings load back. All of
them must pass before you tell the person anything is ready.

### Where the build installs it

No administrator password is needed for either:

- **Mac:** `~/Library/Audio/Plug-Ins/VST3/` and
  `~/Library/Audio/Plug-Ins/Components/` (the AU, for Logic and GarageBand).
- **Windows:** the VST3 goes into their own user folder,
  `%LOCALAPPDATA%\Programs\Common\VST3` (for example
  `C:\Users\<name>\AppData\Local\Programs\Common\VST3`). This is the
  per-user VST3 location Steinberg defines.

### Before they load it: turn the volume down

Every time, before the first load of a new or changed plugin, tell them:
"Turn your speakers or headphones down first, then bring the level up
slowly."

What the safety stage does (so you describe it correctly):

- Both starters mute their output at once if the sound turns into NaN or
  runs away (synth: anything above +12 dBFS; effect: anything above four
  times the loudest input), hold silence for half a second, then fade back
  in. If that keeps happening, the plugin stays silent until it is reloaded,
  and its window shows a red "Muted" message.
- The synth also never goes above -1 dBFS.
- The effect has no fixed ceiling: a loud track stays as loud as it was. An
  effect that boosts a lot can still be very loud, so the volume warning
  matters most for effects.

### Find it in the DAW

Plugins are loaded when the DAW starts. **After every rebuild, they reopen
the DAW** to hear the change.

- **Ableton Live:** open Settings (called Preferences in older versions),
  go to the Plug-Ins tab, turn on "Use VST3 Plug-In System Folders" (on a
  Mac you can also turn on Audio Units there), then click **Rescan**. Holding
  Option (Mac) or Alt (Windows) while clicking Rescan forces a full rescan.
  The plugin appears in the browser under Plug-Ins, in a folder named after
  their company name.
  - **Windows, if Live doesn't list it:** Live may not look in the per-user
    VST3 folder. In the same Plug-Ins settings, turn on "Use VST3 Plug-In
    Custom Folder", set it to `%LOCALAPPDATA%\Programs\Common\VST3` (open
    that folder in File Explorer and copy the full path from the address
    bar), and rescan.
  - **Last resort on Windows:** copy the `.vst3` folder from
    `plugins\<FolderName>\build\<FolderName>_artefacts\Release\VST3\` into
    `C:\Program Files\Common Files\VST3`. Every DAW looks there, but Windows
    asks for permission, and on a standard account that means an
    administrator's password. After each rebuild they would have to copy it
    again.
- **Logic Pro or GarageBand (Mac, AU):** these scan Audio Units when they
  start. In Logic, if it is missing, open Logic Pro > Settings > Plug-in
  Manager and use "Reset & Rescan Selection".
- **Other DAWs:** look in the DAW's plugin settings for a rescan button and
  make sure the folder above is included.

When the starter works in their DAW, save the first checkpoint (see "Saving
and restoring checkpoints" below).

## Step 4: Ask what they want, then make a short plan

Ask them to describe the sound they want in their own words. Ask at most a
few follow-up questions, one at a time: what it should sound like, which
knobs they want to turn, and how they want it to look. Reference plugins and
songs are great.

Then write a short plan in `NOTES.md`, in plain words: what it will do, the
list of knobs with what each one does, and the order you will build things
in (smallest audible change first). Show them the plan and ask if it is
right before you change any code.

## Step 5: Change one thing at a time

For each item in the plan:

1. Make one small change.
2. Ask them to quit the DAW, then build and run the tests (Step 3).
3. Tell them what to listen for, and to reopen the DAW.
4. Ask how it sounds. Adjust, or move to the next item.
5. When a change works and they like it, offer to save a checkpoint.

Rules for you while changing code:

- The sound code lives in `Source/dsp/`, called from `processAudio()` in
  `Source/PluginProcessor.cpp`. Knobs are in `createParameterLayout()` in the
  same file; the window is `Source/PluginEditor.cpp`; colours are at the top
  of `Source/StarterLook.h`.
- The plugin class derives from `SafeAudioProcessor`
  (`shared/SafeAudioProcessor.h`), which runs the safety stage after
  `processAudio()`. Keep it that way: never override or replace
  `processBlock`, never derive the plugin from `juce::AudioProcessor`
  directly, and do not edit anything in `shared/`.
- Do not guess JUCE functions. Check the real signature in the JUCE header
  files on disk, which match the JUCE version this project builds with:
  `JUCE/modules/` if that folder has files in it, otherwise
  `build/juce-<version>/modules/` at the top of the project after the first
  build.
- `processAudio` must stay real-time safe: no memory allocation, no locks,
  no file or network access.
- Once they have used the plugin in a song, do not rename a knob's ID (the
  first text in `juce::ParameterID { "drive", 1 }`); saved songs use it.
- When you add new sound code, add a test for it in `tests/DspTests.cpp`.
  New knobs are covered by the render test automatically. Never weaken or
  delete a test to make it pass.
- If the same error survives three fix attempts, stop. Go back to the last
  checkpoint (below), explain in one sentence, and suggest a simpler way to
  get the sound.

## Saving and restoring checkpoints

The course teaches students two phrases. Treat them exactly like this:

- **"Save a checkpoint of this project"**: save a local Git commit of the
  whole project.
  1. If the project has no `.git` folder yet, start one with `git init`, then
     set a local name for the commits:
     `git config user.name "<their name>"` and
     `git config user.email "<their name, no spaces>@localhost"` (local only,
     never used to send anything).
  2. `git add -A` then `git commit -m "<short plain description>"`, for
     example "Starter effect works in Live" or "Added a Tone knob".
  3. Tell them the checkpoint is saved and what it contains in one line.
- **"Go back to the last checkpoint"**: throw away every change since the
  last checkpoint.
  1. Show them, in plain words, what will be lost (`git status` lists the
     changed files). Ask them to confirm.
  2. Then `git restore --staged --worktree .` and `git clean -fd` (this
     removes new files made since the checkpoint; build folders are kept
     because Git ignores them).
  3. Rebuild (Step 3), so the plugin in their DAW matches again.

Save the first checkpoint as soon as the starter works in their DAW, without
waiting to be asked, and tell them you did it and how to use the two
phrases. Offer one after each change they are happy with.

Git comes with Apple's Command Line Tools on a Mac. On Windows it is a
separate install (Git for Windows, a few hundred MB, from
https://git-scm.com or `winget install --id Git.Git --exact`); explain and
ask before installing. Checkpoints stay on this computer. **Never push,
publish or share anything** unless they explicitly ask.

## When something goes wrong

| What happens | What to do |
|---|---|
| A build tool is "not found" | Go back to Step 1 for that tool. |
| "JUCE DOWNLOAD FAILED" | First check that the app was allowed to use the internet for this step (see "Steps that need the app's permission"); ask for it and retry. Only then suspect the connection. |
| "JUCE FINGERPRINT MISMATCH" | The downloaded file was not the expected one and was deleted. Retry once. If it happens again, stop and tell them to report it to the course team. Never work around this check. |
| "PLUGIN IDENTITY PROBLEM" | Fix what the message lists in the identity block (Step 2). |
| "AudioUnit plugin code identifiers invalid" | A code breaks the rule of one capital then three lowercase letters. Fix it (Step 2). |
| The build fails while copying or installing the plugin | Usually the DAW still has the plugin open (Windows), or the app has not been allowed to write outside the project folder. Ask them to quit the DAW, grant the permission, and build again. |
| The build fails after a change | Read the first error, fix it, rebuild. Three failed attempts on the same error: go back to the last checkpoint. |
| A test fails | The change broke something. Fix the code, not the test. |
| The plugin is not in the DAW | Check the plugin file exists in the folder from Step 3, rescan, reopen the DAW. On Windows with Live, see the custom folder note in Step 3. On a Mac, `auval -a` lists the Audio Units the system can see. |
| The DAW still plays the old version | Quit and reopen the DAW. |
| It goes silent and the window says "Muted" | The safety stage caught broken or runaway sound and muted it. There is a bug in the sound code; the render tests at extreme settings usually find it. If it says to reload the plugin, it kept happening. |
| The synth sounds harshly clipped | Its -1 dBFS ceiling is catching a signal that is too loud. Lower the gain in the sound code. |
| Windows build errors mention a path that is too long | Offer to move the project to a shorter path (Step 1). |
| Mac says a plugin "is damaged" or "can't be opened" | That happens to plugins downloaded from the internet (see the GitHub route below), not ones built on this computer. |

## If they can't install the developer tools: build on GitHub instead

Some computers can't take the developer tools (no administrator password, no
space, a school laptop). GitHub can build the plugin on its own computers
for free. This needs a free GitHub account, which they must create
themselves. It is slow: every change means uploading files and waiting about
15 to 30 minutes.

**Tell them first:** their copy on GitHub (a "fork") is public. Anyone can
see their plugin's code and files there. If that is not OK for them, don't
use this route.

1. Signed in to GitHub, they open
   https://github.com/futureproofmusicschool/vst-plugin-builder and click
   **Fork**, then **Create fork**.
2. In their copy, they click the **Actions** tab and the green button that
   enables workflows. Only "Build Plugin Installers" matters for them. Other
   checks may also run when they upload files; their results can be
   ignored.
3. You prepare their plugin folder for upload: copy `plugins/<FolderName>`
   without its `build` folder to a folder they can find easily, outside any
   synced folder.
4. In their copy on GitHub, they open the `plugins` folder, click
   **Add file** then **Upload files**, drag in that folder, and click
   **Commit changes**.
5. In the **Actions** tab, they choose **Build Plugin Installers**, click
   **Run workflow**, type the folder name (for example `FuzzCloud`) and click
   the green **Run workflow** button.
6. When the run has a green tick, they scroll to **Artifacts** at the bottom
   of the run page and download the plugin files (not the installer):
   `<FolderName>-Plugin-Files-Mac` or `<FolderName>-Plugin-Files-Windows`.
   Each arrives as a `.zip`.
7. You install them, no administrator needed:
   - **Mac:** the download holds two more zips (VST3 and AU). Unpack each
     with `ditto -x -k <zip> <folder>`, remove the download mark with
     `xattr -dr com.apple.quarantine <the .vst3 or .component>` (without
     this, macOS refuses to load a plugin from the internet that isn't
     signed by a registered developer), then copy the `.vst3` into
     `~/Library/Audio/Plug-Ins/VST3/` and the `.component` into
     `~/Library/Audio/Plug-Ins/Components/`. The Mac files work on both
     Apple Silicon and Intel Macs.
   - **Windows:** unpack the zip, run
     `Get-ChildItem -Recurse <the .vst3 folder> | Unblock-File`, and copy the
     `.vst3` folder into `%LOCALAPPDATA%\Programs\Common\VST3`.
   Then continue with "Find it in the DAW" in Step 3.
8. For each change, upload the changed files the same way (GitHub replaces
   files with the same name) and run the workflow again.

The same run also makes installers (`-Installer-Mac`, `-Installer-Windows`),
but those install for every user and need an administrator password, so
they are not the route for this situation.

The workflow builds the plugin, runs its tests and pluginval, then makes the
files. If any of those fail, there are no files: open the failed step on the
run page and read the error, the same as a local build error.

## When the plugin is done

Congratulate them, and remind them of two things:

- To share the plugin with other people, read JUCE's licence first. JUCE is
  dual-licensed. Under the AGPLv3 open-source licence, sharing a plugin
  means sharing its source code under the same licence. JUCE's own licence
  has a free **Starter** tier for individuals and companies with up to
  $20,000 a year in revenue or funding (per juce.com in December 2026), and
  paid tiers above that. Read https://juce.com/legal/juce-8-licence/ before
  sharing or selling.
- If they want to keep going with something bigger, the five-phase path in
  `WORKFLOW.md` is next.
