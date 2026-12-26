// Opens the real window, runs a drum and bass loop through the plugin, saves pictures and checks presets, saving and every button.
// window_test OUTDIR [scale]
#include "Processor.h"
#include "Editor.h"
#include "kit_tour.h"
#include <iostream>

static int fails = 0;
static void check(bool ok, const juce::String& s) { std::cout << (ok ? "ok:   " : "FAIL: ") << s << std::endl; if (! ok) ++fails; }
struct Head : juce::AudioPlayHead { double beat = 0; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(150.); i.setPpqPosition(beat); i.setIsPlaying(true); return i; } };
static float loop(double t)
{
    const double b = std::fmod(t, .4); const double ph = 2 * juce::MathConstants<double>::pi * (46 * b + 170. / 30 * (1 - std::exp(-30 * b))); double y = .9 * (std::tanh(1.5 * std::sin(ph)) * std::exp(-b * 6.5) + .5 * std::sin(13823 * b) * std::exp(-b * 700));
    if (b > .2) { const double q = b - .2; y += .5 * (2 * std::fmod(55 * t, 1) - 1) * std::exp(-4 * q) * juce::jmin(1., q * 90) + .15 * (juce::Random::getSystemRandom().nextFloat() * 2 - 1) * std::exp(-55 * q); }
    const double h = std::fmod(t + .2, .6); for (double f : { 220., 261.63, 329.63 }) y += .09 * (2 * std::fmod(f * t, 1) - 1) * std::exp(-7 * h); return (float) (.8 * y);
}
struct Run : juce::Timer
{
    ClipperProcessor p; Head head; std::unique_ptr<juce::AudioProcessorEditor> ed; juce::File out; float scale = 1; int step = 0; double t = 0;
    explicit Run(const juce::File& o, float s) : out(o), scale(s) { p.setPlayHead(&head); p.setRateAndBufferSizeDetails(48000, 512); p.prepareToPlay(48000, 512); preset("Kick Tamer"); play(4); ed.reset(p.createEditor()); startTimer(60); }
    void preset(const char* n) { for (size_t i = 0; i < p.presets.all().size(); ++i) if (p.presets.all()[i].name == n) p.presets.load((int) i); }
    void play(double secs) { juce::AudioBuffer<float> b(2, 512); juce::MidiBuffer m; for (int k = 0; k < (int) (secs * 48000 / 512); ++k) { for (int i = 0; i < 512; ++i) { const float v = loop(t); b.setSample(0, i, v); b.setSample(1, i, v * .97f); t += 1 / 48000.; } head.beat = t * 2.5; p.processBlock(b, m); } }
    void shot(const juce::String& n) { for (int i = 0; i < 60; ++i) ed->createComponentSnapshot(ed->getLocalBounds(), true, .1f); auto im = ed->createComponentSnapshot(ed->getLocalBounds(), true, scale); juce::PNGImageFormat f; auto file = out.getChildFile(n + ".png"); file.deleteFile(); juce::FileOutputStream s(file); f.writeImageToStream(im, s); }
    juce::Component* find(juce::Component* c, const juce::String& title) { if (c->getTitle() == title && c->isVisible()) return c; for (auto* k : c->getChildren()) if (auto* r = find(k, title)) return r; return nullptr; }
    void click(const char* n) { auto* b = dynamic_cast<juce::Button*>(find(ed.get(), n)); check(b != nullptr, juce::String("button ") + n); if (b && b->onClick) { if (b->getClickingTogglesState()) b->setToggleState(! b->getToggleState(), juce::dontSendNotification); b->onClick(); } }
    void timerCallback() override
    {
        play(.06); auto& body = *dynamic_cast<ClipperBody*>(ed->getChildComponent(0)); const int s = step++;
        if (s < 60) return; if (s == 60) { shot("scope"); kit::writeTour(*ed, body, out.getChildFile("tour")); } if (s == 61) { body.set("view", 1); body.onSettings(); } if (s == 90) { shot("curve"); body.set("view", 2); body.onSettings(); } if (s == 160) { shot("loop"); body.set("view", 0); body.onSettings(); }
        if (s == 162) { body.ui.look = 0; body.onSettings(); } if (s == 164) { shot("look-navy"); body.ui.look = 2; body.onSettings(); } if (s == 166) { shot("look-charcoal"); body.ui.look = 1; body.onSettings(); }
        if (s == 168) click("Guide"); if (s == 170) { shot("guide"); click("Close"); } if (s == 172) click("Settings"); if (s == 174) { shot("settings"); click("Close"); } if (s == 176) click("About & Support"); if (s == 178) { shot("about"); click("Close"); }
        if (s == 180) { click("Medium"); play(4); auto& q = p.engine.scope; check(std::abs(q.rmsOut - q.rmsIn - 3) < .5f, "Auto Medium: " + juce::String(q.rmsOut - q.rmsIn, 2) + " dB RMS"); check(p.presets.modified(), "a changed preset is marked"); check(p.presets.save("Test one") && p.presets.current() == "Test one" && ! p.presets.modified(), "own preset saved"); }
        if (s == 182) { juce::MemoryBlock m; p.getStateInformation(m); ClipperProcessor two; two.setStateInformation(m.getData(), (int) m.getSize()); bool same = true; for (auto& k : ClipperProcessor::keys()) same = same && two.apvts.getParameter(k)->getValue() == p.apvts.getParameter(k)->getValue(); check(same && two.presets.current() == "Test one", "a saved project comes back with the same settings and preset name"); two.setStateInformation("rubbish", 7); }
        if (s == 184) { const auto t = p.presets.text("x"); check(p.presets.importText(t), "export and import"); check(! p.presets.importText("{\"params\":{\"in\":\"abc\"}}") && ! p.presets.importText("nonsense"), "bad preset text is refused"); p.presets.removeCurrent(); for (auto& f : p.presets.dir().findChildFiles(juce::File::findFiles, false, "*.json")) f.deleteFile(); p.presets.rescan(); }
        if (s == 186) { for (int i = 0; i < 14; ++i) { p.presets.load(i); play(.1); check(p.presets.index() == i && ! p.presets.modified(), "preset " + p.presets.current()); } click("More"); }
        if (s == 188) { shot("menu"); body.setSize(980, 582); stopTimer(); ed.reset(); std::cout << (fails ? "FAILED" : "all passed") << std::endl; juce::MessageManager::getInstance()->stopDispatchLoop(); }
    }
};
int main(int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI g; const juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "shots"); out.createDirectory();
    { Run r(out, argc > 2 ? (float) std::atof(argv[2]) : 1.f); juce::MessageManager::getInstance()->runDispatchLoop(); } return fails != 0;
}
