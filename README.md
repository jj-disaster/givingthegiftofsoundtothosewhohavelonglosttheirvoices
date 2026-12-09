# Giving the Gift of Sound to Those Who Have Long Lost Their Voices

> **Status: README outline.** These are notes for what the final README needs to
> cover, not finished documentation.

## Overview
- One-sentence description of the granulator and its "bounds/areas instead of
  knobs" concept.
- What it is built with: JUCE plugin, STK-based granular engine.
- Supported plugin formats: Standalone, VST3, AU on macOS.
- Optional: screenshot or short demo link.

## Requirements
- CMake 3.24 or newer.
- A C++20 compiler / IDE toolchain.
- JUCE 8.0.15. It is fetched automatically on first configure; no manual
  install needed.
- macOS: Xcode Command Line Tools.
- Windows: Visual Studio 2022 (or Build Tools) with the C++ workload.
- Linux: ALSA/X11/freetype development packages (list the exact package names).
- State that STK does **not** need to be installed separately; it is vendored.

## Build
- Fresh-clone commands:
  - `cmake -S . -B build`
  - `cmake --build build --config Release`
- Note that the first configure downloads JUCE and therefore needs network
  access.
- Explain the local-JUCE override:
  `-DJUCE_DIR=/path/to/JUCE`.
- Explain the plugin-copy options:
  - `COPY_PLUGIN_AFTER_BUILD` defaults to `OFF`.
  - `VST3_COPY_DIR` is only used when copying is enabled.
- Say where the built artefacts live:
  `build/GivingTheGift_artefacts/...`.
- Note the plugin display name is 53 characters, which fits the VST3 64-byte
  class-name limit. The bundle/product file name stays short
  (`GivingTheGift`) so CFBundleName and file paths stay manageable.
  `PLUGIN_DISPLAY_NAME` and `PLUGIN_PRODUCT_NAME` can be overridden if a
  different split is wanted.
- Mention Debug/Release configuration for single-config vs multi-config
  generators.

## Running / Installing
- How to run the Standalone target.
- Where to put the VST3/AU for a DAW.
- Note that DAWs may need a plugin rescan.
- Note that audio samples are embedded via JUCE binary data.

## Project Layout
- `Source/` — plugin processor, editor, granular synth, UI overlays.
- `Audio/` — WAV files compiled into the binary.
- `stk/` — vendored Synthesis ToolKit 5.0.0 with local patches.
- `release-archives/` — packaged release build(s).
- `CMakeLists.txt` — build configuration.

## Third-Party Code and Licensing
- STK 5.0.0 is vendored and locally modified. Keep `stk/LICENSE` and call out
  the modifications.
- JUCE 8.0.15 is dual-licensed (GPLv3 / commercial). The repository `LICENSE`
  is MIT, so clarify how JUCE licensing is handled for distributed builds.
- State the provenance/license of the audio samples.

## Known Limitations / Tested Platforms
- List which OSes and toolchains have actually been tested.
- Mention any platform-specific behavior or unsupported formats.
- Note that the build has not been verified on Windows/Linux unless it has.
