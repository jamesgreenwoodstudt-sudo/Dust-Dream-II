#pragma once
// Parameter table shared by the processor (layout + engine mapping) and the
// editor (panel layout). Channel parameters exist twice: "c1_" and "c2_".
#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/Params.h"

namespace ddp
{
enum class Kind { Float, Bool, Choice };

struct Info
{
    juce::String id, name, label;
    Kind kind = Kind::Float;
    float min = 0.0f, max = 1.0f, def = 0.0f, centre = 0.0f, step = 0.0f;
    juce::StringArray choices;
    juce::String unit;
};

inline Info F (juce::String id, juce::String name, juce::String label, float mn, float mx, float def,
               float centre = 0.0f, juce::String unit = {}, float step = 0.0f)
{
    Info i; i.id = id; i.name = name; i.label = label; i.min = mn; i.max = mx; i.def = def;
    i.centre = centre; i.unit = unit; i.step = step; return i;
}
inline Info B (juce::String id, juce::String name, juce::String label, bool def)
{
    Info i; i.id = id; i.name = name; i.label = label; i.kind = Kind::Bool; i.max = 1.0f; i.def = def ? 1.0f : 0.0f; return i;
}
inline Info C (juce::String id, juce::String name, juce::String label, juce::StringArray ch, int def)
{
    Info i; i.id = id; i.name = name; i.label = label; i.kind = Kind::Choice; i.choices = ch;
    i.max = (float) (ch.size() - 1); i.def = (float) def; return i;
}

inline std::vector<Info> channelInfos (int ch)
{
    const juce::String p = "c" + juce::String (ch) + "_";
    const juce::String n = ch == 1 ? "I " : "II ";
    const bool two = ch == 2;
    return {
        C (p + "feet",     n + "Feet",          "FEET",   { "16'", "8'", "4'", "2'" }, 1),
        F (p + "pw",       n + "Pulse Width",   "PW",     0, 1, two ? 0.3f : 0.0f),
        F (p + "pwmDepth", n + "PWM Depth",     "PWM",    0, 1, 0),
        F (p + "pwmRate",  n + "PWM Speed",     "SPEED",  0.1f, 20, 4, 3, "Hz"),
        B (p + "saw",      n + "Saw",           "SAW",    ! two),
        B (p + "square",   n + "Square",        "SQR",    two),
        F (p + "noise",    n + "Noise",         "NOISE",  0, 1, 0),
        F (p + "sine",     n + "Sine",          "SINE",   0, 1, 0),

        F (p + "hpf",      n + "HPF Cutoff",    "HPF",    0, 1, 0),
        F (p + "hpfRes",   n + "HPF Resonance", "RES",    0, 1, 0),
        F (p + "lpf",      n + "LPF Cutoff",    "LPF",    0, 1, 0.55f),
        F (p + "lpfRes",   n + "LPF Resonance", "RES",    0, 1, 0.15f),

        F (p + "egIL",     n + "EG Initial Level", "IL",  -1, 1, 0),
        F (p + "egA",      n + "EG Attack",        "A",   0.001f, 10, 0.02f, 0.6f, "s"),
        F (p + "egAL",     n + "EG Attack Level",  "AL",  -1, 1, 0.4f),
        F (p + "egD",      n + "EG Decay",         "D",   0.001f, 10, 0.6f, 0.6f, "s"),
        F (p + "egR",      n + "EG Release",       "R",   0.001f, 10, 0.5f, 0.6f, "s"),
        F (p + "egRL",     n + "EG Release Level", "RL",  -1, 1, 0),

        F (p + "ampA",     n + "VCA Attack",    "A",      0.001f, 10, 0.005f, 0.6f, "s"),
        F (p + "ampD",     n + "VCA Decay",     "D",      0.001f, 10, 0.8f, 0.6f, "s"),
        F (p + "ampS",     n + "VCA Sustain",   "S",      0, 1, 0.8f),
        F (p + "ampR",     n + "VCA Release",   "R",      0.001f, 10, 0.4f, 0.6f, "s"),
        F (p + "level",    n + "Level",         "LEVEL",  0, 1, two ? 0.6f : 0.8f),

        F (p + "velBril",  n + "Initial Brilliance", "I.BRIL", 0, 1, 0.3f),
        F (p + "velLevel", n + "Initial Level",      "I.LVL",  0, 1, 0.4f),
        F (p + "atBril",   n + "After Brilliance",   "A.BRIL", 0, 1, 0.3f),
        F (p + "atLevel",  n + "After Level",        "A.LVL",  0, 1, 0),
    };
}

inline std::vector<Info> globalInfos()
{
    return {
        C ("lfoWave",  "Sub Osc Wave",   "WAVE",   { "Sine", "Saw Up", "Saw Down", "Square", "S&H" }, 0),
        F ("lfoRate",  "Sub Osc Speed",  "SPEED",  0.05f, 30, 5, 3, "Hz"),
        F ("lfoVco",   "Sub Osc > VCO",  "VCO",    0, 1, 0),
        F ("lfoVcf",   "Sub Osc > VCF",  "VCF",    0, 1, 0),
        F ("lfoVca",   "Sub Osc > VCA",  "VCA",    0, 1, 0),

        B ("ringOn",   "Ring Mod On",    "ON",     false),
        F ("ringSpeed","Ring Mod Speed", "SPEED",  1, 2000, 60, 120, "Hz"),
        F ("ringDepth","Ring Mod Depth", "DEPTH",  0, 1, 0.5f),
        F ("ringA",    "Ring Mod Attack","ATTACK", 0, 5, 0, 0.5f, "s"),
        F ("ringD",    "Ring Mod Decay", "DECAY",  0.01f, 10, 10, 1.0f, "s"),

        B ("chorusOn",   "Chorus On",    "ON",     true),
        F ("chorusSpeed","Chorus Speed", "SPEED",  0.05f, 8, 0.6f, 1, "Hz"),
        F ("chorusDepth","Chorus Depth", "DEPTH",  0, 1, 0.5f),

        F ("porta",     "Portamento",       "PORTA",  0, 5, 0, 0.5f, "s"),
        C ("glideMode", "Glide Mode",       "MODE",   { "Porta", "Gliss" }, 0),
        F ("bendRange", "Pitch Bend Range", "BEND",   0, 12, 2, 0, "st", 1),
        F ("atPitch",   "After Touch Pitch","A.PITCH",0, 2, 0, 0, "st"),
        F ("keyTrack",  "Filter Key Track", "KEY TRK",0, 1, 1),

        F ("coarse",    "Coarse Tune",      "COARSE", -24, 24, 0, 0, "st", 1),
        F ("fine",      "Fine Tune",        "FINE",   -50, 50, 0, 0, "ct"),
        F ("detune",    "Detune II",        "DETUNE", 0, 50, 6, 0, "ct"),
        F ("mix",       "Channel Mix",      "I / II", 0, 1, 0.5f),
        F ("brilliance","Brilliance",       "BRILL",  -1, 1, 0),
        F ("resonance", "Resonance",        "RESO",   -1, 1, 0),
        F ("drift",     "Analog Drift",     "DRIFT",  0, 1, 0.3f),
        F ("volume",    "Volume",           "VOLUME", 0, 1, 0.7f),
    };
}

inline std::vector<Info> allInfos()
{
    auto v = channelInfos (1);
    for (auto& i : channelInfos (2)) v.push_back (i);
    for (auto& i : globalInfos())    v.push_back (i);
    return v;
}

inline const Info* findInfo (const std::vector<Info>& all, const juce::String& id)
{
    for (auto& i : all) if (i.id == id) return &i;
    return nullptr;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& i : allInfos())
    {
        if (i.kind == Kind::Bool)
            layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { i.id, 1 }, i.name, i.def > 0.5f));
        else if (i.kind == Kind::Choice)
            layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { i.id, 1 }, i.name, i.choices, (int) i.def));
        else
        {
            juce::NormalisableRange<float> r (i.min, i.max, i.step);
            if (i.centre > 0.0f) r.setSkewForCentre (i.centre);
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { i.id, 1 }, i.name, r, i.def,
                juce::AudioParameterFloatAttributes().withLabel (i.unit)));
        }
    }
    return layout;
}

//==============================================================================
// Cached raw-value pointers so the audio thread never does string lookups.
struct Cache
{
    struct Chan
    {
        std::atomic<float> *feet, *pw, *pwmDepth, *pwmRate, *saw, *square, *noise, *sine,
                           *hpf, *hpfRes, *lpf, *lpfRes, *egIL, *egA, *egAL, *egD, *egR, *egRL,
                           *ampA, *ampD, *ampS, *ampR, *level, *velBril, *velLevel, *atBril, *atLevel;
    } ch[2];
    std::atomic<float> *lfoWave, *lfoRate, *lfoVco, *lfoVcf, *lfoVca,
                       *ringOn, *ringSpeed, *ringDepth, *ringA, *ringD,
                       *chorusOn, *chorusSpeed, *chorusDepth,
                       *porta, *glideMode, *bendRange, *atPitch, *keyTrack,
                       *coarse, *fine, *detune, *mix, *brilliance, *resonance, *drift, *volume;

    void init (juce::AudioProcessorValueTreeState& s)
    {
        auto g = [&s] (const juce::String& id) { auto* p = s.getRawParameterValue (id); jassert (p != nullptr); return p; };
        for (int c = 0; c < 2; ++c)
        {
            const juce::String p = "c" + juce::String (c + 1) + "_";
            auto& x = ch[c];
            x.feet = g (p + "feet"); x.pw = g (p + "pw"); x.pwmDepth = g (p + "pwmDepth"); x.pwmRate = g (p + "pwmRate");
            x.saw = g (p + "saw"); x.square = g (p + "square"); x.noise = g (p + "noise"); x.sine = g (p + "sine");
            x.hpf = g (p + "hpf"); x.hpfRes = g (p + "hpfRes"); x.lpf = g (p + "lpf"); x.lpfRes = g (p + "lpfRes");
            x.egIL = g (p + "egIL"); x.egA = g (p + "egA"); x.egAL = g (p + "egAL"); x.egD = g (p + "egD");
            x.egR = g (p + "egR"); x.egRL = g (p + "egRL");
            x.ampA = g (p + "ampA"); x.ampD = g (p + "ampD"); x.ampS = g (p + "ampS"); x.ampR = g (p + "ampR");
            x.level = g (p + "level"); x.velBril = g (p + "velBril"); x.velLevel = g (p + "velLevel");
            x.atBril = g (p + "atBril"); x.atLevel = g (p + "atLevel");
        }
        lfoWave = g ("lfoWave"); lfoRate = g ("lfoRate"); lfoVco = g ("lfoVco"); lfoVcf = g ("lfoVcf"); lfoVca = g ("lfoVca");
        ringOn = g ("ringOn"); ringSpeed = g ("ringSpeed"); ringDepth = g ("ringDepth"); ringA = g ("ringA"); ringD = g ("ringD");
        chorusOn = g ("chorusOn"); chorusSpeed = g ("chorusSpeed"); chorusDepth = g ("chorusDepth");
        porta = g ("porta"); glideMode = g ("glideMode"); bendRange = g ("bendRange"); atPitch = g ("atPitch"); keyTrack = g ("keyTrack");
        coarse = g ("coarse"); fine = g ("fine"); detune = g ("detune"); mix = g ("mix");
        brilliance = g ("brilliance"); resonance = g ("resonance"); drift = g ("drift"); volume = g ("volume");
    }

    void fill (dd::EngineParams& e) const
    {
        for (int c = 0; c < 2; ++c)
        {
            const auto& x = ch[c];
            auto& o = e.ch[c];
            o.feet = (int) x.feet->load(); o.pw = *x.pw; o.pwmDepth = *x.pwmDepth; o.pwmRate = *x.pwmRate;
            o.sawOn = *x.saw > 0.5f; o.squareOn = *x.square > 0.5f; o.noise = *x.noise; o.sine = *x.sine;
            o.hpfCut = *x.hpf; o.hpfRes = *x.hpfRes; o.lpfCut = *x.lpf; o.lpfRes = *x.lpfRes;
            o.egIL = *x.egIL; o.egA = *x.egA; o.egAL = *x.egAL; o.egD = *x.egD; o.egR = *x.egR; o.egRL = *x.egRL;
            o.ampA = *x.ampA; o.ampD = *x.ampD; o.ampS = *x.ampS; o.ampR = *x.ampR; o.level = *x.level;
            o.velBril = *x.velBril; o.velLevel = *x.velLevel; o.atBril = *x.atBril; o.atLevel = *x.atLevel;
        }
        e.lfoWave = (int) lfoWave->load(); e.lfoRate = *lfoRate; e.lfoVco = *lfoVco; e.lfoVcf = *lfoVcf; e.lfoVca = *lfoVca;
        e.ringOn = *ringOn > 0.5f; e.ringSpeed = *ringSpeed; e.ringDepth = *ringDepth; e.ringA = *ringA; e.ringD = *ringD;
        e.chorusOn = *chorusOn > 0.5f; e.chorusSpeed = *chorusSpeed; e.chorusDepth = *chorusDepth;
        e.portamento = *porta; e.glideMode = (int) glideMode->load(); e.bendRange = *bendRange; e.atPitch = *atPitch; e.keyTrack = *keyTrack;
        e.coarse = *coarse; e.fine = *fine; e.detune = *detune; e.mix = *mix;
        e.brilliance = *brilliance; e.resonance = *resonance; e.drift = *drift; e.volume = *volume;
    }
};
} // namespace ddp
