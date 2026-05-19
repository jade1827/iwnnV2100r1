/**
 * @file
 *  [拡張]助詞始まり用付属語擬似候補部定義
 *
 * @author
 *   Copyright (C) OMRON DIGITAL Co., Ltd. 2019-2025 All Rights Reserved.
 */

/************************************************/
/*           インクルードファイル               */
/************************************************/
#ifndef NJEX_FZKGIJI_H
#define NJEX_FZKGIJI_H
#include "nj_lib.h"
#include "nj_dicif.h"

/************************************************/
/*                辞書頻度定義                  */
/************************************************/
#define NJ_DEFAULT_FREQ_DIC_FZK_PROGRAM_H_HIGH  1000    /**< デフォルト辞書頻度::付属語擬似辞書[変換用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_FZK_PROGRAM_H_BASE  1000    /**< デフォルト辞書頻度::付属語擬似辞書[変換用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_FZK_PROGRAM_Y_HIGH     0    /**< デフォルト辞書頻度::付属語擬似辞書[予測用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_FZK_PROGRAM_Y_BASE    10    /**< デフォルト辞書頻度::付属語擬似辞書[予測用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_FZK_PROGRAM_M_HIGH     0    /**< デフォルト辞書頻度::付属語擬似辞書[形態素解析用]-最高-   */
#define NJ_DEFAULT_FREQ_DIC_FZK_PROGRAM_M_BASE    10    /**< デフォルト辞書頻度::付属語擬似辞書[形態素解析用]-底上げ- */

/************************************************/
/*       辞書インタフェース extern 宣言         */
/************************************************/
NJ_EXTERN NJ_INT16 njex_fzk_giji_dic(NJ_CLASS* iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE* message);

#endif /* NJEX_FZKGIJI_H */
