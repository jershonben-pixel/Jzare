#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "JzarePresets.h"

static float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }
static float clampFloat(float v, float lo, float hi) { return juce::jlimit(lo, hi, v); }

// Morph presets, in order: Atmosphere, Dream, Rhythm, Chaos.
const JzareAudioProcessor::MorphPreset JzareAudioProcessor::morphPresets[4] =
{
    { 320.0f,  6.0f, 20.0f,  0.0f, 70.0f, 55.0f,  3500.0f, 75.0f }, // Atmosphere
    { 420.0f,  9.0f, 45.0f,  5.0f, 85.0f, 65.0f,  2200.0f, 85.0f }, // Dream
    {  45.0f, 28.0f, 65.0f,  0.0f, 35.0f, 15.0f,  9000.0f, 60.0f }, // Rhythm
    {  25.0f, 38.0f, 80.0f, -7.0f, 95.0f, 75.0f, 12000.0f, 90.0f }, // Chaos
};

juce::String JzareAudioProcessor::morphStateName(float morphValue)
{
    const int index = static_cast<int>(std::round(clampFloat(morphValue, 0.0f, 3.0f)));
    static const char* names[4] = { "Atmosphere", "Dream", "Rhythm", "Chaos" };
    return names[juce::jlimit(0, 3, index)];
}

JzareAudioProcessor::JzareAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "JzareParameters", createParameters())
{
    grains.resize(64);
    visualGrains.resize(48);
}

JzareAudioProcessor::~JzareAudioProcessor() = default;

void JzareAudioProcessor::updateTrackProperties(const TrackProperties& properties)
{
    const juce::ScopedLock lock(trackNameLock);
    trackName = properties.name.value_or(juce::String());
}

juce::String JzareAudioProcessor::getTrackName() const
{
    const juce::ScopedLock lock(trackNameLock);
    return trackName;
}

juce::AudioProcessorValueTreeState::ParameterLayout JzareAudioProcessor::createParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    auto add = [&](const juce::String& id, const juce::String& name, float min, float max, float def) {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>(min, max), def));
    };
    auto addChoice = [&](const juce::String& id, const juce::String& name, int def) {
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{id, 1}, name,
            juce::StringArray{ "Sine", "Square", "Triangle", "Random" }, def));
    };
    auto addChoiceItems = [&](const juce::String& id, const juce::String& name,
                            const juce::StringArray& items, int def) {
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{id, 1}, name, items, def));
    };
    auto addBool = [&](const juce::String& id, const juce::String& name, bool def) {
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{id, 1}, name, def));
    };

    // v1 parameters (unchanged ids, ranges and defaults).
    add("grainSize", "Grain Size", 10.0f, 500.0f, 120.0f);
    add("density", "Density", 1.0f, 40.0f, 12.0f);
    add("position", "Position", 0.0f, 100.0f, 35.0f);
    add("pitch", "Pitch", -12.0f, 12.0f, 0.0f);
    add("spread", "Spread", 0.0f, 100.0f, 55.0f);
    add("freeze", "Freeze", 0.0f, 1.0f, 0.0f);
    add("feedback", "Feedback", 0.0f, 90.0f, 30.0f);
    add("filter", "Filter", 200.0f, 18000.0f, 8000.0f);
    add("mix", "Mix", 0.0f, 100.0f, 65.0f);
    add("output", "Output", -24.0f, 12.0f, 0.0f);

    // v2 parameters.
    add("grainCharacter", "Grain Character", 0.0f, 100.0f, 50.0f);
    add("morph", "Morph", 0.0f, 3.0f, 0.0f);
    add("lfo1Rate", "LFO 1 Rate", 0.05f, 10.0f, 0.5f);
    add("lfo1Depth", "LFO 1 Depth", 0.0f, 100.0f, 0.0f);
    addChoice("lfo1Wave", "LFO 1 Wave", 0);
    addBool("lfo1Sync", "LFO 1 BPM Sync", false);
    add("lfo2Rate", "LFO 2 Rate", 0.05f, 10.0f, 0.5f);
    add("lfo2Depth", "LFO 2 Depth", 0.0f, 100.0f, 0.0f);
    addChoice("lfo2Wave", "LFO 2 Wave", 0);
    addBool("lfo2Sync", "LFO 2 BPM Sync", false);
    add("randomMod", "Random Modulation", 0.0f, 100.0f, 0.0f);
    add("envFollower", "Envelope Follower", 0.0f, 100.0f, 0.0f);

    // v3 parameters (new ids; v1/v2 ids, ranges and defaults unchanged).
    addChoiceItems("key", "Key",
        juce::StringArray{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);
    addChoiceItems("scale", "Scale",
        juce::StringArray{ "Chromatic", "Major", "Minor", "Pentatonic Major", "Pentatonic Minor", "Dorian" }, 0);
    addChoiceItems("stretchMode", "Time Stretch",
        juce::StringArray{ "Normal", "Stretch", "Freeze Time", "Reverse Grains", "Smooth" }, 0);
    // Modulation matrix destinations: 0 Position, 1 Grain Size, 2 Density,
    // 3 Pitch, 4 Filter, 5 Mix. Defaults keep the v2 fixed routings
    // (LFO 1 -> Position, LFO 2 -> Filter).
    addChoiceItems("lfo1Dest", "LFO 1 Destination",
        juce::StringArray{ "Position", "Grain Size", "Density", "Pitch", "Filter", "Mix" }, 0);
    addChoiceItems("lfo2Dest", "LFO 2 Destination",
        juce::StringArray{ "Position", "Grain Size", "Density", "Pitch", "Filter", "Mix" }, 4);
    // v3.3 interface style: 0 Minimalista, 1 Realista. Saved with the
    // plug-in state; does not affect the audio.
    addChoiceItems("uiStyle", "Interface Style",
        juce::StringArray{ "Minimalista", "Realista" }, 0);
    return {params.begin(), params.end()};
}

float JzareAudioProcessor::nextRandom()
{
    randomSeed = randomSeed * 1664525 + 1013904223;
    return static_cast<float>((randomSeed >> 9) & 0x7fffff) / 8388607.0f;
}

float JzareAudioProcessor::lfoWaveform(int wave, double phase, float& randomHold)
{
    const double p = phase - std::floor(phase);
    switch (wave)
    {
        case 1: return p < 0.5 ? 1.0f : -1.0f;                       // Square
        case 2: return p < 0.5f ? static_cast<float>(4.0 * p - 1.0)  // Triangle
                                : static_cast<float>(3.0 - 4.0 * p);
        case 3: return randomHold;                                    // Random (held)
        case 0:
        default: return std::sin(static_cast<float>(juce::MathConstants<double>::twoPi * p)); // Sine
    }
}

void JzareAudioProcessor::prepareToPlay(double newSampleRate, int)
{
    sampleRate = newSampleRate;
    grainBuffer.assign(static_cast<size_t>(sampleRate * 4.0), 0.0f);
    delayBuffer.assign(static_cast<size_t>(sampleRate * 1.0), 0.0f);
    writePosition = 0;
    delayPosition = 0;
    nextGrainInSamples = 0.0;
    for (auto& grain : grains)
        grain.remaining = 0;
    for (auto& visual : visualGrains)
        visual.brightness = 0.0f;
    lfoPhase1 = 0.0;
    lfoPhase2 = 0.0;
    lfoRandomHold1 = 0.0f;
    lfoRandomHold2 = 0.0f;
    lfoValue1 = 0.0f;
    lfoValue2 = 0.0f;
    randomWalk = 0.0f;
    envelopeLevel = 0.0f;

    juce::dsp::ProcessSpec spec{sampleRate, 512, 2};
    filter.prepare(spec);
    filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
}

void JzareAudioProcessor::releaseResources() {}

bool JzareAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void JzareAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = juce::jmin(2, buffer.getNumChannels());
    if (numSamples <= 0 || numChannels <= 0)
        return;

    auto raw = [&](const char* id) { return parameters.getRawParameterValue(id)->load(); };

    // --- v1 base values ---
    float grainSizeMs = raw("grainSize");
    float density = raw("density");
    float positionPercent = raw("position");
    float pitch = raw("pitch");
    float spread = raw("spread");
    const bool freeze = raw("freeze") > 0.5f;
    float feedback = raw("feedback");
    float cutoff = raw("filter");
    float mix = raw("mix");
    const float outputGain = dbToGain(raw("output"));

    // --- Morph: interpolate between neighbouring presets and apply the
    // difference from the Atmosphere preset as an offset, so at Morph = 0
    // (Atmosphere) the v1 knob values are used exactly as before. ---
    {
        const float morph = clampFloat(raw("morph"), 0.0f, 3.0f);
        const int index0 = juce::jmin(2, static_cast<int>(std::floor(morph)));
        const int index1 = index0 + 1;
        const float frac = morph - static_cast<float>(index0);
        auto blend = [&](float a, float b) { return a + (b - a) * frac; };
        const MorphPreset& a = morphPresets[index0];
        const MorphPreset& b = morphPresets[index1];
        const MorphPreset& base = morphPresets[0];
        grainSizeMs = clampFloat(grainSizeMs + (blend(a.grainSize, b.grainSize) - base.grainSize), 10.0f, 500.0f);
        density = clampFloat(density + (blend(a.density, b.density) - base.density), 1.0f, 40.0f);
        positionPercent = clampFloat(positionPercent + (blend(a.position, b.position) - base.position), 0.0f, 100.0f);
        pitch = clampFloat(pitch + (blend(a.pitch, b.pitch) - base.pitch), -12.0f, 12.0f);
        spread = clampFloat(spread + (blend(a.spread, b.spread) - base.spread), 0.0f, 100.0f);
        feedback = clampFloat(feedback + (blend(a.feedback, b.feedback) - base.feedback), 0.0f, 90.0f);
        cutoff = clampFloat(cutoff + (blend(a.filter, b.filter) - base.filter), 200.0f, 18000.0f);
        mix = clampFloat(mix + (blend(a.mix, b.mix) - base.mix), 0.0f, 100.0f);
    }

    // --- Grain Character: one knob scales size, density, spread and pitch
    // randomness together. 50 is neutral; higher = smaller, denser, wider,
    // more pitch-scattered grains; lower = larger, sparser, narrower grains.
    const float character = clampFloat(raw("grainCharacter"), 0.0f, 100.0f);
    const float characterNorm = (character - 50.0f) / 50.0f; // -1 .. +1
    grainSizeMs = clampFloat(grainSizeMs * (1.0f - 0.40f * characterNorm), 10.0f, 500.0f);
    density = clampFloat(density * (1.0f + 0.50f * characterNorm), 1.0f, 40.0f);
    spread = clampFloat(spread * (1.0f + 0.30f * characterNorm), 0.0f, 100.0f);
    const float pitchJitterSemitones = (character / 100.0f) * 2.0f;

    // --- Modulation parameters ---
    const float lfo1RateParam = raw("lfo1Rate");
    const float lfo1Depth = raw("lfo1Depth") / 100.0f;
    const int lfo1Wave = static_cast<int>(raw("lfo1Wave"));
    const bool lfo1Sync = raw("lfo1Sync") > 0.5f;
    const float lfo2RateParam = raw("lfo2Rate");
    const float lfo2Depth = raw("lfo2Depth") / 100.0f;
    const int lfo2Wave = static_cast<int>(raw("lfo2Wave"));
    const bool lfo2Sync = raw("lfo2Sync") > 0.5f;
    const float randomMod = raw("randomMod") / 100.0f;
    const float envFollowerAmount = raw("envFollower") / 100.0f;

    // --- v3: scale/key quantisation (applied to the final pitch, after
    // Morph and Grain Character, so grains stay in the chosen key/scale).
    const int keyIndex = static_cast<int>(raw("key"));
    const int scaleIndex = static_cast<int>(raw("scale"));
    pitch = quantizePitchToScale(pitch, keyIndex, scaleIndex);

    // --- v3: time-stretch modes ---
    const int stretchMode = static_cast<int>(raw("stretchMode"));
    float stretchGrainLengthFactor = 1.0f;
    float stretchIntervalFactor = 1.0f;
    float stretchPositionScale = 1.0f;
    float stretchPitchJitterScale = 1.0f;
    bool reverseGrains = false;
    bool freezePosition = false;
    switch (stretchMode)
    {
        case 1: // Stretch: longer grains, slower position movement.
            stretchGrainLengthFactor = 2.0f;
            stretchIntervalFactor = 1.4f;
            stretchPositionScale = 0.5f;
            break;
        case 2: // Freeze Time: position held, slow grain movement.
            stretchGrainLengthFactor = 1.5f;
            stretchIntervalFactor = 1.2f;
            freezePosition = true;
            break;
        case 3: // Reverse Grains: grains play backwards.
            reverseGrains = true;
            break;
        case 4: // Smooth: longer, heavily overlapping grains, less pitch scatter.
            stretchGrainLengthFactor = 1.5f;
            stretchIntervalFactor = 0.6f;
            stretchPitchJitterScale = 0.25f;
            break;
        case 0:
        default: break;
    }

    // --- v3: modulation matrix destinations ---
    const int lfo1Dest = static_cast<int>(raw("lfo1Dest"));
    const int lfo2Dest = static_cast<int>(raw("lfo2Dest"));

    // Host BPM for sync: Rate is cycles per beat when sync is on.
    double bpm = 0.0;
    if (auto* playHead = getPlayHead())
    {
        if (auto position = playHead->getPosition())
            if (position->getBpm().hasValue())
                bpm = *position->getBpm();
    }
    const double lfo1Freq = (lfo1Sync && bpm > 0.0) ? (bpm / 60.0) * lfo1RateParam
                                                    : static_cast<double>(lfo1RateParam);
    const double lfo2Freq = (lfo2Sync && bpm > 0.0) ? (bpm / 60.0) * lfo2RateParam
                                                    : static_cast<double>(lfo2RateParam);

    // Slow random walk, refreshed once per block.
    randomWalk += ((nextRandom() * 2.0f - 1.0f) - randomWalk) * 0.05f;

    const float baseMix = mix / 100.0f;
    const float feedbackAmount = feedback / 100.0f;
    const double baseGrainInterval = sampleRate / density;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float dryLeft = buffer.getSample(0, sample);
        float dryRight = numChannels > 1 ? buffer.getSample(1, sample) : dryLeft;

        // Envelope follower: smoothed absolute input level.
        const float inputLevel = std::abs((dryLeft + dryRight) * 0.5f);
        envelopeLevel += (inputLevel - envelopeLevel) * (inputLevel > envelopeLevel ? 0.01f : 0.001f);

        // Advance LFO phases; Random holds a new value per cycle.
        const double prevPhase1 = lfoPhase1;
        const double prevPhase2 = lfoPhase2;
        lfoPhase1 += lfo1Freq / sampleRate;
        lfoPhase2 += lfo2Freq / sampleRate;
        if (std::floor(lfoPhase1) > std::floor(prevPhase1))
            lfoRandomHold1 = nextRandom() * 2.0f - 1.0f;
        if (std::floor(lfoPhase2) > std::floor(prevPhase2))
            lfoRandomHold2 = nextRandom() * 2.0f - 1.0f;
        lfoPhase1 = std::fmod(lfoPhase1, 1.0);
        lfoPhase2 = std::fmod(lfoPhase2, 1.0);
        lfoValue1 = lfoWaveform(lfo1Wave, lfoPhase1, lfoRandomHold1);
        lfoValue2 = lfoWaveform(lfo2Wave, lfoPhase2, lfoRandomHold2);

        // Modulation matrix: each LFO is routed to its selected
        // destination (Position, Grain Size, Density, Pitch, Filter, Mix).
        // Defaults keep the v2 routings (LFO 1 -> Position, LFO 2 -> Filter).
        // Depth comes from the existing LFO Depth knobs.
        float modulatedPosition = positionPercent;
        float modulatedGrainSizeMs = grainSizeMs;
        float modulatedDensity = density;
        float modulatedPitch = pitch;
        float modulatedCutoff = cutoff;
        float modulatedMix = baseMix;
        auto applyLfo = [&](int dest, float value, float depth) {
            switch (dest)
            {
                case 0: modulatedPosition += value * depth * 25.0f; break; // Position +/-25
                case 1: modulatedGrainSizeMs *= (1.0f + value * depth * 0.5f); break; // Grain Size
                case 2: modulatedDensity *= (1.0f + value * depth * 0.5f); break; // Density
                case 3: modulatedPitch += value * depth * 6.0f; break; // Pitch +/-6 semitones
                case 4: modulatedCutoff *= std::pow(2.0f, value * depth * 2.0f); break; // Filter +/-2 octaves
                case 5: modulatedMix += value * depth * 0.35f; break; // Mix
                default: break;
            }
        };
        applyLfo(lfo1Dest, lfoValue1, lfo1Depth);
        applyLfo(lfo2Dest, lfoValue2, lfo2Depth);
        modulatedPosition = clampFloat(
            modulatedPosition + randomWalk * randomMod * 20.0f * stretchPositionScale,
            0.0f, 100.0f);
        if (freezePosition)
            modulatedPosition = positionPercent; // Freeze Time holds position.
        modulatedGrainSizeMs = clampFloat(modulatedGrainSizeMs, 10.0f, 500.0f);
        modulatedDensity = clampFloat(modulatedDensity, 1.0f, 40.0f);
        modulatedPitch = quantizePitchToScale(clampFloat(modulatedPitch, -12.0f, 12.0f),
                                             keyIndex, scaleIndex);
        modulatedCutoff = clampFloat(modulatedCutoff, 100.0f, 18000.0f);
        filter.setCutoffFrequency(modulatedCutoff);
        // Envelope Follower modulates Mix: louder input pushes the wet
        // signal up by up to +35 points at full amount.
        modulatedMix = clampFloat(
            modulatedMix + envelopeLevel * envFollowerAmount * 0.35f, 0.0f, 1.0f);
        const int grainLength = juce::jmax(16, static_cast<int>(
            modulatedGrainSizeMs * stretchGrainLengthFactor * sampleRate / 1000.0));
        const double grainInterval = baseGrainInterval * stretchIntervalFactor
            * (density / juce::jmax(1.0f, modulatedDensity));
        const double samplePlaybackRate = std::pow(2.0, modulatedPitch / 12.0);

        if (!freeze)
        {
            grainBuffer[writePosition] = (dryLeft + dryRight) * 0.5f;
            writePosition = (writePosition + 1) % static_cast<int>(grainBuffer.size());
        }

        if (--nextGrainInSamples <= 0.0)
        {
            nextGrainInSamples = grainInterval * (0.75 + nextRandom() * 0.5);
            for (size_t gi = 0; gi < grains.size(); ++gi)
            {
                auto& grain = grains[gi];
                if (grain.remaining <= 0)
                {
                    const double jitter = (nextRandom() - 0.5) * spread * 0.01 * sampleRate;
                    const double centre = modulatedPosition * 0.01 * grainBuffer.size();
                    double start = centre + jitter - grainLength * 0.5;
                    while (start < 0.0)
                        start += grainBuffer.size();
                    grain.position = std::fmod(start, grainBuffer.size());
                    const float pitchJitter = (nextRandom() - 0.5f) * 2.0f
                        * pitchJitterSemitones * stretchPitchJitterScale;
                    grain.increment = samplePlaybackRate
                        * std::pow(2.0, pitchJitter / 12.0)
                        * (0.98 + nextRandom() * 0.04);
                    if (reverseGrains)
                    {
                        // Play backwards: start at the end of the grain
                        // segment and run the increment in reverse.
                        grain.increment = -grain.increment;
                        grain.position += grainLength;
                        if (grain.position >= grainBuffer.size())
                            grain.position -= grainBuffer.size();
                    }
                    grain.length = grainLength;
                    grain.remaining = grainLength;
                    grain.pan = (nextRandom() - 0.5f) * spread * 0.01f;
                    grain.gain = 0.7f + nextRandom() * 0.3f;
                    auto& visual = visualGrains[gi % visualGrains.size()];
                    visual.angle = nextRandom() * static_cast<float>(juce::MathConstants<double>::twoPi);
                    visual.radius = 0.05f;
                    visual.size = clampFloat(static_cast<float>(grainLength) / 4000.0f, 0.25f, 1.0f);
                    visual.brightness = 1.0f;
                    break;
                }
            }
        }

        for (auto& visual : visualGrains)
        {
            visual.radius += 0.00005f;
            if (visual.radius > 1.0f)
                visual.brightness = 0.0f;
            else
                visual.brightness *= 0.99995f;
        }

        float wetLeft = 0.0f;
        float wetRight = 0.0f;
        for (auto& grain : grains)
        {
            if (grain.remaining <= 0)
                continue;
            const double phase = 1.0 - static_cast<double>(grain.remaining) / grain.length;
            const float window = std::sin(static_cast<float>(juce::MathConstants<double>::pi * phase));
            const int index0 = static_cast<int>(grain.position);
            const int index1 = (index0 + 1) % static_cast<int>(grainBuffer.size());
            const float frac = static_cast<float>(grain.position - index0);
            const float value = grainBuffer[index0] * (1.0f - frac) + grainBuffer[index1] * frac;
            const float wet = value * window * window * grain.gain;
            grain.position += grain.increment;
            if (grain.position >= grainBuffer.size())
                grain.position -= grainBuffer.size();
            else if (grain.position < 0.0)
                grain.position += grainBuffer.size();
            --grain.remaining;
            wetLeft += wet * (1.0f - juce::jmax(0.0f, grain.pan));
            wetRight += wet * (1.0f - juce::jmax(0.0f, -grain.pan));
        }

        const float delayed = delayBuffer[delayPosition];
        wetLeft += delayed * 0.35f;
        wetRight += delayed * 0.35f;
        delayBuffer[delayPosition] = (wetLeft + wetRight) * 0.5f * feedbackAmount;
        delayPosition = (delayPosition + 1) % static_cast<int>(delayBuffer.size());

        // Filter is applied to the wet signal through a temporary copy.
        juce::AudioBuffer<float> wetBuffer(2, 1);
        wetBuffer.setSample(0, 0, wetLeft);
        wetBuffer.setSample(1, 0, wetRight);
        juce::dsp::AudioBlock<float> wetBlock(wetBuffer);
        juce::dsp::ProcessContextReplacing<float> context(wetBlock);
        filter.process(context);
        const float filteredLeft = wetBuffer.getSample(0, 0);
        const float filteredRight = wetBuffer.getSample(1, 0);

        smoothedMix += (modulatedMix - smoothedMix) * 0.01f;
        smoothedOutput += (outputGain - smoothedOutput) * 0.01f;
        buffer.setSample(0, sample, (dryLeft * (1.0f - smoothedMix) + filteredLeft * smoothedMix) * smoothedOutput);
        if (numChannels > 1)
            buffer.setSample(1, sample, (dryRight * (1.0f - smoothedMix) + filteredRight * smoothedMix) * smoothedOutput);
    }
}

juce::AudioProcessorEditor* JzareAudioProcessor::createEditor()
{
    return new JzareAudioProcessorEditor(*this, parameters);
}

void JzareAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void JzareAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JzareAudioProcessor();
}
