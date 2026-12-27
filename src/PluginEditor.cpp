/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PUSTEKUCHEN) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Keys.h"
using namespace pk_ui; using namespace pkp; using juce::Colour;

/* the layout is that of tools/design/front.py */
namespace {
const Colour AMBER(0xffffcf5c), INK(0xffffe09a);      /* one light for everything that shines: dandelion yellow */
constexpr int YK = 818, FRAMES = 96, KNOB = 140;
constexpr int rowK[10] = { SLIDE, AIR, LIFE, INHALE, VIB, RATE, WARM, ROOM, SIZE, VOL };
int col(int i) { return juce::roundToInt(50 + 1400.0 / 12 * (i + 0.5)); }
const juce::Rectangle<int> WINDOW(50, 44, 1400, 576), DISPLAY(1139, 645, 302, 32), PREV(1139, 645, 34, 32), NEXT(1407, 645, 34, 32), SAVE(1357, 645, 50, 32), NAME(1173, 645, 184, 32);
/* a square picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, const juce::Component &c)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(), unit = (float)c.getWidth(); g.setOpacity(1.0f);
    auto snap = s { const float at = (float)v * s; return (std::round(at) - at) / s; };
    if (std::abs((float)im.getWidth() - unit * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(snap(c.getX()), snap(c.getY())));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(unit / (float)im.getWidth()));
}
}

Control::Control(Panel &p, int pr) : param(pr), panel(p), shade(0.95f + 0.10f * (float)((pr * 37 + 11) % 26) / 25.0f) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { const float c = (float)getWidth() * 0.5f - 7.0f; return juce::Point<float>((float)x, (float)y).getDistanceFrom({ c, c }) < 45.0f; }
/* traces of use, each knob its own: hair-thin scratches and a dull thumb mark on the cap, turning with it; dust in the grip */
void Control::wear(int size)
{
    juce::Graphics g(made); const float s = (float)size / KNOB, c = (float)size * 0.5f - 7 * s, cap = 34.0f * s; juce::Random r(param * 7919 + 13); const float turn = juce::degreesToRadians(drawn * 270.0f - 135.0f);
    { juce::Graphics::ScopedSaveState keep(g); juce::Path round; round.addEllipse(c - cap, c - cap, 2 * cap, 2 * cap); g.reduceClipRegion(round); g.addTransform(juce::AffineTransform::rotation(turn, c, c));
      const float a = r.nextFloat() * 6.28f, d = cap * (0.25f + 0.4f * r.nextFloat()), mx = c + d * std::cos(a), my = c + d * std::sin(a), m = cap * (0.45f + 0.35f * r.nextFloat());
      g.setGradientFill(juce::ColourGradient(Colour(0xff8a7a66).withAlpha(0.05f + 0.07f * r.nextFloat()), mx, my, Colour(0x008a7a66), mx + m, my, true)); g.fillEllipse(mx - m, my - m, 2 * m, 2 * m);
      for (int i = 3 + r.nextInt(5); i > 0; i--) { const float b = r.nextFloat() * 6.28f, e = cap * 0.9f * r.nextFloat(), x = c + e * std::cos(b), y = c + e * std::sin(b), w = r.nextFloat() * 6.28f, l = cap * (0.15f + 0.5f * r.nextFloat()); g.setColour((r.nextInt(3) ? juce::Colours::white : juce::Colours::black).withAlpha(0.05f + 0.10f * r.nextFloat())); g.drawLine(x, y, x + l * std::cos(w), y + l * std::sin(w), 0.55f * s); } }
    for (int i = 4 + r.nextInt(7); i > 0; i--) { const float b = r.nextFloat() * 6.28f + turn, e = (37.0f + 5 * r.nextFloat()) * s, q = (0.35f + 0.4f * r.nextFloat()) * s; g.setColour(Colour(0xffb8ab98).withAlpha(0.16f + 0.2f * r.nextFloat())); g.fillEllipse(c + e * std::cos(b) - q, c + e * std::sin(b) - q, 2 * q, 2 * q); }
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue();
    if (!panel.look().knob.empty()) {
        if (!made.isValid() || std::abs(n - drawn) > 1e-5f || madeFor != panel.look().knobSize) {      /* between two pictures of the turn: both, by their share */
            drawn = n; madeFor = panel.look().knobSize; const float p = n * (FRAMES - 1); const int a = juce::jlimit(0, FRAMES - 2, (int)p); const int m = juce::roundToInt((p - (float)a) * 256), u = juce::roundToInt(shade * 256);
            const auto &A = panel.look().knob[(size_t)a], &B = panel.look().knob[(size_t)a + 1];
            made = juce::Image(juce::Image::ARGB, madeFor, madeFor, false, juce::SoftwareImageType());
            { juce::Image::BitmapData o(made, juce::Image::BitmapData::writeOnly), x(A, juce::Image::BitmapData::readOnly), y(B, juce::Image::BitmapData::readOnly);
            for (int r = 0; r < madeFor; r++) { auto *d = o.getLinePointer(r); auto *s = x.getLinePointer(r); auto *t = y.getLinePointer(r);
                for (int c = 0; c < madeFor * 4; c += 4) { const int al = t[c + juce::PixelARGB::indexA]; for (int k = 0; k < 4; k++) { const int v = (s[c + k] * (256 - m) + t[c + k] * m) >> 8; d[c + k] = (uint8_t)(k == juce::PixelARGB::indexA ? v : juce::jmin(al, v * u >> 8)); } } } }
            wear(madeFor);
        }
        exact(g, made, *this);
    }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { const float c = (float)getWidth() * 0.5f - 7; g.setColour(AMBER); g.drawEllipse(c - 49, c - 49, 98, 98, 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; swtd::gestureEnd(panel.proc.param(param)); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Pearl::Pearl(Panel &p, int pr, int v, juce::Point<int> at, juce::Rectangle<int> area) : param(pr), value(v), panel(p), centre(at) { setBounds(area); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(shownAs(pr, (float)v)); }
/* the groups are many players: POLY is lit, SOLO is the way back to one */
bool Pearl::on() const { if (param == MODE && juce::roundToInt(panel.proc.value(INST)) >= CHOIR) return value == 1; return juce::roundToInt(panel.proc.value(param)) == value; }
void Pearl::tick(float dt) { const float to = on() ? 1.0f : 0.0f; glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * 16); if (std::abs(glow - to) < 0.01f) glow = to; if (std::abs(glow - shown) > 0.004f || panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) repaint(); }
void Pearl::paint(juce::Graphics &g)
{
    shown = glow; const auto c = (centre - getPosition()).toFloat(); const float k = juce::jmax(0.0f, glow);
    auto disc = & { g.setGradientFill(q); g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r); };
    if (k < 1) { g.setColour(Colour(0xff0b1514).withAlpha(0.42f * (1 - k))); g.fillEllipse(c.x - 14.2f, c.y - 14.2f, 28.4f, 28.4f); }       /* unlit: the pearl rests in its own shade */
    {   /* traces of use, every pearl its own: a dull spot from the finger, a hair-thin scratch or two, grease at the rim */
        juce::Random r(param * 131 + value * 977 + 5); const float a = r.nextFloat() * 6.28f, d = 2 + 5 * r.nextFloat(), m = 7 + 5 * r.nextFloat(); juce::Graphics::ScopedSaveState keep(g); juce::Path round; round.addEllipse(c.x - 13.6f, c.y - 13.6f, 27.2f, 27.2f); g.reduceClipRegion(round);
        const juce::Point<float> q(c.x + d * std::cos(a), c.y + d * std::sin(a)); g.setGradientFill(juce::ColourGradient(Colour(0xff4a4034).withAlpha(0.16f + 0.12f * r.nextFloat()), q.x, q.y, Colour(0x004a4034), q.x + m, q.y, true)); g.fillEllipse(q.x - m, q.y - m, 2 * m, 2 * m);
        for (int i = 2 + r.nextInt(3); i > 0; i--) { const float b = r.nextFloat() * 6.28f, e = 10 * r.nextFloat(), w = r.nextFloat() * 6.28f, l = 4 + 9 * r.nextFloat(), x = c.x + e * std::cos(b), y = c.y + e * std::sin(b); g.setColour((r.nextInt(2) ? juce::Colours::white : juce::Colours::black).withAlpha(0.14f + 0.14f * r.nextFloat())); g.drawLine(x, y, x + l * std::cos(w), y + l * std::sin(w), 0.5f); }
        const float t = r.nextFloat() * 6.28f; juce::Path rim; rim.addCentredArc(c.x, c.y, 13, 13, 0, t, t + 1.2f + 1.5f * r.nextFloat(), true); g.setColour(Colour(0xff1d1812).withAlpha(0.20f + 0.15f * r.nextFloat())); g.strokePath(rim, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (k > 0) {
        juce::ColourGradient halo(AMBER.withAlpha(0.40f * k), c.x, c.y, AMBER.withAlpha(0.0f), c.x + 27, c.y, true); halo.addColour(0.50, AMBER.withAlpha(0.30f * k)); halo.addColour(0.74, AMBER.withAlpha(0.08f * k)); disc(27, halo);
        juce::ColourGradient in(Colour(0xfffff6da).withAlpha(0.96f * k), c.x, c.y, Colour(0xffe79a24).withAlpha(0.80f * k), c.x + 14.4f, c.y, true); in.addColour(0.45, Colour(0xffffe08a).withAlpha(0.92f * k)); disc(14.4f, in); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(AMBER); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Pearl::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (param == INST) { panel.choose(value); return; }
    if (param == MODE && juce::roundToInt(panel.proc.value(INST)) >= CHOIR) { if (value == 1) { panel.say("MODE   POLY"); return; } panel.choose(juce::roundToInt(panel.proc.value(INST))); }
    const float to = p->convertTo0to1((float)(param == MPE ? (on() ? 0 : 1) : value)); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); }
    panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

/* ---- the case.  three pictures: the keys open, half way, closed; every key takes its own mixture of them */
/* which keys are down for a note, by the player's real fingers (flutes and oboes: Boehm / conservatoire, one octave and the foot) */
void Case::fingers(int inst, int note, bool c[14])
{
    static constexpr int base[8] = { 60, 55, 48, 43, 36, 60, 53, 34 }; for (int i = 0; i < 14; i++) c[i] = false;
    const bool flute = inst < 5; if (flute) c[1] = c[2] = c[7] = c[11] = true; else if (inst < 7) c[0] = c[1] = c[5] = c[10] = true;      /* these rest on their holes */
    if (note < 0) return;
    if (inst == 7) { const int up = note - base[7]; for (int i = 0; i < 10; i++) c[i] = i < 10 - juce::jlimit(0, 10, up * 10 / 22) || (note * 7 + i * 5) % 10 < 3; return; }
    const int up = note - base[inst], s = ((up % 12) + 12) % 12; const bool low = up < 12;
    auto down = & { for (int i : l) c[i] = true; };
    if (flute) {
        c[11] = false;                                                              /* the little finger holds the D sharp key open */
        if (s == 0 && !low) down({ 3 }); else if (s != 1 || low) down({ 0, 3 });
        if (s <= 10 && (s > 1 || low)) down({ 4 });
        if (s <= 9 && (s > 1 || low)) down({ 5 }); if (s <= 8 && (s > 1 || low)) down({ 6 }); if (s == 8) c[7] = false;
        if (s == 6) down({ 10 }); if (s <= 5 && (s > 1 || low)) down({ 8 }); if (s <= 4 && (s > 1 || low)) down({ 9 }); if (s <= 3 && (s > 1 || low)) down({ 10 });
        if (s == 2 || (s < 2 && low)) c[11] = true;
        if (low && s <= 1) down({ 12 }); if (low && s == 0) down({ 13 });
        if (up >= 24) { c[4] = !c[4]; c[1] = up % 5 != 0; }
    } else {
        if (up >= 14) c[up >= 21 ? 1 : 0] = false;
        if (s != 1 || low) down({ 2 }); const bool on = s > 1 || low; if (s == 10) down({ 3 }); if (s <= 9 && on) down({ 3, 4 }); if (s <= 8 && on) down({ 6 }); if (s == 8) c[5] = false;
        if (s <= 6 && on) down({ 7 }); if (s <= 5 && on) down({ 8 }); if (s <= 4 && on) down({ 9 }); if (s <= 3 && on) down({ 11 }); if (s == 3) c[10] = false; if (low && s <= 1) down({ 12 }); if (low && s == 0) down({ 13 });
    }
}
void Case::fit(int wd, int h)
{
    pics::Rgb m[3]; pics::each(6, & { if (i < 3) state[i] = pics::sized(Panel::skinPicture(panel.skin, "winds") + juce::String(i) + "_jpg", wd, h); else m[i - 3] = pics::sized("who" + juce::String(i - 3) + "_png", wd, h); });
    const size_t n = (size_t)(wd * h); a.assign(n, 0); b.assign(n, 0); w.assign(n, 255); for (auto &r : row) { r.x0 = wd; r.y0 = h; r.x1 = r.y1 = 0; }
    for (int y = 0; y < h; y++) for (int x = 0; x < wd; x++) {      /* the two that share a pixel, and how */
        const size_t at = (size_t)(y * wd + x); int p = 0, q = 0, vp = -1, vq = -1; for (int i = 0; i < ROWS; i++) { const int v = m[i / 3].p[at * 3 + (size_t)(i % 3)]; if (v > vp) { q = p; vq = vp; p = i; vp = v; } else if (v > vq) { q = i; vq = v; } }
        a[at] = (uint8_t)p; b[at] = (uint8_t)q; w[at] = (uint8_t)(vp + vq > 0 ? 255 * vp / (vp + vq) : 255); if (w[at] > 252) w[at] = 255;
        for (int i : { p, q }) { auto &r = row[i]; if (i == q && w[at] == 255) continue; r.x0 = juce::jmin(r.x0, x); r.x1 = juce::jmax(r.x1, x + 1); r.y0 = juce::jmin(r.y0, y); r.y1 = juce::jmax(r.y1, y + 1); } }
    for (int i = 0; i < 8; i++) { auto &k = row[i].kx; k.clear(); const auto &t = KEYROW[i]; for (int j = 0; j + 1 < t.n; j++) k.push_back(juce::roundToInt((t.x[j] + t.x[j + 1]) * 0.5f * (float)wd / 1400.0f)); }
    out = juce::Image(juce::Image::RGB, wd, h, false, juce::SoftwareImageType()); draw({ 0, 0, wd, h }); repaint();
    if (!seedPic.isValid()) seedPic = pics::load("seeds_png");
}
int Case::who(juce::Point<int> p) const
{
    if (!out.isValid() || !getLocalBounds().contains(p)) return -1;
    const int x = p.x * out.getWidth() / getWidth(), y = p.y * out.getHeight() / getHeight(); const int i = a[(size_t)(y * out.getWidth() + x)]; return i < 8 ? i : -1;
}
void Case::mouseMove(const juce::MouseEvent &e) { const int h = who(e.getPosition()); if (h != hover) { hover = h; setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); if (h >= 0) panel.say(instName(h), 900); } }
void Case::mouseExit(const juce::MouseEvent &) { hover = -1; }
void Case::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(INST)); return; } if (const int i = who(e.getPosition()); i >= 0) panel.choose(i); }
void Case::blow(float dt, float breath)
{
    const float u = 1.0f; juce::Rectangle<float> dirty; auto box = & { return juce::Rectangle<float>(120, 120).withCentre({ s.x + 3, s.y + 4 }).expanded(6); };
    for (auto &s : seeds) {
        repaint(box(s).getSmallestIntegerContainer()); s.t += dt; const float push = 20 + 190 * breath;      /* the breath carries them, without it they sink */
        s.vx += (-push * (0.7f + 0.5f * s.size) - s.vx) * juce::jmin(1.0f, dt * 1.6f); s.vy += ((14 + 26 * std::sin(s.t * 1.7f + s.wob) + 18 * std::sin(s.t * 0.6f + 2 * s.wob)) * (0.5f + breath) - s.vy) * juce::jmin(1.0f, dt * 2);
        s.x += s.vx * dt * u; s.y += s.vy * dt * u; s.turn += s.spin * dt * (0.4f + breath); repaint(box(s).getSmallestIntegerContainer()); }
    seeds.erase(std::remove_if(seeds.begin(), seeds.end(),  { return s.t > s.life || s.x < -50 || s.y > 630 || s.y < -60; }), seeds.end());
    due += dt * breath * breath * 9.0f; if (breath < 0.02f) due = juce::jmin(due, 0.6f);
    while (due > 1 && seeds.size() < 36) { due -= 1; Seed s; const float w0 = 2.0f + 2.4f * rnd.nextFloat(); s.x = 1292 + 78 * std::cos(w0); s.y = 92 + 74 * std::sin(w0) * (rnd.nextBool() ? 1.0f : -1.0f); s.vx = -30 - 60 * breath; s.vy = -20 + 40 * rnd.nextFloat(); s.turn = 6.28f * rnd.nextFloat(); s.spin = 1.4f * (rnd.nextFloat() - 0.5f); s.size = 0.62f + 0.38f * rnd.nextFloat(); s.t = 0; s.life = 5 + 4 * rnd.nextFloat(); s.wob = 6.28f * rnd.nextFloat(); s.pic = rnd.nextInt(12); seeds.push_back(s); }
    due = juce::jmin(due, 2.0f);
}
void Case::step(float dt)
{
    if (!out.isValid()) return;
    const int inst = juce::roundToInt(panel.proc.value(INST)); float all = 0; juce::RectangleList<int> dirty; const int wd = out.getWidth(), h = out.getHeight();
    for (int i = 0; i < ROWS; i++) {
        auto &r = row[i]; const float br = i < 8 ? panel.proc.breathOf(i) : 0; all = juce::jmax(all, br);
        const bool lit = i == 8 || i == inst || (inst == CHOIR && (i == pk::alive::A_ALTO || i == pk::alive::A_BASS || i == pk::alive::A_CONTRA)) || (inst == ENSEMBLE && (i <= pk::alive::A_BASS || i == pk::alive::A_CONTRA));
        const float to = i == 8 ? 0.90f + 0.10f * juce::jmin(1.0f, all) : lit ? 1.0f + 0.10f * br : i == hover ? 0.76f : 0.44f; r.light = first || r.light < 0 ? to : r.light + (to - r.light) * juce::jmin(1.0f, dt * 7); if (std::abs(r.light - to) < 0.003f) r.light = to;
        bool wide = std::abs(r.light - r.dlight) > 0.006f || (r.light == to && r.light != r.dlight), keys = false;
        int xa = wd, xb = 0;
        if (i < 8) {
            bool c[14]; fingers(i, panel.proc.fingered(i), c); const int n = KEYROW[i].n;
            for (int j = 0; j < n; j++) { const float goal = c[j] ? 1.0f : 0.0f; float &k = r.key[j]; if (first) k = goal; const float go = dt * (goal > k ? 26.0f : 15.0f); k = goal > k ? juce::jmin(goal, k + go) : juce::jmax(goal, k - go);
                if (k != r.dkey[j]) { keys = true; r.dkey[j] = k; const int m = 3 + wd / 200; xa = juce::jmin(xa, j ? r.kx[(size_t)j - 1] - m : 0); xb = juce::jmax(xb, j + 1 < n ? r.kx[(size_t)j] + m : wd); } } }
        if (wide) { r.dlight = r.light; dirty.add({ r.x0, r.y0, r.x1 - r.x0, r.y1 - r.y0 }); }
        else if (keys) dirty.add(juce::Rectangle<int>::leftTopRightBottom(juce::jmax(r.x0, xa), r.y0, juce::jmin(r.x1, xb), r.y1));
    }
    first = false; dirty.consolidate();
    for (auto &q : dirty) if (!q.isEmpty()) { draw(q); const float s = (float)getWidth() / (float)wd; repaint((q.toFloat() * s).getSmallestIntegerContainer().expanded(1)); }
    juce::ignoreUnused(h); if (!seeds.empty() || all > 0.02f) blow(dt, juce::jmin(1.0f, all));
}
void Case::draw(juce::Rectangle<int> q)
{
    const int wd = out.getWidth(); q = q.getIntersection(out.getBounds()); if (q.isEmpty()) return;
    const float soft = juce::jmax(1.0f, (float)wd / 1400.0f * 3); struct Part { int16_t m[3]; }; int light[ROWS]; std::vector<Part> at((size_t)(q.getWidth() * ROWS));       /* for every column: this instrument's share of the three states, with its light */
    for (int i = 0; i < ROWS; i++) { const auto &r = row[i]; const int n = i < 8 ? KEYROW[i].n : 1; int j = 0; const float lit = 4096; light[i] = juce::roundToInt(256 * juce::jmax(0.0f, r.dlight));
        for (int x = 0; x < q.getWidth(); x++) { const float px = (float)(x + q.getX()); while (j + 1 < n && px > (float)r.kx[(size_t)j]) j++;
            float k = r.dkey[j]; if (j > 0) { const float d = (px - (float)r.kx[(size_t)j - 1]) / soft; if (d < 1) k = r.dkey[j - 1] + (k - r.dkey[j - 1]) * (0.5f + 0.5f * d); } if (j + 1 < n) { const float d = ((float)r.kx[(size_t)j] - px) / soft; if (d < 1) k += (r.dkey[j + 1] - k) * (0.5f - 0.5f * d); }
            auto &p = at[(size_t)(i * q.getWidth() + x)]; const float o = juce::jmax(0.0f, 1 - 2 * k), c = juce::jmax(0.0f, 2 * k - 1); p.m[0] = (int16_t)(lit * o); p.m[2] = (int16_t)(lit * c); p.m[1] = (int16_t)(lit * (1 - o - c)); } }
    juce::Image::BitmapData o(out, q.getX(), q.getY(), q.getWidth(), q.getHeight(), juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) {
        size_t s = (size_t)((y + q.getY()) * wd + q.getX()); uint8_t *d = o.getLinePointer(y); const uint8_t *p0 = &state[0].p[s * 3], *p1 = &state[1].p[s * 3], *p2 = &state[2].p[s * 3];
        for (int x = 0; x < q.getWidth(); x++, s++, p0 += 3, p1 += 3, p2 += 3, d += o.pixelStride) {
            const Part &u = at[(size_t)(a[s] * q.getWidth() + x)]; int m0 = u.m[0], m1 = u.m[1], m2 = u.m[2], L = light[a[s]]; const int f = w[s];
            if (f < 255) { const Part &v = at[(size_t)(b[s] * q.getWidth() + x)]; m0 = (m0 * f + v.m[0] * (255 - f)) / 255; m1 = (m1 * f + v.m[1] * (255 - f)) / 255; m2 = (m2 * f + v.m[2] * (255 - f)) / 255; L = (L * f + light[b[s]] * (255 - f)) / 255; }
            auto one = & { return (p0[k] * m0 + p1[k] * m1 + p2[k] * m2 + 2048) >> 12; }; const int cr = one(0), cg = one(1), cb = one(2);
            if (L < 256) { const int top = juce::jmax(cr, cg, cb); L += ((256 - L) * ((top * top * top) >> 16) * 5) >> 11; }      /* in the shade metal keeps its glints */
            d[juce::PixelRGB::indexR] = (uint8_t)juce::jmin(255, cr * L >> 8); d[juce::PixelRGB::indexG] = (uint8_t)juce::jmin(255, cg * L >> 8); d[juce::PixelRGB::indexB] = (uint8_t)juce::jmin(255, cb * L >> 8); } }
}
void Case::paint(juce::Graphics &g)
{
    if (!out.isValid()) { g.fillAll(Colour(0xff06211f)); return; }
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.drawImage(out, getLocalBounds().toFloat());
    if (seeds.empty() || !seedPic.isValid()) return;
    juce::Graphics::ScopedSaveState keep(g); juce::Path edge; edge.addRoundedRectangle(getLocalBounds().toFloat().reduced(3), 11); g.reduceClipRegion(edge); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    for (auto &s : seeds) {
        const float k = juce::jmin(1.0f, s.t * 4) * juce::jmin(1.0f, (s.life - s.t) * 0.8f), z = 0.64f * s.size; if (k <= 0) continue;
        const auto im = seedPic.getClippedImage({ s.pic * 160, 0, 160, 160 }); const auto t = juce::AffineTransform::translation(-80, -80).rotated(s.turn).scaled(z);
        g.setColour(juce::Colours::black.withAlpha(0.45f * k)); g.drawImageTransformed(im, t.translated(s.x + 7, s.y + 9), true); g.setOpacity(k); g.drawImageTransformed(im, t.translated(s.x, s.y)); }
}

Panel::Panel(PustekuchenProcessor &p) : proc(p), window(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    window.setBounds(WINDOW); addAndMakeVisible(window);
    auto pearl = & { addAndMakeVisible(pearls.add(new Pearl(*this, pr, v, at, r))); };
    pearl(MODE, 0, { col(0) - 28, 790 }, { 50, 763, 98, 54 }); pearl(MODE, 1, { col(0) - 28, 846 }, { 50, 819, 98, 54 }); pearl(MPE, 1, { col(11), YK }, { col(11) - 40, 778, 80, 80 });
    pearl(INST, CHOIR, { 372, 661 }, { 340, 629, 150, 64 }); pearl(INST, ENSEMBLE, { 1070, 661 }, { 962, 629, 140, 64 });
    for (int i = 0; i < 10; i++) { auto *c = controls.add(new Control(*this, rowK[i])); c->setBounds(col(i + 1) + 7 - KNOB / 2, YK + 7 - KNOB / 2, KNOB, KNOB); addAndMakeVisible(c); }
    help.withManual(kManual, "PUSTEKUCHEN"); help.setBounds(244, 647, 28, 28); addAndMakeVisible(help); kofi.setBounds(280, 647, 28, 28); addAndMakeVisible(kofi);
    tag = pics::load("swtdr34mztag_png");
    skin = juce::jlimit(0, (int)std::size(SKINS) - 1, winsize::kept("skin", 0));
    skinButton.setBounds(322, 645, 150, 32); skinButton.label = SKINS[skin].name; skinButton.onClick = [this] { skinMenu(); }; addAndMakeVisible(skinButton);
    entry.setBounds(NAME.reduced(2, 2)); entry.setFont(juce::Font(juce::FontOptions(face)).withHeight(20)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff17130a)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
/* a section: the knobs under its name, the name itself is the click */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; const float w = 1400.0f / 12;
    for (auto q : { std::pair<int, int> { 0, 1 }, { 2, 4 }, { 5, 6 }, { 7, 7 }, { 8, 9 }, { 10, 11 } }) {
        const float x = 50 + w * (float)q.first, wide = w * (float)(q.second - q.first + 1);
        v.push_back({ { x + 2, 722, wide - 4, 194 }, juce::Rectangle<float>(x, 722, wide, 26).withSizeKeepingCentre(116, 26) }); }
    return v;
}
/* the picture's name in BinaryData: skin_oil_panel.jpg is skin_oil_panel */
juce::String Panel::skinPicture(int n, const char *part)
{
    const juce::String f = SKINS[n].file, wf = SKINS[n].winds;
    if (juce::String(part) == "winds") return wf.isEmpty() ? juce::String(part) : "skin_" + wf + "_" + part;
    return f.isEmpty() ? juce::String(part) : "skin_" + f + "_" + part;
}
void Panel::setSkin(int n)
{
    n = juce::jlimit(0, (int)std::size(SKINS) - 1, n); if (n == skin) return;
    skin = n; winsize::keep("skin", n);
    skinButton.label = SKINS[n].name; skinButton.repaint();
    plain.px = closer.px = 0; if (lastS > 0) fit(lastS, lastNear);
    say(juce::String("SKIN   ") + SKINS[n].name);
}
void Panel::skinMenu()
{
    juce::PopupMenu m; m.addSectionHeader("SKIN");
    for (int i = 0; i < (int)std::size(SKINS); i++) m.addItem(i + 1, SKINS[i].name, true, i == skin);
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(skinButton), me { if (me != nullptr && r > 0) me->setSkin(r - 1); });
}
void SkinButton::paintButton(juce::Graphics &g, bool over, bool)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f);
    g.setColour(Colour(0xff0b1012).withAlpha(over ? 1.0f : 0.9f)); g.fillRoundedRectangle(c, 6);
    g.setColour(AMBER.withAlpha(over ? 1.0f : 0.75f)); g.drawRoundedRectangle(c.reduced(0.5f), 5.5f, 1.4f);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.setColour(AMBER.withAlpha(0.85f)); g.drawText("SKINS", c.reduced(8, 3).withWidth(46).withHeight(11), juce::Justification::centredLeft, false);
    g.setFont(juce::Font(juce::FontOptions(11.5f)));
    g.setColour(INK); g.drawText(label, c.reduced(8, 14), juce::Justification::centredLeft, true);
}
void Panel::fit(double s, double near)
{
    lastS = s; lastNear = near;
    auto at = s { return juce::jmax(1, juce::roundToInt(v * s)); }; bool changed = zoomed != (near > 0); zoomed = near > 0; near = juce::jmin(near, 2.0);
    if (std::abs(s - plain.px) > 1e-4) { window.fit(at(WINDOW.getWidth()), at(WINDOW.getHeight())); make(plain, s, skin); changed = true; }
    if (zoomed && near <= s) near = s;
    if (zoomed && std::abs(near - closer.px) > 1e-4) { make(closer, near, skin); changed = true; }
    if (changed) repaint();
}
void Panel::make(Look &l, double s, int skin)
{
    auto at = s { return juce::jmax(1, juce::roundToInt(v * s)); }; l.px = s; auto &knob = l.knob;
    l.back = pics::image(pics::sized(skinPicture(skin, "panel") + "_jpg", at(W), at(H)));
    const int knobSize = l.knobSize = at(KNOB); knob.clear(); for (int i = 0; i < FRAMES; i++) knob.emplace_back(juce::Image::ARGB, knobSize, knobSize, true, juce::SoftwareImageType());
    const auto sheet = pics::unpack(pics::load("knobs_jpg")), mask = pics::unpack(pics::load("knobs_alpha_png")); const int q = mask.w;
    auto put = & {      /* RGBA, premultiplied, scaled */
        std::vector<uint8_t> r((size_t)(to.getWidth() * to.getHeight() * 4)); pics::scale(src.data(), from, from, from * 4, r.data(), to.getWidth(), to.getHeight(), 4);
        juce::Image::BitmapData b(to, juce::Image::BitmapData::writeOnly); const uint8_t *c = r.data();
        for (int y = 0; y < to.getHeight(); y++) for (int x = 0; x < to.getWidth(); x++, c += 4) ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB(c[3], juce::jmin(c[0], c[3]), juce::jmin(c[1], c[3]), juce::jmin(c[2], c[3]));
    };
    pics::each(FRAMES, & {
        std::vector<uint8_t> t((size_t)(q * q * 4)); const int ox = i % 12 * q, oy = i / 12 * q;
        for (int y = 0; y < q; y++) for (int x = 0; x < q; x++) { const uint8_t *c = &sheet.p[(size_t)(((oy + y) * sheet.w + ox + x) * 3)]; uint8_t *o = &t[(size_t)((y * q + x) * 4)]; const int a = mask.p[(size_t)((y * q + x) * 3)]; for (int k = 0; k < 3; k++) o[k] = (uint8_t)(c[k] * a / 255); o[3] = (uint8_t)a; }
        put(t, q, knob[(size_t)i]);
    });
}
void Panel::paint(juce::Graphics &g)
{
    if (const auto &back = look().back; back.isValid()) g.drawImage(back, getLocalBounds().toFloat()); else g.fillAll(Colour(0xff0b0a0a));
    { const juce::Rectangle<float> m(71, 645, 242, 32); g.setGradientFill(juce::ColourGradient(Colour(0xff131211), m.getCentreX(), m.getCentreY(), Colour(0xff080808), m.getX(), m.getY(), true)); g.fillRoundedRectangle(m, 4); }
    if (tag.isValid()) { g.setOpacity(0.86f); g.drawImage(tag, juce::Rectangle<float>(80, 649, 156, 24), juce::RectanglePlacement::centred); g.setOpacity(1.0f); }
    const auto r = DISPLAY.toFloat(); g.setGradientFill(juce::ColourGradient(Colour(0xff151107), r.getCentreX(), r.getCentreY(), Colour(0xff080604), r.getX(), r.getY(), true)); g.fillRoundedRectangle(r, 4);
    const juce::String t = shown >= 0 ? juce::String(shown == VIB ? "DEPTH" : shown == ROOM ? "MIX" : DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName();
    { auto f = juce::Font(juce::FontOptions(face)).withHeight(21).withExtraKerningFactor(0.06f); const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 8; if (w > room) f = f.withHeight(juce::jmax(12.0f, 21 * room / w)); g.setFont(f); }
    for (int i = 0; i < 8; i++) { const float a = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(AMBER.withAlpha(0.055f)); g.drawText(t, NAME.toFloat().translated(2.2f * std::cos(a), 2.2f * std::sin(a)), juce::Justification::centred, false); }
    g.setColour(INK); g.drawText(t, NAME, juce::Justification::centred, false);
    auto arrow = & { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(AMBER.withAlpha(0.9f)); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1);
    g.setColour(AMBER.withAlpha(0.8f)); g.setFont(juce::Font(juce::FontOptions(face)).withHeight(14).withExtraKerningFactor(0.06f)); g.drawText(entry.isVisible() ? "OK" : "SAVE", SAVE, juce::Justification::centred, false); g.drawRoundedRectangle(SAVE.toFloat().withSizeKeepingCentre(46, 20), 4, 1.0f);
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.10f), r.getX() + 60, r.getY(), juce::Colours::transparentWhite, r.getX() + 90, r.getBottom() + 6, false)); g.fillRect(r); }
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int i)
{
    const int now = juce::roundToInt(proc.value(INST)); if (i == now) { if (i < CHOIR) { say(instName(i)); return; } i = lastSolo; }
    auto *p = proc.param(INST); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->convertTo0to1((float)i)); say(instName(i));
}
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), me, own, u {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1); const bool over = isMouseOver();
    g.setColour(Colour(0xff0b1012).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(Colour(0xffffcf5c).withAlpha(over ? 1.0f : 0.8f)); g.drawEllipse(c.reduced(0.6f), 1.2f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Panel::tick(float dt)
{
    if (const int i = juce::roundToInt(proc.value(INST)); i < CHOIR) lastSolo = i;
    window.step(dt); for (auto *k : pearls) k->tick(dt);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

PustekuchenEditor::PustekuchenEditor(PustekuchenProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, Colour(0xffffcf5c), Colour(0xffffcf5c)), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "pustekuchen", kTips);
    tips->setFinder(this {
        swtd::Found f; if (auto *k = dynamic_cast<pk_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<pk_ui::Pearl *>(&c)) f.label = b->param == MPE ? juce::String("MPE") : shownAs(b->param, (float)b->value);
        else if (&c == &panel.skinButton) f.label = "SKINS";
        else if (&c == &panel.window) f.label = "THE CASE";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("PUSTEKUCHEN", false);
    if (welcome::pending("PUSTEKUCHEN")) {
        welcome::Card::Info i; i.plugin = "PUSTEKUCHEN"; i.title = "Pustekuchen"; i.signature = { "DEEP CHOIR", "ENSEMBLE", "BASSOON" }; i.glow = Colour(0xffffcf5c);
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<PustekuchenEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
PustekuchenEditor::~PustekuchenEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double PustekuchenEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void PustekuchenEditor::timerCallback()      /* also when the window moves to a screen with other pixels */
{
    const double s = wanted(), near = zoom.zoomedSection() < 0 ? 0.0 : s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth());
    if (std::abs(near - nearBefore) < 1e-4) panel.fit(s, near);      /* (under way to a section: wait) */
    nearBefore = near; startTimer(150);
}
void PustekuchenEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
