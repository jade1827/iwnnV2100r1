/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2026 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_common.h
 *
 *  @brief  Wnn Framework Core 内部ヘッダファイル
 *
 */
/***********************************************************/

#ifndef WFC_COMMON_H
#define WFC_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nj_lib.h"
#include "njfilter.h"
#include "nj_err.h"
#include "ex_giji.h"
#include "ex_predg.h"
#include "ex_nmcgiji.h"
#include "ex_nmfgiji.h"
#include "ex_nmscgiji.h"
#include "ex_nmscgiji_ZH.h"
#include "ex_hrlgiji.h"
#include "ex_aipgiji.h"
#include "ex_cmpdg.h"
#include "ex_rmngiji.h"
#include "ex_fzkgiji.h"
#include "ex_fepgiji.h"
#include "ex_pcpgiji.h"
#include "ex_smpgiji.h"
#include "ex_ctrlconvg.h"

#include "wfc_lib.h"


#ifdef __cplusplus
   extern "C" {
#endif

/****************************************************************************/
/*                           DEFINE定義                                     */
/****************************************************************************/
/** FILE型 */
typedef FILE           WFC_FILE;


/** NUL文字定義 */
#define WFC_CHAR_NUL               0x0000    /**< NULL文字定義 */

/** 辞書設定ファイル設定定義 */
#define WFC_MAX_DICCONF_INFO           16    /**< 最大設定ファイル情報数 */

/** 辞書登録件数定義 */
#define WFC_LEARN_MAX_CNT            1000    /**< 学習辞書登録件数 */
#define WFC_LEARN_UNIQ_MAX_CNT       1000    /**< 学習辞書(uniq)登録件数 */

/** iWnnエンジンオプション設定 */
#define WFC_OPTION_RENBUN          NJ_MAX_CANDIDATE     /**< 連文節変換自動開始候補数 */

/** ファイルパス最大長 */
#define WFC_FILE_PATH_LEN             255    /**< Maximum length of a file path */

/** ルートパス数 */
#define WFC_ROOT_PATH_COUNT             2    /**< Count of a root path */

/** ルートパスの種類 */
#define WFC_ROOT_PATH_TYPE_READ_ONLY    0    /**< Type of a read only dic root path */
#define WFC_ROOT_PATH_TYPE_WRITABLE     1    /**< Type of a writable dic root path  */

/** 擬似候補最大数 */
#define WFC_GIJI_MAX_CANDIDATE         30    /**< Maximum number of pseudo candidates */

/** ハッシュサイズ */
#define WFC_STRING_HASH_MAX            63    /**< 最大ハッシュ領域サイズ */

/** 交ぜ書き候補構造体最大数定義 */
#define WFC_MAX_MIX_CAND_CNT           10    /**< 交ぜ書き候補構造体最大数 */

/** 交ぜ書き組み合わせ読み最大数定義 */
#define WFC_MAX_MIX_STROKE_CNT          5    /**< 交ぜ書き組み合わせ読み最大数 */

/** 辞書自動復旧定義 */
#define WFC_DIC_RESTORE_OFF             0    /**< 辞書自動復旧フラグOFF */
#define WFC_DIC_RESTORE_ON              1    /**< 辞書自動復旧フラグON  */

/** 擬似候補定義 */
#define WFC_GIJISET_PREDICT             0    /**< 予測用擬似セット     */
#define WFC_GIJISET_CONVERT             1    /**< 変換用擬似セット     */
#define WFC_GIJISET_EISUKANA            2    /**< 英数カナ用擬似セット */
#define WFC_GIJISET_MAX                 3    /**< 最大擬似セット数     */

/** 絞込検索フラグ定義 */
#define WFC_RELATION_OFF                0    /**< 絞込検索無効 */
#define WFC_RELATION_ON                 1    /**< 絞込検索有効 */

/** 曖昧予測定義 */
#define WFC_FLEXIBLE_SEARCH_OFF         0    /**< 曖昧検索無効 */
#define WFC_FLEXIBLE_SEARCH_ON          1    /**< 曖昧検索有効 */

/** 擬似モード設定 */
#define WFC_MODE_GIJI_OFF               0    /**< 擬似候補設定OFF */
#define WFC_MODE_GIJI_ON                1    /**< 擬似候補設定ON  */

/** 拡張領域設定タイプ */
#define WFC_EXT_TYPE_FREQ_LEARN         1    /**< 頻度学習領域タイプ           */
#define WFC_EXT_TYPE_GIJI               2    /**< 擬似候補タイプ               */
#define WFC_EXT_TYPE_EXYOMI_CONNECT     3    /**< 読み無し予測繋がり情報タイプ */

/** キャピタライズ制御指定 */
#define WFC_AUTO_CAPS                0x00    /**< 自動設定 */
#define WFC_MANUAL_CAPS              0x10    /**< 手動設定 */
#define WFC_CAPS_MASK                0xF0    /**< マスク値 */

/** ファイルの位置指定定義 */
#define WFC_SEEK_SET               0                    /**< ファイル先頭位置 */
#define WFC_SEEK_CUR               1                    /**< ファイル現在位置 */
#define WFC_SEEK_END               2                    /**< ファイル終端位置 */

/** 辞書情報関連定義 */
#define WFC_REWRITE_DIR            "rewrite"            /**< 書き換え可能辞書             */
#ifdef WFC_DEMO
#define WFC_LOAD_DICINFO_FNAME     "LoadDicInfo.txt"    /**< 辞書ロード内容情報ファイル名 */
#endif /* WFC_DEMO */

/** 辞書Confファイル設定情報定義 */
#define WFC_CONF_EXT_USED          "USED"               /**< 学習辞書拡張入力利用 */
#define WFC_LEARNDIC_EXT_USED      1                    /**< 学習辞書拡張入力利用定義 */

/** 辞書サイズ定義 */
#define WFC_LEARN_DIC_SIZE        ( 80 + (WFC_LEARN_MAX_CNT * 48) )    /**< 学習辞書サイズ */
#define WFC_LEARN_DIC_ADD_SIZE    ( 80 + (WFC_LEARN_MAX_CNT * (50 + (WFC_MAX_ADDITIONAL_LEN * sizeof(WFC_CHAR)))) )
                                                                       /**< 学習辞書(付加情報)サイズ */
#define WFC_LEARN_DIC_UNIQ_SIZE        ( 82 + (WFC_LEARN_UNIQ_MAX_CNT * 50) )
                                                                       /**< 学習辞書(uniq)サイズ */
#define WFC_LEARN_DIC_UNIQ_ADD_SIZE    ( 82 + (WFC_LEARN_UNIQ_MAX_CNT * (52 + (WFC_MAX_ADDITIONAL_LEN * sizeof(WFC_CHAR)))) )
                                                                       /**< 学習辞書(uniq)(付加情報)サイズ */

/** 辞書セットロード情報関連定義 */
#define WFC_MAX_RULE_DIC          NJ_MODE_TYPE_MAX    /**< ルール辞書最大数               */
#define WFC_DIC_SET_DATA          7                   /**< 辞書セットファイル合計数       */
#define WFC_MAX_LOAD_DATA         ((NJ_MAX_DIC * WFC_DIC_SET_USE_MAX + WFC_MAX_RULE_DIC) * WFC_DIC_SET_DATA)
                                                      /**< 辞書セットロードファイル最大数 */

/** 分割情報定義 */
#define WFC_MAX_SYLLABLE_LEN       8    /**< 最大音節文字数 */
#define WFC_MAX_SYLLABLE_LIST    200    /**< 最大音節リスト数 */
#define WFC_MAX_PARSE_LEN         15    /**< 最大音節数 */
#define WFC_MAX_DIVIDE_LIST       20    /**< 最大指定位置分割リスト数 */
#define WFC_PARSE_PATTERN_NONE  0xFF    /**< 分割パターンなし */
#define WFC_MAX_PARSE_RESULT       5    /**< 最大分割パターン */
#define WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT     255    /**< 最大分割パターン(ハングル字母) */
#define WFC_PARSE_PATTERN_CORR  WFC_MAX_PARSE_RESULT    /**< 補正候補取得時分割パターン */

/** 文字コード定義 */
#define WFC_CHAR_APP          0x2700    /**< 文字コード定義 "'" */
#define WFC_CHAR_AST          0x2A00    /**< 文字コード定義 "*" */
#define WFC_CHAR_COMMA        0x2C00    /**< 文字コード定義 "," */
#define WFC_CHAR_0            0x3000    /**< 文字コード定義 "0" */
#define WFC_CHAR_UNDER        0x5F00    /**< 文字コード定義 "_" */
#define WFC_CHAR_CODE_DIFF    0x0100    /**< 文字コード差 */

/** イニシャル確認関連定義 */
#define WFC_TYPE_FULL              0x3000    /**< フル入力 */

/** ファジー確認関連定義 */
#define WFC_FUZZY_TYPE_ORIGIN      0x3000    /**< ファジーなし */
#define WFC_FUZZY_TYPE_INITIALS    0x3100    /**< 声母ファジー */
#define WFC_FUZZY_TYPE_FINALS      0x3200    /**< 韻母ファジー */
#define WFC_FUZZY_TYPE_BOTH        0x3300    /**< 声母・韻母ファジー */

/** イニシャル文字不要 */
#define WFC_NO_INITIAL_CHAR        0xFFFF

/**< 検索情報保存関連定義 */
#define WFC_MAX_SEPARATE_CAND_LIST (NJ_MAX_CANDIDATE * 2)  /**< 最大保存結果数 */

/**< 検索用文字列 パターン数 */
#define WFC_MAX_STRING_PATTERN    10

/**< セキュリティ範囲チェック */
#define WFC_UINT8_MIN  0x00
#define WFC_UINT8_MAX  0xff
#define WFC_UINT16_MIN 0x0000
#define WFC_INT32_MAX  0x7fffffff

/**
 * @brief エラーコード設定マクロ
 *
 * @param[in]    x : エラーコード
 *
 */
#define WFC_SET_ERR_CODE(x)    ((WFC_INT16)((x) | 0x8000))

/**
 * @brief エラーコード設定マクロ (32bitデータ対象)
 *
 * @param[in]    x : エラーコード
 *
 */
#define WFC_SET_ERR_CODE_32(x)    ((WFC_INT32)((x) | 0x80008000))

/**
 * @brief 型変換(NJ_UINT16/NJ_INT16型⇒NJ_CHAR)マクロ
 *
 * @param[out]    to   : コピー先 (NJ_CHAR*)
 * @param[in]     from : コピー元 (NJ_UINT16/NJ_INT16)
 *
 */
#define WFC_CONV_TO_WCHAR(to, from)                                       \
        { ((WFC_UINT8*)(to))[0] = (WFC_UINT8)(((from) >> 8) & 0x00ff);    \
          ((WFC_UINT8*)(to))[1] = (WFC_UINT8)((from) & 0x00ff); }

/**
 * @brief WFC_CONV構造体 初期化マクロ
 *
 * @param[out]    conv : WFC_CONV structure
 *
 */
#define WFC_SET_INIT_CONVERT(conv)    ((conv)->divide_pos     = 0,    \
                                       (conv)->fix_seg_cnt    = 0,    \
                                       (conv)->fix_stroke_len = 0)

/**
 * @brief 文字コードの差分(a - b)
 *
 * @param[in] a   文字a (NJ_CHAR*)
 * @param[in] b   文字b (NJ_CHAR*)
 *
 * @retval >0  a > b
 * @retval  0  a == b
 * @retval <0  a < b
 */
#define WFC_CHAR_DIFF(a, b)                             \
    ((NJ_INT16)                                         \
     ((((NJ_UINT8*)(a))[0] == ((NJ_UINT8*)(b))[0])      \
      ? (((NJ_UINT8*)(a))[1] - ((NJ_UINT8*)(b))[1])     \
      : (((NJ_UINT8*)(a))[0] - ((NJ_UINT8*)(b))[0]))    \
    )

#define WFC_CHAR_HIRA(x)                                                \
    ((NJ_INT16)                                                         \
     ((((NJ_UINT8*)(x))[0] == 0x30) &&                                  \
     ((((NJ_UINT8*)(x))[1] > 0x40) && (((NJ_UINT8*)(x))[1] < 0x94)))    \
      ? 1 : 0                                                           \
    )

/**
 * @brief 文字 a >= b ?
 *
 * @param[in]    a    文字a (WFC_CHAR*)
 * @param[in]    b    文字b (WFC_CHAR*)
 *
 */
#define WFC_CHAR_IS_MOREEQ(a, b)                          \
    ( (((WFC_UINT8*)(a))[0] > ((WFC_UINT8*)(b))[0]) ||    \
      ((((WFC_UINT8*)(a))[0] == ((WFC_UINT8*)(b))[0]) && (((WFC_UINT8*)(a))[1] >= ((WFC_UINT8*)(b))[1])) )

/**
 * @brief 文字 a <= b ?
 *
 * @param[in]    a    文字a (WFC_CHAR*)
 * @param[in]    b    文字b (WFC_CHAR*)
 *
 */
#define WFC_CHAR_IS_LESSEQ(a, b)                          \
    ( (((WFC_UINT8*)(a))[0] < ((WFC_UINT8*)(b))[0]) ||    \
      ((((WFC_UINT8*)(a))[0] == ((WFC_UINT8*)(b))[0]) && (((WFC_UINT8*)(a))[1] <= ((WFC_UINT8*)(b))[1])) )

/**
 * @brief 文字の要素数
 *
 * @param[in]    s    文字(NJ_CHAR*)
 *
 */
#define WFC_CHAR_LEN(s)                                                                                                       \
    ( (WFC_CHAR_IS_MOREEQ((s), (signed char*)"\xD8\x00") && WFC_CHAR_IS_LESSEQ((s), (signed char*)"\xDB\xFF"))                \
      ? ( (*((s)+1) == WFC_CHAR_NUL) ? 1 : 2)                                                                                 \
      : 1) /* サロゲートペア対応 */

/**
 * @brief 文字の要素数(文字の末尾から要素数を数える場合)
 *
 * @param[in]    s    文字(NJ_CHAR*)
 *
 */
#define WFC_CHAR_BACK_LEN(s)                                                                                                  \
    ( (WFC_CHAR_IS_MOREEQ((s), (signed char*)"\xDC\x00") && WFC_CHAR_IS_LESSEQ((s), (signed char*)"\xDF\xFF"))                \
      ? ( (*((s)+1) == WFC_CHAR_NUL) ? 1 : 2)                                                                                 \
      : 1) /* サロゲートペア対応 */

/**
 * @brief 半角英字大文字判定
 * @param[in]    x    文字 (WFC_CHAR*)
 */
#define WFC_CHAR_IS_UPPER(x)                                            \
    ((NJ_INT16)                                                         \
     ((((NJ_UINT8*)(x))[0] == 0x00) &&                                  \
     ((((NJ_UINT8*)(x))[1] >= 0x41) && (((NJ_UINT8*)(x))[1] <= 0x5A)))  \
      ? 1 : 0                                                           \
    )

/**
 * @brief 半角英字小文字判定
 * @param[in]    x    文字 (WFC_CHAR*)
 */
#define WFC_CHAR_IS_LOWER(x)                                            \
    ((NJ_INT16)                                                         \
     ((((NJ_UINT8*)(x))[0] == 0x00) &&                                  \
     ((((NJ_UINT8*)(x))[1] >= 0x61) && (((NJ_UINT8*)(x))[1] <= 0x7A)))  \
      ? 1 : 0                                                           \
    )

/**
 * @brief 半角英字大文字変換
 * @param[in]    x    文字 (WFC_CHAR)
 */
#define WFC_CHAR_TO_UPPER(x)     \
    ((WFC_CHAR) ((x) - 0x2000))

/**
 * @brief 半角英字小文字変換
 * @param[in]    x    文字 (WFC_CHAR)
 */
#define WFC_CHAR_TO_LOWER(x)     \
    ((WFC_CHAR) ((x) + 0x2000))

/**
 * @brief ハングル字母(チャモ)判定
 * @param[in]    x    文字 (WFC_CHAR*)
 */
#define WFC_CHAR_IS_HANGUL_JAMO(x)                                      \
    ((NJ_INT16)                                                         \
     ((((NJ_UINT8*)(x))[0] == 0x31) &&                                  \
     ((((NJ_UINT8*)(x))[1] >= 0x31) && (((NJ_UINT8*)(x))[1] <= 0x63)))  \
      ? 1 : 0                                                           \
    )

/**
 * @brief ハングル字母(チャモ) 子音判定
 * @param[in]    x    文字 (WFC_CHAR*)
 */
#define WFC_CHAR_IS_HANGUL_JAMO_CONSONANT(x)                            \
    ((NJ_INT16)                                                         \
     ((((NJ_UINT8*)(x))[0] == 0x31) &&                                  \
     ((((NJ_UINT8*)(x))[1] >= 0x31) && (((NJ_UINT8*)(x))[1] <= 0x4E)))  \
      ? 1 : 0                                                           \
    )

/**
 * @brief ハングル字母(チャモ) 子音 先頭文字フラグ判定
 * @param[in]    x    文字 (WFC_CHAR*)
 */
#define WFC_CHAR_IS_HANGUL_JAMO_CONSONANT_FIRST_ON(x)                   \
    ((NJ_INT16)                                                         \
     ((((NJ_UINT8*)(x))[0] == 0x21) &&                                  \
     ((((NJ_UINT8*)(x))[1] >= 0x31) && (((NJ_UINT8*)(x))[1] <= 0x4E)))  \
      ? 1 : 0                                                           \
    )

/**
 * @brief ハングル先頭文字フラグON
 * @param[in]    x    文字 (WFC_CHAR)
 */
#define WFC_CHAR_TO_HANGUL_FIRST_ON(x)     \
    ((WFC_CHAR) ((x) - 0x0010))

/**
 * @brief ハングル先頭文字フラグOFF
 * @param[in]    x    文字 (WFC_CHAR)
 */
#define WFC_CHAR_TO_HANGUL_FIRST_OFF(x)    \
    ((WFC_CHAR) ((x) + 0x0010))

/** ハングル定義関連 */
#ifndef WFC_STRING_LEN_LIMIT
#define WFC_STRING_LEN_LIMIT           1    /**< 表記文字列長制限 */
#endif /* WFC_STRING_LEN_LIMIT */

/** スワイプ入力定義関連 */
#ifndef WFC_SWIPE_STROKE_LEN_LOWER_LIMIT
#define WFC_SWIPE_STROKE_LEN_LOWER_LIMIT    1    /**< 最小読み文字列長制限 */
#endif /* WFC_SWIPE_STROKE_LEN_LOWER_LIMIT */

#ifndef WFC_SWIPE_STROKE_LEN_UPPER_LIMIT
#define WFC_SWIPE_STROKE_LEN_UPPER_LIMIT    5    /**< 最大読み文字列長制限 */
#endif /* WFC_SWIPE_STROKE_LEN_UPPER_LIMIT */

/* スワイプ入力作業領域の内部処理用定義 */
#define WFC_SWIPE_INTERNAL_MAX_REGEX_PATTERN_LEN         512     /**< 内部処理用正規表現パターンの最大文字列長 */
#define WFC_SWIPE_INTERNAL_MAX_REGEX_STRING_SIZE         ((WFC_SWIPE_INTERNAL_MAX_REGEX_PATTERN_LEN + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)
                                                                 /**< 内部処理用正規表現パターンの最大文字列サイズ */
#define WFC_SWIPE_INTERNAL_MAX_SEARCH_KEY_SET            80      /**< 内部処理用検索キーの最大セット数 */

/** 予測候補条件定義関連 */
#define WFC_SET_FORECAST_COMPOUND      3    /**< 複合語予測学習最大候補取得数 */
#define WFC_SET_FORECAST_LEARN        15    /**< 学習辞書最大予測候補取得数   */
#define WFC_SET_FORECAST_LIMIT        50    /**< 最大予測候補取得数           */
#define WFC_SET_FORECAST_LIMITMAX    100    /**< 最大予測候補取得数           */

/** 指定位置文字数・配列数変換モード */
#define WFC_TO_INTERNAL_POS    0    /**< 文字数→配列数 */
#define WFC_FROM_INTERNAL_POS  1    /**< 文字数←配列数 */


/** 予測候補表示順変更関連 */
#ifndef WFC_CAND_ORDER_CHG_INPUT_LEN
#define WFC_CAND_ORDER_CHG_INPUT_LEN       3    /**< 予測候補順変更有効最大入力文字数 */
#endif /* WFC_CAND_ORDER_CHG_INPUT_LEN */

#ifndef WFC_MAX_CAND_ORDER_LEARN_NUM
#define WFC_MAX_CAND_ORDER_LEARN_NUM       2    /**< 学習候補最大数 */
#endif /* WFC_MAX_CAND_ORDER_LEARN_NUM */

#ifndef WFC_MAX_CAND_ORDER_PRED_NUM
#define WFC_MAX_CAND_ORDER_PRED_NUM        2    /**< 予測候補最大数 */
#endif /* WFC_MAX_CAND_ORDER_PRED_NUM */

#ifndef WFC_MAX_CAND_ORDER_CONV_NUM
#define WFC_MAX_CAND_ORDER_CONV_NUM        1    /**< 変換候補最大数 */
#endif /* WFC_MAX_CAND_ORDER_CONV_NUM */

/**
 * [予測候補表示順変更] 予測候補変換候補の合計最大数
 *
 * - 最大値：WFC_MAX_CAND_ORDER_PRED_NUM + WFC_MAX_CAND_ORDER_CONV_NUM
 * - 最小値：WFC_MAX_CAND_ORDER_PRED_NUM 以上
 * - 初期値：2
 */
#ifndef WFC_MAX_CAND_ORDER_PRED_CONV_NUM
#define WFC_MAX_CAND_ORDER_PRED_CONV_NUM   2
#endif /* WFC_MAX_CAND_ORDER_PRED_CONV_NUM */

#ifndef WFC_CAND_ORDER_PRED_HINDO
#define WFC_CAND_ORDER_PRED_HINDO        100    /**< 予測辞書単語頻度0以上 */
#endif /* WFC_CAND_ORDER_PRED_HINDO */


#define WFC_CAND_ORDER_INDEX_NONE     0x0fff    /**< WFC_CAND::cand_order_index: 予測候補表示順変更なし */

#define WFC_CAND_ORDER_BUF_MASK       0xf000    /**< WFC_CAND::cand_order_index: 予測候補バッファ種類用マスク */
#define WFC_CAND_BUF_NORMAL           0x0000    /**< 予測候補バッファ：通常用 */
#define WFC_CAND_BUF_LEARN            0x4000    /**< 予測候補バッファ：予測候補最適化時学習候補格納用 */
#define WFC_CAND_BUF_USED             0x8000    /**< 予測候補バッファ：候補順変更使用済み(作業用) */
/**
 * WFC_CAND::cand_order_index: 学習インデックス判定
 *
 * @param[in]  index : index
 *
 * @return          予測候補バッファ種別 (WFC_CAND_BUF_* のいずれか)
 */
#define WFC_IS_LEARN_INDEX(index)     (((index) & WFC_CAND_BUF_LEARN) ? 1 : 0)

#define WFC_CAND_ORDER_INDEX_MASK     0x0fff    /**< WFC_CAND::cand_order_index: インデックス用マスク */
/**
 * WFC_CAND::cand_order_index: インデックス番号取得
 *
 * @param[in]  index : index
 *
 * @return          インデックス番号
 */
#define WFC_GET_CAND_ORDER_INDEX(index) ((index) & WFC_CAND_ORDER_INDEX_MASK)

/**
 * WFC_CAND::cand_order_index: インデックス番号設定
 *
 * @param[in]  index : indexエリア
 * @param[in]  v     : index番号
 *
 * @return          インデックス番号
 */
#define WFC_SET_CAND_ORDER_INDEX(index, v) ((index) = ((index) & WFC_CAND_ORDER_BUF_MASK) | ((v) & WFC_CAND_ORDER_INDEX_MASK))

/**
 * @brief WFC_CAND_ORDER_WORK_INFO構造体 初期化マクロ
 *
 * @param[in,out]    cand_order_info    WFC_CAND_ORDER_WORK_INFO structure
 *
 */
#define WFC_SET_INIT_CAND_ORDER_WORK_INFO(cand_order_info)                               \
           ((cand_order_info)->learn_cnt                 = 0,                            \
            (cand_order_info)->pred_cand_cnt             = 0,                            \
            (cand_order_info)->conv_cand_cnt             = 0,                            \
            (cand_order_info)->pcp_cand_cnt              = 0,                            \
            (cand_order_info)->ctrlconv_cand_flag        = 0,                            \
            (cand_order_info)->pcp_start_index           = WFC_CAND_ORDER_INDEX_NONE,    \
            (cand_order_info)->ctrlconv_start_index      = WFC_CAND_ORDER_INDEX_NONE,    \
            (cand_order_info)->renbun_start_index        = WFC_CAND_ORDER_INDEX_NONE,    \
            (cand_order_info)->katakana_index            = WFC_CAND_ORDER_INDEX_NONE,    \
            (cand_order_info)->conv_flg                  = 0,                            \
            (cand_order_info)->katakana_order_pos        = 0,                            \
            (cand_order_info)->prediction_cand_order_flg = WFC_PRED_CAND_ORDER_OFF)

/**
 * @brief WFC_PREDICT構造体 初期化マクロ
 *
 * @param[in,out]    pre    WFC_PREDICT structure
 *
 */
#define WFC_SET_INIT_PREDICT(pre)                                             \
           ((pre)->ainfo.mode                    = 0,                         \
            (pre)->ainfo.forecast_compound_limit = WFC_SET_FORECAST_COMPOUND, \
            (pre)->ainfo.forecast_learn_limit    = WFC_SET_FORECAST_LEARN,    \
            (pre)->ainfo.forecast_limit          = WFC_SET_FORECAST_LIMIT,    \
            (pre)->ainfo.char_min                = 0,                         \
            (pre)->ainfo.char_max                = NJ_MAX_LEN,                \
            (pre)->ainfo.in_divide_pos           = 0,                         \
            (pre)->ainfo.out_divide_pos          = 0,                         \
            (pre)->flexible_search               = WFC_FLEXIBLE_SEARCH_ON,    \
            (pre)->divide_pos                    = 0,                         \
            (pre)->stroke_len_limit              = 0)

/****************************************************************************/
/*                           構造体定義                                     */
/****************************************************************************/

/**
 * @brief 予測情報格納構造体
 */
typedef struct {
    NJ_ANALYZE_OPTION ainfo;               /**< 予測オプション */
    WFC_UINT16        flexible_search;     /**< 曖昧検索の有無 */
    WFC_UINT8         divide_pos;          /**< 文節区切り位置 */
    WFC_UINT8         stroke_len_limit;    /**< 読み文字列長制限値 */
    WFC_UINT8         input_len_limit;     /**< 予測候補最適化有効最大入力文字列長 */
} WFC_PREDICT;

/**
 * @brief 変換候補構造体
 */
typedef struct {
    WFC_UINT8 focus_seg_pos;     /**< 注目文節位置(0-origin) */
    WFC_UINT8 divide_pos;        /**< 文節区切り位置     */
    WFC_UINT8 fix_seg_cnt;       /**< 確定された文節の数 */
    WFC_UINT8 fix_stroke_len;    /**< 確定された文字の数 */
} WFC_CONV;

/**
 * @brief 予測候補順変更作業領域構造体
 */
typedef struct {
    WFC_UINT16 learn_index[WFC_MAX_CAND_ORDER_LEARN_NUM];    /**< 学習候補のインデックス */
    WFC_UINT16 pred_index[WFC_MAX_CAND_ORDER_PRED_NUM];      /**< 予測候補のインデックス */
    WFC_UINT16 conv_index[WFC_MAX_CAND_ORDER_CONV_NUM];      /**< 変換候補のインデックス */
    WFC_UINT16 learn_cnt;                   /**< 学習候補数 */
    WFC_UINT16 pred_cand_cnt;               /**< 予測候補数 */
    WFC_UINT16 conv_cand_cnt;               /**< 変換候補数 */
    WFC_UINT16 pcp_cand_cnt;                /**< 助詞補完予測候補数 */
    WFC_UINT16 pcp_start_index;             /**< 助詞補完予測擬似候補開始位置 */
    WFC_UINT16 ctrlconv_start_index;        /**< 不自然な変換抑制擬似候補開始位置 */
    WFC_UINT16 renbun_start_index;          /**< 連文節変換候補開始位置 */
    WFC_UINT16 katakana_index;              /**< カタカナ候補位置 */
    WFC_UINT8  conv_flg;                    /**< 変換候補あり */
    WFC_UINT8  katakana_order_pos;          /**< カタカナ候補表示指定位置 */
    WFC_UINT8  prediction_cand_order_flg;   /**< 予測候補表示順変更有無 */
    WFC_UINT8  ctrlconv_cand_flag;          /**< 不自然な変換抑制候補有無 */
    WFC_UINT8  dummy;                       /**< ダミー */
} WFC_CAND_ORDER_WORK_INFO;

/**
 * @brief 予測候補構造体
 */
typedef struct {
    NJ_RESULT  candidate[NJ_MAX_CANDIDATE];        /**< 候補リストの処理結果   */
    NJ_RESULT  segment[NJ_MAX_PHRASE];             /**< 文節の処理結果         */
    NJ_RESULT  learn_candidate[WFC_MAX_CAND_ORDER_LEARN_NUM];
                                                   /**< 学習候補の処理結果(予測候補最適化有効時のみ使用) */
    WFC_CAND_ORDER_WORK_INFO cand_order_info;      /**< 予測候補順変更情報     */
    WFC_UINT16 cand_order_index[NJ_MAX_CANDIDATE]; /**< 候補リストのインデックステーブル */
    WFC_UINT16 candidate_cnt;                      /**< 候補リストの処理結果数 */
    WFC_UINT16 segment_cnt;                        /**< 文節の処理結果数       */
    WFC_UINT8  seg_pos;                            /**< 候補リストの文節位置(0-origin)     */
    WFC_UINT8  parse_pattern[NJ_MAX_CANDIDATE];    /**< 分割パターンインデックス(0-origin) */
} WFC_CAND;

/**
 * @brief 交ぜ書き読み情報構造体
 */
typedef struct {
    WFC_INT8  char_num[WFC_MAX_LEN];      /**< 対応する入力文字列の番号 */
    WFC_UINT8 change_flg[WFC_MAX_LEN];    /**< 入力文字置き換えフラグ   */
} WFC_MIX_YOMI;

/**
 * @brief 交ぜ書き読み候補構造体
 */
typedef struct {
    WFC_MIX_YOMI yomi_info[NJ_MAX_PHRASE];            /**< 各読み文字列の情報   */
    WFC_CHAR     yomi[NJ_MAX_PHRASE][WFC_MAX_LEN];    /**< 各文節の読み文字列   */
    WFC_UINT16   yomi_len[NJ_MAX_PHRASE];             /**< 各文節の読み文字列長 */
} WFC_MIX_CAND;

/**
 * @brief 交ぜ書き構造体
 */
typedef struct {
    WFC_MIX_CAND  mix_cand_info[WFC_MAX_MIX_CAND_CNT];    /**< 交ぜ書き読み構造体               */
    WFC_UINT16    mix_cand_cnt[NJ_MAX_PHRASE];            /**< 交ぜ書き候補リスト文節毎候補数   */
    WFC_UINT16    mix_yomi_index[NJ_MAX_PHRASE];          /**< 結合する読みのインデックス番号   */
    WFC_UINT16    stroke_cnt;                             /**< 結合後読み文字列インデックス番号 */
    WFC_UINT16    cand_index[NJ_MAX_CANDIDATE];           /**< 取得候補の先頭位置               */
    WFC_UINT16    seg_cnt[NJ_MAX_CANDIDATE];              /**< 各取得候補の文節数               */
    WFC_CHAR      connect_stroke[WFC_MAX_MIX_STROKE_CNT][WFC_MAX_LEN + WFC_TERM_LEN];
                                                          /**< 結合後読み文字列                 */
    WFC_INT8      connect_yomi_char_num[WFC_MAX_LEN + WFC_TERM_LEN];
                                                          /**< 入力文字列 読み情報              */
    WFC_UINT8     connect_yomi_change_flg[WFC_MAX_LEN + WFC_TERM_LEN];
                                                          /**< 入力文字列 読み情報              */
} WFC_MIX_AREA;

/**
 * @brief 辞書プロパティ構造体
 */
typedef struct {
    WFC_UINT32 dictype;                                                            /**< 辞書タイプ               */
    WFC_UINT8 name[WFC_FILE_PATH_LEN + WFC_TERM_LEN];                              /**< ファイル名               */
    WFC_UINT8 name_ext_area[NJ_MAX_EXT_AREA][WFC_FILE_PATH_LEN + WFC_TERM_LEN];    /**< 拡張領域ファイル名       */
    WFC_UINT8 name_add_info[2][WFC_FILE_PATH_LEN + WFC_TERM_LEN];                  /**< 付加情報ファイル名       */
    WFC_UINT8 default_name;                                                        /**< ファイル名既定値         */
    WFC_UINT8 default_name_ext_area[NJ_MAX_EXT_AREA];                              /**< 拡張領域ファイル名既定値 */
    WFC_UINT8 default_name_add_info[2];                                            /**< 付加情報ファイル名既定値 */
} WFC_DIC_PROP;

/**
 * @brief ファジー入力文字セット情報格納構造体
 */
typedef struct {
    WFC_UINT16 fuzzyset_count;                  /**< fuzzysetの格納数        */
    WFC_CHAR   *first[WFC_MAX_FUZZYSET];        /**< ファジー文字列1         */
    WFC_CHAR   *second[WFC_MAX_FUZZYSET];       /**< ファジー文字列2         */
    WFC_UINT8  first_len[WFC_MAX_FUZZYSET];     /**< ファジー文字列1の配列長 */
    WFC_UINT8  second_len[WFC_MAX_FUZZYSET];    /**< ファジー文字列2の配列長 */
    WFC_UINT8  use_flg[WFC_MAX_FUZZYSET];       /**< 使用フラグ              */
} WFC_NJ_FUZZYSET;

/**
 * @brief 大文字小文字セット情報格納構造体
 */
typedef struct {
    WFC_UINT16 letterset_count;              /**< lettersetの格納数 */
    WFC_CHAR   *lower[WFC_MAX_LETTERSET];    /**< 小文字            */
    WFC_CHAR   *upper[WFC_MAX_LETTERSET];    /**< 大文字            */
} WFC_NJ_LETTERSET;

/**
 * @brief 辞書セット情報
 */
typedef struct {
    NJ_DIC_SET                 dicset;                                         /**< 辞書セット               */
    NJ_DIC_SET                 parse_dicset;                                   /**< 分割辞書セット           */
    NJ_DIC_SET                 connection_dicset;                              /**< 文字繋がり頻度辞書セット */
    NJ_DIC_SET                 alphabet_dicset;                                /**< 英字辞書セット           */
    NJ_DIC_HANDLE              category_handle;                                /**< カテゴリルール辞書ハンドル */
    WFC_DIC_PROP               dicprops[NJ_MAX_DIC];                           /**< 辞書管理情報             */
    NJ_STORAGE_DIC_INFO        storage_dicinfo[NJ_MAX_DIC];                    /**< ストレージ辞書情報       */
    WFC_DIC_SET_OPTION         dic_set_option;                                 /**< 辞書セットオプション情報 */
    NJ_CHARSET                 charset;                                        /**< 曖昧文字セット           */
    NJ_CHARSET                 search_charset;                                 /**< 分割時検索曖昧文字セット */
    NJ_CHARSET                 swipe_charset;                                  /**< スワイプ用曖昧文字セット */
    NJ_CORRECT_OPTION          correct_option;                                 /**< 入力補正オプション       */
    NJ_CORRECT_REPLACE_COSTSET replace_costset;                                /**< 置換コストセット         */
    NJ_YOMI_VARIANT_OPTION     variant_option;                                 /**< 読み変形オプション       */
    WFC_NJ_FUZZYSET            initials_fuzzyset;                              /**< 声母ファジー設定         */
    WFC_NJ_FUZZYSET            finals_fuzzyset;                                /**< 韻母ファジー設定         */
    NJ_GIJISET                 gijiset[WFC_GIJISET_MAX];                       /**< 擬似候補セット構造体     */
    WFC_NJ_LETTERSET           letterset;                                      /**< 大文字小文字セット       */
    WFC_UINT32                 user_dic_size;                                  /**< ユーザ辞書サイズ         */
    WFC_UINT32                 learn_dic_size;                                 /**< 学習辞書サイズ           */
    WFC_UINT32                 learn_dic_uniq_size;                            /**< 学習辞書(uniq)サイズ     */
    WFC_CHAR                   internal_tone_char[WFC_TONE_CHAR_LIST_SIZE];    /**< 辞書使用 声調文字        */
    WFC_CHAR                   wildcard[WFC_UTF16_CHAR_SIZE + WFC_TERM_LEN];   /**< ワイルドカード文字       */
    WFC_UINT16                 wildcard_len;                                   /**< ワイルドカード文字長     */
    WFC_INT16                  user_dic_idx;                                   /**< ユーザ辞書ハンドルIndex  */
    WFC_INT16                  learn_dic_idx;                                  /**< 学習辞書ハンドルIndex    */
    WFC_INT16                  learn_dic_uniq_idx;                             /**< 学習辞書(uniq)ハンドルIndex */
    WFC_INT8                   gijidic_idx;                                    /**< exgijiのマウントIdx番号  */
    WFC_UINT8                  dic_set_num;                                    /**< 辞書セット番号           */
    WFC_UINT8                  extarea_type[NJ_MAX_DIC];                       /**< 拡張領域タイプ           */
    WFC_UINT8                  user_dic_type;                                  /**< ユーザ辞書タイプ         */
    WFC_UINT8                  learn_dic_type;                                 /**< 学習辞書タイプ           */
    WFC_UINT8                  learn_dic_uniq_type;                            /**< 学習辞書(uniq)タイプ     */
    WFC_UINT8                  parse_dic_flg;                                  /**< 分割辞書格納情報(0:未ロード / 1:ロード済み) */
    WFC_UINT8                  pair_list_dic_flg;                              /**< 組み合わせリスト辞書格納情報(0:未ロード / 1:ロード済み) */
    WFC_UINT8                  connection_dic_flg;                             /**< 文字繋がり頻度辞書格納情報(0:未ロード / 1:ロード済み) */
    WFC_UINT8                  alphabet_dic_cnt;                               /**< 英字辞書セット辞書数     */
} WFC_DIC_SET_INFO;

/**
 * @brief 検索情報
 */
typedef struct {
    NJ_CLASS   iwnn;                              /**< iWnnインスタンス   */
    NJ_DIC_SET dicset;                            /**< 辞書セット         */
    NJ_CURSOR  cursor;                            /**< 辞書検索のカーソル */
    NJ_RESULT  search_word[NJ_MAX_USER_COUNT];    /**< 検索文字情報       */
    WFC_INT16  search_cnt;                        /**< 検索文字数         */
} WFC_SEARCH_INFO;

/**
 * @brief 擬似候補テーブル情報
 */
typedef struct {
    const NJ_GIJISET *module[WFC_GIJISET_MAX];    /**< 擬似辞書タイプ     */
    const NJ_GIJISET *fixed[WFC_GIJISET_MAX];     /**< 固定擬似辞書タイプ */
} WFC_GIJIPACK_INFO;

/**
 * @brief 擬似候補情報
 */
typedef struct {
    NJ_RESULT               giji_candidate[WFC_GIJI_MAX_CANDIDATE];     /**< 擬似候補               */
    const WFC_GIJIPACK_INFO *gijipack;                                  /**< 擬似候補テーブル情報   */
    WFC_UINT16              giji_cnt;                                   /**< 擬似候補数             */
    WFC_INT16               type_cur;                                   /**< 擬似候補タイプ         */
    WFC_CHAR                giji_stroke[WFC_MAX_LEN + WFC_TERM_LEN];    /**< 擬似文字列格納バッファ */
} WFC_GIJI_INFO;

/**
 * @brief 辞書読み込み設定情報構造体
 */
typedef struct {
    WFC_UINT32 dictype;             /**< 辞書タイプ                                         */
    WFC_UINT16 h_freq_high;         /**< 辞書頻度[変換・辞書引き]-最高頻度                  */
    WFC_UINT16 h_freq_base;         /**< 辞書頻度[変換・辞書引き]-底上げ頻度                */
    WFC_UINT16 y_freq_high;         /**< 辞書頻度[予測]-最高頻度                            */
    WFC_UINT16 y_freq_base;         /**< 辞書頻度[予測]-底上げ頻度                          */
    WFC_UINT16 m_freq_high;         /**< 辞書頻度[形態素]-最高頻度                          */
    WFC_UINT16 m_freq_base;         /**< 辞書頻度[形態素]-底上げ頻度                        */
    WFC_UINT8  dicname[256];        /**< 辞書ファイル名                                     */
    WFC_UINT8  exareaname1[256];    /**< 拡張情報ファイル名（頻度学習領域）                 */
    WFC_UINT8  exareaname2[256];    /**< 拡張情報ファイル名（文字入力用拡張インデックス）   */
    WFC_UINT8  exareaname3[256];    /**< 拡張情報ファイル名（形態素解析用拡張インデックス） */
    WFC_UINT8  exareaname4[256];    /**< 拡張情報ファイル名（入力補正データ）               */
    WFC_UINT8  addinfo1[256];       /**< 付加情報ファイル名１                               */
    WFC_UINT8  addinfo2[256];       /**< 付加情報ファイル名２                               */
    WFC_UINT8  cache_flg;           /**< キャッシュ有無                                     */
    WFC_UINT8  startlen;            /**< 検索開始文字                                       */
} WFC_DICCONF_INFO;

/**
 * @brief ロードファイル情報構造体
 */
typedef struct {
    WFC_UINT8  *addr;                                     /**< ファイルアドレス */
    WFC_UINT8  path[WFC_FILE_PATH_LEN + WFC_TERM_LEN];    /**< ファイルパス     */
    WFC_UINT8  use_cnt;                                   /**< ファイル使用回数 */
    WFC_UINT8  type;                                      /**< ファイルタイプ   */
} WFC_LOAD_FILES;

/**
 * @brief 辞書セットロード情報構造体
 */
typedef struct {
    WFC_LOAD_FILES load_files[WFC_MAX_LOAD_DATA];                                     /**< ロード済みファイル情報                         */
    WFC_UINT16     load_file_cnt;                                                     /**< ロード済みファイル数                           */
    WFC_UINT8      root_path[WFC_ROOT_PATH_COUNT][WFC_FILE_PATH_LEN + WFC_TERM_LEN];  /**< ルートパス(0:読み込み辞書, 1:書き込み可能辞書) */
} WFC_LOAD_INFO;

/**
 * @brief 重複候補削除用ハッシュ領域構造体
 */
typedef struct {
    WFC_CHAR  string[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];    /**< ハッシュ文字列   */
    WFC_INT16 string_len;                                 /**< ハッシュ文字列長 */
} WFC_STRING_ENTITY_T;

/**
 * @brief 重複候補削除用ハッシュインデックス構造体
 */
typedef struct {
    WFC_STRING_ENTITY_T *entity[NJ_MAX_CANDIDATE];    /**< ハッシュ文字列情報 */
    WFC_UINT32           count;                       /**< ハッシュ文字列情報数 */
} WFC_STRING_HASH_T;

/**
 * @brief 各音節毎の文字列情報
 */
typedef struct {
    WFC_CHAR    syllable_list[WFC_MAX_SYLLABLE_LIST][WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN];    /**< 文字列リスト */
    WFC_CHAR    initial_char;         /**< イニシャル文字 */
    WFC_CHAR    tone_char;            /**< 声調文字 */
    WFC_UINT16  syllable_list_cnt;    /**< リスト数 */
} WFC_SYLLABLE_INFO;

/**
 * @brief 各文節パターン毎の分割情報
 */
typedef struct {
    WFC_SYLLABLE_INFO syllable_info[WFC_MAX_PARSE_LEN];    /**< 音節情報 */
    WFC_UINT8         phrase_pos[WFC_MAX_PARSE_LEN];       /**< 分割位置 */
    WFC_UINT8         phrase_cnt;                          /**< 分割数 */
    WFC_UINT8         incomplete_flg;                      /**< 不完全パターンフラグ */
} WFC_PARSE_INFO;

/**
 * @brief 分割候補保存構造体
 */
typedef struct {
    NJ_RESULT  cand[WFC_MAX_SEPARATE_CAND_LIST];           /**< 縮小候補保管用 */
    WFC_UINT16 cand_pos[WFC_MAX_PARSE_LEN];                /**< 保管縮小候補カウント用 */
    WFC_CHAR   previous_input[WFC_MAX_LEN + WFC_TERM_LEN]; /**< 前入力文字列 */
} WFC_SEPARATE_INFO;

/**
 * @brief 同表記削除用バッファ管理
 */
typedef struct {
    WFC_CHAR work[(WFC_MAX_RESULT_LEN + WFC_TERM_LEN) * (WFC_MAX_CANDIDATE + 1)];    /**< ワーク領域 */
    WFC_INT16 current;                                                               /**< 現在位置 */
} WFC_WORK_BUF;

/**
 * @brief 分割フィルタオプション構造体
 */
typedef struct {
    WFC_PARSE_INFO parse_info[WFC_MAX_SYLLABLE_LEN];             /**< 分割情報 */
    WFC_PARSE_INFO tmp_pinfo;                                    /**< 分割情報ソート時退避用 */
    WFC_SEPARATE_INFO separate_info;                             /**< 区切り分割候補保存 */
    WFC_WORK_BUF   work_buf;                                     /**< 同表記削除用バッファ領域 */
    WFC_CHAR       search_string[WFC_MAX_STRING_PATTERN][WFC_MAX_LEN + WFC_TERM_LEN];
                                                                 /**< 検索用文字列 */
    WFC_CHAR       divide_list[WFC_MAX_DIVIDE_LIST][WFC_MAX_SYLLABLE_LEN + WFC_TERM_LEN];
                                                                 /**< 指定位置分割リスト保存バッファ */
    WFC_UINT16     divide_list_cnt;                              /**< 指定位置分割リスト数 */
    WFC_UINT8      parse_pattern_cnt;                            /**< 分割パターン数 */
    WFC_UINT8      search_pattern;                               /**< 検索中分割パターン */
    WFC_UINT8      next_search_pattern;                          /**< 次回検索分割パターン */
    WFC_UINT8      search_phrase_start;                          /**< 検索開始位置 */
    WFC_UINT8      search_phrase_cnt;                            /**< 検索中音節数 */
    WFC_UINT8      actual_input_len;                             /**< 区切り、声調を除いた入力文字数 */
    WFC_UINT8      search_string_cnt;                            /**< 検索用文字列使用数 */
} WFC_PARSE_FILTER_OPTION;

/**
 * @brief CYK法 解析用作業テーブル構造体(ピンイン用)
 */
typedef struct {
    WFC_CHAR* str[WFC_MAX_PARSE_RESULT];
    WFC_UINT16 cost[WFC_MAX_PARSE_RESULT];
    WFC_UINT16 pos[WFC_MAX_PARSE_RESULT];
} WFC_PARSE_CYK_UNIT;

/**
 * @brief CYK法 解析用作業テーブル構造体(ハングル用)
 */
typedef struct {
    WFC_CHAR *str[WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT];
    WFC_UINT16 cost[WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT];
    WFC_UINT16 pos[WFC_MAX_PARSE_CYK_UNIT_HANGUL_RESULT];
} WFC_PARSE_CYK_UNIT_HANGUL;

/**
 * @brief ピンイン構文解析結果格納用構造体
 */
typedef struct {
    WFC_CHAR str[WFC_MAX_LEN + WFC_TERM_LEN];
    WFC_UINT16 cost;
    WFC_UINT16 pos;
} WFC_PARSE_RESULT;

/**
 * @brief 手書き連携作業領域構造体
 */
typedef struct {
    WFC_UINT32  *handle;              /**< 手書き用Handle */
    WFC_INT8    *ram;                 /**< 手書き用RAM領域 */
    WFC_UINT8   *dic;                 /**< 手書き用辞書 */
    WFC_VOID    *wildcard_filter1;    /**< ワイルドカードフィルタリング関数(phase1)ポインタ */
    WFC_VOID    *wildcard_filter3;    /**< ワイルドカードフィルタリング関数(phase3)ポインタ */
    WFC_VOID    *forward_filter1;     /**< 正引きフィルタリング関数(phase1)ポインタ */
    WFC_VOID    *forward_filter3;     /**< 正引きフィルタリング関数(phase3)ポインタ */
    WFC_CHARSET charset[NJ_MAX_CHARSET];              /**< あいまい文字セット */
    WFC_CHAR    input[WFC_MAX_LEN + WFC_TERM_LEN];    /**< 手書き入力文字列 */
    WFC_UINT8   wildcard_flg;        /**< ワイルドカードフラグ */
} WFC_HANDWRITE_AREA;

/**
 * 内部用スワイプ入力情報構造体
 */
typedef struct {
    WFC_UINT8                regex_string[WFC_SWIPE_INTERNAL_MAX_REGEX_STRING_SIZE];  /**< 正規表現パターン (UTF16BE)               */
    WFC_UINT8                recognized_string[WFC_SWIPE_MAX_RECOGNIZED_STRING_SIZE]; /**< 認識文字列 (UTF16BE)                     */
    WFC_SWIPE_SEARCH_KEY_SET search_key_set[WFC_SWIPE_INTERNAL_MAX_SEARCH_KEY_SET];   /**< 検索キーセット                           */
    WFC_UINT32               recognized_score;                                        /**< 認識文字列のスコア                       */
    WFC_UINT8                search_key_set_size;                                     /**< 格納されている検索キーセットの数(ペア数) */
} WFC_SWIPE_INPUT_WORK;

/**
 * @brief スワイプ入力連携作業領域構造体
 */
typedef struct {
    WFC_VOID              *wex_swipe_area;          /**< スワイプ入力連携作業領域 */
    WFC_SWIPE_INPUT_WORK  swipe_input_for_wfc;      /**< スワイプ入力情報 */
    WFC_CHARSET           charset[NJ_MAX_CHARSET];  /**< スワイプ入力用曖昧文字セット */
    NJ_REGEXP             regexp;                   /**< 正規表現処理構造体 */
    WFC_UINT8             swipe_stroke_min_len;     /**< 取得読み文字列の最小文字列長 */
    WFC_UINT8             swipe_stroke_max_len;     /**< 取得読み文字列の最大文字列長 */
} WFC_SWIPE_AREA;

/**
 * @brief WFC解析情報クラス構造体
 */
typedef struct {
    NJ_CLASS                     iwnn;                                               /**< iWnn解析情報                 */
    WFC_DIC_SET_INFO             dic_set_info[WFC_DIC_SET_USE_MAX];                  /**< 辞書セット情報               */
    WFC_DIC_SET_INFO             *active_dic_set_info;                               /**< 使用辞書セット情報           */
    WFC_LOAD_INFO                load_info;                                          /**< 辞書セットロード情報         */
    NJ_OPTION                    option;                                             /**< オプション                   */
    WFC_PREDICT                  predict_info;                                       /**< 変換情報格納構造体           */
    WFC_CONV                     conv_info;                                          /**< 変換候補構造体               */
    WFC_CAND                     cand_info;                                          /**< 予測候補構造体               */
    WFC_MIX_AREA                 *mix_area;                                          /**< 交ぜ書き使用時必要領域       */
    WFC_SEARCH_INFO              search_info;                                        /**< 検索情報                     */
    WFC_GIJI_INFO                giji_info;                                          /**< 擬似候補情報                 */
    WFC_STRING_ENTITY_T          hash_entity[NJ_MAX_CANDIDATE];                      /**< 重複候補削除用ハッシュ領域   */
    WFC_STRING_HASH_T            hash_string[WFC_STRING_HASH_MAX];                   /**< 重複候補削除用ハッシュINDEX  */
    WFC_UINT8                    *aiwork;                                            /**< AI予測用ワークエリア         */
    WFC_UINT8                    *fep_work;                                          /**< 定型表現予測用ワークエリア   */
    WFC_UINT8                    *pcp_work;                                          /**< 助詞補完予測用ワークエリア   */
    WFC_UINT8                    *smp_work;                                          /**< 記号交じり予測用ワークエリア */
    WFC_UINT8                    *ctrlconv_work;                                     /**< 不自然な変換抑制用ワークエリア */
    WFC_UINT8                    *ext_conv_work;                                     /**< 連文節変換拡張用ワークエリア */
    NJ_USER_PROF_INFO            prof_info;                                          /**< ユーザプロファイルデータ     */
    WFC_PARSE_FILTER_OPTION      *parse_foption;                                     /**< 分割フィルタオプション       */
    WFC_HANDWRITE_AREA           handwrite_area;                                     /**< 手書き連携作業領域           */
    WFC_SWIPE_AREA               swipe_area;                                         /**< スワイプ入力連携作業領域     */
    WFC_FUNC_ALLOCATOR           *func_allocator;                                    /**< アロケータ関数設定領域       */
    WFC_CHAR                     input_stroke[WFC_MAX_MORPHO_LEN + WFC_TERM_LEN];    /**< 入力文字列                   */
    WFC_UINT16                   info_option_id;                                     /**< WFC取得情報モード            */
    WFC_UINT16                   input_stroke_len;                                   /**< 読み文字列長                 */
    WFC_UINT8                    mode;                                               /**< 変換モード                   */
    WFC_UINT8                    giji_mode;                                          /**< 擬似モード                   */
    WFC_UINT8                    dic_set_num;                                        /**< 辞書セット番号               */
    WFC_UINT8                    endian;                                             /**< エンディアン                 */
    WFC_UINT8                    connect_pre_cand;                                   /**< 前確定候補との繋がりフラグ   */
    WFC_UINT8                    connect_learn;                                      /**< 関係学習フラグ               */
    WFC_UINT8                    relation;                                           /**< 繋がり検索                   */
    WFC_UINT8                    caps;                                               /**< キャピタライズ判定           */
    WFC_UINT8                    caps_2nd_idx;                                       /**< キャピタライズ判定：2文節目  */
    WFC_UINT8                    cand_flg;                                           /**< 候補有無フラグ               */
} WFC_CLASS;


/****************************************************************************/
/*                         プロトタイプ宣言                                 */
/****************************************************************************/
/***********************************************************/
/*                 ファイル入出力関連関数                  */
/***********************************************************/
extern WFC_INT32 wfc_com_read_binary(WFC_CLASS *wfc, WFC_UINT8 *filename, WFC_UINT8 **data);
extern WFC_INT16 wfc_com_write_binary(WFC_UINT8 *filename, WFC_UINT8 *data, WFC_UINT32 size, WFC_UINT8 mkdir);

/***********************************************************/
/*                 文字コード変換関連関数                  */
/***********************************************************/
extern WFC_INT16 wfc_com_convert_internal(WFC_CLASS *wfc, WFC_UINT8 *in, WFC_CHAR *dst, WFC_UINT16 size);
extern WFC_INT16 wfc_com_convert_external(WFC_CLASS *wfc, WFC_CHAR *in, WFC_UINT8 *dst, WFC_UINT16 size, WFC_UINT8 caps_flg);
extern WFC_INT16 wfc_com_word_info_internal(WFC_CLASS *wfc_class, NJ_WORD_INFO *nj_info, WFC_WORD_INFO *wfc_info);
extern WFC_INT16 wfc_com_word_info_external(WFC_CLASS *wfc_class, NJ_WORD_INFO *nj_info, WFC_WORD_INFO *wfc_info);
extern WFC_INT32 wfc_com_utf16_to_utf8(WFC_UINT8 *utf16, WFC_UINT8 *utf8, WFC_UINT8 endian, WFC_UINT16 size);
extern WFC_INT32 wfc_com_utf8_to_utf16(WFC_UINT8 *utf8, WFC_UINT8 *utf16, WFC_UINT8 endian, WFC_UINT16 size);
extern WFC_INT32 wfc_com_to_upper(WFC_UINT8 caps, WFC_UINT8 caps_2nd_idx, WFC_NJ_LETTERSET* letterset, WFC_UINT8* pSrc, WFC_UINT8* pDst, WFC_INT16 src_len);
extern WFC_INT32 wfc_com_to_lower(WFC_NJ_LETTERSET* letterset, WFC_UINT8* pSrc, WFC_UINT8* pDst, WFC_INT16 src_len);

/***********************************************************/
/*                   予測候補取得関連関数                  */
/***********************************************************/
extern WFC_INT16 wfc_com_get_prediction(WFC_CLASS *wfc, WFC_UINT16 s_cnt);
extern WFC_INT16 wfc_com_get_prediction_mix(WFC_CLASS *wfc, WFC_UINT16 s_cnt);
extern WFC_VOID wfc_com_set_init_candidate(WFC_CAND *cand_info);
extern WFC_VOID wfc_com_set_init_separate_info(WFC_PARSE_FILTER_OPTION *parse_foption);
extern WFC_VOID wfc_com_init_swipe_area(WFC_SWIPE_AREA *swipe_area);
extern WFC_INT16 wfc_conv_hash_filter(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_pred_mix_filter(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_pred_mix_filter2(NJ_CLASS *iwnn, NJ_PHASE2_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_parse_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_parse_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_separate_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_separate_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_comp_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_comp_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_wubi_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_wubi_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_hangul_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_hangul_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_swipe_filter_phase1(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_swipe_filter_phase3(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);
extern WFC_INT16 wfc_conv_get_search_string(WFC_CLASS *wfc, WFC_CHAR *str);
extern WFC_INT16 wfc_conv_parsed_analyze(WFC_CLASS *wfc, WFC_CHAR *yomi, WFC_UINT8 input_len, NJ_YOMI_VARIANT_OPTION *variant_option);
extern WFC_INT16 wfc_com_calc_pos(WFC_CLASS *wfc, WFC_INT16 pos, WFC_UINT8 mode);
extern WFC_INT16 wfc_str_get_zenkouho(WFC_CLASS *wfc, WFC_UINT16 s_cnt, WFC_UINT16 *t_cnt);

/***********************************************************/
/*                   重複候補削除関連関数                  */
/***********************************************************/
extern WFC_INT16 wfc_com_hash_filter_init(WFC_CLASS *wfc);
extern WFC_INT16 wfc_com_hash_filter_destroy(WFC_CLASS *wfc);

/***********************************************************/
/*                       辞書関連関数                      */
/***********************************************************/
extern WFC_DIC_SET_INFO* wfc_dic_find_dicsetinfo(WFC_CLASS *wfc, WFC_UINT8 dic_set_num);
extern WFC_INT16 wfc_dic_create_dic(WFC_CLASS *wfc, WFC_UINT16 type);
extern WFC_INT16 wfc_dic_check_dic(WFC_CLASS *wfc, WFC_UINT16 type);

/***********************************************************/
/*                   システム関連関数                      */
/***********************************************************/
extern WFC_VOID wfc_sys_memset(WFC_VOID *s, WFC_UINT8 c, WFC_UINT32 n);
extern WFC_VOID* wfc_sys_memcpy(WFC_VOID *s1, WFC_VOID *s2, WFC_UINT32 n);
extern WFC_INT32 wfc_sys_memcmp(const WFC_VOID *s1, const WFC_VOID *s2, WFC_UINT32 n);
extern WFC_VOID* wfc_sys_malloc(WFC_UINT32 n, WFC_FUNC_ALLOCATOR *func_allocator);
extern WFC_VOID wfc_sys_free(WFC_VOID *ptr, WFC_FUNC_ALLOCATOR *func_allocator);

extern WFC_FILE* wfc_sys_fopen(WFC_FILE **stream, WFC_UINT8 *filename, const WFC_UINT8 *mode);
extern WFC_INT32 wfc_sys_fseek(WFC_FILE *stream, WFC_INT32 offset, WFC_INT32 origin);
extern WFC_INT32 wfc_sys_ftell(WFC_FILE *stream);
extern WFC_INT32 wfc_sys_fread(WFC_VOID *ptr, WFC_INT32 size, WFC_INT32 n, WFC_FILE *stream);
extern WFC_INT32 wfc_sys_fwrite(WFC_VOID *ptr, WFC_INT32 size, WFC_INT32 n, WFC_FILE *stream);
extern WFC_VOID wfc_sys_fclose(WFC_FILE *stream);
extern WFC_UINT8* wfc_sys_fgets(WFC_UINT8 *ptr, WFC_INT16 size, WFC_FILE *stream);
extern WFC_VOID wfc_sys_setbuf(WFC_FILE *stream, WFC_UINT8 *ptr);

extern WFC_UINT8* wfc_sys_strcpy(WFC_UINT8 *s1, const WFC_UINT8 *s2);
extern WFC_UINT8* wfc_sys_strncpy(WFC_UINT8 *s1, const WFC_UINT8 *s2, WFC_UINT16 n);
extern WFC_UINT8* wfc_sys_strcat(WFC_UINT8 *s1, const WFC_UINT8 *s2);
extern WFC_INT32 wfc_sys_strlen(const WFC_UINT8 *s);
extern WFC_INT32 wfc_sys_strcmp(const WFC_UINT8 *s1, const WFC_UINT8 *s2);
extern WFC_UINT8* wfc_sys_strtok(WFC_UINT8 *str, const WFC_UINT8 *delim);
extern WFC_UINT8* wfc_sys_strtokr(WFC_UINT8 *str, const WFC_UINT8 *delim, WFC_UINT8 **saveptr);
extern WFC_INT32 wfc_sys_strtol(WFC_UINT8 *s, WFC_UINT8 **endptr, WFC_INT32 base);
extern WFC_INT16 wfc_sys_atoi(WFC_UINT8 *nptr);
extern WFC_UINT8* wfc_sys_strstr(WFC_UINT8 *s1, WFC_UINT8 *s2);

extern WFC_INT32 wfc_sys_sprintf(WFC_UINT8 *dst, const WFC_UINT8 *fmt, ...);
extern WFC_UINT16* wfc_sys_nj_strcpy(WFC_UINT16 *dst, WFC_UINT16 *src);
extern WFC_UINT16* wfc_sys_nj_strncpy(WFC_UINT16 *dst, WFC_UINT16 *src, WFC_UINT16 n);
extern WFC_UINT16 wfc_sys_nj_strlen(WFC_UINT16 *c);
extern WFC_INT16 wfc_sys_nj_strcmp(WFC_UINT16 *s1, WFC_UINT16 *s2);
extern WFC_INT16 wfc_sys_nj_strncmp(WFC_UINT16 *s1, WFC_UINT16 *s2, WFC_UINT16 n);
extern WFC_CHAR* wfc_sys_nj_strcat(WFC_CHAR *dst, WFC_CHAR *src);
extern WFC_UINT16 wfc_sys_nj_charlen(WFC_CHAR *c);

extern WFC_INT16 wfc_sys_mkdirs(WFC_UINT8 *path);

#ifdef __cplusplus
   }
#endif

#endif /* WFC_COMMON_H */
