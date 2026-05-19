/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2026 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_common.c
 *
 *  @brief  Wnn Framework Core 共通系処理
 *
 */
/***********************************************************/

#include "wfc_lib.h"
#include "wfc_common.h"
#include "nj_dic.h"
#include "njd.h"
#include "nj_ext.h"

/****************************************************************************/
/*                              DEFINE定義                                  */
/****************************************************************************/
/** 候補タイプ定義 */
#define WFC_STR_TYPE_CAND    0    /**< 候補リスト */
#define WFC_STR_TYPE_SEG     1    /**< 文節       */

/** 音節分割処理関連 */
#define WFC_INITIAL_TYPE_POS   0    /**< イニシャル情報位置 */
#define WFC_FUZZY_TYPE_POS     1    /**< ファジー情報位置 */
#define WFC_CAND_POS           2    /**< 音節文字列位置 */

/** ソート時スタックサイズ */
#define WFC_SORT_STACK_SIZE    3    /**< [log2(WFC_MAX_SYLLABLE_LEN)]より大きい整数 */

/** 分割コスト */
#define WFC_PARSE_COST_ORIGIN      1    /**< フル */
#define WFC_PARSE_COST_INITIAL     2    /**< イニシャル */
#define WFC_PARSE_COST_ALPHABET    3    /**< 英字候補 */

/** 分割コスト最大値 */
#define WFC_MAX_PARSE_COST    0xFFFF

/** カタカナ候補チェックフラグ */
#define WFC_KATAKANA_CHECK_UNABLE  0    /**< カタカナ候補チェック : 不可能 */
#define WFC_KATAKANA_CHECK_RESULT  1    /**< カタカナ候補チェック : 可能(候補構造体) */
#ifndef NJ_OPT_KATAKANA_CHECK_OFF
#define WFC_KATAKANA_CHECK_STRBUF  2    /**< カタカナ候補チェック : 可能(文字列) */
#endif /* NJ_OPT_KATAKANA_CHECK_OFF */

/* スワイプ入力関連 */
#define WFC_SWIPE_MAX_ADD_SEARCH_KEY_SET    (WFC_SWIPE_INTERNAL_MAX_SEARCH_KEY_SET - WFC_SWIPE_MAX_SEARCH_KEY_SET)    /**< 検索キーの曖昧セット情報最大格納数 */

/* 特殊文字 文字コード定義 */
#define WFC_REG_CHAR_L_BRACKET        (WFC_CHAR)0x5B00    /**< '[' */
#define WFC_REG_CHAR_R_BRACKET        (WFC_CHAR)0x5D00    /**< ']' */

/* スワイプ入力 曖昧文字セット情報追加内部関数 返り値定義 */
#define WFC_SWIPE_ADD_FLEXIBLE_SUCCESS                   0x0000      /**< 正常終了 */
#define WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG    0x0001      /**< 正常終了（正規表現パターン最大文字列長超過） */
#define WFC_SWIPE_ADD_FLEXIBLE_SEARCH_KEY_SET_OVER       0x0002      /**< 正常終了（検索キー最大格納数超過終了） */

/**
 * @brief 擬似候補判定マクロ
 *
 * @param[in]    res    処理結果格納構造体
 *
 */
#define WFC_IS_GIJI_CANDIDATE(res)                       \
           (((res)->operation_id &  NJ_TYPE_GIJI_BIT)    \
                                 == NJ_TYPE_GIJI_BIT)

/**
 * @brief 拡張検索候補判定マクロ
 *
 * @param[in]   result   処理結果格納構造体
 *
 */
#define WFC_IS_EXT_SEARCH_CANDIDATE(result)                                          \
            (((((result)->word.stem.loc.status >> 4) & 0x0f) == NJ_CUR_OP_COMP_EXT)  \
              || ((((result)->word.stem.loc.status >> 4) & 0x0f) == NJ_CUR_OP_FORE_EXT))


/****************************************************************************/
/*                              外部変数定義                                */
/****************************************************************************/


/****************************************************************************/
/*                              構造体定義                                  */
/****************************************************************************/
/**
 * @brief カタカナ候補判別用構造体
 */
typedef struct {
    NJ_RESULT  expect_katakana_result;                                /* 期待カタカナ候補 */
#ifndef NJ_OPT_KATAKANA_CHECK_OFF
    NJ_CHAR    expect_katakana_buf[NJ_MAX_RESULT_LEN + NJ_TERM_SIZE]; /* 期待カタカナ候補表記文字列バッファ */
#endif /* NJ_OPT_KATAKANA_CHECK_OFF */
    WFC_UINT8  expect_katakana_check_flg;                             /* 期待カタカナ候補indexチェック可能フラグ */
} WFC_CAND_KATAKANA_CHECK_INFO;

/****************************************************************************/
/*                          プロトタイプ宣言(内部関数宣言群)                */
/****************************************************************************/
/** WFCワーク領域サイズ取得関数 */
static WFC_UINT32 wfc_i_get_init_size(WFC_VOID);

/** WFC初期化関数 */
static WFC_INT16 wfc_i_initialize(WFC_UINT8 *wfc_class, WFC_UINT8 endian);

/** 擬似候補学習判定関数 */
static WFC_INT16 wfc_i_check_learn_giji(WFC_CLASS *wfc, NJ_RESULT *result, WFC_UINT16 *learn);

/** 候補学習関数 */
static WFC_INT16 wfc_i_select(WFC_CLASS *wfc, NJ_RESULT *l_result, NJ_RESULT *r_result, WFC_UINT16 idx, WFC_UINT16 type, WFC_UINT16 r_cnt);

/** 交ぜ書き読み文字列情報取得関数 */
static WFC_INT16 wfc_i_get_mix_yomi_info(WFC_CLASS *wfc, WFC_INT16 buf_pos);

/** 分割パターン整列関数 */
static WFC_VOID wfc_i_sort_divide_pos(WFC_PARSE_FILTER_OPTION *foption, WFC_INT16 left, WFC_INT16 right);

/** イニシャルファジー確認関数 */
static WFC_INT16 wfc_i_check_fuzzy(WFC_CLASS *wfc, WFC_CHAR *stroke, WFC_CHAR *candidate, WFC_CHAR is_initial, WFC_CHAR fuzzy_type);

/** 文字列分解関数 */
static WFC_INT16 wfc_i_divide_initial(WFC_CLASS *wfc, WFC_CHAR *string, WFC_CHAR *initial, WFC_CHAR *rest_string);

/** 完全一致フィルター */
static WFC_INT16 wfc_i_complete_filter(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);

/** 指定位置分割リスト取得用フィルタリング関数 */
static WFC_INT16 wfc_i_divide_list_filter(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);

/** 分割辞書使用モード単語登録情報設定関数 */
static WFC_INT16 wfc_i_set_parse_word_info(WFC_CLASS *wfc, WFC_CHAR *stroke, WFC_CHAR *string, NJ_WORD_INFO *winfo);

/** 区切り指定モード単語登録情報設定関数 */
static WFC_INT16 wfc_i_set_separate_word_info(WFC_CHAR *stroke, WFC_CHAR *string, NJ_WORD_INFO *winfo);

/** 完全一致優先モード単語登録情報設定関数 */
static WFC_INT16 wfc_i_set_complete_priority_word_info(WFC_CHAR *stroke, WFC_CHAR *string, NJ_WORD_INFO *winfo);

/** クイックモード単語登録情報設定関数 */
static WFC_INT16 wfc_i_set_quick_word_info(WFC_CHAR *stroke, WFC_CHAR *string, NJ_WORD_INFO *winfo);

/** ピンイン構文解析関数 */
static WFC_INT16 wfc_i_parse_pinyin(WFC_CLASS *wfc, NJ_CURSOR *nj_cursor, WFC_PARSE_RESULT* output, WFC_UINT8 output_num);

/** ハングル構文解析関数 */
static WFC_INT16 wfc_i_parse_hangul(WFC_CLASS *wfc, NJ_CURSOR *nj_cursor, WFC_PARSE_RESULT* output, WFC_UINT8 output_num);

/** ピンイン組み合わせ検索関数 */
static WFC_INT16 wfc_i_search_pair(WFC_CLASS *wfc, NJ_CURSOR *nj_cursor, WFC_CHAR *str, WFC_INT16 len);

/** 辞書更新関数 */
static WFC_INT16 wfc_i_update_dictionary(WFC_CLASS *wfc, WFC_UINT8 *src, WFC_UINT8 *dst, WFC_UINT16 max_cnt, WFC_UINT8 type);

/** 学習候補取得関数 */
static WFC_INT16 wfc_i_get_learn_prediction(WFC_CLASS *wfc, WFC_UINT16 s_cnt);

#ifndef NJ_OPT_KATAKANA_CHECK_OFF
/** カタカナ候補の文字列比較判別関数 */
static WFC_INT16 wfc_i_katakana_str_check(NJ_CLASS *iwnn, NJ_RESULT *p_result, NJ_CHAR *expect_katakana_str);
#endif /* NJ_OPT_KATAKANA_CHECK_OFF */

/** 学習候補の重複位置取得関数 */
static WFC_INT16 wfc_i_get_learn_duplicate_index(WFC_CLASS *wfc, NJ_RESULT *p_result, WFC_INT16 *index);

/** 予測候補順変更 優先候補確認関数 */
static WFC_INT16 wfc_i_cand_order_check(WFC_CLASS *wfc, NJ_RESULT *p_result, WFC_UINT16 index, WFC_UINT8 optimize, WFC_UINT8 order, WFC_CAND_KATAKANA_CHECK_INFO *check_info);

/** 予測候補順変更 候補リストのインデックステーブル作成 */
static WFC_INT16 wfc_i_set_index(WFC_CLASS *wfc, WFC_UINT16 cand_num);

/* スワイプ入力 曖昧文字セット情報追加関数 */
static WFC_INT16 wfc_i_add_swipe_flexible_info(NJ_CHARSET *nj_charset, WFC_SWIPE_INPUT_WORK *swipe_input);

/* スワイプ入力 曖昧文字セット設定関数 */
static WFC_INT16 wfc_i_swipe_set_charset(WFC_CLASS *wfc, WFC_CHARSET *charset, WFC_CHAR *src, WFC_UINT16 index);


/****************************************************************************/
/*                            公開関数                                      */
/****************************************************************************/
/**
 * @brief 情報取得API
 *
 * <b>処理内容</b>
 *  - WFC_CLASS領域を確保し、初期化する。
 *  - メモリ管理領域の確保。
 *  - 入出力エンディアン(endian)の保存。
 *  - 辞書セット設定の初期化。
 *  - iWnnエンジンオプション設定を行う。
 *  - 予測検索条件を初期化する。
 *  - iWnnエンジンを初期化する。
 * -  メモリアロケータ関数情報の保存。
 *  - 各機能に必要な領域の確保。
 *
 * @param[in]    endian             入出力エンディアン
 *                                    WFC_CHAR_TYPE_UTF16LE：UTF-16LE
 *                                    WFC_CHAR_TYPE_UTF16BE：UTF-16BE
 *                                    WFC_CHAR_TYPE_UTF8   ：UTF-8
 * @param[in]    mode               取得情報モード (ビット指定)
 *                                    WFC_INFO_OP_NORMAL：標準
 *                                    WFC_INFO_OP_MIX   ：交ぜ書き対応
 *                                    WFC_INFO_OP_PARSE ：入力分割対応
 * @param[in]    *func_allocator    アロケータ関数設定領域
 *
 * @retval    !=NULL    WFC_CLASS領域のポインタ
 * @retval    NULL      異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_UINT8* wfc_get_info(WFC_UINT8 endian, WFC_UINT32 mode, WFC_FUNC_ALLOCATOR *func_allocator) {
    WFC_UINT8    *wfc;                            /* WFC_CLASS領域 */
    WFC_MIX_AREA *mix_ptr = NULL;                 /* 交ぜ書き領域 */
    WFC_PARSE_FILTER_OPTION *parse_ptr = NULL;    /* 入力分割領域 */
    WFC_UINT32   size;                            /* WFC_CLASS領域サイズ */
    WFC_INT16    ret;                             /* 内部関数 戻り値 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    switch (endian) {
    case WFC_CHAR_TYPE_UTF16LE:
    case WFC_CHAR_TYPE_UTF16BE:
    case WFC_CHAR_TYPE_UTF8:
        break;
    default:
        return NULL;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 内部関数 WFCワーク領域サイズ取得関数 */
    /* WFC_CLASS構造体のメモリサイズを取得する */
    size = wfc_i_get_init_size();

    if (func_allocator != NULL) {
        /* どちらか片方のみ設定している場合、エラー */
        if ((func_allocator->func_malloc != NULL) && (func_allocator->func_free == NULL)) {
            return NULL;
        }
        if ((func_allocator->func_malloc == NULL) && (func_allocator->func_free != NULL)) {
            return NULL;
        }
    }

    /* 内部公開関数 wfc_sys_malloc関数*/
    /* 取得したWFC_CLASSサイズ分の領域を確保する */
    wfc = (WFC_UINT8*)wfc_sys_malloc(size, func_allocator);
    if (wfc == NULL) {
        return NULL; /*NCH*/
    }

    /* 内部関数 初期化関数 */
    ret = wfc_i_initialize(wfc, endian);
    if (ret < 0) {
        wfc_sys_free(wfc, func_allocator); /*NCH*/
        return NULL; /*NCH*/
    }

    if ((func_allocator != NULL) && (func_allocator->func_malloc != NULL) && (func_allocator->func_free != NULL)) {
        /* メモリアロケータ関数情報を保存する */
        ((WFC_CLASS *)wfc)->func_allocator = func_allocator;
    } else {
        ((WFC_CLASS *)wfc)->func_allocator = NULL;
    }

    /* 入力文字列初期化 */
    ((WFC_CLASS*)wfc)->input_stroke[0] = WFC_CHAR_NUL;

    /* 交ぜ書きに必要な領域 */
    if (mode & WFC_INFO_OP_MIX) {
        mix_ptr = (WFC_MIX_AREA*)wfc_sys_malloc(sizeof(WFC_MIX_AREA), func_allocator);
        if (mix_ptr == NULL) {
            wfc_sys_free(wfc, func_allocator); /*NCH*/
            return NULL; /*NCH*/
        }
        ((WFC_CLASS*)wfc)->mix_area = mix_ptr;
    } else {
        ((WFC_CLASS*)wfc)->mix_area = NULL;
    }

    /* 入力分割に必要な領域 */
    if (mode & WFC_INFO_OP_PARSE) {
        parse_ptr = (WFC_PARSE_FILTER_OPTION*)wfc_sys_malloc(sizeof(WFC_PARSE_FILTER_OPTION), func_allocator);
        if (parse_ptr == NULL) {
            if (mix_ptr != NULL) { /*NCH*/
                wfc_sys_free(mix_ptr, func_allocator); /*NCH*/
            }
            wfc_sys_free(wfc, func_allocator); /*NCH*/
            return NULL; /*NCH*/
        }
        ((WFC_CLASS*)wfc)->parse_foption = parse_ptr;
    } else {
        ((WFC_CLASS*)wfc)->parse_foption = NULL;
    }

    /* AI予測用ワーク領域の確保、および初期化 */
    ret = njex_aip_get_ext_area_size(&(((WFC_CLASS*)wfc)->iwnn), &size);
    if (ret < 0) {
        /* 例外時のエラーチェック追加 */
        if (parse_ptr != NULL) { /*NCH*/
            wfc_sys_free(parse_ptr, func_allocator); /*NCH*/
        }
        if (mix_ptr != NULL) { /*NCH*/
            wfc_sys_free(mix_ptr, func_allocator); /*NCH*/
        }
        wfc_sys_free(wfc, func_allocator); /*NCH*/
        return NULL; /*NCH*/
    }

    if (((WFC_CLASS*)wfc)->aiwork == NULL) {
        ((WFC_CLASS*)wfc)->aiwork = (WFC_UINT8*)wfc_sys_malloc(size, func_allocator);
        if (((WFC_CLASS*)wfc)->aiwork == NULL) {
            if (parse_ptr != NULL) { /*NCH*/
                wfc_sys_free(parse_ptr, func_allocator); /*NCH*/
            }
            if (mix_ptr != NULL) { /*NCH*/
                wfc_sys_free(mix_ptr, func_allocator); /*NCH*/
            }
            wfc_sys_free(wfc, func_allocator); /*NCH*/
            return NULL; /*NCH*/
        }
    }
    wfc_sys_memset(((WFC_CLASS*)wfc)->aiwork, 0x00, size);

    /* 定型表現予測用ワーク領域の確保、および初期化 */
    if (((WFC_CLASS*)wfc)->fep_work == NULL) {
        ((WFC_CLASS*)wfc)->fep_work = (WFC_UINT8*)wfc_sys_malloc(sizeof(NJ_FEP_WORK), func_allocator);
        if (((WFC_CLASS*)wfc)->fep_work == NULL) {
            wfc_sys_free(((WFC_CLASS*)wfc)->aiwork, func_allocator); /*NCH*/
            if (parse_ptr != NULL) { /*NCH*/
                wfc_sys_free(parse_ptr, func_allocator); /*NCH*/
            }
            if (mix_ptr != NULL) { /*NCH*/
                wfc_sys_free(mix_ptr, func_allocator); /*NCH*/
            }
            wfc_sys_free(wfc, func_allocator); /*NCH*/
            return NULL; /*NCH*/
        }
    }
    wfc_sys_memset(((WFC_CLASS*)wfc)->fep_work, 0x00, sizeof(NJ_FEP_WORK));

    /* 助詞補完予測用ワーク領域の確保、および初期化 */
    if (((WFC_CLASS*)wfc)->pcp_work == NULL) {
        ((WFC_CLASS*)wfc)->pcp_work = (WFC_UINT8*)wfc_sys_malloc(sizeof(NJ_PCP_WORK), func_allocator);
        if (((WFC_CLASS*)wfc)->pcp_work == NULL) {
            wfc_sys_free(((WFC_CLASS*)wfc)->fep_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->aiwork, func_allocator); /*NCH*/
            if (parse_ptr != NULL) { /*NCH*/
                wfc_sys_free(parse_ptr, func_allocator); /*NCH*/
            }
            if (mix_ptr != NULL) { /*NCH*/
                wfc_sys_free(mix_ptr, func_allocator); /*NCH*/
            }
            wfc_sys_free(wfc, func_allocator); /*NCH*/
            return NULL; /*NCH*/
        }
    }
    wfc_sys_memset(((WFC_CLASS*)wfc)->pcp_work, 0x00, sizeof(NJ_PCP_WORK));

    /* 記号交じり予測用ワーク領域の確保、および初期化 */
    if (((WFC_CLASS*)wfc)->smp_work == NULL) {
        ((WFC_CLASS*)wfc)->smp_work = (WFC_UINT8*)wfc_sys_malloc(sizeof(NJ_SMP_WORK), func_allocator);
        if (((WFC_CLASS*)wfc)->smp_work == NULL) {
            wfc_sys_free(((WFC_CLASS *)wfc)->pcp_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->fep_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS *)wfc)->aiwork, func_allocator); /*NCH*/
            if (parse_ptr != NULL) { /*NCH*/
                wfc_sys_free(parse_ptr, func_allocator); /*NCH*/
            }
            if (mix_ptr != NULL) { /*NCH*/
                wfc_sys_free(mix_ptr, func_allocator); /*NCH*/
            }
            wfc_sys_free(wfc, func_allocator); /*NCH*/
            return NULL; /*NCH*/
        }
    }
    wfc_sys_memset(((WFC_CLASS*)wfc)->smp_work, 0x00, sizeof(NJ_SMP_WORK));

    /* 不自然な変換抑制用ワーク領域の確保、および初期化 */
    if (((WFC_CLASS*)wfc)->ctrlconv_work == NULL) {
        ((WFC_CLASS*)wfc)->ctrlconv_work = (WFC_UINT8*)wfc_sys_malloc(sizeof(NJ_CTRLCONV_WORK), func_allocator);
        if (((WFC_CLASS*)wfc)->ctrlconv_work == NULL) {
            wfc_sys_free(((WFC_CLASS*)wfc)->smp_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->pcp_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->fep_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->aiwork, func_allocator); /*NCH*/
            if (parse_ptr != NULL) { /*NCH*/
                wfc_sys_free(parse_ptr, func_allocator); /*NCH*/
            }
            if (mix_ptr != NULL) { /*NCH*/
                wfc_sys_free(mix_ptr, func_allocator); /*NCH*/
            }
            wfc_sys_free(wfc, func_allocator); /*NCH*/
            return NULL; /*NCH*/
        }
    }
    wfc_sys_memset(((WFC_CLASS*)wfc)->ctrlconv_work, 0x00, sizeof(NJ_CTRLCONV_WORK));

    /* スワイプ入力関連情報の初期化 */
    wfc_sys_memset(&(((WFC_CLASS*)wfc)->swipe_area), 0x00, sizeof(WFC_SWIPE_AREA));

    /* 連文節変換拡張用ワーク領域の確保、および初期化 */
    if (((WFC_CLASS*)wfc)->ext_conv_work == NULL) {
        ((WFC_CLASS*)wfc)->ext_conv_work = (WFC_UINT8*)wfc_sys_malloc(sizeof(NJ_EXT_CONV_INFO), func_allocator);
        if (((WFC_CLASS*)wfc)->ext_conv_work == NULL) {
            wfc_sys_free(((WFC_CLASS*)wfc)->ctrlconv_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->smp_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->pcp_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->fep_work, func_allocator); /*NCH*/
            wfc_sys_free(((WFC_CLASS*)wfc)->aiwork, func_allocator); /*NCH*/
            if (parse_ptr != NULL) { /*NCH*/
                wfc_sys_free(parse_ptr, func_allocator); /*NCH*/
            }
            if (mix_ptr != NULL) { /*NCH*/
                wfc_sys_free(mix_ptr, func_allocator); /*NCH*/
            }
            wfc_sys_free(wfc, func_allocator); /*NCH*/
            return NULL; /*NCH*/
        }
    }
    wfc_sys_memset(((WFC_CLASS *)wfc)->ext_conv_work, 0x00, sizeof(NJ_EXT_CONV_INFO));

    /* iWnn取得情報モード設定 */
    ((WFC_CLASS *)wfc)->info_option_id = mode;
    ((WFC_CLASS *)wfc)->iwnn.info_option_id = mode;

    /* 確保/初期化したWFC_CLASS領域を返す */
    return wfc;
}


/**
 * @brief 初期化API
 *
 * <b>処理内容</b>
 *  - 予測検索条件を初期化する。
 *  - iWnnエンジンを初期化する。
 *  - 交ぜ書き領域を初期化する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 *
 * @retval    =1    正常
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_init(WFC_UINT8 *wfc_class) {
    WFC_CLASS  *wfc;    /* WFC_CLASS領域        */
    WFC_UINT32 size;    /* AI予測作業領域サイズ */
    WFC_INT16  ret;     /* 内部公開関数 戻り値  */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;


    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 動作モード 初期化 */
    wfc->mode = WFC_MODE_INIT;

    /* 入力文字列 初期化 */
    wfc->input_stroke[0] = WFC_CHAR_NUL;

    /* 変換候補 初期化 */
    WFC_SET_INIT_CONVERT(&wfc->conv_info);

    /* 予測候補 初期化 */
    wfc_com_set_init_candidate(&wfc->cand_info);

    /* 交ぜ書き領域 初期化 */
    if (wfc->mix_area != NULL) {
        wfc_sys_memset(wfc->mix_area, 0x00, sizeof(WFC_MIX_AREA));
    }

    /* 入力分割領域 初期化 */
    if (wfc->parse_foption != NULL) {
        wfc_sys_memset(wfc->parse_foption, 0x00, sizeof(WFC_PARSE_FILTER_OPTION));
    }

    /* AI予測用擬似辞書拡張領域 初期化 */
    njex_aip_get_ext_area_size(&(wfc->iwnn), &size);
    if (wfc->aiwork != NULL) {
        wfc_sys_memset(wfc->aiwork, 0x00, size);
    }
    wfc->option.aip_work = (NJ_VOID*)wfc->aiwork;

    /* 定型表現予測用ワーク領域 初期化*/
    if (wfc->fep_work != NULL) {
        wfc_sys_memset(wfc->fep_work, 0x00, sizeof(NJ_FEP_WORK));
    }
    wfc->option.fep_work = (NJ_VOID*)wfc->fep_work;

    /* 助詞補完予測用ワーク領域 初期化*/
    if (wfc->pcp_work != NULL) {
        wfc_sys_memset(wfc->pcp_work, 0x00, sizeof(NJ_PCP_WORK));
    }
    wfc->option.pcp_work = (NJ_VOID*)wfc->pcp_work;

    /* 記号交じり予測用ワーク領域 初期化*/
    if (wfc->smp_work != NULL) {
        wfc_sys_memset(wfc->smp_work, 0x00, sizeof(NJ_SMP_WORK));
    }
    wfc->option.smp_work = (NJ_VOID*)wfc->smp_work;

    /* 不自然な変換抑制用ワーク領域 初期化*/
    if (wfc->ctrlconv_work != NULL) {
        wfc_sys_memset(wfc->ctrlconv_work, 0x00, sizeof(NJ_CTRLCONV_WORK));
    }
    wfc->option.ctrlconv_work = (NJ_VOID*)wfc->ctrlconv_work;

    /* 連文節変換拡張用ワークエリア 初期化 */
    if (wfc->ext_conv_work != NULL) {
        wfc_sys_memset(wfc->ext_conv_work, 0x00, sizeof(NJ_EXT_CONV_INFO));
    }

    /* Engine API 初期化API */
    /* iWnnの変数を初期化する */
    ret = (WFC_INT16)njx_init(&(wfc->iwnn), &(wfc->option));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_INIT);
    }

    /* 外部関数 状況設定関数        */
    /* 現在の状況設定情報を設定する */
    ret = wfc_set_state((WFC_UINT8*)wfc, NULL);

    /* iWnn取得情報モードをWFC_GET_INFO(情報取得API)で設定した値に更新する */
    wfc->iwnn.info_option_id = wfc->info_option_id;

    return ret;
}


/**
 * @brief  終了API
 *
 * <b>処理内容</b>
 *  - 辞書セットの解放を行う。
 *  - メモリ管理領域の破棄。
 *  - WFC_CLASS領域の破棄。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 *
 * @retval    戻り値無し
 *
 */
WFC_EXTERN WFC_VOID wfc_destroy(WFC_UINT8 *wfc_class) {
    WFC_CLASS *wfc;        /* WFC_CLASS領域 */
    WFC_UINT8 loop_cnt;    /* ループ処理用  */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータは何も処理をせず終了 */
    if (wfc_class == NULL) {
        return;
    }

    wfc = (WFC_CLASS *)wfc_class;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 辞書アンマウント処理 */
    for (loop_cnt = 0; loop_cnt < WFC_DIC_SET_USE_MAX; loop_cnt++) {
        /* 外部関数 辞書セット設定解放API             */
        /* 指定辞書セット(dic_set_num)のメモリ解放処理を行う */
        wfc_free_dic_set(wfc_class, wfc->dic_set_info[loop_cnt].dic_set_num);
    }

    /* キャピタライズ制御フィルタ領域を破棄する */
    wfc_com_hash_filter_destroy(wfc);

    /* 活用形変形データを破棄する */
    if (wfc->option.conjugation_data != NULL) {
        wfc_sys_free(wfc->option.conjugation_data, wfc->func_allocator);
    }

    /* 交ぜ書き領域を破棄する */
    if (wfc->mix_area != NULL) {
        wfc_sys_free(wfc->mix_area, wfc->func_allocator);
    }

    /* 入力分割領域を破棄する */
    if (wfc->parse_foption != NULL) {
        wfc_sys_free(wfc->parse_foption, wfc->func_allocator);
    }

    /* AI予測用擬似辞書拡張領域を破棄する */
    if (wfc->aiwork != NULL) {
        wfc_sys_free(wfc->aiwork, wfc->func_allocator);
    }

    /* 定型表現予測用ワークエリアを破棄する */
    if (wfc->fep_work != NULL) {
        wfc_sys_free(wfc->fep_work, wfc->func_allocator);
    }

    /* 助詞補完予測用ワークエリアを破棄する */
    if (wfc->pcp_work != NULL) {
        wfc_sys_free(wfc->pcp_work, wfc->func_allocator);
    }

    /* 記号交じり予測用ワークエリアを破棄する */
    if (wfc->smp_work != NULL) {
        wfc_sys_free(wfc->smp_work, wfc->func_allocator);
    }

    /* 不自然な変換抑制用ワークエリアを破棄する */
    if (wfc->ctrlconv_work != NULL) {
        wfc_sys_free(wfc->ctrlconv_work, wfc->func_allocator);
    }

    /* 連文節変換拡張用ワークエリアを破棄する */
    if (wfc->ext_conv_work != NULL) {
        wfc_sys_free(wfc->ext_conv_work, wfc->func_allocator);
    }

    /* WFC_CLASS領域を破棄する */
    wfc_sys_free(wfc, wfc->func_allocator);

    return;
}


/**
 * @brief 入力文字列 設定API
 *
 * <b>処理内容</b>
 *  - WFC_CLASSに入力文字列を設定する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *string       入力文字列のポインタ
 *
 * @retval    >=0    成功
 * @retval    <0     異常
 *
 * @note
 *  - 入力文字列は、NULLターミネートされていること
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_input(WFC_UINT8 *wfc_class, WFC_UINT8 *string) {
    WFC_CLASS *wfc;    /* WFC_CLASS領域       */
    WFC_INT16 ret;     /* 内部公開関数 戻り値 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (string == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_INPUT);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 候補情報 初期化 */
    WFC_SET_INIT_CONVERT(&wfc->conv_info);
    wfc_com_set_init_candidate(&wfc->cand_info);

    /* 連文節変換拡張用ワーク領域 初期化 */
    wfc_sys_memset(((WFC_CLASS *)wfc)->ext_conv_work, 0x00, sizeof(NJ_EXT_CONV_INFO));

    /* キャピタライズ判定 初期化 */
    wfc->caps = WFC_STRING_UPPER_NONE;
    wfc->caps_2nd_idx = 0;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 内部公開関数 入力文字列内部文字コード変換 */
    /* 入力文字列を内部文字コードに変換する */
    ret = wfc_com_convert_internal(wfc, string, wfc->input_stroke, sizeof(wfc->input_stroke));
    if (ret >= 0) {
        wfc->input_stroke_len = wfc_sys_nj_strlen(wfc->input_stroke);
    } else {
        wfc->input_stroke_len = 0;
    }

    return ret;
}

/**
 * @brief スワイプ入力情報 設定API
 *
 * <b>処理内容</b>
 *  - WFC_CLASSにスワイプ入力情報を設定する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *swipe_input  スワイプ入力情報のポインタ
 * @param[in]        caps_type     キャピタライズ制御タイプ
 *                                   WFC_STRING_UPPER_NONE : 小文字
 *                                   WFC_STRING_UPPER_TOP  : 先頭のみ大文字
 *                                   WFC_STRING_UPPER_ALL  : 全体大文字
 *
 * @retval    >=0    成功
 * @retval    <0     異常
 *
 * @note
 *  - 入力文字列は、NULLターミネートされていること
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_swipe_input(WFC_UINT8 *wfc_class, WFC_SWIPE_INPUT_INFO *swipe_input, WFC_UINT8 caps_type) {
    WFC_CLASS *wfc;                        /* WFC_CLASS領域 */
    WFC_SWIPE_INPUT_WORK swipe_input_work; /* 処理用スワイプ入力情報 */
    WFC_SWIPE_AREA *swipe;                 /* スワイプ入力連携作業領域 */
    WFC_INT16 ret = 0;                     /* 内部公開関数 戻り値 */
    WFC_UINT16 j, cnt;                     /* ループ処理用 */
    WFC_UINT8 i;                           /* ループ処理用 */
    WFC_UINT8 recognized_string_len;       /* 認識文字列長 */
    WFC_CHAR  *ptr;                        /* 処理用文字列ポインタ */
    WFC_UINT8 len;                         /* 処理用文字列長 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (swipe_input == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_SWIPE_INPUT);
    }
    if (caps_type > WFC_STRING_UPPER_ALL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_CAPS_TYPE);
    }

    wfc = (WFC_CLASS *)wfc_class;
    swipe = &(wfc->swipe_area);

    if (wfc->active_dic_set_info == NULL) {
        /* 使用辞書セット情報の設定がNULLの場合、エラー */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    if (swipe->wex_swipe_area == NULL) {
        /* スワイプ入力作業領域が確保されていない場合は、エラーとする */
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_SWIPE_AREA);
    }

    recognized_string_len = (WFC_UINT8)wfc_sys_nj_strlen((WFC_UINT16*)(swipe_input->recognized_string));

    if (recognized_string_len == 0) {
        /* 認識文字列長が0の場合、エラー */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_RECOGNIZED_STRING);
    }

    if (swipe_input->search_key_set_size == 0) {
        /* 検索キーセット数が0の場合、エラー */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEARCH_KEY_SET_SIZE);
    }

    if (wfc_sys_nj_strlen((WFC_UINT16 *)(swipe_input->search_key_set[0].key_string)) == 0) {
        /* 検索キー先頭の検索キー文字列が空の場合、エラー */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEARCH_KEY_SET_STRING);
    }

    if (wfc_sys_nj_strlen((WFC_UINT16 *)(swipe_input->regex_string)) == 0) {
        /* 正規表現文字列が空の場合、エラー */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_REGEX_STRING);
    }

    wfc_sys_memset(&(swipe->charset), 0x00, sizeof(swipe->charset));
    wfc_sys_memset(&(swipe_input_work), 0x00, sizeof(WFC_SWIPE_INPUT_WORK));

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* キャピタライズ制御の手動制御を設定 */
    wfc->caps = WFC_MANUAL_CAPS | caps_type;
    wfc->caps_2nd_idx = 0;

    /* 正規表現・検索キー・検索キーセット数を設定 */
    swipe_input_work.search_key_set_size = swipe_input->search_key_set_size;
    wfc_sys_nj_strcpy((WFC_CHAR*)(swipe_input_work.regex_string), (WFC_CHAR*)(swipe_input->regex_string));
    for (i = 0; i < swipe_input_work.search_key_set_size; i++) {
        wfc_sys_nj_strcpy((WFC_CHAR*)(swipe_input_work.search_key_set[i].key_string), (WFC_CHAR*)(swipe_input->search_key_set[i].key_string));
        swipe_input_work.search_key_set[i].key_score = swipe_input->search_key_set[i].key_score;
    }

    /*  曖昧文字セット情報の追加 */
    if (wfc->active_dic_set_info->charset.charset_count != 0) {
        ret = wfc_i_add_swipe_flexible_info(&(wfc->active_dic_set_info->charset), &swipe_input_work);
        if (ret < 0) {
            return ret;
        }
    }

    /* キャピタライズ制御タイプを考慮し、内部のスワイプ入力情報を設定 */
    swipe->swipe_input_for_wfc.recognized_score    = swipe_input->recognized_score;
    swipe->swipe_input_for_wfc.search_key_set_size = swipe_input_work.search_key_set_size;

    ptr = (WFC_CHAR*)(swipe->swipe_input_for_wfc.recognized_string);
    wfc_com_to_upper(wfc->caps, wfc->caps_2nd_idx, &(wfc->active_dic_set_info->letterset),
                     (WFC_UINT8*)(swipe_input->recognized_string), (WFC_UINT8*)(ptr), recognized_string_len);

    for (i = 0; i < (swipe->swipe_input_for_wfc.search_key_set_size); i++) {
        wfc_com_to_upper(wfc->caps, wfc->caps_2nd_idx, &(wfc->active_dic_set_info->letterset),
                         (swipe_input_work.search_key_set[i].key_string), (swipe->swipe_input_for_wfc.search_key_set[i].key_string),
                         wfc_sys_nj_strlen((WFC_UINT16*)(swipe_input_work.search_key_set[i].key_string)));
        /* 検索キーのスコアを保存 */
        swipe->swipe_input_for_wfc.search_key_set[i].key_score = swipe_input_work.search_key_set[i].key_score;
    }

    wfc_sys_nj_strcpy((WFC_CHAR*)(swipe->swipe_input_for_wfc.regex_string), (WFC_CHAR*)(swipe_input_work.regex_string));

    /* 認識文字列の先頭文字を入力文字列に設定 */
    len = WFC_CHAR_LEN(ptr);
    wfc_sys_nj_strncpy(wfc->input_stroke, ptr, (WFC_UINT16)len);
    wfc->input_stroke[len] = WFC_CHAR_NUL;
    wfc->input_stroke_len = wfc_sys_nj_strlen(wfc->input_stroke);

    /* 検索キーからあいまい文字セットを設定 */
    cnt = 0;
    if (wfc_i_swipe_set_charset(wfc, swipe->charset, (WFC_CHAR*)(swipe_input->recognized_string), cnt) == 1) {
        /*
         * 認識文字列がキャピタライズされている場合、
         * キャピタライズ前の認識文字列の先頭文字をあいまい文字セットの置換後文字(to)に設定
         */
        cnt++;
    }

    for (i = 0; i < (swipe->swipe_input_for_wfc.search_key_set_size); i++) {

        if (wfc_i_swipe_set_charset(wfc, swipe->charset, (WFC_CHAR*)(swipe->swipe_input_for_wfc.search_key_set[i].key_string), cnt) == 1) {
            cnt++;
            if (cnt >= NJ_MAX_CHARSET) {
                /* あいまい文字セット上限 */
                break; /*NCH*/
            }
        }

        if (wfc_sys_nj_strcmp((WFC_CHAR*)(swipe_input_work.search_key_set[i].key_string), (WFC_CHAR*)(swipe->swipe_input_for_wfc.search_key_set[i].key_string)) != 0) {

            if (wfc_i_swipe_set_charset(wfc, swipe->charset, (WFC_CHAR*)(swipe_input_work.search_key_set[i].key_string), cnt) == 1) {
                cnt++;
                if (cnt >= NJ_MAX_CHARSET) {
                    /* あいまい文字セット上限 */
                    break; /*NCH*/
                }
            }
        }
    }

    /* 現在使用中の辞書セット内にあいまい文字セットに設定 */
    for (j = 0; j < cnt; j++) {
        wfc->active_dic_set_info->swipe_charset.from[j] = (WFC_CHAR*)(swipe->charset[j].from);
        wfc->active_dic_set_info->swipe_charset.to[j] = (WFC_CHAR*)(swipe->charset[j].to);
    }
    if (cnt < NJ_MAX_CHARSET) {
        *((WFC_CHAR*)(swipe->charset[cnt].from)) = WFC_CHAR_NUL;
        *((WFC_CHAR*)(swipe->charset[cnt].to)) = WFC_CHAR_NUL;
    }
    wfc->active_dic_set_info->swipe_charset.charset_count = cnt;

    /* 事前に正規表現のコンパイルを行う */
    ret = njex_regexp_compile(&(swipe->regexp), (WFC_CHAR*)(swipe->swipe_input_for_wfc.regex_string));
    if (ret < 0) {
        ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJEX_REGEXP_COMPILE);
    }

    swipe->swipe_stroke_max_len = recognized_string_len + WFC_SWIPE_STROKE_LEN_UPPER_LIMIT;
    if (swipe->swipe_stroke_max_len > WFC_MAX_LEN) {
        swipe->swipe_stroke_max_len = WFC_MAX_LEN;
    }
    swipe->swipe_stroke_min_len = 0;
    if (recognized_string_len > WFC_SWIPE_STROKE_LEN_LOWER_LIMIT) {
        swipe->swipe_stroke_min_len = recognized_string_len - WFC_SWIPE_STROKE_LEN_LOWER_LIMIT;
    }

    return ret;
}

/**
 * @brief 入力文字列 取得API
 *
 * <b>処理内容</b>
 *  - WFC_CLASSから入力文字列を取得する。
 *
 * @param[in]     *wfc_class    WFC_CLASS領域のポインタ
 * @param[out]    *string       入力文字列のポインタ
 * @param[in]     size          入力文字列バッファサイズ
 *
 * @retval    >=0   成功
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_input(WFC_UINT8 *wfc_class, WFC_UINT8 *string, WFC_UINT16 size) {
    WFC_CLASS *wfc;    /* WFC_CLASS領域       */
    WFC_INT16 ret;     /* 内部公開関数 戻り値 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (string == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_INPUT);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 内部公開関数 入力文字列外部文字コード変換 */
    /* 入力文字列を外部文字コードに変換する      */
    wfc = (WFC_CLASS*)wfc_class;

    ret = wfc_com_convert_external(wfc, &(wfc->input_stroke[wfc->conv_info.fix_stroke_len]), string, size, WFC_CAPITALIZE_OFF);

    return ret;
}


/**
 * @brief 状況設定 設定API
 *
 * <b>処理内容</b>
 *  - 現在の状況設定情報を設定する
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *state        状況設定構造体のポインタ
 *
 * @retval    =1     成功
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_state(WFC_UINT8 *wfc_class, WFC_STATE *state) {
    WFC_CLASS *wfc;        /* WFC_CLASS領域     */
    NJ_STATE  nj_state;    /* 現在設定値保存先  */
    WFC_INT16 ret = -1;    /* Engine API 戻り値 */
    WFC_UINT8 cnt;         /* ループ処理用      */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    wfc = (WFC_CLASS *)wfc_class;

    if (state != NULL) {
        /* 内部公開関数 wfc_sys_memset 実行 */
        /* 状況設定を初期化する */
        wfc_sys_memset(&nj_state, 0x00, sizeof(nj_state));

        /* 現在の設定値をコピー */
        for (cnt = 0; cnt < WFC_MAX_STATE; cnt++) {
            nj_state.system[cnt] = state->system[cnt];
        }
        nj_state.calc_parameter = (NJ_STATE_CALC_PARAMETER *)state->calc_parameter;

        /* Engine API 状況設定API */
        /* 状況適応予測のための状況パラメータの設定を行う */
        ret = (WFC_INT16)njx_set_state(&(wfc->iwnn), &nj_state);

    } else {
        /* Engine API 状況設定API */
        /* 状況適応予測のための状況パラメータの設定を行う */
        ret = (WFC_INT16)njx_set_state(&(wfc->iwnn), (NJ_STATE*)state);
    }

    if (ret < 0) {
        ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_SET_STATE);
    }

    return ret;
}


/**
 * @brief 状況設定 取得API
 *
 * <b>処理内容</b>
 *  - 現在の状況設定情報を取得する
 *
 * @param[in]     *wfc_class    WFC_CLASS領域のポインタ
 * @param[out]    *state        状況設定構造体のポインタ
 *
 * @retval    =1     成功
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_state(WFC_UINT8 *wfc_class, WFC_STATE *state) {
    WFC_CLASS *wfc;        /* WFC_CLASS領域     */
    NJ_STATE  nj_state;    /* 現在設定値保存先  */
    WFC_INT16 ret = -1;    /* Engine API 戻り値 */
    WFC_UINT8 cnt;         /* ループ処理用      */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (state == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_STATE);
    }

    wfc_sys_memset(&nj_state, 0x00, sizeof(nj_state));

    wfc = (WFC_CLASS *)wfc_class;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* Engine API 状況設定 API */
    /* iWnn内部で保持されている、現在の状況設定パラメータを返す */
    ret = (WFC_INT16)njx_get_state(&(wfc->iwnn), &nj_state);
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STATE);
    }

    /* 現在の設定値をコピー */
    for (cnt = 0; cnt < WFC_MAX_STATE; cnt++) {
        state->system[cnt] = nj_state.system[cnt];
    }
    state->calc_parameter = (WFC_STATE_CALC_PARAMETER *)nj_state.calc_parameter;

    return ret;
}


/**
 * @brief 辞書クリアAPI
 *
 * <b>処理内容</b>
 *  - 対象辞書の初期化を行う。
 *  - 対象辞書のチェック処理を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        type          対象辞書タイプ
 *                                   WFC_CLEAR_DIC_USER  ：ユーザ辞書
 *                                   WFC_CLEAR_DIC_LEARN ：学習辞書
 *                                   WFC_CLEAR_DIC_MORPHO：形態素解析学習辞書
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_clear_dictionary(WFC_UINT8 *wfc_class, WFC_UINT16 type) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域       */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報領域  */
    WFC_UINT16       dic_type;       /* 辞書タイプ          */
    WFC_INT16        ret;            /* 内部公開関数 戻り値 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (type > WFC_CLEAR_DIC_MORPHO) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_TYPE);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報を設定 */
    dicsetinfo = wfc->active_dic_set_info;
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (type == WFC_CLEAR_DIC_USER) {
        dic_type = dicsetinfo->user_dic_type;
    } else if (type == WFC_CLEAR_DIC_LEARN) {
        dic_type = dicsetinfo->learn_dic_type;
    } else {
        dic_type = dicsetinfo->learn_dic_type;
    }

    /* 内部公開関数 辞書情報初期化 API */
    /* ユーザ辞書、学習辞書、形態素解析学習辞書の初期化を行う。 */
    ret = wfc_dic_create_dic(wfc, dic_type);
    if (ret < 0) {
        return ret;
    }

    /* 内部公開関数 辞書チェック API 実行 */
    /* ユーザ辞書、学習辞書、形態素解析学習辞書のチェック処理を行う */
    ret = wfc_dic_check_dic(wfc, dic_type);
    if (ret < 0) {
        return ret;
    }

    if ((type == WFC_CLEAR_DIC_LEARN) && (dicsetinfo->learn_dic_uniq_idx >= 0)) {
        dic_type = dicsetinfo->learn_dic_uniq_type;

        /* 学習辞書(uniq)の初期化を行う */
        ret = wfc_dic_create_dic(wfc, dic_type);
        if (ret < 0) {
            return ret;
        }

        /* 学習辞書(uniq)のチェック処理を行う */
        ret = wfc_dic_check_dic(wfc, dic_type);
        if (ret < 0) {
            return ret;
        }
    }

    return 0;
}


/**
 *@brief 学習 API
 *
 * <b>処理内容</b>
 *  - 処理結果構造体の学習処理を行う。
 *  - 候補タイプが候補リストの場合
 *    - 検索結果をクリアする。
 *  - 候補タイプが文節の場合
 *    - 確定文節数をカウントアップする。
 *    - 確定候補の読みを取得し、確定読み情報を更新する。
 *
 * @param[in,out]    *wfc_class           WFC_CLASS領域のポインタ
 * @param[in]        seg_pos              文節位置(0-origin)
 * @param[in]        index                インデックス番号(0-origin)
 * @param[in]        learn_mode           学習モード
 *                                          WFC_SELECT_LEARN_AUTO : 学習辞書自動登録
 *                                          WFC_SELECT_LEARN_ON   : 学習辞書登録あり
 *                                          WFC_SELECT_LEARN_OFF  : 学習辞書登録なし
 * @param[in]        auto_next_predict    自動繋がり予測検索フラグ
 *                                          WFC_AUTO_NEXT_PREDICT_OFF : 自動繋がり予測検索無効
 *                                          WFC_AUTO_NEXT_PREDICT_ON  : 自動繋がり予測検索有効
 *
 * @retval    >=0    残りの文節数
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_select(WFC_UINT8 *wfc_class, WFC_UINT16 seg_pos, WFC_UINT16 index, WFC_UINT8 learn_mode, WFC_UINT8 auto_next_predict) {
    WFC_CLASS  *wfc;                                   /* WFC_CLASS領域        */
    WFC_CAND   *pcand;                                 /* 予測候補領域         */
    WFC_CONV   *pconv;                                 /* 変換候補領域         */
    NJ_RESULT  *result;                                /* 処理結果 領域        */
    WFC_UINT16 learn;                                  /* 処理結果 領域        */
    WFC_INT16  ret;                                    /* 学習要否判定用       */
    WFC_CHAR   tmp[NJ_MAX_RESULT_LEN+NJ_TERM_SIZE];    /* 一時候補文字列取得用 */
    WFC_UINT16 r_cnt;                                  /* 連文節処理結果数     */
    WFC_INT16  input_len;                              /* 使用入力文字数       */
    WFC_UINT16 rlt_index;                              /* 処理結果のindex      */
    WFC_UINT8  type;                                   /* 候補タイプ設定用     */
    WFC_UINT8  auto_input[WFC_UTF16_CHAR_SIZE];        /* 自動繋がり予測文字列 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    pcand = &(wfc->cand_info);
    pconv = &(wfc->conv_info);

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 候補タイプ別に処理 */
    switch (wfc->mode) {
    /* 予測候補取得/英数カナ変換モード */
    case WFC_MODE_PREDICTION:
    case WFC_MODE_EISUKANA:
        if (seg_pos != 0) {
            /* 第一文節目のみが対象 */
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        /* インデックスチェック */
        if (index >= pcand->candidate_cnt) {
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
        }

        rlt_index = WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            if ((index == 0) && (pcand->segment_cnt > 0)) {
                /* 候補リストの処理結果 取得 */
                result = &(pcand->segment[0]);

                /* 候補タイプ 文節 */
                type = WFC_STR_TYPE_SEG;

                /* 対象処理結果数 */
                r_cnt = pcand->segment_cnt;
            } else {
                /* 候補リストの処理結果 取得 */
                result = &(pcand->candidate[index]);

                /* 候補タイプ 候補リスト */
                type = WFC_STR_TYPE_CAND;

                /* 対象処理結果数 */
                r_cnt = 1;
            }
        } else {
            /* 候補リストの処理結果 取得 */
            if (WFC_IS_LEARN_INDEX(pcand->cand_order_index[index])) {
                result = &(pcand->learn_candidate[rlt_index]);
            } else {
                result = &(pcand->candidate[rlt_index]);
            }

            /* 候補タイプ 候補リスト */
            type = WFC_STR_TYPE_CAND;

            /* 対象処理結果数 */
            r_cnt = 1;
        }

        break;

    /* 連文節変換モード */
    case WFC_MODE_CONVERSION:
        /* インデックス/文節位置チェック */
        if (index == 0) {
            if (seg_pos != 0) {
                /* 第一文節目のみが対象 */
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            /* 候補リストの処理結果 取得 */
            result = &(pcand->segment[pconv->fix_seg_cnt]);

            /* 候補タイプ 文節 */
            type = WFC_STR_TYPE_SEG;
        } else {
            if (seg_pos != 0) {
                /* 第一文節目のみが対象 */
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (index >= pcand->candidate_cnt) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
            }

            /* 候補リストの処理結果 取得 */
            result = &(pcand->candidate[index]);

            /* 候補タイプ 候補リスト */
            type = WFC_STR_TYPE_CAND;
        }

        /* 対象処理結果数 */
        r_cnt = 1;

        break;

    /* 予測変換モード<交ぜ書きモード> */
    case WFC_MODE_MIX_PREDICTION:
        if (seg_pos != 0) {
            /* 第一文節目のみが対象 */
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        /* インデックスチェック */
        if (index >= pcand->candidate_cnt) {
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
        }

        /* 対象処理結果数 */
        r_cnt = wfc->mix_area->seg_cnt[index];

        /* インデックス取得 */
        index = wfc->mix_area->cand_index[index];

        /* 候補リストの処理結果 取得 */
        result = &(pcand->candidate[index]);

        /* 候補タイプ 候補リスト */
        type = WFC_STR_TYPE_CAND;

        break;

    /* 拡張連文節変換モード */
    case WFC_MODE_EXT_CONVERSION:
        /* 拡張連文節変換モードは全文節を一括で学習する */
        /* インデックス/文節位置は無視される */
        /* 候補リストの処理結果 取得 */
        result = pcand->segment;

        /* 候補タイプ 文節 */
        type = WFC_STR_TYPE_SEG;

        /* 対象処理結果数 */
        r_cnt = pcand->segment_cnt;

        break;

    default:
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    /* Engine API 候補文字列取得API 実行 */
    /* 処理結果構造体から、候補の候補文字列(処理結果)を取り出す */
    ret = (WFC_INT16)njx_get_candidate(&wfc->iwnn, result, (NJ_CHAR *)tmp, sizeof(tmp));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
    }

    switch (learn_mode) {
    case WFC_SELECT_LEARN_AUTO:
        /* 学習要否 判定 */
        if ((wfc_sys_nj_strlen(tmp) == 1) &&
            (((((WFC_UINT8*)tmp)[0] == 0x00) && (((WFC_UINT8*)tmp)[1] >= 0x30) && (((WFC_UINT8*)tmp)[1] <= 0x39)) ||
             ((((WFC_UINT8*)tmp)[0] == 0xFF) && (((WFC_UINT8*)tmp)[1] >= 0x10) && (((WFC_UINT8*)tmp)[1] <= 0x19)))) {
            learn = 0;
        } else {
            /* 擬似候補 判定 */
            ret = wfc_i_check_learn_giji(wfc, result, &learn);
            if (ret < 0) {
                return ret;
            }
        }
        break;

    case WFC_SELECT_LEARN_ON:
        learn = 1;
        break;

    case WFC_SELECT_LEARN_OFF:
        learn = 0;
        break;

    default:
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_LEARN);
    }

    /* 内部関数 候補学習API */
    /* 候補取得タイプに応じて、学習処理を行う */
    if (learn != 0) {
        ret = wfc_i_select(wfc, result, result, index, type, r_cnt);
    } else {
        ret = wfc_i_select(wfc, NULL, result, index, type, r_cnt);
    }
    if (ret < 0) {
        return ret;
    }

    wfc_com_set_init_separate_info(wfc->parse_foption);
    wfc_com_init_swipe_area(&(wfc->swipe_area));

    if (wfc->mode == WFC_MODE_EXT_CONVERSION) {
        /* Engine API かな漢字変換拡張情報クリアAPI */
        ret = njx_clear_ext_info(&(wfc->iwnn), result, (NJ_EXT_CONV_INFO *)wfc->ext_conv_work);
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_CLEAR_EXT_INFO); /*NCH*/
        }
    }

    if ((wfc->mode == WFC_MODE_PREDICTION)         ||
        (wfc->mode == WFC_MODE_EISUKANA)           ||
        (wfc->mode == WFC_MODE_MIX_PREDICTION)) {
        /* 変換モードが"予測変換モード(補正あり含む)" or "英数カナ変換モード" or "予測変換モード<交ぜ書きモード>" */
        /* 候補情報 初期化 */
        WFC_SET_INIT_CONVERT(pconv);
        wfc_com_set_init_candidate(pcand);

        if (auto_next_predict == WFC_AUTO_NEXT_PREDICT_ON) {
            /* 繋がり予測検索 */
            wfc_sys_memset(auto_input, 0x00, sizeof(auto_input));
            ret = wfc_set_input(wfc_class, auto_input);
            if (ret < 0) {
                return ret; /*NCH*/
            }

            ret = wfc_get_conversion_v1(wfc_class, WFC_MODE_PREDICTION, 0, 0, WFC_MAX_LEN, NJ_DEFAULT_MODE);
            if (ret < 0) {
                return ret; /*NCH*/
            }
        }

        /* 残文節なし */
        ret = 0;

    } else {
        if (wfc->active_dic_set_info->parse_dic_flg == 0) {
            input_len = (WFC_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(result->word))
                                    + NJ_GET_YLEN_FROM_FZK(&(result->word)));
        } else {
            input_len = wfc_get_input_data(wfc_class, 0, 0, NULL, 0);
        }

        /* 上記以外 */
        /* 確定文節情報 更新 */
        if (wfc->mode == WFC_MODE_EXT_CONVERSION) {
            pconv->fix_seg_cnt += r_cnt;
        } else {
            pconv->fix_seg_cnt++;
        }

        if (pcand->segment_cnt <= pconv->fix_seg_cnt) {
            /* 全文節確定 */

            /* 候補情報 初期化 */
            WFC_SET_INIT_CONVERT(pconv);
            wfc_com_set_init_candidate(pcand);

            /* 残文節なし */
            ret = 0;

        } else {
            /* 全文節未確定の場合 */
            /* 確定済みの入力文字列長に加算 */
            pconv->fix_stroke_len += input_len;

            if (wfc->active_dic_set_info->parse_dic_flg == 0) {
                /* 文節区切り位置を更新 */
                pconv->divide_pos = (WFC_UINT8)(NJ_GET_YLEN_FROM_STEM_EXT(&(pcand->segment[pconv->fix_seg_cnt].word))
                                                + NJ_GET_YLEN_FROM_FZK(&(pcand->segment[pconv->fix_seg_cnt].word)));
            } else {
                pconv->divide_pos = (WFC_UINT8)wfc_get_input_data(wfc_class, 0, 0, NULL, 0);
            }

            /* すでに格納されている全候補は無効のため、初期化 */
            pcand->candidate_cnt = 0;
            /* 残文節数を再計算 */
            ret = (WFC_UINT16)(pcand->segment_cnt - ((WFC_UINT16)pconv->fix_seg_cnt));
        }
    }

    return ret;
}


/**
 * @brief 学習アンドゥ API
 *
 * <b>処理内容</b>
 *  - 指定した回数分、学習情報をアンドゥする。
 *  - 併せて前確定情報もクリアする。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        count         学習アンドゥ回数
 *
 * @retval    >=0    アンドゥした回数
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_undo(WFC_UINT8 *wfc_class, WFC_UINT16 count) {
    WFC_CLASS *wfc;       /* WFC_CLASS領域     */
    WFC_INT16 ret = 0;    /* Engine API 戻り値 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* Engine API 学習アンドゥAPI 実行 */
    /* 指定したアンドゥ回数分、学習情報をアンドゥする */
    /* また、前確定情報も合わせてクリアする */
    ret = njx_undo(&(wfc->iwnn), count);
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_UNDO);
    }

    wfc_com_set_init_separate_info(wfc->parse_foption);

    return ret;
}

/**
 * @brief 学習候補判定API
 *
 * <b>処理内容</b>
 *  - インデックス番号に対応する予測候補が学習辞書であるかのチェックを行う
 *
 * @param[in]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]    index         インデックス番号(0-origin)
 *
 * @retval    =1    学習候補あり
 * @retval    =0    学習候補なし
 *
 * @attention
 *  - 予測変換API(wfc_get_conversion())にて予測候補を取得してから、本APIを利用してください。
 *
 */
WFC_EXTERN WFC_INT16 wfc_is_learn_word(WFC_UINT8 *wfc_class, WFC_UINT16 index) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域       */
    WFC_CAND         *cand_info;     /* 予測候補領域        */
    WFC_CONV         *conv_info;     /* 変換候補領域        */
    NJ_RESULT        *result;        /* 処理結果            */
    WFC_INT16        ret = 0;        /* 戻り値用            */
    WFC_UINT16       rlt_index;      /* 処理結果のindex     */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        /* "学習候補なし(0)"を返す */
        return 0;
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        /* "学習候補なし(0)"を返す */
        return 0;
    }

    /* 変換モード毎に処理を行う */
    switch (wfc->mode) {
    case WFC_MODE_PREDICTION :
        /* 予測変換モード */
        cand_info = &(wfc->cand_info);
        if (cand_info->candidate_cnt <= index) {
            /* 予測候補数以上の指定は"学習候補なし(0)"を返却 */
            return 0;
        }

        rlt_index = WFC_GET_CAND_ORDER_INDEX(cand_info->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            result = &(cand_info->candidate[index]);
        } else {
            if (WFC_IS_LEARN_INDEX(cand_info->cand_order_index[index])) {
                result = &(cand_info->learn_candidate[rlt_index]);
            } else {
                result = &(cand_info->candidate[rlt_index]);
            }
        }
        break;

    case WFC_MODE_CONVERSION :
        /* 連文節変換モード */
        /* 先頭候補指定 */
        cand_info = &(wfc->cand_info);
        conv_info = &(wfc->conv_info);
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (index >= (cand_info->segment_cnt - conv_info->fix_seg_cnt)) {
                /* 解析文節数以上の指定は"学習候補なし(0)"を返却 */
                return 0;
            }
            result = &(cand_info->segment[index]);
        } else {
            /* まだ取得していない候補の場合、"学習候補なし(0)"を返す */
            if (index >= cand_info->candidate_cnt) {
                return 0;
            }
            result = &(cand_info->candidate[index]);
        }
        break;

    case WFC_MODE_EXT_CONVERSION:
        /* 拡張連文節変換モード */
        cand_info = &(wfc->cand_info);
        conv_info = &(wfc->conv_info);
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (index >= (cand_info->segment_cnt - conv_info->fix_seg_cnt)) {
                /* 解析文節数以上の指定は"学習候補なし(0)"を返却 */
                return 0;
            }
            result = &(cand_info->segment[cand_info->seg_pos]);
        } else {
            /* まだ取得していない候補の場合、"学習候補なし(0)"を返す */
            if (index >= cand_info->candidate_cnt) {
                return 0;
            }
            result = &(cand_info->candidate[index]);
        }
        break;

    default:
        return 0;
    }

    /* オペレーションIDから辞書タイプを取得する */
    if (NJ_GET_RESULT_DIC(result->operation_id) == NJ_DIC_LEARN) {
        ret = 1;
    }

    /* オペレーションIDから読み情報を取得する */
    if (NJ_GET_RESULT_YOMI(result->operation_id) == NJ_YOMI_SYMBOL_MIXED_LEARN) {
        ret = 1;
    }

    return ret;
}


/**
 * @brief 擬似候補判定API
 *
 * <b>処理内容</b>
 *  - インデックス番号に対応する予測候補が擬似候補であるかのチェックを行う
 *
 * @param[in]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]    index         インデックス番号(0-origin)
 *
 * @retval    =1    擬似候補あり
 * @retval    =0    擬似候補なし
 *
 * @attention
 *  - 予測変換API(wfc_get_conversion())にて予測候補を取得してから、本APIを利用してください。
 *
 */
WFC_EXTERN WFC_INT16 wfc_is_giji_word(WFC_UINT8 *wfc_class, WFC_UINT16 index) {
    WFC_CLASS *wfc;          /* WFC_CLASS領域 */
    WFC_CAND  *cand_info;    /* 予測候補領域 */
    WFC_CONV  *conv_info;    /* 変換候補領域 */
    NJ_RESULT *result;       /* 処理結果 */
    WFC_INT16 ret = 0;       /* 戻り値用 */
    WFC_UINT16 rlt_index;    /* 処理結果のindex */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータは"擬似候補なし(0)"を返却 */
    if (wfc_class == NULL) {
        /* "擬似候補なし(0)"を返す */
        return 0;
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        /* "擬似候補なし(0)"を返す */
        return 0;
    }

    /* 変換モード毎に処理を行う */
    switch (wfc->mode) {
    case WFC_MODE_PREDICTION :
    case WFC_MODE_EISUKANA :
        /* 予測変換モード */
        cand_info = &(wfc->cand_info);
        if (cand_info->candidate_cnt <= index) {
            /* 予測候補数以上の指定は"擬似候補なし(0)"を返却 */
            return 0;
        }

        rlt_index = WFC_GET_CAND_ORDER_INDEX(cand_info->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            result = &(cand_info->candidate[index]);
        } else {
            if (WFC_IS_LEARN_INDEX(cand_info->cand_order_index[index])) {
                result = &(cand_info->learn_candidate[rlt_index]);
            } else {
                result = &(cand_info->candidate[rlt_index]);
            }
        }
        break;

    case WFC_MODE_CONVERSION :
        /* 連文節変換モード */
        /* 先頭候補指定 */
        cand_info = &(wfc->cand_info);
        conv_info = &(wfc->conv_info);
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (index >= (cand_info->segment_cnt - conv_info->fix_seg_cnt)) {
                /* 解析文節数以上の指定は"擬似候補なし(0)"を返却 */
                return 0;
            }
            result = &(cand_info->segment[index]);
        } else {
            /* まだ取得していない候補の場合、"擬似候補なし(0)"を返す */
            if (index >= cand_info->candidate_cnt) {
                return 0;
            }
            result = &(cand_info->candidate[index]);
        }
        break;

    case WFC_MODE_EXT_CONVERSION:
        /* 拡張連文節変換モード */
        cand_info = &(wfc->cand_info);
        conv_info = &(wfc->conv_info);
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (index >= (cand_info->segment_cnt - conv_info->fix_seg_cnt)) {
                /* 解析文節数以上の指定は"擬似候補なし(0)"を返却 */
                return 0;
            }
            result = &(cand_info->segment[cand_info->seg_pos]);
        } else {
            /* まだ取得していない候補の場合、"擬似候補なし(0)"を返す */
            if (index >= cand_info->candidate_cnt) {
                return 0;
            }
            result = &(cand_info->candidate[index]);
        }
        break;

    default:
        return 0;
    }

    if (WFC_IS_GIJI_CANDIDATE(result) != 0) {
        /* 擬似候補 */
        ret = 1;
    }

    return ret;
}


/**
 * @brief 単語 登録API
 *
 * <b>処理内容</b>
 *  - 単語登録情報の内容を学習可能辞書へ登録する。
 *  - (ユーザ辞書、学習辞書、擬似辞書)
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *yomi         読み文字列のポインタ
 * @param[in]        *repr         候補文字列のポインタ
 * @param[in]        group         品詞グループ
 *                                   WFC_HINSI_MEISI        ：名詞(スル活用あり)
 *                                   WFC_HINSI_JINMEI       ：人名、2：名詞(スル活用なし)
 *                                   WFC_HINSI_MEISI_NO_CONJ：地名/駅名
 *                                   WFC_HINSI_KIGOU        ：記号
 *                                   その他                 ：詳細取得
 * @param[in]        type          登録先辞書種別
 *                                   WFC_WORD_ADD_USER      ：ユーザ辞書
 *                                   WFC_WORD_ADD_LEARN     ：学習辞書
 *                                   WFC_WORD_ADD_GIJI      ：擬似辞書
 * @param[in]        connect       関係学習フラグ
 *                                   WFC_CONNECT_OFF        ：関係学習しない
 *                                   WFC_CONNECT_ON         ：関係学習する
 * @param[in]        mode          登録モード
 *                                   WFC_ADD_WORD_DEFAULT          ：通常モード
 *                                   WFC_ADD_WORD_PARSE            ：分割辞書使用モード
 *                                   WFC_ADD_WORD_SEPARATE         ：区切り指定モード
 *                                   WFC_ADD_WORD_COMPLETE_PRIORITY：完全一致優先モード
 *                                   WFC_ADD_WORD_QUICK            ：クイックモード
 *
 * @retval    >=0    正常終了
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_add_word(WFC_UINT8 *wfc_class, WFC_UINT8 *yomi, WFC_UINT8 *repr,
                                  WFC_UINT32 group, WFC_UINT8 type, WFC_UINT8 connect, WFC_UINT8 mode) {
    WFC_CLASS       *wfc = NULL;     /* WFC_CLASS領域     */
    WFC_SEARCH_INFO *search_info;    /* 検索情報領域      */
    NJ_WORD_INFO    winfo;           /* 単語登録情報領域  */
    WFC_INT16       ret;             /* Engine API 戻り値 */
    WFC_CHAR        tmp_yomi[WFC_MAX_ADDITIONAL_LEN + WFC_TERM_LEN];    /* 入力読み文字列(内部コード) */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (yomi == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_YOMI_NULL);
    }
    if (repr == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_REPRO_NULL);
    }
    if (type > WFC_WORD_ADD_GIJI) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_TYPE);
    }
    if (connect > WFC_CONNECT_ON) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_CONNECT_FLG);
    }
    if (mode > WFC_ADD_WORD_QUICK) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_ADD_WORD_MODE);
    }

    wfc_sys_memset(&winfo, 0x00, sizeof(NJ_WORD_INFO));

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    search_info = &(wfc->search_info);

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 辞書セットを設定 */
    search_info->iwnn.dic_set = search_info->dicset;

    /* 読み文字列の文字コードを変換 */
    ret = wfc_com_convert_internal(wfc, yomi, tmp_yomi, sizeof(tmp_yomi));
    if (ret < 0) {
        return ret;
    }
    /* 候補文字列の文字コードを変換 */
    ret = wfc_com_convert_internal(wfc, repr, (WFC_CHAR *)winfo.kouho, sizeof(winfo.kouho));
    if (ret < 0) {
        return ret;
    }

    switch (mode) {
    case WFC_ADD_WORD_DEFAULT:
        /* 読み文字列の文字コードを変換 */
        ret = wfc_com_convert_internal(wfc, yomi, (WFC_CHAR *)winfo.yomi, sizeof(winfo.yomi));
        if (ret < 0) {
            return ret;
        }
        break;

    case WFC_ADD_WORD_PARSE:
        ret = wfc_i_set_parse_word_info(wfc, tmp_yomi, winfo.kouho, &winfo);
        if (ret < 0) {
            return ret;
        }
        break;

    case WFC_ADD_WORD_SEPARATE:
        ret = wfc_i_set_separate_word_info(tmp_yomi, winfo.kouho, &winfo);
        if (ret < 0) {
            return ret;
        }
        break;

    case WFC_ADD_WORD_COMPLETE_PRIORITY:
        ret = wfc_i_set_complete_priority_word_info(tmp_yomi, winfo.kouho, &winfo);
        if (ret < 0) {
            return ret;
        }
        break;

    case WFC_ADD_WORD_QUICK:
        ret = wfc_i_set_quick_word_info(tmp_yomi, winfo.kouho, &winfo);
        if (ret < 0) {
            return ret;
        }
        break;
    default: /*NCH*/
        /* modeの範囲チェック済みのため、ここは通らない */
        break; /*NCH*/
    }

    if (group > NJ_HINSI_KIGOU) {
        winfo.hinsi_group    = NJ_HINSI_DETAIL;
        winfo.stem.hinsi     = (NJ_UINT32)group;
        winfo.stem.yomi_len  = (NJ_UINT16)wfc_sys_nj_charlen(winfo.yomi);
        winfo.stem.kouho_len = (NJ_UINT16)wfc_sys_nj_charlen(winfo.kouho);
    } else {
        winfo.hinsi_group = (NJ_UINT8)group;
    }

    /* Engine API 単語登録API 実行 */
    /* 単語登録APIの処理結果を取り出す */
    ret = (WFC_INT16)njx_add_word(&(search_info->iwnn), &winfo, type, connect);
    if (ret < 0) {
        if (NJ_GET_ERR_CODE(ret) == NJ_ERR_USER_DIC_FULL) {
            ret = WFC_SET_ERR_CODE(WFC_ERR_USER_DIC_FUL);
        } else if (NJ_GET_ERR_CODE(ret) == NJ_ERR_SAME_WORD) {
            ret = WFC_SET_ERR_CODE(WFC_ERR_SAME_WORD);
        } else {
            ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_ADD_WORD);
        }
    }

    return ret;
}


/**
 * @brief 単語 削除API
 *
 * <b>処理内容</b>
 *  - 検索結果から単語削除を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        index         検索結果情報のインデックス番号(0-origin)
 *
 * @retval    >=0    正常
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_delete_word(WFC_UINT8 *wfc_class, WFC_UINT16 index) {
    WFC_CLASS       *wfc = NULL;     /* WFC_CLASS領域      */
    WFC_SEARCH_INFO *search_info;    /* 単語検索情報構造体 */
    WFC_CAND        *pcand;          /* 予測候補構造体     */
    NJ_RESULT       *target = NULL;  /* 削除対象処理結果   */
    WFC_INT16       ret = 0;         /* Engine API 戻り値  */
    WFC_INT16       word_cnt;        /* 取得候補数         */
    WFC_UINT16      rlt_index;       /* 処理結果のindex    */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    search_info = &(wfc->search_info);
    pcand = &(wfc->cand_info);

    /* 取得候補数の設定 */
    switch (wfc->mode) {
    case WFC_MODE_SEARCH:
        word_cnt = search_info->search_cnt;
        break;
    case WFC_MODE_PREDICTION:
    case WFC_MODE_CONVERSION:
    case WFC_MODE_EXT_CONVERSION:
        word_cnt = pcand->candidate_cnt;
        break;
    default:
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    if (index >= word_cnt) {
        /* 取得候補以上のインデックスが指定された場合 */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    wfc->iwnn.option_data.ext_mode |= NJ_OPT_CLEARED_EXTAREA_WORD;

    /* 対象の単語を設定 */
    switch (wfc->mode) {
    case WFC_MODE_SEARCH:
        target = &search_info->search_word[index];
        break;
    case WFC_MODE_PREDICTION:
        rlt_index = WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            target = &(pcand->candidate[index]);
        } else {
            if (WFC_IS_LEARN_INDEX(pcand->cand_order_index[index])) {
                target = &(pcand->learn_candidate[rlt_index]);
            } else {
                target = &(pcand->candidate[rlt_index]);
            }
        }
        break;
    case WFC_MODE_CONVERSION:
        if (index == 0) {
            target = &pcand->segment[index];
        } else {
            target = &pcand->candidate[index];
        }
        break;
    case WFC_MODE_EXT_CONVERSION:
        if (index == 0) {
            target = &pcand->segment[pcand->seg_pos];
        } else {
            target = &pcand->candidate[index];
        }
        break;
    default: /*NCH*/
        /* 上位でエラーが返るため、ここは通らない */
        break; /*NCH*/
    }

    /* Engine API 単語削除API 実行*/
    /* 単語削除の成否を取り出す*/
    ret = njx_delete_word(&wfc->iwnn, target);
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_DEL_WORD);
    }

    wfc_com_set_init_separate_info(wfc->parse_foption);

    return ret;
}

/**
 * @brief 候補 削除API
 *
 * <b>処理内容</b>
 *  - 検索結果から候補削除を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        index         検索結果情報のインデックス番号(0-origin)
 *
 * @retval    >=0    正常
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_delete_candidate(WFC_UINT8 *wfc_class, WFC_UINT16 index) {
    WFC_CLASS       *wfc = NULL;     /* WFC_CLASS領域      */
    WFC_CAND        *pcand;          /* 予測候補構造体     */
    NJ_RESULT       *target = NULL;  /* 削除対象処理結果   */
    WFC_INT16       ret = 0;         /* Engine API 戻り値  */
    WFC_INT16       word_cnt;        /* 取得候補数         */
    WFC_UINT16      rlt_index;       /* 処理結果のindex    */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    pcand = &(wfc->cand_info);

    /* 取得候補数の設定 */
    switch (wfc->mode) {
    case WFC_MODE_PREDICTION:
    case WFC_MODE_CONVERSION:
    case WFC_MODE_EXT_CONVERSION:
        word_cnt = pcand->candidate_cnt;
        break;
    case WFC_MODE_SEARCH:
    default:
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    if (index >= word_cnt) {
        /* 取得候補以上のインデックスが指定された場合 */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    wfc->iwnn.option_data.ext_mode |= NJ_OPT_CLEARED_EXTAREA_WORD;

    /* 対象の単語を設定 */
    switch (wfc->mode) {
    case WFC_MODE_PREDICTION:
        rlt_index = WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            target = &(pcand->candidate[index]);
        } else {
            if (WFC_IS_LEARN_INDEX(pcand->cand_order_index[index])) {
                target = &(pcand->learn_candidate[rlt_index]);
            } else {
                target = &(pcand->candidate[rlt_index]);
            }
        }
        break;
    case WFC_MODE_CONVERSION:
        if (index == 0) {
            target = &pcand->segment[index];
        } else {
            target = &pcand->candidate[index];
        }
        break;
    case WFC_MODE_EXT_CONVERSION:
        if (index == 0) {
            target = &pcand->segment[pcand->seg_pos];
        } else {
            target = &pcand->candidate[index];
        }
        break;
    case WFC_MODE_SEARCH: /*NCH*/
    default: /*NCH*/
        /* 上位でエラーが返るため、ここは通らない */
        break; /*NCH*/
    }

    /* Engine API 単語削除API 実行*/
    /* 単語削除の成否を取り出す*/
    ret = njx_delete_candidate(&wfc->iwnn, target);
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_DEL_CAND);
    }

    wfc_com_set_init_separate_info(wfc->parse_foption);

    return ret;
}

/**
 * @brief 単語情報登録API
 *
 * <b>処理内容</b>
 *  - 引数チェック
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *word_info    単語登録情報構造体
 * @param[in]        type          登録先辞書種別
 *                                   WFC_WORD_ADD_USER ：ユーザ辞書
 *                                   WFC_WORD_ADD_LEARN：学習辞書
 *                                   WFC_WORD_ADD_GIJI ：擬似辞書
 * @param[in]        connect       関係学習フラグ
 *                                   WFC_CONNECT_OFF   ：関係学習しない
 *                                   WFC_CONNECT_ON    ：関係学習する
 *
 * @retval    >=0    正常終了
 * @retval    <0     エラー
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_add_word_info(WFC_UINT8 *wfc_class, WFC_WORD_INFO *word_info, WFC_UINT8 type, WFC_UINT8 connect) {
    WFC_CLASS    *wfc;       /* WFC_CLASS領域     */
    NJ_WORD_INFO info;       /* 単語登録情報領域  */
    WFC_INT16    ret = 0;    /* Engine API 戻り値 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (word_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WORD_INFO);
    }
    if (type > WFC_WORD_ADD_GIJI) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_TYPE);
    }
    if (connect > WFC_CONNECT_ON) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_CONNECT_FLG);
    }

    /* 初期化 */
    wfc_sys_memset(&info, 0x00, sizeof(info));

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* NJ_WORD_INFO型に変換 */
    ret = wfc_com_word_info_internal(wfc, &info, word_info);
    if (ret < 0) {
        return ret;
    }

    /* Engine API 単語登録API 実行 */
    /* 単語登録APIの処理結果を取り出す */
    ret = (WFC_INT16)njx_add_word(&wfc->iwnn, &info, type, connect);
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_ADD_WORD);
    }

    return 0;
}


/**
 * @brief 音節分割関数
 *
 * <b>処理内容</b>
 *  - 入力文字列を音節ごとに分割する。
 *
 * @param[in]    *wfc     WFC_CLASSのポインタ
 * @param[in]    mode     分割モード
 *                          WFC_PARSE_MODE_FULL         : 全分割パターン解析
 *                          WFC_PARSE_MODE_ONLY_OPTIMUM : 最適分割パターンのみ解析
 *
 * @retval    >=0    分割パターン数
 * @retval    <0     異常
 *
 */
WFC_EXTERN WFC_INT16 wfc_parse_input(WFC_UINT8 *wfc_class, WFC_UINT8 mode) {
    WFC_CLASS *wfc;                                          /* WFC_CLASS領域 */
    WFC_DIC_SET_INFO *dicsetinfo;                            /* 辞書セット情報領域 */
    WFC_PARSE_FILTER_OPTION *foption;                        /* 分割フィルタオプション */
    WFC_PARSE_INFO *pinfo;                                   /* 分割情報 */
    WFC_CHAR *p_yomi;                                        /* 解析読み位置 */
    WFC_CHAR *tone_char;                                     /* tone文字 */
    WFC_VOID *tmp_phase1_filter;                             /* フィルタ一時保存 */
    WFC_VOID *tmp_phase1_option;                             /* フィルタオプション一時保存 */
    WFC_VOID *tmp_phase3_filter;                             /* フィルタ一時保存 */
    WFC_VOID *tmp_phase3_option;                             /* フィルタオプション一時保存 */
    NJ_CURSOR cursor;                                        /* 検索カーソル */
    NJ_RESULT result;                                        /* 全候補結果 */
    WFC_CHAR input[WFC_MAX_LEN + WFC_TERM_LEN];              /* 入力文字列 */
    WFC_CHAR cand_buf[WFC_MAX_RESULT_LEN + WFC_TERM_LEN];    /* 音節文字列格納用 */
    WFC_CHAR *cand_tmp;                                      /* 音節文字列ポインタ */
    WFC_CHAR stroke_buf[WFC_MAX_LEN + WFC_TERM_LEN];         /* 読み文字列格納用 */
    WFC_CHAR  is_initial;                                    /* フル・イニシャル確認用 */
    WFC_CHAR  fuzzy_type;                                    /* ファジー確認用 */
    WFC_INT16 i;                                             /* ループカウンタ */
    WFC_INT16 ret;                                           /* 戻り値格納用 */
    WFC_UINT8 seg;                                           /* 文節位置 */
    WFC_UINT8 max_seg = WFC_MAX_PARSE_LEN;                   /* 最大分割数 */
    WFC_UINT8 first_flg = 1;                                 /* 初回分割フラグ */
    WFC_UINT8 input_len = 0;                                 /* 入力文字列長 */
    WFC_UINT8 multi_divide_pos = 0;                          /* 複数パターン区切り */
    WFC_UINT8 separate_flg = 0;                              /* 区切り、声調フラグ */
    WFC_UINT8 previous_separate_flg = 0;                     /* 前回解析 区切り、声調フラグ */
    WFC_INT8  divide_pos;                                    /* 区切り位置指定 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if ((mode != WFC_PARSE_MODE_FULL) && (mode != WFC_PARSE_MODE_ONLY_OPTIMUM)) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;

    /* フィルタオプション領域取得 */
    foption = wfc->parse_foption;
    if (foption == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_NULL_PARSE_AREA);
    }

    /* 使用辞書セット情報の設定 */
    dicsetinfo = wfc->active_dic_set_info;
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 分割辞書ロード状況確認 */
    if (dicsetinfo->parse_dic_flg == 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_PARSE_DIC);
    }

    /* 入力文字列長確認 */
    if (wfc->input_stroke_len > WFC_MAX_LEN) {
        return WFC_SET_ERR_CODE(WFC_ERR_INPUT_TOO_LONG);
    }

    /* 初期値設定 */
    divide_pos = (WFC_INT8)(wfc->input_stroke_len);
    foption->parse_pattern_cnt = 0;
    foption->actual_input_len = divide_pos;

    /* フィルタの退避 */
    tmp_phase1_filter = wfc->iwnn.option_data.phase1_filter;
    tmp_phase1_option = wfc->iwnn.option_data.phase1_option;
    tmp_phase3_filter = wfc->iwnn.option_data.phase3_filter;
    tmp_phase3_option = wfc->iwnn.option_data.phase3_option;
    /* フィルタの設定 */
    wfc->iwnn.option_data.phase1_filter = NULL;
    wfc->iwnn.option_data.phase1_option = NULL;
    wfc->iwnn.option_data.phase3_filter = (NJ_VOID*)wfc_i_complete_filter;
    wfc->iwnn.option_data.phase3_option = (NJ_VOID*)&cursor;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 検索カーソルの設定 */
    cursor.cond.operation = NJ_CUR_OP_FORE;
    cursor.cond.mode = NJ_CUR_MODE_FREQ;
    cursor.cond.ds = &(dicsetinfo->parse_dicset);
    cursor.cond.kanji = NULL;
    if (dicsetinfo->charset.charset_count != 0) {
        cursor.cond.charset = &(dicsetinfo->charset);
    } else {
        cursor.cond.charset = NULL;
    }

    /* 分割パターンのループ */
    while (divide_pos > 0) {
        /* 先頭から順に、最長の音節を探す */
        p_yomi = wfc->input_stroke;

        /* 分割パターン情報 初期化 */
        pinfo = &(foption->parse_info[foption->parse_pattern_cnt]);
        pinfo->incomplete_flg = 1;
        pinfo->phrase_cnt = 0;
        seg = 0;
        input_len = divide_pos;

        /* 音節のループ */
        while ((*p_yomi != WFC_CHAR_NUL) && (input_len > 0)) {
            wfc_sys_nj_strncpy(input, p_yomi, input_len);
            input[input_len] = WFC_CHAR_NUL;
            cursor.cond.yomi = input;

            separate_flg = 0;

            /* 単語検索 */
            ret = njx_search_word(&(wfc->iwnn), &cursor);
            if (ret < 0) {
                wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
                wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
                wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
                wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
                return ret; /*NCH*/
            } else if (ret == 0) {
                if ((input_len == 1) && (seg != 0) && (previous_separate_flg == 0)) {
                    /* 音節が1文字の場合、tone文字チェック */
                    tone_char = (WFC_CHAR*)(dicsetinfo->dic_set_option.tone_char[0]);
                    for (i = 0; i < WFC_TONE_CHAR_LIST_SIZE; i++) {
                        if (*input == tone_char[i]) {
                            pinfo->syllable_info[seg - 1].tone_char = dicsetinfo->internal_tone_char[i];
                            break;
                        }
                    }
                    if (i == WFC_TONE_CHAR_LIST_SIZE) {
                        /* tone文字ではない場合 */
                        break;
                    }

                    separate_flg = 1;
                } else {
                    /* 候補が見つからなかった場合、分割位置を縮める */
                    if (seg == 0) {
                        /* 先頭音節の場合、分割位置を更新 */
                        divide_pos--;
                    }
                    input_len--;
                    continue;
                }
            }

            /* 最大分割数を超えたら以降の情報は取得しない */
            /* tone文字取得のため、ここで最大分割数のチェックを行う */
            if ((seg >= max_seg) && (divide_pos != multi_divide_pos)) {
                if (separate_flg == 1) {
                    /* tone文字が見つかっている場合、情報を更新 */
                    if (first_flg == 1) {
                        foption->actual_input_len--;
                    }
                    p_yomi++;
                }
                break;
            }

            /* 音節情報 初期化 */
            pinfo->syllable_info[seg].syllable_list_cnt = 0;
            pinfo->syllable_info[seg].initial_char = WFC_CHAR_NUL;
            pinfo->syllable_info[seg].tone_char = WFC_CHAR_NUL;

            /* 候補取得のループ */
            while (pinfo->syllable_info[seg].syllable_list_cnt < WFC_MAX_SYLLABLE_LIST) {
                ret = njx_get_word(&(wfc->iwnn), &cursor, &result);
                if (ret < 0) {
                    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
                    wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
                    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
                    wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
                    return ret; /*NCH*/
                } else if (ret == 0) {
                    break;
                }

                ret = njx_get_stroke(&(wfc->iwnn), &result, stroke_buf, sizeof(stroke_buf));
                if (ret <= 0) {
                    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
                    wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
                    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
                    wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
                    return ret; /*NCH*/
                }
                ret = njx_get_candidate(&(wfc->iwnn), &result, cand_buf, sizeof(cand_buf));
                if (ret <= 0) {
                    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
                    wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
                    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
                    wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
                    return ret; /*NCH*/
                }

                if (cand_buf[0] == WFC_CHAR_APP) {
                    /* 区切り文字(')の場合 */
                    if ((seg != 0) && (previous_separate_flg == 0)) {
                        separate_flg = 1;
                    }
                    break;
                } else {
                    /* 表記文字列の先頭文字を取り外す */
                    is_initial = cand_buf[WFC_INITIAL_TYPE_POS];
                    fuzzy_type = cand_buf[WFC_FUZZY_TYPE_POS];
                    cand_tmp = &cand_buf[WFC_CAND_POS];

                    /* 先頭音節のみ、複数パターンを持つピンインのチェック */
                    for (i = 0; cand_tmp[i] != WFC_CHAR_NUL; i++) {
                        /* ピンインの組み合わせでピンインになる結果の検索 */
                        if (cand_tmp[i] == WFC_CHAR_COMMA) {
                            cand_tmp[i] = WFC_CHAR_NUL;

                            if ((mode == WFC_PARSE_MODE_FULL) && (seg == 0)) {
                                /* 2パターン目の分割位置を取得 */
                                i++;
                                multi_divide_pos = (WFC_UINT8)wfc_sys_nj_strlen(&cand_tmp[i]);
                            }
                            break;
                        }
                    }
                    ret = wfc_i_check_fuzzy(wfc, stroke_buf, cand_tmp, is_initial, fuzzy_type);
                    if (ret == 1) {
                        /* 重複チェック */
                        for (i = 0; i < pinfo->syllable_info[seg].syllable_list_cnt; i++) {
                            if (wfc_sys_nj_strcmp(pinfo->syllable_info[seg].syllable_list[i], cand_tmp) == 0) {
                                break;
                            }
                        }
                        if (i == pinfo->syllable_info[seg].syllable_list_cnt) {
                            /* フィルタオプションにピンインを保存 */
                            wfc_sys_nj_strcpy(pinfo->syllable_info[seg].syllable_list[pinfo->syllable_info[seg].syllable_list_cnt], cand_tmp);
                            pinfo->syllable_info[seg].syllable_list_cnt++;
                        }
                    }
                }
            }

            /* 結果が見つからなかった場合、分割位置を縮める */
            if ((pinfo->syllable_info[seg].syllable_list_cnt == 0) && (separate_flg == 0)) {
                if (input_len <= 1) {
                    /* これ以上縮められない場合、ループを抜ける */
                    break;
                }

                if (seg == 0) {
                    /* 先頭音節の場合、分割位置を更新 */
                    divide_pos--;
                }
                input_len--;
                continue;
            }

            /* 区切り、声調フラグを保存 */
            previous_separate_flg = separate_flg;

            /* 読み文字列の位置を進める */
            if (separate_flg == 1) {
                /* 区切り文字、tone文字の場合、結果は格納せず次の音節へ */
                if (first_flg == 1) {
                    foption->actual_input_len--;
                }
                p_yomi++;
                input_len = (WFC_UINT8)wfc_sys_nj_strlen(p_yomi);
                continue;
            } else {
                p_yomi += wfc_sys_nj_strlen(stroke_buf);
                input_len = (WFC_UINT8)wfc_sys_nj_strlen(p_yomi);
            }

            /* 先頭文字を保存 */
            pinfo->syllable_info[seg].initial_char = input[0];

            /* 入力文字列での区切り位置を保存 */
            if (seg == 0) {
                pinfo->phrase_pos[seg] = (WFC_UINT8)wfc_sys_nj_strlen(stroke_buf);
            } else {
                pinfo->phrase_pos[seg] = pinfo->phrase_pos[seg - 1] + (WFC_UINT8)wfc_sys_nj_strlen(stroke_buf);
            }
            seg++;
        }

        /* 1音節以上取得できた場合、結果を保存 */
        if (seg > 0) {
            pinfo->phrase_cnt = seg;
            foption->parse_pattern_cnt++;

            /* 最後まで解析できた場合、不完全フラグをおとす */
            if (*p_yomi == WFC_CHAR_NUL) {
                pinfo->incomplete_flg = 0;

                /* 最適パターンのみ解析の場合、処理を抜ける */
                if (mode == WFC_PARSE_MODE_ONLY_OPTIMUM) {
                    break;
                }

                /* 最大音節数を更新 */
                if (seg < max_seg) {
                    max_seg = seg;
                }
            }

            if (foption->parse_pattern_cnt >= WFC_MAX_SYLLABLE_LEN) {
                break; /*NCH*/
            }
        }

        /* 次の音節区切り位置指定 */
        if (first_flg) {
            first_flg = 0;
            divide_pos = pinfo->phrase_pos[0] - 1;
        } else {
            divide_pos--;
        }
    }

    /* 先頭音節文字数昇順にソート */
    wfc_i_sort_divide_pos(foption, 0, (WFC_INT16)(foption->parse_pattern_cnt - 1));

    /* フィルタの再設定 */
    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
    wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
    wfc->iwnn.option_data.phase3_option = tmp_phase3_option;

    return foption->parse_pattern_cnt;
}

/**
 * @brief 音節分割関数(ピンイン用)
 *
 * <b>処理内容</b>
 *  - 入力文字列を音節ごとに分割する。
 *
 * @param[in]    *wfc     WFC_CLASSのポインタ
 * @param[in]    mode     分割モード
 *                          WFC_PARSE_MODE_FULL         : 全分割パターン解析
 *                          WFC_PARSE_MODE_ONLY_OPTIMUM : 最適分割パターンのみ解析
 *
 * @retval    >=0    分割パターン数
 * @retval    <0     異常
 *
 */
WFC_EXTERN WFC_INT16 wfc_parse_pinyin(WFC_UINT8 *wfc_class, WFC_UINT8 mode) {
    WFC_CLASS *wfc;                                          /* WFC_CLASS領域 */
    WFC_DIC_SET_INFO *dicsetinfo;                            /* 辞書セット情報領域 */
    WFC_PARSE_FILTER_OPTION *foption;                        /* 分割フィルタオプション */
    WFC_PARSE_INFO *pinfo;                                   /* 分割情報 */
    WFC_CHAR *p_yomi;                                        /* 解析読み位置 */
    WFC_CHAR *tone_char;                                     /* tone文字 */
    WFC_VOID *tmp_phase1_filter;                             /* フィルタ一時保存 */
    WFC_VOID *tmp_phase1_option;                             /* フィルタオプション一時保存 */
    WFC_VOID *tmp_phase3_filter;                             /* フィルタ一時保存 */
    WFC_VOID *tmp_phase3_option;                             /* フィルタオプション一時保存 */
    NJ_CURSOR cursor;                                        /* 検索カーソル */
    NJ_RESULT result;                                        /* 全候補結果 */
    WFC_CHAR input[WFC_MAX_LEN + WFC_TERM_LEN];              /* 入力文字列 */
    WFC_CHAR cand_buf[WFC_MAX_RESULT_LEN + WFC_TERM_LEN];    /* 音節文字列格納用 */
    WFC_CHAR *cand_tmp;                                      /* 音節文字列ポインタ */
    WFC_CHAR stroke_buf[WFC_MAX_LEN + WFC_TERM_LEN];         /* 読み文字列格納用 */
    WFC_PARSE_RESULT parse_result[WFC_MAX_PARSE_RESULT];     /* ピンイン構文解析結果 */
    WFC_CHAR  is_initial;                                    /* フル・イニシャル確認用 */
    WFC_CHAR  fuzzy_type;                                    /* ファジー確認用 */
    WFC_INT16 i;                                             /* ループカウンタ */
    WFC_INT16 ret;                                           /* 戻り値格納用 */
    WFC_UINT8 seg;                                           /* 文節位置 */
    WFC_UINT8 max_seg = WFC_MAX_PARSE_LEN;                   /* 最大分割数 */
    WFC_UINT8 max_eng_seg = WFC_MAX_PARSE_LEN;               /* 最大分割数(英単語含む) */
    WFC_UINT8 input_len = 0;                                 /* 入力文字列長 */
    WFC_UINT8 multi_divide_pos = 0;                          /* 複数パターン区切り */
    WFC_UINT8 separate_flg = 0;                              /* 区切り、声調フラグ */
    WFC_UINT8 previous_separate_flg = 0;                     /* 前回解析 区切り、声調フラグ */
    WFC_UINT8 pattern;                                       /* 分割パターンインデックス */
    WFC_UINT8 pattern_num;                                   /* 分割パターン数 */
    WFC_UINT8 actual_input_len;                              /* 区切り、声調を除いた有効入力文字数 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if ((mode != WFC_PARSE_MODE_FULL) && (mode != WFC_PARSE_MODE_ONLY_OPTIMUM)) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_MODE);
    }

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;

    /* フィルタオプション領域取得 */
    foption = wfc->parse_foption;
    if (foption == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_NULL_PARSE_AREA);
    }

    /* 使用辞書セット情報の設定 */
    dicsetinfo = wfc->active_dic_set_info;
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 分割辞書ロード状況確認 */
    if (dicsetinfo->parse_dic_flg == 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_PARSE_DIC);
    }

    /* 入力文字列長確認 */
    if (wfc->input_stroke_len > WFC_MAX_LEN) {
        return WFC_SET_ERR_CODE(WFC_ERR_INPUT_TOO_LONG);
    } else if (wfc->input_stroke_len == 0) {
        return 0;
    }

    /* 初期値設定 */
    foption->parse_pattern_cnt = 0;
    foption->actual_input_len = 0;

    /* フィルタの退避 */
    tmp_phase1_filter = wfc->iwnn.option_data.phase1_filter;
    tmp_phase1_option = wfc->iwnn.option_data.phase1_option;
    tmp_phase3_filter = wfc->iwnn.option_data.phase3_filter;
    tmp_phase3_option = wfc->iwnn.option_data.phase3_option;
    /* フィルタの解除 */
    wfc->iwnn.option_data.phase1_filter = NULL;
    wfc->iwnn.option_data.phase1_option = NULL;
    wfc->iwnn.option_data.phase3_filter = NULL;
    wfc->iwnn.option_data.phase3_option = NULL;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 検索カーソルの設定 */
    cursor.cond.operation = NJ_CUR_OP_FORE;
    cursor.cond.mode = NJ_CUR_MODE_FREQ;
    cursor.cond.ds = &(dicsetinfo->parse_dicset);
    cursor.cond.kanji = NULL;
    if (dicsetinfo->charset.charset_count != 0) {
        cursor.cond.charset = &(dicsetinfo->charset);
    } else {
        cursor.cond.charset = NULL;
    }

    /* 入力文字列 構文解析 */
    ret = wfc_i_parse_pinyin(wfc, &cursor, parse_result, WFC_MAX_PARSE_RESULT);
    if (ret <= 0) {
        wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
        wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
        wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
        wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
        return ret; /*NCH*/
    }
    pattern_num = (WFC_UINT8)ret;

    /* フィルタの設定 */
    wfc->iwnn.option_data.phase3_filter = (NJ_VOID*)wfc_i_complete_filter;
    wfc->iwnn.option_data.phase3_option = (NJ_VOID*)&cursor;

    for (pattern = 0; pattern < pattern_num; pattern++) {
        /* 分割パターン情報 初期化 */
        pinfo = &(foption->parse_info[foption->parse_pattern_cnt]);
        pinfo->incomplete_flg = 0;
        pinfo->phrase_cnt = 0;
        seg = 0;
        actual_input_len = 0;

        p_yomi = parse_result[pattern].str;
        while (*p_yomi != WFC_CHAR_NUL) {
            separate_flg = 0;
            input_len = 0;
            /* 1音節ずつ取り出す */
            while (*p_yomi != WFC_CHAR_NUL) {
                if (WFC_CHAR_IS_UPPER(p_yomi) == 1) {
                    if (input_len != 0) {
                        break;
                    }
                    input[input_len] = WFC_CHAR_TO_LOWER(*p_yomi);
                } else if (WFC_CHAR_IS_LOWER(p_yomi) == 1) {
                    input[input_len] = *p_yomi;
                } else {
                    /* アルファベット以外の文字 */
                    if (input_len == 0) {
                        input[input_len] = *p_yomi;
                        input_len++;
                        p_yomi++;
                    }
                    break;
                }

                input_len++;
                p_yomi++;
            }
            input[input_len] = WFC_CHAR_NUL;

            if (input_len == 1) {
                /* 1文字の場合、区切り文字、tone文字チェック */
                if (input[0] == WFC_CHAR_APP) {
                    separate_flg = 1;
                } else {
                    tone_char = (WFC_CHAR*)(dicsetinfo->dic_set_option.tone_char[0]);
                    for (i = 0; i < WFC_TONE_CHAR_LIST_SIZE; i++) {
                        if (*input == tone_char[i]) {
                            if ((seg != 0) && (previous_separate_flg == 0)) {
                                pinfo->syllable_info[seg - 1].tone_char = dicsetinfo->internal_tone_char[i];
                            }
                            separate_flg = 1;
                            break;
                        }
                    }
                }

                if ((separate_flg == 1) &&
                    ((seg == 0) || (previous_separate_flg == 1))) {
                    /* 区切り、toneの不正入力 */
                    pinfo->incomplete_flg = 1;
                    break;
                }
            }

            if (separate_flg == 0) {
                if (seg >= WFC_MAX_PARSE_LEN) {
                    /* 最大分割数を超えたら以降の情報は取得しない */
                    /* tone文字取得のため、ここで最大分割数のチェックを行う */
                    pinfo->incomplete_flg = 1;
                    break;
                }

                /* 音節情報 初期化 */
                pinfo->syllable_info[seg].syllable_list_cnt = 0;
                pinfo->syllable_info[seg].initial_char = WFC_CHAR_NUL;
                pinfo->syllable_info[seg].tone_char = WFC_CHAR_NUL;

                /* 単語検索 */
                cursor.cond.yomi = input;
                ret = njx_search_word(&(wfc->iwnn), &cursor);
                if (ret < 0) {
                    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
                    wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
                    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
                    wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
                    return ret; /*NCH*/
                } else if (ret == 0) {
                    if (WFC_CHAR_IS_LOWER(input) == 1) {
                        /* 英字候補としてフィルタオプションに保存 */
                        wfc_sys_nj_strcpy(pinfo->syllable_info[seg].syllable_list[pinfo->syllable_info[seg].syllable_list_cnt], input);
                        pinfo->syllable_info[seg].syllable_list_cnt++;
                        pinfo->syllable_info[seg].initial_char = WFC_NO_INITIAL_CHAR;
                    } else {
                        /* アルファベット、区切り文字、tone文字以外の文字 */
                        pinfo->incomplete_flg = 1;
                        break;
                    }
                } else {
                    /* 候補取得のループ */
                    while (pinfo->syllable_info[seg].syllable_list_cnt < WFC_MAX_SYLLABLE_LIST) {
                        ret = njx_get_word(&(wfc->iwnn), &cursor, &result);
                        if (ret < 0) {
                            wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
                            wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
                            wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
                            wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
                            return ret; /*NCH*/
                        } else if (ret == 0) {
                            break;
                        }

                        ret = njx_get_stroke(&(wfc->iwnn), &result, stroke_buf, sizeof(stroke_buf));
                        if (ret <= 0) {
                            wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
                            wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
                            wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
                            wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
                            return ret; /*NCH*/
                        }
                        ret = njx_get_candidate(&(wfc->iwnn), &result, cand_buf, sizeof(cand_buf));
                        if (ret <= 0) {
                            wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
                            wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
                            wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
                            wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
                            return ret; /*NCH*/
                        }

                        /* 表記文字列の先頭文字を取り外す */
                        is_initial = cand_buf[WFC_INITIAL_TYPE_POS];
                        fuzzy_type = cand_buf[WFC_FUZZY_TYPE_POS];
                        cand_tmp = &cand_buf[WFC_CAND_POS];

                        /* 先頭音節のみ、複数パターンを持つピンインのチェック */
                        for (i = 0; cand_tmp[i] != WFC_CHAR_NUL; i++) {
                            /* ピンインの組み合わせでピンインになる結果の検索 */
                            if (cand_tmp[i] == WFC_CHAR_COMMA) {
                                cand_tmp[i] = WFC_CHAR_NUL;

                                if ((mode == WFC_PARSE_MODE_FULL) && (seg == 0)) {
                                    /* 2パターン目の分割位置を取得 */
                                    i++;
                                    multi_divide_pos = (WFC_UINT8)wfc_sys_nj_strlen(&cand_tmp[i]);
                                }
                                break;
                            }
                        }
                        ret = wfc_i_check_fuzzy(wfc, stroke_buf, cand_tmp, is_initial, fuzzy_type);
                        if (ret == 1) {
                            /* 重複チェック */
                            for (i = 0; i < pinfo->syllable_info[seg].syllable_list_cnt; i++) {
                                if (wfc_sys_nj_strcmp(pinfo->syllable_info[seg].syllable_list[i], cand_tmp) == 0) {
                                    break;
                                }
                            }
                            if (i == pinfo->syllable_info[seg].syllable_list_cnt) {
                                /* フィルタオプションにピンインを保存 */
                                wfc_sys_nj_strcpy(pinfo->syllable_info[seg].syllable_list[pinfo->syllable_info[seg].syllable_list_cnt], cand_tmp);
                                pinfo->syllable_info[seg].syllable_list_cnt++;
                            }
                        }
                    }
                }
            }

            /* 結果が見つからなかった場合、この分割パターンの解析は終わり */
            if ((pinfo->syllable_info[seg].syllable_list_cnt == 0) && (separate_flg == 0)) {
                pinfo->incomplete_flg = 1;
                break;
            }

            /* 区切り、声調フラグを保存 */
            previous_separate_flg = separate_flg;

            if (separate_flg == 1) {
                /* 区切り文字、tone文字の場合、結果は格納せず次の音節へ */
                continue;
            }

            /* 先頭文字を保存 */
            if (pinfo->syllable_info[seg].initial_char != WFC_NO_INITIAL_CHAR) {
                pinfo->syllable_info[seg].initial_char = input[0];
            }

            /* 入力文字列での区切り位置を保存 */
            if (seg == 0) {
                pinfo->phrase_pos[seg] = (NJ_UINT8)wfc_sys_nj_strlen(input);
            } else {
                pinfo->phrase_pos[seg] = pinfo->phrase_pos[seg - 1] + (NJ_UINT8)wfc_sys_nj_strlen(input);
            }
            actual_input_len += wfc_sys_nj_strlen(input);

            seg++;
        }

        /* 1音節以上取得できた場合、結果を保存 */
        if (seg > 0) {
            pinfo->phrase_cnt = seg;
            foption->parse_pattern_cnt++;

            if (pinfo->incomplete_flg == 0) {
                /* 最後まで解析できた場合、最大音節数を更新 */
                for (i = 0; i < pinfo->phrase_cnt; i++) {
                    /* 分割phrase内に英単語があるかチェック */
                    if (pinfo->syllable_info[i].initial_char == WFC_NO_INITIAL_CHAR) {
                        break;
                    }
                }
                if (i == pinfo->phrase_cnt) {
                    /* 英単語なしの場合、max_segを更新 */
                    if (seg < max_seg) {
                        max_seg = seg;
                    }
                } else {
                    /* 英単語ありの場合、max_eng_segを更新 */
                    if (seg < max_eng_seg) {
                        max_eng_seg = seg;
                    }
                }
            }

            if (actual_input_len > foption->actual_input_len) {
                /* 有効入力文字数は長い方に合わせる */
                foption->actual_input_len = actual_input_len;
            }

            /* 最適パターンのみ解析の場合、処理を抜ける */
            if (mode == WFC_PARSE_MODE_ONLY_OPTIMUM) {
                break;
            }

            if (foption->parse_pattern_cnt >= WFC_MAX_SYLLABLE_LEN) {
                break; /*NCH*/
            }
        }
    }

    for (pattern = 0; pattern < foption->parse_pattern_cnt; pattern++) {
        for (i = 0; i < foption->parse_info[pattern].phrase_cnt; i++) {
            /* 分割phrase内に英単語があるかチェック */
            if (foption->parse_info[pattern].syllable_info[i].initial_char == WFC_NO_INITIAL_CHAR) {
                break;
            }
        }
        if (i == foption->parse_info[pattern].phrase_cnt) {
            seg = max_seg;
        } else {
            seg = max_eng_seg;
        }

        /* 最大音節数を超える部分は使用しない */
        if (foption->parse_info[pattern].phrase_pos[0] == multi_divide_pos) {
            if (foption->parse_info[pattern].phrase_cnt > (seg + 1)) {
                foption->parse_info[pattern].phrase_cnt = (seg + 1); /*NCH*/
                foption->parse_info[pattern].incomplete_flg = 1; /*NCH*/
            }
        } else {
            if (foption->parse_info[pattern].phrase_cnt > seg) {
                foption->parse_info[pattern].phrase_cnt = seg;
                foption->parse_info[pattern].incomplete_flg = 1;
            }
        }
    }

    /* 先頭音節文字数昇順にソート */
    wfc_i_sort_divide_pos(foption, 0, (WFC_INT16)(foption->parse_pattern_cnt - 1));

    /* フィルタの再設定 */
    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
    wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
    wfc->iwnn.option_data.phase3_option = tmp_phase3_option;

    return foption->parse_pattern_cnt;
}

/**
 * @brief 音節分割関数(ハングル用)
 *
 * <b>処理内容</b>
 *  - 入力文字列を音節ごとに分割する。
 *
 * @param[in]    *wfc     WFC_CLASSのポインタ
 *
 * @retval    >=0    分割パターン数
 * @retval    <0     異常
 *
 */
WFC_EXTERN WFC_INT16 wfc_parse_hangul(WFC_UINT8 *wfc_class) {
    WFC_CLASS *wfc;                                          /* WFC_CLASS領域 */
    WFC_DIC_SET_INFO *dicsetinfo;                            /* 辞書セット情報領域 */
    WFC_PARSE_FILTER_OPTION *foption;                        /* 分割フィルタオプション */
    WFC_PARSE_INFO *pinfo;                                   /* 分割情報 */
    WFC_CHAR *p_yomi;                                        /* 解析読み位置 */
    WFC_VOID *tmp_phase1_filter;                             /* フィルタ一時保存 */
    WFC_VOID *tmp_phase1_option;                             /* フィルタオプション一時保存 */
    WFC_VOID *tmp_phase3_filter;                             /* フィルタ一時保存 */
    WFC_VOID *tmp_phase3_option;                             /* フィルタオプション一時保存 */
    NJ_CURSOR cursor;                                        /* 検索カーソル */
    WFC_CHAR input[WFC_MAX_LEN + WFC_TERM_LEN];              /* 入力文字列 */
    WFC_PARSE_RESULT parse_result[WFC_MAX_PARSE_RESULT];     /* ハングル構文解析結果 */
    WFC_INT16 ret;                                           /* 戻り値格納用 */
    WFC_UINT8 seg;                                           /* 文節位置 */
    WFC_UINT8 input_len = 0;                                 /* 入力文字列長 */
    WFC_UINT8 pattern;                                       /* 分割パターンインデックス */
    WFC_UINT8 pattern_num;                                   /* 分割パターン数 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;

    /* フィルタオプション領域取得 */
    foption = wfc->parse_foption;
    if (foption == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_NULL_PARSE_AREA);
    }

    /* 使用辞書セット情報の設定 */
    dicsetinfo = wfc->active_dic_set_info;
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 分割辞書ロード状況確認 */
    if (dicsetinfo->parse_dic_flg == 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_PARSE_DIC);
    }

    /* 入力文字列長確認 */
    if (wfc->input_stroke_len > WFC_MAX_LEN) {
        return WFC_SET_ERR_CODE(WFC_ERR_INPUT_TOO_LONG);
    } else if (wfc->input_stroke_len == 0) {
        return 0;
    }

    /* 初期値設定 */
    foption->parse_pattern_cnt = 0;

    /* フィルタの退避 */
    tmp_phase1_filter = wfc->iwnn.option_data.phase1_filter;
    tmp_phase1_option = wfc->iwnn.option_data.phase1_option;
    tmp_phase3_filter = wfc->iwnn.option_data.phase3_filter;
    tmp_phase3_option = wfc->iwnn.option_data.phase3_option;
    /* フィルタの解除 */
    wfc->iwnn.option_data.phase1_filter = NULL;
    wfc->iwnn.option_data.phase1_option = NULL;
    wfc->iwnn.option_data.phase3_filter = NULL;
    wfc->iwnn.option_data.phase3_option = NULL;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 検索カーソルの設定 */
    cursor.cond.operation = NJ_CUR_OP_COMP;
    cursor.cond.mode = NJ_CUR_MODE_FREQ;
    cursor.cond.ds = &(dicsetinfo->parse_dicset);
    cursor.cond.kanji = NULL;
    cursor.cond.charset = NULL;

    /* 入力文字列 構文解析 */
    ret = wfc_i_parse_hangul(wfc, &cursor, parse_result, WFC_MAX_PARSE_RESULT);
    if (ret <= 0) {
        wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
        wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
        wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
        wfc->iwnn.option_data.phase3_option = tmp_phase3_option;
        return ret;
    }
    pattern_num = (WFC_UINT8)ret;

    for (pattern = 0; pattern < pattern_num; pattern++) {
        /* 分割パターン情報 初期化 */
        pinfo = &(foption->parse_info[foption->parse_pattern_cnt]);
        pinfo->incomplete_flg = 0;
        pinfo->phrase_cnt = 0;
        seg = 0;

        p_yomi = parse_result[pattern].str;
        while (*p_yomi != WFC_CHAR_NUL) {
            input_len = 0;
            /* 1音節ずつ取り出す */
            while (*p_yomi != WFC_CHAR_NUL) {
                if (WFC_CHAR_IS_HANGUL_JAMO_CONSONANT_FIRST_ON(p_yomi) != 0) {
                    /* ハングル字母が子音の先頭文字の場合 */
                    if (input_len != 0) {
                        break;
                    }
                    /* 先頭文字のフラグをOFF */
                    input[input_len] = WFC_CHAR_TO_HANGUL_FIRST_OFF(*p_yomi);
                } else if (WFC_CHAR_IS_HANGUL_JAMO(p_yomi) != 0) {
                    /* ハングル字母の場合 (子音の先頭文字は除く) */
                    input[input_len] = *p_yomi;
                } else {
                    /* ハングル以外の文字 */
                    if (input_len == 0) {
                        input[input_len] = *p_yomi;
                        input_len++;
                        p_yomi++;
                    }
                    break;
                }

                input_len++;
                p_yomi++;
            }
            input[input_len] = WFC_CHAR_NUL;

            if (seg >= WFC_MAX_PARSE_LEN) {
                /* 最大分割数を超えたら以降の情報は取得しない */
                pinfo->incomplete_flg = 1;
                break;
            }

            /* 音節情報 初期化 */
            pinfo->syllable_info[seg].syllable_list_cnt = 0;
            pinfo->syllable_info[seg].initial_char = WFC_CHAR_NUL;
            pinfo->syllable_info[seg].tone_char = WFC_CHAR_NUL;

            wfc_sys_nj_strcpy(pinfo->syllable_info[seg].syllable_list[pinfo->syllable_info[seg].syllable_list_cnt], input);
            pinfo->syllable_info[seg].syllable_list_cnt++;

            /* 先頭文字を保存 */
            pinfo->syllable_info[seg].initial_char = input[0];

            /* 入力文字列での区切り位置を保存 */
            if (seg == 0) {
                pinfo->phrase_pos[seg] = input_len;
            } else {
                pinfo->phrase_pos[seg] = pinfo->phrase_pos[seg - 1] + input_len;
            }

            seg++;
        }

        /* 1音節以上取得できた場合、結果を保存 */
        if (seg > 0) {
            pinfo->phrase_cnt = seg;
            foption->parse_pattern_cnt++;

            if (foption->parse_pattern_cnt >= WFC_MAX_SYLLABLE_LEN) {
                break; /*NCH*/
            }
        }
    }

    /* 先頭音節文字数昇順にソート */
    wfc_i_sort_divide_pos(foption, 0, (WFC_INT16)(foption->parse_pattern_cnt - 1));

    /* フィルタの再設定 */
    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
    wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
    wfc->iwnn.option_data.phase3_option = tmp_phase3_option;

    return foption->parse_pattern_cnt;
}

/**
 * @brief 使用入力文字列情報取得API
 *
 * <b>処理内容</b>
 *  - 予測変換候補取得に使用した入力文字列の情報を取得する。
 *
 * @param[in]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]    seg_pos       文節位置(0-origin)
 * @param[in]    index         インデックス番号(0-origin)
 * @param[out]   *buf          出力バッファ
 * @param[in]    size          バッファサイズ
 *
 * @retval    >=0    正常終了
 * @retval    <0     エラー
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_input_data(WFC_UINT8 *wfc_class, WFC_UINT16 seg_pos,
                                        WFC_UINT16 index, WFC_UINT8 *buf, WFC_UINT16 size) {
    WFC_CLASS *wfc;                 /* WFC_CLASS領域 */
    WFC_CAND *cand_info;            /* 予測候補領域  */
    WFC_PARSE_INFO *pinfo;          /* 分割情報 */
    WFC_CHAR *input_stroke;         /* 入力文字列ポインタ */
    WFC_CHAR tmp_buf[(NJ_MAX_ADDITIONAL_LEN * 2) + NJ_TERM_SIZE];    /* 一時文字列取得用 */
    NJ_RESULT *candidate;           /* 処理結果 */
    WFC_UINT16 rlt_index;           /* 処理結果のindex */
    WFC_INT16 tmp_len = 0;          /* 作業用文字数 */
    WFC_INT16 input_len = 0;        /* 使用入力文字数 */
    WFC_INT16 ret;                  /* 関数戻り値 */
    WFC_INT16 divide_cnt = 0;       /* 分割文字位置カウンタ */
    WFC_UINT8 parse_pattern;        /* 分割パターン */
    WFC_UINT8 divide_pos_index;     /* 分割位置インデックス */
    WFC_UINT8 input_cnt = 0;        /* 入力文字カウンタ */
    WFC_UINT8 tmp_buf_index = 0;    /* 一時文字列インデックス */
    WFC_UINT8 i;                    /* ループ変数 */
    WFC_UINT8 str_cnt = 0;          /* ループ用カウンタ */
    WFC_UINT8 tmp_str_cnt = 0;      /* ループ用カウンタ */
    WFC_UINT8 tmp_pos = 0;          /* 位置計算用 */
    WFC_UINT16 s_cnt;                                      /* 検索回数             */
    WFC_UINT16 t_cnt;                                      /* 取得候補数(前候補用) */
    WFC_INT16  r_cnt;                                      /* 取得候補数           */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;

    cand_info = &(wfc->cand_info);

    /* 初期化 */
    wfc_sys_memset(tmp_buf, 0x00, sizeof(tmp_buf));

    /* 候補リストからインデックス位置の結果データを取得 */
    switch (wfc->mode) {
    case WFC_MODE_PREDICTION:
    case WFC_MODE_EISUKANA:
        if (seg_pos != 0) {
            /* 予測モードでは、複数文節はない */
            *buf++ = 0x00;
            *buf   = 0x00;
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }

        if (index >= cand_info->candidate_cnt) {
            /* 予測候補数を超える指定はエラーを返す */
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
        }

        if (wfc->input_stroke_len == 0) {
            /* つながり候補 */
            return 0;
        }

        rlt_index = WFC_GET_CAND_ORDER_INDEX(cand_info->cand_order_index[index]);

        if (rlt_index == WFC_CAND_ORDER_INDEX_NONE) {
            candidate = &(cand_info->candidate[index]);
        } else {
            if (WFC_IS_LEARN_INDEX(cand_info->cand_order_index[index])) {
                candidate = &(cand_info->learn_candidate[rlt_index]);
            } else {
                candidate = &(cand_info->candidate[rlt_index]);
            }
        }

        if ((wfc->active_dic_set_info->parse_dic_flg == 1) ||
            ((wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_SEPARATE)) ||
            (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_COMPLETE_PRIORITY) ||
            (wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_QUICK)) {
            if ((index == 0) && (cand_info->segment_cnt > 0)) {
                /* 連文節変換候補の場合 */
                for (i = 0; i < cand_info->segment_cnt; i++) {
                    tmp_len += NJ_GET_INPUT_LEN_FROM_WORD(&(cand_info->segment[i].word));
                }
            } else {
                tmp_len = NJ_GET_INPUT_LEN_FROM_WORD(&candidate->word);
            }
        } else {
            tmp_len = wfc->input_stroke_len;

            if (NJ_GET_RESULT_OP(candidate->operation_id) == NJ_OP_ANALYZE) {
                if (NJ_GET_RESULT_FUNC(candidate->operation_id) == NJ_FUNC_ZENKOUHO_HEAD) {
                    /* OP:予測変換、FUNC:先頭文節全候補 */
                    tmp_len = NJ_GET_YLEN_FROM_STEM_EXT(&candidate->word) + NJ_GET_YLEN_FROM_FZK(&candidate->word);
                } else if ((NJ_GET_RESULT_FUNC(candidate->operation_id) == NJ_FUNC_SEARCH) &&
                           (NJ_GET_DIFF_FROM_STEM(&candidate->word) > 0)) {
                    /* OP:予測変換、FUNC:辞書検索、DIFF:補正 */
                    tmp_len = NJ_GET_INPUT_LEN_FROM_WORD(&candidate->word);
                }
            }
        }

        parse_pattern = cand_info->parse_pattern[index];
        break;

    case WFC_MODE_CONVERSION:
        if (index == 0) {
            /* 文節の候補を取得する場合 */
            if (seg_pos >= (cand_info->segment_cnt - wfc->conv_info.fix_seg_cnt)) {
                /* 不正な文節数を指定された */
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (wfc->active_dic_set_info->parse_dic_flg == 1) {
                tmp_len = NJ_GET_INPUT_LEN_FROM_WORD(&(cand_info->segment[seg_pos + wfc->conv_info.fix_seg_cnt].word));
            } else {
                tmp_len = NJ_GET_YLEN_FROM_STEM_EXT(&(cand_info->segment[seg_pos + wfc->conv_info.fix_seg_cnt].word))
                    + NJ_GET_YLEN_FROM_FZK(&(cand_info->segment[seg_pos + wfc->conv_info.fix_seg_cnt].word));
            }
        } else {
            if (seg_pos != 0) {
                /* 未確定の第一文節のみ取得できるようにする */
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
            }

            if (index >= cand_info->candidate_cnt) {
                /* 予測候補数を超える指定はエラーを返す */
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
            }
            if (wfc->active_dic_set_info->parse_dic_flg == 1) {
                tmp_len = NJ_GET_INPUT_LEN_FROM_WORD(&(cand_info->candidate[index].word));
            } else {
                tmp_len = NJ_GET_YLEN_FROM_STEM_EXT(&(cand_info->candidate[index].word))
                    + NJ_GET_YLEN_FROM_FZK(&(cand_info->candidate[index].word));
            }
        }
        parse_pattern = 0;
        break;

    case WFC_MODE_EXT_CONVERSION:
        /* 連文節変換拡張モード */
        if (seg_pos >= (cand_info->segment_cnt - wfc->conv_info.fix_seg_cnt)) {
            /* 不正な文節数を指定された */
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_SEG_POS);
        }
        if (index == 0) {
            tmp_len = NJ_GET_YLEN_FROM_STEM_EXT(&(cand_info->segment[seg_pos + wfc->conv_info.fix_seg_cnt].word))
                + NJ_GET_YLEN_FROM_FZK(&(cand_info->segment[seg_pos + wfc->conv_info.fix_seg_cnt].word));
        } else {
            if (cand_info->seg_pos != seg_pos) {
                /* 別文節の全候補取得のため初期化 */
                cand_info->seg_pos = (WFC_UINT8)seg_pos;
                cand_info->candidate_cnt = 0;
            }

            if (index >= cand_info->candidate_cnt) {
                /* まだ取得していない候補の場合取得する */

                /*
                 * 指定位置から取得済み候補数の差を回数として
                 * 予測候補取得処理を行う
                 */
                s_cnt = (index + 1) - cand_info->candidate_cnt;

                /* 内部関数 全候補取得関数 */
                r_cnt = wfc_str_get_zenkouho(wfc, s_cnt, &t_cnt);

                if (r_cnt < 0) {
                    /* 異常時は、設定済みのエラーコードを返す */
                    return r_cnt; /*NCH*/
                }

                if (s_cnt != r_cnt) {
                    /* 予測候補数を超える指定はエラーを返す */
                    return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INDEX);
                }
            }

            tmp_len = NJ_GET_YLEN_FROM_STEM_EXT(&(cand_info->candidate[index].word))
                + NJ_GET_YLEN_FROM_FZK(&(cand_info->candidate[index].word));
        }
        parse_pattern = 0;
        break;

    default:
        /* 候補なしとして扱う */
        return 0;
    }

    /* 配列数を文字数に変換 */
    if (((wfc->mode == WFC_MODE_CONVERSION) || (wfc->mode == WFC_MODE_EXT_CONVERSION)) && (index == 0)) {
        for (i = 0; i < seg_pos + wfc->conv_info.fix_seg_cnt; i++) {
            if (wfc->active_dic_set_info->parse_dic_flg == 1) {
                tmp_str_cnt += NJ_GET_INPUT_LEN_FROM_WORD(&(cand_info->segment[i].word));
            } else {
                tmp_str_cnt += NJ_GET_YLEN_FROM_STEM_EXT(&(cand_info->segment[i].word)) + NJ_GET_YLEN_FROM_FZK(&(cand_info->segment[i].word));
            }
        }
        str_cnt = tmp_str_cnt;
        while (wfc->input_stroke[str_cnt] != WFC_CHAR_NUL) {
            if (WFC_CHAR_LEN(&(wfc->input_stroke[str_cnt])) == 1) {
                str_cnt++;
                tmp_pos++;
            } else {
                str_cnt+=2;
                tmp_pos++;
            }
            if (str_cnt == tmp_str_cnt + tmp_len) {
                break;
            }
        }
        input_len = tmp_pos;
    } else {
        input_len = wfc_com_calc_pos(wfc, tmp_len, WFC_FROM_INTERNAL_POS);
    }

    if (parse_pattern >= WFC_MAX_SYLLABLE_LEN) {
        return input_len;
    }

    if ((wfc->active_dic_set_info->parse_dic_flg == 1) &&
        (wfc->active_dic_set_info->dic_set_option.input_type != WFC_INPUT_TYPE_HANGUL_JAMO)) {
        pinfo = &(wfc->parse_foption->parse_info[parse_pattern]);
        input_stroke = wfc->input_stroke;

        for (divide_pos_index = 0; divide_pos_index < pinfo->phrase_cnt; divide_pos_index++) {
            /* 区切り位置までの文字をコピーする */
            while ((divide_cnt < pinfo->phrase_pos[divide_pos_index]) && (input_cnt < wfc->input_stroke_len)) {
                tmp_buf[tmp_buf_index] = input_stroke[input_cnt];
                tmp_buf_index++;
                divide_cnt++;
                input_cnt++;
            }

            if (input_cnt >= wfc->input_stroke_len) {
                break;
            }

            if ((pinfo->syllable_info[divide_pos_index].tone_char != WFC_CHAR_NUL) ||
                (input_stroke[input_cnt] == WFC_CHAR_APP)) {
                tmp_buf[tmp_buf_index] = input_stroke[input_cnt];
                input_cnt++;

                /* 声調または区切り文字分、文字数を加算する */
                if (input_cnt <= (input_len + 1)) {
                    input_len++;
                }
            } else {
                tmp_buf[tmp_buf_index] = WFC_CHAR_APP;
            }

            tmp_buf_index++;
        }

        if (buf != NULL) {
            /* 残りの入力文字列をコピー */
            for (i = input_cnt; i < wfc->input_stroke_len; i++) {
                tmp_buf[tmp_buf_index] = input_stroke[i];
                tmp_buf_index++;
            }
            tmp_buf[tmp_buf_index] = WFC_CHAR_NUL;

            /* 取得した候補文字列を指定文字コードへ変更して返す */
            ret = wfc_com_convert_external(wfc, tmp_buf, buf, size, WFC_CAPITALIZE_OFF);
            if (ret < 0) {
                return ret;
            }
        }
    }

    return input_len;
}


/**
 * @brief 指定位置分割リスト取得API
 *
 * <b>処理内容</b>
 *  - 入力文字列の指定位置がとり得る分割情報のリストを取得する。
 *
 * @param[in]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]    start_pos     リスト取得位置(0-origin)
 * @param[in]    index         インデックス番号(0-origin)
 * @param[out]   *buf          出力バッファ
 * @param[in]    size          バッファサイズ
 *
 * @retval    >0    出力文字配列長
 * @retval    =0    候補なし
 * @retval    <0    エラー
 *
 * @note
 *  - indexに0が指定された時のみリスト作成する。
 *  - indexに0以外が指定された場合、start_posの値によらず、
 *    すでに取得済みの結果を返却する。
 *
 */
WFC_EXTERN WFC_INT16 wfc_get_divide_list(WFC_UINT8 *wfc_class, WFC_UINT8 start_pos,
                                         WFC_UINT8 index, WFC_UINT8 *buf, WFC_UINT16 size) {
    WFC_CLASS *wfc;                      /* WFC_CLASS領域 */
    WFC_VOID *tmp_phase1_filter;         /* フィルタ一時保存 */
    WFC_VOID *tmp_phase1_option;         /* フィルタオプション一時保存 */
    WFC_VOID *tmp_phase3_filter;         /* フィルタ一時保存 */
    WFC_VOID *tmp_phase3_option;         /* フィルタオプション一時保存 */
    WFC_PARSE_FILTER_OPTION *foption;    /* 分割辞書情報領域 */
    WFC_DIC_SET_INFO *dicsetinfo;        /* 辞書セット情報領域 */
    NJ_CURSOR cursor;                    /* 検索カーソル */
    NJ_RESULT result;                    /* 検索結果 */
    WFC_CHAR input[WFC_MAX_LEN + WFC_TERM_LEN];     /* 検索用入力文字列 */
    WFC_CHAR stroke[WFC_MAX_LEN + WFC_TERM_LEN];    /* 読み文字列 */
    WFC_INT16 input_len;                 /* 検索用入力文字配列長 */
    WFC_INT16 ret;                       /* 戻り値 */
    WFC_INT8 i;                          /* ループ変数 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (buf == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_BUF);
    }

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)wfc_class;

    /* 分割辞書情報領域取得 */
    foption = wfc->parse_foption;
    if (foption == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_NULL_PARSE_AREA);
    }

    /* 使用辞書セット情報の設定 */
    dicsetinfo = wfc->active_dic_set_info;
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 分割辞書ロード状況確認 */
    if (dicsetinfo->parse_dic_flg == 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_PARSE_DIC);
    }

    /* 入力文字列長確認 */
    if (wfc->input_stroke_len > WFC_MAX_LEN) {
        return WFC_SET_ERR_CODE(WFC_ERR_INPUT_TOO_LONG);
    }

    /* 開始位置のチェック */
    if (start_pos >= wfc->input_stroke_len) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_START_POS);
    }

    if (index == 0) {
        foption->divide_list_cnt = 0;

        /* フィルタの退避 */
        tmp_phase1_filter = wfc->iwnn.option_data.phase1_filter;
        tmp_phase1_option = wfc->iwnn.option_data.phase1_option;
        tmp_phase3_filter = wfc->iwnn.option_data.phase3_filter;
        tmp_phase3_option = wfc->iwnn.option_data.phase3_option;
        /* フィルタの設定 */
        wfc->iwnn.option_data.phase1_filter = NULL;
        wfc->iwnn.option_data.phase1_option = NULL;
        wfc->iwnn.option_data.phase3_filter = (NJ_VOID*)wfc_i_divide_list_filter;
        wfc->iwnn.option_data.phase3_option = (NJ_VOID*)&cursor;

        /* 検索カーソルの設定 */
        cursor.cond.operation = NJ_CUR_OP_FORE;
        cursor.cond.mode = NJ_CUR_MODE_FREQ;
        cursor.cond.ds = &(dicsetinfo->parse_dicset);
        cursor.cond.kanji = NULL;
        if (dicsetinfo->charset.charset_count != 0) {
            cursor.cond.charset = &(dicsetinfo->charset);
        } else {
            cursor.cond.charset = NULL;
        }

        /* 入力文字列の設定 */
        wfc_sys_nj_strcpy(input, &wfc->input_stroke[start_pos]);
        input_len = wfc_sys_nj_strlen(input);

        /* 検索開始 */
        for (input_len = wfc_sys_nj_strlen(input); input_len > 0; input_len--) {
            /* 入力文字列を1文字ずつ縮めながら検索 */
            input[input_len] = WFC_CHAR_NUL;
            cursor.cond.yomi = input;

            ret = njx_search_word(&(wfc->iwnn), &cursor);
            while (foption->divide_list_cnt < WFC_MAX_DIVIDE_LIST) {
                ret = njx_get_word(&(wfc->iwnn), &cursor, &result);
                if (ret <= 0) {
                    break;
                }

                /* リストに保存する文字列取得 */
                ret = njx_get_stroke(&(wfc->iwnn), &result, stroke, sizeof(stroke));
                if (ret <= 0) {
                    break;
                }

                /* 重複チェック */
                for (i = 0; i < foption->divide_list_cnt; i++) {
                    if (wfc_sys_nj_strcmp(foption->divide_list[i], stroke) == 0) {
                        break;
                    }
                }
                if (i == foption->divide_list_cnt) {
                    /* フィルタオプションにピンインを保存 */
                    wfc_sys_nj_strcpy(foption->divide_list[foption->divide_list_cnt], stroke);
                    foption->divide_list_cnt++;
                }
            }

            if (ret < 0) {
                /* エラー */
                break;
            }
        }

        /* フィルタの再設定 */
        wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
        wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
        wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
        wfc->iwnn.option_data.phase3_option = tmp_phase3_option;
    }

    /* 結果格納 */
    if (index < foption->divide_list_cnt) {
        ret = wfc_com_convert_external(wfc, foption->divide_list[index], buf, size, WFC_CAPITALIZE_OFF);
    } else {
        /* 候補なし */
        *buf++ = 0x00;
        *buf   = 0x00;
        ret = 0;
    }

    return ret;
}


/**
 * @brief 辞書インポートAPI
 *
 * <b>処理内容</b>
 *  - ロード済みの学習辞書またはユーザ辞書にデータをインポートする
 *
 * @param[in]        *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *file         インポート辞書ファイルパス
 *
 * @retval    >=0    成功(単語登録数)
 * @retval     <0    異常
 *
 * @note
 *  - 同一フォーマットのマージにも使用できるようにするため、
 *    バージョンチェックは行わない
 *  - 本APIではファイルの保存は行わない
 *
 */
WFC_EXTERN WFC_INT16 wfc_import_dictionary(WFC_UINT8 *wfc_class, WFC_UINT8 *file) {
    WFC_CLASS     *wfc;        /* WFC_CLASS領域 */
    WFC_UINT8     *input;      /* 入力データ */
    WFC_UINT8     *output;     /* 出力データ */
    WFC_UINT32    dic_type;    /* 辞書タイプ */
    WFC_INT32     ret32;       /* 内部関数 戻り値 */
    WFC_UINT16    max_cnt;     /* 最大登録数 */
    WFC_INT16     ret;         /* 内部関数 戻り値 */
    WFC_INT16     index;       /* インポート先辞書インデックス */
    WFC_UINT8     type;        /* 単語登録辞書タイプ */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (file == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_FILE_PATH);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 入力ファイルロード */
    ret32 = wfc_com_read_binary(wfc, file, &input);
    if (ret32 < 0) {
        return (WFC_UINT16)ret32;
    }

    /* 辞書タイプ確認 */
    dic_type = NJ_GET_DIC_TYPE(input);
    switch (dic_type) {
    case NJ_DIC_TYPE_LEARN:
        index = wfc->active_dic_set_info->learn_dic_idx;
        max_cnt = WFC_LEARN_MAX_CNT;
        type = WFC_WORD_ADD_LEARN;
        break;

    case NJ_DIC_TYPE_LEARN_UNIQ:
        index = wfc->active_dic_set_info->learn_dic_uniq_idx;
        max_cnt = WFC_LEARN_UNIQ_MAX_CNT;
        type = WFC_WORD_ADD_LEARN;
        break;

    case NJ_DIC_TYPE_USER:
        index = wfc->active_dic_set_info->user_dic_idx;
        max_cnt = NJ_MAX_USER_COUNT;
        type = WFC_WORD_ADD_USER;
        break;

    default:
        wfc_sys_free(input, wfc->func_allocator);
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_TYPE);
    }

    /* インポート先辞書の設定確認 */
    if (index < 0) {
        wfc_sys_free(input, wfc->func_allocator);
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* インポート先辞書領域取得 */
    output = wfc->active_dic_set_info->dicset.dic[index].handle;

    /* 更新処理実行 */
    ret = wfc_i_update_dictionary(wfc, input, output, max_cnt, type);

    wfc_sys_free(input, wfc->func_allocator);

    return ret;
}

/**
 * @brief 学習辞書操作API
 *
 * <b>処理内容</b>
 *  - 学習辞書内、登録単語情報を操作する
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        mode          学習辞書操作モード
 *                                   WFC_MLD_UPDATE_ATTRIBUTE : 属性情報更新
 *
 * @retval    >=0    正常終了
 * @retval     <0    異常
 *
 * @note
 *  - 先頭にある学習辞書、ユニーク学習辞書に対してそれぞれ操作を行う
 *
 */
WFC_EXTERN WFC_INT16 wfc_manage_learndic(WFC_UINT8 *wfc_class, WFC_UINT8 mode) {
    WFC_CLASS     *wfc;        /* WFC_CLASS領域 */
    WFC_INT16     ret;         /* 内部関数 戻り値 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    switch (mode) {
    case WFC_MLD_UPDATE_ATTRIBUTE:
        ret = njx_manage_learndic(&(wfc->iwnn), NJ_MLD_OP_UPDATE_ATTRIBUTE);
        if (ret < 0) {
            ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_MANAGE_LEARNDIC);
        }
        break;

    default:
        ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_MLD_MODE);
        break;
    }

    return ret;
}

/****************************************************************************/
/*                          内部公開関数                                    */
/****************************************************************************/
/**
 * @brief 入力文字列を内部文字コードに変換する
 *
 * @param[in]     *wfc    WFC_CLASS領域のポインタ
 * @param[in]     *in     入力文字列
 * @param[out]    *dst    出力文字列
 * @param[in]     size    出力文字列バッファサイズ
 *
 * @retval    >=0    出力文字列のバイト数
 * @retval    <0     異常
 *
 * @note
 *  - 入力文字列は、NULLターミネートされていること
 *
 */
extern WFC_INT16 wfc_com_convert_internal(WFC_CLASS *wfc, WFC_UINT8 *in, WFC_CHAR *dst, WFC_UINT16 size) {
    WFC_UINT8        *dst_ptr = (WFC_UINT8*)dst;
    WFC_UINT8        *in_ptr = in;
    WFC_INT32        ret = 0;
    WFC_UINT32       loop_cnt;
    WFC_INT32        lop;
    WFC_UINT8        termflg = 0;
    WFC_UINT8        chkflg = 0;

    if (wfc->endian == WFC_CHAR_TYPE_UTF16BE) {
        if (size < ((wfc_sys_nj_strlen((WFC_UINT16 *)in) + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)) {
            /* バッファオーバーフロー */
            if (size > (WFC_TERM_LEN * WFC_UTF16_CHAR_SIZE)) {
                *dst_ptr++ = 0x00;
                *dst_ptr++ = 0x00;
            }
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
        }

        ret = 0;
        termflg = 0;
        for (loop_cnt = 0; ((*(in_ptr) != 0x00) || (*(in_ptr+1) != 0x00)) && (termflg != 1); loop_cnt++) {
            *dst_ptr++ = *in_ptr++;
            *dst_ptr++ = *in_ptr++;
            ret += 2;
            if (ret >= (size - 2)) {
                termflg = 1;
            }
        }
        *dst_ptr++ = 0x00;
        *dst_ptr++ = 0x00;
        if ((termflg) && ((*(in_ptr) != 0x00) || (*(in_ptr+1) != 0x00))) {
            /* バッファオーバーフロー */
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH); /*NCH*/
        }
    } else if (wfc->endian == WFC_CHAR_TYPE_UTF16LE) {
        if (size < ((wfc_sys_nj_strlen((WFC_UINT16 *)in) + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)) {
            /* バッファオーバーフロー */
            if (size > (WFC_TERM_LEN * WFC_UTF16_CHAR_SIZE)) {
                *dst_ptr++ = 0x00;
                *dst_ptr++ = 0x00;
            }
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
        }

        ret = 0;
        termflg = 0;
        for (loop_cnt = 0; ((*(in_ptr) != 0x00) || (*(in_ptr+1) != 0x00)) && (termflg != 1); loop_cnt++) {
            *(dst_ptr+1) = *in_ptr++;
            *dst_ptr++ = *in_ptr++;
            dst_ptr++;
            ret += 2;
            if (ret >= (size - 2)) {
                termflg = 1;
            }
        }
        *dst_ptr++ = 0x00;
        *dst_ptr++ = 0x00;
        if ((termflg) && ((*(in_ptr) != 0x00) || (*(in_ptr+1) != 0x00))) {
            /* バッファオーバーフロー */
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH); /*NCH*/
        }
    } else if (wfc->endian == WFC_CHAR_TYPE_UTF8) {
        ret = wfc_com_utf8_to_utf16(in_ptr, dst_ptr, 0xBE, size);
        if (ret < 0) {
            /* バッファオーバーフロー */
            return (WFC_INT16) ret;
        }
    } else {
        /* 定義外 */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_ENDIAN);
    }

    /* キャピタライズ制御 */
    if ((wfc->active_dic_set_info != NULL) &&
        ((wfc->caps & WFC_CAPS_MASK) == WFC_AUTO_CAPS) &&
        (wfc->active_dic_set_info->dic_set_option.capitalize_flg == WFC_CAPITALIZE_ON)) {
        wfc->caps = WFC_STRING_UPPER_NONE;
        wfc->caps_2nd_idx = 0;
        for (loop_cnt = 0; (*dst != WFC_CHAR_NUL) ; loop_cnt++) {
            chkflg = 0;
            for (lop = 0; lop < wfc->active_dic_set_info->letterset.letterset_count; lop++) {
                if (*dst == *(wfc->active_dic_set_info->letterset.upper[lop])) {
                    chkflg++;
                    break;
                }
            }
            if (loop_cnt == 0) {
                /* 先頭から1文字目 */
                if (chkflg) {
                    /* 先頭大文字の場合 */
                    wfc->caps = WFC_STRING_UPPER_TOP;
                } else {
                    /* 先頭大文字でない場合 */
                    break;
                }
            } else if (loop_cnt == 1) {
                /* 先頭から2文字目 */
                if (chkflg) {
                    /* 先頭2文字大文字 */
                    wfc->caps = WFC_STRING_UPPER_ALL;
                    break;
                }
            } else {
                /* 先頭から3文字目以降 */
                if (chkflg) {
                    /* 2文節目のキャピタライズ位置を検出 */
                    wfc->caps_2nd_idx = (WFC_UINT8)loop_cnt;
                    break;
                }
            }
            dst++;
        }
    } else {
        wfc->caps = WFC_STRING_UPPER_NONE;
    }

    return (WFC_INT16)ret;
}


/**
 * @brief 入力文字列を外部文字コードに変換する
 *
 * @param[in]     *wfc      WFC_CLASS領域のポインタ
 * @param[in]     *in       入力文字列
 * @param[out]    *dst      出力文字列
 * @param[in]     size      出力文字列バッファサイズ
 * @param[in]     caps_flg  キャピタライズ制御
 *
 * @retval    >=0    出力文字列のバイト数
 * @retval    <0     異常
 * 
 * @note
 *  - 入力文字列は、NULLターミネートされていること
 *
 */
extern WFC_INT16 wfc_com_convert_external(WFC_CLASS *wfc, WFC_CHAR *in, WFC_UINT8 *dst, WFC_UINT16 size, WFC_UINT8 caps_flg) {
    WFC_UINT8  *dst_ptr = dst;
    WFC_UINT8  *in_ptr = (WFC_UINT8 *)in;
    WFC_INT32  ret = 0;
    WFC_UINT32 loop_cnt;
    WFC_INT32  lop;
    WFC_UINT8  termflg = 0;
    WFC_UINT8  chkflg = 0;        /* キャピタライズ有無の判定 */
    WFC_UINT8  chkflg_2nd = 0;    /* 2文節目のキャピタライズ判定 */

    if (caps_flg == WFC_CAPITALIZE_ON) {
        /* キャピタライズ制御 */
        if ((wfc->active_dic_set_info != NULL) && ((wfc->caps & WFC_STRING_UPPER_MASK) != WFC_STRING_UPPER_NONE)) {
            for (loop_cnt = 0; (*in != WFC_CHAR_NUL); loop_cnt++) {
                if ((wfc->caps & WFC_STRING_UPPER_MASK) == WFC_STRING_UPPER_TOP) {
                    if (loop_cnt > 0) {
                        if (wfc->caps_2nd_idx == 0) {
                            /* 先頭文字のみキャピタライズを実施 */
                            break;
                        } else if (wfc->caps_2nd_idx == loop_cnt) {
                            if (*in == NJ_SMP_TARGET_SYMBOL_SPACE) {
                                /* 2文節目のキャピタライズ箇所がスペースであることを確認し、次の文字のキャピタライズ処理を行う */
                                chkflg_2nd = 1;
                                in++;
                                continue;
                            } else {
                                /* 2文節目のキャピタライズが不要 */
                                break;
                            }
                        } else if (wfc->caps_2nd_idx > loop_cnt) {
                            in += WFC_CHAR_LEN(in);
                            continue;
                        }
                    }
                }

                for (lop = 0; lop < wfc->active_dic_set_info->letterset.letterset_count; lop++) {
                    if (*in == *(wfc->active_dic_set_info->letterset.lower[lop])) {
                        chkflg = 1;
                        break;
                    }
                }
                if (chkflg) {
                    *in = *(wfc->active_dic_set_info->letterset.upper[lop]);
                    chkflg = 0;
                }
                if (chkflg_2nd) {
                    /* 2文節目のキャピタライズ処理終了後、抜ける */
                    break;
                }
                in += WFC_CHAR_LEN(in);
            }
        }
    }

    if (wfc->endian == WFC_CHAR_TYPE_UTF16BE) {
        if (size < ((wfc_sys_nj_strlen(in) + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)) {
            /* バッファオーバーフロー */
            if (size > (WFC_TERM_LEN * WFC_UTF16_CHAR_SIZE)) {
                *dst_ptr++ = 0x00;
                *dst_ptr++ = 0x00;
            }
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
        }

        ret = 0;
        termflg = 0;
        for (loop_cnt = 0; ((*(in_ptr) != 0x00) || (*(in_ptr+1) != 0x00)) && (termflg != 1); loop_cnt++) {
            *dst_ptr++ = *in_ptr++;
            *dst_ptr++ = *in_ptr++;
            ret += 2;
            if (ret >= (size - 2)) {
                termflg = 1;
            }
        }
        *dst_ptr++ = 0x00;
        *dst_ptr++ = 0x00;
        if ((termflg) && ((*(in_ptr) != 0x00) || (*(in_ptr+1) != 0x00))) {
            /* バッファオーバーフロー */
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH); /*NCH*/
        }
    } else if (wfc->endian == WFC_CHAR_TYPE_UTF16LE) {
        if (size < ((wfc_sys_nj_strlen(in) + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)) {
            /* バッファオーバーフロー */
            if (size > (WFC_TERM_LEN * WFC_UTF16_CHAR_SIZE)) {
                *dst_ptr++ = 0x00;
                *dst_ptr++ = 0x00;
            }
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
        }

        ret = 0;
        termflg = 0;
        for (loop_cnt = 0; ((*(in_ptr) != 0x00) || (*(in_ptr+1) != 0x00)) && (termflg != 1); loop_cnt++) {
            *(dst_ptr+1) = *in_ptr++;
            *dst_ptr++ = *in_ptr++;
            dst_ptr++;
            ret += 2;
            if (ret >= (size - 2)) {
                termflg = 1;
            }
        }
        *dst_ptr++ = 0x00;
        *dst_ptr++ = 0x00;
        if ((termflg) && ((*(in_ptr) != 0x00) || (*(in_ptr+1) != 0x00))) {
            /* バッファオーバーフロー */
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH); /*NCH*/
        }
    } else if (wfc->endian == WFC_CHAR_TYPE_UTF8) {
        ret = wfc_com_utf16_to_utf8(in_ptr, dst_ptr, 0xBE, size);
        if (ret < 0) {
            /* バッファオーバーフロー */
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
        }
    } else {
        /* 定義外 */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_ENDIAN);
    }

    return (WFC_INT16)ret;
}


/**
 * @brief 予測候補取得関数
 *
 * <b>処理内容</b>
 *  - 曖昧検索の有効・無効判定を行う。
 *  - 絞込検索の有効・無効判定を行う。
 *  - 予測候補を取得する。
 *
 * @param[in,out]   *wfc     WFC_CLASS領域のポインタ
 * @param[in]       s_cnt    検索回数
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
extern WFC_INT16 wfc_com_get_prediction(WFC_CLASS *wfc, WFC_UINT16 s_cnt) {
    WFC_CHAR   *pstroke = NULL;               /* フィルタ文字検索用 */
    WFC_CAND   *pcand = &(wfc->cand_info);    /* 予測候補領域       */
    WFC_CAND_KATAKANA_CHECK_INFO check_info;  /* カタカナ候補判別用項目 */
    WFC_INT16  ret = 0;                       /* 戻り値用           */
    WFC_UINT16 loop_cnt;                      /* ループ処理用変数   */
    WFC_UINT16 yosoku_cnt = 0;                /* 予測候補計測用変数 */
    WFC_UINT16 ainfo_mode;                    /* モード記憶用       */
    WFC_UINT8  forecast_limit_check = 0;      /* 予測候補最適化チェック変数(0:最適化しない 1:候補数チェック 2:最適化する) */
    WFC_UINT8  pred_cand_order_check = 0;     /* 予測候補表示順変更チェック変数 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    memset(&check_info, 0x00, sizeof(WFC_CAND_KATAKANA_CHECK_INFO));

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 曖昧検索設定 */
    if ((wfc->active_dic_set_info->dic_set_option.input_type == WFC_INPUT_TYPE_SWIPE) &&
        (wfc->active_dic_set_info->swipe_charset.charset_count != 0)) {
        wfc->active_dic_set_info->variant_option.charset = &(wfc->active_dic_set_info->swipe_charset);
    } else if ((wfc->predict_info.flexible_search != WFC_FLEXIBLE_SEARCH_OFF) &&
        (wfc->active_dic_set_info->charset.charset_count != 0)) {
        wfc->active_dic_set_info->variant_option.charset = &(wfc->active_dic_set_info->charset);
    } else {
        wfc->active_dic_set_info->variant_option.charset = NULL;
    }

    /* 補正オプション設定 */
    wfc->active_dic_set_info->variant_option.correct_option = &(wfc->active_dic_set_info->correct_option);

    /* 検索するための読み文字列の設定 */
    if (pcand->candidate_cnt == 0) {
        pstroke = wfc->input_stroke;
    }

    if ((pcand->cand_order_info.prediction_cand_order_flg == WFC_PRED_CAND_ORDER_ON) &&
        (wfc->input_stroke_len <= WFC_CAND_ORDER_CHG_INPUT_LEN)) {
        /* 候補表示順変更の優先候補チェックのためにフラグをON */
        pred_cand_order_check = 1;
    }

    if ((wfc->predict_info.ainfo.char_max == NJ_MAX_LEN) &&
        (wfc->predict_info.stroke_len_limit > 0) &&
        (wfc->input_stroke_len > 0) &&
        ((wfc->predict_info.input_len_limit == 0) ||
         (wfc->input_stroke_len <= wfc->predict_info.input_len_limit))) {
        if (wfc->input_stroke_len <= WFC_FORCED_OPTIMIZE_INPUT_LEN) {
            /* 文字数制限設定 */
            wfc->predict_info.ainfo.char_max = wfc->input_stroke_len + wfc->predict_info.stroke_len_limit;
            forecast_limit_check = 2;
        } else {
            forecast_limit_check = 1;
        }
    }

    if (forecast_limit_check == 1) {
        /* 絞込検索条件設定 */
        ainfo_mode = wfc->predict_info.ainfo.mode;
        wfc->predict_info.ainfo.mode |= (NJ_NO_RENBUN | NJ_NO_TANBUN | NJ_NO_ZEN);

        /* 検索開始 */
        for (loop_cnt = 0; loop_cnt < WFC_MAX_CANDIDATE; loop_cnt++) {
            /* Engine API実行 */
            /* =>candidate[]に候補を取得する */
            ret = njx_analyze(&(wfc->iwnn),
                              &(wfc->active_dic_set_info->variant_option),
                              (NJ_CHAR*)pstroke,
                              &(pcand->candidate[pcand->candidate_cnt]),
                              &(wfc->predict_info.ainfo));
            if (ret < 0) {
                /* 異常 */
                wfc->predict_info.ainfo.mode = ainfo_mode;
                return ret;
            } else if (ret == 0) {
                /* 候補取得完了 */
                break;
            } else {
            }

            yosoku_cnt++;
            pstroke = NULL;
        }

        /* 検索するための読み文字列の設定 */
        if (pcand->candidate_cnt == 0) {
            pstroke = wfc->input_stroke;
        }

        /* 予測候補数がforecast_limit以上の場合のみ文字数制限を付ける */
        if (yosoku_cnt >= wfc->predict_info.ainfo.forecast_limit) {
            wfc->predict_info.ainfo.char_max = wfc->input_stroke_len + wfc->predict_info.stroke_len_limit;
            forecast_limit_check = 2;
        }

        /* 絞込検索条件設定 */
        wfc->predict_info.ainfo.mode = ainfo_mode;

        /* 重複候補削除バッファ初期化 */
        wfc_com_hash_filter_init(wfc);
    }

    /* 絞込検索条件設定 */
    if (wfc->relation != 0) {
        wfc->predict_info.ainfo.mode |= (NJ_RELATION_ON | NJ_YOMINASI_ON);
    } else {
        wfc->predict_info.ainfo.mode &= ~NJ_RELATION_ON;
        wfc->predict_info.ainfo.mode &= ~NJ_YOMINASI_ON;
    }

    if (forecast_limit_check == 2) {
        /* 予測候補最適化有効時 */
        /* 学習候補を読み文字数制限なしで候補取得 */
        ret = wfc_i_get_learn_prediction(wfc, s_cnt);
        if (ret < 0) {
            return ret; /*NCH*/
        }
    }

    if (pcand->cand_order_info.katakana_order_pos != 0) {
        if (njex_get_giji(&(wfc->iwnn), (NJ_CHAR*)wfc->input_stroke, NJ_TYPE_KATAKANA, &(check_info.expect_katakana_result)) > 0) {
            check_info.expect_katakana_check_flg = WFC_KATAKANA_CHECK_RESULT;
#ifndef NJ_OPT_KATAKANA_CHECK_OFF
            if (njx_get_candidate(&(wfc->iwnn), &(check_info.expect_katakana_result), check_info.expect_katakana_buf, sizeof(check_info.expect_katakana_buf)) >= 0) {
                check_info.expect_katakana_check_flg = WFC_KATAKANA_CHECK_STRBUF;
            } else {
                wfc_sys_memset(&(check_info.expect_katakana_buf), 0x00, sizeof(check_info.expect_katakana_buf));
            }
#endif /* NJ_OPT_KATAKANA_CHECK_OFF */
        }
    }

    /* 検索開始 */
    for (loop_cnt = 0; loop_cnt < s_cnt; loop_cnt++) {
        /* Engine API実行 */
        /* =>candidate[]に候補を取得する */
        ret = njx_analyze(&(wfc->iwnn),
                          &(wfc->active_dic_set_info->variant_option),
                          (NJ_CHAR*)pstroke,
                          &(pcand->candidate[pcand->candidate_cnt]),
                          &(wfc->predict_info.ainfo));
        if (ret < 0) {
            /* 異常 */
            return ret;
        } else if (ret == 0) {
            /* 候補取得完了 */
            break;
        } else {
        }

        if (wfc->input_stroke_len > 0) {
            /* 優先候補チェック、インデックスを作業領域に保存 */
            ret = wfc_i_cand_order_check(wfc, &(pcand->candidate[pcand->candidate_cnt]),
                                         pcand->candidate_cnt, forecast_limit_check, pred_cand_order_check, &check_info);
            if (ret < 0) {
                return ret;
            }
        }

        /* 候補数をインクリメント */
        pcand->candidate_cnt++;
        pstroke = NULL;
    }

    if (wfc->input_stroke_len > 0) {
        /* インデックステーブル作成 */
        pcand->candidate_cnt = wfc_i_set_index(wfc, pcand->candidate_cnt);
    }

    return pcand->candidate_cnt;
}


/**
 * @brief 予測候補取得関数<交ぜ書きモード>
 *
 * <b>処理内容</b>
 *  - 曖昧検索の有効・無効判定を行う。
 *  - 絞込検索の有効・無効判定を行う。
 *  - 予測候補を取得する。
 *
 * @param[in,out]   *wfc     WFC_CLASS領域のポインタ
 * @param[in]       s_cnt    検索回数
 *
 * @retval    >=0    候補数
 * @retval    <0     異常
 *
 */
extern WFC_INT16 wfc_com_get_prediction_mix(WFC_CLASS *wfc, WFC_UINT16 s_cnt) {
    WFC_CHAR     *pstroke = NULL;                                /* フィルタ文字検索用           */
    WFC_CAND     *pcand;                                         /* 予測候補領域                 */
    WFC_MIX_AREA *m_area;                                        /* 交ぜ書き領域                 */
    WFC_MIX_CAND *m_cand_info;                                   /* 読み候補構造体               */
    WFC_VOID     *tmp_phase1_filter;                             /* フィルタ一時保存             */
    WFC_VOID     *tmp_phase1_option;                             /* フィルタオプション一時保存   */
    WFC_VOID     *tmp_phase2_filter;                             /* フィルタ一時保存             */
    WFC_VOID     *tmp_phase2_option;                             /* フィルタオプション一時保存   */
    WFC_VOID     *tmp_phase3_filter;                             /* フィルタ一時保存             */
    WFC_VOID     *tmp_phase3_option;                             /* フィルタオプション一時保存   */
    WFC_UINT32   functype;                                       /* 変換種別                     */
    WFC_INT16    ret = 0;                                        /* 戻り値用                     */
    WFC_INT16    cnt = 0;                                        /* 検索回数カウント用           */
    WFC_INT16    buf_pos;                                        /* 読み情報格納バッファ配列番号 */
    WFC_INT16    seg_cnt = 0;                                    /* 解析文節数                   */
    WFC_INT16    i, j;                                           /* ループカウンター             */
    WFC_INT16    change_seg;                                     /* インクリメントする文節番号   */
    WFC_INT16    phrase_cnt;                                     /* 文節カウント用               */
    WFC_UINT16   stroke_len;                                     /* 読み文字列長                 */
    WFC_UINT16   seg_len;                                        /* 取得候補の文節数             */
    WFC_CHAR     tmp[WFC_MAX_LEN + WFC_TERM_LEN];                /* 入力文字列一時保存バッファ   */
    WFC_CHAR     cand_buf[WFC_MAX_RESULT_LEN + WFC_TERM_LEN];    /* 表記文字列格納バッファ       */
    WFC_CHAR     candidate[WFC_MAX_CANDIDATE * 2];               /* 同表記確認用バッファ         */
    WFC_UINT16   cand_pos[WFC_MAX_CANDIDATE];                    /* 同表記確認用 表記先頭位置    */
    WFC_UINT8    process_len = 0;                                /* 解析終了文字列長             */
    WFC_UINT8    process_len_cnt = 0;                            /* 解析終了文字列長合計         */
    WFC_UINT8    same_kouho_flg;                                 /* 同表記フラグ                 */
    WFC_UINT8    giji_flg;                                       /* 擬似候補フラグ               */
    WFC_UINT8    over_max_flg;                                   /* 最大文字数オーバーフラグ     */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (wfc == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/

    pcand = &(wfc->cand_info);
    m_area = wfc->mix_area;

    /* 曖昧検索設定 */
    if ((wfc->predict_info.flexible_search != WFC_FLEXIBLE_SEARCH_OFF) &&
        (wfc->active_dic_set_info->charset.charset_count != 0)) {
        wfc->active_dic_set_info->variant_option.charset = &(wfc->active_dic_set_info->charset);
    } else {
        wfc->active_dic_set_info->variant_option.charset = NULL;
    }
    wfc->active_dic_set_info->variant_option.correct_option = NULL;

    /* 交ぜ書き構造体初期化 */
    wfc_sys_memset(m_area, 0x00, sizeof(WFC_MIX_AREA));
    wfc_sys_memset(candidate, 0x00, sizeof(candidate));
    wfc_sys_memset(cand_pos, 0x00, sizeof(cand_pos));

    /* フィルタの退避 */
    tmp_phase1_filter = wfc->iwnn.option_data.phase1_filter;
    tmp_phase1_option = wfc->iwnn.option_data.phase1_option;
    tmp_phase2_filter = wfc->iwnn.option_data.phase2_filter;
    tmp_phase2_option = wfc->iwnn.option_data.phase2_option;
    tmp_phase3_filter = wfc->iwnn.option_data.phase3_filter;
    tmp_phase3_option = wfc->iwnn.option_data.phase3_option;

    /* フィルタの設定 */
    wfc->iwnn.option_data.phase1_filter = NULL;
    wfc->iwnn.option_data.phase1_option = NULL;
    wfc->iwnn.option_data.phase2_filter = NULL;
    wfc->iwnn.option_data.phase2_option = NULL;
    wfc->iwnn.option_data.phase3_filter = NULL;
    wfc->iwnn.option_data.phase3_option = NULL;

    /* 入力文字列コピー */
    wfc_sys_nj_strcpy(tmp, wfc->input_stroke);

    while (process_len_cnt < wfc->input_stroke_len) {
        /* 取得する読み情報を格納するバッファの配列番号を設定 */
        buf_pos = seg_cnt;

        /* まだ解析されていない入力文字を指定 */
        wfc_sys_nj_strcpy(wfc->input_stroke, &wfc->input_stroke[process_len]);

        /* 分かち書き実行 */
        ret = wfc_split_word((WFC_UINT8 *)wfc, &process_len);
        if (ret < 0) {
            wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
            wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
            wfc->iwnn.option_data.phase2_filter = tmp_phase2_filter;
            wfc->iwnn.option_data.phase2_option = tmp_phase2_option;
            wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
            wfc->iwnn.option_data.phase3_option = tmp_phase3_option;
            return ret;
        }
        seg_cnt += ret;
        process_len_cnt += process_len;

        /* 読み文字列情報取得 */
        ret = wfc_i_get_mix_yomi_info(wfc, buf_pos);
        if (ret < 0) {
            wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter; /*NCH*/
            wfc->iwnn.option_data.phase1_option = tmp_phase1_option; /*NCH*/
            wfc->iwnn.option_data.phase2_filter = tmp_phase2_filter; /*NCH*/
            wfc->iwnn.option_data.phase2_option = tmp_phase2_option; /*NCH*/
            wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter; /*NCH*/
            wfc->iwnn.option_data.phase3_option = tmp_phase3_option; /*NCH*/
            return ret; /*NCH*/
        }
    }

    /* 入力文字列コピー */
    wfc_sys_nj_strcpy(wfc->input_stroke, tmp);

    /* 絞込検索条件設定 */
    if (wfc->relation != 0) {
        wfc->predict_info.ainfo.mode |= NJ_RELATION_ON;
    } else {
        wfc->predict_info.ainfo.mode &= ~NJ_RELATION_ON;
    }

    /* 動作モード設定 */
    wfc->mode = WFC_MODE_MIX_PREDICTION;

    /* フィルタリング関数の設定 */
    wfc->iwnn.option_data.phase1_filter = (NJ_VOID*)wfc_pred_mix_filter;
    wfc->iwnn.option_data.phase1_option = (NJ_VOID*)wfc;
    wfc->iwnn.option_data.phase2_filter = (NJ_VOID*)wfc_pred_mix_filter2;
    wfc->iwnn.option_data.phase2_option = (NJ_VOID*)wfc;

    while (m_area->stroke_cnt < WFC_MAX_MIX_STROKE_CNT) {
        /* 入力文字列初期化 */
        m_area->connect_stroke[m_area->stroke_cnt][0] = WFC_CHAR_NUL;

        /* 結合する読みのインデックス番号を設定 */
        if (m_area->stroke_cnt != 0) {
            for (change_seg = 0; change_seg < seg_cnt; change_seg++) {
                if (m_area->mix_yomi_index[change_seg] < m_area->mix_cand_cnt[change_seg] - 1) {
                    m_area->mix_yomi_index[change_seg]++;
                    break;
                } else {
                    m_area->mix_yomi_index[change_seg] = 0;
                }
            }
            if (change_seg >= seg_cnt) {
                /* 全ての組み合わせでの処理が終わった場合、ループを抜ける */
                break;
            }
        }

        /* 文字列情報結合 */
        stroke_len = 0;
        over_max_flg = 0;
        j = 0;
        for (phrase_cnt = 0; phrase_cnt < seg_cnt; phrase_cnt++) {
            /* 指定文節の読み候補構造体 */
            m_cand_info = &(m_area->mix_cand_info[m_area->mix_yomi_index[phrase_cnt]]);

            /* 次の文節を結合すると文字数が WFC_MAX_LEN を超える場合、連結をやめる */
            if ((stroke_len + m_cand_info->yomi_len[phrase_cnt]) > WFC_MAX_LEN) {
                over_max_flg = 1;
                break;
            }
            wfc_sys_nj_strcat(m_area->connect_stroke[m_area->stroke_cnt], m_cand_info->yomi[phrase_cnt]);
            stroke_len += m_cand_info->yomi_len[phrase_cnt];

            /* 結合読み文字列情報取得 */
            for (i = 0; i < m_cand_info->yomi_len[phrase_cnt]; i++) {
                m_area->connect_yomi_char_num[j] = m_cand_info->yomi_info[phrase_cnt].char_num[i];
                m_area->connect_yomi_change_flg[j] = m_cand_info->yomi_info[phrase_cnt].change_flg[i];
                j++;
            }
        }

        /* 読み文字数がオーバーする場合、次の読みに移る */
        if (over_max_flg == 1) {
            m_area->stroke_cnt++;
            continue;
        }

        /* 検索するための読み文字列の設定 */
        pstroke = m_area->connect_stroke[m_area->stroke_cnt];

        /* 検索開始 */
        while (pcand->candidate_cnt < s_cnt) {
            /* Engine API実行 */
            /* =>candidate[]に候補を取得する */
            ret = njx_analyze(&(wfc->iwnn),
                              &(wfc->active_dic_set_info->variant_option),
                              (NJ_CHAR*)pstroke,
                              &(pcand->candidate[pcand->candidate_cnt]),
                              &(wfc->predict_info.ainfo));
            if (ret < 0) {
                /* 異常 */
                wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
                wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
                wfc->iwnn.option_data.phase2_filter = tmp_phase2_filter;
                wfc->iwnn.option_data.phase2_option = tmp_phase2_option;
                wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
                wfc->iwnn.option_data.phase3_option = tmp_phase3_option;
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_ANALYZE);
            } else if (ret == 0) {
                /* 候補取得完了 */
                break;
            } else {
                wfc_sys_memset(cand_buf, 0x00, sizeof(cand_buf));
                ret = njx_get_candidate(&(wfc->iwnn),
                                        &(pcand->candidate[pcand->candidate_cnt]),
                                        cand_buf, sizeof(cand_buf));
                if (ret < 0) {
                    /* 異常 */
                    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
                    wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
                    wfc->iwnn.option_data.phase2_filter = tmp_phase2_filter;
                    wfc->iwnn.option_data.phase2_option = tmp_phase2_option;
                    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
                    wfc->iwnn.option_data.phase3_option = tmp_phase3_option;
                    return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
                }

                /* 同表記の候補が存在するか確認 */
                same_kouho_flg = 0;
                for (i = 0; i < cnt; i++) {
                    if (wfc_sys_nj_strcmp(&candidate[cand_pos[i]], cand_buf) == 0) {
                        same_kouho_flg = 1;
                        break;
                    }
                }

                /* 変換種別の取得 */
                functype = NJ_GET_RESULT_FUNC(pcand->candidate[pcand->candidate_cnt].operation_id);

                /* 同表記が存在し、変換種別が辞書検索の場合 */
                if ((functype == NJ_FUNC_SEARCH) && (same_kouho_flg == 1)) {
                    /* 優先する */
                    wfc_sys_memcpy(&(pcand->candidate[m_area->cand_index[i]]),
                                   &(pcand->candidate[pcand->candidate_cnt]), sizeof(NJ_RESULT));
                    m_area->seg_cnt[i] = 1;

                    pstroke = NULL;
                    continue;

                /* 連文節変換の場合 */
                } else if (functype == NJ_FUNC_CONVERT_MULTIPLE) {
                    /* 取得した候補の文節数の取得 */
                    seg_len = wfc->iwnn.environment.conv_buf.multiple_keep_len[0];

                    /* 文節のどこかに擬似候補がある場合、次の候補へ */
                    giji_flg = 0;
                    for (j = 0; j < seg_len; j++) {
                        if (NJ_GET_GIJI_BIT(wfc->iwnn.environment.conv_buf.multiple_keep[0][j].operation_id) == NJ_TYPE_GIJI_BIT) {
                            giji_flg = 1;
                            break;
                        }
                    }
                    if (giji_flg == 1) {
                        pstroke = NULL;
                        continue;
                    }

                    /* 候補リストのバッファからあふれる場合、次の候補へ */
                    if ((pcand->candidate_cnt + seg_len) > s_cnt) {
                        pstroke = NULL;
                        continue;
                    }

                    if (same_kouho_flg == 1) {
                        /* 同表記の候補が存在する場合、文節数が少ない方を優先する */
                        if (seg_len < m_area->seg_cnt[i]) {
                            wfc_sys_memcpy(&(pcand->candidate[m_area->cand_index[i]]),
                                           wfc->iwnn.environment.conv_buf.multiple_keep,
                                           (WFC_UINT32)(sizeof(NJ_RESULT) * seg_len));

                            for (j = 0; j < seg_len; j++) {
                                pcand->candidate[m_area->cand_index[i] + j].operation_id &= ~NJ_FUNC_CONVERT_MULTIPLE;
                                pcand->candidate[m_area->cand_index[i] + j].operation_id |= NJ_FUNC_ZENKOUHO;
                            }
                            m_area->seg_cnt[i] = seg_len;
                        }
                        pstroke = NULL;
                        continue;

                    } else {
                        /* 連文節変換結果をコピーし、オペレーションIDを変更する */
                        wfc_sys_memcpy(&(pcand->candidate[pcand->candidate_cnt]),
                                       wfc->iwnn.environment.conv_buf.multiple_keep,
                                       (WFC_UINT32)(sizeof(NJ_RESULT) * seg_len));
                        for (j = 0; j < seg_len; j++) {
                            pcand->candidate[pcand->candidate_cnt + j].operation_id &= ~NJ_FUNC_CONVERT_MULTIPLE;
                            pcand->candidate[pcand->candidate_cnt + j].operation_id |= NJ_FUNC_ZENKOUHO;
                        }
                        /* 候補のインデックス位置、処理結果数設定 */
                        m_area->cand_index[cnt] = pcand->candidate_cnt;
                        m_area->seg_cnt[cnt] = seg_len;
                        pcand->candidate_cnt += seg_len;
                    }

                } else {
                    if (same_kouho_flg == 1) {
                        pstroke = NULL;
                        continue;
                    }
                    /* 候補のインデックス位置設定 */
                    m_area->cand_index[cnt] = pcand->candidate_cnt;
                    pcand->candidate_cnt++;
                    m_area->seg_cnt[cnt] = 1;
                }

                /* 同表記確認用文字列設定 */
                if ((cand_pos[cnt] + ret) >= WFC_MAX_CANDIDATE * 2) {
                    break;
                } else {
                    wfc_sys_nj_strcpy(&candidate[cand_pos[cnt]], cand_buf);
                    cand_pos[cnt + 1] = cand_pos[cnt] + (ret + 1);
                }
            }
            /* 検索回数・候補数をインクリメント */
            cnt++;
            pstroke = NULL;
        }

        m_area->stroke_cnt++;
    }

    /* 候補が1つも取得できなかった場合、無変換候補を取得する */
    if (cnt == 0) {
        ret = njx_get_stroke_word(&(wfc->iwnn),
                                  (NJ_CHAR*)wfc->input_stroke,
                                  &(pcand->candidate[pcand->candidate_cnt]));
        if (ret < 0) {
            /* 異常 */
            wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
            wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
            wfc->iwnn.option_data.phase2_filter = tmp_phase2_filter;
            wfc->iwnn.option_data.phase2_option = tmp_phase2_option;
            wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
            wfc->iwnn.option_data.phase3_option = tmp_phase3_option;
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_STROKE_WORD);
        }
        if (ret > 0) {
            m_area->cand_index[0] = 0;
            m_area->seg_cnt[0] = 1;
            cnt++;
        }
    }

    wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
    wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
    wfc->iwnn.option_data.phase2_filter = tmp_phase2_filter;
    wfc->iwnn.option_data.phase2_option = tmp_phase2_option;
    wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
    wfc->iwnn.option_data.phase3_option = tmp_phase3_option;

    /* 候補数格納 */
    pcand->candidate_cnt = cnt;
    return cnt;
}


/**
 * @brief フィルタ初期化処理関数
 *
 * <b>処理内容</b>
 *  - フィルタを初期化する
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
extern WFC_INT16 wfc_com_hash_filter_init(WFC_CLASS *wfc) {

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 内部公開関数 wfc_sys_memset関数 */
    /* 指定されたメモリ領域に、指定した値を格納する */
    wfc_sys_memset(wfc->hash_entity, 0x00, sizeof(wfc->hash_entity));
    wfc_sys_memset(wfc->hash_string, 0x00, sizeof(wfc->hash_string));

    return 0;
}


/**
 * @brief フィルタ解放処理関数
 *
 * <b>処理内容</b>
 *  - フィルタ初期化処理関数を呼び出す
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
extern WFC_INT16 wfc_com_hash_filter_destroy(WFC_CLASS *wfc) {

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    /* 不正パラメータはエラーを返す */
    if (wfc == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    return wfc_com_hash_filter_init(wfc);
}


/**
 * @brief バイナリデータ読込関数
 *
 * <b>処理内容</b>
 *  - ファイルオープン処理を行う。
 *  - ファイル読込位置を末尾に設定する。
 *  - ファイルサイズを取得する。
 *  - ファイルサイズの領域を確保する。
 *  - ファイル読込位置を先頭に設定する。
 *  - ファイルの読込処理を行う。
 *
 * @param[in]     *wfc         WFC_CLASS領域のポインタ
 * @param[in]     *filename    ファイル名
 * @param[out]    **data       読込みデータ出力領域ポインタ
 *
 * @retval    >0     正常(ファイルサイズ)
 * @retval    <0     異常
 *
 */
extern WFC_INT32 wfc_com_read_binary(WFC_CLASS *wfc, WFC_UINT8 *filename, WFC_UINT8 **data) {
    WFC_FILE *fp;     /* ファイルポインタ                     */
    NJ_UINT8 *ptr;    /* バイナリデータ読込みバッファポインタ */
    NJ_INT32 size;    /* バイナリデータ読込みサイズ           */


    /* ファイルオープン */
    if (wfc_sys_fopen(&fp, filename, (WFC_UINT8*)"rb") == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_OPEN);
    }

    /* ファイル末尾位置設定 */
    if (wfc_sys_fseek(fp, 0L, WFC_SEEK_END) < 0) {
        wfc_sys_fclose(fp);
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_SEEK);
    }

    /* ファイルサイズ取得 */
    size = wfc_sys_ftell(fp);
    if (size < 0) {
        wfc_sys_fclose(fp);
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_SEEK);
    }

    /* ファイルサイズ分メモリ確保 */
    ptr = (NJ_UINT8 *)wfc_sys_malloc(size, wfc->func_allocator);
    if (ptr == NULL) {
        wfc_sys_fclose(fp);
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC);
    }

    /* ファイル先頭位置設定 */
    if (wfc_sys_fseek(fp, 0L, WFC_SEEK_SET) < 0) {
        wfc_sys_free(ptr, wfc->func_allocator);
        ptr = NULL;
        wfc_sys_fclose(fp);
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_SEEK);
    }

    /* ファイル読込 */
    if (wfc_sys_fread(ptr, sizeof(NJ_INT8), size, fp) != size) {
        wfc_sys_free(ptr, wfc->func_allocator);
        ptr = NULL;
        wfc_sys_fclose(fp);
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_READ);
    }

    /* ファイルクローズ */
    wfc_sys_fclose(fp);

    /* 領域設定 */
    *data = ptr;
    ptr = NULL;

    return size;
}


/**
 * @brief バイナリファイル書き込み関数
 *
 * <b>処理内容</b>
 *
 * @param[in]    *filename    ファイル名
 * @param[in]    *data        出力領域先頭ポインタ
 * @param[in]    size         出力サイズ
 * @param[in]    mkdir        フォルダ作成フラグ
 *                              WFC_SAVE_MKDIR_OFF : フォルダ作成無効
 *                              WFC_SAVE_MKDIR_ON  : フォルダ作成有効
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
extern WFC_INT16 wfc_com_write_binary(WFC_UINT8 *filename, WFC_UINT8 *data, WFC_UINT32 size, WFC_UINT8 mkdir) {
    WFC_FILE *fp;    /* ファイルポインタ */

    if (mkdir == WFC_SAVE_MKDIR_ON) {
        if (wfc_sys_mkdirs(filename) < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_MAKE_DIR);
        }
    }


    /* ファイルオープン */
    if (wfc_sys_fopen(&fp, filename, (WFC_UINT8*)"wb") == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_OPEN);
    }

    /* ファイル書き込み */
    if (size > WFC_INT32_MAX) {
        wfc_sys_fclose(fp); /*NCH*/
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_WRITE); /*NCH*/
    }
    if (wfc_sys_fwrite(data, size, 1, fp) < 0) {
        wfc_sys_fclose(fp);
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_WRITE);
    }

    /* ファイルクローズ */
    wfc_sys_fclose(fp);

    return 0;
}

/**
 * @brief 単語登録情報を内部の単語登録情報に変換する
 *
 * <b>処理内容</b>
 *  - WFC_WORD_INFOをNJ_WORD_INFOに変換する
 *
 * @param[in]     *wfc         WFC_CLASSのポインタ
 * @param[out]    *nj_info     NJ_WORD_INFO型のポインタ
 * @param[in]     *wfc_info    WFC_WORD_INFO型のポインタ
 *
 * @retval    0     成功
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
extern WFC_INT16 wfc_com_word_info_internal(WFC_CLASS *wfc_class, NJ_WORD_INFO *nj_info, WFC_WORD_INFO *wfc_info) {
    WFC_INT16 ret = 0;                                       /* 関数戻り値           */
    NJ_CHAR   yomi_buf[NJ_MAX_LEN + NJ_TERM_LEN];            /* 読み(内部文字コード) */
    NJ_CHAR   kouho_buf[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];    /* 候補(内部文字コード) */
    WFC_UINT8 yomi_tmp[WFC_MAX_BUFFER_SIZE];                 /* 読み(外部文字コード) */
    WFC_UINT8 kouho_tmp[WFC_MAX_RESULT_BUFFER_SIZE];         /* 候補(外部文字コード) */

    if (wfc_class->endian == WFC_CHAR_TYPE_UTF8) {
        /* 自立語を内部文字コードに変換し文字列長を格納 */
        wfc_sys_strncpy(yomi_tmp, wfc_info->yomi, wfc_info->stem.yomi_len);
        wfc_sys_strncpy(kouho_tmp, wfc_info->kouho, wfc_info->stem.kouho_len);
        yomi_tmp[wfc_info->stem.yomi_len] = 0x00;
        yomi_tmp[wfc_info->stem.yomi_len + 1] = 0x00;
        kouho_tmp[wfc_info->stem.kouho_len] = 0x00;
        kouho_tmp[wfc_info->stem.kouho_len + 1] = 0x00;
        ret = wfc_com_convert_internal(wfc_class, yomi_tmp, yomi_buf, sizeof(yomi_buf));
        if (ret < 0) {
            return ret;
        }
        ret = wfc_com_convert_internal(wfc_class, kouho_tmp, kouho_buf, sizeof(kouho_buf));
        if (ret < 0) {
            return ret;
        }
        nj_info->stem.yomi_len = wfc_sys_nj_strlen(yomi_buf);
        nj_info->stem.kouho_len = wfc_sys_nj_strlen(kouho_buf);

        /* 付属語を内部文字コードに変換し文字列長を格納 */
        wfc_sys_strncpy(yomi_tmp, wfc_info->yomi + wfc_info->stem.yomi_len, wfc_info->fzk.yomi_len);
        wfc_sys_strncpy(kouho_tmp, wfc_info->kouho + wfc_info->stem.kouho_len, wfc_info->fzk.kouho_len);
        yomi_tmp[wfc_info->fzk.yomi_len] = 0x00;
        yomi_tmp[wfc_info->fzk.yomi_len + 1] = 0x00;
        kouho_tmp[wfc_info->fzk.kouho_len] = 0x00;
        kouho_tmp[wfc_info->fzk.kouho_len + 1] = 0x00;
        ret = wfc_com_convert_internal(wfc_class, yomi_tmp, yomi_buf, sizeof(yomi_buf));
        if (ret < 0) {
            return ret;
        }
        ret = wfc_com_convert_internal(wfc_class, kouho_tmp, kouho_buf, sizeof(kouho_buf));
        if (ret < 0) {
            return ret;
        }
        nj_info->fzk.yomi_len = wfc_sys_nj_strlen(yomi_buf);
        nj_info->fzk.kouho_len = wfc_sys_nj_strlen(kouho_buf);

    } else {
        /* 自立語と付属語の文字列長をコピー */
        nj_info->stem.yomi_len = wfc_info->stem.yomi_len;
        nj_info->stem.kouho_len = wfc_info->stem.kouho_len;
        nj_info->fzk.yomi_len = wfc_info->fzk.yomi_len;
        nj_info->fzk.kouho_len = wfc_info->fzk.kouho_len;
    }

    /* 読み、候補、付加情報文字列を内部文字コードに変換し格納 */
    ret = wfc_com_convert_internal(wfc_class, wfc_info->yomi, nj_info->yomi, sizeof(nj_info->yomi));
    if (ret < 0) {
        return ret;
    }
    ret = wfc_com_convert_internal(wfc_class, wfc_info->kouho, nj_info->kouho, sizeof(nj_info->kouho));
    if (ret < 0) {
        return ret;
    }
    ret = wfc_com_convert_internal(wfc_class, wfc_info->additional, nj_info->additional, sizeof(nj_info->additional));
    if (ret < 0) {
        return ret;
    }

    /* その他の各要素をコピー */
    nj_info->hinsi_group = wfc_info->hinsi_group;
    nj_info->stem.hinsi  = wfc_info->stem.hinsi;
    wfc_sys_memcpy(nj_info->stem.attr, wfc_info->stem.attr, sizeof(nj_info->stem.attr));
    nj_info->stem.freq   = wfc_info->stem.freq;
    nj_info->fzk.hinsi   = wfc_info->fzk.hinsi;
    nj_info->fzk.freq    = wfc_info->fzk.freq;
    nj_info->connect     = wfc_info->connect;

    return 0;
}

/**
 * @brief 内部の単語登録情報を単語登録情報に変換する
 *
 * <b>処理内容</b>
 *  - NJ_WORD_INFOをWFC_WORD_INFOに変換する
 *
 * @param[in]     *wfc         WFC_CLASSのポインタ
 * @param[in]     *nj_info     NJ_WORD_INFO型のポインタ
 * @param[out]    *wfc_info    WFC_WORD_INFO型のポインタ
 *
 * @retval    0     成功
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
extern WFC_INT16 wfc_com_word_info_external(WFC_CLASS *wfc_class, NJ_WORD_INFO *nj_info, WFC_WORD_INFO *wfc_info) {
    WFC_INT16 ret = 0;                                       /* 関数戻り値           */
    NJ_CHAR   yomi_tmp[NJ_MAX_LEN + NJ_TERM_LEN];            /* 読み(内部文字コード) */
    NJ_CHAR   kouho_tmp[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];    /* 候補(内部文字コード) */
    WFC_UINT8 yomi_buf[WFC_MAX_BUFFER_SIZE];                 /* 読み(外部文字コード) */
    WFC_UINT8 kouho_buf[WFC_MAX_RESULT_BUFFER_SIZE];         /* 候補(外部文字コード) */

    if (wfc_class->endian == WFC_CHAR_TYPE_UTF8) {
        /* 自立語を外部文字コードに変換し文字列長を格納 */
        wfc_sys_nj_strncpy(yomi_tmp, nj_info->yomi, nj_info->stem.yomi_len);
        wfc_sys_nj_strncpy(kouho_tmp, nj_info->kouho, nj_info->stem.kouho_len);
        yomi_tmp[nj_info->stem.yomi_len] = 0x0000;
        kouho_tmp[nj_info->stem.kouho_len] = 0x0000;
        ret = wfc_com_convert_external(wfc_class, yomi_tmp, yomi_buf, sizeof(yomi_buf), WFC_CAPITALIZE_OFF);
        if (ret < 0) {
            return ret;
        }
        ret = wfc_com_convert_external(wfc_class, kouho_tmp, kouho_buf, sizeof(kouho_buf), WFC_CAPITALIZE_ON);
        if (ret < 0) {
            return ret;
        }
        wfc_info->stem.yomi_len = (WFC_UINT16)wfc_sys_strlen(yomi_buf);
        wfc_info->stem.kouho_len = (WFC_UINT16)wfc_sys_strlen(kouho_buf);

        /* 付属語を外部文字コードに変換し文字列長を格納 */
        wfc_sys_nj_strncpy(yomi_tmp, nj_info->yomi + nj_info->stem.yomi_len, nj_info->fzk.yomi_len);
        wfc_sys_nj_strncpy(kouho_tmp, nj_info->kouho + nj_info->stem.kouho_len, nj_info->fzk.kouho_len);
        yomi_tmp[nj_info->fzk.yomi_len] = 0x0000;
        kouho_tmp[nj_info->fzk.kouho_len] = 0x0000;
        ret = wfc_com_convert_external(wfc_class, yomi_tmp, yomi_buf, sizeof(yomi_buf), WFC_CAPITALIZE_OFF);
        if (ret < 0) {
            return ret;
        }
        ret = wfc_com_convert_external(wfc_class, kouho_tmp, kouho_buf, sizeof(kouho_buf), WFC_CAPITALIZE_ON);
        if (ret < 0) {
            return ret;
        }
        wfc_info->fzk.yomi_len = (WFC_UINT16)wfc_sys_strlen(yomi_buf);
        wfc_info->fzk.kouho_len = (WFC_UINT16)wfc_sys_strlen(kouho_buf);

    } else {
        /* 自立語と付属語の文字列長をコピー */
        wfc_info->stem.yomi_len = nj_info->stem.yomi_len;
        wfc_info->stem.kouho_len = nj_info->stem.kouho_len;
        wfc_info->fzk.yomi_len = nj_info->fzk.yomi_len;
        wfc_info->fzk.kouho_len = nj_info->fzk.kouho_len;
    }

    /* 読み、候補、付加情報文字列を外部文字コードに変換し格納 */
    ret = wfc_com_convert_external(wfc_class, nj_info->yomi, wfc_info->yomi, sizeof(wfc_info->yomi), WFC_CAPITALIZE_OFF);
    if (ret < 0) {
        return ret;
    }
    ret = wfc_com_convert_external(wfc_class, nj_info->kouho, wfc_info->kouho, sizeof(wfc_info->kouho), WFC_CAPITALIZE_ON);
    if (ret < 0) {
        return ret;
    }
    ret = wfc_com_convert_external(wfc_class, nj_info->additional, wfc_info->additional, sizeof(wfc_info->additional), WFC_CAPITALIZE_OFF);
    if (ret < 0) {
        return ret;
    }

    /* その他各要素をコピー */
    wfc_info->hinsi_group = nj_info->hinsi_group;
    wfc_info->stem.hinsi  = nj_info->stem.hinsi;
    wfc_sys_memcpy(wfc_info->stem.attr, nj_info->stem.attr, sizeof(wfc_info->stem.attr));
    wfc_info->stem.freq   = nj_info->stem.freq;
    wfc_info->fzk.hinsi   = nj_info->fzk.hinsi;
    wfc_info->fzk.freq    = nj_info->fzk.freq;
    wfc_info->connect     = nj_info->connect;

    return 0;
}

/**
 * @brief 予測候補構造体初期化
 *
 * <b>処理内容</b>
 *  - 予測候補構造体を初期化する
 *
 * @param[in/out]    *cand_info    予測候補構造体
 *
 * @note
 *  - 
 */
extern WFC_VOID wfc_com_set_init_candidate(WFC_CAND *cand_info) {
    WFC_INT16 i;

    cand_info->candidate_cnt = 0;
    cand_info->segment_cnt   = 0;
    WFC_SET_INIT_CAND_ORDER_WORK_INFO(&cand_info->cand_order_info);

    for (i = 0; i < NJ_MAX_CANDIDATE; i++) {
        cand_info->parse_pattern[i] = WFC_PARSE_PATTERN_NONE;
        cand_info->cand_order_index[i] = WFC_CAND_ORDER_INDEX_NONE;
    }
}

/**
 * @brief 分割候補保存構造体初期化
 *
 * <b>処理内容</b>
 *  - 分割候補保存構造体を初期化する
 *
 * @param[in/out]    *parse_foption    分割フィルタオプション構造体
 *
 * @note
 *  -
 */
extern WFC_VOID wfc_com_set_init_separate_info(WFC_PARSE_FILTER_OPTION *parse_foption) {

    if (parse_foption == NULL) {
        return;
    }

    parse_foption->separate_info.previous_input[0] = WFC_CHAR_NUL;
    wfc_sys_memset(parse_foption->separate_info.cand_pos, 0x00, sizeof(parse_foption->separate_info.cand_pos));

    return;
}

/**
 * @brief スワイプ入力連携作業領域構造体初期化
 *
 * <b>処理内容</b>
 *  - スワイプ入力連携作業領域構造体を初期化する
 *
 * @param[in/out]    *swipe_area    スワイプ入力連携作業領域構造体構造体
 *
 * @note
 *  -
 */
extern WFC_VOID wfc_com_init_swipe_area(WFC_SWIPE_AREA *swipe_area) {

    if (swipe_area == NULL) {
        return; /*NCH*/
    }

    swipe_area->swipe_stroke_min_len = 0;
    swipe_area->swipe_stroke_max_len = 0;
    wfc_sys_memset(&(swipe_area->regexp), 0x00, sizeof(swipe_area->regexp));
    wfc_sys_memset(&(swipe_area->swipe_input_for_wfc), 0x00, sizeof(swipe_area->swipe_input_for_wfc));

    return;
}

/**
 * @brief 文字コード変換関数(UTF16->UTF8)
 *
 * @param[in]     *utf16    入力文字列(UTF-16)
 * @param[out]    *utf8     出力文字列(UTF-8)
 * @param[in]     endian    入力文字のエンディアン
 * @param[in]     size      出力文字列バッファサイズ
 *
 * @retval    >=0    出力バイト数
 * @retval    <0     異常
 *
 * @note
 *  - 入力文字列は、NULLターミネートされていること
 *
 */
extern WFC_INT32 wfc_com_utf16_to_utf8(WFC_UINT8 *utf16, WFC_UINT8 *utf8, WFC_UINT8 endian, WFC_UINT16 size) {
    WFC_UINT8  *ptr;
    WFC_UINT8  *ptr_tmp;
    WFC_INT32  ret = 0;
    WFC_UINT32 ucs4;
    WFC_INT32  loop_cnt, len;
    WFC_UINT16 utf16_saro;
    WFC_UINT8  utf8_tmp[4];
    WFC_UINT8  utf16BE_tmp[4];

    ptr = utf16;
    wfc_sys_memset(utf16BE_tmp, 0x00, sizeof(utf16BE_tmp));
    wfc_sys_memset(utf8_tmp,    0x00, sizeof(utf8_tmp));

    while (!((*ptr == 0x00) && (*(ptr+1) == 0x00))) {
        /* utf16LEの場合、上位と下位のオクテットを入れ替える */
        ptr_tmp = ptr;
        if (endian == 0xBE) {
            for (loop_cnt=0; loop_cnt < 4; loop_cnt++) {
                utf16BE_tmp[loop_cnt] = *ptr_tmp & 0xFF;
                ptr_tmp++;
            }
        } else if (endian == 0xBF) { /*NCH*/
            utf16BE_tmp[0] = 0x00; /*NCH*/
            for (loop_cnt = 0; loop_cnt < 4; loop_cnt++) { /*NCH*/
                if (loop_cnt == 0) { /*NCH*/
                    utf16BE_tmp[1] = *ptr_tmp & 0xFF; /*NCH*/
                } else if (loop_cnt == 1) { /*NCH*/
                    utf16BE_tmp[0] = *ptr_tmp & 0xFF; /*NCH*/
                } else if (loop_cnt == 2) { /*NCH*/
                    utf16BE_tmp[3] = *ptr_tmp & 0xFF; /*NCH*/
                } else { /*NCH*/
                    utf16BE_tmp[2] = *ptr_tmp & 0xFF; /*NCH*/
                }
                ptr_tmp++; /*NCH*/
            }
        }

        /* UTF16 -> UCS4 へ変換 */
        loop_cnt = 0;
        ucs4 = 0x00000000;
        if ((utf16BE_tmp[loop_cnt] >= 0xD8) && (utf16BE_tmp[loop_cnt] <= 0xDB)) {
            /* サロゲートペア時 */
            utf16_saro = 0x0000;
            utf16_saro = utf16_saro + utf16BE_tmp[loop_cnt];
            utf16_saro = utf16_saro << 8;
            loop_cnt++;
            utf16_saro = utf16_saro + utf16BE_tmp[loop_cnt];
            loop_cnt++;
            ucs4 = ucs4 + (utf16_saro & 0x03FF);
            ucs4 = ucs4 << 10;

            utf16_saro = 0x0000;
            utf16_saro = utf16_saro + utf16BE_tmp[loop_cnt];
            utf16_saro = utf16_saro << 8;
            loop_cnt++;
            utf16_saro = utf16_saro + utf16BE_tmp[loop_cnt];

            ucs4 = ucs4 + (utf16_saro & 0x03FF);
            ucs4 += 0x10000;
            ptr += 4;

        } else {
            ucs4 = ucs4 + utf16BE_tmp[loop_cnt];
            ucs4 = ucs4 << 8;
            loop_cnt++;
            ucs4 = ucs4 + utf16BE_tmp[loop_cnt];

            ptr += 2;

        }

        /* UCS4 -> UTF-8 へ変換 */
        /* 範囲チェックして、バイト数を算出し、それぞれUTF8へ変換する*/
        if (ucs4 <= 0x0000007F) {
            len = 1;
            if ((size - ret) <= len) {
                /* バッファオーバーフロー */
                return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
            }
            *utf8 = (WFC_UINT8)(ucs4 & 0x0000007F);
            utf8++;
            ret += len;

        } else if (ucs4 <= 0x000007FF) {
            len = 2;
            if ((size - ret) <= len) {
                /* バッファオーバーフロー */
                return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
            }
            for (loop_cnt = (len - 1); loop_cnt >= 0; loop_cnt--) {
                utf8_tmp[loop_cnt] = 0x00;
                if (loop_cnt == 0) {
                    /* UTF8 １バイト目の算出 */
                    utf8_tmp[loop_cnt] = (WFC_UINT8)(ucs4 & 0x0000001F);
                    utf8_tmp[loop_cnt] += 0xC0;
                } else {
                    /* UTF8 ２バイト目以降の処理 */
                    utf8_tmp[loop_cnt] = (WFC_UINT8)(ucs4 & 0x0000003F);
                    utf8_tmp[loop_cnt] += 0x80;
                    ucs4 = ucs4 >> 6;
                }
            }

            /* 作成したUTF8のコピー */
            for (loop_cnt = 0; loop_cnt < len; loop_cnt++) {
                *utf8 = utf8_tmp[loop_cnt];
                utf8++;
            }
            ret += len;

        } else if (ucs4 <= 0x0000FFFF) {
            len = 3;
            if ((size - ret) <= len) {
                /* バッファオーバーフロー */
                return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
            }
            for (loop_cnt = (len - 1); loop_cnt >= 0; loop_cnt--) {
                utf8_tmp[loop_cnt] = 0x00;
                if (loop_cnt == 0) {
                    /* UTF8 １バイト目の算出 */
                    utf8_tmp[loop_cnt] = (WFC_UINT8)(ucs4 & 0x0000000F);
                    utf8_tmp[loop_cnt] += 0xE0;
                } else {
                    /* UTF8 ２バイト目以降の処理 */
                    utf8_tmp[loop_cnt] = (WFC_UINT8)(ucs4 & 0x0000003F);
                    utf8_tmp[loop_cnt] += 0x80;
                    ucs4 = ucs4 >> 6;
                }
            }

            /* 作成したUTF8のコピー */
            for (loop_cnt = 0; loop_cnt < len; loop_cnt++) {
                *utf8 = utf8_tmp[loop_cnt];
                utf8++;
            }
            ret += len;

        } else if (ucs4 <= 0x001FFFFF) {
            len = 4;
            if ((size - ret) <= len) {
                /* バッファオーバーフロー */
                return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
            }
            for (loop_cnt = (len - 1); loop_cnt >= 0; loop_cnt--) {
                utf8_tmp[loop_cnt] = 0x00;
                if (loop_cnt == 0) {
                    /* UTF8 １バイト目の算出 */
                    utf8_tmp[loop_cnt] = (WFC_UINT8)(ucs4 & 0x00000007);
                    utf8_tmp[loop_cnt] += 0xF0;
                } else {
                    /* UTF8 ２バイト目以降の処理 */
                    utf8_tmp[loop_cnt] = (WFC_UINT8)(ucs4 & 0x0000003F);
                    utf8_tmp[loop_cnt] += 0x80;
                    ucs4 = ucs4 >> 6;
                }
            }

            /* 作成したUTF8のコピー */
            for (loop_cnt = 0; loop_cnt < len; loop_cnt++) {
                *utf8 = utf8_tmp[loop_cnt];
                utf8++;
            }
            ret += len;
        }
    }

    /* NULLターミネイト */
    *utf8 = 0x00;
    utf8++;

    return ret;
}


/**
 * @brief 文字コード変換関数(UTF8->UTF16)
 *
 * @param[in]     *utf8     入力文字列(UTF8)
 * @param[out]    *utf16    出力文字列(UTF16)
 * @param[in]     endian    出文字のエンディアン
 * @param[in]     size      出力文字列バッファサイズ
 *
 * @retval    >=0    出力バイト数
 * @retval    <0     異常
 *
 * @note
 *  - 入力文字列は、NULターミネートされていること
 *
 */
extern WFC_INT32 wfc_com_utf8_to_utf16(WFC_UINT8 *utf8, WFC_UINT8 *utf16, WFC_UINT8 endian, WFC_UINT16 size) {
    WFC_UINT8  *ptr;
    WFC_INT32  ret = 0;
    WFC_UINT32 ucs4;
    WFC_UINT32 utf16_tmp[4];
    WFC_UINT32 utf16_work;
    WFC_INT32  loop_cnt,len;

    ptr = utf8;
    wfc_sys_memset(utf16_tmp, 0x00, sizeof(utf16_tmp));

    while (*ptr != 0x00) {
        if ((size - ret) <= 2) {
            /* バッファオーバーフロー */
            return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
        }

        /* UTF8 -> UCS4 へ変換 */
        ucs4 = 0x00000000;

        if (/*(*ptr >= 0x00) && */(*ptr <= 0x7F)) {
            ucs4 = ucs4 + *ptr;
            if (endian == 0xBE) {
                /* BEの場合、1byte目は0 */
                *utf16 = 0x00;
                utf16++;
                /* 作成したUTF16のコピー */
                *utf16 = (WFC_UINT8)(ucs4 & 0x000000FF);
                utf16++;
            } else if (endian == 0xBF) { /*NCH*/
                /* LEの場合、作成したUTF16のコピー */
                *utf16 = (WFC_UINT8)(ucs4 & 0x000000FF); /*NCH*/
                utf16++; /*NCH*/
                /* 2byte目は0 */
                *utf16 = 0x00; /*NCH*/
                utf16++; /*NCH*/

            }
            ret += 2;
            ptr++;

        } else if ((*ptr >= 0xC2) && (*ptr <= 0xDF)) {
            len = 2;

            /* 各バイトの先頭ビットを外す */
            for (loop_cnt = 0; loop_cnt < len; loop_cnt++) {
                ucs4 = *ptr;
                if (loop_cnt == 0) {
                    /* 1byte目 */
                    utf16_tmp[loop_cnt] = ucs4 & 0x1F;
                } else {
                    /* 2byte目以降 */
                    utf16_tmp[loop_cnt] = ucs4 & 0x3F;
                }
                ptr++;
            }

            /* 作成したビットパターンの連結 */
            utf16_work = 0x0000;
            for (loop_cnt = 0 ; loop_cnt < len ; loop_cnt++) {
                utf16_work += utf16_tmp[loop_cnt];
                if (loop_cnt == 0) {
                    utf16_work = utf16_work << 6 ;
                }
            }
            /* 作成したUTF16のコピー */
            if (endian == 0xBE) {
                for (loop_cnt = (len-1) ; loop_cnt >= 0; loop_cnt--) {
                    if (loop_cnt != 0) {
                        *utf16 = (WFC_UINT8)((utf16_work >> 8) & 0xFF);
                    } else {
                        *utf16 = (WFC_UINT8)(utf16_work & 0x00FF);
                    }
                    utf16++;
                }
            } else if (endian == 0xBF) { /*NCH*/
                for (loop_cnt = (len-1) ; loop_cnt >= 0; loop_cnt--) { /*NCH*/
                    if (loop_cnt == 0) { /*NCH*/
                        *utf16 = (WFC_UINT8)((utf16_work >> 8) & 0xFF); /*NCH*/
                    } else {
                        *utf16 = (WFC_UINT8)(utf16_work & 0x00FF); /*NCH*/
                    }
                    utf16++; /*NCH*/
                }
            }
            ret += 2;

        } else if ((*ptr >= 0xE0) && (*ptr <= 0xEF)) {
            len = 3;

            /* 各バイトの先頭ビットを外す */
            for (loop_cnt = 0; loop_cnt < len; loop_cnt++) {
                ucs4 = *ptr;
                if (loop_cnt == 0) {
                    /* 1byte目 */
                    utf16_tmp[loop_cnt] = ucs4 & 0x0F;
                } else {
                    /* 2byte目以降 */
                    utf16_tmp[loop_cnt] = ucs4 & 0x3F;
                }
                ptr++;
            }
            /* 作成したビットパターンの連結 */
            utf16_work = 0x0000;
            for (loop_cnt = 0 ; loop_cnt < len ; loop_cnt++) {
                if (loop_cnt == 0) {
                    utf16_work += utf16_tmp[loop_cnt] << 12 ;
                } else if (loop_cnt == 1) {
                    utf16_work += (utf16_tmp[loop_cnt] & 0x3F) << 6;
                } else {
                    utf16_work += (utf16_tmp[loop_cnt] & 0x3F);
                }
            }
            /* 作成したUTF16のコピー */
            if (endian == 0xBE) {
                for (loop_cnt = (len-2) ; loop_cnt >= 0; loop_cnt--) {
                    if (loop_cnt != 0) {
                        *utf16 = (WFC_UINT8)((utf16_work >> 8) & 0xFF);
                    } else {
                        *utf16 = (WFC_UINT8)(utf16_work & 0x00FF);
                    }
                    utf16++;
                }
            } else if (endian == 0xBF) { /*NCH*/
                for (loop_cnt = (len-2) ; loop_cnt >= 0; loop_cnt--) { /*NCH*/
                    if (loop_cnt == 0) { /*NCH*/
                        *utf16 = (WFC_UINT8)((utf16_work >> 8) & 0xFF); /*NCH*/
                    } else {
                        *utf16 = (WFC_UINT8)(utf16_work & 0x00FF); /*NCH*/
                    }
                    utf16++; /*NCH*/
                }

            }
            ret += 2;

        } else if ((*ptr >= 0xF0) && (*ptr <= 0xF4)) {
            if ((size - ret) <= 4) {
                /* バッファオーバーフロー */
                return WFC_SET_ERR_CODE(WFC_ERR_BUFFER_NOT_ENOUGH);
            }
            len = 4;

            /* 各バイトの先頭ビットを外す */
            for (loop_cnt = 0; loop_cnt < len; loop_cnt++) {
                ucs4 = *ptr;
                if (loop_cnt == 0) {
                    /* 1byte目 */
                    utf16_tmp[loop_cnt] = ucs4 & 0x07;
                } else {
                    /* 2byte目以降 */
                    utf16_tmp[loop_cnt] = ucs4 & 0x3F;
                }
                ptr++;
            }
            /* 作成したビットパターンの連結 */
            utf16_work = 0x0000;
            for (loop_cnt = 0 ; loop_cnt < len ; loop_cnt++) {
                if (loop_cnt == 0) {
                    utf16_tmp[loop_cnt] = utf16_tmp[loop_cnt] << 18 ;
                } else if (loop_cnt == 1) {
                    utf16_tmp[loop_cnt] = utf16_tmp[loop_cnt] << 12 ;
                } else if (loop_cnt == 2) {
                    utf16_tmp[loop_cnt] = utf16_tmp[loop_cnt] <<  6 ;
                }
                utf16_work += utf16_tmp[loop_cnt];
            }
            /* UCS4からUTF16に変換 サロゲートペア*/
            ucs4 = utf16_work - 0x10000;
            /* 上位ビット */
            utf16_work = ucs4 & 0x000FFC00;
            utf16_work = utf16_work << 6;
            utf16_work += 0xD8000000;
            /* 下位ビット */
            utf16_work +=  (ucs4 & 0x000003FF);
            utf16_work = utf16_work + 0x0000DC00;

            /* 作成したUTF16のコピー */
            if (endian == 0xBE) {
                for (loop_cnt = 0 ; loop_cnt < len; loop_cnt++) {
                    if (loop_cnt == 0) {
                        utf16_tmp[loop_cnt] = utf16_work & 0xFF000000;
                        utf16_tmp[loop_cnt] = utf16_tmp[loop_cnt] >> 24;
                    } else if (loop_cnt == 1) {
                        utf16_tmp[loop_cnt] = utf16_work & 0x00FF0000;
                        utf16_tmp[loop_cnt] = utf16_tmp[loop_cnt] >> 16;
                    } else if (loop_cnt == 2) {
                        utf16_tmp[loop_cnt] = utf16_work & 0x0000FF00;
                        utf16_tmp[loop_cnt] = utf16_tmp[loop_cnt] >> 8;
                    } else {
                        utf16_tmp[loop_cnt] = utf16_work & 0x000000FF;
                    }
                }
            } else if (endian == 0xBF) { /*NCH*/
                for (loop_cnt = 0 ; loop_cnt < len; loop_cnt++) { /*NCH*/
                    if (loop_cnt == 0) { /*NCH*/
                        utf16_tmp[1] = utf16_work & 0xFF000000; /*NCH*/
                        utf16_tmp[1] = utf16_tmp[1] >> 24; /*NCH*/
                    } else if (loop_cnt == 1) { /*NCH*/
                        utf16_tmp[0] = utf16_work & 0x00FF0000; /*NCH*/
                        utf16_tmp[0] = utf16_tmp[0] >> 16; /*NCH*/
                    } else if (loop_cnt == 2) { /*NCH*/
                        utf16_tmp[3] = utf16_work & 0x0000FF00; /*NCH*/
                        utf16_tmp[3] = utf16_tmp[3] >> 8; /*NCH*/
                    } else { /*NCH*/
                        utf16_tmp[2] = utf16_work & 0x000000FF; /*NCH*/
                    }
                }

            }

            /* 作成したUTF16のコピー */
            for (loop_cnt = 0; loop_cnt < len; loop_cnt++) {
                *utf16 = (WFC_UINT8)(utf16_tmp[loop_cnt]);
                utf16++;
            }
            ret += 4;
        } else {
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INPUT);
        }
    }

    /* NULLターミネイト */
    *utf16 = 0x00;
    utf16++;
    *utf16 = 0x00;
    utf16++;

    return ret;
}


/**
 * @brief 指定位置の文字数/内部配列数を変換する
 *
 * @param[in,out]    *wfc          Frameworkクラス構造体
 * @param[in]        pos           文字数/内部配列数
 * @param[in]        mode          指定位置文字数・配列数変換モード
 *                                  WFC_TO_INTERNAL_POS   : 文字数→内部配列数
 *                                  WFC_FROM_INTERNAL_POS : 文字数←内部配列数
 *
 * @retval    >=0    文字数/内部配列数
 *
 * @attention
 *  - 入力文字列は、NULLターミネートされていること
 *
 * @note
 *  - 
 *
 */
extern WFC_INT16 wfc_com_calc_pos(WFC_CLASS *wfc, WFC_INT16 pos, WFC_UINT8 mode) {
    WFC_UINT8 str_cnt;    /* ループ用カウンタ     */
    WFC_UINT8 tmp_pos;    /* 位置計算用 */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/
    if (pos == 0) {
        /* 指定が無い場合は、位置を0に設定する */
        return 0;
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    tmp_pos = 0;
    str_cnt = 0;

    /* NULL or 指定位置までの有効配列数をカウントして値を返す */
    while (wfc->input_stroke[str_cnt] != WFC_CHAR_NUL) {
        if (WFC_CHAR_LEN(&(wfc->input_stroke[str_cnt])) == 1) {
            str_cnt++;
            tmp_pos++;
        } else {
            str_cnt+=2;
            tmp_pos++;
        }
        if (((mode == WFC_TO_INTERNAL_POS) && (tmp_pos == pos)) ||
            ((mode == WFC_FROM_INTERNAL_POS) && (str_cnt == pos))) {
            /* 指定位置に達したため、終了 */
            break;
        }
    }

    if (mode == WFC_TO_INTERNAL_POS) {
        /* 文字数を内部配列数へ変換 */
        return str_cnt;
    } else {
        /* 内部配列数を文字数へ変換 */
        return tmp_pos;
    }
}

/**
 * @brief 小文字大文字変換処理
 *
 * <b>処理内容</b>
 *
 * @param[in]     caps         キャピタライズ判定 (大文字小文字制御)
 * @param[in]     caps_2nd_idx キャピタライズ判定：2文節目
 * @param[in]     *letterset   大文字小文字セット
 * @param[in]     *pSrc        変換元文字列
 * @param[out]    *pDst        変換先文字列
 * @param[in]     src_len      変換元文字列長
 *
 * @retval  変換文字列長
 */
extern WFC_INT32 wfc_com_to_upper(WFC_UINT8 caps, WFC_UINT8 caps_2nd_idx, WFC_NJ_LETTERSET *letterset, WFC_UINT8 *pSrc, WFC_UINT8 *pDst, WFC_INT16 src_len) {
    WFC_CHAR *dst;
    WFC_CHAR *src;
    WFC_INT32 i;
    WFC_INT32 lop;
    WFC_UINT8 chkflg = 0;        /* キャピタライズ有無の判定 */
    WFC_UINT8 chkflg_2nd = 0;    /* 2文節目のキャピタライズ判定 */

    src = (WFC_CHAR *)pSrc;
    dst = (WFC_CHAR *)pDst;

    if ((caps & WFC_STRING_UPPER_MASK) == WFC_STRING_UPPER_NONE) {
        for (i = 0; i < src_len; i++) {
            *dst++ = *src++;
        }
        *dst++ = WFC_CHAR_NUL;

    } else {
        for (i = 0; i < src_len; i++) {
            if ((caps & WFC_STRING_UPPER_MASK) == WFC_STRING_UPPER_TOP) {
                if (i > 0) {
                    if (caps_2nd_idx == 0) {
                        /* 先頭文字のみキャピタライズを実施 */
                        *dst++ = *src++;
                        continue;
                    } else if (caps_2nd_idx == i) {
                        if (*src == NJ_SMP_TARGET_SYMBOL_SPACE) {
                            /* 2文節目のキャピタライズ箇所がスペースであることを確認し、次の文字のキャピタライズ処理を行う */
                            chkflg_2nd = 1;
                            *dst++ = *src++;
                            continue;
                        }
                    } else if (chkflg_2nd == 0) {
                        /* 2文節目のキャピタライズなしの場合、そのまま文字列をコピー */
                        *dst++ = *src++;
                        continue;
                    }
                }
            }

            for (lop = 0; lop < letterset->letterset_count; lop++) {
                if (*src == *(letterset->lower[lop])) {
                    chkflg = 1;
                    break;
                }
            }
            if (chkflg) {
                *dst = *(letterset->upper[lop]);
                chkflg = 0;
            } else {
                *dst = *src;
            }
            if (chkflg_2nd) {
                /* 2文節目のキャピタライズ処理終了 */
                chkflg_2nd = 0;
            }
            dst++;
            src++;
        }
        *dst++ = WFC_CHAR_NUL;
    }

    return i;
}

/**
 * @brief 大文字小文字変換処理
 *
 * <b>処理内容</b>
 *
 * @param[in]     *letterset 大文字小文字セット
 * @param[in]     *pSrc      変換元文字列
 * @param[out]    *pDst      変換先文字列
 * @param[in]     src_len    変換元文字列長
 *
 * @retval  変換文字列長
 */
extern WFC_INT32 wfc_com_to_lower(WFC_NJ_LETTERSET *letterset, WFC_UINT8 *pSrc, WFC_UINT8 *pDst, WFC_INT16 src_len) {
    WFC_CHAR *dst;
    WFC_CHAR *src;
    WFC_INT32 i;
    WFC_INT32 lop;
    WFC_UINT8 chkflg = 0;

    src = (WFC_CHAR *)pSrc;
    dst = (WFC_CHAR *)pDst;

    for (i = 0; i < src_len; i++) {
        for (lop = 0; lop < letterset->letterset_count; lop++) {
            if (*src == *(letterset->upper[lop])) {
                chkflg = 1;
                break;
            }
        }
        if (chkflg) {
            *dst = *(letterset->lower[lop]);
            chkflg = 0;
        } else {
            *dst = *src;
        }
        dst++;
        src++;
    }
    *dst++ = WFC_CHAR_NUL;

    return i;
}

/****************************************************************************/
/*                            内部関数                                      */
/****************************************************************************/
/**
 * @brief WFCワーク領域サイズ取得関数
 *
 * <b>処理内容</b>
 *  - WFC_CLASS構造体のメモリサイズを取得する。
 *
 * @retval    メモリサイズ
 *
 */
static WFC_UINT32 wfc_i_get_init_size(WFC_VOID) {
    return sizeof(WFC_CLASS);
}


/**
 * @brief 初期化関数
 *
 * <b>処理内容</b>
 *  - WFC_CLASS領域を初期化する。
 *  - メモリ管理領域の確保。
 *  - 入出力エンディアン(endian)の保存。
 *  - 辞書セット設定の初期化。
 *  - iWnnエンジンオプション設定を行う。
 *  - 重複候補削除用フィルタの初期化。
 *  - 予測検索条件を初期化する。
 *  - iWnnエンジンを初期化する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        endian        入出力エンディアン
 *                                   WFC_CHAR_TYPE_UTF16LE: UTF-16LE
 *                                   WFC_CHAR_TYPE_UTF16BE: UTF-16BE
 *                                   WFC_CHAR_TYPE_UTF8   : UTF-8
 *
 * @retval    >=0    正常
 * @retval    <0     異常
 *
 * @note
 *  - 辞書のマウント領域は、初期化時に確保する。
 *    確保した領域は終了時に必ず解放すること。
 *
 */
static WFC_INT16 wfc_i_initialize(WFC_UINT8 *wfc_class, WFC_UINT8 endian) {
    WFC_CLASS *wfc;                   /* WFC_CLASS領域     */
    WFC_INT16 ret;                    /* Engine API 戻り値 */
    WFC_UINT8 dicset_cnt, dic_cnt;    /* ループ処理用      */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    wfc = (WFC_CLASS *)wfc_class;

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* WFC_CLASS領域 初期化 */
    wfc_sys_memset(wfc, 0x00, wfc_i_get_init_size());

    /* 使用エンディアン 保存 */
    wfc->endian = endian;

    /* ルートパスを初期化 */
    wfc_set_dic_root_path(wfc_class, (WFC_UINT8*)"", (WFC_UINT8*)"");

    /* 辞書セット設定 初期化 */
    wfc->dic_set_num = WFC_DIC_SET_TYPE_NONE;
    for (dicset_cnt = 0; dicset_cnt < WFC_DIC_SET_USE_MAX; dicset_cnt++) {
        wfc->dic_set_info[dicset_cnt].dic_set_num = WFC_DIC_SET_TYPE_NONE;
        wfc->dic_set_info[dicset_cnt].user_dic_idx = -1;
        wfc->dic_set_info[dicset_cnt].learn_dic_idx = -1;
        wfc->dic_set_info[dicset_cnt].learn_dic_uniq_idx = -1;
        wfc->dic_set_info[dicset_cnt].gijidic_idx = -1;

        for (dic_cnt = 0; dic_cnt < NJ_MAX_DIC; dic_cnt++) {
            wfc->dic_set_info[dicset_cnt].extarea_type[dic_cnt] = 0;
        }
    }

    /* iWnnエンジンオプション 設定 */
    wfc->option.autoconv_cnt = WFC_OPTION_RENBUN;
    wfc->option.phase3_filter = NULL;
    wfc->option.phase3_option = (WFC_VOID *)wfc;
    wfc->option.phase2_filter = NULL;
    wfc->option.phase2_option = (WFC_VOID *)wfc;
    wfc->option.phase1_filter = NULL;
    wfc->option.phase1_option = (WFC_VOID *)wfc;
    wfc->option.ext_mode = NJ_OPT_FORECAST_COMPOUND_WORD;
    wfc->option.aip_work = NULL;
    wfc->option.conjugation_data = NULL;
    wfc->option.pcp_work = NULL;
    wfc->option.fep_work = NULL;
    wfc->option.category_connection_data = NULL;

    /* 内部関数 フィルタ初期化処理関数 */
    /* 重複候補削除用ハッシュを初期化する */
    wfc_com_hash_filter_init(wfc);

    /* 予測検索条件 初期化/設定 */
    WFC_SET_INIT_PREDICT(&(wfc->predict_info));

    /* Engine API 初期化API */
    /* iWnnの変数を初期化する */
    ret = (WFC_INT16)njx_init(&(wfc->iwnn), &(wfc->option));

    /* iWnn取得情報モード デフォルト設定 */
    wfc->iwnn.info_option_id = WFC_INFO_OP_NORMAL;
    return ret;
}


/**
 * @brief 擬似候補学習判定関数
 *
 * <b>処理内容</b>
 *  - 擬似候補の学習対象／学習対象外を判定する。
 *
 * @param[in,out]    *wfc       Frameworkクラス構造体
 * @param[in]        *result    処理結果構造体
 * @param[out]       *learn     学習判定(0:学習対象外, 1:学習対象)
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
static WFC_INT16 wfc_i_check_learn_giji(WFC_CLASS *wfc, NJ_RESULT *result, WFC_UINT16 *learn) {
    WFC_INT16 ret;          /* 戻り値用           */
    WFC_UINT8 stem_type;    /* 自立語文字種取得用 */
    WFC_UINT8 fzk_type;     /* 付属語文字種取得用 */

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (result == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_RESULT); /*NCH*/
    }
    if (learn == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_LEARN); /*NCH*/
    }

    /*******************************/
    /*  Implementation             */
    /*******************************/
    /* 擬似候補判定が必要な場合 */
    if ((!WFC_IS_EXT_SEARCH_CANDIDATE(result)) &&
         WFC_IS_GIJI_CANDIDATE(result)) {

        /* Engine API 文字種取得API */
        /* 指定された処理結果の文字種を、自立語／付属語ごとに識別 */
        ret = (WFC_INT16)njx_get_char_type(&(wfc->iwnn), result, &stem_type, &fzk_type);
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CHAR_TYPE);
        }

        /* 学習対象の判定 */
        if ((stem_type != NJ_TYPE_HIRAGANA) &&
            (stem_type != NJ_TYPE_KATAKANA) &&
            (stem_type != NJ_TYPE_HANKATA)) {
            /* 学習対象外 */
            *learn = 0;
        } else {
            /* 学習対象 [ひらがな]or[カタカナ] */
            *learn = 1;
        }

    } else {
        /* 擬似候補以外 */
        *learn = 1;
    }

    return 0;
}


/**
 * @brief 候補学習関数
 *
 * <b>処理内容</b>
 *  - 候補取得タイプが候補リストの場合、候補リスト情報から学習処理を行う。
 *  - 候補取得タイプが文節の場合、文節情報から学習処理を行う。
 *
 * @param[in,out]    *wfc        Frameworkクラス構造体
 * @param[in]        l_result    学習用処理結果
 * @param[in]        r_result    前確定情報用処理結果
 * @param[in]        idx         インデックス番号
 * @param[in]        type        候補取得タイプ
 *                                 WFC_STR_TYPE_CAND : 候補リスト
 *                                 WFC_STR_TYPE_SEG  : 文節
 * @param[in]        r_cnt       学習する処理結果数
 *
 * @retval    >=0    正常
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_select(WFC_CLASS *wfc, NJ_RESULT *l_result, NJ_RESULT *r_result, WFC_UINT16 idx, WFC_UINT16 type, WFC_UINT16 r_cnt) {
    WFC_CAND  *pcand = &(wfc->cand_info);   /* 予測候補領域             */
    WFC_INT16 ret = 0;                      /* Engine API 戻り値        */
    WFC_INT16 l_idx = 0;                    /* 学習用インデックス       */
    WFC_INT16 r_idx = 0;                    /* 前確定情報用インデックス */
    WFC_UINT8 i;                            /* ループカウンタ           */

    /**************************************/
    /*  Parameter Check & Initialization  */
    /**************************************/

    /*******************************/
    /*  Implementation             */
    /*******************************/
    if (type == WFC_STR_TYPE_SEG) {
        /* 文節 */
        l_idx = wfc->conv_info.fix_seg_cnt;
        r_idx = wfc->conv_info.fix_seg_cnt;
    } else if (wfc->mode == WFC_MODE_MIX_PREDICTION) {
        /* 予測変換モード<交ぜ書きモード> */
        l_idx = idx;
        r_idx = idx;

    }

    if (wfc->mode == WFC_MODE_EXT_CONVERSION) {
        /* Engine API 学習拡張API */
        ret = (WFC_INT16)njx_ext_conv_select(&(wfc->iwnn), l_result, r_result, wfc->connect_learn, wfc->connect_pre_cand, (NJ_EXT_CONV_INFO *)wfc->ext_conv_work);
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_EXT_CONV_SELECT);
        }

        if (l_result == NULL) {
            /* 候補を学習辞書に登録しないとき */
            wfc->connect_learn = WFC_CONNECT_OFF;
        } else {
            /* 候補を学習辞書に登録するとき */
            wfc->connect_learn = WFC_CONNECT_ON;
        }

        if (r_result == NULL) {
            /* 前確定情報を設定しないとき */
            wfc->connect_pre_cand = WFC_CONNECT_OFF; /*NCH*/
        } else {
            /* 前確定情報を設定するとき */
            wfc->connect_pre_cand = WFC_CONNECT_ON;
        }
    } else {
        /* Engine API 学習API */
        for (i = 0; i < r_cnt; i++) {
            if (i != 0) {
                if (type == 0) {
                    if (l_result != NULL) {
                        l_result = &pcand->candidate[l_idx + i];
                    }
                    r_result = &pcand->candidate[r_idx + i];
                } else {
                    if (l_result != NULL) {
                        l_result = &pcand->segment[l_idx + i];
                    }
                    r_result = &pcand->segment[r_idx + i];
                }
            }
            ret = (WFC_INT16)njx_select(&(wfc->iwnn), l_result, r_result, wfc->connect_learn, wfc->connect_pre_cand);
            if (ret < 0) {
                return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_SELECT);
            }

            if (l_result == NULL) {
                /* 候補を学習辞書に登録しないとき */
                wfc->connect_learn = WFC_CONNECT_OFF;
            } else {
                /* 候補を学習辞書に登録するとき */
                wfc->connect_learn = WFC_CONNECT_ON;
            }

            if (r_result == NULL) {
                /* 前確定情報を設定しないとき */
                wfc->connect_pre_cand = WFC_CONNECT_OFF; /*NCH*/
            } else {
                /* 前確定情報を設定するとき */
                wfc->connect_pre_cand = WFC_CONNECT_ON;
            }
        }
    }

    /* 繋がり検索を有効に設定 */
    wfc->relation = WFC_RELATION_ON;

    return ret;
}


/**
 * @brief 交ぜ書き読み文字列情報取得関数
 *
 * <b>処理内容</b>
 *  - 分かち書きされた各文節から、読み文字列の情報を取得する。
 *
 * @param[in,out]    *wfc       Frameworkクラス構造体
 * @param[in]        buf_pos    読み情報格納バッファ配列番号
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
static WFC_INT16 wfc_i_get_mix_yomi_info(WFC_CLASS *wfc, WFC_INT16 buf_pos) {
    WFC_MIX_AREA *m_area = wfc->mix_area;    /* 交ぜ書き領域ポインタ   */
    WFC_MIX_YOMI *m_yomi_info;               /* 読み情報構造体         */
    WFC_INT16    ret = 1;                    /* 戻り値用               */
    WFC_INT16    i, j, k;                    /* ループカウンタ         */
    WFC_INT16    phrase_cnt = 0;             /* 文節カウント用         */
    WFC_UINT16   cand_len;                   /* 候補文字列長           */
    WFC_UINT16   yomi_len;                   /* 読み文字列長           */
    WFC_UINT16   cand_tmp[WFC_MAX_RESULT_LEN + WFC_TERM_LEN];
                                             /* 候補(内部文字コード)   */
    WFC_UINT8    first_cand_flg = 1;         /* 確認用フラグ           */
    WFC_UINT8    input_cnt = 0;              /* 入力文字カウンタ       */
    WFC_UINT8    tmp = 0;                    /* 入力文字カウンタ保持用 */
    WFC_UINT8    stroke[WFC_MAX_BUFFER_SIZE];
                                             /* 読み(外部文字コード)   */
    WFC_UINT8    candidate[WFC_MAX_RESULT_BUFFER_SIZE];
                                             /* 候補(外部文字コード)   */
    WFC_UINT8    kana_flg;                   /* ひらがなフラグ         */
    WFC_UINT8    yomi_cnt;                   /* 読み文字列カウンタ     */
    WFC_UINT8    kanji_cnt;                  /* 漢字文字数カウンタ     */

    /* 読み文字列情報取得 */
    for (phrase_cnt = 0; phrase_cnt < wfc->cand_info.segment_cnt; phrase_cnt++) {
        first_cand_flg = 1;
        tmp = input_cnt;
        for (i = 0; (i < WFC_MAX_MIX_CAND_CNT) && (ret != 0); i++) {
            /* 読み情報構造体 */
            m_yomi_info = &m_area->mix_cand_info[i].yomi_info[buf_pos + phrase_cnt];

            /* 形態素解析情報取得 */
            ret = wfc_get_morpheme_info((WFC_UINT8 *)wfc, phrase_cnt, first_cand_flg,
                                        candidate, sizeof(candidate), stroke, sizeof(stroke), NULL, 0, NULL);
            if (ret < 0) {
                return ret; /*NCH*/

            } else if (ret == 0) {
                if (first_cand_flg) {
                    input_cnt = tmp; /*NCH*/
                    wfc_com_convert_internal(wfc, candidate, /*NCH*/
                                             m_area->mix_cand_info[i].yomi[buf_pos + phrase_cnt], /*NCH*/
                                             sizeof(m_area->mix_cand_info[i].yomi[buf_pos + phrase_cnt]));
                    yomi_len = wfc_sys_nj_strlen(m_area->mix_cand_info[i].yomi[buf_pos + phrase_cnt]); /*NCH*/

                    /* 読み文字列の情報を格納 */
                    for (j = 0; j < yomi_len; j++) { /*NCH*/
                        m_yomi_info->char_num[j] = input_cnt++; /*NCH*/
                        m_yomi_info->change_flg[j] = 0; /*NCH*/
                    }
                } else {
                    ret = 1;
                    break;
                }

            } else {
                /* 初期化 */
                input_cnt = tmp;
                yomi_cnt = 0;
                kanji_cnt = 0;
                wfc_sys_memset(cand_tmp, 0x00, sizeof(cand_tmp));

                wfc_com_convert_internal(wfc, stroke,
                                         m_area->mix_cand_info[i].yomi[buf_pos + phrase_cnt],
                                         sizeof(m_area->mix_cand_info[i].yomi[buf_pos + phrase_cnt]));
                wfc_com_convert_internal(wfc, candidate, cand_tmp, sizeof(cand_tmp));
                yomi_len = wfc_sys_nj_strlen(m_area->mix_cand_info[i].yomi[buf_pos + phrase_cnt]);
                cand_len = wfc_sys_nj_strlen(cand_tmp);

                /* 読み文字列の情報を格納 */
                for (j = 0; j < cand_len; j++) {
                    kana_flg = 0;
                    if (WFC_CHAR_HIRA(&cand_tmp[j])) {
                        kana_flg = 1;
                    }
                    if (kana_flg == 1) {
                        /* ひらがなの場合、直前の文字がひらがな以外であれば */
                        /* 情報を格納してから処理を行う                     */
                        if (kanji_cnt > 0) {
                            for (k = 0; k < (yomi_len - (cand_len - kanji_cnt)); k++) {
                                if (k == 0) {
                                    m_yomi_info->char_num[yomi_cnt] = input_cnt;
                                } else if (k == yomi_len - (cand_len - kanji_cnt) - 1) {
                                    m_yomi_info->char_num[yomi_cnt] = input_cnt + (kanji_cnt - 1);
                                } else {
                                    m_yomi_info->char_num[yomi_cnt] = -1;
                                }
                                m_yomi_info->change_flg[yomi_cnt] = 1;
                                yomi_cnt++;
                            }
                            input_cnt += kanji_cnt;
                            kanji_cnt = 0;
                        }
                        m_yomi_info->char_num[yomi_cnt] = input_cnt++;
                        m_yomi_info->change_flg[yomi_cnt] = 0;
                        yomi_cnt++;
                    } else {
                        /* ひらがな以外の場合、その文字数をカウントする */
                        kanji_cnt++;

                        /* 文字列がひらがな以外で終わる場合、 */
                        /* 情報を格納してから次の処理に進む   */
                        if (j == (cand_len - 1)) {
                            for (k = 0; k < (yomi_len - (cand_len - kanji_cnt)); k++) {
                                if (k == 0) {
                                    m_yomi_info->char_num[yomi_cnt] = input_cnt;
                                } else if (k == yomi_len - (cand_len - kanji_cnt) - 1) {
                                    m_yomi_info->char_num[yomi_cnt] = input_cnt + (kanji_cnt - 1);
                                } else {
                                    m_yomi_info->char_num[yomi_cnt] = -1;
                                }
                                m_yomi_info->change_flg[yomi_cnt] = 1;
                                yomi_cnt++;
                            }
                            input_cnt += kanji_cnt;
                        }
                    }
                }
            }

            /* 文節の読み文字列長を格納 */
            m_area->mix_cand_info[i].yomi_len[buf_pos + phrase_cnt] = yomi_len;
            first_cand_flg = 0;
        }

        /* 文節毎の読み数を格納 */
        m_area->mix_cand_cnt[buf_pos + phrase_cnt] = i;
    }

    return 0;
}


/**
 * @brief 完全一致フィルタリング関数
 *
 * <b>処理内容</b>
 * - 完全一致候補のみ候補とする
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
static WFC_INT16 wfc_i_complete_filter(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    NJ_CURSOR *cursor;

    cursor = (NJ_CURSOR*) message->option;

    /* 検索文字列と読み文字列の長さを比較 */
    if (cursor->cond.ylen == message->stroke_len) {
        return 1;
    } else {
        return 0;
    }
}


/**
 * @brief 指定位置分割リスト取得用フィルタリング関数
 *
 * <b>処理内容</b>
 * - 完全一致かつファジーでない候補のみ使用する
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 *
 */
static WFC_INT16 wfc_i_divide_list_filter(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    NJ_CURSOR *cursor;

    cursor = (NJ_CURSOR*) message->option;

    /* 取得候補のタイプをチェック */
    if ((cursor->cond.ylen == message->stroke_len) &&
        (message->string[WFC_FUZZY_TYPE_POS] == WFC_FUZZY_TYPE_ORIGIN)) {
        return 1;
    } else {
        return 0;
    }
}


/**
 * @brief 分割パターン整列関数
 *
 * <b>処理内容</b>
 * - 分割パターンを先頭音節文字数昇順にソートする。
 *
 * @param[in,out]    foption    フィルタオプション
 * @param[in]        left       開始位置
 * @param[in]        right      終了位置
 *
 */
static WFC_VOID wfc_i_sort_divide_pos(WFC_PARSE_FILTER_OPTION *foption, WFC_INT16 left, WFC_INT16 right) {
    WFC_PARSE_INFO *pinfo = foption->parse_info;
    WFC_UINT16 check_pos;
    WFC_INT16  lstack[WFC_SORT_STACK_SIZE];
    WFC_INT16  rstack[WFC_SORT_STACK_SIZE];
    WFC_INT16  l, r, tmp_val;
    WFC_INT8   stack_ptr = 0;

    lstack[stack_ptr] = left;
    rstack[stack_ptr] = right;
    stack_ptr++;

    while (stack_ptr-- > 0) {
        l = left  = lstack[stack_ptr];
        r = right = rstack[stack_ptr];

        check_pos = pinfo[(l + r) / 2].phrase_pos[0];

        while (l < r) {
            while (pinfo[l].phrase_pos[0] < check_pos) {
                l++;
            }
            while (pinfo[r].phrase_pos[0] > check_pos) {
                r--;
            }
            if (l > r) {
                break; /*NCH*/
            }

            foption->tmp_pinfo = pinfo[l];
            pinfo[l] = pinfo[r];
            pinfo[r] = foption->tmp_pinfo;

            l++;
            r--;
        }

        if ((r - left) < (right - l)) {
            tmp_val = left;
            left = l;
            l = tmp_val;
            tmp_val = right;
            right = r;
            r = tmp_val;
        }

        if (left < r) {
            lstack[stack_ptr] = left;
            rstack[stack_ptr] = r;
            stack_ptr++;
        }

        if (l < right) {
            lstack[stack_ptr] = l;
            rstack[stack_ptr] = right;
            stack_ptr++;
        }
    }
}


/**
 * @brief イニシャルファジー確認関数
 *
 * <b>処理内容</b>
 *  - 取得候補をフィルタに加えるか判断する。
 * 
 * @param[in]    *wfc          WFC_CLASS領域のポインタ
 * @param[in]    *stroke       読み文字列領域のポインタ
 * @param[in]    *candidate    表記文字列領域のポインタ
 * @param[in]    is_initial    イニシャル判定フラグ
 * @param[in]    fuzzy_type    ファジー判定フラグ
 *
 * @retval    =0    不採用
 * @retval    =1    採用
 */
static WFC_INT16 wfc_i_check_fuzzy(WFC_CLASS *wfc, WFC_CHAR *stroke, WFC_CHAR *candidate, WFC_CHAR is_initial, WFC_CHAR fuzzy_type) {
    WFC_DIC_SET_INFO *dicsetinfo;    /* アクティブ辞書セット情報 */
    WFC_NJ_FUZZYSET  *fuzzyset;      /* ファジーセットポインタ */
    WFC_CHAR   *compare_string;      /* イニシャル指定文字列キャスト用 */
    WFC_UINT16 i;                    /* カウント用 */
    WFC_UINT16 rest_stroke_len;      /* 読み文字列韻母文字数 */
    WFC_UINT16 rest_cand_len;        /* 表記文字列韻母文字数 */
    WFC_CHAR   stroke_initial[WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN] = {0};    /* 読み文字列声母 */
    WFC_CHAR   rest_stroke[WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN]    = {0};    /* 読み文字列韻母 */
    WFC_CHAR   cand_initials[WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN]  = {0};    /* 表記文字列声母 */
    WFC_CHAR   rest_cand[WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN]      = {0};    /* 表記文字列韻母 */
    WFC_INT8   stroke_index;
    WFC_INT8   cand_index;

    /* イニシャル・ファジーのチェック */
    if ((is_initial == WFC_TYPE_FULL) && (fuzzy_type == WFC_FUZZY_TYPE_ORIGIN)) {
        /* 読みと表記が一致する */
        return 1;
    }

    dicsetinfo = wfc->active_dic_set_info;

    /* ファジー設定がない場合、先に結果を返す */
    switch (fuzzy_type) {
    /* 声母にファジーが存在する */
    case WFC_FUZZY_TYPE_INITIALS:
        /* 声母ファジーの設定がない */
        if (dicsetinfo->initials_fuzzyset.fuzzyset_count == 0) {
            return 0;
        }
        break;

    /* 韻母にファジーが存在する */
    case WFC_FUZZY_TYPE_FINALS:
        /* 韻母ファジーの設定がない */
        if (dicsetinfo->finals_fuzzyset.fuzzyset_count == 0) {
            return 0;
        }
        break;

    /* 声母・韻母にファジーが存在する */
    case WFC_FUZZY_TYPE_BOTH:
        /* 声母・韻母ファジーの設定がない */
        if ((dicsetinfo->initials_fuzzyset.fuzzyset_count == 0) &&
            (dicsetinfo->finals_fuzzyset.fuzzyset_count == 0)) {
            return 0;
        }
        break;

    case WFC_FUZZY_TYPE_ORIGIN:
    default:
        /* 何もしない */
        break;
    }

    if (is_initial == WFC_TYPE_FULL) {
        /* フル */
        /* 読み文字列分解 */
        rest_stroke_len = wfc_i_divide_initial(wfc, stroke, stroke_initial, rest_stroke);

        /* 表記文字列分解 */
        rest_cand_len = wfc_i_divide_initial(wfc, candidate, cand_initials, rest_cand);

        /* 声母にファジーが存在するとき */
        if ((fuzzy_type == WFC_FUZZY_TYPE_INITIALS) || (fuzzy_type == WFC_FUZZY_TYPE_BOTH)) {
            fuzzyset = &(dicsetinfo->initials_fuzzyset);

            /* 声母ファジーのチェック */
            for (i = 0; i < fuzzyset->fuzzyset_count; i++) {
                if (fuzzyset->use_flg[i] == 1) {
                    if ((wfc_sys_nj_strcmp(stroke_initial, fuzzyset->first[i]) == 0) &&
                        (wfc_sys_nj_strcmp(cand_initials, fuzzyset->second[i]) == 0)) {
                        /* 読み文字列とfirstの比較、表記文字列とsecondの比較 */
                        break;
                    } else if ((wfc_sys_nj_strcmp(stroke_initial, fuzzyset->second[i]) == 0) &&
                               (wfc_sys_nj_strcmp(cand_initials, fuzzyset->first[i]) == 0)) {
                        /* 読み文字列とsecond、表記文字列とfirstの比較 */
                        break;
                    }
                }
            }

            if (i == fuzzyset->fuzzyset_count) {
                /* 声母が一致しない */
                return 0;
            }
        }

        /* イニシャルを除いた残りの文字列を比較 */
        if ((fuzzy_type == WFC_FUZZY_TYPE_FINALS) || (fuzzy_type == WFC_FUZZY_TYPE_BOTH)) {
            fuzzyset = &(dicsetinfo->finals_fuzzyset);

            /* 韻母ファジーのチェック */
            for (i = 0; i < fuzzyset->fuzzyset_count; i++) {
                if (fuzzyset->use_flg[i] == 1) {
                    stroke_index = (WFC_INT8)(rest_stroke_len - fuzzyset->first_len[i]);
                    cand_index = (WFC_INT8)(rest_cand_len - fuzzyset->second_len[i]);
                    if ((stroke_index >= 0) &&
                        (cand_index >= 0) &&
                        (wfc_sys_nj_strcmp(&rest_stroke[stroke_index], fuzzyset->first[i]) == 0) &&
                        (wfc_sys_nj_strcmp(&rest_cand[cand_index], fuzzyset->second[i]) == 0)) {
                        /* 読み文字列とfirstの比較、表記文字列とsecondの比較 */
                        break;
                    }

                    stroke_index = (WFC_INT8)(rest_stroke_len - fuzzyset->second_len[i]);
                    cand_index = (WFC_INT8)(rest_cand_len - fuzzyset->first_len[i]);
                    if ((stroke_index >= 0) &&
                        (cand_index >= 0) &&
                        (wfc_sys_nj_strcmp(&rest_stroke[stroke_index], fuzzyset->second[i]) == 0) &&
                        (wfc_sys_nj_strcmp(&rest_cand[cand_index], fuzzyset->first[i]) == 0)) {
                        /* 読み文字列とsecond、表記文字列とfirstの比較 */
                        break;
                    }
                }
            }

            if (i == fuzzyset->fuzzyset_count) {
                /* 声母が一致しない */
                return 0;
            }
        }

    } else {
        /* イニシャル */
        if (dicsetinfo->dic_set_option.initial_flg == WFC_INITIAL_OFF) {
            /* イニシャルフラグoff */
            return 0;
        }

        /* 複数文字の場合、イニシャル指定文字列をチェック */
        if (wfc_sys_nj_strlen(stroke) > 1) {
            for (i = 0; i < dicsetinfo->dic_set_option.initial_strings.initial_string_count; i++) {
                compare_string = (WFC_CHAR*)(dicsetinfo->dic_set_option.initial_strings.initial_string[i]);
                if (wfc_sys_nj_strcmp(stroke, compare_string) == 0) {
                    break;
                }
            }

            if (i == dicsetinfo->dic_set_option.initial_strings.initial_string_count) {
                return 0;
            }
        }

        /* 声母にファジーが存在するとき */
        if ((fuzzy_type == WFC_FUZZY_TYPE_INITIALS) || (fuzzy_type == WFC_FUZZY_TYPE_BOTH)) {
            fuzzyset = &(dicsetinfo->initials_fuzzyset);

            /* 声母ファジーのチェック */
            for (i = 0; i < fuzzyset->fuzzyset_count; i++) {
                if (fuzzyset->use_flg[i] == 1) {
                    if ((wfc_sys_nj_strcmp(stroke, fuzzyset->first[i]) == 0) &&
                        (wfc_sys_nj_strncmp(candidate, fuzzyset->second[i], fuzzyset->second_len[i]) == 0)) {
                        /* 読み文字列とfirstの比較、表記文字列とsecondの比較 */
                        break;
                    } else if ((wfc_sys_nj_strcmp(stroke, fuzzyset->second[i]) == 0) &&
                               (wfc_sys_nj_strncmp(candidate, fuzzyset->first[i], fuzzyset->first_len[i]) == 0)) {
                        /* 読み文字列とsecondの比較、表記文字列とfirstの比較 */
                        break;
                    }
                }
            }

            if (i == fuzzyset->fuzzyset_count) {
                /* 声母が一致しない */
                return 0;
            }
        }
    }

    return 1;
}


/**
 * @brief 文字列分解関数
 *
 * <b>処理内容</b>
 *  - イニシャル文字列とイニシャルを除く残りの文字列に分解する。
 *
 * @param[in]    *wfc            WFC_CLASS領域のポインタ
 * @param[in]    *string         分解対象文字列
 * @param[out]   *initial        イニシャル文字列
 * @param[out]   *rest_string    イニシャルを除く残りの文字列
 *
 * @retval    = 0 エラー
 * @retval    > 0 rest_string文字配列長
 */
static WFC_INT16 wfc_i_divide_initial(WFC_CLASS *wfc, WFC_CHAR *string, WFC_CHAR *initial, WFC_CHAR *rest_string) {
    WFC_INITIAL_STRING *initial_info;    /* イニシャル指定文字列構造体ポインタ */
    WFC_CHAR   *compare_string;          /* イニシャル指定文字列キャスト用 */
    WFC_NJ_FUZZYSET  *fuzzyset;          /* ファジーセットポインタ */
    WFC_UINT16 initial_len;              /* イニシャルの文字配列長 */
    WFC_INT16  i;

    /* 韻母ファジーと完全一致のチェック */
    fuzzyset = &(wfc->active_dic_set_info->finals_fuzzyset);
    for (i = 0; i < fuzzyset->fuzzyset_count; i++) {
        if ((wfc_sys_nj_strcmp(string, fuzzyset->first[i]) == 0) ||
            (wfc_sys_nj_strcmp(string, fuzzyset->second[i]) == 0)) {
            /* 韻母ファジーに存在する場合、イニシャルなし */
            initial[0] = WFC_CHAR_NUL;
            wfc_sys_nj_strcpy(rest_string, string);
            return wfc_sys_nj_strlen(rest_string);
        }
    }

    initial_info = &(wfc->active_dic_set_info->dic_set_option.initial_strings);

    for (i = 0; i < initial_info->initial_string_count; i++) {
        compare_string = (WFC_CHAR*)(initial_info->initial_string[i]);
        initial_len = wfc_sys_nj_strlen(compare_string);

        if (wfc_sys_nj_strncmp(string, compare_string, initial_len) == 0) {
            /* 文字列の先頭がイニシャル指定文字列と一致する */
            wfc_sys_nj_strcpy(initial, compare_string);
            wfc_sys_nj_strcpy(rest_string, &string[initial_len]);
            break;
        }
    }

    /* イニシャル指定文字列に存在しない場合 */
    if (i == initial_info->initial_string_count) {
        initial_len = 1;
        initial[0] = string[0];
        initial[initial_len] = WFC_CHAR_NUL;
        wfc_sys_nj_strcpy(rest_string, &string[initial_len]);
    }

    return wfc_sys_nj_strlen(rest_string);
}


/**
 * @brief 分割辞書使用モード単語登録情報設定関数
 *
 * <b>処理内容</b>
 *  - 分割辞書を使用した単語登録情報を設定する。
 *
 * @param[in]    *wfc       WFC_CLASS領域のポインタ
 * @param[in]    *stroke    読み文字列
 * @param[in]    *string    表記文字列
 * @param[out]   *winfo     単語登録情報
 *
 * @retval    = 0 正常終了
 * @retval    < 0 エラー
 */
static WFC_INT16 wfc_i_set_parse_word_info(WFC_CLASS *wfc, WFC_CHAR *stroke, WFC_CHAR *string, NJ_WORD_INFO *winfo) {
    WFC_CHAR *compare_char;          /* 文字比較用ポインタ */
    WFC_VOID *tmp_phase1_filter;     /* フィルタ一時保存 */
    WFC_VOID *tmp_phase1_option;     /* フィルタオプション一時保存 */
    WFC_VOID *tmp_phase3_filter;     /* フィルタ一時保存 */
    WFC_VOID *tmp_phase3_option;     /* フィルタオプション一時保存 */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報 */
    NJ_CURSOR cursor;                /* 検索カーソル */
    WFC_CHAR input[WFC_MAX_LEN + WFC_TERM_LEN];    /* 検索文字列 */
    WFC_INT16 ret;                   /* 戻り値 */
    WFC_INT16 stroke_len;            /* 読み文字配列長 */
    WFC_INT16 string_len;            /* 表記文字配列長 */
    WFC_INT16 syllable_cnt = 0;      /* 音節数 */
    WFC_INT16 string_cnt = 0;        /* 表記文字数 */
    WFC_INT16 i, j;                  /* ループ変数 */
    WFC_UINT8 separate_flg = 1;      /* 声調、区切りフラグ */
    WFC_UINT8 input_len = 0;         /* 検索文字列長 */
    WFC_UINT8 yomi_len = 0;          /* 単語登録情報読み文字列長 */

    dicsetinfo = wfc->active_dic_set_info;

    /* フィルタの退避 */
    tmp_phase1_filter = wfc->iwnn.option_data.phase1_filter;
    tmp_phase1_option = wfc->iwnn.option_data.phase1_option;
    tmp_phase3_filter = wfc->iwnn.option_data.phase3_filter;
    tmp_phase3_option = wfc->iwnn.option_data.phase3_option;

    /* 検索カーソルの設定 */
    cursor.cond.operation = NJ_CUR_OP_COMP;
    cursor.cond.mode = NJ_CUR_MODE_FREQ;
    cursor.cond.ds = &(dicsetinfo->parse_dicset);
    cursor.cond.kanji = NULL;
    cursor.cond.charset = NULL;

    /* NUL文字までループ */
    stroke_len = wfc_sys_nj_strlen(stroke);
    for (i = 0; i <= stroke_len; i++) {
        /* 各音節の先頭文字を読みに格納 */
        if (separate_flg == 1) {
            winfo->yomi[yomi_len] = stroke[i];
            for (j = 0; j < wfc->active_dic_set_info->initials_fuzzyset.fuzzyset_count; j++) {
                /* ファジー設定に存在する文字の場合、辞書に登録の読みに合わせて文字を置き換える */
                if (winfo->yomi[yomi_len] == wfc->active_dic_set_info->initials_fuzzyset.second[j][0]) {
                    winfo->yomi[yomi_len] = wfc->active_dic_set_info->initials_fuzzyset.first[j][0];
                    break;
                }
            }
            yomi_len++;

            /* 最大分割数を超える場合、エラー */
            if (yomi_len > WFC_MAX_PARSE_LEN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }
        }

        /* 声調文字を探す */
        for (j = 0; j < WFC_TONE_CHAR_LIST_SIZE; j++) {
            compare_char = (WFC_CHAR*)(dicsetinfo->dic_set_option.tone_char[j]);
            if ((*compare_char != WFC_CHAR_NUL) && (*compare_char == stroke[i])) {
                break;
            }
        }

        if ((j != WFC_TONE_CHAR_LIST_SIZE) || (stroke[i] == WFC_CHAR_APP)) {
            /* 声調または区切り文字が先頭または連続入力の場合、エラー */
            if (separate_flg == 1) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }

            syllable_cnt++;
            separate_flg = 1;
        } else if ((i == stroke_len) && (separate_flg == 0)) {
            /* 末尾に声調、区切りがないとき */
            syllable_cnt++;
            separate_flg = 1;
            if (i >= WFC_MAX_ADDITIONAL_LEN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING); /*NCH*/
            }
            stroke[i] = WFC_CHAR_APP;
            stroke[i + 1] = WFC_CHAR_NUL;
        } else {
            input[input_len] = stroke[i];
            input_len++;
            if (input_len > WFC_MAX_LEN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }
            separate_flg = 0;
        }

        /* 声調、区切りが見つかったら分割辞書から検索する */
        if (separate_flg == 1) {
            input[input_len] = WFC_CHAR_NUL;
            input_len = 0;

            /* フィルタの設定 */
            wfc->iwnn.option_data.phase1_filter = NULL;
            wfc->iwnn.option_data.phase1_option = NULL;
            wfc->iwnn.option_data.phase3_filter = (NJ_VOID*)wfc_i_divide_list_filter;
            wfc->iwnn.option_data.phase3_option = (NJ_VOID*)&cursor;

            cursor.cond.yomi = input;
            ret = njx_search_word(&(wfc->iwnn), &cursor);
            if (ret == 0) {
                ret = WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }

            /* フィルタの再設定 */
            wfc->iwnn.option_data.phase1_filter = tmp_phase1_filter;
            wfc->iwnn.option_data.phase1_option = tmp_phase1_option;
            wfc->iwnn.option_data.phase3_filter = tmp_phase3_filter;
            wfc->iwnn.option_data.phase3_option = tmp_phase3_option;

            if (ret < 0) {
                /* エラー */
                return ret;
            }
        }
    }
    winfo->yomi[yomi_len] = WFC_CHAR_NUL;

    /* 表記文字数のチェック */
    string_len = wfc_sys_nj_strlen(string);
    for (i = 0; i < string_len; i++) {
        if (WFC_CHAR_LEN(&string[i]) == 2) {
            i++;
        }
        string_cnt++;
    }

    /* 音節数と表記文字数が異なる場合、エラー */
    if (syllable_cnt != string_cnt) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
    }

    /* 単語登録情報を格納 */
    wfc_sys_nj_strcpy(winfo->kouho, string);
    wfc_sys_nj_strcpy(winfo->additional, stroke);

    return 0;
}


/**
 * @brief 区切り指定モード単語登録情報設定関数
 *
 * <b>処理内容</b>
 *  - 区切り文字を指定する単語登録情報を設定する。
 *
 * @param[in]    *stroke    読み文字列
 * @param[in]    *string    表記文字列
 * @param[out]   *winfo     単語登録情報
 *
 * @retval    = 0 正常終了
 * @retval    < 0 エラー
 */
static WFC_INT16 wfc_i_set_separate_word_info(WFC_CHAR *stroke, WFC_CHAR *string, NJ_WORD_INFO *winfo) {
    WFC_INT16 stroke_len;          /* 読み文字配列長 */
    WFC_INT16 string_len;          /* 表記文字配列長 */
    WFC_INT16 string_cnt = 0;      /* 表記文字数 */
    WFC_INT16 i;                   /* ループ変数 */
    WFC_UINT8 separate_flg = 1;    /* 声調、区切りフラグ */
    WFC_UINT8 yomi_len = 0;        /* 単語登録情報読み文字列長 */

    /* 読み文字数分ループ */
    stroke_len = wfc_sys_nj_strlen(stroke);
    for (i = 0; i < stroke_len; i++) {
        /* 各分割の先頭文字を読みに格納 */
        if (separate_flg == 1) {
            winfo->yomi[yomi_len] = stroke[i];
            yomi_len++;

            /* 最大分割数を超える場合、エラー */
            if (yomi_len > WFC_MAX_PARSE_LEN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }
        }

        /* 区切り文字を探す */
        if (stroke[i] == WFC_CHAR_APP) {
            /* 区切り文字が先頭、末尾または連続入力の場合、エラー */
            if ((i == 0) || (i == (stroke_len - 1)) || (separate_flg == 1)) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }
            separate_flg = 1;
        } else {
            separate_flg = 0;
        }
    }
    winfo->yomi[yomi_len] = WFC_CHAR_NUL;

    /* 表記文字数のチェック */
    string_len = wfc_sys_nj_strlen(string);
    for (i = 0; i < string_len; i++) {
        if (WFC_CHAR_LEN(&string[i]) == 2) {
            i++;
        }
        string_cnt++;
    }

    /* 分割数と表記文字数が異なる場合、エラー */
    if (yomi_len != string_cnt) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
    }

    /* 単語登録情報を格納 */
    wfc_sys_nj_strcpy(winfo->kouho, string);
    wfc_sys_nj_strcpy(winfo->additional, stroke);

    return 0;
}


/**
 * @brief 完全一致優先モード単語登録情報設定関数
 *
 * <b>処理内容</b>
 *  - 完全一致優先モードを指定する単語登録情報を設定する。
 *
 * @param[in]    *stroke    読み文字列
 * @param[in]    *string    表記文字列
 * @param[out]   *winfo     単語登録情報
 *
 * @retval    = 0 正常終了
 * @retval    < 0 エラー
 */
static WFC_INT16 wfc_i_set_complete_priority_word_info(WFC_CHAR *stroke, WFC_CHAR *string, NJ_WORD_INFO *winfo) {
    WFC_INT16 stroke_len;          /* 読み文字配列長 */
    WFC_INT16 string_len;          /* 表記文字配列長 */
    WFC_INT16 string_cnt = 0;      /* 表記文字数 */
    WFC_INT16 i;                   /* ループ変数 */
    WFC_UINT8 separate_flg = 1;    /* 声調、区切りフラグ */
    WFC_UINT8 yomi_len = 0;        /* 単語登録情報読み文字列長 */
    WFC_UINT8 divide_cnt = 1;      /* 分割数 */

    /* 読み文字数分ループ */
    stroke_len = wfc_sys_nj_strlen(stroke);
    for (i = 0; i < stroke_len; i++) {

        /* 区切り文字を探す */
        if (stroke[i] == WFC_CHAR_APP) {
            /* 区切り文字が先頭、末尾または連続入力の場合、エラー */
            if ((i == 0) || (i == (stroke_len - 1)) || (separate_flg == 1)) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }
            separate_flg = 1;
            divide_cnt++;
        } else {
            winfo->yomi[yomi_len] = stroke[i];
            yomi_len++;
            separate_flg = 0;

            /* 最大読み文字数を超える場合、エラー */
            if (yomi_len > WFC_MAX_LEN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }
        }
    }
    winfo->yomi[yomi_len] = WFC_CHAR_NUL;

    /* 表記文字数のチェック */
    string_len = wfc_sys_nj_strlen(string);
    for (i = 0; i < string_len; i++) {
        if (WFC_CHAR_LEN(&string[i]) == 2) {
            i++;
        }
        string_cnt++;
    }

    /* 分割数と表記文字数が異なる場合、エラー */
    if (divide_cnt != string_cnt) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
    }

    /* 単語登録情報を格納 */
    wfc_sys_nj_strcpy(winfo->kouho, string);
    wfc_sys_nj_strcpy(winfo->additional, stroke);

    return 0;
}


/**
 * @brief クイックモード単語登録情報設定関数
 *
 * <b>処理内容</b>
 *  - クイックモードを指定する単語登録情報を設定する。
 *
 * @param[in]    *stroke    読み文字列
 * @param[in]    *string    表記文字列
 * @param[out]   *winfo     単語登録情報
 *
 * @retval    = 0 正常終了
 * @retval    < 0 エラー
 */
static WFC_INT16 wfc_i_set_quick_word_info(WFC_CHAR *stroke, WFC_CHAR *string, NJ_WORD_INFO *winfo) {
    WFC_INT16 stroke_len;          /* 読み文字配列長 */
    WFC_INT16 string_len;          /* 表記文字配列長 */
    WFC_INT16 string_cnt = 0;      /* 表記文字数 */
    WFC_INT16 i;                   /* ループ変数 */
    WFC_UINT8 separate_flg = 1;    /* 声調、区切りフラグ */
    WFC_UINT8 yomi_len = 0;        /* 単語登録情報読み文字列長 */
    WFC_UINT8 len = 0;             /* 各分割の長さ */
    WFC_UINT8 divide_cnt = 1;      /* 分割数 */

    /* 読み文字数分ループ */
    stroke_len = wfc_sys_nj_strlen(stroke);
    for (i = 0; i < stroke_len; i++) {
        /* 各分割の先頭文字を読みに格納 */
        if (separate_flg == 1) {
            winfo->yomi[yomi_len] = stroke[i];
            yomi_len++;

            /* 最大読み文字数を超える場合、エラー */
            if (yomi_len > WFC_MAX_LEN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }
        }

        /* 区切り文字を探す */
        if (stroke[i] == WFC_CHAR_APP) {
            /* 区切り文字が先頭、末尾または連続入力の場合、エラー */
            if ((i == 0) || (i == (stroke_len - 1)) || (separate_flg == 1)) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
            }

            /* 分割の末尾文字を読みに格納 */
            if (len > 1) {
                winfo->yomi[yomi_len] = stroke[i - 1];
                yomi_len++;

                /* 最大読み文字数を超える場合、エラー */
                if (yomi_len > WFC_MAX_LEN) {
                    return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
                }
            }
            separate_flg = 1;
            len = 0;
            divide_cnt++;
        } else {
            separate_flg = 0;
            len++;
        }
    }
    /* 末尾文字を読みに格納 */
    if (len > 1) {
        winfo->yomi[yomi_len] = stroke[i - 1];
        yomi_len++;

        /* 最大読み文字数を超える場合、エラー */
        if (yomi_len > WFC_MAX_LEN) {
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
        }
    }
    winfo->yomi[yomi_len] = WFC_CHAR_NUL;

    /* 表記文字数のチェック */
    string_len = wfc_sys_nj_strlen(string);
    for (i = 0; i < string_len; i++) {
        if (WFC_CHAR_LEN(&string[i]) == 2) {
            i++;
        }
        string_cnt++;
    }

    /* 分割数と表記文字数が異なる場合、エラー */
    if (divide_cnt != string_cnt) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_WORD_STRING);
    }

    /* 単語登録情報を格納 */
    wfc_sys_nj_strcpy(winfo->kouho, string);
    wfc_sys_nj_strcpy(winfo->additional, stroke);

    return 0;
}

/**
 * @brief ピンイン構文解析関数
 *
 * <b>処理内容</b>
 *  - 入力文字列を最適なピンイン単位に分割する(CYK法)。
 *
 * @param[in]     *wfc          WFC_CLASSのポインタ
 * @param[in]     *nj_cursor    検索カーソル
 * @param[out]    *output       解析結果
 * @param[in]     output_num    解析結果格納バッファ配列数
 *
 * @retval    分割パターン数
 *
 */
static WFC_INT16 wfc_i_parse_pinyin(WFC_CLASS *wfc, NJ_CURSOR *nj_cursor, WFC_PARSE_RESULT *output, WFC_UINT8 output_num) {
    WFC_PARSE_CYK_UNIT **cyk_table;                  /* 作業領域 */
    WFC_PARSE_CYK_UNIT *unit0, *unit1;               /* 作業領域参照位置 */
    WFC_CHAR buf[WFC_MAX_LEN + WFC_TERM_LEN];        /* 文字列保持バッファ */
    WFC_CHAR tmp_buf[WFC_MAX_LEN + WFC_TERM_LEN];    /* 文字列保持バッファ */
    WFC_CHAR *tmp;                                   /* 文字列指定位置 */
    NJ_RESULT result;                                /* 検索処理結果 */
    WFC_UINT16 len;                                  /* 入力文字列長 */
    WFC_UINT16 cost;                                 /* 構文解析コスト */
    WFC_INT16 i, j, k, x, y;                         /* ループ変数 */
    WFC_INT16 free_i, free_j, free_k;                /* ループ変数 */
    WFC_INT16 num = 0;                               /* 結果格納数 */
    WFC_INT16 ret;                                   /* 内部関数戻り値 */
    WFC_INT16 cursor = 0;                            /* 取得結果検索位置 */
    WFC_INT16 previous = 0;                          /* 取得結果検索位置 */
    WFC_UINT8 exist;                                 /* 存在チェック変数 */

    len = wfc->input_stroke_len;

    /* 作業領域を用意 */
    cyk_table = (WFC_PARSE_CYK_UNIT**) wfc_sys_malloc((WFC_UINT32)(sizeof(WFC_PARSE_CYK_UNIT*) * len), wfc->func_allocator);
    if (cyk_table == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
    }
    for (i = 0; i < len; i++) {
        cyk_table[i] = (WFC_PARSE_CYK_UNIT*) wfc_sys_malloc((WFC_UINT32)(sizeof(WFC_PARSE_CYK_UNIT) * (len - i)), wfc->func_allocator);
        if (cyk_table[i] == NULL) {
            for (free_i = 0; free_i < i; free_i++) { /*NCH*/
                wfc_sys_free(cyk_table[free_i], wfc->func_allocator); /*NCH*/
            }
            wfc_sys_free(cyk_table, wfc->func_allocator); /*NCH*/
            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
        }
        for (j = 0; j < (len - i); j++) {
            for (k = 0; k < WFC_MAX_PARSE_RESULT; k++) {
                cyk_table[i][j].str[k] = NULL;
                cyk_table[i][j].cost[k] = 0;
                cyk_table[i][j].pos[k] = 0;
            }
        }
    }

    /* フィルタの設定 */
    wfc->iwnn.option_data.phase3_filter = (NJ_VOID*)wfc_i_complete_filter;
    wfc->iwnn.option_data.phase3_option = (NJ_VOID*)nj_cursor;

    /* ピンインをリストから検索 */
    for (i = 0; i < len; i++) {
        wfc_sys_nj_strcpy(buf, (wfc->input_stroke + i));

        for (j = (len - i - 1); j >= 0; j--) {
            buf[j + 1] = WFC_CHAR_NUL;

            /* 単語検索 */
            exist = 0;
            nj_cursor->cond.yomi = buf;
            nj_cursor->cond.ds = &(wfc->active_dic_set_info->parse_dicset);
            ret = njx_search_word(&(wfc->iwnn), nj_cursor);
            if (ret > 0) {
                ret = njx_get_word(&(wfc->iwnn), nj_cursor, &result);
                if (ret > 0) {
                    ret = njx_get_candidate(&(wfc->iwnn), &result, tmp_buf, sizeof(tmp_buf));
                    if (ret > 0) {
                        if (tmp_buf[WFC_FUZZY_TYPE_POS] == WFC_FUZZY_TYPE_ORIGIN) {
                            /* WFC_FUZZY_TYPE_ORIGINの場合はフルピンイン */
                            exist = WFC_PARSE_COST_ORIGIN;
                        } else {
                            exist = (WFC_UINT8)wfc_i_check_fuzzy(wfc, buf, &tmp_buf[WFC_CAND_POS],
                                                                 tmp_buf[WFC_INITIAL_TYPE_POS],
                                                                 tmp_buf[WFC_FUZZY_TYPE_POS]);
                        }
                    }
                }
            } else {
                nj_cursor->cond.ds = &(wfc->active_dic_set_info->alphabet_dicset);
                ret = njx_search_word(&(wfc->iwnn), nj_cursor);
                if (ret > 0) {
                    /* 英字候補が見つかった */
                    exist = WFC_PARSE_COST_ALPHABET;
                }
            }

            if (exist == 0) {
                if (j == 0) {
                    /* リストに見つからない場合、1文字であれば結果格納する */
                    for (k = 0; k < WFC_MAX_PARSE_RESULT; k++) {
                        if (cyk_table[i][j].str[k] == NULL) {
                            tmp = (WFC_CHAR*) wfc_sys_malloc((WFC_UINT32)(sizeof(WFC_CHAR) * (j + 2)), wfc->func_allocator);
                            if (tmp == NULL) {
                                for (free_i = 0; free_i < len; free_i++) { /*NCH*/
                                    for (free_j = 0; free_j < (len - free_i); free_j++) { /*NCH*/
                                        for (free_k = 0; free_k < k; free_k++) { /*NCH*/
                                            if (cyk_table[free_i][free_j].str[free_k] != NULL) { /*NCH*/
                                                wfc_sys_free(cyk_table[free_i][free_j].str[free_k], wfc->func_allocator); /*NCH*/
                                            }
                                        }
                                    }
                                    wfc_sys_free(cyk_table[free_i], wfc->func_allocator); /*NCH*/
                                }
                                wfc_sys_free(cyk_table, wfc->func_allocator); /*NCH*/
                                return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
                            }
                            wfc_sys_nj_strncpy(tmp, buf, (WFC_UINT16)(j + 1));
                            tmp[j + 1] = WFC_CHAR_NUL;
                            cyk_table[i][j].str[k] = tmp;
                            cyk_table[i][j].cost[k] = WFC_PARSE_COST_INITIAL;
                            cyk_table[i][j].pos[k] = wfc_sys_nj_strlen(tmp);
                            break;
                        }
                    }
                }
            } else {
                /* リストに見つかった */
                for (k = 0; k < WFC_MAX_PARSE_RESULT; k++) {
                    if (cyk_table[i][j].str[k] == NULL) {
                        tmp = (WFC_CHAR*) wfc_sys_malloc((WFC_UINT32)(sizeof(WFC_CHAR) * (j + 2)), wfc->func_allocator);
                        if (tmp == NULL) {
                            for (free_i = 0; free_i < len; free_i++) { /*NCH*/
                                for (free_j = 0; free_j < (len - free_i); free_j++) { /*NCH*/
                                    for (free_k = 0; free_k < k; free_k++) { /*NCH*/
                                        if (cyk_table[free_i][free_j].str[free_k] != NULL) { /*NCH*/
                                            wfc_sys_free(cyk_table[free_i][free_j].str[free_k], wfc->func_allocator); /*NCH*/
                                        }
                                    }
                                }
                                wfc_sys_free(cyk_table[free_i], wfc->func_allocator); /*NCH*/
                            }
                            wfc_sys_free(cyk_table, wfc->func_allocator); /*NCH*/
                            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
                        }
                        wfc_sys_nj_strncpy(tmp, buf, (WFC_UINT16)(j + 1));
                        if (WFC_CHAR_IS_LOWER(tmp) == 1) {
                            tmp[0] = WFC_CHAR_TO_UPPER(tmp[0]);
                        }
                        tmp[j + 1] = WFC_CHAR_NUL;
                        cyk_table[i][j].str[k] = tmp;
                        cyk_table[i][j].cost[k] = ((j == 0) ? WFC_PARSE_COST_INITIAL : exist);
                        cyk_table[i][j].pos[k] = wfc_sys_nj_strlen(tmp);
                        break;
                    }
                }
            }
        }
    }

    /* フィルタの解除 */
    wfc->iwnn.option_data.phase3_filter = NULL;
    wfc->iwnn.option_data.phase3_option = NULL;
    /* 辞書セットのリストア */
    nj_cursor->cond.ds = &(wfc->active_dic_set_info->parse_dicset);

    /* 連結処理 */
    for (j = 1; j < len; j++) {
        for (i = 0; i < (len - j); i++) {
            for (x = (j - 1); x >= 0; x--) {
                for (y = 0; y < WFC_MAX_PARSE_RESULT; y++) {
                    if (cyk_table[i][x].str[y] == NULL) {
                        break;
                    }
                    unit0 = &cyk_table[i][x];

                    if (cyk_table[i + x + 1][j - x - 1].str[0] == NULL) {
                        continue; /*NCH*/
                    }
                    /* 連結文字列を解析 */
                    unit1 = &cyk_table[i + x + 1][j - x - 1];
                    cost = unit0->cost[y];
                    cost += unit1->cost[0];

                    wfc_sys_nj_strncpy(tmp_buf, unit0->str[y], (WFC_UINT16)(x + 1));
                    wfc_sys_nj_strncpy((tmp_buf + x + 1), unit1->str[0], (WFC_UINT16)(j - x + 1));
                    tmp_buf[j + 1] = WFC_CHAR_NUL;

                    /* 同一の文字列をチェック */
                    exist = 0;
                    for (k = 0; k < WFC_MAX_PARSE_RESULT; k++) {
                        if (cyk_table[i][j].str[k] == NULL) {
                            break;
                        } else if (wfc_sys_nj_strncmp(tmp_buf, cyk_table[i][j].str[k], (WFC_UINT16)(j + 1)) == 0) {
                            exist = 1;
                            break;
                        }
                    }
                    if (exist) {
                        continue;
                    }

                    if (wfc_i_search_pair(wfc, nj_cursor, tmp_buf, (j + 1)) != 0) {
                        /* 使われることが少ない区切りの優先度を下げるため、
                           costに1追加し、もう一方の区切りを優先させる */
                        cost++;
                    }

                    /* 保存先を探す */
                    exist = 0;
                    for (k = 0; k < WFC_MAX_PARSE_RESULT; k++) {
                        if (cyk_table[i][j].str[k] == NULL) {
                            break;
                        }

                        if (cyk_table[i][j].pos[k] == unit0->pos[y]) {
                            /* 先頭のピンイン区切り位置が同じ候補が既に存在する */
                            if (cyk_table[i][j].cost[k] <= cost) {
                                /* コストが高い(または同じ)ため保存しない */
                                exist = 1;
                            } else {
                                /* コストが低いため上書きする */
                                exist = 2;
                                tmp = cyk_table[i][j].str[k];
                            }
                            break;
                        }
                    }

                    if (exist == 0) {
                        /* 先頭のピンイン区切り位置が同じ候補が存在しない */
                        if (k < WFC_MAX_PARSE_RESULT) {
                            /* 空き領域を作成 */
                            tmp = (WFC_CHAR*) wfc_sys_malloc((WFC_UINT32)(sizeof(WFC_CHAR) * (j + 2)), wfc->func_allocator);
                            if (tmp == NULL) {
                                for (free_i = 0; free_i < len; free_i++) { /*NCH*/
                                    for (free_j = 0; free_j < (len - free_i); free_j++) { /*NCH*/
                                        for (free_k = 0; free_k < WFC_MAX_PARSE_RESULT; free_k++) { /*NCH*/
                                            if (cyk_table[free_i][free_j].str[free_k] != NULL) { /*NCH*/
                                                wfc_sys_free(cyk_table[free_i][free_j].str[free_k], wfc->func_allocator); /*NCH*/
                                            }
                                        }
                                    }
                                    wfc_sys_free(cyk_table[free_i], wfc->func_allocator); /*NCH*/
                                }
                                wfc_sys_free(cyk_table, wfc->func_allocator); /*NCH*/
                                return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
                            }
                        } else {
                            /* 空きなし */
                            continue;
                        }
                    } else if (exist == 1) {
                        continue;
                    }

                    /* 保存 */
                    wfc_sys_nj_strncpy(tmp, unit0->str[y], (WFC_UINT16)(x + 1));
                    wfc_sys_nj_strncpy((tmp + x + 1), unit1->str[0], (WFC_UINT16)(j - x + 1));
                    tmp[j + 1] = WFC_CHAR_NUL;

                    cyk_table[i][j].str[k] = tmp;
                    cyk_table[i][j].cost[k] = cost;
                    cyk_table[i][j].pos[k] = unit0->pos[y];
                }
            }
        }
    }

    /* ソートしながら出力結果に格納 */
    cost = WFC_MAX_PARSE_COST;
    unit0 = &cyk_table[0][len - 1];
    /* まずコスト最小を探す */
    for (i = 0; (i < WFC_MAX_PARSE_RESULT) && (i < output_num); i++) {
        if (unit0->str[i] == NULL) {
            break;
        }

        if (unit0->cost[i] < cost) {
            cost = unit0->cost[i];
            cursor = i;
        }
    }
    if (cost != WFC_MAX_PARSE_COST) {
        wfc_sys_nj_strncpy(output[0].str, unit0->str[cursor], len);
        output[0].str[len] = WFC_CHAR_NUL;
        output[0].cost = unit0->cost[cursor];
        output[0].pos = unit0->pos[cursor];
        previous = cursor;
        num++;
    }

    /* 2番目以降 */
    while ((num < WFC_MAX_PARSE_RESULT) && (num < output_num)) {
        cost = WFC_MAX_PARSE_COST;
        for (i = 0; (i < WFC_MAX_PARSE_RESULT) && (i < output_num); i++) {
            if (unit0->str[i] == NULL) {
                break;
            }

            if (unit0->cost[i] == unit0->cost[previous]) {
                if (i > previous) {
                    cursor = i;
                    break;
                }
            } else if ((unit0->cost[i] > unit0->cost[previous]) && (unit0->cost[i] < cost)) {
                cost = unit0->cost[i];
                cursor = i;
            }
        }

        if (cursor == previous) {
            break;
        }
        wfc_sys_nj_strncpy(output[num].str, unit0->str[cursor], len);
        output[num].str[len] = WFC_CHAR_NUL;
        output[num].cost = unit0->cost[cursor];
        output[num].pos = unit0->pos[cursor];
        previous = cursor;
        num++;
    }

    /* 作業領域解放 */
    for (i = 0; i < len; i++) {
        for (j = 0; j < (len - i); j++) {
            for (k = 0; k < WFC_MAX_PARSE_RESULT; k++) {
                if (cyk_table[i][j].str[k] != NULL) {
                    wfc_sys_free(cyk_table[i][j].str[k], wfc->func_allocator);
                }
            }
        }
        wfc_sys_free(cyk_table[i], wfc->func_allocator);
    }
    wfc_sys_free(cyk_table, wfc->func_allocator);

    return num;
}

/**
 * @brief ピンイン組み合わせ検索関数
 *
 * <b>処理内容</b>
 *  - 使用頻度が低いピンインの組み合わせを検索する
 *
 * @param[in]     *wfc          WFC_CLASSのポインタ
 * @param[in]     *nj_cursor    検索カーソル
 * @param[in]     *str          検索対象の文字列
 * @param[in]     len           strの長さ
 *
 * @retval    組み合わせリストに存在する  ：1
 *            組み合わせリストに存在しない：0
 *
 */
static WFC_INT16 wfc_i_search_pair(WFC_CLASS *wfc, NJ_CURSOR *nj_cursor, WFC_CHAR *str, WFC_INT16 len) {
    NJ_CURSOR cursor;
    WFC_INT16 ret;
    WFC_INT16 i;
    WFC_UINT8 cnt = 0;

    cursor = *nj_cursor;

    cursor.cond.operation = NJ_CUR_OP_COMP;
    cursor.cond.charset = NULL;

    /* 後ろから2番目の大文字を探す */
    for (i = (len - 1); i >= 0; i--) {
        if (WFC_CHAR_IS_UPPER(&str[i]) == 1) {
            cnt++;
            if (cnt > 1) {
                break;
            }
        }
    }
    if ((cnt <= 1) || (i == 0)) {
        /* strの音節が2つ以下 */
        return 0;
    }

    cursor.cond.yomi = &str[i];

    ret = njx_search_word(&(wfc->iwnn), &cursor);
    if (ret <= 0) {
        return 0;
    }

    return 1;
}

/**
 * @brief ハングル構文解析関数
 *
 * <b>処理内容</b>
 *  - 入力文字列を最適なハングル単位に分割する(CYK法)。
 *
 * @param[in]     *wfc          WFC_CLASSのポインタ
 * @param[in]     *nj_cursor    検索カーソル
 * @param[out]    *output       解析結果
 * @param[in]     output_num    解析結果格納バッファ配列数
 *
 * @retval    分割パターン数
 *
 */
static WFC_INT16 wfc_i_parse_hangul(WFC_CLASS *wfc, NJ_CURSOR *nj_cursor, WFC_PARSE_RESULT *output, WFC_UINT8 output_num) {
    WFC_PARSE_CYK_UNIT_HANGUL **cyk_table;           /* 作業領域 */
    WFC_PARSE_CYK_UNIT_HANGUL *unit0, *unit1;        /* 作業領域参照位置 */
    WFC_CHAR buf[WFC_MAX_LEN + WFC_TERM_LEN];        /* 文字列保持バッファ */
    WFC_CHAR tmp_buf[WFC_MAX_LEN + WFC_TERM_LEN];    /* 文字列保持バッファ */
    WFC_CHAR *tmp;                                   /* 文字列指定位置 */
    WFC_UINT16 len;                                  /* 入力文字列長 */
    WFC_UINT16 cost;                                 /* 構文解析コスト */
    WFC_INT16 i, j, k, x, y;                         /* ループ変数 */
    WFC_INT16 free_i, free_j, free_k;                /* ループ変数 */
    WFC_INT16 num = 0;                               /* 結果格納数 */
    WFC_INT16 ret;                                   /* 内部関数戻り値 */
    WFC_INT16 cursor = 0;                            /* 取得結果検索位置 */
    WFC_INT16 previous = 0;                          /* 取得結果検索位置 */
    WFC_UINT8 exist;                                 /* 存在チェック変数 */

    len = wfc->input_stroke_len;

    /* 作業領域を用意 */
    cyk_table = (WFC_PARSE_CYK_UNIT_HANGUL **) wfc_sys_malloc((WFC_UINT32)(len * sizeof(WFC_PARSE_CYK_UNIT_HANGUL *)), wfc->func_allocator);
    if (cyk_table == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
    }
    for (i = 0; i < len; i++) {
        cyk_table[i] = (WFC_PARSE_CYK_UNIT_HANGUL *) wfc_sys_malloc((WFC_UINT32)((len - i) * sizeof(WFC_PARSE_CYK_UNIT_HANGUL)), wfc->func_allocator);
        if (cyk_table[i] == NULL) {
            for (free_i = 0; free_i < i; free_i++) { /*NCH*/
                wfc_sys_free(cyk_table[free_i], wfc->func_allocator); /*NCH*/
            }
            wfc_sys_free(cyk_table, wfc->func_allocator); /*NCH*/
            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
        }
        for (j = 0; j < (len - i); j++) {
            for (k = 0; k < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT; k++) {
                cyk_table[i][j].str[k] = NULL;
                cyk_table[i][j].cost[k] = 0;
                cyk_table[i][j].pos[k] = 0;
            }
        }
    }

    /* ハングルをリストから検索 */
    for (i = 0; i < len; i++) {
        wfc_sys_nj_strcpy(buf, (wfc->input_stroke + i));

        for (j = (len - i - 1); j >= 0; j--) {
            buf[j + 1] = WFC_CHAR_NUL;

            /* 単語検索 */
            nj_cursor->cond.yomi = buf;
            ret = njx_search_word(&(wfc->iwnn), nj_cursor);
            if (ret <= 0) {
                if (j == 0) {
                    /* リストに見つからない場合、1文字であれば結果格納する */
                    for (k = 0; k < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT; k++) {
                        if (cyk_table[i][j].str[k] == NULL) {
                            tmp = (WFC_CHAR*) wfc_sys_malloc((WFC_UINT32)((j + 2) * sizeof(WFC_CHAR)), wfc->func_allocator);
                            if (tmp == NULL) {
                                for (free_i = 0; free_i < len; free_i++) { /*NCH*/
                                    for (free_j = 0; free_j < (len - free_i); free_j++) { /*NCH*/
                                        for (free_k = 0; free_k < k; free_k++) { /*NCH*/
                                            if (cyk_table[free_i][free_j].str[free_k] != NULL) { /*NCH*/
                                                wfc_sys_free(cyk_table[free_i][free_j].str[free_k], wfc->func_allocator); /*NCH*/
                                            }
                                        }
                                    }
                                    wfc_sys_free(cyk_table[free_i], wfc->func_allocator); /*NCH*/
                                }
                                wfc_sys_free(cyk_table, wfc->func_allocator); /*NCH*/
                                return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
                            }
                            wfc_sys_nj_strncpy(tmp, buf, (WFC_UINT16)(j + 1));
                            tmp[j + 1] = WFC_CHAR_NUL;
                            cyk_table[i][j].str[k] = tmp;
                            cyk_table[i][j].cost[k] = WFC_PARSE_COST_INITIAL;    /* リストに存在しない文字はコストを+1 */
                            cyk_table[i][j].pos[k] = wfc_sys_nj_strlen(tmp);
                            break;
                        }
                    }
                }
            } else {
                /* リストに見つかった */
                for (k = 0; k < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT; k++) {
                    if (cyk_table[i][j].str[k] == NULL) {
                        tmp = (WFC_CHAR*) wfc_sys_malloc((WFC_UINT32)((j + 2) * sizeof(WFC_CHAR)), wfc->func_allocator);
                        if (tmp == NULL) {
                            for (free_i = 0; free_i < len; free_i++) { /*NCH*/
                                for (free_j = 0; free_j < (len - free_i); free_j++) { /*NCH*/
                                    for (free_k = 0; free_k < k; free_k++) { /*NCH*/
                                        if (cyk_table[free_i][free_j].str[free_k] != NULL) { /*NCH*/
                                            wfc_sys_free(cyk_table[free_i][free_j].str[free_k], wfc->func_allocator); /*NCH*/
                                        }
                                    }
                                }
                                wfc_sys_free(cyk_table[free_i], wfc->func_allocator); /*NCH*/
                            }
                            wfc_sys_free(cyk_table, wfc->func_allocator); /*NCH*/
                            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
                        }
                        wfc_sys_nj_strncpy(tmp, buf, (WFC_UINT16)(j + 1));
                        if (WFC_CHAR_IS_HANGUL_JAMO_CONSONANT(tmp) != 0) {
                            /* ハングル字母が子音の場合、先頭文字のフラグをON */
                            tmp[0] = WFC_CHAR_TO_HANGUL_FIRST_ON(tmp[0]);
                        }
                        tmp[j + 1] = WFC_CHAR_NUL;
                        cyk_table[i][j].str[k] = tmp;
                        cyk_table[i][j].cost[k] = ((j == 0) ? WFC_PARSE_COST_INITIAL : WFC_PARSE_COST_ORIGIN);
                        cyk_table[i][j].pos[k] = wfc_sys_nj_strlen(tmp);
                        break;
                    }
                }
            }
        }
    }

    /* 連結処理 */
    for (j = 1; j < len; j++) {
        for (i = 0; i < (len - j); i++) {
            for (x = (j - 1); x >= 0; x--) {
                for (y = 0; y < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT; y++) {
                    if (cyk_table[i][x].str[y] == NULL) {
                        break;
                    }
                    unit0 = &cyk_table[i][x];

                    if (cyk_table[i + x + 1][j - x - 1].str[0] == NULL) {
                        continue;
                    }
                    /* 連結文字列を解析 */
                    unit1 = &cyk_table[i + x + 1][j - x - 1];
                    cost = unit0->cost[y];
                    cost += unit1->cost[0];

                    if (WFC_CHAR_IS_HANGUL_JAMO_CONSONANT_FIRST_ON(unit0->str[0]) == 0) {
                        continue;
                    }
                    if (WFC_CHAR_IS_HANGUL_JAMO_CONSONANT_FIRST_ON(unit1->str[0]) == 0) {
                        continue;
                    }

                    wfc_sys_nj_strncpy(tmp_buf, unit0->str[y], (WFC_UINT16)(x + 1));
                    wfc_sys_nj_strncpy((tmp_buf + x + 1), unit1->str[0], (WFC_UINT16)(j - x + 1));
                    tmp_buf[j + 1] = WFC_CHAR_NUL;

                    /* 同一の文字列をチェック */
                    exist = 0;
                    for (k = 0; k < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT; k++) {
                        if (cyk_table[i][j].str[k] == NULL) {
                            break;
                        } else if (wfc_sys_nj_strncmp(tmp_buf, cyk_table[i][j].str[k], (WFC_UINT16)(j + 1)) == 0) {
                            exist = 1;
                            break;
                        }
                    }
                    if (exist == 1) {
                        continue;
                    }

                    if (k < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT) {
                        /* 空き領域を作成 */
                        tmp = (WFC_CHAR*) wfc_sys_malloc((WFC_UINT32)((j + 2) * sizeof(WFC_CHAR)), wfc->func_allocator);
                        if (tmp == NULL) {
                            for (free_i = 0; free_i < len; free_i++) { /*NCH*/
                                for (free_j = 0; free_j < (len - free_i); free_j++) { /*NCH*/
                                    for (free_k = 0; free_k < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT; free_k++) { /*NCH*/
                                        if (cyk_table[free_i][free_j].str[free_k] != NULL) { /*NCH*/
                                            wfc_sys_free(cyk_table[free_i][free_j].str[free_k], wfc->func_allocator); /*NCH*/
                                        }
                                    }
                                }
                                wfc_sys_free(cyk_table[free_i], wfc->func_allocator); /*NCH*/
                            }
                            wfc_sys_free(cyk_table, wfc->func_allocator); /*NCH*/
                            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
                        }
                    } else {
                        /* 空きなし */
                        continue;
                    }

                    /* 保存 */
                    wfc_sys_nj_strncpy(tmp, unit0->str[y], (WFC_UINT16)(x + 1));
                    wfc_sys_nj_strncpy((tmp + x + 1), unit1->str[0], (WFC_UINT16)(j - x + 1));
                    tmp[j + 1] = WFC_CHAR_NUL;

                    cyk_table[i][j].str[k] = tmp;
                    cyk_table[i][j].cost[k] = cost;
                    cyk_table[i][j].pos[k] = unit0->pos[y];
                }
            }
        }
    }

    /* ソートしながら出力結果に格納 */
    cost = WFC_MAX_PARSE_COST;
    unit0 = &cyk_table[0][len - 1];
    /* まずコスト最小を探す */
    for (i = 0; (i < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT); i++) {
        if (unit0->str[i] == NULL) {
            break;
        }

        if (unit0->cost[i] < cost) {
            cost = unit0->cost[i];
            cursor = i;
        }
    }
    if (cost != WFC_MAX_PARSE_COST) {
        wfc_sys_nj_strncpy(output[0].str, unit0->str[cursor], len);
        output[0].str[len] = WFC_CHAR_NUL;
        output[0].cost = unit0->cost[cursor];
        output[0].pos = unit0->pos[cursor];
        previous = cursor;
        num++;
    }

    /* 2番目以降 */
    while ((num < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT) && (num < output_num)) {
        cost = WFC_MAX_PARSE_COST;
        for (i = 0; (i < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT); i++) {
            if (unit0->str[i] == NULL) {
                break;
            }

            if (unit0->cost[i] == unit0->cost[previous]) {
                if (i > previous) {
                    cursor = i;
                    break;
                }
            } else if ((unit0->cost[i] > unit0->cost[previous]) && (unit0->cost[i] < cost)) {
                cost = unit0->cost[i];
                cursor = i;
            }
        }

        if (cursor == previous) {
            break;
        }
        wfc_sys_nj_strncpy(output[num].str, unit0->str[cursor], len);
        output[num].str[len] = WFC_CHAR_NUL;
        output[num].cost = unit0->cost[cursor];
        output[num].pos = unit0->pos[cursor];
        previous = cursor;
        num++;
    }

    /* 作業領域解放 */
    for (i = 0; i < len; i++) {
        for (j = 0; j < (len - i); j++) {
            for (k = 0; k < WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT; k++) {
                if (cyk_table[i][j].str[k] != NULL) {
                    wfc_sys_free(cyk_table[i][j].str[k], wfc->func_allocator);
                }
            }
        }
        wfc_sys_free(cyk_table[i], wfc->func_allocator);
    }
    wfc_sys_free(cyk_table, wfc->func_allocator);

    return num;
}

/**
 * @brief 辞書更新関数
 *
 * <b>処理内容</b>
 *  - 辞書情報を更新する
 *
 * @param[in]        *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *src          更新元辞書データ
 * @param[in,out]    *dst          更新先辞書データ
 * @param[in]        max_cnt       最大登録数
 * @param[in]        type          辞書タイプ
 *                                   WFC_WORD_ADD_USER  : ユーザ辞書
 *                                   WFC_WORD_ADD_LEARN : 学習辞書
 *                                   WFC_WORD_ADD_GIJI  : 擬似辞書
 *
 * @retval    >=0    成功(単語登録数)
 * @retval     <0    異常
 *
 */
static WFC_INT16 wfc_i_update_dictionary(WFC_CLASS *wfc, WFC_UINT8 *src, WFC_UINT8 *dst, WFC_UINT16 max_cnt, WFC_UINT8 type) {
    NJ_CLASS        *iwnn;         /* NJ_CLASS領域     */
    NJ_DIC_SET      *dicset;       /* 辞書セット       */
    NJ_CURSOR       *cursor;       /* 検索カーソル     */
    NJ_WORD_INFO    *word_info;    /* 単語登録情報     */
    NJ_RESULT       result;        /* 処理結果         */
    WFC_INT16       ret;           /* 内部関数 戻り値  */
    WFC_INT16       i;             /* ループ変数       */
    WFC_UINT16      cnt = 0;       /* 単語数           */
    WFC_UINT16      err_cnt = 0;   /* 登録失敗数       */

    /* 各ポインタ取得 */
    wfc->search_info.iwnn = wfc->iwnn;
    iwnn = &(wfc->search_info.iwnn);
    dicset = &(wfc->search_info.dicset);
    cursor = &(wfc->search_info.cursor);

    /* 最大登録数分の単語登録情報領域を確保 */
    word_info = (NJ_WORD_INFO*)wfc_sys_malloc((WFC_UINT32)(sizeof(NJ_WORD_INFO) * max_cnt), wfc->func_allocator);
    if (word_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC); /*NCH*/
    }
    wfc_sys_memset(word_info, 0x00, (WFC_UINT32)(sizeof(NJ_WORD_INFO) * max_cnt));

    /* フィルターは使用しない */
    iwnn->option_data.phase1_filter = NULL;
    iwnn->option_data.phase1_option = NULL;
    iwnn->option_data.phase2_filter = NULL;
    iwnn->option_data.phase2_option = NULL;
    iwnn->option_data.phase3_filter = NULL;
    iwnn->option_data.phase3_option = NULL;

    /* 辞書セット設定(辞書頻度は設定不要) */
    wfc_sys_memset(dicset, 0x00, sizeof(NJ_DIC_SET));
    dicset->rHandle[NJ_MODE_TYPE_HENKAN] = wfc->active_dic_set_info->dicset.rHandle[NJ_MODE_TYPE_HENKAN];
    dicset->rHandle[NJ_MODE_TYPE_YOSOKU] = wfc->active_dic_set_info->dicset.rHandle[NJ_MODE_TYPE_YOSOKU];
    dicset->dic[0].handle = src;

    /* 検索条件設定 */
    wfc->input_stroke[0] = WFC_CHAR_NUL;
    wfc_sys_memset(cursor, 0x00, sizeof(NJ_CURSOR));
    cursor->cond.operation = NJ_CUR_OP_FORE;
    cursor->cond.mode      = NJ_CUR_MODE_REGIST;
    cursor->cond.ds        = dicset;
    cursor->cond.yomi      = wfc->input_stroke;

    /* 登録順で全単語検索 */
    ret = njx_search_word(iwnn, cursor);
    if (ret < 0) {
        wfc_sys_free(word_info, wfc->func_allocator); /*NCH*/
        return ret; /*NCH*/
    }

    /* 検索結果取得 */
    while ((ret = njx_get_word(iwnn, cursor, &result)) > 0) {
        ret = njx_get_word_info(iwnn, &result, &word_info[cnt]);
        if (ret < 0) {
            break; /*NCH*/
        }
        cnt++;
    }
    if (ret < 0) {
        wfc_sys_free(word_info, wfc->func_allocator); /*NCH*/
        return ret; /*NCH*/
    }

    /* 辞書セット設定 */
    dicset->dic[0].handle = dst;
    iwnn->dic_set = *dicset;

    /* 単語登録 */
    for (i = 0; i < cnt; i++) {
        ret = njx_add_word(iwnn, &word_info[i], type, (WFC_UINT8)word_info[i].connect);
        if (ret < 0) {
            err_cnt++;
        }
    }

    wfc_sys_free(word_info, wfc->func_allocator);

    /* 更新先データに登録できた数を返す */
    return (cnt - err_cnt);
}

/**
 * @brief 学習候補取得関数
 *
 * <b>処理内容</b>
 *  - 学習辞書の候補を読み長制限なしで指定数分取得する。
 *
 * @param[in,out]    *wfc     WFC_CLASS領域のポインタ
 * @param[in]        s_cnt    検索回数
 *
 * @retval    >=0   候補数
 * @retval    <0    異常
 *
 */
static WFC_INT16 wfc_i_get_learn_prediction(WFC_CLASS *wfc, WFC_UINT16 s_cnt) {
    WFC_CHAR   *pstroke = wfc->input_stroke;        /* フィルタ文字検索用 */
    WFC_CAND_ORDER_WORK_INFO *pinfo = &(wfc->cand_info.cand_order_info);
                                                    /* 予測候補順変更作業領域用 */
    NJ_DIC_SET dicset;                              /* 辞書セット */
    NJ_DIC_SET tmp_dicset;                          /* 一時保存用 */
    WFC_INT16  ret = 0;                             /* 戻り値用 */
    WFC_INT16  learn_dic_idx, learn_dic_uniq_idx;   /* 辞書インデックス */
    WFC_UINT16 loop_cnt;                            /* ループ処理用変数 */
    WFC_INT16  l_cnt = 0;                           /* 取得候補数 */
    WFC_UINT16 forecast_learn_num = 0;              /* 学習予測数 */
    WFC_UINT16 tmp_mode;                            /* 一時保存用 */
    WFC_UINT8  tmp_char_max;                        /* 一時保存用 */
    WFC_UINT8  dic_idx;                             /* 辞書インデックス */

    if ((wfc->predict_info.ainfo.mode & NJ_NO_LEARN) != 0) {
        return 0;
    }

    learn_dic_idx = wfc->active_dic_set_info->learn_dic_idx;
    learn_dic_uniq_idx = wfc->active_dic_set_info->learn_dic_uniq_idx;

    if ((learn_dic_idx < 0) && (learn_dic_uniq_idx < 0)) {
        /* 学習辞書がない場合、候補なし */
        return 0;
    }

    /* 学習候補取得用辞書セット 初期化 */
    wfc_sys_memset(&dicset, 0x00, sizeof(NJ_DIC_SET));

    /* 学習辞書とルール辞書、絞込予測検索用擬似辞書を設定 */
    if (learn_dic_idx >= 0) {
        dicset.dic[learn_dic_idx] = wfc->active_dic_set_info->dicset.dic[learn_dic_idx];
    }
    if (learn_dic_uniq_idx >= 0) {
        dicset.dic[learn_dic_uniq_idx] = wfc->active_dic_set_info->dicset.dic[learn_dic_uniq_idx];
    }
    for (dic_idx = 0; dic_idx < NJ_MAX_DIC; dic_idx++) {
        if (wfc->active_dic_set_info->dicset.dic[dic_idx].handle == (NJ_DIC_HANDLE)njex_pred_giji_dic) {
            dicset.dic[dic_idx] = wfc->active_dic_set_info->dicset.dic[dic_idx];
            break;
        }
    }
    dicset.rHandle[NJ_MODE_TYPE_HENKAN] = wfc->active_dic_set_info->dicset.rHandle[NJ_MODE_TYPE_HENKAN];
    dicset.rHandle[NJ_MODE_TYPE_YOSOKU] = wfc->active_dic_set_info->dicset.rHandle[NJ_MODE_TYPE_YOSOKU];

    /* 辞書セット 退避 */
    tmp_dicset = wfc->iwnn.dic_set;

    /* 辞書セット 変更 */
    NJ_SET_ENV(wfc->iwnn, dicset);

    /* 解析制限,最大読み文字数 退避 */
    tmp_mode = wfc->predict_info.ainfo.mode;
    tmp_char_max = wfc->predict_info.ainfo.char_max;

    /* 解析制限を設定 */
    wfc->predict_info.ainfo.mode |= (NJ_NO_RENBUN | NJ_NO_TANBUN | NJ_NO_ZEN);
    wfc->predict_info.ainfo.mode &= ~NJ_HEAD_CONV_ON;
    wfc->predict_info.ainfo.mode &= ~NJ_HEAD_CONV2_ON;

    /* 読み文字数制限なしを設定 */
    wfc->predict_info.ainfo.char_max = NJ_MAX_LEN;

    /* 検索開始 */
    for (loop_cnt = 0; ((loop_cnt < s_cnt) && (pinfo->learn_cnt < WFC_MAX_CAND_ORDER_LEARN_NUM)); loop_cnt++) {
        ret = njx_analyze(&(wfc->iwnn),
                          &(wfc->active_dic_set_info->variant_option),
                          (NJ_CHAR*)pstroke,
                          &(wfc->cand_info.learn_candidate[pinfo->learn_cnt]),
                          &(wfc->predict_info.ainfo));
        if (ret < 0) {
            /* 異常 */
            break; /*NCH*/
        } else if (ret == 0) {
            /* 候補取得完了 */
            break;
        } else {
        }

        if (NJ_GET_RESULT_DIC(wfc->cand_info.learn_candidate[pinfo->learn_cnt].operation_id) == NJ_DIC_LEARN) {
            if (NJ_GET_RESULT_FUNC(wfc->cand_info.learn_candidate[pinfo->learn_cnt].operation_id) == NJ_FUNC_SEARCH) {
                forecast_learn_num++;
            }

            pinfo->learn_index[pinfo->learn_cnt] = ((pinfo->learn_cnt) | WFC_CAND_BUF_LEARN);
            pinfo->learn_cnt++;
            l_cnt++;
            pstroke = NULL;
        }
    }

    /* 解析制限,最大読み文字数 復元 */
    wfc->predict_info.ainfo.mode = tmp_mode;
    wfc->predict_info.ainfo.char_max = tmp_char_max;

    /* 辞書セット 復元 */
    NJ_SET_ENV(wfc->iwnn, tmp_dicset);
    wfc->iwnn.environment.dics = NULL;

    if (ret < 0) {
        /* 異常 */
        return ret; /*NCH*/
    }

    if (forecast_learn_num > 0) {
        if (wfc->predict_info.ainfo.forecast_limit > 0) {
            /* 本関数での学習辞書内予測取得数分、 最大予測候補取得数を減らす */
            /* 本関数での学習辞書内予測取得数が最大予測候補取得数を超えることはない */
            wfc->predict_info.ainfo.forecast_limit -= forecast_learn_num;
        }

        if (wfc->predict_info.ainfo.forecast_learn_limit > 0) {
            /* 本関数での学習辞書内予測取得数分、 学習辞書内最大予測候補取得数を減らす */
            /* 本関数での学習辞書内予測取得数が学習辞書内最大予測候補取得数を超えることはない */
            wfc->predict_info.ainfo.forecast_learn_limit -= forecast_learn_num;
        }

        if (wfc->predict_info.ainfo.forecast_learn_limit < wfc->predict_info.ainfo.forecast_compound_limit) {
            /* 複合語予測学習最大候補取得数もあわせて調整する */
            wfc->predict_info.ainfo.forecast_compound_limit = wfc->predict_info.ainfo.forecast_learn_limit;
        }
    }

    return l_cnt;
}

#ifndef NJ_OPT_KATAKANA_CHECK_OFF
/**
 * @brief カタカナ候補の文字列比較判別
 *
 * <b>処理内容</b>
 *  - 指定した処理結果が期待するカナカナ候補文字列かを比較する
 *
 * @param[in]    *iwnn                   解析情報クラス
 * @param[in]    *p_result               処理結果
 * @param[in]    *expect_katakana_str    期待カタカナ候補文字列
 *
 * @retval     =1    期待カタカナ候補文字列と一致
 * @retval     =0    期待カタカナ候補文字列と不一致
 *
 */
static WFC_INT16 wfc_i_katakana_str_check(NJ_CLASS *iwnn, NJ_RESULT *p_result, NJ_CHAR *expect_katakana_str) {
    NJ_CHAR buf_cand[NJ_MAX_RESULT_LEN + NJ_TERM_SIZE];

    /* p_resultの表記文字列を取得 */
    if (njx_get_candidate(iwnn, p_result, buf_cand, sizeof(buf_cand)) > 0) {
        if (buf_cand[0] == *expect_katakana_str) {
            /* 処理速度のため、一文字目が一致する場合のみ文字列比較を行う */
            if (wfc_sys_nj_strcmp((WFC_UINT16*)buf_cand, (WFC_UINT16*)expect_katakana_str) == 0) {
                return 1;
            }
        }
    }

    return 0;
}
#endif /* NJ_OPT_KATAKANA_CHECK_OFF */

/**
 * @brief 学習候補の重複位置取得関数
 *
 * <b>処理内容</b>
 *  - 学習候補用の処理結果配列から重複位置のindexを取得する
 *
 * @param[in,out]    *wfc         WFC_CLASS領域のポインタ
 * @param[in]        *p_result    処理結果
 * @param[out]       *index       学習候補用の処理結果配列の重複位置index
 *
 * @retval     0    正常
 * @retval    <0    異常
 *
 */
static WFC_INT16 wfc_i_get_learn_duplicate_index(WFC_CLASS *wfc, NJ_RESULT *p_result, WFC_INT16 *index) {
    WFC_CAND  *pcand = &(wfc->cand_info);    /* 予測候補領域 */
    NJ_RESULT *learn_result;                 /* 学習処理結果 */
    WFC_CHAR  learn_cand_buf[NJ_MAX_RESULT_LEN + NJ_TERM_SIZE];
    WFC_CHAR  cand_buf[NJ_MAX_RESULT_LEN + NJ_TERM_SIZE];
    WFC_INT16 i;                             /* ループ処理用変数 */
    WFC_INT16 ret;

    /* 重複なしとして(-1)を入れておく */
    *index = (-1);
    if (pcand->cand_order_info.learn_cnt == 0) {
        return 0;
    }

    /* p_resultの表記文字列を取得 */
    ret = njx_get_candidate(&(wfc->iwnn), p_result, cand_buf, sizeof(cand_buf));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_CAND);
    }

    for (i = 0; i < pcand->cand_order_info.learn_cnt; i++) {
        if (!(WFC_IS_LEARN_INDEX(pcand->cand_order_info.learn_index[i]))) {
            /* 学習インデックスではない */
            continue;
        }

        learn_result = &(pcand->learn_candidate[i]);
        if (njx_get_candidate(&(wfc->iwnn), learn_result, learn_cand_buf, sizeof(learn_cand_buf)) > 0) {
            if (learn_cand_buf[0] == cand_buf[0]) {
                if (wfc_sys_nj_strcmp((WFC_UINT16 *)learn_cand_buf, (WFC_UINT16 *)cand_buf) == 0) {
                    /* 重複候補 */
                    *index = i;
                    return 0;
                }
            }
        }
    }

    return 0;
}

/**
 * @brief 予測候補順変更 優先候補確認関数
 *
 * <b>処理内容</b>
 *  - 予測候補順変更対象の候補かを確認し、位置を覚える
 *
 * @param[in,out]    *wfc         WFC_CLASSのポインタ
 * @param[in]        *p_result    処理結果
 * @param[in]        index        インデックス番号
 * @param[in]        optimize     予測候補最適化チェック変数
 *                                  0,1 : 無効
 *                                  2   : 有効
 * @param[in]        order        予測候補順変更チェック変数
 *                                  0 : 無効
 *                                  1 : 有効
 * @param[in,out]    *check_info  カタカナ候補判別用項目
 *
 * @retval    =1    優先候補である(候補表示順変更した候補)
 * @retval    =0    優先候補でない
 * @retval    <0    異常
 *
 */
static WFC_INT16 wfc_i_cand_order_check(WFC_CLASS *wfc, NJ_RESULT *p_result, WFC_UINT16 index, WFC_UINT8 optimize, WFC_UINT8 order, WFC_CAND_KATAKANA_CHECK_INFO *check_info) {
    WFC_CAND_ORDER_WORK_INFO *pinfo = &(wfc->cand_info.cand_order_info);
                                     /* 予測候補順変更作業領域用 */
    NJ_RESULT *p_rlt;                /* 各文節処理結果 */
    WFC_UINT32 op_result_func;       /* 関数種別 */
    WFC_UINT32 op_result_yomi;       /* 読み情報 */
    WFC_UINT16 stroke_len;           /* 読み文字数 */
    WFC_UINT16 stem_ylen = 0;        /* 自立語読み配列長 */
    WFC_UINT16 stem_klen = 0;        /* 自立語表記配列長 */
    WFC_UINT16 result_num;           /* 文節数 */
    WFC_INT16  ret;                  /* 戻り値用 */
    WFC_INT16  duplicate_index = 0;  /* 重複インデックス */
    WFC_UINT8  multiple_index;       /* 連文節変換インデックス */

    op_result_func = NJ_GET_RESULT_FUNC(p_result->operation_id);
    op_result_yomi = NJ_GET_RESULT_YOMI(p_result->operation_id);

    switch (op_result_func) {
    case NJ_FUNC_CONVERT_MULTIPLE:
        if (pinfo->renbun_start_index == WFC_CAND_ORDER_INDEX_NONE) {
            pinfo->renbun_start_index = index;
        }
        pinfo->conv_flg = 1;
        break;
    case NJ_FUNC_CONVERT_SINGLE:
    case NJ_FUNC_ZENKOUHO:
        pinfo->conv_flg = 1;
        break;
    default:
        break;
    }

    /* 1文節読み文字数 */
    stroke_len = (NJ_GET_YLEN_FROM_STEM(&(p_result->word)) + NJ_GET_YLEN_FROM_FZK(&(p_result->word)));

    if ((check_info->expect_katakana_check_flg > WFC_KATAKANA_CHECK_UNABLE) && (op_result_yomi == NJ_YOMI_ORIGINAL)) {
        if (op_result_func == NJ_FUNC_CONVERT_MULTIPLE) {
            /* 複数文節の自立語配列長を取得 */
            multiple_index = NJ_GET_MULTIPLE_INDEX(p_result->word_info);
            result_num = njf_get_keep_result(&(wfc->iwnn), op_result_func, op_result_yomi, multiple_index, &p_rlt);

            while (result_num-- > 0) {
                stem_ylen += NJ_GET_YLEN_FROM_STEM(&(p_rlt->word));
                stem_klen += NJ_GET_KLEN_FROM_STEM(&(p_rlt->word));
                p_rlt++;
            }
        } else {
            /* 自立語配列長を取得 */
            stem_ylen = NJ_GET_YLEN_FROM_STEM(&(p_result->word));
            stem_klen = NJ_GET_KLEN_FROM_STEM(&(p_result->word));
        }

        /* カタカナ候補の位置確認 */
        if ((stem_klen == RLT_GETREPRLEN(&(check_info->expect_katakana_result))) &&
            (stem_ylen == RLT_GETYOMILEN(&(check_info->expect_katakana_result)))) {
            /* 候補/読み文字列長が一致している場合 */
            if ((p_result->word.stem.info4 & NJ_FLG_WORD_STEM_KATAKANA) != 0) {
                /* 単語にカタカナ候補フラグが立っているなら、カタカナ候補として扱う */
                pinfo->katakana_index = index;
                /* カタカナ候補indexが更新されたので、チェックフラグをOFFにする */
                check_info->expect_katakana_check_flg = 0;
#ifndef NJ_OPT_KATAKANA_CHECK_OFF
            } else if ((check_info->expect_katakana_check_flg >= WFC_KATAKANA_CHECK_STRBUF) && (p_result->word.stem.loc.handle != NULL)) {
                /* 辞書毎にバージョンで追加のチェックを行う */
                switch (NJ_GET_DIC_TYPE_EX(p_result->word.stem.loc.type, p_result->word.stem.loc.handle)) {
                /* ndtoa作成辞書 */
                case NJ_DIC_TYPE_FUSION:                       /* 統合辞書 */
                    if (NJ_GET_DIC_VER(p_result->word.stem.loc.handle) <= NJ_DIC_VERSION2) {
                        /* 辞書バージョン 0x0002_0000以下 */
                        if (wfc_i_katakana_str_check(&(wfc->iwnn), p_result, check_info->expect_katakana_buf)) {
                            /* 表記文字列が一致するため、カタカナ候補として扱う */
                            pinfo->katakana_index = index;
                            /* カタカナ候補indexが更新されたので、チェックフラグをOFFにする */
                            check_info->expect_katakana_check_flg = 0;
                        }
                    }
                    break;
                case NJ_DIC_TYPE_FUSION_STORAGE:               /* 統合辞書(ストレージ辞書)               */
                    if (NJ_GET_DIC_VER(GET_STORAGE_CACHE_HEAD(p_result->word.stem.loc.handle)) <= NJ_DIC_VERSION2) {
                        /* 辞書バージョン 0x0002_0000以下 */
                        if (wfc_i_katakana_str_check(&(wfc->iwnn), p_result, check_info->expect_katakana_buf)) {
                            /* 表記文字列が一致するため、カタカナ候補として扱う */
                            pinfo->katakana_index = index;
                            /* カタカナ候補indexが更新されたので、チェックフラグをOFFにする */
                            check_info->expect_katakana_check_flg = 0;
                        }
                    }
                    break;
                /* exydtoa作成辞書 */
                case NJ_DIC_TYPE_EXT_YOMINASI:                 /* 拡張読み無し予測辞書                   */
                    if ((NJ_GET_DIC_VER(p_result->word.stem.loc.handle) == NJ_DIC_VERSION1) ||
                        (NJ_GET_DIC_VER(p_result->word.stem.loc.handle) == NJ_DIC_VERSION2)) {
                        if (wfc_i_katakana_str_check(&(wfc->iwnn), p_result, check_info->expect_katakana_buf)) {
                            /* 表記文字列が一致するため、カタカナ候補として扱う */
                            pinfo->katakana_index = index;
                            /* カタカナ候補indexが更新されたので、チェックフラグをOFFにする */
                            check_info->expect_katakana_check_flg = 0;
                        }
                    }
                    break;
                /* dtoa作成辞書 */
                case NJ_DIC_TYPE_JIRITSU:                      /* 自立語辞書                             */
                case NJ_DIC_TYPE_FZK:                          /* 付属語辞書                             */
                case NJ_DIC_TYPE_TANKANJI:                     /* 単漢字辞書                             */
                case NJ_DIC_TYPE_CUSTOM_COMPRESS:              /* 圧縮カスタマイズ辞書                   */
                case NJ_DIC_TYPE_STDFORE:                      /* 標準予測辞書                           */
                case NJ_DIC_TYPE_FORECONV:                     /* 予測変換辞書                           */
                case NJ_DIC_TYPE_YOMINASHI:                    /* 読み無し予測辞書                       */
                case NJ_DIC_TYPE_CUSTOM_INCOMPRESS:            /* 非圧縮カスタマイズ辞書                 */
                case NJ_DIC_TYPE_CUSTOM_INCOMPRESS_LEARN:      /* 非圧縮カスタマイズ辞書(学習辞書変更)   */
                    if (wfc_i_katakana_str_check(&(wfc->iwnn), p_result, check_info->expect_katakana_buf)) {
                        /* 表記文字列が一致するため、カタカナ候補として扱う */
                        pinfo->katakana_index = index;
                        /* カタカナ候補indexが更新されたので、チェックフラグをOFFにする */
                        check_info->expect_katakana_check_flg = 0;
                    }
                    break;
                default: /* その他の辞書の場合 */
                    break;
                }
#endif /* NJ_OPT_KATAKANA_CHECK_OFF */
            }
        }
    }

    if ((optimize == 2) || (order != 0)) {
        /* 予測候補最適化有効時 or 表示順変更有効時 */
        /* 学習候補の優先確認 */

        if ((pinfo->conv_flg == 0) && (NJ_GET_RESULT_DIC(p_result->operation_id) == NJ_DIC_LEARN)) {
            if (optimize == 2) {
                /* 読み長制限なしで取得済みでないかチェック(重複チェック) */
                ret = wfc_i_get_learn_duplicate_index(wfc, p_result, &duplicate_index);
                if (ret < 0) {
                    return ret;
                }
                if ((duplicate_index >= 0) && (duplicate_index < WFC_MAX_CAND_ORDER_LEARN_NUM)) {
                    /* インデックス上書き */
                    pinfo->learn_index[duplicate_index] = index;
                    return 0;
                }
            }

            if (pinfo->learn_cnt < WFC_MAX_CAND_ORDER_LEARN_NUM) {
                /* 学習候補用インデックスに保存 */
                pinfo->learn_index[pinfo->learn_cnt] = index;
                pinfo->learn_cnt++;
                return 1;
            }
        }
    }

    if (order != 0) {
        /* 表示順変更有効時 */
        /* 予測候補、変換候補の優先確認 */

        if ((stroke_len == wfc->input_stroke_len) &&
            (op_result_yomi == NJ_YOMI_ORIGINAL)) {
            /* 読み長完全一致であり、あいまいや補正でない候補 */

            if (pinfo->conv_flg == 0) {
                if (pinfo->pred_cand_cnt < WFC_MAX_CAND_ORDER_PRED_NUM) {
                    if (NJ_GET_RESULT_DIC(p_result->operation_id) == NJ_DIC_LEARN) {
                        /* 学習候補優先数を超えて、読み文字数が入力と一致するとき、予測候補優先内に含める */
                        pinfo->pred_index[pinfo->pred_cand_cnt] = index;
                        pinfo->pred_cand_cnt++;
                        return 1;
                    }

                    if ((op_result_func == NJ_FUNC_SEARCH) &&
                        (p_result->word.stem.hindo >= WFC_CAND_ORDER_PRED_HINDO)) {
                        /* 予測候補用インデックスに保存 */
                        pinfo->pred_index[pinfo->pred_cand_cnt] = index;
                        pinfo->pred_cand_cnt++;
                        return 1;
                    }
                }
            } else {
                if ((pinfo->conv_cand_cnt < WFC_MAX_CAND_ORDER_CONV_NUM) &&
                    ((op_result_func == NJ_FUNC_ZENKOUHO) || (op_result_func == NJ_FUNC_CONVERT_MULTIPLE)) &&
                    (NJ_GET_GIJI_BIT(p_result->operation_id) != NJ_TYPE_GIJI_BIT)) {

                    /* 変換候補用インデックスに保存 */
                    pinfo->conv_index[pinfo->conv_cand_cnt] = index;
                    pinfo->conv_cand_cnt++;
                    return 1;
                }
            }
        }
    }

    if (wfc->predict_info.ainfo.mode & NJ_PARTICLE_COMPLEMENT_YOSOKU_ON) {
        /* 助詞補完予測擬似候補の優先確認 */
        if (op_result_yomi == NJ_YOMI_PARTICLE_COMPLEMENT) {
            if (pinfo->pcp_start_index == WFC_CAND_ORDER_INDEX_NONE) {
                pinfo->pcp_start_index = index;
            }
            pinfo->pcp_cand_cnt++;
            return 1;
        }
    }

    if (wfc->predict_info.ainfo.mode & NJ_CONTROL_CONV_ON) {
        /* 不自然な変換抑制擬似候補の優先確認 */
        if (op_result_yomi == NJ_YOMI_CTRLCONV) {
            if (pinfo->ctrlconv_start_index == WFC_CAND_ORDER_INDEX_NONE) {
                pinfo->ctrlconv_start_index = index;
            }
            pinfo->ctrlconv_cand_flag = 1;
            return 1;
        }
    }

    return 0;
}

/**
 * @brief 予測候補順変更 候補リストのインデックステーブル作成
 *
 * <b>処理内容</b>
 *  - 候補リストのインデックステーブルを作成する
 *
 * @param[in,out]    *wfc         WFC_CLASSのポインタ
 * @param[in]        cand_num     候補リストの処理結果数
 *
 * @retval    >=0    予測候補数
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_set_index(WFC_CLASS *wfc, WFC_UINT16 cand_num) {
    WFC_CAND *pcand = &(wfc->cand_info);
    WFC_CAND_ORDER_WORK_INFO *pinfo = &(wfc->cand_info.cand_order_info);
    WFC_UINT16 i, j, k;
    WFC_UINT16 unused_idx, cnt;
    WFC_UINT16 tmp_l_cnt, tmp_p_cnt, tmp_c_cnt, tmp_kata_idx, tmp_renbun_idx;
    WFC_UINT16 pred_conv_cnt = 0;
    WFC_UINT16 use_cnt = 0;
    WFC_UINT16 spec_kata_idx = 0;
    WFC_UINT16 total_cand_num;

    if ((pinfo->learn_cnt == 0) && (pinfo->pred_cand_cnt == 0) && (pinfo->conv_cand_cnt == 0) &&
        (pinfo->katakana_index == WFC_CAND_ORDER_INDEX_NONE) && (pinfo->pcp_cand_cnt == 0) && (pinfo->ctrlconv_cand_flag == 0)) {
        /* インデックステーブル作成不要 */
        return cand_num;
    }

    tmp_l_cnt = pinfo->learn_cnt;
    tmp_p_cnt = pinfo->pred_cand_cnt;
    tmp_c_cnt = pinfo->conv_cand_cnt;
    tmp_kata_idx = pinfo->katakana_index;
    if ((pinfo->pcp_cand_cnt == 0) && (pinfo->ctrlconv_cand_flag == 0)) {
        /* 助詞補完予測候補及び不自然な変換抑制候補のインデックス保存処理を行わない */
        tmp_renbun_idx = WFC_CAND_ORDER_INDEX_NONE;
    } else {
        tmp_renbun_idx = pinfo->renbun_start_index;
    }
    total_cand_num = cand_num;

    if (pinfo->katakana_order_pos != 0) {
        /* カタカナ候補表示指定位置(katakana_order_pos:one-based) */
        spec_kata_idx = (pinfo->katakana_order_pos - 1);
    }

    j = 0;
    for (k = 0; k < cand_num; k++) {
        if (pred_conv_cnt == WFC_MAX_CAND_ORDER_PRED_CONV_NUM) {
            /* 予測候補と変換候補の表示順変更最大数に達した */
            tmp_p_cnt = 0;
            tmp_c_cnt = 0;
        }

        if ((k == spec_kata_idx) &&
            (tmp_kata_idx != WFC_CAND_ORDER_INDEX_NONE)) {
            /* カタカナ */
            for (i = 0; i < spec_kata_idx; i++) {
                if ((WFC_IS_LEARN_INDEX(pcand->cand_order_index[i]) == 0) &&
                    (WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[i]) == tmp_kata_idx)) {
                    /* カタカナ取得済み */
                    tmp_kata_idx = WFC_CAND_ORDER_INDEX_NONE;
                    break;
                }
            }

            if (i == spec_kata_idx) {
                /* カタカナ未取得 */
                if (tmp_kata_idx >= spec_kata_idx) {
                    /* 元の候補順がカタカナ指定位置以降 */
                    WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[k], tmp_kata_idx);
                    pcand->cand_order_index[tmp_kata_idx] |= WFC_CAND_BUF_USED;
                    tmp_kata_idx = WFC_CAND_ORDER_INDEX_NONE;
                    continue;
                } else {
                    /* 元の候補順がカタカナ指定位置より前 */
                    /* ここまでにインデックステーブルにいれた数を覚えておく */
                    cnt = use_cnt;

                    /* カタカナ候補表示位置を調べる */
                    for (i = 0; i <= tmp_kata_idx; i++) {
                        if (!(pcand->cand_order_index[i] & WFC_CAND_BUF_USED)) {
                            if ((cnt < spec_kata_idx) && (i < tmp_kata_idx)) {
                                cnt++;
                            } else {
                                WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[cnt], tmp_kata_idx);
                                pcand->cand_order_index[tmp_kata_idx] |= WFC_CAND_BUF_USED;
                                tmp_kata_idx = WFC_CAND_ORDER_INDEX_NONE;
                                break;
                            }
                        }
                    }
                    if (cnt == spec_kata_idx) {
                        /* カタカナ候補表示指定の場合 */
                        continue;
                    }
                }
            }
        }

        if (tmp_l_cnt > 0) {
            /* 学習候補 */

            while (tmp_l_cnt > 0) {
                j = (pinfo->learn_cnt - tmp_l_cnt);

                if (WFC_IS_LEARN_INDEX(pinfo->learn_index[j])) {
                    /* learn_candidateのインデックスの場合、インデックステーブルに追加 */
                    WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[k], pinfo->learn_index[j]);

                    /* learn_candidateのインデックスのため、学習ビットを立てる */
                    pcand->cand_order_index[k] |= WFC_CAND_BUF_LEARN;
                    use_cnt++;
                    tmp_l_cnt--;
                    total_cand_num++;
                    break;
                }

                if (!(pcand->cand_order_index[pinfo->learn_index[j]] & WFC_CAND_BUF_USED)) {
                    /* 使用済みバッファでない場合、インデックステーブルに追加 */
                    WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[k], pinfo->learn_index[j]);

                    /* candidateのインデックスのため、使用済みバッファに変更 */
                    pcand->cand_order_index[pinfo->learn_index[j]] |= WFC_CAND_BUF_USED;
                    use_cnt++;
                    tmp_l_cnt--;
                    break;
                }
                tmp_l_cnt--;
            }

            if (WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[k]) != WFC_CAND_ORDER_INDEX_NONE) {
                /* 配列要素に格納済み */
                continue;
            }
        }

        if (tmp_p_cnt > 0) {
            /* 予測候補 */
            while (tmp_p_cnt > 0) {
                j = (pinfo->pred_cand_cnt - tmp_p_cnt);
                if (!(pcand->cand_order_index[pinfo->pred_index[j]] & WFC_CAND_BUF_USED)) {
                    /* 使用済みバッファでない場合、インデックステーブルに追加 */
                    WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[k], pinfo->pred_index[j]);
                    pcand->cand_order_index[pinfo->pred_index[j]] |= WFC_CAND_BUF_USED;
                    use_cnt++;
                    pred_conv_cnt++;
                    tmp_p_cnt--;
                    break;
                }
                tmp_p_cnt--;
            }
            if (WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[k]) != WFC_CAND_ORDER_INDEX_NONE) {
                /* 配列要素に格納済み */
                continue;
            }
        }

        if (tmp_c_cnt > 0) {
            /* 変換候補 */
            while (tmp_c_cnt > 0) {
                j = (pinfo->conv_cand_cnt - tmp_c_cnt);
                if (!(pcand->cand_order_index[pinfo->conv_index[j]] & WFC_CAND_BUF_USED)) {
                    /* 使用済みバッファでない場合、インデックステーブルに追加 */
                    WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[k], pinfo->conv_index[j]);
                    pcand->cand_order_index[pinfo->conv_index[j]] |= WFC_CAND_BUF_USED;
                    use_cnt++;
                    pred_conv_cnt++;
                    tmp_c_cnt--;
                    break;
                }
                tmp_c_cnt--;
            }
            if (WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[k]) != WFC_CAND_ORDER_INDEX_NONE) {
                /* 配列要素に格納済み */
                continue;
            }
        }

        if (tmp_kata_idx == WFC_CAND_ORDER_INDEX_NONE) {
            /* 学習, 予測, 変換, カタカナ処理完了 */
            break;
        }
    }

    if (total_cand_num > NJ_MAX_CANDIDATE) {
        total_cand_num = NJ_MAX_CANDIDATE;
    }

    /* 助詞補完予測擬似候補 + 残りを格納 */
    unused_idx = 0;
    for (k = 0; k < total_cand_num; k++) {
        if (WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[k]) != WFC_CAND_ORDER_INDEX_NONE) {
            /* 配列要素に格納済み */
            continue;
        }

        for (i = unused_idx; i < total_cand_num; i++) {
            if (pcand->cand_order_index[i] & WFC_CAND_BUF_USED) {
                continue;
            }
            break;
        }
        unused_idx = i;

        if (unused_idx == tmp_renbun_idx) {
            /* 助詞補完予測擬似候補 */
            for (j = 0; j < pinfo->pcp_cand_cnt; j++) {
                WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[k], (pinfo->pcp_start_index + j));
                pcand->cand_order_index[pinfo->pcp_start_index + j] |= WFC_CAND_BUF_USED;

                if ((j + 1) != pinfo->pcp_cand_cnt) {
                    /* 次にインデックスを格納する場所を調べる */
                    for (cnt = (k + 1); cnt < total_cand_num; cnt++) {
                        if (WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[cnt]) == WFC_CAND_ORDER_INDEX_NONE) {
                            /* 配列要素に未格納 */
                            break;
                        }
                    }
                    k = cnt;
                    if (k == total_cand_num) {
                        break; /*NCH*/
                    }
                }
            }

            /* 不自然な変換抑制擬似候補 */
            if (pinfo->ctrlconv_cand_flag == 1) {
                /* 助詞補完予測候補がある場合、次にインデックスを格納する場所を調べる */
                if (pinfo->pcp_cand_cnt != 0) {
                    for (cnt = (k + 1); cnt < total_cand_num; cnt++) {
                        if (WFC_GET_CAND_ORDER_INDEX(pcand->cand_order_index[cnt]) == WFC_CAND_ORDER_INDEX_NONE) {
                            /* 配列要素に未格納 */
                            break;
                        }
                    }
                    k = cnt;
                }

                if (k < total_cand_num) {
                    WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[k], (pinfo->ctrlconv_start_index));
                    pcand->cand_order_index[pinfo->ctrlconv_start_index] |= WFC_CAND_BUF_USED;
                    j++;
                }
            }

            /* 助詞補完予測擬似候補及び不自然な変換抑制擬似候補のインデックス格納完了 */
            if (j >= (pinfo->pcp_cand_cnt + pinfo->ctrlconv_cand_flag)) {
                tmp_renbun_idx = WFC_CAND_ORDER_INDEX_NONE;
            }
        } else {
            /* 残りの候補 */
            WFC_SET_CAND_ORDER_INDEX(pcand->cand_order_index[k], unused_idx);
            unused_idx++;
        }
    }

    return total_cand_num;
}

/**
 * @brief 曖昧文字セット情報 追加API
 *
 * <b>処理内容</b>
 *  - スワイプ入力情報に曖昧文字セット情報を追加する。
 *
 * @param[in]           *nj_charset     曖昧文字セット
 * @param[in,out]       *swipe_input    内部用スワイプ入力情報のポインタ
 *
 * @retval    0x0000    正常終了
 * @retval    0x0001    正常終了（正規表現パターン最大文字列長超過終了）
 * @retval    0x0002    正常終了（検索キー最大格納数超過終了）
 * @retval    <0        エラー（正規表現パターンの文字列が不正）
 *
 * @note
 *  - 曖昧文字セットが設定されていること
 *
 */
static WFC_INT16 wfc_i_add_swipe_flexible_info(NJ_CHARSET *nj_charset, WFC_SWIPE_INPUT_WORK *swipe_input) {
    WFC_SWIPE_INPUT_WORK swipe_info_with_flexible;              /* 処理用スワイプ入力情報 */
    WFC_UINT16  regex_string_len;                               /* 正規表現パターン文字列長 */
    WFC_UINT16  search_bracket_offset;                          /* 大括弧の捜索用 */
    WFC_UINT16  i, j;                                           /* ループ処理用 */
    WFC_UINT16  searched_string_len;                            /* 検索済み文字列カウント */
    WFC_CHAR   *search_key_ptr;                                 /* 処理用文字列ポインタ */
    WFC_CHAR   *regex_string_head_ptr;                          /* 正規表現パターン 先頭ブロックのポインタ */
    WFC_CHAR   *regex_string_end_ptr;                           /* 正規表現パターン 末尾ブロックのポインタ */
    WFC_CHAR   *regex_string_ptr;                               /* 正規表現パターンのポインタ 処理用 */
    WFC_UINT8   aimai_set_len;                                  /* 曖昧セット情報の文字列長 */
    WFC_UINT8   len;                                            /* 処理用文字列長 */
    WFC_UINT8   r_bracket_flg = 0;                              /* 大括弧閉じ発見用 */
    WFC_UINT8   ret = 0;                                        /* 戻り値 */
    WFC_UINT8   k;                                              /* ループ処理用 */
    WFC_UINT8   aimai_set_match_cnt;                            /* 曖昧文字セット情報の一致数をカウント */
    WFC_UINT16  match_aimai_set_index[WFC_SWIPE_MAX_ADD_SEARCH_KEY_SET];    /* 追加する曖昧文字セットの情報の配列番号 */
                                                                            /* 配列数はeXtension内の検索キー最大値とWFC内の処理用検索キー最大値の差 */

    wfc_sys_memset(&(swipe_info_with_flexible), 0x00, sizeof(WFC_SWIPE_INPUT_WORK));
    wfc_sys_memset(match_aimai_set_index, 0x00, sizeof(match_aimai_set_index));


    /* 処理用作業領域へ検索キーセット情報をコピー */
    swipe_info_with_flexible.search_key_set_size = swipe_input->search_key_set_size;
    for (i = 0; i < swipe_info_with_flexible.search_key_set_size; i++) {
        wfc_sys_nj_strcpy((WFC_CHAR*)(swipe_info_with_flexible.search_key_set[i].key_string), (WFC_CHAR*)(swipe_input->search_key_set[i].key_string));
        swipe_info_with_flexible.search_key_set[i].key_score = swipe_input->search_key_set[i].key_score;
    }

    /* 検索キーの先頭文字へ曖昧文字セット情報を追加 */
    aimai_set_match_cnt = 0;
    for (i = 0; (i < nj_charset->charset_count) && (!(ret & WFC_SWIPE_ADD_FLEXIBLE_SEARCH_KEY_SET_OVER)) && (aimai_set_match_cnt < WFC_SWIPE_MAX_ADD_SEARCH_KEY_SET); i++) {
        for (j = 0; j < swipe_info_with_flexible.search_key_set_size; j++) {

            /* 検索キー最大格納数チェック */
            if (swipe_input->search_key_set_size >= WFC_SWIPE_INTERNAL_MAX_SEARCH_KEY_SET) {
                ret |= WFC_SWIPE_ADD_FLEXIBLE_SEARCH_KEY_SET_OVER;
                break;
            }
            /* 曖昧文字セット情報の一致数チェック */
            if (aimai_set_match_cnt >= WFC_SWIPE_MAX_ADD_SEARCH_KEY_SET) {
                break;
            }

            len = WFC_CHAR_LEN((WFC_CHAR*)(swipe_info_with_flexible.search_key_set[j].key_string));
            /* 検索キーの先頭文字と正規表現先頭ブロック処理で保持した曖昧文字情報を比較し、一致した文字を検索キーセットへ追加 */
            if (wfc_sys_nj_strncmp((WFC_CHAR*)(swipe_info_with_flexible.search_key_set[j].key_string), (WFC_CHAR*)(nj_charset->from[i]), len) == 0) {

                search_key_ptr = (WFC_CHAR*)(swipe_input->search_key_set[swipe_input->search_key_set_size].key_string);
                aimai_set_len = WFC_CHAR_LEN((WFC_CHAR*)(nj_charset->to[i]));
                /* 検索キーセットの最後尾に、一致した曖昧文字セットのtoと検索キーの末尾を追加 */
                wfc_sys_nj_strcpy(search_key_ptr, (WFC_CHAR*)(nj_charset->to[i]));
                search_key_ptr += aimai_set_len;
                wfc_sys_nj_strcpy(search_key_ptr, ((WFC_CHAR*)(swipe_info_with_flexible.search_key_set[j].key_string) + len));
                swipe_input->search_key_set[swipe_input->search_key_set_size].key_score = swipe_info_with_flexible.search_key_set[j].key_score;

                /* 一致した曖昧文字セットの配列番号を保持 */
                /* 保持する文字を重複させない */
                if ((aimai_set_match_cnt == 0) || (match_aimai_set_index[aimai_set_match_cnt - 1] != i)) {
                    match_aimai_set_index[aimai_set_match_cnt] = i;
                    aimai_set_match_cnt++;
                }
                swipe_input->search_key_set_size++;
            }
        }
    }

    /* 正規表現の大括弧開始位置を捜索 */
    regex_string_ptr = (WFC_CHAR*)(swipe_input->regex_string);
    regex_string_len = wfc_sys_nj_strlen(regex_string_ptr);
    for (search_bracket_offset = 0; search_bracket_offset < regex_string_len; ) {
        len = WFC_CHAR_LEN(regex_string_ptr);
        if (WFC_REG_CHAR_L_BRACKET == *regex_string_ptr) {
            regex_string_ptr++;
            search_bracket_offset++;
            break;
        }
        regex_string_ptr += len;
        search_bracket_offset += len;
    }

    /* 正規表現文字列に大括弧開始が存在しない */
    if (search_bracket_offset == regex_string_len) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_REGEX_STRING);
    }

    /* 正規表現パターンの先頭ブロックへ曖昧文字セット情報追加 */
    searched_string_len = search_bracket_offset;
    while (searched_string_len < regex_string_len) {
        if (WFC_REG_CHAR_R_BRACKET == *regex_string_ptr) {
            r_bracket_flg = 1;
            break;
        }
        len = WFC_CHAR_LEN(regex_string_ptr);

        /* 曖昧文字セット数分、一文字ずつ比較 */
        for (i = 0; (i < aimai_set_match_cnt) && (!(ret & WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG)); i++) {
            if (wfc_sys_nj_strncmp((WFC_CHAR*)(nj_charset->from[match_aimai_set_index[i]]), regex_string_ptr, len) == 0) {
                aimai_set_len = WFC_CHAR_LEN((WFC_CHAR*)(nj_charset->to[match_aimai_set_index[i]]));

                /* 正規表現パターン最大文字列長チェック */
                if ((regex_string_len + aimai_set_len) >= WFC_SWIPE_INTERNAL_MAX_REGEX_PATTERN_LEN) {
                    ret |= WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG;
                    break;
                }

                /* 正規表現パターン内で一致した文字から最後尾まで一時的に退避 */
                wfc_sys_nj_strcpy((WFC_CHAR*)(swipe_info_with_flexible.regex_string), regex_string_ptr);
                /* 正規表現パターン内で一致した文字の場所に曖昧文字セットのtoを追加 */
                wfc_sys_nj_strcpy(regex_string_ptr, (WFC_CHAR*)(nj_charset->to[match_aimai_set_index[i]]));
                regex_string_ptr += aimai_set_len;
                wfc_sys_nj_strcpy(regex_string_ptr, (WFC_CHAR*)(swipe_info_with_flexible.regex_string));

                regex_string_len += aimai_set_len;
                searched_string_len += aimai_set_len;
            }
        }
        /* 比較した文字要素分を加算 */
        regex_string_ptr += len;
        searched_string_len += len;
    }
    /* 先頭ブロックの大括弧閉じのポインタを保持 */
    regex_string_head_ptr = regex_string_ptr;

    /* 先頭ブロックに大括弧閉じがない場合、曖昧文字セット情報設定終了 */
    if (r_bracket_flg != 1) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_REGEX_STRING);
    }

    /* 正規表現超過している場合、曖昧文字セット情報設定終了 */
    if (ret & WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG) {
        return WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG;
    }

    regex_string_len = wfc_sys_nj_strlen((WFC_UINT16*)(swipe_input->regex_string));
    regex_string_ptr = (WFC_CHAR*)(swipe_input->regex_string) + regex_string_len;
    /* 正規表現パターンの末尾から大括弧の終了位置を捜索 */
    for (i = regex_string_len; i > 0;) {
        if (WFC_REG_CHAR_R_BRACKET == *regex_string_ptr) {
            break;
        }
        len = WFC_CHAR_BACK_LEN(regex_string_ptr);
        regex_string_ptr -= len;
        i -= len;
    }

    /* 正規表現パターン内のブロックが1つである場合、曖昧文字セット情報設定終了 */
    if (regex_string_head_ptr == regex_string_ptr) {
        return WFC_SWIPE_ADD_FLEXIBLE_SUCCESS;
    }

    /* 検索キーの末尾へ曖昧文字セット情報追加 */
    wfc_sys_memset(match_aimai_set_index, 0x00, sizeof(match_aimai_set_index));
    aimai_set_match_cnt = 0;
    for (i = 0;(i < nj_charset->charset_count) && (!(ret & WFC_SWIPE_ADD_FLEXIBLE_SEARCH_KEY_SET_OVER)) && (aimai_set_match_cnt < WFC_SWIPE_MAX_ADD_SEARCH_KEY_SET); i++) {
        for (j = 0; j < swipe_input->search_key_set_size; j++) {

            /* 検索キー最大格納数チェック */
            if (swipe_input->search_key_set_size >= WFC_SWIPE_INTERNAL_MAX_SEARCH_KEY_SET) {
                ret |= WFC_SWIPE_ADD_FLEXIBLE_SEARCH_KEY_SET_OVER;
                break;
            }
            /* 曖昧文字セット情報の一致数チェック */
            if (aimai_set_match_cnt >= WFC_SWIPE_MAX_ADD_SEARCH_KEY_SET) {
                break;
            }

            len = WFC_CHAR_LEN((WFC_CHAR*)(swipe_input->search_key_set[j].key_string));
            aimai_set_len = WFC_CHAR_LEN((WFC_CHAR*)(nj_charset->from[i]));
            /* 検索キーの末尾を比較対象にするため、"+ len"を行う */
            if (wfc_sys_nj_strncmp((WFC_CHAR*)(nj_charset->from[i]), ((WFC_CHAR*)(swipe_input->search_key_set[j].key_string) + len), aimai_set_len) == 0) {

                aimai_set_len = WFC_CHAR_LEN((WFC_CHAR*)(nj_charset->to[i]));
                j++;
                /* 一致した検索キー以降を一時的に退避 */
                for (k = 0; k < (swipe_input->search_key_set_size - j); k++) {
                    wfc_sys_nj_strcpy((WFC_CHAR*)(swipe_info_with_flexible.search_key_set[k].key_string), (WFC_CHAR*)(swipe_input->search_key_set[j + k].key_string));
                    swipe_info_with_flexible.search_key_set[k].key_score = swipe_input->search_key_set[j + k].key_score;
                }

                /* 一致した検索キーの後方に一致した検索キーの先頭文字と曖昧文字セットのtoを追加 */
                search_key_ptr = (WFC_CHAR*)(swipe_input->search_key_set[j].key_string);
                wfc_sys_nj_strncpy(search_key_ptr, (WFC_CHAR*)(swipe_input->search_key_set[j - 1].key_string), len);
                search_key_ptr += len;
                wfc_sys_nj_strcpy(search_key_ptr, (WFC_CHAR*)(nj_charset->to[i]));
                swipe_input->search_key_set[j].key_score = swipe_input->search_key_set[j - 1].key_score;

                /* 退避させていた検索キーを追加した後方へ連結 */
                for (k = 0; k < (swipe_input->search_key_set_size - j); k++) {
                    wfc_sys_nj_strcpy((WFC_CHAR*)(swipe_input->search_key_set[j + 1 + k].key_string), (WFC_CHAR*)(swipe_info_with_flexible.search_key_set[k].key_string));
                    swipe_input->search_key_set[j + 1 + k].key_score = swipe_info_with_flexible.search_key_set[k].key_score;
                }
                swipe_input->search_key_set_size++;

                /* 一致した曖昧文字セットの配列番号を保持 */
                /* 保持する文字を重複させない */
                if ((aimai_set_match_cnt == 0) || (match_aimai_set_index[aimai_set_match_cnt - 1] != i)) {
                    match_aimai_set_index[aimai_set_match_cnt] = i;
                    aimai_set_match_cnt++;
                }
            }
        }
    }

    regex_string_ptr--;

    wfc_sys_memset(swipe_info_with_flexible.regex_string, 0x00, sizeof(swipe_info_with_flexible.regex_string));
    /* 正規表現パターンの末尾ブロックへ曖昧文字セット情報追加 */
    while ((WFC_CHAR*)regex_string_head_ptr < (WFC_CHAR*)regex_string_ptr) {
        if (WFC_REG_CHAR_L_BRACKET == *regex_string_ptr) {
            break;
        }

        len = WFC_CHAR_BACK_LEN(regex_string_ptr);
        /* サロゲートペア文字判定 */
        if (len == 2) {
            regex_string_ptr--;
        }

        /* 曖昧文字セット数分、一文字ずつ比較 */
        for (i = 0; (i < aimai_set_match_cnt) && (!(ret & WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG)); i++) {
            /* 曖昧文字セット情報fromと正規表現末尾ブロックの最後尾から一文字ずつ比較 */
            if (wfc_sys_nj_strncmp(nj_charset->from[match_aimai_set_index[i]], regex_string_ptr, len) == 0) {
                aimai_set_len = WFC_CHAR_LEN(nj_charset->to[match_aimai_set_index[i]]);

                /* 正規表現パターン最大文字列長チェック */
                if ((regex_string_len + aimai_set_len) >= WFC_SWIPE_INTERNAL_MAX_REGEX_PATTERN_LEN) {
                    ret |= WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG;
                    break;
                }

                regex_string_ptr += len;
                /* 正規表現パターン内で一致した文字以降をコピー */
                wfc_sys_nj_strcpy((WFC_CHAR*)(swipe_info_with_flexible.regex_string), regex_string_ptr);
                /* 正規表現パターン内で一致した文字の後方に曖昧文字セットのtoをコピー */
                wfc_sys_nj_strcpy(regex_string_ptr, (WFC_CHAR*)(nj_charset->to[match_aimai_set_index[i]]));
                wfc_sys_nj_strcpy((regex_string_ptr + aimai_set_len), (WFC_CHAR*)(swipe_info_with_flexible.regex_string));
                regex_string_ptr -= len;
                regex_string_len += aimai_set_len;
            }
        }
        /* 比較対象の文字を変更 */
        regex_string_ptr--;
    }
    /* 末尾ブロックの大括弧開始ポインタを保持 */
    regex_string_end_ptr = regex_string_ptr;

    /* 末尾ブロックの大括弧開始が見つからない場合、曖昧文字セット情報設定終了 */
    if ((WFC_CHAR*)regex_string_head_ptr >= (WFC_CHAR*)regex_string_end_ptr) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_REGEX_STRING);
    }

    /* 正規表現超過している場合、曖昧文字セット情報設定終了 */
    if (ret & WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG) {
        return WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG;
    }

    /* regex_string_head_ptrから大括弧の開始位置を捜索 */
    regex_string_len = wfc_sys_nj_strlen((WFC_UINT16*)(swipe_input->regex_string));
    regex_string_ptr = regex_string_head_ptr;
    while (regex_string_ptr < regex_string_end_ptr) {
        len = WFC_CHAR_LEN(regex_string_ptr);
        if (WFC_REG_CHAR_L_BRACKET == *regex_string_ptr) {
            break;
        }
       regex_string_ptr += len;
    }

    /* 中間ブロックがない場合、曖昧文字セット情報設定終了 */
    if (regex_string_ptr == regex_string_end_ptr) {
        return WFC_SWIPE_ADD_FLEXIBLE_SUCCESS;
    }

    regex_string_ptr++;
    wfc_sys_memset(swipe_info_with_flexible.regex_string, 0x00, sizeof(swipe_info_with_flexible.regex_string));
    /* 正規表現パターンの中間ブロックへ曖昧文字セット情報追加 */
    /* 末尾ブロックの大括弧閉じポインタまで回す */
    while (regex_string_ptr < regex_string_end_ptr) {
        if (WFC_REG_CHAR_R_BRACKET == *regex_string_ptr) {
            regex_string_ptr++;
            while ((WFC_REG_CHAR_L_BRACKET != *regex_string_ptr) && (regex_string_ptr < regex_string_end_ptr)) {
                len = WFC_CHAR_LEN(regex_string_ptr);
                regex_string_ptr += len;
            }
            if (regex_string_ptr >= regex_string_end_ptr) {
                break;
            }
            regex_string_ptr++;
            continue;
        }

        /* 曖昧文字セット数分、正規表現パターンの文字と比較 */
        len = WFC_CHAR_LEN(regex_string_ptr);
        for (j = 0; j < nj_charset->charset_count; j++) {
            if (wfc_sys_nj_strncmp((WFC_CHAR*)(nj_charset->from[j]), regex_string_ptr, len) == 0) {
                aimai_set_len = WFC_CHAR_LEN((WFC_CHAR*)(nj_charset->to[j]));

                /* 正規表現パターン最大文字列長チェック */
                if ((regex_string_len + aimai_set_len) >= WFC_SWIPE_INTERNAL_MAX_REGEX_PATTERN_LEN) {
                    return WFC_SWIPE_ADD_FLEXIBLE_REGEXP_STRING_TOO_LONG;
                }

                /* 正規表現パターン内で一致した文字から最後尾まで一時的に退避 */
                wfc_sys_nj_strcpy((WFC_CHAR*)(swipe_info_with_flexible.regex_string), regex_string_ptr);
                /* 正規表現パターン内で一致した文字の場所に曖昧文字セットのtoを追加 */
                wfc_sys_nj_strcpy(regex_string_ptr, (WFC_CHAR*)(nj_charset->to[j]));
                regex_string_ptr += aimai_set_len;
                wfc_sys_nj_strcpy(regex_string_ptr, (WFC_CHAR*)(swipe_info_with_flexible.regex_string));
                regex_string_len += aimai_set_len;

                /* 一致文字を追加した分、endポインタをずらす */
                regex_string_end_ptr += aimai_set_len;
            }
        }
        /* 比較した文字要素分を加算 */
        regex_string_ptr += len;
    }

    /* 検索キーの最大格納数を超過した場合 */
    if (ret & WFC_SWIPE_ADD_FLEXIBLE_SEARCH_KEY_SET_OVER) {
        return WFC_SWIPE_ADD_FLEXIBLE_SEARCH_KEY_SET_OVER;
    }

    return WFC_SWIPE_ADD_FLEXIBLE_SUCCESS;
}

/**
 * @brief スワイプ入力 曖昧文字セット設定関数
 *
 * <b>処理内容</b>
 *  - スワイプ入力用曖昧文字セットに指定文字列の先頭文字を設定する
 *
 * @param[in,out]    *wfc        WFC_CLASS領域のポインタ
 * @param[in,out]    *charset    WFC_CHARSETのポインタ
 * @param[in]        *src        設定する置換後文字の先頭ポインタ(UTF16BE)
 * @param[in]        index       曖昧文字セット格納数
 *
 * @retval    =1     設定成功
 * @retval    =0     設定しない
 *
 */
static WFC_INT16 wfc_i_swipe_set_charset(WFC_CLASS *wfc, WFC_CHARSET *charset, WFC_CHAR *src, WFC_UINT16 index) {
    WFC_UINT16 len;
    WFC_UINT16 i;

    len = WFC_CHAR_LEN(src);

    if (wfc_sys_nj_strncmp(wfc->input_stroke, src, len) == 0) {
        /* 入力文字列と同じ文字のため設定しない */
        return 0;
    }

    for (i = 0; (i < index); i++) {
        if (wfc_sys_nj_strncmp((WFC_CHAR*)(charset[i].to), src, len) == 0) {
            /* 既に設定済み */
            return 0;
        }
    }

    /* 曖昧文字セットの置換前文字(from)に設定 */
    wfc_sys_nj_strncpy((WFC_CHAR*)(charset[index].from), wfc->input_stroke, wfc->input_stroke_len);

    /* 曖昧文字セットの置換後文字(to)に設定 */
    wfc_sys_nj_strncpy((WFC_CHAR*)(charset[index].to), src, len);
    ((WFC_CHAR*)(charset[index].to))[len] = WFC_CHAR_NUL;

    return 1;
}
