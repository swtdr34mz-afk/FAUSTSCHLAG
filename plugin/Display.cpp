/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (FAUSTSCHLAG) */
/* A fist through the glass: every hit throws the cracks further, the tail to the right is the sound after it. */
#include "FxCanvas.h"
using juce::Colour;

namespace
{
struct Pic : FxDisplay {
    struct Crack { std::vector<juce::Point<float>> p; float len; };
    std::vector<Crack> cr; float hit = 0, blow = 0, tail = 0, body = 0, num = 0, tnum = 0, shown = -1, last = 0; int still = 0;
    Pic()
    {
        juce::Random r(12); const auto un = [&r](float a, float b) { return a + (b - a) * r.nextFloat(); };
        for (int k = 0; k < 17; k++) { float t = (95 + 170 * (float)k / 16 + un(-5, 5)) * fx::PI / 180, x = 0, y = 0, s = 0; const float L = un(30, 74); Crack c; c.p.push_back({0, 0});
            while (s < L) { const float st = un(4, 10), t2 = t + un(-0.38f, 0.38f); x += st * std::cos(t2); y += st * std::sin(t2); c.p.push_back({x, y}); s += st; } c.len = s; cr.push_back(c); }
    }
    bool advance(const fx::View &v) override
    {
        const float in = juce::jlimit(0.0f, 1.0f, (fx::lin2db(v.meter(3)) + 48) / 48);
        if (in > last + 0.10f) blow = juce::jlimit(0.25f, 1.0f, in * (0.75f + 0.5f * v.value(0)));
        last += (in - last) * (in > last ? 0.9f : 0.15f);
        hit += (blow - hit) * 0.75f; blow *= 0.90f; body += (in - body) * (in > body ? 0.7f : 0.12f); tail += (v.value(1) - tail) * 0.3f;
        const float a = v.meter(0), b = v.meter(1);
        num = std::abs(a) > std::abs(num) ? a : num * 0.95f; tnum = std::abs(b) > std::abs(tnum) ? b : tnum * 0.95f;
        const float s = hit * 40 + body * 30 + num + tnum * 1.7f + tail * 10; still = std::abs(s - shown) < 0.01f ? still + 1 : 0; shown = s; return still < 3;
    }
    void draw(const fx::View &, const fx::Layer &layer) override
    {
        layer([this](fx::Canvas &c) { juce::ColourGradient g(Colour(0xff6b2109).withMultipliedBrightness(0.35f + 0.65f * hit), c.A * 0.31f, 50, Colour(0xff080403), c.A * 0.91f, 50, true); g.addColour(0.35, Colour(0xff290d05)); c.g.setGradientFill(g); c.g.fillAll(); }, 0);
        layer([this](fx::Canvas &c) {
            const float cx = c.A * 0.31f, L = c.A - 6 - cx; const int n = 200;
            for (int i = 0; i < n; i++) { const float t = (float)i / (float)(n - 1), e = std::exp(-t * 13) * (0.35f + 0.65f * hit) + 0.26f * std::exp(-t * (2.6f - 1.6f * tail)) * (1 + 0.6f * tail); 
                const float h = 0.6f + 46 * body * juce::jmin(1.0f, e) * (0.62f + 0.38f * std::abs(std::sin((float)i * 1.9f) + 0.5f * std::sin((float)i * 0.73f)) / 1.5f); c.line(cx + L * t, 50 - h, cx + L * t, 50 + h, 0.55f, c.hi.interpolatedWith(c.a, juce::jmin(1.0f, t * 2.4f))); }
        }, 0.8f);
        layer([this](fx::Canvas &c) {
            const float cx = c.A * 0.31f;
            for (auto &k : cr) { float left = k.len * (0.12f + 0.88f * hit);
                for (size_t i = 0; i + 1 < k.p.size() && left > 0; i++) { auto a = k.p[i], b = k.p[i + 1]; const float d = a.getDistanceFrom(b); if (d > left) b = a + (b - a) * (left / d); left -= d; c.line(cx + a.x, 50 + a.y, cx + b.x, 50 + b.y, juce::jmax(0.25f, 1.5f * (1 - (float)i / (float)k.p.size())), c.hi.withAlpha(0.35f + 0.6f * hit)); } }
        }, 0.8f);
        layer([this](fx::Canvas &c) { const float cx = c.A * 0.31f, r = 7 + 12 * hit; juce::ColourGradient g(juce::Colours::white.withAlpha(0.35f + 0.65f * hit), cx, 50, c.a.withAlpha(0.0f), cx + r, 50, true); g.addColour(0.3, c.hi.withAlpha(0.3f + 0.6f * hit)); c.g.setGradientFill(g); c.g.fillEllipse(cx - r, 50 - r, 2 * r, 2 * r); }, 0.4f);
        layer([this](fx::Canvas &c) { const auto db = [](float v) { return (v > 0.05f ? "+" : "") + juce::String(std::abs(v) < 0.05f ? 0.0f : v, 1) + " dB"; }; c.text("ATTACK  " + db(num), c.A - 17, 14, 8.6f, c.hi, 1); c.text("SUSTAIN  " + db(tnum), c.A - 7, 93, 7.4f, c.a, 1); }, 0.5f);
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
