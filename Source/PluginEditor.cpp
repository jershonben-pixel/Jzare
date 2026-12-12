#include "PluginEditor.h"
#include "JzareBinaryData.h"
#include "JzarePresets.h"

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
    g.drawRoundedRectangle(bounds.reduced(1.0f), 12.0f, 2.0f);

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
    g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 2.0f);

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
    g.drawEllipse(markerX - 9.0f, markerY - 9.0f, 18.0f, 18.0f, 2.0f);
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
    morphSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    addAndMakeVisible(morphSlider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        vts, "morph", morphSlider);
    morphSlider.onValueChange = [this] { updateStateLabel(); };

    auto styleStateLabel = [](juce::Label& label, const juce::String& text, float size, bool bold) {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::Font(size, bold ? juce::Font::bold : juce::Font::plain));
        label.setColour(juce::Label::textColourId, juce::Colour(0xffdbe6f2));
    };
    styleStateLabel(atmosphereLabel, "Atmosphere", 12.0f, true);
    styleStateLabel(dreamLabel, "Dream", 12.0f, true);
    styleStateLabel(rhythmLabel, "Rhythm", 12.0f, true);
    styleStateLabel(chaosLabel, "Chaos", 12.0f, true);
    stateLabel.setJustificationType(juce::Justification::centred);
    stateLabel.setFont(juce::Font(13.0f, juce::Font::bold));
    stateLabel.setColour(juce::Label::textColourId, juce::Colour(0xff8ef0ff));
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
    logoImage = loadLogoImage();

    titleLabel.setText("JZARE", juce::dontSendNotification);
    titleLabel.setFont(juce::Font(42.0f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff008a94));
    addAndMakeVisible(titleLabel);

    subtitleLabel.setText("Granular textures for Windows  |  Jzare 3.0.0", juce::dontSendNotification);
    subtitleLabel.setFont(juce::Font(15.0f));
    subtitleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff2f6f76));
    addAndMakeVisible(subtitleLabel);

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
        button->setColour(juce::ToggleButton::textColourId, juce::Colour(0xffdbe6f2));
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

    setSize(1020, 1080);
}

JzareAudioProcessorEditor::~JzareAudioProcessorEditor() = default;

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
    // 30 Hz x 45 ticks = 1.5 seconds, fading smoothly from 1 to 0.
    ++splashTickCount;
    splashAlpha = juce::jmax(0.0f, 1.0f - static_cast<float>(splashTickCount) / 45.0f);
    logoSplash.setSplashAlpha(splashAlpha);
    if (splashAlpha <= 0.0f)
    {
        stopTimer();
        logoSplash.setVisible(false);
    }
}

void JzareAudioProcessorEditor::styleLabel(juce::Label& label, const juce::String& text, float fontSize)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::Font(fontSize, juce::Font::bold));
    label.setColour(juce::Label::textColourId, juce::Colour(0xff8ef0ff));
}

void JzareAudioProcessorEditor::styleRotary(juce::Slider& slider)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff38d6ff));
    slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffd7f8ff));
    slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
}

void JzareAudioProcessorEditor::addControl(const juce::String& parameterId, const juce::String& labelText)
{
    auto slider = std::make_unique<juce::Slider>();
    styleRotary(*slider);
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

void JzareAudioProcessorEditor::addExtraControl(const juce::String& parameterId, const juce::String& labelText)
{
    auto slider = std::make_unique<juce::Slider>();
    styleRotary(*slider);
    addAndMakeVisible(*slider);

    auto label = std::make_unique<juce::Label>();
    label->setText(labelText, juce::dontSendNotification);
    label->setJustificationType(juce::Justification::centred);
    label->setColour(juce::Label::textColourId, juce::Colour(0xffdbe6f2));
    addAndMakeVisible(*label);

    extraAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(parameters, parameterId, *slider));
    extraSliders.push_back(std::move(slider));
    extraLabels.push_back(std::move(label));
}

void JzareAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b1220));

    // White header band, the same white as the granular circle and the
    // splash: the logo is drawn directly on the UI's own background here,
    // with no border and no separate image box around it.
    g.setColour(juce::Colours::white);
    g.fillRect(0, 0, getWidth(), 78);
    if (logoImage.isValid())
        g.drawImage(logoImage, 28.0f, 6.0f, 66.0f, 66.0f, 0, 0,
                    logoImage.getWidth(), logoImage.getHeight());
    // v3 panel: presets, key/scale, time stretch, modulation matrix.
    g.setColour(juce::Colour(0x2218d4ff));
    g.fillRoundedRectangle(16, 640, getWidth() - 32, 160, 14.0f);
    g.setColour(juce::Colour(0xff38d6ff));
    g.drawRoundedRectangle(16, 640, getWidth() - 32, 160, 14.0f, 1.0f);
    // v1 grains panel, moved down below the v3 section.
    g.setColour(juce::Colour(0x2218d4ff));
    g.fillRoundedRectangle(16, 816, getWidth() - 32, 244, 14.0f);
    g.setColour(juce::Colour(0xff38d6ff));
    g.drawRoundedRectangle(16, 816, getWidth() - 32, 244, 14.0f, 1.0f);
    g.setColour(juce::Colour(0x2218d4ff));
    g.fillRoundedRectangle(700, 78, 292, 508, 14.0f);
}

void JzareAudioProcessorEditor::resized()
{
    logoSplash.setBounds(getLocalBounds());

    // Title sits to the right of the header logo (logo occupies x 28-94).
    titleLabel.setBounds(104, 14, 220, 48);
    subtitleLabel.setBounds(106, 56, 420, 22);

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

    lfo1TitleLabel.setBounds(716, 84, 276, 20);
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
}
