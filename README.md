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

### Flashing a development build from a browser

Run `./platform_arduino/serve.sh` with Docker running. Open
[the local updater](http://127.0.0.1:8080/) in desktop Chrome or Edge.
Connect the Cardputer ADV to the browser computer via USB and follow the page
instructions. Docker serves the files and needs no USB access. Press Ctrl+C
to stop the server.

The updater reads the existing `miniacid-cardputer.bin` and its checksum from
`platform_arduino/output/`. Run `./platform_arduino/build.sh` to build new firmware,
then refresh the page. The displayed build ID is the first 12 characters of the
SHA-256 hash. An old page cannot install a newer build without a refresh.

To serve downloads on a trusted LAN, choose a specific host IPv4 address or
listen on all interfaces. Anyone who can reach the port can download the build.

```sh
./platform_arduino/serve.sh --bind 0.0.0.0 --port 8080
```

Use the server's actual IP address in the browser. [ESP Web Tools](https://esphome.github.io/esp-web-tools/)
requires a secure context for USB access. For remote flashing, keep the default
loopback binding and run `ssh -N -L 8080:127.0.0.1:8080 user@server` on the
browser computer, then open the local updater. Alternatively, use HTTPS with
a certificate trusted by that computer and valid for the server's hostname.

```sh
./platform_arduino/serve.sh --bind 0.0.0.0 --port 8443 --cert cert.pem --key key.pem
```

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
