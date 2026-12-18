/* The offline manual of BRUTKASTEN (until the homepage manual exists: written here). */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "A morphing analog-style polysynth in the spirit of the Arturia PolyBrute 12: two VCOs with Metalizer, Sync, Sub and FM into two filters - a Steiner-Parker multimode with Brute Factor and a 24 dB ladder with Disto - three envelopes, three LFOs, a 12-slot matrix, MORPHEE and a ribbon. Every sound has an A and a B side: MORPH blends them. 12 or 24 voices.", "" },
    { 'H', "A sound in 10 seconds", "" },
    { 'R', "STEP 1 Load it", "Put BRUTKASTEN on an instrument track. It's under the maker swtdr34mz." },
    { 'R', "STEP 2 Pick a sound", "Click the display or turn VALUE: Init and three SIGNATURE sounds to learn from. The rest you make." },
    { 'R', "STEP 3 Turn the mod wheel", "Every SIGNATURE sound morphs from its A side to its B side on the wheel. Then try MORPHEE." },
    { 'H', "Morphing", "" },
    { 'R', "EDIT A / EDIT B", "Which side the knobs edit. COPY A > B starts the B side from A." },
    { 'R', "MORPH", "Blends A into B. The matrix can move it too (mod wheel, MORPHEE, an LFO)." },
    { 'H', "The panel, section by section", "" },
    { 'R', "VCO 1 / VCO 2", "Triangle into saw, square over it, pulse width. VCO 1: Metalizer folds the triangle, Sync to VCO 2. VCO 2: Sub an octave down, FM 2 > 1." },
    { 'R', "MIXER", "Each source's level and where it goes: Steiner, Ladder or both. COLOR tilts the noise." },
    { 'R', "STEINER", "2-pole multimode: LP > HP > BP. BRUTE FACTOR feeds its output back in - growl, then a howl." },
    { 'R', "LADDER", "24 dB low pass, DISTO drives its input. SERIES > PAR: Steiner into Ladder, or both side by side." },
    { 'R', "MATRIX", "Twelve slots. Click a row, then turn SOURCE, DESTINATION and AMOUNT." },
    { 'R', "EFFECTS", "Distortion, modulation, delay, reverb. The key picks one, TYPE / PARAM 1 / PARAM 2 edit it." },
    { 'R', "SKIN", "Two looks: NOIR and the original's champagne with walnut." },
    { 'P', "BRUTKASTEN by swtdr34mz. Unofficial and independent - not affiliated with Arturia; POLYBRUTE is their product.", "" },
    { 0, nullptr, nullptr }
};
