// @file IWnnLanguage_VI.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_VI.h"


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
    TONE_TABLE(0x0041, 0x00B4, 0x00C1),
    TONE_TABLE(0x0041, 0x0060, 0x00C0),
    TONE_TABLE(0x0041, 0x0309, 0x1EA2),
    TONE_TABLE(0x0041, 0x02DC, 0x00C3),
    TONE_TABLE(0x0041, 0x0323, 0x1EA0),
    TONE_TABLE(0x0102, 0x00B4, 0x1EAE),
    TONE_TABLE(0x0102, 0x0060, 0x1EB0),
    TONE_TABLE(0x0102, 0x0309, 0x1EB2),
    TONE_TABLE(0x0102, 0x02DC, 0x1EB4),
    TONE_TABLE(0x0102, 0x0323, 0x1EB6),
    TONE_TABLE(0x00C2, 0x00B4, 0x1EA4),
    TONE_TABLE(0x00C2, 0x0060, 0x1EA6),
    TONE_TABLE(0x00C2, 0x0309, 0x1EA8),
    TONE_TABLE(0x00C2, 0x02DC, 0x1EAA),
    TONE_TABLE(0x00C2, 0x0323, 0x1EAC),
    TONE_TABLE(0x0045, 0x00B4, 0x00C9),
    TONE_TABLE(0x0045, 0x0060, 0x00C8),
    TONE_TABLE(0x0045, 0x0309, 0x1EBA),
    TONE_TABLE(0x0045, 0x02DC, 0x1EBC),
    TONE_TABLE(0x0045, 0x0323, 0x1EB8),
    TONE_TABLE(0x00CA, 0x00B4, 0x1EBE),
    TONE_TABLE(0x00CA, 0x0060, 0x1EC0),
    TONE_TABLE(0x00CA, 0x0309, 0x1EC2),
    TONE_TABLE(0x00CA, 0x02DC, 0x1EC4),
    TONE_TABLE(0x00CA, 0x0323, 0x1EC6),
    TONE_TABLE(0x0049, 0x00B4, 0x00CD),
    TONE_TABLE(0x0049, 0x0060, 0x00CC),
    TONE_TABLE(0x0049, 0x0309, 0x1EC8),
    TONE_TABLE(0x0049, 0x02DC, 0x0128),
    TONE_TABLE(0x0049, 0x0323, 0x1ECA),
    TONE_TABLE(0x004F, 0x00B4, 0x00D3),
    TONE_TABLE(0x004F, 0x0060, 0x00D2),
    TONE_TABLE(0x004F, 0x0309, 0x1ECE),
    TONE_TABLE(0x004F, 0x02DC, 0x00D5),
    TONE_TABLE(0x004F, 0x0323, 0x1ECC),
    TONE_TABLE(0x00D4, 0x00B4, 0x1ED0),
    TONE_TABLE(0x00D4, 0x0060, 0x1ED2),
    TONE_TABLE(0x00D4, 0x0309, 0x1ED4),
    TONE_TABLE(0x00D4, 0x02DC, 0x1ED6),
    TONE_TABLE(0x00D4, 0x0323, 0x1ED8),
    TONE_TABLE(0x01A0, 0x00B4, 0x1EDA),
    TONE_TABLE(0x01A0, 0x0060, 0x1EDC),
    TONE_TABLE(0x01A0, 0x0309, 0x1EDE),
    TONE_TABLE(0x01A0, 0x02DC, 0x1EE0),
    TONE_TABLE(0x01A0, 0x0323, 0x1EE2),
    TONE_TABLE(0x0055, 0x00B4, 0x00DA),
    TONE_TABLE(0x0055, 0x0060, 0x00D9),
    TONE_TABLE(0x0055, 0x0309, 0x1EE6),
    TONE_TABLE(0x0055, 0x02DC, 0x0168),
    TONE_TABLE(0x0055, 0x0323, 0x1EE4),
    TONE_TABLE(0x01AF, 0x00B4, 0x1EE8),
    TONE_TABLE(0x01AF, 0x0060, 0x1EEA),
    TONE_TABLE(0x01AF, 0x0309, 0x1EEC),
    TONE_TABLE(0x01AF, 0x02DC, 0x1EEE),
    TONE_TABLE(0x01AF, 0x0323, 0x1EF0),
    TONE_TABLE(0x0059, 0x00B4, 0x00DD),
    TONE_TABLE(0x0059, 0x0060, 0x1EF2),
    TONE_TABLE(0x0059, 0x0309, 0x1EF6),
    TONE_TABLE(0x0059, 0x02DC, 0x1EF8),
    TONE_TABLE(0x0059, 0x0323, 0x1EF4),
    TONE_TABLE(0x0061, 0x00B4, 0x00E1),
    TONE_TABLE(0x0061, 0x0060, 0x00E0),
    TONE_TABLE(0x0061, 0x0309, 0x1EA3),
    TONE_TABLE(0x0061, 0x02DC, 0x00E3),
    TONE_TABLE(0x0061, 0x0323, 0x1EA1),
    TONE_TABLE(0x0103, 0x00B4, 0x1EAF),
    TONE_TABLE(0x0103, 0x0060, 0x1EB1),
    TONE_TABLE(0x0103, 0x0309, 0x1EB3),
    TONE_TABLE(0x0103, 0x02DC, 0x1EB5),
    TONE_TABLE(0x0103, 0x0323, 0x1EB7),
    TONE_TABLE(0x00E2, 0x00B4, 0x1EA5),
    TONE_TABLE(0x00E2, 0x0060, 0x1EA7),
    TONE_TABLE(0x00E2, 0x0309, 0x1EA9),
    TONE_TABLE(0x00E2, 0x02DC, 0x1EAB),
    TONE_TABLE(0x00E2, 0x0323, 0x1EAD),
    TONE_TABLE(0x0065, 0x00B4, 0x00E9),
    TONE_TABLE(0x0065, 0x0060, 0x00E8),
    TONE_TABLE(0x0065, 0x0309, 0x1EBB),
    TONE_TABLE(0x0065, 0x02DC, 0x1EBD),
    TONE_TABLE(0x0065, 0x0323, 0x1EB9),
    TONE_TABLE(0x00EA, 0x00B4, 0x1EBF),
    TONE_TABLE(0x00EA, 0x0060, 0x1EC1),
    TONE_TABLE(0x00EA, 0x0309, 0x1EC3),
    TONE_TABLE(0x00EA, 0x02DC, 0x1EC5),
    TONE_TABLE(0x00EA, 0x0323, 0x1EC7),
    TONE_TABLE(0x0069, 0x00B4, 0x00ED),
    TONE_TABLE(0x0069, 0x0060, 0x00EC),
    TONE_TABLE(0x0069, 0x0309, 0x1EC9),
    TONE_TABLE(0x0069, 0x02DC, 0x0129),
    TONE_TABLE(0x0069, 0x0323, 0x1ECB),
    TONE_TABLE(0x006F, 0x00B4, 0x00F3),
    TONE_TABLE(0x006F, 0x0060, 0x00F2),
    TONE_TABLE(0x006F, 0x0309, 0x1ECF),
    TONE_TABLE(0x006F, 0x02DC, 0x00F5),
    TONE_TABLE(0x006F, 0x0323, 0x1ECD),
    TONE_TABLE(0x00F4, 0x00B4, 0x1ED1),
    TONE_TABLE(0x00F4, 0x0060, 0x1ED3),
    TONE_TABLE(0x00F4, 0x0309, 0x1ED5),
    TONE_TABLE(0x00F4, 0x02DC, 0x1ED7),
    TONE_TABLE(0x00F4, 0x0323, 0x1ED9),
    TONE_TABLE(0x01A1, 0x00B4, 0x1EDB),
    TONE_TABLE(0x01A1, 0x0060, 0x1EDD),
    TONE_TABLE(0x01A1, 0x0309, 0x1EDF),
    TONE_TABLE(0x01A1, 0x02DC, 0x1EE1),
    TONE_TABLE(0x01A1, 0x0323, 0x1EE3),
    TONE_TABLE(0x0075, 0x00B4, 0x00FA),
    TONE_TABLE(0x0075, 0x0060, 0x00F9),
    TONE_TABLE(0x0075, 0x0309, 0x1EE7),
    TONE_TABLE(0x0075, 0x02DC, 0x0169),
    TONE_TABLE(0x0075, 0x0323, 0x1EE5),
    TONE_TABLE(0x01B0, 0x00B4, 0x1EE9),
    TONE_TABLE(0x01B0, 0x0060, 0x1EEB),
    TONE_TABLE(0x01B0, 0x0309, 0x1EED),
    TONE_TABLE(0x01B0, 0x02DC, 0x1EEF),
    TONE_TABLE(0x01B0, 0x0323, 0x1EF1),
    TONE_TABLE(0x0079, 0x00B4, 0x00FD),
    TONE_TABLE(0x0079, 0x0060, 0x1EF3),
    TONE_TABLE(0x0079, 0x0309, 0x1EF7),
    TONE_TABLE(0x0079, 0x02DC, 0x1EF9),
    TONE_TABLE(0x0079, 0x0323, 0x1EF5)
};

BOOL   CIWnnLanguage_VI::m_ToggleSetting = TRUE;

char CIWnnLanguage_VI::m_szFont[] = DEF_FONT_VI;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_VI::CIWnnLanguage_VI()
    : CIWnnLanguage()
{
    m_Lang          = LANG_TYPE_VI_FULL;
    m_LangMode      = LANGID_VI;
    m_LangText      = _T("Vietnamese Full Key");

    m_CandModeText  = _T("Prediction");
    m_SoftKeyLT     = _T("Conversion");
    m_SoftKeyLB     = _T("Lang");
    m_SoftKeyRT     = _T("");
    m_SoftKeyRB     = _T("");

	m_KeyMap       = _T("!\"?||||,. qwertyuiopasdfghjkl||zxcvbnm|||´`|  || |");
	m_KeyMap.SetAt(3, 0x2018);
	m_KeyMap.SetAt(4, 0x2019);
	m_KeyMap.SetAt(5, 0x05BE);
	m_KeyMap.SetAt(6, 0x0640);
	m_KeyMap.SetAt(29, 0x01B0);
	m_KeyMap.SetAt(38, 0x01A1);
	m_KeyMap.SetAt(43, 0x0309);
	m_KeyMap.SetAt(46, 0x02DC);
	m_KeyMap.SetAt(47, 0x0323);

	m_KeyMapA       = _T("1234567890QWERTYUIOPASDFGHJKL||ZXCVBNM|||´`|  || |");
	m_KeyMapA.SetAt(29, 0x01AF);
	m_KeyMapA.SetAt(38, 0x01A0);
	m_KeyMapA.SetAt(43, 0x0309);
	m_KeyMapA.SetAt(46, 0x02DC);
	m_KeyMapA.SetAt(47, 0x0323);

	m_KeyMapS       = _T("1234567890QWERTYUIOPASDFGHJKL||ZXCVBNM|||´`|  || |");
	m_KeyMapS.SetAt(29, 0x01AF);
	m_KeyMapS.SetAt(38, 0x01A0);
	m_KeyMapS.SetAt(43, 0x0309);
	m_KeyMapS.SetAt(46, 0x02DC);
	m_KeyMapS.SetAt(47, 0x0323);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_VI::~CIWnnLanguage_VI()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_VI::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_VI);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_cap_full, CHARSET_TABLE_CAP_FULL_CNT, NULL, 0, NULL, 0);

    wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_vi, LETTERSET_TABLE_VI_CNT);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_VI::LoadBitmap()
{
    m_Bitmap.LoadBitmap(IDB_BMP_VIFULL);
    m_BitmapA.LoadBitmap(IDB_BMP_VIFULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_VIFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_VI::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_VI::BuildCharFormat(CHARFORMAT& charFormat)
{
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = VIETNAMESE_CHARSET;
    charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_VI::m_szFont, (int)strlen(CIWnnLanguage_VI::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief トグルON判定処理
 * @param CString   allString
 * @return BOOL
 */
BOOL CIWnnLanguage_VI::_IsToggleON()
{
    BOOL   bRet = FALSE;

    if(CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    }
    else if(CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
}

/**
 * @brief ボタンリリース処理
 * @param UINT       nFlags
 * @param CPoint     point
 * @param BOOL&      isShift
 * @param BOOL&      isAlt
 * @param int&       yomiIndex
 * @param CString&   fixedString
 * @param CString&   selectingString
 * @param CString&   convertedString
 * @param CString&   yomiFixedString
 * @param CString&   yomiUnspecifiedString
 * @param int&       selectingStringLength
 * @param int&       selectingYomiLength
 * @param int&       processMode
 * @return void
 */
WCHAR CIWnnLanguage_VI::_CharacterKey(WFC_UINT8* pWfcClass,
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
    } else if ((aLetter == 0x00B4) || (aLetter == 0x0060) || (aLetter == 0x0309) || (aLetter == 0x02DC) || (aLetter == 0x0323)) {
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

    // 読み確定処理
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

/*:::DOC_START
 *
 *  Function Name   :   _ConvertToneVowel
 *  Description     :   声調付き文字変換
 *                          ※ 本処理は、変換結果の文字コードがUNICODEで
 *                          ※ あることを前提とした処理である。
 *
 *  Parameter       :
 *      string      :   変換対象文字列(読み確定して消費後の対象を格納)
 *      convert     :   変換結果文字列格納エリア
 *
 *  Return Value    :    0 : 正常
 *                      -1 : 変換結果文字列格納エリア サイズ不足
 *
 *:::DOC_END
 */
int CIWnnLanguage_VI::_ConvertToneVowel(CString& yomiString, CString& yomiFix)
{
    int rIdx;
    int yomiLen;
    int toneSize;
    BOOL match = FALSE;

    toneSize = sizeof(tone_table) / sizeof(TONE_TABLE);
    yomiLen = (int)yomiString.GetLength();

    for (int i = 0; i < (yomiLen - 1); i++) {
        for (rIdx = 0; rIdx < toneSize; rIdx++) {
            // ローマ字かな変換テーブルより一致するものを探す
            if ((yomiString.GetAt(i) == tone_table[rIdx].vowel) &&
                (yomiString.GetAt(i + 1) == tone_table[rIdx].tone)) {
                // 完全一致するパターン発見
                match = TRUE;
                break;
            } // else do nothing
        }
    }

    if (match) {
        // yomiStringを消化して、yomiFixに設定する
        yomiFix    += tone_table[rIdx].after;
        yomiString  = _T("");
        return 1;
    }

    return 0;
}

