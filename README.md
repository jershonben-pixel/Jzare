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

## New in Jzare 3.0

- **Preset library:** 12 ready-made presets by style — Atmosphere, Dream,
  Rhythm, Chaos, Shimmer, Clouds, Glitch, Stretch, Echoes, Aurora,
  Deep Space, and Pulse. Pick one from the Presets menu and it sets the
  grain, Morph, Grain Character, LFO and time-stretch parameters; every
  knob stays editable afterwards.
- **Key & Scale:** choose a Key (C … B) and a Scale (Major, Minor,
  Pentatonic Major, Pentatonic Minor, Dorian, or Chromatic/off). Grain
  pitch is quantised to the nearest note of the selected key/scale, so
  grains stay in tune. Chromatic leaves the pitch untouched.
- **Time Stretch modes:** Normal, Stretch (longer grains, slower position
  movement), Freeze Time (position held, slow grain movement), Reverse
  Grains (grains play backwards), and Smooth (longer, heavily overlapping
  grains with less pitch scatter).
- **Modulation Matrix:** LFO 1 and LFO 2 can each be routed to Position,
  Grain Size, Density, Pitch, Filter, or Mix, using the existing LFO
  Rate / Depth / Wave / BPM Sync controls for each. The v2 default
  routings are kept (LFO 1 -> Position, LFO 2 -> Filter).
- No v1/v2 parameter or control changes; all earlier features are kept.

## New in Jzare 3.1

- **White minimalist redesign:** the whole interface is now one colour —
  white/off-white everywhere (header, panels, knob areas, menus), with
  dark grey text and turquoise only in thin lines and small accents:
  panel outlines, the granular circle, knob arcs and pointers, dividers
  and selected states. Rounded corners and generous spacing give it a
  clean, elegant, phone-like minimalism. The logo splash and header logo
  are unchanged and blend into the white interface.
- **Track name display:** a small pill in the header shows which track
  the plug-in is on — "Track: <name>" using the name the host provides,
  updating if the track is renamed. If the host gives no name, it shows
  "Track: —".
- No audio, parameter or control changes from 3.0.0; all earlier
  features are kept.

## New in Jzare 3.2

- **Footer credit:** small grey text at the bottom of the editor, next
  to the Jzare name: usado para "principito" album de Jzare and Hennesey.
- No audio, parameter or control changes from 3.1.0; all earlier
  features are kept.

## New in Jzare 3.3

- **Scroll bar and resizable window:** the editor can now be resized
  (760x520 up to 1600x1400) and the full interface lives in a scrollable
  viewport with a visible white/turquoise scroll bar and mouse-wheel
  scrolling, so on a laptop screen no option is cut off — scroll down
  to reach everything. The footer credit
  (usado para "principito" album de Jzare and Hennesey) stays at the
  bottom of the content.
- **Minimalista / Realista interface switch:** a clearly visible
  "Interfaz: Minimalista/Realista" button in the fixed top bar switches
  the whole interface between the current white minimalist style and a
  photorealistic real-hardware look in white and turquoise — brushed
  front panel with bevel and corner screws, raised section plates,
  chunky knobs with tick rings, shadows and highlights, physical slide
  switches, gradient menus and buttons, a glass-bezel granular circle
  with glowing grains, and an LED level meter in the header. The
  choice is saved with the plug-in state and no controls or settings
  are lost when switching.
- No audio or parameter changes from 3.2.0 apart from the saved
  interface-style choice; all earlier features are kept.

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
