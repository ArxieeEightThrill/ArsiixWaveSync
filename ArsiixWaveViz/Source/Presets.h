#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include <utility>

// Preset = nama + daftar override parameter (sisanya kembali ke nilai default)
struct Preset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;
};

const std::vector<Preset>& getPresets();

void applyPresetTo (juce::AudioProcessorValueTreeState& apvts, int index);
