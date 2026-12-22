/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FAUSTSCHLAG) */
/* FAUSTSCHLAG: a transient designer. Two pairs of envelopes in dB - a quick one against a slow one - tell the hit from
 * its tail, so it works the same at any level, without a threshold. Then a clipper that takes the new peaks. */
#include "FxCore.h"
using namespace fx;

enum { PUNCH, SUSTAIN, LENGTH, SENSE, FOCUS, CLIP, OUTPUT, MIX };
const Spec &fxSpec()
{
    static const Spec s{
        "FAUSTSCHLAG", "FAUSTSCHLAG", "faustschlag", "TRANSIENT DESIGNER", 0xffffa726u, 2, Lay::L4,
        {{"punch", "Punch", -1, 1, 0.4f}, {"sustain", "Sustain", -1, 1, 0},
         {"length", "Length", 5, 120, 25, Unit::Ms, 30},
         {"sense", "Sense", 0, 1, 0.5f},
         {"focus", "Focus", 20, 4000, 20, Unit::Hz, 300, nullptr, "ALL"},
         {"clip", "Clip", 0, 1, 0.25f},
         {"output", "Output", -12, 12, 0, Unit::Db}, {"mix", "Mix", 0, 1, 1}},
        PUNCH, "PUNCH", {SUSTAIN, SENSE, CLIP, MIX}, {SUSTAIN, LENGTH, SENSE, FOCUS, CLIP, OUTPUT, MIX},
        {{"INIT", {}},
         {"KICK IN THE CHEST", {{PUNCH, 0.65f}, {SUSTAIN, -0.25f}, {LENGTH, 40}, {CLIP, 0.4f}, {OUTPUT, -3}}},
         {"DRY ROOM", {{PUNCH, 0.15f}, {SUSTAIN, -0.75f}, {LENGTH, 20}, {SENSE, 0.6f}}},
         {"SOFT HANDS", {{PUNCH, -0.6f}, {SUSTAIN, 0.35f}, {LENGTH, 15}, {CLIP, 0}}}}};
    return s;
}
namespace
{
struct Punch : Engine {
    double sr = 48000;
    Biquad hp[2]; Over4 os[2]; Delay dry[2], main[2];
    float peak = 0, e1 = -90, e2 = -90, s1 = -90, s2 = -90, g = 0, cut = -1;
    Smooth sP, sS, sOut, sMix, sClip;
    int latency() const override { return Over4::latency; }
    void prepare(double r, int) override { sr = r; for (auto *s : {&sP, &sS, &sOut, &sMix, &sClip}) s->prepare(sr); for (auto &d : dry) d.prepare(Over4::latency); for (auto &d : main) d.prepare(Over4::latency); reset(); }
    void reset() override { for (int c = 0; c < 2; c++) { hp[c].reset(); os[c].reset(); dry[c].reset(); main[c].reset(); } peak = 0; e1 = e2 = s1 = s2 = -90; g = 0; cut = -1; for (auto *s : {&sP, &sS, &sOut, &sMix, &sClip}) s->first = true; }
    void process(float *L, float *R, int n, const float *p, const Host &) override
    {
        if (p[FOCUS] != cut) { cut = p[FOCUS]; for (auto &b : hp) b.hp(cut, 0.7071, sr); }
        const float len = p[LENGTH], kPk = coef(12, sr), a1 = coef(0.4f, sr), a2 = coef(len, sr), rel = coef(len * 2.5f + 20, sr);
        const float sFast = coef(35, sr), sSlow = coef(420, sr), sUp = coef(0.5f, sr), kg = coef(0.25f, sr);
        const float sens = std::exp2(2 * p[SENSE] - 1), floorDb = -72 + 24 * (1 - p[SENSE]);
        float hit = 0, tail = 0, pk = 0, inPk = 0;
        for (int i = 0; i < n; i++) {
            float d0 = L[i], d1 = R[i];
            if (cut > 21) { d0 = hp[0](d0); d1 = hp[1](d1); }
            const float a = std::max(std::fabs(d0), std::fabs(d1));
            inPk = std::max(inPk, std::max(std::fabs(L[i]), std::fabs(R[i])));
            peak = a > peak ? a : peak * kPk;
            const float dB = std::max(floorDb, lin2db(peak));
            /* the hit: how far the quick envelope runs ahead of the slow one, both falling together */
            e1 = dB + (dB > e1 ? a1 : rel) * (e1 - dB);
            e2 = dB + (dB > e2 ? a2 : rel) * (e2 - dB);
            /* the tail: the slow release above the quick one */
            s1 = dB + (dB > s1 ? sUp : sFast) * (s1 - dB);
            s2 = dB + (dB > s2 ? sUp : sSlow) * (s2 - dB);
            const float h = clamp((e1 - e2) / 14 * sens, 0, 1), t = clamp((s2 - s1) / 18 * sens, 0, 1);
            const float punch = sP(p[PUNCH]), sus = sS(p[SUSTAIN]);
            const float want = punch * h * 15 + sus * t * (sus > 0 ? 12.0f : 24.0f);
            g = want + kg * (g - want);
            if (std::fabs(punch * h) > std::fabs(hit)) hit = punch * h;
            if (std::fabs(sus * t) > std::fabs(tail)) tail = sus * t;
            const float gl = db2lin(g), o = db2lin(sOut(p[OUTPUT])), w = sMix(p[MIX]), cl = sClip(p[CLIP]);
            /* the clipper: straight up to the knee, then round, never above the ceiling (0 .. -9 dBFS); off at 0 */
            const float ceil = db2lin(-9 * cl), knee = 0.6f * ceil; const bool on = cl > 0.004f;
            float *c[2] = {L, R};
            for (int ch = 0; ch < 2; ch++) {
                const float x = c[ch][i] * gl, soft = std::min(1.0f, cl * 50);
                float s = os[ch](x, [&](float v) { const float q = std::fabs(v); if (!on || q <= knee) return v; const float r = knee + (ceil - knee) * std::tanh((q - knee) / (ceil - knee)); return v < 0 ? -r : r; });
                const float plain = main[ch](x);
                s = plain + soft * (s - plain);         /* (no clipping: not even the filters of the clipper) */
                const float d = dry[ch](c[ch][i]);
                c[ch][i] = w > 0.0001f ? d + w * (s * o - d) : d;
                pk = std::max(pk, std::fabs(c[ch][i]));
            }
        }
        m[0] = hit * 15; m[1] = tail * (tail > 0 ? 12.0f : 24.0f); m[2] = inPk; m[3] = pk;
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Punch>(); }
