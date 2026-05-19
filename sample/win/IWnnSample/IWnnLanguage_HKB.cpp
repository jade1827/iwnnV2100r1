// @file IWnnLanguage_HKB.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_HK.h"
#include "IWnnLanguage_HKB.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

const unsigned short CIWnnLanguage_HKB::m_KeyMap[] = {
	0x3105, // 0
	0x3109, // 1
	0x0000, // 2
	0x0000, // 3
	0x3113, // 4
	0x0000, // 5
	0x0000, // 6
	0x311A, // 7
	0x311E, // 8
	0x3122, // 9
	0x3106, // 10
	0x310A,
	0x310D,
	0x3110,
	0x3114,
	0x3117,
	0x3127,
	0x311B,
	0x311F,
	0x3123,
	0x3107, // 20
	0x310B,
	0x310E,
	0x3111,
	0x3115,
	0x3118,
	0x3128,
	0x311C,
	0x3120,
	0x0000,
	0x0000, // 30
	0x3108,
	0x310C,
	0x310F,
	0x3112,
	0x3116,
	0x3119,
	0x3129,
	0x3126,
	0x3124,
	0x0000, // 40
	0x0000,
	0x0000,
	0x0000,
	0x0000,
	0x0000,
	0x311D,
	0x3121,
	0x3125,
};

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_HKB::CIWnnLanguage_HKB()
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_HK_BFULL;
	m_LangMode      = LANGID_HK;
	m_LangText      = _T("中国語(広東語)(繁体字)(Bopomofo) Full Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");

	m_DlgButtonIndex = -1;

	m_BytesPerLetter = 2;

	m_CandidateListLength = 30;

	LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_HKB::~CIWnnLanguage_HKB()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_HKB::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_ZH_TW_B);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_TOP_FREQ;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_HKB::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_HKBOPOMOFOFULL);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_HKB::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
{
	pStBitmap->SetBitmap((HBITMAP)m_Bitmap);

	m_RenewAllDisp   = TRUE;
}


/**
 * @brief CHARFORMAT構築処理
 */
void CIWnnLanguage_HKB::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = CHINESEBIG5_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_HK::m_szFont, (int)strlen(CIWnnLanguage_HK::m_szFont),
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
WCHAR CIWnnLanguage_HKB::_CharacterKey(WFC_UINT8* pWfcClass,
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

	isShift = FALSE;
	isAlt   = FALSE;
	aLetter = m_KeyMap[m_DlgButtonIndex];

	if (aLetter != 0x0000) {
#ifndef IWNN_SAMPLE_ENV_VC2005
		CString bopomofoLetter(aLetter);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
		CString bopomofoLetter;
		bopomofoLetter.Insert(0, aLetter);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
		convertedString += bopomofoLetter;
	}

	return aLetter;
}

