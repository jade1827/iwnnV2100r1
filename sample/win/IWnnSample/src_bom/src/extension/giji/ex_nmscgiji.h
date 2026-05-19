/**
 * @file
 *  [拡張]数詞付き数字変換候補部定義
 *
 *   数詞付き数字変換候補取得を使用する為の外部関数宣言を行う
 *
 * @author
 *   Copyright (C) OMRON DIGITAL Co., Ltd. 2009-2025 All Rights Reserved.
 */

/************************************************/
/*           インクルードファイル               */
/************************************************/
#ifndef NJEX_NMSCGIJI_H
#define NJEX_NMSCGIJI_H
#include "nj_lib.h"
#include "nj_dicif.h"

/************************************************/
/* 辞書頻度定義                                 */
/************************************************/
#define NJ_DEFAULT_FREQ_DIC_NMSC_PROGRAM_H_HIGH    10    /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[変換用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_NMSC_PROGRAM_H_BASE    0     /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[変換用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_NMSC_PROGRAM_Y_HIGH    0     /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[予測用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_NMSC_PROGRAM_Y_BASE    10    /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[予測用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_NMSC_PROGRAM_M_HIGH    0     /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[形態素解析用]-最高-   */
#define NJ_DEFAULT_FREQ_DIC_NMSC_PROGRAM_M_BASE    10    /**< デフォルト辞書頻度::数詞付き数字変換擬似辞書[形態素解析用]-底上げ- */

/***********************************************************************
 * 辞書インタフェース extern 宣言
 ***********************************************************************/
NJ_EXTERN NJ_INT16 njex_nmscgiji_dic(NJ_CLASS* iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE* message);

#endif /* NJEX_NMSCGIJI_H */
