/**
 * @file IWnnLanguage_GD.h
 */
#ifndef _IWNNLANGUAGE_GD_H_
#define _IWNNLANGUAGE_GD_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief GD(広東語)(簡体字) Fullキーボードクラス
 */
class CIWnnLanguage_GD : public CIWnnLanguage
{
public:
	static char  m_szFont[FONTNAMELEN];

	CIWnnLanguage_GD();

	virtual ~CIWnnLanguage_GD();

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

};

static const WFC_UINT8 tone_char_gd[WFC_TONE_CHAR_LIST_SIZE][WFC_UTF16_CHAR_SIZE] = {
    {0x00, 0x30},
    {0x00, 0x31},
    {0x00, 0x32},
    {0x00, 0x33},
    {0x00, 0x34},
    {0x00, 0x35},
    {0x00, 0x36}
};

#endif /* _IWNNLANGUAGE_GD_H_ */
