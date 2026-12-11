#include "PluginProcessor.h"
#include "PluginEditor.h"

static float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }

JzareAudioProcessor::JzareAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "JzareParameters", createParameters())
{
    grains.resize(64);
}

JzareAudioProcessor::~JzareAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout JzareAudioProcessor::createParameters()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    auto add = [&](const juce::String& id, const juce::String& name, float min, float max, float def) {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>(min, max), def));
    };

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
    return {params.begin(), params.end()};
}

float JzareAudioProcessor::nextRandom()
{
    randomSeed = randomSeed * 1664525 + 1013904223;
    return static_cast<float>((randomSeed >> 9) & 0x7fffff) / 8388607.0f;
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

    const float grainSizeMs = *parameters.getRawParameterValue("grainSize");
    const float density = *parameters.getRawParameterValue("density");
    const float positionPercent = *parameters.getRawParameterValue("position");
    const float pitch = *parameters.getRawParameterValue("pitch");
    const float spread = *parameters.getRawParameterValue("spread");
    const bool freeze = *parameters.getRawParameterValue("freeze") > 0.5f;
    const float feedback = *parameters.getRawParameterValue("feedback") / 100.0f;
    const float cutoff = *parameters.getRawParameterValue("filter");
    const float mix = *parameters.getRawParameterValue("mix") / 100.0f;
    const float outputGain = dbToGain(*parameters.getRawParameterValue("output"));

    filter.setCutoffFrequency(cutoff);
    const int grainLength = juce::jmax(16, static_cast<int>(grainSizeMs * sampleRate / 1000.0));
    const double grainInterval = sampleRate / density;
    const double playbackRate = std::pow(2.0, pitch / 12.0);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float dryLeft = buffer.getSample(0, sample);
        float dryRight = numChannels > 1 ? buffer.getSample(1, sample) : dryLeft;

        if (!freeze)
        {
            grainBuffer[writePosition] = (dryLeft + dryRight) * 0.5f;
            writePosition = (writePosition + 1) % static_cast<int>(grainBuffer.size());
        }

        if (--nextGrainInSamples <= 0.0)
        {
            nextGrainInSamples = grainInterval * (0.75 + nextRandom() * 0.5);
            for (auto& grain : grains)
            {
                if (grain.remaining <= 0)
                {
                    const double jitter = (nextRandom() - 0.5) * spread * 0.01 * sampleRate;
                    const double centre = positionPercent * 0.01 * grainBuffer.size();
                    double start = centre + jitter - grainLength * 0.5;
                    while (start < 0.0)
                        start += grainBuffer.size();
                    grain.position = std::fmod(start, grainBuffer.size());
                    grain.increment = playbackRate * (0.98 + nextRandom() * 0.04);
                    grain.length = grainLength;
                    grain.remaining = grainLength;
                    grain.pan = (nextRandom() - 0.5f) * spread * 0.01f;
                    grain.gain = 0.7f + nextRandom() * 0.3f;
                    break;
                }
            }
        }

        float wet = 0.0f;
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
            wet += value * window * window * grain.gain;
            grain.position += grain.increment;
            if (grain.position >= grainBuffer.size())
                grain.position -= grainBuffer.size();
            --grain.remaining;
            wetLeft += wet * (1.0f - juce::jmax(0.0f, grain.pan));
            wetRight += wet * (1.0f - juce::jmax(0.0f, -grain.pan));
            wet = 0.0f;
        }

        const float delayed = delayBuffer[delayPosition];
        wetLeft += delayed * 0.35f;
        wetRight += delayed * 0.35f;
        delayBuffer[delayPosition] = (wetLeft + wetRight) * 0.5f * feedback;
        delayPosition = (delayPosition + 1) % static_cast<int>(delayBuffer.size());

        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::AudioBlock<float> singleSample = block.getSingleChannelBlock(0).getSubBlock(sample, 1);
        // Filter is applied to the wet signal through a temporary copy.
        float filteredLeft = wetLeft;
        float filteredRight = wetRight;
        juce::AudioBuffer<float> wetBuffer(2, 1);
        wetBuffer.setSample(0, 0, filteredLeft);
        wetBuffer.setSample(1, 0, filteredRight);
        juce::dsp::AudioBlock<float> wetBlock(wetBuffer);
        juce::dsp::ProcessContextReplacing<float> context(wetBlock);
        filter.process(context);
        filteredLeft = wetBuffer.getSample(0, 0);
        filteredRight = wetBuffer.getSample(1, 0);

        smoothedMix += (mix - smoothedMix) * 0.01f;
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
