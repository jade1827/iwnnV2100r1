// @file IWnnLanguage_HK_M_ten.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnLanguage_HK.h"
#include "IWnnLanguage_HK_M_ten.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_HK_M_ten::CIWnnLanguage_HK_M_ten()
	: CIWnnLanguage__ten()
{
	m_Lang          = LANG_TYPE_HK_JP10M;
	m_LangMode      = LANGID_HK;
	m_LangText      = _T("中国語(広東語)(繁体字)(jyutping) 10 Key Multi");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");

	m_KeyMap.SetSize(1);
	m_KeyMap.SetSize(12);
	m_KeyMap[0]      = _T( ".@-_/:~");
	m_KeyMap[1]      = _T( "abc");
	m_KeyMap[2]      = _T( "def");
	m_KeyMap[3]      = _T( "ghi");
	m_KeyMap[4]      = _T( "jkl");
	m_KeyMap[5]      = _T( "mno");
	m_KeyMap[6]      = _T( "pgrs");
	m_KeyMap[7]      = _T( "tuv");
	m_KeyMap[8]      = _T( "wxyz");
	m_KeyMap[9]      = _T( "，。？！、…－：；‘’“”");
	m_KeyMap[10]     = _T( " ");
	m_KeyMap[11]     = _T( "＃");

	LoadBitmap();
}


/**
 * @brief デストラクタ
 */
CIWnnLanguage_HK_M_ten::~CIWnnLanguage_HK_M_ten()
{
}


/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_HK_M_ten::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_ZH_HK);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_TOP_FREQ;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_HK_M_ten::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_CN10);
	m_BitmapA.LoadBitmap(IDB_BMP_CN10_A);
	m_BitmapS.LoadBitmap(IDB_BMP_CN10_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_HK_M_ten::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_HK_M_ten::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = CHINESEBIG5_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_HK::m_szFont, (int)strlen(CIWnnLanguage_HK::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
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
WCHAR CIWnnLanguage_HK_M_ten::_CharacterKey(WFC_UINT8* pWfcClass,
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
	WCHAR    aLetter  = 0;

	/**
	 * @todo 実装不明
	 */
	if (m_LastKey != m_DlgButtonIndex){ // 異なるキー
		m_LastKey = m_DlgButtonIndex;
		m_ToggleIndex = 0;
		//文字を足す
		if (m_DlgButtonIndex == 0 && yomiFixedString.GetLength() > 0) {
			convertedString += "'";
		}
		else {
			convertedString += m_KeyMap[m_LastKey][m_ToggleIndex];
		}
	}
	else { //同じキー（トグル）
		// 次の文字
		if(convertedString.IsEmpty() == TRUE) {
			/*
			 * convertedStringが空の場合、
			 * selectingString終端文字を抽出
			 */
			convertedString = selectingString.Right(1);
			selectingString.Delete(selectingString.GetLength() - 1);
		}
		m_ToggleIndex++;
		if(m_ToggleIndex == m_KeyMap[m_DlgButtonIndex].GetLength()) {
			m_ToggleIndex = 0;
		}
		// 最後の文字を入れ替え
		convertedString.Delete(convertedString.GetLength()-1);
		convertedString += m_KeyMap[m_LastKey][m_ToggleIndex];
	}

	return aLetter;
}

