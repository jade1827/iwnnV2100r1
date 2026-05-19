// IWnnDirectInputDlg.cpp: IWnnDirectInputDlg クラスのインプリメンテーション
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include <richedit.h>

#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "IWnnDirectInputDlg.h"


BEGIN_MESSAGE_MAP(IWnnDirectInputDlg, CDialog)
    //{{AFX_MSG_MAP(IWnnDirectInputDlg)
    ON_BN_CLICKED(IDC_B_FILE, OnFileButton)
    ON_BN_CLICKED(IDOK, OnInputData)
    ON_WM_KEYUP()
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()


#define EM_SETTEXTEX (WM_USER + 97)
#define ST_DEFAULT 0
#define ST_KEEPUNDO 1
#define ST_SELECTION 2
#define ST_NEWCHARS 4

#define VK_PASTE_V 0x56

#ifndef IWNN_SAMPLE_ENV_VC2005
typedef struct _settextex {
  DWORD  flags;
  UINT   codepage;
} SETTEXTEX;
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

IWnnDirectInputDlg::IWnnDirectInputDlg(CWnd* pParent /*=NULL*/)
    : CDialog(IWnnDirectInputDlg::IDD, pParent)
{
    m_pParent       = pParent;
    m_cIWnnLanguage = ((CIWnnSampleDlg*)pParent)->m_cIWnnLanguage;
}

IWnnDirectInputDlg::~IWnnDirectInputDlg()
{
}

BOOL IWnnDirectInputDlg::OnInitDialog() 
{
    BOOL     bEnable = FALSE;

    CDialog::OnInitDialog();

    /* 現在の言語ロケール情報を直接入力エリアに設定 */
    CHARFORMAT cf1;
    m_cIWnnLanguage->BuildCharFormat(cf1);
    m_directrichedit.SetDefaultCharFormat(cf1);

    return TRUE;  // コントロールにフォーカスを設定しないとき、戻り値は TRUE となります
                  // 例外: OCX プロパティ ページの戻り値は FALSE となります
}

void IWnnDirectInputDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(IWnnToggleSetDlg)
    DDX_Control(pDX, IDC_DIRECT_INPUT, m_directrichedit);
    //}}AFX_DATA_MAP
}

/**
 * @brief 「File」ボタン押下時処理
 */
void IWnnDirectInputDlg::OnFileButton() 
{
    CString     filter("Text Files (*.txt)|*.txt||");
    CFileDialog selDlg(TRUE, NULL, NULL, OFN_HIDEREADONLY, filter);
    CString     filepath = "";
    CString     inputdata = "";
    BOOL bret = FALSE;

    /* 指定されたファイルパスを取得する */
    if (selDlg.DoModal() == IDOK)
    {
        filepath = selDlg.GetPathName();
        UpdateData(FALSE);
    }

    /* ファイルパスが指定された場合、ファイルを開いて内容を取得する */
    if (filepath != "") {
        bret = GetFileData(filepath, inputdata);
    }

    /* 取得した内容を直接入力エリアに表示 */
    if (bret == TRUE) {

        /* エリアのフォーマット情報設定 */
        CRichEditCtrl* pRich = (CRichEditCtrl*)(GetDlgItem(IDC_DIRECT_INPUT));
        CHARFORMAT cf;
        pRich->GetDefaultCharFormat(cf);
        cf.dwMask |= CFM_COLOR | CFM_BOLD;
        cf.crTextColor = RGB(255, 255, 255);
        cf.dwEffects |= CFE_BOLD;
        cf.dwEffects &= ~CFE_AUTOCOLOR;
        pRich->SetSelectionCharFormat(cf);

        /* 文字列セット */
        _SetUnicode(*pRich, inputdata);
    }

    return;
}

/**
 * @brief 「Input」ボタン押下時処理
 */
void IWnnDirectInputDlg::OnInputData() 
{
    CString inputString = "";

    /* エリアのフォーマット情報設定 */
    CRichEditCtrl* pRich = (CRichEditCtrl*)(GetDlgItem(IDC_DIRECT_INPUT));
    CHARFORMAT cf;
    pRich->GetDefaultCharFormat(cf);
    cf.dwMask |= CFM_COLOR | CFM_BOLD;
    cf.crTextColor = RGB(255, 255, 255);
    cf.dwEffects |= CFE_BOLD;
    cf.dwEffects &= ~CFE_AUTOCOLOR;
    pRich->SetSelectionCharFormat(cf);

    /* 文字列取得 */
    _GetUnicode(*pRich, inputString);

    /* 未確定文字列としてデモ入力エリアへ設定 */
    ((CIWnnSampleDlg*)m_pParent)->SetDirectInput(inputString);

    CDialog::OnOK();
}

/**
 * @brief 「Ctrl + V」時処理
 */
void IWnnDirectInputDlg::OnPasteData() 
{

    /* エリアのフォーマット情報設定 */
    CRichEditCtrl* pRich = (CRichEditCtrl*)(GetDlgItem(IDC_DIRECT_INPUT));

    /* 文字列セット */
    _SetUnicodeCtrlV(*pRich);

    return;
}

/**
 * @brief キーボード入力キーリリース処理
 * @param UINT nChar
 * @param UINT nRepCnt
 * @param UINT nFlags
 * return int
 */
void IWnnDirectInputDlg::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{

    switch (nChar) {
    case VK_PASTE_V:    /* Vキー */
        OnPasteData();
        break;

    default:
        break;
    }

    return;
}

BOOL IWnnDirectInputDlg::PreTranslateMessage(MSG* pMsg)
{
	/* キー押下時 */
	if(pMsg->message == WM_KEYDOWN) {
		if (pMsg->wParam == VK_PASTE_V && (GetKeyState(VK_CONTROL) & 0x8000) ) {
			return TRUE;
		}
	}

	/* キーを放した時 */
	if (pMsg->message == WM_KEYUP) {
		if (pMsg->wParam == VK_PASTE_V && (GetKeyState(VK_CONTROL) & 0x8000) ) {
			OnKeyUp((int)pMsg->wParam, 0, 0);
		}
	}

	return CDialog::PreTranslateMessage(pMsg);
}

/**
 * @brief ファイルから文字列読み込み処理
 */
BOOL IWnnDirectInputDlg::GetFileData(CString& filepath, CString& InputData)
{

    CStdioFile file;

    /* ファイルオープン */
    if (file.Open(filepath, CFile::modeRead | CFile::typeBinary)) {
        /* ファイルの内容を１行読み込み */
        file.ReadString(InputData);
    } else {
        /* オープンできなかったときは処理終了 */
        return FALSE;
    }
    return TRUE;

}

/**
 * @brief 直接入力エリアに入力文字セット処理（「Ctrl + V」時処理）
 */
void IWnnDirectInputDlg::_SetUnicodeCtrlV(CRichEditCtrl& ctl)
{

    HANDLE       clipboardData;             /* オブジェクトハンドル */
    SETTEXTEX    stex;                      /* テキスト設定構造体 */ 
    unsigned int formatList[2] = {};        /* フォーマット形式 リスト */
    int          formatListEnum;            /* フォーマット形式 番号 */
    wchar_t*     stringClipWide;            /* ワイド文字 ポインタ */

    /* 追記可能状態のために、下記のようにする */
    stex.flags = ST_SELECTION;              /* 書式設定を維持 */
    stex.codepage = 1200;                   /* Unicode UTF-16 */

    formatList[0] = CF_UNICODETEXT;         /* Unicode形式 */
    formatList[1] = CF_TEXT;                /* テキスト形式 */

    /* 文字列を取得するためフォーマットを、リスト内から検出する */
    formatListEnum = GetPriorityClipboardFormat(formatList, 2);

    /* クリップボードが空である場合 */
    if (formatListEnum == NULL) {
        return;

    /* CF_UNICODETEXT, CF_TEXTのいずれにも該当しない場合 */
    } else if (formatListEnum < 0) {
        return;

    } else {
        if (OpenClipboard()) {
            /* 指定形式でWindowsクリップボードからデータを取得 */
            clipboardData = GetClipboardData(formatListEnum);

        } else {
            /* クリップボードが利用できない状態の場合 */
            return;
        }
    }

    /* Unicode形式 */
    if (formatListEnum == CF_UNICODETEXT) {
        stringClipWide = static_cast<LPWSTR>(GlobalLock(clipboardData));
        ctl.SendMessage(EM_SETTEXTEX, (WPARAM)&stex, (LPARAM)stringClipWide);

    /* テキスト(ASCI)形式 */
    } else {
        ctl.Paste();

    }
    CloseClipboard();
    UpdateData(TRUE);

}

/**
 * @brief 直接入力エリアに入力文字セット処理（「Ctrl + V」時処理以外）
 */
void IWnnDirectInputDlg::_SetUnicode(CRichEditCtrl& ctl, CString str)
{

    // 日本語以外のUNICODEをRichTextに表示する場合、
    // m_richedit1v = str では化けるので、下記のようにする
    // 必要がある。
    SETTEXTEX stex;
    stex.flags = ST_DEFAULT;
    stex.codepage = 1200;           // UNICODE
    ctl.SendMessage(EM_SETTEXTEX, (WPARAM)&stex, (LPARAM)str.GetBuffer(1));

    str.ReleaseBuffer();
    UpdateData(TRUE);

}

/**
 * @brief 直接入力エリアから入力文字取得処理
 */
void IWnnDirectInputDlg::_GetUnicode(CRichEditCtrl& ctl, CString& str)
{

    // 日本語以外のUNICODEをRichTextから取得する場合、
    // m_richedit1v = str では化けるので、下記のようにする
    // 必要がある。
    GETTEXTEX gtex;
    gtex.flags = ST_DEFAULT;
    gtex.codepage = 1200;           // UNICODE
    ctl.SendMessage(EM_GETTEXTEX, (WPARAM)&gtex, (LPARAM)str.GetBufferSetLength(1024));

    str.ReleaseBuffer();
    UpdateData(TRUE);
}

