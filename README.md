# Jzare

Jzare is a Windows VST3 granular audio effect for Ableton Live and other VST3 hosts.

It captures incoming audio into a live buffer and rebuilds it from small grains. Use it for shimmering textures, stretched pads, glitchy fragments, and evolving soundscapes.

## Features

- Live granular engine with grain size, density, position, pitch, and spread
- Freeze control for sustained textures
- Feedback delay, low-pass filter, dry/wet mix, and output gain

## New in Jzare 2.0

- **Granular particle circle:** white background with turquoise lines and
  animated particles. It is an XY control — drag horizontally to change
  grain position, vertically to change density.
- **Grain Character (0–100, default 50):** one knob that changes overall
  grain behaviour — size, density, spread, and pitch randomness move
  together, so you do not have to adjust each parameter individually.
  Higher values give smaller, denser, wider, more pitch-scattered grains;
  lower values give larger, sparser, narrower grains.
- **Morph (0–3):** one circular control that transforms the sound gradually
  between four Jzare states — **Atmosphere, Dream, Rhythm, Chaos** — with
  the four labels around the knob. Each state is a preset of grain size,
  density, position, pitch, spread, feedback, filter, and mix; moving the
  knob blends between neighbouring presets. At Morph = 0 (Atmosphere) the
  individual grain knobs behave exactly as in v1.
- **Movement and modulation:**
  - **LFO 1** modulates grain position. **LFO 2** modulates filter cutoff.
  - Each LFO has Rate (0.05–10 Hz), Depth (0–100%), Wave
    (Sine / Square / Triangle / Random), and BPM Sync on/off. With sync on,
    Rate is cycles per beat from the host tempo; without a host BPM it falls
    back to the free rate.
  - **Random Modulation:** slow, unpredictable wander applied to grain
    position.
  - **Envelope Follower:** reacts to the input level and pushes the wet
    mix up when the incoming audio gets louder.
- All v2 parameters are saved and recalled with the plug-in state, like
  the v1 parameters.

## New in Jzare 2.0.1

- **Integrated Jzare logo:** the turquoise Jzare granular logo is embedded
  in the plug-in and appears when the plug-in loads — a white splash with
  the logo centred, fading smoothly into the interface over about 1.5
  seconds. The same logo also sits in the white header band next to the
  Jzare title. It is drawn on the UI's own white background with its
  background keyed out to transparency, in the same turquoise palette as
  the granular circle, so it blends into the interface instead of looking
  pasted on top.
- No parameter or control changes from 2.0.0.

## Build

Requirements: CMake 3.22+, a C++17 compiler, and Windows.

```bat
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The VST3 is produced by the `Jzare` target. GitHub Actions builds it automatically on pushes to `main`.

## Install

Copy the built `Jzare.vst3` folder to:

```text
C:\Program Files\Common Files\VST3\
```

Then rescan plug-ins in Ableton Live.

## License

MIT. See `LICENSE`.
