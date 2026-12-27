/* The offline manual of BRUTKASTEN (until the homepage manual exists: written here). */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "A morphing analog-style polysynth in the spirit of the Arturia PolyBrute 12: two VCOs with Metalizer, Sync, Sub and FM into two filters - a Steiner-Parker multimode with Brute Factor and a 24 dB ladder with Disto - three envelopes, three LFOs, a 12 x 32 pad matrix, MORPHEE and a ribbon. Every sound has an A and a B side: MORPH blends them. 12 or 24 voices.", "" },
    { 'H', "A sound in 10 seconds", "" },
    { 'R', "STEP 1 Load it", "Put BRUTKASTEN on an instrument track. It's under the maker swtdr34mz." },
    { 'R', "STEP 2 Pick a sound", "Click the display or use PANEL < >: Init and three SIGNATURE sounds to learn from. The rest you make." },
    { 'R', "STEP 3 Turn the mod wheel", "Every SIGNATURE sound morphs from its A side to its B side on the wheel. Then try MORPHEE." },
    { 'H', "Morphing", "" },
    { 'R', "MORPH (the round key)", "Lit: the knobs edit the B side; dark: the A side. A new sound starts with B the same as A." },
    { 'R', "MORPH", "Blends A into B. The matrix can move it too (mod wheel, MORPHEE, an LFO)." },
    { 'H', "The panel, section by section", "" },
    { 'R', "VCO 1 / VCO 2", "Triangle into saw, square over it, pulse width. VCO 1: Metalizer folds the triangle, Sync to VCO 2. VCO 2: Sub an octave down, FM 2 > 1." },
    { 'R', "MIXER", "Each source's level and where it goes: Steiner, Ladder or both. COLOR tilts the noise." },
    { 'R', "STEINER", "2-pole multimode: LP > HP > BP. BRUTE FACTOR feeds its output back in - growl, then a howl." },
    { 'R', "LADDER", "24 dB low pass, DISTO drives its input. SERIES > PAR: Steiner into Ladder, or both side by side." },
    { 'R', "MATRIX", "MODS: each row a source (A-L), each pad a destination; keys 1-4 page through the 32 destinations. Click a pad: a route (pink), turn AMOUNT. Click it again: gone. PRESETS: the pads call up the sounds." },
    { 'R', "EFFECTS", "Modulation (chorus, phaser, flanger), delay (BBD, ping, digital), reverb (hall, plate, room). FX: insert or bypass." },
    { 'R', "SEQ / ARP", "ARP, HOLD, PLAY MODE, TIME DIV, SEQ LENGTH (octaves), TAP, RATE and GATE work the arpeggiator. The sequencer and MOTION REC are on the panel as on the original, not in this version." },
    { 'R', "LEFT", "POLYPHONY: poly, unison, mono. TIMBRALITY: single or split. WHEEL and MORPHEE: what they do. OCTAVE shifts the keys." },
    { 'R', "VOICE LIMIT", "Slow computer? Never more voices than this at once, so less CPU. Right-click the display, or Settings, page GLOBALS. Kept with your project, not with the sound." },
    { 'R', "STUDIO", "Every parameter on one page, for the mouse." },
    { 'P', "BRUTKASTEN by swtdr34mz. Unofficial and independent - not affiliated with Arturia; POLYBRUTE is their product.", "" },
    { 0, nullptr, nullptr }
};
