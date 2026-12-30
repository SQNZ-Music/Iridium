#pragma once
// Kernel-Oszillator: sechs frei verschaltbare Kernels je Oszillator. Wird von Engine.h eingebunden (braucht Tables, Rng, Names).
// Gemessen am Geraet (Messung 4): Phase FM hat den Hub 4 pi * Pegel, True FM 88,2 kHz * Pegel, Ring und AM sind Produkte ohne Zusatzfaktor.
// Level Scale: Linear, Quad = vierte Potenz, dB = 72 dB Umfang. Zeiten: 10 s * x^2, Attack gekruemmt, der Rest linear.
namespace osmia
{
constexpr int kKern = 6, kMacDest = 6;
enum KP { kOn, kType, kLev, kScale, kVelo, kPitch, kRat, kDet, kOffs, kSemi, kHz, kPhase, kWt, kWtPos, kSrc1, kSrc2, kSrc3, kMod, kFb, kAtt, kDec, kLev1, kDec2, kSus, kRel, kOut, kPan, kLoBias, kLoSplit, kHiBias, kHiSplit, kKP };
enum KT { ktSine, ktTable, ktSawUp, ktSawDown, ktTriangle, ktSquare, ktReso, ktWhite, ktPink };
enum KM { kmPhase, kmTrue, kmRing, kmAm, kmWt };
enum KR { krRatio, krSub, krRatioOffs, krSemi, krFixed, krLfo };
enum KD { kdLevel, kdSustain, kdPitch, kdOffset, kdFeedback, kdWtPos, kdPan, kdAttack, kdDecay, kdRelease, kdRatio, kKD };
constexpr int kMac0 = kKern * kKP, kTpl = kMac0 + kMacros * kMacDest * 2, kPatch = kTpl + 1;
using KPatch = std::array<float, kPatch>;
inline int kern (int k, int p) { return k * kKP + p; }
inline int kmac (int m, int d, int amt) { return kMac0 + (m * kMacDest + d) * 2 + amt; }

struct KDef { std::string id, name; float lo, hi, def, step; Names choices; };
inline const std::vector<KDef>& kdefs()            // eine Zeile je Wert eines Kernel-Oszillators, Reihenfolge wie die Indizes oben
{
    static const std::vector<KDef> all = []
    {
        std::vector<KDef> d; auto S = [] (int i) { return std::to_string (i); };
        for (int k = 1; k <= kKern; ++k)
        {
            const auto i = "k" + S (k) + "_"; auto f = [&] (const char* id, const char* n, float lo, float hi, float def, float st = 0) { d.push_back ({ i + id, n, lo, hi, def, st, {} }); };
            auto c = [&] (const char* id, const char* n, Names ch, int def) { d.push_back ({ i + id, n, 0, (float) ch.size() - 1, (float) def, 1, ch }); };
            Names src { "-" }; for (int j = 1; j <= kKern; ++j) src.push_back ("K" + S (j));
            c ("on", "Aktiv", { "Aus", "An" }, 0); c ("type", "Typ", { "Sine", "Wavetable", "Saw up", "Saw down", "Triangle", "Square", "Reso", "White Noise", "Pink Noise" }, 0);
            f ("lev", "Level", 0, 1, 0.5f); c ("scale", "Level Scale", { "Linear", "Quad", "dB" }, 0); f ("velo", "Velocity", 0, 1, 0);
            c ("pitch", "Pitch Mode", { "Ratio", "Sub-Ratio", "Ratio + Offset", "Semitones", "Fixed", "LFO" }, 0); f ("rat", "Ratio", 0.5f, 32, 1, 0.5f); f ("det", "Detune", -50, 50, 0); f ("offs", "Offset", -50, 50, 0); f ("semi", "Semitones", -48, 48, 0, 1); f ("hz", "Frequenz", 0, 10000, 1000); f ("phase", "Phase", 0, 361, 0, 1);
            c ("wt", "Wavetable", tableNames(), 0); f ("pos", "WT Pos", 0, 1, 0);
            c ("src1", "Quelle 1", src, 0); c ("src2", "Quelle 2", src, 0); c ("src3", "Quelle 3", src, 0); c ("mod", "Mod Type", { "Phase FM", "True FM", "Ring", "AM", "WT Pos" }, 0); f ("fb", "Feedback", 0, 1, 0);
            f ("a", "Attack", 0, 1, 0); f ("d", "Decay", 0, 1, 0.1f); f ("l1", "Level 1", 0, 1, 1); f ("d2", "Decay 2", 0, 1, 0.1f); f ("s", "Sustain", 0, 1, 1); f ("r", "Release", 0, 1, 0.5f);
            c ("out", "Ausgang", { "Aus", "An" }, 0); f ("pan", "Pan", -1, 1, 0); f ("lb", "Low Bias", -1, 1, 0); f ("ls", "Low Split", 0, 127, 48, 1); f ("hb", "High Bias", -1, 1, 0); f ("hs", "High Split", 0, 127, 72, 1);
        }
        static const char* dn[kKD] = { "Level", "Sustain", "Pitch", "Offset", "Feedback", "WT Pos", "Pan", "Attack", "Decay", "Release", "Ratio" };
        Names dst { "-" }; for (int k = 1; k <= kKern; ++k) for (auto* n : dn) dst.push_back ("K" + S (k) + " " + n);
        for (int m = 0; m < kMacros; ++m) for (int j = 1; j <= kMacDest; ++j) { const auto i = "mac" + S (m) + "_" + S (j); d.push_back ({ i + "d", "Ziel " + S (j), 0, (float) dst.size() - 1, 0, 1, dst }); d.push_back ({ i + "a", "Menge " + S (j), -1, 1, 1, 0, {} }); }
        d.push_back ({ "tpl", "Vorlage", 0, 63, 1, 1, {} });
        return d;
    }();
    return all;
}
inline int kdest (int kernel, int d) { return 1 + kernel * kKD + d; }      // kernel ab 0

// Vorlagen: Verschaltung, Makroziele, Namen und Grundstellung der fuenf Regler
struct KTemplate { const char* name; std::array<const char*, kMacros> label; std::array<float, kMacros> knob; void (*set) (KPatch&); };
inline KPatch blankPatch() { KPatch p; for (int i = 0; i < kPatch; ++i) p[(size_t) i] = kdefs()[(size_t) i].def; return p; }
inline const std::vector<KTemplate>& ktemplates()
{
    struct T
    {
        static void k (KPatch& p, int n, float rat, float lev, int out, std::initializer_list<int> src = {}, int mod = kmPhase)
        { const int i = n - 1; p[(size_t) kern (i, kOn)] = 1; p[(size_t) kern (i, kRat)] = rat; p[(size_t) kern (i, kLev)] = lev; p[(size_t) kern (i, kOut)] = (float) out; p[(size_t) kern (i, kMod)] = (float) mod; int j = 0; for (int s : src) p[(size_t) kern (i, kSrc1 + j++)] = (float) s; }
        static void e (KPatch& p, int n, float a, float d, float s, float r = 0.3f) { const int i = n - 1; p[(size_t) kern (i, kAtt)] = a; p[(size_t) kern (i, kDec)] = d; p[(size_t) kern (i, kLev1)] = s; p[(size_t) kern (i, kDec2)] = 0.1f; p[(size_t) kern (i, kSus)] = s; p[(size_t) kern (i, kRel)] = r; }
        static void m (KPatch& p, int mac, int slot, int n, int d, float amt = 1) { p[(size_t) kmac (mac, slot, 0)] = (float) kdest (n - 1, d); p[(size_t) kmac (mac, slot, 1)] = amt; }
    };
    static const std::vector<KTemplate> all
    {
        { "Eigene", { "Makro 1", "Makro 2", "Makro 3", "Makro 4", "Makro 5" }, { 0, 0, 0, 0, 0 }, [] (KPatch& p) { T::k (p, 1, 1, 1, 1); } },
        { "FM Simple", { "Timbre", "Ratio", "Feedback", "Attack", "Decay" }, { 0.15f, 0, 0, 0, 0.35f }, [] (KPatch& p) { T::k (p, 1, 1, 1, 1, { 2 }); T::k (p, 2, 1, 0, 0); T::e (p, 2, 0, 0, 0.3f); T::m (p, 0, 0, 2, kdLevel); T::m (p, 1, 0, 2, kdRatio); T::m (p, 2, 0, 2, kdFeedback, 0.35f); T::m (p, 3, 0, 2, kdAttack, 0.7f); T::m (p, 4, 0, 2, kdDecay); } },
        { "FM Double", { "Timbre", "Ratio", "Feedback", "Depth 2", "Ratio 2" }, { 0.1f, 0, 0, 0, 0 }, [] (KPatch& p) { T::k (p, 1, 1, 1, 1, { 2 }); T::k (p, 2, 1, 0, 0, { 3 }); T::k (p, 3, 1, 0, 0); T::m (p, 0, 0, 2, kdLevel); T::m (p, 1, 0, 2, kdRatio); T::m (p, 2, 0, 2, kdFeedback); T::m (p, 3, 0, 3, kdLevel); T::m (p, 4, 0, 3, kdRatio); } },
        { "FM Stack", { "Timbre", "Ratio", "Edge", "Detune", "Decay" }, { 0.12f, 0, 0.1f, 0.1f, 0.5f }, [] (KPatch& p) { T::k (p, 1, 1, 1, 1, { 2 }); T::k (p, 2, 1, 0, 0, { 3 }); T::k (p, 3, 2, 0, 0, { 4 }); T::k (p, 4, 3, 0.03f, 0); for (int n : { 2, 3 }) { T::e (p, n, 0, 0, 0.25f); T::m (p, 4, n - 2, n, kdDecay); p[(size_t) kern (n - 1, kPitch)] = krRatioOffs; } T::m (p, 0, 0, 2, kdLevel); T::m (p, 1, 0, 2, kdRatio); T::m (p, 1, 1, 3, kdRatio, 0.5f); T::m (p, 2, 0, 3, kdLevel, 0.5f); T::m (p, 3, 0, 2, kdOffset, 0.08f); T::m (p, 3, 1, 3, kdOffset, -0.05f); } },
        { "FM Glocke", { "Timbre", "Beat", "Hardness", "Spread", "Decay" }, { 0.12f, 0.15f, 0.2f, 0.5f, 0.6f }, [] (KPatch& p) { T::k (p, 1, 1, 0.6f, 1, { 2 }); T::k (p, 2, 3.5f, 0, 0); T::k (p, 3, 1, 0.5f, 1, { 4 }); T::k (p, 4, 7, 0, 0); T::k (p, 5, 1, 0.25f, 1, { 6 }); T::k (p, 6, 11, 0, 0); for (int n = 1; n <= 6; ++n) { T::e (p, n, 0, n & 1 ? 0.35f : 0.1f, 0, 0.6f); if (n < 6) T::m (p, 4, n - 1, n, kdDecay, n & 1 ? 0.6f : 0.5f); } p[(size_t) kern (2, kPitch)] = p[(size_t) kern (4, kPitch)] = krRatioOffs; T::m (p, 0, 0, 2, kdLevel); T::m (p, 0, 1, 4, kdLevel, 0.6f); T::m (p, 1, 0, 3, kdOffset, 0.1f); T::m (p, 1, 1, 5, kdOffset, -0.16f); T::m (p, 2, 0, 6, kdLevel, 0.5f); T::m (p, 3, 0, 3, kdPan); T::m (p, 3, 1, 5, kdPan, -1); } },
        { "FM E-Piano", { "Timbre", "Tine", "Body", "Detune", "Decay" }, { 0.08f, 0.35f, 0.3f, 0.2f, 0.6f }, [] (KPatch& p) { T::k (p, 1, 1, 0.7f, 1, { 2 }); T::k (p, 2, 1, 0, 0); T::k (p, 3, 1, 0.5f, 1, { 4 }); T::k (p, 4, 14, 0, 0); T::k (p, 5, 1, 0, 1); for (int n : { 1, 3, 5 }) { T::e (p, n, 0, 0.35f, 0, 0.3f); T::m (p, 4, n / 2, n, kdDecay, 0.6f); p[(size_t) kern (n - 1, kVelo)] = 0.3f; } T::e (p, 2, 0, 0.4f, 0.2f); T::e (p, 4, 0, 0.18f, 0); p[(size_t) kern (1, kVelo)] = p[(size_t) kern (3, kVelo)] = 0.7f; p[(size_t) kern (4, kType)] = ktTriangle; p[(size_t) kern (2, kPitch)] = krRatioOffs; T::m (p, 0, 0, 2, kdLevel); T::m (p, 1, 0, 4, kdLevel, 0.25f); T::m (p, 2, 0, 5, kdLevel); T::m (p, 3, 0, 3, kdOffset, 0.05f); } },
        { "Additiv", { "2 und 3", "4", "6", "8", "Decay" }, { 0.6f, 0.4f, 0.3f, 0.2f, 1 }, [] (KPatch& p) { static const float r[6] = { 1, 2, 3, 4, 6, 8 }; for (int n = 1; n <= 6; ++n) { T::k (p, n, r[n - 1], n == 1 ? 0.6f : 0, 1); T::e (p, n, 0, 0.1f, 0, 0.1f); T::m (p, 4, n - 1, n, kdDecay); } T::m (p, 0, 0, 2, kdLevel, 0.6f); T::m (p, 0, 1, 3, kdLevel, 0.45f); for (int n = 4; n <= 6; ++n) T::m (p, n - 3, 0, n, kdLevel, 0.5f); } },
        { "Ring", { "Depth", "Ratio", "Offset", "Direct", "Decay" }, { 0.8f, 0.1f, 0, 0.2f, 1 }, [] (KPatch& p) { T::k (p, 1, 1, 1, 1, { 2 }, kmRing); T::k (p, 2, 1.5f, 0, 0); T::k (p, 3, 1, 0, 1); T::e (p, 2, 0, 0.1f, 0); p[(size_t) kern (1, kPitch)] = krRatioOffs; T::m (p, 0, 0, 2, kdLevel); T::m (p, 1, 0, 2, kdRatio); T::m (p, 2, 0, 2, kdOffset); T::m (p, 3, 0, 3, kdLevel); T::m (p, 4, 0, 2, kdDecay); } },
        { "AM", { "Depth", "Ratio", "Offset", "Feedback", "Attack" }, { 0.6f, 0.07f, 0, 0, 0 }, [] (KPatch& p) { T::k (p, 1, 1, 0.7f, 1, { 2 }, kmAm); T::k (p, 2, 1, 0, 0); p[(size_t) kern (1, kPitch)] = krRatioOffs; T::m (p, 0, 0, 2, kdLevel); T::m (p, 1, 0, 2, kdRatio); T::m (p, 2, 0, 2, kdOffset); T::m (p, 3, 0, 1, kdFeedback, 0.4f); T::m (p, 4, 0, 2, kdAttack, 0.8f); } },
        { "True FM", { "Depth", "Pitch", "Feedback", "Attack", "Decay" }, { 0.05f, 0, 0, 0, 0.4f }, [] (KPatch& p) { T::k (p, 1, 1, 1, 1, { 2 }, kmTrue); T::k (p, 2, 1, 0, 0); T::e (p, 2, 0, 0, 0.2f); T::m (p, 0, 0, 2, kdLevel, 0.3f); T::m (p, 1, 0, 2, kdPitch); T::m (p, 2, 0, 2, kdFeedback, 0.4f); T::m (p, 3, 0, 2, kdAttack, 0.7f); T::m (p, 4, 0, 2, kdDecay); } },
        { "Wavetable FM", { "FM", "Ratio", "Position", "Pos Mod", "Decay" }, { 0.05f, 0, 0.3f, 0, 0.5f }, [] (KPatch& p) { T::k (p, 1, 1, 0.7f, 1, { 2 }); p[(size_t) kern (0, kType)] = ktTable; T::k (p, 2, 1, 0, 0); T::k (p, 3, 1, 0, 1, { 4 }, kmWt); p[(size_t) kern (2, kType)] = ktTable; p[(size_t) kern (2, kWt)] = 6; p[(size_t) kern (2, kWtPos)] = 0.4f; T::k (p, 4, 0.5f, 0, 0); T::e (p, 2, 0, 0, 0.3f); T::m (p, 0, 0, 2, kdLevel, 0.6f); T::m (p, 1, 0, 2, kdRatio); T::m (p, 2, 0, 1, kdWtPos); T::m (p, 3, 0, 3, kdLevel, 0.6f); T::m (p, 3, 1, 4, kdLevel, 0.4f); T::m (p, 4, 0, 2, kdDecay); } },
        { "Noise Hit", { "Amount", "Colour", "Body", "Ratio", "Decay" }, { 0.2f, 0.2f, 0.1f, 0, 0.3f }, [] (KPatch& p) { T::k (p, 1, 1, 1, 1, { 2, 3 }); T::k (p, 2, 1, 0, 0); p[(size_t) kern (1, kType)] = ktPink; T::k (p, 3, 2, 0, 0); T::k (p, 4, 1, 0, 1); p[(size_t) kern (3, kType)] = ktWhite; T::e (p, 2, 0, 0.05f, 0); T::e (p, 3, 0, 0.1f, 0.1f); T::e (p, 4, 0, 0.05f, 0); T::m (p, 0, 0, 2, kdLevel); T::m (p, 1, 0, 4, kdLevel, 0.6f); T::m (p, 2, 0, 3, kdLevel, 0.6f); T::m (p, 3, 0, 3, kdRatio); T::m (p, 4, 0, 2, kdDecay, 0.7f); T::m (p, 4, 1, 4, kdDecay, 0.5f); T::m (p, 4, 2, 3, kdDecay, 0.7f); } },
    };
    return all;
}
inline KPatch templatePatch (int t) { t = std::clamp (t, 0, (int) ktemplates().size() - 1); auto p = blankPatch(); ktemplates()[(size_t) t].set (p); p[(size_t) kTpl] = (float) t; return p; }

// Klaenge bis 0.7: ein Traeger, zwei Modulatoren. m sind die alten Reglerstellungen und werden auf die neuen umgerechnet.
inline float oldRatio (float x) { static const float R[12] = { 0.5f, 1, 1.5f, 2, 3, 3.5f, 4, 5, 6, 7, 9, 11 }; return R[std::clamp ((int) (x * 11.99f), 0, 11)]; }
inline KPatch legacyPatch (float* m)
{
    auto p = templatePatch (2); p[(size_t) kern (1, kRat)] = oldRatio (m[1]); p[(size_t) kern (2, kRat)] = oldRatio (m[4]);
    m[0] = 0.716f * m[0] * m[0]; m[1] = 0; m[2] *= 0.127f; m[3] = 0.398f * m[3] * m[3]; m[4] = 0; return p;
}
// Werksklang: "osc1_tpl" waehlt die Vorlage, "osc1_k2_rat" usw. aendern einzelne Werte
inline KPatch presetPatch (int o, const std::vector<std::pair<std::string, float>>& v)
{
    const auto pre = "osc" + std::to_string (o + 1) + "_"; int t = 1; for (auto& [k, x] : v) if (k == pre + "tpl") t = (int) x;
    auto p = templatePatch (t); for (auto& [k, x] : v) if (k.rfind (pre + "k", 0) == 0 || k.rfind (pre + "mac", 0) == 0) for (size_t i = 0; i < (size_t) kTpl; ++i) if (k.compare (pre.size(), std::string::npos, kdefs()[i].id) == 0) p[i] = std::clamp (x, kdefs()[i].lo, kdefs()[i].hi);
    return p;
}
inline std::string kmacroName (const float* K, int m)
{
    if (const int t = (int) K[kTpl]; t > 0 && t < (int) ktemplates().size()) return ktemplates()[(size_t) t].label[(size_t) m];
    const int d = (int) K[kmac (m, 0, 0)]; return d > 0 ? kdefs()[(size_t) kmac (0, 0, 0)].choices[(size_t) d] : "Makro " + std::to_string (m + 1);
}
inline float ktime (float x) { return 10 * x * x; }       // Attack; Decay und Release sind am Geraet 4,5 % kuerzer
inline float kscale (int s, float x) { x = std::max (0.0f, x); return s == 0 ? x : s == 1 ? x * x * x * x : x < 1e-4f ? 0 : std::pow (10.0f, -3.6f * (1 - x)); }

// Wert als Text; k = -1 fuer Makros
inline std::string ktext (int idx, float v)
{
    char b[48]; auto f = [&] (const char* s, double x) { std::snprintf (b, sizeof b, s, x); return std::string (b); }; const auto& d = kdefs()[(size_t) idx]; if (! d.choices.empty()) return d.choices[(size_t) std::clamp ((int) v, 0, (int) d.choices.size() - 1)];
    if (idx >= kMac0) return f ("%+.0f %%", v * 100);
    switch (idx % kKP)
    {
        case kRat: return f (v == std::floor (v) ? "%.0f" : "%.1f", v); case kDet: return f ("%+.1f ct", v); case kOffs: return f ("%+.2f Hz", v); case kSemi: return f ("%+.0f", v); case kHz: return v < 1000 ? f ("%.0f Hz", v) : f ("%.2f kHz", v / 1000); case kPhase: return v > 360 ? "Frei" : f ("%.0f Grad", v);
        case kAtt: case kDec: case kDec2: case kRel: { if (v > 0.999f) return "Halten"; const double t = ktime (v); return t < 1 ? f ("%.0f ms", t * 1000) : f ("%.2f s", t); }
        case kPan: case kLoBias: case kHiBias: return f ("%+.0f %%", v * 100);
        case kLoSplit: case kHiSplit: { static const char* n[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; const int q = (int) v; return n[q % 12] + std::to_string (q / 12 - 2); }
        default: return f ("%.0f %%", v * 100);
    }
}

struct KEnv
{
    int st = 0; float v = 0, r0 = 0;                    // 0 Attack, 1 Decay, 2 Decay 2 und Sustain, 3 Release
    float step (float a, float d, float l1, float d2, float s, float r, bool gate, float dt)
    {
        if (! gate && st != 3) { st = 3; r0 = v; }
        auto lin = [&] (float to, float from, float x) { const float T = std::max (1e-4f, 0.955f * ktime (x)), q = std::abs (to - from) * dt / T; if (x > 0.999f) return false; if (std::abs (to - v) <= q + 1e-6f) { v = to; return true; } v += to > v ? q : -q; return false; };
        switch (st)
        {
            case 0: v += (1.05f - v) * (1 - std::exp (-3.0445f * dt / std::max (1e-4f, ktime (a)))); if (v >= 1) { v = 1; st = 1; } break;
            case 1: if (lin (l1, 1, d)) st = 2; break;
            case 2: lin (s, l1, d2); break;
            default: lin (0, r0, r);
        }
        return v;
    }
};

struct Kernels
{
    Tables::Wave own { nullptr, 0 };       // vom Benutzer geladene Wavetable des Oszillators
    struct Uni { float ph[kKern] {}, y1[kKern] {}, y2[kKern] {}, out[kKern] {}; };
    std::array<Uni, kUni> u {}; KEnv e[kKern]; float amp[kKern] {}, pk[kKern][3] {}; bool phased = false;

    void start (Rng& r) { for (auto& x : u) { x = Uni(); for (auto& q : x.ph) q = r.uni(); } for (auto& x : e) x = KEnv(); for (auto& a : amp) a = 0; phased = false; }

    // Wert eines Kernel-Ziels nach den Makros
    static float add (const float* K, const float* m, int kernel, int d)
    { float s = 0; for (int j = 0; j < kMacros; ++j) for (int i = 0; i < kMacDest; ++i) if ((int) K[kmac (j, i, 0)] == kdest (kernel, d)) s += K[kmac (j, i, 1)] * m[j]; return s; }

    // steady: Huellkurven stehen auf ihrem Sustain-Wert, abklingende auf halber Hoehe (fuer das Display)
    void render (float* L, float* R, int n, const float* K, const float* m, float hz, float sr, int uni, float detune, float spread, float note, float vel, bool gate, bool steady, Rng& rng, const float* fm = nullptr)
    {
        float md[kKern][kKD] = {}; for (int j = 0; j < kMacros; ++j) for (int i = 0; i < kMacDest; ++i) if (const int d = (int) K[kmac (j, i, 0)]; d > 0) md[(d - 1) / kKD][(d - 1) % kKD] += K[kmac (j, i, 1)] * m[j];
        struct C { int k, type, mod, src[3], ns, mip, frame, frames; bool out; float inc, fb, a, da, l, r, pos; const float *w0, *w1; } c[kKern]; int cnt = 0; bool used[kKern] = {}; auto cl = [] (float x) { return std::clamp (x, 0.0f, 1.0f); }; auto& T = Tables::get();
        // Reihenfolge: Modulatoren zuerst, Schleifen laufen mit einem Abtastwert Verzug
        for (int k = 0; k < kKern; ++k) if (K[kern (k, kOn)] < 0.5f) used[k] = true;
        while (true)
        {
            int best = -1; for (int pass = 0; pass < 2 && best < 0; ++pass) for (int k = 0; k < kKern && best < 0; ++k) { if (used[k]) continue; bool ok = true; if (! pass) for (int j = 0; j < 3; ++j) { const int s = (int) K[kern (k, kSrc1 + j)] - 1; if (s >= 0 && s != k && ! used[s]) ok = false; } if (ok) best = k; }
            if (best < 0) break;
            used[best] = true; const float* q = K + best * kKP; const float* d = md[best]; auto& x = c[cnt++]; x.k = best; x.type = (int) q[kType]; x.mod = (int) q[kMod]; x.out = q[kOut] > 0.5f; x.ns = 0; x.fb = x.mod == kmPhase || x.mod == kmAm ? cl (q[kFb] + d[kdFeedback]) * 2 : 0; x.pos = cl (q[kWtPos] + d[kdWtPos]);
            for (int j = 0; j < 3; ++j) if (const int s = (int) q[kSrc1 + j] - 1; s >= 0 && K[kern (s, kOn)] > 0.5f) x.src[x.ns++] = s;
            const float bend = std::exp2 (q[kDet] / 1200 + std::clamp (4 * d[kdPitch], -12.0f, 12.0f)), rat = std::clamp (d[kdRatio] == 0.0f ? q[kRat] : std::round (2 * (q[kRat] + 15 * d[kdRatio])) / 2, 0.5f, 47.0f), of = q[kOffs] + 50 * d[kdOffset]; float f = hz;
            switch ((int) q[kPitch]) { case krRatio: f *= rat; break; case krSub: f /= rat; break; case krRatioOffs: f = f * rat + of; break; case krSemi: f = f * std::exp2 (q[kSemi] / 12) + of; break; case krFixed: f = q[kHz]; break; default: f = q[kHz] / 200; }
            x.inc = std::clamp (f * bend / sr, -0.49f, 0.49f); x.mip = Tables::mipFor (std::min (0.45f, std::abs (x.inc) * (x.type == ktReso ? 1 + 7 * x.pos : 1)));
            const float pan = (std::clamp (q[kPan] + d[kdPan], -1.0f, 1.0f) + 1) * 0.25f * kPi; x.l = std::cos (pan) * 1.414f; x.r = std::sin (pan) * 1.414f;
            const float s = cl (q[kSus] + d[kdSustain]), en = steady ? (s > 0.05f ? s : 0.5f) : e[best].step (cl (q[kAtt] + d[kdAttack]), cl (q[kDec] + d[kdDecay]), q[kLev1], q[kDec2], s, cl (q[kRel] + d[kdRelease]), gate, (float) n / sr);
            float lev = q[kLev] + d[kdLevel]; if (note < q[kLoSplit]) lev += q[kLoBias] * (q[kLoSplit] - note) / 48; if (note > q[kHiSplit]) lev += q[kHiBias] * (note - q[kHiSplit]) / 48;
            const float to = kscale ((int) q[kScale], cl (lev) * en * (1 - q[kVelo] * (1 - vel))); if (steady) amp[best] = to; x.a = amp[best]; x.da = (to - x.a) / (float) n; amp[best] = to;
            const int t = (int) q[kWt]; const auto W = t < Tables::count ? T.wave (t) : own.d ? own : T.wave (0); const float fp = x.pos * (float) (W.frames - 1); x.frames = W.frames; x.frame = std::min (W.frames - 2, (int) fp); x.w0 = W.at (x.mip, x.frame); x.w1 = W.at (x.mip, x.frame + 1); if (! phased && q[kPhase] < 360.5f) for (int z = 0; z < 1; ++z) u[(size_t) z].ph[best] = std::fmod (q[kPhase] / 360, 1.0f);
        }
        phased = true; const float norm = 1 / std::sqrt ((float) uni), dev = 88200 / sr; auto frac = [] (float z) { return z - std::floor (z); };
        for (int v = 0; v < uni; ++v)
        {
            auto& s = u[(size_t) v]; const float x = uni > 1 ? 2.0f * (float) v / (float) (uni - 1) - 1 : 0, det = std::exp2 (x * detune * 0.5f / 1200), sp = (x * spread + 1) * 0.25f * kPi, ul = std::cos (sp) * 1.414f * norm, ur = std::sin (sp) * 1.414f * norm; float a[kKern]; for (int i = 0; i < cnt; ++i) a[i] = c[i].a;
            for (int i = 0; i < n; ++i)
            {
                float l = 0, r = 0;
                for (int j = 0; j < cnt; ++j)
                {
                    auto& q = c[j]; const int k = q.k; float in = 0; for (int z = 0; z < q.ns; ++z) in += s.out[q.src[z]];
                    a[j] += q.da; float ph = s.ph[k]; if (q.fb > 0) ph += q.fb * 0.5f * (s.y1[k] + s.y2[k]); if (q.mod == kmPhase && q.ns) ph += 2 * in; ph = std::min (0.9999999f, frac (ph)); float y;
                    switch (q.type)
                    {
                        case ktSine: y = rd (T.bas (0, 0), ph); break;
                        case ktTable: if (q.mod == kmWt && q.ns) { const float fp = std::clamp (q.pos + in, 0.0f, 1.0f) * (float) (q.frames - 1); const int f = std::min (q.frames - 2, (int) fp); const float* w = q.w0 + (f - q.frame) * (Tables::size + 1); const float g = rd (w, ph); y = g + (fp - (float) f) * (rd (w + Tables::size + 1, ph) - g); } else { const float g = rd (q.w0, ph); y = g + (q.pos * (float) (q.frames - 1) - (float) q.frame) * (rd (q.w1, ph) - g); } break;
                        case ktSawUp: y = -rd (T.bas (q.mip, 2), ph); break;
                        case ktSawDown: y = rd (T.bas (q.mip, 2), ph); break;
                        case ktTriangle: y = rd (T.bas (q.mip, 1), ph); break;
                        case ktSquare: y = 0.8f * (rd (T.bas (q.mip, 2), ph) - rd (T.bas (q.mip, 2), ph < 0.5f ? ph + 0.5f : ph - 0.5f)); break;
                        case ktReso: y = std::sin (kTwoPi * ph * (1 + 15 * q.pos)) * (1 - ph) * 1.2f; break;
                        case ktWhite: y = rng.next(); break;
                        default: { const float w = rng.next(); auto* b = pk[k]; b[0] = 0.99765f * b[0] + w * 0.099046f; b[1] = 0.963f * b[1] + w * 0.2965164f; b[2] = 0.57f * b[2] + w * 1.0526913f; y = (b[0] + b[1] + b[2] + w * 0.1848f) * 0.35f; }
                    }
                    s.y2[k] = s.y1[k]; s.y1[k] = y; float o = y * a[j]; if (q.mod == kmRing && q.ns) o *= in; else if (q.mod == kmAm && q.ns) o *= 1 + in;
                    o = std::clamp (o, -6.0f, 6.0f); s.out[k] = o;      // Schleifen aus Ring und AM koennen sich sonst aufschaukeln
                    s.ph[k] = frac (s.ph[k] + q.inc * det * (fm ? fm[i] : 1.0f) + (q.mod == kmTrue && q.ns ? dev * in : 0)); if (q.out) { l += o * q.l; r += o * q.r; }
                }
                L[i] += l * ul; R[i] += r * ur;
            }
        }
    }
};
} // namespace osmia
