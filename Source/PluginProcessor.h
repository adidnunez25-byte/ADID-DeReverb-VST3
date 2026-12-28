#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>
#include <atomic>

class AdidDeReverbAudioProcessor : public juce::AudioProcessor
{
public:
    AdidDeReverbAudioProcessor();
    ~AdidDeReverbAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    static constexpr int fftOrder   = 10;
    static constexpr int fftSize    = 1 << fftOrder;      // 1024 samples
    static constexpr int hopSize    = fftSize / 4;        // 256 samples (75% overlap)
    static constexpr int numBins    = fftSize / 2 + 1;    // 513 bins
    static constexpr int specBands  = 64;                 // Live OLED spectrum bars

    float getGainReductionDb() const noexcept { return currentReductionDb.load(); }
    double getCurrentSampleRateHz() const noexcept { return currentSampleRate.load(); }

    float getUiScale() const noexcept { return uiScale.load(); }
    void setUiScale (float s) noexcept { uiScale.store (juce::jlimit (0.75f, 2.0f, s)); }

    void getSpectrumSnapshot (std::array<float, specBands>& outInput,
                              std::array<float, specBands>& outReduction) const noexcept;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void resetDspState();
    void processSpectralFrame();

    juce::dsp::FFT forwardFFT { fftOrder };
    juce::dsp::FFT inverseFFT { fftOrder };

    std::array<float, fftSize> window {};

    std::array<std::vector<float>, 2> inputFifo;
    std::array<std::vector<float>, 2> outputFifo;
    std::array<std::vector<float>, 2> fftWorkBuffer;

    // Separate per-channel state so STEREO (independent L/R) analysis truly works
    std::array<std::array<float, numBins>, 2> smoothPower {};
    std::array<std::array<float, numBins>, 2> reverbEst {};
    std::array<std::array<float, numBins>, 2> prevGain {};
    std::array<std::array<float, numBins>, 2> frameGain {};
    std::array<float, numBins> tempGain {};

    int fifoWritePos = 0;
    int hopCounter   = 0;
    int activeChannels = 2;

    std::atomic<float> currentReductionDb { 0.0f };
    std::atomic<double> currentSampleRate { 48000.0 };
    std::atomic<float> uiScale { 1.0f };

    std::array<std::atomic<float>, specBands> displayInput {};
    std::array<std::atomic<float>, specBands> displayReduction {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AdidDeReverbAudioProcessor)
};
