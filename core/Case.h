// The body of an instrument as a place: what leaves the strings runs to and fro between wood, iron and lid before it is gone. Twelve
// paths of different length, slowly breathing, highs fade first. Knows nothing about the instrument, only size and time.
#pragma once
#include "Room.h"
namespace core {
class Case { static constexpr int N = 12; Line ln[N]; Spread sp[2]; float len[N], g[N], lp[N]{}, lo[N]{}, ph[N], inc[N], ka = .3f, kb = .01f, sway = 5; int calm = 1 << 30;
public:
    // size 1: a concert grand. low, high: seconds to -60 dB
    void prepare(double fs, double size = 1, double low = 2.1, double high = 1.0) { static const float MS[N] = { 5.3f, 6.7f, 8.9f, 10.7f, 12.1f, 14.3f, 16.9f, 19.1f, 21.7f, 24.1f, 27.7f, 31.3f };
        for (int i = 0; i < N; i++) { len[i] = (float)(MS[i] * size * .001 * fs); ln[i].size((int)len[i] + 64); g[i] = (float)(std::pow(10, -3 * len[i] / fs / low)); ph[i] = i * .381f - std::floor(i * .381f); inc[i] = (float)((.17 + .043 * i) / fs); lp[i] = lo[i] = 0; }
        dark = (float)std::pow(10, -3 * .016 * size * (1 / high - 1 / low)); ka = (float)(1 - std::exp(-2 * PI * 2600 / fs)); kb = (float)(1 - std::exp(-2 * PI * 45 / fs)); sway = (float)(.00010 * fs); sp[0].prepare(fs, 1.7, 2.9, 4.1); sp[1].prepare(fs, 1.9, 3.1, 3.7); calm = 1 << 30; }
    void run(const float *x, float *y) { y[0] = y[1] = 0; if (std::fabs(x[0]) + std::fabs(x[1]) > 1e-7f) calm = 0; else if (calm > 400000) return; calm++;
        const float in[2] = { sp[0].run(x[0]), sp[1].run(x[1]) }; float v[N], sum = 0;
        for (int i = 0; i < N; i++) { ph[i] += inc[i]; if (ph[i] >= 1) ph[i] -= 1; const float t = ph[i] < .5f ? ph[i] * 4 - 1 : 3 - ph[i] * 4, s = t * (1.5f - .5f * t * t); float a = ln[i].get(len[i] + 3 + sway * (1 + s)) * g[i]; lp[i] += (a - lp[i]) * ka; a = lp[i] + (a - lp[i]) * dark; lo[i] += (a - lo[i]) * kb; v[i] = a - lo[i]; sum += v[i]; }
        sum *= 2.f / N; for (int i = 0; i < N; i++) { ln[i].put(v[i] - sum + in[i & 1]); y[i & 1] += (i & 2 ? -v[i] : v[i]); } y[0] *= .41f; y[1] *= .41f; }
private: float dark = 1;
};
}
