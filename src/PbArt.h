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
/* per-skin palettes: 0=NOIR (steel blue/black), 1=CHAMPAGNE (walnut/cream), 2=COBALT (deep blue/silver), 3=CRIMSON (dark red/gold) */
struct Palette {
    juce::Colour blue, black, blackFx, grey, greyLight, header, print, printDim, ink, orange, teal,
                 led, pad, padLit, padSel, round, roundLit;
};
inline const Palette palettes[] = {
    /* 0 NOIR — the original steel-blue/black */
    { juce::Colour(0xff324458), juce::Colour(0xff1c1f24), juce::Colour(0xff15191f), juce::Colour(0xff56575d),
      juce::Colour(0xff616268), juce::Colour(0xffa1a8af), juce::Colour(0xffe9ecef), juce::Colour(0xffaab2ba),
      juce::Colour(0xff1d2024), juce::Colour(0xffd27e52), juce::Colour(0xff6fe9dc),
      juce::Colour(0xffeaf6ff), juce::Colour(0xff97a1ab), juce::Colour(0xff74f0e3), juce::Colour(0xfff7b2ff),
      juce::Colour(0xffc3cedc), juce::Colour(0xffece6ff) },
    /* 1 CHAMPAGNE — walnut and cream (the PolyBrute 12's original) */
    { juce::Colour(0xffc8b898), juce::Colour(0xff2a2520), juce::Colour(0xff1e1a16), juce::Colour(0xff8a7e70),
      juce::Colour(0xff9e9284), juce::Colour(0xffd4c4a8), juce::Colour(0xfff5efe6), juce::Colour(0xffc8bca8),
      juce::Colour(0xff1a1612), juce::Colour(0xffc87840), juce::Colour(0xff58c8b8),
      juce::Colour(0xfff8f0e0), juce::Colour(0xffb8a890), juce::Colour(0xffe8d8c0), juce::Colour(0xfff0d8e8),
      juce::Colour(0xffd8c8b0), juce::Colour(0xfff8f0e8) },
    /* 2 COBALT — deep blue and silver */
    { juce::Colour(0xff1a2a4a), juce::Colour(0xff0a0e1a), juce::Colour(0xff060a14), juce::Colour(0xff2a3a5a),
      juce::Colour(0xff3a4a6a), juce::Colour(0xff6a8aba), juce::Colour(0xffe0e8f8), juce::Colour(0xff8a9aba),
      juce::Colour(0xff0a0e1a), juce::Colour(0xff4a8aff), juce::Colour(0xff20e0d0),
      juce::Colour(0xffe8f0ff), juce::Colour(0xff4a6a9a), juce::Colour(0xff60a0ff), juce::Colour(0xffc080ff),
      juce::Colour(0xff8aa0c0), juce::Colour(0xffe0e8ff) },
    /* 3 CRIMSON — dark red and gold */
    { juce::Colour(0xff3a1a1a), juce::Colour(0xff1a0a0a), juce::Colour(0xff140606), juce::Colour(0xff5a2a2a),
      juce::Colour(0xff6a3a3a), juce::Colour(0xffba6a6a), juce::Colour(0xfff8e8e0), juce::Colour(0xffba9a8a),
      juce::Colour(0xff1a0a0a), juce::Colour(0xffd4a040), juce::Colour(0xffe06040),
      juce::Colour(0xfffff0e0), juce::Colour(0xff9a6a5a), juce::Colour(0xffff8060), juce::Colour(0xffffc080),
      juce::Colour(0xffc09080), juce::Colour(0xffffe8d0) }
};
/* the active palette, set by the panel's skin index */
inline Palette &activePalette() { static Palette p = palettes[0]; return p; }
inline void setPalette(int skin) { activePalette() = palettes[juce::jlimit(0, 3, skin)]; }

namespace col
{
const juce::Colour &blue()    { return activePalette().blue; }
const juce::Colour &black()   { return activePalette().black; }
const juce::Colour &blackFx() { return activePalette().blackFx; }
const juce::Colour &grey()    { return activePalette().grey; }
const juce::Colour &greyLight(){ return activePalette().greyLight; }
const juce::Colour &header()  { return activePalette().header; }
const juce::Colour &print()   { return activePalette().print; }
const juce::Colour &printDim(){ return activePalette().printDim; }
const juce::Colour &ink()     { return activePalette().ink; }
const juce::Colour &orange()  { return activePalette().orange; }
const juce::Colour &teal()    { return activePalette().teal; }
const juce::Colour &led()     { return activePalette().led; }
const juce::Colour &pad()     { return activePalette().pad; }
const juce::Colour &padLit()  { return activePalette().padLit; }
const juce::Colour &padSel()  { return activePalette().padSel; }
const juce::Colour &round()   { return activePalette().round; }
const juce::Colour &roundLit(){ return activePalette().roundLit; }
}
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
 * whole panel under the parts */
void lamp(juce::Graphics &, juce::Rectangle<float> panel);
/* the parts' shadows on the panel, cast by the lamp: soft and long, each pointing away from it from where the part sits
 * (all in two small pictures blurred once: fast) */
struct Caster { juce::Path foot; float height; };
void castShadows(juce::Graphics &, const std::vector<Caster> &parts, juce::Rectangle<float> panel);
/* dust: specks and little clumps between the parts, more along the edges of the fields and at the bottom */
void dust(juce::Graphics &, juce::Rectangle<float> area, const std::vector<juce::Rectangle<float>> &keepOut, int n, int seed);
void walnut(juce::Graphics &, juce::Rectangle<float> r, int seed);
/* the
