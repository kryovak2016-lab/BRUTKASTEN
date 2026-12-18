/* the tooltips' words (until the homepage manual exists: written here). */
#pragma once
#include "SwtdHelp.h"

static const swtd::TipText kTips[] = {
    { "MORPH", u8"Blends the A side into the B side. The matrix can move it too." },
    { "TUNE", u8"The oscillator's pitch in semitones." },
    { "TRI > SAW", u8"From the triangle to the sawtooth." },
    { "SQUARE", u8"The square laid over it." },
    { "PULSE WIDTH", u8"The square's width." },
    { "METALIZER", u8"Folds the triangle back on itself: metallic overtones." },
    { "SYNC", u8"VCO 1 restarts with VCO 2." },
    { "SUB", u8"A square an octave under VCO 2." },
    { "FM 2 > 1", u8"VCO 2 bends VCO 1's pitch at audio rate." },
    { "LEVEL", u8"How loud each source is." },
    { "STEINER < > LADDER", u8"Where each source goes: Steiner, both, Ladder." },
    { "COLOR", u8"The noise: red to white to blue." },
    { "CUTOFF", u8"Where the filter closes." },
    { "RESONANCE", u8"The peak at the cutoff." },
    { "BRUTE FACTOR", u8"The Steiner's output fed back in: growl, then a howl." },
    { "LP > HP > BP", u8"The Steiner's mode, blended." },
    { "ENV AMT", u8"How far the VCF envelope moves the cutoff (both ways)." },
    { "DISTO", u8"Drives the ladder's input." },
    { "NOISE FM", u8"Noise shakes the ladder's cutoff." },
    { "VCO 2 FM", u8"VCO 2 shakes the Steiner's cutoff." },
    { "SERIES > PAR", u8"Steiner into Ladder, or both side by side." },
    { "MASTER CUT", u8"Both cutoffs at once." },
    { "KEY TRACK", u8"The cutoffs follow the keys." },
    { "MORPHEE", u8"Touch and drag: X and Y, pressure is Z. Sources for the matrix." },
    { "RIBBON", u8"A source for the matrix; springs back to the middle." },
    { "AMOUNT", u8"The chosen route's amount (the pink pad), both ways." },
    { "TYPE", u8"The picked effect's type." },
    { "PARAM 1", u8"The picked effect's first knob." },
    { "PARAM 2", u8"The picked effect's second knob." },
    { "GLIDE", u8"Slides from note to note." },
    { "VOLUME", u8"The plugin's level." },
    { nullptr, nullptr }
};
