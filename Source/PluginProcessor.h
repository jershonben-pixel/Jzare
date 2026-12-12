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

    // Host track name (v3.1): the host tells us which track this instance
    // sits on; the editor shows it in a small header section.
    void updateTrackProperties(const TrackProperties& properties) override;
    juce::String getTrackName() const;

    juce::AudioProcessorValueTreeState parameters;

    // One preset set per Morph state: Atmosphere, Dream, Rhythm, Chaos.
    struct MorphPreset
    {
        float grainSize = 120.0f;
        float density = 12.0f;
        float position = 35.0f;
        float pitch = 0.0f;
        float spread = 55.0f;
        float feedback = 30.0f;
        float filter = 8000.0f;
        float mix = 65.0f;
    };
    static const MorphPreset morphPresets[4];
    static juce::String morphStateName(float morphValue);

    // Visualisation data for the granular particle circle. The editor copies
    // this on the message thread; the vector itself is fixed-size after
    // prepareToPlay, but individual fields are written on the audio thread,
    // so treat the snapshot as approximate, not sample-accurate.
    struct VisualGrain
    {
        float angle = 0.0f;
        float radius = 0.0f;
        float size = 0.5f;
        float brightness = 0.0f;
    };
    std::vector<VisualGrain> getVisualGrains() const { return visualGrains; }
    float getEnvelopeLevel() const { return envelopeLevel; }
    float getLfo1Value() const { return lfoValue1; }
    float getLfo2Value() const { return lfoValue2; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();

    // Written by updateTrackProperties (host thread), read by the editor
    // (message thread), so guard it with a lock.
    mutable juce::CriticalSection trackNameLock;
    juce::String trackName;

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
    std::vector<VisualGrain> visualGrains;

    std::vector<float> delayBuffer;
    int delayPosition = 0;
    juce::dsp::StateVariableTPTFilter<float> filter;
    float smoothedMix = 0.0f;
    float smoothedOutput = 1.0f;

    // Modulation state (audio thread).
    double lfoPhase1 = 0.0;
    double lfoPhase2 = 0.0;
    float lfoRandomHold1 = 0.0f;
    float lfoRandomHold2 = 0.0f;
    float lfoValue1 = 0.0f;
    float lfoValue2 = 0.0f;
    float randomWalk = 0.0f;
    float envelopeLevel = 0.0f;

    float nextRandom();
    float lfoWaveform(int wave, double phase, float& randomHold);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JzareAudioProcessor)
};
