// Misst jeden Werksklang ohne Begrenzer. Ausgabe: Name|Kategorie|Lautheit|Spitze|Schwerpunkt Hz|Rest nach dem Loslassen|Rechenzeit %
#include "../Source/Speech.h"
#include "../Source/Presets.h"
#include <chrono>
#include <map>
#include <cstring>
#if defined(__SSE2__)
#include <xmmintrin.h>
#endif
using namespace osmia;
struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
int main (int argc, char** argv)
{
   #if defined(__SSE2__)
    _mm_setcsr (_mm_getcsr() | 0x8040);
   #endif
    const auto& D = defs(); const char* dump = argc > 1 ? argv[1] : nullptr;
    for (auto& q : presets())
    {
        if ((dump && q.name != dump) || q.cat == "Layer") continue;
        static Engine* e = nullptr; delete e; e = new Engine; std::map<std::string, float> v; for (auto& [k, x] : q.v) v[k] = x;
        for (size_t i = 0; i < D.size(); ++i) { const auto& d = D[i]; float def = d.def; if (d.id.rfind ("osc", 0) == 0) { const auto m = v.find (d.id.substr (0, 5) + "mode"); const int mode = m == v.end() ? 0 : (int) m->second; if (d.id.size() == 7 && d.id[5] == 'm') def = macroDefault (mode, d.id[6] - '0'); if (d.id.substr (5) == "warp") def = jitterDefault (mode); }
            const auto it = v.find (d.id); if (it != v.end() && (it->second < d.lo - 1e-4f || it->second > d.hi + 1e-4f)) std::fprintf (stderr, "BEREICH %s %s %g\n", q.name.c_str(), d.id.c_str(), it->second); e->p[i] = std::clamp (it == v.end() ? def : it->second, d.lo, d.hi); }
        for (int o = 0; o < kOscs; ++o) e->kp[o] = presetPatch (o, q.v); e->pat = presetPattern (q.v);
        for (int o = 0; o < kOscs; ++o) if (const auto it = v.find ("say" + std::to_string (o + 1)); it != v.end()) { bool de = false; const char* t = sayText ((int) it->second, de); double sec = 0; auto c = speak (t, de, sec); e->own[(size_t) o] = UserTable::make (t, std::move (c)); if (! v.count ("sayfree")) e->p[osc (o, oM4)] = travelKnob (sec); }
        auto kid = [] (const std::string& k) { return k.size() > 5 && (k.substr (5) == "tpl" || std::any_of (kdefs().begin(), kdefs().end(), [&] (auto& d) { return d.id == k.substr (5); })); };
        for (auto& [k, x] : v) if (k.rfind ("say", 0) == 0) continue; else if (k.rfind ("sq0", 0) == 0 || (k.size() > 3 && k[0] == 's' && k[1] == 'q' && std::isdigit (k[2])) || k.rfind ("kxa_", 0) == 0 || k.rfind ("kxb_", 0) == 0 || k.rfind ("kba_", 0) == 0 || k.rfind ("kbb_", 0) == 0) { bool ok = false; for (int i = 0; i < kPatN; ++i) ok |= patId (i) == k; if (! ok) std::fprintf (stderr, "UNBEKANNT %s %s\n", q.name.c_str(), k.c_str()); } else if (! kid (k) && std::none_of (D.begin(), D.end(), [&k = k] (auto& d) { return d.id == k; })) std::fprintf (stderr, "UNBEKANNT %s %s\n", q.name.c_str(), k.c_str());
        const bool mono = e->p[pVoice] > 0.5f, bass = q.cat == "Bass", drum = q.cat == "Drums & FX", lead = q.cat == "Lead", slow = q.cat == "Atmo" || q.cat == "Pad" || q.name == "Riser" || q.name == "Falling Comb";
        std::vector<int> n = bass ? std::vector<int> { 36 } : drum ? std::vector<int> { 60 } : lead && mono ? std::vector<int> { 72 } : lead ? std::vector<int> { 60, 67, 72 } : std::vector<int> { 48, 55, 60, 64 };
        if (! dump) e->p[pMaster] -= 40;
        e->prepare (48000); const int on = 48000 * (slow ? 8 : 3), all = on + 48000 * 12; std::vector<float> L ((size_t) all), R (L);
        const auto t0 = std::chrono::steady_clock::now(); for (int k : n) e->noteOn (k, 100 / 127.0f); e->render (L.data(), R.data(), on); const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (on / 48000.0) * 100;
        for (int k : n) e->noteOff (k); e->render (L.data() + on, R.data() + on, all - on);
        if (dump) { for (int i = 0; i < on + 48000 * 3; ++i) { std::fwrite (&L[(size_t) i], 4, 1, stdout); std::fwrite (&R[(size_t) i], 4, 1, stdout); } continue; }
        // Lautheit nach BS.1770 in Fenstern von 400 ms, das lauteste zaehlt
        double sum = 0, best = 0, peak = 0, dp = 0, pw = 0, tail = 0, bad = 0; std::vector<double> e2 ((size_t) all);
        for (int c = 0; c < 2; ++c)
        {
            Bq a { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 }, b { 1, -2, 1, -1.99004745483398, 0.99007225036621 }; float last = 0;
            for (int i = 0; i < all; ++i) { const double x = 100.0 * (c ? R : L)[(size_t) i]; if (! std::isfinite (x)) bad = 1; const double y = b.run (a.run (x)); e2[(size_t) i] += y * y; peak = std::max (peak, std::abs (x)); if (i < on) { dp += (x - last) * (x - last); pw += x * x; } if (i > all - 48000) tail = std::max (tail, std::abs (x)); last = (float) x; }
        }
        for (int i = 0; i < all; ++i) { sum += e2[(size_t) i]; if (i >= 19200) sum -= e2[(size_t) i - 19200]; best = std::max (best, sum / 19200); }
        std::printf ("%s|%s|%.1f|%.1f|%.0f|%.0f|%.1f%s\n", q.name.c_str(), q.cat.c_str(), -0.691 + 10 * std::log10 (best + 1e-12), 20 * std::log10 (peak + 1e-9), std::sqrt (dp / (pw + 1e-20)) * 48000 / kTwoPi, 20 * std::log10 (tail + 1e-6), cpu, bad > 0 ? "|NAN" : "");
    }
}
