/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BRUTKASTEN) */
/* STUDIO (see StudioView.h), in the EDIT look of HERZRASEN and PROBLEM 6's LCD skin: one dark backlit glass, every
 * part drawn as glowing LCD segments - the knobs as rings of lit segments, the switches as boxes that light, the
 * names in a 5x7 dot matrix, each section a lit frame with its title in a gap of its top line. Segments that are
 * off stay faintly there, as on real glass. */
#include "StudioView.h"
#include "SwtdMidiLearn.h"
#include <array>
#include <cmath>

using juce::Colour;
using namespace f5;

namespace {
constexpr float kPi = 3.14159265f;
const Colour CY(0xff00e6ff), AM(0xffffaa46), PU(0xffc04dff), WHITE(0xffffffff);
/* a knob as a ring of lit segments (the LCD skin's knob of PROBLEM 6): filled up to the value (from the middle when
 * bipolar), a glow round the lit ones, the dark ones faintly there; a short bar and a hub in the middle */
void segKnob(juce::Graphics &g, juce::Rectangle<float> k, float pos, float a0, float a1, bool bipolar, juce::Colour col, bool dead = false)
{
    using namespace juce;
    const auto c = k.getCentre();
    const float R = k.getWidth() * 0.5f * 0.96f, th = jmax(3.0f, R * 0.24f);
    const int n = jlimit(11, 21, (int)(R * 0.62f));
    auto fill = [&](const Path &p, bool on) {
        if (!on) { g.setColour(col.withAlpha(dead ? 0.05f : 0.09f)); g.fillPath(p); return; }
        g.setColour(col.withAlpha(0.14f));
        g.strokePath(p, PathStrokeType(4.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour(col.withAlpha(0.22f));
        g.strokePath(p, PathStrokeType(1.8f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour(col.withAlpha(0.95f));
        g.fillPath(p);
    };
    for (int i = 0; i < n; i++) {
        const float t0 = a0 + (a1 - a0) * (float)i / (float)n + 0.045f, t1 = a0 + (a1 - a0) * (float)(i + 1) / (float)n - 0.045f;
        Path p;
        p.addCentredArc(c.x, c.y, R, R, 0.0f, t0, t1, true);
        p.lineTo(c.getPointOnCircumference(R - th, t1));
        p.addCentredArc(c.x, c.y, R - th, R - th, 0.0f, t1, t0, false);
        p.closeSubPath();
        const float k0 = ((float)i + 0.5f) / (float)n;
        bool on = bipolar ? ((k0 - 0.5f) * (pos - 0.5f) >= 0.0f && std::abs(k0 - 0.5f) <= std::abs(pos - 0.5f) + 0.5f / (float)n * 0.5f)
                          : k0 <= pos + 0.5f / (float)n * 0.5f;
        if (bipolar && std::abs(pos - 0.5f) < 0.02f) on = std::abs(k0 - 0.5f) < 0.5f / (float)n + 1e-3f;
        fill(p, on && !dead);
    }
    if (dead) return;
    const float ang = a0 + pos * (a1 - a0);
    Path bar, hub;
    bar.addLineSegment(Line<float>(c.getPointOnCircumference(R * 0.22f, ang), c.getPointOnCircumference(R - th - jmax(2.0f, R * 0.12f), ang)), jmax(1.8f, R * 0.13f));
    hub.addEllipse(Rectangle<float>(R * 0.26f, R * 0.26f).withCentre(c));
    fill(bar, true);
    fill(hub, true);
}

const char *glyph(juce::juce_wchar ch)
{
    switch (juce::CharacterFunctions::toUpperCase(ch)) {
    case 'A': return "01110100011000111111100011000110001";
    case 'B': return "11110100011000111110100011000111110";
    case 'C': return "01110100011000010000100001000101110";
    case 'D': return "11110100011000110001100011000111110";
    case 'E': return "11111100001000011110100001000011111";
    case 'F': return "11111100001000011110100001000010000";
    case 'G': return "01110100011000010111100011000101111";
    case 'H': return "10001100011000111111100011000110001";
    case 'I': return "01110001000010000100001000010001110";
    case 'J': return "00111000100001000010000101001001100";
    case 'K': return "10001100101010011000101001001010001";
    case 'L': return "10000100001000010000100001000011111";
    case 'M': return "10001110111010110101100011000110001";
    case 'N': return "10001100011100110101100111000110001";
    case 'O': return "01110100011000110001100011000101110";
    case 'P': return "11110100011000111110100001000010000";
    case 'Q': return "01110100011000110001101011001001101";
    case 'R': return "11110100011000111110101001001010001";
    case 'S': return "01111100001000001110000010000111110";
    case 'T': return "11111001000010000100001000010000100";
    case 'U': return "10001100011000110001100011000101110";
    case 'V': return "10001100011000110001100010101000100";
    case 'W': return "10001100011000110101101011010101010";
    case 'X': return "10001100010101000100010101000110001";
    case 'Y': return "10001100010101000100001000010000100";
    case 'Z': return "11111000010001000100010001000011111";
    case '0': return "01110100011001110101110011000101110";
    case '1': return "00100011000010000100001000010001110";
    case '2': return "01110100010000100010001000100011111";
    case '3': return "11111000100010000010000011000101110";
    case '4': return "00010001100101010010111110001000010";
    case '5': return "11111100001111000001000011000101110";
    case '6': return "00110010001000011110100011000101110";
    case '7': return "11111000010001000100010000100001000";
    case '8': return "01110100011000101110100011000101110";
    case '9': return "01110100011000101111000010001001100";
    case '-': return "00000000000000011111000000000000000";
    case '+': return "00000001000010011111001000010000000";
    case '/': return "00001000010001000100010001000010000";
    case '&': return "01100100101010001000101011001001101";
    case '.': return "00000000000000000000000000110001100";
    case ',': return "00000000000000000000001100010001000";
    case ':': return "00000011000110000000011000110000000";
    case '#': return "01010010101111101010111110101001010";
    case '<': return "00010001000100010000010000010000010";
    case '>': return "01000001000001000001000100010001000";
    case '(': return "00010001000100001000010000010000010";
    case ')': return "01000001000001000010000100010001000";
    case '\'': return "00100001000100000000000000000000000";
    case '!': return "00100001000010000100001000000000100";
    case '?': return "01110100010000100010001000000000100";
    case '_': return "00000000000000000000000000000011111";
    case '*': return "00000001001010101110101010010000000";
    case '=': return "00000000001111100000111110000000000";
    default: return "00000000000000000000000000000000000";
    }
}

/* the LCD look (PROBLEM 6's LCD skin): text in a 5x7 dot matrix, lit dots glowing, dark ones faintly there */
void dotText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float h, juce::Colour col,
             juce::Justification j = juce::Justification::centred, bool on = true)
{
    const float px = juce::jmax(0.9f, h / 8.2f);
    float w = (float)t.length() * 6.0f * px - px, sx = 1.0f;
    if (w > r.getWidth() && w > 0.0f) { sx = r.getWidth() / w; w = r.getWidth(); }
    const float hh = 7.0f * px;
    const float x = j.testFlags(juce::Justification::left) ? r.getX() : j.testFlags(juce::Justification::right) ? r.getRight() - w : r.getCentreX() - w * 0.5f;
    const float y = j.testFlags(juce::Justification::top) ? r.getY() : j.testFlags(juce::Justification::bottom) ? r.getBottom() - hh : r.getCentreY() - hh * 0.5f;
    juce::Path lit, off;
    const float dot = px * 0.86f;
    for (int i = 0; i < t.length(); i++) {
        const char *gl = glyph(t[i]);
        const float cx = x + (float)i * 6.0f * px * sx;
        for (int k = 0; k < 35; k++)
            (gl[k] == '1' ? lit : off).addRectangle(cx + (float)(k % 5) * px * sx, y + (float)(k / 5) * px, dot * sx, dot);
    }
    g.setColour(col.withAlpha(0.045f));
    g.fillPath(off);
    if (!on) { g.setColour(col.withAlpha(0.3f)); g.fillPath(lit); return; }
    g.setColour(col.withAlpha(0.16f));
    g.strokePath(lit, juce::PathStrokeType(2.2f));
    g.setColour(col.withAlpha(0.95f));
    g.fillPath(lit);
}
/* a lit outline (a frame, a box) with its glow */
void glowStroke(juce::Graphics &g, const juce::Path &p, juce::Colour col, float w)
{
    g.setColour(col.withAlpha(0.12f));
    g.strokePath(p, juce::PathStrokeType(w + 3.5f));
    g.setColour(col.withAlpha(0.9f));
    g.strokePath(p, juce::PathStrokeType(w));
}
/* a section's frame: its title in a gap of the top line */
void frame(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &title, juce::Colour col, float th = 11.0f)
{
    const float px = juce::jmax(0.9f, th / 8.2f), tw = (float)title.length() * 6.0f * px - px;
    const float gx0 = r.getX() + 14.0f, gx1 = gx0 + tw + 12.0f, cr = 5.0f;
    juce::Path p;
    p.startNewSubPath(gx1, r.getY());
    p.lineTo(r.getRight() - cr, r.getY());
    p.quadraticTo(r.getRight(), r.getY(), r.getRight(), r.getY() + cr);
    p.lineTo(r.getRight(), r.getBottom() - cr);
    p.quadraticTo(r.getRight(), r.getBottom(), r.getRight() - cr, r.getBottom());
    p.lineTo(r.getX() + cr, r.getBottom());
    p.quadraticTo(r.getX(), r.getBottom(), r.getX(), r.getBottom() - cr);
    p.lineTo(r.getX(), r.getY() + cr);
    p.quadraticTo(r.getX(), r.getY(), r.getX() + cr, r.getY());
    p.lineTo(gx0, r.getY());
    glowStroke(g, p, col, 1.4f);
    dotText(g, title, juce::Rectangle<float>(gx0 + 6.0f, r.getY() - th * 0.5f - 1.0f, tw + 2.0f, th + 2.0f), th, col, juce::Justification::centredLeft);
}

bool hostMenu(juce::Component &c, const juce::MouseEvent &e, juce::RangedAudioParameter *p)
{
    return swtd::MidiLearn::showMenu(c, e, p);   /* MIDI Learn / Forget MIDI, then the host's menu */
}
/* a parameter set by the panel's way (int steps), with its gesture */
struct Edit {
    juce::RangedAudioParameter *p;
    explicit Edit(juce::RangedAudioParameter *q) : p(q) { if (p) p->beginChangeGesture(); }
    ~Edit() { if (p) p->endChangeGesture(); }
};
int lo(juce::RangedAudioParameter *p) { return (int)p->getNormalisableRange().start; }
int hi(juce::RangedAudioParameter *p) { return (int)p->getNormalisableRange().end; }
int ival(juce::RangedAudioParameter *p) { return (int)std::lround(p->convertFrom0to1(p->getValue())); }
void setI(juce::RangedAudioParameter *p, int v) { p->setValueNotifyingHost(p->convertTo0to1((float)juce::jlimit(lo(p), hi(p), v))); }
juce::String textOf(juce::RangedAudioParameter *p, int v) { return p->getText(p->convertTo0to1((float)v), 40); }
/* a box that lights (a switch, a choice, a button) */
void litBox(juce::Graphics &g, juce::Rectangle<float> r, juce::Colour col, bool on, bool over)
{
    if (on) { g.setColour(col.withAlpha(0.16f)); g.fillRoundedRectangle(r, 3.0f); }
    juce::Path b;
    b.addRoundedRectangle(r, 3.0f);
    glowStroke(g, b, on ? col : col.withAlpha(over ? 0.6f : 0.32f), on ? 1.5f : 1.0f);
}
} // namespace

using Part = StudioView::Part;

/* ------------------------------------------------------------------------------- a knob --- */
/* a ring of lit segments (from the middle when bipolar), its name above, its value below, all in dots */
class SKnob : public Part
{
public:
    SKnob(std::function<juce::RangedAudioParameter *()> t, juce::String l, Colour c, float d = 38.0f) : target(std::move(t)), name(std::move(l)), colour(c), diam(d) {}
    void paint(juce::Graphics &g) override
    {
        auto *p = target();
        if (!p) return;
        auto r = getLocalBounds().toFloat();
        const auto kc = hover ? colour.brighter(0.35f) : colour;
        dotText(g, name, r.withHeight(13.0f).reduced(1.0f, 0.0f), 10.0f, kc);
        const float rad = diam * 0.5f;
        const juce::Point<float> c(r.getCentreX(), 17.0f + rad + 6.0f);
        segKnob(g, juce::Rectangle<float>(rad * 2.0f + 12.0f, rad * 2.0f + 12.0f).withCentre(c), p->getValue(), kPi * 1.25f, kPi * 2.75f, lo(p) < 0, kc);
        dotText(g, textOf(p, ival(p)).trim().toUpperCase(), juce::Rectangle<float>(r.getX() + 1.0f, c.y + rad + 10.0f, r.getWidth() - 2.0f, 11.0f), 9.0f, kc);
    }
    void poll() override { if (auto *p = target()) if (p != last || p->getValue() != shown) { last = p; shown = p->getValue(); repaint(); } }
    swtd::Found tip() override { swtd::Found f; f.param = target(); f.label = name; return f; }
    void mouseEnter(const juce::MouseEvent &) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { hover = false; repaint(); }
    void mouseDown(const juce::MouseEvent &e) override
    {
        menu = hostMenu(*this, e, target());
        if (menu) return;
        if (auto *p = target()) { startV = p->getValue(); edit = std::make_unique<Edit>(p); }
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        auto *p = target();
        if (menu || !p || !edit) return;
        const float nv = startV - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 220.0f);
        p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, nv));
    }
    void mouseUp(const juce::MouseEvent &) override { edit.reset(); menu = false; }
    void mouseDoubleClick(const juce::MouseEvent &e) override
    {
        if (auto *p = target(); p && !e.mods.isPopupMenu()) { Edit ed(p); p->setValueNotifyingHost(p->getDefaultValue()); }
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        auto *p = target();
        int d = gest::wheelSteps(wheelAcc, w);
        if (!p || !d) return;
        wheelG.touch(p);   /* (the whole turn one gesture) */
        setI(p, ival(p) + d * (hi(p) - lo(p) > 200 ? 4 : 1));
    }
    gest::Gestures wheelG;
    float wheelAcc = 0.0f;
    std::function<juce::RangedAudioParameter *()> target;
    juce::String name;

private:
    Colour colour;
    float diam, shown = -1.0f, startV = 0;
    juce::RangedAudioParameter *last = nullptr;
    std::unique_ptr<Edit> edit;
    bool menu = false, hover = false;
};

/* ------------------------------------------------------------------- a list (a choice) --- */
/* a lit box with the choice in dots and an arrow: click - all of them in a menu; the wheel steps through them */
class SList : public Part
{
public:
    SList(std::function<juce::RangedAudioParameter *()> t, juce::String l, Colour c) : target(std::move(t)), name(std::move(l)), colour(c) {}
    void paint(juce::Graphics &g) override
    {
        auto *p = target();
        if (!p) return;
        auto r = getLocalBounds().toFloat().reduced(1.5f);
        if (name.isNotEmpty())
            dotText(g, name, r.removeFromLeft(juce::jmin(r.getWidth() * 0.4f, (float)name.length() * 6.0f * 1.22f + 10.0f)), 10.0f, colour,
                    juce::Justification::centredLeft);
        litBox(g, r, colour, false, hover);
        juce::Path ar;
        float ax = r.getRight() - 11, ay = r.getCentreY();
        ar.addTriangle(ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
        g.setColour(colour.withAlpha(0.85f)); g.fillPath(ar);
        dotText(g, textOf(p, ival(p)).trim().toUpperCase(), r.reduced(8, 0).withTrimmedRight(14), 10.0f, colour, juce::Justification::centredLeft);
    }
    void poll() override { if (auto *p = target()) if (p != last || ival(p) != shown) { last = p; shown = ival(p); repaint(); } }
    swtd::Found tip() override { swtd::Found f; f.param = target(); f.label = name; return f; }
    void mouseEnter(const juce::MouseEvent &) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { hover = false; repaint(); }
    void mouseDown(const juce::MouseEvent &e) override
    {
        auto *p = target();
        if (hostMenu(*this, e, p) || !p) return;
        juce::PopupMenu m;
        int n = hi(p) - lo(p) + 1, cur = ival(p);
        for (int v = lo(p); v <= hi(p); v++)
            m.addItem(v - lo(p) + 1, textOf(p, v).trim(), true, v == cur);
        auto opt = juce::PopupMenu::Options().withTargetComponent(this).withMinimumWidth(getWidth()).withMaximumNumColumns(n > 24 ? 3 : 1);
        juce::Component::SafePointer<SList> sp(this);
        m.showMenuAsync(opt, [sp, p](int r) { if (r > 0 && sp != nullptr) { Edit ed(p); setI(p, lo(p) + r - 1); } });
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        auto *p = target();
        int d = -gest::wheelSteps(wheelAcc, w);
        if (!p || !d) return;
        wheelG.touch(p);
        setI(p, ival(p) + d);
    }
    gest::Gestures wheelG;
    float wheelAcc = 0.0f;
    std::function<juce::RangedAudioParameter *()> target;
    juce::String name;

private:
    Colour colour;
    int shown = -99999;
    juce::RangedAudioParameter *last = nullptr;
    bool hover = false;
};

/* ------------------------------------------------------- segments (a few choices, all seen) --- */
/* each choice its own box, the one chosen lit; one name alone: a switch (on: lit) */
class SSeg : public Part
{
public:
    SSeg(juce::StringArray n, Colour c, std::function<juce::RangedAudioParameter *()> t) : names(std::move(n)), colour(c), target(std::move(t)) {}
    int cur() { auto *p = target(); return p ? ival(p) - lo(p) : 0; }
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.5f);
        int n = names.size(), c = cur();
        const float gap = n > 1 ? 4.0f : 0.0f, w = (r.getWidth() - gap * (float)(n - 1)) / (float)n;
        for (int k = 0; k < n; k++) {
            auto cell = juce::Rectangle<float>(r.getX() + (float)k * (w + gap), r.getY(), w, r.getHeight());
            const bool on = n == 1 ? c > 0 : k == c;
            litBox(g, cell, colour, on, hover);
            dotText(g, names[k], cell.reduced(5.0f, 0.0f), 9.5f, colour, juce::Justification::centred, on);
        }
    }
    void poll() override { int c = cur(); if (c != shown) { shown = c; repaint(); } }
    swtd::Found tip() override { swtd::Found f; f.param = target(); f.label = names.joinIntoString(" / "); return f; }
    void mouseEnter(const juce::MouseEvent &) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { hover = false; repaint(); }
    void mouseDown(const juce::MouseEvent &e) override
    {
        auto *p = target();
        if (hostMenu(*this, e, p) || !p) return;
        int n = names.size();
        int k = n == 1 ? (cur() > 0 ? 0 : 1) : juce::jlimit(0, n - 1, (int)(e.position.x / (float)getWidth() * (float)n));
        Edit ed(p);
        setI(p, lo(p) + k);
        repaint();
    }

private:
    juce::StringArray names;
    Colour colour;
    std::function<juce::RangedAudioParameter *()> target;
    int shown = -1;
    bool hover = false;
};

/* ---------------------------------------------------------------------- the envelopes --- */
/* attack, decay, sustain, release as a lit line: the corners dragged (attack, decay sideways; sustain up and down;
 * release sideways) */
class EnvGraph : public Part
{
public:
    EnvGraph(BrkProcessor &p, int a, int d, int s, int r, Colour c) : proc(p), pa(a), pd(d), ps(s), pr(r), colour(c) {}
    juce::Rectangle<float> area() const { return getLocalBounds().toFloat().reduced(1.0f); }
    std::array<juce::Point<float>, 5> pts() const
    {
        auto r = area().reduced(10.0f, 12.0f);
        float seg = r.getWidth() / 4.4f;
        auto t = [&](int p) { return (float)proc.value(p) / 127.0f * seg; };
        float sus = r.getBottom() - r.getHeight() * (float)proc.value(sd(ps)) / 127.0f;
        juce::Point<float> p0(r.getX(), r.getBottom()), p1(p0.x + t(sd(pa)) + 2, r.getY()), p2(p1.x + t(sd(pd)) + 2, sus), p3(p2.x + seg * 0.7f, sus),
            p4(p3.x + t(sd(pr)) + 2, r.getBottom());
        return {p0, p1, p2, p3, p4};
    }
    void paint(juce::Graphics &g) override
    {
        auto r = area();
        litBox(g, r, colour, false, false);
        /* the faint grid of the glass */
        for (int k = 1; k < 8; k++) { g.setColour(colour.withAlpha(0.05f)); g.fillRect(r.getX() + r.getWidth() * (float)k / 8.0f, r.getY() + 3.0f, 1.0f, r.getHeight() - 6.0f); }
        auto P = pts();
        juce::Path line;
        line.startNewSubPath(P[0]);
        auto curve = [&](juce::Point<float> a, juce::Point<float> b, bool up) {
            for (int i = 1; i <= 16; i++) {
                float t = (float)i / 16.0f, k = up ? t : 1.0f - std::pow(1.0f - t, 2.6f);
                line.lineTo(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * k);
            }
        };
        curve(P[0], P[1], true);
        curve(P[1], P[2], false);
        line.lineTo(P[3]);
        curve(P[3], P[4], false);
        glowStroke(g, line, colour, 1.8f);
        for (int i : {1, 2, 3, 4}) {
            const bool h = i == hot;
            juce::Path d;
            d.addRectangle(juce::Rectangle<float>(h ? 9.0f : 7.0f, h ? 9.0f : 7.0f).withCentre(P[i]));
            g.setColour(colour.withAlpha(h ? 1.0f : 0.85f)); g.fillPath(d);
        }
    }
    void poll() override
    {
        int s = proc.value(sd(pa)) * 7 + proc.value(sd(pd)) * 131 + proc.value(sd(ps)) * 1777 + proc.value(sd(pr)) * 31337;
        if (s != sum) { sum = s; repaint(); }
    }
    swtd::Found tip() override { swtd::Found f; int p = hot == 1 ? sd(pa) : hot == 2 ? sd(pd) : hot == 4 ? sd(pr) : hot == 3 ? sd(ps) : -1; f.param = p >= 0 ? proc.param(p) : nullptr; f.label = "Envelope"; return f; }
    void mouseMove(const juce::MouseEvent &e) override
    {
        auto P = pts();
        int h = -1;
        for (int i : {1, 2, 4}) if (P[i].getDistanceFrom(e.position) < 12) h = i;
        if (h < 0 && std::abs(e.position.y - P[2].y) < 8 && e.position.x > P[2].x && e.position.x < P[3].x) h = 3;
        if (h != hot) { hot = h; repaint(); }
    }
    void mouseExit(const juce::MouseEvent &) override { hot = -1; repaint(); }
    void mouseDown(const juce::MouseEvent &e) override
    {
        mouseMove(e);
        int p = hot == 1 ? sd(pa) : hot == 2 ? sd(pd) : hot == 3 ? sd(ps) : hot == 4 ? sd(pr) : -1;
        if (hostMenu(*this, e, p >= 0 ? proc.param(p) : nullptr) || hot < 0) return;
        grab = hot;
        startT = proc.value(hot == 2 ? sd(pd) : hot == 4 ? sd(pr) : sd(pa));
        startS = proc.value(sd(ps));
        edits.clear();
        edits.push_back(std::make_unique<Edit>(proc.param(grab == 2 ? sd(pd) : grab == 4 ? sd(pr) : grab == 1 ? sd(pa) : sd(ps))));
        if (grab == 2) edits.push_back(std::make_unique<Edit>(proc.param(sd(ps))));
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (grab < 0) return;
        float seg = (area().getWidth() - 20.0f) / 4.4f;
        int dt = (int)std::lround((float)e.getDistanceFromDragStartX() / seg * 127.0f);
        int ds = (int)std::lround(-(float)e.getDistanceFromDragStartY() / (area().getHeight() - 24.0f) * 127.0f);
        if (grab == 1) setI(proc.param(sd(pa)), startT + dt);
        if (grab == 2) { setI(proc.param(sd(pd)), startT + dt); setI(proc.param(sd(ps)), startS + ds); }
        if (grab == 3) setI(proc.param(sd(ps)), startS + ds);
        if (grab == 4) setI(proc.param(sd(pr)), startT + dt);
    }
    void mouseUp(const juce::MouseEvent &) override { grab = -1; edits.clear(); }

private:
    BrkProcessor &proc;
    int pa, pd, ps, pr;
public:
    std::function<int(int)> sd = [](int p) { return p; };   // the side EDIT A / EDIT B shows, asked at every look
private:
    Colour colour;
    int sum = -1, hot = -1, grab = -1, startT = 0, startS = 0;
    std::vector<std::unique_ptr<Edit>> edits;
};

/* -------------------------------------------------------------------------- the filter --- */
/* the SEM's curve as a lit line: low pass, notch, high pass as MODE turns them (or the band pass); drag the point -
 * sideways the frequency, up and down the resonance */
class FilterGraph : public Part
{
public:
    FilterGraph(BrkProcessor &p, int cut, int res, int mode, Colour c) : proc(p), pc(cut), pe(res), pm(mode), colour(c) {}
    static float hzOf(int v) { return 20.0f * std::exp2((float)v * 10.0f / 1023.0f); }
    float xOf(float hz, juce::Rectangle<float> r) const { return r.getX() + r.getWidth() * std::log2(hz / 20.0f) / 10.0f; }
    float dbY(float db, juce::Rectangle<float> r) const { return r.getY() + r.getHeight() * (0.3f - db / 60.0f); }
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        litBox(g, r, colour, false, false);
        auto in = r.reduced(8.0f, 10.0f);
        for (float hz : {100.0f, 1000.0f, 10000.0f}) { g.setColour(colour.withAlpha(0.07f)); g.fillRect(xOf(hz, in), in.getY(), 1.0f, in.getHeight()); }
        const float fc = 20.0f * std::exp2((float)proc.value(sd(pc)) * 10.0f / 1023.0f), res = (float)proc.value(sd(pe)) / 127.0f;
        const float k = 2.0f - 1.94f * std::sqrt(res), md = sd(pm) >= 0 ? (float)proc.value(sd(pm)) / 127.0f : 0.0f;
        const bool bp = sd(pm) >= 0 && md > 0.75f;
        const float lw = sd(pm) >= 0 ? juce::jlimit(0.0f, 1.0f, 1.0f - 2.0f * md) : 1.0f, hw = sd(pm) >= 0 ? juce::jlimit(0.0f, 1.0f, md < 0.5f ? 2.0f * md : 2.0f - 2.0f * md) : 0.0f;
        juce::Path line;
        for (int i = 0; i <= 200; i++) {
            float x = in.getX() + in.getWidth() * (float)i / 200.0f, hz = 20.0f * std::exp2(10.0f * (float)i / 200.0f);
            float w = hz / fc, re = 1.0f - w * w, im = k * w, den = re * re + im * im + 1e-9f;
            float nr = bp ? 0.0f : lw - hw * w * w, ni = bp ? k * w * 1.5f * (0.55f + 0.45f * k) : 0.0f;
            float db = juce::jlimit(-58.0f, 24.0f, (sd(pm) >= 0 ? 1.0f : 2.0f) * 20.0f * std::log10(std::sqrt((nr * nr + ni * ni) / den) + 1e-6f));   /* (four poles: twice the slope) */
            float y = juce::jmin(dbY(db, in), in.getBottom());
            if (!i) line.startNewSubPath(x, y); else line.lineTo(x, y);
        }
        glowStroke(g, line, colour, 1.8f);
        auto pt = handle(in);
        juce::Path d;
        d.addRectangle(juce::Rectangle<float>(hot ? 11.0f : 8.0f, hot ? 11.0f : 8.0f).withCentre(pt));
        g.setColour(colour); g.fillPath(d);
        for (float hz : {100.0f, 1000.0f, 10000.0f})
            dotText(g, hz < 1000 ? "100" : hz < 10000 ? "1K" : "10K", juce::Rectangle<float>(xOf(hz, in) - 20, in.getBottom() - 11, 40, 10), 8.0f, colour,
                    juce::Justification::centred, false);
        juce::String mode = sd(pm) < 0 ? "LADDER: LOW PASS 24 dB" : md < 0.25f ? "STEINER: LOW PASS 12 dB" : md < 0.75f ? "STEINER: HIGH PASS 12 dB" : "STEINER: BAND PASS 12 dB";
        dotText(g, mode, in.removeFromTop(12).removeFromRight(150), 9.0f, colour, juce::Justification::centredRight);
    }
    juce::Point<float> handle(juce::Rectangle<float> in) const
    {
        return {juce::jlimit(in.getX(), in.getRight(), xOf(20.0f * std::exp2((float)proc.value(sd(pc)) * 10.0f / 1023.0f), in)),
                in.getY() + in.getHeight() * (0.62f - 0.5f * (float)proc.value(sd(pe)) / 127.0f)};
    }
    void poll() override
    {
        int s = proc.value(sd(pc)) + proc.value(sd(pe)) * 1100 + (sd(pm) >= 0 ? proc.value(sd(pm)) : 0) * 151111;
        if (s != sum) { sum = s; repaint(); }
    }
    swtd::Found tip() override { swtd::Found f; f.param = proc.param(sd(pc)); f.label = "Cutoff"; return f; }
    void mouseMove(const juce::MouseEvent &e) override
    {
        bool h = handle(getLocalBounds().toFloat().reduced(9.0f, 11.0f)).getDistanceFrom(e.position) < 14;
        if (h != hot) { hot = h; repaint(); }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(*this, e, proc.param(sd(pc)))) return;
        sf = proc.value(sd(pc)); sr = proc.value(sd(pe));
        e1 = std::make_unique<Edit>(proc.param(sd(pc))); e2 = std::make_unique<Edit>(proc.param(sd(pe)));
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (!e1) return;
        float w = (float)getWidth() - 18.0f;
        setI(proc.param(sd(pc)), sf + (int)std::lround((float)e.getDistanceFromDragStartX() / w * 1023.0f));
        setI(proc.param(sd(pe)), sr + (int)std::lround(-(float)e.getDistanceFromDragStartY() / ((float)getHeight() * 0.5f) * 127.0f));
    }
    void mouseUp(const juce::MouseEvent &) override { e1.reset(); e2.reset(); }
    void mouseExit(const juce::MouseEvent &) override { hot = false; repaint(); }

private:
    int pc = 0, pe = 0, pm = -1;
public:
    std::function<int(int)> sd = [](int p) { return p; };
private:
    BrkProcessor &proc;
    Colour colour;
    int sum = -1, sf = 0, sr = 0;
    bool hot = false;
    std::unique_ptr<Edit> e1, e2;
};

/* a lit button (the program's arrows, WRITE, PANEL, PHONE) */
class GlassButton : public Part
{
public:
    GlassButton(juce::String t, std::function<void(juce::Component &)> f, Colour c) : text(std::move(t)), onClick(std::move(f)), colour(c) {}
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.5f);
        litBox(g, r, colour, false, hover);
        dotText(g, text, r.reduced(6.0f, 0.0f), 12.0f, colour, juce::Justification::centred, true);
    }
    swtd::Found tip() override { swtd::Found f; f.label = text; return f; }
    void mouseEnter(const juce::MouseEvent &) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { hover = false; repaint(); }
    void mouseUp(const juce::MouseEvent &e) override { if (!e.mods.isPopupMenu() && contains(e.getPosition()) && onClick) onClick(*this); }
    juce::String text;

private:
    std::function<void(juce::Component &)> onClick;
    Colour colour;
    bool hover = false;
};

/* the program: number and name in big dots (click: the program menu), the output's scope beside */
class ProgDisplay : public Part
{
public:
    ProgDisplay(BrkProcessor &p, BrkPanel &pn) : proc(p), panel(pn) {}
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        litBox(g, r, CY, false, false);
        auto in = r.reduced(12.0f, 6.0f);
        auto sc = in.removeFromRight(150.0f).reduced(0, 4);
        const int n = proc.getCurrentProgram();
        dotText(g, juce::String(n + 1).paddedLeft('0', 3) + (proc.edited() ? " *" : ""), in.removeFromTop(12.0f), 9.0f, CY, juce::Justification::centredLeft);
        dotText(g, proc.programName().toUpperCase(), in, 17.0f, CY, juce::Justification::centredLeft);
        juce::Path s;
        for (int i = 0; i < 150; i++) {
            float v = proc.scope[(size_t)(i * 3)].load();
            float x = sc.getX() + (float)i, y = sc.getCentreY() - juce::jlimit(-1.0f, 1.0f, v * 2.5f) * sc.getHeight() * 0.45f;
            if (!i) s.startNewSubPath(x, y); else s.lineTo(x, y);
        }
        glowStroke(g, s, CY, 1.2f);
    }
    void poll() override
    {
        int s = proc.scopeSeq.load();
        if (s != seq && ++tick % 2 == 0) { seq = s; repaint(); }
    }
    void mouseDown(const juce::MouseEvent &) override { panel.programMenu(getScreenBounds()); }
    swtd::Found tip() override { swtd::Found f; f.label = "Program"; return f; }

private:
    BrkProcessor &proc;
    BrkPanel &panel;
    int seq = -1, tick = 0;
};
/* ---------------------------------------------------------------------------- the view --- */

/* SEQ: the 32 steps at a glance (two rows of 16), each step's four notes as bars at their pitch; drag a bar up or
 * down to move its note, click an empty step to put C3 there, click a step's head to end the sequence there, right
 * click for its accent. The step playing lights up. */
class SeqGrid : public StudioView::Part
{
public:
    SeqGrid(BrkProcessor &p) : proc(p) {}
    void poll() override
    {
        auto d = proc.seqCopy();
        uint32_t h = (uint32_t)d.length * 2654435761u ^ (uint32_t)(proc.seqStepNow.load() + 7) * 40503u;
        for (int i = 0; i < f5::SEQ_STEPS; i++) {
            h = h * 31u + d.accent[i];
            for (int k = 0; k < f5::SEQ_NOTES; k++)
                h = h * 131u + d.note[i][k];
        }
        if (h != hash) {
            hash = h;
            data = d;
            repaint();
        }
    }
    juce::Rectangle<float> cellOf(int i) const
    {
        auto r = getLocalBounds().toFloat();
        const float cw = (r.getWidth() - 24.0f) / 16.0f, ch = (r.getHeight() - 40.0f) * 0.5f;
        return { 12.0f + cw * (float)(i % 16), 20.0f + ch * (float)(i / 16), cw, ch };
    }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        const int play = proc.seqStepNow.load();
        for (int i = 0; i < f5::SEQ_STEPS; i++) {
            auto c = cellOf(i).reduced(4.0f);
            const bool in = i < data.length, now = i == play;
            auto head = c.removeFromTop(26.0f);
            litBox(g, head, now ? AM : CY, now, false);
            dotText(g, String(i + 1), head, 11.0f, now ? Colour(0xff101010) : (in ? CY : CY.withAlpha(0.35f)), Justification::centred, true);
            if (data.accent[i])
                g.setColour(AM), g.fillEllipse(Rectangle<float>(7.0f, 7.0f).withCentre({head.getRight() - 9.0f, head.getCentreY()}));
            g.setColour(Colours::white.withAlpha(in ? 0.05f : 0.015f));
            g.fillRoundedRectangle(c, 3.0f);
            g.setColour(CY.withAlpha(in ? 0.35f : 0.12f));
            g.drawRoundedRectangle(c, 3.0f, 1.0f);
            for (int k = 0; k < f5::SEQ_NOTES; k++) {
                const int code = data.note[i][k];
                if (!in || code == f5::PN_REST)
                    continue;
                auto bar = barOf(c, k, code);
                g.setColour((code == f5::PN_TIE ? PU : (now ? AM : CY)).withAlpha(0.85f));
                g.fillRoundedRectangle(bar, 2.0f);
                if (code != f5::PN_TIE) {
                    static const char *nm[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
                    const int n = code - 2;
                    dotText(g, String(nm[n % 12]) + String(n / 12 - 2), bar.withHeight(14.0f).translated(0.0f, -15.0f), 9.0f, CY, Justification::centred, false);
                } else
                    dotText(g, "TIE", bar.withHeight(14.0f).translated(0.0f, -15.0f), 9.0f, PU, Justification::centred, false);
            }
        }
        dotText(g, "DRAG A BAR: ITS NOTE  -  CLICK AN EMPTY STEP: C3 THERE  -  CLICK A NUMBER: THE END  -  RIGHT CLICK: ACCENT",
                getLocalBounds().toFloat().removeFromBottom(18.0f), 10.0f, CY.withAlpha(0.6f), Justification::centred, false);
    }
    juce::Rectangle<float> barOf(juce::Rectangle<float> c, int k, int code) const
    {
        const float lane = c.getWidth() / (float)f5::SEQ_NOTES;
        const float n = code == f5::PN_TIE ? 60.0f : (float)(code - 2);
        const float y = c.getBottom() - 8.0f - (c.getHeight() - 34.0f) * juce::jlimit(0.0f, 1.0f, (n - 24.0f) / 72.0f);
        return { c.getX() + lane * (float)k + 2.0f, y - 3.0f, lane - 4.0f, 6.0f };
    }
    int hit(juce::Point<float> p, int &slot, bool &onHead) const
    {
        for (int i = 0; i < f5::SEQ_STEPS; i++) {
            auto c = cellOf(i).reduced(4.0f);
            if (!c.contains(p))
                continue;
            onHead = p.y < c.getY() + 26.0f;
            slot = juce::jlimit(0, f5::SEQ_NOTES - 1, (int)((p.x - c.getX()) / (c.getWidth() / (float)f5::SEQ_NOTES)));
            return i;
        }
        return -1;
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        bool head = false;
        int slot = 0, i = hit(e.position, slot, head);
        dragStep = -1;
        if (i < 0)
            return;
        if (e.mods.isPopupMenu()) {
            proc.command(BrkProcessor::C_SETACC, i);
            return;
        }
        if (head) {
            proc.command(BrkProcessor::C_SETLEN, i + 1);
            return;
        }
        int code = i < data.length ? data.note[i][slot] : f5::PN_REST;
        if (code == f5::PN_REST) {
            code = 62;                           /* (C3) */
            proc.command(BrkProcessor::C_SETNOTE, i | (slot << 8) | (code << 16));
        }
        dragStep = i;
        dragSlot = slot;
        dragCode = code;
        dragY = e.position.y;
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (dragStep < 0 || dragCode == f5::PN_TIE)
            return;
        const float per = (cellOf(0).getHeight() - 42.0f) / 72.0f;
        int code = juce::jlimit(2 + 12, 2 + 108, dragCode + (int)std::lround((dragY - e.position.y) / juce::jmax(1.0f, per)));
        proc.command(BrkProcessor::C_SETNOTE, dragStep | (dragSlot << 8) | (code << 16));
    }
    void mouseDoubleClick(const juce::MouseEvent &e) override   /* (a note's slot emptied) */
    {
        bool head = false;
        int slot = 0, i = hit(e.position, slot, head);
        if (i >= 0 && !head)
            proc.command(BrkProcessor::C_SETNOTE, i | (slot << 8) | (f5::PN_REST << 16));
    }

private:
    BrkProcessor &proc;
    f5::SeqData data{};
    uint32_t hash = 0;
    int dragStep = -1, dragSlot = 0, dragCode = 0;
    float dragY = 0.0f;
};

template <class T, class... A> T *StudioView::add(A &&...a)
{
    auto p = std::make_unique<T>(std::forward<A>(a)...);
    auto *raw = p.get();
    addAndMakeVisible(*raw);
    parts.push_back(std::move(p));
    return raw;
}

StudioView::StudioView(BrkProcessor &p, BrkPanel &pn) : proc(p), panel(pn)
{
    setSize(W, H);
    build();
    startTimerHz(30);
}
StudioView::~StudioView() { stopTimer(); }
void StudioView::timerCallback()
{
    if (!isShowing()) return;
    for (auto &pt : parts) pt->poll();
}
void StudioView::resized() {}

swtd::Found StudioView::tipAt(juce::Component &c, juce::Point<int>)
{
    if (auto *pt = dynamic_cast<Part *>(&c)) return pt->tip();
    return {};
}

void StudioView::build()
{
    /* every control on the side MORPH's EDIT A / EDIT B chose (the panel's) */
    auto P = [this](int i) { return [this, i]() -> juce::RangedAudioParameter * { return proc.param(panel.side(i)); }; };
    auto G = [this](const char *id) { return [this, id]() -> juce::RangedAudioParameter * { return proc.apvts.getParameter(id); }; };
    constexpr float KW = 70.0f, KH = 80.0f;
    auto knob = [&](float x, float y, int p, const char *l, Colour c, float d = 34.0f) {
        add<SKnob>(P(p), l, c, d)->setBounds((int)x, (int)y, (int)KW, (int)KH);
    };
    auto tog = [&](float x, float y, float w, int p, const char *l, Colour c) {
        add<SSeg>(juce::StringArray{l}, c, P(p))->setBounds((int)x, (int)y, (int)w, 24);
    };
    auto list = [&](float x, float y, float w, int p, const char *l, Colour c) { add<SList>(P(p), l, c)->setBounds((int)x, (int)y, (int)w, 24); };
    auto card = [&](float x, float y, float w, float h, const char *code, const char *t, Colour c) { cards.push_back({{x, y, w, h}, code, t, c}); };

    /* ---- header: the program (< >), EDIT A / B, HOST SYNC, MASTER, PHONE, WRITE, PANEL */
    {
        add<GlassButton>("<", [this](juce::Component &) { step(-1); }, CY)->setBounds(420, 12, 36, 50);
        add<ProgDisplay>(proc, panel)->setBounds(460, 10, 560, 54);
        add<GlassButton>(">", [this](juce::Component &) { step(1); }, CY)->setBounds(1024, 12, 36, 50);
        add<GlassButton>("EDIT A", [this](juce::Component &) { panel.editB = false; repaint(); }, AM)->setBounds(1080, 16, 90, 42);
        add<GlassButton>("EDIT B", [this](juce::Component &) { panel.editB = true; repaint(); }, AM)->setBounds(1176, 16, 90, 42);
        add<SSeg>(juce::StringArray{"HOST SYNC"}, CY, G("host_sync"))->setBounds(1284, 28, 140, 22);
        add<SKnob>(G("volume"), "MASTER", CY, 22.0f)->setBounds(1430, 8, 70, 76);
        add<GlassButton>("PHONE", [this](juce::Component &c) { proc.remote.showPanel(*this, c.getBounds().expanded(0, 4)); }, PU)->setBounds(1520, 16, 100, 42);
        add<GlassButton>("WRITE", [this](juce::Component &) { panel.writeDialog(); }, CY)->setBounds(1640, 16, 100, 42);
        add<GlassButton>("PANEL", [this](juce::Component &) { if (onPanel) onPanel(); }, CY)->setBounds(1760, 16, 242, 42);
    }
    nHeader = parts.size();

    /* ---- row 1: the oscillators, the mixer, the two filters */
    const float Y1 = 92, H1 = 330;
    {
        float x = 18;
        card(x, Y1, 560, H1, "01", "VCO 1  VCO 2", CY);
        const int v1[6] = {P_V1_TUNE, P_V1_FINE, P_V1_TRISAW, P_V1_SQUARE, P_V1_PW, P_V1_METAL};
        const char *n1[6] = {"TUNE", "FINE", "TRI>SAW", "SQUARE", "PW", "METALIZER"};
        for (int i = 0; i < 6; i++)
            knob(x + 12 + 76.0f * (float)i, Y1 + 34, v1[i], n1[i], CY);
        tog(x + 12, Y1 + 122, 120, P_SYNC, "SYNC 1>2", CY);
        const int v2[7] = {P_V2_TUNE, P_V2_FINE, P_V2_TRISAW, P_V2_SQUARE, P_V2_PW, P_V2_SUB, P_FM};
        const char *n2[7] = {"TUNE 2", "FINE 2", "TRI>SAW", "SQUARE", "PW", "SUB", "FM 2>1"};
        for (int i = 0; i < 7; i++)
            knob(x + 12 + 76.0f * (float)i, Y1 + 162, v2[i], n2[i], CY);
    }
    {
        float x = 588;
        card(x, Y1, 360, H1, "02", "MIXER  NOISE", CY);
        const int lv[3] = {P_MX_V1, P_MX_V2, P_MX_N}, rt[3] = {P_RT_V1, P_RT_V2, P_RT_N};
        const char *ln[3] = {"VCO 1", "VCO 2", "NOISE"}, *rn[3] = {"ROUTE 1", "ROUTE 2", "ROUTE N"};
        for (int i = 0; i < 3; i++) {
            knob(x + 12 + 76.0f * (float)i, Y1 + 34, lv[i], ln[i], CY);
            knob(x + 12 + 76.0f * (float)i, Y1 + 134, rt[i], rn[i], CY);
        }
        knob(x + 240, Y1 + 34, P_N_COLOR, "COLOR", CY);
        knob(x + 240, Y1 + 134, P_PGM_VOL, "PGM VOL", CY);
    }
    {
        float x = 958;
        card(x, Y1, 520, H1, "03", "STEINER-PARKER", CY);
        { auto *fg = add<FilterGraph>(proc, P_S_CUT, P_S_RES, P_S_MODE, CY); fg->sd = [this](int q) { return panel.side(q); }; fg->setBounds((int)x + 12, (int)Y1 + 32, 496, 120); }
        const int k[5] = {P_S_CUT, P_S_RES, P_S_BRUTE, P_S_MODE, P_S_ENV};
        const char *n[5] = {"CUTOFF", "RESO", "BRUTE", "LP>HP>BP", "ENV AMT"};
        for (int i = 0; i < 5; i++)
            knob(x + 12 + 76.0f * (float)i, Y1 + 158, k[i], n[i], CY);
        knob(x + 12 + 76.0f * 5.0f, Y1 + 158, P_FFM_V2, "VCO2 FM", CY);
        knob(x + 12, Y1 + 240, P_SERPAR, "SER>PAR", CY);
        knob(x + 88, Y1 + 240, P_M_CUT, "MASTER", CY);
        knob(x + 164, Y1 + 240, P_KTRACK, "KEYTRACK", CY);
        knob(x + 240, Y1 + 240, P_S_LEVEL, "LEVEL", CY);
    }
    {
        float x = 1488;
        card(x, Y1, 514, H1, "04", "LADDER", CY);
        { auto *fg = add<FilterGraph>(proc, P_L_CUT, P_L_RES, -1, CY); fg->sd = [this](int q) { return panel.side(q); }; fg->setBounds((int)x + 12, (int)Y1 + 32, 490, 120); }
        const int k[5] = {P_L_CUT, P_L_RES, P_L_DISTO, P_L_ENV, P_FFM_N};
        const char *n[5] = {"CUTOFF", "RESO", "DISTO", "ENV AMT", "NOISE FM"};
        for (int i = 0; i < 5; i++)
            knob(x + 12 + 76.0f * (float)i, Y1 + 158, k[i], n[i], CY);
        knob(x + 12, Y1 + 240, P_L_LEVEL, "LEVEL", CY);
    }

    /* ---- row 2: the envelopes, the LFOs */
    const float Y2 = 436, H2 = 290;
    {
        float x = 18;
        card(x, Y2, 1000, H2, "05", "VCF ENV  VCA ENV  MOD ENV", AM);
        const int a[3] = {P_FE_ATT, P_AE_ATT, P_ME_ATT}, v[3] = {P_FE_VEL, P_AE_VEL, P_ME_DLY};
        const char *vn[3] = {"VCF VEL", "VCA VEL", "DELAY"};
        for (int e = 0; e < 3; e++) {
            auto *eg = add<EnvGraph>(proc, a[e], a[e] + 1, a[e] + 2, a[e] + 3, AM);
            eg->sd = [this](int p) { return panel.side(p); };
            eg->setBounds((int)x + 12 + 328 * e, (int)Y2 + 32, 316, 150);
            for (int i = 0; i < 4; i++)
                knob(x + 12 + 328.0f * (float)e + 62.0f * (float)i, Y2 + 192, a[e] + i, i == 0 ? "A" : i == 1 ? "D" : i == 2 ? "S" : "R", AM, 28.0f);
            knob(x + 12 + 328.0f * (float)e + 248.0f, Y2 + 192, v[e], vn[e], AM, 28.0f);
        }
    }
    {
        float x = 1028;
        card(x, Y2, 974, H2, "06", "LFO 1  LFO 2  LFO 3", AM);
        const int rp[3] = {P_L1_RATE, P_L2_RATE, P_L3_RATE}, sp[3] = {P_L1_PHASE, P_L2_FADE, P_L3_CURVE},
                  yp[3] = {P_LFO_SYNC, P_L2_SYNC, P_L3_SYNC};
        const char *sn[3] = {"PHASE", "FADE IN", "CURVE"};
        for (int l = 0; l < 3; l++) {
            const float lx = x + 12 + 320.0f * (float)l;
            knob(lx, Y2 + 40, rp[l], l == 0 ? "RATE 1" : l == 1 ? "RATE 2" : "RATE 3", AM);
            knob(lx + 76, Y2 + 40, sp[l], sn[l], AM);
            if (l < 2)
                list(lx + 160, Y2 + 64, 140, l ? P_L2_WAVE : P_L1_WAVE, "", AM);
            else
                knob(lx + 152, Y2 + 40, P_L3_SYM, "SYMMETRY", AM);
            tog(lx, Y2 + 150, 140, yp[l], "SYNC", AM);
            if (l < 2)
                list(lx + 150, Y2 + 150, 140, l == 0 ? P_L1_RETRIG : P_L2_MODE, "", AM);
            else {
                tog(lx + 150, Y2 + 150, 70, P_L3_RETRIG, "RETRIG", AM);
                tog(lx + 226, Y2 + 150, 70, P_L3_SINGLE, "SINGLE", AM);
                tog(lx, Y2 + 190, 140, P_L3_XL1, "x LFO 1", AM);
            }
        }
    }

    /* ---- row 3: the matrix, the effects, the player */
    const float Y3 = 740, H3 = 218;
    {
        float x = 18;
        card(x, Y3, 780, H3, "07", "MATRIX", PU);
        for (int i = 0; i < NMAT; i++) {
            /* (all 32 routes: four columns of eight) */
            const int cx = (int)(x + 10 + 192.0f * (float)(i / 8)), cy = (int)(Y3 + 32 + 23.0f * (float)(i % 8));
            add<SList>(P(P_MAT_S + i), "", PU)->setBounds(cx, cy, 66, 21);
            add<SList>(P(P_MAT_D + i), "", PU)->setBounds(cx + 68, cy, 66, 21);
            add<SList>(P(P_MAT_A + i), "", PU)->setBounds(cx + 136, cy, 52, 21);
        }
    }
    {
        float x = 808;
        card(x, Y3, 660, H3, "08", "DIST  MOD  DELAY  REVERB", PU);
        list(x + 12, Y3 + 36, 140, P_DIST_TYPE, "", PU);
        knob(x + 160, Y3 + 30, P_DIST_AMT, "DRIVE", PU, 28.0f);
        knob(x + 236, Y3 + 30, P_DIST_MIX, "MIX", PU, 28.0f);
        list(x + 330, Y3 + 36, 120, P_MOD_TYPE, "", PU);
        knob(x + 456, Y3 + 30, P_MOD_RATE, "RATE", PU, 28.0f);
        knob(x + 520, Y3 + 30, P_MOD_DEPTH, "DEPTH", PU, 28.0f);
        knob(x + 584, Y3 + 30, P_MOD_MIX, "MIX", PU, 28.0f);
        knob(x + 12, Y3 + 120, P_DLY_TIME, "TIME", PU, 28.0f);
        knob(x + 76, Y3 + 120, P_DLY_FB, "REGEN", PU, 28.0f);
        knob(x + 140, Y3 + 120, P_DLY_MIX, "DELAY", PU, 28.0f);
        list(x + 214, Y3 + 114, 80, P_DLY_TYPE, "", PU);
        tog(x + 214, Y3 + 146, 80, P_DLY_SYNC, "SYNC", PU);
        list(x + 214, Y3 + 190, 100, P_FX_MODE, "", PU);
        list(x + 586, Y3 + 190, 68, P_REV_TYPE, "", PU);
        knob(x + 330, Y3 + 120, P_REV_SIZE, "TIME", PU, 28.0f);
        knob(x + 394, Y3 + 120, P_REV_DAMP, "DAMP", PU, 28.0f);
        knob(x + 458, Y3 + 120, P_REV_MIX, "REVERB", PU, 28.0f);
        knob(x + 540, Y3 + 120, P_STEREO, "STEREO", PU, 28.0f);
    }
    {
        float x = 1478;
        card(x, Y3, 524, H3, "09", "PLAY", AM);
        knob(x + 12, Y3 + 30, P_MORPH, "MORPH", AM, 28.0f);
        knob(x + 76, Y3 + 30, P_GLIDE_RATE, "GLIDE", AM, 28.0f);
        knob(x + 140, Y3 + 30, P_VINTAGE, "DRIFT", AM, 28.0f);
        knob(x + 204, Y3 + 30, P_VCM, "VCM", AM, 28.0f);
        knob(x + 268, Y3 + 30, P_PB_RANGE, "BEND", AM, 28.0f);
        knob(x + 332, Y3 + 30, P_BPM, "TEMPO", AM, 28.0f);
        knob(x + 396, Y3 + 30, P_SPLIT_POINT, "SPLIT", AM, 28.0f);
        knob(x + 460, Y3 + 30, P_ARP_GATE, "GATE", AM, 28.0f);
        list(x + 12, Y3 + 192, 120, P_WHEEL_MODE, "", AM);
        list(x + 140, Y3 + 192, 120, P_MPH_MODE, "", AM);
        list(x + 268, Y3 + 192, 70, P_OCTAVE, "", AM);
        list(x + 12, Y3 + 120, 120, P_VOICES, "", AM);
        tog(x + 140, Y3 + 120, 100, P_UNISON, "UNISON", AM);
        list(x + 248, Y3 + 120, 120, P_UNI_VOICES, "", AM);
        tog(x + 376, Y3 + 120, 100, P_GLIDE, "GLIDE ON", AM);
        tog(x + 12, Y3 + 160, 80, P_ARP_ON, "ARP", AM);
        list(x + 100, Y3 + 160, 110, P_ARP_MODE, "", AM);
        list(x + 218, Y3 + 160, 90, P_DIVIDE, "", AM);
        list(x + 316, Y3 + 160, 50, P_ARP_OCT, "", AM);
        tog(x + 376, Y3 + 160, 100, P_SPLIT_1, "LOW SPLIT", AM);
    }
}

void StudioView::setSeq(bool on)
{
    seqMode = on;
    for (size_t i = nHeader; i < parts.size(); i++)
        parts[i]->setVisible(on ? parts[i].get() == seqGrid : parts[i].get() != seqGrid);
    repaint();
}

void StudioView::step(int d)
{
    const int n = proc.programCount();
    if (n > 0)
        panel.gotoProgram((juce::jlimit(0, n - 1, proc.getCurrentProgram()) + d + n) % n);
}

void StudioView::paint(juce::Graphics &g)
{
    /* the glass: dark, a little lighter in the middle, a faint diagonal sheen; the frames lit */
    g.setGradientFill(juce::ColourGradient(Colour(0xff17191c), (float)W * 0.5f, (float)H * 0.45f, Colour(0xff0a0b0d), 0.0f, 0.0f, true));
    g.fillAll();
    {
        juce::Path sheen;
        sheen.startNewSubPath(1250.0f, 0.0f); sheen.lineTo(1340.0f, 0.0f); sheen.lineTo(1110.0f, (float)H); sheen.lineTo(1020.0f, (float)H); sheen.closeSubPath();
        g.setColour(juce::Colours::white.withAlpha(0.018f));
        g.fillPath(sheen);
    }
    if (seqMode)
        {}
    else
        for (auto &c : cards)
            frame(g, c.r, c.title, c.c);
    dotText(g, "BRUTKASTEN", juce::Rectangle<float>(22, 14, 380, 24), 21.0f, AM, juce::Justification::centredLeft);
    dotText(g, panel.editB ? "MORPHING POLYSYNTH / STUDIO / EDIT B" : "MORPHING POLYSYNTH / STUDIO / EDIT A", juce::Rectangle<float>(24, 46, 300, 12), 10.0f, CY, juce::Justification::centredLeft, false);
    dotText(g, "SWTDR34MZ", juce::Rectangle<float>((float)W - 140, (float)H - 11, 124, 9), 8.0f, CY, juce::Justification::centredRight, false);
}
