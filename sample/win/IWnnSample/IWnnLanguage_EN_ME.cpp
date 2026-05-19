// @file IWnnLanguage_EN_ME.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_EN_ME.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//BOOL   CIWnnLanguage_EN_ME::m_ToggleSetting = TRUE;
char  CIWnnLanguage_EN_ME::m_szFont[] = DEF_FONT_EN_ME;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_EN_ME::CIWnnLanguage_EN_ME()
    : CIWnnLanguage()
{
    m_Lang          = LANG_TYPE_EN_ME_FULL;
    m_LangMode      = LANGID_EN_ME;
    m_LangText      = _T("ME English Full Key");

    m_CandModeText  = _T("Prediction");
    m_SoftKeyLT     = _T("Conversion");
    m_SoftKeyLB     = _T("");
    m_SoftKeyRT     = _T("");
    m_SoftKeyRB     = _T("");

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
CIWnnLanguage_EN_ME::~CIWnnLanguage_EN_ME()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_EN_ME::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_EN_ME);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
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
void CIWnnLanguage_EN_ME::LoadBitmap()
{
    m_Bitmap.LoadBitmap(IDB_BMP_ENFULL);
    m_BitmapA.LoadBitmap(IDB_BMP_ENFULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_ENFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_EN_ME::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_EN_ME::BuildCharFormat(CHARFORMAT& charFormat)
{
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = ANSI_CHARSET;
    charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_EN::m_szFont, (int)strlen(CIWnnLanguage_EN::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

///**
// * @brief トグルON判定処理
// * @param CString   allString
// * @return BOOL
// */
//BOOL CIWnnLanguage_EN_ME::_IsToggleON()
//{
//	BOOL   bRet = FALSE;
//
//	if(CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
//		bRet = TRUE;
//	}
//	else if(CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
//		bRet = m_ToggleSetting;
//	}
//
//	return bRet;
//}

