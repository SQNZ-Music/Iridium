#pragma once
#include "Engine.h"
#include <cstring>
#include <map>
// Liest exportierte Hardware-Patches (.qpat) und rechnet sie mit den gemessenen Gesetzen in Osmia-Werte um. Ohne JUCE.
// Aufbau: Kopf 512 Byte (Zahl der Parameter bei 232, ab 236 je 12 Byte Verzeichnis der Sample-Listen: 4 + Oszillator, Anfang, Laenge),
// danach 68 Byte je Parameter: float, Name, Anzeigetext. Namen und Texte entscheiden, nicht die Nummern, denn die wechseln mit der Version.
namespace osmia
{
struct PatchSample { std::string path; double root = 60; int lo = 0, hi = 127, vlo = 0, vhi = 127, loop = 0; double gain = 1, pan = 0.5, start = 0, end = 1, ls = 0, le = 1, xfade = 0; bool reverse = false; };
struct PatchLayer
{
    std::string name; std::vector<std::string> tags; std::map<std::string, float> v; std::array<KPatch, kOscs> k; std::array<bool, kOscs> kern {}, used {}; std::array<std::vector<PatchSample>, kOscs> smp;
    std::vector<std::pair<int, float>> pat; std::vector<std::string> miss;       // miss: was sich nicht uebernehmen liess
};

struct PatchReader
{
    struct Val { float x; std::string t; }; std::map<std::string, Val> d; PatchLayer& o;
    explicit PatchReader (PatchLayer& l) : o (l) {}
    static std::string low (std::string s) { for (auto& c : s) c = (char) std::tolower ((unsigned char) c); return s; }
    static std::string field (const unsigned char* b, size_t n) { std::string s; for (size_t i = 0; i < n && b[i]; ++i) if (b[i] >= 32 && b[i] < 127) s += (char) b[i]; while (! s.empty() && s.back() == ' ') s.pop_back(); return s; }
    static bool has (const std::string& s, const char* q) { return s.find (q) != std::string::npos; }
    static std::string S (int i) { return std::to_string (i); }

    bool ok (const std::string& n) const { return d.count (n) > 0; }
    float x (const std::string& n, float def) const { const auto i = d.find (n); return i == d.end() ? def : i->second.x; }
    float u (const std::string& n, float def) const { return std::clamp (x (n, def), 0.0f, 1.0f); }
    std::string t (const std::string& n) const { const auto i = d.find (n); return i == d.end() ? std::string() : low (i->second.t); }
    void set (const std::string& id, float z) { o.v[id] = z; }
    void lack (const std::string& m) { if (std::find (o.miss.begin(), o.miss.end(), m) == o.miss.end()) o.miss.push_back (m); }
    static float inv (float z) { return 0.06f * (std::pow (1000.0f, z) - 1); }                    // Huellkurvenzeiten
    static float pick (const std::string& s, std::initializer_list<const char*> l, float def) { float i = 0; for (auto* q : l) { if (has (s, q)) return i; ++i; } return def; }
    static float table (float z, std::initializer_list<std::pair<float, float>> p) { auto a = p.begin(); for (auto b = a + 1; b != p.end(); a = b++) if (z <= b->first) return a->second + (b->second - a->second) * std::clamp ((z - a->first) / (b->first - a->first), 0.0f, 1.0f); return a->second; }

    // "1/8 dotted", "1/4 double-dot.", "8 beats", "1/1 = 4 beats"
    static float beats (std::string s)
    {
        if (const auto e = s.find ('='); e != std::string::npos) s = s.substr (e + 1); const float a = (float) std::atof (s.c_str() + std::min (s.size(), s.find_first_of ("0123456789"))); if (a <= 0) return 0; float b = a; if (const auto q = s.find ('/'); q != std::string::npos) { const float n = (float) std::atof (s.c_str() + q + 1); if (n <= 0) return 0; b = 4 * a / n; }
        if (has (s, "double")) b *= 1.75f; else if (has (s, "dot")) b *= 1.5f; else if (has (s, "trip") || has (s, "t.")) b *= 2 / 3.0f; return b;
    }
    static float div (float b, int n) { int k = 0; for (int i = 1; i < n; ++i) if (std::abs (std::log (divBeats (i) / b)) < std::abs (std::log (divBeats (k) / b))) k = i; return (float) k; }
    void sync (const std::string& id, const std::string& key, int n) { if (const float b = beats (t (key)); b > 0) set (id, div (b, n)); }

    // Die Wavetables des Geraets stecken nicht in der Datei: nach dem Namen eine aehnliche nehmen
    static int nearTable (const std::string& s)
    {
        static const std::pair<const char*, int> w[] = { { "puls", 0 }, { "pwm", 0 }, { "squ", 0 }, { "vow", 2 }, { "form", 2 }, { "voi", 2 }, { "choi", 2 }, { "spee", 2 }, { "vox", 2 }, { "robot", 2 }, { "sync", 4 }, { "glas", 3 }, { "bell", 3 }, { "mall", 3 }, { "chim", 3 }, { "crys", 3 }, { "feed", 6 }, { "fold", 6 }, { "fm", 6 }, { "metal", 6 }, { "dist", 6 }, { "nois", 5 }, { "shar", 5 }, { "chao", 5 }, { "digi", 5 }, { "bit", 5 }, { "org", 7 }, { "add", 7 }, { "sine", 7 }, { "harm", 1 }, { "reso", 1 }, { "saw", 1 }, { "sweep", 1 } };
        for (auto& [q, i] : w) if (has (s, q)) return i; return 1;
    }

    void oscillator (int i)
    {
        const auto D = "Osc" + S (i + 1), p = "osc" + S (i + 1) + "_"; const auto ty = t (D + "Type"); const bool off = ty == "off" || ! ok (D + "Type");
        const int mode = (int) pick (ty, { "wavetable", "waveform", "particle", "resonator", "kernel" }, 1); const float vol = off ? 0 : u (D + "Vol", 0); bool act = vol > 0.001f;
        for (int s = 1; s <= kSlots && ! off; ++s) act |= t ("MatrixDst" + S (s)) == "osc" + S (i + 1) + " mix" && x ("MatrixSrc" + S (s), 0) > 0.5f; act |= i == 0 && ! off && (x ("RingModOsc1ToOsc2", 0) > 0.01f || x ("RingModOsc1ToOsc3", 0) > 0.01f); o.used[(size_t) i] = act;
        set (p + "mode", (float) mode); set (p + "lvl", vol); set (p + "semi", std::round (x (D + "CoarsePitch", 24)) - 24); set (p + "fine", (u (D + "FinePitch", 0.5f) - 0.5f) * 200); set (p + "pan", 2 * u (D + "Pan", 0.5f) - 1);
        if (const auto q = t (D + "Destination"); has (q, "form")) set (p + "dest", 2); else if (has (q, "filt")) set (p + "dest", 1); else if (has (q, "direct") || has (q, "out") || has (q, "vca")) set (p + "dest", 3);
        if (act && std::abs (x (D + "Keytrack", 0.75f) - 0.75f) > 0.01f) lack ("Osc " + S (i + 1) + ": Tonh\xc3\xb6he folgt am Ger\xc3\xa4t anders der Tastatur");
        const auto W = D + "Wave"; auto m = [&] (int k, float z) { set (p + "m" + S (k), std::clamp (z, 0.0f, 1.0f)); };
        if (mode == mWavetable)
        {
            const auto w = D + "Wavetable"; m (0, x (w + "Position", 0)); m (1, x (w + "Spectrum", 0.5f)); m (2, x (w + "Drive", 0)); m (3, x (w + "Noisy", 0)); m (4, x (w + "Travel", 0.5f));
            set (p + "bril", u (w + "Brilliance", 0)); set (p + "ktrk", std::clamp (x (w + "Keytrack", 1), 0.0f, 2.0f)); set (p + "phase", u (w + "Phase", 0)); set (p + "trvm", pick (t (w + "TravelMode"), { "ping", "cycle", "one", "global c", "global p", "sync" }, 0)); if (has (t (w + "TravelMode"), "global c")) set (p + "trvm", 3);
            set (p + "wrap", has (t (w + "Limited"), "wrap") ? 1.0f : 0.0f); set (p + "step", has (t (w + "Stepped"), "step") ? 1.0f : 0.0f); set (p + "qual", pick (t (w + "Mode"), { "normal", "legacy", "harsh", "dirty" }, 0)); set (p + "fx", pick (t (w + "FXType"), { "drive", "off", "gain", "reduce", "trunc" }, 0));
            const int n = nearTable (t (w + "Table")); set (p + "table", (float) n); if (act) lack ("Osc " + S (i + 1) + ": Wavetable \xe2\x80\x9e" + d[w + "Table"].t + "\xe2\x80\x9c liegt nur im Ger\xc3\xa4t, ersetzt durch \xe2\x80\x9e" + tableNames()[(size_t) n] + "\xe2\x80\x9c");
        }
        if (mode == mWaveform)
        {
            const auto w = D + "Waveform"; m (0, 0.0625f + 0.125f * pick (t (w + "Shape"), { "saw", "sin", "tri", "squ", "pink", "white" }, 0)); m (1, x (w + "Desity", 0)); m (2, x (w + "PW", 0.5f)); m (3, x (w + "Spread", 0.25f)); m (4, x (w + "Sync", 0));
            set (p + "spr", std::min (1.0f, 2 * u (w + "StereoWidth", 0.5f))); set (p + "rst", has (t (w + "ResetPhase"), "reset") ? 1.0f : 0.0f); for (int k = 1; k <= 4; ++k) set (p + "st" + S (k), std::clamp (std::round (x (w + "Semitone" + S (k), 12)) - 12, -12.0f, 12.0f));
        }
        if (mode == mParticle)
        {
            const auto w = D + "Particle"; m (0, x (w + "Pos", 0)); m (1, x (w + "Count", 3) / 7); m (2, x (w + "Length", 0.25f)); m (3, x (w + "PitchSpread", 0.1f)); m (4, x (w + "Travel", 0.5f)); set (p + "warp", std::max (u (w + "Jitter", 0), u (w + "PosSpread", 0)));
            set (p + "gate", std::max (0.02f, u (w + "Gate", 1))); set (p + "gatk", u (w + "Attack", 0.25f)); set (p + "gdec", u (w + "Decay", 0.25f)); set (p + "spr", std::min (1.0f, 2 * u (w + "StereoWidth", 0.5f)));
            bool loop = false; for (auto& q : o.smp[(size_t) i]) loop |= q.loop > 0; set (p + "smpm", has (t (w + "SampleMode"), "gran") ? 0.0f : loop ? 2.0f : 1.0f);
            const auto pm = t (w + "PitchMode"); set (p + "pitm", has (pm, "map") ? (has (pm, "r") && has (pm, "nd") ? 4.0f : 3.0f) : pick (pm, { "cluster", "spread", "random" }, 0)); for (int k = 1; k <= 6; ++k) if (const auto q = d.find (w + "PitchMapVal" + S (k)); q != d.end()) set (p + "map" + S (k), std::clamp ((float) std::atof (q->second.t.c_str()), -24.0f, 24.0f));
            const auto tm = t (w + "TravelMode"); set (p + "gtrv", has (tm, "one") ? 1.0f : has (tm, "ping") ? 2.0f : has (tm, "glob") ? 3.0f : 0.0f); if (o.smp[(size_t) i].empty() && act) lack ("Osc " + S (i + 1) + ": keine Sample-Liste in der Datei");
        }
        if (mode == mResonator)
        {
            const auto w = D + "Resonator"; m (0, x (w + "Color", 0)); m (1, (std::round (x (w + "Repeats", 0)) + 0.5f) / 15.99f); m (2, x (w + "Noisy", 0)); m (3, x (w + "Spread", 0.5f)); m (4, x (w + "Density", 0.68f));
            set (p + "colm", pick (t (w + "ColorMode"), { "peak", "sin mod", "square", "sin-saw", "modulo" }, 0)); set (p + "sprm", has (t (w + "SpreadMode"), "stif") ? 1.0f : 0.0f); set (p + "skew", u (w + "ColorSkew", 0.25f)); set (p + "qcur", u (w + "Timbre", 0.32f)); set (p + "hic", u (w + "HiCut", 0.1f)); set (p + "f0", u (w + "F0Boost", 0.15f));
            set (p + "atk", u (w + "EnvAttack", 0)); set (p + "dcy", u (w + "EnvDecay", 0.1f)); set (p + "acc", 2 * u (w + "RepeatAccel", 0.5f) - 1); set (p + "spr", std::min (1.0f, 2 * u (w + "StereoWidth", 0.25f))); set (p + "exc", o.smp[(size_t) i].empty() ? 0.0f : 1.0f);
        }
        if (mode == mKernel) kernel (i, act);
    }

    void kernel (int i, bool act)
    {
        const auto D = "V4Osc" + S (i + 1), p = "osc" + S (i + 1) + "_"; auto& K = o.k[(size_t) i]; K = blankPatch(); o.kern[(size_t) i] = true;
        if (! ok (D + "Kernel1Active")) { lack ("Osc " + S (i + 1) + ": keine Kernel-Daten"); return; }
        for (int k = 0; k < kKern; ++k)
        {
            const auto w = D + "Kernel" + S (k + 1); auto s = [&] (int a, float z) { const auto& q = kdefs()[(size_t) kern_ (k, a)]; K[(size_t) kern_ (k, a)] = std::clamp (z, q.lo, q.hi); }; const auto ty = t (w + "Type");
            s (kOn, x (w + "Active", 0) > 0.5f); s (kType, has (ty, "wave") ? (float) ktTable : has (ty, "reso") ? (float) ktReso : has (ty, "saw") ? (has (ty, "down") ? (float) ktSawDown : (float) ktSawUp) : has (ty, "tri") ? (float) ktTriangle : has (ty, "squ") ? (float) ktSquare : has (ty, "white") ? (float) ktWhite : has (ty, "pink") ? (float) ktPink : (float) ktSine);
            s (kLev, x (w + "Level", 0.5f)); s (kScale, pick (t (w + "LevelScale"), { "lin", "quad", "db" }, 0)); s (kVelo, x (w + "VeloDepth", 0));
            const auto pm = t (w + "PitchMode"); s (kPitch, has (pm, "sub") ? (float) krSub : has (pm, "off") ? (float) krRatioOffs : has (pm, "semi") ? (float) krSemi : has (pm, "fix") ? (float) krFixed : has (pm, "lfo") ? (float) krLfo : (float) krRatio); if (has (pm, "semi") || has (pm, "fix") || has (pm, "lfo")) if (x (w + "Active", 0) > 0.5f) lack ("Kernel mit Tonh\xc3\xb6hen-Modus \xe2\x80\x9e" + d[w + "PitchMode"].t + "\xe2\x80\x9c: Wert bitte pr\xc3\xbc" "fen");
            s (kRat, 1 + std::round (x (w + "Ratio", 0) * 100)); s (kDet, (x (w + "Detune", 0.5f) - 0.5f) * 100); s (kPhase, std::round (x (w + "Phase", 0) * 361)); s (kWtPos, x (w + "WtbPos", 0));
            if (has (ty, "wave")) { const int n = nearTable (t (w + "Wavetable")); s (kWt, (float) n); if (act && x (w + "Active", 0) > 0.5f) lack ("Kernel " + S (k + 1) + ": Wavetable \xe2\x80\x9e" + d[w + "Wavetable"].t + "\xe2\x80\x9c ersetzt durch \xe2\x80\x9e" + tableNames()[(size_t) n] + "\xe2\x80\x9c"); }
            int n = 0; for (auto* q : { "ModSrc", "ModSrc2", "ModSrc3" }) { const auto z = t (w + q); s (kSrc1 + n++, z.size() > 1 && z[0] == 'k' ? (float) std::atoi (z.c_str() + 1) : 0.0f); }
            const auto mt = t (w + "ModType"); s (kMod, has (mt, "true") ? (float) kmTrue : has (mt, "ring") ? (float) kmRing : mt == "am" ? (float) kmAm : has (mt, "wt") ? (float) kmWt : (float) kmPhase); s (kFb, x (w + "Feedback", 0));
            s (kAtt, x (w + "Attack", 0)); s (kDec, x (w + "Decay", 0.1f)); s (kLev1, x (w + "Level1", 1)); s (kDec2, x (w + "Decay2", 0.1f)); s (kSus, x (w + "Sustain", 1)); s (kRel, x (w + "Release", 0.5f)); s (kOut, x (w + "OutDest", 0) > 0.5f); s (kPan, 2 * x (w + "OutPan", 0.5f) - 1);
            s (kLoBias, 2 * x (w + "LowBias", 0.5f) - 1); s (kLoSplit, x (w + "LowSplit", 48)); s (kHiBias, 2 * x (w + "HighBias", 0.5f) - 1); s (kHiSplit, x (w + "HighSplit", 72));
        }
        for (int m = 0; m < kMacros; ++m)
        {
            const auto w = D + "Macro" + S (m + 1); set (p + "m" + S (m), u (w, 0));
            for (int j = 0; j < kMacDest; ++j)
            {
                const auto z = t (w + "Dest" + S (j + 1)); K[(size_t) kmac (m, j, 0)] = 0; K[(size_t) kmac (m, j, 1)] = std::clamp (2 * x (w + "Amount" + S (j + 1), 1) - 1, -1.0f, 1.0f); if (z.size() < 3 || z[0] != 'k' || z[1] < '1' || z[1] > '6') continue; const int k = z[1] - '1';
                const int a = has (z, "wt") ? kdWtPos : has (z, "sus") ? kdSustain : has (z, "off") ? kdOffset : has (z, "pitch") ? kdPitch : has (z, "feed") ? kdFeedback : has (z, "pan") ? kdPan : has (z, "att") ? kdAttack : has (z, "dec") ? kdDecay : has (z, "rel") ? kdRelease : has (z, "ratio") ? kdRatio : has (z, "level") ? kdLevel : -1; if (a >= 0) K[(size_t) kmac (m, j, 0)] = (float) kdest (k, a);
            }
        }
        K[(size_t) kTpl] = 0;
    }
    static int kern_ (int k, int p) { return k * kKP + p; }

    static int filterType (const std::string& s) { const int kind = has (s, "hp") ? 1 : has (s, "bp") ? 2 : 0, col = has (s, "sat") ? 1 : has (s, "dirt") ? 2 : 0; return kind * 6 + col * 2 + (has (s, "24") ? 1 : 0); }
    void filters()
    {
        const char* st[2] = { "FilterState", "Filter2State" }; const char* ty[2] = { "Filter12Type", "Filter2Type" }; bool by[2];
        for (int f = 0; f < 2; ++f)
        {
            const auto D = "Filter" + S (f + 1), n = S (f + 1); by[f] = has (t (st[f]), "byp"); if (! ok (D + "CutOff") && f == 0) by[f] = true; const auto m = t (D + "Model");
            set ("cut" + n, by[f] ? 19912.2f : std::min (19912.2f, 8.1758f * std::exp2 (11.25f * u (D + "CutOff", 1)))); set ("res" + n, by[f] ? 0 : u (D + "Reso", 0)); set ("type" + n, by[f] ? 0.0f : (float) filterType (t (ty[f]))); set ("fmod" + n, has (m, "largo") ? 1.0f : has (m, "nave") ? 2.0f : has (m, "ppg") ? 3.0f : has (m, "quan") ? 4.0f : 0.0f);
            const float k = 2 * (2 * u (D + "Keytrack", 0.5f) - 1); set ("key" + n, by[f] ? 0 : std::clamp (k, -1.0f, 1.0f)); set ("env" + n + "_m", 2 * u (D + "EnvAmount", 0.5f) - 1); set ("env" + n + "_v", 2 * u (D + "VeloAmount", 0.5f) - 1);
        }
        const auto l = t ("FilterLink"); set ("link", by[0] && by[1] ? 0.0f : has (l, "boost") ? 1.0f : has (l, "twin") ? 2.0f : has (l, "escap") ? 3.0f : has (l, "oppos") ? 4.0f : has (l, "endl") ? 5.0f : has (l, "indep") && ! by[1] ? 6.0f : has (l, "link") && ! by[1] ? 7.0f : 0.0f);
        if (has (l, "indep") && by[0] && ! by[1]) set ("link", 6);
        if (std::abs (x ("FilterPan", 0.5f) - 0.5f) > 0.05f || std::abs (x ("Filter2Pan", 0.5f) - 0.5f) > 0.05f) lack ("Filter links und rechts verteilt (Pan)");
        const auto q = t ("DigiFormerType"); float ft = 0; const bool s24 = has (q, "24");
        if (has (q, "byp") || q.empty()) ft = 0; else if (has (q, "drive")) ft = 1; else if (has (q, "gain")) ft = 2; else if (has (q, "comb")) ft = has (q, "-") ? 4.0f : 3.0f; else if (has (q, "bit") || has (q, "crush")) ft = 5; else if (has (q, "ring")) ft = 6; else if (has (q, "hp")) ft = s24 ? 10.0f : 9.0f; else if (has (q, "bp")) ft = s24 ? 12.0f : 11.0f; else if (has (q, "notch")) ft = s24 ? 14.0f : 13.0f; else if (has (q, "lp")) ft = s24 ? 8.0f : 7.0f; else lack ("Digital Former \xe2\x80\x9e" + d["DigiFormerType"].t + "\xe2\x80\x9c");
        set ("dftype", ft); set ("dfamt", u ("DigiFormerAmount", 0.5f)); set ("dfcol", u ("DigiFormerColor", 0)); const auto r = t ("FilterFormerRouting"); set ("route", has (r, "par") ? 2.0f : r.rfind ("former", 0) == 0 ? 1.0f : 0.0f);
        set ("ring12", u ("RingModOsc1ToOsc2", 0)); set ("ring13", u ("RingModOsc1ToOsc3", 0));
    }

    void envelopes()
    {
        static const char* E[kEnvs] = { "AmpEnv", "Filter1Env", "Filter2Env", "FreeEnv1", "FreeEnv2", "FreeEnv3" };
        for (int e = 0; e < kEnvs; ++e)
        {
            const std::string D = E[e], p = "env" + S (e) + "_"; set (p + "a", std::clamp (inv (u (D + "Attack", 0)), 0.001f, 10.0f)); set (p + "d", std::clamp (inv (u (D + "Decay", 0.5f)), 0.005f, 15.0f)); set (p + "s", u (D + "Sustain", 1)); set (p + "r", std::clamp (inv (u (D + "Release", 0.2f)), 0.005f, 15.0f)); const float q = u (D + "Delay", 0); set (p + "dl", 10 * q * q);
            const auto l = t (D + "LoopMode") + t (D.substr (0, 7) + "LoopMode"); set (p + "lp", has (l, "adsr") ? 2.0f : has (l, "ad") ? 1.0f : 0.0f); if (e > 2) { set (p + "m", std::clamp (2 * u (D + "Amount", 0.5f), 0.0f, 1.0f)); set (p + "v", 2 * u (D + "VeloAmount", 0.5f) - 1); }
        }
        set ("env0_v", std::clamp (2 * u ("AmpVeloAmount", 0.5f) - 1, 0.0f, 1.0f));
        for (int l = 1; l <= kLfos; ++l)
        {
            const auto D = "Lfo" + S (l), p = "lfo" + S (l) + "_"; const auto q = t (D + "Shape"); set (p + "sh", has (q, "tri") ? 1.0f : has (q, "squ") ? 2.0f : has (q, "saw") ? (has (q, "down") ? 3.0f : 4.0f) : has (q, "s&h") || has (q, "rand") || has (q, "samp") ? 5.0f : 0.0f);
            const float z = u (D + "Speed", 0.5f); set (p + "rt", std::max (0.004f, 100 * z * z * z * z)); set (p + "sy", x (D + "Sync", 0) > 0.5f); sync (p + "dv", D + "SyncRatio", 28); set (p + "md", x (D + "Global", 0) > 0.5f); set (p + "wp", 2 * u (D + "Warp", 0.5f) - 1); set (p + "am", std::min (1.0f, 2 * u (D + "Amount", 0.5f))); set (p + "ph", u (D + "Phase", 0)); set (p + "po", has (t (D + "Polarity"), "uni") ? 1.0f : 0.0f);
            const float a = u (D + "Attack", 0), dl = u (D + "Delay", 0), dc = u (D + "Decay", 1); set (p + "fd", 20 * a * a); set (p + "dl", 10 * dl * dl); set (p + "dc", std::max (0.05f, 30 * dc * dc));
        }
        const float z = u ("KomplexSpeed", 0.5f), g = u ("KomplexSlew", 0); set ("kx_rt", std::max (0.004f, 100 * z * z * z * z)); set ("kx_sy", x ("KomplexSync", 0) > 0.5f); sync ("kx_dv", "KomplexSyncRatio", 28); set ("kx_bl", u ("KomplexShape", 0)); set ("kx_wp", 2 * u ("KomplexWarp", 0.5f) - 1); set ("kx_am", std::min (1.0f, 2 * u ("KomplexAmount", 0.5f))); set ("kx_en", u ("KomplexEntropy", 0)); set ("kx_sl", g); set ("kx_md", has (t ("KomplexGlobal"), "env") ? 2.0f : x ("KomplexGlobal", 0) > 0.5f ? 1.0f : 0.0f); set ("kx_ph", u ("KomplexPhase", 0)); set ("kx_ev", u ("KomplexEnvelope", 0));
        for (int c = 0; c < 2; ++c) { const std::string n = c ? "B" : "A"; if (const int k = std::atoi (t ("KomplexNumSteps" + n).c_str()); k > 1) set (c ? "kx_nb" : "kx_na", (float) std::min (k, 32)); for (int k = 0; k < kCurve; ++k) if (const auto w = "KomplexStep" + S (k + 1) + n; ok (w + "Level")) { o.pat.push_back ({ kx (c, k), u (w + "Level", 0) }); o.pat.push_back ({ kxb (c, k), has (t (w + "CurveType"), "step") ? 2.0f : has (t (w + "CurveType"), "lin") ? 0.0f : 2 * u (w + "CurveVal", 0.5f) - 1 }); } }
    }

    int source (const std::string& s) const
    {
        if (s.empty() || s == "off" || s == "-") return sOff; if (has (s, "lfo")) return sLfo1 + std::clamp (std::atoi (s.c_str() + s.find_first_of ("123456789")) - 1, 0, kLfos - 1); const char n = s.empty() ? '1' : s[std::min (s.size() - 1, s.find_last_of ("0123456789") == std::string::npos ? 0 : s.find_last_of ("0123456789"))];
        if (has (s, "amp")) return sEnvAmp; if (has (s, "free")) return sFree1 + std::clamp (n - '1', 0, 2); if (has (s, "filt")) return n == '2' ? sEnvF2 : sEnvF1; if (has (s, "komplex")) return sKomplex; if (has (s, "wheel")) return sWheel; if (has (s, "touch") || has (s, "press")) return sTouch; if (has (s, "bend")) return sBend; if (has (s, "expr")) return sExpr; if (has (s, "breath")) return sBreath; if (has (s, "pedal") || has (s, "sustain")) return sPedal;
        if (has (s, "velo") && ! has (s, "rel")) return sVel; if (has (s, "key")) return sKey; if (has (s, "rand")) return has (s, "uni") ? sRandUni : sRandom; if (has (s, "const") || has (s, "max")) return sConst; if (has (s, "unis")) return sUniPos; if (has (s, "seq") || has (s, "param")) return sSeq1 + std::clamp (n - '1', 0, 7); return -1;
    }
    static int ext (const std::string& name) { const auto& E = extDst(); for (size_t i = 0; i < E.size(); ++i) if (E[i].name == name) return kDst + (int) i; return -1; }
    int target (std::string s) const
    {
        if (s.empty() || s == "off" || s == "-") return dOff; const auto pos = s.find_first_of ("123456"); const int n = pos == std::string::npos ? 1 : s[pos] - '0', os = std::clamp (n - 1, 0, 2); const auto head = s.substr (0, 2); auto od = [&] (int k) { return dOsc0 + os * kOscDst + k; }; const auto O = "Osc " + S (os + 1) + " ";
        if (s == "pitch") return dPitch; if (s == "vca" || s == "volume") return dAmp;
        if (head == "os") { if (has (s, "pitch")) return od (xPitch); if (has (s, "mix")) return od (xLevel); if (has (s, "pan")) return od (xPan); if (has (s, "start")) return od (xM0); return -1; }
        if (head == "wt") return has (s, "pos") ? od (xM0) : has (s, "spec") ? od (xM0 + 1) : has (s, "fx") || has (s, "drive") ? od (xM0 + 2) : has (s, "nois") ? od (xM0 + 3) : has (s, "trav") ? od (xM0 + 4) : has (s, "bril") ? ext (O + "Brilliance") : -1;
        if (head == "wf") return has (s, "warp") || has (s, "pw") ? od (xM0 + 2) : has (s, "det") || has (s, "spr") ? od (xM0 + 3) : has (s, "sync") ? od (xM0 + 4) : has (s, "dens") ? od (xM0 + 1) : -1;
        if (head == "pt") return has (s, "psp") || has (s, "pitch") ? od (xM0 + 3) : has (s, "pos") ? od (xM0) : has (s, "count") ? od (xM0 + 1) : has (s, "len") ? od (xM0 + 2) : has (s, "trav") ? od (xM0 + 4) : has (s, "jit") ? ext (O + "Bend/Jitter") : has (s, "gate") ? ext (O + "Gate Length") : has (s, "att") ? ext (O + "Grain Attack") : has (s, "dec") ? ext (O + "Grain Decay") : -1;
        if (head == "rs") return has (s, "timb") ? od (xM0) : has (s, "exc") || has (s, "nois") ? od (xM0 + 2) : has (s, "spr") ? od (xM0 + 3) : has (s, " q") ? od (xM0 + 4) : -1;
        if (head == "kn") return od (xM0 + (has (s, "top-l") ? 0 : has (s, "top-r") ? 1 : has (s, "cent") ? 2 : has (s, "-l") ? 3 : 4));
        if (has (s, "env") && (has (s, "amp") || has (s, "filt") || has (s, "free"))) { const char* w[] = { "att", "dec", "sus", "rel" }; const char* W[] = { "Attack", "Decay", "Sustain", "Release" }; const std::string e = has (s, "amp") ? "Amp Env " : has (s, "filt") ? "Filter " + S (std::min (n, 2)) + " Env " : "Free Env " + S (std::min (n, 3)) + " "; for (int k = 0; k < 4; ++k) if (has (s, w[k])) return ext (e + W[k]); return -1; }
        if (head == "fi") return has (s, "cut") ? (n == 2 ? dCut2 : dCut1) : has (s, "reso") ? (n == 2 ? dRes2 : dRes1) : -1;
        if (head == "df") return has (s, "amo") ? dDfAmt : has (s, "col") ? dDfCol : -1;
        if (head == "lf") return ext ("LFO " + S (n) + (has (s, "speed") ? " Speed" : " Gain"));
        for (auto [a, b] : { std::pair<const char*, const char*> { "komplex speed", "Komplex Speed" }, { "komplex blend", "Komplex Blend" }, { "komplex entr", "Komplex Entropy" }, { "komplex warp", "Komplex Warp" }, { "komplex gain", "Komplex Gain" }, { "glide", "Glide" }, { "tremolo depth", "Tremolo Depth" }, { "tremolo speed", "Tremolo Speed" }, { "chorus dry", "Chorus Dry/Wet" }, { "chorus dep", "Chorus Depth" }, { "chorus sp", "Chorus Speed" }, { "chorus feed", "Chorus Feedback" }, { "phaser dry", "Phaser Dry/Wet" }, { "phaser dep", "Phaser Depth" }, { "phaser speed", "Phaser Speed" }, { "phaser feed", "Phaser Feedback" }, { "phaser spread", "Phaser Center" }, { "phaser freq", "Phaser Center" }, { "flanger dry", "Flanger Dry/Wet" }, { "flanger dep", "Flanger Depth" }, { "flanger sp", "Flanger Speed" }, { "flanger feed", "Flanger Feedback" },
                              { "drive dry", "Drive Dry/Wet" }, { "drive amo", "Drive Amount" }, { "delay dry", "Delay Dry/Wet" }, { "delay feed", "Delay Feedback" }, { "delay time l", "Delay Time L" }, { "delay time r", "Delay Time R" }, { "reverb gain", "Reverb Gain" }, { "reverb time", "Reverb Time" }, { "reverb color", "Reverb Color" }, { "compress", "Compressor Threshold" }, { "arp gate", "Arp/Seq Gate" }, { "arp swing", "Arp/Seq Swing" }, { "unisono det", "Uni Detune" }, { "unisono pan", "Uni Pan" } }) if (has (s, a)) return ext (b);
        return -1;
    }
    float boost (int s) const { if (s >= sLfo1 && s < sLfo1 + kLfos) return std::max (1.0f, 2 * u ("Lfo" + S (s - sLfo1 + 1) + "Amount", 0.5f)); if (s >= sFree1 && s <= sFree3) return std::max (1.0f, 2 * u ("FreeEnv" + S (s - sFree1 + 1) + "Amount", 0.5f)); return 1; }      // ueber 100 % geht die Staerke in den Slot
    void matrix()
    {
        int k = 0;
        for (int s = 1; s <= kSlots; ++s)
        {
            const auto n = S (s); if (ok ("MatrixOnOff" + n) && x ("MatrixOnOff" + n, 1) < 0.5f) continue; const auto a = t ("MatrixSrc" + n), z = t ("MatrixDst" + n), c = t ("MatrixControl" + n); if (a.empty() || a == "off" || z.empty() || z == "off") continue;
            const float amt = 2 * x ("MatrixAmount" + n, 0.5f) - 1, cam = has (c, "off") || c.empty() ? 0 : 2 * x ("MatrixControlAmount" + n, 0.5f) - 1; if (std::abs (amt) < 0.001f && std::abs (cam) < 0.001f) continue;
            const int src = source (a), dst = target (z), ctl = source (c); if (src < 0 || dst < 0) { lack ("Matrix: " + d["MatrixSrc" + n].t + " \xe2\x86\x92 " + d["MatrixDst" + n].t); continue; }
            ++k; const auto p = "mod" + S (k) + "_"; const float g = boost (src); set (p + "src", (float) src); set (p + "dst", (float) dst); set (p + "amt", std::clamp (amt * g, -1.0f, 1.0f)); if (ctl > 0 && std::abs (cam) > 0.001f) { set (p + "ctl", (float) ctl); set (p + "cam", std::clamp (cam * g, -1.0f, 1.0f)); }
        }
    }

    void effects()
    {
        bool on[kFxTypes] {};
        for (int s = 1; s <= 5; ++s) { const auto q = t ("FX" + S (s) + "Type"); int k = 0; for (int i = 1; i < (int) fxNames().size(); ++i) if (has (q, low (fxNames()[(size_t) i]).substr (0, 4).c_str()) || (i == fxEq && q.rfind ("eq", 0) == 0)) k = i; if (has (t ("FX" + S (s) + "Bypass"), "byp")) k = 0; on[k] = true; set ("fx" + S (s), (float) k); if (k == 0 && ! q.empty() && ! has (q, "off") && ! has (t ("FX" + S (s) + "Bypass"), "byp")) lack ("Effekt \xe2\x80\x9e" + d["FX" + S (s) + "Type"].t + "\xe2\x80\x9c"); }
        auto sq = [] (float z) { return z * z; }; float gain = 0;
        set ("rm", on[fxReverb] ? u ("ReverbGain", 0.3f) : 0); set ("rs", u ("ReverbTime", 0.5f)); set ("rv_co", 2 * u ("ReverbColor", 0.5f) - 1); set ("rv_pd", 0.5f * u ("ReverbPredelay", 0));
        set ("cho", u ("ChorusDryWet", 0)); set ("ch_dp", u ("ChorusDepth", 0.4f)); set ("ch_rt", std::max (0.02f, 20 * sq (u ("ChorusSpeed", 0.2f)))); set ("ch_dl", std::clamp (60 * u ("ChorusDelay", 0.3f), 1.0f, 50.0f)); set ("ch_fb", std::clamp (2 * u ("ChorusFeedback", 0.5f) - 1, 0.0f, 0.9f)); set ("ch_st", pick (t ("ChorusStages"), { "2", "4", "6", "8" }, 0));
        set ("ph_mx", u ("PhaserDryWet", 0.5f)); set ("ph_dp", u ("PhaserDepth", 0.5f)); set ("ph_rt", std::max (0.01f, 5 * sq (u ("PhaserSpeed", 0.3f)))); set ("ph_fb", 2 * u ("PhaserFeedback", 0.5f) - 1); set ("ph_fq", u ("PhaserFreq", 0.5f)); set ("ph_q", u ("PhaserQ", 0.5f)); set ("ph_ph", u ("PhaserPhase", 0.5f)); set ("ph_sh", has (t ("PhaserShape"), "tri") ? 1.0f : 0.0f); { const int n = std::atoi (t ("PhaserStages").c_str()); set ("ph_st", n >= 16 ? 4.0f : n >= 12 ? 3.0f : n >= 8 ? 2.0f : n >= 4 ? 1.0f : 0.0f); } { const auto m = t ("PhaserModel"); set ("ph_md", has (m, "nave") || m.empty() ? 0.0f : has (m, "2") || has (m, "spr") ? 2.0f : 1.0f); }
        const float fs = u ("FlangerSpeed", 0.3f); set ("fl_mx", u ("FlangerDryWet", 0.5f)); set ("fl_dp", u ("FlangerDepth", 0.5f)); set ("fl_rt", std::clamp (20 * fs * fs * fs * fs, 0.01f, 8.0f)); set ("fl_fb", std::clamp (2 * u ("FlangerFeedback", 0.5f) - 1, -0.97f, 0.97f)); set ("fl_dl", std::max (0.1f, 25 * sq (u ("FlangerCenter", 0.3f)))); set ("fl_ph", u ("FlangerPhase", 0.5f)); set ("fl_sh", has (t ("FlangerShape"), "tri") ? 1.0f : 0.0f);
        set ("dm", u ("DelayDryWet", 0)); set ("dt", std::max (0.001f, 2 * sq (u ("DelayDelayL", 0.4f)))); set ("dl_t2", std::max (0.001f, 2 * sq (u ("DelayDelayR", 0.4f)))); set ("df", std::min (0.95f, sq (u ("DelayFeed", 0.5f)))); set ("dl_pp", u ("DelayXPan", 0)); set ("dl_hi", u ("DelayHiCut", 0)); set ("dl_lo", u ("DelayLowCut", 0)); set ("dl_sy", x ("DelaySync", 0) > 0.5f); set ("dl_lk", x ("DelayLink", 0) > 0.5f); sync ("dl_l", "DelayLeftSync", 18); sync ("dl_r", "DelayRightSync", 18);
        const float w = u ("EqMasterGain", 1); auto g = [&] (const char* n, const char* o1) { return x (std::string (o1), 1) > 0.5f ? 40 * w * (u (n, 0.5f) - 0.5f) : 0.0f; }; auto Q = [&] (const char* n) { const float z = u (n, 0.7f); return std::clamp (std::exp (table (z, { { 0.2f, -2.303f }, { 0.5f, -0.462f }, { 0.7f, 0.56f }, { 0.9f, 1.792f }, { 1, 2.3f } })), 0.3f, 10.0f); };
        set ("eq_lf", 50 * std::pow (10.0f, u ("EqLowFreq", 0.4f))); set ("eq_lg", g ("EqLowGain", "EqLowOnOff")); set ("eq_f1", std::min (12000.0f, 200 * std::pow (35.0f, u ("EqMidFreq", 0.3f)))); set ("eq_g1", g ("EqMidGain", "EqMidOnOff")); set ("eq_q1", Q ("EqMidQ")); set ("eq_f2", std::min (12000.0f, 200 * std::pow (35.0f, u ("EqMid2Freq", 0.6f)))); set ("eq_g2", g ("EqMid2Gain", "EqMid2OnOff")); set ("eq_q2", Q ("EqMid2Q")); set ("eq_hf", std::clamp (1200 * std::pow (15.0f, u ("EqHighFreq", 0.6f)), 1500.0f, 16000.0f)); set ("eq_hg", g ("EqHighGain", "EqHighOnOff")); if (on[fxEq]) gain += 40 * w * (u ("EqOverallGain", 0.5f) - 0.5f);
        set ("dr_ty", pick (t ("DriveType"), { "pnp", "tube", "pick", "diod", "crun", "cuff" }, 0)); set ("dr_am", u ("DriveAmount", 0.3f)); set ("dr_mx", u ("DriveDryWet", 1)); set ("dr_gn", 40 * (u ("DriveGain", 0.5f) - 0.5f)); set ("dr_tn", 1);
        set ("co_th", 45 * (u ("CompressorThreshold", 0.5f) - 1)); set ("co_ra", std::clamp (1 / table (u ("CompressorRatio", 0.35f), { { 0, 1 }, { 0.35f, 0.196f }, { 0.7f, 0.033f }, { 1, 0.01f } }), 1.0f, 100.0f)); set ("co_in", 60 * (u ("CompressorInputGain", 0.5f) - 0.5f)); set ("co_out", 60 * (u ("CompressorOutputGain", 0.5f) - 0.5f)); set ("co_at", std::max (0.1f, 200 * sq (u ("CompressorAttack", 0)))); set ("co_re", 1000 * (0.06f + 0.87f * u ("CompressorRelease", 0.2f))); set ("co_au", x ("CompressorAutoGain", 1) > 0.5f);
        set ("tr_dp", u ("TremoloDepth", 0.5f)); set ("tr_rt", std::max (0.05f, 40 * sq (u ("TremoloSpeed", 0.35f)))); set ("tr_sy", x ("TremoloSync", 0) > 0.5f); sync ("tr_dv", "TremoloSyncRatio", 28); set ("tr_sh", has (t ("TremoloShape"), "tri") ? 1.0f : has (t ("TremoloShape"), "squ") ? 2.0f : 0.0f); set ("tr_ph", u ("TremoloPhase", 0));
        const float lv = std::max (0.05f, u ("LayerVolume", 1)); set ("plvl", std::clamp (40 * std::log10 (lv) + gain, -24.0f, 24.0f));
    }

    void play()
    {
        const auto m = t ("PolyMonoMode"); set ("voice", has (m, "mono") ? 1.0f : 0.0f); const float gr = u ("GlideRate", 0.15f); set ("glide", x ("GlideOnOff", 0) > 0.5f ? 2 * gr * gr : 0); set ("gl_ty", has (t ("GlideType"), "leg") ? 1.0f : 0.0f); set ("pvar", u ("PitchVariation", 0)); set ("pbr", std::clamp (std::round (x ("Osc1PitchBendRange", 36)) - 24, -24.0f, 24.0f));
        const int n = std::atoi (t ("UnisonoCount").c_str()); set ("uni", (float) std::clamp (n, 1, 8)); set ("uni_dt", u ("UnisonoDetune", 0.2f)); set ("uni_dl", n > 1 ? u ("UnisonoDelay", 0) : 0); set ("uni_pn", u ("UnisonoPan", 0.5f));
        set ("bpm", std::clamp (20 + 380 * u ("TimeBpm", 0.2632f), 40.0f, 300.0f)); const auto pm = t ("PlayerMode"); const bool on = x ("ArpOn", 0) > 0.5f; set ("arp", ! on ? 0.0f : has (pm, "param") ? 3.0f : has (pm, "seq") ? 2.0f : has (pm, "arp") ? 1.0f : 0.0f); set ("arp_la", x ("Latch", 0) > 0.5f); sync ("arp_ln", "ArpStepLength", 16);
        set ("arp_gt", std::max (0.05f, u ("ArpGate", 0.8f))); set ("arp_sw", std::clamp (u ("ArpSwing", 0.5f), 0.05f, 0.95f)); set ("arp_pt", std::clamp (std::round (x ("ArpPattern", 0)), 0.0f, 15.0f)); const auto al = t ("ArpAlgo"); set ("arp_al", has (al, "rand") ? 6.0f : al.rfind ("up", 0) == 0 ? (al.size() < 4 ? 0.0f : has (al, "-") ? 3.0f : 2.0f) : al.size() < 6 ? 1.0f : has (al, "-") ? 5.0f : 4.0f); set ("arp_oc", (float) std::clamp (std::atoi (t ("ArpOct").c_str()), 1, 10));
        const auto so = t ("ArpSortOrder"); set ("arp_so", has (so, "rev") ? 1.0f : has (so, "chord") ? 6.0f : has (so, "vel") ? (has (so, "hi>") ? 5.0f : 4.0f) : has (so, "hi>") ? 3.0f : has (so, "key") ? 2.0f : 0.0f); set ("arp_ve", pick (t ("ArpVeloMode"), { "each", "first", "last" }, 0));
        if (ok ("SeqLength")) set ("sq_n", std::clamp (std::round (x ("SeqLength", 15)) + 1, 1.0f, 64.0f)); set ("sq_dir", pick (t ("SeqDirection"), { "forward", "backw", "ping", "forw-", "rand", "one", "single" }, 0)); { const auto q = t ("SeqScale"); for (size_t i = 0; i < scales().size(); ++i) if (low (scales()[i].name) == q) set ("sq_sc", (float) i); }
        for (int k = 0; k < kSteps; ++k) if (const auto w = "SeqStep" + S (k + 1); ok (w + "Pitch")) { o.pat.push_back ({ sq (qPitch, k), std::round (x (w + "Pitch", 24)) - 24 }); o.pat.push_back ({ sq (qVel, k), u (w + "Velo", 0.8f) }); o.pat.push_back ({ sq (qGate, k), u (w + "Gate", 1) }); o.pat.push_back ({ sq (qOn, k), has (t (w + "Type"), "off") || has (t (w + "Type"), "paus") ? 0.0f : 1.0f }); for (int j = 0; j < 8; ++j) if (ok (w + "Param" + S (j + 1))) o.pat.push_back ({ sq (qParam + j, k), 2 * u (w + "Param" + S (j + 1), 0.5f) - 1 }); }
    }
    void run() { for (int i = 0; i < kOscs; ++i) oscillator (i); filters(); envelopes(); matrix(); effects(); play(); }
};

// Eigene Umwandlung, weil strtod in einem Host mit deutschem Zahlenformat am Punkt abbricht
inline bool patchNumber (const char*& c, double& v)
{
    while (*c == ' ' || *c == '\t' || *c == '\r') ++c; const bool neg = *c == '-'; if (neg) ++c; double z = 0, f = 1; int n = 0; bool frac = false;
    for (; (*c >= '0' && *c <= '9') || (*c == '.' && ! frac); ++c) { if (*c == '.') { frac = true; continue; } if (++n > 30) return false; if (frac) z += (*c - '0') * (f *= 0.1); else z = z * 10 + (*c - '0'); }
    if (*c == 'e' || *c == 'E') while (*c && *c != '\t') ++c;
    v = neg ? -z : z; return n > 0;
}

// Eine Zeile: "pfad" Grundton von bis Lautstaerke vvon vbis Pan Anfang Ende Loop LoopA LoopB Rueckwaerts Ueberblendung
inline std::vector<PatchSample> patchSamples (const std::string& s)
{
    std::vector<PatchSample> r; size_t a = 0;
    while (a < s.size() && r.size() < 128)
    {
        const size_t e = std::min (s.find ('\n', a), s.size()); const auto l = s.substr (a, e - a); a = e + 1; const size_t q = l.find ('"'), z = q == std::string::npos ? q : l.find ('"', q + 1); if (z == std::string::npos || z < q + 2) continue;
        PatchSample p; p.path = l.substr (q + 1, z - q - 1); if (p.path.size() > 2 && p.path[1] == ':') p.path = p.path.substr (2); double v[14] {}; int n = 0; const char* c = l.c_str() + z + 1; for (; n < 14 && patchNumber (c, v[n]); ++n) {} if (n < 6) continue; auto I = [&] (int i) { return (int) std::clamp (v[i], 0.0, 127.0); }; auto U = [&] (int i, double d) { return n > i ? std::clamp (v[i], 0.0, 1.0) : d; };
        p.root = std::clamp (v[0], 0.0, 127.0); p.lo = I (1); p.hi = I (2); p.gain = std::clamp (v[3], 0.0, 16.0); p.vlo = I (4); p.vhi = I (5); p.pan = U (6, 0.5); p.start = U (7, 0); p.end = U (8, 1); p.loop = n > 9 ? (int) std::clamp (v[9], 0.0, 2.0) : 0; p.ls = U (10, 0); p.le = U (11, 1); p.reverse = n > 12 && v[12] > 0.5; p.xfade = U (13, 0); if (p.end <= p.start) { p.start = 0; p.end = 1; } if (p.hi >= p.lo && p.vhi >= p.vlo) r.push_back (p);
    }
    return r;
}

// Leer = keine lesbare Datei. Ein zweiter Eintrag ist Layer 2.
inline std::vector<PatchLayer> readPatch (const unsigned char* b, size_t size)
{
    std::vector<PatchLayer> r; auto u32 = [&] (size_t p) { uint32_t z; std::memcpy (&z, b + p, 4); return z; }; constexpr uint32_t magic = 0x0033ECB4;
    while (r.size() < 2 && size >= 512 && u32 (0) == magic)
    {
        const size_t n = u32 (232) & 0xFFFF, end = 512 + 68 * n; if (n == 0 || end > size) break; PatchLayer l; PatchReader R (l); l.name = PatchReader::field (b + 8, 32); for (size_t p = 104; p + 32 <= 232; p += 32) if (auto q = PatchReader::field (b + p, 32); ! q.empty()) l.tags.push_back (q);
        for (size_t i = 0; i < n; ++i) { const auto* q = b + 512 + 68 * i; float z; std::memcpy (&z, q, 4); if (std::isfinite (z)) R.d[PatchReader::field (q + 4, 32)] = { z, PatchReader::field (q + 36, 32) }; }
        size_t next = end; for (size_t p = 236; p + 12 <= 428; p += 12) { const auto k = u32 (p), a = u32 (p + 4), len = u32 (p + 8); if (k < 4 || k > 6) break; if (len == 0 || a > size - end || len > size - end - a) continue; l.smp[k - 4] = patchSamples (std::string ((const char*) b + end + a, len)); next = std::max (next, end + a + len); }
        R.run(); for (auto& d : defs()) if (auto i = l.v.find (d.id); i != l.v.end()) i->second = std::isfinite (i->second) ? std::clamp (i->second, d.lo, d.hi) : d.def; r.push_back (std::move (l)); while (next + 512 <= size && next < end + 64 + (next - end) && ! (b[next] == 0xB4 && b[next + 1] == 0xEC)) ++next; if (next + 512 > size) break; b += next; size -= next;
    }
    return r;
}
}
