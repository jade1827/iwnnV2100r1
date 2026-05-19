/**
 * @file IWnnLanguage_TWB.h
 */
#ifndef _IWNNLANGUAGE_TWB_H_
#define _IWNNLANGUAGE_TWB_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief TW(繁体字) Bopomofo入力 Fullキーボードクラス
 */
class CIWnnLanguage_TWB : public CIWnnLanguage
{
public:
	CIWnnLanguage_TWB();

	virtual ~CIWnnLanguage_TWB();

	virtual void LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat);

	virtual void LoadBitmap();

	virtual void SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap);

	virtual void BuildCharFormat(CHARFORMAT& charFormat);

	virtual void  GetCandidates(WFC_UINT8*   pWfcClass,
			CString   yomi,
			int       delimIdx,
			int&      yomiLen,
			CString&  selStr,
			CString&  convStr,
			int       stroke_min,
			int       stroke_max,
			int       processMode);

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
	const static unsigned short m_KeyMapS[];

};

static const WFC_UINT8 tone_char_twb[WFC_TONE_CHAR_LIST_SIZE][WFC_UTF16_CHAR_SIZE] = {
    {0x02, 0xD9},
    {0x00, 0xAF},
    {0x02, 0xCA},
    {0x02, 0xC7},
    {0x02, 0xCB},
    {0x00, 0x35},
    {0x00, 0x36}
};

#endif /* _IWNNLANGUAGE_TWB_H_ */
