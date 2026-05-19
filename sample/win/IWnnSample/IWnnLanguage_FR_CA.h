/**
 * @file IWnnLanguage_FR_CA.h
 */
#ifndef _IWNNLANGUAGE_FR_CA_H_
#define _IWNNLANGUAGE_FR_CA_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief カナダフランス語(ケベック語) Fullキーボードクラス
 */
class CIWnnLanguage_FR_CA : public CIWnnLanguage
{
public:
	static      BOOL    m_ToggleSetting;

	static char m_szFont[FONTNAMELEN];

	CIWnnLanguage_FR_CA();

	virtual ~CIWnnLanguage_FR_CA();

	/**
	 * @brief 辞書ロード処理
	 */
	virtual void LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat);

	/**
	 * @brief ビットマップリソース読み込み処理
	 */
	virtual void LoadBitmap();

	/**
	 * @brief 背景画像設定処理
	 */
	virtual void SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap);

	/**
	 * @brief CHARFORMAT構築処理
	 */
	virtual void BuildCharFormat(CHARFORMAT& charFormat);

protected:

	/**
	 * @brief インデックス => 制御キーコード変換処理
	 */
	virtual int _IndexToKeycode(int index) {
		switch(index) {
			case 39:
				index = IDX_DELKEY;
				break;
		}
		return index;
	}

	virtual BOOL _IsToggleON();

private:

};


#endif /* _IWNNLANGUAGE_FR_CA_H_ */
