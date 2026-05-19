// @file IWnnLanguage_GR.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_GR.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL   CIWnnLanguage_GR::m_ToggleSetting = TRUE;
char  CIWnnLanguage_GR::m_szFont[] = DEF_FONT_GR;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_GR::CIWnnLanguage_GR()
    : CIWnnLanguage()
{
    m_Lang          = LANG_TYPE_GR_FULL;
    m_LangMode      = LANGID_GR;
    m_LangText      = _T("Greek Full Key");

    m_CandModeText  = _T("Prediction");
    m_SoftKeyLT     = _T("Conversion");
    m_SoftKeyLB     = _T("");
    m_SoftKeyRT     = _T("");
    m_SoftKeyRB     = _T("");

    m_KeyMap        = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm||||-+  ,.?|");
	m_KeyMap.SetAt(10, 0x003B);
	m_KeyMap.SetAt(11, 0x03C2);
	m_KeyMap.SetAt(12, 0x03B5);
	m_KeyMap.SetAt(13, 0x03C1);
	m_KeyMap.SetAt(14, 0x03C4);
	m_KeyMap.SetAt(15, 0x03C5);
	m_KeyMap.SetAt(16, 0x03B8);
	m_KeyMap.SetAt(17, 0x03B9);
	m_KeyMap.SetAt(18, 0x03BF);
	m_KeyMap.SetAt(19, 0x03C0);

	m_KeyMap.SetAt(20, 0x03B1);
	m_KeyMap.SetAt(21, 0x03C3);
	m_KeyMap.SetAt(22, 0x03B4);
	m_KeyMap.SetAt(23, 0x03C6);
	m_KeyMap.SetAt(24, 0x03B3);
	m_KeyMap.SetAt(25, 0x03B7);
	m_KeyMap.SetAt(26, 0x03BE);
	m_KeyMap.SetAt(27, 0x03BA);
	m_KeyMap.SetAt(28, 0x03BB);

	m_KeyMap.SetAt(31, 0x03B6);
	m_KeyMap.SetAt(32, 0x03C7);
	m_KeyMap.SetAt(33, 0x03C8);
	m_KeyMap.SetAt(34, 0x03C9);
	m_KeyMap.SetAt(35, 0x03B2);
	m_KeyMap.SetAt(36, 0x03BD);
	m_KeyMap.SetAt(37, 0x03BC);
	m_KeyMap.SetAt(38, 0x03CA);
	m_KeyMap.SetAt(39, 0x03CB);

    m_KeyMapA        = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm||||-+  ,.?|");
	m_KeyMapA.SetAt(10, 0x003B);
	m_KeyMapA.SetAt(11, 0x03C2);
	m_KeyMapA.SetAt(12, 0x03B5);
	m_KeyMapA.SetAt(13, 0x03C1);
	m_KeyMapA.SetAt(14, 0x03C4);
	m_KeyMapA.SetAt(15, 0x03C5);
	m_KeyMapA.SetAt(16, 0x03B8);
	m_KeyMapA.SetAt(17, 0x03B9);
	m_KeyMapA.SetAt(18, 0x03BF);
	m_KeyMapA.SetAt(19, 0x03C0);

	m_KeyMapA.SetAt(20, 0x03B1);
	m_KeyMapA.SetAt(21, 0x03C3);
	m_KeyMapA.SetAt(22, 0x03B4);
	m_KeyMapA.SetAt(23, 0x03C6);
	m_KeyMapA.SetAt(24, 0x03B3);
	m_KeyMapA.SetAt(25, 0x03B7);
	m_KeyMapA.SetAt(26, 0x03BE);
	m_KeyMapA.SetAt(27, 0x03BA);
	m_KeyMapA.SetAt(28, 0x03BB);

	m_KeyMapA.SetAt(31, 0x03B6);
	m_KeyMapA.SetAt(32, 0x03C7);
	m_KeyMapA.SetAt(33, 0x03C8);
	m_KeyMapA.SetAt(34, 0x03C9);
	m_KeyMapA.SetAt(35, 0x03B2);
	m_KeyMapA.SetAt(36, 0x03BD);
	m_KeyMapA.SetAt(37, 0x03BC);
	m_KeyMapA.SetAt(38, 0x03CA);
	m_KeyMapA.SetAt(39, 0x03CB);

    m_KeyMapS       = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM||||_*  ||'|");
	m_KeyMapS.SetAt(10, 0x003A);
	m_KeyMapS.SetAt(11, 0x03C2);
	m_KeyMapS.SetAt(12, 0x0395);
	m_KeyMapS.SetAt(13, 0x03A1);
	m_KeyMapS.SetAt(14, 0x03A4);
	m_KeyMapS.SetAt(15, 0x03A5);
	m_KeyMapS.SetAt(16, 0x0398);
	m_KeyMapS.SetAt(17, 0x0399);
	m_KeyMapS.SetAt(18, 0x039F);
	m_KeyMapS.SetAt(19, 0x03A0);

	m_KeyMapS.SetAt(20, 0x0391);
	m_KeyMapS.SetAt(21, 0x03A3);
	m_KeyMapS.SetAt(22, 0x0394);
	m_KeyMapS.SetAt(23, 0x03A6);
	m_KeyMapS.SetAt(24, 0x0393);
	m_KeyMapS.SetAt(25, 0x0397);
	m_KeyMapS.SetAt(26, 0x039E);
	m_KeyMapS.SetAt(27, 0x039A);
	m_KeyMapS.SetAt(28, 0x039B);

	m_KeyMapS.SetAt(31, 0x0396);
	m_KeyMapS.SetAt(32, 0x03A7);
	m_KeyMapS.SetAt(33, 0x03A8);
	m_KeyMapS.SetAt(34, 0x03A9);
	m_KeyMapS.SetAt(35, 0x0392);
	m_KeyMapS.SetAt(36, 0x039D);
	m_KeyMapS.SetAt(37, 0x039C);
	m_KeyMapS.SetAt(38, 0x03AA);
	m_KeyMapS.SetAt(39, 0x03AB);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_GR::~CIWnnLanguage_GR()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_GR::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_GR);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_GR::LoadBitmap()
{
    m_Bitmap.LoadBitmap(IDB_BMP_GRFULL);
    m_BitmapA.LoadBitmap(IDB_BMP_GRFULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_GRFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_GR::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_GR::BuildCharFormat(CHARFORMAT& charFormat)
{
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = ANSI_CHARSET;
    charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_EN::m_szFont, (int)strlen(CIWnnLanguage_EN::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief トグルON判定処理
 * @param CString   allString
 * @return BOOL
 */
BOOL CIWnnLanguage_GR::_IsToggleON()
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

