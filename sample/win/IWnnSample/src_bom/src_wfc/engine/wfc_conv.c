/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2026 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_conv.c
 *
 *  @brief  Wnn Framework Core 予測変換・連文節変換系処理
 *
 */
/***********************************************************/

#include "wfc_lib.h"
#include "wfc_common.h"
#include "nj_dic.h"
#include "nj_ext.h"

/****************************************************************************/
/*                              DEFINE定義                                  */
/****************************************************************************/
/** 辞書セットタイプ */
#define WFC_DICSET_MAIN    0    /**< 予測変換用辞書セット */
#define WFC_DICSET_SUB     1    /**< その他用辞書セット   */

/** 検索切り替え */
#define WFC_SEARCH_FULL    0    /**< 完全一致検索 */
#define WFC_SEARCH_FRONT   1    /**< 前方一致検索 */

/** ソート時スタックサイズ */
#define WFC_SORT_STACK_SIZE    10    /**< [log2(NJ_MAX_CANDIDATE)]より大きい整数 */

/** 縮小候補取得指定 */
#define WFC_HEAD_CONV          1    /**< 縮小候補取得設定 */
#define WFC_HEAD_CONV_LIMIT    2    /**< 縮小候補取得設定(制限あり) */

#define GET_LOCATION_OPERATION(x) ((NJ_UINT8)(((x) >> 4)&0x0f))

/****************************************************************************/
/*                              外部変数定義                                */
/****************************************************************************/


/****************************************************************************/
/*                              構造体定義                                  */
/****************************************************************************/


/****************************************************************************/
/*                          プロトタイプ宣言(内部関数宣言群)                */
/****************************************************************************/
/** 擬似候補設定関数 */
static WFC_VOID wfc_i_set_giji(WFC_CLASS *wfc, WFC_UINT8 type);

/** 連文節変換取得関数 */
static WFC_INT16 wfc_i_get_conv(WFC_CLASS *wfc);

/** 拡張連文節変換取得関数 */
static WFC_INT16 wfc_i_get_ext_conv(WFC_CLASS *wfc);

/** オプション設定関数 */
static WFC_INT16 wfc_i_set_option(WFC_CLASS *wfc);

/** 変換関数  for 予測変換モード */
static WFC_INT16 wfc_i_mode_pred(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max, WFC_UINT8 divide_pos, WFC_UINT16 forecast_limit, WFC_UINT16 forecast_learn_limit, WFC_UINT16 forecast_compound_limit);

/** 変換関数  for 連文節変換モード */
static WFC_INT16 wfc_i_mode_conv(WFC_CLASS *wfc, WFC_UINT8 divide_pos);

/** 変換関数  for 英数カナ変換モード */
static WFC_INT16 wfc_i_mode_eisukana(WFC_CLASS *wfc);

/** 変換関数  for 予測変換モード<交ぜ書きモード> */
static WFC_INT16 wfc_i_mode_pred_mix(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max, WFC_UINT16 forecast_limit, WFC_UINT16 forecast_learn_limit, WFC_UINT16 forecast_compound_limit);

/** 変換関数  for 連文節変換拡張モード */
static WFC_INT16 wfc_i_mode_ext_conv(WFC_CLASS *wfc, WFC_UINT8 target_seg_pos, WFC_UINT8 divide_pos);

/** ハッシュテーブル検索関数 */
static WFC_STRING_ENTITY_T* wfc_i_find_hash(WFC_CLASS *wfc, NJ_CHAR* string, NJ_INT16 string_len);

/** ハッシュ値計算関数 */
static WFC_UINT32 wfc_i_compute_hash(NJ_CHAR* string, NJ_INT16 string_len);

/** ハッシュテーブル追加関数 */
static NJ_INT16 wfc_i_append_hash(WFC_CLASS *wfc, NJ_CHAR* string, NJ_INT16 string_len);

/** ハッシュ次ノード取得関数 */
static WFC_STRING_ENTITY_T* wfc_i_next_hash(WFC_CLASS *wfc, WFC_UINT32 hash, WFC_UINT32 count);

/** 予測候補取得関数(分割辞書使用モード) */
static WFC_INT16 wfc_i_parsed_pred(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max);

/** 予測候補取得関数(区切り指定モード) */
static WFC_INT16 wfc_i_separate_pred(WFC_CLASS *wfc);

/** 予測候補取得関数(完全一致優先/クイック/五筆字型モード) */
static WFC_INT16 wfc_i_comp_pred(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max);

/** 予測候補取得関数(分割辞書使用 ハングルモード) */
static WFC_INT16 wfc_i_hangul_pred(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max);

/** 分割後連文節変換候補取得関数 */
static WFC_INT16 wfc_i_parsed_conv(WFC_CLASS *wfc, NJ_YOMI_VARIANT_OPTION *variant_option);

/** 検索済み文字列削除関数 */
static WFC_VOID wfc_i_delete_searched_element(WFC_PARSE_FILTER_OPTION *foption);

/** 頻度順ソート関数 */
static WFC_VOID wfc_i_sort_cand_order_frequency(WFC_CLASS *wfc, WFC_INT16 left, WFC_INT16 right);

/** 取得済み候補取得関数 */
static WFC_INT16 wfc_i_get_from_buffer(WFC_CLASS *wfc, WFC_UINT8 len);

/** 取得済み候補 使用入力文字数更新関数 */
static WFC_INT16 wfc_i_update_input_len_in_buffer(WFC_CLASS *wfc, WFC_UINT8 phrase_len, WFC_UINT8 input_len);

/** 取得済み候補追加関数 */
static WFC_INT16 wfc_i_add_to_buffer(WFC_CLASS *wfc, WFC_UINT16 cand_start, WFC_UINT16 cand_cnt, WFC_UINT8 phrase_len);

/** 重複表記のチェック関数 */
static WFC_INT16 wfc_i_is_homonym(WFC_WORK_BUF *buf, WFC_CHAR *string);

/****************************************************************************/
/*                            公開関数                                      */
/****************************************************************************/
/**
 * @brief 予測変換API
 *
 * <b>処理内容</b>
 * - 指定パラメータにより、予測変換・連文節変換を行う。
 * - ただし、入力文字列を設定していること。(読み文字列長制限可能)
 *
 * @param[in,out]    *wfc_class     WFC_CLASS領域のポインタ
 * @param[in]        mode           動作モード
 *                                    WFC_MODE_PREDICTION         : 予測変換モード
 *                                    WFC_MODE_CONVERSION         : 連文節変換モード
 *                                    WFC_MODE_EISUKANA           : 英数カナ変換モード
 *                                    WFC_MODE_MIX_PREDICTION     : 予測変換モード<交ぜ書きモード>
 *                                    WFC_MODE_EXT_CONVERSION     : 連文節変換拡張モード
 * @param[in]        conv_option    WFC_CONVERSION_OPTION領域のポインタ
 *
 * @retval    >=0    予測変換/英数カナ変換:取得数 連文節変換:文節数
 * @retval    <0     異常
 *
 * @attention
 *  - 本API使用前に、入力文字列 設定API(wfc_set_input)で検索対象とする読み文字列を設定してください。
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_conversion(WFC_UINT8 *wfc_class, WFC_UINT8 mode, WFC_CONVERSION_OPTION *conv_option) {
    WFC_CLASS *wfc;                                 /* WFC_CLASS領域のポインタ */
    WFC_DIC_SET_OPTION *dic_set_option;             /* 辞書セットオプションのポインタ */
    NJ_CHAR   buf[NJ_MAX_RESULT_LEN+NJ_TERM_SIZE];  /* 一時退避用              */
    WFC_INT16 ret;                                  /* 関数戻り値設定用        */
    WFC_UINT8 i;

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if ((mode != WFC_MODE_INIT) && (mode > WFC_MODE_EXT_CONVERSION)) {
        /* UINTのため下限はチェックしない */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }
    if (conv_option == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_CONV_OPTION);
    }
    if (conv_option->stroke_min > conv_option->stroke_max) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_LENGTH);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 入力文字列の長さ確認 */
    if (mode == WFC_MODE_MIX_PREDICTION) {
        if (wfc->input_stroke_len > WFC_MAX_MIX_LEN) {
            return WFC_SET_ERR_CODE(WFC_ERR_INPUT_TOO_LONG);
        }
    } else {
        if (wfc->input_stroke_len > WFC_MAX_LEN) {
            return WFC_SET_ERR_CODE(WFC_ERR_INPUT_TOO_LONG);
        }
    }

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 未確定文字列を更新*/
    if (wfc->conv_info.fix_stroke_len != 0) {
        wfc_sys_nj_strcpy(buf, &wfc->input_stroke[wfc->conv_info.fix_stroke_len]);
        wfc_sys_nj_strcpy(wfc->input_stroke, buf);
    }

    /* 動作モード */
    wfc->mode      = mode;
    wfc->cand_flg  = 0;
    wfc->giji_mode = WFC_MODE_GIJI_OFF;

    /* フィルタオプション */
    wfc_i_set_option(wfc);

    dic_set_option = &wfc->active_dic_set_info->dic_set_option;

    /* 連文節変換候補複数取得制限 */
    if (dic_set_option->limit_renbun_cand_flg == WFC_LIMIT_RENBUN_CANDIDATE_ON) {
        for (i = 0; i < WFC_LIMIT_RENBUN_CAND_SET_NUM; i++) {
            if (dic_set_option->limit_renbun_cand_set[i].limit_input_stroke_len == 0) {
                /* 未設定 */
                break;
            }

            /* 入力文字と制限基準値を比較する */
            if (wfc->input_stroke_len >= dic_set_option->limit_renbun_cand_set[i].limit_input_stroke_len) {
                /* 連文節変換候補複数取得候補数を設定する */
                wfc->iwnn.option_data.max_renbun_cand = dic_set_option->limit_renbun_cand_set[i].limit_max_renbun_cand;
                /* 作業用最大変換文節数を設定する */
                wfc->iwnn.option_data.max_work_phrase = dic_set_option->limit_renbun_cand_set[i].limit_max_work_phrase;
            } else {
                /* 入力文字数が制限基準値より小さい場合、処理を抜ける */
                break;
            }
        }
    }

    /* 候補情報 */
    WFC_SET_INIT_CONVERT(&wfc->conv_info);
    wfc_com_set_init_candidate(&wfc->cand_info);

    /* 予測オプション */
    WFC_SET_INIT_PREDICT(&(wfc->predict_info));

    /* 重複候補削除バッファ */
    wfc_com_hash_filter_init(wfc);

    /* 入力文字列の長さを測定 */
    wfc->input_stroke_len = wfc_sys_nj_strlen(wfc->input_stroke);

    /* 解析制限 */
    wfc->predict_info.ainfo.mode = conv_option->option_mode;

    /* 同表記削除用バッファ初期化 */
    if (wfc->parse_foption != NULL) {
        wfc->parse_foption->work_buf.current = 0;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_HANGUL_JAMO) {
        if (wfc->parse_foption == NULL) {
            return WFC_SET_ERR_CODE(WFC_ERR_NULL_PARSE_AREA);
        }

        switch (wfc->mode) {
        case WFC_MODE_PREDICTION:
            if (wfc->input_stroke_len == 0) {
                ret = wfc_i_mode_pred(wfc, conv_option->stroke_min, conv_option->stroke_max, 0, conv_option->forecast_limit, conv_option->forecast_learn_limit, conv_option->forecast_compound_limit);
            } else {
                ret = wfc_i_hangul_pred(wfc, conv_option->stroke_min, conv_option->stroke_max);
            }
            break;

        /* 上記以外の場合 */
        default:
            ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
            break;
        }

    } else if (wfc->active_dic_set_info->parse_dic_flg == 1) {
        if (wfc->parse_foption == NULL) {
            return WFC_SET_ERR_CODE(WFC_ERR_NULL_PARSE_AREA);
        }

        /* 各モード毎に処理を分岐 */
        switch (wfc->mode) {
        /* 予測変換モード */
        case WFC_MODE_PREDICTION:
            if (wfc->input_stroke_len == 0) {
                ret = wfc_i_mode_pred(wfc, conv_option->stroke_min, conv_option->stroke_max, 0, conv_option->forecast_limit, conv_option->forecast_learn_limit, conv_option->forecast_compound_limit);
            } else {
                ret = wfc_i_parsed_pred(wfc, conv_option->stroke_min, conv_option->stroke_max);
            }
            break;

        /* 連文節変換モード */
        case WFC_MODE_CONVERSION:
            ret = wfc_i_mode_conv(wfc, 0);
            wfc->conv_info.divide_pos = 0;
            break;

        /* 上記以外の場合 */
        default:
            ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
            break;
        }

    } else if (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_SEPARATE) {
         /* 区切り分割モード */
        if (wfc->parse_foption == NULL) {
            return WFC_SET_ERR_CODE(WFC_ERR_NULL_PARSE_AREA);
        }

        switch (wfc->mode) {
        /* 予測変換モード */
        case WFC_MODE_PREDICTION:
            if (wfc->input_stroke_len == 0) {
                wfc_com_set_init_separate_info(wfc->parse_foption);

                ret = wfc_i_mode_pred(wfc, conv_option->stroke_min, conv_option->stroke_max, 0, conv_option->forecast_limit, conv_option->forecast_learn_limit, conv_option->forecast_compound_limit);
            } else {
                ret = wfc_i_separate_pred(wfc);
            }
            break;

        /* 上記以外の場合 */
        default:
            ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
            break;
        }
    } else if ((wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_COMPLETE_PRIORITY) ||
               (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_QUICK) ||
               (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_WUBI)) {
        /* 完全一致優先、クイックモード */
        if (wfc->parse_foption == NULL) {
            return WFC_SET_ERR_CODE(WFC_ERR_NULL_PARSE_AREA);
        }

        switch (wfc->mode) {
        /* 予測変換モード */
        case WFC_MODE_PREDICTION:
            if (wfc->input_stroke_len == 0) {
                ret = wfc_i_mode_pred(wfc, conv_option->stroke_min, conv_option->stroke_max, 0, conv_option->forecast_limit, conv_option->forecast_learn_limit, conv_option->forecast_compound_limit);
            } else {
                ret = wfc_i_comp_pred(wfc, conv_option->stroke_min, conv_option->stroke_max);
            }
            break;

        /* 上記以外の場合 */
        default:
            ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
            break;
        }
    } else if (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_SWIPE) {
        switch (wfc->mode) {
        /* 予測変換モード */
        case WFC_MODE_PREDICTION:
            if (wfc->input_stroke_len == 0) {
                ret = wfc_i_mode_pred(wfc, conv_option->stroke_min, conv_option->stroke_max, conv_option->divide_pos, conv_option->forecast_limit, conv_option->forecast_learn_limit, conv_option->forecast_compound_limit);
            } else {
                ret = wfc_i_mode_pred(wfc, wfc->swipe_area.swipe_stroke_min_len, wfc->swipe_area.swipe_stroke_max_len, conv_option->divide_pos, conv_option->forecast_limit, conv_option->forecast_learn_limit, conv_option->forecast_compound_limit);
            }
            break;

        /* 上記以外の場合 */
        default:
            ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
            break;
        }
    } else {
        /* 各モード毎に処理を分岐 */
        switch (wfc->mode) {
        /* 予測変換モード */
        case WFC_MODE_PREDICTION:
            /* 読み文字列長制限数 */
            wfc->predict_info.stroke_len_limit = conv_option->stroke_len_limit;
            /* 事前予測可能文字列長制限数 */
            wfc->predict_info.input_len_limit = conv_option->input_len_limit;

            if (wfc->input_stroke_len > 0) {
                wfc->cand_info.cand_order_info.katakana_order_pos = conv_option->katakana_order_pos;
                wfc->cand_info.cand_order_info.prediction_cand_order_flg = conv_option->prediction_cand_order_flg;
            }

            ret = wfc_i_mode_pred(wfc, conv_option->stroke_min, conv_option->stroke_max, conv_option->divide_pos, conv_option->forecast_limit, conv_option->forecast_learn_limit, conv_option->forecast_compound_limit);
            break;

        /* 連文節変換モード */
        case WFC_MODE_CONVERSION:
            ret = wfc_i_mode_conv(wfc, conv_option->divide_pos);
            break;

        /* 英数カナ変換モード */
        case WFC_MODE_EISUKANA:
            ret = wfc_i_mode_eisukana(wfc);
            break;

        /* 予測変換モード<交ぜ書きモード> */
        case WFC_MODE_MIX_PREDICTION:
            if (wfc->mix_area == NULL) {
                return WFC_SET_ERR_CODE(WFC_ERR_NULL_MIX_AREA);
            }
            ret = wfc_i_mode_pred_mix(wfc, conv_option->stroke_min, conv_option->stroke_max, conv_option->forecast_limit, conv_option->forecast_learn_limit, conv_option->forecast_compound_limit);
            break;

        /* 連文節変換拡張モード */
        case WFC_MODE_EXT_CONVERSION:
            ret = wfc_i_mode_ext_conv(wfc, conv_option->focus_seg_pos, conv_option->divide_pos);
            break;

        /* 上記以外の場合 */
        default:
            ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
            break;
        }
    }

    if (ret > 0) {
        /* 何らかの候補が有った場合 */
        wfc->cand_flg = 1;
    }

    return ret;
}

/**
* @brief 予測変換API
*
* <b>処理内容</b>
* - 指定パラメータにより、予測変換・連文節変換を行う。
* - ただし、入力文字列を設定していること。
*
* @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
* @param[in]        mode          動作モード
*                                   WFC_MODE_PREDICTION         : 予測変換モード
*                                   WFC_MODE_CONVERSION         : 連文節変換モード
*                                   WFC_MODE_EISUKANA           : 英数カナ変換モード
*                                   WFC_MODE_MIX_PREDICTION     : 予測変換モード<交ぜ書きモード>
* @param[in]        divide_pos    文節区切位置(0-origin)
*                                   0    ：文節区切位置指定無し
*                                   0以外：文節区切位置(文字数)
* @param[in]        stroke_min    取得候補最小読み文字列長
* @param[in]        stroke_max    取得候補最大読み文字列長
* @param[in]        option_mode   解析制限
*
* @retval    >=0    予測変換/英数カナ変換:取得数 連文節変換:文節数
* @retval    <0     異常
*
* @attention
*  - 本API使用前に、入力文字列 設定API(wfc_set_input)で検索対象とする読み文字列を設定してください。
*  - 本APIからは連文節変換拡張モード(WFC_MODE_EXT_CONVERSION)は利用できません。
*
* @note
*  -
*
*/
WFC_EXTERN WFC_INT16 wfc_get_conversion_v1(WFC_UINT8 *wfc_class, WFC_UINT8 mode, WFC_UINT8 divide_pos, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max, WFC_UINT16 option_mode) {
    WFC_CONVERSION_OPTION conv_option;    /* WFC_CONVERSION_OPTION領域のポインタ */

    wfc_sys_memset(&conv_option, 0x00, sizeof(conv_option));
    /* オプションの設定 */
    conv_option.divide_pos = divide_pos;
    conv_option.stroke_min = stroke_min;
    conv_option.stroke_max = stroke_max;
    conv_option.option_mode = option_mode;
    /* conv_option.stroke_len_limit = 0; */
    /* conv_option.forecast_limit = 0; */
    /* conv_option.input_len_limit = 0; */

    return wfc_get_conversion(wfc_class, mode, &conv_option);
}


/**
 * @brief 連文節変換拡張情報取得API
 *
 * <b>処理内容</b>
 * - 拡張連文節変換を行った際の仮確定フラグと文節区切り位置を取得する。
 *
 * @param[in]    *wfc_class               WFC_CLASS領域のポインタ
 * @param[out]   *result_states           仮確定フラグ格納バッファ
 * @param[in]    result_states_size       仮確定フラグ格納バッファサイズ
 * @param[out]   *devide_positions        文節区切り位置格納バッファ
 * @param[in]    devide_positions_size    文節区切り位置格納バッファサイズ
 *
 * @retval   = 0    正常
 * @retval   < 0    異常
 *
 * @note
 *  -
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_ext_conv_info(WFC_UINT8 *wfc_class, WFC_UINT8 *result_states, WFC_UINT8 result_states_size,
                                           WFC_UINT8 *devide_positions, WFC_UINT8 devide_positions_size) {
    WFC_CLASS *wfc;    /* WFC_CLASS領域のポインタ */
    NJ_EXT_CONV_INFO *ext_conv_info;

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    if ((result_states == NULL) && (devide_positions == NULL)) {
        /* 仮確定状態配列と文節区切り位置配列両方NULLの場合はエラー */
        /* 片方のみNULLの場合はエラーとしない */
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_ARRAY);
    }

    if (result_states != NULL) {
        /* 配列サイズがNJ_MAX_PHRASE分と異なる場合はエラー */
        if (result_states_size != (sizeof(NJ_UINT8) * NJ_MAX_PHRASE)) {
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
        }
    }

    if (devide_positions != NULL) {
        /* 配列サイズがNJ_MAX_PHRASE分と異なる場合はエラー */
        if (devide_positions_size != (sizeof(NJ_UINT8) * NJ_MAX_PHRASE)) {
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
        }
    }

    wfc = (WFC_CLASS *)wfc_class;
    ext_conv_info = (NJ_EXT_CONV_INFO *)(wfc->ext_conv_work);

    /*******************************/
    /*  Implementation             */
    /*******************************/

    switch (wfc->mode) {
    case WFC_MODE_EXT_CONVERSION:
        if (result_states != NULL) {
            wfc_sys_memcpy(result_states, ext_conv_info->result_states, result_states_size);
        }
        if (devide_positions != NULL) {
            wfc_sys_memcpy(devide_positions, ext_conv_info->devide_positions, devide_positions_size);
        }
        break;
    default:
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    return 0;
}


/**
 * @brief 文節区切り位置取得API
 *
 * <b>処理内容</b>
 * - 連文節変換を行った際の文節区切り位置を取得する。
 *
 * @param[in]    *wfc_class    WFC_CLASS領域のポインタ
 *
 * @retval   >=0    文節区切り位置
 * @retval   < 0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_divide_pos(WFC_UINT8 *wfc_class) {
    WFC_CLASS *wfc;    /* WFC_CLASS領域のポインタ */
    WFC_INT16 ret;     /* 関数戻り値設定用 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    switch(wfc->mode) {
    case WFC_MODE_PREDICTION:
        ret = wfc->predict_info.divide_pos;
        break;
    case WFC_MODE_CONVERSION:
        ret = wfc->conv_info.divide_pos;
        break;
    case WFC_MODE_EXT_CONVERSION:
        /* 拡張連文節変換モード時は利用不可(連文節変換拡張情報取得APIを利用する) */
    default:
        ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
        break;
    }

    return ret;
}

/**
 * @brief 文節区切り位置取得API(互換用)
 *
 * <b>処理内容</b>
 * - wfc_get_divide_pos を実行する
 *
 * @param[in]    *wfc_class    WFC_CLASS領域のポインタ
 *
 * @retval   >=0    文節区切り位置
 * @retval   < 0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_devide_pos(WFC_UINT8 *wfc_class) {

    return wfc_get_divide_pos(wfc_class);
}

/**
 * @brief 関係学習・絞込検索状態クリアAPI
 *
 * <b>処理内容</b>
 * - 前確定候補との関係学習状態、絞込検索状態をクリアする。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 *
 * @retval   = 0    正常
 * @retval   < 0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_clear_relation(WFC_UINT8 *wfc_class) {
    WFC_CLASS *wfc;    /* WFC_CLASS領域のポインタ */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    wfc->connect_pre_cand = WFC_CONNECT_OFF;
    wfc->connect_learn = WFC_CONNECT_OFF;
    wfc->relation = WFC_RELATION_OFF;

    return 0;
}


/**
 * @brief 活用形変形データ読込API
 *
 * <b>処理内容</b>
 *  - 活用形変形データのロード処理を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *conj_file    活用形変形データファイルのポインタ
 *
 * @retval    0     正常
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_load_conjugation(WFC_UINT8 *wfc_class, WFC_UINT8 *conj_file) {
    WFC_CLASS *wfc;   /* WFC_CLASS領域 */
    WFC_INT32 ret;    /* 関数戻り値 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (conj_file == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_CONJ);
    }
    wfc = (WFC_CLASS *)wfc_class;

    /* 活用形変形データが読み込み済みの場合は破棄する */
    if (wfc->option.conjugation_data != NULL) {
        wfc_sys_free(wfc->option.conjugation_data, wfc->func_allocator);
        wfc->option.conjugation_data = NULL;
    }

    /* 活用形変形データを読み込む */
    ret = wfc_com_read_binary(wfc, conj_file, (WFC_UINT8**)&(wfc->option.conjugation_data));

    /* 読込み失敗 */
    if (ret < 0) {
        return (WFC_INT16)ret;
    }

    if (ret == 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_READ); /*NCH*/
    }

    return 0;
}


/**
 * @brief 活用形変形API
 *
 * <b>処理内容</b>
 *  - 入力された文節情報を、指定された活用タイプの活用形に変形する。
 *
 * @param[in,out]    *wfc_class          WFC_CLASS領域のポインタ
 * @param[in]        *in_kouho_string    活用形変形元文字列（表記）
 * @param[in]        *in_yomi_string     活用形変形元文字列（読み）
 * @param[out]       *kouho_string       活用形変形後文字列（表記）
 * @param[in]        kouho_size          活用形変形後文字列（表記）バッファサイズ
 * @param[out]       *yomi_string        活用形変形後文字列（読み）
 * @param[in]        yomi_size           活用形変形後文字列（読み）バッファサイズ
 * @param[out]       *add_string         活用形変形後文字列（付加情報）
 * @param[in]        add_size            活用形変形後文字列（付加情報）バッファサイズ
 * @param[in]        con_type            活用形変形タイプ
 *                                         WFC_CONJ_TYPE_BASIC   : 基本形
 *                                         WFC_CONJ_TYPE_END     : 終止形
 *                                         WFC_CONJ_TYPE_PAST    : 過去形
 *                                         WFC_CONJ_TYPE_CONT_TE : テ形
 *
 * @retval    1     活用形変形成功
 * @retval    0     活用形変形候補無し
 * @retval    <0    エラー
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_conjugation(WFC_UINT8 *wfc_class, WFC_UINT8 *in_kouho_string, WFC_UINT8 *in_yomi_string,
                                         WFC_UINT8 *kouho_string, WFC_UINT16 kouho_size, WFC_UINT8 *yomi_string, WFC_UINT16 yomi_size,
                                         WFC_UINT8 *add_string, WFC_UINT16 add_size, WFC_UINT32 con_type) {
    WFC_CLASS    *wfc;                                   /* WFC_CLASS領域のポインタ */
    NJ_WORD_INFO clause_in;                              /* 変換元文節情報          */
    NJ_WORD_INFO clause_out;                             /* 変換後文節情報          */
    WFC_INT32    ret2;                                   /* 関数戻り値設定用        */
    WFC_INT16    ret;                                    /* 関数戻り値設定用        */
    WFC_INT16    i;                                      /* ループカウンタ          */
    WFC_INT16    cand_num;                               /* 候補数                  */
    WFC_UINT8    tmp_buf[WFC_MAX_RESULT_BUFFER_SIZE];    /* 一時文字列取得用        */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if ((in_kouho_string == NULL) || (in_yomi_string == NULL)) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_INPUT);
    }
    if ((kouho_string == NULL) && (yomi_string == NULL) && (add_string == NULL)) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_BUF);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 入力文字列を設定する */
    wfc_set_input(wfc_class, in_yomi_string);

    /* 候補を取得する */
    cand_num = wfc_get_conversion_v1(wfc_class, WFC_MODE_CONVERSION, (WFC_UINT8)(wfc_sys_nj_strlen(wfc->input_stroke)),
                                     NJ_DEFAULT_CHAR_MIN, NJ_DEFAULT_CHAR_MAX, NJ_DEFAULT_MODE);

    if (cand_num <= 0) {
        return cand_num;
    }

    /* 入力文字列に一致する候補を取得する */
    for (i = 0; ; i++) {
        wfc_sys_memset(tmp_buf, 0x00, sizeof(tmp_buf));

        ret = wfc_get_string(wfc_class, 0, i, tmp_buf, NJ_DEFAULT_CHAR_MAX);

        if (ret <= 0) {
            return ret;
        }

        if (wfc_sys_strcmp(in_kouho_string, tmp_buf) == 0) {
            break;
        }
    }

    /* 単語登録情報を取得する */
    wfc_sys_memset(&clause_in,  0x00, sizeof(clause_in));
    wfc_sys_memset(&clause_out, 0x00, sizeof(clause_out));

    if (i == 0) {
    /* 先頭候補の場合 */
        ret = njx_get_word_info(&(wfc->iwnn), &(wfc->cand_info.segment[i]), &clause_in);
    } else {
    /* 先頭候補でない場合 */
        ret = njx_get_word_info(&(wfc->iwnn), &(wfc->cand_info.candidate[i]), &clause_in);
    }

    if (ret <= 0) {
        return ret;
    }

    /* 活用形変形を取得する */
    ret2 = njx_fzk_conv(&(wfc->iwnn), con_type, &clause_in, &clause_out);
    if (ret2 < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_FZK_CONV);
    }

    /* 取得した活用形変形を指定文字コードへ変更して返す */
    /* 表記文字列 */
    if (kouho_string != NULL) {
        ret = wfc_com_convert_external(wfc, clause_out.kouho, kouho_string, kouho_size, WFC_CAPITALIZE_ON);
        if (ret < 0) {
            return ret;
        }
    }

    /* 読み文字列 */
    if (yomi_string != NULL) {
        ret = wfc_com_convert_external(wfc, clause_out.yomi, yomi_string, yomi_size, WFC_CAPITALIZE_OFF);
        if (ret < 0) {
            return ret;
        }
    }

    /* 付加情報文字列 */
    if (add_string != NULL) {
        ret = wfc_com_convert_external(wfc, clause_out.additional, add_string, add_size, WFC_CAPITALIZE_OFF);
        if (ret < 0) {
            return ret;
        }
    }

    return (WFC_INT16)ret2;
}


/**
 * @brief 無変換学習API
 *
 * <b>処理内容</b>
 *  - 読み文字列を候補として生成し、そのまま学習処理を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *stroke       読み文字列
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
WFC_EXTERN WFC_INT16 wfc_learn_noconversion(WFC_UINT8 *wfc_class, WFC_UINT8 *stroke) {
    WFC_CLASS *wfc;      /* WFC_CLASS領域のポインタ */
    NJ_RESULT result;    /* 処理結果 領域           */
    WFC_INT16 ret;       /* 関数戻り値設定用        */

    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (stroke == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_INPUT);
    }

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;

    /* 候補情報初期化 */
    WFC_SET_INIT_CONVERT(&(wfc->conv_info));
    wfc_com_set_init_candidate(&(wfc->cand_info));

    /* 入力文字列の設定 */
    wfc_sys_memset(&wfc->input_stroke, 0x00, sizeof(wfc->input_stroke));
    ret = wfc_com_convert_internal(wfc, stroke, wfc->input_stroke, sizeof(wfc->input_stroke));
    if (ret < 0) {
        return ret;
    }

    /* 擬似候補セット設定処理 */
    wfc_i_set_giji(wfc, WFC_GIJISET_CONVERT);

    /* 無変換候補取得処理 */
    ret = njx_get_stroke_word(&(wfc->iwnn), wfc->input_stroke, &result);
    if (ret < 0) {
        return ret;
    }

    /* 学習処理 */
    ret = njx_select(&(wfc->iwnn), &result, &result, wfc->connect_learn, wfc->connect_pre_cand);
    if (ret < 0) {
        return ret;
    }

    /* 関係学習、絞込検索有効 */
    wfc->connect_pre_cand = WFC_CONNECT_ON;
    wfc->connect_learn = WFC_CONNECT_ON;
    wfc->relation = WFC_RELATION_ON;

    /* 候補情報報初期化 */
    WFC_SET_INIT_CONVERT(&(wfc->conv_info));
    wfc_com_set_init_candidate(&(wfc->cand_info));

    return 0;
}


/**
 * @brief 仮確定設定API
 *
 * <b>処理内容</b>
 * - 連文節変換を行った際の文節区切り位置を取得する。
 *
 * @param[in,out]    *wfc_class       WFC_CLASS領域のポインタ
 * @param[in]        target_seg_pos   対象文節位置(0-origin)
 * @param[in]        target_status    仮確定状態
 *                                      WFC_SELECT_STATUS_PREFIX_NORMAL    通常候補仮確定
 *                                      WFC_SELECT_STATUS_PREFIX_ORIGINAL  独自候補仮確定
 * @param[in]        index            通常候補仮確定 - 候補インデックス(0-origin)
 * @param[in]        *hyouki          独自候補仮確定 - 表記
 * @param[in]        group            独自候補仮確定 - 品詞グループ
 *                                      WFC_HINSI_MEISI          名詞（スル活用あり）
 *                                      WFC_HINSI_JINMEI         人名
 *                                      WFC_HINSI_MEISI_NO_CONJ  名詞（スル活用なし）
 *                                      WFC_HINSI_CHIMEI         地名/駅名
 *                                      WFC_HINSI_KIGOU          記号
 *                                      詳細情報は設定不可
 *
 * @retval   >=0    文節区切り位置
 * @retval   < 0    異常
 *
 * @note
 *  -
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_tentative_result(WFC_UINT8 *wfc_class, WFC_UINT8 target_seg_pos, WFC_UINT8 target_status, WFC_UINT8 index, WFC_UINT8 *hyouki, WFC_UINT32 group) {
    /*
     * 通常候補仮確定の場合⇒hyouki, groupは無視
     * 独自候補仮確定の場合⇒indexは無視
     */
    WFC_CLASS        *wfc;                                               /* WFC_CLASS領域のポインタ            */
    NJ_EXT_CONV_INFO *ext_conv_info;                                     /* かな漢字変換拡張情報領域のポインタ */
    NJ_RESULT        *tentative_result;                                  /* 仮確定候補情報ポインタ             */
    WFC_CAND         *pcand;                                             /* 予測候補領域                       */
    WFC_CHAR         hyouki_utf16[WFC_MAX_RESULT_LEN + WFC_TERM_LEN];    /* 表記文字列                         */
    WFC_INT16        ret;                                                /* 関数戻り値設定用                   */
    WFC_UINT16       s_cnt;                                              /* 検索回数                           */
    WFC_UINT16       t_cnt;                                              /* 取得候補数(前候補用)               */
    WFC_INT16        r_cnt;                                              /* 取得候補数                         */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    if (!((target_status == WFC_SELECT_STATUS_PREFIX_NORMAL) ||
          (target_status == WFC_SELECT_STATUS_PREFIX_ORIGINAL))) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_TARGET_STATUS);
    }

    wfc = (WFC_CLASS *)wfc_class;
    ext_conv_info = (NJ_EXT_CONV_INFO *)wfc->ext_conv_work;

    pcand = &(wfc->cand_info);

    if (target_seg_pos >= (pcand->segment_cnt)) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_TARGET_SEG_POS);
    }

    if (target_status == WFC_SELECT_STATUS_PREFIX_NORMAL) {
        if (index == 0) {
            tentative_result = &pcand->segment[target_seg_pos];
        } else {
            if (pcand->seg_pos != target_seg_pos) {
                /* まだ取得していない候補の場合取得する */
                /* 別文節の全候補取得のため初期化 */
                pcand->seg_pos = target_seg_pos;
                pcand->candidate_cnt = 0;
            }

            if (index >= pcand->candidate_cnt) {
                /* まだ取得していない候補の場合取得する */

                /*
                 * 指定位置から取得済み候補数の差を回数として
                 * 予測候補取得処理を行う
                 */
                s_cnt = (index + 1) - pcand->candidate_cnt;

                /* 内部関数 全候補取得関数 */
                r_cnt = wfc_str_get_zenkouho(wfc, s_cnt, &t_cnt);

                if (r_cnt < 0) {
                    /* 異常時は、設定済みのエラーコードを返す */
                    return r_cnt;
                }

                if (s_cnt != r_cnt) {
                    /* 候補なしは候補インデックス指定がおかしい */
                    return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
                }
            }
            tentative_result = &pcand->candidate[index];
        }

        ret = njx_set_tentative_result(&(wfc->iwnn), (target_seg_pos + 1), tentative_result, wfc->cand_info.segment, ext_conv_info);
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_SET_TENTATIVE_RESULT);
        }
    } else {
        if (hyouki == NULL) {
            /* 独自候補表記(hyouki)がNULLの場合はエラー */
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_REPRO_NULL);
        }

        if (group > WFC_HINSI_KIGOU) {
            /* 品詞グループ(group)がWFC_HINSI_KIGOUより大きい場合はエラー */
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_HINSI_GROUP);
        }

        wfc_sys_memset(hyouki_utf16, 0x00, sizeof(hyouki_utf16));
        /* 表記文字列を内部文字コードに変換する */
        ret = wfc_com_convert_internal(wfc, hyouki, hyouki_utf16, sizeof(hyouki_utf16));
        if (ret < 0) {
            return ret;
        }

        ret = njx_set_original_tentative_result(&(wfc->iwnn), (target_seg_pos + 1), hyouki_utf16, group, wfc->cand_info.segment, ext_conv_info);
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_SET_ORIGINALTENTATIVE_RESULT);
        }
    }

    return ret;
}


/****************************************************************************/
/*                          内部公開関数                                    */
/****************************************************************************/
/**
 * @brief 辞書引きフィルタ実装
 *
 * <b>処理内容</b>
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 * @attention
 *  - 
 *
 * @note
 *  - 
 *
 */
extern WFC_INT16 wfc_conv_hash_filter(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS           *wfc;
    WFC_STRING_ENTITY_T *pEntity = NULL;
    NJ_INT16            ret = 0;
    NJ_CHAR             string[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];

    wfc = (WFC_CLASS*)message->option;

    if (wfc->caps == WFC_STRING_UPPER_NONE) {
        return 1;
    }

    if (wfc->active_dic_set_info == NULL) {
        return 0; /*NCH*/
    }
    /* 最終入力文字列からを対象として、比較を行う。*/
    wfc_com_to_upper(wfc->caps, wfc->caps_2nd_idx, &(wfc->active_dic_set_info->letterset), (WFC_UINT8*)message->string,
                     (WFC_UINT8*)string, message->string_len);

    pEntity = wfc_i_find_hash(wfc, string, message->string_len);
    if (pEntity == NULL) {
        wfc_i_append_hash(wfc, string, message->string_len);
        ret = 1;
    }

    return ret;
}


/**
 * @brief 交ぜ書きフィルタ実装
 *
 * <b>処理内容</b>
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 * @attention
 *  -
 *
 * @note
 *  -
 *
 */
extern WFC_INT16 wfc_pred_mix_filter(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS    *wfc;          /* WFC_CLASS領域のポインタ */
    WFC_MIX_AREA *m_area;       /* 交ぜ書き領域            */
    WFC_UINT16   end_pos;       /* 入力文字列解析終了位置  */
    WFC_UINT8    i, j;          /* ループカウンタ          */
    WFC_UINT8    yomi_pos;      /* 読み文字列の位置        */
    WFC_UINT8    start_pos;     /* 入力文字列解析開始位置  */
    WFC_UINT8    check_len;     /* 確認文字数              */
    WFC_UINT8    chk_flg;       /* ひらがな確認フラグ      */
    WFC_UINT8    stroke_cnt;    /* 読み文字列カウンタ      */
    WFC_UINT8    string_cnt;    /* 候補文字列カウンタ      */
    WFC_UINT8    kana_flg;      /* ひらがな確認フラグ      */
    WFC_UINT8    kanji_cnt;     /* 漢字カウンタ            */
    WFC_INT8     stroke_char_num[WFC_MAX_LEN + WFC_TERM_LEN];      /* 候補文字列 読み情報 */
    WFC_UINT8    stroke_change_flg[WFC_MAX_LEN + WFC_TERM_LEN];    /* 候補文字列 読み情報 */

    wfc = (WFC_CLASS*)message->option;
    m_area = wfc->mix_area;

    /* 初期化 */
    wfc_sys_memset(stroke_char_num, 0x00, sizeof(stroke_char_num));
    wfc_sys_memset(stroke_change_flg, 0x00, sizeof(stroke_change_flg));

    /* message->string に対応する入力文字の解析開始位置 */
    yomi_pos = (NJ_UINT8)((message->condition->yomi + message->yomi_pos) - m_area->connect_stroke[m_area->stroke_cnt]);
    start_pos = m_area->connect_yomi_char_num[yomi_pos];

    /* message->string に対応する入力文字の解析終了位置 */
    if (GET_LOCATION_OPERATION(message->result->word.stem.loc.status) == NJ_CUR_OP_FORE) {
        /* 前方一致検索の場合、入力文字の最後尾まで解析を行う */
        end_pos = wfc_sys_nj_strlen(m_area->connect_stroke[m_area->stroke_cnt]) - 1;
    } else {
        end_pos = m_area->connect_yomi_char_num[yomi_pos + message->stroke_len - 1];
    }

    /* 解析文字数 */
    check_len = end_pos - start_pos + 1;

    /* message->stroke の情報を格納 */
    stroke_cnt = 0;
    string_cnt = 0;
    kanji_cnt = 0;
    /* 候補文字列を先頭から1文字ずつ確認する */
    for (i = 0; i < message->string_len; i++) {
        kana_flg = 0;
        if (WFC_CHAR_HIRA(&message->string[i])) {
            kana_flg = 1;
        }
        if (kana_flg == 1) {
            /* ひらがなの場合、直前の文字がひらがな以外であれば */
            /* 情報を格納してから処理を行う                     */
            if (kanji_cnt > 0) {
                for (j = 0; j < (message->stroke_len - (message->string_len - kanji_cnt)); j++) {
                    if (j == 0) {
                        stroke_char_num[stroke_cnt] = string_cnt;
                    } else if (j == (message->stroke_len - (message->string_len - kanji_cnt)) - 1) {
                        stroke_char_num[stroke_cnt] = string_cnt + (kanji_cnt - 1);
                    } else {
                        stroke_char_num[stroke_cnt] = -1;
                    }
                    stroke_change_flg[stroke_cnt] = 1;
                    stroke_cnt++;
                }
                string_cnt += kanji_cnt;
                kanji_cnt = 0;
            }
            stroke_char_num[stroke_cnt] = string_cnt++;
            stroke_change_flg[stroke_cnt] = 0;
            stroke_cnt++;
        } else {
            /* ひらがな以外の場合、その文字数をカウントする */
            kanji_cnt++;

            /* 文字列がひらがな以外で終わる場合 */
            /* 情報を格納してから次の処理に進む */
            if (i == (message->string_len - 1)) {
                for (j = 0; j < (message->stroke_len - (message->string_len - kanji_cnt)); j++) {
                    if (j == 0) {
                        stroke_char_num[stroke_cnt] = string_cnt;
                    } else if (j == (message->stroke_len - (message->string_len - kanji_cnt)) - 1) {
                        stroke_char_num[stroke_cnt] = string_cnt + (kanji_cnt - 1);
                    } else {
                        stroke_char_num[stroke_cnt] = -1;
                    }
                    stroke_change_flg[stroke_cnt] = 1;
                    stroke_cnt++;
                }
            }
        }
    }

    /* 取得候補の読み文字列を1文字ずつ確認 */
    for (i = 0; i < message->stroke_len; i++) {
        /* 入力では漢字である文字が、候補ではひらがなになっている場合 */
        if ((m_area->connect_yomi_change_flg[yomi_pos + i] == 1) && (stroke_change_flg[i] == 0)) {
            return 0;
        }
        /* 入力で漢字である文字が、候補で違う文字になっている場合 */
        if ((m_area->connect_yomi_change_flg[yomi_pos + i] == 1) && (stroke_char_num[i] != -1)) {
            if (m_area->connect_yomi_char_num[yomi_pos + i] == -1) {
                return 0;
            }
            if (WFC_CHAR_DIFF(&wfc->input_stroke[m_area->connect_yomi_char_num[yomi_pos + i]],
                              &message->string[stroke_char_num[i]]) != 0) {
                return 0;
            }
        }
    }

    /* 入力文字列と表記文字列を比較 */
    /* 入力文字列にひらがな以外が存在する場合 */
    i = 0;
    while ((wfc->input_stroke[start_pos + i] != WFC_CHAR_NUL) && (i < check_len)) {
        chk_flg = 0;

        /* ひらがなは比較しない */
        if (WFC_CHAR_HIRA(&wfc->input_stroke[start_pos + i])) {
            i++;
            continue;
        }

        /* 入力文字を表記文字列の先頭から1文字ずつ比較 */
        chk_flg = 0;
        for (j = 0; j < message->string_len; j++) {
            if (WFC_CHAR_DIFF(&wfc->input_stroke[start_pos + i], &message->string[j]) == 0) {
                /* 入力に含まれるひらがな以外の文字が、候補に存在する場合でも  */
                /* 入力で現れる順番よりも、候補で現れる順番が遅い時は未使用(0)を返す */
                if (i < j) {
                    return 0;
                } else {
                    chk_flg = 1;
                    break;
                }
            }
        }
        /* 表記文字列内に入力した文字が存在しない場合 */
        if (chk_flg == 0) {
            return 0;
        }
        i++;
    }

    return 1;
}

/**
 * @brief 交ぜ書きフィルタ実装_2
 *
 * <b>処理内容</b>
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 * @attention
 *  -
 *
 * @note
 *  -
 *
 */
extern WFC_INT16 wfc_pred_mix_filter2(NJ_CLASS *iwnn, NJ_PHASE2_FILTER_MESSAGE *message) {
    WFC_CLASS  *wfc;
    WFC_INT16  ret;
    WFC_UINT16 cand_len;
    WFC_CHAR   candidate[WFC_MAX_RESULT_LEN + WFC_TERM_LEN];
    WFC_UINT8  chk_flg;
    WFC_UINT8  chk_pos = 0;
    WFC_UINT8  i, j;

    wfc = (WFC_CLASS*)message->option;

    /* 候補文字列を取得する */
    wfc_sys_memset(candidate, 0x00, sizeof(candidate));
    ret = njx_get_candidate(iwnn, message->result, candidate, sizeof(candidate));
    if (ret <= 0) {
        return 0;
    }
    cand_len = wfc_sys_nj_strlen(candidate);

    /* 入力文字列と表記文字列を比較 */
    /* 入力文字列にひらがな以外が存在する場合 */
    i = 0;
    while (wfc->input_stroke[i] != WFC_CHAR_NUL) {
        chk_flg = 0;

        /* ひらがなは比較しない */
        if (WFC_CHAR_HIRA(&wfc->input_stroke[i])) {
            i++;
            continue;
        }

        /* 入力文字を表記文字列を1文字ずつ比較 */
        /* 一致する文字があった場合、次の文字はその後ろから比較する */
        chk_flg = 0;
        for (j = chk_pos; j < cand_len; j++) {
            if (WFC_CHAR_DIFF(&wfc->input_stroke[i], &candidate[j]) == 0) {
                /* 入力に含まれるひらがな以外の文字が、候補に存在する場合でも  */
                /* 入力で現れる順番よりも、候補で現れる順番が遅い時は未使用(0)を返す */
                if (i < j) {
                    return 0;
                } else {
                    chk_flg = 1;
                    chk_pos = j;
                    break;
                }
            }
        }
        /* 表記文字列内に入力した文字が存在しない場合 */
        if (chk_flg == 0) {
            return 0;
        }
        i++;
    }

    return 1;
}


/**
 * 音節分割時フィルタリング関数(辞書引きフィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_parse_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                                       /* WFC_CLASSポインタ */
    WFC_CHAR *pstr = NULL;                                /* 付加情報ポインタ */
    WFC_CHAR *yomi_tmp = NULL;                            /* 読み文字列位置確認用 */
    WFC_PARSE_FILTER_OPTION *foption = NULL;              /* フィルタオプション情報 */
    WFC_PARSE_INFO *pinfo = NULL;                         /* 分割情報 */
    WFC_CHAR add[WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN];    /* 付加情報バッファ用 */
    WFC_UINT16 loop_cnt, i;                               /* ループ処理用 */
    WFC_UINT8 add_cnt = 0;                                /* ループカウント */
    WFC_UINT8 start_pos = 0;                              /* 比較開始位置 */
    WFC_UINT8 input_len;                                  /* 使用入力文字数 */
    WFC_UINT8 phrase_len;                                 /* 音節文字数 */
    WFC_UINT8 phrase_cnt = 0;                             /* 音節数 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報、付加情報を取得 */
    wfc = (WFC_CLASS*)(message->option);
    foption = wfc->parse_foption;
    pinfo = &(foption->parse_info[foption->search_pattern]);
    pstr = message->additional;

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (foption->search_pattern == WFC_PARSE_PATTERN_NONE) {
        if ((message->additional_len > 0) ||
            (wfc_sys_nj_strlen(wfc->input_stroke) != message->stroke_len)) {
            /* 前方一致、付加情報付きの候補はここでは取得しない */
            return 0;
        } else {
            /* 完全一致は候補使用とする */
            return 1;
        }
    }

    /* 連文節変換用に、フィルタリング開始位置を取得 */
    start_pos = foption->search_phrase_start;
    if (start_pos >= WFC_MAX_PARSE_LEN) {
        /* 例外時のエラーチェック追加 */
        return 0; /* NCH */
    }

    if (iwnn->njc_mode != NJC_MODE_NOT_CONVERTED) {
        /* 変換時の検索文字列取得 */
        yomi_tmp = iwnn->m_ConvResult.yomi;
    } else {
        /* 予測時の検索文字列取得 */
        yomi_tmp = iwnn->environment.yomi;
    }
    i = 0;
    while (yomi_tmp != (message->condition->yomi + message->yomi_pos)) {
        if (start_pos >= WFC_MAX_PARSE_LEN) {
            /* 例外時のエラーチェック追加 */
            return 0; /* NCH */
        }

        yomi_tmp++;
        i++;
        if ((pinfo->syllable_info[start_pos].initial_char != WFC_NO_INITIAL_CHAR) ||
            (i == pinfo->phrase_pos[start_pos])) {
            i = pinfo->phrase_pos[start_pos];
            start_pos++;
        }
    }

    /* 付加情報が存在しない候補の場合 */
    if (message->additional_len == 0) {
        if ((pinfo->syllable_info[start_pos].initial_char == WFC_NO_INITIAL_CHAR) &&
            (wfc_sys_nj_strlen(pinfo->syllable_info[start_pos].syllable_list[0]) == message->stroke_len)) {
            /* 英字候補が見つかった */
            return 1;
        }
        /* 条件に一致しない */
        return 0;
    }

    if (foption->search_pattern == WFC_PARSE_PATTERN_CORR) {
        /* 同表記チェック */
        if (wfc_i_is_homonym(&foption->work_buf, message->string) == 1) {
            /* 既に取得済みの候補 */
            return 0;
        }
        /* 補正候補取得時は使用とする */
        return 1;
    }

    /* 入力文字列に応じた候補の付加情報分割数判定 */
    for (i = 0; i < message->additional_len; i++) {
        if ((message->additional[i] == wfc->active_dic_set_info->internal_tone_char[0]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[1]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[2]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[3]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[4]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[5]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[6]) ||
            (message->additional[i] == WFC_CHAR_APP) ||
            (message->additional[i] == WFC_CHAR_UNDER)) {
            phrase_cnt++;
        }
    }
    if (phrase_cnt == 0) {
        return 0;
    }
    if ((iwnn->njc_mode != NJC_MODE_NOT_CONVERTED) &&
        (foption->search_phrase_cnt < phrase_cnt)) {
        /* 変換モードが初期状態でない かつ 文字分割数を超える候補は、候補未使用とする。 */
        return 0; /*NCH*/
    }

    for (loop_cnt = start_pos; loop_cnt < (start_pos + phrase_cnt); loop_cnt++) {
        add_cnt = 0;

        if (loop_cnt >= WFC_MAX_PARSE_LEN) {
            /* 例外時のエラーチェック追加 */
            return 0; /* NCH */
        }

        if (pstr[add_cnt] != WFC_CHAR_UNDER) {
            /* 付加情報を1音節ずつ取得 */
            while (pstr[add_cnt] != WFC_CHAR_NUL) {
                add[add_cnt] = pstr[add_cnt];
                add_cnt++;
                if (add_cnt > WFC_MAX_SYLLABLE_LEN) {
                    return 0; /*NCH*/
                }
                if ((pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[0]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[1]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[2]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[3]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[4]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[5]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[6]) ||
                    (pstr[add_cnt] == WFC_CHAR_APP)) {
                    break;
                }
            }
            add[add_cnt] = WFC_CHAR_NUL;

            /* 音節文字列リストに存在するか確認 */
            for (i = 0; i < pinfo->syllable_info[loop_cnt].syllable_list_cnt; i++) {
                if (wfc_sys_nj_strcmp(pinfo->syllable_info[loop_cnt].syllable_list[i], add) == 0) {
                    /* tone文字までポインタを進める */
                    pstr += wfc_sys_nj_strlen(pinfo->syllable_info[loop_cnt].syllable_list[i]);
                    break;
                }
            }
            if (i == pinfo->syllable_info[loop_cnt].syllable_list_cnt) {
                return 0;
            }

            /* tone文字を確認する */
            if ((pinfo->syllable_info[loop_cnt].tone_char != WFC_CHAR_NUL) &&
                (*pstr != WFC_CHAR_APP) &&
                (*pstr != pinfo->syllable_info[loop_cnt].tone_char)) {
                /* tone文字が異なるため、未使用 */
                return 0;
            }
            /* 次の音節までポインタを進める */
            pstr++;

        } else {
            /* 付加情報が"_"の場合、"_"が現れなくなるまでループする */
            while (*pstr == WFC_CHAR_UNDER) {
                if (loop_cnt >= WFC_MAX_PARSE_LEN) {
                    /* 例外時のエラーチェック追加 */
                    return 0; /* NCH */
                }

                if (pinfo->syllable_info[loop_cnt].tone_char != WFC_CHAR_NUL) {
                    /* 声調入力時は候補未使用とする */
                    return 0;
                }

                /* 入力した音節の文字数を取得 */
                if (loop_cnt == 0) {
                    phrase_len = pinfo->phrase_pos[loop_cnt];
                } else {
                    phrase_len = pinfo->phrase_pos[loop_cnt] - pinfo->phrase_pos[loop_cnt - 1];
                }
                if (phrase_len > 1) {
                    /* 入力した音節が複数文字の場合は候補未使用とする */
                    return 0;
                }

                pstr++;
                loop_cnt++;
            }

            loop_cnt--;
        }
    }

    /* 同表記チェック */
    if (wfc_i_is_homonym(&foption->work_buf, message->string) == 1) {
        /* 既に取得済みの候補 */
        return 0;
    }

    if (loop_cnt <= 0) {
        return 0; /*NCH*/
    }
    /* 使用入力文字数の設定 */
    if (start_pos == 0) {
        input_len = pinfo->phrase_pos[loop_cnt - 1];
    } else {
        input_len = pinfo->phrase_pos[loop_cnt - 1] - pinfo->phrase_pos[start_pos - 1];
    }
    NJ_SET_INPUT_LEN_TO_STEM(&message->result->word, input_len);

    /* 候補使用とする */
    return 1;
}


/**
 * 音節分割時フィルタリング関数(統合辞書フィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_parse_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                                       /* WFC_CLASSポインタ */
    WFC_CHAR *pstr = NULL;                                /* 付加情報ポインタ */
    WFC_CHAR *yomi_tmp = NULL;                            /* 読み文字列位置確認用 */
    WFC_CHAR add[WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN];    /* 付加情報バッファ用 */
    WFC_PARSE_FILTER_OPTION *foption = NULL;              /* フィルタオプション情報 */
    WFC_PARSE_INFO *pinfo = NULL;                         /* 音節情報 */
    WFC_UINT16 loop_cnt, i;                               /* ループ処理用 */
    WFC_UINT8 add_cnt = 0;                                /* ループカウント */
    WFC_UINT8 start_pos = 0;                              /* 比較開始位置 */
    WFC_UINT8 phrase_len;                                 /* 音節文字数 */
    WFC_UINT8 phrase_cnt = 0;                             /* 音節数 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報、付加情報を取得 */
    wfc = (WFC_CLASS*)(message->option);
    foption = wfc->parse_foption;
    pinfo = &(foption->parse_info[foption->search_pattern]);
    pstr = message->additional;

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1; /*NCH*/
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (foption->search_pattern == WFC_PARSE_PATTERN_NONE) {
        /* 統合辞書から分割パターンなしの候補は取得しない */
        return 0;
    }

    /* 連文節変換用に、フィルタリング開始位置を取得 */
    start_pos = foption->search_phrase_start;
    if (iwnn->njc_mode != NJC_MODE_NOT_CONVERTED) {
        /* 変換時の検索文字列取得 */
        yomi_tmp = iwnn->m_ConvResult.yomi;
    } else {
        /* 予測時の検索文字列取得 */
        yomi_tmp = iwnn->environment.yomi;
    }
    i = 0;
    while (yomi_tmp != (message->condition->yomi)) {
        yomi_tmp++;
        i++;
        if ((pinfo->syllable_info[start_pos].initial_char != WFC_NO_INITIAL_CHAR) ||
            (i == pinfo->phrase_pos[start_pos])) {
            i = pinfo->phrase_pos[start_pos];
            start_pos++;
        }
    }

    /* 付加情報が存在しない候補の場合 */
    if (message->additional_len == 0) {
        if ((pinfo->syllable_info[start_pos].initial_char == WFC_NO_INITIAL_CHAR) &&
            (wfc_sys_nj_strlen(pinfo->syllable_info[start_pos].syllable_list[0]) == message->stroke_len)) {
            /* 英字候補が見つかった */
            return 1;
        }
        /* 条件に一致しない */
        return 0;
    }

    if (foption->search_pattern == WFC_PARSE_PATTERN_CORR) {
        /* 補正候補取得時は使用とする */
        return 1;
    }

    /* 入力文字列に応じた候補の付加情報分割数判定 */
    for (i = 0; i < message->additional_len; i++) {
        if ((message->additional[i] == wfc->active_dic_set_info->internal_tone_char[0]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[1]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[2]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[3]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[4]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[5]) ||
            (message->additional[i] == wfc->active_dic_set_info->internal_tone_char[6]) ||
            (message->additional[i] == WFC_CHAR_APP) ||
            (message->additional[i] == WFC_CHAR_UNDER)) {
            phrase_cnt++;
        }
    }
    if (phrase_cnt == 0) {
        return 0;
    }
    if (foption->search_phrase_cnt < phrase_cnt) {
        /* 文字分割数を超える候補は、候補未使用とする。 */
        return 0;
    }

    for (loop_cnt = start_pos; loop_cnt < (start_pos + phrase_cnt); loop_cnt++) {
        add_cnt = 0;

        if (pstr[add_cnt] != WFC_CHAR_UNDER) {
            /* 付加情報を1音節ずつ取得 */
            while (pstr[add_cnt] != WFC_CHAR_NUL) {
                add[add_cnt] = pstr[add_cnt];
                add_cnt++;
                if (add_cnt > WFC_MAX_SYLLABLE_LEN) {
                    return 0; /*NCH*/
                }
                if ((pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[0]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[1]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[2]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[3]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[4]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[5]) ||
                    (pstr[add_cnt] == wfc->active_dic_set_info->internal_tone_char[6])
                    ) {
                    break;
                }
            }
            add[add_cnt] = WFC_CHAR_NUL;


            /* 音節文字列リストに存在するか確認 */
            for (i = 0; i < pinfo->syllable_info[loop_cnt].syllable_list_cnt; i++) {
                if (wfc_sys_nj_strcmp(pinfo->syllable_info[loop_cnt].syllable_list[i], add) == 0) {
                    /* tone文字までポインタを進める */
                    pstr += wfc_sys_nj_strlen(pinfo->syllable_info[loop_cnt].syllable_list[i]);
                    break;
                }
            }
            if (i == pinfo->syllable_info[loop_cnt].syllable_list_cnt) {
                return 0;
            }

            /* tone文字を確認する */
            if ((pinfo->syllable_info[loop_cnt].tone_char != WFC_CHAR_NUL) &&
                (*pstr != pinfo->syllable_info[loop_cnt].tone_char)) {
                /* tone文字が異なるため、未使用 */
                return 0;
            }
            /* 次の音節までポインタを進める */
            pstr++;
        } else {
            /* 付加情報が"_"の場合、"_"が現れなくなるまでループする */
            while (*pstr == WFC_CHAR_UNDER) {
                if (pinfo->syllable_info[loop_cnt].tone_char != WFC_CHAR_NUL) {
                    /* 声調入力時は候補未使用とする */
                    return 0;
                }

                /* 入力した音節の文字数を取得 */
                if (loop_cnt == 0) {
                    phrase_len = pinfo->phrase_pos[loop_cnt];
                } else {
                    phrase_len = pinfo->phrase_pos[loop_cnt] - pinfo->phrase_pos[loop_cnt - 1];
                }
                if (phrase_len > 1) {
                    /* 入力した音節が複数文字の場合は候補未使用とする */
                    return 0;
                }

                pstr++;
                loop_cnt++;
            }

            loop_cnt--;
        }
    }

    /* 候補使用とする */
    return 1;
}


/**
 * 区切り分割モード時フィルタリング関数(辞書引きフィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_separate_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                      /* WFC_CLASSポインタ */
    WFC_CHAR *pstr;                      /* 付加情報ポインタ */
    WFC_CHAR *pinput;                    /* 読み文字列ポインタ */
    WFC_PARSE_FILTER_OPTION *foption;    /* フィルタオプション情報 */
    WFC_INT16 ret = 0;                   /* 返値 */
    WFC_UINT16 i;                        /* ループ処理用 */
    WFC_UINT8 phrase_cnt = 1;            /* フレーズ数 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報、付加情報を取得 */
    wfc = (WFC_CLASS*) message->option;
    foption = wfc->parse_foption;
    pstr = message->additional;
    pinput = wfc->input_stroke;

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/

    /* 付加情報が存在しない候補の場合 */
    if (message->additional_len == 0) {
        /* 候補未使用とする。 */
        return 0;
    }

    /* 入力文字列に応じた候補の付加情報分割数判定 */
    for (i = 0; i < message->additional_len; i++) {
        if (message->additional[i] == WFC_CHAR_APP) {
            phrase_cnt++;
        }
    }

    if ((foption->search_phrase_cnt) != phrase_cnt) {
        /* 文字分割数に一致しない候補は、候補未使用とする。 */
        return 0;
    }

    while (*pstr != WFC_CHAR_NUL) {
        if (*pinput == *pstr) {
            /* 入力文字と候補が一致 */
            pinput++;
        } else {
            /* 入力文字と候補が異なる */
            if ((*pinput == WFC_CHAR_APP) ||
                (*pinput == WFC_CHAR_NUL)) {
                if (foption->search_pattern == WFC_SEARCH_FULL) {
                    /* 完全一致候補ではない */
                    return 0;
                }
                ret = 1;
            } else if (*pinput == WFC_CHAR_AST) {
                /* ワイルドカード入力 */
                if ((*pstr == WFC_CHAR_APP) || (*pstr == WFC_CHAR_NUL)) {
                    return 0;
                }
                pinput++;
            } else {
                return 0;
            }
        }
        pstr++;
    }

    if ((*pinput == WFC_CHAR_NUL) || (*pinput == WFC_CHAR_APP)) {
        if (foption->search_pattern == WFC_SEARCH_FULL) {
            /* 完全一致の場合 */
            ret = 1;
        }
    } else {
        ret = 0;
    }

    return ret;
}


/**
 * 区切り分割モード時フィルタリング関数(統合辞書フィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_separate_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                      /* WFC_CLASSポインタ */
    WFC_CHAR *pstr;                      /* 付加情報ポインタ */
    WFC_CHAR *pinput;                    /* 読み文字列ポインタ */
    WFC_PARSE_FILTER_OPTION *foption;    /* フィルタオプション情報 */
    WFC_INT16 ret = 0;                   /* 返値 */
    WFC_UINT16 i;                        /* ループ処理用 */
    WFC_UINT8 phrase_cnt = 1;            /* フレーズ数 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報、付加情報を取得 */
    wfc = (WFC_CLASS*) message->option;
    foption = wfc->parse_foption;
    pstr = message->additional;
    pinput = wfc->input_stroke;

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1; /*NCH*/
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/

    /* 付加情報が存在しない候補の場合 */
    if (message->additional_len == 0) {
        /* 候補未使用とする。 */
        return 0;
    }

    /* 入力文字列に応じた候補の付加情報分割数判定 */
    for (i = 0; i < message->additional_len; i++) {
        if (message->additional[i] == WFC_CHAR_APP) {
            phrase_cnt++;
        }
    }

    if ((foption->search_phrase_cnt) != phrase_cnt) {
        /* 文字分割数に一致しない候補は、候補未使用とする。 */
        return 0;
    }

    while (*pstr != WFC_CHAR_NUL) {
        if (*pinput == *pstr) {
            /* 入力文字と候補が一致 */
            pinput++;
        } else {
            /* 入力文字と候補が異なる */
            if ((*pinput == WFC_CHAR_APP) ||
                (*pinput == WFC_CHAR_NUL)) {
                if (foption->search_pattern == WFC_SEARCH_FULL) {
                    /* 完全一致候補ではない */
                    return 0;
                }
                ret = 1;
            } else if (*pinput == WFC_CHAR_AST) {
                /* ワイルドカード入力 */
                if ((*pstr == WFC_CHAR_APP) || (*pstr == WFC_CHAR_NUL)) {
                    return 0;
                }
                pinput++;
            } else {
                return 0;
            }
        }
        pstr++;
    }

    if ((*pinput == WFC_CHAR_NUL) || (*pinput == WFC_CHAR_APP)) {
        if (foption->search_pattern == WFC_SEARCH_FULL) {
            /* 完全一致の場合 */
            ret = 1;
        }
    } else {
        ret = 0;
    }

    return ret;
}


/**
 * 完全一致優先フィルタリング関数(辞書引きフィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_comp_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                      /* WFC_CLASSポインタ */
    WFC_CHAR *p_add;                     /* 付加情報ポインタ */
    WFC_CHAR *p_input;                   /* 入力文字列 */
    WFC_PARSE_FILTER_OPTION *foption;    /* フィルタオプション情報 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報、付加情報を取得 */
    wfc = (WFC_CLASS*)(message->option);
    foption = wfc->parse_foption;
    p_add = message->additional;
    p_input = wfc->input_stroke;

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (foption->actual_input_len == message->stroke_len) {
        /* 検索用文字列長と候補読み文字列長が完全一致する候補は常に使用 */
        return 1;
    }

    if (foption->search_pattern == WFC_SEARCH_FULL) {
        /* 直前の条件確認にて前方一致候補であることが保証されるため、完全一致取得時である場合では候補未使用とする */
        return 0;
    }

    /* 付加情報が存在しない候補の場合 */
    if (message->additional_len == 0) {
        /* 候補未使用とする。 */
        return 0;
    }

    if (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_COMPLETE_PRIORITY) {
        /* 付加情報の区切り文字を飛ばしながら
           入力文字列、付加情報のポインタを進める */
        while ((*p_add != WFC_CHAR_NUL) && ((*p_input != WFC_CHAR_NUL))) {
            if (*p_input == WFC_CHAR_APP) {
                /* 入力文字列に区切り文字が含まれている場合はポインタを進める */
                p_input++;
                continue;
            }

            if (*p_add == WFC_CHAR_APP) {
                /* 付加情報文字列に区切り文字が含まれている場合はポインタを進める */
                p_add++;
                continue;
            }

            p_input++;
            p_add++;
        }
    } else {
        /* クイック入力時の確認 */
        while ((*p_add != WFC_CHAR_NUL) && ((*p_input != WFC_CHAR_NUL))) {
            if ((*p_add == WFC_CHAR_APP) && (*p_input != WFC_CHAR_NUL)) {
                /* 付加情報が'で、入力が末尾でない場合、付加情報のポインタを進める */
                p_add++;
                continue;
            }

            if (*p_input == WFC_CHAR_APP) {
                /* 入力文字列に区切り文字が含まれている場合はポインタを進める */
                p_input++;
                continue;
            }

            if ((p_add == message->additional) || (*(p_add - 1) == WFC_CHAR_APP)) {
                /* 先頭がきたら、入力文字列と付加情報文字列のポインタを進める */
                p_input++;
                p_add++;
                continue;
            }

            if ((*(p_add + 1) == WFC_CHAR_APP) || (*(p_add + 1) == WFC_CHAR_NUL)) {
                /* 末尾がきたら、入力文字列のポインタを進める */
                p_input++;
            }

            p_add++;
        }
    }

    if (wfc->input_stroke_len != foption->actual_input_len) {
        /* 区切り文字を含む入力文字列である場合 */
        if ((*p_input == WFC_CHAR_NUL) && (*p_add == WFC_CHAR_NUL)) {
            /* 入力文字列と付加情報文字列が同じ文字列長として一致する場合は、候補使用とする。
             * しかし区切り文字を含んだ入力文字列と候補付加情報が一致する場合、
             * 区切り文字を除いた文字列と候補読み情報が一致することが前提になるためNCHとする。
             */
            return 1; /*NCH*/
        } else {
            return 0;
        }

    } else {
        while (*p_add != WFC_CHAR_NUL) {
            if (*p_add == WFC_CHAR_APP) {
                /* 入力文字列に対応する位置以降に区切りがある場合、候補未使用とする */
                return 0;
            }
            p_add++;
        }
    }

    /* 候補使用とする */
    return 1;
}


/**
 * 完全一致優先フィルタリング関数(統合辞書フィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_comp_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                      /* WFC_CLASSポインタ */
    WFC_CHAR *p_add;                     /* 付加情報ポインタ */
    WFC_CHAR *p_input;                   /* 入力文字列 */
    WFC_PARSE_FILTER_OPTION *foption;    /* フィルタオプション情報 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報、付加情報を取得 */
    wfc = (WFC_CLASS*)(message->option);
    foption = wfc->parse_foption;
    p_add = message->additional;
    p_input = wfc->input_stroke;

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1; /*NCH*/
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (foption->actual_input_len == message->stroke_len) {
        /* 検索用文字列長と候補読み文字列長が完全一致する候補は常に使用 */
        return 1;
    }

    if (foption->search_pattern == WFC_SEARCH_FULL) {
        /* 直前の条件確認にて前方一致候補であることが保証されるため、完全一致取得時である場合では候補未使用とする */
        return 0;
    }

    /* 付加情報が存在しない候補の場合 */
    if (message->additional_len == 0) {
        /* 候補未使用とする。 */
        return 0;
    }

    if (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_COMPLETE_PRIORITY) {
        /* 付加情報の区切り文字を飛ばしながら
           入力文字列、付加情報のポインタを進める */
        while ((*p_add != WFC_CHAR_NUL) && ((*p_input != WFC_CHAR_NUL))) {
            if (*p_input == WFC_CHAR_APP) {
                /* 入力文字列に区切り文字が含まれている場合はポインタを進める */
                p_input++;
                continue;
            }

            if (*p_add == WFC_CHAR_APP) {
                /* 付加情報文字列に区切り文字が含まれている場合はポインタを進める */
                p_add++;
                continue;
            }

            p_input++;
            p_add++;
        }
    } else {
        /* クイック入力時の確認 */
        while ((*p_add != WFC_CHAR_NUL) && ((*p_input != WFC_CHAR_NUL))) {
            if ((*p_add == WFC_CHAR_APP) && (*p_input != WFC_CHAR_NUL)) {
                /* 付加情報が'で、入力が末尾でない場合、付加情報のポインタを進める */
                p_add++;
                continue;
            }

            if (*p_input == WFC_CHAR_APP) {
                /* 入力文字列に区切り文字が含まれている場合はポインタを進める */
                p_input++;
                continue;
            }

            if ((p_add == message->additional) || (*(p_add - 1) == WFC_CHAR_APP)) {
                /* 先頭がきたら、入力文字列と付加情報文字列のポインタを進める */
                p_input++;
                p_add++;
                continue;
            }

            if ((*(p_add + 1) == WFC_CHAR_APP) || (*(p_add + 1) == WFC_CHAR_NUL)) {
                /* 末尾がきたら、入力文字列のポインタを進める */
                p_input++;
            }

            p_add++;
        }
    }

    if (wfc->input_stroke_len != foption->actual_input_len) {
        /* 区切り文字を含む入力文字列である場合 */
        if ((*p_input == WFC_CHAR_NUL) && (*p_add == WFC_CHAR_NUL)) {
            /* 入力文字列と付加情報文字列が同じ文字列長として一致する場合は、候補使用とする。
             * しかし区切り文字を含んだ入力文字列と候補付加情報が一致する場合、
             * 区切り文字を除いた文字列と候補読み情報が一致することが前提になるためNCHとする。
             */
            return 1; /*NCH*/
        } else {
            return 0;
        }

    } else {
        while (*p_add != WFC_CHAR_NUL) {
            if (*p_add == WFC_CHAR_APP) {
                /* 入力文字列に対応する位置以降に区切りがある場合、不採用とする */
                return 0;
            }
            p_add++;
        }
    }

    /* 候補使用とする */
    return 1;
}


/**
 * 五筆字型フィルタリング関数(辞書引きフィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_wubi_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                      /* WFC_CLASSポインタ */
    WFC_PARSE_FILTER_OPTION *foption;    /* フィルタオプション情報 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報を取得 */
    wfc = (WFC_CLASS*)(message->option);
    foption = wfc->parse_foption;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1;
    }

    if ((foption->search_pattern == WFC_SEARCH_FULL) &&
        (wfc->input_stroke_len != message->stroke_len)) {
        /* 完全一致取得時は前方一致候補を未使用 */
        return 0;
    }

    if ((NJ_GET_RESULT_DIC(message->result->operation_id) == NJ_DIC_LEARN) &&
        (wfc->input_stroke_len <= 2)) {
        /* 入力が2文字以下では学習候補を未使用とする */
        return 0;
    }

    if ((wfc->input_stroke_len <= 2) &&
        (message->string_len > WFC_CHAR_LEN(message->string))) {
        /*
         * 下記をどちらも満たす場合、未使用とする
         *  ・入力が2文字以下
         *  ・表記が2文字以上 (サロゲートペアを考慮)
         */
        return 0;
    }

    return 1;
}


/**
 * 五筆字型フィルタリング関数(統合辞書フィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_wubi_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                      /* WFC_CLASSポインタ */
    WFC_PARSE_FILTER_OPTION *foption;    /* フィルタオプション情報 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報を取得 */
    wfc = (WFC_CLASS*)(message->option);
    foption = wfc->parse_foption;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1; /*NCH*/
    }

    if ((foption->search_pattern == WFC_SEARCH_FULL) &&
        (wfc->input_stroke_len != message->stroke_len)) {
        /* 完全一致取得時は前方一致候補を未使用 */
        return 0;
    }

    if ((wfc->input_stroke_len <= 2) &&
        (message->string_len > WFC_CHAR_LEN(message->string))) {
        /*
         * 下記をどちらも満たす場合、未使用とする
         *  ・入力が2文字以下 (サロゲートペアは考慮不要)
         *  ・表記が2文字以上 (サロゲートペアを考慮)
         */
        return 0;
    }

    return 1;
}

/**
 * ハングルフィルタリング関数(辞書引きフィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_hangul_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                                       /* WFC_CLASSポインタ */
    WFC_CHAR *p_add = NULL;                               /* 付加情報ポインタ */
    WFC_CHAR add[WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN];    /* 付加情報バッファ用 */
    WFC_PARSE_FILTER_OPTION *foption = NULL;              /* フィルタオプション情報 */
    WFC_PARSE_INFO *pinfo = NULL;                         /* 音節情報 */
    WFC_UINT16 i;                                         /* ループ処理用 */
    WFC_UINT16 syllable_len;                              /* 音節文字列リストの長さ */
    WFC_UINT8 phrase_idx, pattern;                        /* ループ処理用 */
    WFC_UINT8 add_cnt;                                    /* 付加情報文字数1音節分 */
    WFC_UINT8 phrase_cnt = 0;                             /* 候補の音節数 */
    WFC_UINT8 match_phrase_cnt;                           /* 候補の音節一致数 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報、付加情報を取得 */
    wfc = (WFC_CLASS *)(message->option);
    foption = wfc->parse_foption;
    p_add = message->additional;

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if ((NJ_GET_RESULT_DIC(message->result->operation_id) != NJ_DIC_LEARN) &&
        (NJ_GET_RESULT_DIC(message->result->operation_id) != NJ_DIC_USER) &&
        ((wfc->input_stroke_len + WFC_STRING_LEN_LIMIT) < message->string_len)) {
        /* (入力文字数 + WFC_STRING_LEN_LIMIT) を超える表記長の候補は未使用とする */
        return 0;
    }

    if (foption->search_pattern == WFC_PARSE_PATTERN_NONE) {
        /* 同表記チェック */
        if (wfc_i_is_homonym(&foption->work_buf, message->string) == 1) {
            /* 既に取得済みの候補 */
            return 0;
        }
        return 1;
    }

    if (message->additional_len == 0) {
        /* 付加情報が存在しない候補は未使用とする */
        return 0;
    }

    /* 入力文字列に応じた候補の付加情報分割数判定 */
    for (i = 0; i < (WFC_UINT16)message->additional_len; i++) {
        if (message->additional[i] == WFC_CHAR_0) {
            phrase_cnt++;
        }
    }

    /* 分割パターンのループ */
    for (pattern = foption->search_pattern; pattern < foption->next_search_pattern; pattern++) {
        pinfo = &(foption->parse_info[pattern]);

        if (phrase_cnt < pinfo->phrase_cnt) {
            /* 縮小候補は取得しない */
            continue;
        }
        p_add = message->additional;
        match_phrase_cnt = 0;

        /* 候補の文節数分ループ */
        for (phrase_idx = 0; phrase_idx < pinfo->phrase_cnt; phrase_idx++) {
            add_cnt = 0;

            /* 付加情報を1音節ずつ取得 */
            while (p_add[add_cnt] != WFC_CHAR_NUL) {
                add[add_cnt] = p_add[add_cnt];
                add_cnt++;
                if (add_cnt > WFC_MAX_SYLLABLE_LEN) {
                    return 0; /*NCH*/
                }
                if (p_add[add_cnt] == WFC_CHAR_0) {
                    break;
                }
            }
            add[add_cnt] = WFC_CHAR_NUL;

            /* 音節文字列リストに存在するか確認 */
            for (i = 0; i < pinfo->syllable_info[phrase_idx].syllable_list_cnt; i++) {

                syllable_len = wfc_sys_nj_strlen(pinfo->syllable_info[phrase_idx].syllable_list[i]);
                if (syllable_len == 1) {
                    /* 1音節 イニシャル(前方一致)確認 */
                    if (wfc_sys_nj_strncmp(pinfo->syllable_info[phrase_idx].syllable_list[i], add, syllable_len) == 0) {
                        /* 区切り位置までポインタを進める */
                        p_add += add_cnt;
                        break;
                    }
                } else {
                    /* 1音節 フル(完全一致)確認 */
                    if (wfc_sys_nj_strcmp(pinfo->syllable_info[phrase_idx].syllable_list[i], add) == 0) {
                        /* 区切り位置までポインタを進める */
                        p_add += add_cnt;
                        break;
                    }
                }
            }
            if (i == pinfo->syllable_info[phrase_idx].syllable_list_cnt) {
                /* 候補と一致しなかった */
                break;
            }

            /* 次の音節までポインタを進める */
            p_add++;
            match_phrase_cnt++;
        }
        if (match_phrase_cnt == pinfo->phrase_cnt) {
            /* 全音節OK */
            /* 同表記チェック */
            if (wfc_i_is_homonym(&foption->work_buf, message->string) == 1) {
                /* 既に取得済みの候補 */
                return 0;
            }
            return 1;
        }
    }

    /* 候補未使用とする */
    return 0;
}


/**
 * ハングルフィルタリング関数(統合辞書フィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_hangul_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                                       /* WFC_CLASSポインタ */
    WFC_CHAR *p_add = NULL;                               /* 付加情報ポインタ */
    WFC_CHAR add[WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN];    /* 付加情報バッファ用 */
    WFC_PARSE_FILTER_OPTION *foption = NULL;              /* フィルタオプション情報 */
    WFC_PARSE_INFO *pinfo = NULL;                         /* 音節情報 */
    WFC_UINT16 i;                                         /* ループ処理用 */
    WFC_UINT16 syllable_len;                              /* 音節文字列リストの長さ */
    WFC_UINT8 phrase_idx, pattern;                        /* ループ処理用 */
    WFC_UINT8 add_cnt;                                    /* 付加情報文字数1音節分 */
    WFC_UINT8 phrase_cnt = 0;                             /* 候補の音節数 */
    WFC_UINT8 match_phrase_cnt;                           /* 候補の音節一致数 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* オプション情報、付加情報を取得 */
    wfc = (WFC_CLASS *)(message->option);
    foption = wfc->parse_foption;
    p_add = message->additional;

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測取得時は使用とする */
        return 1; /*NCH*/
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (message->additional_len == 0) {
        /* 付加情報が存在しない候補は未使用とする */
        return 0;
    }

    if ((wfc->input_stroke_len + WFC_STRING_LEN_LIMIT) < message->string_len) {
        /* (入力文字数 + WFC_STRING_LEN_LIMIT) を超える表記長の候補は未使用とする */
        return 0;
    }

    if (foption->search_pattern == WFC_PARSE_PATTERN_NONE) {
        /* 同表記チェック */
        if (wfc_i_is_homonym(&foption->work_buf, message->string) == 1) {
            /* 既に取得済みの候補 */
            return 0;
        }
        return 1;
    }

    /* 入力文字列に応じた候補の付加情報分割数判定 */
    for (i = 0; i < (WFC_UINT16)message->additional_len; i++) {
        if (message->additional[i] == WFC_CHAR_0) {
            phrase_cnt++;
        }
    }

    /* 分割パターンのループ */
    for (pattern = foption->search_pattern; pattern < foption->next_search_pattern; pattern++) {
        pinfo = &(foption->parse_info[pattern]);

        if (phrase_cnt < pinfo->phrase_cnt) {
            /* 縮小候補は取得しない */
            continue;
        }
        p_add = message->additional;
        match_phrase_cnt = 0;

        /* 候補の文節数分ループ */
        for (phrase_idx = 0; phrase_idx < pinfo->phrase_cnt; phrase_idx++) {
            add_cnt = 0;

            /* 付加情報を1音節ずつ取得 */
            while (p_add[add_cnt] != WFC_CHAR_NUL) {
                add[add_cnt] = p_add[add_cnt];
                add_cnt++;
                if (add_cnt > WFC_MAX_SYLLABLE_LEN) {
                    return 0; /*NCH*/
                }
                if (p_add[add_cnt] == WFC_CHAR_0) {
                    break;
                }
            }
            add[add_cnt] = WFC_CHAR_NUL;

            /* 音節文字列リストに存在するか確認 */
            for (i = 0; i < pinfo->syllable_info[phrase_idx].syllable_list_cnt; i++) {

                syllable_len = wfc_sys_nj_strlen(pinfo->syllable_info[phrase_idx].syllable_list[i]);
                if (syllable_len == 1) {
                    /* 1音節 イニシャル(前方一致)確認 */
                    if (wfc_sys_nj_strncmp(pinfo->syllable_info[phrase_idx].syllable_list[i], add, syllable_len) == 0) {
                        /* 区切り位置までポインタを進める */
                        p_add += add_cnt;
                        break;
                    }
                } else {
                    /* 1音節 フル(完全一致)確認 */
                    if (wfc_sys_nj_strcmp(pinfo->syllable_info[phrase_idx].syllable_list[i], add) == 0) {
                        /* 区切り位置までポインタを進める */
                        p_add += add_cnt;
                        break;
                    }
                }
            }
            if (i == pinfo->syllable_info[phrase_idx].syllable_list_cnt) {
                /* 候補と一致しなかった */
                break;
            }

            /* 次の音節までポインタを進める */
            p_add++;
            match_phrase_cnt++;
        }
        if (match_phrase_cnt == pinfo->phrase_cnt) {
            /* 全音節OK */
            /* 同表記チェック */
            if (wfc_i_is_homonym(&foption->work_buf, message->string) == 1) {
                /* 既に取得済みの候補 */
                return 0;
            }
            return 1;
        }
    }

    /* 候補未使用とする */
    return 0;
}

/**
 * スワイプ入力用フィルタリング関数(辞書引きフィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_swipe_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                                            /* WFC_CLASSポインタ */
    WFC_SWIPE_AREA *swipe;                                     /* スワイプ入力連携作業領域 */
    WFC_STRING_ENTITY_T *pEntity = NULL;                       /* 重複候補削除ハッシュのエントリーポイント */
    WFC_CHAR  tmp_string[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];     /* 比較用文字列生成用 */
    WFC_INT16 ret;                                             /* 戻り値 */
    WFC_UINT8 find_flg;                                        /* 検出フラグ */
    WFC_UINT8 i;                                               /* ループ処理用 */
    WFC_UINT32 dic_type;                                       /* 辞書種別 */
    WFC_CHAR  *str;                                            /* 文字列比較用ポインタ */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    if (message->option == NULL) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* スワイプ入力連携情報を取得 */
    wfc   = (WFC_CLASS *)(message->option);
    swipe = &(wfc->swipe_area);

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測入力時は常に使用とする */
        return 1;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 読み文字列を比較用にキャピタライズを行い、比較を行う */
    wfc_com_to_upper(wfc->caps, wfc->caps_2nd_idx, &(wfc->active_dic_set_info->letterset),
                     (WFC_UINT8*)message->stroke, (WFC_UINT8*)tmp_string, message->stroke_len);

    /* 辞書種別を取得 */
    dic_type = NJ_GET_DIC_TYPE_EX(message->result->word.stem.loc.type, message->result->word.stem.loc.handle);

    if (!((dic_type == NJ_DIC_TYPE_FUSION) ||                         /* 統合辞書       */
          (dic_type == NJ_DIC_TYPE_FUSION_HIGH_COMPRESS) ||           /* 統合辞書(高圧縮タイプ) */
          (dic_type == NJ_DIC_TYPE_FUSION_STORAGE) ||                 /* 統合辞書(ストレージ辞書) */
          (dic_type == NJ_DIC_TYPE_FUSION_HIGH_COMPRESS_STORAGE))) {  /* 統合辞書(ストレージ辞書)(高圧縮タイプ) */
        /* 検索キーとの一致チェック */
        find_flg = 0;
        for (i = 0; i < swipe->swipe_input_for_wfc.search_key_set_size; i++) {
            /* 先頭文字のチェック */
            str = (WFC_CHAR*)&(swipe->swipe_input_for_wfc.search_key_set[i].key_string[0]);
            if (wfc_sys_nj_strncmp(&tmp_string[0], str, (WFC_UINT16)WFC_CHAR_LEN(str)) != 0) {
                continue;
            }
            str += WFC_CHAR_LEN(str);

            /* 末尾文字のチェック */
            if ((message->stroke_len >= 2) && (WFC_CHAR_LEN(&tmp_string[message->stroke_len - 2]) == 2)) {
                /* サロゲートペア文字の場合 */
                if (wfc_sys_nj_strncmp(&tmp_string[message->stroke_len - 2], str, (WFC_UINT16)WFC_CHAR_LEN(str)) != 0) {
                    continue;
                }
            } else {
                /* 通常文字の場合 */
                if (wfc_sys_nj_strncmp(&tmp_string[message->stroke_len - 1], str, (WFC_UINT16)WFC_CHAR_LEN(str)) != 0) {
                    continue;
                }
            }

            /* 先頭文字、末尾文字が検索キーと一致 */
            find_flg = 1;
            break;
        }

        if (find_flg == 0) {
            /* 検索キーと一致する候補が見つからなかった */
            return 0;
        }

        /* 候補文字列の小文字への統一化 */
        wfc_com_to_lower(&(wfc->active_dic_set_info->letterset), (WFC_UINT8*)message->stroke, (WFC_UINT8*)tmp_string, message->stroke_len);

        /* 正規表現文字列との一致チェック */
        ret = njex_regexp_match(&(swipe->regexp), tmp_string);
        if (ret <= 0) {
            /* 正規表現に不一致 */
            return 0;
        }
    }

    /* キャピタライズ後の表記文字列を生成 */
    wfc_com_to_upper(wfc->caps, wfc->caps_2nd_idx, &(wfc->active_dic_set_info->letterset),
                     (WFC_UINT8*)message->string, (WFC_UINT8*)tmp_string, message->string_len);

    /* 候補重複チェック */
    pEntity = wfc_i_find_hash(wfc, tmp_string, message->string_len);
    if (pEntity == NULL) {
        wfc_i_append_hash(wfc, tmp_string, message->string_len);
        return 1;
    }

    /* 候補未使用とする */
    return 0;
}

/**
 * スワイプ入力用フィルタリング関数(統合辞書フィルター)
 *
 * @param[in]    iwnn       解析情報クラス
 * @param[in]    message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
extern WFC_INT16 wfc_conv_swipe_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;                                            /* WFC_CLASSポインタ */
    WFC_SWIPE_AREA *swipe;                                     /* スワイプ入力連携作業領域 */
    WFC_CHAR  tmp_string[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];     /* 比較用文字列生成用 */
    WFC_INT16 ret;                                             /* 戻り値 */
    WFC_UINT8 find_flg;                                        /* 検出フラグ */
    WFC_UINT8 i;                                               /* ループ処理用 */
    WFC_CHAR  *str;                                            /* 文字列比較用ポインタ */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if ((iwnn == NULL) || (message == NULL)) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    if (message->option == NULL) {
        /* 候補未使用とする */
        return 0; /*NCH*/
    }

    /* スワイプ入力連携情報を取得 */
    wfc = (WFC_CLASS*)(message->option);
    swipe = &(wfc->swipe_area);

    if (wfc->input_stroke_len == 0) {
        /* 繋がり予測入力時は常に使用とする */
        return 1; /*NCH*/
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 読み文字列を比較用にキャピタライズを行い、比較を行う */
    wfc_com_to_upper(wfc->caps, wfc->caps_2nd_idx, &(wfc->active_dic_set_info->letterset),
                     (WFC_UINT8*)message->stroke, (WFC_UINT8*)tmp_string, message->stroke_len);

    /* 検索キーとの一致チェック */
    find_flg = 0;
    for (i = 0; i < swipe->swipe_input_for_wfc.search_key_set_size; i++) {
        /* 先頭文字のチェック */
        str = (WFC_CHAR*)&(swipe->swipe_input_for_wfc.search_key_set[i].key_string[0]);
        if (wfc_sys_nj_strncmp(&tmp_string[0], str, (WFC_UINT16)WFC_CHAR_LEN(str)) != 0) {
            continue;
        }
        str += WFC_CHAR_LEN(str);

        /* 末尾文字のチェック */
        if ((message->stroke_len >= 2) && (WFC_CHAR_LEN(&tmp_string[message->stroke_len - 2]) == 2)) {
            /* サロゲートペア文字の場合 */
            if (wfc_sys_nj_strncmp(&tmp_string[message->stroke_len - 2], str, (WFC_UINT16)WFC_CHAR_LEN(str)) != 0) {
                continue;
            }
        } else {
            /* 通常文字の場合 */
            if (wfc_sys_nj_strncmp(&tmp_string[message->stroke_len - 1], str, (WFC_UINT16)WFC_CHAR_LEN(str)) != 0) {
                continue;
            }
        }

        /* 先頭文字、末尾文字が検索キーと一致 */
        find_flg = 1;
        break;
    }

    if (find_flg == 0) {
        /* 検索キーと一致する候補が見つからなかった */
        return 0;
    }

    /* 候補文字列の小文字への統一化 */
    wfc_com_to_lower(&(wfc->active_dic_set_info->letterset), (WFC_UINT8*)message->stroke, (WFC_UINT8*)tmp_string, message->stroke_len);

    /* 正規表現文字列との一致チェック */
    ret = njex_regexp_match(&(swipe->regexp), tmp_string);
    if (ret <= 0) {
        /* 正規表現に不一致 */
        return 0;
    }

    return 1;
}

/**
 * @brief 検索文字列生成関数
 *
 * <b>処理内容</b>
 *  - 検索用文字列を生成する。
 *
 * @param[in]     *wfc    WFC_CLASS領域のポインタ
 * @param[out]    *str    生成文字列
 *
 * @retval    =0    正常
 */
extern WFC_INT16 wfc_conv_get_search_string(WFC_CLASS *wfc, WFC_CHAR *str) {
    WFC_PARSE_FILTER_OPTION *foption;
    WFC_PARSE_INFO *pinfo;
    WFC_INT16 i, j;             /* カウント用 */

    foption = wfc->parse_foption;
    pinfo = &(foption->parse_info[foption->search_pattern]);

    for (i = foption->search_phrase_start; i < (foption->search_phrase_start + foption->search_phrase_cnt); i++) {
        if (pinfo->syllable_info[i].initial_char != WFC_NO_INITIAL_CHAR) {
            *str = pinfo->syllable_info[i].initial_char;
            for (j = 0; j < wfc->active_dic_set_info->initials_fuzzyset.fuzzyset_count; j++) {
                /* ファジー設定に存在する文字の場合、辞書に登録の読みに合わせて文字を置き換える */
                if (*str == wfc->active_dic_set_info->initials_fuzzyset.second[j][0]) {
                    *str = wfc->active_dic_set_info->initials_fuzzyset.first[j][0];
                    break;
                }
            }
            str++;
        } else {
            /* イニシャル文字がない場合は文字列を全てコピー */
            wfc_sys_nj_strcpy(str, pinfo->syllable_info[i].syllable_list[0]);
            str += wfc_sys_nj_strlen(pinfo->syllable_info[i].syllable_list[0]);
        }
    }
    *str = NJ_CHAR_NUL;

    return 0;
}

/**
 * @brief 分割後予測候補取得関数
 *
 * <b>処理内容</b>
 *  - 検索用文字列を使用して候補の検索を行う。
 *
 * @param[in,out]    *wfc_class         WFC_CLASS領域のポインタ
 * @param[in]        *yomi              検索文字列
 * @param[in]        input_len          使用入力文字数
 * @param[in]        *variant_option    読み変形オプション領域のポインタ
 *
 * @retval    =1    候補あり
 * @retval    =0    候補なし
 * @retval    <0    エラー
 */
extern WFC_INT16 wfc_conv_parsed_analyze(WFC_CLASS *wfc, WFC_CHAR *yomi, WFC_UINT8 input_len, NJ_YOMI_VARIANT_OPTION *variant_option) {
    WFC_CAND *pcand = &(wfc->cand_info);
    WFC_WORK_BUF *buf;
    WFC_CHAR *ptr;
    NJ_RESULT *result;
    WFC_UINT16 i;
    WFC_INT16 ret;
    WFC_UINT16 tmp_cnt = pcand->candidate_cnt;
    WFC_UINT8 giji = 0;

    while (pcand->candidate_cnt < wfc->predict_info.ainfo.forecast_limit) {
        result = &(pcand->candidate[pcand->candidate_cnt]);
        ret = njx_analyze(&(wfc->iwnn),
                          variant_option,
                          yomi,
                          result,
                          &(wfc->predict_info.ainfo));
        if (ret < 0) {
            /* 異常 */
            return ret;
        } else if (ret == 0) {
            /* 候補取得完了 */
            break;
        } else {
            /* 補正候補取得時、入力補正(誤入力DB)以外の候補は取得しない */
            if ((wfc->parse_foption->search_pattern == WFC_PARSE_PATTERN_CORR) &&
                (NJ_GET_RESULT_YOMI(result->operation_id) != NJ_YOMI_CORRECT_DB)) {
                yomi = NULL; /*NCH*/
                continue; /*NCH*/
            }

            /* 擬似辞書以外からの擬似候補の場合、出力しない */
            if (NJ_GET_RESULT_FUNC(result->operation_id) == NJ_FUNC_CONVERT_MULTIPLE) {
                for (i = 0; i < wfc->iwnn.environment.conv_buf.multiple_keep_len[NJ_GET_MULTIPLE_INDEX(result->word_info)]; i++) {
                    if (wfc->iwnn.environment.conv_buf.multiple_keep[NJ_GET_MULTIPLE_INDEX(result->word_info)][i].word.stem.loc.handle == NULL) {
                        giji = 1;
                        break;
                    }
                }
            }
        }

        if (giji == 1) {
            break;
        }

        NJ_SET_INPUT_LEN_TO_STEM(&(result->word), input_len);
        pcand->parse_pattern[pcand->candidate_cnt] = wfc->parse_foption->search_pattern;
        pcand->candidate_cnt++;
        yomi = NULL;
    }

    /* 1候補以上取得できた場合 */
    if (pcand->candidate_cnt > tmp_cnt) {
        /* 同表記バッファ更新 */
        buf = &(wfc->parse_foption->work_buf);
        ptr = &(buf->work[buf->current * (WFC_MAX_RESULT_LEN + WFC_TERM_LEN)]);
        for (i = 0; i <= wfc->iwnn.h_buf.workbuf.max_index; i++) {
            if (wfc->iwnn.h_buf.workbuf.use_flag[i] == 1) {
                wfc_sys_nj_strcpy(ptr, &(wfc->iwnn.h_buf.workbuf.work[i * (WFC_MAX_RESULT_LEN + WFC_TERM_LEN)]));
                buf->current++;
                if (buf->current > WFC_MAX_CANDIDATE) {
                    break;
                }
                ptr += (WFC_MAX_RESULT_LEN + WFC_TERM_LEN);
            }
        }
        return 1;
    }

    return 0;
}

/****************************************************************************/
/*                            内部関数                                      */
/****************************************************************************/
/**
 * @brief 擬似候補設定関数
 *
 * <b>処理内容</b>
 *  - 擬似候補タイプを設定する。
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 * @param[in]        type    擬似候補タイプ
 *                             WFC_GIJISET_PREDICT  : 予測用擬似セット
 *                             WFC_GIJISET_CONVERT  : 変換用擬似セット
 *                             WFC_GIJISET_EISUKANA : 英数カナ用擬似セット
 *
 * @retval     戻り値無し
 *
 * @attention
 *  - 
 *
 * @note
 *  - 
 *
 */
static WFC_VOID wfc_i_set_giji(WFC_CLASS *wfc, WFC_UINT8 type) {

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* iwnnの辞書頻度学習領域に、指定された擬似候補タイプを指定する */
    if (wfc->active_dic_set_info->gijidic_idx >= 0) {
        if (type < WFC_GIJISET_MAX) {
            wfc->iwnn.dic_set.dic[wfc->active_dic_set_info->gijidic_idx].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID*)&wfc->active_dic_set_info->gijiset[type];
        } else {
            wfc->iwnn.dic_set.dic[wfc->active_dic_set_info->gijidic_idx].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL; /*NCH*/
        }
    }

    return;
}


/**
 * @brief 連文節変換取得関数
 *
 * <b>処理内容</b>
 *  - 連文節変換を行う。
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 *
 * @retval    >0     文節数
 * @retval    <=0    異常
 *
 * @attention
 *  - 
 *
 * @note
 *  - 
 *
 */
static WFC_INT16 wfc_i_get_conv(WFC_CLASS *wfc) {
    WFC_CHAR *pstroke = NULL;    /* 解析対象文字列 */
    WFC_INT16 ret;               /* 戻り値用       */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /* 入力文字列 */
    if (wfc->active_dic_set_info->parse_dic_flg == 1) {
        wfc->parse_foption->search_string_cnt = 0;
        wfc->parse_foption->search_pattern = 0;
        wfc->parse_foption->search_phrase_start = 0;
        wfc->parse_foption->search_phrase_cnt = wfc->parse_foption->parse_info[0].phrase_cnt;
        wfc_conv_get_search_string(wfc, wfc->parse_foption->search_string[wfc->parse_foption->search_string_cnt]);
        pstroke = wfc->parse_foption->search_string[wfc->parse_foption->search_string_cnt];
    } else {
        pstroke = wfc->input_stroke;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 文節変換 */
    if ((wfc->active_dic_set_info->parse_dic_flg == 1) &&
        (wfc->active_dic_set_info->search_charset.charset_count > 0)) {
        /* 読み変形オプション設定 */
        wfc->active_dic_set_info->variant_option.charset = &(wfc->active_dic_set_info->search_charset);
        wfc->active_dic_set_info->variant_option.correct_option = NULL;

        /* 予測オプション設定 */
        wfc->predict_info.ainfo.mode = (NJ_NO_TANBUN | NJ_NO_RENBUN);

        ret = wfc_i_parsed_conv(wfc, &(wfc->active_dic_set_info->variant_option));
    } else {
        ret = njx_conv(&(wfc->iwnn),
                         (NJ_CHAR *)pstroke,
                         NJ_MAX_PHRASE,
                         wfc->conv_info.divide_pos,
                         wfc->cand_info.segment);
    }

    if (ret > 0) {
        /* 変換成功 */
        wfc->cand_info.segment_cnt = ret;
        if (wfc->active_dic_set_info->parse_dic_flg == 1) {
            wfc->parse_foption->search_string_cnt++;
        }
    }

    return ret;
}


/**
 * @brief 拡張連文節変換取得関数
 *
 * <b>処理内容</b>
 *  - 拡張連文節変換を行う。
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 *
 * @retval    >0     文節数
 * @retval    <=0    異常
 *
 * @attention
 *  -
 *
 * @note
 *  -
 *
 */
static WFC_INT16 wfc_i_get_ext_conv(WFC_CLASS *wfc) {
    NJ_EXT_CONV_INFO *ext_conv_info; /* かな漢字変換拡張情報 */
    WFC_CHAR *pstroke = NULL;        /* 解析対象文字列 */
    WFC_INT16 ret;                   /* 戻り値用       */
    WFC_UINT8 focus_seg_pos;         /* 注目文節位置 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /* 入力文字列 */
    pstroke = wfc->input_stroke;

    ext_conv_info = (NJ_EXT_CONV_INFO *)wfc->ext_conv_work;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if ((ext_conv_info->devide_pos_num == 0) &&
        (ext_conv_info->result_states[0] == 0)) {
        /* 初回変換判定 */
        focus_seg_pos = 0;
    } else {
        focus_seg_pos = wfc->conv_info.focus_seg_pos + 1;
    }

    /* 文節変換 */
    ret = njx_ext_conv(&(wfc->iwnn),
                       (NJ_CHAR *)pstroke,
                       focus_seg_pos,
                       wfc->conv_info.divide_pos,
                       wfc->cand_info.segment,
                       (NJ_EXT_CONV_INFO *)wfc->ext_conv_work);

    if (ret > 0) {
        /* 変換成功 */
        wfc->cand_info.segment_cnt = ret;
    } else if (ret < 0) {
        /* エラー */
        ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_EXT_CONV);
    }

    return ret;
}


/**
 * @brief オプション設定関数
 *
 * <b>処理内容</b>
 *  - iWnnエンジンのオプションを設定する。
 *
 * @param[in,out]    *wfc    Frameworkクラス構造体
 *
 * @retval    >=0    成功
 * @retval    <0     異常
 *
 * @attention
 *  - 
 *
 * @note
 *  - 
 *
 */
static WFC_INT16 wfc_i_set_option(WFC_CLASS *wfc) {
    WFC_INT16 ret;    /* Engine API 戻り値 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* Engine API オプション設定 実行 */
    /* iWnn動作パラメータの設定を行う */
    ret = njx_set_option(&(wfc->iwnn), &(wfc->option));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_SET_OPTION);
    }

    return ret;
}


/**
 * @brief 変換関数  for 予測変換モード
 *
 * <b>処理内容</b>
 *  - 予測変換モードでの変換を行う。
 *
 * @param[in,out]    *wfc                       WFC_CLASS領域のポインタ
 * @param[in]        stroke_min                 取得候補最小読み文字列長
 * @param[in]        stroke_max                 取得候補最大読み文字列長
 * @param[in]        divide_pos                 文節区切り位置(0-origin)
 * @param[in]        forecast_limit             最大予測候補取得数
 * @param[in]        forecast_learn_limit       学習辞書内最大予測候補取得数
 * @param[in]        forecast_compound_limit    複合語予測学習最大候補取得数
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_mode_pred(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max, WFC_UINT8 divide_pos, WFC_UINT16 forecast_limit, WFC_UINT16 forecast_learn_limit, WFC_UINT16 forecast_compound_limit) {
    WFC_UINT16 s_cnt;    /* 検索回数            */
    WFC_INT16  ret;      /* 内部公開関数 戻り値 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 擬似候補セット 設定 */
    wfc_i_set_giji(wfc, WFC_GIJISET_PREDICT);

    /* 予測変換用情報として共通情報を設定 */
    wfc->predict_info.ainfo.char_min                = (NJ_UINT8)stroke_min;
    wfc->predict_info.ainfo.char_max                = (NJ_UINT8)stroke_max;
    if (forecast_limit == 0) {
        if (wfc->input_stroke_len == 0) {
            wfc->predict_info.ainfo.forecast_limit = WFC_MAX_CANDIDATE;
        } else {
            wfc->predict_info.ainfo.forecast_limit = NJ_DEFAULT_FORECAST_LIMIT;
        }
    } else {
        wfc->predict_info.ainfo.forecast_limit = forecast_limit;
    }
    if (forecast_learn_limit == 0) {
        wfc->predict_info.ainfo.forecast_learn_limit = NJ_DEFAULT_FORECAST_LEARN_LIMIT;
    } else {
        wfc->predict_info.ainfo.forecast_learn_limit = forecast_learn_limit;
    }
    if (forecast_compound_limit == 0) {
        wfc->predict_info.ainfo.forecast_compound_limit = NJ_DEFAULT_FORECAST_COMPOUND_LIMIT;
    } else {
        wfc->predict_info.ainfo.forecast_compound_limit = forecast_compound_limit;
    }

    /* 文節区切り位置を内部用文節区切り位置へ変換 */
    wfc->predict_info.ainfo.in_divide_pos = (WFC_UINT8)wfc_com_calc_pos(wfc, (WFC_INT16)divide_pos, WFC_TO_INTERNAL_POS);
    if (wfc->input_stroke_len == stroke_max) {
        wfc->predict_info.ainfo.mode |= NJ_NO_YOSOKU;
    } else {
        wfc->predict_info.ainfo.mode &= ~NJ_NO_YOSOKU;
    }
    s_cnt = NJ_MAX_CANDIDATE;

    /* 予測候補取得 */
    ret = wfc_com_get_prediction(wfc, s_cnt);

    /* 内部用文節区切り位置を文節区切り位置へ変換 */
    wfc->predict_info.divide_pos = (WFC_UINT8)wfc_com_calc_pos(wfc, (WFC_INT16)wfc->predict_info.ainfo.out_divide_pos, WFC_FROM_INTERNAL_POS);

    return ret;
}


/**
 * @brief 変換関数  for 連文節変換モード
 *
 * <b>処理内容</b>
 *  - 連文節変換モードでの変換を行う。
 *
 * @param[in,out]    *wfc          WFC_CLASS領域のポインタ
 * @param[in]        divide_pos    文節区切位置(0-origin)
 *
 * @retval    >=0    文節数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_mode_conv(WFC_CLASS *wfc, WFC_UINT8 divide_pos) {
    WFC_INT16 ret;     /* Engine API 戻り値 */
    WFC_UINT8 tmp_pos; /* 作業用文節位置 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 変換用として擬似候補を設定 */
    wfc_i_set_giji(wfc, WFC_GIJISET_CONVERT);

    /* 連文節変換用に内部用文節区切位置を設定 */
    wfc->conv_info.divide_pos = (WFC_UINT8)wfc_com_calc_pos(wfc, (WFC_INT16)divide_pos, WFC_TO_INTERNAL_POS);

    /* 連文節変換 */
    ret = wfc_i_get_conv(wfc);


    if (ret < 0) {
    /* 連文節変換結果：異常 */
        return ret;

    } else if (ret == 0) {
    /* 連文節変換結果：文節なし */
        /* 擬似候補取得 */
        ret = njex_get_giji(&wfc->iwnn, wfc->input_stroke, NJ_TYPE_HIRAGANA, wfc->cand_info.segment);

        /* 取得失敗 */
        if (ret < 0) {
            return ret;
        }
        /* 取得成功 */
        wfc->cand_info.segment_cnt = 1;
    }

    /* 文節区切位置 設定 */
    tmp_pos = (WFC_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(wfc->cand_info.segment[0].word))
                          + NJ_GET_YLEN_FROM_FZK(&(wfc->cand_info.segment[0].word)));

    /* 内部用文節区切り位置を文節区切り位置に変換 */
    wfc->conv_info.divide_pos = (WFC_UINT8)wfc_com_calc_pos(wfc, (WFC_INT16)tmp_pos, WFC_FROM_INTERNAL_POS);

    return wfc->cand_info.segment_cnt;
}


/**
 * @brief 変換関数  for 英数カナ変換モード
 *
 * <b>処理内容</b>
 *  - 英数カナ変換モードでの変換を行う。
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_mode_eisukana(WFC_CLASS *wfc) {
    NJ_DIC_SET  dicset;     /* 辞書セット           */
    NJ_DIC_SET  tmp_dicset; /* 一時保存用           */
    WFC_PREDICT t_pred;     /* 予測候補取得条件保持 */
    WFC_INT16   ret;        /* Engine API 戻り値    */
    WFC_INT16   dic_cnt;    /* ループ処理用         */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 変換用として擬似候補を設定 */
    wfc->giji_mode = WFC_MODE_GIJI_ON;
    wfc_i_set_giji(wfc, WFC_GIJISET_EISUKANA);

    /* 擬似候補取得用擬似セット 初期化 */
    wfc_sys_memset(&dicset, 0x00, sizeof(NJ_DIC_SET));

    /* ルール辞書 設定 */
    dicset.rHandle[NJ_MODE_TYPE_HENKAN] = wfc->active_dic_set_info->dicset.rHandle[NJ_MODE_TYPE_HENKAN];
    dicset.rHandle[NJ_MODE_TYPE_YOSOKU] = wfc->active_dic_set_info->dicset.rHandle[NJ_MODE_TYPE_YOSOKU];
    dicset.rHandle[NJ_MODE_TYPE_MORPHO] = wfc->active_dic_set_info->dicset.rHandle[NJ_MODE_TYPE_MORPHO];

    /* 辞書情報 設定 */
    for (dic_cnt = 0; dic_cnt < NJ_MAX_DIC; dic_cnt++) {
        if (wfc->iwnn.dic_set.dic[dic_cnt].type == NJ_DIC_H_TYPE_PROGRAM) {
            dicset.dic[dic_cnt] =  wfc->iwnn.dic_set.dic[dic_cnt];
        }
    }

    /* 擬似候補取得用辞書セットに置き換え */
    tmp_dicset = wfc->iwnn.dic_set;
    NJ_SET_ENV(wfc->iwnn, dicset);

    /* 予測候補検索条件 退避 */
    wfc_sys_memcpy(&t_pred, &wfc->predict_info, sizeof(WFC_PREDICT));

    /* 英数カナ候補取得用検索条件 設定 */
    wfc->predict_info.flexible_search               = WFC_FLEXIBLE_SEARCH_OFF;
    wfc->predict_info.ainfo.mode                    = (NJ_NO_LEARN | NJ_NO_YOSOKU | NJ_NO_RENBUN | NJ_NO_TANBUN);
    wfc->predict_info.ainfo.forecast_compound_limit = 0;
    wfc->predict_info.ainfo.forecast_learn_limit    = 0;
    wfc->predict_info.ainfo.forecast_limit          = 0;
    wfc->predict_info.ainfo.char_min                = 0;
    wfc->predict_info.ainfo.char_max                = NJ_MAX_LEN;

    /* 検索開始 */
    ret = wfc_com_get_prediction(wfc, (WFC_UINT16)wfc->active_dic_set_info->gijiset[WFC_GIJISET_EISUKANA].count);
    if (ret < 0) {
        NJ_SET_ENV(wfc->iwnn, tmp_dicset);
        return ret;
    }

    /* 予測候補検索条件 復元 */
    wfc_sys_memcpy(&wfc->predict_info, &t_pred, sizeof(WFC_PREDICT));

    /* 辞書セット 復元 */
    NJ_SET_ENV(wfc->iwnn, tmp_dicset);

    return ret;
}


/**
 * @brief 変換関数  for 予測変換モード<交ぜ書きモード>
 *
 * <b>処理内容</b>
 *  - 予測変換モードでの変換を行う。<交ぜ書き対応>
 *
 * @param[in,out]    *wfc                       WFC_CLASS領域のポインタ
 * @param[in]        stroke_min                 取得候補最小読み文字列長
 * @param[in]        stroke_max                 取得候補最大読み文字列長
 * @param[in]        forecast_limit             最大予測候補取得数
 * @param[in]        forecast_learn_limit       学習辞書内最大予測候補取得数
 * @param[in]        forecast_compound_limit    複合語予測学習最大候補取得数
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_mode_pred_mix(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max, WFC_UINT16 forecast_limit, WFC_UINT16 forecast_learn_limit, WFC_UINT16 forecast_compound_limit) {
    WFC_UINT16 s_cnt;    /* 検索回数            */
    WFC_INT16  ret;      /* 内部公開関数 戻り値 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 擬似候補セット 設定 */
    wfc_i_set_giji(wfc, WFC_GIJISET_PREDICT);

    /* 予測変換用情報として共通情報を設定 */
    wfc->predict_info.ainfo.char_min = (NJ_UINT8)stroke_min;
    wfc->predict_info.ainfo.char_max = (NJ_UINT8)stroke_max;
    if (wfc->input_stroke_len == 0) {
        return 0;
    } else {
        if (forecast_limit == 0) {
            wfc->predict_info.ainfo.forecast_limit = NJ_DEFAULT_FORECAST_LIMIT;
        } else {
            wfc->predict_info.ainfo.forecast_limit = forecast_limit;
        }
    }
    if (forecast_learn_limit == 0) {
        wfc->predict_info.ainfo.forecast_learn_limit = NJ_DEFAULT_FORECAST_LEARN_LIMIT;
    } else {
        wfc->predict_info.ainfo.forecast_learn_limit = forecast_learn_limit;
    }
    if (forecast_compound_limit == 0) {
        wfc->predict_info.ainfo.forecast_compound_limit = NJ_DEFAULT_FORECAST_COMPOUND_LIMIT;
    } else {
        wfc->predict_info.ainfo.forecast_compound_limit = forecast_compound_limit;
    }
    if (wfc->input_stroke_len == stroke_max) {
        wfc->predict_info.ainfo.mode |= NJ_NO_YOSOKU;
    } else {
        wfc->predict_info.ainfo.mode &= ~NJ_NO_YOSOKU;
    }
    wfc->predict_info.ainfo.mode &= ~NJ_HEAD_CONV_ON;
    wfc->predict_info.ainfo.mode &= ~NJ_YOMINASI_ON;
    s_cnt = NJ_MAX_CANDIDATE;

    /* 予測候補取得 */
    ret = wfc_com_get_prediction_mix(wfc, s_cnt);

    return ret;
}


/**
 * @brief 変換関数  for 連文節変換拡張モード
 *
 * <b>処理内容</b>
 *  - 連文節変換拡張モードでの変換を行う。
 *
 * @param[in,out]    *wfc              WFC_CLASS領域のポインタ
 * @param[in]        focus_seg_pos     注目文節位置(0-origin)
 * @param[in]        divide_pos        文節区切位置(0-origin)
 *
 * @retval    >=0    文節数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_mode_ext_conv(WFC_CLASS *wfc, WFC_UINT8 focus_seg_pos, WFC_UINT8 divide_pos) {
    WFC_INT16 ret;     /* Engine API 戻り値 */
    WFC_UINT8 tmp_pos; /* 作業用文節位置 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 変換用として擬似候補を設定 */
    wfc_i_set_giji(wfc, WFC_GIJISET_CONVERT);

    /* 連文節変換用に内部用文節区切位置を設定 */
    wfc->conv_info.divide_pos = (WFC_UINT8)wfc_com_calc_pos(wfc, (WFC_INT16)divide_pos, WFC_TO_INTERNAL_POS);

    /* 連文節変換用に内部用対象文節位置を設定 */
    wfc->conv_info.focus_seg_pos = focus_seg_pos;

    /* 拡張連文節変換 */
    ret = wfc_i_get_ext_conv(wfc);

    if (ret < 0) {
        /* 連文節変換結果：異常 */
        return ret;
    } else if (ret == 0) {
        /* 連文節変換結果：文節なし */
        /* 擬似候補取得 */
        ret = njex_get_giji(&wfc->iwnn, wfc->input_stroke, NJ_TYPE_HIRAGANA, wfc->cand_info.segment); /*NCH*/

        /* 取得失敗 */
        if (ret < 0) { /*NCH*/
            return ret; /*NCH*/
        }
        /* 取得成功 */
        wfc->cand_info.segment_cnt = 1; /*NCH*/
    }

    /* 文節区切位置 設定 */
    tmp_pos = (WFC_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(wfc->cand_info.segment[0].word))
                          + NJ_GET_YLEN_FROM_FZK(&(wfc->cand_info.segment[0].word)));

    /* 内部用文節区切り位置を文節区切り位置に変換 */
    wfc->conv_info.divide_pos = (WFC_UINT8)wfc_com_calc_pos(wfc, (WFC_INT16)tmp_pos, WFC_FROM_INTERNAL_POS);

    return wfc->cand_info.segment_cnt;
}


/**
 * @brief ハッシュテーブル検索処理
 *
 * <b>処理内容</b>
 *
 * @param[in]    *wfc          WFC_CLASS領域のポインタ
 * @param[in]    *string       検索文字列
 * @param[in]    string_len    検索文字列長
 *
 * @retval    0    正常終了
 *
 */
static WFC_STRING_ENTITY_T* wfc_i_find_hash(WFC_CLASS *wfc, NJ_CHAR *string, NJ_INT16 string_len) {
    WFC_STRING_ENTITY_T *subject = NULL;
    WFC_UINT32 hash = wfc_i_compute_hash(string, string_len);
    WFC_UINT32 count = 0;

    while ((subject = wfc_i_next_hash(wfc, hash, count)) != NULL) {
        if ((subject->string_len == string_len) &&
            ((wfc_sys_nj_strncmp((WFC_UINT16*)subject->string, (WFC_UINT16*)string, string_len)) == 0)) {
            break;
        }
        count++;
    }

    return subject;
}


/**
 * @brief ハッシュテーブル追加処理
 *
 * <b>処理内容</b>
 *
 * @param[in]    *wfc          WFC_CLASS領域のポインタ
 * @param[in]    *string       追加文字列
 * @param[in]    string_len    追加文字列長
 *
 * @retval    0    正常終了
 *
 */
static NJ_INT16 wfc_i_append_hash(WFC_CLASS *wfc, NJ_CHAR *string, NJ_INT16 string_len) {
    WFC_STRING_ENTITY_T entity;
    WFC_UINT32 count;
    WFC_UINT32 hash;
    WFC_UINT32 cursor;

    wfc_sys_nj_strncpy((WFC_UINT16*)entity.string, (WFC_UINT16*)string, string_len);
    entity.string[string_len] = WFC_CHAR_NUL;
    entity.string_len = string_len;

    for (count = 0; count < NJ_MAX_CANDIDATE; count++) {
        if ((wfc->hash_entity[count].string_len) == 0) {
            wfc->hash_entity[count] = entity;
            hash = wfc_i_compute_hash(string, string_len);
            cursor = wfc->hash_string[hash].count;
            wfc->hash_string[hash].entity[cursor] = &(wfc->hash_entity[count]);
            wfc->hash_string[hash].count++;
            break;
        }
    }

    return 0;
}


/**
 * @brief ハッシュ次ノード取得処理
 *
 * <b>処理内容</b>
 *
 * @param[in]    *wfc     WFC_CLASS領域のポインタ
 * @param[in]    hash     ハッシュ値
 * @param[in]    count    ハッシュインデックス
 *
 * @retval    !=NULL    ハッシュ次ノード
 * @retval    NULL      ハッシュ次ノードなし
 *
 */
static WFC_STRING_ENTITY_T* wfc_i_next_hash(WFC_CLASS *wfc, WFC_UINT32 hash, WFC_UINT32 count) {
    WFC_STRING_ENTITY_T *pEntity = NULL;

    if (wfc->hash_string[hash].count > 0) {
        if (count < wfc->hash_string[hash].count) {
            pEntity = wfc->hash_string[hash].entity[count];
        }
    }

    return pEntity;
}


/**
 * @brief ハッシュ値計算処理
 *
 * <b>処理内容</b>
 *
 * @param[in]    *string       文字列
 * @param[in]    string_len    文字列長
 *
 * @retval    ハッシュ値
 *
 */
static WFC_UINT32 wfc_i_compute_hash(NJ_CHAR* string, NJ_INT16 string_len) {
    WFC_INT32  count;
    WFC_UINT32 total = 0;

    for (count = 0; count < string_len; count++) {
        total += (WFC_UINT32)(string[count]);
    }

    return total % WFC_STRING_HASH_MAX;
}


/**
 * @brief 予測候補取得関数(分割辞書使用モード)
 *
 * <b>処理内容</b>
 *  - 曖昧検索の有効・無効判定を行う。
 *  - 絞込検索の有効・無効判定を行う。
 *  - 予測候補を取得する。
 *
 * @param[in,out]   *wfc_class     WFC_CLASS領域のポインタ
 * @param[in]        stroke_min    取得候補最小読み文字列長
 * @param[in]        stroke_max    取得候補最大読み文字列長
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_parsed_pred(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max) {
    WFC_CAND *pcand = &(wfc->cand_info);    /* 予測候補領域       */
    WFC_PARSE_INFO *pinfo;                  /* 分割情報 */
    WFC_PARSE_FILTER_OPTION *foption;       /* フィルタオプション情報 */
    NJ_ANALYZE_OPTION *ana_option;          /* 予測オプション */
    WFC_UINT16 i, j, k;                     /* ループ処理用変数 */
    WFC_INT16 ret;                          /* 戻り値用 */
    WFC_INT16 tmp_cnt = 0;                  /* 候補数保存用 */
    WFC_UINT16 correct_flg = 0;             /* 補正候補取得 */
    WFC_UINT16 tmp_mode = 0;                /* 解析制限保存用 */
    WFC_UINT8 search_len;                   /* 検索文字配列長 */
    WFC_UINT8 head_conv_flg = 0;            /* 縮小候補取得(1:NJ_HEAD_CONV_ON, 2:NJ_HEAD_CONV2_ON) */
    WFC_UINT8 renbun_flg = 1;               /* 連文節変換候補取得 */
    WFC_INT8 renbun_pattern = -1;           /* 連文節変換する分割パターン */

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 曖昧検索文字セットを取得 */
    if ((wfc->predict_info.flexible_search != WFC_FLEXIBLE_SEARCH_OFF) &&
        (wfc->active_dic_set_info->search_charset.charset_count != 0)) {
        wfc->active_dic_set_info->variant_option.charset = &(wfc->active_dic_set_info->search_charset);
    } else {
        wfc->active_dic_set_info->variant_option.charset = NULL;
    }

    /* 補正オプション設定 */
    wfc->active_dic_set_info->variant_option.correct_option = NULL;

    /* 絞込検索条件設定 */
    ana_option = &(wfc->predict_info.ainfo);

    /* 縮小候補取得設定の確認 */
    if ((ana_option->mode & NJ_HEAD_CONV_ON) != 0) {
        head_conv_flg = WFC_HEAD_CONV;
    }
    /* 縮小候補取得(制限あり)設定の確認 */
    if ((ana_option->mode & NJ_HEAD_CONV2_ON) != 0) {
        head_conv_flg = WFC_HEAD_CONV_LIMIT;
    }
    /* 連文節変換候補取得設定の確認 */
    if ((ana_option->mode & NJ_NO_RENBUN) != 0) {
        renbun_flg = 0;
    }
    /* 補正候補取得設定の確認 */
    if ((ana_option->mode & NJ_CORRECT_YOSOKU_ON) != 0) {
        correct_flg = ana_option->mode;
    }

    /* 解析制限設定 */
    ana_option->mode = (NJ_NO_TANBUN | NJ_NO_RENBUN);
    if (wfc->relation != 0) {
        ana_option->mode |= (NJ_RELATION_ON | NJ_YOMINASI_ON);
    } else {
        ana_option->mode &= ~NJ_RELATION_ON;
        ana_option->mode &= ~NJ_YOMINASI_ON;
    }
    /* 最大候補数取得する */
    ana_option->forecast_limit = WFC_MAX_CANDIDATE;

    foption = wfc->parse_foption;

    /* 付加情報なしユーザ辞書等の候補取得のため、完全一致検索を行う */
    foption->search_pattern = WFC_PARSE_PATTERN_NONE;
    ret = wfc_conv_parsed_analyze(wfc, wfc->input_stroke, (WFC_UINT8)wfc->input_stroke_len,
                                  &(wfc->active_dic_set_info->variant_option));
    if (ret < 0) {
        /* 異常 */
        return ret;
    }
    tmp_cnt = pcand->candidate_cnt;

    /* 連文節変換取得設定 */
    if (renbun_flg == 1) {
        /* 連文節変換を行う分割パターンを決める */
        for (i = 0; i < foption->parse_pattern_cnt; i++) {
            if ((foption->parse_info[i].incomplete_flg == 0) &&
                ((foption->parse_info[i].syllable_info[0].initial_char != WFC_NO_INITIAL_CHAR) ||
                 (renbun_pattern < 0))) {
                renbun_pattern = (WFC_INT8)i;
            }
        }
        if (renbun_pattern < 0) {
            renbun_pattern = 0;
        }
    }

    /* 検索用文字列使用数を初期化 */
    foption->search_string_cnt = 0;

    /* 入力文字数を縮めて検索を繰り返す */
    for (search_len = foption->actual_input_len; search_len > 0; search_len--) {
        /* 最大、最小使用文字数の範囲内以外はとばす */
        if ((search_len < stroke_min) || (search_len > stroke_max)) {
            continue;
        }

        /* 分割パターンごとに検索 */
        for (i = 0; i < foption->parse_pattern_cnt; i++) {
            /* 連文節変換候補取得切り替え */
            if (i == renbun_pattern) {
                ana_option->mode &= ~NJ_NO_RENBUN;
                renbun_pattern = -1;
            }

            /* 検索中分割パターンの設定 */
            foption->search_pattern = (WFC_UINT8)i;
            pinfo = &(foption->parse_info[foption->search_pattern]);

            for (j = 0; j < pinfo->phrase_cnt; j++) {
                /* 検索中のピンイン文字数に音節区切り位置があるか探す */
                if (pinfo->phrase_pos[j] == search_len) {
                    /* 検索中音節数の設定 */
                    foption->search_phrase_cnt = (j + 1);
                    foption->search_phrase_start = 0;

                    /* 検索用文字列生成 */
                    wfc_conv_get_search_string(wfc, foption->search_string[foption->search_string_cnt]);

                    /* 検索開始 */
                    ret = wfc_conv_parsed_analyze(wfc, foption->search_string[foption->search_string_cnt], search_len,
                                               &(wfc->active_dic_set_info->variant_option));
                    if (ret < 0) {
                        /* 異常 */
                        return ret;
                    } else if (ret > 0) {
                        foption->search_string_cnt++;
                        /* 候補を取得できたら以降連文節変換は行わない */
                        ana_option->mode |= NJ_NO_RENBUN;
                        renbun_pattern = -1;
                        /* 検索済みピンインを削除 */
                        wfc_i_delete_searched_element(foption);
                    }

                    if ((head_conv_flg == WFC_HEAD_CONV_LIMIT) &&
                        (foption->search_phrase_cnt == 1) && (ret > 0)) {
                        head_conv_flg = 0;
                    }

                    /* 連文節変換候補の取得 */
                    for (k = 0; k < foption->search_phrase_cnt; k++) {
                        if (pinfo->syllable_info[k].initial_char == WFC_NO_INITIAL_CHAR) {
                            break;
                        }
                    }
                    if ((wfc->active_dic_set_info->variant_option.charset != NULL) &&
                        ((ana_option->mode & NJ_NO_RENBUN) == 0) &&
                        (k == foption->search_phrase_cnt)) {
                        /* 連文節変換を無効にする */
                        ana_option->mode |= NJ_NO_RENBUN;

                        ret = wfc_i_parsed_conv(wfc, &(wfc->active_dic_set_info->variant_option));
                        if (ret < 0) {
                            /* 異常 */
                            return ret;
                        } else if (ret > 0) {
                            /* 連文節変換候補を取得したため、候補のカウントを進める */
                            pcand->candidate_cnt++;
                            tmp_cnt = pcand->candidate_cnt;
                        }
                    }

                    break;
                }
            }

            if (pcand->candidate_cnt >= ana_option->forecast_limit) {
                break;
            }

            if (foption->search_string_cnt >= WFC_MAX_STRING_PATTERN) {
                break; /*NCH*/
            }
        }

        /* 候補を頻度順にソートする */
        if ((pcand->candidate_cnt - tmp_cnt > 1) &&
            (tmp_cnt < WFC_MAX_CANDIDATE) &&
            (NJ_GET_RESULT_FUNC(pcand->candidate[(WFC_UINT16)tmp_cnt].operation_id) != NJ_FUNC_CONVERT_MULTIPLE)) {
            wfc_i_sort_cand_order_frequency(wfc, tmp_cnt, (WFC_INT16)(pcand->candidate_cnt - 1));
        }
        tmp_cnt = pcand->candidate_cnt;

        if (pcand->candidate_cnt >= ana_option->forecast_limit) {
            break;
        }

        /* 補正候補の取得 */
        if (correct_flg != 0) {
            /* 設定を一時退避 */
            tmp_mode = ana_option->mode;

            /* 補正オプション設定 */
            if ((correct_flg & NJ_CORRECT_YOSOKU_ON) != 0) {
                ana_option->mode |= NJ_CORRECT_YOSOKU_ON;
            }

            /* 補正候補の完全一致検索を行う */
            foption->search_pattern = WFC_PARSE_PATTERN_CORR;
            ret = wfc_conv_parsed_analyze(wfc, wfc->input_stroke, (WFC_UINT8)wfc->input_stroke_len,
                                          &(wfc->active_dic_set_info->variant_option));
            if (ret < 0) {
                /* 異常 */
                return ret; /*NCH*/
            }

            /* 設定を元に戻す */
            ana_option->mode = tmp_mode;
            correct_flg = 0;

            /* 候補を頻度順にソートする */
            if (pcand->candidate_cnt - tmp_cnt > 1) {
                wfc_i_sort_cand_order_frequency(wfc, tmp_cnt, (WFC_INT16)(pcand->candidate_cnt - 1));
            }
            tmp_cnt = pcand->candidate_cnt;

            if (pcand->candidate_cnt >= ana_option->forecast_limit) {
                break;
            }
        }

        /* NJ_HEAD_CONV_ONが指定されていないときは縮小候補を取得しない */
        if (head_conv_flg == 0) {
            break;
        }

        if (foption->search_string_cnt >= WFC_MAX_STRING_PATTERN) {
            break; /*NCH*/
        }
    }

    return pcand->candidate_cnt;
}


/**
 * @brief 予測候補取得関数(区切り指定モード)
 *
 * <b>処理内容</b>
 *  - 曖昧検索の有効・無効判定を行う。
 *  - 絞込検索の有効・無効判定を行う。
 *  - 予測候補を取得する。
 *
 * @param[in,out]   *wfc_class     WFC_CLASS領域のポインタ
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_separate_pred(WFC_CLASS *wfc) {
    WFC_CAND *pcand = &(wfc->cand_info);    /* 予測候補領域 */
    WFC_PARSE_FILTER_OPTION *foption;       /* フィルタオプション情報 */
    NJ_ANALYZE_OPTION *ana_option;          /* 予測オプション */
    NJ_CHAR *p_string = NULL;               /* 検索用文字列ポインタ */
    WFC_INT16 i, j;                         /* ループ処理用変数 */
    WFC_INT16 ret;                          /* 戻り値用 */
    WFC_INT16 tmp_cnt = 0;                  /* 候補数保存用 */
    WFC_UINT8 separate_cnt;                 /* 区切り文字数 */
    WFC_UINT8 input_len;                    /* 使用入力文字数 */
    WFC_UINT8 head_conv_flg = 0;            /* 縮小候補取得 */

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 曖昧検索文字セットを取得 */
    if ((wfc->predict_info.flexible_search != WFC_FLEXIBLE_SEARCH_OFF) &&
        (wfc->active_dic_set_info->search_charset.charset_count != 0)) {
        wfc->active_dic_set_info->variant_option.charset = &(wfc->active_dic_set_info->search_charset);
    } else {
        wfc->active_dic_set_info->variant_option.charset = NULL;
    }

    /* 補正オプション設定 非対応 */
    wfc->active_dic_set_info->variant_option.correct_option = NULL;

    /* 絞込検索条件設定 */
    ana_option = &(wfc->predict_info.ainfo);

    /* 縮小候補取得設定の確認 */
    if ((ana_option->mode & NJ_HEAD_CONV_ON) != 0) {
        head_conv_flg = 1;
    }

    /* 検索制限の設定 */
    ana_option->mode = (NJ_NO_TANBUN | NJ_NO_RENBUN);
    if (wfc->relation != 0) {
        ana_option->mode |= (NJ_RELATION_ON | NJ_YOMINASI_ON);
    } else {
        ana_option->mode &= ~NJ_RELATION_ON;
        ana_option->mode &= ~NJ_YOMINASI_ON;
    }

    /* 最大候補数取得する */
    ana_option->forecast_limit = WFC_MAX_CANDIDATE;

    foption = wfc->parse_foption;
    foption->actual_input_len = (WFC_UINT8)(wfc->input_stroke_len);

    if (wfc->input_stroke_len == 0) {
        return 0; /*NCH*/
    }

    /* 前回入力文字列と比較 */
    if ((wfc->input_stroke_len > 1) &&
        (wfc_sys_nj_strcmp(wfc->input_stroke, foption->separate_info.previous_input) == 0)) {
        wfc_i_get_from_buffer(wfc, 0);
        return pcand->candidate_cnt;
    }

    /* 初期化 */
    foption->parse_pattern_cnt = 1;
    memset(foption->search_string, 0x00, sizeof(foption->search_string));
    p_string = foption->search_string[0];
    /* 検索用文字列の先頭文字を格納 */
    *p_string = wfc->input_stroke[0];
    p_string++;

    /* 前回の入力文字列と比較 */
    for (i = 0; (i <= wfc->input_stroke_len) && (i < WFC_MAX_LEN); i++) {
        if ((wfc->input_stroke[i] != foption->separate_info.previous_input[i]) &&
            (foption->separate_info.cand_pos[0] != 0)) {
            /* 入力文字列が前回入力文字列と異なる場合の処理 */

            if ((wfc->input_stroke[i] == WFC_CHAR_NUL) &&
                (foption->separate_info.previous_input[i + 1] == WFC_CHAR_NUL)) {
                /* 前回入力文字列から1文字削除された */

                if (foption->separate_info.previous_input[i] == WFC_CHAR_APP) {
                    /* 区切り文字が削除された */

                    /* 使用入力文字数を更新 */
                    wfc_i_update_input_len_in_buffer(wfc, foption->parse_pattern_cnt, (WFC_UINT8)wfc->input_stroke_len);

                    /* 前回と同じ候補を返す */
                    wfc_i_get_from_buffer(wfc, 0);

                    wfc_sys_nj_strcpy(foption->separate_info.previous_input, wfc->input_stroke);
                    return pcand->candidate_cnt;
                }

                if (wfc->input_stroke[i - 1] == WFC_CHAR_APP) {
                    /* 文節の先頭1文字が削除された */

                    if (foption->parse_pattern_cnt < WFC_MAX_PARSE_LEN) {
                        /* 最長の表記を持つ候補をバッファから削除する */
                        wfc_i_add_to_buffer(wfc, 0, 0, (foption->parse_pattern_cnt + 1));
                    }
                    /* 縮小候補として保存されていた候補を取得する */
                    ret = wfc_i_get_from_buffer(wfc, foption->parse_pattern_cnt);
                    if (pcand->candidate_cnt >= WFC_MAX_CANDIDATE) {

                        wfc_sys_nj_strcpy(foption->separate_info.previous_input, wfc->input_stroke);
                        return pcand->candidate_cnt;
                    }
                    if (ret > 0) {
                        foption->parse_pattern_cnt = (ret - 1);
                    }
                }
                break;

            } else if ((foption->separate_info.previous_input[i] == WFC_CHAR_NUL) &&
                       (wfc->input_stroke[i + 1] == WFC_CHAR_NUL)) {
                /* 前回入力文字列から1文字入力された */

                if (wfc->input_stroke[i] == WFC_CHAR_APP) {
                    /* 区切り文字が入力された */

                    /* 使用入力文字数を更新 */
                    wfc_i_update_input_len_in_buffer(wfc, foption->parse_pattern_cnt, (WFC_UINT8)wfc->input_stroke_len);

                    /* 前回と同じ候補を返す */
                    wfc_i_get_from_buffer(wfc, 0);

                    wfc_sys_nj_strcpy(foption->separate_info.previous_input, wfc->input_stroke);
                    return pcand->candidate_cnt;
                }
                break;
            }

            /* 前回のバッファが使えないため、初期化する */
            for (j = 0; j < WFC_MAX_PARSE_LEN; j++) {
                foption->separate_info.cand_pos[j] = 0;
            }
        }

        /* 区切り文字を探し、文節数と検索用文字列を取得する */
        if (wfc->input_stroke[i] == WFC_CHAR_APP) {
            if ((i == 0) || (wfc->input_stroke[i + 1] == WFC_CHAR_APP)) {
                /* 不正入力のため、候補なし */
                foption->separate_info.previous_input[0] = WFC_CHAR_NUL;
                return 0;
            }

            if (wfc->input_stroke[i + 1] != WFC_CHAR_NUL) {
                /* 区切り文字が末尾でない場合、文節を増やす */
                foption->parse_pattern_cnt++;
                if (foption->parse_pattern_cnt > WFC_MAX_PARSE_LEN) {
                    /* 表記文字数が最大を超える */

                    /* 前回と同じ候補を返す */
                    wfc_i_get_from_buffer(wfc, 0);

                    wfc_sys_nj_strcpy(foption->separate_info.previous_input, wfc->input_stroke);
                    return pcand->candidate_cnt;
                }

                *p_string = wfc->input_stroke[i + 1];
                p_string++;
            }
        }
    }
    *p_string = WFC_CHAR_NUL;

    /* 前回入力文字列を更新 */
    wfc_sys_nj_strcpy(foption->separate_info.previous_input, wfc->input_stroke);

    if ((foption->search_string_cnt + 1) >= WFC_MAX_STRING_PATTERN) {
        /* 例外時のエラーチェック追加 */
        return (-1); /* NCH */
    }

    /* 検索用文字列を退避 */
    wfc_sys_nj_strcpy(foption->search_string[foption->search_string_cnt + 1],
                      foption->search_string[foption->search_string_cnt]);

    p_string = foption->search_string[0];

    /* 文節数ループ */
    for (i = foption->parse_pattern_cnt; i > 0; i--) {
        /* 取得する表記文字数の設定 */
        foption->search_phrase_cnt = (WFC_UINT8)i;
        p_string[foption->search_phrase_cnt] = WFC_CHAR_NUL;

        /* 使用入力文字数取得 */
        separate_cnt = 0;
        input_len = 0;
        for (j = 0; j < wfc->input_stroke_len; j++) {
            input_len++;
            if (wfc->input_stroke[j] == WFC_CHAR_APP) {
                separate_cnt++;
                if (separate_cnt >= foption->search_phrase_cnt) {
                    break;
                }
            }
        }

        /* キャッシュあふれの対策で、入力文字列を縮める */
        tmp_cnt = pcand->candidate_cnt;

        foption->search_pattern = WFC_SEARCH_FULL;
        /* 完全一致 */
        ret = wfc_conv_parsed_analyze(wfc, p_string, input_len,
                                      &wfc->active_dic_set_info->variant_option);
        if (ret < 0) {
            /* 異常 */
            return ret;
        }

        foption->search_pattern = WFC_SEARCH_FRONT;
        /* 前方一致 */
        ret = wfc_conv_parsed_analyze(wfc, p_string, input_len,
                                      &wfc->active_dic_set_info->variant_option);

        if (ret < 0) {
            /* 異常 */
            return ret;
        }

        /* 取得した候補をバッファに追加 */
        wfc_i_add_to_buffer(wfc, tmp_cnt, (pcand->candidate_cnt - tmp_cnt), foption->search_phrase_cnt);


        if ((head_conv_flg == 0) || (foption->search_phrase_cnt == 1)) {
            /* NJ_HEAD_CONV_ONが指定されていないときは縮小候補を取得しない */
            break;
        }

        if (i == foption->parse_pattern_cnt) {
            /* ループの初回のみ、前回までに取得済みの候補を取得 */
            ret = wfc_i_get_from_buffer(wfc, foption->search_phrase_cnt - 1);
            if (ret > 0) {
                i = ret;
            }
        }

        if (wfc->cand_info.candidate_cnt >= WFC_MAX_CANDIDATE) {
            break;
        }
    }

    /* 検索用文字列をリストア */
    wfc_sys_nj_strcpy(foption->search_string[foption->search_string_cnt],
                      foption->search_string[foption->search_string_cnt + 1]);

    return pcand->candidate_cnt;
}


/**
 * @brief 予測候補取得関数(完全一致優先/クイックモード)
 *
 * <b>処理内容</b>
 *  - 曖昧検索の有効・無効判定を行う。
 *  - 絞込検索の有効・無効判定を行う。
 *  - 予測候補を取得する。
 *
 * @param[in,out]   *wfc_class     WFC_CLASS領域のポインタ
 * @param[in]        stroke_min    取得候補最小読み文字列長
 * @param[in]        stroke_max    取得候補最大読み文字列長
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_comp_pred(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max) {
    WFC_CAND *pcand = &(wfc->cand_info);    /* 予測候補領域 */
    WFC_CHAR *pstroke = NULL;               /* フィルタ文字検索用 */
    WFC_PARSE_FILTER_OPTION *foption;       /* フィルタオプション情報 */
    NJ_ANALYZE_OPTION *ana_option;          /* 予測オプション */
    WFC_INT16 ret;                          /* 戻り値用 */
    WFC_UINT8 head_conv_flg = 0;            /* 縮小候補取得 */
    WFC_UINT8 pattern;                      /* 検索切り替え */
    WFC_UINT8 input_len = 0;                /* 使用入力文字数 */
    WFC_UINT8 i;                            /* ループ処理用変数 */

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 曖昧検索文字セットを取得 */
    if ((wfc->predict_info.flexible_search != WFC_FLEXIBLE_SEARCH_OFF) &&
        (wfc->active_dic_set_info->charset.charset_count != 0)) {
        wfc->active_dic_set_info->variant_option.charset = &(wfc->active_dic_set_info->charset);
    } else {
        wfc->active_dic_set_info->variant_option.charset = NULL;
    }

    /* 補正オプション設定 非対応 */
    wfc->active_dic_set_info->variant_option.correct_option = NULL;

    /* 絞込検索条件設定 */
    ana_option = &(wfc->predict_info.ainfo);
    ana_option->char_max = stroke_max;
    ana_option->char_min = stroke_min;

    /* 縮小候補取得設定の確認 */
    if ((ana_option->mode & NJ_HEAD_CONV_ON) != 0) {
        head_conv_flg = 1;
    }
    /* 検索制限の設定 */
    ana_option->mode = (NJ_NO_TANBUN | NJ_NO_RENBUN);
    if (wfc->relation != 0) {
        ana_option->mode |= (NJ_RELATION_ON | NJ_YOMINASI_ON);
    } else {
        ana_option->mode &= ~NJ_RELATION_ON;
        ana_option->mode &= ~NJ_YOMINASI_ON;
    }

    /* 最大候補数取得する */
    ana_option->forecast_limit = WFC_MAX_CANDIDATE;

    foption = wfc->parse_foption;

    /* 現状は呼び出し元で入力文字列長を確認済み */
    if (wfc->input_stroke_len == 0) {
        return 0; /*NCH*/
    }

    /* 初期化 */
    memset(foption->search_string, 0x00, sizeof(foption->search_string));
    foption->actual_input_len = 0;
    pstroke = &(foption->search_string[0][0]);

    for (i = 0; (i <= wfc->input_stroke_len) && (i < WFC_MAX_LEN); i++) {

        /* 区切り文字を探し、検索用文字列を生成する */
        if (wfc->input_stroke[i] == WFC_CHAR_APP) {
            if ((i == 0) || (wfc->input_stroke[i + 1] == WFC_CHAR_APP) || (wfc->input_stroke[i + 1] == WFC_CHAR_NUL)) {
                /* 不正入力のため、候補なし */
                return 0;
            }

        } else {
            if (wfc->input_stroke[i] != WFC_CHAR_NUL) {
                *pstroke = wfc->input_stroke[i];
                pstroke++;
                foption->actual_input_len++;

            } else {
                break;
            }
        }
    }
    *pstroke = WFC_CHAR_NUL;

    /* 完全一致 ⇒ 前方一致の順で候補を取得する */
    for (pattern = WFC_SEARCH_FULL; pattern <= WFC_SEARCH_FRONT; pattern++) {
        foption->search_pattern = pattern;

        /* 検索するための読み文字列の設定 */
        pstroke = &(foption->search_string[0][0]);

        /* 検索開始 */
        while (pcand->candidate_cnt < ana_option->forecast_limit) {
            /* Engine API実行 */
            /* =>candidate[]に候補を取得する */
            ret = njx_analyze(&(wfc->iwnn),
                              &(wfc->active_dic_set_info->variant_option),
                              (NJ_CHAR*)pstroke,
                              &(pcand->candidate[pcand->candidate_cnt]),
                              &(wfc->predict_info.ainfo));
            if (ret < 0) {
                /* 異常 */
                return ret;
            } else if (ret == 0) {
                /* 候補取得完了 */
                break;
            }

            /* 前方一致候補取得時であっても、縮小候補取得のために、
               連文節変換候補、完全一致候補を取得しなければならないが、不要な候補であるため、ここで捨てる */
            if (pattern == WFC_SEARCH_FRONT) {
                if ((NJ_GET_YLEN_FROM_STEM(&(pcand->candidate[pcand->candidate_cnt].word)) == foption->actual_input_len) ||
                    (NJ_GET_RESULT_FUNC(pcand->candidate[pcand->candidate_cnt].operation_id) == NJ_FUNC_CONVERT_MULTIPLE)) {
                    pstroke = NULL;
                    continue;
                }
            }

            if ((NJ_GET_RESULT_OP(pcand->candidate[pcand->candidate_cnt].operation_id) == NJ_OP_ANALYZE) &&
                (NJ_GET_RESULT_FUNC(pcand->candidate[pcand->candidate_cnt].operation_id) == NJ_FUNC_ZENKOUHO_HEAD)) {
                /* OP:予測変換、FUNC:先頭文節全候補 */
                input_len = NJ_GET_YLEN_FROM_STEM_EXT(&(pcand->candidate[pcand->candidate_cnt].word));
            } else {
                input_len = (NJ_UINT8)foption->actual_input_len;
            }
            NJ_SET_INPUT_LEN_TO_STEM(&(pcand->candidate[pcand->candidate_cnt].word), input_len);

            /* 候補数をインクリメント */
            pcand->candidate_cnt++;
            pstroke = NULL;
        }

        if (head_conv_flg == 1) {
            ana_option->mode &= ~NJ_NO_RENBUN;
            ana_option->mode |= NJ_HEAD_CONV2_ON;
            ana_option->in_divide_pos = (NJ_UINT8)foption->actual_input_len;
        }
    }

    return pcand->candidate_cnt;
}

/**
 * @brief 予測候補取得関数(分割辞書使用 ハングルモード)
 *
 * <b>処理内容</b>
 *  - 分割辞書使用時の韓国語の予測候補を取得する。
 *
 * @param[in,out]   *wfc           WFC_CLASS領域のポインタ
 * @param[in]        stroke_min    取得候補最小読み文字列長
 * @param[in]        stroke_max    取得候補最大読み文字列長
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_hangul_pred(WFC_CLASS *wfc, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max) {
    WFC_CAND *pcand = &(wfc->cand_info);    /* 予測候補領域 */
    WFC_PARSE_INFO *pinfo;                  /* 分割情報 */
    WFC_PARSE_FILTER_OPTION *foption;       /* フィルタオプション情報 */
    NJ_ANALYZE_OPTION *ana_option;          /* 予測オプション */
    WFC_INT16 ret;                          /* 戻り値用 */
    WFC_UINT16 tmp_cnt = 0;                 /* 候補数保存用 */
    WFC_UINT8 i, j;                         /* ループ処理用変数 */

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 補正オプション設定 非対応 */
    wfc->active_dic_set_info->variant_option.correct_option = NULL;

    ana_option = &(wfc->predict_info.ainfo);

    /* 解析制限設定 */
    ana_option->mode = (NJ_NO_TANBUN | NJ_NO_RENBUN);
    if (wfc->relation != 0) {
        ana_option->mode |= (NJ_RELATION_ON | NJ_YOMINASI_ON);
    } else {
        ana_option->mode &= ~NJ_RELATION_ON;
        ana_option->mode &= ~NJ_YOMINASI_ON;
    }
    /* 最大候補数取得する */
    ana_option->forecast_limit = WFC_MAX_CANDIDATE;

    foption = wfc->parse_foption;
    foption->actual_input_len = (WFC_INT8)(wfc->input_stroke_len);

    /*
     * [1] 入力に対する完全一致検索(付加情報なしユーザ辞書も含む)(あいまいOFF)
     */
    if (((NJ_UINT8)wfc->input_stroke_len >= stroke_min) && ((NJ_UINT8)wfc->input_stroke_len <= stroke_max)) {
        foption->search_pattern = WFC_PARSE_PATTERN_NONE;

        /* あいまい検索OFF */
        wfc->active_dic_set_info->variant_option.charset = NULL;
        /* 絞込検索条件設定 */
        ana_option->char_max = (NJ_UINT8)wfc->input_stroke_len;
        ana_option->char_min = (NJ_UINT8)wfc->input_stroke_len;

        /* 検索 */
        ret = wfc_conv_parsed_analyze(wfc, wfc->input_stroke, (WFC_UINT8)wfc->input_stroke_len,
                                      &(wfc->active_dic_set_info->variant_option));
        if (ret < 0) {
            return ret;
        }
        tmp_cnt = pcand->candidate_cnt;

        if (tmp_cnt == 0) {
            /* 解析制限設定 */
            ana_option->mode &= ~NJ_NO_RENBUN;

            /* 検索 */
            ret = wfc_conv_parsed_analyze(wfc, wfc->input_stroke, (WFC_UINT8)wfc->input_stroke_len,
                                          &(wfc->active_dic_set_info->variant_option));
            /* 連文節変換を無効にする */
            ana_option->mode |= NJ_NO_RENBUN;
            if (ret < 0) {
                return ret;
            }
            tmp_cnt = pcand->candidate_cnt;
        }
    }

    /*
     * [2] 入力に対する候補取得(付加情報なしユーザ辞書も含む)(あいまいON)
     */
    foption->search_pattern = WFC_PARSE_PATTERN_NONE;

    /* 解析制限設定 */
    ana_option->mode |= NJ_NO_ZEN;

    /* あいまい文字セット設定 */
    if ((wfc->predict_info.flexible_search != WFC_FLEXIBLE_SEARCH_OFF) &&
        (wfc->active_dic_set_info->search_charset.charset_count != 0)) {
        wfc->active_dic_set_info->variant_option.charset = &(wfc->active_dic_set_info->search_charset);

        /* 曖昧検索キーワードを初期化 */
        wfc->iwnn.dic_set.keyword[0] = WFC_CHAR_NUL;
        wfc->iwnn.dic_set.keyword[1] = WFC_CHAR_NUL;
    } else {
        wfc->active_dic_set_info->variant_option.charset = NULL;
    }
    /* 絞込検索条件設定 */
    ana_option->char_max = stroke_max;
    ana_option->char_min = stroke_min;

    /* 検索 */
    ret = wfc_conv_parsed_analyze(wfc, wfc->input_stroke, (WFC_UINT8)wfc->input_stroke_len,
                                  &(wfc->active_dic_set_info->variant_option));
    if (ret < 0) {
        return ret;
    }
    tmp_cnt = pcand->candidate_cnt;

    if ((wfc->active_dic_set_info->dic_set_option.initial_flg == WFC_INITIAL_OFF) ||
        (wfc->input_stroke_len == 1) ||
        (pcand->candidate_cnt >= ana_option->forecast_limit)){
        /* イニシャル入力の予測は行わない */
        return pcand->candidate_cnt;
    }

    /*
     * [3] イニシャル入力に対する候補取得
     */
    /* あいまい検索OFF */
    wfc->active_dic_set_info->variant_option.charset = NULL;
    /* 曖昧検索キーワードを初期化 */
    wfc->iwnn.dic_set.keyword[0] = WFC_CHAR_NUL;
    wfc->iwnn.dic_set.keyword[1] = WFC_CHAR_NUL;

    /* 検索用文字列使用数を初期化 */
    foption->search_string_cnt = 0;

    /* 分割パターンごとに検索 */
    for (i = 0; i < foption->parse_pattern_cnt; i++) {
        foption->next_search_pattern = foption->parse_pattern_cnt;

        for (j = (i + 1); j < foption->parse_pattern_cnt; j++) {
            if (foption->parse_info[i].phrase_pos[0] != foption->parse_info[j].phrase_pos[0]) {
                /* 先頭音節が異なる分割パターンの始まりを保存する */
                foption->next_search_pattern = j;
                break;
            }
        }

        /* 検索中分割パターンの設定 */
        foption->search_pattern = i;
        foption->search_phrase_cnt = 1;
        foption->search_phrase_start = 0;
        pinfo = &(foption->parse_info[foption->search_pattern]);

        if (pinfo->phrase_cnt != 1) {
            /* 入力文字列と先頭音節が異なる場合、先頭音節を検索用文字列に設定 */
            wfc_sys_nj_strcpy(foption->search_string[foption->search_string_cnt], pinfo->syllable_info[0].syllable_list[0]);

            /* 検索 */
            ret = wfc_conv_parsed_analyze(wfc, foption->search_string[foption->search_string_cnt], (WFC_UINT8)wfc->input_stroke_len,
                                          &(wfc->active_dic_set_info->variant_option));
            if (ret < 0) {
                return ret;
            } else if (ret > 0) {
                foption->search_string_cnt++;

                if (pcand->candidate_cnt >= ana_option->forecast_limit) {
                    break;
                }

                if (foption->search_string_cnt >= WFC_MAX_STRING_PATTERN) {
                    break; /*NCH*/
                }
            }
        }

        /* 次の分割パターンまで飛ばす */
        i = (foption->next_search_pattern - 1);
    }

    /* 候補を頻度順にソートする */
    if ((pcand->candidate_cnt - tmp_cnt) > 1) {
        wfc_i_sort_cand_order_frequency(wfc, (WFC_INT16)tmp_cnt, (WFC_UINT16)(pcand->candidate_cnt - 1));
    }

    return pcand->candidate_cnt;
}

/**
 * @brief 分割後連文節変換候補取得関数
 *
 * <b>処理内容</b>
 *  - 検索用文字列を使用して候補の検索を行う。
 *
 * @param[in,out]    *wfc_class         WFC_CLASS領域のポインタ
 * @param[in]        *variant_option    読み変形オプション領域のポインタ
 *
 * @retval    =1    候補あり
 * @retval    =0    候補なし
 * @retval    <0    エラー
 */
static WFC_INT16 wfc_i_parsed_conv(WFC_CLASS *wfc, NJ_YOMI_VARIANT_OPTION *variant_option) {
    WFC_PARSE_FILTER_OPTION *foption;
    WFC_PARSE_INFO *pinfo;
    WFC_CHAR  *pstring;
    NJ_RESULT result;
    WFC_INT16 i;
    WFC_INT16 ret = 0;

    foption = wfc->parse_foption;
    pinfo = &(foption->parse_info[foption->search_pattern]);

    wfc_sys_nj_strcpy(foption->search_string[foption->search_string_cnt + 1],
                      foption->search_string[foption->search_string_cnt]);

    while (foption->search_phrase_start < pinfo->phrase_cnt) {
        for (i = 0; i < (pinfo->phrase_cnt - foption->search_phrase_start); i++) {
            foption->search_phrase_cnt = pinfo->phrase_cnt - foption->search_phrase_start - i;

            /* 検索用文字列生成 */
            wfc_sys_nj_strcpy(foption->search_string[foption->search_string_cnt],
                              foption->search_string[foption->search_string_cnt + 1]);
            pstring = &(foption->search_string[foption->search_string_cnt][foption->search_phrase_start]);
            pstring[foption->search_phrase_cnt] = WFC_CHAR_NUL;

            /* 文節候補取得 */
            ret = njx_analyze(&(wfc->iwnn),
                              variant_option,
                              pstring,
                              &result,
                              &(wfc->predict_info.ainfo));
            if (ret < 0) {
                /* 異常 */
                return ret;
            } else if (ret == 0) {
                /* 候補なし */
                continue;
            }

            /* 候補が見つかったため、保存して次文節へ */
            wfc->cand_info.segment[wfc->cand_info.segment_cnt] = result;
            wfc->cand_info.segment_cnt++;
            foption->search_phrase_start += foption->search_phrase_cnt;
        }

        if (i == (pinfo->phrase_cnt - foption->search_phrase_start)) {
            /* 候補なし */
            wfc->cand_info.segment_cnt = 0;
            return 0;
        }
    }

    /* 分割パターンを保存する */
    wfc->cand_info.parse_pattern[wfc->cand_info.candidate_cnt] = wfc->parse_foption->search_pattern;

    /* 検索用文字列をリストア */
    wfc_sys_nj_strcpy(foption->search_string[foption->search_string_cnt], foption->search_string[foption->search_string_cnt + 1]);
    foption->search_string_cnt++;

    return wfc->cand_info.segment_cnt;
}


/**
 * @brief 検索済み文字列削除関数
 *
 * <b>処理内容</b>
 *  - 検索済みの文字列をフィルタオプションから削除する。
 *
 * @param[in,out]    *foption    フィルタオプション領域のポインタ
 *
 */
static WFC_VOID wfc_i_delete_searched_element(WFC_PARSE_FILTER_OPTION *foption) {
    WFC_PARSE_INFO *pinfo_base, *pinfo_tmp;
    WFC_INT16 i, j, k;
    WFC_UINT8 delete_pos;

    pinfo_base = &(foption->parse_info[foption->search_pattern]);
    delete_pos = foption->search_phrase_cnt - 1;

    /* 検索済みの1音節(末尾)をフィルタオプションから削除する */
    for (i = 0; i < pinfo_base->syllable_info[delete_pos].syllable_list_cnt; i++) {
        for (j = 0; j < foption->parse_pattern_cnt; j++) {
            pinfo_tmp = &(foption->parse_info[j]);

            if (pinfo_tmp->phrase_cnt <= delete_pos) {
                continue;
            }

            for (k = 0; k < pinfo_tmp->syllable_info[delete_pos].syllable_list_cnt; k++) {
                if (wfc_sys_nj_strcmp(pinfo_base->syllable_info[delete_pos].syllable_list[i],
                              pinfo_tmp->syllable_info[delete_pos].syllable_list[k]) == 0) {
                    /* 見つかったら空文字にする */
                    pinfo_tmp->syllable_info[delete_pos].syllable_list[k][0] = WFC_CHAR_NUL;
                }
            }
        }
    }
    return;
}

/**
 * 取得候補を頻度順にソートする
 *
 * @param[in,out]  *wfc_class     WFC_CLASS領域のポインタ
 * @param[in]      left           ソート対象左端
 * @param[in]      right          ソート対象右端
 *
 */
static WFC_VOID wfc_i_sort_cand_order_frequency(WFC_CLASS *wfc, WFC_INT16 left, WFC_INT16 right) {
    NJ_RESULT tmp_result;
    NJ_HINDO  check_hindo;
    NJ_INT16  lstack[WFC_SORT_STACK_SIZE];
    NJ_INT16  rstack[WFC_SORT_STACK_SIZE];
    NJ_INT16  l, r, tmp_val;
    NJ_UINT8  tmp_pattern;
    NJ_INT8   stack_ptr = 0;

    lstack[stack_ptr] = left;
    rstack[stack_ptr] = right;
    stack_ptr++;

    while (stack_ptr-- > 0) {
        l = left  = lstack[stack_ptr];
        r = right = rstack[stack_ptr];

        check_hindo = wfc->cand_info.candidate[(l + r) / 2].word.stem.hindo;

        while (l <= r) {
            while (wfc->cand_info.candidate[l].word.stem.hindo > check_hindo) {
                l++;
            }

            while (wfc->cand_info.candidate[r].word.stem.hindo < check_hindo) {
                r--;
            }

            if (l > r) {
                break;
            }

            if (wfc->cand_info.candidate[l].word.stem.hindo != wfc->cand_info.candidate[r].word.stem.hindo) {
                tmp_result                  = wfc->cand_info.candidate[l];
                wfc->cand_info.candidate[l] = wfc->cand_info.candidate[r];
                wfc->cand_info.candidate[r] = tmp_result;
                tmp_pattern                     = wfc->cand_info.parse_pattern[l];
                wfc->cand_info.parse_pattern[l] = wfc->cand_info.parse_pattern[r];
                wfc->cand_info.parse_pattern[r] = tmp_pattern;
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
 * @brief 取得済み候補取得関数
 *
 * <b>処理内容</b>
 *  - 結果保存バッファから候補を取得する
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 * @param[in]        len     指定文字数(0を指定すると、バッファ内の候補を全て取得)
 *
 * @retval    =0    候補取得なし
 * @retval    >0    取得完了した最小の表記文字数
 *                  (lenに0を指定の場合、常に1を返却)
 *
 */
static WFC_INT16 wfc_i_get_from_buffer(WFC_CLASS *wfc, WFC_UINT8 len) {
    WFC_CAND *pcand = &(wfc->cand_info);
    WFC_SEPARATE_INFO *sep_info = &(wfc->parse_foption->separate_info);
    WFC_INT16 max_cand_len = 0;
    WFC_INT16 i;
    WFC_UINT16 start_pos, end_pos;

    if ((sep_info->cand_pos[0] == 0) || (pcand->candidate_cnt >= WFC_MAX_CANDIDATE)) {
        /* バッファに候補がない または 取得済の候補がWFC_MAX_CANDIDATE以上*/
        return 0;
    }

    /* コピー開始位置と終了位置を取得 */
    if ((len == 0) || (len >= WFC_MAX_PARSE_LEN)) {
        start_pos = 0;
    } else {
        start_pos = sep_info->cand_pos[len];
    }
    end_pos = sep_info->cand_pos[0];

    if (end_pos <= start_pos) {
        /* 指定文字数以下の候補なし */
        return 0;
    }

    /* 全て取得する場合または、バッファの候補で最大候補取得数に達する場合、最大までコピー */
    if ((len == 0) || ((end_pos - start_pos + pcand->candidate_cnt) >= WFC_MAX_CANDIDATE)) {
        for (i = start_pos; i < end_pos; i++) {
            pcand->candidate[pcand->candidate_cnt] = sep_info->cand[i];
            pcand->candidate_cnt++;

            if (pcand->candidate_cnt >= WFC_MAX_CANDIDATE) {
                break;
            }
        }
        return 1;
    }

    /* バッファ末尾の候補の表記文字数を取得 */
    for (i = 1; i < WFC_MAX_PARSE_LEN; i++) {
        if (end_pos != sep_info->cand_pos[i]) {
            max_cand_len = i;
            break;
        }
    }
    if (i == WFC_MAX_PARSE_LEN) {
        /* 候補なし */
        return 0;
    }

    /* バッファ末尾の候補の表記文字数より大きい候補を取得 */
    end_pos = sep_info->cand_pos[(WFC_UINT16)max_cand_len];
    for (i = start_pos; i < end_pos; i++) {
        pcand->candidate[pcand->candidate_cnt] = sep_info->cand[i];
        pcand->candidate_cnt++;
    }

    return max_cand_len + 1;
}

/**
 * @brief 取得済み候補 使用入力文字数更新関数
 *
 * <b>処理内容</b>
 *  - 結果保存バッファの使用入力文字数を更新する
 *
 * @param[in,out]    *wfc        WFC_CLASS領域のポインタ
 * @param[in]        phrase_len  更新対象バッファの表記文字数
 * @param[in]        input_len   使用入力文字数
 *
 * @retval    0    更新なし
 * @retval    1    更新あり
 *
 */
static WFC_INT16 wfc_i_update_input_len_in_buffer(WFC_CLASS *wfc, WFC_UINT8 phrase_len, WFC_UINT8 input_len) {
    WFC_SEPARATE_INFO *sep_info = &(wfc->parse_foption->separate_info);
    WFC_UINT16 start_pos = 0;
    WFC_UINT16 end_pos;
    WFC_UINT16 i;

    if (sep_info->cand_pos[0] == 0) {
        /* バッファに候補がない */
        return 0; /* NCH */
    }
    if ((phrase_len == 0) || (phrase_len > WFC_MAX_PARSE_LEN)) {
        /* 不正 */
        return 0; /* NCH */
    }

    /* 更新開始位置と終了位置を取得 */
    if (phrase_len != WFC_MAX_PARSE_LEN) {
        start_pos = sep_info->cand_pos[phrase_len];
    }
    end_pos = sep_info->cand_pos[phrase_len - 1];

    for (i = start_pos; i < end_pos; i++) {
        NJ_SET_INPUT_LEN_TO_STEM(&(sep_info->cand[i].word), input_len);
    }

    return 1;
}

/**
 * @brief 取得済み候補追加関数
 *
 * <b>処理内容</b>
 *  - 結果保存バッファに候補を追加する
 *
 * @param[in,out]    *wfc        WFC_CLASS領域のポインタ
 * @param[in]        cand_start  追加候補先頭位置
 * @param[in]        cand_cnt    追加候補数
 * @param[in]        phrase_len  追加候補表記文字数
 *
 * @retval    0    正常終了
 *
 */
static WFC_INT16 wfc_i_add_to_buffer(WFC_CLASS *wfc, WFC_UINT16 cand_start, WFC_UINT16 cand_cnt, WFC_UINT8 phrase_len) {
    WFC_CAND *pcand = &(wfc->cand_info);
    WFC_SEPARATE_INFO *sep_info = &(wfc->parse_foption->separate_info);
    WFC_INT16 i;
    WFC_UINT16 copy_start;
    WFC_UINT16 search_phrase_index = (phrase_len - 1);
    WFC_UINT16 max_cand_pos;
    WFC_UINT16 move_cnt;
    WFC_UINT16 move_cand_pos_cnt;
    WFC_UINT16 target_pos_num, next_pos_num;
    WFC_UINT8  move_flg = 0;    /* 0:下へずらす、1:上へずらす */

    target_pos_num = sep_info->cand_pos[search_phrase_index];
    if (phrase_len != WFC_MAX_PARSE_LEN) {
        next_pos_num = sep_info->cand_pos[search_phrase_index + 1];
    } else {
        /* 最大文節数追加時 */
        next_pos_num = 0;
    }

    if (sep_info->cand_pos[0] == 0) {
        /* バッファに何も格納されていない場合 */
        /* 新規追加 */
        move_cnt = 0;
        move_cand_pos_cnt = cand_cnt;
    } else {
        /* バッファに取得済み候補がある場合 */
        if ((target_pos_num != 0) && (target_pos_num == next_pos_num)) {
            /* 縮小候補追加 */
            move_cnt = 0;
            move_cand_pos_cnt = cand_cnt;
        } else {
            if (cand_cnt < (target_pos_num - next_pos_num)) {
                /* 表記文字数が減少した場合 または 取得候補数がバッファ内の同表記文字数候補の候補数より少ない場合 */
                /* バッファを上へずらす */
                move_cnt = (target_pos_num - cand_cnt);
                move_flg = 1;
            } else if (cand_cnt > (target_pos_num - next_pos_num)) {
                /* 表記文字数が増加した場合 または 取得候補数がバッファ内の同表記文字数候補の候補数より多い場合 */
                /* バッファを下へずらす */
                move_cnt = (cand_cnt - (target_pos_num - next_pos_num));
            } else {
                /* 取得候補数がバッファ内の同表記文字数候補の候補数と同じ場合 */
                move_cnt = 0;
            }

            /* 保管カウント追加数を設定 */
            move_cand_pos_cnt = move_cnt;
        }
    }
    copy_start = next_pos_num;

    if ((move_cnt == 0) && (cand_cnt == 0)) {
        return 0;
    }
    if (move_cnt > NJ_MAX_CANDIDATE) {
        return 0; /* NCH */
    }

    if (move_cnt != 0) {
        /* バッファの末尾位置を取得 */
        max_cand_pos = sep_info->cand_pos[0];

        if (move_flg == 0) {
            /* バッファを下へずらす */
            if ((max_cand_pos + move_cnt) > WFC_MAX_SEPARATE_CAND_LIST) {
                /* 候補数がバッファ領域を超える */
                i = (max_cand_pos - 1) - ((max_cand_pos + move_cnt) - WFC_MAX_SEPARATE_CAND_LIST);
            } else {
                i = (max_cand_pos - 1);
            }
            if ((i + move_cnt) >= WFC_MAX_SEPARATE_CAND_LIST) {
                return 0; /*NCH*/
            }
            while (i >= 0) {
                sep_info->cand[i + move_cnt] = sep_info->cand[i];
                i--;
            }
        } else {
            /* バッファを上へずらす */
            for (i = target_pos_num; i < max_cand_pos; i++) {
                sep_info->cand[i - move_cnt] = sep_info->cand[i];
            }
        }
    }

    /* バッファにコピー */
    for (i = 0; i < cand_cnt; i++) {
        sep_info->cand[copy_start + i] = pcand->candidate[cand_start + i];
    }

    /* 保管カウントを更新 */
    for (i = 0; i <= search_phrase_index; i++) {
        if (move_flg == 0) {
            sep_info->cand_pos[i] += move_cand_pos_cnt;
            if (sep_info->cand_pos[i] > WFC_MAX_SEPARATE_CAND_LIST) {
                /* 格納した候補数がバッファ領域を超える */
                sep_info->cand_pos[i] = WFC_MAX_SEPARATE_CAND_LIST;
            }
        } else {
            if (sep_info->cand_pos[i] >= move_cand_pos_cnt) {
                sep_info->cand_pos[i] -= move_cand_pos_cnt;
            } else {
                /* 通ることはない */
            }
        }
    }

    return 0;
}

/**
 * @brief 重複表記のチェック関数
 *
 * <b>処理内容</b>
 *  - 指定した処理結果を同表記バッファを用いて、同じ表記のものがあるかをチェックする
 *
 * @param[in]  buf     同表記削除用バッファ領域
 * @param[in]  string  チェックする表記文字列
 *
 * @retval 1 重複候補あり
 * @retval 0 重複候補なし
 */
static WFC_INT16 wfc_i_is_homonym(WFC_WORK_BUF *buf, WFC_CHAR *string) {
    WFC_CHAR *p;
    WFC_INT16 i;

    p = buf->work;
    /* バッファ内から同表記文字列を検索する */
    for (i = 0; i < buf->current; i++) {
        /*
         * 1文字目を比較することで、不一致項目を高速に省く
         */
        if (*p == *string) {
            if (wfc_sys_nj_strcmp(p, string) == 0) {
                /* 一致した */
                return 1;
            }
        }
        p += WFC_MAX_RESULT_LEN + WFC_TERM_LEN;
    }

    return 0;
}

