/* SPDX-License-Identifier: MPL-2.0 */
/* Mutter's factory presets, in the host's words (LABEL=V over the engine's defaults; names of our own).
 * "Kick" is fitted to recorded DFAM kicks (REFERENZEN.md: pitch 205/131/68 Hz at 8/30/120 ms, centroid 240-400 Hz);
 * the others are first sketches after the manual's patch descriptions, to be tuned by ear and against recordings. */
#ifndef DFAM_PRESETS_H
#define DFAM_PRESETS_H
static const KPreset DFAM_PRESETS[] = {
    {"Kick", "SEQP=1+2 FRQ1=0 EG1=58 VDCY=68 WAVE=T/T LV1=127 LV2=0 NOIS=0 FM=0 EG2=0 CUT=90 RES=0 VEG=60 FDCY=40 NMOD=0 ATK=Fast ADCY=80"},
    {"FM Kick", "SEQP=1+2 FRQ1=7 FRQ2=0 EG1=10 EG2=10 VDCY=50 WAVE=T/T LV1=0 LV2=127 FM=60 CUT=80 VEG=30 FDCY=35 ADCY=72"},
    {"Tom", "SEQP=1+2 FRQ1=12 EG1=30 VDCY=60 LV1=120 LV2=0 NOIS=15 CUT=95 VEG=40 FDCY=45 ADCY=70"},
    {"Snare", "SEQP=1+2 FRQ1=19 EG1=25 VDCY=50 LV1=90 LV2=0 NOIS=120 NMOD=30 CUT=100 VEG=30 FDCY=45 ADCY=62"},
    {"Hat", "SEQP=Aus LV1=0 LV2=0 NOIS=127 MODE=HP CUT=100 RES=30 VEG=0 ADCY=45"},
    {"Metal", "SEQP=2 WAVE=S/S SYNC=1 FRQ1=19 FRQ2=31 EG2=40 VDCY=55 LV1=60 LV2=110 FM=40 MODE=HP CUT=70 RES=60 ADCY=60"},
    {"Seq Bass", "SEQP=1+2 FRQ1=-12 FRQ2=-12 EG1=0 EG2=0 WAVE=S/T LV1=110 LV2=90 CUT=55 RES=70 VEG=70 FDCY=55 ATK=Slow ADCY=80"},
    {"Zap", "SEQP=1+2 FRQ1=24 EG1=110 VDCY=45 LV1=127 LV2=0 CUT=110 RES=40 ADCY=60"},
    /* the genres MuckeFM is for (techno, rumble, acid, dub, DnB and jungle, goa, electro, ambient, balearic): our own sketches */
    {"Rumble Kick", "SEQP=Aus FRQ1=-30 EG1=64 VDCY=75 WAVE=T/T LV1=127 LV2=0 NOIS=6 FM=0 EG2=0 CUT=78 RES=10 VEG=55 FDCY=55 NMOD=0 ATK=Fast ADCY=92"},   /* (its pitch fixed, as the hard kicks: a kick on any note) */
    {"Rim", "SEQP=1+2 FRQ1=31 EG1=40 VDCY=30 WAVE=S/S LV1=110 LV2=0 NOIS=20 FM=0 EG2=0 CUT=110 RES=30 VEG=20 FDCY=30 ADCY=34"},
    {"Cowbell", "SEQP=Aus FRQ1=24 FRQ2=31 EG1=0 EG2=0 WAVE=S/S LV1=100 LV2=100 NOIS=0 FM=0 MODE=HP CUT=70 RES=40 VEG=20 FDCY=40 ADCY=48"},
    {"Shaker", "SEQP=Aus LV1=0 LV2=0 NOIS=127 MODE=HP CUT=92 RES=25 VEG=0 NMOD=0 ATK=Fast ADCY=42"},
    {"Snap", "SEQP=1+2 FRQ1=24 EG1=50 VDCY=35 LV1=50 LV2=0 NOIS=127 NMOD=60 MODE=HP CUT=80 RES=50 VEG=40 FDCY=35 ADCY=50"},
    {"Dub Tom", "SEQP=1+2 FRQ1=7 EG1=20 VDCY=70 WAVE=T/T LV1=120 LV2=0 NOIS=8 CUT=70 RES=80 VEG=30 FDCY=70 ADCY=82"},
    {"Goa Zap", "SEQP=1+2 FRQ1=12 FRQ2=19 EG1=40 EG2=70 VDCY=40 WAVE=S/S LV1=60 LV2=110 FM=90 CUT=55 RES=90 VEG=80 FDCY=32 ADCY=60"},
    {"Industrial", "SEQP=2 WAVE=S/S SYNC=1 FRQ1=5 FRQ2=26 EG2=60 VDCY=50 LV1=80 LV2=120 FM=100 NOIS=60 NMOD=40 CUT=75 RES=70 VEG=50 FDCY=40 ADCY=58"},
    /* hard techno kicks: their pitch fixed (SEQP Aus, FRQ1 about G1), so a step at any note (C4 from a key) is a kick, not a tom;
     * a deep drop (EG1 ~230 Hz to ~50 Hz), the body long, the filter snapped. Rendered: 35-55 % of the energy under 120 Hz */
    {"Hard Kick", "SEQP=Aus FRQ1=-29 FRQ2=-29 EG1=100 EG2=100 VDCY=50 WAVE=T/S LV1=127 LV2=40 NOIS=30 FM=0 SYNC=0 CUT=80 RES=30 MODE=LP VEG=110 FDCY=18 NMOD=0 ATK=Fast ADCY=86"},
    {"Berlin Kick", "SEQP=Aus FRQ1=-31 EG1=66 VDCY=66 WAVE=T/T LV1=127 LV2=0 NOIS=6 FM=0 EG2=0 SYNC=0 CUT=72 RES=14 MODE=LP VEG=70 FDCY=24 NMOD=0 ATK=Fast ADCY=96"},
    {"Distorted Kick", "SEQP=Aus FRQ1=-29 FRQ2=-17 EG1=95 EG2=60 VDCY=55 WAVE=S/T LV1=127 LV2=90 NOIS=16 FM=45 SYNC=0 CUT=88 RES=60 MODE=LP VEG=100 FDCY=24 NMOD=10 ATK=Fast ADCY=86"},
    {"Punch Kick", "SEQP=Aus FRQ1=-27 EG1=110 VDCY=38 WAVE=T/T LV1=127 LV2=0 NOIS=26 FM=0 EG2=0 SYNC=0 CUT=84 RES=40 MODE=LP VEG=120 FDCY=15 NMOD=0 ATK=Fast ADCY=82"},
};
#endif
