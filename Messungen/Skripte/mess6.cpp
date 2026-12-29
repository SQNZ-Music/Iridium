// Spielt Messung 6 (Timbre-Seite, Drive) mit der Osmia-Engine nach: Stereo, 32 Bit float, 48 kHz, 40 s je Abschnitt. Schritte aus mess67.json (als Textzeilen auf stdin)
#include "../../Source/Engine.h"
#include <immintrin.h>
#include <cstdio>
using namespace osmia;
struct Step { int s; double t, d; int n, r, v, a; };
int main (int, char** arg)
{
    _mm_setcsr (_mm_getcsr() | 0x8040); std::vector<Step> all; Step q; while (scanf ("%d %lf %lf %d %d %d %d", &q.s, &q.t, &q.d, &q.n, &q.r, &q.v, &q.a) == 7) all.push_back (q);
    FILE* o = fopen (arg[1], "wb"); std::vector<float> L (48000), R (L); long pos = 0;
    auto to = [&] (Engine& e, double t) { long n = lround (t * 48000) - pos; while (n > 0) { const int k = (int) std::min (n, 48000L); e.render (L.data(), R.data(), k); for (int i = 0; i < k; ++i) { fwrite (&L[(size_t) i], 4, 1, o); fwrite (&R[(size_t) i], 4, 1, o); } n -= k; pos += k; } };
    using V = std::vector<std::pair<int, float>>; const V sec[10][3] = {      // Abweichungen der drei Varianten von der Grundstellung
        { { { oColM, 1 } }, { { oColM, 2 } }, { { oColM, 3 } } }, { { { oColM, 4 } }, { { oSkew, 0 } }, { { oSkew, .5f } } }, { { { oSkew, .75f } }, { { oSkew, 1 } }, { { oF0, 0 } } },
        { { { oF0, .5f } }, { { oF0, 1 } }, { { oHiC, 0 } } }, { { { oHiC, .3f } }, { { oHiC, .6f } }, { { oHiC, 1 } } }, { { { oM3, 0 } }, { { oM3, 0 }, { oSprM, 1 } }, {} },
        { { { oQCur, 0 }, { oM4, .4f } }, { { oQCur, .66f }, { oM4, .4f } }, { { oQCur, 1 }, { oM4, .4f } } }, { {}, { { oM1, .75f } }, { { oM1, .75f }, { oKtrk, 0 } } }, { { { oFx, 0 } }, { { oFx, 3 } }, { { oFx, 4 } } }, { {}, {}, {} } };
    auto wave = std::make_shared<std::vector<float>>();
    for (int s = 0; s < 10; ++s)
        for (int k = 0; k < (s == 9 ? 1 : 3); ++k)
        {
            Engine e; e.p[pMaster] = 0; e.p[pPitchVar] = 0; for (int i = 0; i < 5; ++i) e.p[pFx1 + i] = 0; e.p[env (0, eA)] = .001f; e.p[env (0, eS)] = 1; e.p[env (0, eR)] = .05f; e.p[env (0, eVel)] = s == 9 ? 1 : 0; e.p[pType1] = 1; e.p[pRes1] = 0; e.p[pCut1] = 20000; e.p[oLevel] = 1;
            const int mode = s < 7 ? 3 : s < 9 ? 0 : 1; e.p[oMode] = (float) mode; for (int j = 0; j < 5; ++j) e.p[oM0 + j] = macroDefault (mode, j);
            if (mode == 3) { e.p[oM0] = 0; e.p[oM1] = 0; e.p[oM2] = 0; e.p[oM3] = .5f; e.p[oM4] = .68f; e.p[oSpread] = .25f; } if (mode == 0) { e.p[oM0] = 0; e.p[oM1] = .5f; e.p[oM2] = 0; e.p[oM3] = 0; e.p[oM4] = .5f; e.p[oTable] = 0; }
            if (mode == 0) { std::vector<float> c (2048 * 2); for (size_t i = 0; i < c.size(); ++i) c[i] = std::sin (kTwoPi * (float) i / 2048); e.own[0] = UserTable::make ("Sinus", std::move (c)); e.p[oTable] = 8; }
            if (s == 9) { e.p[pFx1] = fxDrive; e.p[pDrType] = 0; e.p[pDrMix] = 1; e.p[pDrTone] = 1; e.p[pDrAmt] = 0; }
            for (auto [i, x] : sec[s][k]) e.p[i] = x;
            e.prepare (48000);
            for (auto& z : all) if (z.s == s + 1 && (s == 9 || (z.r ? 1 : z.v == 127 ? 2 : 0) == k))
            {
                to (e, z.t - .1); const float a = (float) z.a / 127;
                if (s < 5) e.p[oM0] = a; else if (s == 5) e.p[k == 2 ? oM2 : oM3] = k == 0 ? .5f * a : a; else if (s == 6) e.p[oM4] = .4f + .4f * a; else if (s == 7) e.p[oBril] = a; else if (s == 8) e.p[oM2] = a; else { e.p[pDrAmt] = (float) z.r / 127; e.p[pDrGain] = 10 * a; }
                to (e, z.t); e.noteOn (z.n, (float) z.v / 127); to (e, z.t + z.d); e.noteOff (z.n);
            }
        }
    { Engine e; e.prepare (48000); e.p[pMaster] = -90; to (e, 400); }
    fclose (o);
}
