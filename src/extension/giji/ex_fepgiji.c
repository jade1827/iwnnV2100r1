/**
 * @file
 *  [拡張]定型表現予測擬似候補作成辞書
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2026 All Rights Reserved.
 */
#include "nj_lib.h"
#include "ex_fepgiji.h"
#include "nj_ext.h"
#include "njd.h"
#include "nj_dic.h"
#include "nj_err.h"
#include "ex_filter.h"


 /************************************************/
 /*              define  宣  言                  */
 /************************************************/
#define NJG_FEP_LOP_NUM_MAX         100000      /* 辞書検索ループ上限数 100000    */
#define NJG_FEP_MIN_LEFT_YOMI_LEN        3      /* 繋がり元語彙 最低読み文字列長  */

/*****************************
 * 内部用 定義値 *
 *****************************/


 /*****************************
  * 内部関数 プロトタイプ宣言 *
  *****************************/
static NJ_INT16 njg_fep_search_word(NJ_CLASS *iwnn, NJ_FEP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message, NJ_DIC_HANDLE handle);
static NJ_INT16 njg_fep_get_word_info(NJ_FEP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message);
static NJ_INT16 njg_fep_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_FEP_WORK *work, NJ_WORD *word, NJ_CHAR *string, NJ_UINT16 str_size);
static NJ_INT16 njg_fep_set_previous_info(NJ_CLASS *iwnn, NJ_LEARN_WORD_INFO *tmp_selection_data, NJ_CURSOR *tmp_cursor, NJ_RESULT *result, NJ_UINT8 idx);
static NJ_VOID  njg_fep_set_search_dic(NJ_CLASS *iwnn, NJ_DIC_SET *search_dics);
static NJ_INT16 njg_fep_filter_phase1_left(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
static NJ_INT16 njg_fep_filter_phase1_right(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
static NJ_INT16 njg_fep_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);

/**
 * 定型表現予測擬似辞書 辞書インタフェース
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
NJ_EXTERN NJ_INT16 njex_fep_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_FEP_WORK     *work = NULL;
    NJ_VOID         *tmp_phase1_filter;  /* 辞書引きフィルタ一時保存           */
    NJ_VOID         *tmp_phase1_option;  /* 辞書引きフィルタオプション一時保存 */
    NJ_VOID         *tmp_phase3_filter;  /* 統合辞書フィルタ一時保存           */
    NJ_VOID         *tmp_phase3_option;  /* 統合辞書フィルタオプション一時保存 */
    NJ_DIC_HANDLE   handle = NULL;
    NJ_INT16        ret = 0;             /* 関数戻り値 */


    if ((iwnn == NULL) ||
        (message == NULL)) {
        /* エンジン内部からの呼び出しのため、
           本箇所を通ることはない */
        return 0; /* NCH */
    }

    if (message->dic_idx >= NJ_MAX_DIC) {
        /* エンジン内部からの呼び出しのため、
           本箇所を通ることはない */
        return 0; /* NCH */
    }

    /* NJ_OPTIONに定義しているワーク領域をここで取得する */
    work = (NJ_FEP_WORK*)(iwnn->option_data.fep_work);

    /* 定型表現予測用ワーク領域がない場合は、動作しない。 */
    if (work == NULL) {
        if (request == NJG_OP_SEARCH) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
        }
        if ((request == NJG_OP_SEARCH_NEXT) ||
            (request == NJG_OP_GET_WORD_INFO) ||
            (request == NJG_OP_GET_STROKE) ||
            (request == NJG_OP_GET_STRING)) {
            /* ワーク領域がない場合に、NJG_OP_SEARCHを完了せずにこれらのリクエストが来てはいけない */
            return (-1);
        }
        return 0;
    }

    /* 処理要求に応じた処理を実行 */
    switch (request) {
    case NJG_OP_SEARCH:
       /*
        * 内部状態チェック
        * 下記の条件を全て満たす場合のみ検索を行う
        * ・検索方法が「正引き前方一致検索」
        * ・検索順序が「頻度順」
        * ・API呼び出し状況が「予測API呼び出し中(未変換)」
        * ・予測変換時詳細状態が「前方一致解析(定型表現予測擬似候補)状態」
        */
        if ((message->condition->operation != NJ_CUR_OP_FORE) ||
            (message->condition->mode != NJ_CUR_MODE_FREQ) ||
            (iwnn->njc_mode != NJC_MODE_NOT_CONVERTED) ||
            (iwnn->environment.type != NJ_ANALYZE_FORWARD_SEARCH_FEP)) {
            /* 条件に当てはまらない場合はエラー */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        /* フィルタの退避 */
        tmp_phase1_filter = iwnn->option_data.phase1_filter;
        tmp_phase1_option = iwnn->option_data.phase1_option;
        tmp_phase3_filter = iwnn->option_data.phase3_filter;
        tmp_phase3_option = iwnn->option_data.phase3_option;
        /*
         * フィルタの設定
         *   - フィルタリング関数ポインタ   : フィルター関数
         *   - フィルタリング関数オプション : iWnn←→擬似辞書間でやり取りする情報
         */
        iwnn->option_data.phase1_filter = (NJ_VOID *)njg_fep_filter_phase1_left;
        iwnn->option_data.phase1_option = (NJ_VOID *)message;
        iwnn->option_data.phase3_filter = (NJ_VOID *)njg_fep_filter_phase3;
        iwnn->option_data.phase3_option = (NJ_VOID *)message;

        /* 検索処理を行う */
        ret = njg_fep_search_word(iwnn, work, message, handle);

        /* iwnnフィルターの復元 */
        iwnn->option_data.phase1_filter = (NJ_VOID *)tmp_phase1_filter;
        iwnn->option_data.phase1_option = (NJ_VOID *)tmp_phase1_option;
        iwnn->option_data.phase3_filter = (NJ_VOID *)tmp_phase3_filter;
        iwnn->option_data.phase3_option = (NJ_VOID *)tmp_phase3_option;

        if (ret <= 0) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return ret;
        }

        /* 取得候補数の上限チェック */
        if (work->count > NJ_FEP_MAX_RESULT_NUM) {
            /* 上限を超えていたらエラー */
            return (-1);    /* NCH 上限を超えないように制御しながら候補取得している */
        }

       /*
        * 出力情報を設定する
        * ・1つ目の候補であるため候補IDを 0 に設定
        * ・文節数情報を固定値 0x10 に指定
        * ・候補単語の辞書頻度値を設定
        * ・検索結果状態を「完全一致あり」に設定
        */
        message->location->loct.current = 0;
        message->location->loct.current_info = 0x10;
        message->location->cache_freq = work->fep_cache_freq[message->location->loct.current];
        message->location->loct.status = NJ_ST_SEARCH_READY;
        ret = 1;
        break;

    case NJG_OP_SEARCH_NEXT:
        /* 候補 ID < 検索結果保存件数 であることを確認する */
        if ((message->location->loct.current + 1) >= work->count) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;

            return 0;
        }

        /*2つ目以降の候補となるため、候補IDは1ずつ増やす */
        message->location->loct.current++;
        message->location->loct.current_info = 0x10;
        message->location->cache_freq = work->fep_cache_freq[message->location->loct.current];
        ret = 1;
        break;

    case NJG_OP_GET_WORD_INFO:
        ret = njg_fep_get_word_info(work, message);
        if (ret <= 0) {
            /* NJG_OP_SEARCH_NEXTにて確認済みのため、
               本箇所を通ることはない */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT; /* NCH */
            return ret; /* NCH */
        }
        ret = 0;
        break;

    case NJG_OP_GET_STROKE:
        ret = njg_fep_get_string(iwnn, request, work, message->word, message->stroke, message->stroke_size);
        break;

    case NJG_OP_GET_STRING:
        ret = njg_fep_get_string(iwnn, request, work, message->word, message->string, message->string_size);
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

    return ret;
}


/**
 * 定型表現予測候補の作成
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

static NJ_INT16 njg_fep_search_word(NJ_CLASS *iwnn, NJ_FEP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message, NJ_DIC_HANDLE handle) {
    NJ_CHAR     *input = NJ_CHAR_NUL;                                                           /* 入力文字列を格納 */
    NJ_DIC_SET  tmp_dicset;                                                                     /* 辞書セット保持用 */
    NJ_RESULT   result_left;                                                                    /* 定型表現予測処理結果(繋がり元) */
    NJ_RESULT   result_right;                                                                   /* 定型表現予測処理結果(繋がり先) */
    NJ_INT32    lop_cnt;                                                                        /* 辞書検索回数ループカウント用 */
    NJ_CHAR     fore_search_yomi[NJG_FEP_MIN_LEFT_YOMI_LEN + 1] = { NJ_CHAR_NUL };              /* (繋がり元)候補取得時に前方一致を行う文字列格納用 */
    NJ_CHAR     buf_hyoki_left[NJ_MAX_RESULT_LEN + NJ_TERM_LEN] = { NJ_CHAR_NUL };              /* 取得できた(繋がり元)候補表記のバッファ格納用 */
    NJ_CHAR     buf_hyoki_right[NJ_MAX_RESULT_LEN + NJ_TERM_LEN] = { NJ_CHAR_NUL };             /* 取得できた(繋がり先)候補表記のバッファ格納用 */
    NJ_CHAR     buf_yomi_left[NJ_MAX_LEN + NJ_TERM_LEN] = { NJ_CHAR_NUL };                      /* 取得できた(繋がり元)候補読みのバッファ格納用 */
    NJ_CHAR     buf_yomi_right[NJ_MAX_LEN + NJ_TERM_LEN] = { NJ_CHAR_NUL };                     /* 取得できた(繋がり先)候補読みのバッファ格納用 */
    NJ_CHAR     full_hyoki_str[NJ_MAX_RESULT_LEN + NJ_TERM_LEN] = { NJ_CHAR_NUL };              /* 取得できた候補全体の表記格納用 */
    NJ_CHAR     full_yomi_str[NJ_MAX_LEN + NJ_TERM_LEN] = { NJ_CHAR_NUL };                      /* 取得できた候補全体の読み格納用 */
    NJ_INT16    ret = 0;                                                                        /* 関数戻り値 */
    NJ_UINT16   input_len = 0;                                                                  /* 入力文字列長 */
    NJ_UINT16   full_yomi_len = 0;                                                              /* 候補全体の累積読み文字列長格納用 */
    NJ_UINT16   full_hyoki_len = 0;                                                             /* 候補全体の累積表記文字列長格納用 */
    NJ_UINT16   yomi_len_left = 0;                                                              /* (繋がり元)候補の読み文字列長格納用 */
    NJ_UINT16   yomi_len_right[NJ_MAX_RELATION_SEGMENT] = { 0 };                                /* (繋がり先)候補の読み文字列長格納用 */
    NJ_UINT16   hyoki_len_left = 0;                                                             /* (繋がり元)候補の表記文字列長格納用 */
    NJ_UINT16   hyoki_len_right[NJ_MAX_RELATION_SEGMENT] = { 0 };                               /* (繋がり先)候補の表記文字列長格納用 */
    NJ_UINT16   char_idx;                                                                       /* 文字列長分の配列ループカウント用 */
    NJ_UINT8    target_right_seg_idx = 0;                                                       /* 繋がり先の検索対象文節(0〜4) */
    NJ_UINT8    i;                                                                              /* ループカウント用 */
    NJ_UINT8    exit_flag = 1;                                                                  /* 辞書検索結果 前方一致候補有無フラグ */
    NJ_UINT8    not_conv_str_exist_flag = 0;                                                    /* 未変換の入力文字有無フラグ */
    NJ_UINT8    seg_count;                                                                      /* 文節数ループカウント用     */

    /* 検索方法・入力文字列長を確認 */
    if ((message->condition->operation != NJ_CUR_OP_FORE) || (message->condition->ylen == 0) || (message->condition->ylen > NJ_MAX_LEN)) {
        /* すべての条件が確認済みであるため、
           本箇所を通ることはない */
        return 0; /* NCH */
    } else if (message->condition->ylen <= NJG_FEP_MIN_LEFT_YOMI_LEN) {
        /* 入力文字列長が繋がり元候補の最低読み文字列長以下の場合は候補なし */
        return 0;
    }

    /* 初期化 */
    work->count = 0;
    for (i = 0; i < NJ_FEP_MAX_RESULT_NUM; i++) {
        for (char_idx = 0; char_idx < (NJ_MAX_RESULT_LEN + NJ_TERM_LEN); char_idx++) {
            work->fep_result_hyoki[i][char_idx] = NJ_CHAR_NUL;
        }

        for (char_idx = 0; char_idx < (NJ_MAX_LEN + NJ_TERM_LEN); char_idx++) {
            work->fep_result_yomi[i][char_idx] = NJ_CHAR_NUL;

        }
    }

    /* 前確定情報保存領域における全てのyomiを初期化 */
    for (i = 0; i < NJ_FEP_MAX_RESULT_NUM; i++) {
        for (seg_count = 0; seg_count < (NJ_MAX_RELATION_SEGMENT + 1); seg_count++) {
            work->r_result[i][seg_count].word.yomi = NULL;
        }
    }

    /* 入力文字列長・入力文字列を取得 */
    input_len = message->condition->ylen;
    input = message->condition->yomi;

    /*
     * 繋がり元を取得するための検索読み文字列の設定
     * 繋がり元の文字列が不明であるため、NJG_FEP_MIN_LEFT_YOMI_LEN(3文字)以上の前方一致検索にて
     * 繋がり元になる可能性のある候補をすべて取得する
     */
    for (i = 0; i < NJG_FEP_MIN_LEFT_YOMI_LEN; i++) {
        fore_search_yomi[i] = input[i];
    }
    fore_search_yomi[NJG_FEP_MIN_LEFT_YOMI_LEN] = NJ_CHAR_NUL;

    /* 入力文字列に対して現在使用している文字列長を更新 */
    work->input_used_yomi_len = NJG_FEP_MIN_LEFT_YOMI_LEN;

    /* 検索条件の初期化 */
    njd_init_search_condition(&(work->left_cursor.cond));

    /* iwnnの設定を直接変更してしまうことを防ぐためにワーク領域へコピー */
    tmp_dicset = iwnn->dic_set;

    /*
     * ・定型表現予測擬似辞書内でのみ利用する検索条件を設定する
     * ・検索に使用する読み文字列：fore_search_yomi(入力文字列のNJG_FEP_MIN_LEFT_YOMI_LEN(3)文字分のみ)
     * ・検索に使用する読み文字列長：fore_search_yomiの長さ
     * ・検索に使用する読み文字列長(評価部)：fore_search_yomiの長さ
     */
    njg_fep_set_search_dic(iwnn, &tmp_dicset);
    work->left_cursor.cond.ds = &tmp_dicset;
    work->left_cursor.cond.operation = NJ_CUR_OP_FORE;
    work->left_cursor.cond.mode = NJ_CUR_MODE_FREQ;
    work->left_cursor.cond.yomi = fore_search_yomi;
    work->left_cursor.cond.ylen = nj_strlen(fore_search_yomi);
    work->left_cursor.cond.yclen = work->left_cursor.cond.ylen;

    /*
     * 検索条件から検索カーソルを作成する
     * 検索候補がある、または前方一致候補がある場合、njd_get_wordに進む
     */
    ret = njd_search_word(iwnn, &(work->left_cursor), 0, &exit_flag);
    if ((ret == 0) && (exit_flag == 1)) {
        /* 検索候補なし、且つ、前方一致候補も存在しないため、これ以上の検索は行わない */
        /* 入力文字列の1文字目のみでの検索であるため、
           検索結果無しになることはない */
        return 0; /* NCH */
    } else if (ret < 0) {
        /* エラー */
        /* エラーになる入力文字列の場合、前方一致解析(定型表現予測)より前の解析ステータス時(前方一致解析)に
           発生するため本箇所を通ることはない */
        return ret; /* NCH */
    }

    /* 候補情報取得 */
    for (lop_cnt = 0; lop_cnt < NJG_FEP_LOP_NUM_MAX; lop_cnt++) {
        /* 繋がり元候補を取得するため、利用しているフィルタリング関数を切り替える */
        iwnn->option_data.phase1_filter = (NJ_VOID *)njg_fep_filter_phase1_left;
        iwnn->option_data.phase1_option = (NJ_VOID *)message;

        ret = njd_get_word(iwnn, &(work->left_cursor), &result_left, 1);
        if (ret <= 0) {
            break;
        }

        /* 繋がり元候補の読み・表記文字列長を取得 */
        yomi_len_left = NJ_GET_YLEN_FROM_STEM(&(result_left.word)) + NJ_GET_YLEN_FROM_FZK(&(result_left.word));
        hyoki_len_left = NJ_GET_KLEN_FROM_STEM(&(result_left.word)) + NJ_GET_KLEN_FROM_FZK(&(result_left.word));

        /*
         * 取得できた繋がり元候補に対してフィルターをかける
         * 下記両方の条件をクリアした候補のみ、繋がり先候補取得が可能となる
         * ① 読み文字列長が「入力文字列長 - 1」に収まっている
         * ② 読み文字列が入力文字列と前方一致している
         */
        if (yomi_len_left > (input_len - 1)) {
            continue;
        }

        ret = njd_get_stroke(iwnn, &result_left, buf_yomi_left, sizeof(buf_yomi_left));
        if (ret < 0) {
            return ret; /* NCH */
        }
        ret = njd_get_candidate(iwnn, &(result_left), buf_hyoki_left, sizeof(buf_hyoki_left));
        if (ret < 0) {
            return ret; /* NCH */
        }

        /*
         * 条件をクリアした繋がり元や、繋がり先に対し、繋がり関係を持つ繋がり先候補を取得する
         * 取得したい繋がり先の1文節前にあたる繋がり元・繋がり先候補を前確定情報に設定する
         * 前確定情報を基に繋がり先候補を取得する
         */

        /* iwnn内の情報を直接変更することを防ぐためにwork領域へコピー */
        nj_memcpy((NJ_UINT8*)&(work->fep_selection_data), (NJ_UINT8*)(&(iwnn->previous_selection.selection_data)), sizeof(NJ_LEARN_WORD_INFO));

        /* 検索カーソルの情報をコピー */
        work->right_cursor[0] = work->left_cursor;

        /* 繋がり先の検索対象文節数情報を初期化 */
        target_right_seg_idx = 0;

        /* 入力文字列に対して、現在使用している文字列長を更新 */
        work->input_used_yomi_len = yomi_len_left;

        /* 1つ目の繋がり先取得するため、繋がり元の候補情報を前確定情報に設定 */
        ret = njg_fep_set_previous_info(iwnn, work->fep_selection_data, &(work->right_cursor[0]), &(result_left), 0);

        /*
         * ret < 0 のときは、前確定情報を正しく取得できなかったためエラー値を返す。候補なし
         * ret = 0 のときは、前確定情報に対する候補が無いため、次の繋がり元候補検索を行う
         * ret = 1 のときは、前確定情報に対する候補があるため、検索に進む
         */
        if (ret < 0) {
            return ret; /* NCH */
        } else if (ret == 0) {
            continue; /* NCH */
        }

        /* 候補全体を格納する変数を初期化 */
        for (char_idx = 0; char_idx < (NJ_MAX_RESULT_LEN + NJ_TERM_LEN); char_idx++) {
            full_hyoki_str[char_idx] = NJ_CHAR_NUL;
        }

        for (char_idx = 0; char_idx < (NJ_MAX_LEN + NJ_TERM_LEN); char_idx++) {
            full_yomi_str[char_idx] = NJ_CHAR_NUL;
        }

        /* 繋がり元候補の表記・読みそれぞれを候補全体を格納する変数に格納する */
        nj_strncpy(full_hyoki_str, buf_hyoki_left, hyoki_len_left);
        nj_strncpy(full_yomi_str, buf_yomi_left, yomi_len_left);

        /* 繋がり先候補を取得するため、利用しているフィルタリング関数を切り替える */
        iwnn->option_data.phase1_filter = (NJ_VOID *)njg_fep_filter_phase1_right;
        iwnn->option_data.phase1_option = (NJ_VOID *)message;

        /*
         * target_right_seg_idxが指す対象文節において、繋がり先候補を取得する
         * 未変換状態の入力文字列がある場合は、取得した繋がり先候補を前確定情報に追加して
         * 更なる繋がり先候補を取得する
         * なお、繋がり先候補は最大取得数に達するまで取得可能である
         */
        while ((target_right_seg_idx < NJ_MAX_RELATION_SEGMENT) && (work->count < NJ_FEP_MAX_RESULT_NUM)) {
            not_conv_str_exist_flag = 0;

            /* 現在の対象文節において繋がり先候補を取得 */
            ret = njd_get_word(iwnn, &(work->right_cursor[target_right_seg_idx]), &result_right, 1);

            if (ret <= 0) {
                if (target_right_seg_idx == 0) {
                    break;
                } else {
                    /* 現在の対象文節で候補なし場合は、1つ前の文節に戻って、1つ前の文節における次候補取得を行う */
                    target_right_seg_idx--;
                    /* 入力文字列に対して、現在使用している文字列長を更新 */
                    work->input_used_yomi_len -= yomi_len_right[target_right_seg_idx];
                    continue;
                }
            }

            /* 候補取得成功したとき、処理開始 */

            /*
             * 繋がり元と繋がり先の候補を合体させた候補情報を格納する変数を、繋がり元候補の文字列長で初期化
             * target_right_seg_idx文節以降を再取得するため、対象文節以降の文字列を初期化して不要な情報を除く
             */
            full_hyoki_len = hyoki_len_left;
            full_yomi_len = yomi_len_left;

            for (seg_count = 0; seg_count < target_right_seg_idx; seg_count++) {
                full_hyoki_len += hyoki_len_right[seg_count];
                full_yomi_len += yomi_len_right[seg_count];
            }
            for (char_idx = full_hyoki_len;(char_idx < (NJ_MAX_RESULT_LEN + NJ_TERM_LEN)) && (full_hyoki_str[char_idx] != NJ_CHAR_NUL); char_idx++) {
                full_hyoki_str[char_idx] = NJ_CHAR_NUL;
            }

            for (char_idx = full_yomi_len; (char_idx < (NJ_MAX_LEN + NJ_TERM_LEN)) && (full_yomi_str[char_idx] != NJ_CHAR_NUL); char_idx++) {
                full_yomi_str[char_idx] = NJ_CHAR_NUL;
            }

            /* 読み文字列を取得 */
            ret = njd_get_stroke(iwnn, &result_right, buf_yomi_right, sizeof(buf_yomi_right));
            if (ret < 0) {
                return ret; /* NCH */
            }
            yomi_len_right[target_right_seg_idx] = (NJ_UINT16)ret;

            /* 表記文字列を取得 */
            ret = njd_get_candidate(iwnn, &result_right, buf_hyoki_right, sizeof(buf_hyoki_right));
            if (ret < 0) {
                return ret; /* NCH */
            }
            hyoki_len_right[target_right_seg_idx] = (NJ_UINT16)ret;

            /* 繋がり元と繋がり先候補の表記・読み文字列をすべて合体させる */
            nj_strncpy(full_hyoki_str + full_hyoki_len, buf_hyoki_right, hyoki_len_right[target_right_seg_idx]);
            nj_strncpy(full_yomi_str + full_yomi_len, buf_yomi_right, yomi_len_right[target_right_seg_idx]);

            /* 候補全体の長さを計算 */
            full_hyoki_len += hyoki_len_right[target_right_seg_idx];
            full_yomi_len += yomi_len_right[target_right_seg_idx];

            if ((full_hyoki_len > NJ_MAX_RESULT_LEN) || (full_yomi_len > NJ_MAX_LEN)) {
                /* 合体した候補の読み・表記文字列長が最大値を超える場合は、同じ文節における次候補取得を行う */
                continue;
            }

             /* 入力文字列において、未変換文字列があるかを確認
             * ある場合はフラグを1に、無い場合は0にする
             */
            if ((input_len - full_yomi_len) > 0) {
                not_conv_str_exist_flag = 1;
            } else {
                not_conv_str_exist_flag = 0;
            }

            if (not_conv_str_exist_flag == 1) {
                /* 入力文字列において未変換文字列が残っているため、次の対象文節の検索を行う */
                if (target_right_seg_idx < (NJ_MAX_RELATION_SEGMENT - 1)) {
                    /* 入力文字列に対して、現在使用している文字列長を更新 */
                    work->input_used_yomi_len = full_yomi_len;
                    /* 次の対象文節検索を行うために前確定情報を設定 */
                    nj_memcpy((NJ_UINT8*)&(work->right_cursor[target_right_seg_idx + 1]), (NJ_UINT8*)&(work->right_cursor[target_right_seg_idx]), sizeof(NJ_CURSOR));
                    ret = njg_fep_set_previous_info(iwnn, work->fep_selection_data, &(work->right_cursor[target_right_seg_idx + 1]), &result_right, (target_right_seg_idx + 1));
                    /*
                     * ret < 0 のときは、前確定情報を正しく取得できなかったためエラー値を返す。候補なし
                     * ret = 0 のときは、前確定情報に対する候補が無いため、再度同じ文節を対象とした検索を行う
                     * ret = 1 のときは、前確定情報に対する候補があるため、対象文節を次の文節に進める
                     */
                    if (ret < 0) {
                        return ret;
                    } else if (ret == 1) {
                        /* 暫定的に決まった繋がり先候補をr_resultに格納 */
                        nj_memcpy((NJ_UINT8*)&(work->r_result[work->count][target_right_seg_idx + 1]), (NJ_UINT8*)(&result_right), sizeof(NJ_RESULT));
                        target_right_seg_idx++;
                    } else {
                        /* 入力文字列に対して、現在使用している文字列長を更新 */
                        work->input_used_yomi_len -= yomi_len_right[target_right_seg_idx];
                    }
                    continue;
                } else {
                    /* 対象文節数の最大値に達したため、現在の対象文節で次候補取得を行う */
                    continue;
                }
            } else {

                /*
                 * 候補読み文字列と入力文字列と完全一致していて、未変換文字列が無い場合は、以下の情報を取得してワーク領域に格納する
                 * ・繋がり元と、最後に取得した繋がり先の前品詞(自立語/付属語)
                 * ・繋がり元と、最後に取得した繋がり先の後品詞(自立語/付属語)
                 * ・最後に取得した繋がり先の辞書頻度値
                 * ・使用入力文字列長
                 * ・候補の読み文字列と表記文字列
                 */
                work->fep_stem_f_hinsi[work->count] = NJ_GET_FPOS_FROM_STEM(&(result_left.word));
                work->fep_fzk_f_hinsi[work->count] = NJ_GET_FPOS_FROM_FZK(&(result_left.word));
                work->fep_stem_b_hinsi[work->count] = NJ_GET_BPOS_FROM_STEM(&(result_right.word));
                work->fep_fzk_b_hinsi[work->count] = NJ_GET_BPOS_FROM_FZK(&(result_right.word));

                work->fep_use_input_len[work->count] = input_len;
                work->fep_cache_freq[work->count] = result_right.word.stem.hindo;

                nj_strncpy(work->fep_result_hyoki[work->count], full_hyoki_str, full_hyoki_len);
                work->fep_result_hyoki[work->count][full_hyoki_len] = NJ_CHAR_NUL;

                nj_strncpy(work->fep_result_yomi[work->count], full_yomi_str, full_yomi_len);
                work->fep_result_yomi[work->count][full_yomi_len] = NJ_CHAR_NUL;


                /*
                 * 本関数で作成された候補が確定された時、その候補を前確定情報に設定する
                 * 設定時に使用するfep_phrase_countとr_resultに情報を格納する
                 * 候補全体の文節数をfep_phrase_countに保持
                 * target_right_seg_idxは2文節目にあたる、1つ目の繋がり先を0としているため2足す
                 * r_resultの[0]に繋がり元候補を格納
                 */
                work->fep_phrase_count[work->count] = target_right_seg_idx + 2;
                /* 繋がり元候補と最後に取得した繋がり先候補をr_resultに格納 */
                nj_memcpy((NJ_UINT8*)&(work->r_result[work->count][0]), (NJ_UINT8*)&result_left, sizeof(NJ_RESULT));
                nj_memcpy((NJ_UINT8*)&(work->r_result[work->count][target_right_seg_idx + 1]), (NJ_UINT8*)(&result_right), sizeof(NJ_RESULT));
                if ((work->count) > 0) {
                    /*
                     * 2個目以降の候補を取得した場合、候補再取得対象文節より前の文節情報はr_resultに保存されていない
                     * 本箇所でr_resultに保存されていない文節を確認するためにr_result.word.yomiはNULLに初期化を行っている
                     * そのため、r_result[work->count]のi番目の保存情報を確認し、
                     *  yomiがNULLのままになっている文節のみ、1つ前の候補情報をコピー する
                     */
                    for (i = 1; i <= target_right_seg_idx; i++) {
                        /* r_resultの各分節における候補情報の有無を確認するために、yomiを確認 */
                        if (work->r_result[work->count][i].word.yomi != NULL) {
                            break;
                        }
                        nj_memcpy((NJ_UINT8*)&(work->r_result[work->count][i]), (NJ_UINT8*)&(work->r_result[(work->count) - 1][i]), sizeof(NJ_RESULT));
                    }
                }

                work->count++;
                if (work->count >= NJ_FEP_MAX_RESULT_NUM) {
                    break;
                }

                /* 入力文字列において未変換文字列は無いため、現在の対象文節で次候補取得を行う */
                continue;
            }
        }
    }

    if (work->count > 0) {
        /* 候補あり */
        return 1;
    }

    /* 候補なし */
    return 0;
}


/**
 * 前確定情報を設定して、検索カーソルを更新する。
 *
 * @param[in]     iwnn               iWnn内部情報(通常は参照のみ)
 * @param[in,out] tmp_selection_data 前確定情報データ
 * @param[in,out] tmp_cursor         検索カーソル
 * @param[in]     result             選択された候補
 * @param[in]     idx                前確定情報保存先インデックス

 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 * @retval <0  エラー
 */
static NJ_INT16 njg_fep_set_previous_info(NJ_CLASS *iwnn, NJ_LEARN_WORD_INFO *tmp_selection_data, NJ_CURSOR *tmp_cursor, NJ_RESULT *result, NJ_UINT8 idx) {

    NJ_INT16    ret = 0;          /* 関数戻り値 */
    NJ_UINT8    exit_flag = 0;    /* 辞書検索結果 前方一致候補有無フラグ */

    if (idx >= NJ_MAX_RELATION_SEGMENT) {
        return (-1); /* NCH */
    }

    /* 前確定情報を取得する */
    ret = nje_set_learn_word_info(iwnn, &(tmp_selection_data[idx]), result);
    if (ret < 0) {
        /* エラー */
        return ret; /* NCH */
    }

    /*
     * 検索条件設定
     * ・検索方法：繋がり検索
     * ・検索候補取得順：頻度順
     * ・検索に使用する読み文字列：前確定情報として保持している候補の読み
     * ・検索に使用する読み文字列長：前確定情報として保持している候補の読み列長
     * ・検索に使用する予測元表記文字列：前確定情報として保持している候補の表記
     * ・状況カテゴリ：前確定情報の属性データ
     */
    tmp_cursor->cond.operation = NJ_CUR_OP_LINK;
    tmp_cursor->cond.mode = NJ_CUR_MODE_FREQ;
    tmp_cursor->cond.yomi = tmp_selection_data[idx].yomi;
    tmp_cursor->cond.ylen = tmp_selection_data[idx].yomi_len;
    tmp_cursor->cond.kanji = tmp_selection_data[idx].hyouki;
    nj_memcpy((NJ_UINT8*)(tmp_cursor->cond.attr), (NJ_UINT8*)(tmp_selection_data[idx].attr), sizeof(tmp_cursor->cond.attr));

    /*
     * 検索条件から検索カーソルを作成する
     * 検索候補がある、または前方一致候補がある場合、njd_get_wordに進む
     */
    ret = njd_search_word(iwnn, tmp_cursor, 1, &exit_flag);
    if ((ret == 0) && (exit_flag == 1)) {
        /* 検索候補なし、且つ、前方一致候補も存在しないため、これ以上の検索は行わない */
        return 0; /* NCH */
    } else if (ret < 0) {
        /* エラー */
        return ret; /* NCH */
    }

    return 1;
}


/**
 * 検索カーソルを更新する。
 *
 * @param[in]     iwnn               iWnn内部情報(通常は参照のみ)
 * @param[in,out] search_dics        定形表現予測擬似辞書用辞書セット
 *
 * @retval  なし
 */
static NJ_VOID njg_fep_set_search_dic(NJ_CLASS *iwnn, NJ_DIC_SET *search_dics) {
    NJ_DIC_FREQ     *rf;                /* 辞書頻度値設定先ポインタ  */
    NJ_UINT32       dic_type;
    NJ_INT32        dic_freq_type;     /* 利用辞書 頻度タイプ       */
    NJ_UINT8        lop_cnt;           /* 辞書ループカウンタ        */

    /* 使用する辞書頻度のモードを設定する */
    dic_freq_type = NJ_MODE_TYPE_YOSOKU;

    /* 定型表現予測擬似辞書内で利用対象でないものは削除 */
    for (lop_cnt = 0; lop_cnt < NJ_MAX_DIC; lop_cnt++) {

        if (search_dics->dic[lop_cnt].handle == NULL) {
            /* handle が NULLなら何もしない */
            continue;
        }

        if (NJ_CHECK_USE_DIC_FREQ(&search_dics->dic[lop_cnt].dic_freq[dic_freq_type]) == 0) {
            /* 辞書頻度の設定で未使用の場合 */
            search_dics->dic[lop_cnt].handle = NULL;
            continue;
        }

        /* 辞書タイプ毎の利用要否判断処理 */
        dic_type = NJ_GET_DIC_TYPE_EX(search_dics->dic[lop_cnt].type, search_dics->dic[lop_cnt].handle);

        /* 辞書の使用可能・不可能チェック */
        switch (dic_type) {
        case NJ_DIC_TYPE_FUSION:
        case NJ_DIC_TYPE_FUSION_HIGH_COMPRESS:
        case NJ_DIC_TYPE_FUSION_STORAGE:
        case NJ_DIC_TYPE_FUSION_HIGH_COMPRESS_STORAGE:
        case NJ_DIC_TYPE_LEARN:
        case NJ_DIC_TYPE_LEARN_UNIQ:
            /*
             * 定型表現予測では以下の辞書のみを利用する
             *   - 統合辞書（標準、ストレージ、高圧縮、高圧縮ストレージ)
             *   - 学習辞書
             *   - ユニーク学習辞書
             */
            break;

        default:
            search_dics->dic[lop_cnt].handle = NULL;
            break;
        }

        if (search_dics->dic[lop_cnt].handle != NULL) {
            /* 辞書を利用する場合、辞書頻度の値を予測モードにあわせて設定する */
            rf = &search_dics->dic[lop_cnt].dic_freq[NJ_MODE_TYPE_HENKAN];
            rf->base = search_dics->dic[lop_cnt].dic_freq[dic_freq_type].base;
            rf->high = search_dics->dic[lop_cnt].dic_freq[dic_freq_type].high;
            NJ_CLEAR_OTHERFREQ_IN_DICINFO(&(search_dics->dic[lop_cnt]));
        }
    }

    search_dics->rHandle[NJ_MODE_TYPE_HENKAN] = iwnn->dic_set.rHandle[NJ_MODE_TYPE_YOSOKU];
    search_dics->rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    search_dics->rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
}


/**
 * 単語情報の作成
 *
 * @param[in]     work       作業領域
 * @param[in]     message    iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 * @retval  -1 エラー
 */
static NJ_INT16 njg_fep_get_word_info(NJ_FEP_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_UINT32   current;              /* 単語情報取得対象候補の検索位置 */

    /* 検索位置取得 */
    current = message->location->loct.current;
    if (current >= NJ_FEP_MAX_RESULT_NUM) {
        /* 取得可能な候補数を超えているため、エラー */
        return (-1); /* NCH 上限を超えないように制御しながら候補取得している */
    }
    if (current >= work->count) {
        /* 候補なし */
        /* NJG_OP_SEARCH_NEXTにて確認済みのため、
           本箇所を通ることはない */
        return 0; /* NCH */
    }

    /*
     * currentが指す位置にある候補の以下の各単語情報をmessageに設定
     * ・前品詞(自立語 or 付属語)
     * ・後品詞(自立語 or 付属語)
     * ・辞書頻度値
     * ・使用入力文字列長
     * ・候補読み文字列長
     * ・候補表記文字列長
     *
     * messageに以下の各単語情報を設定
     * ・擬似候補種別の定義を「未定義」
     * ・自立語補正差分を「NJ_DIFF_FEP_GIJI」
     */
    NJ_SET_FPOS_TO_STEM(message->word, work->fep_stem_f_hinsi[current]);
    if (work->fep_stem_f_hinsi[current] == 0) {
        NJ_SET_FPOS_TO_FZK(message->word, work->fep_fzk_f_hinsi[current]);
    }

    NJ_SET_BPOS_TO_STEM(message->word, work->fep_stem_b_hinsi[current]);
    if (work->fep_stem_b_hinsi[current] == 0) {
        NJ_SET_BPOS_TO_FZK(message->word, work->fep_fzk_b_hinsi[current]);
    }

    NJ_SET_FREQ_TO_STEM(message->word, message->location->cache_freq);
    NJ_SET_INPUT_LEN_TO_STEM(message->word, (NJ_UINT8)(work->fep_use_input_len[current]));
    NJ_SET_YLEN_TO_STEM(message->word, nj_strlen(work->fep_result_yomi[current]));
    NJ_SET_KLEN_TO_STEM(message->word, nj_strlen(work->fep_result_hyoki[current]));
    NJ_SET_TYPE_TO_STEM(message->word, NJ_TYPE_UNDEFINE);
    NJ_SET_DIFF_TO_STEM(message->word, NJ_DIFF_FEP_GIJI);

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
 * @retval  0< 格納文字列の文字配列長
 * @retval  0  候補なし
 * @retval  <0 エラー

 */
static NJ_INT16 njg_fep_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_FEP_WORK *work, NJ_WORD *word, NJ_CHAR *string, NJ_UINT16 str_size) {
    NJ_CHAR    *get_str_start;          /* 文字列を取得する開始位置を示すポインタ */
    NJ_UINT32  current = 0;             /* 候補文字列取得対象候補の検索位置 */
    NJ_UINT16  len_yomi = 0;            /* 候補読み文字列長 */
    NJ_UINT16  len_hyoki = 0;           /* 候補表記文字列長 */
    NJ_UINT8   buf_size = 0;            /* 格納バッファサイズ */

    /* 現在の検索位置を取得 */
    current = word->stem.loc.current;
    if (current >= NJ_FEP_MAX_RESULT_NUM) {
        /* 取得可能な候補数を超えているため、エラー */
        return (-1); /* NCH 上限を超えないように制御しながら候補取得している */
    }

    if (current >= work->count) {
        /* 候補なし */
        /* NJG_OP_SEARCH_NEXTにて確認済みのため、
           本箇所を通ることはない */
        return 0;/* NCH */
    }

    /* 文字列操作開始位置と格納バッファサイズを設定 */
    get_str_start = string;
    buf_size = str_size * sizeof(NJ_CHAR);
    *get_str_start = NJ_CHAR_NUL;

    /* NJG_OP_GET_STROKEの場合の処理 */
    if (request == NJG_OP_GET_STROKE) {
        /* 格納バッファのサイズチェック */
        if (buf_size < (NJ_GET_YLEN_FROM_STEM(word) + NJ_TERM_LEN) * sizeof(NJ_CHAR)) {
            /* 格納バッファが不足している場合はエラー */
            return NJ_SET_ERR_VAL(NJ_FUNC_NJ_GET_GIJI, NJ_ERR_BUFFER_NOT_ENOUGH); /* NCH 上限を超えないように制御しながら候補取得している */
        }

        /* 確定バッファの読み文字列を取得 */
        len_yomi = nj_strlen(work->fep_result_yomi[current]);

        /* 候補読み文字列をstringに格納する */
        if (len_yomi <= NJ_MAX_LEN) {
            get_str_start = (NJ_CHAR*)work->fep_result_yomi[current];
            nj_strncpy(string, get_str_start, nj_strlen(get_str_start));
            /* stringの末尾をNULLにする */
            string[nj_strlen(get_str_start)] = NJ_CHAR_NUL;
        } else {
            /* 読み文字列がNJ_MAX_LENを超える場合エラー */
            return NJ_SET_ERR_VAL(NJ_FUNC_NJ_GET_GIJI, NJ_ERR_YOMI_TOO_LONG); /* NCH 上限を超えないように制御しながら候補取得している */
        }

        /* NJG_OP_GET_STRINGの場合の処理 */
    } else if (request == NJG_OP_GET_STRING) {
        /* 格納バッファのサイズチェック */
        if (buf_size < ((NJ_GET_KLEN_FROM_STEM(word) + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納バッファが不足している場合はエラー */
            return NJ_SET_ERR_VAL(NJ_FUNC_NJ_GET_GIJI, NJ_ERR_BUFFER_NOT_ENOUGH); /* NCH 上限を超えないように制御しながら候補取得している */
        }

        /* 確定バッファの候補表記を取得 */
        len_hyoki = nj_strlen(work->fep_result_hyoki[current]);

        /* 候補表記文字列をstringに格納する */
        if (len_hyoki <= NJ_MAX_RESULT_LEN) {
            get_str_start = (NJ_CHAR*)work->fep_result_hyoki[current];
            nj_strncpy(string, get_str_start, nj_strlen(get_str_start));
            /* stringの末尾をNULLにする */
            string[nj_strlen(get_str_start)] = NJ_CHAR_NUL;
        } else {
            /* 表記文字列がNJ_MAX_RESULT_LENを超える場合エラー */
            return NJ_SET_ERR_VAL(NJ_FUNC_NJ_GET_GIJI, NJ_ERR_PARAM_KOUHO_SIZE); /* NCH 上限を超えないように制御しながら候補取得している */
        }
    }
    return nj_strlen(string);
}

/**
 * @brief 辞書引きフィルター (繋がり元用)
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 */
static NJ_INT16 njg_fep_filter_phase1_left(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    NJ_PROGRAM_DIC_MESSAGE   *fep_dic_info;      /* iWnn←→擬似辞書間でやり取りする情報 */
    NJ_UINT16                lop_cnt;            /* ループカウント用                     */

    if ((iwnn == NULL) || (message == NULL)) {
        /* エンジン内部からの呼び出しのため、 本箇所を通ることはない */
        return 0; /* NCH */
    }

    /* 擬似辞書が受け取った検索条件領域 */
    fep_dic_info = (NJ_PROGRAM_DIC_MESSAGE *)message->option;
    if (fep_dic_info == NULL) {
        /*
         * 定型表現予測擬似辞書から呼び出すフィルタリング処理であるため、本箇所を通過することはない。
         * フィルタリング処理をしないため候補使用とする
         */
        return 1;    /* NCH */
    }

    if (message->stroke_len > (fep_dic_info->condition->ylen -1)) {
        /* 候補の読み文字列長が「入力文字列長 - 1」の範囲に収まってない場合は、候補未使用とする */
        return 0;
    }
    for (lop_cnt = 0; (lop_cnt < message->stroke_len); lop_cnt++) {
        if (fep_dic_info->condition->yomi[lop_cnt] != message->stroke[lop_cnt]) {
            /* 候補の読み文字列が、入力文字列と前方一致していない場合は、候補未使用とする */
            return 0;
        }
    }
    return 1;
}

/**
 * @brief 辞書引きフィルター (繋がり先用)
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 */
static NJ_INT16 njg_fep_filter_phase1_right(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    NJ_PROGRAM_DIC_MESSAGE   *fep_dic_info;     /* iWnn←→擬似辞書間でやり取りする情報 */
    NJ_FEP_WORK              *work;             /* NJ_OPTIONに定義しているワーク領域    */
    NJ_UINT16                lop_cnt;           /* ループカウント用                     */
    NJ_UINT8                 rest_yomi_len;     /* 残文字 (入力文字列長 - 検索文字列長) */

    if ((iwnn == NULL) || (message == NULL)) {
        /* エンジン内部からの呼び出しのため、 本箇所を通ることはない */
        return 0; /* NCH */
    }

    /* 定型表現予測擬似辞書ワーク領域を参照 */
    work = (NJ_FEP_WORK*)(iwnn->option_data.fep_work);
    if (work == NULL) {
        /*
         * 定型表現予測擬似辞書内でのみ利用されるため、本箇所を通過することはない。
         * フィルタリング処理をしないため候補使用とする
         */
        return 1;    /* NCH */
    }

    /* 擬似辞書が受け取った検索条件領域 */
    fep_dic_info = (NJ_PROGRAM_DIC_MESSAGE *)message->option;
    if (fep_dic_info == NULL) {
        /*
         * 定型表現予測擬似辞書から呼び出すフィルタリング処理であるため、本箇所を通過することはない。
         * フィルタリング処理をしないため候補使用とする
         */
        return 1;    /* NCH */
    }

    /* 未使用文字列長を取得する (入力文字列長から現在使用文字列長を引いた値) */
    rest_yomi_len = (fep_dic_info->condition->ylen - work->input_used_yomi_len);

    for (lop_cnt = 0; (lop_cnt < rest_yomi_len) && (lop_cnt < message->stroke_len); lop_cnt++) {
        if (fep_dic_info->condition->yomi[(lop_cnt + work->input_used_yomi_len)] != message->stroke[lop_cnt]) {
            /* 候補の読み文字列が、入力文字列と前方一致していない場合は、候補未使用とする */
            return 0;
        }
    }
    return 1;
}


/**
 * @brief 統合辞書フィルター
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 */
static NJ_INT16 njg_fep_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    NJ_SEARCH_CONDITION      *condition;        /* エンジン内部(単語検索)で利用している検索条件 */
    NJ_PROGRAM_DIC_MESSAGE   *fep_dic_info;     /* iWnn←→擬似辞書間でやり取りする情報         */
    NJ_FEP_WORK              *work;             /* NJ_OPTIONに定義しているワーク領域            */
    NJ_UINT16                lop_cnt;           /* ループカウント用                             */
    NJ_UINT8                 rest_yomi_len;     /* 残文字 (入力文字列長 - 検索文字列長)         */

    if ((iwnn == NULL) || (message == NULL)) {
        /* エンジン内部からの呼び出しのため、 本箇所を通ることはない */
        return 0; /* NCH */
    }

    /* 定型表現予測擬似辞書ワーク領域を参照 */
    work = (NJ_FEP_WORK*)(iwnn->option_data.fep_work);
    if (work == NULL) {
        /*
         * 定型表現予測擬似辞書内でのみ利用されるため、本箇所を通過することはない。
         * フィルタリング処理をしないため候補使用とする
         */
        return 1;    /* NCH */
    }

    /* 擬似辞書が受け取った検索条件領域 */
    fep_dic_info = (NJ_PROGRAM_DIC_MESSAGE *)message->option;
    if (fep_dic_info == NULL) {
        /*
         * 定型表現予測擬似辞書から呼び出すフィルタリング処理であるため、本箇所を通過することはない。
         * フィルタリング処理をしないため候補使用とする
         */
        return 1;    /* NCH */
    }

    /* 単語検索で利用している検索条件領域 */
    condition = (NJ_SEARCH_CONDITION *)message->condition;
    if (condition == NULL) {
        /*
         * エンジン内部から受け取る情報であり、本箇所を通過することはない。
         * フィルタリング処理をしないため候補使用とする
         */
        return 1;    /* NCH */
    }

    /* 未使用文字列長を取得する (入力文字列長から現在使用文字列長を引いた値) */
    rest_yomi_len = (fep_dic_info->condition->ylen - work->input_used_yomi_len);

    /* 単語検索時の検索方法によって処理を分ける */
    if (condition->operation == NJ_CUR_OP_LINK) {
        /* 繋がり先検索時のみ */
        for (lop_cnt = 0; (lop_cnt < rest_yomi_len) && (lop_cnt < message->stroke_len); lop_cnt++) {
            if (fep_dic_info->condition->yomi[(lop_cnt + work->input_used_yomi_len)] != message->stroke[lop_cnt]) {
                /* 候補の読み文字列が、入力文字列と前方一致していない場合は、候補未使用とする */
                return 0;
            }
        }

    } else {
        /* 繋がり元検索時のみ */
        if (message->stroke_len > (fep_dic_info->condition->ylen -1)) {
            /* 候補の読み文字列長が「入力文字列長 - 1」の範囲に収まってない場合は、候補未使用とする */
            return 0;
        }
        for (lop_cnt = 0; (lop_cnt < message->stroke_len); lop_cnt++) {
            if (fep_dic_info->condition->yomi[lop_cnt] != message->stroke[lop_cnt]) {
                /* 候補の読み文字列が、入力文字列と前方一致していない場合は、候補未使用とする */
                return 0;
            }
        }
    }
    return 1;
}
