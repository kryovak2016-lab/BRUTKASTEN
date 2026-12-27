/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PUSTEKUCHEN) */
/* The open case: eight woodwinds on velvet whose keys follow the notes, a dandelion clock that loses its seeds to the
 * breath, below them the front. All parts are rendered 3D models (tools/design), this code only moves and lights them. */
#pragma once
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace pk_ui {
class Panel;
class Control : public juce::Component      /* a knob */
{
public:
    Control(Panel &p, int param);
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
class Pearl : public juce::Component        /* a button of mother of pearl, lit from within */
{
public:
    Pearl(Panel &p, int param, int value, juce::Point<int> at, juce::Rectangle<int> area);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    bool on() const; void tick(float dt);
    const int param, value;
private:
    Panel &panel; const juce::Point<int> centre; float glow = -1, shown = -1;
};
class Case : public juce::Component         /* the window: instruments, keys, light, flying seeds */
{
public:
    explicit Case(Panel &p) : panel(p) { setOpaque(true); }
    void paint(juce::Graphics &) override;
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(float dt);
    void fit(int w, int h);
    int who(juce::Point<int>) const;        /* the instrument there, -1: none */
    float light(int i) const { return row[i].light; }
    int flying() const { return (int)seeds.size(); }
private:
    enum { ROWS = 9 };      /* eight instruments and the dandelion */
    struct Row { float light = -1, dlight = -1, key[14] {}, dkey[14] {}; int x0 = 0, y0 = 0, x1 = 0, y1 = 0; std::vector<int> kx; };
    struct Seed { float x, y, vx, vy, turn, spin, size, t, life, wob; int pic; };
    void draw(juce::Rectangle<int>);
    void blow(float dt, float breath);
    static void fingers(int inst, int note, bool closed[14]);
    Panel &panel; Row row[ROWS]; pics::Rgb state[3]; std::vector<uint8_t> a, b, w; juce::Image out, seedPic; std::vector<Seed> seeds; float due = 0; int hover = -1; bool first = true; juce::Random rnd { 7 };
};
class Help : public swtd::HelpButton
{
public:
    using swtd::HelpButton::HelpButton;
    void paint(juce::Graphics &) override;
};
/* the looks: the rendered original, four painted ones (tools/design/skins.py) and the three BRUTKASTEN ones.
   winds empty: the classic case pictures (winds0/1/2) are kept under the new panel. */
struct Skin { const char *name, *file, *winds; };
inline constexpr Skin SKINS[] = {
    { "CLASSIC", "", "" },
    { "OIL SLICK", "oil", "oil" },
    { "CANDY", "candy", "candy" },
    { "CRYSTAL ZEBRA", "crystal", "crystal" },
    { "BONE & LACQUER", "bone", "bone" },
    { "BRUTKASTEN RED", "brutk_red", "" },
    { "BRUTKASTEN GREEN", "brutk_green", "" },
    { "BRUTKASTEN RAINBOW", "brutk_rainbow", "" }
};
class SkinButton : public juce::Button
{
public:
    SkinButton() : juce::Button("SKINS") { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paintButton(juce::Graphics &, bool over, bool down) override;
    juce::String label;
};
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(PustekuchenProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const int in = juce::roundToInt(proc.value(pkp::INST)); if (in != proc.soundInst) return pkp::instName(in); const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale, double near = 0);     /* near: the size under a section zoom, 0: none */
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void choose(int inst);                  /* the same again: back to the solo instrument */
    void tick(float dt);
    PustekuchenProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Pearl> pearls;
    Case window;
    SkinButton skinButton; int skin = 0;
    void setSkin(int n); void skinMenu();
    static juce::String skinPicture(int skin, const char *part);
    swtd::KofiButton kofi; Help help { "pustekuchen" };
    struct Look { juce::Image back; std::vector<juce::Image> knob; int knobSize = 0; double px = 0; };      /* the front, made for one size */
    const Look &look() const { return zoomed && closer.px > 0 ? closer : plain; }
    juce::Image tag; juce::Typeface::Ptr face;
private:
    static void make(Look &, double s, int skin);
    double lastS = 0, lastNear = 0;
    Look plain, closer; bool zoomed = false;
    void timerCallback() override;
    void menu(); void done(bool keep);
    juce::TextEditor entry; int shown = -1, lastSolo = pk::alive::A_BASS; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class PustekuchenEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PustekuchenEditor(PustekuchenProcessor &);
    ~PustekuchenEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0a0a)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); timerCallback(); }
    pk_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    double wanted() const;
    PustekuchenProcessor &proc; bool ready = false; double nearBefore = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PustekuchenEditor)
};
