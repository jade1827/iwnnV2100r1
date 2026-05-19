/**
 * @file IWnnLanguage_S_ten.h
 */
#ifndef _IWNNLANGUAGE_S_TEN_H_
#define _IWNNLANGUAGE_S_TEN_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage__ten.h"
#include "IWnnLanguage.h"


/**
 * @brief シングルTenキーボードベースクラス
 */
class CIWnnLanguage_S_ten : public CIWnnLanguage__ten
{
public:
	CIWnnLanguage_S_ten();

	virtual ~CIWnnLanguage_S_ten();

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

protected:

private:

};


#endif /* _IWNNLANGUAGE___TEN_H_ */
