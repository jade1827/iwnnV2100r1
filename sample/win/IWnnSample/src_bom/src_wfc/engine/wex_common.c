/***********************************************************
  (C) OMRON SOFTWARE CO., Ltd. 2018-2023 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wex_common.c
 *
 *  @brief  iWnn eXtension - common processing
 *
 */
/***********************************************************/

#include "wex_lib.h"

/****************************************************************************/
/*                             DEFINITION                                   */
/****************************************************************************/
/** handle size for handwriting recognition */
#define WEX_HANDLE_SIZE     (128 * sizeof(WFC_UINT32))
/** character code of Tab */
#define WEX_CHAR_TAB        0x0900
/** stack size required for sort processing */
#define WEX_SORT_STACK_SIZE 10

/** get UTF-16BE character code from WFC_CHAR array */
#define WEX_GET_CHAR_CODE(x) (WFC_CHAR)(((*(x) & 0x00FF) << 8) + ((*(x) & 0xFF00) >> 8))
/** check whether it is a control character */
#define WEX_IS_CONTROL_CHAR(x) ((((x)[0] == 0x00) && ((x)[1] <= 0x20)) ? 1 : 0)

/****************************************************************************/
/*                      GLOBAL VALIABLE DEFINITION                          */
/****************************************************************************/
WFC_INT32 wex_errno = 0;


/****************************************************************************/
/*                          PROTOTYPE DECLARATION                           */
/****************************************************************************/
/** wildcard input filtering function */
static WFC_INT16 wex_wildcard_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
static WFC_INT16 wex_wildcard_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);
/** forward search filtering function */
static WFC_INT16 wex_forward_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
static WFC_INT16 wex_forward_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);
/** sort the flexible character set */
static WFC_VOID wex_i_sort_charset(NJ_CHARSET *charset, NJ_INT16 left, NJ_INT16 right);
/** delete duplicate of flexible character set */
static WFC_UINT16 wex_i_dedupe(NJ_CHARSET *charset, WFC_UINT16 count);

/****************************************************************************/
/*                             PUBLIC FUNCTION                              */
/****************************************************************************/
/**
 * @brief Handwriting linkage initializa API.
 *
 * @param[in,out]    *wfc_class    pointer of WFC_CLASS area
 *
 * @retval    =0    success
 * @retval    <0    failure
 *
 * @note
 *  - 
 */
WFC_EXTERN WFC_INT16 wex_handwrite_init(WFC_UINT8 *wfc_class) {
    WFC_HANDWRITE_AREA *handwrite_area;    /* handwriting linkage work area */
    WFC_UINT32         ram_size;           /* RAM size */
    WFC_INT32          ret;                /* API return value */

    /*******************************/
    /*  Parameter Check & Initial  */
    /*******************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    handwrite_area = &(((WFC_CLASS*)wfc_class)->handwrite_area);

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (handwrite_area->handle == NULL) {
        /* allocate handle area */
        handwrite_area->handle = (WFC_UINT32*)wfc_sys_malloc(WEX_HANDLE_SIZE, ((WFC_CLASS *)wfc_class)->func_allocator);
        if (handwrite_area->handle == NULL) {
            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC);
        }
    }
    wfc_sys_memset(handwrite_area->handle, 0x00, WEX_HANDLE_SIZE);

    ram_size = wex_hwrc_get_ram_size();
    if (handwrite_area->ram == NULL) {
        /* allocate RAM area */
        handwrite_area->ram = (WFC_INT8*)wfc_sys_malloc(ram_size, ((WFC_CLASS *)wfc_class)->func_allocator);
        if (handwrite_area->ram == NULL) {
            wfc_sys_free(handwrite_area->handle, ((WFC_CLASS *)wfc_class)->func_allocator); /*NCH*/
            handwrite_area->handle = NULL; /*NCH*/
            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
        }
    }
    wfc_sys_memset(handwrite_area->ram, 0x00, ram_size);

    /* set work area */
    ret = wex_hwrc_set_work_space(handwrite_area->handle, handwrite_area->ram, ram_size);
    if (ret < 0) {
        wfc_sys_free(handwrite_area->ram, ((WFC_CLASS *)wfc_class)->func_allocator); /*NCH*/
        wfc_sys_free(handwrite_area->handle, ((WFC_CLASS *)wfc_class)->func_allocator); /*NCH*/
        handwrite_area->ram = NULL; /*NCH*/
        handwrite_area->handle = NULL; /*NCH*/
        wex_errno = ret; /*NCH*/
        return WFC_SET_ERR_CODE(WEX_ERR_HANDWRITE_SET_WORK_SPACE); /*NCH*/
    }

    return 0;
}

/**
 * @brief Handwriting linkage finalize API.
 *
 * @param[in,out]    *wfc_class    pointer of WFC_CLASS area
 *
 * @note
 *  - 
 */
WFC_EXTERN WFC_VOID wex_handwrite_destroy(WFC_UINT8 *wfc_class) {
    WFC_HANDWRITE_AREA *handwrite_area;    /* handwriting linkage work area */

    /*******************************/
    /*  Parameter Check & Initial  */
    /*******************************/
    if (wfc_class == NULL) {
        return;
    }

    handwrite_area = &(((WFC_CLASS*)wfc_class)->handwrite_area);

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (handwrite_area->dic != NULL) {
        /* release loaded dictionary */
        wfc_sys_free(handwrite_area->dic, ((WFC_CLASS *)wfc_class)->func_allocator);
        handwrite_area->dic = NULL;
    }

    if (handwrite_area->ram != NULL) {
        /* release RAM area */
        wfc_sys_free(handwrite_area->ram, ((WFC_CLASS *)wfc_class)->func_allocator);
        handwrite_area->ram = NULL;
    }

    if (handwrite_area->handle != NULL) {
        /* release handle area */
        wfc_sys_free(handwrite_area->handle, ((WFC_CLASS *)wfc_class)->func_allocator);
        handwrite_area->handle = NULL;
    }

    /* clear filtering function */
    handwrite_area->wildcard_filter1 = NULL;
    handwrite_area->wildcard_filter3 = NULL;
    handwrite_area->forward_filter1 = NULL;
    handwrite_area->forward_filter3 = NULL;

    /* turn off the wildcard input flag */
    handwrite_area->wildcard_flg = 0;

    return;
}

/**
 * @brief Handwriting language setting API.
 *
 * @param[in,out]    *wfc_class    pointer of WFC_CLASS area
 * @param[in]        lang          language number
 * @param[in]        *file         file path of a dictionary for handwriting
 *
 * @retval    =0     success
 * @retval    <0     failure
 *
 * @note
 *  -
 */
WFC_EXTERN WFC_INT16 wex_handwrite_set_range(WFC_UINT8 *wfc_class, WFC_UINT16 lang, WFC_UINT8 *file) {
    WEX_HANDWRITE_LANG_INFO lang_info;    /* handwriting language information */
    WFC_INT16               ret;          /* API return value */

    /* obtain language information */
    ret = wex_hwrc_get_lang_info(lang, &lang_info);
    if (ret < 0) {
        return ret;
    }

    return wex_handwrite_set_range_detail(wfc_class, &lang_info, file);
}

/**
 * @brief Handwriting language advanced setting API.
 *
 * @param[in,out]    *wfc_class    pointer of WFC_CLASS area
 * @param[in]        lang_info     handwriting language information
 * @param[in]        *file         file path of a dictionary for handwriting
 *
 * @retval    =0     success
 * @retval    <0     failure
 *
 * @note
 *  - 手書き用辞書ロード後にエラーが発生しても
 *    wex_handwrite_destroyで解放できるため、本API内では解放しない
 */
WFC_EXTERN WFC_INT16 wex_handwrite_set_range_detail(WFC_UINT8 *wfc_class, WEX_HANDWRITE_LANG_INFO *lang_info, WFC_UINT8 *file) {
    WFC_CLASS          *wfc;               /* WFC_CLASS pointer */
    WFC_HANDWRITE_AREA *handwrite_area;    /* handwriting linkage work area */
    WFC_INT32          ret;                /* API return value */

    /*******************************/
    /*  Parameter Check & Initial  */
    /*******************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (lang_info == NULL) {
        return WFC_SET_ERR_CODE(WEX_ERR_PARAM_NULL_LANG_INFO);
    }
    if (file == NULL) {
        return WFC_SET_ERR_CODE(WEX_ERR_PARAM_NULL_FILE);
    }

    wfc = (WFC_CLASS*)wfc_class;
    handwrite_area = &(wfc->handwrite_area);

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* initialize work area */
    ret = wex_handwrite_init(wfc_class);
    if (ret < 0) {
        return ret; /*NCH*/
    }

    if (handwrite_area->dic != NULL) {
        /* release loaded dictionary */
        wfc_sys_free(handwrite_area->dic, wfc->func_allocator);
        handwrite_area->dic = NULL;
    }

    /* load handwriting dictionary file */
    ret = wfc_com_read_binary(wfc, file, &(handwrite_area->dic));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_READ);
    }

    /* set handwriting dictionary */
    ret = wex_hwrc_set_recog_dic(handwrite_area->handle, handwrite_area->dic, lang_info->lang);
    if (ret < 0) {
        wex_errno = ret;
        return WFC_SET_ERR_CODE(WEX_ERR_HANDWRITE_SET_RECOG_DIC);
    }

    /* set recognition mode */
    ret = wex_hwrc_set_recog_mode(handwrite_area->handle, lang_info->mode);
    if (ret < 0) {
        wex_errno = ret;
        return WFC_SET_ERR_CODE(WEX_ERR_HANDWRITE_SET_RECOG_MODE);
    }

    /* set recognition range */
    ret = wex_hwrc_set_recog_range(handwrite_area->handle, lang_info->range);
    if (ret < 0) {
        wex_errno = ret; /* NCH */
        return WFC_SET_ERR_CODE(WEX_ERR_HANDWRITE_SET_RECOG_RANGE); /* NCH */
    }

    /* set wildcard filtering function */
    if (lang_info->wildcard_flg == 0) {
        handwrite_area->wildcard_filter1 = NULL;
        handwrite_area->wildcard_filter3 = NULL;
    } else {
        handwrite_area->wildcard_filter1 = (WFC_VOID*)wex_wildcard_filter_phase1;
        handwrite_area->wildcard_filter3 = (WFC_VOID*)wex_wildcard_filter_phase3;
    }

    /* set forward search filtering function */
    if (lang_info->none_forward_flg == 0) {
        handwrite_area->forward_filter1 = NULL;
        handwrite_area->forward_filter3 = NULL;
    } else {
        handwrite_area->forward_filter1 = (WFC_VOID*)wex_forward_filter_phase1;
        handwrite_area->forward_filter3 = (WFC_VOID*)wex_forward_filter_phase3;
    }

    return 0;
}

/**
 * @brief Wildcard input setting API.
 *
 * @param[in,out]    *wfc_class    pointer of WFC_CLASS area
 * @param[in]        dic_set_num   dictionary set number
 * @param[in]        *wildcard     wildcard character
 *
 * @retval    =0    success
 * @retval    <0    failure
 *
 * @note
 *  - 
 */
WFC_EXTERN WFC_INT16 wex_handwrite_set_wildcard(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_UINT8 *wildcard) {
    WFC_CLASS        *wfc;           /* WFC_CLASS pointer */
    WFC_DIC_SET_INFO *dicsetinfo;    /* dictionary set information area */
    WFC_INT16        ret;            /* API return value */

    /*******************************/
    /*  Parameter Check & Initial  */
    /*******************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* obtain dictionary set information of specified */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    dicsetinfo->wildcard[0] = WFC_CHAR_NUL;
    dicsetinfo->wildcard_len = 0;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* unset if NULL */
    if (wildcard == NULL) {
        return 0;
    }

    /* convert to internal code and set */
    ret = wfc_com_convert_internal(wfc, wildcard, dicsetinfo->wildcard, sizeof(dicsetinfo->wildcard));
    if (ret <= 0) {
        return ret;
    }
    if (wfc_sys_nj_charlen(dicsetinfo->wildcard) != 1) {
        /* error if not specifying one character */
        dicsetinfo->wildcard[0] = WFC_CHAR_NUL;
        return WFC_SET_ERR_CODE(WEX_ERR_INVALID_WILDCARD);
    }
    dicsetinfo->wildcard_len = wfc_sys_nj_strlen(dicsetinfo->wildcard);

    return 0;
}

/**
 * @brief Handwriting recognition API
 *
 * @param[in,out]    *wfc_class       pointer of WFC_CLASS area
 * @param[in]        *trace           trace information
 * @param[in]        *recognized_str  recognized string
 * @param[out]       *buf             recognized string buffer
 * @param[in]        size             recognized string buffer size
 *
 * @retval    >0     recognized string length
 * @retval    =0     control character
 * @retval    <0     failure
 *
 * @note
 *  - 
 */
WFC_EXTERN WFC_INT16 wex_handwrite_set_trace(WFC_UINT8 *wfc_class, WFC_INT16 *trace, WFC_UINT8 *recognized_str, WFC_UINT8 *buf, WFC_UINT16 buf_size) {
    return wex_handwrite_set_trace_with_score(wfc_class, trace, recognized_str, buf, buf_size, NULL, WEX_MIN_CAND_LIMIT_SCORE_NUM);
}

/**
 * @brief Handwriting recognition API
 *
 * @param[in,out]    *wfc_class       pointer of WFC_CLASS area
 * @param[in]        *trace           trace information
 * @param[in]        *recognized_str  recognized string
 * @param[out]       *buf             recognized string buffer
 * @param[in]        buf_size         recognized string buffer size
 * @param[out]       *score           recognized string score
 * @param[in]        limit_score      recognized string limit score
 *
 * @retval    >0     recognized string length
 * @retval    =0     control character
 * @retval    <0     failure
 *
 * @note
 *  - 
 */
WFC_EXTERN WFC_INT16 wex_handwrite_set_trace_with_score(WFC_UINT8 *wfc_class, WFC_INT16 *trace, WFC_UINT8 *recognized_str, WFC_UINT8 *buf, WFC_UINT16 buf_size, WFC_UINT32 *score, WFC_UINT8 limit_score) {
    WFC_CLASS          *wfc;                                  /* WFC_CLASS pointer */
    WFC_HANDWRITE_AREA *handwrite_area;                       /* handwriting linkage work area */
    WFC_INT32          cand_score[WEX_MAX_CAND_NUM] = {0};    /* handwriting candidate score */
    WFC_INT32          ret_32;                                /* API return value for 32bit */
    WFC_CHAR           *p_result;                             /* recognized string pointer */
    WFC_CHAR           *candidate[WEX_MAX_CAND_NUM];          /* handwriting recognition result */
    WFC_UINT16         charset_count = 0;                     /* number of flexible character */
    WFC_INT16          len;                                   /* recognized string length */
    WFC_INT16          ret;                                   /* API return value for 16bit */
    WFC_INT16          i, j;                                  /* roop variable */
    WFC_UINT8          input[WFC_MAX_BUFFER_SIZE];            /* input string */
    WFC_UINT8          result[((WFC_MAX_LEN + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE) * WEX_MAX_CAND_NUM];    /* recognized string */
    WFC_UINT8          result_utf8[WEX_MAX_HANDWRITE_BUFFER_SIZE];    /* recognized string */
    WFC_UINT8          score_cnt;                             /* handwriting score count */
    WFC_UINT8          cand_limit_score;                      /* recognized candidate string limit score */

    /*******************************/
    /*  Parameter Check & Initial  */
    /*******************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if ((trace == NULL) && (recognized_str == NULL)) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INPUT);
    }
    if (buf == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_BUF);
    }
    /* limit_score range */
    if ((limit_score >= WEX_MIN_CAND_LIMIT_SCORE_NUM) && (limit_score <= WEX_MAX_CAND_LIMIT_SCORE_NUM)) {
        cand_limit_score = limit_score;
    } else {
        cand_limit_score = WEX_MIN_CAND_LIMIT_SCORE_NUM;
    }

    wfc = (WFC_CLASS*)wfc_class;
    handwrite_area = &(wfc->handwrite_area);

    /* confirm setting of used dictionary set information */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    wfc_sys_memset(result, 0x00, sizeof(result));
    wfc_sys_memset(result_utf8, 0x00, sizeof(result_utf8));

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (trace != NULL) {
        /* handwriting recognition */
        ret_32 = wex_hwrc_recognize(handwrite_area->handle, trace);
        if (ret_32 < 0) {
            wex_errno = ret_32; /* NCH */
            return WFC_SET_ERR_CODE(WEX_ERR_HANDWRITE_RECOGNIZE); /* NCH */
        }

        /* obtain handwriting recognition result */
        ret_32 = wex_hwrc_get_result(handwrite_area->handle, WEX_MAX_CAND_NUM, result_utf8, cand_score);
        if (ret_32 < 0) {
            wex_errno = ret_32; /* NCH */
            return WFC_SET_ERR_CODE(WEX_ERR_HANDWRITE_GET_RESULT); /* NCH */
        }

        /* initialize score area */
        if (score != NULL) {
            for (j = 0; j < WEX_MAX_CAND_NUM; j++) {
                score[j] = 0;
            }
        }

        /* convert character encoding */
        i = 0;
        len = 0;
        score_cnt = 0;
        if (score != NULL) {
            /* get handwriting recognition with score */
            for (j = 0; j < WEX_MAX_CAND_NUM; j++) {
                if (cand_score[j] >= (WFC_INT32)cand_limit_score) {
                    /* convert handwriting recognition result to internal character encoding one by one */
                    ret = wfc_com_utf8_to_utf16(&result_utf8[i], &result[len], 0xBE, (WFC_UINT16)(sizeof(result) - len));
                    if (ret < 0) {
                        return ret; /*NCH*/
                    }
                    len += (ret + WFC_UTF16_CHAR_SIZE);

                    score[score_cnt] = (WFC_UINT32)cand_score[j];
                    score_cnt++;

                    while ((i < sizeof(result_utf8)) && (result_utf8[i] != 0)) {
                        i++;
                    }
                    if (i >= sizeof(result_utf8)) {
                        break;
                    }
                    i++;
                }
            }

        } else {
            /* get handwriting recognition only */
            for (j = 0; j < WEX_MAX_CAND_NUM; j++) {
                /* convert handwriting recognition result to internal character encoding one by one */
                ret = wfc_com_utf8_to_utf16(&result_utf8[i], &result[len], 0xBE, (WFC_UINT16)(sizeof(result) - len));
                if (ret < 0) {
                    return ret; /*NCH*/
                }
                len += (ret + WFC_UTF16_CHAR_SIZE);

                while ((i < sizeof(result_utf8)) && (result_utf8[i] != 0)) {
                    i++;
                }
                if (i >= sizeof(result_utf8)) {
                    break;
                }
                i++;
            }
        }

        /* control characters return results
           no further processing is done */
        if (WEX_IS_CONTROL_CHAR(result) != 0) {
            wfc_com_convert_external(wfc, (WFC_CHAR*)result, buf, buf_size, WFC_CAPITALIZE_OFF);
            return 0;
        }

        /* obtain handwriting recognition candidate */
        p_result = (WFC_CHAR*)result;
        for (i = 0; i < WEX_MAX_CAND_NUM; i++) {
            candidate[i] = p_result;
            for (j = 0; j < WEX_MAX_HANDWRITE_LEN; j++) {
                if (*p_result == WFC_CHAR_NUL) {
                    break;
                }
                p_result++;
            }
            if (j == WEX_MAX_HANDWRITE_LEN) {
                *p_result = WFC_CHAR_NUL; /*NCH*/
            }

            p_result++;
        }

        /* extract characters of flexible setting */
        while (*candidate[0] != WFC_CHAR_NUL) {
            if (WFC_CHAR_LEN(candidate[0]) == 1) {
                for (i = 1; i < WEX_MAX_CAND_NUM; i++) {
                    if ((*candidate[i] != WFC_CHAR_NUL) && (*candidate[i] != *candidate[0])) {
                        wfc_sys_nj_strncpy((WFC_UINT16*)handwrite_area->charset[charset_count].from, candidate[0], 1);
                        wfc_sys_nj_strncpy((WFC_UINT16*)handwrite_area->charset[charset_count].to, candidate[i], 1);
                        charset_count++;
                    }
                    if (charset_count >= NJ_MAX_CHARSET) {
                        break;
                    }
                }
                if (charset_count >= NJ_MAX_CHARSET) {
                    break;
                }
            }

            for (i = 0; i < WEX_MAX_CAND_NUM; i++) {
                candidate[i] += WFC_CHAR_LEN(candidate[i]);
            }
        }

        /* set flexible character set of handwriting recognition result */
        for (i = 0; i < charset_count; i++) {
            wfc->active_dic_set_info->charset.from[i] = (NJ_CHAR*)(handwrite_area->charset[i].from);
            wfc->active_dic_set_info->charset.to[i]   = (NJ_CHAR*)(handwrite_area->charset[i].to);
        }
    } else {
        charset_count = 0;
    }

    /* concatenate recognized string and first candidate and set to handwriting input string */
    if (recognized_str != NULL) {
        ret = wfc_com_convert_internal(wfc, recognized_str, handwrite_area->input, sizeof(handwrite_area->input));
        if (ret < 0) {
            return ret;
        }
    } else {
        handwrite_area->input[0] = WFC_CHAR_NUL;
    }

    len = wfc_sys_nj_strlen(handwrite_area->input);
    if ((len + wfc_sys_nj_strlen((WFC_CHAR*)result)) >= WFC_MAX_LEN) {
        /* if the sum of recognized_str and handwriting result aboves NJ_MAX_LEN,
           ingnore the excess characters */
        wfc_sys_nj_strncpy(&handwrite_area->input[len], (WFC_CHAR*)result, (WFC_UINT16)(WFC_MAX_LEN - len));
        handwrite_area->input[NJ_MAX_LEN] = WFC_CHAR_NUL;
    } else {
        wfc_sys_nj_strcat(handwrite_area->input, (WFC_CHAR*)result);
    }

    p_result = (WFC_CHAR*)result;
    for (i = 0; i < (WEX_MAX_CAND_NUM - 1); i++) {
        /* delimit recognition results with Tab */
        for (j = 0; j < WEX_MAX_HANDWRITE_LEN; j++) {
            if (*p_result == WFC_CHAR_NUL) {
                break;
            }
            p_result++;
        }
        if (j == WEX_MAX_HANDWRITE_LEN) {
            *p_result = WFC_CHAR_NUL; /*NCH*/
        }

        *p_result = WEX_CHAR_TAB;
        p_result++;
    }

    /* store output result */
    len = wfc_com_convert_external(wfc, (WFC_CHAR*)result, buf, buf_size, WFC_CAPITALIZE_OFF);
    if (len < 0) {
        return len;
    }

    /* search for wildcards */
    handwrite_area->wildcard_flg = 0;
    wfc_sys_nj_strcpy((WFC_CHAR*)result, handwrite_area->input);
    if (wfc->active_dic_set_info->wildcard[0] != WFC_CHAR_NUL) {
        p_result = (WFC_CHAR*)result;
        while (*p_result != WFC_CHAR_NUL) {
            if (wfc_sys_nj_strncmp(wfc->active_dic_set_info->wildcard, p_result,
                                   wfc->active_dic_set_info->wildcard_len) == 0) {
                if (p_result == (WFC_CHAR*)result) {
                    /* if the first character is a wildcard, do not wildcards predict */
                    break;
                }

                *p_result = WFC_CHAR_NUL;
                handwrite_area->wildcard_flg = 1;
                break;
            }
            p_result++;
        }
    }

    /* extract elements only which "from" of member match the input from configured flexible character set */
    p_result = (WFC_CHAR*)result;
    while (*p_result != WFC_CHAR_NUL) {
        for (i = 0; i < wfc->active_dic_set_info->search_charset.charset_count; i++) {
            if (*p_result == *(wfc->active_dic_set_info->search_charset.from[i])) {
                wfc->active_dic_set_info->charset.from[charset_count] =
                        wfc->active_dic_set_info->search_charset.from[i];
                wfc->active_dic_set_info->charset.to[charset_count] =
                        wfc->active_dic_set_info->search_charset.to[i];
                charset_count++;
            }
        }
        p_result++;
    }

    if (charset_count > 1) {
        /* sort */
        wex_i_sort_charset(&(wfc->active_dic_set_info->charset), 0, (NJ_INT16)(charset_count - 1));

        /* delete duplicates */
        wfc->active_dic_set_info->charset.charset_count =
                wex_i_dedupe(&(wfc->active_dic_set_info->charset), charset_count);
    } else {
        wfc->active_dic_set_info->charset.charset_count = charset_count;
    }

    /* input string before wildcard */
    ret = wfc_com_convert_external(wfc, (WFC_CHAR*)result, input, sizeof(input), WFC_CAPITALIZE_OFF);
    if (ret < 0) {
        return ret;
    }
    ret = wfc_set_input(wfc_class, input);
    if (ret < 0) {
        return ret; /* NCH */
    }

    return len;
}


/****************************************************************************/
/*                        INTERNAL PUBLIC FUNCTION                          */
/****************************************************************************/


/****************************************************************************/
/*                           INTERNAL FUNCTION                              */
/****************************************************************************/
/**
 * @brief Wildcard input filtering function. (phase 1)
 *
 * @param[in]    iwnn       analysis information class
 * @param[in]    message    filtering message
 *
 * @retval    =1    adopted
 * @retval    =0    not adopted
 *
 * @note
 *  - 
 */
static WFC_INT16 wex_wildcard_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;            /* WFC_CLASS pointer */
    WFC_CHAR  *p_string;       /* notation string */
    WFC_CHAR  *p_handwrite;    /* input string */

    /*******************************/
    /*  Parameter Check & Initial  */
    /*******************************/
    /* obtain option information */
    wfc = (WFC_CLASS*)(message->option);

    if (wfc->handwrite_area.wildcard_flg == 0) {
        /* when there is no wildcard, always adopt */
        return 1;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    p_handwrite = wfc->handwrite_area.input;
    p_string = message->string;

    while (*p_handwrite != WFC_CHAR_NUL) {
        if (*p_string == WFC_CHAR_NUL) {
            /* obtained result is shorter than input */
            return 0;
        }

        if (wfc_sys_nj_strncmp(p_handwrite, wfc->active_dic_set_info->wildcard,
                               wfc->active_dic_set_info->wildcard_len) == 0) {
            /* advance pointer by wildcard character size */
            p_handwrite += wfc->active_dic_set_info->wildcard_len;
            p_string += WFC_CHAR_LEN(p_string);
        } else if (*p_string != *p_handwrite) {
            /* parts other than wildcards do not match */
            return 0;
        } else {
            p_handwrite++;
            p_string++;
        }
    }

    return 1;
}

/**
 * @brief Wildcard input filtering function. (phase 3)
 *
 * @param[in]    iwnn       analysis information class
 * @param[in]    message    filtering message
 *
 * @retval    =1    adopted
 * @retval    =0    not adopted
 *
 * @note
 *  - 
 */
static WFC_INT16 wex_wildcard_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;            /* WFC_CLASS pointer */
    WFC_CHAR  *p_string;       /* notation string */
    WFC_CHAR  *p_handwrite;    /* input string */

    /*******************************/
    /*  Parameter Check & Initial  */
    /*******************************/
    /* obtain option information */
    wfc = (WFC_CLASS*)(message->option);

    if (wfc->handwrite_area.wildcard_flg == 0) {
        /* when there is no wildcard, always adopt */
        return 1;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    p_handwrite = wfc->handwrite_area.input;
    p_string = message->string;

    while (*p_handwrite != WFC_CHAR_NUL) {
        if (*p_string == WFC_CHAR_NUL) {
            /* obtained result is shorter than input */
            return 0;
        }

        if (wfc_sys_nj_strncmp(p_handwrite, wfc->active_dic_set_info->wildcard,
                               wfc->active_dic_set_info->wildcard_len) == 0) {
            /* advance pointer by wildcard character size */
            p_handwrite += wfc->active_dic_set_info->wildcard_len;
            p_string += WFC_CHAR_LEN(p_string);
        } else if (*p_string != *p_handwrite) {
            /* parts other than wildcards do not match */
            return 0;
        } else {
            p_handwrite++;
            p_string++;
        }
    }

    return 1;
}

/**
 * @brief Forward search filtering function. (phase 1)
 *
 * @param[in]    iwnn       analysis information class
 * @param[in]    message    filtering message
 *
 * @retval    =1    adopted
 * @retval    =0    not adopted
 *
 * @note
 *  - 
 */
static WFC_INT16 wex_forward_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    if ((message->condition->operation == NJ_CUR_OP_COMP) ||
        (message->condition->operation == NJ_CUR_OP_FORE)) {
        /* do not adopt forward match and exact match */
        return 0; /* NCH */
    }

    return 1;
}

/**
 * @brief Forward search filtering function. (phase 3)
 *
 * @param[in]    iwnn       analysis information class
 * @param[in]    message    filtering message
 *
 * @retval    =1    adopted
 * @retval    =0    not adopted
 *
 * @note
 *  - 
 */
static WFC_INT16 wex_forward_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    if ((message->condition->operation == NJ_CUR_OP_COMP) ||
        (message->condition->operation == NJ_CUR_OP_FORE)) {
        /* do not adopt forward match and exact match */
        return 0;
    }

    return 1;
}

/**
 * @brief Sort the flexible character set in ascending order of "from".
 *
 * @param[in/out]    charset    flexible character set
 * @param[in]        left       left end index of sort range
 * @param[in]        right      right end index of sort range
 */
static WFC_VOID wex_i_sort_charset(NJ_CHARSET *charset, NJ_INT16 left, NJ_INT16 right) {
    WFC_CHAR  *tmp_from;
    WFC_CHAR  *tmp_to;
    WFC_CHAR  check_num;
    WFC_INT16 lstack[WEX_SORT_STACK_SIZE];
    WFC_INT16 rstack[WEX_SORT_STACK_SIZE];
    WFC_INT16 l, r, tmp_val;
    WFC_INT8  stack_ptr = 0;

    lstack[stack_ptr] = left;
    rstack[stack_ptr] = right;
    stack_ptr++;

    while (stack_ptr-- > 0) {
        l = left  = lstack[stack_ptr];
        r = right = rstack[stack_ptr];

        check_num = WEX_GET_CHAR_CODE(charset->from[(l + r) / 2]);

        while (l <= r) {
            while (WEX_GET_CHAR_CODE(charset->from[l]) < check_num) {
                l++;
            }

            while (WEX_GET_CHAR_CODE(charset->from[r]) > check_num) {
                r--;
            }

            if (l > r) {
                break;
            }

            if (WEX_GET_CHAR_CODE(charset->from[l]) !=
                WEX_GET_CHAR_CODE(charset->from[r])) {
                tmp_from         = charset->from[l];
                tmp_to           = charset->to[l];
                charset->from[l] = charset->from[r];
                charset->to[l]   = charset->to[r];
                charset->from[r] = tmp_from;
                charset->to[r]   = tmp_to;
            }
            l++;
            r--;
        }

        if ((r - left) < (right - l)) {
            tmp_val = left;
            left = l;
            l = tmp_val;
            tmp_val = right;
            right = r;
            r = tmp_val;
        }

        if (left < r) {
            lstack[stack_ptr] = left;
            rstack[stack_ptr] = r;
            stack_ptr++;
        }

        if (l < right) {
            lstack[stack_ptr] = l;
            rstack[stack_ptr] = right;
            stack_ptr++;
        }
    }
}

/**
 * @brief Delete duplicate of flexible character set.
 *
 * @param[in/out]    charset    flexible character set (Sorted)
 * @param[in]        count      number of flexible character set
 *
 * @retval    number of flexible character set after duplicate deletion
 */
static WFC_UINT16 wex_i_dedupe(NJ_CHARSET *charset, WFC_UINT16 count) {
    WFC_UINT16 i;
    WFC_UINT16 move = 0;

    /* check for duplicate elements */
    for (i = 1; i < count; i++) {
        if ((wfc_sys_nj_strcmp(charset->from[i - 1], charset->from[i]) == 0) &&
            (wfc_sys_nj_strcmp(charset->to[i - 1], charset->to[i]) == 0)) {
            move++;
        } else {
            if (move > 0) {
                /* move up duplicate part */
                charset->from[i - move] = charset->from[i];
                charset->to[i - move] = charset->to[i];
            }
        }
    }
    return (count - move);
}

