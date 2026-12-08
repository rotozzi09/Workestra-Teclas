#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <memory>

namespace workestra
{

struct SampleData
{
    juce::AudioBuffer<float> buffer;
    double sourceSampleRate = 44100.0;
    juce::String name;

    int getNumSamples() const noexcept { return buffer.getNumSamples(); }
    int getNumChannels() const noexcept { return buffer.getNumChannels(); }
    bool isStereo() const noexcept { return buffer.getNumChannels() > 1; }
};

/** Loads a complete audio file into memory. Must be called off the audio thread. */
std::unique_ptr<SampleData> loadSampleFromFile (const juce::File& file,
                                                juce::AudioFormatManager& formatManager,
                                                juce::String& errorMessage);

} // namespace workestra
