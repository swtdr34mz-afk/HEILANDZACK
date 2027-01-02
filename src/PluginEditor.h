/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEILANDZACK) */
/* A church at night: sixty-one pipes that light up at the mouth while they speak, candles, dust in the breath; below it the
 * front with five drawstops and eight knobs. All parts are rendered 3D models (tools/design), this code only moves and lights them. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace hz_ui {
class Panel;
class Control : public juce::Component      /* a knob */
{
public:
    Control(Panel &p, int param);
    ~Control() override;
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int param; float drawn = -1;
private:
    void wear(int size);
    Panel &panel; float start = 0; bool open = false; const float shade; juce::Image made; int madeFor = 0;
};
class Stop : public juce::Component         /* a drawstop: pulled out and lit, or pushed in */
{
public:
    Stop(Panel &p, int sound);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void tick(float dt);
    const int sound;
private:
    Panel &panel; float glow = -1, shown = -1;
};
class Nave : public juce::Component         /* the window: pipes, candles, dust */
{
public:
    explicit Nave(Panel &p) : panel(p) { setOpaque(true); }
    void paint(juce::Graphics &) override;
    void mouseMove(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void step(float dt);
    void fit(int w, int h);
    int who(juce::Point<int>) const;        /* the key of the pipe there, -1: none */
    float light(int i) const { return glow[i]; }
    int flying() const { return (int)dust.size(); }
    static int pipeOf(int key) { while (key < 36) key += 12; while (key > 96) key -= 12; return key; }      /* keys beyond the picture light the same note inside it */
private:
    struct Mote { float x, y, vx, vy, t, life, size, wob; };
    void draw(juce::Rectangle<int>);
    Panel &panel; pics::Rgb night, speak; std::vector<uint8_t> a, b, w, warm; juce::Image out, spark; float glow[61] {}, drawn[61] {}, flame[6] {}, due[61] {}, time = 0, wax = 0; std::vector<Mote> dust; juce::Random rnd { 5 };
    void touch(juce::Point<int>); int held = -1;
};
class Help : public swtd::HelpButton
{
public:
    using swtd::HelpButton::HelpButton;
    void paint(juce::Graphics &) override;
};
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(HeilandzackProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale, double near = 0);     /* near: the size under a section zoom, 0: none */
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void choose(int sound);
    void tick(float dt);
    HeilandzackProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Stop> stops;
    Nave window;
    swtd::KofiButton kofi; Help help { "heilandzack" };
    struct Look { juce::Image back; std::vector<juce::Image> knob; juce::Image stop[5][2]; int knobSize = 0, stopSize = 0; double px = 0; };      /* the front, made for one size */
    const Look &look() const { return zoomed && closer.px > 0 ? closer : plain; }
    juce::Image tag; juce::Typeface::Ptr face;
private:
    static void make(Look &, double s);
    Look plain, closer; bool zoomed = false;
    void timerCallback() override;
    void menu(); void done(bool keep);
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class HeilandzackEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HeilandzackEditor(HeilandzackProcessor &);
    ~HeilandzackEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0a0a)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); timerCallback(); }
    hz_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    double wanted() const;
    HeilandzackProcessor &proc; bool ready = false; double nearBefore = 0;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeilandzackEditor)
};
