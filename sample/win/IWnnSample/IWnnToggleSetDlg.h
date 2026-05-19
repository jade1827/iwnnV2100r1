#if !defined(AFX_IWNNTOGGLESETDLG_H__097475DB_6220_4C47_9CC4_DA744E06E3E0__INCLUDED_)
#define AFX_IWNNTOGGLESETDLG_H__097475DB_6220_4C47_9CC4_DA744E06E3E0__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// IWnnToggleSetDlg.h : ヘッダー ファイル
//

enum {
	ToggleSetting_ALLON      = 0,
	ToggleSetting_ALLOFF     = 1,
	ToggleSetting_INDIVIDUAL = 2
};

/////////////////////////////////////////////////////////////////////////////
// IWnnToggleSetDlg ダイアログ

class IWnnToggleSetDlg : public CDialog
{
// コンストラクション
public:
	IWnnToggleSetDlg(CWnd* pParent = NULL);   // 標準のコンストラクタ

// ダイアログ データ
	//{{AFX_DATA(IWnnToggleSetDlg)
	enum { IDD = IDD_TOGGLE_SET };
	int		m_Combo_FR;
	int		m_Combo_ES;
	int		m_Combo_DE;
	int		m_Combo_IT;
	int		m_Combo_PT;
	int		m_Combo_NL;
	int		m_Combo_CS;
	int		m_Combo_PL;
	int		m_Combo_SV;
	int		m_Combo_NO;
	int		m_Combo_FR_CA;
	int		m_Combo_DA;
	int		m_Combo_FI;
	int		m_Combo_TR;
	int		m_Combo_HU;
	int		m_Combo_AR;
	int		m_Combo_HE;
	int		m_Combo_VI;
	int		m_Combo_TH;
	int		m_Combo_ES_MX;
	int		m_Combo_UK;
	int		m_Combo_RO;
	int		m_Combo_BG;
	int		m_Combo_SK;
	int		m_Combo_SR_CYRILLIC;
	int		m_Combo_GR;
	int		m_Combo_HI;
	int		m_Combo_NL_BE;
	int		m_Combo_LT;
	int		m_Combo_LV;
	int		m_Combo_SL;
	int		m_Combo_EN_IN;
	int		m_Combo_TA;
	int		m_Combo_EN_US;
	int		m_Combo_EN_GB;
	int		m_Combo_ET;
	int		m_ToggleSetting;
	//}}AFX_DATA


// オーバーライド
	// ClassWizard は仮想関数のオーバーライドを生成します。
	//{{AFX_VIRTUAL(IWnnToggleSetDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV サポート
	//}}AFX_VIRTUAL

// インプリメンテーション
protected:

	// 生成されたメッセージ マップ関数
	//{{AFX_MSG(IWnnToggleSetDlg)
	afx_msg void OnRadioAllOn();
	afx_msg void OnRadioAllOff();
	afx_msg void OnRadioIndividual();
	afx_msg void OnSelchangeComboFr();
	afx_msg void OnSelchangeComboDe();
	afx_msg void OnSelchangeComboEs();
	afx_msg void OnSelchangeComboIt();
	afx_msg void OnSelchangeComboPt();
	afx_msg void OnSelchangeComboNl();
	afx_msg void OnSelchangeComboCs();
	afx_msg void OnSelchangeComboPl();
	afx_msg void OnSelchangeComboSv();
	afx_msg void OnSelchangeComboNo();
	afx_msg void OnSelchangeComboFr_Ca();
	afx_msg void OnSelchangeComboDa();
	afx_msg void OnSelchangeComboFi();
	afx_msg void OnSelchangeComboTr();
	afx_msg void OnSelchangeComboHu();
	afx_msg void OnSelchangeComboAr();
	afx_msg void OnSelchangeComboHe();
	afx_msg void OnSelchangeComboVi();
	afx_msg void OnSelchangeComboTh();
	afx_msg void OnSelchangeComboEs_Mx();
	afx_msg void OnSelchangeComboUk();
	afx_msg void OnSelchangeComboRo();
	afx_msg void OnSelchangeComboBg();
	afx_msg void OnSelchangeComboSk();
	afx_msg void OnSelchangeComboSr_Cyrillic();
	afx_msg void OnSelchangeComboGr();
	afx_msg void OnSelchangeComboHi();
	afx_msg void OnSelchangeComboNl_Be();
	afx_msg void OnSelchangeComboLt();
	afx_msg void OnSelchangeComboLv();
	afx_msg void OnSelchangeComboSl();
	afx_msg void OnSelchangeComboEn_In();
	afx_msg void OnSelchangeComboTa();
	afx_msg void OnSelchangeComboEn_Us();
	afx_msg void OnSelchangeComboEn_Gb();
	afx_msg void OnSelchangeComboEt();
	virtual void OnOK();
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()


	virtual void EnableComboBoxies(BOOL bEnable);

	CWnd*     pParent;

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ は前行の直前に追加の宣言を挿入します。

#endif // !defined(AFX_IWNNTOGGLESETDLG_H__097475DB_6220_4C47_9CC4_DA744E06E3E0__INCLUDED_)
