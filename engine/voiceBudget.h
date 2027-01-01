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
#define BUDGET_X_WORDS        (4336.0)   // one DSP's other memories, notes §255
#define BUDGET_Y_WORDS        (2992.0)
#define BUDGET_P_WORDS        (6498.0)
#define BUDGET_LINE_WORDS     (260096.0) // delay lines and reverbs
#define BUDGET_LINKS          (256.0)

// What a voice's modules share: one copy a voice however many modules read it
typedef enum {
    eShareNone,
    eSharePitch,        // the oscillators' pitch tables
    eShareFilter,
    eShareLfo,          // holds the two above as well
    eShareKey,          // what the Keyboard puts out
    eShareDevice,       // and the Device module
    eShareMonoKey,
    eShareGate,
    eShareScaler,
    eShareMaster,
    eShareOperator      // the pitch tables and the gate
} tShare;

typedef struct {
    uint16_t type;
    uint16_t audio;         // cycles every sample
    uint16_t control;       // cycles spread over a 24 kHz tick
    uint16_t audioUp;       // the same two, up-rated
    uint16_t controlUp;
    uint16_t fast;          // fast-memory words of its own
    uint16_t x;
    uint16_t y;
    uint16_t p;             // its program
    uint16_t links;
    uint32_t line;          // delay memory
    uint16_t share;         // tShare - the words it has in common with others of its kind
} tModuleLoad;

typedef struct {
    uint16_t type;
    uint16_t input;
    uint16_t partner;       // the input it shares that with, paid once for the two; itself when none
    int16_t  audio;         // cycles more with this input cabled
    int16_t  control;
    int16_t  audioUp;       // the same two, up-rated
    int16_t  controlUp;
    int16_t  fast;
    int16_t  x;
    int16_t  y;
    int16_t  p;
} tInputLoad;

typedef struct {
    uint16_t type;
    uint16_t mode;          // the module's type or range as set
    int16_t  audio;         // what that adds to the figures above
    int16_t  control;
    int16_t  x;
    int16_t  y;
    int16_t  p;
    int32_t  line;
} tModeLoad;

// *INDENT-OFF*
static const tModuleLoad kModuleLoad[] = {
    {moduleTypeKeyboard,      0,    0,   0,    0,  0,   0,   0,    0,  0,     0, eShareKey},
    {moduleType4toOut,        2,    0,   2,    0,  0,   0,   0,    2,  0,     0, eShareNone},
    {moduleType2toOut,       23,    0,  23,    0,  0,   3,   3,   23,  0,     0, eShareNone},
    {moduleTypeInvert,        0,   10,  10,    0,  2,   2,   0,   10,  0,     0, eShareNone},
    {moduleTypeOscB,         66,    8,  74,    0,  1,   9,   6,  186,  0,     0, eSharePitch},
    {moduleTypeOscShpB,      91,    8,  99,    0,  1,   9,   6,   97,  0,     0, eSharePitch},
    {moduleTypeOscC,         22,    8,  30,    0,  1,   9,   6,   30,  0,     0, eSharePitch},
    {moduleTypeReverb,      387,    0, 387,    0,  2,  63,  12,  194,  3, 65536, eShareNone},
    {moduleTypeOscString,   221,    8, 229,    0,  1,   9,  13,  150,  0, 16000, eSharePitch},
    {moduleTypeSw8to1,        0,   15,  15,    0,  2,   5,   4,   15,  0,     0, eShareNone},
    {moduleTypeValSw1to2,     0,   12,  12,    0,  2,   1,   3,   12,  0,     0, eShareNone},
    {moduleTypeXtoFade,       0,   14,  14,    0,  1,   2,   1,   14,  0,     0, eShareNone},
    {moduleTypeMix4to1B,      0,    7,   7,    0,  1,   0,   1,    7,  0,     0, eShareNone},
    {moduleTypeEnvADSR,       0,   37,   0,   37,  1,  18,   5,   37,  0,     0, eShareGate},
    {moduleTypeMux1to8,       0,   52,  14,   38,  8,  13,   7,   52,  0,     0, eShareNone},
    {moduleTypePartQuant,     0,   18,  18,    0,  1,   4,  32,   18,  0,     0, eShareNone},
    {moduleTypeModADSR,       0,   86,   0,   86,  1,  40,   2,   86,  0,     0, eShareGate},
    {moduleTypeLfoC,          0,   38,   0,   38,  1,   7,   4,   39,  0,     0, eShareLfo},
    {moduleTypeLfoShpA,       0,  259,   0,  259,  2,  13,  12,  361,  1,     0, eShareLfo},
    {moduleTypeLfoA,          0,  104,   0,  104,  1,   9,  10,  147,  1,     0, eShareLfo},
    {moduleTypeOscMaster,     0,    8,   0,    8,  1,   2,   2,    8,  0,     0, eShareMaster},
    {moduleTypeSaturate,      0,   43,  43,    0,  1,   2,   1,   43,  0,     0, eShareNone},
    {moduleTypeMetNoise,     87,   29, 116,    0,  2,  24,  16,  116,  0,     0, eShareNone},
    {moduleTypeDevice,        0,    0,   0,    0,  0,   0,   0,    0,  0,     0, eShareDevice},
    {moduleTypeNoise,        13,    0,  13,    0,  1,   4,   2,   13,  0,     0, eShareNone},
    {moduleTypeEq2Band,      35,    0,  35,    0,  1,   5,   3,   35,  4,     0, eShareNone},
    {moduleTypeEq3band,      58,    0,  58,    0,  1,   9,   5,   58,  7,     0, eShareNone},
    {moduleTypeShpExp,        0,   26,  26,    0,  1,   1,   2,   26,  0,     0, eShareNone},
    {moduleTypeDriver,       16,    0,  16,    0,  1,   1,   1,   16,  0,     0, eShareNone},
    {moduleTypeSwOnOffM,      0,    5,   5,    0,  2,   1,   0,    5,  0,     0, eShareNone},
    {moduleTypePulse,         0,   43,  43,    0,  1,   7,   6,   43,  0,     0, eShareNone},
    {moduleTypeMix8to1B,      0,    7,   7,    0,  1,   0,   1,    7,  0,     0, eShareNone},
    {moduleTypeEnvH,          0,   14,   0,   14,  1,   3,   3,   14,  0,     0, eShareNone},
    {moduleTypeDelay,         0,   42,  42,    0,  1,   7,   3,   42,  0,     0, eShareNone},
    {moduleTypeConstant,      0,    0,   0,    0,  1,   0,   0,    0,  0,     0, eShareNone},
    {moduleTypeLevMult,       0,    5,   5,    0,  1,   0,   0,    5,  0,     0, eShareNone},
    {moduleTypeFltVoice,     43,   67,  43,   67,  1,  28,  30,  110,  3,     0, eShareNone},
    {moduleTypeEnvAHD,        0,   55,   0,   55,  1,  29,   6,   55,  0,     0, eShareGate},
    {moduleTypePan,           0,   14,  14,    0,  2,   2,   1,   14,  0,     0, eShareNone},
    {moduleTypeMixStereo,     0,   43,  43,    0,  2,  14,  13,   43,  0,     0, eShareNone},
    {moduleTypeFltMulti,     30,   16,  46,    0,  3,   8,   6,   46,  3,     0, eShareFilter},
    {moduleTypeConstSwT,      0,    4,   4,    0,  1,   1,   0,    4,  0,     0, eShareNone},
    {moduleTypeFltNord,      39,   23,  62,    0,  1,  10,  12,   62,  3,     0, eShareFilter},
    {moduleTypeEnvMulti,      0,   55,   0,   55,  1,  36,   6,   55,  0,     0, eShareGate},
    {moduleTypeSandH,         0,   10,  10,    0,  1,   1,   1,   10,  0,     0, eShareNone},
    {moduleTypeFltStatic,    19,    0,  19,    0,  1,   4,   4,   19,  6,     0, eShareFilter},
    {moduleTypeEnvD,          0,   15,   0,   15,  1,   5,   1,   15,  0,     0, eShareNone},
    {moduleTypeResonator,   219,    8, 227,    0,  7,  13,  23,  184,  0, 65542, eSharePitch},
    {moduleTypeAutomate,      0,    1,   0,    1,  0,   1,   0,    1,  1,     0, eShareNone},
    {moduleTypeDrumSynth,    72,  101,  72,  101,  2,  35,  26,  173,  0,     0, eShareNone},
    {moduleTypeCompLev,       0,    5,   5,    0,  1,   1,   1,    5,  0,     0, eShareNone},
    {moduleTypeMux8to1X,     15,   57,  15,   57,  1,  14,   8,   72,  0,     0, eShareNone},
    {moduleTypeClip,          0,   13,  13,    0,  1,   1,   2,   13,  0,     0, eShareNone},
    {moduleTypeOverdrive,     0,   96,  70,   26,  1,  12,  11,   96,  0,     0, eShareNone},
    {moduleTypeScratch,     112,   43, 112,   43,  1,  21,  14,  121,  0,  9657, eShareNone},
    {moduleTypeGate,          0,   20,  20,    0,  2,   0,   2,   20,  0,     0, eShareNone},
    {moduleTypeMix2to1B,      0,    6,   6,    0,  1,   1,   1,    6,  1,     0, eShareNone},
    {moduleTypeClkGen,        0,   68,   0,   68,  4,  13,   9,   68,  0,     0, eShareNone},
    {moduleTypeClkDiv,        0,   19,  19,    0,  1,   5,   2,   19,  0,     0, eShareNone},
    {moduleTypeEnvFollow,     0,   17,  17,    0,  1,   3,   2,   17,  0,     0, eShareNone},
    {moduleTypeNoteScaler,    0,    4,   4,    0,  1,   1,   1,    4,  0,     0, eShareNone},
    {moduleTypeWaveWrap,      0,   48,  48,    0,  1,   1,   2,   47,  0,     0, eShareNone},
    {moduleTypeNoteQuant,     0,   13,  13,    0,  1,   2,   1,   13,  0,     0, eShareNone},
    {moduleTypeSwOnOffT,      0,    5,   5,    0,  2,   1,   0,    5,  0,     0, eShareNone},
    {moduleTypeSw1to8,        0,   16,  16,    0,  9,   5,   4,   16,  0,     0, eShareNone},
    {moduleTypeSw4to1,        0,   10,  10,    0,  2,   3,   2,   10,  0,     0, eShareNone},
    {moduleTypeLevAmp,        0,    5,   5,    0,  1,   1,   0,    5,  0,     0, eShareNone},
    {moduleTypeRect,          0,    7,   7,    0,  1,   0,   0,    7,  0,     0, eShareNone},
    {moduleTypeShpStatic,     0,   16,  16,    0,  1,   3,   1,   16,  0,     0, eShareNone},
    {moduleTypeEnvADR,        0,   41,   0,   41,  2,  14,   7,   41,  0,     0, eShareGate},
    {moduleTypeWindSw,        0,   11,  11,    0,  2,   2,   1,   11,  0,     0, eShareNone},
    {moduleType8Counter,      0,   34,  34,    0,  8,   9,   3,   34,  0,     0, eShareNone},
    {moduleTypeFltLP,         8,    9,  17,    0,  1,   3,   1,   17,  0,     0, eShareFilter},
    {moduleTypeSw1to4,        0,    9,   9,    0,  5,   3,   2,    9,  0,     0, eShareNone},
    {moduleTypeFlanger,      43,   14,  43,   14,  2, 521, 142,   57,  0,     0, eShareNone},
    {moduleTypeSw1to2,        0,    7,   7,    0,  3,   1,   0,    7,  0,     0, eShareNone},
    {moduleTypeFlipFlop,      0,   17,  17,    0,  2,   2,   2,   17,  0,     0, eShareNone},
    {moduleTypeFltClassic,   34,   26,  60,    0,  1,   8,   8,   59,  0,     0, eShareFilter},
    {moduleTypeStChorus,     60,   53,  60,   53,  2, 522, 158,  113,  0,     0, eShareNone},
    {moduleTypeOscD,         22,    8,  30,    0,  1,   9,   6,   30,  0,     0, eSharePitch},
    {moduleTypeOscA,         51,    8,  59,    0,  1,   9,   6,  133,  0,     0, eSharePitch},
    {moduleTypeFreqShift,   110,   16, 110,   16,  4,  19,  22,  126,  0,     0, eShareNone},
    {moduleTypeSw2to1,        0,    6,   6,    0,  2,   1,   0,    6,  0,     0, eShareNone},
    {moduleTypeFltPhase,    102,   33, 135,    0,  1,  15,  18,  135,  0,     0, eShareFilter},
    {moduleTypeEqPeak,       34,    0,  34,    0,  1,   5,   3,   34,  3,     0, eShareNone},
    {moduleTypeValSw2to1,     0,    9,   9,    0,  1,   2,   2,    9,  0,     0, eShareNone},
    {moduleTypeOscNoise,     77,   37, 114,    0,  1,  21,  20,  114, 12,     0, eSharePitch},
    {moduleTypeVocoder,      98, 1156,  98, 1156, 33, 350, 393, 1254,  0,     0, eShareNone},
    {moduleTypeLevAdd,        0,    4,   4,    0,  1,   1,   0,    4,  2,     0, eShareNone},
    {moduleTypeFade1to2,      0,   10,  10,    0,  2,   1,   2,   10,  0,     0, eShareNone},
    {moduleTypeFade2to1,      0,    9,   9,    0,  1,   1,   1,    9,  0,     0, eShareNone},
    {moduleTypeLevScaler,     0,   23,   0,   23,  1,   4,   3,   23,  0,     0, eShareScaler},
    {moduleTypeMix8to1A,      0,    7,   7,    0,  1,   0,   1,    7,  0,     0, eShareNone},
    {moduleTypeLevMod,        0,   15,  15,    0,  1,   1,   2,   15,  0,     0, eShareNone},
    {moduleTypeDigitizer,     0,   29,  29,    0,  1,   4,   5,   29,  0,     0, eShareNone},
    {moduleTypeEnvADDSR,      0,   55,   0,   55,  1,  36,   6,   55,  0,     0, eShareGate},
    {moduleTypeSeqNote,       0,   72,  72,    0,  3,  15,  44,   72,  5,     0, eShareNone},
    {moduleTypeMix4to1C,      0,    7,   7,    0,  1,   0,   1,    7,  0,     0, eShareNone},
    {moduleTypeMux8to1,      15,   38,  15,   38,  1,  13,   7,   53,  0,     0, eShareNone},
    {moduleTypeWahWah,       34,    0,  34,    0,  1,   6,   6,   34,  0,     0, eShareNone},
    {moduleTypeName,          0,    0,   0,    0,  0,   0,   0,    0,  0,     0, eShareNone},
    {moduleTypeFxtoIn,       19,    0,  19,    0,  2,   1,   4,   19,  2,     0, eShareNone},
    {moduleTypeMinMax,        0,    7,   7,    0,  2,   0,   0,    7,  0,     0, eShareNone},
    {moduleTypeBinCounter,    0,   36,  36,    0,  8,   2,   3,   36,  0,     0, eShareNone},
    {moduleTypeADConv,        0,   31,  31,    0,  8,   1,   1,   31,  0,     0, eShareNone},
    {moduleTypeDAConv,        0,   29,  29,    0,  1,   1,   0,   29,  0,     0, eShareNone},
    {moduleTypeFltHP,        12,   13,  25,    0,  1,   5,   1,   25,  0,     0, eShareFilter},
    {moduleTypeTandH,         0,    7,   7,    0,  1,   1,   0,    7,  0,     0, eShareNone},
    {moduleTypeMix4to1S,      0,   13,  13,    0,  2,   0,   2,   13,  0,     0, eShareNone},
    {moduleTypeCtrlSend,      0,    0,   0,    0,  0,   0,   0,    0,  0,     0, eShareNone},
    {moduleTypePCSend,        0,    0,   0,    0,  0,   0,   0,    0,  0,     0, eShareNone},
    {moduleTypeNoteSend,      0,   26,   0,   26,  0,   5,   5,   26,  0,     0, eShareNone},
    {moduleTypeSeqEvent,      0,   72,  72,    0,  3,  15,  44,   72,  5,     0, eShareNone},
    {moduleTypeSeqVal,        0,   72,  72,    0,  3,  15,  44,   72,  5,     0, eShareNone},
    {moduleTypeSeqLev,        0,   72,  72,    0,  3,  15,  44,   72,  5,     0, eShareNone},
    {moduleTypeCtrlRcv,       0,    4,   0,    4,  2,   1,   1,    4,  0,     0, eShareNone},
    {moduleTypeNoteRcv,       0,    5,   0,    5,  3,   2,   1,    5,  0,     0, eShareNone},
    {moduleTypeNoteZone,      0,    1,   0,    1,  0,   0,   0,    1,  0,     0, eShareNone},
    {moduleTypeCompress,     65,    0,  65,    0,  2,   8,   8,   65,  3,     0, eShareNone},
    {moduleTypeKeyQuant,      0,   42,   0,   42,  1,  15,  15,   42,  0,     0, eShareNone},
    {moduleTypeSeqCtr,        0,   39,  39,    0,  2,   8,  43,   38,  5,     0, eShareNone},
    {moduleTypeNoteDet,       0,    5,   0,    5,  3,   2,   1,    5,  0,     0, eShareNone},
    {moduleTypeLevConv,       0,    5,   5,    0,  1,   1,   1,    5,  0,     0, eShareNone},
    {moduleTypeGlide,         0,   18,  18,    0,  1,   2,   6,   18,  0,     0, eShareNone},
    {moduleTypeCompSig,       0,    6,   6,    0,  1,   1,   0,    6,  0,     0, eShareNone},
    {moduleTypeZeroCnt,       0,   29,  13,   16,  1,   8,   5,   29,  0,     0, eShareNone},
    {moduleTypeMixFader,      0,    7,   7,    0,  1,   0,   1,    7,  0,     0, eShareNone},
    {moduleTypeFltComb,     121,    8, 129,    0,  1,   7,  13,  106,  0, 32771, eShareFilter},
    {moduleTypeOscShpA,     160,    8, 168,    0,  1,  11,   8,  588,  0,     0, eSharePitch},
    {moduleTypeOscDual,     125,    8, 133,    0,  1,  13,   8,  133,  0,     0, eSharePitch},
    {moduleTypeDXRouter,     31,    0,  31,    0,  7,   2,   3,   31,  0,     0, eShareNone},
    {moduleTypePShift,      112,   58, 112,   58,  1,  20,  15,  136,  0,  9657, eShareNone},
    {moduleTypeModAHD,        0,   61,   0,   61,  1,  21,   3,   61,  0,     0, eShareGate},
    {moduleType2toIn,        19,    0,  19,    0,  2,   1,   4,   19,  2,     0, eShareNone},
    {moduleType4toIn,        38,    0,  38,    0,  4,   2,   8,   38,  4,     0, eShareNone},
    {moduleTypeDlySingleA,   44,    0,  44,    0,  1,   6,   6,   31,  4,   513, eShareNone},
    {moduleTypeDlySingleB,   44,    0,  44,    0,  1,   6,   6,   31,  4,   513, eShareNone},
    {moduleTypeDelayDual,    63,    0,  63,    0,  2,   7,   9,   47,  8,   513, eShareNone},
    {moduleTypeDelayQuad,   107,    0, 107,    0,  5,   9,  15,   81, 16,   513, eShareNone},
    {moduleTypeDelayA,       85,    0,  85,    0,  1,  14,   6,   71,  4, 48011, eShareNone},
    {moduleTypeDelayB,       85,    0,  85,    0,  1,  14,   6,   71,  4, 48011, eShareNone},
    {moduleTypeDlyClock,     47,    0,  47,    0,  1,   4, 131,   42,  0,     0, eShareNone},
    {moduleTypeDlyShiftReg,   0,   40,  40,    0,  8,   1,   8,   35,  0,     0, eShareNone},
    {moduleTypeOperator,     26,  119,  26,  119,  1,  50,  18,  145,  4,     0, eShareOperator},
    {moduleTypeDlyEight,    105,    0, 105,    0,  8,   6,  10,   71,  0,   513, eShareNone},
    {moduleTypeDlyStereo,   176,    0, 176,    0,  4,  32,  14,  150,  8, 96022, eShareNone},
    {moduleTypeOscPM,        22,    8,  30,    0,  1,   9,   6,   30,  0,     0, eSharePitch},
    {moduleTypeMix1to1A,      0,    5,   5,    0,  1,   1,   1,    5,  1,     0, eShareNone},
    {moduleTypeMix1to1S,      0,    8,   8,    0,  2,   1,   0,    8,  1,     0, eShareNone},
    {moduleTypeSw1to2M,       0,    7,   7,    0,  3,   1,   0,    7,  0,     0, eShareNone},
    {moduleTypeSw2to1M,       0,    6,   6,    0,  2,   1,   0,    6,  0,     0, eShareNone},
    {moduleTypeConstSwM,      0,    4,   4,    0,  1,   1,   0,    4,  0,     0, eShareNone},
    {moduleTypeNoiseGate,    23,   42,  28,   37,  3,  19,   9,   65,  0,     0, eShareNone},
    {moduleTypeLfoB,          0,  141,   0,  141,  2,  13,  12,  194,  1,     0, eShareLfo},
    {moduleTypePhaser,       56,   45,  56,   45,  1,  16,  12,  101,  0,     0, eShareNone},
    {moduleTypeMix4to1A,      0,    7,   7,    0,  1,   0,   0,    7,  0,     0, eShareNone},
    {moduleTypeMix2to1A,      0,    6,   6,    0,  1,   1,   1,    6,  1,     0, eShareNone},
    {moduleTypeModAmt,        0,    9,   9,    0,  1,   1,   1,    9,  2,     0, eShareNone},
    {moduleTypeOscPerc,      36,    8,  44,    0,  1,   8,   6,   44,  0,     0, eSharePitch},
    {moduleTypeStatus,        0,    9,   0,    9,  3,   3,   2,    9,  0,     0, eShareNone},
    {moduleTypePitchTrack,    0,  122, 106,   16,  4,  29,  18,  122,  0,     0, eShareNone},
    {moduleTypeMonoKey,       0,    0,   0,    0,  0,   0,   0,    0,  0,     0, eShareMonoKey},
    {moduleTypeRandomA,       0,  106,   0,  106,  1,  12,  10,   97,  0,     0, eShareLfo},
    {moduleTypeRed2Blue,      0,    2,   0,    2,  1,   0,   0,    2,  2,     0, eShareNone},
    {moduleTypeRandomB,       0,  106,   0,  106,  1,  12,  10,   97,  0,     0, eShareLfo},
    {moduleTypeBlue2Red,      9,    0,   9,    0,  1,   1,   0,    9,  2,     0, eShareNone},
    {moduleTypeRndClkA,       0,   74,  74,    0,  1,   9,   7,   64,  0,     0, eShareNone},
    {moduleTypeRndTrig,       0,   66,  66,    0,  1,  10,   9,   55,  0,     0, eShareNone},
    {moduleTypeRndClkB,       0,   74,  74,    0,  1,   9,   7,   64,  0,     0, eShareNone},
    {moduleTypeRndPattern,    0,   99,  99,    0,  1,  11,   8,   84,  0,     0, eShareNone},
    {moduleTypeSampler,       0,    0,   0,    0,  0,   0,   0,    0,  0,     0, eShareNone},
};

static const tInputLoad  kInputLoad[] = {
    {moduleType4toOut,       0,   1,  22,   0,  22,   0,   0,   3,   3,  22},
    {moduleType4toOut,       1,   0,  22,   0,  22,   0,   0,   3,   3,  22},
    {moduleType4toOut,       2,   3,  22,   0,  22,   0,   0,   3,   3,  22},
    {moduleType4toOut,       3,   2,  22,   0,  22,   0,   0,   3,   3,  22},
    {moduleTypeOscB,         0,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscB,         1,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscB,         2,   2,  11,   0,  11,   0,   0,   3,   0,  11},
    {moduleTypeOscB,         3,   3,  13,   0,  13,   0,   0,   0,   1,  13},
    {moduleTypeOscB,         4,   4,   0,   8,   8,   0,   0,   2,   1,   8},
    {moduleTypeOscShpB,      0,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscShpB,      1,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscShpB,      2,   2,  11,   0,  11,   0,   0,   3,   0,  11},
    {moduleTypeOscShpB,      3,   3,  13,   0,  13,   0,   0,   0,   1,  13},
    {moduleTypeOscShpB,      4,   4,   0,   8,   8,   0,   0,   2,   1,   8},
    {moduleTypeOscC,         0,   3,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscC,         1,   1,  11,   0,  11,   0,   0,   3,   0,  11},
    {moduleTypeOscC,         2,   2,  13,   0,  13,   0,   0,   0,   1,  13},
    {moduleTypeOscC,         3,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscString,    1,   2,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscString,    2,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeMix4to1B,     0,   1,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix4to1B,     1,   0,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix4to1B,     2,   3,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix4to1B,     3,   2,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeEnvADSR,      0,   0,   0,   5,   5,   0,   1,   0,   0,   5},
    {moduleTypeModADSR,      5,   5,   0,   5,   5,   0,   1,   0,   0,   5},
    {moduleTypeLfoC,         0,   0,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeLfoShpA,      0,   1,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeLfoShpA,      1,   0,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeLfoA,         0,   1,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeLfoA,         1,   0,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeMix8to1B,     0,   1,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1B,     1,   0,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1B,     2,   3,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1B,     3,   2,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1B,     4,   5,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1B,     5,   4,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1B,     6,   7,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1B,     7,   6,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeEnvH,         2,   2,   5,   0,   5,   0,   1,   0,   0,   5},
    {moduleTypeEnvAHD,       2,   2,   0,   5,   5,   0,   1,   0,   0,   5},
    {moduleTypeFltMulti,     1,   2,   0,  20,  20,   0,   0,   1,   5,  19},
    {moduleTypeFltMulti,     2,   1,   0,  20,  20,   0,   0,   1,   5,  19},
    {moduleTypeFltNord,      1,   2,   0,  20,  20,   0,   0,   1,   5,  19},
    {moduleTypeFltNord,      2,   1,   0,  20,  20,   0,   0,   1,   5,  19},
    {moduleTypeFltNord,      3,   3,   0,   7,   7,   0,   0,   1,   1,   7},
    {moduleTypeEnvMulti,     1,   1,   0,   5,   5,   0,   1,   0,   0,   5},
    {moduleTypeEnvD,         2,   2,   5,   0,   5,   0,   1,   0,   0,   5},
    {moduleTypeResonator,    1,   2,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeResonator,    2,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeAutomate,     0,   0,   0,   8,   0,   8,   1,   1,   2,   8},
    {moduleTypeEnvADR,       1,   1,   0,   5,   5,   0,   1,   0,   0,   5},
    {moduleTypeFltLP,        1,   1,   0,  20,  20,   0,   0,   1,   5,  19},
    {moduleTypeFltClassic,   1,   2,   0,  20,  20,   0,   0,   1,   5,  19},
    {moduleTypeFltClassic,   2,   1,   0,  20,  20,   0,   0,   1,   5,  19},
    {moduleTypeOscD,         0,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscA,         0,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscA,         1,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscNoise,     0,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscNoise,     1,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeLevScaler,    1,   1,   0,   5,   5,   0,   1,   0,   0,   5},
    {moduleTypeMix8to1A,     0,   1,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1A,     1,   0,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1A,     2,   3,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1A,     3,   2,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1A,     4,   5,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1A,     5,   4,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1A,     6,   7,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix8to1A,     7,   6,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeEnvADDSR,     2,   2,   0,   5,   5,   0,   1,   0,   0,   5},
    {moduleTypeSeqNote,      6,   7,   0,  35,  35,   0,   0,   6,   4,  35},
    {moduleTypeSeqNote,      7,   6,   0,  35,  35,   0,   0,   6,   4,  35},
    {moduleTypeMix4to1C,     0,   1,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix4to1C,     1,   0,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix4to1C,     2,   3,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMix4to1C,     3,   2,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeFltHP,        1,   1,   0,  20,  20,   0,   0,   1,   5,  19},
    {moduleTypeMix4to1S,     0,   1,   0,   3,   3,   0,   0,   1,   0,   3},
    {moduleTypeMix4to1S,     1,   0,   0,   3,   3,   0,   0,   1,   0,   3},
    {moduleTypeMix4to1S,     2,   3,   0,   3,   3,   0,   0,   1,   0,   3},
    {moduleTypeMix4to1S,     3,   2,   0,   3,   3,   0,   0,   1,   0,   3},
    {moduleTypeMix4to1S,     4,   5,   0,   3,   3,   0,   0,   1,   0,   3},
    {moduleTypeMix4to1S,     5,   4,   0,   3,   3,   0,   0,   1,   0,   3},
    {moduleTypeMix4to1S,     6,   7,   0,   3,   3,   0,   0,   1,   0,   3},
    {moduleTypeMix4to1S,     7,   6,   0,   3,   3,   0,   0,   1,   0,   3},
    {moduleTypeCtrlSend,     0,   1,   0,  22,   0,  22,   1,   4,   3,  22},
    {moduleTypeCtrlSend,     1,   0,   0,  22,   0,  22,   1,   4,   3,  22},
    {moduleTypePCSend,       0,   1,   0,  22,   0,  22,   1,   4,   3,  22},
    {moduleTypePCSend,       1,   0,   0,  22,   0,  22,   1,   4,   3,  22},
    {moduleTypeGlide,        1,   1,   0,   3,   3,   0,   0,   0,   0,   3},
    {moduleTypeMixFader,     0,   1,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMixFader,     1,   0,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMixFader,     2,   3,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMixFader,     3,   2,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMixFader,     4,   5,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMixFader,     5,   4,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMixFader,     6,   7,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeMixFader,     7,   6,   0,   3,   3,   0,   0,   1,   1,   3},
    {moduleTypeFltComb,      1,   2,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeFltComb,      2,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscShpA,      0,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscShpA,      1,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscShpA,      2,   2,  11,   0,  11,   0,   0,   3,   0,  11},
    {moduleTypeOscShpA,      3,   3,  13,   0,  13,   0,   0,   0,   1,  13},
    {moduleTypeOscShpA,      4,   4,   0,   8,   8,   0,   0,   2,   1,   8},
    {moduleTypeOscDual,      0,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscDual,      1,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscDual,      2,   2,  11,   0,  11,   0,   0,   3,   0,  11},
    {moduleTypeModAHD,       4,   4,   0,   5,   5,   0,   1,   0,   0,   5},
    {moduleTypeDlySingleB,   1,   1,  22,   0,  22,   0,   0,   0,   1,  13},
    {moduleTypeDelayDual,    1,   1,  22,   0,  22,   0,   0,   0,   1,  13},
    {moduleTypeDelayDual,    2,   2,  22,   0,  22,   0,   0,   0,   1,  13},
    {moduleTypeDelayQuad,    1,   1,  22,   0,  22,   0,   0,   0,   1,  13},
    {moduleTypeDelayQuad,    2,   2,  22,   0,  22,   0,   0,   0,   1,  13},
    {moduleTypeDelayQuad,    3,   3,  22,   0,  22,   0,   0,   0,   1,  13},
    {moduleTypeDelayQuad,    4,   4,  22,   0,  22,   0,   0,   0,   1,  13},
    {moduleTypeDelayB,       1,   2,   0,  26,  26,   0,   0,   5,   1,  23},
    {moduleTypeDelayB,       2,   1,   0,  26,  26,   0,   0,   5,   1,  23},
    {moduleTypeOperator,     2,   2,   0,   5,   0,   5,   0,   0,   0,   5},
    {moduleTypeOperator,     6,   6,   0,  19,   0,  19,   0,   1,   2,  19},
    {moduleTypeOscPM,        0,   3,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscPM,        1,   1,  13,   0,  13,   0,   0,   3,   0,  13},
    {moduleTypeOscPM,        2,   2,   9,   0,   9,   0,   0,   0,   0,   9},
    {moduleTypeOscPM,        3,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeLfoB,         0,   1,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeLfoB,         1,   0,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeOscPerc,      0,   1,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeOscPerc,      1,   0,   0,  19,  19,   0,   0,   2,   2,  19},
    {moduleTypeRandomA,      0,   0,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeRandomB,      0,   1,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeRandomB,      1,   0,   0,  20,   0,  20,   0,   2,   2,  20},
    {moduleTypeRndClkA,      1,   2,   0,  18,  18,   0,   0,   1,   0,  12},
    {moduleTypeRndClkA,      2,   1,   0,  18,  18,   0,   0,   1,   0,  12},
    {moduleTypeRndTrig,      1,   2,   0,  18,  18,   0,   0,   1,   0,  12},
    {moduleTypeRndTrig,      2,   1,   0,  18,  18,   0,   0,   1,   0,  12},
    {moduleTypeRndClkB,      1,   2,   0,  18,  18,   0,   0,   1,   0,  12},
    {moduleTypeRndClkB,      2,   1,   0,  18,  18,   0,   0,   1,   0,  12},
    {moduleTypeRndClkB,      3,   3,   0,  32,   0,  32,   0,   6,   3,  31},
};

static const tModeLoad   kModeLoad[] = {
    {moduleTypeOscShpB,      1,  26,   0,   2,   2,  26,   0},
    {moduleTypeOscShpB,      2,  -6,   0,   0,   0,  -4,   0},
    {moduleTypeOscShpB,      3,  -6,   0,   0,   0,  -4,   0},
    {moduleTypeOscShpB,      4,  54,   0,   0,   0,  52,   0},
    {moduleTypeOscShpB,      5, -31,   0,   0,   0, -31,   0},
    {moduleTypeOscShpB,      6, -56,   0,  -3,  -2, -54,   0},
    {moduleTypeOscShpB,      7,  -9,   0,   0,   0,  -9,   0},
    {moduleTypeOscC,         1,  20,   0,  -4,  -2,  20,   0},
    {moduleTypeOscC,         2,   9,   0,  -4,  -2,   9,   0},
    {moduleTypeOscC,         3,  13,   0,  -3,  -2,  13,   0},
    {moduleTypeOscC,         4,  13,   0,  -3,  -2,  13,   0},
    {moduleTypeOscC,         5,  13,   0,  -3,  -2,  13,   0},
    {moduleTypeLfoC,         1,   0, -12,  -3,   0, -12,   0},
    {moduleTypeLfoC,         2,   0, -13,  -4,   0, -13,   0},
    {moduleTypeLfoC,         3,   0,  -8,  -3,   0,  -8,   0},
    {moduleTypeLfoC,         4,   0,  15,   0,   4,  12,   0},
    {moduleTypeLfoC,         5,   0,  29,   1,   5,  26,   0},
    {moduleTypeDriver,       1,  15,   0,   0,   0,  16,   0},
    {moduleTypeDelay,        2,   0,  16,   3,   2,  16,   0},
    {moduleTypeClkDiv,       1,   0,   1,   2,  -1,   1,   0},
    {moduleTypeFltLP,        1,   4,   0,   0,   1,   4,   0},
    {moduleTypeFltLP,        2,   8,   0,   0,   2,   8,   0},
    {moduleTypeFltLP,        3,  12,   0,   0,   3,  12,   0},
    {moduleTypeFltLP,        4,  16,   0,   0,   4,  16,   0},
    {moduleTypeFltLP,        5,  20,   0,   0,   5,  20,   0},
    {moduleTypeFlipFlop,     1,   0,   1,   0,   0,   1,   0},
    {moduleTypeOscD,         1,  20,   0,  -4,  -2,  20,   0},
    {moduleTypeOscD,         2,   9,   0,  -4,  -2,   9,   0},
    {moduleTypeOscD,         3,  13,   0,  -3,  -2,  13,   0},
    {moduleTypeOscD,         4,  13,   0,  -3,  -2,  13,   0},
    {moduleTypeOscD,         5,  13,   0,  -3,  -2,  13,   0},
    {moduleTypeFltHP,        1,   7,   0,   1,   0,   7,   0},
    {moduleTypeFltHP,        2,  14,   0,   2,   0,  14,   0},
    {moduleTypeFltHP,        3,  21,   0,   3,   0,  21,   0},
    {moduleTypeFltHP,        4,  28,   0,   4,   0,  28,   0},
    {moduleTypeFltHP,        5,  35,   0,   5,   0,  35,   0},
    {moduleTypeDlySingleA,   1,   0,   0,   0,   0,   0, 1905},
    {moduleTypeDlySingleA,   2,   0,   0,   0,   0,   0, 9144},
    {moduleTypeDlySingleA,   3,   0,   0,   0,   0,   0, 47498},
    {moduleTypeDlySingleA,   4,   0,   0,   0,   0,   0, 95504},
    {moduleTypeDlySingleA,   5,   0,   0,   0,   0,   0, 191516},
    {moduleTypeDlySingleA,   6,   0,   0,   0,   0,   0, 258699},
    {moduleTypeDlySingleB,   1,   0,   0,   0,   0,   0, 1905},
    {moduleTypeDlySingleB,   2,   0,   0,   0,   0,   0, 9144},
    {moduleTypeDlySingleB,   3,   0,   0,   0,   0,   0, 47498},
    {moduleTypeDlySingleB,   4,   0,   0,   0,   0,   0, 95504},
    {moduleTypeDlySingleB,   5,   0,   0,   0,   0,   0, 191516},
    {moduleTypeDlySingleB,   6,   0,   0,   0,   0,   0, 258699},
    {moduleTypeDelayDual,    1,   0,   0,   0,   0,   0, 1905},
    {moduleTypeDelayDual,    2,   0,   0,   0,   0,   0, 9144},
    {moduleTypeDelayDual,    3,   0,   0,   0,   0,   0, 47498},
    {moduleTypeDelayDual,    4,   0,   0,   0,   0,   0, 95504},
    {moduleTypeDelayDual,    5,   0,   0,   0,   0,   0, 191516},
    {moduleTypeDelayDual,    6,   0,   0,   0,   0,   0, 258699},
    {moduleTypeDelayQuad,    1,   0,   0,   0,   0,   0, 1905},
    {moduleTypeDelayQuad,    2,   0,   0,   0,   0,   0, 9144},
    {moduleTypeDelayQuad,    3,   0,   0,   0,   0,   0, 47498},
    {moduleTypeDelayQuad,    4,   0,   0,   0,   0,   0, 95504},
    {moduleTypeDelayQuad,    5,   0,   0,   0,   0,   0, 191516},
    {moduleTypeDelayQuad,    6,   0,   0,   0,   0,   0, 258699},
    {moduleTypeDelayA,       1,   0,   0,   0,   0,   0, 48006},
    {moduleTypeDelayA,       2,   0,   0,   0,   0,   0, 144018},
    {moduleTypeDelayA,       3,   0,   0,   0,   0,   0, 211201},
    {moduleTypeDelayB,       1,   0,   0,   0,   0,   0, 48006},
    {moduleTypeDelayB,       2,   0,   0,   0,   0,   0, 144018},
    {moduleTypeDelayB,       3,   0,   0,   0,   0,   0, 211201},
    {moduleTypeDlyEight,     1,   0,   0,   0,   0,   0, 1905},
    {moduleTypeDlyEight,     2,   0,   0,   0,   0,   0, 9144},
    {moduleTypeDlyEight,     3,   0,   0,   0,   0,   0, 47498},
    {moduleTypeDlyEight,     4,   0,   0,   0,   0,   0, 95504},
    {moduleTypeDlyEight,     5,   0,   0,   0,   0,   0, 191516},
    {moduleTypeDlyEight,     6,   0,   0,   0,   0,   0, 258699},
    {moduleTypeDlyStereo,    1,   0,   0,   0,   0,   0, 96012},
    {moduleTypeDlyStereo,    2,   0,   0,   0,   0,   0, 163322},
    {moduleTypeOscPM,        1,  20,   0,  -4,  -2,  20,   0},
    {moduleTypeRndClkB,      1,   0,   1,   0,   0,   1,   0},
    {moduleTypeRndPattern,   1,   0,  -8,   1,   2,  -9,   0},
};
// *INDENT-ON*

typedef struct {
    double cycles;
    double fast;
    double x;
    double y;
    double p;
    double links;
    double line;
} tAreaLoad;

static double budget_shared_words(uint32_t shares) {
#define SHARES(kind)    ((shares & (1u << (kind))) != 0u)
    double words = SHARES(eShareLfo) ? 9.0 : (SHARES(eShareFilter) ? 5.0 : ((SHARES(eSharePitch) || SHARES(eShareOperator)) ? 2.0 : 0.0));
    double key   = SHARES(eShareDevice) ? 7.0 : (SHARES(eShareKey) ? 6.0 : 0.0);

    double held  = 0.0;

    if (key == 0.0) {   // the key's own words hold the gate and the note
        held = ((SHARES(eShareGate) || SHARES(eShareOperator)) ? 1.0 : 0.0) + (SHARES(eShareScaler) ? 1.0 : 0.0);
    }
    words += key + held + (SHARES(eShareMonoKey) ? 7.0 : 0.0) + (SHARES(eShareMaster) ? 1.0 : 0.0);
#undef SHARES
    return words;
}

static tAreaLoad budget_area_load(uint32_t slot, uint32_t location) {
    tAreaLoad load                    = {0};
    uint32_t  cabled[MAX_NUM_MODULES] = {0};
    uint32_t  shares                  = 0u;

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
                load.x      += kModuleLoad[k].x;
                load.y      += kModuleLoad[k].y;
                load.p      += kModuleLoad[k].p;
                load.links  += kModuleLoad[k].links;
                load.line   += kModuleLoad[k].line;
                shares      |= 1u << kModuleLoad[k].share;
                break;
            }
        }

        for (uint32_t k = 0; (cabled[i] != 0u) && (k < (sizeof(kInputLoad) / sizeof(kInputLoad[0]))); k++) {
            bool paid = (kInputLoad[k].partner < kInputLoad[k].input) && ((cabled[i] & (1u << kInputLoad[k].partner)) != 0u);

            if ((kInputLoad[k].type == (uint16_t)module->type) && ((cabled[i] & (1u << kInputLoad[k].input)) != 0u) && (paid == false)) {
                load.cycles += up ? (kInputLoad[k].audioUp + (0.25 * kInputLoad[k].controlUp)) : (kInputLoad[k].audio + (0.25 * kInputLoad[k].control));
                load.fast   += kInputLoad[k].fast;
                load.x      += kInputLoad[k].x;
                load.y      += kInputLoad[k].y;
                load.p      += kInputLoad[k].p;
            }
        }

        for (uint32_t k = 0; (module->modeCount > 0u) && (k < (sizeof(kModeLoad) / sizeof(kModeLoad[0]))); k++) {
            if ((kModeLoad[k].type == (uint16_t)module->type) && (kModeLoad[k].mode == (uint16_t)module->mode[0].value)) {
                load.cycles += kModeLoad[k].audio + ((up ? 1.0 : 0.25) * kModeLoad[k].control);
                load.x      += kModeLoad[k].x;
                load.y      += kModeLoad[k].y;
                load.p      += kModeLoad[k].p;
                load.line   += kModeLoad[k].line;
                break;
            }
        }
    }

    load.fast += budget_shared_words(shares);
    return load;
}

// notes §255 - whichever of a DSP's memories is the fullest, 1.0 a whole one
static double budget_memory(const tAreaLoad * load) {
    double most = fmax(load->fast / BUDGET_FAST_WORDS, load->line / BUDGET_LINE_WORDS);

    most = fmax(most, fmax(load->x / BUDGET_X_WORDS, load->y / BUDGET_Y_WORDS));
    return fmax(most, fmax(load->p / BUDGET_P_WORDS, load->links / BUDGET_LINKS));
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
