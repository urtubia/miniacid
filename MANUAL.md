# MiniAcid 0.0.9 User Manual

## Table of Contents
1. [Introduction](#introduction)
2. [Getting Started](#getting-started)
3. [Installation](#installation)
4. [Web Controls](#web-controls)
5. [Interface Overview](#interface-overview)
6. [Transport & Playback](#transport--playback)
7. [Live Performance](#mute-controls)
8. [TB-303 Synthesizer](#tb-303-synthesizer)
9. [Pattern Editing](#pattern-editing)
10. [Drum Sequencer](#drum-sequencer)
11. [Song Mode](#song-mode)
12. [Project Management](#project-management)
13. [Recording Audio](#recording-audio)
14. [Keyboard Shortcuts Reference](#keyboard-shortcuts-reference)
15. [Mouse Controls](#mouse-controls)
16. [Tips & Tricks](#tips--tricks)


---

## Introduction

**MiniAcid** is a portable acid groovebox for the M5Stack Cardputer and web. It combines two squelchy TB-303 style bass synthesizers with a punchy TR-808 inspired drum machine, giving you a complete rhythm production tool in your pocket.

### Key Features
- **Two TB-303 voices** with full filter, envelope, and effects controls
- **Eight-voice drum machine** with classic 808 sounds (kick, snare, hats, toms, rim, clap)
- **16-step sequencer** for each voice
- **Pattern banks** with 8 slots per instrument
- **Per-pattern automation** for 303 and drum parameters
- **Multiple drum kits** (808/909/606) with per-pattern automation
- **Song mode** for arranging patterns into complete tracks
- **Live muting** for all voices
- **Audio recording** to WAV files
- **Scene management** with save/load functionality
- **Cross-platform**: runs on M5Stack Cardputer, and web browsers

---

## Getting Started

### Quick Start
1. Power on your M5Stack Cardputer/open MiniAcid in your web browser
2. Press **SPACE** to start playback
3. Use **`[`** and **`]`** to navigate between pages
4. Press **Esc** for contextual help where available. Press it again to close help.
5. Adjust parameters using the keyboard shortcuts
6. Press **SPACE** again to stop (auto-saves to SD card if available)

---

## Installation

### Web

Open the [MiniAcid web player](https://miniacid.mrbook.org/).

### Cardputer

Search for **MiniAcid** in Launcher or M5Burner. For a Cardputer ADV, you can also install the firmware from the web player.

**Back up your device first.** The browser installer writes a full 8 MB image and overwrites internal flash, including device settings.

1. In desktop Chrome or Edge, open **Firmware** in the web player and check the version.
2. Switch the Cardputer ADV off and unplug it. Hold **G0** while connecting it to your computer with a USB-C data cable. Release **G0** when it powers on.
3. Choose **Connect via USB**, select the Cardputer port, and choose **Install MiniAcid**.
4. Wait for installation to finish, then restart the device.

## Web Controls

The **Controls** panel opens automatically on phones. On desktop, click **Controls** below the display to expand it.

- Tap **Play** or **Stop** between the page arrows. The next row switches subviews and stays dimmed on pages with a single view.
- **Edit** follows the current page. Navigate with the left D-pad and edit with the right-hand buttons. Hold arrows or parameter adjustments to repeat.
- On a synth step, **Copy Step** copies the note or rest, slide and accent. Move to another step on either synth and tap **Paste Step**. This leaves the rest of the pattern and automation alone.
- On the pattern row, **Copy Patt** copies the highlighted slot, including automation. Highlight a destination and tap **Paste Patt** to replace it. You can do this without loading either slot. **Load** switches playback to the highlighted slot. Hold **Rand** for 600 ms to randomize the loaded pattern.
- The two synth voices share separate step and pattern clipboards. Drums have their own pattern clipboard. Copy and Paste are disabled on the drum grid and bank row. In Song mode the pattern row is unavailable. Switch to Pattern mode on the Song page to copy entire patterns.
- **Undo** restores up to two edits per instrument, bank and slot. It targets the highlighted slot on the pattern row and the loaded slot elsewhere. Step changes, Paste and Rand each count as an edit. A continuous hold counts once. Copying, moving and loading a different slot leave history intact. Loading or creating a scene clears it.
- Editing automation directly does not add history. Undoing a paste restores the previous automation except for lanes edited since the paste.
- In Automation, use the Focus buttons to move between the bank, patterns, lane list and graph. Choose a lane with ↑ or ↓. In the graph, move the cursor with the D-pad and tap **Toggle node** to add or remove a node.
- In Song, **Arrange** assigns slots 1–8. In **Tools**, tap **Select** and extend a selection with the D-pad. **Copy** or **Cut** ends selection mode. Move to the destination and tap **Paste**. **Undo** restores one cut, paste or clear. **Loop** repeats the selected positions until you turn it off or move without extending the selection.
- In Project, select **Save As** and tap **Edit name** to type a name. **Apply** updates the name. Tap **Select** with the input focused to save.
- Tap **Mute** pads to toggle parts. Dimmed pads are muted. Hold one or more **Fill** pads for drum rolls or **Solo** pads to isolate parts. Fills respect mutes. Solo can temporarily bring back muted parts.
- **Global** changes tempo in steps of one or five BPM. Tap **Tap tempo** on successive beats to set the tempo. Return to **Edit** to continue editing.

---

## Interface Overview

### Screen Layout

The MiniAcid interface consists of several sections:

```
┌─────────────────────────────────────┐
│ TRANSPORT BAR (BPM, Play indicator) │
├─────────────────────────────────────┤
│                                     │
│          PAGE CONTENT               │
│       (varies by active page)       │
│                                     │
├─────────────────────────────────────┤
│    MUTE SECTION (Voice status)      │
└─────────────────────────────────────┘
```

#### Transport Bar
- Shows page title
- Shows current BPM
- Play/stop indicator (blue in Pattern mode, yellow in Song mode)

#### Page Content
- Main content area that changes based on the active page
- Displays parameters, patterns, sequencer grids, or waveforms

#### Mute Section
- Shows mute status for all voices
- Visual indicators: dimmed = muted, bright = active

### Pages

MiniAcid has several pages accessible via `[` and `]` keys:

1. **TB-303 Page (A)** - First bass synth parameters and waveform
2. **Pattern Edit Page (A)** - 303A sequencer editor + automation subpage
3. **TB-303 Page (B)** - Second bass synth parameters and waveform
4. **Pattern Edit Page (B)** - 303B sequencer editor + automation subpage
5. **Drum Sequencer** - Drum pattern editor + settings + automation subpages
6. **Song Mode** - Pattern arrangement and song sequencing
7. **Project Page** - Scene management and settings
8. **Waveform** - View the output waveform. Press **Up** or **Down** to change its color.
9. **Help Page** - Keyboard shortcuts and controls

Use **CTRL/CMD+UP/DOWN** to switch subpages when a page has multiple views (303 pattern automation and drum settings/automation).

---

## Transport & Playback

### Starting and Stopping

**Play/Stop**: Press **SPACE** 
- Starts playback from the current position
- Stopping automatically saves the scene 
  - Cardputer: It saves to SD card (if available)
  - Web: Saves to browser local storage

### Tempo Control

**Adjust BPM**:
- **`K`** - Decrease BPM by 5
- **`L`** - Increase BPM by 5
- Range: typically 60-200 BPM

### Playback Modes

MiniAcid has two playback modes:

1. **Pattern Mode** (default, blue indicator)
   - Plays the currently selected pattern for each instrument
   - Each voice loops its active pattern independently

2. **Song Mode** (yellow indicator)
   - Plays the song arrangement from the Song page
   - Patterns change automatically according to song positions

You can toggle between modes using Ctrl/Cmd + `P` or by pressing `M` on the Song page.

---

## TB-303 Synthesizer

### Overview

MiniAcid features two independent TB-303 style bass synthesizers (303A and 303B). Each has its own parameter page and pattern editor.

### Parameters

Each 303 voice has the following controls:

#### Filter Section
- **Cutoff** - Filter cutoff frequency (controls brightness)
  - **`A`** - Increase cutoff
  - **`Z`** - Decrease cutoff

- **Resonance** - Filter resonance (controls emphasis/squelch)
  - **`S`** - Increase resonance
  - **`X`** - Decrease resonance

- **Filter Type** - LP/BP/HP filter models
  - Focus **FLT** with **LEFT/RIGHT**, then use **UP/DOWN** to change

#### Envelope Section
- **Env Amount** - Envelope modulation depth
  - **`D`** - Increase envelope amount
  - **`C`** - Decrease envelope amount

- **Decay** - Envelope decay time
  - **`F`** - Increase decay
  - **`V`** - Decrease decay

#### Oscillator
- **Waveform** - Oscillator waveform type
  - Options: Saw, Square, Pulse (various widths)
  - **`T`** / **`G`** cycles waveform (or focus **OSC** and use **UP/DOWN**)

#### Effects
- **Delay** - Tempo-synced delay effect
  - **`M`** - Toggle delay on/off

- **Tube Distortion** - Saturation/overdrive effect
  - **`N`** - Toggle distortion on/off

### Mouse Control (Desktop/Web)

On the 303 parameter pages, you can use the mouse to adjust knobs:
- **Click and drag** on a knob to adjust value
- **Scroll wheel** over a knob for fine adjustment

---

## Pattern Editing

### Overview

Each 303 voice has a dedicated pattern editor page with:
- Two rows of 8 steps (16 steps total)
- Note display for each step
- Slide and accent indicators
- Pattern bank selector (8 pattern slots)

### Navigation

**Move Between Steps**:
- **Arrow keys** or **Cardputer arrow cluster** (`; , . /`)
- Selected step highlighted with a border

**Move Between Rows**:
- **UP/DOWN arrows**

**Pattern Selection**:
- When cursor is on the patterns row, **`Q` through `I`** - Select pattern slots 1-8
- **ENTER** - Load the highlighted pattern (when on pattern row)

### Editing Steps

When a step is focused:

**Note Editing**:
- **`A`** - Increase note by one semitone
- **`Z`** - Decrease note by one semitone
- Range: C1 to B4 (4 octaves, including sharps)

**Octave Change**:
- **`S`** or **ALT+UP** - Increase octave
- **`X`** or **ALT+DOWN** - Decrease octave

**Modifiers**:
- **`Q`** - Toggle slide (glide to next note)
- **`W`** - Toggle accent (emphasis/louder)

**Clear Step**:
- **BACKSPACE** - Clear the step (no note plays)

### Visual Indicators

- **Note box** - Large square showing note value (e.g., "C#2")
- **Slide indicator** - Small colored box above note (green)
- **Accent indicator** - Small colored box above note (yellow)
- **Current step** - Border around the selected step

### Pattern Banks

Each 303 voice has 8 pattern slots:
- Switch between slots using **`Q`-`I`** keys
- Each slot stores a complete 16-step pattern
- Active pattern number shown at top of page
- Bank selection bar shows all 8 slots

### Pattern Operations

**Copy/Paste**:
- **CTRL+C** or **CMD+C** copies, and **CTRL+V** or **CMD+V** pastes. In the web player these shortcuts follow the same focus rules as the touch buttons. On other builds they act on the current pattern.
- In the web player, use the **Undo** button for pattern edits. Keyboard undo applies to Song.

**Transpose**:
- **ALT+D** - Transpose pattern up one semitone
- **ALT+C** - Transpose pattern down one semitone

**Rotate**:
- **ALT+F** - Rotate pattern forward by one step
- **ALT+V** - Rotate pattern backward by one step

### Pattern Automation (303)

Each 303 pattern has an automation subpage for parameter lanes (cutoff, resonance, envelope, oscillator, filter type, volume).

**Open the Automation Subpage**:
- **CTRL/CMD+UP** or **CTRL/CMD+DOWN** - Switch between pattern notes and automation
- Click the up/down indicator in the title bar (desktop/web)

**Select a Lane**:
- **TAB** / **SHIFT+TAB** - Move focus between the pattern bar, lane list, and lane editor
- **UP/DOWN** (when the lane list is focused) - Choose a parameter lane
- **ENTER** (on a lane label) - Enable/disable that lane

**Edit the Lane**:
- **Arrow keys** - Move the cursor
- **ENTER** - Add/remove a node at the cursor
- **BACKSPACE** - Delete the node at the cursor
- **ALT+LEFT/ALT+RIGHT** - Jump between existing nodes

**Indicators**:
- A small yellow square next to a parameter means that lane has automation
  - Filled = enabled, outline = disabled
- Lanes hold the last node value to the end of the pattern
- Copy and paste include automation data for the pattern
- Option-based lanes (oscillator, filter type) use discrete steps per option

### Mouse Control (Desktop/Web)

- **Click on a step** to select it
- **Click on pattern slots** in the bank selector to switch patterns
- Drag across pattern selector for quick switching

---

## Drum Sequencer

### Overview

The drum sequencer features 8 drum voices arranged in a grid:
- 16 steps per voice
- 8 pattern slots
- Individual voice muting

### Drum Voices

1. **Kick** (3) - Bass drum
2. **Snare** (4) - Snare drum
3. **Closed Hat** (5) - Closed hi-hat
4. **Open Hat** (6) - Open hi-hat
5. **Mid Tom** (7) - Mid tom
6. **High Tom** (8) - High tom
7. **Rim** (9) - Rim shot
8. **Clap** (0) - Hand clap

*(Numbers in parentheses are mute keys)*

### Drum Kits

MiniAcid ships with three drum kits inspired by different classic drum machines:
- **808** (default)
- **909**
- **606**

### Navigation

**Move in Grid**:
- **Arrow keys** or **Cardputer arrows**
- Highlight moves across steps and voices

**Pattern Selection**:
- **`Q` through `I`** - Select drum pattern slots 1-8
- Pattern row at top shows available patterns

### Editing

**Toggle Hit**:
- **ENTER** - Toggle drum hit on/off at current step
- Active hits shown as filled squares

**Toggle Accent**:
- **W** - Toggle accent on/off at current step
- Accents shown as a thin bar above each step (affects all drum voices on that step)

**Load Pattern**:
- Navigate to pattern row (top of grid)
- Press **ENTER** to load selected pattern

### Drum Settings (subpage)

Switch to the **Drum Settings** subpage with **CTRL/CMD+UP/DOWN**.

- **KIT** - Select 808/909/606 (focus the KIT label, then use **UP/DOWN**)
- **Distortion** - A/Z
- **Compression** - S/X
- **Transient Sustain** - D/C
- **Reverb Mix** - F/V
- **Reverb Decay** - G/B

Automation indicators appear next to parameters that have automation lanes.

### Drum Automation (subpage)

Switch to the **Drum Automation** subpage with **CTRL/CMD+UP/DOWN**.

Drum automation is per-pattern and includes these lanes:
- **KIT** (drum engine)
- **DIST** (distortion)
- **COMP** (compression)
- **SUS** (transient sustain)
- **RVB** (reverb mix)
- **RDEC** (reverb decay)
- **VOL** (drum volume)

Use the same lane editor controls as the 303 automation page (see below). Option-based lanes (KIT) use discrete steps per option.

### Mouse Control (Desktop/Web)

- **Click on grid cells** to toggle drum hits
- **Click on accent lane** to toggle accents
- **Click pattern slots** to switch patterns
- Visual feedback on hover

---

## Song Mode

### Overview

Song Mode allows you to arrange patterns into complete songs by creating a sequence of song positions. Each position defines which patterns play for all three tracks (303A, 303B, Drums).

### Accessing Song Mode

- Navigate to the **Song Page** using `[` and `]` keys
- The page shows a grid of song positions, reminiscent of a tracker interface

### Song Structure

**Tracks** (columns):
- **303A** - First bass synthesizer
- **303B** - Second bass synthesizer  
- **Drums** - Drum machine

**Positions** (rows):
- Song positions 1-128
- Each position can have different pattern assignments
- Length: 1 to 128 positions

### Navigation

**Move Selection**:
- **Arrow keys** - Navigate between cells
- **UP/DOWN** - Move between positions (rows)
- **LEFT/RIGHT** - Move between tracks (columns) or focus mode toggle

**Vertical Scrolling**:
- Grid scrolls automatically during playback
- Selected cell is always visible

### Editing Pattern Assignments

**Assign Pattern to Cell**:
- Select a cell (track × position)
- Using **ALT + ARROW UP/ARROW DOWN**, change the assigned pattern to that cell
- Pattern bank+number appears in cell

**Clear Assignment**:
- **BACKSPACE** - Clear pattern from selected cell
- Track will be silent at that position

**Change Bank** (if supported):
- **ALT+UP** - Next bank
- **ALT+DOWN** - Previous bank

### Playback Control

**Mode Toggle**:
- **`M`** or **ENTER (on mode indicator)** - Toggle between Song Mode and Pattern Mode

**Pattern Mode** (blue indicator):
- Plays currently selected patterns continuously
- Pattern selection on 303/drum pages determines what plays

**Song Mode** (yellow indicator):
- Plays song arrangement sequentially
- Pattern changes according to song grid
- Playhead indicator shows current position

**Playhead Navigation** (during playback):
- **ALT+UP** - Jump to next position
- **ALT+DOWN** - Jump to previous position

### Song Length

- Default: 1 position
- Automatically extends when you edit positions beyond current length
- Maximum: 128 positions

### Integration with Other Pages

When **Song Mode is active**:
- Transport bar shows **yellow** indicator
- 303 and drum pages display the pattern currently playing at the current song position
- Pattern editors still work normally for editing individual patterns

---

## Project Management

### Scenes

On the Project page, choose **Load** to open a saved scene, **Save As** to save a copy under a new name, or **New** to start a scene.

A **Scene** contains your complete project state:
- All pattern banks (303A, 303B, Drums)
- Synth settings, including a separate volume for each 303
- Song arrangement
- Mute states

### Saving

**Auto-Save**:
- Scene automatically saves when you **stop playback** (press SPACE)
- Requires SD card on Cardputer

**Manual Save**:
- **CTRL+S** or **CMD+S** - Save scene immediately

### Loading

- On startup, MiniAcid loads the last saved scene from SD card
- If no scene exists, loads default patterns

### File Locations

**Cardputer**:
- Saves to SD card root. For example: `/miniacid_scene.json`

**Web Browser**:
- Uses browser local storage
- Persists between sessions

### Back up and restore web scenes

Stop playback to save your edits, then open **Scene files** in the web player.

- **Export Scene** downloads the current saved scene as a JSON file.
- **Export All** downloads all saved scenes in this browser as `miniacid-backup.json`.
- **Import Scene** accepts either file. Confirming reloads the player and opens the imported scene or the backup’s active scene. Existing saves are kept. Unsaved edits are lost.

---

## Recording Audio

### Overview

MiniAcid can record your sessions to WAV audio files. Recording captures the master output including all voices, live changes and effects.

### Starting Recording

Start playback with **Space**. On Cardputer, insert an SD card before starting MiniAcid and press **Ctrl+J** to begin recording. In the web player, click **Record WAV** or press **Ctrl+J** or **Cmd+J**. The button turns red while recording. If your browser reserves the shortcut, use the button.

**What Happens**:
- Recording indicator appears (red square) in the transport bar
- Audio begins writing to WAV file
- All generated audio is captured in real-time

### Stopping Recording

Press **Ctrl+J** again on Cardputer. In the web player, click **Stop & Download** or press **Ctrl+J** or **Cmd+J** again. **Space** stops playback but leaves recording active.

### Recording Format

- **Sample Rate**: 22050 Hz (22.05 kHz)
- **Bit Depth**: 16-bit PCM
- **Channels**: Mono
- **Format**: WAV (uncompressed)

### File Locations

**Cardputer**:
- Recordings go to the SD card root. The filename uses elapsed milliseconds since boot in hexadecimal, for example `/miniacid_0001a2b3.wav`.

**Web Browser**:
- Automatically downloads when recording stops
- Filename: `miniacid_YYYYMMDD_HHMMSS.wav`

### Tips for Recording

- **Start playback first**, then start recording for a clean start
- **Let patterns loop** at least once for complete bars
- **Stop recording cleanly** using the keyboard shortcut
- **Check SD card space** on Cardputer before long recordings
- Typical file size: ~1.3 MB per minute of audio

---

## Keyboard Shortcuts Reference

### Global Controls

| Key | Action |
|-----|--------|
| **SPACE** | Play/Stop (auto-saves on stop) |
| **K** | Decrease BPM (-5) |
| **L** | Increase BPM (+5) |
| **`[`** | Previous page |
| **`]`** | Next page |
| **ENTER** | Dismiss splash / Confirm action |
| **ESC** | Open page help |
| **`-` `=`** | Decrease/Increase main volume |
| **TAB** | Move focus to next panel/control |
| **SHIFT+TAB** | Move focus to previous panel/control |
| **CTRL/CMD+UP** | Switch subpage up (when available) |
| **CTRL/CMD+DOWN** | Switch subpage down (when available) |

### Pattern Randomization

On Mac, use **Option** in place of **Alt**.

| Pattern | Shortcut |
|---------|----------|
| 303A | **Alt+J** |
| 303B | **Alt+K** |
| Drums | **Alt+L** |

These replace **Alt+I**, **Alt+O**, and **Alt+P** from 0.0.8. To record audio, use **Ctrl+J** or **Cmd+J**.

### Mute Controls

Try a snare fill by holding **Shift+4** for the last four steps of a bar. Release **4** on the downbeat.

Tap a number to toggle its mute. For live performance, hold the modifier first, then hold one or more numbers.

- **Shift + 3–0** plays the selected drums on every sixteenth note during playback. The yellow outline marks a fill. Fills follow the programmed accents and respect drum mutes.
- **Alt + 1–0** solos the selected parts, including muted ones. The cyan outline marks each solo. Alt takes priority if you hold both modifiers.

Release the numbers or the modifier to return to the programmed beat and previous mix. Neither gesture edits the pattern or saved mutes.

| Key | Voice |
|-----|-------|
| **1** | 303A synthesizer |
| **2** | 303B synthesizer |
| **3** | Kick drum |
| **4** | Snare drum |
| **5** | Closed hat |
| **6** | Open hat |
| **7** | Mid tom |
| **8** | High tom |
| **9** | Rim shot |
| **0** | Clap |

### TB-303 Parameters (on 303 pages)

| Key | Parameter | Change |
|-----|-----------|--------|
| **A** | Cutoff | Increase |
| **Z** | Cutoff | Decrease |
| **S** | Resonance | Increase |
| **X** | Resonance | Decrease |
| **D** | Env Amount | Increase |
| **C** | Env Amount | Decrease |
| **F** | Decay | Increase |
| **V** | Decay | Decrease |
| **T** | Oscillator | Next waveform |
| **G** | Oscillator | Previous waveform |
| **M** | Delay | Toggle on/off |
| **N** | Distortion | Toggle on/off |
| **LEFT/RIGHT** | Focus control | OSC / FLT / DST / DLY |
| **UP/DOWN** | Adjust focused control | OSC / FLT / DST / DLY |

### Pattern Editing (303 & Drum pages)

| Key | Action |
|-----|--------|
| **Arrow Keys** | Navigate steps/cells |
| **Q**-**I** | Select pattern slots 1-8 (when on patterns row)|
| **ENTER** | Load pattern / Toggle hit |
| **BACKSPACE** | Clear step |
| **ALT+F** | Rotate 303 pattern forward |
| **ALT+V** | Rotate 303 pattern backward |

### 303 Step Editing (when step focused)

| Key | Action |
|-----|--------|
| **Q** | Toggle slide |
| **W** | Toggle accent |
| **A** | Note +1 semitone |
| **Z** | Note -1 semitone |
| **S** | Octave up |
| **X** | Octave down |

### Drum Step Editing (when grid focused)

| Key | Action |
|-----|--------|
| **W** | Toggle accent |

### Automation Editing (303 & drum automation pages)

| Key | Action |
|-----|--------|
| **Tab** / **Shift+Tab** | Move focus forward or backward between the bank, pattern, lane list, and graph |
| **Arrow Keys** | Move automation cursor |
| **ENTER** | Add/remove automation node |
| **BACKSPACE** | Delete automation node |
| **ALT+LEFT/ALT+RIGHT** | Jump between nodes |

### Drum Settings (Drum Sequencer subpage)

| Key | Action |
|-----|--------|
| **A/Z** | Distortion up/down |
| **S/X** | Compression up/down |
| **D/C** | Transient sustain up/down |
| **F/V** | Reverb mix up/down |
| **G/B** | Reverb decay up/down |
| **UP/DOWN** | Change kit (when KIT is focused) |

### Song Mode (on Song page)

| Key | Action |
|-----|--------|
| **Arrow Keys** | Navigate song grid |
| **BACKSPACE** | Clear cell |
| **M** | Toggle Song/Pattern mode |
| **ENTER** | Toggle mode (on mode row) |
| **ALT+UP** | Increase bank / Next position (playing) |
| **ALT+DOWN** | Decrease bank / Prev position (playing) |

### Application Events (Ctrl/Cmd modifiers)

| Key | Action |
|-----|--------|
| **CTRL/CMD+C** | Copy pattern |
| **CTRL/CMD+V** | Paste pattern |
| **CTRL/CMD+X** | Cut Song selection or cell |
| **CTRL/CMD+Z** | Undo one Song cut, paste or clear |
| **CTRL/CMD+S** | Save scene |
| **CTRL/CMD+J** | Start/Stop recording |

---

## Mouse Controls

*Available in Desktop/Web versions*

### TB-303 Parameter Pages

**Knob Interaction**:
- **Click and drag** - Adjust parameter value
  - Drag up to increase, down to decrease
  - Smooth, continuous control
- **Mouse wheel** - Fine adjustment
  - Scroll up to increase, down to decrease
  - Precise value changes
- **Visual feedback** - Knob updates in real-time

### Pattern Editors (303 & Drums)

**Step Selection**:
- **Click on step** - Select that step for editing
- **Visual highlight** - Shows selected step

**Pattern Bank**:
- **Click on pattern slot** - Switch to that pattern
- **Active pattern** - Highlighted in bank selector

### Pattern Automation (303)

- **Click in the automation lane editor** - Add/remove nodes
- **Click the yellow square** next to a lane label to enable/disable automation

### Drum Automation

- **Click in the automation lane editor** - Add/remove nodes
- **Click the yellow square** next to a lane label to enable/disable automation

### Drum Sequencer

**Grid Editing**:
- **Click on cell** - Toggle drum hit on/off
- **Click and drag** - Paint multiple hits (if supported)
- **Hover effect** - Visual feedback before clicking

### Song Page

**Cell Selection**:
- **Click on cell** - Select position/track
- **Visual highlight** - Shows selected cell

**Pattern Assignment**:
- Use keyboard after clicking cell to assign patterns

### Components

**Bank Selection Bar**:
- **Click on bank** - Switch to that bank
- Visual indicator shows active bank

**Pattern Selection Bar**:
- **Click on pattern** - Load that pattern
- Active pattern highlighted

---

## Tips & Tricks

### Creating Acid Basslines

1. **Start simple** - Use 4-8 notes, not all 16 steps
2. **Use slides** - The "acid" sound comes from sliding between notes
3. **Add accents** - Emphasize certain beats (1 and 3, or syncopated)
4. **Cutoff and resonance** - High resonance + moving cutoff = squelch
5. **Envelope modulation** - Moderate env amount (200-600) sounds natural
6. **Randomize and edit** - Use the [randomization shortcut](#pattern-randomization) for 303A or 303B, then refine the pattern

### Drum Programming

1. **Four-on-floor** - Kick on every beat (steps 1, 5, 9, 13)
2. **Snare backbeat** - Snare on 2 and 4 (steps 5, 13)
3. **Hat patterns** - Closed hat every other step for energy
4. **Open hats** - Use sparingly for emphasis and release
5. **Randomize for variety** - Use the [drum randomization shortcut](#pattern-randomization), then edit to taste

### Performance Techniques

1. **Live muting** - Use number keys to drop voices in/out
2. **Parameter tweaking** - Adjust filter cutoff while playing
3. **Pattern switching** - Change patterns on-the-fly (switches at next loop)
4. **BPM changes** - Gradually increase tempo for energy
5. **Effects** - Toggle delay/distortion for texture changes

---

**Happy acid jamming!** 🎵🎛️🔊
