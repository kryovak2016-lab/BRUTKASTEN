/* BRUTKASTEN calibration helper (not a test): renders the setup of a C0PYC4T step of the PolyBrute 12 profile
 * (VCO 1 saw into the ladder, nothing else) to a 32-bit float WAV, for comparing with the hardware's recording.
 *   calib out.wav note cutoff res drive fenvAmt fenvDec fenvSus holdS   (all 0..1 as in the profile; fenvAmt 0.5 = 0) */
#include "Engine.h"
#include "Params.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <string>
using namespace f5;
int main(int argc, char **argv)
{
    if (argc < 10)
        return 1;
    const int note = atoi(argv[2]);
    const float c = (float)atof(argv[3]), r = (float)atof(argv[4]), dr = (float)atof(argv[5]), fa = (float)atof(argv[6]),
                fd = (float)atof(argv[7]), fs = (float)atof(argv[8]), hold = (float)atof(argv[9]);
    Program p;
    programInit(p);
    auto set = [&](int i, int v) { p.p[i] = (int16_t)v; if (bOf(i) >= 0) p.p[bOf(i)] = (int16_t)v; };
    set(P_V1_TRISAW, 127); set(P_V1_SQUARE, 0); set(P_MX_V1, 127); set(P_MX_V2, 0); set(P_MX_N, 0); set(P_RT_V1, 127);
    set(P_L_CUT, (int)(c * 1023.0f + 0.5f)); set(P_L_RES, (int)(r * 127.0f + 0.5f)); set(P_L_DISTO, (int)(dr * 127.0f + 0.5f));
    set(P_L_ENV, (int)(fa * 127.0f + 0.5f)); set(P_FE_ATT, 0); set(P_FE_DEC, (int)(fd * 127.0f + 0.5f)); set(P_FE_SUS, (int)(fs * 127.0f + 0.5f));
    set(P_FE_VEL, 0); set(P_AE_VEL, 0); set(P_AE_ATT, 0); set(P_AE_SUS, 127); set(P_AE_REL, 10); set(P_KTRACK, 0);
    set(P_MOD_MIX, 0); set(P_DLY_MIX, 0); set(P_REV_MIX, 0); set(P_DIST_MIX, 0); set(P_GLIDE, 0); set(P_STEREO, 0);
    for (int i = 0; i < NMAT; i++) { set(P_MAT_S + i, MS_OFF); set(P_MAT_D + i, MD_OFF); }
    for (int a = 10; a < argc; a++) {   /* (extra: id=value) */
        std::string t = argv[a];
        auto eq = t.find('=');
        for (int i = 0; i < NPARAM; i++)
            if (t.substr(0, eq) == PARAMS[i].id)
                set(i, atoi(t.c_str() + eq + 1));
    }
    Engine e;
    const float sr = 48000.0f;
    e.prepare(sr);
    e.setProgram(p);
    const int n = (int)((hold + 0.6f) * sr), h = (int)(hold * sr);
    std::vector<float> L(n), R(n);
    e.noteOn(note, 100.0f / 127.0f);
    e.render(L.data(), R.data(), h);
    e.noteOff(note);
    e.render(L.data() + h, R.data() + h, n - h);
    FILE *f = fopen(argv[1], "wb");
    auto w32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
    auto w16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
    fwrite("RIFF", 1, 4, f); w32(36 + n * 4); fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(3); w16(1); w32(48000); w32(48000 * 4); w16(4); w16(32);
    fwrite("data", 1, 4, f); w32(n * 4); fwrite(L.data(), 4, (size_t)n, f);
    fclose(f);
    return 0;
}
