// @file IWnnLanguage_HK_Stroke_ten.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnLanguage_HK.h"
#include "IWnnLanguage_HK_Stroke_ten.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/* 筆画マッピングコード */
const static unsigned short StrokeKeyMap[] = {
	0x31D0, 0x31D1, 0x31D3,    /* 1:横, 2:竪, 3:左はらい */
	0x31D4, 0x31D6, 0x002A     /* 4:点, 5:鉤, 6:ワイルドカード(*)  */
};

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_HK_Stroke_ten::CIWnnLanguage_HK_Stroke_ten()
	: CIWnnLanguage__ten()
{
	m_Lang          = LANG_TYPE_HK_STROKE;
	m_LangMode      = LANGID_HK;
	m_LangText      = _T("中国語(広東語)(繁体字)(筆画入力) 10 Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");

	m_KeyMap.SetSize(1);
	m_KeyMap[0]       = _T("123456789*0|"); // '|'は無効もしくは機能キー

	m_BytesPerLetter = 2;

	m_CandidateListLength = 30;

	m_HKYomiString = _T("");    // 表示用筆画入力文字列(中国Stroke用)
	m_RenewHKYomi = FALSE;      // 筆画入力文字表示更新

	LoadBitmap();
}


/**
 * @brief デストラクタ
 */
CIWnnLanguage_HK_Stroke_ten::~CIWnnLanguage_HK_Stroke_ten()
{
}


/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_HK_Stroke_ten::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_ZH_HK_S);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.input_type   = WFC_INPUT_TYPE_SEPARATE;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_hk_stroke, charset_table_hk_stroke_cnt, NULL, 0, NULL, 0);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_HK_Stroke_ten::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BITMAP9);
	m_BitmapA.LoadBitmap(IDB_BITMAP23);
	m_BitmapS.LoadBitmap(IDB_BITMAP14);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_HK_Stroke_ten::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_HK_Stroke_ten::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = GB2312_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_HK::m_szFont, (int)strlen(CIWnnLanguage_HK::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}


/**
 * @brief 候補取得処理
 */
void CIWnnLanguage_HK_Stroke_ten::GetCandidates(WFC_UINT8 *pWfcClass,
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
    int         cnt;
    WFC_CONVERSION_OPTION conv_option;
	WFC_UINT16  buff[41];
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

        /* WFC_CONVERSION_OPTIONに値を格納 */
        conv_option.stroke_min = stroke_min;
        conv_option.stroke_max = stroke_max;
        conv_option.option_mode = NJ_DEFAULT_MODE;
		cnt = wfc_get_conversion(pWfcClass, WFC_MODE_PREDICTION, &conv_option);

		// 候補取得
		for (i = 0; i < m_CandArray->GetSize(); i++)
		{
			delete (CAND_LIST *)m_CandArray->GetAt(i);
		}
		m_CandArray->RemoveAll();
		for (i = 0; i < cnt; i++) {
            wfc_get_string(pWfcClass, 0, i, (WFC_UINT8*)buff, sizeof(buff));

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
		}

		yomiLen = tmpyomi.GetLength();
		convStr = "";

	}
	else if(processMode == IWNNS_PROMODE_CONVERSION) {
//        wfc_set_input(pWfcClass, (WFC_UINT8 *)(LPCTSTR)yomi);
		// 連文節変換モード
		seg_cnt = wfc_get_conversion_v1(pWfcClass, WFC_MODE_CONVERSION, delimIdx, 0, NJ_MAX_LEN, NJ_DEFAULT_MODE);

		for (i = 0; i < m_CandArray->GetSize(); i++)
		{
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
			wfc_get_stroke(pWfcClass, 0, 0, (WFC_UINT8*)buff, sizeof(buff));
#ifndef IWNN_SAMPLE_ENV_VC2005
			tmp = buff;
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			tmp.Insert(0, (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
			yomiLen = tmp.GetLength();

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
	else if ((processMode & IWNNS_PROMODE_EISUKANA) != 0) {
        wfc_set_input(pWfcClass, (WFC_UINT8 *)(LPCTSTR)yomi);
		// 英数カナ変換モード
		seg_cnt = wfc_get_conversion_v1(pWfcClass, WFC_MODE_EISUKANA, delimIdx, 0, NJ_MAX_LEN, NJ_DEFAULT_MODE);

		for (i = 0; i < m_CandArray->GetSize(); i++)
		{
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
			wfc_get_stroke(pWfcClass, 0, 0, (WFC_UINT8*)buff, sizeof(buff));
#ifndef IWNN_SAMPLE_ENV_VC2005
			tmp = buff;
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			tmp.Insert(0, (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
			yomiLen = tmp.GetLength();

			// 残りの文節の結合
			for (i = 1; i < seg_cnt; i++) {
				wfc_get_string(pWfcClass, i, 0, (WFC_UINT8*)buff, sizeof(buff));
#ifndef IWNN_SAMPLE_ENV_VC2005
				convStr += buff;
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
				convStr.Insert(convStr.GetLength(), (wchar_t*)&buff[0]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
			}
		}
		else {
			yomiLen = 0;
		}
	}
	
	if (foundCand) {
		size = (int)m_CandArray->GetSize();

		// 候補データ配列作成。区切り文字' '、改行'\n'も考慮する
		int bytesInThisLine = 0;

		nextIndex = 0;
		for (int i = 0; i < size; i++ ) {
			struct CAND_LIST *sp = (struct CAND_LIST *)m_CandArray->GetAt(i);

			bytesInThisLine += (sp->length * m_BytesPerLetter + 1);

			// note:文字数30きめうち  ;_;
//			if (bytesInThisLine >= 30) {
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
			// いらんかなselLen = selStr.GetLength();
		} else {
			selStr = yomi;
		}
	}
	else {
		selStr = yomi;
	}

	// 筆画文字表示、候補を取得
	CString hkYomi("");
	for (cnt = 0; cnt < yomiLen; cnt++) {
		if((yomi.GetAt(cnt) >= 0x0031) && (yomi.GetAt(cnt) <= 0x0036)) { 
#ifndef IWNN_SAMPLE_ENV_VC2005
			hkYomi += StrokeKeyMap[yomi.GetAt(cnt) - 0x31];
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			hkYomi.operator += ((wchar_t)StrokeKeyMap[yomi.GetAt(cnt) - 0x31]);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
		}
	}
	m_HKYomiString  = hkYomi;
	m_RenewHKYomi   = TRUE;

//	wlf_hash_filter_destroy();
	m_IsCandidateListing = foundCand;
	m_CandidateListIndex = 0;
}


/**
 * @brief 文字列確定処理
 */
int CIWnnLanguage_HK_Stroke_ten::FixString(WFC_UINT8 *pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingYomiLength,
			int&           processMode)
{
	processMode &= ~IWNNS_PROMODE_EISUKANA;

	if ((selectingString.GetLength() == 0) &&
		(convertedString.GetLength() == 0)) {
		fixedString += yomiFixedString + yomiUnspecifiedString;
		yomiFixedString = "";
		yomiUnspecifiedString = "";
		m_YomiHunHunString.Empty();
		// 念のため
		m_IsCandidateListing   = FALSE;
		m_IsCandidateSelecting = FALSE;
	}
	else {
		// TODO:ここで学習

		// 選択されている候補の先頭文字を比較し、
		// ハイフンマイナス(-：0x002D)であれば、その候補は部首候補として判定する。
		// 部首候補であった場合、その候補に対する読み、付加情報を取得し、格納する。
		// その後、予測候補取得処理を実施する。

		if (selectingString.GetLength() > 0) {
			/* 先頭１文字確認でよい為、1固定で取得 */
			WFC_UINT16 tmpbuf[41];
			memset(tmpbuf, 0x0, sizeof(tmpbuf));
#ifndef IWNN_SAMPLE_ENV_VC2005
			CString tmpString(tmpbuf);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
			CString tmpString;
			tmpString.Insert(0, (wchar_t*)tmpbuf);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
			tmpString = selectingString.Left(1);

			/* 先頭がハイフンマイナス(-：0x002D)かを判定 */
			if (tmpString == 0x002D) {
				/* 部首候補の場合 */
				/* 選択候補に対する読みを取得 */
				WFC_UINT16 radbuf[41];
				memset(radbuf, 0x0, sizeof(radbuf));
				wfc_get_stroke(pWfcClass, 0, m_CandidateListIndex, (WFC_UINT8*)radbuf, sizeof(radbuf));
#ifndef IWNN_SAMPLE_ENV_VC2005
				CString radString(radbuf);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
				CString radString;
				radString.Insert(0, (wchar_t*)radbuf);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

				/* 選択候補に対する付加情報を取得 */
				WFC_UINT16 addinfobuf[41];
				memset(addinfobuf, 0x0, sizeof(addinfobuf));
				wfc_get_additional_info(pWfcClass, 0, 0, m_CandidateListIndex, (WFC_UINT8*)addinfobuf, sizeof(addinfobuf));
#ifndef IWNN_SAMPLE_ENV_VC2005
				CString addinfoString(addinfobuf);
#else  /* !IWNN_SAMPLE_ENV_VC2005 */
				CString addinfoString;
				addinfoString.Insert(0, (wchar_t*)addinfobuf);
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

				/* 選択候補の読み文字列で予測候補取得を行う */
				yomiFixedString         = "";    /* 一旦空にする */
				yomiFixedString         = radString;
				m_YomiHunHunString.Empty();
				selectingString         = "";
				convertedString         = "";
				selectingYomiLength     = yomiFixedString.GetLength();

				GetCandidates(pWfcClass,
						yomiFixedString,
						0,
						selectingYomiLength,
						selectingString,
						convertedString,
						0,
						NJ_MAX_LEN,
						processMode);


				/* 候補リスト情報をクリア */
				m_IsCandidateSelecting    = FALSE;
				m_CandidateListIndex      = 0;

				/* 処理終了 */
				return 0;

			} else {
				/* 部首候補以外(通常候補)の場合 */
				/* 何も処理せず、ここは抜ける */
			}
		}

		// 選択されている候補m_SelectingStringをm_FixedStringに追加し、
		// 残りの変換結果m_YomiFixedStringのF以降をm_YomiFixedStringに
		// コピーした上で、
		// それを読みとして候補取得処理(文節区切り指定なし)

		if (processMode == IWNNS_PROMODE_CONVERSION) {
			if (m_IsCandidateListing) {
				// 学習
				// いつも m_SelectingString.GetLength() > 0
				wfc_select(pWfcClass, 0, m_CandidateListIndex, WFC_SELECT_LEARN_AUTO, WFC_AUTO_NEXT_PREDICT_OFF);
				fixedString     += selectingString;
				yomiFixedString  = yomiFixedString.Right(yomiFixedString.GetLength() - selectingYomiLength);
				if (yomiFixedString.GetLength() > 0) {
					GetCandidates(pWfcClass,
							yomiFixedString,
							0,
							selectingYomiLength,
							selectingString,
							convertedString,
							0,
							NJ_MAX_LEN,
							processMode);
				}
				else if (yomiFixedString.GetLength() == 0) {
					yomiFixedString         = "";
					m_YomiHunHunString.Empty();
					fixedString            += convertedString;
					selectingString         = "";
					convertedString         = "";
					selectingYomiLength     = 0;
					processMode = IWNNS_PROMODE_PREDICTION;

					// 英語の場合はスペース自動挿入
					_InsertAutoSpace(fixedString);

					GetCandidates(pWfcClass,
							yomiFixedString,
							0,
							selectingYomiLength,
							selectingString,
							convertedString,
							0,
							NJ_MAX_LEN,
							processMode);
					m_IsCandidateSelecting    = FALSE;
					m_CandidateListIndex      = 0;

					/* 変換モード → 予測モードへ遷移 */
					m_RenewModeDisp        = TRUE;

				}
				else {
					selectingString       = "";
					convertedString       = "";
					m_IsCandidateListing  = FALSE;
				}
				m_IsCandidateSelecting = FALSE;
			}
			else {
				// 無変換学習
// ☆とりあえずコメント化
//				wlf_learn_noconversion(pWfcClass,
//						(WFC_UINT8*)(LPCTSTR)convertedString);
				fixedString        += convertedString;
				selectingString       = "";
				convertedString       = "";
				yomiFixedString       = "";
				m_YomiHunHunString.Empty();
				// m_IsCandidateListing FALSEのはず
				// m_IsCandidateSelecting FALSEのはず
				m_IsCandidateSelecting = FALSE;
			}
		} else {
			// 予測モード
			// 学習
			if (selectingString.GetLength() > 0) {
				wfc_select(pWfcClass, 0, m_CandidateListIndex, WFC_SELECT_LEARN_AUTO, WFC_AUTO_NEXT_PREDICT_OFF);
			} else {
				// TODO
				// wlf_learn_noconversion(m_wfcClass, WFC_UINT8 *);
			}

			// 引き続き残りの読みで候補取得(予測の場合は読み長さ０でも)

			fixedString += selectingString;

			yomiFixedString         = "";
			m_YomiHunHunString.Empty();
			fixedString            += convertedString;
			selectingString         = "";
			convertedString         = "";
			selectingYomiLength     = 0;

			// 英語の場合はスペース自動挿入
			_InsertAutoSpace(fixedString);

			GetCandidates(pWfcClass,
					yomiFixedString,
					0,
					selectingYomiLength,
					selectingString,
					convertedString,
					0,
					NJ_MAX_LEN,
					processMode);
			int len0 = yomiFixedString.GetLength();
			int len1 = selectingString.GetLength();
			int len2 = convertedString.GetLength();

			// m_SelectingString       = "";
			// m_ConvertedString       = "";
			// m_IsCandidateListing    = FALSE;
			m_IsCandidateSelecting    = FALSE;
			m_CandidateListIndex      = 0;
		}
	}

	// 筆画表示クリア
	m_HKYomiString = _T("");
	m_RenewHKYomi = TRUE;

	return 0;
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
WCHAR CIWnnLanguage_HK_Stroke_ten::_CharacterKey(WFC_UINT8* pWfcClass,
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

	switch (m_DlgButtonIndex) {
	case IDX_7KEY:
		// 7 - 押下により、251を入力する
		convertedString += "251";
		break;

	case IDX_8KEY:
		// 8 - 押下により、122を入力する
		convertedString += "122";
		break;

	case IDX_9KEY:
		// 9 - 押下により、441を入力する
		convertedString += "441";
		break;

	case IDX_0KEY:
		// 0 - 押下により、1234を入力する
		convertedString += "1234";
		break;

	case IDX_NUMEROKEY:
		// #(実際は空白) - 押下により、'を入力する
		convertedString += "'";
		break;

	default:
		aLetter = m_KeyMap[0][m_DlgButtonIndex];
		if (aLetter == IWNNS_IGNORE_CHAR) {
			aLetter = 0x0000;
		} else {
			CString eLetter(aLetter);
			convertedString += eLetter;
		}
	}

	m_LastKey = m_DlgButtonIndex;

	return aLetter;
}


/**
 * @brief クリアキー押下処理
 */
void CIWnnLanguage_HK_Stroke_ten::_ClearKey(WFC_UINT8* pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingStringLength,
			int&           selectingYomiLength,
			int&           processMode)
{
//	NJ_STATE   state;
	CString    allString;

	if (m_IsCandidateListing) {
//		if (processMode  == IWNNS_PROMODE_PREDICTION) {
		if ((processMode  == IWNNS_PROMODE_PREDICTION) ||
			(processMode  == IWNNS_PROMODE_CONVERSION)) {
			// 予測モード
			if (m_IsCandidateSelecting) {
				// 候補選択中→候補一覧表示状態
				m_IsCandidateSelecting = FALSE;
				selectingString = yomiFixedString;
				convertedString = "";
			}
			else {
				// 候補一覧表示→読み削除＆入力直後状態
				m_IsCandidateListing = FALSE;
				m_CandidateListIndex = 0;

				// CLRキー：最後の1文字削除
				if (yomiUnspecifiedString.GetLength() > 0) {
					// アルファベット削除
					yomiUnspecifiedString =
						yomiUnspecifiedString.Left(yomiUnspecifiedString.GetLength() - 1);

					m_HKYomiString =
						m_HKYomiString.Left(m_HKYomiString.GetLength() - 1);

				} else if (yomiFixedString.GetLength() > 0) {
					// 読み削除
					yomiFixedString =
						yomiFixedString.Left(yomiFixedString.GetLength() - 1);

					m_HKYomiString =
						m_HKYomiString.Left(m_HKYomiString.GetLength() - 1);

					// 候補一覧取得(→m_CandArrayに設定される)
					if (yomiFixedString.GetLength() > 0) {
						GetCandidates(pWfcClass,
								yomiFixedString,
								0,
								selectingYomiLength,
								selectingString,
								convertedString,
								0,
								40,
								processMode);
					}
					else {
						// 読み文字列がすべて消去された
						convertedString = "";
						selectingString = "";
						selectingYomiLength = 0;
						m_CandidateListIndex = 0;
						m_IsCandidateListing = FALSE;
						m_IsCandidateSelecting = FALSE;
						m_HKYomiString = _T("");
						m_RenewHKYomi = TRUE;
					}
				}
				else if (fixedString.GetLength() > 0) {
					// 確定文字削除(ないはず)
					fixedString =
						fixedString.Left(fixedString.GetLength() - 1);

					m_HKYomiString =
						m_HKYomiString.Left(m_HKYomiString.GetLength() - 1);

				}
			}
		}
		else if ((processMode & IWNNS_PROMODE_EISUKANA) != 0) {
			// processModeがIWNNS_PROMODE_EISUKANA(英数カナ)モードの場合、
			// 現状では判定処理がなかったため、下のelseの処理が実行されていた。
			// ここに、英数カナモード用の処理を追加を実施することで、
			// 予測候補が表示されるようになると思われる。
			// 英数カナモード
			if (m_IsCandidateSelecting) {
				// 候補選択中→候補一覧表示状態
				m_IsCandidateSelecting = FALSE;
				selectingString = yomiFixedString;
				convertedString = "";
				processMode  &= ~IWNNS_PROMODE_EISUKANA;
			}
			else {
				processMode  &= ~IWNNS_PROMODE_EISUKANA;
				// 候補一覧取得(→m_CandArrayに設定される)
				if (yomiFixedString.GetLength() > 0) {
					GetCandidates(pWfcClass,
							yomiFixedString,
							0,
							selectingYomiLength,
							selectingString,
							convertedString,
							0,
							40,
							processMode);
				}
				else {
					// 読み文字列がすべて消去された
					convertedString = "";
					selectingString = "";
					selectingYomiLength = 0;
					m_CandidateListIndex = 0;
					m_IsCandidateListing = FALSE;
					m_IsCandidateSelecting = FALSE;
				}
			}
		}
		else {
			// 変換モード
			// m_IsCandidateSelecting anyway
			// 候補中→読み入力直後状態
			m_IsCandidateSelecting  = FALSE;
			m_IsCandidateListing    = FALSE;
			m_CandidateListIndex    = 0;
			selectingString         = "";
			selectingYomiLength     = 0;
			convertedString         = yomiFixedString;
			processMode  &= ~IWNNS_PROMODE_EISUKANA;
		}
	}
	else {
		processMode  &= ~IWNNS_PROMODE_EISUKANA;
		// CLRキー：最後の1文字削除
		if (yomiUnspecifiedString.GetLength() > 0) {
			// アルファベット削除
			yomiUnspecifiedString =
				yomiUnspecifiedString.Left(yomiUnspecifiedString.GetLength() - 1);
			m_HKYomiString =
				m_HKYomiString.Left(m_HKYomiString.GetLength() - 1);
		} else if (yomiFixedString.GetLength() > 0) {
			// 読み削除
			yomiFixedString =
				yomiFixedString.Left(yomiFixedString.GetLength() - 1);
			convertedString =
				convertedString.Left(convertedString.GetLength() - 1);

			m_HKYomiString =
				m_HKYomiString.Left(m_HKYomiString.GetLength() - 1);
			// 候補一覧取得(→m_CandArrayに設定される)
			if (processMode == IWNNS_PROMODE_PREDICTION) {
				GetCandidates(pWfcClass,
						yomiFixedString,
						0,
						selectingYomiLength,
						selectingString,
						convertedString,
						0,
						40,
						processMode);
			}

		} else if (fixedString.GetLength() > 0) {
			// 確定文字削除
			fixedString =
				fixedString.Left(fixedString.GetLength() - 1);
			m_HKYomiString =
				m_HKYomiString.Left(m_HKYomiString.GetLength() - 1);
		}
	}

	allString = fixedString + selectingString + convertedString;
	if (allString.GetLength() <= 0) {
		/*
		 * @todo previous_selectionをクリアするため
		 * wfc_clear_relation()を呼び出す
		 */
		wfc_clear_relation(pWfcClass);
	}

}


/**
 * @brief HKYomi更新処理
 */
BOOL CIWnnLanguage_HK_Stroke_ten::RenewHKYomi(CString& hkyomiText)
{
	BOOL ret = FALSE;

	if (m_RenewHKYomi) {
		m_RenewHKYomi = FALSE;
		hkyomiText = m_HKYomiString;
		ret = TRUE;
	}

	return ret;
}

