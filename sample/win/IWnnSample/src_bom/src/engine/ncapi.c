/**
 * @file
 *   変換部API
 *
 *   アプリケーションに提供する関数を定義する。
 *
 * @author
 *   Copyright (C) OMRON DIGITAL Co., Ltd. 2008-2025 All Rights Reserved.
 */

/************************************************/
/*           インクルードファイル               */
/************************************************/
#include "nj_lib.h"
#include "nj_err.h"
#include "nj_dicif.h"
#include "njfilter.h"
#include "nj_ext.h"
#include "njc.h"
#include "nj_dic.h"
#include "njd.h"


/************************************************/
/*              define  宣  言                  */
/************************************************/
/*
 * [内部使用]活用形変形タイプ
 */
#define CONJ_TYPE_NONE     0    /**< CONJ_TYPE: 活用形変形無し   */
#define CONJ_TYPE_FZK      1    /**< CONJ_TYPE: 付属語変形タイプ */
#define CONJ_TYPE_JIRITSU  2    /**< CONJ_TYPE: 自立語変形タイプ */

/*
 * [内部使用]付属語解析バッファ初期化値
 */
#define FZK_SPLIT_INIT  0xDA

#define CONJ_GET_HINSI_NUM(h)  (NJ_INT32_READ((h) + 0x0C))

#define CONJ_GET_CONV_NUM(h)  (NJ_INT32_READ((h) + 0x10))

#define CONJ_GET_CONV_BE_TOP_ADDR(h)  ((h) + NJ_INT32_READ((h) + 0x14))

#define CONJ_GET_CONV_AF_TOP_ADDR(h)  ((h) + NJ_INT32_READ((h) + 0x18))

#define CONJ_GET_SEARCH_TOP_ADDR(h)  ((h) + NJ_INT32_READ((h) + 0x1C))

#define CONJ_GET_MOJI_TOP_ADDR(h)  ((h) + NJ_INT32_READ((h) + 0x20))

#define CONJ_GET_FPOS_UNUSED_NO(h)  (NJ_INT16_READ((h) + 0x24))

#define CONJ_GET_BPOS_UNUSED_NO(h)  (NJ_INT16_READ((h) + 0x26))

#define CONJ_GET_CONV_BE_EACH_ADDR(h, x)  (CONJ_GET_CONV_BE_TOP_ADDR(h) + ((x) - 1) * 0x04)

#define CONJ_GET_CONV_TYPE(h, x)  (*(CONJ_GET_CONV_BE_EACH_ADDR((h), (x))))

#define CONJ_GET_CONV_AF_ADDR(h, x)  (CONJ_GET_CONV_AF_TOP_ADDR((h))    \
                                      + NJ_INT24_READ(CONJ_GET_CONV_BE_EACH_ADDR((h), (x)) + 1))

#define CONJ_GET_CONV_AF_EACH_ADDR_TYPE1(h, x, y)  (CONJ_GET_CONV_AF_ADDR((h), (x)) + (y) * 0x08)

#define CONJ_GET_YOMI_TYPE1(h, x, y)  (CONJ_GET_MOJI_TOP_ADDR((h))    \
                                       + NJ_INT24_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE1((h), (x), (y))))

#define CONJ_GET_YOMI_LEN_TYPE1(h, x, y)  (*(CONJ_GET_CONV_AF_EACH_ADDR_TYPE1((h), (x), (y)) + 0x03))

#define CONJ_GET_NEW_FZK_HINSI_TYPE1(h, x, y)  (NJ_INT32_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE1((h), (x), (y)) + 0x04))

#define CONJ_GET_SEARCH_ADDR(h, x)  (CONJ_GET_SEARCH_TOP_ADDR((h))    \
                                     + NJ_INT24_READ(CONJ_GET_CONV_BE_EACH_ADDR((h), (x)) + 1))

#define CONJ_GET_SEARCH_NUM(h, x)  (NJ_INT32_READ(CONJ_GET_SEARCH_ADDR((h), (x))))

#define CONJ_GET_SEARCH_EACH_DATA(h, x, y)  (CONJ_GET_SEARCH_ADDR((h), (x)) + 0x04 + (y) * 0x0C)

#define CONJ_GET_SEARCH_DATA(h, x, y)  (CONJ_GET_MOJI_TOP_ADDR((h))    \
                                        + NJ_INT24_READ(CONJ_GET_SEARCH_EACH_DATA((h), (x), (y)) + 0x04))

#define CONJ_GET_SEARCH_DATA_LEN(h, x, y)  ((*(CONJ_GET_SEARCH_EACH_DATA((h), (x), (y)) + 0x07)) & 0x7F)

#define CONJ_GET_CONV_AF_EACH_ADDR_TYPE2(h, x, y, z)  (CONJ_GET_CONV_AF_TOP_ADDR((h))    \
                                                       + NJ_INT32_READ(CONJ_GET_SEARCH_EACH_DATA((h), (x), (y)) + 0x08)    \
                                                       + (z) * 0x14)

#define CONJ_GET_YOMI_TYPE2(h, x, y, z)  (CONJ_GET_MOJI_TOP_ADDR((h))    \
                                          + NJ_INT24_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE2((h), (x), (y), (z))))

#define CONJ_GET_YOMI_LEN_TYPE2(h, x, y, z)  (*(CONJ_GET_CONV_AF_EACH_ADDR_TYPE2((h), (x), (y), (z)) + 0x03))

#define CONJ_GET_NEW_FZK_HINSI_TYPE2(h, x, y, z)  (NJ_INT32_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE2((h), (x), (y), (z)) + 0x04))

#define CONJ_GET_KOUHO(h, x, y, z)  (CONJ_GET_MOJI_TOP_ADDR((h))    \
                                       + NJ_INT24_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE2((h), (x), (y), (z)) + 0x08))

#define CONJ_GET_KOUHO_LEN(h, x, y, z)  (*(CONJ_GET_CONV_AF_EACH_ADDR_TYPE2((h), (x), (y), (z)) + 0x0B))

#define CONJ_GET_NEW_STEM_HINSI(h, x, y, z)  (NJ_INT32_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE2((h), (x), (y), (z)) + 0x0C))

#define CONJ_GET_NEW_FZK_LEN(h, x, y, z)  (NJ_INT32_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE2((h), (x), (y), (z)) + 0x10))

#define IS_CONJ_AF_EACH_OFFSET_TYPE1(h, x, y)  (NJ_INT24_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE1((h), (x), (y))) != 0x00FFFFFF ? 1 : 0)

#define IS_CONJ_AF_EACH_OFFSET_TYPE1_NO_FZK(h, x, y)  (NJ_INT24_READ(CONJ_GET_CONV_AF_EACH_ADDR_TYPE1((h), (x), (y))) != 0x00000000 ? 1 : 0)

#define CONJ_CHK_DIFF_FZK_INF(x, y)    ((((x)->fzk.yomi_len == (y)->fzk.yomi_len) &&      \
                                         ((x)->fzk.kouho_len == (y)->fzk.kouho_len) &&    \
                                         ((x)->fzk.hinsi == (y)->fzk.hinsi) &&            \
                                         ((x)->fzk.freq == (y)->fzk.freq))                \
                                        ? 1 : 0)
#define CONJ_CHK_DIFF_STEM_INF(x, y)    ((((x)->stem.yomi_len == (y)->stem.yomi_len) &&      \
                                          ((x)->stem.kouho_len == (y)->stem.kouho_len) &&    \
                                          ((x)->stem.hinsi == (y)->stem.hinsi) &&            \
                                          (nj_memcmp((NJ_UINT8*)((x)->stem.attr), (NJ_UINT8*)((y)->stem.attr), sizeof((x)->stem.attr)) == 0) &&    \
                                          ((x)->stem.freq == (y)->stem.freq))                \
                                         ? 1 : 0)

/************************************************/
/*        static 変数宣言                       */
/************************************************/

/************************************************/
/*              extern  宣  言                  */
/************************************************/

/************************************************/
/*              prototype  宣  言               */
/************************************************/
static NJ_INT16 njc_stroke_filter(NJ_CLASS * iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
static NJ_INT32 njc_fzk_conv_process(NJ_CLASS *iwnn, NJ_UINT32 type,
                                     NJ_WORD_INFO *info_in, NJ_WORD_INFO *info_out, NJ_UINT32 *con_type);
static void njc_init_fzk_buf(NJ_FZK_BUF *fzkbuf, NJ_RESULT *clause);
static void njc_set_fzk_dics(NJ_DIC_SET *dics, NJ_DIC_SET *fzkdic);
static NJ_INT32 njc_connect(NJ_FZK_BUF *fzkbuf, NJ_FZK_WORD *fzk1, NJ_WORD *fzk2);
static NJ_INT32 njc_get_next_fzkpat(NJ_FZK_BUF *fzks, NJ_INT32 n, NJ_UINT8 len);
static NJ_INT16 njc_push_fzkpat(NJ_FZK_BUF *fzkbuf, NJ_FZK_WORD *fzk, NJ_FZK_PATTERN *prev, NJ_UINT8 len);
static NJ_INT16 njc_fzk_get_next_pattern(NJ_FZK_BUF *fzks, NJ_FZK_PATTERN **pattern);
static void njc_init_result(NJ_RESULT *result);
static void njc_init_ext_conv_info(NJ_EXT_CONV_INFO *ext_conv_info);
static NJ_UINT8 njc_set_devide_positions(NJ_EXT_CONV_INFO *ext_conv_info, NJ_RESULT *results, NJ_UINT8 segment_num);



/**********************************************************************
 * APIs
 **********************************************************************/

/**
 * かな漢字変換API
 *
 * 連文節変換・単文節変換を実行する。
 *
 * @attention 読み文字列はNUL文字でターミネートされていること。
 * @attention 変換結果格納バッファは、analyze_level分の領域を呼出元で用意すること。
 *
 * @param[in,out] iwnn          解析情報クラス
 * @param[in]     yomi          変換を行う読み文字列
 * @param[in]     analyze_level 解析文節数(1:単文節変換、NJ_MAX_PHRASE:連文節変換)
 * @param[in]     devide_pos    文節区切り位置(0:指定なし)
 * @param[out]    results       変換結果格納バッファ
 *
 * @retval >0 resultsへ格納した処理結果数(=文節数)
 * @retval <0 異常終了
 */
NJ_EXTERN NJ_INT16 njx_conv(NJ_CLASS *iwnn, NJ_CHAR *yomi, NJ_UINT8 analyze_level,
                            NJ_UINT8 devide_pos, NJ_RESULT *results) {

    NJ_INT16 ret;
    NJ_UINT16 i;


    /*
     * 引数チェック
     *  ※ 下記以外の引数チェックは、njc_conv()で実施する
     */
    /*
     * 解析文節数が規定(1 or NJ_MAX_PHRASE)以外の場合は異常
     */
    if ((analyze_level != NJ_MAX_PHRASE) && (analyze_level != 1)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_CONV, NJ_ERR_PARAM_ILLEGAL_LEVEL);
    } else {
        if ((devide_pos != 0) && (analyze_level == 1)) {
            /*
             * 文節区切り位置指定時、解析文節数に１(単文節変換)が指定された場合
             * は異常
             */
            return NJ_SET_ERR_VAL(NJ_FUNC_NJ_CONV, NJ_ERR_PARAM_ILLEGAL_LEVEL);
        }
    }
    if (iwnn == NULL) {
        /* 第1引数(iwnn)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_CONV, NJ_ERR_PARAM_ENV_NULL);
    }
    if (iwnn->dic_set.rHandle[NJ_MODE_TYPE_HENKAN] == NULL) {
        /* 辞書セット内ルール辞書がNULLの場合はエラーとする */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_CONV, NJ_ERR_NO_RULEDIC);
    }


    /*
     * 変換用辞書セット構造体の作成
     **/
    iwnn->tmp_dic_set.rHandle[NJ_MODE_TYPE_HENKAN] = iwnn->dic_set.rHandle[NJ_MODE_TYPE_HENKAN];
    iwnn->tmp_dic_set.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    iwnn->tmp_dic_set.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
    INIT_KEYWORD_IN_NJ_DIC_SET(&(iwnn->tmp_dic_set));
    iwnn->tmp_dic_set.mode = NJ_CACHE_MODE_NONE;

    /*
     * 使用辞書のフィルタリングを行う
     **/
    for (i = 0; i < NJ_MAX_DIC; i++) {
        njd_clear_dicinfo(&(iwnn->tmp_dic_set.dic[i]));
        if (iwnn->dic_set.dic[i].handle != NULL) {
            if (iwnn->dic_set.dic[i].dic_freq[NJ_MODE_TYPE_HENKAN].high >=
                iwnn->dic_set.dic[i].dic_freq[NJ_MODE_TYPE_HENKAN].base ) {
                /* 使用辞書のみを設定する */
                njd_copy_dicinfo(&(iwnn->tmp_dic_set.dic[i]), &(iwnn->dic_set.dic[i]), NJ_MODE_TYPE_HENKAN);
            }
        }
    }

    /* 同表記バッファ初期化 */
    nje_clear_homonym_buf(iwnn);

    /* 学習の準備を行う。*/
    ret = njd_l_make_space(iwnn, NJ_MAX_PHRASE, 1);
    if (ret < 0) {
        iwnn->njc_mode = NJC_MODE_NOT_CONVERTED;
        return ret;
    }

    /*
     * 変換実行
     */
    iwnn->njc_mode = NJC_MODE_CONVERTED;        /* 1:変換中 */

    ret = njc_conv(iwnn, &(iwnn->tmp_dic_set), yomi, analyze_level, devide_pos, results, 0);

    if (ret < 0) {
        iwnn->njc_mode = NJC_MODE_NOT_CONVERTED;        /* 0:初期状態 */
    }

    return ret;
}


/**
 * かな漢字変換拡張API
 *
 * 拡張連文節変換・単文節変換を実行する。
 *
 * @attention 読み文字列はNUL文字でターミネートされていること。
 * @attention 変換結果格納バッファは、NJ_MAX_PHRASE分の領域を呼出元で用意すること。
 *
 * @param[in,out] iwnn             解析情報クラス
 * @param[in]     yomi             変換を行う読み文字列
 * @param[in]     focus_seg_pos    注目文節位置(0:指定なし)
 * @param[in]     devide_pos       文節区切り位置(0:指定なし)
 * @param[in,out] results          変換結果格納バッファ
 * @param[in,out] ext_conv_info    かな漢字変換拡張情報
 *
 * @retval >0 resultsへ格納した処理結果数(=文節数)
 * @retval <0 異常終了
 */
NJ_EXTERN NJ_INT16 njx_ext_conv(NJ_CLASS *iwnn, NJ_CHAR *yomi, NJ_UINT8 focus_seg_pos, NJ_UINT8 devide_pos, NJ_RESULT *results, NJ_EXT_CONV_INFO *ext_conv_info) {

    NJ_INT16  ret;
    NJ_UINT16 i;
    NJ_UINT16 len;                                   /* 変換対象読み文字列長 */
    NJ_CHAR   yomi_tmp[NJ_MAX_LEN + NJ_TERM_LEN];    /* 変換用読みバッファ */
    NJ_UINT8  result_states_tmp[NJ_MAX_PHRASE];      /* 前回の変換結果状態を格納する */
    NJ_UINT8  yomi_len;                              /* 変換対象の読み文字列長 */
    NJ_UINT8  segment_num;                           /* 総文節数 */
    NJ_UINT8  pre_segment_num;                       /* 前回の変換結果の文節数 */
    NJ_UINT8  focus_seg_len;                         /* 注目文節の文字列長 */
    NJ_INT8   devide_pos_len;                        /* 文節区切り文字数 */
    NJ_INT8   analyze_seg_idx_upper_limit;           /* 解析文節位置インデックスの上限(仮確定文節がない場合は前回変換結果の文節数) */
    NJ_UINT8  start_yomi_offset;                     /* 先頭の読み位置オフセット */
    NJ_UINT8  pre_result_idx;                        /* 前回の変換結果位置インデックス */
    NJ_UINT8  segment_idx;                           /* 文節位置インデックス */


    /*
     * 引数チェック
     */

    if (iwnn == NULL) {
        /* 第一引数(iwnn)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_EXT_CONV, NJ_ERR_PARAM_ENV_NULL);
    }

    if (yomi == NULL) {
        /* 変換を行う読み文字列がNULL(未指定)の場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_EXT_CONV, NJ_ERR_PARAM_YOMI_NULL);
    }

    len = nj_strlen(yomi);
    if ((len == 0) || (len > NJ_MAX_LEN)) {
        /* 変換を行う読み文字列長が0か最大読み文字配列最大要素数より大きい場合はエラー  */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_EXT_CONV, NJ_ERR_PARAM_YOMI_SIZE);
    }

    if (results == NULL) {
        /* 変換結果格納バッファ(results)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_EXT_CONV, NJ_ERR_PARAM_RESULT_NULL);
    }

    if (ext_conv_info == NULL) {
        /* かな漢字変換拡張情報(ext_conv_info)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_EXT_CONV, NJ_ERR_PARAM_EXT_CONV_INFO_NULL);
    }

    /* 自立語読み文字列長から初回変換かどうかを判別してチェック */
    if ((NJ_GET_YLEN_FROM_STEM(&(results[0].word)) == 0) && (focus_seg_pos > 0)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_EXT_CONV, NJ_ERR_PARAM_SEG_POS);
    }

    pre_segment_num = ext_conv_info->devide_pos_num + 1;
    if (focus_seg_pos > pre_segment_num) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_EXT_CONV, NJ_ERR_PARAM_SEG_POS);
    }

    if (focus_seg_pos == 0) {
        /* 初回のかな漢字変換 */

        /* かな漢字変換拡張情報を初期化する */
        ret = njx_clear_ext_info(iwnn, results, ext_conv_info);
        if (ret < 0) {
            return ret; /*NCH*/
        }

        /* 通常のかな漢字変換 */
        ret = njx_conv(iwnn, yomi, NJ_MAX_PHRASE, devide_pos, results);
        if (ret < 0) {
            return ret;
        }

        /* 文節数を保存 */
        segment_num = (NJ_UINT8)ret;

        /* 文節区切り位置を格納 */
        ret = njc_set_devide_positions(ext_conv_info, results, segment_num);

        /* 変換された全ての文節に対して通常候補仮確定状態を設定する */
        for (i = 0; i < segment_num; i++) {
            ext_conv_info->result_states[i] = NJ_SELECT_STATUS_PREFIX_NORMAL;
        }

    } else {
        /* 注目文節からのかな漢字変換 */

        /* 注目文節の文字数を取得 */
        focus_seg_len = (NJ_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(results[(focus_seg_pos - 1)].word))
                                   + NJ_GET_YLEN_FROM_FZK(&(results[(focus_seg_pos - 1)].word)));
        devide_pos_len = devide_pos;

        if (devide_pos > focus_seg_len) {
            /* 区切り位置指定が注目文節の文字数を超えている場合 */
            for (i = (focus_seg_pos - 1); i < pre_segment_num; i++) {
                /* 文節区切り位置までに含まれる文節を未確定にする */
                ext_conv_info->result_states[i] = NJ_SELECT_STATUS_UNFIX;

                /* 余剰分を計算 */
                devide_pos_len -= (NJ_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(results[i].word))
                                             + NJ_GET_YLEN_FROM_FZK(&(results[i].word)));

                if (devide_pos_len <= 0) {
                    /* 超過文字数がなくなったら抜ける */
                    break;
                }
            }
        }

        analyze_seg_idx_upper_limit = (-1);
        /* 注目文節より後ろの文節で仮確定文節を探す */
        for (i = focus_seg_pos; i < pre_segment_num; i++) {
            if ((ext_conv_info->result_states[i] == NJ_SELECT_STATUS_PREFIX_NORMAL) || 
                (ext_conv_info->result_states[i] == NJ_SELECT_STATUS_PREFIX_ORIGINAL)) {
                analyze_seg_idx_upper_limit = (NJ_INT8)i;
                break;
            }
        }

        if (analyze_seg_idx_upper_limit == (-1)) {
            /* 注目文節より後ろの文節で仮確定文節なし */
            analyze_seg_idx_upper_limit = pre_segment_num;
        }

        /* 入力文字から注目文節の最初の文字位置を取得 */
        if (focus_seg_pos > 1) {
            start_yomi_offset = ext_conv_info->devide_positions[(focus_seg_pos - 2)];
        } else {
            start_yomi_offset = 0;
        }

        /* 注目文節より後ろの文節で最初の仮確定文節前までの読み文字列長を計算 */
        yomi_len = 0;
        for (i = (focus_seg_pos - 1); i < analyze_seg_idx_upper_limit; i++) {
            yomi_len += (NJ_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(results[i].word))
                                   + NJ_GET_YLEN_FROM_FZK(&(results[i].word)));
        }

        /* 変換対象の文字を抽出 */
        /* 文字列コピーにNJ_TERM_LENは含めない(必ずしも終端NULではないため) */
        for (i = 0; i < (NJ_MAX_LEN + NJ_TERM_LEN); i++) {
            yomi_tmp[i] = NJ_CHAR_NUL;
        }
        nj_strncpy(yomi_tmp, yomi + start_yomi_offset, (yomi_len));

        /* 変換前の仮確定状態を退避 */
        nj_memcpy(result_states_tmp, ext_conv_info->result_states, sizeof(result_states_tmp));

        /* かな漢字変換拡張情報初期化 */
        njc_init_ext_conv_info(ext_conv_info);

        /* かな漢字変換 */
        ret = njx_conv(iwnn, yomi_tmp, NJ_MAX_PHRASE, devide_pos, ext_conv_info->results_tmp);
        if (ret < 0) {
            return ret;
        }

        /* 変換前の仮確定結果を退避 */
        nj_memcpy((NJ_UINT8 *)ext_conv_info->pre_results_tmp, (NJ_UINT8 *)results, (sizeof(NJ_RESULT) * NJ_MAX_PHRASE));

        /* 今回変換した注目文節の変換結果の読みを元の入力文字列に置き換える */
        for (i = 0; i < ret; i++) {
            if (i == 0) {
                ext_conv_info->results_tmp[i].word.yomi = yomi + start_yomi_offset;
            } else {
                ext_conv_info->results_tmp[i].word.yomi = ext_conv_info->results_tmp[(i - 1)].word.yomi
                                                          + (NJ_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(ext_conv_info->results_tmp[(i - 1)].word))
                                                          + NJ_GET_YLEN_FROM_FZK(&(ext_conv_info->results_tmp[(i - 1)].word)));
            }
        }

        /*
         * 変換後の総文節数を計算
         * (注目文節 - 1) + 今回の文節数 + (前回の文節数 - 仮確定の文節位置)
         */
        segment_num = (focus_seg_pos - 1) + ret + (pre_segment_num - analyze_seg_idx_upper_limit);

        /* 変換結果格納バッファを初期化する */
        for (i = 0; i < pre_segment_num; i++) {
            njc_init_result(&results[i]);
        }
        pre_result_idx = 0;
        segment_idx = 0;

        /* 変換対象外文節の変換結果も含めて結果を作成 */
        for (i = 0; i < segment_num; i++) {
            if (i < (focus_seg_pos - 1)) {
                nj_memcpy((NJ_UINT8 *)&(results[i]), (NJ_UINT8 *)&(ext_conv_info->pre_results_tmp[pre_result_idx]), sizeof(NJ_RESULT));

                ext_conv_info->result_states[i] = result_states_tmp[pre_result_idx];

                pre_result_idx++;
            } else if (i < ((focus_seg_pos - 1) + ret)) {
                nj_memcpy((NJ_UINT8 *)&(results[i]), (NJ_UINT8 *)&(ext_conv_info->results_tmp[segment_idx]), sizeof(NJ_RESULT));

                if (segment_idx == 0) {
                    ext_conv_info->result_states[i] = NJ_SELECT_STATUS_PREFIX_NORMAL;
                    /* 仮確定処理結果の出力idxを更新 */
                    pre_result_idx = analyze_seg_idx_upper_limit;
                }
                segment_idx++;
            } else {
                nj_memcpy((NJ_UINT8 *)&(results[i]), (NJ_UINT8 *)&(ext_conv_info->pre_results_tmp[pre_result_idx]), sizeof(NJ_RESULT));

                ext_conv_info->result_states[i] = result_states_tmp[pre_result_idx];

                pre_result_idx++;
            }
        }

        /* 文節区切り位置を格納 */
        ret = njc_set_devide_positions(ext_conv_info, results, segment_num);
    }

    return segment_num;
}


/**
 * 通常候補仮確定情報設定API
 *
 * 通常候補仮確定変換結果を変換結果格納バッファに設定する
 *
 * @param[in,out]    iwnn             解析情報クラス
 * @param[in]        target_seg_pos   対象文節位置
 * @param[in]        tentative_result 仮確定変換結果
 * @param[in,out]    results          変換結果格納バッファ
 * @param[in,out]    ext_conv_info    かな漢字変換拡張情報
 *
 * @retval =0 成功
 * @retval <0 エラー
 */
NJ_EXTERN NJ_INT16 njx_set_tentative_result(NJ_CLASS *iwnn, NJ_UINT8 target_seg_pos, NJ_RESULT *tentative_result, NJ_RESULT *results, NJ_EXT_CONV_INFO *ext_conv_info) {
    NJ_UINT16       len;                                         /* 候補文字列長(全文節) */
    NJ_UINT16       hyouki_len;                                  /* 候補文字列長 */
    NJ_UINT8        i;


    /*
     * 引数チェック
     */

    if (iwnn == NULL) {
        /* 第一引数(iwnn)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_TENTATIVE_RESULT, NJ_ERR_PARAM_ENV_NULL);
    }

    if (ext_conv_info == NULL) {
        /* かな漢字変換拡張情報(ext_conv_info)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_TENTATIVE_RESULT, NJ_ERR_PARAM_EXT_CONV_INFO_NULL);
    }

    if (tentative_result == NULL) {
        /* 仮確定変換結果(tentative_result)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_TENTATIVE_RESULT, NJ_ERR_PARAM_TENTATIVE_RESULT_NULL);
    }

    if (results == NULL) {
        /* 変換結果格納バッファ(results)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_TENTATIVE_RESULT, NJ_ERR_PARAM_RESULT_NULL);
    }

    if ((target_seg_pos == 0) || (target_seg_pos > (ext_conv_info->devide_pos_num + 1))) {
        /* 対象文節位置が0または文節数より大きい値の場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_TENTATIVE_RESULT, NJ_ERR_PARAM_SEG_POS);
    }

    /* 仮確定候補の表記文字列長と全文節の表記文字列長を取得 */
    len = 0;
    hyouki_len = 0;
    for (i = 0; i < (ext_conv_info->devide_pos_num + 1); i++) {
        if (i == (target_seg_pos - 1)) {
            hyouki_len = NJ_GET_KLEN_FROM_STEM(&(tentative_result->word)) + NJ_GET_KLEN_FROM_FZK(&(tentative_result->word));
            len += hyouki_len;
        } else {
            len += NJ_GET_KLEN_FROM_STEM(&(results[i].word)) + NJ_GET_KLEN_FROM_FZK(&(results[i].word));
        }
    }

    if ((hyouki_len == 0) || (len > NJ_MAX_RESULT_LEN)) {
        /* 
         * 仮確定候補の表記文字列長が0か
         * 全文節の表記文字列長が最大出力文字配列要素数より大きい場合はエラー
         */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_TENTATIVE_RESULT, NJ_ERR_PARAM_KOUHO_SIZE);
    }

    /* 仮確定処理結果構造体をコピー */
    nj_memcpy((NJ_UINT8 *)&(results[(target_seg_pos - 1)]), (NJ_UINT8 *)tentative_result, sizeof(NJ_RESULT));

    /* 変換結果状態を更新 */
    ext_conv_info->result_states[(target_seg_pos - 1)] = NJ_SELECT_STATUS_PREFIX_NORMAL;

    return 0;
}


/**
 * 独自候補仮確定情報設定API
 *
 * 独自候補仮確定変換結果を変換結果格納バッファに設定する
 * ※付加情報文字列は設定不可
 *
 * @attention 独自候補表記文字列はNUL文字でターミネートされていること。
 *
 * @param[in,out]    iwnn             解析情報クラス
 * @param[in]        target_seg_pos   対象文節位置
 * @param[in]        hyouki           独自候補表記
 * @param[in]        group            独自候補品詞情報
 * @param[in,out]    results          変換結果格納バッファ
 * @param[in,out]    ext_conv_info    かな漢字変換拡張情報
 *
 * @retval =0 成功
 * @retval <0 エラー
 */
NJ_EXTERN NJ_INT16 njx_set_original_tentative_result(NJ_CLASS *iwnn, NJ_UINT8 target_seg_pos, NJ_CHAR *hyouki,
                                                     NJ_UINT32 group, NJ_RESULT *results, NJ_EXT_CONV_INFO *ext_conv_info) {
    NJ_WORD_INFO    winfo;                                       /* 単語登録情報領域 */
    NJ_CURSOR       cursor;                                      /* 辞書検索カーソル */
    NJ_DIC_SET      search_dicset;                               /* 独自候補検索用辞書セット */
    NJ_DIC_SET      *dics;                                       /* 辞書セットポインタ */
    NJ_DIC_INFO     dic_set_keep;                                /* 退避用辞書設定 */
    NJ_RESULT       result;                                      /* 独自候補検索結果 */
    NJ_INT16        ret;
    NJ_UINT16       len;                                         /* 候補文字列長(全文節) */
    NJ_UINT16       hyouki_len;                                  /* 候補文字列長 */
    NJ_CHAR         search_yomi[NJ_MAX_LEN + NJ_TERM_LEN];       /* 検索用読み文字列バッファ */
    NJ_CHAR         yomi_tmp[NJ_MAX_LEN + NJ_TERM_LEN];          /* 比較確認用読み文字列バッファ */
    NJ_CHAR         hyouki_tmp[NJ_MAX_RESULT_LEN + NJ_TERM_LEN]; /* 比較確認用表記文字列バッファ */
    NJ_INT8         learn_dic_index = (-1);                      /* 学習辞書の位置 */
    NJ_INT8         learn_uniq_dic_index = (-1);                 /* 学習辞書(uniq)の位置 */
    NJ_INT8         original_learn_dic_index = (-1);             /* 学習辞書のマウントがない場合の独自候補用学習辞書の位置 */
    NJ_UINT8        find_flg = 0;                                /* 候補が見つかったかのフラグ */
    NJ_DIC_HANDLE   learn_handle_keep = NULL;                    /* 退避用学習辞書ハンドル */
    NJ_UINT8        search_ylen;                                 /* 検索用読み文字列長 */
    NJ_UINT8        i, cnt;


    /*
     * 引数チェック
     */

    if (iwnn == NULL) {
        /* 第一引数(iwnn)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_PARAM_ENV_NULL);
    }

    if (ext_conv_info == NULL) {
        /* 変換結果格納バッファ(results)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_PARAM_EXT_CONV_INFO_NULL);
    }

    if (group > NJ_HINSI_KIGOU) {
        /* 独自候補品詞情報(group)にNJ_HINSI_KIGOUより大きい値を指定した場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_HINSI_GROUP_INVALID);
    }

    if (results == NULL) {
        /* 変換結果格納バッファ(results)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_PARAM_RESULT_NULL);
    }

    if ((target_seg_pos == 0) || (target_seg_pos > (ext_conv_info->devide_pos_num + 1))) {
        /* 対象文節位置が0または文節数より大きい値の場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_PARAM_SEG_POS);
    }

    if (hyouki == NULL) {
        /* 独自候補表記(hyouki)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_PARAM_KOUHO_NULL);
    }

    /* 独自候補の表記文字列長と全文節の表記文字列長を取得 */
    len = 0;
    hyouki_len = 0;
    for (i = 0; i < (ext_conv_info->devide_pos_num + 1); i++) {
        if (i == (target_seg_pos - 1)) {
            hyouki_len = nj_strlen(hyouki);
            len += hyouki_len;
        } else {
            len += NJ_GET_KLEN_FROM_STEM(&(results[i].word)) + NJ_GET_KLEN_FROM_FZK(&(results[i].word));
        }
    }

    if ((hyouki_len == 0) || (len > NJ_MAX_RESULT_LEN)) {
        /* 
         * 独自候補表記(hyouki)が0か
         * 全文節の表記文字列長が最大出力文字配列要素数より大きい場合はエラー
         */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_PARAM_KOUHO_SIZE);
    }

    dics = &(iwnn->dic_set);

    for (i = 0; i < NJ_MAX_DIC; i++) {
        if (dics->dic[i].handle == NULL) {
            continue;
        }
        if (NJ_GET_DIC_TYPE_EX(dics->dic[i].type, dics->dic[i].handle) == NJ_DIC_TYPE_LEARN) {
            /* iWnnの学習辞書のポインタを退避 */
            learn_handle_keep = dics->dic[i].handle;
            learn_dic_index = i;
        }
        if (NJ_GET_DIC_TYPE_EX(dics->dic[i].type, dics->dic[i].handle) == NJ_DIC_TYPE_LEARN_UNIQ) {
            /* iWnnの学習辞書(uniq)の辞書セット設定を退避 */
            njd_clear_dicinfo(&dic_set_keep);
            nj_memcpy((NJ_UINT8 *)&dic_set_keep, (NJ_UINT8 *)&(dics->dic[i]), sizeof(NJ_DIC_INFO));
            learn_uniq_dic_index = i;
        }
    }

    /* 現在設定されている文節の結果情報から読み文字列を作成 */
    search_ylen = NJ_GET_YLEN_FROM_STEM(&(results[target_seg_pos - 1].word)) + NJ_GET_YLEN_FROM_FZK(&(results[target_seg_pos - 1].word));
    if (search_ylen > NJ_MAX_LEN) {
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_PARAM_YOMI_SIZE); /*NCH*/
    }
    nj_strncpy(search_yomi, results[target_seg_pos - 1].word.yomi, search_ylen);
    search_yomi[search_ylen] = NJ_CHAR_NUL;

    /* 検索情報初期化 */
    njd_init_search_condition(&(cursor.cond));
    for (i = 0; i < NJ_MAX_DIC; i++) {
        njd_clear_dicinfo(&(search_dicset.dic[i]));
    }
    search_dicset.rHandle[NJ_MODE_TYPE_HENKAN] = NULL;
    search_dicset.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    search_dicset.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
    INIT_KEYWORD_IN_NJ_DIC_SET(&search_dicset);
    search_dicset.mode = NJ_CACHE_MODE_NONE;

    /* 一時的に学習辞書(uniq)をNULLにする */
    if (learn_uniq_dic_index >= 0) {
        dics->dic[learn_uniq_dic_index].handle = NULL;
    }

    /* 独自候補用の学習辞書を設定する */
    if (learn_dic_index >= 0) {
        /* 学習辞書がマウントされている場合 */
        dics->dic[learn_dic_index].handle = ext_conv_info->prefix_original_learn_dic_area;
        search_dicset.dic[0] = dics->dic[learn_dic_index];
    } else {
        /* 学習辞書がマウントされていない場合 */
        for (i = 0; i < NJ_MAX_DIC; i++) {
            if (dics->dic[i].handle == NULL) {
                dics->dic[i].handle = ext_conv_info->prefix_original_learn_dic_area;
                dics->dic[i].dic_freq[NJ_MODE_TYPE_HENKAN].high = NJ_DEFAULT_FREQ_DIC_LEARN_H_HIGH;
                dics->dic[i].dic_freq[NJ_MODE_TYPE_HENKAN].base = NJ_DEFAULT_FREQ_DIC_LEARN_H_BASE;
                dics->dic[i].dic_freq[NJ_MODE_TYPE_YOSOKU].high = NJ_DEFAULT_FREQ_DIC_LEARN_Y_HIGH;
                dics->dic[i].dic_freq[NJ_MODE_TYPE_YOSOKU].base = NJ_DEFAULT_FREQ_DIC_LEARN_Y_BASE;
                dics->dic[i].dic_freq[NJ_MODE_TYPE_MORPHO].high = NJ_DEFAULT_FREQ_DIC_LEARN_M_HIGH;
                dics->dic[i].dic_freq[NJ_MODE_TYPE_MORPHO].base = NJ_DEFAULT_FREQ_DIC_LEARN_M_BASE;
                original_learn_dic_index = i;
                search_dicset.dic[0] = dics->dic[original_learn_dic_index];
                break;
            }
        }
        if (original_learn_dic_index < 0) {
            /* 設定している辞書が上限の場合 */

            njd_clear_dicinfo(&dic_set_keep);
            /* 1つ目の辞書を退避する */
            nj_memcpy((NJ_UINT8 *)&dic_set_keep, (NJ_UINT8 *)&(dics->dic[0]), sizeof(NJ_DIC_INFO));

            /* 独自候補用学習辞書の辞書セットを設定 */
            njd_clear_dicinfo(&(dics->dic[0]));
            dics->dic[0].handle = ext_conv_info->prefix_original_learn_dic_area;
            dics->dic[0].dic_freq[NJ_MODE_TYPE_HENKAN].high = NJ_DEFAULT_FREQ_DIC_LEARN_H_HIGH;
            dics->dic[0].dic_freq[NJ_MODE_TYPE_HENKAN].base = NJ_DEFAULT_FREQ_DIC_LEARN_H_BASE;
            dics->dic[0].dic_freq[NJ_MODE_TYPE_YOSOKU].high = NJ_DEFAULT_FREQ_DIC_LEARN_Y_HIGH;
            dics->dic[0].dic_freq[NJ_MODE_TYPE_YOSOKU].base = NJ_DEFAULT_FREQ_DIC_LEARN_Y_BASE;
            dics->dic[0].dic_freq[NJ_MODE_TYPE_MORPHO].high = NJ_DEFAULT_FREQ_DIC_LEARN_M_HIGH;
            dics->dic[0].dic_freq[NJ_MODE_TYPE_MORPHO].base = NJ_DEFAULT_FREQ_DIC_LEARN_M_BASE;
            search_dicset.dic[0] = dics->dic[0];
        }
    }

    /* 独自候補がすでに登録済みかどうか検索する */
    /* 検索条件 設定 */
    /* 完全一致検索のときは頻度順のみ指定可能 */
    cursor.cond.operation = NJ_CUR_OP_COMP;
    cursor.cond.mode = NJ_CUR_MODE_FREQ;
    cursor.cond.ds = &search_dicset;
    cursor.cond.yomi = search_yomi;
    cursor.cond.kanji = NULL;
    cursor.cond.charset = NULL;

    /* Engine API 単語検索API */
    ret = njx_search_word(iwnn, &cursor);
    if (ret < 0) {
        /* 退避していた学習辞書のポインタを元に戻す */
        if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) { /*NCH*/
            dics->dic[learn_dic_index].handle = learn_handle_keep; /*NCH*/
        }
        /* 独自候補用学習辞書の辞書セット設定を初期化 */
        if (learn_dic_index < 0) { /*NCH*/
            if (original_learn_dic_index >= 0) { /*NCH*/
                njd_clear_dicinfo(&(dics->dic[original_learn_dic_index])); /*NCH*/
            } else {
                /* 退避した辞書セット設定を元に戻す */
                njd_clear_dicinfo(&(dics->dic[0])); /*NCH*/
                nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
            }
        }
        /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
        if (learn_uniq_dic_index >= 0) { /*NCH*/
            njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index])); /*NCH*/
            nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
        }
        return ret; /*NCH*/
    } else if (ret == 1) {
        /* 候補あり */

        for (cnt = 0; cnt < NJ_MAX_PHRASE; cnt++) {
            /* 処理結果情報初期化 */
            njc_init_result(&result);

            /* Engine API 単語取得API */
            ret = njx_get_word(iwnn, &cursor, &result);
            if (ret == 0) {
                break;
            } else if (ret < 0) {
                /* 退避していた学習辞書のポインタを元に戻す */
                if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) { /*NCH*/
                    dics->dic[learn_dic_index].handle = learn_handle_keep; /*NCH*/
                }
                /* 独自候補用学習辞書の辞書セット設定を初期化 */
                if (learn_dic_index < 0) { /*NCH*/
                    if (original_learn_dic_index >= 0) { /*NCH*/
                        njd_clear_dicinfo(&(dics->dic[original_learn_dic_index])); /*NCH*/
                    } else {
                        /* 退避した辞書セット設定を元に戻す */
                        njd_clear_dicinfo(&(dics->dic[0])); /*NCH*/
                        nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                    }
                }
                /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
                if (learn_uniq_dic_index >= 0) { /*NCH*/
                    njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index])); /*NCH*/
                    nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                }
                return ret; /*NCH*/
            }

            /* Engine API 読み文字列取得API */
            ret = njx_get_stroke(iwnn, &result, yomi_tmp, sizeof(yomi_tmp));
            if (ret < 0) {
                /* 退避していた学習辞書のポインタを元に戻す */
                if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) { /*NCH*/
                    dics->dic[learn_dic_index].handle = learn_handle_keep; /*NCH*/
                }
                /* 独自候補用学習辞書の辞書セット設定を初期化 */
                if (learn_dic_index < 0) { /*NCH*/
                    if (original_learn_dic_index >= 0) { /*NCH*/
                        njd_clear_dicinfo(&(dics->dic[original_learn_dic_index])); /*NCH*/
                    } else {
                        /* 退避した辞書セット設定を元に戻す */
                        njd_clear_dicinfo(&(dics->dic[0])); /*NCH*/
                        nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                    }
                }
                /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
                if (learn_uniq_dic_index >= 0) { /*NCH*/
                    njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index])); /*NCH*/
                    nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                }
                return ret; /*NCH*/
            }

            /* Engine API 候補文字列取得API */
            ret = njx_get_candidate(iwnn, &result, hyouki_tmp, sizeof(hyouki_tmp));
            if (ret < 0) {
                /* 退避していた学習辞書のポインタを元に戻す */
                if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) { /*NCH*/
                    dics->dic[learn_dic_index].handle = learn_handle_keep; /*NCH*/
                }
                /* 独自候補用学習辞書の辞書セット設定を初期化 */
                if (learn_dic_index < 0) { /*NCH*/
                    if (original_learn_dic_index >= 0) { /*NCH*/
                        njd_clear_dicinfo(&(dics->dic[original_learn_dic_index])); /*NCH*/
                    } else {
                        /* 退避した辞書セット設定を元に戻す */
                        njd_clear_dicinfo(&(dics->dic[0])); /*NCH*/
                        nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                    }
                }
                /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
                if (learn_uniq_dic_index >= 0) { /*NCH*/
                    njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index])); /*NCH*/
                    nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                }
                return ret; /*NCH*/
            }

            if ((nj_strcmp(search_yomi, yomi_tmp) == 0) && (nj_strcmp(hyouki, hyouki_tmp) == 0)) {
                /* 入力文字列の読みポインタを設定 */
                result.word.yomi = results[target_seg_pos - 1].word.yomi;
                /* オペレーション部を通常変換に設定 */
                result.operation_id |= NJ_OP_CONVERT;
                nj_memcpy((NJ_UINT8 *)&(results[(target_seg_pos - 1)]), (NJ_UINT8 *)&result, sizeof(NJ_RESULT));
                /* 候補が見つかった */
                find_flg = 1;
                break;
            }
        }
    }

    if (find_flg == 0) {
        /* 候補が見つかっていない */

        /* 単語登録情報構造体初期化 */
        njd_init_word_info(&winfo);

        /*  単語登録情報を作成 */
        nj_strcpy(winfo.yomi, search_yomi);
        nj_strcpy(winfo.kouho, hyouki);

        winfo.hinsi_group = (NJ_UINT8)group;
        winfo.stem.hinsi = (NJ_UINT32)group;
        winfo.stem.yomi_len = search_ylen;
        winfo.stem.kouho_len = (NJ_UINT16)nj_charlen(winfo.kouho);

        /* Engine API 単語登録API */
        ret = njx_add_word(iwnn, &winfo, ADD_WORD_DIC_TYPE_LEARN, 0);
        if (ret < 0) {
            /* 退避していた学習辞書のポインタを元に戻す */
            if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) {
                dics->dic[learn_dic_index].handle = learn_handle_keep;
            }
            /* 独自候補用学習辞書の辞書セット設定を初期化 */
            if (learn_dic_index < 0) {
                if (original_learn_dic_index >= 0) {
                    njd_clear_dicinfo(&(dics->dic[original_learn_dic_index]));
                } else {
                    /* 退避した辞書セット設定を元に戻す */
                    njd_clear_dicinfo(&(dics->dic[0]));
                    nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO));
                }
            }
            /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
            if (learn_uniq_dic_index >= 0) {
                njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index]));
                nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO));
            }
            return ret;
        }

        /* Engine API 単語検索API */
        ret = njx_search_word(iwnn, &cursor);
        if (ret < 0) {
            /* 退避していた学習辞書のポインタを元に戻す */
            if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) { /*NCH*/
                dics->dic[learn_dic_index].handle = learn_handle_keep; /*NCH*/
            }
            /* 独自候補用学習辞書の辞書セット設定を初期化 */
            if (learn_dic_index < 0) { /*NCH*/
                if (original_learn_dic_index >= 0) { /*NCH*/
                    njd_clear_dicinfo(&(dics->dic[original_learn_dic_index])); /*NCH*/
                } else {
                    /* 退避した辞書セット設定を元に戻す */
                    njd_clear_dicinfo(&(dics->dic[0])); /*NCH*/
                    nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                }
            }
            /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
            if (learn_uniq_dic_index >= 0) { /*NCH*/
                njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index])); /*NCH*/
                nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
            }
            return ret; /*NCH*/
        }

        for (cnt = 0; cnt < NJ_MAX_PHRASE; cnt++) {
            /* 処理結果情報初期化 */
            njc_init_result(&result);

            /* Engine API 単語取得API */
            ret = njx_get_word(iwnn, &cursor, &result);
            if (ret == 0) {
                break; /*NCH*/
            } else if (ret < 0) {
                /* 退避していた学習辞書のポインタを元に戻す */
                if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) { /*NCH*/
                    dics->dic[learn_dic_index].handle = learn_handle_keep; /*NCH*/
                }
                /* 独自候補用学習辞書の辞書セット設定を初期化 */
                if (learn_dic_index < 0) { /*NCH*/
                    if (original_learn_dic_index >= 0) { /*NCH*/
                        njd_clear_dicinfo(&(dics->dic[original_learn_dic_index])); /*NCH*/
                    } else {
                        /* 退避した辞書セット設定を元に戻す */
                        njd_clear_dicinfo(&(dics->dic[0])); /*NCH*/
                        nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                    }
                }
                /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
                if (learn_uniq_dic_index >= 0) { /*NCH*/
                    njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index])); /*NCH*/
                    nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                }
                return ret; /*NCH*/
            }

            /* Engine API 読み文字列取得API */
            ret = njx_get_stroke(iwnn, &result, yomi_tmp, sizeof(yomi_tmp));
            if (ret < 0) {
                /* 退避していた学習辞書のポインタを元に戻す */
                if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) { /*NCH*/
                    dics->dic[learn_dic_index].handle = learn_handle_keep; /*NCH*/
                }
                /* 独自候補用学習辞書の辞書セット設定を初期化 */
                if (learn_dic_index < 0) { /*NCH*/
                    if (original_learn_dic_index >= 0) { /*NCH*/
                        njd_clear_dicinfo(&(dics->dic[original_learn_dic_index])); /*NCH*/
                    } else {
                        /* 退避した辞書セット設定を元に戻す */
                        njd_clear_dicinfo(&(dics->dic[0])); /*NCH*/
                        nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                    }
                }
                /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
                if (learn_uniq_dic_index >= 0) { /*NCH*/
                    njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index])); /*NCH*/
                    nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                }
                return ret; /*NCH*/
            }

            /* Engine API 候補文字列取得API */
            ret = njx_get_candidate(iwnn, &result, hyouki_tmp, sizeof(hyouki_tmp));
            if (ret < 0) {
                /* 退避していた学習辞書のポインタを元に戻す */
                if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) { /*NCH*/
                    dics->dic[learn_dic_index].handle = learn_handle_keep; /*NCH*/
                }
                /* 独自候補用学習辞書の辞書セット設定を初期化 */
                if (learn_dic_index < 0) { /*NCH*/
                    if (original_learn_dic_index >= 0) { /*NCH*/
                        njd_clear_dicinfo(&(dics->dic[original_learn_dic_index])); /*NCH*/
                    } else {
                        /* 退避した辞書セット設定を元に戻す */
                        njd_clear_dicinfo(&(dics->dic[0])); /*NCH*/
                        nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                    }
                }
                /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
                if (learn_uniq_dic_index >= 0) { /*NCH*/
                    njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index])); /*NCH*/
                    nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO)); /*NCH*/
                }
                return ret; /*NCH*/
            }

            if ((nj_strcmp(search_yomi, yomi_tmp) == 0) && (nj_strcmp(hyouki, hyouki_tmp) == 0)) {
                /* 入力文字列の読みポインタを設定 */
                result.word.yomi = results[target_seg_pos - 1].word.yomi;
                /* オペレーション部を通常変換に設定 */
                result.operation_id |= NJ_OP_CONVERT;
                nj_memcpy((NJ_UINT8 *)&(results[(target_seg_pos - 1)]), (NJ_UINT8 *)&result, sizeof(NJ_RESULT));
                /* 候補が見つかった */
                find_flg = 1;
                break;
            }
        }
    }

    /* 退避していた学習辞書のポインタを元に戻す */
    if ((learn_dic_index >= 0) && (learn_handle_keep != NULL)) {
        dics->dic[learn_dic_index].handle = learn_handle_keep;
    }

    /* 独自候補用学習辞書の辞書セット設定を初期化 */
    if (learn_dic_index < 0) {
        if (original_learn_dic_index >= 0) {
            njd_clear_dicinfo(&(dics->dic[original_learn_dic_index]));
        } else {
            /* 退避した辞書セット設定を元に戻す */
            njd_clear_dicinfo(&(dics->dic[0]));
            nj_memcpy((NJ_UINT8 *)&(dics->dic[0]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO));
        }
    }

    /* 退避していた学習辞書(uniq)の辞書セット設定を元に戻す */
    if (learn_uniq_dic_index >= 0) {
        njd_clear_dicinfo(&(dics->dic[learn_uniq_dic_index]));
        nj_memcpy((NJ_UINT8 *)&(dics->dic[learn_uniq_dic_index]), (NJ_UINT8 *)&dic_set_keep, sizeof(NJ_DIC_INFO));
    }

    if (find_flg == 0) {
        /* 単語登録されているはずなのでエラーを返す */
        return NJ_SET_ERR_VAL(NJ_FUNC_EXT_SET_ORIGINAL_TENTATIVE_RESULT, NJ_ERR_CANNOT_GET_WORD); /*NCH*/
    }

    /* 変換結果状態を更新 */
    ext_conv_info->result_states[(target_seg_pos - 1)] = NJ_SELECT_STATUS_PREFIX_ORIGINAL;

    return 0;
}


/**
 * @brief かな漢字変換拡張情報クリアAPI
 *
 * @attention 変換結果格納バッファは、NJ_MAX_PHRASE分の領域を呼出元で用意すること。
 *
 * @param[in,out]    iwnn             解析情報クラス
 * @param[in,out]    results          変換結果格納バッファ
 * @param[in,out]    ext_conv_info    かな漢字変換拡張情報
 *
 * @retval =0 成功
 * @retval <0 エラー
 *
 */
NJ_EXTERN NJ_INT16 njx_clear_ext_info(NJ_CLASS *iwnn, NJ_RESULT *results, NJ_EXT_CONV_INFO *ext_conv_info) {
    NJ_INT16 ret;
    NJ_UINT8 i;


    /*
     * 引数チェック
     */

    if (iwnn == NULL) {
        /* 第一引数(iwnn)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_CLEAR_EXT_INFO, NJ_ERR_PARAM_ENV_NULL);
    }

    if (results == NULL) {
        /* 変換結果格納バッファ(results)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_CLEAR_EXT_INFO, NJ_ERR_PARAM_RESULT_NULL);
    }

    if (ext_conv_info == NULL) {
        /* かな漢字変換拡張情報(ext_conv_info)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_CLEAR_EXT_INFO, NJ_ERR_PARAM_EXT_CONV_INFO_NULL);
    }

    /* 変換結果格納バッファを初期化する */
    for (i = 0; i < NJ_MAX_PHRASE; i++) {
        njc_init_result(&(results[i]));
    }

    /* かな漢字変換拡張情報を初期化する */
    njc_init_ext_conv_info(ext_conv_info);

    /* 独自候補用学習辞書フォーマットを初期化する */
    ret = njx_create_dic(iwnn, ext_conv_info->prefix_original_learn_dic_area, 2, NJ_PREFIX_ORIGINAL_LEARN_DIC_SIZE);
    if (ret < 0) {
        return ret; /*NCH*/
    }

    return 0;
};


/**
 * 全候補取得API
 *
 * @param[in,out] iwnn       解析情報クラス
 * @param[in]     target       njx_convで返された処理結果のうち、全候補取得対象文節位置の処理結果
 * @param[in]     candidate_no 全候補候補番号(0 origin)
 * @param[out]    result       全候補結果格納バッファ(１候補分の領域を呼出元で用意すること)
 *
 * @retval >=0  全候補の候補数（０：候補なし）
 * @retval <0   異常終了
 */
NJ_EXTERN NJ_INT16 njx_zenkouho(NJ_CLASS *iwnn, NJ_RESULT *target, NJ_UINT16 candidate_no,
                                NJ_RESULT *result) {

    NJ_INT16 ret;


    /*
     * 引数チェックは、njc_zenkouho()で実施する
     */

    /*
     * 第1引数(iwnn)がNULLであれば、異常とする。
     */
    if (iwnn == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_ZENKOUHO, NJ_ERR_PARAM_ENV_NULL);
    }

    /*
     * 変換モードが初期状態もしくは形態素解析中であれば、異常とする。
     */
    if ((iwnn->njc_mode == NJC_MODE_NOT_CONVERTED) || (iwnn->njc_mode == NJC_MODE_MORPHO)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_ZENKOUHO, NJ_ERR_NOT_CONVERTED);
    }
    /*
     * 変換モードが変換中であり、targetがNULLであれば、異常とする。
     */
    if ((iwnn->njc_mode == NJC_MODE_CONVERTED) && (target == NULL)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_ZENKOUHO, NJ_ERR_NO_CANDIDATE_LIST);
    }

    /* 変換部出力結果以外はエラーとする */
    if ((target != NULL) && (NJ_GET_RESULT_OP(target->operation_id) != NJ_OP_CONVERT)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_ZENKOUHO, NJ_ERR_INVALID_RESULT);
    }


    /* 同表記バッファ初期化 */
    nje_clear_homonym_buf(iwnn);

    /*
     * 全候補取得実行
     */
    iwnn->njc_mode = NJC_MODE_ZENKOUHO; /* 2:全候補中 */

    ret = njc_zenkouho(iwnn, target, candidate_no, result, 1);

    if (ret < 0) {
        /* エラー発生時は、変換モードを強制的に未変換にする */
        iwnn->njc_mode = NJC_MODE_NOT_CONVERTED;        /* 0:初期状態 */
    }
    return ret;
}


/**
 * 無変換候補取得API
 *
 * 無変換候補を取得する。
 *
 * @param[in,out] iwnn  解析情報クラス
 * @param[in] yomi      読み文字列
 * @param[out] result   変換結果バッファ
 *
 * @retval 1 取得成功
 * @retval <0 エラー
 */
NJ_EXTERN NJ_INT16 njx_get_stroke_word(NJ_CLASS *iwnn, NJ_CHAR *yomi, NJ_RESULT *result) {
    NJ_VOID * backup_phase1_filter = NULL;
    NJ_VOID * backup_phase2_filter = NULL;
    NJ_VOID * backup_phase3_filter = NULL;
    NJ_INT16 ret;
    NJ_UINT16 i;


    if (iwnn == NULL) {
        /* 第1引数(iwnn)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_STROKE_WORD, NJ_ERR_PARAM_ENV_NULL);
    }

    if (yomi == NULL) {
        /* 第2引数(yomi)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_STROKE_WORD, NJ_ERR_PARAM_YOMI_NULL);
    }

    if (result == NULL) {
        /* 第3引数(result)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_STROKE_WORD, NJ_ERR_PARAM_RESULT_NULL);
    }


    /*
     * 変換用辞書セット構造体の作成
     */
    iwnn->tmp_dic_set.rHandle[NJ_MODE_TYPE_HENKAN] = iwnn->dic_set.rHandle[NJ_MODE_TYPE_HENKAN];
    iwnn->tmp_dic_set.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    iwnn->tmp_dic_set.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
    INIT_KEYWORD_IN_NJ_DIC_SET(&(iwnn->tmp_dic_set));
    iwnn->tmp_dic_set.mode = NJ_CACHE_MODE_NONE;

    /*
     * 使用辞書のフィルタリングを行う
     */
    for (i = 0; i < NJ_MAX_DIC; i++) {
        njd_clear_dicinfo(&(iwnn->tmp_dic_set.dic[i]));
        if (iwnn->dic_set.dic[i].handle != NULL) {
            if (iwnn->dic_set.dic[i].dic_freq[NJ_MODE_TYPE_HENKAN].high >=
                iwnn->dic_set.dic[i].dic_freq[NJ_MODE_TYPE_HENKAN].base ) {
                /* 使用辞書のみを設定する */
                njd_copy_dicinfo(&(iwnn->tmp_dic_set.dic[i]), &(iwnn->dic_set.dic[i]), NJ_MODE_TYPE_HENKAN);
            }
        }
    }

    backup_phase3_filter = iwnn->option_data.phase3_filter;
    backup_phase2_filter = iwnn->option_data.phase2_filter;
    backup_phase1_filter = iwnn->option_data.phase1_filter;

    /* 無変換確定用の辞書引きフィルタリング関数を設定 */
    iwnn->option_data.phase3_filter = NULL;
    iwnn->option_data.phase2_filter = NULL;
    iwnn->option_data.phase1_filter = (NJ_VOID*)njc_stroke_filter;

    /* 同表記バッファ初期化 */
    nje_clear_homonym_buf(iwnn);

    /*
     * 変換実行
     */
    iwnn->njc_mode = NJC_MODE_CONVERTED;        /* 1:変換中 */

    /* 解析文節数を1にして単文節変換を行う*/
    ret = njc_conv(iwnn, &(iwnn->tmp_dic_set), yomi, 1, 0, result, 0);

    if (ret < 0) {
        iwnn->njc_mode = NJC_MODE_NOT_CONVERTED;        /* 0:初期状態 */
    }

    /* フィルタリング関数をリストアする */
    iwnn->option_data.phase3_filter = (NJ_VOID*)backup_phase3_filter;
    iwnn->option_data.phase2_filter = (NJ_VOID*)backup_phase2_filter;
    iwnn->option_data.phase1_filter = (NJ_VOID*)backup_phase1_filter;

    return ret;
}


/**
 * 活用形変形API
 *
 * 入力された文節情報を、指定された活用タイプの活用形に変形する。
 *
 * @param[in]   iwnn        解析情報クラス
 * @param[in]   type        活用タイプ
 * @param[in]   clause_in   入力文節情報
 * @param[out]  clause_out  変形後文節情報
 *
 * @retval   1  活用形変形成功
 * @retval   0  活用形変形候補無し
 * @retval  <0  エラー
 */
NJ_INT32 njx_fzk_conv(NJ_CLASS *iwnn, NJ_UINT32 type, NJ_WORD_INFO *clause_in, NJ_WORD_INFO *clause_out) {
    NJ_UINT8 *conj_data;
    NJ_INT32 ret;
    NJ_UINT32 con_type;
    NJ_INT32  conj_cnt;
    NJ_UINT32 id;


    /* パラメーターチェック */
    if (iwnn == NULL) {
        /* 第一引数(iwnn)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_FZK_CONV, NJ_ERR_PARAM_ENV_NULL);
    }
    if (clause_in == NULL) {
        /* 第三引数(clause_in)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_FZK_CONV, NJ_ERR_PARAM_NULL);
    }
    if (clause_out == NULL) {
        /* 第四引数(clause_out)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_FZK_CONV, NJ_ERR_PARAM_NULL);
    }

    /* 入力文節情報チェック */
    if (clause_in->hinsi_group != NJ_HINSI_DETAIL) {
        /* clause_in->hinsi_groupがNJ_HINSI_DETAIL以外の場合は活用形変形候補無しとする */
        return 0;
    }

    /* 活用形変形データチェック */
    if (iwnn->option_data.conjugation_data == NULL) {
        /*
         * オプション構造体の活用形変形データ
         * (iwnn->option_data.conjugation_data)がNULLの場合はエラー
         */
        return NJ_SET_ERR_VAL(NJ_FUNC_FZK_CONV, NJ_ERR_CONJ_DATA_NULL);
    }

    conj_data = (NJ_UINT8 *)iwnn->option_data.conjugation_data;
    conj_cnt = CONJ_GET_CONV_NUM(conj_data);
    /* 識別子チェック */
    id = NJ_INT32_READ(conj_data);
    if (id != NJ_FZK_CONJ_IDENTIFIER) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJD_CHECK_DIC, NJ_ERR_CONJ_DATA_INVALID);
    }
    /* 最大活用形定義より小さいデータの場合 */
    if (conj_cnt < NJ_MAX_CONJ_TYPE) {
        /* 活用形変形データ不正エラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_FZK_CONV, NJ_ERR_CONJ_DATA_INVALID);
    }
    if ((type < NJ_CONJ_TYPE_BASIC) || (type > (NJ_UINT32)conj_cnt)) {
        /* 第二引数(type)が範囲外の場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_FZK_CONV, NJ_ERR_PARAM_VALUE_INVALID);
    }

    /* 活用形変形処理 */
    ret = njc_fzk_conv_process(iwnn, type, clause_in, clause_out, &con_type);

    return ret;
}


/**
 * 活用形タイプ取得API
 *
 * 入力文節情報から活用形タイプを取得する。
 *
 * @param[in]   iwnn    解析情報クラス
 * @param[in]   clause  入力文節情報
 *
 * @retval  >=1  該当活用形タイプ
 * @retval    0  活用形タイプ無し
 * @retval   <0  エラー
 */
NJ_INT32 njx_get_conjugation_type(NJ_CLASS *iwnn, NJ_WORD_INFO *clause) {
    NJ_UINT8 *conj_data;
    NJ_WORD_INFO wk_word_info;
    NJ_INT32 conv_cnt;
    NJ_INT32 ret_type;
    NJ_INT32 ret;
    NJ_UINT32 con_type;
    NJ_UINT32 id;


    /* パラメーターチェック */
    if (iwnn == NULL) {
        /* 第一引数(iwnn)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_CONJUGATION_TYPE, NJ_ERR_PARAM_ENV_NULL);
    }
    if (clause == NULL) {
        /* 第二引数(clause)がNULLの場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_CONJUGATION_TYPE, NJ_ERR_PARAM_NULL);
    }

    /* 入力文節情報チェック */
    if (clause->hinsi_group != NJ_HINSI_DETAIL) {
        /* clause->hinsi_groupがNJ_HINSI_DETAIL以外の場合はエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_CONJUGATION_TYPE, NJ_ERR_PARAM_VALUE_INVALID);
    }

    /* 活用形変形データチェック */
    if (iwnn->option_data.conjugation_data == NULL) {
        /*
         * オプション構造体の活用形変形データ
         * (iwnn->option_data.conjugation_data)がNULLの場合はエラー
         */
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_CONJUGATION_TYPE, NJ_ERR_CONJ_DATA_NULL);
    }
    conj_data = (NJ_UINT8 *)iwnn->option_data.conjugation_data;
    conv_cnt = CONJ_GET_CONV_NUM(conj_data);
    /* 識別子チェック */
    id = NJ_INT32_READ(conj_data);
    if (id != NJ_FZK_CONJ_IDENTIFIER) {
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_CONJUGATION_TYPE, NJ_ERR_CONJ_DATA_INVALID);
    }
    /* 最大活用形パターンを超えるデータの場合 */
    if (conv_cnt < NJ_MAX_CONJ_TYPE) {
        /* 活用形変形データ不正エラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_GET_CONJUGATION_TYPE, NJ_ERR_CONJ_DATA_INVALID);
    }

    con_type = 0;

    for (ret_type = 1; ret_type <= conv_cnt; ret_type++) {
        /* 活用形変形処理 */
        ret = njc_fzk_conv_process(iwnn, ret_type, clause, &wk_word_info, &con_type);

        /* 活用形変形できた場合 */
        if (ret > 0) {
            switch (con_type) {
            case CONJ_TYPE_FZK:    /* 付属語変形タイプ */
                /* 活用形変形データを比較する */
                /* 付属語の情報を比較する */
                if (CONJ_CHK_DIFF_FZK_INF(clause, &wk_word_info)) {
                    return ret_type;
                }
                break;
            case CONJ_TYPE_JIRITSU:    /* 自立語変形タイプ */
                /* 活用形変形データを比較する */
                /* 自立語、付属語の情報を比較する */
                if ((CONJ_CHK_DIFF_STEM_INF(clause, &wk_word_info)) &&
                    (CONJ_CHK_DIFF_FZK_INF(clause, &wk_word_info))) {
                    return ret_type;
                }
                break;
            default:
                /* ここでは何も処理しない */
                break; /*NCH*/
            }
        }
    }

    /* 活用形タイプなし */
    return 0;
}


/**
 * 無変換候補取得用辞書引きフィルタリング関数
 * 
 * @param[in] iwnn      解析情報クラス
 * @param[in] message   フィルターメッセージ
 *
 * @retval 1 使用
 * @retval 0 未使用
 *
 */
static NJ_INT16 njc_stroke_filter(NJ_CLASS * iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    NJ_INT16 ret;


    ret = 1;

    if (nj_strncmp(message->string, message->condition->yomi, message->string_len) != 0) {
        ret = 0;
    }

    return ret;
}


/**
 * 活用形変形処理関数
 *
 * 入力された文節情報を、指定された活用タイプの活用形に変形する。
 *
 * @param[in]   iwnn        解析情報クラス
 * @param[in]   type        活用タイプ
 * @param[in]   info_in     入力文節情報
 * @param[out]  info_out    変形後文節情報
 * @param[out]  con_type    活用形変形タイプ
 *
 * @retval   1  活用形変形成功
 * @retval   0  活用形変形候補無し
 */
static NJ_INT32 njc_fzk_conv_process(NJ_CLASS *iwnn, NJ_UINT32 type,
                                     NJ_WORD_INFO *info_in, NJ_WORD_INFO *info_out, NJ_UINT32 *con_type) {
    NJ_UINT8 *conj_data;
    NJ_CHAR *new_fzk, *new_yomi, *new_kouho;
    NJ_INT32 stem_bpos;
    NJ_INT32 fzk_fpos, fzk_bpos;
    NJ_INT32 search_num, cnt;
    NJ_UINT32 wk_type;
    NJ_INT32 pos_data;
    NJ_INT16 i;
    NJ_INT16 conj_type = 0;
    NJ_INT16 fpos_no, bpos_no;
    NJ_UINT8 search_len, new_yomi_len, new_kouho_len, new_fzk_len;



    /* 入力文節情報を変形後文節情報に設定 */
    nj_memcpy((NJ_UINT8 *)info_out, (NJ_UINT8 *)info_in, sizeof(NJ_WORD_INFO));

    /* 自立語後品詞を取得 */
    stem_bpos = (info_in->stem.hinsi & 0x0000FFFF);

    /* 付属語前品詞を取得 */
    fzk_fpos = ((info_in->fzk.hinsi & 0xFFFF0000) >> 16);

    /* 付属語後品詞を取得 */
    fzk_bpos = (info_in->fzk.hinsi & 0x0000FFFF);

    /* 活用形変形データ先頭を取得 */
    conj_data = (NJ_UINT8 *)iwnn->option_data.conjugation_data;
    *con_type = 0;
    wk_type = type - 1;
    /* 変換未使用 */
    fpos_no = CONJ_GET_FPOS_UNUSED_NO(conj_data);
    bpos_no = CONJ_GET_BPOS_UNUSED_NO(conj_data);

    /* 自立語後品詞と付属語前品詞がいずれも「変換未使用」の場合 */
    if ((stem_bpos == bpos_no) && (fzk_fpos == fpos_no)) {
        /* 付属語後品詞を設定 */
        pos_data = fzk_bpos;
    } else {
        /* 自立語後品詞を設定 */
        pos_data = stem_bpos;
    }

    /* 活用形変形タイプ判定 */
    conj_type = CONJ_GET_CONV_TYPE(conj_data, pos_data);
    switch (conj_type) {
    case CONJ_TYPE_NONE:    /* 活用形変形候補無し */
        /* 活用形変形候補なしで返す */
        return 0;

    case CONJ_TYPE_FZK:    /* 付属語変形タイプ */
        if (IS_CONJ_AF_EACH_OFFSET_TYPE1(conj_data, stem_bpos, wk_type)) {
            /*
             * 活用形変形パターンタイプが存在する場合、
             * 付属語情報(読み文字列情報、候補文字列情報、品詞情報)を更新する。
             */
            if (IS_CONJ_AF_EACH_OFFSET_TYPE1_NO_FZK(conj_data, stem_bpos, wk_type)) {
                new_fzk = (NJ_CHAR*)CONJ_GET_YOMI_TYPE1(conj_data, stem_bpos, wk_type);
            } else {
                new_fzk = NULL;
            }
            new_fzk_len = (CONJ_GET_YOMI_LEN_TYPE1(conj_data, stem_bpos, wk_type) / sizeof(NJ_CHAR));
            if ((info_in->stem.yomi_len + new_fzk_len > NJ_MAX_LEN) ||
                (info_in->stem.kouho_len + new_fzk_len > NJ_MAX_RESULT_LEN)) {
                /* 活用形変形候補なしで返す */
                return 0;
            }

            /* 付属語情報を設定 */
            info_out->fzk.hinsi = CONJ_GET_NEW_FZK_HINSI_TYPE1(conj_data, stem_bpos, wk_type);

            /* 付属語前品詞を取得 */
            fzk_fpos = ((info_out->fzk.hinsi & 0xFFFF0000) >> 16);

            /* 付属語後品詞を取得 */
            fzk_bpos = (info_out->fzk.hinsi & 0x0000FFFF);

            /* 自立語後品詞と付属語前品詞がいずれも「変換未使用」の場合 */
            if ((fzk_fpos == fpos_no) && (fzk_bpos == bpos_no)) {
                info_out->yomi[info_in->stem.yomi_len + new_fzk_len] = NJ_CHAR_NUL;
                info_out->kouho[info_in->stem.kouho_len + new_fzk_len] = NJ_CHAR_NUL;
                info_out->fzk.yomi_len = new_fzk_len;
                info_out->fzk.kouho_len = new_fzk_len;
                info_out->fzk.hinsi = 0x00000000;
                *con_type = conj_type;
            } else {
                if (new_fzk != NULL) {
                    nj_strncpy(&(info_out->yomi[info_in->stem.yomi_len]), new_fzk, new_fzk_len);
                    nj_strncpy(&(info_out->kouho[info_in->stem.kouho_len]), new_fzk, new_fzk_len);
                }
                info_out->yomi[info_in->stem.yomi_len + new_fzk_len] = NJ_CHAR_NUL;
                info_out->kouho[info_in->stem.kouho_len + new_fzk_len] = NJ_CHAR_NUL;
                info_out->fzk.yomi_len = new_fzk_len;
                info_out->fzk.kouho_len = new_fzk_len;
                *con_type = conj_type;
            }
            return 1;

        } else {
            /*
             * 活用形変形パターンタイプが存在しない場合、
             * 活用形変形候補無しで返す。
             */
            return 0;
        }

    case CONJ_TYPE_JIRITSU:    /* 自立語変形タイプ */
        /* 検索データ数を取得 */
        search_num = CONJ_GET_SEARCH_NUM(conj_data, stem_bpos);
        search_len = 0;
        for (cnt = 0; cnt < search_num; cnt++) {
            search_len = CONJ_GET_SEARCH_DATA_LEN(conj_data, stem_bpos, cnt) / sizeof(NJ_CHAR);
            for (i = 0; i < search_len; i++) {
                if (!NJ_CHAR_IS_EQUAL(((info_in->kouho) + (info_in->stem.kouho_len) - search_len + i),
                                      (NJ_CHAR*)CONJ_GET_SEARCH_DATA(conj_data, stem_bpos, cnt) + i)) {
                    break;
                }
            }
            if (i == search_len) {
                break;
            }
        }
        /* 最後まで一致しなかった場合 */
        if (cnt >= search_num) {
            /* 活用形変形無しで返す */
            return 0; /*NCH*/
        }

        /* 読み文字列を更新 */
        new_yomi = (NJ_CHAR*)(CONJ_GET_YOMI_TYPE2(conj_data, stem_bpos, cnt, wk_type));
        new_yomi_len = (CONJ_GET_YOMI_LEN_TYPE2(conj_data, stem_bpos, cnt, wk_type) / sizeof(NJ_CHAR));
        if (new_yomi_len > NJ_MAX_LEN) {
            /* 活用形変形無しで返す */
            return 0;
        }
        nj_strncpy(&(info_out->yomi[info_in->stem.kouho_len - search_len]), new_yomi, new_yomi_len);
        info_out->yomi[(info_in->stem.kouho_len - search_len) + new_yomi_len] = NJ_CHAR_NUL;

        /* 候補文字列を更新 */
        new_kouho = (NJ_CHAR*)CONJ_GET_KOUHO(conj_data, stem_bpos, cnt, wk_type);
        new_kouho_len = (CONJ_GET_KOUHO_LEN(conj_data, stem_bpos, cnt, wk_type) / sizeof(NJ_CHAR));
        if (new_kouho_len > NJ_MAX_LEN) {
            /* 活用形変形無しで返す */
            return 0;
        }
        nj_strncpy(&(info_out->kouho[info_in->stem.kouho_len - search_len]), new_kouho, new_kouho_len);
        info_out->kouho[(info_in->stem.kouho_len - search_len) + new_kouho_len] = NJ_CHAR_NUL;

        /* 付属語情報を設定 */
        info_out->fzk.hinsi = CONJ_GET_NEW_FZK_HINSI_TYPE2(conj_data, stem_bpos, cnt, wk_type);

        /* 付属語前品詞を取得 */
        fzk_fpos = ((info_out->fzk.hinsi & 0xFFFF0000) >> 16);

        /* 付属語後品詞を取得 */
        fzk_bpos = (info_out->fzk.hinsi & 0x0000FFFF);

        /* 自立語後品詞と付属語前品詞がいずれも「変換未使用」の場合 */
        if ((fzk_fpos == fpos_no) && (fzk_bpos == bpos_no)) {
            /* 文字列長・品詞 */
            info_out->stem.yomi_len = new_yomi_len;
            info_out->stem.kouho_len = new_kouho_len;
            info_out->stem.hinsi = CONJ_GET_NEW_STEM_HINSI(conj_data, stem_bpos, cnt, wk_type);
            info_out->fzk.yomi_len = 0;
            info_out->fzk.kouho_len = 0;
            info_out->fzk.hinsi = 0x00000000;
            *con_type = conj_type;
        } else {
            /* 文字列長・品詞 */
            new_fzk_len = (NJ_UINT8)(CONJ_GET_NEW_FZK_LEN(conj_data, stem_bpos, cnt, wk_type) / sizeof(NJ_CHAR));
            info_out->stem.yomi_len = new_yomi_len - new_fzk_len;
            info_out->stem.kouho_len = new_kouho_len - new_fzk_len;
            info_out->stem.hinsi = CONJ_GET_NEW_STEM_HINSI(conj_data, stem_bpos, cnt, wk_type);
            info_out->fzk.yomi_len = new_fzk_len;
            info_out->fzk.kouho_len = new_fzk_len;
            *con_type = conj_type;
        }

        /* 活用形変形成功で返す */
        return 1;

    default:    /* 上記以外の場合 */
        /* 何もしない */
        break; /*NCH*/
    }

    /* 活用形変形候補無しで返す */
    return 0;    /* NCH */
}


/**
 * @brief
 *   付属語解析API
 *
 * @param[in]     iwnn       解析情報クラス
 * @param[in]     clause     付属語解析対象文節(NJ_RESULT*)
 * @param[in,out] fzks       付属語解析バッファ
 * @param[out]    fzk_result 付属語パターン
 *
 * @retval 0   正常終了(解析未実施)
 * @retval 1   正常終了(解析実施)
 * @retval <0  エラー
 *            - @c NJ_ERR_PARAM_ENV_NULL    解析情報クラスに NULL が指定された
 *            - @c NJ_ERR_PARAM_RESULT_NULL 付属語解析対象文節に NULL が指定された
 *            - @c NJ_ERR_PARAM_FZK_NULL    付属語解析バッファまたは付属語パターンに NULL が指定された
 *            - @c NJ_ERR_INVALID_RESULT    形態素解析結果以外の付属語解析対象文節が @a clause に渡された
 *            - その他のエラーコード        内部エラー
 *
 */
NJ_INT16 njx_fzk_split_word(NJ_CLASS *iwnn, NJ_RESULT *clause, NJ_FZK_BUF *fzks, NJ_FZK_PATTERN **fzk_result) {
    NJ_CURSOR   cur;
    NJ_RESULT   result;
    NJ_FZK_WORD *fzkinfo;
    NJ_CHAR     str[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
    NJ_CHAR     fzk_str[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
    NJ_CHAR     *pfzk_str = NULL;
    NJ_UINT16   target_len = 0;
    NJ_INT16    n, ret;
    NJ_UINT8    exit_flag, add_flag;
    NJ_UINT8    len, start;


    /* パラメータチェック */
    if (iwnn == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_ERR_PARAM_ENV_NULL);
    }
    if ((fzks == NULL) || (fzk_result == NULL)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_ERR_PARAM_FZK_NULL);
    }
    if ((fzks->status != FZK_SPLIT_INIT) && (clause == NULL)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_ERR_PARAM_RESULT_NULL);
    }

    if (clause != NULL) {
        /* 初回呼び出し時 */

        /* 許容しない処理結果の場合、エラーとする */
        if (((NJ_GET_RESULT_OP(clause->operation_id) == NJ_OP_ANALYZE) &&
             ((NJ_GET_RESULT_FUNC(clause->operation_id) == NJ_FUNC_CONVERT_MULTIPLE) ||
              (NJ_GET_RESULT_FUNC(clause->operation_id) == NJ_FUNC_CONVERT_SINGLE)))
            ) {
            return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_ERR_INVALID_RESULT);
        }
        
        /* 解析用ワークエリアを初期化する */
        njc_init_fzk_buf(fzks, clause);

        fzks->yomi_len = NJ_GET_YLEN_FROM_FZK(&(clause->word));
        if ( fzks->yomi_len == 0 ) {
            /* 付属語が存在しない場合は、解析用ワークエリアを初期化後、正常終了 */
            return 0;
        }

        if ( fzks->yomi_len > NJ_FZK_MAX_LEN ) {
            /* 付属語の長さが長すぎる場合、解析用ワークエリアを初期化後、エラー */
            /* 正常に動作している限りは発生しない */
            return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_ERR_FZK_TOO_LONG);
        }

        /* 付属語部分の文字列をワークエリアにコピー */
        nj_strncpy( fzks->yomi, (clause->word.yomi + NJ_GET_YLEN_FROM_STEM(&(clause->word))), fzks->yomi_len );
        fzks->yomi[fzks->yomi_len] = NJ_CHAR_NUL;

        if (iwnn->njc_mode != NJC_MODE_MORPHO) {
            /* 付属語部分の表記文字列を取得 */
            ret = njx_get_candidate(iwnn, clause, str, sizeof(str));
            if (ret < 0) {
                return ret;
            }
            pfzk_str = &str[NJ_GET_KLEN_FROM_STEM(&(clause->word))];
        }

        /* 辞書セットの取得 */
        njc_set_fzk_dics(&(iwnn->dic_set), &(fzks->fds));
        fzks->rule = fzks->fds.rHandle[NJ_MODE_TYPE_HENKAN];

        /* 品詞情報の取得 */
        njd_r_get_count(fzks->rule, &(fzks->max_posL), &(fzks->max_posR));

        /* 辞書検索カーソルの検索条件(読み以外)を設定 */
        njd_init_search_condition(&(cur.cond));
        cur.cond.operation = (iwnn->njc_mode != NJC_MODE_MORPHO) ? NJ_CUR_OP_COMP : NJ_CUR_OP_REV;
        cur.cond.mode      = NJ_CUR_MODE_FREQ;
        cur.cond.ds        = &(fzks->fds);

        /* 読み文字列の先頭から末尾まで解析する */
        for (start = 0; start < fzks->yomi_len; ) {
            cur.cond.yomi = fzks->yomi + start;
            /* 読み文字列長を 1～（読み文字列末尾までの長さ）まで変更しながら、一致する付属語を探す */
            for (len = (start + 1); len <= fzks->yomi_len; len++) {
                cur.cond.ylen = len - start;

                n = njd_search_word(iwnn, &cur, 1, &exit_flag);
                if (n == 0) {
                    /* 単語が見つからなければ、長さを変更して探索を続ける */
                    if (exit_flag == 1) {
                        /* 前方一致候補も存在しないので、これ以上長さを変更しながら検索しても意味なし */
                        break;
                    }
                    continue;
                } else if (n < 0) {
                    /* 単語検索処理で異常発生 */
                    return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_GET_ERR_CODE(n)); /*NCH_FB*/
                }

                /* 単語が見つかれば、接続可能なパターンにくっ付けて新しいパターンを登録 */
                while ((ret = njd_get_word(iwnn, &cur, &result, 1)) > 0) {
                    add_flag = 0;
                    for ( n = -1; ( n = (NJ_INT16)njc_get_next_fzkpat(fzks, n, start) ) >= 0; ) {
                        fzkinfo = NULL;
                        if (!njc_connect(fzks, fzks->fzkpat[n].fzk, &result.word)) {
                            continue;
                        }

                        if (iwnn->njc_mode != NJC_MODE_MORPHO) {
                            ret = njd_b_get_candidate(&result.word, fzk_str, sizeof(fzk_str));
                            if (ret < 0) {
                                return ret; /*NCH*/
                            }
                            if (nj_strncmp(pfzk_str, fzk_str, ret) != 0) {
                                continue;
                            }
                            target_len = ret;
                        }

                        if (!add_flag) {
                            /* まだ付属語が登録されていなければ、バッファに登録する */
                            if (fzks->fzks_next >= NJ_FZK_BUF_MAX_WORD_NUM) {
                                /* 付属語バッファが満杯になっている場合は、途中で終了 */
                                ret = njc_fzk_get_next_pattern(fzks, fzk_result);
                                return ret;
                            }
                            fzkinfo       = &(fzks->fzks[fzks->fzks_next]);
                            fzkinfo->word = result.word;
                            fzks->fzks_next++;
                            add_flag = 1;
                        }

                        /* 接続可能なパターン (fzkpat[n]) にくっ付ける新しいパターンを登録 */
                        if (fzkinfo != NULL) {
                            if (njc_push_fzkpat(fzks, fzkinfo, &(fzks->fzkpat[n]), len) < 0) {
                                /* 付属語パターンが多すぎる場合、途中で終了 */
                                ret = njc_fzk_get_next_pattern(fzks, fzk_result);
                                return ret;
                            }
                        }
                    }
                }
            }
            start += NJ_CHAR_LEN(cur.cond.yomi);
            if (iwnn->njc_mode != NJC_MODE_MORPHO) {
                pfzk_str += target_len;
                target_len = 0;
            }
        }
    } else {
        /* clause == NULL */
    }

    /* 付属語解析パターンを取得し、返却する */
    ret = njc_fzk_get_next_pattern(fzks, fzk_result);

    return ret;
}


/**
 * @brief
 *   付属語情報取得API
 *
 * @param[in] iwnn         解析情報クラス
 * @param[in] fzks         付属語解析バッファ
 * @param[in] fzk_pattern  付属語パターン
 * @param[in] index        付属語ID（0～NJ_FZK_MAX_LEN-1）
 * @param[out] fzk_word    付属語情報
 *
 * @retval 1 付属語情報継続あり
 * @retval 0 付属語情報の終端またはエラー
 *
 */
NJ_INT16 njx_fzk_get_info(NJ_CLASS *iwnn, NJ_FZK_BUF *fzks, NJ_FZK_PATTERN *fzk_pattern, NJ_INT32 index, NJ_FZK_WORD **fzk_word) {
    NJ_FZK_PATTERN *ptr;
    NJ_INT32 i;
    NJ_INT16 ret;


    /* パラメータチェック */
    if (iwnn == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_ERR_PARAM_ENV_NULL);
    }
    if ((fzks == NULL) || (fzk_pattern == NULL) || (fzk_word == NULL)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_ERR_PARAM_FZK_NULL);
    }
    if ((index < 0) || (index >= NJ_FZK_MAX_LEN)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CONJ_NJX_FZK_SPLIT_WORD, NJ_ERR_PARAM_INDEX_INVALID);
    }

    /* 指定された番号の付属語情報までリンクを辿り、出力する */
    ptr = fzk_pattern;
    for (i = 0; i < index; i++) {
        if (ptr == NULL) {
            return 0;
        }
        ptr = ptr->prev;
    }

    /* 先頭には必ず自立語要素があるので、ptr->prev が NULL になるのは不正な状態 */
    if ((ptr == NULL) || (ptr->prev == NULL)) {
        return 0;
    }

    /* 付属語情報を取得する */
    *fzk_word = (ptr->fzk);

    if (iwnn->njc_mode == NJC_MODE_MORPHO) {
        nj_strncpy((*fzk_word)->kouho, (*fzk_word)->word.yomi, NJ_GET_YLEN_FROM_STEM(&(*fzk_word)->word));

        if (GET_LOCATION_OPERATION((*fzk_word)->word.stem.loc.status) == NJ_CUR_OP_REV) {
            ret = njd_b_get_stroke(&((*fzk_word)->word), (*fzk_word)->yomi, sizeof((*fzk_word)->yomi));
            if (ret < 0) {
                return ret; /*NCH*/
            }
        } else {
            nj_strncpy((*fzk_word)->yomi, (*fzk_word)->word.yomi, NJ_GET_YLEN_FROM_STEM(&(*fzk_word)->word));
        }
    } else {
        nj_strncpy((*fzk_word)->yomi, (*fzk_word)->word.yomi, NJ_GET_YLEN_FROM_STEM(&(*fzk_word)->word));

        ret = njd_b_get_candidate(&(*fzk_word)->word, (*fzk_word)->kouho, sizeof((*fzk_word)->kouho));
        if (ret < 0) {
            return ret; /*NCH*/
        }
    }

    return 1;
}

/**
 * @brief
 *   付属語解析バッファを完全に初期化する
 *
 * @param[out] fzkbuf 付属語解析バッファ(NJ_FZK_BUF)
 * @param[in]  clause 文節情報(mmx_split_wordの結果)
 *
 * @details
 *   付属パターン取得用カーソルもあわせて初期化する
 */
static void njc_init_fzk_buf(NJ_FZK_BUF *fzkbuf, NJ_RESULT *clause) {
    NJ_UINT8 i;


    /* 辞書セットの内容を初期化する */
    for (i = 0; i < NJ_MAX_DIC; i++) {
        njd_clear_dicinfo(&(fzkbuf->fds.dic[i]));
    }
    fzkbuf->fds.rHandle[NJ_MODE_TYPE_HENKAN] = NULL;
    fzkbuf->fds.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    fzkbuf->fds.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
    fzkbuf->fds.keyword[0] = NJ_CHAR_NUL;
    fzkbuf->fds.keyword[1] = NJ_CHAR_NUL;
    fzkbuf->fds.mode       = NJ_CACHE_MODE_NONE;

    /* 付属語バッファの内容をクリアし、先頭に自立語情報を格納する */
    nj_memcpy((NJ_UINT8*)&(fzkbuf->fzks[0].word), (NJ_UINT8*)&(clause->word), sizeof(NJ_WORD));
    fzkbuf->fzks_next    = 1;

    /* 付属語パターンバッファの内容をクリアし、先頭に自立語情報を格納する */
    fzkbuf->fzkpat[0].fzk  = &(fzkbuf->fzks[0]);
    fzkbuf->fzkpat[0].prev = NULL;
    fzkbuf->fzkpat_tail[0] = 0;
    fzkbuf->fzkpat_num     = 1;

    /* 付属語パターン取得カーソルを初期化 */
    fzkbuf->fzkpat_current = 0;

    fzkbuf->yomi[0]  = NJ_CHAR_NUL;
    fzkbuf->yomi_len = 0;
    fzkbuf->rule     = NULL;
    fzkbuf->max_posL = 0;
    fzkbuf->max_posR = 0;
    fzkbuf->status     = FZK_SPLIT_INIT;

    return;
}


/**
 * @brief
 *   辞書セットから付属語辞書のみの設定を抜き出す
 *
 * @param[in]  dics    辞書セット
 * @param[out] fzkdic  付属語辞書のみの辞書セット
 */
static void njc_set_fzk_dics(NJ_DIC_SET *dics, NJ_DIC_SET *fzkdic) {
    NJ_DIC_INFO* dicinfo;
    NJ_UINT8 i;


    for (i = 0; i < NJ_MAX_DIC; i++) {
        /* 辞書セットの中を走査し、設定されていてかつ有効な辞書のみを選ぶ */
        dicinfo = &(dics->dic[i]);
        if ((dicinfo->handle != NULL) &&
            (NJ_CHECK_USE_DIC_FREQ(dicinfo->dic_freq) != 0)) {

            /* 付属語に関連する辞書設定のみをコピーする */
            switch (NJ_GET_DIC_TYPE_EX(dicinfo->type, dicinfo->handle)) {
            case NJ_DIC_TYPE_FZK:                           /* 付属語辞書 */
            case NJ_DIC_TYPE_PROGRAM_FZK:                   /* 擬似辞書-付属語-  */
                njd_copy_dicinfo(&(fzkdic->dic[i]), dicinfo, NJ_MODE_TYPE_HENKAN);
                break;
            default:
                break;
            }
        }
    }

    /* ルール辞書設定をコピーする */
    for (i = 0; i < NJ_MODE_TYPE_MAX; i++) {
        fzkdic->rHandle[i] = dics->rHandle[i];
    }

    return;
}


/**
 * @brief
 *   付属語が品詞的に接続可能であるか調べる
 *
 * @param[in]  fzkbuf 付属語解析バッファ
 * @param[in]  fzk1   前付属語情報
 * @param[in]  fzk2   後付属語単語情報
 *
 * @retval !0  接続可能
 * @retval  0  接続不可能
 */
static NJ_INT32 njc_connect(NJ_FZK_BUF *fzkbuf, NJ_FZK_WORD *fzk1, NJ_WORD *fzk2) {
    NJ_UINT8 *condition = NULL;
    NJ_UINT16 posR, posL;


    posR = NJ_FZK_WORD_GET_POSR(fzk1);
    posL = ((fzk2->stem.info1 >> 7) & 0x01FF);

    /* 品詞番号が範囲外なら接続不可能として帰る */
    if ((posR == 0) || (posR > fzkbuf->max_posR) ||
        (posL == 0) || (posL > fzkbuf->max_posL)) {
        return 0;   /* NCH */
    }

    /* 接続情報を取得し、接続可否の結果を返す */
    njd_r_get_connect(fzkbuf->rule, posR, 0, &condition);

    posL--;
    return ((*(condition + (posL / 8)) & (0x80 >> (posL % 8))) ? 1 : 0);
}


/**
 * @brief
 *   指定した長さに一致する、次の付属語パターンのIDを取得する
 *
 * @param[in,out] fzks  付属語解析バッファ
 * @param[in]     n     現在の付属語パターン番号（先頭から走査する場合は -1 を指定）
 * @param[in]     len   付属語長
 *
 * @retval >= 0   次の付属語パターン番号
 * @retval -1     指定条件に一致する付属語パターンが見つからなかった場合
 */
static NJ_INT32 njc_get_next_fzkpat(NJ_FZK_BUF *fzks, NJ_INT32 n, NJ_UINT8 len) {
    NJ_INT32 i;


    /* 付属語パターンを先頭から走査し、指定の長さと一致するパターンを見つける */
    for (i = (n + 1); i < fzks->fzkpat_num; i++) {
        if (fzks->fzkpat_tail[i] == len) {
            return i;
        }
    }
    return (-1);
}


/**
 * @brief
 *   付属語パターンを追加する
 *
 * @param[in,out] fzkbuf  付属語解析バッファ
 * @param[in]     fzk     付属語情報
 * @param[in]     prev    前連接付属語パターン
 * @param[in]     len     全付属語長
 *
 * @retval 0  正常終了
 * @retval <0 エラー（付属語パターンバッファが FULL の場合）
 */
static NJ_INT16 njc_push_fzkpat(NJ_FZK_BUF *fzkbuf, NJ_FZK_WORD *fzk, NJ_FZK_PATTERN *prev, NJ_UINT8 len) {
    NJ_FZK_PATTERN *fzkpat;


    if (fzkbuf->fzkpat_num >= NJ_FZK_BUF_MAX_PATTERN) {
        /* 付属語パターンバッファが一杯になっている場合はエラー */
        return (-1);
    }

    /* 新しい付属語パターンを追加し、前連接付属語パターンに接続する */
    fzkpat       = &(fzkbuf->fzkpat[fzkbuf->fzkpat_num]);
    fzkpat->fzk  = fzk;
    fzkpat->prev = prev;
    fzkbuf->fzkpat_tail[fzkbuf->fzkpat_num] = len;


    fzkbuf->fzkpat_num++;
    return 0;
}


/**
 * @brief
 *   付属語パターンを取得する
 *
 * @param[in,out] fzks 付属語解析バッファ
 *
 * @retval !NULL 次付属語パターン
 * @retval NULL 付属語パターン取得終了またはエラー
 *
 * @retval 0   未取得
 * @retval 1   取得
 *
 */
static NJ_INT16 njc_fzk_get_next_pattern(NJ_FZK_BUF *fzks, NJ_FZK_PATTERN **pattern) {


    while ((++fzks->fzkpat_current) < fzks->fzkpat_num) {
        if (fzks->fzkpat_tail[fzks->fzkpat_current] == fzks->yomi_len) {
            /* 該当文節の付属語長と一致する（＝解析完了）パターンがあれば、候補として出力 */
            *pattern = &(fzks->fzkpat[fzks->fzkpat_current]);
            return 1;
        }
    }

    /* 解析完了したパターンが見つからない、もしくは既に全パターンを処理している場合ば NULL */
    fzks->fzkpat_current--;
    return 0;
}


/**
 * @brief
 *   処理結果情報を完全に初期化する
 *
 * @param[in/out]  result 処理結果情報
 */
static void njc_init_result(NJ_RESULT *result) {


    njd_init_word(&(result->word));
    result->operation_id = 0;
    result->word_info = 0;

    return;
}


/**
 * @brief
 *   かな漢字変換拡張情報を初期化する
 *   (独自候補用学習辞書は初期化しない)
 *
 * @param[in/out]  ext_conv_info かな漢字変換拡張情報
 */
static void njc_init_ext_conv_info(NJ_EXT_CONV_INFO *ext_conv_info) {
    NJ_UINT8 i;


    /* かな漢字変換拡張情報(独自候補用学習辞書領域以外)の内容を初期化する */
    for (i = 0; i < NJ_MAX_PHRASE; i++) {
        njc_init_result(&(ext_conv_info->pre_results_tmp[i]));
        njc_init_result(&(ext_conv_info->results_tmp[i]));
        ext_conv_info->result_states[i] = 0;
        ext_conv_info->devide_positions[i] = 0;
    }
    ext_conv_info->devide_pos_num = 0;

    return;
}


/**
 * 文節区切り位置を格納する
 * かな漢字変換拡張情報の文節区切り位置配列や文節区切り数を予め0で初期化しておくこと
 * また、各引数のNULLチェックは呼び出し元で行っておくこと
 *
 * @param[in,out] ext_conv_info        かな漢字変換拡張情報
 * @param[in]     results              変換結果格納バッファ
 * @param[in]     segment_num          変換結果全体の文節数
 *
 * @retval >=0 設定した文節区切り位置数
 *
 */
static NJ_UINT8 njc_set_devide_positions(NJ_EXT_CONV_INFO *ext_conv_info, NJ_RESULT *results, NJ_UINT8 segment_num) {
    NJ_UINT8 i;


    if (segment_num <= 1) {
        return 0;
    }

    /* 文節区切り位置を格納 */
    ext_conv_info->devide_positions[0] = (NJ_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(results[0].word))
                                         + NJ_GET_YLEN_FROM_FZK(&(results[0].word)));
    ext_conv_info->devide_pos_num++;

    for (i = 1; i < (segment_num - 1); i++) {
        ext_conv_info->devide_positions[i] = ext_conv_info->devide_positions[(i - 1)]
                                             + (NJ_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(results[i].word))
                                             + NJ_GET_YLEN_FROM_FZK(&(results[i].word)));
        ext_conv_info->devide_pos_num++;
    }

    return ext_conv_info->devide_pos_num;
}
