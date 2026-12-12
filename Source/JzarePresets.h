#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Jzare 3.0 preset library and scale/key quantisation.
//
// Presets are plain parameter values: applying one sets the existing
// grain / Morph / Grain Character / LFO parameters, so a preset is just
// a starting point the user can then tweak with the normal knobs.
struct JzarePreset
{
    const char* name;
    float grainSize = 120.0f;
    float density = 12.0f;
    float position = 35.0f;
    float pitch = 0.0f;
    float spread = 55.0f;
    float feedback = 30.0f;
    float filter = 8000.0f;
    float mix = 65.0f;
    float morph = 0.0f;
    float grainCharacter = 50.0f;
    float lfo1Rate = 0.5f;
    float lfo1Depth = 0.0f;
    float lfo2Rate = 0.5f;
    float lfo2Depth = 0.0f;
    int stretchMode = 0; // 0 Normal, 1 Stretch, 2 Freeze Time, 3 Reverse, 4 Smooth
};

inline const JzarePreset jzarePresets[] =
{
    // name,            size, dens, pos, pitch, spread, fb,  filter, mix, morph, char, lfo1Rate, lfo1Depth, lfo2Rate, lfo2Depth, stretch
    { "Atmosphere",     320,   6,  20,   0,    70,    55,  3500,  75,  0.0f, 40,  0.3f,  30,  0.2f,  20,  0 },
    { "Dream",          420,   9,  45,   5,    85,    65,  2200,  85,  1.0f, 60,  0.4f,  45,  0.3f,  35,  4 },
    { "Rhythm",          45,  28,  65,   0,    35,    15,  9000,  60,  2.0f, 55,  2.0f,  40,  1.5f,  25,  0 },
    { "Chaos",           25,  38,  80,  -7,    95,    75, 12000,  90,  3.0f, 85,  4.0f,  70,  3.0f,  60,  3 },
    { "Shimmer",        180,  14,  30,  12,    90,    50,  6000,  80,  1.0f, 70,  0.6f,  50,  0.8f,  40,  4 },
    { "Clouds",         480,   8,  50,   0,    80,    60,  2800,  85,  0.5f, 45,  0.25f, 35,  0.2f,  30,  1 },
    { "Glitch",          18,  36,  70,  -5,    60,    40, 11000,  70,  2.5f, 90,  5.0f,  60,  4.0f,  50,  3 },
    { "Stretch",        500,   5,  40,   0,    50,    35,  4500,  80,  0.0f, 30,  0.2f,  25,  0.15f, 15,  1 },
    { "Echoes",         260,  10,  25,   7,    65,    80,  5000,  75,  1.0f, 50,  0.5f,  30,  0.4f,  20,  0 },
    { "Aurora",         380,  11,  55,   3,    88,    58,  3200,  88,  1.0f, 65,  0.35f, 55,  0.25f, 45,  4 },
    { "Deep Space",     450,   4,  15, -12,    75,    70,  1800,  90,  0.0f, 35,  0.15f, 40,  0.1f,  25,  1 },
    { "Pulse",           60,  24,  60,   0,    40,    20,  7500,  65,  2.0f, 60,  3.0f,  50,  2.0f,  30,  0 },
};
inline constexpr int numJzarePresets = 12;

inline juce::StringArray jzarePresetNames()
{
    juce::StringArray names;
    for (int i = 0; i < numJzarePresets; ++i)
        names.add(jzarePresets[i].name);
    return names;
}

// Apply a preset by setting the existing parameters (host-notified, so
// automation and undo/state recall see the change).
inline void applyJzarePreset(juce::AudioProcessorValueTreeState& parameters, int index)
{
    if (index < 0 || index >= numJzarePresets)
        return;
    const JzarePreset& preset = jzarePresets[index];
    auto setFloat = [&](const char* id, float value) {
        if (auto* param = parameters.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(value));
    };
    auto setChoice = [&](const char* id, int value) {
        if (auto* param = parameters.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(static_cast<float>(value)));
    };
    setFloat("grainSize", preset.grainSize);
    setFloat("density", preset.density);
    setFloat("position", preset.position);
    setFloat("pitch", preset.pitch);
    setFloat("spread", preset.spread);
    setFloat("feedback", preset.feedback);
    setFloat("filter", preset.filter);
    setFloat("mix", preset.mix);
    setFloat("morph", preset.morph);
    setFloat("grainCharacter", preset.grainCharacter);
    setFloat("lfo1Rate", preset.lfo1Rate);
    setFloat("lfo1Depth", preset.lfo1Depth);
    setFloat("lfo2Rate", preset.lfo2Rate);
    setFloat("lfo2Depth", preset.lfo2Depth);
    setChoice("stretchMode", preset.stretchMode);
}

// Scale intervals in semitones, relative to the root:
// 0 Chromatic (off), 1 Major, 2 Minor, 3 Pentatonic Major,
// 4 Pentatonic Minor, 5 Dorian.
inline const int* jzareScaleIntervals(int scale, int& count)
{
    static const int major[] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int minor[] = { 0, 2, 3, 5, 7, 8, 10 };
    static const int pentMaj[] = { 0, 2, 4, 7, 9 };
    static const int pentMin[] = { 0, 3, 5, 7, 10 };
    static const int dorian[] = { 0, 2, 3, 5, 7, 9, 10 };
    switch (scale)
    {
        case 1: count = 7; return major;
        case 2: count = 7; return minor;
        case 3: count = 5; return pentMaj;
        case 4: count = 5; return pentMin;
        case 5: count = 7; return dorian;
        case 0:
        default: count = 0; return nullptr;
    }
}

// Quantise a pitch (in semitones, may be fractional) to the nearest note
// of the selected key/scale. Chromatic (scale 0) returns the pitch as-is.
inline float quantizePitchToScale(float pitchSemitones, int key, int scale)
{
    int count = 0;
    const int* intervals = jzareScaleIntervals(scale, count);
    if (intervals == nullptr || count == 0)
        return pitchSemitones;

    const int rounded = static_cast<int>(std::round(pitchSemitones));
    // Work with pitch class 0..11 relative to C.
    const int pitchClass = ((rounded % 12) + 12) % 12;
    // Find the scale degree nearest to this pitch class (allowing the
    // neighbouring octave), then rebuild the absolute semitone value.
    int best = intervals[0];
    int bestDistance = 100;
    for (int oct = -1; oct <= 1; ++oct)
    {
        for (int i = 0; i < count; ++i)
        {
            const int candidate = ((key + intervals[i]) % 12) + oct * 12;
            const int distance = std::abs(candidate - pitchClass);
            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = candidate;
            }
        }
    }
    // best is a pitch class in -12..23; fold it back to the same octave
    // as the rounded input.
    const int baseOctave = (rounded - pitchClass) / 12;
    int result = baseOctave * 12 + best;
    // If the nearest degree fell into the neighbouring octave, keep the
    // result within one octave of the input.
    while (result - rounded > 6) result -= 12;
    while (rounded - result > 6) result += 12;
    return static_cast<float>(result);
}
