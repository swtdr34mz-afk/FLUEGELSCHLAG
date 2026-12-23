/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (FLUEGELSCHLAG) */
// Everything between the keys and the loudspeaker: the weight of the keys (SAG), the tidy bass (CLEAN UP), the grand, the stage, the hall,
// the guard. The plugin and the tools play the same.
#pragma once
#include "../core/Room.h"
#include "../core/Case.h"
#include "../core/Touch.h"
#include "Piano.h"
namespace fl {
struct Settings { int sag = 3; /* off, light, medium, heavy */ float cleanUp = 1; float level = 1, width = 1, bass = 0, air = 0; /* dB */ float stage = .5f, hall = .16f, hallTime = 2.1f, hallTone = .38f; };
// BASS and AIR: the sound is split by two gentle filters that never change, only their gains move, so nothing can tick while a knob turns
struct Tilt { float lo[2]{}, hi[2]{}, gl = 0, gh = 0, a = 0, b = 0, k = 0, tl = 0, th = 0; void prepare(double fs) { a = (float)(1 - std::exp(-2 * core::PI * 170 / fs)); b = (float)(1 - std::exp(-2 * core::PI * 2600 / fs)); k = (float)(1 / (.02 * fs)); reset(); gl = tl; gh = th; }
    void set(float bass, float air) { if (bass != sb) { sb = bass; tl = std::pow(10.f, bass / 20) - 1; } if (air != sa) { sa = air; th = std::pow(10.f, air / 20) - 1; } }
    void move() { gl += (tl - gl) * k; gh += (th - gh) * k; } void reset() { lo[0] = lo[1] = hi[0] = hi[1] = 0; }
    float run(int c, float x) { lo[c] += (x - lo[c]) * a; hi[c] += (x - hi[c]) * b; return x + gl * lo[c] + gh * (x - hi[c]); }
private: float sb = 0, sa = 0; };
// ten fingers as hard as they can, pedal down, stay just below the guard: room for a mix, and VOLUME does not touch SAG
constexpr float OUT = .45f, BOX = .10f; // BOX: how much the case answers
class Player { Tilt tone; float wide = 1; Piano piano; core::Sag sag; core::Moves moves; core::Stage stage; core::Case box; core::Reverb hall; core::Guard guard; Settings s; double fs = 48000; int lag[128]{}; bool down[128]{}; bool pedalDown = false; float lv = 1, mx[2]{};
    void now(const core::Moves::Move &h) { if (!h.on) { piano.noteOff(h.note); return; }
        float cut = 0; if (s.cleanUp > 0 && h.note < 60) { int lowest = 128; for (int i = 0; i < h.note; i++) if (piano.held(i)) { lowest = i; break; }
            if (lowest < 128) cut = s.cleanUp * .75f * std::min(1.f, (60 - h.note) / 10.f); // a low note above a lower one leaves the ground to it
            else if (pedalDown && h.note < 52) piano.tidy(h.note, s.cleanUp); } // a new bass under the pedal: what the last one left behind makes way
        piano.noteOn(h.note, h.v, cut); }
public:
    Piano &grand() { return piano; } const Piano &grand() const { return piano; } int latency() const { return guard.n; }
    void prepare(double rate, const Voicing &v, const Settings &q) { fs = rate; piano.prepare(rate, v); sag.set(q.sag / 3.f); sag.prepare(rate); stage.prepare(rate); box.prepare(rate); hall.prepare(rate); guard.prepare(rate); moves.n = 0; set(q); lv = s.level; wide = s.width; tone.prepare(fs); mx[0] = s.stage; mx[1] = s.hall; for (int i = 0; i < 400; i++) hall.set(s.hallTime, s.hallTone); }
    void set(const Settings &q) { s = q; tone.set(q.bass, q.air); sag.set(q.sag / 3.f); hall.set(q.hallTime, q.hallTone); }
    void noteOn(int n, float v) { const float w = s.sag / 3.f; core::Moves::Move h; h.on = true; h.note = n; h.v = std::pow(std::clamp(v, .01f, 1.f), 1 + .3f * w); h.in = lag[n] = (int)std::lround(core::Sag::way(w, v) * fs); moves.put(h, [&](auto &x) { now(x); }); }
    void noteOff(int n) { core::Moves::Move h; h.note = n; h.in = lag[n]; moves.put(h, [&](auto &x) { now(x); }); }
    void pedal(float way) { pedalDown = way > .5f; piano.pedal(way); }
    void setVoicing(const Voicing &v) { piano.setVoicing(v); }
    void allOff() { moves.n = 0; pedal(0); for (int i = LO; i <= HI; i++) piano.noteOff(i); }
    void render(float *L, float *R, int n) { while (n > 0) { const int N = moves.until(std::min(n, BLK)); piano.render(L, R, N); const float g = (float)(20 / fs);
            for (int j = 0; j < N; j++) { lv += (s.level - lv) * g; mx[0] += (s.stage - mx[0]) * g; mx[1] += (s.hall - mx[1]) * g; wide += (s.width - wide) * g; tone.move();
                const float mid = .5f * (L[j] + R[j]), side = .5f * (R[j] - L[j]) * wide; float l = tone.run(0, mid - side) * .4f, r = tone.run(1, mid + side) * .4f; sag.run(l, r); const float x[2] = { l, r }; float e[2], in[2], y[2]; stage.run(x, e); float w[2]; box.run(x, w); for (int c = 0; c < 2; c++) in[c] = x[c] * .55f + e[c] * .6f + w[c] * .3f; hall.run(in, y);
                float z[2]; for (int c = 0; c < 2; c++) z[c] = (x[c] + mx[0] * e[c] + (.3f + 1.4f * mx[0]) * BOX * w[c] + mx[1] * y[c]) * lv * OUT; const float a = std::max(std::fabs(z[0]), std::fabs(z[1])); if (!(a < 1e6f)) { hall.reset(); stage.prepare(fs); box.prepare(fs); guard.reset(); piano.clear(); tone.reset(); L[j] = R[j] = 0; continue; } guard.run(z, a); L[j] = z[0]; R[j] = z[1]; }
            moves.pass(N, [&](auto &x) { now(x); }); L += N; R += N; n -= N; } }
};
}
