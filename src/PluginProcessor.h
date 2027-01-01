/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PUSTEKUCHEN) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "alive.h"
#include "tape.h"
#include "SwtdMidiLearn.h"
#include "SwtdBreath.h"
#include "SwtdTuning.h"

namespace pkp {
enum Param { INST, MODE, AIR, LIFE, VIB, RATE, SLIDE, INHALE, WARM, ROOM, SIZE, VOL, MPE, TAPE, MIXDEEP, MIXALTO, MIXSOLO, SAG, CLEAN, CASTLOW, CASTMID, CASTTOP, NPARAM };      /* (new ones at the end) */
constexpr int NMIX = 3;      /* the faders of the ENSEMBLE: the deep flutes of the choir, the alto flutes, the flute(s) on top */
/* 0..7 the players (alive.h), then two groups: DEEP CHOIR (the tube engine, contrabass to alto over the keyboard) and
 * ENSEMBLE (the choir below, alto flutes in the middle, a solo flute on top) */
enum { CHOIR = pk::alive::NA, ENSEMBLE, NINSTR };
constexpr int FLUTES = CHOIR;      /* who plays the ENSEMBLE's lowest part unless another instrument is chosen: the deep flutes of the choir */
inline const char *castName(int i) { return i < CHOIR ? pk::alive::NAME[i] : "DEEP FLUTES"; }
inline const char *instName(int i) { return i < CHOIR ? pk::alive::NAME[i] : i == CHOIR ? "DEEP CHOIR" : "ENSEMBLE"; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p != VOL && p != MPE; }
struct Def { const char *id, *name; float lo, hi, def; const char *unit; };
inline const Def DEF[NPARAM] = {
    { "inst", "INSTRUMENT", 0, NINSTR - 1, pk::alive::A_BASS, "" }, { "mode", "MODE", 0, 1, 0, "" },
    { "air", "AIR", 0, 1, .55f, "" }, { "life", "LIFE", 0, 1, .5f, "" }, { "vib", "VIBRATO", 0, 1, .55f, "" }, { "rate", "RATE", 3, 7, 4.9f, "Hz" },
    { "slide", "SLIDE", 0, 1, 0, "" }, { "inhale", "INHALE", 0, 1, .4f, "" }, { "warm", "WARM", 0, 1, .5f, "" },
    { "room", "ROOM", 0, 1, .3f, "" }, { "size", "SIZE", 0, 1, .46f, "" }, { "vol", "VOLUME", -30, 12, 0, "dB" }, { "mpe", "MPE", 0, 1, 1, "" },
    { "tape", "TAPE", 0, 1, .4f, "" }, { "mixdeep", "LOW", -30, 6, 0, "dB" }, { "mixalto", "MIDDLE", -30, 6, 0, "dB" }, { "mixsolo", "TOP", -30, 6, 0, "dB" },
    { "sag", "SAG", 0, 3, 2, "" }, { "clean", "CLEAN UP", 0, 1, 1, "" },
    { "castlow", "LOW PLAYED BY", 0, FLUTES, FLUTES, "" }, { "castmid", "MIDDLE PLAYED BY", 0, FLUTES - 1, pk::alive::A_ALTO, "" }, { "casttop", "TOP PLAYED BY", 0, FLUTES - 1, pk::alive::A_FLUTE, "" } };
inline bool addedLater(int p) { return p == TAPE || p == SAG || p == CLEAN; }      /* a sound from before these stays without them */
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "DEEP CHOIR", { { INST, CHOIR }, { MODE, 1 }, { VIB, .3f }, { LIFE, .7f }, { ROOM, .42f }, { SIZE, .58f }, { WARM, .4f }, { TAPE, 0 }, { SAG, 0 }, { CLEAN, 0 } } },
        { "ENSEMBLE", { { INST, ENSEMBLE }, { MODE, 1 }, { VIB, .4f }, { LIFE, .6f }, { ROOM, .40f }, { SIZE, .56f }, { WARM, .4f } } },
        { "BASSOON", { { INST, pk::alive::A_BASSOON }, { VIB, .35f } } } };
    return p;
}
}
class PustekuchenProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    PustekuchenProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PUSTEKUCHEN"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)pkp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? pkp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    float breathOf(int i) const { return breathShown[i].load(); }       /* for the picture: how hard each of the eight is blown */
    int fingered(int i) const { return noteShown[i].load(); }           /* and the note its fingers hold, -1: none */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    int cast(int part) const { return juce::jlimit(0, (int)pkp::DEF[pkp::CASTLOW + part].hi, juce::roundToInt(value(pkp::CASTLOW + part))); }      /* who plays this part of the ENSEMBLE */
    float blown(int part) const { return blownShown[part].load(); }      /* and how hard */
    float level(int i) const { return levelShown[i].load(); }      /* what comes out of each group, for the meters */
    float heat() const { return tape.ease; }      /* how hot the tape is recorded */
    float passed() const { return juce::jmin(solo.guard.g, group.guard.g, juce::jmin(top.guard.g, choir.guard.g, deep.guard.g)) * guard.g; }      /* what the guards let through, 1: everything */
    double uiScale = 0.0;
    std::atomic<int> program { 0 }, soundInst { pk::alive::A_BASS };      /* the loaded sound, and the instrument it was made with */
    swtd::Breath blower;      /* what blows: velocity and everything on top, or one chosen controller */
    juce::AudioProcessorValueTreeState apvts;
private:
    swtd::Tuning tuning;                                                /* M1CR0 or another MTS-ESP master sets the scale */
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void press(int note, float vel, int ch); void lift(int note);
    void play(int note, float vel, int ch); void stop(int note);
    void silence(); void choose(); void sit(); void join(); void controls(); void render(float *, float *, int);
    pk::alive::Players solo, group, top, deep; pk::Engine choir;      /* deep: the ENSEMBLE's lowest part when a chosen instrument plays it */ pk::Guard guard;
    struct Down { int note = 0; float vel = 0; int ch = 1; float away = 0; bool joined = false; };      /* away: how long the line has left it; joined: a flute of its own plays it (ensemble) */
    Down held[32]; int nheld = 0; bool pedal = false, waits[128] {}, isDown[128] {}; int soloNote = -1, instNow = 0, castNow[pkp::NMIX] { pkp::FLUTES, pk::alive::A_ALTO, pk::alive::A_FLUTE }; bool polyNow = false;
    float sinceTop = 1; float cc2 = 1, cc11 = 1, wheel = 0, press1 = 0, vol = 1, swell = 0, exprNow = 1; int untilControls = 0;
    juce::RangedAudioParameter *params[pkp::NPARAM] {}; std::atomic<float> *raw[pkp::NPARAM] {};
    std::atomic<float> breathShown[8] {}, levelShown[pkp::NMIX] {}, blownShown[pkp::NMIX] {}; float mix[pkp::NMIX] { 1, 1, 1 }, mixTo[pkp::NMIX] { 1, 1, 1 }, peak[pkp::NMIX] {}; pk::Tape tape; int quiet = 0; std::atomic<int> noteShown[8];
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PustekuchenProcessor)
};
