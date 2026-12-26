#pragma once
#include "Displays.h"
#include "kit/Shell.h"

class ClipperBody : public kit::Shell, private juce::Timer
{
public:
    explicit ClipperBody(ClipperProcessor&); ~ClipperBody() override { stopTimer(); }
    void paint(juce::Graphics&) override;
private:
    void timerCallback() override; void showView(); void autoDrive(float goal);
    struct PanelBox { juce::Rectangle<int> r; juce::String title; };
    kit::Knob* knob(const char* id, const char* name, const char* tip); kit::Fader* fader(const char* id, const char* name, const char* tip); kit::Fmt fmt(const char* id); juce::RangedAudioParameter& par(const char* id) { return *p.apvts.getParameter(id); }
    template <class T> T* own(T* c) { parts.add(c); addChildComponent(c); return c; }
    ClipperProcessor& p; Feed feed; int view = -1; std::vector<PanelBox> panels; std::vector<int> rules; juce::OwnedArray<juce::Component> parts;
    ScopeView* scope; ScopeSpeed *speed, *speedN; SpectrumView* spec; CurveView* curve; LoopView* loop; Meters* meters; Chips *chips, *chips2; BigGain* big; kit::Seg *shape, *os; juce::Array<kit::Knob*> kn; juce::Array<kit::Fader*> fd; juce::Array<kit::Btn*> autos; kit::Toggle *byp, *match; juce::String note; double noteUntil = 0;
};
struct ClipperBodyHolder { explicit ClipperBodyHolder(ClipperProcessor& p) : body(p) {} ClipperBody body; };
class ClipperEditor : private ClipperBodyHolder, public kit::ShellEditor
{
public:
    explicit ClipperEditor(ClipperProcessor& p) : ClipperBodyHolder(p), kit::ShellEditor(p, body) {}
};
