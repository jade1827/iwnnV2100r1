/**
 * @file
 *  [拡張]数詞付き数字変換候補部定義（中国語用）
 *
 *   数詞付き数字変換候補取得を使用する為の外部関数宣言を行う
 *
 * @author
 *   Copyright (C) OMRON DIGITAL Co., Ltd. 2018-2025 All Rights Reserved.
 */

/************************************************/
/*           インクルードファイル               */
/************************************************/
#ifndef NJEX_NMSCGIJI_ZH_H
#define NJEX_NMSCGIJI_ZH_H
#include "nj_lib.h"
#include "nj_dicif.h"

/************************************************/
/* 辞書頻度定義                                 */
/************************************************/
#define NJ_DEFAULT_FREQ_DIC_NMSCZH_PROGRAM_H_HIGH    10    /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[変換用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_NMSCZH_PROGRAM_H_BASE    0     /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[変換用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_NMSCZH_PROGRAM_Y_HIGH    0     /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[予測用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_NMSCZH_PROGRAM_Y_BASE    10    /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[予測用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_NMSCZH_PROGRAM_M_HIGH    0     /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[形態素解析用]-最高-   */
#define NJ_DEFAULT_FREQ_DIC_NMSCZH_PROGRAM_M_BASE    10    /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[形態素解析用]-底上げ- */

/**
* 処理結果保持件数
*
* - 初期値：１００
*/
#ifndef NJEX_NMSCZH_WORK_CNT
#define NJEX_NMSCZH_WORK_CNT   100
#endif

/**
 * 数字の最大桁
 *
 * - 最大8桁
 */
#ifndef NJ_MAX_NMSCZH_DIGIT_TOP
#define NJ_MAX_NMSCZH_DIGIT_TOP 16
#endif

#ifndef NJ_MAX_NMSCZH_DIGIT_BOTTOM
#define NJ_MAX_NMSCZH_DIGIT_BOTTOM 8
#endif

/**
 * 数字読みの最大長
 *
 * - 最大8桁想定のため15文字まで
 */
#ifndef NJ_MAX_NMSCZH_YOMI
#define NJ_MAX_NMSCZH_YOMI   15
#endif

/************************************************/
/* 数字読み検索テーブル位置定義                 */
/************************************************/
/**
* 数字読み検索テーブル位置拡張領域構造体
*/
typedef struct {
    NJ_UINT16 yomi[NJ_MAX_NMSCZH_YOMI + NJ_TERM_LEN];                  /* 読み */
    NJ_INT16  yomi_connect_index[NJ_MAX_NMSCZH_YOMI + NJ_TERM_LEN];    /* 読み->アルファベットのインデックス */
    NJ_UINT16 kansuuji_hyouki_array[NJ_MAX_NMSCZH_YOMI + NJ_TERM_LEN]; /* 前回の漢数字を示す配列 */
    NJ_UINT16 suuji_array_len;                                         /* 先頭から連続した数字数 */
    NJ_UINT16 suuji_len;                                               /* 表示中の数字配列数 */
    NJ_UINT16 suuji_index_cnt;                                         /* 作成した数字の個数 */
    NJ_UINT32 suushi_start[5];                                          /* 数詞開始番号 */

    NJ_UINT8   font_type;                                                                /**< 字体種別（簡体字 or 繁体字）          */
#define NJEX_NMSCZH_FONT_TYPE_SIMPLIFIED  0                                              /**< NJEX_NMSCZH_WORK::font_type 簡体字    */
#define NJEX_NMSCZH_FONT_TYPE_TRADITIONAL 1                                              /**< NJEX_NMSCZH_WORK::font_type 繁体字    */

    NJ_UINT8   input_type;                                                               /**< 入力種別                              */
#define NJEX_NMSCZH_INPUT_TYPE_PINYIN     0                                              /**< NJEX_NMSCZH_WORK::input_type PinYin   */
#define NJEX_NMSCZH_INPUT_TYPE_BOPOMOFO   1                                              /**< NJEX_NMSCZH_WORK::input_type Bopomofo */
} NJEX_NMSCZH_WORK;

/***********************************************************************
 * 辞書インタフェース extern 宣言
 ***********************************************************************/
NJ_EXTERN NJ_INT16 njex_nmscgiji_dic_zh(NJ_CLASS* iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE* message);

#endif /* NJEX_NMSCGIJI_ZH_H */
