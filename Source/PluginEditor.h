#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Animated granular particle circle: white background, turquoise lines and
// particles. Dragging inside it is an XY control: X = grain position,
// Y = density.
class GranularCircle : public juce::Component, private juce::Timer
{
public:
    GranularCircle(JzareAudioProcessor& p, juce::AudioProcessorValueTreeState& vts);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;

private:
    void timerCallback() override;
    void setPositionDensityFromPoint(juce::Point<float> point);
    void setParameterValue(const juce::String& parameterId, float value);

    JzareAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& parameters;
    juce::Random random;

    struct Particle
    {
        float angle = 0.0f;
        float radius = 0.0f;
        float speed = 0.002f;
        float size = 3.0f;
    };
    std::vector<Particle> particles;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GranularCircle)
};

// Circular Morph control: a rotary knob with the four Jzare Morph states
// labelled around it (Atmosphere, Dream, Rhythm, Chaos).
class MorphControl : public juce::Component
{
public:
    MorphControl(juce::AudioProcessorValueTreeState& vts);
    void resized() override;

private:
    void updateStateLabel();

    juce::Slider morphSlider;
    juce::Label stateLabel;
    juce::Label atmosphereLabel;
    juce::Label dreamLabel;
    juce::Label rhythmLabel;
    juce::Label chaosLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MorphControl)
};

class JzareAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    JzareAudioProcessorEditor(JzareAudioProcessor&, juce::AudioProcessorValueTreeState&);
    ~JzareAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    JzareAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& parameters;

    // v1 rotary controls, kept below the new v2 section.
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

    // v2 extra rotary controls (Grain Character, LFO rates/depths,
    // Random Modulation, Envelope Follower).
    std::vector<std::unique_ptr<juce::Slider>> extraSliders;
    std::vector<std::unique_ptr<juce::Label>> extraLabels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> extraAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;

    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label circleTitleLabel;
    juce::Label morphTitleLabel;
    juce::Label characterTitleLabel;
    juce::Label lfo1TitleLabel;
    juce::Label lfo2TitleLabel;
    juce::Label modTitleLabel;
    juce::Label grainsTitleLabel;

    GranularCircle granularCircle;
    MorphControl morphControl;

    std::unique_ptr<juce::ComboBox> lfo1WaveBox;
    std::unique_ptr<juce::ComboBox> lfo2WaveBox;
    std::unique_ptr<juce::ToggleButton> lfo1SyncButton;
    std::unique_ptr<juce::ToggleButton> lfo2SyncButton;

    void addControl(const juce::String& parameterId, const juce::String& labelText);
    void addExtraControl(const juce::String& parameterId, const juce::String& labelText);
    void styleRotary(juce::Slider& slider);
    void styleLabel(juce::Label& label, const juce::String& text, float fontSize = 13.0f);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JzareAudioProcessorEditor)
};
