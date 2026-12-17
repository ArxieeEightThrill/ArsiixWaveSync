#include "PluginProcessor.h"
#include "PluginEditor.h"

WaveVizProcessor::WaveVizProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ARSIIX_WAVEVIZ", createParameterLayout())
{
    apvts.state.setProperty ("preset", 0, nullptr);
}

bool WaveVizProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono())
           && out == l.getMainInputChannelSet();
}

void WaveVizProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;   // audio dilewatkan tanpa diubah (pure analyzer)

    const int n = buffer.getNumSamples();
    if (n > 0 && buffer.getNumChannels() > 0)
    {
        const float* l = buffer.getReadPointer (0);
        const float* r = buffer.getReadPointer (buffer.getNumChannels() > 1 ? 1 : 0);

        int w = writePos.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            ringL[(size_t) w] = l[i];
            ringR[(size_t) w] = r[i];
            w = (w + 1) & ringMask;
        }
        writePos.store (w, std::memory_order_release);
    }

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hostPlaying.store (pos->getIsPlaying());
            if (auto b = pos->getBpm())         hostBpm.store (*b);
            if (auto p = pos->getPpqPosition()) hostPpq.store (*p);
        }
}

void WaveVizProcessor::readLatest (int n, float* l, float* r) const
{
    n = juce::jmin (n, ringSize);
    const int end = writePos.load (std::memory_order_acquire);
    int start = (end - n) & ringMask;
    for (int i = 0; i < n; ++i)
    {
        l[i] = ringL[(size_t) start];
        r[i] = ringR[(size_t) start];
        start = (start + 1) & ringMask;
    }
}

void WaveVizProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void WaveVizProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* WaveVizProcessor::createEditor() { return new WaveVizEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WaveVizProcessor(); }
