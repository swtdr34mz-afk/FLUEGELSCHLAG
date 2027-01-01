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
#include "Tuner.h"
struct Voicing {
    float hardness = 0;  // the felt: -1 .. +1, the colour of a softer or harder stroke at the same loudness
    float dynamic = 1;   // how far soft and loud are apart
    float decay = 1, answer = 1;     // how long it sings
    float sympathy = 1;  // the open strings' answer
    float width = 1;     // stereo
    float soft = 0;      // left pedal
    float age = 1;       // no key like its neighbour
};
class Piano {
    struct Key { StereoModes m, open, shine; bool glow = false; Onset at; std::vector<const grand::Part *> of; std::vector<float> shaken; std::vector<double> mf, ml, of0, sf, af; float tune = 0; float decay = 1, answer = 1; float mine[64]{}; int near = 0; float old = 0, oldTo = 0; const grand::Key *g = nullptr; float damp = 1, trim = 1, right = 1, top = 0, topTo = 0, tl = 0, tr = 0, openDamp = 1; bool held = false, on = false, openOn = false; int polls = 0, looks = 0; };
    std::unique_ptr<Key[]> k{ new Key[NK] }; Voicing vo; double fs = 48000; float dt = 1 / 48000.f, rest = 1; static constexpr int SHINE = 8; Rng noise; int calm = 0; float toneE = 0, haloE = 0, haloG = 1; static constexpr float HALO = .40f; /* the open strings at most: 8 dB under the tone */ double freq0[NK]{}; int look = 0;
public:
    /* the scale of the session (MTS-ESP), semitones for each key: its strings are tightened or let down, also while they sound */
    const float *tuned = nullptr;
    void retune(int i) { Key &q = k[i]; const float s = tuned ? tuned[LO + i] : 0.f; if (s != q.tune) turn(q, i, s); }
    float lv[NK]{}; int hits[NK]{}; // for the panel
    double freq(int m) const { return freq0[m - LO]; }
    void prepare(double rate, const Voicing &v = Voicing(), unsigned serial = 11) { fs = rate; dt = (float)(1 / rate); vo = v; noise.s = 77; for (int i = 0; i < NK; i++) build(i, serial);
        pedal(0.f); for (int i = 0; i < NK; i++) k[i].damp = k[i].openDamp = LO + i > LASTDAMPER ? 0.f : 1.f; }
    void build(int i, unsigned serial) { Key &q = k[i]; q = Key(); const int m = LO + i; const grand::Key *g = grand::KEY; for (const auto &x : grand::KEY) if (std::abs(x.midi - m) < std::abs(g->midi - m)) g = &x; q.g = g; const bool own = g->midi == m;
        Rng r; r.s = 9176u * (unsigned)(m + 3) + serial; for (int a = 0; a < 5; a++) r(); const double f1 = hz(m) * std::pow(2, (curve(scale::STRETCH, m) + .35 * r() * vo.age) / 1200), up = hz(m) / hz(g->midi), base = f1 / g->tune; freq0[i] = f1;
        const double shaken = own ? 0 : vo.age, dampD = curveLog(scale::DAMPER, m) * (m < 40 ? 1.25 : 1), xd = curve(scale::STRIKE, m) * 1.12, mid = .5 * (1 - vo.width); int n = 0; for (int p = 0; p < g->parts; p++) if (grand::PART[g->part + p].ratio * base < fs * .42) n += grand::PART[g->part + p].count + (sways(grand::PART[g->part + p]) ? 1 : 0);
        q.right = side(*g); q.m.size(n); q.open.size(std::min(10, (int)g->parts)); q.shine.size(SHINE); int at = 0, op = 0, sh = 0; const double sway = curve(scale::SWAY, m);
        for (int p = 0; p < g->parts; p++) { const auto &P = grand::PART[g->part + p]; const double f = base * P.ratio; if (f >= fs * .42) continue; const double dn = std::sin(P.n * PI * xd), dm = LO + i > LASTDAMPER ? 0 : dampD * (.3 + 1.1 * dn * dn) * (1 + f / 5000), beat = up * (1 + .2 * shaken * r()); double bigA = 0, bigL = 1, bigR = 0; if (p == 0) tuner.listen(*g, base, up, m);
            int best = 0; { double b = 0; for (int a = 0; a < P.count; a++) { const auto &M = grand::MODE[P.first + a]; const double e = std::hypot(M.lr, M.li) + std::hypot(M.rr, M.ri); if (e > b) { b = e; best = a; } } }
            for (int a = 0; a < P.count; a++) { const auto &M = grand::MODE[P.first + a]; const cplx l0(M.lr, M.li), r0(M.rr * q.right, M.ri * q.right); cplx l = (l0 * (1 - mid) + r0 * mid) , rr = (r0 * (1 - mid) + l0 * mid); const double A = std::abs(l) + std::abs(rr), fm = tuner.pitch(f + M.shift * beat, M.loss); const double lastLoss = std::max(tuner.loss(P.n, f + M.shift * beat, M.loss), m > 72 ? .12 * curveLog(scale::EARLY, m) / DB : 0.) * std::sqrt(up) * (1 + .1 * shaken * r()); if (a == best && sways(P)) { // the tone wanders: a part of the partial turns a little faster than the rest and pulls to the other side. Both together start exactly as measured
                    const double df = (.38 + .1 * P.n) * (1 + .3 * r()) * (r() > 0 ? 1 : -1); q.m.set2(at, fs, fm + df, lastLoss, l * sway, rr * -sway, dm); q.mf.push_back(fm + df); q.ml.push_back(lastLoss); q.of.push_back(&P); at++; l *= 1 - sway; rr *= 1 + sway; }
                q.m.set2(at, fs, fm, lastLoss, l, rr, dm); q.mf.push_back(fm); q.ml.push_back(lastLoss); q.of.push_back(&P); if (A > bigA) { bigA = A; bigL = std::abs(l) / A; bigR = std::abs(rr) / A; } at++; }
            if (op < q.open.n && f < 3400 && P.n > 0 && P.ratio > .9 && std::fabs(P.ratio / P.n - 1) < .06 && bigA > 0) { /* only true partials of the string: what the wood hums below them is no string */ q.open.set2(op, fs, f, std::max(m > 80 ? 3. : 1., grand::MODE[P.first].loss * .6), cplx(bigL * 1.4), cplx(0, bigR * 1.4), dm); q.of0.push_back(f); q.open.in[(size_t)op] = (float)(scale::SYMPATHY * curveLog(scale::EARLY, m) / DB / fs); op++; } }
        // the short ends of the strings between bridge and plate: no hammer strikes them, the damper calms them only by way of the string. The note itself wakes them, they shimmer on
        for (int a = 0, last = 0; a < (int)q.of.size() && sh < SHINE; a++) { const auto &P = *q.of[(size_t)a]; const double f = q.mf[(size_t)a]; if (P.n < 1 || P.n == last || f < 1700 || f > 9500 || f > fs * .4) continue; if (P.n > last + 0) last = P.n; const double d = (.7 + 1.1 * std::fabs(r())) * (r() > 0 ? 1 : -1), loss = 1.5 + f / 4500, x = PI * r(), y = PI * r(); q.shine.set2(sh, fs, f + d, loss, cplx(std::cos(x), std::sin(x)), cplx(std::cos(y), std::sin(y)), LO + i > LASTDAMPER ? 0 : 5); q.sf.push_back(f + d); q.shine.in[(size_t)sh] = (float)(2 * std::hypot(loss, 2 * PI * d) / fs * scale::SHINE); sh++; }
        for (int p = 0; p < 64; p++) q.mine[p] = (float)(1.1 * shaken * r());
        // the build-up moves with the note as a whole: partials, companions and board only fit each other together
        { for (int p = 1; p < 64; p++) { bool c = false; for (int a = 0; a < g->count && !c; a++) c = grand::SHORT[g->shorts + a].n == p; if (!c) { bool is = false; for (int x = 0; x < g->parts; x++) is |= grand::PART[g->part + x].n == p; if (is) break; } q.near = p + 1; } } q.at.size(g->count, fs); q.shaken.assign((size_t)g->count, 0.f);
        for (int a = 0; a < g->count; a++) { const auto &S = grand::SHORT[g->shorts + a]; const double f = S.n ? S.f * base : S.f * up; q.at.set(a, f, S.loss * up); q.af.push_back(f); q.shaken[(size_t)a] = f < fs * .45 ? 1.f : 0.f; }
        q.trim = (float)std::pow(10, scale::TRIM[i] / 20); }
    Tuner tuner; // while the keys are built
    // Left and right were measured in two places, and some keys reached them pushing against each other: added up (a phone, a club) they nearly
    // vanished. Such a key is turned over on the right, all of it: neither ear can tell. Never single partials: their build-ups only
    // cancel together at the start, it would click.
    static float side(const grand::Key &g) { struct M { cplx l, r; double f, loss; }; std::vector<M> a; const double f1 = hz(g.midi) * g.tune;
        for (int p = 0; p < g.parts; p++) { const auto &P = grand::PART[g.part + p]; for (int i = 0; i < P.count; i++) { const auto &x = grand::MODE[P.first + i]; a.push_back({ cplx(x.lr, x.li), cplx(x.rr, x.ri), f1 * P.ratio + x.shift, x.loss }); } }
        double both = 0, all = 0; for (const auto &x : a) for (const auto &y : a) { const cplx k = 1. / cplx(x.loss + y.loss + .7, -2 * PI * (x.f - y.f)); both += (x.l * std::conj(y.r) * k).real(); all += .5 * ((x.l * std::conj(y.l) + x.r * std::conj(y.r)) * k).real(); }
        return both < -.1 * all ? -1.f : 1.f; }
    // which of the five measured strokes, as a broken number 0 .. 4
    static bool sways(const grand::Part &P) { return Tuner::partial(P); }
    static float layer(float v) { static constexpr Pt L[] = { { .02, 0 }, { .13, .25 }, { .315, 1 }, { .476, 2 }, { .709, 3 }, { .965, 4 }, { 1, 4.1 } }; return (float)curve(L, v); }
    // The upper half under a hard hand: the measured hammer is a hard one, its glassy top sounds like a box with samples. Here the felt stays
    // rounder (the colour of a hard stroke grows more slowly, its level does not) and the highs above 4 kHz close a little, most on the hardest
    static constexpr float FELTED = .5f, CLOSED = 5.f; static float upper(int m) { const float x = std::clamp((m - 52) / 14.f, 0.f, 1.f); return x * x * (3 - 2 * x); }
    static float between(const float *g, float x) { const int a = std::clamp((int)std::floor(x), 0, 3); return g[a] + (g[a + 1] - g[a]) * (x - a); }
    const Voicing &voicing() const { return vo; }
    // live: felt, touch and left pedal count from the next stroke, so does the length of the tone; the open strings at once
    void setVoicing(const Voicing &v) { vo = v; }
    void clear() { toneE = haloE = 0; haloG = 1; for (int i = 0; i < NK; i++) { Key &q = k[i]; q.m.clear(); q.open.clear(); q.shine.clear(); q.glow = false; q.at.stop(); q.on = q.held = q.openOn = false; q.damp = q.openDamp = LO + i > LASTDAMPER ? 0.f : 1.f; q.old = q.oldTo = 0; lv[i] = 0; } }
    int strikes(int i) const { return hits[i]; } bool open(int i) const { return k[i].held || (rest < .5f && lv[i] > 1e-4f); } bool held(int m) const { return m >= LO && m <= HI && k[m - LO].held; }
    // under the pedal: bass notes nobody holds any more, near the new one, fade as if the felt brushed them
    void tidy(int m, float how) { for (int i = 0; i < NK && LO + i < 56; i++) if (LO + i != m && k[i].on && !k[i].held) k[i].oldTo = .19f * how; }
    // cut: how far the ground tones of this note step back
    void noteOn(int m, float v, float cut = 0) { if (m < LO || m > HI) return; Key &q = k[m - LO]; v = std::clamp(v, .01f, 1.f); const float up = upper(m), hit = 3 + (layer(v) - 3) * vo.dynamic, round = hit > 2 ? 2 + (hit - 2) * (1 - (1 - FELTED) * up) : hit;
        const float c = std::clamp(round + vo.hardness * 1.6f - vo.soft * 1.1f + .10f * up * vo.age * (float)noise(), 0.f, 4.15f);
        q.topTo = std::pow(10.f, -up * (1.f + CLOSED * std::clamp((hit - 1.2f) / 2.2f, 0.f, 1.f)) / 20) - 1; if (!q.on) { q.top = q.topTo; q.tl = q.tr = 0; }
        // the level of the stroke; its colour may come from a softer or harder one
        const float want = 40 * std::log10((.25f + .75f * v) / .782f) * vo.dynamic - vo.soft * 3, gain = std::pow(10.f, (want - (between(q.g->loud, c) - q.g->loud[3])) / 20) * q.trim;
        // no two strokes are alike: every partial a hair softer or louder. Partial and companions together, so the start stays silent
        float lf[64]; for (int p = 0; p < 64; p++) { const double f = freq0[m - LO] * p; float db = q.mine[p] + .35f * vo.age * (float)noise(); if (cut > 0 && f < 330) db -= cut * 11 * (float)std::min(1., (330 - f) / 200); lf[p] = std::pow(10.f, db / 20); }
        auto live = [&](int n) { return n < std::min(64, q.near) ? lf[n] : 1.f; };
        for (int a = 0; a < q.m.n; a++) { const auto &P = *q.of[(size_t)a]; const float gg[5] = { P.g[0], P.g[1], P.g[2], 1, P.g[3] }; q.m.in[(size_t)a] = std::max(0.f, between(gg, c)) * gain * live(P.n); }
        q.old = q.oldTo = 0; retune(m - LO);
        if (std::fabs(q.decay - vo.decay) > .004f) { q.decay = vo.decay; for (int a = 0; a < q.m.n; a++) { const double r = std::exp(-q.ml[(size_t)a] / q.decay / fs), w = std::min(2 * PI * q.mf[(size_t)a] * std::pow(2., q.tune / 12.) / fs, 2.95); q.m.c[(size_t)a] = (float)(r * std::cos(w)); q.m.s[(size_t)a] = (float)(r * std::sin(w)); } }
        hits[m - LO]++;
        if (!q.held) { q.damp = 0; } /* the damper is up before the hammer arrives */
        q.m.strike(); const int b = std::clamp((int)c, 0, 3); const float x = c - b, s = q.g->scale * gain, mid = .5f * (1 - vo.width);
        for (int a = 0; a < q.g->count; a++) { const auto &S = grand::SHORT[q.g->shorts + a]; const float h = q.shaken[(size_t)a] * s * (S.n ? live(S.n) : 1); if (h == 0) continue; const short *A = grand::AMP[q.g->shorts + a]; float w[4]; for (int z = 0; z < 4; z++) w[z] = (A[b * 4 + z] + x * (A[b * 4 + 4 + z] - A[b * 4 + z])) * h; w[2] *= q.right; w[3] *= q.right; q.at.add(a, w[0] * (1 - mid) + w[2] * mid, w[1] * (1 - mid) + w[3] * mid, w[2] * (1 - mid) + w[0] * mid, w[3] * (1 - mid) + w[1] * mid); }
        q.at.start(); q.answer = 0; q.held = q.on = true; calm = 0; }
    void noteOff(int m) { if (m < LO || m > HI) return; k[m - LO].held = false; }
    // way of the pedal 0..1; the felts let go between a quarter and three quarters of it
    void pedal(float way) { const float f = std::clamp((.75f - way) * 2, 0.f, 1.f); rest = f * f * f; }
    float target(int i) const { return LO + i > LASTDAMPER || k[i].held ? 0.f : rest; }
    int sounding() const { int n = 0; for (int i = 0; i < NK; i++) n += k[i].on; return n; }
    void render(float *L, float *R, int n) { while (n > 0) { const int N = std::min(n, BLK); part(L, R, N); L += N; R += N; n -= N; } }
private:
    /* every resonance keeps its loss (the length of the vector) and turns faster or slower */
    void turn(Key &q, int i, float s) { const double r = std::pow(2., s / 12.), was = std::pow(2., q.tune / 12.); q.tune = s; freq0[i] *= r / was;
        auto go = [&](std::vector<float> &c, std::vector<float> &z, const std::vector<double> &f) { for (size_t a = 0; a < f.size() && a < c.size(); a++) { const double len = std::hypot(c[a], z[a]), w = std::min(2 * PI * f[a] * r / fs, 2.95); c[a] = (float)(len * std::cos(w)); z[a] = (float)(len * std::sin(w)); } };
        go(q.m.c, q.m.s, q.mf); go(q.open.c, q.open.s, q.of0); go(q.shine.c, q.shine.s, q.sf); go(q.at.c, q.at.s, q.af); }
    void part(float *L, float *R, int N) { std::fill(L, L + N, 0.f); std::fill(R, R + N, 0.f); for (int i = 0; i < NK; i++) if (k[i].on) retune(i); for (int i = 0; i < 3; i++) { retune(look); look = (look + 1) % NK; } if (calm > (int)(5 * fs)) return; float all[BLK]{}, own[NK][BLK]; bool busy = false; const float gl = 1 - std::exp(-(float)N * dt / .012f), land = 1 - std::exp(-(float)N * dt / .035f), kt = dt / .003f, ks = 1 - std::exp(-2 * (float)PI * 4000 * dt); /* a damper leaves at once, but its felt settles softly */
        for (int i = 0; i < NK; i++) { Key &q = k[i]; { const float t = target(i); q.damp += (t - q.damp) * (t > q.damp ? land : gl); } if (q.damp < 1e-5f) q.damp = 0; if (!q.on) { if (q.glow) { float l[BLK]{}, r[BLK]{}; q.shine.run2(nullptr, l, r, N, q.damp, dt); for (int j = 0; j < N; j++) { L[j] += l[j]; R[j] += r[j]; } busy = true; if (++q.polls % 16 == 0 && q.shine.energy() < 1e-13f) { q.glow = false; q.shine.clear(); } } continue; } q.old += (q.oldTo - q.old) * gl * .15f; busy = true; float l[BLK]{}, r[BLK]{};
            q.m.run2(nullptr, l, r, N, std::max(q.damp, q.old), dt); if (q.at.on()) q.at.run(l, r, N); if (q.topTo < -.001f || q.top < -.001f) for (int j = 0; j < N; j++) { q.top += (q.topTo - q.top) * kt; q.tl += (l[j] - q.tl) * ks; q.tr += (r[j] - q.tr) * ks; l[j] += q.top * (l[j] - q.tl); r[j] += q.top * (r[j] - q.tr); } for (int j = 0; j < N; j++) { all[j] += own[i][j] = .5f * (l[j] + r[j]); L[j] += l[j]; R[j] += r[j]; }
            if (vo.sympathy > 0) { float d[BLK]; const float g = std::min(2.f, vo.sympathy); for (int j = 0; j < N; j++) d[j] = own[i][j] * g; q.shine.run2(d, L, R, N, q.damp, dt); q.glow = true; } else if (q.glow) q.shine.run2(nullptr, L, R, N, q.damp, dt);
            if (++q.polls % 16 == 0) { const float en = q.m.energy(); lv[i] = std::sqrt(en); if (en < 1e-13f && !q.at.on()) { q.on = false; lv[i] = 0; q.m.clear(); } } }
        // the open strings: only keys that do not sound themselves answer (a played string is there already). They are summed apart, so
        // that however many notes meet - a cluster - they stay a halo behind the tone and never swell past it
        float hl[BLK]{}, hr[BLK]{}; bool halo = false; const float drive = vo.sympathy;
        for (int i = 0; i < NK; i++) { Key &q = k[i]; const float t = target(i); q.openDamp += (t - q.openDamp) * gl; q.answer += ((q.on ? 0.f : 1.f) - q.answer) * gl; if (t > .97f && !q.openOn) continue; float d[BLK]; const float g = (1 - q.openDamp) * q.answer * drive; for (int j = 0; j < N; j++) d[j] = all[j] * g; q.openOn = halo = true; q.open.run2(d, hl, hr, N, q.openDamp, dt); if ((++q.looks & 31) == 0) { const float en = q.open.energy(); if (en < 1e-13f) { if (t > .97f) { q.open.clear(); q.openOn = false; } } else busy = true; } else if (calm == 0 && q.openOn && !busy) busy = q.open.energy() > 1e-13f; }
        if (halo) { float a = 0, b = 0; for (int j = 0; j < N; j++) { a += L[j] * L[j] + R[j] * R[j]; b += hl[j] * hl[j] + hr[j] * hr[j]; } const float ks = 1 - std::exp(-(float)N * dt / .06f), kt = a / N > toneE ? ks : 1 - std::exp(-(float)N * dt / .12f); toneE += (a / N - toneE) * kt; haloE += (b / N - haloE) * ks;
            const float most = HALO * HALO * toneE, want = haloE > most && haloE > 1e-14f ? std::sqrt(most / haloE) : 1.f, from = haloG; haloG += (want - haloG) * ks; for (int j = 0; j < N; j++) { const float g = from + (haloG - from) * (float)(j + 1) / (float)N; L[j] += hl[j] * g; R[j] += hr[j] * g; } }
        else { toneE = haloE = 0; haloG = 1; }
        calm = busy ? 0 : calm + N; }
};
}
