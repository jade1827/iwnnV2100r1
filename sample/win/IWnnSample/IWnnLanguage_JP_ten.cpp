// @file IWnnLanguage_JP_ten.cpp
//

#include "stdafx.h"

#include <richedit.h>

#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnLanguage_JP_ten.h"
#include "IWnnLanguage_JP.h"



#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_JP_ten::CIWnnLanguage_JP_ten()
	: CIWnnLanguage__ten()
{
	m_Lang          = LANG_TYPE_JP_10;
	m_LangMode      = LANGID_JP;
	m_LangText      = _T("日本語 10キー");

	m_CandModeText  = _T("Prediction");
	m_SoftKeyLT     = _T("Conversion");
	m_SoftKeyLB     = _T("");
	m_SoftKeyRT     = _T("英数ｶﾅ");
	m_SoftKeyRB     = _T("Correct");

	m_KeyMap.SetSize(11);
	m_KeyMap[0]   = _T("あいうえおぁぃぅぇぉ１");
	m_KeyMap[1]   = _T("かきくけこ２");
	m_KeyMap[2]   = _T("さしすせそ３");
	m_KeyMap[3]   = _T("たちつてとっ４");
	m_KeyMap[4]   = _T("なにぬねの５");
	m_KeyMap[5]   = _T("はひふへほ６");
	m_KeyMap[6]   = _T("まみむめも７");
	m_KeyMap[7]   = _T("やゆよゃゅょ８");
	m_KeyMap[8]   = _T("らりるれろ９");
	m_KeyMap[9]   = _T("");
	m_KeyMap[10]  = _T("わをんゎ、。ー・～！？－．／：＠＿‘゛゜＆＝ヴ０");

	_BuildDakuonKeyMap();

	m_BytesPerLetter = 2;
	m_CandidateListLength = 30;

	m_ToggleIndex = 0;
	m_LastKey     = -1;
	m_DakLastKey  = -1; 
	m_DakuonCursor = 0;

	LoadBitmap();
}


/**
 * @brief デストラクタ
 */
CIWnnLanguage_JP_ten::~CIWnnLanguage_JP_ten()
{
	_DestructDakuonKeyMap();
}


/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_JP_ten::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat)
{
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS *)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_JA);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt = WFC_OPTION_RENBUN;
    dic_set_option.ext_mode     = NJ_OPT_FORECAST_COMPOUND_WORD|NJ_OPT_COMPOUND_UNIQ_LEARN;

    dic_set_option.limit_renbun_cand_flg = WFC_LIMIT_RENBUN_CANDIDATE_ON;
    memcpy(dic_set_option.limit_renbun_cand_set, wfc_limit_renbun_cand_set_tbl, (sizeof(WFC_LIMIT_RENBUN_CAND_SET) * 3));

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_jp_ten, CHARSET_TABLE_JP_TEN_CNT, NULL, 0, NULL, 0);

    wfc_set_correct_option(pWfcClass, m_Lang, NJ_DEFAULT_CORRECT_STRENGTH, NJ_DEFAULT_CORRECT_DIFF_LIMIT,
                           NJ_DEFAULT_CORRECT_COST, NJ_DEFAULT_CORRECT_COST, NJ_DEFAULT_CORRECT_COST,
                           (NJ_CORRECT_REPLACE_COSTSET*)&replace_costset_jp_ten);

    wfc_set_giji_table(pWfcClass, m_Lang, (NJ_GIJISET*)&giji_predict_jp_ten,
                                          (NJ_GIJISET*)&giji_convert_jp_ten,
                                          (NJ_GIJISET*)&giji_eisukana_jp_ten);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp      = TRUE;
}

/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_JP_ten::LoadBitmap()
{
	m_Bitmap.LoadBitmap(IDB_BMP_JP10);
	m_BitmapA.LoadBitmap(IDB_BMP_JP10_A);
	m_BitmapS.LoadBitmap(IDB_BMP_JP10_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_JP_ten::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap)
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
void CIWnnLanguage_JP_ten::BuildCharFormat(CHARFORMAT& charFormat)
{
	charFormat.cbSize   = sizeof(charFormat);
	charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = SHIFTJIS_CHARSET;
	charFormat.yHeight  = 14 * 20;
	memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
	MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_JP::m_szFont, (int)strlen(CIWnnLanguage_JP::m_szFont),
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
WCHAR CIWnnLanguage_JP_ten::_CharacterKey(WFC_UINT8* pWfcClass,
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
	WCHAR    aLetter  = 0x0000;

	if( m_IsCandidateSelecting
	 || ( ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_CONVERSION)
	 && m_IsCandidateListing) || ((processMode & IWNNS_PROMODE_EISUKANA) != 0)) {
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

	if (m_DlgButtonIndex == 9){
		/*
		 * 濁点トグル
		 */
		if (m_DlgButtonIndex != m_LastKey){
			m_DakLastKey       = m_LastKey;
			m_LastKey          = m_DlgButtonIndex;	
			m_DakuonCursor     = 0;
		}

		CDakuonKeyList*  cList;
		POSITION         cursor;

		if( (m_DakLastKey != -1)
		 && (m_DakuonKeyMap.Lookup(m_KeyMap[m_DakLastKey], (void*&)cList) != 0)) {
			if(convertedString.IsEmpty() == TRUE) {
				/*
				 * convertedStringが空の場合、
				 * selectingString終端文字を抽出
				 */
				convertedString = selectingString.Right(1);
				selectingString.Delete(selectingString.GetLength() - 1);
			}

			convertedString.Delete(convertedString.GetLength()-1);
			cursor = cList->FindIndex(m_DakuonCursor);
			if(cursor != NULL) {
				CString keyMap = cList->GetAt(cursor);

				if(iswspace(keyMap[m_ToggleIndex]) != 0) {
					/*
					 * keyMapの文字が空白だった場合、
					 * トグルの先頭文字に戻る(た行の濁点トグル)
					 */
					aLetter = m_KeyMap[m_DakLastKey][m_ToggleIndex];
					m_DakuonCursor = 0;
				}
				else {
					aLetter = keyMap[m_ToggleIndex];
					m_DakuonCursor++;
				}
			}
			else {
				/*
				 * keyMapリストの終端を超えた場合、
				 * トグルの先頭文字に戻る
				 */
				aLetter = m_KeyMap[m_DakLastKey][m_ToggleIndex];
				m_DakuonCursor = 0;
			}
			convertedString += aLetter;
		}
	}
	else if (m_DlgButtonIndex == 11){ //改行?

	}
	else {	
		if (m_LastKey != m_DlgButtonIndex){ //異なるキーを押す
			m_LastKey = m_DlgButtonIndex;
			m_ToggleIndex = 0;
			aLetter          = m_KeyMap[m_LastKey][m_ToggleIndex];

		} else { //同じキーを押す（トグル）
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
			if(m_ToggleIndex == m_KeyMap[m_DlgButtonIndex].GetLength()){
				m_ToggleIndex = 0;
			}
			convertedString.Delete(convertedString.GetLength()-1);
			aLetter          = m_KeyMap[m_LastKey][m_ToggleIndex];
		}
		convertedString += aLetter;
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
void CIWnnLanguage_JP_ten::_MiscKey(WFC_UINT8* pWfcClass,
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

	int    buttonIndex = _GetMiscKey(m_DlgButtonIndex);

	// それ以外のキー
	switch (buttonIndex) {
	case IWWNS_DLGBTN_MAIL        :
	case IWWNS_DLGBTN_SOFT_L1 :

		if (((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_PREDICTION)
		     || ((processMode & ~IWNNS_PROMODE_CORRECT_PREDICTION) == IWNNS_PROMODE_PREDICTION)){
			/* 予測モード → 変換モードへ遷移 */
			processMode            = IWNNS_PROMODE_CONVERSION;
			m_IsCandidateSelecting = FALSE;
			m_CandidateListIndex   = 0;
			m_RenewModeDisp        = TRUE;
			m_SoftKeyRT            = _T("");
			m_SoftKeyRB            = _T("");
			m_YomiHunHunString.Empty();

		}
		else if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_CONVERSION) {
			/* 変換モード → 予測モードへ遷移 */
			processMode            = IWNNS_PROMODE_PREDICTION;
			m_RenewModeDisp        = TRUE;
			m_SoftKeyRT            = _T("英数ｶﾅ");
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

	case IWWNS_DLGBTN_ANY     :
	case IWWNS_DLGBTN_SOFT_R1 :
		/* 英数カナモードは予測モードの時のみ実行する。 */
		if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_PREDICTION) {
			processMode |= IWNNS_PROMODE_EISUKANA;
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

	default :
		CIWnnLanguage__ten::_MiscKey(pWfcClass,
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
		break;
	}
}

/**
 * @brief 濁音インデックス変換処理
 */
int CIWnnLanguage_JP_ten::_HiraToDakIndex(int dakLastKey)
{
	int x;
	switch(dakLastKey){
	case -1:
		x = -1;
		break;
	case 0:
		x = 5;
		break;
	case 1:
		x = 0;
		break;
	case 2:
		x = 1;
		break;
	case 3:
		x = 2;
		break;
	case 4:
		x = -1;
		break;
	case 5:
		x = 3;
		break;
	case 6:
		x = -1;
		break;
	case 7:
		x = 6;
		break;
	case 8:
		x = -1;
		break;
	case 9:
		x = -1;
		break;
	case 10:
		x = 7;
		break;
	case 11:
		x = -1;
		break;

	}
	return x;
}

/**
 * @brief 濁音KeyMap構築処理
 */
void CIWnnLanguage_JP_ten::_BuildDakuonKeyMap(void)
{
	CDakuonKeyList*  cList;

	cList = new CDakuonKeyList();
	cList->AddTail( _T("ぁぃぅぇぉあいうえお１"));
	m_DakuonKeyMap.SetAt(m_KeyMap[0], cList);

	cList = new CDakuonKeyList();
	cList->AddTail(_T("がぎぐげご２"));
	m_DakuonKeyMap.SetAt(m_KeyMap[1], cList);

	cList = new CDakuonKeyList();
	cList->AddTail(_T("ざじずぜぞ３"));
	m_DakuonKeyMap.SetAt(m_KeyMap[2], cList);

	cList = new CDakuonKeyList();
	cList->AddTail(_T("だぢづでどつ４"));
	cList->AddTail(_T("  っ  づ４"));
	m_DakuonKeyMap.SetAt(m_KeyMap[3], cList);

	cList = new CDakuonKeyList();
	cList->AddTail(_T("ばびぶべぼ６"));
	cList->AddTail(_T("ぱぴぷぺぽ６"));
	m_DakuonKeyMap.SetAt(m_KeyMap[5], cList);

	cList = new CDakuonKeyList();
	cList->AddTail(_T("ゃゅょやゆよ８"));
	m_DakuonKeyMap.SetAt(m_KeyMap[7], cList);

	cList = new CDakuonKeyList();
	cList->AddTail(_T("ゎをんわ、。ー・～！？－．／：＠＿‘゛゜＆＝ヴ０"));
	m_DakuonKeyMap.SetAt(m_KeyMap[10], cList);
}

/**
 * @brief 濁音KeyMap解放処理
 */
void CIWnnLanguage_JP_ten::_DestructDakuonKeyMap(void)
{
	POSITION          position = m_DakuonKeyMap.GetStartPosition();
	CDakuonKeyList*   cList    = NULL;
	CString           key;

	while(position != NULL) {
		m_DakuonKeyMap.GetNextAssoc(position, key, (void*&)cList);
		if(cList != NULL) {
			delete cList;
			cList = NULL;
		}
	}
}

/**
 * @brief 予測変換オプション追加設定関数
 */
void CIWnnLanguage_JP_ten::AddPredictionOption(WFC_CONVERSION_OPTION *conv_option)
{
    /* 助詞補完予測・不自然な変換抑制 有効 */
    conv_option->option_mode |= NJ_PARTICLE_COMPLEMENT_YOSOKU_ON | NJ_CONTROL_CONV_ON;

    /* カタカナ候補表示指定位置 */
    conv_option->katakana_order_pos = 5;

    /* 予測候補表示順変更 有効 */
    conv_option->prediction_cand_order_flg = WFC_PRED_CAND_ORDER_ON;

    return;
}
