/**
 * @file IWnnLanguage_ID.h
 */
#ifndef _IWNNLANGUAGE_ID_H_
#define _IWNNLANGUAGE_ID_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief インドネシア語 Fullキーボードクラス
 */
class CIWnnLanguage_ID : public CIWnnLanguage
{
public:
    static char  m_szFont[FONTNAMELEN];

    CIWnnLanguage_ID();

    virtual ~CIWnnLanguage_ID();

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

};

#endif /* _IWNNLANGUAGE_ID_H_ */
