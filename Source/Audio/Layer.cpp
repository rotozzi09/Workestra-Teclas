#include "Layer.h"
#include <cmath>

namespace workestra
{

Layer::Layer() = default;

Layer::~Layer()
{
    if (auto* pending = pendingSample.exchange (nullptr))
        delete pending;

    if (auto* overflow = emergencyRetired.exchange (nullptr))
        delete overflow;

    collectGarbage();

    delete activeSample;
    activeSample = nullptr;
}

void Layer::prepare (double newSampleRate, int maximumBlockSize)
{
    currentSampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    juce::ignoreUnused (maximumBlockSize);
    currentGain = mute.load() ? 0.0f : juce::Decibels::decibelsToGain (gainDb.load());
    currentPan = pan.load();
    reset();
}

void Layer::reset()
{
    for (auto& voice : voices)
        voice.kill();

    peakLevel.store (0.0f);
}

void Layer::setSample (std::unique_ptr<SampleData> newSample)
{
    auto* raw = newSample.release();

    if (auto* previous = pendingSample.exchange (raw))
        delete previous;
}

void Layer::collectGarbage()
{
    if (auto* overflow = emergencyRetired.exchange (nullptr))
        delete overflow;

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    retiredFifo.prepareToRead (retiredFifo.getNumReady(), start1, size1, start2, size2);

    for (int i = 0; i < size1; ++i)
        delete retiredSamples[static_cast<size_t> (start1 + i)];

    for (int i = 0; i < size2; ++i)
        delete retiredSamples[static_cast<size_t> (start2 + i)];

    retiredFifo.finishedRead (size1 + size2);
}

void Layer::processPendingSample() noexcept
{
    if (auto* incoming = pendingSample.exchange (nullptr))
    {
        for (auto& voice : voices)
            voice.kill();

        auto* previous = activeSample;
        activeSample = incoming;
        sampleLoaded.store (true, std::memory_order_release);

        if (previous != nullptr)
            pushRetired (previous);
    }
}

void Layer::pushRetired (SampleData* sample) noexcept
{
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    retiredFifo.prepareToWrite (1, start1, size1, start2, size2);

    if (size1 + size2 >= 1)
    {
        retiredSamples[static_cast<size_t> (start1)] = sample;
        retiredFifo.finishedWrite (size1 + size2);
    }
    else
    {
        auto* expected = static_cast<SampleData*> (nullptr);

        if (! emergencyRetired.compare_exchange_strong (expected, sample))
        {
            // Extremely unlikely: keep the process alive rather than deleting
            // memory from the audio thread. The leaked pointer is tied to a
            // pathological load storm, not normal operation.
        }
    }
}

Voice& Layer::chooseVoice() noexcept
{
    for (auto& voice : voices)
        if (! voice.active)
            return voice;

    Voice* quietest = nullptr;

    for (auto& voice : voices)
    {
        if (voice.sustained)
            continue;

        if (quietest == nullptr
            || voice.env < quietest->env
            || (voice.env == quietest->env && voice.age < quietest->age))
            quietest = &voice;
    }

    if (quietest == nullptr)
    {
        for (auto& voice : voices)
            if (quietest == nullptr || voice.age < quietest->age)
                quietest = &voice;
    }

    return *quietest;
}

double Layer::pitchRatioFor (int note) const noexcept
{
    const auto semitones = static_cast<double> (note
                                                + transposeSemitones.load()
                                                - rootNote.load())
                         + static_cast<double> (pitchBendSemitones.load());
    const auto sampleRateRatio = activeSample != nullptr && activeSample->sourceSampleRate > 0.0
                                     ? currentSampleRate / activeSample->sourceSampleRate
                                     : 1.0;
    return std::pow (2.0, semitones / 12.0) * sampleRateRatio;
}

void Layer::noteOn (int note, int channel, float velocity)
{
    processPendingSample();

    if (activeSample == nullptr || activeSample->getNumSamples() == 0)
        return;

    if (note < keyLow.load() || note > keyHigh.load())
        return;

    auto& voice = chooseVoice();
    voice.start (*activeSample,
                 note,
                 channel,
                 velocity,
                 pitchRatioFor (note),
                 currentSampleRate,
                 ++ageCounter);
}

void Layer::noteOff (int note, int channel, bool sustainDown)
{
    for (auto& voice : voices)
    {
        if (! voice.active || voice.note != note || voice.channel != channel)
            continue;

        if (sustainDown)
            voice.sustained = true;
        else
            voice.release (releaseSeconds.load(), currentSampleRate);
    }
}

void Layer::sustainPedal (int channel, bool down)
{
    if (down)
        return;

    for (auto& voice : voices)
    {
        if (voice.active && voice.sustained && voice.channel == channel)
            voice.release (releaseSeconds.load(), currentSampleRate);
    }
}

void Layer::allNotesOff (int channel, bool immediate)
{
    for (auto& voice : voices)
    {
        if (! voice.active || (channel != 0 && voice.channel != channel))
            continue;

        if (immediate)
            voice.kill();
        else
            voice.release (releaseSeconds.load(), currentSampleRate);
    }

    peakLevel.store (0.0f);
}

void Layer::render (juce::AudioBuffer<float>& destination, int numSamples, bool anySoloActive)
{
    numSamples = juce::jmin (numSamples, destination.getNumSamples());

    if (numSamples <= 0 || destination.getNumChannels() < 2)
        return;

    destination.clear (0, numSamples);
    processPendingSample();

    if (activeSample == nullptr)
    {
        peakLevel.store (0.0f);
        return;
    }

    const bool silenced = mute.load() || (anySoloActive && ! solo.load());
    const auto targetGain = silenced ? 0.0f : juce::Decibels::decibelsToGain (gainDb.load());
    const auto targetPan = juce::jlimit (-1.0f, 1.0f, pan.load());
    const bool loop = loopEnabled.load();
    const auto bend = pitchBendSemitones.load();
    const auto transpose = transposeSemitones.load();
    const auto root = rootNote.load();

    const auto tuningMultiplier = std::pow (2.0,
                                            (static_cast<double> (transpose - root)
                                             + static_cast<double> (bend)) / 12.0);

    bool anyVoiceActive = false;

    for (auto& voice : voices)
    {
        if (! voice.active || voice.sample == nullptr)
            continue;

        anyVoiceActive = true;
        const auto sourceSampleRate = voice.sample->sourceSampleRate > 0.0
                                          ? voice.sample->sourceSampleRate
                                          : currentSampleRate;
        voice.ratio = tuningMultiplier * voice.pitchFactor * (currentSampleRate / sourceSampleRate);
        voice.render (destination, numSamples, loop);
    }

    if (! anyVoiceActive)
    {
        currentGain = targetGain;
        currentPan = targetPan;
        peakLevel.store (0.0f, std::memory_order_relaxed);
        return;
    }

    const auto startAngle = (currentPan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
    const auto endAngle = (targetPan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;

    auto leftGain = std::cos (startAngle) * currentGain;
    auto rightGain = std::sin (startAngle) * currentGain;
    const auto endLeftGain = std::cos (endAngle) * targetGain;
    const auto endRightGain = std::sin (endAngle) * targetGain;
    const auto leftGainStep = (endLeftGain - leftGain) / static_cast<float> (numSamples);
    const auto rightGainStep = (endRightGain - rightGain) / static_cast<float> (numSamples);

    auto* outputLeft = destination.getWritePointer (0);
    auto* outputRight = destination.getWritePointer (1);
    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        leftGain += leftGainStep;
        rightGain += rightGainStep;

        const auto left = outputLeft[i] * leftGain;
        const auto right = outputRight[i] * rightGain;

        outputLeft[i] = left;
        outputRight[i] = right;

        peak = juce::jmax (peak, juce::jmax (std::abs (left), std::abs (right)));
    }

    currentGain = targetGain;
    currentPan = targetPan;
    peakLevel.store (peak, std::memory_order_relaxed);
}

} // namespace workestra
