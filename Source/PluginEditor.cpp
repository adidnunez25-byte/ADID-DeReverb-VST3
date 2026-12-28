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

        // Soft outer glow
        g.setColour (juce::Colour (0xFFE64626).withAlpha (0.28f));
        g.strokePath (valArc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Main crisp red-orange LED track
        g.setColour (juce::Colour (0xFFE04222));
        g.strokePath (valArc, juce::PathStrokeType (4.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Subtle top specular core
        g.setColour (juce::Colour (0xFFFF8A6B).withAlpha (0.45f));
        g.strokePath (valArc, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // 3. Multi-layer 3D cast shadows angled outward & downward (matches angled camera perspective)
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

    // 4. True 3D extruded cylindrical brushed-chrome side wall ("de lado" perspective!)
    {
        const int slices = 14;
        for (int s = slices; s >= 1; --s)
        {
            const float t  = static_cast<float> (s) / static_cast<float> (slices);
            const float ox = sideX * t;
            const float oy = sideY * t;

            // Back-to-front metallic shading simulating turned aluminum barrel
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

        // Crisp dark separation seam where barrel meets faceplate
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

    // Inner dark chamfer ring separating chrome bezel from glass face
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

        // Inner vignette ring (depth around glass perimeter)
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawEllipse (centre.x - innerR + 1.5f, centre.y - innerR + 1.5f,
                       (innerR - 1.5f) * 2.0f, (innerR - 1.5f) * 2.0f, 3.0f);

        // Top curved glass specular highlight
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

        // Bottom subtle chrome bounce light inside glass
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

    // Outward 3D perspective angle so left & right knobs reveal their thick metallic cylinders
    dereverbSlider.getProperties().set ("sideOffsetX", -10.5);
    focusSlider.getProperties().set    ("sideOffsetX",  10.5);

    dereverbAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "dereverb", dereverbSlider);
    focusAttachment    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "focus", focusSlider);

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
        faceplate.repaint();
    };
    faceplate.addAndMakeVisible (modeButton);

    // Sleek top-right UI scale dropdown button (max 200%)
    scaleButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    scaleButton.setColour (juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
    scaleButton.setColour (juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
    scaleButton.setColour (juce::TextButton::textColourOnId, juce::Colours::transparentBlack);
    scaleButton.setAlpha (0.0f);
    scaleButton.setTooltip ("Tamano de la interfaz (hasta 200%)");
    scaleButton.onClick = [this] { showScaleMenu(); };
    faceplate.addAndMakeVisible (scaleButton);

    faceplate.setSize (kBaseWidth, kBaseHeight);
    addAndMakeVisible (faceplate);

    buildBrushedMetalTexture (kBaseWidth, kBaseHeight);
    updateModeButtonVisuals();
    applyUiScale (audioProcessor.getUiScale());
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

    // 1. Soft vertical aluminum base gradient with natural studio overhead light
    juce::ColourGradient baseGrad (juce::Colour (0xFFF2F4F6), 0.0f, 0.0f,
                                   juce::Colour (0xFFBEC3C9), 0.0f, (float) height,
                                   false);
    baseGrad.addColour (0.14, juce::Colour (0xFFF5F7F9));
    baseGrad.addColour (0.48, juce::Colour (0xFFE2E5E9));
    baseGrad.addColour (0.78, juce::Colour (0xFFCFD4DA));
    g.setGradientFill (baseGrad);
    g.fillAll();

    // 2. Ultra-fine satin anodized brushed aluminum texture (multi-frequency bands + micro grain)
    juce::Random rng (20261228);
    for (int y = 0; y < height; ++y)
    {
        const float micro = rng.nextFloat();
        const float band  = 0.5f + 0.5f * std::sin (static_cast<float> (y) * 0.21f + rng.nextFloat() * 0.35f);

        // Soft satin horizontal sheen streaks
        if (band > 0.62f)
            g.setColour (juce::Colours::white.withAlpha ((band - 0.62f) * 0.055f));
        else if (band < 0.38f)
            g.setColour (juce::Colours::black.withAlpha ((0.38f - band) * 0.040f));
        g.drawHorizontalLine (y, 0.0f, (float) width);

        // Crisp 1px brushed micro-grain
        if (micro > 0.5f)
            g.setColour (juce::Colours::white.withAlpha ((micro - 0.5f) * 0.072f));
        else
            g.setColour (juce::Colours::black.withAlpha ((0.5f - micro) * 0.048f));
        g.drawHorizontalLine (y, 0.0f, (float) width);
    }

    // Soft studio overhead radial satin bloom (photorealistic metallic light falloff)
    juce::ColourGradient radialBloom (juce::Colours::white.withAlpha (0.26f),
                                      width * 0.38f, height * 0.14f,
                                      juce::Colours::transparentWhite,
                                      width * 0.38f, height * 0.92f,
                                      true);
    g.setGradientFill (radialBloom);
    g.fillAll();

    // 3. Curved diagonal metallic sheen (just like the reference hardware photo)
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.28f), width * 0.22f, -20.0f,
                                juce::Colours::transparentWhite, width * 0.72f, height * 0.85f,
                                false);
    g.setGradientFill (sheen);
    g.fillAll();

    // Soft side vignette for realistic 3D faceplate curvature
    juce::ColourGradient leftVig (juce::Colours::black.withAlpha (0.11f), 18.0f, 0.0f,
                                  juce::Colours::transparentWhite, 120.0f, 0.0f, false);
    g.setGradientFill (leftVig);
    g.fillRect (18, 0, 105, height);

    juce::ColourGradient rightVig (juce::Colours::transparentWhite, (float) (width - 120), 0.0f,
                                   juce::Colours::black.withAlpha (0.14f), (float) (width - 18), 0.0f, false);
    g.setGradientFill (rightVig);
    g.fillRect (width - 120, 0, 102, height);

    // 4. Deep 3D machined outer side chassis rails (dark anodized aluminum)
    {
        juce::ColourGradient leftRail (juce::Colour (0xFF282C31), 0.0f, 0.0f,
                                       juce::Colour (0xFF565C64), 14.0f, 0.0f, false);
        g.setGradientFill (leftRail);
        g.fillRect (0, 0, 14, height);

        juce::ColourGradient rightRail (juce::Colour (0xFF565C64), (float) (width - 14), 0.0f,
                                        juce::Colour (0xFF22252A), (float) width, 0.0f, false);
        g.setGradientFill (rightRail);
        g.fillRect (width - 14, 0, 14, height);

        // Beveled polished aluminum inner chamfers
        juce::ColourGradient leftChamfer (juce::Colour (0xFF8C9299), 14.0f, 0.0f,
                                          juce::Colour (0xFFF4F6F8), 19.0f, 0.0f, false);
        g.setGradientFill (leftChamfer);
        g.fillRect (14, 0, 5, height);

        juce::ColourGradient rightChamfer (juce::Colour (0xFFF0F2F5), (float) (width - 19), 0.0f,
                                           juce::Colour (0xFF7D828A), (float) (width - 14), 0.0f, false);
        g.setGradientFill (rightChamfer);
        g.fillRect (width - 19, 0, 5, height);
    }

    // 5. Top 3D machined bevel highlight
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillRect (19, 0, width - 38, 3);
    g.setColour (juce::Colours::black.withAlpha (0.14f));
    g.fillRect (19, 3, width - 38, 2);

    // 6. Bottom 3D recessed step bar (matching Shifter reference)
    const int barY = height - 48;
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.fillRect (19, barY - 1, width - 38, 2);
    g.setColour (juce::Colours::white.withAlpha (0.80f));
    g.fillRect (19, barY + 1, width - 38, 2);

    juce::ColourGradient bottomGrad (juce::Colour (0xFF1F2328).withAlpha (0.04f), 0.0f, (float) barY + 3.0f,
                                     juce::Colour (0xFF1F2328).withAlpha (0.12f), 0.0f, (float) height, false);
    g.setGradientFill (bottomGrad);
    g.fillRect (19, barY + 3, width - 38, height - barY - 3);

    // Bottom edge bevel
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (14, height - 3, width - 28, 3);
}

void AdidDeReverbAudioProcessorEditor::updateModeButtonVisuals()
{
    const bool instMode = (audioProcessor.apvts.getRawParameterValue ("mode")->load() >= 0.5f);
    modeButton.setTooltip (instMode
        ? "Modo INST: optimizado para acordeon e instrumentos"
        : "Modo VOICE: optimizado para voces y dialogos");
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
    displayedReductionDb += 0.22f * (targetGr - displayedReductionDb);
    faceplate.repaint (0, kBaseHeight - 50, kBaseWidth, 50);
}

void AdidDeReverbAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF282C31));
}

void AdidDeReverbAudioProcessorEditor::paintFaceplate (juce::Graphics& g)
{
    if (brushedMetalBg.isValid())
        g.drawImageAt (brushedMetalBg, 0, 0);

    const int w = kBaseWidth;
    const int h = kBaseHeight;

    // Top-center laser-etched Adid logo with 1px white deboss highlight
    if (logoImage.isValid())
    {
        const juce::Rectangle<float> logoArea ((w - 78.0f) * 0.5f, 16.0f, 78.0f, 66.0f);
        g.setOpacity (0.90f);
        g.drawImage (logoImage, logoArea, juce::RectanglePlacement::centred);
        g.setOpacity (1.0f);
    }

    // Main title with subtle etched highlight: DEREVERB
    g.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::plain)).withExtraKerningFactor (0.38f));
    g.setColour (juce::Colours::white.withAlpha (0.65f));
    g.drawText ("DEREVERB", 0, 84, w, 34, juce::Justification::centred, false);
    g.setColour (juce::Colour (0xFF2B2F35));
    g.drawText ("DEREVERB", 0, 83, w, 34, juce::Justification::centred, false);

    const bool instMode = (audioProcessor.apvts.getRawParameterValue ("mode")->load() >= 0.5f);

    // 3D Center Raised Chrome Hardware Puck (matches LINK button in reference)
    {
        const auto btnBounds = modeButton.getBounds().toFloat();
        const auto centre = btnBounds.getCentre();
        const float r = btnBounds.getWidth() * 0.5f;

        // Multi-layer cast shadows
        juce::Path sp;
        sp.addEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);
        juce::DropShadow shadowWide (juce::Colours::black.withAlpha (0.30f), 20, { 0, 12 });
        shadowWide.drawForPath (g, sp);
        juce::DropShadow shadowTight (juce::Colours::black.withAlpha (0.44f), 8, { 0, 5 });
        shadowTight.drawForPath (g, sp);

        // 3D cylindrical skirt
        const float skirtOff = 4.0f;
        juce::ColourGradient sg (juce::Colour (0xFF565B62), centre.x - r, centre.y + skirtOff,
                                 juce::Colour (0xFF2B2E33), centre.x + r, centre.y + r + skirtOff, false);
        sg.addColour (0.35, juce::Colour (0xFFAFB5BC));
        g.setGradientFill (sg);
        g.fillEllipse (centre.x - r, centre.y - r + skirtOff, r * 2.0f, r * 2.0f);

        // Machined chrome top collar
        juce::ColourGradient cg (juce::Colour (0xFFFFFFFF), centre.x - r * 0.4f, centre.y - r,
                                 juce::Colour (0xFF636870), centre.x + r * 0.4f, centre.y + r, false);
        cg.addColour (0.25, juce::Colour (0xFFE2E6EB));
        cg.addColour (0.65, juce::Colour (0xFF9EA4AC));
        g.setGradientFill (cg);
        g.fillEllipse (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f);

        // Dark beveled groove
        const float innerR = r - 5.2f;
        g.setColour (juce::Colour (0xFF3E434A));
        g.fillEllipse (centre.x - innerR - 1.5f, centre.y - innerR - 1.5f,
                       (innerR + 1.5f) * 2.0f, (innerR + 1.5f) * 2.0f);

        // Glossy curved obsidian cap
        juce::ColourGradient dg (juce::Colour (0xFF2A2E35), centre.x, centre.y - innerR,
                                 juce::Colour (0xFF07080A), centre.x, centre.y + innerR, false);
        g.setGradientFill (dg);
        g.fillEllipse (centre.x - innerR, centre.y - innerR, innerR * 2.0f, innerR * 2.0f);

        // Specular glass arc
        g.setColour (juce::Colours::white.withAlpha (0.11f));
        g.fillEllipse (centre.x - innerR * 0.80f, centre.y - innerR * 0.90f,
                       innerR * 1.60f, innerR * 0.92f);

        // Active glowing orange ring for INST (Accordion) mode
        if (instMode)
        {
            g.setColour (juce::Colour (0xFFE64626).withAlpha (0.32f));
            g.drawEllipse (centre.x - innerR + 3.0f, centre.y - innerR + 3.0f,
                           (innerR - 3.0f) * 2.0f, (innerR - 3.0f) * 2.0f, 4.5f);
            g.setColour (juce::Colour (0xFFE04527));
            g.drawEllipse (centre.x - innerR + 3.0f, centre.y - innerR + 3.0f,
                           (innerR - 3.0f) * 2.0f, (innerR - 3.0f) * 2.0f, 1.8f);
        }

        // Crisp text inside center puck
        g.setColour (juce::Colour (0xFFF4F6F9));
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)).withExtraKerningFactor (0.12f));
        g.drawText (instMode ? "INST" : "VOICE",
                    btnBounds.toNearestInt(),
                    juce::Justification::centred, false);
    }

    // Etched labels beneath knobs & center button
    const auto leftC  = dereverbSlider.getBounds().getCentreX();
    const auto midC   = modeButton.getBounds().getCentreX();
    const auto rightC = focusSlider.getBounds().getCentreX();

    g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::plain)).withExtraKerningFactor (0.28f));

    g.setColour (juce::Colours::white.withAlpha (0.60f));
    g.drawText ("DEREVERB", leftC - 80, 347, 160, 22, juce::Justification::centred, false);
    g.drawText (instMode ? "ACORDEON / INST" : "VOZ / DIALOGO",
                midC - 90, 297, 180, 22, juce::Justification::centred, false);
    g.drawText ("FOCUS", rightC - 80, 347, 160, 22, juce::Justification::centred, false);

    g.setColour (juce::Colour (0xFF3A3F46));
    g.drawText ("DEREVERB", leftC - 80, 346, 160, 22, juce::Justification::centred, false);
    g.drawText (instMode ? "ACORDEON / INST" : "VOZ / DIALOGO",
                midC - 90, 296, 180, 22, juce::Justification::centred, false);
    g.drawText ("FOCUS", rightC - 80, 346, 160, 22, juce::Justification::centred, false);

    // Subtle top-right recessed scale menu pill (e.g., 100% ▾, max 200%)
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

        // Crisp mini downward chevron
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
    g.drawText (latencyText, 36, textY, 340, 24, juce::Justification::centredLeft, false);

    const juce::String grText = "GR  " + juce::String (displayedReductionDb, 1) + " DB";
    g.setColour (displayedReductionDb < -0.5f ? juce::Colour (0xFFD13D22) : juce::Colour (0xFF565C64));
    g.drawText (grText, (w - 160) / 2, textY, 160, 24, juce::Justification::centred, false);

    g.setColour (juce::Colour (0xFF2B2F35));
    const juce::String srText = juce::String (sr * 0.001, 1) + " KHZ";
    g.drawText (srText, w - 186, textY, 150, 24, juce::Justification::centredRight, false);
}

void AdidDeReverbAudioProcessorEditor::resized()
{
    const int w = kBaseWidth;
    const int knobSize = 208;
    const int knobY = 130;

    dereverbSlider.setBounds (w / 2 - 285 - knobSize / 2, knobY, knobSize, knobSize);
    focusSlider.setBounds    (w / 2 + 285 - knobSize / 2, knobY, knobSize, knobSize);

    const int btnSize = 86;
    modeButton.setBounds ((w - btnSize) / 2, knobY + (knobSize - btnSize) / 2 - 2, btnSize, btnSize);

    scaleButton.setBounds (w - 94, 20, 62, 24);
}
