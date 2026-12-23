/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (FLUEGELSCHLAG) */
// Everything between the keys and the loudspeaker: the weight of the keys (SAG), the tidy bass (CLEAN UP), the grand, the stage, the hall,
// the guard. The plugin and the tools play the same.
#pragma once
#include "../core/Room.h"
#include "../core/Touch.h"
#include "Piano.h"
namespace fl {
struct Settings { int sag = 3; /* off, light, medium, heavy */ float cleanUp = 1; float level = 1, width = 1, bass = 0, air = 0; /* dB */ float stage = .5f, hall = .16f, hallTime = 2.1f, hallTone = .38f; };
// a gentle shelf, low or high
struct Shelf { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2]{}; float now = 0; void set(double fs, double f, float db, bool high) { now = db; const double A = std::pow(10, db / 40), w = 2 * core::PI * f / fs, c = std::cos(w), q = std::sin(w) / 2 * std::sqrt((A + 1 / A) * (1 / .8 - 1) + 2), s = high ? -1 : 1, r = 2 * std::sqrt(A) * q, a0 = (A + 1) + s * (A - 1) * c + r; b0 = A * ((A + 1) - s * (A - 1) * c + r) / a0; b1 = s * 2 * A * ((A - 1) - s * (A + 1) * c) / a0; b2 = A * ((A + 1) - s * (A - 1) * c - r) / a0; a1 = -s * 2 * ((A - 1) + s * (A + 1) * c) / a0; a2 = ((A + 1) + s * (A - 1) * c - r) / a0; }
    float run(int c, float x) { const double y = b0 * x + z[c][0]; z[c][0] = b1 * x - a1 * y + z[c][1]; z[c][1] = b2 * x - a2 * y; return (float)y; } void reset() { z[0][0] = z[0][1] = z[1][0] = z[1][1] = 0; } };
class Player { Shelf low, high; float wide = 1; int tick = 0; Piano piano; core::Sag sag; core::Moves moves; core::Stage stage; core::Reverb hall; core::Guard guard; Settings s; double fs = 48000; int lag[128]{}; bool down[128]{}; bool pedalDown = false; float lv = 1, mx[2]{};
    void now(const core::Moves::Move &h) { if (!h.on) { piano.noteOff(h.note); return; }
        float cut = 0; if (s.cleanUp > 0 && h.note < 60) { int lowest = 128; for (int i = 0; i < h.note; i++) if (piano.held(i)) { lowest = i; break; }
            if (lowest < 128) cut = s.cleanUp * .75f * std::min(1.f, (60 - h.note) / 10.f); // a low note above a lower one leaves the ground to it
            else if (pedalDown && h.note < 52) piano.tidy(h.note, s.cleanUp); } // a new bass under the pedal: what the last one left behind makes way
        piano.noteOn(h.note, h.v, cut); }
public:
    Piano &grand() { return piano; } const Piano &grand() const { return piano; } int latency() const { return guard.n; }
    void prepare(double rate, const Voicing &v, const Settings &q) { fs = rate; piano.prepare(rate, v); sag.set(q.sag / 3.f); sag.prepare(rate); stage.prepare(rate); hall.prepare(rate); guard.prepare(rate); moves.n = 0; set(q); lv = s.level; wide = s.width; low.set(fs, 130, s.bass, false); high.set(fs, 4200, s.air, true); low.reset(); high.reset(); mx[0] = s.stage; mx[1] = s.hall; for (int i = 0; i < 400; i++) hall.set(s.hallTime, s.hallTone); }
    void set(const Settings &q) { s = q; sag.set(q.sag / 3.f); hall.set(q.hallTime, q.hallTone); }
    void noteOn(int n, float v) { const float w = s.sag / 3.f; core::Moves::Move h; h.on = true; h.note = n; h.v = std::pow(std::clamp(v, .01f, 1.f), 1 + .3f * w); h.in = lag[n] = (int)std::lround(core::Sag::way(w, v) * fs); moves.put(h, [&](auto &x) { now(x); }); }
    void noteOff(int n) { core::Moves::Move h; h.note = n; h.in = lag[n]; moves.put(h, [&](auto &x) { now(x); }); }
    void pedal(float way) { pedalDown = way > .5f; piano.pedal(way); }
    void setVoicing(const Voicing &v) { piano.setVoicing(v); }
    void allOff() { moves.n = 0; pedal(0); for (int i = LO; i <= HI; i++) piano.noteOff(i); }
    void render(float *L, float *R, int n) { while (n > 0) { const int N = moves.until(std::min(n, BLK)); piano.render(L, R, N); const float g = (float)(20 / fs);
            for (int j = 0; j < N; j++) { lv += (s.level - lv) * g; mx[0] += (s.stage - mx[0]) * g; mx[1] += (s.hall - mx[1]) * g; wide += (s.width - wide) * g; if ((++tick & 31) == 0) { if (std::fabs(low.now - s.bass) > .01f) low.set(fs, 130, low.now + (s.bass - low.now) * .12f, false); if (std::fabs(high.now - s.air) > .01f) high.set(fs, 4200, high.now + (s.air - high.now) * .12f, true); }
                const float mid = .5f * (L[j] + R[j]), side = .5f * (R[j] - L[j]) * wide; float l = high.run(0, low.run(0, mid - side)) * lv * .4f, r = high.run(1, low.run(1, mid + side)) * lv * .4f; sag.run(l, r); const float x[2] = { l, r }; float e[2], in[2], y[2]; stage.run(x, e); for (int c = 0; c < 2; c++) in[c] = x[c] * .55f + e[c] * .6f; hall.run(in, y);
                float z[2]; for (int c = 0; c < 2; c++) z[c] = x[c] + mx[0] * e[c] + mx[1] * y[c]; const float a = std::max(std::fabs(z[0]), std::fabs(z[1])); if (!(a < 1e6f)) { hall.reset(); stage.prepare(fs); guard.reset(); piano.clear(); low.reset(); high.reset(); L[j] = R[j] = 0; continue; } guard.run(z, a); L[j] = z[0]; R[j] = z[1]; }
            moves.pass(N, [&](auto &x) { now(x); }); L += N; R += N; n -= N; } }
};
}
