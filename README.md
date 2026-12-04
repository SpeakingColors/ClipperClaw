# Clipper Claw

Free and open source clipper plugin for Linux, Windows and macOS (VST3, planned) from the Studio 87 cat suite. It shows what gets clipped off the top, so you set loudness by eye as well as by ear.

<p align="center"><img src="docs/screenshot.png" width="900" alt="Clipper Claw mockup"></p>

**Status: design mockup only. There is no plugin yet.** The approved mockup is the plugin to be built, see ROADMAP.md.

## What the design does
- Scope shows the signal, with the cut-off peaks glowing pink and a draggable ceiling line. Windows from 400 ms to 12.8 s, or Sync to the host tempo (1 beat to 8 bars) with a beat grid, so it can run as slow as you like.
- Spectrum of what was cut, so you see when a kick is being flattened.
- Controls: In, Out, Ceiling, Knee, Dry, Wet, shape (Hard, Smooth, Warm), oversampling (Off, 2x, 4x, 8x).
- Auto loudness buttons (Gentle, Medium, Loud), Bypass and level-matched Match for a fair A/B.
- Readouts: Clipped %, Peak cut, RMS change, Crest. dB scales on every meter.
- Settings: three views of the same plugin (Scope, Curve, Loop) and three looks (Neon Navy, Purple Soda Pop as default, PurrOne Charcoal).
- Clean and transparent by default (Smooth shape, ADAA plus oversampling). Colour is optional: the Warm shape.

## Try the mockup
Open `docs/mockups/ClipperClaw-mockup.html` in a browser. Press Play in the preview rig and turn the knobs. The sound is a browser preview of the planned DSP (see docs/DSP-SPEC.md), not the final plugin. Source is in `mockup-src/`; rebuild with `python3 mockup-src/build.py`.

## Logo
`docs/logo/claw-swipe.svg`. Logos and name ideas: `docs/design/design-notes.html`.

## Privacy
Free and open source, no telemetry, no data collected.

Not affiliated with or endorsed by any other clipper maker. Licence: AGPL-3.0-or-later.
