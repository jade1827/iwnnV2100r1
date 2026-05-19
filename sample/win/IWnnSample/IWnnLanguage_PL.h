/**
 * @file IWnnLanguage_PL.h
 */
#ifndef _IWNNLANGUAGE_PL_H_
#define _IWNNLANGUAGE_PL_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"


/**
 * @brief ポーランド語 Fullキーボードクラス
 */
class CIWnnLanguage_PL : public CIWnnLanguage
{
public:
	static      BOOL    m_ToggleSetting;

	static char m_szFont[FONTNAMELEN];

	CIWnnLanguage_PL();

	virtual ~CIWnnLanguage_PL();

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

#define LETTERSET_TABLE_PL_CNT 32
static const WFC_LETTERSET letterset_table_pl[LETTERSET_TABLE_PL_CNT] = {
    { { 0x00,  0x61 },{ 0x00,  0x41 } },    /*  a  ->  A  */
    { { 0x00,  0x62 },{ 0x00,  0x42 } },    /*  b  ->  B  */
    { { 0x00,  0x63 },{ 0x00,  0x43 } },    /*  c  ->  C  */
    { { 0x00,  0x64 },{ 0x00,  0x44 } },    /*  d  ->  D  */
    { { 0x00,  0x65 },{ 0x00,  0x45 } },    /*  e  ->  E  */
    { { 0x00,  0x66 },{ 0x00,  0x46 } },    /*  f  ->  F  */
    { { 0x00,  0x67 },{ 0x00,  0x47 } },    /*  g  ->  G  */
    { { 0x00,  0x68 },{ 0x00,  0x48 } },    /*  h  ->  H  */
    { { 0x00,  0x69 },{ 0x00,  0x49 } },    /*  i  ->  I  */
    { { 0x00,  0x6A },{ 0x00,  0x4A } },    /*  j  ->  J  */
    { { 0x00,  0x6B },{ 0x00,  0x4B } },    /*  k  ->  K  */
    { { 0x00,  0x6C },{ 0x00,  0x4C } },    /*  l  ->  L  */
    { { 0x00,  0x6D },{ 0x00,  0x4D } },    /*  m  ->  M  */
    { { 0x00,  0x6E },{ 0x00,  0x4E } },    /*  n  ->  N  */
    { { 0x00,  0x6F },{ 0x00,  0x4F } },    /*  o  ->  O  */
    { { 0x00,  0x70 },{ 0x00,  0x50 } },    /*  p  ->  P  */
    /* q Qなし */
    { { 0x00,  0x72 },{ 0x00,  0x52 } },    /*  r  ->  R  */
    { { 0x00,  0x73 },{ 0x00,  0x53 } },    /*  s  ->  S  */
    { { 0x00,  0x74 },{ 0x00,  0x54 } },    /*  t  ->  T  */
    { { 0x00,  0x75 },{ 0x00,  0x55 } },    /*  u  ->  U  */
    /* v Vなし */
    { { 0x00,  0x77 },{ 0x00,  0x57 } },    /*  w  ->  W  */
    /* x Xなし */
    { { 0x00,  0x79 },{ 0x00,  0x59 } },    /*  y  ->  Y  */
    { { 0x00,  0x7A },{ 0x00,  0x5A } },    /*  z  ->  Z  */
    { { 0x00,  0xF3 },{ 0x00,  0xD3 } },    /*  ó  ->  Ó  */
    { { 0x01,  0x05 },{ 0x01,  0x04 } },    /*  ą  ->  Ą  */
    { { 0x01,  0x07 },{ 0x01,  0x06 } },    /*  ć  ->  Ć  */
    { { 0x01,  0x19 },{ 0x01,  0x18 } },    /*  ę  ->  Ę  */
    { { 0x01,  0x42 },{ 0x01,  0x41 } },    /*  ł  ->  Ł  */
    { { 0x01,  0x44 },{ 0x01,  0x43 } },    /*  ń  ->  Ń  */
    { { 0x01,  0x5B },{ 0x01,  0x5A } },    /*  ś  ->  Ś  */
    { { 0x01,  0x7A },{ 0x01,  0x79 } },    /*  ź  ->  Ź  */
    { { 0x01,  0x7C },{ 0x01,  0x7B } },    /*  ż  ->  Ż  */
};

#endif /* _IWNNLANGUAGE_PL_H_ */
