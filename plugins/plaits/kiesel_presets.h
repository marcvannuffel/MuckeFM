/* SPDX-License-Identifier: MIT */
/* Kiesel's factory presets: kits, one for each of Groove's styles (SEQ held + SELECT, Groove; the same order), in the host's words:
 * LABEL=V every lane's, LABEL.n=V lane n's (1 BD, 2 B2, 3 SD, 4 S2, 5 CH, 6 OH, 7 LT, 8 RS), over the drum's defaults (TONE DCAY
 * CHAR 64: the lane's own setting; TUNE 0; LVL 100). Each kit shapes the lanes its style's Groove plays. First sketches by ear. */
#ifndef KIESEL_PRESETS_H
#define KIESEL_PRESETS_H
static const KPreset KIESEL_PRESETS[] = {
    {"Classic", "LVL=100"},
    {"Techno", "TONE.1=58 DCAY.1=52 CHAR.1=82 LVL.1=112 TONE.2=45 DCAY.2=70 TUNE.2=-5 LVL.2=80 TONE.4=70 DCAY.4=48 CHAR.4=95 "
                   "TONE.5=80 DCAY.5=30 LVL.5=78 TONE.6=75 DCAY.6=55 LVL.6=74 DCAY.7=55 TUNE.7=-2"},
    {"DnB", "TONE.1=70 DCAY.1=40 CHAR.1=70 TUNE.1=2 TONE.3=78 DCAY.3=50 CHAR.3=90 TUNE.3=5 LVL.3=110 TONE.4=60 LVL.4=70 "
                "TONE.5=90 DCAY.5=22 LVL.5=72 DCAY.6=45 TUNE.8=3 LVL.8=80"},
    {"Prog", "TONE.1=50 DCAY.1=62 CHAR.1=50 TONE.4=55 DCAY.4=60 CHAR.4=60 TONE.5=60 DCAY.5=40 LVL.5=70 TONE.6=55 DCAY.6=70 "
                 "LVL.6=68 TONE.8=60"},
    {"Goa", "TONE.1=66 DCAY.1=40 CHAR.1=96 TUNE.1=1 LVL.1=115 TONE.4=72 DCAY.4=38 CHAR.4=80 TONE.5=95 DCAY.5=18 LVL.5=66 "
                "TONE.6=85 DCAY.6=40 TONE.8=85 DCAY.8=30"},
    {"Dub", "TONE.1=35 DCAY.1=82 CHAR.1=30 TUNE.1=-3 LVL.1=110 TONE.3=35 DCAY.3=70 TONE.5=40 DCAY.5=35 LVL.5=62 TONE.6=40 "
                "DCAY.6=70 LVL.6=60 TONE.8=50 DCAY.8=50 CHAR.8=40 LVL.8=90"},
    {"Jungle", "TONE.1=62 DCAY.1=48 CHAR.1=75 TUNE.1=1 TONE.3=80 DCAY.3=58 CHAR.3=110 TUNE.3=4 LVL.3=108 TONE.5=88 DCAY.5=28 "
                   "DCAY.6=55 TUNE.8=5"},
    {"Ambient", "TONE.1=30 DCAY.1=90 CHAR.1=10 TONE.5=40 DCAY.5=30 LVL.5=70 TONE.6=35 DCAY.6=90 LVL.6=110 TONE.7=30 DCAY.7=95 TUNE.7=-5 "
                    "LVL.7=127 TONE.8=35 DCAY.8=85 CHAR.8=30 LVL.8=120"},
    {"Balearic", "TONE.1=45 DCAY.1=60 CHAR.1=40 TONE.5=55 DCAY.5=24 LVL.5=60 TONE.6=60 DCAY.6=50 LVL.6=66 TONE.7=50 DCAY.7=60 "
                     "TUNE.7=3 TONE.8=65 DCAY.8=40 CHAR.8=50"},
};
#endif
