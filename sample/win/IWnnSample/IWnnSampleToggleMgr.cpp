/**
 * @file IWnnSampleToggleMgr.cpp
 * @brief キー押下ごとにトグルする文字セットを管理する
 */

#include "stdafx.h"
#include <stdio.h>


#include "wfc_lib.h"
#include "romkan.h"
#include "romkantable.h"
#include "IWnnLanguage.h"

/**
 * 
 */
typedef struct {
    WCHAR        letterSet[10];
    int       count;
} toggleSet_t;



/**
 * @brief トグル文字セット管理構造体
 */
typedef struct {
    int             lang_type;              /* 言語タイプ */
    toggleSet_t*    toggleSet;
} toggleMgr_t;


/**
 * フランス語トグル文字セット
 */
const static toggleSet_t   _toggleSet_fr[] = {
    { { 0x0061, 0x00E0, 0x00E2, 0x00E6 },        4 }, /* a */
    { { 0x0065, 0x00E8, 0x00E9, 0x00EA, 0x00EB}, 5 }, /* e */
    { { 0x0069, 0x00EE, 0x00EF },                3 }, /* i */
    { { 0x006F, 0x00F4, 0x0153 },                3 }, /* o */
    { { 0x0075, 0x00F9, 0x00FB, 0x00FC },        4 }, /* u */
    { { 0x0063, 0x00E7 },                        2 }, /* c */
    { { 0x0079, 0x00FF },                        2 }, /* y */
    { { 0x0041, 0x00C0, 0x00C2, 0x00C6 },        4 }, /* A */
    { { 0x0045, 0x00C8, 0x00C9, 0x00CA, 0x00CB}, 5 }, /* E */
    { { 0x0049, 0x00CE, 0x00CF },                3 }, /* I */
    { { 0x004F, 0x00D4, 0x0152 },                3 }, /* O */
    { { 0x0055, 0x00D9, 0x00DB, 0x00DC },        4 }, /* U */
    { { 0x0043, 0x00C7 },                        2 }, /* C */
    { { 0x0059, 0x0178 },                        2 }, /* Y */
    { { 0 },                     0 }
};

/**
 * ドイツ語トグル文字セット
 */
const static toggleSet_t   _toggleSet_de[] = {
    { { 0x0061, 0x00E4 },        2 }, /* a */
                                      /* e */
                                      /* i */
    { { 0x006F, 0x00F6 },        2 }, /* o */
    { { 0x0075, 0x00FC },        2 }, /* u */
    { { 0x0073, 0x00DF },        2 }, /* s */
    { { 0x0041, 0x00C4 },        2 }, /* A */
                                      /* E */
                                      /* I */
    { { 0x004F, 0x00D6 },        2 }, /* O */
    { { 0x0055, 0x00DC },        2 }, /* U */
    { { 0 },                     0 }
};

/**
 * スペイン語トグル文字セット
 */
const static toggleSet_t   _toggleSet_es[] = {
    { { 0x0061, 0x00E1 },         2 }, /* a */
    { { 0x0065, 0x00E9 },         2 }, /* e */
    { { 0x0069, 0x00ED },         2 }, /* i */
    { { 0x006F, 0x00F3 },         2 }, /* o */
    { { 0x0075, 0x00FA, 0x00FC }, 3 }, /* u */
    { { 0x006E, 0x00F1 },         2 }, /* n */
    { { 0x0041, 0x00C1 },         2 }, /* A */
    { { 0x0045, 0x00C9 },         2 }, /* E */
    { { 0x0049, 0x00CD },         2 }, /* I */
    { { 0x004F, 0x00D3 },         2 }, /* O */
    { { 0x0055, 0x00DA, 0x00DC }, 3 }, /* U */
    { { 0x004E, 0x00D1 },         2 }, /* N */
    { { 0 },                      0 }
};

/**
 * メキシコスペイン語トグル文字セット
 */
const static toggleSet_t   _toggleSet_es_mx[] = {
    { { 0x0061, 0x00E1 },         2 }, /* a */
    { { 0x0065, 0x00E9 },         2 }, /* e */
    { { 0x0069, 0x00ED },         2 }, /* i */
    { { 0x006F, 0x00F3 },         2 }, /* o */
    { { 0x0075, 0x00FA, 0x00FC }, 3 }, /* u */
    { { 0x006E, 0x00F1 },         2 }, /* n */
    { { 0x0041, 0x00C1 },         2 }, /* A */
    { { 0x0045, 0x00C9 },         2 }, /* E */
    { { 0x0049, 0x00CD },         2 }, /* I */
    { { 0x004F, 0x00D3 },         2 }, /* O */
    { { 0x0055, 0x00DA, 0x00DC }, 3 }, /* U */
    { { 0x004E, 0x00D1 },         2 }, /* N */
    { { 0 },                      0 }
};

/**
 * ポルトガル語トグル文字セット
 */
const static toggleSet_t   _toggleSet_pt[] = {
    { { 0x0061, 0x00E0, 0x00E1, 0x00E2, 0x00E3 }, 5 }, /* a */
    { { 0x0065, 0x00E9, 0x00EA },                 3 }, /* e */
    { { 0x0069, 0x00ED },                         2 }, /* i */
    { { 0x006F, 0x00F3, 0x00F4, 0x00F5 },         4 }, /* o */
    { { 0x0075, 0x00FA, 0x00FC },                 3 }, /* u */
    { { 0x0063, 0x00E7 },                         2 }, /* c */
    { { 0x0041, 0x00C0, 0x00C1, 0x00C2, 0x00C3 }, 5 }, /* A */
    { { 0x0045, 0x00C9, 0x00CA },                 3 }, /* E */
    { { 0x0049, 0x00CD },                         2 }, /* I */
    { { 0x004F, 0x00D3, 0x00D4, 0x00D5 },         4 }, /* O */
    { { 0x0055, 0x00DA, 0x00DC },                 3 }, /* U */
    { { 0x0043, 0x00C7 },                         2 }, /* C */
    { { 0 },                                      0 }
};

/**
 * イタリア語トグル文字セット
 */
const static toggleSet_t   _toggleSet_it[] = {
    { { 0x0061, 0x00E0 },                         2 }, /* a */
    { { 0x0065, 0x00E8, 0x00E9 },                 3 }, /* e */
    { { 0x0069, 0x00EC },                         2 }, /* i */
    { { 0x006F, 0x00F2 },                         2 }, /* o */
    { { 0x0075, 0x00F9 },                         2 }, /* u */
    { { 0x0041, 0x00C0 },                         2 }, /* A */
    { { 0x0045, 0x00C8, 0x00C9 },                 3 }, /* E */
    { { 0x0049, 0x00CC },                         2 }, /* I */
    { { 0x004F, 0x00D2 },                         2 }, /* O */
    { { 0x0055, 0x00D9 },                         2 }, /* U */
    { { 0 },                                      0 }
};

/**
 * オランダ語トグル文字セット
 */
const static toggleSet_t   _toggleSet_nl[] = {
    { { 0x0061, 0x00E1, 0x00E4 },                 3 }, /* a */
    { { 0x0065, 0x00E8, 0x00E9, 0x00EB },         4 }, /* e */
    { { 0x0069, 0x00ED, 0x00EF },                 3 }, /* i */
    { { 0x006F, 0x00F3, 0x00F6 },                 3 }, /* o */
    { { 0x0075, 0x00FA, 0x00FC },                 3 }, /* u */
    { { 0x0041, 0x00C1, 0x00C4 },                 3 }, /* A */
    { { 0x0045, 0x00C8, 0x00C9, 0x00CB },         4 }, /* E */
    { { 0x0049, 0x00CD, 0x00CF },                 3 }, /* I */
    { { 0x004F, 0x00D3, 0x00D6 },                 3 }, /* O */
    { { 0x0055, 0x00DA, 0x00DC },                 3 }, /* U */
    { { 0 },                                      0 }
};

/**
 * チェコ語トグル文字セット
 */
const static toggleSet_t   _toggleSet_cs[] = {
    { { 0x0061, 0x00E1 },                         2 }, /* a */
    { { 0x0063, 0x010D },                         2 }, /* c */
    { { 0x0064, 0x010F },                         2 }, /* d */
    { { 0x0065, 0x00E9, 0x011B },                 3 }, /* e */
    { { 0x0069, 0x00ED },                         2 }, /* i */
    { { 0x006E, 0x0148 },                         2 }, /* n */
    { { 0x006F, 0x00F3 },                         2 }, /* o */
    { { 0x0072, 0x0159 },                         2 }, /* r */
    { { 0x0073, 0x0161 },                         2 }, /* s */
    { { 0x0074, 0x0165 },                         2 }, /* t */
    { { 0x0075, 0x00FA, 0x016F },                 3 }, /* u */
    { { 0x0079, 0x00FD },                         2 }, /* y */
    { { 0x007A, 0x017E },                         2 }, /* z */
    { { 0x0041, 0x00C1 },                         2 }, /* A */
    { { 0x0043, 0x010C },                         2 }, /* C */
    { { 0x0044, 0x010E },                         2 }, /* D */
    { { 0x0045, 0x00C9, 0x011A },                 3 }, /* E */
    { { 0x0049, 0x00CD },                         2 }, /* I */
    { { 0x004E, 0x0147 },                         2 }, /* N */
    { { 0x004F, 0x00D3 },                         2 }, /* O */
    { { 0x0052, 0x0158 },                         2 }, /* R */
    { { 0x0053, 0x0160 },                         2 }, /* S */
    { { 0x0054, 0x0164 },                         2 }, /* T */
    { { 0x0055, 0x00DA, 0x016E },                 3 }, /* U */
    { { 0x0059, 0x00DD },                         2 }, /* Y */
    { { 0x005A, 0x017D },                         2 }, /* Z */
    { { 0 },                                      0 }
};

/**
 * ポーランド語トグル文字セット
 */
const static toggleSet_t   _toggleSet_pl[] = {
    { { 0x0061, 0x0105 },                         2 }, /* a */
    { { 0x0063, 0x0107 },                         2 }, /* c */
    { { 0x0065, 0x0119 },                         2 }, /* e */
    { { 0x006c, 0x0142 },                         2 }, /* l */
    { { 0x006E, 0x0144 },                         2 }, /* n */
    { { 0x006F, 0x00F3 },                         2 }, /* o */
    { { 0x0073, 0x015B },                         2 }, /* s */
    { { 0x007A, 0x017A, 0x017C },                 3 }, /* z */
    { { 0x0041, 0x0104 },                         2 }, /* A */
    { { 0x0043, 0x0106 },                         2 }, /* C */
    { { 0x0045, 0x0118 },                         2 }, /* E */
    { { 0x004C, 0x0141 },                         2 }, /* L */
    { { 0x004E, 0x0143 },                         2 }, /* N */
    { { 0x004F, 0x00D3 },                         2 }, /* O */
    { { 0x0053, 0x015A },                         2 }, /* S */
    { { 0x005A, 0x0179, 0x017B },                 3 }, /* Z */
    { { 0 },                                      0 }
};

/**
 * スウェーデン語トグル文字セット
 */
const static toggleSet_t   _toggleSet_sv[] = {
    { { 0x0061, 0x00E4, 0x00E5 },                 3 }, /* a */
    { { 0x006F, 0x00F6 },                         2 }, /* o */
    { { 0x0041, 0x00C4, 0x00C5 },                 3 }, /* A */
    { { 0x004F, 0x00D6 },                         2 }, /* O */
    { { 0 },                                      0 }
};

/**
 * ノルウェー語トグル文字セット
 */
const static toggleSet_t   _toggleSet_no[] = {
    { { 0x0061, 0x00E5, 0x00E6 },                 3 }, /* a */
    { { 0x006F, 0x00F8 },                         2 }, /* o */
    { { 0x0041, 0x00C5, 0x00C6 },                 3 }, /* A */
    { { 0x004F, 0x00D8 },                         2 }, /* O */
    { { 0 },                                      0 }
};

/**
 * カナダフランス語(ケベック語)トグル文字セット
 */
const static toggleSet_t   _toggleSet_fr_ca[] = {
    { { 0x0061, 0x00E0, 0x00E2 },                3 }, /* a */
    { { 0x0065, 0x00E9, 0x00E8, 0x00EA, 0x00EB}, 5 }, /* e */
    { { 0x0069, 0x00EE, 0x00EF },                3 }, /* i */
    { { 0x006F, 0x00F4, 0x0153 },                3 }, /* o */
    { { 0x0075, 0x00F9, 0x00FB, 0x00FC },        4 }, /* u */
    { { 0x0063, 0x00E7 },                        2 }, /* c */
    { { 0x0041, 0x00C0, 0x00C2 },                3 }, /* A */
    { { 0x0045, 0x00C9, 0x00C8, 0x00CA, 0x00CB}, 5 }, /* E */
    { { 0x0049, 0x00CE, 0x00CF },                3 }, /* I */
    { { 0x004F, 0x00D4, 0x0152 },                3 }, /* O */
    { { 0x0055, 0x00D9, 0x00DB, 0x00DC },        4 }, /* U */
    { { 0x0043, 0x00C7 },                        2 }, /* C */
    { { 0 },                     0 }
};

/**
 * デンマーク語トグル文字セット
 */
const static toggleSet_t   _toggleSet_da[] = {
    { { 0x0061, 0x00E5, 0x00E6 },                 3 }, /* a */
    { { 0x006F, 0x00F8 },                         2 }, /* o */
    { { 0x0041, 0x00C5, 0x00C6 },                 3 }, /* A */
    { { 0x004F, 0x00D8 },                         2 }, /* O */
    { { 0 },                                      0 }
};

/**
 * フィンランド語トグル文字セット
 */
const static toggleSet_t   _toggleSet_fi[] = {
    { { 0x0061, 0x00E4, 0x00E5 },                 3 }, /* a */
    { { 0x006F, 0x00F6 },                         2 }, /* o */
    { { 0x0041, 0x00C4, 0x00C5 },                 3 }, /* A */
    { { 0x004F, 0x00D6 },                         2 }, /* O */
    { { 0 },                                      0 }
};

/**
 * トルコ語トグル文字セット
 */
const static toggleSet_t   _toggleSet_tr[] = {
    { { 0x0063, 0x00E7 },                         2 }, /* c */
    { { 0x0067, 0x011F },                         2 }, /* g */
    { { 0x0131, 0x0069 },                         2 }, /* i */
    { { 0x006F, 0x00F6 },                         2 }, /* o */
    { { 0x0073, 0x015F },                         2 }, /* s */
    { { 0x0075, 0x00FC },                         2 }, /* u */
    { { 0x0043, 0x00C7 },                         2 }, /* C */
    { { 0x0047, 0x011E },                         2 }, /* G */
    { { 0x0049, 0x0130 },                         2 }, /* I */
    { { 0x004F, 0x00D6 },                         2 }, /* O */
    { { 0x0053, 0x015E },                         2 }, /* S */
    { { 0x0055, 0x00DC },                         2 }, /* U */
    { { 0 },                                      0 }
};

/**
 * ハンガリー語トグル文字セット
 */
const static toggleSet_t   _toggleSet_hu[] = {
    { { 0x0061, 0x00E1 },                         2 }, /* a */
    { { 0x0065, 0x00E9 },                         2 }, /* e */
    { { 0x0069, 0x00ED },                         2 }, /* i */
    { { 0x006F, 0x00F3, 0x00F6, 0x0151 },         4 }, /* o */
    { { 0x0075, 0x00FA, 0x00FC, 0x0171 },         4 }, /* u */
    { { 0x0041, 0x00C1 },                         2 }, /* A */
    { { 0x0045, 0x00C9 },                         2 }, /* E */
    { { 0x0049, 0x00CD },                         2 }, /* I */
    { { 0x004F, 0x00D3, 0x00D6, 0x0150 },         4 }, /* O */
    { { 0x0055, 0x00DA, 0x00DC, 0x0170 },         4 }, /* U */
    { { 0 },                                      0 }
};

/**
 * アラビア語トグル文字セット
 */
const static toggleSet_t   _toggleSet_ar[] = {
    { { 0x0031, 0x0661 },                         2 }, /* 1 */
    { { 0x0032, 0x0662 },                         2 }, /* 2 */
    { { 0x0033, 0x0663 },                         2 }, /* 3 */
    { { 0x0034, 0x0664 },                         2 }, /* 4 */
    { { 0x0035, 0x0665 },                         2 }, /* 5 */
    { { 0x0036, 0x0666 },                         2 }, /* 6 */
    { { 0x0037, 0x0667 },                         2 }, /* 7 */
    { { 0x0038, 0x0668 },                         2 }, /* 8 */
    { { 0x0039, 0x0669 },                         2 }, /* 9 */
    { { 0x0030, 0x0660 },                         2 }, /* 0 */
    { { 0x062d, 0x062e },                         2 }, /*   */
    { { 0x0627, 0x0623, 0x0625, 0x0622 },         4 }, /*   */
    { { 0x0631, 0x0632 },                         2 }, /*   */
    { { 0x0648, 0x0624 },                         2 }, /*   */
    { { 0x0637, 0x0638 },                         2 }, /*   */
    { { 0x0649, 0x0626 },                         2 }, /*   */
    { { 0x062f, 0x0630 },                         2 }, /*   */
    { { 0 },                                      0 }
};

/**
 * ヘブライ語トグル文字セット
 */
const static toggleSet_t   _toggleSet_he[] = {
    { { 0x20aa, 0x20ac },                         2 }, /*   */
    { { 0 },                                      0 }
};

/**
 * ベトナム語トグル文字セット
 */
const static toggleSet_t   _toggleSet_vi[] = {
    { { 0x0061, 0x0103, 0x00e2 }, 3 }, /* a */
    { { 0x0064, 0x0111 },         2 }, /* d */
    { { 0x0065, 0x00ea },         2 }, /* e */
    { { 0x006f, 0x00f4 },         2 }, /* o */
    { { 0x0041, 0x0102, 0x00c2 }, 3 }, /* A */
    { { 0x0044, 0x0110 },         2 }, /* D */
    { { 0x0045, 0x00ca },         2 }, /* E */
    { { 0x004f, 0x00d4 },         2 }, /* O */
    { { 0 },                      0 }
};

/**
 * タイ語トグル文字セット
 */
const static toggleSet_t   _toggleSet_th[] = {
    { { 0x0e45, 0x0030 }, 2 }, /*   */
    { { 0x002f, 0x0031 }, 2 }, /*   */
    { { 0x005f, 0x0032 }, 2 }, /*   */
    { { 0x0e20, 0x0033 }, 2 }, /*   */
    { { 0x0e16, 0x0034 }, 2 }, /*   */
    { { 0x0e04, 0x0035 }, 2 }, /*   */
    { { 0x0e15, 0x0036 }, 2 }, /*   */
    { { 0x0e08, 0x0037 }, 2 }, /*   */
    { { 0x0e02, 0x0038 }, 2 }, /*   */
    { { 0x0e0a, 0x0039 }, 2 }, /*   */
    { { 0x0e38, 0x0e31 }, 2 }, /*   */
    { { 0x0e34, 0x0e36 }, 2 }, /*   */
    { { 0x0e35, 0x0e37 }, 2 }, /*   */
    { { 0x0e48, 0x0e49 }, 2 }, /*   */
    { { 0x002c, 0x002e }, 2 }, /* , */
    { { 0x003f, 0x0021 }, 2 }, /* ? */
    { { 0x0e3f, 0x0e39 }, 2 }, /*   */
    { { 0x0e4d, 0x0e4a }, 2 }, /*   */
    { { 0x0e47, 0x0e4b }, 2 }, /*   */
    { { 0x0e3a, 0x0e4c }, 2 }, /*   */
    { { 0x003b, 0x003a }, 2 }, /* ; */
    { { 0 },              0 }
};

/**
 * ウクライナ語トグル文字セット
 */
const static toggleSet_t   _toggleSet_uk[] = {
    { { 0x0435, 0x0454 }, 2 }, /* е */
    { { 0x0433, 0x0491 }, 2 }, /* г */
    { { 0x0437, 0x0445 }, 2 }, /* з */
    { { 0x0456, 0x0457 }, 2 }, /* ?  */
    { { 0x043B, 0x0434 }, 2 }, /* л */
    { { 0x0415, 0x0404 }, 2 }, /* Е */
    { { 0x0413, 0x0490 }, 2 }, /* Г */
    { { 0x0417, 0x0425 }, 2 }, /* З */
    { { 0x0406, 0x0407 }, 2 }, /* ?  */
    { { 0x041B, 0x0414 }, 2 }, /* Л */
    { { 0 },              0 }
};

/**
 * ルーマニア語トグル文字セット
 */
const static toggleSet_t   _toggleSet_ro[] = {
    { { 0x0074, 0x021b }, 2 }, /* t */
    { { 0x0069, 0x00ee }, 2 }, /* i */
    { { 0x0073, 0x0219 }, 2 }, /* s */
    { { 0x0054, 0x021a }, 2 }, /* T */
    { { 0x0049, 0x00ce }, 2 }, /* I */
    { { 0x0053, 0x0218 }, 2 }, /* S */
    { { 0 },              0 }
};

/**
 * ブルガリア語トグル文字セット
 */
const static toggleSet_t   _toggleSet_bg[] = {
    { { 0x201e, 0x201c }, 2 }, /* ? */
    { { 0 },              0 }
};

/**
 * スロバキア語トグル文字セット
 */
const static toggleSet_t   _toggleSet_sk[] = {
    { { 0x0065, 0x00e9 }, 2 }, /* e */
    { { 0x0072, 0x0155 }, 2 }, /* r */
    { { 0x0074, 0x0165 }, 2 }, /* t */
    { { 0x0079, 0x00fd }, 2 }, /* y */
    { { 0x0075, 0x00fa }, 2 }, /* u */
    { { 0x0069, 0x00ed }, 2 }, /* i */
    { { 0x006f, 0x00f3, 0x00f4 }, 3 }, /* o */
    { { 0x0061, 0x00e1, 0x00e4 }, 3 }, /* a */
    { { 0x0073, 0x0161 }, 2 }, /* s */
    { { 0x0064, 0x010f }, 2 }, /* d */
    { { 0x006c, 0x013e, 0x013a }, 3 }, /* l */
    { { 0x007a, 0x017e }, 2 }, /* z */
    { { 0x0063, 0x010d }, 2 }, /* c */
    { { 0x006e, 0x0148 }, 2 }, /* n */
    { { 0x0045, 0x00c9 }, 2 }, /* E */
    { { 0x0052, 0x0154 }, 2 }, /* R */
    { { 0x0054, 0x0164 }, 2 }, /* T */
    { { 0x0059, 0x00dd }, 2 }, /* Y */
    { { 0x0055, 0x00da }, 2 }, /* U */
    { { 0x0049, 0x00cd }, 2 }, /* I */
    { { 0x004f, 0x00d3, 0x00d4 }, 3 }, /* O */
    { { 0x0041, 0x00c1, 0x00c4 }, 3 }, /* A */
    { { 0x0053, 0x0160 }, 2 }, /* S */
    { { 0x0044, 0x010e }, 2 }, /* D */
    { { 0x004c, 0x013d, 0x0139 }, 3 }, /* L */
    { { 0x005a, 0x017d }, 2 }, /* Z */
    { { 0x0043, 0x010c }, 2 }, /* C */
    { { 0x004e, 0x0147 }, 2 }, /* N */
    { { 0 },              0 }
};

/**
 * セルビア語 -キリル文字- トグル文字セット
 */
const static toggleSet_t   _toggleSet_sr_cyrillic[] = {
    { { 0x002b, 0x002d }, 2 }, /* + */
    { { 0x002a, 0x005f }, 2 }, /* * */
    { { 0 },              0 }
};

/**
 * ギリシャ語 -ギリシャ文字- トグル文字セット
 */
const static toggleSet_t   _toggleSet_gr[] = {
    { { 0x03B5, 0x03AD }, 2 }, /* ε */
    { { 0x03C5, 0x03CD }, 2 }, /* υ */
    { { 0x03B9, 0x03AF }, 2 }, /* ι */
    { { 0x03BF, 0x03CC }, 2 }, /* ο */
    { { 0x03B1, 0x03AC }, 2 }, /* α */
    { { 0x03B7, 0x03AE }, 2 }, /* η */
    { { 0x03C9, 0x03CE }, 2 }, /* ω */
    { { 0x03CA, 0x0390 }, 2 }, /* ? */
    { { 0x03CB, 0x03B0 }, 2 }, /* ? */
    { { 0x0395, 0x0388 }, 2 }, /* Ε */
    { { 0x03A5, 0x038E }, 2 }, /* Υ */
    { { 0x0399, 0x038A }, 2 }, /* Ι */
    { { 0x039F, 0x038C }, 2 }, /* Ο */
    { { 0x0391, 0x0386 }, 2 }, /* Α */
    { { 0x0397, 0x0389 }, 2 }, /* Η */
    { { 0x03A9, 0x038F }, 2 }, /* Ω */
    { { 0 },              0 }
};

/**
 * ヒンディー語 トグル文字セット
 */
const static toggleSet_t   _toggleSet_hi[] = {
    { { 0x0031, 0x0027 }, 2 }, /* 1 */
    { { 0x0032, 0x002C }, 2 }, /* 2 */
    { { 0x0033, 0x002E }, 2 }, /* 3 */
    { { 0x0034, 0x003A }, 2 }, /* 4 */
    { { 0x0035, 0x003B }, 2 }, /* 5 */
    { { 0x0036, 0x0021 }, 2 }, /* 6 */
    { { 0x0037, 0x003F }, 2 }, /* 7 */
    { { 0x0038, 0x0026 }, 2 }, /* 8 */
    { { 0x0039, 0x005F }, 2 }, /* 9 */
    { { 0x0030, 0x002D }, 2 }, /* 0 */
    { { 0x093E, 0x0949 }, 2 }, /*   */
    { { 0x0940, 0x094A }, 2 }, /*   */
    { { 0x0926, 0x091F }, 2 }, /*   */
    { { 0x094D, 0x0943 }, 2 }, /*   */
    { { 0x0902, 0x093C }, 2 }, /*   */
    { { 0x0028, 0x002F }, 2 }, /* ( */
    { { 0x0029, 0x005C }, 2 }, /* ) */
    { { 0x0920, 0x093D }, 2 }, /*   */
    { { 0 },              0 }
};

/**
 * フラマン語 トグル文字セット
 */
const static toggleSet_t   _toggleSet_nl_be[] = {
    { { 0x0061, 0x00E1, 0x00E0, 0x00E2, 0x00E4, 0x00E5 }, 6 }, /* a */
    { { 0x0065, 0x00E9, 0x00E8, 0x00EA, 0x00EB }, 5 }, /* e */
    { { 0x0069, 0x00ED, 0x00EE, 0x00EF }, 4 }, /* i */
    { { 0x006F, 0x00F3, 0x00F4, 0x00F6 }, 4 }, /* o */
    { { 0x0075, 0x00FA, 0x00FB, 0x00FC }, 4 }, /* u */
    { { 0x0063, 0x00E7 }, 2 }, /* c */
    { { 0x006E, 0x00F1 }, 2 }, /* n */
    { { 0x0041, 0x00C1, 0x00C0, 0x00C2, 0x00C4, 0x00C5 }, 6 }, /* A */
    { { 0x0045, 0x00C9, 0x00C8, 0x00CA, 0x00CB }, 5 }, /* E */
    { { 0x0049, 0x00CD, 0x00CE, 0x00CF }, 4 }, /* I */
    { { 0x004F, 0x00D3, 0x00D4, 0x00D6 }, 4 }, /* O */
    { { 0x0055, 0x00DA, 0x00DB, 0x00DC }, 4 }, /* U */
    { { 0x0043, 0x00C7 }, 2 }, /* C */
    { { 0x004E, 0x00D1 }, 2 }, /* N */
    { { 0 },              0 }
};

/**
 * リトアニア語 トグル文字セット
 */
const static toggleSet_t   _toggleSet_lt[] = {
    { { 0x0105, 0x0031 }, 2 }, /* 1 */
    { { 0x010D, 0x0032 }, 2 }, /* 2 */
    { { 0x0119, 0x0033 }, 2 }, /* 3 */
    { { 0x0117, 0x0034 }, 2 }, /* 4 */
    { { 0x012F, 0x0035 }, 2 }, /* 5 */
    { { 0x0161, 0x0036 }, 2 }, /* 6 */
    { { 0x0173, 0x0037 }, 2 }, /* 7 */
    { { 0x016B, 0x0038 }, 2 }, /* 8 */
    { { 0x017E, 0x0039 }, 2 }, /* 9 */
    { { 0x20AC, 0x0030 }, 2 }, /* 0 */
    { { 0x0069, 0x00EC }, 2 }, /* i */
    { { 0x0028, 0x005B }, 2 }, /* [ */
    { { 0x0029, 0x005D }, 2 }, /* ] */
    { { 0x002D, 0x2013 }, 2 }, /*   */
    { { 0x016A, 0x201E }, 2 }, /*   */
    { { 0x017D, 0x201F }, 2 }, /*   */
    { { 0x0022, 0x0027 }, 2 }, /*   */
    { { 0 },              0 }
};

/**
 * ラトビア語 トグル文字セット
 */
const static toggleSet_t   _toggleSet_lv[] = {
    { { 0x0061, 0x0101 }, 2 }, /* a */
    { { 0x0065, 0x0113 }, 2 }, /* e */
    { { 0x0069, 0x012B }, 2 }, /* i */
    { { 0x0075, 0x016B }, 2 }, /* u */
    { { 0x0072, 0x0157 }, 2 }, /* r */
    { { 0x0073, 0x0161 }, 2 }, /* s */
    { { 0x0067, 0x0123 }, 2 }, /* g */
    { { 0x006B, 0x0137 }, 2 }, /* k */
    { { 0x006C, 0x013C }, 2 }, /* l */
    { { 0x007A, 0x017E }, 2 }, /* z */
    { { 0x0063, 0x010D }, 2 }, /* c */
    { { 0x006E, 0x0146 }, 2 }, /* n */
    { { 0x0041, 0x0100 }, 2 }, /* A */
    { { 0x0045, 0x0112 }, 2 }, /* E */
    { { 0x0049, 0x012A }, 2 }, /* I */
    { { 0x0055, 0x016A }, 2 }, /* U */
    { { 0x0052, 0x0156 }, 2 }, /* R */
    { { 0x0053, 0x0160 }, 2 }, /* S */
    { { 0x0047, 0x0122 }, 2 }, /* G */
    { { 0x004B, 0x0136 }, 2 }, /* K */
    { { 0x004C, 0x013B }, 2 }, /* L */
    { { 0x005A, 0x017D }, 2 }, /* Z */
    { { 0x0043, 0x010C }, 2 }, /* C */
    { { 0x004E, 0x0145 }, 2 }, /* N */
    { { 0 },              0 }
};

/**
 * スロベニア語 トグル文字セット
 */
const static toggleSet_t   _toggleSet_sl[] = {
    { { 0x20AC, 0x0024 }, 2 }, /* $ */
    { { 0x00A7, 0x0040 }, 2 }, /* @ */
    { { 0x0023, 0x0025 }, 2 }, /* % */
    { { 0x0028, 0x005B }, 2 }, /* [ */
    { { 0x0029, 0x005D }, 2 }, /* ] */
    { { 0x0065, 0x00E9, 0x00E8, 0x00EB, 0x0113 }, 5 }, /* e */
    { { 0x007A, 0x017E }, 2 }, /* z */
    { { 0x0075, 0x00FC }, 2 }, /* u */
    { { 0x0069, 0x00ED }, 2 }, /* i */
    { { 0x006F, 0x00F3, 0x00F2, 0x00F6, 0x00F4 }, 5 }, /* o */
    { { 0x0061, 0x00E3, 0x00E1 }, 3 }, /* a */
    { { 0x0073, 0x0161 }, 2 }, /* s */
    { { 0x0064, 0x0111 }, 2 }, /* d */
    { { 0x006C, 0x0142 }, 2 }, /* l */
    { { 0x0063, 0x010D, 0x0107 }, 3 }, /* c */
    { { 0x0045, 0x00C9, 0x00C8, 0x00CB, 0x0112 }, 5 }, /* E */
    { { 0x005A, 0x017D }, 2 }, /* Z */
    { { 0x0055, 0x00DC }, 2 }, /* U */
    { { 0x0049, 0x00CD }, 2 }, /* I */
    { { 0x004F, 0x00D3, 0x00D2, 0x00D6, 0x00D4 }, 5 }, /* O */
    { { 0x0041, 0x00C3, 0x00C1 }, 3 }, /* A */
    { { 0x0053, 0x0160 }, 2 }, /* S */
    { { 0x0044, 0x0110 }, 2 }, /* D */
    { { 0x004C, 0x0141 }, 2 }, /* L */
    { { 0x0043, 0x010C, 0x0106 }, 3 }, /* C */
    { { 0 },              0 }
};

/**
 * インド英語 トグル文字セット
 */
const static toggleSet_t   _toggleSet_en_in[] = {
    { { 0x0031, 0x00E1 }, 2 }, /* 1 */
    { { 0x0032, 0x00E3 }, 2 }, /* 2 */
    { { 0x0033, 0x00E9 }, 2 }, /* 3 */
    { { 0x0034, 0x00ED }, 2 }, /* 4 */
    { { 0x0035, 0x00F3 }, 2 }, /* 5 */
    { { 0x0036, 0x00F4 }, 2 }, /* 6 */
    { { 0x0037, 0x00FC }, 2 }, /* 7 */
    { { 0x0038, 0x0161 }, 2 }, /* 8 */

    { { 0x0040, 0x00C1 }, 2 }, /* @ */
    { { 0x0022, 0x00C3 }, 2 }, /* " */
    { { 0x0023, 0x00C9 }, 2 }, /* # */
    { { 0x0024, 0x00CD }, 2 }, /* $ */
    { { 0x0025, 0x00D3 }, 2 }, /* % */
    { { 0x0026, 0x00D4 }, 2 }, /* & */
    { { 0x002F, 0x00DC }, 2 }, /* / */
    { { 0x0028, 0x0160 }, 2 }, /* ( */

    { { 0x002D, 0x2010 }, 2 }, /* - */
    { { 0x002B, 0x002A }, 2 }, /* + */
    { { 0x02BB, 0x2019 }, 2 }, /* ´ */
    { { 0x0027, 0x0060 }, 2 }, /* ´ */
    { { 0 },              0 }
};

/**
 * タミル語 トグル文字セット
 */
const static toggleSet_t   _toggleSet_ta[] = {
    { { 0x002C, 0x0021 }, 2 }, /* , → ! */
    { { 0x002E, 0x003F }, 2 }, /* . → ? */
    { { 0x0022, 0x0027 }, 2 }, /* " → ' */
    { { 0x002F, 0x0025 }, 2 }, /* / → % */
    { { 0x002B, 0x002A }, 2 }, /* + → * */
    { { 0x002D, 0x2013 }, 2 }, /* - → - */
    { { 0x0028, 0x0029 }, 2 }, /* ( → ) */
    { { 0x003B, 0x003A }, 2 }, /* : → ; */
    { { 0 },              0 }
};

/**
 * エストニア語トグル文字セット
 */
const static toggleSet_t   _toggleSet_et[] = {
    { { 0x0061, 0x00E4 }, 2 }, /* a */
    { { 0x0073, 0x0161 }, 2 }, /* s */
    { { 0x0075, 0x00FC }, 2 }, /* u */
    { { 0x007A, 0x017E }, 2 }, /* z */
    { { 0x0041, 0x00C4 }, 2 }, /* A */
    { { 0x0053, 0x0160 }, 2 }, /* S */
    { { 0x0055, 0x00DC }, 2 }, /* U */
    { { 0x005A, 0x017D }, 2 }, /* Z */
    { { 0 },                      0 }
};

const static toggleSet_t   _toggleSet_en_us[] = {
    { { 0x0064, 0x0111 },                                            2 }, /* d */
    { { 0x0069, 0x0131 },                                            2 }, /* i */
    { { 0x006F, 0x01A1, 0x00F8 },                                    3 }, /* o */
    { { 0x0075, 0x01B0 },                                            2 }, /* u */
    { { 0x0044, 0x0110 },                                            2 }, /* D */
    { { 0x0049, 0x0131},                                             2 }, /* I */
    { { 0x004F, 0x01A0, 0x00D8 },                                    3 }, /* O */
    { { 0x0055, 0x01AF },                                            2 }, /* U */
    { { 0x00E6, 0x0153 },                                            2 }, /* ae */
    { { 0x00C6, 0x0152 },                                            2 }, /* AE */
    { { 0x0024, 0x0031 },                                            2 }, /* $ */
    { { 0x0040, 0x0032 },                                            2 }, /* @ */
    { { 0x0023, 0x0033 },                                            2 }, /* # */
    { { 0x002F, 0x0034 },                                            2 }, /* / */
    { { 0x0027, 0x0035 },                                            2 }, /* ' */
    { { 0x0022, 0x0036 },                                            2 }, /* " */
    { { 0x0028, 0x0037 },                                            2 }, /* ( */
    { { 0x0029, 0x0038 },                                            2 }, /* ) */
    { { 0x005C, 0x0039 },                                            2 }, /* \ */
    { { 0x01C0, 0x0030 },                                            2 }, /* | */
    { { 0x2013, 0x002D },                                            2 }, /* - */
    { { 0x002A, 0x02BB },                                            2 }, /* * */
    { { 0x002B, 0x0026 },                                            2 }, /* + */
    { { 0x00D7, 0x00F7 },                                            2 }, /* × */
    { { 0 },                               0 }
};

/**
 * トグル文字セットMgr
 */
const static toggleMgr_t   _toggleMgr[] = {
    { LANG_TYPE_FR_FULL,     (toggleSet_t*)_toggleSet_fr },
    { LANG_TYPE_DE_FULL,     (toggleSet_t*)_toggleSet_de },
    { LANG_TYPE_ES_FULL,     (toggleSet_t*)_toggleSet_es },
    { LANG_TYPE_PT_PT_FULL,  (toggleSet_t*)_toggleSet_pt },
    { LANG_TYPE_PT_BR_FULL,  (toggleSet_t*)_toggleSet_pt },
    { LANG_TYPE_IT_FULL,     (toggleSet_t*)_toggleSet_it },
    { LANG_TYPE_NL_FULL,     (toggleSet_t*)_toggleSet_nl },
    { LANG_TYPE_CS_FULL,     (toggleSet_t*)_toggleSet_cs },
    { LANG_TYPE_PL_FULL,     (toggleSet_t*)_toggleSet_pl },
    { LANG_TYPE_SV_FULL,     (toggleSet_t*)_toggleSet_sv },
    { LANG_TYPE_NO_FULL,     (toggleSet_t*)_toggleSet_no },
    { LANG_TYPE_FR_CA_FULL,  (toggleSet_t*)_toggleSet_fr_ca },
    { LANG_TYPE_DA_FULL,     (toggleSet_t*)_toggleSet_da },
    { LANG_TYPE_FI_FULL,     (toggleSet_t*)_toggleSet_fi },
    { LANG_TYPE_TR_FULL,     (toggleSet_t*)_toggleSet_tr },
    { LANG_TYPE_HU_FULL,     (toggleSet_t*)_toggleSet_hu },
    { LANG_TYPE_AR_FULL,     (toggleSet_t*)_toggleSet_ar },
    { LANG_TYPE_HE_FULL,     (toggleSet_t*)_toggleSet_he },
    { LANG_TYPE_VI_FULL,     (toggleSet_t*)_toggleSet_vi },
    { LANG_TYPE_TH_FULL,     (toggleSet_t*)_toggleSet_th },
    { LANG_TYPE_ES_MX_FULL,  (toggleSet_t*)_toggleSet_es_mx },
    { LANG_TYPE_UK_FULL,     (toggleSet_t*)_toggleSet_uk },
    { LANG_TYPE_RO_FULL,     (toggleSet_t*)_toggleSet_ro },
    { LANG_TYPE_BG_FULL,     (toggleSet_t*)_toggleSet_bg },
    { LANG_TYPE_SK_FULL,     (toggleSet_t*)_toggleSet_sk },
    { LANG_TYPE_SR_CYRILLIC_FULL,  (toggleSet_t*)_toggleSet_sr_cyrillic },
    { LANG_TYPE_GR_FULL,     (toggleSet_t*)_toggleSet_gr },
    { LANG_TYPE_HI_FULL,     (toggleSet_t*)_toggleSet_hi },
    { LANG_TYPE_NL_BE_FULL,     (toggleSet_t*)_toggleSet_nl_be },
    { LANG_TYPE_LT_FULL,     (toggleSet_t*)_toggleSet_lt },
    { LANG_TYPE_LV_FULL,     (toggleSet_t*)_toggleSet_lv },
    { LANG_TYPE_SL_FULL,     (toggleSet_t*)_toggleSet_sl },
    { LANG_TYPE_EN_IN_FULL,  (toggleSet_t*)_toggleSet_en_in },
    { LANG_TYPE_TA_FULL,           (toggleSet_t*)_toggleSet_ta          },
    { LANG_TYPE_EN_US_FULL,        (toggleSet_t*)_toggleSet_en_us       },
    { LANG_TYPE_EN_GB_FULL,        (toggleSet_t*)_toggleSet_en_us       },
    { LANG_TYPE_ET_FULL,           (toggleSet_t*)_toggleSet_et          },
};

#define   _TOGGLEMGR_MAX     (sizeof(_toggleMgr)/sizeof(toggleMgr_t))


/**
 * qwerty キーテーブル
 */
#define      _MODE_NORMAL     0
#define      _MODE_SHIFT      1
#define      _MODE_ALT        2
const static CString* _qwertyKeyTable[] = {
    &englishKeys,            /* normal mode */
    &englishKeysS,           /* shift mode  */
    &englishKeysA            /* alt mode    */
};

static  WCHAR       _prevHead;
static  int         _cursor = 0;

#define _CYCLIC_INC(Now, Max)  ((Now + 1) % Max)

/**
 * @brief キーテーブル取得処理
 */
inline CString*
_getKeys(BOOL& isShift, BOOL& isALT, CString** keytable)
{
    int         mode    = (isShift == TRUE) ? _MODE_SHIFT :
                            (isALT == TRUE) ? _MODE_ALT : _MODE_NORMAL;

    return (CString*)keytable[mode];
}


/**
 * @brief キーテーブル取得処理
 */
inline CString*
_getKeys(BOOL& isShift, BOOL& isALT)
{
    return _getKeys(isShift, isALT, (CString**)_qwertyKeyTable);
}

/**
 * @brief トグルセット取得処理
 */
inline toggleSet_t*
_getToggleSet(int lang, WCHAR letter)
{
    toggleMgr_t*   pMgr = NULL;
    toggleSet_t*   pSet = NULL;
    toggleSet_t*   pRet = NULL;
    int            count;


    /* トグルMgr走査 */
    for(count = 0; count < _TOGGLEMGR_MAX; count++)
    {

        if(_toggleMgr[count].lang_type == lang)
        {
            pMgr = (toggleMgr_t*)(&_toggleMgr[count]);
            pSet = (toggleSet_t*)pMgr->toggleSet;
            break;
        }
    }

    if(pSet != NULL)
    {
        /* トグルセット走査 */
        for(count = 0; pSet[count].count != 0; count++)
        {
            if(pSet[count].letterSet[0] == letter)
            {
                pRet = &pSet[count];
                break;
            }
        }
    }

    return pRet;
}

/**
 * @brief トグル実行メイン
 */
WCHAR
DoToggle(int lang, int buttonIndex, CString& convertedString, BOOL& isShift, BOOL& isALT, CString** keytable)
{
    CString*          pKeys           = _getKeys(isShift, isALT, keytable);
    WCHAR             aLetter         = (*pKeys)[buttonIndex];
    toggleSet_t*      pSet            = NULL;

    if(aLetter == IWNNS_IGNORE_CHAR)
    {
        aLetter = 0x0000;
        _cursor = 0;
    }
    else
    {
        pSet = _getToggleSet(lang, aLetter);

        if( (_prevHead   == aLetter)
         && (pSet        != NULL)
         && (pSet->count != 0))
        {
            /* トグルモード */
            _cursor    = _CYCLIC_INC(_cursor, pSet->count);
            convertedString.SetAt(convertedString.GetLength() - 1, pSet->letterSet[_cursor]);
        
        }
        else
        {
            /* 非トグルモード */
            if(_prevHead != 0x0000)
            {
                isShift          = FALSE;
                isALT            = FALSE;
                pKeys            = _getKeys(isShift, isALT, keytable);
                aLetter          = (*pKeys)[buttonIndex];
            }
            if(aLetter != IWNNS_IGNORE_CHAR)
            {
                if( (pSet        == NULL)
                 || (pSet->count == 0)) {
                    /* 非トグル対象文字 */
                    isShift          = FALSE;
                    isALT            = FALSE;
                }
#ifndef IWNN_SAMPLE_ENV_VC2005
                CString eLetter(aLetter);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
                CString eLetter;
                eLetter.Insert(0, aLetter);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
                convertedString += eLetter;
            }
            _cursor          = 0;
        }
    }

    _prevHead  = aLetter;


    return aLetter;
}

/**
 * @brief トグル実行メイン
 */
WCHAR
DoToggle(int lang, int buttonIndex, CString& convertedString, BOOL& isShift, BOOL& isALT)
{
    return DoToggle(lang, buttonIndex, convertedString, isShift, isALT, (CString**)_qwertyKeyTable);

}

/**
 * @brief トグルリセット
 */
void
ResetToggle(void)
{
    _cursor   = 0;
    _prevHead = 0;
}
