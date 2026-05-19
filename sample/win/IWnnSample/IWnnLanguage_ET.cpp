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
#include "IWnnLanguage_ET.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_ET::m_ToggleSetting = TRUE;

char CIWnnLanguage_ET::m_szFont[] = DEF_FONT_ET;

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_ET::CIWnnLanguage_ET() : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_ET_FULL;
    m_LangMode     = LANGID_ET;
    m_LangText     = _T("Eesti Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnmõö|||/  .||");
    

    m_KeyMapA = _T("|*\"':;!?||qwertyuiopasdfghjkl||zxcvbnmõö|||/  .||");
    

	m_KeyMapS = _T("@#€_&-+()/QWERTYUIOPASDFGHJKL||ZXCVBNMÕÖ|||,  .||");
    

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();

    _InitMiscKeyMap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_ET::~CIWnnLanguage_ET() {
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_ET::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS*)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_ET);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    wfc_set_flexible_option(pWfcClass, m_Lang, (WFC_CHARSET*)charset_table_cap_full, CHARSET_TABLE_CAP_FULL_CNT, NULL, 0, NULL, 0);

    wfc_set_capitalize_option(pWfcClass, m_Lang, (WFC_LETTERSET*)letterset_table_et, LETTERSET_TABLE_ET_CNT);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp = TRUE;
}

/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_ET::LoadBitmap() {
    m_Bitmap.LoadBitmap(IDB_BMP_ET_FULL);
    m_BitmapA.LoadBitmap(IDB_BMP_ET_FULL_A);
    m_BitmapS.LoadBitmap(IDB_BMP_ET_FULL_S);
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_ET::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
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
void CIWnnLanguage_ET::BuildCharFormat(CHARFORMAT& charFormat) {
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = ANSI_CHARSET;
    charFormat.yHeight  = 14 * 20;
    memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
    MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_ET::m_szFont, (int)strlen(CIWnnLanguage_ET::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief トグルON判定処理
 * @param CString   allString
 * @return BOOL
 */
BOOL CIWnnLanguage_ET::_IsToggleON() {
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
WCHAR CIWnnLanguage_ET::_CharacterKey(WFC_UINT8* pWfcClass,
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
void CIWnnLanguage_ET::_MiscKey(WFC_UINT8* pWfcClass,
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
