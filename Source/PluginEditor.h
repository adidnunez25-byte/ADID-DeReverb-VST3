#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ShifterKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;
};

class AdidDeReverbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit AdidDeReverbAudioProcessorEditor (AdidDeReverbAudioProcessor&);
    ~AdidDeReverbAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kBaseWidth  = 860;
    static constexpr int kBaseHeight = 440;

private:
    class ScaledFaceplate : public juce::Component
    {
    public:
        explicit ScaledFaceplate (AdidDeReverbAudioProcessorEditor& ownerIn) : owner (ownerIn) {}
        void paint (juce::Graphics& g) override { owner.paintFaceplate (g); }
    private:
        AdidDeReverbAudioProcessorEditor& owner;
    };

    void paintFaceplate (juce::Graphics& g);
    void timerCallback() override;
    void updateModeButtonVisuals();
    void buildBrushedMetalTexture (int width, int height);
    void showScaleMenu();
    void applyUiScale (float newScale);

    AdidDeReverbAudioProcessor& audioProcessor;

    ShifterKnobLookAndFeel knobLAF;
    ScaledFaceplate faceplate { *this };

    juce::Slider dereverbSlider;
    juce::Slider focusSlider;
    juce::TextButton modeButton;
    juce::TextButton scaleButton;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> dereverbAttachment;
    std::unique_ptr<SliderAttachment> focusAttachment;

    juce::Image logoImage;
    juce::Image brushedMetalBg;

    float displayedReductionDb = 0.0f;
    float currentScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AdidDeReverbAudioProcessorEditor)
};
