#pragma once

#include "Audio/AudioEngine.h"
#include "UI/LayerStrip.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <memory>

class MainComponent final : public juce::AudioAppComponent,
                            private juce::Timer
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
    void timerCallback() override;
    void openAudioSettings();
    void loadSampleForLayer (int layerIndex);
    void updateStatus();

    static constexpr int layerCount = workestra::AudioEngine::layerCount;

    std::shared_ptr<workestra::AudioEngine> engine { std::make_shared<workestra::AudioEngine>() };
    juce::MidiKeyboardComponent keyboard { engine->getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard };
    std::array<std::unique_ptr<workestra::LayerStrip>, layerCount> layerStrips;
    std::unique_ptr<juce::TooltipWindow> tooltipWindow;
    std::unique_ptr<juce::FileChooser> fileChooser;

    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label statusLabel;
    juce::Label masterLabel;
    juce::Label keyboardLabel;
    juce::Slider masterSlider;
    juce::TextButton settingsButton { "Audio / MIDI" };
    juce::TextButton panicButton { "Panic" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
