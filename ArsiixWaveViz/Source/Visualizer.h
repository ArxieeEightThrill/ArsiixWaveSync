#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <deque>
#include <vector>
#include <array>
#include <functional>
#include <limits>
#include <algorithm>
#include "PluginProcessor.h"
#include "Analyzer.h"
#include "Themes.h"

// Komponen visualizer realtime (60 fps): analisa audio -> deteksi ketukan -> render 10 mode x 2 layer
class Visualizer : public juce::Component, private juce::Timer
{
public:
    explicit Visualizer (WaveVizProcessor&);
    ~Visualizer() override { stopTimer(); }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDoubleClick (const juce::MouseEvent&) override { if (onToggleUI) onToggleUI(); }

    std::function<void()> onToggleUI;

private:
    // ---- pengaturan yang dibaca dari parameter tiap frame
    struct Settings
    {
        int modeA = 0, modeB = -1, theme = 0, colMode = 0, channel = 0, beatSrc = 0, symm = 1, bars = 48, parts = 300, bg = 1, win = 1024;
        float blendB = .6f, cycle = 0, sens = 1, smooth = .6f, beatSens = .6f, beatReact = 1, lineW = 2.5f, glow = .5f, fill = .3f,
              rot = 0, gap = .25f, trail = .4f, zoom = .05f, shake = 0, pspeed = 1, bgPulse = .3f, fmin = 30, fmax = 16000, size = 1, vign = .4f;
        bool mirror = false, rotBeat = false, peaks = true, logScale = true, curve = true, hud = true;
    };

    struct Particle { float x, y, vx, vy, life, decay, hue, size; };
    struct Ring     { float z; std::array<float, 32> amp; };
    struct Star     { float ang, dist, speed; };

    void timerCallback() override;
    void loadSettings();
    void updateState (float dt, double now);
    void onBeat();
    void renderFrame();

    void drawBackground (juce::Graphics&, float alpha);
    void drawLayer (juce::Graphics&, int mode, float alpha);
    void drawMode  (juce::Graphics&, int mode);

    void drawWaveform   (juce::Graphics&, juce::Rectangle<float> a);
    void drawMirrorWave (juce::Graphics&, juce::Rectangle<float> a);
    void drawBars       (juce::Graphics&, juce::Rectangle<float> a);
    void drawCircular   (juce::Graphics&, juce::Rectangle<float> a);
    void drawRadialBars (juce::Graphics&, juce::Rectangle<float> a);
    void drawLissajous  (juce::Graphics&, juce::Rectangle<float> a);
    void drawParticles  (juce::Graphics&, juce::Rectangle<float> a);
    void drawWaterfall  (juce::Graphics&, juce::Rectangle<float> a);
    void drawTunnel     (juce::Graphics&, juce::Rectangle<float> a);
    void drawSpectrogram(juce::Graphics&, juce::Rectangle<float> a);

    juce::Colour pal (float t) const;
    juce::Colour colorAt (float pos, float amp) const;
    juce::ColourGradient makeGradient (juce::Point<float> a, juce::Point<float> b, float amp) const;
    void strokeGlow (juce::Graphics&, const juce::Path&, const juce::ColourGradient&, float width) const;
    float wv (const std::vector<float>& w, float u) const;
    float gain() const { return s.sens * (1.f + beatEnv * s.beatReact * 0.35f); }
    bool usesMode (int m) const { return s.modeA == m || s.modeB == m; }

    WaveVizProcessor& proc;
    Settings s;
    Analyzer analyzer;
    Features f;

    std::vector<float> rawL, rawR, rawM, waveMain, waveL, waveR;
    std::array<float, 128> barVal {}, peakCap {};
    std::vector<Particle> particles;
    std::vector<Ring> rings;
    std::vector<Star> stars;
    std::deque<std::array<float, 64>> history;
    juce::Image frame, specImg;
    int specHead = 0, frameCount = 0;

    float beatEnv = 0, huePhase = 0, angle = 0, rotVel = 0, gridScroll = 0, ringTimer = 0, displayBpm = 0, layerAlpha = 1.f, posShift = 0.f;
    bool  firstFrame = true;
    long long lastQuarter = std::numeric_limits<long long>::min();
    double lastTime = 0;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Visualizer)
};
