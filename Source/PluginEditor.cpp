#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

void ShifterKnobLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                               int x, int y, int width, int height,
                                               float sliderPosProportional,
                                               float rotaryStartAngle,
                                               float rotaryEndAngle,
                                               juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;

    const float arcRadius  = radius - 8.0f;
    const float knobRadius = radius * 0.72f;
    const float angle      = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // 1. Subtle outer arc track (gray)
    juce::Path bgArc;
    bgArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xFF9EA2A8));
    g.strokePath (bgArc, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // 2. Active fiery orange-red arc segment (from start to value)
    if (sliderPosProportional > 0.002f)
    {
        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                              rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xFFE04527));
        g.strokePath (valArc, juce::PathStrokeType (4.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3. Drop shadow cast onto brushed aluminum
    {
        juce::DropShadow shadow (juce::Colours::black.withAlpha (0.42f), 22, { 0, 10 });
        juce::Path shadowPath;
        shadowPath.addEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
        shadow.drawForPath (g, shadowPath);
    }

    // 4. Machined chrome outer bezel
    {
        juce::ColourGradient chromeGrad (juce::Colour (0xFFF4F6F8), centre.x - knobRadius * 0.6f, centre.y - knobRadius * 0.8f,
                                         juce::Colour (0xFF6B7076), centre.x + knobRadius * 0.6f, centre.y + knobRadius * 0.8f,
                                         false);
        chromeGrad.addColour (0.28, juce::Colour (0xFFDDE1E6));
        chromeGrad.addColour (0.52, juce::Colour (0xFF8C9299));
        chromeGrad.addColour (0.78, juce::Colour (0xFFE2E5E9));
        g.setGradientFill (chromeGrad);
        g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
    }

    // Thin dark bevel groove inside chrome ring
    const float innerR = knobRadius - 5.2f;
    g.setColour (juce::Colour (0xFF2B2E33));
    g.fillEllipse (centre.x - innerR - 1.2f, centre.y - innerR - 1.2f, (innerR + 1.2f) * 2.0f, (innerR + 1.2f) * 2.0f);

    // 5. Deep glossy obsidian circular cap
    {
        juce::ColourGradient faceGrad (juce::Colour (0xFF22252A), centre.x, centre.y - innerR,
                                       juce::Colour (0xFF0A0B0D), centre.x, centre.y + innerR,
                                       false);
        g.setGradientFill (faceGrad);
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

        // Subtle glass sheen arc near top
        g.setColour (juce::Colours::white.withAlpha (0.045f));
        g.fillEllipse (centre.x - innerR * 0.78f, centre.y - innerR * 0.90f, innerR * 1.56f, innerR * 0.95f);
    }

    // 6. Rotating white indicator tick
    {
        const float tickOuter = innerR - 8.0f;
        const float tickInner = innerR - 22.0f;
        const float sinA = std::sin (angle);
        const float cosA = -std::cos (angle);

        juce::Line<float> tick (centre.x + sinA * tickInner,
                                centre.y + cosA * tickInner,
                                centre.x + sinA * tickOuter,
                                centre.y + cosA * tickOuter);
        g.setColour (juce::Colour (0xFFF4F6F8));
        g.drawLine (tick, 3.6f);
    }

    // 7. Crisp digital value readout centered inside knob
    const float val = static_cast<float> (slider.getValue());
    const juce::String valueStr = juce::String (val, 1);

    g.setColour (juce::Colour (0xFFF2F4F7));
    g.setFont (juce::FontOptions (knobRadius * 0.44f, juce::Font::plain));
    g.drawFittedText (valueStr,
                      juce::Rectangle<int> ((int) (centre.x - innerR), (int) (centre.y - 16),
                                            (int) (innerR * 2.0f), 32),
                      juce::Justification::centred, 1);

    g.setColour (juce::Colour (0xFF9EA4AC));
    g.setFont (juce::FontOptions (11.5f, juce::Font::plain));
    g.drawText ("%",
                juce::Rectangle<int> ((int) (centre.x - 40), (int) (centre.y + 18), 80, 18),
                juce::Justification::centred, false);
}

AdidDeReverbAudioProcessorEditor::AdidDeReverbAudioProcessorEditor (AdidDeReverbAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Load recolored dark-graphite Adid logo from BinaryData
    logoImage = juce::ImageCache::getFromMemory (BinaryData::adidlogodark_png,
                                                 BinaryData::adidlogodark_pngSize);

    auto setupKnob = [this] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel (&knobLAF);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
        addAndMakeVisible (s);
    };

    setupKnob (dereverbSlider);
    setupKnob (focusSlider);

    dereverbAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "dereverb", dereverbSlider);
    focusAttachment    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "focus", focusSlider);

    // Center hardware MODE toggle button (VOICE <-> INST / ACORDEON)
    modeButton.setClickingTogglesState (false);
    modeButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    modeButton.setColour (juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
    modeButton.setColour (juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
    modeButton.setColour (juce::TextButton::textColourOnId, juce::Colours::transparentBlack);
    modeButton.setAlpha (0.0f);
    modeButton.onClick = [this]
    {
        if (auto* param = audioProcessor.apvts.getParameter ("mode"))
        {
            const float current = param->getValue();
            const float next = (current < 0.5f) ? 1.0f : 0.0f;
            param->beginChangeGesture();
            param->setValueNotifyingHost (next);
            param->endChangeGesture();
        }
        updateModeButtonVisuals();
        repaint();
    };
    addAndMakeVisible (modeButton);

    setSize (860, 440);
    buildBrushedMetalTexture (getWidth(), getHeight());
    updateModeButtonVisuals();
    startTimerHz (24);
}

AdidDeReverbAudioProcessorEditor::~AdidDeReverbAudioProcessorEditor()
{
    stopTimer();
    dereverbSlider.setLookAndFeel (nullptr);
    focusSlider.setLookAndFeel (nullptr);
}

void AdidDeReverbAudioProcessorEditor::buildBrushedMetalTexture (int width, int height)
{
    brushedMetalBg = juce::Image (juce::Image::ARGB, width, height, true);
    juce::Graphics g (brushedMetalBg);

    // Vertical soft aluminum lighting gradient (matches Cymatics Shifter faceplate)
    juce::ColourGradient baseGrad (juce::Colour (0xFFE9ECEF), 0.0f, 0.0f,
                                   juce::Colour (0xFFCBD0D6), 0.0f, (float) height,
                                   false);
    baseGrad.addColour (0.18, juce::Colour (0xFFF0F2F4));
    baseGrad.addColour (0.55, juce::Colour (0xFFDDE1E6));
    baseGrad.addColour (0.86, juce::Colour (0xFFCFD4DA));
    g.setGradientFill (baseGrad);
    g.fillAll();

    // Fine horizontal brushed grain lines
    juce::Random rng (20261228);
    for (int y = 0; y < height; ++y)
    {
        const float n = rng.nextFloat();
        if (n > 0.5f)
            g.setColour (juce::Colours::white.withAlpha ((n - 0.5f) * 0.085f));
        else
            g.setColour (juce::Colours::black.withAlpha ((0.5f - n) * 0.055f));

        g.drawHorizontalLine (y, 0.0f, (float) width);
    }

    // Subtle specular sheen across left-center
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.20f), width * 0.25f, 0.0f,
                                juce::Colours::transparentWhite, width * 0.85f, height * 0.7f,
                                false);
    g.setGradientFill (sheen);
    g.fillAll();

    // Machined outer bezel side rails
    g.setColour (juce::Colour (0xFF3E4349));
    g.fillRect (0, 0, 14, height);
    g.fillRect (width - 14, 0, 14, height);

    g.setColour (juce::Colour (0xFFB5BAC0));
    g.fillRect (14, 0, 4, height);
    g.fillRect (width - 18, 0, 4, height);

    // Top highlight edge
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.fillRect (18, 0, width - 36, 3);
    g.setColour (juce::Colours::black.withAlpha (0.14f));
    g.fillRect (18, 3, width - 36, 2);

    // Recessed horizontal divider groove above bottom telemetry bar
    const int barY = height - 48;
    g.setColour (juce::Colours::black.withAlpha (0.16f));
    g.fillRect (18, barY, width - 36, 1);
    g.setColour (juce::Colours::white.withAlpha (0.65f));
    g.fillRect (18, barY + 1, width - 36, 1);

    // Slightly darker brushed bottom strip
    g.setColour (juce::Colour (0xFF1F2328).withAlpha (0.04f));
    g.fillRect (18, barY + 2, width - 36, 46);
}

void AdidDeReverbAudioProcessorEditor::updateModeButtonVisuals()
{
    const bool instMode = (audioProcessor.apvts.getRawParameterValue ("mode")->load() >= 0.5f);
    modeButton.setTooltip (instMode
        ? "Modo INST: optimizado para acordeon e instrumentos"
        : "Modo VOICE: optimizado para voces y dialogos");
}

void AdidDeReverbAudioProcessorEditor::timerCallback()
{
    const float targetGr = audioProcessor.getGainReductionDb();
    displayedReductionDb += 0.25f * (targetGr - displayedReductionDb);
    repaint (0, getHeight() - 50, getWidth(), 50);
}

void AdidDeReverbAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (brushedMetalBg.isValid())
        g.drawImageAt (brushedMetalBg, 0, 0);

    const int w = getWidth();
    const int h = getHeight();

    // Top-center recolored Adid accordion logo (laser-etched graphite look)
    if (logoImage.isValid())
    {
        const juce::Rectangle<float> logoArea ((w - 76.0f) * 0.5f, 18.0f, 76.0f, 64.0f);
        g.setOpacity (0.88f);
        g.drawImage (logoImage, logoArea, juce::RectanglePlacement::centred);
        g.setOpacity (1.0f);
    }

    // Main title: DEREVERB (wide-tracked graphite typography like SHIFTER)
    g.setColour (juce::Colour (0xFF2E3238));
    g.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::plain)).withExtraKerningFactor (0.38f));
    g.drawText ("DEREVERB", 0, 82, w, 34, juce::Justification::centred, false);

    // Subtle subtitle
    const bool instMode = (audioProcessor.apvts.getRawParameterValue ("mode")->load() >= 0.5f);

    // Draw Center Circular Hardware Button (matches LINK button in Shifter reference)
    {
        const auto btnBounds = modeButton.getBounds().toFloat();
        const auto centre = btnBounds.getCentre();
        const float r = btnBounds.getWidth() * 0.5f;

        // Shadow
        juce::DropShadow shadow (juce::Colours::black.withAlpha (0.38f), 14, { 0, 6 });
        juce::Path sp;
        sp.addEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        shadow.drawForPath (g, sp);

        // Chrome bezel
        juce::ColourGradient cg (juce::Colour (0xFFF2F4F6), centre.x - r * 0.6f, centre.y - r * 0.8f,
                                 juce::Colour (0xFF6A6F75), centre.x + r * 0.6f, centre.y + r * 0.8f, false);
        g.setGradientFill (cg);
        g.fillEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);

        // Dark cap
        const float innerR = r - 4.2f;
        juce::ColourGradient dg (juce::Colour (0xFF23262B), centre.x, centre.y - innerR,
                                 juce::Colour (0xFF0B0C0E), centre.x, centre.y + innerR, false);
        g.setGradientFill (dg);
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

        // Subtle orange active ring accent when INST (Accordion) mode is engaged
        if (instMode)
        {
            g.setColour (juce::Colour (0xFFE04527).withAlpha (0.85f));
            g.drawEllipse (centre.x - innerR + 3.0f, centre.y - innerR + 3.0f,
                           (innerR - 3.0f) * 2.0f, (innerR - 3.0f) * 2.0f, 1.8f);
        }

        // Crisp text icon inside center button
        g.setColour (juce::Colour (0xFFF0F2F5));
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)).withExtraKerningFactor (0.12f));
        g.drawText (instMode ? "INST" : "VOICE",
                    btnBounds.toNearestInt(),
                    juce::Justification::centred, false);
    }

    // Labels beneath knobs & center button
    g.setColour (juce::Colour (0xFF3E434A));
    g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::plain)).withExtraKerningFactor (0.28f));

    const auto leftC  = dereverbSlider.getBounds().getCentreX();
    const auto midC   = modeButton.getBounds().getCentreX();
    const auto rightC = focusSlider.getBounds().getCentreX();

    g.drawText ("DEREVERB", leftC - 80, 344, 160, 22, juce::Justification::centred, false);
    g.drawText (instMode ? "ACORDEON / INST" : "VOZ / DIALOGO",
                midC - 90, 294, 180, 22, juce::Justification::centred, false);
    g.drawText ("FOCUS", rightC - 80, 344, 160, 22, juce::Justification::centred, false);

    // Bottom technical status bar (exact Shifter layout)
    const double sr = audioProcessor.getCurrentSampleRateHz();
    const int latencySmp = AdidDeReverbAudioProcessor::fftSize;
    const double latencyMs = (sr > 0.0) ? (static_cast<double> (latencySmp) * 1000.0 / sr) : 21.3;

    const int textY = h - 36;
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::plain)).withExtraKerningFactor (0.16f));
    g.setColour (juce::Colour (0xFF2E3238));

    const juce::String latencyText = "LATENCY  " + juce::String (latencySmp)
                                   + " SMP  " + juce::String::fromUTF8 ("\xC2\xB7") + "  "
                                   + juce::String (latencyMs, 1) + " MS";
    g.drawText (latencyText, 36, textY, 340, 24, juce::Justification::centredLeft, false);

    // Center live gain reduction meter text
    const juce::String grText = "GR  " + juce::String (displayedReductionDb, 1) + " DB";
    g.setColour (displayedReductionDb < -0.5f ? juce::Colour (0xFFD13D22) : juce::Colour (0xFF5A6068));
    g.drawText (grText, (w - 160) / 2, textY, 160, 24, juce::Justification::centred, false);

    // Right host sample rate
    g.setColour (juce::Colour (0xFF2E3238));
    const juce::String srText = juce::String (sr * 0.001, 1) + " KHZ";
    g.drawText (srText, w - 186, textY, 150, 24, juce::Justification::centredRight, false);
}

void AdidDeReverbAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int knobSize = 204;
    const int knobY = 132;

    dereverbSlider.setBounds (w / 2 - 285 - knobSize / 2, knobY, knobSize, knobSize);
    focusSlider.setBounds    (w / 2 + 285 - knobSize / 2, knobY, knobSize, knobSize);

    const int btnSize = 86;
    modeButton.setBounds ((w - btnSize) / 2, knobY + (knobSize - btnSize) / 2 - 2, btnSize, btnSize);
}
