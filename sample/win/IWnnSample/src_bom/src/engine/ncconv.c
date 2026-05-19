/**
 * @file
 *   変換部 変換処理
 *
 *   単文節、連文節変換を行う。
 *
 * @author
 *   Copyright (C) OMRON DIGITAL Co., Ltd. 2008-2026 All Rights Reserved.
 */

/************************************************/
/*           インクルードファイル               */
/************************************************/
#include "nj_lib.h"
#include "nj_err.h"
#include "nj_dicif.h"
#include "njfilter.h"
#include "nj_ext.h"
#include "nj_dic.h"
#include "njc.h"
#include "nje.h"
#include "njd.h"

/************************************************/
/*        static 変数宣言                       */
/************************************************/

/************************************************/
/*              define  宣  言                  */
/************************************************/
/*
 * 全候補解析 状態遷移種別
 */
/** 全候補：初期状態 */
#define ZEN_MODE_INIT 0
/** 全候補：学習辞書検索状態 */
#define ZEN_MODE_LEARN_PROC 1
/** 全候補：辞書検索状態 */
#define ZEN_MODE_NORMAL_PROC 2
/** 全候補：擬似候補検索状態-iWnnでは未使用- */
#define ZEN_MODE_GIJI_PROC 3
/** 全候補：完了状態 */
#define ZEN_MODE_END 4

/**
 * カタカナ語連結ヒューリスティックの強度を決める定数
 * （値の意味はソースコード参照）
 */
#define NJ_KATA_CONNECT_LEN     3

/**
 * 変換時、自立語解析を行う同読み長の解析文最大数
 */
#define NJ_CONV_MAX_SENTENCE_SAME_LEN    3

/**
 * 文末終端ベクトルのチェック
 *
 * @param  mode     変換モード(NJ_CLASS::njc_mode)
 * @param  con      接続条件(NJC_WORK_SENTENCE::connect)
 * @param  hinsi    品詞情報(NJC_HINSI_INFO)
 */
#define CONNECT_R_SENTENCE_END(mode, con, hinsi)                        \
    ((((mode) != NJC_MODE_MORPHO) && CONNECT_R((con), (hinsi).f_v1)) || \
     (((mode) == NJC_MODE_MORPHO) && CONNECT_R((con), (hinsi).f_v2)))    


/**
 * (文末のみ対象)文末終端ベクトルのチェック
 *
 * @param  mode     変換モード(NJ_CLASS::njc_mode)
 * @param  con      接続条件(NJC_WORK_SENTENCE::connect)
 * @param  hinsi    品詞情報(NJC_HINSI_INFO)
 */
#define CONNECT_PHR_R_SENTENCE_END(mode, con, hinsi)                \
    (((mode) != NJC_MODE_MORPHO) && CONNECT_R((con), (hinsi).f_v1))    

/**
 * (文末を除く)文節末終端ベクトルのチェック
 *
 * @param  mode     変換モード(NJ_CLASS::njc_mode)
 * @param  con      接続条件(NJC_WORK_SENTENCE::connect)
 * @param  hinsi    品詞情報(NJC_HINSI_INFO)
 */
#define CONNECT_R_PHRASE_END(mode, con, hinsi)                          \
    ((((mode) != NJC_MODE_MORPHO) && CONNECT_R((con), (hinsi).f_v3)) || \
     (((mode) == NJC_MODE_MORPHO) && CONNECT_R((con), (hinsi).f_v2)))    

/**
 * 候補文字列配列長のチェック
 *
 * 残り読み文字列を考慮して、残り読み文字列で擬似候補が生成可能であることを条件とする。
 *
 * @param  mode     iwnn->njc_mode
 * @param  njcconv  解析に使用中のNJC_CONV
 * @param  decided  連文節変換途中で確定済みの読み文字配列長
 * @param  reprLen  追加しようとしている候補文字配列長
 * @param  yomiLen  追加しようとしている読み文字配列長
 *
 * @retval =0  候補文字列配列長が範囲内
 * @retval !=0 候補文字列配列長が最大値を超えている
 */
#define REPR_LEN_EXCEED(mode, njcconv, decided, reprLen, yomiLen)       \
    ( ((mode) != NJC_MODE_MORPHO)                                       \
      ? ((reprLen) > ((njcconv)->maxRltLen - (njcconv)->restYomiLen + (yomiLen) - (decided))) \
      : ((reprLen) > ((njcconv)->maxRltLen)) )            \

/**
 * 単語IDを取得する
 *
 * @param[in] x  単語情報（NJ_WORD*)
 *
 * @return       単語ID
 */
#define WORD_GET_ID(x)       ((x)->stem.loc.top + (x)->stem.loc.current)


/************************************************/
/*              構 造 体 宣 言                  */
/************************************************/

/************************************************/
/*              prototype  宣  言               */
/************************************************/
/* 共通 */

/* 変換関連 */
static NJ_INT16 conv_multiConv(NJ_CLASS *iwnn, NJC_CONV *work,
                               NJC_SENTENCE *result);
static NJ_INT16 conv_stemProcess(NJ_CLASS *iwnn, NJC_CONV *x,
                                 NJC_SENTENCE *conv_result);
static NJ_INT16 conv_fzkProcess(NJ_CLASS *iwnn, NJC_CONV *x,
                                NJC_SENTENCE *conv_result);
static NJ_INT16 conv_gijiProcess(NJ_CLASS *iwnn, NJC_CONV *x, NJC_SENTENCE *result,
                                 NJ_UINT8 first);
static NJ_INT16 conv_phrProcess(NJ_CLASS *iwnn, NJC_CONV *work, NJC_SENTENCE *conv_result);
static NJ_INT16 conv_replaceSentence(NJ_CLASS *iwnn, NJC_WORK_SENTENCE *work, NJ_INT16 *sent_num);
static void conv_sortArea(NJC_WORK_SENTENCE *work, NJ_INT16 sent_num, NJ_INT16 sentID);
static NJ_INT16 conv_appendPhrSent(NJ_CLASS* iwnn, NJC_CONV *work);
static void conv_removeSent(NJC_CONV *x, NJ_INT16 N);
static NJ_UINT16 conv_removePhrSent(NJC_WORK_SENTENCE *work, NJ_UINT16 sent_num);
static NJ_INT16 conv_getShortestLen(NJC_WORK_SENTENCE *work, NJ_INT16 *sent_num, NJ_INT16 N, NJ_INT16 *topID);
static void sent_init(NJC_SENTENCE *s);
static void conv_init(NJC_CONV *work);
static void rlt_init(NJ_RESULT *r);
static void info_init(NJC_PHRASE_INFO *info);
static void wsent_init(NJC_WORK_SENTENCE *ws);
static NJ_INT16 conv_env_set(NJ_CLASS *iwnn, NJC_CONV *work);
static NJ_INT16 wsent_pushPhrase(NJ_CLASS *iwnn, NJC_CONV *x, NJC_WORK_SENTENCE *ws,
                                 NJ_RESULT *phr, NJC_PHRASE_INFO* info);
static NJ_RESULT *wsent_popPhrase(NJ_CLASS *iwnn, NJC_CONV *x,
                                  NJC_WORK_SENTENCE *ws, NJC_PHRASE_INFO** info);
static void rlt_setHiraGiji(NJ_RESULT *r, NJ_UINT16 len,
                            NJ_UINT16 f_giji, NJ_UINT16 r_giji);
static NJ_UINT16 sent_copyPhrase(NJ_CLASS *iwnn, NJC_CONV *xx, NJC_SENTENCE *x,
                                 NJC_WORK_SENTENCE *sent, NJ_INT16 num);
static void wsent_reducePhrases(NJ_CLASS *iwnn, NJC_WORK_SENTENCE *ws);
static NJ_INT32 conv_getScore(NJ_CLASS *iwnn, NJ_RESULT *result, NJ_RESULT *prev_result);
static NJ_INT32 conv_getScore_from_attr(NJ_CLASS *iwnn, NJ_RESULT *result, NJ_RESULT *prev_result);

/* 全候補取得関連 */
static NJ_UINT8 connect(NJ_DIC_HANDLE rule, NJC_HINSI_INFO *info,
                        NJ_UINT16 posB, NJ_UINT16 posF);
static void fzk_rlt_init(NJC_FZK_RESULT *r);
static void cand_init(NJ_CLASS *iwnn, NJC_CANDIDATE *x);
static NJ_INT16 cand_env_set(NJC_CANDIDATE *x);
static NJ_INT16 cand_getCandidate(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_RESULT *result);
static NJ_INT16 cand_fzkProcess(NJ_CLASS *iwnn, NJC_CANDIDATE *x);
static NJ_UINT16 cand_dummyProcess(NJC_CANDIDATE *x);
static void cand_sortDummyArea(NJC_CANDIDATE *x, NJ_INT16 phrID);
static NJ_INT16 cand_replacePhrase(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_UINT8 overwrite, NJ_INT16* phrID_after);
static NJ_INT16 cand_getEqualPhrase(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_UINT16 phr_off);
static NJ_INT16 cand_sortArea(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_INT16 phrID);
static NJ_INT16 cand_getShortestLen(NJC_CANDIDATE *x, NJ_INT16 *N,
                                    NJ_INT16 *topID);
static void cand_removeCandidate(NJC_CANDIDATE *x, NJ_UINT16 idx);
static NJ_INT16 cand_stemProcess(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_RESULT *ret_result);
static NJ_INT32 cand_getScore(NJ_RESULT* result);




/**********************************************************************
 * function
 **********************************************************************/




/**
 * 変換処理
 *
 * @param[in,out] iwnn        解析情報クラス
 * @param[in]     dics          変換で利用対象となる辞書セット
 * @param[in]     yomi          変換を行う文字列(NUL止め)
 * @param[in]     analyze_level 解析文節数(1:単文節変換、1<:連文節変換)
 * @param[in]     devide_pos    文節区切り位置(0:指定なし)
 * @param[in]     results       処理結果格納バッファ
 *                              analyze_level分の領域を呼出元で用意すること。
 * @param[in]     nogiji        0:変換解析過程で擬似候補生成許可、1:生成禁止
 *
 * @retval >0 resultsへ格納した処理結果数(=文節数)
 * @retval <0 異常終了
 */
NJ_INT16 njc_conv(NJ_CLASS *iwnn, NJ_DIC_SET *dics, NJ_CHAR  *yomi, NJ_UINT8 analyze_level,
                  NJ_UINT8 devide_pos, NJ_RESULT *results, NJ_UINT8 nogiji) {

    NJ_RESULT target;           /* 文節情報 */
    NJC_CONV *convBuf;          /* 連文節変換処理ワーク */
    NJC_SENTENCE *convResult;   /* 連文節変換処理結果保持領域 */
    NJ_RESULT *target_ptr;
    NJ_INT16 ret = 0;           /* 戻り値   */
    NJ_INT16 i;
    NJ_UINT16 len;              /* 変換対象読み文字列 */
    NJ_INT16 gfpos, gbpos;      /* 擬似品詞番号 */
    NJ_CHAR  swap;              /* NULL設定用読み文字退避エリア */


    /*
     * 引数チェック
     */

    /*
     * 第1引数(iwnn)がNULLであれば、異常とする。
     */
    if (iwnn == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_PARAM_ENV_NULL); /*NCH_FB*/
    }

    /*
     * 処理結果格納バッファがNULL(未指定)の場合は異常
     */
    if (results == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_PARAM_RESULT_NULL);
    }

    /*
     * 読み文字列のチェック
     */
    if (yomi == NULL) {
        /*
         * 変換を行う読み文字列がNULL(未指定)の場合は異常
         */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_PARAM_YOMI_NULL);
    } else {

        if (iwnn->njc_mode == NJC_MODE_MORPHO) {
            if (NJ_CHAR_STRLEN_IS_0(yomi)) {
                return 0;
            }
            if (devide_pos != 0) {
                return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_PARAM_KUGIRI);/*NCH*/
            }
        } else {
            len = nj_strlen(yomi);

            if ((len == 0) || (len > NJ_MAX_LEN)) {
                return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_PARAM_YOMI_SIZE);
            }

            /*
             * 文節区切り位置が、読み文字配列長－１よりも大きい場合は異常
             */
            if (len < (NJ_UINT16)devide_pos) {
                return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_PARAM_KUGIRI);
            }
        }

    }
    /* キャッシュ検索モード無効にする。*/
    dics->mode = 0x0000;
    /*
     * 解析文節数が規定(1以上NJ_MAX_PHRASE以下)の場合は異常
     */
    /*
     * ただし、形態素解析ではチェックしない
     */
    if (iwnn->njc_mode != NJC_MODE_MORPHO) {
        if ((analyze_level < 1) || (analyze_level > NJ_MAX_PHRASE)) {
            return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_PARAM_ILLEGAL_LEVEL); /*NCH_FB*/
        }
    }

    if (analyze_level == 1) {
        /*
         * [単文節変換]
         */
        if ((iwnn->njc_mode == NJC_MODE_NOT_CONVERTED) &&
            (iwnn->environment.level != 0)) {
            return 0;
        }

        /* 全候補取得条件設定 */
        rlt_init(&target);
        target.word.yomi = yomi;
        NJ_SET_YLEN_TO_STEM(&target.word, nj_strlen(yomi));

        /* 全候補取得を行い、その第１候補を単文節変換結果とする */
        ret = njc_zenkouho1(iwnn, dics, &target, &results[0]);
        if (ret == 0) {
            /*
             * 単文節変換結果の取得に失敗した場合は、
             * 擬似候補を返す。
             */
            gfpos = njd_r_get_hinsi(dics->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_F);
            gbpos = njd_r_get_hinsi(dics->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_B);
            if ((gfpos == 0) || (gbpos == 0)) {
                return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_DIC_BROKEN);
            }
            rlt_setHiraGiji(&results[0], (NJ_UINT16)nj_strlen(yomi), gfpos, gbpos);
            results[0].word.yomi = target.word.yomi;

            /* 戻り値に１を格納 */
            ret = 1;
        }
        if (ret > 0) {
            /* 正常に取得できた場合は、リターン値に候補数１を設定 */
            ret = 1;
            /* オペレーションIDを単文節変換の結果に変更する */
            results[0].operation_id &= ~NJ_FUNC_MASK;
            results[0].operation_id |= NJ_FUNC_ZENKOUHO;
            results[0].operation_id &= ~NJ_OP_MASK;
            results[0].operation_id |= NJ_OP_CONVERT;
        } /* その他は異常 */

    } else {
        /*
         * [連文節変換-文節区切位置指定あり]
         */
        if (devide_pos != 0) {
            convResult = NULL;
            if (nj_strlen(yomi) > devide_pos) {
                /* 区切り位置後方の読みを連文節変換 */

                /* 連文節変換処理結果保持領域 初期化 */
                convResult = &(iwnn->m_ConvResult);
                sent_init(convResult);
                convResult->phrases = &results[1];
                convResult->phrMax = analyze_level - 1;

                convBuf = &(iwnn->buf_conv);
                if ((iwnn->njc_mode != NJC_MODE_NOT_CONVERTED) ||
                    (iwnn->environment.level == 0)) {
                    /* 連文節変換処理ワーク 初期化 */
                    conv_init(convBuf);

                    /* 連文節解析条件設定 */
                    convResult->yomi = yomi + devide_pos;
                    convBuf->cond.nogiji = 0; /* 固定：擬似候補生成可能 */
                    convBuf->cond.level = analyze_level - 1;
                    convBuf->cond.ds = dics;
                    convBuf->maxRltLen = NJ_MAX_RESULT_LEN;

                    /* 連文節解析実行 */
                    ret = conv_multiConv(iwnn, convBuf, convResult);
                    if (ret == 0) {
                        /*
                         * 連文節変換結果の取得に失敗した場合は、
                         * 擬似候補を返す。
                         */
                        gfpos = njd_r_get_hinsi(dics->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_F); /*NCH_FB*/
                        gbpos = njd_r_get_hinsi(dics->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_B); /*NCH_FB*/
                        if ((gfpos == 0) || (gbpos == 0)) { /*NCH_FB*/
                            return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_DIC_BROKEN); /*NCH_FB*/
                        }
                        rlt_setHiraGiji(&results[1], /*NCH_FB*/
                                        (NJ_UINT16)nj_strlen(yomi + devide_pos), gfpos, gbpos); /*NCH_FB*/
                        results[1].word.yomi = yomi + devide_pos; /*NCH_FB*/

                        /* 戻り値に1を格納する */
                        ret = 1; /*NCH_FB*/
                    }
                    if (ret < 0) {
                        /* 連文節変換処理で異常が発生した */
                        return ret; /*NCH_FB*/
                    }
                } else {
                    for (i = iwnn->environment.level; i < convBuf->sentNum; i++) {
                        if ((convBuf->sentence[i].rphrNum == convBuf->sentence[i].wphrNum) &&
                            (convBuf->sentence[i].yomiLen == (nj_strlen(yomi) - devide_pos))) {

                            if (CONNECT_R_SENTENCE_END(iwnn->njc_mode, convBuf->sentence[i].connect, convBuf->hinsi) != 0) {
                                ret = sent_copyPhrase(iwnn, convBuf, convResult,
                                                      &(convBuf->sentence[i]),
                                                      convBuf->sentence[i].rphrNum);
                                break;
                            }
                            iwnn->environment.level++;
                        } else {
                            return 0;
                        }
                    }
                    if (i >= convBuf->sentNum) {
                        return 0;
                    }
                }
            }

            /* 区切り位置前方の読みを単文節変換 */
            rlt_init(&target);
            target.word.yomi = yomi;
            NJ_SET_YLEN_TO_STEM(&target.word, devide_pos);

            /* 読み文字列をNULLターミネートする */
            swap = *(target.word.yomi + devide_pos);
            *(target.word.yomi + devide_pos) = NJ_CHAR_NUL;

            if (convResult == NULL) {  /* 連文節変換未実行 */
                len = 0;
            } else {
                len = convResult->reprLen;
            }
            target_ptr = &target;
            while ((ret = njc_zenkouho1(iwnn, dics, target_ptr, &results[0])) > 0) {
                target_ptr = NULL;
                if ((RLT_GETREPRLEN(&results[0]) + len) <= NJ_MAX_RESULT_LEN) {
                    /*
                     * 全候補結果と連文節変換結果の総表記長が最大長を超えていなければ
                     * その全候補結果を単文節変換結果として、確定する。
                     */
                    break;
                }
            }

            /* 読み文字列をNULLターミネートを解除する */
            *(target.word.yomi + devide_pos) = swap;

            if (ret > 0) { /* 全候補取得正常 */
                /* 戻り値に取得した文節数を格納する */
                if (convResult == NULL) {  /* 連文節変換未実行時(=読み文字列最終に区切り位置) */
                    ret = 1;
                } else {
                    ret = convResult->phrNum + 1;
                }
            } else if (ret == 0) {
                gfpos = njd_r_get_hinsi(dics->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_F);
                gbpos = njd_r_get_hinsi(dics->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_B);
                if ((gfpos == 0) || (gbpos == 0)) {
                    return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_DIC_BROKEN); /*NCH_FB*/
                }
                rlt_setHiraGiji(&results[0], (NJ_UINT16)devide_pos, gfpos, gbpos);
                results[0].word.yomi = target.word.yomi;

                /* ２文節目以降の処理 */
                if (nj_strlen(target.word.yomi + devide_pos) == 0) {
                    /* 入力文字列長と文節区切りが同じ場合は、一文節で返す。*/
                    ret = 1;
                } else {
                    /* 先頭文節の長さ(devide_pos)＋２文節目以降の長さ(len)をチェック */
                    if ((convResult != NULL) && ((devide_pos + len) <= NJ_MAX_RESULT_LEN)) {
                        /* 連文節変換実行済みで最大変換候補長を超えない場合、その連文節変換結果を利用する。*/
                        ret = convResult->phrNum + 1;
                    } else {
                        /* 先頭文節以降を１文節の平仮名擬似候補にする */
                        rlt_setHiraGiji(&results[1], nj_strlen(target.word.yomi + devide_pos), gfpos, gbpos);
                        results[1].word.yomi = target.word.yomi + devide_pos;

                        /* 戻り値に取得した文節数(擬似候補文節数２)を格納する */
                        ret = 2;
                    }

                }
            }

            /* オペレーションIDを連文節変換の結果に変更する */
            for (i = 0; (i < ret) && (i < analyze_level); i++) {
                /* オペレーションIDを連文節変換の結果に変更する */
                results[i].operation_id &= ~NJ_FUNC_MASK;
                results[i].operation_id |= NJ_FUNC_CONVERT_MULTIPLE;
                results[i].operation_id &= ~NJ_OP_MASK;
                results[i].operation_id |= NJ_OP_CONVERT;
            }

        } else {
            /*
             * [連文節変換-文節区切位置指定なし]
             */

            /* 連文節変換処理結果保持領域 初期化 */
            convResult = &(iwnn->m_ConvResult);
            sent_init(convResult);
            convResult->phrases = results; /* 結果格納領域割り当て */
            convResult->phrMax = analyze_level;

            convBuf = &(iwnn->buf_conv);
            if ((iwnn->njc_mode != NJC_MODE_NOT_CONVERTED) ||
                (iwnn->environment.level == 0)) {
                /* 連文節変換処理ワーク 初期化 */
                conv_init(convBuf);

                /* 連文節解析条件設定 */
                convResult->yomi = yomi;
                convBuf->cond.nogiji = (NJ_UINT8)(nogiji ? 1 : 0);
                convBuf->cond.level = analyze_level;
                convBuf->cond.ds = dics;
                if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                    convBuf->maxRltLen = MM_MAX_MORPHO_LEN;
                } else {
                    convBuf->maxRltLen = NJ_MAX_RESULT_LEN;
                }

                /* 連文節解析実行 */
                ret = conv_multiConv(iwnn, convBuf, convResult);
                if (ret == 0) {
                    /* 候補なし */
                    if (nogiji == 1) {
                        ret = 0; /*NCH_FB*/
                    } else {
                        /*
                         * 連文節変換結果の取得に失敗した場合は、
                         * 擬似候補を返す。
                         */
                        gfpos = njd_r_get_hinsi(dics->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_F);
                        gbpos = njd_r_get_hinsi(dics->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_B);
                        if ((gfpos == 0) || (gbpos == 0)) {
                            return NJ_SET_ERR_VAL(NJ_FUNC_NJC_CONV, NJ_ERR_DIC_BROKEN); /*NCH_FB*/
                        }

                        if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                            len = (NJ_UINT16)nj_strlen_limit(yomi, MM_MAX_MORPHO_LEN);
                        } else {
                            len = (NJ_UINT16)nj_strlen(yomi);
                        }
                        rlt_setHiraGiji(&results[0], len, gfpos, gbpos);
                        results[0].word.yomi = yomi;

                        /* 戻り値に1を格納する */
                        ret = 1;
                    }
                }
            } else {
                ret = 0;
                for (i = iwnn->environment.level; i < convBuf->sentNum; i++) {
                    if (((convBuf->sentence[i].rphrNum > 1) ||
                         ((convBuf->sentence[i].rphrNum == 1) &&
                          (convBuf->sentence[i].phrases[0].word.stem.loc.current_info != 0x10))) &&
                        (convBuf->sentence[i].rphrNum == convBuf->sentence[i].wphrNum) &&
                        (convBuf->sentence[i].yomiLen == nj_strlen(yomi))) {

                        if (CONNECT_R_SENTENCE_END(iwnn->njc_mode, convBuf->sentence[i].connect, convBuf->hinsi) != 0) {
                            ret = sent_copyPhrase(iwnn, convBuf, convResult,
                                                  &(convBuf->sentence[i]),
                                                  convBuf->sentence[i].rphrNum);
                            break;
                        }
                        iwnn->environment.level++;
                    } else {
                        break;
                    }
                }
            }

            if (ret > 0) {
                /* 取得した候補を連文節変換結果として格納する */
                for (i = 0; (i < ret) && (i < analyze_level); i++) {
                    /* オペレーションIDを連文節変換の結果に変更する */
                    results[i].operation_id &= ~NJ_FUNC_MASK;
                    results[i].operation_id &= ~NJ_OP_MASK;
                    if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                        results[i].operation_id |= NJ_FUNC_SPLIT_WORD;
                        results[i].operation_id |= NJ_OP_MORPHOLIZE;
                    } else {
                        results[i].operation_id |= NJ_FUNC_CONVERT_MULTIPLE;
                        results[i].operation_id |= NJ_OP_CONVERT;
                    }
                }
                ret = i;
            }
        }
    }

    return ret;
}


/**
 * 変換補正補間解析
 *
 * @param[in]     iwnn         解析情報クラス
 * @param[in,out] work         連文節変換処理ワーククラス
 * @param[in]     conv_result  連文節変換処理結果保持領域
 *
 * @retval >=0 連文節変換処理ワークへ新規に追加された補間した変換補正データの個数
 * @retval <0  異常
 */
static NJ_INT16 conv_phrProcess(NJ_CLASS *iwnn, NJC_CONV *work, NJC_SENTENCE *conv_result) {
    NJC_WORK_SENTENCE  *new_sent;                                     /* 新規追加バッファ                                          */
    NJC_WORK_SENTENCE  *work_sent_ptr;                                /* 変換解析バッファ 追加位置                                 */
    NJC_PHRASE_INFO    *info;                                         /* 文節付加情報                                              */
    NJ_RESULT          *phr;                                          /* 新規追加バッファ                                          */
    NJ_CHAR            *search_current_ptr;                           /* 解析対象文字列 現在位置 参照ポインタ(NJ_CHAR*)            */
    NJ_CHAR            *search_2nd_ptr;                               /* 解析対象文字列 繋がり先文字列 参照ポインタ(固定)          */
    NJ_RESULT          result_cand_1st;                               /* 候補情報 繋がり元(1文節目)                                */
    NJ_RESULT          result_cand_2nd;                               /* 候補情報 繋がり先(2文節目)                                */
    NJ_RESULT          result_fzk;                                    /* 候補情報 付属語                                           */
    NJ_DIC_FREQ        dic_freq = {0, 0};                             /* 辞書頻度                                                  */
    NJ_CURSOR          cur_stem;                                      /* 自立語辞書 検索用カーソル                                 */
    NJ_CURSOR          cur_fzk;                                       /* 付属語辞書 検索用カーソル                                 */
    NJ_CURSOR          cur_tmp_fzk;                                   /* 付属語辞書 接続検索用 追加設定カーソル                    */
    NJ_CHAR            tmp_phr_yomi[NJ_MAX_LEN + NJ_TERM_LEN] = {0};  /* 読み文字配列 変換補正 補間用                              */
    NJ_UINT32          relation_tmp[NJ_MAX_PHR_CONNECT];              /* 単語情報(つながりデータ番号)                              */
    NJ_UINT32          dic_type;                                      /* 辞書タイプ                                                */
    NJ_INT16           nth_str_len;                                   /* N番目の文字列長                                           */
    NJ_INT16           comp_fzk_len;                                  /* 圧縮辞書アダプタ  候補文字数取得                          */
    NJ_INT16           ret;                                           /* 関数戻り値                                                */
    NJ_INT16           id;                                            /* 変換解析バッファの現処理位置                              */
    NJ_INT16           sslen;                                         /* N番目に短い解析文の文字列長 (戻り値受け取り用)            */
    NJ_UINT16          slen;                                          /* N番目に短い解析文の文字列長 (エンジン内部 キャスト用)     */
    NJ_UINT16          yomi_len;                                      /* 読み文字列長                                              */
    NJ_UINT16          hyouki_len;                                    /* 表記文字列長                                              */
    NJ_UINT16          tmpYomiLen;                                    /* 候補 読み文字配列長 (自立語 + 付属語)                     */
    NJ_UINT16          tmpReprLen;                                    /* 候補 表記文字配列長 (自立語 + 付属語)                     */
    NJ_UINT16          sent_cnt;                                      /* 変換解析バッファ参照用 ループカウント                     */
    NJ_UINT8           analyze_yomi_len;                              /* 解析対象文字列長                                          */
    NJ_UINT8           cont_num;                                      /* 繋がり文節数                                              */
    NJ_UINT8           exit_flag;                                     /* 辞書検索結果 前方一致候補有無フラグ                       */
    NJ_UINT8           fzk_len;                                       /* 検索対象付属語文字列長                                    */
    NJ_UINT8           gcnt;                                          /* 辞書引き取得単語数                                        */
    NJ_UINT8           i = 0;                                         /* ループカウント                                            */
    NJ_UINT8           yomi_cnt = 0;                                  /* 解析対象文字列参照用 ループカウント                       */



    /* 初期化処理 */
    rlt_init(&result_cand_1st);
    rlt_init(&result_cand_2nd);
    rlt_init(&result_fzk);
    njd_init_search_condition(&(cur_stem.cond));
    njd_init_search_condition(&(cur_fzk.cond));
    njd_init_search_condition(&(cur_tmp_fzk.cond));

    /* 初期設定 */
    work_sent_ptr = &(work->sentence_phr[0]);
    id = 0;
    nth_str_len = 0;
    analyze_yomi_len = nj_strlen(work->pyomi);

    /*
     * 自立語用解析設定 辞書検索カーソル 検索条件(読み以外)設定
     */
    cur_stem.cond.operation      = NJ_CUR_OP_COMP;
    cur_stem.cond.mode           = NJ_CUR_MODE_FREQ;
    cur_stem.cond.ds             = &(work->jds);
    cur_stem.cond.hinsi.foreSize = work->hinsi.fcnt;
    njd_r_get_connect(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], work->hinsi.r_bunto, 0, &(cur_stem.cond.hinsi.fore));
    cur_stem.cond.ds->mode = NJ_CACHE_MODE_NONE;

    /*
     * 付属語用解析設定 辞書検索カーソル 検索条件(読み以外)設定
     */
    cur_fzk.cond.operation      = NJ_CUR_OP_COMP;
    cur_fzk.cond.mode           = NJ_CUR_MODE_FREQ;
    cur_fzk.cond.ds             = &(work->fds);
    cur_fzk.cond.hinsi.foreSize = work->hinsi.fcnt;
    cur_fzk.cond.hinsi.foreFlag = 1;


    /* 辞書検索カーソル 検索条件(読み文字列)設定 */
    cur_stem.cond.yomi = work->pyomi;

    /* 解析対象文字列長分の長さまで繰り返す */
    for (yomi_cnt = 1; yomi_cnt <= analyze_yomi_len; yomi_cnt++) {

        /* 正引き完全一致拡張検索の場合 */
        if (cur_stem.cond.operation == NJ_CUR_OP_COMP_EXT) {
            /* 正引き完全一致検索に切替 */
            cur_stem.cond.operation = NJ_CUR_OP_COMP;
        }

        /* ループ回数で検索文字列長を更新 */
        cur_stem.cond.ylen = yomi_cnt;
        /* 単語検索 実行 */
        ret = njd_search_word(iwnn, &cur_stem, 1, &exit_flag);
        if (ret == 0) {
            /* 候補が無い */
            if (exit_flag == 1) {
                /* 前方一致候補も存在しないので、これ以上検索しても意味なし */
                break; /*NCH*/
            }
            continue;
        } else if (ret < 0) {
            if (NJ_GET_ERR_CODE(ret) == NJ_ERR_YOMI_TOO_LONG) {
                /* 辞書候補なし */
                break;    /* NCH */
            }
            /* 単語検索処理で異常発生 */
            return ret;
        }

        /*
         * 前方から解析して、取得できた全ての単語を取得
         */
        gcnt = 0;
        while ((ret = njd_get_word(iwnn, &cur_stem, &result_cand_1st, 1)) > 0) {
            /* 1文節として扱う自立語解析結果であるため初期化する */
            work_sent_ptr = &(work->sentence_phr[work->sentPhrNum]);
            wsent_init(work_sent_ptr);
            if (++gcnt > NJC_MAX_GET_RESULTS) {
                /* 同読みに対する辞書引き回数制限 */
                break;
            }
            /* 結合文節数、文節オフセットを設定 */
            result_cand_1st.word.stem.loc.current_info = 0x10;

            /* 
             * 等価文判定除外フラグを付与する。
             * 以降の１文節目情報利用時はかならず付与されている状態になる。
             */
            result_cand_1st.word.stem.info4 |= NJ_FLG_WORD_STEM_EQUIVALENCE_SKIP;

            /* 追加する文節情報を更新(つながりデータ番号, 結合文節数)するが、つながりデータがない1文節として扱うために先頭を意図的に"0"更新する */
            result_cand_1st.word.stem.loc.relation[0] = 0;

            /* 文節単位の情報を更新 */
            if (wsent_pushPhrase(iwnn, work, work_sent_ptr, &result_cand_1st, NULL) == 0) {
                continue; /*NCH*/
            }
            /* 文節データを解析文配列へ組み込み */
            (void)conv_replaceSentence(iwnn, work->sentence_phr, &(work->sentPhrNum));
        }
    }
    /* 以降の処理は自立語解析結果が存在する場合に行う処理なので、保持数チェック */
    if (work->sentPhrNum == 0) {
        return 0;
    }

    while ((sslen = conv_getShortestLen(work->sentence_phr, &(work->sentPhrNum), nth_str_len, &id)) >= 0) {
        /* 以降のキャストを省略 */
        slen = (NJ_UINT16)sslen;
        /* ループごとに解析対象文字列の開始位置をずらして、付属語対象の開始位置を調整 */
        search_current_ptr  = work->pyomi + slen;

        /* 付属語を取得して接続できるかが補間候補の基準となるため、付属語取得処理を全体ループとする */
        for (fzk_len = 1; fzk_len < (analyze_yomi_len - slen); fzk_len++) {
            /* 付属語対象文字 開始位置設定 */
            cur_fzk.cond.yomi = search_current_ptr;
            /* 付属語対象文字 文字列長設定 */
            cur_fzk.cond.ylen = fzk_len;


            /* 付属語検索 実行 */
            ret = njd_search_word(iwnn, &cur_fzk, 1, &exit_flag);
            if (ret == 0) {
                if (exit_flag == 1) {
                    /* 前方一致候補も存在しないのでこれ以上検索しても意味なし */
                    break; /*NCH*/
                }
                continue;
            } else if (ret < 0) {
                if (NJ_GET_ERR_CODE(ret) == NJ_ERR_YOMI_TOO_LONG) {
                    /* 辞書候補なし */
                    break;    /* NCH */
                }
                /* 単語検索処理で異常発生 */
                work->sentPhrNum = 0;
                return ret;
            }

            /* N番目の最短読み長の文について接続できるようにループ */
            for (sent_cnt = id; sent_cnt < work->sentPhrNum; sent_cnt++) {
                work_sent_ptr = &(work->sentence_phr[sent_cnt]);
                if (work_sent_ptr->yomiLen != slen) {
                    /* N番目の最短読み長でない */
                    break;
                }

                /* 接続確認も行うため、検索条件に品詞を追加してnjd_get_word()する */
                cur_tmp_fzk = cur_fzk;
                cur_tmp_fzk.cond.hinsi.fore = work_sent_ptr->connect;
                cur_tmp_fzk.cond.hinsi.foreSize = work->hinsi.fcnt;
                cur_tmp_fzk.cond.hinsi.foreFlag = 0;

                /* 付属語を全部取得 */
                while ((ret = njd_get_word(iwnn, &cur_tmp_fzk, &result_fzk, 1)) > 0) {

                    if (!CONNECT_R(work_sent_ptr->connect, NJ_GET_FPOS_FROM_STEM(&result_fzk.word))) {
                        /* 繋がらければ無視*/
                        continue;
                    }

                    /* 付属語候補文字配列長設定 */
                    dic_type = NJ_GET_DIC_TYPE_EX(result_fzk.word.stem.loc.type, result_fzk.word.stem.loc.handle);
                    if (dic_type == NJ_DIC_TYPE_FZK) {
                        /* 該当候補データの情報を取得する */
                        comp_fzk_len = njd_b_get_candidate_size(&result_fzk.word);
                    } else {
                        continue; /* NCH */
                    }

                    /* 変換補正補間データ検索用文字列 */
                    for (yomi_cnt = 0; yomi_cnt < (NJ_MAX_LEN + NJ_TERM_LEN); yomi_cnt++) {
                        tmp_phr_yomi[yomi_cnt] = 0;
                    }
                    nj_strncpy(&(tmp_phr_yomi[0]), work->pyomi, slen);

                    /* 解析対象文字列の、2文節目開始位置を参照させる */
                    search_2nd_ptr = search_current_ptr + cur_fzk.cond.ylen;

                    /* 2文節目開始位置を利用し、変換補正を解析するための文字列を生成する (1文節目文字列 ＋ 2文節目文字列) */
                    nj_strncpy((tmp_phr_yomi + slen), search_2nd_ptr, (analyze_yomi_len  - slen - fzk_len));
                    cur_stem.cond.yomi = &(tmp_phr_yomi[0]);
                    cur_stem.cond.ylen = slen;

                    /* 正引き完全一致拡張検索の場合 */
                    if (cur_stem.cond.operation == NJ_CUR_OP_COMP_EXT) {
                        /* 正引き完全一致検索に切替 */
                        cur_stem.cond.operation = NJ_CUR_OP_COMP;
                    }

                    /* 辞書検索実行 */
                    ret = njd_search_word(iwnn, &cur_stem, 1, &exit_flag);
                    if (ret == 0) {
                        /* 変換補正は解析対象文字列との完全一致が必要になるため、可能な限り検索を行う */
                        continue;
                    } else if (ret < 0) {
                        if (NJ_GET_ERR_CODE(ret) == NJ_ERR_YOMI_TOO_LONG) {
                            /* 辞書候補なし */
                            break;  /*NCH*/
                        }
                        /* 単語検索処理で異常発生 */
                        work->sentPhrNum = 0;  /*NCH*/
                        return ret;  /*NCH*/
                    }

                    /*
                     * 変換補正補間 解析文生成
                     */
                    gcnt = 0;
                    rlt_init(&result_cand_1st);
                    /* 変換補正の繋がり元を取得 */
                    while ((ret = njd_get_word(iwnn, &cur_stem, &result_cand_1st, 1)) > 0) {
                        if (++gcnt > NJC_MAX_GET_RESULTS) {
                            /* 同読みに対する辞書引き回数制限 */
                            break;
                        }

                        /* 繋がり文節数を取得 */
                        cont_num = (NJ_UINT8)(result_cand_1st.word.stem.loc.current_info >> 4) & 0x0F;
                        if (cont_num < 2) {
                            /* 連続文節(2文節)未満は利用しないため、次の変換補正の繋がり元取得に移る */
                            continue;
                        }

                        if ((work_sent_ptr->phrases[0].word.stem.loc.handle != result_cand_1st.word.stem.loc.handle) ||
                            (WORD_GET_ID(&(work_sent_ptr->phrases[0].word)) != WORD_GET_ID(&(result_cand_1st.word)))) {
                            continue;
                        }

                        for (i = 0; i < NJ_MAX_DIC; i++) {
                            if (work->cond.ds->dic[i].handle == result_cand_1st.word.stem.loc.handle) {
                                dic_freq.base = work->cond.ds->dic[i].dic_freq[NJ_MODE_TYPE_HENKAN].base;
                                dic_freq.high = work->cond.ds->dic[i].dic_freq[NJ_MODE_TYPE_HENKAN].high;
                                break;
                            }
                        }

                        for (i = 0; i < NJ_MAX_PHR_CONNECT; i++) {
                            /* 変換補正補間解析を適用する新規解析文を作成する (解析済みの解析結果を上書きしないようにする) */
                            new_sent = &(work->sentence_phr[work->sentPhrNum]);
                            *new_sent = *work_sent_ptr;

                            /* 2文節目情報となる、関連候補情報を取得 */
                            rlt_init(&result_cand_2nd);
                            ret = njd_get_relational_word(iwnn, &result_cand_1st, &result_cand_2nd, &dic_freq);
                            if (ret < 0) {
                                work->sentPhrNum = 0;  /*NCH*/
                                return ret; /* NCH */
                            }
                            /*
                             * 1文節目情報を生成
                             */
                            /* 追加文を作成するため、1文節目情報を取得 */
                            if ((phr = wsent_popPhrase(iwnn, work, new_sent, &info)) == NULL) {
                                continue; /* NCH */
                            }

                            /* 付属語前品詞設定 */
                            NJ_SET_FPOS_TO_FZK(&phr->word, NJ_GET_FPOS_FROM_STEM(&result_fzk.word));
                            /* 付属語後品詞設定 */
                            NJ_SET_BPOS_TO_FZK(&phr->word, NJ_GET_BPOS_FROM_STEM(&result_fzk.word));
                            /* 付属語頻度値設定 */
                            NJ_SET_FREQ_TO_FZK(&phr->word, (NJ_GET_FREQ_FROM_STEM(&result_fzk.word)));
                            /* 付属語読み文字配列長設定 */
                            NJ_SET_YLEN_TO_FZK(&phr->word, fzk_len);

                            /* 確認済みである付属語文字列長結果を利用して、表記長データを判定 */
                            if (comp_fzk_len != 0) {
                                /* 読み = 表記でない */
                                if (phr->word.fzk.loc.conv_len != 0) {
                                    /* 正引き完全一致検索時の圧縮辞書取得であるため、「読み != 表記」時の「読み文字列変換文字数」が"0"はNCH */
                                    continue; /* NCH */
                                }
                                NJ_SET_KLEN_TO_FZK(&phr->word, comp_fzk_len);
                            } else {
                                /* 読み = 表記であるので、そのまま反映 */
                                NJ_SET_KLEN_TO_FZK(&phr->word, fzk_len);
                            }
                            phr->word.fzk.loc.handle   = result_fzk.word.stem.loc.handle;
                            phr->word.fzk.loc.current  = result_fzk.word.stem.loc.current;
                            phr->word.fzk.loc.top      = result_fzk.word.stem.loc.top;
                            phr->word.fzk.loc.conv_pos = slen - new_sent->yomiLen;
                            phr->word.fzk.loc.conv_len = fzk_len;

                            /* 1文節目 自立語文字列長 + 付属語文字列長を取得 */
                            tmpReprLen = RLT_GETREPRLEN(phr);
                            tmpYomiLen = RLT_GETYOMILEN(phr);
                            if (REPR_LEN_EXCEED(iwnn->njc_mode, work, conv_result->yomiLen, tmpReprLen, tmpYomiLen)) {
                                /* 最大出力表記文字列長を超えた */
                                /* 出力長上限到達フラグを立てる */
                                CNV_SET_OVERRUN(work, 1);
                                break;
                            }

                            /* 文節情報が解析文に追加できない場合はスキップ */
                            if (wsent_pushPhrase(iwnn, work, new_sent, phr, info) == 0) {
                                continue; /*NCH*/
                            }

                            /*
                             * 2文節目情報を生成
                             */
                            /* 2文節目 自立語情報文字列長を取得 */
                            hyouki_len = NJ_GET_KLEN_FROM_STEM(&result_cand_2nd.word);
                            yomi_len = NJ_GET_YLEN_FROM_STEM_EXT(&result_cand_2nd.word);
                            /* 1文節目 自立語文字列長 + 付属語文字列長を取得 */
                            tmpReprLen = RLT_GETREPRLEN(phr);
                            tmpYomiLen = RLT_GETYOMILEN(phr);
                            /* 2文節目連結時の表記文字列長を確認 */
                            if (REPR_LEN_EXCEED(iwnn->njc_mode, work, conv_result->yomiLen,
                                               (tmpReprLen + hyouki_len), (tmpYomiLen + yomi_len))) {
                                /* 2文節目の表記文字列最大長を超えるため終了させ、次の変換補正データを確認する */
                                continue;
                            }

                            /* 結合文節数、文節オフセットを設定 */
                            result_cand_2nd.word.stem.loc.current_info = 0x11;
                            /* njd_get_relational_word()では保持しない読み情報を設定する */
                            result_cand_2nd.word.yomi = search_2nd_ptr;

                            result_cand_2nd.word.stem.hindo += (dic_freq.high - dic_freq.base) * 0.5;
                            result_cand_2nd.word.stem.hindo = NORMALIZE_HINDO(result_cand_2nd.word.stem.hindo, dic_freq.high, dic_freq.base);
                            result_cand_2nd.word.stem.hindo = NORMALIZE_HINDO(result_cand_2nd.word.stem.hindo, NJ_STATE_MAX_FREQ, NJ_STATE_MIN_FREQ);

                            /* 検索開始元の単語情報を退避(つながりデータ番号) */
                            nj_memcpy((NJ_UINT8*)relation_tmp, (NJ_UINT8*)(result_cand_2nd.word.stem.loc.relation), sizeof(relation_tmp));

                            /* 追加する文節情報を更新(つながりデータ番号, 結合文節数)するが、つながりデータがない1文節として扱うために先頭を意図的に"0"更新する */
                            result_cand_2nd.word.stem.loc.relation[0] = 0;

                            /* 2文節目情報を反映する */
                            if (wsent_pushPhrase(iwnn, work, new_sent, &result_cand_2nd, NULL) == 0) {
                                continue; /*NCH*/
                            }

                            /* 検索開始元の単語情報に戻す(つながりデータ番号, 結合文節数) */
                            nj_memcpy((NJ_UINT8*)result_cand_2nd.word.stem.loc.relation, (NJ_UINT8*)(relation_tmp), sizeof(relation_tmp));

                            /* 文配列への組み込み */
                            if (conv_replaceSentence(iwnn, work->sentence_phr, &(work->sentPhrNum)) > 0) {
                                sent_cnt++;
                                if (sent_cnt >= work->sentPhrNum) {
                                    break;    /* NCH */
                                }
                                /* 接続元の位置調整 */
                                work_sent_ptr = &(work->sentence_phr[sent_cnt]);
                            }

                            /* 3文節以上の変換補正データは、繰り返しの実施が不要 */
                            if (cont_num > 2) {
                                break;
                            }

                            if (result_cand_2nd.word.stem.loc.relation[0] != 0) {
                                /* 繋がり元として指定している検索条件データに反映させ、すでに検索済みのデータを次回以降のループに参照させない */
                                nj_memcpy((NJ_UINT8*)(result_cand_1st.word.stem.loc.relation), (NJ_UINT8*)(result_cand_2nd.word.stem.loc.relation), sizeof(result_cand_2nd.word.stem.loc.relation));
                            } else {
                                /* すべてを取得したと判断して、強制的にループを終了させる */
                                break;
                            }
                        }
                    }
                }
            }
        }
        /* N番目の値を更新する */
        nth_str_len++;
    }


    /* 変換補正データを保持していない解析文の情報を削除する */
    work->sentPhrNum = (NJ_INT16)conv_removePhrSent(work->sentence_phr, work->sentPhrNum);


    /* 新規作成した解析文であるため、解析対象フラグを(0：解析対象)する */
    work_sent_ptr = work->sentence_phr;
    for (sent_cnt = 0 ; sent_cnt < work->sentPhrNum; sent_cnt++, work_sent_ptr++ ) {
        work_sent_ptr->invalid = 0;
    }


    return work->sentPhrNum;
}

/**
 * 連文節変換処理
 *
 * @param[in,out] iwnn   解析情報クラス
 * @param[in]     work     連文節変換処理ワーク
 * @param[out]    result   連文節変換処理結果保持領域
 *
 * @retval >0 resultsへ格納した処理結果数(=文節数)
 *        (work->cond.nogiji(1)以外、０は返らない)
 * @retval <0 異常終了
 */
static NJ_INT16 conv_multiConv(NJ_CLASS *iwnn, NJC_CONV *work,
                               NJC_SENTENCE *result) {

    NJC_WORK_SENTENCE *sent, *ss;
    NJ_RESULT *phr;
    NJC_PHRASE_INFO info;
    NJ_INT16 add;                       /* 解析時の追加文数   */
    NJ_INT16 ret;                       /* 戻り値             */
    NJ_INT16 i, j;
    NJ_UINT16 len;                      /* 読み文字列長       */
    NJ_UINT16 limit;
    NJ_UINT16 tmpReprLen;
    NJ_UINT8 giji_last;                 /* 擬似候補作成フラグ */
    NJ_UINT8 decidePhraseNumber;        /* 決定文節番号       */
    NJ_UINT8 first;
    NJ_UINT8 flag_enable_short_top_sentence;
    /* 最大評価文が１文節でも存在を許容するためのフラグ */
    NJ_UINT8  force = 0;                 /* 強制解析続行フラグ */
    NJ_UINT8 cont_num;
    NJ_UINT8 tmp_phr_num;
    NJ_CTRLCONV_WORK *ctrlconv_work;     /* 不自然な変換抑制バッファリング領域 */


    /* 連文節解析用環境 初期化 */
    if ((ret = conv_env_set(iwnn, work)) < 0) {
        return ret;
    }

    /* 最大評価文が１文節であることを許容するのは、ループの初回実行時のみ */
    flag_enable_short_top_sentence = 1;

    sent = work->sentence;

    work->pyomi = result->yomi;
    work->restYomiLen = nj_strlen(result->yomi);

    /*
     * 変換補正補間解析は、下記の状態のみ解析を実施する
     *    候補取得オプション：交ぜ書き対応(NJ_INFO_OP_MODE_MIX)以外
     *    候補取得オプション：設定なし (NJ_INFO_OP_SEARCH_SET_NONE)
     *    変換モード        ：分かち書き中 (NJC_MODE_MORPHO)以外
     */
    if ((NJ_GET_INFO_OP_MODE(iwnn->info_option_id) != NJ_INFO_OP_MODE_MIX) &&
        (NJ_GET_INFO_OP_SEARCH_SET(iwnn->info_option_id) == NJ_INFO_OP_SEARCH_SET_NONE) &&
        (iwnn->njc_mode != NJC_MODE_MORPHO)) {
       ret = conv_phrProcess(iwnn, work, result);
       if (ret < 0) {
           /* 変換補正補間解析処理 異常 */
           return ret;
       }
    }


    /* 出力長上限到達フラグを寝かせておく（conv_*Process の中で立てられる）*/
    CNV_SET_OVERRUN(work, 0);

    while (result->phrNum < work->cond.level) {
        /*
         * giji_last : 以下のループ内で擬似候補を追加した後で、
         * ループを脱出する場合にONする
         */
        giji_last = 0;

        add = -1; /* 初回のみ */
        first = 0;
        limit = 0;

        /* 最大評価文がmax_work_phrase分の文節で構成されるまで解析する */
        while (((work->cond.top_conv == 0) && (sent->wphrNum < iwnn->option_data.max_work_phrase)) ||
               ((work->cond.top_conv != 0) && (sent->rphrNum < work->cond.level))) {

            if (limit++ > (work->restYomiLen * iwnn->option_data.max_renbun_cand)) {
                giji_last = 2;
                break;
            }

            if ((force == 0) && (work->restYomiLen == (sent->yomiLen - result->yomiLen))) {
                /* 最大評価文において、解析が完了している場合は */
                /* 解析を終了する                               */
                break;
            }
            force = 0; /* 強制解析続行フラグをリセット */


            /*
             * 確定文節が既に最大表示出力長になっている場合
             * 解析不能と判断し、解析を中断する。
             */
            if (result->reprLen > work->maxRltLen) {
                giji_last = 2; /*NCH_FB*/
                break; /*NCH_FB*/
            }

            /*
             * 擬似候補入り文節を作成し、その後の自立語解析で
             * 新しい文が追加されない場合、付属語解析はスキップ
             */
            if (add != 0) {
                /* 自立語解析を行う */
                add = conv_stemProcess(iwnn, work, result);
                if (add < 0) {
                    /* 自立語解析処理異常 */
                    return add;
                }

                if ((add == 1) && (work->sentNum == 1) && (work->sentence[0].reprLen == 0) &&
                    (work->sentence[0].yomiLen == 0) ) {
                    limit--;
                }

                /* 出力長が上限に達したものがあれば、解析を終了 */
                if (CNV_GET_OVERRUN(work) && (iwnn->njc_mode == NJC_MODE_MORPHO)) {
                    break;
                }
            }

           if ((iwnn->njc_mode != NJC_MODE_MORPHO) && (result->phrNum == 0) && (sent->wphrNum >= 2) && (add > 0)) {
               add += conv_appendPhrSent(iwnn, work);
           }


            /*
             * 追加された自立語がない場合、もしくは最大評価文に自立語が生成されなかった場合は
             * 擬似候補生成ロジックを実行し、擬似候補をくっつける
             */
            if ((add == 0) ||
                ((!flag_enable_short_top_sentence) &&
                 ((work->sentence[0].rphrNum + work->sentence[0].vphrNum) <= 1)) ||
                 (work->sentence[0].invalid != 0)) {

                if (work->cond.nogiji == 1) {
                    /* 擬似候補作成禁止モード */
                    if (work->restYomiLen == (sent->yomiLen - result->yomiLen)) { /*NCH_FB*/
                        /* ただし、既に解析が完了している場合は */
                        /* 確定する                             */
                        break;/*NCH_FB*/
                    }
                    return 0;/*NCH_FB*/
                }

                /* 未解析の読みに対して、擬似候補を作成 */
                if ((ret = conv_gijiProcess(iwnn, work, result, first)) < 0) {
                    /* 擬似候補作成異常 */
                    return ret;  /*NCH*/
                }
                /* 出力長が上限に達したものがあれば、解析を終了 */
                if (CNV_GET_OVERRUN(work) && (iwnn->njc_mode == NJC_MODE_MORPHO)) {
                    break;
                }

                first = 1;

                if (ret == 0) {
                    /*
                     * 擬似候補追加不可の状態は、これ以上解析不可である
                     * 状態を指すので、解析を中断する。
                     */
                    giji_last = 2; /*NCH*/
                    break; /*NCH*/
                }

                /* 付属語解析を行う */
                if ((ret = conv_fzkProcess(iwnn, work, result)) < 0) {
                    /* 付属語解析処理異常 */
                    return ret; /*NCH*/
                }
                /* 出力長が上限に達したものがあれば、解析を終了 */
                if (CNV_GET_OVERRUN(work) && (iwnn->njc_mode == NJC_MODE_MORPHO)) {
                    break;
                }

                /*
                 * 最大評価文が２文節以上解析していた場合、
                 * 一旦解析を中断し、先頭文節を確定する
                 */
                if ((work->restYomiLen == (sent->yomiLen - result->yomiLen)) &&
                    ((sent->rphrNum - result->phrNum) > 1)) {
                    giji_last = 1; /* 擬似候補を追加した直後 */
                    break;
                }

                /* 擬似候補(+付属語)文節の後から，自立語解析を行う */
                add = conv_stemProcess(iwnn, work, result);
                if (add < 0) {
                    /* 自立語解析処理異常 */
                    return add; /*NCH*/
                }
                /* 出力長が上限に達したものがあれば、解析を終了 */
                if (CNV_GET_OVERRUN(work) && (iwnn->njc_mode == NJC_MODE_MORPHO)) {
                    break;
                }
            }

            /*
             * 擬似候補入り文節を作成し、その後の自立語解析で
             * 新しい文が追加されない場合、付属語解析はスキップ
             */
            if (add != 0) {
                /* 付属語解析を行う */
                if ((ret = conv_fzkProcess(iwnn, work, result)) < 0) {
                    /* 付属語解析処理異常 */
                    return ret;
                }
                add += ret;
                /* 出力長が上限に達したものがあれば、解析を終了 */
                if (CNV_GET_OVERRUN(work) && (iwnn->njc_mode == NJC_MODE_MORPHO)) {
                    break;
                }
            }

            /* 最大評価文が１文節であることを許容するのは、ループの初回実行時のみ */
            flag_enable_short_top_sentence = 0;
        }

        /* njc_top_convからのコール時、解析を中断する */
        if (work->cond.top_conv == 1) {
            return 0;
        }

        /* 出力長が上限に達したものがあれば、解析を終了 */
        if (CNV_GET_OVERRUN(work) && (iwnn->njc_mode == NJC_MODE_MORPHO)) {
            if ((sent->wphrNum < iwnn->option_data.max_work_phrase) &&
                (NJ_GET_FPOS_FROM_STEM(&(sent->phrases[sent->wphrNum - 1].word)) == work->hinsi.f_giji) &&
                (NJ_GET_BPOS_FROM_STEM(&(sent->phrases[sent->wphrNum - 1].word)) == work->hinsi.r_giji) &&
                (RLT_GETYOMILEN(&(sent->phrases[sent->wphrNum - 1])) >= (MM_MAX_MORPHO_LEN / 2))) {
                (void)sent_copyPhrase(iwnn, work, result, sent, sent->wphrNum);
                break;
            }

            tmpReprLen = RLT_GETYOMILEN(&(sent->phrases[0]));
            if ((sent->wphrNum > 1) &&
                ((result->reprLen + tmpReprLen) <= work->maxRltLen)) {
                (void)sent_copyPhrase(iwnn, work, result, sent, (sent->wphrNum - 1));
                break;
            }

            if ((result->phrNum == 0) && (sent->rphrNum == 1) && RLT_HASFZK(&sent->phrases[0])) {
                for (i = 0; i < work->sentNum; i++) {
                    if (CONNECT_R(work->sentence[i].connect, work->hinsi.f_v2)) {
                        (void)sent_copyPhrase(iwnn, work, result, &work->sentence[i], 1);
                        break;
                    }
                }
                if (i >= work->sentNum) {
                    /*
                     * 終止形で完了する解析文がない場合、最高評価文(sent)の自立語部分が
                     * 終止形であることを条件として、自立語のみを確定する。
                     */
                    if (NJ_GET_KLEN_FROM_STEM(&sent->phrases[0].word)) { /*NCH_FB*/
                        if (connect(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], &work->hinsi, /*NCH_FB*/
                                    NJ_GET_BPOS_FROM_STEM(&sent->phrases[0].word), work->hinsi.f_v2)) { /*NCH_FB*/
                            /* 付属語情報クリア */
                            sent->phrases[0].word.fzk.info1 = 0; /*NCH_FB*/
                            sent->phrases[0].word.fzk.info2 = 0; /*NCH_FB*/
                            sent->phrases[0].word.fzk.hindo = 0; /*NCH_FB*/
                            sent->phrases[0].word.fzk.loc.handle = NULL; /*NCH_FB*/
                            sent->phrases[0].word.fzk.loc.current = 0;   /*NCH_FB*/
                            sent->phrases[0].word.fzk.loc.top = 0;       /*NCH_FB*/
                            sent->phrases[0].word.fzk.loc.conv_pos = 0;  /*NCH_FB*/
                            sent->phrases[0].word.fzk.loc.conv_len = 0;  /*NCH_FB*/
                            (void)sent_copyPhrase(iwnn, work, result, sent, 1); /*NCH_FB*/
                            break; /*NCH_FB*/
                        }
                    }

                    /*
                     * その他は、形態素解析不能である為、全てを擬似候補として
                     * 確定する。(現文法上存在しないと予想される。)
                     */
                    NJ_SET_YLEN_TO_STEM(&sent->phrases[0].word, /*NCH_FB*/
                                        NJ_GET_YLEN_FROM_STEM_EXT(&sent->phrases[0].word) +
                                        NJ_GET_YLEN_FROM_FZK(&sent->phrases[0].word));
                    NJ_SET_KLEN_TO_STEM(&sent->phrases[0].word, /*NCH_FB*/
                                        NJ_GET_KLEN_FROM_STEM(&sent->phrases[0].word) +
                                        NJ_GET_KLEN_FROM_FZK(&sent->phrases[0].word));
                    /* 付属語情報クリア */
                    sent->phrases[0].word.fzk.info1 = 0; /*NCH_FB*/
                    sent->phrases[0].word.fzk.info2 = 0; /*NCH_FB*/
                    sent->phrases[0].word.fzk.hindo = 0; /*NCH_FB*/
                    sent->phrases[0].word.fzk.loc.handle = NULL; /*NCH_FB*/
                    sent->phrases[0].word.fzk.loc.current = 0;   /*NCH_FB*/
                    sent->phrases[0].word.fzk.loc.top = 0;       /*NCH_FB*/
                    sent->phrases[0].word.fzk.loc.conv_pos = 0;  /*NCH_FB*/
                    sent->phrases[0].word.fzk.loc.conv_len = 0;  /*NCH_FB*/
                    /* 擬似品詞設定 */
                    NJ_SET_FPOS_TO_STEM(&sent->phrases[0].word, work->hinsi.f_giji); /*NCH_FB*/
                    NJ_SET_BPOS_TO_STEM(&sent->phrases[0].word, work->hinsi.r_giji); /*NCH_FB*/
                    (void)sent_copyPhrase(iwnn, work, result, sent, 1); /*NCH_FB*/
                    break; /*NCH_FB*/
                }
            }
            break;
        }


        /* 解析不可状態発生 */
        if (giji_last == 2) {
            if (iwnn->njc_mode != NJC_MODE_MORPHO) {
                /*
                 * 最大候補出力長(work->maxRltLen)を超過した場合は、
                 * 全読みを擬似候補として文節を最適解とする
                 */
                result->phrNum = 1;
                phr = result->phrases;
                rlt_setHiraGiji(phr, nj_strlen(result->yomi), work->hinsi.f_giji, work->hinsi.r_giji);
                phr->word.yomi = result->yomi;
                result->reprLen = nj_strlen(result->yomi);
                result->yomiLen = result->reprLen;
            } else {
                if (result->phrNum == 0) {
                    (void)sent_copyPhrase(iwnn, work, result, sent, 1);
                }
            }
            break;
        }

        if ((!giji_last) && (work->restYomiLen <= (sent->yomiLen - result->yomiLen))) {
            /*
             * 終止形でない場合は、次に評価の高い候補を確定する
             * ただし、他に候補が無い場合は、最終文節を擬似候補と
             * して確定する。
             */
            j = 0; /* 最適解検出フラグとして使用(0:未検出,1:検出) */
            for (i = 0; (i < work->sentNum) && (j == 0); i++) {
                /* 全ての読みが解析されていて、かつ終止形の解析文を探す */
                if (work->restYomiLen == (work->sentence[i].yomiLen - result->yomiLen)) {
                    /* ここでは、文末である文節に対しての終端接続チェックを行う。*/
                    if (CONNECT_R_SENTENCE_END(iwnn->njc_mode, work->sentence[i].connect, work->hinsi)) {
                        if (sent_copyPhrase(iwnn, work, result, &work->sentence[i], (NJ_INT16)(work->sentence[i].rphrNum - result->phrNum)) >=
                            (work->sentence[i].rphrNum - result->phrNum)) {
                            j = 1;
                            break;      /* 最適解確定 */
                        }
                    }
                } else {
                    break;
                }
            }
            if (j) {
                if (i > 0) {
                    for (j = 0; (j < (work->sentNum - i)) && (j < (NJC_MAX_WORK_CANDIDATE - i)); j++) {
                        work->sentence[j] = work->sentence[i + j];
                    }
                    work->sentNum = (j + 1);
                }
                break;  /* 最適解確定 */
            }

            /*
             * 最適解がまだ決まらない場合
             *  + 全入力読みが解析されているが、全て非終止形の場合
             */
            if (work->restYomiLen == (sent->yomiLen - result->yomiLen)) {
                if (sent->wphrNum < iwnn->option_data.max_work_phrase) {
                    force = 1;
                    continue;
                }
            }
        }

        ss = work->sentence;
        for (i = 0; i < work->sentNum; i++, ss++) {
            if (((CONNECT_R_PHRASE_END(iwnn->njc_mode, ss->connect, work->hinsi) ||
                 (ss->wphrNum > 2)) &&
                 (WSENT_GETLASTYOMILEN(ss) != 0)) ||
                ((WSENT_GETLASTFLAG(ss) & NJC_WS_FLAG_ASSUME_TWO_PHRASES) != 0) ) {
                if ((ss->yomiLen < work->restYomiLen) &&
                    REPR_LEN_EXCEED(iwnn->njc_mode, work, result->yomiLen, ss->reprLen, ss->yomiLen)) {
                    ss->invalid = 1; /*NCH_FB*/
                    continue; /*NCH_FB*/
                }
                break;
            }
        }

        if (i == work->sentNum) {
            ss = sent;
        }


        /* コピーする文節番号を保存 */
        decidePhraseNumber = (result->phrNum - (ss->rphrNum - ss->wphrNum));

        if (NJC_MAX_WORK_PHRASE <= decidePhraseNumber) {
            /* 例外時のエラーチェック追加 */
            return NJ_SET_ERR_VAL(NJ_FUNC_CONV_MULTICONV, NJ_ERR_INVALID_RESULT); /*NCH*/
        }

        /* 未解析読み文字列情報更新 */
        work->restYomiLen -= RLT_GETYOMILEN(&(ss->phrases[decidePhraseNumber]));

        /* コピー前の結果文節数を保存 */
        tmp_phr_num = (NJ_UINT8)result->phrNum;

        /* 1文節のみコピー */
        ret = sent_copyPhrase(iwnn, work, result, ss, 1);
        if (ret < 1) {
            return NJ_SET_ERR_VAL(NJ_FUNC_CONV_MULTICONV, NJ_ERR_INVALID_RESULT); /*NCH_FB*/
        }

        /* 結果にコピーした文節の読み長を取得 */
        len = RLT_GETYOMILEN(&(ss->phrases[decidePhraseNumber]));

        /* 先頭文節の文節付加情報を取得（最大評価文自体も以下のループ内で reduce するので、先に情報をコピー） */
        info = ss->info[0];

        for (i = 0; (i < work->sentNum) && (i <= NJC_MAX_WORK_CANDIDATE); i++) {
            ss = &(work->sentence[i]);
            if ((len != RLT_GETYOMILEN(&(ss->phrases[decidePhraseNumber]))) ||
                (work->sentence[i].invalid == 1) ||
                (ss->info[0].flag != info.flag) ) {
                for (j = (i + 1); j < work->sentNum; j++) {
                    if (j != (i + 1)) {
                        ss++;
                    }
                    *ss = *(ss + 1);
                }
                work->sentNum--;
                i--;
                continue;
            }

            /* 2文節以上コピーした場合、rphrNumの値を補正する */
            if (ret > 1) {
                if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                    /* 形態素解析時に文節が分割された場合 */
                    cont_num = (NJ_UINT8)ret;
                } else {
                    /* 変換補正を含む場合 */
                    cont_num = (NJ_UINT8)(ss->phrases[0].word.stem.loc.current_info >> 4) & 0x0F;
                }
                if (cont_num > 1) {
                    ss->rphrNum += (cont_num - 1);
                }
            }

            /* 前文節に連結した場合、rphrNumの値を補正する */
            if (tmp_phr_num == result->phrNum) {
                ss->rphrNum--;
            }

            /*
             * 残す解析文の先頭文節を破棄し、２文節目の文節を
             * 先頭文節に移動する
             */
            wsent_reducePhrases(iwnn, ss);
        }

    }

    /*不自然な変換抑制擬似辞書バッファリング*/
    if ((iwnn->environment.option.mode & NJ_CONTROL_CONV_ON) &&
        (iwnn->option_data.ctrlconv_work != NULL)) {
        ctrlconv_work = (NJ_CTRLCONV_WORK *)iwnn->option_data.ctrlconv_work;
        if (result->phrNum <= NJ_CTRLCONV_MAX_PHR_NUM) {
            ctrlconv_work->phrNum = result->phrNum;
            for (i = 0; i < result->phrNum; i++) {
                ctrlconv_work->result_phrases[i] = result->phrases[i];
            }
            for (i = result->phrNum; i < NJ_CTRLCONV_MAX_PHR_NUM; i++) {
                njd_init_word(&(ctrlconv_work->result_phrases[i].word));
            }
        } else {
            /*
             * 連文節変換結果の文節数が不自然な変換抑制擬似候補最大文節数を超える場合、
             * 擬似候補を生成しないため、ワークエリアを初期化
             */
            ctrlconv_work->phrNum = 0;
            ctrlconv_work->not_strange_phr = 0;
            for (i = 0; i < NJ_CTRLCONV_MAX_PHR_NUM; i++) {
                njd_init_word(&(ctrlconv_work->result_phrases[i].word));
            }
        }
    }

    return result->phrNum;
}


/**
 * NJC_WORK_SENTENCEクラスから先頭 num 個の文節を取り出してコピー(NJC_SENTENCE の末尾に追加)する
 *
 * @param[in]  iwnn   解析情報クラス
 * @param[in]  xx     連文節変換処理ワーク
 * @param[out] x      連文節変換結果格納領域
 * @param[in]  sent   作業用文情報保持領域
 * @param[in]  num    コピー文節数
 *
 * @return コピーした文節数
 */
static NJ_UINT16 sent_copyPhrase(NJ_CLASS *iwnn, NJC_CONV *xx, NJC_SENTENCE *x,
                                 NJC_WORK_SENTENCE *sent, NJ_INT16 num) {

    struct NJ_FZK fzk;
    NJ_SEARCH_LOCATION_SET loctset;
    NJ_DIC_FREQ dic_freq = {0, 0};
    NJ_RESULT *now, *next, *target_phr;
    NJ_RESULT now_buf;
    NJ_CHAR  *yomi, *div_yomi;
    NJ_CHAR  *conn_yomi;
    NJ_RESULT *rlt_f, *rlt_r;
    NJ_INT32 phrase_num;
    NJ_INT16 ret, i;
    NJ_UINT16 j;
    NJ_UINT16 len, yomi_len, total_len;
    NJ_UINT16 total_phrase;
    NJ_UINT16 conn_phrase;
    NJ_UINT8 cont_num;
    NJ_UINT8 char_type, lastchar_type, char_follow, char_change;
    NJ_UINT8  rlt_f_len, rlt_r_len;
    NJ_UINT8  is_tsunagari = 0;

    loctset.dic_freq_max = NJ_STATE_MAX_FREQ;
    loctset.dic_freq_min = NJ_STATE_MIN_FREQ;
    yomi_len     = x->yomiLen;  /* 読み文字列長 */
    total_len    = x->reprLen;  /* 候補文字列長 */
    total_phrase = x->phrNum;   /* 文節数       */
    conn_phrase  = 0;           /* ヒューリスティックで連結した文節数 */
    target_phr = NULL;

    for (i = 0; i < num; i++) {

        phrase_num = x->phrNum - (sent->rphrNum - sent->wphrNum) + i;
        if ((phrase_num < 0) || (NJC_MAX_WORK_PHRASE <= phrase_num)) {
            /* 例外時のエラーチェック追加 */
            return 0; /* NCH */
        }

        /* 候補文字列長のチェック */
        if (iwnn->njc_mode == NJC_MODE_MORPHO) {
            len = RLT_GETYOMILEN((&sent->phrases[phrase_num]));
            yomi_len += len;
        } else {
            len = RLT_GETREPRLEN((&sent->phrases[phrase_num]));
            yomi_len += RLT_GETYOMILEN((&sent->phrases[phrase_num]));
        }
        if ((len + total_len) > xx->maxRltLen) {
            /* 最大表記長を超える場合は追加しない */
            return 0; /*NCH_FB*/
        }
        total_len += len;

        /* 処理結果(NJ_RESULT) をチェックして cont_num を適切に設定する */
        now_buf = sent->phrases[phrase_num];
        now = &now_buf;

        /* 変換補正フラグを全解析結果に反映させるかどうか */
        is_tsunagari |= (now->word.stem.info4 & NJ_FLG_WORD_STEM_TSUNAGARI);

        if (now->word.stem.loc.handle != NULL) {
            if ((x->flag_latest & NJC_WS_FLAG_ASSUME_TWO_PHRASES) != 0) {
                x->flag_latest = NJC_WS_FLAG_DEFAULT;   /* NCH_FB */
                return 0; /*NCH_FB*/
            }
            cont_num = (NJ_UINT8)(now->word.stem.loc.current_info >> 4) & 0x0F;
            if (cont_num == 0) {
                cont_num = 1; /*NCH_FB*/
            }
        } else {
            if ((x->flag_latest & NJC_WS_FLAG_ASSUME_TWO_PHRASES) != 0) {
                if (total_phrase == 0) {
                    /* 例外時のエラーチェック追加 */
                    return 0; /* NCH */
                }
                conn_phrase++;
                total_phrase--;
                target_phr = &(x->phrases[total_phrase]);

                /*
                 * 直前の文節（target_phr）に対象文節（now）の付属語を結合する（conv_fzkProcess を参照のこと）。
                 */
                if (!RLT_HASFZK(target_phr)) {
                    NJ_SET_FPOS_TO_FZK(&target_phr->word, NJ_GET_FPOS_FROM_FZK(&now->word));
                }
                NJ_SET_BPOS_TO_FZK(&target_phr->word, NJ_GET_BPOS_FROM_FZK(&now->word));

                NJ_SET_YLEN_TO_FZK(&target_phr->word, NJ_GET_YLEN_FROM_FZK(&target_phr->word) + NJ_GET_YLEN_FROM_FZK(&now->word));
                NJ_SET_KLEN_TO_FZK(&target_phr->word, NJ_GET_YLEN_FROM_FZK(&target_phr->word));

                if (NJ_GET_FREQ_FROM_FZK(&target_phr->word) < NJ_GET_FREQ_FROM_FZK(&now->word)) {
                    NJ_SET_FREQ_TO_FZK(&target_phr->word, (NJ_GET_FREQ_FROM_FZK(&now->word)));
                }

                if (target_phr->word.stem.loc.handle != NULL) {
                    cont_num = (NJ_UINT8)(target_phr->word.stem.loc.current_info >> 4) & 0x0F;
                    if (cont_num == 0) {
                        cont_num = 1; /*NCH_FB*/
                    }
                } else {
                    /* 付属語のみの文節の場合、current_infoは不定値である */
                    cont_num = 1;
                }
                now = NULL;
            } else {
                /* 付属語のみの文節の場合、current_infoは不定値である */
                cont_num = 1;
            }
        }

        if ((total_phrase + cont_num) > x->phrMax) {
            /* 最大文節数を超える場合は追加しない */
            return 0; /*NCH_FB*/
        }

        if ((WSENT_GETFLAG(sent, phrase_num) & NJC_WS_FLAG_ASSUME_TWO_PHRASES) != 0) {
            cont_num = 0;
        }

        /* 文節情報とフラグをコピーする(仮) */
        if (now != NULL) {
            x->phrases[total_phrase] = *now;
        } else {
            if (target_phr != NULL) {
                now = target_phr;
                target_phr = NULL;
            }
        }
        x->flag_latest = WSENT_GETFLAG(sent, phrase_num);

        if (cont_num == 1) {

            /*
             * 形態素解析処理の場合、擬似候補を字種毎にバラバラにする
             */
            if ((iwnn->njc_mode == NJC_MODE_MORPHO) && (now->word.stem.loc.handle == NULL) &&
                (NJ_GET_YLEN_FROM_STEM_EXT(&(now->word)) > 0)) {
                /*
                 * 完全なる擬似候補のみ、擬似候補分割ヒューリスティックを適用。
                 * cont_num が 1 以外の場合、辞書候補のはずなので、適用しない。
                 */

                /*
                 * 付属語は分割対象とならないため、ループを手前で止めるようにする
                 */
                len -= NJ_GET_YLEN_FROM_FZK(&(now->word));

                /*
                 * 文節を最初の文字からざっとなめて
                 * 字種が変わるところで、後ろの x->phrases に入れていく
                 */
                yomi = now->word.yomi;
                div_yomi = yomi;

                lastchar_type = nje_get_top_char_type(yomi);
                char_follow = lastchar_type;
                len  -= NJ_CHAR_LEN(yomi);
                yomi += NJ_CHAR_LEN(yomi);
                total_phrase++;

                while (len > 0) {
                    char_change = 1;
                    char_type = nje_get_top_char_type(yomi);

                    /*
                     * 擬似候補の文字種変化点を補正する
                     */
                    if (char_type != lastchar_type) {
                        /*
                         * 解析文字列属性(char_follow)から
                         * 文字種の変化点かを判定
                         */
                        switch (char_follow) {
                        case NJ_CHAR_TYPE_ZEN_SUUJI:
                            if ((char_type == NJ_CHAR_TYPE_ZEN_SUUJI) ||
                                (char_type == NJ_CHAR_TYPE_ZEN_SUUJI_SIG)) {
                                /*
                                 * 全角数字の擬似候補判別中
                                 */
                                char_change = 0;
                            }
                            break;
                        case NJ_CHAR_TYPE_ZEN_SUUJI_SIG:
                            if ((char_type == NJ_CHAR_TYPE_ZEN_SUUJI) ||
                                (char_type == NJ_CHAR_TYPE_ZEN_SUUJI_SIG)) {
                                /*
                                 * 全角数字の擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_ZEN_SUUJI;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_HIRAGANA) {
                                /*
                                 * ひらがなの擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_HIRAGANA;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_KATAKANA) {
                                /*
                                 * 全角カナの擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_KATAKANA;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_KANA_SIG) {
                                /*
                                 * ひらがな、また全角カナの擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_KANA_SIG;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_ZEN_UNDEFINE) {
                                /*
                                 * 未定義全角文字の擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_ZEN_UNDEFINE;
                                char_change = 0;
                            }
                            break;
                        case NJ_CHAR_TYPE_HAN_SUUJI:
                            if ((char_type == NJ_CHAR_TYPE_HAN_SUUJI) ||
                                (char_type == NJ_CHAR_TYPE_HAN_SUUJI_SIG)) {
                                /*
                                 * 半角数字の擬似候補判別中
                                 */
                                char_change = 0;
                            }
                            break;
                        case NJ_CHAR_TYPE_HAN_SUUJI_SIG:
                            if ((char_type == NJ_CHAR_TYPE_HAN_SUUJI) ||
                                (char_type == NJ_CHAR_TYPE_HAN_SUUJI_SIG)) {
                                /*
                                 * 半角数字の擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_HAN_SUUJI;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_HANKATA) {
                                /*
                                 * 半角カナの擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_HANKATA;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_HKATA_SIG) {
                                /*
                                 * 半角カナの擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_HKATA_SIG;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_HAN_UNDEFINE) {
                                /*
                                 * 未定義半角文字の擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_HAN_UNDEFINE;
                                char_change = 0;
                            }
                            break;
                        case NJ_CHAR_TYPE_HIRAGANA:
                            if ((char_type == NJ_CHAR_TYPE_HIRAGANA) ||
                                (char_type == NJ_CHAR_TYPE_ZEN_SUUJI_SIG) ||
                                (char_type == NJ_CHAR_TYPE_KANA_SIG)) {
                                /*
                                 * ひらがなの擬似候補判別中
                                 */
                                char_change = 0;
                            }
                            break;
                        case NJ_CHAR_TYPE_KATAKANA:
                            if ((char_type == NJ_CHAR_TYPE_KATAKANA) ||
                                (char_type == NJ_CHAR_TYPE_ZEN_SUUJI_SIG) ||
                                (char_type == NJ_CHAR_TYPE_KANA_SIG)) {
                                /*
                                 * 全角カナの擬似候補判別中
                                 */
                                char_change = 0;
                            }
                            break;
                        case NJ_CHAR_TYPE_KANA_SIG:
                            if (char_type == NJ_CHAR_TYPE_HIRAGANA) {
                                /*
                                 * ひらがなの擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_HIRAGANA;
                                char_change = 0;

                            } else if (char_type == NJ_CHAR_TYPE_KATAKANA) {
                                /*
                                 * 全角カナの擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_KATAKANA;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_ZEN_UNDEFINE) {
                                /*
                                 * 未定義全角文字の擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_ZEN_UNDEFINE;
                                char_change = 0;
                            }
                            break;
                        case NJ_CHAR_TYPE_HANKATA:
                            if ((char_type == NJ_CHAR_TYPE_HANKATA) ||
                                (char_type == NJ_CHAR_TYPE_HAN_SUUJI_SIG) ||
                                (char_type == NJ_CHAR_TYPE_HKATA_SIG)) {
                                /*
                                 * 半角カナの擬似候補判別中
                                 */
                                char_change = 0;
                            }
                            break;
                        case NJ_CHAR_TYPE_HKATA_SIG:
                            if (char_type == NJ_CHAR_TYPE_HANKATA) {
                                /*
                                 * 半角カナの擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_HANKATA;
                                char_change = 0;
                            } else if (char_type == NJ_CHAR_TYPE_HAN_UNDEFINE) {
                                /*
                                 * 未定義半角文字の擬似候補判別中
                                 */
                                char_follow = NJ_CHAR_TYPE_HAN_UNDEFINE;
                                char_change = 0;
                            }
                            break;

                        default:
                            break;
                        }
                    } else {
                        /*
                         * 文字種の変化なし
                         */
                        char_change = 0;
                    }

                    /*
                     * 文字種の変化点を見つけたので、その手前までを１つの文節とする
                     */
                    if (char_change) {
                        if (char_follow == NJ_CHAR_TYPE_ZEN_SUUJI) {
                            if (lastchar_type != NJ_CHAR_TYPE_ZEN_SUUJI_SIG) {
                                NJ_SET_BPOS_TO_STEM(&(x->phrases[total_phrase - 1].word), xx->hinsi.r_ngiji);
                            }
                        } else if (char_follow == NJ_CHAR_TYPE_HAN_SUUJI) {
                            if (lastchar_type != NJ_CHAR_TYPE_HAN_SUUJI_SIG) {
                                NJ_SET_BPOS_TO_STEM(&(x->phrases[total_phrase - 1].word), xx->hinsi.r_ngiji);
                            }
                        }

                        NJ_SET_YLEN_TO_STEM(&(x->phrases[total_phrase - 1].word), yomi - div_yomi);
                        NJ_SET_YLEN_TO_FZK(&(x->phrases[total_phrase - 1].word), 0);

                        if (total_phrase < MM_MAX_MORPHO_LEN) {
                            x->phrases[total_phrase] = *now;
                            x->phrases[total_phrase].word.yomi = yomi;
                            NJ_SET_YLEN_TO_STEM(&(x->phrases[total_phrase].word), len);
                            total_phrase++;
                        } else {
                            /*
                             * 仕様上、ここにはこない
                             */
                            return 0; /* 全くコピーできなかったこととする */ /*NCH*/
                        }

                        div_yomi = yomi;
                        char_follow = char_type; /* 解析文字列属性を更新 */
                    }
                    lastchar_type = char_type;

                    len  -= NJ_CHAR_LEN(yomi);
                    yomi += NJ_CHAR_LEN(yomi);
                }
                if (char_follow == NJ_CHAR_TYPE_ZEN_SUUJI) {
                    if (lastchar_type != NJ_CHAR_TYPE_ZEN_SUUJI_SIG) {
                        NJ_SET_BPOS_TO_STEM(&(x->phrases[total_phrase - 1].word), xx->hinsi.r_ngiji);
                    }
                } else if (char_follow == NJ_CHAR_TYPE_HAN_SUUJI) {
                    if (lastchar_type != NJ_CHAR_TYPE_HAN_SUUJI_SIG) {
                        NJ_SET_BPOS_TO_STEM(&(x->phrases[total_phrase - 1].word), xx->hinsi.r_ngiji);
                    }
                }

            } else {
                if ((x->phrases[total_phrase].word.stem.loc.handle == NULL) &&
                    (NJ_GET_YLEN_FROM_STEM_EXT(&(x->phrases[total_phrase].word)) > 0)) {
                    j = nje_check_string(x->phrases[total_phrase].word.yomi,
                                         (NJ_UINT16)NJ_GET_YLEN_FROM_STEM_EXT(&(x->phrases[total_phrase].word)));
                    if ((j == NJ_TYPE_HAN_SUUJI) || (j == NJ_TYPE_ZEN_SUUJI)) {
                        NJ_SET_BPOS_TO_STEM(&(x->phrases[total_phrase].word), xx->hinsi.r_ngiji);
                    }
                }


                total_phrase++;
            }

            if ((iwnn->njc_mode == NJC_MODE_MORPHO) && (total_phrase > 1)) {
                rlt_f = &(x->phrases[total_phrase - 2]);
                rlt_r = &(x->phrases[total_phrase - 1]);
                rlt_f_len = NJ_GET_YLEN_FROM_STEM_EXT(&(rlt_f->word));
                rlt_r_len = NJ_GET_YLEN_FROM_STEM_EXT(&(rlt_r->word));

                if ((rlt_r_len < (NJ_KATA_CONNECT_LEN * (2 / sizeof(NJ_CHAR)))) &&
                    (NJ_GET_YLEN_FROM_FZK(&(rlt_f->word)) == 0) &&
                    (nje_check_string(rlt_r->word.yomi, rlt_r_len) == NJ_TYPE_KATAKANA) &&
                    (nje_check_string(rlt_f->word.yomi, rlt_f_len) == NJ_TYPE_KATAKANA) ) {
                    /*
                     * １つ前にあるカタカナ語文節（擬似／辞書語問わず）に連結する
                     * 連結されたカタカナ語は、強制的に擬似候補となる
                     */
                    conn_yomi = rlt_f->word.yomi;
                    rlt_setHiraGiji(rlt_f, (NJ_UINT16)(rlt_f_len + rlt_r_len), xx->hinsi.f_giji, xx->hinsi.r_giji);
                    rlt_f->word.yomi = conn_yomi;

                    /* 連結する語の付属語を、連結される語の付属語にくっつける */
                    rlt_f->word.fzk.hindo = rlt_r->word.fzk.hindo;
                    rlt_f->word.fzk.info1 = rlt_r->word.fzk.info1;
                    rlt_f->word.fzk.info2 = rlt_r->word.fzk.info2;
                    rlt_f->word.fzk.loc.handle = rlt_r->word.fzk.loc.handle;
                    rlt_f->word.fzk.loc.current = rlt_r->word.fzk.loc.current;
                    rlt_f->word.fzk.loc.top = rlt_r->word.fzk.loc.top;
                    rlt_f->word.fzk.loc.conv_pos = rlt_r->word.fzk.loc.conv_pos;
                    rlt_f->word.fzk.loc.conv_len = rlt_r->word.fzk.loc.conv_len;

                    total_phrase--;
                    conn_phrase++;
                }
            }
        } else if (cont_num > 1) {
            /*
             * 合成されている文節から付属語を取り出す
             */
            fzk = now->word.fzk;

            /*
             * 合成されている文節は、合成された読み長、頻度などが入って
             * いる。このため、元のデータを取り戻す必要がある
             */
            loctset.cache_freq = now->word.stem.hindo;
            loctset.loct = now->word.stem.loc;
            loctset.dic_freq.high = 0;
            loctset.dic_freq.base = 0;

            for (j = 0; j < NJ_MAX_DIC; j++) {
                if (xx->cond.ds->dic[j].handle == now->word.stem.loc.handle) {
                    loctset.dic_freq = xx->cond.ds->dic[j].dic_freq[NJ_MODE_TYPE_HENKAN];
                    dic_freq = xx->cond.ds->dic[j].dic_freq[NJ_MODE_TYPE_HENKAN];
                    break;
                }
            }

            ret = njd_get_word_data(iwnn, xx->cond.ds, &loctset, j, &now->word);

            if (ret < 0) {
                return 0; /*NCH*/
            }

            now->word.stem.loc = loctset.loct;

            if (iwnn->njc_mode != NJC_MODE_MORPHO) { /* 形態素解析以外 */
                if ((now->word.stem.loc.handle != NULL) &&
                    ((NJ_GET_DIC_TYPE_EX(now->word.stem.loc.type,
                                         now->word.stem.loc.handle) == NJ_DIC_TYPE_LEARN) ||
                     (NJ_GET_DIC_TYPE_EX(now->word.stem.loc.type,
                                         now->word.stem.loc.handle) == NJ_DIC_TYPE_LEARN_UNIQ))) {
                    if ((NJ_UINT16)now->word.stem.hindo >
                        (((dic_freq.high - dic_freq.base) * 8) / 10 + dic_freq.base)) {
                        *now = x->phrases[total_phrase];
                        total_phrase++;
                        continue;
                    }
                }
            }

            /* 付属語情報クリア */
            now->word.fzk.info1 = 0;
            now->word.fzk.info2 = 0;
            now->word.fzk.hindo = 0;
            now->word.fzk.loc.handle = NULL;
            now->word.fzk.loc.current = 0;
            now->word.fzk.loc.top = 0;
            now->word.fzk.loc.conv_pos = 0;
            now->word.fzk.loc.conv_len = 0;

            /* 合成されている文節の先頭をコピー */
            x->phrases[total_phrase] = *now;
            cont_num--;

            /* current_infoをクリアするため、nowを再設定 */
            now = &(x->phrases[total_phrase++]);

            /* 複数文節の合成結果であった */
            while (cont_num-- > 0) {
                next = &(x->phrases[total_phrase++]);
                ret = njd_get_relational_word(iwnn, now, next, &dic_freq);
                if (ret < 0) {
                    return 0; /* 全くコピーできなかったこととする */ /*NCH*/
                }

                /* よみを設定する */
                next->word.yomi = now->word.yomi
                    + NJ_GET_YLEN_FROM_STEM_EXT(&now->word);

                /* 付属語の読み文字列変換開始位置を更新 */
                if (fzk.loc.conv_pos != 0) {
                    fzk.loc.conv_pos -= NJ_GET_YLEN_FROM_STEM_EXT(&now->word);
                }

                /* 複数文節の情報を削除 */
                now->word.stem.loc.current_info &= 0x0f;

                /* 次文節の付属語情報クリア(rlt_initの代用) */
                next->word.fzk.info1 = 0;
                next->word.fzk.info2 = 0;
                next->word.fzk.hindo = 0;
                next->word.fzk.loc.handle = NULL;
                next->word.fzk.loc.current = 0;
                next->word.fzk.loc.top = 0;
                next->word.fzk.loc.conv_pos = 0;
                next->word.fzk.loc.conv_len = 0;

                now = next;
            }

            /* 保管していた付属語情報を復元する */
            now->word.fzk = fzk;
            now->word.stem.loc.current_info &= 0x0f;
        } else {
            total_phrase++;
        }
    }
    ret = total_phrase - x->phrNum + conn_phrase;
    x->yomiLen = yomi_len;
    x->reprLen = total_len;
    x->phrNum  = total_phrase;



    /* 対象であれば、解析文のすべての文節に対してフラグを付与する */
    if (is_tsunagari & NJ_FLG_WORD_STEM_TSUNAGARI) {
        for (i = 0; i < ret; i++) {
            x->phrases[i].word.stem.info4 |= NJ_FLG_WORD_STEM_TSUNAGARI;
        }
    }

    return ret;
}


/**
 * 連文節変換処理結果保持領域 初期化
 *
 * @param[out] s  連文節変換処理結果保持領域
 *
 * @return なし
 */
static void sent_init(NJC_SENTENCE *s) {


    s->phrases = NULL;
    s->phrMax = 0;
    s->phrNum  = 0;
    s->yomiLen  = 0;
    s->reprLen  = 0;

    s->flag_latest = NJC_WS_FLAG_DEFAULT;
}


/**
 * 文節情報 初期化
 *
 * @param[out] r   文節情報
 *
 * @return なし
 */
static void rlt_init(NJ_RESULT *r) {


    r->operation_id = NJ_OP_CONVERT;
    r->word_info = 0x00000000;

    /* NJ_WORDの初期化関数を呼び出す */
    njd_init_word(&(r->word));
}


/**
 * 文節情報 付加情報 初期化
 *
 * @param[out] info   文節情報 付加情報
 *
 * @return なし
 */
static void info_init(NJC_PHRASE_INFO *info) {


    info->flag      = NJC_WS_FLAG_DEFAULT;
    info->handle    = NULL;
    info->id        = 0;
}


/**
 * 文節情報 初期化
 *
 * @param[out] r  文節情報
 *
 * @return なし
 */
static void fzk_rlt_init(NJC_FZK_RESULT *r) {


    r->info1 = 0;
    r->info2 = 0;
    r->hindo = 0;
    r->loct.handle  = NULL;
    r->loct.current = 0;
    r->loct.top     = 0;
    r->loct.conv_pos = 0;
    r->loct.conv_len = 0;
    r->tlen = 0;
}


/**
 * 連文節変換処理ワークを初期化する。
 *
 * @param[out]  work  連文節変換処理ワーク
 *
 * @return なし
 */
static void conv_init(NJC_CONV *work) {

    NJC_WORK_SENTENCE *p, *p2;
    NJ_INT16 i;


    p = work->sentence;
    p2 = work->sentence_phr;
    for (i = 0; i <= NJC_MAX_WORK_CANDIDATE; i++, p++, p2++) {
        wsent_init(p);
        wsent_init(p2);
    }
    work->sentNum = 0;
    work->sentPhrNum = 0;
    for (i = 0; i < NJ_MAX_DIC; i++) {
        work->jds.dic[i].srhCache = NULL;
        work->jds.dic[i].limit = 0;
        work->fds.dic[i].srhCache = NULL;
        work->fds.dic[i].limit = 0;
        work->jds.dic[i].handle = NULL;
        work->fds.dic[i].handle = NULL;
    }
    INIT_KEYWORD_IN_NJ_DIC_SET(&(work->jds));
    work->jds.mode = 0;
    INIT_KEYWORD_IN_NJ_DIC_SET(&(work->fds));
    work->fds.mode = 0;
    work->jds.rHandle[NJ_MODE_TYPE_HENKAN] = NULL;
    work->fds.rHandle[NJ_MODE_TYPE_HENKAN] = NULL;
    work->jds.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    work->fds.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    work->jds.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
    work->fds.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;

    work->restYomiLen = 0;
    work->pyomi = NULL;
    work->cond.ds = NULL;
    work->cond.nogiji = 0;
    work->cond.top_conv = 0;
    work->cond.level = 0;
}


/**
 * 作業用文情報保持領域を初期化する。
 *
 * @param[out]  ws 作業用文情報保持領域
 *
 * @return なし
 */
static void wsent_init(NJC_WORK_SENTENCE *ws) {

    NJ_RESULT *p;
    NJC_PHRASE_INFO *info;
    NJ_INT16 i;


    ws->score = 0;
    ws->yomiLen = 0;
    ws->reprLen = 0;
    ws->wphrNum = 0;
    ws->rphrNum = 0;
    ws->vphrNum = 0;
    ws->invalid = 0;

    p = ws->phrases;
    info = ws->info;
    for (i = NJC_MAX_WORK_PHRASE ; i > 0 ; i--, p++, info++) {
        rlt_init(p);
        info_init(info);
    }
}


/**
 * 連文節変換処理ワーク 環境設定
 *
 * @param[in]  iwnn  解析情報クラス
 * @param[out] work    連文節変換処理ワーク
 *
 * @retval 0  正常
 * @retval <0 異常
 */
static NJ_INT16 conv_env_set(NJ_CLASS *iwnn, NJC_CONV *work) {

    NJ_DIC_INFO   *pstem, *pfzk, *ptarget;
    NJ_UINT32 type;
    NJ_UINT16 i;


    /* ルール辞書アドレス 設定 */
    work->jds.rHandle[NJ_MODE_TYPE_HENKAN] = work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN];
    work->fds.rHandle[NJ_MODE_TYPE_HENKAN] = work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN];

    for (i = 0; i < NJ_MAX_DIC; i++, pstem++, pfzk++, ptarget++) {
        /* 辞書情報アドレス 設定 */
        pstem  = &(work->jds.dic[i]);   /* 自立語解析用 */
        pfzk   = &(work->fds.dic[i]);   /* 付属語解析用 */
        ptarget= &(work->cond.ds->dic[i]);/* 解析対象辞書 */

        njd_clear_dicinfo(pstem);
        njd_clear_dicinfo(pfzk);

        /* 辞書が存在し、辞書頻度の high, base が正しい場合のみ解析用辞書情報を設定する */
        if ((ptarget->handle != NULL) &&
           (NJ_CHECK_USE_DIC_FREQ(ptarget->dic_freq) != 0)) {

            type = NJ_GET_DIC_TYPE_EX(ptarget->type, ptarget->handle);
            switch (type) {
            case NJ_DIC_TYPE_JIRITSU:                       /* 自立語辞書 */
            case NJ_DIC_TYPE_FUSION_HIGH_COMPRESS:          /* 統合辞書(高圧縮タイプ) */
            case NJ_DIC_TYPE_FUSION:                        /* 統合辞書 */
            case NJ_DIC_TYPE_FUSION_HIGH_COMPRESS_STORAGE:  /* 統合辞書(ストレージ辞書)(高圧縮タイプ) */
            case NJ_DIC_TYPE_FUSION_STORAGE:                /* 統合辞書(ストレージ辞書) */
            case NJ_DIC_TYPE_CUSTOM_COMPRESS:               /* 圧縮カスタマイズ辞書 */
            case NJ_DIC_TYPE_CUSTOM_INCOMPRESS:             /* 非圧縮カスタマイズ辞書 */
            case NJ_DIC_TYPE_USER:                          /* ユーザ辞書 */
            case NJ_DIC_TYPE_FORECONV:                      /* 予測変換辞書(iWnnでは未使用)  */
            case NJ_DIC_TYPE_PROGRAM:                       /* 擬似辞書 */
                /* 自立語解析に使用 */
                njd_copy_dicinfo(pstem, ptarget, NJ_MODE_TYPE_HENKAN);
                break;

            case NJ_DIC_TYPE_CUSTOM_INCOMPRESS_LEARN:       /* 非圧縮カスタマイズ辞書(学習辞書変更) */
            case NJ_DIC_TYPE_LEARN:                         /* 学習辞書 */
            case NJ_DIC_TYPE_LEARN_UNIQ:                    /* 学習辞書(uniq) */
                /* 形態素解析時以外の場合のみ、自立語解析に使用 */
                if (iwnn->njc_mode != NJC_MODE_MORPHO) {
                    njd_copy_dicinfo(pstem, ptarget, NJ_MODE_TYPE_HENKAN);
                }
                break;

            case NJ_DIC_TYPE_FZK:                           /* 付属語辞書 */
            case NJ_DIC_TYPE_PROGRAM_FZK:                   /* 擬似辞書-付属語- */
                /* 付属語解析に使用 */
                njd_copy_dicinfo(pfzk, ptarget, NJ_MODE_TYPE_HENKAN);
                break;

            case NJ_DIC_TYPE_TANKANJI:                      /* 単漢字辞書 */
                /* 形態素解析時のみ、自立語解析に使用 */
                if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                    njd_copy_dicinfo(pstem, ptarget, NJ_MODE_TYPE_MORPHO);
                }
                break;

            default:
                /* 解析には使用しない */
                break;
            }
        }
    }


    if (work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN] == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CONV_ENV_SET, NJ_ERR_NO_RULEDIC);  /*NCH_FB*/
    }
    work->hinsi.f_v1 = njd_r_get_hinsi(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_V1_F);
    work->hinsi.f_v2 = njd_r_get_hinsi(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_V2_F);
    work->hinsi.f_v3 = njd_r_get_hinsi(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_V3_F);
    work->hinsi.f_giji = njd_r_get_hinsi(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_F);
    work->hinsi.r_giji = njd_r_get_hinsi(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_B);
    work->hinsi.r_ngiji = njd_r_get_hinsi(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_SUUJI_B);
    work->hinsi.r_bunto = njd_r_get_hinsi(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_BUNTOU_B);
    if ((work->hinsi.f_v1 == 0) || (work->hinsi.f_v2 == 0) || (work->hinsi.f_v3 == 0) ||
        (work->hinsi.f_giji == 0) || (work->hinsi.r_giji == 0) ||
        (work->hinsi.r_ngiji == 0) || (work->hinsi.r_bunto == 0)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CONV_ENV_SET, NJ_ERR_NO_HINSI);
    }

    /*
     * 登録されている前品詞数、後品詞数を取得
     */
    njd_r_get_count(work->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], &work->hinsi.fcnt, &work->hinsi.bcnt);

    return 0;
}


/**
 * 自立語解析
 *
 * @param[in]     iwnn         解析情報クラス
 * @param[in,out] x            連文節変換処理ワーク
 * @param[in]     conv_result  連文節変換処理結果保持領域
 *
 * @retval >=0 連文節変換処理ワークへ新規に追加された自立語の個数
 * @retval <0  異常
 */
static NJ_INT16 conv_stemProcess(NJ_CLASS *iwnn, NJC_CONV *x,
                                 NJC_SENTENCE *conv_result) {

    NJC_WORK_SENTENCE *new_sent;                         /* 操作対象解析文                                     */
    NJ_CHAR           *yomi_top;                         /* 解析開始読み位置                                   */
    NJ_UINT8          *phr_connect;                      /* 接続情報                                           */
    NJ_CURSOR         cur;                               /* 辞書検索カーソル                                   */
    NJ_RESULT         result;                            /* 辞書検索単語                                       */
    NJ_RESULT         result_tmp;                        /* 辞書検索単語コピー用                               */
    NJ_RESULT         next;                              /* 繋がり単語取得結果                                 */
    NJ_RESULT         phr;                               /* 繋がり文節（文節切り学習情報）                     */
    NJ_DIC_FREQ       dic_freq;                          /* 辞書頻度                                           */
    NJ_UINT32         relation_tmp[NJ_MAX_PHR_CONNECT];  /* 単語情報(つながりデータ番号)                       */
    NJ_INT16          ret;                               /* 戻り値                                             */
    NJ_INT16          ret_count;                         /* 追加した自立語個数                                 */
    NJ_UINT16         id;                                /* 変換解析バッファの現処理位置                       */
    NJ_UINT16         slen;                              /* 解析済み読み文字長(NJ_UINT8サイズ程度)             */
    NJ_UINT16         current_slen = 0;                  /* 解析中最長読み文字列長                             */
    NJ_UINT16         i, j;                              /* カウンタ                                           */
    NJ_UINT16         yomi_len;                          /* 読み長                                             */
    NJ_UINT16         hyouki_len;                        /* 候補長                                             */
    NJ_UINT16         tmpYomiLen;                        /* 指定文節の読み長                                   */
    NJ_UINT16         tmpReprLen;                        /* 指定文節の候補長                                   */
    NJ_UINT16         phr_posR;                          /* 右品詞番号 (後品詞番号)                            */
    NJ_UINT8          cont_num;                          /* 繋がり文節数                                       */
    NJ_UINT8          gcnt;                              /* 辞書引き取得単語数                                 */
    NJ_UINT8          exit_flag;                         /* 前方一致候補有無                                   */
    NJ_UINT8          sent_check;                        /* 解析不能文検出用                                   */
    NJ_UINT8          cnt = 0;                           /* 同読み長の解析文最大数                             */
    NJ_UINT8          breakflg = 0;                      /* 途中終了                                           */
    NJ_UINT8          last_phr_mode = 0;                 /* 繋がりの最終文節(0:最終文節ではない 1:単数 2:複数) */
    NJ_UINT8          target_idx;                        /* 繋がり文節 対象位置                                */



    ret_count = 0;
    id = 0;     /* 変換解析バッファ先頭から解析 */
    while ((id < (NJ_UINT16)(x->sentNum)) || (x->sentNum == 0)) {
        sent_check = 0;

        if (x->sentNum == 0) {
            /* １文節も格納されていない場合 */
            slen = 0;

            /*
             * 自立語長０(擬似候補)の文節を作成する。
             * 付属語のみの文節も有効にする為。
             */
            new_sent = &(x->sentence[x->sentNum]);
            wsent_init(new_sent);
            rlt_init(&result);
            NJ_SET_FPOS_TO_STEM(&result.word, x->hinsi.f_giji);
            NJ_SET_BPOS_TO_STEM(&result.word, x->hinsi.r_giji);

            result.word.yomi = &(x->pyomi[conv_result->yomiLen]);
            /* 候補フィルタリング */
            /* 文情報へ文節情報を追加する */
            ret = wsent_pushPhrase(iwnn, x, new_sent, &result, NULL);
            if (conv_replaceSentence(iwnn, x->sentence, &(x->sentNum)) > 0) {
                id++;
                ret_count++;
            }

        } else {
            /*
             * 文節分割されている文節が対象の場合、次文節の自立語長は 0 になるので、
             * 自立語長０の文節を押し込み、付属語作成処理に移る。
             */

            if ((WSENT_GETLASTFLAG(&(x->sentence[id])) & NJC_WS_FLAG_ASSUME_TWO_PHRASES) != 0) {
                new_sent = &(x->sentence[id]);

                rlt_init(&result);
                slen = x->sentence[id].yomiLen;
                result.word.yomi = &(x->pyomi[slen]);

                NJ_SET_FPOS_TO_STEM(&result.word, 0);
                NJ_SET_BPOS_TO_STEM(&result.word, WSENT_GETINFO_LASTRPOS(new_sent));
                NJ_SET_FREQ_TO_STEM(&result.word, 0);

                ret = wsent_pushPhrase(iwnn, x, new_sent, &result, NULL);

                id++;
                ret_count++;
                continue;
            }

            /* 終端ベクトルチェックを行う */
            if (!CONNECT_R_PHRASE_END(iwnn->njc_mode, x->sentence[id].connect, x->hinsi)) {
                if ((id == 0) && (x->sentence[id].wphrNum > 1) &&
                    (NJ_GET_GIJI_BIT(x->sentence[id].phrases[x->sentence[id].wphrNum - 1].operation_id) != NJ_TYPE_GIJI_BIT)) {
                    /* 最大評価文の場合は後で末尾を取り除くために状態を変更しておく */
                    x->sentence[id].invalid = 2;
                } else {
                    /* 前文節が終止形でない場合、自立語の追加は行わない */
                    x->sentence[id].invalid = 1; /* 擬似候補も追加しない */
                }

                id++;
                continue;
            }
            slen = x->sentence[id].yomiLen;
        }

        if (slen == (x->restYomiLen + conv_result->yomiLen)) {
            if ((x->sentence[id].rphrNum + x->sentence[id].vphrNum) <= 1) {
                x->sentence[id].vphrNum++;
            }
            id++;
            continue;
        }

        /* 解析不能と判断された解析文はスキップする */
        if (x->sentence[id].invalid) {
            id++; /*NCH_FB*/
            continue; /*NCH_FB*/
        } else {
            /*
             * 解析可能であっても、確定文節候補長＋解析候補長が、最大出力候補長
             * である場合は、解析不能とする
             */
            if (REPR_LEN_EXCEED(iwnn->njc_mode, x, conv_result->yomiLen,
                                x->sentence[id].reprLen, x->sentence[id].yomiLen)) {
                x->sentence[id].invalid = 1; /*NCH*/
                id++; /*NCH*/
                /* 出力長上限到達フラグを立てる */
                CNV_SET_OVERRUN(x, 1); /*NCH*/
                continue; /*NCH*/
            }
        }

        /* 解析開始 読み位置を取得 */
        yomi_top = &(x->pyomi[slen]);

        /*
         * 辞書検索カーソル 検索条件(読み以外)設定
         */
        njd_init_search_condition(&(cur.cond));
        cur.cond.operation = (iwnn->njc_mode != NJC_MODE_MORPHO) ? NJ_CUR_OP_COMP : NJ_CUR_OP_REV;
        cur.cond.mode = NJ_CUR_MODE_FREQ;
        cur.cond.ds = &x->jds;
        njd_r_get_connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], x->hinsi.r_bunto, 0, &cur.cond.hinsi.fore);
        cur.cond.hinsi.foreSize = x->hinsi.fcnt;

        /* その直後で自立語を検索する */
        i = slen;
        i += NJ_CHAR_LEN(&(x->pyomi[i]));
        for ( ; i <= (x->restYomiLen + conv_result->yomiLen); i += NJ_CHAR_LEN(&(x->pyomi[i]))) {

            /* 正引き完全一致拡張検索の場合 */
            if (cur.cond.operation == NJ_CUR_OP_COMP_EXT) {
                /* 正引き完全一致検索に切替 */
                cur.cond.operation = NJ_CUR_OP_COMP;
            }

            /* 辞書検索カーソル 検索条件(読み)設定 */
            cur.cond.yomi = yomi_top;
            cur.cond.ylen = i - slen; /* 検索読み文字列長設定 */

            if (iwnn->njc_mode == NJC_MODE_NOT_CONVERTED) {
                if ((cur.cond.ylen >= NJ_MIN_CORRECT_INPUT_CHAR_NUM) &&
                    (iwnn->environment.type == NJ_ANALYZE_CONVERSION_MULTIPLE_CORRECT)) {
                    cur.cond.ds->mode = NJ_CACHE_MODE_CORRECT;
                } else {
                    cur.cond.ds->mode = NJ_CACHE_MODE_NONE;
                }
            }

            /*
             * 単語検索 実行
             */
            ret = njd_search_word(iwnn, &cur, 1, &exit_flag);

            if (ret == 0) {
                /* 候補が無い */
                if ((exit_flag == 1) && (iwnn->environment.type != NJ_ANALYZE_CONVERSION_MULTIPLE_CORRECT)) {
                    /* 前方一致候補も存在しないので      */
                    /* これ以上検索しても意味なし        */
                    break;
                }
                continue;
            } else if (ret < 0) {
                if (NJ_GET_ERR_CODE(ret) == NJ_ERR_YOMI_TOO_LONG) {
                    /* 辞書候補なし */
                    break;
                }
                /* 単語検索処理で異常発生 */
                return ret;
            }

            /*
             * 単語取得 全ての単語を取得
             */
            gcnt = 0;
            while ((ret = njd_get_word(iwnn, &cur, &result, 1)) > 0) {

                if (++gcnt > NJC_MAX_GET_RESULTS) {
                    /* 同読みに対する辞書引き回数制限 */
                    break;
                }

                /* 基本辞書以外の辞書引き結果では、検索対象 */
                /* 読み文字列は格納されていない。               */
                result.word.yomi = yomi_top;

                /* 繋がり文節数を取得 */
                cont_num = (NJ_UINT8)(result.word.stem.loc.current_info >> 4) & 0x0F;

                /*
                 * 読み長 slen の評価値最高の文に文節を加える
                 */
                new_sent = &(x->sentence[x->sentNum]);
                if (slen == 0) {
                    wsent_init(new_sent);
                } else {
                    *new_sent = x->sentence[id];
                }

                /* 繋がり文節（文節切り学習情報）を取得 */
                phr = result;

                if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                    tmpReprLen = RLT_GETYOMILEN(&phr);
                    tmpYomiLen = RLT_GETREPRLEN(&phr);
                } else {
                    tmpReprLen = RLT_GETREPRLEN(&phr);
                    tmpYomiLen = RLT_GETYOMILEN(&phr);
                }

                if (REPR_LEN_EXCEED(iwnn->njc_mode, x, conv_result->yomiLen,
                                    (new_sent->reprLen + tmpReprLen),
                                    (new_sent->yomiLen + tmpYomiLen))) {
                    /* 候補文字列表記長超過した場合は無視 */
                    /* 出力長上限到達フラグを立てる */
                    CNV_SET_OVERRUN(x, 1);
                    continue;
                }

                sent_check = 1;

                for (j = 0; j < NJ_MAX_DIC; j++) {
                    if (x->cond.ds->dic[j].handle == result.word.stem.loc.handle) {
                        dic_freq.base = x->cond.ds->dic[j].dic_freq[NJ_MODE_TYPE_HENKAN].base;
                        dic_freq.high = x->cond.ds->dic[j].dic_freq[NJ_MODE_TYPE_HENKAN].high;
                        break;
                    }
                }

                for (target_idx = 0; target_idx < cont_num; target_idx++) {
                    last_phr_mode = 0;

                    if (target_idx != 0) {
                        /* 2文節目以降の関連候補情報を取得する */
                        rlt_init(&next);
                        ret = njd_get_relational_word(iwnn, &result, &next, &dic_freq);
                        if (ret < 0) {
                            return ret; /*NCH*/
                        }

                        /* 候補情報の後品詞から接続情報を取得し、変換補正データとして利用可能か判断する */
                        phr_posR = RLT_GETLASTPOS(&result);
                        njd_r_get_connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], phr_posR, 0, &(phr_connect));
                        if (!(CONNECT_PHR_R_SENTENCE_END(iwnn->njc_mode, phr_connect, x->hinsi))) {
                            /* 0の時は接続できない */
                            break;
                        }

                        hyouki_len = NJ_GET_KLEN_FROM_STEM(&next.word);
                        yomi_len = NJ_GET_YLEN_FROM_STEM_EXT(&next.word);
                        if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                            tmpReprLen = RLT_GETYOMILEN(&phr); /*NCH_FB*/
                            tmpYomiLen = RLT_GETREPRLEN(&phr); /*NCH_FB*/
                        } else {
                            tmpReprLen = RLT_GETREPRLEN(&phr);
                            tmpYomiLen = RLT_GETYOMILEN(&phr);
                        }
                        if (REPR_LEN_EXCEED(iwnn->njc_mode, x, conv_result->yomiLen,
                            (new_sent->reprLen + tmpReprLen + hyouki_len),
                            (new_sent->yomiLen + tmpYomiLen + yomi_len))) {
                            /* 表記文字列最大長を超えるため終了 */
                            break;
                        }

                        /* 繋がり文節を作成 */
                        NJ_SET_YLEN_TO_STEM(&phr.word, (NJ_GET_YLEN_FROM_STEM_EXT(&phr.word) + NJ_GET_YLEN_FROM_STEM_EXT(&next.word)));
                        NJ_SET_KLEN_TO_STEM(&phr.word, (NJ_GET_KLEN_FROM_STEM(&phr.word) + hyouki_len));
                        NJ_SET_BPOS_TO_STEM(&phr.word, NJ_GET_BPOS_FROM_STEM(&next.word));
                        if (NJ_GET_FREQ_FROM_STEM(&phr.word) < NJ_GET_FREQ_FROM_STEM(&next.word)) {
                            NJ_SET_FREQ_TO_STEM(&phr.word, NJ_GET_FREQ_FROM_STEM(&next.word));
                        }

                        /* カタカナ候補フラグを更新する */
                        phr.word.stem.info4 &= (next.word.stem.info4 & NJ_FLG_WORD_STEM_KATAKANA);

                        /* 繋がり候補フラグを更新する */
                        phr.word.stem.info4 |= (next.word.stem.info4 & NJ_FLG_WORD_STEM_TSUNAGARI);

                        if (target_idx == (cont_num - 1)) {
                            /* 最終文節前のresultをコピーしておく */
                            result_tmp = result;
                            if (next.word.stem.loc.relation[0] != 0) {
                                /* 最終文節に複数候補があるとき */
                                last_phr_mode = 2;
                            } else {
                                last_phr_mode = 1;
                            }
                        }
                        result = next;
                    }

                    /* 検索開始元の単語情報を退避(つながりデータ番号) */
                    nj_memcpy((NJ_UINT8*)relation_tmp, (NJ_UINT8*)(phr.word.stem.loc.relation), sizeof(relation_tmp));

                    /* 追加する文節情報を更新(つながりデータ番号, 結合文節数) */
                    phr.word.stem.loc.relation[target_idx] = 0;
                    phr.word.stem.loc.current_info = ((target_idx + 1) << 4) & 0xF0;

                    /* 候補フィルタリング */
                    /* 解析文情報に文節情報を追加 */
                    if (wsent_pushPhrase(iwnn, x, new_sent, &phr, NULL) == 0) {
                        /* 追加に失敗した場合は、次解析文の解析にうつる */
                        breakflg = 1;
                        break;
                    }

                    /* 検索開始元の単語情報に戻す(つながりデータ番号, 結合文節数) */
                    nj_memcpy((NJ_UINT8*)phr.word.stem.loc.relation, (NJ_UINT8*)(relation_tmp), sizeof(relation_tmp));
                    phr.word.stem.loc.current_info = (cont_num << 4) & 0xF0;

                    /* 解析文配列への組み込み */
                    if (conv_replaceSentence(iwnn, x->sentence, &(x->sentNum)) > 0) {
                        ret_count++;
                        id++;
                        if (slen == 0) {
                            if (id > (NJ_UINT16)(x->sentNum)) {
                                id--; /*NCH_FB*/
                            }
                        } else {
                            if (id >= (NJ_UINT16)(x->sentNum)) {
                                breakflg = 1;
                                break;
                            }
                        }
                    }

                    if ((cont_num == 1) || (last_phr_mode == 1)) {
                        /* 1文節 or 複数文節で最終文節に複数候補がないとき */
                        break;
                    }

                    if (last_phr_mode == 2) {
                        /* 最終文節に複数候補があるとき */
                        nj_memcpy((NJ_UINT8*)(result_tmp.word.stem.loc.relation), (NJ_UINT8*)(result.word.stem.loc.relation), sizeof(result.word.stem.loc.relation));

                        /* 最終文節前の解析情報を戻す */
                        result = result_tmp;

                        /* 1回分文節が回るようにする */
                        target_idx--;

                        /* 繋がり文節（文節切り学習情報）を取得 */
                        phr = result;
                    }

                    /*
                     * 読み長 slen の評価値最高の文に文節を加える
                     */
                    new_sent = &(x->sentence[x->sentNum]);
                    if (slen == 0) {
                        wsent_init(new_sent);
                    } else {
                        *new_sent = x->sentence[id];
                    }
                }
                if (breakflg == 1) {
                    /* breakする処理を通った時 */
                    breakflg = 0;
                    break;
                }
            }

            if ((ret == 0) &&
                (gcnt == 0)){
                /* 候補が無い */
                if (exit_flag == 1) {
                    /* 前方一致候補も存在しないので      */
                    /* これ以上検索しても意味なし        */
                    break; /*NCH*/
                }
                continue;
            }


            if (ret < 0) {
                /* 単語取得処理で異常発生 */
                return ret;
            }

            if ((slen != 0) && (id >= (NJ_UINT16)(x->sentNum))) {
                /*
                 * 自立語解析処理自体を完了する。
                 */
                break;
            }
        }

        if (slen != 0) {
            if (slen != current_slen) {
                current_slen = slen;
                cnt = 0;
            }

            /*
             * 同読み長の文候補は、評価値の最も高い候補のみに対し
             * 自立語解析を行う.その他の候補に関しては解析は行わない.
             */
            if (sent_check == 0) {
                id++;

            } else {
                while ((id < (NJ_UINT16)(x->sentNum)) && (slen == x->sentence[id].yomiLen) &&
                       ((WSENT_GETLASTFLAG(&(x->sentence[id])) & NJC_WS_FLAG_ASSUME_TWO_PHRASES) == 0) ) {
                    id++;
                    if ((cnt < iwnn->option_data.max_renbun_cand) ||
                        ((iwnn->option_data.connection_dic_data != NULL) &&
                         (cnt < NJ_CONV_MAX_SENTENCE_SAME_LEN))) {
                        cnt++;
                        break;
                    }
                }
            }
        } else {
            break;
        }
    }

    for (i = 0; i < x->sentNum; i++) {
        if (x->sentence[i].invalid == 2) {
            x->sentence[x->sentNum] = x->sentence[i];
            x->sentence[x->sentNum].invalid = 0;
            wsent_popPhrase(iwnn, x, &(x->sentence[x->sentNum]), NULL);
            x->sentence[i].invalid = 1;
            (void)conv_replaceSentence(iwnn, x->sentence, &(x->sentNum));
            break;
        }
    }


    /*
     * 最大評価文の文節数が最大に達している場合のみ、それ以下の文節数の文情報を削除
     */
    conv_removeSent(x, (NJ_INT16)(x->sentence[0].rphrNum + x->sentence[0].vphrNum));


    return ret_count;
}


/**
 * 文情報に文節情報を追加する
 *
 * @param[in]     iwnn    解析情報クラス
 * @param[in]     x       連文節変換処理ワーク
 * @param[in,out] ws      作業用文情報保持領域
 * @param[in]     phr     文節情報
 * @param[in]     info    文節付加情報
 *
 * @return 追加文節数（1: 追加、0: 追加不可）
 */
static NJ_INT16 wsent_pushPhrase(NJ_CLASS *iwnn, NJC_CONV *x, NJC_WORK_SENTENCE *ws,
                                 NJ_RESULT *phr, NJC_PHRASE_INFO* info) {

    NJ_UINT16 len;
    NJ_UINT16 posR;             /* 右品詞番号           */


    if (ws->wphrNum >= iwnn->option_data.max_work_phrase) {
        /* 登録文節数超過の為、追加できない */
        return 0;
    }

    if (iwnn->njc_mode == NJC_MODE_MORPHO) {
        len = RLT_GETYOMILEN(phr);
    } else {
        len = RLT_GETREPRLEN(phr);
    }

    if ((ws->reprLen + len) > x->maxRltLen) {
        /*
         * 最大表示サイズを超えた
         */
        return 0; /*NCH_FB*/
    }

    if (ws->wphrNum > 0) {
        ws->score += RLT_GETSCORE_CONV(iwnn, phr, &(ws->phrases[ws->wphrNum - 1]));
    } else {
        ws->score += RLT_GETSCORE_CONV(iwnn, phr, NULL);
    }

    if (info == NULL) {
        /* デフォルト値を設定する */
        info_init(&(ws->info[ws->wphrNum]));
    } else if (&(ws->info[ws->wphrNum]) != info) {
        /* 同じ実体を指す場合以外はコピーする */
        /*  cf) 付属語解析時、popしてpushする時実体は同じ */
        ws->info[ws->wphrNum] = *info; /*NCH_FB*/
    }

    if (&(ws->phrases[ws->wphrNum]) != phr) {
        /* 同じ実体を指す場合以外はコピーする */
        /*  cf) 付属語解析時、popしてpushする時実体は同じ */
        ws->phrases[ws->wphrNum] = *phr;
    }
    ws->wphrNum++;
    ws->rphrNum++;

    ws->reprLen += len;

    ws->yomiLen += RLT_GETYOMILEN(phr);

    posR = RLT_GETLASTPOS(phr);

    njd_r_get_connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], posR, 0, &(ws->connect));
    njd_r_get_connect_ext(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], posR, 0, &(ws->connect_ext));

    return 1;
}


/**
 * 文末尾の文節を取り出す(ポップする)
 *
 * @param[in]     iwnn     解析情報クラス
 * @param[in]     x        評価対象文バッファ
 * @param[in,out] ws       作業用文情報保持領域
 * @param[out]    info     文節付加情報
 *
 * @return 文末尾の文節情報
 *
 * @attention
 * 返値は，NJC_WORK_SENTENCE内部に元々あったポップ対象の
 * NJ_RESULTインスタンス領域を指す。
 * これは、領域のコピー回数を減らし、効率化するためである。
 * この仕様のため、ポップした文節情報を使用中に、取り出し元の 
 * NJC_WORK_SENTENCEインスタンスを操作しないように注意が必要である。
 * 操作が必要な場合は、ポップ後、取り出し側でコピー処理をすること。
 */
static NJ_RESULT *wsent_popPhrase(NJ_CLASS *iwnn, NJC_CONV *x,
                                  NJC_WORK_SENTENCE *ws, NJC_PHRASE_INFO** info) {

    NJ_RESULT *phr;
    NJ_UINT16 posR;             /* 右品詞番号           */


    if (ws->wphrNum == 0) {
        return NULL; /*NCH_FB*/
    }

    ws->wphrNum--;
    ws->rphrNum--;

    /* フラグ取得 */
    if (info != NULL) {
        *info = &(ws->info[ws->wphrNum]);
    }

    /* 文節情報 */
    phr = &(ws->phrases[ws->wphrNum]);

    /* 表記長の変更 */
    if (iwnn->njc_mode == NJC_MODE_MORPHO) {
        ws->reprLen -= RLT_GETYOMILEN(phr);
    } else {
        ws->reprLen -= RLT_GETREPRLEN(phr);
    }

    /* 読み長の変更 */
    ws->yomiLen -= RLT_GETYOMILEN(phr);

    /* 評価値の変更 */
    if (ws->wphrNum > 0) {
        ws->score -= RLT_GETSCORE_CONV(iwnn, phr, &(ws->phrases[ws->wphrNum - 1]));
    } else {
        ws->score -= RLT_GETSCORE_CONV(iwnn, phr, NULL);
    }

    /* 接続情報の再設定 */
    posR = (ws->wphrNum == 0) ?
        0 : RLT_GETLASTPOS(&(ws->phrases[ws->wphrNum-1]));

    njd_r_get_connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], posR, 0, &(ws->connect));
    njd_r_get_connect_ext(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], posR, 0, &(ws->connect_ext));

    return phr;
}


/**
 * 作業領域(sentence[sentNum])にある文を文配列の中に挿入する
 *
 * 等価文があるときは、評価値の高い方を残す。
 *
 * @param[in]     iwnn        解析情報クラス
 * @param[in,out] work        連文節変換処理ワーク 解析文格納バッファ
 * @param[in,out] sent_num    連文節変換処理ワーク 解析文格納バッファ 格納数
 *
 * @retval 1 新規追加
 * @retval 0 追加なし
 */
static NJ_INT16 conv_replaceSentence(NJ_CLASS *iwnn, NJC_WORK_SENTENCE *work, NJ_INT16 *sent_num) {

    NJC_WORK_SENTENCE *new_sent;
    NJC_WORK_SENTENCE *sent;
    NJC_WORK_SENTENCE temp_sent;
    NJ_INT16          sameID;
    NJ_INT16          i, j;
    NJ_INT16          fzk_len, new_fzk_len;
    NJ_INT16          cnt = 0;
    NJ_UINT8          equivalence_skip_flg = 0;    /* 等価文判定  0：OFF、1：ON */


    if ((*sent_num) >= NJC_MAX_WORK_CANDIDATE) {
        return 0; /*NCH*/
    }

    new_sent = &(work[(*sent_num)]);
    if ((*sent_num) > 0) {
        for (i = 0; i < (*sent_num) ; i++) {
            if (work[i].invalid == 0) {
                if ((new_sent->wphrNum > 1) &&
                    (new_sent->yomiLen < (work[i].yomiLen / NJC_CUTOFF_LENGTH_THRESHOLD))) {
                    return 0;
                }
                break;
            }
        }
    }

    sameID = -1;
    sent = work;

    if (new_sent->phrases[0].word.stem.info4 & NJ_FLG_WORD_STEM_EQUIVALENCE_SKIP) {
        equivalence_skip_flg = 1;
    }

    /*
     * 等価文判定除外フラグが存在しない場合は、等価文判定を行い、追加対象か判断する
     */
    if (equivalence_skip_flg == 0) {
        for (i = 0; i < (*sent_num); i++, sent++) {
            if (sent->yomiLen == new_sent->yomiLen) {
                if ((WSENT_GETLASTPOS(sent) == WSENT_GETLASTPOS(new_sent)) &&
                    (sent->wphrNum == new_sent->wphrNum) &&
                    (sent->wphrNum > 0) &&
                    (sent->info[sent->wphrNum-1].flag   == new_sent->info[new_sent->wphrNum-1].flag) &&
                    (sent->info[sent->wphrNum-1].handle == new_sent->info[new_sent->wphrNum-1].handle) &&
                    (sent->info[sent->wphrNum-1].id     == new_sent->info[new_sent->wphrNum-1].id)) {

                    for (j = 0; j < (sent->wphrNum - 1); j++) {
                        if ((RLT_GETYOMILEN(&(sent->phrases[j])) != RLT_GETYOMILEN(&(new_sent->phrases[j]))) &&
                            ((sent->info[j].flag & NJC_WS_FLAG_ASSUME_TWO_PHRASES) != NJC_WS_FLAG_ASSUME_TWO_PHRASES)) {
                            break;
                        }
                    }
                    if (j == (sent->wphrNum - 1)) {
                        cnt++;
                        if ((cnt < iwnn->option_data.max_renbun_cand) ||
                            ((sent->rphrNum == 1) &&
                             (iwnn->option_data.connection_dic_data != NULL) &&
                             (cnt < NJ_CONV_MAX_SENTENCE_SAME_LEN))) {
                            continue;
                        }

                        sameID = i;
                        break;
                    }
                }
            } else if (sent->yomiLen < new_sent->yomiLen) {
                /* ソートされているので，これ以上調べる必要なし */
                break;
            }
        }
    }


    if (sameID < 0) {
        if ((new_sent->yomiLen != 0) &&
            (new_sent->wphrNum > 0) &&
            (NJ_GET_EXT_YLEN_FROM_STEM(&new_sent->phrases[new_sent->wphrNum-1].word) != 0) &&
            ((NJ_GET_EXT_YLEN_FROM_STEM(&new_sent->phrases[new_sent->wphrNum-1].word) + NJ_GET_YLEN_FROM_FZK(&new_sent->phrases[new_sent->wphrNum-1].word)) > NJ_MAX_LEN)) {
            /* 拡張検索で最大読み文字列長を超えている場合、追加しない */
        } else {
            /* 等価文が無ければ，新規追加 */
            if ((work[0].score == new_sent->score) &&
                (work[0].yomiLen == new_sent->yomiLen) &&
                (WSENT_GETLASTPOS(&(work[0])) == WSENT_GETLASTPOS(new_sent))) {
                fzk_len = 0;
                new_fzk_len = 0;
                for (i = 0; ((i < work[0].wphrNum) && (i < new_sent->wphrNum)); i++) {
                    fzk_len     += RLT_GETFZKYOMILEN(&(work[0].phrases[i]));
                    new_fzk_len += RLT_GETFZKYOMILEN(&(new_sent->phrases[i]));
                }
                if (new_fzk_len < fzk_len) {
                    temp_sent = *new_sent;
                    for (i = (*sent_num); i > 0; i--) {
                        work[i] = work[i - 1];
                    }
                    work[0] = temp_sent;
                }
            }

            (*sent_num)++;
            conv_sortArea(work, (*sent_num), (NJ_INT16)((*sent_num) - 1));

            /* 保持上限を超えた場合 */
            if ((*sent_num) >= NJC_MAX_WORK_CANDIDATE) {
                (*sent_num)--;
            }

            /* 新規追加されたときは 1 を返す */
            return 1;
        }
    } else if ((work[sameID].invalid & 0x7f) == 1) {
        /*
         * 等価文が解析対象外なら上書きする
         */
        /* 追加した文節を示すフラグを落とす（通常は OFF、conv_fzkProcess でのみ ON されている場合あり）*/
        new_sent->invalid &= 0x7f;

        work[sameID] = *new_sent;
        conv_sortArea(work, (*sent_num), sameID);

    } else if (work[sameID].score < new_sent->score) {
        /*
         * 等価文があれば，評価値の高い方を残す
         */
        /* 追加した文節を示すフラグを落とす（通常は OFF、conv_fzkProcess でのみ ON されている場合あり）*/
        new_sent->invalid &= 0x7f;

        work[sameID] = *new_sent;
        conv_sortArea(work, (*sent_num), sameID);

    } else if (work[sameID].score == new_sent->score) {
        /*
         * 等価文であり、評価値が同じであれば、
         * 最終文節の読み長の長い方を残す
         */

        if ((new_sent->wphrNum > 0) &&
            (RLT_GETYOMILEN(&(work[sameID].phrases[work[sameID].wphrNum - 1])) < 
             RLT_GETYOMILEN(&new_sent->phrases[new_sent->wphrNum - 1]))) {

            /* 追加した文節を示すフラグを落とす（通常は OFF、conv_fzkProcess でのみ ON されている場合あり）*/
            new_sent->invalid &= 0x7f; /*NCH*/
            work[sameID] = *new_sent; /*NCH*/
            conv_sortArea(work, (*sent_num), sameID); /*NCH*/
        }
    }

    return 0;
}


/**
 * 文列をソートする
 *
 * 指定ID の文の位置のみを変更する。
 * 指定ID 以外の部分は既にソートされていることが前提。
 * ソート順は、読み長降順、読み長が同じ場合は評価値降順、評価値も同じ場合はフラグ値昇順。
 * 
 *
 * @param[in,out] work        連文節変換処理ワーク 解析文格納バッファ
 * @param[in]     sent_num    連文節変換処理ワーク 解析文格納バッファ 格納数
 * @param[in]     sentID      ソート対象文ID
 *
 * @return なし
 */
static void conv_sortArea(NJC_WORK_SENTENCE *work, NJ_INT16 sent_num, NJ_INT16 sentID) {

    NJC_WORK_SENTENCE tmp;
    NJC_WORK_SENTENCE *p;
    NJ_UINT32 flag1, flag2;
    NJ_INT16 index;
    NJ_UINT16 len1, len2;


    if ((sentID < 0)  || (sentID >= NJC_MAX_WORK_CANDIDATE)){
        /* 例外時のエラーチェック追加 */
        return;
    }
    tmp = work[sentID];

    if (sentID > 0) {
        p = &(work[sentID - 1]);

        len1 = tmp.yomiLen;
        len2 = p->yomiLen;
        flag1 = WSENT_GETLASTFLAG(&tmp);
        flag2 = WSENT_GETLASTFLAG(p);

        if ((tmp.invalid & 0x7f) == 1) {
            len1 = 0; /*NCH_FB*/
            flag1 = 0; /*NCH_FB*/
        } else if ((p->invalid & 0x7f) == 1) {
            len2 = 0;
            flag2 = 0;
        }
    } else {
        len1 = 0;
        len2 = 1;
        flag1 = 0;
        flag2 = 0;
        p = &tmp;
    }

    if ((sentID == 0) ||
         (len1 <  len2) ||
        ((len1 == len2) && ( ((flag1 <= flag2) && (tmp.score < p->score)) ||
                              (flag1 >  flag2) )) ) {
        /* 現在位置よりも下に移動させる */
        index = sentID + 1;
        p = &(work[index]);
        while (index < sent_num) {
            len1 = tmp.yomiLen;
            len2 = p->yomiLen;
            flag1 = WSENT_GETLASTFLAG(&tmp);
            flag2 = WSENT_GETLASTFLAG(p);

            if ((tmp.invalid & 0x7f) == 1) {
                len1 = 0;         /* NCH_FB */
                flag1 = 0;        /* NCH_FB */
            } else if ((p->invalid & 0x7f) == 1) {
                len2 = 0;
                flag2 = 0;
            }

            if ( (len1 >  len2) ||
                ((len1 == len2) && ( ((flag1 >= flag2) && (tmp.score > p->score)) ||
                                      (flag1 <  flag2) )) ){
                /* 落ち付き先発見 */
                *(p - 1) = tmp;
                break;
            }
            *(p - 1) = *p;
            index++; p++;
        }
        if (index >= sent_num) {
            /* 最後尾に落ち付く場合 */
            work[sent_num - 1] = tmp;
        }
    } else {
        /* 現在位置よりも上に移動させる */
        index = sentID - 1;
        p = &(work[index]);
        while (index >= 0) {
            len1 = tmp.yomiLen;
            len2 = p->yomiLen;
            flag1 = WSENT_GETLASTFLAG(&tmp);
            flag2 = WSENT_GETLASTFLAG(p);

            if ((tmp.invalid & 0x7f) == 1) {
                len1 = 0; /*NCH_FB*/
                flag1 = 0; /*NCH_FB*/
            } else if ((p->invalid & 0x7f) == 1) {
                len2 = 0;
                flag2 = 0;
            }

            if ((len1 < len2) ||
                ((len1 == len2) && ( ((flag1 <= flag2) && (tmp.score <= p->score)) ||
                                      (flag1 >  flag2) )) ) {
                /* 落ち付き先発見 */
                *(p + 1) = tmp;
                break;
            }
            *(p + 1) = *p;
            index--; p--;
        }
        if (index < 0) {
            /* 先頭に落ち付く場合 */
            work[0] = tmp;
        }
    }
}


/**
 * N個未満の文節を持つ解析文を削除
 *
 * @param[in] x   連文節変換処理ワーク
 * @param[in] N   削除対象 文節数閾値
 *
 * @return なし
 */
static void conv_removeSent(NJC_CONV *x, NJ_INT16 N) {

    NJC_WORK_SENTENCE *p0;
    NJC_WORK_SENTENCE *p1;
    NJ_INT16 i, sentNum;


    p0 = x->sentence;
    p1 = x->sentence;
    for (i = 0, sentNum = 0; i < x->sentNum; i++, p0++) {
        if ((p0->rphrNum + p0->vphrNum) >= N) {
            if (p0 != p1) {
                /* 移動先、移動元のアドレスが異なる場合、移動 */
                *p1 = *p0;
            }
            p1++;
            sentNum++;
        }
    }
    x->sentNum = sentNum;
}


/**
 * 変換補正データの文節を持つ解析文のみを残し、それ以外を削除
 *
 * @param[in,out] work    連文節変換処理ワーク 解析文格納バッファ
 * @param[in]     num     連文節変換処理ワーク 解析文格納バッファ 格納数
 *
 * @return   変換補正データの文節を持つ解析文バッファ数
 */
static NJ_UINT16 conv_removePhrSent(NJC_WORK_SENTENCE *work, NJ_UINT16 sent_num) {
    NJC_WORK_SENTENCE *p0;        /* 解析文格納バッファ 現在参照位置            */
    NJC_WORK_SENTENCE *p1;        /* 解析文格納バッファ 保持位置の変更先位置    */
    NJ_UINT16 i, j, result_num;
    NJ_UINT8  is_valid = 0;       /* 変換補正データの文節を持つ解析文判定フラグ */


    p0 = work;
    p1 = work;
    result_num = 0;

    /* 保持領域が保持している解析文を1つずつチェック */
    for (i = 0; i < sent_num; i++, p0++) {
        is_valid = 0;
        /* 保持している文節すべてを確認 */
        for (j = 0; j < p0->wphrNum; j++) {
            if (p0->phrases[j].word.stem.info4 & NJ_FLG_WORD_STEM_TSUNAGARI) {
                /* 変換補正として取得されている解析文であれば残す */
                is_valid = 1;
                break;
            }
        }
        /* 対象の文節情報を解析結果保持領域の上位に移動させる */
        if (is_valid == 1) {
            *p1 = *p0;
            p1++;
            result_num++;
        }
    }
    return result_num;
}

/**
 * "変換補正補正用 解析文格納バッファ"を"全連文節変換用 解析文格納バッファ"に反映する。
 * 
 * @param[in]      iwnn     解析情報クラス
 * @param[in,out]  work     連文節変換処理ワーク
 * 
 * @return   連文節変換処理ワークが保持している候補数
 */
static NJ_INT16 conv_appendPhrSent(NJ_CLASS* iwnn, NJC_CONV *work) {
    NJC_WORK_SENTENCE *new_sent;    /* コピー(統合)先 */
    NJC_WORK_SENTENCE *sent;        /* コピー元       */
    NJ_UINT16          phr_cnt;     /* 最大取得候補数分(最大候補数：300) */
    NJ_INT16           ret_cnt = 0;
    NJ_UINT8           i, j, ret, is_append;


    ret = 0;
    for (phr_cnt = 0; phr_cnt < work->sentPhrNum; phr_cnt++) {
        new_sent = &(work->sentence_phr[phr_cnt]);

        /* 反映済みであれば次に移る */
        if (new_sent->invalid == 1) {
            continue;
        }

        /* 反映フラグ初期化 */
        is_append = 0;
        sent = &(work->sentence[0]);

        /* 同じ文節区切り、かつ同じ解析長の位置を特定する */
        for (i = 0; i < work->sentNum; i++, sent++) {

            /* 追加対象の文節数が、比較基準と異なる文節数だったら次を確認する */
            if (sent->rphrNum != new_sent->rphrNum) {
                continue;    /* NCH */
            }

            /* 追加対象の解析文が含むすべての文節において、比較基準とすべて同じ解析文だったら追加確定とする */
            for (j = 0; j < sent->wphrNum; j++) {
                /* 読み長が同じでない場合は追加基準ではない */
                if (RLT_GETYOMILEN(&(sent->phrases[j])) != RLT_GETYOMILEN(&(new_sent->phrases[j]))) {
                    break;
                }
            }
            /* 上記ループですべて確認済みの場合、追加確定として抜ける */
            if (j == new_sent->wphrNum) {
                is_append = 1;
                break;
            }
        }

        /* 反映フラグがONである場合 */
        if (is_append == 1) {
            work->sentence[work->sentNum] = *new_sent;
            ret = conv_replaceSentence(iwnn, work->sentence, &(work->sentNum));
            new_sent->invalid = 1;
            if (ret > 0) {
                ret_cnt++;    /* NCH */
            }
        }
    }
    return ret_cnt;
}

/**
 * 付属語解析
 *
 * @param[in]     iwnn         解析情報クラス
 * @param[in,out] x            連文節変換処理ワーク
 * @param[in]     conv_result  連文節変換処理結果保持領域
 *
 * @retval >=0 連文節変換処理ワークへ新規に追加された付属語の個数
 * @retval <0 異常
 *
 * @attention 本関数内で、sentences[*]->invalid の最上位ビットを利用している。
 */
static NJ_INT16 conv_fzkProcess(NJ_CLASS *iwnn, NJC_CONV *x,
                                NJC_SENTENCE *conv_result) {

    NJ_CURSOR cur;      /* 辞書検索カーソル */
    NJ_CHAR  *yomi_top;
    NJC_WORK_SENTENCE *sent;
    NJ_CURSOR ctmp;
    NJ_RESULT result;
    NJC_WORK_SENTENCE *new_sent;
    NJ_RESULT *phr;
    NJC_WORK_SENTENCE *p0, *p1;
    NJC_PHRASE_INFO* info;
    NJ_UINT32 dic_type;
    NJ_UINT32 flag;
    NJ_INT16 N;
    NJ_INT16 id;
    NJ_UINT16 slen;
    NJ_INT16 sslen;
    NJ_INT16 ret;       /* 戻り値 */
    NJ_INT16 k;
    NJ_UINT16 i, ylen;
    NJ_INT16 ret_count;     /* 追加した付属語個数 */
    NJ_UINT16 tmpYomiLen;
    NJ_UINT16 tmpReprLen;
    NJ_INT16 sentNum;
    NJ_INT16 sentCnt;
    NJ_INT16 len;
    NJ_UINT8 exit_flag;
    NJ_UINT8 yomiLenLimit, yomiLenWork;


    p0 = x->sentence;
    for (sentCnt = 0 ; sentCnt < x->sentNum ; sentCnt++, p0++) {
        p0->invalid &= 0x7f;
    }

    /* 読み長が短かい順に処理する */
    ret_count = 0;
    N = 0;

    /*
     * 辞書検索カーソル 検索条件(読み以外)設定
     */
    njd_init_search_condition(&(cur.cond));
    cur.cond.operation = (iwnn->njc_mode != NJC_MODE_MORPHO) ? NJ_CUR_OP_COMP : NJ_CUR_OP_REV;
    cur.cond.mode = NJ_CUR_MODE_FREQ;
    cur.cond.ds = &x->fds;
    cur.cond.hinsi.foreSize = x->hinsi.fcnt;
    cur.cond.hinsi.foreFlag = 1;

    while ((sslen = conv_getShortestLen(x->sentence, &(x->sentNum), N, &id)) >= 0) {

        slen = (NJ_UINT16)sslen;
        yomi_top = &(x->pyomi[slen]);

        /* その直後で付属語を検索する */
        i = slen;
        i += NJ_CHAR_LEN(&(x->pyomi[i]));
        for ( ; i <= (x->restYomiLen + conv_result->yomiLen); i += NJ_CHAR_LEN(&(x->pyomi[i]))) {

            /* 辞書検索カーソル 検索条件(読み)設定 */
            cur.cond.yomi = yomi_top;
            ylen = i - slen;
            cur.cond.ylen = ylen;

            /*
             * 単語検索 実行
             */
            ret = njd_search_word(iwnn, &cur, 1, &exit_flag);
            if (ret == 0) {
                /* 候補が無い */
                if (exit_flag == 1) {
                    /* 前方一致候補も存在しないので      */
                    /* これ以上検索しても意味なし        */
                    break;
                }
                continue;
            } else if (ret < 0) {
                /* 単語検索処理で異常発生 */
                return ret;
            }

            /* N番目の最短読み長の文についてループ */
            for (k = id; k < x->sentNum; k++) {

                sent = &(x->sentence[k]);
                if (sent->yomiLen != slen) {
                    /* N番目の最短読み長でない */
                    break;
                }

                /* 解析不能と判断された解析文はスキップする */
                if (x->sentence[k].invalid & 0x7f) {
                    continue;
                    /*
                     * 解析可能であっても、確定文節候補長＋解析候補長が、最大出力候補長
                     * である場合は、解析不能とする
                     */
                } else {
                    if (REPR_LEN_EXCEED(iwnn->njc_mode, x, conv_result->yomiLen,
                                        x->sentence[k].reprLen, x->sentence[k].yomiLen)) {
                        x->sentence[k].invalid = (x->sentence[k].invalid & 0x7f) | 0x01; /*NCH_FB*/
                        /* 出力長上限到達フラグを立てる */
                        CNV_SET_OVERRUN(x, 1); /*NCH_FB*/
                        continue; /*NCH_FB*/
                    }
                }

                if ((WSENT_GETLASTFLAG(sent) & NJC_WS_FLAG_ASSUME_TWO_PHRASES) != 0) {
                    continue;
                }

                /* 全辞書検索一致語についてループ */
                ctmp = cur;
                /* 検索条件に品詞を追加してnjd_get_word()する */
                ctmp.cond.hinsi.fore = sent->connect;
                ctmp.cond.hinsi.foreSize = x->hinsi.fcnt;
                ctmp.cond.hinsi.foreFlag = 0;
                while ((ret = njd_get_word(iwnn, &ctmp, &result, 1)) > 0) {

                    if (!CONNECT_R(sent->connect, NJ_GET_FPOS_FROM_STEM(&result.word))) {
                        /* 繋がらければ無視*/
                        continue;
                    }

                    if (sent->wphrNum > 1 && RLT_GETYOMILEN(&(sent->phrases[sent->wphrNum-1])) == 0 &&
                        (WSENT_GETFLAG(sent,sent->wphrNum-2) & NJC_WS_FLAG_ASSUME_TWO_PHRASES) != 0 ) {

                        if ((WSENT_GETFLAG(sent,sent->wphrNum-2) & NJC_WS_FLAG_DIVIDE_FOR_WORD) != 0) {
                            if (!(WSENT_GETINFO_HANDLE(sent,sent->wphrNum-2) == result.word.stem.loc.handle &&
                                  WSENT_GETINFO_ID(sent,sent->wphrNum-2) == WORD_GET_ID(&result.word))) {
                            /* 最後尾の１つ手前の文節に品詞指定があれば、それ品詞以外の単語は繋がらないようにする */
                                continue;
                            }
                        } else {
                            if (WSENT_GETINFO_LPOS(sent,sent->wphrNum-2) != NJ_GET_FPOS_FROM_STEM(&result.word)) {
                            /* 最後尾の１つ手前の文節に品詞指定があれば、それ品詞以外の単語は繋がらないようにする */
                                continue;
                            }
                        }
                    }


                    /* 追加文を作成 */
                    new_sent = &(x->sentence[x->sentNum]);
                    *new_sent = *sent;

                    if ((new_sent->wphrNum > 0) &&
                        (NJ_GET_YLEN_FROM_STEM_EXT(&(new_sent->phrases[new_sent->wphrNum-1].word)) != 0) &&
                        ((NJ_GET_FREQ_FROM_STEM(&result.word) < 0) ||
                         (new_sent->connect_ext != NULL && ((GET_CONNECT_EXT_R(new_sent->connect_ext, NJ_GET_FPOS_FROM_STEM(&result.word)) & 0x01) != 0))) ) {

                        /* 文節分割後の連結に必要な情報をフラグに設定する */
                        flag = NJC_WS_FLAG_ASSUME_TWO_PHRASES;

                        phr = &(new_sent->phrases[new_sent->wphrNum-1]);
                        if (!RLT_HASFZK(phr)) {
                            WSENT_SETINFO_LASTRPOS(new_sent, NJ_GET_BPOS_FROM_STEM(&phr->word));
                        } else {
                            WSENT_SETINFO_LASTRPOS(new_sent, NJ_GET_BPOS_FROM_FZK(&phr->word));
                        }

                        if ((NJ_GET_FREQ_FROM_STEM(&result.word) < 0)) {
                            /* 単語での分割なので、接続側の単語情報を保持する */
                            flag |= NJC_WS_FLAG_DIVIDE_FOR_WORD;
                            WSENT_SETINFO_LASTWORD(new_sent, result.word.stem.loc.handle, WORD_GET_ID(&result.word));
                        } else {
                            /* 品詞接続での分割なので、接続側の前品詞情報を保持する */
                            WSENT_SETINFO_LASTLPOS(new_sent, NJ_GET_FPOS_FROM_STEM(&result.word));
                        }

                        WSENT_SETLASTFLAG(new_sent, flag);
                    } else {

                        if ((phr = wsent_popPhrase(iwnn, x, new_sent, &info)) == NULL) {
                            continue; /*NCH*/
                        }

                        /* 文節情報を変更 */
                        if (!RLT_HASFZK(phr)) {
                            NJ_SET_FPOS_TO_FZK(&phr->word, NJ_GET_FPOS_FROM_STEM(&result.word));
                        }
                        NJ_SET_YLEN_TO_FZK(&phr->word, (NJ_GET_YLEN_FROM_FZK(&phr->word) + ylen));
                        NJ_SET_KLEN_TO_FZK(&phr->word, (NJ_GET_KLEN_FROM_FZK(&phr->word) + ylen));
                        NJ_SET_BPOS_TO_FZK(&phr->word, NJ_GET_BPOS_FROM_STEM(&result.word));
                        if (NJ_GET_FREQ_FROM_FZK(&phr->word) < NJ_GET_FREQ_FROM_STEM(&result.word)) {
                            NJ_SET_FREQ_TO_FZK(&phr->word, (NJ_GET_FREQ_FROM_STEM(&result.word)));
                        }

                        dic_type = NJ_GET_DIC_TYPE_EX(result.word.stem.loc.type, result.word.stem.loc.handle);
                        if (dic_type == NJ_DIC_TYPE_FZK) {
                            /* 該当候補データの情報を取得する */
                            len = njd_b_get_candidate_size(&result.word);
                            if (len != 0) {
                                /* 読み = 表記でない */
                                if (phr->word.fzk.loc.conv_len != 0) {
                                    continue;
                                }
                                NJ_SET_KLEN_TO_FZK(&phr->word, (NJ_GET_KLEN_FROM_FZK(&phr->word) - ylen + len));
                                phr->word.fzk.loc.handle = result.word.stem.loc.handle;
                                phr->word.fzk.loc.current = result.word.stem.loc.current;
                                phr->word.fzk.loc.top = result.word.stem.loc.top;
                                phr->word.fzk.loc.conv_pos = slen - new_sent->yomiLen;
                                phr->word.fzk.loc.conv_len = ylen;
                            }
                        }

                        if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                            tmpReprLen = RLT_GETYOMILEN(phr);
                            tmpYomiLen = RLT_GETREPRLEN(phr);
                        } else {
                            tmpReprLen = RLT_GETREPRLEN(phr);
                            tmpYomiLen = RLT_GETYOMILEN(phr);
                        }

                        if (REPR_LEN_EXCEED(iwnn->njc_mode, x, conv_result->yomiLen, 
                                            (new_sent->reprLen + tmpReprLen), 
                                            (new_sent->yomiLen + tmpYomiLen))) {
                            /* 最大出力表記文字列長を超えた */
                            /* 出力長上限到達フラグを立てる */
                            CNV_SET_OVERRUN(x, 1);
                            continue;
                        }

                        /* 候補フィルタリング                           */
                        /* 付属語解析のため候補フィルタリングは行わない */
                        /* 文節情報が解析文に追加できない場合はスキップ */
                        if (wsent_pushPhrase(iwnn, x, new_sent, phr, info) == 0) {
                            continue; /*NCH*/
                        }
                    }

                    /*
                     * 追加した文節情報であることを示すフラグを立てる
                     * 新規追加でなければ conv_replaceSentence( ) の中でフラグが落とされる
                     */
                    new_sent->invalid |= 0x80;


                    /* 文配列への組み込み */
                    if (conv_replaceSentence(iwnn, x->sentence, &(x->sentNum)) > 0) {
                        /* 新規追加の場合
                         * 追加されたときは，長さが元よりも大きくなる．
                         * したがって，ソート時に必ず上に移動する．
                         * そのぶん，k, id をずらす
                         */
                        id++;
                        ret_count++;
                        if (++k >= x->sentNum) {
                            /*
                             * 解析バッファをすべて処理した場合は
                             * 自立語解析処理を完了する。
                             */
                            break; /*NCH*/
                        }
                        sent = &(x->sentence[k]);
                    }
                }
                if (ret < 0) {
                    /* 単語取得処理で異常発生 */
                    return ret; /*NCH_FB*/
                }
            }
        }

        N++; /* 次に長い読みを持つ文候補に対して、付属語解析を行う */
    }

    p0 = x->sentence;
    p1 = x->sentence;

    sent = &(x->sentence[0]);
    if (sent->wphrNum <= 0) {
        /* 例外時のエラーチェック追加 */
        return (-1); /* NCH */
    }
    yomiLenLimit = NJ_GET_YLEN_FROM_STEM_EXT(&(sent->phrases[sent->wphrNum - 1].word)) +
        NJ_GET_YLEN_FROM_FZK(&(sent->phrases[sent->wphrNum - 1].word));
    yomiLenLimit /= NJC_CUTOFF_LENGTH_THRESHOLD;

    for (sentCnt = 0, sentNum = 0; sentCnt < x->sentNum; sentCnt++, p0++) {
        yomiLenWork = NJ_GET_YLEN_FROM_STEM_EXT(&(p0->phrases[p0->wphrNum - 1].word)) +
            NJ_GET_YLEN_FROM_FZK(&(p0->phrases[p0->wphrNum - 1].word));

        if ((sent->wphrNum < p0->wphrNum) ||
            ((NJ_GET_TYPE_FROM_STEM(&(p0->phrases[p0->wphrNum - 1].word)) != NJ_TYPE_UNDEFINE) &&
             (NJ_GET_YLEN_FROM_FZK(&(p0->phrases[p0->wphrNum - 1].word)) == 0)) ||
            (yomiLenWork == 0) || 
            (yomiLenWork >= yomiLenLimit)) {
            if (p0 != p1) {
                /* 移動先、移動元のアドレスが異なる場合、移動 */
                *p1 = *p0;
            }
            p1++;
            sentNum++;
        } else {
            /*
             * この関数内で追加された文節が削除対象となる場合、ret_count を減算する
             */
            if (p0->invalid & 0x80) {
                ret_count--;
            }
        }
    }
    x->sentNum = sentNum;

    if (x->sentNum <= 0) {
        /* 例外時のエラーチェック追加 */
        return (-1); /* NCH */
    }

    /*
     * ret_count 引き落としフラグを落とす（他の処理に悪影響を与えないよう）
     */
    p0 = x->sentence;
    for (sentCnt = 0 ; sentCnt < x->sentNum ; sentCnt++, p0++ ) {
        p0->invalid &= 0x7f;
    }

    /*
     * 初回の自立語解析で追加された長さ０の擬似候補が
     * あれば、削除する
     */
    if (x->sentence[x->sentNum - 1].yomiLen == 0) {
        x->sentNum--;
    }


    return ret_count;
}


/**
 * N番目に短かい文を取得する
 *
 * @param[in]     work        連文節変換処理ワーク 解析文格納バッファ
 * @param[in]     sent_num    連文節変換処理ワーク 解析文格納バッファ 格納数
 * @param[in]     N           N番目に短かい文節の読み長を求める
 * @param[out]    topID       N番目に短かい文の先頭ID
 *
 * @return N番目に短かい文の読み長
 */
static NJ_INT16 conv_getShortestLen(NJC_WORK_SENTENCE *work, NJ_INT16 *sent_num, NJ_INT16 N, NJ_INT16 *topID) {
    NJ_INT16 len;


    if ((*sent_num) <= 0) {
        /* 文節がなければ 0 を返す */
        *topID = 0;  /*NCH_FB*/
        return 0; /*NCH_FB*/
    }

    *topID = (*sent_num) - 1;
    len = work[*topID].yomiLen;

    while (N >= 0) {
        while ((*topID >= 0) && (work[*topID].yomiLen == (NJ_UINT16)len)) {
            (*topID)--;
        }

        if (*topID < 0) {
            /* 先頭まで来たとき
             *
             * N == 0 の場合は，*topID(==0) が先頭．
             * それ以外のときは，0 番目を超えた場合なので，
             * 負数を返す．
             */
            *topID = 0;
            return (N == 0)? len : -1;
        }

        len = work[*topID].yomiLen;
        N--;
    }

    /* この時点で，*topID は N番目に短かい文の(先頭ID-1)を指す */
    (*topID)++;
    len = work[*topID].yomiLen;

    return len;
}


/**
 * 自立語に擬似候補を設定する
 *
 * @param[in]     iwnn    解析情報クラス
 * @param[in,out] x         連文節変換処理ワーク
 * @param[in]     result    連文節変換処理結果保持領域
 * @param[in]     first     0: 候補長１文字の擬似候補文節を作成
 *                          1: 上記を作成しない
 *
 * @return 追加した擬似候補文節数
 */
static NJ_INT16 conv_gijiProcess(NJ_CLASS *iwnn, NJC_CONV *x, NJC_SENTENCE *result,
                                 NJ_UINT8 first) {

    NJ_CHAR  *yomi_top;
    NJC_WORK_SENTENCE *new_sent;
    NJ_RESULT phr, *pp;
    NJC_WORK_SENTENCE *p0;
    NJC_WORK_SENTENCE *p1;
    NJ_INT16 id;
    NJ_UINT16 slen;
    NJ_UINT16 ylen;
    NJ_UINT16 ret;
    NJ_INT16 sentNum;
    NJ_UINT16 tmpReprLen;


    ret = 0;
    for (id = 0; id <= x->sentNum; id++) {
        if (id == x->sentNum) {
            slen = 0;
            yomi_top = &(x->pyomi[result->yomiLen]);
            /* 擬似候補を追加する際に利用するため、該当領域をクリアしておく */
            wsent_init(&(x->sentence[id]));
        } else {
            slen = x->sentence[id].yomiLen;
            yomi_top = &(x->pyomi[slen]);
        }

        /* 無効な解析文は処理しない */
        if (x->sentence[id].invalid == 1) {
            continue;
        }

        /* 候補長１文字の擬似候補文節を作成しない */
        if ((slen == 0) && first) {
            continue;
        }
        /* 既に全ての読みを解析しているsentenceの場合 */
        if ((slen - result->yomiLen) == x->restYomiLen) {
            if ((x->sentence[id].rphrNum + x->sentence[id].vphrNum) <= 1) {
                x->sentence[id].vphrNum++; /*NCH_FB*/
            }
            continue;
        }

        /* 2byte文字の場合は，途中で区切らないようにする */
        ylen = NJ_CHAR_LEN(yomi_top);

        /* 擬似文節の追加 */
        if (slen == 0) {
            new_sent = &(x->sentence[x->sentNum]);
            wsent_init(new_sent);
            rlt_setHiraGiji(&phr, ylen, x->hinsi.f_giji, x->hinsi.r_giji);
            phr.word.yomi = yomi_top;
            if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                tmpReprLen = RLT_GETYOMILEN(&phr);
            } else {
                tmpReprLen = RLT_GETREPRLEN(&phr);
            }

            if ((result->reprLen + new_sent->reprLen + tmpReprLen) > x->maxRltLen) {
                /* 最大出力表記文字列長を超えた */
                /* 出力長上限到達フラグを立てる */
                CNV_SET_OVERRUN(x, 1); /*NCH_FB*/
                continue; /*NCH_FB*/
            }

            if (result->phrNum < (iwnn->option_data.max_work_phrase - 1)) {
                nj_memcpy((NJ_UINT8*)new_sent->phrases, (NJ_UINT8*)result->phrases, (sizeof(NJ_RESULT) * result->phrNum));
                new_sent->wphrNum = (NJ_UINT8)result->phrNum;
            }
            new_sent->rphrNum = (NJ_UINT8)result->phrNum;
            new_sent->reprLen = result->reprLen;
            new_sent->yomiLen = result->yomiLen;

            /* 候補フィルタリング */
            if (wsent_pushPhrase(iwnn, x, new_sent, &phr, NULL) == 0) {
                /* 登録できない場合は、次解析文の処理へ */
                continue; /*NCH*/
            }
        } else {
            new_sent = &(x->sentence[x->sentNum]);
            *new_sent = x->sentence[id];

            if (WSENT_GETLASTPOS(new_sent) == x->hinsi.r_giji) {
                /*
                 * 直前の文節も擬似文節の場合、直前の文節を伸ばす
                 * ※擬似文節は 読み長 == 表記長 であることが前提
                 */
                pp = wsent_popPhrase(iwnn, x, new_sent, NULL);
                if (pp == NULL) {
                    return NJ_SET_ERR_VAL(NJ_FUNC_CONV_GIJIPROCESS, NJ_ERR_INVALID_RESULT); /*NCH*/
                }
                if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                    tmpReprLen = RLT_GETYOMILEN(pp);
                } else {
                    tmpReprLen = RLT_GETREPRLEN(pp);
                }

                if ((new_sent->reprLen + tmpReprLen + ylen) > x->maxRltLen) {
                    /* 最大出力表記文字列長を超えた */
                    /* 出力長上限到達フラグを立てる */
                    CNV_SET_OVERRUN(x, 1);
                    continue;
                }
                /*
                 * 付属語が無く、自立語のタイプがNJ_TYPE_HIRAGANA(ひらがな)で
                 * あれば、連文節処理中に発生した擬似候補である。
                 */
                if ((RLT_HASFZK(pp) == 0) && (pp->word.stem.type == NJ_TYPE_HIRAGANA) &&
                    (pp->word.stem.loc.handle == NULL)) {
                    yomi_top = pp->word.yomi; /* 前回の読み先頭アドレス保存 */
                    rlt_setHiraGiji(pp, (NJ_UINT16)(ylen + RLT_GETYOMILEN(pp)), x->hinsi.f_giji, x->hinsi.r_giji);
                    pp->word.yomi = yomi_top;
                    /*
                     * 作成もとの擬似文節は不要(次回以降の解析に必要がない)なので
                     * 解析対象外の解析文とする。
                     */
                    x->sentence[id].invalid = 2;
                }
                /* 候補フィルタリング */
                if (wsent_pushPhrase(iwnn, x, new_sent, pp, NULL) == 0) {
                    /* 登録できない場合は、次解析文の処理へ */
                    continue; /*NCH*/
                }

                /* 
                 * 最高評価文に擬似候補を繋げた場合、
                 * 最後に取得する候補長１文字の擬似候補文節は不要のため、
                 * フラグを立てておく
                 */
                if (id == 0) {
                    first = 1;
                }
            }

            /*
             * 既存の擬似文節に擬似文字追加が行われていない時
             */
            if (x->sentence[id].invalid == 0) {
                /* 終端ベクトルチェックを行う */
                if (!CONNECT_R_PHRASE_END(iwnn->njc_mode, x->sentence[id].connect, x->hinsi)) {
                    /* 前文節が終止形でない場合、擬似候補の追加は行わない */
                    continue;
                }
                rlt_setHiraGiji(&phr, ylen, x->hinsi.f_giji, x->hinsi.r_giji);
                phr.word.yomi = yomi_top;
                if (iwnn->njc_mode == NJC_MODE_MORPHO) {
                    tmpReprLen = RLT_GETYOMILEN(&phr);
                } else {
                    tmpReprLen = RLT_GETREPRLEN(&phr);
                }

                if ((new_sent->reprLen + tmpReprLen) > x->maxRltLen) {
                    /* 最大出力表記文字列長を超えた */
                    /* 出力長上限到達フラグを立てる */
                    CNV_SET_OVERRUN(x, 1);
                    continue;
                }
                /* 候補フィルタリング */
                if (wsent_pushPhrase(iwnn, x, new_sent, &phr, NULL) == 0) {
                    /* 登録できない場合は、次解析文の処理へ */
                    continue;
                }
            }
        }

        /* 文配列への組み込み */
        if (conv_replaceSentence(iwnn, x->sentence, &(x->sentNum)) > 0) {
            id++;
            ret++;
        }
    }

    /*
     * 擬似候補作成中に作成された解析不要文を削除する
     */
    p0 = x->sentence;
    p1 = x->sentence;
    for (id = sentNum = 0; id < x->sentNum; id++, p0++) {
        if (p0->invalid != 2) {
            if (p0 != p1) {
                /* 移動先、移動元のアドレスが異なる場合、移動 */
                *p1 = *p0;
            }
            p1++;
            sentNum++;
        }
    }
    x->sentNum = sentNum;

    /* 最大評価文の文節数以下の文節を持つ文情報を削除する */
    conv_removeSent(x, (NJ_INT16)(x->sentence[0].rphrNum + x->sentence[0].vphrNum));


    return ret;
}


/**
 * 擬似候補情報に設定(初期化)する
 *
 * @param[in] r      文節情報
 * @param[in] len    擬似候補長
 * @param[in] f_giji 擬似品詞 前品詞番号
 * @param[in] r_giji 擬似品詞 後品詞番号
 *
 * @return なし
 */
static void rlt_setHiraGiji(NJ_RESULT *r, NJ_UINT16 len, NJ_UINT16 f_giji,
                            NJ_UINT16 r_giji) {


    rlt_init(r);
    r->operation_id = (NJ_OP_CONVERT | NJ_FUNC_SEARCH | NJ_DIC_GIJI | NJ_TYPE_GIJI_BIT);
    NJ_SET_YLEN_TO_STEM(&r->word, len);
    NJ_SET_KLEN_TO_STEM(&r->word, len);
    NJ_SET_FPOS_TO_STEM(&r->word, f_giji);
    NJ_SET_BPOS_TO_STEM(&r->word, r_giji);
    NJ_SET_FREQ_TO_STEM(&r->word, GIJI_GETSCORE(len));
    NJ_SET_TYPE_TO_STEM(&r->word, NJ_TYPE_HIRAGANA);
    NJ_SET_INPUT_LEN_TO_STEM(&r->word, (NJ_UINT8) len);
}


/**
 * 先頭の1文節を削除する
 *
 * 一つしか文節を含まない場合は、何もしない。
 *
 * @param[in] iwnn 解析情報クラス
 * @param[in] ws     作業用文情報保持領域
 *
 * @return なし
 */
static void wsent_reducePhrases(NJ_CLASS *iwnn, NJC_WORK_SENTENCE *ws) {

    NJ_RESULT *phr;
    NJC_PHRASE_INFO *info;
    NJ_UINT8 i;


    /* 文節数の設定 */
    ws->wphrNum--;
    ws->vphrNum = 0;

    for (i = 0; i < ws->wphrNum; i++) {
        phr = &(ws->phrases[i + 1]);
        info = &(ws->info[i + 1]);

        /* 文節をひとつ前にずらす */
        ws->phrases[i] = *phr;
        ws->info[i] = *info;
    }

    /* 情報を初期化 */
    rlt_init(&(ws->phrases[ws->wphrNum]));
    info_init(&(ws->info[ws->wphrNum]));


}


/**
 * 変換時の候補頻度取得
 *
 * @param[in]  iwnn          解析情報クラス
 * @param[in]  result        候補
 * @param[in]  prev_result   前文節候補
 *
 * @return    頻度値
 */
static NJ_INT32 conv_getScore(NJ_CLASS *iwnn, NJ_RESULT *result, NJ_RESULT *prev_result) {
    NJ_VOID *tmp_phase1_filter;
    NJ_VOID *tmp_phase2_filter;
    NJ_VOID *tmp_phase3_filter;
    NJ_CURSOR cursor;
    NJ_RESULT tmp_result;
    NJ_CHAR buf[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
    NJ_CHAR connection[(NJ_MAX_CHAR_LEN * 2) + NJ_TERM_LEN];
    NJ_INT32 freq;
    NJ_UINT16 len;
    NJ_INT16 ret;
    NJ_UINT8 dummy;


    if ((iwnn == NULL) || (prev_result == NULL) ||
        (iwnn->option_data.connection_dic_data == NULL)) {
        return (NJ_GET_FREQ_FROM_STEM(&(result->word)) + NJC_PHRASE_COST);
    }

    connection[0] = NJ_CHAR_NUL;
    buf[0] = NJ_CHAR_NUL;

    /* 前文節表記の末尾を取得 */
    ret = njd_get_candidate(iwnn, prev_result, buf, sizeof(buf));
    if (ret < 0) {
        return ret;
    }
    len = nj_strlen(buf);

    if ((len >= NJ_MAX_CHAR_LEN) &&
        (NJ_CHAR_LEN(&buf[len - NJ_MAX_CHAR_LEN]) == NJ_MAX_CHAR_LEN)) {
        nj_strcpy(connection, &buf[len - NJ_MAX_CHAR_LEN]);
        len = NJ_MAX_CHAR_LEN;
    } else {
        nj_strcpy(connection, &buf[len - 1]);
        len = 1;
    }

    /* 文節表記の先頭を取得 */
    ret = njd_get_candidate(iwnn, result, buf, sizeof(buf));
    if (ret < 0) {
        return ret;
    }
    if (NJ_CHAR_LEN(buf) == NJ_MAX_CHAR_LEN) {
        nj_strncpy(&connection[len], buf, NJ_MAX_CHAR_LEN);
        connection[len + NJ_MAX_CHAR_LEN] = NJ_CHAR_NUL;
        len += NJ_MAX_CHAR_LEN;
    } else {
        nj_strncpy(&connection[len], buf, 1);
        connection[len + 1] = NJ_CHAR_NUL;
        len++;
    }

    njd_init_search_condition(&(cursor.cond));
    cursor.cond.ds = (NJ_DIC_SET*)iwnn->option_data.connection_dic_data;
    cursor.cond.yomi = connection;
    cursor.cond.ylen = len;
    cursor.cond.operation = NJ_CUR_OP_COMP;
    cursor.cond.mode = NJ_CUR_MODE_FREQ;

    /* フィルターを退避 */
    tmp_phase1_filter = iwnn->option_data.phase1_filter;
    tmp_phase2_filter = iwnn->option_data.phase2_filter;
    tmp_phase3_filter = iwnn->option_data.phase3_filter;

    /* フィルタリングを一時停止 */
    iwnn->option_data.phase1_filter = NULL;
    iwnn->option_data.phase2_filter = NULL;
    iwnn->option_data.phase3_filter = NULL;
    /* 文字繋がり頻度辞書検索 */
    ret = njd_search_word(iwnn, &cursor, 0, &dummy);
    /* フィルタリングを再開 */
    iwnn->option_data.phase1_filter = tmp_phase1_filter;
    iwnn->option_data.phase2_filter = tmp_phase2_filter;
    iwnn->option_data.phase3_filter = tmp_phase3_filter;
    if (ret < 0) {
        return ret;
    } else if (ret == 0) {
        return (NJ_GET_FREQ_FROM_STEM(&(result->word)) + NJC_PHRASE_COST);
    }

    /* フィルタリングを一時停止 */
    iwnn->option_data.phase1_filter = NULL;
    iwnn->option_data.phase2_filter = NULL;
    iwnn->option_data.phase3_filter = NULL;
    ret = njd_get_word(iwnn, &cursor, &tmp_result, 0);
    /* フィルタリングを再開 */
    iwnn->option_data.phase1_filter = tmp_phase1_filter;
    iwnn->option_data.phase2_filter = tmp_phase2_filter;
    iwnn->option_data.phase3_filter = tmp_phase3_filter;
    if (ret <= 0) {
        return ret;
    }

    /* 文字繋がり頻度取得 */
    freq = (NJ_GET_FREQ_FROM_STEM(&(tmp_result.word)) +
            NJ_GET_FREQ_FROM_STEM(&(result->word)) + NJC_PHRASE_COST);

    return freq;
}

/**
 * 変換時の候補頻度取得(属性データ)
 *
 * @param[in]  iwnn          解析情報クラス
 * @param[in]  result        候補
 * @param[in]  prev_result   前文節候補
 *
 * @return    頻度値
 */
static NJ_INT32 conv_getScore_from_attr(NJ_CLASS *iwnn, NJ_RESULT *result, NJ_RESULT *prev_result) {
    NJ_UINT8  *p_attr;
    NJ_UINT32 attr[NJ_MAX_ATTR_SIZE];
    NJ_INT32  freq;
    NJ_UINT16 prev_attr_16;
    NJ_UINT16 attr_16;

    if ((iwnn == NULL) || (prev_result == NULL) ||
        (iwnn->option_data.category_connection_data == NULL)) {
        return (NJ_GET_FREQ_FROM_STEM(&(result->word)) + NJC_PHRASE_COST);
    }

    /* 前文節候補のカテゴリ番号取得 */
    nj_memcpy((NJ_UINT8*)attr, (NJ_UINT8*)(prev_result->word.stem.loc.attr), sizeof(attr));
    p_attr = (NJ_UINT8*)attr;
    p_attr += CAT_POS_RESERVED_DAILY;
    prev_attr_16 = ATTR_PRIORITY_RESERVED_DAILY(p_attr);

    /* 候補のカテゴリ番号取得 */
    nj_memcpy((NJ_UINT8*)attr, (NJ_UINT8*)(result->word.stem.loc.attr), sizeof(attr));
    p_attr = (NJ_UINT8*)attr;
    p_attr += CAT_POS_RESERVED_DAILY;
    attr_16 = ATTR_PRIORITY_RESERVED_DAILY(p_attr);

    if (njd_is_match_reserved_daily(iwnn->option_data.category_connection_data, prev_attr_16, attr_16) == 0) {
        /* カテゴリ接続関係なし */
        return (NJ_GET_FREQ_FROM_STEM(&(result->word)) + NJC_PHRASE_COST);
    }

    /* 頻度取得 */
    freq = (NJ_GET_FREQ_FROM_STEM(&(result->word)) + NJC_PHRASE_COST + NJC_ATTR_COST);

    return freq;
}

/**
 * 全候補取得時の候補頻度取得
 *
 * @param[in]  result   候補
 *
 * @return              頻度値
 */
static NJ_INT32 cand_getScore(NJ_RESULT* result) {
    NJ_INT32    freq_stem_fzk;


    freq_stem_fzk = NJ_GET_FREQ_FROM_FZK(&(result->word));

    if (freq_stem_fzk >= 0) {
        freq_stem_fzk = NJ_GET_FREQ_FROM_STEM(&(result->word));
    } else {
        freq_stem_fzk += NJ_GET_FREQ_FROM_STEM(&(result->word));

        if (freq_stem_fzk < NJ_MIN_FREQ_WITH_UNDER_BIAS) {
            freq_stem_fzk = NJ_MIN_FREQ_WITH_UNDER_BIAS;
        } else if (freq_stem_fzk > NJ_MAX_FREQ_WITH_UNDER_BIAS) {
            freq_stem_fzk = NJ_MAX_FREQ_WITH_UNDER_BIAS;
        }
    }
    return freq_stem_fzk + NJC_PHRASE_COST;
}


/**
 * 全候補取得処理（１候補の解析が完了次第結果を返す）
 *
 * @param[in]  iwnn   解析情報クラス
 * @param[in]  dics     変換で利用対象となる辞書セット
 * @param[in]  target   njx_convで返された処理結果内で、全候補取得を対象とする
 *                      文節位置の処理結果
 * @param[out] result   全候補結果格納バッファ
 *                      １候補分の領域を呼出元で用意すること
 *
 * @retval >=0 全候補の候補数（０：候補なし）
 * @retval <0  異常終了
 */
NJ_INT16 njc_zenkouho1(NJ_CLASS *iwnn, NJ_DIC_SET *dics, NJ_RESULT *target,
                       NJ_RESULT *result) {

    NJC_CANDIDATE *cbuf;
    NJ_ANALYZE_ENV *env;
    NJ_UINT16 cache_mode;
    NJ_INT16 ret;


    /*
     * 引数チェック
     */
    if (dics == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_ZENKOUHO1, NJ_ERR_PARAM_DIC_NULL); /*NCH_FB*/
    }
    if (result == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_ZENKOUHO1, NJ_ERR_PARAM_RESULT_NULL); /*NCH_FB*/
    }

    cbuf = &(iwnn->buf_cand);

    if (target == NULL) {
        /*
         * 次候補取得
         */
        ret = cand_getCandidate(iwnn, cbuf, result);    /* 全候補取得処理継続   */
    } else {
        env = &(iwnn->environment);

        if (dics->mode != NJ_CACHE_MODE_NONE) {
            if (((env->type == NJ_ANALYZE_COMPLETE) && (env->option.mode & NJ_CORRECT_ZEN_ON)) ||
                ((env->type == NJ_ANALYZE_COMPLETE_HEAD) && (env->option.mode & NJ_CORRECT_HEAD_CONV_ON))) {
                cache_mode = NJ_CACHE_MODE_CORRECT;
            } else {
                cache_mode = NJ_CACHE_MODE_VALID;
            }
        } else {
            cache_mode = NJ_CACHE_MODE_NONE;
        }

        if ((dics->mode == NJ_CACHE_MODE_NONE) ||
            ((dics->mode != NJ_CACHE_MODE_NONE) && (env->type != NJ_ANALYZE_COMPLETE_CORRECT))) {
            /*
             * 新規で全候補を取得する
             */
            cand_init(iwnn, cbuf);          /* ワ－クバッファ初期化 */
            cbuf->cond.ds = dics;           /* 検索対象辞書セット設定       */
            cbuf->yomi = target->word.yomi; /* 検索対象読み文字列先頭アドレス設定 */
            cbuf->yomiLen = RLT_GETYOMILEN(target); /* 検索対象読み文字配列長設定 */
            cbuf->cond.top_set = 0;         /* 先頭候補指定フラグOFF        */
            cbuf->cond.ds->mode = cache_mode; /* キャッシュ検索モード設定 */
        }
        ret = cand_getCandidate(iwnn, cbuf, result);    /* 全候補取得処理実行   */
    }

    if (ret < 0) {                      /* 異常処理発生         */
        return ret;                     /* 返された異常値でリタ－ン */
    }

    return ret; /* 1: 候補あり、0: 候補なし */
}


/**
 * 全候補取得処理（全ての解析を行う）
 *
 * @param[in]  iwnn        解析情報クラス
 * @param[in]  target        njx_conv処理結果内の、全候補取得対象文節位置の処理結果
 * @param[in]  candidate_no  全候補 候補番号(0 origin)
 * @param[out] result        全候補結果格納バッファ
 *                           １候補分の領域を呼出元で用意すること
 * @param[in]  top_set       0: targetを全候補リストの先頭に追加しない
 *                           1: targetを全候補リストの先頭に追加する
 *
 * @retval >=0  全候補の候補数（０：候補なし）
 * @retval <0   異常終了
 */
NJ_INT16 njc_zenkouho(NJ_CLASS *iwnn, NJ_RESULT *target,
                      NJ_UINT16 candidate_no, NJ_RESULT *result, 
                      NJ_UINT8 top_set) {

    NJC_CANDIDATE *cbuf;
    NJ_UINT16 ylen;
    NJ_INT16 ret;


    /*
     * 引数チェック
     */
    if (iwnn == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_ZENKOUHO, NJ_ERR_PARAM_ENV_NULL); /*NCH_FB*/
    }
    if (result == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_ZENKOUHO, NJ_ERR_PARAM_RESULT_NULL);
    }

    cbuf = &(iwnn->buf_cand);

    if (target != NULL) {
        /*
         * 同読みでの全候補リストが存在した場合でも、辞書を変えて
         * 引き直すことが想定される為、全候補を取得し直す
         */
        cand_init(iwnn, cbuf);
        cbuf->cond.ds = &(iwnn->dic_set);
        ylen = RLT_GETYOMILEN(target);
        cbuf->yomi = target->word.yomi;
        cbuf->yomiLen = ylen;
        if (top_set == 1) {
            cbuf->cond.top_set = 1;
            cbuf->cond.target = target;
        }
        ret = cand_getCandidate(iwnn, cbuf, NULL);
        if (ret < 0) {
            return ret;
        }
    }

    if (candidate_no >= cbuf->phrNum) {
        /* 指定された候補番号が範囲外 */
        return 0;
    }

    *result = cbuf->phrases[candidate_no];

    return cbuf->phrNum;
}


/**
 * 全候補処理結果保持領域 初期化
 *
 * @param[in]  iwnn  解析情報クラス
 * @param[out] x       全候補処理結果保持領域
 *
 * @return なし
 */
static void cand_init(NJ_CLASS *iwnn, NJC_CANDIDATE *x) {

    NJ_INT16 i;


    x->yomi = NULL;
    x->yomiLen = 0;
    for (i = 0; i <= (NJ_INT16)NJC_MAX_FZK_CANDIDATE; i++) {
        fzk_rlt_init(&(x->fzk_phrs[i]));
    }
    x->fzkPhrNum = 0;
    for (i = 0; i < NJ_MAX_CANDIDATE; i++) {
        rlt_init(&(x->phrases[i]));
    }
    x->phrNum = 0;
    for (i = 0; i < NJ_MAX_DIC; i++) {
        x->jds.dic[i].limit     = 0;
        x->fds.dic[i].srhCache  = NULL;
        x->fds.dic[i].limit     = 0;
        x->jds2.dic[i].srhCache = NULL;
        x->jds2.dic[i].limit    = 0;
        x->jds2.dic[i].handle   = NULL;
        x->jds.dic[i].handle    = NULL;
        x->fds.dic[i].handle    = NULL;
    }
    INIT_KEYWORD_IN_NJ_DIC_SET(&(x->jds));
    x->jds.mode = 0;
    INIT_KEYWORD_IN_NJ_DIC_SET(&(x->fds));
    x->fds.mode = 0;
    INIT_KEYWORD_IN_NJ_DIC_SET(&(x->jds2));
    x->jds2.mode = 0;
    x->jds2.rHandle[NJ_MODE_TYPE_HENKAN] = NULL;
    x->jds.rHandle[NJ_MODE_TYPE_HENKAN] = NULL;
    x->fds.rHandle[NJ_MODE_TYPE_HENKAN] = NULL;
    x->jds2.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    x->jds.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    x->fds.rHandle[NJ_MODE_TYPE_YOSOKU] = NULL;
    x->jds2.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
    x->jds.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;
    x->fds.rHandle[NJ_MODE_TYPE_MORPHO] = NULL;

    x->cond.ds = NULL;
    x->cond.target = NULL;
    x->cond.top_set = 0;
    x->cond.mode = ZEN_MODE_INIT;

    x->jwork = &(iwnn->m_cwork);

    for (i = 0; i < (NJ_INT16)NJC_MAX_STEM_CANDIDATE; i++) {
        x->jwork->list[i].cur = &(iwnn->m_ccur[i]);
    }
}

/**
 * 全候補取得処理ワーク 環境設定
 *
 * @param[out] x   全候補処理結果保持領域
 *
 * @retval 0  正常
 * @retval <0 異常
 */
static NJ_INT16 cand_env_set(NJC_CANDIDATE *x) {

    NJ_DIC_INFO   *pstem, *pfzk, *ptarget, *pstem_learn;
    NJ_UINT32 type;
    NJ_UINT16 i;


    /* ルール辞書アドレス 設定 */
    x->jds.rHandle[NJ_MODE_TYPE_HENKAN] = x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN];
    x->jds2.rHandle[NJ_MODE_TYPE_HENKAN] = x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN];
    x->fds.rHandle[NJ_MODE_TYPE_HENKAN] = x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN];

    /* キャッシュ検索モード 設定 */
    x->jds.mode = x->cond.ds->mode;

    for (i = 0; i < NJ_MAX_DIC; i++) {
        /* 辞書情報アドレス 設定 */
        pstem       = &(x->jds.dic[i]);         /* 自立語解析用          */
        pstem_learn = &(x->jds2.dic[i]);        /* 自立語解析用(学習辞書)*/
        pfzk        = &(x->fds.dic[i]);         /* 付属語解析用          */
        ptarget     = &(x->cond.ds->dic[i]);    /* 解析対象辞書          */

        njd_clear_dicinfo(pstem);
        njd_clear_dicinfo(pstem_learn);
        njd_clear_dicinfo(pfzk);

        /* 辞書が存在し、辞書頻度の high, base が正しい場合のみ解析用辞書情報を設定する */
        if ((ptarget->handle != NULL) &&
           (NJ_CHECK_USE_DIC_FREQ(ptarget->dic_freq) != 0)) {

            type = NJ_GET_DIC_TYPE_EX(ptarget->type, ptarget->handle);
            switch (type) {
            case NJ_DIC_TYPE_JIRITSU:                       /* 自立語辞書 */
            case NJ_DIC_TYPE_FUSION_HIGH_COMPRESS:          /* 統合辞書(高圧縮タイプ) */
            case NJ_DIC_TYPE_FUSION:                        /* 統合辞書 */
            case NJ_DIC_TYPE_FUSION_HIGH_COMPRESS_STORAGE:  /* 統合辞書(ストレージ辞書)(高圧縮タイプ) */
            case NJ_DIC_TYPE_FUSION_STORAGE:                /* 統合辞書(ストレージ辞書) */
            case NJ_DIC_TYPE_TANKANJI:                      /* 単漢字辞書 */
            case NJ_DIC_TYPE_CUSTOM_COMPRESS:               /* 圧縮カスタマイズ辞書 */
            case NJ_DIC_TYPE_CUSTOM_INCOMPRESS:             /* 非圧縮カスタマイズ辞書 */
            case NJ_DIC_TYPE_CUSTOM_INCOMPRESS_LEARN:       /* 非圧縮カスタマイズ辞書(学習辞書変更) */
            case NJ_DIC_TYPE_USER:                          /* ユーザ辞書 */
            case NJ_DIC_TYPE_FORECONV:                      /* 予測変換辞書（iWnnでは未使用）  */
            case NJ_DIC_TYPE_PROGRAM:                       /* 擬似辞書  */
                /* 自立語解析に使用 */
                njd_copy_dicinfo(pstem, ptarget, NJ_MODE_TYPE_HENKAN);
                break;

            case NJ_DIC_TYPE_LEARN:                         /* 学習辞書 */
            case NJ_DIC_TYPE_LEARN_UNIQ:                    /* 学習辞書(uniq) */
                /* 自立語解析(学習辞書)に使用 */
                njd_copy_dicinfo(pstem_learn, ptarget, NJ_MODE_TYPE_HENKAN);
                break;

            case NJ_DIC_TYPE_FZK:                           /* 付属語辞書 */
            case NJ_DIC_TYPE_PROGRAM_FZK:                   /* 擬似辞書-付属語-  */
                /* 付属語解析に使用 */
                njd_copy_dicinfo(pfzk, ptarget, NJ_MODE_TYPE_HENKAN);
                break;
            default:
                /* 解析には使用しない */
                break;
            }
        }
    }
    if (x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN] == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CAND_ENV_SET, NJ_ERR_NO_RULEDIC);
    }
    x->hinsi.f_v2 = njd_r_get_hinsi(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_V2_F);
    x->hinsi.f_giji = njd_r_get_hinsi(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_F);
    x->hinsi.r_giji = njd_r_get_hinsi(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_B);
    x->hinsi.r_ngiji = njd_r_get_hinsi(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_SUUJI_B);
    x->hinsi.r_bunto = njd_r_get_hinsi(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_BUNTOU_B);
    if ((x->hinsi.f_v2 == 0) || (x->hinsi.f_giji == 0) ||
        (x->hinsi.r_giji == 0) || (x->hinsi.r_ngiji == 0) || (x->hinsi.r_bunto == 0)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_CAND_ENV_SET, NJ_ERR_NO_HINSI);
    }

    /*
     * 登録されている前品詞数、後品詞数を取得
     */
    njd_r_get_count(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], &x->hinsi.fcnt, &x->hinsi.bcnt);

    return 0;
}


/**
 * 全候補解析
 *
 * @param[in]     iwnn    解析情報クラス
 * @param[in,out] x         全候補処理結果保持領域
 * @param[out]    result    全候補取得結果（１結果）
 *                          NULLのときは、全候補の全てを解析する。
 *
 * @retval 0 正常
 * @retval <0 エラー
 */
static NJ_INT16 cand_getCandidate(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_RESULT *result) {

    NJ_RESULT *new_phr;
    NJ_INT16 ret;


    /*
     * 初回実行時は、付属語解析を行う */
    if (x->cond.mode == ZEN_MODE_INIT) {
        /* 解析用環境 初期化 */
        if ((ret = cand_env_set(x)) < 0) {
            return ret;
        }
        /* ダミーの自立語を生成する */
        cand_dummyProcess(x);

        /* ダミーの自立語を持つ付属語文節を生成する */
        ret = cand_fzkProcess(iwnn, x);
        if (ret < 0) {
            return ret;
        }
    }

    /* 全候補リスト先頭に候補追加要求がある場合追加する。*/
    if (x->cond.top_set && (result == NULL)) {
        new_phr = &(x->phrases[0]);
        *new_phr = *x->cond.target;
        /* オペレーションIDを設定 */
        new_phr->operation_id &= ~NJ_OP_MASK;
        new_phr->operation_id |= NJ_OP_CONVERT;
        new_phr->operation_id &= ~NJ_FUNC_MASK;
        new_phr->operation_id |= NJ_FUNC_ZENKOUHO;
        x->phrNum = 1;
        /* 同表記バッファに追加 */
        ret = nje_append_homonym(iwnn, new_phr, &(iwnn->h_buf.workbuf), x->yomiLen, &x->offset[0]);
        if (ret < 0) {
            /* 同表記バッファ登録で異常発生 */
            return ret;
        }
    }

    /* 自立語を検索し付属語を繋げて文節を追加する */
    ret = cand_stemProcess(iwnn, x, result);

    return ret;
}


/**
 * 付属語解析
 *
 * @param[in]  iwnn   解析情報クラス
 * @param[out] x        全候補処理結果保持領域
 *
 * @retval >=0 作業バッファ登録文節数
 * @retval <0  エラー
 */
static NJ_INT16 cand_fzkProcess(NJ_CLASS *iwnn, NJC_CANDIDATE *x) {

    NJ_CURSOR cur, ctmp;
    NJC_FZK_RESULT *phr, *new_phr;
    NJ_RESULT result;
    NJ_CHAR  *yomi_top;
    NJ_UINT32 dic_type;
    NJ_INT16 N;
    NJ_INT16 id;
    NJ_UINT16 dlen, ylen, reprLen, i, k;
    NJ_INT16 num;
    NJ_INT16 ret = 0;
    NJ_UINT16 slen;
    NJ_INT16 sslen;
    NJ_INT16 len;
    NJ_UINT8 exit_flag;


    /* 読み長が短かい順に処理する */
    N = 0;

    njd_init_search_condition(&(cur.cond));
    cur.cond.operation = (iwnn->njc_mode != NJC_MODE_MORPHO) ? NJ_CUR_OP_COMP : NJ_CUR_OP_REV;
    cur.cond.mode = NJ_CUR_MODE_FREQ;
    cur.cond.ds = &x->fds;
    cur.cond.hinsi.foreSize = x->hinsi.fcnt;
    cur.cond.hinsi.foreFlag = 1;

    while ((sslen = cand_getShortestLen(x, &N, &id)) > 0) {
        slen = (NJ_UINT16)sslen;
        yomi_top = &(x->yomi[slen]);
        /* その直後で付属語を検索する */
        for (i = slen; i <= x->yomiLen; i += NJ_CHAR_LEN(&(x->yomi[i]))) {

            if (i == slen) {
                continue;
            }
            /* 辞書検索 */
            ylen = i - slen;
            cur.cond.yomi = yomi_top;
            cur.cond.ylen = ylen;

            num = njd_search_word(iwnn, &cur, 1, &exit_flag);
            if (num == 0) {
                /* 候補なし */
                if (exit_flag == 1) {
                    /* 前方一致候補も存在しないので      */
                    /* これ以上検索しても意味なし        */
                    break;
                }
                continue;
            } else if (num < 0) {
                /* 単語検索処理で異常発生 */
                return num;
            }

            /* N番目の最短読み長の文についてループ */
            for (k = id; k < x->fzkPhrNum; k++) {
                if (FZK_GET_TLEN(&(x->fzk_phrs[k])) != slen) {
                    /* N番目の最短読み長でない */
                    break;
                }
                /* 全辞書検索一致語についてループ */
                ctmp = cur;
                while ((ret = njd_get_word(iwnn, &ctmp, &result, 1)) > 0) {

                    /*
                     * 接続チェック
                     *   ダミー自立語しかない場合はチェックしない。
                     */
                    phr = &(x->fzk_phrs[k]);
                    if ((FZK_GET_YLEN(phr) > 0) &&
                        (!connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], &x->hinsi,
                                  FZK_GET_BPOS(phr), NJ_GET_FPOS_FROM_STEM(&result.word)))) {
                        /* 繋がらければ無視 */
                        continue;
                    }


                    /* 辞書検索一致語の表記の長さ */
                    dlen = NJ_GET_KLEN_FROM_STEM(&result.word);
                    reprLen  = FZK_GET_TLEN(phr);

                    if ((reprLen + dlen) > NJ_MAX_RESULT_LEN) {
                        /* 表記長が上限を超えた場合，無視する */
                        continue; /*NCH*/
                    }

                    /* 追加文節を作成 */
                    new_phr = &(x->fzk_phrs[x->fzkPhrNum]);
                    *new_phr = *phr;

                    if (FZK_GET_YLEN(phr) == 0) {
                        FZK_SET_FPOS(new_phr, NJ_GET_FPOS_FROM_STEM(&result.word));
                    }
                    FZK_SET_YLEN(new_phr, (FZK_GET_YLEN(new_phr) + ylen));
                    FZK_SET_KLEN(new_phr, (FZK_GET_KLEN(new_phr) + ylen));
                    FZK_SET_TLEN(new_phr, (FZK_GET_TLEN(new_phr) + ylen));
                    FZK_SET_BPOS(new_phr, NJ_GET_BPOS_FROM_STEM(&result.word));
                    FZK_SET_FREQ(new_phr, FZK_GET_FREQ(new_phr) + NJ_GET_FREQ_FROM_STEM(&result.word));

                    dic_type = NJ_GET_DIC_TYPE_EX(result.word.stem.loc.type, result.word.stem.loc.handle);
                    if (dic_type == NJ_DIC_TYPE_FZK) {
                        /* 該当候補データの情報を取得する */
                        len = njd_b_get_candidate_size(&result.word);
                        if (len != 0) {
                            /* 読み = 表記でない */
                            if (new_phr->loct.conv_len != 0) {
                                continue;
                            }
                            FZK_SET_KLEN(new_phr, (FZK_GET_KLEN(new_phr) - ylen + len));
                            new_phr->loct.handle = result.word.stem.loc.handle;
                            new_phr->loct.current = result.word.stem.loc.current;
                            new_phr->loct.top = result.word.stem.loc.top;
                            new_phr->loct.conv_pos = slen;
                            new_phr->loct.conv_len = ylen;
                        }
                    }

                    /* 文配列への組み込み */
                    x->fzkPhrNum++;
                    cand_sortDummyArea(x, (NJ_INT16)(x->fzkPhrNum - 1));

                    /* 保持上限を超えた場合 */
                    if (x->fzkPhrNum > NJC_MAX_FZK_CANDIDATE) {
                        x->fzkPhrNum = NJC_MAX_FZK_CANDIDATE;
                    }
                    k++;
                    id++;
                    if (k >= x->fzkPhrNum) {
                        /*
                         * 検索範囲が解析バッファフルによって
                         * 既に消去されている。
                         */
                        break;
                    }
                }
                if (ret < 0) {
                    /* 単語取得処理で異常発生 */
                    return ret; /*NCH*/
                }
            }
        }
    }

    phr = x->fzk_phrs;
    ret = 0;
    while (FZK_GET_TLEN(phr) == x->yomiLen) {
        if ((FZK_GET_YLEN(phr) != 0) && 
            (!connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], &x->hinsi, FZK_GET_BPOS(phr), x->hinsi.f_v2))) {
            /* 終端ベクトルチェック */
            /* 繋がらければ削除 */
            cand_removeCandidate(x, ret);
        } else {
            ret++;
            phr++;
        }
    }

    x->fzkPhrNum = ret;
    return ret;
}


/**
 * ダミー自立語作成処理
 *
 * @param[out] x    全候補処理結果保持領域
 *
 * @return ダミー自立語作成数
 */
static NJ_UINT16 cand_dummyProcess(NJC_CANDIDATE *x) {

    NJC_FZK_RESULT *phr;
    NJ_UINT16 ylen, ret;
    NJ_INT16 mcnt, clen;


    /* 文字数取得 */
    ylen = 0;
    clen = 0;
    while (ylen < x->yomiLen) {
        ylen += NJ_CHAR_LEN(&(x->yomi[ylen])); /* 現処理文字バイト長 加算 */
        clen++;
    }
    mcnt = 0;       /* ダミー自立語 スキップ回数 */
    if (clen > NJC_MAX_FZK_LEN) {
        mcnt = clen - NJC_MAX_FZK_LEN - 1;
    }

    ylen = NJ_CHAR_LEN(&(x->yomi[0]));
    ret = 0;

    while (ylen <= x->yomiLen) {
        if (mcnt == 0) {
            phr = &(x->fzk_phrs[x->fzkPhrNum]);
            fzk_rlt_init(phr);

            /*
             * ダミー自立語定義
             *   読み長＝表記長
             *   前品詞：０（ワイルドカード）
             *   後品詞：０（ワイルドカード）
             *   文節情報として付属語はなし
             *      読み長、前品詞、後品詞ともに０
             */
            FZK_SET_TLEN(phr, ylen);

            /* 文節配列への組み込み */
            x->fzkPhrNum++;
            cand_sortDummyArea(x, (NJ_INT16)(x->fzkPhrNum - 1));

            /* 保持上限を超えた場合 */
            if (x->fzkPhrNum > NJC_MAX_FZK_CANDIDATE) {
                x->fzkPhrNum = NJC_MAX_FZK_CANDIDATE; /*NCH*/
            }
            ret++;

        } else {
            mcnt--;
        }
        ylen += NJ_CHAR_LEN(&(x->yomi[ylen]));
    }

    return ret;
}


/**
 * 文節列をソートする
 *
 *  指定ID の文の位置のみを変更する。指定ID 以外の部分は、既にソートされていることが前提。
 *  ソート順は、読み長降順、読み長が同じ場合は評価値降順。
 *
 *  文を追加したときに使用する。
 *
 * @param[out] x      全候補処理結果保持領域
 * @param[in]  phrID  作業バッファ内更新候補情報位置(ID)
 *
 * @return なし
 */
static void cand_sortDummyArea(NJC_CANDIDATE *x, NJ_INT16 phrID) {

    NJC_FZK_RESULT tmp;
    NJC_FZK_RESULT *phr;
    NJ_INT32 score1, score2;
    NJ_INT16 index;
    NJ_UINT16 ylen1, ylen2;


    tmp = x->fzk_phrs[phrID];
    ylen1  = FZK_GET_TLEN(&tmp);
    score1 = FZK_GET_SCORE(&tmp);

    phr = &(x->fzk_phrs[((phrID == 0)? 0 : (phrID - 1))]);
    ylen2  = FZK_GET_TLEN(phr);
    score2 = FZK_GET_SCORE(phr);

    if ((phrID == 0) || (ylen1 < ylen2) ||
        ((ylen1 == ylen2) && (score1 < score2))) {
        /* 現在位置よりも下に移動させる */
        index = phrID + 1;
        while ((NJ_UINT16)index < x->fzkPhrNum) {
            phr = &(x->fzk_phrs[index]); /*NCH*/
            ylen2  = FZK_GET_TLEN(phr); /*NCH*/
            score2 = FZK_GET_SCORE(phr); /*NCH*/
            if ((ylen1 > ylen2) || ((ylen1 == ylen2) && (score1 > score2))) { /*NCH*/
                /* 落ち付き先発見 */
                x->fzk_phrs[index - 1] = tmp; /*NCH*/
                break; /*NCH*/
            }
            x->fzk_phrs[index - 1] = x->fzk_phrs[index]; /*NCH_FB*/
            index++; /*NCH_FB*/
        }
        if ((NJ_UINT16)index >= x->fzkPhrNum) {
            /* 最後尾に落ち付く場合 */
            x->fzk_phrs[x->fzkPhrNum - 1] = tmp;
        }

    } else {
        /* 現在位置よりも上に移動させる */
        index = phrID - 1;
        while (index >= 0) {
            phr = &(x->fzk_phrs[index]);
            ylen2  = FZK_GET_TLEN(phr);
            score2 = FZK_GET_SCORE(phr);
            if ((ylen1 < ylen2) || ((ylen1 == ylen2) && (score1 <= score2))) {
                /* 落ち付き先発見 */
                x->fzk_phrs[index + 1] = tmp;
                break;
            }
            x->fzk_phrs[index + 1] = x->fzk_phrs[index];
            index--;
        }
        if (index < 0) {
            /* 先頭に落ち付く場合 */
            x->fzk_phrs[0] = tmp;
        }
    }
}


/**
 * 解析文節情報の追加
 *
 * @param[in]     iwnn        解析情報クラス
 * @param[in,out] x           全候補処理結果保持領域
 * @param[in]     overwrite   評価値が同じ場合に
 *                               1 .. 後から追加した方を優先
 *                               0 .. 元にある方を優先
 * @param[in]     phrID_after 追加文節の落ち着き先のID
 *
 * @retval 0 新規追加なし
 * @retval 1 新規追加あり
 */
static NJ_INT16 cand_replacePhrase(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_UINT8 overwrite, NJ_INT16* phrID_after) {

    NJ_RESULT *new_phr;
    NJ_INT32 score1, score2;
    NJ_INT16 ret;
    NJ_INT16 sameID;
    NJ_INT8 diff1, diff2;


    new_phr = &(x->phrases[x->phrNum]);

    /* オペレーションIDは、ここでまとめて設定 */
    new_phr->operation_id &= ~NJ_OP_MASK;
    new_phr->operation_id |= NJ_OP_CONVERT;
    new_phr->operation_id &= ~NJ_FUNC_MASK;
    new_phr->operation_id |= NJ_FUNC_ZENKOUHO;

    ret = 0;
    *phrID_after = -1;

    sameID = cand_getEqualPhrase(iwnn, x, x->phrNum);
    if (sameID == -2) {
        /* 同表記バッファ溢れ発生 */
        return 0; /* 追加なし */
    }
    if (sameID < 0) {
        /* 等価文が無ければ，新規追加 */
        x->phrNum++;
        *phrID_after = cand_sortArea(iwnn, x, (NJ_INT16)(x->phrNum - 1));

        /* 同表記バッファがいっぱいの場合、評価値が最低の表記を削除 */
        if (iwnn->h_buf.workbuf.count > NJ_MAX_CANDIDATE) {
            nje_delete_homonym(&(iwnn->h_buf.workbuf), x->offset[x->phrNum - 1]);
            x->phrNum--;
        }

        /* 保持上限を超えた場合 */
        if (x->phrNum > NJ_MAX_CANDIDATE) {
            x->phrNum = NJ_MAX_CANDIDATE; /*NCH_FB*/
        }

        /* 新規追加されたときは 1 を返す */
        ret = 1;
    } else {
        score1 = RLT_GETSCORE_CAND(&(x->phrases[sameID]));
        score2 = RLT_GETSCORE_CAND(new_phr);
        diff1 = NJ_GET_DIFF_FROM_STEM(&(x->phrases[sameID].word));
        diff2 = NJ_GET_DIFF_FROM_STEM(&(new_phr->word));

        if (((diff1 != 0) || (diff2 == 0)) && (diff1 >= diff2)) {
            if ((score1 < score2) || (overwrite && (score1 == score2)) ||
                ((NJ_GET_FREQ_FROM_STEM(&(x->phrases[sameID].word)) < NJ_GET_FREQ_FROM_STEM(&(new_phr->word))) &&
                 (score1 == score2))) {
                /*
                 * 等価文があれば、補正差分が小さいまたは同じで、評価値の高い方を残す
                 */
                x->phrases[sameID] = *new_phr;
                *phrID_after = cand_sortArea(iwnn, x, sameID);
            }
        }
    }

    return ret;
}


/**
 * 作業バッファ内に同表記文節情報がないか検索する
 *
 * @param[in]     iwnn   解析情報クラス
 * @param[in,out] x        全候補処理結果保持領域
 * @param[in]     phr_off  検索対象 文節位置
 *
 * @retval >=0 同表記文節情報格納位置
 * @retval -1  同表記情報なし
 * @retval -2  全候補登録禁止
 */
static NJ_INT16 cand_getEqualPhrase(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_UINT16 phr_off) {

    NJ_RESULT *phr;
    NJ_UINT16 j;
    NJ_INT16 ret;
    NJ_INT16 offset;


    phr = &x->phrases[phr_off];
    /* 候補文字列の同表記チェックを行う */
    ret = nje_append_homonym(iwnn, phr, &(iwnn->h_buf.workbuf), x->yomiLen, &offset);
    if (ret < 0) {
        /* 同表記バッファが溢れた */
        return -2;
    } else if (ret == 1) {
        /* 同表記が存在 */
        for (j = 0; j < x->phrNum; j++) {
            if (x->offset[j] == offset) {
                return j;
            }
        }
        return -2;
    }

    /* 同表記が存在しないので、処理中断 */
    x->offset[phr_off] = offset;
    return (-1);
}


/**
 * 文節列をソートする
 *
 * 指定ID の文の位置のみを変更する。
 * 指定ID 以外の部分は、既にソートされていることが前提。
 * ソート順は、読み長降順、読み長が同じ場合は補正差分0,-1,正の値昇順、
 * 補正差分が同じ場合は評価値降順。
 *
 * 文を追加したときに使用する。
 *
 * @param[in]  iwnn  解析情報クラス
 * @param[out] x       全候補処理結果保持領域
 * @param[in]  phrID   作業バッファ内更新候補情報位置(ID)
 *
 * @return     指定IDの文の移動後の位置
 */
static NJ_INT16 cand_sortArea(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_INT16 phrID) {

    NJ_RESULT tmp;
    NJ_RESULT *phr;
    NJ_INT32 score1, score2;
    NJ_INT16 index;
    NJ_UINT16 ylen1, ylen2;
    NJ_INT16 tmpoff;
    NJ_INT16 stem_hindo1, stem_hindo2;
    NJ_INT8 diff1, diff2;


    if ((x->cond.top_set == 1) && (phrID == 0)) {
        /* njx_zenkouho実行時は、先頭候補を固定 */
        return 0;
    }

    tmp = x->phrases[phrID];
    tmpoff = x->offset[phrID];
    diff1 = x->diff[phrID];
    ylen1  = RLT_GETYOMILEN(&tmp);
    score1 = RLT_GETSCORE_CAND(&tmp);
    stem_hindo1 = NJ_GET_FREQ_FROM_STEM(&(tmp.word));

    phr = &(x->phrases[((phrID == 0)? 0 : (phrID - 1))]);
    diff2 = x->diff[((phrID == 0)? 0 : (phrID - 1))];
    ylen2  = RLT_GETYOMILEN(phr);
    score2 = RLT_GETSCORE_CAND(phr);
    stem_hindo2 = NJ_GET_FREQ_FROM_STEM(&(phr->word));

    if ((phrID == 0) || (ylen1 < ylen2) ||
        ((ylen1 == ylen2) &&
         (((diff1 != 0) &&
           ((diff2 == 0) || (diff1 > diff2))) ||
         ((diff1 == diff2) && (score1 < score2))))) {
        /* 現在位置よりも下に移動させる */
        index = phrID + 1;
        while ((NJ_UINT16)index < x->phrNum) {
            phr = &(x->phrases[index]);
            diff2 = x->diff[index];
            ylen2  = RLT_GETYOMILEN(phr);
            score2 = RLT_GETSCORE_CAND(phr);
            stem_hindo2 = NJ_GET_FREQ_FROM_STEM(&(phr->word));
            if ((ylen1 > ylen2) ||
                ((ylen1 == ylen2) &&
                 (((diff1 == 0) && (diff2 != 0)) ||
                 ((diff1 != 0) && (diff1 < diff2)) ||
                 ((diff1 == diff2) && (score1 > score2)) || 
                 ((diff1 == diff2) && (score1 == score2) && (stem_hindo1 > stem_hindo2))))) {
                /* 落ち付き先発見 */
                x->phrases[index - 1] = tmp;
                x->offset[index - 1] = tmpoff;
                x->diff[index - 1] = diff1;
                break;
            }
            x->phrases[index - 1] = x->phrases[index]; /*NCH*/
            x->offset[index - 1] = x->offset[index]; /*NCH*/
            x->diff[index - 1] = diff2; /*NCH*/
            index++; /*NCH*/
        }
        if ((NJ_UINT16)index >= x->phrNum) {
            /* 最後尾に落ち付く場合 */
            x->phrases[x->phrNum - 1] = tmp;
            x->offset[x->phrNum - 1] = tmpoff;
            x->diff[x->phrNum - 1] = diff1;
            index = x->phrNum - 1;
        } else {
            index = index - 1;
        }

    } else {
        /* 現在位置よりも上に移動させる */
        index = phrID - 1;
        /* njx_zenkouho実行時は、先頭候補固定 */
        while (((index >= 0) && (x->cond.top_set == 0)) ||
               ((index >  0) && (x->cond.top_set == 1))) {
            phr = &(x->phrases[index]);
            diff2 = x->diff[index];
            ylen2  = RLT_GETYOMILEN(phr);
            score2 = RLT_GETSCORE_CAND(phr);
            stem_hindo2 = NJ_GET_FREQ_FROM_STEM(&(phr->word));
            if ((ylen1 < ylen2) ||
                ((ylen1 == ylen2) &&
                 (((diff1 != 0) &&
                  ((diff2 == 0) || (diff1 > diff2))) ||
                 ((diff1 == diff2) && (score1 < score2)) ||
                 ((diff1 == diff2) && (score1 == score2) && (stem_hindo1 <= stem_hindo2))))) {
                /* 落ち付き先発見 */
                x->phrases[index + 1] = tmp;
                x->offset[index + 1] = tmpoff;
                x->diff[index + 1] = diff1;
                break;
            }
            x->phrases[index + 1] = x->phrases[index];
            x->offset[index + 1] = x->offset[index];
            x->diff[index + 1] = diff2;
            index--;
        }
        /* njx_zenkouho非実行時 */
        if ((index < 0) && (x->cond.top_set == 0)) {
            /* 先頭候補に落ち付く場合 */
            x->phrases[0] = tmp;
            x->offset[0] = tmpoff;
            x->diff[0] = diff1;
            index = 0;

            /* njx_zenkouho実行時 */
        } else if ((index <= 0) && (x->cond.top_set == 1)) {
            /* 第２候補に落ち付く場合 */
            x->phrases[1] = tmp;
            x->offset[1] = tmpoff;
            x->diff[1] = diff1;
            index = 1;
        } else {
            index = index + 1;
        }
    }

    return index;
}


/**
 * ダミー文節作業バッファの中で、Nバイトより長い文のIDを返す
 *
 * @param[out]    x     全候補処理結果保持領域
 * @param[in,out] N     Nバイトよりも長い文を探す
 *                      topID候補の文の長さ(=戻り値)に書き換えられる
 * @param[out]    topID Nバイトより長い文のID格納場所
 *
 * @return topID候補の文の長さ
 */
static NJ_INT16 cand_getShortestLen(NJC_CANDIDATE *x, NJ_INT16 *N,
                                    NJ_INT16 *topID) {

    NJC_FZK_RESULT *frp;
    NJ_INT16 len;


    if (x->fzkPhrNum == 0) {
        /* 文節がなければ 0 を返す */
        *topID = 0; /*NCH_FB*/
        return 0; /*NCH_FB*/
    }

    len = -1;
    frp = &(x->fzk_phrs[x->fzkPhrNum - 1]);
    for (*topID = (x->fzkPhrNum - 1); *topID >= 0; (*topID)--, frp--) {
        /*
         * 前回取得時の次に短い候補を探す。
         */
        if (len == -1) {
            if ((NJ_INT16)FZK_GET_TLEN(frp) > *N) {
                len = FZK_GET_TLEN(frp);
            }
        } else {
            if ((NJ_INT16)FZK_GET_TLEN(frp) > len) {
                /*
                 * 目的位置-1の位置を検出した
                 */
                break;
            }
        }
    }
    if (*topID < 0) {
        /*
         * 解析バッファの先頭まで、走査した場合
         */
        *topID = 0;
        return (-1);
    }

    /* この時点で，*topID は N番目に短かい文の(先頭ID-1)を指す */
    (*topID)++;
    *N = (NJ_INT16)FZK_GET_TLEN(&(x->fzk_phrs[*topID]));

    return *N;
}


/**
 * 指定された後品詞と前品詞が接続するかチェック
 *
 * @param[in] rule   ルール辞書ハンドル
 * @param[in] info   品詞情報構造体
 * @param[in] posB   後品詞番号
 * @param[in] posF   前品詞番号
 *
 * @retval 0 非接続
 * @retval 1 接続
 */
static NJ_UINT8 connect(NJ_DIC_HANDLE rule, NJC_HINSI_INFO *info,
                        NJ_UINT16 posB, NJ_UINT16 posF) {

    NJ_UINT8 *cf;


    /*
     * 引数チェック
     */
    if ((rule == NULL) || (info == NULL) ||
        (posB == 0) || (posF == 0)) {
        return 0; /*NCH*/
    }

    /*
     * 品詞番号チェック
     */
    if ((info->fcnt < posF) || (info->bcnt < posB)) {
        return 0; /*NCH*/
    }

    /*
     * 後品詞に対する前品詞接続情報を取得
     */
    njd_r_get_connect(rule, posB, 0, &cf);

    posF--;

    return (*(cf + (posF / 8)) & (0x80 >> (posF % 8))) ? 1 : 0;
}


/**
 * idx 番目の候補をダミー文節作業バッファから削除する
 *
 * @param[out] x   全候補処理結果保持領域
 * @param[in]  idx 削除バッファ内削除対象ID
 *
 * @return なし
 */
static void cand_removeCandidate(NJC_CANDIDATE *x, NJ_UINT16 idx) {

    NJ_UINT16 i;


    for (i = (idx + 1); i < x->fzkPhrNum; i++, idx++) {
        x->fzk_phrs[idx] = x->fzk_phrs[i];
    }
    x->fzkPhrNum = idx;
}


/**
 * 自立語解析
 *
 * @param[in]   iwnn     解析情報クラス
 * @param[out]  x          全候補処理結果保持領域
 * @param[out]  ret_result 全候補取得結果（１結果）
 *
 * @retval >=0 [全候補を一度にすべて取得するモード(ret_result==NULL)の場合]
 *                作業バッファ登録文節数(全候補数)
 *             [全候補を一つずつ取得するモード(ret_result!=NULL)の場合]
 *                1:候補あり、0:候補なし
 * @retval <0 エラー
 */
static NJ_INT16 cand_stemProcess(NJ_CLASS *iwnn, NJC_CANDIDATE *x, NJ_RESULT *ret_result) {

    NJC_CURSOR_LIST *pl;
    NJ_RESULT result, next, *rlt;
    NJC_FZK_RESULT *fzk;
    NJ_RESULT *cand;
    NJ_DIC_FREQ dic_freq;
    NJ_PHASE2_FILTER_IF phase2_filter_if;
    NJ_PHASE2_FILTER_MESSAGE ph2_filter_message;
    NJ_INT32 maxeval;
    NJ_UINT16 i, j;
    NJ_INT16 ret, ret0, entry;
    NJ_UINT16 cont_len;
    NJ_UINT16 svofs;
    NJ_UINT16 ylen, fpos;
    NJ_INT16 newID;
    NJ_UINT8 cont_num;
    NJ_UINT8 empty;
    NJ_UINT8 *hinsi = NULL;
    NJ_UINT8 exit_flag;


    entry = 0;  /* 全候補数クリア */

    /*
     * 学習辞書検索カーソルリストを作成する
     */
    if (x->cond.mode == ZEN_MODE_INIT) {        /* 全候補解析 初期状態 */
        pl = x->jwork->list;    /* リスト先頭アドレス取得 */
        x->jwork->listNum = 0;  /* リスト登録数初期化 */

        /* 後品詞：文頭 に接続する前品詞情報を取得 */
        njd_r_get_connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], x->hinsi.r_bunto, 0, &hinsi);

        /* すべての読みの組み合わせでリストを作成 */
        for (i = NJ_CHAR_LEN(x->yomi); i <= x->yomiLen; i += NJ_CHAR_LEN(&x->yomi[i])) {
            /* 辞書検索カーソルの初期化 */
            pl->cur->cond.operation = NJ_CUR_OP_COMP;
            pl->cur->cond.mode = NJ_CUR_MODE_FREQ;
            pl->cur->cond.ds = &x->jds2;                /* 学習辞書のみ */
            pl->cur->cond.hinsi.fore = hinsi;
            pl->cur->cond.hinsi.foreSize = x->hinsi.fcnt;
            pl->cur->cond.hinsi.foreFlag = 0;
            pl->cur->cond.hinsi.rear = NULL;
            pl->cur->cond.hinsi.rearSize = x->hinsi.bcnt;
            pl->cur->cond.hinsi.rearFlag = 0;
            pl->cur->cond.hinsi.yominasi_fore = NULL;
            pl->cur->cond.hinsi.prev_bpos = 0;
            pl->cur->cond.yomi = x->yomi;
            pl->cur->cond.ylen = i;
            pl->cur->cond.kanji = NULL;
            pl->cur->cond.charset = NULL;
            pl->cur->cond.fzkconnect = 1;

            /* 単語検索実行 */
            ret = njd_search_word(iwnn, pl->cur, 1, &exit_flag);
            if (ret < 0) {
                /* 単語検索処理で異常発生 */
                return ret;
            }

            /* 検索語有無設定 */
            pl->status = (ret ? 1 : 0);

            if (pl->status == 0) {
                /* 次カーソル作成へ */
                if (exit_flag == 1) {
                    /* 前方一致候補も存在しないので      */
                    /* これ以上検索しても意味なし        */
                    break;
                }
                continue;
            }

            /* 単語取得実行 */
            while ((ret = njd_get_word(iwnn, pl->cur, &result, 1)) > 0) {
                /* 先頭文節 保存 */
                pl->rlt[0] = result;
                /* 候補文字列長を取得する */
                cont_len = NJ_GET_KLEN_FROM_STEM(&result.word);
                if (cont_len > NJ_MAX_RESULT_LEN) {
                    /* 最大出力候補長 超過 */
                    continue; /*NCH*/
                }

                dic_freq.base = 0;
                dic_freq.high = 0;
                for (j = 0; j < NJ_MAX_DIC; j++) {
                    if (x->cond.ds->dic[j].handle == result.word.stem.loc.handle) {
                        dic_freq.base = x->cond.ds->dic[j].dic_freq[NJ_MODE_TYPE_HENKAN].base;
                        dic_freq.high = x->cond.ds->dic[j].dic_freq[NJ_MODE_TYPE_HENKAN].high;
                        break;
                    }
                }

                /* 連続文節数を取得する */
                pl->rltcnt = (NJ_UINT8)(result.word.stem.loc.current_info >> 4) & 0x0F;
                /* 連続文節を取得する */
                for (cont_num = 1; cont_num < pl->rltcnt; cont_num++) {
                    rlt_init(&next);
                    ret0 = njd_get_relational_word(iwnn, &result, &next, &dic_freq);
                    if (ret0 < 0) {
                        return ret0; /*NCH*/
                    }
                    cont_len += NJ_GET_KLEN_FROM_STEM(&next.word);
                    if (cont_len > NJ_MAX_RESULT_LEN) {
                        /* 連続した場合、最大表示出力長を超えないところまでの繋がり文節を取得 */
                        pl->rltcnt = cont_num;
                        /* 結合文節数の更新 */
                        pl->rlt[0].word.stem.loc.current_info = (cont_num << 4) & 0xF0;
                        break;
                    }

                    /* 文節情報 保存 */
                    pl->rlt[cont_num] = next;
                    result = next;
                }
                if (cont_num == pl->rltcnt) {
                    /* 最後まで、連続文節の取得が完了 */
                    break;
                }
            }
            if (ret < 0) {
                /* 単語検索処理で異常発生 */
                return ret;
            }
            if (ret == 0) {
                /* 有効な検索語が存在しなかった */
                continue;
            }

            /* カーソルリスト１レコード作成完了 */
            pl++;
            x->jwork->listNum++;
        }
        x->cond.mode = ZEN_MODE_LEARN_PROC;     /* 全候補解析 辞書検索状態へ遷移 */

        x->cond.low_prio_offset = 0;            /* 低頻度付属語溜まりオフセットを初期化する */
    }

    /*
     * 辞書検索カーソルと付属語バッファの候補組み合わせから
     * 学習辞書を対象とした全候補用候補を作成する
     */
    if (x->cond.mode == ZEN_MODE_LEARN_PROC) {  /* 全候補解析 辞書検索 */
        empty = 0;
        while (empty == 0) {
            /*
             * 全候補を１つずつ返す場合
             * 既に、全候補リストに候補が格納してある候補を返す
             */
            if ((ret_result != NULL) && (x->phrNum > x->cond.low_prio_offset)) {
                *ret_result = x->phrases[0];
                /* 全候補リストから、上位に返す候補を削除 */
                for (i = 1; i < x->phrNum; i++) {
                    x->phrases[i-1] = x->phrases[i];
                    x->offset[i-1] = x->offset[i];
                }
                x->phrNum--;
                return 1;       /* 候補数１ */
            }

            /* 辞書検索カーソルリストから、最高頻度の候補を検索 */
            svofs = 0;
            pl = x->jwork->list;        /* リスト先頭アドレス取得 */
            empty = 1;
            maxeval = NJC_PHRASE_COST;
            for (i = 0; i < x->jwork->listNum; i++, pl++) {
                if (pl->status == 0) {
                    /* 全ての候補を引き尽くしたカーソル */
                    continue;
                }
                if (empty || ((pl->rltcnt > 0) && (maxeval < RLT_GETSCORE_CAND(&pl->rlt[pl->rltcnt - 1])))) {
                    /* 最大頻度と予想される候補格納位置を保存 */
                    maxeval = RLT_GETSCORE_CAND(&pl->rlt[pl->rltcnt - 1]);
                    svofs = i;
                    empty = 0;
                }
            }
            if (empty) {
                /* 辞書候補からの全候補作成処理完了 */
                continue;
            }

            /* 付属語バッファ内から接続する付属語を検索 */
            fzk = x->fzk_phrs;
            for (i = 0; i < x->fzkPhrNum; i++, fzk++) {
                ylen = FZK_GET_TLEN(fzk) - FZK_GET_YLEN(fzk);/* 自立語読み長取得 */
                /* ylen と辞書検索カーソルリストの自立語読み長が一致するかチェック */
                rlt = x->jwork->list[svofs].rlt;
                cont_num = x->jwork->list[svofs].rltcnt;
                cont_len = 0;
                for (j = 0; j < cont_num; j++, rlt++) {
                    cont_len += NJ_GET_YLEN_FROM_STEM_EXT(&rlt->word);
                    if (cont_len == ylen) {
                        /* 包含関係また完全一致 */
                        break;
                    }
                }
                if (cont_len != ylen) {
                    /* 一致しない */
                    continue;
                }

                /* 連続文節の結合数を保存 */
                cont_num = (NJ_UINT8)(j + 1);

                /* 品詞接続するかチェックする */
                fpos = FZK_GET_FPOS(fzk);
                if (fpos == 0) {
                    /* 付属語が無い場合は、V2接続するかチェック */
                    if (!connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], &x->hinsi, NJ_GET_BPOS_FROM_STEM(&rlt->word), x->hinsi.f_v2)) {
                        /* 接続しない */
                        continue; /*NCH*/
                    }
                } else {
                    /* 付属語が有る場合は、その付属語に接続する自立語を取得 */
                    if (!connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], &x->hinsi, NJ_GET_BPOS_FROM_STEM(&rlt->word), fpos)) {
                        /* 接続しない */
                        continue;
                    }
                }

                /* 自立語バッファに登録する */
                cand = &(x->phrases[x->phrNum]);
                rlt = x->jwork->list[svofs].rlt;
                /* 自立語のoperation_idをつける(ただし、NJ_OP_CONVERTとする) */
                cand->operation_id = (rlt->operation_id & ~NJ_OP_MASK) | NJ_OP_CONVERT;
                cand->word.yomi = x->yomi;
                cand->word.stem = rlt->word.stem;       /* 辞書引き結果(自立語)の取得 */
                cand->word.stem.loc.current_info = (cont_num << 4) & 0xF0; /* 連続文節数の更新 */
                NJ_SET_YLEN_TO_STEM(&cand->word, ylen);
                NJ_SET_FREQ_TO_STEM(&cand->word, NJ_GET_FREQ_FROM_STEM(&rlt->word));
                NJ_SET_YLEN_TO_FZK(&cand->word, FZK_GET_YLEN(fzk));
                NJ_SET_KLEN_TO_FZK(&cand->word, FZK_GET_KLEN(fzk));
                NJ_SET_FPOS_TO_FZK(&cand->word, FZK_GET_FPOS(fzk));
                NJ_SET_BPOS_TO_FZK(&cand->word, FZK_GET_BPOS(fzk));
                NJ_SET_FREQ_TO_FZK(&cand->word, FZK_GET_FREQ(fzk));
                cand->word.fzk.loc.handle = fzk->loct.handle;
                cand->word.fzk.loc.top = fzk->loct.top;
                cand->word.fzk.loc.current = fzk->loct.current;
                cand->word.fzk.loc.conv_pos = fzk->loct.conv_pos;
                cand->word.fzk.loc.conv_len = fzk->loct.conv_len;

                /* 連続文節を結合する */
                cont_len = 0;
                cont_num--;
                while (cont_num--) {
                    ++rlt;
                    cont_len += NJ_GET_KLEN_FROM_STEM(&rlt->word);
                    if (NJ_GET_FREQ_FROM_STEM(&cand->word) < NJ_GET_FREQ_FROM_STEM(&rlt->word)) {
                        NJ_SET_FREQ_TO_STEM(&cand->word, NJ_GET_FREQ_FROM_STEM(&rlt->word));
                    }

                    /* カタカナ候補フラグを更新する */
                    cand->word.stem.info4 &= (rlt->word.stem.info4 & NJ_FLG_WORD_STEM_KATAKANA);

                    /* 繋がり候補フラグを更新する */
                    cand->word.stem.info4 |= (rlt->word.stem.info4 & NJ_FLG_WORD_STEM_TSUNAGARI);
                }
                NJ_SET_KLEN_TO_STEM(&cand->word, NJ_GET_KLEN_FROM_STEM(&cand->word) + cont_len);
                NJ_SET_BPOS_TO_STEM(&cand->word, NJ_GET_BPOS_FROM_STEM(&rlt->word));

                /* 表記長チェック */
                if (RLT_GETREPRLEN(cand) > NJ_MAX_RESULT_LEN) {
                    continue;
                }

                /* 拡張検索時の読み文字列長を取得する */
                if ((NJ_GET_EXT_YLEN_FROM_STEM(&cand->word) + FZK_GET_YLEN(fzk)) > NJ_MAX_LEN) {
                    /* 最大読み文字列長 超過 */
                    continue;   /* 無視する */
                }

                if (iwnn->option_data.phase2_filter != NULL) {
                    /* 候補フィルタリングが設定されている場合のみ動作 */
                    ph2_filter_message.result = cand;
                    ph2_filter_message.option = iwnn->option_data.phase2_option;
                    /* 関数ポインタの呼出 */
                    phase2_filter_if = njex_get_phase2_filter_func(iwnn->option_data.phase2_filter);
                    if ((*phase2_filter_if)(iwnn, &ph2_filter_message) == 0 ) {
                        continue; /*NCH*/
                    }
                }
                /* 文節配列への組み込み */
                if (cand_replacePhrase(iwnn, x, 0, &newID) > 0) {
                    entry++;    /* 全候補候補数＋１ */

                    if (ret_result != NULL) {
                        if (FZK_GET_FREQ(fzk) < 0) {
                            x->cond.low_prio_offset++;
                        } else if (newID >= x->phrNum - x->cond.low_prio_offset) {
                            x->cond.low_prio_offset = (x->phrNum-1) - newID;
                        }
                    }
                }
            }
            /* ここまでの処理で使用した自立語候補は不要となるので破棄する */
            x->jwork->list[svofs].rltcnt = 0;
            /* 破棄した候補を取得した辞書検索カーソルから次候補を取得する */
            pl = &x->jwork->list[svofs];
            while ((ret = njd_get_word(iwnn, pl->cur, &result, 1)) > 0) {
                /* 先頭文節 保存 */
                pl->rlt[0] = result;
                /* 候補文字列長を取得する */
                cont_len = NJ_GET_KLEN_FROM_STEM(&result.word);
                if (cont_len > NJ_MAX_RESULT_LEN) {
                    /* 最大出力候補長 超過 */
                    continue; /*NCH*/
                }

                /* 拡張検索時の読み文字列長を取得する */
                if ((NJ_GET_EXT_YLEN_FROM_STEM(&result.word) + FZK_GET_YLEN(fzk)) > NJ_MAX_LEN) {
                    /* 最大読み文字列長 超過 */
                    continue;   /* 無視する */ /*NCH*/
                }

                for (j = 0; j < NJ_MAX_DIC; j++) {
                    if (x->cond.ds->dic[j].handle == result.word.stem.loc.handle) {
                        dic_freq.base = x->cond.ds->dic[j].dic_freq[NJ_MODE_TYPE_HENKAN].base;
                        dic_freq.high = x->cond.ds->dic[j].dic_freq[NJ_MODE_TYPE_HENKAN].high;
                        break;
                    }
                }

                /* 連続文節数を取得する */
                pl->rltcnt = (NJ_UINT8)(result.word.stem.loc.current_info >> 4) & 0x0F;
                /* 連続文節を取得する */
                for (cont_num = 1; cont_num < pl->rltcnt; cont_num++) {
                    rlt_init(&next);
                    ret0 = njd_get_relational_word(iwnn, &result, &next, &dic_freq);
                    if (ret0 < 0) {
                        return ret0; /*NCH*/
                    }
                    cont_len += NJ_GET_KLEN_FROM_STEM(&next.word);
                    if (cont_len > NJ_MAX_RESULT_LEN) {
                        /* 連続した場合、最大表示出力長を超えないところまでの繋がり文節を取得 */
                        pl->rltcnt = cont_num;
                        /* 結合文節数の更新 */
                        pl->rlt[0].word.stem.loc.current_info = (cont_num << 4) & 0xF0;
                        break;
                    }
                    /* 文節情報 保存 */
                    pl->rlt[cont_num] = next;
                    result = next;
                }
                if (cont_num == pl->rltcnt) {
                    /* 最後まで、連続文節の取得が完了 */
                    break;
                }
            }
            if (ret < 0) {
                /* 単語検索処理で異常発生 */
                return ret; /*NCH*/
            }
            if (ret == 0) {
                /* 有効な検索語が存在しなかった */
                pl->status = 0;
            }
        }
        x->cond.mode = ZEN_MODE_NORMAL_PROC;       /* 全候補解析 辞書検索状態へ */
    }

    /*
     * 辞書検索カーソルリストを作成する
     */
    if (x->cond.mode == ZEN_MODE_NORMAL_PROC) {    /* 全候補解析 辞書検索 */
        pl = x->jwork->list;    /* リスト先頭アドレス取得 */
        x->jwork->listNum = 0;  /* リスト登録数初期化 */

        /* 後品詞：文頭 に接続する前品詞情報を取得 */
        njd_r_get_connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], x->hinsi.r_bunto, 0, &hinsi);

        fzk = x->fzk_phrs;
        for (i = 0; i < x->fzkPhrNum; i++, fzk++) {
            ylen = FZK_GET_TLEN(fzk) - FZK_GET_YLEN(fzk);/* 自立語読み長取得 */
            fpos = FZK_GET_FPOS(fzk);

            /* 辞書検索カーソルの初期化 */
            /****************************
             *  形態素解析で全候補取得を使う場合は、operation を変更する必要あり。
             ****************************/
            pl->cur->cond.operation = NJ_CUR_OP_COMP;
            pl->cur->cond.mode = NJ_CUR_MODE_FREQ;
            pl->cur->cond.ds = &x->jds;         /* 学習辞書以外 */
            pl->cur->cond.hinsi.fore = hinsi;
            pl->cur->cond.hinsi.foreSize = x->hinsi.fcnt;
            pl->cur->cond.hinsi.foreFlag = 0;
            if (fpos == 0) {
                njd_r_get_connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], x->hinsi.f_v2, 1, &pl->cur->cond.hinsi.rear);
            } else {
                njd_r_get_connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], fpos, 1, &pl->cur->cond.hinsi.rear);
            }
            pl->cur->cond.hinsi.rearSize = x->hinsi.bcnt;
            pl->cur->cond.hinsi.rearFlag = 0;
            pl->cur->cond.hinsi.yominasi_fore = NULL;
            pl->cur->cond.hinsi.prev_bpos = 0;
            pl->cur->cond.yomi = x->yomi;
            pl->cur->cond.ylen = ylen;
            pl->cur->cond.kanji = NULL;
            pl->cur->cond.charset = NULL;
            if (FZK_GET_YLEN(fzk) > 0) {
                /* 付属語が存在する   */
                pl->cur->cond.fzkconnect = 1;
            } else {
                /* 付属語が存在しない */
                pl->cur->cond.fzkconnect = 0;
            }

            /* 単語検索実行 */
            ret = njd_search_word(iwnn, pl->cur, 1, &exit_flag);
            if (ret < 0) {
                /* 単語検索処理で異常発生 */
                return ret;
            } else if (ret == 0) {
                /* 次の自立語解析へ */
                continue;
            }

            /* 単語取得実行 */
            while ((ret = njd_get_word(iwnn, pl->cur, &result, 1)) > 0) {
                /* 先頭文節 保存 */
                pl->rlt[0] = result;
                /* 候補文字列長を取得する */
                if (NJ_GET_KLEN_FROM_STEM(&result.word) > NJ_MAX_RESULT_LEN) {
                    /* 最大出力候補長 超過 */
                    continue;   /* 無視する */ /*NCH*/
                }

                /* 拡張検索時の読み文字列長を取得する */
                if ((NJ_GET_EXT_YLEN_FROM_STEM(&result.word) + FZK_GET_YLEN(fzk)) > NJ_MAX_LEN) {
                    /* 最大読み文字列長 超過 */
                    continue;   /* 無視する */
                }

                /* 付属語有りの場合は、付属語との接続チェックを行う */
                if (pl->cur->cond.fzkconnect) {
                    if (!connect(x->cond.ds->rHandle[NJ_MODE_TYPE_HENKAN], &x->hinsi,
                                 NJ_GET_BPOS_FROM_STEM(&(result.word)), fpos)) {
                        /* 付属語が存在し、付属語の前品詞と後品詞が接続しない場合は作成しない */
                        continue;
                    }
                }

                /* 全候補処理において複数文節結果を利用しないため、
                 * 強制的に文節数を1にする（現仕様）
                 */
                result.word.stem.loc.current_info = (NJ_UINT8)0x10;
                pl->rltcnt = 1;
                /* 自立語バッファに登録する */
                cand = &(x->phrases[x->phrNum]);
                /* 自立語のoperation_idをつける(ただし、NJ_OP_CONVERTとする) */
                cand->operation_id = (result.operation_id & ~NJ_OP_MASK) | NJ_OP_CONVERT;
                cand->word.yomi = x->yomi;
                cand->word.stem = result.word.stem;   /* 辞書引き結果(自立語)の取得 */
                NJ_SET_YLEN_TO_FZK(&cand->word, FZK_GET_YLEN(fzk));
                NJ_SET_KLEN_TO_FZK(&cand->word, FZK_GET_KLEN(fzk));
                NJ_SET_FPOS_TO_FZK(&cand->word, FZK_GET_FPOS(fzk));
                NJ_SET_BPOS_TO_FZK(&cand->word, FZK_GET_BPOS(fzk));
                NJ_SET_FREQ_TO_FZK(&cand->word, FZK_GET_FREQ(fzk));
                cand->word.fzk.loc.handle = fzk->loct.handle;
                cand->word.fzk.loc.top = fzk->loct.top;
                cand->word.fzk.loc.current = fzk->loct.current;
                cand->word.fzk.loc.conv_pos = fzk->loct.conv_pos;
                cand->word.fzk.loc.conv_len = fzk->loct.conv_len;

                /* 拡張検索時の読み文字列長を取得する */
                if ((NJ_GET_EXT_YLEN_FROM_STEM(&cand->word) + FZK_GET_YLEN(fzk)) > NJ_MAX_LEN) {
                    /* 最大読み文字列長 超過 */
                    continue;   /* 無視する */ /*NCH*/
                }

                /* 表記長を超えていない場合、候補として確定する */
                if (RLT_GETREPRLEN(cand) <= NJ_MAX_RESULT_LEN) {
                    if (iwnn->option_data.phase2_filter != NULL) {
                        /* 候補フィルタリングが設定されている場合のみ動作 */
                        ph2_filter_message.result = cand;
                        ph2_filter_message.option = iwnn->option_data.phase2_option;
                        /* 関数ポインタの呼出 */
                        phase2_filter_if = njex_get_phase2_filter_func(iwnn->option_data.phase2_filter);
                        if ((*phase2_filter_if)(iwnn, &ph2_filter_message) == 0 ) {
                            continue;
                        }
                    }

                    /* 補正差分を取得 */
                    x->diff[x->phrNum] = result.word.stem.diff;

                    /* 文節配列への組み込み */
                    if (cand_replacePhrase(iwnn, x, 0, &newID) > 0) {
                        entry++;    /* 全候補候補数＋１ */
                    }
                }
            }
            if (ret < 0) {
                /* 単語検索処理で異常発生 */
                return ret;
            }
        }

        /* 補正候補を同表記バッファから削除する */
        for (i = 0; i < x->phrNum; i++) {
            /* 補正の有無を確認 */
            if (x->diff[i] != 0) {
                nje_delete_homonym(&(iwnn->h_buf.workbuf), x->offset[i]);
            }
        }

        /* 連文節変換(文節区切り位置が入力文字配列長より小さい)の場合、
           同表記バッファから全候補解析結果を削除する */
        if ((iwnn->njc_mode == NJC_MODE_NOT_CONVERTED) &&
            ((iwnn->environment.type == NJ_ANALYZE_CONVERSION_MULTIPLE) ||
             (iwnn->environment.type == NJ_ANALYZE_CONVERSION_MULTIPLE_CORRECT))) {
            for (i = 0; i < x->phrNum; i++) {
                nje_delete_homonym(&(iwnn->h_buf.workbuf), x->offset[i]);
            }
        }

        x->cond.mode = ZEN_MODE_END;      /* 全候補解析 完了状態へ */
    }

    if ((ret_result != NULL) && (x->phrNum > 0)) {
        /* 補正なし処理時は、補正差分がある候補を返さない */
        if (iwnn->environment.type == NJ_ANALYZE_COMPLETE) {
            if (x->phrases[0].word.stem.diff != 0) {
                return 0;
            }
        }

        *ret_result = x->phrases[0];
        /* 全候補リストから、上位に返す候補を削除 */
        for (i = 1; i < x->phrNum; i++) {
            x->phrases[i-1] = x->phrases[i];
            x->offset[i-1] = x->offset[i];
        }
        x->phrNum--;
        return 1;       /* 候補数１ */
    }

    return entry;       /* 全候補数 */
}


/**
 * ２文節解析固定で、連文節変換を行う。
 *
 * 先頭文節の解析バッファの内容を評価の高い順に返す。
 *
 * @param[in]  iwnn     解析情報クラス
 * @param[in]  dics       連文節変換の対象となる辞書セット
 * @param[in]  yomi       連文節変換対象読み文字列(NUL止め)
 * @param[out] results    処理結果格納バッファ
 *                        領域を呼出元で用意すること
 * @param[in]  size       処理結果取得候補数(resultsの個数)
 *
 * @retval >=0 resultsへ格納した処理結果数(=文節数)
 * @retval <0 負数
 */
NJ_INT16 njc_top_conv(NJ_CLASS *iwnn, NJ_DIC_SET *dics, NJ_CHAR  *yomi,
                      NJ_RESULT *results, NJ_UINT16 size) {

    NJC_WORK_SENTENCE *p;
    NJC_CONV *convBuf;
    NJC_SENTENCE *convResult;
    NJ_INT16 ret;
    NJ_UINT16 i;


    /*
     * 引数チェック
     */
    if (iwnn == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_TOP_CONV, NJ_ERR_PARAM_ENV_NULL); /*NCH_FB*/
    }
    if (dics == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_TOP_CONV, NJ_ERR_PARAM_DIC_NULL); /*NCH_FB*/
    }
    if (yomi == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_TOP_CONV, NJ_ERR_PARAM_YOMI_NULL); /*NCH_FB*/
    } else {
        if (nj_strlen(yomi) > NJ_MAX_LEN) {
            return NJ_SET_ERR_VAL(NJ_FUNC_NJC_TOP_CONV, NJ_ERR_YOMI_TOO_LONG); /*NCH_FB*/
        }
    }
    if (results == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_TOP_CONV, NJ_ERR_PARAM_RESULT_NULL); /*NCH_FB*/
    }

    convResult = &(iwnn->m_ConvResult); /* 変換結果格納領域設定 */
    sent_init(convResult);
    convResult->phrMax = size;
    convResult->phrases = results;

    /* 連文節変換処理ワーク 初期化 */
    convBuf = &(iwnn->buf_conv); /* 変換バッファ設定 */
    conv_init(convBuf);

    convResult->yomi = yomi;
    convBuf->cond.level = 2; /* 2文節解析 */
    convBuf->cond.top_conv = 1;
    convBuf->cond.ds = dics;
    convBuf->maxRltLen = NJ_MAX_RESULT_LEN;

    ret = conv_multiConv(iwnn, convBuf, convResult);
    if (ret < 0) {
        return ret;
    }

    p = iwnn->buf_conv.sentence;
    for (i = 0; (i < (NJ_UINT16)iwnn->buf_conv.sentNum) && (i < size); i++, p++) {
        *results++ = p->phrases[0];
    }

    return (NJ_INT16)i;
}


/**
 * 保持データをクリアする
 *
 * @param[out] iwnn  解析情報クラス
 *
 * @return 必ず0
 */
NJ_UINT8 njc_init_conv(NJ_CLASS *iwnn) {


    iwnn->njc_mode = NJC_MODE_NOT_CONVERTED;
    return 0;
}


/**
 * 読み文字列を取得する
 *
 * @param[in]    iwnn     解析情報クラス
 * @param[in]    result   変換結果
 * @param[out]   stroke   読み文字列格納バッファ
 * @param[in]    size     strokeバイトサイズ
 *
 * @retval >=0 読み文字配列長
 * @retval <0  エラー
 */
NJ_INT16 njc_get_stroke(NJ_CLASS *iwnn, NJ_RESULT *result, NJ_CHAR  *stroke, NJ_UINT16 size) {

    NJ_RESULT now, next;
    NJ_DIC_FREQ dic_freq;
    NJ_PROGRAM_DIC_IF program_dic_operation;
    NJ_PROGRAM_DIC_MESSAGE prog_msg;
    NJ_UINT16 len1, len2;
    NJ_INT16 ret, ret0;
    NJ_INT16 ret_len;
    NJ_UINT8 cont_num;


    /*
     * 引数チェック
     */
    len1 = RLT_GETYOMILEN(result);
    if (NJ_GET_RESULT_OP(result->operation_id) == NJ_OP_MORPHOLIZE) {
        if (len1 > MM_MAX_MORPHO_LEN) {
            return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_STROKE, NJ_ERR_YOMI_TOO_LONG); /*NCH_FB*/
        }
    } else {
        if (len1 > NJ_MAX_LEN) {
            return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_STROKE, NJ_ERR_YOMI_TOO_LONG);
        }
    }
    if (len1 == 0) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_STROKE, NJ_ERR_INVALID_RESULT);
    }

    if (size < ((len1 + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_STROKE, NJ_ERR_BUFFER_NOT_ENOUGH);
    }

    dic_freq.high = 0;
    dic_freq.base = 0;

    if (NJ_GET_YLEN_FROM_STEM_EXT(&result->word) > 0) {  /* 自立語が存在する場合 */
        if ((NJ_GET_RESULT_OP(result->operation_id) == NJ_OP_MORPHOLIZE) ||
            (NJ_GET_TYPE_FROM_STEM(&result->word) == NJ_TYPE_HIRAGANA)) {
            /* 逆引き、擬似候補 */
            len1 = NJ_GET_YLEN_FROM_STEM_EXT(&result->word);
            nj_strncpy(stroke, result->word.yomi, len1);
            *(stroke + len1) = NJ_CHAR_NUL;
            ret = len1;
        } else if (NJ_GET_TYPE_FROM_STEM(&result->word) == NJ_TYPE_UNDEFINE) {
            /*
             * 複数文節情報から１文節(result)に合成している場合は、
             * それぞれの候補文字列を取り出し、連結する。
             */
            ret = njd_get_stroke(iwnn, result, stroke, size);
            if (ret < 0) {
                return ret; /*NCH_FB*/
            }

            len1 = nj_strlen(stroke);

            cont_num = (NJ_UINT8)(result->word.stem.loc.current_info >> 4) & 0x0F;
            if (cont_num > 1) {
                now = *result;
                while (--cont_num > 0) {
                    rlt_init(&next);
                    ret0 = njd_get_relational_word(iwnn, &now, &next, &dic_freq);
                    if (ret0 < 0) {
                        return ret0; /*NCH_FB*/
                    }

                    ret0 = njd_get_stroke(iwnn, &next, stroke + len1, (NJ_UINT16)(size - len1 * sizeof(NJ_CHAR)));
                    if (ret0 < 0) {
                        return ret0; /*NCH_FB*/
                    }
                    /*
                     * ２回目のnjd_get_stroke()の戻り値は
                     * 実際の格納した表記文字列長が返される。
                     */
                    len1 += ret0;
                    now = next;
                }
            }
            switch (GET_LOCATION_OPERATION(result->word.stem.loc.status)) {
            case NJ_CUR_OP_COMP_EXT:
            case NJ_CUR_OP_FORE_EXT:
                /*
                 * 拡張入力検索の場合、retを更新せずにそのまま抜ける
                 * njd_get_stroke()で取得した読み文字数をそのまま使用したい為。
                 */
                break;
            default:
                ret = NJ_GET_YLEN_FROM_STEM_EXT(&result->word);
            }
        } else {
            /* 擬似辞書呼出*/
            /* 関数ポインタの設定 */
            program_dic_operation = njd_get_program_dic_func(result->word.stem.loc.handle);
            /* 擬似辞書メッセージを設定 */
            njd_init_program_dic_message(&prog_msg);
            prog_msg.word = &result->word;
            prog_msg.stroke = stroke;
            prog_msg.stroke_size = size;
            ret = (*program_dic_operation)(iwnn, NJG_OP_GET_STROKE, &prog_msg);
            if (ret < 0) {
                return NJ_SET_ERR_VAL(NJ_FUNC_PROGRAM_DIC_OPERATION, GET_ERR_FUNCVAL(ret)); /*NCH_FB*/
            }
        }
    } else {
        /* 自立語が存在しない＝付属語のみで構成された文節 */
        ret = 0;
    }

    /* 付属語については、読み文字列を使用する */
    len1 = NJ_GET_YLEN_FROM_STEM_EXT(&result->word);
    len2 = NJ_GET_YLEN_FROM_FZK(&result->word);
    if (len2 > 0) { /* 付属語が存在 */
        nj_strncpy(stroke + ret, result->word.yomi + len1, len2);
    }
    *(stroke + ret + len2) = NJ_CHAR_NUL;

    /* 読み文字配列長を設定 */
    switch (GET_LOCATION_OPERATION(result->word.stem.loc.status)) {
    case NJ_CUR_OP_COMP_EXT:
    case NJ_CUR_OP_FORE_EXT:
        /* 自立語と付属語の読み文字配列長を設定 */
        ret_len = ret + len2;
        break;
    default:
        ret_len = (NJ_INT16)(RLT_GETYOMILEN(result));
    }

    return ret_len;
}


/**
 * 候補文字列を取得する
 *
 * @param[in]   iwnn    解析情報クラス
 * @param[in]   result    変換結果
 * @param[out]  candidate 候補文字列格納バッファ
 * @param[in]   size      candidateバイトサイズ
 *
 * @retval >=0 候補文字配列長
 * @retval <0  エラー
 */
NJ_INT16 njc_get_candidate(NJ_CLASS *iwnn, NJ_RESULT *result,
                           NJ_CHAR  *candidate, NJ_UINT16 size) {

    NJ_CHAR *tmp_cand;
    NJ_RESULT now, next;
    NJ_DIC_FREQ dic_freq;
    NJ_PROGRAM_DIC_IF program_dic_operation;
    NJ_PROGRAM_DIC_MESSAGE prog_msg;
    NJ_UINT16 len1, len2;
    NJ_UINT16 cand_len, tmp_ylen, len_l, len_r;
    NJ_INT16 ret, ret0;
    NJ_UINT8 cont_num;


    /*
     * 引数チェック
     */
    len1 = RLT_GETREPRLEN(result);
    if (len1 > NJ_MAX_RESULT_LEN) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_CANDIDATE, NJ_ERR_CANDIDATE_TOO_LONG);
    }
    if (len1 == 0) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_CANDIDATE, NJ_ERR_INVALID_RESULT); /*NCH_FB*/
    }

    if (size < ((len1 + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_CANDIDATE, NJ_ERR_BUFFER_NOT_ENOUGH);
    }


    dic_freq.high = 0;
    dic_freq.base = 0;

    if (NJ_GET_KLEN_FROM_STEM(&result->word) > 0) { /* 自立語が存在する場合 */
        if (NJ_GET_TYPE_FROM_STEM(&result->word) == NJ_TYPE_UNDEFINE) {
            /* 複数文節情報から１文節(result)に合成している場合は、 */
            /* それぞれの候補文字列を取り出し、連結する。               */

            ret = njd_get_candidate(iwnn, result, candidate, size);
            if (ret < 0) {
                return ret;
            }

            len1 = nj_strlen(candidate);

            cont_num = (NJ_UINT8)(result->word.stem.loc.current_info >> 4) & 0x0F;
            if (cont_num > 1) {
                now = *result;
                while (--cont_num > 0) {
                    rlt_init(&next);
                    ret0 = njd_get_relational_word(iwnn, &now, &next, &dic_freq);
                    if (ret0 < 0) {
                        return ret0; /*NCH_FB*/
                    }

                    ret0 = njd_get_candidate(iwnn, &next, candidate + len1, (NJ_UINT16)(size - len1*sizeof(NJ_CHAR)));
                    if (ret0 < 0) {
                        return ret0; /*NCH_FB*/
                    }
                    /*
                     * ２回目のnjd_get_candidate()の戻り値は
                     * 実際の格納した表記文字列長が返される。
                     */
                    len1 += ret0;
                    now = next;
                }
            }
            ret = NJ_GET_KLEN_FROM_STEM(&result->word);
        } else if (NJ_GET_TYPE_FROM_STEM(&result->word) == NJ_TYPE_HIRAGANA) {
            /* 擬似候補 */
            len1 = NJ_GET_KLEN_FROM_STEM(&result->word);
            nj_strncpy(candidate, result->word.yomi, len1);
            *(candidate + len1) = NJ_CHAR_NUL;
            ret = len1;
        } else {
            /* 擬似辞書呼出*/
            /* 関数ポインタの設定 */
            program_dic_operation = njd_get_program_dic_func(result->word.stem.loc.handle);
            /* 擬似辞書メッセージを設定 */
            njd_init_program_dic_message(&prog_msg);
            prog_msg.word = &result->word;
            prog_msg.string = candidate;
            prog_msg.string_size = size;
            ret = (*program_dic_operation)(iwnn, NJG_OP_GET_STRING, &prog_msg);
            if (ret < 0) {
                return NJ_SET_ERR_VAL(NJ_FUNC_PROGRAM_DIC_OPERATION, GET_ERR_FUNCVAL(ret));
            }
        }
    } else {
        /* 自立語が存在しない＝付属語のみで構成された文節 */
        ret = 0;
    }

    /* 付属語については、読み文字列を使用する */
    len1 = NJ_GET_YLEN_FROM_STEM_EXT(&result->word);
    len2 = NJ_GET_YLEN_FROM_FZK(&result->word);
    if (len2 > 0) {
        /* 付属語が存在 */
        tmp_cand = candidate + ret;

        if (result->word.fzk.loc.conv_len != 0) {
            /* 付属語の読みと表記が不一致 */
            /* 不一致箇所より左の候補文字列取得 */
            len_l = result->word.fzk.loc.conv_pos - len1;
            nj_strncpy(tmp_cand, (result->word.yomi + len1), len_l);
            tmp_cand += len_l;

            /* 不一致箇所の候補文字列取得 */
            cand_len = njd_b_get_candidate_fzk(&result->word, tmp_cand,
                                               (NJ_UINT16)(size - (ret + len_l) * sizeof(NJ_CHAR)));
            tmp_cand += cand_len;

            /* 不一致箇所より右の候補文字列取得 */
            tmp_ylen = result->word.fzk.loc.conv_len + result->word.fzk.loc.conv_pos;
            len_r = len1 + len2 - tmp_ylen;
            if (0 < len_r) {
                nj_strncpy(tmp_cand, (result->word.yomi + tmp_ylen), len_r);
            }
            *(tmp_cand + len_r) = NJ_CHAR_NUL;
        } else {
            /* 付属語の読みと表記が一致 */
            nj_strncpy(tmp_cand, (result->word.yomi + len1), len2);
            *(tmp_cand + len2) = NJ_CHAR_NUL;
        }
    } else {
        /* 付属語なし */
        *(candidate + ret) = NJ_CHAR_NUL;
    }
    return (NJ_INT16)(RLT_GETREPRLEN(result));
}

