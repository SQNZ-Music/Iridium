#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

// Alles, was nicht genannt ist, steht auf dem Standardwert (Klangregler m0-m4: Standard der gewaehlten Synthese).
// vol gleicht die Lautheit an: Vierklang mit Velocity 100 bei etwa -22 LUFS.
// osc1_m0 grosser Knopf, m1/m2 daneben, m3/m4 darunter. env0 Amp, env1/2 Filter 1/2, env3-5 Free 1-3.
struct Preset { std::string name; std::vector<std::pair<std::string, float>> v; };

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> all = [] { std::vector<Preset> p {
        { "Init", { { "vol", -12.5f } } },
        { "Glass Horizon", { { "vol", -4.5f }, { "osc1_table", 3 }, { "osc1_m0", .25f }, { "osc1_uni", 4 }, { "osc1_det", .45f }, { "osc1_lvl", .7f }, { "osc2_table", 2 }, { "osc2_m0", .4f }, { "osc2_semi", -12 }, { "osc2_uni", 2 }, { "osc2_lvl", .5f },
                             { "cut1", 2600 }, { "env0_a", 1.2f }, { "env0_d", 3 }, { "env0_r", 2.8f }, { "lfo1_rt", .09f }, { "mod1_src", 1 }, { "mod1_dst", 2 }, { "mod1_amt", .3f }, { "mod2_src", 1 }, { "mod2_dst", 10 }, { "mod2_amt", -.35f },
                             { "cho", .4f }, { "rs", .85f }, { "rm", .45f } } },
        { "Particle Cloud", { { "vol", -7 }, { "osc1_mode", 2 }, { "osc1_m0", .35f }, { "osc1_m2", .8f }, { "osc1_m4", .6f }, { "osc1_warp", .4f }, { "osc1_spr", 1 }, { "osc2_mode", 2 }, { "osc2_m0", .6f }, { "osc2_m2", .5f }, { "osc2_warp", .7f }, { "osc2_semi", 12 }, { "osc2_lvl", .4f }, { "osc2_spr", 1 },
                              { "cut1", 6000 }, { "env0_a", .9f }, { "env0_r", 3 }, { "dm", .25f }, { "rs", .9f }, { "rm", .5f } } },
        { "Struck Metal", { { "vol", 1 }, { "osc1_mode", 3 }, { "osc1_m0", .15f }, { "osc1_m3", .68f }, { "osc1_m4", .5f }, { "osc1_lvl", 1 }, { "osc2_mode", 3 }, { "osc2_m0", .4f }, { "osc2_m4", .4f }, { "osc2_semi", 12 }, { "osc2_lvl", .6f },
                            { "cut1", 14000 }, { "env0_a", .001f }, { "env0_s", 1 }, { "env0_r", 1.6f }, { "dm", .15f }, { "rm", .3f } } },
        { "Kernel Keys", { { "vol", -4 }, { "osc1_mode", 4 }, { "osc1_m0", .15f }, { "osc1_m1", .1f }, { "osc2_mode", 4 }, { "osc2_m0", .1f }, { "osc2_m1", .92f }, { "osc2_lvl", .35f }, { "cut1", 9000 }, { "env0_d", 2.2f }, { "env0_s", 0 }, { "env0_r", .4f }, { "env3_d", .7f }, { "env3_s", 0 },
                           { "mod1_src", 9 }, { "mod1_dst", 2 }, { "mod1_amt", .3f }, { "mod2_src", 13 }, { "mod2_dst", 2 }, { "mod2_amt", .15f }, { "cho", .3f }, { "rm", .2f } } },
        { "Peak Bass", { { "vol", -1 }, { "osc1_table", 1 }, { "osc1_m0", .2f }, { "osc1_semi", -12 }, { "osc1_lvl", .9f }, { "osc2_mode", 1 }, { "osc2_m0", .16f }, { "osc2_semi", -12 }, { "osc2_lvl", .5f }, { "cut1", 320 }, { "res1", .35f }, { "drv", .4f }, { "env1_m", .35f },
                         { "env1_d", .28f }, { "env1_s", 0 }, { "env0_d", 1 }, { "env0_s", .6f }, { "env0_r", .12f }, { "mod1_src", 7 }, { "mod1_dst", 2 }, { "mod1_amt", .4f }, { "voice", 1 }, { "glide", .06f }, { "rm", 0 } } },
        { "Sync Lead", { { "vol", -1.5f }, { "osc1_mode", 1 }, { "osc1_m4", .15f }, { "osc1_m1", .3f }, { "osc1_m3", .3f }, { "osc2_mode", 1 }, { "osc2_m0", .44f }, { "osc2_semi", -12 }, { "osc2_lvl", .4f }, { "cut1", 7000 }, { "voice", 1 }, { "glide", .08f }, { "env3_d", .9f }, { "env3_s", .2f },
                         { "mod1_src", 9 }, { "mod1_dst", 6 }, { "mod1_amt", .4f }, { "mod2_src", 14 }, { "mod2_dst", 6 }, { "mod2_amt", .3f }, { "dm", .25f }, { "rm", .2f } } },
        { "Wide Saws", { { "vol", -7.5f }, { "osc1_mode", 1 }, { "osc1_m1", 1 }, { "osc1_m3", .5f }, { "osc1_spr", 1 }, { "osc2_mode", 1 }, { "osc2_m1", .5f }, { "osc2_semi", -12 }, { "osc2_lvl", .55f }, { "cut1", 5000 }, { "env1_m", .1f }, { "env0_a", .02f }, { "env0_r", .7f }, { "rm", .3f } } },
        { "Shard Sequence", { { "vol", -1 }, { "osc1_table", 5 }, { "osc1_m0", .1f }, { "osc1_warp", .3f }, { "osc2_table", 6 }, { "osc2_m0", .2f }, { "osc2_semi", 7 }, { "osc2_lvl", .35f }, { "cut1", 1400 }, { "res1", .45f }, { "env1_m", .25f }, { "env1_d", .2f }, { "env1_s", .1f },
                              { "env0_d", .4f }, { "env0_s", .2f }, { "env0_r", .25f }, { "lfo1_sh", 5 }, { "lfo1_rt", 7 }, { "mod1_src", 1 }, { "mod1_dst", 2 }, { "mod1_amt", .45f }, { "dt", .28f }, { "dm", .35f }, { "df", .5f }, { "rm", .2f } } },
        { "Twin Peaks Pad", { { "vol", -7.5f }, { "osc1_mode", 1 }, { "osc1_m1", .6f }, { "osc1_m3", .45f }, { "osc1_spr", 1 }, { "link", 2 }, { "cut1", 1100 }, { "res1", .5f }, { "osc1_lvl", .55f }, { "lfo2_rt", .13f }, { "mod1_src", 2 }, { "mod1_dst", 25 }, { "mod1_amt", .1f }, { "env0_a", .7f }, { "env0_r", 2 }, { "cho", .3f }, { "rm", .4f } } },
        { "Comb Strings", { { "vol", -2 }, { "osc1_mode", 1 }, { "osc1_m0", .7f }, { "osc1_m2", .5f }, { "osc2_table", 7 }, { "osc2_m0", .5f }, { "osc2_lvl", .3f }, { "cut1", 6000 }, { "dftype", 3 }, { "dfamt", .4f }, { "dfcol", .8f }, { "mod1_src", 16 }, { "mod1_dst", 29 }, { "mod1_amt", .55f }, { "env0_a", .15f }, { "env0_r", 1.2f }, { "rm", .35f } } },
    };
    // Init entspricht der Grundstellung aus dem Handbuch. Die uebrigen Klaenge sind mit diesen Werten gebaut:
    for (size_t i = 1; i < p.size(); ++i) for (auto& [k, x] : std::vector<std::pair<std::string, float>> { { "env0_v", .65f }, { "type1", 1 }, { "type2", 1 }, { "key1", .3f }, { "key2", .3f }, { "osc1_spr", .6f }, { "osc2_spr", .6f }, { "res1", .1f }, { "pbr", 2 } })
        if (std::none_of (p[i].v.begin(), p[i].v.end(), [&k = k] (auto& q) { return q.first == k; })) p[i].v.push_back ({ k, x });
    // Pegel sind quadratisch wie am Geraet, Filterhuellkurven auf den gemessenen Regelweg umgerechnet
    for (auto& q : p) for (auto& [k, x] : q.v) { if (k.size() == 8 && k.substr (4) == "_lvl") x = std::sqrt (x); if (k == "env1_m") x *= 0.89f; if (k == "env0_s") x = std::sqrt (x); }
    return p; }();
    return all;
}
