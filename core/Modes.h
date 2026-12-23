/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (instrument core) */
// A bank of damped resonances, four at a time. Everything that rings is one of these: strings, bars, membranes, tubes, bodies.
// One mode is a turning pointer z; an impulse adds to its real part, what is heard is wr*re + wi*im.
#pragma once
#include "Math.h"
namespace core {
struct Modes { // heard in one place
    int n = 0, nv = 0; // modes, vectors of four
    std::vector<float> re, im, c, s, wr, wi, in, dmp; // state, turn per sample (with its decay), heard, driven, extra loss 1/s of a damper
    void size(int count) { n = count; nv = (n + 3) / 4; const size_t z = (size_t)nv * 4; for (auto *v : { &re, &im, &c, &s, &wr, &wi, &in, &dmp }) v->assign(z, 0.f); }
    // f Hz, loss 1/s, how it is heard (complex: level and phase), how hard an impulse drives it
    void set(int i, double fs, double f, double loss, cplx heard, double drive, double damper = 0) { const double r = std::exp(-loss / fs), w = 2 * PI * f / fs; const size_t k = (size_t)i; c[k] = (float)(r * std::cos(w)); s[k] = (float)(r * std::sin(w)); wr[k] = (float)heard.real(); wi[k] = (float)-heard.imag(); in[k] = (float)drive; dmp[k] = (float)damper; }
    void clear() { std::fill(re.begin(), re.end(), 0.f); std::fill(im.begin(), im.end(), 0.f); }
    void fade(float g) { for (auto &x : re) x *= g; for (auto &x : im) x *= g; }
    // drive (or null) in, the sum of all modes added to out. damp 0..1: how firmly the damper lies on it
    void run(const float *drive, float *out, int N, float damp, float dt) {
        for (int v = 0; v < nv; v++) { const size_t o = (size_t)v * 4;
            F4 a = F4::load(&re[o]), b = F4::load(&im[o]); const F4 q = damp > 0 ? F4(1.f) / (F4(1.f) + F4::load(&dmp[o]) * F4(damp * dt)) : F4(1.f), C = F4::load(&c[o]) * q, S = F4::load(&s[o]) * q, R = F4::load(&wr[o]), I = F4::load(&wi[o]), D = F4::load(&in[o]);
            if (drive) for (int j = 0; j < N; j++) { a = a + D * F4(drive[j]); out[j] += sum(a * R + b * I); const F4 t = a * C - b * S; b = a * S + b * C; a = t; }
            else for (int j = 0; j < N; j++) { out[j] += sum(a * R + b * I); const F4 t = a * C - b * S; b = a * S + b * C; a = t; }
            a.store(&re[o]); b.store(&im[o]); } }
    float energy() const { F4 e(0.f); for (int v = 0; v < nv; v++) { const F4 a = F4::load(&re[(size_t)v * 4]), b = F4::load(&im[(size_t)v * 4]), w = F4::load(&wr[(size_t)v * 4]), u = F4::load(&wi[(size_t)v * 4]); e = e + (a * a + b * b) * (w * w + u * u); } return sum(e); }
};
// the same, heard left and right, every mode with its own level and phase on each side
struct StereoModes : Modes {
    std::vector<float> xr, xi; // right; wr, wi are left
    void size(int count) { Modes::size(count); xr.assign(re.size(), 0.f); xi = xr; }
    void set2(int i, double fs, double f, double loss, cplx left, cplx right, double damper = 0) { set(i, fs, f, loss, left, 0, damper); xr[(size_t)i] = (float)right.real(); xi[(size_t)i] = (float)-right.imag(); }
    void strike() { for (size_t a = 0; a < re.size(); a++) re[a] += in[a]; } // all at once, as hard as in[] says
    // the sums stay four wide until the end of the block (N <= 64), two vectors go together: half the work of adding across
    void run2(const float *drive, float *L, float *R, int N, float damp, float dt) {
        F4 x[64], y[64]; for (int j = 0; j < N; j++) x[j] = y[j] = F4(0.f); const F4 dd(damp * dt), one(1.f);
        auto turn = [&](size_t o, F4 &C, F4 &S) { C = F4::load(&c[o]); S = F4::load(&s[o]); if (damp > 0) { const F4 q = one / (one + F4::load(&dmp[o]) * dd); C = C * q; S = S * q; } };
        int v = 0;
        for (; v + 1 < nv; v += 2) { const size_t o = (size_t)v * 4, p = o + 4; F4 a = F4::load(&re[o]), b = F4::load(&im[o]), e = F4::load(&re[p]), f = F4::load(&im[p]), C, S, E, T; turn(o, C, S); turn(p, E, T);
            const F4 l0 = F4::load(&wr[o]), l1 = F4::load(&wi[o]), r0 = F4::load(&xr[o]), r1 = F4::load(&xi[o]), l2 = F4::load(&wr[p]), l3 = F4::load(&wi[p]), r2 = F4::load(&xr[p]), r3 = F4::load(&xi[p]), D = F4::load(&in[o]), G = F4::load(&in[p]);
            for (int j = 0; j < N; j++) { if (drive) { const F4 d(drive[j]); a = a + D * d; e = e + G * d; }
                x[j] = x[j] + (a * l0 + b * l1) + (e * l2 + f * l3); y[j] = y[j] + (a * r0 + b * r1) + (e * r2 + f * r3);
                const F4 t = a * C - b * S; b = a * S + b * C; a = t; const F4 u = e * E - f * T; f = e * T + f * E; e = u; }
            a.store(&re[o]); b.store(&im[o]); e.store(&re[p]); f.store(&im[p]); }
        for (; v < nv; v++) { const size_t o = (size_t)v * 4; F4 a = F4::load(&re[o]), b = F4::load(&im[o]), C, S; turn(o, C, S); const F4 l0 = F4::load(&wr[o]), l1 = F4::load(&wi[o]), r0 = F4::load(&xr[o]), r1 = F4::load(&xi[o]), D = F4::load(&in[o]);
            for (int j = 0; j < N; j++) { if (drive) a = a + D * F4(drive[j]); x[j] = x[j] + (a * l0 + b * l1); y[j] = y[j] + (a * r0 + b * r1); const F4 t = a * C - b * S; b = a * S + b * C; a = t; }
            a.store(&re[o]); b.store(&im[o]); }
        for (int j = 0; j < N; j++) { L[j] += sum(x[j]); R[j] += sum(y[j]); } }
};
// what happens in the first moment: many short modes, started with any level and phase on each side, sorted by loss (longest first)
struct Onset {
    int n = 0, nv = 0, live = 0; double t = 1e9, dt = 0; std::vector<float> lr, li, rr, ri, c, s, loss;
    void size(int count, double fs) { n = count; nv = (n + 3) / 4; dt = 1 / fs; for (auto *v : { &lr, &li, &rr, &ri, &c, &s, &loss }) v->assign((size_t)nv * 4, 0.f); }
    void set(int i, double f, double l) { const double r = std::exp(-l * dt), w = 2 * PI * f * dt; c[(size_t)i] = (float)(r * std::cos(w)); s[(size_t)i] = (float)(r * std::sin(w)); loss[(size_t)i] = (float)l; }
    void add(int i, float ar, float ai, float br, float bi) { lr[(size_t)i] += ar; li[(size_t)i] += ai; rr[(size_t)i] += br; ri[(size_t)i] += bi; }
    void start() { t = 0; live = nv; }
    void stop() { live = 0; for (auto *v : { &lr, &li, &rr, &ri }) std::fill(v->begin(), v->end(), 0.f); }
    bool on() const { return live > 0; }
    void run(float *L, float *R, int N) { F4 l4[64], r4[64]; for (int j = 0; j < N; j++) l4[j] = r4[j] = F4(0.f);
        for (int v = 0; v < live; v++) { const size_t o = (size_t)v * 4; F4 a = F4::load(&lr[o]), b = F4::load(&li[o]), x = F4::load(&rr[o]), y = F4::load(&ri[o]); const F4 C = F4::load(&c[o]), S = F4::load(&s[o]);
            for (int j = 0; j < N; j++) { l4[j] = l4[j] + a; r4[j] = r4[j] + x; F4 q = a * C - b * S; b = a * S + b * C; a = q; q = x * C - y * S; y = x * S + y * C; x = q; }
            a.store(&lr[o]); b.store(&li[o]); x.store(&rr[o]); y.store(&ri[o]); }
        for (int j = 0; j < N; j++) { L[j] += sum(l4[j]); R[j] += sum(r4[j]); }
        t += N * dt; while (live > 0 && loss[(size_t)live * 4 - 4] * t > 16) { live--; for (size_t a = 0; a < 4; a++) lr[(size_t)live * 4 + a] = li[(size_t)live * 4 + a] = rr[(size_t)live * 4 + a] = ri[(size_t)live * 4 + a] = 0; } }
};
}
