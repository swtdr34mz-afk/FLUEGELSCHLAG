/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (FLUEGELSCHLAG) */
// The grand: 88 felt hammers, about 230 strings, a bridge and a soundboard. Only what is a piano stands here; what any instrument
// could need (resonances, contact, strings on a bridge, bodies, room) is in core/.
#pragma once
#include <memory>
#include "../core/Body.h"
#include "../core/Contact.h"
#include "../core/Room.h"
#include "../core/Strings.h"
namespace fl {
using namespace core;
constexpr int LO = 21, HI = 108, NK = HI - LO + 1, BLK = 32, LASTDAMPER = 89;
struct Voicing {
    float hardness = 0;  // the felt: -1 cotton .. +1 lacquered
    float unison = 1;    // how far the strings of one note are apart (1 = a good tuner, 6 = a bar at midnight)
    float decay = 1;     // how long it sings
    float sympathy = 1;  // the open strings' answer
    float knock = 1;     // keys, hammers, felt
    float body = .62f;   // 0 strings only .. 1 all wood
    float width = .7f;   // stereo
    float soft = 0;      // left pedal: 0 .. 1, the hammer leaves the first string and plays with fresh felt
    float strip = 0;     // a strip of felt between hammers and strings
    float tone = 0;      // dB more or less at 5 kHz
    float phantom = 1;   // the strings' stretching: the growl of hard bass notes
    float age = 1;
};
#include "Scale.h"
class Piano {
    struct Key { Modes m; Contact ct; float st = 0, pan = 0, damp = 1, vel = 0; bool held = false, on = false; Striker h; int strings = 3; double f0 = 0, B = 0, gain = 1, len = 1, mu = 1;
        float dcx = 0, dcy = 0, la[2]{}, lb[2]{}, lc[2]{}, ls[2]{}, lg[2]{}; // phantom partials: two stretching modes
        float nz = 0, nzk = 0, nzl = 0, nzm = 0, nzc = .1f, own[BLK]{}; Modes open; bool openOn = false; float openDamp = 1; int idle = 0, polls = 0; int &pollCount() { return polls; } };
    std::unique_ptr<Key[]> k{ new Key[NK] }; Body body; Voicing vo; double fs = 48000; float dt = 1 / 48000.f, rest = 1; Rng rn, noise; Spread spread[2]; float bus[Body::ST][BLK]{}; float bodyG = 1, dirG = 1; int calm = 0;
public:
    float lv[NK]{}; // for the panel
    const Body &board() const { return body; }
    double freq(int m) const { return k[m - LO].f0; } double inharm(int m) const { return k[m - LO].B; } double level(int m) const { return k[m - LO].gain; }
    void prepare(double rate, const Voicing &v = Voicing(), unsigned serial = 11) { fs = rate; dt = (float)(1 / rate); vo = v; rn = Rng(); rn.s = serial; BodySpec b;
        b.serial = serial * 31 + 7; b.width = v.width; body.prepare(rate, b, [](double f) { return curveLog(scale::BOARD, std::log2(f)); }); bodyG = std::sqrt(v.body); dirG = std::sqrt(1 - v.body);
        for (int i = 0; i < NK; i++) build(i);
        spread[0].prepare(fs, 1.31, 2.9, 4.7); spread[1].prepare(fs, 1.53, 3.3, 5.3);
        pedal(0.f); for (int i = 0; i < NK; i++) k[i].damp = k[i].openDamp = LO + i > LASTDAMPER ? 0.f : 1.f; }
    void build(int i) { Key &q = k[i]; const int m = LO + i; q = Key(); const double x = m; Rng own; own.s = 9176u * (unsigned)(m + 3) + rn.s; for (int a = 0; a < 5; a++) own();
        q.B = curveLog(scale::INHARM, x) * (1 + .06 * own() * vo.age); q.f0 = hz(m) * std::pow(2, (curve(scale::STRETCH, x) + .5 * own() * vo.age) / 1200);
        q.len = curveLog(scale::LENGTH, x); q.mu = curveLog(scale::TENSION, x) / std::pow(2 * q.len * hz(m), 2); q.strings = m < scale::TWO ? 1 : m < scale::THREE ? 2 : 3; const int S = q.strings;
        q.h.mass = curveLog(scale::HAMMER, x) / S * (1 + .03 * own() * vo.age); q.h.p = curve(scale::FELTP, x) - .3 * vo.strip; q.h.K = curveLog(scale::FELTK, x) / S * std::pow(6, vo.hardness) * std::pow(.45, vo.soft) * std::pow(.012, vo.strip) * (1 + .18 * own() * vo.age); q.h.loss = .25 + .35 * vo.strip;
        const double x0 = curve(scale::STRIKE, x), wide = curve(scale::FELTWIDTH, x) * (1 + 1.2 * vo.strip) / q.len; q.st = (float)((x - LO) / (NK - 1) * (Body::ST - 1)); q.pan = (float)(std::clamp((x - 62) / 46, -1., 1.) * .42 * vo.width);
        const double top = std::min(14500., fs * .42); int P = 0; while (P < 110 && partial(q.f0, q.B, P + 1) < top) P++;
        auto shape = [&](int n) { const double a = n * PI * wide * .5; return std::sin(n * PI * x0) * (a > 1e-6 ? std::sin(a) / a : 1); };
        // the strings, partial by partial, tied together at the bridge
        double det[3]; for (int s = 0; s < 3; s++) det[s] = own() * vo.unison; { const double mean = S == 3 ? (det[0] + det[1] + det[2]) / 3 : S == 2 ? (det[0] + det[1]) / 2 : det[0]; for (double &d : det) d -= mean; }
        const double cent = curve(scale::UNISON, x) * std::log(2.) / 1200, early = curveLog(scale::EARLY, x) / DB / vo.decay, late = curveLog(scale::LATE, x) / DB / vo.decay, xd = x0 * 1.12, dampD = curveLog(scale::DAMPER, x), softHit = 1 - vo.soft * .93;
        struct Part { double f, loss; cplx g; double in, dmp; }; std::vector<Part> all; std::vector<cplx> sum((size_t)P); double openLoss[12]{}, openF[12]{}, openD[12]{}, openY[12]{}; int openN = 0;
        for (int n = 1; n <= P; n++) { const double f = partial(q.f0, q.B, n), w = 2 * PI * f, air = late * (1 + (x < 72 ? 6 : std::max(1., 6 - (x - 72) * .28)) * std::pow(f / 5000, 1.4)); cplx y = body.admittance(f, q.st); y = cplx(std::clamp(y.real(), .45, 1.9), std::clamp(y.imag(), -.8, .8)); const double take = std::max(early * std::pow(n, .16) * (1 + std::pow(f / 8000, 1.5)) / (1 + std::pow(f / 6500, 2) * .4) - air * .5, .1); const cplx br = y * take / (double)S;
            double sh[3], hit[3]; for (int s = 0; s < S; s++) { sh[s] = det[s] * cent * w; hit[s] = s == 0 && S > 1 ? softHit : 1; } const Unison u = couple(S, sh, air, br, hit); const double sg = (n & 1 ? 1 : -1) * shape(n) * std::pow(10, (curve(scale::AIR, std::log2(f)) + vo.tone * std::clamp((f - 700) / 4300, 0., 1.5)) / 20), dn = std::sin(n * PI * xd), dm = dampD * (.3 + 1.1 * dn * dn) * (1 + f / 5000);
            for (int s = 0; s < u.n; s++) { all.push_back({ f + u.rate[s].imag() / (2 * PI), -u.rate[s].real(), u.gain[s] * sg, 1, dm }); sum[(size_t)n - 1] += u.gain[s] * sg; }
            // the sideways swing: hardly touches the bridge, sings longest
            const double side = .11 * (1 + .5 * own()); all.push_back({ f * (1 + .00012 * own() * vo.age), air + take * .05, cplx(0, side * S) * sg, 1, dm });
            if (openN < 10 && f < 3400) { openF[openN] = f * (1 + det[0] * cent * .5); openLoss[openN] = air + take * .3; openD[openN] = dm; openY[openN] = .07 * take / S; openN++; } }
        // how loud: the note at a medium stroke through strings, wood and air
        tune(q, x0, wide, P); q.ct.start(q.h, 1.4f); const int L = (int)(.03 * fs); std::vector<float> F((size_t)L); q.ct.run(F.data(), L); double e = 0; const cplx pl = std::sqrt(.5 * (1 - q.pan)), pr = std::sqrt(.5 * (1 + q.pan));
        for (int n = 1; n <= P; n++) { const double f = partial(q.f0, q.B, n); cplx s = 0; const cplx z = std::polar(1., -2 * PI * f / fs); cplx t = 1; for (int j = 0; j < L; j++) { s += t * (double)F[(size_t)j]; t *= z; if (j > 200 && F[(size_t)j] == 0) break; } cplx l, r; body.answer(f, q.st, l, r); l = l * (double)bodyG + pl * (double)dirG; r = r * (double)bodyG + pr * (double)dirG; const double ls = early * std::pow(n, .16); const double a = std::abs(s * sum[(size_t)n - 1]) * std::pow(10, curve(scale::EAR, std::log2(f)) / 20); e += a * a * (std::norm(l) + std::norm(r)) * .25 * (1 - std::exp(-2 * ls * .4)) / (2 * ls * .4); }
        q.gain = std::pow(10, (curve(scale::LOUD, x) + scale::TRIM[i]) / 20) * .05 / std::sqrt(e + 1e-30);
        q.m.size((int)all.size()); for (size_t a = 0; a < all.size(); a++) q.m.set((int)a, fs, all[a].f, all[a].loss, all[a].g * q.gain, all[a].in, all[a].dmp);
        q.open.size(openN); for (int a = 0; a < openN; a++) q.open.set(a, fs, openF[a], openLoss[a], cplx(1), openY[a] / fs * vo.sympathy, openD[a]); if (LO + i > LASTDAMPER) for (auto &d : q.m.dmp) d = 0;
        for (int a = 0; a < 2; a++) { const double fl = q.f0 * curve(scale::STRETCHMODE, x) * (a ? 2.03 : 1), r = std::exp(-PI * fl / 45 / fs); q.lc[a] = (float)(r * std::cos(2 * PI * fl / fs)); q.ls[a] = (float)(r * std::sin(2 * PI * fl / fs)); q.lg[a] = (float)((1 - r) * 5); }
        q.nzc = (float)(1 - std::exp(-2 * PI * 420 / fs)); }
    void tune(Key &q, double x0, double wide, int P) { q.ct.clear(fs); const double mm = q.mu * q.len * .5; for (int n = 1; n <= std::min(P, 100); n++) { const double a = n * PI * wide * .5; q.ct.mode(partial(q.f0, q.B, n), std::sin(n * PI * x0) * std::sin(a) / a, mm); } }
    static float speed(float v) { return .42f * std::pow(5.2f / .42f, std::pow(std::clamp(v, 0.f, 1.f), .95f)); } // key velocity to m/s
    void noteOn(int m, float v) { if (m < LO || m > HI) return; Key &q = k[m - LO]; q.held = q.on = true; q.vel = v; q.ct.start(q.h, speed(v)); q.nz += (.2f + 1.1f * v * v) * (.05f + .0009f * (float)std::max(0, m - 48)) * vo.knock; q.nzk = (float)std::exp(-1 / (.011 * fs)); calm = 0; }
    void noteOff(int m) { if (m < LO || m > HI) return; Key &q = k[m - LO]; if (q.held && q.on) { q.nz += .006f * vo.knock; q.nzk = (float)std::exp(-1 / (.02 * fs)); } q.held = false; }
    // way of the pedal 0..1; the felts let go between a quarter and three quarters of it
    void pedal(float way) { const float f = std::clamp((.75f - way) * 2, 0.f, 1.f), was = rest; rest = f * f * f; if (was > .5f && rest < .5f) k[20].nz += .004f * vo.knock; }
    float target(int i) const { return LO + i > LASTDAMPER || k[i].held ? 0.f : rest; }
    int sounding() const { int n = 0; for (int i = 0; i < NK; i++) n += k[i].on; return n; }
    void render(float *L, float *R, int n) { while (n > 0) { const int N = std::min(n, BLK); part(L, R, N); L += N; R += N; n -= N; } }
private:
    void part(float *L, float *R, int N) { std::fill(L, L + N, 0.f); std::fill(R, R + N, 0.f); if (calm > (int)(5 * fs)) return; for (auto &b : bus) std::fill(b, b + N, 0.f); float all[BLK]{}; bool busy = false; const float gl = 1 - std::exp(-(float)N * dt / .012f);
        for (int i = 0; i < NK; i++) { Key &q = k[i]; q.damp += (target(i) - q.damp) * gl; if (q.damp < 1e-5f) q.damp = 0; if (!q.on) continue; busy = true; float F[BLK], y[BLK]{}; const bool hit = q.ct.on; if (hit) q.ct.run(F, N); q.m.run(hit ? F : nullptr, y, N, q.damp, dt); std::memcpy(q.own, y, sizeof y);
            if (vo.phantom > 0 && LO + i < 64) { const float g = vo.phantom * scale::PHANTOM * std::min(1.f, (64 - (LO + i)) / 16.f); for (int j = 0; j < N; j++) { const float a2 = y[j] * y[j], s = a2 / (1 + 1.2f * std::sqrt(a2)), h = s - q.dcx + .995f * q.dcy; q.dcx = s; q.dcy = h; float o = .35f * h; for (int a = 0; a < 2; a++) { const float x = q.la[a] + h * q.lg[a], t = x * q.lc[a] - q.lb[a] * q.ls[a]; q.lb[a] = x * q.ls[a] + q.lb[a] * q.lc[a]; q.la[a] = t; o += t * (a ? .5f : 1.f); } y[j] += g * o; } }
            for (int j = 0; j < N; j++) all[j] += y[j];
            const float l = std::sqrt(.5f * (1 - q.pan)) * dirG, r = std::sqrt(.5f * (1 + q.pan)) * dirG; for (int j = 0; j < N; j++) { L[j] += y[j] * l; R[j] += y[j] * r; }
            if (q.nz > 1e-7f) for (int j = 0; j < N; j++) { q.nzl += ((float)noise() * q.nz - q.nzl) * q.nzc; q.nzm += (q.nzl - q.nzm) * q.nzc; q.nz *= q.nzk; y[j] += q.nzm * scale::KNOCK; }
            toBus(q.st, y, N); if (!hit && ++q.pollCount() % 16 == 0) { const float e = q.m.energy(); lv[i] = std::sqrt(e); if (e < 1e-13f && q.nz < 1e-7f) { q.on = false; lv[i] = 0; q.m.clear(); } } }
        if (vo.sympathy > 0) for (int i = 0; i < NK; i++) { Key &q = k[i]; const float t = target(i); q.openDamp += (t - q.openDamp) * gl; if (q.open.n == 0) continue; if (t > .97f && !q.openOn) continue; float d[BLK], y[BLK]{}; const float g = 1 - q.openDamp; for (int j = 0; j < N; j++) d[j] = -(all[j] - (q.on ? q.own[j] : 0)) * g; q.openOn = true; q.open.run(d, y, N, q.openDamp, dt); if (t > .97f && ++q.idle > 16) { q.idle = 0; if (q.open.energy() < 1e-13f) { q.open.clear(); q.openOn = false; } } else if (!busy && ++q.idle > 64) { q.idle = 0; if (q.open.energy() > 1e-12f) busy = true; } toBus(q.st, y, N); const float l = std::sqrt(.5f * (1 - q.pan)) * dirG, r = std::sqrt(.5f * (1 + q.pan)) * dirG; for (int j = 0; j < N; j++) { L[j] += y[j] * l; R[j] += y[j] * r; } }
        for (int j = 0; j < N; j++) { L[j] = spread[0].run(L[j]); R[j] = spread[1].run(R[j]); }
        float bl[BLK]{}, br[BLK]{}; const float *p[Body::ST]; for (int a = 0; a < Body::ST; a++) p[a] = bus[a]; body.run(p, bl, br, N); for (int j = 0; j < N; j++) { L[j] += bl[j] * bodyG; R[j] += br[j] * bodyG; } calm = busy ? 0 : calm + N; }
    void toBus(float st, const float *y, int N) { const int a = std::clamp((int)st, 0, Body::ST - 2); const float g = st - a; for (int j = 0; j < N; j++) { bus[a][j] += y[j] * (1 - g); bus[a + 1][j] += y[j] * g; } }
};
}
