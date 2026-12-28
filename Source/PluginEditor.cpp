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

    const float arcRadius  = radius - 10.0f;
    const float knobRadius = radius * 0.69f;
    const float angle      = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const float sideX      = static_cast<float> (slider.getProperties().getWithDefault ("sideOffsetX", 0.0));
    const float sideY      = 6.5f;

    // 1. Recessed outer arc groove on brushed aluminum
    {
        juce::Path bgHighlight;
        bgHighlight.addCentredArc (centre.x, centre.y + 1.0f, arcRadius, arcRadius, 0.0f,
                                   rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.strokePath (bgHighlight, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                             rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xFF8E939A));
        g.strokePath (bgArc, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 2. Active glowing 3D orange-red arc segment
    if (sliderPosProportional > 0.002f)
    {
        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                              rotaryStartAngle, angle, true);

        g.setColour (juce::Colour (0xFFE64626).withAlpha (0.28f));
        g.strokePath (valArc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour (juce::Colour (0xFFE04222));
        g.strokePath (valArc, juce::PathStrokeType (4.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour (juce::Colour (0xFFFF8A6B).withAlpha (0.45f));
        g.strokePath (valArc, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3. Multi-layer 3D cast shadows angled outward & downward
    {
        juce::Path basePath;
        basePath.addEllipse (centre.x + sideX * 0.75f - knobRadius,
                             centre.y + sideY * 0.85f - knobRadius,
                             knobRadius * 2.0f, knobRadius * 2.0f);

        juce::DropShadow wideShadow (juce::Colours::black.withAlpha (0.30f), 34, { (int) (sideX * 0.7f), 20 });
        wideShadow.drawForPath (g, basePath);

        juce::DropShadow tightShadow (juce::Colours::black.withAlpha (0.44f), 14, { (int) (sideX * 0.45f), 10 });
        tightShadow.drawForPath (g, basePath);

        juce::DropShadow contactShadow (juce::Colours::black.withAlpha (0.52f), 5, { (int) (sideX * 0.25f), 4 });
        contactShadow.drawForPath (g, basePath);
    }

    // 4. True 3D extruded cylindrical brushed-chrome side wall
    {
        const int slices = 14;
        for (int s = slices; s >= 1; --s)
        {
            const float t  = static_cast<float> (s) / static_cast<float> (slices);
            const float ox = sideX * t;
            const float oy = sideY * t;

            const float shade = 0.55f + 0.45f * std::sin (t * juce::MathConstants<float>::pi);
            juce::Colour topC = juce::Colour::fromFloatRGBA (0.86f * shade, 0.88f * shade, 0.90f * shade, 1.0f);
            juce::Colour botC = juce::Colour::fromFloatRGBA (0.20f * shade, 0.22f * shade, 0.25f * shade, 1.0f);

            juce::ColourGradient barrelGrad (topC, centre.x + ox - knobRadius * 0.5f, centre.y + oy - knobRadius,
                                             botC, centre.x + ox + knobRadius * 0.5f, centre.y + oy + knobRadius,
                                             false);
            barrelGrad.addColour (0.28, juce::Colour::fromFloatRGBA (0.94f * shade, 0.95f * shade, 0.97f * shade, 1.0f));
            barrelGrad.addColour (0.55, juce::Colour::fromFloatRGBA (0.42f * shade, 0.45f * shade, 0.49f * shade, 1.0f));
            barrelGrad.addColour (0.78, juce::Colour::fromFloatRGBA (0.76f * shade, 0.78f * shade, 0.81f * shade, 1.0f));

            g.setGradientFill (barrelGrad);
            g.fillEllipse (centre.x + ox - knobRadius,
                           centre.y + oy - knobRadius,
                           knobRadius * 2.0f,
                           knobRadius * 2.0f);
        }

        g.setColour (juce::Colours::black.withAlpha (0.28f));
        g.drawEllipse (centre.x + sideX - knobRadius,
                       centre.y + sideY - knobRadius,
                       knobRadius * 2.0f,
                       knobRadius * 2.0f, 1.4f);
    }

    // 5. Raised 3D machined chrome top bevel collar
    {
        juce::ColourGradient chromeGrad (juce::Colour (0xFFFFFFFF), centre.x - knobRadius * 0.4f, centre.y - knobRadius,
                                         juce::Colour (0xFF60656C), centre.x + knobRadius * 0.4f, centre.y + knobRadius,
                                         false);
        chromeGrad.addColour (0.18, juce::Colour (0xFFE6E9ED));
        chromeGrad.addColour (0.45, juce::Colour (0xFF9BA1A8));
        chromeGrad.addColour (0.68, juce::Colour (0xFFD8DCE1));
        chromeGrad.addColour (0.88, juce::Colour (0xFF757A82));
        g.setGradientFill (chromeGrad);
        g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);
    }

    const float bezelStep = knobRadius - 5.0f;
    g.setColour (juce::Colour (0xFF4A4F56));
    g.fillEllipse (centre.x - bezelStep - 2.0f, centre.y - bezelStep - 2.0f,
                   (bezelStep + 2.0f) * 2.0f, (bezelStep + 2.0f) * 2.0f);

    const float innerR = knobRadius - 6.8f;
    g.setColour (juce::Colour (0xFF0A0B0D));
    g.fillEllipse (centre.x - innerR - 0.8f, centre.y - innerR - 0.8f,
                   (innerR + 0.8f) * 2.0f, (innerR + 0.8f) * 2.0f);

    // 6. Deep curved glossy obsidian glass display face
    {
        juce::ColourGradient faceGrad (juce::Colour (0xFF282C33), centre.x, centre.y - innerR,
                                       juce::Colour (0xFF060708), centre.x, centre.y + innerR,
                                       false);
        faceGrad.addColour (0.48, juce::Colour (0xFF14161A));
        faceGrad.addColour (0.80, juce::Colour (0xFF0B0C0F));
        g.setGradientFill (faceGrad);
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawEllipse (centre.x - innerR + 1.5f, centre.y - innerR + 1.5f,
                       (innerR - 1.5f) * 2.0f, (innerR - 1.5f) * 2.0f, 3.0f);

        juce::Path sheenClip;
        sheenClip.addEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);
        g.saveState();
        g.reduceClipRegion (sheenClip);

        juce::ColourGradient glassSheen (juce::Colours::white.withAlpha (0.14f), centre.x, centre.y - innerR,
                                         juce::Colours::transparentWhite, centre.x, centre.y - innerR * 0.05f,
                                         false);
        g.setGradientFill (glassSheen);
        g.fillEllipse (centre.x - innerR * 0.92f, centre.y - innerR * 0.96f,
                       innerR * 1.84f, innerR * 1.05f);

        juce::ColourGradient bounce (juce::Colours::white.withAlpha (0.06f), centre.x, centre.y + innerR,
                                     juce::Colours::transparentWhite, centre.x, centre.y + innerR * 0.55f,
                                     false);
        g.setGradientFill (bounce);
        g.fillEllipse (centre.x - innerR * 0.72f, centre.y + innerR * 0.45f,
                       innerR * 1.44f, innerR * 0.65f);
        g.restoreState();
    }

    // 7. Crisp 3D rotating white indicator tick
    {
        const float tickOuter = innerR - 8.0f;
        const float tickInner = innerR - 23.0f;
        const float sinA = std::sin (angle);
        const float cosA = -std::cos (angle);

        juce::Line<float> tickShadow (centre.x + sinA * tickInner,
                                      centre.y + cosA * tickInner + 1.2f,
                                      centre.x + sinA * tickOuter,
                                      centre.y + cosA * tickOuter + 1.2f);
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.drawLine (tickShadow, 4.0f);

        juce::Line<float> tick (centre.x + sinA * tickInner,
                                centre.y + cosA * tickInner,
                                centre.x + sinA * tickOuter,
                                centre.y + cosA * tickOuter);
        g.setColour (juce::Colour (0xFFF8FAFC));
        g.drawLine (tick, 3.6f);
    }

    // 8. Crisp floating digital readout centered inside glass
    const float val = static_cast<float> (slider.getValue());
    const juce::String valueStr = juce::String (val, 1);

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.setFont (juce::FontOptions (knobRadius * 0.44f, juce::Font::plain));
    g.drawFittedText (valueStr,
                      juce::Rectangle<int> ((int) (centre.x - innerR), (int) (centre.y - 15),
                                            (int) (innerR * 2.0f), 32),
                      juce::Justification::centred, 1);

    g.setColour (juce::Colour (0xFFF4F6F9));
    g.drawFittedText (valueStr,
                      juce::Rectangle<int> ((int) (centre.x - innerR), (int) (centre.y - 16),
                                            (int) (innerR * 2.0f), 32),
                      juce::Justification::centred, 1);

    g.setColour (juce::Colour (0xFF9EA5AE));
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::plain)).withExtraKerningFactor (0.12f));
    g.drawText ("%",
                juce::Rectangle<int> ((int) (centre.x - 40), (int) (centre.y + 18), 80, 18),
                juce::Justification::centred, false);
}

AdidDeReverbAudioProcessorEditor::AdidDeReverbAudioProcessorEditor (AdidDeReverbAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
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
        faceplate.addAndMakeVisible (s);
    };

    setupKnob (dereverbSlider);
    setupKnob (focusSlider);

    dereverbSlider.getProperties().set ("sideOffsetX", -10.5);
    focusSlider.getProperties().set    ("sideOffsetX",  10.5);

    dereverbAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "dereverb", dereverbSlider);
    focusAttachment    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "focus", focusSlider);

    // Presence horizontal slider (transparent interactive overlay drawn cleanly in paintFaceplate)
    presenceSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    presenceSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    presenceSlider.setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack);
    presenceSlider.setColour (juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
    presenceSlider.setColour (juce::Slider::thumbColourId, juce::Colours::transparentBlack);
    presenceSlider.setTooltip ("PRESENCE: devuelve aire y claridad a la voz o acordeon (50% = neutral)");
    presenceSlider.onValueChange = [this] { faceplate.repaint (420, 444, 410, 58); };
    faceplate.addAndMakeVisible (presenceSlider);
    presenceAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "presence", presenceSlider);

    auto setupHiddenBtn = [this] (juce::TextButton& b, const juce::String& tip, std::function<void()> cb)
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        b.setColour (juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
        b.setColour (juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::transparentBlack);
        b.setAlpha (0.0f);
        b.setTooltip (tip);
        b.onClick = std::move (cb);
        faceplate.addAndMakeVisible (b);
    };

    setupHiddenBtn (voiceModeBtn,      "Modo VOICE: limpieza equilibrada para voces y dialogos", [this] { setMode (0); });
    setupHiddenBtn (instModeBtn,       "Modo INST: optimizado para acordeon e instrumentos",       [this] { setMode (1); });
    setupHiddenBtn (deepModeBtn,       "Modo DEEP: reduccion mas fuerte para cuartos muy vivos",  [this] { setMode (2); });
    setupHiddenBtn (singleAnalysisBtn, "Analisis SINGLE: mono/vinculado ideal para voz centrada", [this] { setAnalysisMode (0); });
    setupHiddenBtn (stereoAnalysisBtn, "Analisis STEREO: canales L/R independientes",             [this] { setAnalysisMode (1); });
    setupHiddenBtn (presetButton,      "Presets profesionales para voces y acordeon",             [this] { showPresetMenu(); });
    setupHiddenBtn (scaleButton,       "Tamano de la interfaz (hasta 200%)",                      [this] { showScaleMenu(); });

    faceplate.setSize (kBaseWidth, kBaseHeight);
    addAndMakeVisible (faceplate);

    buildBrushedMetalTexture (kBaseWidth, kBaseHeight);
    setResizable (true, false);
    setResizeLimits (juce::roundToInt (kBaseWidth * 0.75f),
                     juce::roundToInt (kBaseHeight * 0.75f),
                     juce::roundToInt (kBaseWidth * 2.0f),
                     juce::roundToInt (kBaseHeight * 2.0f));
    getConstrainer()->setFixedAspectRatio (static_cast<double> (kBaseWidth) / static_cast<double> (kBaseHeight));
    applyUiScale (audioProcessor.getUiScale());
    startTimerHz (30);
}

AdidDeReverbAudioProcessorEditor::~AdidDeReverbAudioProcessorEditor()
{
    stopTimer();
    dereverbSlider.setLookAndFeel (nullptr);
    focusSlider.setLookAndFeel (nullptr);
}

void AdidDeReverbAudioProcessorEditor::setAnalysisMode (int idx)
{
    if (auto* param = audioProcessor.apvts.getParameter ("analysis"))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (idx == 1 ? 1.0f : 0.0f);
        param->endChangeGesture();
    }
    faceplate.repaint();
}

void AdidDeReverbAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Voz Estudio Limpia",  true, currentPresetIdx == 1);
    menu.addItem (2, "Voz Cuarto Vivo",     true, currentPresetIdx == 2);
    menu.addSeparator();
    menu.addItem (3, "Acordeon Tipico",     true, currentPresetIdx == 3);
    menu.addItem (4, "Acordeon en Vivo",    true, currentPresetIdx == 4);
    menu.addSeparator();
    menu.addItem (5, "Limpieza Profunda",   true, currentPresetIdx == 5);
    menu.addItem (6, "Natural / Sutil",     true, currentPresetIdx == 6);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetButton),
                        [safeThis = juce::Component::SafePointer<AdidDeReverbAudioProcessorEditor> (this)] (int result)
                        {
                            if (safeThis != nullptr && result >= 1 && result <= 6)
                                safeThis->applyPreset (result);
                        });
}

void AdidDeReverbAudioProcessorEditor::applyPreset (int presetId)
{
    struct PresetDef { int mode; float dereverb; float focus; float presence; int analysis; };
    PresetDef p { 0, 45.0f, 50.0f, 50.0f, 0 };

    switch (presetId)
    {
        case 1: p = { 0, 38.0f, 48.0f, 56.0f, 0 }; break; // Voz Estudio Limpia
        case 2: p = { 0, 62.0f, 64.0f, 62.0f, 0 }; break; // Voz Cuarto Vivo
        case 3: p = { 1, 30.0f, 58.0f, 54.0f, 1 }; break; // Acordeon Tipico
        case 4: p = { 1, 48.0f, 66.0f, 60.0f, 1 }; break; // Acordeon en Vivo
        case 5: p = { 2, 75.0f, 80.0f, 65.0f, 0 }; break; // Limpieza Profunda
        case 6: p = { 0, 20.0f, 40.0f, 50.0f, 0 }; break; // Natural / Sutil
        default: break;
    }

    currentPresetIdx = presetId;

    auto setParam = [this] (const char* id, float rawVal)
    {
        if (auto* param = audioProcessor.apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (rawVal));
            param->endChangeGesture();
        }
    };

    setParam ("mode",     static_cast<float> (p.mode));
    setParam ("dereverb", p.dereverb);
    setParam ("focus",    p.focus);
    setParam ("presence", p.presence);
    setParam ("analysis", static_cast<float> (p.analysis));

    dereverbSlider.repaint();
    focusSlider.repaint();
    presenceSlider.repaint();
    faceplate.repaint();
}

void AdidDeReverbAudioProcessorEditor::setMode (int modeIdx)
{
    const int clamped = juce::jlimit (0, 2, modeIdx);
    if (auto* param = audioProcessor.apvts.getParameter ("mode"))
    {
        const float norm = static_cast<float> (clamped) / 2.0f;
        param->beginChangeGesture();
        param->setValueNotifyingHost (norm);
        param->endChangeGesture();
    }

    // Automatically apply smart preset values to DEREVERB & FOCUS knobs when switching mode
    // (user can still freely fine-tune either knob afterwards!)
    float presetDeReverb = 45.0f;
    float presetFocus    = 50.0f;

    if (clamped == 1) // INST (Acordeon / Instrumentos)
    {
        presetDeReverb = 32.0f;
        presetFocus    = 60.0f;
    }
    else if (clamped == 2) // DEEP (Sala muy viva / Profundo)
    {
        presetDeReverb = 72.0f;
        presetFocus    = 78.0f;
    }

    if (auto* drParam = audioProcessor.apvts.getParameter ("dereverb"))
    {
        drParam->beginChangeGesture();
        drParam->setValueNotifyingHost (drParam->convertTo0to1 (presetDeReverb));
        drParam->endChangeGesture();
    }
    if (auto* fcParam = audioProcessor.apvts.getParameter ("focus"))
    {
        fcParam->beginChangeGesture();
        fcParam->setValueNotifyingHost (fcParam->convertTo0to1 (presetFocus));
        fcParam->endChangeGesture();
    }

    dereverbSlider.repaint();
    focusSlider.repaint();
    faceplate.repaint();
}

void AdidDeReverbAudioProcessorEditor::buildBrushedMetalTexture (int width, int height)
{
    brushedMetalBg = juce::Image (juce::Image::ARGB, width, height, true);
    juce::Graphics g (brushedMetalBg);

    // Soft studio overhead satin aluminum gradient (clean edge-to-edge, NO dark side borders)
    juce::ColourGradient baseGrad (juce::Colour (0xFFF2F4F6), 0.0f, 0.0f,
                                   juce::Colour (0xFFC0C5CB), 0.0f, (float) height,
                                   false);
    baseGrad.addColour (0.15, juce::Colour (0xFFF5F7F9));
    baseGrad.addColour (0.50, juce::Colour (0xFFE2E5E9));
    baseGrad.addColour (0.80, juce::Colour (0xFFCFD4DA));
    g.setGradientFill (baseGrad);
    g.fillAll();

    // Multi-frequency satin anodized horizontal brushing
    juce::Random rng (20261228);
    for (int y = 0; y < height; ++y)
    {
        const float micro = rng.nextFloat();
        const float band  = 0.5f + 0.5f * std::sin (static_cast<float> (y) * 0.21f + rng.nextFloat() * 0.35f);

        if (band > 0.62f)
            g.setColour (juce::Colours::white.withAlpha ((band - 0.62f) * 0.055f));
        else if (band < 0.38f)
            g.setColour (juce::Colours::black.withAlpha ((0.38f - band) * 0.040f));
        g.drawHorizontalLine (y, 0.0f, (float) width);

        if (micro > 0.5f)
            g.setColour (juce::Colours::white.withAlpha ((micro - 0.5f) * 0.072f));
        else
            g.setColour (juce::Colours::black.withAlpha ((0.5f - micro) * 0.048f));
        g.drawHorizontalLine (y, 0.0f, (float) width);
    }

    // Soft radial studio sheen
    juce::ColourGradient radialBloom (juce::Colours::white.withAlpha (0.26f),
                                      width * 0.42f, height * 0.12f,
                                      juce::Colours::transparentWhite,
                                      width * 0.42f, height * 0.90f,
                                      true);
    g.setGradientFill (radialBloom);
    g.fillAll();

    // Diagonal highlight sweep
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.22f), width * 0.20f, -20.0f,
                                juce::Colours::transparentWhite, width * 0.72f, height * 0.85f,
                                false);
    g.setGradientFill (sheen);
    g.fillAll();

    // Subtle soft perimeter vignette only (no dark thick rails)
    juce::ColourGradient leftVig (juce::Colours::black.withAlpha (0.045f), 0.0f, 0.0f,
                                  juce::Colours::transparentWhite, 55.0f, 0.0f, false);
    g.setGradientFill (leftVig);
    g.fillRect (0, 0, 56, height);

    juce::ColourGradient rightVig (juce::Colours::transparentWhite, (float) (width - 55), 0.0f,
                                   juce::Colours::black.withAlpha (0.045f), (float) width, 0.0f, false);
    g.setGradientFill (rightVig);
    g.fillRect (width - 56, 0, 56, height);

    // Thin hairline 3D raised/embossed bevel around frameless satin aluminum plate (NO dark side frames)
    // Bright top & left highlight + subtle darker right & bottom lip creates clean "levantado" relief
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillRect (0, 0, width, 3);
    g.fillRect (0, 0, 3, height);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.fillRect (3, 3, width - 6, 2);
    g.fillRect (3, 3, 2, height - 6);

    g.setColour (juce::Colours::black.withAlpha (0.18f));
    g.fillRect (width - 3, 0, 3, height);
    g.fillRect (0, height - 3, width, 3);
    g.setColour (juce::Colours::black.withAlpha (0.08f));
    g.fillRect (width - 5, 3, 2, height - 6);

    const int barY = height - 48;
    g.setColour (juce::Colours::black.withAlpha (0.20f));
    g.fillRect (0, barY - 1, width, 2);
    g.setColour (juce::Colours::white.withAlpha (0.80f));
    g.fillRect (0, barY + 1, width, 2);

    juce::ColourGradient bottomGrad (juce::Colour (0xFF1F2328).withAlpha (0.03f), 0.0f, (float) barY + 3.0f,
                                     juce::Colour (0xFF1F2328).withAlpha (0.10f), 0.0f, (float) height, false);
    g.setGradientFill (bottomGrad);
    g.fillRect (0, barY + 3, width, height - barY - 3);
}

void AdidDeReverbAudioProcessorEditor::showScaleMenu()
{
    juce::PopupMenu menu;
    const std::array<int, 6> presets { 75, 100, 125, 150, 175, 200 };
    const int currentPct = juce::roundToInt (currentScale * 100.0f);

    for (int pct : presets)
        menu.addItem (pct, juce::String (pct) + "%", true, pct == currentPct);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&scaleButton),
                        [safeThis = juce::Component::SafePointer<AdidDeReverbAudioProcessorEditor> (this)] (int result)
                        {
                            if (safeThis != nullptr && result >= 75 && result <= 200)
                                safeThis->applyUiScale (static_cast<float> (result) / 100.0f);
                        });
}

void AdidDeReverbAudioProcessorEditor::applyUiScale (float newScale)
{
    currentScale = juce::jlimit (0.75f, 2.0f, newScale);
    audioProcessor.setUiScale (currentScale);
    faceplate.setTransform (juce::AffineTransform::scale (currentScale));
    setSize (juce::roundToInt (kBaseWidth * currentScale),
             juce::roundToInt (kBaseHeight * currentScale));
    faceplate.repaint();
}

void AdidDeReverbAudioProcessorEditor::timerCallback()
{
    const float targetGr = audioProcessor.getGainReductionDb();
    displayedReductionDb += 0.25f * (targetGr - displayedReductionDb);
    audioProcessor.getSpectrumSnapshot (liveInputSpec, liveReductionSpec);

    faceplate.repaint (spectrumBounds.expanded (6.0f).toNearestInt());
    faceplate.repaint (0, kBaseHeight - 48, kBaseWidth, 48);
}

void AdidDeReverbAudioProcessorEditor::drawModeButton (juce::Graphics& g,
                                                        juce::Rectangle<float> bounds,
                                                        const juce::String& label,
                                                        bool active)
{
    // Recessed 3D tactile hardware button matching Clarity Vx / Shifter aesthetic
    const float r = 8.0f;
    if (active)
    {
        juce::ColourGradient activeGrad (juce::Colour (0xFF282C33), bounds.getX(), bounds.getY(),
                                         juce::Colour (0xFF0E1014), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (activeGrad);
        g.fillRoundedRectangle (bounds, r);

        // Glowing orange-red active border accent
        g.setColour (juce::Colour (0xFFE64626).withAlpha (0.30f));
        g.drawRoundedRectangle (bounds.expanded (1.2f), r + 1.0f, 3.0f);
        g.setColour (juce::Colour (0xFFE04527));
        g.drawRoundedRectangle (bounds, r, 1.4f);

        // Tiny glowing LED dot
        g.setColour (juce::Colour (0xFFFF6645));
        g.fillEllipse (bounds.getCentreX() - 2.5f, bounds.getY() + 6.0f, 5.0f, 5.0f);

        g.setColour (juce::Colour (0xFFF4F6F9));
    }
    else
    {
        juce::ColourGradient offGrad (juce::Colour (0xFFEAECEF), bounds.getX(), bounds.getY(),
                                      juce::Colour (0xFFD1D6DC), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (offGrad);
        g.fillRoundedRectangle (bounds, r);

        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (bounds, r, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.drawRoundedRectangle (bounds.reduced (1.0f), r - 1.0f, 0.8f);

        g.setColour (juce::Colour (0xFF454A52));
    }

    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)).withExtraKerningFactor (0.14f));
    g.drawText (label,
                bounds.withTrimmedTop (active ? 7.0f : 0.0f).toNearestInt(),
                juce::Justification::centred, false);
}

void AdidDeReverbAudioProcessorEditor::drawSpectrumScreen (juce::Graphics& g,
                                                            juce::Rectangle<float> bounds)
{
    const auto centre = bounds.getCentre();
    const float outerR = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;

    // 1. Deep 3D "submerged" circular tunnel carved into the thick satin aluminum faceplate
    {
        // Wide outer chamfered rim catching bright overhead studio light on bottom-right
        juce::ColourGradient outerLip (juce::Colour (0xFF7D838B), centre.x - outerR * 0.72f, centre.y - outerR * 0.72f,
                                       juce::Colour (0xFFFFFFFF), centre.x + outerR * 0.72f, centre.y + outerR * 0.72f,
                                       false);
        outerLip.addColour (0.35, juce::Colour (0xFFB0B6BE));
        outerLip.addColour (0.68, juce::Colour (0xFFECEFF2));
        g.setGradientFill (outerLip);
        g.fillEllipse (centre.x - outerR - 6.0f, centre.y - outerR - 6.0f,
                       (outerR + 6.0f) * 2.0f, (outerR + 6.0f) * 2.0f);

        // Deep 14-ring stepped cylindrical cavity descending 18px inward
        const int steps = 14;
        for (int i = 0; i < steps; ++i)
        {
            const float t = static_cast<float> (i) / static_cast<float> (steps);
            const float rStep = outerR - t * 17.5f;
            // Darken sharply into the tunnel depth
            const float shade = 0.46f * std::pow (1.0f - t, 1.35f) + 0.04f;

            juce::ColourGradient cavityGrad (
                juce::Colour::fromFloatRGBA (shade * 0.38f, shade * 0.40f, shade * 0.45f, 1.0f),
                centre.x - rStep * 0.65f, centre.y - rStep * 0.85f,
                juce::Colour::fromFloatRGBA (std::min (1.0f, shade * 1.85f),
                                             std::min (1.0f, shade * 1.90f),
                                             std::min (1.0f, shade * 1.98f), 1.0f),
                centre.x + rStep * 0.65f, centre.y + rStep * 0.85f,
                false);
            g.setGradientFill (cavityGrad);
            g.fillEllipse (centre.x - rStep, centre.y - rStep, rStep * 2.0f, rStep * 2.0f);
        }

        // Subtle dark circular machined groove mid-tunnel
        const float grooveR = outerR - 7.5f;
        g.setColour (juce::Colours::black.withAlpha (0.38f));
        g.drawEllipse (centre.x - grooveR, centre.y - grooveR, grooveR * 2.0f, grooveR * 2.0f, 1.2f);
    }

    const float glassR = outerR - 18.0f;
    const auto glassRect = juce::Rectangle<float> (centre.x - glassR, centre.y - glassR,
                                                   glassR * 2.0f, glassR * 2.0f);

    // 2. Deep submerged midnight-blue OLED glass inside the circular well
    {
        juce::ColourGradient bg (juce::Colour (0xFF0A121E), centre.x, centre.y - glassR,
                                 juce::Colour (0xFF04070C), centre.x, centre.y + glassR,
                                 false);
        bg.addColour (0.52, juce::Colour (0xFF0D1726));
        g.setGradientFill (bg);
        g.fillEllipse (glassRect);
    }

    juce::Path clip;
    clip.addEllipse (glassRect);
    g.saveState();
    g.reduceClipRegion (clip);

    // 3. Precision subtle circular & horizontal OLED grid lines
    g.setColour (juce::Colours::white.withAlpha (0.055f));
    g.drawEllipse (centre.x - glassR * 0.68f, centre.y - glassR * 0.68f,
                   glassR * 1.36f, glassR * 1.36f, 0.9f);
    for (int i = 1; i <= 3; ++i)
    {
        const float gy = glassRect.getY() + glassRect.getHeight() * (static_cast<float> (i) / 4.0f);
        g.drawHorizontalLine ((int) gy, glassRect.getX(), glassRect.getRight());
    }

    // 4. Live spectrum input curve (icy cyan-blue) & gain reduction work curve (orange-red from top)
    const int n = AdidDeReverbAudioProcessor::specBands;
    const float padX = 12.0f;
    const float innerW = glassRect.getWidth() - padX * 2.0f;
    const float baseY  = centre.y + glassR * 0.56f;
    const float topY   = centre.y - glassR * 0.56f;
    const float spanH  = baseY - topY;

    juce::Path inPath, inFill, grPath, grFill;
    inFill.startNewSubPath (glassRect.getX() + padX, baseY + 10.0f);
    grFill.startNewSubPath (glassRect.getX() + padX, topY - 10.0f);

    for (int b = 0; b < n; ++b)
    {
        const float x   = glassRect.getX() + padX + (static_cast<float> (b) / static_cast<float> (n - 1)) * innerW;
        const float yIn = baseY - liveInputSpec[(size_t) b] * spanH * 0.92f;
        const float yGr = topY  + liveReductionSpec[(size_t) b] * spanH * 0.72f;

        if (b == 0)
        {
            inPath.startNewSubPath (x, yIn);
            grPath.startNewSubPath (x, yGr);
        }
        else
        {
            inPath.lineTo (x, yIn);
            grPath.lineTo (x, yGr);
        }
        inFill.lineTo (x, yIn);
        grFill.lineTo (x, yGr);
    }

    inFill.lineTo (glassRect.getRight() - padX, baseY + 10.0f);
    inFill.closeSubPath();
    grFill.lineTo (glassRect.getRight() - padX, topY - 10.0f);
    grFill.closeSubPath();

    juce::ColourGradient inGrad (juce::Colour (0xFF42B8FF).withAlpha (0.38f), centre.x, topY,
                                 juce::Colour (0xFF1A5A9A).withAlpha (0.04f), centre.x, baseY, false);
    g.setGradientFill (inGrad);
    g.fillPath (inFill);

    g.setColour (juce::Colour (0xFF6AD0FF).withAlpha (0.92f));
    g.strokePath (inPath, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::ColourGradient grGrad (juce::Colour (0xFFE64626).withAlpha (0.44f), centre.x, topY,
                                 juce::Colour (0xFFE64626).withAlpha (0.04f), centre.x, baseY, false);
    g.setGradientFill (grGrad);
    g.fillPath (grFill);

    g.setColour (juce::Colour (0xFFFF5F3B).withAlpha (0.95f));
    g.strokePath (grPath, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Tiny digital labels inside porthole
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::plain)).withExtraKerningFactor (0.14f));
    g.setColour (juce::Colour (0xFFFF6E4F).withAlpha (0.85f));
    g.drawText ("CUT", (int) (centre.x - 30), (int) (glassRect.getY() + 18), 60, 12,
                juce::Justification::centred, false);

    g.setColour (juce::Colour (0xFF6AD0FF).withAlpha (0.88f));
    g.drawText ("IN", (int) (centre.x - 30), (int) (glassRect.getBottom() - 28), 60, 12,
                juce::Justification::centred, false);

    // Deep overhanging inner ambient shadow crescent (strong 3D submerged depth)
    {
        juce::ColourGradient topInnerShadow (juce::Colours::black.withAlpha (0.86f), centre.x - glassR * 0.15f, glassRect.getY(),
                                             juce::Colours::transparentBlack, centre.x, centre.y + glassR * 0.05f, false);
        g.setGradientFill (topInnerShadow);
        g.fillEllipse (glassRect);

        juce::ColourGradient edgeAO (juce::Colours::transparentBlack, centre.x, centre.y,
                                     juce::Colours::black.withAlpha (0.68f), centre.x + glassR, centre.y, true);
        g.setGradientFill (edgeAO);
        g.fillEllipse (glassRect);
    }

    // Subtle top curved lens reflection
    juce::ColourGradient glassGlare (juce::Colours::white.withAlpha (0.10f), centre.x, glassRect.getY() + 4.0f,
                                     juce::Colours::transparentWhite, centre.x, centre.y, false);
    g.setGradientFill (glassGlare);
    g.fillEllipse (centre.x - glassR * 0.80f, glassRect.getY() + 3.0f, glassR * 1.60f, glassR * 0.88f);

    // Bottom tiny glass bounce reflection
    juce::ColourGradient glassBounce (juce::Colours::white.withAlpha (0.05f), centre.x, glassRect.getBottom(),
                                      juce::Colours::transparentWhite, centre.x, centre.y + glassR * 0.55f, false);
    g.setGradientFill (glassBounce);
    g.fillEllipse (centre.x - glassR * 0.65f, centre.y + glassR * 0.52f, glassR * 1.30f, glassR * 0.45f);

    g.restoreState();

    // Inner razor-sharp perimeter seam shadow
    g.setColour (juce::Colours::black.withAlpha (0.78f));
    g.drawEllipse (glassRect, 1.6f);
}

void AdidDeReverbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFFD3D8DE));
}

void AdidDeReverbAudioProcessorEditor::paintFaceplate (juce::Graphics& g)
{
    if (brushedMetalBg.isValid())
        g.drawImageAt (brushedMetalBg, 0, 0);

    const int w = kBaseWidth;
    const int h = kBaseHeight;

    // Top-center laser-etched Adid logo
    if (logoImage.isValid())
    {
        const juce::Rectangle<float> logoArea ((w - 76.0f) * 0.5f, 14.0f, 76.0f, 64.0f);
        g.setOpacity (0.90f);
        g.drawImage (logoImage, logoArea, juce::RectanglePlacement::centred);
        g.setOpacity (1.0f);
    }

    // Etched main title: DEREVERB
    g.setFont (juce::Font (juce::FontOptions (25.0f, juce::Font::plain)).withExtraKerningFactor (0.38f));
    g.setColour (juce::Colours::white.withAlpha (0.65f));
    g.drawText ("DEREVERB", 0, 81, w, 32, juce::Justification::centred, false);
    g.setColour (juce::Colour (0xFF2B2F35));
    g.drawText ("DEREVERB", 0, 80, w, 32, juce::Justification::centred, false);

    // Recessed center OLED Spectrum Analyzer Screen
    drawSpectrumScreen (g, spectrumBounds);

    // 3 Clarity-style Mode Buttons (VOICE | INST | DEEP) beneath spectrum screen
    const int activeMode = juce::jlimit (0, 2, static_cast<int> (audioProcessor.apvts.getRawParameterValue ("mode")->load()));
    drawModeButton (g, voiceModeBtn.getBounds().toFloat(), "VOICE", activeMode == 0);
    drawModeButton (g, instModeBtn.getBounds().toFloat(),  "INST",  activeMode == 1);
    drawModeButton (g, deepModeBtn.getBounds().toFloat(),  "DEEP",  activeMode == 2);

    // Etched labels beneath knobs
    const auto leftC  = dereverbSlider.getBounds().getCentreX();
    const auto rightC = focusSlider.getBounds().getCentreX();

    g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::plain)).withExtraKerningFactor (0.28f));

    g.setColour (juce::Colours::white.withAlpha (0.60f));
    g.drawText ("DEREVERB", leftC - 80, 355, 160, 22, juce::Justification::centred, false);
    g.drawText ("FOCUS",    rightC - 80, 355, 160, 22, juce::Justification::centred, false);

    g.setColour (juce::Colour (0xFF3A3F46));
    g.drawText ("DEREVERB", leftC - 80, 354, 160, 22, juce::Justification::centred, false);
    g.drawText ("FOCUS",    rightC - 80, 354, 160, 22, juce::Justification::centred, false);

    // Small mode subtitle centered below buttons
    g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::plain)).withExtraKerningFactor (0.24f));
    g.setColour (juce::Colour (0xFF5A616B));
    g.drawText ("ADAPTIVE ENGINE", (w - 280) / 2, 368, 280, 14, juce::Justification::centred, false);

    // Lower control strip separator
    g.setColour (juce::Colours::black.withAlpha (0.09f));
    g.fillRect (48, 440, w - 96, 1);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.fillRect (48, 441, w - 96, 1);

    // Left: ANALYSIS selector (SINGLE / STEREO)
    const int analysisMode = juce::jlimit (0, 1, static_cast<int> (audioProcessor.apvts.getRawParameterValue ("analysis")->load()));
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)).withExtraKerningFactor (0.22f));
    g.setColour (juce::Colour (0xFF3E434B));
    g.drawText ("ANALYSIS", 48, 464, 100, 24, juce::Justification::centredLeft, false);

    drawModeButton (g, singleAnalysisBtn.getBounds().toFloat(), "SINGLE", analysisMode == 0);
    drawModeButton (g, stereoAnalysisBtn.getBounds().toFloat(), "STEREO", analysisMode == 1);

    // Right: PRESENCE horizontal slider bar (0% - 100%)
    {
        const float presVal = static_cast<float> (presenceSlider.getValue());
        const float presNorm = juce::jlimit (0.0f, 1.0f, presVal / 100.0f);
        const auto pb = presenceSlider.getBounds().toFloat();
        const float trackH = 8.0f;
        const float trackY = pb.getCentreY() - trackH * 0.5f;

        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)).withExtraKerningFactor (0.22f));
        g.setColour (juce::Colour (0xFF3E434B));
        g.drawText ("PRESENCE", (int) (pb.getX() - 96), (int) (pb.getCentreY() - 12), 88, 24,
                    juce::Justification::centredRight, false);

        // Recessed track trough
        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.fillRoundedRectangle (pb.getX(), trackY + 1.0f, pb.getWidth(), trackH, 4.0f);
        g.setColour (juce::Colour (0xFF23272E));
        g.fillRoundedRectangle (pb.getX(), trackY, pb.getWidth(), trackH, 4.0f);

        // Active orange-red presence fill bar
        if (presNorm > 0.005f)
        {
            juce::ColourGradient pGrad (juce::Colour (0xFFE04527), pb.getX(), trackY,
                                        juce::Colour (0xFFFF6D48), pb.getX() + pb.getWidth() * presNorm, trackY, false);
            g.setGradientFill (pGrad);
            g.fillRoundedRectangle (pb.getX(), trackY, pb.getWidth() * presNorm, trackH, 4.0f);
        }

        // Neutral 50% detent tick
        const float midX = pb.getX() + pb.getWidth() * 0.5f;
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawVerticalLine ((int) midX, trackY - 3.0f, trackY + trackH + 3.0f);

        // Machined 3D chrome circular slider thumb
        const float tx = pb.getX() + pb.getWidth() * presNorm;
        const float tr = 9.0f;
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (tx - tr, pb.getCentreY() - tr + 2.0f, tr * 2.0f, tr * 2.0f);

        juce::ColourGradient tg (juce::Colour (0xFFFFFFFF), tx - tr * 0.4f, pb.getCentreY() - tr,
                                 juce::Colour (0xFF6B7078), tx + tr * 0.4f, pb.getCentreY() + tr, false);
        g.setGradientFill (tg);
        g.fillEllipse (tx - tr, pb.getCentreY() - tr, tr * 2.0f, tr * 2.0f);
        g.setColour (juce::Colour (0xFF22262C));
        g.fillEllipse (tx - 3.5f, pb.getCentreY() - 3.5f, 7.0f, 7.0f);

        // Live percentage readout
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)).withExtraKerningFactor (0.08f));
        g.setColour (juce::Colour (0xFF2B2F35));
        g.drawText (juce::String (juce::roundToInt (presVal)) + "%",
                    (int) (pb.getRight() + 10), (int) (pb.getCentreY() - 12), 48, 24,
                    juce::Justification::centredLeft, false);
    }

    // Top-left PRESETS menu pill (symmetrical with top-right scale pill!)
    {
        const auto prb = presetButton.getBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.06f));
        g.fillRoundedRectangle (prb, 5.0f);
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (prb, 5.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawRoundedRectangle (prb.translated (0.0f, 1.0f), 5.0f, 0.8f);

        const juce::String pName = (currentPresetIdx == 1) ? "VOZ ESTUDIO"
                                 : (currentPresetIdx == 2) ? "VOZ CUARTO"
                                 : (currentPresetIdx == 3) ? "ACORDEON"
                                 : (currentPresetIdx == 4) ? "ACORD. VIVO"
                                 : (currentPresetIdx == 5) ? "PROFUNDO"
                                 : (currentPresetIdx == 6) ? "NATURAL"
                                                           : "PRESETS";
        g.setColour (juce::Colour (0xFF2E3238));
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)).withExtraKerningFactor (0.08f));
        g.drawText (pName, prb.withTrimmedRight (16.0f).toNearestInt(), juce::Justification::centred, false);

        juce::Path chev;
        const float cx = prb.getRight() - 11.0f;
        const float cy = prb.getCentreY() - 1.5f;
        chev.startNewSubPath (cx - 3.5f, cy);
        chev.lineTo (cx, cy + 3.5f);
        chev.lineTo (cx + 3.5f, cy);
        g.strokePath (chev, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Top-right UI scale menu pill (75% - 200%)
    {
        const auto sb = scaleButton.getBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.06f));
        g.fillRoundedRectangle (sb, 5.0f);
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (sb, 5.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.drawRoundedRectangle (sb.translated (0.0f, 1.0f), 5.0f, 0.8f);

        const juce::String pctText = juce::String (juce::roundToInt (currentScale * 100.0f)) + "%";
        g.setColour (juce::Colour (0xFF2E3238));
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)).withExtraKerningFactor (0.06f));
        g.drawText (pctText, sb.withTrimmedRight (14.0f).toNearestInt(), juce::Justification::centred, false);

        juce::Path chev;
        const float cx = sb.getRight() - 11.0f;
        const float cy = sb.getCentreY() - 1.5f;
        chev.startNewSubPath (cx - 3.5f, cy);
        chev.lineTo (cx, cy + 3.5f);
        chev.lineTo (cx + 3.5f, cy);
        g.strokePath (chev, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Bottom technical status bar
    const double sr = audioProcessor.getCurrentSampleRateHz();
    const int latencySmp = AdidDeReverbAudioProcessor::fftSize;
    const double latencyMs = (sr > 0.0) ? (static_cast<double> (latencySmp) * 1000.0 / sr) : 21.3;

    const int textY = h - 36;
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::plain)).withExtraKerningFactor (0.16f));

    const juce::String latencyText = "LATENCY  " + juce::String (latencySmp)
                                   + " SMP  " + juce::String::fromUTF8 ("\xC2\xB7") + "  "
                                   + juce::String (latencyMs, 1) + " MS";
    g.setColour (juce::Colour (0xFF2B2F35));
    g.drawText (latencyText, 30, textY, 340, 24, juce::Justification::centredLeft, false);

    const juce::String grText = "GR  " + juce::String (displayedReductionDb, 1) + " DB";
    g.setColour (displayedReductionDb < -0.5f ? juce::Colour (0xFFD13D22) : juce::Colour (0xFF565C64));
    g.drawText (grText, (w - 160) / 2, textY, 160, 24, juce::Justification::centred, false);

    g.setColour (juce::Colour (0xFF2B2F35));
    const juce::String srText = juce::String (sr * 0.001, 1) + " KHZ";
    g.drawText (srText, w - 180, textY, 150, 24, juce::Justification::centredRight, false);
}

void AdidDeReverbAudioProcessorEditor::resized()
{
    const int w = kBaseWidth;
    const int knobSize = 204;
    const int knobY = 140;

    // Sync faceplate transform whenever the user drags any window edge/corner to resize
    if (getWidth() > 0)
    {
        currentScale = juce::jlimit (0.75f, 2.0f, static_cast<float> (getWidth()) / static_cast<float> (kBaseWidth));
        audioProcessor.setUiScale (currentScale);
        faceplate.setTransform (juce::AffineTransform::scale (currentScale));
        faceplate.repaint (w - 94, 14, 72, 32);
    }

    dereverbSlider.setBounds (38, knobY, knobSize, knobSize);
    focusSlider.setBounds    (w - 38 - knobSize, knobY, knobSize, knobSize);

    // Centered deep 3D recessed OLED spectrum porthole (slightly larger so glass stays spacious)
    const float specSize = 216.0f;
    spectrumBounds = juce::Rectangle<float> ((w - specSize) * 0.5f, 134.0f, specSize, specSize);

    // 3 tactile preset/mode buttons centered beneath spectrum screen (VOICE | INST | DEEP)
    const int btnW = 88;
    const int btnH = 40;
    const int gap  = 12;
    const int totalW = btnW * 3 + gap * 2;
    const int startX = (w - totalW) / 2;
    const int btnY   = 386;

    voiceModeBtn.setBounds (startX, btnY, btnW, btnH);
    instModeBtn.setBounds  (startX + btnW + gap, btnY, btnW, btnH);
    deepModeBtn.setBounds  (startX + (btnW + gap) * 2, btnY, btnW, btnH);

    // Lower studio strip: ANALYSIS (SINGLE | STEREO) on left, PRESENCE bar on right
    singleAnalysisBtn.setBounds (144, 460, 74, 32);
    stereoAnalysisBtn.setBounds (226, 460, 74, 32);
    presenceSlider.setBounds    (528, 460, 232, 32);

    presetButton.setBounds (26, 18, 120, 24);
    scaleButton.setBounds  (w - 88, 18, 62, 24);
}
