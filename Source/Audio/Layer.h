#pragma once

#include "SampleData.h"
#include "Voice.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <memory>

namespace workestra
{

class Layer
{
public:
    static constexpr int voiceCount = 64;

    Layer();
    ~Layer();

    void prepare (double sampleRate, int maximumBlockSize);
    void reset();

    void setSample (std::unique_ptr<SampleData> newSample);
    void collectGarbage();

    void noteOn (int note, int channel, float velocity);
    void noteOff (int note, int channel, bool sustainDown);
    void sustainPedal (int channel, bool down);
    void allNotesOff (int channel, bool immediate);

    void setPitchBend (float semitones) noexcept { pitchBendSemitones.store (semitones); }

    void render (juce::AudioBuffer<float>& destination, int numSamples, bool anySoloActive);

    bool hasSample() const noexcept { return sampleLoaded.load (std::memory_order_acquire); }
    float getPeakLevel() const noexcept { return peakLevel.load (std::memory_order_relaxed); }
    double getSampleRate() const noexcept { return currentSampleRate; }

    std::atomic<float> gainDb { 0.0f };
    std::atomic<float> pan { 0.0f };
    std::atomic<bool> mute { false };
    std::atomic<bool> solo { false };
    std::atomic<int> midiChannel { 0 };      // 0 = Omni, 1..16 = specific channel
    std::atomic<int> keyLow { 0 };
    std::atomic<int> keyHigh { 127 };
    std::atomic<int> transposeSemitones { 0 };
    std::atomic<int> rootNote { 60 };
    std::atomic<bool> loopEnabled { false };
    std::atomic<float> releaseSeconds { 0.25f };

private:
    static constexpr int retiredCapacity = 64;

    void processPendingSample() noexcept;
    void pushRetired (SampleData* sample) noexcept;
    Voice& chooseVoice() noexcept;
    double pitchRatioFor (int note) const noexcept;

    std::array<Voice, voiceCount> voices {};
    std::atomic<SampleData*> pendingSample { nullptr };
    std::atomic<SampleData*> emergencyRetired { nullptr };
    SampleData* activeSample = nullptr;

    juce::AbstractFifo retiredFifo { retiredCapacity };
    std::array<SampleData*, retiredCapacity> retiredSamples {};

    std::atomic<bool> sampleLoaded { false };
    std::atomic<float> peakLevel { 0.0f };
    std::atomic<float> pitchBendSemitones { 0.0f };

    double currentSampleRate = 44100.0;
    std::uint64_t ageCounter = 0;
    float currentGain = 1.0f;
    float currentPan = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Layer)
};

} // namespace workestra
