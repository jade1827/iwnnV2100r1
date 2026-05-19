// @file IWnnLanguage_RU.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_RU.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


const CString	CIWnnLanguage_RU::m_KeyMap  = _T("1234567890ÑzÑàÑÖÑ{ÑuÑ~ÑsÑäÑãÑxÑÜÑçÑrÑpÑÅÑÇÑÄÑ|Ñt||ÑëÑâÑÉÑ}ÑyÑÑÑéÑqÑê|\\ÑwÑv |ÑèÑáÑå|"); // '|'ÇÕñ≥å¯Ç‡ÇµÇ≠ÇÕã@î\ÉLÅ[
const CString	CIWnnLanguage_RU::m_KeyMapA = _T("!\"áÇ;%:?*()ÑJÑWÑTÑKÑEÑNÑCÑYÑZÑHÑUÑ\ÑBÑ@ÑPÑQÑOÑLÑD||Ñ`ÑXÑRÑMÑIÑSÑ]ÑAÑ_|/ÑGÑF |Ñ^,.|");

const CString	CIWnnLanguage_RU::m_KeyMapS = _T("!\"áÇ;%:?*()ÑJÑWÑTÑKÑEÑNÑCÑYÑZÑHÑUÑ\ÑBÑ@ÑPÑQÑOÑLÑD||Ñ`ÑXÑRÑMÑIÑSÑ]ÑAÑ_|/ÑGÑF |Ñ^ÑVÑ[|");

char CIWnnLanguage_RU::m_szFont[] = DEF_FONT_RU;

/**
 * @brief ÉfÉtÉHÉãÉgÉRÉìÉXÉgÉâÉNÉ^
 */
CIWnnLanguage_RU::CIWnnLanguage_RU()
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_RU_FULL;
	m_LangMode      = LANGID_EN;
	m_LangText      = _T("Russian Full Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");

	s_qwertyAlpha
		= _T("1234567890QWERTYUIOPASDFGHJKL||ZXCVBNM,.|[|\x1D  \x1C||\x5D|||");

	m_DlgButtonIndex = -1;
	m_BytesPerLetter = 2;

	m_CandidateListLength = 50;

	LoadBitmap();
}

/**
 * @brief ÉfÉXÉgÉâÉNÉ^
 */
CIWnnLanguage_RU::~CIWnnLanguage_RU()
{
}

/**
 * @brief é´èëÉçÅ[Éhèàóù
 */
void CIWnnLanguage_RU::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASSå^Ç…ÉLÉÉÉXÉg */
    wfc = (WFC_CLASS *)pWfcClass;

    /* é´èëÉçÅ[Éh */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_RU);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_ru, CHARSET_TABLE_RU_CNT, NULL, 0, NULL, 0);

    wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_ru, LETTERSET_TABLE_RU_CNT);

    /* åæåÍê›íË éwíË */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ÉrÉbÉgÉ}ÉbÉvÉäÉ\Å[ÉXì«Ç›çûÇ›èàóù
 */
void CIWnnLanguage_RU::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_RUFULL);
	m_BitmapA.LoadBitmap(IDB_BMP_RUFULL_A);
	m_BitmapS.LoadBitmap(IDB_BMP_RUFULL_S);
}

/**
 * @brief îwåiâÊëúê›íËèàóù
 */
void CIWnnLanguage_RU::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
 * @brief CHARFORMATç\ízèàóù
 */
void CIWnnLanguage_RU::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = ANSI_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_RU::m_szFont, (int)strlen(CIWnnLanguage_RU::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief É{É^ÉìÉäÉäÅ[ÉXèàóù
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
WCHAR CIWnnLanguage_RU::_CharacterKey(WFC_UINT8* pWfcClass,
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
	BOOL     preShift      = isShift;   // SHIFTíÜ
	BOOL     preAlt        = isAlt;     // ALTíÜ
	WCHAR    aLetter       = 0x0000;
	CString  allString;

	if (m_IsCandidateSelecting) {
		// åÛï‚ëIëíÜÇÃï∂éöì¸óÕ
		// Å®ämíËÅAà¯Ç´ë±Ç´ï∂éöì¸óÕ
		FixString(pWfcClass,
				fixedString,
				selectingString,
				convertedString,
				yomiFixedString,
				yomiUnspecifiedString,
				selectingYomiLength,
				processMode);
	}

	if (isShift) {
		isShift = FALSE;
		isAlt   = FALSE;
		aLetter = m_KeyMapS[m_DlgButtonIndex];
	}
	else if (isAlt) {
		isShift = FALSE;
		isAlt   = FALSE;
		aLetter = m_KeyMapA[m_DlgButtonIndex];
	}
	else {
		aLetter = m_KeyMap[m_DlgButtonIndex];
	}

	if (aLetter == IWNNS_IGNORE_CHAR) {
		aLetter = 0x0000;
	}
	else {
		convertedString  += aLetter;

		if( (aLetter == 0x0020) 
		 && (processMode == IWNNS_PROMODE_PREDICTION)) {
			/*
			 * PREDICTIONÉÇÅ[ÉhÇ≈ì¸óÕï∂éöÇ™ÉXÉyÅ[ÉXÇÃèÍçá
			 */
			_TrimAutoSpace(fixedString);
			FixString(pWfcClass,
					fixedString,
					selectingString,
					convertedString,
					yomiFixedString,
					yomiUnspecifiedString,
					selectingYomiLength,
					processMode);
			_TrimAutoSpace(fixedString);
		}
		else if(_IsPunct(aLetter) == TRUE) {
			selectingString     += convertedString;
			selectingYomiLength  = selectingString.GetLength();
			yomiFixedString      = selectingString;
			convertedString.Empty();

			_TrimAutoSpace(fixedString);
			FixString(pWfcClass,
					fixedString,
					selectingString,
					convertedString,
					yomiFixedString,
					yomiUnspecifiedString,
					selectingYomiLength,
					processMode);

		}
		else {
			_ResetAutoSpace();
		}
	}

	if( (IsOpeningSentence(fixedString,
					selectingString,
					convertedString,
					yomiUnspecifiedString) == TRUE)
	 && (processMode == IWNNS_PROMODE_PREDICTION)) {
		isShift = TRUE;
		isAlt   = FALSE;
	}

	if( (isShift != preShift)
	 || (isAlt   != preAlt)) {
		SetBitmap(isShift, isAlt, pStBitmap);
	}

	return aLetter;
}

