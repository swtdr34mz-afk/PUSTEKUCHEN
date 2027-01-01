/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PUSTEKUCHEN) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace pkp;
namespace al = pk::alive;

juce::String pkp::shownAs(int p, float v)
{
    if (p == INST) return instName(juce::jlimit(0, NINSTR - 1, juce::roundToInt(v)));
    if (p >= CASTLOW && p <= CASTTOP) return castName(juce::jlimit(0, (int)DEF[p].hi, juce::roundToInt(v)));
    if (p == MODE) return v > .5f ? "POLY" : "SOLO";
    if (p == MPE || p == CLEAN) return v > .5f ? "ON" : "OFF";
    if (p == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (p >= MIXDEEP && p <= MIXSOLO && v < -29.5f) return "OFF";
    if (p == VOL || (p >= MIXDEEP && p <= MIXSOLO)) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (p == RATE) return juce::String(v, 1) + " Hz";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout PustekuchenProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (p == INST || p == MODE || p == MPE || p == SAG || p == CLEAN || p >= CASTLOW) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL || p == RATE || p >= MIXDEEP ? 1.f : .01f); })));
    }
    return l;
}
PustekuchenProcessor::PustekuchenProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "PUSTEKUCHEN", layout())
{
    for (auto &n : noteShown) n = -1;
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
}
bool PustekuchenProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void PustekuchenProcessor::prepareToPlay(double sr, int block)
{
    solo = al::Players(); group = al::Players(); top = al::Players(); deep = al::Players(); choir = pk::Engine();
    solo.prepare((float)sr); group.prepare((float)sr); top.prepare((float)sr); deep.prepare((float)sr); top.guard.ceil = deep.guard.ceil = 1.1f;      /* (chords add up in these two; the last guard still watches the sum) */ choir.prepare((float)sr); solo.s.mono = true; group.s.mono = top.s.mono = deep.s.mono = false;
    choir.s.volume = .33f; choir.s.spread = .9f; { uint32_t x = 0x2f6e2b1u; for (auto *q : { &solo, &group, &top }) { q->dice.s = x += 0x9e3779b9u; q->turn = (float)(x >> 24) / 256.f; } choir.dice.s = x += 0x9e3779b9u; deep.dice.s = x += 0x9e3779b9u; deep.turn = (float)(x >> 24) / 256.f; }
    nheld = 0; soloNote = -1; pedal = false; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false);
    cc2 = cc11 = 1; wheel = press1 = 0; swell = 0; guard.prepare((float)sr, .74f); untilControls = 0; vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f);
    instNow = juce::roundToInt(value(INST)); polyNow = value(MODE) > .5f; for (int i = 0; i < NMIX; i++) castNow[i] = cast(i); sit();
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; tape.prepare((float)sr); tape.set(value(TAPE)); tape.amt = tape.to; tape.tune(); quiet = 0; setLatencySamples((int)(sr * .004) + pk::Tape::LAG);
}
void PustekuchenProcessor::controls()
{
    auto g = [](float &a, float b) { a += (b - a) * .10f; };
    /* one player at full breath stays under the guard; in the ensemble the line has to stand above the choir */
    /* chords add up: POLY and the groups are set so that six keys still pass the guard, else it squeezes them and the room pumps */
    const float full = juce::Decibels::decibelsToGain(-8.f * juce::jmax(0.f, solo.s.room - .3f));      /* (much room is also much louder) */
    solo.s.volume = instNow == ENSEMBLE ? .272f : .30f * full; group.s.volume = instNow == ENSEMBLE ? .179f : .16f * full; top.s.volume = .221f; deep.s.volume = .115f; choir.s.volume = instNow == ENSEMBLE ? .255f : .33f;
    join(); tape.set(value(TAPE)); for (int i = 0; i < NMIX; i++) { const float x = value(MIXDEEP + i); mixTo[i] = instNow != ENSEMBLE ? 1.f : x < -29.5f ? 0.f : juce::Decibels::decibelsToGain(x); peak[i] *= std::exp(-32.f / (.18f * (float)getSampleRate())); }
    blower.step(); const float turned = blower.wheel() ? 0.f : wheel;      /* (the mod wheel blows: it does nothing else then) */
    g(exprNow, blower.chosen() ? 1.f : juce::jlimit(0.f, 1.f, cc2 * cc11)); const float blow = blower.blown(), hush = swtd::Breath::fade(blow); const bool alone = blower.touch() || blow >= 0;      /* alone: one controller says how hard, the velocity does not */
    for (auto *q : { &solo, &group, &top, &deep }) { auto &s = q->s; g(s.air, value(AIR)); g(s.life, value(LIFE)); g(s.vib, juce::jmin(1.2f, value(VIB) + turned * .7f)); g(s.vibHz, value(RATE)); s.slide = value(SLIDE); s.inhale = value(INHALE); s.sag = value(SAG) / 3.f; s.cleanUp = value(CLEAN) > .5f ? 1.f : 0.f; g(s.warm, value(WARM)); g(s.room, value(ROOM)); g(s.size, value(SIZE)); q->expr = exprNow; q->blown = blow; q->hush = hush; q->touchOnly = blower.touch(); q->push = press1; q->mpe = value(MPE) > .5f; }
    /* the choir breathes together, slowly; pressure or a breath controller takes over */
    swell += 32.f / (float)getSampleRate() / 4.6f; if (swell >= 1) swell -= 1; bool any = false; for (auto &p : choir.v) any |= p.on; if (!any) swell = 0;
    const float wave = .66f + .34f * (.5f - .5f * std::cos(pk::TAU * swell)); auto blown = [&](float q) { if (alone) return 1.3f * (blow >= 0 ? blow : swtd::Breath::pressed(q)); return juce::jlimit(.05f, 1.35f, exprNow * (wave + (1.3f - wave) * q)); }; choir.expr = blown(press1);
    const bool fingers = value(MPE) > .5f; choir.bendAll = solo.bendAll; for (int n = 0; n < 17; n++) { choir.blown[n] = blown(fingers ? juce::jmax(press1, solo.press[n]) : press1); choir.bend[n] = fingers ? solo.bend[n] : 0.f; }
    auto &c = choir.s; c.dyn = alone ? .8f : -1.f; choir.hush = hush; c.sag = value(SAG) / 3.f; c.cleanUp = value(CLEAN) > .5f ? 1.f : 0.f; g(c.air, value(AIR)); g(c.life, value(LIFE)); g(c.vib, juce::jmin(1.f, value(VIB) + turned * .5f)); g(c.vibHz, value(RATE)); g(c.warm, value(WARM)); g(c.room, value(ROOM)); g(c.size, value(SIZE));
}
/* the ensemble's top: one line stays one bound flute; keys that are held beside it get flutes of their own, so chords are whole */
void PustekuchenProcessor::join()
{
    const float dt = 32.f / (float)getSampleRate(); sinceTop = juce::jmin(1.f, sinceTop + dt); if (instNow != ENSEMBLE) return;
    for (int i = 0; i < nheld; i++) { auto &h = held[i]; if (h.joined || h.note == soloNote) continue; h.away += dt; if (h.away > .10f) { h.joined = true; top.noteOn(h.note, h.vel * .85f, castNow[2], h.ch); } }
}
/* another instrument: before the block's notes, so that the first one already belongs to it */
void PustekuchenProcessor::choose()
{
    const int in = juce::roundToInt(value(INST)); const bool poly = value(MODE) > .5f; bool other = in != instNow || poly != polyNow; for (int i = 0; i < NMIX; i++) other |= in == ENSEMBLE && cast(i) != castNow[i];
    if (other) { silence(); instNow = in; polyNow = poly; } for (int i = 0; i < NMIX; i++) castNow[i] = cast(i); if (other) sit();
}
/* the places on the stage. A key always sounds from the same one: a repeated note or a line never jumps from side to side.
 * ENSEMBLE: the low part across the back, the middle on the left, the line in front, what is held beside it on the right */
void PustekuchenProcessor::sit()
{
    const bool all = instNow == ENSEMBLE; tape.ease = instNow >= CHOIR || polyNow ? .4f : 1.f; choir.s.seated = all; choir.s.seat = { .10f, .50f, 45, .55f }; deep.s.seat = choir.s.seat;
    group.s.seat = all ? pk::Seat { -.32f, .45f, 62, .25f } : pk::Seat(); top.s.seat = { .30f, .30f, 74, .35f };
}
void PustekuchenProcessor::silence() { solo.allOff(); group.allOff(); top.allOff(); deep.allOff(); for (auto &p : choir.v) p.gate = false; nheld = 0; soloNote = -1; std::fill(std::begin(waits), std::end(waits), false); std::fill(std::begin(isDown), std::end(isDown), false); }
/* one line that is bound: the last key wins, letting it go returns to the one still held */
void PustekuchenProcessor::press(int n, float v, int ch) { lift(-1 - n); if (nheld == 32) { for (int i = 1; i < 32; i++) held[i - 1] = held[i]; nheld--; } held[nheld++] = { n, v, ch, 0, false }; }
void PustekuchenProcessor::lift(int code) { const int n = code < 0 ? -1 - code : code; int k = 0; for (int i = 0; i < nheld; i++) if (held[i].note != n) held[k++] = held[i]; nheld = k; }
void PustekuchenProcessor::play(int n, float v, int ch)
{
    auto line = [&](int inst) { press(n, v, ch); soloNote = n; solo.noteOn(n, v, inst, ch); };
    auto low = [&](float vel) { if (instNow == ENSEMBLE && castNow[0] != FLUTES) { deep.noteOff(n); deep.noteOn(n, vel * .8f, castNow[0], ch); return; } const int part = n < 45 ? pk::CONTRABASS : n < 57 ? pk::BASS : pk::ALTO; choir.noteOff(n); choir.noteOn(n, .5f + .3f * vel, part, ch); };
    if (instNow == CHOIR) low(v);
    else if (instNow == ENSEMBLE) { if (n < 57) low(v); else if (n < 67) { group.noteOff(n); group.noteOn(n, v * .8f, castNow[1], ch); } else {
        top.noteOff(n); if (n == soloNote || soloNote < 0 || sinceTop > .05f) line(castNow[2]);
        else { press(n, v, ch); held[nheld - 1].joined = true; top.noteOn(n, v, castNow[2], ch); }      /* struck together: a chord */
        sinceTop = 0; } }
    else if (polyNow) { group.noteOff(n); group.noteOn(n, v * .85f, instNow, ch); }
    else line(instNow);
}
void PustekuchenProcessor::stop(int n)
{
    choir.noteOff(n); group.noteOff(n); top.noteOff(n); deep.noteOff(n); lift(n);
    if (n != soloNote) return;
    int k = nheld - 1; while (k >= 0 && held[k].joined) k--;      /* a key with a flute of its own is still sounding */
    if (k >= 0) { const auto h = held[k]; soloNote = h.note; int inst = instNow == ENSEMBLE ? castNow[2] : instNow; solo.noteOn(h.note, h.vel, inst, h.ch); } else { solo.noteOff(n); soloNote = -1; }
}
void PustekuchenProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { if (tuning.skips(m.getNoteNumber())) return; const int n = m.getNoteNumber(); isDown[n] = true; waits[n] = false; play(n, m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { const int n = m.getNoteNumber(); isDown[n] = false; if (pedal) waits[n] = true; else stop(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; for (auto *q : { &solo, &group, &top, &deep }) if (own) q->bend[ch] = 48 * x; else q->bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) solo.press[ch] = group.press[ch] = top.press[ch] = deep.press[ch] = x; else press1 = x; }
    else if (m.isAftertouch()) press1 = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = .05f + 1.05f * x; break; case 11: cc11 = x; break;
        case 121:   /* all controllers back: the pedal is up */
        case 64: pedal = m.getControllerNumber() == 64 && x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (waits[n]) { waits[n] = false; if (!isDown[n]) stop(n); } break; default: break; } }
}
void PustekuchenProcessor::render(float *l, float *r, int n)
{
    float a[2][32], b[2][32], c[2][32], d[2][32], e[2][32];
    while (n > 0) {
        if (untilControls <= 0) { controls(); untilControls = 32; }
        const int k = juce::jmin(n, untilControls); { int low = 999; for (auto *q : { &solo, &group, &top, &deep }) for (auto &p : q->v) if (p.on && p.gate) low = juce::jmin(low, p.key); for (auto &p : choir.v) if (p.on && p.gate) low = juce::jmin(low, p.key); solo.lowest = group.lowest = top.lowest = deep.lowest = choir.lowest = low; }      /* the ground belongs to the lowest of all */
        solo.render(a[0], a[1], k); group.render(b[0], b[1], k); top.render(d[0], d[1], k); choir.render(c[0], c[1], k); deep.render(e[0], e[1], k); const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f) * (instNow == ENSEMBLE ? .72f : 1.f);
        for (int i = 0; i < k; i++) {
            vol += (to - vol) * .002f; for (int m = 0; m < NMIX; m++) mix[m] += (mixTo[m] - mix[m]) * .002f;
            float x = 0, y = 0; const float gl[NMIX] = { c[0][i] + e[0][i], b[0][i], a[0][i] + d[0][i] }, gr[NMIX] = { c[1][i] + e[1][i], b[1][i], a[1][i] + d[1][i] }; for (int m = 0; m < NMIX; m++) { x += mix[m] * gl[m]; y += mix[m] * gr[m]; peak[m] = juce::jmax(peak[m], mix[m] * std::abs(gl[m]), mix[m] * std::abs(gr[m])); }
            if (std::abs(x) + std::abs(y) > 1e-6f) quiet = 0; else if (quiet < 1 << 28) quiet++;
            if (quiet < (int)getSampleRate()) tape.run(x, y); else x = y = 0;      /* (nothing sounds: nothing to compute) */
            x *= vol; y *= vol;
            guard.run(x, y);      /* the groups together, or VOLUME turned up; the bend at the top is only the last net */
            auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
            l[i] = safe(x); r[i] = safe(y); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; guard.prepare((float)getSampleRate(), .74f); tape.prepare((float)getSampleRate()); } }
        l += k; r += k; n -= k; untilControls -= k; }
}
void PustekuchenProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; tuning.update(); for (auto *q : { &solo, &group, &top, &deep }) q->tuned = tuning.semis; choir.tuned = tuning.semis; const int n = buf.getNumSamples(); if (L.empty()) return;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    choose(); int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); const bool blew = blower.take(m); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1) && !blew) handle(m); }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    float e[8] {}; int note[8]; uint32_t age[8] {}; std::fill(std::begin(note), std::end(note), -1);
    auto see = [&](int in, int key, bool gate, uint32_t when, float b) { e[in] = juce::jmax(e[in], juce::jlimit(0.f, 1.f, b)); if (gate && (note[in] < 0 || when >= age[in])) { note[in] = key; age[in] = when; } };
    for (auto *q : { &deep, &group, &top, &solo }) for (auto &p : q->v) if (p.on) see(p.in, p.key, p.gate, p.age, p.env * p.curDyn);
    static constexpr int of[] = { al::A_FLUTE, al::A_ALTO, al::A_BASS, al::A_CONTRA, al::A_OBOE, al::A_COR };
    for (auto &p : choir.v) if (p.on) see(of[p.inst], p.key, p.gate, p.age, p.env * .55f * (p.ch > 1 ? choir.blown[p.ch] : choir.expr));
    for (int i = 0; i < 8; i++) { breathShown[i] = e[i]; noteShown[i] = note[i]; }
    float part[NMIX] {}; { int i = 0; for (auto *q : { &deep, &group, &top, &solo }) { float &b = part[juce::jmin(2, i++)]; for (auto &p : q->v) if (p.on) b = juce::jmax(b, p.env * p.curDyn); } } for (auto &p : choir.v) if (p.on) part[0] = juce::jmax(part[0], p.env * .55f * (p.ch > 1 ? choir.blown[p.ch] : choir.expr));
    for (int i = 0; i < NMIX; i++) { levelShown[i] = peak[i]; blownShown[i] = juce::jlimit(0.f, 1.f, part[i]); }
}
void PustekuchenProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); { int in = (int)DEF[INST].def; for (auto &q : presets()[(size_t)i].set) if (q.p == INST) in = (int)q.v; soundInst = in; } float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void PustekuchenProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); st.setProperty("soundInst", soundInst.load(), nullptr); blower.save(st); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void PustekuchenProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); soundInst = juce::jlimit(0, NINSTR - 1, (int)t.getProperty("soundInst", (int)DEF[INST].def)); blower.load(t); midiLearn.load(t, *this);
        for (int i = 0; i < NPARAM; i++) if (addedLater(i) && !t.getChildWithProperty("id", DEF[i].id).isValid()) { juce::ValueTree q("PARAM"); q.setProperty("id", DEF[i].id, nullptr); q.setProperty("value", 0.0f, nullptr); t.appendChild(q, nullptr); }      /* a project from before stays as it was */
        apvts.replaceState(t); }
}
juce::AudioProcessorEditor *PustekuchenProcessor::createEditor() { return new PustekuchenEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new PustekuchenProcessor(); }
