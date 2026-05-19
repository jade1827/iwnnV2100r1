/**
 * @file IWnnLanguage_VI.h
 */
#ifndef _IWNNLANGUAGE_VI_H_
#define _IWNNLANGUAGE_VI_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief ベトナム語 Fullキーボードクラス
 */
class CIWnnLanguage_VI : public CIWnnLanguage
{
public:
    static      BOOL    m_ToggleSetting;

    static char m_szFont[FONTNAMELEN];

    CIWnnLanguage_VI();

    virtual ~CIWnnLanguage_VI();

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

private:
    int _ConvertToneVowel(CString& yomiString, CString& yomiFix);
};

#define LETTERSET_TABLE_VI_CNT 33
static const WFC_LETTERSET letterset_table_vi[LETTERSET_TABLE_VI_CNT] = {
    {{0x00, 0x61}, {0x00, 0x41}},  /* a, A */
    {{0x00, 0x62}, {0x00, 0x42}},  /* b, B */
    {{0x00, 0x63}, {0x00, 0x43}},  /* c, C */
    {{0x00, 0x64}, {0x00, 0x44}},  /* d, D */
    {{0x00, 0x65}, {0x00, 0x45}},  /* e, E */
    {{0x00, 0x66}, {0x00, 0x46}},  /* f, F */
    {{0x00, 0x67}, {0x00, 0x47}},  /* g, G */
    {{0x00, 0x68}, {0x00, 0x48}},  /* h, H */
    {{0x00, 0x69}, {0x00, 0x49}},  /* i, I */
    {{0x00, 0x6a}, {0x00, 0x4a}},  /* j, J */
    {{0x00, 0x6b}, {0x00, 0x4b}},  /* k, K */
    {{0x00, 0x6c}, {0x00, 0x4c}},  /* l, L */
    {{0x00, 0x6d}, {0x00, 0x4d}},  /* m, M */
    {{0x00, 0x6e}, {0x00, 0x4e}},  /* n, N */
    {{0x00, 0x6f}, {0x00, 0x4f}},  /* o, O */
    {{0x00, 0x70}, {0x00, 0x50}},  /* p, P */
    {{0x00, 0x71}, {0x00, 0x51}},  /* q, Q */
    {{0x00, 0x72}, {0x00, 0x52}},  /* r, R */
    {{0x00, 0x73}, {0x00, 0x53}},  /* s, S */
    {{0x00, 0x74}, {0x00, 0x54}},  /* t, T */
    {{0x00, 0x75}, {0x00, 0x55}},  /* u, U */
    {{0x00, 0x76}, {0x00, 0x56}},  /* v, V */
    {{0x00, 0x77}, {0x00, 0x57}},  /* w, W */
    {{0x00, 0x78}, {0x00, 0x58}},  /* x, X */
    {{0x00, 0x79}, {0x00, 0x59}},  /* y, Y */
    {{0x00, 0x7a}, {0x00, 0x5a}},  /* z, Z */
    {{0x00, 0xe2}, {0x00, 0xc2}},  /* â, Â */
    {{0x00, 0xea}, {0x00, 0xca}},  /* ê, Ê */
    {{0x00, 0xf4}, {0x00, 0xd4}},  /* ô, Ô */
    {{0x01, 0x03}, {0x01, 0x02}},  /* ă, Ă */
    {{0x01, 0x11}, {0x01, 0x10}},  /* đ, Đ */
    {{0x01, 0xa1}, {0x01, 0xa0}},  /* ơ, Ơ */
    {{0x01, 0xb0}, {0x01, 0xaf}},  /* ư, Ư */
};

#endif /* _IWNNLANGUAGE_VI_H_ */
