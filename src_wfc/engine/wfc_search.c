/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2026 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_search.c
 *
 *  @brief  Wnn Framework Core 単語検索系処理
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
/** 単語取得 内部関数 */
static WFC_INT16 wfc_i_get_word(WFC_CLASS *wfc, WFC_INT16 s_cnt);


/****************************************************************************/
/*                            公開関数                                      */
/****************************************************************************/
/**
 * @brief 単語 検索API
 *
 * <b>処理内容</b>
 *  - 指定された読み文字列の辞書引き、および単語取得のための検索カーソルを設定する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        method        検索方法
 *                                   WFC_CUR_OP_COMP    ：正引き完全一致検索
 *                                   WFC_CUR_OP_FORE    ：正引き前方一致検索
 *                                   WFC_CUR_OP_CONNECT ：繋がり検索
 *                                   WFC_CUR_OP_COMP_REV：逆引き完全一致検索
 *                                   WFC_CUR_OP_FORE_REV：逆引き前方一致検索
 * @param[in]        order         検索順序
 *                                   WFC_CUR_MODE_FREQ：頻度順
 *                                   WFC_CUR_MODE_YOMI：読み順
 *                                   WFC_CUR_MODE_ADD ：登録順
 * @param[in]        dic_type      検索対象辞書
 *                                   WFC_CUR_DIC_TYPE_USER ：ユーザー辞書
 *                                   WFC_CUR_DIC_TYPE_LEARN：学習辞書
 *                                   WFC_CUR_DIC_TYPE_ALL  ：全ての辞書
 *
 * @retval    =1    検索条件に合致する候補あり
 * @retval    =0    検索条件に合致する候補なし
 * @retval    <0    エラー
 *
 * @attention
 *  - 本API使用前に、入力文字列 設定API(wfc_set_input)で検索対象とする読み文字列を設定してください。
 *
 */
WFC_EXTERN WFC_INT16 wfc_search_word(WFC_UINT8 *wfc_class, WFC_UINT8 method, WFC_UINT8 order, WFC_UINT8 dic_type) {
    WFC_CLASS        *wfc;            /* WFC_CLASS領域        */
    NJ_CURSOR        *cursor;         /* 辞書検索カーソル     */
    WFC_SEARCH_INFO  *search_info;    /* 検索情報             */
    WFC_DIC_SET_INFO *dicsetinfo;     /* 辞書セット情報 領域  */
    NJ_DIC_SET       dicset;          /* 一覧検索用辞書セット */
    WFC_INT16        ret;             /* Engine API 戻り値    */
    WFC_INT16        index = 0;       /* 辞書カウント用       */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (method > WFC_CUR_OP_FORE_REV) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEARCH_METHOD);
    }
    if (order > WFC_CUR_MODE_ADD) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEARCH_ORDER);
    }
    if (dic_type > WFC_CUR_DIC_TYPE_ALL) {
        return WFC_SET_ERR_CODE(WFC_ERR_SEARCH_WORD_SET_DIC_TYPE);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 入力文字列の長さ確認 */
    if ((method == WFC_CUR_OP_COMP_REV) || (method == WFC_CUR_OP_FORE_REV)) {
        /* 逆引き検索時は、検索文字列が WFC_MAX_RESULT_LENを超えたらエラーとする */
        if (wfc->input_stroke_len > WFC_MAX_RESULT_LEN) {
            return WFC_SET_ERR_CODE(WFC_ERR_INPUT_TOO_LONG);
        }
    } else {
        /* 逆引き検索以外は、検索文字列が WFC_MAX_LENを超えたらエラーとする */
        if (wfc->input_stroke_len > WFC_MAX_LEN) {
            /* 読み文字列が長過ぎる     */
            return WFC_SET_ERR_CODE(WFC_ERR_INPUT_TOO_LONG);
        }
    }

    /* 使用辞書セット情報の設定 */
    dicsetinfo = wfc->active_dic_set_info;
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 検索情報 設定 */
    search_info = &(wfc->search_info);
    cursor = &(search_info->cursor);
    search_info->iwnn = wfc->iwnn;
    search_info->iwnn.dic_set = search_info->dicset;

    search_info->search_cnt = 0;

    /* フィルターは使用しない */
    search_info->iwnn.option_data.phase1_filter = NULL;
    search_info->iwnn.option_data.phase1_option = NULL;

    /* 検索条件 初期化 */
    wfc_sys_memset(&(search_info->cursor), 0x00, sizeof(search_info->cursor));

    /* 検索条件 設定 */
    cursor->cond.operation = (NJ_UINT8)method;
    cursor->cond.mode      = (NJ_UINT8)order;
    cursor->cond.yomi      = (NJ_CHAR*)wfc->input_stroke;
    cursor->cond.kanji     = NULL;
    cursor->cond.charset   = NULL;

    wfc_sys_memset(&dicset, 0x00, sizeof(NJ_DIC_SET));

    if (dic_type == WFC_CUR_DIC_TYPE_USER) {
        /* ユーザ辞書のみを検索対象とする */
        if (dicsetinfo->user_dic_idx >= 0) {
            dicset.dic[0] = dicsetinfo->dicset.dic[dicsetinfo->user_dic_idx];
        }
    } else if (dic_type == WFC_CUR_DIC_TYPE_LEARN) {
        /* 学習辞書のみを検索対象とする */
        if (dicsetinfo->learn_dic_idx >= 0) {
            dicset.dic[index] = dicsetinfo->dicset.dic[dicsetinfo->learn_dic_idx];
            index++;
        }
        if (dicsetinfo->learn_dic_uniq_idx >= 0) {
            dicset.dic[index] = dicsetinfo->dicset.dic[dicsetinfo->learn_dic_uniq_idx];
        }
    } else {
        /* 全ての辞書を検索対象とする */
        for (index = 0; index < NJ_MAX_DIC; index++) {
            dicset.dic[index] = dicsetinfo->dicset.dic[index];
        }
    }
    wfc_sys_memcpy(dicset.rHandle, dicsetinfo->dicset.rHandle, sizeof(dicset.rHandle));
    search_info->dicset = dicset;

    cursor->cond.operation = (NJ_UINT8)method;
    cursor->cond.mode      = (NJ_UINT8)order;
    cursor->cond.ds        = &(search_info->dicset);
    cursor->cond.yomi      = (NJ_CHAR*)wfc->input_stroke;
    cursor->cond.kanji     = NULL;
    cursor->cond.charset   = NULL;

    /* 動作モード設定 */
    wfc->mode = WFC_MODE_SEARCH;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* Engine API 単語検索 */
    /* 指定する文言の検索結果の有無を取得 */
    ret = (WFC_INT16)njx_search_word(&(search_info->iwnn), &(search_info->cursor));
    if (ret < 0) {
        ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_SEARCH_WORD);
    }

    return ret;
}


/**
 * @brief 単語 取得API
 *
 * <b>処理内容</b>
 *  - 単語検索API(wfc_search_word())にて検索した後に、
 *    本API指定された検索結果情報のインデックス番号に応じて
 *    格納されている単語情報の取得を行います。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        index         検索結果情報のインデックス番号(0-origin)
 * @param[in]        type          読み/候補/付加情報種別
 *                                   WFC_WORD_STROKE   ：読み文字列
 *                                   WFC_WORD_CANDIDATE：候補文字列
 *                                   WFC_WORD_ADDITIONAL_INFO：付加情報文字列
 * @param[out]       *buf          出力バッファ
 * @param[in]        size          バッファサイズ
 *
 * @retval    >=0    正常
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_word(WFC_UINT8 *wfc_class, WFC_UINT16 index,
                                  WFC_UINT8 type, WFC_UINT8 *buf, WFC_UINT16 size) {
    WFC_CLASS       *wfc;                                /* WFC_CLASS領域                    */
    WFC_SEARCH_INFO *search_info;                        /* 辞書検索カーソル                 */
    WFC_INT16       ret;                                 /* Engine API 戻り値                */
    WFC_INT16       s_cnt, r_cnt;                        /* s_cnt:検索回数, r_cnt:取得候補数 */
    WFC_CHAR        tmp_buf[NJ_MAX_ADDITIONAL_LEN + NJ_TERM_SIZE];    /* 入力文字列          */
    WFC_INT16       conv_ret;                            /* 文字コード変換後文字列           */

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
    if (index >= NJ_MAX_USER_COUNT) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
    }
    if (type > WFC_WORD_ADDITIONAL_INFO) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_GET_WORD_TYPE);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    search_info = &(wfc->search_info);

    /* 初期化 */
    tmp_buf[0] = WFC_CHAR_NUL;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* インデックスチェック */
    /* indexがsearch_cnt同等以上であること */
    if (search_info->search_cnt <= index) {
        s_cnt = (index + 1) - search_info->search_cnt;

        /* 内部関数 単語取得関数              */
        r_cnt = wfc_i_get_word(wfc, s_cnt);
        if (r_cnt < 0) {
            /* 異常時は、設定済みのエラーコードを返す */
            return r_cnt;
        }

        if (s_cnt != r_cnt) {
            /* 取得要求数と実取得数が異なる場合は不正と扱う */
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
        }
    }

    /* 文字列の種別毎に処理を行う */
    if (type == WFC_WORD_STROKE) {
    /* 読み文字列の場合 */
        /* Engine API 読み文字列取得 */
        /* 候補の読み文字列を取り出す */
        ret = (WFC_INT16)njx_get_stroke(&(search_info->iwnn), &(search_info->search_word[index]), (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));

        if (ret <= 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE);
        }

    } else if (type == WFC_WORD_CANDIDATE) {
    /* 候補文字列の場合 */
        /* Engine API 候補文字列取得API 実行 */
        /* 候補の候補文字列(処理結果)を取り出す */
        ret = (WFC_INT16)njx_get_candidate(&(search_info->iwnn), &(search_info->search_word[index]), (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));

        if (ret <= 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
        }

    } else {
    /* 付加情報文字列の場合 */
        /* Engine API 付加情報文字列取得API 実行 */
        /* 候補の付加情報文字列(処理結果)を取り出す */
        ret = (WFC_INT16)njx_get_additional_info(&(search_info->iwnn), &(search_info->search_word[index]), 0, (NJ_CHAR*)tmp_buf, sizeof(tmp_buf));

        if (ret <= 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_ADD_INFO);
        }
    }

    /* 取得した候補文字列を指定文字コードへ変更して返す */
    conv_ret = wfc_com_convert_external(wfc, tmp_buf, buf, size, WFC_CAPITALIZE_OFF);

    if (conv_ret < 0) {
        return conv_ret;
    }

    return ret;
}


/****************************************************************************/
/*                          内部公開関数                                    */
/****************************************************************************/


/****************************************************************************/
/*                            内部関数                                      */
/****************************************************************************/
/**
 * @brief 単語取得 内部関数
 *
 * @param[in,out]    wfc      WFC_CLASS領域のポインタ
 * @param[in]        s_cnt    取得回数
 *
 * @retval    =0    取得単語数
 * @retval    <0    異常
 *
 */
static WFC_INT16 wfc_i_get_word(WFC_CLASS *wfc, WFC_INT16 s_cnt) {
    WFC_SEARCH_INFO *search_info;    /* 検索情報         */
    WFC_INT16 ret;                   /* 取得単語         */
    WFC_INT16 cnt;                   /* 単語取得回数     */
    WFC_INT16 loop_cnt;              /* ループ処理用変数 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (s_cnt > NJ_MAX_USER_COUNT) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
    }

    search_info = &(wfc->search_info);

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 単語取得 */
    /* 指定回数(s_cnt)分取得 */
    cnt = 0;
    for (loop_cnt = 0; loop_cnt < s_cnt; loop_cnt++) {
        /* Engine API 単語取得 */
        /* 指定された条件に従って、単語を１つずつ取得する */
        ret = (WFC_INT16)njx_get_word(&(search_info->iwnn), &(search_info->cursor), &(search_info->search_word[search_info->search_cnt]));

        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_WORD);
        } else if (ret == 0) {
            /* 合致候補なればループ抜け */
            break;
        }

        /* 単語取得数インクリメント */
        cnt++;

        /* 検索文字数インクリメント */
        search_info->search_cnt++;
    }

    /* 単語取得回数を返却する */
    return cnt;
}
