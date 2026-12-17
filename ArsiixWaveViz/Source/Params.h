#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// ---------------------------------------------------------------------------
//  Semua parameter plugin (otomatis tersimpan di project FL Studio)
// ---------------------------------------------------------------------------
namespace ID
{
    // layer & sumber
    inline constexpr const char* modeA   = "modeA";
    inline constexpr const char* modeB   = "modeB";
    inline constexpr const char* blendB  = "blendB";
    inline constexpr const char* channel = "channel";
    inline constexpr const char* size    = "size";
    inline constexpr const char* win     = "win";
    inline constexpr const char* symm    = "symm";
    inline constexpr const char* mirror  = "mirror";
    inline constexpr const char* bars    = "bars";
    inline constexpr const char* gap     = "gap";
    inline constexpr const char* peaks   = "peaks";
    inline constexpr const char* curve   = "curve";
    inline constexpr const char* parts   = "parts";
    inline constexpr const char* pspeed  = "pspeed";
    // beat / analisa
    inline constexpr const char* beatSrc   = "beatSrc";
    inline constexpr const char* beatSens  = "beatSens";
    inline constexpr const char* beatReact = "beatReact";
    inline constexpr const char* sens      = "sens";
    inline constexpr const char* smooth    = "smooth";
    inline constexpr const char* fmin      = "fmin";
    inline constexpr const char* fmax      = "fmax";
    inline constexpr const char* logScale  = "logScale";
    // tampilan
    inline constexpr const char* theme    = "theme";
    inline constexpr const char* colMode  = "colMode";
    inline constexpr const char* cycle    = "cycle";
    inline constexpr const char* lineW    = "lineW";
    inline constexpr const char* glow     = "glow";
    inline constexpr const char* fill     = "fill";
    inline constexpr const char* trail    = "trail";
    inline constexpr const char* vign     = "vign";
    inline constexpr const char* hud      = "hud";
    // gerak & background
    inline constexpr const char* rot      = "rot";
    inline constexpr const char* rotBeat  = "rotBeat";
    inline constexpr const char* zoom     = "zoom";
    inline constexpr const char* shake    = "shake";
    inline constexpr const char* bg       = "bg";
    inline constexpr const char* bgPulse  = "bgPulse";
}

inline const juce::StringArray modeNames {
    "Waveform", "Mirror Wave", "Spectrum Bars", "Circular Wave", "Radial Bars",
    "Lissajous XY", "Particles", "Waterfall", "Tunnel Rings", "Spectrogram" };

inline const juce::StringArray modeBNames {
    "Off", "Waveform", "Mirror Wave", "Spectrum Bars", "Circular Wave", "Radial Bars",
    "Lissajous XY", "Particles", "Waterfall", "Tunnel Rings", "Spectrogram" };

inline const juce::StringArray themeNames {
    "Neon Night", "Sunset Blaze", "Ocean Deep", "Toxic Green", "Candy Pop",
    "Ice Crystal", "Fire & Ice", "Monochrome", "Vaporwave", "Gold Royale" };

inline const juce::StringArray colModeNames {
    "Theme Gradient", "Solid Accent", "Amplitude", "Beat Flash", "Rainbow" };

inline const juce::StringArray channelNames { "Mix", "Left", "Right", "Stereo L/R" };
inline const juce::StringArray beatSrcNames { "Audio Detect", "Host Tempo Grid", "Both" };
inline const juce::StringArray bgNames      { "Solid", "Gradient", "Perspective Grid", "Starfield" };

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto F = [&] (const char* id, const char* name, float lo, float hi, float def, float skew = 1.0f)
    {
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                      NormalisableRange<float> (lo, hi, 0.0001f, skew), def));
    };
    auto I = [&] (const char* id, const char* name, int lo, int hi, int def)
    {
        l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def));
    };
    auto B = [&] (const char* id, const char* name, bool def)
    {
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };
    auto C = [&] (const char* id, const char* name, const StringArray& choices, int def)
    {
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
    };

    // --- layers
    C (ID::modeA,  "Layer A",        modeNames,  0);
    C (ID::modeB,  "Layer B",        modeBNames, 0);
    F (ID::blendB, "Layer B Mix",    0.f, 1.f, 0.6f);
    C (ID::channel,"Channel",        channelNames, 0);
    F (ID::size,   "Size",           0.3f, 1.5f, 1.0f);
    I (ID::win,    "Time Window",    256, 4096, 1024);
    I (ID::symm,   "Symmetry",       1, 8, 1);
    B (ID::mirror, "Mirror",         false);
    I (ID::bars,   "Bar Count",      8, 128, 48);
    F (ID::gap,    "Bar Gap",        0.f, 0.8f, 0.25f);
    B (ID::peaks,  "Peak Caps",      true);
    B (ID::curve,  "Smooth Curves",  true);
    I (ID::parts,  "Particles",      0, 1000, 300);
    F (ID::pspeed, "Motion Speed",   0.1f, 3.f, 1.f);

    // --- beat / analysis
    C (ID::beatSrc,   "Beat Source",   beatSrcNames, 0);
    F (ID::beatSens,  "Beat Sensitivity", 0.f, 1.f, 0.6f);
    F (ID::beatReact, "Beat Reaction", 0.f, 2.f, 1.f);
    F (ID::sens,      "Gain",          0.1f, 4.f, 1.f);
    F (ID::smooth,    "Smoothing",     0.f, 0.95f, 0.6f);
    F (ID::fmin,      "Freq Min",      20.f, 2000.f, 30.f, 0.35f);
    F (ID::fmax,      "Freq Max",      2000.f, 20000.f, 16000.f, 0.5f);
    B (ID::logScale,  "Log Frequency", true);

    // --- look
    C (ID::theme,   "Theme",        themeNames, 0);
    C (ID::colMode, "Color Mode",   colModeNames, 0);
    F (ID::cycle,   "Color Cycle",  0.f, 1.f, 0.f);
    F (ID::lineW,   "Line Width",   0.5f, 12.f, 2.5f);
    F (ID::glow,    "Glow",         0.f, 1.f, 0.5f);
    F (ID::fill,    "Fill",         0.f, 1.f, 0.3f);
    F (ID::trail,   "Trail",        0.f, 0.93f, 0.4f);
    F (ID::vign,    "Vignette",     0.f, 1.f, 0.4f);
    B (ID::hud,     "Show HUD",     true);

    // --- motion / background
    F (ID::rot,     "Rotation",     -90.f, 90.f, 0.f);
    B (ID::rotBeat, "Rotate on Beat", false);
    F (ID::zoom,    "Zoom Pulse",   0.f, 0.3f, 0.05f);
    F (ID::shake,   "Shake",        0.f, 1.f, 0.f);
    C (ID::bg,      "Background",   bgNames, 1);
    F (ID::bgPulse, "BG Pulse",     0.f, 1.f, 0.3f);

    return l;
}
