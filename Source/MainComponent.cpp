#include "MainComponent.h"

MainComponent::MainComponent()
{
    setSize (1280, 820);
    setOpaque (true);

    titleLabel.setText ("WORKESTRA TECLAS", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xffef6a5b));
    addAndMakeVisible (titleLabel);

    subtitleLabel.setText ("Live keyboard workstation - Phase 1", juce::dontSendNotification);
    subtitleLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
    subtitleLabel.setColour (juce::Label::textColourId, juce::Colour (0xff9aa6b2));
    addAndMakeVisible (subtitleLabel);

    statusLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
    statusLabel.setColour (juce::Label::textColourId, juce::Colour (0xff9aa6b2));
    statusLabel.setJustificationType (juce::Justification::centredRight);
    statusLabel.setMinimumHorizontalScale (0.7f);
    statusLabel.setText ("Initialising audio...", juce::dontSendNotification);
    addAndMakeVisible (statusLabel);

    masterLabel.setText ("MASTER", juce::dontSendNotification);
    masterLabel.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    masterLabel.setColour (juce::Label::textColourId, juce::Colour (0xffd8dee5));
    masterLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (masterLabel);

    masterSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    masterSlider.setRange (-60.0, 6.0, 0.1);
    masterSlider.setValue (engine->masterGainDb.load(), juce::dontSendNotification);
    masterSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 20);
    masterSlider.setTextValueSuffix (" dB");
    masterSlider.setColour (juce::Slider::trackColourId, juce::Colour (0xffef6a5b));
    masterSlider.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff3b444f));
    masterSlider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe8edf2));
    masterSlider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8edf2));
    masterSlider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff171b20));
    masterSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff3b444f));
    masterSlider.onValueChange = [this]
    {
        engine->masterGainDb.store (static_cast<float> (masterSlider.getValue()));
    };
    addAndMakeVisible (masterSlider);

    settingsButton.onClick = [this] { openAudioSettings(); };
    settingsButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2b333d));
    settingsButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffe8edf2));
    addAndMakeVisible (settingsButton);

    panicButton.onClick = [this] { engine->panic(); };
    panicButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff5a2626));
    panicButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xfff4d7d7));
    addAndMakeVisible (panicButton);

    keyboard.setAvailableRange (36, 96);
    keyboard.setKeyWidth (26.0f);
    keyboard.setScrollButtonsVisible (true);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setLowestVisibleKey (36);
    keyboard.setMidiChannel (1);
    keyboard.setVelocity (0.8f, true);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe8edf2));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff111418));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff6c7784));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour (0x44ef6a5b));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0xffef6a5b));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colour (0x33000000));
    addAndMakeVisible (keyboard);

    keyboardLabel.setText ("KEYBOARD - click to play, or use a connected MIDI controller", juce::dontSendNotification);
    keyboardLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
    keyboardLabel.setColour (juce::Label::textColourId, juce::Colour (0xff9aa6b2));
    addAndMakeVisible (keyboardLabel);

    for (int i = 0; i < layerCount; ++i)
    {
        layerStrips[static_cast<size_t> (i)] = std::make_unique<workestra::LayerStrip> (
            i,
            engine->getLayer (i),
            [this] (int layerIndex) { loadSampleForLayer (layerIndex); });

        addAndMakeVisible (*layerStrips[static_cast<size_t> (i)]);
    }

    tooltipWindow = std::make_unique<juce::TooltipWindow> (this, 700);

    setAudioChannels (0, 2);
    engine->registerMidiInputs (deviceManager);
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    stopTimer();
    engine->unregisterMidiInputs (deviceManager);
    shutdownAudio();
    fileChooser.reset();
    tooltipWindow.reset();

    for (auto& strip : layerStrips)
        strip.reset();
}

void MainComponent::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    engine->prepare (sampleRate, samplesPerBlockExpected);
}

void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    if (bufferToFill.buffer == nullptr)
        return;

    engine->render (*bufferToFill.buffer, bufferToFill.startSample, bufferToFill.numSamples);
}

void MainComponent::releaseResources()
{
    engine->release();
}

void MainComponent::timerCallback()
{
    for (int i = 0; i < layerCount; ++i)
        layerStrips[static_cast<size_t> (i)]->setPeak (engine->getLayer (i).getPeakLevel());

    engine->collectGarbage();
    updateStatus();
}

void MainComponent::updateStatus()
{
    if (auto* device = deviceManager.getCurrentAudioDevice())
    {
        const auto sampleRate = device->getCurrentSampleRate();
        const auto blockSize = device->getCurrentBufferSizeSamples();
        const auto latency = sampleRate > 0.0
                                 ? (static_cast<double> (device->getOutputLatencyInSamples()) * 1000.0 / sampleRate)
                                 : 0.0;
        const auto cpu = deviceManager.getCpuUsage() * 100.0;
        const auto peak = engine->getMasterPeak();
        const auto peakDb = peak > 0.0f
                                ? juce::Decibels::gainToDecibels (peak)
                                : -100.0f;

        statusLabel.setText (device->getName()
                                 + "  |  " + juce::String (sampleRate, 0) + " Hz"
                                 + "  |  " + juce::String (blockSize) + " smp"
                                 + "  |  " + juce::String (latency, 1) + " ms out"
                                 + "  |  CPU " + juce::String (cpu, 1) + "%"
                                 + "  |  OUT " + juce::String (peakDb, 1) + " dB pk",
                             juce::dontSendNotification);
    }
    else
    {
        statusLabel.setText ("No audio device - open Audio / MIDI", juce::dontSendNotification);
    }
}

void MainComponent::openAudioSettings()
{
    auto selector = std::make_unique<juce::AudioDeviceSelectorComponent> (deviceManager,
                                                                         0, 0,
                                                                         1, 2,
                                                                         true,
                                                                         false,
                                                                         true,
                                                                         false);
    selector->setSize (560, 500);

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (selector.release());
    options.dialogTitle = "Audio & MIDI settings";
    options.dialogBackgroundColour = juce::Colour (0xff171b20);
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = true;
    options.componentToCentreAround = this;
    options.launchAsync();
}

void MainComponent::loadSampleForLayer (int layerIndex)
{
    if (! juce::isPositiveAndBelow (layerIndex, layerCount))
        return;

    const auto letter = juce::String::charToString (static_cast<juce::juce_wchar> ('A' + layerIndex));

    fileChooser = std::make_unique<juce::FileChooser> ("Load sample for layer " + letter,
                                                       juce::File::getSpecialLocation (juce::File::userMusicDirectory),
                                                       "*.wav;*.aif;*.aiff;*.flac;*.ogg");

    juce::Component::SafePointer<MainComponent> safeThis (this);

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                  | juce::FileBrowserComponent::canSelectFiles,
                              [safeThis, layerIndex] (const juce::FileChooser& chooser)
    {
        if (safeThis == nullptr)
            return;

        const auto file = chooser.getResult();

        if (! file.existsAsFile())
            return;

        auto* self = safeThis.getComponent();
        self->layerStrips[static_cast<size_t> (layerIndex)]->setSampleName ("Loading...");

        self->engine->loadSample (layerIndex, file,
                                  [safeThis, layerIndex] (bool success,
                                                          const juce::String& error,
                                                          const juce::String& sampleName)
        {
            if (safeThis == nullptr)
                return;

            auto* main = safeThis.getComponent();

            if (success)
            {
                main->layerStrips[static_cast<size_t> (layerIndex)]->setSampleName (sampleName);
            }
            else
            {
                main->layerStrips[static_cast<size_t> (layerIndex)]->setSampleName ("Load failed");
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                        "Sample load failed",
                                                        error.isEmpty() ? "The file could not be loaded." : error);
            }
        });
    });
}

void MainComponent::paint (juce::Graphics& graphics)
{
    graphics.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b222a), 0.0f, 0.0f,
                                                    juce::Colour (0xff12161b), 0.0f, static_cast<float> (getHeight()),
                                                    false));
    graphics.fillRect (getLocalBounds());

    graphics.setColour (juce::Colour (0xff2a333d));
    graphics.fillRect (0, 0, getWidth(), 2);

    graphics.setColour (juce::Colour (0xffef6a5b));
    graphics.fillRect (12, 60, 96, 2);
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced (12);
    auto header = area.removeFromTop (54);

    auto titleArea = header.removeFromLeft (360);
    titleLabel.setBounds (titleArea.removeFromTop (30));
    subtitleLabel.setBounds (titleArea.removeFromTop (20));

    auto controls = header.removeFromRight (540);
    masterLabel.setBounds (controls.removeFromLeft (62).reduced (0, 14));
    masterSlider.setBounds (controls.removeFromLeft (176).reduced (0, 10));
    controls.removeFromLeft (10);
    panicButton.setBounds (controls.removeFromLeft (82).reduced (2, 11));
    controls.removeFromLeft (6);
    settingsButton.setBounds (controls.removeFromLeft (136).reduced (2, 11));

    statusLabel.setBounds (area.removeFromTop (18));

    area.removeFromTop (4);
    auto stripsArea = area.removeFromTop (352);
    const int gap = 6;
    const int stripWidth = (stripsArea.getWidth() - gap * (layerCount - 1)) / layerCount;

    for (int i = 0; i < layerCount; ++i)
    {
        auto strip = stripsArea.removeFromLeft (stripWidth);
        layerStrips[static_cast<size_t> (i)]->setBounds (strip);

        if (i < layerCount - 1)
            stripsArea.removeFromLeft (gap);
    }

    area.removeFromTop (8);
    auto keyboardArea = area;
    keyboardLabel.setBounds (keyboardArea.removeFromTop (18));
    keyboard.setBounds (keyboardArea.reduced (0, 2));
}
