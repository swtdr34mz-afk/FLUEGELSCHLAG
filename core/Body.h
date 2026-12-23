/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (instrument core) */
// The wooden (or skin, or metal) body that turns forces into air: a few hundred resonances with their own places, driven at several
// stations (along a bridge, across a skin) and heard by two microphones. Calculated from size, density and loss, never recorded.
#pragma once
#include "Modes.h"
namespace core {
struct BodySpec { double lowest = 48, spacing = 21, highest = 7000, loss = .032, lossHigh = .03; unsigned serial = 5; double width = 1; };
class Body {
public: static constexpr int ST = 8; // stations
private: int nv = 0, n = 0; double fs = 48000; std::vector<float> re, im, c, s, lr, li, rr, ri, in[ST]; std::vector<double> f, sg; int calm = 1 << 30;
public:
    // radiate(f): how well the body speaks at f (linear)
    template <class R> void prepare(double rate, const BodySpec &b, R radiate) { fs = rate; Rng rn; rn.s = b.serial; f.clear(); sg.clear(); for (double x = b.lowest; x < std::min(b.highest, rate * .42);) { f.push_back(x); x += b.spacing * (1 + .55 * rn()) * (x < 300 ? .75 + x / 1200 : 1); }
        n = (int)f.size(); nv = (n + 3) / 4; const size_t z = (size_t)nv * 4; for (auto *v : { &re, &im, &c, &s, &lr, &li, &rr, &ri }) v->assign(z, 0.f); for (auto &v : in) v.assign(z, 0.f); sg.resize((size_t)n);
        for (int i = 0; i < n; i++) { const size_t k = (size_t)i; const double w = 2 * PI * f[k] / fs, l = PI * f[k] * (b.loss + (b.lossHigh - b.loss) * std::min(1., f[k] / 4000)) * (1 + .3 * rn()) + 4, r = std::exp(-l / fs); sg[k] = l; c[k] = (float)(r * std::cos(w)); s[k] = (float)(r * std::sin(w));
            // where it sits: waves get shorter with the root of the frequency
            const double kx = 1.9 * std::sqrt(f[k] / 60) * (.35 + .65 * std::fabs(rn())), ph = PI * rn(); for (int a = 0; a < ST; a++) in[a][k] = (float)(std::cos(kx * (a / (ST - 1.) - .5) * PI + ph) * .8 + .2 * (rn() > 0 ? 1 : -1));
            // both ears hear low modes alike and high ones from different places
            const double g = radiate(f[k]) * 2 * l / fs * std::sqrt(b.spacing * PI / l / (1 + b.spacing * PI / l) + .15) * 1.2, far = b.width * std::min(1., std::pow(f[k] / 900, .8)) , p = PI * rn(), q = p + far * PI * .75 * rn(), ll = 1 + .25 * far * rn(), rl = 1 + .25 * far * rn();
            lr[k] = (float)(g * ll * std::cos(p)); li[k] = (float)(g * ll * std::sin(p)); rr[k] = (float)(g * rl * std::cos(q)); ri[k] = (float)(g * rl * std::sin(q)); }
        calm = 1 << 30; }
    void reset() { std::fill(re.begin(), re.end(), 0.f); std::fill(im.begin(), im.end(), 0.f); calm = 1 << 30; }
    int modes() const { return n; }
    // what the bridge feels at f from station st: real = takes energy, imag = bends the pitch; 1 on average
    cplx admittance(double at, double st) const { cplx y = 0; for (int i = 0; i < n; i++) { const size_t k = (size_t)i; if (std::fabs(f[k] - at) > 1500) continue; const double p = place(i, st); y += p * p * 1. / cplx(sg[k], 2 * PI * (at - f[k])); } const double mean = .5 * .5 / 21.; return y / mean / 1.35; }
    // the air's answer at f, left and right
    void answer(double at, double st, cplx &L, cplx &R) const { L = R = 0; const cplx zi = std::polar(1., -2 * PI * at / fs); for (int i = 0; i < n; i++) { const size_t k = (size_t)i; const double p = place(i, st); const cplx a(c[k], s[k]), h1 = 1. / (1. - a * zi), h2 = 1. / (1. - std::conj(a) * zi); const cplx r = .5 * (h1 + h2), q = (h1 - h2) / cplx(0, 2); L += p * (r * (double)lr[k] + q * (double)li[k]); R += p * (r * (double)rr[k] + q * (double)ri[k]); } }
    double place(int i, double st) const { const int a = std::clamp((int)st, 0, ST - 2); const double g = std::clamp(st - a, 0., 1.); return in[a][(size_t)i] * (1 - g) + in[a + 1][(size_t)i] * g; }
    // drive: ST lines of N samples; adds to L and R
    void run(const float *const *drive, float *L, float *R, int N) { float e = 0; for (int a = 0; a < ST; a++) for (int j = 0; j < N; j++) e = std::max(e, std::fabs(drive[a][j])); if (e > 1e-9f) calm = 0; else if ((calm += N) > fs * 4) { if (calm < (1 << 29)) { reset(); calm = 1 << 29; } calm = 1 << 29; return; }
        for (int v = 0; v < nv; v++) { const size_t o = (size_t)v * 4; F4 a = F4::load(&re[o]), b = F4::load(&im[o]); const F4 C = F4::load(&c[o]), S = F4::load(&s[o]), l = F4::load(&lr[o]), m = F4::load(&li[o]), r = F4::load(&rr[o]), q = F4::load(&ri[o]); F4 w[ST]; for (int g = 0; g < ST; g++) w[g] = F4::load(&in[g][o]);
            for (int j = 0; j < N; j++) { F4 d = w[0] * F4(drive[0][j]); for (int g = 1; g < ST; g++) d = d + w[g] * F4(drive[g][j]); a = a + d; L[j] += sum(a * l + b * m); R[j] += sum(a * r + b * q); const F4 t = a * C - b * S; b = a * S + b * C; a = t; }
            a.store(&re[o]); b.store(&im[o]); } }
};
}
