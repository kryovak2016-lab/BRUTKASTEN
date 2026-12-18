/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BRUTKASTEN; the panel's frame from F1VE) */
#include "PluginEditor.h"
#include "BrkParts.h"
#include "SwtdMidiLearn.h"
#include "SwtdPresets.h"
#include "PanelDialog.h"
#include "PatchFolderIO.h"
#include "WindowSize.h"
#include "StudioView.h"
#include "ui/P6Parts.h"
#include "ui/Render.h"

using namespace f5ui;
using namespace f5;
using Panel = BrkPanel;

namespace
{
constexpr float KD = 70.0f;                      /* a knob's size (with its scale) */
constexpr float BW = 30.0f, BH = 17.0f;          /* a button's cap (the OB-6's small oblong keys) */
constexpr float LS = 11.0f;                      /* the legends' size */
constexpr double SHOW_FOR = 1.6;                 /* a touched control's value on the display: seconds */

/* ------------------------------------------------------------------------- a right click --- */
/* a right click on a control: the host's own menu for its parameter (MIDI learn, automation, ...), as the DAW offers
 * it; the value never changes. True: it was a right click (the control does nothing else with it). */
static bool hostMenu(juce::Component &c, const juce::MouseEvent &e, juce::RangedAudioParameter *p)
{
    return swtd::MidiLearn::showMenu(c, e, p);   /* MIDI Learn / Forget MIDI, then the host's menu */
}

/* ------------------------------------------------------------------------------- a knob --- */
/* a parameter's knob (target: which, now: the LFO chosen), or an endless encoder (onTurn, or a parameter stepped) */
class Knob : public juce::Component, public Panel::Live
{
public:
    using Target = std::function<juce::RangedAudioParameter *()>;
    Knob(Panel &p, Target t, std::function<void(juce::RangedAudioParameter *)> touched, KnobKind k = KnobKind::pot)
        : panel(p), target(std::move(t)), onTouch(std::move(touched)), kind(k), shownKind(k), bodyKind(k)
    {
    }
    Knob(Panel &p, std::function<void(int)> turn)
        : panel(p), onTurn(std::move(turn)), kind(KnobKind::encoder), shownKind(KnobKind::encoder), bodyKind(KnobKind::pot)
    {
        shownPos = 0.5f;                         /* (an endless encoder: its dot at the top) */
    }
    bool stepped = false;                        /* an encoder bound to a parameter: each detent one step */
    bool wing = false;                           /* (the pointer knob: RANGE, WAVEFORM) */
    bool big = false;                            /* (the large knob: MORPH) */
    bool petrol = false;                         /* (the filters' cutoffs, as on the PolyBrute) */
    int bodySkin = -1;

    /* the knob's cap (its body is rendered into the panel's picture, PROBLEM 6's way): 68 % of its square */
    juce::Rectangle<float> cap() const
    {
        auto r = getLocalBounds().toFloat();
        float d = juce::jmin(r.getWidth(), r.getHeight()) * 0.68f;
        return r.withSizeKeepingCentre(d, d);
    }
    bool scaled() const { return kind != KnobKind::encoder && kind != KnobKind::plain; }
    bool bipolarNow() const { return shownKind == KnobKind::bipolar; }
    void paint(juce::Graphics &g) override
    {
        /* the PolyBrute's knob: its body (all that does not turn) drawn once at this size and skin, the white line on it */
        const float pos = juce::jlimit(0.0f, 1.0f, shownPos), ang = -2.36f + pos * 4.72f;
        const float sc = juce::jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (!body.isValid() || bodyScale != sc || bodySkin != panel.skin) {
            bodyScale = sc;
            bodySkin = panel.skin;
            body = juce::Image(juce::Image::ARGB, juce::jmax(1, (int)std::ceil(getWidth() * sc)), juce::jmax(1, (int)std::ceil(getHeight() * sc)), true,
                               juce::SoftwareImageType());
            juce::Graphics bg(body);
            bg.addTransform(juce::AffineTransform::scale(sc));
            pbk::knobBody(bg, cap(), 1 + getX() * 7 + getY() * 131, petrol, big, panel.skin, scaled());
        }
        g.drawImage(body, getLocalBounds().toFloat());
        pbk::knobPointer(g, cap(), ang, big);
    }
    void poll() override
    {
        if (!target)
            return;
        auto *p = target();
        float pos = p ? p->getValue() : 0.0f;
        KnobKind k = kind;
        if (kind == KnobKind::pot)
            if (auto *ip = dynamic_cast<juce::AudioParameterInt *>(p))
                k = ip->getRange().getStart() < 0 ? KnobKind::bipolar : KnobKind::pot;
        if (pos != shownPos || k != shownKind) {
            shownPos = pos;
            shownKind = k;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        rightClick = hostMenu(*this, e, target ? target() : nullptr);
        if (rightClick)
            return;
        startY = e.position.y;
        acc = 0.0f;
        if (!target)
            return;
        if (auto *p = target()) {
            startV = p->getValue();
            p->beginChangeGesture();
            if (onTouch)
                onTouch(p);
        }
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (rightClick || e.mods.isPopupMenu())   /* (a right drag turns nothing) */
            return;
        float dy = startY - e.position.y;
        bool fine = e.mods.isShiftDown();
        if (!target || stepped) {
            float step = fine ? 14.0f : 7.0f;
            int n = (int)((dy - acc) / step);
            if (n != 0) {
                acc += (float)n * step;
                turn(n);
            }
            return;
        }
        auto *p = target();
        if (!p)
            return;
        if (auto *ip = dynamic_cast<juce::AudioParameterInt *>(p)) {
            int lo = ip->getRange().getStart(), hi = ip->getRange().getEnd(), range = hi - lo;
            if (range <= 40) {                       /* a few values: a step every so many pixels */
                float px = juce::jlimit(3.0f, 18.0f, 200.0f / (float)juce::jmax(1, range)) * (fine ? 3.0f : 1.0f);
                int v0 = (int)std::lround(p->convertFrom0to1(startV));
                set(p, juce::jlimit(lo, hi, v0 + (int)std::lround(dy / px)));
            } else {                                 /* many: the travel in 220 pixels (fine: 900) */
                float v = juce::jlimit(0.0f, 1.0f, startV + dy / (fine ? 900.0f : 220.0f));
                set(p, (int)std::lround(p->convertFrom0to1(v)));
            }
        } else                                       /* a continuous one (VOLUME): its travel in 220 pixels */
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, startV + dy / (fine ? 900.0f : 220.0f)));
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (rightClick) {
            rightClick = false;
            return;
        }
        if (target && !stepped)
            if (auto *p = target())
                p->endChangeGesture();
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        int d = w.deltaY > 0 ? 1 : w.deltaY < 0 ? -1 : 0;
        if (d == 0)
            return;
        if (!target || stepped) {
            turn(d);
            return;
        }
        if (auto *p = target()) {
            if (onTouch)
                onTouch(p);
            if (auto *ip = dynamic_cast<juce::AudioParameterInt *>(p)) {
                int range = ip->getRange().getEnd() - ip->getRange().getStart();
                int step = range > 300 ? 8 : 1;
                p->beginChangeGesture();
                set(p, juce::jlimit(ip->getRange().getStart(), ip->getRange().getEnd(), ip->get() + d * step));
                p->endChangeGesture();
            } else {
                p->beginChangeGesture();
                p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->getValue() + (float)d * 0.01f));
                p->endChangeGesture();
            }
        }
    }
    void mouseDoubleClick(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu() || !target || stepped)
            return;
        if (auto *p = target()) {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->getDefaultValue());
            p->endChangeGesture();
        }
    }

private:
    void turn(int n)
    {
        if (onTurn) {
            onTurn(n);
            return;
        }
        if (auto *p = target())
            if (auto *ip = dynamic_cast<juce::AudioParameterInt *>(p)) {
                if (onTouch)
                    onTouch(p);
                p->beginChangeGesture();
                set(p, juce::jlimit(ip->getRange().getStart(), ip->getRange().getEnd(), ip->get() + n));
                p->endChangeGesture();
            }
    }
    void set(juce::RangedAudioParameter *p, int v) { p->setValueNotifyingHost(p->convertTo0to1((float)v)); }
    Panel &panel;
    Target target;
    std::function<void(juce::RangedAudioParameter *)> onTouch;
    std::function<void(int)> onTurn;
    KnobKind kind, shownKind, bodyKind;
    float shownPos = -1.0f, startY = 0.0f, acc = 0.0f, bodyScale = 0.0f, startV = 0.0f;
    bool rightClick = false;
    juce::Image body;
public:
    /* the tooltip's parameter (SwtdHelp.h): as the host's right-click menu has it */
    swtd::Found tip() { swtd::Found f; f.param = target ? target() : nullptr; return f; }
};

/* ------------------------------------------------------------------------------ a button --- */
/* most keys sit straight in their holes; about every third or fourth one a hair turned or aside, now and then one pressed
   in a little deeper (from where it is on the panel: the same every time) */
struct Pose {
    float ang, dx, dy;
    bool sunk;
};
static Pose poseOf(int x, int y)
{
    juce::Random r(x * 7919 + y * 104729 + 17);
    Pose p;
    /* every one a hair off (a fraction of a degree, under a pixel), now and then one a little more */
    const float odd = r.nextInt(7) < 2 ? 1.8f : 1.0f;
    p.ang = (r.nextFloat() - 0.5f) * 0.022f * odd;
    p.dx = (r.nextFloat() - 0.5f) * 1.1f * odd;
    p.dy = (r.nextFloat() - 0.5f) * 0.8f * odd;
    p.sunk = r.nextFloat() < 0.12f;
    return p;
}
class Btn : public juce::Component, public Panel::Live
{
public:
    Btn(std::function<void()> press, std::function<bool()> on) : onPress(std::move(press)), isOn(std::move(on))
    {
        setRepaintsOnMouseActivity(true);
    }
    std::function<juce::RangedAudioParameter *()> param;   /* the parameter it sets (none: a function key) */
    float fw = BW, fh = BH;                                /* its key's size (PROGRAM SELECT's are small and square) */
    bool key = false;                                     /* a program key (0-9): PROBLEM 6's stepped key with its LED */
    int style = 0;                                        /* 0 a black key, 1 the chorus's yellow, 2 a red key, 3 a red pad */
    juce::Colour glow;                                    /* (lit: its colour; none: the panel's cyan) */
    juce::Rectangle<float> cap() const { return getLocalBounds().toFloat().withSizeKeepingCentre(fw, fh); }
    void paint(juce::Graphics &g) override
    {
        if (key) {   /* (PROBLEM 6's tall stepped key, its LED in the top; it sits its own way by itself) */
            p6p::drawStepKey(g, cap(), juce::Colour(0xff1d1e21), lit, true, down, isMouseOver());
            return;
        }
        const Pose ps = poseOf(getX(), getY());
        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(juce::AffineTransform::rotation(ps.ang, cap().getCentreX(), cap().getCentreY()).translated(ps.dx, ps.dy));
        if (style == 1) {
            pony::yellowKey(g, cap(), down || ps.sunk, getX() + getY());
            return;
        }
        if (style >= 2) {
            pony::redKey(g, cap(), lit, down, style == 3, getX() * 3 + getY(), glow);
            return;
        }
        p6p::drawButtonLight(g, cap(), lit, down || ps.sunk, isMouseOver());   /* (its body is in the panel's picture) */
    }
    bool hitTest(int x, int y) override
    {
        return cap().expanded(5.0f, 5.0f).contains((float)x, (float)y);
    }
    void poll() override
    {
        bool l = isOn ? isOn() : false;
        if (l != lit) {
            lit = l;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(*this, e, param ? param() : nullptr))
            return;
        down = true;
        repaint();
        if (onPress)
            onPress();
        poll();
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (!down)
            return;
        down = false;
        repaint();
    }

private:
    std::function<void()> onPress;
    std::function<bool()> isOn;
    bool lit = false, down = false;
public:
    /* the tooltip's parameter (SwtdHelp.h): as the host's right-click menu has it */
    swtd::Found tip() { swtd::Found f; f.param = param ? param() : nullptr; return f; }
};

/* ----------------------------------------------------------------------------- LEDs --- */
class Leds : public juce::Component, public Panel::Live
{
public:
    Leds(std::vector<juce::Point<float>> at, std::function<float(int)> level, std::function<void(int)> pick = {})
        : pts(std::move(at)), level(std::move(level)), pick(std::move(pick)), shown(pts.size(), -1.0f)
    {
    }
    std::function<juce::RangedAudioParameter *()> param;   /* the parameter it chooses (none: it only shows) */
    bool yellow = false;                                  /* (the sequencer's page lamps) */
    const std::vector<juce::Point<float>> &points() const { return pts; }   /* (in the panel's units) */
    void moveBy(float dy)                                   /* (its LEDs with it: they are kept in the panel's places) */
    {
        for (auto &q : pts)
            q.y += dy;
        setTopLeftPosition(getX(), getY() + (int)std::lround(dy));
    }
    void paint(juce::Graphics &g) override
    {
        for (size_t i = 0; i < pts.size(); i++) {
            auto c = pts[i] - getPosition().toFloat();
            pony::led(g, juce::Rectangle<float>(yellow ? 30.0f : 22.0f, yellow ? 30.0f : 22.0f).withCentre(c), juce::Colour(0xff3fe6ff), shown[i], yellow);   /* (every lamp cyan: the one light colour) */
        }
    }
    void poll() override
    {
        bool ch = false;
        for (size_t i = 0; i < pts.size(); i++) {
            float v = std::round(juce::jlimit(0.0f, 1.0f, level((int)i)) * 16.0f) / 16.0f;
            if (v != shown[i]) {
                shown[i] = v;
                ch = true;
            }
        }
        if (ch)
            repaint();
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(*this, e, param ? param() : nullptr) || !pick)
            return;
        float best = 1e9f;
        int bi = 0;
        for (size_t i = 0; i < pts.size(); i++) {
            float d = (pts[i] - getPosition().toFloat()).getDistanceFrom(e.position);
            if (d < best) {
                best = d;
                bi = (int)i;
            }
        }
        pick(bi);
    }
    void fit()
    {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;   /* (a union of empty rectangles stays empty: by hand) */
        for (auto &p : pts) {
            x0 = juce::jmin(x0, p.x);
            y0 = juce::jmin(y0, p.y);
            x1 = juce::jmax(x1, p.x);
            y1 = juce::jmax(y1, p.y);
        }
        setBounds(juce::Rectangle<float>(x0, y0, x1 - x0, y1 - y0).expanded(16.0f).toNearestInt());
    }

private:
    std::vector<juce::Point<float>> pts;
    std::function<float(int)> level;
    std::function<void(int)> pick;
    std::vector<float> shown;
public:
    /* the tooltip's parameter (SwtdHelp.h): as the host's right-click menu has it */
    swtd::Found tip() { swtd::Found f; f.param = param ? param() : nullptr; return f; }
};

/* --------------------------------------------------------------------- the program display --- */
class Seg : public juce::Component, public Panel::Live
{
public:
    Seg(Panel &p, std::function<juce::String()> what = {}, int digits = 3) : panel(p), custom(std::move(what)), n(digits) {}
    void poll() override
    {
        juce::String s = text();
        if (s != last) {
            last = s;
            repaint();
        }
    }
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(4.0f);
        p6p::drawSegWindow(g, r);
        p6p::drawSegText(g, r.reduced(3.0f, 2.0f), last.upToFirstOccurrenceOf(".", false, false), n);
        p6p::drawSegGlass(g, r);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (!custom && !e.mods.isPopupMenu())
            panel.programMenu(getScreenBounds());
    }

private:
    juce::String text() const
    {
        if (custom)
            return custom();
        int pr = panel.proc.getCurrentProgram();
        bool fac = pr < NFACTORY;
        int idx = fac ? pr : pr - NFACTORY;
        /* as the OB-6 counts: three digits from 000 (the factory), yours from 100 */
        juce::String s = juce::String(fac ? idx : 100 + idx).paddedLeft('0', 3);
        return s + (panel.proc.edited() ? "." : "");
    }
    Panel &panel;
    std::function<juce::String()> custom;
    int n = 3;
    juce::String last;
};
/* --------------------------------------------------------------------- rocker and slide switches --- */
/* a parameter's switch: a coloured rocker (the Poly D's) or a black slide; a click steps it (a rocker of three: the
   side clicked), the host's menu on a right click */
class Rocker : public juce::Component, public Panel::Live
{
public:
    Rocker(Panel &p, int prm, juce::Colour c, int positions, bool vert, bool slider = false)
        : panel(p), param(prm), colour(c), n(positions), vertical(vert), slideSw(slider)
    {
        setRepaintsOnMouseActivity(true);
    }
    juce::Rectangle<float> cap() const { return getLocalBounds().toFloat().reduced(4.0f); }
    void paint(juce::Graphics &g) override
    {
        int lo = PARAMS[param].lo;
        int pos = juce::jlimit(0, n - 1, shown - lo);
        if (invert)
            pos = n - 1 - pos;
        if (slideSw)
            pony::slide(g, cap(), n, pos, vertical);
        else {
            const Pose ps = poseOf(getX() + 3, getY() + 5);
            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::rotation(ps.ang, cap().getCentreX(), cap().getCentreY()).translated(ps.dx, ps.dy));
            pony::rocker(g, cap(), colour, n, n == 2 ? 1 - pos : pos, vertical, getX() + getY() * 3, isMouseOver());
        }
    }
    void poll() override
    {
        int v = panel.proc.value(param);
        if (v != shown) {
            shown = v;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(*this, e, panel.proc.param(param)))
            return;
        int lo = PARAMS[param].lo, v = panel.proc.value(param) - lo;
        if (n == 2)
            v = 1 - v;
        else {
            float t = vertical ? e.position.y / (float)getHeight() : e.position.x / (float)getWidth();
            v = juce::jlimit(0, n - 1, (int)(t * (float)n));
            if (invert)
                v = n - 1 - v;
        }
        panel.proc.setValue(param, lo + v);
        panel.touch(param);
        poll();
    }
    swtd::Found tip() { swtd::Found f; f.param = panel.proc.param(param); return f; }
    bool invert = false;                         /* (a vertical TRANSPOSE: UP at the top) */

private:
    Panel &panel;
    int param;
    juce::Colour colour;
    int n;
    bool vertical, slideSw;
    int shown = -99;
};

/* ------------------------------------------------------------------------------- the wheels --- */
/* PITCH (back to the middle when let go) and MOD: as MIDI from the panel, as a keyboard's wheels would send it */
class Wheel : public juce::Component, public Panel::Live
{
public:
    Wheel(Panel &p, bool pitchWheel) : panel(p), pitch(pitchWheel) { pos = pitch ? 0.5f : 0.0f; }
    void paint(juce::Graphics &g) override { pony::wheel(g, getLocalBounds().toFloat().reduced(2.0f), pos); }
    void poll() override {}
    void mouseDown(const juce::MouseEvent &e) override { startY = e.position.y; start = pos; }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        set(juce::jlimit(0.0f, 1.0f, start + (startY - e.position.y) / (float)getHeight()));
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (pitch)
            set(0.5f);
    }

private:
    void set(float v)
    {
        if (v == pos)
            return;
        pos = v;
        repaint();
        auto m = pitch ? juce::MidiMessage::pitchWheel(1, juce::jlimit(0, 16383, (int)std::lround(v * 16383.0f)))
                       : juce::MidiMessage::controllerEvent(1, 1, juce::jlimit(0, 127, (int)std::lround(v * 127.0f)));
        m.setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001);
        panel.proc.uiMidi.addMessageToQueue(m);
    }
    Panel &panel;
    bool pitch;
    float pos = 0.0f, start = 0.0f, startY = 0.0f;
};
/* ---------------------------------------------------------------------- an envelope fader --- */
class Fader : public juce::Component, public Panel::Live
{
public:
    Fader(Panel &pn, std::function<juce::RangedAudioParameter *()> t, std::function<void(juce::RangedAudioParameter *)> touch)
        : panel(pn), target(std::move(t)), onTouch(std::move(touch)) {}
    juce::Rectangle<float> track() const { return getLocalBounds().toFloat().reduced(0.0f, 10.0f); }
    void paint(juce::Graphics &g) override { pbk::faderCap(g, track(), shown, getX() * 13 + getY()); }
    void poll() override
    {
        auto *p = target();
        float v = p ? p->getValue() : 0.0f;
        if (v != shown) {
            shown = v;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        rightClick = hostMenu(*this, e, target());
        if (rightClick)
            return;
        if (auto *p = target()) {
            p->beginChangeGesture();
            if (onTouch)
                onTouch(p);
            startV = p->getValue();
            startY = e.position.y;
        }
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (rightClick)
            return;
        if (auto *p = target())
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, startV + (startY - e.position.y) / (track().getHeight() * (e.mods.isShiftDown() ? 4.0f : 1.0f))));
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (!rightClick)
            if (auto *p = target())
                p->endChangeGesture();
        rightClick = false;
    }
    void mouseDoubleClick(const juce::MouseEvent &) override
    {
        if (auto *p = target()) {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->getDefaultValue());
            p->endChangeGesture();
        }
    }
    swtd::Found tip() { swtd::Found f; f.param = target(); return f; }

private:
    Panel &panel;
    std::function<juce::RangedAudioParameter *()> target;
    std::function<void(juce::RangedAudioParameter *)> onTouch;
    float shown = -1.0f, startV = 0.0f, startY = 0.0f;
    bool rightClick = false;
};

/* ------------------------------------------------------------------- MORPHÉE, the RIBBON --- */
/* MORPHÉE: the black glass plate; where the finger is sets X and Y, pressing (holding the mouse) brings Z up, letting go
 * lets Z fall; the wheel sets Z by hand. A cyan light where it is touched */
class Morphee : public juce::Component, public Panel::Live, private juce::Timer
{
public:
    explicit Morphee(Panel &pn) : panel(pn) {}
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat().reduced(2.0f);
        g.setColour(Colours::black.withAlpha(0.45f));
        g.fillRoundedRectangle(r.translated(2.0f, 3.0f), 6.0f);
        ColourGradient gl(Colour(0xff1a1b1d), r.getX(), r.getY(), Colour(0xff050506), r.getRight(), r.getBottom(), false);
        g.setGradientFill(gl);
        g.fillRoundedRectangle(r, 6.0f);
        /* the glass: a soft reflection of the lamp up left, faint dust at the edge */
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.09f), r.getX(), r.getY(), Colours::white.withAlpha(0.0f), r.getX() + r.getWidth() * 0.55f, r.getY() + r.getHeight() * 0.5f, false));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(Colours::white.withAlpha(0.16f));
        g.drawRoundedRectangle(r, 6.0f, 1.0f);
        float x = (float)panel.proc.value(P_MPH_X) / 127.0f, y = (float)panel.proc.value(P_MPH_Y) / 127.0f, z = (float)panel.proc.value(P_MPH_Z) / 127.0f;
        Point<float> p(r.getX() + 8.0f + x * (r.getWidth() - 16.0f), r.getBottom() - 8.0f - y * (r.getHeight() - 16.0f));
        const Colour cy(0xff3fe8ff);
        float rad = 14.0f + 26.0f * z;
        g.setGradientFill(ColourGradient(cy.withAlpha(0.20f + 0.55f * z), p.x, p.y, cy.withAlpha(0.0f), p.x + rad, p.y, true));
        g.fillEllipse(Rectangle<float>(rad * 2.0f, rad * 2.0f).withCentre(p));
        g.setColour(cy.withAlpha(0.55f + 0.45f * z));
        g.fillEllipse(Rectangle<float>(5.0f, 5.0f).withCentre(p));
    }
    void poll() override
    {
        int h = panel.proc.value(P_MPH_X) | (panel.proc.value(P_MPH_Y) << 8) | (panel.proc.value(P_MPH_Z) << 16);
        if (h != shown) {
            shown = h;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        pressed = true;
        set(e.position);
        startTimerHz(60);
    }
    void mouseDrag(const juce::MouseEvent &e) override { set(e.position); }
    void mouseUp(const juce::MouseEvent &) override { pressed = false; }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        panel.proc.setValue(P_MPH_Z, juce::jlimit(0, 127, panel.proc.value(P_MPH_Z) + (w.deltaY > 0 ? 6 : -6)));
    }

private:
    void set(juce::Point<float> p)
    {
        auto r = getLocalBounds().toFloat().reduced(10.0f);
        panel.proc.setValue(P_MPH_X, juce::jlimit(0, 127, (int)std::lround((p.x - r.getX()) / r.getWidth() * 127.0f)));
        panel.proc.setValue(P_MPH_Y, juce::jlimit(0, 127, (int)std::lround((r.getBottom() - p.y) / r.getHeight() * 127.0f)));
        panel.touch(P_MPH_X);
    }
    void timerCallback() override   /* (Z: up while pressed, down after, both over about a third of a second) */
    {
        int z = panel.proc.value(P_MPH_Z), t = pressed ? 127 : 0;
        if (z == t) {
            if (!pressed)
                stopTimer();
            return;
        }
        panel.proc.setValue(P_MPH_Z, z < t ? juce::jmin(t, z + 8) : juce::jmax(t, z - 8));
    }
    Panel &panel;
    int shown = -1;
    bool pressed = false;
};

class Ribbon : public juce::Component, public Panel::Live
{
public:
    explicit Ribbon(Panel &pn) : panel(pn) {}
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(Colour(0xff0b0b0c));
        g.fillRoundedRectangle(r, 3.0f);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.08f), r.getX(), r.getY(), Colours::white.withAlpha(0.0f), r.getX(), r.getCentreY(), false));
        g.fillRoundedRectangle(r, 3.0f);
        g.setColour(Colours::white.withAlpha(0.14f));
        g.drawRoundedRectangle(r, 3.0f, 0.9f);
        float v = (float)panel.proc.value(P_RIBBON) / 127.0f;
        float x = r.getX() + 4.0f + v * (r.getWidth() - 8.0f);
        const Colour cy(0xff3fe8ff);
        g.setGradientFill(ColourGradient(cy.withAlpha(0.45f), x, r.getCentreY(), cy.withAlpha(0.0f), x + 18.0f, r.getCentreY(), true));
        g.fillEllipse(Rectangle<float>(36.0f, r.getHeight()).withCentre({x, r.getCentreY()}));
        g.setColour(cy);
        g.fillRect(Rectangle<float>(2.0f, r.getHeight() - 6.0f).withCentre({x, r.getCentreY()}));
    }
    void poll() override
    {
        int v = panel.proc.value(P_RIBBON);
        if (v != shown) {
            shown = v;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override { set(e.position.x); }
    void mouseDrag(const juce::MouseEvent &e) override { set(e.position.x); }
    void mouseUp(const juce::MouseEvent &) override { panel.proc.setValue(P_RIBBON, 64); }   /* (let go: back to the middle) */

private:
    void set(float x)
    {
        auto r = getLocalBounds().toFloat().reduced(4.0f, 0.0f);
        panel.proc.setValue(P_RIBBON, juce::jlimit(0, 127, (int)std::lround((x - r.getX()) / r.getWidth() * 127.0f)));
        panel.touch(P_RIBBON);
    }
    Panel &panel;
    int shown = -1;
};

/* ------------------------------------------------------------------------ the MATRIX list --- */
/* the twelve slots on a small display behind glass: SOURCE, DESTINATION, AMOUNT; the chosen slot lit (a click chooses
 * it; the three knobs under it turn it) */
class MatrixView : public juce::Component, public Panel::Live
{
public:
    explicit MatrixView(Panel &pn) : panel(pn) {}
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat();
        g.setColour(Colour(0xff030405));
        g.fillRoundedRectangle(r, 3.0f);
        auto in = r.reduced(6.0f, 4.0f);
        const float rh = in.getHeight() / (float)NMAT;
        const Colour on(0xff3fe8ff), dim(0xff1d6f7c);
        for (int i = 0; i < NMAT; i++) {
            auto row = Rectangle<float>(in.getX(), in.getY() + rh * (float)i, in.getWidth(), rh);
            const int s = panel.proc.value(panel.side(P_MAT_S + i)), d = panel.proc.value(panel.side(P_MAT_D + i)), a = panel.proc.value(panel.side(P_MAT_A + i));
            const bool sel = i == panel.matSel, used = s != MS_OFF && d != MD_OFF;
            if (sel) {
                g.setColour(on.withAlpha(0.16f));
                g.fillRect(row);
            }
            g.setColour(sel ? on : used ? dim.brighter(0.5f) : dim.withAlpha(0.6f));
            g.setFont(font(Face::mono, jmin(12.5f, rh * 0.9f)));
            g.drawText(String(i + 1).paddedLeft('0', 2), row.withWidth(22.0f), Justification::centredLeft, false);
            g.drawText(String(MATSRC_NAME[jlimit(0, NMATSRC - 1, s)]).toUpperCase(), row.withTrimmedLeft(24.0f).withWidth(in.getWidth() * 0.40f), Justification::centredLeft, true);
            g.drawText(String(MATDST_NAME[jlimit(0, NMATDST - 1, d)]).toUpperCase(), row.withTrimmedLeft(24.0f + in.getWidth() * 0.40f).withWidth(in.getWidth() * 0.40f), Justification::centredLeft, true);
            g.drawText(a > 0 ? "+" + String(a) : String(a), row, Justification::centredRight, false);
        }
        /* the glass over it: a soft reflection, darker at the bottom */
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.07f), r.getX(), r.getY(), Colours::white.withAlpha(0.0f), r.getX() + r.getWidth() * 0.5f, r.getY() + r.getHeight() * 0.45f, false));
        g.fillRoundedRectangle(r, 3.0f);
    }
    void poll() override
    {
        uint32_t h = (uint32_t)panel.matSel * 2654435761u + (panel.editB ? 7u : 0u);
        for (int i = 0; i < NMAT * 3; i++)
            h = h * 31u + (uint32_t)panel.proc.value(panel.side(P_MAT_S + i));
        if (h != shown) {
            shown = h;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        auto in = getLocalBounds().toFloat().reduced(6.0f, 4.0f);
        panel.matSel = juce::jlimit(0, NMAT - 1, (int)((e.position.y - in.getY()) / (in.getHeight() / (float)NMAT)));
        panel.touch(P_MAT_D + panel.matSel);
        repaint();
    }

private:
    Panel &panel;
    uint32_t shown = 0;
};
} // namespace

/* ---------------------------------------------------------------------------------- OLED --- */
class Oled : public juce::Component, public Panel::Live
{
public:
    explicit Oled(Panel &p) : panel(p) {}
    void paintWarm(juce::Graphics &g)
    {
        /* the warm-up, as on a cold synth just switched on: WARMING UP with steam either side, a cursor across */
        using namespace juce;
        const float w = panel.proc.warmNow.load();
        if (w <= 0.0f || panel.page != Panel::P_HOME)
            return;
        auto r = getLocalBounds().toFloat().reduced(7.0f, 5.0f);
        auto band = r.removeFromBottom(24.0f);
        g.setColour(Colours::black);
        g.fillRect(band.expanded(2.0f, 1.0f));
        const float t = (float)(Time::getMillisecondCounterHiRes() * 0.001);
        auto f = font(Face::mono, 10.5f);
        g.setFont(f);
        g.setColour(col::oled);
        auto txt = band.removeFromTop(13.0f);
        g.drawText("WARMING UP", txt, Justification::centred, false);
        for (int side = 0; side < 2; side++) {   /* the steam: three wisps rising and wavering, as over a hot cup */
            float cx = side == 0 ? txt.getX() + 12.0f : txt.getRight() - 12.0f;
            for (int k = 0; k < 3; k++) {
                Path p;
                float x0 = cx + (float)(k - 1) * 4.0f, y0 = txt.getBottom();
                p.startNewSubPath(x0, y0);
                for (int j = 1; j <= 8; j++) {
                    float yy = y0 - (float)j * 1.4f;
                    p.lineTo(x0 + 1.4f * std::sin(t * 3.0f + (float)j * 0.9f + (float)k * 2.1f), yy);
                }
                g.setColour(col::oled.withAlpha(0.35f + 0.25f * std::sin(t * 2.0f + (float)k)));
                g.strokePath(p, PathStrokeType(0.9f));
            }
        }
        auto bar = band.reduced(6.0f, 3.5f);
        g.setColour(col::oledDim);
        g.drawRect(bar, 0.8f);
        g.setColour(col::oled);
        g.fillRect(bar.reduced(1.5f).withWidth((bar.getWidth() - 3.0f) * (1.0f - w)));
    }
    void poll() override
    {
        if (panel.proc.warmNow.load() > 0.0f || warmShown) {
            warmShown = panel.proc.warmNow.load() > 0.0f;
            repaint();
        }
        juce::String s = signature();
        if (s != last) {
            last = s;
            repaint();
        }
    }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat();
        g.setColour(Colour(0xff000000));
        g.fillRoundedRectangle(r, 2.0f);
        auto in = r.reduced(7.0f, 5.0f);
        auto &proc = panel.proc;
        auto mono = [&](float h) { return font(Face::mono, h); };
        auto sans = [&](float h) { return font(Face::label, h); };
        bool transient = Time::getMillisecondCounterHiRes() * 0.001 - panel.shownAt < SHOW_FOR;
        auto page = panel.page;
        if (page == Panel::P_HOME && panel.msg.isNotEmpty() && transient) {
            g.setColour(col::oled);
            g.setFont(sans(15.0f));
            g.drawFittedText(panel.msg, in.toNearestInt(), Justification::centred, 3, 0.8f);
            return;
        }
        if (page == Panel::P_HOME) {
            /* the corners: BPM, CLK DIVIDE; ARP, EFFECT; the program large between */
            g.setColour(col::oledDim);
            g.setFont(sans(10.5f));
            g.drawText("BPM", in.withHeight(12.0f), Justification::centredLeft, false);
            g.drawText("VALUE", in.withHeight(12.0f), Justification::centredRight, false);
            g.setColour(col::oled);
            g.setFont(mono(14.0f));
            auto row2 = in.withTrimmedTop(12.0f).withHeight(15.0f);
            g.drawText(String((int)std::lround(proc.bpmNow.load())), row2, Justification::centredLeft, false);
            g.drawText(DIVIDE_NAME[jlimit(0, NDIVIDE - 1, proc.value(P_DIVIDE))], row2, Justification::centredRight, false);
            auto mid = in.withTrimmedTop(30.0f).withTrimmedBottom(30.0f);
            if (panel.shownParam >= 0 || panel.shownGlobal) {
                String n, v;
                what(n, v);
                if (false) {
                } else if (transient) {
                    g.setFont(sans(12.5f));
                    g.drawText(n, mid.removeFromTop(14.0f), Justification::centred, true);
                    g.setFont(sans(v.length() > 11 ? 16.0f : 21.0f));
                    g.drawFittedText(v, mid.toNearestInt(), Justification::centred, 1, 0.6f);
                } else
                    nameAndScope(g, mid);
            } else
                nameAndScope(g, mid);
            auto bot = in.withTrimmedTop(in.getHeight() - 28.0f);
            g.setFont(mono(13.0f));
            g.setColour(proc.value(P_ARP_ON) ? col::oled : col::oledDim);
            g.drawText(PARAMS[P_ARP_MODE].choice[jlimit(0, NARPMODE - 1, proc.value(P_ARP_MODE))], bot.withHeight(15.0f), Justification::centredLeft, false);
            g.setColour(col::oled);
            {
                String mt = String(proc.value(P_VOICES) == VC_24 ? "24" : "12") + (proc.value(P_UNISON) ? " UNI" : " POLY") + (panel.editB ? "  B" : "  A");
                g.drawText(mt, bot.withHeight(15.0f), Justification::centredRight, false);
            }
            g.setColour(col::oledDim);
            g.setFont(sans(10.5f));
            g.drawText("ARP", bot.withTrimmedTop(15.0f), Justification::centredLeft, false);
            g.drawText("VOICES  EDIT", bot.withTrimmedTop(15.0f), Justification::centredRight, false);
            return;
        }
        if (page == Panel::P_SEQ) {
            auto s = proc.seqCopy();
            bool rec = proc.recording.load();
            int st = rec ? proc.recStepNow.load() : jmax(0, proc.seqStepNow.load());
            g.setColour(col::oled);
            g.setFont(sans(13.5f));
            String head = rec ? (proc.value(P_SEQ_PLAY) ? "TRANSPOSE: play a key" : "RECORD") : "SEQUENCER";
            g.drawText(head, in.removeFromTop(16.0f), Justification::centredLeft, true);
            g.setFont(mono(13.0f));
            g.drawText("Step " + String(st + 1) + " / " + String(jmax<int>(s.length, rec ? st + 1 : 1)) +
                           (proc.seqTransNow.load() ? "  T" + String(proc.seqTransNow.load() > 0 ? "+" : "") + String(proc.seqTransNow.load()) : String()),
                       in.removeFromTop(16.0f), Justification::centredLeft, false);
            static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
            int show = rec && st > 0 ? st - 1 : st;
            String notes;
            for (int k = 0; k < SEQ_NOTES; k++) {
                int n = s.note[show % SEQ_STEPS][k];
                if (n == PN_TIE && k == 0)
                    notes = "tie";
                else if (n >= 2)
                    notes += String(N[(n - 2) % 12]) + String((n - 2) / 12 - 2) + " ";
            }
            g.drawFittedText(notes.isEmpty() ? String("rest") : notes, in.removeFromTop(30.0f).toNearestInt(), Justification::centredTop, 2, 0.7f);
            g.setColour(col::oledDim);
            g.setFont(sans(10.5f));
            g.drawText(rec ? "program: rest   write: tie" : "PLAY starts, RECORD records", in, Justification::centredLeft, true);
            return;
        }
        /* a page of lines: the one in hand large */
        auto es = panel.entries();
        if (es.empty())
            return;
        int it = jlimit(0, (int)es.size() - 1, panel.item);
        String title = page == Panel::P_PROGRAM ? "PROGRAM" : "GLOBALS";
        g.setColour(col::oledDim);
        g.setFont(sans(11.0f));
        g.drawText(title, in.removeFromTop(13.0f), Justification::centredLeft, false);
        g.setColour(col::oled);
        g.setFont(sans(14.0f));
        g.drawText(String(it + 1) + ". " + es[(size_t)it].label, in.removeFromTop(18.0f), Justification::centredLeft, true);
        auto &e = es[(size_t)it];
        int v = e.get();
        g.setFont(sans(22.0f));
        g.drawFittedText(e.text ? e.text(v) : String(v), in.removeFromTop(32.0f).toNearestInt(), Justification::centred, 1, 0.6f);
        if (it + 1 < (int)es.size()) {
            g.setColour(col::oledDim);
            g.setFont(sans(11.5f));
            g.drawText(String(it + 2) + ". " + es[(size_t)it + 1].label, in, Justification::centredLeft, true);
        }
    }
    /* the glass over it (as on PROBLEM 6): the room's window out of focus, the lamp's soft diagonal band, the top a touch
       brighter, its lip lit, its foot in the bezel's shadow; a little dust */
    void paintOverChildren(juce::Graphics &g) override
    {
        paintWarm(g);
        using namespace juce;
        auto r = getLocalBounds().toFloat();
        Graphics::ScopedSaveState ss(g);
        Path clip;
        clip.addRoundedRectangle(r, 2.0f);
        g.reduceClipRegion(clip);
        const float w = r.getWidth(), h = r.getHeight();
        {   /* the window, far out of focus: a soft cool glow at the top right, no edges */
            float cx = r.getX() + w * 0.74f, cy = r.getY() + h * 0.05f;
            ColourGradient win(Colour(0xffe6efff).withAlpha(0.10f), cx, cy, Colour(0xffe6efff).withAlpha(0.0f), cx + w * 0.30f, cy, true);
            win.addColour(0.45, Colour(0xffe6efff).withAlpha(0.05f));
            g.setGradientFill(win);
            g.fillEllipse(Rectangle<float>(w * 0.62f, h * 0.9f).withCentre({cx, cy}));
        }
        {   /* the lamp's sheen: a wide diagonal band, its edges fading out softly */
            Graphics::ScopedSaveState s2(g);
            g.addTransform(AffineTransform::shear(-0.55f, 0.0f).translated(h * 0.55f * 0.5f + r.getY() * 0.55f, 0.0f));
            float bx = r.getX() + w * 0.30f, bw = w * 0.30f;
            ColourGradient bg(Colours::white.withAlpha(0.0f), bx - bw * 0.5f, 0.0f, Colours::white.withAlpha(0.0f), bx + bw * 0.5f, 0.0f, false);
            bg.addColour(0.30, Colours::white.withAlpha(0.025f));
            bg.addColour(0.50, Colours::white.withAlpha(0.06f));
            bg.addColour(0.70, Colours::white.withAlpha(0.025f));
            g.setGradientFill(bg);
            g.fillRect(Rectangle<float>(bx - bw * 0.5f, r.getY(), bw, h));
        }
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.06f), 0.0f, r.getY(), Colours::transparentWhite, 0.0f, r.getY() + h * 0.5f, false));
        g.fillRect(r);
        g.setColour(Colours::white.withAlpha(0.16f));
        g.drawHorizontalLine((int)r.getY() + 1, r.getX() + 2.0f, r.getRight() - 2.0f);
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.35f), 0.0f, r.getBottom(), Colours::transparentBlack, 0.0f, r.getBottom() - 4.0f, false));
        g.fillRect(r.withTop(r.getBottom() - 4.0f));
        Random rnd(4711);                              /* a little dust, mostly near the edges */
        for (int i = 0; i < 26; i++) {
            float x = r.getX() + rnd.nextFloat() * w, y = r.getY() + rnd.nextFloat() * h;
            float edge = jmin(jmin(x - r.getX(), r.getRight() - x), jmin(y - r.getY(), r.getBottom() - y));
            if (edge > 18.0f && rnd.nextFloat() < 0.7f)
                continue;
            float s = rnd.nextFloat() < 0.9f ? 0.6f + rnd.nextFloat() * 0.6f : 1.3f + rnd.nextFloat() * 0.8f;
            g.setColour(Colours::white.withAlpha(0.10f + rnd.nextFloat() * 0.14f));
            g.fillEllipse(x, y, s, s * (0.7f + rnd.nextFloat() * 0.5f));
        }
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        int d = w.deltaY > 0 ? 1 : w.deltaY < 0 ? -1 : 0;
        if (d)
            panel.valueTurn(d);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        /* a right click on the home page: PARA (the original's paraphony) or true POLY with 4 or 8 voices */
        if (e.mods.isPopupMenu() && panel.page == Panel::P_HOME && !panel.shownGlobal && panel.shownParam < 0) {
            panel.voiceMenu(getScreenBounds());
            return;
        }
        /* a right click: the host's menu for the parameter on show */
        if (hostMenu(*this, e, panel.shownGlobal ? panel.shownGlobal : panel.shownParam >= 0 ? panel.proc.param(panel.shownParam) : nullptr))
            return;
        dragged = false;
        dragFrom = 0;
        if (panel.page == Panel::P_HOME)
            panel.programMenu(getScreenBounds());
        else if (panel.page != Panel::P_SEQ)
            panel.entryMenu(getScreenBounds());
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (dragFrom == 0)
            return;
        int px = e.mods.isShiftDown() ? 8 : 2;  /* 2 px a step; shift for fine */
        int steps = (dragFrom - e.getPosition().y) / px;
        if (steps != 0) {
            panel.valueTurn(steps);
            dragFrom -= steps * px;
            dragged = true;
        }
    }
private:
    int dragFrom = 0;
    bool dragged = false;
    /* the program's name; while it sounds, the output's scope under it */
    void nameAndScope(juce::Graphics &g, juce::Rectangle<float> mid)
    {
        auto &proc = panel.proc;
        if (proc.scopeLevel.load() < 0.0005f) {
            name(g, mid);
            return;
        }
        g.setColour(col::oled);
        g.setFont(font(Face::label, 15.0f));
        g.drawFittedText(proc.programName(), mid.removeFromTop(17.0f).toNearestInt(), juce::Justification::centred, 1, 0.65f);
        std::vector<float> ys(BrkProcessor::SCOPE_N);
        float pk = 0.0f;
        for (size_t i = 0; i < ys.size(); i++) {
            ys[i] = proc.scope[i].load(std::memory_order_relaxed);
            pk = std::max(pk, std::fabs(ys[i]));
        }
        trace(g, mid.reduced(2.0f, 1.0f), ys, 1.0f / std::max(0.05f, pk));   /* (scaled to fill it: a quiet sound shows too) */
    }
    /* a wave drawn across r (values -1..1 times gain), one line */
    static void trace(juce::Graphics &g, juce::Rectangle<float> r, const std::vector<float> &ys, float gain)
    {
        if (ys.size() < 2) return;
        juce::Path p;
        for (size_t i = 0; i < ys.size(); i++) {
            float x = r.getX() + r.getWidth() * (float)i / (float)(ys.size() - 1);
            float y = r.getCentreY() - juce::jlimit(-1.0f, 1.0f, ys[i] * gain) * r.getHeight() * 0.5f;
            if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
        }
        g.setColour(col::oledDim);
        g.fillRect(r.getX(), r.getCentreY() - 0.25f, r.getWidth(), 0.5f);
        g.setColour(col::oled);
        g.strokePath(p, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    void name(juce::Graphics &g, juce::Rectangle<float> mid)
    {
        g.setColour(col::oled);
        g.setFont(font(Face::label, 20.0f));
        g.drawFittedText(panel.proc.programName(), mid.toNearestInt(), juce::Justification::centred, 1, 0.65f);
    }
    void what(juce::String &name, juce::String &val) const
    {
        if (panel.shownGlobal) {
            name = panel.shownGlobal->getName(30);
            val = panel.shownGlobal->getCurrentValueAsText();
            return;
        }
        int p = panel.shownParam;
        name = PARAMS[p].name;
        val = panel.valueText(p, panel.proc.value(p));
    }
    juce::String signature() const
    {
        auto &proc = panel.proc;
        bool transient = juce::Time::getMillisecondCounterHiRes() * 0.001 - panel.shownAt < SHOW_FOR;
        juce::String s;
        s << (int)panel.page << "|" << panel.item << "|" << proc.getCurrentProgram() << "|" << (int)std::lround(proc.bpmNow.load()) << "|"
          << (int)transient << "|" << panel.shownParam << "|" << panel.msg << "|"
          << proc.value(P_DIVIDE) << proc.value(P_ARP_MODE) << proc.value(P_ARP_ON) << proc.value(P_VOICES) << proc.value(P_UNISON) << (int)panel.editB;
        juce::String n, v;
        if (panel.page == Panel::P_HOME) {
            if (panel.shownParam >= 0 || panel.shownGlobal)
                what(n, v);
            s << n << v << proc.programName();
            if (proc.scopeLevel.load() >= 0.0005f)
                s << "|" << proc.scopeSeq.load();          /* (the scope moves: repaint) */
        } else if (panel.page == Panel::P_SEQ) {
            auto sd = proc.seqCopy();
            uint64_t h = 1469598103934665603ull;
            for (size_t i = 0; i < sizeof sd; i++)
                h = (h ^ reinterpret_cast<const uint8_t *>(&sd)[i]) * 1099511628211ull;
            s << (juce::int64)h << proc.seqStepNow.load() << "|" << proc.recStepNow.load() << (int)proc.recording.load()
              << proc.seqTransNow.load() << proc.value(P_SEQ_PLAY);
        } else {
            for (auto &e : panel.entries())
                s << e.get() << ",";
        }
        return s;
    }
    bool warmShown = false;
    Panel &panel;
    juce::String last;
};

/* ============================================================================ the panel === */
template <class T, class... A> T *Panel::add(A &&...a)
{
    auto c = std::make_unique<T>(std::forward<A>(a)...);
    T *raw = c.get();
    addAndMakeVisible(*raw);
    if (auto *lv = dynamic_cast<Live *>(raw))
        live.push_back(lv);
    parts.push_back(std::move(c));
    return raw;
}

Panel::BrkPanel(BrkProcessor &p) : proc(p)
{
    f5ui::printScale = 1.2f;             /* (the desktop panel's legends: larger, readable on a 1080p screen) */
    setLookAndFeel(&look);
    setSize(W, H);
    bank = bankOf(proc.getCurrentProgram());
    build();
    for (auto *c : getChildren()) {           /* (each control to its band's place) */
        if (firstOrder)
            break;
        auto b = c->getBounds();
        const float dy = bandShift((float)b.getCentreY());
        if (auto *l = dynamic_cast<Leds *>(c))
            l->moveBy(dy);
        else
            c->setTopLeftPosition(b.getX(), b.getY() + (int)dy);
    }
    startTimerHz(30);
}
Panel::~BrkPanel()
{
    stopTimer();
    if (dialog != nullptr)                       /* (an open WRITE dialog goes with the editor: it uses its look) */
        delete dialog.getComponent();
    setLookAndFeel(nullptr);
}

juce::String Panel::valueText(int p, int v) const
{
    const int a = aOf(p);   /* (synced: a note value, as the side's own SYNC says) */
    const bool synced = (a == P_L1_RATE && proc.value(side(P_LFO_SYNC))) || (a == P_L2_RATE && proc.value(side(P_L2_SYNC))) ||
                        (a == P_L3_RATE && proc.value(side(P_L3_SYNC))) || (a == P_DLY_TIME && proc.value(side(P_DLY_SYNC)));
    char t[40];
    paramText(p, v, t, sizeof t, synced);
    return juce::String(t);
}

void Panel::message(const juce::String &m)
{
    msg = m;
    shownParam = -1;
    shownGlobal = nullptr;
    shownAt = juce::Time::getMillisecondCounterHiRes() * 0.001;
    page = P_HOME;
}

void Panel::touch(int p)
{
    shownParam = p;
    shownGlobal = nullptr;
    msg.clear();
    shownAt = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (page != P_SEQ)
        page = P_HOME;
}
void Panel::touchGlobal(juce::RangedAudioParameter *p)
{
    shownGlobal = p;
    shownParam = -1;
    msg.clear();
    shownAt = juce::Time::getMillisecondCounterHiRes() * 0.001;
    if (page != P_SEQ)
        page = P_HOME;
}

int Panel::bankOf(int pr) const { return pr < NFACTORY ? pr / 10 : (pr - NFACTORY) / 10; }

void Panel::gotoProgram(int index)
{
    if (index < 0 || index >= proc.programCount())
        return;
    proc.setCurrentProgram(index);
    bank = bankOf(index);
    shownParam = -1;
    shownGlobal = nullptr;
    msg.clear();
    page = P_HOME;
}

/* the pages' lines */
std::vector<Panel::Entry> Panel::entries() const
{
    std::vector<Entry> es;
    auto *self = const_cast<Panel *>(this);
    auto pe = [&](int p, const char *label = nullptr) {
        Entry e;
        e.label = label ? label : PARAMS[p].name;
        e.lo = PARAMS[p].lo;
        e.hi = PARAMS[p].hi;
        e.get = [self, p] { return self->proc.value(p); };
        e.set = [self, p](int v) { self->proc.setValue(p, v); };
        e.text = [self, p](int v) { return self->valueText(p, v); };
        es.push_back(e);
    };
    switch (page) {
    case P_PROGRAM:
        /* what the OB-6 keeps behind a held button or in its globals, here per program */
        for (int p : std::initializer_list<int>{P_VOICES, P_UNI_VOICES, P_UNI_KEYMODE, P_UNI_RETRIG, P_PB_RANGE, P_VINTAGE, P_VCM, P_GLIDE,
                      P_GLIDE_MODE, P_V1_FINE, P_V2_FINE, P_PGM_VOL, P_ARP_MODE, P_ARP_OCT, P_DIVIDE, P_BPM, P_SPLIT_2, P_FINISH})
            pe(p);
        break;
    case P_GLOBAL: {
        auto gp = [&](const char *id, const char *label) {
            auto *q = proc.apvts.getParameter(id);
            Entry e;
            e.label = label;
            auto *ip = dynamic_cast<juce::AudioParameterInt *>(q);
            auto *cp = dynamic_cast<juce::AudioParameterChoice *>(q);
            e.lo = ip ? ip->getRange().getStart() : 0;
            e.hi = ip ? ip->getRange().getEnd() : cp ? cp->choices.size() - 1 : 1;
            e.get = [q, ip, cp] { return ip ? ip->get() : cp ? cp->getIndex() : (q->getValue() > 0.5f ? 1 : 0); };
            e.set = [q, ip, cp](int v) {
                q->beginChangeGesture();
                if (ip)
                    q->setValueNotifyingHost(q->convertTo0to1((float)v));
                else if (cp)
                    q->setValueNotifyingHost(q->convertTo0to1((float)v));
                else
                    q->setValueNotifyingHost(v ? 1.0f : 0.0f);
                q->endChangeGesture();
            };
            e.text = [q, ip, cp](int v) { return (ip || cp) ? q->getText(q->convertTo0to1((float)v), 20) : q->getText(v ? 1.0f : 0.0f, 20); };
            es.push_back(e);
        };
        gp("quality", "Quality (CPU)");
        gp("host_sync", "Host Sync");
        gp("warmup", "Warm-Up on start");
        gp("transpose", "Transpose");
        gp("master_coarse", "Master Coarse");
        gp("master_fine", "Master Fine");
        {
            Entry e;
            e.label = "Window Size";
            e.lo = 5;
            e.hi = 16;
            e.get = [self] { return (int)std::lround(self->proc.uiScale.load() * 10.0f); };
            e.set = [self](int v) {
                if (auto *ed = self->findParentComponentOfClass<BrkEditor>())
                    ed->setSize((int)std::lround(W * v / 10.0), (int)std::lround(H * v / 10.0));
            };
            e.text = [](int v) { return juce::String(v * 10) + " %"; };
            es.push_back(e);
        }
        {
            Entry e;
            e.label = "Compare (the saved sound)";
            e.lo = 0;
            e.hi = 1;
            e.get = [self] { return self->proc.compare ? 1 : 0; };
            e.set = [self](int v) { self->proc.setCompare(v != 0); };
            e.text = [](int v) { return juce::String(v ? "On" : "Off"); };
            es.push_back(e);
        }
        {
            Entry e;
            e.label = "MPE";
            e.lo = 0;
            e.hi = 1;
            e.get = [self] { return self->proc.mpeOn.load() ? 1 : 0; };
            e.set = [self](int v) { self->proc.mpeOn = v != 0; };
            e.text = [](int v) { return juce::String(v ? "On" : "Off"); };
            es.push_back(e);
        }
        {
            Entry e;
            e.label = "Panic (all notes off)";
            e.lo = 0;
            e.hi = 1;
            e.get = [] { return 0; };
            e.set = [self](int) { self->proc.command(BrkProcessor::C_PANIC); };
            e.text = [](int) { return juce::String("turn VALUE"); };
            es.push_back(e);
        }
        {
            Entry e;
            e.label = "Init Patch";
            e.lo = 0;
            e.hi = 1;
            e.get = [] { return 0; };
            e.set = [self](int) { self->gotoProgram(0); };
            e.text = [](int) { return juce::String("turn VALUE"); };
            es.push_back(e);
        }
        break;
    }
    default: break;
    }
    return es;
}

void Panel::openPage(Page p, int at)
{
    page = p;
    item = at;
    msg.clear();
}

void Panel::selectTurn(int d)
{
    if (page == P_HOME) {
        openPage(P_PROGRAM);
        return;
    }
    if (page == P_SEQ) {
        if (d < 0)
            proc.command(BrkProcessor::C_BACK);
        return;
    }
    auto es = entries();
    item = juce::jlimit(0, juce::jmax(0, (int)es.size() - 1), item + d);
}

void Panel::valueTurn(int d)
{
    if (page == P_HOME) {
        if (shownGlobal) {
            shownGlobal->beginChangeGesture();
            if (auto *ip = dynamic_cast<juce::AudioParameterInt *>(shownGlobal))
                shownGlobal->setValueNotifyingHost(shownGlobal->convertTo0to1((float)(ip->get() + d)));
            else
                shownGlobal->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, shownGlobal->getValue() + 0.01f * (float)d));
            shownGlobal->endChangeGesture();
            shownAt = juce::Time::getMillisecondCounterHiRes() * 0.001;
        } else if (shownParam >= 0) {
            int range = PARAMS[shownParam].hi - PARAMS[shownParam].lo;
            proc.setValue(shownParam, proc.value(shownParam) + d * (range > 300 ? 4 : 1));
            shownAt = juce::Time::getMillisecondCounterHiRes() * 0.001;
        } else
            gotoProgram(((proc.getCurrentProgram() + d) % proc.programCount() + proc.programCount()) % proc.programCount());
        return;
    }
    if (page == P_SEQ)
        return;
    auto es = entries();
    if (es.empty())
        return;
    auto &e = es[(size_t)juce::jlimit(0, (int)es.size() - 1, item)];
    e.set(juce::jlimit(e.lo, e.hi, e.get() + d));
}

void Panel::entryMenu(juce::Rectangle<int> screen)
{
    auto es = entries();
    if (es.empty())
        return;
    int it = juce::jlimit(0, (int)es.size() - 1, item);
    auto e = es[(size_t)it];
    juce::PopupMenu m;
    m.addSectionHeader(e.label);
    int cur = e.get();
    if (e.hi - e.lo > 64) {                      /* a long range: in groups of 32 */
        for (int g0 = e.lo; g0 <= e.hi; g0 += 32) {
            juce::PopupMenu sub;
            int g1 = juce::jmin(e.hi, g0 + 31);
            for (int v = g0; v <= g1; v++)
                sub.addItem(v - e.lo + 1, e.text ? e.text(v) : juce::String(v), true, v == cur);
            m.addSubMenu((e.text ? e.text(g0) : juce::String(g0)) + "  ..  " + (e.text ? e.text(g1) : juce::String(g1)), sub, true,
                         nullptr, cur >= g0 && cur <= g1);
        }
    } else {
        for (int v = e.lo; v <= e.hi; v++)
            m.addItem(v - e.lo + 1, e.text ? e.text(v) : juce::String(v), true, v == cur);
    }
    juce::Component::SafePointer<Panel> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screen).withMinimumWidth(200), [self, e](int r) {
        if (self && r > 0)
            e.set(e.lo + r - 1);
    });
}

void Panel::voiceMenu(juce::Rectangle<int> screen)
{
    juce::PopupMenu m;
    const int vc = proc.value(P_VOICES);
    m.addSectionHeader("VOICES");
    m.addItem(1, "12 voices (as the PolyBrute 12)", true, vc == VC_12);
    m.addItem(2, "24 voices", true, vc == VC_24);
    juce::Component::SafePointer<Panel> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screen).withMinimumWidth(220), [self](int r) {
        if (!self || r <= 0)
            return;
        self->proc.setValue(P_VOICES, r == 2 ? VC_24 : VC_12);
        self->touch(P_VOICES);
    });
}

void Panel::programMenu(juce::Rectangle<int> screen)
{
    juce::PopupMenu m;
    m.addSectionHeader("FACTORY");
    for (int i = 0; i < NFACTORY; i++)
        m.addItem(i + 1, juce::String(i).paddedLeft('0', 3) + "   " + proc.getProgramName(i), true, i == proc.getCurrentProgram());
    m.addSeparator();
    m.addSectionHeader("YOUR PROGRAMS");
    swtd::presets::addGrouped(m, proc.userCategories, proc.getCurrentProgram() - NFACTORY, [this](juce::PopupMenu &t, int u) {
        int i = NFACTORY + u;
        t.addItem(i + 1, juce::String(100 + u) + "   " + proc.getProgramName(i), true, i == proc.getCurrentProgram());
    });
    if (proc.userPrograms.empty())
        m.addItem(-1, "(WRITE keeps the sound as a program of your own)", false, false);
    m.addSeparator();
    m.addItem(900000, "MPE (each note its own bend, pressure, slide)", true, proc.mpeOn.load());
    juce::Component::SafePointer<Panel> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screen).withMinimumWidth(260), [self](int r) {
        if (self && r == 900000)
            self->proc.mpeOn = !self->proc.mpeOn.load();
        else if (self && r > 0)
            self->gotoProgram(r - 1);
    });
}

void Panel::writeDialog()
{
    auto *w = new juce::AlertWindow("WRITE", "Keep the sound as a program of your own:", juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel(&look);
    w->addTextEditor("name", proc.programName(), "Name");
    w->addButton("Write", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    pfio::addButtons(*w);   /* Folder, Import... */
    juce::Component::SafePointer<Panel> self(this);
    dialog = w;
    pdlg::showInside(*this, w);
    w->enterModalState(true, juce::ModalCallbackFunction::create([self, w](int r) {
                           if (self && pfio::handle(r, *self, BrkProcessor::programFolder(), ".obm", "program", [self] { if (self) { self->proc.rescanUser(); self->repaint(); } }))
                               return;
                           if (self && r == 1) {
                               int k = pdlg::checked(self->proc.writeProgram(w->getTextEditorContents("name")), *self);
                               if (k >= 0) {
                                   self->bank = self->bankOf(k);
                                   self->message("Written: U" + juce::String(k - NFACTORY + 1).paddedLeft('0', 2));
                               }
                           }
                       }),
                       true);
}

/* ------------------------------------------------------------------------------- the build --- */
namespace L
{
/* the places (panel units), after the PolyBrute 12's own grouping (Thomann's photos), laid out for a screen: the top row
 * the sound's sources and filters, the second the hands' controls, the envelopes, the modulation and the effects, the
 * strip under it the play settings and the programs */
constexpr float CHEEK = 34.0f;
constexpr float T0 = 40, T1 = 380;               /* the top row */
constexpr float M0 = 398, M1 = 730;              /* the second row */
constexpr float BY = 802;                        /* the strip's middle */
struct Sec { float x0, x1; const char *name; };
constexpr Sec TOP[6] = {{46, 216, "MORPH"}, {226, 526, "VCO 1"}, {536, 836, "VCO 2"}, {846, 1096, "MIXER"}, {1106, 1406, "STEINER"}, {1416, 1756, "LADDER"}};
constexpr Sec MID[7] = {{46, 346, "MORPHEE"}, {356, 551, "VCF ENV"}, {561, 756, "VCA ENV"}, {766, 961, "MOD ENV"}, {971, 1226, "LFO"}, {1236, 1546, "MATRIX"}, {1556, 1756, "EFFECTS"}};
constexpr float KS = 62.0f;                      /* a knob's place (its body and scale) */
} // namespace L

void Panel::setSkin(int s)
{
    skin = s ? 1 : 0;
    auto f = winsize::file("brutkasten").getSiblingFile("skin.txt");
    f.getParentDirectory().createDirectory();
    f.replaceWithText(juce::String(skin));
    background = juce::Image();
    backgroundScale = 0.0f;
    repaint();
    for (auto *c : getChildren())
        c->repaint();
}

void Panel::build()
{
    using juce::Rectangle;
    using namespace L;
    {
        auto f = winsize::file("brutkasten").getSiblingFile("skin.txt");
        skin = f.existsAsFile() && f.loadFileAsString().trim().getIntValue() == 1 ? 1 : 0;
    }
    /* a knob, fader and key edit the side MORPH's EDIT A / EDIT B chose */
    auto P = [this](int p) { return [this, p]() -> juce::RangedAudioParameter * { return proc.param(side(p)); }; };
    auto touchP = [this](int p) { return [this, p](juce::RangedAudioParameter *) { touch(side(p)); }; };
    auto place = [](juce::Component *c, float x, float y, float w, float h) { c->setBounds(Rectangle<float>(w, h).withCentre({x, y}).toNearestInt()); };
    auto knob = [&](float x, float y, int p, float size = KS) {
        auto *c = add<Knob>(*this, P(p), touchP(p), KnobKind::pot);
        place(c, x, y, size, size);
        return c;
    };
    auto sknob = [&](float x, float y, int p, float size = KS * 0.8f) {
        auto *c = knob(x, y, p, size);
        c->stepped = true;
        return c;
    };
    auto key = [&](float x, float y, std::function<void()> press, std::function<bool()> on) {
        auto *b = add<Btn>(std::move(press), std::move(on));
        place(b, x, y, BW * 1.5f, BH * 2.2f);
        return b;
    };
    auto onKey = [&](float x, float y, int p) {
        auto *b = key(x, y, [this, p] { proc.setValue(side(p), proc.value(side(p)) ? 0 : 1); touch(side(p)); }, [this, p] { return proc.value(side(p)) != 0; });
        b->param = P(p);
        return b;
    };
    auto fader = [&](float x, float y0, float y1, int p) {
        auto *f = add<Fader>(*this, P(p), touchP(p));
        f->setBounds(Rectangle<float>(x - 13.0f, y0 - 10.0f, 26.0f, y1 - y0 + 20.0f).toNearestInt());
        return f;
    };

    /* ---- MORPH: the big knob, EDIT A / EDIT B, A > B, GLIDE, the plugin's VOLUME */
    {
        auto *m = add<Knob>(*this, [this] { return proc.param(P_MORPH); }, [this](juce::RangedAudioParameter *) { touch(P_MORPH); }, KnobKind::pot);
        m->big = true;
        m->petrol = true;
        place(m, 131, T0 + 112, 118, 118);
        key(103, T0 + 204, [this] { editB = false; message("EDIT A"); }, [this] { return !editB; });
        key(159, T0 + 204, [this] { editB = true; message("EDIT B"); }, [this] { return editB; });
        key(131, T0 + 246, [this] {
                for (int i = 0; i < NMORPH; i++)
                    proc.setValue(bOf(i), proc.value(i));
                message("A COPIED TO B");
            }, [] { return false; });
        knob(88, T0 + 298, P_GLIDE_RATE, KS * 0.78f);
        {
            auto *k = add<Knob>(*this, [this] { return proc.apvts.getParameter("volume"); }, [this](juce::RangedAudioParameter *q) { touchGlobal(q); });
            place(k, 174, T0 + 298, KS * 0.78f, KS * 0.78f);
        }
    }
    /* ---- VCO 1, VCO 2 */
    knob(281, T0 + 92, P_V1_TUNE);
    knob(376, T0 + 92, P_V1_TRISAW);
    knob(471, T0 + 92, P_V1_SQUARE);
    knob(326, T0 + 205, P_V1_PW);
    knob(426, T0 + 205, P_V1_METAL);
    onKey(376, T0 + 300, P_SYNC);
    knob(591, T0 + 92, P_V2_TUNE);
    knob(686, T0 + 92, P_V2_TRISAW);
    knob(781, T0 + 92, P_V2_SQUARE);
    knob(591, T0 + 205, P_V2_PW);
    knob(686, T0 + 205, P_V2_SUB);
    knob(781, T0 + 205, P_FM);
    /* ---- MIXER: each source's LEVEL, then STEINER < > LADDER; the noise's COLOR */
    for (int i = 0; i < 3; i++) {
        const int lv[3] = {P_MX_V1, P_MX_V2, P_MX_N}, rt[3] = {P_RT_V1, P_RT_V2, P_RT_N};
        knob(896, T0 + 86 + 72.0f * (float)i, lv[i], KS * 0.82f);
        knob(1001, T0 + 86 + 72.0f * (float)i, rt[i], KS * 0.82f);
    }
    knob(946, T0 + 298, P_N_COLOR, KS * 0.7f);
    /* ---- STEINER, LADDER (the cutoffs petrol, as on the PolyBrute) */
    knob(1186, T0 + 98, P_S_CUT, KS * 1.3f)->petrol = true;
    knob(1326, T0 + 98, P_S_RES, KS * 1.1f);
    knob(1161, T0 + 218, P_S_BRUTE);
    knob(1256, T0 + 218, P_S_MODE);
    knob(1351, T0 + 218, P_S_ENV);
    knob(1256, T0 + 298, P_FFM_V2, KS * 0.7f);
    knob(1506, T0 + 98, P_L_CUT, KS * 1.3f)->petrol = true;
    knob(1666, T0 + 98, P_L_RES, KS * 1.1f);
    knob(1481, T0 + 218, P_L_DISTO);
    knob(1586, T0 + 218, P_L_ENV);
    knob(1691, T0 + 218, P_FFM_N);
    knob(1481, T0 + 298, P_SERPAR, KS * 0.7f);
    knob(1586, T0 + 298, P_M_CUT, KS * 0.7f);
    knob(1691, T0 + 298, P_KTRACK, KS * 0.7f);

    /* ---- MORPHEE, the RIBBON */
    {
        auto *m = add<Morphee>(*this);
        m->setBounds(Rectangle<float>(76, M0 + 34, 240, 216).toNearestInt());
        auto *r = add<Ribbon>(*this);
        r->setBounds(Rectangle<float>(76, M0 + 268, 240, 24).toNearestInt());
    }
    /* ---- the envelopes: faders */
    {
        const int st[3] = {P_FE_ATT, P_AE_ATT, P_ME_DLY};
        for (int e = 0; e < 3; e++) {
            const float x0 = MID[1 + e].x0;
            for (int i = 0; i < 5; i++) {
                int p = e == 0 && i == 4 ? P_FE_VEL : e == 1 && i == 4 ? P_AE_VEL : st[e] + i;
                fader(x0 + 30.0f + 34.0f * (float)i, M0 + 62, M0 + 262, p);
            }
        }
    }
    /* ---- LFO 1 / 2 / 3: RATE, the second knob (PHASE, FADE, CURVE), the wave (SYMMETRY on LFO 3), SYNC */
    {
        const int rp[3] = {P_L1_RATE, P_L2_RATE, P_L3_RATE}, sp[3] = {P_L1_PHASE, P_L2_FADE, P_L3_CURVE},
                  wp[3] = {P_L1_WAVE, P_L2_WAVE, P_L3_SYM}, yp[3] = {P_LFO_SYNC, P_L2_SYNC, P_L3_SYNC};
        for (int l = 0; l < 3; l++) {
            const float y = M0 + 74 + 92.0f * (float)l;
            knob(1011, y, rp[l], KS * 0.82f);
            knob(1071, y, sp[l], KS * 0.82f);
            if (l < 2)
                sknob(1131, y, wp[l], KS * 0.82f);
            else
                knob(1131, y, wp[l], KS * 0.82f);
            onKey(1191, y - 6.0f, yp[l]);
        }
        /* each LFO's lamp: its value */
        std::vector<juce::Point<float>> pts{{1191, M0 + 42}, {1191, M0 + 134}, {1191, M0 + 226}};
        add<Leds>(pts, [this](int i) { return juce::jlimit(0.0f, 1.0f, 0.5f + 0.5f * proc.lfoNow[i == 0 ? 0 : 0].load()); })->fit();
    }
    /* ---- MATRIX: the list, SOURCE / DESTINATION / AMOUNT of the chosen slot */
    {
        auto *mv = add<MatrixView>(*this);
        mv->setBounds(Rectangle<float>(1256, M0 + 32, 270, 196).toNearestInt());
        auto slot = [this](int base) { return [this, base]() -> juce::RangedAudioParameter * { return proc.param(side(base + matSel)); }; };
        auto stouch = [this](int base) { return [this, base](juce::RangedAudioParameter *) { touch(side(base + matSel)); }; };
        auto *s = add<Knob>(*this, slot(P_MAT_S), stouch(P_MAT_S), KnobKind::pot);
        s->stepped = true;
        place(s, 1306, M0 + 280, KS * 0.86f, KS * 0.86f);
        auto *d = add<Knob>(*this, slot(P_MAT_D), stouch(P_MAT_D), KnobKind::pot);
        d->stepped = true;
        place(d, 1391, M0 + 280, KS * 0.86f, KS * 0.86f);
        auto *a = add<Knob>(*this, slot(P_MAT_A), stouch(P_MAT_A), KnobKind::pot);
        place(a, 1476, M0 + 280, KS * 0.86f, KS * 0.86f);
    }
    /* ---- EFFECTS: each its amount and a key that picks it; TYPE and the two knobs below work the one picked */
    {
        const int amt[4] = {P_DIST_AMT, P_MOD_MIX, P_DLY_MIX, P_REV_MIX};
        for (int i = 0; i < 4; i++) {
            const float y = M0 + 62 + 52.0f * (float)i;
            knob(1601, y, amt[i], KS * 0.72f);
            key(1661, y, [this, i] { fxSel = i; touch(i == 0 ? P_DIST_TYPE : i == 1 ? P_MOD_TYPE : i == 2 ? P_DLY_TIME : P_REV_SIZE); }, [this, i] { return fxSel == i; });
        }
        auto fx = [this](int k) {
            return [this, k]() -> juce::RangedAudioParameter * {
                static const int T[4][3] = {{P_DIST_TYPE, P_DIST_AMT, P_DIST_MIX}, {P_MOD_TYPE, P_MOD_RATE, P_MOD_DEPTH},
                                            {P_DLY_SYNC, P_DLY_TIME, P_DLY_FB}, {P_REV_DAMP, P_REV_SIZE, P_STEREO}};
                return proc.param(side(T[juce::jlimit(0, 3, fxSel)][k]));
            };
        };
        auto fxTouch = [this](juce::RangedAudioParameter *q) { touchGlobal(q); };
        for (int k = 0; k < 3; k++) {
            auto *c = add<Knob>(*this, fx(k), fxTouch, KnobKind::pot);
            c->stepped = k == 0;
            place(c, 1601 + 55.0f * (float)k, M0 + 290, KS * 0.72f, KS * 0.72f);
        }
    }

    /* ---- the strip: ARP (on, mode, rate, octaves), LOW SPLIT, UNISON, VOICES; the display and the programs */
    {
        onKey(340, BY - 14, P_ARP_ON);
        sknob(398, BY - 4, P_ARP_MODE, KS * 0.7f);
        sknob(456, BY - 4, P_DIVIDE, KS * 0.7f);
        sknob(514, BY - 4, P_ARP_OCT, KS * 0.7f);
        onKey(586, BY - 14, P_ARP_RELATCH);
        onKey(664, BY - 14, P_SPLIT_1);
        knob(722, BY - 4, P_SPLIT_POINT, KS * 0.7f);
        onKey(794, BY - 14, P_UNISON);
        sknob(852, BY - 4, P_UNI_VOICES, KS * 0.7f);
        key(924, BY - 14, [this] { proc.setValue(P_VOICES, proc.value(P_VOICES) ? 0 : 1); touch(P_VOICES); }, [this] { return proc.value(P_VOICES) == VC_24; })->param = P(P_VOICES);
    }
    {
        auto *o = add<Oled>(*this);
        o->setBounds(Rectangle<float>(1000, BY - 50, 210, 100).toNearestInt());
        oledView = o;
        auto encoder = [&](float x, float y, std::function<void(int)> f) {
            auto *c = add<Knob>(*this, std::move(f));
            place(c, x, y, 40.0f, 40.0f);
        };
        encoder(1240, BY - 24, [this](int d) { selectTurn(d); });
        encoder(1240, BY + 26, [this](int d) { valueTurn(d); });
        auto stepProg = [this](int d) {
            return [this, d] {
                const int n = proc.programCount();
                if (n > 0)
                    gotoProgram((juce::jlimit(0, n - 1, proc.getCurrentProgram()) + d + n) % n);
            };
        };
        key(1292, BY - 22, [this] { writeDialog(); }, [] { return false; });
        key(1346, BY - 22, [this] { openPage(page == P_GLOBAL ? P_HOME : P_GLOBAL); }, [this] { return page == P_GLOBAL; });
        key(1292, BY + 26, stepProg(-1), [] { return false; });
        key(1346, BY + 26, stepProg(1), [] { return false; });
        key(1408, BY - 22, [this] { if (onStudio) onStudio(); }, [] { return false; });
        key(1408, BY + 26, [this] { proc.remote.showPanel(*this, juce::Rectangle<int>(48, 30).withCentre({1408, (int)(BY + 26)})); },
            [this] { return proc.remote.isEnabled(); });
        key(1462, BY - 22, [this] { openPage(page == P_PROGRAM ? P_HOME : P_PROGRAM); }, [this] { return page == P_PROGRAM; });
        key(1462, BY + 26, [this] { setSkin(skin ? 0 : 1); }, [this] { return skin == 1; });
    }
}

/* ------------------------------------------------------------------------------ painting --- */
void Panel::paintBackground(juce::Graphics &g, float sc)
{
    paintBackgroundRaw(g, sc);
}

void Panel::paintBackgroundRaw(juce::Graphics &g, float sc)
{
    using namespace juce;
    using namespace L;
    juce::ignoreUnused(sc);
    auto all = Rectangle<float>(0.0f, 0.0f, (float)W, (float)H);
    auto face = all.reduced(CHEEK, 0.0f);
    const pbk::Ink in = pbk::ink(skin);
    pbk::coat(g, face, skin);
    for (int side = 0; side < 2; side++)
        pbk::cheek(g, side ? all.withLeft((float)W - CHEEK) : all.withWidth(CHEEK), side == 1, skin);
    for (float x : {CHEEK, (float)W - CHEEK}) {   /* (the cheeks' shadow on the panel) */
        bool left = x < 100.0f;
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(skin ? 0.30f : 0.55f), x, 0.0f, Colours::transparentBlack, x + (left ? 12.0f : -12.0f), 0.0f, false));
        g.fillRect(left ? Rectangle<float>(x, 0.0f, 12.0f, (float)H) : Rectangle<float>(x - 12.0f, 0.0f, 12.0f, (float)H));
    }
    auto C = [](float x, float y, float w, float h) { return Rectangle<float>(w, h).withCentre({x, y}); };
    printedLabels.clear();
    printedLines.clear();
    auto rect = [&](Rectangle<float> r) {
        g.setColour(in.line.withAlpha(0.85f));
        g.drawRect(r, 1.0f);
        printedLines.push_back(r.withHeight(1.0f));
        printedLines.push_back(r.withY(r.getBottom() - 1.0f).withHeight(1.0f));
    };
    /* a legend in the PolyBrute's italic sans, its small ring before it (the original's lamp mark) */
    auto label = [&](float x, float y, const String &t, float size = 10.5f, bool ring = true) {
        float sz = legendSize(size);
        auto f = font(Face::label, sz).italicised();
        float tw = textWidth(f, t);
        g.setColour(in.print);
        g.setFont(f);
        g.drawText(t, C(x + (ring ? 4.0f : 0.0f), y, tw + 12.0f, sz + 4.0f), Justification::centred, false);
        if (ring) {
            g.setColour(in.printDim);
            g.drawEllipse(Rectangle<float>(4.0f, 4.0f).withCentre({x - tw * 0.5f - 4.0f, y}), 0.8f);
        }
        printedLabels.push_back({C(x + (ring ? 4.0f : 0.0f), y, tw, sz * 0.72f), t});
    };
    auto secName = [&](float x0, float x1, float y, const String &t) {
        auto f = font(Face::label, legendSize(13.0f)).boldened();
        g.setColour(in.print);
        g.setFont(f);
        float tw = textWidth(f, t);
        g.drawText(t, C((x0 + x1) * 0.5f, y, tw + 20.0f, 18.0f), Justification::centred, false);
        printedLabels.push_back({C((x0 + x1) * 0.5f, y, tw, 10.0f), t});
    };
    for (auto &s : TOP) {
        rect(Rectangle<float>(s.x0, T0, s.x1 - s.x0, T1 - T0));
        secName(s.x0, s.x1, T0 + 16, s.name);
    }
    for (auto &s : MID) {
        rect(Rectangle<float>(s.x0, M0, s.x1 - s.x0, M1 - M0));
        secName(s.x0, s.x1, M0 + 16, s.name);
    }
    g.setColour(in.line.withAlpha(0.6f));
    g.fillRect(Rectangle<float>(46.0f, 742.0f, 1710.0f, 1.0f));

    /* the legends under the knobs: each a knob's place plus half its size */
    auto under = [&](float x, float y, float size, const String &t, float ls = 10.5f) { label(x, y + size * 0.5f + 8.0f, t, ls); };
    under(131, T0 + 112, 118, "MORPH", 12.0f);
    label(103, T0 + 226, "EDIT A", 9.0f, false);
    label(159, T0 + 226, "EDIT B", 9.0f, false);
    label(131, T0 + 266, "COPY A > B", 9.0f, false);
    under(88, T0 + 298, KS * 0.78f, "GLIDE", 9.5f);
    under(174, T0 + 298, KS * 0.78f, "VOLUME", 9.5f);
    for (auto [x, y, t] : std::initializer_list<std::tuple<float, float, const char *>>{
             {281, T0 + 92, "TUNE"}, {376, T0 + 92, "TRI > SAW"}, {471, T0 + 92, "SQUARE"}, {326, T0 + 205, "PULSE WIDTH"}, {426, T0 + 205, "METALIZER"},
             {591, T0 + 92, "TUNE"}, {686, T0 + 92, "TRI > SAW"}, {781, T0 + 92, "SQUARE"}, {591, T0 + 205, "PULSE WIDTH"}, {686, T0 + 205, "SUB"},
             {781, T0 + 205, "FM 2 > 1"}, {1161, T0 + 218, "BRUTE FACTOR"}, {1256, T0 + 218, "LP > HP > BP"}, {1351, T0 + 218, "ENV AMT"},
             {1481, T0 + 218, "DISTO"}, {1586, T0 + 218, "ENV AMT"}, {1691, T0 + 218, "NOISE FM"}})
        under(x, y, KS, t);
    label(376, T0 + 326, "SYNC", 9.5f, false);
    under(1186, T0 + 98, KS * 1.3f, "CUTOFF", 11.5f);
    under(1326, T0 + 98, KS * 1.1f, "RESONANCE", 11.0f);
    under(1506, T0 + 98, KS * 1.3f, "CUTOFF", 11.5f);
    under(1666, T0 + 98, KS * 1.1f, "RESONANCE", 11.0f);
    under(1256, T0 + 298, KS * 0.7f, "VCO 2 FM", 9.5f);
    under(1481, T0 + 298, KS * 0.7f, "SERIES > PAR", 9.5f);
    under(1586, T0 + 298, KS * 0.7f, "MASTER CUT", 9.5f);
    under(1691, T0 + 298, KS * 0.7f, "KEY TRACK", 9.5f);
    /* the mixer's table: LEVEL, STEINER < > LADDER, the sources */
    label(896, T0 + 46, "LEVEL", 9.5f, false);
    label(1001, T0 + 46, "STEINER < > LADDER", 9.5f, false);
    for (int i = 0; i < 3; i++)
        label(1062, T0 + 86 + 72.0f * (float)i, i == 0 ? "VCO 1" : i == 1 ? "VCO 2" : "NOISE", 10.5f);
    under(946, T0 + 298, KS * 0.7f, "COLOR", 9.5f);
    /* MORPHEE: the plate's axes, the ribbon */
    label(196, M0 + 312, "RIBBON", 9.5f, false);
    /* the faders' names */
    {
        const char *n[3][5] = {{"A", "D", "S", "R", "VEL"}, {"A", "D", "S", "R", "VEL"}, {"DLY", "A", "D", "S", "R"}};
        for (int e = 0; e < 3; e++) {
            const float x0 = MID[1 + e].x0;
            for (int i = 0; i < 5; i++) {
                pbk::faderSlot(g, Rectangle<float>(x0 + 30.0f + 34.0f * (float)i - 10.0f, M0 + 62, 20.0f, 200.0f), skin);
                label(x0 + 30.0f + 34.0f * (float)i, M0 + 292, n[e][i], 10.0f, false);
            }
        }
    }
    /* the LFOs' rows */
    {
        const char *sec[3] = {"PHASE", "FADE", "CURVE"}, *wv[3] = {"WAVE", "WAVE", "SYMMETRY"};
        for (int l = 0; l < 3; l++) {
            const float y = M0 + 74 + 92.0f * (float)l;
            under(1011, y, KS * 0.82f, l == 0 ? "RATE 1" : l == 1 ? "RATE 2" : "RATE 3", 9.5f);
            under(1071, y, KS * 0.82f, sec[l], 9.5f);
            under(1131, y, KS * 0.82f, wv[l], 9.5f);
            label(1191, y + 14, "SYNC", 8.5f, false);
        }
    }
    /* the matrix's knobs */
    under(1306, M0 + 280, KS * 0.86f, "SOURCE", 9.5f);
    under(1391, M0 + 280, KS * 0.86f, "DESTINATION", 9.5f);
    under(1476, M0 + 280, KS * 0.86f, "AMOUNT", 9.5f);
    /* the effects */
    {
        const char *n[4] = {"DISTORTION", "MODULATION", "DELAY", "REVERB"};
        for (int i = 0; i < 4; i++)
            label(1714, M0 + 62 + 52.0f * (float)i, n[i], 8.5f, false);
        under(1601, M0 + 290, KS * 0.72f, "TYPE", 9.0f);
        under(1656, M0 + 290, KS * 0.72f, "PARAM 1", 9.0f);
        under(1711, M0 + 290, KS * 0.72f, "PARAM 2", 9.0f);
    }
    /* the strip */
    {
        auto f = font(Face::label, 26.0f).boldened().italicised();
        g.setColour(in.print);
        g.setFont(f);
        g.drawText("BRUTKASTEN", C(170, BY - 8, 250, 32), Justification::centredLeft, false);
        g.setFont(font(Face::label, legendSize(9.0f)).italicised());
        g.setColour(in.printDim);
        g.drawText("MORPHING ANALOG POLYSYNTH", C(170, BY + 18, 250, 14), Justification::centredLeft, false);
        printedLabels.push_back({C(130, BY - 8, 170, 18), "BRUTKASTEN"});
    }
    label(340, BY + 12, "ARP", 9.0f, false);
    under(398, BY - 4, KS * 0.7f, "MODE", 9.0f);
    under(456, BY - 4, KS * 0.7f, "RATE", 9.0f);
    under(514, BY - 4, KS * 0.7f, "OCTAVES", 9.0f);
    label(586, BY + 12, "HOLD", 9.0f, false);
    label(664, BY + 12, "LOW SPLIT", 9.0f, false);
    under(722, BY - 4, KS * 0.7f, "SPLIT", 9.0f);
    label(794, BY + 12, "UNISON", 9.0f, false);
    under(852, BY - 4, KS * 0.7f, "VOICES", 9.0f);
    label(924, BY + 12, "12 / 24", 9.0f, false);
    {   /* the display's bezel */
        auto o = Rectangle<float>(1000, BY - 50, 210, 100).expanded(4.0f);
        g.setColour(Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(o.translated(1.0f, 2.0f), 4.0f);
        g.setColour(Colour(0xff050506));
        g.fillRoundedRectangle(o, 4.0f);
    }
    label(1240, BY - 50, "SELECT", 8.0f, false);
    label(1240, BY + 50, "VALUE", 8.0f, false);
    label(1292, BY - 2, "WRITE", 8.0f, false);
    label(1346, BY - 2, "GLOBALS", 8.0f, false);
    label(1292, BY + 46, "< PREV", 8.0f, false);
    label(1346, BY + 46, "NEXT >", 8.0f, false);
    label(1408, BY - 2, "STUDIO", 8.0f, false);
    label(1408, BY + 46, "PHONE", 8.0f, false);
    label(1462, BY - 2, "PROGRAM", 8.0f, false);
    label(1462, BY + 46, "SKIN", 8.0f, false);
    drawTag(g, C(1640.0f, BY + 4.0f, 190.0f, 30.0f), skin ? Colour(0xff2b2826) : Colour(0xffd8d5cf));

    /* use: worn round the knobs played most, dust only between the parts; the keys' bodies */
    std::vector<Rectangle<float>> keepOut;
    std::vector<Point<float>> played;
    for (auto *c : getChildren())
        if (c->isVisible()) {
            keepOut.push_back(c->getBounds().toFloat());
        }
    rvart::wear(g, face, 1.0f / jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor()), played, keepOut);
    for (auto *c : getChildren()) {
        if (!c->isVisible())
            continue;
        auto o = c->getBounds().toFloat().getTopLeft();
        if (auto *b = dynamic_cast<Btn *>(c))
            if (!b->key && b->style == 0) {
                const Pose ps = poseOf(b->getX(), b->getY());
                Graphics::ScopedSaveState ss(g);
                auto cr = b->cap() + o;
                g.addTransform(AffineTransform::rotation(ps.ang, cr.getCentreX(), cr.getCentreY()).translated(ps.dx, ps.dy));
                rvart::buttonBody(g, cr, 1, ps.sunk, 1 + b->getX());
            }
    }
}

void Panel::paint(juce::Graphics &g)
{
    float sc = g.getInternalContext().getPhysicalPixelScaleFactor();
    /* (under the section zoom: the whole panel at the size without the zoom, the shown section sharp on top) */
    float full = sharp.full(sc);
    if (sharp.remake(background, backgroundScale, full)) {
        backgroundScale = full;
        background = juce::Image(juce::Image::RGB, juce::jmax(1, (int)std::ceil(W * full)), juce::jmax(1, (int)std::ceil(H * full)), true);
        juce::Graphics bg(background);
        bg.addTransform(juce::AffineTransform::scale(full));
        paintBackground(bg, full);
    }
    g.drawImage(background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, sc, backgroundScale, [this](juce::Graphics &zg, float d) { paintBackground(zg, d); });
}

void Panel::timerCallback()
{
    for (auto *l : live)
        l->poll();
    /* (a moment's message gone: home again) */
    if (msg.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() * 0.001 - shownAt > SHOW_FOR + 0.8)
        msg.clear();
}

/* ============================================================================== the editor === */
BrkEditor::BrkEditor(BrkProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    addAndMakeVisible(panel);
    panel.setBounds(0, 0, BrkPanel::W, BrkPanel::H);
    zoom.setSections(panel.zoomSections());   /* (the section zoom: a click on a section's name) */
    const double W = BrkPanel::W, H = BrkPanel::H;
    /* the window: never larger than the screen it opens on (a MacBook Air too); the first time as large as the screen
     * comfortably allows, after that as it was left */
    auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        area = d->userArea;
    double fit = juce::jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H);
    fit = juce::jlimit(0.4, 1.6, fit);
    /* the size it was left at, read before the limits below resize the empty window (that resize would otherwise
     * overwrite it with the smallest size); a new instance: the size last used anywhere */
    const double keptScale = (double)proc.uiScale.load();
    const bool keptSet = proc.uiScaleSet;
    setResizable(true, true);
    setResizeLimits((int)(W * 0.4), (int)(H * 0.4), (int)(W * juce::jmax(0.5, fit)), (int)(H * juce::jmax(0.5, fit)));
    getConstrainer()->setFixedAspectRatio(W / H);
    double s = keptSet ? keptScale : winsize::last("BRUTKASTEN", juce::jmin(1.0, juce::jmin(0.7 * area.getWidth() / W, 0.7 * area.getHeight() / H)));
    s = juce::jlimit(0.4, fit, s);
    sized = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    help.withManual(kManual, "BRUTKASTEN");
    addAndMakeVisible(help);
    help.place(1612.0f / 1720.0f, (L::BY + 2.0f) / 640.0f, 0.017f);   /* (on the row of STUDIO and PHONE, in the free space before the nameplate) */
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    studio = std::make_unique<StudioView>(proc, panel);
    addChildComponent(*studio);
    studio->onPanel = [this] { showView(0); };
    panel.onStudio = [this] { showView(1); };
    if (proc.uiView.load() == 1)
        showView(1);
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        if (studio != nullptr && studio->isParentOf(&c))
            return studio->tipAt(c, pt);
        if (auto *k = dynamic_cast<Knob *>(&c)) f = k->tip(); else if (auto *k = dynamic_cast<Btn *>(&c)) f = k->tip(); else if (auto *k = dynamic_cast<Leds *>(&c)) f = k->tip();
        return f;
    });
    if (welcome::pending("BRUTKASTEN")) {
        welcome::Card::Info wi;
        wi.plugin = "BRUTKASTEN";
        wi.title = "BRUTKASTEN";
        wi.glow = f5ui::col::cyan;
        for (int i = 1; i < f5::NFACTORY && i <= 3; i++)
            wi.signature.add(juce::String(f5::FACTORY[i].name).fromFirstOccurrenceOf("SIG ", false, false));
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<BrkEditor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
}

BrkEditor::~BrkEditor() { studio.reset(); }

void BrkEditor::showView(int v)
{
    proc.uiView = v;
    const bool st = v == 1;
    studio->setVisible(st);
    panel.setVisible(!st);
    help.setVisible(!st);
    resized();
}

void BrkEditor::resized()
{
    if (studio != nullptr) {
        studio->setBounds(0, 0, StudioView::W, StudioView::H);
        studio->setTransform(juce::AffineTransform::scale((float)getWidth() / (float)StudioView::W));
    }
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    help.place(1612.0f / 1720.0f, (L::BY + 2.0f) / 640.0f, 0.017f);   /* (on the row of STUDIO and PHONE, in the free space before the nameplate) */
    float s = (float)getWidth() / (float)BrkPanel::W;
    zoom.resized();                          /* (the panel\'s scale, or the zoomed section\'s) */
    if (!sized)
        return;
    proc.uiScale = s;
    proc.uiScaleSet = true;
    winsize::remember("BRUTKASTEN", (double)s);
}

/* the section zoom's sections: each frame and its name, as the panel's picture draws them */
juce::StringArray BrkPanel::layoutProblems()
{
    juce::StringArray out;
    {   /* (the background drawn once: its lines recorded) */
        juce::Image im(juce::Image::RGB, 8, 8, true);
        juce::Graphics g(im);
        g.addTransform(juce::AffineTransform::scale(8.0f / (float)W));
        paintBackgroundRaw(g, 1.0f);
    }
    struct Part { juce::String what; juce::Point<float> c; float r; juce::Rectangle<float> box; };
    std::vector<Part> parts;
    for (auto *c : getChildren()) {
        if (!c->isVisible())
            continue;
        auto b = c->getBounds().toFloat();
        juce::String nm = juce::String(typeid(*c).name()).fromLastOccurrenceOf("N", false, false) + " at " + juce::String((int)b.getCentreX()) + "," + juce::String((int)b.getCentreY());
        if (auto *k = dynamic_cast<Knob *>(c))
            parts.push_back({nm, b.getCentre(), (k->scaled() ? 0.45f : 0.36f) * b.getWidth(), {}});
        else if (auto *bt = dynamic_cast<Btn *>(c))
            parts.push_back({nm, {}, 0.0f, (bt->cap() + b.getPosition()).expanded(2.0f)});
        else if (auto *l = dynamic_cast<Leds *>(c)) {
            for (auto &q : l->points())                  /* (each LED: its body, not the glow's room) */
                parts.push_back({nm, {}, 0.0f, juce::Rectangle<float>(9.0f, 7.0f).withCentre(q)});
        }
        else if (dynamic_cast<szoom::Tab *>(c) == nullptr)   /* (a section's name: a click area over its title) */
            parts.push_back({nm, {}, 0.0f, b});
    }
    auto hits = [](const Part &p, juce::Rectangle<float> r) {
        if (p.r > 0.0f) {
            float x = juce::jlimit(r.getX(), r.getRight(), p.c.x), y = juce::jlimit(r.getY(), r.getBottom(), p.c.y);
            return p.c.getDistanceFrom({x, y}) < p.r;
        }
        return p.box.intersects(r);
    };
    for (auto &l : printedLines)
        for (auto &p : parts)
            if (hits(p, l))
                out.add("line " + l.toString() + " crosses " + p.what);
    for (size_t i = 0; i < printedLabels.size(); i++) {
        auto &a = printedLabels[i];
        for (auto &l : printedLines)
            if (a.first.intersects(l))
                out.add("legend '" + a.second + "' on a line " + l.toString());
        for (size_t j = i + 1; j < printedLabels.size(); j++)
            if (a.first.reduced(1.0f).intersects(printedLabels[j].first.reduced(1.0f)))
                out.add("legend '" + a.second + "' touches '" + printedLabels[j].second + "'");
        for (auto &p : parts) {
            Part q = p;
            if (q.r > 0.0f)
                q.r = q.r / 0.45f * 0.36f;   /* (a legend may sit by the scale's ticks, not on the knob) */
            if (hits(q, a.first.reduced(1.0f)))
                out.add("legend '" + a.second + "' on " + p.what);
        }
    }
    for (size_t i = 0; i < parts.size(); i++)
        for (size_t j = i + 1; j < parts.size(); j++) {
            auto &a = parts[i], &b = parts[j];
            bool o = a.r > 0.0f && b.r > 0.0f ? a.c.getDistanceFrom(b.c) < a.r + b.r - 2.0f
                   : a.r > 0.0f ? hits(a, b.box) : b.r > 0.0f ? hits(b, a.box) : a.box.intersects(b.box);
            if (o)
                out.add(a.what + " overlaps " + b.what);
        }
    return out;
}

std::vector<szoom::Section> BrkPanel::zoomSections()
{
    using namespace L;
    std::vector<szoom::Section> v;
    auto tab = [](float x0, float x1, float y) { return juce::Rectangle<float>((x0 + x1) * 0.5f - 60.0f, y + 4.0f, 120.0f, 24.0f); };
    for (auto &s : TOP)
        v.push_back({{s.x0, T0, s.x1 - s.x0, T1 - T0}, tab(s.x0, s.x1, T0)});
    for (auto &s : MID)
        v.push_back({{s.x0, M0, s.x1 - s.x0, M1 - M0}, tab(s.x0, s.x1, M0)});
    return v;
}
