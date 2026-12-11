# Web demo (WebAssembly / Emscripten)

This directory builds the plugin's real editor and granular engine as a
standalone WebAssembly application, so the piece can be played in a browser.

The result is a normal Emscripten app (`build/GivingTheGift.html` + `.js` +
`.wasm` + `.data`). The plugin is hosted the same way a standalone wrapper would
host it: a `GivingTheGiftAudioProcessor` is created, driven by an
`AudioDeviceManager` / `AudioProcessorPlayer`, and its real
`AudioProcessorEditor` is shown in a `DocumentWindow` (see `Main.cpp`).

## Why the JUCE 5 Emscripten fork?

Two reference ports were evaluated:

| Project | JUCE version | Browser GUI | Browser audio |
| --- | --- | --- | --- |
| [`Dreamtonics/juce_emscripten`](https://github.com/Dreamtonics/juce_emscripten) | 5.4.7 | **yes** (`juce_emscripten_Windowing.cpp`) | yes (OpenAL) |
| [`anthem-audio/juce-with-wasm-subset`](https://github.com/anthem-audio/juce-with-wasm-subset) | 9.x | no (headless `JUCEApplication` only) | yes (AudioWorklet) |

The anthem fork is modern and has a much nicer audio backend, but it
deliberately ships no `ComponentPeer`/font backend, so the plugin's graphical
editor cannot be displayed. Since this project is entirely interface-driven,
the build uses the Dreamtonics fork. Small compatibility patches are applied to
it for modern Emscripten/Clang (see `patches/`).

## Prerequisites

- [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html)
  with `em++` on `PATH`
- Python 3
- Git (to fetch the JUCE fork on the first build)
- Node.js (only for the tiny local server)

```bash
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh
```

## Build

```bash
cd wasm

# Optional: point at an existing Dreamtonics JUCE checkout
# export JUCE_EMSCRIPTEN_DIR=/path/to/juce_emscripten

./fetch_juce.sh     # clones JUCE 5.4.7 + applies the compatibility patches
make                # uses em++ from the active emsdk
```

`make` writes the app to `wasm/build/`.

To build against a different JUCE checkout, pass `JUCE_DIR`:

```bash
make JUCE_DIR=/path/to/juce_emscripten
```

## Run

The pthread build uses `SharedArrayBuffer`, which requires cross-origin
isolation. `python -m http.server` does **not** send the required headers, so
use the included server:

```bash
node serve.mjs
# or: make serve
```

Then open <http://127.0.0.1:8080>.

> **Audio needs a click.** Browsers block audio until a user gesture. Click
> anywhere in the page/window once; the demo enables audio after that.

## Controls

- Drag on the waveform (outside a box) to create a new grain field.
- Click a box and drag to move it.
- Drag a box's edge/corner to resize it.
- Shift-click a box to delete it.
- Up to 16 boxes, each with its own grain engine.

## What was changed for the web

The desktop build is untouched and still targets JUCE 8. The shared sources are
kept compatible with both JUCE versions through small shims:

- `Source/JuceCompat.h` maps `juce::FontOptions` / `juce::ParameterID` to their
  JUCE 5 equivalents.
- `Source/WaveformDisplay.*` now draws the in-memory waveform directly instead
  of using `juce::AudioThumbnail`, whose `setSource(AudioBuffer*)` overload does
  not exist in JUCE 5 (and which spawns a background thread).
- `wasm/patches/0001-juce-5.4.7-modern-emscripten.patch` fixes one
  `AudioPluginInstance` constructor that no longer compiles with modern Clang.
- `wasm/patches/0002-emscripten-audio-streaming-buffers.patch` fixes the fork's
  OpenAL backend: it reports the correct output channel count and initialises
  its streaming buffers before queueing them (modern Emscripten's OpenAL
  rejects the uninitialised buffers, which otherwise silences the output after
  a few blocks).
- `wasm/compat/` provides the handful of Linux system headers that JUCE 5.4.7
  expects but modern Emscripten no longer ships.
- `wasm/tools/embed_binary.py` replaces `juce_add_binary_data`, embedding the
  same `BinaryData::horns_wav` symbols the plugin uses.

## Limitations

- Audio output only (stereo); no audio input.
- No MIDI input in this demo (the plugin does not require it).
- No native file dialogs; the demo uses the built-in `horns.wav` sample.
- The browser UI is the real JUCE editor, rendered to a `<canvas>` by JUCE's
  Emscripten windowing backend.
- Hosting the build requires COOP/COEP headers (see `serve.mjs`). Any static
  host that sets `Cross-Origin-Opener-Policy: same-origin` and
  `Cross-Origin-Embedder-Policy: require-corp` will work.

## Troubleshooting

- **`em++: command not found`** — activate the SDK first:
  `source /path/to/emsdk/emsdk_env.sh`.
- **Page loads but the app never starts** — check the browser console. The
  pthread build must be served with COOP/COEP; use `node serve.mjs`.
- **Silent audio** — click once inside the page (autoplay policy) and check the
  browser tab is not muted.
