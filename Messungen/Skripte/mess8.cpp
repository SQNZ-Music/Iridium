// Spielt Messung 8 (Kompressor, Flanger-Tiefe, Delay, Hall) mit der Osmia-Engine nach. Stereo, 32 Bit float, 48 kHz.
// Zeilen auf stdin aus mess8.json: Abschnitt Sekunde Dauer Note Rad Velocity, danach Anzahl Spruenge und je Sekunde (ab Note) und Rad
#include "../../Source/Engine.h"
#include <immintrin.h>
#include <cstdio>
using namespace osmia;
struct Step { int s; double t, d; int n, w, v; std::vector<std::pair<double, int>> j; };
int main (int, char** arg)
{
    _mm_setcsr (_mm_getcsr() | 0x8040); std::vector<Step> all; Step q; int m; while (scanf ("%d %lf %lf %d %d %d %d", &q.s, &q.t, &q.d, &q.n, &q.w, &q.v, &m) == 7) { q.j.assign ((size_t) m, {}); for (auto& z : q.j) if (scanf ("%lf %d", &z.first, &z.second) != 2) return 1; all.push_back (q); }
    FILE* o = fopen (arg[1], "wb"); std::vector<float> L (48000), R (L); long pos = 0;
    auto to = [&] (Engine& e, double t) { long n = lround (t * 48000) - pos; while (n > 0) { const int k = (int) std::min (n, 48000L); e.render (L.data(), R.data(), k); for (int i = 0; i < k; ++i) { fwrite (&L[(size_t) i], 4, 1, o); fwrite (&R[(size_t) i], 4, 1, o); } n -= k; pos += k; } };
    static const int T[8] = { fxComp, fxComp, fxComp, 0, fxFlanger, fxDelay, fxDelay, fxReverb }; static const float V[8] = { 1, 1, 1, 1, .35f, .7f, .7f, .5f }, W[8] = { .1875f, .1875f, .1875f, .1875f, 0, 0, 0, .6875f };
    for (int s = 0; s < 8; ++s)
    {
        Engine e; float* p = e.p; p[pMaster] = 0; p[pPitchVar] = 0; for (int i = 0; i < 5; ++i) p[pFx1 + i] = 0; p[env (0, eA)] = .001f; p[env (0, eS)] = 1; p[env (0, eR)] = .05f; p[env (0, eVel)] = 0; p[pType1] = 1; p[pRes1] = 0; p[pCut1] = 20000; p[oLevel] = V[s]; p[oMode] = 1; for (int j = 0; j < 5; ++j) p[oM0 + j] = macroDefault (1, j);
        p[oM0] = W[s]; p[pFx1] = (float) T[s];
        if (s < 3) { static const float A[3][7] = { { -22.5f, 5.1f, 0, .1f, 235, 0, 0 }, { -33.75f, 30, 0, 50, 580, 0, 0 }, { -22.5f, 100, 15, 12, 410, 0, 1 } }; const float* a = A[s]; p[pCoThr] = a[0]; p[pCoRatio] = a[1]; p[pCoIn] = a[2]; p[pCoAtt] = a[3]; p[pCoRel] = a[4]; p[pCoOut] = a[5]; p[pCoAuto] = a[6]; }
        if (s == 4) { p[pFlMix] = .5f; p[pFlDelay] = 9.02f; p[pFlRate] = .35f; p[pFlFb] = .45f; p[pFlPhase] = .5f; p[pFlShape] = 1; }
        if (s == 5 || s == 6) { p[pDlyLink] = 0; p[pDlyPing] = 0; p[pDlyMix] = .5f; p[pDlyFb] = 0; p[pDlyTime] = s == 5 ? .18f : .98f; p[pDlyTimeR] = s == 5 ? .5f : 2; p[pDlyLow] = s == 5 ? .15f : .6f; p[pDlyHigh] = s == 5 ? .25f : .75f; }
        if (s == 7) { p[pRevSize] = .25f; p[pRevColor] = 0; p[pRevPre] = .25f; p[pRevDepth] = 0; }
        auto wheel = [&] (int w) { const float x = (float) w / 127; if (s < 4) p[oLevel] = 1 - x; if (s == 4) p[pFlDepth] = x; if (s == 7) p[pRevMix] = 1 - x; };
        double end = 0; for (auto& z : all) if (z.s == s + 1) end = z.t + z.d + 1; e.prepare (48000);
        for (auto& z : all) if (z.s == s + 1) { to (e, z.t - .125); wheel (z.w); to (e, z.t); e.noteOn (z.n, (float) z.v / 127); for (auto& j : z.j) { to (e, z.t + j.first); wheel (j.second); } to (e, z.t + z.d); e.noteOff (z.n); }
        to (e, end + (s == 6 ? 1.5 : .3));
    }
    fclose (o);
}
