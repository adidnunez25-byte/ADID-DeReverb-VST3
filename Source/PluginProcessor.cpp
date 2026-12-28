#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

namespace
{
    constexpr float kEpsilon = 1.0e-10f;
}

AdidDeReverbAudioProcessor::AdidDeReverbAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                     ),
#endif
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    // Periodic Hann window for exact COLA reconstruction at 75% overlap
    for (int i = 0; i < fftSize; ++i)
    {
        window[(size_t) i] = 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi
                                                      * static_cast<float> (i)
                                                      / static_cast<float> (fftSize)));
    }

    for (int ch = 0; ch < 2; ++ch)
    {
        inputFifo[(size_t) ch].assign ((size_t) fftSize, 0.0f);
        outputFifo[(size_t) ch].assign ((size_t) fftSize, 0.0f);
        fftWorkBuffer[(size_t) ch].assign ((size_t) (fftSize * 2), 0.0f);
    }

    resetDspState();
}

AdidDeReverbAudioProcessor::~AdidDeReverbAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout AdidDeReverbAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dereverb", 1 },
        "DeReverb",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        35.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "focus", 1 },
        "Focus",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mode", 1 },
        "Mode",
        juce::StringArray { "VOICE", "INST" },
        0));

    return { params.begin(), params.end() };
}

const juce::String AdidDeReverbAudioProcessor::getName() const { return JucePlugin_Name; }
bool AdidDeReverbAudioProcessor::acceptsMidi() const { return false; }
bool AdidDeReverbAudioProcessor::producesMidi() const { return false; }
bool AdidDeReverbAudioProcessor::isMidiEffect() const { return false; }
double AdidDeReverbAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int AdidDeReverbAudioProcessor::getNumPrograms() { return 1; }
int AdidDeReverbAudioProcessor::getCurrentProgram() { return 0; }
void AdidDeReverbAudioProcessor::setCurrentProgram (int) {}
const juce::String AdidDeReverbAudioProcessor::getProgramName (int) { return {}; }
void AdidDeReverbAudioProcessor::changeProgramName (int, const juce::String&) {}

void AdidDeReverbAudioProcessor::resetDspState()
{
    for (int ch = 0; ch < 2; ++ch)
    {
        std::fill (inputFifo[(size_t) ch].begin(), inputFifo[(size_t) ch].end(), 0.0f);
        std::fill (outputFifo[(size_t) ch].begin(), outputFifo[(size_t) ch].end(), 0.0f);
        std::fill (fftWorkBuffer[(size_t) ch].begin(), fftWorkBuffer[(size_t) ch].end(), 0.0f);
    }

    smoothPower.fill (0.0f);
    reverbEst.fill (0.0f);
    prevGain.fill (1.0f);
    frameGain.fill (1.0f);
    tempGain.fill (1.0f);

    fifoWritePos = 0;
    hopCounter   = 0;
    currentReductionDb.store (0.0f);
}

void AdidDeReverbAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate.store (sampleRate > 0.0 ? sampleRate : 48000.0);
    activeChannels = juce::jlimit (1, 2, getTotalNumInputChannels());
    setLatencySamples (fftSize);
    resetDspState();
}

void AdidDeReverbAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AdidDeReverbAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    return outSet == layouts.getMainInputChannelSet();
}
#endif

void AdidDeReverbAudioProcessor::processSpectralFrame()
{
    const float amountPct = apvts.getRawParameterValue ("dereverb")->load();
    const float focusPct  = apvts.getRawParameterValue ("focus")->load();
    const int modeIndex   = static_cast<int> (apvts.getRawParameterValue ("mode")->load());
    const bool instMode   = (modeIndex == 1);

    const float amount = juce::jlimit (0.0f, 1.0f, amountPct * 0.01f);
    const float focus  = juce::jlimit (0.0f, 1.0f, focusPct * 0.01f);

    const double sr = currentSampleRate.load();
    const float hopSec = static_cast<float> (hopSize) / static_cast<float> (sr);

    // 1. Copy windowed input frames into FFT buffers
    for (int ch = 0; ch < activeChannels; ++ch)
    {
        auto& work = fftWorkBuffer[(size_t) ch];
        std::fill (work.begin(), work.end(), 0.0f);

        const auto& fifo = inputFifo[(size_t) ch];
        for (int i = 0; i < fftSize; ++i)
        {
            const int idx = (fifoWritePos + i) & (fftSize - 1);
            work[(size_t) i] = fifo[(size_t) idx] * window[(size_t) i];
        }

        forwardFFT.performRealOnlyForwardTransform (work.data(), true);
    }

    // 2. Natural, transparent late-reverb estimation (v1.1)
    // Key fix: During rising/direct voice energy, reverbEst rises VERY slowly
    // so it never mistakes a sung vowel or accordion note for room reverb.
    // Smooth curve keeps 0-50% silky and musical with zero harsh gating.
    const float smoothAmt = amount * (0.45f + 0.55f * amount);

    const float tailDecaySec = instMode
        ? juce::jmap (focus, 0.90f, 0.42f)
        : juce::jmap (focus, 0.72f, 0.28f);

    const float decayCoeff = std::exp (-hopSec / tailDecaySec);

    // Very slow onset tracking prevents eating direct vocals/reeds
    const float onsetTrack = instMode ? 0.030f : 0.045f;

    // Musical subtraction ceiling (no hard cutting)
    const float overSub = instMode
        ? juce::jmap (smoothAmt, 0.0f, 0.68f)
        : juce::jmap (smoothAmt, 0.0f, 0.95f);

    // Soft attenuation floor: never chokes voices or tails to silence
    const float minGain = instMode
        ? juce::jmap (smoothAmt, 1.0f, 0.42f)   // max ~ -7.5 dB per bin
        : juce::jmap (smoothAmt, 1.0f, 0.30f);  // max ~ -10.4 dB per bin

    // Fast transparent opening, smooth natural closing
    const float attackG  = instMode ? 0.68f : 0.72f;
    const float releaseG = instMode
        ? juce::jmap (focus, 0.09f, 0.16f)
        : juce::jmap (focus, 0.12f, 0.22f);

    const float nyquist = static_cast<float> (sr) * 0.5f;

    // Track average gain weighted toward active signal bins for realistic GR readout
    float weightedGainSum = 0.0f;
    float weightSum       = 0.0f;

    for (int k = 0; k < numBins; ++k)
    {
        float pwr = 0.0f;
        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const auto& work = fftWorkBuffer[(size_t) ch];
            const float re = work[(size_t) (2 * k)];
            const float im = work[(size_t) (2 * k + 1)];
            pwr = std::max (pwr, re * re + im * im);
        }

        // Smooth instantaneous power estimate
        smoothPower[(size_t) k] = 0.60f * smoothPower[(size_t) k] + 0.40f * pwr;

        // Asymmetric late-reverb model:
        //  - Rising energy = likely direct sound -> barely update reverb floor
        //  - Falling energy = likely room tail -> decay smoothly
        const float currentR = reverbEst[(size_t) k];
        const float sp       = smoothPower[(size_t) k];

        if (sp > currentR)
        {
            reverbEst[(size_t) k] = currentR + onsetTrack * (sp - currentR);
        }
        else
        {
            reverbEst[(size_t) k] = currentR * decayCoeff + sp * (1.0f - decayCoeff);
        }

        // Gentle frequency weighting:
        // Preserve low-end warmth (< 180 Hz) & airy breath/brilliance (> 7 kHz)
        const float freqHz = (static_cast<float> (k) / static_cast<float> (numBins - 1)) * nyquist;
        float bandWeight = 1.0f;
        if (freqHz < 160.0f)
            bandWeight = instMode ? 0.25f : 0.35f;
        else if (freqHz < 300.0f)
            bandWeight = instMode ? 0.60f : 0.72f;
        else if (freqHz > 6500.0f)
            bandWeight = instMode ? 0.45f : 0.58f;

        // Only attenuate noticeably when energy is actually decaying below its recent peak
        const float estLate = reverbEst[(size_t) k] * overSub * bandWeight;

        // Soft-knee amplitude Wiener gain (much gentler than power subtraction)
        const float ratio = juce::jlimit (0.0f, 1.0f, estLate / (pwr + kEpsilon));
        float targetG = std::sqrt (juce::jlimit (0.0f, 1.0f, 1.0f - ratio));

        // Clamp strictly above floor
        targetG = juce::jlimit (minGain, 1.0f, targetG);

        if (amount <= 0.001f)
            targetG = 1.0f;

        tempGain[(size_t) k] = targetG;
    }

    // 3. Wide 5-bin frequency smoothing (eliminates choppy/robotic artifacts)
    //    + smooth temporal attack/release
    for (int k = 0; k < numBins; ++k)
    {
        float gSmoothed = tempGain[(size_t) k];
        if (k >= 2 && k < numBins - 2)
        {
            gSmoothed = 0.10f * tempGain[(size_t) (k - 2)]
                      + 0.20f * tempGain[(size_t) (k - 1)]
                      + 0.40f * tempGain[(size_t) k]
                      + 0.20f * tempGain[(size_t) (k + 1)]
                      + 0.10f * tempGain[(size_t) (k + 2)];
        }
        else if (k >= 1 && k < numBins - 1)
        {
            gSmoothed = 0.25f * tempGain[(size_t) (k - 1)]
                      + 0.50f * tempGain[(size_t) k]
                      + 0.25f * tempGain[(size_t) (k + 1)];
        }

        const float pg = prevGain[(size_t) k];
        const float coeff = (gSmoothed > pg) ? attackG : releaseG;
        const float finalG = pg + coeff * (gSmoothed - pg);
        prevGain[(size_t) k]  = finalG;
        frameGain[(size_t) k] = finalG;

        const float w = smoothPower[(size_t) k] + 1.0e-7f;
        weightedGainSum += finalG * w;
        weightSum       += w;
    }

    const float avgGain = (weightSum > 0.0f) ? (weightedGainSum / weightSum) : 1.0f;
    const float grDb = juce::jlimit (-18.0f, 0.0f, 20.0f * std::log10 (std::max (avgGain, 1.0e-3f)));
    currentReductionDb.store (grDb);

    // 4. Apply gain mask, inverse FFT, and overlap-add back into output FIFO
    constexpr float olaNorm = 1.0f / 1.5f;

    for (int ch = 0; ch < activeChannels; ++ch)
    {
        auto& work = fftWorkBuffer[(size_t) ch];
        for (int k = 0; k < numBins; ++k)
        {
            const float g = frameGain[(size_t) k];
            work[(size_t) (2 * k)]     *= g;
            work[(size_t) (2 * k + 1)] *= g;
        }

        inverseFFT.performRealOnlyInverseTransform (work.data());

        auto& outFifo = outputFifo[(size_t) ch];
        for (int i = 0; i < fftSize; ++i)
        {
            const int idx = (fifoWritePos + i) & (fftSize - 1);
            outFifo[(size_t) idx] += work[(size_t) i] * window[(size_t) i] * olaNorm;
        }
    }
}

void AdidDeReverbAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    for (int ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    activeChannels = juce::jlimit (1, 2, totalNumInputChannels);

    for (int n = 0; n < numSamples; ++n)
    {
        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const float inSample = buffer.getSample (ch, n);
            inputFifo[(size_t) ch][(size_t) fifoWritePos] = inSample;

            const float outSample = outputFifo[(size_t) ch][(size_t) fifoWritePos];
            outputFifo[(size_t) ch][(size_t) fifoWritePos] = 0.0f;
            buffer.setSample (ch, n, outSample);
        }

        fifoWritePos = (fifoWritePos + 1) & (fftSize - 1);
        hopCounter++;

        if (hopCounter >= hopSize)
        {
            hopCounter = 0;
            processSpectralFrame();
        }
    }
}

bool AdidDeReverbAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* AdidDeReverbAudioProcessor::createEditor()
{
    return new AdidDeReverbAudioProcessorEditor (*this);
}

void AdidDeReverbAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    xml->setAttribute ("uiScale", static_cast<double> (uiScale.load()));
    copyXmlToBinary (*xml, destData);
}

void AdidDeReverbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        if (xmlState->hasAttribute ("uiScale"))
            setUiScale (static_cast<float> (xmlState->getDoubleAttribute ("uiScale", 1.0)));
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AdidDeReverbAudioProcessor();
}
