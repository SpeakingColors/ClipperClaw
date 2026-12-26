# Clipper Claw DSP spec

The plugin (src/ClipEngine.h) goes further than this first plan: the clean signal is only delayed, and only what is cut off goes
through the oversampler, so sound under the ceiling passes bit for bit. The ceiling is a true peak ceiling with a short look-ahead.
Delay 140 samples for every setting. Measured numbers: run `engine_test`. The text below is the original plan for the mockup engine.

Goal: transparent and silky smooth by default. Colour is an option, never the default.

## Signal path
In gain, then oversampling (Off, 2x, 4x, 8x), then the clip stage, then back down, then Dry/Wet, Out, and an optional level-matched bypass.

- Default shape is Smooth: identity below the knee, `T + w*tanh((|x|-T)/w)` above it, with `T = c*(1-knee)`, `w = c*knee`. No colour.
- Hard is a flat cut. Warm (`c*tanh(x/c)`) is the optional colour: it changes the tone, so it is never the default.
- First order ADAA (antiderivative anti-aliasing) on every shape, plus a Kaiser windowed sinc oversampler. All oversampling modes have the same latency (21 samples at the base rate in the mockup engine), so switching never shifts the sound in time. The real plugin reports its latency with `setLatencySamples`, and Dry is delayed to match.

## Measured in the mockup engine (9 kHz sine, +12 dB drive, flat cut; alias energy against the fundamental)
Off -19 dB, 2x -50 dB, 4x -62 dB, 8x -64 dB (Smooth is the same within 1 dB). These are numbers from the JavaScript demo engine, to be re-measured on the compiled plugin.

## Smoothness rules (same as the WhiskerWave work)
- Every knob glides (one pole, 10 ms in the demo; 5 to 20 ms in the plugin), never zipper noise.
- Shape and oversampling changes crossfade over 12 ms between two warm paths. Bypass and Match glide.
- Soft safety stage at the output (starts at 0.98), never a hard digital clip.
- Auto loudness and Match are level-matched by RMS over the loop, not LUFS. No telemetry, no network.

## Tests to write
Alias audit at 1, 3, 9 and 12 kHz and 0.3 and 0.5 amplitude; level match on bass heavy, drums, lead and full mix; knob to sound time under one buffer; no NaN or DC; click test on shape, oversampling, bypass and Match changes.
