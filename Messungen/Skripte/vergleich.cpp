// Spielt eine Phrase mit beliebigen Reglerwerten. stdin: "S" neuer Klang, "P id wert", "N sekunde dauer note velocity", "E ende"
#include "../../Source/Engine.h"
#include <immintrin.h>
#include <cstdio>
#include <cstring>
using namespace osmia;
int main (int, char** arg)
{
    _mm_setcsr (_mm_getcsr() | 0x8040); FILE* o = fopen (arg[1], "wb"); char c[8], id[32]; std::unique_ptr<Engine> e; struct N { double t, d; int n, v; }; std::vector<N> notes; const auto& D = defs();
    while (scanf ("%7s", c) == 1)
    {
        if (*c == 'S') { e = std::make_unique<Engine>(); notes.clear(); for (size_t i = 0; i < D.size(); ++i) e->p[i] = D[i].def; e->p[pMaster] = 0; for (int i = 0; i < 5; ++i) e->p[pFx1 + i] = 0; }
        if (*c == 'P') { float v; if (scanf ("%31s %f", id, &v) != 2) return 1; bool ok = false; for (size_t i = 0; i < D.size(); ++i) if (D[i].id == id) { e->p[i] = v; ok = true; } if (! ok) fprintf (stderr, "FEHLT %s\n", id); }
        if (*c == 'N') { N n; if (scanf ("%lf %lf %d %d", &n.t, &n.d, &n.n, &n.v) != 4) return 1; notes.push_back (n); }
        if (*c == 'E')
        {
            double end; if (scanf ("%lf", &end) != 1) return 1; std::vector<std::pair<double, int>> ev; for (int i = 0; i < (int) notes.size(); ++i) { ev.push_back ({ notes[(size_t) i].t, i + 1 }); ev.push_back ({ notes[(size_t) i].t + notes[(size_t) i].d, -i - 1 }); } ev.push_back ({ end, 0 }); std::sort (ev.begin(), ev.end());
            e->prepare (48000); long pos = 0; for (auto [t, i] : ev) { long n = lround (t * 48000) - pos; std::vector<float> L ((size_t) n), R (L); if (n) e->render (L.data(), R.data(), (int) n); for (size_t k = 0; k < L.size(); ++k) { fwrite (&L[k], 4, 1, o); fwrite (&R[k], 4, 1, o); } pos += n; if (i > 0) e->noteOn (notes[(size_t) i - 1].n, (float) notes[(size_t) i - 1].v / 127); if (i < 0) e->noteOff (notes[(size_t) -i - 1].n); }
        }
    }
    fclose (o);
}
