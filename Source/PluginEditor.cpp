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

    setupHiddenBtn (voiceModeBtn, "Modo VOICE: limpieza equilibrada para voces y dialogos", [this] { setMode (0); });
    setupHiddenBtn (instModeBtn,  "Modo INST: optimizado para acordeon e instrumentos",       [this] { setMode (1); });
    setupHiddenBtn (deepModeBtn,  "Modo DEEP: reduccion mas fuerte para cuartos muy vivos",  [this] { setMode (2); });
    setupHiddenBtn (scaleButton,  "Tamano de la interfaz (hasta 200%)",                      [this] { showScaleMenu(); });

    faceplate.setSize (kBaseWidth, kBaseHeight);
    addAndMakeVisible (faceplate);

    buildBrushedMetalTexture (kBaseWidth, kBaseHeight);
    applyUiScale (audioProcessor.getUiScale());
    startTimerHz (30);
}

AdidDeReverbAudioProcessorEditor::~AdidDeReverbAudioProcessorEditor()
{
    stopTimer();
    dereverbSlider.setLookAndFeel (nullptr);
    focusSlider.setLookAndFeel (nullptr);
}

void AdidDeReverbAudioProcessorEditor::setMode (int modeIdx)
{
    if (auto* param = audioProcessor.apvts.getParameter ("mode"))
    {
        const float norm = static_cast<float> (juce::jlimit (0, 2, modeIdx)) / 2.0f;
        param->beginChangeGesture();
        param->setValueNotifyingHost (norm);
        param->endChangeGesture();
    }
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
    const float r = 10.0f;

    // 1. Machined chrome bezel recess around OLED glass
    g.setColour (juce::Colours::white.withAlpha (0.72f));
    g.drawRoundedRectangle (bounds.translated (0.0f, 1.5f), r + 1.0f, 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.drawRoundedRectangle (bounds.expanded (1.5f), r + 1.5f, 2.0f);

    // 2. Deep midnight-blue OLED glass background (matches steel blue IN + orange-red CUT curves)
    juce::ColourGradient bg (juce::Colour (0xFF0E1622), bounds.getX(), bounds.getY(),
                             juce::Colour (0xFF060A10), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (bounds, r);

    juce::Path clip;
    clip.addRoundedRectangle (bounds, r);
    g.saveState();
    g.reduceClipRegion (clip);

    // 3. Subtle horizontal grid lines
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    for (int i = 1; i <= 3; ++i)
    {
        const float gy = bounds.getY() + bounds.getHeight() * (static_cast<float> (i) / 4.0f);
        g.drawHorizontalLine ((int) gy, bounds.getX() + 10.0f, bounds.getRight() - 10.0f);
    }

    // 4. Live spectrum input curve (cool silver-white fill) & reduction curve (orange-red from top)
    const int n = AdidDeReverbAudioProcessor::specBands;
    const float padX = 8.0f;
    const float padY = 8.0f;
    const float innerW = bounds.getWidth() - padX * 2.0f;
    const float innerH = bounds.getHeight() - padY * 2.0f;
    const float baseY  = bounds.getBottom() - padY;
    const float topY   = bounds.getY() + padY;

    juce::Path inPath;
    juce::Path inFill;
    juce::Path grPath;
    juce::Path grFill;

    inFill.startNewSubPath (bounds.getX() + padX, baseY);
    grFill.startNewSubPath (bounds.getX() + padX, topY);

    for (int b = 0; b < n; ++b)
    {
        const float x = bounds.getX() + padX + (static_cast<float> (b) / static_cast<float> (n - 1)) * innerW;
        const float yIn = baseY - liveInputSpec[(size_t) b] * innerH * 0.90f;
        const float yGr = topY  + liveReductionSpec[(size_t) b] * innerH * 0.80f;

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

    inFill.lineTo (bounds.getRight() - padX, baseY);
    inFill.closeSubPath();

    grFill.lineTo (bounds.getRight() - padX, topY);
    grFill.closeSubPath();

    // Draw crisp luminous cyan-blue input spectrum (cohesive with OLED glass + orange-red CUT)
    juce::ColourGradient inGrad (juce::Colour (0xFF42B8FF).withAlpha (0.36f), bounds.getX(), topY,
                                 juce::Colour (0xFF1B5D9E).withAlpha (0.04f), bounds.getX(), baseY, false);
    g.setGradientFill (inGrad);
    g.fillPath (inFill);

    g.setColour (juce::Colour (0xFF66CCFF).withAlpha (0.88f));
    g.strokePath (inPath, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Draw fiery orange-red gain reduction work curve descending from top
    juce::ColourGradient grGrad (juce::Colour (0xFFE64626).withAlpha (0.42f), bounds.getX(), topY,
                                 juce::Colour (0xFFE64626).withAlpha (0.05f), bounds.getX(), baseY, false);
    g.setGradientFill (grGrad);
    g.fillPath (grFill);

    g.setColour (juce::Colour (0xFFFF5F3B).withAlpha (0.95f));
    g.strokePath (grPath, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Tiny OLED legend labels
    g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::plain)).withExtraKerningFactor (0.14f));
    g.setColour (juce::Colour (0xFF66CCFF).withAlpha (0.85f));
    g.drawText ("IN", (int) (bounds.getX() + 12), (int) (bounds.getBottom() - 18), 40, 12,
                juce::Justification::centredLeft, false);

    g.setColour (juce::Colour (0xFFFF6E4F).withAlpha (0.85f));
    g.drawText ("CUT", (int) (bounds.getRight() - 52), (int) (bounds.getY() + 6), 40, 12,
                juce::Justification::centredRight, false);

    // Subtle frequency markers
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.drawText ("100", (int) (bounds.getX() + 26),  (int) (bounds.getBottom() - 16), 34, 12, juce::Justification::centredLeft, false);
    g.drawText ("1K",  (int) (bounds.getCentreX() - 16), (int) (bounds.getBottom() - 16), 32, 12, juce::Justification::centred, false);
    g.drawText ("10K", (int) (bounds.getRight() - 48), (int) (bounds.getBottom() - 16), 36, 12, juce::Justification::centredRight, false);

    // Curved glass glare across top edge
    juce::ColourGradient glare (juce::Colours::white.withAlpha (0.07f), bounds.getX(), bounds.getY(),
                                juce::Colours::transparentWhite, bounds.getX(), bounds.getY() + bounds.getHeight() * 0.45f, false);
    g.setGradientFill (glare);
    g.fillRect (bounds);

    g.restoreState();

    // Inner dark vignette outline
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), r, 1.0f);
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
    const juce::String modeHint = (activeMode == 0) ? "VOZ / DIALOGO"
                                : (activeMode == 1) ? "ACORDEON / INSTRUMENTOS"
                                                    : "SALA MUY VIVA / PROFUNDO";
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::plain)).withExtraKerningFactor (0.20f));
    g.setColour (juce::Colour (0xFF4D535C));
    g.drawText (modeHint, (w - 280) / 2, 434, 280, 20, juce::Justification::centred, false);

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

    dereverbSlider.setBounds (38, knobY, knobSize, knobSize);
    focusSlider.setBounds    (w - 38 - knobSize, knobY, knobSize, knobSize);

    // Centered OLED digital spectrum screen sitting cleanly between the two 3D knobs
    const float specW = 312.0f;
    const float specH = 148.0f;
    spectrumBounds = juce::Rectangle<float> ((w - specW) * 0.5f, 168.0f, specW, specH);

    // 3 tactile preset/mode buttons centered beneath spectrum screen (VOICE | INST | DEEP)
    const int btnW = 88;
    const int btnH = 42;
    const int gap  = 12;
    const int totalW = btnW * 3 + gap * 2;
    const int startX = (w - totalW) / 2;
    const int btnY   = 382;

    voiceModeBtn.setBounds (startX, btnY, btnW, btnH);
    instModeBtn.setBounds  (startX + btnW + gap, btnY, btnW, btnH);
    deepModeBtn.setBounds  (startX + (btnW + gap) * 2, btnY, btnW, btnH);

    scaleButton.setBounds (w - 88, 18, 62, 24);
}
