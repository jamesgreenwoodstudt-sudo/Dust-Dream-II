#pragma once
// Factory patches. Each preset starts from the defaults and overrides values
// in real units (seconds, Hz, 0..1). For choices, use the index.
#include <juce_core/juce_core.h>
#include <vector>
#include <utility>

namespace ddp
{
struct Preset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values;
};

// Helper: set the same value on both channels.
inline void both (Preset& p, const juce::String& id, float v)
{
    p.values.push_back ({ "c1_" + id, v });
    p.values.push_back ({ "c2_" + id, v });
}

inline std::vector<Preset> factoryPresets()
{
    std::vector<Preset> list;

    { Preset p { "Init", {} }; list.push_back (p); }

    { // Slow-swelling, aftertouch-growling brass
        Preset p { "Dream Brass", {} };
        both (p, "saw", 1); both (p, "square", 0); both (p, "feet", 1);
        both (p, "lpf", 0.33f); both (p, "lpfRes", 0.18f); both (p, "hpf", 0.05f);
        both (p, "egIL", 0); both (p, "egA", 0.35f); both (p, "egAL", 0.55f); both (p, "egD", 1.4f);
        both (p, "egR", 0.7f); both (p, "egRL", 0);
        both (p, "ampA", 0.12f); both (p, "ampD", 1.0f); both (p, "ampS", 0.85f); both (p, "ampR", 0.9f);
        both (p, "velBril", 0.45f); both (p, "atBril", 0.55f); both (p, "atLevel", 0.25f);
        p.values.push_back ({ "c2_level", 0.75f });
        p.values.push_back ({ "detune", 11 });
        p.values.push_back ({ "atPitch", 0.25f });
        p.values.push_back ({ "chorusDepth", 0.6f }); p.values.push_back ({ "chorusSpeed", 0.5f });
        list.push_back (p);
    }

    { // Lush ensemble strings
        Preset p { "Big Strings", {} };
        both (p, "saw", 1); both (p, "square", 0);
        p.values.push_back ({ "c2_saw", 0 }); p.values.push_back ({ "c2_square", 1 });
        p.values.push_back ({ "c2_pw", 0.4f }); p.values.push_back ({ "c2_pwmDepth", 0.5f }); p.values.push_back ({ "c2_pwmRate", 0.8f });
        both (p, "hpf", 0.22f); both (p, "lpf", 0.58f); both (p, "lpfRes", 0.05f);
        both (p, "egAL", 0.15f); both (p, "egA", 0.8f); both (p, "egD", 2.0f);
        both (p, "ampA", 0.9f); both (p, "ampD", 2.0f); both (p, "ampS", 0.9f); both (p, "ampR", 1.6f);
        both (p, "velBril", 0.2f); both (p, "atLevel", 0.3f);
        p.values.push_back ({ "detune", 14 });
        p.values.push_back ({ "chorusDepth", 0.85f }); p.values.push_back ({ "chorusSpeed", 0.45f });
        p.values.push_back ({ "lfoRate", 5.5f }); p.values.push_back ({ "lfoVco", 0.12f });
        list.push_back (p);
    }

    { // Slow resonant PWM pad
        Preset p { "Sweep Pad", {} };
        both (p, "saw", 0); both (p, "square", 1);
        both (p, "pw", 0.2f); both (p, "pwmDepth", 0.7f);
        p.values.push_back ({ "c1_pwmRate", 0.3f }); p.values.push_back ({ "c2_pwmRate", 0.45f });
        p.values.push_back ({ "c2_feet", 0 });
        both (p, "lpf", 0.25f); both (p, "lpfRes", 0.55f);
        both (p, "egIL", 0); both (p, "egA", 3.5f); both (p, "egAL", 0.8f); both (p, "egD", 4.0f);
        both (p, "egR", 3.0f); both (p, "egRL", 0.2f);
        both (p, "ampA", 1.8f); both (p, "ampD", 3.0f); both (p, "ampS", 1.0f); both (p, "ampR", 3.5f);
        p.values.push_back ({ "detune", 8 });
        p.values.push_back ({ "chorusDepth", 0.7f });
        list.push_back (p);
    }

    { // Ring-modulated sine bells
        Preset p { "Ring Bells", {} };
        both (p, "saw", 0); both (p, "square", 0); both (p, "sine", 1);
        p.values.push_back ({ "c2_feet", 2 });
        both (p, "ampA", 0.001f); both (p, "ampD", 2.2f); both (p, "ampS", 0); both (p, "ampR", 2.0f);
        both (p, "velLevel", 0.7f);
        p.values.push_back ({ "ringOn", 1 }); p.values.push_back ({ "ringSpeed", 430 });
        p.values.push_back ({ "ringDepth", 0.8f }); p.values.push_back ({ "ringA", 0 }); p.values.push_back ({ "ringD", 1.5f });
        p.values.push_back ({ "chorusDepth", 0.4f });
        list.push_back (p);
    }

    { // Expressive mono-ish lead with glide and aftertouch vibrato
        Preset p { "Touch Lead", {} };
        both (p, "saw", 1);
        p.values.push_back ({ "c2_saw", 0 }); p.values.push_back ({ "c2_square", 1 }); p.values.push_back ({ "c2_pw", 0.55f });
        both (p, "lpf", 0.3f); both (p, "lpfRes", 0.5f);
        both (p, "egAL", 0.5f); both (p, "egA", 0.05f); both (p, "egD", 0.8f);
        both (p, "ampA", 0.01f); both (p, "ampS", 0.9f); both (p, "ampR", 0.3f);
        both (p, "velBril", 0.6f); both (p, "atBril", 0.7f);
        p.values.push_back ({ "porta", 0.12f });
        p.values.push_back ({ "atPitch", 0.5f });
        p.values.push_back ({ "detune", 4 });
        list.push_back (p);
    }

    { // Filtered noise wind with slow sub-osc sweep
        Preset p { "Noise Wind", {} };
        both (p, "saw", 0); both (p, "square", 0); both (p, "noise", 1);
        both (p, "hpf", 0.35f); both (p, "hpfRes", 0.6f); both (p, "lpf", 0.42f); both (p, "lpfRes", 0.75f);
        both (p, "ampA", 2.0f); both (p, "ampS", 1.0f); both (p, "ampR", 4.0f);
        p.values.push_back ({ "lfoWave", 0 }); p.values.push_back ({ "lfoRate", 0.15f }); p.values.push_back ({ "lfoVcf", 0.6f });
        list.push_back (p);
    }

    return list;
}
} // namespace ddp
