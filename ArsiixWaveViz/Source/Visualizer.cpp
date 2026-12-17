#include "Visualizer.h"
#include "Presets.h"

using namespace juce;

static constexpr float kPi = MathConstants<float>::pi;
static constexpr float kTwoPi = MathConstants<float>::twoPi;
static constexpr int kSpecW = 256, kSpecH = 96;

Visualizer::Visualizer (WaveVizProcessor& p) : proc (p)
{
    rawL.assign (8192, 0.f); rawR.assign (8192, 0.f); rawM.assign (8192, 0.f);
    specImg = Image (Image::ARGB, kSpecW, kSpecH, true);
    for (int i = 0; i < 160; ++i)
        stars.push_back ({ rng.nextFloat() * kTwoPi, rng.nextFloat(), 0.3f + rng.nextFloat() * 0.9f });
    setOpaque (true);
    lastTime = Time::getMillisecondCounterHiRes() * 0.001;
    startTimerHz (60);
}

void Visualizer::resized()
{
    const int w = jmax (1, getWidth()), h = jmax (1, getHeight());
    frame = Image (Image::ARGB, w, h, true);
    firstFrame = true;
}

void Visualizer::loadSettings()
{
    auto g = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    s.modeA = (int) g (ID::modeA);       s.modeB = (int) g (ID::modeB) - 1;
    s.theme = (int) g (ID::theme);       s.colMode = (int) g (ID::colMode);
    s.channel = (int) g (ID::channel);   s.beatSrc = (int) g (ID::beatSrc);
    s.symm = (int) g (ID::symm);         s.bars = (int) g (ID::bars);
    s.parts = (int) g (ID::parts);       s.bg = (int) g (ID::bg);
    s.win = (int) g (ID::win);
    s.blendB = g (ID::blendB);  s.cycle = g (ID::cycle);   s.sens = g (ID::sens);     s.smooth = g (ID::smooth);
    s.beatSens = g (ID::beatSens); s.beatReact = g (ID::beatReact); s.lineW = g (ID::lineW); s.glow = g (ID::glow);
    s.fill = g (ID::fill);      s.rot = g (ID::rot);       s.gap = g (ID::gap);       s.trail = g (ID::trail);
    s.zoom = g (ID::zoom);      s.shake = g (ID::shake);   s.pspeed = g (ID::pspeed); s.bgPulse = g (ID::bgPulse);
    s.fmin = g (ID::fmin);      s.fmax = g (ID::fmax);     s.size = g (ID::size);     s.vign = g (ID::vign);
    s.mirror = g (ID::mirror) > 0.5f;   s.rotBeat = g (ID::rotBeat) > 0.5f; s.peaks = g (ID::peaks) > 0.5f;
    s.logScale = g (ID::logScale) > 0.5f; s.curve = g (ID::curve) > 0.5f;   s.hud = g (ID::hud) > 0.5f;
    s.theme = jlimit (0, 9, s.theme);
    s.modeA = jlimit (0, 9, s.modeA);
    s.symm = jmax (1, s.symm);
}

// ===========================================================================
//  Update: ambil audio -> analisa -> ketukan -> state animasi
// ===========================================================================
void Visualizer::timerCallback()
{
    const double now = Time::getMillisecondCounterHiRes() * 0.001;
    const float dt = jlimit (0.001f, 0.1f, (float) (now - lastTime));
    lastTime = now;

    loadSettings();
    updateState (dt, now);
    renderFrame();
    repaint();
}

void Visualizer::onBeat()
{
    beatEnv = 1.f;
    const float minDim = (float) jmin (getWidth(), getHeight());

    if (usesMode (6) && s.parts > 0)
    {
        const int burst = (int) (s.parts * 0.12f * (0.5f + s.beatReact));
        for (int i = 0; i < burst && (int) particles.size() < s.parts; ++i)
        {
            const float a = rng.nextFloat() * kTwoPi;
            const float sp = (120.f + rng.nextFloat() * 380.f) * s.pspeed * (minDim / 600.f);
            particles.push_back ({ 0.f, 0.f, std::cos (a) * sp, std::sin (a) * sp, 1.f,
                                   0.35f + rng.nextFloat() * 0.5f, rng.nextFloat(), 1.5f + rng.nextFloat() * 3.5f });
        }
    }
    if (usesMode (8))
    {
        Ring r; r.z = 0.f;
        for (int i = 0; i < 32; ++i) r.amp[(size_t) i] = f.bands[(size_t) (i * Features::NB / 32)];
        rings.push_back (r);
        ringTimer = 0.f;
    }
    if (s.rotBeat) rotVel += 60.f * s.beatReact * (s.rot < 0 ? -1.f : 1.f);
}

void Visualizer::updateState (float dt, double now)
{
    // ---- ambil sample terbaru
    const int win = jlimit (256, 4096, s.win);
    const int need = jmax (Analyzer::N, 2 * win);
    proc.readLatest (need, rawL.data(), rawR.data());
    for (int i = 0; i < need; ++i) rawM[(size_t) i] = 0.5f * (rawL[(size_t) i] + rawR[(size_t) i]);

    // ---- analisa spektrum + beat
    analyzer.analyse (rawM.data() + (need - Analyzer::N), proc.sampleRate.load(), s.sens, s.smooth, s.beatSens,
                      s.fmin, s.fmax, s.logScale, now, dt, f);

    // ---- sumber ketukan
    bool hostBeat = false;
    const bool hostOk = proc.hostPlaying.load();
    if (hostOk)
    {
        const auto q = (long long) std::floor (proc.hostPpq.load());
        if (lastQuarter != std::numeric_limits<long long>::min() && q != lastQuarter && std::llabs (q - lastQuarter) == 1)
            hostBeat = true;
        lastQuarter = q;
    }
    else lastQuarter = std::numeric_limits<long long>::min();

    bool beat = false;
    switch (s.beatSrc)
    {
        case 0:  beat = f.beat; break;
        case 1:  beat = hostOk ? hostBeat : f.beat; break;
        default: beat = f.beat || hostBeat; break;
    }
    if (beat) onBeat(); else beatEnv *= std::exp (-dt * 5.5f);
    displayBpm = (s.beatSrc != 0 && hostOk && proc.hostBpm.load() > 0.0) ? (float) proc.hostBpm.load() : f.bpm;

    // ---- gelombang (dengan trigger zero-crossing supaya stabil seperti oscilloscope)
    int start = 0;
    for (int i = 0; i < win; ++i)
        if (rawM[(size_t) i] <= 0.f && rawM[(size_t) i + 1] > 0.f) { start = i; break; }

    waveMain.resize ((size_t) win); waveL.resize ((size_t) win); waveR.resize ((size_t) win);
    for (int i = 0; i < win; ++i)
    {
        const size_t k = (size_t) (start + i);
        waveL[(size_t) i] = rawL[k];
        waveR[(size_t) i] = rawR[k];
        waveMain[(size_t) i] = s.channel == 1 ? rawL[k] : s.channel == 2 ? rawR[k] : rawM[k];
    }

    // ---- warna, rotasi
    huePhase = std::fmod (huePhase + s.cycle * dt * 0.5f, 1.f);
    rotVel *= std::exp (-dt * 2.5f);
    angle = std::fmod (angle + (s.rot + rotVel) * dt, 360.f);
    gridScroll = std::fmod (gridScroll + dt * (0.4f + f.rms * 6.f) * s.pspeed, 12.f);

    // ---- bar + peak cap
    const int n = jlimit (8, 128, s.bars);
    for (int i = 0; i < n; ++i)
    {
        const int a = i * Features::NB / n, b = jmax (a + 1, (i + 1) * Features::NB / n);
        float v = 0.f;
        for (int k = a; k < b; ++k) v = jmax (v, f.bands[(size_t) k]);
        barVal[(size_t) i] = v;
        peakCap[(size_t) i] = v > peakCap[(size_t) i] ? v : jmax (0.f, peakCap[(size_t) i] - dt * 0.45f);
    }

    // ---- partikel
    if (usesMode (6))
    {
        const float minDim = (float) jmin (getWidth(), getHeight());
        const float rate = s.parts * (f.bass * 0.8f + f.rms * 1.5f) * dt * 2.5f;
        int spawn = (int) rate + (rng.nextFloat() < (rate - (int) rate) ? 1 : 0);
        while (spawn-- > 0 && (int) particles.size() < s.parts)
        {
            const float a = rng.nextFloat() * kTwoPi;
            const float sp = (40.f + rng.nextFloat() * 160.f) * s.pspeed * (0.5f + f.bass * 2.f) * (minDim / 600.f);
            particles.push_back ({ 0.f, 0.f, std::cos (a) * sp, std::sin (a) * sp, 1.f,
                                   0.4f + rng.nextFloat() * 0.6f, rng.nextFloat(), 1.f + rng.nextFloat() * 2.5f });
        }
        for (auto& p : particles)
        {
            p.x += p.vx * dt; p.y += p.vy * dt;
            const float drag = std::exp (-dt * 0.7f);
            p.vx *= drag; p.vy *= drag;
            p.life -= p.decay * dt;
        }
        particles.erase (std::remove_if (particles.begin(), particles.end(), [] (const Particle& p) { return p.life <= 0.f; }),
                         particles.end());
        if ((int) particles.size() > s.parts) particles.resize ((size_t) s.parts);
    }
    else particles.clear();

    // ---- ring tunnel
    if (usesMode (8))
    {
        ringTimer += dt;
        if (ringTimer > 0.5f / s.pspeed)
        {
            Ring r; r.z = 0.f;
            for (int i = 0; i < 32; ++i) r.amp[(size_t) i] = f.bands[(size_t) (i * Features::NB / 32)];
            rings.push_back (r); ringTimer = 0.f;
        }
        for (auto& r : rings) r.z += dt * (0.3f + f.rms * 1.2f + beatEnv * 0.3f) * s.pspeed;
        rings.erase (std::remove_if (rings.begin(), rings.end(), [] (const Ring& r) { return r.z > 1.f; }), rings.end());
    }
    else rings.clear();

    // ---- waterfall
    if (usesMode (7) && (frameCount & 1) == 0)
    {
        std::array<float, 64> row {};
        for (int i = 0; i < 64; ++i) row[(size_t) i] = jmax (f.bands[(size_t) (i * 2)], f.bands[(size_t) (i * 2 + 1)]);
        history.push_front (row);
        while (history.size() > 32) history.pop_back();
    }

    // ---- spectrogram (satu kolom baru per frame)
    if (usesMode (9))
    {
        specHead = (specHead + 1) % kSpecW;
        const auto& th = getThemes()[(size_t) s.theme];
        for (int y = 0; y < kSpecH; ++y)
        {
            const float v = f.bands[(size_t) (((kSpecH - 1 - y) * Features::NB) / kSpecH)];
            const float t = std::fmod (v * 0.9f + huePhase, 1.f);
            const float x = t * 5.f; const int i = (int) x;
            Colour c = Colour (th.c[(size_t) (i % 5)]).interpolatedWith (Colour (th.c[(size_t) ((i + 1) % 5)]), x - i);
            specImg.setPixelAt (specHead, y, c.withMultipliedBrightness (std::pow (v, 0.8f)));
        }
    }
    ++frameCount;
}

// ===========================================================================
//  Warna
// ===========================================================================
Colour Visualizer::pal (float t) const
{
    const auto& th = getThemes()[(size_t) s.theme];
    t -= std::floor (t);
    const float x = t * 5.f; const int i = (int) x;
    return Colour (th.c[(size_t) (i % 5)]).interpolatedWith (Colour (th.c[(size_t) ((i + 1) % 5)]), x - (float) i);
}

Colour Visualizer::colorAt (float pos, float amp) const
{
    const auto& th = getThemes()[(size_t) s.theme];
    pos += posShift;
    Colour c;
    switch (s.colMode)
    {
        case 1:  c = Colour (th.accent); break;
        case 2:  c = pal (amp * 0.9f + huePhase); break;
        case 3:  c = pal (pos * 0.4f + beatEnv * 0.6f + huePhase); break;
        case 4:  c = Colour::fromHSV (std::fmod (pos + huePhase + 1.f, 1.f), 0.75f, 1.f, 1.f); break;
        default: c = pal (pos + huePhase); break;
    }
    c = c.brighter (beatEnv * s.beatReact * 0.35f);
    return c.withMultipliedAlpha (layerAlpha);
}

ColourGradient Visualizer::makeGradient (Point<float> a, Point<float> b, float amp) const
{
    if (a == b) b.x += 1.f;
    ColourGradient g (colorAt (0.f, amp), a, colorAt (1.f, amp), b, false);
    for (int k = 1; k < 5; ++k) g.addColour (k / 5.0, colorAt (k / 5.f, amp));
    return g;
}

void Visualizer::strokeGlow (Graphics& g, const Path& p, const ColourGradient& grad, float width) const
{
    if (s.glow > 0.01f)
    {
        for (int k = 3; k >= 1; --k)
        {
            auto gg = grad;
            gg.multiplyOpacity (jlimit (0.f, 1.f, 0.11f * s.glow * (1.f + beatEnv * 0.4f)));
            g.setGradientFill (gg);
            g.strokePath (p, PathStrokeType (width + (float) k * s.glow * 6.f * (1.f + beatEnv * 0.5f),
                                             PathStrokeType::curved, PathStrokeType::rounded));
        }
    }
    g.setGradientFill (grad);
    g.strokePath (p, PathStrokeType (width, PathStrokeType::curved, PathStrokeType::rounded));
}

float Visualizer::wv (const std::vector<float>& w, float u) const
{
    if (w.empty()) return 0.f;
    const float x = jlimit (0.f, 1.f, u) * (float) (w.size() - 1);
    const int i = (int) x; const float fr = x - (float) i;
    const float a = w[(size_t) i], b = w[(size_t) jmin (i + 1, (int) w.size() - 1)];
    return a + (b - a) * fr;
}

// ===========================================================================
//  Render
// ===========================================================================
void Visualizer::renderFrame()
{
    if (frame.isNull()) return;
    Graphics g (frame);

    const float bgAlpha = (firstFrame || s.trail < 0.01f) ? 1.f : jmax (0.04f, 1.f - s.trail);
    drawBackground (g, bgAlpha);
    firstFrame = false;

    posShift = 0.f;
    drawLayer (g, s.modeA, 1.f);
    if (s.modeB >= 0) drawLayer (g, s.modeB, s.blendB);
}

void Visualizer::drawBackground (Graphics& g, float alpha)
{
    const auto& th = getThemes()[(size_t) s.theme];
    const auto r = frame.getBounds().toFloat();
    const float w = r.getWidth(), h = r.getHeight(), cx = w * 0.5f, cy = h * 0.5f;
    const Colour top (th.bgTop), bot (th.bgBottom), acc (th.accent);

    if (s.bg == 0) g.setColour (top.withAlpha (alpha));
    else           g.setGradientFill (ColourGradient (top.withAlpha (alpha), 0.f, 0.f, bot.withAlpha (alpha), 0.f, h, false));
    g.fillRect (r);

    if (s.bg == 2)   // perspective grid
    {
        const float hz = h * 0.45f;
        for (int k = 0; k < 12; ++k)
        {
            const float t = std::fmod ((float) k + gridScroll, 12.f) / 12.f;
            const float y = hz + (h - hz) * t * t;
            g.setColour (acc.withAlpha (0.08f + 0.35f * t));
            g.drawHorizontalLine ((int) y, 0.f, w);
        }
        for (int j = -12; j <= 12; ++j)
        {
            g.setColour (acc.withAlpha (0.18f));
            g.drawLine (cx, hz, cx + (float) j * w * 0.12f, h, 1.f);
        }
    }
    else if (s.bg == 3)   // starfield
    {
        const float md = jmax (w, h) * 0.6f;
        const float dt = 1.f / 60.f;
        for (auto& st : stars)
        {
            st.dist += dt * (0.05f + f.rms * 1.4f + beatEnv * 0.25f) * st.speed * s.pspeed;
            if (st.dist > 1.2f) { st.dist = 0.02f; st.ang = rng.nextFloat() * kTwoPi; }
            const float d = st.dist * st.dist * md;
            const float x = cx + std::cos (st.ang) * d, y = cy + std::sin (st.ang) * d;
            const float sz = 0.8f + st.dist * 2.6f;
            g.setColour (Colours::white.withAlpha (jlimit (0.f, 1.f, st.dist * 1.2f)));
            g.fillEllipse (x - sz * 0.5f, y - sz * 0.5f, sz, sz);
        }
    }

    if (s.bgPulse > 0.01f && beatEnv > 0.01f)
    {
        ColourGradient rg (acc.withAlpha (jlimit (0.f, 1.f, beatEnv * s.bgPulse * 0.5f)), cx, cy,
                           acc.withAlpha (0.f), cx + jmax (w, h) * 0.7f, cy, true);
        g.setGradientFill (rg);
        g.fillRect (r);
    }
}

void Visualizer::drawLayer (Graphics& g, int mode, float alpha)
{
    layerAlpha = alpha;
    const float cx = frame.getWidth() * 0.5f, cy = frame.getHeight() * 0.5f;
    const int reps = s.symm;
    const bool needsTransform = reps > 1 || s.mirror || std::abs (angle) > 0.01f;

    for (int k = 0; k < reps; ++k)
        for (int m = 0; m < (s.mirror ? 2 : 1); ++m)
        {
            Graphics::ScopedSaveState ss (g);
            if (needsTransform)
            {
                auto t = AffineTransform::rotation (degreesToRadians (angle + 360.f * (float) k / (float) reps), cx, cy);
                if (m == 1) t = t.followedBy (AffineTransform::scale (-1.f, 1.f, cx, cy));
                g.addTransform (t);
            }
            drawMode (g, mode);
        }
}

void Visualizer::drawMode (Graphics& g, int mode)
{
    auto full = frame.getBounds().toFloat();
    auto a = full.withSizeKeepingCentre (full.getWidth() * s.size, full.getHeight() * s.size);
    switch (mode)
    {
        case 0: drawWaveform (g, a);    break;
        case 1: drawMirrorWave (g, a);  break;
        case 2: drawBars (g, a);        break;
        case 3: drawCircular (g, a);    break;
        case 4: drawRadialBars (g, a);  break;
        case 5: drawLissajous (g, a);   break;
        case 6: drawParticles (g, a);   break;
        case 7: drawWaterfall (g, a);   break;
        case 8: drawTunnel (g, a);      break;
        case 9: drawSpectrogram (g, a); break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
static Path buildWavePath (const std::function<float (float)>& valueAt, Rectangle<float> a, float cy, float hScale, int pts, bool curved)
{
    Path p;
    float px = 0, py = 0;
    for (int i = 0; i < pts; ++i)
    {
        const float u = (float) i / (float) (pts - 1);
        const float x = a.getX() + u * a.getWidth();
        const float y = cy - valueAt (u) * hScale;
        if (i == 0) p.startNewSubPath (x, y);
        else if (curved) p.quadraticTo (px, py, 0.5f * (px + x), 0.5f * (py + y));
        else p.lineTo (x, y);
        px = x; py = y;
    }
    if (curved) p.lineTo (px, py);
    return p;
}

void Visualizer::drawWaveform (Graphics& g, Rectangle<float> a)
{
    const float cy = a.getCentreY(), hs = a.getHeight() * 0.45f * gain();
    const int pts = jlimit (64, 600, (int) (a.getWidth() * 0.5f));
    const float lw = s.lineW * (1.f + beatEnv * s.beatReact * 0.35f);
    const float amp = jlimit (0.f, 1.f, f.rms * 4.f);

    auto drawOne = [&] (const std::vector<float>& w)
    {
        auto p = buildWavePath ([&] (float u) { return wv (w, u); }, a, cy, hs, pts, s.curve);
        auto grad = makeGradient ({ a.getX(), cy }, { a.getRight(), cy }, amp);
        if (s.fill > 0.01f)
        {
            Path fp = p;
            fp.lineTo (a.getRight(), cy); fp.lineTo (a.getX(), cy); fp.closeSubPath();
            auto fg = grad; fg.multiplyOpacity (s.fill * 0.5f);
            g.setGradientFill (fg); g.fillPath (fp);
        }
        strokeGlow (g, p, grad, lw);
    };

    if (s.channel == 3) { posShift = 0.f; drawOne (waveL); posShift = 0.5f; drawOne (waveR); posShift = 0.f; }
    else drawOne (waveMain);
}

void Visualizer::drawMirrorWave (Graphics& g, Rectangle<float> a)
{
    const int pts = jlimit (48, 320, (int) (a.getWidth() / 3.f));
    const float cy = a.getCentreY(), hs = a.getHeight() * 0.45f * gain();
    const int seg = jmax (1, (int) waveMain.size() / pts);
    std::vector<float> env ((size_t) pts);
    for (int i = 0; i < pts; ++i)
    {
        float m = 0.f;
        for (int k = 0; k < seg; ++k) m = jmax (m, std::abs (waveMain[(size_t) jmin ((int) waveMain.size() - 1, i * seg + k)]));
        env[(size_t) i] = m;
    }
    Path top, bottom;
    auto pt = [&] (int i, float sign) { return Point<float> (a.getX() + a.getWidth() * (float) i / (float) (pts - 1), cy - sign * env[(size_t) i] * hs); };
    top.startNewSubPath (pt (0, 1));
    for (int i = 1; i < pts; ++i) { auto q = pt (i, 1), pr = pt (i - 1, 1); s.curve ? top.quadraticTo (pr, (pr + q) * 0.5f) : top.lineTo (q); }
    bottom.startNewSubPath (pt (0, -1));
    for (int i = 1; i < pts; ++i) { auto q = pt (i, -1), pr = pt (i - 1, -1); s.curve ? bottom.quadraticTo (pr, (pr + q) * 0.5f) : bottom.lineTo (q); }

    Path shape = top;
    shape.lineTo (pt (pts - 1, -1));
    for (int i = pts - 1; i >= 0; --i) shape.lineTo (pt (i, -1));
    shape.closeSubPath();

    auto grad = makeGradient ({ a.getX(), cy }, { a.getRight(), cy }, jlimit (0.f, 1.f, f.rms * 4.f));
    auto fg = grad; fg.multiplyOpacity (0.2f + s.fill * 0.6f);
    g.setGradientFill (fg); g.fillPath (shape);

    const float lw = s.lineW * (1.f + beatEnv * s.beatReact * 0.35f);
    strokeGlow (g, top, grad, lw);
    strokeGlow (g, bottom, grad, lw);
}

void Visualizer::drawBars (Graphics& g, Rectangle<float> a)
{
    const int n = jlimit (8, 128, s.bars);
    const float bw = a.getWidth() / (float) n, gw = bw * s.gap, w = jmax (1.f, bw - gw);
    const float maxH = a.getHeight() * 0.92f;
    for (int i = 0; i < n; ++i)
    {
        const float v = barVal[(size_t) i];
        const float h = jmax (2.f, v * maxH * (1.f + beatEnv * s.beatReact * 0.12f));
        const float x = a.getX() + (float) i * bw + gw * 0.5f, y = a.getBottom() - h;
        const auto col = colorAt ((float) i / (float) n, v);
        const float cs = jmin (w * 0.4f, 6.f);
        if (s.glow > 0.01f)
        {
            g.setColour (col.withMultipliedAlpha (0.18f * s.glow));
            g.fillRoundedRectangle (x - s.glow * 4.f, y - s.glow * 4.f, w + s.glow * 8.f, h + s.glow * 4.f, cs + 2.f);
        }
        g.setGradientFill (ColourGradient (col, x, y, col.withMultipliedAlpha (0.35f + 0.65f * (1.f - s.fill)), x, a.getBottom(), false));
        g.fillRoundedRectangle (x, y, w, h, cs);
        if (s.peaks)
        {
            const float py = a.getBottom() - peakCap[(size_t) i] * maxH - 5.f;
            g.setColour (col.brighter (0.4f));
            g.fillRoundedRectangle (x, py, w, 3.f, 1.5f);
        }
    }
}

void Visualizer::drawCircular (Graphics& g, Rectangle<float> a)
{
    const float md = jmin (a.getWidth(), a.getHeight());
    const float r0 = md * 0.28f * (1.f + beatEnv * s.beatReact * 0.12f), amp = md * 0.22f * gain();
    const Point<float> c = a.getCentre();
    constexpr int N = 240;
    Path p;
    for (int i = 0; i <= N; ++i)
    {
        const float t = (float) i / N;
        const float u = t < 0.5f ? t * 2.f : (1.f - t) * 2.f;     // simetris -> tidak ada sambungan kasar
        const float r = r0 + wv (waveMain, u) * amp;
        const float ang = t * kTwoPi - kPi * 0.5f;
        const float x = c.x + std::cos (ang) * r, y = c.y + std::sin (ang) * r;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    p.closeSubPath();

    auto grad = makeGradient ({ c.x - r0, c.y - r0 }, { c.x + r0, c.y + r0 }, jlimit (0.f, 1.f, f.rms * 4.f));
    if (s.fill > 0.01f) { auto fg = grad; fg.multiplyOpacity (s.fill * 0.45f); g.setGradientFill (fg); g.fillPath (p); }
    strokeGlow (g, p, grad, s.lineW * (1.f + beatEnv * s.beatReact * 0.35f));
}

void Visualizer::drawRadialBars (Graphics& g, Rectangle<float> a)
{
    const int n = jlimit (8, 128, s.bars);
    const float md = jmin (a.getWidth(), a.getHeight());
    const float r0 = md * 0.2f * (1.f + beatEnv * s.beatReact * 0.1f), maxLen = md * 0.28f;
    const Point<float> c = a.getCentre();
    const float thick = jmax (1.5f, (kTwoPi * r0 / (float) n) * (1.f - s.gap));

    for (int i = 0; i < n; ++i)
    {
        const float t = ((float) i + 0.5f) / (float) n;
        const float u = t < 0.5f ? t * 2.f : (1.f - t) * 2.f;
        const int bi = jlimit (0, Features::NB - 1, (int) (u * (Features::NB - 1)));
        const float v = jmax (f.bands[(size_t) bi], f.bands[(size_t) jmin (Features::NB - 1, bi + 1)]);
        const float len = jmax (2.f, v * maxLen);
        const float ang = t * kTwoPi - kPi * 0.5f, ca = std::cos (ang), sa = std::sin (ang);
        const auto col = colorAt (u, v);
        if (s.glow > 0.01f)
        {
            g.setColour (col.withMultipliedAlpha (0.2f * s.glow));
            g.drawLine (c.x + ca * r0, c.y + sa * r0, c.x + ca * (r0 + len), c.y + sa * (r0 + len), thick + s.glow * 7.f);
        }
        g.setColour (col);
        g.drawLine (c.x + ca * r0, c.y + sa * r0, c.x + ca * (r0 + len), c.y + sa * (r0 + len), thick);
    }
    g.setColour (colorAt (0.f, f.rms).withMultipliedAlpha (0.8f));
    g.drawEllipse (c.x - r0 + 2.f, c.y - r0 + 2.f, (r0 - 2.f) * 2.f, (r0 - 2.f) * 2.f, jmax (1.f, s.lineW * 0.5f));
}

void Visualizer::drawLissajous (Graphics& g, Rectangle<float> a)
{
    const float md = jmin (a.getWidth(), a.getHeight()), sc = md * 0.45f * gain() * 0.9f;
    const Point<float> c = a.getCentre();
    const int pts = jmin ((int) waveL.size(), 1024);

    g.setColour (colorAt (0.5f, 0.f).withMultipliedAlpha (0.12f));
    g.drawLine (c.x - md * 0.5f, c.y, c.x + md * 0.5f, c.y, 1.f);
    g.drawLine (c.x, c.y - md * 0.5f, c.x, c.y + md * 0.5f, 1.f);

    Path p;
    for (int i = 0; i < pts; ++i)
    {
        const float l = waveL[(size_t) i], r = waveR[(size_t) i];
        const float x = c.x + (l - r) * 0.7071f * sc, y = c.y - (l + r) * 0.7071f * sc;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    auto grad = makeGradient ({ c.x - md * 0.4f, c.y }, { c.x + md * 0.4f, c.y }, jlimit (0.f, 1.f, f.rms * 4.f));
    strokeGlow (g, p, grad, jmax (0.8f, s.lineW * 0.6f));
}

void Visualizer::drawParticles (Graphics& g, Rectangle<float> a)
{
    const Point<float> c = a.getCentre();
    const float md = jmin (a.getWidth(), a.getHeight());

    // inti (orb) yang berdenyut mengikuti bass dan ketukan
    const float rad = md * 0.05f * (1.f + f.bass * 2.f + beatEnv * s.beatReact * 0.8f);
    ColourGradient orb (colorAt (0.f, f.bass).brighter (0.3f), c.x, c.y, colorAt (0.5f, f.bass).withAlpha (0.f), c.x + rad * 3.f, c.y, true);
    g.setGradientFill (orb);
    g.fillEllipse (c.x - rad * 3.f, c.y - rad * 3.f, rad * 6.f, rad * 6.f);

    for (const auto& p : particles)
    {
        const float sz = p.size * (1.f + f.rms * 3.f) * (md / 600.f) * jmax (0.2f, p.life);
        const auto col = colorAt (p.hue, p.life).withMultipliedAlpha (jlimit (0.f, 1.f, p.life * 1.4f));
        if (s.glow > 0.01f)
        {
            g.setColour (col.withMultipliedAlpha (0.15f * s.glow));
            g.fillEllipse (c.x + p.x - sz * 2.f, c.y + p.y - sz * 2.f, sz * 4.f, sz * 4.f);
        }
        g.setColour (col);
        g.fillEllipse (c.x + p.x - sz, c.y + p.y - sz, sz * 2.f, sz * 2.f);
    }
}

void Visualizer::drawWaterfall (Graphics& g, Rectangle<float> a)
{
    const int rows = (int) jmin<size_t> (history.size(), 26);
    if (rows < 2) return;
    const float top = a.getY() + a.getHeight() * 0.25f, bottom = a.getBottom() - a.getHeight() * 0.08f;
    const Colour bgc (getThemes()[(size_t) s.theme].bgTop);

    for (int k = rows - 1; k >= 0; --k)      // dari yang terlama (atas) ke terbaru (bawah)
    {
        const float depth = 1.f - (float) k / (float) rows;   // 0 = lama, 1 = baru
        const float y0 = top + (bottom - top) * depth;
        const float wFac = 0.6f + 0.4f * depth;
        const float W = a.getWidth() * wFac, x0 = a.getCentreX() - W * 0.5f;
        const float hs = a.getHeight() * 0.28f * (0.5f + 0.5f * depth) * (0.6f + 0.4f * gain());

        Path p;
        for (int i = 0; i < 64; ++i)
        {
            const float u = (float) i / 63.f, taper = std::pow (std::sin (kPi * u), 0.6f);
            const float x = x0 + u * W, y = y0 - history[(size_t) k][(size_t) i] * hs * taper;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        Path fp = p;
        fp.lineTo (x0 + W, y0 + 4.f); fp.lineTo (x0, y0 + 4.f); fp.closeSubPath();
        g.setColour (bgc.withAlpha (0.92f * layerAlpha));
        g.fillPath (fp);

        auto grad = makeGradient ({ x0, y0 }, { x0 + W, y0 }, depth);
        grad.multiplyOpacity (0.25f + 0.75f * depth);
        strokeGlow (g, p, grad, jmax (0.8f, s.lineW * (0.5f + 0.5f * depth)));
    }
}

void Visualizer::drawTunnel (Graphics& g, Rectangle<float> a)
{
    const Point<float> c = a.getCentre();
    const float rMax = jmax (a.getWidth(), a.getHeight()) * 0.55f;
    std::vector<const Ring*> order;
    for (auto& r : rings) order.push_back (&r);
    std::sort (order.begin(), order.end(), [] (const Ring* x, const Ring* y) { return x->z > y->z; });   // besar dulu

    for (auto* r : order)
    {
        const float radius = rMax * (r->z * r->z * 0.95f + 0.02f);
        Path p;
        constexpr int N = 120;
        for (int i = 0; i <= N; ++i)
        {
            const float t = (float) i / N;
            const float u = t < 0.5f ? t * 2.f : (1.f - t) * 2.f;
            const float am = r->amp[(size_t) jlimit (0, 31, (int) (u * 31.f))];
            const float rr = radius * (1.f + am * 0.18f * s.sens);
            const float ang = t * kTwoPi - kPi * 0.5f;
            const float x = c.x + std::cos (ang) * rr, y = c.y + std::sin (ang) * rr * (a.getHeight() / jmax (1.f, a.getWidth()) * 0.75f + 0.25f);
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        p.closeSubPath();
        const float alpha = std::sin (jlimit (0.f, 1.f, r->z) * kPi);
        auto grad = makeGradient ({ c.x - radius, c.y }, { c.x + radius, c.y }, r->z);
        grad.multiplyOpacity (jlimit (0.f, 1.f, alpha * 1.1f));
        strokeGlow (g, p, grad, jmax (0.6f, s.lineW * (0.4f + r->z * 2.2f)));
    }
}

void Visualizer::drawSpectrogram (Graphics& g, Rectangle<float> a)
{
    g.setOpacity (layerAlpha);
    g.setImageResamplingQuality (Graphics::mediumResamplingQuality);
    const int oldW = kSpecW - specHead - 1, newW = specHead + 1;
    const float dw1 = a.getWidth() * (float) oldW / kSpecW;
    if (oldW > 0)
        g.drawImage (specImg, (int) a.getX(), (int) a.getY(), (int) dw1, (int) a.getHeight(), specHead + 1, 0, oldW, kSpecH);
    g.drawImage (specImg, (int) (a.getX() + dw1), (int) a.getY(), (int) (a.getWidth() - dw1) + 1, (int) a.getHeight(), 0, 0, newW, kSpecH);
}

// ===========================================================================
//  Paint: transform zoom/shake + vignette + HUD
// ===========================================================================
void Visualizer::paint (Graphics& g)
{
    g.fillAll (Colours::black);
    if (frame.isNull()) return;

    const float w = (float) getWidth(), h = (float) getHeight(), cx = w * 0.5f, cy = h * 0.5f;
    {
        Graphics::ScopedSaveState ss (g);
        const float zs = 1.f + s.zoom * beatEnv * s.beatReact + s.shake * 0.02f;
        const float sx = (rng.nextFloat() - 0.5f) * 2.f * s.shake * beatEnv * 14.f;
        const float sy = (rng.nextFloat() - 0.5f) * 2.f * s.shake * beatEnv * 14.f;
        g.addTransform (AffineTransform::scale (zs, zs, cx, cy).translated (sx, sy));
        g.drawImageAt (frame, 0, 0);
    }

    if (s.vign > 0.01f)
    {
        ColourGradient vg (Colours::transparentBlack, cx, cy, Colours::black.withAlpha (jlimit (0.f, 1.f, s.vign * 0.85f)),
                           cx + 0.5f * std::hypot (w, h), cy, true);
        vg.addColour (0.55, Colours::transparentBlack);
        g.setGradientFill (vg);
        g.fillRect (0.f, 0.f, w, h);
    }

    if (s.hud)
    {
        const auto acc = Colour (getThemes()[(size_t) s.theme].accent);
        const float dot = 6.f + beatEnv * 8.f;
        g.setColour (acc.withAlpha (0.35f + 0.65f * beatEnv));
        g.fillEllipse (18.f - dot * 0.5f, 18.f - dot * 0.5f, dot, dot);

        g.setColour (Colours::white.withAlpha (0.75f));
        g.setFont (13.f);
        const float db = 20.f * std::log10 (f.peak + 1e-6f);
        String bpm = displayBpm > 0.f ? String (juce::roundToInt (displayBpm)) : String ("--");
        g.drawText ("BPM " + bpm + "   |   " + String (jmax (-90.f, db), 1) + " dB", 32, 8, 260, 20, Justification::centredLeft);

        const auto& pr = getPresets();
        const int pi = proc.getCurrentPreset();
        if (pi >= 0 && pi < (int) pr.size())
        {
            g.setColour (Colours::white.withAlpha (0.4f));
            g.setFont (12.f);
            g.drawText (pr[(size_t) pi].name, 14, getHeight() - 24, 260, 18, Justification::centredLeft);
        }
    }
}
