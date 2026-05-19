/**
 * @file
 *  [拡張] iWnn標準複合語予測検索用擬似辞書
 *
 * 予測候補取得において学習辞書では作成できない複合語を
 * 検索候補対象とするための擬似辞書。
 *
 * NJ_CLASS内部に保存された複合語予測候補のリストを、
 * 本擬似辞書に設定された辞書頻度値の範囲で出力する。
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2010-2025 All Rights Reserved.
 */
#include "ex_cmpdg.h"
#include "nj_ext.h"
#include "njd.h"
#include "nj_err.h"

/************************************************/
/*         define  宣  言                       */
/************************************************/
/*
 * 文字種ごとの文字長定義
 */
/** 半角文字長 */
#define NJG_CMPDG_HAN_MOJI_LEN  1
/** 全角文字長 */
#define NJG_CMPDG_ZEN_MOJI_LEN  1

/************************************************/
/*              マ ク ロ 宣 言                  */
/************************************************/
/**
 * 複合語擬似辞書から検索対象の複合語予測候補かの判定
 *
 * @param[in] x  複合語予測結果保持情報(NJ_CMPDG_RESULT *)
 * @param[in] y  複合語予測結果保持情報index番号(NJ_INT16)
 * @param[in] z  検索読み文字長(NJ_UINT16)
 *
 * @retval 1  複合語検索対象候補
 * @retval 0  複合語未検索対象候補
 */
#define NJG_IS_CMPDG_WORD(x, y, z)     \
    ((((x)->index == (y)) && ((x)->yomi_toplen <= (z))) ? 1 : 0)

/**
 * NJ_CHAR/NJ_UINT8型の2バイト文字を、NJ_UINT16型へ変換。
 *
 * @attention
 *  あらかじめ、2バイト文字であることがわかっていないと使用できない。
 *
 * @param[in] x  変換対象文字列(2byte) (NJ_CHAR* or NJ_UINT8)
 *
 * @return 変換後データ (NJ_UINT16)
 *
 */
#define NJG_CMPDG_CONV_TO_WCHAR(x)    \
    ((NJ_UINT16)((((NJ_UINT16)(*((NJ_UINT8*)(x))) << 8) & 0xff00) | (*(((NJ_UINT8*)(x))+1) & 0xff)))

/***********************************************************************
 * 内部関数 プロトタイプ宣言
 ***********************************************************************/
static NJ_INT16 njex_cmpdg_chk_yomi_match(NJ_CHAR *yomi, NJ_UINT16 len, NJ_CHAR *yomi_buff,
                                          NJ_CHARSET* charset);


/**
 * 複合語予測擬似辞書 辞書インタフェース
 *
 * @param[in,out] iwnn      iWnn内部情報(通常は参照のみ)
 * @param[in]     request   iWnnからの処理要求
 *                          - NJG_OP_SEARCH：初回検索
 *                          - NJG_OP_SEARCH_NEXT：次候補検索
 *                          - NJG_OP_GET_WORD_INFO：単語情報取得
 *                          - NJG_OP_GET_STROKE：読み文字列取得
 *                          - NJG_OP_GET_STRING：候補文字列取得
 *                          - NJG_OP_GET_ADDITIONAL：付加情報取得
 *                          - NJG_OP_LEARN：単語学習
 *                          - NJG_OP_UNDO_LEARN：学習UNDO
 *                          - NJG_OP_ADD_WORD：単語登録
 *                          - NJG_OP_DEL_WORD：単語削除
 * @param[in,out] message   iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval >=0 正常終了(requestの種類によって規定)
 * @retval <0  以上終了
 */
NJ_EXTERN NJ_INT16 njex_cmpdg_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message)
{
    NJ_CHAR*  yomi;
    NJ_CMPDG_RESULT* p_cmpdg;
    NJ_UINT32 i, cnt;
    NJ_UINT32 index_bottom ,cnt_index;
    NJ_UINT32 cnt_chk = 0;
    NJ_UINT32 index_chk = 0xFFFFFFFF;
    NJ_INT16  hindo_chk = -1;
    NJ_INT16  ret;
    NJ_UINT16 ylen;
    NJ_UINT16 yclen;
    NJ_CHAR   yomi_buff[NJ_MAX_LEN + NJ_TERM_LEN];
    NJ_UINT8  bottomflg = 0;



    /* オプション設定に複合語予測学習機能ONされていない場合 */
    if (!(iwnn->option_data.ext_mode & NJ_OPT_FORECAST_COMPOUND_WORD)) {
        /* 動作させない */
        return 0;
    }

    switch (request) {
    case NJG_OP_SEARCH:            /* 初回検索 */
        if ((message->condition->operation != NJ_CUR_OP_FORE) ||
            (message->condition->mode != NJ_CUR_MODE_FREQ) ||
            (iwnn->cmpdg_info.count == 0) ||
            (iwnn->njc_mode != 0) ||
            !((iwnn->njc_mode == 0) &&
              (iwnn->environment.type == NJ_ANALYZE_FORWARD_SEARCH2))) {
            /* 第2予測候補取得時、複合語予測情報候補ありの場合以外は候補なしとする */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        if ((iwnn->environment.compound_cnt >= iwnn->environment.option.forecast_compound_limit)
            || (iwnn->environment.learn_cnt >= iwnn->environment.option.forecast_learn_limit)) {
            /* 複合語予測最大候補取得数、または学習辞書内最大予測候補取得数を超える場合は候補なしとする */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        yomi = message->condition->yomi;
        ylen = message->condition->ylen;
        message->location->loct.top = 0;
        message->location->loct.bottom = NJ_MAX_CMPDG_RESULTS - 1;

        /* index番号は1originの為、初期値1から処理開始 */
        for (i = 1; i <= iwnn->cmpdg_info.count; i++) {
            /* 複合語予測結果保持情報設定 */
            p_cmpdg = &iwnn->cmpdg_info.cmpdg_data[0];

            for (cnt = 0; cnt <= message->location->loct.bottom; cnt++) {
                /* 検索対象の複合語予測候補かどうか */
                if (NJG_IS_CMPDG_WORD(p_cmpdg, i, ylen)) {
                    /* 検索対象の読みが最小読み文字列長より小さい場合 */
                    if (p_cmpdg->yomi_len < iwnn->environment.option.char_min) {
                        /* 複合語検索対象外 */
                        break;
                    }
                    /* 対象複合語の読み文字列取得 */
                    ret = njd_l_get_stroke(iwnn, &(p_cmpdg->result.word), &yomi_buff[0], sizeof(yomi_buff));
                    if (ret < 0) {
                        /* エラーの場合は、検索対象外(SKIP) */
                        break; /*NCH*/
                    }
                    /* 検索対象の場合は、最小読み文字列長と最大読み文字列長の範囲内であるかを判定 */
                    yclen = nj_charlen(yomi_buff);
                    if ((yclen < iwnn->environment.option.char_min) ||
                        (yclen > iwnn->environment.option.char_max)) {
                        /* 予測オプション文字列値範囲外の為、複合語検索対象外 */
                        break;
                    }
                    if (njex_cmpdg_chk_yomi_match(yomi, ylen, yomi_buff, iwnn->environment.cursor.cond.charset) == 1) {
                        if (hindo_chk < p_cmpdg->result.word.stem.hindo) {
                            /* 最高頻度のものを取得 */
                            cnt_chk = cnt;
                            hindo_chk = p_cmpdg->result.word.stem.hindo;
                        }
                    }
                    break;
                }
                p_cmpdg++;
            }
        }

        if (hindo_chk == -1) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        /**
         * 出力パラメータを設定
         * current_infoは2文節(0x20) + 複合語bit(0x80)の設定の為、0xa0とする。
         * 頻度値に関しては辞書頻度値を考慮せず、処理結果構造体の頻度値を設定する。
         */
        message->location->loct.current = cnt_chk;
        message->location->loct.current_info = 0xa0;
        message->location->cache_freq = hindo_chk;
        message->location->loct.status = NJ_ST_SEARCH_READY;
        iwnn->environment.compound_cnt++;
        return 1;

    case NJG_OP_SEARCH_NEXT:        /* 次候補検索 */
        if ((message->condition->operation != NJ_CUR_OP_FORE) ||
            (message->condition->mode != NJ_CUR_MODE_FREQ) ||
            ((iwnn->cmpdg_info.cmpdg_data[message->location->loct.current].index + 1) == NJ_MAX_REFER_CMPDG_RESULTS + 1) ||
            (iwnn->njc_mode != 0) ||
            !((iwnn->njc_mode == 0) &&
              (iwnn->environment.type == NJ_ANALYZE_FORWARD_SEARCH2))) {
            /* 第2予測候補取得時、複合語予測情報候補ありの場合以外は候補なしとする */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        if ((iwnn->environment.compound_cnt >= iwnn->environment.option.forecast_compound_limit)
            || ((iwnn->environment.learn_cnt + 1) >= iwnn->environment.option.forecast_learn_limit)) {
            /* 複合語予測最大候補取得数、または学習辞書内最大予測候補取得数を超える場合は候補なしとする */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        yomi = message->condition->yomi;
        ylen = message->condition->ylen;
        cnt_index = iwnn->cmpdg_info.cmpdg_data[message->location->loct.current].index + 1;
        index_bottom = iwnn->cmpdg_info.count;

        if (cnt_index > index_bottom) {
            bottomflg = 1;
            cnt_index = 1;
            index_bottom = iwnn->cmpdg_info.cmpdg_data[message->location->loct.current].index - 1;
        }

        for (i = cnt_index; i <= index_bottom; i++) {
            /* 複合語予測結果保持情報設定 */
            p_cmpdg = &iwnn->cmpdg_info.cmpdg_data[0];

            for (cnt = 0; cnt <= message->location->loct.bottom; cnt++) {

                /* 検索対象の複合語予測候補かどうか */
                if (NJG_IS_CMPDG_WORD(p_cmpdg, i, ylen)) {
                    /* indexが一致している為、以降処理失敗時は次indexへ遷移 */
                    /* 検索対象の読みが最小読み文字列長より小さい場合 */
                    if (p_cmpdg->yomi_len < iwnn->environment.option.char_min) {
                        /* 複合語検索対象外 */
                        break; /*NCH*/
                    }
                    /* 対象複合語の読み文字列取得 */
                    ret = njd_l_get_stroke(iwnn, &(p_cmpdg->result.word), &yomi_buff[0], sizeof(yomi_buff));
                    if (ret < 0) {
                        /* エラーの場合は、検索対象外(SKIP) */
                        break; /*NCH*/
                    }
                    /* 検索対象の場合は、最小読み文字列長と最大読み文字列長の範囲内であるかを判定 */
                    yclen = nj_charlen(yomi_buff);
                    if ((yclen < iwnn->environment.option.char_min) ||
                        (yclen > iwnn->environment.option.char_max)) {
                        /* 予測オプション文字列値範囲外の為、複合語検索対象外 */
                        break;
                    }
                    if (njex_cmpdg_chk_yomi_match(yomi, ylen, yomi_buff, iwnn->environment.cursor.cond.charset) == 1) {
                        /* 検索中頻度と等しい かつ 検索候補がカレント位置以降の場合 */
                        if ((p_cmpdg->result.word.stem.hindo == message->location->cache_freq) && (i > iwnn->cmpdg_info.cmpdg_data[message->location->loct.current].index)) {
                            /* その中でindexが小さいものを取得 */
                            if (i < index_chk) {
                                cnt_chk = cnt;
                                hindo_chk = p_cmpdg->result.word.stem.hindo;
                                index_chk = i;
                            }
                        /* 検索中頻度がカレント頻度より低い場合 */
                        } else if (p_cmpdg->result.word.stem.hindo < message->location->cache_freq) {
                            /* その中で最高頻度のものを取得 */
                            if ((hindo_chk < p_cmpdg->result.word.stem.hindo) || ((hindo_chk == p_cmpdg->result.word.stem.hindo) && (i < index_chk))) {
                                cnt_chk = cnt;
                                hindo_chk = p_cmpdg->result.word.stem.hindo;
                                index_chk = i;
                            }
                        }
                    }
                    break;
                }
                p_cmpdg++;
            }
            if ((i >= index_bottom) && (bottomflg == 0)) {
                bottomflg = 1;
                i = 0;
                index_bottom = iwnn->cmpdg_info.cmpdg_data[message->location->loct.current].index - 1;
            }
        }

        if (hindo_chk == -1) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return 0;
        }

        /**
         * 出力パラメータを設定
         * current_infoは2文節(0x20) + 複合語bit(0x80)の設定の為、0xa0とする。
         * 頻度値に関しては辞書頻度値を考慮せず、処理結果構造体の頻度値を設定する。
         */
        message->location->loct.current = cnt_chk;
        message->location->loct.current_info = 0xa0;
        message->location->cache_freq = hindo_chk;
        message->location->loct.status = NJ_ST_SEARCH_READY;
        iwnn->environment.compound_cnt++;
        return 1;

    case NJG_OP_GET_WORD_INFO:     /* 単語情報取得 */
        if (message->location->loct.current > message->location->loct.bottom) {
            /* 念のため保持候補の範囲をチェック。ココを通ることはない */
            return (-1); /*NCH*/
        }
        *(message->word) = iwnn->cmpdg_info.cmpdg_data[message->location->loct.current].result.word;
        message->word->stem.hindo = message->location->cache_freq;
        return 0;

    case NJG_OP_GET_STROKE:        /* 読み文字列取得 */
    case NJG_OP_GET_STRING:        /* 候補文字列取得 */
    case NJG_OP_GET_ADDITIONAL:    /* 付加情報取得 */
        return (-1); /*NCH*/

    case NJG_OP_LEARN:             /* 単語学習 */
    case NJG_OP_UNDO_LEARN:        /* 学習UNDO */
    case NJG_OP_ADD_WORD:          /* 単語登録 */
    case NJG_OP_DEL_WORD:          /* 単語削除 */
        /* 非対応の操作 */
        return 0;

    default:
        break; /*NCH*/
    }
    return (-1); /* エラー */ /*NCH*/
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
static NJ_INT16 njex_cmpdg_chk_yomi_match(NJ_CHAR *yomi, NJ_UINT16 len, NJ_CHAR *yomi_buff,
                                          NJ_CHARSET* charset)
{
    NJ_CHAR* dst;
    NJ_UINT16 cnt;
    NJ_UINT16 i;
    NJ_UINT16 tolen = 0;
    NJ_INT16  found = 0;
    NJ_UINT16 start;
    NJ_UINT16 end;

    dst = yomi_buff;
    cnt = 0;
    while (cnt < len) {
        found = 0;

        if (NJG_CMPDG_CONV_TO_WCHAR(yomi) != NJG_CMPDG_CONV_TO_WCHAR(dst)) {
            /* マッチングしない場合は曖昧検索でマッチするかチェックする */
            if (charset == NULL) {
                /* あいまい文字セットが指定されていない為不一致とする */
                return 0;
            }
            /* yomiに一致するあいまい文字セットの範囲を２分検索する */
            if (njd_search_charset_range(charset, yomi, &start, &end) == 1) {
                /* 範囲が見つかった */
                for (i = start; i <= end; i++) {
                    tolen = nj_strlen(charset->to[i]);
                    if (nj_strncmp(charset->to[i], dst, tolen) == 0) {
                        /* 曖昧検索で一致する為、一致と見なす */
                        found = 1;
                        break;
                    }
                }
            }
            if (found == 1) {
                /* 曖昧検索で一致した */
                dst += tolen;
            } else {
                /* 曖昧検索でも一致しなかった */
                return 0;
            }
        } else {
            dst += NJG_CMPDG_ZEN_MOJI_LEN;
        }
        yomi += NJG_CMPDG_ZEN_MOJI_LEN;
        cnt += NJG_CMPDG_ZEN_MOJI_LEN;
    }

    return 1;
}
