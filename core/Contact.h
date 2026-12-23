/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (instrument core) */
// Something soft with a mass meets something that swings: a felt hammer on a string, a mallet on a bar, a stick on a skin.
// The struck thing is given by its own modes at the point of contact; the result is the force over time, four times oversampled.
#pragma once
#include "Math.h"
namespace core {
struct Striker { double mass = .004, K = 4e9, p = 2.5, loss = .3; }; // kg, stiffness F = K c^p, exponent, how much the felt swallows
struct Contact {
    static constexpr int OS = 4, MAX = 128;
    int n = 0; bool on = false; float re[MAX], im[MAX], c[MAX], s[MAX], in[MAX], pos[MAX]; // velocity, omega * displacement
    float x = 0, v = 0, dt = 0, K = 0, p = 2.5f, loss = 0, mass = 1; bool met = false; int left = 0;
    // f: Hz, shape: the mode at the contact point, m: its modal mass
    void clear(double fs) { n = 0; on = false; dt = (float)(1 / (fs * OS)); }
    void mode(double f, double shape, double m) { if (n >= MAX || f * dt > .2) return; const double w = 2 * PI * f; c[n] = (float)std::cos(w * dt); s[n] = (float)std::sin(w * dt); in[n] = (float)(shape * dt / m); pos[n] = (float)(shape / w); n++; }
    void start(const Striker &h, float speed) { while (n & 3) { c[n] = 1; s[n] = in[n] = pos[n] = 0; n++; } for (int i = 0; i < n; i++) re[i] = im[i] = 0; x = 0; v = speed; K = (float)h.K; p = (float)h.p; loss = (float)h.loss; mass = (float)h.mass; met = false; on = true; left = (int)(.03 / dt); }
    // the force of the next N samples (mean over the oversampled steps)
    void run(float *F, int N) { for (int j = 0; j < N; j++) { float sumF = 0; if (on) for (int o = 0; o < OS; o++) {
                F4 y(0.f), u(0.f); for (int i = 0; i < n; i += 4) { y = y + F4::load(im + i) * F4::load(pos + i); } const float ys = sum(y), d = x - ys; float f = 0;
                if (d > 0) { met = true; const float dd = (d - last) / dt; f = K * std::pow(d, p) * std::max(0.f, 1 + loss * dd); f = std::min(f, .3f * mass * 8 / dt); } else if (met) { on = false; break; }
                last = d; v -= f / mass * dt; x += v * dt; sumF += f; const F4 ff(f);
                for (int i = 0; i < n; i += 4) { const F4 a = F4::load(re + i) + ff * F4::load(in + i), b = F4::load(im + i), C = F4::load(c + i), S = F4::load(s + i); (a * C - b * S).store(re + i); (a * S + b * C).store(im + i); }
                if (--left <= 0) { on = false; break; } }
            F[j] = sumF / OS; } if (!on) last = 0; }
private: float last = 0;
};
}
