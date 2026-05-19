// @file IWnnLanguage.cpp
//

#include "stdafx.h"

#include <wchar.h>
#include <richedit.h>

#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

const CRect qwertyArea     = CRect(417, 352, 730, 352 + (40 + 16 - 2) * 5);
const CRect buttonsRect[]        = {
	 CRect(524, 270, 610, 324),  // CLR
	 CRect(481,  98, 534,       212),      // LEFT
	 CRect(590,  98, 486 + 162, 212),      // RIGHT
	 CRect(505, 183, 621,       74 + 166), // DOWN
	 CRect(505,  74, 621,       127),      // UP
	 CRect(528, 115, 528 + 78,  115 + 82), // CENTER
	 CRect(415,  65, 487, 114),  // MAIL
	 CRect(415, 202, 487, 250),  // MENU
	 CRect(646, 202, 719, 250),  // SET
	 CRect(646,  64, 719, 114),  // ANY
	 CRect(61,  553, 148, 574),  // SOFT_L1
	 CRect(61,  580, 148, 602),  // SOFT_L2
	 CRect(238, 553, 326, 574),  // SOFT_R1
	 CRect(238, 580, 326, 602),  // SOFT_R2
};

#define _IsSpaceIdx(Idx) (((Idx == 44) || (Idx == 45)) ? TRUE : FALSE)

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage::CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_EN_US_FULL;
	m_LangMode      = LANGID_EN;
	m_LangText      = _T("Language Base Class");

	m_CandModeText  = _T("");
	m_SoftKeyLT     = _T("");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");
	m_YomiHunHunString = _T("");

	s_qwertyAlpha
		= _T("1234567890QWERTYUIOPASDFGHJKL||ZXCVBNM,.||||  |||||||");

	m_Puncts        = _T("!,.:;?");

	m_DlgButtonIndex     = -1;
	m_RenewModeDisp      = TRUE;
	m_RenewAllDisp       = TRUE;

	m_IsCandidateListing   = FALSE;
	m_IsCandidateSelecting = FALSE;
	m_CandidateListIndex   = 0;


	m_CandArray      = new CObArray;

	m_BytesPerLetter = 1;

	m_CandidateListLength = 30;

	m_AutoSpaceIndex = -1;

	_InitMiscKeyMap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage::~CIWnnLanguage()
{
	int i;

	for (i = 0; i < m_CandArray->GetSize(); i++) {
		delete (CAND_LIST *)m_CandArray->GetAt(i);
	}
	m_CandArray->RemoveAll();

	delete m_CandArray;
}


/**
 * @brief ボタン押下処理
 * @param CDialog*  pDialog
 * @param CStatic*  pStBitmap
 * @param UINT      nFlags
 * @param CPoint    point
 * @return void
 */
void CIWnnLanguage::OnLButtonDown(CDialog* pDialog,
				CStatic*   pStBitmap,
				UINT       nFlags,
				CPoint     point)

{
	_GetDialogButtonIndex(point) ;

	// 押されたボタンに赤い枠
	_DrawFocus(pStBitmap->GetDC());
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
void CIWnnLanguage::OnLButtonUp(UINT  nFlags,
				CPoint     point,
				WFC_UINT8* pWfcClass,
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
	WCHAR    aLetter;


	// 注：
	// この関数の構造は、前半はキー入力の応答としての文字列操作および
	// モード設定、後半に描画となっている。
	// 描画はさらに、setUnicode系、DDX = "aaa"型の設定＝描画の
	// 順になっている。この順序を乱さないようにすること。

	// ボタン番号はLButtonDownで決定

	if( IsMiscKey(m_DlgButtonIndex) == FALSE) {
		aLetter = _CharacterKey(pWfcClass,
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

		// TODO:YomiIndexは候補選択(もしくは無変換)時に更新すればよい。
		yomiIndex = fixedString.GetLength();

		yomiFixedString = selectingString + convertedString;

		if(aLetter == 0x0000) {
			// 文字以外のキー
			int   keycode   = _IndexToKeycode(m_DlgButtonIndex);

			switch(keycode) {
			case IDX_SHIFTKEY  :
				isShift = !preShift;
				isAlt   = FALSE;
				SetBitmap(isShift, isAlt, pStBitmap);
				break;
			case IDX_ALTKEY    :
				isAlt   = !preALT;
				isShift = FALSE;
				SetBitmap(isShift, isAlt, pStBitmap);
				break;
			default            :
				if(_KeycodeToMiscKey(keycode, m_DlgButtonIndex) != 0) {
					_MiscKey(pWfcClass,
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
				break;
			}
		}

		if(processMode == IWNNS_PROMODE_PREDICTION) {
			// 候補一覧取得(→m_CandArrayに設定される)
			m_YomiHunHunString.Empty();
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
	}
	else {
		_MiscKey(pWfcClass,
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
}

/**
 * @brief キーボード入力キーリリース処理
 * @param UINT  nChar
 * @param UINT nRepCnt
 * @param UINT nFlags
 * return int
 */
int CIWnnLanguage::OnKeyUp(UINT  nChar, UINT nRepCnt, UINT nFlags)
{
	m_DlgButtonIndex = -1;

	switch (nChar) {
	case VK_SHIFT:
		m_DlgButtonIndex = IDX_SHIFTKEY;
		break;

	case VK_CONTROL:
		m_DlgButtonIndex = IDX_ALTKEY;
		break;

	case VK_BACK:
	case VK_DELETE:
		m_DlgButtonIndex = IWWNS_DLGBTN_CLR | MISCKEY;
		break;

	case VK_RETURN:
		m_DlgButtonIndex = IWWNS_DLGBTN_ENTER | MISCKEY;
		break;

	case VK_LEFT:
		m_DlgButtonIndex = IWWNS_DLGBTN_LEFT | MISCKEY;
		break;

	case VK_UP:
		m_DlgButtonIndex = IWWNS_DLGBTN_UP | MISCKEY;
		break;

	case VK_RIGHT:
		m_DlgButtonIndex = IWWNS_DLGBTN_RIGHT | MISCKEY;
		break;

	case VK_DOWN:
		m_DlgButtonIndex = IWWNS_DLGBTN_DOWN | MISCKEY;
		break;

	case 0xBC:  /* カンマ */
		m_DlgButtonIndex = s_qwertyAlpha.Find(_T(","));
		break;

	case 0xBE: /* ピリオド */
		m_DlgButtonIndex = s_qwertyAlpha.Find(_T("."));
		break;
	
	default:
		m_DlgButtonIndex = s_qwertyAlpha.Find(nChar);
		break;
	}

	return m_DlgButtonIndex;
}

/**
 * @brief 
 */
int CIWnnLanguage::PreTranslateMessage(MSG* pMsg, CIWnnLanguage* pLang) 
{
	if ( pMsg->message == WM_KEYUP ){
		return pLang->OnKeyUp((int)pMsg->wParam, 0, 0);
	}
	else if ( pMsg->message == WM_KEYDOWN ){
		return -1;
	}

	return -1;
}

/**
 * @brief 予測変換オプション追加設定関数
 */
void CIWnnLanguage::AddPredictionOption(WFC_CONVERSION_OPTION *conv_option)
{
    return;
}

/**
 * @brief 候補取得処理
 */
void CIWnnLanguage::GetCandidates(WFC_UINT8 *pWfcClass,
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

        /* WFC_CONVERSION_OPTIONに値を格納 */
        conv_option.stroke_min = stroke_min;
        conv_option.stroke_max = stroke_max;
        conv_option.option_mode = NJ_DEFAULT_MODE;
        conv_option.forecast_limit = 100;
        conv_option.stroke_len_limit = 3;
	    
	    /* 予測変換用モード追加 */
	    AddPredictionOption(&conv_option);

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
//        wfc_set_input(pWfcClass, (WFC_UINT8 *)(LPCTSTR)yomi);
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
			yomiLen = wfc_get_devide_pos(pWfcClass);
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
	else if ((processMode & IWNNS_PROMODE_EISUKANA) != 0) {
        wfc_set_input(pWfcClass, (WFC_UINT8 *)(LPCTSTR)yomi);
		// 英数カナ変換モード
		seg_cnt = wfc_get_conversion_v1(pWfcClass, WFC_MODE_EISUKANA, delimIdx, 0, 55, NJ_DEFAULT_MODE);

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
	else if ((processMode & IWNNS_PROMODE_CORRECT_PREDICTION) != 0) {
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

        /* WFC_CONVERSION_OPTIONに値を格納 */
        conv_option.stroke_min = stroke_min;
        conv_option.stroke_max = stroke_max;
        conv_option.option_mode = NJ_DEFAULT_CORRECT_MODE;
        conv_option.forecast_limit = 100;
        conv_option.stroke_len_limit = 3;
	    
	    /* 予測変換用モード追加 */
	    AddPredictionOption(&conv_option);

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

//	wlf_hash_filter_destroy();
	m_IsCandidateListing = foundCand;
	m_CandidateListIndex = 0;
}

/**
 * @brief MiscKeyMap初期化処理
 * @param void
 * @return void
 */
void CIWnnLanguage::_InitMiscKeyMap()
{
	m_MiscKeyMap.SetAt(IDX_DELKEY, IWWNS_DLGBTN_CLR);
	m_MiscKeyMap.SetAt(IDX_ENTERKEY, IWWNS_DLGBTN_ENTER);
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
WCHAR CIWnnLanguage::_CharacterKey(WFC_UINT8* pWfcClass,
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
	BOOL     preAlt         = isAlt;
	WCHAR    aLetter        = 0x0000;
	CString  toggleChar     = "";
	int      autoSpace      = 0;


	if( m_IsCandidateSelecting) {
		// 候補選択中の文字入力
		// →確定、引き続き文字入力
		FixString(pWfcClass,
				fixedString,
				selectingString,
				convertedString,
				yomiFixedString,
				yomiUnspecifiedString,
				selectingYomiLength,
				processMode);
		autoSpace++;
	}

	if(convertedString.IsEmpty() == TRUE) {
		/*
		 * convertedStringが空の場合、
		 * selectingStringの終端の1文字を取り出す
		 */
		toggleChar      = selectingString.Right(1);
		convertedString = toggleChar;
		selectingString.Delete(selectingString.GetLength() - 1);
	}
	if(_IsToggleON() == FALSE) {
		/*
		 * トグル設定がOFFの場合、トグル状態をリセット
		 */
		ResetToggle();
	}

	CString*   pKeyMapTable[] = {
		&m_KeyMap, &m_KeyMapS, &m_KeyMapA
	};

	aLetter = DoToggle(m_Lang,
					m_DlgButtonIndex,
					convertedString,
					isShift,
					isAlt,
					pKeyMapTable);

	if(aLetter != 0x0000) {
		if( (aLetter == 0x0020)
		 && (processMode == IWNNS_PROMODE_PREDICTION)) {
			/*
			 * PREDICTIONモードで入力文字がスペースの場合
			 */
			if(autoSpace > 0) {
				_TrimAutoSpace(fixedString); /* 候補リスト確定時に            */
                                             /*   自動挿入したスペースを削除  */
			}

			FixString(pWfcClass,
					fixedString,
					selectingString,
					convertedString,
					yomiFixedString,
					yomiUnspecifiedString,
					selectingYomiLength,
					processMode);

			_TrimAutoSpace(fixedString);     /* 直前のFixString()で           */
                                             /*   自動挿入したスペースを削除  */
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
			if(toggleChar.IsEmpty() == FALSE) {
				selectingString += convertedString;
				convertedString  = "";
			}
		}
	}
	else {
		if(toggleChar.IsEmpty() == FALSE) {
			selectingString += convertedString;
			convertedString  = "";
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
	else if(_IsToggleON() == FALSE) {
		isShift = FALSE;
		isAlt   = FALSE;
	}

	if( (isShift != preShift)
	 || (isAlt   != preAlt)) {
		SetBitmap(isShift, isAlt, pStBitmap);
	}

	return aLetter;
}

/**
 * @brief Miscキー入力処理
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
void CIWnnLanguage::_MiscKey(WFC_UINT8* pWfcClass,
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
	WFC_CLASS *wfc = (WFC_CLASS*) pWfcClass;
	int      buttonIndex    = _GetMiscKey(m_DlgButtonIndex);
	CString  allString;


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
			if((IsOpeningSentence(fixedString, selectingString, convertedString, yomiUnspecifiedString) == TRUE)
			 && (processMode == IWNNS_PROMODE_PREDICTION) && (wfc->dic_set_num != LANG_TYPE_VI_FULL)) {
				/*
				 * 入力文字列が空になった場合
				 * Shift ON
				 */
				isShift = TRUE;
				isAlt   = FALSE;
				SetBitmap(isShift, isAlt, pStBitmap);
			}
			else {
				isShift = FALSE;
				isAlt   = FALSE;
				SetBitmap(isShift, isAlt, pStBitmap);
			}
		}
		break;

	case IWWNS_DLGBTN_ENTER       :
		// フルキーボード: Enter
		if(selectingString.GetLength() <= 0) {
			// 選択文字列長が0以下の場合、改行する
			fixedString += "\n";
			break;
		}
	case IWWNS_DLGBTN_CENTER      :
		// センターキー：確定
		FixString(pWfcClass,
				fixedString,
				selectingString,
				convertedString,
				yomiFixedString,
				yomiUnspecifiedString,
				selectingYomiLength,
				processMode);
		if(fixedString.IsEmpty() != TRUE) {
			isShift = FALSE;
			isAlt   = FALSE;
			SetBitmap(isShift, isAlt, pStBitmap);
		}
		break;

	case IWWNS_DLGBTN_LEFT        :
		if(m_IsCandidateListing) {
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
			else if(m_IsCandidateSelecting) {
				_SelectCandidate(CANDIR_LEFT, selectingString, pCandEdit);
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
		if(m_IsCandidateSelecting) {
			// 候補選択モード→候補変更
			_SelectCandidate(CANDIR_RIGHT, selectingString, pCandEdit);
		}
		else if ((m_IsCandidateListing)
		 && (processMode == IWNNS_PROMODE_CONVERSION)) {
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
		// トグルリセット
		ResetToggle();
		break;

	case IWWNS_DLGBTN_DOWN        :

		if (m_IsCandidateListing) {
			if (m_IsCandidateSelecting) {
				_SelectCandidate(CANDIR_DOWN, selectingString, pCandEdit);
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

		// トグルリセット
		ResetToggle();
		break;

	case IWWNS_DLGBTN_UP          :
		if(m_IsCandidateListing) {
			if(m_IsCandidateSelecting) {
				_SelectCandidate(CANDIR_UP, selectingString, pCandEdit);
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
			} // else do nothing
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

		if (((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_PREDICTION)
		     || ((processMode & ~IWNNS_PROMODE_CORRECT_PREDICTION) == IWNNS_PROMODE_PREDICTION)){
			/* 予測モード → 変換モードへ遷移 */
			processMode            = IWNNS_PROMODE_CONVERSION;
			m_IsCandidateSelecting = FALSE;
			m_CandidateListIndex   = 0;
			m_RenewModeDisp        = TRUE;
			m_SoftKeyRB            = _T("");
			m_YomiHunHunString.Empty();

		}
		else if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_CONVERSION) {
			/* 変換モード → 予測モードへ遷移 */
			processMode            = IWNNS_PROMODE_PREDICTION;
			m_RenewModeDisp        = TRUE;
			m_SoftKeyRB            = _T("Correct");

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
		/* 補正は予測モードの時のみ実行する。 */
		if ((processMode & ~IWNNS_PROMODE_CORRECT_PREDICTION) == IWNNS_PROMODE_PREDICTION) {
			processMode |= IWNNS_PROMODE_CORRECT_PREDICTION;
			m_IsCandidateSelecting = FALSE;
			m_CandidateListIndex = 0;
			m_RenewModeDisp = TRUE;
			m_YomiHunHunString.Empty();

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

	default:
		// 無視
		break;
	}
}

int CIWnnLanguage::_ExSelectingLength(BOOL plus,
		int&        selectingYomiLength,
		CString&    yomiFixedString)
{
	if (yomiFixedString.GetLength() == 0) {
		return -1;
	}

	if (plus) {
		selectingYomiLength++;
		if (selectingYomiLength > yomiFixedString.GetLength()) {
			selectingYomiLength = yomiFixedString.GetLength();
		}
	} else {
		selectingYomiLength--;
		if (selectingYomiLength < 1) {
			selectingYomiLength = 1;
		}
	}

	return 0;
}


/**
 * @brief 候補選択処理
 * @param  int dir 
 */
int   CIWnnLanguage::_SelectCandidate(int  dir,
		CString&       selectingString,
		CRichEditCtrl* pCandEdit)
{
	struct CAND_LIST*   cp;
	BOOL                isOver = FALSE;
	int                 lineLen;
	int                 lineNo;
	int                 lineNo2;
	int                 lineIdx;
	int                 nextIdx;
	int                 targetIdx;

	if (!m_IsCandidateSelecting) {
		return -1;
	}

	switch (dir) {
	case CANDIR_LEFT :
		m_CandidateListIndex--;
		if (m_CandidateListIndex < 0) {
			m_CandidateListIndex = 0;
		} else {
			cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
			selectingString = cp->candidate;
		}
	    break;
	case CANDIR_RIGHT :
		m_CandidateListIndex++;
		if (m_CandidateListIndex >= m_CandArray->GetSize()) {
			m_CandidateListIndex = (int)(m_CandArray->GetSize() - 1);
		} else {
			cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
			selectingString = cp->candidate;
		}
	    break;

	case CANDIR_DOWN :
		// 現在の選択候補の位置(文字数)から、
		// 現在の選択洗濯候補のある行の文字数分足し、
		// その位置に候補があるかを検索する。

		// (TODO)現在の選択候補にキャレットがある前提で。
		// m_CandEdit.SetSel(cp->index, cp->index + cp->length);
		// LineLength 
		// 長さを取得する行にある文字の文字インデックスを指定します。この
		// パラメータが -1 の場合は、現在の行 (カレットを含む行) の長さを
		// 返します。行内の選択されたテキストの長さは含まれません。

//		lineNo   = pCandEdit->LineFromChar(-1);
//		lineLen  = pCandEdit->LineLength(-1);

		cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
//		lineLen += cp->length;
//		lineLen  = pCandEdit->LineLength(-1);
		lineLen  = pCandEdit->LineLength(cp->index + 1);
		lineNo   = pCandEdit->LineFromChar(cp->index);

		targetIdx = cp->index + cp->length/2 + lineLen;
//		targetIdx = cp->index + cp->length + lineLen;
//		targetIdx = cp->index + lineLen;

		nextIdx = m_CandidateListIndex;

		while (cp->index + cp->length <= targetIdx) {
//		while (cp->index + cp->length < targetIdx) {
			nextIdx++;
			if (nextIdx == m_CandArray->GetSize()) {
				nextIdx--;
				isOver = TRUE;
				break; // from while-loop
			}
			cp = (struct CAND_LIST *)m_CandArray->GetAt(nextIdx);
		}
		if (!isOver) {
			lineNo2 = pCandEdit->LineFromChar(cp->index);
			if ((lineNo == lineNo2) && (nextIdx < m_CandArray->GetSize() - 1)) {
				nextIdx++;
			} else if ((lineNo2 - lineNo == 2) && (nextIdx > 0)) {
				nextIdx--;
			}
		} else {
			nextIdx = 0;
		}
		m_CandidateListIndex = nextIdx;
		cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
		selectingString = cp->candidate;
	    break;

	case CANDIR_UP :
		// 現在の選択候補の位置(文字数)から、
		// 現在の選択洗濯候補のある行の上の行の文字数分引き、
		// その位置に候補があるかを検索する。

		// (TODO)現在の選択候補にキャレットがある前提で。
		// m_CandEdit.SetSel(cp->index, cp->index + cp->length);
//		lineNo = pCandEdit->LineFromChar(-1);
		cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
		lineNo = pCandEdit->LineFromChar(cp->index);
		if (lineNo == 0) {
			isOver = TRUE;
		}

		if (!isOver) {
			lineIdx = pCandEdit->LineIndex(lineNo - 1);
			lineLen = pCandEdit->LineLength(lineIdx);
	
//			cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
	
			targetIdx = cp->index + cp->length/2 - lineLen;  // 負でもいい
	
			nextIdx = m_CandidateListIndex;
			while (cp->index >= targetIdx) {
				nextIdx--;
				if (nextIdx == -1) {
					nextIdx++;
				 	break;
				}
				cp = (struct CAND_LIST *)m_CandArray->GetAt(nextIdx);
			}
			lineNo2 = pCandEdit->LineFromChar(cp->index);
			if ((lineNo == lineNo2) && (nextIdx > 0)) {
				nextIdx--;
			} else if (lineNo - lineNo2 == 2) {
				nextIdx++;
			}
		} else {
			nextIdx = (int)(m_CandArray->GetSize() - 1);
		}
		m_CandidateListIndex = nextIdx;
		cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
		selectingString = cp->candidate;

	    break;
	}

	return 0;
}

/**
 * @brief 文字列確定処理
 */
int CIWnnLanguage::FixString(WFC_UINT8 *pWfcClass,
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
            switch (m_Lang) {
            case LANG_TYPE_CN_FULL:
            case LANG_TYPE_CN_10S:
            case LANG_TYPE_CN_STROKE:
            case LANG_TYPE_GD_JPFULL:
            case LANG_TYPE_GD_STROKE:
            case LANG_TYPE_HK_JPFULL:
            case LANG_TYPE_HK_STROKE:
            case LANG_TYPE_TW_BFULL:
            case LANG_TYPE_TW_PFULL:
                selectingYomiLength = wfc_get_input_data(pWfcClass, 0, m_CandidateListIndex, NULL, 0);
                break;
            default:
                if (m_CandArray->GetSize() > 0) {
                    CAND_LIST* cl = (CAND_LIST*) m_CandArray->GetAt(m_CandidateListIndex);
                    if (selectingYomiLength > cl->yomiLength) {
                        selectingYomiLength = cl->yomiLength;
                    }
                }
                break;
            }

            // 学習
			if (selectingString.GetLength() > 0) {
				if (m_IsCandidateSelecting == TRUE) {
					wfc_select(pWfcClass, 0, m_CandidateListIndex, WFC_SELECT_LEARN_AUTO, WFC_AUTO_NEXT_PREDICT_OFF);
				} else {
// ☆とりあえずコメント化
//					wlf_learn_noconversion(pWfcClass, (WFC_UINT8*)(LPCTSTR)selectingString);
				}
			} else {
				// TODO
				// wlf_learn_noconversion(m_wfcClass, WFC_UINT8 *);
			}

			// 引き続き残りの読みで候補取得(予測の場合は読み長さ０でも)

			fixedString += selectingString;

			yomiFixedString = yomiFixedString.Right(yomiFixedString.GetLength() - selectingYomiLength);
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

	// トグルリセット
	ResetToggle();

	return 0;
}

/**
 * @brief クリアキー押下処理
 */
void CIWnnLanguage::_ClearKey(WFC_UINT8* pWfcClass,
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
						convertedString = "";
						selectingString = "";
						selectingYomiLength = 0;
						m_CandidateListIndex = 0;
						m_IsCandidateListing = FALSE;
						m_IsCandidateSelecting = FALSE;
					}
				}
				else if (fixedString.GetLength() > 0) {
					// 確定文字削除(ないはず)
					fixedString =
						fixedString.Left(fixedString.GetLength() - 1);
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
							NJ_MAX_LEN,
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
		else if ((processMode & IWNNS_PROMODE_CORRECT_PREDICTION) != 0) {
			// 予測モード(補正)
			if (m_IsCandidateSelecting) {
				// 候補選択中→候補一覧表示状態
				m_IsCandidateSelecting = FALSE;
				selectingString = yomiFixedString;
				convertedString = "";
				processMode  &= ~IWNNS_PROMODE_CORRECT_PREDICTION;
			}
			else {
				processMode  &= ~IWNNS_PROMODE_CORRECT_PREDICTION;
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

	allString = fixedString + selectingString + convertedString;
	if (allString.GetLength() <= 0) {
		/*
		 * @todo previous_selectionをクリアするため
		 * wfc_clear_relation()を呼び出す
		 */
		wfc_clear_relation(pWfcClass);
	}

	ResetToggle();
}

/**
 * @brief ボタンインデックス取得処理
 */
void CIWnnLanguage::_GetDialogButtonIndex(CPoint point) 
{
	m_DlgButtonIndex = -1;

	if (qwertyArea.PtInRect(point)) {
		// 10モードじゃない かつ QWERTY領域の中
		CRect theButton;
		int gridX = (qwertyArea.right - qwertyArea.left) / 10;
		int gridY = (qwertyArea.bottom - qwertyArea.top) / 5;
		int idxX = (point.x - qwertyArea.left) / gridX;
		int idxY = (point.y - qwertyArea.top)  / gridY;
		idxX = (idxX > 9) ? 9 : idxX;
		idxY = (idxY > 4) ? 4 : idxY;

		theButton.left   = gridX * idxX + qwertyArea.left;
		theButton.top    = gridY * idxY + qwertyArea.top;
		theButton.right  = theButton.left + 30;
		theButton.bottom = theButton.top  + 36;

		// 個別ボタンの上？
		if (theButton.PtInRect(point)) {
			int idx = idxY * 10 + idxX;

			// QWERTYキーの範囲？
			if (idx < s_qwertyAlpha.GetLength()) {
				if(_IsSpaceIdx(idx) == TRUE) {
					m_DlgButtonIndex = 44;
				}
				else {
					m_DlgButtonIndex = idx;
				}
			}
		}
	}

	// それ以外のキー
	int noButtons = sizeof(buttonsRect) / sizeof(CRect);
	for (int i = 0; i < noButtons; i++) {
		if (buttonsRect[i].PtInRect(point)) {
			m_DlgButtonIndex = i | MISCKEY;
			break;  // from for-loop
		}
	}
}


/**
 * @brief 候補一覧表示文字列取得処理
 */
BOOL CIWnnLanguage::GetCandidateList(CString& cand)
{
	struct CAND_LIST*  cp;
	struct CAND_LIST*  cp2;
	int                cSize  = (int)m_CandArray->GetSize();
	BOOL               result = FALSE;
	FILE*              fp;



	if( m_IsCandidateListing != 0) {
		cand = "";
		fp  = fopen("candidateView.txt", "wb");
				
		for (int i = 0; i <  cSize; i++) {
			BOOL newLine = FALSE;

			cp = (struct CAND_LIST *)m_CandArray->GetAt(i);
			if ((i+1) < cSize) {
				cp2 = (struct CAND_LIST *)m_CandArray->GetAt(i+1);
				newLine = cp2->newLine;
			}

			if (newLine) {
				cand += (cp->candidate + "\n");
			} else {
				cand += (cp->candidate + " ");
			}

			if(fp != 0) {
				fwrite((LPCTSTR)(cp->candidate + _T("\r\n")),
						(cp->candidate.GetLength() + 2) * sizeof(TCHAR),
						1,
						fp);
			}
		}
		if(fp != 0) {
			fclose(fp);
		}

		result = TRUE;
	}
	return result;
}

/**
 * @brief 候補一覧表示選択候補取得処理
 */
BOOL CIWnnLanguage::GetCandidateSelect(struct CAND_LIST** pCand)
{
	BOOL               result = FALSE;

	if( m_IsCandidateSelecting == TRUE) {
		*pCand = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
		result = TRUE;
	}

	return result;
}

/**
 * @brief 候補一覧文字列装飾処理
 */
void CIWnnLanguage::DecorateCandidates(CRichEditCtrl& cRichEditCtrl, BOOL bColoring)
{
	int                 size;
	int                 count;
	struct CAND_LIST*   pElem;
	CHARFORMAT2         cForm;
	BOOL                sysColor = TRUE;
	char                colorR;
	char                colorG;
	char                colorB;

	if(bColoring == TRUE) {
		size  = (int)m_CandArray->GetSize();
		cRichEditCtrl.GetSelectionCharFormat((CHARFORMAT&)cForm);
		cForm.dwMask |= CFM_COLOR;

		cRichEditCtrl.HideSelection(TRUE, FALSE);
		for(count = 0; count < size; count++) {
			pElem = (struct CAND_LIST *)m_CandArray->GetAt(count);
			colorR             = (pElem->color >> (8 * 3)) & 0xFF;
			colorG             = (pElem->color >> (8 * 2)) & 0xFF;
			colorB             = (pElem->color >> (8 * 1)) & 0xFF;
			cForm.crTextColor  = RGB(colorR, colorG, colorB);
			cForm.dwEffects   &= ~CFE_AUTOCOLOR;
			cRichEditCtrl.SetSel(pElem->index, pElem->index + pElem->length);
			cRichEditCtrl.SetSelectionCharFormat((CHARFORMAT&)cForm);
		}
		cRichEditCtrl.HideSelection(FALSE, TRUE);
	}

	if(GetCandidateSelect(&pElem) == TRUE) {

		cRichEditCtrl.SetSel(pElem->index, pElem->index + pElem->length);
		if( (bColoring == TRUE)
		 && (pElem->color != COLOR_DEFAULT)) {
			cRichEditCtrl.HideSelection(TRUE, TRUE);
			cForm.cbSize = sizeof(CHARFORMAT2);
			SendMessage(cRichEditCtrl, EM_GETCHARFORMAT, 0, (LPARAM)&cForm);
			cForm.dwMask       = (CFM_COLOR | CFM_BACKCOLOR);
			cForm.dwEffects   &= ~CFE_AUTOCOLOR;
			cForm.dwEffects   &= ~CFE_AUTOBACKCOLOR;
			colorR             = (pElem->color >> (8 * 3)) & 0xFF;
			colorG             = (pElem->color >> (8 * 2)) & 0xFF;
			colorB             = (pElem->color >> (8 * 1)) & 0xFF;
			cForm.crBackColor = RGB(colorR, colorG, colorB);
			cForm.crTextColor = RGB(0xFF, 0xFF, 0xFF);
			SendMessage(cRichEditCtrl, EM_SETCHARFORMAT, 1, (LPARAM)&cForm);
		}
		else {
			cRichEditCtrl.HideSelection(FALSE, TRUE);
		}
	}
	else {
		cRichEditCtrl.SetSel(0, 0);
	}
}

/**
 * @brief pre候補一覧表示文字列取得処理
 */
BOOL CIWnnLanguage::GetPreCandidateList(CString& cand)
{
	return FALSE;
}

/**
 * @brief pre候補一覧表示文字列取得処理
 */
BOOL CIWnnLanguage::GetPreCandidateSelect(struct CAND_LIST** pCand)
{
	return FALSE;
}

/**
 * @brief CNYomi文字列更新処理
 */
BOOL CIWnnLanguage::RenewCNYomi(CString&  cnyomiText)
{
	return FALSE;
}

/**
 * @briefフンフン入力処理
 */
void  CIWnnLanguage::_HunHunInput(int   buttonIndex,
		WFC_UINT8*  pWfcClass,
		CString&    fixedString,
		CString&    yomiFixedString,
		CString&    selectingString,
		CString&    convertedString,
		int         selectingYomiLength,
		int&        yomiIndex,
		BOOL&       processMode)
{
	int    stroke_min = 0;
	int    stroke_max = NJ_MAX_LEN;
	
	if(yomiFixedString.IsEmpty() == 0)
	{
		// TODO:YomiIndexは候補選択(もしくは無変換)時に更新すればよい。
		yomiIndex = fixedString.GetLength();

		if(buttonIndex == IWWNS_DLGBTN_RIGHT)
		{
			if (processMode == IWNNS_PROMODE_PREDICTION)
			{
				m_YomiHunHunString += "*";
			}
		}
		else if(buttonIndex == IWWNS_DLGBTN_LEFT)
		{
			if(m_YomiHunHunString.IsEmpty() == 0)
			{
				m_YomiHunHunString.Delete(m_YomiHunHunString.GetLength() - 1, 1);
			}
		}
		else if(buttonIndex == IWWNS_DLGBTN_CLR)
		{
			_HunHunReset();
		}
		if(m_YomiHunHunString.IsEmpty() == 0)
		{
			convertedString   = yomiFixedString;
			stroke_min = yomiFixedString.GetLength() + m_YomiHunHunString.GetLength();
//			stroke_max = yomiFixedString.GetLength() + m_YomiHunHunString.GetLength();
			stroke_max = NJ_MAX_LEN;
		}

		if (processMode == IWNNS_PROMODE_PREDICTION)
		{
			// 候補一覧取得(→m_CandArrayに設定される)
			GetCandidates(pWfcClass,
					yomiFixedString,
					0,
					selectingYomiLength,
					selectingString,
					convertedString,
					stroke_min,
					stroke_max,
					processMode);
		}
	}
}

/**
 * @brief フンフン入力リセット処理
 */
void CIWnnLanguage::_HunHunReset()
{
	m_YomiHunHunString.Empty();
}

/**
 * @brief フォーカス描画処理
 * @param int       buttonIndex
 * @return void
 */
void CIWnnLanguage::_DrawFocus(CDC* pDC)
{
	CBrush redBrush, *oldB;
	CPen   redPen,   *oldPen;

	redBrush.CreateSolidBrush(RGB(255, 0, 0));
	oldB = pDC->SelectObject(&redBrush);
	m_ButtonDrawRect.SetRect(0, 0, 0, 0);

	if(m_DlgButtonIndex >= 0) {
		if( IsMiscKey(m_DlgButtonIndex) == FALSE ) {
			int gridX = (qwertyArea.right - qwertyArea.left) / 10;
			int gridY = (qwertyArea.bottom - qwertyArea.top) / 5;
			int idxX  = m_DlgButtonIndex % 10;
			int idxY  = m_DlgButtonIndex / 10;

			m_ButtonDrawRect.left   = gridX * idxX + qwertyArea.left - 5; // -5微調整
			m_ButtonDrawRect.top    = gridY * idxY + qwertyArea.top;
			if(_IsSpaceIdx(m_DlgButtonIndex) == TRUE) {
				m_ButtonDrawRect.right  = m_ButtonDrawRect.left + 30 * 2;
			}
			else {
				m_ButtonDrawRect.right  = m_ButtonDrawRect.left + 30;
			}
			m_ButtonDrawRect.bottom = m_ButtonDrawRect.top  + 40;

			pDC->FrameRect(&m_ButtonDrawRect, &redBrush); 
		}
		else {
			m_ButtonDrawRect = buttonsRect[_GetMiscKey(m_DlgButtonIndex)];
			m_ButtonDrawRect.left -= 5; // -5微調整

			if(_GetMiscKey(m_DlgButtonIndex) == IWWNS_DLGBTN_CENTER) {
				/* センターキーの場合 */
				redPen.CreatePen(PS_SOLID, 0, RGB(255, 0, 0));
				oldPen = pDC->SelectObject(&redPen);
	 			CPoint start(m_ButtonDrawRect.left + m_ButtonDrawRect.Width()/2, m_ButtonDrawRect.top);
				pDC->Arc(&m_ButtonDrawRect, start, start);
				pDC->SelectObject(oldPen);
			}
			else if( (_GetMiscKey(m_DlgButtonIndex) >= IWWNS_DLGBTN_LEFT)
			 && (_GetMiscKey(m_DlgButtonIndex) <= IWWNS_DLGBTN_UP)) {
				/* 上下左右キーの場合 */
				redPen.CreatePen(PS_SOLID, 0, RGB(255, 0, 0));
				oldPen = pDC->SelectObject(&redPen);

				CRect   oCircumscribe(481, 74, 486 + 162, 74 + 166);
				CRect   iCircumscribe(528 - 5, 115 - 3, 528 + 78, 115 + 82 + 3);
				CRect   oInscript(505, 98, 619, 212);
				CRect   iInscript(534, 127, 590, 183);
				CPoint  cStart; 
				CPoint  cEnd; 

				switch(_GetMiscKey(m_DlgButtonIndex)) {
				case IWWNS_DLGBTN_LEFT        :
					cStart = iInscript.TopLeft();
					pDC->MoveTo(cStart);

					cStart = oInscript.TopLeft();
					cEnd   = oInscript.BottomRight();
					cEnd.x = cStart.x;
					pDC->ArcTo(oCircumscribe, cStart, cEnd);

					cStart     = iInscript.TopLeft();
					cEnd       = iInscript.BottomRight();
					cEnd.x     = cStart.x;
					pDC->LineTo(cEnd);

					cStart = iInscript.TopLeft();
					pDC->MoveTo(cStart);

					cEnd   = iInscript.BottomRight();
					cEnd.x = cStart.x;
					pDC->ArcTo(iCircumscribe, cStart, cEnd);
					break;

				case IWWNS_DLGBTN_RIGHT       :
					cStart   = iInscript.BottomRight();
					pDC->MoveTo(cStart);

					cStart   = oInscript.BottomRight();
					cEnd     = oInscript.TopLeft();
					cEnd.x   = cStart.x;
					pDC->ArcTo(oCircumscribe, cStart, cEnd);

					cStart   = iInscript.TopLeft();
					cEnd     = iInscript.BottomRight();
					cEnd.y   = cStart.y;
					pDC->LineTo(cEnd);

					cStart   = iInscript.BottomRight();
					pDC->MoveTo(cStart);

					cEnd   = iInscript.TopLeft();
					cEnd.x = cStart.x;
					pDC->ArcTo(iCircumscribe, cStart, cEnd);
					break;

				case IWWNS_DLGBTN_UP        :
					cStart   = iInscript.TopLeft();
					cEnd     = iInscript.BottomRight();
					cStart.x = cEnd.x;
					pDC->MoveTo(cStart);

					cStart   = oInscript.BottomRight();
					cEnd     = oInscript.TopLeft();
					cStart.y = cEnd.y;
					pDC->ArcTo(oCircumscribe, cStart, cEnd);

					cEnd       = iInscript.TopLeft();
					pDC->LineTo(cEnd);

					cStart     = iInscript.BottomRight();
					cEnd       = iInscript.TopLeft();
					cStart.y   = cEnd.y;
					pDC->MoveTo(cStart);

					pDC->ArcTo(iCircumscribe, cStart, cEnd);
					break;

				case IWWNS_DLGBTN_DOWN        :
					cStart   = iInscript.TopLeft();
					cEnd     = iInscript.BottomRight();
					cStart.y = cEnd.y;
					pDC->MoveTo(cStart);

					cStart = oInscript.TopLeft();
					cEnd   = oInscript.BottomRight();
					cStart.y = cEnd.y;
					pDC->ArcTo(oCircumscribe, cStart, cEnd);

					cEnd       = iInscript.BottomRight();
					pDC->LineTo(cEnd);

					cStart     = iInscript.TopLeft();
					cEnd       = iInscript.BottomRight();
					cStart.y   = cEnd.y;
					pDC->MoveTo(cStart);
					pDC->ArcTo(iCircumscribe, cStart, cEnd);
					break;
				}
				pDC->SelectObject(&oldPen);
			}
			else {
				pDC->FrameRect(&m_ButtonDrawRect, &redBrush); 
			}
		}
	}

	pDC->SelectObject(oldB);
}

/**
 * @brief ダイレクト入力文字列挿入処理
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
void CIWnnLanguage::SetDirectInput(WFC_UINT8* pWfcClass,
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
	BOOL     preAlt         = isAlt;
	WCHAR    aLetter        = 0x0000;


	if (m_IsCandidateSelecting) {
		// 候補選択中の文字入力
		// →確定、引き続き文字入力
		FixString(pWfcClass,
				fixedString,
				selectingString,
				convertedString,
				yomiFixedString,
				yomiUnspecifiedString,
				selectingYomiLength,
				processMode);
	}

	if(_IsToggleON() == FALSE) {
		/*
		 * トグル設定がOFFの場合、トグル状態をリセット
		 */
		ResetToggle();
	}

	if( (IsOpeningSentence(fixedString,
					selectingString,
					convertedString,
					yomiUnspecifiedString) == TRUE)
	 && (processMode == IWNNS_PROMODE_PREDICTION)) {
		isShift = TRUE;
		isAlt   = FALSE;
	}
	else if(_IsToggleON() == FALSE) {
		isShift = FALSE;
		isAlt   = FALSE;
	}

	if( (isShift != preShift)
	 || (isAlt   != preAlt)) {
		SetBitmap(isShift, isAlt, pStBitmap);
	}

	if(processMode == IWNNS_PROMODE_PREDICTION) {
		// 候補一覧取得(→m_CandArrayに設定される)
		m_YomiHunHunString.Empty();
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

	return;
}

/**
 * @brief 候補削除処理
 */
void CIWnnLanguage::DeleteWord(WFC_UINT8 *pWfcClass,
		CString    yomi,
		int        delimIdx,
		int&       yomiLen,
		CString&   selStr,
		CString&   convStr,
		int        stroke_min,
		int        stroke_max,
		int        processMode)
{

	WFC_INT16 ret = 0;
	int iret = 0;
	CString msgstr;

	/* 削除するかのメッセージボックスを表示 */
	msgstr = _T("候補：") + selStr + _T(" を削除します。よろしいですか？");
	iret = MessageBox(NULL, (LPCTSTR)msgstr, _T("候補削除"), MB_OKCANCEL);

	/* "OK"が選択された場合のみ処理を実施 */
	if (iret == IDOK) {
		/* 指定されたIndex番号で候補削除 */
		ret = wfc_delete_word(pWfcClass, m_CandidateListIndex);

		if (ret >= 0) {
			m_IsCandidateSelecting = FALSE;
			/* 削除した結果を元に再度検索を実施 */
			GetCandidates(pWfcClass,
					yomi,
					delimIdx,
					yomiLen,
					selStr,
					convStr,
					stroke_min,
					stroke_max,
					processMode);
		}
	}
	return;
}
