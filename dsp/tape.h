/* SPDX-License-Identifier: MPL-2.0
 * PUSTEKUCHEN - the tape machine at the end: a warm, slightly dark recording on tape. The treble is written louder than it is read back, so it is the
 * first to bend; the head lifts the low end a little; the motor is never quite steady. No hiss, no crackle. At zero the sound passes untouched (only LAG later). */
#pragma once
#include "room.h"
namespace pk {
struct Tape {
    static constexpr int LAG = 96; float ease = 1;      /* how hot it is recorded: 1 for one player. Chords go on tape more quietly, else their notes grind against each other */
    float amt = 0, to = 0, sr = 48000, b[2][512]{}; int w = 0; double wow = 0, flut = 0; float slow = 0, slowTo = 0, move = 0; int step = 0; Rng r;
    struct Ch { float e = 0, d = 0, x1 = 0, l1 = 0, l2 = 0, z1 = 0, z2 = 0; } c[2]; float ke = 0, kl = 0, B0 = 1, B1 = 0, B2 = 0, A1 = 0, A2 = 0;
    void prepare(float x) { const float was = ease; *this = Tape(); ease = was; sr = x; ke = 1 - std::exp(-TAU * 2600 / sr); set(0); amt = to; tune(); }
    void set(float a) { to = clampf(a, 0, 1); }
    void tune() {      /* the reading head: a small, wide bump at 90 Hz and a soft top */
        kl = 1 - std::exp(-TAU * std::min(.45f * sr, 21000 * std::exp(-1.35f * std::sqrt(amt))) / sr);
        const float A = std::exp(2.6f * amt * .057564627f), q = TAU * 90 / sr, al = std::sin(q) / 1.3f, n = 1 / (1 + al / A); B0 = (1 + al * A) * n; B1 = A1 = -2 * std::cos(q) * n; B2 = (1 - al * A) * n; A2 = (1 - al / A) * n; }
    static float logcosh(float x) { x = std::fabs(x); return x + std::log1p(std::exp(-2 * x)) - .69314718f; }
    void run(float &L, float &R) {
        if (--step < 0) { step = 31; const float dt = 32 / sr; if (std::fabs(to - amt) > 1e-5f) { amt += (to - amt) * .02f; if (to == 0 && amt < 1e-4f) amt = 0; tune(); }
            wow += dt * .63; flut += dt * 7.3; wow -= std::floor(wow); flut -= std::floor(flut); if (r.bi() > 1 - 2 * dt * 1.4f) slowTo = r.bi(); slow += (slowTo - slow) * dt * 2.2f;
            move = amt * sr * (1.9e-4f * (std::sin(TAU * (float)wow) + .9f * slow) + 2.2e-6f * std::sin(TAU * (float)flut)); }
        b[0][w] = L; b[1][w] = R; drift += (move - drift) * .002f; float *o[2] = {&L, &R};
        for (int k = 0; k < 2; ++k) {
            float x; if (amt == 0) x = b[k][(w - LAG) & 511]; else { const float d = LAG + drift; const int i = (int)d; const float f = d - (float)i; auto at = [&](int n) { return b[k][(w - n) & 511]; }; const float a = at(i - 1), m = at(i), n = at(i + 1), z = at(i + 2); x = m + .5f * f * (n - a + f * (2 * a - 5 * m + 4 * n - z + f * (3 * (m - n) + z - a))); }
            auto &q = c[k]; if (amt > 0) {
                const float g = (1 + 3.2f * amt) * ease, lift = 1.1f * amt; q.e += ke * (x - q.e); const float bias = .05f * amt, y = (x + lift * (x - q.e)) * g;      /* written: treble louder, a trace of bias */
                const float dx = y - q.x1; float s = std::fabs(dx) > 1e-3f ? (logcosh(y + bias) - logcosh(q.x1 + bias)) / dx : std::tanh(.5f * (y + q.x1) + bias); q.x1 = y; s = (s - std::tanh(bias)) / g;      /* (the mean of the curve between two samples: no aliasing) */
                /* read: the exact reverse of the lift. s = u + lift (u - low), low += ke (u - low)  ->  u */
                const float keep = lift * (1 - ke), u = (s + keep * q.d) / (1 + keep); q.d += ke * (u - q.d);
                const float h = B0 * u + q.z1; q.z1 = B1 * u - A1 * h + q.z2; q.z2 = B2 * u - A2 * h; q.l1 += kl * (h - q.l1); q.l2 += kl * (q.l1 - q.l2); x = q.l2 + .25f * (q.l1 - q.l2) ; }
            *o[k] = x; }
        w = (w + 1) & 511; }
    float drift = 0;
};
}
