// Spielt Messung 3 mit der Osmia-Engine nach: Stereo, 32 Bit float, 48 kHz, 40 s je Abschnitt
#include "../../Source/Engine.h"
#include <xmmintrin.h>
using namespace osmia;
int main (int, char** a)
{
    _mm_setcsr (_mm_getcsr() | 0x8040); const int F[17] = { 0, 8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120, 127 }, CH[12] = { 48, 55, 60, 64, 67, 71, 74, 77, 81, 84, 88, 91 }, N[8] = { 1, 2, 3, 4, 6, 8, 10, 12 }, VE[9] = { 1, 16, 32, 48, 64, 80, 100, 120, 127 };
    FILE* o = fopen (a[1], "wb"); std::vector<float> L (48000), R (L); long pos = 0;
    auto to = [&] (Engine& e, double t) { long n = lround (t * 48000) - pos; while (n > 0) { const int c = (int) std::min (n, 48000L); e.render (L.data(), R.data(), c); for (int i = 0; i < c; ++i) { fwrite (&L[(size_t) i], 4, 1, o); fwrite (&R[(size_t) i], 4, 1, o); } n -= c; pos += c; } };
    for (int s = 0; s < 10; ++s)
    {
        Engine e; const int md = s == 9 ? 3 : 1; e.p[pMaster] = -30; e.p[pPitchVar] = 0; e.p[pRevMix] = 0; e.p[oMode] = md; for (int j = 0; j < 5; ++j) e.p[oM0 + j] = macroDefault (md, j);
        e.p[env (0, eA)] = .001f; e.p[env (0, eS)] = 1; e.p[env (0, eR)] = .05f; auto mod = [&] (int d, float x) { e.p[pSlot0] = sWheel; e.p[pSlot0 + 1] = (float) d; e.p[pSlot0 + 2] = x; };
        const float vol[10] = { .5f, .5f, .5f, .35f, .35f, .7f, .7f, 1, 1, 1 }, res[10] = { 0, .25f, .5f, .9f, 1, .5f, .5f, .5f, .5f, 0 }; const int ty[10] = { 0, 1, 1, 1, 1, 7, 13, 3, 5, 0 };
        e.p[oLevel] = vol[s]; e.p[pRes1] = res[s]; e.p[pType1] = (float) ty[s]; if (s == 0) e.p[env (0, eVel)] = 1; if (s >= 1 && s <= 6) mod (dCut1, -1); if (s == 7 || s == 8) { e.p[pCut1] = 425; mod (dOsc0 + (int) xLevel, -1); } if (s == 9) mod (dOsc0 + (int) xM0 + 3, .5f);
        e.prepare (48000); const double t0 = 40.0 * s; const int note = s <= 4 ? 24 : s == 9 ? 48 : 36;
        for (int q = 0; q < 17; ++q)
        {
            const double t = t0 + 2 * q; to (e, t); e.wheel = (float) (s == 0 ? 0 : s <= 4 ? 41 + q : F[q]) / 127.0f; to (e, t + .03125);
            if (s == 0) { const int n = q < 8 ? N[q] : 1; const float ve = (float) (q < 8 ? 100 : VE[q - 8]) / 127; for (int i = 0; i < n; ++i) e.noteOn (CH[i], ve); to (e, t + 1.73); for (int i = 0; i < n; ++i) e.noteOff (CH[i]); }
            else if (s == 9) { e.noteOn (note, 100 / 127.0f); to (e, t + 1.73); e.noteOff (note); }
            else if (q == 0) e.noteOn (note, 100 / 127.0f);
        }
        to (e, t0 + 34); e.noteOff (note); to (e, t0 + 40);
    }
    fclose (o);
}
