#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>

class MainComponent final : public juce::AudioAppComponent
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void paint (juce::Graphics& graphics) override;
    void resized() override;

private:
    static constexpr int layerCount = 6;
    std::array<juce::Label, layerCount> layerLabels;
    juce::Label titleLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
