#include "PluginEditor.h"

JzareAudioProcessorEditor::JzareAudioProcessorEditor(JzareAudioProcessor& p, juce::AudioProcessorValueTreeState& vts)
    : AudioProcessorEditor(&p), processor(p), parameters(vts)
{
    setSize(720, 430);

    titleLabel.setText("JZARE", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(42.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff8ef0ff));
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("Granular textures for Windows", juce::dontSendNotification);
    subtitleLabel.setFont(juce::Font(15.0f));
    subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffb8c4d6));
    addAndMakeVisible(subtitleLabel);

    addControl("grainSize", "Grain Size");
    addControl("density", "Density");
    addControl("position", "Position");
    addControl("pitch", "Pitch");
    addControl("spread", "Spread");
    addControl("freeze", "Freeze");
    addControl("feedback", "Feedback");
    addControl("filter", "Filter");
    addControl("mix", "Mix");
    addControl("output", "Output");
}

JzareAudioProcessorEditor::~JzareAudioProcessorEditor() = default;

void JzareAudioProcessorEditor::addControl(const juce::String& parameterId, const juce::String& labelText)
{
    auto slider = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
    slider->setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff38d6ff));
    slider->setColour(juce::Slider::thumbColourId, juce::Colour(0xffd7f8ff));
    slider->setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    addAndMakeVisible(*slider);

    auto label = std::make_unique<juce::Label>();
    label->setText(labelText, juce::dontSendNotification);
    label->setJustificationType(juce::Justification::centred);
    label->setColour(juce::Label::textColourId, juce::Colour(0xffdbe6f2));
    addAndMakeVisible(*label);

    attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(parameters, parameterId, *slider));
    sliders.push_back(std::move(slider));
    labels.push_back(std::move(label));
}

void JzareAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b1220));
    g.setColour(juce::Colour(0x2218d4ff));
    g.fillRoundedRectangle(16, 76, getWidth() - 32, getHeight() - 92, 14.0f);
    g.setColour(juce::Colour(0xff38d6ff));
    g.drawRoundedRectangle(16, 76, getWidth() - 32, getHeight() - 92, 14.0f, 1.0f);
}

void JzareAudioProcessorEditor::resized()
{
    titleLabel.setBounds(28, 18, 220, 48);
    subtitleLabel.setBounds(30, 58, 360, 22);

    const int columns = 5;
    const int rows = 2;
    const int areaX = 28;
    const int areaY = 92;
    const int areaWidth = getWidth() - 56;
    const int areaHeight = getHeight() - 112;
    const int cellWidth = areaWidth / columns;
    const int cellHeight = areaHeight / rows;

    for (size_t i = 0; i < sliders.size(); ++i)
    {
        const int column = static_cast<int>(i) % columns;
        const int row = static_cast<int>(i) / columns;
        const int x = areaX + column * cellWidth;
        const int y = areaY + row * cellHeight;
        sliders[i]->setBounds(x + 14, y + 28, cellWidth - 28, cellHeight - 52);
        labels[i]->setBounds(x, y + 6, cellWidth, 20);
    }
}
