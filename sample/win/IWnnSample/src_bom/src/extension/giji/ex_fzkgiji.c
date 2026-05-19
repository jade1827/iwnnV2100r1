/**
 * @file
 *  [拡張]助詞始まり用付属語擬似候補作成辞書
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2019-2026 All Rights Reserved.
 */
#include "ex_fzkgiji.h"
#include "nj_ext.h"
#include "njd.h"

/*****************************
 * 内部関数 プロトタイプ宣言 *
 *****************************/
static NJ_INT16 search_word(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message, NJ_RESULT *result);

/**
 * 付属語→自立語作成擬似辞書 辞書インタフェース
 *
 * @param[in,out] iwnn      iWnn内部情報(通常は参照のみ)
 * @param[in]     request   iWnnからの処理要求
 *                          - NJG_OP_SEARCH：初回検索
 *                          - NJG_OP_SEARCH_NEXT：次候補検索
 *                          - NJG_OP_GET_WORD_INFO：単語情報取得
 *                          - NJG_OP_GET_STROKE：読み文字列取得
 *                          - NJG_OP_GET_STRING：表記文字列取得
 *                          - NJG_OP_GET_ADDITIONAL：付加情報文字列取得
 *                          - NJG_OP_LEARN：学習
 *                          - NJG_OP_LEARN_UNDO：学習UNDO
 * @param[in,out] message   iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval >=0 [NJG_OP_SEARCHの場合]
 *                1:候補あり、0:候補なし
 *             [NJG_OP_SEARCH_NEXTの場合]
 *                1:候補あり、0:候補なし
 *             [NJG_OP_GET_WORD_INFOの場合]
 *                0:正常終了
 *             [NJG_OP_GET_STROKEの場合]
 *                読み文字列長
 *             [NJG_OP_GET_STRINGの場合]
 *                表記文字列長
 *             [NJG_OP_GET_ADDITIONALの場合]
 *                付加情報文字列長
 *             [NJG_OP_LEARNの場合]
 *                0:正常終了、<0:エラー
 *             [NJG_OP_UNDO_LEARNの場合]
 *                0:正常終了、<0:エラー
 * @retval <0  エラー
 */
NJ_EXTERN NJ_INT16 njex_fzk_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_RESULT rlt;    /* 処理結果 */
    NJ_INT16  ret;    /* 関数戻り値 */

    switch (request) {
    case NJG_OP_SEARCH:
        if ((message->condition->operation != NJ_CUR_OP_COMP) ||
            (message->condition->mode != NJ_CUR_MODE_FREQ)) {
            /* 正引き完全一致頻度順以外は非対応 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        if (!(((iwnn->njc_mode == NJC_MODE_NOT_CONVERTED) &&
               (iwnn->environment.type == NJ_ANALYZE_CONVERSION_MULTIPLE)) ||
               (iwnn->njc_mode == NJC_MODE_CONVERTED))) {
            /*
             * 以下のいずれかの条件以外は非対応
             * - 予測候補取得API からの呼び出しで かつ、連文節変換の検索状態の時
             * - かな漢字変換API からの呼び出し
             */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        if (iwnn->previous_selection.count == 0) {
            /* 前確定情報がない場合非対応 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        if (message->condition->yomi != iwnn->buf_conv.pyomi) {
            /* 入力の先頭以外は検索しない */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        /* 検索処理を行う */
        ret = search_word(iwnn, request, message, &rlt);
        if (ret <= 0) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        message->location->loct.current = rlt.word.stem.loc.current;
        message->location->loct.current_info = 0x10;
        /* NJC_PHRASE_COSTを打ち消す頻度を設定する */
        message->location->cache_freq = NJC_PHRASE_COST * (-1);
        message->location->loct.status = NJ_ST_SEARCH_READY;
        return 1;

    case NJG_OP_SEARCH_NEXT:
        /* 検索処理を行う */
        ret = search_word(iwnn, request, message, &rlt);
        if (ret <= 0) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        message->location->loct.current = rlt.word.stem.loc.current;
        message->location->loct.current_info = 0x10;
        /* NJC_PHRASE_COSTを打ち消す頻度を設定する */
        message->location->cache_freq = NJC_PHRASE_COST * (-1);
        return 1;

    case NJG_OP_GET_WORD_INFO:
        ret = search_word(iwnn, request, message, &rlt);
        if (ret <= 0) {
            return (-1);
        }

        *(message->word) = rlt.word;
        message->word->stem.hindo = message->location->cache_freq;
        return 0;

    case NJG_OP_GET_STROKE:
    case NJG_OP_GET_STRING:
        /* 読み、表記は付属語辞書から取得する */
        return 0;

    case NJG_OP_GET_ADDITIONAL:
    case NJG_OP_LEARN:
    case NJG_OP_UNDO_LEARN:
    case NJG_OP_ADD_WORD:
    case NJG_OP_DEL_WORD:
        /* 非対応の操作 */
        return 0;

    default:
        break;
    }

    return (-1); /* エラー */
}

/**
 * 付属語辞書データの検索処理
 *
 * @param[in]     iwnn       iWnn内部情報(通常は参照のみ)
 * @param[in]     request    iWnnからの処理要求
 * @param[in]     message    iWnn←→擬似辞書間でやり取りする情報
 * @param[out]    request    処理結果
 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 * @retval <0  エラー
 */
static NJ_INT16 search_word(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message, NJ_RESULT *result) {
    NJ_CHAR   *yomi;           /* 検索文字列 */
    NJ_UINT8  *connect = NULL; /* 接続情報ポインタ */
    NJ_CURSOR cur;             /* 検索カーソル */
    NJ_UINT16 prev_idx;        /* 前確定情報位置 */
    NJ_UINT16 pos_f, pos_b;    /* 品詞番号 */
    NJ_INT16  ylen;            /* 検索文字列長 */
    NJ_INT16  ret;             /* 関数戻り値 */
    NJ_UINT8  dummy;           /* ダミー引数 */

    /* 前確定情報の後品詞を取得 */
    prev_idx = iwnn->previous_selection.selection_now;
    pos_b = iwnn->previous_selection.selection_data[prev_idx].b_hinsi;

    /* 検索読み文字列の設定 */
    if (request == NJG_OP_GET_WORD_INFO) {
        yomi = message->word->yomi;
        ylen = NJ_GET_YLEN_FROM_STEM(message->word);
    } else {
        yomi = message->condition->yomi;
        ylen = message->condition->ylen;
    }

    njd_init_search_condition(&(cur.cond));

    cur.cond.operation = NJ_CUR_OP_COMP;
    cur.cond.mode      = NJ_CUR_MODE_FREQ;
    cur.cond.ds        = &iwnn->buf_conv.fds;
    cur.cond.yomi      = yomi;
    cur.cond.ylen      = ylen;

    ret = njd_search_word(iwnn, &cur, 1, &dummy);
    if (ret <= 0) {
        return ret;
    }

    while (njd_get_word(iwnn, &cur, result, 1) > 0) {
        /* 後品詞に対する前品詞接続情報を取得 */
        njd_r_get_connect(iwnn->buf_conv.fds.rHandle[NJ_MODE_TYPE_HENKAN], pos_b, 0, &connect);

        pos_f = NJ_GET_FPOS_FROM_STEM(&result->word);

        if (CONNECT_R(connect, pos_f) == 0) {
            /* 繋がらない */
            continue;
        }

        switch (request) {
        case NJG_OP_SEARCH_NEXT:
            if (message->location->loct.current >= result->word.stem.loc.current) {
                /* 次候補検索時はcurrentが前候補より大きい場合のみ結果を返す */
                continue;
            }
            break;
        case NJG_OP_GET_WORD_INFO:
            if (message->location->loct.current != result->word.stem.loc.current) {
                /* 単語はcurrentが一致する場合のみ結果を返す */
                continue;
            }
            break;
        default:
            break;
        }

        /* 候補として利用 */
        return 1;
    }

    /* 候補作成不可 */
    return 0;
}
