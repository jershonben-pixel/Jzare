#include "PluginEditor.h"
#include "JzareBinaryData.h"
#include "JzarePresets.h"

//==============================================================================
// JzareLookAndFeel — white minimalist, turquoise only in thin lines/accents
//==============================================================================

namespace
{
    const juce::Colour jzareTurquoise(0xff00b8c4);
    const juce::Colour jzareTurquoiseDark(0xff008a94);
    const juce::Colour jzareInk(0xff1c1c1e);        // near-black text
    const juce::Colour jzareGrey(0xff6e6e73);       // secondary text
    const juce::Colour jzareLine(0xffd9dee2);       // hairline grey
    const juce::Colour jzarePaper(0xfffdfefe);      // editor background
}

JzareLookAndFeel::JzareLookAndFeel()
{
    setColour(juce::Label::textColourId, jzareInk);
    setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);

    setColour(juce::Slider::rotarySliderFillColourId, jzareTurquoise);
    setColour(juce::Slider::rotarySliderOutlineColourId, jzareLine);
    setColour(juce::Slider::thumbColourId, jzareTurquoiseDark);
    setColour(juce::Slider::textBoxTextColourId, jzareInk);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::white);
    setColour(juce::Slider::textBoxOutlineColourId, jzareLine);
    setColour(juce::Slider::textBoxHighlightColourId, jzareTurquoise.withAlpha(0.25f));

    setColour(juce::ComboBox::backgroundColourId, juce::Colours::white);
    setColour(juce::ComboBox::textColourId, jzareInk);
    setColour(juce::ComboBox::outlineColourId, jzareTurquoise.withAlpha(0.55f));
    setColour(juce::ComboBox::arrowColourId, jzareTurquoiseDark);
    setColour(juce::ComboBox::buttonColourId, juce::Colours::white);
    setColour(juce::ComboBox::focusedOutlineColourId, jzareTurquoise);

    setColour(juce::ToggleButton::textColourId, jzareInk);
    setColour(juce::ToggleButton::tickColourId, jzareTurquoiseDark);
    setColour(juce::ToggleButton::tickDisabledColourId, jzareLine);

    setColour(juce::PopupMenu::backgroundColourId, juce::Colours::white);
    setColour(juce::PopupMenu::textColourId, jzareInk);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, jzareTurquoise.withAlpha(0.12f));
    setColour(juce::PopupMenu::highlightedTextColourId, jzareInk);
    setColour(juce::PopupMenu::headerTextColourId, jzareGrey);

    setColour(juce::TextEditor::backgroundColourId, juce::Colours::white);
    setColour(juce::TextEditor::textColourId, jzareInk);
    setColour(juce::TextEditor::outlineColourId, jzareLine);
    setColour(juce::TextEditor::focusedOutlineColourId, jzareTurquoise);
    setColour(juce::TextEditor::highlightColourId, jzareTurquoise.withAlpha(0.25f));
    setColour(juce::TextEditor::highlightedTextColourId, jzareInk);
    setColour(juce::CaretComponent::caretColourId, jzareTurquoiseDark);
}

void JzareLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                        float sliderPosProportional, float rotaryStartAngle,
                                        float rotaryEndAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                               static_cast<float>(width), static_cast<float>(height));
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - 5.0f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // White knob face with a hairline grey edge — no filled colour.
    g.setColour(juce::Colours::white);
    g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
    g.setColour(jzareLine);
    g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    // Turquoise only as the thin value arc and pointer line.
    juce::Path arc;
    arc.addCentredArc(centre.x, centre.y, radius, radius, 0.0f,
                      rotaryStartAngle, angle, true);
    g.setColour(jzareTurquoise);
    g.strokePath(arc, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved,
                                           juce::PathStrokeType::rounded));
    const auto pointerEnd = centre.getPointOnCircumference(radius - 6.0f, angle);
    const auto pointerStart = centre.getPointOnCircumference(radius * 0.45f, angle);
    g.setColour(jzareTurquoiseDark);
    g.drawLine(pointerStart.x, pointerStart.y, pointerEnd.x, pointerEnd.y, 2.0f);
    g.fillEllipse(centre.x - 2.5f, centre.y - 2.5f, 5.0f, 5.0f);
}

void JzareLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                    int buttonX, int buttonY, int buttonW, int buttonH,
                                    juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float>(0.5f, 0.5f,
                                               static_cast<float>(width) - 1.0f,
                                               static_cast<float>(height) - 1.0f);
    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    // Small turquoise chevron, drawn as two thin lines.
    const float cx = static_cast<float>(buttonX) + static_cast<float>(buttonW) * 0.5f;
    const float cy = static_cast<float>(buttonY) + static_cast<float>(buttonH) * 0.5f;
    g.setColour(box.findColour(juce::ComboBox::arrowColourId));
    juce::Path chevron;
    chevron.startNewSubPath(cx - 5.0f, cy - 2.5f);
    chevron.lineTo(cx, cy + 2.5f);
    chevron.lineTo(cx + 5.0f, cy - 2.5f);
    g.strokePath(chevron, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

void JzareLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                        bool, bool)
{
    const float boxSize = 18.0f;
    const auto box = juce::Rectangle<float>(2.0f, (static_cast<float>(button.getHeight()) - boxSize) * 0.5f,
                                            boxSize, boxSize);
    g.setColour(juce::Colours::white);
    g.fillRoundedRectangle(box, 5.0f);
    g.setColour(button.getToggleState() ? jzareTurquoise : jzareLine);
    g.drawRoundedRectangle(box, 5.0f, 1.2f);

    if (button.getToggleState())
    {
        juce::Path tick;
        tick.startNewSubPath(box.getX() + 4.0f, box.getCentreY());
        tick.lineTo(box.getX() + 7.5f, box.getBottom() - 5.0f);
        tick.lineTo(box.getRight() - 4.0f, box.getY() + 5.0f);
        g.setColour(jzareTurquoiseDark);
        g.strokePath(tick, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    }

    g.setColour(button.findColour(juce::ToggleButton::textColourId));
    g.setFont(juce::Font(13.0f));
    g.drawText(button.getButtonText(),
               juce::Rectangle<float>(box.getRight() + 7.0f, 0.0f,
                                      static_cast<float>(button.getWidth()) - box.getRight() - 7.0f,
                                      static_cast<float>(button.getHeight())),
               juce::Justification::centredLeft);
}

void JzareLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(juce::Colours::white);
    g.setColour(jzareTurquoise.withAlpha(0.45f));
    g.drawRect(0.5f, 0.5f, static_cast<float>(width) - 1.0f,
               static_cast<float>(height) - 1.0f, 1.0f);
}

void JzareLookAndFeel::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                                         bool isSeparator, bool isActive, bool isHighlighted,
                                         bool isTicked, bool hasSubMenu, const juce::String& text,
                                         const juce::String& shortcutKeyText,
                                         const juce::Drawable* icon, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour(jzareLine);
        g.fillRect(area.withSizeKeepingCentre(area.getWidth() - 16, 1));
        return;
    }

    if (isHighlighted && isActive)
    {
        g.setColour(jzareTurquoise.withAlpha(0.12f));
        g.fillRoundedRectangle(area.reduced(4, 1).toFloat(), 6.0f);
    }

    auto textArea = area.reduced(10, 0);
    if (isTicked)
    {
        g.setColour(jzareTurquoiseDark);
        g.fillEllipse(static_cast<float>(area.getX() + 8),
                      static_cast<float>(area.getCentreY() - 3), 6.0f, 6.0f);
        textArea.removeFromLeft(12);
    }

    g.setColour(textColour != nullptr ? *textColour
                                      : (isActive ? jzareInk : jzareGrey));
    g.setFont(juce::Font(13.0f));
    g.drawText(text, textArea, juce::Justification::centredLeft);

    if (shortcutKeyText.isNotEmpty())
    {
        g.setColour(jzareGrey);
        g.drawText(shortcutKeyText, textArea, juce::Justification::centredRight);
    }
    juce::ignoreUnused(hasSubMenu, icon);
}

//==============================================================================
// GranularCircle
//==============================================================================

GranularCircle::GranularCircle(JzareAudioProcessor& p, juce::AudioProcessorValueTreeState& vts)
    : processor(p), parameters(vts)
{
    particles.resize(42);
    for (auto& particle : particles)
    {
        particle.angle = random.nextFloat() * juce::MathConstants<float>::twoPi;
        particle.radius = random.nextFloat();
        particle.speed = 0.001f + random.nextFloat() * 0.004f;
        particle.size = 2.0f + random.nextFloat() * 3.5f;
    }
    startTimerHz(30);
}

void GranularCircle::timerCallback()
{
    const float density = parameters.getRawParameterValue("density") != nullptr
        ? parameters.getRawParameterValue("density")->load() : 12.0f;
    const float speedScale = 0.5f + density / 20.0f;
    for (auto& particle : particles)
    {
        particle.radius += particle.speed * speedScale;
        if (particle.radius > 1.0f)
        {
            particle.radius = 0.04f;
            particle.angle = random.nextFloat() * juce::MathConstants<float>::twoPi;
            particle.size = 2.0f + random.nextFloat() * 3.5f;
        }
    }
    repaint();
}

void GranularCircle::setParameterValue(const juce::String& parameterId, float value)
{
    if (auto* param = parameters.getParameter(parameterId))
        param->setValueNotifyingHost(param->convertTo0to1(value));
}

void GranularCircle::setPositionDensityFromPoint(juce::Point<float> point)
{
    const float x = juce::jlimit(0.0f, 1.0f, point.x / static_cast<float>(juce::jmax(1, getWidth())));
    const float y = juce::jlimit(0.0f, 1.0f, point.y / static_cast<float>(juce::jmax(1, getHeight())));
    setParameterValue("position", x * 100.0f);
    setParameterValue("density", (1.0f - y) * 40.0f);
}

void GranularCircle::mouseDown(const juce::MouseEvent& event)
{
    setPositionDensityFromPoint(event.position);
}

void GranularCircle::mouseDrag(const juce::MouseEvent& event)
{
    setPositionDensityFromPoint(event.position);
}

void GranularCircle::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const juce::Colour turquoise(0xff00b8c4);
    const juce::Colour turquoiseLight(0xff4dd8e0);
    const juce::Colour turquoiseDark(0xff008a94);

    // White background, Jzare turquoise identity.
    g.fillAll(juce::Colours::white);
    g.setColour(turquoise);
    g.drawRoundedRectangle(bounds.reduced(1.0f), 14.0f, 1.2f);

    const auto centre = bounds.getCentre();
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f - 14.0f;

    // Concentric rings and radial lines.
    g.setColour(turquoise.withAlpha(0.25f));
    for (float ring = 0.33f; ring < 1.0f; ring += 0.33f)
        g.drawEllipse(centre.x - radius * ring, centre.y - radius * ring,
                      radius * ring * 2.0f, radius * ring * 2.0f, 1.0f);
    for (int i = 0; i < 16; ++i)
    {
        const float angle = static_cast<float>(i) * juce::MathConstants<float>::twoPi / 16.0f;
        g.drawLine(centre.x + std::cos(angle) * radius * 0.12f,
                   centre.y + std::sin(angle) * radius * 0.12f,
                   centre.x + std::cos(angle) * radius,
                   centre.y + std::sin(angle) * radius, 1.0f);
    }
    g.setColour(turquoise);
    g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);

    // Grains reported by the processor, plotted inside the circle.
    for (const auto& grain : processor.getVisualGrains())
    {
        if (grain.brightness <= 0.01f)
            continue;
        const float r = radius * juce::jlimit(0.0f, 1.0f, grain.radius);
        const float x = centre.x + std::cos(grain.angle) * r;
        const float y = centre.y + std::sin(grain.angle) * r;
        g.setColour(turquoiseDark.withAlpha(grain.brightness));
        g.fillEllipse(x - 4.0f * grain.size, y - 4.0f * grain.size,
                      8.0f * grain.size, 8.0f * grain.size);
    }

    // Free-running ambient particles.
    for (const auto& particle : particles)
    {
        const float r = radius * particle.radius;
        const float x = centre.x + std::cos(particle.angle) * r;
        const float y = centre.y + std::sin(particle.angle) * r;
        g.setColour(turquoiseLight.withAlpha(0.85f));
        g.fillEllipse(x - particle.size * 0.5f, y - particle.size * 0.5f,
                      particle.size, particle.size);
    }

    // XY marker: current grain position (X) and density (Y).
    const float position = parameters.getRawParameterValue("position") != nullptr
        ? parameters.getRawParameterValue("position")->load() : 35.0f;
    const float density = parameters.getRawParameterValue("density") != nullptr
        ? parameters.getRawParameterValue("density")->load() : 12.0f;
    const float markerX = bounds.getX() + (position / 100.0f) * bounds.getWidth();
    const float markerY = bounds.getY() + (1.0f - density / 40.0f) * bounds.getHeight();
    g.setColour(turquoiseDark);
    g.drawEllipse(markerX - 9.0f, markerY - 9.0f, 18.0f, 18.0f, 1.5f);
    g.fillEllipse(markerX - 3.0f, markerY - 3.0f, 6.0f, 6.0f);

    g.setColour(turquoiseDark);
    g.setFont(juce::Font(12.0f, juce::Font::bold));
    g.drawText("JZARE GRAINS", bounds.getX() + 10.0f, bounds.getY() + 6.0f, 140.0f, 16.0f,
               juce::Justification::left);
    g.setFont(juce::Font(11.0f));
    g.drawText("X: Position   Y: Density", bounds.getX() + 10.0f, bounds.getBottom() - 22.0f,
               180.0f, 16.0f, juce::Justification::left);
}

//==============================================================================
// MorphControl
//==============================================================================

MorphControl::MorphControl(juce::AudioProcessorValueTreeState& vts)
{
    morphSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    morphSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    morphSlider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00b8c4));
    morphSlider.setColour(juce::Slider::thumbColourId, juce::Colour(0xff008a94));
    morphSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff1c1c1e));
    morphSlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::white);
    morphSlider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xffd9dee2));
    morphSlider.setNumDecimalPlacesToDisplay(2);
    addAndMakeVisible(morphSlider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        vts, "morph", morphSlider);
    morphSlider.onValueChange = [this] { updateStateLabel(); };

    auto styleStateLabel = [](juce::Label& label, const juce::String& text, float size, bool bold) {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::Font(size, bold ? juce::Font::bold : juce::Font::plain));
        label.setColour(juce::Label::textColourId, juce::Colour(0xff3a3a3c));
    };
    styleStateLabel(atmosphereLabel, "Atmosphere", 12.0f, true);
    styleStateLabel(dreamLabel, "Dream", 12.0f, true);
    styleStateLabel(rhythmLabel, "Rhythm", 12.0f, true);
    styleStateLabel(chaosLabel, "Chaos", 12.0f, true);
    stateLabel.setJustificationType(juce::Justification::centred);
    stateLabel.setFont(juce::Font(13.0f, juce::Font::bold));
    stateLabel.setColour(juce::Label::textColourId, juce::Colour(0xff008a94));
    addAndMakeVisible(atmosphereLabel);
    addAndMakeVisible(dreamLabel);
    addAndMakeVisible(rhythmLabel);
    addAndMakeVisible(chaosLabel);
    addAndMakeVisible(stateLabel);
    updateStateLabel();
}

void MorphControl::updateStateLabel()
{
    stateLabel.setText(JzareAudioProcessor::morphStateName(
        static_cast<float>(morphSlider.getValue())), juce::dontSendNotification);
}

void MorphControl::resized()
{
    const int w = getWidth();
    const int h = getHeight();
    atmosphereLabel.setBounds(0, 0, w, 18);
    dreamLabel.setBounds(w - 62, h / 2 - 9, 62, 18);
    chaosLabel.setBounds(0, h / 2 - 9, 62, 18);
    rhythmLabel.setBounds(0, h - 40, w, 18);
    morphSlider.setBounds(w / 2 - 55, h / 2 - 62, 110, 110);
    // Above the knob, not over it, so the label never blocks rotary dragging.
    stateLabel.setBounds(w / 2 - 55, 22, 110, 20);
}

//==============================================================================
// Editor
//==============================================================================

JzareAudioProcessorEditor::JzareAudioProcessorEditor(JzareAudioProcessor& p, juce::AudioProcessorValueTreeState& vts)
    : AudioProcessorEditor(&p), processor(p), parameters(vts),
      granularCircle(p, vts), morphControl(vts)
{
    // NOTE: setSize() is deliberately called at the end of this constructor,
    // not here: it triggers resized(), which indexes the v2 controls below,
    // so they must all exist first.
    // Integrated logo: the turquoise logo lives in the white header band,
    // drawn by paint() on the UI's own white background — same white as the
    // granular circle and the splash — with its background keyed out to
    // transparency, so it never looks pasted on top.
    setLookAndFeel(&lookAndFeel);
    logoImage = loadLogoImage();

    titleLabel.setText("JZARE", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(42.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff008a94));
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("Granular textures for Windows  |  Jzare 3.2.0", juce::dontSendNotification);
    subtitleLabel.setFont(juce::Font(15.0f));
    subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff6e6e73));
    addAndMakeVisible(subtitleLabel);

    // Footer credit at the bottom, next to the Jzare name, in small
    // grey letters — same white minimalist style as the rest of the UI.
    footerNameLabel.setText("JZARE", juce::dontSendNotification);
    footerNameLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    footerNameLabel.setColour(juce::Label::textColourId, juce::Colour(0xff008a94));
    addAndMakeVisible(footerNameLabel);
    footerCreditLabel.setText("usado para \"principito\" album de Jzare and Hennesey",
                              juce::dontSendNotification);
    footerCreditLabel.setFont(juce::Font(11.0f));
    footerCreditLabel.setColour(juce::Label::textColourId, juce::Colour(0xff6e6e73));
    addAndMakeVisible(footerCreditLabel);

    // Small track section in the header (pill outline drawn in paint()).
    trackLabel.setFont(juce::Font(13.0f));
    trackLabel.setJustificationType(juce::Justification::centredLeft);
    trackLabel.setColour(juce::Label::textColourId, juce::Colour(0xff3a3a3c));
    addAndMakeVisible(trackLabel);
    updateTrackLabel();

    styleLabel(circleTitleLabel, "Granular Circle  —  drag: X Position, Y Density", 13.0f);
    styleLabel(morphTitleLabel, "Morph", 14.0f);
    styleLabel(characterTitleLabel, "Grain Character", 13.0f);
    styleLabel(lfo1TitleLabel, "LFO 1  —  Grain Position", 13.0f);
    styleLabel(lfo2TitleLabel, "LFO 2  —  Filter Cutoff", 13.0f);
    styleLabel(presetTitleLabel, "Presets", 14.0f);
    styleLabel(scaleTitleLabel, "Key & Scale", 14.0f);
    styleLabel(stretchTitleLabel, "Time Stretch", 14.0f);
    styleLabel(modMatrixTitleLabel, "Modulation Matrix", 14.0f);
    styleLabel(lfo1DestLabel, "LFO 1 ->", 13.0f);
    styleLabel(lfo2DestLabel, "LFO 2 ->", 13.0f);
    styleLabel(modMatrixNoteLabel, "Depth = LFO Depth knobs", 12.0f);
    styleLabel(modTitleLabel, "Movement", 13.0f);
    styleLabel(grainsTitleLabel, "Grains", 14.0f);
    addAndMakeVisible(circleTitleLabel);
    addAndMakeVisible(morphTitleLabel);
    addAndMakeVisible(characterTitleLabel);
    addAndMakeVisible(lfo1TitleLabel);
    addAndMakeVisible(lfo2TitleLabel);
    addAndMakeVisible(modTitleLabel);
    addAndMakeVisible(grainsTitleLabel);
    addAndMakeVisible(presetTitleLabel);
    addAndMakeVisible(scaleTitleLabel);
    addAndMakeVisible(stretchTitleLabel);
    addAndMakeVisible(modMatrixTitleLabel);
    addAndMakeVisible(lfo1DestLabel);
    addAndMakeVisible(lfo2DestLabel);
    addAndMakeVisible(modMatrixNoteLabel);
    addAndMakeVisible(granularCircle);
    addAndMakeVisible(morphControl);

    // v2 rotary controls.
    addExtraControl("grainCharacter", "Grain Character");
    addExtraControl("lfo1Rate", "LFO 1 Rate");
    addExtraControl("lfo1Depth", "LFO 1 Depth");
    addExtraControl("lfo2Rate", "LFO 2 Rate");
    addExtraControl("lfo2Depth", "LFO 2 Depth");
    addExtraControl("randomMod", "Random Mod");
    addExtraControl("envFollower", "Env Follower");

    auto makeWaveBox = [&](const juce::String& parameterId) {
        auto box = std::make_unique<juce::ComboBox>();
        box->addItemList(juce::StringArray{ "Sine", "Square", "Triangle", "Random" }, 1);
        addAndMakeVisible(*box);
        comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            parameters, parameterId, *box));
        return box;
    };
    lfo1WaveBox = makeWaveBox("lfo1Wave");
    lfo2WaveBox = makeWaveBox("lfo2Wave");

    auto makeSyncButton = [&](const juce::String& parameterId) {
        auto button = std::make_unique<juce::ToggleButton>("BPM Sync");
        button->setColour(juce::ToggleButton::textColourId, juce::Colour(0xff1c1c1e));
        addAndMakeVisible(*button);
        buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            parameters, parameterId, *button));
        return button;
    };
    lfo1SyncButton = makeSyncButton("lfo1Sync");
    lfo2SyncButton = makeSyncButton("lfo2Sync");

    // --- v3: preset browser (UI-only selector; applies the preset) ---
    presetBox = std::make_unique<juce::ComboBox>();
    presetBox->addItemList(jzarePresetNames(), 1);
    presetBox->setSelectedId(1, juce::dontSendNotification);
    presetBox->onChange = [this] {
        if (presetBox->getSelectedId() > 0)
            applyPreset(presetBox->getSelectedId() - 1);
    };
    addAndMakeVisible(*presetBox);

    auto makeParamBox = [&](const juce::String& parameterId, const juce::StringArray& items) {
        auto box = std::make_unique<juce::ComboBox>();
        box->addItemList(items, 1);
        addAndMakeVisible(*box);
        comboAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            parameters, parameterId, *box));
        return box;
    };
    keyBox = makeParamBox("key", juce::StringArray{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" });
    scaleBox = makeParamBox("scale", juce::StringArray{ "Chromatic", "Major", "Minor", "Pentatonic Major", "Pentatonic Minor", "Dorian" });
    stretchBox = makeParamBox("stretchMode", juce::StringArray{ "Normal", "Stretch", "Freeze Time", "Reverse Grains", "Smooth" });
    lfo1DestBox = makeParamBox("lfo1Dest", juce::StringArray{ "Position", "Grain Size", "Density", "Pitch", "Filter", "Mix" });
    lfo2DestBox = makeParamBox("lfo2Dest", juce::StringArray{ "Position", "Grain Size", "Density", "Pitch", "Filter", "Mix" });

    // v1 rotary controls, kept below.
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

    // Load splash on top of everything, fading out over ~1.5 seconds.
    logoSplash.setLogoImage(logoImage);
    addAndMakeVisible(logoSplash);
    startTimerHz(30);

    // 1080 for the controls plus a 32 px footer strip at the bottom.
    setSize(1020, 1112);
}

JzareAudioProcessorEditor::~JzareAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void JzareAudioProcessorEditor::updateTrackLabel()
{
    const auto name = processor.getTrackName().trim();
    const auto text = name.isEmpty() ? juce::String::fromUTF8("Track: —")
                                     : "Track: " + name;
    if (text != lastTrackText)
    {
        lastTrackText = text;
        trackLabel.setText(text, juce::dontSendNotification);
    }
}

juce::Image JzareAudioProcessorEditor::loadLogoImage()
{
    int logoSize = 0;
    const void* logoData = JzareBinaryData::getNamedResource("jzare-logo-turquoise.png", logoSize);
    if (logoData == nullptr || logoSize <= 0)
        return {};
    juce::Image source = juce::ImageFileFormat::loadFrom(logoData, static_cast<size_t>(logoSize));
    if (! source.isValid())
        return {};

    // The logo is only ever drawn at 66 px (header) and ~470 px (splash),
    // so downscale once from 2000 px before keying out the background.
    juce::Image small = source.rescaled(512, 512, juce::Graphics::highResamplingQuality);
    juce::Image transparent(juce::Image::ARGB, small.getWidth(), small.getHeight(), true);

    // Key out the near-white background (229, 247, 249): turquoise ink has
    // a low minimum channel and stays fully opaque, the background becomes
    // transparent, and anti-aliased edges fade smoothly between the two.
    for (int y = 0; y < small.getHeight(); ++y)
    {
        for (int x = 0; x < small.getWidth(); ++x)
        {
            const auto pixel = small.getPixelAt(x, y);
            const int minChannel = juce::jmin(pixel.getRed(), pixel.getGreen(), pixel.getBlue());
            const int alpha = juce::jlimit(0, 255, (235 - minChannel) * 255 / 180);
            transparent.setPixelAt(x, y, juce::Colour(pixel.getRed(), pixel.getGreen(),
                                                      pixel.getBlue(), static_cast<juce::uint8>(alpha)));
        }
    }
    return transparent;
}

void JzareAudioProcessorEditor::applyPreset(int index)
{
    applyJzarePreset(parameters, index);
}

void JzareAudioProcessorEditor::timerCallback()
{
    if (logoSplash.isVisible())
    {
        // 30 Hz x 45 ticks = 1.5 seconds, fading smoothly from 1 to 0.
        ++splashTickCount;
        splashAlpha = juce::jmax(0.0f, 1.0f - static_cast<float>(splashTickCount) / 45.0f);
        logoSplash.setSplashAlpha(splashAlpha);
        if (splashAlpha <= 0.0f)
        {
            logoSplash.setVisible(false);
            // Splash done: keep polling slowly for host track-name changes.
            startTimerHz(5);
        }
    }
    updateTrackLabel();
}

void JzareAudioProcessorEditor::styleLabel(juce::Label& label, const juce::String& text, float fontSize)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::Font(fontSize, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xff1c1c1e));
}

void JzareAudioProcessorEditor::styleRotary(juce::Slider& slider)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00b8c4));
    slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xff008a94));
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xffd9dee2));
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::white);
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xffd9dee2));
    slider.setNumDecimalPlacesToDisplay(2);
    slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff1c1c1e));
}

void JzareAudioProcessorEditor::addControl(const juce::String& parameterId, const juce::String& labelText)
{
    auto slider = std::make_unique<juce::Slider>();
    styleRotary(*slider);
    addAndMakeVisible(*slider);

    auto label = std::make_unique<juce::Label>();
    label->setText(labelText, juce::dontSendNotification);
    label->setJustificationType(juce::Justification::centred);
    label->setColour(juce::Label::textColourId, juce::Colour(0xff3a3a3c));
    addAndMakeVisible(*label);

    attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(parameters, parameterId, *slider));
    sliders.push_back(std::move(slider));
    labels.push_back(std::move(label));
}

void JzareAudioProcessorEditor::addExtraControl(const juce::String& parameterId, const juce::String& labelText)
{
    auto slider = std::make_unique<juce::Slider>();
    styleRotary(*slider);
    addAndMakeVisible(*slider);

    auto label = std::make_unique<juce::Label>();
    label->setText(labelText, juce::dontSendNotification);
    label->setJustificationType(juce::Justification::centred);
    label->setColour(juce::Label::textColourId, juce::Colour(0xff3a3a3c));
    addAndMakeVisible(*label);

    extraAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(parameters, parameterId, *slider));
    extraSliders.push_back(std::move(slider));
    extraLabels.push_back(std::move(label));
}

void JzareAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Jzare 3.1: one colour everywhere — white/off-white background, dark
    // text, turquoise only as thin lines and small accents, like the
    // granular circle. No dark panels, no filled colour blocks.
    g.fillAll(jzarePaper);

    // Header: logo drawn directly on the white background, no box around
    // it, with a hairline turquoise divider underneath.
    if (logoImage.isValid())
        g.drawImage(logoImage, 28.0f, 6.0f, 66.0f, 66.0f, 0, 0,
                    logoImage.getWidth(), logoImage.getHeight());
    g.setColour(jzareTurquoise.withAlpha(0.45f));
    g.fillRect(28.0f, 78.0f, static_cast<float>(getWidth()) - 56.0f, 1.0f);

    // Track pill in the header: white fill, thin turquoise outline.
    const auto trackPill = juce::Rectangle<float>(682.0f, 22.0f, 310.0f, 34.0f);
    g.setColour(juce::Colours::white);
    g.fillRoundedRectangle(trackPill, 17.0f);
    g.setColour(jzareTurquoise.withAlpha(0.55f));
    g.drawRoundedRectangle(trackPill, 17.0f, 1.2f);
    g.setColour(jzareTurquoise);
    g.fillEllipse(trackPill.getX() + 14.0f, trackPill.getCentreY() - 3.0f, 6.0f, 6.0f);

    // Panels are outlines only: a thin turquoise line on white.
    auto panelOutline = [&g](float x, float y, float w, float h) {
        g.setColour(juce::Colours::white);
        g.fillRoundedRectangle(x, y, w, h, 16.0f);
        g.setColour(jzareTurquoise.withAlpha(0.45f));
        g.drawRoundedRectangle(x, y, w, h, 16.0f, 1.2f);
    };
    // LFO panel (right column).
    panelOutline(700.0f, 80.0f, 292.0f, 506.0f);
    // v3 panel: presets, key/scale, time stretch, modulation matrix.
    panelOutline(16.0f, 640.0f, static_cast<float>(getWidth()) - 32.0f, 160.0f);
    // v1 grains panel, below the v3 section.
    panelOutline(16.0f, 816.0f, static_cast<float>(getWidth()) - 32.0f, 244.0f);

    // Hairline above the footer credit strip at the very bottom.
    g.setColour(jzareTurquoise.withAlpha(0.45f));
    g.fillRect(28.0f, 1070.0f, static_cast<float>(getWidth()) - 56.0f, 1.0f);
}

void JzareAudioProcessorEditor::resized()
{
    logoSplash.setBounds(getLocalBounds());

    // Title sits to the right of the header logo (logo occupies x 28-94).
    titleLabel.setBounds(104, 14, 220, 48);
    subtitleLabel.setBounds(106, 56, 420, 22);
    // Inside the track pill drawn in paint() (x 682-992, y 22-56),
    // clear of the turquoise dot at its left.
    trackLabel.setBounds(710, 26, 268, 26);

    // Top row: granular circle (left), Morph + Grain Character (middle),
    // LFO 1 / LFO 2 (right).
    circleTitleLabel.setBounds(28, 84, 360, 20);
    granularCircle.setBounds(28, 106, 360, 360);

    morphTitleLabel.setBounds(420, 84, 240, 20);
    morphControl.setBounds(420, 106, 240, 210);
    characterTitleLabel.setBounds(420, 330, 240, 20);
    // extraSliders[0] = Grain Character
    extraSliders[0]->setBounds(448, 352, 184, 96);
    extraLabels[0]->setBounds(420, 448, 240, 20);

    lfo1TitleLabel.setBounds(716, 88, 276, 20);
    // extraSliders[1] = LFO 1 Rate, [2] = LFO 1 Depth
    extraSliders[1]->setBounds(716, 106, 128, 92);
    extraLabels[1]->setBounds(716, 198, 128, 20);
    extraSliders[2]->setBounds(856, 106, 128, 92);
    extraLabels[2]->setBounds(856, 198, 128, 20);
    lfo1WaveBox->setBounds(716, 222, 128, 26);
    lfo1SyncButton->setBounds(856, 222, 128, 26);

    lfo2TitleLabel.setBounds(716, 262, 276, 20);
    // extraSliders[3] = LFO 2 Rate, [4] = LFO 2 Depth
    extraSliders[3]->setBounds(716, 284, 128, 92);
    extraLabels[3]->setBounds(716, 376, 128, 20);
    extraSliders[4]->setBounds(856, 284, 128, 92);
    extraLabels[4]->setBounds(856, 376, 128, 20);
    lfo2WaveBox->setBounds(716, 400, 128, 26);
    lfo2SyncButton->setBounds(856, 400, 128, 26);

    // Movement: Random Modulation + Envelope Follower, in the middle column
    // under Grain Character (clear of the v1 panel, which starts at y=640).
    modTitleLabel.setBounds(420, 482, 240, 20);
    // extraSliders[5] = Random Mod, [6] = Env Follower
    extraSliders[5]->setBounds(436, 504, 110, 92);
    extraLabels[5]->setBounds(420, 596, 140, 20);
    extraSliders[6]->setBounds(556, 504, 110, 92);
    extraLabels[6]->setBounds(540, 596, 140, 20);

    // v3 section (y 640-800): presets, key/scale, time stretch, matrix.
    presetTitleLabel.setBounds(28, 648, 300, 20);
    presetBox->setBounds(28, 672, 300, 28);
    scaleTitleLabel.setBounds(360, 648, 320, 20);
    keyBox->setBounds(360, 672, 130, 28);
    scaleBox->setBounds(500, 672, 180, 28);
    stretchTitleLabel.setBounds(716, 648, 276, 20);
    stretchBox->setBounds(716, 672, 276, 28);
    modMatrixTitleLabel.setBounds(28, 716, 300, 20);
    lfo1DestLabel.setBounds(28, 744, 80, 26);
    lfo1DestBox->setBounds(108, 742, 180, 28);
    lfo2DestLabel.setBounds(320, 744, 80, 26);
    lfo2DestBox->setBounds(400, 742, 180, 28);
    modMatrixNoteLabel.setBounds(612, 744, 380, 26);

    // v1 rotary grid (5 columns x 2 rows).
    grainsTitleLabel.setBounds(28, 824, 200, 20);
    const int columns = 5;
    const int areaX = 28;
    const int areaY = 848;
    const int areaWidth = getWidth() - 56;
    const int areaHeight = 200;
    const int cellWidth = areaWidth / columns;
    const int cellHeight = areaHeight / 2;

    for (size_t i = 0; i < sliders.size(); ++i)
    {
        const int column = static_cast<int>(i) % columns;
        const int row = static_cast<int>(i) / columns;
        const int x = areaX + column * cellWidth;
        const int y = areaY + row * cellHeight;
        sliders[i]->setBounds(x + 14, y + 28, cellWidth - 28, cellHeight - 52);
        labels[i]->setBounds(x, y + 6, cellWidth, 20);
    }

    // Footer strip (y 1071-1112, below the grains panel which ends at
    // y=1060): Jzare name with the small credit line next to it.
    footerNameLabel.setBounds(28, 1080, 52, 18);
    footerCreditLabel.setBounds(84, 1080, 560, 18);
}
