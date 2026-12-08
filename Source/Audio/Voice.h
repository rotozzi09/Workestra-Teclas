#pragma once

#include "SampleData.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace workestra
{

struct Voice
{
    bool active = false;
    bool sustained = false;
    bool releasing = false;
    const SampleData* sample = nullptr;
    int note = -1;
    int channel = 1;
    float velocity = 0.0f;
    double position = 0.0;
    double ratio = 1.0;
    float env = 0.0f;
    float attackStep = 0.01f;
    float releaseStep = 0.01f;
    std::uint64_t age = 0;

    void start (const SampleData& newSample,
                int newNote,
                int newChannel,
                float newVelocity,
                double newRatio,
                double sampleRate,
                std::uint64_t newAge) noexcept
    {
        active = true;
        sustained = false;
        releasing = false;
        sample = &newSample;
        note = newNote;
        channel = newChannel;
        velocity = juce::jlimit (0.0f, 1.0f, newVelocity);
        position = 0.0;
        ratio = newRatio;
        env = 0.0f;
        age = newAge;

        const auto attackSamples = juce::jmax (1.0, sampleRate * 0.005);
        attackStep = static_cast<float> (1.0 / attackSamples);
    }

    void release (float releaseSeconds, double sampleRate) noexcept
    {
        if (! active || releasing)
            return;

        releasing = true;
        sustained = false;

        if (env < 0.0001f)
            env = 0.0001f;

        const auto releaseSamples = juce::jmax (1.0, sampleRate * juce::jmax (0.001f, releaseSeconds));
        releaseStep = juce::jmax (0.000001f, env / static_cast<float> (releaseSamples));
    }

    void kill() noexcept
    {
        active = false;
        sustained = false;
        releasing = false;
        sample = nullptr;
        note = -1;
    }

    void render (juce::AudioBuffer<float>& destination, int numSamples, bool loop) noexcept
    {
        if (! active || sample == nullptr)
            return;

        const auto& buffer = sample->buffer;
        const int length = buffer.getNumSamples();

        if (length <= 0 || destination.getNumChannels() < 2)
        {
            kill();
            return;
        }

        const int loopStart = 0;
        const int loopEnd = length;
        const double loopLength = static_cast<double> (loopEnd - loopStart);
        const int crossfadeSamples = loop ? juce::jmin (128, length / 4) : 0;
        const double crossfade = static_cast<double> (crossfadeSamples);
        const int channels = buffer.getNumChannels();

        for (int i = 0; i < numSamples; ++i)
        {
            if (releasing)
            {
                env -= releaseStep;

                if (env <= 0.0f)
                {
                    kill();
                    break;
                }
            }
            else if (env < 1.0f)
            {
                env = juce::jmin (1.0f, env + attackStep);
            }

            if (loop)
            {
                while (position >= loopEnd)
                    position -= loopLength;
            }
            else if (position >= length || position < 0.0)
            {
                kill();
                break;
            }

            float left = 0.0f;
            float right = 0.0f;

            if (loop && crossfadeSamples > 0 && position >= static_cast<double> (loopEnd) - crossfade)
            {
                const auto t = static_cast<float> ((position - (static_cast<double> (loopEnd) - crossfade)) / crossfade);
                const auto headPosition = static_cast<double> (loopStart) + (position - (static_cast<double> (loopEnd) - crossfade));

                const auto tailLeft = interpolate (buffer, 0, position);
                const auto headLeft = interpolate (buffer, 0, headPosition);
                left = tailLeft + (headLeft - tailLeft) * t;

                if (channels > 1)
                {
                    const auto tailRight = interpolate (buffer, 1, position);
                    const auto headRight = interpolate (buffer, 1, headPosition);
                    right = tailRight + (headRight - tailRight) * t;
                }
                else
                {
                    right = left;
                }
            }
            else
            {
                left = interpolate (buffer, 0, position);

                if (channels > 1)
                    right = interpolate (buffer, 1, position);
                else
                    right = left;
            }

            const auto amplitude = velocity * env;
            destination.addSample (0, i, left * amplitude);
            destination.addSample (1, i, right * amplitude);

            position += ratio;
        }
    }

private:
    static float interpolate (const juce::AudioBuffer<float>& buffer, int channel, double position) noexcept
    {
        const int length = buffer.getNumSamples();

        if (length <= 0)
            return 0.0f;

        if (position <= 0.0)
            return buffer.getSample (channel, 0);

        if (position >= static_cast<double> (length - 1))
            return buffer.getSample (channel, length - 1);

        const auto index = static_cast<int> (position);
        const auto fraction = static_cast<float> (position - static_cast<double> (index));
        const auto a = buffer.getSample (channel, index);
        const auto b = buffer.getSample (channel, index + 1);
        return a + (b - a) * fraction;
    }
};

} // namespace workestra
