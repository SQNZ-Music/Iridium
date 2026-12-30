// Fuenf Effektplaetze, frei belegbar, jeder Typ einmal. Wird am Ende von Engine.h eingebunden.
#pragma once
namespace osmia
{
constexpr float kDrIn = 1.44f;     // Pegel vor der Drive-Kurve, gemessen: 3 dB unter dem Digital Former
struct Rail       // Verzoegerungsleitung mit weichem Lesen
{
    std::vector<float> b; size_t w = 0;
    void size (double n) { b.assign ((size_t) n + 64, 0); w = 0; }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); }
    void push (float x) { if (++w >= b.size()) w = 0; b[w] = x; }
    float tap (float d) const      // d = Abstand zum zuletzt geschriebenen Wert
    {
        float x = (float) w - d; if (x < 0) x += (float) b.size(); const auto i = std::min ((size_t) x, b.size() - 1); const float fr = x - (float) i; const size_t j = i + 1 < b.size() ? i + 1 : 0;
        return b[i] + fr * (b[j] - b[i]);
    }
};
struct Biq
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] {};
    float run (int c, float x) { auto* s = z[c]; const float y = b0 * x + s[0]; s[0] = b1 * x - a1 * y + s[1]; s[1] = b2 * x - a2 * y; return y; }
    void set (int kind, float hz, float dB, float q, float sr)      // 0 Tiefen, 1 Glocke, 2 Hoehen
    {
        const float A = std::pow (10.0f, dB / 40), w = kTwoPi * std::min (hz, 0.45f * sr) / sr, c = std::cos (w), al = std::sin (w) / (2 * q), k = 2 * std::sqrt (A) * al; float a0;
        if (kind == 1) { a0 = 1 + al / A; b0 = 1 + al * A; b1 = a1 = -2 * c; b2 = 1 - al * A; a2 = 1 - al / A; }
        else { const float s = kind ? 1.0f : -1.0f; a0 = (A + 1) - s * (A - 1) * c + k; b0 = A * ((A + 1) + s * (A - 1) * c + k); b1 = -s * 2 * A * ((A - 1) + s * (A + 1) * c); b2 = A * ((A + 1) + s * (A - 1) * c - k); a1 = s * 2 * ((A - 1) - s * (A + 1) * c); a2 = (A + 1) - s * (A - 1) * c - k; }
        for (auto* x : { &b0, &b1, &b2, &a1, &a2 }) *x /= a0;
    }
};

struct Effects
{
    float sr = 48000; Rail cho[2], fla[2], del[2], pre[2]; std::vector<float> rv[8]; size_t ri[8] {}; float rl[8] {}, rb[8] {}, dt[2] { 0.3f, 0.3f }, cph = 0, fph = 0, pph = 0, tph = 0, rph = 0;
    float cf[2] {}, ff[2] {}, fd = 0.003f, fsw = 0, pz[2][16] {}, py[2] {}, pc[2][16] {}, pq[2] {}, tg[2] { 1, 1 }, dlo[2] {}, dhi[2] {}, env = 0, peak = 0, gain = 1, red = 0, dc[2][2] {}, tone[2] {}, hp[2] {}; Biq eq[4]; bool was[kFxTypes] {};

    void prepare (float rate)
    {
        sr = rate; for (int c = 0; c < 2; ++c) { cho[c].size (0.15 * sr); fla[c].size (0.08 * sr); del[c].size (8.1 * sr); pre[c].size (0.55 * sr); }
        static const float ms[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.3f }; for (int i = 0; i < 8; ++i) { rv[i].assign ((size_t) (ms[i] * 0.001 * sr), 0); ri[i] = 0; rl[i] = rb[i] = 0; }
        for (auto& x : was) x = false; for (auto& q : eq) q = Biq(); env = peak = 0; gain = 1;
    }
    void reset (int t)      // beim Einschalten keine alten Echos
    {
        for (int c = 0; c < 2; ++c) { if (t == fxChorus) { cho[c].clear(); cf[c] = 0; } if (t == fxFlanger) { fla[c].clear(); ff[c] = 0; } if (t == fxDelay) { del[c].clear(); dlo[c] = dhi[c] = 0; } if (t == fxReverb) { pre[c].clear(); hp[c] = 0; } if (t == fxPhaser) { std::fill (pz[c], pz[c] + 16, 0.0f); py[c] = pq[c] = 0; std::fill (pc[c], pc[c] + 16, 0.0f); } if (t == fxDrive) dc[c][0] = tone[c] = 0; if (t == fxTrem) tg[c] = 1; }
        if (t == fxComp) env = peak = 0;
        if (t == fxReverb) for (int i = 0; i < 8; ++i) { std::fill (rv[i].begin(), rv[i].end(), 0.0f); rl[i] = rb[i] = 0; } if (t == fxEq) for (auto& q : eq) for (auto& c : q.z) c[0] = c[1] = 0;
    }
    static float wave (int s, float q) { q -= std::floor (q); return s == 0 ? std::sin (kTwoPi * q) : s == 1 ? 1 - 4 * std::abs (q - std::floor (q + 0.5f)) : q < 0.5f ? 1.0f : -1.0f; }
    static float turn (float& ph, float hz, float sr) { ph += hz / sr; if (ph >= 1) ph -= std::floor (ph); return ph; }

    // Mittenfrequenz des Phasers, lfo -1..1
    static float phaserHz (const float* p, float lfo)
    {
        const float x = p[pPhFreq], d = p[pPhDepth], up = 0.5f + 0.5f * lfo; const int md = (int) p[pPhModel];
        return md == 0 ? std::clamp (80 * std::exp2 (7 * x + 2.5f * d * lfo), 20.0f, 21600.0f) : md == 1 ? 470 * std::exp2 (9 * (x - 0.5f) + 10.8f * d * up) : 56 * std::exp2 (9 * (x - 0.25f) + 5.4f * d * up);
    }
    // level = Faktor vom internen Pegel zum Ausgang, nur fuer den Kompressor
    void run (float* L, float* R, const float* p, float bpm, float level)
    {
        int slot[5]; bool used[kFxTypes] {}; for (int i = 0; i < 5; ++i) { const int t = (int) p[pFx1 + i]; slot[i] = t > 0 && ! used[t] ? t : 0; used[t] = true; }
        for (int t = 1; t < kFxTypes; ++t) { if (used[t] && ! was[t]) reset (t); was[t] = used[t]; }
        // Weichen: Plaetze vor der Teilung, danach je Strang die Anzahl
        static const int W[7][4] = { { 5, 0, 0, 0 }, { 0, 2, 3, 0 }, { 0, 1, 4, 0 }, { 0, 1, 2, 2 }, { 0, 1, 1, 3 }, { 1, 2, 2, 0 }, { 3, 1, 1, 0 } }; const auto* w = W[(int) p[pFxRoute]]; int at = 0;
        for (; at < w[0]; ++at) one (slot[at], L, R, p, bpm, level);
        if (w[1])
        {
            float sl[kBlock] = {}, sr_[kBlock] = {}; const int n = w[3] ? 3 : 2;
            for (int k = 0; k < n; ++k) { float a[kBlock], b[kBlock]; std::copy_n (L, kBlock, a); std::copy_n (R, kBlock, b); for (int j = 0; j < w[k + 1]; ++j) one (slot[at++], a, b, p, bpm, level); const float g = p[pLane1 + k] / (float) n; for (int i = 0; i < kBlock; ++i) { sl[i] += a[i] * g; sr_[i] += b[i] * g; } }
            std::copy_n (sl, kBlock, L); std::copy_n (sr_, kBlock, R);
        }
    }
    void one (int type, float* L, float* R, const float* p, float bpm, float level)
    {
        float* io[2] = { L, R };
        switch (type)
        {
            case fxChorus:
            {
                const float ch = p[pChorus]; const int pairs = 1 + (int) p[pChoStages]; const float x3 = p[pChoDepth], dep = 0.021f * x3 * x3 * x3, base = std::max (p[pChoDelay] * 0.001f, 0.9f * dep), fb = p[pChoFb], g = std::sin (0.5f * kPi * ch) / std::sqrt ((float) pairs), n = std::cos (0.5f * kPi * ch);
                for (int i = 0; i < kBlock; ++i)
                {
                    turn (cph, p[pChoRate], sr); for (int c = 0; c < 2; ++c) cho[c].push (io[c][i] + fb * cf[c]); if (ch <= 0.001f) { cf[0] = cf[1] = 0; continue; }
                    for (int c = 0; c < 2; ++c) { float w = 0; for (int k = 0; k < pairs; ++k) w += cho[c].tap (std::max (1.0f, (base + 0.001f * (float) c + 0.0023f * (float) k + dep * std::sin (kTwoPi * (cph + 0.25f * (float) c + (float) k / (float) pairs * 0.5f))) * sr)); cf[c] = w / (float) pairs; io[c][i] = io[c][i] * n + g * w; }
                }
                break;
            }
            case fxFlanger:
                for (int i = 0; i < kBlock; ++i)
                {
                    turn (fph, p[pFlRate], sr); fsw += (flangerSweep (p[pFlDepth]) * 0.001f - fsw) * 0.0005f; fd += (p[pFlDelay] * 0.001f - fd) * 0.0005f; const float a = 0.5f * kPi * p[pFlMix], dry = std::cos (a), wet = std::sin (a);
                    for (int c = 0; c < 2; ++c) { fla[c].push (io[c][i] + p[pFlFb] * ff[c]); const float w = fla[c].tap (std::max (1.0f, (fd + fsw * (0.5f + 0.5f * wave ((int) p[pFlShape], fph + 0.5f * p[pFlPhase] * (float) c))) * sr)); ff[c] = std::tanh (w * 0.25f) * 4; io[c][i] = io[c][i] * dry + w * wet; }
                }
                break;
            case fxPhaser:
            {
                // Classic: eigene Bauart. Dual und Spread gemessen (Messung 7): Center ist der tiefste Punkt, Depth zieht nur nach oben
                static const int S[5] = { 2, 4, 8, 12, 16 }; const int n = S[(int) p[pPhStages]], md = (int) p[pPhModel]; pph += p[pPhRate] * kBlock / sr; pph -= std::floor (pph); const float a = 0.5f * kPi * p[pPhMix], dry = std::cos (a), wet = std::sin (a);
                for (int c = 0; c < 2; ++c)
                {
                    const float lfo = wave ((int) p[pPhShape], pph + 0.5f * p[pPhPhase] * (float) c); float to[16], t2 = 0; int k0 = n;
                    if (md == 1) { const float th = phaserHz (p, lfo), bw = 1447 * std::exp2 (4 * p[pPhQ] - 2), w = kTwoPi * std::min (std::sqrt (th * th + 0.25f * bw * bw), 0.45f * sr) / sr, al = std::min (4.0f, std::sin (w) * bw / (2 * std::max (1.0f, w * sr / kTwoPi))); to[0] = -2 * std::cos (w) / (1 + al); t2 = (1 - al) / (1 + al); k0 = 1; }
                    else for (int k = 0; k < n; ++k) { const float f = std::clamp (md == 0 ? phaserHz (p, lfo) : phaserHz (p, lfo) * std::exp2 ((c ? -0.31f : 0.31f) * p[pPhQ] * ((float) k - 0.5f * (float) (n - 1))), 5.0f, 0.45f * sr), t = std::tan (kPi * f / sr); to[k] = (t - 1) / (t + 1); }
                    float d[16], d2 = (t2 - pq[c]) / kBlock; for (int k = 0; k < k0; ++k) d[k] = (to[k] - pc[c][k]) / kBlock; const float fb = std::clamp (p[pPhFb], -1.0f, 1.0f) * (md ? 0.97f : 0.95f);
                    for (int i = 0; i < kBlock; ++i)
                    {
                        float y = io[c][i] + fb * py[c];
                        if (md == 1) { pc[c][0] += d[0]; pq[c] += d2; const float b1 = pc[c][0], b2 = pq[c]; for (int k = 0; k < n; k += 2) { const float o = b2 * y + pz[c][k]; pz[c][k] = b1 * (y - o) + pz[c][k + 1]; pz[c][k + 1] = y - b2 * o; y = o; } }
                        else for (int k = 0; k < n; ++k) { pc[c][k] += d[k]; const float o = pc[c][k] * y + pz[c][k]; pz[c][k] = y - pc[c][k] * o; y = o; }
                        py[c] = std::tanh (y * 0.25f) * 4; io[c][i] = io[c][i] * dry + y * wet;
                    }
                }
                break;
            }
            case fxDrive:
            {
                const float m = p[pDrMix], a = p[pDrAmt], k = p[pDrTone] > 0.999f ? 1 : 1 - std::exp (-kTwoPi * 500 * std::exp2 (5.3f * p[pDrTone]) / sr), gn = std::pow (10.0f, p[pDrGain] / 20), h = 1 - std::exp (-kTwoPi * 12 / sr);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < kBlock; ++i) { const float x = io[c][i]; float y = driveCurve ((int) p[pDrType], a, x * kDrIn) * (gn / kDrIn); dc[c][0] += h * (y - dc[c][0]); y -= dc[c][0]; tone[c] += k * (y - tone[c]); io[c][i] = x * (1 - m) + tone[c] * m; }      // Gleichanteil weg, Hoehen daempfen
                break;
            }
            case fxDelay:
            {
                const bool sync = p[pDlySync] > 0.5f, link = p[pDlyLink] > 0.5f; const float mx = 8.0f, tl = std::min (mx, sync ? divBeats ((int) p[pDlyDivL]) * 60 / bpm : p[pDlyTime]), tr = link ? tl : std::min (mx, sync ? divBeats ((int) p[pDlyDivR]) * 60 / bpm : p[pDlyTimeR]);
                const float dm = std::sin (0.5f * kPi * p[pDlyMix]), dd = std::cos (0.5f * kPi * p[pDlyMix]), fb = p[pDlyFb], pp = p[pDlyPing], kl = p[pDlyLow] > 0.001f ? 1 - std::exp (-kTwoPi * delayLow (p[pDlyLow]) / sr) : 0, kh = p[pDlyHigh] > 0.001f ? 1 - std::exp (-kTwoPi * cutKnob (p[pDlyHigh]) / sr) : 1;
                for (int i = 0; i < kBlock; ++i)
                {
                    float o[2]; for (int c = 0; c < 2; ++c) { dt[c] += ((c ? tr : tl) - dt[c]) * 0.0003f; o[c] = del[c].tap (std::max (0.0f, dt[c] * sr - 1)); dhi[c] += kh * (o[c] - dhi[c]); dlo[c] += kl * (dhi[c] - dlo[c]); o[c] = dhi[c] - dlo[c]; }
                    const float l = L[i], r = R[i]; del[0].push ((1 - pp) * l + pp * 0.5f * (l + r) + fb * ((1 - pp) * o[0] + pp * o[1])); del[1].push ((1 - pp) * r + fb * ((1 - pp) * o[1] + pp * o[0])); L[i] = l * dd + o[0] * dm; R[i] = r * dd + o[1] * dm;
                }
                break;
            }
            case fxReverb:      // 8 rueckgekoppelte Leitungen mit Householder-Matrix
            {
                // Nachhallzeit und Color gemessen: Color 0 klingt in allen Lagen gleich lang, links verkuerzt es die Hoehen, rechts die Tiefen
                const float rm = reverbLevel (p[pRevSize]) * p[pRevMix] * p[pRevMix], keep = std::clamp ((1 - p[pRevMix]) * 50, 0.0f, 1.0f), t60 = reverbTime (p[pRevSize]), col = p[pRevColor], lo = std::max (0.0f, col), hi = std::max (0.0f, -col), damp = 1 - std::exp (-kTwoPi * 1500 * std::exp2 (5.5f * (1 - hi)) / sr), kl = 1 - std::exp (-kTwoPi * 90 * std::exp2 (3.4f * lo) / sr), md = p[pRevDepth] * 0.0012f * sr, pd = p[pRevPre] * sr;
                float gm[8], gh[8], gl[8]; for (int j = 0; j < 8; ++j) { const float len = 3 * (float) rv[j].size() / sr; gm[j] = std::pow (10.0f, -len / t60); gh[j] = std::pow (10.0f, -len * 1.05f * hi * hi); gl[j] = 1 - std::pow (10.0f, -len * 1.5f * std::min (1.0f, 1.3f * lo)); }
                for (int i = 0; i < kBlock; ++i)
                {
                    float l = L[i], r = R[i], in[2] = { l, r }; for (int c = 0; c < 2; ++c) { pre[c].push (in[c]); if (pd > 0.5f) in[c] = pre[c].tap (pd); }
                    if (md > 0.01f) turn (rph, p[pRevRate], sr); float o[8], q[8], sum = 0;
                    for (int j = 0; j < 8; ++j)
                    {
                        float x = rv[j][ri[j]]; if (md > 0.01f) { const float d = md * (1 + std::sin (kTwoPi * (rph + (float) j * 0.131f))); size_t a = ri[j] + (size_t) d; if (a >= rv[j].size()) a -= rv[j].size(); const size_t b = a + 1 < rv[j].size() ? a + 1 : 0; const float f = d - std::floor (d); x = rv[j][a] + f * (rv[j][b] - rv[j][a]); }
                        rl[j] += (x - rl[j]) * damp; x = rl[j] + (x - rl[j]) * gh[j]; rb[j] += (x - rb[j]) * kl; o[j] = x - rb[j] * gl[j]; q[j] = o[j] * gm[j]; sum += q[j];
                    }
                    for (int j = 0; j < 8; ++j) { rv[j][ri[j]] = in[(j & 1) ? 1 : 0] * 0.35f + q[j] - sum * 0.25f; if (++ri[j] >= rv[j].size()) ri[j] = 0; }
                    float w[2] = { o[0] + o[2] - o[4] + o[6], o[1] - o[3] + o[5] + o[7] };
                    L[i] = l * keep + rm * w[0]; R[i] = r * keep + rm * w[1];
                }
                break;
            }
            case fxEq:
                for (int b = 0; b < 4; ++b)
                {
                    const float* q = p + pEqLoF + (b == 0 ? 0 : b == 1 ? 2 : b == 2 ? 5 : 8); if (std::abs (q[1]) < 0.05f) { for (auto& c : eq[b].z) c[0] = c[1] = 0; continue; }
                    eq[b].set (b == 0 ? 0 : b == 3 ? 2 : 1, q[0], q[1], b == 1 || b == 2 ? q[2] : 0.707f, sr); for (int c = 0; c < 2; ++c) for (int i = 0; i < kBlock; ++i) io[c][i] = eq[b].run (c, io[c][i]);
                }
                break;
            case fxComp:
            {
                const float th = p[pCoThr], ra = 1 - 1 / p[pCoRatio], ka = 1 - std::exp (-1 / (p[pCoAtt] * 0.001f * sr)), kr = 1 - std::exp (-1 / (p[pCoRel] * 0.001f * sr)), kp = std::exp (-1 / (0.025f * sr)), mk = std::pow (10.0f, (p[pCoOut] + p[pCoIn] + (p[pCoAuto] > 0.5f ? -th * ra : 0)) / 20), in = level * std::pow (10.0f, (p[pCoIn] + kCompRef) / 20);
                for (int i = 0; i < kBlock; ++i) { const float a = std::max (std::abs (L[i]), std::abs (R[i])) * in; peak = std::max (a, peak * kp); env += (peak > env ? ka : kr) * (peak - env); const float over = 20 * std::log10 (env + 1e-6f) - th, g = over > 0 ? -over * ra : 0; red = g; const float m = std::pow (10.0f, g / 20) * mk; L[i] *= m; R[i] *= m; }
                break;
            }
            case fxTrem:
            {
                const float hz = p[pTrSync] > 0.5f ? bpm / 60 / divBeats ((int) p[pTrDiv]) : p[pTrRate], k = 1 - std::exp (-1 / ((0.0008f + 0.03f * p[pTrSmooth]) * sr));
                for (int i = 0; i < kBlock; ++i) { turn (tph, hz, sr); for (int c = 0; c < 2; ++c) { const float t = 1 - p[pTrDepth] * (0.5f - 0.5f * wave ((int) p[pTrShape], tph + 0.5f * p[pTrPhase] * (float) c)); tg[c] += k * (t * t - tg[c]); io[c][i] *= tg[c]; } }
                break;
            }
            default: break;
        }
    }
};

// Arpeggiator: verteilt gehaltene Tasten auf Schritte. Zeitmass sind Viertelnoten, beim laufenden Host dessen Position.
struct Arp
{
    struct Key { int n; float v; }; std::vector<Key> keys; struct Off { int n; double t; }; std::vector<Off> offs; std::vector<Key> sorted; Key out {}; bool phys[128] {}, direct[128] {}; double beat = 0; long last = -1, index = 0, count = 0; Rng rng; int shown = -1;
    Arp() { keys.reserve (128); sorted.reserve (128); offs.reserve (256); }
    void clear() { keys.clear(); offs.clear(); std::fill (phys, phys + 128, false); std::fill (direct, direct + 128, false); index = 0; count = 0; last = -1; shown = -1; }
    static constexpr int kPat = 16;
    static const char* const* rhythms() { static const char* const r[kPat] = { "9", "95", "9445", "9.", "99.", "9.55", "9.9.99.9", "9..9..9.", "9..9..9...9.9...", "95.7", "9.7.99.5", "955955955955", ".9", "9999...9", "9.59.59.", "93639363" }; return r; }
    static int length (const float* p) { const int k = (int) p[pArpPat]; return k < kPat ? (int) std::strlen (rhythms()[k]) : (int) p[pArpSteps]; }
    static float accent (const float* p, int i) { const int k = (int) p[pArpPat]; if (k >= kPat) return p[pArpS1 + i % 16]; const char c = rhythms()[k][i]; return c == '.' ? 0 : (float) (c - '0') / 9; }
    // Anfang des Schritts n in Vierteln. Swing verschiebt jeden zweiten: 0,5 = gerade
    static double onset (long n, double len, double sw) { return (double) (n - (n & 1)) * len + ((n & 1) ? 2 * std::clamp (sw, 0.05, 0.95) * len : 0); }
    static long stepAt (double b, double len, double sw) { const long q = 2 * (long) std::floor (b / (2 * len)); return b + 1e-9 >= onset (q + 1, len, sw) ? q + 1 : q; }
    Key* pick (std::vector<Key>& s, const float* p)      // sortierte Liste, Reihenfolge und Oktaven
    {
        const int n = (int) s.size(), all = n * (int) p[pArpOct]; if (all == 0) return nullptr; const int al = (int) p[pArpAlgo]; int i = 0; auto fold = [&] (int per, bool twice) { int k = (int) (index % per); return k < all ? k : twice ? 2 * all - 1 - k : 2 * all - 2 - k; };
        switch (al) { case 0: i = (int) (index % all); break; case 1: i = all - 1 - (int) (index % all); break; case 2: i = fold (std::max (1, 2 * all - 2), false); break; case 3: i = fold (2 * all, true); break; case 4: i = all - 1 - fold (std::max (1, 2 * all - 2), false); break; case 5: i = all - 1 - fold (2 * all, true); break; default: i = std::min (all - 1, (int) (rng.uni() * (float) all)); }
        out = s[(size_t) (i % n)]; out.n += 12 * (i / n); return &out;
    }
};
} // namespace osmia
