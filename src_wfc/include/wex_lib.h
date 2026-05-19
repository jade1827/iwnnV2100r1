/***********************************************************
  (C) OMRON SOFTWARE CO., Ltd. 2018-2023 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wex_lib.h
 *
 *  @brief  iWnn eXtension - public header file
 *
 */
/***********************************************************/
#ifndef WEX_LIB_H
#define WEX_LIB_H

#include "wfc_lib.h"
#include "wfc_common.h"

#ifdef __cplusplus
   extern "C" {
#endif /* __cplusplus */

#define WEX_VERSION "iWnn eXtension Version.1.4.0"


/****************************************************************************/
/*                             DEFINITION                                   */
/****************************************************************************/
/** error definition */
#define WEX_ERR_INVALID_LANG                        0x1000    /**< language specification is invalid */
#define WEX_ERR_PARAM_NULL_FILE                     0x1001    /**< NULL is specified for file path */
#define WEX_ERR_INVALID_WILDCARD                    0x1002    /**< wildcard specification is invalid */
#define WEX_ERR_PARAM_NULL_LANG_INFO                0x1003    /**< NULL is specified for handwritten language information */
#define WEX_ERR_HANDWRITE_SET_WORK_SPACE            0x1100    /**< handwriting engine API error (HWRC_SetWorkSpace()) */
#define WEX_ERR_HANDWRITE_SET_RECOG_MODE            0x1101    /**< handwriting engine API error (HWRC_SetRecogMode()) */
#define WEX_ERR_HANDWRITE_SET_RECOG_DIC             0x1102    /**< handwriting engine API error (HWRC_SetRecogDic()) */
#define WEX_ERR_HANDWRITE_SET_RECOG_RANGE           0x1103    /**< handwriting engine API error (HWRC_SetRecogRange()) */
#define WEX_ERR_HANDWRITE_RECOGNIZE                 0x1104    /**< handwriting engine API error (HWRC_Recognize()) */
#define WEX_ERR_HANDWRITE_GET_RESULT                0x1105    /**< handwriting engine API error (HWRC_GetResult()) */

/**
 * maximum number of handwriting recognition result
 *
 * - Maximum：10
 * - Minimum： 1
 * - Default： 3
 */
#ifndef WEX_MAX_CAND_NUM
#define WEX_MAX_CAND_NUM    3
#endif /* WEX_MAX_CAND_NUM */

/** handwriting recognition score lower limit */
#define WEX_MIN_CAND_LIMIT_SCORE_NUM    1

/** handwriting recognition score upper limit */
#define WEX_MAX_CAND_LIMIT_SCORE_NUM    99

/** maximum number of characters of handwriting recognition */
#define WEX_MAX_HANDWRITE_LEN       31

/**< maximum string buffer size of handwriting recognition */
#define WEX_MAX_HANDWRITE_BUFFER_SIZE   (((WEX_MAX_HANDWRITE_LEN * 6) + 1) * WEX_MAX_CAND_NUM)

/** language number */
#define WEX_LANGUAGE_JA       0    /**< Japanese */
#define WEX_LANGUAGE_EN_GB    1    /**< English (Britain) */
#define WEX_LANGUAGE_EN_US    2    /**< English (America) */
#define WEX_LANGUAGE_EN_AU    3    /**< English (Australia) */
#define WEX_LANGUAGE_KO       4    /**< Korean */
#define WEX_LANGUAGE_ZH_CN    5    /**< Simplified Chinese */
#define WEX_LANGUAGE_ZH_TW    6    /**< Traditional Chinese */
#define WEX_LANGUAGE_ZH_HK    7    /**< Chinese (Hong Kong) */
#define WEX_LANGUAGE_ZH_GD    8    /**< Chinese (Cantonese) */
#define WEX_LANGUAGE_FR       9    /**< French */
#define WEX_LANGUAGE_FR_CA   10    /**< French (Canada) */
#define WEX_LANGUAGE_DE      11    /**< German */
#define WEX_LANGUAGE_ES_ES   12    /**< Spanish */
#define WEX_LANGUAGE_ES_MX   13    /**< Spanish (Mexico) */
#define WEX_LANGUAGE_PT      14    /**< Portuguese */
#define WEX_LANGUAGE_PT_BR   15    /**< Portuguese (Brazil) */
#define WEX_LANGUAGE_IT      16    /**< Italian */
#define WEX_LANGUAGE_RU      17    /**< Russian */
#define WEX_LANGUAGE_NL      18    /**< Dutch */
#define WEX_LANGUAGE_CS      19    /**< Czech */
#define WEX_LANGUAGE_PL      20    /**< Polish */
#define WEX_LANGUAGE_SV      21    /**< Swedish */
#define WEX_LANGUAGE_NO      22    /**< Norwegian */
#define WEX_LANGUAGE_DA      23    /**< Danish */
#define WEX_LANGUAGE_FI      24    /**< Finnish */
#define WEX_LANGUAGE_TR      25    /**< Turkish */
#define WEX_LANGUAGE_HU      26    /**< Hungarian */
#define WEX_LANGUAGE_AR      27    /**< Arabic */
#define WEX_LANGUAGE_VI      28    /**< Vietnamese */
#define WEX_LANGUAGE_ID      29    /**< Indonesian */
#define WEX_LANGUAGE_TH      30    /**< Thai */
#define WEX_LANGUAGE_BG      31    /**< Bulgarian */
#define WEX_LANGUAGE_RO      32    /**< Romanian */
#define WEX_LANGUAGE_MS      33    /**< Malaysian */
#define WEX_LANGUAGE_SK      34    /**< Slovakian */
#define WEX_LANGUAGE_HR      35    /**< Croatian */
#define WEX_LANGUAGE_UK      36    /**< Ukrainian */
#define WEX_LANGUAGE_GR      37    /**< Greek */


/****************************************************************************/
/*                        STRUCTURE DEFINITION                              */
/****************************************************************************/
/** handwriting language information structure */
typedef struct {
    WFC_UINT32 range;    /**< recognition range */
    WFC_UINT16 lang;     /**< language code */
    WFC_UINT8  mode;     /**< recognition mode */
    /**
     * wildcard input flag
     *  0:wildcard input OFF, 1:wildcard input ON
     */
    WFC_UINT8 wildcard_flg;
    /**
     * forward search limitation flag
     *  0:allow forward search, 1:limit forward search
     */
    WFC_UINT8 none_forward_flg;
} WEX_HANDWRITE_LANG_INFO;


/****************************************************************************/
/*                          EXTERN DECLARATION                              */
/****************************************************************************/
/** API error number */
WFC_EXTERN WFC_INT32 wex_errno;

/***********************************************************/
/*              API related to common process              */
/***********************************************************/


/***********************************************************/
/*              API related to handwriting                 */
/***********************************************************/
WFC_EXTERN WFC_INT16 wex_handwrite_init(WFC_UINT8 *wfc_class);
WFC_EXTERN WFC_VOID  wex_handwrite_destroy(WFC_UINT8 *wfc_class);
WFC_EXTERN WFC_INT16 wex_handwrite_set_range(WFC_UINT8 *wfc_class, WFC_UINT16 lang, WFC_UINT8 *file);
WFC_EXTERN WFC_INT16 wex_handwrite_set_range_detail(WFC_UINT8 *wfc_class, WEX_HANDWRITE_LANG_INFO *lang_info, WFC_UINT8 *file);
WFC_EXTERN WFC_INT16 wex_handwrite_set_wildcard(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_UINT8 *wildcard);
WFC_EXTERN WFC_INT16 wex_handwrite_set_trace(WFC_UINT8 *wfc_class, WFC_INT16 *trace, WFC_UINT8 *recognized_str, WFC_UINT8 *buf, WFC_UINT16 buf_size);
WFC_EXTERN WFC_INT16 wex_handwrite_set_trace_with_score(WFC_UINT8 *wfc_class, WFC_INT16 *trace, WFC_UINT8 *recognized_str, WFC_UINT8 *buf, WFC_UINT16 buf_size, WFC_UINT32 *score, WFC_UINT8 limit_score);

WFC_EXTERN WFC_INT32 wex_hwrc_set_work_space(WFC_UINT32 *handle, WFC_INT8 *ram, WFC_UINT32 size);
WFC_EXTERN WFC_INT32 wex_hwrc_set_recog_dic(WFC_UINT32 *handle, WFC_UINT8 *dic, WFC_UINT16 language);
WFC_EXTERN WFC_INT32 wex_hwrc_set_recog_range(WFC_UINT32 *handle, WFC_UINT32 range);
WFC_EXTERN WFC_INT32 wex_hwrc_set_recog_mode(WFC_UINT32 *handle, WFC_UINT8 mode);
WFC_EXTERN WFC_INT32 wex_hwrc_recognize(WFC_UINT32 *handle, WFC_INT16 *trace);
WFC_EXTERN WFC_INT32 wex_hwrc_get_result(WFC_UINT32 *handle, WFC_INT16 max_cand_num, WFC_UINT8 *result, WFC_INT32 *score);
WFC_EXTERN WFC_UINT8 *wex_hwrc_get_version();
WFC_EXTERN WFC_INT16 wex_hwrc_get_lang_info(WFC_UINT16 lang, WEX_HANDWRITE_LANG_INFO *lang_info);
WFC_EXTERN WFC_UINT32 wex_hwrc_get_ram_size();

#ifdef __cplusplus
   }
#endif /* __cplusplus */

#endif /* WEX_LIB_H */
