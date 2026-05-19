// @file IWnnLanguage_JP.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_JP.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/*
 * 同文字が続いた場合に、２文字目以降のローマ字の組合せが
 * 下記romkan_tableに合致した場合に、先頭に付加されるひらがな
 * ex) sakka-  => さっかー
 *                  ~~
 */
#define MWNN_ROMKAN_MAX_ROME	5
#define MWNN_ROMKAN_MAX_KANA	5


struct ROMKAN_TABLE {
    CString rome;	// 変換元ローマ字組合せ
    CString kana;	// 変換結果かな文字

    ROMKAN_TABLE(const char *r, const char *k) : rome(r), kana(k) {};
} ;


const static struct ROMKAN_TABLE romkan_table[] = {
    ROMKAN_TABLE("A",    "あ"),
    ROMKAN_TABLE("I",    "い"),
    ROMKAN_TABLE("U",    "う"),
    ROMKAN_TABLE("E",    "え"),
    ROMKAN_TABLE("O",    "お"),
    ROMKAN_TABLE("KA",    "か"),
    ROMKAN_TABLE("KI",    "き"),
    ROMKAN_TABLE("KU",    "く"),
    ROMKAN_TABLE("KE",    "け"),
    ROMKAN_TABLE("KO",    "こ"),
    ROMKAN_TABLE("KYA",    "きゃ"),
    ROMKAN_TABLE("KYI",    "きぃ"),
    ROMKAN_TABLE("KYU",    "きゅ"),
    ROMKAN_TABLE("KYE",    "きぇ"),
    ROMKAN_TABLE("KYO",    "きょ"),
    ROMKAN_TABLE("CA",    "か"),
    ROMKAN_TABLE("CI",    "し"),
    ROMKAN_TABLE("CU",    "く"),
    ROMKAN_TABLE("CE",    "せ"),
    ROMKAN_TABLE("CO",    "こ"),
    ROMKAN_TABLE("SA",    "さ"),
    ROMKAN_TABLE("SI",    "し"),
    ROMKAN_TABLE("SU",    "す"),
    ROMKAN_TABLE("SE",    "せ"),
    ROMKAN_TABLE("SO",    "そ"),
    ROMKAN_TABLE("SYA",    "しゃ"),
    ROMKAN_TABLE("SYI",    "しぃ"),
    ROMKAN_TABLE("SYU",    "しゅ"),
    ROMKAN_TABLE("SYE",    "しぇ"),
    ROMKAN_TABLE("SYO",    "しょ"),
    ROMKAN_TABLE("SHA",    "しゃ"),
    ROMKAN_TABLE("SHI",    "し"),
    ROMKAN_TABLE("SHU",    "しゅ"),
    ROMKAN_TABLE("SHE",    "しぇ"),
    ROMKAN_TABLE("SHO",    "しょ"),
    ROMKAN_TABLE("SWA",    "すぁ"),
    ROMKAN_TABLE("SWI",    "すぃ"),
    ROMKAN_TABLE("SWU",    "すぅ"),
    ROMKAN_TABLE("SWE",    "すぇ"),
    ROMKAN_TABLE("SWO",    "すぉ"),
    ROMKAN_TABLE("TA",    "た"),
    ROMKAN_TABLE("TI",    "ち"),
    ROMKAN_TABLE("TU",    "つ"),
    ROMKAN_TABLE("TE",    "て"),
    ROMKAN_TABLE("TO",    "と"),
    ROMKAN_TABLE("TYA",    "ちゃ"),
    ROMKAN_TABLE("TYI",    "ちぃ"),
    ROMKAN_TABLE("TYU",    "ちゅ"),
    ROMKAN_TABLE("TYE",    "ちぇ"),
    ROMKAN_TABLE("TYO",    "ちょ"),
    ROMKAN_TABLE("CYA",    "ちゃ"),
    ROMKAN_TABLE("CYI",    "ちぃ"),
    ROMKAN_TABLE("CYU",    "ちゅ"),
    ROMKAN_TABLE("CYE",    "ちぇ"),
    ROMKAN_TABLE("CYO",    "ちょ"),
    ROMKAN_TABLE("CHA",    "ちゃ"),
    ROMKAN_TABLE("CHI",    "ち"),
    ROMKAN_TABLE("CHU",    "ちゅ"),
    ROMKAN_TABLE("CHE",    "ちぇ"),
    ROMKAN_TABLE("CHO",    "ちょ"),
    ROMKAN_TABLE("TSA",    "つぁ"),
    ROMKAN_TABLE("TSI",    "つぃ"),
    ROMKAN_TABLE("TSU",    "つ"),
    ROMKAN_TABLE("TSE",    "つぇ"),
    ROMKAN_TABLE("TSO",    "つぉ"),
    ROMKAN_TABLE("THA",    "てゃ"),
    ROMKAN_TABLE("THI",    "てぃ"),
    ROMKAN_TABLE("THU",    "てゅ"),
    ROMKAN_TABLE("THE",    "てぇ"),
    ROMKAN_TABLE("THO",    "てょ"),
    ROMKAN_TABLE("TWA",    "とぁ"),
    ROMKAN_TABLE("TWI",    "とぃ"),
    ROMKAN_TABLE("TWU",    "とぅ"),
    ROMKAN_TABLE("TWE",    "とぇ"),
    ROMKAN_TABLE("TWO",    "とぉ"),
    ROMKAN_TABLE("NA",    "な"),
    ROMKAN_TABLE("NI",    "に"),
    ROMKAN_TABLE("NU",    "ぬ"),
    ROMKAN_TABLE("NE",    "ね"),
    ROMKAN_TABLE("NO",    "の"),
    ROMKAN_TABLE("NYA",    "にゃ"),
    ROMKAN_TABLE("NYI",    "にぃ"),
    ROMKAN_TABLE("NYU",    "にゅ"),
    ROMKAN_TABLE("NYE",    "にぇ"),
    ROMKAN_TABLE("NYO",    "にょ"),
    ROMKAN_TABLE("HA",    "は"),
    ROMKAN_TABLE("HI",    "ひ"),
    ROMKAN_TABLE("HU",    "ふ"),
    ROMKAN_TABLE("HE",    "へ"),
    ROMKAN_TABLE("HO",    "ほ"),
    ROMKAN_TABLE("HYA",    "ひゃ"),
    ROMKAN_TABLE("HYI",    "ひぃ"),
    ROMKAN_TABLE("HYU",    "ひゅ"),
    ROMKAN_TABLE("HYE",    "ひぇ"),
    ROMKAN_TABLE("HYO",    "ひょ"),
    ROMKAN_TABLE("FA",    "ふぁ"),
    ROMKAN_TABLE("FI",    "ふぃ"),
    ROMKAN_TABLE("FU",    "ふ"),
    ROMKAN_TABLE("FE",    "ふぇ"),
    ROMKAN_TABLE("FO",    "ふぉ"),
    ROMKAN_TABLE("FYA",    "ふゃ"),
    ROMKAN_TABLE("FYI",    "ふぃ"),
    ROMKAN_TABLE("FYU",    "ふゅ"),
    ROMKAN_TABLE("FYE",    "ふぇ"),
    ROMKAN_TABLE("FYO",    "ふょ"),
    ROMKAN_TABLE("FWA",    "ふぁ"),
    ROMKAN_TABLE("FWI",    "ふぃ"),
    ROMKAN_TABLE("FWU",    "ふぅ"),
    ROMKAN_TABLE("FWE",    "ふぇ"),
    ROMKAN_TABLE("FWO",    "ふぉ"),
    ROMKAN_TABLE("MA",    "ま"),
    ROMKAN_TABLE("MI",    "み"),
    ROMKAN_TABLE("MU",    "む"),
    ROMKAN_TABLE("ME",    "め"),
    ROMKAN_TABLE("MO",    "も"),
    ROMKAN_TABLE("MYA",    "みゃ"),
    ROMKAN_TABLE("MYI",    "みぃ"),
    ROMKAN_TABLE("MYU",    "みゅ"),
    ROMKAN_TABLE("MYE",    "みぇ"),
    ROMKAN_TABLE("MYO",    "みょ"),
    ROMKAN_TABLE("YA",    "や"),
    ROMKAN_TABLE("YI",    "い"),
    ROMKAN_TABLE("YU",    "ゆ"),
    ROMKAN_TABLE("YE",    "いぇ"),
    ROMKAN_TABLE("YO",    "よ"),
    ROMKAN_TABLE("RA",    "ら"),
    ROMKAN_TABLE("RI",    "り"),
    ROMKAN_TABLE("RU",    "る"),
    ROMKAN_TABLE("RE",    "れ"),
    ROMKAN_TABLE("RO",    "ろ"),
    ROMKAN_TABLE("RYA",    "りゃ"),
    ROMKAN_TABLE("RYI",    "りぃ"),
    ROMKAN_TABLE("RYU",    "りゅ"),
    ROMKAN_TABLE("RYE",    "りぇ"),
    ROMKAN_TABLE("RYO",    "りょ"),
    ROMKAN_TABLE("WA",    "わ"),
    ROMKAN_TABLE("WI",    "うぃ"),
    ROMKAN_TABLE("WU",    "う"),
    ROMKAN_TABLE("WE",    "うぇ"),
    ROMKAN_TABLE("WO",    "を"),
    ROMKAN_TABLE("WHA",    "うぁ"),
    ROMKAN_TABLE("WHI",    "うぃ"),
    ROMKAN_TABLE("WHU",    "う"),
    ROMKAN_TABLE("WHE",    "うぇ"),
    ROMKAN_TABLE("WHO",    "うぉ"),
    ROMKAN_TABLE("GA",    "が"),
    ROMKAN_TABLE("GI",    "ぎ"),
    ROMKAN_TABLE("GU",    "ぐ"),
    ROMKAN_TABLE("GE",    "げ"),
    ROMKAN_TABLE("GO",    "ご"),
    ROMKAN_TABLE("GYA",    "ぎゃ"),
    ROMKAN_TABLE("GYI",    "ぎぃ"),
    ROMKAN_TABLE("GYU",    "ぎゅ"),
    ROMKAN_TABLE("GYE",    "ぎぇ"),
    ROMKAN_TABLE("GYO",    "ぎょ"),
    ROMKAN_TABLE("GWA",    "ぐぁ"),
    ROMKAN_TABLE("GWI",    "ぐぃ"),
    ROMKAN_TABLE("GWU",    "ぐぅ"),
    ROMKAN_TABLE("GWE",    "ぐぇ"),
    ROMKAN_TABLE("GWO",    "ぐぉ"),
    ROMKAN_TABLE("ZA",    "ざ"),
    ROMKAN_TABLE("ZI",    "じ"),
    ROMKAN_TABLE("ZU",    "ず"),
    ROMKAN_TABLE("ZE",    "ぜ"),
    ROMKAN_TABLE("ZO",    "ぞ"),
    ROMKAN_TABLE("ZYA",    "じゃ"),
    ROMKAN_TABLE("ZYI",    "じぃ"),
    ROMKAN_TABLE("ZYU",    "じゅ"),
    ROMKAN_TABLE("ZYE",    "じぇ"),
    ROMKAN_TABLE("ZYO",    "じょ"),
    ROMKAN_TABLE("JA",    "じゃ"),
    ROMKAN_TABLE("JI",    "じ"),
    ROMKAN_TABLE("JU",    "じゅ"),
    ROMKAN_TABLE("JE",    "じぇ"),
    ROMKAN_TABLE("JO",    "じょ"),
    ROMKAN_TABLE("JYA",    "じゃ"),
    ROMKAN_TABLE("JYI",    "じぃ"),
    ROMKAN_TABLE("JYU",    "じゅ"),
    ROMKAN_TABLE("JYE",    "じぇ"),
    ROMKAN_TABLE("JYO",    "じょ"),
    ROMKAN_TABLE("DA",    "だ"),
    ROMKAN_TABLE("DI",    "ぢ"),
    ROMKAN_TABLE("DU",    "づ"),
    ROMKAN_TABLE("DE",    "で"),
    ROMKAN_TABLE("DO",    "ど"),
    ROMKAN_TABLE("DYA",    "ぢゃ"),
    ROMKAN_TABLE("DYI",    "ぢぃ"),
    ROMKAN_TABLE("DYU",    "ぢゅ"),
    ROMKAN_TABLE("DYE",    "ぢぇ"),
    ROMKAN_TABLE("DYO",    "ぢょ"),
    ROMKAN_TABLE("DHA",    "でゃ"),
    ROMKAN_TABLE("DHI",    "でぃ"),
    ROMKAN_TABLE("DHU",    "でゅ"),
    ROMKAN_TABLE("DHE",    "でぇ"),
    ROMKAN_TABLE("DHO",    "でょ"),
    ROMKAN_TABLE("DWA",    "どぁ"),
    ROMKAN_TABLE("DWI",    "どぃ"),
    ROMKAN_TABLE("DWU",    "どぅ"),
    ROMKAN_TABLE("DWE",    "どぇ"),
    ROMKAN_TABLE("DWO",    "どぉ"),
    ROMKAN_TABLE("BA",    "ば"),
    ROMKAN_TABLE("BI",    "び"),
    ROMKAN_TABLE("BU",    "ぶ"),
    ROMKAN_TABLE("BE",    "べ"),
    ROMKAN_TABLE("BO",    "ぼ"),
    ROMKAN_TABLE("BYA",    "びゃ"),
    ROMKAN_TABLE("BYI",    "びぃ"),
    ROMKAN_TABLE("BYU",    "びゅ"),
    ROMKAN_TABLE("BYE",    "びぇ"),
    ROMKAN_TABLE("BYO",    "びょ"),
    ROMKAN_TABLE("PA",    "ぱ"),
    ROMKAN_TABLE("PI",    "ぴ"),
    ROMKAN_TABLE("PU",    "ぷ"),
    ROMKAN_TABLE("PE",    "ぺ"),
    ROMKAN_TABLE("PO",    "ぽ"),
    ROMKAN_TABLE("PYA",    "ぴゃ"),
    ROMKAN_TABLE("PYI",    "ぴぃ"),
    ROMKAN_TABLE("PYU",    "ぴゅ"),
    ROMKAN_TABLE("PYE",    "ぴぇ"),
    ROMKAN_TABLE("PYO",    "ぴょ"),
    ROMKAN_TABLE("VA",    "ヴぁ"),
    ROMKAN_TABLE("VI",    "ヴぃ"),
    ROMKAN_TABLE("VU",    "ヴ"),
    ROMKAN_TABLE("VE",    "ヴぇ"),
    ROMKAN_TABLE("VO",    "ヴぉ"),
    ROMKAN_TABLE("VYA",    "ヴゃ"),
    ROMKAN_TABLE("VYI",    "ヴぃ"),
    ROMKAN_TABLE("VYU",    "ヴゅ"),
    ROMKAN_TABLE("VYE",    "ヴぇ"),
    ROMKAN_TABLE("VYO",    "ヴょ"),
    ROMKAN_TABLE("QA",    "くぁ"),
    ROMKAN_TABLE("QI",    "くぃ"),
    ROMKAN_TABLE("QU",    "く"),
    ROMKAN_TABLE("QE",    "くぇ"),
    ROMKAN_TABLE("QO",    "くぉ"),
    ROMKAN_TABLE("QWA",    "くぁ"),
    ROMKAN_TABLE("QWI",    "くぃ"),
    ROMKAN_TABLE("QWU",    "くぅ"),
    ROMKAN_TABLE("QWE",    "くぇ"),
    ROMKAN_TABLE("QWO",    "くぉ"),
    ROMKAN_TABLE("QYA",    "くゃ"),
    ROMKAN_TABLE("QYI",    "くぃ"),
    ROMKAN_TABLE("QYU",    "くゅ"),
    ROMKAN_TABLE("QYE",    "くぇ"),
    ROMKAN_TABLE("QYO",    "くょ"),
    // ROMKAN_TABLE("N",    "ん"),
    ROMKAN_TABLE("NN",    "ん"),
    ROMKAN_TABLE("XN",    "ん"),
    ROMKAN_TABLE("-",    "ー"),
    ROMKAN_TABLE(",    ","、"),
    ROMKAN_TABLE(".",    "。"),
    ROMKAN_TABLE("/",    "・"),
    ROMKAN_TABLE("[",    "「"),
    ROMKAN_TABLE("]",    "」"),
    ROMKAN_TABLE("N'",    "ん"),
    ROMKAN_TABLE("XA",    "ぁ"),
    ROMKAN_TABLE("XI",    "ぃ"),
    ROMKAN_TABLE("XU",    "ぅ"),
    ROMKAN_TABLE("XE",    "ぇ"),
    ROMKAN_TABLE("XO",    "ぉ"),
    ROMKAN_TABLE("XYA",    "ゃ"),
    ROMKAN_TABLE("XYI",    "ぃ"),
    ROMKAN_TABLE("XYU",    "ゅ"),
    ROMKAN_TABLE("XYE",    "ぇ"),
    ROMKAN_TABLE("XYO",    "ょ"),
    ROMKAN_TABLE("XTU",    "っ"),
    ROMKAN_TABLE("LA",    "ぁ"),
    ROMKAN_TABLE("LI",    "ぃ"),
    ROMKAN_TABLE("LU",    "ぅ"),
    ROMKAN_TABLE("LE",    "ぇ"),
    ROMKAN_TABLE("LO",    "ぉ"),
    ROMKAN_TABLE("LYA",    "ゃ"),
    ROMKAN_TABLE("LYI",    "ぃ"),
    ROMKAN_TABLE("LYU",    "ゅ"),
    ROMKAN_TABLE("LYE",    "ぇ"),
    ROMKAN_TABLE("LYO",    "ょ"),
    ROMKAN_TABLE("LTU",    "っ"),

    ROMKAN_TABLE("1",    "１"),
    ROMKAN_TABLE("2",    "２"),
    ROMKAN_TABLE("3",    "３"),
    ROMKAN_TABLE("4",    "４"),
    ROMKAN_TABLE("5",    "５"),
    ROMKAN_TABLE("6",    "６"),
    ROMKAN_TABLE("7",    "７"),
    ROMKAN_TABLE("8",    "８"),
    ROMKAN_TABLE("9",    "９"),
    ROMKAN_TABLE("0",    "０"),

    ROMKAN_TABLE("!",    "！"),
    ROMKAN_TABLE("\"",    "”"),
    ROMKAN_TABLE("#",    "＃"),
    ROMKAN_TABLE("$",    "＄"),
    ROMKAN_TABLE("&",    "＆"),
    ROMKAN_TABLE("'",    "’"),
    ROMKAN_TABLE("(",    "（"),
    ROMKAN_TABLE(")",    "）"),
    ROMKAN_TABLE("-",    "ー"),
    ROMKAN_TABLE("~",    "～"),
    ROMKAN_TABLE("|",    "｜"),
    ROMKAN_TABLE("[",    "「"),
    ROMKAN_TABLE("]",    "」"),
    ROMKAN_TABLE("{",    "｛"),
    ROMKAN_TABLE("}",    "｝"),
    ROMKAN_TABLE("<",    "＜"),
    ROMKAN_TABLE(">",    "＞"),
    ROMKAN_TABLE("?",    "？"),
    ROMKAN_TABLE("+",    "＋"),
    ROMKAN_TABLE("*",    "＊"),
    ROMKAN_TABLE("`",    "‘"),
    ROMKAN_TABLE("-",    "－"),
    ROMKAN_TABLE("\\",    "￥"),
    ROMKAN_TABLE("^",    "＾"),
    ROMKAN_TABLE(",",    "、"),
    ROMKAN_TABLE(".",    "。"),
    ROMKAN_TABLE("/",    "・"),
    ROMKAN_TABLE(":",    "："),
    ROMKAN_TABLE(";",    "；"),
    ROMKAN_TABLE("@",    "＠"),
    ROMKAN_TABLE("_",    "＠"),
};

char CIWnnLanguage_JP::m_szFont[] = DEF_FONT_JP;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_JP::CIWnnLanguage_JP()
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_JP_FULL;
	m_LangMode      = LANGID_JP;
	m_LangText      = _T("日本語 フルキー");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("英数ｶﾅ");
	m_SoftKeyRB     = _T("Correct");

	m_KeyMap  =  _T("1234567890QWERTYUIOPASDFGHJKL||ZXCVBNM.|||@|  |/,|||||");
	m_KeyMapA = _T("!\"#$%&'()-QWERTYUIOPASDFGHJKL||ZXCVBNM||||||  |？||||||");
	m_KeyMapS = _T("!\"#$%&'()-QWERTYUIOPASDFGHJKL||ZXCVBNM||||||  |？||||||");

	m_DlgButtonIndex = -1;

	m_BytesPerLetter = 2;

	m_CandidateListLength = 30;

	LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_JP::~CIWnnLanguage_JP()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_JP::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_JA);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = WFC_OPTION_RENBUN;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_COMPOUND_WORD|NJ_OPT_COMPOUND_UNIQ_LEARN;

    dic_set_option.limit_renbun_cand_flg = WFC_LIMIT_RENBUN_CANDIDATE_ON;
    memcpy(dic_set_option.limit_renbun_cand_set, wfc_limit_renbun_cand_set_tbl, (sizeof(WFC_LIMIT_RENBUN_CAND_SET) * 3));

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET *)charset_table_jp_full, CHARSET_TABLE_JP_FULL_CNT, NULL, 0, NULL, 0);

    wfc_set_correct_option(pWfcClass, m_Lang, NJ_DEFAULT_CORRECT_STRENGTH, NJ_DEFAULT_CORRECT_DIFF_LIMIT,
                           NJ_DEFAULT_CORRECT_COST, NJ_DEFAULT_CORRECT_COST, NJ_DEFAULT_CORRECT_COST,
                           (NJ_CORRECT_REPLACE_COSTSET*)&replace_costset_jp_full);

    wfc_set_giji_table(pWfcClass, m_Lang, (NJ_GIJISET*)&giji_predict_jp_full,
                                          (NJ_GIJISET*)&giji_convert_jp_full,
                                          (NJ_GIJISET*)&giji_eisukana_jp_full);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_JP::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_JPFULL);
	m_BitmapA.LoadBitmap(IDB_BMP_JPFULL_A);
	m_BitmapS.LoadBitmap(IDB_BMP_JPFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_JP::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
{
	if(isShift) {
		pStBitmap->SetBitmap((HBITMAP)m_BitmapS);
	}
	else if (isAlt) {
		pStBitmap->SetBitmap((HBITMAP)m_BitmapA);
	}
	else {
		pStBitmap->SetBitmap((HBITMAP)m_Bitmap);
	}
	m_RenewAllDisp   = TRUE;
}


/**
 * @brief CHARFORMAT構築処理
 */
void CIWnnLanguage_JP::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = SHIFTJIS_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_JP::m_szFont, (int)strlen(CIWnnLanguage_JP::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief ボタンリリース処理
 * @param UINT       nFlags
 * @param CPoint     point
 * @param BOOL&      isShift
 * @param BOOL&      isAlt
 * @param int&       yomiIndex
 * @param CString&   fixedString
 * @param CString&   selectingString
 * @param CString&   convertedString
 * @param CString&   yomiFixedString
 * @param CString&   yomiUnspecifiedString
 * @param int&       selectingStringLength
 * @param int&       selectingYomiLength
 * @param int&       processMode
 * @return void
 */
WCHAR CIWnnLanguage_JP::_CharacterKey(WFC_UINT8* pWfcClass,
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
				int&       processMode)
{
	WCHAR    aLetter  = 0x0000;

	if (isShift) {
		aLetter = m_KeyMapS[m_DlgButtonIndex];
	} else if (isAlt) {
		aLetter = m_KeyMapA[m_DlgButtonIndex];
	} else {
		aLetter = m_KeyMap[m_DlgButtonIndex];
	}

	if (aLetter == IWNNS_IGNORE_CHAR) {
		aLetter = 0x0000;
	} else {
		yomiUnspecifiedString += aLetter;
		// 読み確定処理
		int ret = _ConvertRomeToKana(yomiUnspecifiedString, convertedString);
		if( (isShift == TRUE)
		 || (isAlt   == TRUE)) {
			isShift = FALSE;
			isAlt   = FALSE;
			SetBitmap(isShift, isAlt, pStBitmap);
		}
	}

	return aLetter;
}

/**
 * @brief Miscキー入力処理
 * @param UINT       nFlags
 * @param CPoint     point
 * @param BOOL&      isShift
 * @param BOOL&      isAlt
 * @param int&       yomiIndex
 * @param CString&   fixedString
 * @param CString&   selectingString
 * @param CString&   convertedString
 * @param CString&   yomiFixedString
 * @param CString&   yomiUnspecifiedString
 * @param int&       selectingStringLength
 * @param int&       selectingYomiLength
 * @param int&       processMode
 * @return void
 */
void CIWnnLanguage_JP::_MiscKey(WFC_UINT8* pWfcClass,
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
				int&       processMode)
{

	int    buttonIndex = _GetMiscKey(m_DlgButtonIndex);

	// それ以外のキー
	switch (buttonIndex) {
	case IWWNS_DLGBTN_MAIL    :
	case IWWNS_DLGBTN_SOFT_L1 :

		if (((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_PREDICTION)
		     || ((processMode & ~IWNNS_PROMODE_CORRECT_PREDICTION) == IWNNS_PROMODE_PREDICTION)){
			/* 予測モード → 変換モードへ遷移 */
			processMode            = IWNNS_PROMODE_CONVERSION;
			m_IsCandidateSelecting = FALSE;
			m_CandidateListIndex   = 0;
			m_RenewModeDisp        = TRUE;
			m_SoftKeyRT            = _T("");
			m_SoftKeyRB            = _T("");
			m_YomiHunHunString.Empty();

		}
		else if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_CONVERSION) {
			/* 変換モード → 予測モードへ遷移 */
			processMode            = IWNNS_PROMODE_PREDICTION;
			m_RenewModeDisp        = TRUE;
			m_SoftKeyRT            = _T("英数ｶﾅ");
			m_SoftKeyRB            = _T("Correct");

		}
		else {
			/* 英数カナモードでは、無効キー扱い */
			break;
		}
		// ボタンの描画は後で

		// 全読みで候補取得
		GetCandidates(pWfcClass,
				yomiFixedString,
				0,
				selectingYomiLength,
				selectingString,
				convertedString,
				0,
				NJ_MAX_LEN,
				processMode);
		break;

	case IWWNS_DLGBTN_ANY     :
	case IWWNS_DLGBTN_SOFT_R1 :
		/* 英数カナモードは予測モードの時のみ実行する。 */
		if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_PREDICTION) {
			processMode |= IWNNS_PROMODE_EISUKANA;
			m_IsCandidateSelecting = FALSE;
			m_CandidateListIndex = 0;
			m_RenewModeDisp = TRUE;
			m_YomiHunHunString.Empty();

			GetCandidates(pWfcClass,
					yomiFixedString,
					0,
					selectingYomiLength,
					selectingString,
					convertedString,
					0,
					NJ_MAX_LEN,
					processMode);
		}
        break;

	default :
		CIWnnLanguage::_MiscKey(pWfcClass,
			pStBitmap,
			isShift,
			isAlt,
			yomiIndex,
			pCandEdit,
			fixedString,
			selectingString,
			convertedString,
			yomiFixedString,
			yomiUnspecifiedString,
			selectingStringLength,
			selectingYomiLength,
			processMode);
		break;
	}
}

/*:::DOC_START
 *
 *  Function Name   :   ConvertRomeToKana
 *  Description     :   ローマ字かな変換
 *                          ※ 本処理は、変換結果の文字コードがUNICODEで
 *                          ※ あることを前提とした処理である。
 *
 *  Parameter       :
 *      string      :   変換対象文字列(読み確定して消費後の対象を格納)
 *      convert     :   変換結果文字列格納エリア
 *
 *  Return Value    :    0 : 正常
 *                      -1 : 変換結果文字列格納エリア サイズ不足
 *
 *:::DOC_END
 */
int CIWnnLanguage_JP::_ConvertRomeToKana(CString& yomiString, CString& yomiFix)
{
    int rIdx;
    size_t yomiLen;
    int romkanSize;
    BOOL kanaAllMatch = FALSE;
    BOOL kanaPartMatch = FALSE;
    BOOL kana1stMatch = FALSE;
    // char yomiUpper[MWNN_ROMKAN_MAX_ROME];   // <- romkan.h
    CString yomiUpper;

    romkanSize = sizeof(romkan_table) / sizeof(ROMKAN_TABLE);
    // romkanSize = 270;
    yomiLen = yomiString.GetLength();

    // 全て大文字で比較
#if 0
    memset(yomiUpper, 0x0, sizeof(yomiUpper));
    strncpy(yomiUpper, yomiString, yomiLen);
    StrUpper(yomiUpper);
#endif
    yomiUpper = yomiString;

    for (rIdx = 0; rIdx < romkanSize; rIdx++) {
        size_t romeLen;
        romeLen = romkan_table[rIdx].rome.GetLength();
        if (romeLen == yomiLen) {
            // 長さ一致の場合

            // ローマ字かな変換テーブルより一致するものを探す
            if (wcsncmp(romkan_table[rIdx].rome, yomiUpper, yomiLen) == 0) {
                // 完全一致するパターン発見
                kanaAllMatch = TRUE;
                break;
            } // else do nothing

        } else if (romeLen > yomiLen) {
            // 部分一致しているか
            // ローマ字かな変換テーブルより一致するものを探す
            if (wcsncmp(romkan_table[rIdx].rome, yomiUpper, yomiLen) == 0) {
                // 部分一致するパターン発見
                kanaPartMatch = TRUE;
            } else if (romkan_table[rIdx].rome[0] == yomiUpper[0]) {
                // 先頭一致するパターン発見
                kana1stMatch = TRUE;
            } // else do nothing

        } // else do nothing
    }

    if (kanaAllMatch) {
        // yomiStringを消化して、yomiFixに設定する
        yomiFix    += romkan_table[rIdx].kana;
        yomiString  = _T("");

    } else {
        // yomiが長さ2で
        if (yomiLen == 2) {
            // 同じ文字なら"っ"
            // 最初が"N"なら"ん"
            // ("NN"は既に処理(消化)されている)
            // ("NY"などは部分一致のため"ん"にしない)

            // yomiStringを1文字消化して、yomiFixに設定する
            if ((yomiUpper[0] == yomiUpper[1]) && kana1stMatch) {
                // 先頭一致していれば”っ”
                // すなわち数字や記号は放置
                yomiFix   += _T("っ");
                yomiString = yomiString.Right(1);  // 1 = 2-1

            } else if ((yomiUpper[0] == 'N') && !kanaPartMatch) {
                // NK(A)など(部分一致していない場合)
                yomiFix   += _T("ん");
                yomiString = yomiString.Right(1);  // 1 = 2-1

            } // else do nothing
        } // else do nothing
    }

	return 0;
}

/**
 * @brief 予測変換オプション追加設定関数
 */
void CIWnnLanguage_JP::AddPredictionOption(WFC_CONVERSION_OPTION *conv_option)
{
    /* 助詞補完予測・不自然な変換抑制 有効 */
    conv_option->option_mode |= NJ_PARTICLE_COMPLEMENT_YOSOKU_ON | NJ_CONTROL_CONV_ON;

    /* カタカナ候補表示指定位置 */
    conv_option->katakana_order_pos = 5;

    /* 予測候補表示順変更 有効 */
    conv_option->prediction_cand_order_flg = WFC_PRED_CAND_ORDER_ON;

    return;
}
