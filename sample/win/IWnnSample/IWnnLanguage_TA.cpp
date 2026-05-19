// @file IWnnLanguage_TA.cpp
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
#include "IWnnLanguage_TA.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_TA::m_ToggleSetting = TRUE;
BOOL CIWnnLanguage_TA::m_ToggleFlg = FALSE;

char CIWnnLanguage_TA::m_szFont[] = DEF_FONT_TA;

#define LIGATULE_TABLE_LEN    9
static CString ligatureTable[LIGATULE_TABLE_LEN][2] = {
    {_T("\u8001"), _T("\u0B95\u0BCD\u0BB7")},
    {_T("\u8002"), _T("\u0BB8\u0BCD\u0BB0\u0BC0")},
    {_T("\u8003"), _T("\u0BC6\u0BBE")},
    {_T("\u8004"), _T("\u0BC6\u0BB3")},
    {_T("\u8005"), _T("\u0BC7\u0BBE")},
    {_T("\u8006"), _T("\u0B92\u0BB3")},
    {_T("\u8007"), _T("\u0BA4\u0BCD\u0BB0")},
    {_T("\u8008"), _T("\u0BB7\u0BCD\u0BB0")},
    {_T("\u8009"), _T("\u0B95\u0BCD\u0BB7")}

};

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_TA::CIWnnLanguage_TA() : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_TA_FULL;
    m_LangMode     = LANGID_TA;
    m_LangText     = _T("Tamil Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,||@-+  '.||");

    m_KeyMap.SetAt(10, 0x0B92);
    m_KeyMap.SetAt(11, 0x0BC8);
    m_KeyMap.SetAt(12, 0x0B86);
    m_KeyMap.SetAt(13, 0x0B88);
    m_KeyMap.SetAt(14, 0x0B8A);
    m_KeyMap.SetAt(15, 0x0BAA);
    m_KeyMap.SetAt(16, 0x0B99);
    m_KeyMap.SetAt(17, 0x0BE7);
    m_KeyMap.SetAt(18, 0x0BA4);
    m_KeyMap.SetAt(19, 0x0B90);

    m_KeyMap.SetAt(20, 0x0B8F);
    m_KeyMap.SetAt(21, 0x0B85);
    m_KeyMap.SetAt(22, 0x0B87);
    m_KeyMap.SetAt(23, 0x0BC1);
    m_KeyMap.SetAt(24, 0x0BF1);
    m_KeyMap.SetAt(25, 0x0BB1);
    m_KeyMap.SetAt(26, 0x8001);
    m_KeyMap.SetAt(27, 0x0BAF);
    m_KeyMap.SetAt(28, 0x0B89);

    m_KeyMap.SetAt(31, 0x0B8E);
    m_KeyMap.SetAt(32, 0x0BF2);
    m_KeyMap.SetAt(33, 0x0BA3);
    m_KeyMap.SetAt(34, 0x0BA9);
    m_KeyMap.SetAt(35, 0x0BB4);
    m_KeyMap.SetAt(36, 0x0BB3);
    m_KeyMap.SetAt(37, 0x0BB6);
    m_KeyMap.SetAt(38, 0x0BB7);
    m_KeyMap.SetAt(39, 0x8002);

    m_KeyMap.SetAt(41, 0x8003); /* 合字 */
    m_KeyMap.SetAt(42, 0x8004); /* 合字 */
    m_KeyMap.SetAt(43, 0x8005); /* 合字 */
    m_KeyMap.SetAt(46, 0x8006); /* 合字 */
    m_KeyMap.SetAt(47, 0x8007); /* 合字 */
    m_KeyMap.SetAt(48, 0x8008); /* 合字 */

    m_KeyMapA = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,||@-+  '.||");

    m_KeyMapA.SetAt(10, 0x0B92);
    m_KeyMapA.SetAt(11, 0x0BC8);
    m_KeyMapA.SetAt(12, 0x0B86);
    m_KeyMapA.SetAt(13, 0x0B88);
    m_KeyMapA.SetAt(14, 0x0B8A);
    m_KeyMapA.SetAt(15, 0x0BAA);
    m_KeyMapA.SetAt(16, 0x0B99);
    m_KeyMapA.SetAt(17, 0x0BE7);
    m_KeyMapA.SetAt(18, 0x0BA4);
    m_KeyMapA.SetAt(19, 0x0B90);

    m_KeyMapA.SetAt(20, 0x0B8F);
    m_KeyMapA.SetAt(21, 0x0B85);
    m_KeyMapA.SetAt(22, 0x0B87);
    m_KeyMapA.SetAt(23, 0x0BC1);
    m_KeyMapA.SetAt(24, 0x0BF1);
    m_KeyMapA.SetAt(25, 0x0BB1);
    m_KeyMapA.SetAt(26, 0x8001);
    m_KeyMapA.SetAt(27, 0x0BAF);
    m_KeyMapA.SetAt(28, 0x0B89);

    m_KeyMapA.SetAt(31, 0x0B8E);
    m_KeyMapA.SetAt(32, 0x0BF2);
    m_KeyMapA.SetAt(33, 0x0BA3);
    m_KeyMapA.SetAt(34, 0x0BA9);
    m_KeyMapA.SetAt(35, 0x0BB4);
    m_KeyMapA.SetAt(36, 0x0BB3);
    m_KeyMapA.SetAt(37, 0x0BB6);
    m_KeyMapA.SetAt(38, 0x0BB7);
    m_KeyMapA.SetAt(39, 0x8002);

    m_KeyMapA.SetAt(41, 0x8003); /* 合字 */
    m_KeyMapA.SetAt(42, 0x8004); /* 合字 */
    m_KeyMapA.SetAt(43, 0x8005); /* 合字 */
    m_KeyMapA.SetAt(46, 0x8006); /* 合字 */
    m_KeyMapA.SetAt(47, 0x8007); /* 合字 */
    m_KeyMapA.SetAt(48, 0x8008); /* 合字 */

    m_KeyMapS = _T("!\"#$%&/)(=|||| || <>||][| / \"||||{}||||||    |||||");

    m_KeyMapS.SetAt(0, 0x0BF0);
    m_KeyMapS.SetAt(1, 0x0BE7);
    m_KeyMapS.SetAt(2, 0x0BE8);
    m_KeyMapS.SetAt(3, 0x0BE9);
    m_KeyMapS.SetAt(4, 0x0BEA);
    m_KeyMapS.SetAt(5, 0x0BEB);
    m_KeyMapS.SetAt(6, 0x0BEC);
    m_KeyMapS.SetAt(7, 0x0BED);
    m_KeyMapS.SetAt(8, 0x0BEE);
    m_KeyMapS.SetAt(9, 0x0BEF);

    m_KeyMapS.SetAt(10, 0x0B93);
    m_KeyMapS.SetAt(11, 0x0BC8);
    m_KeyMapS.SetAt(12, 0x0BBE);
    m_KeyMapS.SetAt(13, 0x0BC0);
    m_KeyMapS.SetAt(14, 0x0B8A);
    m_KeyMapS.SetAt(15, 0x0B9F);
    m_KeyMapS.SetAt(16, 0x0BB9);
    m_KeyMapS.SetAt(17, 0x0B9A);
    m_KeyMapS.SetAt(18, 0x0BA4);
    m_KeyMapS.SetAt(19, 0x0B9C);

    m_KeyMapS.SetAt(20, 0x0BC7);
    m_KeyMapS.SetAt(21, 0x0BCD);
    m_KeyMapS.SetAt(22, 0x0BBF);
    m_KeyMapS.SetAt(23, 0x0BC2);
    m_KeyMapS.SetAt(24, 0x0B83);
    m_KeyMapS.SetAt(25, 0x0BB0);
    m_KeyMapS.SetAt(26, 0x8009);
    m_KeyMapS.SetAt(27, 0x0BAF);
    m_KeyMapS.SetAt(28, 0x0B89);

    m_KeyMapS.SetAt(31, 0x0BC6);
    m_KeyMapS.SetAt(32, 0x0B9E);
    m_KeyMapS.SetAt(33, 0x0BAE);
    m_KeyMapS.SetAt(34, 0x0BA8);
    m_KeyMapS.SetAt(35, 0x0BB5);
    m_KeyMapS.SetAt(36, 0x0BB2);
    m_KeyMapS.SetAt(37, 0x0BB8);
    m_KeyMapS.SetAt(38, 0x002C);
    m_KeyMapS.SetAt(39, 0x002E);

    m_KeyMapS.SetAt(41, 0x0022);
    m_KeyMapS.SetAt(42, 0x002F);
    m_KeyMapS.SetAt(43, 0x002B);

    m_KeyMapS.SetAt(46, 0x002D);
    m_KeyMapS.SetAt(47, 0x0028);
    m_KeyMapS.SetAt(48, 0x003B);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();

    _InitMiscKeyMap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_TA::~CIWnnLanguage_TA() {
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_TA::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS*)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_TA);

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
void CIWnnLanguage_TA::LoadBitmap() {
    m_Bitmap.LoadBitmap(IDB_BMP_TA_FULL);
    m_BitmapA.LoadBitmap(IDB_BMP_TA_FULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_TA_FULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_TA::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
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
void CIWnnLanguage_TA::BuildCharFormat(CHARFORMAT& charFormat) {
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = ANSI_CHARSET;
    charFormat.yHeight  = 14 * 20;
    memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
    MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_TA::m_szFont, (int)strlen(CIWnnLanguage_TA::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief トグルON判定処理
 * @param CString   allString
 * @return BOOL
 */
BOOL CIWnnLanguage_TA::_IsToggleON() {
    BOOL bRet = FALSE;

    if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if(CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
}

/**
 * @brief ????????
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
WCHAR CIWnnLanguage_TA::_CharacterKey(WFC_UINT8* pWfcClass,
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

        toggleChar      = selectingString.Right(1);
        convertedString = toggleChar;
        selectingString.Delete(selectingString.GetLength() - 1);
    }
    if (_IsToggleON() == FALSE) {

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

            if (autoSpace > 0) {
                _TrimAutoSpace(fixedString);
            }

            FixString(pWfcClass,
                      fixedString,
                      selectingString,
                      convertedString,
                      yomiFixedString,
                      yomiUnspecifiedString,
                      selectingYomiLength,
                      processMode);

            _TrimAutoSpace(fixedString);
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
void CIWnnLanguage_TA::_MiscKey(WFC_UINT8* pWfcClass,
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
        if (selectingString.GetLength() <= 0) {
            fixedString += "\n";
            break;
        }
    case IWWNS_DLGBTN_CENTER:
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
            _SelectCandidate(CANDIR_RIGHT, selectingString, pCandEdit);
        } else if ((m_IsCandidateListing) &&
                   (processMode == IWNNS_PROMODE_CONVERSION)) {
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
        ResetToggle();
        break;

    case IWWNS_DLGBTN_DOWN:
        if (m_IsCandidateListing) {
            if (m_IsCandidateSelecting) {
                _SelectCandidate(CANDIR_DOWN, selectingString, pCandEdit);
            } else {
                struct CAND_LIST *cp;

                cp = (struct CAND_LIST *)m_CandArray->GetAt(0);
                selectingString = cp->candidate;

                m_IsCandidateSelecting = TRUE;
                m_CandidateListIndex = 0;
                _HunHunReset();
            }
        } else {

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

        ResetToggle();
        break;

    case IWWNS_DLGBTN_UP:
        if (m_IsCandidateListing) {
            if (m_IsCandidateSelecting) {
                _SelectCandidate(CANDIR_UP, selectingString, pCandEdit);
            } else {
                struct CAND_LIST *cp;

                m_IsCandidateSelecting = TRUE;

                m_CandidateListIndex = (int)(m_CandArray->GetSize() - 1);

                cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
                selectingString = cp->candidate;
                _HunHunReset();
            }
        } else {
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
            processMode            = IWNNS_PROMODE_CONVERSION;
            m_IsCandidateSelecting = FALSE;
            m_CandidateListIndex   = 0;
            m_RenewModeDisp        = TRUE;
            m_YomiHunHunString.Empty();
        } else if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_CONVERSION) {
            processMode            = IWNNS_PROMODE_PREDICTION;
            m_RenewModeDisp        = TRUE;

        } else {
            break;
        }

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
        break;
    }
}
