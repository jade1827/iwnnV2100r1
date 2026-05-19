/**
 * @file IWnnLanguage_KO.h
 */
#ifndef _IWNNLANGUAGE_KO_H_
#define _IWNNLANGUAGE_KO_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief ハングル語 Fullキーボードクラス
 */
class CIWnnLanguage_KO : public CIWnnLanguage
{
public:
	static char  m_szFont[FONTNAMELEN];

	CIWnnLanguage_KO();

	virtual ~CIWnnLanguage_KO();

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
	const static unsigned short m_KeyMap[];  /* キーマップ        */
	const static unsigned short m_KeyMapA[]; /* キーマップ(Alt)   */
	const static unsigned short m_KeyMapS[]; /* キーマップ(Shift) */

};


#endif /* _IWNNLANGUAGE_KO_H_ */
