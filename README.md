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
