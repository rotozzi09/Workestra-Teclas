#include "LayerStrip.h"
#include <cmath>

namespace workestra
{

LayerStrip::LayerStrip (int layerIndex, Layer& layerToControl, std::function<void (int)> onLoadSample)
    : index (layerIndex), layer (layerToControl), loadCallback (std::move (onLoadSample))
{
    const auto letter = juce::String::charToString (static_cast<juce::juce_wchar> ('A' + index));

    titleLabel.setText ("LAYER " + letter, juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xffef6a5b));
    addAndMakeVisible (titleLabel);

    sampleLabel.setText ("No sample loaded", juce::dontSendNotification);
    sampleLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    sampleLabel.setColour (juce::Label::textColourId, juce::Colour (0xff9aa6b2));
    sampleLabel.setMinimumHorizontalScale (0.65f);
    sampleLabel.setTooltip ("Load a WAV, AIFF, FLAC or OGG file for this layer");
    addAndMakeVisible (sampleLabel);

    loadButton.setTooltip ("Load a sample for this layer");
    loadButton.onClick = [this]
    {
        if (loadCallback != nullptr)
            loadCallback (index);
    };
    addAndMakeVisible (loadButton);

    volume.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    volume.setRange (-60.0, 6.0, 0.1);
    volume.setValue (layer.gainDb.load(), juce::dontSendNotification);
    volume.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 15);
    volume.setTextValueSuffix (" dB");
    volume.setTooltip ("Layer volume");
    volume.onValueChange = [this] { layer.gainDb.store (static_cast<float> (volume.getValue())); };
    addAndMakeVisible (volume);

    pan.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    pan.setRange (-100.0, 100.0, 1.0);
    pan.setValue (layer.pan.load() * 100.0f, juce::dontSendNotification);
    pan.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 15);
    pan.setTextValueSuffix (" %");
    pan.setTooltip ("Pan: -100 = left, +100 = right");
    pan.onValueChange = [this] { layer.pan.store (static_cast<float> (pan.getValue() / 100.0)); };
    addAndMakeVisible (pan);

    transpose.setSliderStyle (juce::Slider::LinearHorizontal);
    transpose.setRange (-24.0, 24.0, 1.0);
    transpose.setValue (layer.transposeSemitones.load(), juce::dontSendNotification);
    transpose.setTextBoxStyle (juce::Slider::TextBoxRight, false, 42, 16);
    transpose.setTextValueSuffix (" st");
    transpose.setTooltip ("Layer transposition in semitones");
    transpose.onValueChange = [this] { layer.transposeSemitones.store (static_cast<int> (transpose.getValue())); };
    addAndMakeVisible (transpose);

    release.setSliderStyle (juce::Slider::LinearHorizontal);
    release.setRange (0.01, 5.0, 0.01);
    release.setSkewFactorFromMidPoint (0.35);
    release.setValue (layer.releaseSeconds.load(), juce::dontSendNotification);
    release.setTextBoxStyle (juce::Slider::TextBoxRight, false, 46, 16);
    release.setTextValueSuffix (" s");
    release.setTooltip ("Release time");
    release.onValueChange = [this] { layer.releaseSeconds.store (static_cast<float> (release.getValue())); };
    addAndMakeVisible (release);

    muteButton.setClickingTogglesState (true);
    muteButton.setTooltip ("Mute layer");
    muteButton.onClick = [this] { layer.mute.store (muteButton.getToggleState()); };
    addAndMakeVisible (muteButton);

    soloButton.setClickingTogglesState (true);
    soloButton.setTooltip ("Solo layer");
    soloButton.onClick = [this] { layer.solo.store (soloButton.getToggleState()); };
    addAndMakeVisible (soloButton);

    loopButton.setClickingTogglesState (true);
    loopButton.setTooltip ("Loop the sample continuously");
    loopButton.onClick = [this] { layer.loopEnabled.store (loopButton.getToggleState()); };
    addAndMakeVisible (loopButton);

    channelBox.setTooltip ("MIDI input channel for this layer");
    channelBox.addItem ("Omni", 1);

    for (int channel = 1; channel <= 16; ++channel)
        channelBox.addItem ("CH " + juce::String (channel), channel + 1);

    channelBox.onChange = [this]
    {
        layer.midiChannel.store (channelBox.getSelectedId() - 1);
    };
    styleComboBox (channelBox);
    addAndMakeVisible (channelBox);

    rootBox.setTooltip ("Root note of the loaded sample");

    for (int note = 0; note < 128; ++note)
        rootBox.addItem ("Root " + noteName (note), note + 1);

    rootBox.onChange = [this]
    {
        layer.rootNote.store (rootBox.getSelectedId() - 1);
    };
    styleComboBox (rootBox);
    addAndMakeVisible (rootBox);

    lowBox.setTooltip ("Lowest key this layer responds to");

    for (int note = 0; note < 128; ++note)
        lowBox.addItem ("Low " + noteName (note), note + 1);

    lowBox.onChange = [this]
    {
        auto low = lowBox.getSelectedId() - 1;
        auto high = highBox.getSelectedId() - 1;

        if (low > high)
        {
            high = low;
            highBox.setSelectedId (high + 1, juce::dontSendNotification);
        }

        layer.keyLow.store (low);
        layer.keyHigh.store (high);
    };
    styleComboBox (lowBox);
    addAndMakeVisible (lowBox);

    highBox.setTooltip ("Highest key this layer responds to");

    for (int note = 0; note < 128; ++note)
        highBox.addItem ("High " + noteName (note), note + 1);

    highBox.onChange = [this]
    {
        auto low = lowBox.getSelectedId() - 1;
        auto high = highBox.getSelectedId() - 1;

        if (high < low)
        {
            low = high;
            lowBox.setSelectedId (low + 1, juce::dontSendNotification);
        }

        layer.keyLow.store (low);
        layer.keyHigh.store (high);
    };
    styleComboBox (highBox);
    addAndMakeVisible (highBox);

    styleSlider (volume);
    styleSlider (pan);
    styleSlider (transpose);
    styleSlider (release);

    muteButton.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffd8dee5));
    muteButton.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffef6a5b));
    soloButton.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffd8dee5));
    soloButton.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffe0b64b));
    loopButton.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffd8dee5));
    loopButton.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff5bc0eb));

    loadButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2b333d));
    loadButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffe8edf2));

    refreshFromLayer();
    setSize (200, 340);
}

juce::String LayerStrip::noteName (int note)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const auto clamped = juce::jlimit (0, 127, note);
    const auto octave = clamped / 12 - 1;
    return juce::String (names[clamped % 12]) + juce::String (octave);
}

void LayerStrip::styleComboBox (juce::ComboBox& box)
{
    box.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff20262e));
    box.setColour (juce::ComboBox::textColourId, juce::Colour (0xffe8edf2));
    box.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3b444f));
    box.setColour (juce::ComboBox::arrowColourId, juce::Colour (0xff9aa6b2));
    box.setColour (juce::ComboBox::focusedOutlineColourId, juce::Colour (0xffef6a5b));
}

void LayerStrip::styleSlider (juce::Slider& slider)
{
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffef6a5b));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3b444f));
    slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe8edf2));
    slider.setColour (juce::Slider::trackColourId, juce::Colour (0xffef6a5b));
    slider.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff3b444f));
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8edf2));
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff171b20));
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff3b444f));
}

void LayerStrip::refreshFromLayer()
{
    volume.setValue (layer.gainDb.load(), juce::dontSendNotification);
    pan.setValue (layer.pan.load() * 100.0f, juce::dontSendNotification);
    transpose.setValue (layer.transposeSemitones.load(), juce::dontSendNotification);
    release.setValue (layer.releaseSeconds.load(), juce::dontSendNotification);
    muteButton.setToggleState (layer.mute.load(), juce::dontSendNotification);
    soloButton.setToggleState (layer.solo.load(), juce::dontSendNotification);
    loopButton.setToggleState (layer.loopEnabled.load(), juce::dontSendNotification);
    channelBox.setSelectedId (layer.midiChannel.load() + 1, juce::dontSendNotification);
    rootBox.setSelectedId (layer.rootNote.load() + 1, juce::dontSendNotification);
    lowBox.setSelectedId (layer.keyLow.load() + 1, juce::dontSendNotification);
    highBox.setSelectedId (layer.keyHigh.load() + 1, juce::dontSendNotification);
}

void LayerStrip::setSampleName (const juce::String& name)
{
    sampleLabel.setText (name.isNotEmpty() ? name : "No sample loaded", juce::dontSendNotification);
    sampleLabel.setTooltip (name);
}

void LayerStrip::setPeak (float newPeak)
{
    const auto previous = peak;
    peak = juce::jmax (newPeak, peak * 0.86f);

    if (newPeak > 0.0001f || std::abs (peak - previous) > 0.0005f)
    {
        if (meterBounds.isEmpty())
            repaint();
        else
            repaint (meterBounds);
    }
}

void LayerStrip::paint (juce::Graphics& graphics)
{
    auto bounds = getLocalBounds().toFloat();
    graphics.setColour (juce::Colour (0xff1f252c));
    graphics.fillRoundedRectangle (bounds, 6.0f);

    graphics.setColour (juce::Colour (0xff323b45));
    graphics.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    const auto meterArea = meterBounds.toFloat();
    graphics.setColour (juce::Colour (0xff111418));
    graphics.fillRoundedRectangle (meterArea, 3.0f);

    const auto level = juce::jlimit (0.0f, 1.0f, std::sqrt (peak));
    const auto filledHeight = meterArea.getHeight() * level;

    if (filledHeight > 0.0f)
    {
        const auto filled = meterArea.withTop (meterArea.getBottom() - filledHeight);

        graphics.setGradientFill (juce::ColourGradient (juce::Colour (0xff5bc0eb), filled.getBottomLeft(),
                                                         juce::Colour (0xffef6a5b), filled.getTopLeft(), false));
        graphics.fillRoundedRectangle (filled, 3.0f);
    }
}

void LayerStrip::resized()
{
    meterBounds = getLocalBounds().reduced (8).removeFromRight (6);
    auto area = getLocalBounds().reduced (8);
    area.removeFromRight (10);

    titleLabel.setBounds (area.removeFromTop (18));
    area.removeFromTop (2);

    loadButton.setBounds (area.removeFromTop (24));
    area.removeFromTop (3);

    sampleLabel.setBounds (area.removeFromTop (15));
    area.removeFromTop (5);

    auto knobs = area.removeFromTop (66);
    volume.setBounds (knobs.removeFromLeft (knobs.getWidth() / 2).reduced (2, 0));
    pan.setBounds (knobs.reduced (2, 0));
    area.removeFromTop (3);

    auto muteSolo = area.removeFromTop (22);
    muteButton.setBounds (muteSolo.removeFromLeft (muteSolo.getWidth() / 2).reduced (1, 0));
    soloButton.setBounds (muteSolo.reduced (1, 0));
    area.removeFromTop (2);

    channelBox.setBounds (area.removeFromTop (22));
    area.removeFromTop (2);
    rootBox.setBounds (area.removeFromTop (22));
    area.removeFromTop (2);
    lowBox.setBounds (area.removeFromTop (22));
    area.removeFromTop (2);
    highBox.setBounds (area.removeFromTop (22));
    area.removeFromTop (3);

    transpose.setBounds (area.removeFromTop (22));
    release.setBounds (area.removeFromTop (22));
    area.removeFromTop (3);

    loopButton.setBounds (area.removeFromTop (22));
}

} // namespace workestra
