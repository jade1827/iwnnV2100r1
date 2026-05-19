// @file IWnnLanguage_HR.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_HR.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_HR::m_ToggleSetting = TRUE;
char CIWnnLanguage_HR::m_szFont[] = DEF_FONT_HR;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_HR::CIWnnLanguage_HR() : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_HR_FULL;
    m_LangMode     = LANGID_HR;
    m_LangText     = _T("Croatian Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
    m_KeyMap.SetAt(10, 0x0161);
    m_KeyMap.SetAt(11, 0x0111);
    m_KeyMap.SetAt(15, 0x007A);

    m_KeyMap.SetAt(31, 0x010D);
    m_KeyMap.SetAt(32, 0x0107);

    m_KeyMap.SetAt(41, 0x017E);
    m_KeyMap.SetAt(46, 0x0040);
    m_KeyMap.SetAt(47, 0x003F);
    m_KeyMap.SetAt(48, 0x0027);

    m_KeyMapA = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
    m_KeyMapA.SetAt(10, 0x0161);
    m_KeyMapA.SetAt(11, 0x0111);
    m_KeyMapA.SetAt(15, 0x007A);

    m_KeyMapA.SetAt(31, 0x010D);
    m_KeyMapA.SetAt(32, 0x0107);

    m_KeyMapA.SetAt(41, 0x017E);
    m_KeyMapA.SetAt(46, 0x0040);
    m_KeyMapA.SetAt(47, 0x003F);
    m_KeyMapA.SetAt(48, 0x0027);

    m_KeyMapS = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");
    m_KeyMapS.SetAt(10, 0x0160);
    m_KeyMapS.SetAt(11, 0x0110);
    m_KeyMapS.SetAt(15, 0x005A);

    m_KeyMapS.SetAt(31, 0x010C);
    m_KeyMapS.SetAt(32, 0x0106);
    m_KeyMapS.SetAt(38, 0x002C);
    m_KeyMapS.SetAt(39, 0x002E);

    m_KeyMapS.SetAt(41, 0x017D);
    m_KeyMapS.SetAt(42, 0x005F);
    m_KeyMapS.SetAt(43, 0x002A);
    m_KeyMapS.SetAt(46, 0x003B);
    m_KeyMapS.SetAt(47, 0x003A);
    m_KeyMapS.SetAt(48, 0x0027);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_HR::~CIWnnLanguage_HR() {
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_HR::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS*)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_HR);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_cap_full, CHARSET_TABLE_CAP_FULL_CNT, NULL, 0, NULL, 0);

    wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_hr, LETTERSET_TABLE_HR_CNT);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp = TRUE;
}

/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_HR::LoadBitmap() {
    m_Bitmap.LoadBitmap(IDB_BMP_HRFULL);
    m_BitmapA.LoadBitmap(IDB_BMP_HRFULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_HRFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_HR::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
    if (isShift) {
        pStBitmap->SetBitmap((HBITMAP)m_BitmapS);
    } else if (isAlt) {
        pStBitmap->SetBitmap((HBITMAP)m_BitmapA);
    } else {
        pStBitmap->SetBitmap((HBITMAP)m_Bitmap);
    }
    m_RenewAllDisp = TRUE;
}

/**
 * @brief CHARFORMAT構築処理
 */
void CIWnnLanguage_HR::BuildCharFormat(CHARFORMAT& charFormat) {
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = ANSI_CHARSET;
    charFormat.yHeight  = 14 * 20;
    memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
    MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, m_szFont, (int)strlen(m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief トグルON判定処理
 * @param CString   allString
 * @return BOOL
 */
BOOL CIWnnLanguage_HR::_IsToggleON() {
    BOOL bRet = FALSE;

    if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
}
