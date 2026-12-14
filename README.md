# Dust Dream

An 8-voice, two-channel polyphonic synth plugin (AU / VST3 / Standalone) for Logic Pro.

- **Sound engine:** modelled on the DD voice card schematics: CEM3340 oscillator, SSM2164 highpass and lowpass filters, and the sine, noise and level VCAs.
- **Everything else:** envelopes, sub-oscillator, ring mod and touch response follow the CS-80's documented behaviour.

## Building on your Mac

You need Xcode (or its command-line tools) and CMake (`brew install cmake`).

```
cd DustDream
chmod +x build.sh
./build.sh
```

The first build downloads JUCE 8.0.8, so it takes a few minutes. The plugin is built for both Apple Silicon and Intel.

- **Where it installs:** `~/Library/Audio/Plug-Ins/Components`. The script then runs Apple's `auval` check.
- **Opening it in Logic:** create a Software Instrument track, then choose **AU Instruments > Dust > Dust Dream**.
- **If Logic doesn't list it:** open **Logic Pro > Settings > Plug-in Manager** and click **Reset & Rescan Selection**.
- **If you already have JUCE on your Mac** (from Dust Bus, say): run `./build.sh /path/to/JUCE` to use that copy instead of downloading.
- **If the build fails on your Xcode version:** open `CMakeLists.txt` and change `GIT_TAG 8.0.8` to a newer JUCE release.

## The panel

There are two identical channel rows, I and II, like the CS-80. Each row has five sections:

| Section | Controls |
|---|---|
| VCO | Feet (16'–2'), Pulse Width, PWM depth/speed, Saw and Square on/off, Noise, Sine (the sine bypasses the filters, as on the voice card) |
| VCF | 12 dB highpass into 12 dB lowpass, each with resonance. At full resonance the filters self-oscillate. |
| FILTER EG | CS-80 style: Initial Level → Attack → Attack Level → Decay → (slider setting) → Release → Release Level |
| VCA | ADSR + channel level |
| TOUCH | Velocity (Initial) and aftertouch (After) to brilliance (filter) and level |

The bottom row holds the global controls:

| Section | Controls |
|---|---|
| SUB OSC | Global LFO (sine, saw up/down, square, S&H) to VCO, VCF and VCA |
| RING MOD | Speed, depth, attack and decay on the depth |
| CHORUS | Stereo BBD-style ensemble |
| PERFORM | Portamento or glissando, bend range, aftertouch-to-pitch, filter key tracking |
| MASTER | Coarse/fine tune, Channel II detune, I/II mix, global brilliance and resonance, analog drift, volume |

Double-click a slider to reset it. Drag the corner to resize the window.

## MIDI

- **Velocity:** initial touch
- **Aftertouch:** both poly and channel aftertouch work, like the CS-80's per-key aftertouch
- **Pitch bend:** range set by BEND on the panel
- **CC1 (mod wheel):** vibrato
- **CC11:** expression pedal (volume)
- **CC64:** sustain

## Factory presets

Init, Dream Brass, Big Strings, Sweep Pad, Ring Bells, Touch Lead, Noise Wind. Logic's own preset menu saves your own patches.

## Files

- `Source/DSP/`: the engine, in plain C++ with no JUCE dependency
- `Source/Parameters.h`, `Presets.h`: parameter list and factory patches
- `Source/PluginProcessor.*`, `PluginEditor.*`: the JUCE plugin and panel
- `Tests/`: offline render test (`render_test.cpp`) and a headless plugin test (build with `-DDD_BUILD_TESTS=ON`)
