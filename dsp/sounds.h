/* the registrations: who speaks when one key goes down */
#pragma once
#include "organ.h"
namespace hz {
struct Sound { const char *name; std::vector<Stop> s; float mix, dry, wet, t60, trem; };
inline std::vector<Sound> sounds() { return {
    /* rank, semitones from 8', gain, cents, division, brightness */
    {"WARM",   {{FLUTE,0,.62f,0,0,0},{BOURDON,0,.42f,.6f,1,0},{HARMONIC,0,.26f,-.8f,1,0},{SUBBASS,-12,.42f,0,0,0},{HARMONIC,12,.10f,.5f,1,0},{SUBBASS,-12,.85f,0,2,0},{GEDACKT,0,.35f,0,2,0}}, 0, .44f, .72f, 4.2f, 0},
    {"CHORALE",{{PRINCIPAL,0,.52f,0,0,0},{MONTRE,0,.26f,.7f,1,0},{FLUTE,0,.30f,-.5f,0,0},{PRESTANT,12,.27f,.4f,0,0},{OCTAVIN,24,.10f,0,0,0},{SUBBASS,-12,.75f,0,2,0},{MONTRE,-12,.42f,0,2,0},{PRINCIPAL,0,.35f,0,2,0}}, 0, .44f, .72f, 4.2f, 0},
    {"ANGELS", {{GAMBA,0,.26f,-2.2f,1,-.25f},{GAMBA,0,.24f,8.5f,1,-.25f},{BOURDON,0,.38f,0,1,0},{HARMONIC,12,.07f,2,1,0},{SUBBASS,-12,.26f,0,1,0},{SUBBASS,-12,.85f,0,2,0},{GAMBA,-12,.12f,0,2,-.3f}}, 0, .38f, .80f, 5.2f, 0},
    {"DEEP",   {{SUBBASS,-12,.60f,0,0,0},{MONTRE,-12,.30f,.6f,0,-.2f},{FLUTE,0,.40f,0,0,0},{GAMBA,0,.13f,-2,1,-.3f},{GAMBA,0,.12f,5,1,-.3f},{SUBBASS,-24,.62f,0,2,0},{SUBBASS,-12,.8f,0,2,0},{MONTRE,-12,.45f,0,2,0},{POSAUNE,-12,.10f,0,2,-.5f}}, 0, .40f, .78f, 5.4f, 0},
    {"FULL",   {{BOURDON,-12,.26f,0,0,0},{PRINCIPAL,0,.44f,0,0,0},{MONTRE,0,.26f,.7f,1,0},{PRESTANT,12,.27f,.4f,0,0},{OCTAVE,19,.10f,0,0,0},{OCTAVE,24,.15f,.5f,0,0},{TRUMPET,0,.20f,0,1,-.15f},{OBOE,0,.10f,.8f,1,0},
                {SUBBASS,-24,.5f,0,2,0},{SUBBASS,-12,.7f,0,2,0},{MONTRE,-12,.5f,0,2,0},{POSAUNE,-12,.34f,0,2,0},{TRUMPET,0,.13f,0,2,0}}, .12f, .46f, .70f, 4.6f, 0},
}; }
inline void choose(Organ &o, const Sound &s) { o.stops = s.s; o.mixGain = s.mix; o.dry = s.dry; o.wet = s.wet; o.tremGo = s.trem; o.church.set(s.t60); }
}
