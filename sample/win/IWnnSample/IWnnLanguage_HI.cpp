// @file IWnnLanguage_HI.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "IWnnToggleSetDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_HI.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_HI::m_ToggleSetting = TRUE;
BOOL CIWnnLanguage_HI::m_ToggleFlg = FALSE;

char CIWnnLanguage_HI::m_szFont[] = DEF_FONT_HI;

#define LIGATULE_TABLE_LEN    18
static CString ligatureTable[LIGATULE_TABLE_LEN][2] = {
    {_T("\u8001"), _T("\u0905\u0902")},
    {_T("\u8002"), _T("\u0905\u0903")},
    {_T("\u8003"), _T("\u0905\u094A")},
    {_T("\u8004"), _T("\u090F\u0945")},
    {_T("\u8005"), _T("\u094D\u0930")},
    {_T("\u8006"), _T("\u091C\u094D\u091E")},
    {_T("\u8007"), _T("\u0924\u094D\u0930")},
    {_T("\u8008"), _T("\u0915\u094D\u0937")},
    {_T("\u8009"), _T("\u0936\u094D\u0930")},
    {_T("\u800A"), _T("\u0905\u094C")},
    {_T("\u800B"), _T("\u090F\u0947")},
    {_T("\u800C"), _T("\u0905\u093E")},
    {_T("\u800D"), _T("\u0905\u094B")},
    {_T("\u800E"), _T("\u0930\u093C")},
    {_T("\u800F"), _T("\u090F\u0946")},
    {_T("\u8010"), _T("\u0928\u093C")},
    {_T("\u8011"), _T("\u0933\u093C")},
    {_T("\u8012"), _T("\u0905\u093E\u0945")}
};

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_HI::CIWnnLanguage_HI() : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_HI_FULL;
    m_LangMode     = LANGID_HI;
    m_LangText     = _T("Hindi Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,||@-+  '.||");

    m_KeyMap.SetAt(10, 0x094C);
    m_KeyMap.SetAt(11, 0x0948);
    m_KeyMap.SetAt(12, 0x093E);
    m_KeyMap.SetAt(13, 0x0940);
    m_KeyMap.SetAt(14, 0x0942);
    m_KeyMap.SetAt(15, 0x092C);
    m_KeyMap.SetAt(16, 0x0939);
    m_KeyMap.SetAt(17, 0x0917);
    m_KeyMap.SetAt(18, 0x0926);
    m_KeyMap.SetAt(19, 0x091C);

    m_KeyMap.SetAt(20, 0x094B);
    m_KeyMap.SetAt(21, 0x0947);
    m_KeyMap.SetAt(22, 0x094D);
    m_KeyMap.SetAt(23, 0x093F);
    m_KeyMap.SetAt(24, 0x0941);
    m_KeyMap.SetAt(25, 0x092A);
    m_KeyMap.SetAt(26, 0x0930);
    m_KeyMap.SetAt(27, 0x0915);
    m_KeyMap.SetAt(28, 0x0924);

    m_KeyMap.SetAt(31, 0x0946);
    m_KeyMap.SetAt(32, 0x0902);
    m_KeyMap.SetAt(33, 0x092E);
    m_KeyMap.SetAt(34, 0x0928);
    m_KeyMap.SetAt(35, 0x0935);
    m_KeyMap.SetAt(36, 0x0932);
    m_KeyMap.SetAt(37, 0x0938);
    m_KeyMap.SetAt(38, 0x0028);
    m_KeyMap.SetAt(39, 0x0029);

    m_KeyMap.SetAt(41, 0x8001); /* 合字 U+0905 + U+0902 */
    m_KeyMap.SetAt(42, 0x8002); /* 合字 U+0905 + U+003A */
    m_KeyMap.SetAt(43, 0x0921);
    m_KeyMap.SetAt(46, 0x091A);
    m_KeyMap.SetAt(47, 0x092F);
    m_KeyMap.SetAt(48, 0x0920);

    m_KeyMapA = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,||@-+  '.||");

    m_KeyMapA.SetAt(10, 0x094C);
    m_KeyMapA.SetAt(11, 0x0948);
    m_KeyMapA.SetAt(12, 0x093E);
    m_KeyMapA.SetAt(13, 0x0940);
    m_KeyMapA.SetAt(14, 0x0942);
    m_KeyMapA.SetAt(15, 0x092C);
    m_KeyMapA.SetAt(16, 0x0939);
    m_KeyMapA.SetAt(17, 0x0917);
    m_KeyMapA.SetAt(18, 0x0926);
    m_KeyMapA.SetAt(19, 0x091C);

    m_KeyMapA.SetAt(20, 0x094B);
    m_KeyMapA.SetAt(21, 0x0947);
    m_KeyMapA.SetAt(22, 0x094D);
    m_KeyMapA.SetAt(23, 0x093F);
    m_KeyMapA.SetAt(24, 0x0941);
    m_KeyMapA.SetAt(25, 0x092A);
    m_KeyMapA.SetAt(26, 0x0930);
    m_KeyMapA.SetAt(27, 0x0915);
    m_KeyMapA.SetAt(28, 0x0924);

    m_KeyMapA.SetAt(31, 0x0946);
    m_KeyMapA.SetAt(32, 0x0902);
    m_KeyMapA.SetAt(33, 0x092E);
    m_KeyMapA.SetAt(34, 0x0928);
    m_KeyMapA.SetAt(35, 0x0935);
    m_KeyMapA.SetAt(36, 0x0932);
    m_KeyMapA.SetAt(37, 0x0938);
    m_KeyMapA.SetAt(38, 0x0028);
    m_KeyMapA.SetAt(39, 0x0029);

    m_KeyMapA.SetAt(41, 0x8001); /* 合字 U+0905 + U+0902 */
    m_KeyMapA.SetAt(42, 0x8002); /* 合字 U+0905 + U+003A */
    m_KeyMapA.SetAt(43, 0x0921);
    m_KeyMapA.SetAt(46, 0x091A);
    m_KeyMapA.SetAt(47, 0x092F);
    m_KeyMapA.SetAt(48, 0x0920);

    m_KeyMapS = _T("!\"#$%&/)(=|||| || <>||][| / \"||||{}||||||    |||||");

    m_KeyMapS.SetAt(0, 0x8003); /* 合字 U+0905 + U+094A */
    m_KeyMapS.SetAt(1, 0x8004); /* 合字 U+090F + U+0945 */
    m_KeyMapS.SetAt(2, 0x0945);
    m_KeyMapS.SetAt(3, 0x8005); /* 合字 U+094D + U+0930 */
    m_KeyMapS.SetAt(4, 0x091F);
    m_KeyMapS.SetAt(5, 0x8006); /* 合字 U+091C + U+094D + U+091E */
    m_KeyMapS.SetAt(6, 0x8007); /* 合字 U+0924 + U+094D + U+0930 */
    m_KeyMapS.SetAt(7, 0x8008); /* 合字 U+0915 + U+094D + U+0937 */
    m_KeyMapS.SetAt(8, 0x8009); /* 合字 U+0936 + U+094D + U+0930 */
    m_KeyMapS.SetAt(9, 0x0903);

    m_KeyMapS.SetAt(10, 0x800A); /* 合字 U+0905 + U+094C */
    m_KeyMapS.SetAt(11, 0x800B); /* 合字 U+090F + U+0947 */
    m_KeyMapS.SetAt(12, 0x800C); /* 合字 U+0905 + U+093E */
    m_KeyMapS.SetAt(13, 0x0908);
    m_KeyMapS.SetAt(14, 0x090A);
    m_KeyMapS.SetAt(15, 0x092D);
    m_KeyMapS.SetAt(16, 0x0919);
    m_KeyMapS.SetAt(17, 0x0918);
    m_KeyMapS.SetAt(18, 0x0927);
    m_KeyMapS.SetAt(19, 0x091D);

    m_KeyMapS.SetAt(20, 0x800D); /* 合字 U+0905 + U+094B */
    m_KeyMapS.SetAt(21, 0x090F);
    m_KeyMapS.SetAt(22, 0x0905);
    m_KeyMapS.SetAt(23, 0x0907);
    m_KeyMapS.SetAt(24, 0x0909);
    m_KeyMapS.SetAt(25, 0x092B);
    m_KeyMapS.SetAt(26, 0x800E); /* 合字 U+0930 + U+093C */
    m_KeyMapS.SetAt(27, 0x0916);
    m_KeyMapS.SetAt(28, 0x0925);

    m_KeyMapS.SetAt(31, 0x800F); /* 合字 U+090F + U+0946 */
    m_KeyMapS.SetAt(32, 0x0901);
    m_KeyMapS.SetAt(33, 0x0923);
    m_KeyMapS.SetAt(34, 0x8010); /* 合字 U+0928 + U+093C */
    m_KeyMapS.SetAt(35, 0x8011); /* 合字 U+0933 + U+093C */
    m_KeyMapS.SetAt(36, 0x0933);
    m_KeyMapS.SetAt(37, 0x0936);
    m_KeyMapS.SetAt(38, 0x0937);
    m_KeyMapS.SetAt(39, 0x0964);

    m_KeyMapS.SetAt(41, 0x090B);
    m_KeyMapS.SetAt(42, 0x0922);
    m_KeyMapS.SetAt(43, 0x8012); /* 合字 U+0905 + U+093E + U+0945 */

    m_KeyMapS.SetAt(46, 0x091E);
    m_KeyMapS.SetAt(47, 0x091B);
    m_KeyMapS.SetAt(48, 0x0950);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();

    _InitMiscKeyMap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_HI::~CIWnnLanguage_HI() {
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_HI::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS*)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_HI);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_OFF;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp = TRUE;
}

/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_HI::LoadBitmap() {
    m_Bitmap.LoadBitmap(IDB_BMP_HIFULL);
    m_BitmapA.LoadBitmap(IDB_BMP_HIFULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_HIFULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_HI::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
    if (isShift) {
        pStBitmap->SetBitmap((HBITMAP)m_BitmapS);
    } else if (isAlt) {
        pStBitmap->SetBitmap((HBITMAP)m_BitmapA);
    } else {
        pStBitmap->SetBitmap((HBITMAP)m_Bitmap);
    }
    m_RenewAllDisp   = TRUE;
}

/**
 * @brief CHARFORMAT構築処理
 */
void CIWnnLanguage_HI::BuildCharFormat(CHARFORMAT& charFormat) {
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
	charFormat.bCharSet = ANSI_CHARSET;
    charFormat.yHeight  = 14 * 20;
    memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
    MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_HI::m_szFont, (int)strlen(CIWnnLanguage_HI::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief トグルON判定処理
 * @param CString   allString
 * @return BOOL
 */
BOOL CIWnnLanguage_HI::_IsToggleON() {
    BOOL bRet = FALSE;

    if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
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
WCHAR CIWnnLanguage_HI::_CharacterKey(WFC_UINT8* pWfcClass,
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
                                      int&       processMode) {
    BOOL    preShift   = isShift;
    BOOL    preAlt     = isAlt;
    WCHAR   aLetter    = 0x0000;
    CString toggleChar = "";
    int     autoSpace  = 0;
    int     ret;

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
        autoSpace++;
    }

    if (convertedString.IsEmpty() == TRUE) {
        /*
         * convertedStringが空の場合、
         * selectingStringの終端の1文字を取り出す
         */
        toggleChar      = selectingString.Right(1);
        convertedString = toggleChar;
        selectingString.Delete(selectingString.GetLength() - 1);
    }
    if (_IsToggleON() == FALSE) {
        /*
         * トグル設定がOFFの場合、トグル状態をリセット
         */
        ResetToggle();
    }

    CString* pKeyMapTable[] = {
        &m_KeyMap, &m_KeyMapS, &m_KeyMapA
    };

    aLetter = DoToggle(m_Lang,
                       m_DlgButtonIndex,
                       convertedString,
                       isShift,
                       isAlt,
                       pKeyMapTable);

    for (int i = 0; i < LIGATULE_TABLE_LEN; i++) {
        ret = convertedString.Find(ligatureTable[i][0]);
        if (ret >= 0) {
            convertedString.Replace(ligatureTable[i][0], ligatureTable[i][1]);
            break;
        }
    }

    if (aLetter != 0x0000) {
        if ((aLetter == 0x0020) &&
            (processMode == IWNNS_PROMODE_PREDICTION)) {
            /*
             * PREDICTIONモードで入力文字がスペースの場合
             */
            if (autoSpace > 0) {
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
        } else {
            _ResetAutoSpace();
            if (toggleChar.IsEmpty() == FALSE) {
                selectingString += convertedString;
                convertedString  = "";
            }
        }
    } else {
        if (toggleChar.IsEmpty() == FALSE) {
            selectingString += convertedString;
            convertedString  = "";
        }
    }

    if ((IsOpeningSentence(fixedString,
                           selectingString,
                           convertedString,
                           yomiUnspecifiedString) == TRUE) &&
        (processMode == IWNNS_PROMODE_PREDICTION)) {
        isShift = FALSE;
        isAlt   = FALSE;
    } else if (_IsToggleON() == FALSE) {
        isShift = FALSE;
        isAlt   = FALSE;
    }

    if ((isShift != preShift) || (isAlt != preAlt)) {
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
void CIWnnLanguage_HI::_MiscKey(WFC_UINT8* pWfcClass,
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
                                int&       processMode) {
    WFC_CLASS *wfc = (WFC_CLASS*) pWfcClass;
    int buttonIndex = _GetMiscKey(m_DlgButtonIndex);
    CString allString;

    switch (buttonIndex) {
    case IWWNS_DLGBTN_CLR:
        if (m_YomiHunHunString.IsEmpty() == 0) {
            _HunHunInput(buttonIndex,
                         pWfcClass,
                         fixedString,
                         yomiFixedString,
                         selectingString,
                         convertedString,
                         selectingYomiLength,
                         yomiIndex,
                         processMode);
        } else {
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

    case IWWNS_DLGBTN_ENTER:
        // フルキーボード: Enter
        if (selectingString.GetLength() <= 0) {
            // 選択文字列長が0以下の場合、改行する
            fixedString += "\n";
            break;
        }
    case IWWNS_DLGBTN_CENTER:
        // センターキー：確定
        FixString(pWfcClass,
                  fixedString,
                  selectingString,
                  convertedString,
                  yomiFixedString,
                  yomiUnspecifiedString,
                  selectingYomiLength,
                  processMode);
        if (fixedString.IsEmpty() != TRUE) {
            isShift = FALSE;
            isAlt   = FALSE;
            SetBitmap(isShift, isAlt, pStBitmap);
        }
        break;

    case IWWNS_DLGBTN_LEFT:
        if (m_IsCandidateListing) {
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
            } else if (m_IsCandidateSelecting) {
                _SelectCandidate(CANDIR_LEFT, selectingString, pCandEdit);
            } else {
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
        } else {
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

    case IWWNS_DLGBTN_RIGHT:
        if (m_IsCandidateSelecting) {
            // 候補選択モード→候補変更
            _SelectCandidate(CANDIR_RIGHT, selectingString, pCandEdit);
        } else if ((m_IsCandidateListing) &&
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
        } else {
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

    case IWWNS_DLGBTN_DOWN:
        if (m_IsCandidateListing) {
            if (m_IsCandidateSelecting) {
                _SelectCandidate(CANDIR_DOWN, selectingString, pCandEdit);
            } else {
                // 候補選択モードへ
                struct CAND_LIST *cp;

                // 0 == m_CandidateListIndex
                cp = (struct CAND_LIST *)m_CandArray->GetAt(0);
                selectingString = cp->candidate;

                m_IsCandidateSelecting = TRUE;
                m_CandidateListIndex = 0;
                _HunHunReset();
            }
        } else {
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

    case IWWNS_DLGBTN_UP:
        if (m_IsCandidateListing) {
            if (m_IsCandidateSelecting) {
                _SelectCandidate(CANDIR_UP, selectingString, pCandEdit);
            } else {
                // 候補選択モードへ
                struct CAND_LIST *cp;

                m_IsCandidateSelecting = TRUE;
                // 最後の候補
                m_CandidateListIndex = (int)(m_CandArray->GetSize() - 1);

                cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
                selectingString = cp->candidate;
                _HunHunReset();
            } // else do nothing
        } else {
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

    case IWWNS_DLGBTN_MAIL:
    case IWWNS_DLGBTN_SOFT_L1:
        if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_PREDICTION) {
            /* 予測モード → 変換モードへ遷移 */
            processMode            = IWNNS_PROMODE_CONVERSION;
            m_IsCandidateSelecting = FALSE;
            m_CandidateListIndex   = 0;
            m_RenewModeDisp        = TRUE;
            m_YomiHunHunString.Empty();
        } else if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_CONVERSION) {
            /* 変換モード → 予測モードへ遷移 */
            processMode            = IWNNS_PROMODE_PREDICTION;
            m_RenewModeDisp        = TRUE;

        } else {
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

    case IWWNS_DLGBTN_MENU:
    case IWWNS_DLGBTN_SOFT_L2:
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

    case IWWNS_DLGBTN_ANY:
    case IWWNS_DLGBTN_SOFT_R1:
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

    case IWWNS_DLGBTN_SET:
    case IWWNS_DLGBTN_SOFT_R2:
        break;

    default:
        // 無視
        break;
    }
}
