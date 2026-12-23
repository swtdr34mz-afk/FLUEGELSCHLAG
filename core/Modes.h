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
    int slow = 0; // the first so many vectors are driven by a second, longer pulse: low modes must not start with a click
    void size(int count) { Modes::size(count); xr.assign(re.size(), 0.f); xi = xr; }
    void set2(int i, double fs, double f, double loss, cplx left, cplx right, double damper = 0) { set(i, fs, f, loss, left, 0, damper); xr[(size_t)i] = (float)right.real(); xi[(size_t)i] = (float)-right.imag(); }
    void run2(const float *fast, const float *low, float *L, float *R, int N, float damp, float dt) {
        for (int v = 0; v < nv; v++) { const size_t o = (size_t)v * 4; const float *drive = v < slow ? low : fast;
            F4 a = F4::load(&re[o]), b = F4::load(&im[o]); const F4 q = damp > 0 ? F4(1.f) / (F4(1.f) + F4::load(&dmp[o]) * F4(damp * dt)) : F4(1.f), C = F4::load(&c[o]) * q, S = F4::load(&s[o]) * q, lr = F4::load(&wr[o]), li = F4::load(&wi[o]), rr = F4::load(&xr[o]), ri = F4::load(&xi[o]), D = F4::load(&in[o]);
            for (int j = 0; j < N; j++) { if (drive) a = a + D * F4(drive[j]); L[j] += sum(a * lr + b * li); R[j] += sum(a * rr + b * ri); const F4 t = a * C - b * S; b = a * S + b * C; a = t; }
            a.store(&re[o]); b.store(&im[o]); } }
};
}
