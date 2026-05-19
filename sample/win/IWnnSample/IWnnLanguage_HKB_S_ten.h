/**
 * @file IWnnLanguage_HKB_S_ten.h
 */
#ifndef _IWNNLANGUAGE_HKB_S_TEN_H_
#define _IWNNLANGUAGE_HKB_S_TEN_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage__ten.h"


/**
 * @brief HK(広東語) Bopomofo入力 シングルTenキーボードクラス
 */
class CIWnnLanguage_HKB_S_ten : public CIWnnLanguage__ten
{
public:
	CIWnnLanguage_HKB_S_ten();

	virtual ~CIWnnLanguage_HKB_S_ten();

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

	/**
	 * @brief スペース自動挿入処理
	 */
	virtual void _InsertAutoSpace(CString& fixedString) {
	}

private:

};


#endif /* _IWNNLANGUAGE___TEN_H_ */
