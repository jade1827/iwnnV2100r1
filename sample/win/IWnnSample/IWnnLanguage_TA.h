/**
 * @file IWnnLanguage_TA.h
 */
#ifndef _IWNNLANGUAGE_TA_H_
#define _IWNNLANGUAGE_TA_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"

/**
 * @brief タミル語 Fullキーボードクラス
 */
class CIWnnLanguage_TA : public CIWnnLanguage {
public:
    static BOOL m_ToggleSetting;
    static BOOL m_ToggleFlg;

    static char m_szFont[FONTNAMELEN];

    CIWnnLanguage_TA();

    virtual ~CIWnnLanguage_TA();

    /**
     * @brief 辞書ロード処理
     */
    virtual void LoadDic(WFC_UINT8 *pWlfClass, CHARFORMAT &charFormat);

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

private:

};

#endif /* _IWNNLANGUAGE_TA_H_ */
