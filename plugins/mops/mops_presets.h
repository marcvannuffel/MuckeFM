/* SPDX-License-Identifier: MPL-2.0 */
/* Mops' factory presets, in the host's words (LABEL=V over the engine's defaults; names of our own). A D S R are the track's
 * ENV 1, here the loudness contour (R above 0: the DECAY switch on). First sketches by ear, to be tuned on the device. */
#ifndef MOPS_PRESETS_H
#define MOPS_PRESETS_H
static const KPreset MOPS_PRESETS[] = {
    {"Fat Bass", "OCT1=16' WAV1=Saw OCT2=16' WAV2=Sqr DET2=8 OCT3=32' WAV3=Saw DET3=-6 LV2=110 LV3=70 NOIS=0 MOD=0 CUT=36 EMPH=45 "
                 "CONT=80 KTRK=1/3 FATK=0 FDCY=55 FSUS=30 GLID=0 A=0 D=45 S=80 R=0"},
    {"Lead", "OCT1=8' WAV1=Saw OCT2=8' WAV2=Saw DET2=9 OCT3=4' WAV3=Sqr DET3=-4 LV2=110 LV3=45 NOIS=0 MOD=0 CUT=58 EMPH=60 "
             "CONT=55 KTRK=2/3 FATK=12 FDCY=60 FSUS=70 GLID=40 A=2 D=50 S=90 R=20"},
    {"Soft Pad", "OCT1=8' WAV1=Tri OCT2=8' WAV2=Saw DET2=12 OCT3=16' WAV3=Tri DET3=-10 LV2=90 LV3=80 NOIS=-15 MOD=0 CUT=42 "
                 "EMPH=20 CONT=40 KTRK=1/3 FATK=100 FDCY=100 FSUS=80 GLID=0 A=85 D=70 S=85 R=60"},
    {"Brass", "OCT1=8' WAV1=Saw OCT2=8' WAV2=Saw DET2=6 OCT3=16' WAV3=Saw DET3=3 LV2=100 LV3=40 NOIS=0 MOD=0 CUT=34 EMPH=25 "
              "CONT=75 KTRK=2/3 FATK=65 FDCY=70 FSUS=60 GLID=0 A=40 D=55 S=90 R=30"},
    {"Sub", "OCT1=16' WAV1=Tri OCT2=16' WAV2=Sqr DET2=0 LV2=35 LV3=0 NOIS=0 MOD=0 CUT=30 EMPH=10 CONT=30 KTRK=Full FATK=0 FDCY=50 "
            "FSUS=60 GLID=0 A=0 D=50 S=100 R=10"},
    {"Pluck", "OCT1=8' WAV1=Sqr OCT2=4' WAV2=Saw DET2=4 LV2=60 LV3=0 NOIS=0 MOD=0 CUT=40 EMPH=50 CONT=85 KTRK=2/3 FATK=0 FDCY=40 "
              "FSUS=0 GLID=0 A=0 D=60 S=0 R=40"},
    {"Wobble", "OCT1=16' WAV1=Saw OCT2=16' WAV2=Sqr DET2=5 OCT3=Lo WAV3=Tri DET3=10 LV2=80 LV3=0 NOIS=0 MOD=40 CUT=40 EMPH=60 "
               "CONT=20 KTRK=1/3 FATK=0 FDCY=70 FSUS=100 GLID=0 A=0 D=50 S=100 R=10"},
    {"Whistle", "OCT1=4' WAV1=Tri OCT3=Lo WAV3=Tri DET3=18 LV2=0 LV3=0 NOIS=-8 MOD=-10 CUT=62 EMPH=40 CONT=10 KTRK=Full FATK=30 "
                "FDCY=60 FSUS=90 GLID=10 A=20 D=50 S=90 R=30"},
};
#endif
