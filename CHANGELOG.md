# v0.0.9 — Live performance (unreleased)

## Play fills and solos

- Hold **Shift + 3–0** to play drum fills on every sixteenth note. Fills follow the pattern’s accents and respect drum mutes.
- Hold **Alt + 1–0** to solo one or more parts, even if they were muted. Release to restore the previous mix.
- Look for yellow outlines on drums playing fills and cyan outlines on soloed parts. Neither gesture changes the saved pattern or mutes.

## Shortcut change

Randomize 303A, 303B, and drums with **Alt+J**, **Alt+K**, and **Alt+L** respectively. These replace **Alt+I**, **Alt+O**, and **Alt+P**. On Mac, use **Option** for **Alt**.

## Cardputer and sequencer fixes

- Reduced audio crackle on Cardputer by queuing three audio buffers.
- Kept the Cardputer display in landscape orientation at startup.
- Kept the automation cursor within range when switching parameters.
- Saved and restored each 303’s volume with the scene.

## Companion web player

- Edit controls follow the active page and automation view. Touch users can hold several pads for fills and solos. Desktop users can expand the same controls below the display.
- Import or export a single scene, or back up all saved scenes with **Export All**. Import the backup to restore the collection.
- Record the master output with **Record WAV**. Choose **Stop & Download** to save the performance as a WAV file.
- Fixed display scaling in the browser.
- Added a Cardputer ADV firmware installer with USB flashing and a downloadable image.

## For developers

- Added Docker builds for Cardputer firmware and pinned the WebAssembly toolchain.
- Exposed the current page and subpage through a shared interface and browser events.
- Added experimental JUCE support. The planned 0.0.9 release covers Cardputer and the web player.

v0.0.8

## Major Features
- Added TB-303 pattern automation page with lane list + editor UI.
- Added drum automation page with lanes for kit, distortion, compression, transient sustain, reverb mix/decay, and volume.
- Added 909 and 606 drum kits (alongside 808) with per-pattern kit automation.
- Added selectable TB-303 filter types (LP/BP/HP).
- Added tube distortion toggle for each TB-303 voice.

## Minor UI and System Improvements
- Option-based automation lanes now use label-stable mapping with discrete steps.
- Added drum accent row in the sequencer.
- Added pattern rotation shortcuts for 303 patterns (ALT+F / ALT+V).
- Added `src/miniacid_config.h` for automation pool/stride configuration.

## Other Changes
- Scene serialization now includes automation metadata and drum engine state.
- Centralized input handling in `MiniAcidDisplay`.
- Added UI components for option labels, combo boxes, and automation indicators.
- Removed bundled `ArduinoJson-v7.4.2.h` header and `experiments/Makefile`.

v0.0.7

## Major Features
- Added parameter automation for synth voice patterns.

## Minor UI and System Improvements
- [global] Implemented TAB for navigating between UI elements.
- [global] Added a subpage system. Automation pages live in their own subpages. If a page has subpages, ALT + UP/DOWN arrows navigate between them.
- [song page] Loop Mode. Make a row selection and hit CTRL+L to toggle loop mode for that selection. (works when in song mode)

## Audio Engine Improvements
- Selectable filter types for synth voices (low-pass, high-pass, band-pass).
- Accent row for drum patterns.

## Other Changes
- [synth pattern edit page] Chaning a blank note now starts from the last edited note.
- [synth pattern edit page] ALT + D/C to transpose pattern up/down a semitone.
- [synth pattern edit page] ALT + F/V rotate pattern left/right.
