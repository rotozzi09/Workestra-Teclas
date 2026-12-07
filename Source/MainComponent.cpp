#include "MainComponent.h"

MainComponent::MainComponent()
{
    setSize (1100, 680);

    titleLabel.setText ("WORKestra TECLAS", juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    titleLabel.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
    addAndMakeVisible (titleLabel);

    for (int i = 0; i < layerCount; ++i)
    {
        layerLabels[static_cast<size_t> (i)].setText (
            "LAYER " + juce::String (juce::String::charToString (static_cast<juce::juce_wchar> ('A' + i))),
            juce::dontSendNotification);
        layerLabels[static_cast<size_t> (i)].setJustificationType (juce::Justification::centred);
        layerLabels[static_cast<size_t> (i)].setColour (juce::Label::backgroundColourId, juce::Colour (0xff252a31));
        layerLabels[static_cast<size_t> (i)].setColour (juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible (layerLabels[static_cast<size_t> (i)]);
    }

    setAudioChannels (0, 2);
}

MainComponent::~MainComponent()
{
    shutdownAudio();
}

void MainComponent::prepareToPlay (int, double)
{
}

void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    bufferToFill.clearActiveBufferRegion();
}

void MainComponent::releaseResources()
{
}

void MainComponent::paint (juce::Graphics& graphics)
{
    graphics.fillAll (juce::Colour (0xff171b20));
    graphics.setColour (juce::Colour (0xff353c45));
    graphics.drawLine (24.0f, 78.0f, static_cast<float> (getWidth() - 24), 78.0f, 1.0f);
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (24);
    titleLabel.setBounds (area.removeFromTop (54));

    area.removeFromTop (28);
    const int gap = 12;
    const int cellWidth = (area.getWidth() - gap * (layerCount - 1)) / layerCount;

    for (int i = 0; i < layerCount; ++i)
    {
        auto cell = area.removeFromLeft (cellWidth);
        layerLabels[static_cast<size_t> (i)].setBounds (cell.removeFromTop (82));

        if (i < layerCount - 1)
            area.removeFromLeft (gap);
    }
}
