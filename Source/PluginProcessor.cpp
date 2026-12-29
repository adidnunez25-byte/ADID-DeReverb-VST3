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

    for (int b = 0; b < specBands; ++b)
    {
        displayInput[(size_t) b].store (0.0f);
        displayReduction[(size_t) b].store (0.0f);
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
        42.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "focus", 1 },
        "Focus",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        52.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "mode", 1 },
        "Mode",
        juce::StringArray { "VOICE", "INST", "DEEP" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "presence", 1 },
        "Presence",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f),
        50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "analysis", 1 },
        "Analysis",
        juce::StringArray { "SINGLE", "STEREO" },
        0));

    return { params.begin(), params.end() };
}

void AdidDeReverbAudioProcessor::getSpectrumSnapshot (std::array<float, specBands>& outInput,
                                                       std::array<float, specBands>& outReduction) const noexcept
{
    for (int b = 0; b < specBands; ++b)
    {
        outInput[(size_t) b]     = displayInput[(size_t) b].load (std::memory_order_relaxed);
        outReduction[(size_t) b] = displayReduction[(size_t) b].load (std::memory_order_relaxed);
    }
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

    for (int ch = 0; ch < 2; ++ch)
    {
        smoothPower[(size_t) ch].fill (0.0f);
        reverbEst[(size_t) ch].fill (0.0f);
        prevGain[(size_t) ch].fill (1.0f);
        frameGain[(size_t) ch].fill (1.0f);
    }
    tempGain.fill (1.0f);

    for (int b = 0; b < specBands; ++b)
    {
        displayInput[(size_t) b].store (0.0f);
        displayReduction[(size_t) b].store (0.0f);
    }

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
    const float amountPct   = apvts.getRawParameterValue ("dereverb")->load();
    const float focusPct    = apvts.getRawParameterValue ("focus")->load();
    const float presencePct = apvts.getRawParameterValue ("presence")->load();
    const int modeIndex     = juce::jlimit (0, 2, static_cast<int> (apvts.getRawParameterValue ("mode")->load()));
    const int analysisMode  = juce::jlimit (0, 1, static_cast<int> (apvts.getRawParameterValue ("analysis")->load()));
    // 0 = VOICE (balanced natural vocals), 1 = INST (accordion / instruments), 2 = DEEP (heavy room)
    const bool instMode   = (modeIndex == 1);
    const bool deepMode   = (modeIndex == 2);
    const bool stereoInd  = (analysisMode == 1 && activeChannels == 2);

    const float amount   = juce::jlimit (0.0f, 1.0f, amountPct * 0.01f);
    const float focus    = juce::jlimit (0.0f, 1.0f, focusPct * 0.01f);
    // Presence: 50% = neutral (0 dB), 0% = -2.5 dB softer, 100% = +4.2 dB crisp forward air
    const float presNorm = (juce::jlimit (0.0f, 100.0f, presencePct) - 50.0f) / 50.0f;
    const float presDb   = (presNorm >= 0.0f) ? (presNorm * 4.2f) : (presNorm * 2.5f);
    const float presPeak = std::pow (10.0f, presDb / 20.0f);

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

    // 2. Three-profile late-reverb estimation (v1.9.1 - fast-onset concave knob curve + natural feathering)
    // Responds clearly right from low percentages (15-35%) while staying smooth & natural at higher values
    const float smoothAmt = (amount > 0.0f) ? std::pow (amount, 0.58f) : 0.0f;

    float tailDecaySec = juce::jmap (focus, 0.45f, 0.13f);
    float onsetTrack   = 0.095f;
    float overSub      = juce::jmap (smoothAmt, 0.0f, 2.15f);
    float minGain      = juce::jmap (smoothAmt, 1.0f, 0.09f);
    float attackG      = 0.60f;
    float releaseG     = juce::jmap (focus, 0.22f, 0.36f);
    float curveExp     = 0.85f;

    if (instMode)
    {
        tailDecaySec = juce::jmap (focus, 0.60f, 0.22f);
        onsetTrack   = 0.068f;
        overSub      = juce::jmap (smoothAmt, 0.0f, 1.65f);
        minGain      = juce::jmap (smoothAmt, 1.0f, 0.16f);
        attackG      = 0.58f;
        releaseG     = juce::jmap (focus, 0.18f, 0.30f);
        curveExp     = 0.72f;
    }
    else if (deepMode)
    {
        tailDecaySec = juce::jmap (focus, 0.30f, 0.08f);
        onsetTrack   = 0.140f;
        overSub      = juce::jmap (smoothAmt, 0.0f, 2.95f);
        minGain      = juce::jmap (smoothAmt, 1.0f, 0.04f);
        attackG      = 0.52f;
        releaseG     = juce::jmap (focus, 0.28f, 0.44f);
        curveExp     = 1.05f;
    }

    const float decayCoeff = std::exp (-hopSec / tailDecaySec);
    const float nyquist    = static_cast<float> (sr) * 0.5f;

    float weightedGainSum = 0.0f;
    float weightSum       = 0.0f;

    const int numAnalysisPasses = stereoInd ? 2 : 1;

    for (int pass = 0; pass < numAnalysisPasses; ++pass)
    {
        auto& sPwr  = smoothPower[(size_t) pass];
        auto& rEst  = reverbEst[(size_t) pass];
        auto& pGain = prevGain[(size_t) pass];
        auto& fGain = frameGain[(size_t) pass];

        for (int k = 0; k < numBins; ++k)
        {
            float pwr = 0.0f;
            if (stereoInd)
            {
                const auto& work = fftWorkBuffer[(size_t) pass];
                const float re = work[(size_t) (2 * k)];
                const float im = work[(size_t) (2 * k + 1)];
                pwr = re * re + im * im;
            }
            else
            {
                // SINGLE: mono-summed / linked sidechain analysis
                for (int ch = 0; ch < activeChannels; ++ch)
                {
                    const auto& work = fftWorkBuffer[(size_t) ch];
                    const float re = work[(size_t) (2 * k)];
                    const float im = work[(size_t) (2 * k + 1)];
                    pwr = std::max (pwr, re * re + im * im);
                }
            }

            sPwr[(size_t) k] = 0.60f * sPwr[(size_t) k] + 0.40f * pwr;

            const float currentR = rEst[(size_t) k];
            const float sp       = sPwr[(size_t) k];

            if (sp > currentR)
                rEst[(size_t) k] = currentR + onsetTrack * (sp - currentR);
            else
                rEst[(size_t) k] = currentR * decayCoeff + sp * (1.0f - decayCoeff);

            const float freqHz = (static_cast<float> (k) / static_cast<float> (numBins - 1)) * nyquist;
            float bandWeight = 1.0f;
            if (freqHz < 150.0f)
                bandWeight = instMode ? 0.25f : (deepMode ? 0.60f : 0.38f);
            else if (freqHz < 300.0f)
                bandWeight = instMode ? 0.62f : (deepMode ? 0.90f : 0.76f);
            else if (freqHz > 6500.0f)
                bandWeight = instMode ? 0.45f : (deepMode ? 0.85f : 0.60f);

            const float estLate = rEst[(size_t) k] * overSub * bandWeight;
            const float ratio   = juce::jlimit (0.0f, 1.0f, estLate / (pwr + kEpsilon));

            const float drr = pwr / (rEst[(size_t) k] + kEpsilon);
            const float directProtect = instMode
                ? juce::jlimit (0.0f, 1.0f, (drr - 1.05f) / 1.40f)
                : (deepMode
                    ? juce::jlimit (0.0f, 1.0f, (drr - 1.35f) / 1.85f)
                    : juce::jlimit (0.0f, 1.0f, (drr - 1.15f) / 1.55f));

            float targetG = std::pow (juce::jlimit (0.0f, 1.0f, 1.0f - ratio), curveExp);
            targetG = targetG + directProtect * (1.0f - targetG) * (deepMode ? 0.45f : 0.62f);

            if (! instMode && freqHz >= 1200.0f && freqHz <= 4200.0f)
                targetG = juce::jmax (targetG, juce::jmap (smoothAmt, 1.0f, deepMode ? 0.16f : 0.28f));

            targetG = juce::jlimit (minGain, 1.0f, targetG);
            if (amount <= 0.001f)
                targetG = 1.0f;

            tempGain[(size_t) k] = targetG;
        }

        // 5-bin frequency smoothing + temporal smoothing
        for (int k = 0; k < numBins; ++k)
        {
            float gSmoothed = tempGain[(size_t) k];
            // 7-bin gentle Gaussian-like frequency smoothing for ultra-natural, zero-metallic tails
            if (k >= 3 && k < numBins - 3)
            {
                gSmoothed = 0.05f * tempGain[(size_t) (k - 3)]
                          + 0.11f * tempGain[(size_t) (k - 2)]
                          + 0.20f * tempGain[(size_t) (k - 1)]
                          + 0.28f * tempGain[(size_t) k]
                          + 0.20f * tempGain[(size_t) (k + 1)]
                          + 0.11f * tempGain[(size_t) (k + 2)]
                          + 0.05f * tempGain[(size_t) (k + 3)];
            }
            else if (k >= 1 && k < numBins - 1)
            {
                gSmoothed = 0.25f * tempGain[(size_t) (k - 1)]
                          + 0.50f * tempGain[(size_t) k]
                          + 0.25f * tempGain[(size_t) (k + 1)];
            }

            const float pg = pGain[(size_t) k];
            const float coeff = (gSmoothed > pg) ? attackG : releaseG;
            const float finalG = pg + coeff * (gSmoothed - pg);
            pGain[(size_t) k] = finalG;
            fGain[(size_t) k] = finalG;

            const float w = sPwr[(size_t) k] + 1.0e-7f;
            weightedGainSum += finalG * w;
            weightSum       += w;
        }
    }

    // Mirror pass 0 to channel 1 when using SINGLE linked analysis
    if (! stereoInd)
        frameGain[1] = frameGain[0];

    const float avgGain = (weightSum > 0.0f) ? (weightedGainSum / weightSum) : 1.0f;
    const float grDb = juce::jlimit (-24.0f, 0.0f, 20.0f * std::log10 (std::max (avgGain, 1.0e-3f)));
    currentReductionDb.store (grDb);

    // Update lock-free logarithmic 64-band live OLED spectrum snapshot
    constexpr float minFreq = 60.0f;
    const float maxFreq = std::min (16000.0f, nyquist);
    const float logRatio = std::log (maxFreq / minFreq);

    for (int b = 0; b < specBands; ++b)
    {
        const float t0 = static_cast<float> (b) / static_cast<float> (specBands);
        const float t1 = static_cast<float> (b + 1) / static_cast<float> (specBands);
        const float f0 = minFreq * std::exp (logRatio * t0);
        const float f1 = minFreq * std::exp (logRatio * t1);

        int k0 = juce::jlimit (1, numBins - 1, static_cast<int> ((f0 / nyquist) * (numBins - 1)));
        int k1 = juce::jlimit (k0, numBins - 1, static_cast<int> ((f1 / nyquist) * (numBins - 1)));

        float pSum = 0.0f;
        float gMin = 1.0f;
        int count  = 0;
        for (int k = k0; k <= k1; ++k)
        {
            const float p = stereoInd ? std::max (smoothPower[0][(size_t) k], smoothPower[1][(size_t) k])
                                      : smoothPower[0][(size_t) k];
            const float g = stereoInd ? std::min (frameGain[0][(size_t) k], frameGain[1][(size_t) k])
                                      : frameGain[0][(size_t) k];
            pSum += p;
            gMin = std::min (gMin, g);
            ++count;
        }
        const float pAvg = (count > 0) ? (pSum / static_cast<float> (count)) : 0.0f;
        const float db   = 10.0f * std::log10 (pAvg + 1.0e-10f);
        const float normIn = juce::jlimit (0.0f, 1.0f, (db + 52.0f) / 68.0f);

        const float prevIn = displayInput[(size_t) b].load (std::memory_order_relaxed);
        displayInput[(size_t) b].store (prevIn + (normIn > prevIn ? 0.55f : 0.22f) * (normIn - prevIn),
                                        std::memory_order_relaxed);

        const float redNorm = juce::jlimit (0.0f, 1.0f, 1.0f - gMin);
        const float prevRed = displayReduction[(size_t) b].load (std::memory_order_relaxed);
        displayReduction[(size_t) b].store (prevRed + (redNorm > prevRed ? 0.48f : 0.20f) * (redNorm - prevRed),
                                            std::memory_order_relaxed);
    }

    // 4. Apply gain mask + SELECTIVE direct-only vocal boost (v1.9.3)
    // Crucial fix: NEVER boost suppressed reverb-tail bins uniformly!
    // Boost ONLY bins where frameGain is near 1.0 (direct voice / accordion),
    // keeping the room echo bone-dry exactly like v1.9.1 while restoring full voice power!
    const float maxDirectDb = deepMode ? (smoothAmt * 4.8f)
                            : (instMode ? (smoothAmt * 2.8f) : (smoothAmt * 4.0f));
    const float maxDirectLin = std::pow (10.0f, maxDirectDb / 20.0f);
    constexpr float olaNorm  = 1.0f / 1.5f;

    for (int ch = 0; ch < activeChannels; ++ch)
    {
        auto& work = fftWorkBuffer[(size_t) ch];
        const auto& fGain = frameGain[(size_t) ch];
        for (int k = 0; k < numBins; ++k)
        {
            const float freqHz = (static_cast<float> (k) / static_cast<float> (numBins - 1)) * nyquist;
            float presMult = 1.0f;
            if (freqHz > 1400.0f && std::abs (presDb) > 0.01f)
            {
                const float ramp = juce::jlimit (0.0f, 1.0f, (freqHz - 1400.0f) / 2800.0f);
                const float smoothRamp = ramp * ramp * (3.0f - 2.0f * ramp);
                presMult = 1.0f + (presPeak - 1.0f) * smoothRamp;
            }

            // Only apply power boost where the bin is direct foreground (fg high), NOT room tail (fg low)
            const float fg = fGain[(size_t) k];
            const float directMask = fg * fg;
            const float selectiveBoost = 1.0f + (maxDirectLin - 1.0f) * directMask;

            const float g = fg * presMult * selectiveBoost;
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
            // Transparent soft safety limiter protects peaks after auto-makeup gain
            const float safeOut = (std::abs (outSample) > 0.92f) ? std::tanh (outSample) : outSample;
            buffer.setSample (ch, n, safeOut);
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
