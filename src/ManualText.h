/* the offline manual of WUESTENWIND */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "Three neys, the reed flute of the Middle East. Everything is calculated while you play, by a player who never holds a note the same way twice.", "" },
    { 'H', "A melody in 10 seconds", "" },
    { 'R', "STEP 1 SCALE is on", "Only tones of an Arabic scale come out of the keyboard, quarter tones included. Switch it off for all twelve." },
    { 'R', "STEP 2 Pick the scale", "Click the middle of the disc for the scale, a tone for the root. WHITE KEYS puts the seven tones on the white keys, C is the root." },
    { 'R', "SPLIT Three neys, one keyboard", "On: NEY plays from A3, LOW NEY from E3, BASS NEY below, and a bound line goes from one to the next. Click a name on the cane to play that ney alone." },
    { 'R', "STEP 3 Bind the notes", "Hold a key and press the next one: a finger opens or closes a hole, quick and precise. SLIDE makes it glide." },
    { 'R', "STEP 4 Turn the mod wheel", "Held tones try to break out, a long one may tip over when you let it go. That happens by itself, on any keyboard. The wheel makes the player wilder, LIFE sets how wild he is without it." },
    { 'R', "STEP 5 Breathe", "BREATH beside VOLUME: click it and choose what blows, aftertouch, mod wheel, breath controller (CC 2), CC 11, or Learn any other. Then it alone decides, from silence to full. AUTO: velocity, with pressure, CC 2 and CC 11 on top." },
    { 'H', "MPE keyboards", "" },
    { 'P', "Switch MPE on and set the keyboard's bend range to 48. Your bends stay free, only the note you land on belongs to the scale.", "" },
    { 'H', "Thanks", "" },
    { 'P', "The colour was measured on \"Scale of Huzzam Makam\" by ajaysm (freesound.org/s/194637, CC BY 4.0) and \"Ney Phrase Single Note\" by yurci (freesound.org/s/328744, CC BY 3.0).", "" },
    { 0, nullptr, nullptr },   /* the end: without it the manual reads on behind the list */
};
