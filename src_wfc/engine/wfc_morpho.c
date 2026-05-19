/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2025 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_morpho.c
 *
 *  @brief  Wnn Framework Core 形態素解析系処理
 *
 */
/***********************************************************/

#include "wfc_lib.h"
#include "wfc_common.h"


/****************************************************************************/
/*                              DEFINE定義                                  */
/****************************************************************************/


/****************************************************************************/
/*                              構造体定義                                  */
/****************************************************************************/


/****************************************************************************/
/*                          プロトタイプ宣言(内部関数宣言群)                */
/****************************************************************************/


/****************************************************************************/
/*                            公開関数                                      */
/****************************************************************************/
/**
 * @brief 形態素解析API
 *
 * <b>処理内容</b>
 *  - 引数チェック
 *  - 分かち書き処理を実行
 *
 * @param[in,out]    *wfc_class      WFC_CLASS領域のポインタ
 * @param[out]       *process_len    解析終了文字列長
 *
 * @retval    >=0    解析文節数
 * @retval    <0     エラー
 *
 * @note
 *  -
 *
 */
WFC_EXTERN WFC_INT16 wfc_split_word(WFC_UINT8 *wfc_class, WFC_UINT8 *process_len) {
    WFC_CLASS *wfc;    /* WFC_CLASS領域     */
    WFC_INT16 ret;     /* Engine API 戻り値 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (process_len == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_PROCESS_LEN);
    }

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;

    /* 動作モード設定 */
    wfc->mode = WFC_MODE_MORPHO;

    /* 候補情報初期化 */
    WFC_SET_INIT_CONVERT(&wfc->conv_info);
    wfc_com_set_init_candidate(&wfc->cand_info);

    /* 分かち書き処理を実行 */
    ret = mmx_split_word(&wfc->iwnn, wfc->input_stroke, process_len, wfc->cand_info.segment);
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_MMX_SPLIT_WORD);
    }

    /* 文節数格納 */
    wfc->cand_info.segment_cnt = ret;

    return ret;
}

/**
 * @brief 形態素解析情報取得API
 *
 * <b>処理内容</b>
 *  - 引数チェック
 *  - 形態素解析読み情報取得処理を実行
 *  - 単語登録情報取得処理を実行
 *
 * @param[in,out]    *wfc_class        WFC_CLASS領域のポインタ
 * @param[in]        phrase_index      検索結果情報のインデックス番号(文節番号)
 * @param[in]        first_cand_flg    1;指定文節の第一候補、0:第二候補以降
 * @param[out]       *candidate        候補文字列格納バッファ
 * @param[in]        cand_size         候補文字列格納バッファサイズ
 * @param[out]       *stroke           読み文字列格納バッファ
 * @param[in]        str_size          読み文字列格納バッファサイズ
 * @param[out]       *additional       付加情報文字列格納バッファ
 * @param[in]        add_size          付加情報文字列格納バッファサイズ
 * @param[out]       *word_info        単語登録情報構造体
 *
 * @retval    =1     候補あり
 * @retval    =0     候補なし
 * @retval    <0     エラー
 *
 * @note
 *  -
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_morpheme_info(WFC_UINT8 *wfc_class,
                                           WFC_UINT16 phrase_index, WFC_UINT8 first_cand_flg,
                                           WFC_UINT8 *candidate, WFC_UINT16 cand_size,
                                           WFC_UINT8 *stroke, WFC_UINT16 str_size,
                                           WFC_UINT8 *additional, WFC_UINT16 add_size,
                                           WFC_WORD_INFO *word_info) {

    WFC_CLASS    *wfc;        /* WFC_CLASS領域     */
    NJ_WORD_INFO info;        /* 単語登録情報領域  */
    NJ_RESULT    *target;     /* 対象の形態素結果  */
    WFC_INT32    ret_32;      /* Engine API 戻り値 */
    WFC_INT16    ret;         /* Engine API 戻り値 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;
    if ((phrase_index >= wfc->cand_info.segment_cnt) || (phrase_index >= NJ_MAX_PHRASE)) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
    }
    if (first_cand_flg > 1) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FLAG);
    }
    if ((candidate == NULL) && (stroke == NULL) &&
        (additional == NULL) && (word_info == NULL)) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_BUF);
    }

    /* 初期化 */
    wfc_sys_memset(&info, 0x00, sizeof(info));

    /* 形態素解析読み情報取得 */
    if (first_cand_flg == 1) {
        target = &wfc->cand_info.segment[phrase_index];
    } else {
        target = NULL;
    }
    ret = mmx_get_info(&wfc->iwnn, target, info.yomi, sizeof(info.yomi), (NJ_UINT8 *)&info.stem.yomi_len, wfc->cand_info.candidate);
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_MMX_GET_INFO);
    } else if (ret == 0) {
        wfc->cand_flg = 0;
    } else {
        wfc->cand_flg = 1;
    }

    /* 候補文字列取得 */
    ret = njx_get_candidate(&wfc->iwnn, &wfc->cand_info.segment[phrase_index], info.kouho, sizeof(info.kouho));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
    }
    if (candidate != NULL) {
        /* 外部文字コードに変更 */
        ret = wfc_com_convert_external(wfc, info.kouho, candidate, cand_size, WFC_CAPITALIZE_OFF);
        if (ret < 0) {
            return ret;
        }
    }

    if (wfc->cand_flg == 0) {
        if (target != NULL) {
            /* 単語が辞書に存在しない場合、自立後、付属語の情報を取得する
               ただし、文字配列長以外は初期値（0）のままとする */
            info.stem.kouho_len = MM_GET_STEM_LEN(&(wfc->cand_info.segment[phrase_index]));
            info.fzk.kouho_len = NJ_GET_YLEN_FROM_FZK(&(wfc->cand_info.segment[phrase_index].word));

            /* 読み文字列を表記文字列と同じにする */
            wfc_sys_nj_strcpy(info.yomi, info.kouho);
            info.stem.yomi_len = info.stem.kouho_len;
            info.fzk.yomi_len = info.fzk.kouho_len;
        } else {
            /* 第二候補以降は候補なし */
            return 0;
        }
    }

    /* 読み文字列取得 */
    if (stroke != NULL) {
        /* 外部文字コードに変更 */
        ret = wfc_com_convert_external(wfc, info.yomi, stroke, str_size, WFC_CAPITALIZE_OFF);
        if (ret < 0) {
            return ret;
        }
    }

    /* 付加情報取得 */
    if ((additional != NULL) && (wfc->cand_flg != 0)) {
        ret_32 = njx_get_additional_info(&wfc->iwnn, wfc->cand_info.candidate, (-1), info.additional, sizeof(info.additional));
        if (ret_32 < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO);
        }
        /* 外部文字コードに変更 */
        ret = wfc_com_convert_external(wfc, info.additional, additional, add_size, WFC_CAPITALIZE_OFF);
        if (ret < 0) {
            return ret;
        }
    }

    /* 単語登録情報取得 */
    if (word_info != NULL) {
        if (wfc->cand_flg != 0) {
            ret = njx_get_word_info(&wfc->iwnn, wfc->cand_info.candidate, &info);
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_WORD_INFO);
            }
        }
        /* WFC_WORD_INFO型に変換 */
        ret = wfc_com_word_info_external(wfc, &info, word_info);
        if (ret < 0) {
            return ret;
        }
    }

    return 1;
}

/**
 * @brief 形態素解析品詞グループ取得API
 *
 * <b>処理内容</b>
 *  - 引数チェック
 *  - 形態素解析読み情報取得処理を実行
 *  - 単語登録情報取得処理を実行
 *
 * @param[in,out]    *wfc_class        WFC_CLASS領域のポインタ
 * @param[in]        phrase_index      検索結果情報のインデックス番号(文節番号)
 *
 * @retval >=0 品詞グループ番号
 * @retval  <0 エラー
 */
WFC_EXTERN WFC_INT16 wfc_get_morpheme_hinsi(WFC_UINT8 *wfc_class, WFC_UINT16 phrase_index) {
    WFC_CLASS* wfc;
    WFC_INT16 ret;

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;
    if ((phrase_index >= wfc->cand_info.segment_cnt) || (phrase_index >= NJ_MAX_PHRASE)) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
    }

    /* 品詞グループ取得 */
    ret = mmx_get_hinsi(&(wfc->iwnn), &(wfc->cand_info.segment[phrase_index]));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_MMX_GET_HINSI);
    }

    return ret;
}

