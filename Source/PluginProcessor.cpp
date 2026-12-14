#include "PluginProcessor.h"
#include "PluginEditor.h"

DustDreamProcessor::DustDreamProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DustDream", ddp::createLayout()),
      presets (ddp::factoryPresets())
{
    cache.init (apvts);
}

bool DustDreamProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void DustDreamProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    scratch.assign ((size_t) juce::jmax (samplesPerBlock, 4096), 0.0f);
    engine.prepare (sampleRate);
    cache.fill (engineParams);
    engine.setParams (engineParams);
}

void DustDreamProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())                 engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())           engine.noteOff (m.getNoteNumber());
    else if (m.isAftertouch())        engine.polyPressure (m.getNoteNumber(), (float) m.getAfterTouchValue() / 127.0f);
    else if (m.isChannelPressure())   engine.channelPressure ((float) m.getChannelPressureValue() / 127.0f);
    else if (m.isPitchWheel())        engine.pitchBend (((float) m.getPitchWheelValue() - 8192.0f) / 8192.0f);
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isController())
    {
        const float v = (float) m.getControllerValue() / 127.0f;
        switch (m.getControllerNumber())
        {
            case 1:  engine.modWheel (v); break;
            case 11: engine.expression (v); break;          // expression pedal, as on the breakout board
            case 64: engine.setSustain (v >= 0.5f); break;
            default: break;
        }
    }
}

void DustDreamProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    cache.fill (engineParams);
    engine.setParams (engineParams);

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    float* L = buffer.getWritePointer (0);
    float* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    // Mono hosts: render R into scratch space and sum.
    if (R == nullptr)
    {
        if ((int) scratch.size() < numSamples) scratch.resize ((size_t) numSamples); // rare: host exceeded prepared size
        R = scratch.data();
    }

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (0, numSamples, meta.samplePosition);
        if (t > pos) { engine.render (L + pos, R + pos, t - pos); pos = t; }
        handleMidi (meta.getMessage());
    }
    if (pos < numSamples) engine.render (L + pos, R + pos, numSamples - pos);

    if (numCh == 1)
        for (int i = 0; i < numSamples; ++i) L[i] = 0.5f * (L[i] + R[i]);
    for (int c = 2; c < numCh; ++c) buffer.clear (c, 0, numSamples);
}

void DustDreamProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    currentProgram = index;

    const auto infos = ddp::allInfos();
    for (const auto& info : infos)                                   // reset to defaults
        if (auto* param = apvts.getParameter (info.id))
            param->setValueNotifyingHost (param->convertTo0to1 (info.def));

    for (const auto& [id, value] : presets[(size_t) index].values)    // apply overrides
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
}

const juce::String DustDreamProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? presets[(size_t) index].name : juce::String();
}

void DustDreamProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void DustDreamProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = juce::ValueTree::fromXml (*xml);
            currentProgram = (int) state.getProperty ("program", 0);
            apvts.replaceState (state);
        }
}

juce::AudioProcessorEditor* DustDreamProcessor::createEditor() { return new DustDreamEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DustDreamProcessor(); }
