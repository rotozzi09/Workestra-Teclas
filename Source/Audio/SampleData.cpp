#include "SampleData.h"
#include <limits>

namespace workestra
{

std::unique_ptr<SampleData> loadSampleFromFile (const juce::File& file,
                                                juce::AudioFormatManager& formatManager,
                                                juce::String& errorMessage)
{
    errorMessage.clear();

    if (! file.existsAsFile())
    {
        errorMessage = "File not found: " + file.getFullPathName();
        return {};
    }

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));

    if (reader == nullptr)
    {
        errorMessage = "Unsupported or unreadable audio file: " + file.getFileName();
        return {};
    }

    if (reader->lengthInSamples <= 0 || reader->numChannels == 0)
    {
        errorMessage = "The file contains no audio: " + file.getFileName();
        return {};
    }

    const auto length = static_cast<int> (juce::jmin<juce::int64> (reader->lengthInSamples,
                                                                  static_cast<juce::int64> (std::numeric_limits<int>::max())));
    const auto channels = static_cast<int> (juce::jmin<juce::uint32> (reader->numChannels, 2u));

    auto sample = std::make_unique<SampleData>();
    sample->name = file.getFileNameWithoutExtension();
    sample->sourceSampleRate = reader->sampleRate > 0.0 ? reader->sampleRate : 44100.0;
    sample->buffer.setSize (channels, length, false, false, false);

    if (! reader->read (&sample->buffer, 0, length, 0, true, reader->numChannels > 1))
    {
        errorMessage = "Failed to read audio data from: " + file.getFileName();
        return {};
    }

    return sample;
}

} // namespace workestra
