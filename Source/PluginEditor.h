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

private:
    void timerCallback() override;
    void updateModeButtonVisuals();
    void buildBrushedMetalTexture (int width, int height);

    AdidDeReverbAudioProcessor& audioProcessor;

    ShifterKnobLookAndFeel knobLAF;

    juce::Slider dereverbSlider;
    juce::Slider focusSlider;
    juce::TextButton modeButton;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> dereverbAttachment;
    std::unique_ptr<SliderAttachment> focusAttachment;

    juce::Image logoImage;
    juce::Image brushedMetalBg;

    float displayedReductionDb = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AdidDeReverbAudioProcessorEditor)
};
