/**
 * @file
 *  [拡張]残文字予測擬似候補作成辞書
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2018-2026 All Rights Reserved.
 */
#include "ex_rmngiji.h"
#include "nj_ext.h"
#include "njd.h"


/************************************************/
/*         define  宣  言                       */
/************************************************/
/* 残文字予測対象外の属性データ(先頭ビット) */
#define NJEX_ATTR_RMN_NO_TARGET 0x80


/************************************************/
/*              マ ク ロ 宣 言                  */
/************************************************/
/**
 * 声調または区切り文字を判定する(PinYin、注音用)
 *
 * @note Big Endianで2byte格納する
 *
 * @param[in] x    判定対象(NJ_CHAR*)
 *
 * @retval    1    声調または区切り文字
 * @retval    0    声調または区切り文字ではない
 */
#define NJEX_IS_SEPARATE_CHAR(x)                                             \
    (((((NJ_UINT8*)(x))[0] == 0x00) &&                                       \
     (((((NJ_UINT8*)(x))[1] >= 0x30) && (((NJ_UINT8*)(x))[1] <= 0x36)) ||    \
      (((NJ_UINT8*)(x))[1] == 0x27)))                                        \
    ? 1 : 0 )


/***********************************************************************
 * 内部関数 プロトタイプ宣言
 ***********************************************************************/
static NJ_INT16 njg_rmn_get_result(NJ_CLASS *iwnn, NJEX_RMN_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message, NJ_RESULT *giji);
static NJ_INT16 njg_rmn_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJEX_RMN_WORK *work, NJ_WORD *word, NJ_CHAR *string);
static NJ_INT16 njg_rmn_get_additional(NJ_CLASS *iwnn, NJEX_RMN_WORK *work, NJ_WORD *word, NJ_CHAR *additional);


/***********************************************************************/

/**
 * 残文字予測辞書 辞書インタフェース
 *
 * @param[in,out] iwnn      iWnn内部情報(通常は参照のみ)
 * @param[in]     request   iWnnからの処理要求
 *                          - NJG_OP_SEARCH：初回検索
 *                          - NJG_OP_SEARCH_NEXT：次候補検索
 *                          - NJG_OP_GET_WORD_INFO：単語情報取得
 *                          - NJG_OP_GET_STROKE：読み文字列取得
 *                          - NJG_OP_GET_STRING：候補文字列取得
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
 * @retval <0  エラー
 */
NJ_EXTERN NJ_INT16 njex_rmn_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJEX_RMN_WORK *work;
    NJ_RESULT result;
    NJ_UINT32 current;
    NJ_UINT16 len;
    NJ_INT16 ret = 0;

    /* 処理要求に応じて作業領域を取得する */
    switch (request) {
    case NJG_OP_SEARCH:
    case NJG_OP_SEARCH_NEXT:
    case NJG_OP_GET_WORD_INFO:
        if (message->dic_idx >= NJ_MAX_DIC) {
            /* エンジン内部からの呼び出しのため、本箇所を通ることはない */
            return 0; /*NCH*/
        }
        if (iwnn->dic_set.dic[message->dic_idx].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
            /* 拡張領域がNULLの場合は、候補作成不可とする */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        /* 拡張領域を情報記憶領域として扱う */
        work = (NJEX_RMN_WORK*)(iwnn->dic_set.dic[message->dic_idx].ext_area[NJ_TYPE_EXT_AREA_DEFAULT]);
        break;

    case NJG_OP_GET_STROKE:
    case NJG_OP_GET_STRING:
    case NJG_OP_GET_ADDITIONAL:
        /* 拡張領域を情報記憶領域として扱う */
        work = (NJEX_RMN_WORK*)(message->word->stem.loc.ext_area[NJ_TYPE_EXT_AREA_DEFAULT]);
        break;

    case NJG_OP_LEARN:
    case NJG_OP_UNDO_LEARN:
    case NJG_OP_ADD_WORD:
    case NJG_OP_DEL_WORD:
        return 0;
    default:
        return (-1);
    }

    /* 各処理要求の処理を実行 */
    switch (request) {
    case NJG_OP_SEARCH:
        /*
         * 内部状態チェック
         * 下記の条件を満たす場合のみ検索を行う
         * ・検索方法が「繋がり検索」
         * ・検索順序が「頻度順」
         * ・API呼び出し状況が「予測API呼び出し中(未変換)」
         * ・予測変換時詳細状態が「繋がり検索状態」
         * ・前確定情報が存在する
         */
        if ((message->condition->operation != NJ_CUR_OP_LINK) ||
            (message->condition->mode != NJ_CUR_MODE_FREQ) ||
            (iwnn->njc_mode != NJC_MODE_NOT_CONVERTED) ||
            (iwnn->environment.type != NJ_ANALYZE_NEXT_YOSOKU) ||
            (iwnn->previous_selection.count == 0)) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        /* 初回検索(前確定情報全てを連結した検索)の場合、初期化 */
        if (iwnn->environment.next_yosoku_first == 1) {
            work->count = 0;
        } else if (work->count >= NJEX_RMN_WORK_CNT) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        current = work->count;

        /* 候補作成 */
        ret = njg_rmn_get_result(iwnn, work, message, &result);
        if (ret <= 0) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        message->location->loct.current = current;
        /* 頻度は元候補の値を引き継ぐ */
        message->location->cache_freq = NJ_GET_FREQ_FROM_STEM(&(result.word));
        message->location->loct.current_info = 0x10;
        message->location->loct.status = NJ_ST_SEARCH_READY;
        ret = 1;
        break;

    case NJG_OP_SEARCH_NEXT:
        if ((message->location->loct.current + 1) >= work->count) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return 0;
        }

        /* 次に候補の情報を格納 */
        message->location->loct.current++;
        message->location->cache_freq =
            NJ_GET_FREQ_FROM_STEM(&(work->rmn_result[message->location->loct.current].word));
        message->location->loct.current_info = 0x10;
        message->location->loct.status = NJ_ST_SEARCH_READY;
        ret = 1;
        break;

    case NJG_OP_GET_WORD_INFO:
        /* 現在位置のチェック(念のため) */
        if ((NJ_UINT16)message->location->loct.current >= NJEX_RMN_WORK_CNT) {
            return (-1); /*NCH*/
        }

        /* 候補作成 */
        ret = njg_rmn_get_result(iwnn, work, message, &result);
        if (ret <= 0) {
            return (-1); /*NCH*/
        }

        /* 結果格納 */
        *(message->word) = result.word;
        message->word->stem.loc = message->location->loct;
        ret = 0;
        break;

    case NJG_OP_GET_STROKE:
        /* 読み文字列を作成する */
        len = NJ_GET_YLEN_FROM_STEM(message->word);
        if (message->stroke_size < ((len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納領域に収まらない場合はエラー */
            return (-1); /*NCH*/
        }
        ret = njg_rmn_get_string(iwnn, request, work, message->word, message->stroke);
        break;

    case NJG_OP_GET_STRING:
        /* 表記文字列を作成する */
        len = NJ_GET_KLEN_FROM_STEM(message->word);
        if (message->string_size < ((len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納領域に収まらない場合はエラー */
            return (-1); /*NCH*/
        }
        ret = njg_rmn_get_string(iwnn, request, work, message->word, message->string);
        break;

    case NJG_OP_GET_ADDITIONAL:
        /* 付加情報文字列を作成する */
        len = NJ_GET_KLEN_FROM_STEM(message->word);
        if (message->additional_size < ((len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納領域に収まらない場合はエラー */
            return (-1); /*NCH*/
        }
        ret = njg_rmn_get_additional(iwnn, work, message->word, message->additional);
        break;

    }
    return ret;
}

/**
 * 残文字予測候補を作成する。
 *
 * @param[in]  iwnn    解析情報クラス
 * @param[in]  work    作業領域
 * @param[in]  message 辞書インタフェースメッセージ
 * @param[out] giji    候補格納領域
 *
 * @retval  1  指定された候補が作成できた
 * @retval  0  指定された候補が作成できない
 * @retval <0 エラー
 */
static NJ_INT16 njg_rmn_get_result(NJ_CLASS *iwnn, NJEX_RMN_WORK *work,
                                   NJ_PROGRAM_DIC_MESSAGE *message, NJ_RESULT *giji) {
    NJ_RESULT *result;
    NJ_UINT8 *attr_tmp;
    NJ_UINT32 current;
    NJ_UINT16 len;
    NJ_UINT16 klen = 0;
    NJ_INT16 i;
    NJ_INT16 ret;
    NJ_UINT8 dummy;

    /* 候補格納領域を初期化 */
    giji->operation_id = 0;
    giji->word.yomi                  = NULL;
    giji->word.stem.hindo            = 0;
    giji->word.stem.info1            = 0;
    giji->word.stem.info2            = 0;
    giji->word.stem.type             = NJ_TYPE_UNDEFINE;
    giji->word.stem.info3            = 0;
    giji->word.stem.info4            = 0;
    giji->word.stem.dummy            = 0;
    giji->word.stem.input_len        = 0;
    giji->word.stem.diff             = 0;
    giji->word.stem.loc.handle       = NULL;
    giji->word.stem.loc.type         = NJ_DIC_H_TYPE_NORMAL;
    for (i = 0; i < NJ_MAX_EXT_AREA; i++) {
        giji->word.stem.loc.ext_area[i] = NULL;
    }
    for (i = 0; i < NJ_MAX_ADDITIONAL_INFO; i++) {
        giji->word.stem.loc.add_info[i] = NULL;
    }
    giji->word.stem.loc.current      = 0;
    giji->word.stem.loc.top          = 0;
    giji->word.stem.loc.bottom       = 0;
    giji->word.stem.loc.current_cache= 0;
    giji->word.stem.loc.current_info = 0x10;  /* num=1, offset = 0    */
    giji->word.stem.loc.status       = NJ_ST_SEARCH_NO_INIT;
    giji->word.stem.loc.diff         = 0;
    for (i = 0; i < NJ_MAX_ATTR_SIZE; i++) {
        giji->word.stem.loc.attr[i]  = 0x00000000;
    }
    for (i = 0; i < NJ_MAX_PHR_CONNECT; i++) {
        giji->word.stem.loc.relation[i] = 0;
    }
    giji->word.fzk.hindo             = 0;
    giji->word.fzk.info1             = 0;
    giji->word.fzk.info2             = 0;
    giji->word.fzk.loc.handle        = NULL;
    giji->word.fzk.loc.current       = 0;
    giji->word.fzk.loc.top           = 0;
    giji->word.fzk.loc.conv_pos      = 0;
    giji->word.fzk.loc.conv_len      = 0;

    if (message->location->loct.status == NJ_ST_SEARCH_NO_INIT) {
        /* 検索開始位置 */
        current = work->count;

        /* 検索条件設定 */
        njd_init_search_condition(&(work->cursor.cond));
        work->dic_set = *(message->dicset);
        work->cursor.cond.ds = &(work->dic_set);
        for (i = 0; i < NJ_MAX_DIC; i++) {
            if (work->cursor.cond.ds->dic[i].handle == (NJ_DIC_HANDLE)njex_rmn_giji_dic) {
                work->cursor.cond.ds->dic[i].handle = NULL;
            }
        }
        work->cursor.cond.yomi = message->condition->kanji;
        len = nj_strlen(message->condition->kanji);
        work->cursor.cond.ylen = len;
        work->cursor.cond.operation = NJ_CUR_OP_REV_FORE;
        work->cursor.cond.mode = NJ_CUR_MODE_FREQ;

        /* 前確定情報で逆引き前方一致検索 */
        ret = njd_search_word(iwnn, &(work->cursor), 0, &dummy);
        if (ret <= 0) {
            return ret;
        }

        while (njd_get_word(iwnn, &(work->cursor), &(work->rmn_result[work->count]), 0) > 0) {
            /* 属性データから残文字予測対象外のフラグを確認する */
            attr_tmp = (NJ_UINT8*)(work->rmn_result[work->count].word.stem.loc.attr);
            if ((*attr_tmp & NJEX_ATTR_RMN_NO_TARGET) != 0) {
                continue;
            }

            /* 表記文字数チェック(サロゲートペア文字の可能性を考慮) */
            if (NJ_GET_KLEN_FROM_STEM(&(work->rmn_result[work->count].word)) > (len + NJ_MAX_CHAR_LEN)) {
                continue;
            }

            /* 表記を取得し、前確定情報の表記と比較 */
            ret = njd_get_candidate(iwnn, &(work->rmn_result[work->count]), work->string, sizeof(work->string));
            if (ret <= 0) {
                return ret; /*NCH*/
            }

            /* 表記が検索対象より1文字だけ多い候補を選別 */
            if ((ret > len) && (nj_charlen(&(work->string[len])) == 1)) {
                if (work->count == 0) {
                    /* 返す候補の表記配列数を保存 */
                    klen = nj_strlen(&(work->string[len]));
                }
                work->count++;
                if (work->count >= NJEX_RMN_WORK_CNT) {
                    break;
                }
            }
        }
    } else {
        /* 検索位置 */
        current = message->location->loct.current;

        /* 返す候補の表記配列数を計算 */
        result = &(work->rmn_result[current]);
        ret = njd_get_candidate(iwnn, result, work->string, sizeof(work->string));
        if (ret <= 0) {
            return ret; /*NCH*/
        } else if (ret < NJ_MAX_CHAR_LEN) {
            klen = 1; /*NCH*/
        } else {

            if (nj_charlen(&(work->string[ret - NJ_MAX_CHAR_LEN])) == 1) {
                klen = NJ_MAX_CHAR_LEN;
            } else {
                klen = 1;
            }
        }
    }

    if (current >= work->count) {
        return 0;
    }

    /* 候補を格納 */
    result = &(work->rmn_result[current]);
    giji->word.yomi = &(result->word.yomi[nj_strlen(result->word.yomi) - 1]);
    NJ_SET_YLEN_TO_STEM(&(giji->word), 1);
    NJ_SET_KLEN_TO_STEM(&(giji->word), klen);
    NJ_SET_FPOS_TO_STEM(&(giji->word), NJ_GET_FPOS_FROM_STEM(&(result->word)));
    NJ_SET_BPOS_TO_STEM(&(giji->word), NJ_GET_BPOS_FROM_STEM(&(result->word)));
    NJ_SET_FREQ_TO_STEM(&(giji->word), NJ_GET_FREQ_FROM_STEM(&(result->word)));
    return 1;
}

/**
 * 候補表記取得
 *
 * @param[in]  iwnn    解析情報クラス
 * @param[in]  request iWnnからの処理要求
 * @param[in]  work    作業領域
 * @param[in]  word    文節情報
 * @param[out] string  文字列格納バッファ
 *
 * @return  格納文字列の文字配列長
 */
static NJ_INT16 njg_rmn_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJEX_RMN_WORK *work,
                                   NJ_WORD *word, NJ_CHAR *string) {
    NJ_INT16 ret;
    NJ_CHAR* str;

    if (request == NJG_OP_GET_STRING) {
        ret = njx_get_candidate(iwnn, &(work->rmn_result[word->stem.loc.current]),
                                work->string, sizeof(work->string));
    } else {
        ret = njx_get_stroke(iwnn, &(work->rmn_result[word->stem.loc.current]),
                             work->string, sizeof(work->string));
    }
    if (ret <= 0) {
        return ret; /*NCH*/
    } else if (ret < NJ_MAX_CHAR_LEN) {
        str = &(work->string[ret - 1]); /*NCH*/
    } else {
        str = &(work->string[ret - NJ_MAX_CHAR_LEN]);
        while (nj_charlen(str) != 1) {
            str++;
        }
    }

    nj_strcpy(string, str);

    return (NJ_INT16)nj_strlen(string);
}

/**
 * 付加情報文字列取得
 *
 * @param[in]  iwnn        解析情報クラス
 * @param[in]  work        作業領域
 * @param[in]  word        文節情報
 * @param[out] additional  表記文字列格納バッファ
 *
 * @return  格納文字列の文字配列長
 */
static NJ_INT16 njg_rmn_get_additional(NJ_CLASS *iwnn, NJEX_RMN_WORK *work, NJ_WORD *word,
                                       NJ_CHAR *additional) {
    NJ_CHAR* str = NULL;
    NJ_INT32 ret;
    NJ_INT32 i;

    ret = njx_get_additional_info(iwnn, &(work->rmn_result[word->stem.loc.current]),
                                  0, work->string, sizeof(work->string));
    if (ret <= 0) {
        return (NJ_INT16)ret;
    }

    /*
     * 末尾の表記に対応する付加情報文字列を取得する
     * 付加情報文字列の末尾は必ず声調か区切り文字のため、
     * 後ろから2番目以前の文字列を確認する
     */
    for (i = (ret - 2); i >= 0; i--) {
        if (NJEX_IS_SEPARATE_CHAR(&(work->string[i])) == 1) {
            str = &(work->string[i + 1]);
            break;
        }
    }
    if (str == NULL) {
        return 0;
    }

    nj_strcpy(additional, str);

    return (NJ_INT16)nj_strlen(str);
}

