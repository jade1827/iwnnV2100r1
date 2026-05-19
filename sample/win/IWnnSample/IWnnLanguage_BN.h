/**
 * @file IWnnLanguage_BN.h
 */
#ifndef _IWNNLANGUAGE_BN_H_
#define _IWNNLANGUAGE_BN_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"

/**
 * @brief ベンガル語 InscriptキーボードDirector
 */
class CDirector_inscript {
};

/**
 * @brief ベンガル語 QwertyキーボードDirector
 */
class CDirector_qwerty {
};

/**
 * @brief ベンガル語 Fullキーボードクラス
 */
class CIWnnLanguage_BN : public CIWnnLanguage {
public:
    static BOOL m_ToggleSetting;
    static char m_szFont[FONTNAMELEN];

    CIWnnLanguage_BN(CDirector_inscript);
    CIWnnLanguage_BN(CDirector_qwerty);

    virtual ~CIWnnLanguage_BN();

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
    CIWnnLanguage_BN();
};

#endif /* _IWNNLANGUAGE_BN_H_ */
