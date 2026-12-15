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
the plugin should do, the plan, the codes you chose, and anything the person
told you about how they like to work (for example "save checkpoints in Git").
Read it at the start of every session so you can pick up where you left off.

## Step 1: Check the computer and install only what is missing

Find out whether this is a Mac or Windows. Check first, and only offer to
install what is actually missing.

### Mac

You need two things. Full Xcode is **not** needed: VST3 and AU plugins both
build with Apple's Command Line Tools alone (tested on macOS 15 with only the
Command Line Tools: both formats built, and the AU passed Apple's `auval`
check).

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
     (this exact version was tested with this repo):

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

The Windows steps below follow Microsoft's and JUCE's documented setup but
have not yet been tried by a student on a real Windows machine. Watch for
surprises and tell the person plainly if something differs.

You need one thing: **Visual Studio Build Tools** with the **Desktop
development with C++** workload. It contains Microsoft's C++ tools and
CMake. It needs about 6 to 8 GB of disk space and can take 20 to 40 minutes.
Windows will ask for permission to install it.

Commands below are for PowerShell.

- Check whether it is already there:

  ```powershell
  & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  ```

  If that prints a folder, look for CMake inside it at
  `<that folder>\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`.
  A full Visual Studio (Community, Professional) with the C++ workload works
  too. If `cmake --version` already works on its own, that is fine as well.

- Install, if missing (Windows shows a permission prompt; ask them to allow it):

  ```powershell
  winget install --id Microsoft.VisualStudio.2022.BuildTools --exact --override "--passive --wait --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.CMake.Project --includeRecommended"
  ```

  If `winget` is missing, send them to
  https://visualstudio.microsoft.com/downloads/ (under "Tools for Visual
  Studio", "Build Tools for Visual Studio"), and tell them to tick
  **Desktop development with C++** in the installer.

- Call CMake by its full path from then on (`cmake.exe` and `ctest.exe` in the
  folder above). It is not added to the normal command path.
- Keep this project folder near the top of the drive (for example
  `C:\Plugins\vst-plugin-builder`). Very deep folders can hit Windows' path
  length limit during the build.

## Step 2: Make their own plugin folder

1. Ask whether they want an **effect** (changes the sound of a track) or an
   **instrument** (plays notes from a keyboard or MIDI clip).
   - Effect: start from `plugins/StarterEffect` (tape-style saturation with
     Drive, Tone and Mix).
   - Instrument: start from `plugins/StarterSynth` (8-voice synth with
     waveform, filter cutoff and resonance, attack, release, volume).
2. Ask what to call it. Make a folder name from it: letters and numbers only,
   starting with a capital letter, no spaces ("Fuzz Cloud" becomes
   `FuzzCloud`). Pick another if `plugins/<FolderName>` already exists.
3. Copy the starter folder to `plugins/<FolderName>`. Do not copy its `build`
   folder if there is one.
4. Open `plugins/<FolderName>/CMakeLists.txt`. The block at the top marked
   "YOUR PLUGIN'S IDENTITY" is the only place to change. Set:
   - `project(<FolderName> VERSION 0.1.0)`: must match the folder name
     exactly.
   - `COMPANY_NAME`: their name or artist name.
   - `PRODUCT_NAME`: the name they want to see in their DAW (spaces are fine).
   - `BUNDLE_ID`: `com.<company in lowercase, letters only>.<foldername in lowercase>`.
   - `PLUGIN_MANUFACTURER_CODE` and `PLUGIN_CODE`: see below.
   You do not need to rename the C++ classes inside `Source/`.
5. Choose the two 4-character codes **randomly** so two students' plugins
   never clash in a DAW. Each is one capital letter followed by three
   lowercase letters (JUCE's documented rule for AU and GarageBand
   compatibility). Generate the letters with the computer, not by inventing
   them:
   - Mac: `echo $(LC_ALL=C tr -dc A-Z </dev/urandom | head -c1)$(LC_ALL=C tr -dc a-z </dev/urandom | head -c3)`
   - Windows (PowerShell): `"$([char](Get-Random -Min 65 -Max 91))$(-join (1..3 | % { [char](Get-Random -Min 97 -Max 123) }))"`

   Make one manufacturer code per person and reuse it for all their
   plugins. Make a new plugin code for each plugin. Never use `Ycmp`, `Excm`
   or `Manu`, and never use a code from another plugin in this folder. Write
   both codes in their `NOTES.md`.
6. Create `plugins/<FolderName>/NOTES.md` with the name, the codes and the
   date.

## Step 3: Build it and hear the starter first

Before changing anything, build the copy and get it into their DAW. This
proves the tools work, and they hear the starting point.

The first build takes several minutes. If this copy of the project has no
JUCE folder (a "Download ZIP" copy does not), the first build also downloads
JUCE once, about 23 MB. Tell them both things before you start.

```bash
cd plugins/<FolderName>
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Use the full paths to `cmake` and `ctest` from Step 1 if needed. On Windows,
use the same commands with `cmake.exe` and `ctest.exe` and backslashes.

The tests check that the sound code works, that the output can never go above
-1 dBFS, and that saved settings load back. All of them must pass before you
tell the person anything is ready.

### Install

- **Mac:** done automatically by the build. The plugin is copied to
  `~/Library/Audio/Plug-Ins/VST3/` and `~/Library/Audio/Plug-Ins/Components/`
  (the AU, for Logic and GarageBand). No password needed.
- **Windows:** the build does not install, because the VST3 folder needs
  administrator permission. The plugin is a folder ending in `.vst3` at
  `plugins\<FolderName>\build\<FolderName>_artefacts\Release\VST3\`. Open
  that folder and `C:\Program Files\Common Files\VST3` in File Explorer for
  them (`explorer.exe "<path>"`), and ask them to drag the `.vst3` folder
  into the VST3 folder. Windows will ask for permission; they click
  **Continue**. After later rebuilds, they replace the old copy the same way.

### Before they load it: turn the volume down

Every time, before the first load of a new or changed plugin, tell them:
"Turn your speakers or headphones down first, then bring the level up
slowly." The safety stage stops the plugin from ever going above -1 dBFS,
but -1 dBFS is still very loud.

### Find it in the DAW

Plugins are loaded when the DAW starts. **After every rebuild, they must
quit and reopen the DAW** to hear the change (removing and re-adding the
plugin is not enough in most DAWs).

- **Ableton Live:** open Settings (called Preferences in older versions),
  go to the Plug-Ins tab, turn on "Use VST3 Plug-In System Folders" (on a
  Mac you can also turn on Audio Units there), then click **Rescan**. Holding Option
  (Mac) or Alt (Windows) while clicking Rescan forces a full rescan. The
  plugin appears in the browser under Plug-Ins, in a folder named after
  their company name.
- **Logic Pro or GarageBand (Mac, AU):** these scan Audio Units when they
  start. In Logic, if it is missing, open Logic Pro > Settings > Plug-in
  Manager and use "Reset & Rescan Selection".
- **Other DAWs:** look in the DAW's plugin settings for a rescan button and
  make sure the standard VST3 folder is included.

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
2. Build and run the tests (Step 3).
3. On Windows, ask them to copy the new `.vst3` over the old one.
4. Tell them what to listen for, and to restart the DAW.
5. Ask how it sounds. Adjust, or move to the next item.

Rules for you while changing code:

- The sound code lives in `Source/dsp/`. Knobs are in
  `createParameterLayout()` in `Source/PluginProcessor.cpp`; the window is
  `Source/PluginEditor.cpp`; colours are at the top of `Source/StarterLook.h`.
- Do not guess JUCE functions. Check the real signature in the JUCE header
  files on disk, which match the JUCE version this project builds with:
  `JUCE/modules/` if that folder has files in it, otherwise
  `build/juce-<version>/modules/` at the top of the project after the first
  build.
- `processBlock` must stay real-time safe: no memory allocation, no locks, no
  file or network access.
- Keep `OutputSafety::process` as the very last step in `processBlock`, and
  do not edit `shared/OutputSafety.h`.
- Once they have used the plugin in a project, do not rename a knob's ID
  (the first text in `juce::ParameterID { "drive", 1 }`); saved projects use
  it.
- When you add new sound code, add a test for it in `tests/DspTests.cpp`.
  Never weaken or delete a test to make it pass.
- If the same error survives three fix attempts, stop. Undo the last change,
  explain in one sentence, and suggest a simpler way to get the sound.

## When something goes wrong

| What happens | What to do |
|---|---|
| A build tool is "not found" | Go back to Step 1 for that tool. |
| The JUCE download fails | Check the internet connection and try again. If it keeps failing, delete the `build/juce-<version>` folder at the top of the project and retry. |
| The build fails after a change | Read the first error, fix it, rebuild. Three failed attempts on the same error: undo the change (see above). |
| A test fails | The change broke something. Fix the code, not the test. |
| The plugin is not in the DAW | Check the plugin file exists in the right folder (Step 3), rescan, restart the DAW. On a Mac, `auval -a` lists the Audio Units the system can see. Check its codes are not the same as another plugin's. |
| The DAW still plays the old version | Quit and reopen the DAW. |
| It goes silent | The safety stage replaced broken values (NaN) with silence. There is a maths bug in the sound code; the tests at extreme settings usually find it. |
| It sounds harshly clipped | The safety ceiling is catching a signal that is too loud. Lower the gain in the sound code, not the safety stage. |
| Windows says "access denied" when copying | They need to approve the permission prompt. |
| Windows build errors mention a path that is too long | Move the project folder to something short like `C:\Plugins\`. |
| Mac says a plugin "is damaged" or "can't be opened" | That happens to plugins downloaded from the internet (see the GitHub section below), not ones built on this computer. |

## Saving checkpoints

Only use Git if they ask for it, or their `NOTES.md` says to. Otherwise,
offer a simple backup: copy their plugin folder (without `build`) to
`backups/<FolderName>-<date>/` at the top of the project. Do not put backups
inside `plugins/`.

If they want Git checkpoints: on a Mac, Git comes with the Command Line
Tools. On Windows, Git is a separate install (Git for Windows, a few hundred
MB); explain and ask first. If the folder has no `.git` folder yet, start one
with `git init`. Save a checkpoint after each change that works, with a short
plain message ("Added a Tone knob"). Never push, publish or share anything
unless they ask.

## If they can't install the developer tools: build on GitHub instead

Some computers can't take the developer tools (no admin rights, no space, a
school laptop). GitHub can build the plugin on its own computers for free.
This needs a free GitHub account, which they must create themselves. This
path works but is slow: every change means uploading files and waiting about
15 to 30 minutes.

1. Signed in to GitHub, they open
   https://github.com/futureproofmusicschool/vst-plugin-builder and click
   **Fork**, then **Create fork**. This makes their own copy.
2. In their copy, they click the **Actions** tab and the green button that
   enables workflows.
3. You prepare their plugin folder for upload: copy `plugins/<FolderName>`
   without its `build` folder to their Desktop.
4. In their copy on GitHub, they open the `plugins` folder, click
   **Add file** then **Upload files**, drag in that folder from the Desktop,
   and click **Commit changes**.
5. In the **Actions** tab, they choose **Build Plugin Installers**, click
   **Run workflow**, type the folder name (for example `FuzzCloud`) and click
   the green **Run workflow** button.
6. When the run has a green tick, they scroll to **Artifacts** at the bottom
   of the run page and download the Mac or Windows installer. It arrives as
   a `.zip` file; opening the zip gives the installer (`.pkg` on Mac, `.exe`
   on Windows). The Mac installer works on both Apple Silicon and Intel
   Macs.
7. Installing:
   - **Mac:** the installer is not signed by a registered Apple developer, so
     macOS blocks it at first. After the warning, open System Settings >
     Privacy & Security, scroll down and click **Open Anyway** next to the
     installer's name. The installer asks for their Mac password because it
     installs for all users.
   - **Windows:** if "Windows protected your PC" appears, click **More info**
     then **Run anyway**.
8. For each change, upload the changed files the same way (GitHub replaces
   files with the same name) and run the workflow again.

The workflow builds the plugin, runs its tests and pluginval, then makes the
installers. If any of those fail, there is no installer: open the failed step
on the run page and read the error, the same as a local build error.

## When the plugin is done

Congratulate them, and remind them of two things:

- To share the plugin with other people, read JUCE's licence first. JUCE
  can be used under the AGPLv3 open-source licence, which has conditions
  when you share what you build (in short, you share your plugin's source
  code under the same licence), or under JUCE's own licence, which has
  several tiers. Read https://juce.com/legal/juce-8-licence/ before sharing
  or selling.
- If they want to keep going with something bigger, the five-phase path in
  `WORKFLOW.md` is next.
