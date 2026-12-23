/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (instrument core) */
// Strings that share a bridge. One, two or three nearly equal strings pull at the same piece of wood: together they lose their energy fast,
// against each other slowly. That is the piano's two-stage decay and its slow inner movement; nothing of it is painted on.
#pragma once
#include "Math.h"
namespace core {
struct Unison { int n = 1; cplx rate[3], gain[3]; }; // rate: -loss + i*shift (rad/s) against the string's own frequency; gain: struck and heard together
// shift: detuning rad/s, own: loss 1/s of a string alone, bridge: what the bridge takes (real) and how it bends the pitch (imag), hit: how hard each string is struck
inline Unison couple(int n, const double *shift, double own, cplx bridge, const double *hit) {
    Unison u; u.n = n; cplx d[3]; for (int i = 0; i < n; i++) d[i] = cplx(-own, shift[i] + 1e-4 * i); // 1e-4: never two equal strings
    if (n == 1) { u.rate[0] = d[0] - bridge; u.gain[0] = hit[0]; return u; }
    cplx r[3] = { d[0] - bridge * (double)n * cplx(.9, .1), d[1] + cplx(.013, .21) * std::abs(bridge), n > 2 ? d[2] + cplx(-.11, -.17) * std::abs(bridge) : cplx(0) };
    auto poly = [&](cplx x) { cplx all = 1, part = 0; for (int i = 0; i < n; i++) all *= x - d[i]; for (int i = 0; i < n; i++) { cplx q = 1; for (int k = 0; k < n; k++) if (k != i) q *= x - d[k]; part += q; } return all + bridge * part; }; // det(x - D + bridge*11^T)
    for (int it = 0; it < 60; it++) for (int i = 0; i < n; i++) { cplx q = 1; for (int k = 0; k < n; k++) if (k != i) q *= r[i] - r[k]; if (std::abs(q) > 1e-30) r[i] -= poly(r[i]) / q; }
    for (int i = 0; i < n; i++) { cplx a = 0, b = 0, nn = 0; for (int k = 0; k < n; k++) { cplx e = r[i] - d[k]; if (std::abs(e) < 1e-12) e = 1e-12; const cplx v = 1. / e; a += v * hit[k]; b += v; nn += v * v; } u.rate[i] = r[i]; u.gain[i] = a * b / nn; }
    return u; }
// a stiff string's partial
inline double partial(double f0, double B, int k) { return f0 * k * std::sqrt((1 + B * k * k) / (1 + B)); }
}
