// @file IWnnLanguage_KO.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_KO.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

const unsigned short CIWnnLanguage_KO::m_KeyMap[] = {
	0x0031, 0x0032, 0x0033, 0x0034, 0x0035,
	0x0036, 0x0037, 0x0038, 0x0039, 0x0030,
	0x3142, // 10
	0x3148,
	0x3137,
	0x3131,
	0x3145,
	0x315B,
	0x3155,
	0x3151,
	0x3150,
	0x3154,
	0x3141, // 20
	0x3134,
	0x3147,
	0x3139,
	0x314E,
	0x3157,
	0x3153,
	0x314F,
	0x3163,
	0x0000, // 29
	0x0000, // 30
	0x314B,
	0x314C,
	0x314A,
	0x314D,
	0x3160,
	0x315C,
	0x3161,
	0x002C,
	0x002E,
	0x0000, //40
	0x0000,
	0x0000,
	0x0000,
	0x0020,
	0x0020,
	0x0000,
	0x003F,
	0x0027,
	0x0000
};

const unsigned short CIWnnLanguage_KO::m_KeyMapS[] = {
	0x0021, 0x0040, 0x0023, 0x0024, 0x0025,
	0x005E, 0x0026, 0x002A, 0x0028, 0x0029,
	0x3143, // 10
	0x3149, // 11
	0x3138, // 12
	0x3132, // 13
	0x3146, // 14
	0x0000, // 15
	0x0000, // 16
	0x0000, // 17
	0x3152, // 18
	0x3156, // 19
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000,  // 20-29
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x002D, 0x005F,  // 30-39
	0x0000, 0x0000, 0x0000, 0x0020, 0x0020,
	0x0000, 0x0000, 0x0000, 0x003B, 0x0000   // 40-49
};

const unsigned short CIWnnLanguage_KO::m_KeyMapA[] = {
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x3143, // 10
	0x3149, // 11
	0x3138, // 12
	0x3132, // 13
	0x3146, // 14
	0x0000, // 15
	0x0000, // 16
	0x0000, // 17
	0x3152, // 18
	0x3156, // 19
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000,  // 20-29
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x002D, 0x005F,  // 30-39
	0x0000, 0x0000, 0x0000, 0x0020, 0x0020,
	0x0000, 0x0000, 0x0000, 0x003B, 0x0000   // 40-49
};


char CIWnnLanguage_KO::m_szFont[] = DEF_FONT_KO;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_KO::CIWnnLanguage_KO()
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_KO_FULL;
	m_LangMode      = LANGID_KO;
	m_LangText      = _T("韓国語 Full Key");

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
CIWnnLanguage_KO::~CIWnnLanguage_KO()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_KO::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_KO);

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
void CIWnnLanguage_KO::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_KOFULL);
	m_BitmapA.LoadBitmap(IDB_BMP_KOFULL_A);
	m_BitmapS.LoadBitmap(IDB_BMP_KOFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_KO::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_KO::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = HANGEUL_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_KO::m_szFont, (int)strlen(CIWnnLanguage_KO::m_szFont),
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
WCHAR CIWnnLanguage_KO::_CharacterKey(WFC_UINT8* pWfcClass,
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
		isShift = FALSE;
		isAlt   = FALSE;
		SetBitmap(isShift, isAlt, pStBitmap);
	}
	else if (isAlt) {
		aLetter = m_KeyMapA[m_DlgButtonIndex];
		isShift = FALSE;
		isAlt   = FALSE;
		SetBitmap(isShift, isAlt, pStBitmap);
	} else {
		aLetter = m_KeyMap[m_DlgButtonIndex];
	}

	if (aLetter != 0x0000) {
		convertedString += aLetter;

		if( (aLetter == 0x0020)
		 && (processMode == IWNNS_PROMODE_PREDICTION)) {
			/*
			 * PREDICTIONモードで入力文字がスペースの場合
			 */
			FixString(pWfcClass,
					fixedString,
					selectingString,
					convertedString,
					yomiFixedString,
					yomiUnspecifiedString,
					selectingYomiLength,
					processMode);
			_TrimAutoSpace(fixedString);
		}
		else if(_IsPunct(aLetter) == TRUE) {
			selectingString     += convertedString;
			selectingYomiLength  = selectingString.GetLength();
			yomiFixedString      = selectingString;
			convertedString.Empty();

			_TrimAutoSpace(fixedString);
			FixString(pWfcClass,
					fixedString,
					selectingString,
					convertedString,
					yomiFixedString,
					yomiUnspecifiedString,
					selectingYomiLength,
					processMode);

		}
		else {
			_ResetAutoSpace();
		}
	}

	return aLetter;
}

