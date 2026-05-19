// @file IWnnLanguage_CN_Code.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage.h"
#include "IWnnLanguage_CN.h"
#include "IWnnLanguage_CN_Code.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_CN_Code::CIWnnLanguage_CN_Code()
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_CN_CODE;
	m_LangMode      = LANGID_CN;
	m_LangText      = _T("中国語(簡体字) Code Full Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");

	m_KeyMap        = _T("1234567890||E|||||||A|DF|||||||||C|B|||||||||||||||||||");

	m_DlgButtonIndex = -1;

	m_BytesPerLetter = 2;

	m_CandidateListLength = 30;

	LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_CN_Code::~CIWnnLanguage_CN_Code()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_CN_Code::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_ZH_CN_P);

    /* 言語設定 指定 */
    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_TOP_FREQ;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_CN_Code::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BITMAP10);
	m_BitmapA.LoadBitmap(IDB_BITMAP25);
	m_BitmapS.LoadBitmap(IDB_BITMAP16);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_CN_Code::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_CN_Code::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = GB2312_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_CN::m_szFont, (int)strlen(CIWnnLanguage_CN::m_szFont),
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
WCHAR CIWnnLanguage_CN_Code::_CharacterKey(WFC_UINT8* pWfcClass,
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
	BOOL     preShift = isShift;
	BOOL     preALT   = isAlt;
	WCHAR    aLetter  = 0x0000;

	aLetter = m_KeyMap[m_DlgButtonIndex];
	if (aLetter == IWNNS_IGNORE_CHAR) {
		aLetter = 0x0000;
	} else {
		CString eLetter(aLetter);
		convertedString += eLetter;
		if( (isShift == TRUE)
		 || (isAlt   == TRUE)) {
			isShift = FALSE;
			isAlt   = FALSE;
			SetBitmap(isShift, isAlt, pStBitmap);
		}
	}

	return aLetter;
}

