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

    // 2. Late-reverb power estimation + frequency-dependent weighting
    // Mode VOICE: targets room reflections (200 Hz - 7 kHz), stronger tail suppression
    // Mode INST (Accordion/Instruments): gentler floor & harmonic preservation
    const float decayTimeSec = instMode
        ? juce::jmap (focus, 0.45f, 0.14f)
        : juce::jmap (focus, 0.32f, 0.09f);

    const float decayCoeff = std::exp (-hopSec / decayTimeSec);
    const float overSub    = instMode
        ? juce::jmap (amount, 0.0f, 1.55f)
        : juce::jmap (amount, 0.0f, 2.35f);
    const float minGain    = instMode
        ? juce::jmap (amount, 1.0f, 0.16f)
        : juce::jmap (amount, 1.0f, 0.06f);
    const float attackG    = instMode ? 0.42f : 0.52f;
    const float releaseG   = instMode
        ? juce::jmap (focus, 0.18f, 0.34f)
        : juce::jmap (focus, 0.24f, 0.44f);

    float avgGain = 0.0f;
    const float nyquist = static_cast<float> (sr) * 0.5f;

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

        // Fast smoothed power
        smoothPower[(size_t) k] = 0.65f * smoothPower[(size_t) k] + 0.35f * pwr;

        // Track late reverb tail using minimum-biased exponential decay
        const float currentR = reverbEst[(size_t) k];
        const float decayedR = currentR * decayCoeff + smoothPower[(size_t) k] * (1.0f - decayCoeff);
        if (smoothPower[(size_t) k] < currentR)
            reverbEst[(size_t) k] = 0.55f * currentR + 0.45f * smoothPower[(size_t) k];
        else
            reverbEst[(size_t) k] = decayedR;

        // Subtle band weighting (less low-end thinning, focused on room reflections)
        const float freqHz = (static_cast<float> (k) / static_cast<float> (numBins - 1)) * nyquist;
        float bandWeight = 1.0f;
        if (freqHz < 120.0f)
            bandWeight = instMode ? 0.35f : 0.50f;
        else if (freqHz > 180.0f && freqHz < 5500.0f)
            bandWeight = instMode ? 1.00f : 1.15f;
        else if (freqHz > 8500.0f)
            bandWeight = instMode ? 0.65f : 0.85f;

        const float estLate = reverbEst[(size_t) k] * overSub * bandWeight;
        const float cleanPwr = std::max (0.0f, pwr - estLate);
        float targetG = cleanPwr / (pwr + kEpsilon);
        targetG = juce::jlimit (minGain, 1.0f, targetG);

        if (amount <= 0.001f)
            targetG = 1.0f;

        tempGain[(size_t) k] = targetG;
    }

    // 3. Frequency smoothing (3-bin kernel) + temporal attack/release smoothing
    for (int k = 0; k < numBins; ++k)
    {
        float gSmoothed = tempGain[(size_t) k];
        if (k > 0 && k < numBins - 1)
            gSmoothed = 0.25f * tempGain[(size_t) (k - 1)]
                      + 0.50f * tempGain[(size_t) k]
                      + 0.25f * tempGain[(size_t) (k + 1)];

        const float pg = prevGain[(size_t) k];
        const float coeff = (gSmoothed > pg) ? attackG : releaseG;
        const float finalG = pg + coeff * (gSmoothed - pg);
        prevGain[(size_t) k]  = finalG;
        frameGain[(size_t) k] = finalG;

        avgGain += finalG;
    }

    avgGain /= static_cast<float> (numBins);
    const float grDb = juce::jlimit (-24.0f, 0.0f, 20.0f * std::log10 (std::max (avgGain, 1.0e-3f)));
    currentReductionDb.store (grDb);

    // 4. Apply gain mask, inverse FFT, and overlap-add back into output FIFO
    // Hann window at 75% overlap sums to 2.0 (analysis only = 2.0, analysis*synthesis = 1.5)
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
    copyXmlToBinary (*xml, destData);
}

void AdidDeReverbAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AdidDeReverbAudioProcessor();
}
