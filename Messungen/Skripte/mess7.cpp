// Spielt Messung 7 (Effekte) mit der Osmia-Engine nach. Stereo, 32 Bit float, 48 kHz. Schritte aus mess67.json als Textzeilen auf stdin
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
    static const int T[10] = { fxEq, fxEq, fxDelay, fxDelay, fxReverb, fxPhaser, fxPhaser, fxFlanger, fxChorus, fxTrem }; static const float V[10] = { .35f, .35f, .7f, .7f, .5f, .35f, .35f, .35f, .5f, .8f };
    for (int s = 0; s < 10; ++s)
    {
        Engine e; float* p = e.p; p[pMaster] = 0; p[pPitchVar] = 0; for (int i = 0; i < 5; ++i) p[pFx1 + i] = 0; p[env (0, eA)] = .001f; p[env (0, eS)] = 1; p[env (0, eR)] = .05f; p[env (0, eVel)] = 0; p[pType1] = 1; p[pRes1] = 0; p[pCut1] = 20000; p[oLevel] = V[s]; p[oMode] = 1; for (int j = 0; j < 5; ++j) p[oM0 + j] = macroDefault (1, j);
        p[oM0] = s == 8 ? .1875f : s == 4 ? .6875f : 0; p[pFx1] = (float) T[s];
        if (s < 2) { const float A[2][10] = { { 101, 14, 992, 12, .63f, 2017, -12, 1.75f, 11600, -10 }, { 203, -10, 406, 18, .1f, 3438, 8, 6.04f, 4640, 6 } }; for (int i = 0; i < 10; ++i) p[pEqLoF + i] = A[s][i]; }
        if (s == 2 || s == 3) { p[pDlyLink] = 0; p[pDlyPing] = 0; p[pDlyMix] = s == 2 ? .5f : 1; p[pDlyFb] = 0; p[pDlyLow] = s == 3 ? .3f : 0; p[pDlyHigh] = s == 3 ? .5f : 0; p[pDlyTime] = p[pDlyTimeR] = s == 3 ? .0288f : .001f; }
        if (s == 4) { p[pRevMix] = .5f; p[pRevPre] = 0; p[pRevDepth] = 0; }
        if (s == 5 || s == 6) { p[pPhModel] = (float) (s - 4); p[pPhStages] = (float) (s - 4); p[pPhFreq] = s == 5 ? .5f : .25f; p[pPhQ] = s == 5 ? .5f : .8f; p[pPhPhase] = s == 5 ? 0 : 1; p[pPhShape] = s == 5; p[pPhMix] = .5f; }
        if (s == 7) { p[pFlDelay] = 2.2714f; p[pFlMix] = .5f; } if (s == 8) { p[pChoDelay] = 18; p[pChorus] = 1; } if (s == 9) { p[pTrPhase] = 1; p[pTrSmooth] = 0; }
        e.prepare (48000);
        for (auto& z : all) if (z.s == s + 1)
        {
            to (e, z.t - .125); const float w = (float) z.r / 127, a = (float) z.a / 127, v = (float) z.v / 127;
            if (s == 3) { p[pDlyFb] = std::min (.95f, w * w); p[pDlyMix] = 1 - a; } if (s == 4) { p[pRevSize] = w; p[pRevColor] = 2 * a - 1; }
            if (s == 5 || s == 6) { p[pPhDepth] = w; p[pPhFb] = v < .01f ? 0 : .9f * v; const float x = s == 5 ? .15f + .85f * a : .3f; p[pPhRate] = 5 * x * x; } if (s == 7) { p[pFlDepth] = w; p[pFlFb] = v < .01f ? 0 : .9f * v; }
            if (s == 8) { const float x = .15f + .85f * a; p[pChoRate] = 20 * x * x; p[pChoDepth] = w; p[pChorus] = 1 - .5f * v; } if (s == 9) { p[pTrDepth] = a; p[pTrRate] = std::max (.05f, 40 * v * v); }
            to (e, z.t); e.noteOn (z.n, v); to (e, z.t + z.d); e.noteOff (z.n);
        }
        to (e, 40.0 * (s + 1));
    }
    fclose (o);
}
