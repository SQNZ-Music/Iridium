// Osmia - Klangerzeugung. Bewusst ohne JUCE, damit sie sich einzeln testen laesst.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace osmia
{
constexpr float kPi = 3.14159265358979f, kTwoPi = 2.0f * kPi;
constexpr int kVoices = 16, kOscs = 3, kUni = 8, kBlock = 16, kSlots = 40, kEnvs = 6, kLfos = 6, kMacros = 5;
// Am Geraet gemessen: Cutoff = 8,1758 Hz * 2^(11,25 x), nach oben bei 17,95 kHz begrenzt
constexpr float kCutMin = 8.1758f, kCutSpan = 11.25f, kCutMax = 17950.0f;

//==============================================================================
// Parameter
enum OscP { oMode, oTable, oSemi, oFine, oM0, oM1, oM2, oM3, oM4, oLevel, oPan, oUnison, oDetune, oSpread, oWarp, oDest,
            oBril, oKtrk, oPhase, oTrvM, oWrap, oStep, oQual, oFx,            // Wavetable
            oSt1, oSt2, oSt3, oSt4, oRst,                                     // Waveform
            oColM, oSprM, oSkew, oQCur, oHiC, oF0, oAtk, oAcc,                // Resonator
            oSmpM, oPitM, oGTrv, oGate, oGAtk, oGDec, oMap,                   // Particle, oMap: sechs Intervalle
            oExc = oMap + 6, oDcy, kOscP };                                   // Anreger des Resonators
enum EnvP { eA, eD, eS, eR, eVel, eAmt, eDly, eLoop, kEnvP };
enum LfoP { lShape, lRate, lAmt, lWarp, lPol, lFade, lSync, lDiv, lMode, lPhase, lDelay, lDecay, kLfoP };
enum AudP { aOn, aFreq, aRatio, aFine, kAudP };                               // LFO im Hoerbereich: aus, freie Frequenz, Verhaeltnis zur Taste
enum P
{
    pLink = kOscs * kOscP, pDrive, pKey1, pKey2, pCut1, pRes1, pType1, pCut2, pRes2, pType2, pModel1, pModel2,
    pDfType, pDfAmt, pDfCol, pRouting, pRing12, pRing13,
    pEnv0,                                    // Amp, Filter 1, Filter 2, Free 1-3
    pLfo0 = pEnv0 + kEnvs * kEnvP,            // Reihenfolge wie LfoP
    pSlot0 = pLfo0 + kLfos * kLfoP,               // je Slot: Quelle, Ziel, Staerke
    pVoice = pSlot0 + kSlots * 3, pGlide, pBend, pPitchVar, pGlideType, pUni, pUniDet, pUniPan, pUniDelay,
    pChorus, pDlyTime, pDlyFb, pDlyMix, pRevSize, pRevMix,
    pFx1, pFxRoute = pFx1 + 5, pLane1, pChoRate = pLane1 + 3, pChoDepth, pChoDelay, pChoFb, pChoStages,
    pFlMix, pFlRate, pFlDepth, pFlDelay, pFlFb, pFlPhase, pPhMix, pPhRate, pPhDepth, pPhFb, pPhFreq, pPhPhase, pPhStages,
    pDrType, pDrAmt, pDrTone, pDrMix, pDlySync, pDlyDivL, pDlyDivR, pDlyTimeR, pDlyLink, pDlyPing, pDlyLow, pDlyHigh, pRevPre, pRevColor, pRevRate, pRevDepth,
    pEqLoF, pEqLoG, pEqM1F, pEqM1G, pEqM1Q, pEqM2F, pEqM2G, pEqM2Q, pEqHiF, pEqHiG, pCoThr, pCoRatio, pCoAtt, pCoRel, pCoOut, pCoAuto,
    pTrDepth, pTrRate, pTrSync, pTrDiv, pTrShape, pTrPhase, pTrSmooth,
    pBpm, pArpOn, pArpLatch, pArpLen, pArpGate, pArpSwing, pArpPat, pArpSteps, pArpReset, pArpAlgo, pArpOct, pArpSort, pArpVel, pArpS1,
    pSeqN = pArpS1 + 16, pSeqDir, pSeqReset, pSeqScale, pSeqRoot,
    pKxRate, pKxSync, pKxDiv, pKxBlend, pKxWarp, pKxAmt, pKxEntropy, pKxSlew, pKxMode, pKxPhase, pKxDelay, pKxEnv, pKxNA, pKxNB,
    pCtl0, pLyMode = pCtl0 + kSlots * 2, pLyCtl, pLyLo1, pLyHi1, pLyLo2, pLyHi2, pLyVoc1, pLyVoc2, pLyVol1, pLyPan1, pLyTr1, pLyVol2, pLyPan2, pLyTr2,      // gelten fuer das ganze Instrument, nicht je Layer
    pDrGain, pPhModel, pPhQ, pPhShape, pFlShape, pCoIn, pAud0, pAudEnd = pAud0 + kLfos * kAudP - 1, pRwOn, pRwSpeed, pRwTime, pRwMix,
    pMaster, pPatch,               // pCtl0: je Slot Controller und dessen Staerke
    kParams
};
inline int osc (int o, int p) { return o * kOscP + p; }
inline int env (int e, int p) { return pEnv0 + e * kEnvP + p; }
inline int lfo (int l, int p) { return pLfo0 + l * kLfoP + p; }
inline int aud (int l, int p) { return pAud0 + l * kAudP + p; }
struct AudRatio { const char* name; float x; };
inline const std::vector<AudRatio>& audRatios()
{
    static const std::vector<AudRatio> r { { "1 : 8", 0.125f }, { "1 : 4", 0.25f }, { "1 : 3", 1 / 3.0f }, { "1 : 2", 0.5f }, { "2 : 3", 2 / 3.0f }, { "3 : 4", 0.75f }, { "1 : 1", 1 }, { "5 : 4", 1.25f }, { "4 : 3", 4 / 3.0f }, { "1,414 : 1", 1.41421356f }, { "3 : 2", 1.5f }, { "1,618 : 1", 1.618034f }, { "7 : 4", 1.75f }, { "2 : 1", 2 }, { "5 : 2", 2.5f }, { "2,76 : 1", 2.756f },
                                           { "3 : 1", 3 }, { "7 : 2", 3.5f }, { "4 : 1", 4 }, { "5 : 1", 5 }, { "5,4 : 1", 5.404f }, { "6 : 1", 6 }, { "7 : 1", 7 }, { "8 : 1", 8 }, { "9 : 1", 9 }, { "11 : 1", 11 }, { "13 : 1", 13 }, { "16 : 1", 16 } }; return r;
}
constexpr int kAudOne = 6;

enum Mode { mWavetable, mWaveform, mParticle, mResonator, mKernel };
enum Src { sOff, sLfo1, sEnvF1 = sLfo1 + kLfos, sEnvF2, sFree1, sFree2, sFree3, sEnvAmp, sVel, sWheel, sTouch, sKey, sRandom, sKomplex, sBend, sPedal, sExpr, sBreath, sRandUni, sConst, sSeq1, sUniPos = sSeq1 + 8, kSrc };
enum { xPitch, xM0, xLevel = xM0 + kMacros, xPan, kOscDst };
enum Dst { dOff, dOsc0 = 1, dCut1 = dOsc0 + kOscs * kOscDst, dRes1, dCut2, dRes2, dDfAmt, dDfCol, dPitch, dAmp, kDst };       // danach folgen die Ziele aus extDst()
// Weitere Ziele wirken direkt auf einen Regler. exp: Faktor 2^(Umfang * Modulation), sonst Anteil des Reglerwegs. global: einmal fuer alle Stimmen, gesteuert von der zuletzt gespielten
struct ModDst { std::string name, group; int param; float exp; bool global; };
inline const std::vector<ModDst>& extDst()
{
    static const std::vector<ModDst> all = []
    {
        std::vector<ModDst> d; auto S = [] (int i) { return std::to_string (i); }; auto v = [&] (std::string g, std::string n, int p, float e = 0) { d.push_back ({ n, g, p, e, false }); }; auto x = [&] (std::string n, int p, float e = 0) { d.push_back ({ n, "Effekte", p, e, true }); };
        for (int o = 0; o < kOscs; ++o) for (auto [n, p] : { std::pair<const char*, int> { "Bend/Jitter", oWarp }, { "Stereo", oSpread }, { "Unison Detune", oDetune }, { "Brilliance", oBril }, { "Gate Length", oGate }, { "Grain Attack", oGAtk }, { "Grain Decay", oGDec } }) v ("Oszillatoren Timbre", "Osc " + S (o + 1) + " " + n, osc (o, p));
        const char* en[] = { "Amp Env", "Filter 1 Env", "Filter 2 Env", "Free Env 1", "Free Env 2", "Free Env 3" }; for (int e = 0; e < kEnvs; ++e) { const auto n = std::string (en[e]) + " "; v (std::string ("H\xc3\xbcllkurven"), n + "Attack", env (e, eA), 9); v (std::string ("H\xc3\xbcllkurven"), n + "Decay", env (e, eD), 9); v (std::string ("H\xc3\xbcllkurven"), n + "Sustain", env (e, eS)); v (std::string ("H\xc3\xbcllkurven"), n + "Release", env (e, eR), 9); }
        for (int l = 0; l < kLfos; ++l) { const auto n = "LFO " + S (l + 1) + " "; v ("LFO und Komplex", n + "Speed", lfo (l, lRate), 7); v ("LFO und Komplex", n + "Gain", lfo (l, lAmt)); }
        v ("LFO und Komplex", "Komplex Speed", pKxRate, 7); v ("LFO und Komplex", "Komplex Blend", pKxBlend); v ("LFO und Komplex", "Komplex Warp", pKxWarp); v ("LFO und Komplex", "Komplex Entropy", pKxEntropy); v ("LFO und Komplex", "Komplex Gain", pKxAmt);
        v ("Filter und Klang", "Filter Drive", pDrive); v ("Filter und Klang", "Glide", pGlide);
        x ("Phaser Dry/Wet", pPhMix); x ("Phaser Speed", pPhRate, 7); x ("Phaser Depth", pPhDepth); x ("Phaser Feedback", pPhFb); x ("Phaser Center", pPhFreq); x ("Flanger Dry/Wet", pFlMix); x ("Flanger Speed", pFlRate, 7); x ("Flanger Depth", pFlDepth); x ("Flanger Feedback", pFlFb); x ("Flanger Delay", pFlDelay, 4);
        x ("Chorus Dry/Wet", pChorus); x ("Chorus Speed", pChoRate, 7); x ("Chorus Depth", pChoDepth); x ("Chorus Feedback", pChoFb); x ("Drive Dry/Wet", pDrMix); x ("Drive Amount", pDrAmt); x ("Drive Tone", pDrTone); x ("Delay Dry/Wet", pDlyMix); x ("Delay Feedback", pDlyFb); x ("Delay Time L", pDlyTime, 3); x ("Delay Time R", pDlyTimeR, 3);
        x ("Reverb Gain", pRevMix); x ("Reverb Time", pRevSize); x ("Reverb Color", pRevColor); x ("EQ Low Gain", pEqLoG); x ("EQ Mid 1 Freq", pEqM1F, 5); x ("EQ Mid 1 Gain", pEqM1G); x ("EQ Mid 2 Freq", pEqM2F, 5); x ("EQ Mid 2 Gain", pEqM2G); x ("EQ High Gain", pEqHiG); x ("Compressor Threshold", pCoThr); x ("Compressor Ratio", pCoRatio, 4); x ("Tremolo Depth", pTrDepth); x ("Tremolo Speed", pTrRate, 6); for (int k = 0; k < 3; ++k) x ("Lane " + S (k + 1) + " Level", pLane1 + k);
        d.push_back ({ "Arp/Seq Gate", "Arp und Sequencer", pArpGate, 0, true }); d.push_back ({ "Arp/Seq Swing", "Arp und Sequencer", pArpSwing, 0, true }); v ("Unisono", "Uni Detune", pUniDet); v ("Unisono", "Uni Pan", pUniPan); return d;
    }();
    return all;
}
enum Link { lSingle, lBoost, lTwin, lEscape, lOppose, lEndless, lIndep, lLinked };
enum Former { fBypass, fDrive, fGain, fCombP, fCombM, fBits, fRing, fLp12, fLp24, fHp12, fHp24, fBp12, fBp24, fNo12, fNo24 };

using Names = std::vector<std::string>;
enum FxType { fxOff, fxPhaser, fxFlanger, fxChorus, fxDrive, fxDelay, fxReverb, fxEq, fxComp, fxTrem, kFxTypes };
inline const Names& fxNames() { static Names n { "Off", "Phaser", "Flanger", "Chorus", "Drive", "Delay", "Reverb", "EQ", "Compressor", "Tremolo" }; return n; }
struct Scale { const char* name; int mask; };       // Bit 0 = Grundton
inline const std::vector<Scale>& scales() { static const std::vector<Scale> all = [] { auto m = [] (std::initializer_list<int> l) { int b = 0; for (int k : l) b |= 1 << k; return b; }; return std::vector<Scale> { { "Chromatic", 4095 }, { "Major", m ({ 0, 2, 4, 5, 7, 9, 11 }) }, { "Minor", m ({ 0, 2, 3, 5, 7, 8, 10 }) }, { "Harmonic Minor", m ({ 0, 2, 3, 5, 7, 8, 11 }) }, { "Melodic Minor", m ({ 0, 2, 3, 5, 7, 9, 11 }) }, { "Dorian", m ({ 0, 2, 3, 5, 7, 9, 10 }) }, { "Phrygian", m ({ 0, 1, 3, 5, 7, 8, 10 }) }, { "Lydian", m ({ 0, 2, 4, 6, 7, 9, 11 }) }, { "Lydian Dominant", m ({ 0, 2, 4, 6, 7, 9, 10 }) }, { "Mixolydian", m ({ 0, 2, 4, 5, 7, 9, 10 }) }, { "Locrian", m ({ 0, 1, 3, 5, 6, 8, 10 }) }, { "Pentatonic Major", m ({ 0, 2, 4, 7, 9 }) }, { "Pentatonic Minor", m ({ 0, 3, 5, 7, 10 }) }, { "Blues", m ({ 0, 3, 5, 6, 7, 10 }) }, { "Whole Tone", m ({ 0, 2, 4, 6, 8, 10 }) }, { "Hungarian Minor", m ({ 0, 2, 3, 6, 7, 8, 11 }) } }; }(); return all; }
inline int toScale (int n, int scale, int root) { const int m = scales()[(size_t) scale].mask; for (int k = 0; k < 12; ++k) if (m >> (((n - k - root) % 12 + 12) % 12) & 1) return n - k; return n; }     // naechster Ton darunter

// Muster ausserhalb der Host-Parameter: 64 Schritte mit Tonhoehe, Velocity, Gate, an/aus und acht Parameterspuren, dazu die Kurven A und B des Komplex-Modulators
enum { kSteps = 64, kLanes = 12, kCurve = 32, qPitch = 0, qVel, qGate, qOn, qParam, kPatN = kSteps * kLanes + kCurve * 4 };
using Pattern = std::array<float, kPatN>;
inline int sq (int lane, int step) { return lane * kSteps + step; }
inline int kx (int curve, int step) { return kSteps * kLanes + curve * 2 * kCurve + step; }              // Pegel 0..1
inline int kxb (int curve, int step) { return kx (curve, step) + kCurve; }                               // Biegung -1..1, ueber 1,5: Stufe halten
inline float patLo (int i) { return i < kSteps ? -36.0f : i < sq (qParam, 0) ? 0.0f : i < kSteps * kLanes ? -1.0f : ((i - kSteps * kLanes) / kCurve) & 1 ? -1.0f : 0.0f; }
inline float patHi (int i) { return i < kSteps ? 36.0f : i < kSteps * kLanes ? 1.0f : ((i - kSteps * kLanes) / kCurve) & 1 ? 2.0f : 1.0f; }
inline std::string patId (int i) { return i < kSteps * kLanes ? "sq" + std::to_string (i / kSteps) + "_" + std::to_string (i % kSteps + 1) : std::string (((i - kSteps * kLanes) / kCurve) & 1 ? "kb" : "kx") + ((i - kSteps * kLanes) / (2 * kCurve) ? "b" : "a") + "_" + std::to_string ((i - kSteps * kLanes) % kCurve + 1); }
inline const Pattern& initPattern()
{
    static const Pattern p = [] { Pattern a {}; for (int k = 0; k < kSteps; ++k) { a[(size_t) sq (qVel, k)] = 0.8f; a[(size_t) sq (qGate, k)] = 1; a[(size_t) sq (qOn, k)] = 1; } for (int k = 0; k < kCurve; ++k) { a[(size_t) kx (0, k)] = k < 8 ? (float) k / 7 : 0.5f; a[(size_t) kx (1, k)] = k < 8 ? 0.5f + 0.5f * std::sin (kTwoPi * (float) k / 8) : 0.5f; } return a; }(); return p;
}
inline Pattern presetPattern (const std::vector<std::pair<std::string, float>>& v)
{
    static const std::vector<std::string> ids = [] { std::vector<std::string> n; for (int i = 0; i < kPatN; ++i) n.push_back (patId (i)); return n; }(); auto p = initPattern();
    for (auto& [k, x] : v) if (k.size() > 3 && (k[0] == 's' || k[0] == 'k')) for (size_t i = 0; i < ids.size(); ++i) if (ids[i] == k) { p[i] = std::clamp (x, patLo ((int) i), patHi ((int) i)); break; } return p;
}
// Notenwerte, in Viertelnoten
struct Div { const char* name; float beats; };
inline const std::vector<Div>& divs() { static const std::vector<Div> d { { "1/32T", 1 / 12.0f }, { "1/32", 0.125f }, { "1/16T", 1 / 6.0f }, { "1/32.", 0.1875f }, { "1/16", 0.25f }, { "1/8T", 1 / 3.0f }, { "1/16.", 0.375f }, { "1/8", 0.5f }, { "1/4T", 2 / 3.0f }, { "1/8.", 0.75f }, { "1/4", 1 }, { "1/2T", 4 / 3.0f }, { "1/4.", 1.5f }, { "1/2", 2 }, { "1/2.", 3 }, { "1 Takt", 4 }, { "1,5 Takte", 6 }, { "2 Takte", 8 }, { "3 Takte", 12 }, { "4 Takte", 16 }, { "8 Takte", 32 }, { "16 Takte", 64 }, { "32 Takte", 128 }, { "64 Takte", 256 }, { "128 Takte", 512 }, { "256 Takte", 1024 }, { "512 Takte", 2048 }, { "1024 Takte", 4096 } }; return d; }
inline float divBeats (int i) { return divs()[(size_t) std::clamp (i, 0, (int) divs().size() - 1)].beats; }
inline Names divNames (int n) { Names r; for (int i = 0; i < n; ++i) r.push_back (divs()[(size_t) i].name); return r; }
inline const Names& modeNames()   { static Names n { "Wavetable", "Waveform", "Particle", "Resonator", "Kernel" }; return n; }
inline const Names& tableNames()  { static Names n { "Pulse Sweep", "Harmonic Peak", "Vowels", "Glass", "Hard Sync", "Shards", "Wavefold", "Drawbars", "Eigene" }; return n; }      // die letzte ist die vom Benutzer geladene
inline const Names& envNames()    { static Names n { "Amp", "Filter 1", "Filter 2", "Free 1", "Free 2", "Free 3" }; return n; }
inline const Names& driveNames()  { static Names n { "PNP", "Tube", "PickUp", "Diode", "Crunch", "Cuff" }; return n; }

// Die fuenf Klangregler eines Oszillators: 0 grosser Knopf, 1/2 links/rechts daneben, 3/4 darunter
inline const char* macroName (int mode, int m)
{
    static const char* n[5][kMacros] = { { "Position", "Spectrum", "FX", "Noisy", "Travel" }, { "Shape", "Count", "Warp", "Detune", "Sync" }, { "Position", "Count", "Length", "Spread", "Travel" },
                                         { "Timbre", "Repeats", "Exciter", "Spread", "Q" }, { "Timbre", "Ratio", "Feedback", "Attack", "Decay" } };
    return n[mode][m];
}
inline float macroDefault (int mode, int m)
{
    static const float d[5][kMacros] = { { 0, .5f, 0, 0, .5f }, { 0, 0, .5f, 0, 0 }, { 0, 1, 0, .1f, .5f }, { .5f, 0, 0, .5f, .68f }, { .15f, 0, 0, 0, .35f } };   // nach Handbuch OS 3
    return d[mode][m];
}
inline float stereoDefault (int mode) { return mode == mParticle || mode == mResonator ? 0.5f : 0.0f; }
inline float jitterDefault (int mode) { return mode == mParticle ? 0.3f : 0.0f; }
inline const Names& shapeNames() { static Names n { "Sawtooth", "Sine", "Triangle", "Square", "Pink Noise", "White Noise", "Pings", "Geiger" }; return n; }
inline int shapeOf (float x) { return std::clamp ((int) (x * 7.999f), 0, 7); }
inline float syncRatio (float x) { return 1 + 7 * x; }      // gemessen: linear von 1 bis 8
inline float detuneCents (float x) { return x * x * 100; }
inline float travelSpeed (float x) { const float v = 2 * x - 1; return std::abs (v) < 0.02f ? 0 : v * std::abs (v) * 2; }
// Travel im Songtempo: ein Durchlauf der Tabelle in so vielen Viertelnoten, Reglermitte steht
inline float syncBeats (float x)
{
    static const float b[] = { 1024, 512, 256, 128, 96, 64, 48, 32, 24, 16, 12, 8, 6, 4, 3, 2, 1.5f, 1, 0.75f, 0.5f, 0.25f }; const float v = 2 * x - 1;
    return std::abs (v) < 0.02f ? 0 : std::copysign (b[std::min (20, (int) (std::abs (v) * 20.99f))], v);
}
// alt: Travel im Songtempo oder Tonhoehen aus der Map
inline std::string macroText (int mode, int m, float v, bool alt = false)
{
    char b[48]; auto f = [&] (const char* s, double x) { std::snprintf (b, sizeof b, s, x); return std::string (b); };
    auto pct = [&] (float x) { return f ("%.0f %%", x * 100); }; auto bip = [&] (float x) { return f ("%+.0f %%", (2 * x - 1) * 100); };
    if (alt && m == 4) { const float z = syncBeats (v); return z == 0 ? "+0" : f ("%+g Beats", z); } if (alt && m == 3) return f ("%.0f Noten", 1 + (int) (5.99f * v));
    switch (mode)
    {
        case mWavetable: return m == 0 ? f ("%.1f", v * 127) : m == 1 || m == 4 ? bip (v) : pct (v);
        case mWaveform:
            if (m == 0) return shapeNames()[(size_t) shapeOf (v)];
            return m == 1 ? f ("%.1f x", 1 + 7 * v) : m == 2 ? pct (v) : m == 3 ? f ("%.1f ct", detuneCents (v)) : f ("%.2f x", syncRatio (v));
        case mParticle: return m == 0 ? pct (v) : m == 1 ? f ("%.1f x", 1 + 7 * v) : m == 2 ? f ("%.0f ms", 12 * std::pow (250.0 / 12, (double) v)) : m == 3 ? f ("%.0f ct", v * v * 1200) : bip (v);
        case mResonator: return m == 1 ? f ("%.0f x", 1 + (int) (15.99f * v)) : m == 3 ? bip (v) : pct (v);
        default: return pct (v);
    }
}

struct Def
{
    std::string id, name;
    float lo, hi, def, mid;      // mid = Wert in Reglermitte (0 = linear)
    int type;                    // 0 stufenlos, 1 ganzzahlig, 2 Auswahl
    Names choices;
    std::string unit;
};

inline const std::vector<Def>& defs()
{
    static const std::vector<Def> all = []
    {
        std::vector<Def> d;
        auto S = [] (int i) { return std::to_string (i); };
        auto f = [&] (std::string id, std::string n, float lo, float hi, float def, float mid = 0, std::string u = "") { d.push_back ({ id, n, lo, hi, def, mid, 0, {}, u }); };
        auto i = [&] (std::string id, std::string n, int lo, int hi, int def) { d.push_back ({ id, n, (float) lo, (float) hi, (float) def, 0, 1, {}, "" }); };
        auto c = [&] (std::string id, std::string n, Names ch, int def) { d.push_back ({ id, n, 0, (float) ch.size() - 1, (float) def, 0, 2, ch, "" }); };
        const char* mac[kMacros] = { "Pos/Shape/Timbre", "Spectr/Count/Ratio", "FX/Warp/Length", "Noisy/Detune", "Travel/Sync/Q" };
        for (int o = 0; o < kOscs; ++o)
        {
            auto s = "osc" + S (o + 1) + "_"; auto t = "Osc " + S (o + 1) + " ";
            c (s + "mode", t + "Mode", modeNames(), 0);  c (s + "table", t + "Table", tableNames(), 0);
            i (s + "semi", t + "Semitone", -48, 48, 0);  f (s + "fine", t + "Fine Pitch", -100, 100, 0, 0, "ct");
            for (int m = 0; m < kMacros; ++m) f (s + "m" + S (m), t + mac[m], 0, 1, macroDefault (0, m));
            f (s + "lvl", t + "Level", 0, 1, o == 0 ? 1.0f : 0);  f (s + "pan", t + "Pan", -1, 1, 0);
            i (s + "uni", t + "Unison", 1, kUni, 1);  f (s + "det", t + "Unison Detune", 0, 1, 0.35f);  f (s + "spr", t + "Stereo", 0, 1, 0);
            f (s + "warp", t + "Bend/Jitter", 0, 1, 0);  c (s + "dest", t + "Destination", { "Main", "Filter", "Former", "Direkt" }, 0);
            // Timbre-Seite. Die Grundstellungen entsprechen denen des Geraets, dort wurde gemessen.
            f (s + "bril", t + "Brilliance", 0, 1, 0);  f (s + "ktrk", t + "Spectrum Keytrack", 0, 2, 1);  f (s + "phase", t + "Wavetable Phase", 0, 1, 0);
            c (s + "trvm", t + "Travel Mode", { "Ping Pong", "Cycle", "One Shot", "Global Cycle", "Global P. P.", "Sync" }, 0);  c (s + "wrap", t + "Table End", { "Limit", "Wrap" }, 0);
            c (s + "step", t + "Wave Steps", { "Smooth", "Stepped" }, 0);  c (s + "qual", t + "Wavetable Mode", { "Normal", "Legacy", "Harsh", "Dirty" }, 0);  c (s + "fx", t + "FX Type", { "Drive", "Off", "Gain", "Reduce", "Truncate" }, 0);
            for (int k = 1; k <= 4; ++k) i (s + "st" + S (k), t + "Kernel Semitone " + S (k), -12, 12, 0);
            c (s + "rst", t + "Waveform Phase", { "Running", "Reset" }, 0);
            c (s + "colm", t + "Timbre Mode", { "Peak Mod", "Sin Mod", "Saw-Square", "Sin-Saw", "Modulo" }, 0);  c (s + "sprm", t + "Spread Mode", { "Stretch", "Stiffness" }, 0);
            f (s + "skew", t + "Spectrum Skew", 0, 1, 0.25f);  f (s + "qcur", t + "Q Curve", 0, 1, 0.32f);  f (s + "hic", t + "HiCut", 0, 1, 0.1f);  f (s + "f0", t + "F0 Boost", 0, 1, 0.15f);
            f (s + "atk", t + "Exciter Attack", 0, 1, 0);  f (s + "acc", t + "Repeat Acceleration", -1, 1, 0);
            c (s + "smpm", t + "Sample Mode", { "Granular", "Normal", "Loop" }, 0);  c (s + "pitm", t + "Grain Pitch Mode", { "Cluster", "Spread", "Random", "Mapped", "Mapped Rnd" }, 0);  c (s + "gtrv", t + "Grain Travel Mode", { "Continuous", "One Shot", "Ping Pong", "Global" }, 0);
            f (s + "gate", t + "Grain Gate", 0.02f, 1, 1);  f (s + "gatk", t + "Grain Attack", 0, 1, 0.25f);  f (s + "gdec", t + "Grain Decay", 0, 1, 0.25f);
            for (int k = 1; k <= 6; ++k) i (s + "map" + S (k), t + "Pitch Map " + S (k), -24, 24, 0);
            c (s + "exc", t + "Exciter Source", { "Noise", "Sample" }, 0);  f (s + "dcy", t + "Repeat Decay", 0, 1, 0.1f);
        }
        Names ft; for (auto k : { "LP", "HP", "BP" }) for (auto q : { "", " sat", " dirty" }) for (auto s : { " 12", " 24" }) ft.push_back (std::string (k) + s + q);
        c ("link", "Filter Link", { "Single", "Boost", "Twin Peaks", "Escaping", "Opposition", "Endless", "Independent", "Linked" }, 0);
        f ("drv", "Filter Drive", 0, 1, 0);  f ("key1", "Key Track 1", -1, 1, 0);  f ("key2", "Key Track 2", -1, 1, 0);
        for (int k = 1; k <= 2; ++k) { f ("cut" + S (k), "Cutoff " + S (k), kCutMin, 19912.2f, 19912.2f, 403, "Hz");  f ("res" + S (k), "Resonance " + S (k), 0, 1, 0);  c ("type" + S (k), "Filter Type " + S (k), ft, 0); }
        c ("fmod1", "Filter 1 Model", { "Svf", "Largo", "Nave", "PPG", "Quantum" }, 0);  c ("fmod2", "Filter 2 Model", { "Svf", "Largo", "Nave", "PPG", "Quantum" }, 0);
        c ("dftype", "Former Type", { "Bypass", "Drive", "Gain", "Comb +", "Comb -", "Bit Crusher", "Ring Mod", "LP 12", "LP 24", "HP 12", "HP 24", "BP 12", "BP 24", "Notch 12", "Notch 24" }, 0);
        f ("dfamt", "Former Amount", 0, 1, 0.5f);  f ("dfcol", "Former Color", 0, 1, 0);  c ("route", "Routing", { "Filter > Former", "Former > Filter", "Parallel" }, 0);
        f ("ring12", "RingMod 1 > 2", 0, 1, 0);  f ("ring13", "RingMod 1 > 3", 0, 1, 0);
        for (int e = 0; e < kEnvs; ++e)
        {
            auto s = "env" + S (e) + "_"; auto n = envNames()[(size_t) e];
            f (s + "a", n + " Attack", 0.001f, 10, 0.005f, 0.4f, "s");  f (s + "d", n + " Decay", 0.005f, 15, 0.6f, 0.8f, "s");
            f (s + "s", n + " Sustain", 0, 1, e == 0 ? 0.8f : 0.3f);  f (s + "r", n + " Release", 0.005f, 15, 0.3f, 0.8f, "s");
if (e == 0) { f (s + "v", n + " Velocity", 0, 1, 0);  f (s + "m", n + " Amount", 0, 1, 1); } else { f (s + "v", n + " Velocity", -1, 1, 0);  f (s + "m", n + " Env Amount", -1, 1, e < 3 ? 0.0f : 1.0f); }
            f (s + "dl", n + " Delay", 0, 10, 0, 1, "s");  c (s + "lp", n + " Loop", { "Off", "AD Loop", "ADSR Loop" }, 0);
        }
        for (int l = 1; l <= kLfos; ++l)
        {
            c ("lfo" + S (l) + "_sh", "LFO " + S (l) + " Shape", { "Sine", "Triangle", "Square", "Saw down", "Saw up", "S&H" }, 0);
            f ("lfo" + S (l) + "_rt", "LFO " + S (l) + " Speed", 0.004f, 100, 6.25f, 2, "Hz");  f ("lfo" + S (l) + "_am", "LFO " + S (l) + " Amount", 0, 1, 1);
            f ("lfo" + S (l) + "_wp", "LFO " + S (l) + " Warp", -1, 1, 0);  c ("lfo" + S (l) + "_po", "LFO " + S (l) + " Polarity", { "Bipolar", "Unipolar" }, 0);  f ("lfo" + S (l) + "_fd", "LFO " + S (l) + " Attack", 0, 20, 0, 2, "s");
            c ("lfo" + S (l) + "_sy", "LFO " + S (l) + " Sync", { "Off", "On" }, 0);  c ("lfo" + S (l) + "_dv", "LFO " + S (l) + " Speed Ratio", divNames (28), 10);  c ("lfo" + S (l) + "_md", "LFO " + S (l) + " Mode", { "Poly", "Global" }, 0);
            f ("lfo" + S (l) + "_ph", "LFO " + S (l) + " Phase", 0, 1, 0);  f ("lfo" + S (l) + "_dl", "LFO " + S (l) + " Delay", 0, 10, 0, 1, "s");  f ("lfo" + S (l) + "_dc", "LFO " + S (l) + " Decay", 0.05f, 30, 30, 3, "s");
        }
        Names src { "-" }; for (int l = 1; l <= kLfos; ++l) src.push_back ("LFO " + S (l));
        for (auto n : { "Filter 1 Env", "Filter 2 Env", "Free Env 1", "Free Env 2", "Free Env 3", "Amp Env", "Velocity", "Mod Wheel", "Aftertouch", "Key", "Random", "Komplex", "Pitchbend", "Sustain Pedal", "Expression", "Breath", "Random Unipolar", "Constant" }) src.push_back (n);
        for (int k = 1; k <= 8; ++k) src.push_back ("Seq Param " + S (k));
        src.push_back ("Unisono Voice");
        Names dst { "-" };
        for (int o = 1; o <= kOscs; ++o) { auto t = "Osc " + S (o) + " "; dst.push_back (t + "Pitch"); for (auto m : mac) dst.push_back (t + m); dst.push_back (t + "Level"); dst.push_back (t + "Pan"); }
        for (auto n : { "Cutoff 1", "Resonance 1", "Cutoff 2", "Resonance 2", "Former Amount", "Former Color", "Pitch", "Amp" }) dst.push_back (n);
        for (auto& x : extDst()) dst.push_back (x.name);
        for (int s = 1; s <= kSlots; ++s) { auto id = "mod" + S (s) + "_"; auto n = "Mod " + S (s); c (id + "src", n + " Source", src, 0);  c (id + "dst", n + " Target", dst, 0);  f (id + "amt", n + " Amount", -1, 1, 0); }
        c ("voice", "Voice Mode", { "Poly 16", "Mono Legato" }, 0);  f ("glide", "Glide", 0, 2, 0, 0.2f, "s");  i ("pbr", "Pitchbend Range", -24, 24, 12);  f ("pvar", "PitchVar", 0, 1, 0.17f);
        c ("gl_ty", "Glide Type", { "Onset", "Legato" }, 0);  i ("uni", "Unisono", 1, 8, 1);  f ("uni_dt", "Uni Detune", 0, 1, 0.3f);  f ("uni_pn", "Uni Pan", 0, 1, 0.5f);  f ("uni_dl", "Uni Delay", 0, 1, 0);
        f ("cho", "Chorus", 0, 1, 0);
        f ("dt", "Delay Time", 0.001f, 2, 0.38f, 0.4f, "s");  f ("df", "Delay Feedback", 0, 0.95f, 0.35f);  f ("dm", "Delay Mix", 0, 1, 0);
        f ("rs", "Reverb Size", 0, 1, 0.6f);  f ("rm", "Reverb Mix", 0, 1, 0.22f);
        for (int k = 1; k <= 5; ++k) c ("fx" + S (k), "Effect " + S (k), fxNames(), k == 1 ? fxChorus : k == 2 ? fxDelay : k == 3 ? fxReverb : fxOff);
        c ("fxrt", "Effect Routing", { "5 seriell", "2 + 3", "1 + 4", "1 + 2 + 2", "1 + 1 + 3", "1 > 2 + 2", "3 > 1 + 1" }, 0);  for (int k = 1; k <= 3; ++k) f ("lane" + S (k), "Lane " + S (k) + " Level", 0, 1, 1);
        f ("ch_rt", "Chorus Speed", 0.02f, 20, 0.55f, 0.8f, "Hz");  f ("ch_dp", "Chorus Depth", 0, 1, 0.4f);  f ("ch_dl", "Chorus Delay", 1, 50, 12, 12, "ms");  f ("ch_fb", "Chorus Feedback", 0, 0.9f, 0);  c ("ch_st", "Chorus Stages", { "2", "4", "6", "8" }, 0);
        f ("fl_mx", "Flanger Mix", 0, 1, 0.5f);  f ("fl_rt", "Flanger Speed", 0.01f, 8, 0.2f, 0.5f, "Hz");  f ("fl_dp", "Flanger Depth", 0, 1, 0.55f);  f ("fl_dl", "Flanger Delay", 0.1f, 25, 1.5f, 3, "ms");  f ("fl_fb", "Flanger Feedback", -0.97f, 0.97f, 0.5f);  f ("fl_ph", "Flanger Phase Diff", 0, 1, 0.5f);
        f ("ph_mx", "Phaser Mix", 0, 1, 0.5f);  f ("ph_rt", "Phaser Speed", 0.01f, 10, 0.3f, 0.6f, "Hz");  f ("ph_dp", "Phaser Depth", 0, 1, 0.5f);  f ("ph_fb", "Phaser Feedback", -1, 1, 0.5f);  f ("ph_fq", "Phaser Center", 0, 1, 0.5f);  f ("ph_ph", "Phaser Phase Diff", 0, 1, 0.5f);  c ("ph_st", "Phaser Stages", { "2", "4", "8", "12", "16" }, 2);
        c ("dr_ty", "Drive Type", driveNames(), 1);  f ("dr_am", "Drive Amount", 0, 1, 0.4f);  f ("dr_tn", "Drive Tone", 0, 1, 0.8f);  f ("dr_mx", "Drive Mix", 0, 1, 1);
        c ("dl_sy", "Delay Sync", { "Off", "On" }, 0);  c ("dl_l", "Delay Left Synced", divNames (18), 9);  c ("dl_r", "Delay Right Synced", divNames (18), 7);  f ("dl_t2", "Delay Time R", 0.001f, 2, 0.5f, 0.4f, "s");  c ("dl_lk", "Delay LR Linked", { "Off", "On" }, 1);  f ("dl_pp", "Delay PingPong", 0, 1, 1);  f ("dl_lo", "Delay Low Cut", 0, 1, 0);  f ("dl_hi", "Delay High Cut", 0, 1, 0);
        f ("rv_pd", "Reverb Predelay", 0, 0.5f, 0, 0.05f, "s");  f ("rv_co", "Reverb Color", -1, 1, 0);  f ("rv_mr", "Reverb Mod Rate", 0.05f, 5, 0.6f, 0.8f, "Hz");  f ("rv_md", "Reverb Mod Depth", 0, 1, 0);
        f ("eq_lf", "EQ Low Freq", 30, 600, 120, 140, "Hz ");  f ("eq_lg", "EQ Low Gain", -20, 20, 0, 0, "dB");  for (int k = 1; k <= 2; ++k) { f ("eq_f" + S (k), "EQ Mid " + S (k) + " Freq", 100, 12000, k == 1 ? 500.0f : 2500.0f, 1000, "Hz ");  f ("eq_g" + S (k), "EQ Mid " + S (k) + " Gain", -20, 20, 0, 0, "dB");  f ("eq_q" + S (k), "EQ Mid " + S (k) + " Q", 0.3f, 10, 1, 1.5f, "Q"); }
        f ("eq_hf", "EQ High Freq", 1500, 16000, 6000, 6000, "Hz ");  f ("eq_hg", "EQ High Gain", -20, 20, 0, 0, "dB");
        f ("co_th", "Compressor Threshold", -45, 0, -10, 0, "dB");  f ("co_ra", "Compressor Ratio", 1, 100, 3, 5, ": 1");  f ("co_at", "Compressor Attack", 0.1f, 200, 8, 15, "ms");  f ("co_re", "Compressor Release", 5, 2000, 150, 200, "ms");  f ("co_out", "Compressor Gain", -30, 30, 0, 0, "dB");  c ("co_au", "Compressor Auto Gain", { "Off", "On" }, 1);
        f ("tr_dp", "Tremolo Depth", 0, 1, 0.6f);  f ("tr_rt", "Tremolo Speed", 0.05f, 40, 5, 4, "Hz");  c ("tr_sy", "Tremolo Sync", { "Off", "On" }, 0);  c ("tr_dv", "Tremolo Speed Ratio", divNames (28), 7);  c ("tr_sh", "Tremolo Shape", { "Sine", "Triangle", "Square" }, 0);  f ("tr_ph", "Tremolo Phase Diff", 0, 1, 0);  f ("tr_sm", "Tremolo Smooth", 0, 1, 0.1f);
        f ("bpm", "Tempo", 40, 300, 120, 120, "BPM");  c ("arp", "Autoplay Mode", { "Off", "Arpeggiator", "Sequencer", "Param Seq" }, 0);  c ("arp_la", "Arp Latch", { "Off", "On" }, 0);  c ("arp_ln", "Arp Step Length", divNames (16), 4);  f ("arp_gt", "Arp Gate", 0.05f, 1, 0.8f);  f ("arp_sw", "Arp Swing", 0.05f, 0.95f, 0.5f);
        { Names n; for (int k = 1; k <= 16; ++k) n.push_back (S (k)); n.push_back ("Eigenes"); c ("arp_pt", "Arp Pattern", n, 0); }  i ("arp_st", "Arp Pattern Steps", 1, 16, 16);  i ("arp_rs", "Arp Reset", 0, 64, 0);
        c ("arp_al", "Arp Algorithm", { "Up", "Down", "Up ^ Down", "Up - Down", "Down v Up", "Down - Up", "Random" }, 0);  i ("arp_oc", "Arp Octaves", 1, 10, 1);  c ("arp_so", "Arp Sort Order", { "As Played", "Reversed", "Key Lo>Hi", "Key Hi>Lo", "Vel Lo>Hi", "Vel Hi>Lo", "Chord" }, 2);  c ("arp_ve", "Arp Velocity", { "Each Note", "First Note", "Last Note" }, 0);
        for (int k = 1; k <= 16; ++k) f ("arp_s" + S (k), "Arp Step " + S (k), 0, 1, k % 4 == 1 ? 1.0f : 0.6f);
        i ("sq_n", "Sequence Length", 1, 64, 16);  c ("sq_dir", "Sequence Direction", { "Forward", "Backwards", "Ping-Pong", "Forw-Back", "Random", "One-Shot", "Single-Step" }, 0);  c ("sq_rs", "Sequence Reset", { "First Key", "No Reset", "Random" }, 0);
        { Names n; for (auto& z : scales()) n.push_back (z.name); c ("sq_sc", "Sequence Scale", n, 0); }  c ("sq_rt", "Scale Root", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);
        f ("kx_rt", "Komplex Speed", 0.004f, 100, 0.5f, 2, "Hz");  c ("kx_sy", "Komplex Sync", { "Off", "On" }, 0);  c ("kx_dv", "Komplex Speed Ratio", divNames (28), 15);  f ("kx_bl", "Komplex Blend", 0, 1, 0);  f ("kx_wp", "Komplex Warp", -1, 1, 0);  f ("kx_am", "Komplex Amount", 0, 1, 1);
        f ("kx_en", "Komplex Entropy", 0, 1, 0);  f ("kx_sl", "Komplex Slew", 0, 1, 0);  c ("kx_md", "Komplex Mode", { "Poly", "Global", "Envelope" }, 0);  f ("kx_ph", "Komplex Phase", 0, 1, 0);  f ("kx_dl", "Komplex Delay", 0, 10, 0, 1, "s");  f ("kx_ev", "Komplex Envelope", 0, 1, 0);  i ("kx_na", "Komplex Steps A", 2, 32, 8);  i ("kx_nb", "Komplex Steps B", 2, 32, 8);
        for (int s = 1; s <= kSlots; ++s) { auto id = "mod" + S (s) + "_"; auto n = "Mod " + S (s); c (id + "ctl", n + " Controller", src, 0);  f (id + "cam", n + " Control Amount", -1, 1, 0); }
        c ("ly_mode", "Layer Mode", { "Single", "Layered", "Split" }, 0);  c ("ly_ctl", "Layer Controller", { "Both", "Layer 1", "Layer 2" }, 0);  i ("ly_lo1", "Layer 1 Min Key", 0, 127, 0);  i ("ly_hi1", "Layer 1 Max Key", 0, 127, 59);  i ("ly_lo2", "Layer 2 Min Key", 0, 127, 60);  i ("ly_hi2", "Layer 2 Max Key", 0, 127, 127);
        i ("ly_vc1", "Layer 1 Voices", 1, 16, 16);  i ("ly_vc2", "Layer 2 Voices", 1, 16, 16);  for (int k = 1; k <= 2; ++k) { f ("ly_vol" + S (k), "Layer " + S (k) + " Volume", -48, 6, 0, -9, "dB");  f ("ly_pan" + S (k), "Layer " + S (k) + " Pan", -1, 1, 0);  i ("ly_tr" + S (k), "Layer " + S (k) + " Transpose", -36, 36, 0); }
        f ("dr_gn", "Drive Gain", -20, 20, 0, 0, "dB");  c ("ph_md", "Phaser Model", { "Classic", "Dual", "Spread" }, 0);  f ("ph_q", "Phaser Width", 0, 1, 0.5f);  c ("ph_sh", "Phaser Shape", { "Sine", "Triangle" }, 0);
        c ("fl_sh", "Flanger Shape", { "Sine", "Triangle" }, 0);  f ("co_in", "Compressor Input", -30, 30, 0, 0, "dB");
        { Names n; for (auto& r : audRatios()) n.push_back (r.name); for (int l = 1; l <= kLfos; ++l) { auto s = "lfo" + S (l) + "_a", t = "LFO " + S (l) + " Audio"; c (s + "u", t, { "Off", "Free", "Key" }, 0);  f (s + "f", t + " Freq", 20, 5000, 220, 320, "Hz ");  c (s + "r", t + " Ratio", n, kAudOne);  f (s + "t", t + " Fine", -100, 100, 0, 0, "ct"); } }
        c ("rw_on", "Rewind", { "Off", "On" }, 0);  f ("rw_sp", "Rewind Speed", 0.25f, 4, 1, 1, "x");  f ("rw_tm", "Rewind Max Time", 0.1f, 8, 4, 1.5f, "s");  f ("rw_mx", "Rewind Mix", 0, 1, 1);
        f ("vol", "Master Volume", -40, 6, -6, 0, "dB");  f ("plvl", "Preset Level", -24, 24, 0, 0, "dB");      // Master gehoert dem Spieler, Preset Level dem Klang
        return d;
    }();
    return all;
}

//==============================================================================
// Bandbegrenzte Wavetables: 33 Einzelwellen je Tabelle, 10 Stufen mit jeweils halbierter Obertonzahl
struct Tables
{
    static constexpr int size = 2048, frames = 33, mips = 10, count = 8;
    std::vector<float> d;           // [table][mip][frame][size+1]
    std::vector<float> basic;       // Sinus, Dreieck, Saegezahn: [mip][3][size+1]

    struct Wave { const float* d; int frames; const float* at (int m, int f) const { return d + (size_t) (m * frames + f) * (size + 1); } };      // eine Tabelle, eingebaut oder eigene
    Wave wave (int t) const { return { &d[(size_t) (t * mips * frames) * (size + 1)], frames }; }
    const float* bas (int m, int f) const       { return &basic[(size_t) ((m * 3 + f) * (size + 1))]; }
    static const Tables& get() { static const Tables t; return t; }

    static int mipFor (float inc) { float x = 2048.0f * inc; return x <= 1 ? 0 : std::min (mips - 1, (int) std::ceil (std::log2 (x))); }

    using C = std::complex<float>;
    static void fft (std::vector<C>& a, bool inv)
    {
        const size_t n = a.size();
        for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (a[i], a[j]); }
        for (size_t len = 2; len <= n; len <<= 1)
        {
            std::vector<C> w (len / 2);
            for (size_t k = 0; k < len / 2; ++k) w[k] = std::polar (1.0f, (inv ? kTwoPi : -kTwoPi) * (float) k / (float) len);
            for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { C u = a[i + k], v = a[i + k + len / 2] * w[k]; a[i + k] = u + v; a[i + k + len / 2] = u - v; }
        }
    }
    static void write (const std::vector<C>& spec, float* dst, int mip, float& norm, bool fix = false)
    {
        std::vector<C> a ((size_t) size);
        const int top = std::min (1023, 1024 >> mip);
        for (int k = 1; k <= top; ++k) { a[(size_t) k] = spec[(size_t) k]; a[(size_t) (size - k)] = std::conj (spec[(size_t) k]); }
        fft (a, true);
        if (mip == 0 && ! fix) { float pk = 1e-9f; for (auto& x : a) pk = std::max (pk, std::abs (x.real())); norm = 1.0f / pk; }
        for (int i = 0; i <= size; ++i) dst[i] = a[(size_t) (i % size)].real() * norm;
    }
private:
    static std::vector<C> spectrum (int t, float x)   // x = 0..1 Position
    {
        std::vector<C> s (1024);
        auto h = [&] (int k, float amp) { s[(size_t) k] = C (0, -amp); };
        auto timeFn = [&] (auto fn) { std::vector<C> a ((size_t) size); for (int i = 0; i < size; ++i) a[(size_t) i] = fn ((float) i / size); fft (a, false); for (int k = 1; k < 1024; ++k) s[(size_t) k] = a[(size_t) k]; };
        switch (t)
        {
            case 0: for (int k = 1; k < 1024; ++k) s[(size_t) k] = C (std::sin (kPi * k * (0.5f - 0.47f * x)) / k, 0); break;   // echte Pulswelle
            case 1: { float c = 1 + 40 * x * x; for (int k = 1; k < 1024; ++k) h (k, 0.35f / k + std::exp (-std::pow ((k - c) / (0.7f + 0.12f * c), 2.0f)) / std::sqrt ((float) k)); break; }
            case 2:
            {
                static const float F[5][3] = { { 750, 1200, 2500 }, { 480, 1900, 2550 }, { 280, 2300, 3000 }, { 450, 850, 2500 }, { 320, 750, 2300 } };
                float p = x * 4; int i = std::min (3, (int) p); float q = p - i;
                for (int k = 1; k < 1024; ++k) { float a = 0.02f / k, f = k * 110.0f; for (int j = 0; j < 3; ++j) { float c = F[i][j] + q * (F[i + 1][j] - F[i][j]), bw = 70 + 0.05f * c; a += (j == 0 ? 1.0f : 0.5f) / (1 + std::pow ((f - c) / bw, 2.0f)) / std::sqrt ((float) k); } h (k, a); }
                break;
            }
            case 3: { static const int H[8] = { 1, 3, 6, 9, 13, 20, 29, 41 }; for (int j = 0; j < 8; ++j) h (H[j], std::exp (-std::pow (j - x * 7.0f, 2.0f) * 0.35f) + (j == 0 ? 0.5f : 0)); break; }
            case 4: { float r = 1 + 7 * x; timeFn ([r] (float p) { return std::sin (kTwoPi * p * r) * (1 - p); }); break; }
            case 5:
            {
                float p = x * 8; int i = std::min (7, (int) p); float q = p - i;
                auto rnd = [] (int a, int b) { uint32_t z = (uint32_t) (a * 7919 + b * 104729 + 13); z ^= z << 13; z ^= z >> 17; z ^= z << 5; z *= 2654435761u; return (float) (z >> 16) / 65535.0f; };
                for (int k = 1; k < 200; ++k) { float a = rnd (i, k), b = rnd (i + 1, k); a = a * a * a; b = b * b * b; h (k, (k == 1 ? 1.0f : (a + q * (b - a)) * 1.5f) / std::pow ((float) k, 0.7f)); }
                break;
            }
            case 6: { float g = 1 + 11 * x; timeFn ([g] (float p) { return std::sin (g * std::sin (kTwoPi * p) + 0.4f * std::min (1.0f, g - 1)); }); break; }
            default: { static const int H[8] = { 1, 2, 3, 4, 6, 8, 12, 16 }; for (int j = 0; j < 8; ++j) h (H[j], j == 0 ? 1.0f : std::clamp (x * 8 - j + 0.5f, 0.0f, 1.0f) * 0.75f); }
        }
        return s;
    }
    Tables()
    {
        const size_t w = (size_t) size + 1;
        d.resize ((size_t) (count * mips * frames) * w);  basic.resize ((size_t) (mips * 3) * w);
        for (int t = 0; t < count; ++t) for (int f = 0; f < frames; ++f)
        {
            auto s = spectrum (t, (float) f / (frames - 1)); float norm = 1;
            for (int m = 0; m < mips; ++m) write (s, &d[(size_t) ((t * mips + m) * frames + f) * w], m, norm);
        }
        for (int f = 0; f < 3; ++f)
        {
            std::vector<C> s (1024); float norm = 1;
            for (int k = 1; k < 1024; ++k)
            {
                float a = f == 0 ? (k == 1 ? 1.0f : 0.0f) : f == 1 ? ((k & 1) ? ((k & 2) ? -1.0f : 1.0f) / (float) (k * k) : 0.0f) : 1.0f / (float) k;
                s[(size_t) k] = C (0, -a);
            }
            for (int m = 0; m < mips; ++m) write (s, &basic[(size_t) (m * 3 + f) * w], m, norm);
        }
    }
};
// Eigene Wavetable: raw haelt je Welle 2048 Werte und wird mitgespeichert, d ist daraus berechnet
struct UserTable
{
    std::string name; int frames = 0; std::vector<float> raw, d; Tables::Wave wave() const { return { d.data(), frames }; }
    static std::shared_ptr<const UserTable> make (std::string n, std::vector<float> cycles)
    {
        auto t = std::make_shared<UserTable>(); constexpr size_t N = Tables::size; if (cycles.size() == N) cycles.insert (cycles.end(), cycles.begin(), cycles.begin() + (long) N);
        t->name = n; t->frames = (int) (cycles.size() / N); if (t->frames < 2) return nullptr; t->d.resize ((size_t) (Tables::mips * t->frames) * (N + 1)); float pk = 1e-6f;
        for (size_t f = 0; f < (size_t) t->frames; ++f)
        {
            std::vector<Tables::C> a (N); for (size_t i = 0; i < N; ++i) a[i] = cycles[f * N + i]; Tables::fft (a, false); a.resize (1024); a[0] = 0; for (auto& z : a) z /= (float) N; float norm = 1;
            for (int m = 0; m < Tables::mips; ++m) Tables::write (a, &t->d[((size_t) m * (size_t) t->frames + f) * (N + 1)], m, norm, true);
            for (size_t i = 0; i < N; ++i) pk = std::max (pk, std::abs (t->d[f * (N + 1) + i]));
        }
        for (auto& x : t->d) x /= pk; t->raw = std::move (cycles); return t;
    }
};
inline float rd (const float* w, float ph) { float x = ph * Tables::size; int i = (int) x; return w[i] + (x - i) * (w[i + 1] - w[i]); }
struct Rng { uint32_t s = 0x9e3779b9u; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * 4.6566129e-10f; } float uni() { return next() * 0.5f + 0.5f; } };
} // namespace osmia
#include "Kernel.h"
namespace osmia
{

//==============================================================================
struct Sample { std::vector<float> data, right; double rate = 48000; std::string name; bool stereo() const { return ! right.empty() && right.size() == data.size(); } };      // right leer = mono

// Eingebautes Ausgangsmaterial fuer Particle: 6 s langsam wandernde Obertoene auf A2 (220 Hz)
inline std::shared_ptr<const Sample> builtInSample()
{
    static const std::shared_ptr<const Sample> s = []
    {
        auto r = std::make_shared<Sample>(); r->name = "Intern"; r->data.resize (6 * 48000);
        float pk = 0;
        for (size_t i = 0; i < r->data.size(); ++i)
        {
            float t = (float) i / 48000.0f, v = 0;
            for (int k = 1; k <= 14; ++k) v += std::sin (kTwoPi * std::fmod (220.0f * k * t, 1.0f) + k * k) / std::pow ((float) k, 0.8f) * (0.5f + 0.5f * std::sin (t * (0.5f + 0.37f * k) + k * 1.9f));
            r->data[i] = v; pk = std::max (pk, std::abs (v));
        }
        for (auto& v : r->data) v /= pk;
        return r;
    }();
    return s;
}
// Ein Sample auf der Tastatur. la/lb: Schleife in Samples, beide 0 = ganzes Sample
struct Zone { std::shared_ptr<const Sample> s; int root = 57, lo = 0, hi = 127, vlo = 1, vhi = 127; double la = 0, lb = 0; };
struct SampleSet
{
    std::vector<Zone> z;
    int pick (int note, int vel, unsigned turn) const          // mehrere passende Zonen wechseln sich ab
    {
        int n = 0; for (auto& q : z) n += note >= q.lo && note <= q.hi && vel >= q.vlo && vel <= q.vhi; if (n == 0) return -1;
        int k = (int) (turn % (unsigned) n); for (size_t i = 0; i < z.size(); ++i) { auto& q = z[i]; if (note >= q.lo && note <= q.hi && vel >= q.vlo && vel <= q.vhi && k-- == 0) return (int) i; } return -1;
    }
};
inline std::shared_ptr<const SampleSet> builtInSet() { static const auto s = [] { auto r = std::make_shared<SampleSet>(); r->z.push_back ({ builtInSample() }); return std::shared_ptr<const SampleSet> (r); }(); return s; }


struct Env
{
    enum { idle, wait, att, dec, rel } st = idle; float v = 0, t = 0; bool gone = false;
    void on() { st = wait; t = 0; gone = false; }
    void off() { if (st != idle) { gone = true; st = rel; } }
    float step (const float* p, float dt)
    {
        const int loop = (int) p[eLoop];
        if (st == wait) { t += dt; if (t > p[eDly]) st = att; }
        switch (st)
        {
            // Gemessen: alle Phasen naehern sich mit 2^(-10 t / T) ihrem Ziel
            case att: v += (1 - v) * (1 - std::exp2 (-10 * dt / p[eA])); t += dt; if (t - p[eDly] >= p[eA]) { v = 1; st = dec; } break;
            case dec: v += (p[eS] - v) * (1 - std::exp2 (-10 * dt / p[eD])); if (loop && ! gone && std::abs (v - p[eS]) < 0.02f) { st = att; t = p[eDly]; } break;
            case rel: v += (-0.025f - v) * (1 - std::exp2 (-10 * dt / p[eR])); if (v < 1e-3f) { v = 0; st = idle; } break;
            case idle: v = 0; break;
            default: break;
        }
        return v;
    }
};

struct Lfo
{
    float ph = 0, held = 0, old = 0, age = 0;
    static float form (int shape, float q, float w, float now, float prev)     // auch fuers Display
    {
        const float d = 0.5f + 0.48f * w, b = q < d ? q * 0.5f / d : 0.5f + (q - d) * 0.5f / (1 - d);
        switch (shape) { case 0: return std::sin (kTwoPi * b); case 1: { const float z = b + 0.25f - std::floor (b + 0.25f); return 1 - 4 * std::abs (z - 0.5f); } case 2: return q < d ? 1.0f : -1.0f; case 3: return 1 - 2 * b; case 4: return 2 * b - 1;
                         default: { const float e = std::abs (w); return e < 0.01f || q > e ? now : prev + (now - prev) * q / e; } }
    }
    void go (const float* p, float dt, Rng& r, float bpm, double beat)       // beat < 0: Host steht
    {
        const float len = divBeats ((int) p[lDiv]); if (p[lSync] > 0.5f && p[lMode] > 0.5f && beat >= 0) { const double z = beat / len; const float n = (float) (z - std::floor (z)); if (n < ph - 0.5f || n > ph + 0.5f) { old = held; held = r.next(); } ph = n; age += dt; return; }
        ph += (p[lSync] > 0.5f ? bpm / 60 / len : p[lRate]) * dt; age += dt; if (ph >= 1) { ph -= std::floor (ph); old = held; held = r.next(); }
    }
    float out (const float* p, float t) const        // t = Zeit seit Notenanfang fuer Delay, Attack, Decay
    {
        float y = form ((int) p[lShape], ph, p[lWarp], held, old) * p[lAmt]; if (p[lPol] > 0.5f) y = 0.5f * (y + p[lAmt]); return y * swell (p, t);
    }
    static float swell (const float* p, float t) { t -= p[lDelay]; if (t < 0) return 0; float y = 1; if (p[lFade] > 0.001f) y *= std::min (1.0f, t / p[lFade]); if (p[lDecay] < 29.9f) y *= std::max (0.0f, 1 - std::max (0.0f, t - p[lFade]) / p[lDecay]); return y; }

    // Hoerbereich: ein Block Abtastwerte. Spruenge von Rechteck und Saegezahn werden geglaettet. dc = Mittelwert der Form, fuer FM ohne Verstimmung
    float dc = 0, dcW = 9; int dcS = -1;
    void fast (float* y, const float* p, float inc, Rng& r)
    {
        const int s = (int) p[lShape]; const float w = p[lWarp], d = 0.5f + 0.48f * w; inc = std::clamp (inc, 0.0f, 0.45f);
        if (s != dcS || w != dcW) { dcS = s; dcW = w; dc = 0; if (s < 5) { for (int i = 0; i < 128; ++i) dc += form (s, ((float) i + 0.5f) / 128, w, 0, 0); dc /= 128; } }
        auto blep = [inc] (float q) { if (q < inc) { const float t = q / inc; return t + t - t * t - 1; } if (q > 1 - inc) { const float t = (q - 1) / inc; return t * t + t + t + 1; } return 0.0f; };
        for (int i = 0; i < kBlock; ++i)
        {
            float v = form (s, ph, w, held, old); if (s == 2) { float q = ph - d; if (q < 0) q += 1; v += blep (ph) - blep (q); } else if (s == 3) v += blep (ph); else if (s == 4) v -= blep (ph);
            y[i] = p[lPol] > 0.5f ? 0.5f * (v + 1) : v; ph += inc; if (ph >= 1) { ph -= 1; old = held; held = r.next(); }
        }
    }
};

// Zwei gezeichnete Kurven, ueberblendet. Haelt je Stimme nur Phase, Rauschen und Glaettung.
struct Komplex
{
    float ph = 0, n = 0, tgt = 0, y = 0, age = 0, cnt = 0;
    static float curve (const float* pat, int c, int steps, float q, bool wrap)
    {
        const float x = std::clamp (q, 0.0f, 1.0f) * (float) (wrap ? steps : steps - 1); int i = (int) x; if (i >= steps) i = wrap ? 0 : steps - 1; const float a = pat[kx (c, i)], b = pat[kx (c, i + 1 < steps ? i + 1 : wrap ? 0 : i)], k = pat[kxb (c, i)]; float f = x - std::floor (x);
        if (k > 1.5f) return a; if (std::abs (k) > 0.01f) { const float e = std::exp2 (-3 * std::abs (k)); f = k > 0 ? std::pow (f, e) : 1 - std::pow (1 - f, e); } return a + f * (b - a);
    }
    static float shape (const float* p, const float* pat, float q)      // 0..1, auch fuers Display
    {
        const bool wrap = p[pKxMode] < 1.5f; const float d = 0.5f + 0.48f * p[pKxWarp], z = q < d ? q * 0.5f / d : 0.5f + (q - d) * 0.5f / (1 - d), bl = p[pKxBlend]; return (1 - bl) * curve (pat, 0, (int) p[pKxNA], z, wrap) + bl * curve (pat, 1, (int) p[pKxNB], z, wrap);
    }
    void start (const float* p, Rng& r) { const float f = p[pKxPhase]; ph = f > 0.999f ? r.uni() : f; age = cnt = 0; n = tgt = 0; fresh = true; } bool fresh = true;
    void go (const float* p, float dt, Rng& r, float bpm, double beat)
    {
        const float len = divBeats ((int) p[pKxDiv]), hz = p[pKxSync] > 0.5f ? bpm / 60 / len : p[pKxRate]; const int md = (int) p[pKxMode]; age += dt;
        if (md == 1 && p[pKxSync] > 0.5f && beat >= 0) { const double z = beat / len; ph = (float) (z - std::floor (z)); } else { ph += hz * dt; if (md == 2) ph = std::min (ph, 1.0f); else if (ph >= 1) ph -= std::floor (ph); }
        cnt -= dt * std::max (hz * 4, 0.05f); if (cnt <= 0) { cnt = 1; tgt = r.next(); } n += (tgt - n) * std::min (1.0f, dt * std::max (hz * 6, 0.1f));      // Entropy schiebt die Zeitachse
    }
    float out (const float* p, const float* pat, float dt, float t)
    {
        const bool ev = p[pKxMode] > 1.5f; float q = ph + p[pKxEntropy] * 0.5f * n; q = ev ? std::clamp (q, 0.0f, 1.0f) : q - std::floor (q); float v = shape (p, pat, q); if (! ev) v = 2 * v - 1;
        const float sl = p[pKxSlew], k = sl > 0.001f ? 1 - std::exp (-dt / (0.6f * sl * sl)) : 1; if (fresh) { y = v; fresh = false; } y += k * (v - y);
        t -= p[pKxDelay]; if (t < 0) return 0; const float e = p[pKxEnv], T = 10 * e * e; return y * p[pKxAmt] * (e < 0.01f ? 1.0f : t < T ? t / T : std::max (0.0f, 2 - t / T));      // Envelope: gleich lang ein- und ausblenden
    }
};

struct Svf
{
    float s1 = 0, s2 = 0;
    void reset() { s1 = s2 = 0; }
    float run (float x, float g, float k, int type)
    {
        const float a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2, v3 = x - s2;
        const float v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2 * v1 - s1; s2 = 2 * v2 - s2;
        return type == 5 ? v1 : type == 2 ? k * v1 :      // 5: Bandpass des Dual Filters, am Geraet ohne Pegelausgleich
               type == 3 ? x - k * v1 - v2 : type == 4 ? x - k * v1 : v2;
    }
};

inline float cutKnob (float x) { return std::exp2 (14.05f - x * (0.42f + 9.2f * x)); }                      // HighCut, gemessen an Resonator und Delay
constexpr float kUnit = 0.504f;                                // Amplitude eines Saegezahns bei vollem Pegel, Bezug aller Messungen
// Drive-Kurven des Digital Formers, an einem Saegezahn vermessen. PNP, Tube, Diode und Cuff treffen die Aufnahme gut, PickUp und Crunch bei hohem Amount nur ungefaehr.
inline float driveCurve (int model, float amount, float x)
{
    static const float G[6][5] = { { 0.87f, 2.61f, 12, 30, 55 }, { 2, 6.6f, 30, 80, 140 }, { 2.4f, 6.3f, 15, 97, 200 }, { 0.83f, 1.59f, 7.6f, 25, 45 }, { 1.2f, 12.9f, 50.7f, 195, 750 }, { 3.2f, 9.4f, 18, 30, 50 } };
    const float q = std::clamp (amount * 5 - 1, 0.0f, 4.0f); const int i = std::min (3, (int) q); const float g = G[model][i] * std::pow (G[model][i + 1] / G[model][i], q - (float) i), u = x / kUnit; float y;
    switch (model)
    {
        case 0: { const float v = std::max (0.0f, 1 - g * std::abs (u) / 1.31f), w = std::clamp (amount * 5 - 1, 0.0f, 1.0f), b = w * w * (3 - 2 * w); y = std::copysign (0.655f * (1 - v * v), u); return x * (1 - 0.8f * amount) * (1 - b) + b * y * kUnit; }     // Parabel bis zur Grenze, bis 20 % Amount fast sauber (Messung 6)
        case 1: y = 0.68f * (std::tanh (g * u / 0.68f - 1) + 0.76159f); break;
        case 2: { const float z = g * u + 1.5f; y = 0.46154f - 1.5f / (1 + z * z); break; }
        case 3: y = 0.68f * (std::tanh (g * u / 0.68f - 0.2f) + 0.19738f); break;
        case 4: y = 0.35f * std::sin (g * u); break;
        default: y = 0.63f * std::tanh (g * (u < 0 ? -1.0f : 1.0f) * std::pow (std::abs (u) + 1e-9f, 0.9f) / 0.63f);
    }
    const float wet = std::min (1.0f, amount * 8); return x + wet * (y * kUnit - x);
}

//==============================================================================
// Modulation im Hoerbereich, je ein Wert pro Abtastwert. Leere Zeiger: keine. pitch = Faktor auf die Frequenz (auch negativ), top = sein groesster Betrag
struct Fast { const float *pitch = nullptr, *mac = nullptr, *gain = nullptr, *pan = nullptr; float top = 1, span = 0; };
struct Osc
{
    static constexpr int kGrains = 16, kModes = 32; static constexpr float kKernGain = 1.17f;      // gegen den Saegezahn aus Messung 3 abgeglichen
    std::array<float, kUni> ph {}, last {}, jit {}; Kernels ker;
    struct Grain { double pos = 0; float inc = 0, age = 0, dur = 0, l = 0, r = 0; bool on = false; };
    std::array<Grain, kGrains> gr {}; float spawn = 1;
    std::array<float, kModes> y1 {}, y2 {}, wo {}, ro {}; float exc = 0, repT = 0; int rep = 0; Rng hit;
    Svf nz[2]; float pk[2][3] {}, png = 0, var = 0; int lane = 0; std::array<float, kUni> held {}, clk {}, dcq {}; float rise = 0, lim = 0, hitT = 0; double spos = 0; bool sfresh = true; int zone = 0;
    float gL = 0, gR = 0, trav = 0;

    void prepare() { for (auto& b : dlb) b.assign (8192, 0); dlm = dlp = 0; }
    void start (Rng& r, const float* p)
    {
        const bool wf = (int) p[oMode] == mWaveform, rst = p[oRst] > 0.5f; const float first = wf ? (rst ? 0 : r.uni()) : p[oPhase] > 0.999f ? r.uni() : p[oPhase];     // Phase ganz aufgedreht: frei laufend
        for (size_t u = 0; u < kUni; ++u) { ph[u] = u && ! (wf && rst) ? r.uni() : first; last[u] = jit[u] = held[u] = dcq[u] = 0; clk[u] = 1; }
        rise = lim = hitT = 0; sfresh = true;
        ker.start (r); if (dlm > 0) for (auto& b : dlb) std::fill (b.begin(), b.end(), 0.0f); dlm = dlp = 0;
        for (auto& g : gr) g.on = false;
        spawn = 1; y1.fill (0); y2.fill (0); wo.fill (0); exc = 1; hit = Rng(); repT = 0; rep = 0; gL = gR = trav = 0; nz[0].reset(); nz[1].reset();
    }

    // Wellenform mit Warp, wie sie klingt und wie das Display sie zeichnet. sh: 0 Saw, 1 Sine, 2 Triangle, 3 Square
    static float shape (int sh, float q, float warp, int mip)
    {
        auto& T = Tables::get(); q -= std::floor (q); q = std::min (q, 0.9999999f);
        if (sh == 0 || sh == 3) { const float d = sh ? 0.03f + 0.94f * warp : 0.5f, a = sh ? -1.0f : 0.98f * (1 - 2 * warp); float q2 = q + d; if (q2 >= 1) q2 -= 1; return rd (T.bas (mip, 2), q) + a * rd (T.bas (mip, 2), std::min (q2, 0.9999999f)); }
        const float d = 0.04f + 0.92f * warp; return rd (T.bas (mip, sh == 1 ? 0 : 1), std::min (0.9999999f, q < d ? q * 0.5f / d : 0.5f + (q - d) * 0.5f / (1 - d)));
    }
    // Wavetable-Welle an Stelle q. s verschiebt die Obertoene, ohne die Tonhoehe zu aendern (zwei ueberblendete Fenster je Periode)
    // Gemessen (Messung 6): halbe Fensterbreite in Perioden = 1 / (s + Brilliance * (1 - s)), ohne Brilliance also zwei Perioden der verschobenen Welle. pos ueber 1 blendet zurueck zur ersten Welle (Wrap).
    static float spectrumOct (float x) { const float w = 2 * x - 1; return 5 * w * w * w; }                  // Spectrum in Oktaven, gemessen
    static float wt (const Tables::Wave& T, int m, float pos, float bend, float s, float q, float bril = 0)
    {
        const float x = pos * (float) (T.frames - 1); const int f = std::clamp ((int) x, 0, pos > 1.00001f ? T.frames - 1 : T.frames - 2); const float fr = x - (float) f, d = 0.5f - 0.44f * bend; const float *w0 = T.at (m, f), *w1 = T.at (m, f + 1 == T.frames ? 0 : f + 1);
        auto r = [&] (float z) { z -= std::floor (z); z = z < d ? z * 0.5f / d : 0.5f + (z - d) * 0.5f / (1 - d); z = std::min (z, 0.9999999f); const float a = rd (w0, z); return a + fr * (rd (w1, z) - a); };
        if (std::abs (s - 1) < 0.003f) return r (q);
        const float len = s > 1 ? 1 / (s + bril * (1 - s)) : 1; auto grain = [&] (float z) { if (std::abs (z) >= len) return 0.0f; const float c = std::cos (0.5f * kPi * z / len); return c * c * r (z * s); };
        return grain (q) + grain (q - 1);
    }

    std::vector<float> dlb[2]; size_t dlw = 0; float dlp = 0, dlm = 0;      // Resonator: Frequenzhub ueber eine bewegte Verzoegerung
    void bendDelay (float* l, float* r, const Fast& z, float sr)
    {
        if (dlb[0].empty()) return; const float to = std::min (z.span + 3, 4000.0f), leak = 1 - 20 / sr; if (dlm == 0) dlm = to;      // die Mitte folgt dem Hub langsam, damit sich die Tonhoehe nicht verzieht
        for (int i = 0; i < kBlock; ++i)
        {
            dlm += std::clamp (to - dlm, -0.02f, 0.02f); const float mid = dlm; dlb[0][dlw] = l[i]; dlb[1][dlw] = r[i]; dlp = std::clamp ((dlp + 1 - z.pitch[i]) * leak, -mid + 2, mid); const float x = (float) dlw - (mid + dlp); const float fl = std::floor (x), t = x - fl; const size_t k = (size_t) ((int) fl + 16384);
            auto rdl = [&] (const std::vector<float>& b) { const float a = b[(k - 1) & 8191], c = b[k & 8191], e = b[(k + 1) & 8191], g = b[(k + 2) & 8191]; return c + 0.5f * t * (e - a + t * (2 * a - 5 * c + 4 * e - g + t * (3 * (c - e) + g - a))); };
            l[i] = rdl (dlb[0]); r[i] = rdl (dlb[1]); dlw = (dlw + 1) & 8191;
        }
    }

    // m = die fuenf Klangregler nach Modulation
    void render (float* L, float* R, const float* p, const float* m, float level, float panPos, float hz, float sr, const Tables::Wave& tab, const Tables::Wave& own, const Zone* zn, Rng& rng, const float* K, float note, float vel, bool gate, const Fast& z = {})
    {
        const float pan = (std::clamp (panPos, -1.0f, 1.0f) + 1) * 0.25f * kPi, tL = level * std::cos (pan) * 1.2f, tR = level * std::sin (pan) * 1.2f;
        if (tL + tR + gL + gR < 1e-5f) { gL = tL; gR = tR; return; }
        float bl[kBlock] = {}, br[kBlock] = {};
        switch ((int) p[oMode])
        {
            case mWaveform: waveform (bl, br, p, m, hz, sr, p[oSpread], rng, z); break;
            case mParticle: if (zn) particles (bl, br, p, m, p[oWarp], hz, sr, p[oSpread], *zn, rng, z.pitch); break;
            case mResonator: resonator (bl, br, p, m, hz, sr, p[oSpread], zn, rng); if (z.pitch) bendDelay (bl, br, z, sr); break;
            case mKernel: { ker.own = own; float a[kBlock] = {}, b[kBlock] = {}; ker.render (a, b, kBlock, K, m, hz, sr, (int) p[oUnison], detuneCents (p[oDetune]), p[oSpread], note, vel, gate, false, rng, z.pitch); for (int i = 0; i < kBlock; ++i) { bl[i] += a[i] * kKernGain; br[i] += b[i] * kKernGain; } break; }
            default:
            {
                const int uni = (int) p[oUnison]; const float norm = 1.414f / std::sqrt ((float) uni);
                for (int u = 0; u < uni; ++u)
                {
                    const float x = uni > 1 ? 2.0f * (float) u / (float) (uni - 1) - 1 : 0, inc = std::min (0.45f, hz * std::exp2 (x * detuneCents (p[oDetune]) * 0.5f / 1200) / sr);
                    const float sp = (x * p[oSpread] + 1) * 0.25f * kPi, ul = std::cos (sp) * norm, ur = std::sin (sp) * norm; float o[kBlock];
                    wavetable (o, (size_t) u, inc, tab, p, m, std::exp2 (spectrumOct (m[1]) + (p[oKtrk] - 1) * (note - 60) / 12), sr, rng, z);
                    for (int i = 0; i < kBlock; ++i) { bl[i] += o[i] * ul; br[i] += o[i] * ur; }
                }
            }
        }
        const float dL = (tL - gL) / kBlock, dR = (tR - gR) / kBlock;
        if (z.gain) for (int i = 0; i < kBlock; ++i) { bl[i] *= z.gain[i]; br[i] *= z.gain[i]; }
        if (z.pan) { for (int i = 0; i < kBlock; ++i) { const float a = (std::clamp (panPos + z.pan[i], -1.0f, 1.0f) + 1) * 0.25f * kPi, g = level * 1.2f; L[i] += bl[i] * g * std::cos (a); R[i] += br[i] * g * std::sin (a); } gL = tL; gR = tR; return; }
        for (int i = 0; i < kBlock; ++i) { gL += dL; gR += dR; L[i] += bl[i] * gL; R[i] += br[i] * gR; }
    }

private:
    // Stufenhoehe von Reduce und Truncate, bezogen auf eine voll ausgesteuerte Welle, gemessen: beide runden Werte, nur mit anderem Nullpunkt
    static constexpr float kWtRef = 1.2f * kUnit;             // Vollpegel der Wavetable gegen den Saegezahn
    static float quantStep (float x, bool trunc) { static const float S[2][6] = { { 0.004f, 0.0118f, 0.0233f, 0.0616f, 0.246f, 1.38f }, { 0.004f, 0.0238f, 0.0667f, 0.1165f, 0.257f, 0.688f } }; const float* T = S[trunc]; const float q = std::clamp (x, 0.0f, 1.0f) * 5; const int i = std::min (4, (int) q); return T[i] * std::pow (T[i + 1] / T[i], q - (float) i); }
    void wavetable (float* o, size_t u, float inc, const Tables::Wave& table, const float* p, const float* m, float s, float sr, Rng& rng, const Fast& fz)
    {
        const int qual = (int) p[oQual], fx = m[2] > 0.001f ? (int) p[oFx] : 1; const float qs = quantStep (m[2], fx == 4), dck = 1 - std::exp (-kTwoPi * 10 / sr); const float bend = p[oWarp], bril = p[oBril]; s = std::clamp (s, 0.03f, 32.0f);
        const float nzA = m[3] * m[3], a = 1 - std::exp (-kTwoPi * 2500 / sr);
        const int mip = qual == 3 ? 0 : Tables::mipFor (std::min (0.49f, inc * fz.top) * std::max (1.0f, s) * (1 + 2 * bend)); float& q = ph[u];
        const float tick = qual == 2 ? std::min (1.0f, 9000 / sr) : 1;                                               // Harsh: fester, zu langsamer Takt, erzeugt unharmonische Anteile
        for (int i = 0; i < kBlock; ++i)
        {
            float z = q; if (nzA > 1e-5f) { jit[u] += a * (rng.next() - jit[u]); z += jit[u] * nzA * 0.6f; z -= std::floor (z); }
            if (qual == 1) z = std::floor (z * 128) / 128;
            float v; const float at = fz.mac ? std::clamp (m[0] + fz.mac[i], 0.0f, 1.0f) : m[0];
            if (tick < 0.999f) { clk[u] += tick; if (clk[u] >= 1) { clk[u] -= std::floor (clk[u]); held[u] = wt (table, mip, at, bend, s, z, bril); } v = held[u]; } else v = wt (table, mip, at, bend, s, z, bril);
            if (qual == 1) v = std::round (v * 100) / 100;                                                              // Legacy: 128 Stuetzstellen, rund 8 Bit
            switch (fx) { case 0: v = driveCurve (0, m[2], v * kWtRef) * (0.7f / kWtRef); break; case 2: v = std::clamp (v * (1 + 7 * m[2]), -1.0f, 1.0f) * 0.7f / (1 + 0.5f * m[2]); break; case 3: v = std::trunc (v / qs + 0.5f) * qs * 0.7f; dcq[u] += dck * (v - dcq[u]); v -= dcq[u]; break; case 4: v = std::trunc (v / qs) * qs * 0.7f; break; default: v *= 0.7f; }
            o[i] = v; if (fz.pitch) { q += inc * fz.pitch[i]; q -= std::floor (q); } else { q += inc; if (q >= 1) q -= 1; }
        }
    }
    void waveform (float* l, float* r, const float* p, const float* m, float hz, float sr, float spread, Rng& rng, const Fast& fz)
    {
        const int s0 = shapeOf (m[0]); const float count = 1 + 7 * m[1], ratio = syncRatio (m[4]), warp = m[2];
        if (s0 < 4)
        {
            float sum = 0; for (int u = 0; u < kUni; ++u) { const float w = std::clamp (count - (float) u, 0.0f, 1.0f); sum += w * w; }
            const float norm = 1.414f * 0.7f / std::sqrt (sum);
            for (int u = 0; u < kUni; ++u)
            {
                const float w = std::clamp (count - (float) u, 0.0f, 1.0f); if (w <= 0) break;
                const float pos = u == 0 ? 0 : ((u & 1) ? 1.0f : -1.0f) * (float) ((u + 1) / 2) / 4, inc = std::min (0.45f, hz * std::exp2 (pos * detuneCents (m[3]) / 1200 + p[oSt1 + (u & 3)] / 12) / sr);
                const float sp = (pos * spread + 1) * 0.25f * kPi, ul = std::cos (sp) * norm * w, ur = std::sin (sp) * norm * w; float& q = ph[(size_t) u];
                const int mip = Tables::mipFor (std::min (0.49f, inc * fz.top) * ratio), mb = Tables::mipFor (std::min (0.49f, inc * fz.top) * ratio * (1 + 3 * std::abs (2 * warp - 1)));
                auto f = [&] (float z) { return shape (s0, z, warp, s0 == 1 || s0 == 2 ? mb : mip); };
                const bool sync = ratio > 1.001f; const float jump = sync ? f (0) - f (ratio) : 0;
                if (fz.pitch || fz.mac)
                {
                    for (int i = 0; i < kBlock; ++i)
                    {
                        const float w = fz.mac ? std::clamp (warp + fz.mac[i], 0.0f, 1.0f) : warp, dq = inc * (fz.pitch ? fz.pitch[i] : 1), ad = std::max (1e-6f, std::abs (dq)); auto fw = [&] (float x) { return shape (s0, x, w, s0 == 1 || s0 == 2 || fz.mac ? mb : mip); };
                        float v = fw (q * ratio); if (sync) { const float j = (fw (0) - fw (ratio)) * (dq < 0 ? -1.0f : 1.0f), z = dq < 0 ? 1 - q : q; if (z < ad) { const float t = z / ad; v += 0.5f * j * (t + t - t * t - 1); } else if (z > 1 - ad) { const float t = (z - 1) / ad; v += 0.5f * j * (t * t + t + t + 1); } }
                        l[i] += v * ul; r[i] += v * ur; q += dq; q -= std::floor (q); if (q >= 1) q = 0;
                    }
                    continue;
                }
                for (int i = 0; i < kBlock; ++i)
                {
                    float v = f (q * ratio);
                    if (sync) { if (q < inc) { const float t = q / inc; v += 0.5f * jump * (t + t - t * t - 1); } else if (q > 1 - inc) { const float t = (q - 1) / inc; v += 0.5f * jump * (t * t + t + t + 1); } }   // Sprung beim Sync glaetten
                    l[i] += v * ul; r[i] += v * ur; q += inc; if (q >= 1) q -= 1;
                }
            }
        }
        else if (s0 < 6)
        {
            const float white = s0 == 5 ? 1 : 0, fc = warp < 0.5f ? 200 * std::pow (90.0f, warp * 2) : std::clamp (hz, 20.0f, 0.4f * sr), g = std::tan (kPi * std::min (fc, 0.45f * sr) / sr), mix = std::abs (2 * warp - 1);
            for (int c = 0; c < 2; ++c) { float* d = c ? r : l; for (int i = 0; i < kBlock; ++i)
            {
                const float w = rng.next(); auto* b = pk[c]; b[0] = 0.99765f * b[0] + w * 0.099046f; b[1] = 0.963f * b[1] + w * 0.2965164f; b[2] = 0.57f * b[2] + w * 1.0526913f; const float pink = (b[0] + b[1] + b[2] + w * 0.1848f) * 0.14f;
                const float n = pink + white * (w * 0.95f - pink), y = warp < 0.5f ? nz[c].run (n, g, 1.4f, 0) : nz[c].run (n, g, 0.04f, 2) * 6; d[i] += (n + mix * (y - n)) * 0.8f;
            } }
        }
        else        // Pings: zufaellig angeschlagene Resonanzen. Geiger: vereinzelte kurze Knackser, Warp regelt die Dichte
        {
            const bool ping = s0 == 6; const float rate = ping ? 14.0f : 3 * std::pow (400.0f, warp), dec = std::exp (-1 / ((ping ? 0.0012f : 0.0006f) * sr));
            if (rng.uni() < rate * kBlock / sr) { png = 0.6f + 0.4f * rng.uni(); if (ping) last[0] = hz * (1 + std::floor (rng.uni() * 1.99f * (1 + 6 * warp))); }
            const float g = std::tan (kPi * std::clamp (last[0], 30.0f, 0.4f * sr) / sr), k = 0.09f - 0.07f * warp;
            for (int i = 0; i < kBlock; ++i) { const float n = rng.next() * png; png *= dec; const float y = ping ? nz[0].run (n, g, k, 2) * 7 : n * 1.6f; l[i] += y; r[i] += y; }
        }
    }
    static float spreadLane (int lane, float count) { const int n = std::max (2, (int) (count + 0.5f)); return 2 * (float) (lane % n) / (float) (n - 1) - 1; }
    // Normale Wiedergabe ohne Koerner, Position ist der Startpunkt. Loop blendet das Ende weich in den Anfang.
    static float hermite (const std::vector<float>& d, double z) { const auto k = (size_t) z; const float t = (float) (z - (double) k), a = d[k ? k - 1 : 0], b = d[k], c = d[k + 1], e = d[k + 2]; return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - e + t * (3 * (b - c) + e - a))); }
    // Stereo-Regler in Grundstellung: volle Breite
    void sampler (float* l, float* r, float start, double inc, bool loop, float spread, const Zone& zn, const float* fm = nullptr)
    {
        const auto& d = zn.s->data; const bool two = zn.s->stereo(); const float width = std::min (1.0f, spread / 0.6f);
        if (d.size() < 64) return; const double N = (double) d.size() - 3; double A = 0, B = N; if (loop && zn.lb > zn.la + 8) { A = std::min (zn.la, N - 16); B = std::min (zn.lb, N); }
        const bool own = A > 0 || B < N; const double xf = own ? std::min (std::min (0.005 * zn.s->rate, (B - A) * 0.25), A) : std::min (0.02 * zn.s->rate, N * 0.25);      // eigene Schleife: kurz blenden, mit dem Material vor dem Anfang
        if (sfresh) { spos = start * N * 0.98; sfresh = false; for (auto& g : gr) g.on = false; }
        for (int i = 0; i < kBlock; ++i)
        {
            if (spos >= B) { if (! loop) return; const double a = own ? A : xf; spos = a + std::fmod (spos - B, B - a); }
            auto read = [&] (const std::vector<float>& b) { float v = hermite (b, spos); if (const double e = B - xf; spos > e && xf > 1) { const float w = (float) ((spos - e) / xf); v = loop ? v + w * (hermite (b, (own ? A - xf : 0) + spos - e) - v) : v * (1 - w); } return v * 0.6f; };
            if (two) { const float a = read (d), b = read (zn.s->right), m = 0.5f * (a + b), z = 0.5f * (a - b) * width; l[i] += m + z; r[i] += m - z; } else { const float v = read (d); l[i] += v; r[i] += v; } spos = fm ? std::max (0.0, spos + inc * fm[i]) : spos + inc;
        }
    }
    static float rootHz (const Zone& z) { return 440.0f * std::exp2 (((float) z.root - 69) / 12); }
    void particles (float* l, float* r, const float* p, const float* m, float jitter, float hz, float sr, float spread, const Zone& zn, Rng& rng, const float* fm = nullptr)
    {
        const auto& s = *zn.s; const float root = rootHz (zn); const bool two = s.stereo();
        const double N = (double) s.data.size(); if (N < 64) return;
        const int sm = (int) p[oSmpM], pm = (int) p[oPitM]; if (sm) { sampler (l, r, m[0], hz / root * s.rate / sr, sm == 2, spread, zn, fm); return; }
        const float dur = 0.012f * std::pow (250.0f / 12, m[2]) * sr, count = 1 + 7 * m[1], lev = 1.1f / std::sqrt (0.6f + 0.4f * count);
        float ra = std::max (0.02f, 2 * p[oGAtk]), rd_ = std::max (0.02f, 2 * p[oGDec]); if (const float t = ra + rd_; t > 1) { ra /= t; rd_ /= t; }      // Grundstellung .25/.25: durchgehend gewoelbt
        for (int i = 0; i < kBlock; ++i)
        {
            spawn += count / dur;
            if (spawn >= 1)
            {
                spawn = rng.uni() * 0.25f * jitter;
                for (auto& g : gr) if (! g.on)
                {
                    g.on = true; g.age = 0; g.dur = std::max (8.0f, dur * p[oGate]); g.inc = (float) (hz / root * s.rate / sr * std::exp2 (pm >= 3 ? p[oMap + (pm == 4 ? (int) (rng.uni() * 0.9999f * (float) (1 + (int) (5.99f * m[3]))) : lane % (1 + (int) (5.99f * m[3])))] / 12 : pm == 2 ? 2 * rng.next() * m[3] * m[3] : pm == 1 ? spreadLane (lane, count) * 3 * m[3] * m[3] : ((float) (lane & 7) - 3.5f) / 3.5f * m[3] * m[3]));
                    g.pos = std::clamp ((double) m[0] + rng.next() * (0.002 + 0.25 * jitter * jitter), 0.0, 1.0) * std::max (0.0, N - 2 - dur * g.inc);
                    const float pn = (((lane & 1) ? 1.0f : -1.0f) * (0.4f + 0.6f * rng.uni()) * spread + 1) * 0.25f * kPi; g.l = std::cos (pn); g.r = std::sin (pn); ++lane; break;
                }
            }
            for (auto& g : gr) if (g.on)
            {
                const size_t k = (size_t) g.pos; if (g.age >= g.dur || k + 1 >= s.data.size()) { g.on = false; continue; }
                const float fr = (float) (g.pos - (double) k), u = std::min (std::min (g.age / (ra * g.dur), (g.dur - g.age) / (rd_ * g.dur)), 1.0f), x = 1 - u, w = (1 - x * x) * (1 - x * x), v = (s.data[k] + fr * (s.data[k + 1] - s.data[k])) * w * lev;
                l[i] += v * g.l; r[i] += (two ? (s.right[k] + fr * (s.right[k + 1] - s.right[k])) * w * lev : v) * g.r; g.pos = fm ? std::max (0.0, g.pos + g.inc * fm[i]) : g.pos + g.inc; g.age += 1;
            }
        }
    }
    void resonator (float* l, float* r, const float* p, const float* m, float hz, float sr, float spread, const Zone* zn, Rng& rng)
    {
        const bool smp = p[oExc] > 0.5f; const float tb = smp ? 0.01f * std::pow (400.0f, m[2]) : 0.0005f * std::pow (4000.0f, m[2]), ec = std::exp (-1 / (tb * sr)), amp = std::min (3.0f, std::sqrt (0.004f / tb)) * 1.2f, bow = smp ? 1 : std::min (1.0f, p[oAtk] * 20); float in[kBlock];
        const float gap = std::clamp (0.11f * std::exp2 (4 * (p[oDcy] - 0.1f) - 0.5f * p[oAcc] * (float) rep), 0.012f, 4.0f), up = p[oAtk] > 0.001f ? 1 - std::exp (-1 / (0.6f * p[oAtk] * p[oAtk] * sr)) : 1;
        repT += kBlock / sr; if (repT > gap && rep < (int) (15.99f * m[1])) { repT -= gap; ++rep; exc = std::pow (0.86f, (float) rep); hit = Rng(); rise = hitT = 0; sfresh = true; }     // jeder Anschlag regt gleich an, wie beim Original
        (void) rng; const double inc = smp && zn ? hz / rootHz (*zn) * zn->s->rate / sr : 0, N = smp && zn ? (double) zn->s->data.size() - 3 : 0;      // Sample als Anreger laeuft mit der Tonhoehe mit, Exciter ganz auf laesst es ausklingen
        if (sfresh) { spos = 0; sfresh = false; } const float relax = std::exp (-1 / (0.3f * sr)), ea = smp && m[2] > 0.98f ? 1 : ec;
        for (auto& x : in)
        {
            rise += up * (1 - rise); float n; if (smp) { n = spos < N ? (zn->s->stereo() ? 0.5f * (hermite (zn->s->data, spos) + hermite (zn->s->right, spos)) : hermite (zn->s->data, spos)) : 0; spos += inc; } else n = hit.next();
            if (smp) x = n * exc * 0.8f * kOldExc * rise;
            else        // Impuls, der mit Exciter in ein 100 ms langes Rauschen uebergeht (gemessen). Mit Attack ein laenger angeregter, gestrichener Ton (geschaetzt)
            {
                const float e = m[2], f = std::max (0.0f, 1 - hitT * 10); const bool first = hitT == 0; hitT += 1 / sr;
                x = n * exc * amp * kOldExc * rise * bow + (1 - bow) * std::pow (0.86f, (float) rep) * ((first ? (1 - e) * kImp : 0.0f) + n * e * kImpNoise * std::sqrt (48000 / sr) * f * std::sqrt (f));
            }
             if (rise > 0.6f || up == 1) exc *= ea;
        }
        const int cm = (int) p[oColM]; const float sp = 2 * m[3] - 1, base = stretchBase (sp), md = p[oColM] > 0.5f ? 0.81f : 1.0f, qe = qCurve (p[oQCur]), sk = p[oSkew], boost = 8 * p[oF0], h0 = 1 / cutHz (p[oHiC]), mute = std::min (1.0f, (1 - p[oHiC]) * 50), rate = 0.11513f * dampRate (m[4]) / sr;
        for (int k0 = 0; k0 < kModes; ++k0)
        {
            const float k = (float) (k0 + 1), f = hz * partialPos (k, sp, base, (int) p[oSprM]); if (f > 0.45f * sr) break;
            const float w = kTwoPi * f / sr, z = (float) k0, rr = std::exp (-std::min (3.0f, rate * std::exp (qe * z / (1 + 0.0325f * z)))), c1 = 2 * rr * std::cos (w), c2 = -rr * rr;
            const float g = std::sin (w) * mute * (md * (1 + sk * sk) / (1 + 2 * sk * sk * z) * tone (k0 + 1, m[0], cm) + (k0 ? 0 : boost)) / std::sqrt (1 + f * f * h0 * h0) * kReso, pn = ((k0 & 1 ? 1.0f : -1.0f) * (k0 ? spread : 0) + 1) * 0.25f * kPi, pl = std::cos (pn), pr = std::sin (pn);
            float &a = y1[(size_t) k0], &b = y2[(size_t) k0], &was = wo[(size_t) k0], &rw = ro[(size_t) k0];
            if (was > 0 && w != was) { const float s = (b * rw - a * std::cos (was)) / std::sin (was); b = (a * std::cos (w) + s * std::sin (w)) / rr; }      // neue Frequenz: Schwingung mit gleicher Staerke weiterfuehren, sonst schaukelt sie sich auf
            was = w; rw = rr;
            for (int i = 0; i < kBlock; ++i) { const float y = c1 * a + c2 * b + in[i] * g; b = a; a = y; l[i] += y * pl; r[i] += y * pr; }
        }
        if (smp) for (int i = 0; i < kBlock; ++i) { const float a = std::max (std::abs (l[i]), std::abs (r[i])); lim = std::max (a, lim * relax); const float d = lim > 0.35f ? 0.35f * std::pow (lim / 0.35f, 0.25f) / lim : 1; l[i] *= d; r[i] *= d; }      // anhaltende Toene schaukeln sich in den Resonanzen auf, hier abfangen
    }
public:
    static constexpr float kReso = 0.16f, kImp = 1.0f, kImpNoise = 0.052f, kOldExc = 0.32f;      // Pegel gegen Wavetable und Saegezahn abgeglichen
    // Alles Folgende gemessen (Messung 2 und 6). Stretch: Teilton n liegt bei 1 + (n - 1) * b^n mit b = 1 + s^3 / 2.
    static float stretchBase (float s) { return 1 + 0.5f * s * s * s; }
    // Stiffness: die Abweichung waechst mit n^2, links nach unten und mit einem Versatz ab dem zweiten Teilton
    static float partialPos (float n, float s, float base, int mode) { if (n < 1.5f || std::abs (s) < 0.004f) return n; if (mode == 0) return 1 + (n - 1) * std::pow (base, n); const float c = 1.885e-4f * s * s * (n * n - 1); return s > 0 ? n * (1 + c) : n * (1 - c - 0.024f * s); }
    static float cutHz (float x) { return cutKnob (x); }
    // Abklingen in dB/s: Q legt den ersten Teilton fest, Q Curve den Zuwachs nach oben (1 = alle gleich)
    static float dampRate (float q) { const float d = 0.68f - q; return 5.2f * std::exp (d * (11.75f + d * (10.2f + d * -1.0f))); }
    static float qCurve (float c) { return 1.04f * (1 - c) * (1 + c * (1.053f * c - 1.863f)); }
    // Timbre-Modi, bezogen auf Timbre 0
    static float tone (int n, float t, int mode)
    {
        const float z = (float) (n - 1); t = std::clamp (t, 0.0f, 1.0f);
        switch (mode)
        {
            case 1: { const float c = std::cos (0.5f * kPi * z * t); return c * c; }                                              // Sin Mod
            case 2: return n & 1 ? 1.0f : 1 - t;                                                                                    // Saw-Square
            case 3: return std::max (0.0f, 1 - z * (1 - t) * (1 - t));                                                             // Sin-Saw
            case 4: return (n - 1) % (1 + (int) (t * 6 + 0.001f)) ? 0.0f : 1.0f;                                                      // Modulo
            default: { const float c = std::sin (0.5f * kPi * z * t); return 1 / std::sqrt (1 + 80 * c * c); }                    // Peak Mod: Kamm mit Rueckkopplung 0,8
        }
    }
};

//==============================================================================
// Reglerstellungen aus Versionen vor 0.16 auf die gemessenen Gesetze umrechnen: Spectrum, FX-Drive der Wavetable, Drive-Effekt
inline float oldSpectrum (float x) { const float w = 2 * x - 1; return std::abs (w) < 1e-6f ? 0.5f : 0.5f + 0.5f * std::copysign (std::cbrt (std::abs (w) * 0.5f), w); }
inline float oldWaveDrive (float m) { return m < 0.02f ? m : std::clamp (0.4f + 0.2f * std::log ((1 + 14 * m * m) / 3.17f) / 1.526f, 0.05f, 1.0f); }
// Dasselbe fuer die Effekte aus Versionen vor 0.17. Zahlen: alte Voreinstellung und Umrechnung
inline float mixOf (float ratio) { return 2 / kPi * std::atan (ratio); }                                  // Dry/Wet bei gleicher Leistung aus dem Verhaeltnis Effekt zu Original
inline float oldFade (float m) { return m > 0.999f ? 1 : mixOf (m / (1 - m)); }
inline float delayLow (float x) { return 25000 * x * x * x; }                  // gemessen: 0,15 = 88 Hz, 0,6 = 5400 Hz
inline float flangerSweep (float x) { return 31.6f * x * x * x * x; }           // ms, gemessen: Depth zieht von der Mittenzeit nur nach oben
constexpr float kCompRef = 9.96f;       // dB: 0 dB Threshold liegt 9 dB ueber einem vollen Sinus
constexpr float kReverbGain = 3.16f;    // Hall gegen Original bei Gain 1 und kurzer Zeit
inline float reverbLevel (float x) { static const float D[5] = { 1, -1, -5.5f, -6.5f, -6.5f }; const float u = std::clamp (x, 0.0f, 1.0f) * 4; const int i = std::min (3, (int) u); return kReverbGain * std::pow (10.0f, (D[i] + (u - (float) i) * (D[i + 1] - D[i])) / 20); }      // lange Zeiten sind am Geraet leiser, gemessen
inline float reverbTime (float x) { static const float X[6] = { 0, 0.252f, 0.504f, 0.709f, 0.866f, 1 }, T[6] = { 0.565f, 1.06f, 2.06f, 3.91f, 8.8f, 24 }; int i = 0; while (i < 4 && x > X[i + 1]) ++i; return T[i] * std::pow (T[i + 1] / T[i], std::clamp ((x - X[i]) / (X[i + 1] - X[i]), 0.0f, 1.0f)); }
inline float oldReverb (float s) { const float t = 3 * 0.0507f / -std::log10 (0.7f + 0.285f * s); float a = 0, b = 1; for (int i = 0; i < 20; ++i) { const float m = (a + b) / 2; (reverbTime (m) < t ? a : b) = m; } return a; }
struct OldFx { const char* id; float def; float (*f) (float); };
inline const std::vector<OldFx>& oldEffects()
{
    static const std::vector<OldFx> v {
        { "cho", 0, [] (float x) { return mixOf (0.8f * x); } }, { "ch_dp", 0.4f, [] (float x) { return std::cbrt (x / 2.1f); } }, { "dm", 0, [] (float x) { return mixOf (x); } },
        { "dl_lo", 0, [] (float x) { return x < 0.001f ? 0 : std::sqrt (20 * std::exp2 (6 * x) / 7000); } }, { "dl_hi", 0, [] (float x) { return x < 0.001f ? 0 : (std::sqrt (0.1764f + 36.8f * std::max (0.0f, 14.05f - std::log2 (18000 * std::exp2 (-6 * x)))) - 0.42f) / 18.4f; } },
        { "rs", 0.6f, oldReverb }, { "rv_co", 0, [] (float x) { return x <= 0 ? -0.65f + 0.35f * x : -0.65f + 1.4f * x; } }, { "tr_dp", 0.6f, [] (float x) { return 1 - std::sqrt (std::max (0.0f, 1 - x)); } }, { "ph_mx", 0.5f, oldFade }, { "fl_mx", 0.5f, oldFade } };
    return v;
}
// Dasselbe fuer Versionen vor 0.18: Kompressor, Flanger-Tiefe, Low Cut und Hall-Gain. get (id, Vorgabe), set (id, Wert)
template <class G, class S> void before18 (G get, S set)
{
    for (const char* k : { "1", "2" }) if ((int) get (std::string ("fmod") + k, 0) == 1) set (std::string ("cut") + k, std::min (19912.0f, 13.4543f * get (std::string ("cut") + k, 19912)));      // Largo ohne Versatz
    for (int o = 1; o <= kOscs; ++o) { const auto id = "osc" + std::to_string (o) + "_"; if ((int) get (id + "mode", 0) != mWaveform) continue; const int s = shapeOf (get (id + "m0", 0)); if (s == 4 || s == 5) set (id + "lvl", std::min (1.0f, get (id + "lvl", o == 1 ? 1.0f : 0.0f) * (s == 4 ? 1.41421f : 0.9177f))); }      // Rauschpegel
    { const float th = get ("co_th", -20), nt = std::clamp (th + kCompRef, -45.0f, 0.0f), ra = 1 - 1 / std::max (1.0f, get ("co_ra", 3)); set ("co_th", nt); if (get ("co_au", 1) > 0.5f) set ("co_out", std::clamp (get ("co_out", 0) + (nt - 0.6f * th + 1.5f) * ra, -30.0f, 30.0f)); }
    { const float c = get ("fl_dl", 2.5f), d = get ("fl_dp", 0.7f); set ("fl_dl", std::max (0.1f, c * (1 - 0.95f * d))); set ("fl_dp", std::pow (1.9f * c * d / 31.6f, 0.25f)); }
    { const float x = get ("dl_lo", 0); set ("dl_lo", std::cbrt (0.28f * x * x)); }
    { const float m = get ("rm", 0.15f), dry = 1 - 0.4f * m; set ("rm", std::min (0.97f, std::sqrt (m / dry / reverbLevel (get ("rs", 0.6f))))); for (int k = 1; k <= 5; ++k) if ((int) get ("fx" + std::to_string (k), k == 1 ? (float) fxChorus : k == 2 ? (float) fxDelay : k == 3 ? (float) fxReverb : 0) == fxReverb) { set ("plvl", std::clamp (get ("plvl", 0) + 20 * std::log10 (dry), -24.0f, 24.0f)); break; } }
}
inline float oldSkew (float s) { return s < 0.25f ? 0.4f * s : 0.1f + (s - 0.25f) * 1.2f; }
inline float oldDriveAmount (float a) { return std::min (a, std::max (0.05f, a - 0.18f)); }
// Resonance, gemessen: der Regler laeuft ueber y = 1 - (1 - s)^2, Modulation zaehlt auf y, und y bestimmt die Daempfung k.
// Bis y = 0,35 bleibt k praktisch bei 1,99. Stuetzstellen in 1/16-Schritten von y, dazwischen gerade im Logarithmus.
inline float resKnob (float s) { return 1 - (1 - s) * (1 - s); }
inline float resToK (float y)
{
    static const std::array<float, 17> l = [] { std::array<float, 17> a { 1.992f, 1.992f, 1.992f, 1.992f, 1.992f, 1.992f, 1.981f, 1.954f, 1.883f, 1.727f, 1.445f, 1.049f, 0.621f, 0.273f, 0.077f, 0.0125f, 0.001f }; for (auto& x : a) x = std::log (x); return a; }();
    const float u = std::clamp (y, 0.0f, 1.0f) * 16; const int i = std::min (15, (int) u); return std::exp (l[(size_t) i] + (u - (float) i) * (l[(size_t) i + 1] - l[(size_t) i]));
}
constexpr float kSecondK = 1.992f;     // zweite Stufe der 24-dB-Filter: feste Guete 0,502 (gemessen)

// Filtermodelle, an LP 24 dB vermessen: zwei Stufen, die erste ohne Resonanz (k = 2), die zweite traegt sie.
// Largo: der Versatz von 45 Halbtoenen aus Messung 5 zeigt sich nur bei ganz offenem Regler, im Vergleich mit normaler Stellung nicht. Nave und PPG haben einen etwas tiefer liegenden ersten Teil.
enum { fmSvf, fmLargo, fmNave, fmPpg, fmQuantum };
struct FilterCoef { float g1 = 0.1f, k1 = kSecondK, g2 = 0.1f, k2 = 2, nl = 0; float f2 = 1000, f1 = 1000; };
inline float modelK (int m, float y)
{
    y = std::clamp (y, 0.0f, 1.0f); if (m == fmSvf) return resToK (y); if (m == fmLargo) return y > 0.995f ? -0.002f : 2 * (1 - y) * (1 - y);
    static const float Y[5] = { 0.504f, 0.654f, 0.803f, 0.898f, 1 }, K[3][5] = { { 0.150f, 0.050f, 0.014f, 0.007f, 0.005f }, { 0.167f, 0.054f, 0.011f, 0.004f, 0.003f }, { 0.3375f, 0.237f, 0.099f, 0.0155f, 0.003f } }, E[3] = { 3.69f, 3.54f, 2.53f };
    const int r = m - fmNave; if (y <= Y[0]) return 2 * std::pow (1 - y, E[r]);      // unter der Haelfte nicht gemessen
    int i = 0; while (i < 3 && y > Y[i + 1]) ++i; return K[r][i] * std::pow (K[r][i + 1] / K[r][i], (y - Y[i]) / (Y[i + 1] - Y[i]));
}
inline FilterCoef filterCoef (int m, float fc, float y, float sr)
{
    FilterCoef c; const float top = std::min (17950.0f, 0.45f * sr); float a = fc, b = fc, k = modelK (m, y); c.k1 = m == fmSvf ? kSecondK : 2.0f; c.nl = m == fmSvf || m == fmNave ? 0.0f : 0.0012f;
    if (m == fmLargo)
    {
        const float f = std::min (top, fc), w = kTwoPi * f / 44100, t = std::clamp ((2 - k) / 1.5f, 0.0f, 1.0f); a = f * (1 + 0.5f * w);
        if (k < 0 && f > 9000) k = 0.01f;       // so hoch schwingt es nicht mehr von selbst
        const float kk = k * std::max (0.25f, 1 - 0.36f * w * t); b = f * std::exp2 (t * 3.9f * w * std::max (0.0f, kk) / 12) * (1 + (1 - t) * 0.5f * w); k = kk;
    }
    else if (m == fmNave || m == fmPpg)
    {
        const float q = 40 / std::max (40.0f, fc); a = fc * std::exp2 (std::min (12.0f, -1.85f + 0.00108f * fc - q * q * 1.7f) / 12); b = fc * std::exp2 (std::min (12.0f, 0.00062f * fc * k) / 12);
    }
    a = std::min (a, top); b = std::min (b, top); c.g1 = std::tan (kPi * a / sr); c.g2 = std::tan (kPi * b / sr); c.k2 = k; c.f1 = a; c.f2 = b; return c;
}

struct Filter      // ein Filter des Dual Filters, stereo. type = Art * 6 + Charakter * 2 + Flankensteilheit
{
    Svf s[2][2]; void reset() { for (auto& a : s) for (auto& b : a) b.reset(); }
    float run (int c, float x, int type, const FilterCoef& f)
    {
        const int kind = type / 6, chr = (type / 2) % 3, t = kind == 0 ? 0 : kind == 1 ? 3 : 5;
        if (chr == 1) { const float z = x * 1.5907f, w = z / (1.6619f * kUnit); x = z / std::sqrt (1 + w * w); }      // sat, gemessen
        else if (chr == 2) x = std::clamp (x * 21.08f, -1.953f * kUnit, 1.953f * kUnit);                           // dirty, gemessen
        if (type & 1) x = s[c][0].run (x, f.g1, f.k1, t);
        const float b = s[c][1].s1, k = f.nl > 0 ? f.k2 + std::min (0.5f, f.nl * b * b) : f.k2;                    // haelt die Eigenschwingung der Modelle auf endlichem Pegel
        return 12 * std::tanh (s[c][1].run (x, f.g2, k, t) / 12);        // zaehmt nur extreme Resonanz
    }
};

struct DigiFormer
{
    Svf s[2][2]; std::vector<float> buf[2]; size_t w = 0; float hold[2] {}, cnt = 1, ph = 0, dcx[2] {}, dcy[2] {}, dly = 100;
    void prepare (float sr) { for (auto& b : buf) b.assign ((size_t) (sr / 10) + 8, 0); w = 0; }
    void reset() { for (auto& a : s) for (auto& b : a) b.reset(); for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f); hold[0] = hold[1] = dcx[0] = dcx[1] = dcy[0] = dcy[1] = 0; cnt = 1; }
    static float freq (float a) { return kCutMin * std::exp2 (kCutSpan * a); }                 // Ring Mod gemessen, Filtertypen angenommen
    static float combFreq (float a) { return kCutMin * std::exp2 (127.0f / 12 * a); }           // gemessen; laenger als 100 ms wird die Verzoegerung nicht
    static float gain (float a) { return a < 0.002f ? 0 : std::pow (10.0f, 6 * a - 2); }         // gemessen: 120 dB Regelweg ab -40 dB, ganz links stumm
    static float bitStep (float a) { return 1.655f * kUnit * a * a; }                            // Hoehe einer Stufe
    static float bitHold (float c) { const float q = 1 - c; return 1 / std::max (0.001f, q * q * q * q); }     // Abtastwerte bei 44,1 kHz
    void run (float* L, float* R, int type, float a, float c, float sr)
    {
        if (type == fBypass) return;
        float* ch[2] = { L, R };
        if (type == fDrive)
        {
            const int md = std::min (5, (int) (c * 5.999f));
            for (int k = 0; k < 2; ++k) for (int i = 0; i < kBlock; ++i) { const float y = driveCurve (md, a, ch[k][i]); dcy[k] = y - dcx[k] + 0.9985f * dcy[k]; dcx[k] = y; ch[k][i] = dcy[k]; }
        }
        else if (type == fGain) { const float g = gain (a), top = 1.85f * kUnit; for (int i = 0; i < kBlock; ++i) { L[i] = std::clamp (L[i] * g, -top, top); R[i] = std::clamp (R[i] * g, -top, top); } }
        else if (type == fCombP || type == fCombM)
        {
            const float to = std::min ({ (float) buf[0].size() - 4, 0.099986f * sr, sr / combFreq (a) }), fb = (type == fCombP ? 0.985f : -0.985f) * c, dd = (to - dly) / kBlock; const size_t n = buf[0].size();
            for (int i = 0; i < kBlock; ++i) { dly += dd; float x = (float) w - dly; if (x < 0) x += (float) n; const size_t j = std::min (n - 1, (size_t) x), j2 = j + 1 < n ? j + 1 : 0; const float fr = x - (float) j; for (int k = 0; k < 2; ++k) { const float d = buf[k][j] + fr * (buf[k][j2] - buf[k][j]), y = ch[k][i] + fb * d; buf[k][w] = std::clamp (y, -1.9f, 1.9f); ch[k][i] = y; } if (++w >= n) w = 0; }
        }
        else if (type == fBits)
        {
            const float st = bitStep (a), step = std::max (1.0f, bitHold (c) * sr / 44100); auto q = [st] (float x) { return st < 1e-5f ? x : (std::floor (x / st) + 0.5f) * st; };
            for (int i = 0; i < kBlock; ++i) { cnt += 1; if (cnt >= step) { cnt -= step; if (cnt > step) cnt = 0; hold[0] = q (L[i]); hold[1] = q (R[i]); } L[i] = hold[0]; R[i] = hold[1]; }
        }
        else if (type == fRing) { const float inc = freq (a) / sr; for (int i = 0; i < kBlock; ++i) { const float g = 1 - c + c * std::sin (kTwoPi * ph); ph += inc; if (ph >= 1) ph -= std::floor (ph); L[i] *= g; R[i] *= g; } }
        else
        {
            const int z = type - fLp12, t = z / 2 == 0 ? 0 : z / 2 == 1 ? 3 : z / 2 == 2 ? 2 : 4; const float g = std::tan (kPi * std::min (freq (a), 0.45f * sr) / sr), k = resToK (resKnob (c));
            for (int e = 0; e < 2; ++e) for (int i = 0; i < kBlock; ++i) { float x = ch[e][i]; if (z & 1) x = s[e][0].run (x, g, t == 4 ? k : kSecondK, t); ch[e][i] = 12 * std::tanh (s[e][1].run (x, g, k, t) / 12); }
        }
    }
};

// Link-Modi, am Geraet gemessen: beide Filter liegen parallel und werden ungewichtet summiert.
// x ist die Cutoff-Stellung 0..1. In den automatischen Modi folgt Filter 2 der Regel und uebernimmt Resonance 1, sein Typ bleibt Type 2.
struct LinkState { float cut[2], res[2]; bool second; };
inline LinkState linkFilters (int link, float c1, float c2, float r1, float r2)     // c in log2(Hz)
{
    const float lo = std::log2 (kCutMin), x1 = std::clamp ((c1 - lo) / kCutSpan, 0.0f, 1.0f); float x2 = (c2 - lo) / kCutSpan;
    switch (link)
    {
        case lTwin:    x2 = x1 - 0.14f; break;
        case lEscape:  x2 = 1.25f * x1; break;
        case lOppose:  x2 = 1 - x1; break;
        case lEndless: x2 = x1 > 0.5f ? 1.5f - x1 : 0.5f + x1; break;
        case lBoost:   x2 = x1; break;                    // noch nicht gemessen
        case lLinked:  x2 += x1 - 1; break;               // noch nicht gemessen
        default: break;
    }
    return { { c1, lo + kCutSpan * std::clamp (x2, 0.0f, 1.0f) }, { r1, link >= lIndep ? r2 : r1 }, link != lSingle };
}

//==============================================================================
// Rewind: jede Stimme nimmt sich selbst auf, solange sie gehalten wird, und laeuft nach dem Loslassen rueckwaerts bis zu ihrem Anfang
struct Rewind
{
    enum { rec, back, done } st = rec; float* d = nullptr; int cap = 0; int64_t n = 0, loud = 0; double r = 0; float peak = 0, mix = 1, sp = 1; int len = 0, i = 0, in = 0, out = 1; bool whole = true;
    void reset() { st = rec; n = loud = 0; peak = 0; whole = true; }
    void write (const float (&b)[2][kBlock])      // Stille am Ende (ausgeklungener Pluck) wird beim Ruecklauf uebersprungen und nach etwa 1 s gar nicht mehr aufgenommen
    {
        float top = 0; for (auto& c : b) for (float z : c) top = std::max (top, std::abs (z)); peak = std::max (peak, top); const bool on = top > peak * 0.001f; if (! on && n - loud > cap / 8) return;
        for (int j = 0; j < kBlock; ++j) { float* q = d + 2 * (n % cap); q[0] = b[0][j]; q[1] = b[1][j]; ++n; } if (on) loud = n;
    }
    bool start (float speed, float secs, float m, float sr)
    {
        st = done; mix = 0; const int64_t have = std::min (loud, (int64_t) cap - 8 - (n - loud)); if (! d || have < 32 || peak <= 0) return false;
        sp = speed; r = (double) (loud - 1); const double all = (double) have / sp, lim = secs * sr; const bool cut = all > lim || have < loud || ! whole; len = (int) std::min (all, lim); if (len < 16) return false;
        i = 0; in = loud < n ? 64 : 0; out = std::max (1, cut ? (int) std::min (0.25f * (float) len, 0.4f * sr) : std::min (len / 4, (int) (0.002f * sr))); mix = m; st = back; return true;
    }
    float at (double x, int c) const
    {
        const auto k = (int64_t) std::floor (x); const float t = (float) (x - (double) k); auto g = [&] (int64_t j) { return d[2 * (std::clamp (j, std::max ((int64_t) 0, n - cap), n - 1) % cap) + c]; };
        const float b = g (k); if (t == 0) return b; const float a = g (k - 1), e = g (k + 1), h = g (k + 2); return b + 0.5f * t * (e - a + t * (2 * a - 5 * b + 4 * e - h + t * (3 * (b - e) + h - a)));
    }
    float left() const { return st == back ? 1 - (float) i / (float) len : 0; }
    void play (float* L, float* R, float* last)
    {
        const int K = (int) std::ceil (sp - 0.001f);
        for (int j = 0; j < kBlock; ++j)
        {
            if (i >= len) { st = done; last[0] = last[1] = 0; return; }
            r -= sp; float g = mix; if (i < in) g *= (float) i / (float) in; if (len - i < out) g *= (float) (len - i) / (float) out; ++i;
            for (int c = 0; c < 2; ++c) { float y = 0; for (int q = 0; q < K; ++q) y += at (r + q * (double) sp / K, c); last[c] = y * g / (float) K; } L[j] += last[0]; R[j] += last[1];
        }
    }
};

struct Voice
{
    int note = -1; bool held = false, sus = false; uint64_t age = 0;
    float vel = 0, pitch = 60, cut[2] {}, amp = 0, rnd = 0; bool fresh = true;
    Env e[kEnvs]; Lfo l[kLfos]; Filter f[2]; DigiFormer df; std::array<Osc, kOscs> osc; Rng rng, krng; Komplex kx; float src[kSrc] {};
    int uni = 0, wait = 0, off = 0, lag = 0; float upos = 0, upan = 0, ugain = 1, last[2] {}, tail[2] {}, pa[kSlots] {};      // Unisono: Platz im Stapel, Verzoegerung in Samples. tail: Rest der gestohlenen Stimme, klingt schnell aus
    Rewind rw; bool active() const { return e[0].st != Env::idle || rw.st == Rewind::back; }
};
// Platz i von n im Unisono-Stapel, -1..1. Die erste Stimme liegt der Mitte am naechsten.
inline float uniPos (int i, int n) { if (n < 2) return 0; const int c = (n - 1) / 2, k = i & 1 ? c + (i + 1) / 2 : c - i / 2; return 2 * (float) k / (float) (n - 1) - 1; }
inline float uniPan (int i, int n) { return n < 2 ? 0 : uniPos (i * (n % 3 ? 3 : 5) % n, n); }      // andere Reihenfolge, damit nicht alles Tiefe links liegt
inline float uniCents (float pos, float amount) { return pos * (1 + 0.13f * std::sin (pos * 7)) * 60 * amount * amount; }

// Momentwerte fuer die Anzeige: der Audio-Thread schreibt, die Oberflaeche liest.
} // namespace osmia
#include "Effects.h"
namespace osmia
{
struct Live
{
    using A = std::atomic<float>;
    A macro[kOscs][kMacros] {}, cut[2] {}, res[2] {}, former[2] {}, env[kEnvs] {}, lfo[kLfos] {}, voice[kVoices] {}, peak[2] {}, grain[kOscs][Osc::kGrains] {}, size[kOscs][Osc::kGrains] {}, zone[kOscs] {}, head2[kOscs] {}, arpStep { -1 }, komplex {}, comp {}, fxph[4] {};
    std::atomic<bool> on { false };
    std::array<A, 4096> scope {}; std::atomic<uint32_t> head { 0 };
};

class Engine
{
public:
    Live live;
    float p[kParams]; KPatch kp[kOscs];
    float bend = 0, wheel = 0, touch = 0, expr = 0, breath = 0; Pattern pat = initPattern();
    float bpm = 120; bool playing = false, open = false; int maxVoices = kVoices;      // open: Begrenzer erst nach dem Mischen der Layer
    static float lim (float z) { const float q = std::abs (z); return q < 0.8f ? z : std::copysign (0.8f + 0.2f * std::tanh ((q - 0.8f) * 5), z); }
    void silence() { allOff(); for (auto& w : fx.was) w = false; }
    // Vor jedem Puffer: Tempo und Position des Hosts. ppq in Vierteln am Anfang des Puffers
    void transport (float tempo, double ppq, bool run) { bpm = tempo > 1 ? tempo : p[pBpm]; if (run) arp.beat = ppq + (double) (pos < kBlock ? kBlock - pos : 0) / sr * bpm / 60; if (run != playing) arp.last = Arp::stepAt (arp.beat, divBeats ((int) p[pArpLen]), p[pArpSwing]); playing = run; }
    std::array<std::shared_ptr<const SampleSet>, kOscs> set { builtInSet(), builtInSet(), builtInSet() }; std::array<std::shared_ptr<const UserTable>, kOscs> own;     // je Oszillator
    Tables::Wave wave (int o) const { const int t = (int) p[osc (o, oTable)]; return t < Tables::count ? Tables::get().wave (t) : own[(size_t) o] ? own[(size_t) o]->wave() : Tables::get().wave (0); }
    const Zone* zone (int o, int i) const { auto& z = set[(size_t) o]->z; return i < 0 || z.empty() ? nullptr : &z[(size_t) i % z.size()]; }

    Engine() { stack.reserve (64); for (auto& k : kp) k = templatePatch (1); for (int i = 0; i < kParams; ++i) p[i] = defs()[(size_t) i].def; Tables::get(); for (size_t i = 0; i < kVoices; ++i) { v[i].rng.s += (uint32_t) i * 77777u; v[i].krng.s = v[i].rng.s ^ 0x5bd1e995u; for (auto& o : v[i].osc) o.var = v[i].rng.next(); } }

    void prepare (double rate)
    {
        sr = (float) rate; for (auto& x : v) { x.df.prepare (sr); for (auto& o : x.osc) o.prepare(); }
        // Band fuer Rewind, 8 s je Stimme. calloc: das System gibt den Speicher erst her, wenn er beschrieben wird
        const int cap = (int) (8.2 * rate); if (cap != tapeCap) { tape.reset ((float*) std::calloc ((size_t) cap * 2 * kVoices, sizeof (float))); tapeCap = cap; } for (size_t i = 0; i < v.size(); ++i) { v[i].rw = Rewind(); v[i].rw.d = tape ? tape.get() + i * 2 * (size_t) cap : nullptr; v[i].rw.cap = cap; }
        fx.prepare (sr); fx.dt[0] = fx.dt[1] = p[pDlyTime];
        pos = kBlock; allOff();
    }
    void allOff() { for (auto& x : v) { for (auto& e : x.e) e = Env(); x.rw.reset(); x.note = -1; x.held = x.sus = false; } stack.clear(); arp.clear(); }

    // Tasten von aussen: bei laufendem Arpeggiator nur in dessen Liste, sonst direkt
    void noteOn (int n, float vel)
    {
        n = std::clamp (n, 0, 127); const int mode = (int) p[pArpOn]; if (mode != lastMode) newMode (mode); const bool first = mode == 3 ? std::none_of (arp.phys, arp.phys + 128, [] (bool z) { return z; }) : arp.keys.empty(); arp.phys[n] = true;
        if (mode == 1 || mode == 2) { const auto it = std::find_if (arp.keys.begin(), arp.keys.end(), [n] (auto& k) { return k.n == n; }); if (it != arp.keys.end()) { arp.keys.erase (it); if (p[pArpLatch] > 0.5f) return; } }      // Latch: nochmal druecken loest
        if (mode && first)
        {
            const double len = divBeats ((int) p[pArpLen]); const bool run = playing || (mode > 1 && p[pSeqReset] > 0.5f && p[pSeqReset] < 1.5f); if (! run || mode == 1) arp.index = 0;
            if (! run) { arp.beat = 0; arp.last = -1; } else { arp.last = Arp::stepAt (arp.beat, len, p[pArpSwing]); if (arp.beat - Arp::onset (arp.last, len, p[pArpSwing]) < 0.35 * len) --arp.last; }      // knapp zu spaet gespielt zaehlt noch zum Schritt
            if (mode == 1) arp.count = 0; else if (p[pSeqReset] < 0.5f) { if (p[pSeqDir] < 5.5f) arp.count = 0; } else if (p[pSeqReset] > 1.5f) arp.count = (int) (grng.uni() * 0.9999f * p[pSeqN]);
        }
        if (mode == 0 || mode == 3) { arp.direct[n] = true; playOn (n, vel); return; }
        if (arp.keys.size() < 64) arp.keys.push_back ({ n, vel }); single = true;
    }
    void noteOff (int n)
    {
        n = std::clamp (n, 0, 127); arp.phys[n] = false; if (arp.direct[n]) { arp.direct[n] = false; playOff (n); }
        if (p[pArpLatch] < 0.5f) arp.keys.erase (std::remove_if (arp.keys.begin(), arp.keys.end(), [n] (auto& k) { return k.n == n; }), arp.keys.end());
    }
private:
    // Unisono stapelt mehrere Stimmen auf eine Note. Nur die erste darf fremde Noten verdraengen, die uebrigen nehmen freie Stimmen oder fremde Zusatzstimmen.
    void playOn (int n, float vel)
    {
        const int uni = std::clamp ((int) p[pUni], 1, 8), top = std::clamp (maxVoices, 1, kVoices); ++clock;
        stack.erase (std::remove (stack.begin(), stack.end(), n), stack.end());
        if (p[pVoice] > 0.5f)
        {
            if (stack.size() < 64) stack.push_back (n); const bool leg = v[0].active() && v[0].held; const int m = std::min (uni, top);
            for (int i = 0; i < kVoices; ++i) { auto& x = v[(size_t) i]; if (i >= m) { if (x.active() && (x.held || x.sus)) { x.held = x.sus = false; release (x); } continue; } const bool go = ! leg || ! x.active() || ! x.held; x.note = n; x.held = true; x.sus = false; x.age = clock; if (go) trigger (x, vel, i, uni, leg); }
            lastPitch = (float) n; return;
        }
        const bool other = std::any_of (v.begin(), v.end(), [] (auto& x) { return x.active() && x.held; });
        for (int i = 0; i < uni; ++i)
        {
            Voice* best = nullptr; auto rank = [] (const Voice& x) { return x.held || x.sus ? (x.uni ? 1 : 2) : 0; };
            for (int k = 0; k < top; ++k) if (! v[(size_t) k].active()) { best = &v[(size_t) k]; break; }
            if (! best) for (int k = 0; k < top; ++k) { auto& x = v[(size_t) k]; if (x.age == clock || (i && ! x.uni)) continue; if (! best || std::make_pair (rank (x), x.age) < std::make_pair (rank (*best), best->age)) best = &x; }
            if (! best) break; best->note = n; best->held = true; best->sus = false; best->age = clock; trigger (*best, vel, i, uni, other);
        }
        lastPitch = (float) n;
    }
    void playOff (int n)
    {
        stack.erase (std::remove (stack.begin(), stack.end(), n), stack.end());
        if (p[pVoice] > 0.5f && ! stack.empty()) { for (auto& x : v) if (x.held) x.note = stack.back(); lastPitch = (float) stack.back(); return; }
        for (auto& x : v) if (x.note == n && x.held) { x.held = false; if (pedal) x.sus = true; else release (x); }
    }
public:
    void setPedal (bool on) { pedal = on; if (! on) for (auto& x : v) if (x.sus) { x.sus = false; release (x); } }
    void render (float* L, float* R, int n) { for (int i = 0; i < n; ++i) { if (pos >= kBlock) { block(); pos = 0; } L[i] = ol[pos]; R[i] = or_[pos]; ++pos; } }   // ueberschreibt L und R
    int activeVoices() const { int c = 0; for (auto& x : v) c += x.active(); return c; }

private:
    struct Free { void operator() (float* q) const { std::free (q); } }; std::unique_ptr<float, Free> tape; int tapeCap = 0;
    std::array<Voice, kVoices> v; std::vector<int> stack; uint64_t clock = 0, newest = 0; bool pedal = false; float gtrav[kOscs] {}; unsigned turn[kOscs] {};
    float sr = 48000, ol[kBlock] {}, or_[kBlock] {}, lastPitch = 60; int pos = kBlock;
    Effects fx; Arp arp; Lfo glfo[kLfos]; Komplex gkx; Rng grng; float gp[kParams] {}, lastSrc[kSrc] {}, seqVal[8] {}; bool extVoice = false; int lastMode = 0; bool single = false; float pk[2] {}, master = 0;

    static void release (Voice& x) { if (x.lag > 0) { if (x.off <= 0) x.off = x.lag; } else for (auto& e : x.e) e.off(); }      // verzoegerte Stimmen enden auch spaeter
    void trigger (Voice& x, float vel, int i, int uni, bool legato)
    {
        x.uni = i; x.upos = uniPos (i, uni); x.upan = uniPan (i, uni); x.ugain = 1 / std::sqrt ((float) uni); x.lag = i ? (int) (0.4f * p[pUniDelay] * p[pUniDelay] * (float) i / (float) (uni - 1) * sr) : 0; x.wait = x.lag; x.off = 0;
        const bool idle = ! x.active(); if (! idle) for (int c = 0; c < 2; ++c) x.tail[c] = x.last[c]; if (! idle && x.wait > 0) { x.amp = 0; x.e[0] = Env(); }
        x.vel = vel; x.pitch = p[pGlide] > 0.001f && (p[pGlideType] < 0.5f || legato) ? lastPitch : (float) x.note; x.fresh = true; x.rnd = x.rng.next();
        x.f[0].reset(); x.f[1].reset(); x.df.reset(); x.rw.reset(); if (idle) x.amp = 0;      // der alte Klang lebt nur noch in tail weiter
        for (int o = 0; o < kOscs; ++o) { x.osc[(size_t) o].start (x.rng, p + o * kOscP); x.osc[(size_t) o].zone = set[(size_t) o]->pick (x.note, std::clamp ((int) std::lround (vel * 127), 1, 127), turn[o]++); }
        for (int i = 0; i < kLfos; ++i) { auto& l = x.l[i]; const float f = p[lfo (i, lPhase)]; l.ph = f > 0.999f ? x.rng.uni() : f; l.age = 0; l.old = l.held; l.held = x.rng.next(); } std::fill (x.pa, x.pa + kSlots, 0.0f);
        for (int i = 0; i < kEnvs; ++i) { if (i) x.e[i] = Env(); x.e[i].on(); }
        x.kx.start (p, x.krng); x.src[sVel] = x.vel; x.src[sKey] = ((float) x.note - 60) / 48; x.src[sRandom] = x.rnd; x.src[sRandUni] = 0.5f + 0.5f * x.rnd; x.src[sConst] = 1; x.src[sEnvAmp] = 0; x.src[sUniPos] = x.upos;
    }
    static float hz (float n) { return 440.0f * std::exp2 ((n - 69) / 12); }

    // Ein Slot: Quelle mal Staerke, ein Controller veraendert die Staerke zusaetzlich
    float slot (int s, const float* src) const { const float* q = p + pSlot0 + s * 3; const float* c = p + pCtl0 + s * 2; return src[(int) q[0]] * (q[2] + (c[0] > 0.5f ? src[(int) c[0]] * c[1] : 0)); }
    void globals (float* src) const { src[sWheel] = wheel; src[sTouch] = touch; src[sBend] = bend; src[sPedal] = pedal ? 1.0f : 0.0f; src[sExpr] = expr; src[sBreath] = breath; src[sConst] = 1; for (int k = 0; k < 8; ++k) src[sSeq1 + k] = seqVal[k]; }
    bool extend (float* q, const float* src, bool global) const      // Ziele, die direkt an Reglern drehen
    {
        const auto& E = extDst(); const auto& D = defs(); bool any = false; float sum[160]; bool hit[160] {};
        for (int s = 0; s < kSlots; ++s) { const float* z = p + pSlot0 + s * 3; const int i = (int) z[1] - kDst; if (z[0] < 0.5f || i < 0 || i >= (int) E.size() || E[(size_t) i].global != global) continue; if (! hit[i]) { hit[i] = true; sum[i] = 0; } sum[i] += slot (s, src); any = true; }
        if (any) for (size_t i = 0; i < E.size(); ++i) if (hit[i]) { const auto& e = E[i]; const auto& d = D[(size_t) e.param]; float& v = q[e.param]; v = std::clamp (e.exp > 0 ? v * std::exp2 (e.exp * sum[i]) : v + (d.hi - d.lo) * sum[i], d.lo, d.hi); }
        return any;
    }

    // LFOs im Hoerbereich. Diese Ziele rechnen je Abtastwert, alle anderen bekommen den Wert am Blockanfang
    static bool fastDst (const float* p, int d)
    {
        if (d == dPitch || d == dAmp || d == dCut1 || d == dCut2) return true; if (d < dOsc0 || d >= dCut1) return false;
        const int o = (d - dOsc0) / kOscDst, k = (d - dOsc0) % kOscDst, m = (int) p[osc (o, oMode)]; return k == xPitch || k == xLevel || k == xPan || (m == mWavetable && k == xM0) || (m == mWaveform && k == xM0 + 2);
    }
    static bool audio (const float* p) { for (int l = 0; l < kLfos; ++l) if (p[aud (l, aOn)] > 0.5f) return true; return false; }
    struct AudioMod
    {
        float pit[kOscs][kBlock], mac[kOscs][kBlock], lev[kOscs][kBlock], pan[kOscs][kBlock], c[2][kBlock], a[kBlock], top[kOscs] { 1, 1, 1 }, span[kOscs] {}; bool pitch[kOscs] {}, macs[kOscs] {}, levs[kOscs] {}, pans[kOscs] {}, cut = false, amp = false;
        Fast osc (int o) const { return { pitch[o] ? pit[o] : nullptr, macs[o] ? mac[o] : nullptr, levs[o] ? lev[o] : nullptr, pans[o] ? pan[o] : nullptr, top[o], span[o] }; }
    };
    float audHz (const float* p, int l, float base) const { const float* a = p + aud (l, 0); return std::clamp ((a[aOn] > 1.5f ? hz (base) * audRatios()[(size_t) a[aRatio]].x * std::exp2 (a[aFine] / 1200) : a[aFreq]) * p[lfo (l, lRate)] / std::max (0.001f, this->p[lfo (l, lRate)]), 1.0f, 0.45f * sr); }
    void fastMod (Voice& x, const float* p, const float* src, const int* list, int n, float base, AudioMod& am)
    {
        float y[kLfos][kBlock], inc[kLfos] {}; bool use[kLfos] {}; for (int i = 0; i < n; ++i) use[(int) p[pSlot0 + list[i] * 3] - sLfo1] = true;
        for (int l = 0; l < kLfos; ++l) if (p[aud (l, aOn)] > 0.5f) { inc[l] = audHz (p, l, base) / sr; if (use[l]) x.l[l].fast (y[l], p + lfo (l, 0), inc[l], x.rng); else { auto& f = x.l[l]; f.ph += inc[l] * kBlock; if (f.ph >= 1) { f.ph -= std::floor (f.ph); f.old = f.held; f.held = x.rng.next(); } } }
        for (int i = 0; i < n; ++i)
        {
            const int s = list[i], l = (int) p[pSlot0 + s * 3] - sLfo1, d = (int) p[pSlot0 + s * 3 + 1]; const float* q = p + lfo (l, 0); const float* c = p + pCtl0 + s * 2; const float* w = y[l];
            const float to = std::clamp ((p[pSlot0 + s * 3 + 2] + (c[0] > 0.5f ? src[(int) c[0]] * c[1] : 0)) * q[lAmt] * Lfo::swell (q, x.l[l].age), -2.0f, 2.0f), from = x.pa[s], st = (to - from) / kBlock; x.pa[s] = to; float a = from;
            auto add = [&] (float* b, bool& on, float init) { if (! on) std::fill (b, b + kBlock, init); on = true; for (int j = 0; j < kBlock; ++j) { a += st; b[j] += a * w[j]; } a = from; };
            auto ring = [&] (float* b, bool& on) { if (! on) std::fill (b, b + kBlock, 1.0f); on = true; for (int j = 0; j < kBlock; ++j) { a += st; b[j] *= std::max (0.0f, 1 - std::abs (a)) + a * w[j]; } a = from; };      // bis 50 % AM, darueber immer mehr Ringmodulation
            auto fm = [&] (int o) { if (! am.pitch[o]) std::fill (am.pit[o], am.pit[o] + kBlock, 1.0f); am.pitch[o] = true; const float mean = p[lfo (l, lPol)] > 0.5f ? 0.5f * (x.l[l].dc + 1) : x.l[l].dc; for (int j = 0; j < kBlock; ++j) { a += st; am.pit[o][j] += 8 * a * std::abs (a) * (w[j] - mean); } a = from; const float h = 8 * to * to; am.top[o] += h; am.span[o] += h * (1 + std::abs (mean)) / (4 * std::max (1e-4f, inc[l])); };      // lineare FM durch Null, die Tonhoehe bleibt stehen
            if (d == dPitch) for (int o = 0; o < kOscs; ++o) fm (o); else if (d == dAmp) ring (am.a, am.amp); else if (d == dCut1 || d == dCut2) { if (! am.cut) { std::fill (am.c[0], am.c[0] + kBlock, 0.0f); std::fill (am.c[1], am.c[1] + kBlock, 0.0f); } am.cut = true; bool on = true; add (am.c[d == dCut2], on, 0); }
            else { const int o = (d - dOsc0) / kOscDst, k = (d - dOsc0) % kOscDst; if (k == xPitch) fm (o); else if (k == xLevel) ring (am.lev[o], am.levs[o]); else if (k == xPan) add (am.pan[o], am.pans[o], 0); else add (am.mac[o], am.macs[o], 0); }
        }
    }

    void voice (Voice& x, float* L, float* R)
    {
        auto cl01 = [] (float z) { return std::clamp (z, 0.0f, 1.0f); };
        if (std::abs (x.tail[0]) + std::abs (x.tail[1]) > 1e-5f) { const float k = std::exp (-1 / (0.0015f * sr)); for (int i = 0; i < kBlock; ++i) { L[i] += x.tail[0]; R[i] += x.tail[1]; x.tail[0] *= k; x.tail[1] *= k; } }
        if (x.off > 0 && (x.off -= kBlock) <= 0) { x.off = 0; for (auto& e : x.e) e.off(); }
        if (x.wait > 0) { x.wait -= kBlock; x.last[0] = x.last[1] = 0; return; }
        if (x.e[0].gone && x.rw.st == Rewind::rec) { if (this->p[pRwOn] < 0.5f) { x.rw.st = Rewind::done; x.rw.mix = 0; } else { const auto* q = this->p; if (x.rw.start (q[pRwSpeed], q[pRwTime], q[pRwMix], sr)) x.amp *= 1 - x.rw.mix; } }
        float back[2] {}; if (x.rw.st == Rewind::back)
        {
            if (x.rw.mix > 0.999f) { x.e[0] = Env(); x.e[0].gone = true; x.amp = 0; } x.rw.play (L, R, back);
            if (x.e[0].st == Env::idle) { x.last[0] = back[0]; x.last[1] = back[1]; if (x.age == newest && x.uni == 0) for (int i = 0; i < kEnvs; ++i) live.env[i] = i ? 0 : x.rw.left(); return; }
        }
        const float* p = this->p; float own_[kParams]; if (extVoice) { std::copy_n (p, kParams, own_); if (extend (own_, x.src, false)) p = own_; }      // Quellen vom vorigen Block
        const float dT = kBlock / sr, target = (float) x.note; if (p[pGlide] > 0.001f) x.pitch += (target - x.pitch) * (1 - std::exp (-4 * dT / p[pGlide])); else x.pitch = target;
        float en[kEnvs]; auto& src = x.src; for (int i = 0; i < kEnvs; ++i) { const float* q = p + env (i, 0); en[i] = x.e[i].step (q, dT); if (i == 0) { en[0] *= 1 - q[eVel] * (1 - x.vel); en[0] *= en[0]; } }      // Lautstaerke ist quadratisch, auch ueber Velocity
        auto depth = [&] (int e) { return p[env (e, eAmt)] + p[env (e, eVel)] * x.vel; };           // Amount und Velocity addieren sich
        for (int i = 0; i < kLfos; ++i) { const float* q = p + lfo (i, 0); if (p[aud (i, aOn)] > 0.5f) { x.l[i].age += dT; src[sLfo1 + i] = x.l[i].out (q, x.l[i].age); continue; } x.l[i].go (q, dT, x.rng, bpm, playing ? arp.beat : -1.0); if (q[lMode] > 0.5f) { const auto& z = glfo[i]; x.l[i].ph = z.ph; x.l[i].held = z.held; x.l[i].old = z.old; } src[sLfo1 + i] = x.l[i].out (q, x.l[i].age); }
        src[sEnvF1] = en[1]; src[sEnvF2] = en[2]; for (int i = 0; i < 3; ++i) src[sFree1 + i] = en[3 + i] * depth (3 + i);
        src[sEnvAmp] = en[0]; src[sVel] = x.vel; src[sWheel] = wheel; src[sTouch] = touch; src[sKey] = (x.pitch - 60) / 48; src[sRandom] = x.rnd; globals (src);
        x.kx.go (p, dT, x.krng, bpm, playing ? arp.beat : -1.0); if (p[pKxMode] > 0.5f && p[pKxMode] < 1.5f) { x.kx.ph = gkx.ph; x.kx.n = gkx.n; } src[sKomplex] = x.kx.out (p, pat.data(), dT, x.kx.age);
        float md[kDst] = {}; int fast[kSlots], fasts = 0; for (int s = 0; s < kSlots; ++s) { const float* q = p + pSlot0 + s * 3; if (q[0] > 0.5f && q[1] > 0.5f && q[1] < (float) kDst - 0.5f) { if (const int l = (int) q[0] - sLfo1; l >= 0 && l < kLfos && p[aud (l, aOn)] > 0.5f && fastDst (p, (int) q[1])) fast[fasts++] = s; else md[(int) q[1]] += slot (s, src); } }
        auto semis = [] (float m) { return 24 * m * std::abs (m); };

        const int route = (int) p[pRouting]; float bus[4][2][kBlock] = {};                  // 0 Filter, 1 Former, 2 direkt, 3 beide (Parallel)
        float tone[kOscs][2][kBlock] = {}; const float base = x.pitch + bend * p[pBend] + semis (md[dPitch]) + (x.upos == 0 ? 0 : uniCents (x.upos, p[pUniDet]) * 0.01f); AudioMod am; if (fasts || audio (p)) fastMod (x, p, src, fast, fasts, base, am);  const bool show = x.age == newest && x.uni == 0;
        for (int o = 0; o < kOscs; ++o)
        {
            const float *q = p + o * kOscP, *m = md + dOsc0 + o * kOscDst; auto& os = x.osc[(size_t) o]; float mac[kMacros]; for (int j = 0; j < kMacros; ++j) mac[j] = cl01 (q[oM0 + j] + m[xM0 + j]);
            const int mode = (int) q[oMode];
            if (mode == mWavetable || mode == mParticle)                                     // Travel: Position wandert
            {
                const bool par = mode == mParticle; const int tm = (int) q[par ? oGTrv : oTrvM]; const auto* zn = par ? zone (o, os.zone) : nullptr; const float rate = zn ? (float) (zn->s->rate / (double) std::max ((size_t) 1, zn->s->data.size())) : 1.0f, last = (float) (wave (o).frames - 1);
                const float beats = ! par && tm == 5 ? syncBeats (mac[4]) : 0, sp = ! par && tm == 5 ? (beats == 0 ? 0 : bpm / 60 / beats) : travelSpeed (mac[4]); if (sp == 0.0f) os.trav = 0; else os.trav += sp * dT * rate; float z = mac[0];
                if (sp != 0.0f)
                {
                    z += tm == 3 || (tm == 4 && ! par) ? gtrav[o] * rate : os.trav; auto ping = [] (float y) { y = std::fmod (std::abs (y), 2.0f); return y > 1 ? 2 - y : y; };
                    if (par) z = tm == 1 ? cl01 (z) : tm == 2 ? ping (z) : z - std::floor (z);
                    else if (tm == 2) z = cl01 (z);
                    else if (tm == 1 || tm == 3 || tm == 5) { const float e = q[oWrap] > 0.5f ? 1 + 1.0f / last : 1.0f; z = std::fmod (z, e); if (z < 0) z += e; }      // Wrap: noch ein Schritt zurueck zur ersten Welle
                    else z = ping (z);
                }
                if (! par && q[oStep] > 0.5f) z = std::round (z * last) / last;
                mac[0] = z;
            }
            if (show) for (int j = 0; j < kMacros; ++j) live.macro[o][j].store (std::min (1.0f, mac[j]), std::memory_order_relaxed);
            const float lev = cl01 (q[oLevel] + m[xLevel]);
            const int dest = (int) q[oDest], b = dest == 0 ? (route == 2 ? 3 : route) : dest - 1;
            os.render (tone[o][0], tone[o][1], q, mac, lev * lev, q[oPan] + m[xPan], hz (base + q[oSemi] + q[oFine] * 0.01f + semis (m[xPitch]) + os.var * p[pPitchVar] * 0.3f), sr, wave (o), own[(size_t) o] ? own[(size_t) o]->wave() : Tables::Wave { nullptr, 0 }, zone (o, os.zone), x.rng, kp[o].data(), x.pitch, x.vel, ! x.e[0].gone, am.osc (o));
            const float rg = o == 0 ? 0 : p[o == 1 ? pRing12 : pRing13] * 1.6f;
            for (int c = 0; c < 2; ++c) for (int i = 0; i < kBlock; ++i) bus[b][c][i] += tone[o][c][i] + rg * tone[0][c][i] * tone[o][c][i];
        }
        // Dual Filter
        float want[2]; for (int k = 0; k < 2; ++k) { want[k] = std::log2 (p[k ? pCut2 : pCut1]) + depth (1 + k) * en[1 + k] * kCutSpan + p[k ? pKey2 : pKey1] * (x.pitch - 64) / 12 + md[k ? dCut2 : dCut1] * kCutSpan; x.cut[k] = x.fresh ? want[k] : x.cut[k] + (want[k] - x.cut[k]) * 0.35f; }
        x.fresh = false;
        const auto ls = linkFilters ((int) p[pLink], x.cut[0], x.cut[1], cl01 (resKnob (p[pRes1]) + md[dRes1]), cl01 (resKnob (p[pRes2]) + md[dRes2]));
        float fc[2]; FilterCoef co[2]; for (int k = 0; k < 2; ++k) { fc[k] = std::clamp (std::exp2 (std::clamp (ls.cut[k], 0.0f, 17.0f)), kCutMin, std::min (kCutMax, 0.45f * sr)); co[k] = filterCoef ((int) p[k ? pModel2 : pModel1], fc[k], ls.res[k], sr); }
        float fg[2][2][kBlock]; if (am.cut)       // Cutoff im Hoerbereich. Filter 2 folgt so, wie es der Link vorgibt
        {
            const int lk = (int) p[pLink]; const float up = lk == lOppose || (lk == lEndless && x.cut[0] > std::log2 (kCutMin) + 0.5f * kCutSpan) ? -1.0f : lk == lEscape ? 1.25f : 1.0f, top = std::min (kCutMax, 0.45f * sr);
            for (int k = 0; k < (ls.second ? 2 : 1); ++k) for (int i = 0; i < kBlock; ++i)
            {
                const float o = k == 0 ? am.c[0][i] : lk == lIndep ? am.c[1][i] : up * am.c[0][i] + (lk == lLinked ? am.c[1][i] : 0), f = std::exp2 (std::clamp (o * kCutSpan, -14.0f, 14.0f));
                fg[k][1][i] = std::tan (kPi * std::clamp (co[k].f2 * f, kCutMin, top) / sr); fg[k][0][i] = co[k].f1 == co[k].f2 ? fg[k][1][i] : std::tan (kPi * std::clamp (co[k].f1 * f, kCutMin, top) / sr);
            }
            if (! ls.second) for (int j = 0; j < 2; ++j) std::copy_n (fg[0][j], kBlock, fg[1][j]);
        }
        const float da = cl01 (p[pDfAmt] + md[dDfAmt]), dc = cl01 (p[pDfCol] + md[dDfCol]); const int dt_ = (int) p[pDfType];
        const float drv = 1 + p[pDrive] * p[pDrive] * 14, comp = 1 / std::pow (drv, 0.6f);
        auto filters = [&] (float b[2][kBlock])
        {
            const int t1 = (int) p[pType1], t2 = (int) p[pType2];
            for (int c = 0; c < 2; ++c) for (int i = 0; i < kBlock; ++i)
            {
                float s = b[c][i]; if (drv > 1.001f) s = std::tanh (s * drv) * comp;
                if (am.cut) { co[0].g1 = fg[0][0][i]; co[0].g2 = fg[0][1][i]; co[1].g1 = fg[1][0][i]; co[1].g2 = fg[1][1][i]; }
                const float a = x.f[0].run (c, s, t1, co[0]);
                b[c][i] = ls.second ? a + x.f[1].run (c, s, t2, co[1]) : a;
            }
        };
        auto add = [] (float a[2][kBlock], float b[2][kBlock], float k) { for (int c = 0; c < 2; ++c) for (int i = 0; i < kBlock; ++i) a[c][i] += b[c][i] * k; };
        if (route == 0)      { filters (bus[0]); add (bus[1], bus[0], 1); x.df.run (bus[1][0], bus[1][1], dt_, da, dc, sr); add (bus[2], bus[1], 1); }
        else if (route == 1) { x.df.run (bus[1][0], bus[1][1], dt_, da, dc, sr); add (bus[0], bus[1], 1); filters (bus[0]); add (bus[2], bus[0], 1); }
        else
        {
            add (bus[0], bus[3], 1); add (bus[1], bus[3], 1); filters (bus[0]); x.df.run (bus[1][0], bus[1][1], dt_, da, dc, sr); add (bus[2], bus[0], 0.7f); add (bus[2], bus[1], 0.7f);
        }
        const float to = en[0] * p[env (0, eAmt)] * std::max (0.0f, 1 + md[dAmp]) * 0.5f * x.ugain * (x.rw.st == Rewind::rec ? 1 : 1 - x.rw.mix), ap = (x.upan * p[pUniPan] + 1) * 0.25f * kPi, pl = x.upan == 0 ? 1 : 1.41421356f * std::cos (ap), pr = x.upan == 0 ? 1 : 1.41421356f * std::sin (ap), step = (to - x.amp) / kBlock;
        if (am.amp) for (int c = 0; c < 2; ++c) for (int i = 0; i < kBlock; ++i) bus[2][c][i] *= am.a[i];
        const bool take = x.rw.st == Rewind::rec && this->p[pRwOn] > 0.5f && x.rw.d; if (x.rw.st == Rewind::rec && ! take) x.rw.whole = false;
        for (int i = 0; i < kBlock; ++i) { x.amp += step; L[i] += x.last[0] = bus[2][0][i] * x.amp * pl; R[i] += x.last[1] = bus[2][1][i] * x.amp * pr; bus[2][0][i] = x.last[0]; bus[2][1][i] = x.last[1]; }
        if (take) x.rw.write (bus[2]);
        x.last[0] += back[0]; x.last[1] += back[1];

        if (! show) return;
        std::copy_n (src, (int) kSrc, lastSrc); live.komplex = x.kx.ph;
        for (int k = 0; k < 2; ++k) { live.cut[k] = fc[k]; live.res[k] = ls.res[k]; } live.former[0] = da; live.former[1] = dc;
        for (int i = 0; i < kEnvs; ++i) live.env[i] = en[i];
        for (int i = 0; i < kLfos; ++i) live.lfo[i] = x.l[i].ph;
        for (int o = 0; o < kOscs; ++o) { const auto* zn = zone (o, x.osc[(size_t) o].zone); const float N = (float) std::max ((size_t) 1, zn ? zn->s->data.size() : 1); live.zone[o] = (float) x.osc[(size_t) o].zone; live.head2[o] = (float) (x.osc[(size_t) o].spos / N); for (int j = 0; j < Osc::kGrains; ++j) { auto& gr = x.osc[(size_t) o].gr[(size_t) j]; const float w = gr.on && gr.dur > 0 ? gr.age / gr.dur : 0; live.grain[o][j] = (float) gr.pos / N; live.size[o][j] = 4 * w * (1 - w); } }
    }

    void strike (int n, float v, double dur)
    {
        while (n > 127) n -= 12; while (n < 0) n += 12; for (size_t i = 0; i < arp.offs.size(); ++i) if (arp.offs[i].n == n) { arp.offs.erase (arp.offs.begin() + (long) i); playOff (n); break; }
        playOn (n, std::clamp (v, 0.01f, 1.0f)); if (arp.offs.size() < 200) arp.offs.push_back ({ n, dur });
    }
    // Welcher Schritt beim c-ten Mal dran ist, -1 = zu Ende
    int seqStep (long c, int n) { c = std::max (0l, c); const long k = c % n; switch ((int) p[pSeqDir]) { case 1: return (int) (n - 1 - k); case 2: { const long m = std::max (1, 2 * n - 2), z = c % m; return (int) (z < n ? z : m - z); } case 3: { const long z = c % (2 * n); return (int) (z < n ? z : 2 * n - 1 - z); } case 4: return std::min (n - 1, (int) (grng.uni() * (float) n)); case 5: return c < n ? (int) c : -1; default: return (int) k; } }
    void newMode (int m) { for (auto& o : arp.offs) playOff (o.n); arp.offs.clear(); arp.keys.clear(); arp.shown = -1; arp.count = 0; lastMode = m; std::fill (seqVal, seqVal + 8, 0.0f); }
    void autoplay()      // Arpeggiator, Step-Sequencer oder nur Parameterspuren
    {
        const double inc = (double) kBlock / sr * bpm / 60; for (size_t i = 0; i < arp.offs.size();) { if ((arp.offs[i].t -= inc) <= 0) { const int n = arp.offs[i].n; arp.offs.erase (arp.offs.begin() + (long) i); playOff (n); } else ++i; }
        const int mode = (int) p[pArpOn]; if (mode != lastMode) newMode (mode); if (mode == 0 || mode == 3 || p[pArpLatch] < 0.5f) arp.keys.erase (std::remove_if (arp.keys.begin(), arp.keys.end(), [this] (auto& k) { return ! arp.phys[k.n]; }), arp.keys.end());
        const double len = divBeats ((int) p[pArpLen]), sw = gp[pArpSwing]; const long st = Arp::stepAt (arp.beat, len, sw); const bool step = st != arp.last;
        if (mode == 1 && ! arp.keys.empty())
        {
            if (step)
            {
                arp.last = st; const int reset = (int) p[pArpReset]; if (reset && arp.count >= reset) { arp.count = 0; arp.index = 0; } const int L = std::max (1, Arp::length (p)), k = (int) (arp.count % L); ++arp.count; arp.shown = k; const float ac = Arp::accent (p, k);
                if (ac > 0.02f)
                {
                    auto& s = arp.sorted; s.assign (arp.keys.begin(), arp.keys.end()); const int so = (int) p[pArpSort], vm = (int) p[pArpVel]; const float fixed = vm == 1 ? s.front().v : s.back().v;
                    if (so == 1) std::reverse (s.begin(), s.end()); else if (so == 2 || so == 6) std::sort (s.begin(), s.end(), [] (auto& a, auto& b) { return a.n < b.n; }); else if (so == 3) std::sort (s.begin(), s.end(), [] (auto& a, auto& b) { return a.n > b.n; }); else if (so == 4) std::sort (s.begin(), s.end(), [] (auto& a, auto& b) { return a.v != b.v ? a.v < b.v : a.n < b.n; }); else if (so == 5) std::sort (s.begin(), s.end(), [] (auto& a, auto& b) { return a.v != b.v ? a.v > b.v : a.n < b.n; });
                    const double dur = (Arp::onset (st + 1, len, sw) - Arp::onset (st, len, sw)) * gp[pArpGate] + (gp[pArpGate] > 0.995f ? 1.5 * inc : 0); auto hit = [&] (int n, float v)
                    {
                        strike (n, (vm ? fixed : v) * (0.35f + 0.65f * ac), dur);
                    };
                    if (so == 6) { const int root = s[0].n; s.resize (1); auto* q = arp.pick (s, p); const int up = q ? q->n - root : 0; for (auto& k : arp.keys) hit (k.n + up, k.v); }      // Chord: alle Noten zusammen, Algorithm waehlt nur die Oktave
                    else if (auto* q = arp.pick (s, p)) hit (q->n, q->v);
                    ++arp.index;
                }
            }
        }
        else if (mode >= 2 && (mode == 3 || ! arp.keys.empty()))
        {
            const int n = (int) p[pSeqN]; const bool one = p[pSeqDir] > 5.5f, held = mode == 3 && std::any_of (arp.phys, arp.phys + 128, [] (bool z) { return z; });
            if (one ? single : step && (mode == 2 || held || playing || newest))
            {
                arp.last = st; single = false; if (p[pSeqReset] > 0.5f && p[pSeqReset] < 1.5f && ! one) arp.count = playing ? std::max (0l, st) : arp.count; const int k = seqStep (arp.count, n); ++arp.count; arp.shown = k;
                if (k >= 0)
                {
                    for (int j = 0; j < 8; ++j) seqVal[j] = pat[(size_t) sq (qParam + j, k)]; const float gt = pat[(size_t) sq (qGate, k)] * gp[pArpGate], v = pat[(size_t) sq (qVel, k)];
                    if (mode == 2 && pat[(size_t) sq (qOn, k)] > 0.5f && gt > 0.01f && v > 0.005f)
                    {
                        const double dur = (Arp::onset (st + 1, len, sw) - Arp::onset (st, len, sw)) * gt + (gt > 0.995f ? 1.5 * inc : 0); arp.sorted.assign (arp.keys.begin(), arp.keys.end());
                        for (auto& q : arp.sorted) { int m = q.n + (int) std::lround (pat[(size_t) sq (qPitch, k)]); m = toScale (m, (int) p[pSeqScale], (int) p[pSeqRoot]); strike (m, v * (0.35f + 0.65f * q.v), dur); }
                    }
                }
            }
        }
        else { arp.shown = -1; if (step) arp.last = st; }
        arp.beat += inc; live.arpStep = (float) arp.shown;
    }
    void block()
    {
        extVoice = false; for (int s = 0; s < kSlots; ++s) { const int i = (int) p[pSlot0 + s * 3 + 1] - kDst; if (i >= 0 && p[pSlot0 + s * 3] > 0.5f && i < (int) extDst().size() && ! extDst()[(size_t) i].global) extVoice = true; }
        if (! newest) globals (lastSrc); std::copy_n (p, kParams, gp); extend (gp, lastSrc, true); if (extVoice) extend (gp, lastSrc, false);
        autoplay(); gkx.go (gp, kBlock / sr, grng, bpm, playing ? arp.beat : -1.0); for (int i = 0; i < kLfos; ++i) glfo[i].go (gp + lfo (i, 0), kBlock / sr, grng, bpm, playing ? arp.beat : -1.0);
        float L[kBlock] = {}, R[kBlock] = {};
        newest = 0; for (auto& x : v) if (x.active()) newest = std::max (newest, x.age);
        live.on = newest != 0;
        for (int o = 0; o < kOscs; ++o) gtrav[o] = std::fmod (gtrav[o] + travelSpeed (p[osc (o, oM4)]) * kBlock / sr, 6600.0f);       // laeuft fuer alle Noten gemeinsam
        for (size_t i = 0; i < v.size(); ++i) { if (v[i].active()) voice (v[i], L, R); live.voice[i].store (v[i].active() ? std::max (v[i].e[0].v, v[i].rw.left()) : 0, std::memory_order_relaxed); }
        const float vol = std::pow (10.0f, (p[pMaster] + p[pPatch]) / 20); fx.run (L, R, gp, bpm, 0.38f * std::pow (10.0f, p[pPatch] / 20)); live.comp = fx.red;
        { float s = 0; for (int i = 0; i < kBlock; ++i) s += L[i] + R[i]; if (! std::isfinite (s)) { std::fill (L, L + kBlock, 0.0f); std::fill (R, R + kBlock, 0.0f); for (auto& x : v) for (auto& e : x.e) e = Env(); for (auto& w : fx.was) w = false; fx.env = 0; } }      // Notbremse: ein ungueltiger Wert darf nicht haengen bleiben
        live.fxph[0] = fx.cph; live.fxph[1] = fx.fph; live.fxph[2] = fx.pph; live.fxph[3] = fx.tph;
        for (int i = 0; i < kBlock; ++i)
        {
            const float l = L[i], r = R[i];
            master += (vol - master) * 0.002f;
            ol[i] = l * master * 0.38f; or_[i] = r * master * 0.38f; if (! open) { ol[i] = lim (ol[i]); or_[i] = lim (or_[i]); }
            const auto h = live.head.load (std::memory_order_relaxed); live.scope[h & 4095].store (0.5f * (ol[i] + or_[i]), std::memory_order_relaxed); live.head.store (h + 1, std::memory_order_release);
            pk[0] = std::max (pk[0] * 0.99985f, std::abs (ol[i])); pk[1] = std::max (pk[1] * 0.99985f, std::abs (or_[i]));
        }
        live.peak[0] = pk[0]; live.peak[1] = pk[1];
    }
};
} // namespace osmia
