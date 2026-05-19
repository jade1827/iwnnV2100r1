// @file IWnnLanguage_BG.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_BG.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_BG::m_ToggleSetting = TRUE;
char CIWnnLanguage_BG::m_szFont[] = DEF_FONT_BG;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_BG::CIWnnLanguage_BG() : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_BG_FULL;
    m_LangMode     = LANGID_BG;
    m_LangText     = _T("Bulgarian Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
    m_KeyMap.SetAt(10, 0x044F);
    m_KeyMap.SetAt(11, 0x0448);
    m_KeyMap.SetAt(12, 0x0435);
    m_KeyMap.SetAt(13, 0x0440);
    m_KeyMap.SetAt(14, 0x0442);
    m_KeyMap.SetAt(15, 0x044A);
    m_KeyMap.SetAt(16, 0x0443);
    m_KeyMap.SetAt(17, 0x0438);
    m_KeyMap.SetAt(18, 0x043E);
    m_KeyMap.SetAt(19, 0x043F);

    m_KeyMap.SetAt(20, 0x0430);
    m_KeyMap.SetAt(21, 0x0441);
    m_KeyMap.SetAt(22, 0x0434);
    m_KeyMap.SetAt(23, 0x0444);
    m_KeyMap.SetAt(24, 0x0433);
    m_KeyMap.SetAt(25, 0x0445);
    m_KeyMap.SetAt(26, 0x0439);
    m_KeyMap.SetAt(27, 0x043A);
    m_KeyMap.SetAt(28, 0x043B);

    m_KeyMap.SetAt(31, 0x0437);
    m_KeyMap.SetAt(32, 0x0436);
    m_KeyMap.SetAt(33, 0x0446);
    m_KeyMap.SetAt(34, 0x0432);
    m_KeyMap.SetAt(35, 0x0431);
    m_KeyMap.SetAt(36, 0x043D);
    m_KeyMap.SetAt(37, 0x043C);
    m_KeyMap.SetAt(38, 0x0449);
    m_KeyMap.SetAt(39, 0x0447);

    m_KeyMap.SetAt(42, 0x044C);
    m_KeyMap.SetAt(43, 0x044E);
    m_KeyMap.SetAt(46, 0x002F);
    m_KeyMap.SetAt(47, 0x002C);
    m_KeyMap.SetAt(48, 0x002E);

    m_KeyMapA = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
    m_KeyMapA.SetAt(10, 0x044F);
    m_KeyMapA.SetAt(11, 0x0448);
    m_KeyMapA.SetAt(12, 0x0435);
    m_KeyMapA.SetAt(13, 0x0440);
    m_KeyMapA.SetAt(14, 0x0442);
    m_KeyMapA.SetAt(15, 0x044A);
    m_KeyMapA.SetAt(16, 0x0443);
    m_KeyMapA.SetAt(17, 0x0438);
    m_KeyMapA.SetAt(18, 0x043E);
    m_KeyMapA.SetAt(19, 0x043F);

    m_KeyMapA.SetAt(20, 0x0430);
    m_KeyMapA.SetAt(21, 0x0441);
    m_KeyMapA.SetAt(22, 0x0434);
    m_KeyMapA.SetAt(23, 0x0444);
    m_KeyMapA.SetAt(24, 0x0433);
    m_KeyMapA.SetAt(25, 0x0445);
    m_KeyMapA.SetAt(26, 0x0439);
    m_KeyMapA.SetAt(27, 0x043A);
    m_KeyMapA.SetAt(28, 0x043B);

    m_KeyMapA.SetAt(31, 0x0437);
    m_KeyMapA.SetAt(32, 0x0436);
    m_KeyMapA.SetAt(33, 0x0446);
    m_KeyMapA.SetAt(34, 0x0432);
    m_KeyMapA.SetAt(35, 0x0431);
    m_KeyMapA.SetAt(36, 0x043D);
    m_KeyMapA.SetAt(37, 0x043C);
    m_KeyMapA.SetAt(38, 0x0449);
    m_KeyMapA.SetAt(39, 0x0447);

    m_KeyMapA.SetAt(42, 0x044C);
    m_KeyMapA.SetAt(43, 0x044E);
    m_KeyMapA.SetAt(46, 0x002F);
    m_KeyMapA.SetAt(47, 0x002C);
    m_KeyMapA.SetAt(48, 0x002E);

    m_KeyMapS = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");
    m_KeyMapS.SetAt( 0, 0x0021);
    m_KeyMapS.SetAt( 1, 0x0040);
    m_KeyMapS.SetAt( 2, 0x2116);
    m_KeyMapS.SetAt( 3, 0x0024);
    m_KeyMapS.SetAt( 4, 0x0025);
    m_KeyMapS.SetAt( 5, 0x20AC);
    m_KeyMapS.SetAt( 6, 0x201E);
    m_KeyMapS.SetAt( 7, 0x002A);
    m_KeyMapS.SetAt( 8, 0x0028);
    m_KeyMapS.SetAt( 9, 0x0029);

    m_KeyMapS.SetAt(10, 0x042F);
    m_KeyMapS.SetAt(11, 0x0428);
    m_KeyMapS.SetAt(12, 0x0415);
    m_KeyMapS.SetAt(13, 0x0420);
    m_KeyMapS.SetAt(14, 0x0422);
    m_KeyMapS.SetAt(15, 0x042A);
    m_KeyMapS.SetAt(16, 0x0423);
    m_KeyMapS.SetAt(17, 0x0418);
    m_KeyMapS.SetAt(18, 0x041E);
    m_KeyMapS.SetAt(19, 0x041F);

    m_KeyMapS.SetAt(20, 0x0410);
    m_KeyMapS.SetAt(21, 0x0421);
    m_KeyMapS.SetAt(22, 0x0414);
    m_KeyMapS.SetAt(23, 0x0424);
    m_KeyMapS.SetAt(24, 0x0413);
    m_KeyMapS.SetAt(25, 0x0425);
    m_KeyMapS.SetAt(26, 0x0419);
    m_KeyMapS.SetAt(27, 0x041A);
    m_KeyMapS.SetAt(28, 0x041B);

    m_KeyMapS.SetAt(31, 0x0417);
    m_KeyMapS.SetAt(32, 0x0416);
    m_KeyMapS.SetAt(33, 0x0426);
    m_KeyMapS.SetAt(34, 0x0412);
    m_KeyMapS.SetAt(35, 0x0411);
    m_KeyMapS.SetAt(36, 0x041D);
    m_KeyMapS.SetAt(37, 0x041C);
    m_KeyMapS.SetAt(38, 0x0429);
    m_KeyMapS.SetAt(39, 0x0427);

    m_KeyMapS.SetAt(42, 0x042C);
    m_KeyMapS.SetAt(43, 0x042E);
    m_KeyMapS.SetAt(46, 0x002B);
    m_KeyMapS.SetAt(47, 0x002D);
    m_KeyMapS.SetAt(48, 0x002E);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_BG::~CIWnnLanguage_BG() {
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_BG::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS*)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_BG);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_bg, CHARSET_TABLE_BG_CNT, NULL, 0, NULL, 0);

    wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_bg, LETTERSET_TABLE_BG_CNT);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp = TRUE;
}

/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_BG::LoadBitmap() {
    m_Bitmap.LoadBitmap(IDB_BMP_BGFULL);
    m_BitmapA.LoadBitmap(IDB_BMP_BGFULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_BGFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_BG::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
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
void CIWnnLanguage_BG::BuildCharFormat(CHARFORMAT& charFormat) {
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
BOOL CIWnnLanguage_BG::_IsToggleON() {
    BOOL bRet = FALSE;

    if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
}
