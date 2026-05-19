/**
 * @file
 *  [拡張]助詞補完予測擬似候補部定義
 *
 *   助詞補完予測擬似候補取得を使用する為の外部関数宣言を行う
 *
 * @author
 *   Copyright (C) OMRON DIGITAL Co., Ltd. 2020-2025 All Rights Reserved.
 */

/************************************************/
/*           インクルードファイル               */
/************************************************/
#ifndef NJEX_PCP_GIJI_H
#define NJEX_PCP_GIJI_H
#include "nj_lib.h"
#include "nj_dicif.h"

/************************************************/
/* 辞書頻度定義                                 */
/************************************************/
#define NJ_DEFAULT_FREQ_DIC_PCP_PROGRAM_H_HIGH       0    /**< デフォルト辞書頻度::助詞補完予測擬似辞書[変換用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_PCP_PROGRAM_H_BASE      10    /**< デフォルト辞書頻度::助詞補完予測擬似辞書[変換用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_PCP_PROGRAM_Y_HIGH      10    /**< デフォルト辞書頻度::助詞補完予測擬似辞書[予測用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_PCP_PROGRAM_Y_BASE       0    /**< デフォルト辞書頻度::助詞補完予測擬似辞書[予測用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_PCP_PROGRAM_M_HIGH       0    /**< デフォルト辞書頻度::助詞補完予測擬似辞書[形態素解析用]-最高-   */
#define NJ_DEFAULT_FREQ_DIC_PCP_PROGRAM_M_BASE      10    /**< デフォルト辞書頻度::助詞補完予測擬似辞書[形態素解析用]-底上げ- */

/************************************************/
/* 助詞補完予測時の曖昧検索用定義               */
/************************************************/

/**
 * 曖昧検索対象最大文字列長
 * - 取りうる範囲：0～NJ_MAX_LEN
 */
#ifndef NJEX_PCP_MAX_AIMAI_TARGET_LEN
#define NJEX_PCP_MAX_AIMAI_TARGET_LEN 2
#endif /* NJEX_PCP_MAX_AIMAI_TARGET_LEN */


/************************************************/
/* 辞書インタフェース extern 宣言               */
/************************************************/
NJ_EXTERN NJ_INT16 njex_pcp_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message);

#endif /* NJEX_PCP_GIJI_H */
