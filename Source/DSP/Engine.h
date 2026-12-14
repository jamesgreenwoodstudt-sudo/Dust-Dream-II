#pragma once
// Dust Dream - 8 voices, each with two full layers (Channel I and II),
// mirroring the A/B halves of the DD voice card.
#include "Modules.h"
#include <array>

namespace dd
{
constexpr int kNumVoices = 8;
constexpr int kCtrl      = 8;   // control-rate block size in samples

struct ModState
{
    float sr = 48000.0f;
    float lfo = 0.0f;
    float pwmLfo[2] = { 0.0f, 0.0f };
    float bend = 0.0f;       // semitones
    float vibrato = 0.0f;    // semitones (mod wheel)
    float chanPressure = 0.0f;
};

//==============================================================================
class Voice
{
public:
    void init (uint32_t seed)
    {
        rng = Rng (seed);
        for (int i = 0; i < 2; ++i)
        {
            noise[i] = Rng (seed * 7919u + (uint32_t) i * 104729u + 1u);
            pitchOffset[i] = rng.bi();   // fixed component tolerances, scaled by Drift
            cutOffset[i]   = rng.bi();
        }
    }

    void start (int n, float vel, float fromPitch, uint64_t ord, const EngineParams& p)
    {
        const bool wasActive = isActive();
        note = n; velocity = vel; order = ord; gate = true; sustained = false;
        targetPitch = (float) n;
        pitch = (p.portamento > 0.0005f && fromPitch >= 0.0f) ? fromPitch : (float) n;
        polyPressure = 0.0f;
        for (int i = 0; i < 2; ++i)
        {
            if (! wasActive)
            {
                vco[i].setPhase (rng.uni());
                hpf[i].reset(); lpf[i].reset();
                gainPrev[i] = 0.0f;
            }
            feg[i].trigger (p.ch[i]);
            aeg[i].trigger();
        }
    }

    void release()
    {
        gate = false;
        for (int i = 0; i < 2; ++i) { feg[i].release(); aeg[i].release(); }
    }

    bool isActive() const { return aeg[0].active() || aeg[1].active(); }

    void render (float* out, int n, const EngineParams& p, const ModState& m)
    {
        const float sr = m.sr, dtc = (float) n / sr;

        // Portamento / glissando
        if (p.portamento > 0.0005f)
            pitch += (targetPitch - pitch) * (1.0f - std::exp (-dtc / (p.portamento * 0.4f)));
        else
            pitch = targetPitch;
        const float playPitch = p.glideMode == 1 ? std::round (pitch) : pitch;

        // Slow analog drift (random walk toward new targets)
        if (--driftCount <= 0) { driftTarget = rng.bi(); driftCount = (int) (0.4f * sr / (float) kCtrl) + (int) (rng.uni() * 400.0f); }
        drift += (driftTarget - drift) * 0.002f;

        pressure += (std::max (polyPressure, m.chanPressure) - pressure) * 0.08f;

        const float mixA = std::cos (p.mix * kPi * 0.5f) * 1.41421f;
        const float mixB = std::sin (p.mix * kPi * 0.5f) * 1.41421f;

        for (int i = 0; i < 2; ++i)
        {
            if (! aeg[i].active()) continue;
            const ChannelParams& c = p.ch[i];

            // ---- pitch ----
            float semis = playPitch + 12.0f * (float) (c.feet - 1)
                        + p.coarse + p.fine * 0.01f + (i == 1 ? p.detune * 0.01f : 0.0f)
                        + m.bend + m.vibrato
                        + m.lfo * p.lfoVco * p.lfoVco * 12.0f
                        + pressure * p.atPitch
                        + p.drift * (pitchOffset[i] * 0.04f + drift * 0.05f);
            const float dt = midiToHz (semis) / sr;

            const float pwAmt = clampf (c.pw + c.pwmDepth * (0.5f + 0.5f * m.pwmLfo[i]), 0.0f, 1.0f);
            const float duty  = 0.5f - 0.45f * pwAmt;

            // ---- filters ----
            const float fe = feg[i].tick (c, dtc);
            const float octs = p.keyTrack * ((float) note - 60.0f) / 12.0f
                             + p.brilliance * 3.0f
                             + fe * 4.0f
                             + c.velBril * (velocity - 0.5f) * 4.0f
                             + c.atBril * pressure * 3.0f
                             + m.lfo * p.lfoVcf * 2.0f
                             + p.drift * (cutOffset[i] * 0.08f + drift * 0.05f);
            const float mul = std::exp2 (octs);
            hpf[i].set (20.0f * std::pow (500.0f,  c.hpfCut) * mul, clampf (c.hpfRes + p.resonance, 0.0f, 1.0f), sr);
            lpf[i].set (20.0f * std::pow (1000.0f, c.lpfCut) * mul, clampf (c.lpfRes + p.resonance, 0.0f, 1.0f), sr);

            // ---- amp ----
            aeg[i].set (c.ampA, c.ampD, c.ampS, c.ampR, sr);
            float g = c.level
                    * (1.0f - c.velLevel + c.velLevel * velocity)
                    * (1.0f + c.atLevel * pressure)
                    * (1.0f + 0.5f * p.lfoVca * m.lfo)
                    * (i == 0 ? mixA : mixB);
            const float g0 = gainPrev[i], gStep = (g - g0) / (float) n;
            gainPrev[i] = g;

            const float sawG = c.sawOn ? 1.0f : 0.0f, sqG = c.squareOn ? 1.0f : 0.0f;
            for (int k = 0; k < n; ++k)
            {
                const VCO::Out o = vco[i].tick (dt, duty);
                const float nz = noise[i].bi();
                // tiny analog noise floor lets a fully resonant filter self-oscillate
                const float in = 0.5f * (sawG * o.saw + sqG * o.square + c.noise * nz) + 2.0e-4f * nz;
                float lpO, hpO, dummy;
                hpf[i].process (in, dummy, hpO);
                lpf[i].process (hpO, lpO, dummy);
                const float s = lpO + 0.5f * c.sine * o.sine;
                out[k] += s * aeg[i].tick() * (g0 + gStep * (float) (k + 1));
            }
        }
    }

    int note = -1;
    float velocity = 0.0f, polyPressure = 0.0f;
    uint64_t order = 0;
    bool gate = false, sustained = false;
    float pitch = 60.0f;

private:
    VCO vco[2];
    SVF hpf[2], lpf[2];
    FilterEG feg[2];
    AmpEG aeg[2];
    Rng rng, noise[2];
    float pitchOffset[2] {}, cutOffset[2] {}, gainPrev[2] {};
    float targetPitch = 60.0f, pressure = 0.0f;
    float drift = 0.0f, driftTarget = 0.0f;
    int driftCount = 0;
};

//==============================================================================
class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        m.sr = sr;
        for (int i = 0; i < kNumVoices; ++i) voices[(size_t) i].init (0x9E3779B9u * (uint32_t) (i + 1));
        ensemble.prepare (sr);
        mono.assign (kCtrl, 0.0f);
    }

    void setParams (const EngineParams& np) { p = np; }

    void noteOn (int note, float vel)
    {
        Voice* v = nullptr;
        for (auto& x : voices) if (x.isActive() && x.note == note) { v = &x; break; }       // same key: retrigger
        if (! v) for (auto& x : voices) if (! x.isActive()) { v = &x; break; }              // free voice
        if (! v) for (auto& x : voices) if (! x.gate && (! v || x.order < v->order)) v = &x; // oldest released
        if (! v) for (auto& x : voices) if (! v || x.order < v->order) v = &x;             // oldest held

        v->start (note, vel, lastPitch, ++counter, p);
        lastPitch = (float) note;
        ring.trigger();
    }

    void noteOff (int note)
    {
        for (auto& v : voices)
            if (v.gate && v.note == note)
            {
                if (sustainDown) v.sustained = true;
                else v.release();
            }
    }

    void setSustain (bool down)
    {
        sustainDown = down;
        if (! down)
            for (auto& v : voices)
                if (v.sustained) { v.sustained = false; v.release(); }
    }

    void polyPressure (int note, float value)
    {
        for (auto& v : voices) if (v.gate && v.note == note) v.polyPressure = value;
    }

    void channelPressure (float value) { chanPressure = value; }
    void pitchBend (float v)  { bendTarget = v; }   // -1..1
    void modWheel (float v)   { modWheelValue = v; }
    void expression (float v) { expressionTarget = v; }

    void allNotesOff()
    {
        sustainDown = false;
        for (auto& v : voices) { v.sustained = false; v.release(); }
    }

    int activeVoices() const
    {
        int n = 0;
        for (auto& v : voices) n += v.isActive() ? 1 : 0;
        return n;
    }

    void render (float* L, float* R, int n)
    {
        int pos = 0;
        while (pos < n)
        {
            const int len = std::min (kCtrl, n - pos);
            const float dtc = (float) len / sr;

            // ---- global modulation (control rate) ----
            m.lfo = lfo.tick (p.lfoRate, p.lfoWave, dtc);
            for (int i = 0; i < 2; ++i)
            {
                pwmPh[i] += p.ch[i].pwmRate * dtc;
                if (pwmPh[i] >= 1.0f) pwmPh[i] -= std::floor (pwmPh[i]);
                m.pwmLfo[i] = std::sin (kTwoPi * pwmPh[i]);
            }
            vibPh += 5.5f * dtc; if (vibPh >= 1.0f) vibPh -= 1.0f;
            m.vibrato = modWheelValue * 0.6f * std::sin (kTwoPi * vibPh);
            bend += (bendTarget - bend) * 0.25f;
            m.bend = bend * p.bendRange;
            m.chanPressure = chanPressure;
            expressionSm += (expressionTarget - expressionSm) * 0.05f;

            // ---- voices ----
            std::fill (mono.begin(), mono.begin() + len, 0.0f);
            for (auto& v : voices)
                if (v.isActive()) v.render (mono.data(), len, p, m);

            ring.process (mono.data(), len, p, sr);

            // ---- ensemble + output stage ----
            const float gTarget = p.volume * p.volume * 0.6f * expressionSm;
            for (int k = 0; k < len; ++k)
            {
                outGain += (gTarget - outGain) * 0.002f;
                float l, r;
                ensemble.process (mono[(size_t) k], l, r, p);
                L[pos + k] = fastTanh (l * outGain);
                R[pos + k] = fastTanh (r * outGain);
            }
            pos += len;
        }
    }

private:
    float sr = 48000.0f;
    EngineParams p;
    ModState m;
    std::array<Voice, kNumVoices> voices;
    SubOsc lfo;
    RingMod ring;
    Ensemble ensemble;
    std::vector<float> mono;

    uint64_t counter = 0;
    float lastPitch = -1.0f;
    bool sustainDown = false;
    float chanPressure = 0.0f, bendTarget = 0.0f, bend = 0.0f, modWheelValue = 0.0f;
    float expressionTarget = 1.0f, expressionSm = 1.0f, outGain = 0.0f;
    float pwmPh[2] = { 0.0f, 0.37f }, vibPh = 0.0f;
};
} // namespace dd
