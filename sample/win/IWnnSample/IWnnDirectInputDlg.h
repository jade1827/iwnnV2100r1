// IWnnDirectInputDlg.h: IWnnDirectInputDlg クラスのインターフェイス
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_IWNNDIRECTINPUTDLG_H__D142FDA9_270D_46BF_A134_1FA53C0C957C__INCLUDED_)
#define AFX_IWNNDIRECTINPUTDLG_H__D142FDA9_270D_46BF_A134_1FA53C0C957C__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "IWnnLanguage.h"

class IWnnDirectInputDlg : public CDialog
{

public:
    IWnnDirectInputDlg(CWnd* pParent = NULL);

    //{{AFX_DATA(IWnnDirectInputDlg)
    enum { IDD = IDD_DIRECT_INPUT };
    //}}AFX_DATA

    virtual ~IWnnDirectInputDlg();

    CRichEditCtrl     m_directrichedit;
    CIWnnLanguage*    m_cIWnnLanguage;   // アクティブ言語クラス

// オーバーライド
    // ClassWizard は仮想関数のオーバーライドを生成します。
    //{{AFX_VIRTUAL(IWnnToggleSetDlg)
    virtual BOOL PreTranslateMessage(MSG* pMsg);
    protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV サポート
    //}}AFX_VIRTUAL

private:
    void _SetUnicode(CRichEditCtrl&, CString);

    void _GetUnicode(CRichEditCtrl&, CString& str);


// インプリメンテーション
protected:
    virtual BOOL OnInitDialog();
    //{{AFX_MSG(IWnnDirectInputDlg)
    afx_msg void OnFileButton();
    afx_msg void OnPasteData();
    afx_msg void OnInputData();
    afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
    //}}AFX_MSG
    BOOL GetFileData(CString& filepath, CString& InputData);

    void _SetUnicodeCtrlV(CRichEditCtrl& ctl);

    DECLARE_MESSAGE_MAP()

    CWnd*    m_pParent;
};

#endif // !defined(AFX_IWNNDIRECTINPUTDLG_H__D142FDA9_270D_46BF_A134_1FA53C0C957C__INCLUDED_)
