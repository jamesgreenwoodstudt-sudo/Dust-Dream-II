#pragma once
// Plain parameter structs for the engine (no JUCE dependency).

namespace dd
{
struct ChannelParams
{
    // VCO (CEM3340 section of the voice card)
    int   feet      = 1;      // 0 = 16', 1 = 8', 2 = 4', 3 = 2'
    float pw        = 0.0f;   // 0 = square 50%, 1 = narrow pulse
    float pwmDepth  = 0.0f;
    float pwmRate   = 4.0f;   // Hz
    bool  sawOn     = true;   // SAW-x-ON switch
    bool  squareOn  = false;  // SQUARE-x-ON switch
    float noise     = 0.0f;   // NOISE-x level
    float sine      = 0.0f;   // SINE-x-CV level (bypasses the filters, as on the card)

    // Filters: 12 dB HPF into 12 dB LPF (SSM2164 integrators)
    float hpfCut = 0.0f, hpfRes = 0.0f;
    float lpfCut = 0.55f, lpfRes = 0.15f;

    // CS-80 style filter envelope: IL -> (A) -> AL -> (D) -> 0 ... (R) -> RL
    float egIL = 0.0f, egA = 0.02f, egAL = 0.4f, egD = 0.6f, egR = 0.5f, egRL = 0.0f;

    // VCA envelope
    float ampA = 0.005f, ampD = 0.8f, ampS = 0.8f, ampR = 0.4f;
    float level = 0.8f;

    // Touch response
    float velBril = 0.3f, velLevel = 0.4f, atBril = 0.3f, atLevel = 0.0f;
};

struct EngineParams
{
    ChannelParams ch[2];

    // Sub oscillator (global LFO)
    int   lfoWave = 0;      // 0 sine, 1 saw up, 2 saw down, 3 square, 4 S&H
    float lfoRate = 5.0f, lfoVco = 0.0f, lfoVcf = 0.0f, lfoVca = 0.0f;

    // Ring modulator
    bool  ringOn = false;
    float ringSpeed = 60.0f, ringDepth = 0.5f, ringA = 0.0f, ringD = 10.0f;

    // Ensemble / chorus
    bool  chorusOn = true;
    float chorusSpeed = 0.6f, chorusDepth = 0.5f;

    // Performance
    float portamento = 0.0f;
    int   glideMode  = 0;   // 0 portamento, 1 glissando
    float bendRange  = 2.0f;
    float atPitch    = 0.0f; // semitones of pitch rise at full aftertouch
    float keyTrack   = 1.0f;

    // Master
    float coarse = 0.0f, fine = 0.0f, detune = 6.0f, mix = 0.5f;
    float brilliance = 0.0f, resonance = 0.0f, drift = 0.3f, volume = 0.7f;
};
} // namespace dd
