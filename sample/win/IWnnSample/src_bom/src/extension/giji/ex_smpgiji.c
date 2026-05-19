/**
 * @file
 *  [拡張]記号交じり予測擬似候補作成辞書
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2024-2026 All Rights Reserved.
 */
#include "ex_smpgiji.h"
#include "nj_lib.h"
#include "nj_ext.h"
#include "njd.h"
#include "nj_err.h"
#include "nj_dic.h"

/************************************************/
/*         define  宣  言                       */
/************************************************/

/************************************************/
/*              マ ク ロ 宣 言                  */
/************************************************/
/**
 * NJ_CHAR/NJ_UINT8型の2バイト文字を、NJ_UINT16型へ変換
 *
 * @attention
 *  あらかじめ、2バイト文字であることがわかっていないと使用できない
 *
 * @param[in] x  変換対象文字列(2byte) (NJ_CHAR* or NJ_UINT8)
 *
 * @return 変換後データ (NJ_UINT16)
 *
 */
#define NJG_SMP_CONV_TO_WCHAR(x)                                            \
    ((NJ_UINT16)(((((NJ_UINT16)*((NJ_UINT8*)(x)))<< 8) & 0xff00) | (*(((NJ_UINT8*)(x))+1) & 0xff)))

/*****************************
 * 内部関数 プロトタイプ宣言 *
 *****************************/
static NJ_INT16 njg_smp_optimize_buff(NJ_SMP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message);
static NJ_INT16 njg_smp_search_word(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_SMP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message);
static NJ_INT16 njg_smp_get_word_info(NJ_SMP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message);
static NJ_INT16 njg_smp_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_SMP_WORK *work, NJ_WORD *word, NJ_CHAR *string, NJ_UINT16 str_size);
static NJ_INT16 njg_smp_check_yomi_match(NJ_CHAR *yomi, NJ_UINT16 len, NJ_CHAR *yomi_buff, NJ_CHARSET *charset);
/**
 * 記号交じり予測擬似辞書 辞書インタフェース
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
 *                0:正常終了
 *             [NJG_OP_UNDO_LEARNの場合]
 *                0:正常終了
 *             [NJG_OP_ADD_WORDの場合]
 *                0:正常終了
 *             [NJG_OP_DEL_WORDの場合]
 *                0:正常終了
 * @retval <0  エラー
 */
NJ_EXTERN NJ_INT16 njex_smp_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_SMP_WORK *work;
    NJ_INT16  ret = 0;    /* 関数戻り値 */

    if ((iwnn == NULL) ||
        (message == NULL)) {
        /* エンジン内部からの呼び出しのため、本箇所を通ることはない */
        return 0; /*NCH*/
    }

    if (message->dic_idx >= NJ_MAX_DIC) {
        /* エンジン内部からの呼び出しのため、本箇所を通ることはない */
        return 0; /*NCH*/
    }

    if ((request == NJG_OP_LEARN)      ||
        (request == NJG_OP_UNDO_LEARN) ||
        (request == NJG_OP_ADD_WORD)   ||
        (request == NJG_OP_DEL_WORD)) {
        /* 擬似辞書として対応しないリクエストは、処理せずに正常で返却 */
        return 0;
    }

    /* 記号交じり予測用ワーク領域がない場合は、動作しない */
    if (iwnn->option_data.smp_work == NULL) {
        if (request == NJG_OP_SEARCH) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
        } else {
            /* NJG_OP_SEARCHを完了せずにこのリクエストが来てはいけない */
            return (-1); /*NCH*/
        }
        return 0;
    }

    /* 作業領域を情報記憶領域として扱う */
    work = (NJ_SMP_WORK*)iwnn->option_data.smp_work;

    /* 処理要求に応じた処理を実行 */
    switch (request) {
    case NJG_OP_SEARCH:
        /*
         * 内部状態チェック
         * 下記の条件を全て満たす場合のみ検索を行う
         * ・予測オプションに「解析制限の記号交じり予測有効」
         * ・検索方法が「正引き前方一致検索」
         * ・検索順序が「頻度順」
         * ・API呼び出し状況が「予測API呼び出し中(未変換)」
         * ・予測変換時詳細状態が「前方一致解析(第一予測)」「前方一致解析(読み無し予測含む)」
         */
        if (((iwnn->option_data.ext_mode & NJ_OPT_SYMBOL_MIXED_PREDICTION) == 0) ||
            (message->condition->operation != NJ_CUR_OP_FORE)                    ||
            (message->condition->mode != NJ_CUR_MODE_FREQ)                       ||
            (iwnn->njc_mode != NJC_MODE_NOT_CONVERTED)                           ||
            ((iwnn->environment.type != NJ_ANALYZE_FORWARD_SEARCH) && (iwnn->environment.type != NJ_ANALYZE_FORWARD_SEARCH_WITH_YOMINASI))) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        if (work->smp_buf_cand_1st_count == 0) {
            /* バッファ内に候補なし */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        /* バッファの最適化 */
        ret = njg_smp_optimize_buff(work, message);
        if (ret <= 0) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return ret;
        }

        message->location->loct.current = 0;
        message->location->cache_freq = 0;

        /* 候補検索 */
        ret = njg_smp_search_word(iwnn, request, work, message);
        if (ret <= 0) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return ret;
        }
        message->location->loct.current_info = 0x10;
        message->location->loct.status = NJ_ST_SEARCH_READY;
        ret = 1;
        break;

    case NJG_OP_SEARCH_NEXT:
        /* 次候補検索 */
        ret = njg_smp_search_word(iwnn, request, work, message);
        if (ret <= 0) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return ret;
        }

        message->location->loct.current_info = 0x10;
        ret = 1;
        break;

    case NJG_OP_GET_WORD_INFO:
        ret = njg_smp_get_word_info(work, message);
        if (ret <= 0) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT; /*NCH*/
            return ret; /*NCH*/
        }
        ret = 0;
        break;

    case NJG_OP_GET_STROKE:
        ret = njg_smp_get_string(iwnn, request, work, message->word, message->stroke, message->stroke_size);
        break;

    case NJG_OP_GET_STRING:
        ret = njg_smp_get_string(iwnn, request, work, message->word, message->string, message->string_size);
        break;

    case NJG_OP_GET_ADDITIONAL:
        *(message->additional) = NJ_CHAR_NUL;
        ret = 0;
        break;

    default:
        break;  /* NCH ここに該当するリクエストの場合は最初のswitch文時点で終了する */
    }

    return ret;
}



/**
 * 記号交じり予測擬似辞書ワークエリアの最適化
 *
 * @param[in,out]    work       作業領域
 * @param[in,out]    message    iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval  1  検索範囲あり
 * @retval  0  検索範囲なし
 * @retval <0  エラー
 */
static NJ_INT16 njg_smp_optimize_buff(NJ_SMP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_INT32   i;

    /* 入力文字列未満のバッファに絞る */
    for (i = (work->smp_buf_cand_1st_count - 1); i >= 0; i--) {
        if (message->condition->ylen <= RLT_GETYOMILEN(&(work->smp_buf_cand_1st[i]))) {
            /* 検索文字列長以上のバッファは検索に利用しないため、削除する */
            work->smp_next_idx[i] = 0;

            /* 2文節目のバッファを更新 */
            if ((i - 1) >= 0) {
                work->smp_buf_cand_2nd_count = work->smp_next_idx[i - 1];
            } else {
                work->smp_buf_cand_2nd_count = 0;
            }
            work->smp_buf_cand_1st_count--;
        }
    }

    if (work->smp_buf_cand_1st_count == 0) {
        /* 最適化の結果、検索範囲なし */
        return 0;
    }

    /* 検索範囲を設定 */
    message->location->loct.top = 0;
    message->location->loct.bottom = work->smp_buf_cand_2nd_count - 1;

    return 1;
}


/**
 * 記号交じり予測候補の作成
 *
 * @param[in]        iwnn       iWnn内部情報(通常は参照のみ)
 * @param[in]        request    iWnnからの処理要求
 * @param[in,out]    work       作業領域
 * @param[in,out]    message    iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 * @retval <0  エラー
 */
static NJ_INT16 njg_smp_search_word(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_SMP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_INT16 ret = 0;
    NJ_INT16 i, j;
    NJ_INT16 idx_1st, idx_2nd, top, bottom, next_idx_1st, next_idx_2nd;
    NJ_CHAR yomi_buff[NJ_MAX_LEN + NJ_TERM_LEN];
    NJ_INT16 yomi_len_1st, yomi_len_2nd, yomi_buff_size;
    NJ_CHAR *yomi;
    NJ_CHARSET *charset = NULL;
    NJ_UINT16 ylen;
    NJ_HINDO next_freq, work_freq;

    yomi = message->condition->yomi;
    ylen = message->condition->ylen;
    charset = iwnn->environment.cursor.cond.charset;

    if (request == NJG_OP_SEARCH) {
        /* 初回検索時 */
        for (i = 0; i < (work->smp_buf_cand_2nd_count); i++) {
           work->smp_buf_cand_2nd_chk[i] = 0;
        }

        /* 入力文字列との一致チェック実施 */
        for (i = 0; i < (work->smp_buf_cand_1st_count); i++) {
            /* 1文節目の読み文字列を取得 */
            yomi_buff_size = sizeof(yomi_buff);
            yomi_len_1st = njx_get_stroke(iwnn, &(work->smp_buf_cand_1st[i]), yomi_buff, yomi_buff_size);
            if (yomi_len_1st <= 0) {
                /* 戻り値がエラー値であるため、上位に返却 */
                return yomi_len_1st; /* NCH */
            }
            yomi_buff_size -= (yomi_len_1st * sizeof(NJ_CHAR));

            if (i == 0) {
                top = 0;
            } else {
                top = work->smp_next_idx[i - 1];
            }
            bottom = work->smp_next_idx[i] - 1;

            for (j = top; j <= bottom; j++) {
                /* 候補全体の読み文字列を生成 */
                yomi_len_2nd = njx_get_stroke(iwnn, &(work->smp_buf_cand_2nd[j]), &yomi_buff[yomi_len_1st], yomi_buff_size);
                if (yomi_len_2nd <= 0) {
                    /* 戻り値がエラー値であるため、上位に返却 */
                    return yomi_len_2nd; /* NCH */
                }

                /* 検索文字列と候補文字列との一致チェックを行う (曖昧検索を考慮) */
                if (njg_smp_check_yomi_match(yomi, ylen, yomi_buff, charset) == 1) {
                    /* 文字列の一致チェック情報を記録する */
                    work->smp_buf_cand_2nd_chk[j] = 1;
                    ret = 1;
                }
            }
        }
        if (ret == 0) {
            /* バッファ内に入力文字列に一致する候補なし */
            return 0;
        }

        /* 第一候補の検出 */
        ret = 0;
        for (i = 0; i < (work->smp_buf_cand_1st_count); i++) {
            /*
             * 繋がり元(1文節目)のループ処理
             */
            if (i == 0) {
                top = 0;
            } else {
                top = work->smp_next_idx[i - 1];
            }
            bottom = work->smp_next_idx[i] - 1;

            for (j = top; j <= bottom; j++) {
                /*
                 * 繋がり先(2文節目)のループ処理
                 */
                if (work->smp_buf_cand_2nd_chk[j] == 1) {
                    if (message->location->cache_freq < NJ_GET_FREQ_FROM_STEM(&(work->smp_buf_cand_1st[i].word))) {
                        /* 1文節目(i)に属する2文節目の生成できる最高頻度が見つかった場合 */
                        /* 最高頻度の候補のインデックスを記憶 */
                        idx_1st = i;
                        idx_2nd = j;
                        message->location->cache_freq = NJ_GET_FREQ_FROM_STEM(&(work->smp_buf_cand_1st[i].word));
                        ret = 1;
                        break;
                    }
                }
            }
        }
        if (ret == 1) {
            /* 候補あり */
            NJEX_SMP_SET_1ST_IDX(message->location->loct.current, idx_1st);
            NJEX_SMP_SET_2ND_IDX(message->location->loct.current, idx_2nd);
        }
    } else {
        /* 次候補検索 */

        /* 現在の位置を取得 */
        idx_1st = NJEX_SMP_GET_1ST_IDX(message->location->loct.current);
        idx_2nd = NJEX_SMP_GET_2ND_IDX(message->location->loct.current);
        idx_2nd++;

        next_freq    = (-1);
        next_idx_1st = (-1);
        next_idx_2nd = (-1);

        /* 現在の1文節目から次候補となる2文節目を探す */
        for (j = idx_2nd; j < work->smp_next_idx[idx_1st]; j++) {
            if (work->smp_buf_cand_2nd_chk[j] == 1) {
                /* 次候補あり */
                next_idx_2nd = j;
                next_idx_1st = idx_1st;
                next_freq = message->location->cache_freq;
                ret = 1;
                break;
            }
        }

        if (ret == 0) {
            /* 現在の1文節目の頻度と同一頻度の1文節目候補を探す */
            idx_1st++;
            for (i = idx_1st; i < (work->smp_buf_cand_1st_count); i++) {
                work_freq = NJ_GET_FREQ_FROM_STEM(&(work->smp_buf_cand_1st[i].word));
                if (work_freq == message->location->cache_freq) {
                    /* 2文節目の検索範囲を設定 */
                    if (i == 0) {
                        top = 0; /* NCH */
                    } else {
                        top = work->smp_next_idx[i - 1];
                    }
                    bottom = work->smp_next_idx[i] - 1;

                    if (bottom > (NJ_INT16)message->location->loct.bottom) {
                        /*
                         * 初回検索時に決定した検索範囲を超える参照する場合は、ループを抜ける
                         * 初回検索後、追加でバッファリングされる可能性があり、
                         * バッファリング中のバッファを参照しないようにする。
                         */
                        break; /* NCH */
                    }

                    for (j = top; j <= bottom; j++) {
                        if (work->smp_buf_cand_2nd_chk[j] == 1) {
                            /*
                             * 以下の条件の場合、次回候補として保存する
                             * ・現在の頻度と同じ頻度であるが、格納インデックス大きい場合
                             */
                            next_idx_1st = i;
                            next_idx_2nd = j;
                            next_freq    = work_freq;
                            ret = 1;
                            break;
                        }
                    }
                }
                if (ret == 1) {
                    /* 次候補あり */
                    break;
                }
            }
        }


        if (ret == 0) {
            /* 現在の1文節目の頻度の次に頻度が高い1文節目候補を探す */
            for (i = 0; i < (work->smp_buf_cand_1st_count); i++) {
                work_freq = NJ_GET_FREQ_FROM_STEM(&(work->smp_buf_cand_1st[i].word));
                if (work_freq >= message->location->cache_freq) {
                    /* 過去に返却済み候補であるため、次の候補へ進める */
                    continue;
                }
                if (next_freq >= work_freq) {
                    /* 検索中の候補の頻度が、保存済み候補の頻度以下の場合は、次の候補へ進める */
                    continue;
                }

                /* 2文節目の検索範囲を設定 */
                if (i == 0) {
                    top = 0;
                } else {
                    top = work->smp_next_idx[i - 1];
                }
                bottom = work->smp_next_idx[i] - 1;

                if (bottom > (NJ_INT16)message->location->loct.bottom) {
                    /*
                     * 初回検索時に決定した検索範囲を超える参照する場合は、ループを抜ける
                     * 初回検索後、追加でバッファリングされる可能性があり、
                     * バッファリング中のバッファを参照しないようにする。
                     */
                    break; /* NCH */
                }

                for (j = top; j <= bottom; j++) {
                    if (work->smp_buf_cand_2nd_chk[j] == 1) {
                        /*
                         * 以下の条件の場合、次回候補として保存する
                         * ・現在の頻度より低い頻度で最高頻度の場合
                         */
                        next_idx_1st = i;
                        next_idx_2nd = j;
                        next_freq    = work_freq;
                        ret = 1;
                        break;
                    }
                }
            }
        }

        if (ret == 1) {
            NJEX_SMP_SET_1ST_IDX(message->location->loct.current, next_idx_1st);
            NJEX_SMP_SET_2ND_IDX(message->location->loct.current, next_idx_2nd);
            message->location->cache_freq   = next_freq;
        }
    }

    return ret;
}

/**
 * 候補文字列取得
 *
 * @param[in]  iwnn     解析情報クラス
 * @param[in]  request  iWnnからの処理要求
 * @param[in]  work     作業領域
 * @param[in]  word     文節情報
 * @param[out] string   文字列格納バッファ
 * @param[in]  str_size 格納バッファサイズ
 *
 * @return  格納文字列の文字配列長
 */
static NJ_INT16 njg_smp_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_SMP_WORK *work, NJ_WORD *word, NJ_CHAR *string, NJ_UINT16 str_size) {
    NJ_INT16 ret;                 /* 関数戻り値 */
    NJ_UINT16 buf_size;           /* 格納バッファサイズ */
    NJ_CHAR *get_str_start;       /* 文字列を取得する開始位置を示すポインタ */
    NJ_INT16 idx_1st, idx_2nd;    /* 各候補のインデックス */
    NJ_INT16 len = 0;             /* 処理用文字列長 */

    /* 1文節目、2文節目の文字列を生成 */
    idx_1st = NJEX_SMP_GET_1ST_IDX(word->stem.loc.current);
    idx_2nd = NJEX_SMP_GET_2ND_IDX(word->stem.loc.current);

    if ((work->smp_buf_cand_1st_count <= idx_1st) ||
        (work->smp_buf_cand_2nd_count <= idx_2nd)) {
        if (request == NJG_OP_GET_STRING) { /*NCH*/
            return NJ_SET_ERR_VAL(NJ_FUNC_NJ_GET_CANDIDATE, NJ_ERR_INTERNAL); /*NCH*/
        } else {
            return NJ_SET_ERR_VAL(NJ_FUNC_NJ_GET_STROKE, NJ_ERR_INTERNAL); /*NCH*/
        }
    }

    /* 文字列操作開始位置と格納バッファサイズを設定 */
    get_str_start = string;
    buf_size = str_size;

    if (request == NJG_OP_GET_STRING) {
        /* 1文節目の表記文字列を取得 */
        ret = njx_get_candidate(iwnn, &(work->smp_buf_cand_1st[idx_1st]), get_str_start, buf_size);
        if (ret <= 0) {
            /* 戻り値がエラー値であるため、上位に返却 */
            return ret; /* NCH */
        }
        buf_size -= (ret * sizeof(NJ_CHAR));
        get_str_start += ret;
        len = ret;

        /* 接続する記号(スペース)を追加 */
        buf_size -= sizeof(NJ_CHAR);
        *get_str_start = NJ_SMP_TARGET_SYMBOL_SPACE;
        get_str_start++;
        len++;

        /* 2文節目の表記文字列を取得 */
        ret = njx_get_candidate(iwnn, &(work->smp_buf_cand_2nd[idx_2nd]), get_str_start, buf_size);
        if (ret <= 0) {
            /* 戻り値がエラー値であるため、上位に返却 */
            return ret; /* NCH */
        }
        len += ret;

    } else {
        /* 1文節目の読み文字列を取得 */
        ret = njx_get_stroke(iwnn, &(work->smp_buf_cand_1st[idx_1st]), get_str_start, buf_size);
        if (ret <= 0) {
            /* 戻り値がエラー値であるため、上位に返却 */
            return ret; /* NCH */
        }
        buf_size -= (ret * sizeof(NJ_CHAR));
        get_str_start += ret;
        len = ret;

        /* 2文節目の読み文字列を取得 */
        ret = njx_get_stroke(iwnn, &(work->smp_buf_cand_2nd[idx_2nd]), get_str_start, buf_size);
        if (ret <= 0) {
            /* 戻り値がエラー値であるため、上位に返却 */
            return ret; /* NCH */
        }
        len += ret;
    }
    return len;
}

/**
 * 単語情報の作成
 *
 * @param[in]     work       作業領域
 * @param[in,out] message    iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 */
static NJ_INT16 njg_smp_get_word_info(NJ_SMP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_UINT16   len;                 /* 処理用文字列長 */
    NJ_INT16    idx_1st, idx_2nd;    /* 各候補のインデックス */
    NJ_UINT32   dictype;             /* 辞書タイプ */

    idx_1st = NJEX_SMP_GET_1ST_IDX(message->location->loct.current);
    idx_2nd = NJEX_SMP_GET_2ND_IDX(message->location->loct.current);

    if ((work->smp_buf_cand_1st_count <= idx_1st) ||
        (work->smp_buf_cand_2nd_count <= idx_2nd)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJ_GET_WORD_INFO, NJ_ERR_INTERNAL); /*NCH*/
    }

    /* 擬似候補を作成しつつ、各自立語情報を登録 */
    /* 読み文字列長の設定 */
    len = RLT_GETYOMILEN(&(work->smp_buf_cand_1st[idx_1st])) + RLT_GETYOMILEN(&(work->smp_buf_cand_2nd[idx_2nd]));
    NJ_SET_YLEN_TO_STEM(message->word, len);

    /* 表記文字列長の設定＋文字列長に指定記号(スペース)の文字列長を加算 */
    len = RLT_GETREPRLEN(&(work->smp_buf_cand_1st[idx_1st])) + NJ_SMP_TARGET_SYMBOL_SPACE + RLT_GETREPRLEN(&(work->smp_buf_cand_2nd[idx_2nd]));
    NJ_SET_KLEN_TO_STEM(message->word, len);

    NJ_SET_FPOS_TO_STEM(message->word, NJ_GET_FPOS_FROM_STEM(&(work->smp_buf_cand_1st[idx_1st].word)));
    NJ_SET_BPOS_TO_STEM(message->word, NJ_GET_BPOS_FROM_STEM(&(work->smp_buf_cand_2nd[idx_2nd].word)));
    NJ_SET_TYPE_TO_STEM(message->word, NJ_TYPE_UNDEFINE);
    NJ_SET_FREQ_TO_STEM(message->word, message->location->cache_freq);

    NJ_SET_DIFF_TO_STEM(message->word, NJ_DIFF_SMP_GIJI);

    /* 学習候補を含む場合は、学習候補を含む差分情報を設定 */
    dictype = NJ_GET_DIC_TYPE_EX(work->smp_buf_cand_1st[idx_1st].word.stem.loc.type, work->smp_buf_cand_1st[idx_1st].word.stem.loc.handle);
    if ((dictype == NJ_DIC_TYPE_LEARN) ||
        (dictype == NJ_DIC_TYPE_LEARN_UNIQ)) {
        /* 学習辞書か学習辞書(uniq)の場合 */
        NJ_SET_DIFF_TO_STEM(message->word, NJ_DIFF_SMP_GIJI_LEARN);
    }
    dictype = NJ_GET_DIC_TYPE_EX(work->smp_buf_cand_2nd[idx_2nd].word.stem.loc.type, work->smp_buf_cand_2nd[idx_2nd].word.stem.loc.handle);
    if ((dictype == NJ_DIC_TYPE_LEARN) ||
        (dictype == NJ_DIC_TYPE_LEARN_UNIQ)) {
        /* 学習辞書か学習辞書(uniq)の場合 */
        NJ_SET_DIFF_TO_STEM(message->word, NJ_DIFF_SMP_GIJI_LEARN);
    }

    /* 検索カーソルを設定 */
    message->word->stem.loc = message->location->loct;

    return 1;
}

/**
 * 読み文字前方一致判定処理(曖昧検索対応)
 *
 * @param[in]  yomi          読み文字
 * @param[in]  len           読み文字長
 * @param[in]  yomi_buff     処理結果の読み文字
 * @param[in]  charset       あいまい文字セット
 *
 * @retval  1  マッチングする
 * @retval  0  マッチングしない
 */
static NJ_INT16 njg_smp_check_yomi_match(NJ_CHAR *yomi, NJ_UINT16 len, NJ_CHAR *yomi_buff, NJ_CHARSET *charset) {
    NJ_CHAR* dst;
    NJ_UINT16 cnt;
    NJ_UINT16 i;
    NJ_UINT16 to_len = 0;
    NJ_INT16  found = 0;
    NJ_UINT16 start;
    NJ_UINT16 end;

    dst = yomi_buff;
    cnt = 0;
    while (cnt < len) {
        found = 0;
        if (NJG_SMP_CONV_TO_WCHAR(yomi) != NJG_SMP_CONV_TO_WCHAR(dst)) {
            /* マッチングしない場合は曖昧検索でマッチするかチェックする */
            if (charset == NULL) {
                /* あいまい文字セットが指定されていない為不一致とする */
                return 0;
            }
            /* yomiに一致するあいまい文字セットの範囲を２分検索する */
            if (njd_search_charset_range(charset, yomi, &start, &end) == 1) {
                /* 範囲が見つかった */
                for (i = start; i <= end; i++) {
                    to_len = nj_strlen(charset->to[i]);
                    if (nj_strncmp(charset->to[i], dst, to_len) == 0) {
                        /* 曖昧検索で一致する為、一致と見なす */
                        found = 1;
                        break;
                    }
                }
            }
            if (found == 1) {
                /* 曖昧検索で一致した */
                dst += to_len;
            } else {
                /* 曖昧検索でも一致しなかった */
                return 0;
            }
        } else {
            dst++;
        }
        yomi++;
        cnt++;
    }

    return 1;
}

