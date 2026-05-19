/**
 * @file IWnnLanguage_KO_ten.h
 */
#ifndef _IWNNLANGUAGE_KO_TEN_H_
#define _IWNNLANGUAGE_KO_TEN_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <afxtempl.h>
#include <afxcoll.h>


#include "IWnnLanguage.h"
#include "IWnnLanguage__ten.h"


/**
 * @brief ハングル語 Tenキーボードクラス
 */
class CIWnnLanguage_KO_ten : public CIWnnLanguage__ten
{
public:
	static char  m_szFont[FONTNAMELEN];

	CIWnnLanguage_KO_ten();

	virtual ~CIWnnLanguage_KO_ten();

	virtual void LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat);

	virtual void LoadBitmap();

	virtual void SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap);

	virtual void BuildCharFormat(CHARFORMAT& charFormat);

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
		return FALSE;
	}

protected:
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

private:

};


#endif /* _IWNNLANGUAGE_KO_TEN_H_ */
