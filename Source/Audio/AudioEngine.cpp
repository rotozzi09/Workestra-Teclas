#include "AudioEngine.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <algorithm>
#include <cmath>
#include <exception>

namespace workestra
{

AudioEngine::AudioEngine()
{
    keyboardState.addListener (this);

    for (auto& bend : pitchBend)
        bend = 0.0f;
}

AudioEngine::~AudioEngine()
{
    keyboardState.removeListener (this);
    release();
    collectGarbage();
}

void AudioEngine::prepare (double sampleRate, int maximumBlockSize)
{
    midiQueue.clear();
    sustainDown.fill (false);
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    const auto blockSize = juce::jmax (2048, maximumBlockSize);
    layerBuffer.setSize (2, blockSize, false, false, true);
    layerBuffer.clear();

    for (auto& layer : layers)
        layer.prepare (currentSampleRate, blockSize);

    currentMasterGain = juce::Decibels::decibelsToGain (masterGainDb.load());
    enginePrepared = true;
}

void AudioEngine::release()
{
    midiQueue.clear();
    sustainDown.fill (false);

    for (auto& layer : layers)
        layer.reset();

    enginePrepared = false;
}

void AudioEngine::render (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    juce::ScopedNoDenormals noDenormals;

    if (numSamples <= 0)
        return;

    if (! enginePrepared || output.getNumChannels() == 0)
    {
        output.clear (startSample, numSamples);
        return;
    }

    output.clear (startSample, numSamples);

    midiQueue.drain ([this] (const MidiEvent& event)
    {
        handleEvent (event);
    });

    bool anySolo = false;

    for (const auto& layer : layers)
        anySolo = anySolo || layer.solo.load();

    const int chunkSize = layerBuffer.getNumSamples();
    int rendered = 0;

    while (rendered < numSamples)
    {
        const auto currentNumSamples = juce::jmin (chunkSize, numSamples - rendered);

        for (auto& layer : layers)
        {
            layer.render (layerBuffer, currentNumSamples, anySolo);
            addLayerToOutput (output, startSample + rendered, currentNumSamples);
        }

        rendered += currentNumSamples;
    }

    applyMasterGain (output, startSample, numSamples);
}

void AudioEngine::addLayerToOutput (juce::AudioBuffer<float>& output, int destinationStart, int numSamples) noexcept
{
    const auto outputChannels = output.getNumChannels();

    if (outputChannels == 1)
    {
        output.addFrom (0, destinationStart, layerBuffer, 0, 0, numSamples, 0.5f);
        output.addFrom (0, destinationStart, layerBuffer, 1, 0, numSamples, 0.5f);
        return;
    }

    output.addFrom (0, destinationStart, layerBuffer, 0, 0, numSamples);
    output.addFrom (1, destinationStart, layerBuffer, 1, 0, numSamples);

    for (int channel = 2; channel < outputChannels; ++channel)
        output.addFrom (channel, destinationStart, layerBuffer, channel % 2, 0, numSamples);
}

void AudioEngine::applyMasterGain (juce::AudioBuffer<float>& output, int startSample, int numSamples) noexcept
{
    numSamples = juce::jmin (numSamples, output.getNumSamples() - startSample);

    if (numSamples <= 0)
        return;

    const auto target = juce::Decibels::decibelsToGain (masterGainDb.load());
    const auto step = (target - currentMasterGain) / static_cast<float> (numSamples);
    const auto channels = output.getNumChannels();
    auto* channelData = output.getArrayOfWritePointers();
    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        currentMasterGain += step;

        for (int channel = 0; channel < channels; ++channel)
        {
            auto& sample = channelData[channel][startSample + i];
            sample *= currentMasterGain;

            if (sample > 1.0f)
                sample = 1.0f;
            else if (sample < -1.0f)
                sample = -1.0f;

            peak = juce::jmax (peak, std::abs (sample));
        }
    }

    masterPeak.store (peak, std::memory_order_relaxed);
}

void AudioEngine::registerMidiInputs (juce::AudioDeviceManager& deviceManager)
{
    if (midiInputsRegistered)
        return;

    for (const auto& device : juce::MidiInput::getAvailableDevices())
    {
        if (! deviceManager.isMidiInputDeviceEnabled (device.identifier))
            deviceManager.setMidiInputDeviceEnabled (device.identifier, true);
    }

    deviceManager.addMidiInputDeviceCallback ({}, this);
    midiInputsRegistered = true;
}

void AudioEngine::unregisterMidiInputs (juce::AudioDeviceManager& deviceManager)
{
    if (! midiInputsRegistered)
        return;

    deviceManager.removeMidiInputDeviceCallback ({}, this);
    midiInputsRegistered = false;
}

void AudioEngine::loadSample (int layerIndex, const juce::File& file, LoadCallback callback)
{
    if (! juce::isPositiveAndBelow (layerIndex, layerCount))
        return;

    auto self = shared_from_this();

    juce::Thread::launch ([self, layerIndex, file, callback = std::move (callback)]
    {
        juce::String error;
        std::unique_ptr<SampleData> sample;

        try
        {
            juce::AudioFormatManager formatManager;
            formatManager.registerBasicFormats();
            sample = loadSampleFromFile (file, formatManager, error);
        }
        catch (const std::exception& exception)
        {
            error = juce::String ("Unexpected error while loading the sample: ") + exception.what();
        }
        catch (...)
        {
            error = "Unexpected error while loading the sample.";
        }

        if (sample == nullptr)
        {
            if (error.isEmpty())
                error = "The sample could not be loaded.";

            if (callback != nullptr)
            {
                juce::MessageManager::callAsync ([callback, error]
                {
                    callback (false, error, {});
                });
            }

            return;
        }

        const auto sampleName = sample->name;
        self->layers[static_cast<size_t> (layerIndex)].setSample (std::move (sample));

        if (callback != nullptr)
        {
            juce::MessageManager::callAsync ([callback, sampleName]
            {
                callback (true, {}, sampleName);
            });
        }
    });
}

void AudioEngine::panic()
{
    MidiEvent event;
    event.type = MidiEvent::Type::panic;
    midiQueue.push (event);

    for (int channel = 1; channel <= 16; ++channel)
        keyboardState.allNotesOff (channel);
}

void AudioEngine::collectGarbage()
{
    for (auto& layer : layers)
        layer.collectGarbage();
}

void AudioEngine::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& message)
{
    MidiEvent event;
    event.channel = juce::jlimit (1, 16, message.getChannel());

    if (message.isNoteOff())
    {
        event.type = MidiEvent::Type::noteOff;
        event.note = message.getNoteNumber();
        midiQueue.push (event);
    }
    else if (message.isNoteOn())
    {
        event.type = MidiEvent::Type::noteOn;
        event.note = message.getNoteNumber();
        event.velocity = message.getFloatVelocity();
        midiQueue.push (event);
    }
    else if (message.isSustainPedalOn() || message.isSustainPedalOff())
    {
        event.type = MidiEvent::Type::sustain;
        event.sustainOn = message.isSustainPedalOn();
        midiQueue.push (event);
    }
    else if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        event.type = MidiEvent::Type::allNotesOff;
        midiQueue.push (event);
    }
    else if (message.isPitchWheel())
    {
        event.type = MidiEvent::Type::pitchBend;
        event.pitchBend = juce::jlimit (-1.0f, 1.0f,
                                        (static_cast<float> (message.getPitchWheelValue()) - 8192.0f) / 8192.0f);
        midiQueue.push (event);
    }
}

void AudioEngine::handleNoteOn (juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float velocity)
{
    MidiEvent event;
    event.type = MidiEvent::Type::noteOn;
    event.channel = juce::jlimit (1, 16, midiChannel);
    event.note = midiNoteNumber;
    event.velocity = velocity;
    midiQueue.push (event);
}

void AudioEngine::handleNoteOff (juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float)
{
    MidiEvent event;
    event.type = MidiEvent::Type::noteOff;
    event.channel = juce::jlimit (1, 16, midiChannel);
    event.note = midiNoteNumber;
    midiQueue.push (event);
}

bool AudioEngine::matchesChannel (const Layer& layer, int channel) noexcept
{
    const auto layerChannel = layer.midiChannel.load();
    return layerChannel == 0 || layerChannel == channel;
}

void AudioEngine::handleEvent (const MidiEvent& event) noexcept
{
    const auto channel = juce::jlimit (1, 16, event.channel);
    const auto channelIndex = static_cast<size_t> (channel - 1);

    switch (event.type)
    {
        case MidiEvent::Type::noteOn:
            for (auto& layer : layers)
                if (matchesChannel (layer, channel))
                    layer.noteOn (event.note, channel, event.velocity);
            break;

        case MidiEvent::Type::noteOff:
            for (auto& layer : layers)
                if (matchesChannel (layer, channel))
                    layer.noteOff (event.note, channel, sustainDown[channelIndex]);
            break;

        case MidiEvent::Type::sustain:
            sustainDown[channelIndex] = event.sustainOn;

            if (! event.sustainOn)
                for (auto& layer : layers)
                    if (matchesChannel (layer, channel))
                        layer.sustainPedal (channel, false);
            break;

        case MidiEvent::Type::pitchBend:
            pitchBend[channelIndex] = event.pitchBend;

            for (auto& layer : layers)
                if (matchesChannel (layer, channel))
                    layer.setPitchBend (event.pitchBend * 2.0f);
            break;

        case MidiEvent::Type::allNotesOff:
            sustainDown[channelIndex] = false;

            for (auto& layer : layers)
                if (matchesChannel (layer, channel))
                    layer.allNotesOff (channel, true);
            break;

        case MidiEvent::Type::panic:
            for (auto& layer : layers)
                layer.allNotesOff (0, true);

            sustainDown.fill (false);
            break;

        default:
            break;
    }
}

} // namespace workestra
