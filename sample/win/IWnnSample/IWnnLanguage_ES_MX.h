/**
 * @file IWnnLanguage_ES_MX.h
 */
#ifndef _IWNNLANGUAGE_ES_MX_H_
#define _IWNNLANGUAGE_ES_MX_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"

/**
 * @brief スペイン語(メキシコ) Fullキーボードクラス
 */
class CIWnnLanguage_ES_MX : public CIWnnLanguage {
public:
    static BOOL m_ToggleSetting;

    static char m_szFont[FONTNAMELEN];

    CIWnnLanguage_ES_MX();

    virtual ~CIWnnLanguage_ES_MX();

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
    virtual BOOL _IsToggleON();

private:

};

#endif /* _IWNNLANGUAGE_ES_MX_H_ */
