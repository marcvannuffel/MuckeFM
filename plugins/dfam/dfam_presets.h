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
};
#endif
