#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
#include <algorithm>
#include <cmath>

// Hasil analisa audio per frame
struct Features
{
    static constexpr int NB = 128;           // jumlah band spektrum internal
    std::array<float, NB> bands {};          // 0..1, sudah dihaluskan
    float bass = 0, mid = 0, treble = 0;     // 0..1
    float rms = 0, peak = 0;                 // linear
    bool  beat = false;                      // true pada frame saat ketukan terdeteksi
    float bpm = 0;                           // estimasi tempo dari audio
};

// FFT 2048 + deteksi ketukan (spectral flux + threshold adaptif) + estimasi BPM
class Analyzer
{
public:
    static constexpr int order = 11;
    static constexpr int N = 1 << order;

    Analyzer() : fft (order), window ((size_t) N, juce::dsp::WindowingFunction<float>::hann, false)
    {
        prevMag.fill (0.f);
        flux.fill (0.f);
    }

    void analyse (const float* mono, double sr, float sens, float smooth, float beatSens,
                  float fmin, float fmax, bool logScale, double nowSec, float dt, Features& f)
    {
        std::fill (fftData.begin(), fftData.end(), 0.f);
        std::copy (mono, mono + N, fftData.begin());

        double sumSq = 0.0; float pk = 0.f;
        for (int i = 0; i < N; ++i) { sumSq += (double) mono[i] * mono[i]; pk = std::max (pk, std::abs (mono[i])); }
        f.rms  = (float) std::sqrt (sumSq / N);
        f.peak = pk;

        window.multiplyWithWindowingTable (fftData.data(), (size_t) N);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        const float binHz = (float) (sr / N);
        const int   maxBin = N / 2 - 1;

        // ---- spektrum (band) -------------------------------------------------
        fmax = std::min (fmax, (float) (sr * 0.49));
        fmin = std::min (fmin, fmax * 0.5f);
        const float keep = std::pow (smooth, dt * 60.f);

        for (int i = 0; i < Features::NB; ++i)
        {
            const float t0 = (float) i / Features::NB, t1 = (float) (i + 1) / Features::NB;
            float f0, f1;
            if (logScale) { f0 = fmin * std::pow (fmax / fmin, t0); f1 = fmin * std::pow (fmax / fmin, t1); }
            else          { f0 = fmin + (fmax - fmin) * t0;          f1 = fmin + (fmax - fmin) * t1; }

            int b0 = juce::jlimit (1, maxBin, (int) std::floor (f0 / binHz));
            int b1 = juce::jlimit (b0 + 1, maxBin + 1, (int) std::ceil (f1 / binHz));

            float m = 0.f;
            for (int b = b0; b < b1; ++b) m = std::max (m, fftData[(size_t) b]);

            const float v = magToV (m, 0.5f * (f0 + f1), sens);
            float& cur = f.bands[(size_t) i];
            if (v > cur) cur += (v - cur) * 0.85f;      // attack cepat
            else         cur = cur * keep + v * (1.f - keep); // release halus
        }

        auto avgRange = [&] (float hz0, float hz1)
        {
            int b0 = juce::jlimit (1, maxBin, (int) (hz0 / binHz)), b1 = juce::jlimit (b0 + 1, maxBin, (int) (hz1 / binHz));
            float s = 0.f;
            for (int b = b0; b < b1; ++b) s += magToV (fftData[(size_t) b], (float) b * binHz, sens);
            return s / (float) (b1 - b0);
        };
        const float bs = avgRange (30.f, 180.f), ms = avgRange (180.f, 4000.f), ts = avgRange (4000.f, 15000.f);
        f.bass   = f.bass   * 0.6f + bs * 0.4f;
        f.mid    = f.mid    * 0.6f + ms * 0.4f;
        f.treble = f.treble * 0.6f + ts * 0.4f;

        // ---- deteksi ketukan (spectral flux pada 40Hz - 3kHz) -----------------
        const int lo = std::max (1, (int) (40.f / binHz)), hi = std::min (maxBin, (int) (3000.f / binHz));
        float fl = 0.f;
        for (int b = lo; b < hi; ++b)
        {
            const float m = std::log1p (fftData[(size_t) b] * (4.f / N) * 200.f);
            const float d = m - prevMag[(size_t) b];
            if (d > 0.f) fl += d * (b < (int) (200.f / binHz) ? 1.6f : 1.f);   // bass diberi bobot lebih
            prevMag[(size_t) b] = m;
        }
        fl /= (float) (hi - lo);

        flux[(size_t) fluxPos] = fl;
        fluxPos = (fluxPos + 1) % (int) flux.size();
        float mean = 0.f, var = 0.f;
        for (float v : flux) mean += v;
        mean /= (float) flux.size();
        for (float v : flux) var += (v - mean) * (v - mean);
        const float sd = std::sqrt (var / (float) flux.size());

        const float k = juce::jmap (beatSens, 0.f, 1.f, 3.0f, 1.0f);
        const float threshold = mean + k * sd + 0.004f;

        f.beat = false;
        if (fl > threshold && f.rms > 0.003f && (nowSec - lastBeat) > 0.22)
        {
            f.beat = true;
            if (lastBeat > 0.0)
            {
                double ibi = nowSec - lastBeat;
                if (ibi < 1.6)
                {
                    while (ibi < 0.33) ibi *= 2.0;     // lipat oktaf ke rentang 80-180 BPM
                    while (ibi > 0.75) ibi *= 0.5;
                    intervals.push_back ((float) ibi);
                    if (intervals.size() > 24) intervals.erase (intervals.begin());
                    auto tmp = intervals; std::sort (tmp.begin(), tmp.end());
                    const float med = tmp[tmp.size() / 2];
                    const float newBpm = 60.f / med;
                    f.bpm = (f.bpm <= 0.f) ? newBpm : f.bpm * 0.8f + newBpm * 0.2f;
                }
            }
            lastBeat = nowSec;
        }
        if (nowSec - lastBeat > 4.0) { f.bpm = 0.f; intervals.clear(); }
    }

private:
    static float magToV (float mag, float freq, float sens)
    {
        float db = 20.f * std::log10 (mag * 4.f / (float) N + 1e-9f);
        db += 2.5f * std::log2 (std::max (freq, 20.f) / 1000.f);      // tilt agar bass tidak mendominasi
        return juce::jlimit (0.f, 1.f, ((db + 78.f) / 66.f) * sens);
    }

    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    std::array<float, 2 * N> fftData {};
    std::array<float, N / 2> prevMag {};
    std::array<float, 50> flux {};
    int fluxPos = 0;
    double lastBeat = 0.0;
    std::vector<float> intervals;
};
