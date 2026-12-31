# Repository Guidelines

## Project Structure & Module Organization
- `miniacid.ino` is the Arduino entry point for the M5Stack Cardputer build.
- `src/` holds core C++ modules (DSP, UI, audio, storage, etc.).
- `ui/` and `engine/` contain higher-level UI and engine scaffolding that the sketch and desktop builds use.
- `platform_sdl/` contains the SDL2 desktop/WASM build harness and `Makefile`.
- `web/` includes the compiled web bundle (`miniacid.html`, `miniacid.js`, `miniacid.wasm`).
- `fonts/`, holds fonts assets

## Build, Test, and Development Commands
- Arduino (device): open `miniacid.ino` in Arduino IDE and flash to the Cardputer.
- Desktop (SDL): `cd platform_sdl && make` builds the `miniacid` binary.
- Web (WASM): `cd platform_sdl && make wasm` builds to `web/miniacid.html`.
- macOS bundle: `cd platform_sdl && make bundle` packages `miniacid.app`.

## Coding Style & Naming Conventions
- C++17, 2-space indentation, braces on the same line, and early returns when clear.
- Types and classes use `PascalCase`; functions and variables use `camelCase`.
- Constants often use `k` prefixes (e.g., `kDrumKickVoice`).
- Filenames are `snake_case` and match class/module names where practical.

## Testing Guidelines
- Run `make -C platform_sdl test-ui-state` for the native page state test. It uses a temporary scene directory and needs only a C++17 compiler.
- Run `make -C platform_sdl test-pattern-history` to verify two-level undo and independent automation copies.
- For WASM, run `make -C platform_sdl wasm`, serve `web/` over HTTP and try the README listener. Use brackets to change pages, Ctrl+Down on synth patterns and drums to change subpages, and Escape to toggle contextual help. Verify one event per transition.
- After making changes, you can run the compilation step by running `make` in the ./platform_sdl directory. 
- No automated test suite is present; validate changes by running on the Cardputer and/or the SDL/WASM builds.
- If you add tests or tooling, document the commands here and keep examples close to existing usage patterns.

## Commit & Pull Request Guidelines
- Commit messages in history are short, lowercase, and descriptive (e.g., `improvements`, `song page and serialization now supports bank+pattern`).
- Keep commits focused on a single change and avoid bundled refactors without context.
- PRs should include a concise description, reproduction steps, and screenshots or short clips for UI changes.

## Configuration & Assets
- Avoid editing generated web artifacts in `web/` by hand; regenerate via the `make wasm` target.
- When touching assets in `fonts/` or feature notes in `feature_specs/`, keep changes scoped and document format changes.
