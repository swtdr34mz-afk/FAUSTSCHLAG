#include "fxtest.h"
static float meter(std::vector<float> v, double dB, double hz, int which, double sec = 3) { auto e = fxMakeEngine(); e->prepare(48000, 256); run(v, sine(48000, sec, hz, dB), 48000, 256, e.get()); return e->m[(size_t)which]; }
enum { PUNCH, SUSTAIN, LENGTH, SENSE, FOCUS, CLIP, OUTPUT, MIX };
/* a hit with a long tail; the level of its first 8 ms and of the tail from 150 to 400 ms */
static void hit(std::vector<float> v, double dB, double &at, double &tail)
{
    const double sr = 48000; Take t; t.L.assign(96000 * 2, 0); for (size_t i = 0; i < t.L.size(); i++) { const double s = std::fmod((double)i / sr, 1.0); t.L[i] = (float)(std::pow(10, dB / 20) * std::sin(6.2831853 * 400 * s) * (0.7 * std::exp(-s * 60) + 0.3 * std::exp(-s * 5))); } t.R = t.L;
    auto o = run(v, t, sr); const size_t b = 96000 + 28; at = rms(o.L, b, b + 384); tail = rms(o.L, b + 7200, b + 19200);
}
void pluginTests()
{
    auto z = values(); z[PUNCH] = 0; z[SUSTAIN] = 0; z[CLIP] = 0; double a0, t0, a, t;
    for (double dB : {-6.0, -30.0}) {
        hit(z, dB, a0, t0); auto v = z; v[PUNCH] = 1; hit(v, dB, a, t); std::printf("  at %.0f dB: PUNCH up %+.1f / tail %+.1f", dB, a - a0, t - t0); CHECK(a - a0 > 4 && std::fabs(t - t0) < 2.5, "PUNCH up");
        v[PUNCH] = -1; hit(v, dB, a, t); std::printf(", down %+.1f", a - a0); CHECK(a - a0 < -3, "PUNCH down");
        v[PUNCH] = 0; v[SUSTAIN] = 1; hit(v, dB, a, t); std::printf(", SUSTAIN up %+.1f", t - t0); CHECK(t - t0 > 3 && std::fabs(a - a0) < 2.5, "SUSTAIN up"); v[SUSTAIN] = -1; hit(v, dB, a, t); std::printf(", down %+.1f\n", t - t0); CHECK(t - t0 < -4, "SUSTAIN down");
    }
    { auto in = drums(48000, 2), o = run(z, in, 48000); double d = 0; for (size_t i = 4000; i < in.L.size(); i++) d = std::max(d, (double)std::fabs(o.L[i] - in.L[i - 28])); std::printf("  all at zero: differs by %.4f\n", d); CHECK(d < 0.02, "not transparent at zero"); }
    { auto v = z; v[CLIP] = 1; auto o = run(v, sine(48000, 1, 200, 0), 48000); float p = 0; for (float x : o.L) p = std::max(p, std::fabs(x)); CHECK(p < 0.40f, "the clipper lets %.2f through", (double)p); }
}
