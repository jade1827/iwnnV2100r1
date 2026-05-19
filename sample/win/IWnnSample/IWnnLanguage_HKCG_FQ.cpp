// @file IWnnLanguage_HKCG_FQ.cpp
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
#include "IWnnLanguage_HKCG_FQ.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

const unsigned short CIWnnLanguage_HKCG_FQ::m_KeyMap[] = {
	0x0031, // 0
	0x0032, // 1
	0x0033, // 2
	0x0034, // 3
	0x0035, // 4
	0x0036, // 5
	0x0037, // 6
	0x0038, // 7
	0x0039, // 8
	0x0030, // 9
	0x624B, // 10
	0x7530,
	0x6C34,
	0x53E3,
	0x5EFF,
	0x535C,
	0x5C71,
	0x6208,
	0x4EBA,
	0x5FC3,
	0x65E5, // 20
	0x5C38,
	0x6728,
	0x706B,
	0x571F,
	0x7AF9,
	0x5341,
	0x5927,
	0x4E2D,
	0x0000,
	0x0000, // 30
	0x005A,
	0x96E3,
	0x91D1,
	0x5973,
	0x6708,
	0x5F13,
	0x4E00,
	0x0000,
	0x0000,
	0x0000, // 40
	0x0000,
	0x0000,
	0x0000,
	0x0000,
	0x0000,
	0x0000,
	0x0000,
	0x003F,
};

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_HKCG_FQ::CIWnnLanguage_HKCG_FQ()
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_HK_CGFULL_Q;
	m_LangMode      = LANGID_HK;
	m_LangText      = _T("中国語(広東語)(繁体字)(Cangjie) Full Key Quick");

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
CIWnnLanguage_HKCG_FQ::~CIWnnLanguage_HKCG_FQ()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_HKCG_FQ::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_ZH_HK_CG_Q);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = WFC_OPTION_RENBUN;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_COMPOUND_WORD;
	dic_set_option.input_type   = WFC_INPUT_TYPE_QUICK;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_HKCG_FQ::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_HKCGFULL);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_HKCG_FQ::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
{
	pStBitmap->SetBitmap((HBITMAP)m_Bitmap);

	m_RenewAllDisp   = TRUE;
}


/**
 * @brief CHARFORMAT構築処理
 */
void CIWnnLanguage_HKCG_FQ::BuildCharFormat(CHARFORMAT& charFormat)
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
WCHAR CIWnnLanguage_HKCG_FQ::_CharacterKey(WFC_UINT8* pWfcClass,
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

