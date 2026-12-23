/* the registrations: who speaks when one key goes down */
#pragma once
#include "organ.h"
namespace hz {
struct Sound { const char *name; std::vector<Stop> s; float mix, dry, wet, t60, trem, air = 0, slow = 1, noble = 0; };
inline std::vector<Sound> sounds() { return {
    /* rank, semitones from 8', gain, cents, division, brightness */
    {"WARM",   {{FLUTE,0,.62f,0,0,0},{BOURDON,0,.42f,.6f,1,0},{HARMONIC,0,.26f,-.8f,1,0},{SUBBASS,-12,.42f,0,0,0},{HARMONIC,12,.10f,.5f,1,0},{SUBBASS,-12,.85f,0,2,0},{GEDACKT,0,.35f,0,2,0}}, 0, .44f, .72f, 4.2f, 0},
    /* WARM is the ground; more of the flutes' second and third overtone, soft low air, and a pedal that carries */
    {"BREATH", {{FLUTE,0,.56f,0,0,.05f},{BOURDON,0,.40f,.6f,1,.05f},{HARMONIC,0,.34f,-.8f,1,.10f},{PRINCIPAL,0,.12f,.4f,0,-.15f},{HARMONIC,12,.09f,.5f,1,0},
                {SUBBASS,-12,1.30f,0,2,-.15f},{GEDACKT,0,.52f,0,2,0},{PRINCIPAL,0,.24f,.2f,2,-.30f}}, 0, .46f, .68f, 3.8f, 0, .34f, .92f, .6f},
    {"CHORALE",{{PRINCIPAL,0,.52f,0,0,0},{MONTRE,0,.26f,.7f,1,0},{FLUTE,0,.30f,-.5f,0,0},{PRESTANT,12,.27f,.4f,0,0},{OCTAVIN,24,.10f,0,0,0},{SUBBASS,-12,.75f,0,2,0},{MONTRE,-12,.42f,0,2,0},{PRINCIPAL,0,.35f,0,2,0}}, 0, .44f, .72f, 4.2f, 0},
    {"ANGELS", {{GAMBA,0,.17f,-1,1,-.55f},{GAMBA,0,.15f,8,1,-.55f},{BOURDON,0,.40f,.4f,1,0},{HARMONIC,0,.24f,-.6f,1,0},{HARMONIC,12,.09f,.8f,1,0},{SUBBASS,-12,.22f,0,1,0},{SUBBASS,-12,.75f,0,2,0},{GEDACKT,0,.30f,0,2,0}}, 0, .46f, .66f, 4.4f, 0, .045f, .9f},
    {"DEEP",   {{SUBBASS,-12,.42f,0,0,0},{BOURDON,-12,.28f,0,1,0},{MONTRE,-12,.17f,.6f,0,-.2f},{FLUTE,0,.46f,0,0,0},{HARMONIC,0,.22f,-.5f,1,0},{PRINCIPAL,0,.16f,0,0,-.3f},{SUBBASS,-24,.34f,0,2,0},{SUBBASS,-12,.66f,0,2,0},{MONTRE,-12,.34f,0,2,0},{PRINCIPAL,0,.26f,0,2,0}}, 0, .44f, .64f, 4.4f, 0, .035f, .9f},
    {"FULL",   {{BOURDON,-12,.26f,0,0,0},{PRINCIPAL,0,.44f,0,0,0},{MONTRE,0,.26f,.7f,1,0},{PRESTANT,12,.27f,.4f,0,0},{OCTAVE,19,.10f,0,0,0},{OCTAVE,24,.15f,.5f,0,0},{TRUMPET,0,.20f,0,1,-.15f},{OBOE,0,.10f,.8f,1,0},
                {SUBBASS,-24,.5f,0,2,0},{SUBBASS,-12,.7f,0,2,0},{MONTRE,-12,.5f,0,2,0},{POSAUNE,-12,.34f,0,2,0},{TRUMPET,0,.13f,0,2,0}}, .12f, .46f, .70f, 4.6f, 0},
}; }
inline void choose(Organ &o, const Sound &s) { o.stops = s.s; o.mixGain = s.mix; o.dry = s.dry; o.wet = s.wet; o.tremGo = s.trem; o.air = s.air; o.slow = s.slow; o.noble = s.noble; o.t60 = s.t60; o.church.set(s.t60); o.settle(); }
}
