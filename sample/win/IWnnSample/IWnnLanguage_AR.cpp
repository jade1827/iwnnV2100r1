// @file IWnnLanguage_AR.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_AR.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL   CIWnnLanguage_AR::m_ToggleSetting = TRUE;
BOOL   CIWnnLanguage_AR::m_ToggleFlg = FALSE;

char CIWnnLanguage_AR::m_szFont[] = DEF_FONT_AR;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_AR::CIWnnLanguage_AR()
	: CIWnnLanguage()
{
	m_Lang          = LANG_TYPE_AR_FULL;
	m_LangMode      = LANGID_AR;
	m_LangText      = _T("Arabic Full Key");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("Lang");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");

	m_KeyMap        = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,||@-+  '.||");
	m_KeyMap.SetAt(10, 0x0636);
	m_KeyMap.SetAt(11, 0x0635);
	m_KeyMap.SetAt(12, 0x062b);
	m_KeyMap.SetAt(13, 0x0642);
	m_KeyMap.SetAt(14, 0x0641);
	m_KeyMap.SetAt(15, 0x063a);
	m_KeyMap.SetAt(16, 0x0639);
	m_KeyMap.SetAt(17, 0x0647);
	m_KeyMap.SetAt(18, 0x062d);
	m_KeyMap.SetAt(19, 0x062c);

	m_KeyMap.SetAt(20, 0x0634);
	m_KeyMap.SetAt(21, 0x0633);
	m_KeyMap.SetAt(22, 0x064a);
	m_KeyMap.SetAt(23, 0x0628);
	m_KeyMap.SetAt(24, 0x0644);
	m_KeyMap.SetAt(25, 0x0627);
	m_KeyMap.SetAt(26, 0x062a);
	m_KeyMap.SetAt(27, 0x0646);
	m_KeyMap.SetAt(28, 0x0645);
	m_KeyMap.SetAt(29, 0x0643);

	m_KeyMap.SetAt(31, 0x0621);
	m_KeyMap.SetAt(32, 0x0631);
	m_KeyMap.SetAt(33, 0x0648);
	m_KeyMap.SetAt(34, 0x0637);
	m_KeyMap.SetAt(35, 0x0627);
	m_KeyMap.SetAt(36, 0x0649);
	m_KeyMap.SetAt(37, 0x0629);
	m_KeyMap.SetAt(38, 0x062f);

	m_KeyMap.SetAt(46, 0x060c);
	m_KeyMap.SetAt(48, 0x061f);

	m_KeyMapA       = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,||@-+  '.||");
	m_KeyMapA.SetAt(10, 0x0636);
	m_KeyMapA.SetAt(11, 0x0635);
	m_KeyMapA.SetAt(12, 0x062b);
	m_KeyMapA.SetAt(13, 0x0642);
	m_KeyMapA.SetAt(14, 0x0641);
	m_KeyMapA.SetAt(15, 0x063a);
	m_KeyMapA.SetAt(16, 0x0639);
	m_KeyMapA.SetAt(17, 0x0647);
	m_KeyMapA.SetAt(18, 0x062d);
	m_KeyMapA.SetAt(19, 0x062c);

	m_KeyMapA.SetAt(20, 0x0634);
	m_KeyMapA.SetAt(21, 0x0633);
	m_KeyMapA.SetAt(22, 0x064a);
	m_KeyMapA.SetAt(23, 0x0628);
	m_KeyMapA.SetAt(24, 0x0644);
	m_KeyMapA.SetAt(25, 0x0627);
	m_KeyMapA.SetAt(26, 0x062a);
	m_KeyMapA.SetAt(27, 0x0646);
	m_KeyMapA.SetAt(28, 0x0645);
	m_KeyMapA.SetAt(29, 0x0643);

	m_KeyMapA.SetAt(31, 0x0621);
	m_KeyMapA.SetAt(32, 0x0631);
	m_KeyMapA.SetAt(33, 0x0648);
	m_KeyMapA.SetAt(34, 0x0637);
	m_KeyMapA.SetAt(35, 0x0644);
	m_KeyMapA.SetAt(36, 0x0649);
	m_KeyMapA.SetAt(37, 0x0629);
	m_KeyMapA.SetAt(38, 0x062f);

	m_KeyMapA.SetAt(46, 0x060c);
	m_KeyMapA.SetAt(48, 0x061f);

	m_KeyMapS       = _T("!\"#$%&/)(=|||| || <>||][| / \"||||{}||,||| _*  |: |");
	m_KeyMapS.SetAt(10, 0x064e);
	m_KeyMapS.SetAt(11, 0x064b);
	m_KeyMapS.SetAt(12, 0x064f);
	m_KeyMapS.SetAt(13, 0x064c);
	m_KeyMapS.SetAt(15, 0x00f7);
	m_KeyMapS.SetAt(16, 0x00d7);

	m_KeyMapS.SetAt(20, 0x0650);
	m_KeyMapS.SetAt(21, 0x064d);
	m_KeyMapS.SetAt(24, 0x0640);

	m_KeyMapS.SetAt(31, 0x007e);
	m_KeyMapS.SetAt(32, 0x0652);
	m_KeyMapS.SetAt(35, 0x2018);
	m_KeyMapS.SetAt(36, 0x2019);
	m_KeyMapS.SetAt(38, 0x0651);

	m_KeyMapS.SetAt(46, 0x061b);

	m_DlgButtonIndex = -1;
	m_BytesPerLetter = 1;
	m_CandidateListLength = 30;

	LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_AR::~CIWnnLanguage_AR()
{
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_AR::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_AR);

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
void CIWnnLanguage_AR::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_ARFULL);
	m_BitmapA.LoadBitmap(IDB_BMP_ARFULL_A);
	m_BitmapS.LoadBitmap(IDB_BMP_ARFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_AR::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_AR::BuildCharFormat(CHARFORMAT& charFormat)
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
BOOL CIWnnLanguage_AR::_IsToggleON()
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
void CIWnnLanguage_AR::_MiscKey(WFC_UINT8* pWfcClass,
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
WCHAR CIWnnLanguage_AR::_CharacterKey(WFC_UINT8* pWfcClass,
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

	if (m_DlgButtonIndex == 35) {
        if ((convertedString.GetAt(convertedString.GetLength() - 1) == 0x0627) &&
            (m_ToggleFlg == false)) {
            convertedString.Insert(convertedString.GetLength() - 1, 0x0644);
            m_ToggleFlg = true;
        }
    } else {
        m_ToggleFlg = false;
    }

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

	if( (isShift != preShift)
	 || (isAlt   != preAlt)) {
		SetBitmap(isShift, isAlt, pStBitmap);
	}

	return aLetter;
}

