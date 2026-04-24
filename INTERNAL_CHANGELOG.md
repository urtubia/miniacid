# Changelog

All notable changes since tag `v0.0.6` are documented here.

## [Unreleased]

### Added
- TB-303 pattern automation pages with lane list + editor UI.
- Drum automation lane editor (currently for drum engine selection).
- Option-based automation with label-stable mapping and discrete editor steps.
- Selectable TB-303 filter types (lp/bp/hp) with pluggable filter DSP.
- Tube distortion toggle for each TB-303 voice.
- Drum engine selection with new 909 and 606 voices alongside 808.
- Drum accent row in the sequencer; accents copy/paste with patterns.
- Pattern rotation shortcuts for 303 patterns (forward/back).
- `src/miniacid_config.h` for automation pool/stride configuration.
- Manual updates covering automation, accents, and pattern rotation.

### Changed
- Centralized input handling in `MiniAcidDisplay`; platform handlers simplified.
- Scene serialization upgraded to persist automation metadata + drum engine state.
- UI component set expanded for option labels/combo boxes/automation indicators.

### Removed
- Bundled `ArduinoJson-v7.4.2.h` header.
- `experiments/Makefile`.

# Changelog - Mouse Events Branch

## Overview
Notable changes since tag `v0.0.5`

This branch introduces comprehensive mouse interaction support, audio recording capabilities, refactored UI architecture with component-based design, and enhanced pattern/song management features. The changes span 42 files with 3,632 insertions and 799 deletions.

## Major Features

### 🖱️ Mouse Input System
- **Event System**: Added complete mouse event handling infrastructure
  - Mouse movement, clicks (down/up), dragging, and scroll events
  - Mouse button types (left, middle, right)
  - Event coordinates and deltas for smooth interaction
  - Modifier key support (ctrl, shift, meta) for mouse events

- **UI Components**: All major UI pages now support mouse interaction
  - TB-303 parameter knobs respond to mouse drag and scroll
  - Drum sequencer grid cells clickable for toggling steps
  - Song page patterns clickable for selection and editing
  - Pattern edit page supports mouse-based step editing

### 🎙️ Audio Recording
- **Cross-Platform Recording Infrastructure**
  - Abstract `IAudioRecorder` interface for platform independence
  - Platform-specific implementations:
    - `CardputerAudioRecorder`: M5Stack Cardputer (SD card WAV files)
    - `DesktopAudioRecorder`: SDL desktop (WAV file recording)
    - `WasmAudioRecorder`: WebAssembly browser environment
  
- **WAV File Format Support**
  - 16-bit PCM audio recording
  - Automatic timestamp-based file naming
  - Real-time sample writing during audio generation
  - Proper WAV header writing with file finalization

- **Application Events**
  - `MINIACID_APP_EVENT_START_RECORDING`
  - `MINIACID_APP_EVENT_STOP_RECORDING`
  - Integration with UI to start/stop recording via keyboard shortcuts

### 🎨 UI Architecture Refactor
- **Component-Based Design**
  - New base classes: `Frame`, `EventHandler`, `Component`, `Container`
  - Hierarchical component system with boundary management
  - Proper event propagation through component tree
  - Reusable UI patterns with `Rect` and `Point` primitives

- **New Reusable Components**
  - `BankSelectionBar`: Visual bank selector with mouse interaction
  - `PatternSelectionBar`: Pattern selection interface component
  - Both components support click-to-select and visual feedback

- **Help Dialog Refactor**
  - Separated help content into `help_dialog_frames.h`
  - Created `HelpDialog` page with frame-based navigation
  - Improved code organization and maintainability

### 🎵 Pattern & Song Management
- **Bank Support**
  - Full bank handling across pattern editing and song mode
  - Pattern references now include bank index
  - Scene serialization updated to support bank+pattern format
  - Bank selector integrated into pattern edit page

- **Pattern Operations**
  - Copy/paste pattern functionality
  - Cut operation support
  - Undo capability for pattern edits
  - Application events for clipboard operations:
    - `MINIACID_APP_EVENT_COPY`
    - `MINIACID_APP_EVENT_PASTE`
    - `MINIACID_APP_EVENT_CUT`
    - `MINIACID_APP_EVENT_UNDO`

- **Song Mode Enhancements**
  - Better song editing interface
  - Toggle song mode via application event
  - Save scene via application event
  - Song page serialization includes bank information
  - Visual improvements for song step display

### 🎛️ Audio Engine Enhancements
- **Distortion Effect**
  - New distortion parameter added to TB-303 voice
  - Adjustable distortion amount with mouse/keyboard
  - Swapped delay and distortion positioning for better signal flow

- **Enhanced Parameter Control**
  - All TB-303 parameters support mouse drag and wheel scroll
  - Smooth parameter value adjustment with mouse
  - Visual feedback during parameter changes

### 🔧 Platform & Build Improvements
- **SDL Platform**
  - Enhanced SDL display with mouse event capture
  - Mouse position and button state tracking
  - Scroll wheel event handling
  - Bundle target for easier distribution

- **WebAssembly Support**
  - Makefile additions for WASM builds
  - Browser-compatible audio recording
  - Mouse event translation for web environment

- **Version Management**
  - Added version and bundle target support
  - Improved build configuration

## Detailed Changes by Component

### Core UI System (`src/ui/ui_core.h/cpp`)
- Added mouse event types and structures
- Implemented `ApplicationEventType` enum for high-level app commands
- Created geometric primitives (`Point`, `Rect`)
- Defined component hierarchy base classes
- Added 287 lines of new infrastructure code

### Page Implementations
- **TB303ParamsPage** (`src/ui/pages/tb303_params_page.*`): 
  - Mouse interaction for all knobs
  - Distortion parameter UI
  - Improved layout and visual feedback
  
- **DrumSequencerPage** (`src/ui/pages/drum_sequencer_page.*`):
  - Clickable grid cells for step toggling
  - Mouse hover effects
  - Refactored grid rendering for component architecture

- **PatternEditPage** (`src/ui/pages/pattern_edit_page.*`):
  - Bank selection bar integration
  - Mouse-based step editing
  - Copy/paste/undo support

- **SongPage** (`src/ui/pages/song_page.*`):
  - Clickable song steps
  - Bank+pattern display
  - Enhanced visual layout
  - 466 lines added (vs 99 deleted)

- **ProjectPage** (`src/ui/pages/project_page.*`):
  - Updated for component architecture
  - Improved rendering

- **WaveformPage** (`src/ui/pages/waveform_page.*`):
  - Component-based refactor
  - Better event handling

### Scene Management (`scenes.h/cpp`)
- Expanded scene data structures for banks
- Enhanced serialization/deserialization
- 397 lines added (vs 146 deleted)
- Better default scene initialization

### DSP Engine (`src/dsp/miniacid_engine.*`)
- Distortion effect implementation
- Recording integration
- Enhanced parameter management
- 161 lines added to engine

### Platform Layer
- **SDL** (`platform_sdl/sdl_main.cpp`, `sdl_display.*`):
  - Mouse event capture and translation
  - Recording file management
  - Improved main loop

- **Arduino** (`miniacid.ino`):
  - Cardputer audio recorder integration
  - Recording controls
  - Updated audio callback

## Testing & Validation

### Desktop (SDL) Build
- Compile: `cd platform_sdl && make`
- Run: `./platform_sdl/miniacid`
- Test recording: Use keyboard shortcut to start/stop
- Test mouse: Click knobs, grid cells, pattern selectors

### WebAssembly Build
- Compile: `cd platform_sdl && make wasm`
- Output: `web/miniacid.html` and supporting files
- Test in browser with mouse interaction

### Hardware (M5Stack Cardputer)
- Build through Arduino IDE or PlatformIO
- Flash to ESP32-S3 device
- Verify recording to SD card
- Test keyboard shortcuts remain functional

## Breaking Changes
- `IPage` interface replaced with component hierarchy
- Event handling signature changed to return bool
- Scene serialization format extended (backward compatible for reading)
- Help dialog structure refactored

## Migration Notes
- Custom pages need to extend `Page` instead of `IPage`
- Implement `handleEvent()` returning bool (true if handled)
- Update component boundaries using `setBoundaries(Rect)`
- Mouse events are optional - keyboard shortcuts still work

## Commits (40 total)
Notable commit sequence:
1. `d1269b3` - Initial mouse events infrastructure
2. `f95a918` - Object model for components/containers
3. `13790e6` - Knobs handle mouse events
4. `716d0da` - Add distortion effect
5. `9cb1ada` - Bank selector on pattern page
6. `d19390e` - Copy paste patterns
7. `816b435` - Drum sequencer responds to mouse clicks
8. `21f0ada` - First pass at bar components
9. `3cddea4` - Better song editing
10. `a43df05` - Toggle song mode and save via app events
11. `fa8bda4` - Recording implementation
12. `92b5cd4` - More recording, fixed cardputer

## Files Changed Summary
- 42 files modified
- 3,632 insertions (+)
- 799 deletions (-)
- New files: 10 (audio recorders, bar components, help dialog pages)
- Major refactors: 8 (all page implementations, ui_core)

## Documentation Updates Needed
- [ ] Update README with mouse interaction guide
- [ ] Document recording feature and file locations
- [ ] Add component architecture guide
- [ ] Update keyboard shortcuts to include application events
- [ ] Document bank selection workflow

## Known Issues / Future Work
- Recording quality/format options
- Mouse cursor visual feedback could be enhanced
- Touch screen support for Cardputer
- Redo functionality (only undo implemented)
- Multi-pattern copy/paste

