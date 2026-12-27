/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BRUTKASTEN) */
/* BRUTKASTEN's panel after the PolyBrute 12's own (the blue one with walnut): its metallic steel-blue coat, the black and
 * grey fields with their light header strips and tabs (STEINER orange, LADDER teal), the faceted, tapered black knobs
 * with the white line over the top and down the side, the silver knobs, the faders with their ladders, the rubber keys
 * with their light bar, the matrix pads and the round keys, the silver wheels. Each part draws inside its own bounds. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace pb
{
namespace col
{
const juce::Colour blue(0xff324458), black(0xff1c1f24), blackFx(0xff15191f), grey(0xff56575d), greyLight(0xff616268),
    header(0xffa1a8af), print(0xffe9ecef), printDim(0xffaab2ba), ink(0xff1d2024), orange(0xffd27e52), teal(0xff6fe9dc),
    led(0xffeaf6ff), pad(0xff97a1ab), padLit(0xff74f0e3), padSel(0xfff7b2ff), round(0xffc3cedc), roundLit(0xffece6ff);
}
/* the skins (SKINS key): 0 the original blue with walnut, 1 green, 2 rainbow, 3 red,
   4 platinum, 5 white and pink, 6 blue / pink / black, 7 custom pimping, 8 cyber, 9 custom heat, 10 sunrise, 11 Midas gold; one choice for all instances */
constexpr int NSKIN = 12;
extern const char *const SKIN_NAME[NSKIN];
int skin();
void setSkin(int s);
/* the skinned side cheeks and front lip: gunmetal with lit circuit traces (the original skin keeps its walnut) */
void chassis(juce::Graphics &, juce::Rectangle<float> r, int seed);
/* the matrix frame's colour in this skin */
juce::Colour matrixColour();
/* the print's colour at a point of the panel (dark on the light skins, light over dark fields) */
juce::Colour printAt(juce::Point<float> p);
/* notes a dark or light area drawn outside field(), for printAt */
void noteArea(juce::Rectangle<float> r, bool dark);
/* the black parts of the envelopes (VELO, DELAY) */
juce::Colour envColour();
/* the knob about to be drawn: its centre as a part of the panel's width and height (some skins colour by place) */
void knobAt(float fx, float fy);
/* the coat (metallic steel blue: fine flake, the lamp's broad soft pool up left), drawn at the device's pixel scale */
void coat(juce::Graphics &, juce::Rectangle<float> r);
/* a field: fill, its header strip (a line across the top and the trapezoid tab with the name); stripe the strip's colour */
void field(juce::Graphics &, juce::Rectangle<float> r, juce::Colour fill, const juce::String &name, juce::Colour stripe, bool rim = true, float tabCx = -1.0f);
/* a small boxed name (the effects' Modulation / Delay / Reverb, the matrix's rows) */
void box(juce::Graphics &, juce::Rectangle<float> r, const juce::String &t, float size, juce::Colour c);
/* the printed scale round a knob: ticks from r0 to r1 (centre c); light: the ring dials' dark ticks */
void ticks(juce::Graphics &, juce::Point<float> c, float r0, float r1, juce::Colour ink, bool zero);
/* a knob: style 0 black faceted, 1 white faceted (the sequencer's RATE), 2 silver spun on a printed ring (MASTER CUTOFF),
   3 silver on a black disc (AMOUNT), 4 black faceted on a silver dial (MASTER VOLUME); in comp, ang radians from up */
void knob(juce::Graphics &, juce::Rectangle<float> comp, float ang, int style, int seed, float wear = 0.2f);
/* the parts of a knob that do not turn (its print, the dial), drawn into the panel's picture */
void knobPrint(juce::Graphics &, juce::Rectangle<float> comp, int style, bool zero, int seed);
/* a rubber key: 0 black, 1 light grey (TAP), 2 RECORD, 3 STOP, 4 PLAY; lit: its light bar (black) or its colour */
void key(juce::Graphics &, juce::Rectangle<float> r, int style, bool lit, bool down, bool over);
/* a matrix pad: 0 off, 1 lit, 2 the chosen one */
void pad(juce::Graphics &, juce::Rectangle<float> r, int state, bool down, int seed = 0);
/* a round key (the matrix's PRESETS / MODS / SEQUENCER / MORPH, the eight above it), lit from inside */
void roundKey(juce::Graphics &, juce::Rectangle<float> r, bool lit, bool down, bool small);
/* a fader's slot with its ladder (in the panel), its cap (pos 0 bottom .. 1 top) */
void faderSlot(juce::Graphics &, juce::Rectangle<float> track);
void faderCap(juce::Graphics &, juce::Rectangle<float> track, float pos, int seed);
/* a silver wheel in its slot (pos 0..1) */
void wheel(juce::Graphics &, juce::Rectangle<float> r, float pos, bool pitch);
/* the name as the panel prints it: BRUT thin, KASTEN bold, the line under it */
void logo(juce::Graphics &, juce::Rectangle<float> r);
/* MORPHEE's walnut plate in its black rubber frame, its name lit; xy 0..1, z 0..1 */
void morphee(juce::Graphics &, juce::Rectangle<float> r, float x, float y, float z);
/* dust fibres on the panel: n thin hairs in area, none over keepOut */
void hairs(juce::Graphics &, juce::Rectangle<float> area, const std::vector<juce::Rectangle<float>> &keepOut, int n, int seed);
/* walnut, its grain running along the longer side (MORPHEE's plate) */
/* the lamp (a point up left of the synth): its soft reflection in the coat and the fall-off away from it, over the
   whole panel under the parts */
void lamp(juce::Graphics &, juce::Rectangle<float> panel);
/* the parts' shadows on the panel, cast by the lamp: soft and long, each pointing away from it from where the part sits
   (all in two small pictures blurred once: fast) */
struct Caster { juce::Path foot; float height; };
void castShadows(juce::Graphics &, const std::vector<Caster> &parts, juce::Rectangle<float> panel);
/* dust: specks and little clumps between the parts, more along the edges of the fields and at the bottom */
void dust(juce::Graphics &, juce::Rectangle<float> area, const std::vector<juce::Rectangle<float>> &keepOut, int n, int seed);
void walnut(juce::Graphics &, juce::Rectangle<float> r, int seed);
/* the small glyphs under the knobs: 0 saw, 1 triangle, 2 sum, 3 square, 4 sine, 5 ramp down, 6 random, 7 smooth */
void glyph(juce::Graphics &, juce::Rectangle<float> r, int what, juce::Colour c);
} // namespace pb
