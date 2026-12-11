#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class JzareAudioProcessor : public juce::AudioProcessor
{
public:
    JzareAudioProcessor();
    ~JzareAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Jzare"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

    std::vector<float> grainBuffer;
    int writePosition = 0;
    double sampleRate = 44100.0;
    double nextGrainInSamples = 0.0;
    int randomSeed = 12345;

    struct Grain
    {
        double position = 0.0;
        double increment = 1.0;
        int remaining = 0;
        int length = 1;
        float pan = 0.0f;
        float gain = 0.0f;
    };
    std::vector<Grain> grains;

    std::vector<float> delayBuffer;
    int delayPosition = 0;
    juce::dsp::StateVariableTPTFilter<float> filter;
    float smoothedMix = 0.0f;
    float smoothedOutput = 1.0f;

    float nextRandom();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JzareAudioProcessor)
};
