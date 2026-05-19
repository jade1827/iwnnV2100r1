// @file IWnnLanguage_SR.cpp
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
#include "IWnnLanguage_SR.h"
#include "IWnnLanguage_HR.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_SR::m_ToggleSetting = TRUE;
char CIWnnLanguage_SR::m_szFont[]      = DEF_FONT_SR;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_SR::CIWnnLanguage_SR() : CIWnnLanguage() {
    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap       = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
    m_KeyMapA      = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");
    m_KeyMapS      = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

}

/**
 * @brief セルビア語 -ラテン文字- フルキーボードコンストラクタ
 */
CIWnnLanguage_SR::CIWnnLanguage_SR(CDirector_latin director) : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_SR_LATIN_FULL;
    m_LangMode     = LANGID_SR;
    m_LangText     = _T("Serubian latin Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,|||-+  ´@?|");
    m_KeyMap.SetAt(10, 0x0161);
    m_KeyMap.SetAt(11, 0x0111);
    m_KeyMap.SetAt(15, 0x007A);

    m_KeyMap.SetAt(31, 0x0107);
    m_KeyMap.SetAt(32, 0x010D);
    m_KeyMap.SetAt(38, 0x017E);

    m_KeyMap.SetAt(46, 0x002C);
    m_KeyMap.SetAt(47, 0x002E);

    m_KeyMapA = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,|||-+  ´@?|");
    m_KeyMapA.SetAt(10, 0x0161);
    m_KeyMapA.SetAt(11, 0x0111);
    m_KeyMapA.SetAt(15, 0x007A);

    m_KeyMapA.SetAt(31, 0x0107);
    m_KeyMapA.SetAt(32, 0x010D);
    m_KeyMapA.SetAt(38, 0x017E);

    m_KeyMapA.SetAt(46, 0x002C);
    m_KeyMapA.SetAt(47, 0x002E);

    m_KeyMapS = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;|||_*  `'||");
    m_KeyMapS.SetAt(10, 0x0160);
    m_KeyMapS.SetAt(11, 0x0110);
    m_KeyMapS.SetAt(15, 0x005A);

    m_KeyMapS.SetAt(31, 0x0106);
    m_KeyMapS.SetAt(32, 0x010C);
    m_KeyMapS.SetAt(38, 0x017D);

    m_KeyMapS.SetAt(46, 0x003B);
    m_KeyMapS.SetAt(47, 0x003A);
    m_KeyMapS.SetAt(48, 0x0027);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief セルビア語 -キリル文字- フルキーボードコンストラクタ
 */
CIWnnLanguage_SR::CIWnnLanguage_SR(CDirector_cyrillic director) : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_SR_CYRILLIC_FULL;
    m_LangMode     = LANGID_SR;
    m_LangText     = _T("Serubian cyrillic Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
    m_KeyMap.SetAt(10, 0x0459);
    m_KeyMap.SetAt(11, 0x045A);
    m_KeyMap.SetAt(12, 0x0435);
    m_KeyMap.SetAt(13, 0x0440);
    m_KeyMap.SetAt(14, 0x0442);
    m_KeyMap.SetAt(15, 0x0437);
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
    m_KeyMap.SetAt(26, 0x0458);
    m_KeyMap.SetAt(27, 0x043A);
    m_KeyMap.SetAt(28, 0x043B);

    m_KeyMap.SetAt(31, 0x045F);
    m_KeyMap.SetAt(32, 0x0446);
    m_KeyMap.SetAt(33, 0x0432);
    m_KeyMap.SetAt(34, 0x0431);
    m_KeyMap.SetAt(35, 0x043D);
    m_KeyMap.SetAt(36, 0x043C);
    m_KeyMap.SetAt(37, 0x0447);
    m_KeyMap.SetAt(38, 0x045B);
    m_KeyMap.SetAt(39, 0x0436);

    m_KeyMap.SetAt(41, 0x0448);
    m_KeyMap.SetAt(42, 0x0452);
    m_KeyMap.SetAt(46, 0x002C);
    m_KeyMap.SetAt(47, 0x002E);

    m_KeyMapA = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,.||-+  ´@?|");
    m_KeyMapA.SetAt(10, 0x0459);
    m_KeyMapA.SetAt(11, 0x045A);
    m_KeyMapA.SetAt(12, 0x0435);
    m_KeyMapA.SetAt(13, 0x0440);
    m_KeyMapA.SetAt(14, 0x0442);
    m_KeyMapA.SetAt(15, 0x0437);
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
    m_KeyMapA.SetAt(26, 0x0458);
    m_KeyMapA.SetAt(27, 0x043A);
    m_KeyMapA.SetAt(28, 0x043B);

    m_KeyMapA.SetAt(31, 0x045F);
    m_KeyMapA.SetAt(32, 0x0446);
    m_KeyMapA.SetAt(33, 0x0432);
    m_KeyMapA.SetAt(34, 0x0431);
    m_KeyMapA.SetAt(35, 0x043D);
    m_KeyMapA.SetAt(36, 0x043C);
    m_KeyMapA.SetAt(37, 0x0447);
    m_KeyMapA.SetAt(38, 0x045B);
    m_KeyMapA.SetAt(39, 0x0436);

    m_KeyMapA.SetAt(41, 0x0448);
    m_KeyMapA.SetAt(42, 0x0452);
    m_KeyMapA.SetAt(46, 0x002C);
    m_KeyMapA.SetAt(47, 0x002E);

    m_KeyMapS = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;:||_*  `'||");
    m_KeyMapS.SetAt(10, 0x0409);
    m_KeyMapS.SetAt(11, 0x040A);
    m_KeyMapS.SetAt(12, 0x0415);
    m_KeyMapS.SetAt(13, 0x0420);
    m_KeyMapS.SetAt(14, 0x0422);
    m_KeyMapS.SetAt(15, 0x0417);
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
    m_KeyMapS.SetAt(26, 0x0408);
    m_KeyMapS.SetAt(27, 0x041A);
    m_KeyMapS.SetAt(28, 0x041B);

    m_KeyMapS.SetAt(31, 0x040F);
    m_KeyMapS.SetAt(32, 0x0426);
    m_KeyMapS.SetAt(33, 0x0412);
    m_KeyMapS.SetAt(34, 0x0411);
    m_KeyMapS.SetAt(35, 0x041D);
    m_KeyMapS.SetAt(36, 0x041C);
    m_KeyMapS.SetAt(37, 0x0427);
    m_KeyMapS.SetAt(38, 0x040B);
    m_KeyMapS.SetAt(39, 0x0416);

    m_KeyMapS.SetAt(41, 0x0428);
    m_KeyMapS.SetAt(42, 0x0402);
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
CIWnnLanguage_SR::~CIWnnLanguage_SR() {
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_SR::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS*)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    if (m_Lang == LANG_TYPE_SR_LATIN_FULL) {
        wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_SR_LATIN);
    } else {
        wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_SR_CYRILLIC);
    }

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    if (m_Lang == LANG_TYPE_SR_LATIN_FULL) {
        wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_cap_full, CHARSET_TABLE_CAP_FULL_CNT, NULL, 0, NULL, 0);
        wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_hr, LETTERSET_TABLE_HR_CNT);
    } else {
        wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_sr_cyrillic, CHARSET_TABLE_SR_CYRILLIC_CNT, NULL, 0, NULL, 0);
        wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_sr_cyrillic, LETTERSET_TABLE_SR_CYRILLIC_CNT);
    }

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}

/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_SR::LoadBitmap() {
    if (m_Lang == LANG_TYPE_SR_LATIN_FULL) {
        m_Bitmap.LoadBitmap(IDB_BMP_SRLATINFULL);
        m_BitmapA.LoadBitmap(IDB_BMP_SRLATINFULL_A);
        m_BitmapS.LoadBitmap(IDB_BMP_SRLATINFULL_S);
    } else {
        m_Bitmap.LoadBitmap(IDB_BMP_SRCYRILLICFULL);
        m_BitmapA.LoadBitmap(IDB_BMP_SRCYRILLICFULL_A);
        m_BitmapS.LoadBitmap(IDB_BMP_SRCYRILLICFULL_S);
    }
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_SR::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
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
void CIWnnLanguage_SR::BuildCharFormat(CHARFORMAT& charFormat) {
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
BOOL CIWnnLanguage_SR::_IsToggleON() {
    BOOL bRet = FALSE;

    if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
}
