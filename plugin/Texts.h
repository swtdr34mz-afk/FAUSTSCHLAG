/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "PUNCH", u8"Right: harder hits. Left: softer ones." },
    { "SUSTAIN", u8"Right: a longer tail. Left: dry and short." },
    { "LENGTH", u8"How long the hit lasts that PUNCH works on." },
    { "SENSE", u8"How easily it recognises a hit." },
    { "FOCUS", u8"It only listens above this frequency, e.g. to the snare and not to the kick." },
    { "CLIP", u8"Catches the new peaks: louder without overs." },
    { "OUTPUT", u8"The level at the end." },
    { "MIX", u8"Dry to wet." },
    { "DISPLAY", u8"Every hit cracks the glass. The tail to the right is what follows." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"A transient designer: it changes the hit and the tail of a sound, at any level, without a threshold.", u8"" },
    { 'H', u8"Punch in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it on a drum (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"PUNCH to the right for more hit." },
    { 'R', u8"STEP 3", u8"SUSTAIN to the left to dry the room, to the right to let it ring." },
    { 'P', u8"CLIP takes the new peaks, so the drum gets louder without going over.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
