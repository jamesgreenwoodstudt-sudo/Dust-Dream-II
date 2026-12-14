#pragma once
// Dust Dream - DSP building blocks modelled on the DD voice card.
#include "Common.h"
#include "Params.h"
#include <vector>

namespace dd
{
//==============================================================================
// VCO: CEM3340 style. Saw and pulse are band-limited with PolyBLEP. The sine
// comes from the triangle through a shaper, like the triangle-to-sine stage
// on the card. That keeps a trace of the triangle's harmonics.
class VCO
{
public:
    struct Out { float saw, square, sine; };

    void setPhase (float p) { ph = p; }

    Out tick (float dt, float duty)
    {
        dt = clampf (dt, 0.0f, 0.45f);
        ph += dt;
        if (ph >= 1.0f) ph -= 1.0f;

        Out o;
        o.saw = 2.0f * ph - 1.0f - blep (ph, dt);

        float sq = ph < duty ? 1.0f : -1.0f;
        sq += blep (ph, dt);
        float p2 = ph - duty;
        if (p2 < 0.0f) p2 += 1.0f;
        sq -= blep (p2, dt);
        o.square = sq;

        const float tri = ph < 0.5f ? 4.0f * ph - 1.0f : 3.0f - 4.0f * ph;
        // Mostly a true sine with a little of the diode/diff-pair shaper's character.
        o.sine = 0.85f * std::sin (tri * kPi * 0.5f) + 0.15f * (fastTanh (1.6f * tri) / 0.9217f);
        return o;
    }

private:
    static float blep (float t, float dt)
    {
        if (t < dt)        { t /= dt;           return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
    float ph = 0.0f;
};

//==============================================================================
// 12 dB state-variable filter (TPT form). The card builds each filter from
// two SSM2164 integrators with 1N5221 zeners clamping the loop. That clamp is
// modelled as a soft limit on the integrator states, so resonance saturates
// and screams rather than blowing up.
class SVF
{
public:
    void reset() { ic1 = ic2 = 0.0f; }

    void set (float hz, float res, float sr)
    {
        hz = clampf (hz, 10.0f, sr * 0.45f);
        const float g = std::tan (kPi * hz / sr);
        k  = 2.0f - 2.04f * clampf (res, 0.0f, 1.0f);  // just past zero at full: self-oscillates, held by the zener clamp
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    inline void process (float v0, float& lp, float& hp)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = clamp (2.0f * v1 - ic1);
        ic2 = clamp (2.0f * v2 - ic2);
        lp = v2;
        hp = v0 - k * v1 - v2;
    }

private:
    static float clamp (float x) { constexpr float L = 2.5f; return L * fastTanh (x / L); }
    float ic1 = 0.0f, ic2 = 0.0f, k = 2.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
};

//==============================================================================
// VCA envelope: analog-style RC curves (attack aims past 1 like a real ADSR chip).
class AmpEG
{
public:
    void set (float a, float d, float s, float r, float sr)
    {
        aC = tauCoef (std::max (a, 0.001f) / 1.466f, sr);
        dC = tauCoef (std::max (d, 0.001f) / 3.0f, sr);
        rC = tauCoef (std::max (r, 0.001f) / 3.0f, sr);
        sus = s;
    }
    void trigger() { st = Attack; }
    void release() { if (st != Idle) st = Release; }
    void kill()    { st = Idle; v = 0.0f; }
    bool active() const { return st != Idle; }

    inline float tick()
    {
        switch (st)
        {
            case Attack:  v += (1.3f - v) * aC; if (v >= 1.0f) { v = 1.0f; st = Decay; } break;
            case Decay:   v += (sus - v) * dC; break;
            case Release: v -= v * rC; if (v < 1.0e-4f) { v = 0.0f; st = Idle; } break;
            case Idle:    break;
        }
        return v;
    }

private:
    enum Stage { Idle, Attack, Decay, Release } st = Idle;
    float v = 0.0f, aC = 1.0f, dC = 1.0f, rC = 1.0f, sus = 1.0f;
};

//==============================================================================
// CS-80 filter envelope: Initial Level -> Attack -> Attack Level -> Decay -> 0
// (the slider setting), then Release -> Release Level. Runs at control rate.
class FilterEG
{
public:
    void trigger (const ChannelParams& c) { st = Attack; start = c.egIL; v = c.egIL; }
    void release() { if (st != Idle) st = Release; }

    float tick (const ChannelParams& c, float dt)
    {
        switch (st)
        {
            case Attack:
            {
                const float step = (c.egAL - start) * dt / std::max (c.egA, 0.001f);
                v += step;
                if ((step >= 0.0f && v >= c.egAL) || (step < 0.0f && v <= c.egAL)) { v = c.egAL; st = Decay; }
                break;
            }
            case Decay:   v += (0.0f - v)    * (1.0f - std::exp (-3.0f * dt / std::max (c.egD, 0.001f))); break;
            case Release: v += (c.egRL - v)  * (1.0f - std::exp (-3.0f * dt / std::max (c.egR, 0.001f))); break;
            case Idle:    break;
        }
        return v;
    }

private:
    enum Stage { Idle, Attack, Decay, Release } st = Idle;
    float v = 0.0f, start = 0.0f;
};

//==============================================================================
// Sub oscillator (global LFO).
class SubOsc
{
public:
    float tick (float rate, int wave, float dt)
    {
        ph += rate * dt;
        bool wrapped = false;
        if (ph >= 1.0f) { ph -= std::floor (ph); wrapped = true; }
        switch (wave)
        {
            case 1:  return 2.0f * ph - 1.0f;
            case 2:  return 1.0f - 2.0f * ph;
            case 3:  return ph < 0.5f ? 1.0f : -1.0f;
            case 4:  if (wrapped) sh = rng.bi(); return sh;
            default: return std::sin (kTwoPi * ph);
        }
    }
private:
    float ph = 0.0f, sh = 0.0f;
    Rng rng { 0xBEEF1u };
};

//==============================================================================
// Ring modulator with its own attack/decay on the modulation depth.
class RingMod
{
public:
    void trigger() { st = Attack; }

    void process (float* x, int n, const EngineParams& p, float sr)
    {
        const float dt = (float) n / sr;
        switch (st)
        {
            case Attack:
                env += dt / std::max (p.ringA, 0.001f);
                if (env >= 1.0f) { env = 1.0f; st = Decay; }
                break;
            case Decay:
                if (p.ringD < 9.9f) env -= env * (1.0f - std::exp (-3.0f * dt / std::max (p.ringD, 0.01f)));
                break;
            case Idle: break;
        }
        const float target = p.ringOn ? p.ringDepth * env : 0.0f;
        const float inc = p.ringSpeed / sr;
        for (int i = 0; i < n; ++i)
        {
            depth += (target - depth) * 0.002f;
            ph += inc; if (ph >= 1.0f) ph -= 1.0f;
            const float car = std::sin (kTwoPi * ph);
            x[i] = x[i] * (1.0f - depth) + x[i] * car * depth;
        }
    }

private:
    enum Stage { Idle, Attack, Decay } st = Idle;
    float env = 0.0f, depth = 0.0f, ph = 0.0f;
};

//==============================================================================
// Ensemble: two modulated delay lines (BBD-style, darkened) give a wide
// stereo chorus from the mono voice sum.
class Ensemble
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        buf.assign ((size_t) (sr * 0.05f) + 8, 0.0f);
        w = 0;
        lpC = 1.0f - std::exp (-kTwoPi * 7000.0f / sr);
    }

    inline void process (float in, float& L, float& R, const EngineParams& p)
    {
        const int size = (int) buf.size();
        buf[(size_t) w] = in;

        ph1 += p.chorusSpeed / sr;        if (ph1 >= 1.0f) ph1 -= 1.0f;
        ph2 += p.chorusSpeed * 6.3f / sr; if (ph2 >= 1.0f) ph2 -= 1.0f;

        const float base = 0.007f * sr;
        const float d1 = 0.003f * sr * p.chorusDepth, d2 = 0.0004f * sr * p.chorusDepth;
        const float dl = base + d1 * std::sin (kTwoPi * ph1)          + d2 * std::sin (kTwoPi * ph2);
        const float dr = base + d1 * std::sin (kTwoPi * ph1 + kPi)    + d2 * std::sin (kTwoPi * ph2 + kPi);

        lpL += (read (dl, size) - lpL) * lpC;
        lpR += (read (dr, size) - lpR) * lpC;

        mixAmt += ((p.chorusOn ? 1.0f : 0.0f) - mixAmt) * 0.001f;
        const float dry = 1.0f - 0.3f * mixAmt, wet = 0.75f * mixAmt;
        L = in * dry + lpL * wet;
        R = in * dry + lpR * wet;

        if (++w >= size) w = 0;
    }

private:
    float read (float delay, int size) const
    {
        float pos = (float) w - delay;
        while (pos < 0.0f) pos += (float) size;
        const int i0 = (int) pos;
        const int i1 = (i0 + 1) % size;
        const float f = pos - (float) i0;
        return buf[(size_t) i0] + f * (buf[(size_t) i1] - buf[(size_t) i0]);
    }

    std::vector<float> buf;
    int w = 0;
    float sr = 48000.0f, ph1 = 0.0f, ph2 = 0.25f, lpL = 0.0f, lpR = 0.0f, lpC = 0.5f, mixAmt = 1.0f;
};
} // namespace dd
