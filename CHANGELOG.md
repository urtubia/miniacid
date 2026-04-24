v0.0.8 (unreleased)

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
