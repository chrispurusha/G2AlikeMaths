/*
 * The G2Alike application.
 *
 * Copyright (C) 2026 Chris Turner <chris_purusha@icloud.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

// Notes: G2Alike Docs/sound-engine-notes.md §238 - how many of the voices a patch asks for the G2 assigns it.
// Included by soundEngine.c alone.

#ifndef __VOICE_BUDGET_H__
#define __VOICE_BUDGET_H__

#define BUDGET_DSPS           (8u)       // a G2 with the DSP expansion; one without has 4
#define BUDGET_CYCLES         (1371.0)   // one DSP, per 96 kHz sample
#define BUDGET_FAST_WORDS     (128.0)    // one DSP's fast memory
#define BUDGET_FAST_SHARED    (3.0)      // words the voices on one DSP have in common

// What a voice's modules share: one copy a voice however many modules read it
typedef enum {
    eShareNone,
    eSharePitch,        // the oscillators' pitch tables
    eShareFilter,
    eShareLfo,          // holds the two above as well
    eShareKey,          // what the Keyboard puts out
    eShareDevice,       // and the Device module
    eShareGate,
    eShareScaler,
    eShareMaster,
    eShareOperator
} tShare;

typedef struct {
    uint16_t type;
    uint16_t audio;         // cycles every sample
    uint16_t control;       // cycles spread over a 24 kHz tick
    uint16_t audioUp;       // the same two, up-rated
    uint16_t controlUp;
    uint16_t fast;          // fast-memory words of its own
    uint16_t share;         // tShare - the words it has in common with others of its kind
} tModuleLoad;

typedef struct {
    uint16_t type;
    uint16_t input;
    uint16_t audio;         // cycles more with this input cabled
    uint16_t control;
} tInputLoad;

// *INDENT-OFF*
static const tModuleLoad kModuleLoad[] = {
    {moduleTypeKeyboard,      0,   0,   0,   0,  0, eShareKey},
    {moduleType4toOut,        2,   0,   2,   0,  0, eShareNone},
    {moduleType2toOut,       23,   0,  23,   0,  0, eShareNone},
    {moduleTypeInvert,        0,  10,  10,   0,  2, eShareNone},
    {moduleTypeOscB,         66,   8,  74,   0,  1, eSharePitch},
    {moduleTypeOscShpB,      91,   8,  99,   0,  1, eSharePitch},
    {moduleTypeOscC,         22,   8,  30,   0,  1, eSharePitch},
    {moduleTypeReverb,      387,   0, 387,   0,  2, eShareNone},
    {moduleTypeOscString,   221,   8, 229,   0,  1, eSharePitch},
    {moduleTypeSw8to1,        0,  15,  15,   0,  2, eShareNone},
    {moduleTypeValSw1to2,     0,  12,  12,   0,  2, eShareNone},
    {moduleTypeXtoFade,       0,  14,  14,   0,  1, eShareNone},
    {moduleTypeMix4to1B,      0,   7,   7,   0,  1, eShareNone},
    {moduleTypeEnvADSR,       0,  37,   0,  37,  1, eShareGate},
    {moduleTypeMux1to8,       0,  52,  14,  38,  8, eShareNone},
    {moduleTypePartQuant,     0,  18,  18,   0,  1, eShareNone},
    {moduleTypeModADSR,       0,  86,   0,  86,  1, eShareGate},
    {moduleTypeLfoC,          0,  38,   0,  38,  1, eShareLfo},
    {moduleTypeLfoShpA,       0, 259,   0, 259,  2, eShareLfo},
    {moduleTypeLfoA,          0, 104,   0, 104,  1, eShareLfo},
    {moduleTypeOscMaster,     0,   8,   0,   8,  1, eShareMaster},
    {moduleTypeSaturate,      0,  43,  43,   0,  1, eShareNone},
    {moduleTypeMetNoise,     87,  29, 116,   0,  2, eShareNone},
    {moduleTypeDevice,        0,   0,   0,   0,  0, eShareDevice},
    {moduleTypeNoise,        13,   0,  13,   0,  1, eShareNone},
    {moduleTypeEq2Band,      35,   0,  35,   0,  1, eShareNone},
    {moduleTypeEq3band,      58,   0,  58,   0,  1, eShareNone},
    {moduleTypeShpExp,        0,  26,  26,   0,  1, eShareNone},
    {moduleTypeDriver,       16,   0,  16,   0,  1, eShareNone},
    {moduleTypeSwOnOffM,      0,   5,   5,   0,  2, eShareNone},
    {moduleTypePulse,         0,  43,  43,   0,  1, eShareNone},
    {moduleTypeMix8to1B,      0,   7,   7,   0,  1, eShareNone},
    {moduleTypeEnvH,          0,  14,   0,  14,  1, eShareNone},
    {moduleTypeDelay,         0,  42,  42,   0,  1, eShareNone},
    {moduleTypeConstant,      0,   0,   0,   0,  1, eShareNone},
    {moduleTypeLevMult,       0,   5,   5,   0,  1, eShareNone},
    {moduleTypeFltVoice,     43,  67,  43,  67,  1, eShareNone},
    {moduleTypeEnvAHD,        0,  55,   0,  55,  1, eShareGate},
    {moduleTypePan,           0,  14,  14,   0,  2, eShareNone},
    {moduleTypeMixStereo,     0,  43,  43,   0,  2, eShareNone},
    {moduleTypeFltMulti,     30,  16,  46,   0,  3, eShareFilter},
    {moduleTypeConstSwT,      0,   4,   4,   0,  1, eShareNone},
    {moduleTypeFltNord,      39,  23,  62,   0,  1, eShareFilter},
    {moduleTypeEnvMulti,      0,  55,   0,  55,  1, eShareGate},
    {moduleTypeSandH,         0,  10,  10,   0,  1, eShareNone},
    {moduleTypeFltStatic,    19,   0,  19,   0,  1, eShareFilter},
    {moduleTypeEnvD,          0,  15,   0,  15,  1, eShareNone},
    {moduleTypeResonator,   219,   8, 227,   0,  7, eSharePitch},
    {moduleTypeAutomate,      0,   1,   0,   1,  0, eShareNone},
    {moduleTypeDrumSynth,    72, 101,  72, 101,  2, eShareNone},
    {moduleTypeCompLev,       0,   5,   5,   0,  1, eShareNone},
    {moduleTypeMux8to1X,     15,  57,  15,  57,  1, eShareNone},
    {moduleTypeClip,          0,  13,  13,   0,  1, eShareNone},
    {moduleTypeOverdrive,     0,  96,  70,  26,  1, eShareNone},
    {moduleTypeScratch,     112,  43, 112,  43,  1, eShareNone},
    {moduleTypeGate,          0,  20,  20,   0,  2, eShareNone},
    {moduleTypeMix2to1B,      0,   6,   6,   0,  1, eShareNone},
    {moduleTypeClkGen,        0,  68,   0,  68,  4, eShareNone},
    {moduleTypeClkDiv,        0,  19,  19,   0,  1, eShareNone},
    {moduleTypeEnvFollow,     0,  17,  17,   0,  1, eShareNone},
    {moduleTypeNoteScaler,    0,   4,   4,   0,  1, eShareNone},
    {moduleTypeWaveWrap,      0,  48,  48,   0,  1, eShareNone},
    {moduleTypeNoteQuant,     0,  13,  13,   0,  1, eShareNone},
    {moduleTypeSwOnOffT,      0,   5,   5,   0,  2, eShareNone},
    {moduleTypeSw1to8,        0,  16,  16,   0,  9, eShareNone},
    {moduleTypeSw4to1,        0,  10,  10,   0,  2, eShareNone},
    {moduleTypeLevAmp,        0,   5,   5,   0,  1, eShareNone},
    {moduleTypeRect,          0,   7,   7,   0,  1, eShareNone},
    {moduleTypeShpStatic,     0,  16,  16,   0,  1, eShareNone},
    {moduleTypeEnvADR,        0,  41,   0,  41,  2, eShareGate},
    {moduleTypeWindSw,        0,  11,  11,   0,  2, eShareNone},
    {moduleType8Counter,      0,  34,  34,   0,  8, eShareNone},
    {moduleTypeFltLP,         8,   9,  17,   0,  1, eShareFilter},
    {moduleTypeSw1to4,        0,   9,   9,   0,  5, eShareNone},
    {moduleTypeFlanger,      43,  14,  43,  14,  2, eShareNone},
    {moduleTypeSw1to2,        0,   7,   7,   0,  3, eShareNone},
    {moduleTypeFlipFlop,      0,  17,  17,   0,  2, eShareNone},
    {moduleTypeFltClassic,   34,  26,  60,   0,  1, eShareFilter},
    {moduleTypeStChorus,     60,  53,  60,  53,  2, eShareNone},
    {moduleTypeOscD,         22,   8,  30,   0,  1, eSharePitch},
    {moduleTypeOscA,         51,   8,  59,   0,  1, eSharePitch},
    {moduleTypeFreqShift,   110,  16, 110,  16,  4, eShareNone},
    {moduleTypeSw2to1,        0,   6,   6,   0,  2, eShareNone},
    {moduleTypeFltPhase,    102,  33, 135,   0,  1, eShareFilter},
    {moduleTypeEqPeak,       34,   0,  34,   0,  1, eShareNone},
    {moduleTypeValSw2to1,     0,   9,   9,   0,  1, eShareNone},
    {moduleTypeOscNoise,     77,  37, 114,   0,  1, eSharePitch},
    {moduleTypeVocoder,      98, 1156,  98, 1156, 33, eShareNone},
    {moduleTypeLevAdd,        0,   4,   4,   0,  1, eShareNone},
    {moduleTypeFade1to2,      0,  10,  10,   0,  2, eShareNone},
    {moduleTypeFade2to1,      0,   9,   9,   0,  1, eShareNone},
    {moduleTypeLevScaler,     0,  23,   0,  23,  1, eShareScaler},
    {moduleTypeMix8to1A,      0,   7,   7,   0,  1, eShareNone},
    {moduleTypeLevMod,        0,  15,  15,   0,  1, eShareNone},
    {moduleTypeDigitizer,     0,  29,  29,   0,  1, eShareNone},
    {moduleTypeEnvADDSR,      0,  55,   0,  55,  1, eShareGate},
    {moduleTypeSeqNote,       0,  72,  72,   0,  3, eShareNone},
    {moduleTypeMix4to1C,      0,   7,   7,   0,  1, eShareNone},
    {moduleTypeMux8to1,      15,  38,  15,  38,  1, eShareNone},
    {moduleTypeWahWah,       34,   0,  34,   0,  1, eShareNone},
    {moduleTypeName,          0,   0,   0,   0,  0, eShareNone},
    {moduleTypeFxtoIn,       19,   0,  19,   0,  2, eShareNone},
    {moduleTypeMinMax,        0,   7,   7,   0,  2, eShareNone},
    {moduleTypeBinCounter,    0,  36,  36,   0,  8, eShareNone},
    {moduleTypeADConv,        0,  31,  31,   0,  8, eShareNone},
    {moduleTypeDAConv,        0,  29,  29,   0,  1, eShareNone},
    {moduleTypeFltHP,        12,  13,  25,   0,  1, eShareFilter},
    {moduleTypeTandH,         0,   7,   7,   0,  1, eShareNone},
    {moduleTypeMix4to1S,      0,  13,  13,   0,  2, eShareNone},
    {moduleTypeCtrlSend,      0,   0,   0,   0,  0, eShareNone},
    {moduleTypePCSend,        0,   0,   0,   0,  0, eShareNone},
    {moduleTypeNoteSend,      0,  26,   0,  26,  0, eShareNone},
    {moduleTypeSeqEvent,      0,  72,  72,   0,  3, eShareNone},
    {moduleTypeSeqVal,        0,  72,  72,   0,  3, eShareNone},
    {moduleTypeSeqLev,        0,  72,  72,   0,  3, eShareNone},
    {moduleTypeCtrlRcv,       0,   4,   0,   4,  2, eShareNone},
    {moduleTypeNoteRcv,       0,   5,   0,   5,  3, eShareNone},
    {moduleTypeNoteZone,      0,   1,   0,   1,  0, eShareNone},
    {moduleTypeCompress,     65,   0,  65,   0,  2, eShareNone},
    {moduleTypeKeyQuant,      0,  42,   0,  42,  1, eShareNone},
    {moduleTypeSeqCtr,        0,  39,  39,   0,  2, eShareNone},
    {moduleTypeNoteDet,       0,   5,   0,   5,  3, eShareNone},
    {moduleTypeLevConv,       0,   5,   5,   0,  1, eShareNone},
    {moduleTypeGlide,         0,  18,  18,   0,  1, eShareNone},
    {moduleTypeCompSig,       0,   6,   6,   0,  1, eShareNone},
    {moduleTypeZeroCnt,       0,  29,  13,  16,  1, eShareNone},
    {moduleTypeMixFader,      0,   7,   7,   0,  1, eShareNone},
    {moduleTypeFltComb,     121,   8, 129,   0,  1, eShareFilter},
    {moduleTypeOscShpA,     160,   8, 168,   0,  1, eSharePitch},
    {moduleTypeOscDual,     125,   8, 133,   0,  1, eSharePitch},
    {moduleTypeDXRouter,     31,   0,  31,   0,  7, eShareNone},
    {moduleTypePShift,      112,  58, 112,  58,  1, eShareNone},
    {moduleTypeModAHD,        0,  61,   0,  61,  1, eShareGate},
    {moduleType2toIn,        19,   0,  19,   0,  2, eShareNone},
    {moduleType4toIn,        38,   0,  38,   0,  4, eShareNone},
    {moduleTypeDlySingleA,   44,   0,  44,   0,  1, eShareNone},
    {moduleTypeDlySingleB,   44,   0,  44,   0,  1, eShareNone},
    {moduleTypeDelayDual,    63,   0,  63,   0,  2, eShareNone},
    {moduleTypeDelayQuad,   107,   0, 107,   0,  5, eShareNone},
    {moduleTypeDelayA,       85,   0,  85,   0,  1, eShareNone},
    {moduleTypeDelayB,       85,   0,  85,   0,  1, eShareNone},
    {moduleTypeDlyClock,     47,   0,  47,   0,  1, eShareNone},
    {moduleTypeDlyShiftReg,   0,  40,  40,   0,  8, eShareNone},
    {moduleTypeOperator,     26, 119,  26, 119,  1, eShareOperator},
    {moduleTypeDlyEight,    105,   0, 105,   0,  8, eShareNone},
    {moduleTypeDlyStereo,   176,   0, 176,   0,  4, eShareNone},
    {moduleTypeOscPM,        22,   8,  30,   0,  1, eSharePitch},
    {moduleTypeMix1to1A,      0,   5,   5,   0,  1, eShareNone},
    {moduleTypeMix1to1S,      0,   8,   8,   0,  2, eShareNone},
    {moduleTypeSw1to2M,       0,   7,   7,   0,  3, eShareNone},
    {moduleTypeSw2to1M,       0,   6,   6,   0,  2, eShareNone},
    {moduleTypeConstSwM,      0,   4,   4,   0,  1, eShareNone},
    {moduleTypeNoiseGate,    23,  42,  28,  37,  3, eShareNone},
    {moduleTypeLfoB,          0, 141,   0, 141,  2, eShareLfo},
    {moduleTypePhaser,       56,  45,  56,  45,  1, eShareNone},
    {moduleTypeMix4to1A,      0,   7,   7,   0,  1, eShareNone},
    {moduleTypeMix2to1A,      0,   6,   6,   0,  1, eShareNone},
    {moduleTypeModAmt,        0,   9,   9,   0,  1, eShareNone},
    {moduleTypeOscPerc,      36,   8,  44,   0,  1, eSharePitch},
    {moduleTypeStatus,        0,   9,   0,   9,  3, eShareNone},
    {moduleTypePitchTrack,    0, 122, 106,  16,  4, eShareNone},
    {moduleTypeMonoKey,       0,   0,   0,   0,  0, eShareDevice},
    {moduleTypeRandomA,       0, 106,   0, 106,  1, eShareLfo},
    {moduleTypeRed2Blue,      0,   2,   0,   2,  1, eShareNone},
    {moduleTypeRandomB,       0, 106,   0, 106,  1, eShareLfo},
    {moduleTypeBlue2Red,      9,   0,   9,   0,  1, eShareNone},
    {moduleTypeRndClkA,       0,  74,  74,   0,  1, eShareNone},
    {moduleTypeRndTrig,       0,  66,  66,   0,  1, eShareNone},
    {moduleTypeRndClkB,       0,  74,  74,   0,  1, eShareNone},
    {moduleTypeRndPattern,    0,  99,  99,   0,  1, eShareNone},
    {moduleTypeSampler,       0,   0,   0,   0,  0, eShareNone},
};

static const tInputLoad  kInputLoad[] = {
    {moduleType4toOut,       0,  22,   0},
    {moduleType4toOut,       1,  22,   0},
    {moduleType4toOut,       2,  22,   0},
    {moduleType4toOut,       3,  22,   0},
    {moduleTypeOscB,         0,   0,  19},
    {moduleTypeOscB,         1,   0,  19},
    {moduleTypeOscB,         2,  11,   0},
    {moduleTypeOscB,         3,  13,   0},
    {moduleTypeOscB,         4,   0,   8},
    {moduleTypeOscShpB,      0,   0,  19},
    {moduleTypeOscShpB,      1,   0,  19},
    {moduleTypeOscShpB,      2,  11,   0},
    {moduleTypeOscShpB,      3,  13,   0},
    {moduleTypeOscShpB,      4,   0,   8},
    {moduleTypeOscC,         0,   0,  19},
    {moduleTypeOscC,         1,  11,   0},
    {moduleTypeOscC,         2,  13,   0},
    {moduleTypeOscC,         3,   0,  19},
    {moduleTypeOscString,    1,   0,  19},
    {moduleTypeOscString,    2,   0,  19},
    {moduleTypeMix4to1B,     0,   0,   3},
    {moduleTypeMix4to1B,     1,   0,   3},
    {moduleTypeMix4to1B,     2,   0,   3},
    {moduleTypeMix4to1B,     3,   0,   3},
    {moduleTypeEnvADSR,      0,   0,   5},
    {moduleTypeModADSR,      5,   0,   5},
    {moduleTypeLfoC,         0,   0,  20},
    {moduleTypeLfoShpA,      0,   0,  20},
    {moduleTypeLfoShpA,      1,   0,  20},
    {moduleTypeLfoA,         0,   0,  20},
    {moduleTypeLfoA,         1,   0,  20},
    {moduleTypeMix8to1B,     0,   0,   3},
    {moduleTypeMix8to1B,     1,   0,   3},
    {moduleTypeMix8to1B,     2,   0,   3},
    {moduleTypeMix8to1B,     3,   0,   3},
    {moduleTypeMix8to1B,     4,   0,   3},
    {moduleTypeMix8to1B,     5,   0,   3},
    {moduleTypeMix8to1B,     6,   0,   3},
    {moduleTypeMix8to1B,     7,   0,   3},
    {moduleTypeEnvH,         2,   5,   0},
    {moduleTypeEnvAHD,       2,   0,   5},
    {moduleTypeFltMulti,     1,   0,  20},
    {moduleTypeFltMulti,     2,   0,  20},
    {moduleTypeFltNord,      1,   0,  20},
    {moduleTypeFltNord,      2,   0,  20},
    {moduleTypeFltNord,      3,   0,   7},
    {moduleTypeEnvMulti,     1,   0,   5},
    {moduleTypeEnvD,         2,   5,   0},
    {moduleTypeResonator,    1,   0,  19},
    {moduleTypeResonator,    2,   0,  19},
    {moduleTypeAutomate,     0,   0,   8},
    {moduleTypeEnvADR,       1,   0,   5},
    {moduleTypeFltLP,        1,   0,  20},
    {moduleTypeFltClassic,   1,   0,  20},
    {moduleTypeFltClassic,   2,   0,  20},
    {moduleTypeOscD,         0,   0,  19},
    {moduleTypeOscA,         0,   0,  19},
    {moduleTypeOscA,         1,   0,  19},
    {moduleTypeOscNoise,     0,   0,  19},
    {moduleTypeOscNoise,     1,   0,  19},
    {moduleTypeLevScaler,    1,   0,   5},
    {moduleTypeMix8to1A,     0,   0,   3},
    {moduleTypeMix8to1A,     1,   0,   3},
    {moduleTypeMix8to1A,     2,   0,   3},
    {moduleTypeMix8to1A,     3,   0,   3},
    {moduleTypeMix8to1A,     4,   0,   3},
    {moduleTypeMix8to1A,     5,   0,   3},
    {moduleTypeMix8to1A,     6,   0,   3},
    {moduleTypeMix8to1A,     7,   0,   3},
    {moduleTypeEnvADDSR,     2,   0,   5},
    {moduleTypeSeqNote,      6,   0,  35},
    {moduleTypeSeqNote,      7,   0,  35},
    {moduleTypeMix4to1C,     0,   0,   3},
    {moduleTypeMix4to1C,     1,   0,   3},
    {moduleTypeMix4to1C,     2,   0,   3},
    {moduleTypeMix4to1C,     3,   0,   3},
    {moduleTypeFltHP,        1,   0,  20},
    {moduleTypeMix4to1S,     0,   0,   3},
    {moduleTypeMix4to1S,     1,   0,   3},
    {moduleTypeMix4to1S,     2,   0,   3},
    {moduleTypeMix4to1S,     3,   0,   3},
    {moduleTypeMix4to1S,     4,   0,   3},
    {moduleTypeMix4to1S,     5,   0,   3},
    {moduleTypeMix4to1S,     6,   0,   3},
    {moduleTypeMix4to1S,     7,   0,   3},
    {moduleTypeCtrlSend,     0,   0,  22},
    {moduleTypeCtrlSend,     1,   0,  22},
    {moduleTypePCSend,       0,   0,  22},
    {moduleTypePCSend,       1,   0,  22},
    {moduleTypeGlide,        1,   0,   3},
    {moduleTypeMixFader,     0,   0,   3},
    {moduleTypeMixFader,     1,   0,   3},
    {moduleTypeMixFader,     2,   0,   3},
    {moduleTypeMixFader,     3,   0,   3},
    {moduleTypeMixFader,     4,   0,   3},
    {moduleTypeMixFader,     5,   0,   3},
    {moduleTypeMixFader,     6,   0,   3},
    {moduleTypeMixFader,     7,   0,   3},
    {moduleTypeFltComb,      1,   0,  19},
    {moduleTypeFltComb,      2,   0,  19},
    {moduleTypeOscShpA,      0,   0,  19},
    {moduleTypeOscShpA,      1,   0,  19},
    {moduleTypeOscShpA,      2,  11,   0},
    {moduleTypeOscShpA,      3,  13,   0},
    {moduleTypeOscShpA,      4,   0,   8},
    {moduleTypeOscDual,      0,   0,  19},
    {moduleTypeOscDual,      1,   0,  19},
    {moduleTypeOscDual,      2,  11,   0},
    {moduleTypeModAHD,       4,   0,   5},
    {moduleTypeDlySingleB,   1,  22,   0},
    {moduleTypeDelayDual,    1,  22,   0},
    {moduleTypeDelayDual,    2,  22,   0},
    {moduleTypeDelayQuad,    1,  22,   0},
    {moduleTypeDelayQuad,    2,  22,   0},
    {moduleTypeDelayQuad,    3,  22,   0},
    {moduleTypeDelayQuad,    4,  22,   0},
    {moduleTypeDelayB,       1,   0,  26},
    {moduleTypeDelayB,       2,   0,  26},
    {moduleTypeOperator,     2,   0,   5},
    {moduleTypeOperator,     6,   0,  19},
    {moduleTypeOscPM,        0,   0,  19},
    {moduleTypeOscPM,        1,  13,   0},
    {moduleTypeOscPM,        2,   9,   0},
    {moduleTypeOscPM,        3,   0,  19},
    {moduleTypeLfoB,         0,   0,  20},
    {moduleTypeLfoB,         1,   0,  20},
    {moduleTypeOscPerc,      0,   0,  19},
    {moduleTypeOscPerc,      1,   0,  19},
    {moduleTypeRandomA,      0,   0,  20},
    {moduleTypeRandomB,      0,   0,  20},
    {moduleTypeRandomB,      1,   0,  20},
    {moduleTypeRndClkA,      1,   0,  18},
    {moduleTypeRndClkA,      2,   0,  18},
    {moduleTypeRndTrig,      1,   0,  18},
    {moduleTypeRndTrig,      2,   0,  18},
    {moduleTypeRndClkB,      1,   0,  18},
    {moduleTypeRndClkB,      2,   0,  18},
    {moduleTypeRndClkB,      3,   0,  32},
};
// *INDENT-ON*

typedef struct {
    double cycles;
    double fast;
} tAreaLoad;

static double budget_shared_words(uint32_t shares, uint32_t oscillators) {
#define SHARES(kind)    ((shares & (1u << (kind))) != 0u)
    double words = SHARES(eShareLfo) ? 9.0 : (SHARES(eShareFilter) ? 5.0 : (SHARES(eSharePitch) ? 2.0 : 0.0));
    double key   = SHARES(eShareDevice) ? 7.0 : (SHARES(eShareKey) ? 6.0 : 0.0);

    words += key + (SHARES(eShareGate) ? 1.0 : 0.0) + (SHARES(eShareScaler) ? 1.0 : 0.0) + (SHARES(eShareMaster) ? 1.0 : 0.0);
    words += (SHARES(eShareOperator) && (key == 0.0)) ? 3.0 : 0.0;
#undef SHARES
    return words + fmin(3.0, 0.5 * oscillators);
}

static tAreaLoad budget_area_load(uint32_t slot, uint32_t location) {
    tAreaLoad load                    = {0.0, 0.0};
    uint32_t  cabled[MAX_NUM_MODULES] = {0};
    uint32_t  shares                  = 0u;
    uint32_t  oscillators             = 0u;

    for (uint32_t i = 0; i < MAX_NUM_CABLES; i++) {
        const tCable * cable = get_cable_slot(slot, location, i);

        if ((cable != NULL) && (cable->active == true) && (cable->key.moduleToIndex < MAX_NUM_MODULES) && (cable->key.connectorToIoCount < 32u)) {
            cabled[cable->key.moduleToIndex] |= 1u << cable->key.connectorToIoCount;
        }
    }

    for (uint32_t i = 0; i < MAX_NUM_MODULES; i++) {
        const tModule * module = get_module_slot(slot, location, i);

        if ((module == NULL) || (module->active == false)) {
            continue;
        }
        bool            up     = (module->upRate != 0u);

        for (uint32_t k = 0; k < (sizeof(kModuleLoad) / sizeof(kModuleLoad[0])); k++) {
            if (kModuleLoad[k].type == (uint16_t)module->type) {
                load.cycles += up ? (kModuleLoad[k].audioUp + (0.25 * kModuleLoad[k].controlUp)) : (kModuleLoad[k].audio + (0.25 * kModuleLoad[k].control));
                load.fast   += kModuleLoad[k].fast;
                shares      |= 1u << kModuleLoad[k].share;
                oscillators += (kModuleLoad[k].share == eSharePitch) ? 1u : 0u;
                break;
            }
        }

        for (uint32_t k = 0; (cabled[i] != 0u) && (k < (sizeof(kInputLoad) / sizeof(kInputLoad[0]))); k++) {
            if ((kInputLoad[k].type == (uint16_t)module->type) && ((cabled[i] & (1u << kInputLoad[k].input)) != 0u)) {
                load.cycles += kInputLoad[k].audio + ((up ? 1.0 : 0.25) * kInputLoad[k].control);
            }
        }
    }

    load.fast += budget_shared_words(shares, oscillators);
    return load;
}

static uint32_t budget_fit(const tAreaLoad * voice, double cycles, double fast) {
    double byCycles = cycles / fmax(voice->cycles, 1.0);
    double byFast   = (fast - BUDGET_FAST_SHARED) / fmax(voice->fast - BUDGET_FAST_SHARED, 0.5);
    double fit      = fmin(byCycles, byFast);

    return (fit < 1.0) ? 0u : (uint32_t)fmin(fit, 32.0);
}

// notes §238 - as many voices on each DSP as fit, the FX area taking its share of one
static uint32_t budget_assigned_voices(uint32_t slot, uint32_t asked) {
    tAreaLoad voice    = budget_area_load(slot, (uint32_t)locationVa);
    tAreaLoad fx       = budget_area_load(slot, (uint32_t)locationFx);
    uint32_t  assigned = ((BUDGET_DSPS - 1u) * budget_fit(&voice, BUDGET_CYCLES, BUDGET_FAST_WORDS))
                         + budget_fit(&voice, BUDGET_CYCLES - fx.cycles, BUDGET_FAST_WORDS - fx.fast);

    assigned = (assigned < 1u) ? 1u : assigned;
    return (assigned < asked) ? assigned : asked;
}

#endif // __VOICE_BUDGET_H__
