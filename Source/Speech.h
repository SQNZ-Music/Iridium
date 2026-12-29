// Spracheingabe: Text -> Laute (Deutsch oder Englisch) -> bewegte Formanten -> bis zu 128 Wellen. Eigene Regeln, ohne JUCE.
#pragma once
#include "Import.h"
#include <map>
namespace osmia
{
namespace speech
{
// f1..f3 Formanten, av Stimme, an Rauschen um fc (bw in Oktaven), ms Dauer. stop: 1 Verschluss stimmlos, 2 stimmhaft
struct Phone { float f1, f2, f3, av, an, fc, bw, ms; int stop; };
inline const std::map<std::string, Phone>& phones()
{
    static const std::map<std::string, Phone> m {
        { "a:", { 760, 1250, 2550, 1, 0, 0, 1, 190, 0 } }, { "a", { 720, 1300, 2500, 1, 0, 0, 1, 110, 0 } }, { "e:", { 380, 2250, 2850, 0.9f, 0, 0, 1, 180, 0 } }, { "E", { 550, 1850, 2550, 1, 0, 0, 1, 105, 0 } }, { "E:", { 560, 1900, 2600, 1, 0, 0, 1, 180, 0 } },
        { "i:", { 280, 2300, 3050, 0.85f, 0, 0, 1, 170, 0 } }, { "I", { 390, 2000, 2650, 0.9f, 0, 0, 1, 90, 0 } }, { "o:", { 400, 780, 2450, 1, 0, 0, 1, 185, 0 } }, { "O", { 570, 980, 2500, 1, 0, 0, 1, 105, 0 } }, { "O:", { 560, 880, 2500, 1, 0, 0, 1, 180, 0 } }, { "u:", { 310, 760, 2300, 0.95f, 0, 0, 1, 175, 0 } }, { "U", { 410, 1000, 2350, 0.95f, 0, 0, 1, 90, 0 } },
        { "2:", { 390, 1480, 2250, 0.95f, 0, 0, 1, 180, 0 } }, { "9", { 520, 1500, 2350, 1, 0, 0, 1, 105, 0 } }, { "y:", { 290, 1700, 2150, 0.85f, 0, 0, 1, 170, 0 } }, { "Y", { 390, 1550, 2300, 0.9f, 0, 0, 1, 95, 0 } }, { "@", { 480, 1450, 2450, 0.7f, 0, 0, 1, 65, 0 } }, { "6", { 620, 1250, 2450, 0.8f, 0, 0, 1, 90, 0 } },
        { "{", { 680, 1720, 2450, 1, 0, 0, 1, 140, 0 } }, { "V", { 640, 1200, 2450, 1, 0, 0, 1, 105, 0 } }, { "A", { 740, 1100, 2450, 1, 0, 0, 1, 150, 0 } }, { "3", { 480, 1350, 1700, 0.95f, 0, 0, 1, 165, 0 } }, { "R", { 420, 1250, 1650, 0.8f, 0, 0, 1, 80, 0 } },
        { "m", { 280, 950, 2200, 0.5f, 0, 0, 1, 85, 0 } }, { "n", { 280, 1650, 2550, 0.5f, 0, 0, 1, 75, 0 } }, { "N", { 280, 2100, 2700, 0.45f, 0, 0, 1, 90, 0 } }, { "l", { 340, 1250, 2700, 0.65f, 0, 0, 1, 70, 0 } }, { "r", { 480, 1250, 2250, 0.5f, 0.06f, 1300, 1, 65, 0 } }, { "j", { 280, 2250, 3000, 0.7f, 0, 0, 1, 60, 0 } }, { "w", { 300, 680, 2200, 0.7f, 0, 0, 1, 70, 0 } },
        { "v", { 280, 1200, 2300, 0.4f, 0.06f, 5000, 1.5f, 65, 0 } }, { "z", { 280, 1700, 2600, 0.4f, 0.18f, 6200, 0.55f, 75, 0 } }, { "Z", { 280, 1800, 2400, 0.4f, 0.2f, 2900, 0.6f, 80, 0 } }, { "D", { 300, 1400, 2600, 0.45f, 0.05f, 5500, 1.2f, 55, 0 } },
        { "f", { 350, 1200, 2300, 0, 0.12f, 5000, 1.8f, 95, 0 } }, { "s", { 350, 1700, 2600, 0, 0.38f, 6400, 0.5f, 110, 0 } }, { "S", { 350, 1800, 2400, 0, 0.42f, 2800, 0.6f, 115, 0 } }, { "C", { 300, 2200, 2900, 0, 0.26f, 3600, 0.55f, 95, 0 } }, { "x", { 500, 1200, 2400, 0, 0.26f, 1400, 0.7f, 95, 0 } }, { "h", { 0, 0, 0, 0, 0.12f, 1500, 1.2f, 60, 0 } }, { "T", { 350, 1500, 2600, 0, 0.1f, 5800, 1.4f, 90, 0 } },
        { "p", { 300, 800, 2200, 0, 0.35f, 900, 1, 110, 1 } }, { "t", { 300, 1750, 2650, 0, 0.45f, 4300, 0.8f, 105, 1 } }, { "k", { 300, 1900, 2400, 0, 0.42f, 1900, 0.6f, 115, 1 } }, { "b", { 250, 850, 2200, 0.3f, 0.12f, 800, 1, 75, 2 } }, { "d", { 250, 1750, 2650, 0.3f, 0.2f, 3800, 0.8f, 70, 2 } }, { "g", { 250, 1900, 2400, 0.3f, 0.2f, 1900, 0.6f, 75, 2 } }, { "_", { 0, 0, 0, 0, 0, 0, 1, 130, 0 } } };
    return m;
}
inline bool vowel (const std::string& p) { static const std::string v = "aeEiIoOuU29yY@6{VA3"; return v.find (p[0]) != std::string::npos; }

// UTF-8 lesen, klein schreiben. Umlaute werden zu 1 ae, 2 oe, 3 ue, 4 ss
inline std::vector<std::string> words (const std::string& t, bool german)
{
    std::vector<std::string> w (1); static const char* dd[] = { "null", "eins", "zwei", "drei", "vier", "f3nf", "sechs", "sieben", "acht", "neun" }; static const char* de[] = { "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine" };
    for (size_t i = 0; i < t.size(); ++i)
    {
        const auto c = (unsigned char) t[i]; if (c == 0xc3 && i + 1 < t.size()) { const auto d = (unsigned char) t[++i]; const char* r = d == 0xa4 || d == 0x84 ? "1" : d == 0xb6 || d == 0x96 ? "2" : d == 0xbc || d == 0x9c ? "3" : d == 0x9f ? "4" : d == 0xa9 || d == 0xa8 || d == 0x89 ? "e" : ""; w.back() += r; }
        else if (c >= '0' && c <= '9') { if (! w.back().empty()) w.emplace_back(); w.back() = (german ? dd : de)[c - '0']; w.emplace_back(); }
        else if (std::isalpha (c)) w.back() += (char) std::tolower (c); else if (c != '\'' && c < 128 && ! w.back().empty()) w.emplace_back();
    }
    w.erase (std::remove (w.begin(), w.end(), std::string()), w.end()); return w;
}
inline void put (std::vector<std::string>& o, const char* s) { std::string a; for (; ; ++s) { if (*s == ' ' || ! *s) { if (! a.empty()) o.push_back (a); a.clear(); if (! *s) break; } else a += *s; } }

inline std::vector<std::string> german (const std::string& w)
{
    std::vector<std::string> o; const size_t n = w.size(); auto at = [&] (size_t i) { return i < n ? w[i] : ' '; }; auto vo = [] (char c) { return std::string ("aeiouy123").find (c) != std::string::npos; }; auto is = [&] (size_t i, const char* s) { return w.compare (i, std::strlen (s), s) == 0; };
    static const std::map<std::string, const char*> D { { "und", "U n t" }, { "die", "d i:" }, { "wir", "v i: 6" }, { "ihr", "i: 6" }, { "der", "d e: 6" }, { "er", "e: 6" }, { "den", "d e: n" }, { "das", "d a s" }, { "was", "v a s" }, { "es", "E s" }, { "ist", "I s t" }, { "in", "I n" }, { "im", "I m" }, { "an", "a n" }, { "am", "a m" }, { "um", "U m" }, { "bin", "b I n" }, { "ich", "I C" }, { "mit", "m I t" }, { "von", "f O n" }, { "bis", "b I s" }, { "hat", "h a t" }, { "ab", "a p" }, { "musik", "m u z i: k" }, { "synthesizer", "z Y n t @ s a I z 6" }, { "synth", "z Y n t" }, { "computer", "k O m p j u: t 6" }, { "iridium", "i r i: d I U m" }, { "osmia", "O s m I a" }, { "waldorf", "v a l d O 6 f" }, { "biene", "b i: n @" }, { "techno", "t E C n o:" }, { "sound", "z a U n t" }, { "baby", "b e: b I" } };
    if (auto k = D.find (w); k != D.end()) { put (o, k->second); return o; }
    // Laenge: lang vor h, ss-Zeichen, Doppelvokal, einem einzelnen Konsonanten; kurz vor zweien
    auto longv = [&] (size_t i) { const char a = at (i + 1), b = at (i + 2); if (a == 'h' || a == '4') return true; if (a == ' ') return true; if (vo (a)) return false; if (a == 'g' && b == ' ' && at (i) == 'i') return false; if (a == 'c' || a == 'x' || a == 'n' && b == 'g') return a == 'c' && b == 'h' && at (i) != 'i' && at (i) != 'a' ? false : false; if (b == ' ') return a != 'n' && a != 'm' && a != 's' ? true : at (i) != 'e' && n > 2 && a != 's'; return vo (b) || (is (i + 1, "sch") ? false : (a == 'b' || a == 'd' || a == 'g') && (b == 'r' || b == 'l')); };
    for (size_t i = 0; i < n;)
    {
        const char c = w[i], p = i ? w[i - 1] : ' ', a = at (i + 1); const bool end = i + 1 == n;
        if (is (i, "sch")) { put (o, "S"); i += 3; } else if (is (i, "chs")) { put (o, "k s"); i += 3; }
        else if (is (i, "ch")) { put (o, p == 'a' || p == 'o' || p == 'u' ? "x" : i == 0 && vo (at (2)) && at (2) != 'e' && at (2) != 'i' ? "k" : i == 0 && ! vo (at (2)) ? "k" : "C"); i += 2; }
        else if (is (i, "ck")) { put (o, "k"); i += 2; } else if (is (i, "tz")) { put (o, "t s"); i += 2; } else if (is (i, "ph")) { put (o, "f"); i += 2; } else if (is (i, "th")) { put (o, "t"); i += 2; } else if (is (i, "qu")) { put (o, "k v"); i += 2; } else if (is (i, "ng")) { put (o, "N"); i += 2; } else if (is (i, "nk")) { put (o, "N k"); i += 2; } else if (is (i, "dt")) { put (o, "t"); i += 2; }
        else if (is (i, "tion")) { put (o, "t s I o: n"); i += 4; } else if (i == 0 && (is (i, "sp") || is (i, "st"))) { put (o, a == 'p' ? "S p" : "S t"); i += 2; }
        else if (is (i, "ei") || is (i, "ai") || is (i, "ey") || is (i, "ay")) { put (o, "a I"); i += 2; } else if (is (i, "eu") || is (i, "1u")) { put (o, "O Y"); i += 2; } else if (is (i, "au")) { put (o, "a U"); i += 2; }
        else if (is (i, "ieh")) { put (o, "i:"); i += 3; } else if (is (i, "ie")) { put (o, "i:"); i += 2; } else if (is (i, "aa")) { put (o, "a:"); i += 2; } else if (is (i, "ee")) { put (o, "e:"); i += 2; } else if (is (i, "oo")) { put (o, "o:"); i += 2; }
        else if (c == 'h') { if (i == 0 || (vo (a) && ! vo (p)) || (vo (p) && vo (a) && a != 'e')) put (o, "h"); ++i; }
        else if (is (i, "er") && i + 2 == n && i) { put (o, "6"); i += 2; } else if (c == 'e' && i && (end || (i + 2 == n && (a == 'n' || a == 'l' || a == 'm' || a == 's' || a == 't')))) { put (o, "@"); ++i; }
        else if (i == 0 && n > 4 && (is (i, "ge") || is (i, "be")) && ! vo (at (2)) && ! (at (2) == at (3))) { put (o, c == 'g' ? "g @" : "b @"); i += 2; }
        else if (vo (c))
        {
            const bool l = longv (i); const char* s = c == 'a' ? (l ? "a:" : "a") : c == 'e' ? (l ? "e:" : "E") : c == 'i' ? (l ? "i:" : "I") : c == 'o' ? (l ? "o:" : "O") : c == 'u' ? (l ? "u:" : "U") : c == '1' ? (l ? "E:" : "E") : c == '2' ? (l ? "2:" : "9") : (l ? "y:" : "Y"); put (o, s); ++i; if (at (i) == 'h' && ! vo (at (i + 1))) ++i;
        }
        else if (c == 'r') { put (o, vo (p) && ! vo (a) ? "6" : "r"); i += a == 'r' ? 2 : 1; } else if (c == '4') { put (o, "s"); ++i; } else if (c == 's') { put (o, a == 's' ? "s" : vo (a) && (i == 0 || vo (p) || p == 'n' || p == 'l' || p == 'r') ? "z" : "s"); i += a == 's' ? 2 : 1; }
        else if (c == 'z') { put (o, "t s"); i += a == 'z' ? 2 : 1; } else if (c == 'x') { put (o, "k s"); ++i; } else if (c == 'v') { put (o, "f"); ++i; } else if (c == 'w') { put (o, "v"); ++i; } else if (c == 'c') { put (o, a == 'e' || a == 'i' ? "t s" : "k"); ++i; } else if (c == 'q') { put (o, "k"); ++i; }
        else
        {
            const bool fin = end || (! vo (a) && a != 'l' && a != 'r' && a != c); std::string s (1, c); if (fin && c == 'b') s = "p"; if (fin && c == 'd') s = "t"; if (fin && c == 'g') s = p == 'i' && end ? "C" : "k"; put (o, s.c_str()); i += a == c ? 2 : 1;
        }
    }
    return o;
}
inline std::vector<std::string> english (const std::string& w)
{
    std::vector<std::string> o; const size_t n = w.size(); auto at = [&] (size_t i) { return i < n ? w[i] : ' '; }; auto vo = [] (char c) { return std::string ("aeiouy").find (c) != std::string::npos; }; auto is = [&] (size_t i, const char* s) { return w.compare (i, std::strlen (s), s) == 0; };
    static const std::map<std::string, const char*> D { { "the", "D @" }, { "a", "@" }, { "i", "a I" }, { "im", "a I m" }, { "you", "j u:" }, { "your", "j O: R" }, { "are", "A R" }, { "is", "I z" }, { "was", "w V z" }, { "we", "w i:" }, { "he", "h i:" }, { "she", "S i:" }, { "me", "m i:" }, { "be", "b i:" }, { "to", "t u:" }, { "do", "d u:" }, { "of", "V v" }, { "and", "{ n d" }, { "my", "m a I" }, { "by", "b a I" }, { "one", "w V n" }, { "two", "t u:" }, { "three", "T R i:" }, { "four", "f O: R" }, { "five", "f a I v" }, { "eight", "E I t" }, { "zero", "z I R O U" }, { "seven", "s E v @ n" }, { "hello", "h E l O U" }, { "love", "l V v" }, { "come", "k V m" }, { "some", "s V m" }, { "have", "h { v" }, { "give", "g I v" }, { "live", "l I v" }, { "what", "w V t" }, { "who", "h u:" }, { "where", "w E R" }, { "there", "D E R" }, { "world", "w 3 l d" }, { "word", "w 3 d" }, { "work", "w 3 k" }, { "music", "m j u: z I k" }, { "machine", "m @ S i: n" }, { "computer", "k @ m p j u: t 3" }, { "robot", "R O U b A t" }, { "robots", "R O U b A t s" }, { "synth", "s I n T" }, { "synthesizer", "s I n T @ s a I z 3" }, { "bass", "b E I s" }, { "future", "f j u: tS 3" }, { "beautiful", "b j u: t I f U l" }, { "heart", "h A R t" }, { "people", "p i: p @ l" }, { "money", "m V n I" }, { "body", "b A d I" }, { "very", "v E R I" }, { "any", "E n I" }, { "many", "m E n I" }, { "water", "w O: t 3" }, { "wave", "w E I v" }, { "said", "s E d" }, { "says", "s E z" }, { "no", "n O U" }, { "go", "g O U" }, { "so", "s O U" }, { "high", "h a I" }, { "electric", "I l E k t R I k" }, { "iridium", "I R I d I @ m" }, { "osmia", "O z m I @" }, { "yes", "j E s" }, { "this", "D I s" }, { "with", "w I D" }, { "put", "p U t" }, { "sure", "S U R" }, { "sugar", "S U g 3" }, { "house", "h a U s" }, { "touch", "t V tS" }, { "young", "j V N" }, { "again", "@ g E n" }, { "other", "V D 3" }, { "mother", "m V D 3" }, { "brother", "b R V D 3" } };
    if (auto k = D.find (w); k != D.end()) put (o, k->second);
    else for (size_t i = 0; i < n;)
    {
        const char c = w[i], a = at (i + 1), b = at (i + 2); const bool end = i + 1 == n, magic = ! vo (a) && a != ' ' && a != 'x' && b == 'e' && (i + 3 == n || (i + 4 == n && (at (i + 3) == 's' || at (i + 3) == 'd' || at (i + 3) == 'r')));
        if (is (i, "tion") || is (i, "sion")) { put (o, "S @ n"); i += 4; } else if (is (i, "ture") && i + 4 == n) { put (o, "tS 3"); i += 4; } else if (is (i, "igh")) { put (o, "a I"); i += i + 3 < n && at (i + 3) == 't' ? 3 : 3; } else if (is (i, "ough")) { put (o, "O:"); i += 4; } else if (is (i, "tch")) { put (o, "tS"); i += 3; }
        else if (is (i, "ch")) { put (o, "tS"); i += 2; } else if (is (i, "sh")) { put (o, "S"); i += 2; } else if (is (i, "th")) { put (o, i && vo (w[i - 1]) && b == 'e' ? "D" : "T"); i += 2; } else if (is (i, "ph")) { put (o, "f"); i += 2; } else if (is (i, "wh")) { put (o, "w"); i += 2; } else if (is (i, "qu")) { put (o, "k w"); i += 2; } else if (is (i, "ck")) { put (o, "k"); i += 2; } else if (is (i, "ng")) { put (o, "N"); i += 2; } else if (is (i, "nk")) { put (o, "N k"); i += 2; } else if (i == 0 && is (i, "kn")) { put (o, "n"); i += 2; } else if (i == 0 && is (i, "wr")) { put (o, "R"); i += 2; } else if (is (i, "dge")) { put (o, "dZ"); i += 3; }
        else if (is (i, "all")) { put (o, "O: l"); i += 3; } else if (is (i, "alk")) { put (o, "O: k"); i += 3; } else if (is (i, "ear")) { put (o, "I R"); i += 3; } else if (is (i, "air") || (is (i, "are") && i + 3 == n)) { put (o, "E R"); i += 3; } else if (is (i, "ire") && i + 3 == n) { put (o, "a I R"); i += 3; } else if (is (i, "ore")) { put (o, "O: R"); i += 3; } else if (is (i, "our")) { put (o, "a U R"); i += 3; }
        else if (is (i, "ee") || is (i, "ea")) { put (o, "i:"); i += 2; } else if (is (i, "oo")) { put (o, b == 'k' ? "U" : "u:"); i += 2; } else if (is (i, "ou")) { put (o, "a U"); i += 2; } else if (is (i, "ow")) { put (o, i + 2 == n ? "O U" : "a U"); i += 2; } else if (is (i, "oa")) { put (o, "O U"); i += 2; } else if (is (i, "oi") || is (i, "oy")) { put (o, "O I"); i += 2; } else if (is (i, "ai") || is (i, "ay") || is (i, "ei") || is (i, "ey")) { put (o, "E I"); i += 2; } else if (is (i, "au") || is (i, "aw")) { put (o, "O:"); i += 2; } else if (is (i, "ew") || is (i, "ue")) { put (o, "u:"); i += 2; } else if (is (i, "ie")) { put (o, i + 2 == n ? "a I" : "i:"); i += 2; }
        else if (is (i, "ar") && ! vo (b)) { put (o, "A R"); i += 2; } else if (is (i, "or") && ! vo (b)) { put (o, "O: R"); i += 2; } else if ((is (i, "er") || is (i, "ir") || is (i, "ur")) && ! vo (b)) { put (o, "3"); i += 2; }
        else if (c == 'e' && end && i) ++i; else if (is (i, "le") && i + 2 == n && i && ! vo (w[i - 1])) { put (o, "@ l"); i += 2; } else if (is (i, "ed") && i + 2 == n && i) { const char q = w[i - 1]; put (o, q == 't' || q == 'd' ? "I d" : q == 'k' || q == 'p' || q == 's' || q == 'f' ? "t" : "d"); i += 2; }
        else if (c == 'y') { put (o, i == 0 ? "j" : end ? (n < 5 ? "a I" : "I") : "I"); ++i; }
        else if (vo (c)) { const bool open = end; const char* s = c == 'a' ? (magic ? "E I" : end ? "@" : "{") : c == 'e' ? (magic || open ? "i:" : "E") : c == 'i' ? (magic || open ? "a I" : (is (i, "ind") || is (i, "ild")) && i + 3 == n ? "a I" : "I") : c == 'o' ? (magic || open || (is (i, "old") || is (i, "ost")) ? "O U" : "A") : (magic ? "u:" : "V"); put (o, s); ++i; }
        else if (c == 'c') { put (o, a == 'e' || a == 'i' || a == 'y' ? "s" : "k"); i += a == 'c' ? 2 : 1; } else if (c == 'g') { put (o, (a == 'e' || a == 'i') && i ? "dZ" : "g"); i += a == 'g' ? 2 : 1; } else if (c == 'j') { put (o, "dZ"); ++i; } else if (c == 'x') { put (o, "k s"); ++i; } else if (c == 'r') { put (o, "R"); i += a == 'r' ? 2 : 1; } else if (c == 'q') { put (o, "k"); ++i; }
        else if (c == 's') { put (o, a == 's' ? "s" : (end && i && std::string ("bdglmnrvaeiouyw").find (w[i - 1]) != std::string::npos) || (i && vo (w[i - 1]) && a == 'e' && i + 2 == n) ? "z" : "s"); i += a == 's' ? 2 : 1; }
        else { put (o, std::string (1, c).c_str()); i += a == c ? 2 : 1; }
    }
    std::vector<std::string> q; for (auto& x : o) if (x == "tS") put (q, "t S"); else if (x == "dZ") put (q, "d Z"); else q.push_back (x); return q;
}
} // namespace speech

constexpr float kSpeechHz = 130.8128f;      // C3 (48): dort klingt der Text mit Keytrack 0 und Spectrum -1 Oktave natuerlich
// Ergebnis: Wellen zu je 2048 Werten, seconds = Dauer, lautschrift zum Anzeigen
inline std::vector<float> speak (const std::string& text, bool de, double& seconds, std::string* script = nullptr)
{
    using namespace speech; std::vector<std::string> ph; for (auto& w : words (text, de)) { if (! ph.empty()) ph.push_back ("_"); auto q = de ? german (w) : english (w); ph.insert (ph.end(), q.begin(), q.end()); } while (! ph.empty() && ph.back() == "_") ph.pop_back(); if (ph.empty()) return {};
    if (script) { script->clear(); for (auto& x : ph) *script += (script->empty() ? "" : " ") + x; }
    // Spuren im Raster von 4 ms: 0-2 Formanten, 3 Stimme, 4 Rauschen, 5 Mitte, 6 Breite, 7 Hauch (Rauschen durch die Formanten)
    std::vector<std::array<float, 8>> t; const auto& P = phones(); constexpr float step = 0.004f;
    for (size_t i = 0; i < ph.size(); ++i)
    {
        const auto it = P.find (ph[i]); if (it == P.end()) continue; auto x = it->second; if (x.f1 < 1) for (size_t k = i + 1; k < ph.size(); ++k) if (const auto z = P.find (ph[k]); z != P.end() && z->second.f1 > 1) { x.f1 = z->second.f1; x.f2 = z->second.f2; x.f3 = z->second.f3; break; } if (x.f1 < 1) { x.f1 = 500; x.f2 = 1500; x.f3 = 2500; }
        float ms = x.ms; if (i + 1 == ph.size() || ph[i + 1] == "_") ms *= vowel (ph[i]) ? 1.45f : 1.15f; const int n = std::max (3, (int) (ms * 0.001f / step)); const bool nextv = i + 1 < ph.size() && vowel (ph[i + 1]);
        for (int k = 0; k < n; ++k)
        {
            std::array<float, 8> f { x.f1, x.f2, x.f3, x.av, x.an, std::max (200.0f, x.fc), x.bw, 0 };
            if (x.stop) { const float ms_ = (float) k * 4; const float cl = x.stop == 1 ? 58 : 48; if (ms_ < cl) { f[3] = x.stop == 2 ? 0.12f : 0; f[4] = 0; } else { f[3] = x.stop == 2 ? 0.45f : 0; f[4] = ms_ < cl + 14 ? x.an : 0; if (x.stop == 1) f[7] = ms_ >= cl + 8 && nextv ? 0.16f : 0; } }
            if (ph[i] == "h") { f[4] = 0.03f; f[7] = 0.6f; } t.push_back (f);
        }
    }
    const size_t n = t.size(); auto smooth = [&] (int c, int w) { std::vector<float> a (n); for (int pass = 0; pass < 2; ++pass) { for (size_t i = 0; i < n; ++i) { float s = 0; int m = 0; for (int k = -w; k <= w; ++k) { const long q = (long) i + k; if (q < 0 || q >= (long) n) continue; s += t[(size_t) q][(size_t) c]; ++m; } a[i] = s / (float) m; } for (size_t i = 0; i < n; ++i) t[i][(size_t) c] = a[i]; } };
    for (int c = 0; c < 3; ++c) smooth (c, 7); smooth (3, 2); smooth (4, 1); smooth (5, 1); smooth (6, 1); smooth (7, 1); for (size_t k = 0; k < 4 && k < n; ++k) for (int c : { 3, 4, 7 }) { t[k][(size_t) c] *= (float) k / 4; t[n - 1 - k][(size_t) c] *= (float) k / 4; }
    seconds = (double) n * step; const int frames = std::clamp ((int) (seconds / 0.010), 8, (int) kMaxWaves); constexpr size_t N = Tables::size; std::vector<float> o ((size_t) frames * N); Rng r;
    for (int f = 0; f < frames; ++f)
    {
        const float x = (float) f / (float) (frames - 1) * (float) (n - 1); const auto i0 = std::min (n - 1, (size_t) x), i1 = std::min (n - 1, i0 + 1); const float u = x - (float) i0; std::array<float, 8> q; for (size_t c = 0; c < 8; ++c) q[c] = t[i0][c] + u * (t[i1][c] - t[i0][c]);
        std::vector<Tables::C> a (N); const float F[5] = { q[0], q[1], q[2], 3500, 4500 }, B[5] = { 70, 95, 140, 220, 300 };
        for (int k = 1; k <= 90; ++k)
        {
            const float hz = kSpeechHz * (float) k; Tables::C h (1, 0); for (int j = 0; j < 5; ++j) h *= F[j] * F[j] / Tables::C (F[j] * F[j] - hz * hz, hz * B[j]); const Tables::C rnd = std::polar (1.0f, kTwoPi * r.uni());
            const float oct = std::log2 (hz / q[5]) / q[6], nz = q[4] * std::exp (-1.2f * oct * oct) * 0.55f; Tables::C z = h * (q[3] * 0.32f / std::pow ((float) k, 0.75f)) + rnd * nz + h * rnd * (q[7] * 0.09f);
            z *= Tables::C (0.5f, 0); a[(size_t) k] = z; a[N - (size_t) k] = std::conj (z);
        }
        Tables::fft (a, true); for (size_t i = 0; i < N; ++i) o[(size_t) f * N + i] = a[i].real();
    }
    return o;
}
// Texte der sprechenden Werksklaenge
inline const char* sayText (int k, bool& german) { german = k == 4; return k == 1 ? "osmia" : k == 2 ? "honey machine" : k == 3 ? "one two three four" : "leise weht der Wind"; }
// Reglerstellung fuer Travel, bei der die Tabelle in so vielen Sekunden einmal durchlaeuft
inline float travelKnob (double seconds) { return 0.5f + 0.5f * (float) std::min (1.0, std::sqrt (0.5 / std::max (0.05, seconds))); }
} // namespace osmia
