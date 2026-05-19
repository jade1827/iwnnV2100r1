// @file IWnnLanguage__ten.cpp
//

#include "stdafx.h"

#include <richedit.h>

extern "C" {
#include "nj_lib.h"
};

#include "wfc_lib.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnLanguage.h"
#include "IWnnLanguage__ten.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

const CRect tenkeyArea     = CRect(414, 342, 750, 632);//623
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

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage__ten::CIWnnLanguage__ten()
{
	m_Lang          = LANG_TYPE_EN_US_10M;
	m_LangMode      = LANGID_EN;
	m_LangText      = _T("Language 10 Base Class");

	m_CandModeText  = _T("");
	m_SoftKeyLT     = _T("");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("");
	m_SoftKeyRB     = _T("");
	m_YomiHunHunString = _T("");

	m_KeyMap.SetSize(12);
	m_KeyMap[0]     = _T(".@-_/:~");
	m_KeyMap[1]     = _T("abcABC2");
	m_KeyMap[2]     = _T("defDEF3");
	m_KeyMap[3]     = _T("ghiGHI4");
	m_KeyMap[4]     = _T("jklJKL5");
	m_KeyMap[5]     = _T("mnoMNO6");
	m_KeyMap[6]     = _T("pqrsPQRS7");
	m_KeyMap[7]     = _T("tuvTUV8");
	m_KeyMap[8]     = _T("wxyzWXYZ9");
	m_KeyMap[9]     = _T("*");
	m_KeyMap[10]    = _T("0");
	m_KeyMap[11]    = _T("#,?! ");


	m_DlgButtonIndex     = -1;
	m_RenewModeDisp      = TRUE;
	m_RenewAllDisp       = TRUE;

	m_IsCandidateListing   = FALSE;
	m_IsCandidateSelecting = FALSE;
	m_CandidateListIndex   = 0;

	m_CandArray      = new CObArray;
	m_LeftClickFlg = FALSE;
}


/**
 * @brief デストラクタ
 */
CIWnnLanguage__ten::~CIWnnLanguage__ten()
{
}


/**
 * @brief ボタン押下処理
 * @param CDialog*  pDialog
 * @param CStatic*  pStBitmap
 * @param UINT      nFlags
 * @param CPoint    point
 * @return void
 */
void CIWnnLanguage__ten::OnLButtonDown(CDialog* pDialog,
				CStatic*   pStBitmap,
				UINT       nFlags,
				CPoint     point)

{
	_GetDialogButtonIndex(point) ;

	CDC*    pDC = pStBitmap->GetDC();
	CBrush  redBrush, *oldB;

	m_ButtonDrawRect.SetRect(0, 0, 0, 0);

	if(m_DlgButtonIndex >= 0) {
		if( IsMiscKey(m_DlgButtonIndex) == FALSE ) {
			redBrush.CreateSolidBrush(RGB(255, 0, 0));
			oldB = pDC->SelectObject(&redBrush);
			int gridX = (tenkeyArea.right - tenkeyArea.left) / 3;
			int gridY = (tenkeyArea.bottom - tenkeyArea.top) / 4;
			int idxX = m_DlgButtonIndex % 3;
			int idxY = m_DlgButtonIndex / 3;

			m_ButtonDrawRect.left = gridX * idxX + tenkeyArea.left - 5; // -5微調整
			m_ButtonDrawRect.top  = gridY * idxY + tenkeyArea.top;
			m_ButtonDrawRect.right  = m_ButtonDrawRect.left + 90;
			m_ButtonDrawRect.bottom = m_ButtonDrawRect.top  + 54;

			pDC->FrameRect(&m_ButtonDrawRect, &redBrush); 
			pDC->SelectObject(oldB);
		}
		else {
			_DrawFocus(pStBitmap->GetDC());
		}
	}
}

/**
 * @brief キーボード入力キーリリース処理
 * @param UINT  nChar
 * @param UINT nRepCnt
 * @param UINT nFlags
 * return int
 */
int CIWnnLanguage__ten::OnKeyUp(UINT  nChar, UINT nRepCnt, UINT nFlags)
{
	return -1;
}


/**
 * @brief 
 */
int CIWnnLanguage__ten::PreTranslateMessage(MSG* pMsg, CIWnnLanguage* pLang) 
{
	if ( pMsg->message == WM_KEYUP ){
		UINT nChar = (UINT)pMsg->wParam;
		if ((nChar != VK_SHIFT) &&
			(nChar != VK_CONTROL)) {
			return pLang->OnKeyUp(nChar, 0, 0);
		} else {
			return -1;
		}
	}
	else if ( pMsg->message == WM_KEYDOWN ){
		return -1;
	}

	return -1;
}

/**
 * @brief 文字列確定処理
 */
int CIWnnLanguage__ten::FixString(WFC_UINT8 *pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingYomiLength,
			int&           processMode)
{
	int ret = CIWnnLanguage::FixString(pWfcClass,
				fixedString,
				selectingString,
				convertedString,
				yomiFixedString,
				yomiUnspecifiedString,
				selectingYomiLength,
				processMode);

	// 10キートグル初期化
	m_ToggleIndex = 0;
	m_LastKey     = -1;
	m_LeftClickFlg = FALSE;

	return ret;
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
WCHAR CIWnnLanguage__ten::_CharacterKey(WFC_UINT8* pWfcClass,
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
	WCHAR     aLetter  = 0x0000;


	if (m_LastKey != m_DlgButtonIndex){ // 異なるキー
		m_LastKey = m_DlgButtonIndex;
		m_ToggleIndex = 0;
		m_LeftClickFlg = FALSE;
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
		 convertedString = convertedString.Left(convertedString.GetLength()-1);
	}
	convertedString += m_KeyMap[m_LastKey][m_ToggleIndex];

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
void CIWnnLanguage__ten::_MiscKey(WFC_UINT8* pWfcClass,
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
	int      buttonIndex = _GetMiscKey(m_DlgButtonIndex);
	CString  allString;
	CString  tempString;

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
			m_LeftClickFlg = FALSE;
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
		allString = fixedString
					+ selectingString
					+ convertedString
					+ yomiUnspecifiedString;

		if( _IsPunct(allString.Right(1)) == TRUE) {
			selectingString     += convertedString;

			if( (selectingString.GetLength()        == 1)
			 && (_IsPunct(selectingString.Right(1)) == TRUE)
			 && (_IsPunct(fixedString.Right(2))     == FALSE)
			 && (fixedString.Right(1)               == " ")) {
				fixedString.Delete(fixedString.GetLength() - 1);
			}
			selectingYomiLength  = selectingString.GetLength();
			yomiFixedString      = selectingString;
			convertedString.Empty();
		}
		FixString(pWfcClass,
				fixedString,
				selectingString,
				convertedString,
				yomiFixedString,
				yomiUnspecifiedString,
				selectingYomiLength,
				processMode);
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
			else if((processMode == IWNNS_PROMODE_PREDICTION) &&
					(selectingYomiLength <= yomiFixedString.GetLength()) &&
					(m_YomiHunHunString.IsEmpty() != 0)) {
				// 文字入力後、左キー初回押下時の場合は、
				// カーソルの範囲はそのままで、stroke_maxを最大文字数に変更して
				// 予測候補の取得する。
				if (m_LeftClickFlg == TRUE) {
					_ExSelectingLength(FALSE,
							selectingYomiLength,
							yomiFixedString);
				}
				else {
					m_LeftClickFlg = TRUE;
				}
				GetCandidates(pWfcClass,
						yomiFixedString,
						selectingYomiLength,
						selectingYomiLength,
						selectingString,
						convertedString,
						0,
						selectingYomiLength,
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
				m_LeftClickFlg = FALSE;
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
			else if((processMode == IWNNS_PROMODE_PREDICTION) &&
					(selectingYomiLength < yomiFixedString.GetLength()) &&
					(m_YomiHunHunString.IsEmpty() != 0)) {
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
						selectingYomiLength,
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
			m_RenewModeDisp = TRUE;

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
 * @brief クリアキー押下処理
 */
void CIWnnLanguage__ten::_ClearKey(WFC_UINT8* pWfcClass,
			CString&       fixedString,
			CString&       selectingString,
			CString&       convertedString,
			CString&       yomiFixedString,
			CString&       yomiUnspecifiedString,
			int&           selectingStringLength,
			int&           selectingYomiLength,
			int&           processMode)
{

	CIWnnLanguage::_ClearKey(pWfcClass,
			fixedString,
			selectingString,
			convertedString,
			yomiFixedString,
			yomiUnspecifiedString,
			selectingStringLength,
			selectingYomiLength,
			processMode);

	// 10キートグル初期化
	m_ToggleIndex = 0;
	m_LastKey     = -1;
	m_LeftClickFlg = FALSE;

}


/**
 * @brief ボタンインデックス取得処理
 */
void CIWnnLanguage__ten::_GetDialogButtonIndex(CPoint point) 
{
	m_DlgButtonIndex = -1;

	if (tenkeyArea.PtInRect(point)){
		CRect theButton;
		int gridX = (tenkeyArea.right - tenkeyArea.left) / 3;
		int gridY = (tenkeyArea.bottom - tenkeyArea.top) / 4;
		int idxX = (point.x - tenkeyArea.left) / gridX;
		int idxY = (point.y - tenkeyArea.top)  / gridY;
		idxX = (idxX > 2) ? 2 : idxX;
		idxY = (idxY > 3) ? 3 : idxY;

		theButton.left = gridX * idxX + tenkeyArea.left;
		theButton.top  = gridY * idxY + tenkeyArea.top;
		theButton.right  = theButton.left + 92;
		theButton.bottom = theButton.top  + 56;

		// 個別ボタンの上？
		if (theButton.PtInRect(point)){
			m_DlgButtonIndex = idxY * 3 + idxX;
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

