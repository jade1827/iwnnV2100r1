/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2026 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_lib.h
 *
 *  @brief  Wnn Framework Core 公開 ヘッダファイル
 *
 */
/***********************************************************/
#ifndef WFC_LIB_H
#define WFC_LIB_H

#include "wfc_option.h"
#include "nj_lib.h"
#include "ex_giji.h"

#ifdef __cplusplus
   extern "C" {
#endif

#define WFC_VERSION "Wnn Framework Core Version.2.10.0"


/****************************************************************************/
/*                            DEFINE定義                                    */
/****************************************************************************/
/* 数字型 */
/** 8bit 整数 */
typedef signed char    WFC_INT8;
/** 16bit 整数 */
typedef signed short   WFC_INT16;
/** 32bit 整数 */
typedef signed long    WFC_INT32;
/** 8bit 符号なし整数 */
typedef unsigned char  WFC_UINT8;
/** 16bit 符号なし整数 */
typedef unsigned short WFC_UINT16;
/** 32bit 符号なし整数 */
typedef unsigned long  WFC_UINT32;

/** VOID型 */
typedef void           WFC_VOID;

/** 文字型 */
typedef unsigned short WFC_CHAR;

/** UTF16 1文字分のサイズ */
#define WFC_UTF16_CHAR_SIZE    2

/** エラーコード取得マクロ */
#define WFC_GET_ERR_CODE(x)    ((WFC_INT16)((x) ^ 0x8000))

/** エラーコード取得マクロ(32bitデータ対象) */
#define WFC_GET_ERR_CODE_32(x)    ((WFC_INT16)((x) ^ 0x80008000))

/** エラー定義 */
#define WFC_ERR_PARAM_NULL_WFC                           0x0001    /**< WFC解析情報クラスにNULLが指定されました                      */
#define WFC_ERR_PARAM_NULL_INPUT                         0x0002    /**< 入力文字列にNULLが指定されました                             */
#define WFC_ERR_INVALID_ENDIAN                           0x0003    /**< 不正なエンディアンが指定されました                           */
#define WFC_ERR_PARAM_NULL_STATE                         0x0004    /**< 状況設定構造体にNULLが指定されました                         */
#define WFC_ERR_PARAM_NULL_CONF                          0x0005    /**< confファイルにNULLが指定されました                           */
#define WFC_ERR_DICSET_NO_FREE_AREA                      0x0006    /**< 利用可能な辞書セット空き領域がありません                     */
#define WFC_ERR_PARAM_NULL_DICSET                        0x0007    /**< 辞書セット情報構造体にNULLが指定されました                   */
#define WFC_ERR_PARAM_NULL_RESULT                        0x0008    /**< 処理結果構造体にNULLが指定されました                         */
#define WFC_ERR_INVALID_LEARN                            0x0009    /**< 学習フラグに不正な値が指定されました                         */
#define WFC_ERR_INVALID_TYPE                             0x000A    /**< 辞書種別に不正な値が指定されました                           */
#define WFC_ERR_INVALID_INDEX                            0x000B    /**< インデックスに不正な値が指定されました                       */
#define WFC_ERR_INVALID_SEG_POS                          0x000C    /**< 文節位置に不正な値が指定されました                           */
#define WFC_ERR_INVALID_BUF                              0x000D    /**< 出力バッファに不正な値が指定されました                       */
#define WFC_ERR_INVALID_S_CNT                            0x000E    /**< 検索候補数に不正な値が指定されました                         */
#define WFC_ERR_INVALID_T_CNT                            0x000F    /**< 全候補合計件数に不正な値が指定されました                     */
#define WFC_ERR_INVALID_ADDINFO_POS                      0x0010    /**< 付加情報取得位置に不正な値が指定されました                   */
#define WFC_ERR_INVALID_NO_RESULT                        0x0011    /**< 処理結果リストに候補がありません                             */
#define WFC_ERR_INVALID_SEARCH_METHOD                    0x0012    /**< 検索方法指定が不正です                                       */
#define WFC_ERR_INVALID_SEARCH_ORDER                     0x0013    /**< 検索順序指定が不正です                                       */
#define WFC_ERR_INVALID_YOMI_NULL                        0x0014    /**< 読み文字列にNULLが指定されました                             */
#define WFC_ERR_INVALID_REPRO_NULL                       0x0015    /**< 候補文字列にNULLが指定されました                             */
#define WFC_ERR_INVALID_HINSI_GROUP                      0x0016    /**< 品詞グループ指定が不正です                                   */
#define WFC_ERR_INVALID_WORD_TYPE                        0x0017    /**< 登録先辞書種別指定が不正です                                 */
#define WFC_ERR_INVALID_CONNECT_FLG                      0x0018    /**< 関係学習フラグ指定が不正です                                 */
#define WFC_ERR_INVALID_MODE                             0x0019    /**< 変換モード指定が不正です                                     */
#define WFC_ERR_INVALID_CAND_TYPE                        0x001A    /**< 候補取得タイプ指定が不正です                                 */
#define WFC_ERR_INVALID_DICSET                           0x001B    /**< 辞書セット指定が不正です                                     */
#define WFC_ERR_INVALID_LENGTH                           0x001C    /**< 文字列長指定が不正です                                       */
#define WFC_ERR_INVALID_FORMAT_CONF                      0x001D    /**< confファイルのフォーマットが不正です                         */
#define WFC_ERR_PARAM_NULL_CONJ                          0x001E    /**< 活用形変形データファイルにNULLが指定されました               */
#define WFC_ERR_PARAM_NULL_PROF                          0x001F    /**< ユーザプロファイルデータファイルにNULLが指定されました       */
#define WFC_ERR_PARAM_NULL_PROCESS_LEN                   0x0020    /**< 解析終了文字列長にNULLが指定されました                       */
#define WFC_ERR_PARAM_NULL_WORD_INFO                     0x0021    /**< 単語登録情報にNULLが指定されました                           */
#define WFC_ERR_INVALID_FLAG                             0x0022    /**< 不正なフラグが指定されました                                 */
#define WFC_ERR_INVALID_WORD_INFO                        0x0023    /**< 単語登録情報が不正です                                       */
#define WFC_ERR_BUFFER_NOT_ENOUGH                        0x0024    /**< 出力バッファのサイズが不足しています                         */
#define WFC_ERR_INPUT_TOO_LONG                           0x0025    /**< 最大文字数を超える入力文字列が指定されました                 */
#define WFC_ERR_NULL_MIX_AREA                            0x0026    /**< 交ぜ書きに必要な領域がNULLです                               */
#define WFC_ERR_INVALID_CHARSET_CNT                      0x0027    /**< 曖昧検索文字セット数に不正な値が指定されました               */
#define WFC_ERR_INVALID_INITIALSET_CNT                   0x0028    /**< 声母ファジーセット数に不正な値が指定されました               */
#define WFC_ERR_INVALID_FINALSET_CNT                     0x0029    /**< 韻母ファジーセット数に不正な値が指定されました               */
#define WFC_ERR_INVALID_PARSE_DIC                        0x002A    /**< 分割辞書セットが不正です                                     */
#define WFC_ERR_NOT_ALIGNED_CHARSET                      0x002B    /**< 曖昧検索文字セットの指定順が不正です                         */
#define WFC_ERR_NOT_ALIGNED_INITIALS_SET                 0x002C    /**< 声母ファジーセットの指定順が不正です                         */
#define WFC_ERR_NOT_ALIGNED_FINALS_SET                   0x002D    /**< 韻母ファジーセットの指定順が不正です                         */
#define WFC_ERR_PARAM_NULL_DIC_SET_OPTION                0x002E    /**< 辞書セットオプション情報にNULLが指定されました               */
#define WFC_ERR_NULL_PARSE_AREA                          0x002F    /**< 入力分割に必要な領域がNULLです                               */
#define WFC_ERR_INVALID_START_POS                        0x0030    /**< 開始位置が不正です                                           */
#define WFC_ERR_INVALID_ADD_WORD_MODE                    0x0031    /**< 単語登録のモードが不正です                                   */
#define WFC_ERR_INVALID_WORD_STRING                      0x0032    /**< 単語登録の文字列が不正です                                   */
#define WFC_ERR_INVALID_INPUT                            0x0033    /**< 入力文字列が不正です                                         */
#define WFC_ERR_INVALID_GET_WORD_TYPE                    0x0034    /**< 単語取得種別が不正です                                       */
#define WFC_ERR_USER_DIC_FUL                             0x0035    /**< ユーザ辞書がいっぱいになりました                             */
#define WFC_ERR_SAME_WORD                                0x0036    /**< ユーザ辞書に同じ単語が登録されています                       */
#define WFC_ERR_PARAM_NULL_USE_FLAGS                     0x0037    /**< 使用辞書情報にNULLが指定されました                           */
#define WFC_ERR_INVALID_USE_FLAGS_CNT                    0x0038    /**< 使用辞書情報数に不正な値が指定されました                     */
#define WFC_ERR_INVALID_LETTERSET_CNT                    0x0039    /**< 大文字小文字セット数に不正な値が指定されました               */
#define WFC_ERR_PARAM_NULL_CONV_OPTION                   0x003A    /**< 予測変換オプションにNULLが指定されました                     */
#define WFC_ERR_PARAM_NULL_FILE_PATH                     0x003B    /**< ファイルパスにNULLが指定されました                           */
#define WFC_ERR_SEARCH_WORD_SET_DIC_TYPE                 0x003C    /**< 検索対象辞書設定が不正です                                   */
#define WFC_ERR_TOO_LONG_PATH                            0x003D    /**< パスが格納配列長より長いです                                 */
#define WFC_ERR_INVALID_LIMIT_RENBUN_CAND                0x003E    /**< 連文節変換候補複数取得制限に不正な値が指定されました         */
#define WFC_ERR_INVALID_MLD_MODE                         0x003F    /**< 学習辞書操作モード指定が不正です                             */
#define WFC_ERR_DIC_NO_FREE_AREA                         0x0040    /**< 利用可能な辞書マウント領域がありません                       */
#define WFC_ERR_PARAM_NULL_SWIPE_AREA                    0x0041    /**< スワイプ入力領域にNULLが指定されました                       */
#define WFC_ERR_PARAM_NULL_SWIPE_INPUT                   0x0042    /**< スワイプ入力情報にNULLが指定されました                       */
#define WFC_ERR_INVALID_CAPS_TYPE                        0x0043    /**< キャピタライズ制御タイプに不正な値が指定されました           */
#define WFC_ERR_INVALID_RECOGNIZED_STRING                0x0044    /**< スワイプ入力情報の認識文字列が不正です                       */
#define WFC_ERR_INVALID_SEARCH_KEY_SET_SIZE              0x0045    /**< スワイプ入力情報の検索キーセット数が不正です                 */
#define WFC_ERR_INVALID_SEARCH_KEY_SET_STRING            0x0046    /**< スワイプ入力情報の検索キー文字列が不正です                   */
#define WFC_ERR_INVALID_REGEX_STRING                     0x0047    /**< スワイプ入力情報の正規表現文字列が不正です                   */
#define WFC_ERR_PARAM_NULL_DIC_INFO                      0x0048    /**< 辞書情報にNULLが指定されました                               */
#define WFC_ERR_NULL_DIC_HANDLE                          0x0049    /**< 辞書ハンドルにNULLが指定されました                           */
#define WFC_ERR_INVALID_DIC_HANDLE                       0x0050    /**< 辞書ハンドルが不正です                                       */
#define WFC_ERR_INVALID_TARGET_SEG_POS                   0x0051    /**< 対象文節位置が不正です                                       */
#define WFC_ERR_INVALID_TARGET_STATUS                    0x0052    /**< 仮確定候補状態が不正です                                     */
#define WFC_ERR_PARAM_NULL_ARRAY                         0x0053    /**< 引数の配列にNULLが指定されました                             */

#define WFC_ERR_INTERNAL                                 0x0063    /**< 内部エラー(発生しない)                                       */

#define WFC_ERR_IWNN_NJX_INIT                            0x0064    /**< iWnnエンジンAPIエラー(njx_init())                            */
#define WFC_ERR_IWNN_NJX_SET_STATE                       0x0065    /**< iWnnエンジンAPIエラー(njx_set_state())                       */
#define WFC_ERR_IWNN_NJX_GET_STATE                       0x0066    /**< iWnnエンジンAPIエラー(njx_get_state())                       */
#define WFC_ERR_IWNN_NJX_DEL_WORD                        0x0067    /**< iWnnエンジンAPIエラー(njx_delete_word())                     */
#define WFC_ERR_IWNN_NJX_ADD_WORD                        0x0068    /**< iWnnエンジンAPIエラー(njx_add_word())                        */
#define WFC_ERR_IWNN_NJX_GET_DHANDLE                     0x0069    /**< iWnnエンジンAPIエラー(njx_get_dic_handle())                  */
#define WFC_ERR_IWNN_NJX_GET_CAND                        0x006A    /**< iWnnエンジンAPIエラー(njx_get_candidate())                   */
#define WFC_ERR_IWNN_NJX_GET_STROKE                      0x006B    /**< iWnnエンジンAPIエラー(njx_get_stroke())                      */
#define WFC_ERR_IWNN_NJX_UNDO                            0x006C    /**< iWnnエンジンAPIエラー(njx_undo())                            */
#define WFC_ERR_IWNN_NJX_GET_CHAR_TYPE                   0x006D    /**< iWnnエンジンAPIエラー(njx_get_char_type())                   */
#define WFC_ERR_IWNN_NJX_ZENKOUHO                        0x006E    /**< iWnnエンジンAPIエラー(njx_zenkouho())                        */
#define WFC_ERR_IWNN_NJX_GET_ADD_INFO                    0x006F    /**< iWnnエンジンAPIエラー(njx_get_additional_info())             */
#define WFC_ERR_IWNN_NJX_SEARCH_WORD                     0x0070    /**< iWnnエンジンAPIエラー(njx_search_word())                     */
#define WFC_ERR_IWNN_NJX_ANALYZE                         0x0071    /**< iWnnエンジンAPIエラー(njx_analyze())                         */
#define WFC_ERR_IWNN_NJX_CONV                            0x0072    /**< iWnnエンジンAPIエラー(njx_conv())                            */
#define WFC_ERR_IWNN_NJEX_GET_GIJI                       0x0073    /**< iWnnエンジンAPIエラー(njex_get_giji())                       */
#define WFC_ERR_IWNN_NJX_GET_WORD                        0x0074    /**< iWnnエンジンAPIエラー(njex_get_word())                       */
#define WFC_ERR_IWNN_NJX_SELECT                          0x0075    /**< iWnnエンジンAPIエラー(njx_select())                          */
#define WFC_ERR_IWNN_NJX_SET_OPTION                      0x0076    /**< iWnnエンジンAPIエラー(njx_set_option())                      */
#define WFC_ERR_IWNN_NJX_CREATE_DIC                      0x0077    /**< iWnnエンジンAPIエラー(njx_create_dic())                      */
#define WFC_ERR_IWNN_NJX_CHECK_DIC                       0x0078    /**< iWnnエンジンAPIエラー(njx_check_dic())                       */
#define WFC_ERR_IWNN_NJX_GET_USER_PROF_DATA_SIZE         0x0079    /**< iWnnエンジンAPIエラー(njx_get_user_prof_data_size())         */
#define WFC_ERR_IWNN_NJX_IMPORT_USER_PROF_DATA           0x008A    /**< iWnnエンジンAPIエラー(njx_import_user_prof_data())           */
#define WFC_ERR_IWNN_NJX_EXPORT_USER_PROF_DATA           0x008B    /**< iWnnエンジンAPIエラー(njx_export_user_prof_data())           */
#define WFC_ERR_IWNN_NJX_FZK_CONV                        0x008C    /**< iWnnエンジンAPIエラー(njx_fzk_conv())                        */
#define WFC_ERR_IWNN_MMX_SPLIT_WORD                      0x008D    /**< iWnnエンジンAPIエラー(mmx_split_word())                      */
#define WFC_ERR_IWNN_MMX_GET_INFO                        0x008E    /**< iWnnエンジンAPIエラー(mmx_get_info())                        */
#define WFC_ERR_IWNN_NJX_GET_WORD_INFO                   0x008F    /**< iWnnエンジンAPIエラー(njx_get_word_info())                   */
#define WFC_ERR_IWNN_NJX_GET_STROKE_WORD                 0x0090    /**< iWnnエンジンAPIエラー(njx_get_stroke_word())                 */
#define WFC_ERR_IWNN_MMX_GET_HINSI                       0x0091    /**< iWnnエンジンAPIエラー(mmx_get_hinsi())                       */
#define WFC_ERR_IWNN_NJX_DEL_CAND                        0x0092    /**< iWnnエンジンAPIエラー(njx_delete_candidate())                */
#define WFC_ERR_IWNN_NJX_MANAGE_LEARNDIC                 0x0093    /**< iWnnエンジンAPIエラー(njx_manage_learndic())                 */
#define WFC_ERR_IWNN_NJEX_REGEXP_COMPILE                 0x0094    /**< iWnnエンジンAPIエラー(njex_regexp_compile())                 */
#define WFC_ERR_IWNN_NJX_EXT_CONV                        0x0095    /**< iWnnエンジンAPIエラー(njx_ext_conv())                        */
#define WFC_ERR_IWNN_NJX_SET_TENTATIVE_RESULT            0x0096    /**< iWnnエンジンAPIエラー(njx_set_tentative_result())            */
#define WFC_ERR_IWNN_NJX_SET_ORIGINALTENTATIVE_RESULT    0x0097    /**< iWnnエンジンAPIエラー(njx_set_originaltentative_result())    */
#define WFC_ERR_IWNN_NJX_EXT_CONV_SELECT                 0x0098    /**< iWnnエンジンAPIエラー(njx_ext_conv_select())                 */
#define WFC_ERR_IWNN_NJX_CLEAR_EXT_INFO                  0x0099    /**< iWnnエンジンAPIエラー(njx_clear_ext_info())                  */
#define WFC_ERR_IWNN_NJX_MAX                             0x00C7    /**< iWnnエンジンAPIエラー系上限値(199)                           */
#define WFC_ERR_FAILED_FILE_OPEN                         0x00C8    /**< ファイルオープン失敗                                         */
#define WFC_ERR_FAILED_FILE_SEEK                         0x00C9    /**< ファイル読込位置設定失敗                                     */
#define WFC_ERR_FAILED_FILE_READ                         0x00CA    /**< ファイル読込失敗                                             */
#define WFC_ERR_FAILED_FILE_WRITE                        0x00CB    /**< ファイル書き込み失敗                                         */
#define WFC_ERR_FAILED_MAKE_DIR                          0x00CC    /**< フォルダ作成失敗                                             */

#define WFC_ERR_FAILED_FILE_MAX                          0x012B    /**< ファイルエラー系上限値(299)                                  */
#define WFC_ERR_FAILED_SYS_MALLOC                        0x012C    /**< メモリ割り当て失敗                                           */
#define WFC_ERR_FAILED_SYS_MAX                           0x018F    /**< システム関数エラー系上限値(399)                              */

/** 最大値定義 */
#define WFC_MAX_DIC                                             40    /**< 最大辞書マウント数              */
#define WFC_MAX_LEN                                             55    /**< 最大読み文字列長                */
#define WFC_MAX_RESULT_LEN                                      55    /**< 最大出力文字列長                */
#define WFC_MAX_ADDITIONAL_LEN                                 110    /**< 最大付加情報文字列長            */
#define WFC_MAX_MORPHO_LEN                (WFC_MAX_RESULT_LEN * 2)    /**< 最大形態素解析文字列            */
#define WFC_MAX_USER_LEN                                        55    /**< ユーザ辞書 最大読み文字列長     */
#define WFC_MAX_USER_KOUHO_LEN                                  55    /**< ユーザ辞書 最大出力文字列長     */
#define WFC_MAX_USER_ADDITIONAL_LEN                            110    /**< ユーザ辞書 最大付加情報文字列長 */
#define WFC_MAX_USER_COUNT                                     200    /**< ユーザ辞書 最大登録数           */
#define WFC_MAX_CANDIDATE                                      300    /**< 最大取得全候補数                */
#define WFC_MAX_MIX_LEN                                         15    /**< 最大交ぜ書き入力文字列長        */
#define WFC_MAX_LETTERSET                                       50    /**< 大文字小文字セット最大数        */

#define WFC_MAX_BUFFER_SIZE             ((WFC_MAX_LEN * 6) + WFC_TERM_LEN)
                                                                      /**< 最大読み文字列長バッファサイズ     */
#define WFC_MAX_RESULT_BUFFER_SIZE      ((WFC_MAX_RESULT_LEN * 6) + WFC_TERM_LEN)
                                                                      /**< 最大出力文字列長バッファサイズ     */
#define WFC_MAX_ADDITIONAL_BUFFER_SIZE  ((WFC_MAX_ADDITIONAL_LEN * 6) + WFC_TERM_LEN)
                                                                      /**< 最大付加情報文字列長バッファサイズ */
/**
 * あいまい文字最大登録数
 *
 * - 最大値：10000
 * - 最小値：255
 * - 初期値：255
 */
#ifndef WFC_MAX_CHARSET
#define WFC_MAX_CHARSET                  255
#endif /* WFC_MAX_CHARSET */

/** 文字タイプ定義 */
#define WFC_CHAR_TYPE_UTF16LE              0    /**< UTF-16LE */
#define WFC_CHAR_TYPE_UTF16BE              1    /**< UTF-16BE */
#define WFC_CHAR_TYPE_UTF8                 2    /**< UTF-8    */

/** 状況設定定義 */
#define WFC_MAX_STATE                     64    /**< iWnn利用状況設定数                                   */
#define WFC_MAX_EXT_STATE                  2    /**< NJ_STATE: アプリケーション利用拡張状況設定数         */
#define WFC_CAT_FIELD_PERSON               0    /**< WFC_STATE::system 入力フィールド：人名               */
#define WFC_CAT_FIELD_NOUN                 1    /**< WFC_STATE::system 入力フィールド：名詞連続           */
#define WFC_CAT_FIELD_HEAD                 2    /**< WFC_STATE::system 入力フィールド：文頭               */
#define WFC_CAT_EXPRESSION_COLLOQUIAL      3    /**< WFC_STATE::system 表現の種類：柔らかい表現(話し言葉) */
#define WFC_CAT_EXPRESSION_WRITTEN         4    /**< WFC_STATE::system 表現の種類：固い表現(書き言葉)     */
#define WFC_CAT_TIME_MORNING               5    /**< WFC_STATE::system 時間表現：朝                       */
#define WFC_CAT_TIME_NOON                  6    /**< WFC_STATE::system 時間表現：昼                       */
#define WFC_CAT_TIME_NIGHT                 7    /**< WFC_STATE::system 時間表現：晩                       */
#define WFC_CAT_TIME_PAST                  8    /**< WFC_STATE::system 時間表現：過去                     */
#define WFC_CAT_TIME_FUTURE                9    /**< WFC_STATE::system 時間表現：未来                     */
#define WFC_CAT_FEEL_PLUS                 10    /**< WFC_STATE::system 感情表現：プラスイメージ           */
#define WFC_CAT_FEEL_MINUS                11    /**< WFC_STATE::system 感情表現：マイナスイメージ         */
#define WFC_CAT_MONTH_JAN                 12    /**< WFC_STATE::system 月表現：１月                       */
#define WFC_CAT_MONTH_FEB                 13    /**< WFC_STATE::system 月表現：２月                       */
#define WFC_CAT_MONTH_MAR                 14    /**< WFC_STATE::system 月表現：３月                       */
#define WFC_CAT_MONTH_APR                 15    /**< WFC_STATE::system 月表現：４月                       */
#define WFC_CAT_MONTH_MAY                 16    /**< WFC_STATE::system 月表現：５月                       */
#define WFC_CAT_MONTH_JUN                 17    /**< WFC_STATE::system 月表現：６月                       */
#define WFC_CAT_MONTH_JUL                 18    /**< WFC_STATE::system 月表現：７月                       */
#define WFC_CAT_MONTH_AUG                 19    /**< WFC_STATE::system 月表現：８月                       */
#define WFC_CAT_MONTH_SEP                 20    /**< WFC_STATE::system 月表現：９月                       */
#define WFC_CAT_MONTH_OCT                 21    /**< WFC_STATE::system 月表現：１０月                     */
#define WFC_CAT_MONTH_NOV                 22    /**< WFC_STATE::system 月表現：１１月                     */
#define WFC_CAT_MONTH_DEC                 23    /**< WFC_STATE::system 月表現：１２月                     */
#define WFC_CAT_TMPKIND1                  24    /**< WFC_STATE::system 予備フィールド１                   */
#define WFC_CAT_TMPKIND2                  25    /**< WFC_STATE::system 予備フィールド２                   */
#define WFC_CAT_TMPKIND3                  26    /**< WFC_STATE::system 予備フィールド３                   */
#define WFC_CAT_TMPKIND4                  27    /**< WFC_STATE::system 予備フィールド４                   */
#define WFC_CAT_TMPKIND5                  28    /**< WFC_STATE::system 予備フィールド５                   */
#define WFC_CAT_TMPKIND6                  29    /**< WFC_STATE::system 予備フィールド６                   */
#define WFC_CAT_TMPKIND7                  30    /**< WFC_STATE::system 予備フィールド７                   */
#define WFC_CAT_TMPKIND8                  31    /**< WFC_STATE::system 予備フィールド８                   */
#define WFC_CAT_FIELD_ADDRESS             32    /**< WFC_STATE::system 入力フィールド：地名               */
#define WFC_CAT_FIELD_EMAIL               33    /**< WFC_STATE::system 入力フィールド：メールアドレス     */
#define WFC_CAT_EMOJI                     34    /**< WFC_STATE::system 単語情報：絵文字                   */
#define WFC_CAT_KAOMOJI                   35    /**< WFC_STATE::system 単語情報：顔文字                   */

/** 予測候補最適化 強制有効入力文字列長 */
#ifndef WFC_FORCED_OPTIMIZE_INPUT_LEN
#define WFC_FORCED_OPTIMIZE_INPUT_LEN      1
#endif /* WFC_FORCED_OPTIMIZE_INPUT_LEN */

/** 辞書セットタイプ定義 */
#define WFC_DIC_SET_TYPE_NONE            255    /**< なし */

/**
 * 最大同時使用辞書セット数
 *
 * - 最大値：255
 * - 最小値：1
 * - 初期値：3
 */
#ifndef WFC_DIC_SET_USE_MAX
#define WFC_DIC_SET_USE_MAX                3
#endif /* WFC_DIC_SET_USE_MAX */

/** 辞書タイプ定義 */
#define WFC_DIC_TYPE_NORMAL                 0    /**< 通常辞書                                    */
#define WFC_DIC_TYPE_USER                   1    /**< ユーザ辞書                                  */
#define WFC_DIC_TYPE_LEARN                  2    /**< 学習辞書                                    */
#define WFC_DIC_TYPE_MORPHO                 2    /**< 形態素解析学習辞書                          */
#define WFC_DIC_TYPE_TANKAN                 3    /**< 単漢字辞書                                  */
#define WFC_DIC_TYPE_STORAGE                4    /**< ストレージ辞書                              */
#define WFC_DIC_TYPE_LEARN_ADD              5    /**< 学習辞書:付加情報                           */
#define WFC_DIC_TYPE_USER_ADD               6    /**< ユーザ辞書:付加情報                         */
#define WFC_DIC_TYPE_LEARN_UNIQ             7    /**< 学習辞書(uniq)                              */
#define WFC_DIC_TYPE_LEARN_UNIQ_ADD         8    /**< 学習辞書(uniq):付加情報                     */
#define WFC_DIC_TYPE_RULE_H                21    /**< ルール辞書(変換用)                          */
#define WFC_DIC_TYPE_RULE_Y                22    /**< ルール辞書(予測用)                          */
#define WFC_DIC_TYPE_RULE_M                23    /**< ルール辞書(形態素用)                        */
#define WFC_DIC_TYPE_EXGIJI                31    /**< 標準擬似候補辞書                            */
#define WFC_DIC_TYPE_EXPREDG               32    /**< 絞込予測擬似辞書                            */
#define WFC_DIC_TYPE_EXNMC                 33    /**< 数字交じり変換擬似辞書                      */
#define WFC_DIC_TYPE_EXNMF                 34    /**< 数字繋がり予測擬似辞書                      */
#define WFC_DIC_TYPE_EXNMSC                35    /**< 数詞付き数字変換擬似辞書                    */
#define WFC_DIC_TYPE_EXHRL                 36    /**< 品詞繋がり学習擬似辞書                      */
#define WFC_DIC_TYPE_EXGIJI_QWERTY         37    /**< qwerty擬似辞書                              */
#define WFC_DIC_TYPE_AI_GIJI               38    /**< AI予測用擬似辞書                            */
#define WFC_DIC_TYPE_CMPDG_GIJI            39    /**< 複合語予測用擬似辞書                        */
#define WFC_DIC_TYPE_ADDITIONAL            40    /**< 追加辞書                                    */
#define WFC_DIC_TYPE_AUTOLEARN             41    /**< 自動返信学習辞書                            */
#define WFC_DIC_TYPE_RMN_GIJI              44    /**< 残文字予測用擬似辞書                        */
#define WFC_DIC_TYPE_EXNMSC_ZH_CN_PINYIN   45    /**< 数詞付き数字変換擬似辞書(簡体字-PinYin用)   */
#define WFC_DIC_TYPE_EXNMSC_ZH_TW_PINYIN   46    /**< 数詞付き数字変換擬似辞書(繁体字-PinYin用)   */
#define WFC_DIC_TYPE_EXNMSC_ZH_TW_BOPOMOFO 47    /**< 数詞付き数字変換擬似辞書(繁体字-Bopomofo用) */
#define WFC_DIC_TYPE_EXFZK                 48    /**< 助詞始まり用付属語擬似辞書                  */
#define WFC_DIC_TYPE_EXPCP                 49    /**< 助詞補完予測擬似辞書                        */
#define WFC_DIC_TYPE_EXSMP                 50    /**< 記号交じり予測擬似辞書                      */
#define WFC_DIC_TYPE_CTRLCONV              51    /**< 不自然な変換抑制擬似辞書                    */
#define WFC_DIC_TYPE_EXFEP                 52    /**< 定型表現予測擬似辞書                        */
#define WFC_DIC_TYPE_PARSE                101    /**< 分割辞書                                    */
#define WFC_DIC_TYPE_PAIR_LIST            102    /**< 組み合わせリスト辞書                        */
#define WFC_DIC_TYPE_CONNECTION           103    /**< 文字繋がり頻度辞書                          */
#define WFC_DIC_TYPE_ALPHABET             104    /**< PinYin用英字辞書                            */
#define WFC_DIC_TYPE_CATEGORY_RULE        105    /**< カテゴリルール辞書                          */

/** クリア辞書タイプ定義 */
#define WFC_CLEAR_DIC_USER                 0    /**< ユーザ辞書         */
#define WFC_CLEAR_DIC_LEARN                1    /**< 学習辞書           */
#define WFC_CLEAR_DIC_MORPHO               2    /**< 形態素解析学習辞書 */

/** 動作モード定義 */
#define WFC_MODE_PREDICTION                0    /**< 予測変換モード                  */
#define WFC_MODE_CONVERSION                1    /**< 連文節変換モード                */
#define WFC_MODE_EISUKANA                  2    /**< 英数カナ変換モード              */
#define WFC_MODE_MIX_PREDICTION            3    /**< 予測変換モード<交ぜ書きモード>  */
#define WFC_MODE_EXT_CONVERSION            4    /**< 連文節変換拡張モード            */
#define WFC_MODE_MORPHO                   20    /**< 形態素解析モード                */
#define WFC_MODE_SEARCH                   40    /**< 単語検索モード                  */
#define WFC_MODE_INIT                    255    /**< 初期化モード                    */

/** 品詞タイプ定義 */
#define WFC_HINSI_MEISI                    0    /**< 名詞(スル活用あり) */
#define WFC_HINSI_JINMEI                   1    /**< 人名               */
#define WFC_HINSI_MEISI_NO_CONJ            2    /**< 名詞(スル活用なし) */
#define WFC_HINSI_CHIMEI                   2    /**< 地名/駅名          */
#define WFC_HINSI_KIGOU                    3    /**< 記号               */
#define WFC_HINSI_DETAIL                 255    /**< 詳細取得           */

/** 登録先辞書種別定義 */
#define WFC_WORD_ADD_USER                  0    /**< ユーザ辞書 */
#define WFC_WORD_ADD_LEARN                 1    /**< 学習辞書   */
#define WFC_WORD_ADD_GIJI                  2    /**< 擬似辞書   */

/** 検索方法定義 */
#define WFC_CUR_OP_COMP                    0    /**< 正引き完全一致検索 */
#define WFC_CUR_OP_FORE                    1    /**< 正引き前方一致検索 */
#define WFC_CUR_OP_CONNECT                 2    /**< 繋がり検索         */
#define WFC_CUR_OP_COMP_REV                3    /**< 逆引き完全一致検索 */
#define WFC_CUR_OP_FORE_REV                4    /**< 逆引き前方一致検索 */

/** 検索候補順序定義 */
#define WFC_CUR_MODE_FREQ                  0    /**< 頻度順 */
#define WFC_CUR_MODE_YOMI                  1    /**< 読み順 */
#define WFC_CUR_MODE_ADD                   2    /**< 登録順 */

/** 検索対象辞書 */
#define WFC_CUR_DIC_TYPE_USER              0    /**< ユーザー辞書 */
#define WFC_CUR_DIC_TYPE_LEARN             1    /**< 学習辞書     */
#define WFC_CUR_DIC_TYPE_ALL               2    /**< 全ての辞書   */

/** 読み/候補/付加情報種別定義 */
#define WFC_WORD_STROKE                    0    /**< 読み文字列 */
#define WFC_WORD_CANDIDATE                 1    /**< 候補文字列 */
#define WFC_WORD_ADDITIONAL_INFO           2    /**< 付加情報文字列 */

/** 設定情報タイプ定義 */
#define WFC_CONF_TYPE_FILE                 0    /**< ファイル */
#define WFC_CONF_TYPE_MEMORY               1    /**< メモリ   */

/** 追加辞書設定タイプ */
#define WFC_ADD_DIC_SET_UBASE              0    /**< 統合辞書 */
#define WFC_ADD_DIC_SET_CUSTOM             1    /**< カスタマイズ辞書 */
#define WFC_ADD_DIC_SET_EXGIJI             2    /**< 擬似辞書 */

/** 形態素解析 文字長さ定義 */
#define WFC_TERM_LEN                       1    /**< NUL文字サイズ */
#define WFC_MAX_MORPHO_BUF     (WFC_MAX_MORPHO_LEN + WFC_TERM_LEN)    /**< 形態素解析最大バッファサイズ */

/** 活用形変形タイプ定義 */
#define WFC_CONJ_TYPE_BASIC                1    /**< 活用タイプ : 基本形 */
#define WFC_CONJ_TYPE_END                  2    /**< 活用タイプ : 終止形 */
#define WFC_CONJ_TYPE_PAST                 3    /**< 活用タイプ : 過去形 */
#define WFC_CONJ_TYPE_CONT_TE              4    /**< 活用タイプ : テ形   */

/** WFC取得情報モード オプション定義 */
#define WFC_INFO_OP_NORMAL      (WFC_UINT32)0x00000000     /**< 標準         */
#define WFC_INFO_OP_MIX         (WFC_UINT32)0x00000001     /**< 交ぜ書き対応 */
#define WFC_INFO_OP_PARSE       (WFC_UINT32)0x00000002     /**< 入力分割対応 */

/** 関係学習フラグ定義 */
#define WFC_CONNECT_OFF                    0    /**< 関係学習無効 */
#define WFC_CONNECT_ON                     1    /**< 関係学習有効 */

/** 曖昧検索文字設定 */
#define WFC_CHARSET_FROM_SIZE              6    /**< 曖昧検索置き換え前文字サイズ定義 */
#define WFC_CHARSET_TO_SIZE               14    /**< 曖昧検索置き換え後文字サイズ定義 */

/** キャピタライズ制御フラグ定義 */
#define WFC_CAPITALIZE_OFF                 0    /**< キャピタライズ制御無効 */
#define WFC_CAPITALIZE_ON                  1    /**< キャピタライズ制御有効 */

/** キャピタライズ制御 */
#define WFC_STRING_UPPER_NONE           0x00    /**< 小文字         */
#define WFC_STRING_UPPER_TOP            0x01    /**< 先頭のみ大文字 */
#define WFC_STRING_UPPER_ALL            0x02    /**< 全体大文字     */
#define WFC_STRING_UPPER_MASK           0x0F    /**< マスク値       */

/** イニシャル入力フラグ定義 */
#define WFC_INITIAL_OFF                    0    /**< イニシャル入力無効 */
#define WFC_INITIAL_ON                     1    /**< イニシャル入力有効 */

/** 予測候補表示順変更フラグ定義 */
#define WFC_PRED_CAND_ORDER_OFF            0    /**< 予測候補順変更無効 */
#define WFC_PRED_CAND_ORDER_ON             1    /**< 予測候補順変更有効 */

/** ファジーセット最大数定義 */
#define WFC_MAX_FUZZYSET                  10    /**< ファジーセット最大数 */
/** ファジーセット文字列設定定義 */
#define WFC_MAX_FUZZY_LEN    ((5 + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)    /**< 最大5文字 + NUL文字 (UTF16BE) */

/** 分割モード定義 */
#define WFC_PARSE_MODE_FULL                0    /**< 全分割パターン解析 */
#define WFC_PARSE_MODE_ONLY_OPTIMUM        1    /**< 最適分割パターンのみ解析 */

/** イニシャル指定文字列設定定義 */
#define WFC_MAX_INITIAL_STR_CNT            3    /**< 最大3種類 */
#define WFC_MAX_INITIAL_STR_LEN    ((2 + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)    /**< 最大2文字 + NUL文字 (UTF16BE) */

/** 声調文字設定定義 */
#define WFC_TONE_CHAR_LIST_SIZE            7    /**< 声調 */

/** 単語登録モード定義 */
#define WFC_ADD_WORD_DEFAULT               0    /**< 通常モード */
#define WFC_ADD_WORD_PARSE                 1    /**< 分割辞書使用モード */
#define WFC_ADD_WORD_SEPARATE              2    /**< 区切り指定モード */
#define WFC_ADD_WORD_COMPLETE_PRIORITY     3    /**< 完全一致優先モード */
#define WFC_ADD_WORD_QUICK                 4    /**< クイックモード */

/** 入力タイプ定義 */
#define WFC_INPUT_TYPE_NORMAL              0    /**< 標準入力 */
#define WFC_INPUT_TYPE_SEPARATE            1    /**< 区切り分割入力 */
#define WFC_INPUT_TYPE_COMPLETE_PRIORITY   2    /**< 完全一致優先入力 */
#define WFC_INPUT_TYPE_QUICK               3    /**< クイック入力 */
#define WFC_INPUT_TYPE_WUBI                4    /**< 五筆字型入力 */
#define WFC_INPUT_TYPE_HANGUL_JAMO         5    /**< ハングル字母入力 */
#define WFC_INPUT_TYPE_SWIPE               6    /**< スワイプ入力 */

/** 解析制限定義 */
#define WFC_DEFAULT_MODE          (WFC_UINT16)0x0702    /**< デフォルト             (NJ_DEFAULT_MODE) */
#define WFC_NO_RENBUN             (WFC_UINT16)0x0001    /**< 連文節変換候補取得なし (NJ_NO_RENBUN) */
#define WFC_HEAD_CONV_ON          (WFC_UINT16)0x0400    /**< 縮小候補取得           (NJ_HEAD_CONV_ON) */
#define WFC_HEAD_CONV_LIMIT_ON    (WFC_UINT16)0x0800    /**< 縮小候補取得(制限あり) (NJ_HEAD_CONV2_ON) */

/** 辞書セット保存フラグ定義 */
#define WFC_SAVE_MKDIR_OFF                 0    /**< 辞書セット保存 フォルダ作成無効 */
#define WFC_SAVE_MKDIR_ON                  1    /**< 辞書セット保存 フォルダ作成有効 */

/** 学習モード定義 */
#define WFC_SELECT_LEARN_AUTO              0    /**< 学習辞書登録自動 */
#define WFC_SELECT_LEARN_ON                1    /**< 学習辞書登録あり */
#define WFC_SELECT_LEARN_OFF               2    /**< 学習辞書登録なし */

/** 自動繋がり予測検索フラグ定義 */
#define WFC_AUTO_NEXT_PREDICT_OFF          0    /**< 自動繋がり予測検索無効 */
#define WFC_AUTO_NEXT_PREDICT_ON           1    /**< 自動繋がり予測検索有効 */

/** 連文節変換候補複数取得制限フラグ定義 */
#define WFC_LIMIT_RENBUN_CANDIDATE_OFF     0    /**< 連文節変換候補複数取得制限OFF */
#define WFC_LIMIT_RENBUN_CANDIDATE_ON      1    /**< 連文節変換候補複数取得制限ON  */

/** 連文節変換候補複数取得制限定義 */
#define WFC_LIMIT_RENBUN_CAND_SET_NUM      3    /**< 連文節変換候補複数取得制限の最大設定数 */

/** 学習辞書操作モード定義 */
#define WFC_MLD_UPDATE_ATTRIBUTE           0    /**< 属性情報更新 */

/** スワイプ入力定義関連 */
#define WFC_UTF16_SURROGATE_CHAR_SIZE           4       /**< サロゲートペアサイズ */

#define WFC_SWIPE_MAX_WORD_LENGTH               48      /**< スワイプライブラリの最大認識文字列長 */
#define WFC_SWIPE_MAX_RECOGNIZED_STRING_SIZE    ((WFC_SWIPE_MAX_WORD_LENGTH + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)
                                                        /**< 認識結果文字列の最大文字列サイズ */

#define WFC_SWIPE_MAX_REGEX_PATTERN_LEN         512     /**< 正規表現パターンの最大文字列長 */
#define WFC_SWIPE_MAX_REGEX_STRING_SIZE         ((WFC_SWIPE_MAX_REGEX_PATTERN_LEN + WFC_TERM_LEN) * WFC_UTF16_CHAR_SIZE)
                                                        /**< 正規表現パターンの最大文字列サイズ */

#define WFC_SWIPE_MAX_SEARCH_CHARS_LEN          2       /**< 検索キーの(最大)文字数 */
#define WFC_SWIPE_MAX_SEARCH_CHARS_SIZE         ((WFC_SWIPE_MAX_SEARCH_CHARS_LEN * WFC_UTF16_SURROGATE_CHAR_SIZE) \
                                                  + (WFC_TERM_LEN * WFC_UTF16_CHAR_SIZE))
                                                        /**< 検索キーの最大文字列サイズ */

#define WFC_SWIPE_MAX_SEARCH_KEY_SET            30      /**< 検索キーの最大セット数 */

/** 仮確定候補状態設定 */
#define WFC_SELECT_STATUS_PREFIX_NORMAL         1       /**< 通常候補仮確定(NJ_SELECT_STATUS_PREFIX_NORMAL) */
#define WFC_SELECT_STATUS_PREFIX_ORIGINAL       2       /**< 独自候補仮確定(NJ_SELECT_STATUS_PREFIX_ORIGINAL) */

/****************************************************************************/
/*                           構造体定義                                     */
/****************************************************************************/
/**
 * 状況計算パラメータ設定構造体
 */
typedef struct {
    WFC_INT16 system_max_bias[WFC_MAX_STATE];                      /**< WFC_STATE_CALC_PARAMETER: 状況設定最大バイアス値設定   */
    WFC_INT16 system_min_bias[WFC_MAX_STATE];                      /**< WFC_STATE_CALC_PARAMETER: 状況設定最小バイアス値設定   */
    WFC_INT16 system_add_bias[WFC_MAX_STATE];                      /**< WFC_STATE_CALC_PARAMETER: 状況設定バイアス値常時加算値 */
    WFC_INT16 system_subtract_bias[WFC_MAX_STATE];                 /**< WFC_STATE_CALC_PARAMETER: 状況設定バイアス値常時減算値 */
    WFC_INT16 system_base_bias[WFC_MAX_STATE];                     /**< WFC_STATE_CALC_PARAMETER: 状況設定バイアス値回復値     */
    WFC_INT16 system_change_bias[WFC_MAX_STATE][WFC_MAX_STATE];    /**< WFC_STATE_CALC_PARAMETER: 状況設定学習時バイアス加算値 */
    WFC_INT16 dicinfo_max[WFC_MAX_DIC + 1];                        /**< WFC_STATE_CALC_PARAMETER: 状況設定辞書頻度最大値       */
    WFC_INT16 dicinfo_min[WFC_MAX_DIC + 1];                        /**< WFC_STATE_CALC_PARAMETER: 状況設定辞書頻度最小値       */
} WFC_STATE_CALC_PARAMETER;

/**
 * 状況設定構造体
 */
typedef struct {
    WFC_STATE_CALC_PARAMETER *calc_parameter;                 /**< 状況計算パラメータ設定構造体           */
    WFC_INT16                system[WFC_MAX_STATE];           /**< アプリケーション＆エンジン利用状況設定 */
    WFC_INT16                extension[WFC_MAX_EXT_STATE];    /**< アプリケーション利用拡張状況設定       */
} WFC_STATE;

/**
 * WFC単語登録情報構造体
 */
typedef struct {
    struct {    /**< 自立語情報 */
        WFC_UINT32 hinsi;        /**< 品詞         */
        WFC_UINT32 attr[NJ_MAX_ATTR_SIZE];    /**< 属性データ   */
        WFC_UINT16 yomi_len;     /**< 読み文字列長 */
        WFC_UINT16 kouho_len;    /**< 候補文字列長 */
        WFC_UINT16 freq;         /**< 頻度         */
    } stem;
    struct {    /**< 付属語情報 */
        WFC_UINT32 hinsi;        /**< 品詞         */
        WFC_UINT16 yomi_len;     /**< 読み文字列長 */
        WFC_UINT16 kouho_len;    /**< 候補文字列長 */
        WFC_UINT16 freq;         /**< 頻度         */
    } fzk;
    WFC_INT16 connect;                                       /**< 接続フラグ   */
    WFC_UINT8 hinsi_group;                                   /**< 品詞グループ */
    WFC_UINT8 yomi[WFC_MAX_BUFFER_SIZE];                     /**< 読み         */
    WFC_UINT8 kouho[WFC_MAX_RESULT_BUFFER_SIZE];             /**< 候補         */
    WFC_UINT8 additional[WFC_MAX_ADDITIONAL_BUFFER_SIZE];    /**< 付加情報     */
} WFC_WORD_INFO;

/**
 * 曖昧検索文字セット定義構造体
 */
typedef struct {
    WFC_UINT8 from[WFC_CHARSET_FROM_SIZE];    /**< 置換前文字 (UTF16BE) */
    WFC_UINT8 to[WFC_CHARSET_TO_SIZE];        /**< 置換後文字 (UTF16BE) */
} WFC_CHARSET;

/**
 * ファジー入力文字セット構造体
 */
typedef struct {
    WFC_UINT8 first[WFC_MAX_FUZZY_LEN];     /**< ファジー文字列1 (UTF16BE) */
    WFC_UINT8 second[WFC_MAX_FUZZY_LEN];    /**< ファジー文字列2 (UTF16BE) */
    WFC_UINT8 use_flg;                      /**< 使用フラグ                */
} WFC_FUZZYSET;

/**
 * イニシャル指定文字列構造体
 */
typedef struct {
    WFC_UINT16 initial_string_count;                                                /**< イニシャル指定文字列数 */
    WFC_UINT8  initial_string[WFC_MAX_INITIAL_STR_CNT][WFC_MAX_INITIAL_STR_LEN];    /**< イニシャル指定文字列 (UTF16BE) */
} WFC_INITIAL_STRING;

/**
 * 複数連文節変換取得制限情報構造体
 */
typedef struct {
    WFC_UINT16 limit_input_stroke_len;    /**< 連文節変換候補複数取得制限基準値 */
    WFC_UINT16 limit_max_renbun_cand;     /**< 連文節変換候補複数取得候補数     */
    WFC_UINT16 limit_max_work_phrase;     /**< 作業用最大変換文節数             */
} WFC_LIMIT_RENBUN_CAND_SET;

/**
 * 辞書セットオプション情報構造体
 */
typedef struct {
    WFC_INITIAL_STRING initial_strings;    /**< イニシャル指定文字列     */
    WFC_LIMIT_RENBUN_CAND_SET limit_renbun_cand_set[WFC_LIMIT_RENBUN_CAND_SET_NUM];    /**< 連文節変換候補複数取得制限情報 */
    WFC_UINT16 autoconv_cnt;               /**< 連文節変換自動開始候補数 */
    WFC_UINT16 max_renbun_cand;            /**< 連文節変換候補最大取得数 */
    WFC_UINT16 max_work_phrase;            /**< 作業用最大変換文節数     */
    WFC_UINT16 ext_mode;                   /**< API拡張動作モード        */
    WFC_UINT8 tone_char[WFC_TONE_CHAR_LIST_SIZE][WFC_UTF16_CHAR_SIZE];    /**< 声調文字 (UTF16BE) */
    WFC_UINT8 capitalize_flg;              /**< キャピタライズ制御有無   */
    WFC_UINT8 initial_flg;                 /**< イニシャル有無           */
    WFC_UINT8 limit_renbun_cand_flg;       /**< 連文節変換候補複数取得制限有無 */
    WFC_UINT8 input_type;                  /**< 入力タイプ               */
} WFC_DIC_SET_OPTION;

/**
 * 追加辞書設定情報構造体
 */
typedef struct {
    WFC_VOID *dic_handle;                              /**< 辞書ハンドル & 擬似辞書関数ポインタ */
    WFC_VOID *dic_ext_area[NJ_MAX_EXT_AREA];           /**< 拡張データ */
    WFC_VOID *dic_add_info[NJ_MAX_ADDITIONAL_INFO];    /**< 付加情報データ */
    WFC_UINT32 dic_size;                               /**< 辞書データサイズ */
    WFC_UINT32 ext_area_size[NJ_MAX_EXT_AREA];         /**< 拡張データサイズ */
    WFC_UINT32 add_info_size[NJ_MAX_ADDITIONAL_INFO];  /**< 付加情報データサイズ */
    WFC_UINT16 h_freq_high;    /**< 辞書頻度[変換・辞書引き]-最高頻度 */
    WFC_UINT16 h_freq_base;    /**< 辞書頻度[変換・辞書引き]-底上げ頻度 */
    WFC_UINT16 y_freq_high;    /**< 辞書頻度[予測]-最高頻度 */
    WFC_UINT16 y_freq_base;    /**< 辞書頻度[予測]-底上げ頻度 */
    WFC_UINT16 m_freq_high;    /**< 辞書頻度[形態素]-最高頻度 */
    WFC_UINT16 m_freq_base;    /**< 辞書頻度[形態素]-底上げ頻度 */
    WFC_UINT8 cache_flg;       /**< キャッシュの有無 */
    WFC_UINT8 startlen;        /**< 検索開始文字列長(検索制限) */
    WFC_UINT8 type;            /**< 追加辞書設定タイプ */
} WFC_ADDITIONAL_DIC_INFO;

/**
 * 大文字小文字セット定義構造体
 */
typedef struct {
    WFC_UINT8 lower[WFC_UTF16_CHAR_SIZE];    /**< 小文字 (UTF16BE) */
    WFC_UINT8 upper[WFC_UTF16_CHAR_SIZE];    /**< 大文字 (UTF16BE) */
} WFC_LETTERSET;

/**
 * 予測変換オプション構造体
 */
typedef struct {
    WFC_UINT16 forecast_limit;      /**< 最大予測候補取得数                 */
    WFC_UINT16 forecast_learn_limit;    /**< 学習辞書内最大予測候補取得数   */
    WFC_UINT16 forecast_compound_limit; /**< 複合語予測学習最大候補取得数   */
    WFC_UINT16 option_mode;         /**< 解析制限                           */
    WFC_UINT8  focus_seg_pos;       /**< 注目文節位置(0-origin)             */
    WFC_UINT8  divide_pos;          /**< 文節区切位置                       */
    WFC_UINT8  stroke_len_limit;    /**< 読み文字列長制限値                 */
    WFC_UINT8  stroke_max;          /**< 取得候補最大読み文字列長           */
    WFC_UINT8  stroke_min;          /**< 取得候補最小読み文字列長           */
    WFC_UINT8  input_len_limit;     /**< 予測候補最適化有効最大入力文字列長 */
    WFC_UINT8  katakana_order_pos;  /**< カタカナ候補表示指定位置           */
    WFC_UINT8  prediction_cand_order_flg;   /**< 予測候補表示順変更有無     */
} WFC_CONVERSION_OPTION;

/**
 * スワイプ入力情報：検索キーセット構造体
 */
typedef struct {
    WFC_UINT8   key_string[WFC_SWIPE_MAX_SEARCH_CHARS_SIZE];    /**< 検索キー文字列 (UTF16BE) */
    WFC_UINT32  key_score;                                      /**< 検索キーのスコア         */
} WFC_SWIPE_SEARCH_KEY_SET;

/**
 * スワイプ入力情報構造体
 */
typedef struct {
    WFC_UINT8                regex_string[WFC_SWIPE_MAX_REGEX_STRING_SIZE];           /**< 正規表現パターン (UTF16BE)               */
    WFC_UINT8                recognized_string[WFC_SWIPE_MAX_RECOGNIZED_STRING_SIZE]; /**< 認識文字列 (UTF16BE)                     */
    WFC_SWIPE_SEARCH_KEY_SET search_key_set[WFC_SWIPE_MAX_SEARCH_KEY_SET];            /**< 検索キーセット                           */
    WFC_UINT32               recognized_score;                                        /**< 認識文字列のスコア                       */
    WFC_UINT8                search_key_set_size;                                     /**< 格納されている検索キーセットの数(ペア数) */
} WFC_SWIPE_INPUT_INFO;

/**
 * メモリアロケータ関数設定用構造体
 */
typedef struct {
    WFC_VOID *func_malloc;    /**< メモリ確保関数 */
    WFC_VOID *func_free;      /**< メモリ解放関数 */
    WFC_VOID *alloc_info;     /**< メモリ管理情報 */
} WFC_FUNC_ALLOCATOR;

/************************************************/
/*                 テーブル定義                 */
/************************************************/
/*************************************************
 * 複数連文節変換取得制限情報推奨設定テーブル
 *
 *  【推奨設定】
 *  入力文字1～6文字の時に連文節変換候補を最大3個(デフォルトの連文節変換候補最大取得数)
 *  入力文字7～12文字の時に連文節変換候補を最大2個
 *  入力文字13文字以上の時に連文節変換候補を最大1個取得
 *
 */
 /**
  *  複数連文節変換取得制限情報推奨設定
  */
static const WFC_LIMIT_RENBUN_CAND_SET wfc_limit_renbun_cand_set_tbl[WFC_LIMIT_RENBUN_CAND_SET_NUM] = {
    { 7, 2, 3},    /* 制限基準値  7 , 連文節変換候補取得候補数 2, 作業用最大変換文節数 3 */
    {13, 1, 2},    /* 制限基準値 13 , 連文節変換候補取得候補数 1, 作業用最大変換文節数 2 */
    { 0, 0, 0}     /* 設定なし */
};

/************************************************/
/*   メモリアロケータ関数インタフェース定義     */
/************************************************/
/**
 * メモリ領域確保インタフェース定義
 *
 * @param[in]        size          領域のバイト数
 * @param[in,out]    alloc_info    メモリ管理情報
 *
 * @retval    !=NULL    確保した領域の先頭ポインタ
 * @retval    NULL      確保失敗
 */
typedef WFC_VOID*(*WFC_ALLOCATOR_MALLOC_IF)(WFC_UINT32 size, WFC_VOID *alloc_info);

/**
 * メモリ領域解放インタフェース定義
 *
 * @param[in]        ptr           解放する領域
 * @param[in,out]    alloc_info    メモリ管理情報
 *
 * @retval  戻り値無し
 */
typedef WFC_VOID(*WFC_ALLOCATOR_FREE_IF)(WFC_VOID *ptr, WFC_VOID *alloc_info);

/****************************************************************************/
/*                            extern宣言                                    */
/****************************************************************************/
/**
 * extern 宣言用の定義
 */
#define WFC_EXTERN extern
/*
 * (参考) Windows DLL を作成する場合は以下の宣言
 * に変更する
 * #define WFC_EXTERN extern __declspec(dllexport)
 */


/***********************************************************/
/*                     共通関連API                         */
/***********************************************************/
WFC_EXTERN WFC_UINT8* wfc_get_info(WFC_UINT8 endian, WFC_UINT32 mode, WFC_FUNC_ALLOCATOR *func_allocator);
WFC_EXTERN WFC_INT16 wfc_init(WFC_UINT8 *wfc_class);
WFC_EXTERN WFC_VOID wfc_destroy(WFC_UINT8 *wfc_class);
WFC_EXTERN WFC_INT16 wfc_set_input(WFC_UINT8 *wfc_class, WFC_UINT8 *string);
WFC_EXTERN WFC_INT16 wfc_get_input(WFC_UINT8 *wfc_class, WFC_UINT8 *string, WFC_UINT16 size);
WFC_EXTERN WFC_INT16 wfc_set_state(WFC_UINT8 *wfc_class, WFC_STATE *state);
WFC_EXTERN WFC_INT16 wfc_get_state(WFC_UINT8 *wfc_class, WFC_STATE *state);
WFC_EXTERN WFC_INT16 wfc_clear_dictionary(WFC_UINT8 *wfc_class, WFC_UINT16 type);
WFC_EXTERN WFC_INT16 wfc_select(WFC_UINT8 *wfc_class, WFC_UINT16 seg_pos, WFC_UINT16 index, WFC_UINT8 learn_mode, WFC_UINT8 auto_next_predict);
WFC_EXTERN WFC_INT16 wfc_undo(WFC_UINT8 *wfc_class, WFC_UINT16 count);
WFC_EXTERN WFC_INT16 wfc_is_learn_word(WFC_UINT8 *wfc_class, WFC_UINT16 index);
WFC_EXTERN WFC_INT16 wfc_is_giji_word(WFC_UINT8 *wfc_class, WFC_UINT16 index);
WFC_EXTERN WFC_INT16 wfc_add_word(WFC_UINT8 *wfc_class, WFC_UINT8 *yomi, WFC_UINT8 *repr, WFC_UINT32 group, WFC_UINT8 type, WFC_UINT8 connect, WFC_UINT8 mode);
WFC_EXTERN WFC_INT16 wfc_delete_word(WFC_UINT8 *wfc_class, WFC_UINT16 index);
WFC_EXTERN WFC_INT16 wfc_delete_candidate(WFC_UINT8 *wfc_class, WFC_UINT16 index);
WFC_EXTERN WFC_INT16 wfc_add_word_info(WFC_UINT8 *wfc_class, WFC_WORD_INFO *word_info, WFC_UINT8 type, WFC_UINT8 connect);
WFC_EXTERN WFC_INT16 wfc_parse_input(WFC_UINT8 *wfc_class, WFC_UINT8 mode);
WFC_EXTERN WFC_INT16 wfc_parse_pinyin(WFC_UINT8 *wfc_class, WFC_UINT8 mode);
WFC_EXTERN WFC_INT16 wfc_parse_hangul(WFC_UINT8 *wfc_class);
WFC_EXTERN WFC_INT16 wfc_get_input_data(WFC_UINT8 *wfc_class, WFC_UINT16 seg_pos, WFC_UINT16 index, WFC_UINT8 *buf, WFC_UINT16 size);
WFC_EXTERN WFC_INT16 wfc_get_divide_list(WFC_UINT8 *wfc_class, WFC_UINT8 start_pos, WFC_UINT8 index, WFC_UINT8 *buf, WFC_UINT16 size);
WFC_EXTERN WFC_INT16 wfc_import_dictionary(WFC_UINT8 *wfc_class, WFC_UINT8 *file);
WFC_EXTERN WFC_INT16 wfc_manage_learndic(WFC_UINT8 *wfc_class, WFC_UINT8 mode);

/***********************************************************/
/*             スワイプ入力関連API                         */
/***********************************************************/
WFC_EXTERN WFC_INT16 wfc_set_swipe_input(WFC_UINT8 *wfc_class, WFC_SWIPE_INPUT_INFO *swipe_input, WFC_UINT8 caps_type);

/***********************************************************/
/*                  辞書セット設定関連API                  */
/***********************************************************/
WFC_EXTERN WFC_INT16 wfc_load_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 *conf_file, WFC_UINT8 conf_type, WFC_UINT8 dic_set_num, WFC_DIC_SET_OPTION *dic_set_option);
WFC_EXTERN WFC_INT16 wfc_add_dictionary_to_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_ADDITIONAL_DIC_INFO *additional_dic_info);
WFC_EXTERN WFC_INT16 wfc_remove_dictionary_from_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_VOID *dic_handle);
WFC_EXTERN WFC_INT16 wfc_set_dic_root_path(WFC_UINT8 *wfc_class, const WFC_UINT8 *read_only_root_path, const WFC_UINT8 *writable_root_path);
WFC_EXTERN WFC_INT16 wfc_set_active_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num);
WFC_EXTERN WFC_INT16 wfc_save_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_UINT8 mkdir);
WFC_EXTERN WFC_INT16 wfc_free_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num);
WFC_EXTERN WFC_INT16 wfc_import_user_prof(WFC_UINT8 *wfc_class, WFC_UINT8 *prof_file, WFC_UINT8 hindo);
WFC_EXTERN WFC_INT16 wfc_export_user_prof(WFC_UINT8 *wfc_class, WFC_UINT8 *prof_file, WFC_UINT8 hindo);
WFC_EXTERN WFC_INT16 wfc_set_flexible_option(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_CHARSET *pcharset, WFC_UINT16 charset_count,
                                             WFC_FUZZYSET *pinitials_set, WFC_UINT16 initials_set_count, WFC_FUZZYSET *pfinals_set, WFC_UINT16 finals_set_count);
WFC_EXTERN WFC_INT16 wfc_set_correct_option(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_UINT8 strength, WFC_UINT8 diff_limit,
                                            WFC_UINT8 insert_cost, WFC_UINT8 delete_cost, WFC_UINT8 transpose_cost, NJ_CORRECT_REPLACE_COSTSET *replace_costset);
WFC_EXTERN WFC_INT16 wfc_set_giji_table(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, NJ_GIJISET *gijiset_predict, NJ_GIJISET *gijiset_convert, NJ_GIJISET *gijiset_eisukana);
WFC_EXTERN WFC_INT16 wfc_set_use_dic(WFC_UINT8 *wfc_class, WFC_UINT8 *use_flgs, WFC_UINT8 use_flags_cnt);
WFC_EXTERN WFC_INT16 wfc_set_capitalize_option(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_LETTERSET *pletterset, WFC_UINT16 letterset_count);

/***********************************************************/
/*                     予測変換・連文節変換関連API         */
/***********************************************************/
WFC_EXTERN WFC_INT16 wfc_get_conversion_v1(WFC_UINT8 *wfc_class, WFC_UINT8 mode, WFC_UINT8 divide_pos, WFC_UINT8 stroke_min, WFC_UINT8 stroke_max, WFC_UINT16 option_mode);
WFC_EXTERN WFC_INT16 wfc_get_conversion(WFC_UINT8 *wfc_class, WFC_UINT8 mode, WFC_CONVERSION_OPTION *conv_option);
WFC_EXTERN WFC_INT16 wfc_get_conjugation(WFC_UINT8 *wfc_class, WFC_UINT8 *in_kouho_string, WFC_UINT8 *in_yomi_string, WFC_UINT8 *kouho_string, WFC_UINT16 kouho_size,
                                         WFC_UINT8 *yomi_string, WFC_UINT16 yomi_size, WFC_UINT8 *add_string, WFC_UINT16 add_size, WFC_UINT32 con_type);
WFC_EXTERN WFC_INT16 wfc_load_conjugation(WFC_UINT8 *wfc_class, WFC_UINT8 *conj_file);
WFC_EXTERN WFC_INT16 wfc_get_divide_pos(WFC_UINT8 *wfc_class);
WFC_EXTERN WFC_INT16 wfc_get_devide_pos(WFC_UINT8 *wfc_class);
WFC_EXTERN WFC_INT16 wfc_clear_relation(WFC_UINT8 *wfc_class);
WFC_EXTERN WFC_INT16 wfc_learn_noconversion(WFC_UINT8 *wfc_class, WFC_UINT8 *stroke);
WFC_EXTERN WFC_INT16 wfc_get_ext_conv_info(WFC_UINT8 *wfc_class, WFC_UINT8 *result_states, WFC_UINT8 result_states_size,
                                           WFC_UINT8 *devide_positions, WFC_UINT8 devide_positions_size);
WFC_EXTERN WFC_INT16 wfc_set_tentative_result(WFC_UINT8 *wfc_class, WFC_UINT8 target_seg_pos, WFC_UINT8 target_status, WFC_UINT8 index, WFC_UINT8 *hyouki, WFC_UINT32 group);


/***********************************************************/
/*                     文字列取得関連API                   */
/***********************************************************/
WFC_EXTERN WFC_INT16 wfc_get_string(WFC_UINT8 *wfc_class, WFC_UINT16 seg_pos, WFC_UINT16 index, WFC_UINT8 *buf, WFC_UINT16 size);
WFC_EXTERN WFC_INT16 wfc_get_stroke(WFC_UINT8 *wfc_class, WFC_UINT16 seg_pos, WFC_UINT16 index, WFC_UINT8 *buf, WFC_UINT16 size);
WFC_EXTERN WFC_INT32 wfc_get_additional_info(WFC_UINT8 *wfc_class, WFC_UINT16 addinfo_pos, WFC_UINT16 seg_pos, WFC_UINT16 index, WFC_UINT8 *buf, WFC_UINT16 size);


/***********************************************************/
/*                     単語検索関連API                     */
/***********************************************************/
WFC_EXTERN WFC_INT16 wfc_search_word(WFC_UINT8 *wfc_class, WFC_UINT8 method, WFC_UINT8 order, WFC_UINT8 dic_type);
WFC_EXTERN WFC_INT16 wfc_get_word(WFC_UINT8 *wfc_class, WFC_UINT16 index, WFC_UINT8 type, WFC_UINT8 *buf, WFC_UINT16 size);


/***********************************************************/
/*                   形態素解析関連API                     */
/***********************************************************/
WFC_EXTERN WFC_INT16 wfc_split_word(WFC_UINT8 *wfc_class, WFC_UINT8 *process_len);
WFC_EXTERN WFC_INT16 wfc_get_morpheme_info(WFC_UINT8 *wfc_class, WFC_UINT16 phrase_index, WFC_UINT8 first_cand_flg,
                                           WFC_UINT8 *candidate, WFC_UINT16 cand_size, WFC_UINT8 *stroke, WFC_UINT16 str_size,
                                           WFC_UINT8 *additional, WFC_UINT16 add_size, WFC_WORD_INFO *word_info);
WFC_EXTERN WFC_INT16 wfc_get_morpheme_hinsi(WFC_UINT8 *wfc_class, WFC_UINT16 phrase_index);

#ifdef __cplusplus
   }
#endif

#endif /* WFC_LIB_H */
