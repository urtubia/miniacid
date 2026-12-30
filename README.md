# MiniAcid

MiniAcid is a tiny acid groovebox for the M5Stack Cardputer. It runs two squelchy TB-303 style voices plus a punchy TR-808 inspired drum section on the Cardputer's built-in keyboard and screen, so you can noodle basslines and beats anywhere.

> Go play with it: https://miniacid.mrbook.org

## What it does
- Two independent 303 voices with filter/env controls and optional tempo-synced delay
- 16-step sequencers for both acid lines and drums, with quick randomize actions
- Live mutes for every part (two synths + eight drum lanes)
- Pattern and song arrangement system

## Using it

On the M5Stack Cardputer:

1) Flash `miniacid.ino` to your M5Stack Cardputer ADV (Arduino IDE)
2) Use the keyboard shortcuts below to play, navigate pages, and tweak sounds.  
3) Jam, tweak synths, sequence, randomize, and mute on the fly

On the web:
1) Go to https://miniacid.mrbook.org

For more detailed instructions, see the [Manual](MANUAL.md).

## Building firmware for M5Burner

Run `./platform_arduino/build.sh` from the repository root. The build requires Docker with Linux amd64 support, Bash, curl, tar, unzip, GNU sha256sum and GNU cmp. Allow about 5 GB of free space for the first run. The script checks downloaded archives against `platform_arduino/dependencies.lock` and caches the toolchain locally. Compilation runs offline in a pinned Docker image.

For the Cardputer ADV, select `platform_arduino/output/miniacid-cardputer.bin` in [M5Burner Publish](https://docs.m5stack.com/en/uiflow/m5burner/publish). This is a full 8 MB image starting at `0x0`, including the bootloader, partition table, OTA initialization and app. Flashing it overwrites internal flash, including saved device settings. The adjacent `.sha256` file identifies the build.

## JUCE build (Standalone + VST3)

MiniAcid JUCE lives in `platform_juce/` and expects JUCE as a submodule at `platform_juce/JUCE`.

### One-time setup

If cloning fresh:

```bash
git clone --recursive <repo-url>
```

If already cloned:

```bash
git submodule add https://github.com/juce-framework/JUCE.git platform_juce/JUCE
git submodule update --init --recursive
```

### Configure + build

```bash
cmake -S . -B build_juce
cmake --build build_juce --config Release
```

Notes:
- `platform_juce/CMakeLists.txt` first looks for JUCE in `platform_juce/JUCE`.
- If the submodule is not present, it falls back to `find_package(JUCE CONFIG REQUIRED)`.

## Installer packaging (macOS + Windows)

Version is resolved from `platform_juce/CMakeLists.txt` (`VERSION` in `juce_add_plugin`).

### macOS installer

Build JUCE release artifacts first:

```bash
cmake -S . -B build_juce -DCMAKE_BUILD_TYPE=Release
cmake --build build_juce --config Release
```

Build installer package:

```bash
# Signed build (recommended)
export CODESIGN_IDENTITY="Developer ID Application: <Team>"
export INSTALLER_SIGN_IDENTITY="Developer ID Installer: <Team>"
./packaging/macos/build_installer.sh

# Unsigned local packaging
SKIP_CODESIGN=1 SKIP_INSTALLER_SIGN=1 ./packaging/macos/build_installer.sh
```

Optional notarization:

```bash
# Option 1: keychain profile
export APPLE_NOTARY_KEYCHAIN_PROFILE="<profile>"
./packaging/macos/notarize.sh

# Option 2: Apple ID credentials
export APPLE_ID="<apple-id>"
export APPLE_TEAM_ID="<team-id>"
export APPLE_APP_SPECIFIC_PASSWORD="<app-specific-password>"
./packaging/macos/notarize.sh
```

Output: `dist/macos/MiniAcid-macOS-<version>.pkg`

### Windows installer

Build JUCE release artifacts on Windows first:

```powershell
cmake -S . -B build_juce -DCMAKE_BUILD_TYPE=Release
cmake --build build_juce --config Release
```

Build installer (PowerShell):

```powershell
# Unsigned local packaging
./packaging/windows/build_installer.ps1 -SkipSigning

# Signed packaging (set one of these signing options)
$env:WINDOWS_PFX_FILE = "C:\\path\\codesign.pfx"
$env:WINDOWS_PFX_PASSWORD = "<password>"
# or
$env:WINDOWS_CERT_SHA1 = "<thumbprint>"
./packaging/windows/build_installer.ps1
```

Output: `dist/windows/MiniAcid-Windows-<version>-Setup.exe`

## Observing the active page

`MiniAcidDisplay` implements [IUIStateProvider](src/ui/ui_page_state.h). Use
`currentPageState()` on the UI thread or attach one non-owning listener with
`setUIStateListener(&listener)`. Attachment delivers the current snapshot.
Subsequent callbacks report changes only. Copy the snapshot if you need it
later and detach with `setUIStateListener(nullptr)` before destroying the listener.

The WASM build exposes `window.MiniAcid` when the display is ready. A client
can connect either before or after the player starts.

```js
function connect(api) {
  function render(state) {
    console.log(state.page, state.subPage, state.voiceIndex);
  }
  render(api.getPageState());
  api.addEventListener("pagechange", event => render(event.detail));
}

if (window.MiniAcid) connect(window.MiniAcid);
else window.addEventListener("miniacidready", event => connect(event.detail), { once: true });
```

Each snapshot is frozen. The getter returns the new snapshot before handlers run.
Page names are independent of the order in the navigation bar.

| page | subPage | voiceIndex |
| --- | --- | --- |
| `synth-params` | `none` | 0 (A) or 1 (B) |
| `synth-pattern` | `notes`, `automation` | 0 (A) or 1 (B) |
| `drum-sequencer` | `drum-pattern`, `drum-settings`, `drum-automation` | -1 |
| `song`, `project`, `waveform`, `help` | `none` | -1 |

The booleans `splashVisible` and `helpVisible` describe overlays. Opening
contextual help preserves the underlying page. The standalone `help` page
has its own page identifier.
