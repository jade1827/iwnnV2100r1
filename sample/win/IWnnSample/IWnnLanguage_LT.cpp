// @file IWnnLanguage_LT.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_LT.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_LT::m_ToggleSetting = TRUE;
char CIWnnLanguage_LT::m_szFont[] = DEF_FONT_LT;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_LT::CIWnnLanguage_LT() : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_LT_FULL;
    m_LangMode     = LANGID_LT;
    m_LangText     = _T("Lithuanian Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm()||-+  ´@?|");
    m_KeyMap.SetAt(0, 0x0105);
    m_KeyMap.SetAt(1, 0x010D);
    m_KeyMap.SetAt(2, 0x0119);
    m_KeyMap.SetAt(3, 0x0117);
    m_KeyMap.SetAt(4, 0x012F);
    m_KeyMap.SetAt(5, 0x0161);
    m_KeyMap.SetAt(6, 0x0173);
    m_KeyMap.SetAt(7, 0x016B);
    m_KeyMap.SetAt(8, 0x017E);
    m_KeyMap.SetAt(9, 0x20AC);

    m_KeyMap.SetAt(41, 0x002D);
    m_KeyMap.SetAt(42, 0x002E);
    m_KeyMap.SetAt(43, 0x002C);
    m_KeyMap.SetAt(46, 0x003B);
    m_KeyMap.SetAt(47, 0x0021);
    m_KeyMap.SetAt(48, 0x003F);

    m_KeyMapA = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm()||-+  ´@?|");

    m_KeyMapA.SetAt(0, 0x0105);
    m_KeyMapA.SetAt(1, 0x010D);
    m_KeyMapA.SetAt(2, 0x0119);
    m_KeyMapA.SetAt(3, 0x0117);
    m_KeyMapA.SetAt(4, 0x012F);
    m_KeyMapA.SetAt(5, 0x0161);
    m_KeyMapA.SetAt(6, 0x0173);
    m_KeyMapA.SetAt(7, 0x016B);
    m_KeyMapA.SetAt(8, 0x017E);
    m_KeyMapA.SetAt(9, 0x20AC);

    m_KeyMapA.SetAt(41, 0x002D);
    m_KeyMapA.SetAt(42, 0x002E);
    m_KeyMapA.SetAt(43, 0x002C);
    m_KeyMapA.SetAt(46, 0x003B);
    m_KeyMapA.SetAt(47, 0x0021);
    m_KeyMapA.SetAt(48, 0x003F);

    m_KeyMapS = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM<>||_*  `'||");
	
    m_KeyMapS.SetAt(0, 0x0104);
    m_KeyMapS.SetAt(1, 0x010C);
    m_KeyMapS.SetAt(2, 0x0118);
    m_KeyMapS.SetAt(3, 0x0116);
    m_KeyMapS.SetAt(4, 0x012E);
    m_KeyMapS.SetAt(5, 0x0160);
    m_KeyMapS.SetAt(6, 0x0172);
    m_KeyMapS.SetAt(7, 0x016A);
    m_KeyMapS.SetAt(8, 0x017D);
    m_KeyMapS.SetAt(9, 0x0022);
    
    m_KeyMapS.SetAt(41, 0x0026);
    m_KeyMapS.SetAt(42, 0x0025);
    m_KeyMapS.SetAt(43, 0x005E);
    m_KeyMapS.SetAt(46, 0x002F);
    m_KeyMapS.SetAt(47, 0x005F);
    m_KeyMapS.SetAt(48, 0x002A);


    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_LT::~CIWnnLanguage_LT() {
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_LT::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS*)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_LT);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_cap_full, CHARSET_TABLE_CAP_FULL_CNT, NULL, 0, NULL, 0);

    wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_lt, LETTERSET_TABLE_LT_CNT);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp = TRUE;
}

/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_LT::LoadBitmap() {
    m_Bitmap.LoadBitmap(IDB_BMP_LTFULL);
    m_BitmapA.LoadBitmap(IDB_BMP_LTFULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_LTFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_LT::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
    if (isShift) {
        pStBitmap->SetBitmap((HBITMAP)m_BitmapS);
    } else if (isAlt) {
        pStBitmap->SetBitmap((HBITMAP)m_BitmapA);
    } else {
        pStBitmap->SetBitmap((HBITMAP)m_Bitmap);
    }
    m_RenewAllDisp   = TRUE;
}

/**
 * @brief CHARFORMAT構築処理
 */
void CIWnnLanguage_LT::BuildCharFormat(CHARFORMAT& charFormat) {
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
BOOL CIWnnLanguage_LT::_IsToggleON() {
    BOOL bRet = FALSE;

    if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if(CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
}
