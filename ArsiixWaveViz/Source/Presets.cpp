#include "Presets.h"
#include "Params.h"

// Indeks mode : 0 Waveform, 1 Mirror, 2 Bars, 3 Circular, 4 RadialBars, 5 Lissajous,
//               6 Particles, 7 Waterfall, 8 Tunnel, 9 Spectrogram  (modeB = indeks + 1, 0 = off)
// Tema        : 0 Neon, 1 Sunset, 2 Ocean, 3 Toxic, 4 Candy, 5 Ice, 6 Fire&Ice, 7 Mono, 8 Vapor, 9 Gold
// colMode     : 0 Gradient, 1 Solid, 2 Amplitude, 3 Beat Flash, 4 Rainbow
// bg          : 0 Solid, 1 Gradient, 2 Grid, 3 Starfield
const std::vector<Preset>& getPresets()
{
    using namespace ID;
    static const std::vector<Preset> p
    {
        { "01 Classic Candy",     { { modeA, 0 }, { theme, 0 }, { lineW, 3 }, { glow, 0.6f }, { fill, 0.25f }, { trail, 0.35f } } },
        { "02 Neon Mirror",       { { modeA, 1 }, { theme, 8 }, { glow, 0.7f }, { fill, 0.5f }, { trail, 0.5f }, { zoom, 0.06f } } },
        { "03 Bass Pump",         { { modeA, 2 }, { bars, 32 }, { gap, 0.3f }, { theme, 1 }, { beatReact, 1.6f }, { zoom, 0.12f },
                                    { bgPulse, 0.6f }, { colMode, 2 }, { trail, 0.3f } } },
        { "04 Spectrum Sunrise",  { { modeA, 2 }, { bars, 64 }, { theme, 1 }, { glow, 0.4f }, { bg, 1 }, { peaks, 1 } } },
        { "05 Pulse Ring",        { { modeA, 3 }, { theme, 2 }, { lineW, 4 }, { glow, 0.8f }, { trail, 0.6f }, { beatReact, 1.4f }, { fill, 0.2f } } },
        { "06 Sunburst",          { { modeA, 4 }, { bars, 96 }, { theme, 9 }, { gap, 0.35f }, { rot, 12 }, { rotBeat, 1 }, { glow, 0.5f } } },
        { "07 Kaleido Wave",      { { modeA, 0 }, { symm, 6 }, { theme, 4 }, { rot, 20 }, { trail, 0.7f }, { glow, 0.7f }, { size, 0.6f }, { lineW, 2 } } },
        { "08 Goniometer",        { { modeA, 5 }, { theme, 3 }, { glow, 0.8f }, { trail, 0.8f }, { lineW, 2 }, { bg, 0 } } },
        { "09 Star Burst",        { { modeA, 6 }, { parts, 600 }, { theme, 0 }, { pspeed, 1.4f }, { bg, 3 }, { trail, 0.6f } } },
        { "10 Joy Waterfall",     { { modeA, 7 }, { theme, 7 }, { bg, 0 }, { lineW, 1.5f }, { glow, 0.2f }, { trail, 0 } } },
        { "11 Hyper Tunnel",      { { modeA, 8 }, { theme, 8 }, { lineW, 3 }, { glow, 0.7f }, { trail, 0.5f }, { zoom, 0.1f }, { pspeed, 1.3f }, { bg, 2 } } },
        { "12 Heat Map",          { { modeA, 9 }, { theme, 1 }, { bg, 0 }, { vign, 0.2f } } },
        { "13 Fire & Ice Dual",   { { modeA, 2 }, { modeB, 1 }, { theme, 6 }, { blendB, 0.8f }, { bars, 48 }, { colMode, 0 }, { trail, 0.3f } } },
        { "14 Orbital",           { { modeA, 3 }, { modeB, 5 }, { theme, 5 }, { rot, 15 }, { blendB, 0.5f }, { bars, 72 }, { glow, 0.6f } } },
        { "15 Laser Show",        { { modeA, 0 }, { symm, 8 }, { theme, 3 }, { glow, 1 }, { lineW, 1.5f }, { rot, 45 }, { rotBeat, 1 },
                                    { trail, 0.85f }, { size, 0.5f }, { colMode, 4 } } },
        { "16 Lo-Fi Chill",       { { modeA, 1 }, { theme, 5 }, { smooth, 0.85f }, { glow, 0.3f }, { trail, 0.7f }, { bg, 1 }, { beatReact, 0.5f },
                                    { sens, 0.9f }, { zoom, 0.02f } } },
        { "17 Rave Strobe",       { { modeA, 2 }, { modeB, 7 }, { theme, 4 }, { colMode, 3 }, { beatReact, 2 }, { shake, 0.6f }, { zoom, 0.2f },
                                    { bgPulse, 1 }, { trail, 0.15f } } },
        { "18 Midnight Drive",    { { modeA, 8 }, { modeB, 1 }, { theme, 8 }, { bg, 2 }, { pspeed, 0.8f }, { lineW, 2 }, { glow, 0.8f }, { blendB, 0.5f } } },
        { "19 Cyber Rain",        { { modeA, 6 }, { modeB, 3 }, { parts, 800 }, { theme, 3 }, { pspeed, 2 }, { bars, 24 }, { blendB, 0.4f }, { bg, 3 } } },
        { "20 Minimal Line",      { { modeA, 0 }, { theme, 7 }, { glow, 0 }, { fill, 0 }, { lineW, 1.5f }, { trail, 0 }, { bg, 0 }, { vign, 0 },
                                    { hud, 0 }, { zoom, 0 }, { bgPulse, 0 } } },
    };
    return p;
}

void applyPresetTo (juce::AudioProcessorValueTreeState& apvts, int index)
{
    const auto& presets = getPresets();
    if (index < 0 || index >= (int) presets.size())
        return;

    // 1) semua parameter kembali ke default
    for (auto* prm : apvts.processor.getParameters())
        prm->setValueNotifyingHost (prm->getDefaultValue());

    // 2) terapkan override milik preset
    for (auto& [id, value] : presets[(size_t) index].values)
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (value));

    apvts.state.setProperty ("preset", index, nullptr);
}
