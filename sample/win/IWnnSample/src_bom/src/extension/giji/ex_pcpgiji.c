/**
 * @file
 *  [拡張]助詞補完予測擬似候補作成辞書
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2020-2026 All Rights Reserved.
 */
#include "ex_pcpgiji.h"
#include "nj_lib.h"
#include "nj_ext.h"
#include "njd.h"
#include "nj_dic.h"

/*****************************
 * 内部用 定義値 *
 *****************************/
#define YOMI_POS_ORIGIN (-1)                        /* 曖昧適用前の読み状態 */
#define CAND_LOOP_LIMIT (NJ_PCP_MAX_RESULT_NUM * 3) /* 候補取得ループ時のループ回数上限 */

/*****************************
 * 内部用 構造体宣言 *
 *****************************/

/**
 * 助詞補完予測用曖昧情報
 */
typedef struct {
    NJ_INT32   pos;       /* <0：曖昧適用前の読み状態。>=0：曖昧適用後の読み状態であり、該当するあいまい文字セットのインデックスを保存。 */
    NJ_UINT16  start;     /* あいまい文字セットでkeyに合致した先頭 */
    NJ_UINT16  end;       /* あいまい文字セットでkeyに合致した末尾 */
    NJ_UINT8   status;    /* 1：曖昧文字が存在する、0：曖昧文字が存在しない */
} NJEX_PCP_AIMAI_INFO;

/*****************************
 * 内部関数 プロトタイプ宣言 *
 *****************************/
static NJ_INT16 njg_pcp_search_word(NJ_CLASS *iwnn, NJ_PCP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message, NJ_DIC_HANDLE handle);
static NJ_INT16 njg_pcp_aimai_search(NJ_CLASS *iwnn, NJ_PCP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message,
                                     NJ_DIC_HANDLE handle, NJ_CHARSET *charset, NJ_CHAR *yomi, NJ_INT8 cand_offset);
static NJ_INT16 njg_pcp_control_aimai_index(NJ_CHARSET *charset, NJEX_PCP_AIMAI_INFO *aimai_info, NJ_CHAR *yomi, NJ_CHAR *aimai_yomi,
                                             NJ_INT8 *cur_node, NJ_INT8 *head_node, NJ_INT8 aimai_tail,NJ_INT8 aimai_offset);
static NJ_INT16 njg_pcp_get_word_info(NJ_PCP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message);
static NJ_INT16 njg_pcp_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PCP_WORK *work, NJ_WORD *word, NJ_CHAR *string, NJ_UINT16 str_size);
static NJ_INT32 njg_pcp_move_aimai_post_pos_supported(NJ_CHARSET *charset, NJEX_PCP_AIMAI_INFO *aimai_info, NJ_INT8 node);
static NJ_INT8  njg_pcp_move_aimai_node(NJ_CHARSET *charset, NJEX_PCP_AIMAI_INFO *aimai_info, NJ_INT8 node, NJ_INT8 node_limit);

/**
 * 助詞補完予測擬似辞書 辞書インタフェース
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
NJ_EXTERN NJ_INT16 njex_pcp_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_PCP_WORK *work;
    NJ_DIC_HANDLE handle = NULL;
    NJ_INT16  ret = 0;    /* 関数戻り値 */

    if ((iwnn == NULL) ||
        (message == NULL)) {
        /* エンジン内部からの呼び出しのため、
           本箇所を通ることはない */
        return 0; /*NCH*/
    }

    if (message->dic_idx >= NJ_MAX_DIC) {
        /* エンジン内部からの呼び出しのため、
           本箇所を通ることはない */
        return 0; /*NCH*/
    }

    /* 助詞補完予測用ワーク領域がない場合は、動作しない。 */
    if (iwnn->option_data.pcp_work == NULL) {
        if (request == NJG_OP_SEARCH) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
        }
        if ((request == NJG_OP_SEARCH_NEXT)     ||
            (request == NJG_OP_GET_WORD_INFO)   ||
            (request == NJG_OP_GET_STROKE)      ||
            (request == NJG_OP_GET_STRING)      ||
            (request == NJG_OP_GET_ADDITIONAL)) {
            /* NJG_OP_SEARCHを完了せずにこのリクエストが来てはいけない */
            return (-1);
        }
        return 0;
    } else {
        /* 作業領域を情報記憶領域として扱う */
        work = (NJ_PCP_WORK*)iwnn->option_data.pcp_work;
    }

    /* 処理要求に応じて作業領域を取得する */
    switch (request) {
    case NJG_OP_SEARCH:
        if (iwnn->dic_set.dic[message->dic_idx].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
            /* 拡張領域がNULLの場合は、候補作成不可とする */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        } else {
            /* 拡張領域に設定されたデータを助詞補完データとして扱う */
            handle = (NJ_DIC_HANDLE)(iwnn->dic_set.dic[message->dic_idx].ext_area[NJ_TYPE_EXT_AREA_DEFAULT]);
        }
        break;

    case NJG_OP_SEARCH_NEXT:
    case NJG_OP_GET_WORD_INFO:
    case NJG_OP_GET_STROKE:
    case NJG_OP_GET_STRING:
        break;

    case NJG_OP_GET_ADDITIONAL:
    case NJG_OP_LEARN:
    case NJG_OP_UNDO_LEARN:
    case NJG_OP_ADD_WORD:
    case NJG_OP_DEL_WORD:
        /* 非対応の操作 */
        return 0;
    default:
        return (-1);
    }

    /* 処理要求に応じた処理を実行 */
    switch (request) {
    case NJG_OP_SEARCH:
        /*
        * 内部状態チェック
        * 下記の条件を全て満たす場合のみ検索を行う
        * ・予測オプションに「解析制限の助詞補完予測有効」
        * ・検索方法が「正引き前方一致検索」
        * ・検索順序が「頻度順」
        * ・API呼び出し状況が「予測API呼び出し中(未変換)」
        * ・予測変換時詳細状態が「前方一致解析(助詞補完予測)」
        * ・連文節変換候補を取得している
        * ・連文節変換候補が2文節以上
        * ・確定バッファに候補の読み文字列が保存されている
        */
        if (((iwnn->environment.option.mode & NJ_PARTICLE_COMPLEMENT_YOSOKU_ON) == 0)   ||
            (message->condition->operation != NJ_CUR_OP_FORE)                           ||
            (message->condition->mode != NJ_CUR_MODE_FREQ)                              ||
            (iwnn->njc_mode != NJC_MODE_NOT_CONVERTED)                                  ||
            (iwnn->environment.type != NJ_ANALYZE_FORWARD_SEARCH_PCP)) {

            /*
            * 上記コメントにある検索を行う条件のうち、以下をチェック
            * ・予測オプションに「解析制限の助詞補完予測有効」
            * ・検索方法が「正引き前方一致検索」
            * ・検索順序が「頻度順」
            * ・API呼び出し状況が「予測API呼び出し中(未変換)」
            * ・予測変換時詳細状態が「前方一致解析(助詞補完予測)」
            */

            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        if ((iwnn->environment.conv_buf.multiple_keep_cnt <= 0)     ||
            (iwnn->environment.conv_buf.multiple_keep_len[0] < 2)   ||
            (work->prev_pcp_fixed_yomi[0] == NJ_CHAR_NUL)) {

            /*
            * 上記コメントにある検索を行う条件のうち、以下をチェック
            * ・連文節変換候補を取得している
            * ・連文節変換候補が2文節以上
            * ・確定バッファに候補の読み文字列が保存されている
            */

            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        /* 初期化 */
        work->count = 0;

        /* 検索処理を行う */
        ret = njg_pcp_search_word(iwnn, work, message, handle);
        if (ret <= 0) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return ret;
        }

        /* 取得候補数の上限チェック */
        if (work->count > NJ_PCP_MAX_RESULT_NUM) {
            /* 上限を超えていたらエラー */
            return (-1);    /* NCH 上限を超えないように制御しながら候補取得している */
        }

        message->location->loct.current      = 0;
        message->location->loct.current_info = 0x10;
        message->location->cache_freq        = work->pcp_result[message->location->loct.current].word.stem.hindo;
        message->location->loct.status       = NJ_ST_SEARCH_READY;
        ret = 1;
        break;

    case NJG_OP_SEARCH_NEXT:
        if ((message->location->loct.current + 1) >= work->count) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return 0;
        }

        message->location->loct.current++;
        message->location->loct.current_info = 0x10;
        message->location->cache_freq        = work->pcp_result[message->location->loct.current].word.stem.hindo;
        ret = 1;
        break;

    case NJG_OP_GET_WORD_INFO:
        ret = njg_pcp_get_word_info(work, message);
        if (ret <= 0) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return ret;
        }
        ret = 0;
        break;

    case NJG_OP_GET_STROKE:
        ret = njg_pcp_get_string(iwnn, request, work, message->word, message->stroke, message->stroke_size);
        break;

    case NJG_OP_GET_STRING:
        ret = njg_pcp_get_string(iwnn, request, work, message->word, message->string, message->string_size);
        break;
    }

    return ret;
}


/**
 * 助詞補完予測候補の作成
 *
 * @param[in]        iwnn       iWnn内部情報(通常は参照のみ)
 * @param[in,out]    work       作業領域
 * @param[in]        message    iWnn←→擬似辞書間でやり取りする情報
 * @param[in]        handle     検索辞書ハンドル
 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 * @retval <0  エラー
 */
static NJ_INT16 njg_pcp_search_word(NJ_CLASS *iwnn, NJ_PCP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message, NJ_DIC_HANDLE handle) {
    NJ_RESULT   *result;                            /* 取得候補 */
    NJ_CHARSET  *charset = NULL;                    /* 曖昧文字セット */
    NJ_WORD     *word;
    NJ_INT16    ylen;                               /* 辞書検索文字列長 */
    NJ_INT16    ret;                                /* 関数戻り値 */
    NJ_UINT16   prev_phr_pos_b;                     /* 辞書検索時の前文節品詞番号。確定バッファの後品詞がこれにあたる */
    NJ_UINT16   prev_ylen, prev_klen;               /* 確定バッファに保存されている候補の読み文字列長と表記文字列長 */
    NJ_CHAR     yomi[NJ_MAX_LEN+NJ_TERM_LEN];       /* 辞書検索文字列 */
    NJ_INT8     cand_offset = 0;                    /* 曖昧候補取得位置オフセット */
    NJ_INT8     i;
    NJ_UINT8    dummy;                              /* ダミー引数 (前方一致検索結果の有無を保存するが、利用しない) */

    /* 前文節(確定バッファ候補)の情報を作成 */
    prev_ylen = nj_strlen(work->prev_pcp_fixed_yomi);
    if (message->condition->ylen < prev_ylen) {
        /* 入力文字列長の方が短ければ、候補取得は行わない */
        return 0;
    }
    prev_klen = RLT_GETREPRLEN(&(work->prev_pcp_fixed_result));

    /* バッファ候補の読み文字列が入力読み文字列に前方一致することを確認 */
    if (nj_strncmp(work->prev_pcp_fixed_yomi, message->condition->yomi, prev_ylen) != 0) {
        return 0;
    }

    if ((prev_ylen > NJ_MAX_LEN) || (prev_klen > NJ_MAX_RESULT_LEN)) {
        /* 最大長を超える */
        return 0;
    }

    /* バッファ候補の後品詞を取得 */
    word = &(work->prev_pcp_fixed_result.word);
    if (NJ_GET_YLEN_FROM_FZK(word) != 0) {
        prev_phr_pos_b = NJ_GET_BPOS_FROM_FZK(word);
    } else {
        prev_phr_pos_b = NJ_GET_BPOS_FROM_STEM(word);
    }

    /* 辞書検索文字列の初期化 */
    yomi[0] = NJ_CHAR_NUL;

    /* 検索条件と辞書情報の初期化 */
    njd_init_search_condition(&(work->cursor.cond));
    for (i = 0; i < NJ_MAX_DIC; i++) {
        njd_clear_dicinfo(&(work->dic_set.dic[i]));
    }

    /* 辞書情報の設定 */
    work->dic_set.rHandle[NJ_MODE_TYPE_HENKAN] = message->dicset->rHandle[NJ_MODE_TYPE_YOSOKU];
    work->dic_set.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    work->dic_set.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
    INIT_KEYWORD_IN_NJ_DIC_SET(&work->dic_set);
    work->dic_set.mode = NJ_CACHE_MODE_NONE;
    work->dic_set.dic->dic_freq[NJ_MODE_TYPE_HENKAN].base = message->location->dic_freq.base;
    work->dic_set.dic->dic_freq[NJ_MODE_TYPE_HENKAN].high = message->location->dic_freq.high;

    /* 検索読み文字列の設定 */
    nj_strcpy(yomi, &(message->condition->yomi[prev_ylen]));
    ylen = nj_strlen(yomi);

    /* 検索条件設定 */
    work->cursor.cond.ds                = &(work->dic_set);
    work->cursor.cond.ds->dic[0].handle = handle;
    work->cursor.cond.ds->dic[0].type   = NJ_DIC_H_TYPE_NORMAL;
    work->cursor.cond.operation         = NJ_CUR_OP_FORE;
    work->cursor.cond.mode              = NJ_CUR_MODE_FREQ;
    work->cursor.cond.yomi              = yomi;
    work->cursor.cond.ylen              = ylen;
    work->cursor.cond.hinsi.prev_bpos   = prev_phr_pos_b;

    ret = njd_search_word(iwnn, &(work->cursor), 0, &dummy);
    if (ret < 0) {
        work->cursor.cond.yomi = NULL;
        return ret;
    } else if (ret > 0) {

        /* 候補取得。なお、呼び出し元でwork->countは0に初期化済み */
        while ((ret = njd_get_word(iwnn, &(work->cursor), &(work->pcp_result[work->count]), 1)) > 0) {

            result = &(work->pcp_result[work->count]);

            /* 読み長表記長チェック */
            if (((prev_ylen + NJ_GET_YLEN_FROM_STEM(&(result->word))) > NJ_MAX_LEN) ||
                ((prev_klen + NJ_GET_KLEN_FROM_STEM(&(result->word))) > NJ_MAX_RESULT_LEN)) {
                    continue;
            }

            work->count++;
            cand_offset = 1;

            if (work->count >= NJ_PCP_MAX_RESULT_NUM) {
                break;
            }
        }

        if (ret < 0) {
            /* エラー発生 */
            return ret; /* NCH */
        }
    }

    /*
     * 辞書検索対象の文字列に対し、
     * 曖昧適用した全パターンの文字列で曖昧検索を行う。
     * ただし、曖昧読みは1文字で定義されているもののみをサポートする。
     */

    charset = iwnn->environment.cursor.cond.charset;
    if (charset == NULL) {
        work->cursor.cond.yomi = NULL;
        /* 曖昧文字セットが指定されていない為、曖昧検索は行わない */
        if ((work->count > 0) && (work->count <= NJ_PCP_MAX_RESULT_NUM)) {
            return 1;
        }
        return 0;
    }

    /* 曖昧検索 */
    ret = njg_pcp_aimai_search(iwnn, work, message, handle, charset, yomi, cand_offset);
    if (ret < 0) {
        /* エラー発生 */
        return ret;
    }

    work->cursor.cond.yomi = NULL;
    if ((work->count > 0) && (work->count <= NJ_PCP_MAX_RESULT_NUM)) {
        return 1;
    }
    return 0;
}


/**
 * 助詞補完予測での曖昧検索
 *
 * @param[in]     iwnn          iWnn内部情報(通常は参照のみ)
 * @param[in,out] work          作業領域
 * @param[in]     message       iWnn←→擬似辞書間でやり取りする情報
 * @param[in]     handle        検索辞書ハンドル
 * @param[in]     charset       あいまい文字セット
 * @param[in]     yomi          曖昧適用前の辞書検索文字列
 * @param[in]     cand_offset   曖昧候補取得位置オフセット
 *
 * @retval   1  曖昧検索を実行して通常終了した
 * @retval   0  曖昧検索を実行していない
 * @retval  <0  エラー
 */
static NJ_INT16 njg_pcp_aimai_search(NJ_CLASS *iwnn, NJ_PCP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message,
                                     NJ_DIC_HANDLE handle, NJ_CHARSET *charset, NJ_CHAR *yomi, NJ_INT8 cand_offset) {

    NJEX_PCP_AIMAI_INFO aimai_info[NJEX_PCP_MAX_AIMAI_TARGET_LEN];  /* 曖昧検索対象内の辞書検索読み文字列に対する曖昧情報 */
    NJ_RESULT   aimai_result;                                       /* 曖昧検索による取得候補 */
    NJ_WORD     *word;
    NJ_INT32    i, j, k;
    NJ_INT16    ylen;                                               /* 検索文字列長 */
    NJ_INT16    aimai_target_len;                                   /* 曖昧検索対象文字列長 */
    NJ_INT16    ret;                                                /* 関数戻り値 */
    NJ_INT16    aimai_loop_cnt;                                     /* 曖昧検索を行った回数 */
    NJ_UINT16   prev_phr_pos_b;                                     /* 辞書検索時の前文節品詞番号。確定バッファの後品詞がこれにあたる */
    NJ_UINT16   prev_ylen, prev_klen;                               /* 確定バッファに保存されている候補の読み文字列長と表記文字列長 */
    NJ_CHAR     aimai_yomi[NJ_MAX_LEN + NJ_TERM_LEN];                 /* 曖昧適用後の辞書検索文字列 */
    NJ_INT8     head_node, cur_node;                                /* 曖昧検索読み文字列作成用インデックス */
    NJ_INT8     aimai_tail = 0;                                     /* 曖昧検索読み文字列作成用インデックス */
    NJ_INT8     aimai_offset = 0;                                   /* 曖昧検索対象の起点を示すオフセット */
    NJ_INT8     aimai_search_case = 1;                              /* 曖昧検索パターンの総数(サポート対象に限定) */
    NJ_INT8     search_case_cnt;                                    /* 1つの読みに対する曖昧検索パターン数を格納(サポート対象に限定) */
    NJ_UINT8    dummy;                                              /* ダミー引数 */
    NJ_UINT8    aimai_flag = 0;                                     /* 曖昧検索要否判定フラッグ (0:不要、1:必要) */
    NJ_UINT8    support_flag;                                       /* サポート対象内の曖昧読みを持つかのフラッグ (0:持たない、1:持つ) */
    NJ_UINT8    max_get_cand_trial_num;                             /* 1回の検索における候補取得の挿入や入れ替えが発生しうる最大回数 */
    NJ_UINT8    get_cand_traial_cnt;                                /* 1回の検索における候補取得の挿入や入れ替えを試行した回数 */

    /* 曖昧検索対象文字列長の設定 */
    ylen = nj_strlen(yomi);
    if (ylen < NJEX_PCP_MAX_AIMAI_TARGET_LEN) {
        aimai_target_len = ylen;
    } else {
        aimai_target_len = NJEX_PCP_MAX_AIMAI_TARGET_LEN;
    }

    /* 曖昧検索対象内の曖昧情報取得・初期化 */
    for (i = 0, j = 0; (i < ylen) && (j < aimai_target_len); i++) {

        aimai_info[j].pos = YOMI_POS_ORIGIN;
        search_case_cnt = 1;

        /* 曖昧文字が設定されているかを確認 */
        aimai_info[j].status = (NJ_UINT8)njd_search_charset_range (charset, &yomi[i], &aimai_info[j].start, &aimai_info[j].end);

        if (aimai_info[j].status <= 0) {
            /* 曖昧文字なし */
            aimai_info[j].start = 0;
            aimai_info[j].end   = 0;
        } else {
            /* 曖昧文字あり */

            /* 確認中の読み文字に対する各曖昧文字がサポート対象内かを確認 */
            for (support_flag = 0, k = aimai_info[j].start; k <= aimai_info[j].end; k++) {
                if (nj_strlen(charset->to[k]) == 1) {
                    /* サポート対象内の曖昧読みであった場合 */
                    support_flag = 1;
                    search_case_cnt++;
                    continue;
                }
            }
            if (support_flag == 0) {
                /* サポート対象内の曖昧読みを持っていなかった場合は曖昧読みが無いものとする */
                aimai_info[j].status = 0;
                aimai_info[j].start  = 0;
                aimai_info[j].end    = 0;
            }

            if ((aimai_flag <= 0) && (support_flag == 1)) {
                /* 辞書検索対象の読み時列における曖昧検索対象の起点をオフセットとして設定 */
                aimai_offset = (NJ_INT8)i;
                aimai_flag   = 1;
            }
            if (support_flag == 1) {
                /* サポート範囲内の曖昧定義を持つインデックスの末尾に設定 */
                aimai_tail = (NJ_INT8)j;
            }

            /*
            * 曖昧検索対象の各読み文字に対して(通常の読み + サポート対象内の曖昧読みの個数)を
            * それぞれ乗算することにより、曖昧検索対象読み文字列の全パターン数を計上
            */
            aimai_search_case = aimai_search_case * search_case_cnt;
        }

        if (aimai_flag > 0) {
            j++;
        }
    }

    if (aimai_flag <= 0) {
        return 0;
    }

    /* 曖昧検索文字列を曖昧適用前の辞書検索文字列で初期化 */
    nj_strcpy(aimai_yomi, yomi);

    /* 前文節(確定バッファ候補)の情報を作成 */
    prev_ylen = nj_strlen(work->prev_pcp_fixed_yomi);
    prev_klen = RLT_GETREPRLEN(&(work->prev_pcp_fixed_result));

    /* バッファ候補の後品詞を取得 */
    word = &(work->prev_pcp_fixed_result.word);
    if (NJ_GET_YLEN_FROM_FZK(word) != 0) {
        prev_phr_pos_b = NJ_GET_BPOS_FROM_FZK(word);
    } else {
        prev_phr_pos_b = NJ_GET_BPOS_FROM_STEM(word);
    }

    /* 曖昧検索により取得した候補の挿入や入れ替えが発生しうる最大値を設定 */
    max_get_cand_trial_num = NJ_PCP_MAX_RESULT_NUM - cand_offset;

    /* 曖昧適用前の状態での検索はスキップし、最初に検索すべき曖昧読み状態に設定 */
    aimai_info[aimai_tail].pos = njg_pcp_move_aimai_post_pos_supported(charset, aimai_info, aimai_tail);
    aimai_info[aimai_tail].pos++;

    /* 曖昧検索パターンの総数は計上時に曖昧適用前のパターンも含まれるため、ここで曖昧適用パターンのみの数に調整 */
    aimai_search_case--;

    /*
     * 曖昧検索対象内の全曖昧文字列パターンで検索・候補取得
     */
    for (aimai_loop_cnt = 0, head_node = aimai_tail, cur_node = aimai_tail;
         (aimai_loop_cnt < aimai_search_case) && (cur_node >= head_node) && (head_node >= 0); aimai_loop_cnt++) {

        /* 曖昧検索文字列の設定 */
        if ((aimai_info[cur_node].status == 1) && (aimai_info[cur_node].pos >= 0)) {
            aimai_yomi[aimai_offset + cur_node] = *(charset->to[aimai_info[cur_node].pos]);
        }

        if ((aimai_info[head_node].status == 1) && (aimai_info[head_node].pos >= 0)) {
            aimai_yomi[aimai_offset + head_node] = *(charset->to[aimai_info[head_node].pos]);
        }

        /* 検索情報初期化 */
        njd_init_search_condition(&(work->cursor.cond));
        for (i = 0; i < NJ_MAX_DIC; i++) {
            njd_clear_dicinfo(&(work->dic_set.dic[i]));
        }
        work->dic_set.rHandle[NJ_MODE_TYPE_HENKAN] = message->dicset->rHandle[NJ_MODE_TYPE_YOSOKU];
        work->dic_set.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
        work->dic_set.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
        INIT_KEYWORD_IN_NJ_DIC_SET(&work->dic_set);
        work->dic_set.mode = NJ_CACHE_MODE_NONE;
        work->dic_set.dic->dic_freq[NJ_MODE_TYPE_HENKAN].base = message->location->dic_freq.base;
        work->dic_set.dic->dic_freq[NJ_MODE_TYPE_HENKAN].high = message->location->dic_freq.high;

        /* 検索条件設定 */
        work->cursor.cond.ds                = &(work->dic_set);
        work->cursor.cond.ds->dic[0].handle = handle;
        work->cursor.cond.ds->dic[0].type   = NJ_DIC_H_TYPE_NORMAL;
        work->cursor.cond.operation         = NJ_CUR_OP_FORE;
        work->cursor.cond.mode              = NJ_CUR_MODE_FREQ;
        work->cursor.cond.yomi              = aimai_yomi;
        work->cursor.cond.ylen              = ylen;
        work->cursor.cond.hinsi.prev_bpos   = prev_phr_pos_b;

        /* 辞書検索を行い、頻度値の降順ソートになるように候補を取得 */
        ret = njd_search_word(iwnn, &(work->cursor), 0, &dummy);
        if (ret < 0) {
            /* エラー発生 */
            work->cursor.cond.yomi = NULL;
            return ret;
        } else if (ret > 0) {
            /* 曖昧検索候補取得 */
            for (i = 0, get_cand_traial_cnt = 0;
                 (i < CAND_LOOP_LIMIT) && (get_cand_traial_cnt < max_get_cand_trial_num); i++) {

                ret = njd_get_word(iwnn, &(work->cursor), &aimai_result, 1);

                if (ret < 0) {
                    /* エラー発生 */
                    return ret; /* NCH */
                } else if (ret == 0) {
                    /* 取得候補なしのため、以降のループ内処理は不要 */
                    break;
                }

                /* 読み長表記長チェック */
                if (((prev_ylen + NJ_GET_YLEN_FROM_STEM(&(aimai_result.word))) > NJ_MAX_LEN) ||
                    ((prev_klen + NJ_GET_KLEN_FROM_STEM(&(aimai_result.word))) > NJ_MAX_RESULT_LEN)) {
                        continue;
                }

                /* 曖昧検索取得候補と取得済み候補との入れ替え */
                for (j = cand_offset; j < NJ_PCP_MAX_RESULT_NUM; j++) {
                    if (j < (NJ_INT32)work->count) {
                        /* 比較する取得済み候補が残っている場合 */
                        if (aimai_result.word.stem.hindo <= work->pcp_result[j].word.stem.hindo) {
                            /* 取得済み候補より頻度値が低い場合、次の取得済み候補との比較に移る */
                            continue;
                        } else {
                            if (work->count < NJ_PCP_MAX_RESULT_NUM) {
                                /* 取得候補枠にまだ空きがあるため、取得済み候補で一番頻度値が低いものを1つ後ろにずらす */
                                njd_init_word(&(work->pcp_result[work->count].word));
                                nj_memcpy((NJ_UINT8*)&(work->pcp_result[work->count]),
                                          (NJ_UINT8*)&(work->pcp_result[work->count - 1]), sizeof(NJ_RESULT));
                                /* 入れ替えではなく挿入処理になるため、候補取得数をカウントアップ */
                                work->count++;
                            }
                            /* 取得済み候補を頻度値の降順でソート */
                            for (k = (NJ_INT32)(work->count) - 1; k > j; k--) {
                                /* 入れ替え対象となる箇所(jの位置)以降にある取得済み候補を1つ後ろにずらす */
                                njd_init_word(&(work->pcp_result[k].word));
                                nj_memcpy((NJ_UINT8*)&(work->pcp_result[k]),
                                          (NJ_UINT8*)&(work->pcp_result[k - 1]), sizeof(NJ_RESULT));
                            }
                        }
                    } else {
                        /*
                        * 助詞補完予測擬似候補の枠にまだ空きがあり、取得済み候補のどれよりも頻度値が低い場合。
                        * 入れ替えではなく挿入処理になるため、候補取得数をカウントアップ
                        */
                        work->count++;
                    }
                    /*
                    * 取得候補枠の空きがある箇所への挿入、または頻度値降順ソート後の取得済み候補と入れ替える
                    * なお、j >= work->countを満たしつつ上限まで候補取得済みの場合は継続条件から外れるため、ここは通らない
                    */
                    njd_init_word(&(work->pcp_result[j].word));
                    nj_memcpy((NJ_UINT8*)&(work->pcp_result[j]), (NJ_UINT8*)&aimai_result, sizeof(NJ_RESULT));

                    /* 取得候補の挿入、または入れ替え完了 */
                    break;
                }

                /* ここを通るときには候補取得を試行しているため、カウントアップ */
                get_cand_traial_cnt++;
                if (j >= NJ_PCP_MAX_RESULT_NUM) {
                    /*
                    * 候補の追加挿入や取得済み候補との入れ替えが行われなかった場合、
                    * 頻度値でソートしていて頻度値順で検索を行っていることから、次候補以降も同様になるためスキップ
                    */
                    break;
                }
            }
        }

        /*
        * 曖昧検索文字列設定のための各インデックス制御
        */
        ret = njg_pcp_control_aimai_index(charset, aimai_info, yomi, aimai_yomi, &cur_node, &head_node, aimai_tail, aimai_offset);
        if (ret == 0) {
            /* 全パターンの曖昧検索が完了したため、ループから脱出 */
            break;
        }
    }
    /* 全パターンの曖昧検索完了 */

    /* 曖昧検索の読み情報はローカル変数のアドレスのため、元の辞書検索読み文字列に統一 */
    yomi = &(message->condition->yomi[prev_ylen]);
    for (i = 0; i < (NJ_INT32)work->count; i++) {
        work->pcp_result[i].word.yomi = yomi;
        work->pcp_result[i].word.stem.input_len = (NJ_INT8)ylen;
    }
    work->cursor.cond.yomi = NULL;

    return 1;
}


/**
 * 曖昧検索文字列設定のための各インデックス制御
 *
 * @param[in]       charset               あいまい文字セット
 * @param[in,out]   aimai_info            助詞補完予測用曖昧情報
 * @param[in]       yomi                  曖昧適用前の辞書検索読み文字列
 * @param[in,out]   aimai_yomi            曖昧適用後の辞書検索読み文字列
 * @param[in,out]   cur_node, head_node   曖昧検索読み文字列作成用インデックス
 * @param[in]       aimai_tail            曖昧読みを持つ末尾を指すインデックス
 * @param[in]       aimai_offset          曖昧検索対象の起点を示すオフセット
 *
 * @retval  0   曖昧検索ループ終了
 * @retval  1   曖昧検索ループ継続
 */
static NJ_INT16 njg_pcp_control_aimai_index(NJ_CHARSET *charset, NJEX_PCP_AIMAI_INFO *aimai_info, NJ_CHAR *yomi, NJ_CHAR *aimai_yomi,
                                             NJ_INT8 *cur_node, NJ_INT8 *head_node, NJ_INT8 aimai_tail, NJ_INT8 aimai_offset) {

    /*
    * cur_nodeが指す先の状態遷移とインデックス制御
    */

    if (*cur_node < aimai_tail) {
        /* aimai_tail以外を曖昧読み状態にした時(リセット時ではない)の検索終了時 */
        *cur_node = aimai_tail;
    }

    /* 読み状態をサポート対象となる次の曖昧読みになるまで遷移させる */
    if (aimai_info[*cur_node].status == 1) {
        aimai_info[*cur_node].pos = njg_pcp_move_aimai_post_pos_supported(charset, aimai_info, *cur_node);
    }
    if (aimai_info[*cur_node].pos < aimai_info[*cur_node].end) {
        /* cur_nodeが指すインデックスで検索すべき曖昧読み状態がまだ残っている場合 */
        aimai_info[*cur_node].pos++;
        return 1;
    }

    /* cur_nodeが現在指しているインデックスでサポート対象の曖昧読み状態をすべて検索し終えていた場合 */

    if (*cur_node > *head_node) {
        /*
        * cur_nodeが指すインデックスの曖昧検索状態が完了した場合、
        * 読み状態と検索文字列を曖昧適用前のものにリセットしてから
        * 1つ後ろのインデックスに移動する
        */
        aimai_info[*cur_node].pos = YOMI_POS_ORIGIN;
        aimai_yomi[aimai_offset + *cur_node] = yomi[aimai_offset + *cur_node];
        *cur_node = *cur_node - 1;

        /* cur_nodeの移動先が以下条件のいずれか合致するまで前方移動
        *  [cur_nodeの前方移動が停止するインデックスの条件]
        *  ・サポートする曖昧読みを持つ
        *  ・head_nodeと同じインデックス
        */
        *cur_node = njg_pcp_move_aimai_node(charset, aimai_info, *cur_node, *head_node);
    }

    /*
    * ノードのスキップが行われる可能性を考慮して、
    * 再度cur_nodeがhead_nodeと同じ位置を指しているか確認
    */
    if (*cur_node > *head_node) {
        /*
        * 移動先がhead_nodeより後方の場合、
        * cur_nodeの移動先が指す読み状態の中で、サポート対象となる最初の曖昧読み状態に遷移
        */
        aimai_info[*cur_node].pos++;
        return 1;
    }

    /* cur_nodeがhead_nodeと同じインデックスを指している場合 */
    *cur_node = aimai_tail;

    /*
    * head_nodeが指す先の状態遷移とインデックス制御
    */

    /* 読み状態をサポート対象となる次の曖昧読みになるまで遷移させる */
    if (aimai_info[*head_node].status == 1) {
        aimai_info[*head_node].pos = njg_pcp_move_aimai_post_pos_supported(charset, aimai_info, *head_node);
    }
    if (aimai_info[*head_node].pos < aimai_info[*head_node].end) {
        /* head_nodeが指すインデックスで検索すべき曖昧読み状態がまだ残っている場合 */
        aimai_info[*head_node].pos++;
        return 1;
    }
    /* head_nodeが現在指しているインデックスでサポート対象の曖昧読み状態をすべて検索し終えていた場合 */

    if (*head_node <= 0) {
        /* 曖昧検索完了 */
        return 0;
    }

    /*
    * head_nodeが指すインデックスの曖昧検索状態が完了した場合、
    * 読み状態と検索文字列を曖昧適用前のものにリセットしてから、1つ後ろのインデックスに移動
    */
    aimai_info[*head_node].pos = YOMI_POS_ORIGIN;
    aimai_yomi[aimai_offset + *head_node] = yomi[aimai_offset + *head_node];
    *head_node = *head_node - 1;

    /* head_nodeの移動先が以下条件のいずれかに合致するまで前方移動
    *  [head_nodeの前方移動が停止するインデックスの条件]
    *  ・サポートする曖昧読みを持つ
    *  ・aimai_infoの先頭(値は0)
    */
    *head_node = njg_pcp_move_aimai_node(charset, aimai_info, *head_node, (-1));

    if (*head_node >= 0) {
        /*
        * 移動先が先頭、またはそれ以後の場合
        * head_nodeの移動先が指す読み状態の中で、サポート対象となる最初の曖昧読み状態に遷移
        */
        aimai_info[*head_node].pos++;
    } else{
        /*
        * スキップ処理によって曖昧検索が完了したと判定された場合の処理。
        * 「サポートする曖昧読みを持つインデックスを起点として曖昧検索を行う」
        * という前提が変わらなければ、上部のreturn 0を通るため、ここは通らない
        */
        return 0;   /* NCH */
    }

    /* head_nodeの移動先に検索すべき曖昧読み状態があった場合 */
    return 1;
}


/**
 * サポート対象となる曖昧読み状態の1つ手前まで遷移
 *
 * @param[in]       charset       あいまい文字セット
 * @param[in,out]   aimai_info    助詞補完予測用曖昧情報
 * @param[in]       node          遷移対象の読み状態を指すノード
 *
 * @retval  >= -1  遷移すべき曖昧読み状態の1つ手前
 * @retval  <  -1  ノードの参照先が曖昧読みを持たない
 */
static NJ_INT32 njg_pcp_move_aimai_post_pos_supported(NJ_CHARSET *charset, NJEX_PCP_AIMAI_INFO *aimai_info, NJ_INT8 node) {
    NJ_INT32 pos = YOMI_POS_ORIGIN; /* 返り値。次に遷移すべき読み状態の1つ手前の値を保持 */


    if (aimai_info[node].status != 1) {
        /* 呼び出し元でチェックしてから呼び出しているため、ここは通らない */
        return (-2);    /* NCH */
    }

    /* 次の曖昧読み状態の手前になるように、遷移先の読み状態を初期化 */
    if (aimai_info[node].pos < aimai_info[node].start) {
        pos = aimai_info[node].start - 1;
    } else {
        pos = aimai_info[node].pos;
    }

    /* サポートする長さの曖昧文字になるか、最後の曖昧文字状態になるまでループ */
    for (; pos < aimai_info[node].end; pos++) {
        if (nj_strlen(charset->to[pos + 1]) == 1){
            break;
        }
    }
    return pos;
}


/**
 * 曖昧検索用インデックスの遷移先が停止条件に該当するまで前方移動
 *
 * @param[in]       charset       あいまい文字セット
 * @param[in, out]  aimai_info    助詞補完予測用曖昧情報
 * @param[in, out]  node          移動対象となるノード
 * @param[in]       node_limit    ノードの移動停止条件であるインデックス
 *
 * @retval >= 0 ノードの遷移先インデックス
 * @retval <  0 曖昧検索完了状態
 */
static NJ_INT8 njg_pcp_move_aimai_node(NJ_CHARSET *charset, NJEX_PCP_AIMAI_INFO *aimai_info, NJ_INT8 node, NJ_INT8 node_limit) {

    /*
    * nodeが指しているインデックスがサポート対象内の曖昧読みを持つか判定し、
    * 持っていない場合はスキップする。
    * スキップ処理後、nodeが指しているインデックスの読み状態は
    * 遷移すべき状態の1つ手前を指している。
    */

    for (; (node > node_limit) && (node >= 0); node--) {
        if (aimai_info[node].status != 1) {
            /* 曖昧読みを持たないインデックスはスキップ */
            continue;
        }

        /* 移動先で、サポートしている曖昧読み状態の1つ手前まで読み状態を遷移 */
        aimai_info[node].pos = njg_pcp_move_aimai_post_pos_supported(charset, aimai_info, node);

        if (aimai_info[node].pos < aimai_info[node].end) {
            break;
        }

        /*
        * 移動先でサポートしている曖昧読みがなかった場合
        * 読み状態を曖昧適用前に設定し、次のノードに移る
        */
        aimai_info[node].pos = YOMI_POS_ORIGIN;
    }
    return node;
}


/**
 * 単語情報の作成
 *
 * @param[in]     work       作業領域
 * @param[in]     message    iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 */
static NJ_INT16 njg_pcp_get_word_info(NJ_PCP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_RESULT   *result;                        /* 単語情報の取得元候補 */
    NJ_UINT32   current;                        /* 単語情報を取得する検索位置 */
    NJ_UINT16   len;                            /* 各種文字列長 */

    /* 検索位置 */
    current = message->location->loct.current;
    if (current >= NJ_PCP_MAX_RESULT_NUM) {
        /* 取得可能な候補数を超えているため、エラー */
        return (-1);
    }
    if (current >= work->count) {
        /* 候補なし */
        return 0;
    }

    /* 補完候補を格納 */
    result = &(work->pcp_result[current]);

    /* 擬似候補を作成しつつ、各自立語情報を登録 */
    len = RLT_GETYOMILEN(&(work->prev_pcp_fixed_result)) + NJ_GET_YLEN_FROM_STEM(&(result->word));
    NJ_SET_YLEN_TO_STEM(message->word, len);

    len = RLT_GETREPRLEN(&(work->prev_pcp_fixed_result)) + NJ_GET_KLEN_FROM_STEM(&(result->word));
    NJ_SET_KLEN_TO_STEM(message->word, len);

    len = RLT_GETYOMILEN(&(work->prev_pcp_fixed_result)) + NJ_GET_INPUT_LEN_FROM_STEM(&(result->word));
    NJ_SET_INPUT_LEN_TO_STEM(message->word, (NJ_UINT8)len);

    NJ_SET_FPOS_TO_STEM(message->word, NJ_GET_FPOS_FROM_STEM(&(work->prev_pcp_fixed_result.word)));
    NJ_SET_BPOS_TO_STEM(message->word, NJ_GET_BPOS_FROM_STEM(&(result->word)));
    NJ_SET_TYPE_TO_STEM(message->word, NJ_TYPE_UNDEFINE);
    NJ_SET_DIFF_TO_STEM(message->word, NJ_DIFF_PCP_GIJI);
    NJ_SET_FREQ_TO_STEM(message->word, message->location->cache_freq);

    /* 検索カーソルを設定 */
    message->word->stem.loc = message->location->loct;

    return 1;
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
static NJ_INT16 njg_pcp_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PCP_WORK *work, NJ_WORD *word, NJ_CHAR *string, NJ_UINT16 str_size) {
    NJ_UINT32   current;        /* 単語情報を設定する検索位置 */
    NJ_INT16    ret;            /* 関数戻り値 */
    NJ_UINT16   buf_size;       /* 格納バッファサイズ */
    NJ_CHAR     *get_str_start; /* 文字列を取得する開始位置を示すポインタ */

    /* 現在の検索位置を取得 */
    current = word->stem.loc.current;
    if (current >= NJ_PCP_MAX_RESULT_NUM) {
        /* 取得可能な候補数を超えているため、エラー */
        return (-1);
    }
    if (current >= work->count) {
        /* 候補なし */
        return 0;
    }
    /* 文字列操作開始位置と格納バッファサイズを設定 */
    get_str_start = string;
    buf_size = str_size;

    if (request == NJG_OP_GET_STRING) {

        /* 格納バッファのサイズチェック */
        if (buf_size < ((NJ_GET_KLEN_FROM_STEM(word) + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納バッファが不足している場合はエラー */
            return (-1);
        }

        /* 確定バッファの候補表記を取得 */
        ret = njc_get_candidate(iwnn, &(work->prev_pcp_fixed_result), get_str_start, buf_size);
        if (ret <= 0) {
            return ret; /* NCH */
        }
        buf_size        = buf_size - (ret * sizeof(NJ_CHAR));
        get_str_start   = get_str_start + ret;
        *get_str_start  = NJ_CHAR_NUL;

        /* 確定バッファの候補表記の後ろに助詞補完予測の候補表記を取得することで、助詞補完予測擬似候補の表記文字列を作成 */
        ret = njd_get_candidate(iwnn, &(work->pcp_result[current]), get_str_start, buf_size);
        if (ret <= 0) {
            return ret; /* NCH */
        }

    } else {

        /* 格納バッファのサイズチェック */
        if (buf_size < (NJ_GET_YLEN_FROM_STEM(word) + NJ_TERM_LEN) * sizeof(NJ_CHAR)) {
            /* 格納バッファが不足している場合はエラー */
            return (-1);
        }

        /* 確定バッファの読み文字列を取得 */
        ret = njc_get_stroke(iwnn, &(work->prev_pcp_fixed_result), get_str_start, buf_size);
        if (ret <= 0) {
            return ret; /* NCH */
        }
        buf_size        = buf_size - (ret * sizeof(NJ_CHAR));
        get_str_start   = get_str_start + ret;
        *get_str_start  = NJ_CHAR_NUL;

        /* 確定バッファの読み文字列の後ろに助詞補完予測の読み文字列を取得することで、助詞補完予測擬似候補の読み文字列を作成 */
        ret = njd_get_stroke(iwnn, &(work->pcp_result[current]), get_str_start, buf_size);
        if (ret <= 0) {
            return ret; /* NCH */
        }
    }

    /* 上限範囲チェックは候補取得時に実施済みのため不要 */
    return nj_strlen(string);
}

