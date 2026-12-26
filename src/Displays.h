// The moving pictures of Clipper Claw, all fed by the real audio (cc::Scope) and the real settings.
#pragma once
#include "Processor.h"
#include <juce_dsp/juce_dsp.h>

struct Feed      // refreshed once per frame, shared by the displays
{
    explicit Feed(ClipperProcessor& pr) : p(pr), s(pr.engine.scope) { cutDb.fill(-120); outDb.fill(-120); for (auto& r : loop) r = {}; }
    ClipperProcessor& p; cc::Scope& s; cc::Params par; cc::Derived d {}; float dt = .033f, in = -90, out = -90, gr = 0, live = -90; double lastT = 0;
    static constexpr int kBins = 1024, kOrder = 12, kN = 1 << kOrder; std::array<float, kN / 2 + 1> cutDb {}, outDb {}; juce::dsp::FFT fft { kOrder }; std::vector<float> buf = std::vector<float>(2 * kN), win = [] { std::vector<float> w((size_t) kN); for (int i = 0; i < kN; ++i) w[(size_t) i] = .5f - .5f * std::cos(juce::MathConstants<float>::twoPi * (float) i / kN); return w; }();
    struct Col { float p1 = 0, p0 = 0, w1 = 0, w0 = 0; }; std::array<Col, kBins> loop; int loopPos = 0; int64_t loopRead = 0; double beats = 8;
    void tick()
    {
        const double t = juce::Time::getMillisecondCounterHiRes(); dt = (float) juce::jlimit(.001, .2, (t - lastT) / 1000); lastT = t; par = p.params(); d = cc::derive(par);
        in = cc::linToDb(s.inPk.exchange(0)); out = cc::linToDb(s.outPk.exchange(0)); gr = cc::linToDb(s.gr.exchange(1)); live = cc::linToDb(s.livePk.load());
        spectrum(s.cutMono, cutDb); spectrum(s.outMono, outDb); follow();
    }
    void spectrum(const std::vector<std::atomic<float>>& ring, std::array<float, kN / 2 + 1>& db)
    {
        const auto e = s.rawPos.load(std::memory_order_acquire); for (int i = 0; i < kN; ++i) { const auto k = e - kN + i; buf[(size_t) i] = k < 0 ? 0 : ring[(size_t) (k % cc::Scope::kFft)].load(std::memory_order_relaxed) * win[(size_t) i]; } std::fill(buf.begin() + kN, buf.end(), 0.f);
        fft.performFrequencyOnlyForwardTransform(buf.data(), true); for (int i = 0; i <= kN / 2; ++i) { const float v = juce::Decibels::gainToDecibels(buf[(size_t) i] * 4.f / kN, -120.f); auto& o = db[(size_t) i]; o = v > o ? v : juce::jmax(v, o - 45 * dt); }
    }
    double beatOf(int64_t bucket) const { const double secs = (double) (bucket - s.ppqAt.load()) * s.bucketSize.load() / p.rate; return s.ppq.load() + secs * s.bpm.load() / 60; }
    void follow()      // the Loop view: the newest sound overwrites its place in the bar
    {
        const auto e = s.written.load(std::memory_order_acquire); if (e < loopRead || e - loopRead > cc::Scope::kFine / 2) loopRead = juce::jmax<int64_t>(0, e - cc::Scope::kFine / 4);
        const double per = s.bucketSize.load() / p.rate * s.bpm.load() / 60; const bool play = s.playing.load(); double b = play ? beatOf(loopRead) : (double) loopRead * per;
        for (; loopRead < e; ++loopRead, b += per)
        {
            const auto& q = s.fine[(size_t) (loopRead % cc::Scope::kFine)]; double m = std::fmod(b, beats); if (m < 0) m += beats; const int k = juce::jlimit(0, kBins - 1, (int) (m / beats * kBins)); auto& c = loop[(size_t) k];
            const float a1 = q.preMax.load(std::memory_order_relaxed), a0 = q.preMin.load(std::memory_order_relaxed), w1 = q.wetMax.load(std::memory_order_relaxed), w0 = q.wetMin.load(std::memory_order_relaxed);
            if (k != loopPos) { c = { a1, a0, w1, w0 }; loopPos = k; } else { c.p1 = juce::jmax(c.p1, a1); c.p0 = juce::jmin(c.p0, a0); c.w1 = juce::jmax(c.w1, w1); c.w0 = juce::jmin(c.w0, w0); }
        }
    }
};

struct Screen : kit::Tipped
{
    Screen(kit::Ui& u, Feed& fd) : ui(u), f(fd) {} kit::Ui& ui; Feed& f;
    juce::RangedAudioParameter& par(const char* id) const { return *f.p.apvts.getParameter(id); }
    void put(const char* id, float v) { auto& p = par(id); p.setValueNotifyingHost(p.convertTo0to1(v)); }
    static void hline(juce::Graphics& g, float x0, float x1, float y) { g.fillRect(x0, std::floor(y), x1 - x0, 1.f); }
    static void dashes(juce::Graphics& g, juce::Line<float> l, float w, float a, float b) { const float d[] = { a, b }; g.drawDashedLine(l, d, 2, w); }
    static void text(juce::Graphics& g, const juce::String& t, float x, float y, float w, juce::Justification j) { g.drawText(t, juce::Rectangle<float>(x, y - 7, w, 14), j, false); }
};

class ScopeView : public Screen
{
public:
    ScopeView(kit::Ui& u, Feed& fd) : Screen(u, fd) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTooltip("Drag up or down to move the ceiling. Pink is the part the clipper cuts off. The outline is the signal before clipping."); }
    static constexpr double MS0 = 12800, MS1 = 200; static constexpr int SL[5] = { 32, 16, 8, 4, 1 };
    double ms() const { return (double) f.p.apvts.state.getProperty("scopeMs", 3200.); } int beats() const { return (int) f.p.apvts.state.getProperty("scopeBeats", 8); } bool sync() const { return (bool) f.p.apvts.state.getProperty("scopeSync", false); }
    void paint(juce::Graphics& g) override
    {
        const auto& L = ui.L(); const float W = (float) getWidth(), H = (float) getHeight(); kit::screenBox(g, getLocalBounds().toFloat(), L); g.reduceClipRegion(getLocalBounds().reduced(1));
        const float pl = 34, pr = W - 6; const int cw = (int) (pr - pl); auto& s = f.s; const double bs = s.bucketSize.load(), sr = f.p.rate, bpm = juce::jmax(20., s.bpm.load());
        const double secs = sync() ? beats() * 60 / bpm : ms() / 1000, span = secs * sr / bs; const bool mip = span / cw > 64; const auto& ring = mip ? s.coarse : s.fine; const int64_t size = (int64_t) ring.size(); const auto wr = s.written.load(std::memory_order_acquire) / (mip ? cc::Scope::kMip : 1);
        const double per = juce::jmin(span / (mip ? cc::Scope::kMip : 1), (double) size * .9) / cw; const auto lastCol = (int64_t) std::floor((double) wr / per);
        cols.resize((size_t) cw); float pk = 0;
        for (int i = 0; i < cw; ++i)
        {
            const auto c = lastCol - cw + i; auto a = (int64_t) std::floor((double) c * per), b = juce::jmax(a + 1, (int64_t) std::floor((double) (c + 1) * per)); Feed::Col v { -9, 9, -9, 9 }; if (a < 0 || b > wr || a < wr - size) { cols[(size_t) i] = {}; continue; }
            for (; a < b; ++a) { const auto& q = ring[(size_t) (a % size)]; v.p1 = juce::jmax(v.p1, q.preMax.load(std::memory_order_relaxed)); v.p0 = juce::jmin(v.p0, q.preMin.load(std::memory_order_relaxed)); v.w1 = juce::jmax(v.w1, q.wetMax.load(std::memory_order_relaxed)); v.w0 = juce::jmin(v.w0, q.wetMin.load(std::memory_order_relaxed)); }
            cols[(size_t) i] = v; pk = juce::jmax(pk, v.p1, -v.p0);
        }
        const float c = f.d.ceiling(); ym += (juce::jmax(1.05f, pk * 1.07f) - ym) * .08f; const float mid = (H - 16) / 2, hh = mid - 4; auto Y = [&](float v) { return mid - v / ym * hh; }; hitHH = hh;
        g.setFont(kit::fMono(10)); float ly = -99; for (float db : { 12.f, 6.f, 3.f, 0.f, -3.f, -6.f, -12.f, -18.f }) { const float a = cc::dbToLin(db); if (a > ym * .98f) continue; g.setColour(juce::Colours::white.withAlpha(db == 0 ? .33f : .1f)); hline(g, pl, pr, Y(a)); hline(g, pl, pr, Y(-a)); if (std::abs(Y(a) - ly) >= 17) { ly = Y(a); g.setColour(L.cap); text(g, (db > 0 ? "+" : "") + juce::String((int) db), 0, ly, pl - 4, juce::Justification::centredRight); } }
        g.setColour(juce::Colours::white.withAlpha(.2f)); hline(g, pl, pr, mid);
        if (sync()) { const double now = s.playing.load() ? f.beatOf(s.written.load()) : (double) s.written.load() * bs / sr * bpm / 60, n = beats(); for (double b = std::ceil(now - n); b < now; ++b) { const float x = pr - (float) ((now - b) / n) * (float) cw; const bool bar = ((int64_t) b % 4 + 4) % 4 == 0; g.setColour(juce::Colours::white.withAlpha(bar ? .33f : .13f)); g.fillRect(x, 0.f, 1.f, H - 14); if (bar && cw / (n / 4) > 60 && x < pr - 60) { g.setColour(L.cap); text(g, "bar " + juce::String((juce::int64) std::floor(b / 4) + 1), x + 3, H - 8, 60, juce::Justification::centredLeft); } } }
        else { g.setColour(L.cap); for (float q : { .1f, .3f, .5f, .7f, .87f }) { const double t = (q - 1) * secs; text(g, std::abs(t) >= 1 ? juce::String(t, 1) + " s" : juce::String(juce::roundToInt(t * 1000)) + " ms", pl + (float) cw * q - 40, H - 8, 80, juce::Justification::centred); } }
        const auto pre = L.pre.withAlpha(.85f), out = L.out.withAlpha(.9f);
        juce::RectangleList<float> rp, rc, rw, glow;
        for (int i = 0; i < cw; ++i)
        {
            const auto& v = cols[(size_t) i]; const float x = pl + (float) i; if (v.p1 == 0 && v.p0 == 0) continue; const float a = Y(v.w1), b = Y(v.w0); rw.addWithoutMerging({ x, a, 1, juce::jmax(1.f, b - a) });
            if (v.p1 > v.w1 + 1e-3f) { rc.addWithoutMerging({ x, Y(v.p1), 1.2f, a - Y(v.p1) }); glow.addWithoutMerging({ x - 1.5f, Y(v.p1) - 2, 4, a - Y(v.p1) + 2 }); } if (v.p0 < v.w0 - 1e-3f) { rc.addWithoutMerging({ x, b, 1.2f, Y(v.p0) - b }); glow.addWithoutMerging({ x - 1.5f, b, 4, Y(v.p0) - b + 2 }); }
            const auto& o = cols[(size_t) juce::jmax(0, i - 1)]; const float y1 = Y(v.p1), y2 = Y(o.p1), z1 = Y(v.p0), z2 = Y(o.p0); rp.addWithoutMerging({ x, juce::jmin(y1, y2) - .6f, 1.2f, std::abs(y1 - y2) + 1.2f }); rp.addWithoutMerging({ x, juce::jmin(z1, z2) - .6f, 1.2f, std::abs(z1 - z2) + 1.2f });
        }
        g.setColour(pre); g.fillRectList(rp); g.setColour(L.clip.withAlpha(.10f)); g.fillRectList(glow); g.setColour(L.clip); g.fillRectList(rc); g.setColour(out); g.fillRectList(rw);
        g.setColour(L.clip); dashes(g, { pl, Y(c), pr, Y(c) }, 1.4f, 5, 4); dashes(g, { pl, Y(-c), pr, Y(-c) }, 1.4f, 5, 4);
        const auto t = "Ceiling " + juce::String(f.par.ceilDb, 1) + " dB"; const float ty = juce::jmax(11.f, Y(c) - 9); g.setColour(L.dsp.withAlpha(.85f)); g.fillRect(pl + 4, ty - 7, 104.f, 14.f); g.setColour(L.clip); text(g, t, pl + 8, ty, 110, juce::Justification::centredLeft);
        g.setColour(L.acc); g.fillRect(pr - 1.2f, 0.f, 1.2f, H - 16); text(g, "now", pr - 40, H - 8, 36, juce::Justification::centredRight);
        if (pk < 1e-5f) { g.setColour(L.ttl); g.setFont(kit::fSemi(15)); g.drawText("Play something: the peaks that get cut off show up in pink", getLocalBounds().translated(0, -26), juce::Justification::centred, false); }
    }
    void mouseDown(const juce::MouseEvent& e) override { par("ceiling").beginChangeGesture(); mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override { const float H = (float) getHeight(), v = std::abs(((H - 16) / 2 - e.position.y) / juce::jmax(1.f, hitHH) * ym); put("ceiling", cc::linToDb(juce::jmax(v, 1e-4f))); }
    void mouseUp(const juce::MouseEvent&) override { par("ceiling").endChangeGesture(); }
private:
    std::vector<Feed::Col> cols; float ym = 1.05f, hitHH = 1;
};

/** Sync button, slow to fast slider and read-out of the scope. */
class ScopeSpeed : public kit::Tipped
{
public:
    ScopeSpeed(kit::Ui& u, ScopeView& v, Feed& fd, bool narrowOne) : ui(u), view(v), f(fd), narrow(narrowOne), sync(u, "Sync", "Sync ties the window length to the host tempo (beats and bars) and draws the beat grid. Off shows a window in time.")
    { addAndMakeVisible(sync); sync.onClick = [this] { f.p.apvts.state.setProperty("scopeSync", ! view.sync(), nullptr); repaint(); }; setTooltip("Scope speed. Left is slow (a long window), right is fast (a short window)."); }
    int width() const { return narrow ? 200 : 290; }
    void resized() override { sync.setBounds(0, 0, 40, getHeight()); }
    juce::Rectangle<float> track() const { return { narrow ? 48.f : 80.f, getHeight() * .5f - 2.5f, narrow ? 80.f : 100.f, 5 }; }
    float pos() const { if (view.sync()) { for (int i = 0; i < 5; ++i) if (ScopeView::SL[i] == view.beats()) return (float) i / 4; return .5f; } return (float) (std::log(view.ms() / ScopeView::MS0) / std::log(ScopeView::MS1 / ScopeView::MS0)); }
    void paint(juce::Graphics& g) override
    {
        const auto& L = ui.L(); sync.setToggleState(view.sync(), juce::dontSendNotification); const auto t = track(); g.setColour(L.cap); g.setFont(kit::fBold(12)); if (! narrow) { g.drawText("SLOW", 44, 0, 32, getHeight(), juce::Justification::centredRight, false); g.drawText("FAST", 184, 0, 34, getHeight(), juce::Justification::centredLeft, false); }
        g.setColour(L.dsp); g.fillRoundedRectangle(t, 2.5f); g.setColour(L.ln); g.drawRoundedRectangle(t, 2.5f, 1); const float x = t.getX() + t.getWidth() * pos(); g.setColour(L.acc); g.fillRoundedRectangle(t.withRight(x), 2.5f); g.fillEllipse(x - 6, t.getCentreY() - 6, 12, 12);
        juce::String s; if (view.sync()) { const int b = view.beats(); s = b == 1 ? "1 beat" : juce::String(b / 4) + (b == 4 ? " bar" : " bars"); } else { const double m = view.ms(); s = m >= 1000 ? juce::String(m / 1000, 1).replace(".0", "") + " s" : juce::String(juce::roundToInt(m)) + " ms"; }
        g.setColour(L.val); g.setFont(kit::fMono(11)); g.drawText(s, getWidth() - 64, 0, 62, getHeight(), juce::Justification::centredRight, false);
    }
    void mouseDown(const juce::MouseEvent& e) override { mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override { set(juce::jlimit(0.f, 1.f, (e.position.x - track().getX()) / track().getWidth())); }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (w.deltaY != 0) set(juce::jlimit(0.f, 1.f, pos() + (w.deltaY > 0 ? 1.f : -1.f) * (view.sync() ? .25f : .04f))); }
private:
    void set(float v) { if (view.sync()) f.p.apvts.state.setProperty("scopeBeats", ScopeView::SL[juce::roundToInt(v * 4)], nullptr); else { double m = ScopeView::MS0 * std::pow(ScopeView::MS1 / ScopeView::MS0, v); m = m > 3000 ? std::round(m / 100) * 100 : std::round(m / 10) * 10; f.p.apvts.state.setProperty("scopeMs", m, nullptr); } repaint(); }
    kit::Ui& ui; ScopeView& view; Feed& f; bool narrow; kit::Btn sync;
};

class SpectrumView : public Screen
{
public:
    SpectrumView(kit::Ui& u, Feed& fd) : Screen(u, fd) { setTooltip("Pink shows which frequencies the clipper cut off. The outline is the output. A big pink area in the lows means a kick is being flattened."); }
    void paint(juce::Graphics& g) override
    {
        const auto& L = ui.L(); const float W = (float) getWidth(), H = (float) getHeight(), pl = 32, pr = W - 8, pt = 6, pb = H - 16, cw = pr - pl; kit::screenBox(g, getLocalBounds().toFloat(), L);
        auto Y = [&](float d) { return pb - (juce::jlimit(-96.f, 0.f, d) + 96) / 96 * (pb - pt); }; auto X = [&](float q) { return pl + std::log(q / 20) / std::log(1000.f) * cw; }; g.setFont(kit::fMono(10)); const int st = pb - pt < 70 ? 48 : 24;
        for (int d = 0; d >= -96; d -= 24) { g.setColour(juce::Colours::white.withAlpha(.1f)); hline(g, pl, pr, Y((float) d)); if (d % st == 0) { g.setColour(L.cap); text(g, juce::String(d), 0, Y((float) d), pl - 4, juce::Justification::centredRight); } }
        for (float q : { 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f }) { const float x = X(q); g.setColour(juce::Colours::white.withAlpha(.1f)); g.fillRect(std::floor(x), pt, 1.f, pb - pt); g.setColour(L.cap); text(g, q >= 1000 ? juce::String((int) (q / 1000)) + "k" : juce::String((int) q), juce::jmin(x - 20, W - 26), H - 8, q >= 20000 ? 24.f : 40.f, q >= 20000 ? juce::Justification::centredRight : juce::Justification::centred); }
        auto curve = [&](const auto& a, juce::Colour c, float fill) { juce::Path p; for (int i = 0; i <= (int) cw; ++i) { const float y = Y(at(a, 20 * std::pow(1000.f, (float) i / cw), 20 * std::pow(1000.f, (float) (i + 1) / cw))); i ? p.lineTo(pl + (float) i, y) : p.startNewSubPath(pl, y); } g.setColour(c); g.strokePath(p, juce::PathStrokeType(1.4f)); p.lineTo(pr, pb); p.lineTo(pl, pb); p.closeSubPath(); g.setColour(c.withAlpha(fill)); g.fillPath(p); };
        curve(f.outDb, L.out, .18f); curve(f.cutDb, L.rem, .42f); g.setColour(L.dsp.withAlpha(.8f)); g.fillRect(pl + 3, pt + 1, 108.f, 13.f); g.setColour(L.out); text(g, "Output", pl + 6, pt + 7, 50, juce::Justification::centredLeft); g.setColour(L.rem); text(g, "Cut off", pl + 60, pt + 7, 60, juce::Justification::centredLeft);
    }
private:
    float at(const std::array<float, Feed::kN / 2 + 1>& a, float f0, float f1) const
    {
        const double df = f.p.rate / Feed::kN, b0 = f0 / df, b1 = f1 / df; const int top = Feed::kN / 2; if (b0 >= top) return -120; if (b1 - b0 < 1) { const double c = (b0 + b1) / 2; const int i = juce::jmin(top - 1, (int) c); const float q = (float) (c - i); return a[(size_t) i] + (a[(size_t) i + 1] - a[(size_t) i]) * q; }
        float m = -120; for (int i = (int) b0; i <= juce::jmin(top, (int) std::ceil(b1)); ++i) m = juce::jmax(m, a[(size_t) i]); return m;
    }
};

class CurveView : public Screen
{
public:
    CurveView(kit::Ui& u, Feed& fd) : Screen(u, fd) { setTooltip("Input level across, output level up. The pink area is what the clipper takes away. Drag the pink handle for Ceiling and the yellow one for In and Knee."); }
    static constexpr float LO = -36, HI = 6;
    void resized() override { r = { 36, 10, (float) getWidth() - 50, (float) getHeight() - 36 }; }
    float X(float d) const { return r.getX() + (d - LO) / (HI - LO) * r.getWidth(); } float Y(float d) const { return r.getBottom() - (juce::jlimit(LO, HI, d) - LO) / (HI - LO) * r.getHeight(); }
    juce::Point<float> h1() const { return { X(HI), Y(f.par.ceilDb) }; } float tDb() const { return cc::linToDb(f.par.shape == cc::Smooth ? juce::jmax(1e-5f, f.d.T) : f.d.ceiling()); } juce::Point<float> h2() const { return { juce::jlimit(r.getX(), r.getRight(), X(tDb() - f.par.inDb)), Y(tDb()) }; }
    void paint(juce::Graphics& g) override
    {
        const auto& L = ui.L(); kit::screenBox(g, getLocalBounds().toFloat(), L); g.setFont(kit::fMono(10));
        for (int d = (int) LO; d <= (int) HI; d += 6) { g.setColour(juce::Colours::white.withAlpha(.1f)); g.fillRect(std::floor(X((float) d)), r.getY(), 1.f, r.getHeight()); hline(g, r.getX(), r.getRight(), Y((float) d)); g.setColour(L.cap); text(g, juce::String(d), 0, Y((float) d), r.getX() - 4, juce::Justification::centredRight); text(g, juce::String(d), X((float) d) - 16, r.getBottom() + 9, 32, juce::Justification::centred); }
        g.setColour(L.cap); text(g, "in dB", r.getRight() - 80, r.getBottom() + 20, 80, juce::Justification::centredRight); { juce::Graphics::ScopedSaveState ss(g); g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, 8, r.getY() + 24)); g.drawText("out dB", juce::Rectangle<float>(-20, r.getY() + 17, 50, 14), juce::Justification::centredLeft, false); }
        g.setColour(juce::Colours::white.withAlpha(.33f)); dashes(g, { X(LO), Y(LO), X(HI), Y(HI) }, 1, 4, 4); juce::Path p, a; auto curve = [&](float x) { return cc::linToDb(cc::clipStatic(cc::dbToLin(x) * f.d.g, f.d.T, f.d.w)); };
        for (float x = LO; x <= HI + .01f; x += .25f) { const float y = Y(curve(x)); if (x == LO) { p.startNewSubPath(X(x), y); } else p.lineTo(X(x), y); } a = p; a.lineTo(X(HI), Y(HI)); for (float x = HI; x >= LO; x -= 1) a.lineTo(X(x), Y(x)); a.closeSubPath();
        g.setColour(L.clip.withAlpha(.28f)); g.fillPath(a); g.setColour(L.out); g.strokePath(p, juce::PathStrokeType(2.6f)); g.setColour(L.clip); dashes(g, { r.getX(), Y(f.par.ceilDb), r.getRight(), Y(f.par.ceilDb) }, 1.4f, 5, 4);
        if (f.live > LO) { const float x = X(juce::jmin(HI, f.live)), y = Y(curve(f.live)); g.setColour(L.acc.brighter(.3f)); dashes(g, { x, r.getBottom(), x, y }, 1, 2, 3); dashes(g, { x, y, r.getX(), y }, 1, 2, 3); g.fillEllipse(x - 5, y - 5, 10, 10); }
        for (int k = 0; k < 2; ++k) { const auto h = k ? h2() : h1(); g.setColour(k ? L.val : L.clip); g.fillEllipse(h.x - 6.5f, h.y - 6.5f, 13, 13); g.setColour(juce::Colours::black); g.drawEllipse(h.x - 6.5f, h.y - 6.5f, 13, 13, 1.5f); }
    }
    void mouseMove(const juce::MouseEvent& e) override { setMouseCursor(juce::jmin(e.position.getDistanceFrom(h1()), e.position.getDistanceFrom(h2())) < 16 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor); }
    void mouseDown(const juce::MouseEvent& e) override { const float a = e.position.getDistanceFrom(h1()), b = e.position.getDistanceFrom(h2()); drag = b < 16 && b < a ? 2 : 1; for (auto* i : { "ceiling", "in", "knee" }) par(i).beginChangeGesture(); if (drag == 1) mouseDrag(e); }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        const float x = LO + (e.position.x - r.getX()) / r.getWidth() * (HI - LO), y = juce::jlimit(LO, HI, LO + (r.getBottom() - e.position.y) / r.getHeight() * (HI - LO)); if (drag == 1) { put("ceiling", y); return; }
        const float c = cc::dbToLin(f.par.ceilDb); float T = c; if (f.par.shape == cc::Smooth) { T = juce::jlimit(1e-4f, c, cc::dbToLin(y)); put("knee", (1 - T / c) * 100); } put("in", cc::linToDb(T) - x);
    }
    void mouseUp(const juce::MouseEvent&) override { for (auto* i : { "ceiling", "in", "knee" }) par(i).endChangeGesture(); drag = 0; }
private:
    juce::Rectangle<float> r; int drag = 0;
};

class LoopView : public Screen
{
public:
    LoopView(kit::Ui& u, Feed& fd) : Screen(u, fd) { setTooltip("The last two bars at a glance, in time with your song. Pink marks where peaks are cut off. The strip underneath shows how deep each cut is. The line is the playhead."); }
    void paint(juce::Graphics& g) override
    {
        const auto& L = ui.L(); const float W = (float) getWidth(), H = (float) getHeight(), x0 = 34, cw = W - x0 - 6, sh = 16, ph = H - sh - 26; kit::screenBox(g, getLocalBounds().toFloat(), L); g.setFont(kit::fMono(10)); const auto& c = f.loop;
        float pk = 1.05f; for (auto& v : c) pk = juce::jmax(pk, v.p1, -v.p0); ym += (pk * 1.05f - ym) * .1f; auto Y = [&](float v) { return ph / 2 + 4 - v / ym * (ph / 2 - 4); };
        for (float db : { 6.f, 0.f, -6.f, -12.f }) { const float a = cc::dbToLin(db); if (a > ym) continue; g.setColour(juce::Colours::white.withAlpha(db == 0 ? .27f : .1f)); hline(g, x0, x0 + cw, Y(a)); hline(g, x0, x0 + cw, Y(-a)); g.setColour(L.cap); text(g, (db > 0 ? "+" : "") + juce::String((int) db), 0, Y(a), x0 - 4, juce::Justification::centredRight); }
        for (int b = 0; b < 8; ++b) { const float x = x0 + (float) b / 8 * cw; g.setColour(juce::Colours::white.withAlpha(b % 4 == 0 ? .3f : .09f)); g.fillRect(x, 2.f, 1.f, ph + 4); g.setColour(L.cap); text(g, juce::String(b / 4 + 1) + "." + juce::String(b % 4 + 1), x + 3, H - 8, 40, juce::Justification::centredLeft); }
        const int n = (int) cw; juce::RectangleList<float> rw, rc, rp; const float sy = ph + 6; g.setColour(juce::Colours::black); g.fillRect(x0, sy, cw, sh);
        for (int i = 0; i < n; ++i)
        {
            Feed::Col v; for (int k = i * Feed::kBins / n; k < juce::jmax(i * Feed::kBins / n + 1, (i + 1) * Feed::kBins / n); ++k) { const auto& q = c[(size_t) k]; v.p1 = juce::jmax(v.p1, q.p1); v.p0 = juce::jmin(v.p0, q.p0); v.w1 = juce::jmax(v.w1, q.w1); v.w0 = juce::jmin(v.w0, q.w0); }
            const float x = x0 + (float) i, a = Y(v.w1), b = Y(v.w0); rw.addWithoutMerging({ x, a, 1, juce::jmax(1.f, b - a) }); if (v.p1 > v.w1 + 1e-3f) rc.addWithoutMerging({ x, Y(v.p1), 1.2f, a - Y(v.p1) }); if (v.p0 < v.w0 - 1e-3f) rc.addWithoutMerging({ x, b, 1.2f, Y(v.p0) - b }); rp.addWithoutMerging({ x, Y(v.p1) - .5f, 1, 1.2f }); rp.addWithoutMerging({ x, Y(v.p0) - .5f, 1, 1.2f });
            const float pm = juce::jmax(v.p1, -v.p0), wm = juce::jmax(v.w1, -v.w0), cut = wm > 1e-5f ? juce::jlimit(0.f, 1.f, cc::linToDb(pm / wm) / 9) : 0; if (cut > .01f && pm > f.d.ceiling()) { g.setColour(L.clip.withAlpha(.2f + .8f * cut)); g.fillRect(x, sy, 1.f, sh); }
        }
        g.setColour(L.pre.withAlpha(.8f)); g.fillRectList(rp); g.setColour(L.clip); g.fillRectList(rc); g.setColour(L.out.withAlpha(.9f)); g.fillRectList(rw); const float ce = f.d.ceiling(); g.setColour(L.clip); dashes(g, { x0, Y(ce), x0 + cw, Y(ce) }, 1.2f, 5, 4); dashes(g, { x0, Y(-ce), x0 + cw, Y(-ce) }, 1.2f, 5, 4);
        g.setColour(L.cap); text(g, "cut depth, bright = 9 dB or more", x0 + 4, sy + sh / 2, 260, juce::Justification::centredLeft); g.setColour(L.acc.brighter(.2f)); g.fillRect(x0 + (float) f.loopPos / Feed::kBins * cw, 0.f, 1.6f, H - 12);
    }
private:
    float ym = 1.1f;
};

class Meters : public Screen
{
public:
    Meters(kit::Ui& u, Feed& fd) : Screen(u, fd) { setTooltip("Input, output and gain reduction. Blue is safe, purple is a warning, pink is 0 dB or above. Click to clear the clip lights and peak holds."); }
    void mouseDown(const juce::MouseEvent&) override { latch[0] = latch[1] = false; hold[0] = hold[1] = -90; hold[2] = 0; repaint(); }
    void tick() { const float v[3] = { f.in, f.out, f.gr }; const double t = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 3; ++i) { disp[i] = v[i] > disp[i] ? v[i] : juce::jmax(v[i], disp[i] - (i == 2 ? 24 : 34) * f.dt); if (disp[i] >= hold[i]) { hold[i] = disp[i]; ht[i] = t; } else if (t - ht[i] > 1500) hold[i] = juce::jmax(disp[i], hold[i] - 20 * f.dt); if (i < 2 && v[i] >= 0.02f) latch[i] = true; } }
    void paint(juce::Graphics& g) override
    {
        const auto& L = ui.L(); const float H = (float) getHeight(), top = 28, bot = H - 22, bw = 26; kit::screenBox(g, getLocalBounds().toFloat(), L); const juce::Colour blu(0xff6CC9F5), pur(0xffA43DFF), pnk(0xffFF1383);
        auto Y = [&](float d) { return bot - (juce::jlimit(-48.f, 3.f, d) + 48) / 51 * (bot - top); }; auto GY = [&](float d) { return top + juce::jlimit(0.f, 24.f, d) / 24 * (bot - top); }; const char* nm[3] = { "IN", "OUT", "GR" }; const float bx[3] = { 10, 78, 150 };
        for (int i = 0; i < 3; ++i)
        {
            const float x = bx[i]; g.setColour(L.cap); g.setFont(kit::fBold(12)); g.drawText(nm[i], juce::Rectangle<float>(x - 10, 2, bw + 20, 15), juce::Justification::centred, false); g.setFont(kit::fMono(10));
            if (i < 2)
            {
                const struct { float a, b; juce::Colour c; } z[3] = { { -48, -12, blu }, { -12, 0, pur }, { 0, 3, pnk } }; for (auto& q : z) { g.setColour(q.c.withAlpha(.16f)); g.fillRect(x, Y(q.b), bw, Y(q.a) - Y(q.b)); const float m = juce::jmin(q.b, disp[i]); if (m > q.a) { g.setColour(q.c); g.fillRect(x, Y(m), bw, Y(q.a) - Y(m)); } }
                g.setColour(latch[i] ? pnk : juce::Colours::white.withAlpha(.13f)); g.fillRect(x, top - 8, bw, 5.f); if (hold[i] > -48) { g.setColour(juce::Colours::white); g.fillRect(x, Y(hold[i]) - 1, bw, 2.f); } g.setColour(hold[i] >= .02f ? pnk : hold[i] >= -12 ? pur.brighter(.4f) : blu); text(g, hold[i] > -80 ? juce::String(hold[i], 1) : "-inf", x - 12, bot + 11, bw + 24, juce::Justification::centred);
            }
            else { g.setColour(pnk.withAlpha(.16f)); g.fillRect(x, top, bw, bot - top); g.setColour(pnk); g.fillRect(x, top, bw, GY(disp[2]) - top); if (hold[2] > .05f) { g.setColour(juce::Colours::white); g.fillRect(x, GY(hold[2]) - 1, bw, 2.f); } g.setColour(pnk); text(g, hold[2] > .05f ? "-" + juce::String(hold[2], 1) : "0.0", x - 12, bot + 11, bw + 24, juce::Justification::centred); }
        }
        for (int d : { 0, -3, -6, -12, -18, -24, -36, -48 }) { const float y = Y((float) d); g.setColour(L.cap); text(g, juce::String(d), 42, y, 30, juce::Justification::centred); g.setColour(juce::Colours::white.withAlpha(.2f)); hline(g, 37, 42, y); hline(g, 72, 77, y); }
        g.setColour(L.cap); for (int d : { 0, 3, 6, 12, 18, 24 }) text(g, d ? "-" + juce::String(d) : "0", 180, GY((float) d), 30, juce::Justification::centredLeft);
    }
private:
    float disp[3] = { -90, -90, 0 }, hold[3] = { -90, -90, 0 }; double ht[3] = {}; bool latch[2] = {};
};

/** Clipped, Peak cut, RMS change, Crest. */
class Chips : public kit::Tipped
{
public:
    Chips(kit::Ui& u, Feed& fd) : ui(u), f(fd) {}
    juce::String getTooltip() override { static const char* t[4] = { "Share of the last seconds where the signal went past the ceiling and got cut.", "The biggest difference between the peaks before and after, in dB.", "Average loudness change over the last seconds (RMS, not LUFS). Plus means louder.", "Peak minus RMS, input then output. A lower crest means more punch is traded for loudness." }; return t[juce::jlimit(0, 3, getMouseXYRelative().y * 4 / juce::jmax(1, getHeight()))]; }
    void paint(juce::Graphics& g) override
    {
        const auto& L = ui.L(); auto& s = f.s; const bool any = s.rmsIn > -110; const float gain = s.rmsOut - s.rmsIn; const char* n[4] = { "CLIPPED", "PEAK CUT", "RMS CHANGE", "CREST" }; const juce::String v[4] = { any ? juce::String(s.clipPct.load(), 1) + " %" : "-", any ? juce::String(s.cutDb.load(), 1) + " dB" : "-", any ? (gain >= 0 ? "+" : "") + juce::String(gain, 1) + " dB" : "-", any ? juce::String(s.pkIn - s.rmsIn, 1) + " > " + juce::String(s.pkOut - s.rmsOut, 1) : "-" };
        const float h = (float) getHeight() / 4; for (int i = 0; i < 4; ++i) { const juce::Rectangle<float> r(0, h * (float) i, (float) getWidth(), h - 3); kit::screenBox(g, r, L); g.setColour(L.cap); g.setFont(kit::fBold(12)); g.drawText(n[i], r.reduced(8, 0), juce::Justification::centredLeft, false); g.setColour(L.val); g.setFont(kit::fMono(12)); g.drawText(v[i], r.reduced(8, 0), juce::Justification::centredRight, false); }
    }
private:
    kit::Ui& ui; Feed& f;
};
class BigGain : public kit::Tipped
{
public:
    BigGain(kit::Ui& u, Feed& fd) : ui(u), f(fd) { setTooltip("How much louder the last seconds are on average after clipping, measured as RMS. The second number is the highest output peak."); }
    void paint(juce::Graphics& g) override
    {
        const auto& L = ui.L(); auto& s = f.s; const bool any = s.rmsIn > -110; const float v = s.rmsOut - s.rmsIn; auto r = getLocalBounds().withSizeKeepingCentre(getWidth(), 92); g.setColour(L.val); g.setFont(kit::fMono(26)); g.drawText(any ? (v >= 0 ? "+" : "") + juce::String(v, 1) + " dB" : "-", r.removeFromTop(36), juce::Justification::centred, false);
        g.setColour(L.cap); g.setFont(kit::fBold(12)); g.drawText("RMS CHANGE", r.removeFromTop(16), juce::Justification::centred, false); g.setColour(L.val); g.setFont(kit::fMono(15)); g.drawText(any ? juce::String(s.pkOut.load(), 1) + " dBFS" : "-", r.removeFromTop(24), juce::Justification::centred, false); g.setColour(L.cap); g.setFont(kit::fBold(12)); g.drawText("OUTPUT PEAK", r.removeFromTop(16), juce::Justification::centred, false);
    }
private:
    kit::Ui& ui; Feed& f;
};
