/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2025 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_string.c
 *
 *  @brief  Wnn Framework Core 文字列取得系処理
 *
 */
/***********************************************************/

#include "wfc_lib.h"
#include "wfc_common.h"


/****************************************************************************/
/*                              DEFINE定義                                  */
/****************************************************************************/
#define GET_STROKE  njx_get_stroke

/****************************************************************************/
/*                              構造体定義                                  */
/****************************************************************************/


/****************************************************************************/
/*                          プロトタイプ宣言(内部関数宣言群)                */
/****************************************************************************/
/** 全候補取得関数(分割済み) */
static WFC_INT16 wfc_i_get_parsed_zenkouho(WFC_CLASS *wfc);

/****************************************************************************/
/*                            公開関数                                      */
/****************************************************************************/
/**
 * @brief 表記文字列 取得API
 *
 * <b>処理内容</b>
 *  - インデックス番号と候補取得タイプの候補数の超過判定を行う。
 *  - 候補取得タイプが候補リストの場合、候補リスト情報から候補文字列を取得する。
 *  - 候補取得タイプが文節の場合、文節情報から候補文字列を取得する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        seg_pos       文節位置(0-origin)
 * @param[in]        index         インデックス番号(0-origin)
 * @param[out]       *buf          出力バッファ
 * @param[in]        size          バッファサイズ
 *
 * @retval    >0    取得文字列のバイト数
 * @retval    =0    候補なし
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_string(WFC_UINT8 *wfc_class, WFC_UINT16 seg_pos,
                                    WFC_UINT16 index, WFC_UINT8 *buf, WFC_UINT16 size) {
    WFC_CLASS  *wfc;                                       /* WFC_CLASS領域        */
    WFC_CAND   *pcand;                                     /* 予測候補領域         */
    WFC_CONV   *pconv;                                     /* 変換候補領域         */
    NJ_RESULT  *p_rlt;                                     /* 処理結果             */
    WFC_UINT16 s_cnt;                                      /* 検索回数             */
    WFC_UINT16 t_cnt;                                      /* 取得候補数(前候補用) */
    WFC_INT16  r_cnt;                                      /* 取得候補数           */
    WFC_CHAR   tmp[NJ_MAX_RESULT_LEN+NJ_TERM_SIZE];        /* 一時文字列取得用     */
    WFC_CHAR   tmp_buf[NJ_MAX_RESULT_LEN+NJ_TERM_SIZE];    /* 一時文字列取得用     */
    WFC_INT16  tmp_buf_len = 0;                            /* 一時文字列数         */
    WFC_INT16  ret = 1;                                    /* Engine API 戻り値    */
    WFC_UINT16 rlt_index;                                  /* 処理結果のindex      */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (buf == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_BUF);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 変換モード確認 */
    if (wfc->mode == WFC_MODE_MORPHO) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    if (wfc->cand_flg == 0) {
        /* 候補が無い場合は候補なしを返す */
        return 0;
    }

    pcand = &(wfc->cand_info);
    pconv = &(wfc->conv_info);

    wfc_sys_memset(tmp_buf, 0x00, sizeof(tmp_buf));

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 変換モード毎に処理を行う */
    switch (wfc->mode) {
    case WFC_MODE_PREDICTION :
        /* 予測変換モード */

        if (seg_pos != 0) {
            /* 予測モードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* 取得候補以上のインデックスが指定された場合 */
            *buf++ = 0x00;
            *buf   = 0x00;

            /* 候補なしとして扱う */
            return 0;
        }

        rlt_index = WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            if ((index == 0) && (pcand->segment_cnt > 0)) {
                /* 連文節変換候補がある場合、全文節の結果を連結する */
                for (r_cnt = 0; r_cnt < pcand->segment_cnt; r_cnt++) {
                    ret = njx_get_candidate(&wfc->iwnn, &pcand->segment[r_cnt], (NJ_CHAR*)&tmp_buf[tmp_buf_len],
                                            (NJ_UINT16)(sizeof(tmp_buf) - (sizeof(WFC_CHAR) * tmp_buf_len)));
                    if (ret < 0) {
                        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
                    }
                    tmp_buf_len += ret;
                }
            } else {
                /* Engine API 候補文字列取得API */
                /* 処理結果構造体から、候補の文字列を取り出す */
                ret = njx_get_candidate(&wfc->iwnn, &pcand->candidate[index], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
                }
            }
        } else {
            /* 候補表示順変更時、インデックス情報にあわせて処理結果を取得 */
            if (WFC_IS_LEARN_INDEX(pcand->cand_order_index[index])) {
                p_rlt = &(pcand->learn_candidate[rlt_index]);
            } else {
                p_rlt = &(pcand->candidate[rlt_index]);
            }

            ret = njx_get_candidate(&wfc->iwnn, p_rlt, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
            }
        }

        break;

    case WFC_MODE_CONVERSION :
        /* 連文節変換モード */

        /* 先頭候補指定 */
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (seg_pos < (pcand->segment_cnt - pconv->fix_seg_cnt)) {
                /* Engine API 候補文字列取得API */
                /* 処理結果構造体から、候補の文字列を取り出す */
                ret = njx_get_candidate(&wfc->iwnn, &pcand->segment[seg_pos + pconv->fix_seg_cnt], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
                }

                /* 候補取得数を計上 */
                if (pcand->candidate_cnt == 0) {
                    pcand->candidate_cnt++;
                }

            } else {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf   = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

        } else {
            if (seg_pos != 0) {
                /* 現在は未確定の第一文節のみ取得できるようにする */
                *buf++ = 0x00;
                *buf   = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (index >= pcand->candidate_cnt) {
                if ((wfc->active_dic_set_info->parse_dic_flg == 1) &&
                    (wfc->active_dic_set_info->search_charset.charset_count > 0)) {
                    r_cnt = wfc_i_get_parsed_zenkouho(wfc);
                    if (r_cnt < 0) {
                        /* 異常時は、設定済みのエラーコードを返す */
                        return r_cnt;
                    } else if (r_cnt == 0) {
                        /* 候補なし */
                        *buf++ = 0x00;
                        *buf   = 0x00;
                        return 0;
                    }
                } else {
                    /* まだ取得していない候補の場合取得する */
                    s_cnt = (index + 1) - pcand->candidate_cnt;

                    /* 内部関数 全候補取得関数 */
                    r_cnt = wfc_str_get_zenkouho(wfc, s_cnt, &t_cnt);

                    if (r_cnt < 0) {
                        /* 異常時は、設定済みのエラーコードを返す */
                        return r_cnt;
                    }

                    if (s_cnt != r_cnt) {
                        /* 検索回数と取得した候補数が異なる場合 */
                        *buf++ = 0x00;
                        *buf   = 0x00;

                        /* 候補なしとして扱う */
                        return 0;
                    }
                }
            }

            /* Engine API 候補文字列取得API */
            /* 処理結果構造体から、候補の文字列を取り出す */
            ret = njx_get_candidate(&wfc->iwnn, &pcand->candidate[index], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
            }
        }

        break;

    case WFC_MODE_EISUKANA :
        /* 英数カナ変換モード */

        if (seg_pos != 0) {
            /* 英数カナモードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* 取得候補以上のインデックスが指定された場合 */
            *buf++ = 0x00;
            *buf   = 0x00;

            /* 候補なしとして扱う */
            return 0;
        }

        /* Engine API 候補文字列取得API */
        /* 処理結果構造体から、候補の文字列を取り出す */
        ret = njx_get_candidate(&wfc->iwnn, &pcand->candidate[index], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
        }

        break;

    case WFC_MODE_MIX_PREDICTION :
        /* 予測変換モード<交ぜ書きモード> */

        if (seg_pos != 0) {
            /* 予測モードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* まだ取得していない候補の場合取得する */

            /*
             * 指定位置から取得済み候補数の差を回数として
             * 予測候補取得処理を行う
             */
            s_cnt = (index + 1) - pcand->candidate_cnt;

            /* 内部関数 予測候補取得関数<交ぜ書きモード> */
            r_cnt = wfc_com_get_prediction_mix(wfc, s_cnt);

            if (r_cnt < 0) {
                /* 異常時は、設定済みのエラーコードを返す */
                return r_cnt;
            }

            if (s_cnt != r_cnt) {
                /* 検索回数と取得した候補数が異なる場合 */
                *buf++ = 0x00;
                *buf   = 0x00;

                /* 候補なしとして扱う */
                return 0;
            }
        }

        /* Engine API 候補文字列取得API */
        /* 処理結果構造体から、候補の文字列を取り出す */
        for (r_cnt = 0; r_cnt < wfc->mix_area->seg_cnt[index]; r_cnt++) {
            wfc_sys_memset(tmp, 0x00, sizeof(tmp));
            ret = njx_get_candidate(&wfc->iwnn, &pcand->candidate[wfc->mix_area->cand_index[index] + r_cnt], (NJ_CHAR*)tmp, sizeof(tmp));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
            }
            wfc_sys_nj_strcat(tmp_buf, tmp);
        }

        break;

    case WFC_MODE_EXT_CONVERSION:
        /* 連文節変換拡張モード */

        /* 先頭候補指定 */
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (seg_pos < (pcand->segment_cnt - pconv->fix_seg_cnt)) {
                /* Engine API 候補文字列取得API */
                /* 処理結果構造体から、候補の文字列を取り出す */
                ret = njx_get_candidate(&wfc->iwnn, &pcand->segment[seg_pos + pconv->fix_seg_cnt], (NJ_CHAR *)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND); /*NCH*/
                }

                /* 候補取得数を計上 */
                if (pcand->candidate_cnt == 0) {
                    pcand->candidate_cnt++; /*NCH*/
                }

            } else {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

        } else {
            if (seg_pos >= pcand->segment_cnt) {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (pcand->seg_pos != seg_pos) {
                /* まだ取得していない候補の場合取得する */
                /* 別文節の全候補取得のため初期化 */
                pcand->seg_pos = (WFC_UINT8)seg_pos;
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
                    return r_cnt; /*NCH*/
                }

                if (s_cnt != r_cnt) {
                    /* 検索回数と取得した候補数が異なる場合 */
                    *buf++ = 0x00;
                    *buf = 0x00;

                    /* 候補なしとして扱う */
                    return 0;
                }
            }
            /* Engine API 候補文字列取得API */
            /* 処理結果構造体から、候補の文字列を取り出す */
            ret = njx_get_candidate(&wfc->iwnn, &pcand->candidate[index], (NJ_CHAR *)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND); /*NCH*/
            }
        }

        break;

    default:
        *buf++ = 0x00;
        *buf   = 0x00;

        /* 候補なしとして扱う */
        return 0;
    }

    /* 取得した候補文字列を指定文字コードへ変更して返す */
    ret = wfc_com_convert_external(wfc, tmp_buf, buf, size, WFC_CAPITALIZE_ON);

    return ret;
}


/**
 * @brief 読み文字列 取得API
 *
 * <b>処理内容</b>
 *  - インデックス番号と候補取得タイプの候補数の超過判定を行う。
 *  - 候補取得タイプが候補リストの場合、候補リスト情報から読みを取得する。
 *  - 候補取得タイプが文節の場合、文節情報から読みを取得する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        seg_pos       文節位置(0-origin)
 * @param[in]        index         インデックス番号(0-origin)
 * @param[out]       *buf          出力バッファ
 * @param[in]        size          バッファサイズ
 *
 * @retval    >=0    取得文字列のバイト数
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_stroke(WFC_UINT8  *wfc_class, WFC_UINT16 seg_pos,
                                    WFC_UINT16 index, WFC_UINT8 *buf, WFC_UINT16 size) {
    WFC_CLASS  *wfc;                                   /* WFC_CLASS領域        */
    WFC_CAND   *pcand;                                 /* 予測候補領域         */
    WFC_CONV   *pconv;                                 /* 変換候補領域         */
    NJ_RESULT  *p_rlt;                                 /* 処理結果             */
    WFC_UINT16 s_cnt;                                  /* 検索回数             */
    WFC_UINT16 t_cnt;                                  /* 取得候補数(前候補用) */
    WFC_INT16  r_cnt;                                  /* 取得候補数           */
    WFC_CHAR   tmp[NJ_MAX_RESULT_LEN+NJ_TERM_SIZE];    /* 一時文字列取得用     */
    WFC_CHAR   tmp_buf[NJ_MAX_LEN+NJ_TERM_SIZE];       /* 一時文字列取得用     */
    WFC_INT16  tmp_buf_len = 0;                        /* 一時文字列数         */
    WFC_INT16  ret = 1;                                /* Engine API 戻り値    */
    WFC_UINT16 rlt_index;                              /* 処理結果のindex      */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (buf == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_BUF);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 変換モード確認 */
    if (wfc->mode == WFC_MODE_MORPHO) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    if (wfc->cand_flg == 0) {
        /* 候補が無い場合 */
        return 0;
    }

    pcand = &(wfc->cand_info);
    pconv = &(wfc->conv_info);

    wfc_sys_memset(tmp_buf, 0x00, sizeof(tmp_buf));

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 変換モード毎に処理を行う */
    switch (wfc->mode) {
    case WFC_MODE_PREDICTION :
        /* 予測変換モード */

        if (seg_pos != 0) {
            /* 予測モードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* 取得候補以上のインデックスが指定された場合 */
            *buf++ = 0x00;
            *buf   = 0x00;

            /* 候補なしとして扱う */
            return 0;
        }

        rlt_index = WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            if ((index == 0) && (pcand->segment_cnt > 0)) {
                /* 連文節変換候補がある場合、全文節の結果を連結する */
                for (r_cnt = 0; r_cnt < pcand->segment_cnt; r_cnt++) {
                    ret = GET_STROKE(&wfc->iwnn, &pcand->segment[r_cnt], (NJ_CHAR*)&tmp_buf[tmp_buf_len],
                                     (NJ_UINT16)(sizeof(tmp_buf) - (sizeof(WFC_CHAR) * tmp_buf_len)));
                    if (ret < 0) {
                        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
                    }
                    tmp_buf_len += ret;
                }
            } else {
                /* Engine API 読み文字列取得API */
                /* 処理結果構造体から、候補の読み文字列を取り出す */
                ret = GET_STROKE(&wfc->iwnn, &pcand->candidate[index], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE);
                }
            }
        } else {
            /* 候補表示順変更時、インデックス情報にあわせて処理結果を取得 */
            if (WFC_IS_LEARN_INDEX(pcand->cand_order_index[index])) {
                p_rlt = &(pcand->learn_candidate[rlt_index]);
            } else {
                p_rlt = &(pcand->candidate[rlt_index]);
            }

            ret = GET_STROKE(&wfc->iwnn, p_rlt, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE);
            }
        }

        break;

    case WFC_MODE_CONVERSION :
        /* 連文節変換モード */

        /* 先頭候補指定 */
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (seg_pos < (pcand->segment_cnt - pconv->fix_seg_cnt)) {
                /* Engine API 読み文字列取得API */
                /* 処理結果構造体から、候補の読み文字列を取り出す */
                ret = GET_STROKE(&wfc->iwnn, &pcand->segment[seg_pos + pconv->fix_seg_cnt], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE);
                }

                /* 候補取得数を計上 */
                if (pcand->candidate_cnt == 0) {
                    pcand->candidate_cnt++;
                }

            } else {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf   = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

        } else {
            if (seg_pos != 0) {
                /* 現在は未確定の第一文節のみ取得できるようにする */
                *buf++ = 0x00;
                *buf   = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (index >= pcand->candidate_cnt) {
                if ((wfc->active_dic_set_info->parse_dic_flg == 1) &&
                    (wfc->active_dic_set_info->search_charset.charset_count > 0)) {
                    r_cnt = wfc_i_get_parsed_zenkouho(wfc);
                    if (r_cnt < 0) {
                        /* 異常時は、設定済みのエラーコードを返す */
                        return r_cnt;
                    } else if (r_cnt == 0) {
                        /* 候補なし */
                        *buf++ = 0x00;
                        *buf   = 0x00;
                        return 0;
                    }
                } else {
                    /* まだ取得していない候補の場合取得する */
                    s_cnt = (index + 1) - pcand->candidate_cnt;

                    /* 内部関数 全候補取得関数 */
                    r_cnt = wfc_str_get_zenkouho(wfc, s_cnt, &t_cnt);

                    if (r_cnt < 0) {
                        /* 異常時は、設定済みのエラーコードを返す */
                        return r_cnt;
                    }

                    if (s_cnt != r_cnt) {
                        /* 検索回数と取得した候補数が異なる場合 */
                        *buf++ = 0x00;
                        *buf   = 0x00;

                        /* 候補なしとして扱う */
                        return 0;
                    }
                }
            }

            /* Engine API 読み文字列取得API */
            /* 処理結果構造体から、候補の読み文字列を取り出す */
            ret = GET_STROKE(&wfc->iwnn, &pcand->candidate[index], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE);
            }
        }

        break;

    case WFC_MODE_EISUKANA :
        /* 英数カナ変換モード */

        if (seg_pos != 0) {
            /* 英数カナモードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* 取得候補以上のインデックスが指定された場合 */
            *buf++ = 0x00;
            *buf   = 0x00;

            /* 候補なしとして扱う */
            return 0;
        }

        /* Engine API 読み文字列取得API */
        /* 処理結果構造体から、候補の読み文字列を取り出す */
        ret = njx_get_stroke(&wfc->iwnn, &pcand->candidate[index], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE);
        }

        break;

    case WFC_MODE_MIX_PREDICTION :
        /* 予測変換モード<交ぜ書きモード> */

        if (seg_pos != 0) {
            /* 予測モードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* まだ取得していない候補の場合取得する */

            /*
             * 指定位置から取得済み候補数の差を回数として
             * 予測候補取得処理を行う
             */
            s_cnt = (index + 1) - pcand->candidate_cnt;

            /* 内部関数 予測候補取得関数<交ぜ書きモード> */
            r_cnt = wfc_com_get_prediction_mix(wfc, s_cnt);

            if (r_cnt < 0) {
                /* 異常時は、設定済みのエラーコードを返す */
                return r_cnt;
            }

            if (s_cnt != r_cnt) {
                /* 検索回数と取得した候補数が異なる場合 */
                *buf++ = 0x00;
                *buf   = 0x00;

                /* 候補なしとして扱う */
                return 0;
            }
        }

        /* Engine API 読み文字列取得API */
        /* 処理結果構造体から、候補の読み文字列を取り出す */
        for (r_cnt = 0; r_cnt < wfc->mix_area->seg_cnt[index]; r_cnt++) {
            wfc_sys_memset(tmp, 0x00, sizeof(tmp));
            ret = njx_get_stroke(&wfc->iwnn, &pcand->candidate[wfc->mix_area->cand_index[index] + r_cnt], (NJ_CHAR*)tmp, sizeof(tmp));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE);
            }
            wfc_sys_nj_strcat(tmp_buf, tmp);
        }

        break;

    case WFC_MODE_EXT_CONVERSION:
        /* 連文節変換拡張モード */

        /* 先頭候補指定 */
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (seg_pos < (pcand->segment_cnt - pconv->fix_seg_cnt)) {
                /* Engine API 読み文字列取得API */
                /* 処理結果構造体から、候補の読み文字列を取り出す */
                ret = GET_STROKE(&wfc->iwnn, &pcand->segment[seg_pos + pconv->fix_seg_cnt], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE); /*NCH*/
                }

                /* 候補取得数を計上 */
                if (pcand->candidate_cnt == 0) {
                    pcand->candidate_cnt++; /*NCH*/
                }

            } else {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

        } else {
            if (seg_pos >= pcand->segment_cnt) {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (pcand->seg_pos != seg_pos) {
                /* まだ取得していない候補の場合取得する */
                /* 別文節の全候補取得のため初期化 */
                pcand->seg_pos = (WFC_UINT8)seg_pos;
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
                    return r_cnt; /*NCH*/
                }

                if (s_cnt != r_cnt) {
                    /* 検索回数と取得した候補数が異なる場合 */
                    *buf++ = 0x00;
                    *buf = 0x00;

                    /* 候補なしとして扱う */
                    return 0;
                }
            }
            /* Engine API 読み文字列取得API */
            /* 処理結果構造体から、候補の読み文字列を取り出す */
            ret = GET_STROKE(&wfc->iwnn, &pcand->candidate[index], (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE); /*NCH*/
            }
        }

        break;

    default:
        *buf++ = 0x00;
        *buf   = 0x00;

        /* 候補なしとして扱う */
        return 0;
    }

    /* 取得した候補文字列を指定文字コードへ変更して返す */
    ret = wfc_com_convert_external(wfc, tmp_buf, buf, size, WFC_CAPITALIZE_OFF);

    return ret;
}


/**
 * @brief 付加情報 取得API
 *
 * <b>処理内容</b>
 *  - インデックス番号と取得付加情報番号の超過判定を行う。
 *  - 候補リスト情報から付加情報文字列を取得する。
 *
 * @param[in,out]    *wfc_class     WFC_CLASS領域のポインタ
 * @param[in]        addinfo_pos    取得付加情報番号(0-origin)
 * @param[in]        seg_pos        文節位置(0-origin)
 * @param[in]        index          インデックス番号(0-origin)
 * @param[out]       *buf           出力バッファ
 * @param[in]        size           バッファサイズ
 *
 * @retval    >=0    取得文字列のバイト数
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT32 wfc_get_additional_info(WFC_UINT8 *wfc_class, WFC_UINT16 addinfo_pos,
                                             WFC_UINT16 seg_pos, WFC_UINT16 index, WFC_UINT8 *buf, WFC_UINT16 size) {
    WFC_CLASS  *wfc;                                           /* WFC_CLASS領域        */
    WFC_CAND   *pcand;                                         /* 予測候補領域         */
    WFC_CONV   *pconv;                                         /* 変換候補領域         */
    NJ_RESULT  *p_rlt;                                         /* 処理結果             */
    WFC_INT32  ret = 0;                                        /* Engine API 戻り値    */
    WFC_INT32  tmp_buf_len = 0;                                /* 一時文字列数         */
    WFC_UINT16 s_cnt;                                          /* 検索回数             */
    WFC_UINT16 t_cnt;                                          /* 取得候補数(前候補用) */
    WFC_INT16  r_cnt;                                          /* 取得候補数           */
    WFC_CHAR   tmp[NJ_MAX_RESULT_LEN+NJ_TERM_SIZE];            /* 一時文字列取得用     */
    WFC_CHAR   tmp_buf[NJ_MAX_ADDITIONAL_LEN+NJ_TERM_SIZE];    /* 一時文字列取得用     */
    WFC_UINT16 rlt_index;                                      /* 一時保存index        */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (buf == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_BUF);
    }
    if (addinfo_pos > NJ_MAX_ADDITIONAL_INFO) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_ADDINFO_POS);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 変換モード確認 */
    if (wfc->mode == WFC_MODE_MORPHO) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    if (wfc->cand_flg == 0) {
        /* 候補が無い場合 */
        return 0;
    }

    pcand = &(wfc->cand_info);
    pconv = &(wfc->conv_info);

    wfc_sys_memset(tmp_buf, 0x00, sizeof(tmp_buf));

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 変換モード毎に処理を行う */
    switch (wfc->mode) {
    case WFC_MODE_PREDICTION :
        /* 予測変換モード */

        if (seg_pos != 0) {
            /* 予測モードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* 取得候補以上のインデックスが指定された場合 */
            *buf++ = 0x00;
            *buf   = 0x00;

            /* 候補なしとして扱う */
            return 0;
        }

        rlt_index = WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            if ((index == 0) && (pcand->segment_cnt > 0)) {
                /* 連文節変換候補がある場合、全文節の結果を連結する */
                for (r_cnt = 0; r_cnt < pcand->segment_cnt; r_cnt++) {
                    ret = njx_get_additional_info(&wfc->iwnn, &pcand->segment[r_cnt], (NJ_INT8)addinfo_pos,
                                                  (NJ_CHAR*)&tmp_buf[tmp_buf_len],
                                                  (sizeof(tmp_buf) - (sizeof(WFC_CHAR) * tmp_buf_len)));
                    if (ret < 0) {
                        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
                    }
                    tmp_buf_len += ret;
                }
            } else {
                /* Engine API 付加情報文字列取得API */
                /* 処理結果構造体から、候補の付加情報文字列を取り出す */
                ret = njx_get_additional_info(&wfc->iwnn, &pcand->candidate[index],
                                              (NJ_INT8)addinfo_pos, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    if (NJ_GET_ERR_CODE(ret) == NJ_ERR_BUFFER_NOT_ENOUGH) {
                        return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH); /*NCH*/
                    } else {
                        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO);
                    }
                }
            }
        } else {
            /* 候補表示順変更時、インデックス情報にあわせて処理結果を取得 */
            if (WFC_IS_LEARN_INDEX(pcand->cand_order_index[index])) {
                p_rlt = &(pcand->learn_candidate[rlt_index]);
            } else {
                p_rlt = &(pcand->candidate[rlt_index]);
            }

            ret = njx_get_additional_info(&wfc->iwnn, p_rlt,
                                          (NJ_INT8)addinfo_pos, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                if (NJ_GET_ERR_CODE(ret) == NJ_ERR_BUFFER_NOT_ENOUGH) {
                    return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH); /*NCH*/
                } else {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO);
                }
            }
        }

        break;

    case WFC_MODE_CONVERSION :
        /* 連文節変換モード */

        /* 先頭候補指定 */
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (seg_pos < (pcand->segment_cnt - pconv->fix_seg_cnt)) {
                /* Engine API 付加情報文字列取得API */
                /* 処理結果構造体から、候補の付加情報文字列を取り出す */
                ret = njx_get_additional_info(&wfc->iwnn, &pcand->segment[seg_pos + pconv->fix_seg_cnt],
                                              (NJ_INT8)addinfo_pos, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO);
                }

                /* 候補取得数を計上 */
                if (pcand->candidate_cnt == 0) {
                    pcand->candidate_cnt++;
                }

            } else {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf   = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

        } else {
            if (seg_pos != 0) {
                /* 現在は未確定の第一文節のみ取得できるようにする */
                *buf++ = 0x00;
                *buf   = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (index >= pcand->candidate_cnt) {
                if ((wfc->active_dic_set_info->parse_dic_flg == 1) &&
                    (wfc->active_dic_set_info->search_charset.charset_count > 0)) {
                    r_cnt = wfc_i_get_parsed_zenkouho(wfc);
                    if (r_cnt < 0) {
                        /* 異常時は、設定済みのエラーコードを返す */
                        return r_cnt;
                    } else if (r_cnt == 0) {
                        /* 候補なし */
                        *buf++ = 0x00;
                        *buf   = 0x00;
                        return 0;
                    }
                } else {
                    /* まだ取得していない候補の場合取得する */
                    s_cnt = (index + 1) - pcand->candidate_cnt;

                    /* 内部関数 全候補取得関数 */
                    r_cnt = wfc_str_get_zenkouho(wfc, s_cnt, &t_cnt);

                    if (r_cnt < 0) {
                        /* 異常時は、設定済みのエラーコードを返す */
                        return r_cnt;
                    }

                    if (s_cnt != r_cnt) {
                        /* 検索回数と取得した候補数が異なる場合 */
                        *buf++ = 0x00;
                        *buf   = 0x00;

                        /* 候補なしとして扱う */
                        return 0;
                    }
                }
            }

            /* Engine API 付加情報文字列取得API */
            /* 処理結果構造体から、候補の付加情報文字列を取り出す */
            ret = njx_get_additional_info(&wfc->iwnn, &pcand->candidate[index],
                                          (NJ_INT8)addinfo_pos, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO);
            }
        }

        break;

    case WFC_MODE_EISUKANA :
        /* 英数カナ変換モード */

        if (seg_pos != 0) {
            /* 英数カナモードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* 取得候補以上のインデックスが指定された場合 */
            *buf++ = 0x00;
            *buf   = 0x00;

            /* 候補なしとして扱う */
            return 0;
        }

        /* Engine API 付加情報文字列取得API */
        /* 処理結果構造体から、候補の付加情報文字列を取り出す */
        ret = njx_get_additional_info(&wfc->iwnn, &pcand->candidate[index],
                                      (NJ_INT8)addinfo_pos, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO);
        }

        break;

    case WFC_MODE_MIX_PREDICTION :
        /* 予測変換モード<交ぜ書きモード> */

        if (seg_pos != 0) {
            /* 予測モードでは、複数文節はない。*/
            *buf++ = 0x00;
            *buf   = 0x00;

            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= pcand->candidate_cnt) {
            /* まだ取得していない候補の場合取得する */

            /*
             * 指定位置から取得済み候補数の差を回数として
             * 予測候補取得処理を行う
             */
            s_cnt = (index + 1) - pcand->candidate_cnt;

            /* 内部関数 予測候補取得関数<交ぜ書きモード> */
            r_cnt = wfc_com_get_prediction_mix(wfc, s_cnt);

            if (r_cnt < 0) {
                /* 異常時は、設定済みのエラーコードを返す */
                return r_cnt;
            }

            if (s_cnt != r_cnt) {
                /* 検索回数と取得した候補数が異なる場合 */
                *buf++ = 0x00;
                *buf   = 0x00;

                /* 候補なしとして扱う */
                return 0;
            }
        }

        /* Engine API 付加情報文字列取得API */
        /* 処理結果構造体から、候補の付加情報文字列を取り出す */
        for (r_cnt = 0; r_cnt < wfc->mix_area->seg_cnt[index]; r_cnt++) {
            wfc_sys_memset(tmp, 0x00, sizeof(tmp));
            ret = njx_get_additional_info(&wfc->iwnn, &pcand->candidate[wfc->mix_area->cand_index[index] + r_cnt],
                                          (NJ_INT8)addinfo_pos, (NJ_CHAR*)tmp, sizeof(tmp));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO);
            }
            wfc_sys_nj_strcat(tmp_buf, tmp);
        }

        break;

    case WFC_MODE_EXT_CONVERSION:
        /* 連文節変換拡張モード */

        /* 先頭候補指定 */
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (seg_pos < (pcand->segment_cnt - pconv->fix_seg_cnt)) {
                /* Engine API 付加情報文字列取得API */
                /* 処理結果構造体から、候補の付加情報文字列を取り出す */
                ret = njx_get_additional_info(&wfc->iwnn, &pcand->segment[seg_pos + pconv->fix_seg_cnt],
                                              (NJ_INT8)addinfo_pos, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
                if (ret < 0) {
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO); /*NCH*/
                }

                /* 候補取得数を計上 */
                if (pcand->candidate_cnt == 0) {
                    pcand->candidate_cnt++; /*NCH*/
                }

            } else {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

        } else {
            if (seg_pos >= pcand->segment_cnt) {
                /* 不正な文節数を指定された */
                *buf++ = 0x00;
                *buf = 0x00;

                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (pcand->seg_pos != seg_pos) {
                /* まだ取得していない候補の場合取得する */
                /* 別文節の全候補取得のため初期化 */
                pcand->seg_pos = (WFC_UINT8)seg_pos;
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
                    return r_cnt; /*NCH*/
                }

                if (s_cnt != r_cnt) {
                    /* 検索回数と取得した候補数が異なる場合 */
                    *buf++ = 0x00;
                    *buf = 0x00;

                    /* 候補なしとして扱う */
                    return 0;
                }
            }
            /* Engine API 付加情報文字列取得API */
            /* 処理結果構造体から、候補の付加情報文字列を取り出す */
            ret = njx_get_additional_info(&wfc->iwnn, &pcand->candidate[index],
                                          (NJ_INT8)addinfo_pos, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO); /*NCH*/
            }
        }

        break;

    default:
        *buf++ = 0x00;
        *buf   = 0x00;

        /* 候補なしとして扱う */
        return 0;
    }

    /* 取得した候補文字列を指定文字コードへ変更して返す */
    ret = wfc_com_convert_external(wfc, tmp_buf, buf, size, WFC_CAPITALIZE_OFF);

    return ret;
}


/****************************************************************************/
/*                          内部公開関数                                    */
/****************************************************************************/

/**
 * @brief 全候補取得関数
 *
 * <b>処理内容</b>
 *  - 全候補(同音異義語)を1件取得する。
 *  - 読み文字列にNULLを設定し、全候補を取得する。
 *
 * @param[in,out]    *wfc      WFC_CLASS領域のポインタ
 * @param[in]        s_cnt     検索候補数
 * @param[out]       *t_cnt    全候補合計件数
 *
 * @retval    >=0    取得候補数
 * @retval    <0     異常
 *
 */
extern WFC_INT16 wfc_str_get_zenkouho(WFC_CLASS *wfc, WFC_UINT16 s_cnt, WFC_UINT16 *t_cnt) {
    NJ_RESULT  *presult = NULL;               /* 処理結果 領域      */
    WFC_CAND   *pcand = &(wfc->cand_info);    /* 予測候補領域       */
    WFC_CONV   *pconv = &(wfc->conv_info);    /* 変換候補領域       */
    WFC_UINT16 cnt;                           /* 処理前候補数退避用 */
    WFC_UINT16 loop_max, loop_cnt;            /* ループ用カウンタ   */
    WFC_INT16  ret;                           /* 戻り値用           */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (t_cnt == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_T_CNT); /*NCH*/
    }

    /* 候補取得前件数保持 */
    cnt = pcand->candidate_cnt;

    if (pcand->candidate_cnt <= 1) {
        /* 初回検索時 */
        if (wfc->mode == WFC_MODE_EXT_CONVERSION) {
            /* 連文節変換拡張モード */
            presult = &(pcand->segment[pcand->seg_pos]);
        } else {
            presult = &(pcand->segment[pconv->fix_seg_cnt]);
        }
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* Engine API 全候補取得API */
    /* 指定された候補の全候補のうち、指定された位置の候補を1つ返す */
    ret = njx_zenkouho(&(wfc->iwnn),
                       presult,
                       pcand->candidate_cnt,
                       &(pcand->candidate[pcand->candidate_cnt]));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_ZENKOUHO);
    }

    if (ret == 0) {
        /* 候補がない場合は、ここで抜ける */
        return (pcand->candidate_cnt - cnt);
    }
    /* 候補取得数を計上 */
    pcand->candidate_cnt++;
    *t_cnt = ret;
    presult = NULL;

    loop_max = (s_cnt - 1);
    /* 全候補数取得 */
    for (loop_cnt = 0; loop_cnt < loop_max; loop_cnt++) {

        /* Engine API 全候補取得API */
        /* 指定された候補の全候補のうち、指定された位置の候補を1つ返す */
        ret = njx_zenkouho(&(wfc->iwnn),
                           presult,
                           pcand->candidate_cnt,
                           &(pcand->candidate[pcand->candidate_cnt]));
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_ZENKOUHO);
        }

        if (ret == 0) {
            /* 候補がない場合は、ここで抜ける */
            break;
        }
        /* 候補取得数を計上 */
        pcand->candidate_cnt++;
    }

    /* 取得候補数を返す */
    return (pcand->candidate_cnt - cnt);
}


/****************************************************************************/
/*                            内部関数                                      */
/****************************************************************************/


/**
 * @brief 全候補取得関数(分割済み)
 *
 * <b>処理内容</b>
 *  - 全候補(同音異義語)を取得する。
 *
 * @param[in,out]    *wfc      WFC_CLASS領域のポインタ
 *
 * @retval    >=0    取得候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_get_parsed_zenkouho(WFC_CLASS *wfc) {
    WFC_CAND   *pcand = &(wfc->cand_info);    /* 予測候補領域 */
    WFC_CONV   *pconv = &(wfc->conv_info);    /* 変換候補領域 */
    WFC_PARSE_FILTER_OPTION *foption;         /* フィルタオプション */
    WFC_CHAR   buf[WFC_MAX_RESULT_LEN + WFC_TERM_LEN];    /* 文字列取得バッファ */
    WFC_UINT16 cnt;                           /* 処理前候補数退避用 */
    WFC_UINT16 loop_cnt;                      /* ループ用カウンタ */
    WFC_INT16  ret;                           /* 戻り値用 */
    WFC_INT16  len = 0;                       /* 表記文字数 */
    WFC_UINT8  input_len;                     /* 使用入力文字数 */

    foption = wfc->parse_foption;

    /* 候補取得前件数保持 */
    cnt = pcand->candidate_cnt;

    /* 該当文節までの表記文字数を取得 */
    for (loop_cnt = 0; loop_cnt < pconv->fix_seg_cnt; loop_cnt++) {
        ret = njx_get_candidate(&(wfc->iwnn), &(pcand->segment[loop_cnt]), buf, sizeof(buf));
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
        }
        len += ret;
    }
    foption->search_phrase_start = (WFC_UINT8)len;

    /* 該当文節の表記文字数を取得 */
    ret = njx_get_candidate(&(wfc->iwnn), &(pcand->segment[loop_cnt]), buf, sizeof(buf));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
    }
    foption->search_phrase_cnt = (WFC_UINT8)ret;

    /* 該当文節の使用入力文字数取得 */
    ret = wfc_get_input_data((WFC_UINT8*)wfc, 0, 0, NULL, 0);
    if (ret < 0) {
        return ret;
    }
    input_len = (WFC_UINT8)ret;

    /* 検索用文字列生成 */
    wfc_conv_get_search_string(wfc, foption->search_string[foption->search_string_cnt]);

    /* 検索開始 */
    pcand->candidate_cnt = 0;
    wfc->predict_info.ainfo.forecast_limit = NJ_MAX_CANDIDATE;
    ret = wfc_conv_parsed_analyze(wfc, foption->search_string[foption->search_string_cnt], input_len,
                               &(wfc->active_dic_set_info->variant_option));
    if (ret < 0) {
        /* 異常 */
        return ret;
    } else if (ret == 0) {
        pcand->candidate_cnt = cnt;
        return 0;
    }

    /* 取得候補数を返す */
    return (pcand->candidate_cnt - cnt);
}
