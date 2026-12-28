// Eigene Wavetables und Samples einlesen: Tonhoehe erkennen, Wellen ausschneiden, Samples auf der Tastatur verteilen. Ohne JUCE.
#pragma once
#include "Engine.h"
#include <cctype>
namespace osmia
{
// Periode in Samples ueber die normierte Differenzfunktion, 0 = keine klare Tonhoehe
inline double findPeriod (const std::vector<float>& d, size_t at, double rate, double lo = 30, double hi = 5000)
{
    const size_t maxLag = (size_t) (rate / lo), minLag = std::max ((size_t) 4, (size_t) (rate / hi)), W = std::max ((size_t) 1024, maxLag); if (at + W + maxLag + 2 >= d.size()) return 0;
    std::vector<double> n (maxLag + 2); double e0 = 0; for (size_t i = 0; i < W; ++i) e0 += d[at + i] * d[at + i]; if (e0 < 1e-5 * (double) W) return 0; double e1 = e0, best = 0;
    for (size_t t = 0; t < n.size(); ++t) { double a = 0; for (size_t i = 0; i < W; ++i) a += d[at + i] * d[at + i + t]; n[t] = 2 * a / (e0 + e1 + 1e-12); e1 += d[at + W + t] * d[at + W + t] - d[at + t] * d[at + t]; }
    size_t s = minLag; while (s < maxLag && n[s] > 0) ++s; for (size_t t = s; t < maxLag; ++t) best = std::max (best, n[t]); if (best < 0.6) return 0;
    for (size_t t = std::max (s, (size_t) 1); t < maxLag; ++t) if (n[t] > 0.92 * best && n[t] >= n[t - 1] && n[t] >= n[t + 1]) { const double q = n[t - 1] - 2 * n[t] + n[t + 1]; return (double) t + (q < 0 ? 0.5 * (n[t - 1] - n[t + 1]) / q : 0); }
    return 0;
}
inline double findPitch (const Sample& s)              // MIDI-Note oder -1; Mittelwert (Median) aus mehreren Stellen
{
    std::vector<double> v; for (int i = 1; i <= 9; ++i) if (const double p = findPeriod (s.data, (size_t) ((double) s.data.size() * i / 14), s.rate); p > 0) v.push_back (69 + 12 * std::log2 (s.rate / p / 440));
    if (v.size() < 2) return -1; std::sort (v.begin(), v.end()); return v[v.size() / 2];
}
// Notenname im Dateinamen ("Piano_C#3_v2"), c3 = 60. -1 = keiner
inline int noteFromName (const std::string& n)
{
    int found = -1;
    for (size_t i = 0; i < n.size(); ++i)
    {
        if (i && std::isalnum ((unsigned char) n[i - 1])) continue; const char c = (char) std::toupper ((unsigned char) n[i]); if (c < 'A' || c > 'G') continue;
        static const int st[7] = { 9, 11, 0, 2, 4, 5, 7 }; int v = st[c - 'A']; size_t k = i + 1; if (k < n.size() && (n[k] == '#' || n[k] == 's')) { ++v; ++k; } else if (k < n.size() && n[k] == 'b') { --v; ++k; }
        const bool neg = k + 1 < n.size() && n[k] == '-' && std::isdigit ((unsigned char) n[k + 1]); if (neg) ++k; if (k >= n.size() || ! std::isdigit ((unsigned char) n[k])) continue; const int oct = n[k] - '0'; if (++k < n.size() && std::isalnum ((unsigned char) n[k])) continue;
        const int m = v + 12 * ((neg ? -oct : oct) + 2); if (m >= 0 && m <= 127) found = m;
    }
    return found;
}
// Grundton: Name vor Dateiangabe vor Messung. Die Oktave im Namen richtet sich nach der gemessenen, weil Hersteller C3 verschieden zaehlen.
inline int guessRoot (const Sample& s, int meta)
{
    const double p = findPitch (s); int n = noteFromName (s.name); if (n >= 0) { if (p > 0) while (n + 6 < p && n + 12 <= 127) n += 12; if (p > 0) while (n - 6 > p && n >= 12) n -= 12; return n; }
    return meta >= 0 ? meta : p > 0 ? std::clamp ((int) std::lround (p), 0, 127) : 60;
}
// Tastatur auf die Grundtoene verteilen, Grenze jeweils in der Mitte. Gleiche Grundtoene teilen sich den Bereich.
inline void spreadZones (std::vector<Zone>& z)
{
    std::stable_sort (z.begin(), z.end(), [] (auto& a, auto& b) { return a.root < b.root; });
    for (size_t i = 0; i < z.size();)
    {
        size_t e = i; while (e < z.size() && z[e].root == z[i].root) ++e; const int lo = i ? (z[i - 1].root + z[i].root) / 2 + 1 : 0, hi = e < z.size() ? (z[i].root + z[e].root) / 2 : 127;
        for (; i < e; ++i) { z[i].lo = lo; z[i].hi = hi; }
    }
}
inline void resample (const std::vector<float>& d, double at, double len, float* out)       // einen Zyklus auf 2048 Werte bringen
{
    const auto n = (long) d.size(); const double st = len / Tables::size; const int over = std::max (1, (int) std::ceil (st));
    for (int i = 0; i < Tables::size; ++i) { double v = 0; for (int k = 0; k < over; ++k) { const double x = at + (i + (double) k / over) * st; const long a = (long) std::floor (x); auto w = [&] (long q) { q = std::clamp (q, 0l, n - 1); return (double) d[(size_t) q]; }; v += w (a) + (x - (double) a) * (w (a + 1) - w (a)); } out[i] = (float) (v / over); }
}
constexpr size_t kMaxWaves = 128;
// Fertige Wellen hintereinander. cycle 0: selbst erkennen. Eine einzelne Welle wird wie am Geraet ueber acht Stufen zum Sinus geblendet. Leer = keine Wavetable.
inline std::vector<float> cutCycles (const std::vector<float>& d, size_t cycle)
{
    constexpr size_t N = Tables::size; const size_t n = d.size(); if (n < 16) return {};
    if (cycle < 16 || n < cycle) { cycle = 0; if (n <= N) cycle = n; else if (n / N <= 256) for (size_t c : { N, (size_t) 1024, (size_t) 512, (size_t) 256 }) if (n % c == 0 && n / c <= 256) { cycle = c; break; } if (! cycle) return {}; }
    const size_t have = n / cycle; std::vector<float> o;
    if (have == 1)
    {
        std::vector<float> w (N); std::vector<float> e (d.begin(), d.begin() + (long) cycle); e.push_back (e[0]); resample (e, 0, (double) cycle, w.data()); std::vector<Tables::C> a (N); float mean = 0, pk = 1e-6f; for (auto x : w) mean += x / N; for (auto& x : w) { x -= mean; pk = std::max (pk, std::abs (x)); } for (size_t i = 0; i < N; ++i) a[i] = w[i]; Tables::fft (a, false);
        const float ph = std::abs (a[1]) > 1e-3f ? std::arg (a[1]) : -0.5f * kPi; o.resize (8 * N); for (size_t f = 0; f < 8; ++f) for (size_t i = 0; i < N; ++i) { const float t = (float) f / 7; o[f * N + i] = (1 - t) * w[i] / pk + t * std::cos (kTwoPi * (float) i / N + ph); }
        return o;
    }
    const size_t out = std::min (have, kMaxWaves); o.resize (out * N); std::vector<float> e (cycle + 1);
    for (size_t f = 0; f < out; ++f) { const size_t q = have <= kMaxWaves ? f : f * (have - 1) / (out - 1); std::copy_n (d.begin() + (long) (q * cycle), cycle, e.begin()); e[cycle] = e[0]; resample (e, 0, (double) cycle, &o[f * N]); }
    return o;
}
// Beliebige Aufnahme: an 64 Stellen die Obertoene der Grundschwingung messen und daraus je eine Welle bauen
inline std::vector<float> analyse (const Sample& s, int waves = 64)
{
    constexpr size_t N = Tables::size; const auto& d = s.data; if (d.size() < 4096) return {}; float pk = 0; for (auto x : d) pk = std::max (pk, std::abs (x)); if (pk < 1e-4f) return {};
    size_t a = 0, e = d.size() - 1; while (std::abs (d[a]) < 0.02f * pk) ++a; while (std::abs (d[e]) < 0.02f * pk) --e; if (e < a + 2048) return {};
    const double mid = findPitch (s); double last = mid > 0 ? s.rate / (440 * std::exp2 ((mid - 69) / 12)) : s.rate / 130.8; std::vector<float> o ((size_t) waves * N);
    for (int f = 0; f < waves; ++f)
    {
        const double pos = (double) a + (double) (e - a) * f / waves; if (const double p = findPeriod (d, (size_t) pos, s.rate); p > 0 && (mid <= 0 || std::abs (std::log2 (p / last)) < 0.45)) last = p;
        const double T = last; const int len = (int) (4 * T); const long from = std::clamp ((long) pos, 0l, std::max (0l, (long) d.size() - len - 1)); std::vector<Tables::C> b (N); const int top = std::min (600, (int) (T / 2) - 1); double turn = 0;
        for (int k = 1; k <= top; ++k)
        {
            std::complex<double> w (1, 0), sum (0, 0); const auto st = std::polar (1.0, -2 * 3.14159265358979 * k / T);
            for (int i = 0; i < len && from + i < (long) d.size(); ++i) { const double h = 0.5 - 0.5 * std::cos (2 * 3.14159265358979 * i / len); sum += w * (h * d[(size_t) (from + i)]); w *= st; }
            sum *= 2.0 / len; if (k == 1) turn = std::arg (sum) + 1.5707963; sum *= std::polar (1.0, -turn * k); b[(size_t) k] = Tables::C ((float) sum.real(), (float) sum.imag()); b[N - (size_t) k] = std::conj (b[(size_t) k]);      // Grundwelle startet immer im Nulldurchgang
        }
        Tables::fft (b, true); for (size_t i = 0; i < N; ++i) o[(size_t) f * N + i] = b[i].real();
    }
    // Pegelunterschiede mildern, sonst verschwindet das Ausklingen
    float loud = 0; std::vector<float> q ((size_t) waves); for (size_t f = 0; f < q.size(); ++f) { for (size_t i = 0; i < N; ++i) q[f] = std::max (q[f], std::abs (o[f * N + i])); loud = std::max (loud, q[f]); }
    for (size_t f = 0; f < q.size(); ++f) if (q[f] > 1e-6f) { const float g = std::pow (loud / q[f], 0.8f); for (size_t i = 0; i < N; ++i) o[f * N + i] *= g; }
    return o;
}
} // namespace osmia
