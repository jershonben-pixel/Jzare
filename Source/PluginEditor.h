#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Jzare 3.1 white minimalist look: everything white/off-white with dark
// grey text, turquoise only as thin lines and small accents — the same
// language as the granular circle, across the whole editor.
class JzareLookAndFeel : public juce::LookAndFeel_V4
{
public:
    JzareLookAndFeel();
    // Minimalista (default) or Realista (real-hardware look, white/turquoise).
    void setRealistic(bool shouldBeRealistic);
    bool isRealistic() const { return realistic; }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;
    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;
    void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
    void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
                           bool isSeparator, bool isActive, bool isHighlighted,
                           bool isTicked, bool hasSubMenu, const juce::String& text,
                           const juce::String& shortcutKeyText,
                           const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawScrollbar(juce::Graphics& g, juce::ScrollBar& scrollbar, int x, int y,
                       int width, int height, bool isScrollbarVertical, int thumbStartPosition,
                       int thumbSize, bool isMouseOver, bool isMouseDown) override;
    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;
    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

private:
    bool realistic = false;
};

// Animated granular particle circle: white background, turquoise lines and
// particles. Dragging inside it is an XY control: X = grain position,
// Y = density.
class GranularCircle : public juce::Component, private juce::Timer
{
public:
    GranularCircle(JzareAudioProcessor& p, juce::AudioProcessorValueTreeState& vts);
    void setRealistic(bool shouldBeRealistic) { realistic = shouldBeRealistic; repaint(); }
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
    bool realistic = false;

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

// Load splash: the Jzare logo centred on the same white background as the
// rest of the UI, fading out smoothly into the normal interface. It is a
// child component added last, so it paints above the controls while it is
// visible — never a bordered box, never a dark overlay.
class LogoSplash : public juce::Component
{
public:
    LogoSplash() = default;
    void setLogoImage(juce::Image image) { logoImage = image; }
    void setSplashAlpha(float alpha) { splashAlpha = alpha; repaint(); }
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colours::white.withAlpha(splashAlpha));
        if (logoImage.isValid())
        {
            const float size = static_cast<float>(juce::jmin(getWidth(), getHeight())) * 0.52f;
            const float x = (static_cast<float>(getWidth()) - size) * 0.5f;
            const float y = (static_cast<float>(getHeight()) - size) * 0.5f;
            g.setOpacity(splashAlpha);
            g.drawImage(logoImage, juce::Rectangle<float>(x, y, size, size),
                        juce::RectanglePlacement::centred, true);
        }
    }

private:
    juce::Image logoImage;
    float splashAlpha = 1.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LogoSplash)
};

// All controls live in this fixed-design-size content component
// (1020 x 1112). The editor below puts it inside a scrollable viewport,
// so on a laptop screen nothing is cut off: a white/turquoise scroll bar
// and the mouse wheel reach every option.
class JzareEditorContent : public juce::Component, private juce::Timer
{
public:
    JzareEditorContent(JzareAudioProcessor&, juce::AudioProcessorValueTreeState&);
    ~JzareEditorContent() override = default;
    void setRealisticStyle(bool shouldBeRealistic);
    bool isRealisticStyle() const { return realisticStyle; }
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    juce::Image loadLogoImage();
    void updateTrackLabel();

    bool realisticStyle = false;
    JzareAudioProcessor& processor;
    juce::AudioProcessorValueTreeState& parameters;

    // Integrated logo: turquoise logo with its near-white background keyed
    // out to transparency, so it blends into the UI instead of looking
    // pasted on top of it.
    juce::Image logoImage;
    LogoSplash logoSplash;
    float splashAlpha = 1.0f;
    int splashTickCount = 0;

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
    // Footer at the bottom of the editor: the Jzare name with a small
    // credit line next to it, in small grey letters.
    juce::Label footerNameLabel;
    juce::Label footerCreditLabel;
    // Small header section showing the host track this instance is on.
    juce::Label trackLabel;
    juce::String lastTrackText;
    juce::Label circleTitleLabel;
    juce::Label morphTitleLabel;
    juce::Label characterTitleLabel;
    juce::Label lfo1TitleLabel;
    juce::Label lfo2TitleLabel;
    juce::Label modTitleLabel;
    juce::Label grainsTitleLabel;
    juce::Label presetTitleLabel;
    juce::Label scaleTitleLabel;
    juce::Label stretchTitleLabel;
    juce::Label modMatrixTitleLabel;
    juce::Label lfo1DestLabel;
    juce::Label lfo2DestLabel;
    juce::Label modMatrixNoteLabel;

    GranularCircle granularCircle;
    MorphControl morphControl;

    std::unique_ptr<juce::ComboBox> lfo1WaveBox;
    std::unique_ptr<juce::ComboBox> lfo2WaveBox;
    std::unique_ptr<juce::ComboBox> presetBox;
    std::unique_ptr<juce::ComboBox> keyBox;
    std::unique_ptr<juce::ComboBox> scaleBox;
    std::unique_ptr<juce::ComboBox> stretchBox;
    std::unique_ptr<juce::ComboBox> lfo1DestBox;
    std::unique_ptr<juce::ComboBox> lfo2DestBox;
    std::unique_ptr<juce::ToggleButton> lfo1SyncButton;
    std::unique_ptr<juce::ToggleButton> lfo2SyncButton;

    void applyPreset(int index);
    void addControl(const juce::String& parameterId, const juce::String& labelText);
    void addExtraControl(const juce::String& parameterId, const juce::String& labelText);
    void styleRotary(juce::Slider& slider);
    void styleLabel(juce::Label& label, const juce::String& text, float fontSize = 13.0f);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JzareEditorContent)
};

// Resizable editor shell: a fixed top bar with the Minimalista/Realista
// switch (always visible, even while scrolled) and a scrollable viewport
// holding the content above.
class JzareAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    JzareAudioProcessorEditor(JzareAudioProcessor&, juce::AudioProcessorValueTreeState&);
    ~JzareAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyStyle(bool shouldBeRealistic);

    JzareLookAndFeel lookAndFeel;
    juce::AudioProcessorValueTreeState& parameters;
    JzareEditorContent content;
    juce::Viewport viewport;
    juce::Label styleLabel;
    juce::TextButton styleButton;
    bool realisticStyle = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JzareAudioProcessorEditor)
};
