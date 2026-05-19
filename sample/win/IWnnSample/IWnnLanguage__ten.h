/**
 * @file IWnnLanguage__ten.h
 */
#ifndef _IWNNLANGUAGE__TEN_H_
#define _IWNNLANGUAGE__TEN_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


extern const CRect tenkeyArea;

/**
 * @brief 言語TENキーベースクラス
 */
class CIWnnLanguage__ten : public CIWnnLanguage
{
public:

	int             m_ToggleIndex;
	int             m_LastKey;

	CIWnnLanguage__ten();

	virtual ~CIWnnLanguage__ten();

	/**
	 * @brief 辞書ロード処理
	 */
	virtual void LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) = 0;

	/**
	 * @brief ビットマップリソース読み込み処理
	 */
	virtual void LoadBitmap() = 0;

	/**
	 * @brief 背景画像設定処理
	 */
	virtual void SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) = 0;

	/**
	 * @brief CHARFORMAT構築処理
	 */
	virtual void BuildCharFormat(CHARFORMAT& charFormat) = 0;


	virtual void OnLButtonDown(CDialog* pDialog,
				CStatic*   pStBitmap,
				UINT       nFlags,
				CPoint     point);

	virtual int OnKeyUp(UINT  nChar, UINT nRepCnt, UINT nFlags);

	virtual int PreTranslateMessage(MSG* pMsg, CIWnnLanguage* pLang);

	virtual int   FixString(WFC_UINT8 *pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingYomiLength,
			int&           processMode);

protected:

	CStringArray    m_KeyMap;                  // キーマップ

	BOOL            m_LeftClickFlg;             // LEFTキー押下確認フラグ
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

	virtual void _MiscKey(WFC_UINT8* pWfcClass,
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

	virtual void _ClearKey(WFC_UINT8*  pWfcClass,
				CString&       fixedString,
				CString&       selectingString,
				CString&       convertedString,
				CString&       yomiFixedString,
				CString&       yomiUnspecifiedString,
				int&           selectingStringLength,
				int&           selectingYomiLength,
				int&           processMode);

	virtual void  _GetDialogButtonIndex(CPoint  point);

	/**
	 * @brief Miscキーインデックス取得処理
	 * @param int buttonIndex
	 * @return int
	 */
	int   _GetMiscKey(int buttonIndex) {
		return buttonIndex & ~MISCKEY;
	}

private:

};


#endif /* _IWNNLANGUAGE___TEN_H_ */
