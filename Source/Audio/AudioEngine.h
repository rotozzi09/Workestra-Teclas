#pragma once

#include "Layer.h"
#include "MidiEventQueue.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <array>
#include <atomic>
#include <functional>
#include <memory>

namespace workestra
{

class AudioEngine final : public juce::MidiInputCallback,
                          private juce::MidiKeyboardState::Listener,
                          public std::enable_shared_from_this<AudioEngine>
{
public:
    static constexpr int layerCount = 6;

    using LoadCallback = std::function<void (bool success, const juce::String& error, const juce::String& sampleName)>;

    AudioEngine();
    ~AudioEngine() override;

    void prepare (double sampleRate, int maximumBlockSize);
    void release();

    void render (juce::AudioBuffer<float>& output, int startSample, int numSamples);

    void registerMidiInputs (juce::AudioDeviceManager& deviceManager);
    void unregisterMidiInputs (juce::AudioDeviceManager& deviceManager);

    void loadSample (int layerIndex, const juce::File& file, LoadCallback callback);
    void panic();
    void collectGarbage();

    Layer& getLayer (int index) noexcept { return layers[static_cast<size_t> (index)]; }
    const Layer& getLayer (int index) const noexcept { return layers[static_cast<size_t> (index)]; }

    juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState; }
    float getMasterPeak() const noexcept { return masterPeak.load (std::memory_order_relaxed); }

    std::atomic<float> masterGainDb { -6.0f };

private:
    void handleIncomingMidiMessage (juce::MidiInput* source, const juce::MidiMessage& message) override;
    void handleNoteOn (juce::MidiKeyboardState* source, int midiChannel, int midiNoteNumber, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState* source, int midiChannel, int midiNoteNumber, float velocity) override;

    void handleEvent (const MidiEvent& event) noexcept;
    void addLayerToOutput (juce::AudioBuffer<float>& output, int destinationStart, int numSamples) noexcept;
    void applyMasterGain (juce::AudioBuffer<float>& output, int startSample, int numSamples) noexcept;
    static bool matchesChannel (const Layer& layer, int channel) noexcept;

    std::array<Layer, layerCount> layers {};
    juce::MidiKeyboardState keyboardState;
    MidiEventQueue midiQueue;
    std::array<bool, 16> sustainDown {};
    std::array<float, 16> pitchBend {};

    juce::AudioBuffer<float> layerBuffer;
    double currentSampleRate = 44100.0;
    float currentMasterGain = 0.5f;
    std::atomic<float> masterPeak { 0.0f };
    bool midiInputsRegistered = false;
    bool enginePrepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioEngine)
};

} // namespace workestra
