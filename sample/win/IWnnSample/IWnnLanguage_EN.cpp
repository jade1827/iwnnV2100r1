// @file IWnnLanguage_EN.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "IWnnToggleSetDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_EN.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

struct TONE_TABLE {
    TCHAR vowel;    // 声調なし母音文字
    TCHAR tone;     // 声調記号
    TCHAR after;    // 変換結果母音文字
    TONE_TABLE(const TCHAR v, const TCHAR t, const TCHAR a) : vowel(v), tone(t), after(a) {};
};
const static struct TONE_TABLE tone_table[] = {
    TONE_TABLE(0x0041, 0x0060, 0x00C0), //   A
    TONE_TABLE(0x0041, 0x00B4, 0x00C1), //   A
    TONE_TABLE(0x0041, 0x0302, 0x00C2), //   A
    TONE_TABLE(0x0041, 0x02DC, 0x00C3), //   A
    TONE_TABLE(0x0041, 0x0308, 0x00C4), //   A
    TONE_TABLE(0x0041, 0x030A, 0x00C5), //   A
    TONE_TABLE(0x0041, 0x0304, 0x0100), //   A
    TONE_TABLE(0x0041, 0x0306, 0x0102), //   A
    TONE_TABLE(0x0041, 0x030C, 0x01CD), //   A
    TONE_TABLE(0x0041, 0x0323, 0x1EA0), //   A
    TONE_TABLE(0x0041, 0x0309, 0x1EA2), //   A
    TONE_TABLE(0x0042, 0x0323, 0x1E04), //   B
    TONE_TABLE(0x0043, 0x0327, 0x00C7), //   C
    TONE_TABLE(0x0043, 0x00B4, 0x0106), //   C
    TONE_TABLE(0x0043, 0x0302, 0x0108), //   C
    TONE_TABLE(0x0043, 0x030C, 0x010C), //   C
    TONE_TABLE(0x0044, 0x030C, 0x010E), //   D
    TONE_TABLE(0x0044, 0x0323, 0x1E0C), //   D
    TONE_TABLE(0x0044, 0x0327, 0x1E10), //   D
    TONE_TABLE(0x0045, 0x0060, 0x00C8), //   E
    TONE_TABLE(0x0045, 0x00B4, 0x00C9), //   E
    TONE_TABLE(0x0045, 0x0302, 0x00CA), //   E
    TONE_TABLE(0x0045, 0x0308, 0x00CB), //   E
    TONE_TABLE(0x0045, 0x0304, 0x0112), //   E
    TONE_TABLE(0x0045, 0x0306, 0x0114), //   E
    TONE_TABLE(0x0045, 0x030C, 0x011A), //   E
    TONE_TABLE(0x0045, 0x0327, 0x0228), //   E
    TONE_TABLE(0x0045, 0x0323, 0x1EB8), //   E
    TONE_TABLE(0x0045, 0x0309, 0x1EBA), //   E
    TONE_TABLE(0x0045, 0x02DC, 0x1EBC), //   E
    TONE_TABLE(0x0047, 0x0302, 0x011C), //   G
    TONE_TABLE(0x0047, 0x0306, 0x011E), //   G
    TONE_TABLE(0x0047, 0x0327, 0x0122), //   G
    TONE_TABLE(0x0047, 0x030C, 0x01E6), //   G
    TONE_TABLE(0x0047, 0x00B4, 0x01F4), //   G
    TONE_TABLE(0x0048, 0x0302, 0x0124), //   H
    TONE_TABLE(0x0048, 0x0304, 0x0126), //   H
    TONE_TABLE(0x0048, 0x030C, 0x021E), //   H
    TONE_TABLE(0x0048, 0x0323, 0x1E24), //   H
    TONE_TABLE(0x0048, 0x0308, 0x1E26), //   H
    TONE_TABLE(0x0048, 0x0327, 0x1E28), //   H
    TONE_TABLE(0x0049, 0x0060, 0x00CC), //   I
    TONE_TABLE(0x0049, 0x00B4, 0x00CD), //   I
    TONE_TABLE(0x0049, 0x0302, 0x00CE), //   I
    TONE_TABLE(0x0049, 0x0306, 0x012C), //   I
    TONE_TABLE(0x0049, 0x0308, 0x00CF), //   I
    TONE_TABLE(0x0049, 0x02DC, 0x0128), //   I
    TONE_TABLE(0x0049, 0x0304, 0x012A), //   I
    TONE_TABLE(0x0049, 0x030C, 0x01CF), //   I
    TONE_TABLE(0x0049, 0x0309, 0x1EC8), //   I
    TONE_TABLE(0x0049, 0x0323, 0x1ECA), //   I
    TONE_TABLE(0x004A, 0x0302, 0x0134), //   J
    TONE_TABLE(0x004B, 0x030C, 0x01E8), //   K
    TONE_TABLE(0x004B, 0x00B4, 0x1E30), //   K
    TONE_TABLE(0x004B, 0x0323, 0x1E32), //   K
    TONE_TABLE(0x006B, 0x0327, 0x0136), //   k
    TONE_TABLE(0x004C, 0x00B4, 0x0139), //   L
    TONE_TABLE(0x004C, 0x0327, 0x013B), //   L
    TONE_TABLE(0x004C, 0x030C, 0x013D), //   L
    TONE_TABLE(0x004C, 0x0323, 0x1E36), //   L
    TONE_TABLE(0x004D, 0x00B4, 0x1E3E), //   M
    TONE_TABLE(0x004D, 0x0323, 0x1E42), //   M
    TONE_TABLE(0x004E, 0x02DC, 0x00D1), //   N
    TONE_TABLE(0x004E, 0x00B4, 0x0143), //   N
    TONE_TABLE(0x004E, 0x0327, 0x0145), //   N
    TONE_TABLE(0x004E, 0x030C, 0x0147), //   N
    TONE_TABLE(0x004E, 0x0323, 0x1E46), //   N
    TONE_TABLE(0x004E, 0x0060, 0x01F8), //   N
    TONE_TABLE(0x004F, 0x0060, 0x00D2), //   O
    TONE_TABLE(0x004F, 0x00B4, 0x00D3), //   O
    TONE_TABLE(0x004F, 0x0302, 0x00D4), //   O
    TONE_TABLE(0x004F, 0x02DC, 0x00D5), //   O
    TONE_TABLE(0x004F, 0x0308, 0x00D6), //   O
    TONE_TABLE(0x004F, 0x0304, 0x014C), //   O
    TONE_TABLE(0x004F, 0x0306, 0x014E), //   O
    TONE_TABLE(0x004F, 0x030C, 0x01D1), //   O
    TONE_TABLE(0x004F, 0x0323, 0x1ECC), //   O
    TONE_TABLE(0x004F, 0x0309, 0x1ECE), //   O
    TONE_TABLE(0x0050, 0x00B4, 0x1E54), //   P
    TONE_TABLE(0x0052, 0x00B4, 0x0154), //   R
    TONE_TABLE(0x0052, 0x0327, 0x0156), //   R
    TONE_TABLE(0x0052, 0x030C, 0x0158), //   R
    TONE_TABLE(0x0053, 0x00B4, 0x015A), //   S
    TONE_TABLE(0x0053, 0x0302, 0x015C), //   S
    TONE_TABLE(0x0053, 0x0327, 0x015E), //   S
    TONE_TABLE(0x0053, 0x030C, 0x0160), //   S
    TONE_TABLE(0x0053, 0x0323, 0x1E62), //   S
    TONE_TABLE(0x0054, 0x0327, 0x0162), //   T
    TONE_TABLE(0x0054, 0x030C, 0x0164), //   T
    TONE_TABLE(0x0054, 0x0323, 0x1E6C), //   T
    TONE_TABLE(0x0055, 0x0060, 0x00D9), //   U
    TONE_TABLE(0x0055, 0x00B4, 0x00DA), //   U
    TONE_TABLE(0x0055, 0x0302, 0x00DB), //   U
    TONE_TABLE(0x0055, 0x0308, 0x00DC), //   U
    TONE_TABLE(0x0055, 0x02DC, 0x0168), //   U
    TONE_TABLE(0x0055, 0x0304, 0x016A), //   U
    TONE_TABLE(0x0055, 0x0306, 0x016C), //   U
    TONE_TABLE(0x0055, 0x030A, 0x016E), //   U
    TONE_TABLE(0x0055, 0x030C, 0x01D3), //   U
    TONE_TABLE(0x0055, 0x0323, 0x1EE4), //   U
    TONE_TABLE(0x0055, 0x0309, 0x1EE6), //   U
    TONE_TABLE(0x0056, 0x02DC, 0x1E7C), //   V
    TONE_TABLE(0x0056, 0x0323, 0x1E7E), //   V
    TONE_TABLE(0x0057, 0x0302, 0x0174), //   W
    TONE_TABLE(0x0057, 0x0060, 0x1E80), //   W
    TONE_TABLE(0x0057, 0x00B4, 0x1E82), //   W
    TONE_TABLE(0x0057, 0x0308, 0x1E84), //   W
    TONE_TABLE(0x0057, 0x0323, 0x1E88), //   W
    TONE_TABLE(0x0058, 0x0308, 0x1E8C), //   X
    TONE_TABLE(0x0059, 0x00B4, 0x00DD), //   Y
    TONE_TABLE(0x0059, 0x0302, 0x0176), //   Y
    TONE_TABLE(0x0059, 0x0308, 0x0178), //   Y
    TONE_TABLE(0x0059, 0x0060, 0x1EF2), //   Y
    TONE_TABLE(0x0059, 0x0323, 0x1EF4), //   Y
    TONE_TABLE(0x0059, 0x0309, 0x1EF6), //   Y
    TONE_TABLE(0x0059, 0x02DC, 0x1EF8), //   Y
    TONE_TABLE(0x005A, 0x00B4, 0x0179), //   Z
    TONE_TABLE(0x005A, 0x030C, 0x017D), //   Z
    TONE_TABLE(0x005A, 0x0302, 0x1E90), //   Z
    TONE_TABLE(0x005A, 0x0323, 0x1E92), //   Z
    TONE_TABLE(0x0061, 0x00B4, 0x00E1), //   a
    TONE_TABLE(0x0061, 0x0302, 0x00E2), //   a
    TONE_TABLE(0x0061, 0x02DC, 0x00E3), //   a
    TONE_TABLE(0x0061, 0x0308, 0x00E4), //   a
    TONE_TABLE(0x0061, 0x030A, 0x00E5), //   a
    TONE_TABLE(0x0061, 0x0304, 0x0101), //   a
    TONE_TABLE(0x0061, 0x0306, 0x0103), //   a
    TONE_TABLE(0x0061, 0x030C, 0x01CE), //   a
    TONE_TABLE(0x0061, 0x0323, 0x1EA1), //   a
    TONE_TABLE(0x0061, 0x0309, 0x1EA3), //   a
    TONE_TABLE(0x0062, 0x0323, 0x1E05), //   b
    TONE_TABLE(0x0063, 0x0327, 0x00E7), //   c
    TONE_TABLE(0x0063, 0x00B4, 0x0107), //   c
    TONE_TABLE(0x0063, 0x0302, 0x0109), //   c
    TONE_TABLE(0x0063, 0x030C, 0x010D), //   c
    TONE_TABLE(0x0064, 0x030C, 0x010F), //   d
    TONE_TABLE(0x0064, 0x0323, 0x1E0D), //   d
    TONE_TABLE(0x0064, 0x0327, 0x1E11), //   d
    TONE_TABLE(0x0065, 0x0060, 0x00E8), //   e
    TONE_TABLE(0x0065, 0x00B4, 0x00E9), //   e
    TONE_TABLE(0x0065, 0x0302, 0x00EA), //   e
    TONE_TABLE(0x0065, 0x0308, 0x00EB), //   e
    TONE_TABLE(0x0065, 0x0304, 0x0113), //   e
    TONE_TABLE(0x0065, 0x0306, 0x0115), //   e
    TONE_TABLE(0x0065, 0x030C, 0x011B), //   e
    TONE_TABLE(0x0065, 0x0327, 0x0229), //   e
    TONE_TABLE(0x0065, 0x0323, 0x1EB9), //   e
    TONE_TABLE(0x0065, 0x0309, 0x1EBB), //   e
    TONE_TABLE(0x0065, 0x02DC, 0x1EBD), //   e
    TONE_TABLE(0x0067, 0x0302, 0x011D), //   g
    TONE_TABLE(0x0067, 0x0306, 0x011D), //   g
    TONE_TABLE(0x0067, 0x0327, 0x0123), //   g
    TONE_TABLE(0x0067, 0x030C, 0x01E7), //   g
    TONE_TABLE(0x0067, 0x00B4, 0x01F5), //   g
    TONE_TABLE(0x0068, 0x0302, 0x0125), //   h
    TONE_TABLE(0x0068, 0x0304, 0x0127), //   h
    TONE_TABLE(0x0068, 0x030C, 0x021F), //   h
    TONE_TABLE(0x0068, 0x0323, 0x1E25), //   h
    TONE_TABLE(0x0068, 0x0308, 0x1E27), //   h
    TONE_TABLE(0x0068, 0x0327, 0x1E29), //   h
    TONE_TABLE(0x0069, 0x0060, 0x00EC), //   i
    TONE_TABLE(0x0069, 0x00B4, 0x00ED), //   i
    TONE_TABLE(0x0069, 0x0302, 0x00EE), //   i
    TONE_TABLE(0x0069, 0x0308, 0x00EF), //   i
    TONE_TABLE(0x0069, 0x02DC, 0x0129), //   i
    TONE_TABLE(0x0069, 0x0304, 0x012B), //   i
    TONE_TABLE(0x0069, 0x030C, 0x01D0), //   i
    TONE_TABLE(0x0069, 0x0309, 0x1EC9), //   i
    TONE_TABLE(0x0069, 0x0323, 0x1ECB), //   i
    TONE_TABLE(0x006A, 0x0302, 0x0135), //   j
    TONE_TABLE(0x006A, 0x030C, 0x01F0), //   j
    TONE_TABLE(0x006B, 0x030C, 0x01E9), //   k
    TONE_TABLE(0x006B, 0x00B4, 0x1E31), //   k
    TONE_TABLE(0x006B, 0x0323, 0x1E33), //   k
    TONE_TABLE(0x006B, 0x0327, 0x0137), //   k
    TONE_TABLE(0x006C, 0x00B4, 0x013A), //   l
    TONE_TABLE(0x006C, 0x0327, 0x013C), //   l
    TONE_TABLE(0x006C, 0x030C, 0x013E), //   l
    TONE_TABLE(0x006C, 0x0323, 0x1E37), //   l
    TONE_TABLE(0x006D, 0x00B4, 0x1E3F), //   m
    TONE_TABLE(0x006D, 0x0323, 0x1E43), //   m
    TONE_TABLE(0x006E, 0x02DC, 0x00F1), //   n
    TONE_TABLE(0x006E, 0x00B4, 0x0144), //   n
    TONE_TABLE(0x006E, 0x0327, 0x0146), //   n
    TONE_TABLE(0x006E, 0x030C, 0x0148), //   n
    TONE_TABLE(0x006E, 0x0060, 0x01F9), //   n
    TONE_TABLE(0x006E, 0x0323, 0x1E47), //   n
    TONE_TABLE(0x006F, 0x0060, 0x00F2), //   o
    TONE_TABLE(0x006F, 0x00B4, 0x00F3), //   o
    TONE_TABLE(0x006F, 0x0302, 0x00F4), //   o
    TONE_TABLE(0x006F, 0x02DC, 0x00F5), //   o
    TONE_TABLE(0x006F, 0x0308, 0x00F6), //   o
    TONE_TABLE(0x006F, 0x0304, 0x014D), //   o
    TONE_TABLE(0x006F, 0x0306, 0x014F), //   o
    TONE_TABLE(0x006F, 0x030C, 0x01D2), //   o
    TONE_TABLE(0x006F, 0x0323, 0x1ECD), //   o
    TONE_TABLE(0x006F, 0x0323, 0x1ECD), //   o
    TONE_TABLE(0x006F, 0x0309, 0x1ECF), //   o
    TONE_TABLE(0x0070, 0x00B4, 0x1E55), //   p
    TONE_TABLE(0x0072, 0x00B4, 0x0155), //   r
    TONE_TABLE(0x0072, 0x0327, 0x0157), //   r
    TONE_TABLE(0x0072, 0x030C, 0x0159), //   r
    TONE_TABLE(0x0072, 0x0323, 0x1E5B), //   r
    TONE_TABLE(0x0073, 0x00B4, 0x015B), //   s
    TONE_TABLE(0x0073, 0x0302, 0x015D), //   s
    TONE_TABLE(0x0073, 0x0327, 0x015F), //   s
    TONE_TABLE(0x0073, 0x030C, 0x0161), //   s
    TONE_TABLE(0x0073, 0x0323, 0x1E63), //   s
    TONE_TABLE(0x0074, 0x0327, 0x0163), //   t
    TONE_TABLE(0x0074, 0x030C, 0x0165), //   t
    TONE_TABLE(0x0074, 0x0323, 0x1E6D), //   t
    TONE_TABLE(0x0074, 0x0308, 0x1E97), //   t
    TONE_TABLE(0x0075, 0x0060, 0x00F9), //   u
    TONE_TABLE(0x0075, 0x00B4, 0x00FA), //   u
    TONE_TABLE(0x0075, 0x0302, 0x00FB), //   u
    TONE_TABLE(0x0075, 0x0308, 0x00FC), //   u
    TONE_TABLE(0x0075, 0x02DC, 0x0169), //   u
    TONE_TABLE(0x0075, 0x0304, 0x016B), //   u
    TONE_TABLE(0x0075, 0x0306, 0x016D), //   u
    TONE_TABLE(0x0075, 0x030A, 0x016F), //   u
    TONE_TABLE(0x0075, 0x030C, 0x01D4), //   u
    TONE_TABLE(0x0075, 0x0323, 0x1EE5), //   u
    TONE_TABLE(0x0075, 0x0309, 0x1EE7), //   u
    TONE_TABLE(0x0076, 0x02DC, 0x1E7D), //   v
    TONE_TABLE(0x0076, 0x0323, 0x1E7F), //   v
    TONE_TABLE(0x0077, 0x0302, 0x0175), //   w
    TONE_TABLE(0x0077, 0x0060, 0x1E81), //   w
    TONE_TABLE(0x0077, 0x00B4, 0x1E83), //   w
    TONE_TABLE(0x0077, 0x0308, 0x1E85), //   w
    TONE_TABLE(0x0077, 0x0323, 0x1E89), //   w
    TONE_TABLE(0x0077, 0x030A, 0x1E98), //   w
    TONE_TABLE(0x0078, 0x0308, 0x1E8D), //   x
    TONE_TABLE(0x0079, 0x00B4, 0x00FD), //   y
    TONE_TABLE(0x0079, 0x0308, 0x00FF), //   y
    TONE_TABLE(0x0079, 0x0302, 0x0177), //   y
    TONE_TABLE(0x0079, 0x0060, 0x1EF3), //   y
    TONE_TABLE(0x0079, 0x0323, 0x1EF5), //   y
    TONE_TABLE(0x0079, 0x0309, 0x1EF7), //   y
    TONE_TABLE(0x0079, 0x030A, 0x1E99), //   y
    TONE_TABLE(0x007A, 0x00B4, 0x017A), //   z
    TONE_TABLE(0x007A, 0x030C, 0x017E), //   z
    TONE_TABLE(0x007A, 0x0302, 0x1E91), //   z
    TONE_TABLE(0x007A, 0x0323, 0x1E93), //   z
    TONE_TABLE(0x00C2, 0x00B4, 0x1EA4), //   A トグル語彙
    TONE_TABLE(0x00C2, 0x0060, 0x1EA6), //   A トグル語彙
    TONE_TABLE(0x00C2, 0x0309, 0x1EA8), //   A トグル語彙
    TONE_TABLE(0x00C2, 0x02DC, 0x1EAA), //   A トグル語彙
    TONE_TABLE(0x00C2, 0x0323, 0x1EAC), //   A トグル語彙
    TONE_TABLE(0x00CA, 0x00B4, 0x1EBE), //   
    TONE_TABLE(0x00CA, 0x0309, 0x1EC2), //   
    TONE_TABLE(0x00CA, 0x02DC, 0x1EC4), //   
    TONE_TABLE(0x00CA, 0x0323, 0x1EC6), //   
    TONE_TABLE(0x00D4, 0x00B4, 0x1ED0), //   
    TONE_TABLE(0x00D4, 0x0060, 0x1ED2), //   
    TONE_TABLE(0x00D4, 0x0309, 0x1ED4), //   
    TONE_TABLE(0x00D4, 0x02DC, 0x1ED6), //   
    TONE_TABLE(0x00D4, 0x0323, 0x1ED8), //   
    TONE_TABLE(0x00E2, 0x00B4, 0x1EA5), //   
    TONE_TABLE(0x00E2, 0x0060, 0x1EA7), //   
    TONE_TABLE(0x00E2, 0x0309, 0x1EA9), //   
    TONE_TABLE(0x00E2, 0x02DC, 0x1EAB), //   
    TONE_TABLE(0x00E2, 0x0323, 0x1EAD), //   
    TONE_TABLE(0x00EA, 0x00B4, 0x1EBF), //   e (声音2つ)
    TONE_TABLE(0x00EA, 0x0060, 0x1EC1), //   e (声音2つ)
    TONE_TABLE(0x00EA, 0x0309, 0x1EC3), //   e (声音2つ)
    TONE_TABLE(0x00EA, 0x02DC, 0x1EC5), //   e (声音2つ)
    TONE_TABLE(0x00EA, 0x0323, 0x1EC7), //   e (声音2つ)
    TONE_TABLE(0x00F4, 0x00B4, 0x1ED1), //   o (声音2つ)
    TONE_TABLE(0x00F4, 0x0060, 0x1ED3), //   o (声音2つ)
    TONE_TABLE(0x00F4, 0x0309, 0x1ED5), //   o (声音2つ)
    TONE_TABLE(0x00F4, 0x02DC, 0x1ED7), //   o (声音2つ)
    TONE_TABLE(0x00F4, 0x0323, 0x1ED9), //   o (声音2つ)
    TONE_TABLE(0x0102, 0x00B4, 0x1EAE), //   A トグル語彙
    TONE_TABLE(0x0102, 0x0060, 0x1EB0), //   A トグル語彙
    TONE_TABLE(0x0102, 0x0309, 0x1EB2), //   A トグル語彙
    TONE_TABLE(0x0102, 0x02DC, 0x1EB4), //   A トグル語彙
    TONE_TABLE(0x0102, 0x0323, 0x1EB6), //   A トグル語彙
    TONE_TABLE(0x0103, 0x00B4, 0x1EAF), //   a (声音2つ)
    TONE_TABLE(0x0103, 0x0060, 0x1EB1), //   a (声音2つ)
    TONE_TABLE(0x0103, 0x0309, 0x1EB3), //   a (声音2つ)
    TONE_TABLE(0x0103, 0x02DC, 0x1EB5), //   a (声音2つ)
    TONE_TABLE(0x0103, 0x0323, 0x1EB7), //   a (声音2つ)
    TONE_TABLE(0x01A0, 0x00B4, 0x1EDA), //   
    TONE_TABLE(0x01A0, 0x0060, 0x1EDC), //   
    TONE_TABLE(0x01A0, 0x0309, 0x1EDE), //   
    TONE_TABLE(0x01A0, 0x02DC, 0x1EE0), //   
    TONE_TABLE(0x01A0, 0x0323, 0x1EE2), //   
    TONE_TABLE(0x01A1, 0x00B4, 0x1EDB), //   o トグル語彙
    TONE_TABLE(0x01A1, 0x0060, 0x1EDD), //   o トグル語彙
    TONE_TABLE(0x01A1, 0x0309, 0x1EDF), //   o トグル語彙
    TONE_TABLE(0x01A1, 0x02DC, 0x1EE1), //   o トグル語彙
    TONE_TABLE(0x01A1, 0x0323, 0x1EE3), //   o トグル語彙
    TONE_TABLE(0x01AF, 0x00B4, 0x1EE8), //   
    TONE_TABLE(0x01AF, 0x0060, 0x1EEA), //   
    TONE_TABLE(0x01AF, 0x0309, 0x1EEC), //   
    TONE_TABLE(0x01AF, 0x02DC, 0x1EEE), //   
    TONE_TABLE(0x01AF, 0x0323, 0x1EF0), //   
    TONE_TABLE(0x01B0, 0x00B4, 0x1EE9), //   u トグル語彙
    TONE_TABLE(0x01B0, 0x0060, 0x1EEB), //   u トグル語彙
    TONE_TABLE(0x01B0, 0x0309, 0x1EED), //   u トグル語彙
    TONE_TABLE(0x01B0, 0x02DC, 0x1EEF), //   u トグル語彙
    TONE_TABLE(0x01B0, 0x0323, 0x1EF1)  //   u トグル語彙
};
BOOL   CIWnnLanguage_EN::m_ToggleSetting = TRUE;
char  CIWnnLanguage_EN::m_szFont[]      = DEF_FONT_EN;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_EN::CIWnnLanguage_EN()
	: CIWnnLanguage()
{
	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("Correct");

	m_KeyMap        = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
	m_KeyMapA       = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");
	m_KeyMapS       = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");


	m_DlgButtonIndex = -1;

	m_BytesPerLetter = 1;

	m_CandidateListLength = 30;

}

/**
 * @brief US英語フルキーボードコンストラクタ
 */
CIWnnLanguage_EN::CIWnnLanguage_EN(CDirector_US director)
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_EN_US_FULL;
	m_LangMode      = LANGID_EN;
	m_LangText      = _T("US English Full Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
    m_SoftKeyLB     = _T("Lang");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("Correct");

    m_KeyMap        = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm!?||-+  ,.?|");
    m_KeyMapA       = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm!?||-+  ,.?|");
    m_KeyMapS       = _T("$@#/'\"()\\|QWERTYUIOPASDFGHJKL||ZXCVBNM;:||    *'||");
    m_KeyMap.SetAt(0, 0x02DC);
    m_KeyMap.SetAt(1, 0x0309);
    m_KeyMap.SetAt(2, 0x0323);
    m_KeyMap.SetAt(3, 0x0302);
    m_KeyMap.SetAt(4, 0x030C);
    m_KeyMap.SetAt(5, 0x0308);
    m_KeyMap.SetAt(6, 0x0304);
    m_KeyMap.SetAt(7, 0x0306);
    m_KeyMap.SetAt(8, 0x030A);
    m_KeyMap.SetAt(9, 0x0327);
    m_KeyMap.SetAt(41, 0x00E6);
    m_KeyMap.SetAt(42, 0x0060);
    m_KeyMap.SetAt(43, 0x00B4);
    m_KeyMap.SetAt(48, 0x2013);
    m_KeyMapA.SetAt(0, 0x02DC);
    m_KeyMapA.SetAt(1, 0x0309);
    m_KeyMapA.SetAt(2, 0x0323);
    m_KeyMapA.SetAt(3, 0x0302);
    m_KeyMapA.SetAt(4, 0x030C);
    m_KeyMapA.SetAt(5, 0x0308);
    m_KeyMapA.SetAt(6, 0x0304);
    m_KeyMapA.SetAt(7, 0x0306);
    m_KeyMapA.SetAt(8, 0x030A);
    m_KeyMapA.SetAt(9, 0x0327);
    m_KeyMapA.SetAt(41, 0x00E6);
    m_KeyMapA.SetAt(42, 0x0060);
    m_KeyMapA.SetAt(43, 0x00B4);
    m_KeyMapA.SetAt(48, 0x2013);
    m_KeyMapS.SetAt(9, 0x01C0);
    m_KeyMapS.SetAt(41, 0x00C6);
    m_KeyMapS.SetAt(46, 0x002A);
    m_KeyMapS.SetAt(47, 0x002B);
    m_KeyMapS.SetAt(48, 0x00D7);

	m_DlgButtonIndex = -1;

	m_BytesPerLetter = 1;

	m_CandidateListLength = 30;

	LoadBitmap();
}

/**
 * @brief UK英語フルキーボードコンストラクタ
 */
CIWnnLanguage_EN::CIWnnLanguage_EN(CDirector_GB director)
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_EN_GB_FULL;
	m_LangMode      = LANGID_EN;
	m_LangText      = _T("GB English Full Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
    m_SoftKeyLB     = _T("Lang");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("Correct");

    m_KeyMap        = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm!?||-+  ,.?|");
    m_KeyMapA       = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm!?||-+  ,.?|");
    m_KeyMapS       = _T("$@#/'\"()\\|QWERTYUIOPASDFGHJKL||ZXCVBNM;:||    *'||");
    m_KeyMap.SetAt(0, 0x02DC);
    m_KeyMap.SetAt(1, 0x0309);
    m_KeyMap.SetAt(2, 0x0323);
    m_KeyMap.SetAt(3, 0x0302);
    m_KeyMap.SetAt(4, 0x030C);
    m_KeyMap.SetAt(5, 0x0308);
    m_KeyMap.SetAt(6, 0x0304);
    m_KeyMap.SetAt(7, 0x0306);
    m_KeyMap.SetAt(8, 0x030A);
    m_KeyMap.SetAt(9, 0x0327);
    m_KeyMap.SetAt(41, 0x00E6);
    m_KeyMap.SetAt(42, 0x0060);
    m_KeyMap.SetAt(43, 0x00B4);
    m_KeyMap.SetAt(48, 0x2013);
    m_KeyMapA.SetAt(0, 0x02DC);
    m_KeyMapA.SetAt(1, 0x0309);
    m_KeyMapA.SetAt(2, 0x0323);
    m_KeyMapA.SetAt(3, 0x0302);
    m_KeyMapA.SetAt(4, 0x030C);
    m_KeyMapA.SetAt(5, 0x0308);
    m_KeyMapA.SetAt(6, 0x0304);
    m_KeyMapA.SetAt(7, 0x0306);
    m_KeyMapA.SetAt(8, 0x030A);
    m_KeyMapA.SetAt(9, 0x0327);
    m_KeyMapA.SetAt(41, 0x00E6);
    m_KeyMapA.SetAt(42, 0x0060);
    m_KeyMapA.SetAt(43, 0x00B4);
    m_KeyMapA.SetAt(48, 0x2013);
    m_KeyMapS.SetAt(9, 0x01C0);
    m_KeyMapS.SetAt(41, 0x00C6);
    m_KeyMapS.SetAt(46, 0x002A);
    m_KeyMapS.SetAt(47, 0x002B);
    m_KeyMapS.SetAt(48, 0x00D7);

	m_DlgButtonIndex = -1;

	m_BytesPerLetter = 1;

	m_CandidateListLength = 30;

	LoadBitmap();
}

/**
 * @brief AU英語フルキーボードコンストラクタ
 */
CIWnnLanguage_EN::CIWnnLanguage_EN(CDirector_AU director)
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_EN_AU_FULL;
	m_LangMode      = LANGID_EN;
	m_LangText      = _T("AU English Full Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("Correct");

	m_KeyMap        = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
	m_KeyMapA       = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");
	m_KeyMapS       = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");

	m_DlgButtonIndex = -1;

	m_BytesPerLetter = 1;

	m_CandidateListLength = 30;

	LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_EN::~CIWnnLanguage_EN()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_EN::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    if (m_Lang == LANG_TYPE_EN_US_FULL) {
        wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_EN_US);
    } else if (m_Lang == LANG_TYPE_EN_GB_FULL) {
        wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_EN_GB);
    } else {
        wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_EN_AU);
    }

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = (NJ_OPT_FORECAST_TOP_FREQ | NJ_OPT_SYMBOL_MIXED_PREDICTION);
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_en_full, CHARSET_TABLE_EN_FULL_CNT, NULL, 0, NULL, 0);

    wfc_set_correct_option(pWfcClass, m_Lang, NJ_DEFAULT_CORRECT_STRENGTH, NJ_DEFAULT_CORRECT_DIFF_LIMIT,
                           NJ_DEFAULT_CORRECT_COST, NJ_DEFAULT_CORRECT_COST, NJ_DEFAULT_CORRECT_COST,
                           (NJ_CORRECT_REPLACE_COSTSET*)&replace_costset_en_full);

    wfc_set_giji_table(pWfcClass, m_Lang, (NJ_GIJISET*)&giji_predict_en_full,
                                          (NJ_GIJISET*)&giji_convert_en_full,
                                          (NJ_GIJISET*)&giji_eisukana_en_full);

    wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_en, LETTERSET_TABLE_EN_CNT);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_EN::LoadBitmap()
{
if (m_Lang == LANG_TYPE_EN_US_FULL) {
        m_Bitmap.LoadBitmap(IDB_BMP_ENUMLAUTFULL);
        m_BitmapA.LoadBitmap(IDB_BMP_ENUMLAUTFULL_A);
        m_BitmapS.LoadBitmap(IDB_BMP_ENUMLAUTFULL_S);
    } else if (m_Lang == LANG_TYPE_EN_GB_FULL) {
        m_Bitmap.LoadBitmap(IDB_BMP_ENUMLAUTFULL);
        m_BitmapA.LoadBitmap(IDB_BMP_ENUMLAUTFULL_A);
        m_BitmapS.LoadBitmap(IDB_BMP_ENUMLAUTFULL_S);
    } else {
	m_Bitmap.LoadBitmap(IDB_BMP_ENFULL);
	m_BitmapA.LoadBitmap(IDB_BMP_ENFULL_A);
	m_BitmapS.LoadBitmap(IDB_BMP_ENFULL_S);
    }
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_EN::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
{
	if(isShift) {
		pStBitmap->SetBitmap((HBITMAP)m_BitmapS);
	}
	else if (isAlt) {
		pStBitmap->SetBitmap((HBITMAP)m_BitmapA);
	}
	else {
		pStBitmap->SetBitmap((HBITMAP)m_Bitmap);
	}
	m_RenewAllDisp   = TRUE;
}


/**
 * @brief CHARFORMAT構築処理
 */
void CIWnnLanguage_EN::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = VIETNAMESE_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_EN::m_szFont, (int)strlen(CIWnnLanguage_EN::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}
BOOL CIWnnLanguage_EN::_IsToggleON() {
    BOOL   bRet = FALSE;
    if(CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if(CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }
    return bRet;
}
WCHAR CIWnnLanguage_EN::_CharacterKey(WFC_UINT8* pWfcClass,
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
                int&       processMode)
{
    WCHAR    aLetter  = 0x0000;
    int ret;
    if (isShift) {
        aLetter = m_KeyMapS[m_DlgButtonIndex];
    } else if (isAlt) {
        aLetter = m_KeyMapA[m_DlgButtonIndex];
    } else {
        aLetter = m_KeyMap[m_DlgButtonIndex];
    }
    if (aLetter == IWNNS_IGNORE_CHAR) {
        aLetter = 0x0000;
    } else if ((aLetter == 0x02DC) || (aLetter == 0x0309) || (aLetter == 0x0323) || (aLetter == 0x0302)
		    || (aLetter == 0x030C) || (aLetter == 0x0308) || (aLetter == 0x0304) || (aLetter == 0x0306)
			|| (aLetter == 0x030A) || (aLetter == 0x0327) || (aLetter == 0x0060) || (aLetter == 0x00B4)) {
        CString tmp_yomiUnspecifiedString = yomiUnspecifiedString;
        yomiUnspecifiedString = selectingString + aLetter;
        ret = _ConvertToneVowel(yomiUnspecifiedString, convertedString);
        if (ret == 1) {
            if((isShift == TRUE) || (isAlt == TRUE)) {
                isShift = FALSE;
                isAlt   = FALSE;
                SetBitmap(isShift, isAlt, pStBitmap);
            }
            selectingString = selectingString.Left(selectingString.GetLength() - 1);
            selectingString += convertedString;
            convertedString = "";
            yomiFixedString = yomiFixedString.Left(yomiFixedString.GetLength() - 1);
            selectingYomiLength--;
            ResetToggle();
            return aLetter;
        } else {
            yomiUnspecifiedString = tmp_yomiUnspecifiedString;
        }
    } else if (aLetter == 0x0020) {
        selectingString += aLetter;
        return aLetter;
    }
    return CIWnnLanguage::_CharacterKey(pWfcClass,
                                 pStBitmap,
                                 isShift,
                                 isAlt,
                                 yomiIndex,
                                 pCandEdit,
                                 fixedString,
                                 selectingString,
                                 convertedString,
                                 yomiFixedString,
                                 yomiUnspecifiedString,
                                 selectingStringLength,
                                 selectingYomiLength,
                                 processMode);
}
int CIWnnLanguage_EN::_ConvertToneVowel(CString& yomiString, CString& yomiFix)
{
    int rIdx;
    int yomiLen;
    int toneSize;
    BOOL match = FALSE;
    toneSize = sizeof(tone_table) / sizeof(TONE_TABLE);
    yomiLen = (int)yomiString.GetLength();
    for (int i = 0; i < (yomiLen - 1); i++) {
        for (rIdx = 0; rIdx < toneSize; rIdx++) {
            if ((yomiString.GetAt(i) == tone_table[rIdx].vowel) &&
                (yomiString.GetAt(i + 1) == tone_table[rIdx].tone)) {
                match = TRUE;
                break;
            } // else do nothing
        }
    }
    if (match) {
        yomiFix    += tone_table[rIdx].after;
        yomiString  = _T("");
        return 1;
    }
    return 0;
}
