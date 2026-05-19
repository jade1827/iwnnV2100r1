// @file IWnnLanguage_CN.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_CN.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


char CIWnnLanguage_CN::m_szFont[] = DEF_FONT_CN;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_CN::CIWnnLanguage_CN()
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_CN_FULL;
	m_LangMode      = LANGID_CN;
	m_LangText      = _T("中国語(簡体字)(PinYin) Full Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("Correct");

	m_KeyMap        = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm，。|@|/  |'？||||");
	m_KeyMapA       = _T("！”＃＄％＾＆＊（）｜～“‘｛｝＿－＋＝|＼’［］＜＞；：|||||||||、．|＠|／  |″？||||");
	m_KeyMapS       = _T("1234567890QWERTYUIOPASDFGHJKL||ZXCVBNM||||||    ||||||");

	m_DlgButtonIndex = -1;

	m_BytesPerLetter = 2;

	m_CandidateListLength = 30;

	LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_CN::~CIWnnLanguage_CN()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_CN::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_ZH_CN_P);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = WFC_OPTION_RENBUN;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_COMPOUND_WORD;
    dic_set_option.initial_flg  = WFC_INITIAL_ON;
    dic_set_option.initial_strings = initial_string_cn;
    memcpy(dic_set_option.tone_char, tone_char_cn_full, sizeof(tone_char_cn_full));

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, NULL, 0, (WFC_FUZZYSET*)initial_fuzzyset_table_cn, initial_fuzzyset_table_cn_cnt, (WFC_FUZZYSET*)final_fuzzyset_table_cn, final_fuzzyset_table_cn_cnt);

    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_CN::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_CNFULL);
	m_BitmapA.LoadBitmap(IDB_BMP_CNFULL_A);
	m_BitmapS.LoadBitmap(IDB_BMP_CNFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_CN::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_CN::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = GB2312_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_CN::m_szFont, (int)strlen(CIWnnLanguage_CN::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief 候補取得処理
 */
void CIWnnLanguage_CN::GetCandidates(WFC_UINT8 *pWfcClass,
		CString    yomi,
		int        delimIdx,
		int&       yomiLen,
		CString&   selStr,
		CString&   convStr,
		int        stroke_min,
		int        stroke_max,
		int        processMode)
{
	int         nextIndex    = 0;
	int         size         = 0;
	int         i            = 0;
	int         ret          = 0, seg_cnt;
    WFC_CONVERSION_OPTION conv_option;
	WFC_UINT16  buff[56];
	CString     tmp;
	CString     newConv;
	BOOL        foundCand = FALSE;
	CString     tmpyomi = "";

    memset(&conv_option, 0x00, sizeof(WFC_CONVERSION_OPTION));

	// yomiを読みとして候補取得し(文節区切り指定deimIdx)、
	// 結果のうち最初の文節の長さ＝selLenと、
	// その文節に対応する読みの長さdelimLenの値が返される。
	// 変換結果文字列のselLenまでをselStrに、
	// それ以降の部分をconvStrに設定する。
	// wlf.getcand(yomi);

	if (processMode == IWNNS_PROMODE_PREDICTION) {
		// 予測モード
		if ((stroke_min == 0) && (stroke_max == NJ_MAX_LEN)) {
			tmpyomi = yomi;
		}
		else {
			if (stroke_max == NJ_MAX_LEN) {
				tmpyomi = yomi.Left(stroke_min);
			}
			else {
				tmpyomi = yomi.Left(stroke_max);
			}
		}

        wfc_set_input(pWfcClass, (WFC_UINT8 *)(LPCTSTR)tmpyomi);

        wfc_parse_pinyin(pWfcClass, WFC_PARSE_MODE_FULL);

		
        /* WFC_CONVERSION_OPTIONに値を格納 */
        conv_option.stroke_min = stroke_min;
        conv_option.stroke_max = stroke_max;
        conv_option.option_mode = NJ_DEFAULT_MODE;
		wfc_get_conversion(pWfcClass, WFC_MODE_PREDICTION, &conv_option);

		// 候補取得
		for (i = 0; i < m_CandArray->GetSize(); i++) {
			delete (CAND_LIST *)m_CandArray->GetAt(i);
		}
		i = 0;
		m_CandArray->RemoveAll();
		while (wfc_get_string(pWfcClass, 0, i, (WFC_UINT8*)buff, sizeof(buff)) > 0){
			foundCand = TRUE;
			// 候補
#ifndef IWNN_SAMPLE_ENV_VC2005
			CString cand(buff);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			CString cand;
			cand.Insert(0, (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

			// その候補の読みの長さ
			wfc_get_stroke(pWfcClass, 0, i, (WFC_UINT8*)buff, sizeof(buff));
#ifndef IWNN_SAMPLE_ENV_VC2005
			CString tmpYomi2(buff);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			CString tmpYomi2;
			tmpYomi2.Insert(0, (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

			// とりあえずnextIndex, newLineは固定、すぐあとで設定
			struct CAND_LIST *sp =
				new CAND_LIST(cand, 0, cand.GetLength(), tmpYomi2.GetLength(), COLOR_DEFAULT, FALSE);
			m_CandArray->Add((CObject*)sp);

			i++;
		}

		yomiLen = tmpyomi.GetLength();
		convStr = "";
	}
	else if(processMode == IWNNS_PROMODE_CONVERSION) {
        wfc_set_input(pWfcClass, (WFC_UINT8 *)(LPCTSTR)yomi);
        wfc_parse_pinyin(pWfcClass, WFC_PARSE_MODE_ONLY_OPTIMUM);

		// 連文節変換モード
		seg_cnt = wfc_get_conversion_v1(pWfcClass, WFC_MODE_CONVERSION, delimIdx, 0, 55, NJ_DEFAULT_MODE);

		for (i = 0; i < m_CandArray->GetSize(); i++) {
			delete (CAND_LIST *)m_CandArray->GetAt(i);
		}
		i = 0;
		m_CandArray->RemoveAll();
		while (wfc_get_string(pWfcClass, 0, i, (WFC_UINT8*)buff, sizeof(buff)) >  0){
			foundCand = TRUE;
			// 候補
#ifndef IWNN_SAMPLE_ENV_VC2005
			CString cand(buff);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			CString cand;
			cand.Insert(0, (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

			// とりあえずnextIndex, newLineは固定、すぐあとで設定
			struct CAND_LIST *sp =
				new CAND_LIST(cand, 0, cand.GetLength(), 0, COLOR_DEFAULT, FALSE);
			m_CandArray->Add((CObject*)sp);

			i++;
		}

		convStr = "";
		if (foundCand) {
			// 最初の候補の読み取得
//			yomiLen = wfc_get_devide_pos(pWfcClass);
			yomiLen = wfc_get_input_data(pWfcClass, 0, 0, NULL, 0);
			tmpyomi = yomi.Left(yomiLen);
#ifndef IWNN_SAMPLE_ENV_VC2005
			tmp = tmpyomi;
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			tmp.Insert(0, tmpyomi);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

			// 残りの文節の結合
			for (i = 1; i < seg_cnt; i++) {
				wfc_get_string(pWfcClass, i, 0, (WFC_UINT8*)buff, sizeof(buff));
#ifndef IWNN_SAMPLE_ENV_VC2005
				convStr += buff;
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
				convStr.Insert(convStr.GetLength(), (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
			}
		} else {
			yomiLen = 0;
		}
	}
	else if(processMode == IWNNS_PROMODE_CORRECT_PREDICTION) {
		// 予測モード(補正あり)
		if ((stroke_min == 0) && (stroke_max == NJ_MAX_LEN)) {
			tmpyomi = yomi;
		}
		else {
			if (stroke_max == NJ_MAX_LEN) {
				tmpyomi = yomi.Left(stroke_min);
			}
			else {
				tmpyomi = yomi.Left(stroke_max);
			}
		}

        wfc_set_input(pWfcClass, (WFC_UINT8 *)(LPCTSTR)tmpyomi);

        wfc_parse_pinyin(pWfcClass, WFC_PARSE_MODE_FULL);

        /* WFC_CONVERSION_OPTIONに値を格納 */
        conv_option.stroke_min = stroke_min;
        conv_option.stroke_max = stroke_max;
        conv_option.option_mode = NJ_DEFAULT_CORRECT_MODE;
		wfc_get_conversion(pWfcClass, WFC_MODE_PREDICTION, &conv_option);

		// 候補取得
		for (i = 0; i < m_CandArray->GetSize(); i++) {
			delete (CAND_LIST *)m_CandArray->GetAt(i);
		}
		i = 0;
		m_CandArray->RemoveAll();
		while (wfc_get_string(pWfcClass, 0, i, (WFC_UINT8*)buff, sizeof(buff)) > 0){
			foundCand = TRUE;
			// 候補
#ifndef IWNN_SAMPLE_ENV_VC2005
			CString cand(buff);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			CString cand;
			cand.Insert(0, (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

			// その候補の読みの長さ
			wfc_get_stroke(pWfcClass, 0, i, (WFC_UINT8*)buff, sizeof(buff));
#ifndef IWNN_SAMPLE_ENV_VC2005
			CString tmpYomi2(buff);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			CString tmpYomi2;
			tmpYomi2.Insert(0, (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

			// とりあえずnextIndex, newLineは固定、すぐあとで設定
			struct CAND_LIST *sp =
				new CAND_LIST(cand, 0, cand.GetLength(), tmpYomi2.GetLength(), COLOR_DEFAULT, FALSE);
			m_CandArray->Add((CObject*)sp);

			i++;
		}

		yomiLen = tmpyomi.GetLength();
		convStr = "";
	}
	
	if (foundCand) {
		size = (int)m_CandArray->GetSize();

		// 候補データ配列作成。区切り文字' '、改行'\n'も考慮する
		int bytesInThisLine = 0;

		nextIndex = 0;
		for (int i = 0; i < size; i++ ) {
			struct CAND_LIST *sp = (struct CAND_LIST *)m_CandArray->GetAt(i);

			bytesInThisLine += (sp->length * m_BytesPerLetter + 1);

			if (bytesInThisLine >= m_CandidateListLength) {
				sp->newLine = TRUE;
				bytesInThisLine = (sp->length * m_BytesPerLetter + 1);
			}

			sp->index = nextIndex;

			// indexは候補表示位置であり、区切り文字(' ')の
			// 分も含んでいる
			nextIndex += (sp->length + 1);
		}

		// 候補1つ目を返す
		if (size > 0) {
			struct CAND_LIST *cp;
			cp = (struct CAND_LIST *)m_CandArray->GetAt(0);
			if ((processMode == IWNNS_PROMODE_CONVERSION) ||
				(processMode == IWNNS_PROMODE_EISUKANA)) {
				/* 変換モード*/
				selStr = cp->candidate;
			} else {
				selStr = tmpyomi;
				convStr = yomi.Right(yomi.GetLength() - tmpyomi.GetLength());
			}
		} else {
			selStr = yomi;
		}
	}
	else {
		selStr = yomi;
	}

	m_IsCandidateListing = foundCand;
	m_CandidateListIndex = 0;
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
WCHAR CIWnnLanguage_CN::_CharacterKey(WFC_UINT8* pWfcClass,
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
	BOOL     preShift       = isShift;
	BOOL     preALT         = isAlt;
	WCHAR    aLetter        = 0x0000;

	if (isShift) {
		aLetter = m_KeyMapS[m_DlgButtonIndex];
	}
	else if (isAlt) {
		aLetter = m_KeyMapA[m_DlgButtonIndex];
	}
	else {
		aLetter = m_KeyMap[m_DlgButtonIndex];
	}

	if (aLetter == IWNNS_IGNORE_CHAR) {
		aLetter = 0x0000;
	}
	else {
#ifndef IWNN_SAMPLE_ENV_VC2005
		CString eLetter(aLetter);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
		CString eLetter;
		eLetter.Insert(0, aLetter);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

		convertedString += eLetter;
		if( (isShift == TRUE)
		 || (isAlt   == TRUE)) {
			isShift = FALSE;
			isAlt   = FALSE;
			SetBitmap(isShift, isAlt, pStBitmap);
		}
	}

	return aLetter;
}
