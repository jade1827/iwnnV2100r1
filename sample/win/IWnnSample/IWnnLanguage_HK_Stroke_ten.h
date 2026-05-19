/**
 * @file IWnnLanguage_HK_Stroke_ten.h
 */
#ifndef _IWNNLANGUAGE_HK_Stroke_TEN_H_
#define _IWNNLANGUAGE_HK_Stroke_TEN_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage__ten.h"


/**
 * @brief HK(広東語)(繁体字) 筆画入力 Tenキーボードクラス
 */
class CIWnnLanguage_HK_Stroke_ten : public CIWnnLanguage__ten
{
public:
	CIWnnLanguage_HK_Stroke_ten();

	virtual ~CIWnnLanguage_HK_Stroke_ten();

	virtual void LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat);

	virtual void LoadBitmap();

	virtual void SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap);

	virtual void BuildCharFormat(CHARFORMAT& charFormat);

	/**
	 * @brief 候補取得処理
	 */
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
	 * @brief 文字列確定処理
	 */
	virtual int   FixString(WFC_UINT8 *pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingYomiLength,
			int&           processMode);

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

	/**
	 * @brief HKYomi更新処理
	 */
	virtual BOOL RenewHKYomi(CString& hkyomiText);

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
	 * @brief クリアキー押下処理
	 */
	virtual void _ClearKey(WFC_UINT8*  pWfcClass,
				CString&       fixedString,
				CString&       selectingString,
				CString&       convertedString,
				CString&       yomiFixedString,
				CString&       yomiUnspecifiedString,
				int&           selectingStringLength,
				int&           selectingYomiLength,
				int&           processMode);

	/**
	 * @brief スペース自動挿入処理
	 */
	virtual void _InsertAutoSpace(CString& fixedString) {
	}

private:
	CString	m_ChinaCodeToggle;
	CString m_HKYomiString;          // 表示用筆画入力文字列(中国Stroke用)
	BOOL    m_RenewHKYomi;           // 筆画入力文字表示更新

};

#define charset_table_hk_stroke_cnt 5
static const WFC_CHARSET charset_table_hk_stroke[charset_table_hk_stroke_cnt] = {
    {{ 0x00,   0x2A,   0x00,   0x00,   0x00,   0x00   }, { 0x00,   0x31,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00   }},    /*  *  ->  1  */
    {{ 0x00,   0x2A,   0x00,   0x00,   0x00,   0x00   }, { 0x00,   0x32,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00   }},    /*  *  ->  2  */
    {{ 0x00,   0x2A,   0x00,   0x00,   0x00,   0x00   }, { 0x00,   0x33,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00   }},    /*  *  ->  3  */
    {{ 0x00,   0x2A,   0x00,   0x00,   0x00,   0x00   }, { 0x00,   0x34,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00   }},    /*  *  ->  4  */
    {{ 0x00,   0x2A,   0x00,   0x00,   0x00,   0x00   }, { 0x00,   0x35,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00,   0x00   }},    /*  *  ->  5  */
};

#endif /* _IWNNLANGUAGE___TEN_H_ */
