// @file IWnnLanguage_S_ten.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnLanguage_S_ten.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_S_ten::CIWnnLanguage_S_ten()
	: CIWnnLanguage__ten()
{
	m_Lang          = LANG_TYPE_EN_US_10S;
	m_LangMode      = LANGID_EN;
	m_LangText      = _T("Language Base 10 Key Single");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");

	m_KeyMap.SetSize(1);
	m_KeyMap[0]     = _T("123456789*0|");

	m_BytesPerLetter = 1;
	m_CandidateListLength = 30;

}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_S_ten::~CIWnnLanguage_S_ten()
{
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
WCHAR CIWnnLanguage_S_ten::_CharacterKey(WFC_UINT8* pWfcClass,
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
	WCHAR    aLetter  = m_KeyMap[0][m_DlgButtonIndex];

	if (0 == m_DlgButtonIndex){ // 1キー
		// 1キーですでに入力がある場合、'にする
		if (yomiFixedString.GetLength() > 0) {
			aLetter = '\'';
		}
	}

	if (aLetter == IWNNS_IGNORE_CHAR) {
		if ((yomiFixedString.GetLength() == 0) && 
			(11 == m_DlgButtonIndex)) {
			// 未入力のときだけスペース
			convertedString += " ";
		}
		else {
			aLetter = 0x0000;
		}
	}
	else {
#ifndef IWNN_SAMPLE_ENV_VC2005
		CString eLetter(aLetter);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
		CString eLetter;
		eLetter.Insert(0, aLetter);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
		convertedString += eLetter;
	}

	return aLetter;
}

