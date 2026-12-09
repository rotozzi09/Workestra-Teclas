#pragma once

#include "../Audio/Layer.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

namespace workestra
{

class LayerStrip final : public juce::Component
{
public:
    LayerStrip (int layerIndex, Layer& layer, std::function<void (int)> onLoadSample);

    void paint (juce::Graphics& graphics) override;
    void resized() override;

    void setSampleName (const juce::String& name);
    void setPeak (float newPeak);
    void refreshFromLayer();

private:
    static juce::String noteName (int note);
    static void styleComboBox (juce::ComboBox& box);
    static void styleSlider (juce::Slider& slider);

    const int index;
    Layer& layer;
    std::function<void (int)> loadCallback;

    juce::Label titleLabel;
    juce::Label sampleLabel;
    juce::TextButton loadButton { "Load sample" };
    juce::Slider volume;
    juce::Slider pan;
    juce::Slider transpose;
    juce::Slider release;
    juce::ToggleButton muteButton { "MUTE" };
    juce::ToggleButton soloButton { "SOLO" };
    juce::ToggleButton loopButton { "LOOP" };
    juce::ComboBox channelBox;
    juce::ComboBox rootBox;
    juce::ComboBox lowBox;
    juce::ComboBox highBox;

    juce::Rectangle<int> meterBounds;
    float peak = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LayerStrip)
};

} // namespace workestra
