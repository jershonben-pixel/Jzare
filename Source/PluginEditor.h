#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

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
    std::vector<std::unique_ptr<juce::Slider>> sliders;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::Label titleLabel;
    juce::Label subtitleLabel;

    void addControl(const juce::String& parameterId, const juce::String& labelText);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JzareAudioProcessorEditor)
};
