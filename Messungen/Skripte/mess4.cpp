// Spielt Messung 4 (Kernel) mit der Osmia-Engine nach: Stereo, 32 Bit float, Abtastrate als zweites Argument, 40 s je Abschnitt
#include "../../Source/Engine.h"
#include <xmmintrin.h>
using namespace osmia;
int main (int c, char** a)
{
    _mm_setcsr (_mm_getcsr() | 0x8040); const int F[17] = { 0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120, 127 }; const double sr = c > 2 ? atof (a[2]) : 48000;
    FILE* o = fopen (a[1], "wb"); std::vector<float> L (48000), R (L); long pos = 0;
    auto to = [&] (Engine& e, double t) { long n = lround (t * sr) - pos; while (n > 0) { const int k = (int) std::min (n, 48000L); e.render (L.data(), R.data(), k); for (int i = 0; i < k; ++i) { fwrite (&L[(size_t) i], 4, 1, o); fwrite (&R[(size_t) i], 4, 1, o); } n -= k; pos += k; } };
    for (int s = 0; s < 10; ++s)
    {
        Engine e; e.p[pMaster] = -30; e.p[pPitchVar] = 0; e.p[pRevMix] = 0; e.p[oMode] = mKernel; e.p[oLevel] = .7f; for (int j = 0; j < 5; ++j) e.p[oM0 + j] = 0;
        e.p[env (0, eA)] = .001f; e.p[env (0, eS)] = 1; e.p[env (0, eR)] = .05f; e.p[pSlot0] = sWheel; e.p[pSlot0 + 1] = dOsc0 + xM0; e.p[pSlot0 + 2] = 1;
        auto& K = e.kp[0]; K = blankPatch(); K[kTpl] = 0; auto set = [&] (int k, int p, float v) { K[(size_t) kern (k, p)] = v; };
        const bool solo = s >= 4 && s <= 6; const int dest[10] = { kdLevel, kdLevel, kdLevel, kdFeedback, kdPitch, kdAttack, kdDecay, kdLevel, kdLevel, kdLevel };
        if (solo) { set (0, kOn, 1); set (0, kOut, 1); set (0, kLev, 1); if (s == 6) { set (0, kLev1, 0); set (0, kSus, 0); set (0, kDec2, 0); } }
        else { set (1, kOn, 1); set (1, kOut, 1); set (1, kLev, 1); if (s != 3) { set (0, kOn, 1); set (0, kLev, 0); set (0, kScale, s < 3 ? (float) s : 0); set (1, kSrc1, 1); set (1, kMod, s == 7 ? kmTrue : s == 8 ? kmRing : s == 9 ? kmAm : kmPhase); if (s > 7) set (0, kRat, 3); } }
        K[(size_t) kmac (0, 0, 0)] = (float) kdest (s == 3 ? 1 : 0, dest[s]); e.prepare (sr); const double t0 = 40.0 * s; const int note = s == 4 ? 36 : s == 5 || s == 6 ? 60 : 48; const bool re = s == 5 || s == 6;
        for (int q = 0; q < 17; ++q) { const double t = t0 + 2 * q; to (e, t); e.wheel = (float) F[q] / 127.0f; to (e, t + .03125); if (re || q == 0) e.noteOn (note, 100 / 127.0f); if (re) { to (e, t + 1.73); e.noteOff (note); } }
        to (e, t0 + 34); e.noteOff (note); to (e, t0 + 40);
    }
    fclose (o);
}
