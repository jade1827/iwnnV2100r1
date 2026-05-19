/**
 * @file IWnnLanguage_MS.h
 */
#ifndef _IWNNLANGUAGE_MS_H_
#define _IWNNLANGUAGE_MS_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"

/**
 * @brief マレーシア語 Fullキーボードクラス
 */
class CIWnnLanguage_MS : public CIWnnLanguage {
public:
    static BOOL m_ToggleSetting;
    static char m_szFont[FONTNAMELEN];

    CIWnnLanguage_MS();

    virtual ~CIWnnLanguage_MS();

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

#endif /* _IWNNLANGUAGE_MS_H_ */
