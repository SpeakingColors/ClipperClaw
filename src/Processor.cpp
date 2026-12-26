#include "Processor.h"
#include "Editor.h"
using juce::String;

static String db1(float v, int) { return (v >= 0 ? "+" : "") + String(v, 1) + " dB"; }
static String pct(float v, int) { return String(juce::roundToInt(v)) + "%"; }
juce::AudioProcessorValueTreeState::ParameterLayout ClipperProcessor::layout()
{
    using F = juce::AudioParameterFloat; using C = juce::AudioParameterChoice; using B = juce::AudioParameterBool; juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto f = [&](const char* id, const char* n, float a, float b, float s, float d, String (*t)(float, int)) { l.add(std::make_unique<F>(juce::ParameterID { id, 1 }, n, juce::NormalisableRange<float>(a, b, s), d, juce::AudioParameterFloatAttributes().withStringFromValueFunction(t))); };
    f("in", "In", 0, 24, .1f, 0, db1); f("out", "Out", -12, 6, .1f, 0, db1); f("ceiling", "Ceiling", -12, 0, .1f, 0, db1); f("knee", "Knee", 0, 100, 1, 15, pct); f("dry", "Dry", 0, 100, 1, 0, pct); f("wet", "Wet", 0, 100, 1, 100, pct);
    l.add(std::make_unique<C>(juce::ParameterID { "shape", 1 }, "Shape", juce::StringArray { "Hard", "Smooth", "Warm" }, 1));
    l.add(std::make_unique<C>(juce::ParameterID { "oversample", 1 }, "Oversample", juce::StringArray { "Off", "2x", "4x", "8x" }, 2));
    l.add(std::make_unique<B>(juce::ParameterID { "bypass", 1 }, "Bypass", false)); l.add(std::make_unique<B>(juce::ParameterID { "match", 1 }, "Match", false));
    return l;
}
const juce::StringArray& ClipperProcessor::keys() { static const juce::StringArray k { "in", "out", "ceiling", "knee", "shape", "oversample", "dry", "wet" }; return k; }
static std::vector<kit::Presets::P> factory()
{
    auto p = [](const char* n, float in, float ceil, float knee, float shape, float dry = 0, float wet = 100, float out = 0) { kit::Presets::P x; x.name = n; x.v = { { "in", in }, { "out", out }, { "ceiling", ceil }, { "knee", knee }, { "shape", shape }, { "oversample", 2 }, { "dry", dry }, { "wet", wet } }; return x; };
    return { p("Init", 0, 0, 15, 1), p("Kick Tamer", 6, -2, 15, 1), p("Clean Peaks", 3, -1, 30, 1), p("Gentle Glue", 2, -.5f, 70, 1), p("Hardstyle Loud", 9, -.3f, 25, 1), p("Warm Push", 5, -1.5f, 50, 2), p("Parallel Crunch", 12, -3, 0, 0, 50, 50),
             p("Drum Bus Snap", 5, -1, 10, 1), p("Snare Flat Top", 8, -3, 0, 0), p("Lead Stab Tamer", 4, -2.5f, 45, 1), p("Trance Master, light", 2, -.3f, 40, 1), p("Hardcore Master, hot", 7, -.2f, 20, 1), p("Bass Warmth", 6, -3, 50, 2, 30, 70), p("Rave Brick", 14, -.3f, 5, 0) };
}
ClipperProcessor::ClipperProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "ClipperClaw", layout()), presets(apvts, "Clipper Claw", keys(), factory())
{
    auto r = [this](const char* id) { return apvts.getRawParameterValue(id); }; pIn = r("in"); pOut = r("out"); pCeil = r("ceiling"); pKnee = r("knee"); pDry = r("dry"); pWet = r("wet"); pShape = r("shape"); pOs = r("oversample"); pByp = r("bypass"); pMatch = r("match");
    setLatencySamples(cc::Engine::kLatency);
}
cc::Params ClipperProcessor::params() const
{
    cc::Params p; p.inDb = *pIn; p.outDb = *pOut; p.ceilDb = *pCeil; p.knee = *pKnee; p.dry = *pDry; p.wet = *pWet; p.shape = juce::roundToInt(pShape->load()); p.os = juce::roundToInt(pOs->load()); p.bypass = *pByp > .5f; p.match = *pMatch > .5f; return p;
}
void ClipperProcessor::prepareToPlay(double sr, int) { rate = sr > 0 ? sr : 48000; engine.setParams(params()); engine.prepare(rate); setLatencySamples(cc::Engine::kLatency); }
void ClipperProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run(b, false); }
void ClipperProcessor::processBlockBypassed(juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run(b, true); }
void ClipperProcessor::run(juce::AudioBuffer<float>& b, bool byp)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (n == 0 || b.getNumChannels() == 0) return;
    auto p = params(); if (byp) { p.bypass = true; p.match = false; } engine.setParams(p);
    double bpm = 120, ppq = 0; bool playing = false; if (auto* h = getPlayHead()) if (auto pos = h->getPosition()) { bpm = pos->getBpm().orFallback(120); ppq = pos->getPpqPosition().orFallback(0); playing = pos->getIsPlaying(); }
    engine.setTransport(bpm, ppq, playing);
    for (int c = getTotalNumInputChannels(); c < b.getNumChannels(); ++c) b.clear(c, 0, n);
    for (int c = 0; c < b.getNumChannels(); ++c) { auto* x = b.getWritePointer(c); for (int i = 0; i < n; ++i) if (! std::isfinite(x[i])) x[i] = 0; }
    engine.process(b.getWritePointer(0), b.getWritePointer(b.getNumChannels() > 1 ? 1 : 0), n);
}
void ClipperProcessor::getStateInformation(juce::MemoryBlock& m) { if (auto x = apvts.copyState().createXml()) copyXmlToBinary(*x, m); }
void ClipperProcessor::setStateInformation(const void* d, int n) { if (auto x = getXmlFromBinary(d, n)) if (x->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*x)); }
juce::AudioProcessorEditor* ClipperProcessor::createEditor() { return new ClipperEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ClipperProcessor(); }
