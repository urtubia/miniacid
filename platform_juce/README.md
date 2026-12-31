# experimental

Run the build and packaging commands from the repository root.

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
