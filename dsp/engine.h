/* SPDX-License-Identifier: MPL-2.0
 * PUSTEKUCHEN - the players: breath, tongue, fingers, vibrato, ensemble, room. */
#pragma once
#include "room.h"
#include "tones.h"
namespace pk
{
#include "tuning.inc"
/* where a player sits, -1 left .. 1 right: the same key always in the same place, its neighbours beside it */
struct Seat { float centre = 0, perOctave = .45f, key = 57, most = .65f; float at(float k) const { return clampf(centre + clampf((k - key) / 12 * perOctave, -most, most), -.85f, .85f); } };
constexpr int NV = 10, CR = 32;   /* control step, at the tube's rate (2x) */
struct Settings {
    int inst = BASS;
    float air = .5f, vib = .5f, vibHz = 4.7f, tongue = .5f, keys = .4f, warm = .4f, life = .5f, spread = .5f;
    float room = .28f, size = .42f, volume = .8f, dyn = -1;   /* dyn < 0: velocity */
    float sag = 0, cleanUp = 0;
    int players = 1; bool mono = false, seated = false; Seat seat;      /* seated: fixed places (ENSEMBLE); else each note takes the next one (DEEP CHOIR: its sound never changes) */
};
struct Player {
    Wind w; Rng r;
    bool on = false, gate = false; int key = 60, inst = 0; float vel = .8f, breath = 0, env = 0, t = 0, tRel = 0, vph = 0, slow = 0, slowTo = 0, fast = 0, drift = 0, pan = 0, late = 0, det = 0, hz = 0, leg = 0, lvl = 0, lvlS = 0, tone1 = 0, tone2 = 0, wa = .3f;
    int tick = 0, ch = 1; uint32_t age = 0;
    float heavy = 0, held = 0, owe = 0, rise = 0, under = 0, cut = -1, low = 0; bool hold = false, leave = false;      /* SAG and CLEAN UP, as in alive.h; hold: it has not begun yet */
};
struct Engine {
    Settings s; Player v[NV]; Reverb rev; float sr = 48000; uint32_t clock = 0; float expr = 1, hush = 1; float blown[17], bend[17]{}, bendAll = 0; const float *tuned = nullptr; /* the scale of the session (MTS-ESP), semitones for each key; breath and bend of each finger (MPE channels 2-16) */ int still = 0; bool clean = false;
    int c = 0; float dL[96]{}, dR[96]{}, h[47]; int dw = 0; Guard guard; int lowest = 999; Rng dice; float turn = .37f, since = 9;      /* seconds after the last key, to know a chord from a line */
    float next() { turn += .618034f + .08f * dice.bi(); turn -= std::floor(turn); return turn; } float roll() { return .5f + .5f * dice.bi(); }
    void prepare(float rate) {
        for (float &x : blown) x = 1;
        sr = rate; for (int i = 0; i < NV; ++i) { v[i].w.init(sr * 2); v[i].r.s = 0x51ed27u * (uint32_t)(i + 1); v[i].w.rng.s = 0x9e3779u * (uint32_t)(i + 3); }
        guard.prepare(sr, .68f); rev.init(sr); float sum = 0;
        for (int k = 0; k < 47; ++k) { float t = k - 23.f, q = t == 0 ? 1 : std::sin(PI * .5f * t) / (PI * .5f * t); h[k] = q * (.42f + .5f * std::cos(PI * t / 23.f) + .08f * std::cos(TAU * t / 23.f)); sum += h[k]; }
        for (float &x : h) x /= sum;
    }
    float tune(int in, float key, float d) const {
        key = clampf(key - 24, 0, 71.999f); d = clampf(d, 0, 1) * 2.9999f; int k = (int)key, b = (int)d; float f = key - k, g = d - b;
        const float *a = TUNE[in][k], *e = TUNE[in][k + 1];
        return (a[b] + g * (a[b + 1] - a[b])) * (1 - f) + (e[b] + g * (e[b + 1] - e[b])) * f; }
    float loud(int in, float key) const { key = clampf(key - 24, 0, 71.999f); int k = (int)key; float f = key - k; float a = LOUD[in][k], b = LOUD[in][k + 1]; return a + f * (b - a); }
    void noteOn(int key, float vel, int inst = -1, int ch = 1) {
        const bool together = since < .02f; since = 0; if (inst < 0) inst = s.inst; ++clock;
        if (s.mono) for (auto &p : v) if (p.on && p.gate && p.inst == inst) {   /* bound: the breath goes on, the fingers move */
            p.key = key; p.leg = 1; p.w.key(.8f * s.keys); p.vel = .6f * p.vel + .4f * vel; return; }
        for (int n = 0; n < std::max(1, s.players); ++n) {
            Player *p = nullptr; for (auto &q : v) if (!q.on) { p = &q; break; }
            if (!p) { p = &v[0]; for (auto &q : v) if ((q.gate ? 1e9f : 0) + (float)q.age < (p->gate ? 1e9f : 0) + (float)p->age) p = &q; }
            float pan = (float)((clock * 5 + n * 3) % 7) / 6 * 2 - 1;
            p->w.clear(); p->ch = ch; p->on = p->gate = true; p->key = key; p->inst = inst; p->vel = vel; p->t = 0; p->tRel = 0; p->env = 0; p->leg = 0; p->age = clock; p->tick = 0;
            p->pan = s.seated ? s.seat.at((float)key) : pan * s.spread * .8f; p->late = n ? .012f + .03f * std::fabs(p->r.bi()) : 0; p->det = s.players > 1 ? p->r.bi() * 5 : 0; p->vph = p->r.bi() * .5f + .5f; p->tone1 = p->tone2 = 0;
            p->w.t = TONES[inst]; p->w.key(1.6f * s.keys); p->heavy = s.sag; p->held = p->owe = p->rise = p->under = p->low = 0; p->cut = -1; p->hold = p->leave = false;
            if (s.sag > 0) { const float h = s.sag, weak = 1.25f - .5f * vel; const float later = h * (.002f + .030f * next()) * weak; p->late += together ? later : 0.f;      /* the first key is on the beat */ p->rise = h * (.04f + .16f * roll()) * weak; p->under = h * (4 + 14 * roll()) * (roll() < .15f ? -.5f : 1.f); p->hold = true; }
            else step(*p, true);
        } }
    void noteOff(int key, int inst = -1) { for (auto &p : v) if (p.on && p.gate && p.key == key && (inst < 0 || p.inst == inst)) { const float need = p.heavy > 0 ? .6f * p.rise + .05f : 0.f; if (p.leave) continue; if (p.hold || p.t < need) { p.leave = true; p.owe = std::max(p.hold ? p.held : 0.f, need - p.t); } else { p.gate = false; p.tRel = 0; } } }
    void step(Player &p, bool first) {
        const float dt = CR / (sr * 2); const bool reed = p.w.t.reed; const float key = clampf((float)p.key + (tuned ? tuned[p.key & 127] : 0.f) + bendAll + (p.ch > 1 ? bend[p.ch] : 0.f), 24, 96); float f = mtof(key);
        if (p.hold && !p.gate) { p.on = false; return; } if (p.late > 0) { p.late -= dt; p.held += dt; if (p.late > 0) return; } p.hold = false; if (p.leave && (p.owe -= dt) <= 0) { p.leave = p.gate = false; p.tRel = 0; }
        p.t += dt;
        /* breath: low notes need longer to speak; a soft start swells, a tongued one bursts */
        float slowKey = clampf(std::pow(220.f / f, .45f), .5f, 2.2f), att = (.075f - .055f * p.vel) * slowKey + .006f + .12f * p.rise;
        if (p.gate) p.env += (1 - p.env) * (1 - std::exp(-dt / att)); else { p.tRel += dt; p.env -= p.env * (1 - std::exp(-dt / (.035f * slowKey + .02f))); }
        /* a person is blowing: a slow wander, a fine tremble, nothing repeats */
        if (p.r.bi() > 1 - 2 * dt * 2.2f) p.slowTo = p.r.bi();
        p.slow += (p.slowTo - p.slow) * (1 - std::exp(-dt / .22f)); p.fast += p.r.bi() * .16f - p.fast * .06f;
        p.drift += p.r.bi() * .03f - p.drift * .002f;
        float vin = clampf((p.t - .35f) / .8f, 0, 1); vin *= vin;
        p.vph += dt * s.vibHz * (1 + .07f * p.slow + (p.age % 5) * .012f); p.vph -= std::floor(p.vph);
        float vb = std::sin(TAU * p.vph) * s.vib * vin * (1 + .3f * p.slow);
        p.leg *= std::exp(-dt / .022f);
        float d = clampf((s.dyn >= 0 ? s.dyn : p.vel) * (p.ch > 1 ? blown[p.ch] : expr), 0, 1); if (p.heavy > 0) { const float x = clampf(p.t / (2.2f * p.rise + .02f), 0, 1); d *= 1 - .42f * p.heavy * (1 - x * x * (3 - 2 * x)); }
        float dd = clampf(d * .92f + .11f * vb + s.life * (.045f * p.slow + .012f * p.fast) + .10f * s.tongue * p.vel * std::exp(-p.t / (.03f * slowKey)), 0, 1);
        float full = press(p.inst, dd), br = full * p.env * (1 - .22f * p.leg);
        /* pitch: right in the middle, with a player's few cents around it */
        float cents = p.det + s.life * (2.2f * p.slow + .8f * clampf(p.drift, -2, 2)) + (reed ? 7 : 9) * vb - 14 * std::exp(-p.t / (.028f * slowKey)) * (1 - .5f * p.vel) - (p.under != 0 ? p.under * std::exp(-p.t / (.8f * p.rise + .02f)) : 0.f);
        float hz = f * std::exp2(cents / 1200);
        p.w.control(hz, std::max(br, .001f), 0, tune(p.inst, key, dd), first);
        if (first) { p.w.P = 0; p.lvlS = 0; }
        /* the first push: the player drives the big tubes harder until they speak */
        if (!reed) { float kick = std::exp(-p.t / (.10f * slowKey + .8f * p.rise)); p.w.g[K_DRIVE] *= 1 + (.5f + .75f * slowKey) * kick; p.w.g[K_REFL] += (.985f - p.w.g[K_REFL]) * .8f * kick; }
        else p.w.g[K_REFL] += (.995f - p.w.g[K_REFL]) * std::exp(-p.t / .1f);
        p.w.g[K_AIR] *= .25f + 1.5f * s.air; p.w.g[K_TURB] *= .4f + 1.2f * s.air;
        /* played softly the tone turns round and dark, not just quieter */
        { float hz1 = std::max(1.6f * f, (9500 - 6000 * s.warm) * (.16f + .84f * d * d)); if (reed) hz1 = std::max(hz1, 2600.f); p.wa += (Wind::a1p(hz1, sr * 2) - p.wa) * (first ? 1 : .1f); }
        p.lvl = .17f / std::max(.02f, loud(p.inst, key)) * (.22f + .78f * d) * (1 + .10f * vb) * (p.gate ? 1 : 1) * hush;
        if (!p.gate && p.tRel > .5f + 60 / f) { p.on = false; }
    }
    void render(float *L, float *R, int n) {
        since = std::min(9.f, since + n / sr); bool any = false; for (auto &p : v) any |= p.on; if (any) still = 0; else if (still > (int)(sr * .4f)) { if (!clean) { rev.clear(); guard.clear(); clean = true; } std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); return; }
        clean = false;
        for (auto &p : v) if (p.on) { const float x = clampf((62 - (float)p.key) / 12, 0, 1), to = s.cleanUp > 0 && p.key > lowest ? s.cleanUp * (1 - std::pow(10.f, -.05f * 6.5f * x * x * (3 - 2 * x))) : 0.f; p.cut = p.cut < 0 ? to : p.cut + (to - p.cut) * std::min(1.f, (float)n / (.08f * sr)); }
        const float ground = Wind::a1p(420, sr * 2); rev.set(sr, s.size, .3f, .5f, .32f);
        for (int i = 0; i < n; ++i) {
            for (int o = 0; o < 2; ++o) {
                float l = 0, r = 0;
                for (auto &p : v) if (p.on) {
                    if (++p.tick >= CR) { p.tick = 0; step(p, p.hold); if (!p.on) continue; }
                    if (p.late > 0 || p.hold) continue;
                    p.lvlS += (p.lvl - p.lvlS) * .002f; float x = p.w.tick() * p.lvlS;
                    p.tone1 += p.wa * (x - p.tone1); x = p.tone1; p.low += ground * (x - p.low); x -= p.cut * p.low;      /* (CLEAN UP) */
                    if (!std::isfinite(x)) { p.w.clear(); x = 0; }
                    l += x * std::sqrt(.5f * (1 - p.pan)); r += x * std::sqrt(.5f * (1 + p.pan)); }
                dL[dw] = dL[dw + 47] = l; dR[dw] = dR[dw + 47] = r; if (++dw == 47) dw = 0; }
            float a = 0, b = 0; for (int k = 0; k < 47; ++k) { a += dL[dw + k] * h[k]; b += dR[dw + k] * h[k]; }
            float wl, wr; rev.run(a, b, wl, wr, 1); float m = s.room;
            a = (a * std::cos(m * PI / 2) + wl * std::sin(m * PI / 2)) * s.volume; b = (b * std::cos(m * PI / 2) + wr * std::sin(m * PI / 2)) * s.volume;
            guard.run(a, b); L[i] = a; R[i] = b; if (std::fabs(L[i]) + std::fabs(R[i]) > 2e-6f) still = 0; else ++still; } }
};
}
