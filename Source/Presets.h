#pragma once

#include <array>

//==============================================================================
// Factory presets. For now a preset only carries EQ + output values.
// As each module is built (FET, opto, delay, reverb, tuning), add its fields
// here and fill them in for every preset.
struct Preset
{
    const char* category;   // "" = no section heading in the menu
    const char* name;
    float hpfHz;
    float lowMidDb;
    float presenceDb;
    float airDb;
    float outputDb;
};

inline constexpr std::array<Preset, 13> factoryPresets {{
    //  category     name                    hpf   lowMid  pres   air   out
    { "",           "Default",                80.0f,  0.0f,  0.0f,  0.0f, 0.0f },

    { "R&B",        "Smooth R&B",             80.0f, -2.0f,  1.0f,  4.0f, 0.0f },
    { "R&B",        "Silky Falsetto",        120.0f, -3.0f,  0.5f,  6.0f, 0.0f },
    { "R&B",        "Late Night Slow Jam",    70.0f, -1.0f, -0.5f,  3.0f, 0.0f },
    { "R&B",        "Warm Stack",             90.0f, -1.5f,  0.0f,  3.5f, 0.0f },

    { "Trap",       "Trap Hard Tune",        100.0f, -3.0f,  3.0f,  4.0f, 0.0f },
    { "Trap",       "Melodic Trap",          100.0f, -2.5f,  2.0f,  5.0f, 0.0f },
    { "Trap",       "Dark Auto-Tune",        110.0f, -2.0f,  1.0f,  2.0f, 0.0f },
    { "Trap",       "Ad-Lib Spray",          200.0f, -4.0f,  2.5f,  6.0f, 0.0f },

    { "Radio Ready", "Radio Pop",             90.0f, -2.5f,  2.0f,  5.0f, 0.0f },
    { "Radio Ready", "Clean and Loud",       100.0f, -3.0f,  2.5f,  4.0f, 0.0f },
    { "Radio Ready", "Modern Rap",           100.0f, -3.5f,  3.0f,  3.0f, 0.0f },
    { "Radio Ready", "Intimate Close-Mic",    80.0f, -2.0f,  0.5f,  3.5f, 0.0f },
}};
