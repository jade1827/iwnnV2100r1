// IWnnSituationSetDlg.cpp : インプリメンテーション ファイル
//

#include "stdafx.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "IWnnSituationSetDlg.h"

extern "C" {
#include "nj_lib.h"
};
#include "wfc_lib.h"
#include "wfc_common.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define IWNN_SAMPLE_STATE_MONTH_BIAS      200    /**< 日付(月)判別バイアス値定義       */
#define IWNN_SAMPLE_STATE_HOUR_BIAS       200    /**< 時間判別バイアス値定義           */
#define IWNN_SAMPLE_STATE_PARTNER_BIAS    200    /**< 相手にあわせて予測バイアス値定義 */
#define IWNN_SAMPLE_STATE_SUDDEN_BIAS     200    /**< いきなり予測バイアス値定義       */

#define  _IsMONTH(MonthVal)   (((MonthVal) >= 1 && (MonthVal) <= 12) ? 1 : 0)
#define  _IsMORNING(TimeVal)  (((TimeVal) >= 6 && (TimeVal) <= 9) ? TRUE : FALSE)
#define  _IsNOON(TimeVal)     (((TimeVal) >= 12 && (TimeVal) <= 14) ? TRUE : FALSE)
#define  _IsNIGHT(TimeVal)    (((TimeVal) < 6 || (TimeVal) >= 18)   ? TRUE : FALSE)

BOOL     IWnnSituationSetDlg::m_bSeason        = FALSE;
BOOL     IWnnSituationSetDlg::m_bTime          = FALSE;
BOOL     IWnnSituationSetDlg::m_bPartner       = FALSE;
BOOL     IWnnSituationSetDlg::m_bSudden        = FALSE;
BOOL     IWnnSituationSetDlg::m_bColoring      = TRUE;
BOOL     IWnnSituationSetDlg::m_bFiltering     = FALSE;
int      IWnnSituationSetDlg::m_SeasonValue    = -1;
int      IWnnSituationSetDlg::m_TimeValue      = -1;
int      IWnnSituationSetDlg::m_ReceiverValue  = 0;

/////////////////////////////////////////////////////////////////////////////
// IWnnSituationSetDlg ダイアログ


IWnnSituationSetDlg::IWnnSituationSetDlg(CWnd* pParent /*=NULL*/)
	: CDialog(IWnnSituationSetDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(IWnnSituationSetDlg)
	m_Check_Season         = m_bSeason;
	m_Check_Time           = m_bTime;
	m_Check_Partner        = m_bPartner;
	m_Check_Sudden         = m_bSudden;
	m_Check_Coloring       = m_bColoring;
	m_Check_Filtering      = m_bFiltering;
	m_Combo_Season         = m_SeasonValue;
	m_Combo_Time           = m_TimeValue;
	m_Combo_Receiver       = m_ReceiverValue;
	//}}AFX_DATA_INIT
	
	m_pParent = pParent;
}


void IWnnSituationSetDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(IWnnSituationSetDlg)
	DDX_Check(pDX, IDC_CHECK_SEASON, m_Check_Season);
	DDX_Check(pDX, IDC_CHECK_TIME, m_Check_Time);
	DDX_Check(pDX, IDC_CHECK_PARTNER, m_Check_Partner);
	DDX_Check(pDX, IDC_CHECK_SUDDEN, m_Check_Sudden);
	DDX_Check(pDX, IDC_CHECK_COLORING, m_Check_Coloring);
	DDX_Check(pDX, IDC_CHECK_FILTERING, m_Check_Filtering);
	DDX_CBIndex(pDX, IDC_COMBO_SEASON, m_Combo_Season);
	DDX_CBIndex(pDX, IDC_COMBO_TIME, m_Combo_Time);
	DDX_CBIndex(pDX, IDC_COMBO_RECEIVER, m_Combo_Receiver);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(IWnnSituationSetDlg, CDialog)
	//{{AFX_MSG_MAP(IWnnSituationSetDlg)
	ON_BN_CLICKED(IDAPPLY, OnApply)
	ON_BN_CLICKED(IDCLOSE, OnClose)
	ON_BN_CLICKED(IDC_GET_BIAS, OnGetBiasData)
	ON_BN_CLICKED(IDC_SET_BIAS, OnSetBiasData)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// IWnnSituationSetDlg メッセージ ハンドラ

BOOL IWnnSituationSetDlg::OnInitDialog() 
{
	CTime        cTime  = CTime::GetCurrentTime();
	WFC_CLASS*   wfc    = (WFC_CLASS*)((CIWnnSampleDlg*)m_pParent)->m_wfcClass;

	/* 現在の設定情報を取得する */
	OnGetBiasData();

	if(m_SeasonValue == -1) {
		m_SeasonValue   = cTime.GetMonth() - 1;
		m_Combo_Season  = m_SeasonValue;
	}

	if(m_TimeValue == -1) {
		m_TimeValue   = cTime.GetHour();
		m_Combo_Time  = m_TimeValue;
	}

	UpdateData(FALSE);
	CDialog::OnInitDialog();
	
	return TRUE;
}

void IWnnSituationSetDlg::OnApply() 
{
    WFC_UINT8*   wfc_class = (WFC_UINT8*)((CIWnnSampleDlg*)m_pParent)->m_wfcClass;
    WFC_INT16 ret = -1;
    WFC_STATE state;

    UpdateData(TRUE);

    m_bSeason        = m_Check_Season;
    m_bTime          = m_Check_Time;
    m_bPartner       = m_Check_Partner;
    m_bSudden        = m_Check_Sudden;
    m_bColoring      = m_Check_Coloring;
    m_bFiltering     = m_Check_Filtering;
    m_SeasonValue    = m_Combo_Season;
    m_TimeValue      = m_Combo_Time;
    m_ReceiverValue  = m_Combo_Receiver;

    /* 変数を初期化 */
    memset(&state, 0, sizeof(state));

    /* ユーザ設定情報をセット */
    /* 日付(月) */
    if (m_bSeason) {
        /* 日付設定 */
        if (_IsMONTH((m_SeasonValue + 1))) {
            /* 固定値(12)は状況設定配列要素の12番目から始まる為 */
            state.system[(m_SeasonValue + 12)] = IWNN_SAMPLE_STATE_MONTH_BIAS;
        }
    }

    /* 時間 */
    if (m_bTime) {
        if (_IsMORNING(m_TimeValue)) {
            /* 朝の場合 */
            state.system[WFC_CAT_TIME_MORNING] = IWNN_SAMPLE_STATE_HOUR_BIAS;
        }
        if (_IsNOON(m_TimeValue)) {
            /* 昼の場合 */
            state.system[WFC_CAT_TIME_NOON] = IWNN_SAMPLE_STATE_HOUR_BIAS;
        }
        if (_IsNIGHT(m_TimeValue)) {
            /* 晩の場合 */
            state.system[WFC_CAT_TIME_NIGHT] = IWNN_SAMPLE_STATE_HOUR_BIAS;
        }
    }

    /* 相手にあわせて予測情報 */
    if (m_bPartner) {
        if (m_Combo_Receiver == 0) {
            /* かたい表現の場合 */
            state.system[WFC_CAT_EXPRESSION_WRITTEN] = IWNN_SAMPLE_STATE_PARTNER_BIAS;
        } else {
            /* やわらかい表現の場合 */
            state.system[WFC_CAT_EXPRESSION_COLLOQUIAL] = IWNN_SAMPLE_STATE_PARTNER_BIAS;
        }
    }

    /* いきなり予測情報 */
    if (m_bSudden) {
        /* 文頭設定 */
        state.system[WFC_CAT_FIELD_HEAD] = IWNN_SAMPLE_STATE_SUDDEN_BIAS;
    }

    /* 状況設定設定関数をコール */
    ret = wfc_set_state(wfc_class, &state);

    /* 現在の設定情報を取得する */
    OnGetBiasData();

}

void IWnnSituationSetDlg::OnClose() 
{
	m_pParent->SendMessage(WM_PARENTNOTIFY, WM_DESTROY, IDD);
}

BOOL IWnnSituationSetDlg::Create(CWnd* pParentWnd)
{
	BOOL bRet = CDialog::Create(IDD, pParentWnd);

	m_pParent = pParentWnd;

	if(bRet == TRUE) {
		ShowWindow(SW_SHOW);
	}

	return bRet;
}

void IWnnSituationSetDlg::OnGetBiasData()
{
	WFC_STATE state;
	WFC_INT16 ret = 0;
	WFC_UINT8 *wfc_class = (WFC_UINT8*)((CIWnnSampleDlg*)m_pParent)->m_wfcClass;
	WFC_UINT8 cnt;

	/* 初期化 */
	memset(&state, 0x0, sizeof(state));

	/* wlf_get_stateをコールし、状況設定情報を取得する */
	ret = wfc_get_state(wfc_class, &state);

	for (cnt = 0; cnt < WFC_MAX_STATE; cnt++) {
		/* バイアス値を設定 */
		SetDlgItemInt((IDC_EDIT_BIAS1 + cnt), state.system[cnt]);
	}

}

void IWnnSituationSetDlg::OnSetBiasData()
{
	WFC_STATE state;
	WFC_INT16 ret = 0;
	WFC_UINT8 *wfc_class = (WFC_UINT8*)((CIWnnSampleDlg*)m_pParent)->m_wfcClass;
	WFC_UINT8 cnt;

	/* 初期化 */
	memset(&state, 0x0, sizeof(state));

	for (cnt = 0; cnt < WFC_MAX_STATE; cnt++) {
		/* バイアス値を設定 */
		state.system[cnt] = GetDlgItemInt(IDC_EDIT_BIAS1 + cnt);
	}

	/* wlf_get_stateをコールし、状況設定情報を設定する */
	ret = wfc_set_state(wfc_class, &state);

	/* 現在の設定情報を取得する */
	OnGetBiasData();

}
