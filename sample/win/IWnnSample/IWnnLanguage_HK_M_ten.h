/**
 * @file IWnnLanguage_HK_M_ten.h
 */
#ifndef _IWNNLANGUAGE_HK_M_TEN_H_
#define _IWNNLANGUAGE_HK_M_TEN_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage__ten.h"


/**
 * @brief HK(広東語) マルチTenキーボードクラス
 */
class CIWnnLanguage_HK_M_ten : public CIWnnLanguage__ten
{
public:

	CIWnnLanguage_HK_M_ten();

	virtual ~CIWnnLanguage_HK_M_ten();

	virtual void LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat);

	virtual void LoadBitmap();

	virtual void SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap);

	virtual void BuildCharFormat(CHARFORMAT& charFormat);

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

	/**
	 * @brief スペース自動挿入処理
	 */
	virtual void _InsertAutoSpace(CString& fixedString) {
	}

	/**
	 * @brief 文頭判定判定処理
	 * @param CString   fixedString
	 * @param CString   selectingString
	 * @param CString   yomiUnspecifiedString
	 * @return BOOL
	 */
	virtual BOOL _IsOpeningSentence(CString fixedString,
			CString selectingString,
			CString convertedString,
			CString yomiUnspecifiedString) {
		return FALSE;
	}

private:

};


#endif /* _IWNNLANGUAGE___TEN_H_ */
