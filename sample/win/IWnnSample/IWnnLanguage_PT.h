/**
 * @file IWnnLanguage_PT.h
 */
#ifndef _IWNNLANGUAGE_PT_H_
#define _IWNNLANGUAGE_PT_H_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"

/**
 * @brief PTポルトガル語 キーボードDirector
 */
class CDirector_PT
{
};

/**
 * @brief BRポルトガル語 キーボードDirector
 */
class CDirector_BR
{
};

/**
 * @brief ポルトガル語 Fullキーボードクラス
 */
class CIWnnLanguage_PT : public CIWnnLanguage
{
public:
	static      BOOL    m_ToggleSetting;

	static char m_szFont[FONTNAMELEN];

	CIWnnLanguage_PT(CDirector_PT director);
	CIWnnLanguage_PT(CDirector_BR director);

	virtual ~CIWnnLanguage_PT();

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
	CIWnnLanguage_PT();

};

#define LETTERSET_TABLE_PT_CNT 39
static const WFC_LETTERSET letterset_table_pt[LETTERSET_TABLE_PT_CNT] = {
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
    { { 0x00,  0x71 },{ 0x00,  0x51 } },    /*  q  ->  Q  */
    { { 0x00,  0x72 },{ 0x00,  0x52 } },    /*  r  ->  R  */
    { { 0x00,  0x73 },{ 0x00,  0x53 } },    /*  s  ->  S  */
    { { 0x00,  0x74 },{ 0x00,  0x54 } },    /*  t  ->  T  */
    { { 0x00,  0x75 },{ 0x00,  0x55 } },    /*  u  ->  U  */
    { { 0x00,  0x76 },{ 0x00,  0x56 } },    /*  v  ->  V  */
    { { 0x00,  0x77 },{ 0x00,  0x57 } },    /*  w  ->  W  */
    { { 0x00,  0x78 },{ 0x00,  0x58 } },    /*  x  ->  X  */
    { { 0x00,  0x79 },{ 0x00,  0x59 } },    /*  y  ->  Y  */
    { { 0x00,  0x7A },{ 0x00,  0x5A } },    /*  z  ->  Z  */
    { { 0x00,  0xE0 },{ 0x00,  0xC0 } },    /*  à  ->  À  */
    { { 0x00,  0xE1 },{ 0x00,  0xC1 } },    /*  á  ->  Á  */
    { { 0x00,  0xE2 },{ 0x00,  0xC2 } },    /*  â  ->  Â  */
    { { 0x00,  0xE3 },{ 0x00,  0xC3 } },    /*  ã  ->  Ã  */
    { { 0x00,  0xE7 },{ 0x00,  0xC7 } },    /*  ç  ->  Ç  */
    { { 0x00,  0xE9 },{ 0x00,  0xC9 } },    /*  é  ->  É  */
    { { 0x00,  0xEA },{ 0x00,  0xCA } },    /*  ê  ->  Ê  */
    { { 0x00,  0xED },{ 0x00,  0xCD } },    /*  í  ->  Í  */
    { { 0x00,  0xF3 },{ 0x00,  0xD3 } },    /*  ó  ->  Ó  */
    { { 0x00,  0xF4 },{ 0x00,  0xD4 } },    /*  ô  ->  Ô  */
    { { 0x00,  0xF5 },{ 0x00,  0xD5 } },    /*  õ  ->  Õ  */
    { { 0x00,  0xFA },{ 0x00,  0xDA } },    /*  ú  ->  Ú  */
    { { 0x00,  0xFC },{ 0x00,  0xDC } },    /*  ü  ->  Ü  */
};

#endif /* _IWNNLANGUAGE_PT_H_ */
