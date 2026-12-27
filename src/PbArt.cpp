/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BRUTKASTEN) */
#include "PbArt.h"
#include "BrkParts.h"
#include "ui/Look.h"
#include "ui/P6Parts.h"
#include <cmath>

using namespace juce;
using f5ui::Face;

namespace pb
{
namespace
{
constexpr float PI = MathConstants<float>::pi;
/* the lamp: up and to the left of the synth */
const Point<float> LIGHT(-0.6f, -0.8f);
float lum(float a) { return std::sin(a) * LIGHT.x - std::cos(a) * LIGHT.y; }   /* a facet facing a (from up, clockwise) */
Point<float> dirOf(float a) { return {std::sin(a), -std::cos(a)}; }

/* the coat's flake: a small tile of fine grain, drawn at the screen's own pixels */
const Image &flake()
{
    static Image im = [] {
        Image t(Image::ARGB, 160, 160, true, SoftwareImageType());
        Image::BitmapData bd(t, Image::BitmapData::writeOnly);
        Random r(4711);
        for (int y = 0; y < 160; y++)
            for (int x = 0; x < 160; x++) {
                float v = r.nextFloat();
                uint8 a = (uint8)(v > 0.985f ? 34 : v > 0.93f ? 14 : v < 0.05f ? 18 : 6);
                bd.setPixelColour(x, y, (v > 0.5f ? Colours::white : Colours::black).withAlpha(a));
            }
        return t;
    }();
    return im;
}

void tri(Path &p, Point<float> a, Point<float> b, Point<float> c)
{
    p.startNewSubPath(a);
    p.lineTo(b);
    p.lineTo(c);
    p.closeSubPath();
}
} // namespace

/* ---------------------------------------------------------------- skins --- */
const char *const SKIN_NAME[NSKIN] = {"Original Blue", "Green", "Rainbow", "Red", "Platinum", "White & Pink",
                                      "Blue, Pink & Black", "Custom Pimping", "Cyber Black & Green", "Custom Heat",
                                      "Sunrise Orange & Purple", "Midas Gold Touch"};
namespace
{
int curSkin = 0;
float knobFx = 0.5f, knobFy = 0.5f;
std::vector<std::pair<Rectangle<float>, bool>> areas;   /* (rectangle, dark) as drawn, for printAt */

struct Theme {
    uint32 field, glow, trace, trace2, matrix, litBar;
    uint32 accent;          /* the filter's and envelopes' blocks, 0: as the other fields */
    uint32 coat[6];         /* the panel's gradient (the first three skins have their own) */
    uint32 streak[3];       /* paint strokes over the coat, 0: none */
    uint32 metal1, metal2;  /* the chassis */
    uint32 env;             /* the VELO / DELAY strips */
    bool light;             /* dark print */
    bool whiteCaps;
    bool names;             /* DR.KRYOVAK down the sides */
    uint32 nameColour;
};
const Theme THEME[NSKIN] = {
    {0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xff2a3d51, 0xfff6f9ff, 0, {}, {}, 0, 0, 0xff23282e, false, false, false, 0},
    {0x8c14180a, 0xffd8f0ff, 0xffc8ff3a, 0xffffffff, 0xd0182008, 0xffd8ff70, 0, {}, {}, 0xff41464d, 0xff121418, 0xff23282e, false, false, false, 0},
    {0x8a10121c, 0xffff2a36, 0xffff3040, 0xff6fe9ff, 0xd0141826, 0xffff5560, 0, {}, {}, 0xff41464d, 0xff121418, 0xff23282e, false, false, false, 0},
    {0x80200205, 0xffff9a2e, 0xff35f0e6, 0xffff4a4a, 0xd0300508, 0xffff9a2e, 0, {}, {}, 0xff41464d, 0xff121418, 0xff23282e, false, true, false, 0},
    /* 4 platinum */
    {0x66ffffff, 0xffff7a1e, 0xffff8a2a, 0xffa050ff, 0xd8d6d8dc, 0xffff8a2a, 0,
     {0xffd9dbde, 0xffaeb2b8, 0xffeceef0, 0xffa4a8ae, 0xffcfd2d6, 0xff9ca0a6}, {}, 0xff5a2a86, 0xff190b30, 0xff8b8f95, true, true, false, 0},
    /* 5 white and pink */
    {0xaaf4f7fa, 0xffff28c8, 0xffff2ec4, 0xffff9ae4, 0xe6eef2f6, 0xffff3ccc, 0,
     {0xffffffff, 0xfff4f6f9, 0xffffffff, 0xffeef1f5, 0xffffffff, 0xfff2f4f8}, {0xff00c8b4, 0xffd8ee10, 0xff1478a0}, 0xffe9edf2, 0xffb4bcc8, 0xffc3c9d2, true, false, false, 0},
    /* 6 blue, pink and black */
    {0x6605081e, 0xffff20e0, 0xffff2ec8, 0xff9a40ff, 0xd0081250, 0xffffffff, 0,
     {0xff0a1878, 0xff1038c8, 0xff1450e0, 0xff0c2cb0, 0xff0a1c80, 0xff050c48}, {}, 0xff1c1650, 0xff05040f, 0xff0a1038, false, false, false, 0},
    /* 7 custom pimping */
    {0xee12171a, 0xffff3a1a, 0xff46c8ff, 0xffff6a30, 0xf0dfe4e8, 0xffff4a30, 0xf297f50a,
     {0xffdfe4e8, 0xffc3cad2, 0xffe8ecef, 0xffb8c0c8, 0xffd8dde2, 0xffc0c8d0}, {0xff8cf000, 0xffb6ff20, 0xff62d800}, 0xff30363e, 0xff0c0e12, 0xff1a2226, true, false, true, 0xff38d8ff},
    /* 8 cyber black and green */
    {0xc0050807, 0xff2cff70, 0xff20ffb0, 0xff18c8d8, 0xe0040806, 0xff50ff80, 0,
     {0xff101416, 0xff040606, 0xff0c1210, 0xff020303, 0xff0a0f0e, 0xff050707}, {0xffff6a1a, 0xff2098ff, 0xff9a40ff}, 0xff1c3a3a, 0xff040c0c, 0xff101816, false, false, false, 0},
    /* 9 custom heat */
    {0xaaf1f2f4, 0xff10e8ff, 0xff20e0ff, 0xffff8a10, 0xe6e8eaee, 0xff20e8ff, 0xf2ff6a00,
     {0xfff4f4f6, 0xffdfe1e6, 0xfff8f8fa, 0xffd6d9e0, 0xffeeeff2, 0xffdcdee4}, {0xff3a0c86, 0xffff6a00, 0xff4a14a0}, 0xff33363e, 0xff0e0f13, 0xff30106e, true, false, true, 0xffff7a10},
    /* 10 sunrise */
    {0x6612041c, 0xffff1e8c, 0xffff2ea0, 0xff30d8ff, 0xd0280a3a, 0xffff3c98, 0,
     {0xff3a0c58, 0xff66187a, 0xff9a2870, 0xffd25a3c, 0xfff0842a, 0xffc0501e}, {}, 0xff4a4650, 0xff141018, 0xff240a30, false, false, false, 0},
    /* 11 Midas gold */
    {0x55140c00, 0xfff4f6ff, 0xffffffff, 0xffffe6a0, 0xd0382806, 0xffffffff, 0,
     {0xff5c420c, 0xffa87c1c, 0xffc8a038, 0xff8c6410, 0xffb48c28, 0xff4c340a}, {}, 0xff4c4a46, 0xff121212, 0xff2a1e06, false, false, false, 0},
};
const Theme &theme() { return THEME[curSkin]; }

/* the knobs' colours by their place (blue / pink / black and Midas), 0: black caps */
uint32 capTint()
{
    const float x = knobFx, y = knobFy;
    if (curSkin == 6) {
        const uint32 pink = 0xffff1ee0, cyan = 0xff10d8f0, yellow = 0xfff6ee10;
        if (x > 0.87f) return cyan;
        if (x > 0.68f && y < 0.40f) return cyan;
        if (x > 0.68f && y < 0.58f) return x > 0.80f ? cyan : yellow;
        if (y > 0.64f) return yellow;
        if (x < 0.14f) return y > 0.42f ? yellow : pink;
        if (y > 0.54f) return yellow;
        if (y > 0.36f && x < 0.34f) return cyan;
        if (y > 0.25f && x < 0.20f) return cyan;
        return pink;
    }
    if (curSkin == 11) {
        const uint32 c[3] = {0xff58e020, 0xfff07808, 0xff14508c};
        const int col = (int)(x * 17.0f), row = (int)(y * 9.0f);
        return c[(col + 2 * row) % 3];
    }
    return 0;
}

void streaks(Graphics &g, Rectangle<float> r)
{
    if (theme().streak[0] == 0)
        return;
    Random rnd(31 + curSkin);
    const float w = r.getWidth(), h = r.getHeight();
    const bool bold = curSkin == 7 || curSkin == 9;
    const int n = bold ? 14 : 26;
    for (int i = 0; i < n; i++) {
        const Point<float> a(r.getX() + w * (rnd.nextFloat() * 0.95f - 0.1f), r.getY() + h * (0.15f + rnd.nextFloat() * 0.95f));
        const float len = w * (bold ? 0.2f + 0.3f * rnd.nextFloat() : 0.1f + 0.22f * rnd.nextFloat());
        const Point<float> b(a.x + len, a.y - len * (0.3f + 0.35f * rnd.nextFloat()));
        const float thick = h * (bold ? 0.018f + 0.035f * rnd.nextFloat() : 0.004f + 0.012f * rnd.nextFloat());
        const Point<float> mid((a.x + b.x) * 0.5f + len * 0.08f, (a.y + b.y) * 0.5f + len * 0.1f);
        Path p;
        p.startNewSubPath(a);
        p.quadraticTo(mid.translated(-thick * 0.5f, -thick), b);
        p.quadraticTo(mid.translated(thick * 0.5f, thick), a);
        p.closeSubPath();
        g.setColour(Colour(theme().streak[i % 3]).withAlpha(0.95f));
        g.fillPath(p);
    }
}

void skinCoat(Graphics &g, Rectangle<float> r)
{
    auto at = [&r](float x, float y) { return Point<float>(r.getX() + r.getWidth() * x, r.getY() + r.getHeight() * y); };
    ColourGradient cg;
    cg.point1 = at(0.0f, 0.0f);
    cg.point2 = at(1.0f, curSkin == 3 ? 1.0f : 0.55f);
    cg.isRadial = false;
    if (curSkin == 1) {
        const uint32 c[] = {0xff4f8f1c, 0xff8cb41e, 0xffb08a1c, 0xffa8305c, 0xff8a7a1a, 0xff4d7a18};
        for (int i = 0; i < 6; i++)
            cg.addColour(i / 5.0, Colour(c[i]));
    } else if (curSkin == 2) {
        const uint32 c[] = {0xff8a93b8, 0xff20b8d8, 0xff3a62d8, 0xffb048c8, 0xffe85a6a, 0xffe8c840, 0xff30c8b0, 0xffc060b0};
        for (int i = 0; i < 8; i++)
            cg.addColour(i / 7.0, Colour(c[i]));
    } else if (curSkin == 3) {
        cg.addColour(0.0, Colour(0xff8c1016));
        cg.addColour(0.5, Colour(0xff6e080e));
        cg.addColour(1.0, Colour(0xff3c0306));
    } else {
        for (int i = 0; i < 6; i++)
            cg.addColour(i / 5.0, Colour(theme().coat[i]));
    }
    g.setGradientFill(cg);
    g.fillRect(r);
    if (curSkin == 2) {   /* the holographic foil: soft pools of colour */
        Random rnd(2026);
        const uint32 c[] = {0xff00ffee, 0xffff40c0, 0xfffff060, 0xff50ff80, 0xff4060ff};
        for (int i = 0; i < 22; i++) {
            const auto p = at(rnd.nextFloat(), rnd.nextFloat());
            const float rad = r.getHeight() * (0.15f + 0.3f * rnd.nextFloat());
            const Colour col(c[i % 5]);
            g.setGradientFill(ColourGradient(col.withAlpha(0.45f), p.x, p.y, col.withAlpha(0.0f), p.x + rad, p.y, true));
            g.fillEllipse(Rectangle<float>(rad * 2.0f, rad * 2.0f).withCentre(p));
        }
    }
    if (curSkin == 4 || curSkin == 11) {   /* brushed metal */
        Random rnd(77);
        for (int i = 0; i < 420; i++) {
            const float y = r.getY() + rnd.nextFloat() * r.getHeight();
            g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.05f));
            g.fillRect(r.getX(), y, r.getWidth(), 0.8f);
        }
    }
    streaks(g, r);
}

/* DR.KRYOVAK down the left cheek, and in katakana down the right one */
void sideName(Graphics &g, Rectangle<float> r, bool right)
{
    g.setColour(Colour(theme().nameColour));
    if (!right) {
        Graphics::ScopedSaveState ss(g);
        g.addTransform(AffineTransform::rotation(-MathConstants<float>::halfPi, r.getCentreX(), r.getCentreY()));
        g.setFont(f5ui::logoFont(true, 34.0f));
        g.drawText("DR.KRYOVAK", Rectangle<float>(r.getHeight() * 0.8f, r.getWidth()).withCentre(r.getCentre()), Justification::centred, false);
        return;
    }
    const juce_wchar kana[] = {0x30C9, 0x30AF, 0x30BF, 0x30FC, 0x30FB, 0x30AF, 0x30EA, 0x30AA, 0x30F4, 0x30A1, 0x30AF};
    const float step = 36.0f, top = r.getCentreY() - step * 5.5f;
    g.setFont(Font(FontOptions(30.0f, Font::bold)));
    for (int i = 0; i < 11; i++) {
        auto cell = Rectangle<float>(r.getWidth(), step).withCentre({r.getCentreX(), top + step * ((float)i + 0.5f)});
        if (kana[i] == 0x30FC)   /* (the long mark stands upright in vertical writing) */
            g.fillRoundedRectangle(Rectangle<float>(4.0f, step * 0.75f).withCentre(cell.getCentre()), 2.0f);
        else
            g.drawText(String::charToString(kana[i]), cell, Justification::centred, false);
    }
}
} // namespace

int skin() { return curSkin; }
Colour matrixColour() { return Colour(theme().matrix); }
Colour envColour() { return Colour(theme().env); }
void setSkin(int s) { curSkin = jlimit(0, NSKIN - 1, s); }
void knobAt(float fx, float fy)
{
    knobFx = fx;
    knobFy = fy;
}
void noteArea(Rectangle<float> r, bool dark) { areas.push_back({r, dark}); }
Colour printAt(Point<float> p)
{
    if (!theme().light)
        return col::print;
    for (auto it = areas.rbegin(); it != areas.rend(); ++it)
        if (it->first.contains(p))
            return it->second ? col::print : col::ink;
    return col::ink;
}

void chassis(Graphics &g, Rectangle<float> r, int seed)
{
    Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.getSmallestIntegerContainer());
    g.setGradientFill(ColourGradient(Colour(theme().metal1), r.getX(), r.getY(), Colour(theme().metal2), r.getRight(), r.getBottom(), false));
    g.fillRect(r);
    const bool tall = r.getHeight() > r.getWidth();
    const float len = tall ? r.getHeight() : r.getWidth(), wid = tall ? r.getWidth() : r.getHeight();
    auto pt = [&](float along, float across) {
        return tall ? Point<float>(r.getX() + across, r.getY() + along) : Point<float>(r.getX() + along, r.getY() + across);
    };
    const bool named = theme().names && tall;
    Random rnd(seed);
    for (int i = 0; i < (named ? 0 : 6); i++) {
        const float a = rnd.nextFloat() * len * 0.7f, l = len * (0.12f + 0.22f * rnd.nextFloat());
        const float x = wid * (0.18f + 0.55f * rnd.nextFloat()), dx = wid * 0.2f;
        Path p;
        p.startNewSubPath(pt(a, x));
        p.lineTo(pt(a + l * 0.4f, x));
        p.lineTo(pt(a + l * 0.4f + dx, x + dx));
        p.lineTo(pt(a + l, x + dx));
        const Colour c(i % 3 == 2 ? theme().trace2 : theme().trace);
        g.setColour(c.withAlpha(0.22f));
        g.strokePath(p, PathStrokeType(6.0f));
        g.setColour(c);
        g.strokePath(p, PathStrokeType(1.6f));
        g.fillEllipse(Rectangle<float>(5.0f, 5.0f).withCentre(pt(a, x)));
    }
    if (named)
        sideName(g, r, r.getX() > 1.0f);
    for (float a : {14.0f, len - 14.0f}) {   /* screws */
        const auto p = pt(a, wid * 0.5f);
        g.setColour(Colour(0xff9aa0a8));
        g.fillEllipse(Rectangle<float>(13.0f, 13.0f).withCentre(p));
        g.setColour(Colour(0xff23262a));
        g.drawLine(p.x - 4.0f, p.y - 4.0f, p.x + 4.0f, p.y + 4.0f, 1.8f);
    }
}

void coat(Graphics &g, Rectangle<float> r)
{
    areas.clear();
    if (curSkin != 0) {
        skinCoat(g, r);
        return;
    }
    /* steel blue, a hair darker to the top, the lamp's broad pool up left running out over the coat */
    g.setGradientFill(ColourGradient(col::blue.darker(0.12f), r.getX(), r.getY(), col::blue.brighter(0.06f), r.getX(), r.getBottom(), false));
    g.fillRect(r);
    ColourGradient pool(Colours::white.withAlpha(0.075f), r.getX() + r.getWidth() * 0.22f, r.getY() - r.getHeight() * 0.2f,
                        Colours::white.withAlpha(0.0f), r.getX() + r.getWidth() * 0.62f, r.getY() + r.getHeight() * 0.9f, true);
    pool.addColour(0.45, Colours::white.withAlpha(0.03f));
    g.setGradientFill(pool);
    g.fillRect(r);
    const float sc = jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    g.setFillType(FillType(flake(), AffineTransform::scale(1.0f / sc)));
    g.fillRect(r);
}

void field(Graphics &g, Rectangle<float> r, Colour fill, const String &name, Colour stripe, bool rim, float tabCx)
{
    const bool accent = theme().accent != 0 && (name.startsWith("STEINER") || name.endsWith(" ENV"));
    const Colour paint = curSkin == 0 ? fill : Colour(accent ? theme().accent : theme().field);
    g.setColour(paint);
    g.fillRect(r);
    noteArea(r, !theme().light || (paint.getAlpha() > 200 && paint.getPerceivedBrightness() < 0.4f));
    /* a faint sheen of the lamp in the coat of the field, the edge a hair darker */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.035f), r.getX(), r.getY(), Colours::white.withAlpha(0.0f), r.getRight(), r.getBottom(), false));
    g.fillRect(r);
    if (rim) {
        g.setColour(Colours::black.withAlpha(0.35f));
        g.drawRect(r, 0.8f);
    }
    if (name.isEmpty())
        return;
    g.setColour(stripe);
    g.fillRect(r.withHeight(3.0f));
    auto f = f5ui::font(Face::label, 10.5f).boldened();
    const float tw = f5ui::textWidth(f, name) + 30.0f, th = 12.0f, cx = tabCx > 0.0f ? tabCx : r.getCentreX();
    Path tab;
    tab.startNewSubPath(cx - tw * 0.5f, r.getY() + 2.0f);
    tab.lineTo(cx + tw * 0.5f, r.getY() + 2.0f);
    tab.lineTo(cx + tw * 0.5f - 5.0f, r.getY() + th);
    tab.lineTo(cx - tw * 0.5f + 5.0f, r.getY() + th);
    tab.closeSubPath();
    g.fillPath(tab);
    g.setColour(col::ink);
    g.setFont(f);
    g.drawText(name, Rectangle<float>(tw, th - 1.0f).withCentre({cx, r.getY() + th * 0.5f + 1.0f}), Justification::centred, false);
}

void box(Graphics &g, Rectangle<float> r, const String &t, float size, Colour c)
{
    g.setColour(c);
    g.drawRect(r, 1.0f);
    g.setFont(f5ui::font(Face::label, size).boldened());
    g.drawText(t, r, Justification::centred, false);
}

void ticks(Graphics &g, Point<float> c, float r0, float r1, Colour ink, bool zero)
{
    const int n = 31;
    for (int i = 0; i < n; i++) {
        const float a = (-150.0f + 300.0f * (float)i / (float)(n - 1)) * PI / 180.0f;
        const bool lng = i == 0 || i == n - 1 || (zero && i == n / 2);
        const float e = lng ? r1 + (r1 - r0) * 0.25f : r1;
        const auto d = dirOf(a);
        g.setColour(ink.withAlpha(lng ? 1.0f : 0.92f));
        g.drawLine(Line<float>(c + d * r0, c + d * e), lng ? 1.5f : 1.15f);
    }
    if (zero) {
        g.setColour(ink);
        g.setFont(f5ui::font(Face::label, 8.5f).boldened());
        g.drawText("0", Rectangle<float>(12.0f, 10.0f).withCentre(c + Point<float>(0.0f, -(r1 + (r1 - r0) * 0.25f) - 6.0f)), Justification::centred, false);
    }
}

namespace
{
/* the faceted knob: a seven-sided body, tapering, its top shifted toward the lamp (the camera a little low and to the
   right), the white line over the top from near the middle to the edge and down the facet under it */
void faceted(Graphics &g, Point<float> c, float R, float ang, bool white, int seed, float wear)
{
    const float rot = ang + PI / 7.0f;                  /* (the line ends on a flat, not a corner) */
    const Point<float> ct = c + Point<float>(-0.13f, -0.21f) * R, cb = c + Point<float>(0.05f, 0.09f) * R;
    const float rt = R * 0.86f, rb = R * 1.0f;
    Random rnd(seed);
    /* its contact shadow (the long one the lamp casts lies on the panel's own picture) */
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.5f), cb.x + R * 0.08f, cb.y + R * 0.12f, Colours::black.withAlpha(0.0f), cb.x + R * 1.18f, cb.y + R * 0.12f, true));
    g.fillEllipse(Rectangle<float>(R * 2.36f, R * 2.36f).withCentre(cb + Point<float>(R * 0.08f, R * 0.12f)));
    /* no two alike: each a hair lighter or darker, a hair warmer or greyer (sun, hands, age) */
    const float tone = (rnd.nextFloat() - 0.5f) * 0.10f;
    Point<float> tv[7], bv[7];
    for (int i = 0; i < 7; i++) {
        float a = rot + (float)i * 2.0f * PI / 7.0f;
        tv[i] = ct + dirOf(a) * rt;
        bv[i] = cb + dirOf(a) * rb;
    }
    const Colour sideLo = white ? Colour(0xffa9acb1) : Colour(0xff0b0c0d), sideHi = (white ? Colour(0xfff4f5f7) : Colour(0xff40434a)).brighter(tone);
    auto sideCol = [&](float l) { return sideLo.interpolatedWith(sideHi, jlimit(0.0f, 1.0f, 0.42f + 0.5f * l)); };
    Path base;
    base.addPolygon(cb, 7, rb, rot);
    g.setColour(sideLo);
    g.fillPath(base.createPathWithRoundedCorners(R * 0.12f));
    const Point<float> away = cb - ct;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < 7; i++) {
            const int j = (i + 1) % 7;
            const float a = rot + ((float)i + 0.5f) * 2.0f * PI / 7.0f;
            const auto d = dirOf(a);
            const bool front = d.x * away.x + d.y * away.y > -0.02f * R;
            if (front != (pass == 1))
                continue;
            Path q;
            q.startNewSubPath(tv[i]);
            q.lineTo(tv[j]);
            q.lineTo(bv[j]);
            q.lineTo(bv[i]);
            q.closeSubPath();
            const float l = lum(a);
            ColourGradient sg(sideCol(l).brighter(0.08f), (tv[i].x + tv[j].x) * 0.5f, (tv[i].y + tv[j].y) * 0.5f,
                              sideCol(l).darker(0.15f), (bv[i].x + bv[j].x) * 0.5f, (bv[i].y + bv[j].y) * 0.5f, false);
            g.setGradientFill(sg);
            g.fillPath(q);
            g.setColour(Colours::white.withAlpha(white ? 0.12f : 0.035f));   /* (the facet's edges catch a hair of light) */
            g.drawLine(Line<float>(tv[i], bv[i]), 0.6f);
        }
    /* the line down the facet the pointer faces, when that facet is seen */
    const auto pd = dirOf(ang);
    const float apo = std::cos(PI / 7.0f);
    const bool lineSeen = pd.x * away.x + pd.y * away.y > -0.02f * R;
    const Colour lineC = white ? Colour(0xff4d5157) : Colour(0xfff3f3ef);
    if (lineSeen) {
        const float l = lum(ang);
        g.setColour(lineC.darker(white ? 0.0f : 0.25f - 0.2f * l));
        g.drawLine(Line<float>(ct + pd * (rt * apo), cb + pd * (rb * apo - R * 0.03f)), R * 0.13f);
    }
    /* the top: matt, the lamp's dull sheen up left, each its own wear */
    Path top;
    top.addPolygon(ct, 7, rt, rot);
    top = top.createPathWithRoundedCorners(R * 0.10f);
    const Colour tc = (white ? Colour(0xffe6e7ea) : Colour(0xff25272b)).brighter(tone).withRotatedHue(tone * 0.15f);
    ColourGradient tg(tc.brighter(white ? 0.05f : 0.22f), ct.x - rt * 0.7f, ct.y - rt * 0.7f, tc.darker(0.12f), ct.x + rt * 0.8f, ct.y + rt * 0.8f, false);
    g.setGradientFill(tg);
    g.fillPath(top);
    {
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(top);
        for (int k = 0; k < 4; k++) {
            auto p = ct + dirOf(rnd.nextFloat() * 2.0f * PI) * rt * (0.2f + 0.75f * rnd.nextFloat());
            g.setColour((white ? Colour(0xff6a6d72) : Colour(0xffb8b4aa)).withAlpha(0.18f + 0.2f * rnd.nextFloat()));
            g.fillEllipse(Rectangle<float>(0.9f, 0.9f).withCentre(p));
        }
    }
    for (int i = 0; i < 7; i++) {   /* the top's edges: lit where they face the lamp */
        const int j = (i + 1) % 7;
        const float l = lum(rot + ((float)i + 0.5f) * 2.0f * PI / 7.0f);
        if (l > 0.0f) {
            g.setColour(Colours::white.withAlpha((white ? 0.4f : 0.16f) * l));
            g.drawLine(Line<float>(tv[i], tv[j]), 0.7f);
        }
    }
    /* use: the top's edges rubbed bright where the fingers hold it, the line worn thin at the rim; a knob seldom
       turned keeps more dust on its top */
    if (!white) {
        Graphics::ScopedSaveState ws(g);
        g.reduceClipRegion(top);
        for (int i = 0; i < 7; i++) {
            const int j = (i + 1) % 7;
            g.setColour(Colours::white.withAlpha(0.05f + 0.16f * wear * (0.5f + 0.5f * rnd.nextFloat())));
            g.drawLine(Line<float>(tv[i], tv[j]), 1.4f + 1.6f * wear);
        }
        const int dust = (int)(2.0f + 7.0f * (1.0f - wear));
        for (int k = 0; k < dust; k++) {
            auto p = ct + dirOf(rnd.nextFloat() * 2.0f * PI) * rt * (0.15f + 0.8f * rnd.nextFloat());
            g.setColour(Colour(0xffc4beb2).withAlpha(0.15f + 0.25f * rnd.nextFloat()));
            g.fillEllipse(Rectangle<float>(0.8f, 0.8f).withCentre(p));
        }
    }
    /* the hands' marks on the top: a thumb's satin shine where it is gripped, a few hairline scratches catching the lamp,
       grime settled into the top's edge */
    {
        Graphics::ScopedSaveState ws(g);
        g.reduceClipRegion(top);
        const float ta = rnd.nextFloat() * 2.0f * PI;
        const auto tp = ct + dirOf(ta) * rt * (0.45f + 0.25f * rnd.nextFloat());
        ColourGradient thumb(Colours::white.withAlpha((white ? 0.10f : 0.06f) + 0.16f * wear), tp.x, tp.y, Colours::white.withAlpha(0.0f), tp.x + rt * 0.55f, tp.y, true);
        g.setGradientFill(thumb);
        g.fillEllipse(Rectangle<float>(rt * 1.1f, rt * 0.8f).withCentre(tp));
        const int nsc = 1 + (int)(4.0f * wear * rnd.nextFloat()) + rnd.nextInt(2);
        for (int k = 0; k < nsc; k++) {
            auto p0 = ct + Point<float>(rnd.nextFloat() - 0.5f, rnd.nextFloat() - 0.5f) * rt * 1.5f;
            auto p1 = p0 + dirOf(rnd.nextFloat() * 2.0f * PI) * rt * (0.15f + 0.4f * rnd.nextFloat());
            g.setColour((white ? Colour(0xff7a7d82) : Colours::white).withAlpha(0.07f + 0.12f * rnd.nextFloat()));
            g.drawLine(Line<float>(p0, p1), 0.4f);
        }
        g.setColour(Colours::black.withAlpha(white ? 0.16f : 0.30f));   /* (the grime in the edge) */
        g.strokePath(top, PathStrokeType(R * 0.05f));
        g.setColour((white ? Colour(0xff8c8f93) : Colour(0xffb8b2a6)).withAlpha(0.10f + 0.12f * (1.0f - wear)));
        g.strokePath(top, PathStrokeType(R * 0.02f), AffineTransform::translation(0.0f, R * 0.025f));
    }
    /* dust at its foot, where the side meets the panel, and a fingerprint's sheen on one of its facets */
    {
        const int nd = 4 + (int)(10.0f * (1.0f - wear));
        for (int k = 0; k < nd; k++) {
            const float a = PI * (0.15f + 0.85f * rnd.nextFloat());   /* (round the lower half, where it is seen) */
            auto p = cb + dirOf(a) * rb * (0.98f + 0.08f * rnd.nextFloat());
            g.setColour(Colour(0xffcfc8bb).withAlpha(0.18f + 0.3f * rnd.nextFloat()));
            g.fillEllipse(Rectangle<float>(0.7f + 0.8f * rnd.nextFloat(), 0.7f).withCentre(p));
        }
        if (!white && wear > 0.3f) {
            const int i = rnd.nextInt(7), j = (i + 1) % 7;
            const auto m = (tv[i] + tv[j] + bv[i] + bv[j]) * 0.25f;
            ColourGradient fp(Colours::white.withAlpha(0.05f + 0.07f * wear), m.x, m.y, Colours::white.withAlpha(0.0f), m.x + R * 0.3f, m.y, true);
            g.setGradientFill(fp);
            g.fillEllipse(Rectangle<float>(R * 0.6f, R * 0.45f).withCentre(m));
        }
    }
    /* the line over the top, rubbed thin where the finger runs over it, chipped now and then */
    g.setColour(lineC.withAlpha(1.0f - 0.3f * wear));
    Path ln;
    ln.startNewSubPath(ct + pd * (rt * 0.12f));
    ln.lineTo(ct + pd * (rt * apo - R * 0.02f));
    g.strokePath(ln, PathStrokeType(R * 0.14f, PathStrokeType::mitered, PathStrokeType::rounded));
    if (wear > 0.5f && rnd.nextFloat() < wear) {   /* (one small chip, seldom two) */
        const int chips = 1 + (rnd.nextFloat() < 0.25f ? 1 : 0);
        for (int k = 0; k < chips; k++) {
            const float t = 0.2f + 0.75f * rnd.nextFloat();
            auto p = ct + pd * (rt * apo * t) + Point<float>(-pd.y, pd.x) * R * 0.05f * (rnd.nextFloat() - 0.5f);
            g.setColour(tc.withAlpha(0.55f));
            g.fillEllipse(Rectangle<float>(R * (0.04f + 0.04f * rnd.nextFloat()), R * 0.05f).withCentre(p));
        }
    }
}

void silver(Graphics &g, Point<float> c, float r, float ang, int seed)
{
    /* a spun aluminium knob: its shadow, its short side, the spun top, a notch at the rim */
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.55f), c.x + r * 0.12f, c.y + r * 0.18f, Colours::black.withAlpha(0.0f), c.x + r * 1.3f, c.y + r * 0.18f, true));
    g.fillEllipse(Rectangle<float>(r * 2.6f, r * 2.6f).withCentre(c + Point<float>(r * 0.12f, r * 0.18f)));
    auto side = Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c + Point<float>(r * 0.05f, r * 0.09f));
    g.setGradientFill(ColourGradient(Colour(0xff8d939a), side.getX(), side.getY(), Colour(0xff3a3e44), side.getRight(), side.getBottom(), false));
    g.fillEllipse(side);
    auto top = Rectangle<float>(r * 1.86f, r * 1.86f).withCentre(c - Point<float>(r * 0.04f, r * 0.06f));
    pony::spunTop(g, top.getCentre(), top.getWidth() * 0.5f, seed);
    g.setColour(Colours::white.withAlpha(0.45f));
    g.drawEllipse(top.reduced(0.4f), 0.8f);
    const auto d = dirOf(ang);
    g.setColour(Colour(0xff2a2d31));
    g.drawLine(Line<float>(top.getCentre() + d * (r * 0.62f), top.getCentre() + d * (r * 0.9f)), jmax(1.2f, r * 0.08f));
}

void dial(Graphics &g, Point<float> c, float r)
{
    /* the light printed ring under a silver knob or MASTER VOLUME, its dark ticks */
    g.setColour(Colours::black.withAlpha(0.3f));
    g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c + Point<float>(0.6f, 1.0f)));
    g.setGradientFill(ColourGradient(Colour(0xffdfe6ec), c.x - r, c.y - r, Colour(0xffb8c3ce), c.x + r, c.y + r, false));
    g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c));
    ticks(g, c, r * 0.76f, r * 0.92f, Colour(0xff3c4956), false);
}
} // namespace

void knobPrint(Graphics &g, Rectangle<float> comp, int style, bool zero, int seed)
{
    ignoreUnused(seed);
    const auto c = comp.getCentre();
    const float s = jmin(comp.getWidth(), comp.getHeight());
    switch (style) {
    case 0:
    case 1: ticks(g, c, s * 0.305f, s * 0.385f, curSkin != 0 ? printAt(c) : style == 1 ? Colour(0xfff1f3f5) : col::print, zero); break;
    case 2:
    case 4: dial(g, c, s * 0.47f); break;
    case 3: {
        const float r = s * 0.48f;
        g.setColour(Colours::black.withAlpha(0.35f));
        g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c + Point<float>(1.0f, 1.5f)));
        g.setGradientFill(ColourGradient(Colour(0xff1b1d20), c.x - r, c.y - r, Colour(0xff060708), c.x + r, c.y + r, false));
        g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c));
        g.setColour(Colours::white.withAlpha(0.08f));
        g.drawEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c).reduced(0.6f), 1.0f);
        break;
    }
    default: break;
    }
}

void knob(Graphics &g, Rectangle<float> comp, float ang, int style, int seed, float wear)
{
    const auto c = comp.getCentre();
    const float s = jmin(comp.getWidth(), comp.getHeight());
    if (curSkin != 0) {
        const Colour gl(curSkin == 6 ? Colour(capTint()) : Colour(theme().glow));
        const float R = s * (style == 2 || style == 3 ? 0.33f : 0.32f);
        for (int i = 3; i >= 1; i--) {
            g.setColour(gl.withAlpha(0.13f));
            g.drawEllipse(Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c), 2.0f + 3.0f * (float)i);
        }
        g.setColour(gl);
        g.drawEllipse(Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c), 2.2f);
    }
    switch (style) {
    case 0: faceted(g, c, s * 0.295f, ang, theme().whiteCaps, seed, wear);
        if (const uint32 t = capTint(); t != 0) {   /* a coloured cap, its line drawn again */
            const float R = s * 0.215f;
            g.setGradientFill(ColourGradient(Colour(t).brighter(0.25f), c.x - R, c.y - R, Colour(t).darker(0.35f), c.x + R, c.y + R, false));
            g.fillEllipse(Rectangle<float>(R * 2.0f, R * 2.0f).withCentre(c));
            const Point<float> d(std::sin(ang), -std::cos(ang));
            g.setColour(Colours::black.withAlpha(0.6f));
            g.drawLine(Line<float>(c + d * (R * 0.2f), c + d * (R * 1.15f)), 4.0f);
            g.setColour(Colours::white);
            g.drawLine(Line<float>(c + d * (R * 0.2f), c + d * (R * 1.15f)), 2.0f);
        }
        break;
    case 1: faceted(g, c, s * 0.295f, ang, true, seed, wear); break;
    case 2: silver(g, c, s * 0.31f, ang, seed); break;
    case 3: silver(g, c, s * 0.29f, ang, seed); break;
    case 4: faceted(g, c, s * 0.295f, ang, false, seed, wear); break;
    default: break;
    }
}

void key(Graphics &g, Rectangle<float> r, int style, bool lit, bool down, bool over)
{
    const float cr = jmin(r.getHeight() * 0.22f, 3.0f);
    if (down)
        r = r.translated(0.0f, 0.6f);
    g.setColour(Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(r.translated(0.8f, 1.6f).expanded(0.6f), cr + 0.5f);
    if (style == 0) {
        g.setGradientFill(ColourGradient(Colour(0xff2f3135).brighter(over ? 0.1f : 0.0f), r.getX(), r.getY(), Colour(0xff121315), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, cr);
        if (lit) {   /* the light bar along its top edge, lit from inside */
            auto bar = r.withHeight(r.getHeight() * 0.3f).reduced(r.getWidth() * 0.06f, 0.0f).translated(0.0f, r.getHeight() * 0.08f);
            g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.55f), bar.getCentreX(), bar.getCentreY(), Colours::white.withAlpha(0.0f), bar.getRight(), bar.getCentreY(), true));
            g.fillRoundedRectangle(bar.expanded(2.0f, 2.0f), 2.0f);
            g.setColour(Colour(theme().litBar));
            g.fillRoundedRectangle(bar.reduced(0.0f, bar.getHeight() * 0.2f), 1.5f);
        }
        g.setColour(Colours::white.withAlpha(0.13f));
        g.drawLine(r.getX() + cr, r.getY() + 0.6f, r.getRight() - cr, r.getY() + 0.6f, 0.8f);
        g.setColour(Colours::black.withAlpha(0.6f));
        g.drawRoundedRectangle(r, cr, 0.7f);
        return;
    }
    const Colour litC = style == 2 ? Colour(0xfff07a9b) : style == 3 ? Colour(0xff9fd3e8) : style == 4 ? Colour(0xff4fe6a5) : Colour(0xffe8e9ea);
    Colour face = lit ? litC : Colour(0xffd5d7d9);
    g.setGradientFill(ColourGradient(face.brighter(0.12f), r.getX(), r.getY(), face.darker(0.18f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, cr);
    if (lit) {
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.45f), r.getCentreX(), r.getCentreY(), Colours::white.withAlpha(0.0f), r.getRight(), r.getCentreY(), true));
        g.fillRoundedRectangle(r, cr);
    }
    g.setColour(Colours::black.withAlpha(0.35f));
    g.drawRoundedRectangle(r, cr, 0.7f);
    const Colour sym(0xff222428);
    const auto m = r.getCentre();
    const float h = r.getHeight() * 0.42f;
    g.setColour(sym);
    if (style == 1) {
        g.setFont(f5ui::font(Face::label, r.getHeight() * 0.42f).boldened());
        g.drawText("TAP", r, Justification::centred, false);
    } else if (style == 2)
        g.fillEllipse(Rectangle<float>(h, h).withCentre(m));
    else if (style == 3)
        g.fillRect(Rectangle<float>(h * 0.9f, h * 0.9f).withCentre(m));
    else {
        Path p;
        tri(p, m + Point<float>(-h * 0.4f, -h * 0.5f), m + Point<float>(h * 0.55f, 0.0f), m + Point<float>(-h * 0.4f, h * 0.5f));
        g.fillPath(p);
    }
}

void pad(Graphics &g, Rectangle<float> r, int state, bool down, int seed)
{
    Random rnd(seed);
    const float own = rnd.nextFloat();   /* (each pad's LED a little brighter or dimmer, a hair warmer or cooler) */
    if (down)
        r = r.reduced(0.5f);
    g.setColour(Colours::black.withAlpha(0.4f));
    g.fillRoundedRectangle(r.translated(0.6f, 1.2f), 2.0f);
    if (state == 0) {
        g.setGradientFill(ColourGradient(col::pad.brighter(0.12f), r.getX(), r.getY(), col::pad.darker(0.1f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 2.0f);
    } else {
        const Colour c = (state == 2 ? col::padSel : col::padLit).withMultipliedBrightness(0.86f + 0.2f * own)
                             .withRotatedHue((rnd.nextFloat() - 0.5f) * 0.025f);
        const Point<float> hot = r.getCentre() + Point<float>((rnd.nextFloat() - 0.5f) * 3.0f, (rnd.nextFloat() - 0.5f) * 2.0f);
        g.setGradientFill(ColourGradient(c.interpolatedWith(Colours::white, 0.45f + 0.25f * own), hot.x, hot.y, c.darker(0.08f + 0.1f * rnd.nextFloat()), r.getRight(), r.getBottom(), true));
        g.fillRoundedRectangle(r, 2.0f);
    }
    g.setColour(Colours::white.withAlpha(0.25f));
    g.drawLine(r.getX() + 2.0f, r.getY() + 0.6f, r.getRight() - 2.0f, r.getY() + 0.6f, 0.7f);
}

void roundKey(Graphics &g, Rectangle<float> r, bool lit, bool down, bool small)
{
    const float d = jmin(r.getWidth(), r.getHeight());
    auto c = r.withSizeKeepingCentre(d, d);
    if (down)
        c = c.reduced(0.6f);
    g.setColour(Colours::black.withAlpha(0.45f));
    g.fillEllipse(c.translated(0.6f, 1.4f));
    const Colour base = small ? Colour(0xffe3e7ec) : col::round, on = small ? Colour(0xfffafcff) : col::roundLit;
    const Colour f = lit ? on : base;
    g.setGradientFill(ColourGradient(f.brighter(0.1f), c.getX(), c.getY(), f.darker(0.12f), c.getRight(), c.getBottom(), false));
    g.fillEllipse(c);
    if (lit) {
        const Colour gl = small ? Colours::white : Colour(0xffd9c8ff);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.8f), c.getCentreX(), c.getCentreY(), gl.withAlpha(0.0f), c.getRight(), c.getCentreY(), true));
        g.fillEllipse(c);
    }
    g.setColour(Colours::black.withAlpha(0.3f));
    g.drawEllipse(c, 0.7f);
}

void faderSlot(Graphics &g, Rectangle<float> t)
{
    const float x = t.getCentreX();
    for (int i = 0; i <= 10; i++) {   /* the ladder, both sides */
        const float y = t.getBottom() - t.getHeight() * (float)i / 10.0f;
        const float w = i == 0 || i == 5 || i == 10 ? 7.0f : 5.0f;
        g.setColour(col::print.withAlpha(0.9f));
        g.drawLine(x - 7.0f - w, y, x - 7.0f, y, 1.0f);
        g.drawLine(x + 7.0f, y, x + 7.0f + w, y, 1.0f);
    }
    if (curSkin != 0) {
        const Colour gl(theme().glow);
        auto halo = Rectangle<float>(13.0f, t.getHeight() + 20.0f).withCentre(t.getCentre());
        g.setColour(gl.withAlpha(0.28f));
        g.fillRoundedRectangle(halo, 6.0f);
        g.setColour(gl);
        g.drawRoundedRectangle(halo.reduced(2.5f), 4.0f, 1.6f);
    }
    auto slot = Rectangle<float>(5.0f, t.getHeight() + 14.0f).withCentre(t.getCentre());
    g.setColour(Colour(0xff050607));
    g.fillRoundedRectangle(slot, 2.5f);
    g.setColour(Colours::white.withAlpha(0.08f));
    g.drawRoundedRectangle(slot.translated(0.4f, 0.6f), 2.5f, 0.6f);
}

void faderCap(Graphics &g, Rectangle<float> t, float pos, int seed)
{
    /* each cap its own: a hair turned and aside on its stem, its gloss, its line worn more or less, now and then a chipped
       corner */
    Random rnd(seed * 7 + 3);
    const float y = t.getBottom() - jlimit(0.0f, 1.0f, pos) * t.getHeight();
    auto cap = Rectangle<float>(26.0f, 13.0f).withCentre({t.getCentreX() + (rnd.nextFloat() - 0.5f) * 1.2f, y + (rnd.nextFloat() - 0.5f) * 0.6f});
    const float tilt = (rnd.nextFloat() - 0.5f) * 0.05f, gloss = rnd.nextFloat();
    Graphics::ScopedSaveState ss(g);
    g.addTransform(AffineTransform::rotation(tilt, cap.getCentreX(), cap.getCentreY()));
    g.setColour(Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(cap.translated(1.0f, 2.2f).expanded(0.5f), 2.0f);
    const Colour top = Colour(0xff36383c).withMultipliedBrightness(0.9f + 0.25f * gloss);
    g.setGradientFill(ColourGradient(top, cap.getX(), cap.getY(), Colour(0xff121315), cap.getX(), cap.getBottom(), false));
    g.fillRoundedRectangle(cap, 2.0f);
    g.setColour(Colours::white.withAlpha(0.10f + 0.12f * gloss));
    g.drawLine(cap.getX() + 2.0f, cap.getY() + 0.6f, cap.getRight() - 2.0f, cap.getY() + 0.6f, 0.8f);
    const float worn = rnd.nextFloat();
    g.setColour(Colour(0xfff1f1ed).withAlpha(0.95f - 0.35f * worn));
    g.fillRect(Rectangle<float>(cap.getWidth() - 4.0f, 1.6f).withCentre(cap.getCentre()));
    if (worn > 0.6f) {   /* (the line rubbed off in the middle where the finger sits) */
        g.setColour(Colour(0xff26282b).withAlpha(0.5f * (worn - 0.6f) / 0.4f));
        g.fillRect(Rectangle<float>(5.0f + 4.0f * rnd.nextFloat(), 1.8f).withCentre(cap.getCentre() + Point<float>((rnd.nextFloat() - 0.5f) * 6.0f, 0.0f)));
    }
    if (rnd.nextFloat() < 0.18f) {   /* a chipped corner */
        Path chip;
        const float cx = rnd.nextBool() ? cap.getX() : cap.getRight(), d = cx < cap.getCentreX() ? 1.0f : -1.0f;
        chip.addTriangle(cx, cap.getBottom(), cx + d * 3.0f, cap.getBottom(), cx, cap.getBottom() - 2.5f);
        g.setColour(Colour(0xff1b1c1f));
        g.fillPath(chip);
    }
    for (int k = 0; k < 3; k++) {   /* dust in the grip */
        g.setColour(Colour(0xffc4beb2).withAlpha(0.15f + 0.2f * rnd.nextFloat()));
        g.fillEllipse(Rectangle<float>(0.8f, 0.8f).withCentre({cap.getX() + 2.0f + rnd.nextFloat() * (cap.getWidth() - 4.0f), cap.getY() + 1.5f + rnd.nextFloat() * (cap.getHeight() - 3.0f)}));
    }
}

void wheel(Graphics &g, Rectangle<float> r, float pos, bool pitch)
{
    /* the slot, the silver wheel in it: its shaped profile bowing to one side (a crescent seen from above), knurled bands
       closer together toward its ends where it turns away, the dark mark at its middle */
    g.setColour(Colour(0xff08090a));
    g.fillRoundedRectangle(r, 5.0f);
    g.setColour(Colours::white.withAlpha(0.08f));
    g.drawRoundedRectangle(r.reduced(0.5f), 5.0f, 0.8f);
    auto w = r.reduced(r.getWidth() * 0.12f, 5.0f);
    const float bow = w.getWidth() * 0.32f;
    Path p;
    const int N = 24;
    for (int i = 0; i <= N; i++) {   /* the left edge, down */
        const float t = (float)i / (float)N, y = w.getY() + t * w.getHeight();
        const float x = w.getX() + bow * std::sin(t * PI);
        if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y);
    }
    for (int i = N; i >= 0; i--) {   /* the right edge, up */
        const float t = (float)i / (float)N;
        p.lineTo(w.getRight() + bow * 0.25f * std::sin(t * PI) - bow * 0.25f, w.getY() + t * w.getHeight());
    }
    p.closeSubPath();
    ColourGradient cg(Colour(0xff9aa0a7), w.getX(), 0.0f, Colour(0xff70767d), w.getRight(), 0.0f, false);
    cg.addColour(0.45, Colour(0xfff3f5f7));
    cg.addColour(0.7, Colour(0xffd2d6db));
    g.setGradientFill(cg);
    g.fillPath(p);
    Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(p);
    const float ph = (pos - (pitch ? 0.5f : 0.0f)) * 2.2f;
    for (int i = -30; i < 30; i++) {
        const float a = (float)i * 0.11f + std::fmod(ph, 0.11f);
        if (std::abs(a) > 1.5f)
            continue;
        const float y = w.getCentreY() + std::sin(a) * w.getHeight() * 0.5f;
        g.setColour(Colours::black.withAlpha(0.22f * std::cos(a)));
        g.drawLine(w.getX(), y, w.getRight(), y, 0.8f);
        g.setColour(Colours::white.withAlpha(0.3f * std::cos(a)));
        g.drawLine(w.getX(), y + 0.9f, w.getRight(), y + 0.9f, 0.5f);
    }
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.6f), 0.0f, w.getY(), Colours::black.withAlpha(0.0f), 0.0f, w.getY() + w.getHeight() * 0.28f, false));
    g.fillRect(w.withHeight(w.getHeight() * 0.28f));
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.0f), 0.0f, w.getBottom() - w.getHeight() * 0.28f, Colours::black.withAlpha(0.65f), 0.0f, w.getBottom(), false));
    g.fillRect(w.withTrimmedTop(w.getHeight() * 0.72f));
    if (std::abs(ph) < 1.4f) {
        const float my = w.getCentreY() - std::sin(ph) * w.getHeight() * 0.5f;
        g.setColour(Colour(0xff26292d).withAlpha(0.85f * std::cos(ph)));
        g.fillRect(Rectangle<float>(w.getX(), my - 1.0f, w.getWidth(), 2.0f));
    }
}

void logo(Graphics &g, Rectangle<float> r)
{
    /* the name, narrow and tall: BRUT extra bold, KASTEN light, left aligned; the line under it */
    auto bold = f5ui::logoFont(true, r.getHeight() * 0.86f), thin = f5ui::logoFont(false, r.getHeight() * 0.86f);
    const float w1 = f5ui::textWidth(bold, "BRUT"), w2 = f5ui::textWidth(thin, "KASTEN"), x0 = r.getX(), gap = r.getHeight() * 0.06f;
    auto line = Rectangle<float>(x0, r.getY(), w1 + w2 + gap + 8.0f, r.getHeight() * 0.8f);
    const Colour print = printAt({r.getX() + 60.0f, r.getCentreY()});
    g.setColour(print);
    g.setFont(bold);
    g.drawText("BRUT", line, Justification::centredLeft, false);
    g.setFont(thin);
    g.drawText("KASTEN", line.withTrimmedLeft(w1 + gap), Justification::centredLeft, false);
    g.setColour(curSkin == 0 ? col::printDim : print.withAlpha(0.75f));
    g.setFont(f5ui::font(Face::label, r.getHeight() * 0.17f));
    g.drawText("POLYPHONIC MORPHING SYNTHESIZER", Rectangle<float>(x0 + 2.0f, r.getY() + r.getHeight() * 0.8f, w1 + w2 + gap, r.getHeight() * 0.22f), Justification::centredLeft, false);
}

void morphee(Graphics &g, Rectangle<float> r, float x, float y, float z)
{
    const float cr = jmin(r.getWidth(), r.getHeight()) * 0.16f;
    g.setColour(Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(r.translated(2.0f, 4.0f), cr);
    g.setGradientFill(ColourGradient(Colour(0xff1d1f22), r.getX(), r.getY(), Colour(0xff08090a), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle(r, cr);
    g.setColour(Colours::white.withAlpha(0.12f));
    g.drawRoundedRectangle(r.reduced(0.6f), cr, 1.0f);
    const float fw = jmin(r.getWidth(), r.getHeight());
    auto in = r.reduced(fw * 0.09f).withTrimmedBottom(fw * 0.16f);
    {
        Graphics::ScopedSaveState ss(g);
        Path p;
        p.addRoundedRectangle(in, cr * 0.6f);
        g.reduceClipRegion(p);
        walnut(g, in, 37);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.12f), in.getX(), in.getY(), Colours::white.withAlpha(0.0f), in.getCentreX(), in.getCentreY(), false));
        g.fillRect(in);
        /* where the finger is: a soft light in the wood */
        Point<float> p0(in.getX() + x * in.getWidth(), in.getBottom() - y * in.getHeight());
        const float rad = in.getHeight() * (0.12f + 0.2f * z);
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.18f + 0.3f * z), p0.x, p0.y, Colours::white.withAlpha(0.0f), p0.x + rad, p0.y, true));
        g.fillEllipse(Rectangle<float>(rad * 2.0f, rad * 2.0f).withCentre(p0));
    }
    g.setColour(Colours::black.withAlpha(0.6f));
    g.drawRoundedRectangle(in, cr * 0.6f, 1.2f);
    g.setColour(Colour(0xfff4f6f8));
    g.setFont(f5ui::font(Face::label, fw * 0.11f).boldened());
    g.drawText("MORPHEE", Rectangle<float>(r.getWidth(), fw * 0.16f).withCentre({r.getCentreX(), r.getBottom() - fw * 0.13f}), Justification::centred, false);
}

void hairs(Graphics &g, Rectangle<float> area, const std::vector<Rectangle<float>> &keepOut, int n, int seed)
{
    Random rnd(seed);
    for (int i = 0, tries = 0; i < n && tries < n * 20; tries++) {
        const Point<float> p0(area.getX() + rnd.nextFloat() * area.getWidth(), area.getY() + rnd.nextFloat() * area.getHeight());
        const float len = 5.0f + 22.0f * rnd.nextFloat(), a = rnd.nextFloat() * 2.0f * PI;
        const Point<float> p3 = p0 + dirOf(a) * len;
        auto box = Rectangle<float>(p0, p3).expanded(4.0f);
        bool clear = true;
        for (auto &k : keepOut)
            if (k.intersects(box))
                clear = false;
        if (!clear)
            continue;
        i++;
        Path h;
        h.startNewSubPath(p0);
        h.cubicTo(p0 + dirOf(a + 0.9f * (rnd.nextFloat() - 0.5f) * 2.0f) * len * 0.4f, p3 + dirOf(a + PI + (rnd.nextFloat() - 0.5f) * 1.6f) * len * 0.4f, p3);
        const bool dark = rnd.nextFloat() < 0.25f;   /* (most light fluff, some a dark hair) */
        g.setColour((dark ? Colour(0xff17181a) : Colour(0xffe2ddd3)).withAlpha(dark ? 0.35f + 0.25f * rnd.nextFloat() : 0.22f + 0.22f * rnd.nextFloat()));
        g.strokePath(h, PathStrokeType(0.4f + 0.35f * rnd.nextFloat(), PathStrokeType::curved, PathStrokeType::rounded));
    }
}

namespace
{
/* where the lamp hangs, relative to the panel: up left, above the synth */
Point<float> lampAt(Rectangle<float> panel) { return {panel.getX() + panel.getWidth() * 0.12f, panel.getY() - panel.getHeight() * 0.55f}; }
} // namespace

void lamp(Graphics &g, Rectangle<float> r)
{
    const auto L = lampAt(r);
    /* its reflection in the paint: a broad soft pool up left, brightest a little in from the corner, no edge anywhere */
    ColourGradient pool(Colours::white.withAlpha(0.075f), L.x + r.getWidth() * 0.08f, r.getY() + r.getHeight() * 0.08f,
                        Colours::white.withAlpha(0.0f), L.x + r.getWidth() * 0.62f, r.getY() + r.getHeight() * 0.75f, true);
    pool.addColour(0.25, Colours::white.withAlpha(0.05f));
    pool.addColour(0.55, Colours::white.withAlpha(0.018f));
    g.setGradientFill(pool);
    g.fillRect(r);
    /* a second, smaller glint where the lamp itself shows (the paint's satin) */
    ColourGradient glint(Colours::white.withAlpha(0.045f), r.getX() + r.getWidth() * 0.2f, r.getY() + r.getHeight() * 0.05f,
                         Colours::white.withAlpha(0.0f), r.getX() + r.getWidth() * 0.36f, r.getY() + r.getHeight() * 0.3f, true);
    g.setGradientFill(glint);
    g.fillRect(r);
    /* away from it the panel falls into the room's dark: the bottom right corner */
    ColourGradient off(Colours::black.withAlpha(0.0f), L.x, L.y, Colours::black.withAlpha(0.30f), r.getRight(), r.getBottom(), true);
    off.addColour(0.55, Colours::black.withAlpha(0.0f));
    off.addColour(0.8, Colours::black.withAlpha(0.12f));
    g.setGradientFill(off);
    g.fillRect(r);
}

namespace
{
/* three box blurs of the alpha (about a gaussian), radius r in pixels; the picture is a software one (pixel writes) */
void blurAlpha(Image &im, int r)
{
    Image::BitmapData bd(im, Image::BitmapData::readWrite);
    const int w = im.getWidth(), h = im.getHeight();
    std::vector<float> a((size_t)(w * h)), t((size_t)(w * h));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            a[(size_t)(y * w + x)] = (float)bd.getPixelColour(x, y).getAlpha();
    auto pass = [&](std::vector<float> &src, std::vector<float> &dst, bool horiz) {
        const int n = horiz ? w : h, m = horiz ? h : w;
        for (int j = 0; j < m; j++) {
            float acc = 0.0f;
            auto at = [&](int i) { i = jlimit(0, n - 1, i); return src[(size_t)(horiz ? j * w + i : i * w + j)]; };
            for (int i = -r; i <= r; i++)
                acc += at(i);
            for (int i = 0; i < n; i++) {
                dst[(size_t)(horiz ? j * w + i : i * w + j)] = acc / (float)(2 * r + 1);
                acc += at(i + r + 1) - at(i - r);
            }
        }
    };
    for (int k = 0; k < 3; k++) {
        pass(a, t, true);
        pass(t, a, false);
    }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            bd.setPixelColour(x, y, Colours::black.withAlpha((uint8)jlimit(0, 255, (int)std::lround(a[(size_t)(y * w + x)]))));
}
} // namespace

void castShadows(Graphics &g, const std::vector<Caster> &parts, Rectangle<float> panel)
{
    const auto L = lampAt(panel);
    /* near the foot: half size, little blur; the long reach: a quarter size, much blur */
    const struct { float q, t0, t1, a0, a1; int blur; } maps[] = {{0.5f, 0.06f, 0.4f, 0.20f, 0.10f, 2}, {0.25f, 0.35f, 1.0f, 0.10f, 0.025f, 3}};
    for (auto &mp : maps) {
        const int iw = (int)std::ceil(panel.getWidth() * mp.q) + 2, ih = (int)std::ceil(panel.getHeight() * mp.q) + 2;
        Image im(Image::ARGB, iw, ih, true, SoftwareImageType());
        {
            Graphics sg(im);
            sg.addTransform(AffineTransform::translation(-panel.getX(), -panel.getY()).scaled(mp.q));
            for (auto &c : parts) {
                const auto b = c.foot.getBounds();
                auto d = b.getCentre() - L;
                const float dist = jmax(1.0f, d.getDistanceFromOrigin());
                d = d / dist;
                const float len = c.height * (0.8f + 1.0f * dist / panel.getWidth());
                const int steps = 6;
                for (int i = 0; i < steps; i++) {
                    const float u = (float)i / (float)(steps - 1), t = mp.t0 + (mp.t1 - mp.t0) * u;
                    const auto off = d * (len * t);
                    const float grow = 1.0f + 0.22f * t;
                    sg.setColour(Colours::black.withAlpha(mp.a0 + (mp.a1 - mp.a0) * u));
                    sg.fillPath(c.foot, AffineTransform::scale(grow, grow, b.getCentreX(), b.getCentreY()).translated(off.x, off.y));
                }
            }
        }
        blurAlpha(im, mp.blur);
        g.drawImage(im, Rectangle<float>(panel.getX(), panel.getY(), (float)iw / mp.q, (float)ih / mp.q), RectanglePlacement::stretchToFit);
    }
}

void dust(Graphics &g, Rectangle<float> area, const std::vector<Rectangle<float>> &keepOut, int n, int seed)
{
    Random rnd(seed);
    auto clear = [&](Point<float> p, float m) {
        for (auto &k : keepOut)
            if (k.expanded(m).contains(p))
                return false;
        return true;
    };
    auto speck = [&](Point<float> p, float sz, float a) {
        const Colour c = rnd.nextFloat() < 0.75f ? Colour(0xffd9d3c6) : Colour(0xff8f8a80);
        g.setColour(c.withAlpha(a));
        g.fillEllipse(Rectangle<float>(sz, sz * (0.7f + 0.5f * rnd.nextFloat())).withCentre(p));
    };
    for (int i = 0, tries = 0; i < n && tries < n * 30; tries++) {
        Point<float> p(area.getX() + rnd.nextFloat() * area.getWidth(), area.getY() + rnd.nextFloat() * area.getHeight());
        /* dust settles low and along edges: thin it out up top and in open space */
        const float low = (p.y - area.getY()) / area.getHeight();
        bool nearEdge = false;
        for (auto &k : keepOut)
            if (k.expanded(7.0f).contains(p) && !k.expanded(1.5f).contains(p)) {
                nearEdge = true;
                break;
            }
        if (rnd.nextFloat() > 0.35f + 0.4f * low + (nearEdge ? 0.4f : 0.0f))
            continue;
        if (!clear(p, 1.5f))
            continue;
        i++;
        if (rnd.nextFloat() < 0.12f) {   /* a little clump */
            const int k = 3 + rnd.nextInt(5);
            for (int j = 0; j < k; j++) {
                auto q = p + Point<float>(rnd.nextFloat() - 0.5f, rnd.nextFloat() - 0.5f) * 5.0f;
                if (clear(q, 1.0f))
                    speck(q, 0.6f + 0.9f * rnd.nextFloat(), 0.25f + 0.3f * rnd.nextFloat());
            }
        } else
            speck(p, 0.5f + (rnd.nextFloat() < 0.1f ? 1.4f : 0.7f) * rnd.nextFloat(), 0.18f + 0.4f * rnd.nextFloat());
    }
}

void walnut(Graphics &g, Rectangle<float> r, int seed)
{
    /* oiled walnut, its grain running along the longer side: a warm base, broad lighter and darker figure, many thin dark
       lines of their own strength gently wavering, short pores; drawn as strokes (no pixel writes: the same everywhere) */
    Random rnd(seed);
    const bool along = r.getHeight() >= r.getWidth();
    const float U = along ? r.getWidth() : r.getHeight(), V = along ? r.getHeight() : r.getWidth();
    auto pt = [&](float u, float v) { return along ? Point<float>(r.getX() + u, r.getY() + v) : Point<float>(r.getX() + v, r.getY() + u); };
    g.setGradientFill(ColourGradient(Colour(0xff8a5238), r.getX(), r.getY(), Colour(0xff6a3c2a), r.getRight(), r.getBottom(), false));
    g.fillRect(r);
    for (int i = 0; i < 9; i++) {   /* the figure: broad soft streaks */
        const float u = rnd.nextFloat() * U, wd = U * (0.04f + 0.1f * rnd.nextFloat());
        const bool light = rnd.nextBool();
        Path p;
        p.startNewSubPath(pt(u, -2.0f));
        const float k = (rnd.nextFloat() - 0.5f) * U * 0.2f;
        p.cubicTo(pt(u + k, V * 0.33f), pt(u - k, V * 0.66f), pt(u + k * 0.5f, V + 2.0f));
        g.setColour((light ? Colour(0xffb57a55) : Colour(0xff4a2819)).withAlpha(0.22f + 0.18f * rnd.nextFloat()));
        g.strokePath(p, PathStrokeType(wd));
    }
    const int n = (int)(U * 0.9f);
    for (int i = 0; i < n; i++) {   /* the fine grain */
        const float u = rnd.nextFloat() * U, k = (rnd.nextFloat() - 0.5f) * 6.0f, k2 = (rnd.nextFloat() - 0.5f) * 6.0f;
        Path p;
        p.startNewSubPath(pt(u, -2.0f));
        p.cubicTo(pt(u + k, V * 0.3f), pt(u + k2, V * 0.7f), pt(u + (k + k2) * 0.3f, V + 2.0f));
        g.setColour(Colour(0xff2e170e).withAlpha(0.08f + 0.22f * rnd.nextFloat() * rnd.nextFloat()));
        g.strokePath(p, PathStrokeType(0.35f + 0.6f * rnd.nextFloat()));
    }
    for (int i = 0; i < (int)(U * V * 0.004f); i++) {   /* pores */
        const float u = rnd.nextFloat() * U, v = rnd.nextFloat() * V, l = 1.5f + 3.0f * rnd.nextFloat();
        g.setColour(Colour(0xff26120a).withAlpha(0.35f));
        g.drawLine(Line<float>(pt(u, v), pt(u, v + l)), 0.6f);
    }
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.10f), r.getX(), r.getY(), Colours::black.withAlpha(0.18f), r.getRight(), r.getBottom(), false));
    g.fillRect(r);
}

void glyph(Graphics &g, Rectangle<float> r, int what, Colour c)
{
    Path p;
    const float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), xm = r.getCentreX(), ym = r.getCentreY();
    switch (what) {
    case 0: p.startNewSubPath(x0, y1); p.lineTo(x1, y0); p.lineTo(x1, y1); break;
    case 1: p.startNewSubPath(x0, y1); p.lineTo(xm, y0); p.lineTo(x1, y1); break;
    case 2: p.startNewSubPath(x1, y0); p.lineTo(x0, y0); p.lineTo(xm, ym); p.lineTo(x0, y1); p.lineTo(x1, y1); break;
    case 3: p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo(xm, y0); p.lineTo(xm, y1); p.lineTo(x1, y1); p.lineTo(x1, y0); break;
    case 4:
        p.startNewSubPath(x0, ym);
        for (int i = 1; i <= 16; i++)
            p.lineTo(x0 + (x1 - x0) * (float)i / 16.0f, ym - std::sin((float)i / 16.0f * 2.0f * PI) * (y1 - y0) * 0.5f);
        break;
    case 5: p.startNewSubPath(x0, y0); p.lineTo(x1, y1); p.lineTo(x1, y0); break;
    case 6: p.startNewSubPath(x0, ym); p.lineTo(x0 + (x1 - x0) * 0.25f, ym); p.lineTo(x0 + (x1 - x0) * 0.25f, y0); p.lineTo(xm, y0); p.lineTo(xm, y1); p.lineTo(x0 + (x1 - x0) * 0.75f, y1); p.lineTo(x0 + (x1 - x0) * 0.75f, ym); p.lineTo(x1, ym); break;
    default:
        p.startNewSubPath(x0, ym);
        p.cubicTo(x0 + (x1 - x0) * 0.3f, y0, xm, y1, x0 + (x1 - x0) * 0.75f, y0 + (y1 - y0) * 0.3f);
        p.lineTo(x1, ym);
        break;
    }
    g.setColour(c);
    g.strokePath(p, PathStrokeType(1.1f, PathStrokeType::curved, PathStrokeType::rounded));
}
} // namespace pb
