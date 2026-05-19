/**
 * @file
 *  [拡張]残文字予測擬似候補部定義
 *
 *   残文字予測候補取得を使用する為の外部関数宣言を行う
 *
 * @author
 *   Copyright (C) OMRON DIGITAL Co., Ltd. 2018-2025 All Rights Reserved.
 */

/************************************************/
/*           インクルードファイル               */
/************************************************/
#ifndef NJEX_RMNGIJI_H
#define NJEX_RMNGIJI_H
#include "nj_lib.h"
#include "nj_dicif.h"

/************************************************/
/* 辞書頻度定義                                 */
/************************************************/
#define NJ_DEFAULT_FREQ_DIC_RMN_PROGRAM_H_HIGH    0      /**< デフォルト辞書頻度::残文字予測擬似辞書[変換用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_RMN_PROGRAM_H_BASE    10     /**< デフォルト辞書頻度::残文字予測擬似辞書[変換用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_RMN_PROGRAM_Y_HIGH    10     /**< デフォルト辞書頻度::残文字予測擬似辞書[予測用]-最高-         */
#define NJ_DEFAULT_FREQ_DIC_RMN_PROGRAM_Y_BASE    0      /**< デフォルト辞書頻度::残文字予測擬似辞書[予測用]-底上げ-       */
#define NJ_DEFAULT_FREQ_DIC_RMN_PROGRAM_M_HIGH    0      /**< デフォルト辞書頻度::残文字予測擬似辞書[形態素解析用]-最高-   */
#define NJ_DEFAULT_FREQ_DIC_RMN_PROGRAM_M_BASE    10     /**< デフォルト辞書頻度::残文字予測擬似辞書[形態素解析用]-底上げ- */

/**
 * 処理結果保持件数
 *
 * - 初期値：１００
 */
#ifndef NJEX_RMN_WORK_CNT
#define NJEX_RMN_WORK_CNT   100
#endif

/************************************************/
/* 残文字予測候補部定義                        */
/************************************************/
/**
 * 残文字予測拡張領域構造体
 */
typedef struct {
    NJ_RESULT    rmn_result[NJEX_RMN_WORK_CNT];    /* 残文字予測処理結果 */
    NJ_CURSOR    cursor;                           /* 検索カーソル */
    NJ_DIC_SET   dic_set;                          /* 辞書セット */
    NJ_UINT32    count;                            /* 検索結果保存件数 */
    NJ_CHAR      string[NJ_MAX_ADDITIONAL_LEN + NJ_TERM_LEN];    /* 作業用文字列 */
} NJEX_RMN_WORK;

/************************************************/
/* 辞書インタフェース extern 宣言               */
/************************************************/
NJ_EXTERN NJ_INT16 njex_rmn_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message);

#endif /* NJEX_RMNGIJI_H */
