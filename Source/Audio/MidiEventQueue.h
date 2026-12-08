#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <atomic>

namespace workestra
{

struct MidiEvent
{
    enum class Type
    {
        noteOn,
        noteOff,
        sustain,
        allNotesOff,
        panic,
        pitchBend
    };

    Type type = Type::noteOn;
    int channel = 1;
    int note = 0;
    float velocity = 0.0f;
    bool sustainOn = false;
    float pitchBend = 0.0f;
};

/**
    Fixed-size MIDI event queue.

    Producers may run on the MIDI input thread and on the message thread, so they
    are serialised with a spin lock that is never taken by the audio thread. The
    audio thread only reads from the AbstractFifo, which avoids allocations and
    blocking in the callback.
*/
class MidiEventQueue
{
public:
    static constexpr int capacity = 4096;

    bool push (const MidiEvent& event) noexcept
    {
        const juce::SpinLock::ScopedLockType lock (producerLock);

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToWrite (1, start1, size1, start2, size2);

        if (size1 + size2 < 1)
            return false;

        events[static_cast<size_t> (start1)] = event;
        fifo.finishedWrite (size1 + size2);
        return true;
    }

    void clear() noexcept
    {
        const juce::SpinLock::ScopedLockType lock (producerLock);
        fifo.reset();
    }

    template <typename Callback>
    void drain (Callback&& callback) noexcept
    {
        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToRead (fifo.getNumReady(), start1, size1, start2, size2);

        for (int i = 0; i < size1; ++i)
            callback (events[static_cast<size_t> (start1 + i)]);

        for (int i = 0; i < size2; ++i)
            callback (events[static_cast<size_t> (start2 + i)]);

        fifo.finishedRead (size1 + size2);
    }

private:
    std::array<MidiEvent, capacity> events {};
    juce::AbstractFifo fifo { capacity };
    juce::SpinLock producerLock;
};

} // namespace workestra
