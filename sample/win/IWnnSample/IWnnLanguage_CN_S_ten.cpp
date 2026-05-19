// @file IWnnLanguage_CN_S_ten.cpp
//

#include "stdafx.h"

#include <richedit.h>

extern "C" {
#include "nj_lib.h"
};

#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnLanguage_CN.h"
#include "IWnnLanguage_CN_S_ten.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_CN_S_ten::CIWnnLanguage_CN_S_ten()
	: CIWnnLanguage__ten()
{
	m_Lang          = LANG_TYPE_CN_10S;
	m_LangMode      = LANGID_CN;
	m_LangText      = _T("中国語(簡体字)(PinYin) 10 Key Single");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");

//	m_KeyMap.SetSize(1);
//	m_KeyMap[0]     = _T("123456789*0|");
	m_KeyMap.SetSize(12);
	m_KeyMap[0]     = _T("1");
	m_KeyMap[1]     = _T("2");
	m_KeyMap[2]     = _T("3");
	m_KeyMap[3]     = _T("4");
	m_KeyMap[4]     = _T("5");
	m_KeyMap[5]     = _T("6");
	m_KeyMap[6]     = _T("7");
	m_KeyMap[7]     = _T("8");
	m_KeyMap[8]     = _T("9");
	m_KeyMap[9]     = _T("*");
	m_KeyMap[10]    = _T("0");
	m_KeyMap[11]    = _T("'ⅠⅡⅢⅣ");


	m_BytesPerLetter = 2;

	m_CNYomiString            = _T("");        // 表示用読み文字列(中国Single用)
	m_CNPreYomiString         = _T("");
	m_PreCandArray            = new CObArray;  // pre候補リスト

	m_RenewCNYomi             = FALSE;         // 中国語読み表示更新
	m_IsPreCandidateListing   = FALSE;
	m_IsPreCandidateSelecting = FALSE;
	m_IsPreCandidateSelected  = FALSE;
	m_PreCandidateListIndex   = 0;

	m_ToggleIndex = 0;
	m_LastKey     = -1;

	m_Separatorflg = 0;

	LoadBitmap();
}


/**
 * @brief デストラクタ
 */
CIWnnLanguage_CN_S_ten::~CIWnnLanguage_CN_S_ten()
{
	int i;

	for (i = 0; i < m_PreCandArray->GetSize(); i++)
	{
		delete (CAND_LIST *)m_PreCandArray->GetAt(i);
	}
	m_PreCandArray->RemoveAll();

	delete m_PreCandArray;
}


/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_CN_S_ten::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_ZH_CN_P);

    /* 言語設定 指定 */
    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = WFC_OPTION_RENBUN;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_COMPOUND_WORD;
    dic_set_option.initial_flg  = WFC_INITIAL_ON;
    dic_set_option.initial_strings = initial_string_cn;
    memcpy(dic_set_option.tone_char, tone_char_cn_9key, sizeof(tone_char_cn_9key));

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_cn_9key, charset_table_cn_9key_cnt,
                            (WFC_FUZZYSET*)initial_fuzzyset_table_cn, initial_fuzzyset_table_cn_cnt, (WFC_FUZZYSET*)final_fuzzyset_table_cn, final_fuzzyset_table_cn_cnt);

    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}



/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_CN_S_ten::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_CN10);
	m_BitmapA.LoadBitmap(IDB_BMP_CN10_A);
	m_BitmapS.LoadBitmap(IDB_BMP_CN10_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_CN_S_ten::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_CN_S_ten::BuildCharFormat(CHARFORMAT& charFormat)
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
 * @brief 文字キー入力処理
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
WCHAR CIWnnLanguage_CN_S_ten::_CharacterKey(WFC_UINT8* pWfcClass,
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
	m_ToggleIndex = 0;
	m_LastKey     = -1;
    return CIWnnLanguage__ten::_CharacterKey(pWfcClass,
				pStBitmap,
				isShift,
				isAlt,
				yomiIndex,
				pCandEdit,
				fixedString,
				selectingString,
				convertedString,
				yomiFixedString,
				yomiUnspecifiedString,
				selectingStringLength,
				selectingYomiLength,
				processMode);
}

void CIWnnLanguage_CN_S_ten::_MiscKey(WFC_UINT8* pWfcClass,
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
	BOOL   hasPreCand  = FALSE;
	int    buttonIndex = _GetMiscKey(m_DlgButtonIndex);
	WFC_CLASS *wfc = NULL;

	/* WFC_CLASS型にキャスト */
	wfc = (WFC_CLASS *)pWfcClass;

//	m_Separatorflg = wlf->simplified_option.separator_flg;

	switch (buttonIndex) {
	case IWWNS_DLGBTN_CLR         :
		if(m_YomiHunHunString.IsEmpty() == 0) {
			_HunHunInput(buttonIndex,
				pWfcClass,
				fixedString,
				yomiFixedString,
				selectingString,
				convertedString,
				selectingYomiLength,
				yomiIndex,
				processMode);
		}
		else {
			_ClearKey(pWfcClass,
					fixedString,
					selectingString,
					convertedString,
					yomiFixedString,
					yomiUnspecifiedString,
					selectingStringLength,
					selectingYomiLength,
					processMode);
		}
		break;

	case IWWNS_DLGBTN_CENTER      :
		// センターキー：確定
		if (m_IsPreCandidateSelecting) {
			// 絶対 中国single
			// pre候補選択モードを抜ける
			// カレントのpre候補での候補に確定（ややこし）
			m_IsPreCandidateSelected = TRUE;
			m_IsPreCandidateSelecting = FALSE;

			// そのpre候補で絞込み

			struct CAND_LIST *cp;
			cp = (struct CAND_LIST *)m_PreCandArray->GetAt(m_PreCandidateListIndex);
			// m_PreSelectingString = cp->candidate;
			// m_YomiFixedString = cp->candidate;
			m_CNPreYomiString = cp->candidate;

			// ともあれ
			int yomiLen   = yomiFixedString.GetLength();
			int cnYomiLen = m_CNPreYomiString.GetLength();
			convertedString = yomiFixedString.Right(yomiLen - cnYomiLen);

			// 残りの読みも足す
			m_CNPreYomiString += convertedString;
			GetCandidates(pWfcClass,
					m_CNPreYomiString,
					0,
					selectingYomiLength,
					selectingString,
					convertedString,
					0,
					NJ_MAX_LEN,
					processMode);
		}
		else {
			FixString(pWfcClass,
					fixedString,
					selectingString,
					convertedString,
					yomiFixedString,
					yomiUnspecifiedString,
					selectingYomiLength,
					processMode);
		}
		break;

	case IWWNS_DLGBTN_LEFT        :
		if (!m_IsPreCandidateSelected && m_IsPreCandidateSelecting) {
			// pre候補選択モード→候補変更
			_SelectPreCandidate(CANDIR_LEFT);
		}
		else if(m_IsCandidateListing) {
			if (processMode == IWNNS_PROMODE_CONVERSION) {
				_ExSelectingLength(FALSE,
						selectingYomiLength,
						yomiFixedString);
				GetCandidates(pWfcClass,
						yomiFixedString,
						selectingYomiLength,
						selectingYomiLength,
						selectingString,
						convertedString,
						0,
						NJ_MAX_LEN,
						processMode);
			}
			else {
				_HunHunInput(buttonIndex,
					pWfcClass,
					fixedString,
					yomiFixedString,
					selectingString,
					convertedString,
					selectingYomiLength,
					yomiIndex,
					processMode);
			}
		}
		else if(m_IsCandidateSelecting) {
			_SelectCandidate(CANDIR_LEFT,
					selectingString,
					pCandEdit,
					yomiFixedString,
					convertedString);
		}
		else {
			_HunHunInput(buttonIndex,
				pWfcClass,
				fixedString,
				yomiFixedString,
				selectingString,
				convertedString,
				selectingYomiLength,
				yomiIndex,
				processMode);
		}
		break;

	case IWWNS_DLGBTN_RIGHT       :
		if (!m_IsPreCandidateSelected && m_IsPreCandidateSelecting) {
			// pre候補選択モード→候補変更
			_SelectPreCandidate(CANDIR_RIGHT);
		}
		else if(m_IsCandidateSelecting) {
			// 候補選択モード→候補変更
			_SelectCandidate(CANDIR_RIGHT,
					selectingString,
					pCandEdit,
					yomiFixedString,
					convertedString);
		}
		else {
			m_ToggleIndex = 0;
			m_LastKey     = -1;

			if ((m_IsCandidateListing) &&
				(processMode == IWNNS_PROMODE_CONVERSION)) {
				// 候補選択中かつ変換モード 文節伸縮
				_ExSelectingLength(TRUE,
						selectingYomiLength,
						yomiFixedString);
				GetCandidates(pWfcClass,
						yomiFixedString,
						selectingYomiLength,
						selectingYomiLength,
						selectingString,
						convertedString,
						0,
						NJ_MAX_LEN,
						processMode);
			}
			else {
				_HunHunInput(buttonIndex,
					pWfcClass,
					fixedString,
					yomiFixedString,
					selectingString,
					convertedString,
					selectingYomiLength,
					yomiIndex,
					processMode);
			}
		}
		break;

	case IWWNS_DLGBTN_DOWN        :
		if (m_IsPreCandidateSelecting) {
//			// 候補選択中は無視
//			break;  // from this case
			// Pre候補の選択を終了し、候補選択モードへ遷移する
			// 現状、キー入力からと同様の処理を行わせる為、
			// 先頭候補を選択するようにしておく。
			struct CAND_LIST *cp;

			m_IsCandidateSelecting = TRUE;
			// 最後の候補
			m_CandidateListIndex = (int)(m_CandArray->GetSize() - 1);

			cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
			selectingString = cp->candidate;
			_HunHunReset();
			m_IsPreCandidateSelecting = FALSE;
		}

		if (m_IsCandidateListing) {
			if (m_IsCandidateSelecting) {
				_SelectCandidate(CANDIR_DOWN,
						selectingString,
						pCandEdit,
						yomiFixedString,
						convertedString);
			}
			else {
				// 候補選択モードへ
				struct CAND_LIST *cp;

				// 0 == m_CandidateListIndex
				cp = (struct CAND_LIST *)m_CandArray->GetAt(0);
				selectingString = cp->candidate;

				m_IsCandidateSelecting = TRUE;
				m_CandidateListIndex = 0;

				_HunHunReset();
				/* 区切り文字が挿入されていない場合 */
				if (m_Separatorflg == 0) {
					// 中国Singleのときだけ特別；
					// 選択中の読みの長さが入力読みより短ければ
					// 残りの読みをconvstrに設定
					int cYomiLen = cp->yomiLength;
					int yomiLen  = yomiFixedString.GetLength();
					if (cYomiLen < yomiLen) {
						convertedString = yomiFixedString.Right(yomiLen - cYomiLen);
					}
				}
			}
		}
		else {
			// 読みのみ入力；予測ないし変換モードへ
			// 候補一覧取得(→m_CandArrayに設定される)
			GetCandidates(pWfcClass,
					yomiFixedString,
					0,
					selectingYomiLength,
					selectingString,
					convertedString,
					0,
					NJ_MAX_LEN,
					processMode);
			if ((selectingString.GetLength() == 0) &&
				(convertedString.GetLength() == 0)) {
				fixedString += "\n";
			}
		}
		break;

	case IWWNS_DLGBTN_UP          :
		if (m_IsPreCandidateSelecting) {
			// Pre候補の選択を終了し、候補選択モードへ遷移する
			// 現状、キー入力からと同様の処理を行わせる為、
			// 最終候補を選択するようにしておく。
			struct CAND_LIST *cp;

			cp = (struct CAND_LIST *)m_CandArray->GetAt(0);
			selectingString = cp->candidate;

			m_IsCandidateSelecting = TRUE;
			m_CandidateListIndex = 0;

			_HunHunReset();

			/* 区切り文字が挿入されていない場合 */
			if (m_Separatorflg == 0) {
				// 中国Singleのときだけ特別；
				// 選択中の読みの長さが入力読みより短ければ
				// 残りの読みをconvstrに設定
				int cYomiLen = cp->yomiLength;
				int yomiLen  = yomiFixedString.GetLength();
				if (cYomiLen < yomiLen) {
					convertedString = yomiFixedString.Right(yomiLen - cYomiLen);
				}
			}
			m_IsPreCandidateSelecting = FALSE;
		}

		if(m_IsCandidateListing) {
			if(m_IsCandidateSelecting) {
				_SelectCandidate(CANDIR_UP,
						selectingString,
						pCandEdit,
						yomiFixedString,
						convertedString);
			}
			else {
				// 候補選択モードへ
				struct CAND_LIST *cp;

				m_IsCandidateSelecting = TRUE;
				// 最後の候補
				m_CandidateListIndex = (int)(m_CandArray->GetSize() - 1);

				cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
				selectingString = cp->candidate;
				_HunHunReset();
			}
		}
		else {
			// 予測ないし変換モードへ
			// 候補一覧取得(→m_CandArrayに設定される)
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
		break;

	case IWWNS_DLGBTN_MAIL        :
	case IWWNS_DLGBTN_SOFT_L1 :

		if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_PREDICTION) {
			/* 予測モード → 変換モードへ遷移 */
			processMode            = IWNNS_PROMODE_CONVERSION;
			m_IsCandidateSelecting = FALSE;
			m_CandidateListIndex   = 0;
			m_RenewModeDisp        = TRUE;
			m_YomiHunHunString.Empty();

		}
		else if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_CONVERSION) {
			/* 変換モード → 予測モードへ遷移 */
			processMode            = IWNNS_PROMODE_PREDICTION;
			m_RenewModeDisp        = TRUE;
		}
		else {
			/* 英数カナモードでは、無効キー扱い */
			break;
		}
		// ボタンの描画は後で

		// 全読みで候補取得
		GetCandidates(pWfcClass,
				yomiFixedString,
				0,
				selectingYomiLength,
				selectingString,
				convertedString,
				0,
				NJ_MAX_LEN,
				processMode);
		break;

	case IWWNS_DLGBTN_MENU    :
	case IWWNS_DLGBTN_SOFT_L2 :
		if (m_IsCandidateSelecting) {
			DeleteWord(pWfcClass,
					yomiFixedString,
					0,
					selectingYomiLength,
					selectingString,
					convertedString,
					0,
					NJ_MAX_LEN,
					processMode);
		}
		break;

	case IWWNS_DLGBTN_ANY     :
	case IWWNS_DLGBTN_SOFT_R1 :
		GetCandidates(pWfcClass,
				yomiFixedString,
				0,
				selectingYomiLength,
				selectingString,
				convertedString,
				0,
				NJ_MAX_LEN,
				processMode);
		break;

	case IWWNS_DLGBTN_SET     :
	case IWWNS_DLGBTN_SOFT_R2 :
		break;

	default:
		// 無視
		break;
	}
}

/**
 * @brief 候補取得処理
 */
void CIWnnLanguage_CN_S_ten::GetCandidates(WFC_UINT8 *pWfcClass,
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

        wfc_parse_input(pWfcClass, WFC_PARSE_MODE_FULL);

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
        wfc_parse_input(pWfcClass, WFC_PARSE_MODE_ONLY_OPTIMUM);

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
 * @brief 文字列確定処理
 */
int CIWnnLanguage_CN_S_ten::FixString(WFC_UINT8 *pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingYomiLength,
			int&           processMode)
{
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
            selectingYomiLength = wfc_get_input_data(pWfcClass, 0, m_CandidateListIndex, NULL, 0);
            // 学習
			if (selectingString.GetLength() > 0) {
				wfc_select(pWfcClass, 0, m_CandidateListIndex, WFC_SELECT_LEARN_AUTO, WFC_AUTO_NEXT_PREDICT_OFF);
			} else {
				// TODO
				// wlf_learn_noconversion(m_wfcClass, WFC_UINT8 *);
			}

			// 引き続き残りの読みで候補取得(予測の場合は読み長さ０でも)

			fixedString += selectingString;

			yomiFixedString = yomiFixedString.Right(yomiFixedString.GetLength() - selectingYomiLength);
			selectingString         = "";
			convertedString         = "";
			selectingYomiLength     = 0;
			m_CNPreYomiString       = "";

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
			m_IsPreCandidateListing   = FALSE;
			m_IsPreCandidateSelecting = FALSE;
			m_IsPreCandidateSelected  = FALSE;
			m_PreCandidateListIndex   = 0;
		}
	}

	// 表示読みクリア
	m_CNYomiString          = "";
	m_RenewCNYomi = TRUE;

	// 10キートグル初期化
	m_ToggleIndex = 0;
	m_LastKey     = -1;

	return 0;
}

/**
 * @brief クリアキー押下処理
 */
void CIWnnLanguage_CN_S_ten::_ClearKey(WFC_UINT8* pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingStringLength,
			int&           selectingYomiLength,
			int&           processMode)
{
	if (m_IsCandidateListing) {
		if (processMode  == IWNNS_PROMODE_PREDICTION) {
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
				} else if (yomiFixedString.GetLength() > 0) {
					// 読み削除
					yomiFixedString =
						yomiFixedString.Left(yomiFixedString.GetLength() - 1);
		
					// 候補一覧取得(→m_CandArrayに設定される)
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
					else {
						// 読み文字列がすべて消去された
						convertedString        = "";
						selectingString        = "";
						selectingYomiLength    = 0;
						m_CandidateListIndex   = 0;
						m_IsCandidateListing   = FALSE;
						m_IsCandidateSelecting = FALSE;

						// 表示読みクリア
						m_IsPreCandidateListing   = FALSE;
						m_IsPreCandidateSelecting = FALSE;
						m_IsPreCandidateSelected  = FALSE;
						m_CNYomiString            = "";
						m_RenewCNYomi             = TRUE;
					}
				}
				else if (fixedString.GetLength() > 0) {
					// 確定文字削除(ないはず)
					fixedString =
						fixedString.Left(fixedString.GetLength() - 1);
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
		}
	}
	else {
		// CLRキー：最後の1文字削除
		if (yomiUnspecifiedString.GetLength() > 0) {
			// アルファベット削除
			yomiUnspecifiedString =
				yomiUnspecifiedString.Left(yomiUnspecifiedString.GetLength() - 1);
		} else if (yomiFixedString.GetLength() > 0) {
			// 読み削除
			yomiFixedString =
				yomiFixedString.Left(yomiFixedString.GetLength() - 1);
			convertedString =
				convertedString.Left(convertedString.GetLength() - 1);

			// 候補一覧取得(→m_CandArrayに設定される)
			if (processMode == IWNNS_PROMODE_PREDICTION) {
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

		} else if (fixedString.GetLength() > 0) {
			// 確定文字削除
			fixedString =
				fixedString.Left(fixedString.GetLength() - 1);
		}
	}

	if (fixedString.GetLength() <= 0) {
		/*
		 * @todo previous_selectionをクリアするため
		 * wfc_clear_relation()を呼び出す
		 */
		wfc_clear_relation(pWfcClass);
	}

	// 10キートグル初期化
	m_ToggleIndex = 0;
	m_LastKey     = -1;

}

/**
 * @brief Pre候補リスト取得処理
 */
BOOL CIWnnLanguage_CN_S_ten::GetPreCandidateList(CString& cand)
{
	BOOL ret = FALSE;

	if (m_IsPreCandidateListing) {
		struct CAND_LIST*    cp;
		struct CAND_LIST*    cp2;
		int cSize = (int)m_PreCandArray->GetSize();

		cand = "";
		for (int i = 0; i < cSize; i++) {
			BOOL newLine = FALSE;

			cp = (struct CAND_LIST *)m_PreCandArray->GetAt(i);
			if ((i+1) < cSize) {
				cp2 = (struct CAND_LIST *)m_PreCandArray->GetAt(i+1);
				newLine = cp2->newLine;
			}

			if (newLine) {
				cand += (cp->candidate + "\n");
			}
			else {
				cand += (cp->candidate + " ");
			}
		}
		ret = TRUE;
	}

	return ret;
}

/**
 * @brief 選択Pre候補取得処理
 */
BOOL CIWnnLanguage_CN_S_ten::GetPreCandidateSelect(struct CAND_LIST** pCand)
{
	BOOL ret = FALSE;

	if (m_IsPreCandidateSelecting) {
		*pCand = (struct CAND_LIST *)m_PreCandArray->GetAt(m_PreCandidateListIndex);
		ret = TRUE;
	}

	return ret;
}

/**
 * @brief CNYomi更新処理
 */
BOOL CIWnnLanguage_CN_S_ten::RenewCNYomi(CString& cnyomiText)
{
	BOOL ret = FALSE;

	if (m_RenewCNYomi) {
		m_RenewCNYomi = FALSE;
		cnyomiText    = m_CNYomiString;
		ret           = TRUE;
	}

	return ret;
}

/**
 * @brief Pre候補選択処理
 */
int CIWnnLanguage_CN_S_ten::_SelectPreCandidate(int dir)
{
	switch (dir) {
	case CANDIR_LEFT :
		m_PreCandidateListIndex--;
		if (m_PreCandidateListIndex < 0) {
			m_PreCandidateListIndex = 0;
		}
	    break;

	case CANDIR_RIGHT :
		m_PreCandidateListIndex++;
		if (m_PreCandidateListIndex >= m_PreCandArray->GetSize()) {
			m_PreCandidateListIndex = (int)(m_PreCandArray->GetSize() - 1);
		}
	    break;
	}

	return 0;
}

/**
 * @brief 候補選択処理
 * @param  int dir 
 */
int   CIWnnLanguage_CN_S_ten::_SelectCandidate(int  dir,
		CString&       selectingString,
		CRichEditCtrl* pCandEdit,
		CString&    yomiFixedString,
		CString&    convertedString)
{
	struct CAND_LIST*   cp;
	BOOL                isOver = FALSE;

	CIWnnLanguage::_SelectCandidate(dir, selectingString, pCandEdit);

	/* 区切り文字が挿入されていない場合 */
	if (m_Separatorflg == 0) {
		// 中国Singleのときだけ特別；
		// 選択中の読みの長さが入力読みより短ければ
		// 残りの読みをconvstrに設定
		cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
		int cYomiLen = cp->yomiLength;
		int yomiLen  = yomiFixedString.GetLength();
		if (cYomiLen < yomiLen) {
			convertedString = yomiFixedString.Right(yomiLen - cYomiLen);
		}
	}

	return 0;
}


