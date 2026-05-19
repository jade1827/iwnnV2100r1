// @file IWnnLanguage_UK.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_UK.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_UK::m_ToggleSetting = TRUE;
char CIWnnLanguage_UK::m_szFont[] = DEF_FONT_UK;

/**
 * @brief ÉfÉtÉHÉãÉgÉRÉìÉXÉgÉâÉNÉ^
 */
CIWnnLanguage_UK::CIWnnLanguage_UK() : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_UK_FULL;
    m_LangMode     = LANGID_EN;
    m_LangText     = _T("Ukrainian Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890ÑzÑàÑÖÑ{ÑuÑ~ÑsÑäÑãÑxÑÜ?ÑrÑpÑÅÑÇÑÄÑ|Ñw||ÑëÑâÑÉÑ}ÑyÑÑÑéÑqÑê||-+  ,.?|"); // '|'ÇÕñ≥å¯Ç‡ÇµÇ≠ÇÕã@î\ÉLÅ[

    m_KeyMap.SetAt( 10, 0x0439);
    m_KeyMap.SetAt( 11, 0x0446);
    m_KeyMap.SetAt( 12, 0x0443);
    m_KeyMap.SetAt( 13, 0x043a);
    m_KeyMap.SetAt( 14, 0x0435);
    m_KeyMap.SetAt( 15, 0x043d);
    m_KeyMap.SetAt( 16, 0x0433);
    m_KeyMap.SetAt( 17, 0x0448);
    m_KeyMap.SetAt( 18, 0x0449);
    m_KeyMap.SetAt( 19, 0x0437);

    m_KeyMap.SetAt( 20, 0x0444);
    m_KeyMap.SetAt( 21, 0x0456);
    m_KeyMap.SetAt( 22, 0x0432);
    m_KeyMap.SetAt( 23, 0x0430);
    m_KeyMap.SetAt( 24, 0x043f);
    m_KeyMap.SetAt( 25, 0x0440);
    m_KeyMap.SetAt( 26, 0x043e);
    m_KeyMap.SetAt( 27, 0x043b);
    m_KeyMap.SetAt( 28, 0x0436);

    m_KeyMap.SetAt( 31, 0x044f);
    m_KeyMap.SetAt( 32, 0x0447);
    m_KeyMap.SetAt( 33, 0x0441);
    m_KeyMap.SetAt( 34, 0x043c);
    m_KeyMap.SetAt( 35, 0x0438);
    m_KeyMap.SetAt( 36, 0x0442);
    m_KeyMap.SetAt( 37, 0x044c);
    m_KeyMap.SetAt( 38, 0x0431);
    m_KeyMap.SetAt( 39, 0x044e);

    m_KeyMap.SetAt( 42, 0x002d);
    m_KeyMap.SetAt( 43, 0x002b);
    m_KeyMap.SetAt( 46, 0x002c);
    m_KeyMap.SetAt( 47, 0x002e);
    m_KeyMap.SetAt( 48, 0x003f);

    m_KeyMapA = _T("1234567890ÑzÑàÑÖÑ{ÑuÑ~ÑsÑäÑãÑxÑÜ?ÑrÑpÑÅÑÇÑÄÑ|Ñw||ÑëÑâÑÉÑ}ÑyÑÑÑéÑqÑê||-+  ,.?|"); // '|'ÇÕñ≥å¯Ç‡ÇµÇ≠ÇÕã@î\ÉLÅ[

    m_KeyMapA.SetAt( 10, 0x0439);
    m_KeyMapA.SetAt( 11, 0x0446);
    m_KeyMapA.SetAt( 12, 0x0443);
    m_KeyMapA.SetAt( 13, 0x043a);
    m_KeyMapA.SetAt( 14, 0x0435);
    m_KeyMapA.SetAt( 15, 0x043d);
    m_KeyMapA.SetAt( 16, 0x0433);
    m_KeyMapA.SetAt( 17, 0x0448);
    m_KeyMapA.SetAt( 18, 0x0449);
    m_KeyMapA.SetAt( 19, 0x0437);

    m_KeyMapA.SetAt( 20, 0x0444);
    m_KeyMapA.SetAt( 21, 0x0456);
    m_KeyMapA.SetAt( 22, 0x0432);
    m_KeyMapA.SetAt( 23, 0x0430);
    m_KeyMapA.SetAt( 24, 0x043f);
    m_KeyMapA.SetAt( 25, 0x0440);
    m_KeyMapA.SetAt( 26, 0x043e);
    m_KeyMapA.SetAt( 27, 0x043b);
    m_KeyMapA.SetAt( 28, 0x0436);

    m_KeyMapA.SetAt( 31, 0x044f);
    m_KeyMapA.SetAt( 32, 0x0447);
    m_KeyMapA.SetAt( 33, 0x0441);
    m_KeyMapA.SetAt( 34, 0x043c);
    m_KeyMapA.SetAt( 35, 0x0438);
    m_KeyMapA.SetAt( 36, 0x0442);
    m_KeyMapA.SetAt( 37, 0x044c);
    m_KeyMapA.SetAt( 38, 0x0431);
    m_KeyMapA.SetAt( 39, 0x044e);

    m_KeyMapA.SetAt( 42, 0x002d);
    m_KeyMapA.SetAt( 43, 0x002b);
    m_KeyMapA.SetAt( 46, 0x002c);
    m_KeyMapA.SetAt( 47, 0x002e);
    m_KeyMapA.SetAt( 48, 0x003f);

    m_KeyMapS = _T("!\"#$%&/()=ÑzÑàÑÖÑ{ÑuÑ~ÑsÑäÑãÑxÑÜ?ÑrÑpÑÅÑÇÑÄÑ|Ñw||ÑëÑâÑÉÑ}ÑyÑÑÑéÑqÑê||_*  ;:'|"); // '|'ÇÕñ≥å¯Ç‡ÇµÇ≠ÇÕã@î\ÉLÅ[

    m_KeyMapS.SetAt( 10, 0x0419);
    m_KeyMapS.SetAt( 11, 0x0426);
    m_KeyMapS.SetAt( 12, 0x0423);
    m_KeyMapS.SetAt( 13, 0x041a);
    m_KeyMapS.SetAt( 14, 0x0415);
    m_KeyMapS.SetAt( 15, 0x041d);
    m_KeyMapS.SetAt( 16, 0x0413);
    m_KeyMapS.SetAt( 17, 0x0428);
    m_KeyMapS.SetAt( 18, 0x0429);
    m_KeyMapS.SetAt( 19, 0x0417);

    m_KeyMapS.SetAt( 20, 0x0424);
    m_KeyMapS.SetAt( 21, 0x0406);
    m_KeyMapS.SetAt( 22, 0x0412);
    m_KeyMapS.SetAt( 23, 0x0410);
    m_KeyMapS.SetAt( 24, 0x041f);
    m_KeyMapS.SetAt( 25, 0x0420);
    m_KeyMapS.SetAt( 26, 0x041e);
    m_KeyMapS.SetAt( 27, 0x041b);
    m_KeyMapS.SetAt( 28, 0x0416);

    m_KeyMapS.SetAt( 31, 0x042f);
    m_KeyMapS.SetAt( 32, 0x0427);
    m_KeyMapS.SetAt( 33, 0x0421);
    m_KeyMapS.SetAt( 34, 0x041c);
    m_KeyMapS.SetAt( 35, 0x0418);
    m_KeyMapS.SetAt( 36, 0x0422);
    m_KeyMapS.SetAt( 37, 0x042c);
    m_KeyMapS.SetAt( 38, 0x0411);
    m_KeyMapS.SetAt( 39, 0x042e);

    m_KeyMapS.SetAt( 42, 0x005f);
    m_KeyMapS.SetAt( 43, 0x002a);
    m_KeyMapS.SetAt( 46, 0x003b);
    m_KeyMapS.SetAt( 47, 0x003a);
    m_KeyMapS.SetAt( 48, 0x0027);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief ÉfÉXÉgÉâÉNÉ^
 */
CIWnnLanguage_UK::~CIWnnLanguage_UK() {
}

/**
 * @brief é´èëÉçÅ[Éhèàóù
 */
void CIWnnLanguage_UK::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASSå^Ç…ÉLÉÉÉXÉg */
    wfc = (WFC_CLASS*)pWfcClass;

    /* é´èëÉçÅ[Éh */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_UK);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_uk, CHARSET_TABLE_UK_CNT, NULL, 0, NULL, 0);

    wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_uk, LETTERSET_TABLE_UK_CNT);

    /* åæåÍê›íË éwíË */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp = TRUE;
}

/**
 * @brief ÉrÉbÉgÉ}ÉbÉvÉäÉ\Å[ÉXì«Ç›çûÇ›èàóù
 */
void CIWnnLanguage_UK::LoadBitmap() {
    m_Bitmap.LoadBitmap(IDB_BMP_UKFULL);
    m_BitmapA.LoadBitmap(IDB_BMP_UKFULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_UKFULL_S);
}

/**
 * @brief îwåiâÊëúê›íËèàóù
 */
void CIWnnLanguage_UK::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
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
 * @brief CHARFORMATç\ízèàóù
 */
void CIWnnLanguage_UK::BuildCharFormat(CHARFORMAT& charFormat) {
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = ANSI_CHARSET;
    charFormat.yHeight  = 14 * 20;
    memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
    MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_EN::m_szFont, (int)strlen(CIWnnLanguage_EN::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief ÉgÉOÉãONîªíËèàóù
 * @param CString   allString
 * @return BOOL
 */
BOOL CIWnnLanguage_UK::_IsToggleON() {
    BOOL bRet = FALSE;

    if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
}
