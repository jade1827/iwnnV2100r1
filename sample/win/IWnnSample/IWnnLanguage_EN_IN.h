/**
 * @file IWnnLanguage_EN_IN.h
 */
#ifndef _IWNNLANGUAGE_EN_IN_H_
#define _IWNNLANGUAGE_EN_IN_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief インド英語 Fullキーボードクラス
 */
class CIWnnLanguage_EN_IN : public CIWnnLanguage
{
public:
    static BOOL m_ToggleSetting;
    static char m_szFont[FONTNAMELEN];

    CIWnnLanguage_EN_IN();

    virtual ~CIWnnLanguage_EN_IN();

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

#define LETTERSET_TABLE_EN_IN_CNT 35
static const WFC_LETTERSET letterset_table_en_in[LETTERSET_TABLE_EN_IN_CNT] = {
    {{ 0x00,   0x61   }, { 0x00,   0x41   }},  /*  a  ->  A  */
    {{ 0x00,   0x62   }, { 0x00,   0x42   }},  /*  b  ->  B  */
    {{ 0x00,   0x63   }, { 0x00,   0x43   }},  /*  c  ->  C  */
    {{ 0x00,   0x64   }, { 0x00,   0x44   }},  /*  d  ->  D  */
    {{ 0x00,   0x65   }, { 0x00,   0x45   }},  /*  e  ->  E  */
    {{ 0x00,   0x66   }, { 0x00,   0x46   }},  /*  f  ->  F  */
    {{ 0x00,   0x67   }, { 0x00,   0x47   }},  /*  g  ->  G  */
    {{ 0x00,   0x68   }, { 0x00,   0x48   }},  /*  h  ->  H  */
    {{ 0x00,   0x69   }, { 0x00,   0x49   }},  /*  i  ->  I  */
    {{ 0x00,   0x6a   }, { 0x00,   0x4a   }},  /*  j  ->  J  */
    {{ 0x00,   0x6b   }, { 0x00,   0x4b   }},  /*  k  ->  K  */
    {{ 0x00,   0x6c   }, { 0x00,   0x4c   }},  /*  l  ->  L  */
    {{ 0x00,   0x6d   }, { 0x00,   0x4d   }},  /*  m  ->  M  */
    {{ 0x00,   0x6e   }, { 0x00,   0x4e   }},  /*  n  ->  N  */
    {{ 0x00,   0x6f   }, { 0x00,   0x4f   }},  /*  o  ->  O  */
    {{ 0x00,   0x70   }, { 0x00,   0x50   }},  /*  p  ->  P  */
    {{ 0x00,   0x71   }, { 0x00,   0x51   }},  /*  q  ->  Q  */
    {{ 0x00,   0x72   }, { 0x00,   0x52   }},  /*  r  ->  R  */
    {{ 0x00,   0x73   }, { 0x00,   0x53   }},  /*  s  ->  S  */
    {{ 0x00,   0x74   }, { 0x00,   0x54   }},  /*  t  ->  T  */
    {{ 0x00,   0x75   }, { 0x00,   0x55   }},  /*  u  ->  U  */
    {{ 0x00,   0x76   }, { 0x00,   0x56   }},  /*  v  ->  V  */
    {{ 0x00,   0x77   }, { 0x00,   0x57   }},  /*  w  ->  W  */
    {{ 0x00,   0x78   }, { 0x00,   0x58   }},  /*  x  ->  X  */
    {{ 0x00,   0x79   }, { 0x00,   0x59   }},  /*  y  ->  Y  */
    {{ 0x00,   0x7a   }, { 0x00,   0x5a   }},  /*  z  ->  Z  */
    {{ 0x00,   0xE1   }, { 0x00,   0xC1   }},  /*  á  ->  Á  */
    {{ 0x00,   0xE3   }, { 0x00,   0xC3   }},  /*  ã  ->  Ã  */
    {{ 0x00,   0xE9   }, { 0x00,   0xC9   }},  /*  é  ->  É  */
    {{ 0x00,   0xED   }, { 0x00,   0xCD   }},  /*  í  ->  Í  */
    {{ 0x00,   0xF3   }, { 0x00,   0xD3   }},  /*  ó  ->  Ó  */
    {{ 0x00,   0xD4   }, { 0x00,   0xF4   }},  /*  ô  ->  Ô  */
    {{ 0x00,   0xFC   }, { 0x00,   0xDC   }},  /*  ü  ->  Ü  */
    {{ 0x01,   0x61   }, { 0x01,   0x60   }},  /*  š  ->  Š  */
};

#endif /* _IWNNLANGUAGE_EN_IN_H_ */
