/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (FLUEGELSCHLAG) */
// The grand. Every key is a set of resonances: its strings, partial by partial, and the knock of wood and action under them.
// Their numbers were measured on a concert grand (Grand.h); what is played is calculated here, note by note. No recordings.
#pragma once
#include <memory>
#include "../core/Modes.h"
#include "../core/Room.h"
namespace fl {
using namespace core;
constexpr int LO = 21, HI = 108, NK = HI - LO + 1, BLK = 32, LASTDAMPER = 89;
#include "Grand.h"
#include "Scale.h"
struct Voicing {
    float hardness = 0;  // the felt: -1 .. +1, the colour of a softer or harder stroke at the same loudness
    float dynamic = 1;   // how far soft and loud are apart
    float decay = 1;     // how long it sings
    float sympathy = 1;  // the open strings' answer
    float knock = 1;     // the wood under the tone
    float action = 1;    // keys coming up, pedal
    float width = 1;     // stereo
    float soft = 0;      // left pedal
    float tone = 0;      // dB more or less at 5 kHz
    float age = 1;       // no key like its neighbour
};
class Piano {
    static constexpr int PULSE = 24, SHORT = 6; static constexpr double SPLIT = 1600; // samples of a stroke for low and for high modes, both centred alike
    struct Key { StereoModes m, kn; std::vector<const grand::Part *> of; std::vector<float> hz, kf; const grand::Key *g = nullptr; float damp = 1, trim = 1; bool held = false, on = false; int pulse = PULSE, kpulse = PULSE, polls = 0;
        float hz2[2]{}, hzk[2]{}, f1[2][2]{}, f2[2][2]{}; StereoModes open; bool openOn = false; float openDamp = 1; int idle = 0; };
    std::unique_ptr<Key[]> k{ new Key[NK] }; Voicing vo; double fs = 48000; float dt = 1 / 48000.f, rest = 1, win[2][PULSE]{}, c1[2]{}, c2[2]{}; Rng noise; double undo(double f, bool low) const { cplx a = 0; for (int j = 0; j < PULSE; j++) a += (double)win[low][j] * std::polar(1., -2 * PI * f / fs * j); return 1 / std::max(.35, std::abs(a)); } int calm = 0; double freq0[NK]{};
public:
    float lv[NK]{}; // for the panel
    double freq(int m) const { return freq0[m - LO]; }
    void prepare(double rate, const Voicing &v = Voicing(), unsigned serial = 11) { fs = rate; dt = (float)(1 / rate); vo = v; for (int a = 0; a < 2; a++) { const int n = a ? PULSE : SHORT, o = (PULSE - n) / 2; float w = 0; for (int j = 0; j < n; j++) w += win[a][o + j] = (float)(.5 - .5 * std::cos(2 * PI * (j + .5) / n)); for (float &x : win[a]) x /= w; }
        const double band[2][2] = { { 3600, 7000 }, { 7500, 13000 } }; for (int a = 0; a < 2; a++) { c1[a] = (float)(1 - std::exp(-2 * PI * std::min(band[a][1], rate * .45) / rate)); c2[a] = (float)(1 - std::exp(-2 * PI * band[a][0] / rate)); }
        for (int i = 0; i < NK; i++) build(i, serial);
        pedal(0.f); for (int i = 0; i < NK; i++) k[i].damp = k[i].openDamp = LO + i > LASTDAMPER ? 0.f : 1.f; }
    // the strongest mode of the ground tone sits beside its partial by some Hz: the tuner means that one
    static double beside(const grand::Key *g) { double best = 0, r = 1; for (int p = 0; p < g->parts; p++) { const auto &P = grand::PART[g->part + p]; if (P.n != 1) continue; for (int a = 0; a < P.count; a++) { const auto &M = grand::MODE[P.first + a]; const double e = (M.lr * M.lr + M.li * M.li + M.rr * M.rr + M.ri * M.ri) / M.loss; if (e > best) { best = e; r = P.ratio + M.shift / hz(g->midi); } } } return g->midi < 36 ? 1 : r; }
    void build(int i, unsigned serial) { Key &q = k[i]; q = Key(); const int m = LO + i; const grand::Key *g = grand::KEY; for (const auto &x : grand::KEY) if (std::abs(x.midi - m) < std::abs(g->midi - m)) g = &x; q.g = g; const bool own = g->midi == m;
        Rng r; r.s = 9176u * (unsigned)(m + 3) + serial; for (int a = 0; a < 5; a++) r(); const double f1 = hz(m) * std::pow(2, (curve(scale::STRETCH, m) + .7 * r() * vo.age) / 1200), up = hz(m) / hz(g->midi); freq0[i] = f1; const double base = f1 / beside(g);
        const double shaken = own ? 0 : vo.age, dampD = curveLog(scale::DAMPER, m), xd = curve(scale::STRIKE, m) * 1.12; int n = 0; for (int p = 0; p < g->parts; p++) if (grand::PART[g->part + p].ratio * base < fs * .42) n += grand::PART[g->part + p].count;
        q.m.size(n); q.open.size(std::min(10, (int)g->parts)); int at = 0, op = 0; std::vector<double> fs4; for (int p = 0; p < g->parts; p++) for (int a = 0; a < grand::PART[g->part + p].count; a++) fs4.push_back(grand::PART[g->part + p].ratio * base); auto lowV = [&](int a) { return fs4[std::min(fs4.size() - 1, (size_t)(a | 3))] < SPLIT; }; const double mid = .5 * (1 - vo.width);
        for (int p = 0; p < g->parts; p++) { const auto &P = grand::PART[g->part + p]; const double f = base * P.ratio; if (f >= fs * .42) break; const double lvl = std::pow(10, (1.3 * shaken * r() + vo.tone * std::clamp((f - 700) / 4300, 0., 1.5)) / 20), dn = std::sin(P.n * PI * xd), dm = LO + i > LASTDAMPER ? 0 : dampD * (.3 + 1.1 * dn * dn) * (1 + f / 5000), beat = up * (1 + .25 * shaken * r()); cplx big = 0; double bigA = 0, bigL = 1, bigR = 0;
            for (int a = 0; a < P.count; a++) { const auto &M = grand::MODE[P.first + a]; const double ff = f + M.shift * beat, loss = M.loss * std::sqrt(up) * (1 + .12 * shaken * r()) / vo.decay; const cplx back = std::polar(lvl * undo(f, lowV(at)), -2 * PI * ff * (PULSE * .5 - .5) / fs), l0(M.lr, M.li), r0(M.rr, M.ri); const cplx l = (l0 * (1 - mid) + r0 * mid) * back, rr = (r0 * (1 - mid) + l0 * mid) * back; q.m.set2(at, fs, ff, loss, l, rr, dm); q.of.push_back(&P); q.hz.push_back((float)f); const double A = std::abs(l) + std::abs(rr); if (A > bigA) { bigA = A; big = l; bigL = std::abs(l) / A; bigR = std::abs(rr) / A; } at++; }
            if (op < q.open.n && f < 3400 && bigA > 0) { const auto &M = grand::MODE[P.first]; (void)big; q.open.set2(op, fs, f, std::max(.3, M.loss * .5), cplx(bigL * 1.4), cplx(0, bigR * 1.4), dm); q.open.in[(size_t)op] = (float)(scale::SYMPATHY * vo.sympathy * curveLog(scale::EARLY, m) / DB / fs); op++; } }
        for (int v = 0; v < q.m.nv; v++) { bool low = true; for (int a = v * 4; a < std::min(at, v * 4 + 4); a++) low &= q.hz[(size_t)a] < SPLIT; if (low) q.m.slow = v + 1; else break; }
        // the wood stays where it is when the note moves
        q.kn.size(g->knocks); for (int a = 0; a < g->knocks; a++) { const auto &K = grand::KNOCK[g->knock + a]; if (K.f >= fs * .42) continue; const cplx back = std::polar(undo(K.f, K.f < SPLIT && grand::KNOCK[g->knock + std::min(g->knocks - 1, a | 3)].f < SPLIT) * std::pow(10, 1.2 * shaken * r() / 20), -2 * PI * K.f * (PULSE * .5 - .5) / fs); q.kn.set2(a, fs, K.f * (1 + .01 * shaken * r()), K.loss, cplx(K.lr, K.li) * back, cplx(K.rr, K.ri) * back); q.kf.push_back(K.f); } q.kf.resize((size_t)g->knocks, 100); for (int v = 0; v < q.kn.nv; v++) { bool low = true; for (int a = v * 4; a < std::min(g->knocks + 0, v * 4 + 4); a++) low &= q.kf[(size_t)a] < SPLIT; if (low) q.kn.slow = v + 1; else break; }
        q.trim = (float)std::pow(10, scale::TRIM[i] / 20); }
    // which of the five measured strokes, as a broken number 0 .. 4 (below 0: softer than the softest)
    static float layer(float v) { static constexpr Pt L[] = { { .283, 0 }, { .378, 1 }, { .535, 2 }, { .709, 3 }, { .882, 4 }, { 1, 4.55 } }; return v < .283f ? (v - .283f) / .11f : (float)curve(L, v); }
    static float between(const float *g, float x) { const int a = std::clamp((int)std::floor(x), 0, 3); return g[a] + (g[a + 1] - g[a]) * (x - a); }
    void noteOn(int m, float v) { if (m < LO || m > HI) return; Key &q = k[m - LO]; v = std::clamp(v, .01f, 1.f); const float x = 3 + (layer(v) - 3) * vo.dynamic, c = std::clamp(x + vo.hardness * 1.6f - vo.soft * 1.1f, -1.6f, 4.8f);
        // the level of the stroke, and its colour from another one if the felt is harder or softer
        const float want = 40 * std::log10((.25f + .75f * v) / .782f) * vo.dynamic, even = want - (between(q.g->loud, c) - q.g->loud[3]) - vo.soft * 3; float gg[5];
        for (int a = 0; a < q.m.n; a++) { const auto &P = *q.of[(size_t)a]; gg[0] = P.g3; gg[1] = P.g6; gg[2] = P.g9; gg[3] = 0; gg[4] = P.g15; q.m.in[(size_t)a] = std::pow(10.f, (between(gg, c) + even) / 20) * q.trim; }
        float KL[5], KH[5]; for (int a = 0; a < 5; a++) KL[a] = q.g->kg[a * 2], KH[a] = q.g->kg[a * 2 + 1]; const float kl = std::pow(10.f, between(KL, x) / 20) * vo.knock * q.trim, kh = std::pow(10.f, (between(KH, c) + even * .5f) / 20) * vo.knock * q.trim; for (int a = 0; a < q.kn.n; a++) q.kn.in[(size_t)a] = q.kf[(size_t)a] < 520 ? kl : q.kf[(size_t)a] < 900 || c >= 3 ? kh : kh * std::pow(q.kf[(size_t)a] / 900, -(3 - c) * .55f); // soft felt does not click
        for (int b = 0; b < 2; b++) { const int s = std::clamp((int)std::lround(c), 0, 4); q.hz2[b] += q.g->hiss[s * 2 * 2 + b * 2] * vo.knock * q.trim * scale::HISS[b]; q.hzk[b] = std::exp(-std::max(30.f, q.g->hiss[s * 4 + b * 2 + 1]) * dt); }
        if (!q.held) { q.damp = 0; } /* the damper is up before the hammer arrives */
        q.held = q.on = true; q.pulse = q.kpulse = 0; calm = 0; }
    void noteOff(int m) { if (m < LO || m > HI) return; Key &q = k[m - LO]; if (q.held && q.on && vo.action > 0) for (int a = 0; a < q.kn.n; a++) if (q.kf[(size_t)a] < 1e4f) { q.kn.in[(size_t)a] = q.kf[(size_t)a] > 450 ? 0 : .04f * vo.action * (1 + .4f * (float)noise()); q.kpulse = 0; } q.held = false; }
    // way of the pedal 0..1; the felts let go between a quarter and three quarters of it
    void pedal(float way) { const float f = std::clamp((.75f - way) * 2, 0.f, 1.f); rest = f * f * f; }
    float target(int i) const { return LO + i > LASTDAMPER || k[i].held ? 0.f : rest; }
    int sounding() const { int n = 0; for (int i = 0; i < NK; i++) n += k[i].on; return n; }
    // notes start exactly between two calls, whatever the block
    void render(float *L, float *R, int n) { while (n > 0) { const int N = std::min(n, BLK); part(L, R, N); L += N; R += N; n -= N; } }
private:
    void part(float *L, float *R, int N) { std::fill(L, L + N, 0.f); std::fill(R, R + N, 0.f); if (calm > (int)(5 * fs)) return; float all[BLK]{}, own[NK][BLK]; bool busy = false; const float gl = 1 - std::exp(-(float)N * dt / .012f);
        for (int i = 0; i < NK; i++) { Key &q = k[i]; q.damp += (target(i) - q.damp) * gl; if (q.damp < 1e-5f) q.damp = 0; if (!q.on) continue; busy = true; float l[BLK]{}, r[BLK]{}, d[2][BLK]{}, e[2][BLK]{};
            const bool hit = q.pulse < PULSE, kh = q.kpulse < PULSE; if (hit) for (int j = 0; j < N && q.pulse < PULSE; j++) { d[0][j] = win[0][q.pulse]; d[1][j] = win[1][q.pulse++]; } if (kh) for (int j = 0; j < N && q.kpulse < PULSE; j++) { e[0][j] = win[0][q.kpulse]; e[1][j] = win[1][q.kpulse++]; }
            q.m.run2(hit ? d[0] : nullptr, hit ? d[1] : nullptr, l, r, N, q.damp, dt); for (int j = 0; j < N; j++) all[j] += own[i][j] = .5f * (l[j] + r[j]);
            if (kh) q.idle = 0;
            if (q.kn.n && q.idle < fs * .8) { q.kn.run2(kh ? e[0] : nullptr, kh ? e[1] : nullptr, l, r, N, 0, dt); q.idle += N; if (q.idle >= fs * .8) q.kn.clear(); }
            for (int b = 0; b < 2; b++) if (q.hz2[b] > 1e-7f) for (int j = 0; j < N; j++) { const float g = q.hz2[b] *= q.hzk[b]; float *s = l; for (int c = 0; c < 2; c++, s = r) { const float x = (float)noise() * g; q.f1[b][c] += (x - q.f1[b][c]) * c1[b]; q.f2[b][c] += (q.f1[b][c] - q.f2[b][c]) * c2[b]; s[j] += q.f1[b][c] - q.f2[b][c]; } }
            for (int j = 0; j < N; j++) { L[j] += l[j]; R[j] += r[j]; }
            if (!hit && ++q.polls % 16 == 0) { const float en = q.m.energy(); lv[i] = std::sqrt(en); if (en < 1e-13f && q.idle >= fs * .8) { q.on = false; lv[i] = 0; q.m.clear(); } } }
        if (vo.sympathy > 0) for (int i = 0; i < NK; i++) { Key &q = k[i]; const float t = target(i); q.openDamp += (t - q.openDamp) * gl; if (t > .97f && !q.openOn) continue; float d[BLK]; const float g = 1 - q.openDamp; for (int j = 0; j < N; j++) d[j] = (all[j] - (q.on ? own[i][j] : 0)) * g; q.openOn = true; q.open.run2(d, d, L, R, N, q.openDamp, dt); if ((++q.polls & 31) == 0) { const float en = q.open.energy(); if (en < 1e-13f) { if (t > .97f) { q.open.clear(); q.openOn = false; } } else busy = true; } else if (calm == 0 && q.openOn && !busy) busy = q.open.energy() > 1e-13f; }
        calm = busy ? 0 : calm + N; }
};
}
