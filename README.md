<p align="center"><img src="docs/logo/clipper-claw.svg" width="120" alt="Clipper Claw logo"></p>

# Clipper Claw

Free and open source clipper plugin for Linux, Windows and macOS (VST3 and standalone app) by Studio 87. It shows what comes off the top, so you set loudness by eye as well as by ear.

<p align="center"><img src="docs/screenshot.png" width="900" alt="Clipper Claw window"><br><sub>The real plugin window.</sub></p>

**[Download the latest release](https://github.com/SpeakingColors/ClipperClaw/releases)** (test builds: measured, not yet tried in many DAWs). [Manual (PDF)](docs/ClipperClaw-manual.pdf)

## What it does
- Scope with the cut-off peaks glowing pink and a ceiling line you can drag. 200 ms to 12.8 s, or 1 beat to 8 bars in time with your song.
- Spectrum of what was cut, so you see when a kick is being flattened.
- In, Out, Ceiling, Knee, Dry, Wet; shapes Hard, Smooth and Warm; oversampling Off, 2x, 4x, 8x.
- Auto (Gentle, Medium, Loud) sets In for a loudness goal. Bypass and level matched Match for a fair comparison.
- Clipped %, Peak cut, RMS change, Crest, and dB scales on every meter.
- Three views (Scope, Curve, Loop) and three looks.

## Sound
- Under the ceiling nothing is changed, bit for bit. Only the part that is cut goes through the oversampler.
- True peak ceiling: nothing in the wet signal goes above it, not even between the samples.
- Every claim in the manual is a test in `tests/engine_test.cpp`.

## Install
One zip for all systems. Linux: open the `linux` folder and double click `ClipperClaw-Setup`. Windows: run the `.exe`. macOS: open the `.pkg`. Details, removing and the "unknown publisher" warning: `INSTALL.txt`. Works offline.

## Build
`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build` (JUCE is fetched by CMake). Playable mockup: `docs/mockups/ClipperClaw-mockup.html`.

## Privacy and licence
No telemetry, no network, no data collected. AGPL-3.0-or-later; the logo is not included, see LOGO.txt. Fonts: Barlow Condensed and JetBrains Mono (OFL). Support: https://ko-fi.com/studio87
