/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2026 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_option.h
 *
 *  @brief  Wnn Framework Core オプション定義ファイル
 *
 */
/***********************************************************/
#ifndef WFC_OPTION_H
#define WFC_OPTION_H

/***********************************************************/
/*                     コンパイルオプション                */
/***********************************************************/
#define NJ_ADD_STATE_TYPE2              1    /**< 状況設定バイアス値自動更新オプション */
#define NJ_OPT_DIC_STORAGE              1    /**< ストレージ辞書オプション             */

#define NJ_MAX_DIC                     30    /**< 最大辞書マウント数              */
#define NJ_MAX_LEN                     55    /**< 最大読み文字列長                */
#define NJ_MAX_RESULT_LEN              55    /**< 最大出力文字列長                */
#define NJ_MAX_ADDITIONAL_LEN         110    /**< 最大付加情報文字列長            */
#define NJ_MAX_MORPHO_LEN              55    /**< 最大形態素解析文字列            */
#define NJ_MAX_USER_LEN                55    /**< ユーザ辞書 最大読み文字列長     */
#define NJ_MAX_USER_KOUHO_LEN          55    /**< ユーザ辞書 最大出力文字列長     */
#define NJ_MAX_USER_ADDITIONAL_LEN    110    /**< ユーザ辞書 最大付加情報文字列長 */
#define NJ_MAX_USER_COUNT             200    /**< ユーザ辞書 最大登録数           */
#define NJ_MAX_CANDIDATE              300    /**< 最大取得全候補数                */
#define NJ_MAX_CHARSET                255    /**< あいまい文字最大登録数          */

#endif /* WFC_OPTION_H */
