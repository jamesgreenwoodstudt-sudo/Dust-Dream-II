// Offline test: renders patches to WAV and checks levels, NaNs and CPU.
// Build: g++ -O2 -std=c++17 -I../Source Tests/render_test.cpp -o render_test
#include "DSP/Engine.h"
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>
#include <xmmintrin.h>

static void writeWav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    const uint32_t n = (uint32_t) L.size(), dataBytes = n * 4;
    auto w32 = [&] (uint32_t v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (uint16_t v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + dataBytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 ((uint32_t) sr); w32 ((uint32_t) sr * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (dataBytes);
    for (uint32_t i = 0; i < n; ++i)
    {
        int16_t a = (int16_t) (dd::clampf (L[i], -1.f, 1.f) * 32767.f), b = (int16_t) (dd::clampf (R[i], -1.f, 1.f) * 32767.f);
        std::fwrite (&a, 2, 1, f); std::fwrite (&b, 2, 1, f);
    }
    std::fclose (f);
}

struct Event { double t; int type; int note; float val; }; // 0 on, 1 off, 2 chan pressure, 3 ring sweep etc

static bool run (const char* name, const dd::EngineParams& p, const std::vector<Event>& ev, double seconds)
{
    const int sr = 48000, block = 256;
    dd::Engine e; e.prepare (sr); e.setParams (p);
    const int total = (int) (seconds * sr);
    std::vector<float> L (total), R (total);
    size_t ei = 0; int maxVoices = 0;
    auto t0 = std::chrono::high_resolution_clock::now();
    for (int pos = 0; pos < total; pos += block)
    {
        while (ei < ev.size() && ev[ei].t * sr <= pos)
        {
            const auto& x = ev[ei++];
            if (x.type == 0) e.noteOn (x.note, x.val);
            else if (x.type == 1) e.noteOff (x.note);
            else if (x.type == 2) e.channelPressure (x.val);
        }
        const int n = std::min (block, total - pos);
        e.render (L.data() + pos, R.data() + pos, n);
        maxVoices = std::max (maxVoices, e.activeVoices());
    }
    const double secs = std::chrono::duration<double> (std::chrono::high_resolution_clock::now() - t0).count();
    float peak = 0; double rms = 0; bool bad = false;
    for (int i = 0; i < total; ++i)
    {
        if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) bad = true;
        peak = std::max (peak, std::max (std::fabs (L[i]), std::fabs (R[i])));
        rms += L[i] * L[i];
    }
    rms = std::sqrt (rms / total);
    std::printf ("%-14s peak %.3f  rms %.3f  voices %d  CPU %.1f%% of realtime  %s\n",
                 name, peak, rms, maxVoices, 100.0 * secs / seconds, bad ? "NaN/INF!" : "ok");
    writeWav (std::string ("out_") + name + ".wav", L, R, sr);
    return ! bad;
}

int main()
{
    _mm_setcsr (_mm_getcsr() | 0x8040); // flush denormals, as JUCE's ScopedNoDenormals does

    // 8-note chord held, then released, plus a stealing burst
    std::vector<Event> chord;
    int notes[8] = { 36, 48, 55, 60, 64, 67, 71, 74 };
    for (int i = 0; i < 8; ++i) chord.push_back ({ 0.05 + i * 0.03, 0, notes[i], 0.5f + 0.06f * i });
    chord.push_back ({ 1.5, 2, 0, 0.8f });
    for (int i = 0; i < 8; ++i) chord.push_back ({ 3.0, 1, notes[i], 0 });
    for (int i = 0; i < 12; ++i) { chord.push_back ({ 4.0 + i * 0.12, 0, 50 + i * 2, 0.9f }); chord.push_back ({ 4.1 + i * 0.12, 1, 50 + i * 2, 0 }); }

    bool ok = true;

    dd::EngineParams init;
    ok &= run ("init", init, chord, 7.0);

    dd::EngineParams brass;
    for (auto& c : brass.ch) { c.sawOn = true; c.lpfCut = 0.35f; c.lpfRes = 0.15f; c.egA = 0.25f; c.egAL = 0.55f; c.egD = 1.2f; c.ampA = 0.08f; c.ampS = 0.85f; c.ampR = 0.6f; c.atBril = 0.5f; }
    brass.detune = 9.0f; brass.chorusDepth = 0.6f;
    ok &= run ("brass", brass, chord, 7.0);

    dd::EngineParams scream = brass;
    for (auto& c : scream.ch) { c.lpfRes = 1.0f; c.hpfRes = 1.0f; c.hpfCut = 0.3f; c.noise = 1.0f; c.squareOn = true; c.level = 1.0f; }
    scream.resonance = 1.0f; scream.volume = 1.0f;
    ok &= run ("scream", scream, chord, 7.0);

    dd::EngineParams bells;
    for (auto& c : bells.ch) { c.sawOn = false; c.sine = 1.0f; c.ampA = 0.001f; c.ampD = 2.0f; c.ampS = 0.0f; c.ampR = 2.0f; }
    bells.ch[1].feet = 2; bells.ringOn = true; bells.ringSpeed = 400.0f; bells.ringDepth = 0.8f;
    ok &= run ("bells", bells, chord, 7.0);

    dd::EngineParams wild = brass;
    wild.lfoWave = 4; wild.lfoRate = 12.0f; wild.lfoVco = 1.0f; wild.lfoVcf = 1.0f; wild.lfoVca = 1.0f;
    wild.portamento = 0.3f; wild.glideMode = 1; wild.atPitch = 2.0f; wild.brilliance = 1.0f;
    for (auto& c : wild.ch) { c.egIL = 1.0f; c.egAL = -1.0f; c.egRL = 1.0f; c.pwmDepth = 1.0f; c.squareOn = true; c.pw = 1.0f; }
    ok &= run ("extremes", wild, chord, 7.0);

    std::printf (ok ? "ALL OK\n" : "FAILURES\n");
    return ok ? 0 : 1;
}
