#if !defined(AFX_IWNNSITUATIONSETDLG_H__2DA47205_B47A_4981_A6C1_946DD2953DCD__INCLUDED_)
#define AFX_IWNNSITUATIONSETDLG_H__2DA47205_B47A_4981_A6C1_946DD2953DCD__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// IWnnSituationSetDlg.h : ヘッダー ファイル
//

/////////////////////////////////////////////////////////////////////////////
// IWnnSituationSetDlg ダイアログ

class IWnnSituationSetDlg : public CDialog
{
// コンストラクション
public:
	IWnnSituationSetDlg(CWnd* pParent = NULL);   // 標準のコンストラクタ

// ダイアログ データ
	//{{AFX_DATA(IWnnSituationSetDlg)
	enum { IDD = IDD_SITUATION_SET };
	BOOL	m_Check_Season;
	BOOL	m_Check_Time;
	BOOL	m_Check_Partner;
	BOOL	m_Check_Sudden;
	BOOL	m_Check_Coloring;
	BOOL	m_Check_Filtering;
	int		m_Combo_Season;
	int		m_Combo_Time;
	int		m_Combo_Receiver;
	int		m_Combo_SituationValue;
	//}}AFX_DATA

	static BOOL     m_bSeason;
	static BOOL     m_bTime;
	static BOOL     m_bPartner;
	static BOOL     m_bSudden;
	static BOOL     m_bColoring;
	static BOOL     m_bFiltering;
	static int      m_SeasonValue;
	static int      m_TimeValue;
	static int      m_ReceiverValue;
	static int      m_SituationValue;

// オーバーライド
	// ClassWizard は仮想関数のオーバーライドを生成します。
	//{{AFX_VIRTUAL(IWnnSituationSetDlg)
	public:
	virtual BOOL Create(CWnd* pParentWnd);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV サポート
	//}}AFX_VIRTUAL

// インプリメンテーション
protected:

	// 生成されたメッセージ マップ関数
	//{{AFX_MSG(IWnnSituationSetDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnApply();
	afx_msg void OnClose();
	afx_msg void OnGetBiasData();
	afx_msg void OnSetBiasData();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:
	CWnd*    m_pParent;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ は前行の直前に追加の宣言を挿入します。

#endif // !defined(AFX_IWNNSITUATIONSETDLG_H__2DA47205_B47A_4981_A6C1_946DD2953DCD__INCLUDED_)
