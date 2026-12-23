/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (instrument core, from NACHTEULE) */
// SAG: keys with weight, and a sound that gives way. Soft notes arrive a little later; a hard chord pulls the level down, then it blooms again.
#pragma once
#include "Math.h"
namespace core {
class Sag { double fs = 48000; float a = 0, b = 0, amt = 0, to = 0; public: void prepare(double r) { fs = r; a = b = 0; amt = to; } void set(float s) { to = s; }
    // slow enough never to bend a wave
    void run(float &l, float &r) { amt += (to - amt) * (float)(8 / fs); if (amt < 1e-4f) { a = b = 0; return; } a += (.5f * (l * l + r * r) - a) * (float)(1 / (.015 * fs)); const float e = std::sqrt(a); b += (e - b) * (float)(1 / ((e > b ? .045 : .38) * fs)); const float g = (1 + .55f * amt) / (1 + 2.2f * amt * b * 1.6f); l *= g; r *= g; }
    // the way of a hammer: seconds from the key to the string for a stroke of this strength
    static double way(float s, float v) { return s * (3 + 24 * std::pow(1 - v, 1.4)) * .001; } };
// what has been played and has not arrived yet
struct Moves { struct Move { int in = 0, note = 0; float v = 0; bool on = false; }; Move m[256]; int n = 0;
    template <class F> void put(Move h, F now) { for (int i = 0; i < n; i++) if (m[i].note == h.note) h.in = std::max(h.in, m[i].in + 1); /* one key never overtakes itself */ if (h.in <= 0 || n >= 256) now(h); else m[n++] = h; }
    int until(int most) const { for (int i = 0; i < n; i++) most = std::min(most, std::max(1, m[i].in)); return most; }
    template <class F> void pass(int samples, F now) { for (int i = 0; i < n; i++) m[i].in -= samples; for (int i = 0; i < n;) { if (m[i].in > 0) { i++; continue; } const Move h = m[i]; for (int j = i + 1; j < n; j++) m[j - 1] = m[j]; n--; now(h); } } };
}
