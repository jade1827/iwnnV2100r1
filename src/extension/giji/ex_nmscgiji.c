/**
 * @file
 *  [拡張] 数詞付き数字変換擬似辞書
 *
 * 数詞付き数字変換候補の作成を行う辞書。
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2009-2026 All Rights Reserved.
 */
#include "ex_nmscgiji.h"
#include "nj_ext.h"
#include "nj_dic.h"
#include "njd.h"
#include "nj_err.h"
#include "ex_nmgtabU.h"

/************************************************/
/*         define  宣  言                       */
/************************************************/
/*
 * 作成候補数字タイプ定義
 *
 * @note 値が0の数字タイプから順に数字タイプ数分候補が作成される。
 */
/** 最大数字タイプ番号 */
#define NJG_NMSC_SUUJI_MAX       4
/** 数字タイプ 漢字 */
#define NJG_NMSC_SUUJI_KAN       2
/** 数字タイプ 全角 */
#define NJG_NMSC_SUUJI_ZEN       4
/** 数字タイプ 半角 */
#define NJG_NMSC_SUUJI_HAN       3
/** 数字タイプ 全角数字＋漢字 */
#define NJG_NMSC_SUUJI_ZEN_KAN   1
/** 数字タイプ 半角数字＋漢字 */
#define NJG_NMSC_SUUJI_HAN_KAN   0

/** 数詞付き数字変換辞書頻度段階 */
#define NMSC_DIC_FREQ_DIV 63

/** 半角/全角数字+漢字候補出力不可 */
#define NMSC_SUUJI_HAN_ZEN_KAN_OFF 0
/** 半角/全角数字+漢字候補出力可能 */
#define NMSC_SUUJI_HAN_ZEN_KAN_ON  1

/**
 * 検索位置最大数定義
 *
 * @note 1候補に対して数字部分が数字タイプ数分作成する為、テーブル要素数*数字タイプ数とする。
 */
#define NJG_NMSC_CURRENT_MAX (NJG_NM_SUYM_IDX_MAX * (NJG_NMSC_SUUJI_MAX + 1))

/* 内部用マクロ定義 */
/**
 * 検索位置から作成する数字タイプを取得する
 *
 * @param[in]      x      検索位置
 * @retval                数字タイプ
 */
#define NJG_NMSC_GET_SUUJI_TYPE(x) \
    (NJ_INT16)(((x) < NJG_NM_SUYM_IDX_MAX) ? 0 : (((x) < (NJG_NM_SUYM_IDX_MAX * 2)) ? 1 :    \
               (((x) < (NJG_NM_SUYM_IDX_MAX * 3)) ? 2 : (((x) < (NJG_NM_SUYM_IDX_MAX * 4)) ? 3 : 4))))
/**
 * 次の数字タイプを取得する
 *
 * @param[in]      x      数字タイプ
 * @retval                次の数字タイプ
 */
#define NJG_NMSC_GET_NEXT_SUUJI_TYPE(x) (NJ_UINT8)(((x) >= NJG_NMSC_SUUJI_MAX) ? 0 : ((x) + 1))

/************************************************/
/*              マ ク ロ 宣 言                  */
/************************************************/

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
#define NJG_NMSC_CONV_TO_WCHAR(x)                                            \
    ((NJ_UINT16)((((NJ_UINT16)(*((NJ_UINT8*)(x))) << 8) & 0xff00) | (*(((NJ_UINT8*)(x))+1) & 0xff)))

/**
 * NJ_CHARにテーブルに定義された16bit文字をコピーする。
 *
 * @note Big Endianで2byte格納する。
 *
 * @param[in] to    コピー先 (NJ_CHAR*)
 * @param[in] from  コピー元 (NJ_UINT16/NJ_INT16)
 */
#define NJG_NMSC_COPY_INT16_TO_CHAR(to, from)                                \
    { ((NJ_UINT8*)(to))[0] = (NJ_UINT8)(((from) >> 8) & 0x00ff);        \
        ((NJ_UINT8*)(to))[1] = (NJ_UINT8)((from) & 0x00ff); }

/**
 * 検索位置上位１バイトから区切り位置を取得する
 *
 * @param[in]      x : current
 *
 * @return         区切り位置
 */
#define NJG_NMSC_GET_DIV_FROM_CUR(x) ((NJ_UINT16)(((x) >> 24) & 0xff))

/**
 * 検索位置の上位１バイトへ変換成功分割位置をセットする
 *
 * @param[out]     x : current
 * @param[in]    div : 分割位置
 *
 * @return             なし
 */
#define NJG_NMSC_SET_DIV(x, div) (*(x) = (NJ_UINT32)((*(x) & 0x00ffffff) | ((NJ_UINT32)(div) << 24)))

/**
 * 検索位置の上位から２バイト目へ数詞つながりの情報をセットする
 *
 * @param[out]     x : current
 * @param[in]   numeral : つながり数詞
 *
 * @return             なし
 */
#define NJG_NMSC_SET_FZK(x, numeral) (*(x) = (NJ_UINT32)((*(x) & 0xff00ffff) | ((NJ_UINT32)((numeral) | 0x80) << 16)))

/**
 * 検索位置の下位２バイトから検索位置を取得する
 *
 * @param[in]      x : current
 *
 * @return         検索位置
 */
#define NJG_NMSC_GET_POS_FROM_CUR(x) (NJ_UINT32)((x) & 0x0000ffff)

/**
 * 検索位置の上位２バイト目のつながり数詞候補の検索位置を取得する
 *
 * @param[in]      x : current
 *
 * @return         検索位置
 */
#define NJG_NMSC_GET_FZK_FROM_CUR(x) (NJ_UINT16)((x) >> 16 & 0x007f)

/**
 * 検索位置の上位２バイト目のつながり数詞候補のフラグを取得する
 *
 * @param[in]      x : current
 *
 * @return         = 0 つながり候補無し
 *                 = 1 つながり候補有り
 */
#define NJG_NMSC_GET_FLAG_FROM_CUR(x) (NJ_UINT16)((((x) >> 16 & 0x0080) > 0) ? 1:0)

/**
 * 数詞テーブルのinfoからつながり数詞候補のタイプを取得する
 *
 * @param[in]      x : info
 *
 * @return         検索位置
 */
#define NJG_NMSC_GET_TYPE_FROM_INFO(x) (NJ_UINT16)((x) & 0x0f00)

/**
 * 区切り位置毎頻度値をセットする
 *
 * @param[in]      x   : 頻度値格納領域
 *
 * @return         区切り位置毎の頻度値
 */
#define NJG_NMSC_SET_FREQ(x)                                            \
    (NJ_UINT32)((((NJ_UINT32)(x)[0]) << 24) | (((NJ_UINT32)(x)[1]) << 16) | (((NJ_UINT32)(x)[2]) << 8) | ((NJ_UINT32)(x)[3]))
/**
 * 区切り位置毎頻度値を取得する
 *
 * @param[out]    to  : コピー先
 * @param[in]   from1 : コピー元(１)
 * @param[in]   from2 : コピー元(２)
 *
 * @return             なし
 */
#define NJG_NMSC_GET_FREQ(to, from1, from2)                             \
    { ((NJ_UINT8*)(to))[0] = ((NJ_UINT8)(0x000000ff & (NJ_UINT32)((from1) >> 24)));   \
        ((NJ_UINT8*)(to))[1] = ((NJ_UINT8)(0x000000ff & (NJ_UINT32)((from1) >> 16))); \
        ((NJ_UINT8*)(to))[2] = ((NJ_UINT8)(0x000000ff & (NJ_UINT32)((from1) >> 8)));  \
        ((NJ_UINT8*)(to))[3] = ((NJ_UINT8)(0x000000ff & (NJ_UINT32)(from1)));         \
        ((NJ_UINT8*)(to))[4] = ((NJ_UINT8)(0x000000ff & (NJ_UINT32)((from2) >> 24))); \
        ((NJ_UINT8*)(to))[5] = ((NJ_UINT8)(0x000000ff & (NJ_UINT32)((from2) >> 16))); \
        ((NJ_UINT8*)(to))[6] = ((NJ_UINT8)(0x000000ff & (NJ_UINT32)((from2) >> 8)));  \
        ((NJ_UINT8*)(to))[7] = ((NJ_UINT8)(0x000000ff & (NJ_UINT32)(from2))); }

 /**
  * 数字繋がり候補テーブルのinfoから上位2バイト目を取得する
  *
  * @param[out]     x : info
  *
  * @return             取得結果
  */
#define NJG_NMSC_GET_FZK(x) (NJ_UINT16)((x) & (0x0f00))

 /**
  * sutypeによってcurrent_tmpを取得する
  *
  * @param[in, out]     x : current_tmp
  * @param[in]     sutype
  *
  * @return             取得結果
  */
#define NJG_NMSC_SET_SUTYPE(x, sutype) \
    (NJ_UINT32)(((sutype) == 1) ? (*(x) += NJG_NM_SUYM_IDX_MAX) : ((sutype) == 2) ? (*(x) += (NJG_NM_SUYM_IDX_MAX * 2)) : (*(x)))

/***********************************************************************
 * 構造体宣言
 ***********************************************************************/
/**
 * 旧NJ_ENV構造体の必要データ定義
 *
 * @note 旧擬似候補作成処理を流用するため、旧NJ_ENVの中の作業領域を抽出。
 */
typedef struct {
    /* 擬似候補作成時のワーク用領域 */
    NJ_UINT16 kan_data[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];   /**< 漢数字変換情報 */
    NJ_INT16 kan_len;                       /**< kan_dataのデータ長 */
    NJ_INT16 gw_len;                        /**< gijiworkの文字長 */
    NJ_CHAR   gijiwork[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];   /**< 変換ワーク領域 */

    /** 汎用ワーク領域 */
    NJ_CHAR tmp[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
} PART_OF_NJ_ENV_NMSC;

/***********************************************************************
 * 辞書インタフェース プロトタイプ宣言
 ***********************************************************************/

/***********************************************************************
 * 内部関数 プロトタイプ宣言
 ***********************************************************************/
static NJ_INT16 njg_nmsc_get_result(NJ_UINT16 request, NJ_DIC_HANDLE rule,
                                    NJ_CHAR *yomi, NJ_UINT16 len, NJ_UINT32 *current,
                                    NJ_RESULT *giji, NJ_UINT8 *max_hindo, NJ_UINT16 *current_pos, NJ_INT8 *hz_kan_flg);
static NJ_INT16 njg_nmsc_get_giji(NJ_UINT16 request, NJ_UINT16 gfpos, NJ_UINT16 gbpos,
                                  NJ_CHAR *yomi, NJ_UINT16 len, NJ_UINT32 *current,
                                   NJ_RESULT *p, NJ_UINT8 *max_hindo, NJ_UINT16 *current_pos, NJ_INT8 *hz_kan_flg);
static NJ_INT16 njg_nmsc_chk_giji(NJ_UINT16 request, NJ_CHAR *pY, NJ_UINT16 len,
                                  NJ_UINT32 *current, NJ_UINT8 *max_hindo, NJ_UINT16 *current_pos, NJ_INT8 *hz_kan_flg);
static NJ_INT16 njg_nmsc_cmp_yomi(NJ_CHAR *yomi, NJ_UINT16 len, const NJG_NUM_CONN_TBL *tbl);
static NJ_INT16 njg_nmsc_cmp_yomi_fzk(NJ_CHAR *yomi, NJ_UINT16 len, NJ_UINT16 tblidx, NJ_UINT16 cnt);
static NJ_INT16 njg_nmsc_get_candidate(NJ_WORD *word, NJ_CHAR *candidate);
static NJ_INT16 njg_nmsc_get_candidate_string(NJ_WORD *word, NJ_CHAR *candidate,
                                              const NJG_NUM_CONN_TBL *ctbl, NJ_INT16 sutype);
static NJ_INT16 njg_nmsc_get_ksuuji_ketapos(NJ_CHAR *yomi, NJ_UINT8 *yomi_len, NJ_UINT8 *tblidx);
static NJ_INT16 njg_nmsc_get_ksuuji_index_from_yomi(PART_OF_NJ_ENV_NMSC *tmp, NJ_CHAR *yomi, NJ_UINT16 ylen,
                                                    NJ_UINT16 *dlen, NJ_UINT32  *yomi_type);
static NJ_INT16 njg_nmsc_convert_ksuuji_data(NJ_UINT16 *kanpt, NJ_INT16 kan_len,
                                             NJ_CHAR *suuji_strings, NJ_INT16 suuji_size);
static NJ_INT16 njg_nmsc_get_suuji_kanji_data_from_index(PART_OF_NJ_ENV_NMSC *tmp);
static NJ_INT16 njg_nmsc_get_ksuuji_data_from_index(PART_OF_NJ_ENV_NMSC *tmp);
static NJ_INT16 njg_nmsc_cmp_suujiyomi(NJ_CHAR *yomi, NJG_SUUJI_YOMI_TBL *tbl);
static NJ_INT16 njg_nmsc_get_max_hindo(NJ_UINT8 *max_hindo, NJ_CHAR *pY, NJ_UINT16 len,
                                        NJ_UINT8 *hindo, NJ_UINT16 *pos, NJ_UINT16 *dlen);
static NJ_UINT16 njg_nmsc_search_candidate(NJ_CHAR *pYomi, NJ_UINT16 tlen, NJ_UINT32 *match_top);
static NJ_UINT16 njg_nmsc_get_table_index(NJ_UINT32 current);
static NJ_INT16 njg_nmsc_get_sutype(NJ_UINT16 request, NJ_INT16 sutype, NJ_UINT16 tblidx, NJ_INT8 hz_kan_flg);

/***********************************************************************/

/**
 * 数詞付き数字変換擬似辞書 辞書インタフェース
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
NJ_EXTERN NJ_INT16 njex_nmscgiji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message) {

    NJ_RESULT rlt;
    NJ_HINDO  hindo;
    NJ_UINT32 current = 0;
    NJ_INT16  ret;
    NJ_UINT16 len;
    NJ_UINT16 tblidx;
    NJ_UINT16 current_pos;
    NJ_UINT8  max_hindo[NJG_NM_HINDO_TBL_MAX];
    NJ_UINT8  i;
    NJ_INT8   hz_kan_flg;

    switch (request) {
    case NJG_OP_SEARCH:
        if ((message->condition->operation != NJ_CUR_OP_COMP)
            || (message->condition->mode != NJ_CUR_MODE_FREQ)) {
            /* 正引き完全一致頻度順以外は非対応 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        current_pos = 0;
        for (i = 0; i < NJG_NM_HINDO_TBL_MAX; i++) {
            max_hindo[i] = 0x00;
        }
        hz_kan_flg = NMSC_SUUJI_HAN_ZEN_KAN_OFF;

        /* 候補を作ってみる */
        ret = njg_nmsc_get_result(request, message->dicset->rHandle[0],
                                 message->condition->yomi, message->condition->ylen,
                                 &current, &rlt, max_hindo, &current_pos, &hz_kan_flg);
        if (ret == 1) {
            /* 候補作成可能 */
            message->location->loct.current = current;
            message->location->loct.top = NJG_NMSC_SET_FREQ(&max_hindo[0]);
            message->location->loct.bottom = NJG_NMSC_SET_FREQ(&max_hindo[4]);
            message->location->loct.current_cache = current_pos;
            message->location->loct.current_info = 0x10;
            /* 頻度を設定する */
            tblidx = njg_nmsc_get_table_index(current);
            hindo = CALCULATE_HINDO(num_conn_tbl[tblidx].conv_hindo,
                                    message->location->dic_freq.base, message->location->dic_freq.high,
                                    NMSC_DIC_FREQ_DIV);
            message->location->cache_freq = hindo;
            message->location->loct.status = NJ_ST_SEARCH_READY;
            message->location->loct.diff = hz_kan_flg;
            return 1;
        } else if (ret < 0) {
            /* エラー */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return ret;
        } else {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return 0;
        }

    case NJG_OP_SEARCH_NEXT:
        /* 次に作成可能な候補を求める */

        current = message->location->loct.current;
        NJG_NMSC_GET_FREQ(max_hindo, message->location->loct.top, message->location->loct.bottom);
        current_pos = message->location->loct.current_cache;
        hz_kan_flg = message->location->loct.diff;
        /* 候補を作ってみる */
        ret = njg_nmsc_get_result(request, message->dicset->rHandle[0],
                                 message->condition->yomi, message->condition->ylen,
                                 &current, &rlt, max_hindo, &current_pos, &hz_kan_flg);
        if (ret > 0) {
            /* 候補作成可能 */
            message->location->loct.current = current;
            message->location->loct.top = NJG_NMSC_SET_FREQ(&max_hindo[0]);
            message->location->loct.bottom = NJG_NMSC_SET_FREQ(&max_hindo[4]);
            message->location->loct.current_cache = current_pos;
            message->location->loct.current_info = 0x10;
            /* 頻度を設定する */
            tblidx = njg_nmsc_get_table_index(current);
            hindo = CALCULATE_HINDO(num_conn_tbl[tblidx].conv_hindo,
                                    message->location->dic_freq.base, message->location->dic_freq.high,
                                    NMSC_DIC_FREQ_DIV);
            message->location->cache_freq = hindo;
            message->location->loct.status = NJ_ST_SEARCH_READY;
            message->location->loct.diff = hz_kan_flg;
            return 1;
        } else if (ret < 0) {
            /* エラー */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return ret;
        } else {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return 0;
        }

    case NJG_OP_GET_WORD_INFO:
        /* 候補の検索位置を取得して候補を作成する */
        if (NJG_NMSC_GET_POS_FROM_CUR(message->location->loct.current) > NJG_NMSC_CURRENT_MAX) {
            /* 候補の範囲をチェック */
            return (-1);
        }
        NJG_NMSC_GET_FREQ(max_hindo, message->location->loct.top, message->location->loct.bottom);
        current_pos = message->location->loct.current_cache;
        hz_kan_flg = message->location->loct.diff;

        /* 候補を作成する */
        ret = njg_nmsc_get_result(request, message->dicset->rHandle[0],
                                 message->word->yomi, NJ_GET_YLEN_FROM_STEM(message->word),
                                 &message->location->loct.current, &rlt, max_hindo, &current_pos, &hz_kan_flg);
        if (ret > 0) {
            /* 候補作成可能なはず */
            *(message->word) = rlt.word;
            /* 頻度を設定する */
            tblidx = njg_nmsc_get_table_index(message->location->loct.current);
            hindo = CALCULATE_HINDO(num_conn_tbl[tblidx].conv_hindo,
                                    message->location->dic_freq.base, message->location->dic_freq.high,
                                    NMSC_DIC_FREQ_DIV);
            NJ_SET_FREQ_TO_STEM(message->word, hindo);
            message->word->stem.loc = message->location->loct;
            message->location->loct.diff = hz_kan_flg;
            return 0;
        } else {
            return (-1);
        }

    case NJG_OP_GET_STROKE:
        /* 読み文字列を作成する */
        len = NJ_GET_YLEN_FROM_STEM(message->word);
        if (message->stroke_size < ((len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納バッファ不足の場合はエラー */
            return (-1);
        }
        nj_strncpy(message->stroke, message->word->yomi, len);
        message->stroke[len] = NJ_CHAR_NUL;
        return (NJ_INT16)len;

    case NJG_OP_GET_STRING:
        /* 表記文字列を作成する */
        len = NJ_GET_KLEN_FROM_STEM(message->word);
        if (message->string_size < ((len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納領域に収まらない場合はエラー */
            return (-1);
        }
        ret = njg_nmsc_get_candidate(message->word, message->string);
        return ret;

    case NJG_OP_GET_ADDITIONAL:
    case NJG_OP_LEARN:
    case NJG_OP_UNDO_LEARN:
    case NJG_OP_ADD_WORD:
    case NJG_OP_DEL_WORD:
        return 0;
    default:
        break;
    }
    return (-1); /* エラー */
}

/**
 * 数詞付き数字変換候補を作成する。
 *
 * @param[in]     request     iWnnからの処理要求
 * @param[in]     rule        ルール辞書ハンドル
 * @param[in]     yomi        読み文字列
 * @param[in]     len         yomi 文字長
 * @param[in,out] current     検索位置
 * @param[out]    giji        候補格納領域
 * @param[in,out] max_hindo   頻度格納領域
 * @param[in,out] current_pos 区切り位置
 * @param[in,out] hz_kan_flg  半角/全角数字+漢字出力可否フラグ
 *
 * @retval 1  候補を作成できた
 * @retval 0  候補を作成できない
 * @retval <0 エラー
 */
static NJ_INT16 njg_nmsc_get_result(NJ_UINT16 request, NJ_DIC_HANDLE rule,
                                   NJ_CHAR *yomi, NJ_UINT16 len, NJ_UINT32 *current,
                                   NJ_RESULT *giji, NJ_UINT8 *max_hindo, NJ_UINT16 *current_pos, NJ_INT8 *hz_kan_flg) {

    NJ_UINT16 fpos, bpos;
    NJ_INT16 ret;
    NJ_INT16 i;

    /*
     * 引数チェック
     */
    if (rule == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_GIJI_RESULT, NJ_ERR_NO_RULEDIC);
    }
    if ((yomi == NULL) || (len == 0)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_GIJI_RESULT, NJ_ERR_PARAM_YOMI_NULL);
    }
    if (giji == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_GIJI_RESULT, NJ_ERR_PARAM_RESULT_NULL); /*NCH*/
    }

    /*
     * 候補の品詞番号をルール辞書から取得する
     */
    fpos = njd_r_get_hinsi(rule, NJ_HINSI_GIJI_F);  /* 前品詞：擬似 の品詞番号取得 */
    bpos = njd_r_get_hinsi(rule, NJ_HINSI_GIJI_B);  /* 後品詞：擬似 の品詞番号取得 */

    if ((fpos == 0) || (bpos == 0)) {
        /* 擬似 品詞番号取得失敗 */
        return 0; /*NCH_FB*/
    }

    /* 候補格納領域を初期化 */
    giji->operation_id = 0;
    giji->word.yomi                  = NULL;
    giji->word.stem.info1            = 0;
    giji->word.stem.info2            = 0;
    giji->word.stem.hindo            = 0;
    giji->word.stem.type             = NJ_TYPE_UNDEFINE;
    giji->word.stem.info3            = 0;
    giji->word.stem.info4            = 0;
    giji->word.stem.input_len        = 0;
    giji->word.stem.dummy            = 0;
    giji->word.stem.diff             = 0;
    giji->word.fzk.info1             = 0;
    giji->word.fzk.info2             = 0;
    giji->word.fzk.hindo             = 0;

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
    giji->word.fzk.loc.handle        = NULL;
    giji->word.fzk.loc.current       = 0;
    giji->word.fzk.loc.top           = 0;
    giji->word.fzk.loc.conv_pos      = 0;
    giji->word.fzk.loc.conv_len      = 0;

    /* 数詞付き数字変換候補取得処理 */
    ret = njg_nmsc_get_giji(request, fpos, bpos, yomi, len, current, giji, max_hindo, current_pos, hz_kan_flg);

    return ret;
}

/**
 * 数詞付き数字変換候補取得処理
 *
 * @param[in]     request     iWnnからの処理要求
 * @param[in]     gfpos       擬似品詞(擬似) 前品詞番号
 * @param[in]     gbpos       擬似品詞(擬似) 後品詞番号
 * @param[in]     yomi        候補 読み
 * @param[in]     len         読み文字長
 * @param[in,out] current     検索位置
 * @param[out]    p           候補格納バッファ
 * @param[in,out] max_hindo   頻度格納領域
 * @param[in,out] current_pos 区切り位置
 * @param[in,out] hz_kan_flg  半角/全角数字+漢字出力可否フラグ
 *
 * @retval 1  候補を作成できた
 * @retval 0  候補を作成できない
 */
static NJ_INT16 njg_nmsc_get_giji(NJ_UINT16 request, NJ_UINT16 gfpos, NJ_UINT16 gbpos,
                                 NJ_CHAR *yomi, NJ_UINT16 len, NJ_UINT32 *current,
                                 NJ_RESULT *p, NJ_UINT8 *max_hindo, NJ_UINT16 *current_pos, NJ_INT8 *hz_kan_flg) {

    NJ_UINT16 len0;

    /*
     * 候補が作成できるか、チェックする。
     */
    len0 = njg_nmsc_chk_giji(request, yomi, len, current, max_hindo, current_pos, hz_kan_flg);

    if (len0 > 0) {
        /* 候補が作成できた */
        p->operation_id = (NJ_OP_CONVERT | NJ_FUNC_SEARCH | NJ_DIC_GIJI);
        p->word.yomi = yomi;
        NJ_SET_YLEN_TO_STEM(&p->word, len);
        NJ_SET_KLEN_TO_STEM(&p->word, len0);
        NJ_SET_FPOS_TO_STEM(&p->word, gfpos);
        NJ_SET_BPOS_TO_STEM(&p->word, gbpos);
        NJ_SET_TYPE_TO_STEM(&p->word, NJ_TYPE_NONE);
        NJ_SET_INPUT_LEN_TO_STEM(&p->word, (NJ_UINT8) len);
        return 1;
    }
    return 0;
}

/**
 * 数詞付き数字変換候補作成チェック処理
 *
 * @param[in]     request     iWnnからの処理要求
 * @param[in]     pY          読み文字列
 * @param[in]     len         読み文字列の文字長
 * @param[in,out] current     検索位置
 * @param[in,out] max_hindo   頻度格納領域
 * @param[in,out] current_pos 区切り位置
 * @param[in,out] hz_kan_flg  半角/全角数字+漢字出力可否フラグ
 *
 * @retval  >0  作成できる候補の文字列長
 * @retval   0  作成できない
 */
static NJ_INT16 njg_nmsc_chk_giji(NJ_UINT16 request, NJ_CHAR *pY, NJ_UINT16 len,
                                 NJ_UINT32 *current, NJ_UINT8 *max_hindo, NJ_UINT16 *current_pos, NJ_INT8 *hz_kan_flg) {

    PART_OF_NJ_ENV_NMSC tmp;
    NJ_CHAR   *pYomi;
    NJ_CHAR   *fzk_yomi; /* 数詞のつながり文字 */
    NJ_UINT32 work;
    NJ_UINT32 num = 0;
    NJ_UINT32 current_tmp, current_max = 0;
    NJ_UINT32 yomi_type[NJG_NM_YOMI_CATEGORY];    /* １桁目読み文字タイプ */
    NJ_UINT16 len0 = 0;
    NJ_INT16  i, j, k;
    NJ_UINT16 slen = 0;
    NJ_UINT16 pos = 0, pos_tmp, pos_max = 0;
    NJ_UINT16 tlen;
    NJ_INT16  fzk_idx = 0;  /* 数詞つながり候補のインデックス番号 */
    NJ_UINT16 fzk_flg = 0;  /* 数詞つながり候補が存在するかどうか */
    NJ_UINT16 fzk_len = 0;  /* 数詞つながり候補の文字列長 */
    NJ_UINT16 div_pos;          /* 数字と数詞の区切り位置 */
    NJ_UINT16 ylen = 0;
    NJ_UINT16 dlen = 0;
    NJ_UINT16 tblidx = 0;
    NJ_UINT16 tmpidx;
    NJ_CHAR   yomibuf[NJ_MAX_LEN + NJ_TERM_LEN];
    NJ_INT16  sutype, prev_sutype;
    NJ_UINT8  hindo_max = 0;
    NJ_UINT8  hindo = 0;
    NJ_INT8   keta_tmp = 0;

    current_tmp = *current;
    pos_tmp = *current_pos;
    keta_tmp = *hz_kan_flg;
    if (request == NJG_OP_SEARCH) {
        /* 初回検索の場合 */
        sutype = 0;
        dlen = len;
        /* 全区切り位置の最高頻度格納処理 */
        while (dlen > 0) {
            len0 = 0;
            num = 0;
            ylen = dlen;

            /* 読み文字列から数字インデックスを作成 */
            slen = njg_nmsc_get_ksuuji_index_from_yomi(&tmp, pY, ylen, &dlen, yomi_type);
            if (slen <= 0) {
                continue;/* 作成できない */
            }

            /* 接続単位読み文字数算出 */
            nj_strncpy(yomibuf, pY, len);
            yomibuf[len] = NJ_CHAR_NUL;
            pos = nj_charlen(yomibuf + slen);
            if (pos > NJG_NM_HINDO_TBL_MAX) {
                /* 接続単位読み文字数が８文字を超えた */
                break;
            }

            /* 数字インデックスから数字＋漢字データを作成 */
            if (njg_nmsc_get_suuji_kanji_data_from_index(&tmp) < 0) {
                continue;/* 作成できない */
            }

            if (tmp.gw_len > NJG_NM_LIMIT_MAX_LEN) {
                /* 候補作成不可 */
                continue;
            }

            /* 数字インデックスから数字データを作成 */
            if (njg_nmsc_get_ksuuji_data_from_index(&tmp) < 0) {
                continue;/* 作成できない */ /*NCH*/
            }

            if (tmp.gw_len > NJG_NM_LIMIT_MAX_LEN) {
                /* 候補作成不可 */
                continue; /*NCH*/
            }

            /* 半角/全角数字+漢字候補出力判定 */
            if (tmp.gw_len >= 5) {
                keta_tmp = NMSC_SUUJI_HAN_ZEN_KAN_ON;
            }

            /* 変換後データ長算出 */
            /* 数字インデックスの数と漢数字(位)は一致する。*/
            len0 = (NJ_UINT16)tmp.kan_len;

            /* 数字部分の数値を取得 */
            for (i = 0; i < tmp.gw_len; i++) {
                work = 1;
                for (j = 0; j < (NJ_INT16)(tmp.gw_len - i - 1); j++) {
                    work *= 10;
                }
                num += (NJ_UINT32)(tmp.gijiwork[i] * work);
            }

            /* 接続単位読み文字のチェックを行う */
            tlen = len - slen;  /* 未変換部分の文字長  */
            pYomi = pY + slen;  /* 未変換部分の読み    */
            if ((slen <= 0) || (tlen <= 0)) {
                continue;
            }

            /* 数字読み文字と接続単位読み文字に分解できた */
            for (k = 0; k < tlen; k++) {
                /* 接続単位読み文字とテーブルの読みが一致する候補の先頭位置を２分検索する */
                if (njg_nmsc_search_candidate(pYomi, tlen - k, &current_tmp) != 1) {
                    continue;
                }

                /* 候補の範囲チェックを行う */
                while (current_tmp < NJG_NM_SUYM_IDX_MAX) {
                    tblidx = njg_nmsc_get_table_index(current_tmp);
                    if (tblidx == NJG_NM_DUMY_IDX_NUM) {
                        /* ダミー候補が出現した */
                        current_tmp = 0;
                        break;
                    }
                    if (tblidx >= NJG_NM_CONN_TBL_MAX) {
                        /* 不正値 */
                        return 0; /*NCH*/
                    }

                    /* 数字部分１桁目チェック */
                    for (i = 0; i < NJG_NM_YOMI_CATEGORY; i++) {
                        if (yomi_type[i] != 0) {
                            if (NJG_NM_IS_CHK_YOMI_CONV(yomi_type[i], num_conn_tbl[tblidx].info2[i]) != 0) {
                                break;
                            }
                        }
                    }
                    if (i != NJG_NM_YOMI_CATEGORY) {
                        /* 範囲チェックOKなら処理結果を作成 */
                        if ((NJG_NM_IS_CHK_CONV(num_conn_tbl[tblidx].info) == 0) ||
                            ((NJG_NM_IS_CHK_CONV(num_conn_tbl[tblidx].info) == NJG_NM_CHK_CONV_MASK) && (NJG_NM_IS_RANGE(num, tblidx) == 1))) {
                            /* 漢全半で出力を選択 */
                            sutype = njg_nmsc_get_sutype(request, sutype, tblidx, keta_tmp);
                            if (sutype >= 0) {
                                /* 数詞つながり候補の有無 */
                                if (k > 0) {
                                    /* kが1以上の時点で読みを縮小しているため数詞より後ろに文字はある */
                                    fzk_yomi = pYomi + num_conn_tbl[tblidx].yomi_len;
                                    fzk_len = tlen - num_conn_tbl[tblidx].yomi_len;
                                    /* 数詞つながり候補を検索 */
                                    fzk_idx = njg_nmsc_cmp_yomi_fzk(fzk_yomi, fzk_len, tblidx, 0);

                                    if (fzk_idx >= 0) {
                                        /* 候補作成可 */
                                        NJG_NMSC_SET_DIV(&current_tmp, slen);
                                        NJG_NMSC_SET_FZK(&current_tmp, fzk_idx);
                                        NJG_NMSC_SET_SUTYPE(&current_tmp, sutype);
                                        break;
                                    }
                                } else {
                                    /* 候補作成可 */
                                    NJG_NMSC_SET_DIV(&current_tmp, slen);
                                    NJG_NMSC_SET_SUTYPE(&current_tmp, sutype);
                                    break;
                                }
                            }
                        }
                    }
                    current_tmp++;
                }
                /* 候補作成可 */
                if (current_tmp != 0) {
                    /* 頻度格納処理 */
                    hindo = num_conn_tbl[suym_idx_tbl[NJG_NMSC_GET_POS_FROM_CUR(current_tmp) % NJG_NM_SUYM_IDX_MAX]].conv_hindo + 1;
                    max_hindo[pos - 1] = hindo;
                    if (hindo_max < hindo) {
                        /* 候補作成を行う検索位置の更新 */
                        hindo_max = hindo;
                        pos_max = pos;
                        current_max = current_tmp;
                    }
                    break;
                }
            }
        }
        if (hindo_max == 0) {
            /* 全区切り位置で候補作成不可 */
            return 0;
        }
        /* 頻度値更新 */
        pos = pos_max;
        current_tmp = current_max;

        tmpidx = (NJG_NMSC_GET_POS_FROM_CUR(current_tmp) % NJG_NM_SUYM_IDX_MAX) + 1;
        if (tmpidx == NJG_NM_SUYM_IDX_MAX) {
            /* 不正値 */
            return 0; /*NCH*/
        }
        tblidx = suym_idx_tbl[tmpidx];
        if (tblidx == NJG_NM_DUMY_IDX_NUM) {
            /* ダミー候補が出現した */
            max_hindo[pos - 1] = 0;
        } else if (tblidx < NJG_NM_CONN_TBL_MAX) {
            max_hindo[pos - 1] = num_conn_tbl[tblidx].conv_hindo + 1;
        } else {
            /* 不正値 */
            return 0; /*NCH*/
        }
    } else if (request == NJG_OP_SEARCH_NEXT){
        /* 次回検索の場合 */

        /* 作成する数字タイプ */
        prev_sutype = NJG_NMSC_GET_SUUJI_TYPE(NJG_NMSC_GET_POS_FROM_CUR(current_tmp));
        tblidx = njg_nmsc_get_table_index(current_tmp);

        /* 漢全半で出力を選択 */
        sutype = njg_nmsc_get_sutype(request, prev_sutype, tblidx, keta_tmp);

        if (sutype == 0) {
            /* 数詞つながり候補があるときのみ取得する */
            if (NJG_NMSC_GET_FLAG_FROM_CUR(current_tmp) > 0) {
                div_pos = NJG_NMSC_GET_DIV_FROM_CUR(current_tmp);
                fzk_flg = NJG_NMSC_GET_FLAG_FROM_CUR(current_tmp);
                fzk_idx = NJG_NMSC_GET_FZK_FROM_CUR(current_tmp);
                /* 数詞以降の文字と数詞がつながるか */
                fzk_yomi = pY + div_pos + num_conn_tbl[tblidx].yomi_len;
                fzk_len = len - div_pos - num_conn_tbl[tblidx].yomi_len;
                /* 数詞つながり候補を検索 */
                fzk_idx = njg_nmsc_cmp_yomi_fzk(fzk_yomi, fzk_len, tblidx, fzk_idx + 1);
                current_tmp = NJG_NMSC_GET_POS_FROM_CUR(current_tmp) % NJG_NM_SUYM_IDX_MAX;

                if (fzk_idx >= 0) {
                    /* 漢全半で出力を選択 */
                    sutype = njg_nmsc_get_sutype(NJG_OP_SEARCH, sutype, tblidx, keta_tmp);
                    if (sutype >= 0) {
                        /* 候補作成可 */
                        NJG_NMSC_SET_DIV(&current_tmp, div_pos);
                        NJG_NMSC_SET_FZK(&current_tmp, fzk_idx);
                        NJG_NMSC_SET_SUTYPE(&current_tmp, sutype);

                        /* 作成する候補の文字列長がNJ_MAX_RESULT_LEN を超えていなければ、候補作成可 */
                        len0 += num_conn_tbl[tblidx].kouho_len;
                        if (len0 <= NJ_MAX_RESULT_LEN) {
                            *current = current_tmp;
                            return len0;
                        }
                    }
                }
            } else {
                current_tmp = NJG_NMSC_GET_POS_FROM_CUR(current_tmp) % NJG_NM_SUYM_IDX_MAX;
            }

            while (njg_nmsc_get_max_hindo(max_hindo, pY, len, &hindo, &pos, &ylen) != 0) {
                /* 頻度格納領域に頻度値が格納されている */
                /* 読み文字列から数字インデックスを作成 */
                slen = njg_nmsc_get_ksuuji_index_from_yomi(&tmp, pY, ylen, &dlen, yomi_type);

                /* 数字インデックスから数字データを作成 */
                njg_nmsc_get_ksuuji_data_from_index(&tmp);

                /* 半角/全角数字+漢字候補出力判定 */
                if (tmp.gw_len >= 5) {
                    keta_tmp = NMSC_SUUJI_HAN_ZEN_KAN_ON;
                }

                /* 変換後データ長算出 */
                /* 数字インデックスの数と漢数字(位)は一致する。*/
                len0 = (NJ_UINT16)tmp.kan_len;

                /* 数字部分の数値を取得 */
                for (i = 0; i < tmp.gw_len; i++) {
                    work = 1;
                    for (j = 0; j < (NJ_INT16)(tmp.gw_len - i - 1); j++) {
                        work *= 10;
                    }
                    num += (NJ_UINT32)(tmp.gijiwork[i] * work);
                }

                if (pos == pos_tmp) {
                    /* 検索する区切り位置が前回と同じ */
                    current_tmp++;

                    tmpidx = (NJG_NMSC_GET_POS_FROM_CUR(current_tmp) % NJG_NM_SUYM_IDX_MAX) + 1;
                    if (tmpidx == NJG_NM_SUYM_IDX_MAX) {
                        /* 不正値 */
                        return 0; /*NCH*/
                    }
                    /* 頻度値更新 */
                    tblidx = suym_idx_tbl[tmpidx];
                    if (tblidx == NJG_NM_DUMY_IDX_NUM) {
                        /* ダミー候補が出現した */
                        max_hindo[pos - 1] = 0;
                    } else if (tblidx < NJG_NM_CONN_TBL_MAX) {
                        max_hindo[pos - 1] = num_conn_tbl[tblidx].conv_hindo + 1;
                    } else {
                        /* 不正値 */
                        return 0; /*NCH*/
                    }

                    tblidx = njg_nmsc_get_table_index(current_tmp);
                    /* 数字部分１桁目チェック */
                    for (i = 0; i < NJG_NM_YOMI_CATEGORY; i++) {
                        if (yomi_type[i] != 0) {
                            if (NJG_NM_IS_CHK_YOMI_CONV(yomi_type[i], num_conn_tbl[tblidx].info2[i]) != 0) {
                                break;
                            }
                        }
                    }
                    if (i != NJG_NM_YOMI_CATEGORY) {
                        /* 範囲チェックOKなら処理結果を作成 */
                        if ((NJG_NM_IS_CHK_CONV(num_conn_tbl[tblidx].info) == 0) ||
                            ((NJG_NM_IS_CHK_CONV(num_conn_tbl[tblidx].info) == NJG_NM_CHK_CONV_MASK) && (NJG_NM_IS_RANGE(num, tblidx) == 1))) {
                            /* 漢全半で出力を選択 */
                            sutype = njg_nmsc_get_sutype(NJG_OP_SEARCH, sutype, tblidx, keta_tmp);
                            if (sutype >= 0) {
                                /* 数詞つながり候補の有無 */
                                if (fzk_flg > 0) {
                                    fzk_yomi = pY + slen + num_conn_tbl[tblidx].yomi_len;
                                    fzk_len = len - slen - num_conn_tbl[tblidx].yomi_len;
                                    /* 数詞つながり候補を検索 */
                                    fzk_idx = njg_nmsc_cmp_yomi_fzk(fzk_yomi, fzk_len, tblidx, 0);
                                    if (fzk_idx >= 0) {
                                        /* 候補作成可 */
                                        NJG_NMSC_SET_DIV(&current_tmp, slen);
                                        NJG_NMSC_SET_FZK(&current_tmp, fzk_idx);
                                        NJG_NMSC_SET_SUTYPE(&current_tmp, sutype);
                                        break;
                                    }
                                } else {
                                    /* 候補作成可 */
                                    NJG_NMSC_SET_DIV(&current_tmp, slen);
                                    NJG_NMSC_SET_SUTYPE(&current_tmp, sutype);
                                    break;
                                }
                            }
                        }
                    }
                } else {
                    /* 検索する区切り位置が前回から異なる */
                    tlen = len - slen;
                    nj_strncpy(yomibuf, pY, len);
                    yomibuf[len] = NJ_CHAR_NUL;
                    pYomi = yomibuf + slen;

                    for (k = 0; k < tlen; k++) {
                        /* 接続単位読み文字とテーブルの読みが一致する候補の先頭位置を２分検索する */
                        if (njg_nmsc_search_candidate(pYomi, tlen - k, &current_tmp) != 1) {
                            continue;
                        }

                        /* 候補の範囲チェックを行う */
                        while (current_tmp < NJG_NM_SUYM_IDX_MAX) {
                            tblidx = njg_nmsc_get_table_index(current_tmp);
                            if (tblidx == NJG_NM_DUMY_IDX_NUM) {
                                /* ダミー候補が出現した */
                                break; /*NCH*/
                            }
                            if (tblidx >= NJG_NM_CONN_TBL_MAX) {
                                /* 不正値 */
                                return 0; /*NCH*/
                            }
                            /* 頻度チェック */
                            if (hindo >= (num_conn_tbl[tblidx].conv_hindo + 1)) {
                                break;
                            }
                            current_tmp++;
                        }
                        if ((current_tmp >= (NJG_NM_SUYM_IDX_MAX - 1)) ||
                            (tblidx == NJG_NM_DUMY_IDX_NUM)) {
                            /* 頻度が一致する候補を検索できなかった */
                            max_hindo[pos - 1] = 0; /*NCH*/
                            pos_tmp = pos; /*NCH*/
                            continue; /*NCH*/
                        }
                        /* 頻度値更新 */
                        tmpidx = suym_idx_tbl[current_tmp + 1];
                        if (tmpidx == NJG_NM_DUMY_IDX_NUM) {
                            /* ダミー候補が出現した */
                            max_hindo[pos - 1] = 0;
                        } else if (tmpidx < NJG_NM_CONN_TBL_MAX) { /*NCH*/
                            max_hindo[pos - 1] = num_conn_tbl[tmpidx].conv_hindo + 1; /*NCH*/
                        } else {
                            /* 不正値 */
                            return 0; /*NCH*/
                        }

                        /* 数字部分１桁目チェック */
                        for (i = 0; i < NJG_NM_YOMI_CATEGORY; i++) {
                            if (yomi_type[i] != 0) {
                                if (NJG_NM_IS_CHK_YOMI_CONV(yomi_type[i], num_conn_tbl[tblidx].info2[i]) != 0) {
                                    break;
                                }
                            }
                        }
                        if (i != NJG_NM_YOMI_CATEGORY) {
                            /* 範囲チェックOKなら処理結果を作成 */
                            if ((NJG_NM_IS_CHK_CONV(num_conn_tbl[tblidx].info) == 0) ||
                                ((NJG_NM_IS_CHK_CONV(num_conn_tbl[tblidx].info) == NJG_NM_CHK_CONV_MASK) && (NJG_NM_IS_RANGE(num, tblidx) == 1))) { /*NCH*/
                                /* 漢全半で出力を選択 */
                                sutype = njg_nmsc_get_sutype(NJG_OP_SEARCH, sutype, tblidx, keta_tmp);
                                if (sutype >= 0) {
                                    /* 数詞つながり候補の有無 */
                                    if (k > 0) {
                                        /* kが1以上の時点で読みを縮小しているため数詞より後ろに文字はある */
                                        fzk_yomi = pYomi + num_conn_tbl[tblidx].yomi_len;
                                        fzk_len = len - slen - num_conn_tbl[tblidx].yomi_len;
                                        /* 数詞つながり候補を検索 */
                                        fzk_idx = njg_nmsc_cmp_yomi_fzk(fzk_yomi, fzk_len, tblidx, 0);

                                        if (fzk_idx >= 0) {
                                            /* 候補作成可 */
                                            NJG_NMSC_SET_DIV(&current_tmp, slen);
                                            NJG_NMSC_SET_FZK(&current_tmp, fzk_idx);
                                            NJG_NMSC_SET_SUTYPE(&current_tmp, sutype);
                                            break;
                                        }
                                    } else {
                                        /* 候補作成可 */
                                        NJG_NMSC_SET_DIV(&current_tmp, slen);
                                        NJG_NMSC_SET_SUTYPE(&current_tmp, sutype);
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    if (k == tlen) {
                        /* 候補を検索できなかった */
                        max_hindo[pos - 1] = 0; /*NCH*/
                        pos_tmp = pos; /*NCH*/
                        continue; /*NCH*/
                    }
                    break;
                }
            }
            if (hindo == 0) {
                /* 全区切り位置で候補作成不可 */
                return 0;
            }
        } else {
            /* sutypeが0以外の場合 */

            /*
             * 次回検索で作成する数字タイプが0以外の場合は0と同じ候補の為、
             * 検索位置を数字タイプ0以外の値に設定するのみ(チェックは不要)
             */
            current_tmp += (NJG_NM_SUYM_IDX_MAX * (sutype - prev_sutype));
            pos = *current_pos;
        }
    } else if (request == NJG_OP_GET_WORD_INFO) {
        /* 単語情報取得 */

        /* 作成する数字タイプ */
        sutype = NJG_NMSC_GET_SUUJI_TYPE(NJG_NMSC_GET_POS_FROM_CUR(current_tmp));

        /* 区切り位置は前回と同じ */
        ylen = NJG_NMSC_GET_DIV_FROM_CUR(current_tmp);

        /* 読み文字列から数字インデックスを作成 */
        slen = njg_nmsc_get_ksuuji_index_from_yomi(&tmp, pY, ylen, &dlen, yomi_type);

        if (sutype == NJG_NMSC_SUUJI_KAN) {
            /* 変換後データ長算出 */
            /* 数字インデックスの数と漢数字(位)は一致する。*/
            len0 = (NJ_UINT16)tmp.kan_len;
        } else if ((sutype == NJG_NMSC_SUUJI_ZEN_KAN) || (sutype == NJG_NMSC_SUUJI_HAN_KAN)) {
            /* 数字インデックスから数字＋漢字データを作成 */
            njg_nmsc_get_suuji_kanji_data_from_index(&tmp);

            /* 作成した候補文字長格納 */
            len0 = tmp.gw_len;
        } else {
            /* 数字インデックスから数字データを作成 */
            njg_nmsc_get_ksuuji_data_from_index(&tmp);

            /* 作成した候補文字長格納 */
            len0 = tmp.gw_len;
        }

        pos = *current_pos;
    } else {
        /* 初回検索、次回検索、単語情報取得以外 */
        return 0; /*NCH*/
    }
    /* 作成する候補の文字列長がNJ_MAX_RESULT_LEN を超えていなければ、候補作成可 */
    tblidx = njg_nmsc_get_table_index(current_tmp);
    len0 += num_conn_tbl[tblidx].kouho_len;
    if ((NJG_NMSC_GET_FLAG_FROM_CUR(current_tmp)) > 0) {
        fzk_idx = NJG_NMSC_GET_FZK_FROM_CUR(current_tmp);
        switch (NJG_NMSC_GET_TYPE_FROM_INFO(num_conn_tbl[tblidx].info)) {
        case NJG_NM_FZK_A:
            len0 += nmgiji_suushi_fzk_tbl_A[fzk_idx].hyouki_len;
            break;
        case NJG_NM_FZK_B:
            len0 += nmgiji_suushi_fzk_tbl_B[fzk_idx].hyouki_len;
            break;
        case NJG_NM_FZK_C:
            len0 += nmgiji_suushi_fzk_tbl_C[fzk_idx].hyouki_len;
            break;
        case NJG_NM_FZK_D:
            len0 += nmgiji_suushi_fzk_tbl_D[fzk_idx].hyouki_len;
            break;
        }
    }
    if (len0 <= NJ_MAX_RESULT_LEN) {
        *current_pos = pos;
        *current = current_tmp;
        *hz_kan_flg = keta_tmp;
        return len0;
    }
    return 0; /*NCH_FB*/
}


/**
 * 読み文字比較処理
 *
 * @param[in]  yomi   読み文字列
 * @param[in]  len    読み文字列長
 * @param[in]  tbl    数字繋がり候補テーブル
 *
 * @retval  >0     読み文字列 > テーブル読み文字列
 * @retval  =0     読み文字列 = テーブル読み文字列
 * @retval  <0     読み文字列 < テーブル読み文字列
 */
static NJ_INT16 njg_nmsc_cmp_yomi(NJ_CHAR *yomi, NJ_UINT16 len, const NJG_NUM_CONN_TBL *tbl) {

    NJ_CHAR tblyomi[NJG_NM_YOMI_MAX + NJ_TERM_LEN];
    NJ_CHAR yomibuf[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
    NJ_CHAR* dst;
    NJ_UINT16 i;

    /* テーブル読み文字を格納 */
    dst = tblyomi;
    for (i = 0; i < (NJ_UINT16)((tbl->yomi_len * sizeof(NJ_CHAR)) / sizeof(NJ_UINT16)); i++) {
        NJG_NMSC_COPY_INT16_TO_CHAR(dst, tbl->yomi[i]);
        dst++;
    }
    *dst = NJ_CHAR_NUL;

    /* 残りの読み文字を格納 */
    nj_strncpy(yomibuf, yomi, len);
    yomibuf[len] = NJ_CHAR_NUL;

    return nj_strcmp(yomibuf, tblyomi);
}

/**
 * 読み文字比較処理
 *
 * @param[in]  yomi   読み文字列
 * @param[in]  len    変換部分読み文字列長
 * @param[in]  tblidx 数詞のインデックス番号
 * @param[in]  cnt    検索開始位置
 *
 * @retval  >=  0  数詞つながり候補のインデックス番号
 *           = -1  数詞つながり候補なし
 */
static NJ_INT16 njg_nmsc_cmp_yomi_fzk(NJ_CHAR *yomi, NJ_UINT16 len,  NJ_UINT16 tblidx, NJ_UINT16 cnt) {

    NJG_SUUSHI_FZK_TBL *fzk_tbl;
    NJ_CHAR tblyomi[NJG_NM_YOMI_MAX + NJ_TERM_LEN];
    NJ_CHAR yomibuf[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
    NJ_CHAR* dst;
    NJ_INT16 i;
    NJ_INT16 ret = (-1);
    NJ_UINT16 loop_max, loop_cnt;

    switch (NJG_NMSC_GET_FZK(num_conn_tbl[tblidx].info)) {
    case NJG_NM_FZK_A:
        loop_max = NJG_NM_SUUSHI_FZK_TBL_A;
        fzk_tbl = (NJG_SUUSHI_FZK_TBL*)nmgiji_suushi_fzk_tbl_A;
        break;
    case NJG_NM_FZK_B:
        loop_max = NJG_NM_SUUSHI_FZK_TBL_B;
        fzk_tbl = (NJG_SUUSHI_FZK_TBL*)nmgiji_suushi_fzk_tbl_B;
        break;
    case NJG_NM_FZK_C:
        loop_max = NJG_NM_SUUSHI_FZK_TBL_C;
        fzk_tbl = (NJG_SUUSHI_FZK_TBL*)nmgiji_suushi_fzk_tbl_C;
        break;
    case NJG_NM_FZK_D:
        loop_max = NJG_NM_SUUSHI_FZK_TBL_D;
        fzk_tbl = (NJG_SUUSHI_FZK_TBL*)nmgiji_suushi_fzk_tbl_D;
        break;
    default:
        return ret;
    }

    /* テーブル読み文字を格納 */
    for (loop_cnt = cnt; loop_cnt < loop_max; loop_cnt++) {
        dst = tblyomi;
        for (i = 0; i < fzk_tbl[loop_cnt].yomi_len; i++) {
            NJG_NMSC_COPY_INT16_TO_CHAR(dst, fzk_tbl[loop_cnt].yomi[i]);
            dst++;
        }
        *dst = NJ_CHAR_NUL;

        /* 残りの読み文字を格納 */
        nj_strncpy(yomibuf, yomi, len);
        yomibuf[len] = NJ_CHAR_NUL;

        if (nj_strcmp(yomibuf, tblyomi) == 0) {
            ret = loop_cnt;
            break;
        }
    }

    return ret;
}

/**
 * 候補表記取得
 *
 * @param[in]  word       文節情報
 * @param[out] candidate  表記文字列格納バッファ
 *
 * @return  格納文字列の文字配列長
 */
static NJ_INT16 njg_nmsc_get_candidate(NJ_WORD *word, NJ_CHAR *candidate) {

    NJ_INT16 len = 0;
    NJ_UINT16 tblidx;
    NJ_INT16 sutype;

    /* 検索位置から数字繋がり候補テーブル要素番号、数字部分タイプを取得 */
    tblidx = njg_nmsc_get_table_index(word->stem.loc.current);
    sutype = NJG_NMSC_GET_SUUJI_TYPE(NJG_NMSC_GET_POS_FROM_CUR(word->stem.loc.current));

    /* 候補表記取得 */
    len = njg_nmsc_get_candidate_string(word, candidate, &num_conn_tbl[tblidx], sutype);

    return len;
}

/**
 * 数詞付き数字変換候補の共通作成処理
 *
 * @param[in]  word      文節情報
 * @param[out] candidate 候補文字列格納領域
 * @param[in]  ctbl      数字繋がり候補作成テーブル
 *                       作成する候補のテーブルのみセットされる。
 * @param[in]  sutype    数字部分タイプ
 *
 * @retval >=0  格納した候補文字列文字長
 * @retval <0   エラー
 */
static NJ_INT16 njg_nmsc_get_candidate_string(NJ_WORD *word, NJ_CHAR *candidate,
                                              const NJG_NUM_CONN_TBL *ctbl, NJ_INT16 sutype) {

    const NJG_SUUSHI_FZK_TBL *nmgiji_suushi_fzk_tbl;
    NJ_CHAR   *yomi;
    NJ_CHAR   *dst;
    NJ_UINT32  yomi_type[NJG_NM_YOMI_CATEGORY];
    const NJ_UINT16 *giji_tbl;
    PART_OF_NJ_ENV_NMSC tmp;
    NJ_UINT16 len, cnt;
    NJ_UINT16 i;
    NJ_INT16 ret;
    NJ_UINT16 slen = 0;
    NJ_UINT16  dlen;
    NJ_INT16  index;
    NJ_UINT16 fzk_index;
    NJ_UINT16 fzk_tblidx;
    NJ_UINT16 fzk_type;
    NJ_INT16  ret_len;
    NJ_UINT8  yomi_len;
    NJ_UINT8  tblidx = 0;

    yomi = word->yomi;
    dst = candidate;
    len = NJG_NMSC_GET_DIV_FROM_CUR(word->stem.loc.current);

    if (sutype == NJG_NMSC_SUUJI_KAN) {
        /* 数字部分が漢数字(位)の場合 */
        for (cnt = 0; cnt < len;) {
            if ((ret = njg_nmsc_get_ksuuji_ketapos((yomi + cnt), &yomi_len, &tblidx)) > 0) {
                if (ret <= 9) { /* 1から9の数字*/
                    NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_suuji_tbl[NJG_NM_SUUJI_TBL_KAN][ret]);
                } else if (ret == 20) {
                    /* 20「はつ」*/
                    NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_suuji_tbl[NJG_NM_SUUJI_TBL_KAN][2]);
                    dst++;
                    NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_kurai_ksuuji_table[0]);

                } else {
                    switch (ret) {
                    case NJG_NM_KETA_JYUU: /* 十 */
                        NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_kurai_ksuuji_table[0]);
                        break;
                    case NJG_NM_KETA_HYAKU: /* 百 */
                        NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_kurai_ksuuji_table[1]);
                        break;
                    case NJG_NM_KETA_SEN: /* 千 */
                    case NJG_NM_KETA_ZEN: /* 千 */
                        NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_kurai_ksuuji_table[2]);
                        break;
                    case NJG_NM_KETA_MAN: /* 万  */
                        NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_kurai_ksuuji_table[3]);
                        break;
                    case NJG_NM_KETA_OKU: /* 億  */
                        NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_kurai_ksuuji_table[4]);
                        break;
                    case NJG_NM_KETA_REI: /* 零 */
                        NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_zero_ksuuji_table[0]);
                        break;
                    case NJG_NM_KETA_ZERO: /* ゼロ */
                        NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_zero_ksuuji_table[1]);
                        dst++;
                        NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_zero_ksuuji_table[2]);
                        break;
                    default:
                        /* テーブルの設定値エラーとして変換対象外とする */
                        return (-1); /*NCH*/
                    }
                }
                dst++;
                cnt += (NJ_UINT16)yomi_len;
            } else {
                /* テーブルと一致しないため変換対象外とする */
                return (-1); /*NCH_FB*/
            }
        }
    } else if ((sutype == NJG_NMSC_SUUJI_ZEN_KAN) || (sutype == NJG_NMSC_SUUJI_HAN_KAN)) {
        /* 数字＋漢字の場合 */
        if (sutype == NJG_NMSC_SUUJI_ZEN_KAN) {
            giji_tbl = nmgiji_suuji_tbl[NJG_NM_SUUJI_TBL_ZEN];
        } else {
            giji_tbl = nmgiji_suuji_tbl[NJG_NM_SUUJI_TBL_HAN];
        }

        /* 読み文字列から数字インデックスを作成 */
        slen = njg_nmsc_get_ksuuji_index_from_yomi(&tmp, yomi, len, &dlen, yomi_type);
        if (slen <= 0) {
            return (-1); /*NCH*/
        }

        /* 数字インデックスから数字＋漢字データを作成 */
        if (njg_nmsc_get_suuji_kanji_data_from_index(&tmp) < 0) {
            return (-1); /*NCH*/
        }

        if (tmp.gw_len > NJG_NM_LIMIT_MAX_LEN) {
            /* 候補作成不可 */
            return (-1); /*NCH*/
        }

        /* 数字データから、数字候補テーブル取り出す */
        for (i = 0; i < tmp.gw_len; i++) {
            if (tmp.gijiwork[i] == NJG_NM_KETA_MAN) {
                NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_kurai_ksuuji_table[3]);
                dst++;
            } else if (tmp.gijiwork[i] == NJG_NM_KETA_OKU) {
                NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_kurai_ksuuji_table[4]);
                dst++;
            } else {
                index = (NJ_INT16)(tmp.gijiwork[i] & 0xff);

                if (giji_tbl[index] != 0) {
                    NJG_NMSC_COPY_INT16_TO_CHAR(dst, giji_tbl[index]);
                    dst++;
                } else {
                    return (-1);/* 作成できない */ /*NCH*/
                }
            }
        }
    } else {
        /* 数字部分が数字文字の場合 */
        if (sutype == NJG_NMSC_SUUJI_ZEN) {
            giji_tbl = nmgiji_suuji_tbl[NJG_NM_SUUJI_TBL_ZEN];
        } else {
            giji_tbl = nmgiji_suuji_tbl[NJG_NM_SUUJI_TBL_HAN];
        }

        /* 読み文字列から数字インデックスを作成 */
        slen = njg_nmsc_get_ksuuji_index_from_yomi(&tmp, yomi, len, &dlen, yomi_type);
        if (slen <= 0) {
            return (-1); /*NCH*/
        }

        /* 数字インデックスから数字データを作成 */
        if (njg_nmsc_get_ksuuji_data_from_index(&tmp) < 0) {
            return (-1); /*NCH*/
        }

        if (tmp.gw_len > NJG_NM_LIMIT_MAX_LEN) {
            /* 候補作成不可 */
            return (-1); /*NCH*/
        }

        /* 数字データから、数字候補テーブル取り出す */
        for (i = 0; i < tmp.gw_len; i++) {
            index = (NJ_INT16)(tmp.gijiwork[i] & 0xff);

            if (giji_tbl[index] != 0) {
                NJG_NMSC_COPY_INT16_TO_CHAR(dst, giji_tbl[index]);
                dst++;
            } else {
                return (-1);/* 作成できない */ /*NCH*/
            }
        }
    }

    /* 数字繋がり部分を格納 */
    for (i = 0; i < (NJ_UINT16)ctbl->kouho_len; i++) {
        NJG_NMSC_COPY_INT16_TO_CHAR(dst, ctbl->kouho[i]);
        dst++;
    }

    if (NJG_NMSC_GET_FLAG_FROM_CUR(word->stem.loc.current) != 0) {
        fzk_index = NJG_NMSC_GET_FZK_FROM_CUR(word->stem.loc.current);
        fzk_tblidx = njg_nmsc_get_table_index(word->stem.loc.current);
        fzk_type = NJG_NMSC_GET_TYPE_FROM_INFO(num_conn_tbl[fzk_tblidx].info);
        switch (fzk_type) {
        case NJG_NM_FZK_A:
            nmgiji_suushi_fzk_tbl = nmgiji_suushi_fzk_tbl_A;
            break;
        case NJG_NM_FZK_B:
            nmgiji_suushi_fzk_tbl = nmgiji_suushi_fzk_tbl_B;
            break;
        case NJG_NM_FZK_C:
            nmgiji_suushi_fzk_tbl = nmgiji_suushi_fzk_tbl_C;
            break;
        case NJG_NM_FZK_D:
            nmgiji_suushi_fzk_tbl = nmgiji_suushi_fzk_tbl_D;
            break;
        default:
            return (-1); /*NCH*/
        }
        for (i = 0; i < nmgiji_suushi_fzk_tbl[fzk_index].hyouki_len; i++) {
            NJG_NMSC_COPY_INT16_TO_CHAR(dst, nmgiji_suushi_fzk_tbl[fzk_index].hyouki[i]);
            dst++;
        }
        *dst = NJ_CHAR_NUL;
        /* 成功 */
        ret_len = (NJ_INT16)NJ_GET_KLEN_FROM_STEM(word);
    } else {
        *dst = NJ_CHAR_NUL;
        ret_len = (NJ_INT16)NJ_GET_KLEN_FROM_STEM(word);
    }
    /* 成功 */
    return ret_len;
}

/**
 * giji_suuji_yomi_tbl[]を基に読み文字を検索し、
 * 数字に置き換えられる読み文字数を返す。
 *
 * @param[in]  yomi      数字読み文字列
 * @param[out] yomi_len  数字に置き換えた読み文字の文字配列数
 * @param[out] tblidx    数字に置き換えた読み文字の数字読み文字テーブルインデックス番号
 *
 * @retval >1   置き換える数字(Hexデータ)。giji_suuji_yomi_tbl[].ketaposを返す。
 * @retval <=0  テーブル不一致
 */
static NJ_INT16 njg_nmsc_get_ksuuji_ketapos(NJ_CHAR *yomi, NJ_UINT8 *yomi_len, NJ_UINT8 *tblidx) {

    NJG_SUUJI_YOMI_TBL* ptr;
    NJ_CHAR* pY;
    NJ_INT16 ret;

    /* 数字読みテーブルを検索 */
    ptr = (NJG_SUUJI_YOMI_TBL *)nmgiji_suuji_yomi_tbl;

    /*
     * 数字読みテーブル単位で、読み文字の一致チェックを行う。
     * テーブルに合わせて、UINT16でチェックする。
     */
    while (ptr->ketapos > 0) {
        /* 読み文字の取り出し */
        pY = yomi;

        ret = njg_nmsc_cmp_suujiyomi(pY, ptr);
        /*
         * 比較結果
         */
        if (ret == 0) {
            /* 検索一致 */
            *yomi_len = (NJ_UINT8)ptr->len;
            return ptr->ketapos;
        } else {
            if ((ret > 0) && (NJG_NMSC_CONV_TO_WCHAR(yomi) != ptr->yomi[0])) {
                /* 降順にソートされているため，yomi の方が大きければ
                 * それ以上検索する必要はない．
                 */
                return (-1);
            }
        }
        /* 次の数字読みテーブル */
        ptr++;
        (*tblidx)++;
    }
    return (-1);
}

/**
 * 擬似候補取得処理：読み文字列から数字インデックスを作成する
 *
 *  この数字インデックスは、漢数字擬似候補を作成するための中間データである。
 *
 * @param[out] tmp       作業領域
 *                       tmp->kan_data : 数字インデックス
 *                       tmp->kan_len  : 数字インデックスの有効配列長
 * @param[in]  yomi      擬似候補 読み
 * @param[in]  ylen       読み文字長
 * @param[out] dlen      １つ前の区切り位置
 * @param[out] yomi_type １桁目読み文字タイプ
 *
 * @retval >0 作成済み文字長
 * @retval 0  作成できない
 */
static NJ_INT16 njg_nmsc_get_ksuuji_index_from_yomi(PART_OF_NJ_ENV_NMSC *tmp, NJ_CHAR *yomi, NJ_UINT16 ylen,
                                                    NJ_UINT16 *dlen, NJ_UINT32 *yomi_type) {
    NJ_UINT16 *kanpt;
    NJ_UINT16 cnt = 0;
    NJ_INT16  index;
    NJ_UINT8  yomi_len;
    NJ_UINT8  tblidx;
    NJ_UINT8  old_tblidx = 0;
    NJ_UINT8  i;

    /*
     * 最初に、読み文字列から、数字読みテーブルを基に
     * 数字インデックスを作成する。
     */
    *dlen = 0;
    kanpt = tmp->kan_data;
    tmp->kan_len = 0;
    for (cnt = 0; cnt < ylen;) {
        tblidx = 0;
        /*
         * 数字インデックスを、kanpt へ格納していく。
         * 例えば、読みが「ろっぴゃく」の場合、数字インデックスは、
         *「ろっ」と「ぴゃく」の2つが作成される。
         * 読みがどのように分割されるかは、数字読みテーブルの
         * 設定文字に左右される。
         */
        if ((index = njg_nmsc_get_ksuuji_ketapos((yomi + cnt), &yomi_len, &tblidx)) > 0) {
            if (index <= 9) { /* 0から9の数字*/
                if (cnt != 0) {
                    for (i = 0; i < NJG_NM_YOMI_CATEGORY; i++) {
                        if (nmgiji_suuji_yomi_tbl[tblidx].giji_bit[i] != 0) {
                            if (NJG_NM_IS_CHK_YOMI_CONV(nmgiji_suuji_yomi_tbl[old_tblidx].connect_bit[i], nmgiji_suuji_yomi_tbl[tblidx].giji_bit[i]) != 0) {
                                break;
                            }
                        }
                    }
                    if (i == NJG_NM_YOMI_CATEGORY) {
                        break;
                    }
                }
                tmp->kan_len++;
                *kanpt++ = (NJ_UINT16)index;
            } else if (index == 20) { /* 20「はつ」*/
                if (cnt == 0) {
                    /* 1回目の数字の時 */
                    tmp->kan_len += 2;
                    *kanpt++ = 2;
                    *kanpt++ = NJG_NM_KETA_JYUU;
                } else {
                    /* 「はつ」の前に数字がある場合 */
                    break;
                }
            } else {
                switch (index) {
                case NJG_NM_KETA_JYUU:  /* 十 */
                case NJG_NM_KETA_HYAKU: /* 百 */
                case NJG_NM_KETA_SEN:   /* 千 */
                case NJG_NM_KETA_ZEN:   /* 千 */
                case NJG_NM_KETA_MAN:   /* 万 */
                case NJG_NM_KETA_OKU:   /* 億 */
                    if (cnt == 0) {
                        /* 1回目の数字の時 */
                        /* 「ぴゃく」「びゃく」「ぴゃっ」「びゃっ」「ぜん」で始まる場合は作成不可とする */
                        if ((tblidx == NJG_NM_YOMI_PYAKU_INDEX) || (tblidx == NJG_NM_YOMI_BYAKU_INDEX) 
                            || (tblidx == NJG_NM_YOMI_PYAXTU_INDEX) || (tblidx == NJG_NM_YOMI_BYAXTU_INDEX)
                            || (tblidx == NJG_NM_YOMI_ZEN_INDEX)) {
                            *dlen = cnt;
                            return 0;
                        }
                        if ((index == NJG_NM_KETA_MAN) || (index == NJG_NM_KETA_OKU)) {
                            *dlen = cnt;
                            return 0;
                        }
                    } else {
                        for (i = 0; i < NJG_NM_YOMI_CATEGORY; i++) {
                            if (nmgiji_suuji_yomi_tbl[tblidx].giji_bit[i] != 0) {
                                if (NJG_NM_IS_CHK_YOMI_CONV(nmgiji_suuji_yomi_tbl[old_tblidx].connect_bit[i], nmgiji_suuji_yomi_tbl[tblidx].giji_bit[i]) != 0) {
                                    break;
                                }
                            }
                        }
                        if (i == NJG_NM_YOMI_CATEGORY) {
                            for (index = 0; index < NJG_NM_YOMI_CATEGORY; index++) {
                                yomi_type[index] = nmgiji_suuji_yomi_tbl[old_tblidx].giji_bit[index];
                            }
                            *dlen = cnt;
                            return 0;
                        }
                    }
                    tmp->kan_len++;
                    *kanpt++ = (NJ_UINT16)index;
                    break;
                case NJG_NM_KETA_REI:
                case NJG_NM_KETA_ZERO:
                    if (cnt == 0) {
                        /* 1回目の数字の時 */
                        if (index == NJG_NM_KETA_REI) {
                            tmp->kan_len++;
                            *kanpt++ = (NJ_UINT16)index;
                            break;
                        } else {
                            tmp->kan_len += 2;
                            *kanpt++ = (NJ_UINT16)index;
                            *kanpt++ = (NJ_UINT16)index;
                            break;
                        }
                    } else {
                        /* 「ぜろ」「れい」の前に数字がある場合 */
                        for (index = 0; index < NJG_NM_YOMI_CATEGORY; index++) {
                            yomi_type[index] = nmgiji_suuji_yomi_tbl[old_tblidx].giji_bit[index];
                        }
                        *kanpt = 0;
                        return cnt;
                    }
                default:
                    /* テーブルの設定値エラーとして変換対象外とする */
                    return 0; /*NCH*/
                }
            }
            /* 前回値保存 */
            old_tblidx = tblidx;
            /*
             * 数字に変換できた読み文字列の文字配列長が返ってくるので、
             * 続きの読み文字列から検索を繰り返す。
             */
            *dlen = cnt;
            cnt += yomi_len;
            if (cnt > ylen) {
                /* cnt が ylen を超えたらエラー */
                return 0;
            }
        } else {
            if (tmp->kan_len == 0) {
                /* テーブルと一致しないため変換対象外とする */
                return 0;
            } else {
                if (tmp->kan_len >= NJ_MAX_RESULT_LEN) {
                    /*
                     * kan_dataのサイズがNJ_MAX_RESULT_LENのため、
                     * バッファオーバーしないようにこのタイミングで
                     * サイズチェックを行う。
                     */
                    return 0; /*NCH_FB*/
                } else {
                    /* テーブルと一致したため変換対象とする */
                    break;
                }
            }
        }
        if (tmp->kan_len >= NJ_MAX_RESULT_LEN) {
            /*
             * kan_dataのサイズがNJ_MAX_RESULT_LENのため、
             * バッファオーバーしないようにこのタイミングで
             * サイズチェックを行う。
             */
            return 0; /*NCH_FB*/
        }
    }
    /* 数字部分１桁目がチェック対象 */
    for (index = 0; index < NJG_NM_YOMI_CATEGORY; index++) {
        yomi_type[index] = nmgiji_suuji_yomi_tbl[old_tblidx].giji_bit[index];
    }

    *kanpt = 0;

    return cnt;
}

/**
 * 文字列を数字に変換する
 *
 * @param[in]  kanpt         入力文字列
 * @param[in]  kan_len       入力文字列長
 * @param[out] suuji_strings 変換結果格納バッファ
 * @param[out] suuji_size    変換結果格納バッファ文字長
 *
 * @retval 1  数字に変換できた
 * @retval 0  数字に変換できない
 */
static NJ_INT16 njg_nmsc_convert_ksuuji_data(NJ_UINT16 *kanpt, NJ_INT16 kan_len,
                                        NJ_CHAR *suuji_strings, NJ_INT16 suuji_size) {
    NJ_INT16 base_cnt, add_cnt, cnt;
    NJ_INT16 dspcnt;
    NJ_INT16 kanval;

    /* セットエリアの初期化*/
    for (cnt = 0; cnt < suuji_size; cnt++) {
        suuji_strings[cnt] = 0x00;
    }

    add_cnt = 0;   /* セットしたデータ位置からのオフセット */
    base_cnt = 0;  /* 先頭からのオフセット(数値の桁位置を表す)) */
    dspcnt = 0;

    /*
     * 数字インデックスから数字データを作成する。
     * 数字インデックスは最後から取り出して数字データに変換する。
     * これにより数字データは逆順となり、バッファの最後に格納されている
     * データ位置が数字の桁数となる。
     *   例) 漢字データ [9, NJ_KETA_SEN, 1]
     *       数字データ [9, 0, 0, 1]
     */
    for (cnt = (NJ_INT16)(kan_len-1); cnt >= 0; ) {
        kanval = (NJ_INT16)kanpt[cnt];
        dspcnt++;

        /********************************************
         * 1から9の数字
         */
        if ((kanval >= 1) && (kanval <= 9))  {
            suuji_strings[add_cnt + base_cnt] =  (NJ_UINT8)(kanval + 0x30);
        } else {
            if ((kanval >= NJG_NM_KETA_JYUU) && (kanval <= NJG_NM_KETA_ZEN)) {
                /********************************************
                 * 十、百、千
                 */
                if (kanval == NJG_NM_KETA_ZEN ) {
                    /*
                     *「ぜん」の読みは「せん」で処理する。
                     */
                    kanval = NJG_NM_KETA_SEN;
                }
                if (add_cnt >= (kanval - NJG_NM_SUB_CNT_JYUUTOSEN)) {
                    /* にひゃくにせんなどは、漢数字としてみなさない */
                    return(0);
                } else {
                    add_cnt = (NJ_INT16)(kanval - NJG_NM_SUB_CNT_JYUUTOSEN);
                    if (suuji_strings[add_cnt + base_cnt] == 0x00) {
                        suuji_strings[add_cnt + base_cnt] = NJG_NM_FIND_JYUUHYAKUSEN;
                    }
                }
            } else if ((kanval == NJG_NM_KETA_REI) || (kanval == NJG_NM_KETA_ZERO)) {
                /********************************************
                 * 0
                 */
                suuji_strings[add_cnt + base_cnt] = (NJ_UINT8)(0x30);
            } else if (kanval == NJG_NM_KETA_MAN) {
                /********************************************
                 * 万
                 */
                if (base_cnt >= (kanval - NJG_NM_SUB_CNT_MANOKU)) {
                    /* 七万八万などは、漢数字としてみなさない*/
                    return(0);
                } else {
                    base_cnt = (NJ_INT16)(kanval - NJG_NM_SUB_CNT_MANOKU);
                    add_cnt = 0;

                    /* まんがあったときは、
                     * 後でチェック可能なようにフラグをセットする
                     */
                    if (suuji_strings[add_cnt + base_cnt] == 0x00) {
                        suuji_strings[add_cnt + base_cnt] = NJG_NM_FIND_MAN;
                    }
                }
            } else {
                /********************************************
                 * 億
                 */
                if (base_cnt >= (kanval - NJG_NM_SUB_CNT_MANOKU)) {
                    /* 七億八億などは、漢数字としてみなさない */
                    return(0);
                } else {
                    base_cnt = (NJ_INT16)(kanval - NJG_NM_SUB_CNT_MANOKU);
                    add_cnt = 0;

                    /* おくがあったときは、
                     * 後でチェック可能なようにフラグをセットする
                     */
                    if (suuji_strings[add_cnt + base_cnt] == 0x00) {
                        suuji_strings[add_cnt + base_cnt] = NJG_NM_FIND_OKU;
                    }
                }
            }
        }
        cnt--;
    }/* end-of-for */

    return(1);     /* 一応、数字変換できた*/
}

/**
 * 擬似候補取得処理：数字インデックスから数字データを作成する
 *
 * この数字データは、数字の候補テーブルを取り出すための要素として使用される。
 *
 * @param[out] tmp    作業領域
 *                    tmp->gijiwork : 数字データ
 *                    tmp->gw_len   : 数字データの有効バイト
 *
 * @retval  1  指定された擬似候補を取得した
 * @retval  0  指定された擬似候補を取得できない
 */
static NJ_INT16 njg_nmsc_get_ksuuji_data_from_index(PART_OF_NJ_ENV_NMSC *tmp) {

    NJ_CHAR  *suuji_strings;
    NJ_CHAR *tmppt;
    NJ_INT16 cnt;
    NJ_INT16 setcnt;
    NJ_INT16 ret;

    suuji_strings = tmp->gijiwork;

    /* 数字インデックスから数字変換データに変換する。 */
    /* この関数では、位を表すデータ(万、億など)は、まだ独自の数値がセットされている。 */
    /* また、(Out)である数字変換データ(suuji_strings)は、読み文字に対して、逆順にセットされている。*/
    ret = njg_nmsc_convert_ksuuji_data(tmp->kan_data, tmp->kan_len, suuji_strings, NJ_MAX_RESULT_LEN);
    if (ret <= 0) {
        return (-1); /* 読み方の並びがおかしいので作成できない */ /*NCH*/
    }
    /*
     * 一旦、逆順のままワーク用領域へ退避する
     */
    tmppt = tmp->tmp;
    setcnt = 0; /* 桁数 */
    for (cnt = (NJ_MAX_RESULT_LEN - 1) ; cnt >= 0 ; cnt--) { /* エリアに待避 */
        tmppt[cnt] = suuji_strings[cnt];
        if ((suuji_strings[cnt] != 0x00) && (setcnt == 0)) { /* 最初に数が出現した桁を取得する*/
            setcnt = cnt;
        }
    }
    /*
     * 退避している数字変換データ(逆順)を、数字データに変換しながら
     * 昇順に並べ替える。
     */
    cnt = 0;
    while (setcnt >= 0) {
        if ((tmppt[setcnt] == 0x00) || (tmppt[setcnt] == NJG_NM_FIND_MAN) || (tmppt[setcnt] == NJG_NM_FIND_OKU)) {
            suuji_strings[cnt] = 0;
        } else {
            if (tmppt[setcnt] == NJG_NM_FIND_JYUUHYAKUSEN) { /* せんひゃくは、１１００となるべき*/
                suuji_strings[cnt] = 1;
            } else {
                suuji_strings[cnt] = (NJ_UINT8)(tmppt[setcnt] & 0x0f);
            }
        }
        setcnt--;
        cnt++;
    }
    tmp->gw_len = cnt;

    return 0;
}

/**
 * 擬似候補取得処理：数字インデックスから数字＋漢字データを作成する
 *
 * この数字＋漢字データは、数字＋漢字の候補テーブルを取り出すための要素として使用される。
 *
 * @param[out] tmp    作業領域
 *                    tmp->gijiwork  : 数字＋漢字データ
 *                    tmp->gw_len    : 数字＋漢字データの有効バイト
 *
 * @retval  1  指定された擬似候補を取得した
 * @retval  0  指定された擬似候補を取得できない
 */
static NJ_INT16 njg_nmsc_get_suuji_kanji_data_from_index(PART_OF_NJ_ENV_NMSC *tmp) {

    NJ_CHAR  *suuji_strings;
    NJ_CHAR *tmppt;
    NJ_INT16 cnt;
    NJ_INT16 setcnt;
    NJ_INT16 ret;
    NJ_UINT8 man_oku_flg = 0;

    suuji_strings = tmp->gijiwork;

    /* 数字インデックスから数字変換データに変換する。 */
    /* この関数では、位を表すデータ(万、億など)は、まだ独自の数値がセットされている。 */
    /* また、(Out)である数字変換データ(suuji_strings)は、読み文字に対して、逆順にセットされている。*/
    ret = njg_nmsc_convert_ksuuji_data(tmp->kan_data, tmp->kan_len, suuji_strings, NJ_MAX_RESULT_LEN);
    if (ret <= 0) {
        return (-1); /* 読み方の並びがおかしいので作成できない */
    }
    /*
     * 一旦、逆順のままワーク用領域へ退避する
     */
    tmppt = tmp->tmp;
    setcnt = 0; /* 桁数 */
    for (cnt = (NJ_MAX_RESULT_LEN - 1); cnt >= 0; cnt--) { /* エリアに待避 */
        tmppt[cnt] = suuji_strings[cnt];
        if ((suuji_strings[cnt] != 0x00) && (setcnt == 0)) { /* 最初に数が出現した桁を取得する*/
            setcnt = cnt;
        }
    }
    /*
     * 退避している数字変換データ(逆順)を、数字データに変換しながら
     * 昇順に並べ替える。
     * 万、億の後の0は数字が出てくるまで無視する
     */
    cnt = 0;
    while (setcnt >= 0) {
        if (tmppt[setcnt] == 0x00) {
            if (man_oku_flg == 0) {
                suuji_strings[cnt] = 0;
            } else {
                setcnt--;
                continue;
            }
        } else if (tmppt[setcnt] == NJG_NM_FIND_MAN) {
            /*
             * 1万の位が0のとき(例:30万)
             * suuji_stringsには以下のように格納されている
             * [0, 0, 0, 0, NJG_NM_FIND_MAN, 3]
             */
            suuji_strings[cnt] = 0;
            cnt++;
            suuji_strings[cnt] = NJG_NM_KETA_MAN;
            man_oku_flg = 1;
        } else if (tmppt[setcnt] == NJG_NM_FIND_OKU) {
            /*
             * 1億の位が0のとき(例:30億30万)
             * suuji_stringsには以下のように格納されている
             * [0, 0, 0, 0, NJG_NM_FIND_MAN, 3, 0, 0, NJG_NM_FIND_OKU, 3]
             */
            suuji_strings[cnt] = 0;
            cnt++;
            suuji_strings[cnt] = NJG_NM_KETA_OKU;
            man_oku_flg = 1;
        } else {
            if (tmppt[setcnt] == NJG_NM_FIND_JYUUHYAKUSEN) { /* せんひゃくは、１１００となるべき*/
                suuji_strings[cnt] = 1;
                man_oku_flg = 0;
            } else {
                /*
                 * 1万、1億の位が1以上のとき(例:33万)
                 * suuji_stringsには以下のように格納されている
                 * [0, 0, 0, 0, 3, 3]
                 */
                if (((setcnt % 4) == 0) && (setcnt > 7)) {
                    /* 「億」を追加する */
                    suuji_strings[cnt] = (NJ_UINT8)(tmppt[setcnt] & 0x0f);
                    cnt++;
                    suuji_strings[cnt] = NJG_NM_KETA_OKU;
                    man_oku_flg = 1;
                } else if (((setcnt % 4) == 0) && (setcnt > 3)) {
                    /* 「万」を追加する */
                    suuji_strings[cnt] = (NJ_UINT8)(tmppt[setcnt] & 0x0f);
                    cnt++;
                    suuji_strings[cnt] = NJG_NM_KETA_MAN;
                    man_oku_flg = 1;
                } else {
                    suuji_strings[cnt] = (NJ_UINT8)(tmppt[setcnt] & 0x0f);
                    man_oku_flg = 0;
                }
            }
        }
        setcnt--;
        cnt++;
    }
    tmp->gw_len = cnt;

    return 0;
}

/**
 * 数字読みテーブルと読み文字比較処理
 *
 * @param[in]  yomi       読み文字
 * @param[in]  tbl        数字読み文字列テーブルインデックス先頭アドレス
 *
 * @retval 0  検索一致
 * @retval !0 検索一致しない
 */
static NJ_INT16 njg_nmsc_cmp_suujiyomi(NJ_CHAR *yomi, NJG_SUUJI_YOMI_TBL *tbl) {

    NJ_UINT16 *s2;
    NJ_INT16 ret;
    NJ_INT16 n;
    NJ_UINT16 s1;

    s1 = NJG_NMSC_CONV_TO_WCHAR(yomi);
    /* 数字読みテーブルの読みの取り出し */
    s2 = tbl->yomi;
    n = tbl->len;

    /* s1 == s2 の時は 0 を返す */
    ret = 0;
    while (n > 0) {
        if (s1 > *s2) {
            /* s1 > s2 の時は 1 を返す */
            ret = 1;
            break;
        } else {
            if (s1 < *s2) {
                /* s1 < s2 の時は -1 を返す */
                ret = -1;
                break;
            }
        }
        /* 次の文字を取り出す */
        yomi++;
        s1 = NJG_NMSC_CONV_TO_WCHAR(yomi);
        s2++;
        n--;
    }

    return ret;
}

/**
 * 最高頻度情報取得処理
 *
 * @param[in]     max_hindo 最高頻度格納領域
 * @param[in]     pY        読み文字列
 * @param[in]     len       読み文字列の文字長
 * @param[out]    hindo     最高頻度値
 * @param[out]    pos       区切り位置
 * @param[out]    dlen      区切り位置までの文字長
 *
 * @retval 1  作成候補あり
 * @retval 0  作成候補なし
 */
static NJ_INT16 njg_nmsc_get_max_hindo(NJ_UINT8 *max_hindo, NJ_CHAR *pY, NJ_UINT16 len,
                                        NJ_UINT8 *hindo, NJ_UINT16 *pos, NJ_UINT16 *dlen) {

    NJ_CHAR   *pYomi;
    NJ_CHAR   yomibuf[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
    NJ_UINT16 count = 0;
    NJ_UINT16  i;

    *hindo = 0;
    *dlen = 0;
    /* 一番頻度の高い区切り位置検索 */
    for (i = 0; i < NJG_NM_HINDO_TBL_MAX; i++) {
        if ((max_hindo[i] != 0) && (*hindo < max_hindo[i])) {
            *pos = i + 1;
            *hindo = max_hindo[i];
        }
    }
    if (*hindo == 0) {
        /* 対象の候補なし */
        return 0;
    }

    /* 入力文字数取得 */
    nj_strncpy(yomibuf, pY, len);
    yomibuf[len] = NJ_CHAR_NUL;
    count = nj_charlen(yomibuf);

    /* 区切り位置までの文字長算出 */
    count -= (*pos);
    pYomi = pY;
    for (i = 0; i < count; i++) {
        (*dlen)++;
        pYomi++;
    }
    return 1;
}

/**
 * 接続単位読み文字候補２分検索処理
 *
 * @param[in]     pYomi      接続単位読み文字
 * @param[in]     tlen       接続単位読み文字長
 * @param[out]    match_top  一致した先頭
 *
 * @retval 1  候補あり
 * @retval 0  候補なし
 */
static NJ_UINT16 njg_nmsc_search_candidate(NJ_CHAR *pYomi, NJ_UINT16 tlen, NJ_UINT32 *match_top) {

    NJ_INT16  cmp;
    NJ_INT16  left, right, mid = 0;
    NJ_UINT16 findflg = 0;

    /* 新しい分割位置での初回検索の場合は、変換インデックスを２分検索する */
    left = 0;
    right = NJG_NM_SUYM_IDX_MAX - 1;
    while (left <= right) {
        mid = left + ((right - left) / 2);

        /* 読み文字とテーブルの読み文字を比較する */
        if (suym_idx_tbl[mid] == NJG_NM_DUMY_IDX_NUM) {
            cmp = njg_nmsc_cmp_yomi(pYomi, tlen, &num_conn_tbl[suym_idx_tbl[mid - 1]]);
        } else {
            cmp = njg_nmsc_cmp_yomi(pYomi, tlen, &num_conn_tbl[suym_idx_tbl[mid]]);
        }
        if (cmp < 0) {
            right = mid - 1;
        } else if (cmp > 0) {
            left = mid + 1;
        } else {
            findflg = 1;
            break;
        }
    }
    if (findflg == 1) {
        /* 候補が見つかった */
        *match_top = mid;

        /* 前方向に同じ読み文字を検索する */
        while (*match_top > 0) {
            /* インデックステーブルの1つ前の候補をチェック */
            if (suym_idx_tbl[*match_top - 1] == NJG_NM_DUMY_IDX_NUM) {
                break;
            }
            (*match_top)--;
        }
    }
    return findflg;
}

/**
 * テーブルインデックス取得処理
 *
 * @param[in]     current    検索位置
 *
 * @retval テーブル要素番号
 */
static NJ_UINT16 njg_nmsc_get_table_index(NJ_UINT32 current) {
    NJ_UINT32 current_tmp;
    NJ_UINT16 tblidx = 0;

    /* currentから検索位置を取得 */
    current_tmp = NJG_NMSC_GET_POS_FROM_CUR(current);

    if (current_tmp < NJG_NM_SUYM_IDX_MAX) {
        /* 数字タイプが0の場合 */
        tblidx = suym_idx_tbl[current_tmp];
    } else if (current_tmp < (NJG_NM_SUYM_IDX_MAX * 2)) {
        /* 数字タイプが1の場合 */
        tblidx = suym_idx_tbl[current_tmp - NJG_NM_SUYM_IDX_MAX];
    } else if (current_tmp < (NJG_NM_SUYM_IDX_MAX * 3)) {
        /* 数字タイプが2の場合 */
        tblidx = suym_idx_tbl[current_tmp - (NJG_NM_SUYM_IDX_MAX * 2)];
    } else if (current_tmp < (NJG_NM_SUYM_IDX_MAX * 4)) {
        /* 数字タイプが3の場合 */
        tblidx = suym_idx_tbl[current_tmp - (NJG_NM_SUYM_IDX_MAX * 3)];
    } else {
        /* 数字タイプが4の場合 */
        tblidx = suym_idx_tbl[current_tmp - (NJG_NM_SUYM_IDX_MAX * 4)];
    }

    return tblidx;
}

/**
 * 漢全半、半漢、全漢タイプ取得処理
 *
 * @param[in]        request      初回検索か次候補検索か
 * @param[in,out]    sutype       漢全半タイプ
 * @param[in]        tblidx       数詞番号
 * @param[in]        hz_kan_flg   半角/全角数字+漢字出力可否フラグ
 *
 * @retval requestがNJG_OP_SEARCHの場合
 *             >= 0  数字タイプ
 *              < 0  該当数字タイプなし
 *         requestがNJG_OP_SEARCH以外の場合
 *             >= 1  数字タイプ
 *              = 0  該当数字タイプなし(次の数詞へ)
 */
static NJ_INT16 njg_nmsc_get_sutype(NJ_UINT16 request, NJ_INT16 sutype, NJ_UINT16 tblidx, NJ_INT8 hz_kan_flg) {
    NJ_INT16 ret = 0;

    if (request == NJG_OP_SEARCH) {
        ret = 0;
    } else {
        ret = (sutype + 1);
    }

    while (ret <= NJG_NMSC_SUUJI_MAX) {
        switch (ret) {
        case NJG_NMSC_SUUJI_KAN:
            if ((NJG_NM_IS_CHK_YOMI_CONV(NJG_NM_TYPE_KANJI, num_conn_tbl[tblidx].info)) != 0) {
                return NJG_NMSC_SUUJI_KAN;
            }
            break;
        case NJG_NMSC_SUUJI_ZEN:
            if ((NJG_NM_IS_CHK_YOMI_CONV(NJG_NM_TYPE_ZENKAKU, num_conn_tbl[tblidx].info)) != 0) {
                return NJG_NMSC_SUUJI_ZEN;
            }
            break; /*NCH*/
        case NJG_NMSC_SUUJI_HAN:
            if ((NJG_NM_IS_CHK_YOMI_CONV(NJG_NM_TYPE_HANKAKU, num_conn_tbl[tblidx].info)) != 0) {
                return NJG_NMSC_SUUJI_HAN;
            }
            break; /*NCH*/
        case NJG_NMSC_SUUJI_ZEN_KAN:
            if (((NJG_NM_IS_CHK_YOMI_CONV(NJG_NM_TYPE_ZEN_KAN, num_conn_tbl[tblidx].info)) != 0) &&
                (hz_kan_flg == NMSC_SUUJI_HAN_ZEN_KAN_ON)){
                return NJG_NMSC_SUUJI_ZEN_KAN;
            }
            break;
        case NJG_NMSC_SUUJI_HAN_KAN:
        default:
            if (((NJG_NM_IS_CHK_YOMI_CONV(NJG_NM_TYPE_HAN_KAN, num_conn_tbl[tblidx].info)) != 0) &&
                (hz_kan_flg == NMSC_SUUJI_HAN_ZEN_KAN_ON)) {
                return NJG_NMSC_SUUJI_HAN_KAN;
            }
            break;
        }

        ret++;
    }

    if (request == NJG_OP_SEARCH) {
        return (-1); /*NCH*/
    }

    return 0;
}
