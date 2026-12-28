// Spielt Messung 5 (Filtermodelle, Digital Former) mit der Osmia-Engine nach: Stereo, 32 Bit float, 48 kHz, 40 s je Abschnitt
#include "../../Source/Engine.h"
#include <xmmintrin.h>
using namespace osmia;
int main (int, char** a)
{
    _mm_setcsr (_mm_getcsr() | 0x8040); const int CW[6] = { 0, 32, 48, 64, 80, 96 }, CV[6] = { 1, 64, 83, 102, 114, 127 }, AW[6] = { 0, 25, 51, 76, 102, 127 }, AV[6] = { 1, 25, 51, 76, 102, 127 };
    FILE* o = fopen (a[1], "wb"); std::vector<float> L (48000), R (L); long pos = 0;
    auto to = [&] (Engine& e, double t) { long n = lround (t * 48000) - pos; while (n > 0) { const int k = (int) std::min (n, 48000L); e.render (L.data(), R.data(), k); for (int i = 0; i < k; ++i) { fwrite (&L[(size_t) i], 4, 1, o); fwrite (&R[(size_t) i], 4, 1, o); } n -= k; pos += k; } };
    const int model[4] = { fmLargo, fmNave, fmPpg, fmQuantum }, df[6] = { fDrive, fGain, fCombP, fCombM, fBits, fRing };
    for (int s = 0; s < 10; ++s)
    {
        Engine e; e.p[pMaster] = -40; e.p[pPitchVar] = 0; e.p[pRevMix] = 0; e.p[oMode] = 1; for (int j = 0; j < 5; ++j) e.p[oM0 + j] = macroDefault (1, j);
        e.p[oLevel] = .5f; e.p[env (0, eA)] = .001f; e.p[env (0, eS)] = 1; e.p[env (0, eR)] = .05f; e.p[env (0, eVel)] = 0; e.p[pType1] = 1; e.p[pRes1] = 0; const bool f = s < 4; if (f) e.p[pModel1] = (float) model[s]; else { e.p[pDfType] = (float) df[s - 4]; e.p[pDfAmt] = 0; e.p[pDfCol] = 0; }
        e.p[pSlot0] = sWheel; e.p[pSlot0 + 1] = (float) (f ? dCut1 : dDfAmt); e.p[pSlot0 + 2] = f ? -1 : 1; e.p[pSlot0 + 3] = 13; e.p[pSlot0 + 4] = (float) (f ? dRes1 : dDfCol); e.p[pSlot0 + 5] = 1; e.prepare (48000);
        for (int q = 0; q < 36; ++q) { const double t = 40.0 * s + q; to (e, t); e.wheel = (float) (f ? CW : AW)[q / 6] / 127.0f; to (e, t + .03125); e.noteOn (36, (float) (f ? CV : AV)[q % 6] / 127.0f); to (e, t + .88); e.noteOff (36); }
        to (e, 40.0 * s + 40);
    }
    fclose (o);
}
