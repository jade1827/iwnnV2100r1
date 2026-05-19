/**
 * IWnnToggleSetDlg.cpp : インプリメンテーション ファイル
 */

#include "stdafx.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "IWnnToggleSetDlg.h"

#include "IWnnLanguage_FR.h"
#include "IWnnLanguage_DE.h"
#include "IWnnLanguage_ES.h"
#include "IWnnLanguage_PT.h"
#include "IWnnLanguage_IT.h"
#include "IWnnLanguage_NL.h"
#include "IWnnLanguage_CS.h"
#include "IWnnLanguage_PL.h"
#include "IWnnLanguage_SV.h"
#include "IWnnLanguage_NO.h"
#include "IWnnLanguage_FR_CA.h"
#include "IWnnLanguage_HK.h"
#include "IWnnLanguage_DA.h"
#include "IWnnLanguage_FI.h"
#include "IWnnLanguage_TR.h"
#include "IWnnLanguage_HU.h"
#include "IWnnLanguage_AR.h"
#include "IWnnLanguage_HE.h"
#include "IWnnLanguage_VI.h"
#include "IWnnLanguage_TH.h"
#include "IWnnLanguage_ES_MX.h"
#include "IWnnLanguage_UK.h"
#include "IWnnLanguage_RO.h"
#include "IWnnLanguage_BG.h"
#include "IWnnLanguage_SK.h"
#include "IWnnLanguage_SR.h"
#include "IWnnLanguage_GR.h"
#include "IWnnLanguage_HI.h"
#include "IWnnLanguage_NL_BE.h"
#include "IWnnLanguage_LT.h"
#include "IWnnLanguage_LV.h"
#include "IWnnLanguage_SL.h"
#include "IWnnLanguage_EN_IN.h"
#include "IWnnLanguage_TA.h"
#include "IWnnLanguage_EN.h"
#include "IWnnLanguage_ET.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// IWnnToggleSetDlg ダイアログ


IWnnToggleSetDlg::IWnnToggleSetDlg(CWnd* pParent /*=NULL*/)
	: CDialog(IWnnToggleSetDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(IWnnToggleSetDlg)
	m_Combo_FR = CIWnnLanguage_FR::m_ToggleSetting;
	m_Combo_ES = CIWnnLanguage_ES::m_ToggleSetting;
	m_Combo_DE = CIWnnLanguage_DE::m_ToggleSetting;
	m_Combo_IT = CIWnnLanguage_IT::m_ToggleSetting;
	m_Combo_PT = CIWnnLanguage_PT::m_ToggleSetting;
	m_Combo_NL = CIWnnLanguage_NL::m_ToggleSetting;
	m_Combo_CS = CIWnnLanguage_CS::m_ToggleSetting;
	m_Combo_PL = CIWnnLanguage_PL::m_ToggleSetting;
	m_Combo_SV = CIWnnLanguage_SV::m_ToggleSetting;
	m_Combo_NO = CIWnnLanguage_NO::m_ToggleSetting;
	m_Combo_FR_CA = CIWnnLanguage_FR_CA::m_ToggleSetting;
	m_Combo_DA = CIWnnLanguage_DA::m_ToggleSetting;
	m_Combo_FI = CIWnnLanguage_FI::m_ToggleSetting;
	m_Combo_TR = CIWnnLanguage_TR::m_ToggleSetting;
	m_Combo_HU = CIWnnLanguage_HU::m_ToggleSetting;
	m_Combo_AR = CIWnnLanguage_AR::m_ToggleSetting;
	m_Combo_HE = CIWnnLanguage_HE::m_ToggleSetting;
	m_Combo_VI = CIWnnLanguage_VI::m_ToggleSetting;
	m_Combo_TH = CIWnnLanguage_TH::m_ToggleSetting;
	m_Combo_ES_MX = CIWnnLanguage_ES_MX::m_ToggleSetting;
	m_Combo_UK = CIWnnLanguage_UK::m_ToggleSetting;
	m_Combo_RO = CIWnnLanguage_RO::m_ToggleSetting;
	m_Combo_BG = CIWnnLanguage_BG::m_ToggleSetting;
	m_Combo_SK = CIWnnLanguage_SK::m_ToggleSetting;
	m_Combo_SR_CYRILLIC = CIWnnLanguage_SR::m_ToggleSetting;
	m_Combo_GR = CIWnnLanguage_GR::m_ToggleSetting;
	m_Combo_HI = CIWnnLanguage_HI::m_ToggleSetting;
	m_Combo_NL_BE = CIWnnLanguage_NL_BE::m_ToggleSetting;
	m_Combo_LT = CIWnnLanguage_LT::m_ToggleSetting;
	m_Combo_LV = CIWnnLanguage_LV::m_ToggleSetting;
	m_Combo_SL = CIWnnLanguage_SL::m_ToggleSetting;
	m_Combo_EN_IN = CIWnnLanguage_EN_IN::m_ToggleSetting;
	m_Combo_TA = CIWnnLanguage_TA::m_ToggleSetting;
	m_Combo_EN_US = CIWnnLanguage_EN::m_ToggleSetting;
	m_Combo_EN_GB = CIWnnLanguage_EN::m_ToggleSetting;
	m_Combo_ET = CIWnnLanguage_ET::m_ToggleSetting;

	m_ToggleSetting = ((CIWnnSampleDlg*)pParent)->m_ToggleSetting;
	//}}AFX_DATA_INIT

	this->pParent= (CIWnnSampleDlg*)pParent;
}

BOOL IWnnToggleSetDlg::OnInitDialog() 
{
	BOOL     bEnable = FALSE;


	CDialog::OnInitDialog();

	if(m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
		bEnable = TRUE;
	}
	EnableComboBoxies(bEnable);
	
	return TRUE;  // コントロールにフォーカスを設定しないとき、戻り値は TRUE となります
	              // 例外: OCX プロパティ ページの戻り値は FALSE となります
}

void IWnnToggleSetDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(IWnnToggleSetDlg)
	DDX_CBIndex(pDX, IDC_COMBO_FR, m_Combo_FR);
	DDX_CBIndex(pDX, IDC_COMBO_ES, m_Combo_ES);
	DDX_CBIndex(pDX, IDC_COMBO_DE, m_Combo_DE);
	DDX_CBIndex(pDX, IDC_COMBO_IT, m_Combo_IT);
	DDX_CBIndex(pDX, IDC_COMBO_PT, m_Combo_PT);
	DDX_CBIndex(pDX, IDC_COMBO_NL, m_Combo_NL);
	DDX_CBIndex(pDX, IDC_COMBO_CS, m_Combo_CS);
	DDX_CBIndex(pDX, IDC_COMBO_PL, m_Combo_PL);
	DDX_CBIndex(pDX, IDC_COMBO_SV, m_Combo_SV);
	DDX_CBIndex(pDX, IDC_COMBO_NO, m_Combo_NO);
	DDX_CBIndex(pDX, IDC_COMBO_FR_CA, m_Combo_FR_CA);
	DDX_CBIndex(pDX, IDC_COMBO_DA, m_Combo_DA);
	DDX_CBIndex(pDX, IDC_COMBO_FI, m_Combo_FI);
	DDX_CBIndex(pDX, IDC_COMBO_TR, m_Combo_TR);
	DDX_CBIndex(pDX, IDC_COMBO_HU, m_Combo_HU);
	DDX_CBIndex(pDX, IDC_COMBO_AR, m_Combo_AR);
	DDX_CBIndex(pDX, IDC_COMBO_HE, m_Combo_HE);
	DDX_CBIndex(pDX, IDC_COMBO_VI, m_Combo_VI);
	DDX_CBIndex(pDX, IDC_COMBO_TH, m_Combo_TH);
	DDX_CBIndex(pDX, IDC_COMBO_ES_MX, m_Combo_ES_MX);
	DDX_CBIndex(pDX, IDC_COMBO_UK, m_Combo_UK);
	DDX_CBIndex(pDX, IDC_COMBO_RO, m_Combo_RO);
	DDX_CBIndex(pDX, IDC_COMBO_BG, m_Combo_BG);
	DDX_CBIndex(pDX, IDC_COMBO_SK, m_Combo_SK);
	DDX_CBIndex(pDX, IDC_COMBO_SR_CYRILLIC, m_Combo_SR_CYRILLIC);
	DDX_CBIndex(pDX, IDC_COMBO_GR, m_Combo_GR);
	DDX_CBIndex(pDX, IDC_COMBO_HI, m_Combo_HI);
	DDX_CBIndex(pDX, IDC_COMBO_NL_BE, m_Combo_NL_BE);
	DDX_CBIndex(pDX, IDC_COMBO_LT, m_Combo_LT);
	DDX_CBIndex(pDX, IDC_COMBO_LV, m_Combo_LV);
	DDX_CBIndex(pDX, IDC_COMBO_SL, m_Combo_SL);
	DDX_CBIndex(pDX, IDC_COMBO_EN_IN, m_Combo_EN_IN);
	DDX_CBIndex(pDX, IDC_COMBO_TA, m_Combo_TA);
	DDX_CBIndex(pDX, IDC_COMBO_EN_US, m_Combo_EN_US);
	DDX_CBIndex(pDX, IDC_COMBO_EN_GB, m_Combo_EN_GB);
	DDX_CBIndex(pDX, IDC_COMBO_ET, m_Combo_ET);

	DDX_Radio(pDX, IDC_RADIO_ALL_ON, m_ToggleSetting);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(IWnnToggleSetDlg, CDialog)
	//{{AFX_MSG_MAP(IWnnToggleSetDlg)
	ON_BN_CLICKED(IDC_RADIO_ALL_ON, OnRadioAllOn)
	ON_BN_CLICKED(IDC_RADIO_ALL_OFF, OnRadioAllOff)
	ON_BN_CLICKED(IDC_RADIO_INDIVIDUAL, OnRadioIndividual)
	ON_CBN_SELCHANGE(IDC_COMBO_FR, OnSelchangeComboFr)
	ON_CBN_SELCHANGE(IDC_COMBO_DE, OnSelchangeComboDe)
	ON_CBN_SELCHANGE(IDC_COMBO_ES, OnSelchangeComboEs)
	ON_CBN_SELCHANGE(IDC_COMBO_IT, OnSelchangeComboIt)
	ON_CBN_SELCHANGE(IDC_COMBO_PT, OnSelchangeComboPt)
	ON_CBN_SELCHANGE(IDC_COMBO_NL, OnSelchangeComboNl)
	ON_CBN_SELCHANGE(IDC_COMBO_CS, OnSelchangeComboCs)
	ON_CBN_SELCHANGE(IDC_COMBO_PL, OnSelchangeComboPl)
	ON_CBN_SELCHANGE(IDC_COMBO_SV, OnSelchangeComboSv)
	ON_CBN_SELCHANGE(IDC_COMBO_NO, OnSelchangeComboNo)
	ON_CBN_SELCHANGE(IDC_COMBO_FR_CA, OnSelchangeComboFr_Ca)
	ON_CBN_SELCHANGE(IDC_COMBO_DA, OnSelchangeComboDa)
	ON_CBN_SELCHANGE(IDC_COMBO_FI, OnSelchangeComboFi)
	ON_CBN_SELCHANGE(IDC_COMBO_TR, OnSelchangeComboTr)
	ON_CBN_SELCHANGE(IDC_COMBO_HU, OnSelchangeComboHu)
	ON_CBN_SELCHANGE(IDC_COMBO_AR, OnSelchangeComboAr)
	ON_CBN_SELCHANGE(IDC_COMBO_HE, OnSelchangeComboHe)
	ON_CBN_SELCHANGE(IDC_COMBO_VI, OnSelchangeComboVi)
    ON_CBN_SELCHANGE(IDC_COMBO_TH, OnSelchangeComboTh)
    ON_CBN_SELCHANGE(IDC_COMBO_ES_MX, OnSelchangeComboEs_Mx)
    ON_CBN_SELCHANGE(IDC_COMBO_UK, OnSelchangeComboUk)
	ON_CBN_SELCHANGE(IDC_COMBO_RO, OnSelchangeComboRo)
	ON_CBN_SELCHANGE(IDC_COMBO_BG, OnSelchangeComboBg)
	ON_CBN_SELCHANGE(IDC_COMBO_SK, OnSelchangeComboSk)
	ON_CBN_SELCHANGE(IDC_COMBO_SR_CYRILLIC, OnSelchangeComboSr_Cyrillic)
	ON_CBN_SELCHANGE(IDC_COMBO_GR, OnSelchangeComboGr)
	ON_CBN_SELCHANGE(IDC_COMBO_HI, OnSelchangeComboHi)
	ON_CBN_SELCHANGE(IDC_COMBO_NL_BE, OnSelchangeComboNl_Be)
	ON_CBN_SELCHANGE(IDC_COMBO_LT, OnSelchangeComboLt)
	ON_CBN_SELCHANGE(IDC_COMBO_LV, OnSelchangeComboLv)
	ON_CBN_SELCHANGE(IDC_COMBO_SL, OnSelchangeComboSl)
	ON_CBN_SELCHANGE(IDC_COMBO_EN_IN, OnSelchangeComboEn_In)
	ON_CBN_SELCHANGE(IDC_COMBO_TA, OnSelchangeComboTa)
	ON_CBN_SELCHANGE(IDC_COMBO_EN_US, OnSelchangeComboEn_Us)
	ON_CBN_SELCHANGE(IDC_COMBO_EN_GB, OnSelchangeComboEn_Gb)
	ON_CBN_SELCHANGE(IDC_COMBO_ET, OnSelchangeComboEt)

	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// IWnnToggleSetDlg メッセージ ハンドラ

void IWnnToggleSetDlg::OnRadioAllOn() 
{
	m_ToggleSetting = ToggleSetting_ALLON;
	EnableComboBoxies(FALSE);
}

void IWnnToggleSetDlg::OnRadioAllOff() 
{
	m_ToggleSetting = ToggleSetting_ALLOFF;
	EnableComboBoxies(FALSE);
}

void IWnnToggleSetDlg::OnRadioIndividual() 
{
	m_ToggleSetting = ToggleSetting_INDIVIDUAL;
	EnableComboBoxies(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboFr() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboDe() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboEs() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboIt() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboPt() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboNl() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboCs() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboPl() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboSv() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboNo() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboFr_Ca() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboDa() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboFi() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboTr() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboHu() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboAr() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboHe() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboVi() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboTh() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboEs_Mx() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboUk() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboRo() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboBg() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboSk() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboSr_Cyrillic() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboGr() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboHi() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboNl_Be() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboLt() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboLv() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboSl() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboEn_In() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboTa() 
{
	UpdateData(TRUE);
}

void IWnnToggleSetDlg::OnSelchangeComboEn_Us() 
{
	UpdateData(TRUE);
}
void IWnnToggleSetDlg::OnSelchangeComboEn_Gb() 
{
	UpdateData(TRUE);
}
void IWnnToggleSetDlg::OnSelchangeComboEt() 
{
	UpdateData(TRUE);
}
void IWnnToggleSetDlg::OnOK() 
{
	((CIWnnSampleDlg*)pParent)->m_ToggleSetting = m_ToggleSetting;
	if(m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
		/*
		 * "個別設定"の場合
		 */
		CIWnnLanguage_FR::m_ToggleSetting = m_Combo_FR;
		CIWnnLanguage_ES::m_ToggleSetting = m_Combo_ES;
		CIWnnLanguage_DE::m_ToggleSetting = m_Combo_DE;
		CIWnnLanguage_IT::m_ToggleSetting = m_Combo_IT;
		CIWnnLanguage_PT::m_ToggleSetting = m_Combo_PT;
		CIWnnLanguage_NL::m_ToggleSetting = m_Combo_NL;
		CIWnnLanguage_CS::m_ToggleSetting = m_Combo_CS;
		CIWnnLanguage_PL::m_ToggleSetting = m_Combo_PL;
		CIWnnLanguage_SV::m_ToggleSetting = m_Combo_SV;
		CIWnnLanguage_NO::m_ToggleSetting = m_Combo_NO;
		CIWnnLanguage_FR_CA::m_ToggleSetting = m_Combo_FR_CA;
		CIWnnLanguage_DA::m_ToggleSetting = m_Combo_DA;
		CIWnnLanguage_FI::m_ToggleSetting = m_Combo_FI;
		CIWnnLanguage_TR::m_ToggleSetting = m_Combo_TR;
		CIWnnLanguage_HU::m_ToggleSetting = m_Combo_HU;
		CIWnnLanguage_AR::m_ToggleSetting = m_Combo_AR;
		CIWnnLanguage_HE::m_ToggleSetting = m_Combo_HE;
		CIWnnLanguage_VI::m_ToggleSetting = m_Combo_VI;
		CIWnnLanguage_TH::m_ToggleSetting = m_Combo_TH;
		CIWnnLanguage_ES_MX::m_ToggleSetting = m_Combo_ES_MX;
		CIWnnLanguage_UK::m_ToggleSetting = m_Combo_UK;
		CIWnnLanguage_RO::m_ToggleSetting = m_Combo_RO;
		CIWnnLanguage_BG::m_ToggleSetting = m_Combo_BG;
		CIWnnLanguage_SK::m_ToggleSetting = m_Combo_SK;
		CIWnnLanguage_SR::m_ToggleSetting = m_Combo_SR_CYRILLIC;
		CIWnnLanguage_GR::m_ToggleSetting = m_Combo_GR;
		CIWnnLanguage_HI::m_ToggleSetting = m_Combo_HI;
		CIWnnLanguage_NL_BE::m_ToggleSetting = m_Combo_NL_BE;
		CIWnnLanguage_LT::m_ToggleSetting = m_Combo_LT;
		CIWnnLanguage_LV::m_ToggleSetting = m_Combo_LV;
		CIWnnLanguage_SL::m_ToggleSetting = m_Combo_SL;
		CIWnnLanguage_EN_IN::m_ToggleSetting = m_Combo_EN_IN;
		CIWnnLanguage_TA::m_ToggleSetting = m_Combo_TA;
		CIWnnLanguage_EN::m_ToggleSetting = m_Combo_EN_US;
		CIWnnLanguage_EN::m_ToggleSetting = m_Combo_EN_GB;
		CIWnnLanguage_ET::m_ToggleSetting = m_Combo_ET;
	}

	CDialog::OnOK();
}

void IWnnToggleSetDlg::EnableComboBoxies(BOOL bEnable)
{
	static int     combo_ids[] = {
		IDC_COMBO_FR,
		IDC_COMBO_ES,
		IDC_COMBO_DE,
		IDC_COMBO_IT,
		IDC_COMBO_PT,
		IDC_COMBO_NL,
		IDC_COMBO_CS,
		IDC_COMBO_PL,
		IDC_COMBO_SV,
		IDC_COMBO_NO,
		IDC_COMBO_FR_CA,
		IDC_COMBO_DA,
		IDC_COMBO_FI,
		IDC_COMBO_TR,
		IDC_COMBO_HU,
		IDC_COMBO_AR,
		IDC_COMBO_HE,
		IDC_COMBO_VI,
		IDC_COMBO_TH,
		IDC_COMBO_ES_MX,
		IDC_COMBO_UK,
	    IDC_COMBO_RO,
	    IDC_COMBO_BG,
	    IDC_COMBO_SK,
	    IDC_COMBO_SR_CYRILLIC,
	    IDC_COMBO_GR,
	    IDC_COMBO_HI,
		IDC_COMBO_NL_BE,
		IDC_COMBO_LT,
		IDC_COMBO_LV,
		IDC_COMBO_SL,
		IDC_COMBO_EN_IN,
		IDC_COMBO_TA,
		IDC_COMBO_EN_US,
		IDC_COMBO_EN_GB,
		IDC_COMBO_ET,
		IDC_STATIC_FR,
		IDC_STATIC_ES,
		IDC_STATIC_DE,
		IDC_STATIC_IT,
		IDC_STATIC_PT,
		IDC_STATIC_NL,
		IDC_STATIC_CS,
		IDC_STATIC_PL,
		IDC_STATIC_SV,
		IDC_STATIC_NO,
		IDC_STATIC_FR_CA,
		IDC_STATIC_DA,
		IDC_STATIC_FI,
		IDC_STATIC_TR,
		IDC_STATIC_HU,
		IDC_STATIC_AR,
		IDC_STATIC_HE,
		IDC_STATIC_VI,
		IDC_STATIC_TH,
		IDC_STATIC_ES_MX,
		IDC_STATIC_UK,
	    IDC_STATIC_RO,
	    IDC_STATIC_BG,
	    IDC_STATIC_SK,
	    IDC_STATIC_SR_CYRILLIC,
	    IDC_STATIC_GR,
	    IDC_STATIC_HI,
		IDC_STATIC_NL_BE,
		IDC_STATIC_LT,
		IDC_STATIC_LV,
		IDC_STATIC_SL,
		IDC_STATIC_EN_IN,
		IDC_STATIC_TA,
		IDC_STATIC_EN_US,
		IDC_STATIC_EN_GB,
		IDC_STATIC_ET
	};

	for(int count = 0; count < sizeof(combo_ids)/sizeof(int); count++) {
		CWnd*    pCombo = GetDlgItem(combo_ids[count]);
		if(pCombo != NULL) {
			pCombo->EnableWindow(bEnable);
		}
	}
}
