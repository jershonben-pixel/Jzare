# Jzare

Jzare is a Windows VST3 granular audio effect for Ableton Live and other VST3 hosts.

It captures incoming audio into a live buffer and rebuilds it from small grains. Use it for shimmering textures, stretched pads, glitchy fragments, and evolving soundscapes.

## Features

- Live granular engine with grain size, density, position, pitch, and spread
- Freeze control for sustained textures
- Feedback delay, low-pass filter, dry/wet mix, and output gain
- Dark, modern interface made for Jzare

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
