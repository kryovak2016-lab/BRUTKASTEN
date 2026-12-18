/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BRUTKASTEN) */
/* BRUTKASTEN's own parts, as on a Poly D: the Moog knob (a glossy black fluted skirt, a spun aluminium top, the white line),
 * the coloured rocker switches (orange, turquoise, green, white; two or three positions), the black slide switches,
 * the yellow chorus keys, the sequencer's red keys and pads (lit from inside), the pink wheels glowing from below.
 * Each part draws itself whole, inside its own bounds. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace pony
{
void releaseParts();
/* the aluminium top of a Moog knob: spun rings, the lamp's streak across them, a dull edge */
void knobTop(juce::Graphics &, juce::Rectangle<float> top, int seed);
/* the white line from the top's edge down the skirt (ang: radians from up, clockwise) */
void knobLine(juce::Graphics &, juce::Rectangle<float> cap, float ang);
/* a rocker: cap in r, colour, n positions (2, 3), pos the one down; vertical: it rocks up and down */
void rocker(juce::Graphics &, juce::Rectangle<float> r, juce::Colour c, int n, int pos, bool vertical, int seed, bool over);
/* a small black slide switch: r its slot, n positions, pos */
void slide(juce::Graphics &, juce::Rectangle<float> r, int n, int pos, bool vertical);
/* the chorus key: a square yellow cap */
void yellowKey(juce::Graphics &, juce::Rectangle<float> r, bool down, int seed);
/* a red key (small: the function keys; pad: the steps), lit: glowing from inside */
void redKey(juce::Graphics &, juce::Rectangle<float> r, bool lit, bool down, bool pad, int seed, juce::Colour glow = juce::Colour());
/* an LED: its colour, its level (0..1), its glow inside r */
void led(juce::Graphics &, juce::Rectangle<float> r, juce::Colour c, float level, bool ring = false);
/* a wheel in its slot: pos 0..1 (0.5 the middle), lit from below */
void wheel(juce::Graphics &, juce::Rectangle<float> r, float pos);
/* the beech cheek of the Poly D (lighter than walnut, its grain running along) */
void beechCheek(juce::Graphics &, juce::Rectangle<float> r, bool right, int seed);
/* the nameplate: brushed aluminium, the name printed with its last letter boxed (PONY [H]) */
void namePlate(juce::Graphics &, juce::Rectangle<float> r, bool name = true);
/* the name as the panel prints it: PONY and the boxed H */
void nameMark(juce::Graphics &, juce::Rectangle<float> r, juce::Colour c);
/* a jack socket, a toggle: the output's hardware */
void jack(juce::Graphics &, juce::Point<float> c, float r);
} // namespace pony
namespace pony
{
/* the Moog pointer knob (RANGE, WAVEFORM): a wide glossy skirt, the body with its wing running out to the edge, the
   cream line down the wing, the spun top; ang: radians from up */
void wingKnob(juce::Graphics &, juce::Rectangle<float> cap, float ang, int seed);
}
namespace pony
{
/* the round Moog knob, seen from above as in the photos: a glossy black body with ten soft scallops, the spun aluminium
   top (its brushed cone: two bright and two dark quarters, staying with the lamp), the white dot at the rim. big: with
   the flared fluted skirt under it (TUNE, the oscillators' FREQUENCY) */
void moogKnob(juce::Graphics &, juce::Rectangle<float> cap, float ang, int seed, bool big);
/* the spun top alone (the brushed cone) */
void spunTop(juce::Graphics &, juce::Point<float> c, float r, int seed);
}

/* BRUTKASTEN's own parts, after the PolyBrute 12 (Thomann's photos): its tall, slightly tapered matt black knob with the
 * white line over the top and down the side (the filters' cutoffs in petrol), the printed sunburst round it; its
 * envelope faders; the skins (0 NOIR: black, 1 the original's champagne with walnut) */
namespace pbk
{
struct Ink {
    juce::Colour panel, panel2, print, printDim, line;
};
Ink ink(int skin);
/* the body (everything that does not turn): its print (ticks), its shadow, the side, the top, its wear */
void knobBody(juce::Graphics &, juce::Rectangle<float> cap, int seed, bool petrol, bool big, int skin, bool ticks);
/* the white line: over the top from near the middle to the edge, down the side where it faces the viewer */
void knobPointer(juce::Graphics &, juce::Rectangle<float> cap, float ang, bool big);
/* a fader's slot (in the panel) and its cap at a position (0 bottom .. 1 top) */
void faderSlot(juce::Graphics &, juce::Rectangle<float> r, int skin);
void faderCap(juce::Graphics &, juce::Rectangle<float> r, float pos, int seed);
/* the panel's coat in a skin: the lamp's soft pool up left, a fine grain */
void coat(juce::Graphics &, juce::Rectangle<float> r, int skin);
/* the cheeks: walnut (champagne) or black stained ash (NOIR) */
void cheek(juce::Graphics &, juce::Rectangle<float> r, bool right, int skin);
} // namespace pbk
