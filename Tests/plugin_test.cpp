// Headless test of the real plugin classes: presets, MIDI, state, GUI snapshot.
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    bool ok = true;

    DustDreamProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);

    for (int p = 0; p < proc.getNumPrograms(); ++p)
    {
        proc.setCurrentProgram (p);
        juce::AudioBuffer<float> buf (2, 512);
        float peak = 0.0f; bool bad = false;
        for (int b = 0; b < 400; ++b) // ~4.3 s
        {
            juce::MidiBuffer midi;
            if (b == 2) for (int n : { 48, 55, 60, 64, 67, 71, 74, 79 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 10);
            if (b == 100) midi.addEvent (juce::MidiMessage::channelPressureChange (1, 110), 0);
            if (b == 120) midi.addEvent (juce::MidiMessage::pitchWheel (1, 12000), 0);
            if (b == 200) for (int n : { 48, 55, 60, 64, 67, 71, 74, 79 }) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            buf.clear();
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                {
                    const float v = buf.getSample (c, i);
                    if (! std::isfinite (v)) bad = true;
                    peak = std::max (peak, std::abs (v));
                }
        }
        std::printf ("preset %-12s peak %.3f %s\n", proc.getProgramName (p).toRawUTF8(), peak, bad ? "NaN!" : "ok");
        ok &= ! bad && peak > 0.01f;
    }

    // state round trip
    proc.setCurrentProgram (1);
    juce::MemoryBlock mb;
    proc.getStateInformation (mb);
    proc.setCurrentProgram (0);
    proc.setStateInformation (mb.getData(), (int) mb.getSize());
    const float lpf = proc.apvts.getRawParameterValue ("c1_lpf")->load();
    std::printf ("state restore: c1_lpf %.3f (expect 0.330), program %d\n", lpf, proc.getCurrentProgram());
    ok &= std::abs (lpf - 0.33f) < 0.001f && proc.getCurrentProgram() == 1;

    // GUI snapshot
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (1400, 760);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile ("panel.png");
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::printf ("wrote %s\n", out.getFullPathName().toRawUTF8());
    }


    // Audio demo: a chord progression on several presets
    {
        juce::AudioBuffer<float> all (2, 48000 * 30); all.clear();
        int pos = 0;
        const int chords[3][4] = { { 45, 52, 57, 60 }, { 41, 53, 57, 60 }, { 43, 50, 55, 59 } };
        for (int p : { 1, 2, 3, 5, 4 })
        {
            proc.setCurrentProgram (p);
            proc.prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buf (2, 512);
            for (int b = 0; b < 520 && pos + 512 <= all.getNumSamples(); ++b, pos += 512)
            {
                juce::MidiBuffer midi;
                const int ci = b / 150;
                if (b % 150 == 2 && ci < 3) for (int n : chords[ci]) midi.addEvent (juce::MidiMessage::noteOn (1, n + (p == 4 ? 12 : 0), (juce::uint8) 96), 0);
                if (b % 150 == 120 && ci < 3) for (int n : chords[ci]) midi.addEvent (juce::MidiMessage::noteOff (1, n + (p == 4 ? 12 : 0)), 0);
                if (b % 150 == 50) midi.addEvent (juce::MidiMessage::channelPressureChange (1, 100), 0);
                if (b % 150 == 110) midi.addEvent (juce::MidiMessage::channelPressureChange (1, 0), 0);
                buf.clear();
                proc.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, 512);
            }
        }
        juce::File wav = juce::File::getCurrentWorkingDirectory().getChildFile ("Dust Dream demo.wav");
        wav.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (new juce::FileOutputStream (wav), 48000.0, 2, 16, {}, 0));
        w->writeFromAudioSampleBuffer (all, 0, pos);
        std::printf ("wrote demo (%.1f s)\n", pos / 48000.0);
    }

    std::printf (ok ? "PLUGIN TEST OK\n" : "PLUGIN TEST FAILED\n");
    return ok ? 0 : 1;
}
