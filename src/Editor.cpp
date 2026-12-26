#include "Editor.h"
#include "BinaryData.h"

namespace kit
{
Fonts& fonts()
{
    static Fonts f = [] { auto t = [](const char* d, int n) { return juce::Typeface::createSystemTypefaceFor(d, (size_t) n); }; return Fonts { t(BinaryData::BarlowCondensedMedium_ttf, BinaryData::BarlowCondensedMedium_ttfSize), t(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize), t(BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize), t(BinaryData::JetBrainsMonoRegular_ttf, BinaryData::JetBrainsMonoRegular_ttfSize) }; }();
    return f;
}
}
static kit::Product product()
{
    kit::Product q; q.name = "Clipper Claw"; q.repo = "ClipperClaw"; q.version = JucePlugin_VersionString; q.about = "A clipper that shows what comes off the top."; q.w = 980; q.h = 582; q.logoSvg = BinaryData::clipperclaw_svg;
    q.choices = { { "View", "view", { "Scope", "Curve", "Loop" }, 0 } };
    q.guide = { "Pink in the displays is what the clipper cuts off. The outline is the signal before clipping.", "Drag a knob up or down. Hold Shift for fine steps. Double click to reset. Arrow keys and mouse wheel also work.", "Drag the pink ceiling line, or the handles on the curve, and the knobs follow.", "Auto listens to what just played and finds the In level for a loudness goal at your ceiling.",
                "The scope runs in time or synced to the host tempo (Sync). Move the slider to Slow for a longer window. Settings switches the view and the colour scheme.", "Clipping is clean by default: sound under the ceiling is not touched at all. Warm is the optional colour.", "Bypass compares with the original. Match levels the bypassed sound, so you compare tone and not volume.", "Click the meters to clear the clip lights. Double click a wood side for the 100 % window size." };
    return q;
}
static const char* kShapeTip = "Smooth (default) is clean and transparent: it rounds the corner using Knee. Hard cuts flat at the ceiling. Warm is the colour option: it bends the whole signal like soft saturation, so it changes the tone.";
static const char* kOsTip = "Oversampling runs the clipper at a higher rate to avoid harsh digital buzz. Higher costs more CPU. Off is the raw, sample exact cut. The delay stays the same, so switching never moves the sound.";

kit::Fmt ClipperBody::fmt(const char* id) { auto* q = p.apvts.getParameter(id); return { [q](float v) { return q->getText(q->convertTo0to1(v), 12); }, {} }; }
kit::Knob* ClipperBody::knob(const char* id, const char* n, const char* tip) { auto* k = own(new kit::Knob(ui, par(id), n, tip, fmt(id))); k->bipolar = juce::String(id) == "out"; kn.add(k); return k; }
kit::Fader* ClipperBody::fader(const char* id, const char* n, const char* tip) { auto* k = own(new kit::Fader(ui, par(id), n, tip, fmt(id))); fd.add(k); return k; }

ClipperBody::ClipperBody(ClipperProcessor& pr) : kit::Shell(product(), pr.presets), p(pr), feed(pr)
{
    p.presets.rescan(); scope = own(new ScopeView(ui, feed)); speed = own(new ScopeSpeed(ui, *scope, feed, false)); speedN = own(new ScopeSpeed(ui, *scope, feed, true)); spec = own(new SpectrumView(ui, feed)); curve = own(new CurveView(ui, feed)); loop = own(new LoopView(ui, feed)); meters = own(new Meters(ui, feed)); chips = own(new Chips(ui, feed)); chips2 = own(new Chips(ui, feed)); big = own(new BigGain(ui, feed));
    const struct { const char *id, *n, *tip; } k[6] = { { "in", "In", "Gain into the clipper. More In pushes more of the signal past the ceiling, so more peaks get cut off and the sound gets louder." }, { "out", "Out", "Output trim after the clipper. Leave at 0 dB to keep the peaks exactly at the ceiling." }, { "ceiling", "Ceiling", "The level where cutting starts. Nothing in the wet signal goes above it, not even between the samples. You can also drag the pink line in the displays." },
        { "knee", "Knee", "0% is a hard cut. Higher values round the corner before the ceiling, which sounds softer and less harsh. Works with the Smooth shape." }, { "dry", "Dry", "Untouched input mixed back in. Dry plus Wet gives parallel clipping, which keeps punch while adding loudness. It can go above the ceiling." }, { "wet", "Wet", "The clipped signal. 100% with Dry at 0% is normal clipping." } };
    for (auto& q : k) { knob(q.id, q.n, q.tip); fader(q.id, q.n, q.tip); }
    shape = own(new kit::Seg(ui, par("shape"), "Shape", { "Hard", "Smooth", "Warm" }, kShapeTip)); os = own(new kit::Seg(ui, par("oversample"), "Oversample", { "Off", "2x", "4x", "8x" }, kOsTip));
    const struct { const char* n; float g; } au[3] = { { "Gentle", 1.5f }, { "Medium", 3 }, { "Loud", 5 } }; for (auto& a : au) { auto* b = own(new kit::Btn(ui, a.n, "Listens to the last seconds and sets In for about +" + juce::String(a.g, a.g == 1.5f ? 1 : 0) + " dB RMS at your current ceiling, knee and shape. Play your sound first.")); b->onClick = [this, g = a.g] { autoDrive(g); }; autos.add(b); }
    byp = own(new kit::Toggle(ui, par("bypass"), "Bypass", "Switches the clipper off so you can hear the original.")); match = own(new kit::Toggle(ui, par("match"), "Match", "When on, the bypassed sound is level matched to the clipped sound, so you judge tone and not volume."));
    scope->setTitle("Scope"); speed->setTitle("Scope speed"); speedN->setTitle("Scope speed"); spec->setTitle("Spectrum of the cut"); curve->setTitle("Transfer curve"); loop->setTitle("Loop"); meters->setTitle("Level meters"); chips->setTitle("Numbers"); big->setTitle("Loudness"); prev.setTitle("Previous preset"); next.setTitle("Next preset"); name.setTitle("Preset list"); zoom.setTitle("Window size");
    onSettings = [this] { startTimerHz(ui.power ? 15 : 40); showView(); repaint(); }; bubbles.toFront(false); onSettings();
}
void ClipperBody::autoDrive(float goal) { float v = 0; if (cc::findDrive(p.engine.scope, p.params(), goal, p.rate, v)) { auto& q = par("in"); q.beginChangeGesture(); q.setValueNotifyingHost(q.convertTo0to1(v)); q.endChangeGesture(); note = {}; } else { note = "Play your sound first"; noteUntil = juce::Time::getMillisecondCounterHiRes() + 2500; repaint(); } }
void ClipperBody::showView()
{
    const int v = setting("view", 0); view = v; panels.clear(); rules.clear(); for (auto* c : parts) c->setVisible(false);
    auto put = [](juce::Component* c, juce::Rectangle<int> r) { c->setBounds(r); c->setVisible(true); }; auto inside = [](juce::Rectangle<int> r, int top = 24) { return r.withTrimmedTop(top).reduced(8, 0).withTrimmedBottom(8); };
    auto area = content(); auto right = area.removeFromRight(234); area.removeFromRight(8);
    // levels, on the right in every view
    panels.push_back({ right, "Levels" }); auto r = inside(right); auto row = r.removeFromBottom(24); put(byp, row.removeFromLeft(byp->fit())); row.removeFromLeft(4); put(match, row.removeFromLeft(match->fit())); r.removeFromBottom(6);
    row = r.removeFromBottom(24); row.removeFromLeft(38); for (int i = 2; i >= 0; --i) { put(autos[i], row.removeFromRight(autos[i]->fit(7))); row.removeFromRight(3); } r.removeFromBottom(5); put(chips, r.removeFromBottom(4 * 25)); r.removeFromBottom(5); put(meters, r);
    auto knobs = [&](juce::Rectangle<int> a, std::initializer_list<int> ix) { int i = 0; const int n = (int) ix.size(); for (int k : ix) { put(kn[k], { a.getX() + (int) ((i + .5f) * a.getWidth() / n) - kit::Knob::W / 2, a.getY(), kit::Knob::W, kit::Knob::H }); ++i; } };
    if (v == 0)
    {
        auto bottom = area.removeFromBottom(116); area.removeFromBottom(6); auto ctl = area.removeFromBottom(98); area.removeFromBottom(6); panels.push_back({ area, "What gets clipped" }); put(speed, { area.getRight() - 8 - speed->width(), area.getY() + 3, speed->width(), 19 }); put(scope, inside(area)); panels.push_back({ ctl, {} }); panels.push_back({ bottom, "What was cut, by frequency" }); put(spec, inside(bottom));
        auto c = ctl.reduced(8, 7); auto sg = c.removeFromRight(juce::jmax(shape->width(), os->width())); put(shape, sg.removeFromTop(kit::Seg::H)); sg.removeFromTop(6); put(os, sg.removeFromTop(kit::Seg::H)); c.removeFromRight(14); const int w = c.getWidth() / 3; for (int k = 0; k < 3; ++k) { auto q = c.removeFromLeft(w); knobs(q, { 2 * k, 2 * k + 1 }); rules.push_back(q.getRight()); }
    }
    else if (v == 1)
    {
        auto a = area.removeFromLeft(330); area.removeFromLeft(8); auto ctl = a.removeFromBottom(238); a.removeFromBottom(6); panels.push_back({ a, "Transfer curve" }); put(curve, inside(a)); panels.push_back({ ctl, {} }); auto c = ctl.reduced(8, 7); knobs(c.removeFromTop(kit::Knob::H), { 0, 1, 2 }); c.removeFromTop(4); knobs(c.removeFromTop(kit::Knob::H), { 3, 4, 5 }); c.removeFromTop(8); auto s = c.removeFromTop(kit::Seg::H); put(shape, s.removeFromLeft(shape->width())); put(os, s.removeFromRight(juce::jmin(os->width(), s.getWidth() - 8)));
        auto res = area.removeFromBottom(134); area.removeFromBottom(6); auto sp = area.removeFromBottom(area.getHeight() / 2 - 14); area.removeFromBottom(6); panels.push_back({ area, "Scope" }); put(speedN, { area.getRight() - 8 - speedN->width(), area.getY() + 3, speedN->width(), 19 }); put(scope, inside(area)); panels.push_back({ sp, "What was cut, by frequency" }); put(spec, inside(sp)); panels.push_back({ res, "Result" }); auto q = inside(res); put(big, q.removeFromLeft(126)); q.removeFromLeft(6); put(chips2, q);
    }
    else
    {
        auto bottom = area.removeFromBottom(156); area.removeFromBottom(6); auto ctl = area.removeFromBottom(104); area.removeFromBottom(6); panels.push_back({ area, "The last two bars, what gets clipped" }); put(loop, inside(area)); panels.push_back({ ctl, {} });
        auto c = ctl.reduced(10, 7); auto sg = c.removeFromRight(juce::jmax(shape->width(), os->width())); put(shape, sg.removeFromTop(kit::Seg::H)); sg.removeFromTop(8); put(os, sg.removeFromTop(kit::Seg::H)); c.removeFromRight(16); auto l = c.removeFromLeft((c.getWidth() - 16) / 2); c.removeFromLeft(16); for (int k = 0; k < 3; ++k) { put(fd[2 * k], l.removeFromTop(30)); put(fd[2 * k + 1], c.removeFromTop(30)); }
        auto lo = bottom.removeFromLeft(190); bottom.removeFromLeft(8); panels.push_back({ lo, "Loudness" }); put(big, inside(lo)); panels.push_back({ bottom, "What was cut, by frequency" }); put(spec, inside(bottom));
    }
}
void ClipperBody::paint(juce::Graphics& g)
{
    kit::Shell::paint(g); const auto& L = ui.L(); for (auto& b : panels) { kit::panelBox(g, b.r.toFloat(), L); if (b.title.isNotEmpty()) { g.setColour(L.ttl); g.setFont(kit::fBold(13, .08f)); g.drawText(b.title.toUpperCase(), b.r.getX() + 9, b.r.getY() + 3, b.r.getWidth(), 19, juce::Justification::centredLeft, false); } }
    g.setColour(L.ln); if (view == 0) for (int i = 0; i < (int) rules.size(); ++i) g.fillRect(rules[(size_t) i] + (i == 2 ? 3 : 0), panels[2].r.getY() + 8, 1, panels[2].r.getHeight() - 16);
    g.setColour(L.cap); g.setFont(kit::fBold(13)); const auto a = autos[0]->getBounds(); g.drawText("AUTO", panels[0].r.getX() + 8, a.getY(), 38, a.getHeight(), juce::Justification::centredLeft, false);
    if (note.isNotEmpty()) { g.setColour(L.clip); g.setFont(kit::fSemi(12)); g.drawText(note, panels[0].r.getRight() - 128, panels[0].r.getY() + 3, 120, 19, juce::Justification::centredRight, false); }
}
void ClipperBody::timerCallback()
{
    feed.tick(); meters->tick(); refreshName(); if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteUntil) { note = {}; repaint(panels[0].r); }
    const bool smooth = feed.par.shape == cc::Smooth; if (kn[3]->isEnabled() != smooth) { kn[3]->setEnabled(smooth); fd[3]->setEnabled(smooth); }
    for (juce::Component* c : { (juce::Component*) scope, (juce::Component*) spec, (juce::Component*) curve, (juce::Component*) loop, (juce::Component*) meters }) if (c->isVisible()) c->repaint();
    static int n = 0; if (++n % 6 == 0) for (juce::Component* c : { (juce::Component*) chips, (juce::Component*) chips2, (juce::Component*) big, (juce::Component*) speed, (juce::Component*) speedN }) if (c->isVisible()) c->repaint();
}
