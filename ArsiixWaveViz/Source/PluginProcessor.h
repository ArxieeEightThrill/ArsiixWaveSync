#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "Params.h"

class WaveVizProcessor : public juce::AudioProcessor
{
public:
    WaveVizProcessor();
    ~WaveVizProcessor() override = default;

    void prepareToPlay (double sr, int) override { sampleRate.store (sr); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Arsiix Wave Viz"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Ambil n sample terbaru (dipanggil dari thread GUI)
    void readLatest (int n, float* l, float* r) const;

    int getCurrentPreset() const { return (int) apvts.state.getProperty ("preset", 0); }

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<double> sampleRate { 44100.0 };
    std::atomic<double> hostBpm { 0.0 }, hostPpq { 0.0 };
    std::atomic<bool>   hostPlaying { false };

private:
    static constexpr int ringSize = 1 << 14;
    static constexpr int ringMask = ringSize - 1;
    std::array<float, ringSize> ringL {}, ringR {};
    std::atomic<int> writePos { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveVizProcessor)
};
