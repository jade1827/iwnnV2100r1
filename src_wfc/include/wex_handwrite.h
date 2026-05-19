/***********************************************************
  (C) OMRON SOFTWARE CO., Ltd. 2018-2023 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wex_handwrite.h
 *
 *  @brief  iWnn eXtension - handwrite recognition engine definition
 *
 */
/***********************************************************/
#ifndef WEX_HANDWRITE_H
#define WEX_HANDWRITE_H

#ifdef __cplusplus
   extern "C" {
#endif /* __cplusplus */

#define WEX_HANDWRITE_REC_RAM_SIZE    (600 * 1024)    /* Ram size for handwriting recognition */

/* Handwriting API error code */
#define WEX_HANDWRITE_ERR_INVALID_PARAMETER           (-1)    /* Invalid parameter */
#define WEX_HANDWRITE_ERR_NOT_ENOUGH_MEMORY           (-2)    /* No enough memory */
#define WEX_HANDWRITE_ERR_INVALID_DATA                (-3)    /* Invalid data */
#define WEX_HANDWRITE_ERR_INVALID_LANGUAGE            (-5)    /* Invalid language */
#define WEX_HANDWRITE_ERR_NOVALID_RESULT             (-20)    /* No valid result */
#define WEX_HANDWRITE_ERR_INVALID_REC_HANDLE         (-21)    /* Invalid Handle */
#define WEX_HANDWRITE_ERR_POINTER_NOT_4BYTES_ALGN    (-22)    /* Pointer which is not 4 bytes align */
#define WEX_HANDWRITE_ERR_INVALID_RANGE              (-23)    /* Invalid recognition range */
#define WEX_HANDWRITE_ERR_INVALID_MODE               (-24)    /* Invalid recognition Mode */

/* Recognition mode */
#define WEX_HANDWRITE_MODE_SINGLE              1    /* Single char recognition */
#define WEX_HANDWRITE_MODE_SENTENCE            2    /* Multi char recognition */
#define WEX_HANDWRITE_MODE_SENTENCE_OVERLAP    3    /* Multi char recognition (Overlap) */

/* Language (Support single and sentence mode) */
#define WEX_HANDWRITE_LANG_CN        1    /* Simplified Chinese */
#define WEX_HANDWRITE_LANG_CT        2    /* Tradtional Chinese */
#define WEX_HANDWRITE_LANG_JP        3    /* Japanese */
#define WEX_HANDWRITE_LANG_KR        4    /* Korean */
#define WEX_HANDWRITE_LANG_EN        5    /* English */
#define WEX_HANDWRITE_LANG_FR        7    /* French */
#define WEX_HANDWRITE_LANG_GE        8    /* German */
#define WEX_HANDWRITE_LANG_PT        9    /* Portuguese */
#define WEX_HANDWRITE_LANG_IT       10    /* Italian */
#define WEX_HANDWRITE_LANG_ES       11    /* Spanish */

/* Language (Support single mode only) */
#define WEX_HANDWRITE_LANG_AR       12    /* Arabic */
#define WEX_HANDWRITE_LANG_TH       13    /* Thai */
#define WEX_HANDWRITE_LANG_NL    0x105    /* Dutch */
#define WEX_HANDWRITE_LANG_DA    0x106    /* Danish */
#define WEX_HANDWRITE_LANG_NO    0x107    /* Norwegian */
#define WEX_HANDWRITE_LANG_SV    0x10A    /* Swedish */
#define WEX_HANDWRITE_LANG_FI    0x10B    /* Finnish */
#define WEX_HANDWRITE_LANG_ID    0x10C    /* Indonesian */
#define WEX_HANDWRITE_LANG_MS    0x10D    /* Malaysian */
#define WEX_HANDWRITE_LANG_PL    0x141    /* Polish */
#define WEX_HANDWRITE_LANG_HU    0x142    /* Hungarian */
#define WEX_HANDWRITE_LANG_CS    0x143    /* Czech */
#define WEX_HANDWRITE_LANG_SK    0x144    /* Slovakian */
#define WEX_HANDWRITE_LANG_RO    0x146    /* Romanian */
#define WEX_HANDWRITE_LANG_TR    0x171    /* Turkish */
#define WEX_HANDWRITE_LANG_HR    0x172    /* Croatian */
#define WEX_HANDWRITE_LANG_RU    0x201    /* Russian */
#define WEX_HANDWRITE_LANG_BG    0x202    /* Bulgarian */
#define WEX_HANDWRITE_LANG_UK    0x203    /* Ukrainian */
#define WEX_HANDWRITE_LANG_GR    0x400    /* Greek */
#define WEX_HANDWRITE_LANG_VI    0x800    /* Vietnamese */

/* Recognition range of Simplified Chinese */
#define WEX_HANDWRITE_RANGE_CN_COMMON           0x00000001    /* Level 1 of GB18030 */
#define WEX_HANDWRITE_RANGE_CN_RARE             0x00000002    /* Leve2 1 of GB18030 */
#define WEX_HANDWRITE_RANGE_CN_GBK34            0x00000004    /* GBK34 */
#define WEX_HANDWRITE_RANGE_CN_GBK              0x00000007    /* GBK */
#define WEX_HANDWRITE_RANGE_CN_GB18030EX        0x00000008    /* GB18030Add */
#define WEX_HANDWRITE_RANGE_CN_GB18030          0x0000000F    /* GB18030 */
#define WEX_HANDWRITE_RANGE_CN_RADICAL          0x00200000    /* Radical */
#define WEX_HANDWRITE_RANGE_CN_LEVEL1_ADD       0x10000000    /* GB18030-2022 level 1 add */
#define WEX_HANDWRITE_RANGE_CN_GBK18030_LEVEL1  0x1000000F    /* GB18030-2022 level 1 */
#define WEX_HANDWRITE_RANGE_CN_LEVEL2_ADD       0x20000000    /* GB18030-2022 level 2 add */
#define WEX_HANDWRITE_RANGE_CN_GBK18030_LEVEL2  0x3000000F    /* GB18030-2022 level 2 */

/* Recognition range of Traditional Chinese */
#define WEX_HANDWRITE_RANGE_TW_COMMON           0x00000001    /* Big5-1 */
#define WEX_HANDWRITE_RANGE_TW_RARE             0x00000002    /* Big5-2 */
#define WEX_HANDWRITE_RANGE_TW_HK               0x00000004    /* HKSCS */

/* Common recognition range of Chinese */
#define WEX_HANDWRITE_RANGE_ZH_NUMERIC          0x00000100    /* Number (0-9) */
#define WEX_HANDWRITE_RANGE_ZH_UCALPHA          0x00000200    /* Upper letter (A-Z) */
#define WEX_HANDWRITE_RANGE_ZH_LCALPHA          0x00000400    /* Lower letter (a-z) */
#define WEX_HANDWRITE_RANGE_ZH_ALPHA            0x00000600    /* All Latin Letters */
#define WEX_HANDWRITE_RANGE_ZH_PUNC_COMMON      0x00000800    /* Common punctuation */
#define WEX_HANDWRITE_RANGE_ZH_PUNC_RARE        0x00001000    /* Rare punctuation */
#define WEX_HANDWRITE_RANGE_ZH_SYM_COMMON       0x00002000    /* Common symbol */
#define WEX_HANDWRITE_RANGE_ZH_SYM_RARE         0x00004000    /* Rare symbol */
#define WEX_HANDWRITE_RANGE_ZH_PUNC_SYM         0x00007800    /* All symbol */
#define WEX_HANDWRITE_RANGE_ZH_GESTURE          0x00008000    /* Gesture */
#define WEX_HANDWRITE_RANGE_ZH_CURSIVE          0x00010000    /* Cursive */
#define WEX_HANDWRITE_RANGE_ZH_ZHUYIN           0x00020000    /* Zhuyin */
#define WEX_HANDWRITE_RANGE_ZH_HIRAGANA         0x00040000    /* HIRAGANA */
#define WEX_HANDWRITE_RANGE_ZH_KATAKANA         0x00080000    /* KATAKANA */
#define WEX_HANDWRITE_RANGE_ZH_ALL              0xFFFFFFFF    /* All range */

/* Recognition range of Japanese */
#define WEX_HANDWRITE_RANGE_JP_KANJI            0x00000001    /* KANJI */
#define WEX_HANDWRITE_RANGE_JP_HIRAGANA         0x00000004    /* HIRAGANA */
#define WEX_HANDWRITE_RANGE_JP_KATAKANA         0x00000008    /* KATAKANA */
#define WEX_HANDWRITE_RANGE_JP_NUMERIC          0x00000100    /* Number (0-9) */
#define WEX_HANDWRITE_RANGE_JP_UCALPHA          0x00000200    /* Upper letter(A-Z) */
#define WEX_HANDWRITE_RANGE_JP_LCALPHA          0x00000400    /* Lower letter (a-z) */
#define WEX_HANDWRITE_RANGE_JP_SYMBOL           0x00000800    /* Symbol */
#define WEX_HANDWRITE_RANGE_JP_GESTURE          0x00001000    /* Gesture */
#define WEX_HANDWRITE_RANGE_JP_ALL              0xFFFFFFFF    /* All range */

/* Recognition range of Korean */
#define WEX_HANDWRITE_RANGE_KR_HANGUL           0x00000001    /* Common hangul */
#define WEX_HANDWRITE_RANGE_KR_JAMO             0x00000004    /* Jamo */
#define WEX_HANDWRITE_RANGE_KR_NUMERIC          0x00000008    /* Number (0-9) */
#define WEX_HANDWRITE_RANGE_KR_UCALPHA          0x00000010    /* Upper letter (A-Z) */
#define WEX_HANDWRITE_RANGE_KR_LCALPHA          0x00000020    /* Lower letter (a-z) */
#define WEX_HANDWRITE_RANGE_KR_SYMBOL           0x00000040    /* Symbol */
#define WEX_HANDWRITE_RANGE_KR_GESTURE          0x00000080    /* Gesture */
#define WEX_HANDWRITE_RANGE_KR_ALL              0xFFFFFFFF    /* All range */

/* Recognition range of latin language */
#define WEX_HANDWRITE_RANGE_LAT_LCASE           0x00000001    /* Lower letter */
#define WEX_HANDWRITE_RANGE_LAT_UCASE           0x00000002    /* Upper letter */
#define WEX_HANDWRITE_RANGE_LAT_NUMERIC         0x00000004    /* Number (0-9) */
#define WEX_HANDWRITE_RANGE_LAT_PUNCTUATION     0x00000100    /* Punctuation */
#define WEX_HANDWRITE_RANGE_LAT_SYMBOL          0x00000200    /* Symbol */
#define WEX_HANDWRITE_RANGE_LAT_GESTURE         0x00004000    /* Gesture */
#define WEX_HANDWRITE_RANGE_LAT_DICTWORD        0x10000000    /* Dictionary word */
#define WEX_HANDWRITE_RANGE_LAT_ALL             0xFFFFFFFF    /* All range */

/* Recognition range of Arabic */
#define WEX_HANDWRITE_RANGE_AR_ARABIC_NUM       0x00000002    /* Arabic number */
#define WEX_HANDWRITE_RANGE_AR_ARABIC_SYMBOL    0x00000004    /* Arabic symbol */
#define WEX_HANDWRITE_RANGE_AR_NUMERIC          0x00000008    /* Number (0-9) */
#define WEX_HANDWRITE_RANGE_AR_LCALPHA          0x00000010    /* Lower letter (a-z) */
#define WEX_HANDWRITE_RANGE_AR_UCALPHA          0x00000020    /* Upper letter (A-Z) */
#define WEX_HANDWRITE_RANGE_AR_SYMBOL           0x00000040    /* Symbol */
#define WEX_HANDWRITE_RANGE_AR_GESTURE          0x00040000    /* Gesture */
#define WEX_HANDWRITE_RANGE_AR_VALID            0x000FFFFF    /* Valid range*/

/* Recognition range of Thai */
#define WEX_HANDWRITE_RANGE_TH_THAICON          0x00000001    /* Thai consonant */
#define WEX_HANDWRITE_RANGE_TH_THAIVOW          0x00000002    /* Thai vowel */
#define WEX_HANDWRITE_RANGE_TH_THAISIGN         0x00000004    /* Thai sign */
#define WEX_HANDWRITE_RANGE_TH_THAIDIGI         0x00000008    /* Thai digit */
#define WEX_HANDWRITE_RANGE_TH_THAITONE         0x00000010    /* Thai tonemark */
#define WEX_HANDWRITE_RANGE_TH_THAICUR          0x00000020    /* Thai currency */
#define WEX_HANDWRITE_RANGE_TH_NUMERIC          0x00000040    /* Number (0-9) */
#define WEX_HANDWRITE_RANGE_TH_LCALPHA          0x00000100    /* Lower letter (a-z) */
#define WEX_HANDWRITE_RANGE_TH_UCALPHA          0x00000200    /* Upper letter (A-Z) */
#define WEX_HANDWRITE_RANGE_TH_SYMBOL           0x00000400    /* Symbol */
#define WEX_HANDWRITE_RANGE_TH_GESTURE          0x00040000    /* Gesture */
#define WEX_HANDWRITE_RANGE_TH_VALID            0x000FFFFF    /* Valid range */

/* Recognition range of Europ language */
#define WEX_HANDWRITE_RANGE_EUR_LCASE           0x00000001    /* Lower letter */
#define WEX_HANDWRITE_RANGE_EUR_UCASE           0x00000002    /* Upper letter */
#define WEX_HANDWRITE_RANGE_EUR_NUMERIC         0x00010000    /* Number (0-9) */
#define WEX_HANDWRITE_RANGE_EUR_SYMBOL          0x00020000    /* Symbol */
#define WEX_HANDWRITE_RANGE_EUR_GESTURE         0x00040000    /* Gesture */
#define WEX_HANDWRITE_RANGE_EUR_VALID           0x000FFFFF    /* Valid range */

/* Handwriting API */
int HWRC_SetWorkSpace(unsigned int *pHandle, char *pcRam, int lRamSize);
int HWRC_Recognize(unsigned int * pHandle, short *pnPoint);
int HWRC_GetResult(unsigned int *pHandle, int iMaxCandNum, char *pResult, int *pScore);
int HWRC_SetRecogMode(unsigned int *pHandle, int iType);
int HWRC_SetRecogDic(unsigned int *pHandle, const unsigned char *pbDic ,int iLanguage);
int HWRC_SetRecogRange(unsigned int *pHandle, unsigned int dwRange);
char* HWRC_GetVersion(void);

#ifdef __cplusplus
   }
#endif /* __cplusplus */

#endif /* WEX_HANDWRITE_H */
