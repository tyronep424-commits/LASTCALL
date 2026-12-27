#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

//==============================================================================
// Parameters the EQ needs for one block.
struct EqParams
{
    bool  on         = true;
    float hpfHz      = 80.0f;   // high-pass cutoff
    float lowMidDb   = 0.0f;    // cut around 300 Hz (negative = cut)
    float presenceDb = 0.0f;    // boost/cut around 3.5 kHz
    float airDb      = 0.0f;    // high shelf at 12 kHz (the Air knob)
};

//==============================================================================
// Small allocation-free biquad (RBJ cookbook, transposed direct form II).
// Coefficients are written in place, so retuning never allocates memory.
class Biquad
{
public:
    void reset() noexcept
    {
        z1.fill (0.0f);
        z2.fill (0.0f);
    }

    void setHighPass (double sampleRate, double freq, double q) noexcept
    {
        const auto w = omega (sampleRate, freq);
        const auto cosw = std::cos (w), alpha = std::sin (w) / (2.0 * q);

        setCoeffs ((1.0 + cosw) * 0.5, -(1.0 + cosw), (1.0 + cosw) * 0.5,
                   1.0 + alpha, -2.0 * cosw, 1.0 - alpha);
    }

    void setPeak (double sampleRate, double freq, double q, double gainDb) noexcept
    {
        const auto w = omega (sampleRate, freq);
        const auto cosw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        const auto A = std::pow (10.0, gainDb / 40.0);

        setCoeffs (1.0 + alpha * A, -2.0 * cosw, 1.0 - alpha * A,
                   1.0 + alpha / A, -2.0 * cosw, 1.0 - alpha / A);
    }

    void setHighShelf (double sampleRate, double freq, double q, double gainDb) noexcept
    {
        const auto w = omega (sampleRate, freq);
        const auto cosw = std::cos (w), alpha = std::sin (w) / (2.0 * q);
        const auto A = std::pow (10.0, gainDb / 40.0);
        const auto beta = 2.0 * std::sqrt (A) * alpha;

        setCoeffs (A * ((A + 1.0) + (A - 1.0) * cosw + beta),
                   -2.0 * A * ((A - 1.0) + (A + 1.0) * cosw),
                   A * ((A + 1.0) + (A - 1.0) * cosw - beta),
                   (A + 1.0) - (A - 1.0) * cosw + beta,
                   2.0 * ((A - 1.0) - (A + 1.0) * cosw),
                   (A + 1.0) - (A - 1.0) * cosw - beta);
    }

    float process (int channel, float x) noexcept
    {
        const float y = b0 * x + z1[(size_t) channel];
        z1[(size_t) channel] = b1 * x - a1 * y + z2[(size_t) channel];
        z2[(size_t) channel] = b2 * x - a2 * y;
        return y;
    }

private:
    static double omega (double sampleRate, double freq) noexcept
    {
        // keep the frequency safely below Nyquist
        freq = juce::jmin (freq, sampleRate * 0.45);
        return juce::MathConstants<double>::twoPi * freq / sampleRate;
    }

    void setCoeffs (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = (float) (B0 / A0);
        b1 = (float) (B1 / A0);
        b2 = (float) (B2 / A0);
        a1 = (float) (A1 / A0);
        a2 = (float) (A2 / A0);
    }

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    std::array<float, 2> z1 { 0.0f, 0.0f }, z2 { 0.0f, 0.0f };
};

//==============================================================================
// Vocal EQ: high-pass -> low-mid cut -> presence -> Air shelf.
// Zero latency (all minimum-phase IIR filters).
class EqModule
{
public:
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        initialised = false;
        resetStates();
    }

    void update (const EqParams& p) noexcept
    {
        if (! initialised || p.hpfHz != cur.hpfHz)
            hpf.setHighPass (sampleRate, p.hpfHz, 0.707);

        if (! initialised || p.lowMidDb != cur.lowMidDb)
            lowMid.setPeak (sampleRate, 300.0, 1.0, p.lowMidDb);

        if (! initialised || p.presenceDb != cur.presenceDb)
            presence.setPeak (sampleRate, 3500.0, 0.8, p.presenceDb);

        if (! initialised || p.airDb != cur.airDb)
            air.setHighShelf (sampleRate, 12000.0, 0.6, p.airDb);

        if (p.on && ! cur.on)
            resetStates();   // avoid a click from stale filter memory

        cur = p;
        initialised = true;
    }

    void process (juce::AudioBuffer<float>& buffer) noexcept
    {
        if (! cur.on)
            return;

        const int numChannels = juce::jmin (buffer.getNumChannels(), 2);
        const int numSamples  = buffer.getNumSamples();

        // Bands that are set to 0 dB are skipped entirely to save CPU.
        const bool useLowMid   = std::abs (cur.lowMidDb)   > 0.01f;
        const bool usePresence = std::abs (cur.presenceDb) > 0.01f;
        const bool useAir      = std::abs (cur.airDb)      > 0.01f;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);

            for (int i = 0; i < numSamples; ++i)
            {
                float x = hpf.process (ch, data[i]);

                if (useLowMid)   x = lowMid.process (ch, x);
                if (usePresence) x = presence.process (ch, x);
                if (useAir)      x = air.process (ch, x);

                data[i] = x;
            }
        }
    }

private:
    void resetStates() noexcept
    {
        hpf.reset();
        lowMid.reset();
        presence.reset();
        air.reset();
    }

    double sampleRate = 44100.0;
    bool initialised = false;
    EqParams cur;
    Biquad hpf, lowMid, presence, air;
};
