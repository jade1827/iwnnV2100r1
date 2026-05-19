/**
 * @file
 *  [拡張] 数詞付き数字変換擬似辞書（中国語用）
 *
 * 数詞付き数字変換候補の作成を行う辞書。
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2018-2026 All Rights Reserved.
 */
#include "ex_nmscgiji_ZH.h"
#include "nj_ext.h"
#include "nj_dic.h"
#include "njd.h"
#include "nj_err.h"
#include "ex_nmgtabU_ZH.h"

/************************************************/
/*         define  宣  言                       */
/************************************************/

/** 数詞付き数字変換辞書頻度段階 */
#define NMSCZH_DIC_FREQ_DIV 63

/*
 * 関数で使用するモードの定義
 */

/* njg_nmsc_get_candidate_zh */
#define NJG_NMSCZH_MODE_HYOKI         0   /* 表記を取得     */
#define NJG_NMSCZH_MODE_ADDITIONAL    1   /* 付加情報を取得 */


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
#define NJG_NMSCZH_CONV_TO_WCHAR(x)                                            \
    ((NJ_UINT16)((((NJ_UINT16)(*((NJ_UINT8*)(x))) << 8) & 0xff00) | (*(((NJ_UINT8*)(x))+1) & 0xff)))

/**
 * NJ_CHARにテーブルに定義された16bit文字をコピーする。
 *
 * @note Big Endianで2byte格納する。
 *
 * @param[in] to    コピー先 (NJ_CHAR*)
 * @param[in] from  コピー元 (NJ_UINT16/NJ_INT16)
 */
#define NJG_NMSCZH_COPY_INT16_TO_CHAR(to, from)                                \
    { ((NJ_UINT8*)(to))[0] = (NJ_UINT8)(((from) >> 8) & 0x00ff);        \
        ((NJ_UINT8*)(to))[1] = (NJ_UINT8)((from) & 0x00ff); }

 /**
 * 検索位置下位１バイトから字体種別情報を取得する
 *
 * @param[in]      x : current_cache
 *
 * @return         字体種別情報
 */
#define NJG_NMSCZH_GET_FONTTYPE(x) ((NJ_UINT8)((x) & 0x00ff))

 /**
 * 検索位置上位１バイト目から入力種別情報を取得する
 *
 * @param[in]      x : current_cache
 *
 * @return         入力種別情報
 */
#define NJG_NMSCZH_GET_INPUTTYPE(x) ((NJ_UINT8)(((x) >> 8) & 0xff))

 /**
 * 検索位置の下位１バイトへ字体種別情報をセットする
 *
 * @param[out]     x : current_cache
 * @param[in]      y : 字体種別
 *
 * @return             なし
 */
#define NJG_NMSCZH_SET_FONTTYPE(x, y) (*(x) = (NJ_UINT16)((*(x) & 0xff00) | ((y) & 0xff)))

 /**
 * 検索位置の上位１バイトへ入力種別情報をセットする
 *
 * @param[out]     x : current_cache
 * @param[in]      y : 入力種別
 *
 * @return             なし
 */
#define NJG_NMSCZH_SET_INPUTTYPE(x, y) (*(x) = (NJ_UINT16)((*(x) & 0x00ff) | ((NJ_UINT16)(y) << 8)))

 /**
 * workの字体種別、入力種別の情報から適切な種類の数字読みテーブルを返す。
 *
 * @param[in] x     : work
 */
#define NJG_NMSCZH_GET_SUUJI_YOMI_TABLE(x)                                                        \
     ((((x).font_type) == NJEX_NMSCZH_FONT_TYPE_SIMPLIFIED) ? nmgiji_suuji_yomi_tbl_zh_cn_pinyin :   \
      ((((x).input_type) == NJEX_NMSCZH_INPUT_TYPE_PINYIN) ? nmgiji_suuji_yomi_tbl_zh_tw_pinyin :    \
       nmgiji_suuji_yomi_tbl_zh_tw_bopomofo))

 /**
 * workの字体種別、入力種別の情報から適切な種類の数詞読みテーブルを返す。
 *
 * @param[in] x    : work
 */
#define NJG_NMSCZH_GET_CONN_YOMI_TABLE(x)                                                \
     ((((x).font_type) == NJEX_NMSCZH_FONT_TYPE_SIMPLIFIED) ? num_conn_tbl_zh_cn_pinyin :   \
      ((((x).input_type) == NJEX_NMSCZH_INPUT_TYPE_PINYIN) ? num_conn_tbl_zh_tw_pinyin :    \
       num_conn_tbl_zh_tw_bopomofo))

 /**
 * workの字体種別、入力種別の情報から適切な種類の接続テーブルを返す。
 *
 * @param[in] x    : work
 */
#define NJG_NMSCZH_GET_CONN_CONNECT_TABLE(x)                                                \
     ((((x).font_type) == NJEX_NMSCZH_FONT_TYPE_SIMPLIFIED) ? nmgiji_connect_tbl_zh_cn_pinyin :   \
      ((((x).input_type) == NJEX_NMSCZH_INPUT_TYPE_PINYIN) ? nmgiji_connect_tbl_zh_tw_pinyin :    \
       nmgiji_connect_tbl_zh_tw_bopomofo))

 /**
 * workの字体種別、入力種別の情報から適切な種類のテーブルの配列要素数を返す。
 *
 * @param[in] x    : work
 */
#define NJG_NMSCZH_GET_CONN_TBL_MAX(x)                                                \
     (NJ_UINT32)((((x).font_type) == NJEX_NMSCZH_FONT_TYPE_SIMPLIFIED) ? NJG_NMSCZH_CONN_TBL_MAX_CN : NJG_NMSCZH_CONN_TBL_MAX_TW)

/**
 * 数字の桁定義から、数字桁を返す
 *  - NJG_NMSCZH_KETA_JYUU  (101) -> 1
 *  - NJG_NMSCZH_KETA_HYAKU (102) -> 2
 *  - NJG_NMSCZH_KETA_SEN   (103) -> 3
 *  - NJG_NMSCZH_KETA_MAN   (104) -> 4
 *
 * @param[in] x    : kanval
 */
#define NJG_NMSCZH_GET_KETA(kanval)  ((kanval) - NJG_NMSCZH_SUB_CNT_KETA)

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
    NJ_UINT16 kan_add[NJ_MAX_ADDITIONAL_LEN + NJ_TERM_LEN]; /**< 付加情報 */
    NJ_INT16 kan_add_len;                   /**< kan_addのデータ長 */
    NJ_INT16 gw_len;                        /**< gijiworkの文字長 */
    NJ_INT32 gijiwork[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];   /**< 数字変換ワーク領域 */
    NJ_UINT32 num_value;                                  /**< 得られた数値 */

    /** 汎用ワーク領域 */
    NJ_CHAR tmp[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
} PART_OF_NJ_ENV_ZH;

/***********************************************************************
 * 辞書インタフェース プロトタイプ宣言
 ***********************************************************************/

/***********************************************************************
 * 内部関数 プロトタイプ宣言
 ***********************************************************************/
static NJ_INT16 njg_nmsc_get_result_zh(NJ_UINT16 request, NJ_DIC_HANDLE rule,
                                   NJ_CHAR *yomi, NJ_UINT16 len, NJ_UINT32 *current, NJ_RESULT *giji, 
                                   NJ_UINT32 *suuji_top, NJ_UINT32 *suuji_bottom, NJEX_NMSCZH_WORK *work);
static NJ_INT16 njg_nmsc_chk_giji_zh(NJ_UINT16 request, NJ_CHAR *pY, NJ_UINT16 len, NJ_UINT32 *current, 
                                    NJ_UINT32 *suuji_top, NJ_UINT32 *suuji_bottom, NJEX_NMSCZH_WORK *work);
static NJ_INT16 njg_nmsc_get_suushi_zh(NJEX_NMSCZH_WORK *work, NJ_UINT16 len, NJ_CHAR *pY,
                                    NJ_UINT32 *current, PART_OF_NJ_ENV_ZH *tmp, 
                                    NJ_UINT32 *suuji_top, NJ_UINT32 *suuji_bottom);
static NJ_INT16 njg_nmsc_cmp_yomi_zh(NJ_CHAR *yomi, NJ_UINT16 len, const NJG_NMSCZH_NUM_CONN_TBL *tbl);
static NJ_INT16 njg_nmsc_get_candidate_zh(NJ_WORD *word, NJ_CHAR *candidate, NJ_UINT16 size, NJ_UINT16 mode);
static NJ_INT16 njg_nmsc_get_suuji_ketapos_zh(NJ_UINT16 cnt, NJ_UINT8 *yomi_len, NJ_UINT16 *tblidx, NJEX_NMSCZH_WORK *work);
static NJ_INT16 njg_nmsc_get_suuji_array_from_yomi_zh(NJ_CHAR *yomi, NJEX_NMSCZH_WORK *work, NJ_UINT16 len);
static NJ_INT16 njg_nmsc_get_suuji_from_work_zh(NJ_UINT16 ylen, NJEX_NMSCZH_WORK *work, NJ_UINT8 *next_flag);
static NJ_INT16 njg_nmsc_convert_ksuuji_from_index_zh(NJ_UINT16 kan_data, NJ_UINT16 *string, NJEX_NMSCZH_WORK *work);
static NJ_INT8 njg_nmsc_get_suuji_data_from_index_zh(PART_OF_NJ_ENV_ZH *tmp, NJ_UINT16 *renzoku);
static NJ_UINT16 njg_nmsc_search_candidate_zh(NJ_CHAR *pYomi, NJ_INT16 tlen, NJ_UINT32 *match_top, NJEX_NMSCZH_WORK *work);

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
 *     本辞書では以下の変数の定義を次のように取り扱う。
 *       - message->location->loct.current 
 *                 : 数詞変換インデックスの検索位置
 *       - message->location->loct.top
 *                 : 作成した候補の数字データ
 *       - message->location->loct.current_cache
 *                 : 上位2バイト 字体種別情報
 *                   下位2バイト 入力種別情報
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
NJ_EXTERN NJ_INT16 njex_nmscgiji_dic_zh(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJEX_NMSCZH_WORK *work;
    NJ_RESULT rlt;
    NJ_HINDO  hindo;
    NJ_UINT32 current = 0;
    NJ_INT16  ret;
    NJ_UINT16 len;
    NJ_UINT16 tblidx;
    NJ_UINT32 suuji_top, suuji_bottom;

    /* 数詞付き数字辞書用拡張領域を記憶領域として設定する */
    switch (request) {
    case NJG_OP_SEARCH:
    case NJG_OP_SEARCH_NEXT:
    case NJG_OP_GET_WORD_INFO:
        if (iwnn->dic_set.dic[message->dic_idx].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
            /* 拡張領域がNULLの場合は、候補作成不可とする */
            return 0;
        } else {
            work = (NJEX_NMSCZH_WORK*)(iwnn->dic_set.dic[message->dic_idx].ext_area[NJ_TYPE_EXT_AREA_DEFAULT]);
        }
        break;
    case NJG_OP_GET_STROKE:
    case NJG_OP_GET_STRING:
    case NJG_OP_GET_ADDITIONAL:
        work = (NJEX_NMSCZH_WORK*)(message->word->stem.loc.ext_area[NJ_TYPE_EXT_AREA_DEFAULT]);
        break;
    case NJG_OP_LEARN:
    case NJG_OP_DEL_WORD:
    case NJG_OP_UNDO_LEARN:
    case NJG_OP_ADD_WORD:
        return 0;
    default:
        return (-1);
    }

    switch (request) {
    case NJG_OP_SEARCH:
        if ((message->condition->operation != NJ_CUR_OP_COMP)
            || (message->condition->mode != NJ_CUR_MODE_FREQ)) {
            /* 正引き完全一致頻度順以外は非対応 */
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }
        /* 候補を作ってみる */
        ret = njg_nmsc_get_result_zh(request, message->dicset->rHandle[0],
                                 message->condition->yomi, message->condition->ylen,
                                 &current, &rlt, &suuji_top, &suuji_bottom, work);
        if (ret > 0) {
            /* 候補作成可能 */
            message->location->loct.current = current;
            message->location->loct.top    = suuji_top;
            message->location->loct.bottom = suuji_bottom;
            NJG_NMSCZH_SET_FONTTYPE(&message->location->loct.current_cache, work->font_type);
            NJG_NMSCZH_SET_INPUTTYPE(&message->location->loct.current_cache, work->input_type);
            message->location->loct.current_info = 0x10;
            /* 頻度を設定する */
            tblidx = (NJ_UINT16)current;
            hindo = CALCULATE_HINDO((NJG_NMSCZH_GET_CONN_YOMI_TABLE(*work))[tblidx].conv_hindo,
                                    message->location->dic_freq.base, message->location->dic_freq.high,
                                    NMSCZH_DIC_FREQ_DIV);
            message->location->cache_freq = hindo;
            message->location->loct.status = NJ_ST_SEARCH_READY;
            return 1;
        } else if (ret < 0) {
            /* 負数を返す仕様ではない */
            message->location->loct.status = NJ_ST_SEARCH_END; /*NCH*/
            return ret; /*NCH*/
        } else {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return 0;
        }

    case NJG_OP_SEARCH_NEXT:
        /* 次に作成可能な候補を求める */
        current = message->location->loct.current;

        /* 候補を作ってみる */
       ret = njg_nmsc_get_result_zh(request, message->dicset->rHandle[0],
                                 message->condition->yomi, message->condition->ylen,
                                 &current, &rlt, &suuji_top, &suuji_bottom, work);
        if (ret > 0) {
            /* 候補作成可能 */
            message->location->loct.current = current;
            message->location->loct.top     = suuji_top;
            message->location->loct.bottom  = suuji_bottom;
            NJG_NMSCZH_SET_FONTTYPE(&message->location->loct.current_cache, work->font_type);
            NJG_NMSCZH_SET_INPUTTYPE(&message->location->loct.current_cache, work->input_type);
            message->location->loct.current_info = 0x10;
            /* 頻度を設定する */
            tblidx = (NJ_UINT16)current;
            hindo = CALCULATE_HINDO((NJG_NMSCZH_GET_CONN_YOMI_TABLE(*work))[tblidx].conv_hindo,
                                    message->location->dic_freq.base, message->location->dic_freq.high,
                                    NMSCZH_DIC_FREQ_DIV);
            message->location->cache_freq = hindo;
            message->location->loct.status = NJ_ST_SEARCH_READY;
            return 1;
        } else if (ret < 0) {
            /* 負数を返す仕様ではない */
            message->location->loct.status = NJ_ST_SEARCH_END; /*NCH*/
            return ret; /*NCH*/
        } else {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return 0;
        }

    case NJG_OP_GET_WORD_INFO:
        /* 候補の検索位置を取得して候補を作成する */
        if (message->location->loct.current > NJG_NMSCZH_GET_CONN_TBL_MAX(*work)) {
            /* 念のため候補の範囲をチェック。ココを通ることはない */
            break; /*NCH*/
        }

        /* 候補を作成する */
        ret = njg_nmsc_get_result_zh(request, message->dicset->rHandle[0],
                                 message->word->yomi, NJ_GET_YLEN_FROM_STEM(message->word),
                                 &message->location->loct.current, &rlt, &suuji_top, &suuji_bottom, work);
        if (ret > 0) {
            /* 候補作成可能なはず */
            *(message->word) = rlt.word;
            /* 頻度を設定する */
            tblidx = (NJ_UINT16)(message->location->loct.current);
            hindo = CALCULATE_HINDO((NJG_NMSCZH_GET_CONN_YOMI_TABLE(*work))[tblidx].conv_hindo,
                                    message->location->dic_freq.base, message->location->dic_freq.high,
                                    NMSCZH_DIC_FREQ_DIV);
            NJ_SET_FREQ_TO_STEM(message->word, hindo);
            message->word->stem.loc = message->location->loct;
            (*(message->word)).stem.loc.ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID*)work;
            return 0;
        } else {
            /* ここに来ることはないが、念のため */
            break; /*NCH*/
        }

    case NJG_OP_GET_STROKE:
        /* 読み文字列を作成する */
        len = NJ_GET_YLEN_FROM_STEM(message->word);
        if (message->stroke_size < ((len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納バッファ不足の場合はエラー */
            /* 上限8桁のため通ることはない */
            break; /*NCH*/
        }
        nj_strncpy(message->stroke, message->word->yomi, len);
        message->stroke[len] = NJ_CHAR_NUL;
        return (NJ_INT16)len;

    case NJG_OP_GET_STRING:
        /* 表記文字列を作成する */
        len = NJ_GET_KLEN_FROM_STEM(message->word);
        if (message->string_size < ((len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) {
            /* 格納領域に収まらない場合はエラー */
            /* 上限8桁のため通ることはない */
            break; /*NCH*/
        }
        ret = njg_nmsc_get_candidate_zh(message->word, message->string, message->string_size, NJG_NMSCZH_MODE_HYOKI);
        return ret;

    case NJG_OP_GET_ADDITIONAL:
        /* 付加情報文字列を作成する */
        len = njg_nmsc_get_candidate_zh(message->word, message->additional, (NJ_UINT16)message->additional_size, NJG_NMSCZH_MODE_ADDITIONAL);
        /* 格納領域サイズのチェックは関数内で実施しているため不要 */
        return (NJ_INT16)len;

    }
    /* エラー */
    return (-1); /*NCH*/
}

/**
 * 数詞付き数字変換候補を作成する。
 *
 * @param[in]     request      iWnnからの処理要求
 * @param[in]     rule         ルール辞書ハンドル
 * @param[in]     yomi         読み文字列
 * @param[in]     len          yomi 文字長
 * @param[in,out] current      検索位置
 * @param[out]    giji         候補格納領域
 * @param[out]    suuji_top    作成できた候補の数字部分(上位8文字)を格納
 * @param[out]    suuji_bottom 作成できた候補の数字部分(下位8文字)を格納
 * @param[in,out] work         数字候補作成ワーク領域
 *
 * @retval 1  候補を作成できた
 * @retval 0  候補を作成できない
 * @retval <0 エラー
 */
static NJ_INT16 njg_nmsc_get_result_zh(NJ_UINT16 request, NJ_DIC_HANDLE rule,
                                   NJ_CHAR *yomi, NJ_UINT16 len, NJ_UINT32 *current, NJ_RESULT *giji, 
                                   NJ_UINT32 *suuji_top, NJ_UINT32 *suuji_bottom, NJEX_NMSCZH_WORK *work) {

    NJ_UINT16 fpos, bpos;
    NJ_INT16  i;
    NJ_UINT16 len0;

    /*
     * 引数チェック
     */
    if (rule == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_GIJI_RESULT, NJ_ERR_NO_RULEDIC); /*NCH*/
    }
    if ((yomi == NULL) || (len == 0)) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJC_GET_GIJI_RESULT, NJ_ERR_PARAM_YOMI_NULL); /*NCH*/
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
        return 0; /*NCH*/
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
    len0 = njg_nmsc_chk_giji_zh(request, yomi, len, current, suuji_top, suuji_bottom, work);

    if (len0 > 0) {
        /* 候補が作成できた */
        giji->operation_id = (NJ_OP_CONVERT | NJ_FUNC_SEARCH | NJ_DIC_GIJI);
        giji->word.yomi = yomi;
        NJ_SET_YLEN_TO_STEM(&giji->word, len);
        NJ_SET_KLEN_TO_STEM(&giji->word, len0);
        NJ_SET_FPOS_TO_STEM(&giji->word, fpos);
        NJ_SET_BPOS_TO_STEM(&giji->word, bpos);
        NJ_SET_TYPE_TO_STEM(&giji->word, NJ_TYPE_NONE);
        NJ_SET_INPUT_LEN_TO_STEM(&giji->word, (NJ_UINT8) len);

        return 1;
    }
    return 0;
}

/**
 * 数詞付き数字変換候補作成チェック処理(中国語用)
 *
 * @param[in]     request     iWnnからの処理要求
 * @param[in]     pY          読み文字列
 * @param[in]     len         読み文字列の文字長
 * @param[in,out] current     検索位置
 * @param[in,out] suuji       頻度格納領域(上位8文字)
 * @param[in,out] suuji       頻度格納領域(下位8文字)
 * @param[in,out] work        数字候補作成ワーク領域
 *
 * @retval  >0  作成できる候補の文字列長
 * @retval   0  作成できない
 */
static NJ_INT16 njg_nmsc_chk_giji_zh(NJ_UINT16 request, NJ_CHAR *pY, NJ_UINT16 len, NJ_UINT32 *current, 
                                    NJ_UINT32 *suuji_top, NJ_UINT32 *suuji_bottom, NJEX_NMSCZH_WORK *work) {

    PART_OF_NJ_ENV_ZH tmp;
    NJ_UINT32 current_tmp, current_init;
    NJ_UINT32 current_limit = NJG_NMSCZH_GET_CONN_TBL_MAX(*work);
    NJ_UINT16 pos;
    NJ_UINT16 i;
    NJ_INT16 ret;
    NJ_UINT8 next_flag = 1; /* 新規に数字を作成するフラグ */

    current_tmp = *current;
    if (request == NJG_OP_SEARCH) {
        /* 初回検索の場合 */
        /* 読み文字列から数字インデックス配列を取得 */
        ret = njg_nmsc_get_suuji_array_from_yomi_zh(pY, work, len);
        if (ret <= 0) {
            return 0; /* NCH */
        }
        pos = len - work->suuji_array_len;

        /* 全区切り位置の最高頻度格納処理 */
        while (work->suuji_array_len > 0) {
            /* 数詞読み文字配列長数チェック */
            if (pos > NJG_NMSCZH_YOMI_MAX) {
                /* 数詞読み配列長がテーブル定義範囲を超えた */
                break;
            }

            /* 有効な数詞がある場合のみ、数字探索を行う */
            if (work->suushi_start[pos] < current_limit) {
                /* 数字インデックス配列から数字候補を作成 */
                while (njg_nmsc_get_suuji_from_work_zh(work->suuji_array_len, work, &next_flag) > 0) {
                    /* 作成した数字候補について順番に数詞接続をトライする */
                    current_tmp = work->suushi_start[pos];
                    ret = njg_nmsc_get_suushi_zh(work, len, pY, &current_tmp, &tmp, suuji_top, suuji_bottom);
                    if (ret > 0) {
                        /* 候補作成成功 */
                        *current = current_tmp;
                        return ret;
                    }
                }
            }
            /* 数字候補の桁数を下げ、数字候補を初期化 */
            work->suuji_array_len--;
            pos = len - work->suuji_array_len;

            /* 初期化 */
            for (i = 0; i < work->suuji_array_len; i++) {
                work->kansuuji_hyouki_array[i] = 0;
            }
            /* 桁数が変化したため、同桁数の作成制限を初期化 */
            work->suuji_index_cnt = 0;
        }
        /* 候補作成不可 */
        return 0;
    } else if (request == NJG_OP_SEARCH_NEXT) {
        /* 次回検索の場合 */
        /* 初期化 */
        pos = len - work->suuji_array_len;
        if (pos > NJG_NMSCZH_YOMI_MAX) {
            /* 数詞読み配列長がテーブル定義範囲を超えた */
            return 0; /* NCH */
        }
        current_tmp++;
        if ((current_tmp >= current_limit) || (NJG_NMSCZH_IS_CHK_YOMI((NJG_NMSCZH_GET_CONN_YOMI_TABLE(*work))[current_tmp].info) != 0)) {
            /* ダミー候補出現か、数詞末尾まで探索完了 */
            current_tmp = work->suushi_start[pos];
        } else {
            /* current_tmpが対応ないのため、前回の数字で探索 */
            next_flag = 0;
        }
        /* 数詞読み文字配列長数チェック */
        /* 前回作成した数字で次の数詞を検索する */
        while (work->suuji_array_len > 0) {
            /* 有効な数詞がある場合のみ、数字探索を行う */
            if (work->suushi_start[pos] < current_limit) {
                /* 数字インデックス配列から数字候補を作成 */
                while (njg_nmsc_get_suuji_from_work_zh(work->suuji_array_len, work, &next_flag) > 0) {
                    if (next_flag) {
                        /* 新しい数字候補を作成した場合、数詞ははじめから確認 */
                        current_tmp = work->suushi_start[pos];
                    }
                    /* 作成した数字候補について順番に数詞接続をトライする */
                    ret = njg_nmsc_get_suushi_zh(work, len, pY, &current_tmp, &tmp, suuji_top, suuji_bottom);
                    if (ret > 0) {
                        /* 候補作成成功 */
                        *current = current_tmp;
                        return ret;
                    }
                    next_flag = 1;
                }
            }
            /* 数字候補の桁数を下げ、数字数詞候補を初期化 */
            work->suuji_array_len--;
            pos = len - work->suuji_array_len;
            if (pos > NJG_NMSCZH_YOMI_MAX) {
                /* 数詞読み配列長がテーブル定義範囲を超えた */
                break;
            }

            /* 初期化 */
            for (i = 0; i < work->suuji_array_len; i++) {
                work->kansuuji_hyouki_array[i] = 0;
            }
            current_tmp = work->suushi_start[pos];
            /* 桁数が変化したため、同桁数の作成制限を初期化 */
            work->suuji_index_cnt = 0;
        }
        /* 候補作成不可 */
        return 0;
    } else if (request == NJG_OP_GET_WORD_INFO) {
        /* 単語情報取得 */
        /* 作成する数字タイプは必ず漢数字タイプ */
        /* work->read_cntの位置情報とcurrent_tmpから候補の長さを取得 */
        current_init = current_tmp;
        ret = njg_nmsc_get_suushi_zh(work, len, pY, &current_tmp, &tmp, suuji_top, suuji_bottom);
        if ((ret > 0) && (current_init == current_tmp)) {
            /* 必ず成功 */
            *current = current_tmp;
            return ret;
        } else {
            /* ここを通ることはないが念のため */
            return 0; /*NCH*/
        }
    } else {
        /* 何もしない */
    }
    /* 初回検索、次回検索、単語情報取得以外 */
    return 0; /*NCH*/
}

/**
 * 数詞作成処理
 *
 * @param[in]  cnt           work読み込み位置
 * @param[in]  work          数字候補複数作成ワーク領域
 * @param[in]  len           入力文字長さ
 * @param[in]  pY            入力文字
 * @param[in, out]  current  数詞検索位置(mode=1のときは使用しない)
 * @param[out] tmp           数字候補作成ワーク領域
 *             tmp->kan_data, tmp->kan_len      候補表記とその長さ
 *             tmp->kan_add,  tmp->kan_add_len  候補付加情報とその長さ
 * @param[out] suuji_top     数字候補の数字情報(上位8文字)
 * @param[out] suuji_bottom  数字候補の数字情報(下位8文字)
 *
 * @retval  >0    候補作成できた候補の長さ
 * @retval  =0    候補作成不可
 */
static NJ_INT16 njg_nmsc_get_suushi_zh(NJEX_NMSCZH_WORK *work, NJ_UINT16 len, NJ_CHAR *pY,
                                    NJ_UINT32 *current, PART_OF_NJ_ENV_ZH *tmp, 
                                    NJ_UINT32 *suuji_top, NJ_UINT32 *suuji_bottom) {
    NJ_UINT16 slen;
    NJ_UINT16 *kanpt, *kanpt_add;
    NJ_CHAR   *pYomi;
    NJ_UINT16 tblidx, renzoku_flag;
    NJ_UINT32 current_tmp = 0, conn_tbl_max;
    NJ_INT16  i, j, add_len, tlen;
    NJ_UINT32 num_value, num_tmp;
    NJ_UINT16 len0, len0_add;
    const NJG_NMSCZH_SUUJIYOMITBL *suuji_tbl;
    const NJG_NMSCZH_NUM_CONN_TBL *conn_tbl;

    suuji_tbl = NJG_NMSCZH_GET_SUUJI_YOMI_TABLE(*work);
    conn_tbl = NJG_NMSCZH_GET_CONN_YOMI_TABLE(*work);

    kanpt = tmp->kan_data;
    kanpt_add = tmp->kan_add;

    /* cnt位置のwork情報を読み込む */
    tmp->kan_add_len = 0;
    slen = work->suuji_array_len;
    tmp->kan_len = slen;
    /* バッファサイズ確認 */
    if ((len > NJ_MAX_RESULT_LEN) || (slen > NJ_MAX_NMSCZH_YOMI)) {
        /* 数字読み15文字以下数詞読み4文字以下、かつ数字は8桁までのため通ることはない */
        return 0; /*NCH*/
    }
    *suuji_top = 0x00;
    *suuji_bottom = 0x00;
    for (i = 0; i < tmp->kan_len; i++) {
        num_tmp = work->kansuuji_hyouki_array[i];
        if (i < NJ_MAX_NMSCZH_DIGIT_BOTTOM) {
            *suuji_bottom |= (num_tmp << (i * 4));
        } else {
            *suuji_top |= (num_tmp << ((i - NJ_MAX_NMSCZH_DIGIT_BOTTOM) * 4));
        }
        kanpt[i] = suuji_tbl[num_tmp].ketapos;
        add_len = suuji_tbl[num_tmp].additional_len;
        for (j = 0; j < add_len; j++) {
            kanpt_add[tmp->kan_add_len] = suuji_tbl[num_tmp].additional[j];
            tmp->kan_add_len++;
        }
    }

    while (i < NJ_MAX_NMSCZH_DIGIT_TOP) {
        if (i < NJ_MAX_NMSCZH_DIGIT_BOTTOM) {
            *suuji_bottom |= ((NJ_UINT32)NJG_NMSCZH_YOMI_TBL_ZH_END << (i * 4));
        } else {
            *suuji_top |= ((NJ_UINT32)NJG_NMSCZH_YOMI_TBL_ZH_END << ((i - NJ_MAX_NMSCZH_DIGIT_BOTTOM) * 4));
        }
        i++;
    }

    len0 = tmp->kan_len;
    len0_add = tmp->kan_add_len;

    /* 数字インデックスから数字データを作成 */
    /* 数字データが作成できるものだけが候補対象 */
    if (njg_nmsc_get_suuji_data_from_index_zh(tmp, &renzoku_flag) < 0) {
        return 0;/* 作成できない */
    }
    num_value = tmp->num_value;

    current_tmp = *current;
    /* 接続単位読み文字のチェックを行う */
    tlen = len - slen;
    pYomi = pY + slen;
    conn_tbl_max = NJG_NMSCZH_GET_CONN_TBL_MAX(*work);
    if ((slen > 0) && (slen <= len) && (tlen >= 0)) {
        /* 数字読み文字と接続単位読み文字に分解できた */
        /* 接続単位読み文字とテーブルの読みが一致する候補の先頭位置を２分検索する */
        if (njg_nmsc_search_candidate_zh(pYomi, tlen, &current_tmp, work) == 1) {
            /* 一致する候補が検索できた */
            /* 検索した数詞の条件チェック */
            while (current_tmp < conn_tbl_max) {
                tblidx = (NJ_UINT16)current_tmp;
                /* 「二」単体のみは数詞には繋がらない */
                if ((num_value == 2) && (kanpt[0] == 2) && (slen == 1) && (tblidx > 0)) {
                    break;
                }
                /* 数字範囲チェック */
                if ((NJG_NMSCZH_IS_CHK_CONV(conn_tbl[tblidx].info) == 0) ||
                    ((NJG_NMSCZH_IS_CHK_CONV(conn_tbl[tblidx].info) == NJG_NMSCZH_CHK_CONV_MASK) && (NJG_NMSCZH_IS_RANGE(num_value, tblidx, conn_tbl) == 1))) {
                    /* 数字範囲OK */
                    /* 連続数字チェック */
                    if ((conn_tbl[tblidx].info2 - renzoku_flag) >= 0) {
                        /* 連続数字チェックOK */
                        /* データ長チェック */
                        /* 作成する候補の文字列長と付加情報の文字列長が最大値を超えていなければ、候補作成可 */
                        len0 += conn_tbl[tblidx].kouho_len;
                        len0_add += conn_tbl[tblidx].additional_len;
                        if ((len0 <= NJ_MAX_RESULT_LEN) && (len0_add <= NJ_MAX_ADDITIONAL_LEN)) {
                            /* 候補作成可 */
                            *current = current_tmp;
                            return len0;
                        }
                    }
                }

                /* 数詞検索位置を更新 */
                if (current_tmp < (conn_tbl_max - 1)) {
                    current_tmp++;
                } else {
                    /* 末尾まで検索完了 */
                    /* 次の数字では数詞テーブルを先頭から検索 */
                    current_tmp = 0;
                    break;
                }

                if (NJG_NMSCZH_IS_CHK_YOMI(conn_tbl[current_tmp].info) != 0) {
                    /* ダミー候補が出現した為、次の数字へ */
                    /* 次の数字では数詞テーブルを先頭から検索 */
                    current_tmp = 0;
                    break;
                }
            }
        }
    }
    /* 候補作成失敗 */
    return 0;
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
static NJ_INT16 njg_nmsc_cmp_yomi_zh(NJ_CHAR *yomi, NJ_UINT16 len, const NJG_NMSCZH_NUM_CONN_TBL *tbl) {

    NJ_CHAR tblyomi[NJG_NMSCZH_YOMI_MAX + NJ_TERM_LEN];
    NJ_CHAR yomibuf[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
    NJ_CHAR* dst;
    NJ_UINT16 i;

    /* テーブル読み文字を格納 */
    dst = tblyomi;
    for (i = 0; i < (NJ_UINT16)((tbl->yomi_len * sizeof(NJ_CHAR)) / sizeof(NJ_UINT16)); i++) {
        NJG_NMSCZH_COPY_INT16_TO_CHAR(dst, tbl->yomi[i]);
        dst++;
    }
    *dst = NJ_CHAR_NUL;

    /* 残りの読み文字を格納 */
    nj_strncpy(yomibuf, yomi, len);
    yomibuf[len] = NJ_CHAR_NUL;

    return nj_strcmp(yomibuf, tblyomi);
}

/**
 * 候補情報取得(表記、付加情報)
 *
 * @param[in]  word       文節情報
 * @param[out] candidate  文字列格納バッファ(表記もしくは付加情報)
 * @param[in]  size       candidate バイトサイズ
 * @param[in]  mode       NJG_NMSCZH_MODE_HYOKI     :表記取得
 *                        NJG_NMSCZH_MODE_ADDITIONAL:付加情報取得
 *
 * @return >=0  格納文字列の文字配列長
 * @retval <0   エラー
 */
static NJ_INT16 njg_nmsc_get_candidate_zh(NJ_WORD *word, NJ_CHAR *candidate, NJ_UINT16 size, NJ_UINT16 mode) {

    NJEX_NMSCZH_WORK work;
    PART_OF_NJ_ENV_ZH tmp;
    const NJG_NMSCZH_NUM_CONN_TBL *ctbl;
    const NJG_NMSCZH_SUUJIYOMITBL *suuji_tbl;
    NJ_CHAR   *dst;
    NJ_UINT16 slen;
    NJ_UINT32 suuji_top = word->stem.loc.top;
    NJ_UINT32 suuji_bottom = word->stem.loc.bottom;
    NJ_UINT32 tmp_num;
    NJ_UINT16 i, j;
    NJ_UINT16 len, max_len, cand_len, suushi_len;
    NJ_UINT16 tblidx, tmp_str, conn_tbl_max;
    tmp_str = 0;
    work.font_type = NJG_NMSCZH_GET_FONTTYPE(word->stem.loc.current_cache);
    work.input_type = NJG_NMSCZH_GET_INPUTTYPE(word->stem.loc.current_cache);
    conn_tbl_max = NJG_NMSCZH_GET_CONN_TBL_MAX(work);
    suuji_tbl = NJG_NMSCZH_GET_SUUJI_YOMI_TABLE(work);

    /* 検索位置から数字繋がり候補テーブル要素番号、数字部分タイプを取得 */
    tblidx = (NJ_UINT16)(word->stem.loc.current);
    if (tblidx < conn_tbl_max) {
        ctbl = NJG_NMSCZH_GET_CONN_YOMI_TABLE(work);
        ctbl += tblidx;
    } else {
        /* 検索位置が不正。一度検索できた結果が格納されているので通ることはない */
        ctbl = NULL; /*NCH*/
        return (-1); /*NCH*/
    }

    /* 数字部分の読みの取り出し */
    slen = NJ_GET_YLEN_FROM_STEM(word) - ctbl->yomi_len;
    if ((slen <= 0) || (slen > NJ_MAX_NMSCZH_YOMI)) {
        /* 一度検索された結果が格納されているので通ることはない */
        return (-1); /*NCH*/
    }
    dst = candidate;

    tmp.kan_add_len = 0;
    /* bottom領域 */
    for (i = 0; i < NJ_MAX_NMSCZH_DIGIT_BOTTOM; i++) {
        tmp_num = (suuji_bottom >> (i * 4)) & 0x0f;
        if (tmp_num == NJG_NMSCZH_YOMI_TBL_ZH_END) {
            break;
        }
        tmp.kan_data[i] = suuji_tbl[tmp_num].ketapos;
        for (j = 0; j < suuji_tbl[tmp_num].additional_len; j++) {
            tmp.kan_add[tmp.kan_add_len] = suuji_tbl[tmp_num].additional[j];
            tmp.kan_add_len++;
        }
    }
    /* top領域 */
    if (i >= NJ_MAX_NMSCZH_DIGIT_BOTTOM) {
        for (; i < NJ_MAX_NMSCZH_DIGIT_TOP; i++) {
            tmp_num = (suuji_top >> ((i - NJ_MAX_NMSCZH_DIGIT_BOTTOM) * 4)) & 0x0f;
            if (tmp_num == NJG_NMSCZH_YOMI_TBL_ZH_END) {
                break;
            }
            tmp.kan_data[i] = suuji_tbl[tmp_num].ketapos;
            for (j = 0; j < suuji_tbl[tmp_num].additional_len; j++) {
                tmp.kan_add[tmp.kan_add_len] = suuji_tbl[tmp_num].additional[j];
                tmp.kan_add_len++;
            }
        }
    }
    tmp.kan_len = i;

    /* 結果文字列の格納 */
    len = 0;
    if (mode == NJG_NMSCZH_MODE_HYOKI) {
        /* バッファサイズ確認 */
        suushi_len = (NJ_UINT16)((ctbl->kouho_len * sizeof(NJ_CHAR)) / sizeof(NJ_UINT16));
        cand_len = ((NJ_UINT16)((tmp.kan_len) * sizeof(NJ_CHAR)) / sizeof(NJ_UINT16)) + suushi_len;
        max_len = (NJ_INT16)NJ_GET_KLEN_FROM_STEM(word);
        if ((size < ((max_len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) && (cand_len > size)) {
            /* 8桁までのため通ることはない */
            return (-1); /*NCH*/
        }

        /* 数字部分表記を格納 */
        for (i = 0; i < (NJ_UINT16)((tmp.kan_len * sizeof(NJ_CHAR)) / sizeof(NJ_UINT16)); i++) {
            if (njg_nmsc_convert_ksuuji_from_index_zh(tmp.kan_data[i], &tmp_str, &work) == 0) {
                /*変換失敗。通ることはない */
                return (-1); /*NCH*/
            }
            NJG_NMSCZH_COPY_INT16_TO_CHAR(dst, tmp_str);
            dst++;
            len++;
        }

        /* 数詞部分表記を格納 */
        for (i = 0; i < suushi_len; i++) {
            NJG_NMSCZH_COPY_INT16_TO_CHAR(dst, ctbl->kouho[i]);
            dst++;
            len++;
        }
        *dst = NJ_CHAR_NUL; 
    }

    if (mode == NJG_NMSCZH_MODE_ADDITIONAL) {
        /* バッファサイズ確認 */
        suushi_len = (NJ_UINT16)((ctbl->additional_len * sizeof(NJ_CHAR)) / sizeof(NJ_UINT16));
        cand_len = ((NJ_UINT16)((tmp.kan_add_len) * sizeof(NJ_CHAR)) / sizeof(NJ_UINT16)) + suushi_len;
        max_len = NJ_MAX_ADDITIONAL_LEN;
        if ((size < ((max_len + NJ_TERM_LEN) * sizeof(NJ_CHAR))) && (cand_len > size)) {
            return (-1); /*NCH*/
        }

        /* 数字部分付加情報を格納 */
        for (i = 0; i < (NJ_UINT16)((tmp.kan_add_len * sizeof(NJ_CHAR)) / sizeof(NJ_UINT16)); i++) {
            NJG_NMSCZH_COPY_INT16_TO_CHAR(dst, tmp.kan_add[i]);
            dst++;
            len++;
        }

        /* 数詞部分付加情報を格納 */
        for (i = 0; i < suushi_len; i++) {
            NJG_NMSCZH_COPY_INT16_TO_CHAR(dst, ctbl->additional[i]);
            dst++;
            len++;
        }
        *dst = NJ_CHAR_NUL;
    }

    /* 成功 */
    return len;
}

/**
 * giji_suuji_yomi_tbl[]を基に読み文字をtblidx位置から検索し、
 * 数字に置き換えられる読み文字数を返す。
 *
 * @param[in]  cnt       数字読み配列箇所
 * @param[out] yomi_len  数字に置き換えた読み文字の文字配列数
 * @param[in,out] tblidx    数字に置き換えた読み文字の数字読み文字テーブルインデックス番号
 *
 * @retval >0   置き換える数字(Hexデータ)。giji_suuji_yomi_tbl[].ketaposを返す。
 * @retval <=0  テーブル不一致
 */
static NJ_INT16 njg_nmsc_get_suuji_ketapos_zh(NJ_UINT16 cnt, NJ_UINT8 *yomi_len, NJ_UINT16 *tblidx, NJEX_NMSCZH_WORK *work) {
    const NJG_NMSCZH_CONNECT * nmsc_connect_base = NJG_NMSCZH_GET_CONN_CONNECT_TABLE((*work));
    const NJG_NMSCZH_CONNECT * nmsc_connect;
    const NJG_NMSCZH_SUUJIYOMITBL  * ptr = NJG_NMSCZH_GET_SUUJI_YOMI_TABLE(*work);
    NJ_INT16 index = work->yomi_connect_index[cnt];

    /* 数字と認識出来る範囲を超えると、不一致 */
    if ((cnt >= work->suuji_array_len) || (index < 0)) {
        return (-1); /* NCH */
    }
    nmsc_connect = nmsc_connect_base + index;

    /* 読み文字が指定範囲外 */
    if (*tblidx > nmsc_connect->suuji_end) {
        /* 降順にソートされているため，yomi の方が大きければ
         * それ以上検索する必要はない．
         */
        return (-1); /* NCH */
    } else if (*tblidx < nmsc_connect->suuji_start) {
        /* 降順にソートされているため，yomi の方が小さければ、
         * 範囲の最小を持ってくる
         */
        *tblidx = nmsc_connect->suuji_start; /* NCH */
    }

    /* 数字読みテーブルを検索 */
    ptr += (NJ_UINT8)*tblidx;

    *yomi_len = (NJ_UINT8)(ptr->len);
    return ptr->ketapos;
}

/**
 * 擬似候補取得処理：読み文字列から漢数字配列を作成する
 *
 *  この数字インデックスは、漢数字擬似候補を作成するための中間データである。(中国語用)
 *
 * @param[in]  yomi      擬似候補 読み
 * @param[out] work      作成した数字インデックステーブル
 *                       suuji_len       : 候補を作成したときのインデックデータの長さ
 *                       nmsczh_tbl_work : 候補を作成したときの各桁の読みテーブルインデックス
 *                       count           : 候補を作成した件数
 *
 * @retval 1  作成に成功
 * @retval 0  作成に失敗
 */
static NJ_INT16 njg_nmsc_get_suuji_array_from_yomi_zh(NJ_CHAR *yomi, NJEX_NMSCZH_WORK *work, NJ_UINT16 len) {
    const NJG_NMSCZH_CONNECT *ptr = NJG_NMSCZH_GET_CONN_CONNECT_TABLE((*work));
    const NJG_NMSCZH_CONNECT *tmp_ptr;
    NJ_UINT32 current_tmp, current_limit = NJG_NMSCZH_GET_CONN_TBL_MAX(*work);
    NJ_UINT16 yomi_alphabet;
    NJ_UINT8 i, j;
    NJ_UINT8 man_flag = 0, valid_flag;

    /* 初期化 */
    work->suuji_index_cnt = 0;
    work->suuji_array_len = 0;

    /* 読み文字が最大長を超える場合、最大長に揃える */
    if (len > NJ_MAX_NMSCZH_YOMI) {
        len = NJ_MAX_NMSCZH_YOMI;
    }

    for (i = 0; i < len; i++) {
        /* 初期化 */
        j = 0;
        work->yomi_connect_index[i] = (-1);
        work->kansuuji_hyouki_array[i] = 0;
        yomi_alphabet = NJG_NMSCZH_CONV_TO_WCHAR((yomi+i));
        /* 9文字以上有効の場合の万の位置 */
        valid_flag = (i < 8);
        /* 数字変換可能なアルファベット探索 */
        tmp_ptr = ptr;
        while (tmp_ptr->suuji_start > 0) {
            tmp_ptr = ptr + j;
            if (tmp_ptr->alphabet == yomi_alphabet) {
                work->yomi_connect_index[i] = j;
                work->suuji_array_len++;
                /* 9文字以上有効確認のための、万の位置確認 */
                man_flag |= (tmp_ptr->man_flag && valid_flag);
                break;
            }
            j++;
        }

        /* 該当するアルファベットがない場合、ループ解除 */
        if (work->yomi_connect_index[i] < 0) {
            break;
        }
    }

    for (i = 0; i <= NJG_NMSCZH_YOMI_MAX; i++) {
        current_tmp = 0;
        /* 長さposの数詞がある場合のみ検索する */
        if ((i <= len) && (njg_nmsc_search_candidate_zh((yomi + len - i), i, &current_tmp, work)) ) {
            work->suushi_start[i] = current_tmp;
        } else {
            work->suushi_start[i] = current_limit;
        }
    }

    /* 数字は8桁までのため、9文字目以上表示場合、途中に「万」が出ている必要がある*/
    if ((work->suuji_array_len > NJG_NMSCZH_KETA_MAX) && (!man_flag)) {
        work->suuji_array_len = NJG_NMSCZH_KETA_MAX;
    }

    return 1;
}


/**
 * 擬似候補取得処理：読み文字列から数字インデックスを作成する
 *
 *  この数字インデックスは、漢数字擬似候補を作成するための中間データである。(中国語用)
 *
 * @param[in]  yomi      擬似候補 読み
 * @param[in]  ylen      読み文字長
 * @param[out] work      作成した数字インデックステーブル
 *                       suuji_len       : 候補を作成したときのインデックデータの長さ
 *                       nmsczh_tbl_work : 候補を作成したときの各桁の読みテーブルインデックス
 *                       count           : 候補を作成した件数
 *
 * @retval >0 作成した候補数
 * @retval 0  作成できない
 */
static NJ_INT16 njg_nmsc_get_suuji_from_work_zh(NJ_UINT16 ylen, NJEX_NMSCZH_WORK *work, NJ_UINT8 *next_flag) {
    NJ_INT16  cnt, index, tmp_kan_len, err_pos, add_index;
    NJ_UINT16 *tblidx;
    NJ_UINT16 old_index, old_keta;
    NJ_UINT8  i, yomi_len, flag, zero_suujicnt, man_flag, sp_ni_flag, renzoku_suujicnt, renzoku_mode;
    const NJG_NMSCZH_SUUJIYOMITBL *suuji_tbl;
    const NJG_NMSCZH_CONNECT      *nmsc_connect = NJG_NMSCZH_GET_CONN_CONNECT_TABLE((*work));
    suuji_tbl = NJG_NMSCZH_GET_SUUJI_YOMI_TABLE(*work);

    /*
     * 最初に、読み文字列から、数字読みテーブルを基に
     * 数字インデックスを作成する。
     * 読みの重複する数字があるので、テーブルは末尾まで検索し、
     * 結果をworkへ保存する。
     */

    if (ylen > NJ_MAX_NMSCZH_YOMI) {
        return 0; /* NCH */
    }

    flag = 0;
    err_pos = 0;

    if ((*next_flag == 1) && (work->suuji_index_cnt > 0)) {
        /* 数字を新規作成するので、前回の数字から+1する */
        work->kansuuji_hyouki_array[ylen - 1] += 1;
    } else if (*next_flag > 1) {
        return 0; /* NCH */
    }

    while ((work->suuji_index_cnt + (*next_flag)) <= NJEX_NMSCZH_WORK_CNT) {
        /* 漢数字配列を整理 */
        i = (NJ_UINT8)ylen;
        while (i > 0) {
            i--;
            add_index = work->yomi_connect_index[i];
            if (add_index < 0) {
                return 0; /* NCH */
            } else if (work->kansuuji_hyouki_array[i] < (nmsc_connect+add_index)->suuji_start) {
                work->kansuuji_hyouki_array[i] = (nmsc_connect+add_index)->suuji_start;
            } else if (work->kansuuji_hyouki_array[i] > (nmsc_connect+add_index)->suuji_end) {
                if (i == 0) {
                    /* 最大桁を超えた場合、検索終了 */
                    return 0;
                }
                work->kansuuji_hyouki_array[i]   = (nmsc_connect+add_index)->suuji_start;
                work->kansuuji_hyouki_array[i-1] = work->kansuuji_hyouki_array[i-1] + 1;
            }
        }

        /* 文法関連の変数を初期化 */
        tmp_kan_len      = 0;  /* 表記文字数                                 */
        old_index        = 0;  /* 前回の数字インデックス                     */
        old_keta         = 0;  /* 前回の桁数字インデックス                   */
        renzoku_mode     = 0;  /* 連続モードフラグ                           */
        renzoku_suujicnt = 0;  /* 桁数字以外の文字が続いている漢数字の個数   */
        zero_suujicnt    = 0;  /* 「零」の桁から次の桁数字までの漢数字の個数 */
        man_flag         = 0;  /* 「万」有りフラグ                           */
        sp_ni_flag       = 0;  /* 「两」有りフラグ                           */
        err_pos          = 0;  /* エラー桁                                   */

        /* 読み文字位置を超えるまで読み文字を取り出す */
        for (cnt = 0; cnt < ylen; cnt++) {
            flag = 0;

            /* 数字は8桁までのため、9文字目を判定する場合、途中に「万」が出ている必要がある*/
            if ((cnt == NJG_NMSCZH_KETA_MAX) && (!man_flag)) {
                flag = 4;
                break;
            }

            /* 数字読みテーブル検索位置の更新 */
            tblidx = &(work->kansuuji_hyouki_array[cnt]);

            /*
             * 数字インデックスを work へ格納していく。
             * 例えば、読みが「yb」の場合、数字インデックスは、
             *「y」(「一」)と「b」(「百」)の2つが作成される。
             * 読みがどのように分割されるかは、数字読みテーブルの
             * 設定文字に左右される。
             */
            if ((index = njg_nmsc_get_suuji_ketapos_zh(cnt, &yomi_len, tblidx, work)) > 0) {
                if (((index > 0) && (index <= 9)) || (index == NJG_NMSCZH_FIND_ZERO)
                    || (index == NJG_NMSCZH_SP_NI)) { /* ０から９の数字*/

                    if (index == NJG_NMSCZH_SP_NI) {
                        sp_ni_flag = 1;
                    }

                    /* 「两」から数字は繋げない */
                    if (old_index == NJG_NMSCZH_SP_NI) {
                        flag = 2;
                    }

                    /* 「十」の後に「零」は繋げない */
                    if ((old_index == NJG_NMSCZH_KETA_JYUU) && (index == NJG_NMSCZH_FIND_ZERO)) {
                        flag = 2;
                    }

                    if ((index == NJG_NMSCZH_FIND_ZERO) && (zero_suujicnt == 0)) {
                        zero_suujicnt = 1;
                    } else if (zero_suujicnt > 0) {
                        /* 「零」から続いている桁数字以外の数字をカウント */
                        zero_suujicnt++;
                        if ((zero_suujicnt > 2) && (old_keta != 0)) {
                            /* 桁が前にあるとき「零」の後ろに付けられる漢数字は1つまで */
                            flag = 2;
                        }
                    }

                    /* 数字の連続個数をカウント */
                    renzoku_suujicnt++;

                    if ((renzoku_suujicnt > 2) && (renzoku_mode == 0)) {
                        /* 数字連続が3個以上で連続モードに移行 */
                        /* 桁数字もしくは「两」がある場合は連続モードに移れず文法エラーとする */
                        if ((old_keta != 0) || (sp_ni_flag == 1)) {
                            flag = 2;
                        } else {
                            renzoku_mode = 1;
                        }
                    }

                    /* 連続モードのときに「两」は許容しない */
                    if ((sp_ni_flag == 1) && (renzoku_mode == 1)) {
                        flag = 2;
                    }

                    /* 桁が前にあるときに零始まり以外の2文字以上の数字連続は許容しない */
                    if ((renzoku_suujicnt > 1) && (zero_suujicnt == 0) && (old_keta != 0)) {
                        flag = 2;
                    }

                    /* 「零」で終わる候補は連続数字以外作成不可とする */
                    if ((cnt == (ylen - 1)) && (index == NJG_NMSCZH_FIND_ZERO) && (old_keta != 0)) {
                        flag = 2;
                    }

                    /* 「两」で終わる候補は2文字以上のとき作成不可とする */
                    if ((cnt == (ylen - 1)) && (ylen > 1) && (index == NJG_NMSCZH_SP_NI)) {
                        flag = 2;
                    }
                } else {
                    switch (index) {
                    case NJG_NMSCZH_KETA_JYUU:  /* 十 */
                        if (old_keta == NJG_NMSCZH_KETA_JYUU) {
                            /* 「十十」など、「十」が連続する場合は作成不可とする */
                            flag = 2;
                        }
                        if (old_index == NJG_NMSCZH_SP_NI) {
                            /* 「两」からは繋がらない */
                            flag = 2;
                        }
                        if ((old_index == 1) && (cnt == 1)) {
                            /* 2文字目の「十」は「一」からは繋がらない */
                            flag = 2;
                        }
                        break;
                    case NJG_NMSCZH_KETA_HYAKU: /* 百 */
                        break;
                    case NJG_NMSCZH_KETA_SEN:   /* 千 */
                        if (old_index == 2) {
                            /* 「二」からは繋がらない */
                            flag = 2;
                        }
                        break;
                    case NJG_NMSCZH_KETA_MAN:   /* 万 */
                        if (old_keta != 0) {
                            if (old_index == NJG_NMSCZH_SP_NI) {
                                /* 最大8桁のため、前に桁があるとき「两」からは繋がらない */
                                flag = 2;
                            }
                        } else {
                            if (old_index == 2) {
                                /* 最大8桁のため、前に桁がないとき「二」からは繋がらない */
                                flag = 2;
                            }
                            if (old_index == 0) {
                                /* 万の前に桁か数字がないとき作成不可とする */
                                flag = 2;
                            }
                        }
                        if (man_flag == 1) {
                            /* 「三万七万」など「万」2回以上は作成不可とする */
                            flag = 2;
                        } else {
                            man_flag = 1;
                        }
                        break;
                    default:
                        /* エラーとして変換対象外とする */
                        return (-1); /*NCH*/
                    }
                    /*
                     * 桁数字共通の処理
                     */
                    if ((renzoku_mode == 1) || ((renzoku_suujicnt >= 2) && (old_keta == 0))) {
                        /* 連続数字の場合は桁数字を含むものは作成不可とする */
                        flag = 2;
                    }

                    if ((renzoku_suujicnt == 0) && (index != NJG_NMSCZH_KETA_MAN)) {
                        if ((index != NJG_NMSCZH_KETA_JYUU) || (cnt != 0)) {
                            /* 「万」でない、かつ桁数字の前に漢字がない場合、1文字目「十」以外は作成不可とする */
                            flag = 2;
                        }
                    }

                    if (old_index == NJG_NMSCZH_FIND_ZERO) {
                        /* 「零」からは繋がらない */
                        flag = 2;
                    }

                    if (zero_suujicnt > 2) {
                        /* 「零」から始まる漢数字は2つまでしか繋がらない */
                        flag = 2;
                    }

                    if ((old_keta == 0) && (zero_suujicnt > 0)) {
                        /* 前に桁がない状態で「零」から始まる漢数字は繋がらない */
                        flag = 2;
                    }

                    /* 「一百一千」など「万」以外の桁の逆転は作成不可とする */
                    if (index != NJG_NMSCZH_KETA_MAN) {
                        if ((old_keta != 0) && ((old_keta - index) <= 0)) {
                            flag = 2;
                        }
                    }

                    /* 前回桁の保存 */
                    old_keta = index;
                    /* 数字連続のカウント変数をクリア */
                    renzoku_suujicnt = 0;
                    zero_suujicnt = 0;
                }
                /*
                 * 数字、桁数字共通の処理
                 */

                /* 読み文字配列長判定 */
                if ((cnt + yomi_len) > ylen) {
                    /* cnt が ylen を超えたらエラー */
                    /* 簡体字pinyin、繁体字pinyin、繁体字注音では通らない */
                    flag = 2; /*NCH*/
                }

                /* 表記文字列長判定 */
                if ((tmp_kan_len + suuji_tbl[*tblidx].hyoki_len) >= NJ_MAX_RESULT_LEN) {
                    /* 簡体字pinyin、繁体字pinyin、繁体字注音では通らない */
                    flag = 2; /*NCH*/
                }

                /* flag判定 */
                if (flag != 0) {
                    /* flag = 1 : 探索完了(ここには来ないはずだが念のため) */
                    /* flag = 2 : 数字文法エラー */
                    /* flag = 4 : 数字桁数エラー(ここには来ないはずだが念のため) */
                    /* エラー桁の保存 */
                    /* エラーなしと区別するため、1を足して保存 */
                    if ((err_pos != 0) && (err_pos != ylen)) {
                        /* エラー桁の更新タイミングが異常 */
                        return (-1); /*NCH*/
                    }
                    err_pos = cnt + 1;
                    break;
                }

                /*
                 * 現状の桁までで文法的に正しい候補が選択できた
                 */

                /* 前回値保存 */
                old_index = index;

                /* 読み配列長と表記配列長の更新 */
                tmp_kan_len += suuji_tbl[*tblidx].hyoki_len;

            } else {
                /* テーブル不一致 */
                /* この桁に関して、テーブル末尾まで探索完了 */
                if (cnt == 0) { /* NCH */
                    /* 最上位桁まで検索完了 */
                    flag = 1; /* NCH */
                } else {
                    flag = 3; /* NCH */
                }
                break; /* NCH */
            }

            /* エラーがある場合、以降の文字の確認の必要なし */
            if (flag != 0) {
                break; /* NCH */
            }
        } /* end-of-for */
        /* workに読み長さを保存 */
        if (flag == 0) {
            /* 探索未完了 */
            work->suuji_len = ylen;
            if (*next_flag) {
                /* 新しく数字を作成した場合のみカウントする */
                work->suuji_index_cnt++;
            }
            return 1;
        } else {
            /* 新たな数字を作成するフラグ */
            *next_flag = 1;

            /* 次の数字作成 */
            if (err_pos < ylen) {
                /* エラー桁が下1桁でない場合、下位桁を探索済みとする */
                work->kansuuji_hyouki_array[cnt] = work->kansuuji_hyouki_array[cnt] + 1;
                for (i = cnt + 1; i < ylen; i++) {
                    work->kansuuji_hyouki_array[i] = 0;
                }
            } else {
                /* エラー桁が下１桁の場合、数字をプラス1する */
                work->kansuuji_hyouki_array[ylen - 1] += 1;
            }
        }
    }

    return 0;
}

/**
* 文字列を漢数字に変換する(イニシャル1文字→漢字(ここでは1文字))
*
* @param[in]  kan_data     入力文字(数字、もしくは独自の桁数字)
* @param[out] string       変換結果格納バッファ
*
* @retval 1  漢数字に変換できた
* @retval 0  漢数字に変換できない
* @retval -1 エラー
*/
static NJ_INT16 njg_nmsc_convert_ksuuji_from_index_zh(NJ_UINT16 kan_data, NJ_UINT16 *string, NJEX_NMSCZH_WORK *work) {
    const NJ_UINT16 *kurai_tbl;

    if (work->font_type == NJEX_NMSCZH_FONT_TYPE_SIMPLIFIED) {
        kurai_tbl = nmgiji_kurai_ksuuji_table_zh_cn;
    } else if (work->font_type == NJEX_NMSCZH_FONT_TYPE_TRADITIONAL) {
        kurai_tbl = nmgiji_kurai_ksuuji_table_zh_tw;
    } else {
        /* 定義外の字体 */
        return (-1); /*NCH*/
    }

    if ((kan_data > 0) && (kan_data < 10)) {
        *string = nmgiji_suuji_tbl_zh[kan_data];
    } else {
        switch (kan_data) {
        case NJG_NMSCZH_KETA_JYUU:
            *string = kurai_tbl[0];
            break;
        case NJG_NMSCZH_KETA_HYAKU:
            *string = kurai_tbl[1];
            break;
        case NJG_NMSCZH_KETA_SEN:
            *string = kurai_tbl[2];
            break;
        case NJG_NMSCZH_KETA_MAN:
            *string = kurai_tbl[3];
            break;
        case NJG_NMSCZH_FIND_ZERO:
            *string = nmgiji_suuji_tbl_zh[0];
            break;
        case NJG_NMSCZH_SP_NI:
            if (work->font_type == NJEX_NMSCZH_FONT_TYPE_SIMPLIFIED) {
                *string = NJG_NMSCZH_SP_NI_HYOKI_CN;
            } else if (work->font_type == NJEX_NMSCZH_FONT_TYPE_TRADITIONAL) {
                *string = NJG_NMSCZH_SP_NI_HYOKI_TW;
            } else {
                /* 定義外の字体 */
                return (-1); /*NCH*/
            }
            break;
        default:
            /* 定義外の値 */
            return 0; /*NCH*/
        }
    }
    return 1;
}

/**
 * 擬似候補取得処理：数字インデックスから数字データを作成する
 *
 * この数字データは、数字の候補テーブルを取り出すための要素として使用される。
 * @param[in]  tmp    作業領域
 *                    kan_data : 数字インデックス
 *                    kan_len  : 数字インデックスの要素数
 * @param[out] tmp    作業領域
 *                    gijiwork : 数字データ
 *                    gw_len   : 数字データの有効バイト
 *
 * @retval  0  指定された擬似候補を取得した
 * @retval -1  指定された擬似候補を取得できない
 */
static NJ_INT8 njg_nmsc_get_suuji_data_from_index_zh(PART_OF_NJ_ENV_ZH *tmp, NJ_UINT16 *renzoku) {
    NJ_INT32  *suuji_string;
    NJ_INT32 num_keta = 1;
    NJ_INT16 cnt, index;
    NJ_INT16 kanval, old_kanval = 0;
    NJ_UINT16 suuji_keta = 0, suuji_cnt = 0;
    NJ_UINT16 renzoku_cnt = 0;

    /* 数字データ長チェック */
    if (tmp->kan_len <= 0) {
        return (-1); /* NCH */
    }

    /* セットエリアの初期化*/
    for (cnt = 0; cnt < NJ_MAX_RESULT_LEN; cnt++) {
        tmp->gijiwork[cnt] = 0x00;
    }

    /*
     * 数字インデックスから数字データを作成する。
     * 数字インデックスは桁の大きい方から取り出して数字データに変換する。
     *   例) 漢字データ [9, NJ_ZH_KETA_SEN, 1]
     *       数字データ [9, 1, NJG_NMZH_FIND_ZERO, NJG_NM_FIND_ZERO]
     */
    for (cnt = (tmp->kan_len - 1); cnt >= 0; cnt--) {

        suuji_string = &(tmp->gijiwork[suuji_keta + suuji_cnt]);
        kanval = (NJ_INT16)tmp->kan_data[cnt];
        if ((kanval >= 1) && (kanval <= 9))  {
            /* 1から9の数字 */
            *(suuji_string) = kanval;
            suuji_cnt++;
            renzoku_cnt++;
        } else if (kanval == NJG_NMSCZH_SP_NI) {
            /* 两 */
            *(suuji_string) = 2;
            suuji_cnt++;
        } else if (kanval == NJG_NMSCZH_FIND_ZERO) {
            /* 零 */
            *(suuji_string) = 0;
            suuji_cnt++;
            renzoku_cnt++;
        } else {
            /* 桁漢数字共通処理 */
            if (suuji_cnt == 0) {
                /* 初回の場合、共通処理のみ行う */
                /* 一千、一千万、一十万の場合(数字なし->桁漢数字, 万 ->桁漢数字)チェックは不要 */
            } else if (old_kanval == NJG_NMSCZH_FIND_ZERO) {
                /* 零始まりの場合は桁の逆転を確認する */
                /* ケース : 一万零一 = 10001、一万零一十 = 10010 */
                if (suuji_cnt > NJG_NMSCZH_GET_KETA(kanval)) {
                    /* 漢数字「十、百、千」の逆転がないか確認 */
                    return (-1);
                }
            } else if (suuji_cnt == NJG_NMSCZH_GET_KETA(kanval)) {
                /* 桁が一致する場合はそのまま使用する */
            } else if (suuji_cnt == NJG_NMSCZH_GET_KETA(NJG_NMSCZH_KETA_JYUU)) {
                index = ((suuji_keta + NJG_NMSCZH_GET_KETA(kanval)) - 1);
                tmp->gijiwork[index] = tmp->gijiwork[suuji_keta];
                tmp->gijiwork[suuji_keta] = 0x00;
            } else {
                /* ケース(NG) : 一万一十、一万一百 */
                return (-1);
            }

            /* 各漢数字個別処理 */
            if (kanval >= NJG_NMSCZH_KETA_MAN) {
                /* 万以上の桁数字の場合 */
                if (suuji_keta >= kanval) {
                    /* 七万八万などは、漢数字としてみなさない*/
                    /* 数字インデックスでチェック済みのため通らないはず */
                    return (-1); /*NCH*/
                }

                /* 桁数を揃える */
                suuji_keta = NJG_NMSCZH_GET_KETA(kanval);
                suuji_cnt = 0;
            } else {
                /* 桁数を揃える */
                suuji_cnt = NJG_NMSCZH_GET_KETA(kanval);
            }
        }
        /* 数字、桁数字共通の処理 */
        /* 前のkanvalを記憶 */
        old_kanval = kanval;
    }/* end-of-for */

    if (old_kanval > NJG_NMSCZH_SUB_CNT_KETA) {
        /* 漢数字の桁前に数値がない場合
         * ・十では一桁目で桁の前に数字がない場合、十の位のデフォルトは1
         *   - (old_kanval == NJG_NMSCZH_KETA_JYUU)
         * ・それ以外の場合、エラー
         */
        if (old_kanval == NJG_NMSCZH_KETA_JYUU) {
            tmp->gijiwork[suuji_keta + suuji_cnt] = 1;
            suuji_cnt++;
        } else {
            return (-1); /*NCH*/
        }
    }

    /* 連続数字判定 */
    if ((renzoku_cnt > 1) && (renzoku_cnt == tmp->kan_len)) {
        *renzoku = 1;
    } else {
        *renzoku = 0;
    }

    /* 数値の桁数を取得 */
    tmp->gw_len = (suuji_keta + suuji_cnt);
    if (tmp->gw_len > NJG_NMSCZH_KETA_MAX) {
        /* 繋がり対象の桁を超えたため候補作成不可 */
        return (-1); /* NCH */
    }

    /* 数字部分の数値を取得 */
    tmp->num_value = 0;
    for (cnt = 0; cnt < tmp->gw_len; cnt++) {
        tmp->num_value += (NJ_INT32)(num_keta * tmp->gijiwork[cnt]);
        num_keta *= 10;
    }

    return 0;
}


/**
 * 接続単位読み文字候補２分検索処理
 *
 * @param[in]      pYomi      接続単位読み文字
 * @param[in]      tlen       接続単位読み文字長
 * @param[in, out] match_top  in: 検索先頭、out: 一致した先頭
 *
 * @retval 1  候補あり
 * @retval 0  候補なし
 */
static NJ_UINT16 njg_nmsc_search_candidate_zh(NJ_CHAR *pYomi, NJ_INT16 tlen, NJ_UINT32 *match_top, NJEX_NMSCZH_WORK *work) {

    NJ_INT16  cmp;
    NJ_UINT32 left_init, left, right, mid = 0;
    NJ_UINT16 findflg = 0;
    const NJG_NMSCZH_NUM_CONN_TBL *ctbl = NJG_NMSCZH_GET_CONN_YOMI_TABLE(*work);
    right = NJG_NMSCZH_GET_CONN_TBL_MAX(*work) - 1;

    if (tlen == 0) {
        if (*match_top == 0) {
            /* *match_top = 0; */
            return 1;
        } else {
            /* 読み長さ0は数詞なしの候補のみなので検索一致しない */
            return 0; /*NCH*/
        }
    }

    if (right < (*match_top)) {
        /* match_topが範囲外の場合の強制終了回避 */
        return 0; /* NCH */
    }

    /* match_topで値検索 */
    cmp = njg_nmsc_cmp_yomi_zh(pYomi, tlen, &ctbl[*match_top]);
    if (cmp == 0) {
        /* match_topが理想値 */
        return 1;
    } else if (cmp < 0) {
        /* match_top以前に合致するものがあるため、これ以降検索しても意味なし */
        return 0; /* NCH */
    }
    /* match_top以降に合致するものがあるため、２分探索で求める */
    /* 検索の左位置の初期値は入力値を参照する */
    left = *match_top;
    left_init = left;

    while (left <= right) {
        mid = left + ((right - left) / 2);

        /* 読み文字とテーブルの読み文字を比較する */
        cmp = njg_nmsc_cmp_yomi_zh(pYomi, tlen, &ctbl[mid]);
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
        while (*match_top > left_init) {
            /* インデックステーブルの1つ前の候補をチェック */
            if (NJG_NMSCZH_IS_CHK_YOMI(ctbl[*match_top].info) != 0) {
                break;
            }
            (*match_top)--;
        }
    }
    return findflg;
}

