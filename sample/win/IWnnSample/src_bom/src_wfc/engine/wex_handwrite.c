/***********************************************************
  (C) OMRON SOFTWARE CO., Ltd. 2018-2023 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wex_handwrite.c
 *
 *  @brief  iWnn eXtension - handwriting linkage adapter
 *
 */
/***********************************************************/

#include "wex_lib.h"
#include "wex_handwrite.h"

/****************************************************************************/
/*                         STRUCTURE DEFINITION                             */
/****************************************************************************/
/**
 * handwriting language information
 *  - range            : handwriting range
 *  - lang             : language code
 *  - mode             : handwriting mode
 *  - wildcard_flg     : wildcard input flag
 *  - none_forward_flg : forward search limitation flag
 */
static const WEX_HANDWRITE_LANG_INFO WEX_HANDWRITE_LANG_INFO_ARRAY[] = {
    {WEX_HANDWRITE_RANGE_JP_ALL,    WEX_HANDWRITE_LANG_JP, WEX_HANDWRITE_MODE_SENTENCE, 1, 0},    /* 0. Japanese */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_EN, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 1. English(Britain) */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_EN, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 2. English(America) */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_EN, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 3. English(Australia) */
    {WEX_HANDWRITE_RANGE_KR_ALL,    WEX_HANDWRITE_LANG_KR, WEX_HANDWRITE_MODE_SENTENCE, 1, 0},    /* 4. Korean */
    {WEX_HANDWRITE_RANGE_ZH_ALL,    WEX_HANDWRITE_LANG_CN, WEX_HANDWRITE_MODE_SENTENCE, 1, 1},    /* 5. Simplified Chinese */
    {WEX_HANDWRITE_RANGE_ZH_ALL,    WEX_HANDWRITE_LANG_CT, WEX_HANDWRITE_MODE_SENTENCE, 1, 1},    /* 6. Traditional Chinese */
    {WEX_HANDWRITE_RANGE_ZH_ALL,    WEX_HANDWRITE_LANG_CT, WEX_HANDWRITE_MODE_SENTENCE, 1, 1},    /* 7. Chinese(Hong Kong) */
    {WEX_HANDWRITE_RANGE_ZH_ALL,    WEX_HANDWRITE_LANG_CN, WEX_HANDWRITE_MODE_SENTENCE, 1, 1},    /* 8. Chinese(Cantonese) */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_FR, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 9. French */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_FR, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 10.French(Canada) */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_GE, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 11.German */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_ES, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 12.Spanish */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_ES, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 13.Spanish(Mexico) */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_PT, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 14.Portuguese */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_PT, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 15.Portuguese(Brazil) */
    {WEX_HANDWRITE_RANGE_LAT_ALL,   WEX_HANDWRITE_LANG_IT, WEX_HANDWRITE_MODE_SENTENCE, 0, 0},    /* 16.Italian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_RU, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 17.Russian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_NL, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 18.Dutch */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_CS, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 19.Czech */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_PL, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 20.Polish */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_SV, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 21.Swidish */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_NO, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 22.Norwegian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_DA, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 23.Danish */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_FI, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 24.Finnish */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_TR, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 25.Turkish */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_HU, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 26.Hungarian */
    {WEX_HANDWRITE_RANGE_AR_VALID,  WEX_HANDWRITE_LANG_AR, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 27.Arbic */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_VI, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 28.Vietnamese */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_ID, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 29.Indonesian */
    {WEX_HANDWRITE_RANGE_TH_VALID,  WEX_HANDWRITE_LANG_TH, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 30.Thai */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_BG, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 31.Bulgarian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_RO, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 32.Romanian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_MS, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 33.Malaysian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_SK, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 34.Slovakian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_HR, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 35.Croatian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_UK, WEX_HANDWRITE_MODE_SINGLE,   0, 0},    /* 36.Ukrainian */
    {WEX_HANDWRITE_RANGE_EUR_VALID, WEX_HANDWRITE_LANG_GR, WEX_HANDWRITE_MODE_SINGLE,   0, 0}     /* 37.Greek */
};

/****************************************************************************/
/*                          PROTOTYPE DECLARATION                           */
/****************************************************************************/


/****************************************************************************/
/*                            PUBLIC FUNCTION                               */
/****************************************************************************/


/****************************************************************************/
/*                       INTERNAL PUBLIC FUNCTION                           */
/****************************************************************************/
/**
 * @brief   Load the working space.
 *
 * @param   *handle  Recognition handle
 * @param   *ram     Recognition space
 * @param   size     Recognition space size
 *
 * @retval  Success or not
 */
WFC_EXTERN WFC_INT32 wex_hwrc_set_work_space(WFC_UINT32 *handle, WFC_INT8 *ram, WFC_UINT32 size) {
    return HWRC_SetWorkSpace(handle, (char*)ram, size);
}

/**
 * @brief   Set the recognition dictionary, under external recognition dictionary
 *          of non-integration circumstances.
 *
 * @param   *handle    Recognition handle
 * @param   *dic       Recognition dictionary pointer
 * @param   language   Language recognition 
 *
 * @retval  Success or not
 */
WFC_EXTERN WFC_INT32 wex_hwrc_set_recog_dic(WFC_UINT32 *handle, WFC_UINT8 *dic, WFC_UINT16 language) {
    return HWRC_SetRecogDic(handle, dic, language);
}

/**
 * @brief   Set the recognition range. If this function is not called,
 *          the recognition range will be consistent with the dictionary defaulted.
 *
 * @param   *handle  Recognition handle
 * @param   range    Recognition range
 *
 * @retval  Success or not
 */
WFC_EXTERN WFC_INT32 wex_hwrc_set_recog_range(WFC_UINT32 *handle, WFC_UINT32 range) {
    return HWRC_SetRecogRange(handle, range);
}

/**
 * @brief   Set recognition mode.
 *
 * @param   *handle  Recognition handle
 * @param   mode     Recognition mode
 *
 * @retval  Success or Not
 */
WFC_EXTERN WFC_INT32 wex_hwrc_set_recog_mode(WFC_UINT32 *handle, WFC_UINT8 mode) {
    return HWRC_SetRecogMode(handle, mode);
}

/**
 * @brief   Handwriting recognition.
 *
 * @param   *handle  Recognition handle
 * @param   *trace   Trace
 *
 * @retval  Success or Not
 */
WFC_EXTERN WFC_INT32 wex_hwrc_recognize(WFC_UINT32 *handle, WFC_INT16 *trace) {
    return HWRC_Recognize(handle, trace);
}

/**
 * @brief   Get the recognition candidates.
 *
 * @param   *handle       Recognition handle
 * @param   max_cand_num  Maximum candidates
 * @param   *result       Candidate results
 * @param   *score        Candidate results score
 *
 * @retval  Success or Not
 */
WFC_EXTERN WFC_INT32 wex_hwrc_get_result(WFC_UINT32 *handle, WFC_INT16 max_cand_num, WFC_UINT8 *result, WFC_INT32 *score) {
    return HWRC_GetResult(handle, max_cand_num, (char*)result, score);
}

/**
 * @brief   Get current version number.
 *
 * @retval  Current version number (Indicate the string info of version number)
 */
WFC_EXTERN WFC_UINT8 *wex_hwrc_get_version() {
    return (WFC_UINT8*)HWRC_GetVersion();
}

/**
 * @brief   Get handwriting language information.
 *
 * @param   lang       language number
 * @param   lang_info  handwriting language information
 *
 * @retval  =0  success
 * @retval  <0  failure
 */
WFC_EXTERN WFC_INT16 wex_hwrc_get_lang_info(WFC_UINT16 lang, WEX_HANDWRITE_LANG_INFO *lang_info) {
    if (lang < (sizeof(WEX_HANDWRITE_LANG_INFO_ARRAY) / sizeof(WEX_HANDWRITE_LANG_INFO))) {
        *lang_info = WEX_HANDWRITE_LANG_INFO_ARRAY[lang];
    } else {
        return WFC_SET_ERR_CODE(WEX_ERR_INVALID_LANG);
    }

    return 0;
}

/**
 * @brief   Get required RAM size.
 *
 * @retval  RAM size
 */
WFC_EXTERN WFC_UINT32 wex_hwrc_get_ram_size() {
    return WEX_HANDWRITE_REC_RAM_SIZE;
}

