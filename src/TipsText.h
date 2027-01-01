/* the tooltips' words, from the PUSTEKUCHEN manual (swtdr34mz-afk.github.io/manuals/pustekuchen/).
   Made by the manual tools: edit the manual's words there, not here. */
#pragma once
#include "SwtdHelp.h"

static const swtd::TipText kTips[] = {
    { "LOW", u8"How loud the bottom is, up to G sharp below middle C. All the way down: off." },
    { "MIDDLE", u8"How loud the middle is, from there to F sharp above middle C." },
    { "TOP", u8"How loud the melody on top is. The mix and the players are saved with the sound." },
    { "DEEP CHOIR", u8"Contrabass, bass and alto flutes together over the whole keyboard. Made for low chords. The same button again: back to your solo instrument." },
    { "ENSEMBLE", u8"Layers over the keyboard: the low flutes of the choir at the bottom, alto flutes in the middle, a solo flute on top for the melody. Chords up there get a flute for every key. The choir alone, everywhere: DEEP CHOIR." },
    { "SAG", u8"The breath that has to build up first: off, light, medium, heavy. Every note is on the beat, then swells in its own time and starts a little below. In a chord the others follow a moment later, like a group of people. DEEP CHOIR is loaded with SAG and CL off." },
    { "CL", u8"Clean up. Keeps low chords clear: only the lowest note keeps its full weight, the ones above it make room." },
    { "THE DISPLAY", u8"The sound's name. Click it for the whole list. While you turn a knob it shows the value." },
    { "SAVE", u8"Type a name, press Enter: the sound is yours and stays through every update." },
    { "SOLO", u8"One player. Held notes are bound in one breath. Let a key go and the line returns to the one you still hold. While a choir plays: back to your solo instrument." },
    { "POLY", u8"Every key gets a player of its own: chords." },
    { "MPE", u8"Pressure and bend for every finger on its own. Set your keyboard's bend range to 48. Off: one pressure for all and a bend of 2." },
    { "SLIDE", u8"How long a bound note glides, blown and not bent. Off in every sound, turn it up when you want it. Fast runs stay clean on their own. Pressure hurries it. DEEP CHOIR does not slide." },
    { "AIR", u8"The breath in the tone." },
    { "LIFE", u8"How human it is: small swells, gusts, lungs that empty." },
    { "INHALE", u8"The breath the player takes before a phrase. Not in DEEP CHOIR." },
    { "RATE", u8"How fast it is, 3 to 7 Hz." },
    { "WARM", u8"Dark and round, or open and bright." },
    { "SIZE", u8"From a small room to a hall." },
    { "TAPE", u8"Recorded on tape: warmer, darker, loud moments bend softly. No hiss, no crackle. At zero it is off." },
    { "VOLUME", u8"What goes out." },
    { "VIBRATO", u8"How deep it gets. The mod wheel adds more." },
    { "ROOM", u8"How much of the room you hear." },
    { "THE CASE", u8"Click an instrument to play it. Its keys follow your notes, the dandelion follows your breath." },
    { "MIXER", u8"The ENSEMBLE from low to high, a fader for each part. Click a picture to choose who plays it. It is saved with the sound." },
    { "BREATH", u8"What blows the instruments. AUTO: how hard you play, with aftertouch, CC 2 and CC 11 on top. Or choose one: aftertouch, mod wheel, CC 2, CC 11, or Learn any other. Then it alone shapes tone and loudness, and a CC at zero is silence." },
};
