/**
 * @file IWnnLanguage.h
 */
#ifndef _IWNNLANGUAGE_H_
#define _IWNNLANGUAGE_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <afxtempl.h>

extern "C" {
//#include "nj_lib.h"
};
#include "wfc_lib.h"
#include "wfc_common.h"
//#include "wlf_filter.h"


#ifndef FONTNAMELEN
#  define	FONTNAMELEN 100
#endif

#define IWNNS_IGNORE_CHAR  '|'

#define	DEF_FONT_JP "ＭＳ ゴシック"
#define	DEF_FONT_EN "Meiryo UI"
#define	DEF_FONT_CN "Simsun (Founder Extended)"
#define	DEF_FONT_TW "MingLiU"
#define	DEF_FONT_KO "Gulim"

#define	DEF_FONT_FR "Arial"               /* フランス語                   */
#define	DEF_FONT_DE "Arial"               /* ドイツ語                     */
#define	DEF_FONT_ES "Arial"               /* スペイン語                   */
#define	DEF_FONT_PT "Arial"               /* ポルトガル語                 */
#define	DEF_FONT_IT "Arial"               /* イタリア語                   */
#define	DEF_FONT_RU "Arial"               /* ロシア語                     */
#define	DEF_FONT_NL "Arial"               /* オランダ語                   */
#define	DEF_FONT_CS "Arial"               /* チェコ語                     */
#define	DEF_FONT_PL "Arial"               /* ポーランド語                 */
#define	DEF_FONT_SV "Arial"               /* スウェーデン語               */
#define	DEF_FONT_NO "Arial"               /* ノルウェー語                 */
#define	DEF_FONT_FR_CA "Arial"            /* カナダフランス語(ケベック語) */
#define	DEF_FONT_GD "Simsun (Founder Extended)" /* 広東語(簡体字)         */
#define	DEF_FONT_HK "MingLiU"             /* 広東語(繁体字)               */
#define	DEF_FONT_DA "Arial"               /* デンマーク語                 */
#define	DEF_FONT_FI "Arial"               /* フィンランド語               */
#define	DEF_FONT_TR "Arial"               /* トルコ語                     */
#define	DEF_FONT_HU "Arial"               /* ハンガリー語                 */
#define	DEF_FONT_AR "Arial"               /* アラビア語                   */
#define	DEF_FONT_HE "Arial"               /* ヘブライ語                   */
#define	DEF_FONT_VI "Arial Unicode MS"    /* ベトナム語                   */
#define	DEF_FONT_ID "Arial"               /* インドネシア語               */
#define	DEF_FONT_TH "Arial"               /* タイ語 */
#define	DEF_FONT_ES_MX "Arial"            /* メキシコスペイン語 */
#define	DEF_FONT_UK "Arial"               /* ウクライナ語 */
#define	DEF_FONT_RO "Arial"               /* ルーマニア語 */
#define	DEF_FONT_BG "Arial"               /* ブルガリア語 */
#define	DEF_FONT_HR "Arial"               /* クロアチア語 */
#define	DEF_FONT_SK "Arial"               /* スロバキア語 */
#define	DEF_FONT_SR "Arial"               /* セルビア語 */
#define	DEF_FONT_MS "Arial"               /* マレー語 */
#define	DEF_FONT_GR "Arial"               /* ギリシャ語 */
#define	DEF_FONT_HI "Arial Unicode MS"    /* ヒンディー語 */
#define	DEF_FONT_BN "Arial Unicode MS"    /* ベンガル語 */
#define	DEF_FONT_NL_BE "Arial"            /* フラマン語 */
#define	DEF_FONT_LT "Arial"               /* リトアニア語 */
#define	DEF_FONT_LV "Arial"               /* ラトビア語 */
#define	DEF_FONT_SL "Arial"               /* スロベニア語 */
#define	DEF_FONT_EN_ME "Arial"            /* 中東英語 */
#define	DEF_FONT_EN_IN "Arial"            /* インド英語 */
#define	DEF_FONT_TA "Arial Unicode MS"    /* タミル語 */
#define	DEF_FONT_ET "Arial"               /* エストニア語 */

#define MAX_INPUT_CHAR_BYTE	80		/*最大入力未確定文字バイト数*/

#define IDX_DELKEY     29
#define IDX_ENTERKEY   49
#define IDX_SHIFTKEY   30
#define IDX_ALTKEY     40
#define IDX_7KEY        6
#define IDX_8KEY        7
#define IDX_9KEY        8
#define IDX_0KEY       10
#define IDX_ASTERKEY    9
#define IDX_NUMEROKEY  11


/* 辞書ファイル関連定義 */
#define IWNN_SAMPLE_DIC_DIR              "dic"         /* 辞書フォルダ                          */
#define IWNN_SAMPLE_LANG_DIC_JA          "JA"          /* 日本語                                */
#define IWNN_SAMPLE_LANG_DIC_EN_US       "EN_US"       /* 英語(米)                              */
#define IWNN_SAMPLE_LANG_DIC_EN_GB       "EN_GB"       /* 英語(英)                              */
#define IWNN_SAMPLE_LANG_DIC_EN_AU       "EN_AU"       /* 英語(豪)                              */
#define IWNN_SAMPLE_LANG_DIC_KO          "KO"          /* 韓国語                                */
#define IWNN_SAMPLE_LANG_DIC_KO_C        "KO_C"        /* 韓国語(Chunjiin)                      */
#define IWNN_SAMPLE_LANG_DIC_KO_INITIAL  "KO_I"        /* 韓国語<Initial>                       */
#define IWNN_SAMPLE_LANG_DIC_FR_FR       "FR_FR"       /* フランス語(仏)                        */
#define IWNN_SAMPLE_LANG_DIC_FR_CA       "FR_CA"       /* フランス語(加)                        */
#define IWNN_SAMPLE_LANG_DIC_DE          "DE"          /* ドイツ語                              */
#define IWNN_SAMPLE_LANG_DIC_ES          "ES_ES"       /* スペイン語                            */
#define IWNN_SAMPLE_LANG_DIC_PT_PT       "PT_PT"       /* ポルトガル語(葡)                      */
#define IWNN_SAMPLE_LANG_DIC_PT_BR       "PT_BR"       /* ポルトガル語(伯)                      */
#define IWNN_SAMPLE_LANG_DIC_IT          "IT"          /* イタリア語                            */
#define IWNN_SAMPLE_LANG_DIC_RU          "RU"          /* ロシア語                              */
#define IWNN_SAMPLE_LANG_DIC_NL          "NL_NL"       /* オランダ語                            */
#define IWNN_SAMPLE_LANG_DIC_CS          "CS"          /* チェコ語                              */
#define IWNN_SAMPLE_LANG_DIC_PL          "PL"          /* ポーランド語                          */
#define IWNN_SAMPLE_LANG_DIC_SV          "SV"          /* スウェーデン語                        */
#define IWNN_SAMPLE_LANG_DIC_NO          "NO"          /* ノルウェー語                          */
#define IWNN_SAMPLE_LANG_DIC_DA          "DA"          /* デンマーク語                          */
#define IWNN_SAMPLE_LANG_DIC_FI          "FI"          /* フィンランド語                        */
#define IWNN_SAMPLE_LANG_DIC_ZH_CN_P     "ZH_CN_P"     /* 中国語(簡体字)<PinYin>                */
#define IWNN_SAMPLE_LANG_DIC_ZH_CN_S     "ZH_CN_S"     /* 中国語(簡体字)<Stroke>                */
#define IWNN_SAMPLE_LANG_DIC_ZH_CN_W     "ZH_CN_W"     /* 中国語(簡体字)<Wubi>                  */
#define IWNN_SAMPLE_LANG_DIC_ZH_GD       "ZH_GD"       /* 中国語(広東語)(簡体字)<Jyutping>      */
#define IWNN_SAMPLE_LANG_DIC_ZH_GD_S     "ZH_GD_S"     /* 中国語(広東語)(簡体字)<Stroke>        */
#define IWNN_SAMPLE_LANG_DIC_ZH_HK       "ZH_HK"       /* 中国語(広東語)(繁体字)<Jyutping>      */
#define IWNN_SAMPLE_LANG_DIC_ZH_HK_CG_F  "ZH_HK_CG_F"  /* 中国語(広東語)(繁体字)<Cangjie Full>  */
#define IWNN_SAMPLE_LANG_DIC_ZH_HK_CG_Q  "ZH_HK_CG_Q"  /* 中国語(広東語)(繁体字)<Cangjie Quick> */
#define IWNN_SAMPLE_LANG_DIC_ZH_HK_S     "ZH_HK_S"     /* 中国語(広東語)(繁体字)<Stroke>        */
#define IWNN_SAMPLE_LANG_DIC_ZH_TW_P     "ZH_TW_P"     /* 中国語(繁体字)<PinYin>                */
#define IWNN_SAMPLE_LANG_DIC_ZH_TW_B     "ZH_TW_B"     /* 中国語(繁体字)<Bopomofo>              */
#define IWNN_SAMPLE_LANG_DIC_ZH_TW_CG_F  "ZH_TW_CG_F"  /* 中国語(繁体字)<Cangjie Full>          */
#define IWNN_SAMPLE_LANG_DIC_ZH_TW_CG_Q  "ZH_TW_CG_Q"  /* 中国語(繁体字)<Cangjie Quick>         */
#define IWNN_SAMPLE_LANG_DIC_TR          "TR"          /* トルコ語                              */
#define IWNN_SAMPLE_LANG_DIC_HU          "HU"          /* ハンガリー語                          */
#define IWNN_SAMPLE_LANG_DIC_AR          "AR"          /* アラビア語                            */
#define IWNN_SAMPLE_LANG_DIC_HE          "HE"          /* ヘブライ語                            */
#define IWNN_SAMPLE_LANG_DIC_VI          "VI"          /* ベトナム語                            */
#define IWNN_SAMPLE_LANG_DIC_ID          "ID"          /* インドネシア語                        */
#define IWNN_SAMPLE_LANG_DIC_TH          "TH"          /* タイ語                   */
#define IWNN_SAMPLE_LANG_DIC_ES_MX       "ES_MX"       /* メキシコスペイン語       */
#define IWNN_SAMPLE_LANG_DIC_UK          "UK"          /* ウクライナ語             */
#define IWNN_SAMPLE_LANG_DIC_RO          "RO"          /* ルーマニア語             */
#define IWNN_SAMPLE_LANG_DIC_BG          "BG"          /* ブルガリア語             */
#define IWNN_SAMPLE_LANG_DIC_HR          "HR"          /* クロアチア語             */
#define IWNN_SAMPLE_LANG_DIC_SK          "SK"          /* スロバキア語             */
#define IWNN_SAMPLE_LANG_DIC_SR_LATIN    "SR_LATIN"    /* セルビア語 -ラテン文字-  */
#define IWNN_SAMPLE_LANG_DIC_SR_CYRILLIC "SR_CYRILLIC" /* セルビア語 -キリル文字-  */
#define IWNN_SAMPLE_LANG_DIC_MS          "MS"          /* マレー語                 */
#define IWNN_SAMPLE_LANG_DIC_GR          "GR"          /* ギリシャ語               */
#define IWNN_SAMPLE_LANG_DIC_HI          "HI"          /* ヒンディー語             */
#define IWNN_SAMPLE_LANG_DIC_BN          "BN"          /* ベンガル語               */
#define IWNN_SAMPLE_LANG_DIC_NL_BE       "NL_BE"       /* フラマン語               */
#define IWNN_SAMPLE_LANG_DIC_LT          "LT"          /* リトアニア語             */
#define IWNN_SAMPLE_LANG_DIC_LV          "LV"          /* ラトビア語               */
#define IWNN_SAMPLE_LANG_DIC_SL          "SL"          /* スロベニア語             */
#define IWNN_SAMPLE_LANG_DIC_EN_ME       "EN_ME"       /* 中東英語                 */
#define IWNN_SAMPLE_LANG_DIC_EN_IN       "EN_IN"       /* インド英語               */
#define IWNN_SAMPLE_LANG_DIC_TA          "TA"          /* タミル語                 */
#define IWNN_SAMPLE_LANG_DIC_ET          "ET"          /* エストニア語             */

/* 辞書設定ファイル関連定義 */
#define IWNN_SAMPLE_CONF_DIR            "conf"       /* 辞書設定ファイルフォルダ */

#define LANG_TYPE_JP_10              0    /**< 日本語(10Key)                                 */
#define LANG_TYPE_JP_FULL            1    /**< 日本語(FullKey)                               */
#define LANG_TYPE_EN_US_10M          2    /**< 英語(10Key Multi)                             */
#define LANG_TYPE_EN_US_10S          3    /**< 英語(10Key Single)                            */
#define LANG_TYPE_EN_US_FULL         4    /**< 英語(FullKey)                                 */
#define LANG_TYPE_EN_GB_10M          5    /**< 英語(10Key Multi)                             */
#define LANG_TYPE_EN_GB_10S          6    /**< 英語(10Key Single)                            */
#define LANG_TYPE_EN_GB_FULL         7    /**< 英語(FullKey)                                 */
#define LANG_TYPE_CN_10M             8    /**< 中国語(簡体字)(PinYin)(10Key Multi)           */
#define LANG_TYPE_CN_10S             9    /**< 中国語(簡体字)(PinYin)(10Key Single)          */
#define LANG_TYPE_CN_FULL           10    /**< 中国語(簡体字)(PinYin)(FullKey)               */
#define LANG_TYPE_CN_STROKE         11    /**< 中国語(簡体字)(筆画入力)                      */
#define LANG_TYPE_TW_P10M           12    /**< 中国語(繁体字)(PinYin)(10Key Multi)           */
#define LANG_TYPE_TW_P10S           13    /**< 中国語(繁体字)(PinYin)(10Key Single)          */
#define LANG_TYPE_TW_PFULL          14    /**< 中国語(繁体字)(PinYin)(FullKey)               */
#define LANG_TYPE_TW_B10M           15    /**< 中国語(繁体字)(Bofomofo)(10Key Multi)         */
#define LANG_TYPE_TW_B10S           16    /**< 中国語(繁体字)(Bofomofo)(10Key Single)        */
#define LANG_TYPE_TW_BFULL          17    /**< 中国語(繁体字)(Bofomofo)(FullKey)             */
#define LANG_TYPE_KO_10M            18    /**< 韓国語(10Key Multi)                           */
#define LANG_TYPE_KO_FULL           19    /**< 韓国語(FullKey)                               */
#define LANG_TYPE_CN_CODE           20    /**< 中国語(簡体字)(code)                          */
#define LANG_TYPE_FR_10M            21    /**< フランス語(10Key Multi)                       */
#define LANG_TYPE_FR_10S            22    /**< フランス語(10Key Single)                      */
#define LANG_TYPE_FR_FULL           23    /**< フランス語(FullKey)                           */
#define LANG_TYPE_DE_10M            24    /**< ドイツ語(10Key Multi)                         */
#define LANG_TYPE_DE_10S            25    /**< ドイツ語(10Key Single)                        */
#define LANG_TYPE_DE_FULL           26    /**< ドイツ語(FullKey)                             */
#define LANG_TYPE_ES_10M            27    /**< スペイン語(10Key Multi)                       */
#define LANG_TYPE_ES_10S            28    /**< スペイン語(10Key Single)                      */
#define LANG_TYPE_ES_FULL           29    /**< スペイン語(FullKey)                           */
#define LANG_TYPE_PT_PT_10M         30    /**< ポルトガル語-ポルトガル-(10Key Multi)         */
#define LANG_TYPE_PT_PT_10S         31    /**< ポルトガル語-ポルトガル-(10Key Single)        */
#define LANG_TYPE_PT_PT_FULL        32    /**< ポルトガル語-ポルトガル-(FullKey)             */
#define LANG_TYPE_PT_BR_10M         33    /**< ポルトガル語-ブラジル-(10Key Multi)           */
#define LANG_TYPE_PT_BR_10S         34    /**< ポルトガル語-ブラジル-(10Key Single)          */
#define LANG_TYPE_PT_BR_FULL        35    /**< ポルトガル語-ブラジル-(FullKey)               */
#define LANG_TYPE_IT_10M            36    /**< イタリア語(10Key Multi)                       */
#define LANG_TYPE_IT_10S            37    /**< イタリア語(10Key Single)                      */
#define LANG_TYPE_IT_FULL           38    /**< イタリア語(FullKey)                           */
#define LANG_TYPE_RU_10M            39    /**< ロシア語(10Key Multi)                         */
#define LANG_TYPE_RU_10S            40    /**< ロシア語(10Key Single)                        */
#define LANG_TYPE_RU_FULL           41    /**< ロシア語(FullKey)                             */
#define LANG_TYPE_NL_10M            42    /**< オランダ語(10Key Multi)                       */
#define LANG_TYPE_NL_10S            43    /**< オランダ語(10Key Single)                      */
#define LANG_TYPE_NL_FULL           44    /**< オランダ語(FullKey)                           */
#define LANG_TYPE_CS_10M            45    /**< チェコ語(10Key Multi)                         */
#define LANG_TYPE_CS_10S            46    /**< チェコ語(10Key Single)                        */
#define LANG_TYPE_CS_FULL           47    /**< チェコ語(FullKey)                             */
#define LANG_TYPE_PL_10M            48    /**< ポーランド語(10Key Multi)                     */
#define LANG_TYPE_PL_10S            49    /**< ポーランド語(10Key Single)                    */
#define LANG_TYPE_PL_FULL           50    /**< ポーランド語(FullKey)                         */
#define LANG_TYPE_SV_10M            51    /**< スウェーデン語(10Key Multi)                   */
#define LANG_TYPE_SV_10S            52    /**< スウェーデン語(10Key Single)                  */
#define LANG_TYPE_SV_FULL           53    /**< スウェーデン語(FullKey)                       */
#define LANG_TYPE_NO_10M            54    /**< ノルウェー語(10Key Multi)                     */
#define LANG_TYPE_NO_10S            55    /**< ノルウェー語(10Key Single)                    */
#define LANG_TYPE_NO_FULL           56    /**< ノルウェー語(FullKey)                         */
#define LANG_TYPE_FR_CA_10M         57    /**< カナダフランス語(ケベック語)(10Key Multi)     */
#define LANG_TYPE_FR_CA_10S         58    /**< カナダフランス語(ケベック語)(10Key Single)    */
#define LANG_TYPE_FR_CA_FULL        59    /**< カナダフランス語(ケベック語)(FullKey)         */
#define LANG_TYPE_HK_JP10M          60    /**< 中国語(広東語)(PinYin)(10Key Multi)           */
#define LANG_TYPE_HK_JP10S          61    /**< 中国語(広東語)(PinYin)(10Key Single)          */
#define LANG_TYPE_HK_JPFULL         62    /**< 中国語(広東語)(PinYin)(FullKey)               */
#define LANG_TYPE_HK_B10M           63    /**< 中国語(広東語)(Bofomofo)(10Key Multi)         */
#define LANG_TYPE_HK_B10S           64    /**< 中国語(広東語)(Bofomofo)(10Key Single)        */
#define LANG_TYPE_HK_BFULL          65    /**< 中国語(広東語)(Bofomofo)(FullKey)             */
#define LANG_TYPE_DA_10M            66    /**< デンマーク語(10Key Multi)                     */
#define LANG_TYPE_DA_10S            67    /**< デンマーク語(10Key Single)                    */
#define LANG_TYPE_DA_FULL           68    /**< デンマーク語(FullKey)                         */
#define LANG_TYPE_FI_10M            69    /**< フィンランド語(10Key Multi)                   */
#define LANG_TYPE_FI_10S            70    /**< フィンランド語(10Key Single)                  */
#define LANG_TYPE_FI_FULL           71    /**< フィンランド語(FullKey)                       */
#define LANG_TYPE_TR_10M            72    /**< トルコ語(10Key Multi)                         */
#define LANG_TYPE_TR_10S            73    /**< トルコ語(10Key Single)                        */
#define LANG_TYPE_TR_FULL           74    /**< トルコ語(FullKey)                             */
#define LANG_TYPE_HU_10M            75    /**< ハンガリー語(10Key Multi)                     */
#define LANG_TYPE_HU_10S            76    /**< ハンガリー語(10Key Single)                    */
#define LANG_TYPE_HU_FULL           77    /**< ハンガリー語(FullKey)                         */
#define LANG_TYPE_AR_10M            78    /**< アラビア語(10Key Multi)                       */
#define LANG_TYPE_AR_10S            79    /**< アラビア語(10Key Single)                      */
#define LANG_TYPE_AR_FULL           80    /**< アラビア語(FullKey)                           */
#define LANG_TYPE_HE_10M            81    /**< ヘブライ語(10Key Multi)                       */
#define LANG_TYPE_HE_10S            82    /**< ヘブライ語(10Key Single)                      */
#define LANG_TYPE_HE_FULL           83    /**< ヘブライ語(FullKey)                           */
#define LANG_TYPE_VI_FULL           84    /**< ベトナム語(FullKey)                           */
#define LANG_TYPE_ID_FULL           85    /**< インドネシア語(FullKey)                       */
#define LANG_TYPE_TW_CGFULL         86    /**< 中国語(繁体字)(Cangjie)(FullKey Full)         */
#define LANG_TYPE_TW_CGFULL_Q       87    /**< 中国語(繁体字)(Cangjie)(FullKey Quick)        */
#define LANG_TYPE_HK_CGFULL         88    /**< 中国語(広東語)(Cangjie)(FullKey Full)         */
#define LANG_TYPE_HK_CGFULL_Q       89    /**< 中国語(広東語)(Cangjie)(FullKey Quick)        */
#define LANG_TYPE_GD_JPFULL         90    /**< 中国語(広東語(簡体字)(PinYin)(FullKey)        */
#define LANG_TYPE_GD_STROKE         91    /**< 中国語(広東語(簡体字)(筆画入力)               */
#define LANG_TYPE_HK_STROKE         92    /**< 中国語(広東語(繁体字)(筆画入力)               */
#define LANG_TYPE_TH_FULL           93    /**< タイ語(FullKey)                               */
#define LANG_TYPE_ES_MX_FULL        94    /**< メキシコスペイン語(FullKey)                   */
#define LANG_TYPE_UK_FULL           95    /**< ウクライナ語(FullKey)                         */
#define LANG_TYPE_RO_FULL           96    /**< ルーマニア語(FullKey)                         */
#define LANG_TYPE_EN_AU_FULL        97    /**< 英語(FullKey)                                 */
#define LANG_TYPE_BG_FULL           98    /**< ブルガリア語(FullKey)                         */
#define LANG_TYPE_HR_FULL           99    /**< クロアチア語(FullKey)                         */
#define LANG_TYPE_SK_FULL          100    /**< スロバキア語(FullKey)                         */
#define LANG_TYPE_SR_LATIN_FULL    101    /**< セルビア語-ラテン文字-(FullKey)               */
#define LANG_TYPE_SR_CYRILLIC_FULL 102    /**< セルビア語-キリル文字-(FullKey)               */
#define LANG_TYPE_MS_FULL          103    /**< マレー語(FullKey)                             */
#define LANG_TYPE_GR_FULL          104    /**< ギリシャ語(FullKey)                           */
#define LANG_TYPE_HI_FULL          105    /**< ヒンディー語(FullKey)                         */
#define LANG_TYPE_BN_INSCRIPT_FULL 106    /**< ベンガル語(Inscript)                          */
#define LANG_TYPE_BN_QWERTY_FULL   107    /**< ベンガル語(Qwerty)                            */
#define LANG_TYPE_NL_BE_FULL       108    /**< フラマン語(FullKey)                           */
#define LANG_TYPE_LT_FULL          109    /**< リトアニア語(FullKey)                         */
#define LANG_TYPE_LV_FULL          110    /**< ラトビア語(FullKey)                           */
#define LANG_TYPE_SL_FULL          111    /**< スロベニア語(FullKey)                         */
#define LANG_TYPE_EN_ME_FULL       112    /**< 中東英語(FullKey)                             */
#define LANG_TYPE_EN_IN_FULL       113    /**< インド英語(FullKey)                           */
#define LANG_TYPE_TA_FULL          114    /**< タミル語(FullKey)                             */
#define LANG_TYPE_CN_WUBI          115    /**< 中国語(簡体字)(五筆入力)                      */
#define LANG_TYPE_KO_10            116    /**< 韓国語(10Key)                                 */
#define LANG_TYPE_KO_INITIAL_FULL  117    /**< 韓国語(イニシャル入力対応)(FullKey)           */
#define LANG_TYPE_ET_FULL          118    /**< エストニア語(FullKey)                             */

extern const CRect qwertyArea;
//extern const CRect buttonsRect[];

#define MISCKEY  (0x00080000)

/**
 * @brief 言語ベースクラス
 */
class CIWnnLanguage
{
public:
	int             m_Lang;                   /* キーボードコード */
	int             m_LangMode;               /* 言語モード       */
	CString         m_LangText;               /* 言語文字列       */
	CString         m_CandModeText;           /* 候補モード文字列 */

	/* ソフトキー文字列 */
	CString	        m_SoftKeyLT;
	CString	        m_SoftKeyLB;
	CString	        m_SoftKeyRT;
	CString	        m_SoftKeyRB;
	CString         m_YomiHunHunString;      /* フンフン入力文字列   */

	int             m_DlgButtonIndex;        /* 押下キーインデックス */
	BOOL            m_RenewModeDisp;         /* 予測/変換表示更新    */
	BOOL            m_RenewAllDisp;          /* 全画面表示更新       */
	CRect           m_ButtonDrawRect;        /* ボタン描画領域       */


	CIWnnLanguage();

	virtual ~CIWnnLanguage();

	/**
	 * @brief 辞書ロード処理
	 */
	virtual void LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) = 0;

	/**
	 * @brief ビットマップリソース読み込み処理
	 */
	virtual void LoadBitmap() = 0;

	/**
	 * @brief 背景画像設定処理
	 */
	virtual void SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) = 0;

	/**
	 * @brief CHARFORMAT構築処理
	 */
	virtual void BuildCharFormat(CHARFORMAT& charFormat) = 0;


	virtual void OnLButtonDown(CDialog* pDialog,
				CStatic*   pStBitmap,
				UINT       nFlags,
				CPoint     point);

	virtual void OnLButtonUp(UINT  nFlags,
				CPoint     point,
				WFC_UINT8* pWfcClass,
				CStatic*   pStBitmap,
				BOOL&      isShift,
				BOOL&      isAlt,
				int&       yomiIndex,
				CRichEditCtrl* pCandEdit,
				CString&   fixedString,
				CString&   selectingString,
				CString&   convertedString,
				CString&   yomiFixedString,
				CString&   yomiUnspecifiedString,
				int&       selectingStringLength,
				int&       selectingYomiLength,
				int&       processMode);

	virtual int OnKeyUp(UINT  nChar, UINT nRepCnt, UINT nFlags);

	virtual int PreTranslateMessage(MSG* pMsg, CIWnnLanguage* pLang);

	virtual void AddPredictionOption(WFC_CONVERSION_OPTION *conv_option);

    virtual void  GetCandidates(WFC_UINT8*   pWfcClass,
			CString   yomi,
			int       delimIdx,
			int&      yomiLen,
			CString&  selStr,
			CString&  convStr,
			int       stroke_min,
			int       stroke_max,
			int       processMode);

	virtual int   FixString(WFC_UINT8 *pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingYomiLength,
			int&           processMode);

	/**
	 * @brief Miscキー判定処理
	 * @param int buttonIndex
	 * @return BOOL
	 */
	BOOL  IsMiscKey(int buttonIndex) {
		return (buttonIndex & MISCKEY) != 0 ? TRUE : FALSE;
	}

	BOOL GetCandidateSelecting() {
		return m_IsCandidateSelecting;
	}

	virtual BOOL GetCandidateList(CString& cand);
	virtual BOOL GetCandidateSelect(struct CAND_LIST** pCand);
	virtual void DecorateCandidates(CRichEditCtrl& cRichEditCtrl, BOOL bColoring);

	virtual BOOL GetPreCandidateList(CString& cand);
	virtual BOOL GetPreCandidateSelect(struct CAND_LIST** pCand);
	virtual BOOL RenewCNYomi(CString& cnyomiText);

	/**
	 * @brief 文頭判定判定処理
	 * @param CString   fixedString
	 * @param CString   selectingString
	 * @param CString   yomiUnspecifiedString
	 * @return BOOL
	 */
	virtual BOOL IsOpeningSentence(CString fixedString,
			CString selectingString,
			CString convertedString,
			CString yomiUnspecifiedString) {
		CString allString = fixedString + selectingString + convertedString;
		BOOL    bRet      = FALSE;


		if(allString.IsEmpty() == TRUE) {
			bRet = TRUE;
		}
		else if( (selectingString.IsEmpty() != 0)
			 && (convertedString.IsEmpty() != 0)) {
			allString.TrimRight();
			bRet = _IsPunct(allString.Right(1));
		}

		return bRet;
	}

	virtual void SetDirectInput(WFC_UINT8* pWfcClass,
				CStatic*   pStBitmap,
				BOOL&      isShift,
				BOOL&      isAlt,
				int&       yomiIndex,
				CRichEditCtrl* pCandEdit,
				CString&   fixedString,
				CString&   selectingString,
				CString&   convertedString,
				CString&   yomiFixedString,
				CString&   yomiUnspecifiedString,
				int&       selectingStringLength,
				int&       selectingYomiLength,
				int&       processMode);

	virtual void  DeleteWord(WFC_UINT8*   pWfcClass,
			CString   yomi,
			int       delimIdx,
			int&      yomiLen,
			CString&  selStr,
			CString&  convStr,
			int       stroke_min,
			int       stroke_max,
			int       processMode);


protected:

	CString         s_qwertyAlpha;             // QWERTYキー

	CString         m_KeyMap;                  // キーマップ
	CString         m_KeyMapA;                 // キーマップ
	CString         m_KeyMapS;                 // キーマップ

	CString         m_Puncts;                  // 句読点s

	CBitmap         m_Bitmap;                  // 背景画像ビットマップ
	CBitmap         m_BitmapS;                 // Shift背景画像ビットマップ
	CBitmap         m_BitmapA;                 // Alt背景画像ビットマップ

	BOOL            m_IsCandidateListing;       // 候補リスト表示中
	BOOL            m_IsCandidateSelecting;     // 候補リスト選択中
	int             m_CandidateListIndex;       // 候補リスト表示中インデックス

	CObArray*       m_CandArray;                // 候補リスト

	int             m_BytesPerLetter;           // 1文字のバイト数

	int             m_CandidateListLength;      // 候補リスト表示長(バイト数)

	int             m_AutoSpaceIndex;           // 自動挿入した空白の位置

	CMap<int, int, int, int> m_MiscKeyMap;      // Keycode/MiscKey変換マップ

	virtual void _InitMiscKeyMap();

	virtual WCHAR _CharacterKey(WFC_UINT8* pWfcClass,
				CStatic*   pStBitmap,
				BOOL&      isShift,
				BOOL&      isAlt,
				int&       yomiIndex,
				CRichEditCtrl* pCandEdit,
				CString&   fixedString,
				CString&   selectingString,
				CString&   convertedString,
				CString&   yomiFixedString,
				CString&   yomiUnspecifiedString,
				int&       selectingStringLength,
				int&       selectingYomiLength,
				int&       processMode);

	virtual void _MiscKey(WFC_UINT8* pWfcClass,
				CStatic*   pStBitmap,
				BOOL&      isShift,
				BOOL&      isAlt,
				int&       yomiIndex,
				CRichEditCtrl* pCandEdit,
				CString&   fixedString,
				CString&   selectingString,
				CString&   convertedString,
				CString&   yomiFixedString,
				CString&   yomiUnspecifiedString,
				int&       selectingStringLength,
				int&       selectingYomiLength,
				int&       processMode);

	virtual int _ExSelectingLength(BOOL plus,
					int&        selectingYomiLength,
					CString&    yomiFixedString);

	virtual int _SelectCandidate(int  dir,
			CString&       selectingString,
			CRichEditCtrl* pCandEdit);

	virtual void _ClearKey(WFC_UINT8*  pWfcClass,
				CString&       fixedString,
				CString&       selectingString,
				CString&       convertedString,
				CString&       yomiFixedString,
				CString&       yomiUnspecifiedString,
				int&           selectingStringLength,
				int&           selectingYomiLength,
				int&           processMode);

	virtual void  _GetDialogButtonIndex(CPoint  point);

	virtual void  _HunHunInput(int   buttonIndex,
			WFC_UINT8*  pWfcClass,
			CString&    fixedString,
			CString&    yomiFixedString,
			CString&    selectingString,
			CString&    convertedString,
			int         selectingYomiLength,
			int&        yomiIndex,
			BOOL&       processMode);

	virtual void _HunHunReset(void);

	/**
	 * @brief スペース自動挿入処理
	 */
	virtual void _InsertAutoSpace(CString& fixedString) {
		fixedString += " ";
		m_AutoSpaceIndex = fixedString.GetLength() - 1;
	}

	/**
	 * @brief 自動スペース削除処理
	 */
	virtual void _TrimAutoSpace(CString& fixedString) {
		if(m_AutoSpaceIndex != -1) {
			fixedString.Delete(m_AutoSpaceIndex);
			_ResetAutoSpace();
		}
	}

	/**
	 * @brief 自動スペースリセット処理
	 */
	virtual void _ResetAutoSpace(void) {
		m_AutoSpaceIndex = -1;
	}

	/**
	 * @brief インデックス => 制御キーコード変換処理
	 */
	virtual int _IndexToKeycode(int index) {
		return index;
	}

	/**
	 * @brief 制御キーコード => Miscキーインデックス変換処理
	 */
	BOOL _KeycodeToMiscKey(int code, int& misckey) {
		return m_MiscKeyMap.Lookup(code, misckey);
	}

	/**
	 * @brief Miscキーインデックス取得処理
	 * @param int buttonIndex
	 * @return int
	 */
	int   _GetMiscKey(int buttonIndex) {
		return buttonIndex & ~MISCKEY;
	}


	/**
	 * @brief 句読点判定処理
	 * @param CString   allString
	 * @return BOOL
	 */
	virtual BOOL _IsPunct(CString aLetter) {
		if(aLetter.IsEmpty() != 0) {
			return FALSE;
		}
		return ((m_Puncts.Find(aLetter) == -1) ? FALSE : TRUE);
	}

	/**
	 * @brief トグルON判定処理
	 * @param CString   allString
	 * @return BOOL
	 */
	virtual BOOL _IsToggleON() {
		return FALSE;
	}

#ifndef IWNN_SAMPLE_CAND_DIC_COLOR
    enum {
        ATTR_FIELD_PERSON           = 0x00000080,  /**< 入力フィールド：人名               */
        ATTR_FIELD_NOUN             = 0x00000040,  /**< 入力フィールド：名詞連続           */
        ATTR_FIELD_HEAD             = 0x00000020,  /**< 入力フィールド：文頭               */
        ATTR_EXPRESSION_COLLOQUIAL  = 0x00000010,  /**< 表現の種類：柔らかい表現(話し言葉) */
        ATTR_EXPRESSION_WRITTEN     = 0x00000008,  /**< 表現の種類：固い表現(書き言葉)     */
        ATTR_TIME_MORNING           = 0x00000004,  /**< 時間表現：朝                       */
        ATTR_TIME_NOON              = 0x00000002,  /**< 時間表現：昼                       */
        ATTR_TIME_NIGHT             = 0x00000001,  /**< 時間表現：晩                       */
        ATTR_TIME_PAST              = 0x00008000,  /**< 時間表現：過去                     */
        ATTR_TIME_FUTURE            = 0x00004000,  /**< 時間表現：未来                     */
        ATTR_FEEL_PLUS              = 0x00002000,  /**< 感情表現：プラスイメージ           */
        ATTR_FEEL_MINUS             = 0x00001000,  /**< 感情表現：マイナスイメージ         */
        ATTR_MONTH_JAN              = 0x00000800,  /**< 月表現：１月                       */
        ATTR_MONTH_FEB              = 0x00000400,  /**< 月表現：２月                       */
        ATTR_MONTH_MAR              = 0x00000200,  /**< 月表現：３月                       */
        ATTR_MONTH_APR              = 0x00000100,  /**< 月表現：４月                       */
        ATTR_MONTH_MAY              = 0x00800000,  /**< 月表現：５月                       */
        ATTR_MONTH_JUN              = 0x00400000,  /**< 月表現：６月                       */
        ATTR_MONTH_JUL              = 0x00200000,  /**< 月表現：７月                       */
        ATTR_MONTH_AUG              = 0x00100000,  /**< 月表現：８月                       */
        ATTR_MONTH_SEP              = 0x00080000,  /**< 月表現：９月                       */
        ATTR_MONTH_OCT              = 0x00040000,  /**< 月表現：１０月                     */
        ATTR_MONTH_NOV              = 0x00020000,  /**< 月表現：１１月                     */
        ATTR_MONTH_DEC              = 0x00010000,  /**< 月表現：１２月                     */

        COLOR_DEFAULT               = 0x00000000,
        COLOR_FIELD_PERSON          = 0x00000000,  /**< 入力フィールド：人名               */
        COLOR_FIELD_NOUN            = 0x00000000,  /**< 入力フィールド：名詞連続           */
        COLOR_FIELD_HEAD            = 0x00000000,  /**< 入力フィールド：文頭               */
        COLOR_EXPRESSION_COLLOQUIAL = 0x80008000,  /**< 表現の種類：柔らかい表現(話し言葉) */
        COLOR_EXPRESSION_WRITTEN    = 0x80008000,  /**< 表現の種類：固い表現(書き言葉)     */
        COLOR_TIME_MORNING          = 0x00800000,  /**< 時間表現：朝                       */
        COLOR_TIME_NOON             = 0x00800000,  /**< 時間表現：昼                       */
        COLOR_TIME_NIGHT            = 0x00800000,  /**< 時間表現：晩                       */
        COLOR_TIME_PAST             = 0x00800000,  /**< 時間表現：過去                     */
        COLOR_TIME_FUTURE           = 0x00800000,  /**< 時間表現：未来                     */
        COLOR_FEEL_PLUS             = 0x0000FF00,  /**< 感情表現：プラスイメージ           */
        COLOR_FEEL_MINUS            = 0x0000FF00,  /**< 感情表現：マイナスイメージ         */
        COLOR_MONTH_JAN             = 0x8080FF00,  /**< 月表現：１月                       */
        COLOR_MONTH_FEB             = 0x8080FF00,  /**< 月表現：２月                       */
        COLOR_MONTH_MAR             = 0x8080FF00,  /**< 月表現：３月                       */
        COLOR_MONTH_APR             = 0x8080FF00,  /**< 月表現：４月                       */
        COLOR_MONTH_MAY             = 0x8080FF00,  /**< 月表現：５月                       */
        COLOR_MONTH_JUN             = 0x8080FF00,  /**< 月表現：６月                       */
        COLOR_MONTH_JUL             = 0x8080FF00,  /**< 月表現：７月                       */
        COLOR_MONTH_AUG             = 0x8080FF00,  /**< 月表現：８月                       */
        COLOR_MONTH_SEP             = 0x8080FF00,  /**< 月表現：９月                       */
        COLOR_MONTH_OCT             = 0x8080FF00,  /**< 月表現：１０月                     */
        COLOR_MONTH_NOV             = 0x8080FF00,  /**< 月表現：１１月                     */
        COLOR_MONTH_DEC             = 0x8080FF00   /**< 月表現：１２月                     */
    };

#else /* IWNN_SAMPLE_CAND_DIC_COLOR */
	enum {
		ATTR_YOMINASHI      = 0x00010000,
		ATTR_EXT_YOMINASI   = 0x00040000,
		ATTR_LEARN          = 0x80020000,
		ATTR_USER           = 0x80030000,
		ATTR_FUSION_AWNN    = 0x00000006,
		ATTR_FUSION         = 0x00050000,

		COLOR_DEFAULT       = 0x00000000,
		COLOR_YOMINASHI     = 0xFF000000,
		COLOR_EXT_YOMINASHI = 0xFF000000,
		COLOR_USER          = 0x00FF0000,
		COLOR_LEARN         = 0x00FF0000,
		COLOR_FUSION_AWNN   = 0x0000FF00,
		COLOR_FUSION        = 0x0000FF00
	};
#endif /* IWNN_SAMPLE_CAND_DIC_COLOR */

	/**
	 * @brief 属性=>フォント色変換処理
	 * @param WFC_UINT32   attr
	 * @return unsigned int
	 */
	virtual unsigned int _AttrToColor(WFC_UINT32 attr) {
		unsigned int color = COLOR_DEFAULT;
		int          count;
#ifndef IWNN_SAMPLE_CAND_DIC_COLOR
        unsigned int cat[] = {
//            ATTR_FIELD_PERSON,
//            ATTR_FIELD_NOUN,
//            ATTR_FIELD_HEAD,
            ATTR_EXPRESSION_COLLOQUIAL,
            ATTR_EXPRESSION_WRITTEN,
            ATTR_TIME_MORNING,
            ATTR_TIME_NOON,
            ATTR_TIME_NIGHT,
            ATTR_TIME_PAST,
            ATTR_TIME_FUTURE,
            ATTR_FEEL_PLUS,
            ATTR_FEEL_MINUS,
            ATTR_MONTH_JAN,
            ATTR_MONTH_FEB,
            ATTR_MONTH_MAR,
            ATTR_MONTH_APR,
            ATTR_MONTH_MAY,
            ATTR_MONTH_JUN,
            ATTR_MONTH_JUL,
            ATTR_MONTH_AUG,
            ATTR_MONTH_SEP,
            ATTR_MONTH_OCT,
            ATTR_MONTH_NOV,
            ATTR_MONTH_DEC
        };
        unsigned int pallet[] = {
//            COLOR_FIELD_PERSON,
//            COLOR_FIELD_NOUN,
//            COLOR_FIELD_HEAD,
            (unsigned int)COLOR_EXPRESSION_COLLOQUIAL,
            (unsigned int)COLOR_EXPRESSION_WRITTEN,
            (unsigned int)COLOR_TIME_MORNING,
            (unsigned int)COLOR_TIME_NOON,
            (unsigned int)COLOR_TIME_NIGHT,
            (unsigned int)COLOR_TIME_PAST,
            (unsigned int)COLOR_TIME_FUTURE,
            (unsigned int)COLOR_FEEL_PLUS,
            (unsigned int)COLOR_FEEL_MINUS,
            (unsigned int)COLOR_MONTH_JAN,
            (unsigned int)COLOR_MONTH_FEB,
            (unsigned int)COLOR_MONTH_MAR,
            (unsigned int)COLOR_MONTH_APR,
            (unsigned int)COLOR_MONTH_MAY,
            (unsigned int)COLOR_MONTH_JUN,
            (unsigned int)COLOR_MONTH_JUL,
            (unsigned int)COLOR_MONTH_AUG,
            (unsigned int)COLOR_MONTH_SEP,
            (unsigned int)COLOR_MONTH_OCT,
            (unsigned int)COLOR_MONTH_NOV,
            (unsigned int)COLOR_MONTH_DEC
        };

        for(count = 0; count < 21; count++) {
            if ((attr & cat[count]) != 0) {
                color = pallet[count];
                break;
            }
        }
#else /* IWNN_SAMPLE_CAND_DIC_COLOR */
		unsigned int pallet[] = {
			COLOR_YOMINASHI,
			COLOR_EXT_YOMINASHI,
			COLOR_USER,
			COLOR_LEARN,
			COLOR_FUSION_AWNN,
			COLOR_FUSION
		};
		unsigned int dic[] = {
			ATTR_YOMINASHI,
			ATTR_EXT_YOMINASI,
			ATTR_USER,
			ATTR_LEARN,
			ATTR_FUSION_AWNN,
			ATTR_FUSION
		};
		for(count = 0; count < 6; count++) {
			if (attr == dic[count]) {
				color = pallet[count];
				break;
			}
		}
#endif /* IWNN_SAMPLE_CAND_DIC_COLOR */

		return color;
	};

	virtual void _DrawFocus(CDC* pDC);

private:

};


#endif /* _IWNNLANGUAGE_H_ */
