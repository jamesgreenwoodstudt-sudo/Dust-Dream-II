#pragma once
// Dust Dream - shared DSP helpers
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace dd
{
constexpr float kPi    = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float clampf (float x, float lo, float hi) { return std::min (std::max (x, lo), hi); }

// Pade tanh approximation, exact at +/-3 and continuous beyond.
inline float fastTanh (float x)
{
    x = clampf (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

inline float midiToHz (float note) { return 440.0f * std::exp2 ((note - 69.0f) / 12.0f); }

// One-pole smoothing coefficient for a time constant in seconds.
inline float tauCoef (float tauSeconds, float rate)
{
    if (tauSeconds <= 0.0f) return 1.0f;
    return 1.0f - std::exp (-1.0f / (tauSeconds * rate));
}

struct Rng
{
    uint32_t s;
    explicit Rng (uint32_t seed = 0x1234567u) : s (seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.0f / 16777216.0f); } // 0..1
    float bi()  { return uni() * 2.0f - 1.0f; }                         // -1..1
};
} // namespace dd
