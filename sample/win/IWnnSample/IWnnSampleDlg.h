// IWnnSampleDlg.h : ヘッダー ファイル
//

#if !defined(AFX_IWNNSAMPLEDLG_H__45CEAAE2_D036_4CDE_BBCB_BC35A9470B17__INCLUDED_)
#define AFX_IWNNSAMPLEDLG_H__45CEAAE2_D036_4CDE_BBCB_BC35A9470B17__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "wfc_lib.h"
#include "IWnnLanguage.h"
#include "IWnnLanguage_EN.h"
#include "IWnnToggleSetDlg.h"
#include "IWnnSituationSetDlg.h"
#include "IWnnDirectInputDlg.h"

#ifndef FONTNAMELEN
#define	FONTNAMELEN 100
#endif

/////////////////////////////////////////////////////////////////////////////
// CIWnnSampleDlg ダイアログ

class CIWnnSampleDlg : public CDialog
{
	friend  class     IWnnSituationSetDlg;

// 構築
public:
	static int        m_ToggleSetting;

	~CIWnnSampleDlg();

	void _HunHunReset(void);
	void _HunHunInput(int);
	CString m_sBitmap;
	CBitmap m_bmpBitmap;
	void Bbitmap();
	CIWnnSampleDlg(CWnd* pParent = NULL);	// 標準のコンストラクタ
	CBrush m_brDlg;
	void OnSetLangMode();

	
// ダイアログ データ
	//{{AFX_DATA(CIWnnSampleDlg)
	enum { IDD = IDD_IWNNSAMPLE_DIALOG };
	CStatic	m_stBitmap;
	CRichEditCtrl	m_RichEditExtra;
	CRichEditCtrl	m_CandEdit;
	CStatic	m_colCandModeText;
	CRichEditCtrl	m_richedit1;
	CString	m_Output;
	CString	m_richedit1v;
	CString	m_CandModeText;
	CString	m_SoftKeyLB;
	CString	m_SoftKeyLT;
	CString	m_SoftKeyRB;
	CString	m_SoftKeyRT;
	CString	m_CandText;
	CString	m_CNYomiText;
	CString	m_LangText;
	//}}AFX_DATA

	CIWnnLanguage*         m_cIWnnLanguage;   // アクティブ言語クラス

	void SetDirectInput(CString str);

	// ClassWizard は仮想関数のオーバーライドを生成します。
	//{{AFX_VIRTUAL(CIWnnSampleDlg)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV のサポート
	//}}AFX_VIRTUAL


// インプリメンテーション
protected:
	HICON m_hIcon;

	// 生成されたメッセージ マップ関数
	//{{AFX_MSG(CIWnnSampleDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnFileExit();
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnSetKey();
	afx_msg void OnSetFkye();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnLangJapanF();
	afx_msg void OnLangJapan10();
	afx_msg void OnLangEnglish10m();
	afx_msg void OnLangEnglish10s();
	afx_msg void OnLangEnglishF();
	afx_msg void OnLangEnglishUK10m();
	afx_msg void OnLangEnglishUK10s();
	afx_msg void OnLangEnglishUKF();
	afx_msg void OnLangEnglishAUF();
	afx_msg void OnLangEnglishMEF();
	afx_msg void OnLangEnglishINF();
	afx_msg void OnLangChinap10m();
	afx_msg void OnLangChinap10s();
	afx_msg void OnLangChinapF();
	afx_msg void OnLangChinapHg();
	afx_msg void OnLangChinapWF();
	afx_msg void OnLangChinaCode10();
	afx_msg void OnLangChinaCodeFull();
	afx_msg void OnLangChinaph10m();
	afx_msg void OnLangChinaph10s();
	afx_msg void OnLangChinaphF();
	afx_msg void OnLangChinab10m();
	afx_msg void OnLangChinab10s();
	afx_msg void OnLangChinabF();
	afx_msg void OnLangKorea10m();
	afx_msg void OnLangKoreaF();
	afx_msg void OnLangKorea10();
	afx_msg void OnLangKoreaInitialF();
	afx_msg void OnLangFrench10m();
	afx_msg void OnLangFrench10s();
	afx_msg void OnLangFrenchFull();
	afx_msg void OnLangGerman10m();
	afx_msg void OnLangGerman10s();
	afx_msg void OnLangGermanFull();
	afx_msg void OnLangEspanol10m();
	afx_msg void OnLangEspanol10s();
	afx_msg void OnLangEspanolFull();
	afx_msg void OnLangPortuguese10m();
	afx_msg void OnLangPortuguese10s();
	afx_msg void OnLangPortugueseFull();
	afx_msg void OnLangPortugueseBR10m();
	afx_msg void OnLangPortugueseBR10s();
	afx_msg void OnLangPortugueseBRFull();
	afx_msg void OnLangItalian10m();
	afx_msg void OnLangItalian10s();
	afx_msg void OnLangItalianFull();
	afx_msg void OnLangRussian10m();
	afx_msg void OnLangRussian10s();
	afx_msg void OnLangRussianFull();
	afx_msg void OnLangNetherlandic10m();
	afx_msg void OnLangNetherlandic10s();
	afx_msg void OnLangNetherlandicFull();
	afx_msg void OnLangCzech10m();
	afx_msg void OnLangCzech10s();
	afx_msg void OnLangCzechFull();
	afx_msg void OnLangPolish10m();
	afx_msg void OnLangPolish10s();
	afx_msg void OnLangPolishFull();
	afx_msg void OnLangSwedish10m();
	afx_msg void OnLangSwedish10s();
	afx_msg void OnLangSwedishFull();
	afx_msg void OnLangNorwegian10m();
	afx_msg void OnLangNorwegian10s();
	afx_msg void OnLangNorwegianFull();
	afx_msg void OnLangFrenchCanada10m();
	afx_msg void OnLangFrenchCanada10s();
	afx_msg void OnLangFrenchCanadaFull();
	afx_msg void OnLangChinagdjpF();
	afx_msg void OnLangChinaygdS();
	afx_msg void OnLangChinajp10m();
	afx_msg void OnLangChinajp10s();
	afx_msg void OnLangChinajpF();
	afx_msg void OnLangChinayS();
	afx_msg void OnLangChinayb10m();
	afx_msg void OnLangChinayb10s();
	afx_msg void OnLangChinaybF();
	afx_msg void OnLangDanish10m();
	afx_msg void OnLangDanish10s();
	afx_msg void OnLangDanishFull();
	afx_msg void OnLangFinnish10m();
	afx_msg void OnLangFinnish10s();
	afx_msg void OnLangFinnishFull();
	afx_msg void OnLangChinacg10m();
	afx_msg void OnLangChinacg10s();
	afx_msg void OnLangChinacgFF();
	afx_msg void OnLangChinacgFQ();
	afx_msg void OnLangChinaycg10m();
	afx_msg void OnLangChinaycg10s();
	afx_msg void OnLangChinaycgFF();
	afx_msg void OnLangChinaycgFQ();
	afx_msg void OnLangChinaycgF();
	afx_msg void OnLangTurkish10m();
	afx_msg void OnLangTurkish10s();
	afx_msg void OnLangTurkishFull();
	afx_msg void OnLangHungarian10m();
	afx_msg void OnLangHungarian10s();
	afx_msg void OnLangHungarianFull();
	afx_msg void OnLangArabic10m();
	afx_msg void OnLangArabic10s();
	afx_msg void OnLangArabicFull();
	afx_msg void OnLangHebrew10m();
	afx_msg void OnLangHebrew10s();
	afx_msg void OnLangHebrewFull();
	afx_msg void OnLangVietnameseFull();
	afx_msg void OnLangIndonesianFull();
	afx_msg void OnLangThaiFull();
	afx_msg void OnLangMexicanSpanishFull();
	afx_msg void OnLangUkrainianFull();
	afx_msg void OnLangRomanianFull();
	afx_msg void OnLangBulgarianFull();
	afx_msg void OnLangCroatianFull();
	afx_msg void OnLangSlovakFull();
	afx_msg void OnLangSerbianLatinFull();
	afx_msg void OnLangSerbianCyrillicFull();
	afx_msg void OnLangMalayFull();
	afx_msg void OnLangGreekFull();
	afx_msg void OnLangHindiFull();
	afx_msg void OnLangBengaliInscriptFull();
	afx_msg void OnLangBengaliQwertyFull();
	afx_msg void OnLangFlemishFull();
	afx_msg void OnLangLithuanianFull();
	afx_msg void OnLangLatvianFull();
	afx_msg void OnLangSlovenianFull();
	afx_msg void OnLangTamilFull();
	afx_msg void OnLangEestiFull();
	
	afx_msg void OnSettingFont();
	afx_msg void OnSettingToggle();
	afx_msg void OnSettingSituation();
	afx_msg void OnChar(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnParentNotify(UINT message, LPARAM lParam);
	afx_msg void OnSettingDirectInput();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
private:
	void               _DispText();
	int                _ConvertRomeToKana(CString& , CString& );
	void               _SetUnicode(CRichEditCtrl&, CString);
	void               _SetUnicodeCtrlV(CRichEditCtrl);
	BOOL               _LoadDic(CIWnnLanguage*) ;


	CImageList m_img;
	int      m_YomiIndex;             // 読み入力位置＝入力済み文字列長さ
	CString  m_FixedString;           // A:確定済み文字列
	CString  m_SelectingString;       // B:選択候補文字列
	int      m_SelectingStringLength; // C:選択候補文字数
	CString  m_ConvertedString;       // D:文節変換済み文字列
	CString  m_YomiFixedString;       // E:変換前読み文字列(内部用)
	int      m_SelectingYomiLength;   // F:選択読みインデックス
	CString  m_YomiUnspecifiedString; // G:読み未確定文字列
	// CString  m_PreSelectingString;    // H:選択pre候補文字列
	BOOL     m_IsShift;               // SHIFT中
	BOOL     m_IsALT;                 // ALT中

	// WFC_UINT8 *wfc_class;
	int _HiraToDakIndex(int);
	int m_ProcessMode;
	WFC_UINT8 *m_wfcClass;

	IWnnSituationSetDlg*   m_cIWnnSituationSetDlg;

	IWnnDirectInputDlg*    m_cIWnnDirectInputDlg;

};

struct CAND_LIST {
	CString candidate;		// 候補
	int            index;			// 表示位置
	int            length;			// 長さ
	int            yomiLength;		// 長さ
	unsigned int   color;           // フォント色
	BOOL           newLine;		// 改行
	CAND_LIST(const CString c, int i, int l, int y, unsigned int col, BOOL n)
		: candidate(c),
		index(i),
		length(l),
		yomiLength(y),
		color(col),
		newLine(n) {
	};
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ は前行の直前に追加の宣言を挿入します。

#define CANDIR_LEFT  0
#define CANDIR_RIGHT 1
#define CANDIR_UP    2
#define CANDIR_DOWN  3
#define IWNNS_LANG_JAPAN         0
#define IWNNS_LANG_KOREA         1
#define IWNNS_LANG_TAIWAN        2
#define IWNNS_LANG_ENGLISH       3
#define IWNNS_LANG_CHINAP        4
#define IWNNS_LANG_TAIWANP       5

#define IWNNS_PROMODE_PREDICTION         0
#define IWNNS_PROMODE_CONVERSION         1
#define IWNNS_PROMODE_EISUKANA           2
#define IWNNS_PROMODE_CORRECT_PREDICTION 4

#define IWWNS_DLGBTN_CLR         0
#define IWWNS_DLGBTN_LEFT        1
#define IWWNS_DLGBTN_RIGHT       2
#define IWWNS_DLGBTN_DOWN        3
#define IWWNS_DLGBTN_UP          4
#define IWWNS_DLGBTN_CENTER      5
#define IWWNS_DLGBTN_MAIL        6
#define IWWNS_DLGBTN_MENU        7
#define IWWNS_DLGBTN_SET         8
#define IWWNS_DLGBTN_ANY         9
#define IWWNS_DLGBTN_SOFT_L1    10
#define IWWNS_DLGBTN_SOFT_L2    11
#define IWWNS_DLGBTN_SOFT_R1    12
#define IWWNS_DLGBTN_SOFT_R2    13

#define IWWNS_DLGBTN_ENTER      1000
#define IWWNS_DLGBTN_SHIFT      1001
#define IWWNS_DLGBTN_ALT        1002

#endif // !defined(AFX_IWNNSAMPLEDLG_H__45CEAAE2_D036_4CDE_BBCB_BC35A9470B17__INCLUDED_)
