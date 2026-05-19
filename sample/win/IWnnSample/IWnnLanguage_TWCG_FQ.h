/**
 * @file CIWnnLanguage_TWCG_FQ.h
 */
#ifndef _IWNNLANGUAGE_TWCG_FQ_H_
#define _IWNNLANGUAGE_TWCG_FQ_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief TW(繁体字) Cangjie入力 Fullキーボードクラス
 */
class CIWnnLanguage_TWCG_FQ : public CIWnnLanguage
{
public:
	CIWnnLanguage_TWCG_FQ();

	virtual ~CIWnnLanguage_TWCG_FQ();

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
	const static unsigned short m_KeyMap[];

};


#endif /* _IWNNLANGUAGE_TWCG_FQ_H_ */
