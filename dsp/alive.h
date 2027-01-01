/* SPDX-License-Identifier: MPL-2.0
 * PUSTEKUCHEN - the solo players. No samples: every overtone is an oscillator with a life of its own, its level follows
 * what was measured on real instruments (key, how hard it is blown), and the air goes through the same tube.
 * What makes it a person: overtones wander independently, the colour moves 2-3 times as far as the loudness, the breath
 * comes before the tone, bound notes pass through a moment that is neither, no two vibrato waves are alike. */
#pragma once
#include "room.h"
#include "engine.h"
namespace pk
{
namespace alive
{
#include "measured.inc"
#include "tube.inc"
enum { A_FLUTE, A_ALTO, A_BASS, A_CALTO, A_CONTRA, A_OBOE, A_COR, A_BASSOON, NA };
static const char *const NAME[NA] = {"FLUTE", "ALTO FLUTE", "BASS FLUTE", "CONTRA-ALTO FLUTE", "CONTRABASS FLUTE", "OBOE", "COR ANGLAIS", "BASSOON"};
constexpr int K = 48, CB = 64;
struct Sheet { float lv[K], ph[K], air[6]; };
inline void look(const Anchor *a, int n, float key, float dyn, Sheet &o) {
    auto at = [&](int i, int d, int k) { auto g = [&](int j) { j = std::max(0, std::min(n - 1, j)); return a[j].lv[d][k]; }; return .6f * g(i) + .2f * g(i - 1) + .2f * g(i + 1); };
    int i = 0; while (i < n - 2 && a[i + 1].key <= key) ++i;
    float f = clampf((key - a[i].key) / (float)(a[i + 1].key - a[i].key), 0, 1);
    for (int k = 0; k < K; ++k) {
        float s = at(i, 0, k) * (1 - f) + at(i + 1, 0, k) * f, l = at(i, 1, k) * (1 - f) + at(i + 1, 1, k) * f;
        o.lv[k] = s + (l - s) * dyn; o.ph[k] = f < .5f ? a[i].ph[k] : a[i + 1].ph[k]; }
    for (int b = 0; b < 6; ++b) { float s = a[i].air[0][b] * (1 - f) + a[i + 1].air[0][b] * f, l = a[i].air[1][b] * (1 - f) + a[i + 1].air[1][b] * f; o.air[b] = s + (l - s) * dyn; }
}
/* one instrument's colour. The deep ones have no recordings: their column is the same, longer */
/* 0 = the bottom note (all keys closed, lips wide open, slow air), 1 = the top (small lips, fast air) */
inline float height(int in, float key) { static const float LO[NA] = {60, 55, 48, 43, 36, 58, 52, 34}, HI[NA] = {96, 91, 84, 77, 72, 91, 81, 70}; return clampf((key - LO[in]) / (HI[in] - LO[in]), 0, 1); }
inline void sheet(int in, float key, float dyn, Sheet &o) {
    Sheet b;
    auto mix = [&](float w) { for (int k = 0; k < K; ++k) o.lv[k] += (b.lv[k] - o.lv[k]) * w; for (int k = 0; k < 6; ++k) o.air[k] += (b.air[k] - o.air[k]) * w; };
    auto tube = [&](const Anchor *a, int n, float w) { float air[6]; std::memcpy(air, o.air, sizeof air); look(a, n, key, dyn, b); mix(w); std::memcpy(o.air, air, sizeof air); };
    auto tilt = [&](float db) { for (int k = 0; k < K; ++k) o.lv[k] += db * std::log2(1.f + k); };
    switch (in) {
    case A_FLUTE: look(FLT, NFLT, key, dyn, o); break;
    case A_ALTO: look(FLT, NFLT, key + 5, dyn, o); tilt(-.5f); break;
    case A_BASS: { look(FLT, NFLT, std::max(60.f, key + 11), dyn * .92f, o); o.lv[1] += 2; o.lv[2] += 1.5f; tube(TBA, NTBA, .4f); for (float &x : o.air) x += 3; o.air[5] -= 14; o.air[4] -= 6; break; }
    case A_CALTO: { look(FLT, NFLT, std::max(60.f, key + 17), .12f + dyn * .84f, o); o.lv[0] -= 1; o.lv[1] += 2.5f; o.lv[2] += 2; tube(TBA, NTBA, .42f); for (float &x : o.air) x += 3.5f; o.air[5] -= 16; o.air[4] -= 8; o.air[3] -= 1; break; }
    case A_CONTRA: { look(FLT, NFLT, std::max(60.f, key + 22), .25f + dyn * .75f, o); o.lv[0] -= 2; o.lv[1] += 3; o.lv[2] += 3; o.lv[3] += 2; tube(TCB, NTCB, .5f); for (float &x : o.air) x += 4; o.air[5] -= 18; o.air[4] -= 10; o.air[3] -= 3; o.air[0] += 5; break; }
    case A_OBOE: look(OBO, NOBO, key, dyn, o); break;
    case A_COR: look(OBO, NOBO, key + 7, dyn, o); look(BSN, NBSN, key, dyn, b); mix(.3f); tilt(-.6f); break;
    default: look(BSN, NBSN, key, dyn, o); }
    float s = 1e-9f; for (int k = 0; k < K; ++k) s += std::pow(10.f, o.lv[k] / 10); s = 10 * std::log10(s); for (int k = 0; k < K; ++k) o.lv[k] -= s;
}
struct Band { float g = 0, k = 1, z1 = 0, z2 = 0; void set(float hz, float sr) { g = std::tan(PI * std::min(hz, sr * .4f) / sr); k = 1.0f; } float run(float x) { float hp = (x - (g + k) * z1 - z2) / (1 + g * (g + k)), bp = g * hp + z1; z1 = g * hp + bp; float lp = g * bp + z2; z2 = g * bp + lp; return bp; } };
struct Solo {
    bool on = false, gate = false; int in = 0, key = 60; float vel = .7f, f = 262, fFrom = 262, glide = 1, glideT = .02f, t = 0, tRel = 0, tNote = 0, env = 0, pan = 0; uint32_t age = 0;
    double ph = 0; float a[K]{}, da[K]{}, c0[K]{}, s0[K]{}, w1[K]{}, w2[K]{}, slope[K]{}, pk[K]{}, lag[K]{}; Sheet from, to; float x = 1, xT = .02f;
    float vph = 0, vRate = 1, vDep = 1, slow = 0, slowTo = 0, mid = 0, jit = 0, jit2 = 0, ag[6]{}, inc = 0, press = 0, dip = 0, chiff = 0, thump = 0, thz = 0, thv = 0, curDyn = .7f; float pulse = .1f, aw[6]{}, af[6]{}, gust = 0, gustTo = 0, pre = 0, tongue = 0, lungs = 1, leapUp = 0, inh = 0, inhT = -1, hand = -1, veil = 0, leapN = 0; bool sliding = false; int att = 0, ch = 1; int tick = 0; Band bd[6]; Delay tube;
    /* SAG, the breath that has to build up first, every note its own: how late, how long, which curve, how far below; owe: a key let go before it spoke still gets its length. cut: CLEAN UP, dB */
    float tune0 = 0; /* the scale's offset this note began with */ float heavy = 0, wait = 0, held = 0, owe = 0, rise = 0, curve = 0, under = 0, cut = -1; bool leave = false;
    float tl = 0, breathIn = 0, bz = 0; Rng r;
};
struct Hall {   /* where the player stands: a dozen reflections, each a little duller. They comb the moving tone, as a room does */
    Delay d; float z[2]{}; int n[2][9]; float g[2][9]; float sr = 48000;
    void init(float s) { sr = s; d.init((int)(s * .12f)); static const float ms[2][9] = {{6.1f, 11.3f, 14.9f, 21.7f, 27.1f, 34.3f, 41.9f, 53.3f, 67.7f}, {7.9f, 9.7f, 17.3f, 19.9f, 29.3f, 37.1f, 46.1f, 57.7f, 71.3f}}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) { n[c][i] = (int)(ms[c][i] * .001f * s); g[c][i] = .42f * std::exp(-ms[c][i] / 38.f) * ((i * 5 + c * 3) % 7 < 3 ? -1.f : 1.f); } }
    void run(float x, float &l, float &r) { d.push(x); float o[2]{}; for (int c = 0; c < 2; ++c) for (int i = 0; i < 9; ++i) o[c] += g[c][i] * d.tap(n[c][i]); for (int c = 0; c < 2; ++c) z[c] += .35f * (o[c] - z[c]); l = z[0]; r = z[1]; }
};
struct Knobs { int inst = A_BASS; float air = .5f, vib = .5f, vibHz = 4.9f, life = .5f, room = .3f, size = .45f, volume = .8f, legato = .5f, slide = 0, warm = .5f, inhale = .4f, near_ = .5f, sag = 0, cleanUp = 0; bool mono = true; Seat seat; };
/* CLEAN UP: how much of its ground a note leaves to the lowest one that sounds */
inline float room(float key) { const float x = clampf((62 - key) / 12, 0, 1); return 6.5f * x * x * (3 - 2 * x); }
/* SLIDE: how a wind player slides, not how a synth does. 0..1 along the way -> how far the pitch is.
 * First the lip leans on the old note, then the fingers roll off the holes; every semitone on the way catches a little,
 * and the new note is found from just below, not hit. */
inline float slidePath(float x, float leap) {
    x = clampf(x, 0, 1); float y = std::pow(x, 1.25f); y = y * y * (3 - 2 * y); const float n = std::max(1.f, std::fabs(leap));
    return y - (n > 1.5f ? .55f : .15f) * std::sin(TAU * y * n) / (TAU * n); }
struct Players {
    static constexpr int N = 10; Solo v[N]; Knobs s; Hall hall[3]; Reverb rev; float sr = 48000, expr = 1; uint32_t clock = 0; float press[17]{}, bend[17]{}, push = 0, bendAll = 0; bool mpe = true; int still = 0; bool clean = false; int lowest = 999; Rng dice; float turn = 0, since = 9;      /* since: seconds after the last key, to know a chord from a line */
    Guard guard; const float *tuned = nullptr; float tn(int key) const { return tuned ? tuned[key & 127] : 0.f; }   /* the scale of the session (MTS-ESP): semitones for each key */
    /* no two notes of a chord get the same place in time: steps of the golden section, a little shaken */
    float next() { turn += .618034f + .08f * dice.bi(); turn -= std::floor(turn); return turn; } float roll() { return .5f + .5f * dice.bi(); }
    static float full(const Solo &p) { return p.heavy > 0 ? 1 - .42f * p.heavy * (1 - smooth(p.t / (2.2f * p.rise + .02f))) : 1.f; }
    void prepare(float x) { sr = x; for (int i = 0; i < N; ++i) { v[i].r.s = 0x1f3du * (uint32_t)(i * 31 + 7); v[i].tube.init((int)(x / 14)); static const float hz[6] = {250, 500, 1000, 2000, 4000, 7600}; for (int b = 0; b < 6; ++b) v[i].bd[b].set(hz[b], x); } for (auto &h : hall) h.init(x); rev.init(x); guard.prepare(x, .7f); }
    void colour(Solo &p, bool bound) {
        if (bound) { float m = smooth(p.x); for (int k = 0; k < K; ++k) p.from.lv[k] = p.from.lv[k] + (p.to.lv[k] - p.from.lv[k]) * m; for (int b = 0; b < 6; ++b) p.from.air[b] += (p.to.air[b] - p.from.air[b]) * m; }
        sheet(p.in, (float)p.key + p.tune0, p.curDyn, p.to);
        Rng q; q.s = 7919u * (uint32_t)(p.key * 8 + p.in + 1); for (int i = 0; i < 6; ++i) q.bi();
        for (int k = 0; k < K; ++k) { p.pk[k] = q.bi() * std::min(2.2f, .35f * k); if (!bound) { { float h = height(p.in, (float)p.key + p.tune0), lowS = std::min(5.2f, 1 + 1.35f * k), hiS = std::min(3.f, 1.6f + .3f * k); p.slope[k] = k == 0 ? 1 : (p.in < A_OBOE ? lowS + (hiS - lowS) * clampf(h * 2.6f, 0, 1) : std::min(3.2f, 1.1f + .28f * k)) + p.r.bi() * .9f; } p.lag[k] = p.r.bi() * .09f; } }
    }
    /* how hard it is blown right now: the key's velocity, the breath (expr), and pressure on the key on top */
    /* BREATH (common/SwtdBreath.h), what one chosen controller says. blown 0..1: it alone is how hard (the key's velocity no longer counts), hush: near zero it fades into silence; touchOnly: pressure on the key alone */
    float blown = -1, hush = 1; bool touchOnly = false;
    float blow(int ch, float vel) const { if (blown >= 0) return blown; if (touchOnly) return .22f + .78f * clampf(std::max(push, mpe && ch > 1 ? press[ch] : 0.f), 0, 1); float v = clampf(vel * expr, 0, 1), q = std::max(push, mpe && ch > 1 ? press[ch] : 0.f); return v + (1.02f - v) * q * .85f > 1 ? 1.f : v + (1.02f - v) * q * .85f; }
    float bent(int ch) const { return bendAll + (mpe && ch > 1 ? bend[ch] : 0.f); }
    void allOff() { for (auto &p : v) p.gate = false; }
    static float way(const Solo &p) { return p.sliding ? slidePath(p.glide, p.leapN) : smooth(p.glide); }
    /* like leaning into the next key on an MPE keyboard: the pressure hurries or holds back the slide (0..1), it never stops on the way */
    void lean(int in, float x) { for (auto &p : v) if (p.on && p.gate && p.in == in && p.sliding) p.hand = clampf(x, 0, 1); }
    static float smooth(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }
    void noteOn(int key, float vel, int in = -1, int ch = 1) {
        const bool together = !s.mono && since < .02f; since = 0; if (in < 0) in = s.inst; ++clock; const float hz = mtof((float)key + tn(key));
        float most = 9; if (s.mono) for (auto &p : v) if (p.on && p.wait > 0) { most = p.wait; p.on = false; }      /* not spoken yet: it simply begins on the new key */
        if (s.mono) for (auto &p : v) if (p.on && p.in == in && (p.gate || p.tRel < .03f) && p.inhT < 0) {
            p.leave = false;
            float now = p.fFrom * std::pow(p.f / p.fFrom, way(p)) * std::exp2((tn(p.key) - p.tune0) / 12); p.tune0 = tn(key); int leap = std::abs(key - p.key);
            const float held = p.tNote; p.gate = true; p.ch = ch; p.key = key; p.vel += (vel - p.vel) * .8f; p.curDyn = blow(ch, p.vel); colour(p, true); p.fFrom = now; p.f = hz; p.glide = 0; p.x = 0; p.tNote = 0;
            float low = clampf(std::pow(262.f / hz, .4f), .7f, 2.4f); p.glideT = (.010f + .0011f * leap) * low * (.6f + .8f * s.legato); p.xT = (.030f + .0025f * leap) * low * (.6f + .8f * s.legato); p.dip = std::min(1.f, .35f + .06f * leap) * (.75f + .35f * p.r.bi()); p.thump = .5f; p.leapUp = clampf((float)(hz > now ? leap : -leap) / 7.f, -1.6f, 1.6f); p.gustTo = p.r.bi(); p.leapN = 12 * std::log2(hz / now); p.sliding = s.slide > .01f; p.hand = -1;
            if (p.sliding) { float T = (.05f + .55f * s.slide * s.slide + .22f * s.slide) * (.75f + .045f * std::min(12, leap)) * (1.25f - .4f * p.vel) * (1 + .12f * p.r.bi()); if (in >= A_OBOE) T = std::min(.095f, T * .22f);   /* a reed cannot slide far: only the lip pulls */ p.glideT = T; p.xT = T; if (held < .34f) { T = std::min(T, .02f + held * .55f); p.glideT = p.xT = T; }   /* nobody slides in a fast run */ p.dip *= .3f; p.thump = .15f; p.leapUp *= .4f; }
            return; }
        Solo *p = nullptr; for (auto &q : v) if (!q.on) { p = &q; break; }
        if (!p) { p = &v[0]; for (auto &q : v) if ((q.gate ? 1e9f : 0) + (float)q.age < (p->gate ? 1e9f : 0) + (float)p->age) p = &q; }
        p->on = p->gate = true; p->ch = ch; p->hand = -1; p->sliding = false; p->veil = 0; p->in = in; p->key = key; p->tune0 = tn(key); p->vel = vel; p->curDyn = blow(ch, vel); p->f = p->fFrom = hz; p->glide = p->x = 1; p->t = p->tRel = p->tNote = 0; p->env = 0; p->age = clock; p->ph = 0; p->tick = 0; p->dip = 0; p->chiff = .75f + .35f * p->r.bi(); p->leapUp = 0; p->lungs = 1; p->inhT = -1; p->inh = 0; { float u = p->r.bi() * .5f + .5f; p->att = p->vel > .78f ? 0 : u < .45f ? 1 : u < .8f ? 0 : 2; } /* t, d, h: three ways to start a note */ p->pre = (p->att == 2 ? .028f : p->att == 1 ? .023f : .018f) * std::sqrt(clampf(262.f / hz, .5f, 4.f)) * (in >= A_OBOE ? .4f : 1); p->heavy = s.sag; p->wait = p->held = p->owe = p->rise = p->curve = p->under = 0; p->cut = -1; p->leave = false;
        if (s.sag > 0) { const float h = s.sag, weak = 1.25f - .5f * vel, lip = in >= A_OBOE ? .65f : 1.f; /* on the beat: the first key speaks at once, only the others of a chord come one after the other. What is heavy about it follows in the swell (`full`), not in the start */ const float later = h * (.003f + .026f * next()) * weak; p->wait = together ? std::min(most, later) : 0.f; p->rise = h * (.03f + .13f * roll()) * weak * lip; p->curve = h * (.15f + .25f * roll()); p->under = h * (4 + 14 * roll()) * lip * (roll() < .15f ? -.5f : 1.f); p->pre *= 1 + .25f * h * roll(); p->chiff *= 1 + h * (.9f * roll() - .6f); p->curDyn *= full(*p); }
        p->thump = .6f; p->vph = .25f * p->r.bi() + .5f; p->pan = s.mono ? 0 : s.seat.at((float)key);
        std::fill(p->a, p->a + K, 0.f); std::fill(p->da, p->da + K, 0.f); std::fill(p->ag, p->ag + 6, 0.f); p->tube.clear(); p->tl = p->press = 0;
        colour(*p, false); p->from = p->to;
        for (int k = 0; k < K; ++k) { p->w1[k] = p->r.bi() * 1.5f; p->w2[k] = 0; float th = p->to.ph[k]; p->c0[k] = std::cos(th); p->s0[k] = std::sin(th); }
        step(*p); }
    void noteOff(int key, int in = -1) { for (auto &p : v) if (p.on && p.gate && p.key == key && (in < 0 || p.in == in)) { const float need = p.heavy > 0 ? p.pre + .6f * p.rise + .04f : 0.f;      /* however short the key: the note gets its moment */
        if (p.leave) continue; if (p.wait > 0 || p.t < need) { p.leave = true; p.owe = std::max(p.wait > 0 ? p.held : 0.f, need - p.t); } else { p.gate = false; p.tRel = 0; } } }
    void step(Solo &p) {
        const float dt = CB / sr; if (p.wait > 0) { p.wait -= dt; p.held += dt; if (!p.gate) p.on = false; if (p.wait > 0) return; } if (p.leave && (p.owe -= dt) <= 0) { p.leave = p.gate = false; p.tRel = 0; }
        const bool reed = p.in >= A_OBOE; p.t += dt; p.tNote += dt; if (!p.gate) p.tRel += dt; const bool speaks = p.t >= p.pre; const float H = height(p.in, (float)p.key + p.tune0);
        const float low = clampf(std::pow(262.f / p.f, .5f), .55f, 2.6f), life = .4f + 1.2f * s.life;
        /* the breath */
        float rise = (reed ? .034f : .055f) * low * (1.7f - 1.1f * p.vel) + .10f * p.rise; if (p.curve > 0) p.curve *= std::exp(-dt / (2.5f * p.rise + .02f));
        if (p.gate && !speaks) p.env *= .9f; else if (p.gate) p.env += (1 - p.env) * (1 - std::exp(-dt / rise)); else p.env -= p.env * (1 - std::exp(-dt / ((reed ? .028f : .045f) * std::sqrt(low))));
        if (p.r.bi() > 1 - 2 * dt * 1.8f) p.slowTo = p.r.bi(); p.slow += (p.slowTo - p.slow) * (1 - std::exp(-dt / .3f));
        p.mid += p.r.bi() * .22f - p.mid * dt * 24; p.jit += p.r.bi() * .20f - p.jit * dt * 30; p.jit2 += p.r.bi() * .05f - p.jit2 * dt * 2;
        /* vibrato: from the belly, comes in late, every wave its own depth and length */
        p.vph += dt * s.vibHz * p.vRate; if (p.vph >= 1) { p.vph -= 1; p.vRate = 1 + .09f * p.r.bi() * life; p.vDep = 1 + .30f * p.r.bi() * life; }
        float vin = smooth((p.tNote - .22f) / .7f) * smooth((p.t - .25f) / .8f), sv = s.vib * vin * p.vDep, vb = std::sin(TAU * p.vph) + .18f * std::sin(2 * TAU * p.vph + .7f);
        /* the colour glides from note to note */
        if (false) {} else { float push = p.sliding ? .8f + .45f * p.curDyn + .25f * p.gust * life * .5f : 1; if (p.sliding && p.hand >= 0) push *= .65f + .9f * p.hand; p.x = std::min(1.f, p.x + dt / p.xT * push); p.glide = std::min(1.f, p.glide + dt / p.glideT * push); }
        { float vt = p.sliding && p.glide < 1 ? std::sin(PI * clampf(p.glide, 0, 1)) : 0; vt = std::sqrt(vt) * clampf(.45f + .08f * std::fabs(p.leapN), 0, 1); p.veil += (vt - p.veil) * (1 - std::exp(-dt / .03f)); if (p.sliding && p.glide >= .999f && p.hand < 0 && p.veil < .01f) p.sliding = false; } p.dip *= std::exp(-dt / (.024f * low));
        float want = blow(p.ch, p.vel) * full(p); if (mpe && p.ch > 1 && p.sliding) p.hand = press[p.ch]; if (std::fabs(want - p.curDyn) > .015f) { p.curDyn += clampf(want - p.curDyn, -.04f, .04f); Sheet o; sheet(p.in, (float)p.key + p.tune0, p.curDyn, o); std::memcpy(p.to.lv, o.lv, sizeof o.lv); std::memcpy(p.to.air, o.air, sizeof o.air); }
        /* loudness of this moment in dB around the note */
        float body = (reed ? 1.35f : 1.7f) * sv * vb + life * (.55f * p.slow + .10f * p.mid) - 5.f * p.dip * (p.x < 1 ? 1 : .4f) - 1.2f * (1 - std::exp(-p.t / .5f)) * .5f;
        float base = -20 + 19 * p.curDyn + (hush < 1 ? 20 * std::log10(std::max(1e-5f, hush)) : 0.f), m = smooth(p.x), e = p.env; float nyq = std::min(15000.f, sr * .42f);
        const float hzNow = p.fFrom * std::pow(p.f / p.fFrom, way(p));
        for (int k = 0; k < K; ++k) {
            p.w1[k] += p.r.bi() * .19f - p.w1[k] * dt * 9; p.w2[k] += p.r.bi() * .42f - p.w2[k] * dt * 55;     /* two walks of its own */
            float wide = k == 0 ? .12f : std::min(1.f, .30f + .11f * k), vk = std::sin(TAU * (p.vph + p.lag[k]));
            float lv = p.from.lv[k] + (p.to.lv[k] - p.from.lv[k]) * m + p.pk[k] + base + body * p.slope[k] + (vk - vb) * .5f * sv * p.slope[k] * (k ? 1 : 0) + life * wide * (2.7f * p.w1[k] + 2.3f * p.w2[k]) - 1.6f * s.warm * std::log2(1.f + k) * .5f - p.veil * (reed ? .55f : 1.f) * ((k == 0 ? 1.f : 2.2f + 3.2f * std::log2((float)k + 1)) + 1.6f * p.w2[k]);
            /* the tone builds from the bottom: the more breath, the more overtones have joined */
            float ek = std::pow(std::max(e, 1e-5f), 1 + p.curve + (reed ? .10f : .16f) * k); if (!reed && k == 1) ek += .5f * std::exp(-std::max(0.f, p.t - p.pre) / (.03f * low)) * p.vel * e;
            float g = std::pow(10.f, lv / 20) * ek, hz = hzNow * (k + 1); if (p.cut > .01f && hz < 480) g *= std::pow(10.f, -p.cut * smooth((480 - hz) / 280) / 20); g *= clampf((nyq - hz) / 2500, 0, 1);
            p.da[k] = (g - p.a[k]) / CB; }
        /* pitch: in tune, alive */
        float cents = life * (2.2f * p.jit + 2.4f * p.slow + .8f * clampf(p.jit2, -2, 2)) + (reed ? 5.5f : 9.f) * sv * vb - (reed ? 14 : 22) * std::exp(-std::max(0.f, p.t - p.pre) / (.026f * low)) * (1.2f - .6f * p.vel) - (p.under != 0 ? p.under * std::exp(-std::max(0.f, p.t - p.pre) / (.8f * p.rise + .02f)) : 0.f) - 9 * p.dip * .5f + (p.gate ? 0 : -9 * (1 - e)) + p.veil * life * (5.f * p.jit + 6.f * p.w1[1]);
        p.inc = hzNow * std::exp2(cents / 1200 + (bent(p.ch) + tn(p.key) - p.tune0) / 12) / sr;
        /* THE AIR. It is there before the tone. Low notes: lips wide, slow broad air, much of it misses the edge. High notes:
           a small opening, thin fast air, brighter and less of it. It never stands still: gusts, a slow drift per colour,
           it swells with the vibrato and it runs out towards the end of a long breath */
        p.press += ((p.gate ? 1.f : 0.f) - p.press) * (1 - std::exp(-dt / (p.gate ? (p.att == 2 ? .030f : .010f) : .06f))); const float ts = std::max(0.f, p.t - p.pre); p.chiff *= std::exp(-dt / ((p.att == 0 ? .022f : p.att == 1 ? .035f : .060f) * std::sqrt(low)));
        p.lungs = std::max(0.f, p.lungs - dt * (.075f + .07f * p.curDyn) * (reed ? .45f : 1.f + .5f * (1 - H))); const float tired = clampf((.42f - p.lungs) / .42f, 0, 1);
        if (p.r.bi() > 1 - 2 * dt * 3.2f) p.gustTo = p.r.bi() * (p.r.bi() > .55f ? 1.7f : .8f); p.gust += (p.gustTo - p.gust) * (1 - std::exp(-dt / .085f)); p.leapUp *= std::exp(-dt / (.055f * std::sqrt(low)));
        for (int b = 0; b < 6; ++b) {
            p.aw[b] += p.r.bi() * .17f - p.aw[b] * dt * 7; p.af[b] += p.r.bi() * .40f - p.af[b] * dt * 60;
            const float col = (b - 2.f), wide = reed ? 0 : (1 - H) * (1 - H);
            float lv = p.from.air[b] + (p.to.air[b] - p.from.air[b]) * m + base + 18 * (s.air - .5f) + (reed ? (p.in == A_BASSOON ? -6 : (b >= 2 && b <= 4 ? -1.5f : -4)) : 0) + (b == 5 ? -3 * s.warm : 0);
            lv += reed ? 0 : 6.5f * wide - 2.f * col * wide + 1.6f * col * clampf(H - .45f, 0, 1) * 2 - 2.5f * clampf(1 - std::fabs(H - .45f) * 3, 0, 1);    /* the register */
            lv += 1.5f * std::min(3.f, std::max(-4.f, body)) + life * (1.5f * p.gust * (b > 0) + 1.7f * p.aw[b] + 2.2f * p.af[b]);                                          /* never still */
            lv += p.veil * (reed ? 5.f : 6.5f) * (b > 0 && b < 5 ? 1 : .4f) + tired * (2.5f + 1.2f * col) + p.leapUp * (p.leapUp > 0 ? 2.5f + 1.8f * col : 1.6f * col - 1.f) * (reed ? .3f : 1);                                         /* the last of the breath; a leap */
            static const float TC[3][6] = {{0, .2f, .7f, 1, 1, .5f}, {.2f, .6f, 1, .9f, .5f, .2f}, {.4f, .9f, 1, .6f, .3f, .1f}};
            float hit = (reed ? (p.in == A_BASSOON ? 6.f : 9.f) : 11.f) * p.chiff * TC[p.att][b] * (.45f + .7f * p.vel) + 4.5f * p.dip * (reed ? .4f : 1);
            float open = speaks ? .45f + .55f * std::max(e, p.chiff) : .30f + .25f * p.chiff; p.ag[b] += (std::pow(10.f, std::min(lv + hit, base - 9) / 20) * p.press * open - p.ag[b]) * .4f; }
        /* a long phrase is over: the player takes a breath */
        if (!p.gate && p.inhT < 0 && p.lungs < .72f && p.tRel > .07f && s.inhale > .01f) p.inhT = 0;
        if (p.inhT >= 0) { p.inhT += dt; const float T = .20f + .20f * (1 - p.lungs), u = p.inhT / T; float g = u < 1 ? std::sin(PI * std::pow(u, 1.35f)) : 0; g *= g; float w = .012f * s.inhale * (1.3f - p.lungs) * (1 + .25f * p.af[2]);
            const float IC[6] = {.1f, .5f, 1.f, 1.15f, .45f, .12f}; for (int b = 0; b < 6; ++b) p.ag[b] = std::max(p.ag[b] * .9f, 0.f); p.inh = g * w; for (int b = 0; b < 6; ++b) p.aw[b] = p.aw[b]; for (int b = 0; b < 6; ++b) p.ag[b] += (p.inh * IC[b] - p.ag[b]) * .5f; if (u >= 1.1f) { p.inhT = 99; } }
        p.pulse = clampf(.06f + .34f * p.curDyn * (1 - H), 0, .4f) * e;   /* only low, loud notes chop their air audibly */
        const bool drawing = p.inhT >= 0 && p.inhT < 50;
        if (!p.gate && !drawing && p.tRel > .15f && e < 1e-4f && p.press < 1e-3f) p.on = false;
        (void)ts;
    }
    float tick(Solo &p) {
        if (++p.tick >= CB) { p.tick = 0; step(p); if (!p.on) return 0; } if (p.wait > 0) return 0;
        p.ph += p.inc; if (p.ph >= 1) p.ph -= 1; float w = TAU * (float)p.ph, c1 = std::cos(w), s1 = std::sin(w), c = c1, sn = s1, o = 0;
        for (int k = 0; k < K; ++k) { p.a[k] += p.da[k]; o += p.a[k] * (c * p.c0[k] - sn * p.s0[k]); float cn = c * c1 - sn * s1; sn = sn * c1 + c * s1; c = cn; }
        /* turbulence: rides on the wave, rings in the tube (peaks near the overtones, never a flat hiss) */
        float n = p.r.bi(), q = 0; for (int b = 0; b < 6; ++b) q += p.bd[b].run(n) * p.ag[b] * (float)(b < 2 ? 3.2f - b : 1.6f - .2f * b) * 1.3f * AIRN[b];
        /* no hiss on top: the deep ones are dull tubes */
        { float w0 = p.in == A_CONTRA ? .35f : p.in == A_CALTO ? .38f : p.in == A_BASS ? .42f : .60f; p.bz += w0 * (q - p.bz); p.breathIn += w0 * (p.bz - p.breathIn); q = p.breathIn; }
        q *= 1 + p.pulse * c1; float back = p.tube.read(std::max(2.f, 1 / std::max(p.inc, 1e-5f) - 1)); p.tl += .45f * (back - p.tl); float in = q + .72f * p.tl; p.tube.push(in); q = .55f * q + .42f * in;
        /* pads closing */
        p.thump *= .9988f; p.thv += (p.thump * n * .02f * hush - p.thz * .0011f - p.thv * .02f); p.thz += p.thv; 
        return o * 1.414f + q + p.thz * .02f * p.vel; }
    float low1 = 0, low2 = 0;      /* the room behind them is wide in its shimmer, its deep part stays in the middle */
    static constexpr float SIDE = .25f;      /* the near walls colour the tone, they must not throw it from side to side. Both sides added are the same as ever */
    static constexpr float AIRN[6] = {2.6f, 1.7f, 1.3f, 2.4f, 2.6f, .55f};
    void render(float *L, float *R, int n) {
        /* nothing sounds and the room is empty: nothing to compute */
        since = std::min(9.f, since + n / sr); bool any = false; for (auto &p : v) any |= p.on; if (any) still = 0; else if (still > (int)(sr * .4f)) { if (!clean) { rev.clear(); for (auto &h : hall) { std::fill(h.d.b.begin(), h.d.b.end(), 0.f); h.z[0] = h.z[1] = 0; } guard.clear(); clean = true; } std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); return; }
        clean = false;
        for (auto &p : v) if (p.on) { const float to = s.cleanUp > 0 && p.key > lowest ? s.cleanUp * room((float)p.key + p.tune0) : 0.f; p.cut = p.cut < 0 ? to : p.cut + (to - p.cut) * std::min(1.f, (float)n / (.08f * sr)); }
        rev.set(sr, s.size, .25f, .5f, .34f); const float dry = std::cos(s.room * PI / 2), wet = std::sin(s.room * PI / 2), ka = 1 - std::exp(-TAU * 2600 / sr);
        for (int i = 0; i < n; ++i) { float l = 0, r = 0, g[3]{};
            for (int j = 0; j < N; ++j) if (v[j].on) { float x = tick(v[j]); if (!std::isfinite(x)) { v[j].on = false; x = 0; } l += x * std::sqrt(.5f * (1 - v[j].pan)); r += x * std::sqrt(.5f * (1 + v[j].pan)); g[s.mono ? j % 3 : 0] += x;      /* the room's first answer comes from the same walls for every key */ }
            float el = 0, er = 0; for (int h = 0; h < 3; ++h) { float a, b; hall[h].run(g[h], a, b); if (h & 1) std::swap(a, b); el += a; er += b; }
            { const float mid = .5f * (el + er), side = .5f * SIDE * (el - er); el = mid + side; er = mid - side; }
            l += el * (.4f + s.room); r += er * (.4f + s.room); float wl, wr; rev.run(l, r, wl, wr, 1);
            { float side = .5f * (wl - wr); const float mid = .5f * (wl + wr); low1 += ka * (side - low1); low2 += ka * (low1 - low2); side -= .8f * low2; wl = mid + side; wr = mid - side; }
            l = (l * dry + wl * wet) * s.volume; r = (r * dry + wr * wet) * s.volume;
            guard.run(l, r); L[i] = l; R[i] = r; if (std::fabs(L[i]) + std::fabs(R[i]) > 2e-6f) still = 0; else ++still; } }
};
}
}
