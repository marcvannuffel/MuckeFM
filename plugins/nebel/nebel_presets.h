/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Marc Van Nuffel and contributors (MuckeFM) */
/* Nebel's factory presets, in the host's words (LABEL=V over the engine's defaults; names of our own). A D S R are the track's
 * ENV 1, here the filter contour (its depth: FENV); the loudness is ATK DCY SUS REL. First sketches, to be tuned by ear on the
 * device. */
#ifndef NEBEL_PRESETS_H
#define NEBEL_PRESETS_H
static const KPreset NEBEL_PRESETS[] = {
    {"Nebelbank", "OCT=8' WAV2=Saw INTV=0 DTUN=14 LV2=100 SUB=30 PWM=50 DRFT=30 ENS=90 RATE=64 MODE=II VEL=40 BRIT=75 KTRK=64 "
                  "FENV=20 LOW=20 ATK=60 DCY=80 SUS=110 REL=75 A=40 D=60 S=70 R=60"},
    {"Saiten", "OCT=8' WAV2=Saw INTV=+12 DTUN=8 LV2=80 SUB=0 DRFT=20 ENS=110 RATE=60 MODE=II VEL=30 BRIT=82 KTRK=80 FENV=10 "
               "LOW=35 ATK=50 DCY=80 SUS=120 REL=65 A=30 D=60 S=80 R=50"},
    {"Glas", "OCT=8' WAV2=Puls INTV=+12 DTUN=6 LV2=110 SUB=0 PWM=70 DRFT=15 ENS=70 RATE=50 MODE=I VEL=50 BRIT=100 KTRK=90 FENV=15 "
             "LOW=45 ATK=25 DCY=90 SUS=95 REL=90 A=0 D=70 S=40 R=70"},
    {"Kathedrale", "OCT=8' WAV2=Saw INTV=+7 DTUN=10 LV2=85 SUB=55 DRFT=25 ENS=105 RATE=45 MODE=III VEL=20 BRIT=58 KTRK=50 "
                   "FENV=40 LOW=10 ATK=95 DCY=100 SUS=115 REL=105 A=80 D=80 S=70 R=90"},
    {"Dunkel", "OCT=8' WAV2=Saw INTV=-12 DTUN=18 LV2=90 SUB=70 DRFT=40 ENS=75 RATE=40 MODE=I VEL=40 BRIT=34 KTRK=40 FENV=15 "
               "LOW=0 ATK=70 DCY=90 SUS=110 REL=85 A=50 D=70 S=60 R=70"},
    {"Morgen", "OCT=8' WAV2=Puls INTV=0 DTUN=16 LV2=95 SUB=40 PWM=60 DRFT=30 ENS=85 RATE=55 MODE=II VEL=30 BRIT=28 KTRK=60 "
               "FENV=95 LOW=25 ATK=80 DCY=100 SUS=115 REL=90 A=90 D=85 S=45 R=85"},
    {"Stich", "OCT=8' WAV2=Saw INTV=0 DTUN=12 LV2=100 SUB=20 DRFT=15 ENS=80 RATE=70 MODE=II VEL=70 BRIT=48 KTRK=70 FENV=60 "
              "LOW=45 ATK=0 DCY=55 SUS=60 REL=40 A=0 D=40 S=20 R=30"},
    {"Schwebe", "OCT=16' WAV2=Puls INTV=+12 DTUN=6 LV2=110 SUB=0 PWM=95 DRFT=35 ENS=60 RATE=35 MODE=I VEL=30 BRIT=70 KTRK=60 "
                "FENV=25 LOW=30 ATK=75 DCY=90 SUS=115 REL=95 A=60 D=70 S=60 R=80"},
};
#endif
