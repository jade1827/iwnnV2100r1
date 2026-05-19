// IWnnSampleDlg.cpp : インプリメンテーション ファイル
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "romkan.h"
#include "FontSet.h"
#include "IWnnToggleSetDlg.h"
#include "IWnnSituationSetDlg.h"
#include "IWnnDirectInputDlg.h"

#include "IWnnSampleToggleMgr.h"

#include "IWnnLanguage.h"
#include "IWnnLanguage_JP.h"
#include "IWnnLanguage_JP_ten.h"
#include "IWnnLanguage_EN.h"
#include "IWnnLanguage_CN.h"
#include "IWnnLanguage_CN_Code.h"
#include "IWnnLanguage_CN_M_ten.h"
#include "IWnnLanguage_CN_S_ten.h"
#include "IWnnLanguage_CN_Code_ten.h"
#include "IWnnLanguage_CN_Stroke_ten.h"
#include "IWnnLanguage_CN_Wubi.h"
#include "IWnnLanguage_DE.h"
#include "IWnnLanguage_ES.h"
#include "IWnnLanguage_FR.h"
#include "IWnnLanguage_IT.h"
#include "IWnnLanguage_KO.h"
#include "IWnnLanguage_KO_ten.h"
#include "IWnnLanguage_KO_initial.h"
#include "IWnnLanguage_PT.h"
#include "IWnnLanguage_RU.h"
#include "IWnnLanguage_TW.h"
#include "IWnnLanguage_TWB.h"
#include "IWnnLanguage_TW_M_ten.h"
#include "IWnnLanguage_TW_S_ten.h"
#include "IWnnLanguage_TWB_M_ten.h"
#include "IWnnLanguage_TWB_S_ten.h"
#include "IWnnLanguage_TWCG.h"
#include "IWnnLanguage_TWCG_FQ.h"
#include "IWnnLanguage_NL.h"
#include "IWnnLanguage_CS.h"
#include "IWnnLanguage_PL.h"
#include "IWnnLanguage_SV.h"
#include "IWnnLanguage_NO.h"
#include "IWnnLanguage_FR_CA.h"
#include "IWnnLanguage_HK.h"
#include "IWnnLanguage_HK_M_ten.h"
#include "IWnnLanguage_HK_S_ten.h"
#include "IWnnLanguage_HKB.h"
#include "IWnnLanguage_HKB_M_ten.h"
#include "IWnnLanguage_HKB_S_ten.h"
#include "IWnnLanguage_HKCG.h"
#include "IWnnLanguage_HKCG_FQ.h"
#include "IWnnLanguage_HK_Stroke_ten.h"
#include "IWnnLanguage_GD.h"
#include "IWnnLanguage_GD_Stroke_ten.h"
#include "IWnnLanguage_DA.h"
#include "IWnnLanguage_FI.h"
#include "IWnnLanguage_TR.h"
#include "IWnnLanguage_HU.h"
#include "IWnnLanguage_AR.h"
#include "IWnnLanguage_HE.h"
#include "IWnnLanguage_VI.h"
#include "IWnnLanguage_ID.h"
#include "IWnnLanguage_TH.h"
#include "IWnnLanguage_ES_MX.h"
#include "IWnnLanguage_UK.h"
#include "IWnnLanguage_RO.h"
#include "IWnnLanguage_BG.h"
#include "IWnnLanguage_HR.h"
#include "IWnnLanguage_SK.h"
#include "IWnnLanguage_SR.h"
#include "IWnnLanguage_MS.h"
#include "IWnnLanguage_GR.h"
#include "IWnnLanguage_HI.h"
#include "IWnnLanguage_BN.h"
#include "IWnnLanguage_NL_BE.h"
#include "IWnnLanguage_LT.h"
#include "IWnnLanguage_LV.h"
#include "IWnnLanguage_SL.h"
#include "IWnnLanguage_EN_ME.h"
#include "IWnnLanguage_EN_IN.h"
#include "IWnnLanguage_TA.h"
#include "IWnnLanguage_ET.h"

// ↓このソース以外でincludeしないこと
#include "romkantable.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define EM_SETTEXTEX (WM_USER + 97)
#define ST_DEFAULT 0
#define ST_KEEPUNDO 1
#define ST_SELECTION 2
#define ST_NEWCHARS 4

#ifndef IWNN_SAMPLE_ENV_VC2005
typedef struct _settextex {
  DWORD  flags;
  UINT   codepage;
} SETTEXTEX;
#endif /* !IWNN_SAMPLE_ENV_VC2005 */

int CIWnnSampleDlg::m_ToggleSetting = ToggleSetting_ALLON;


/////////////////////////////////////////////////////////////////////////////
// インド系文字の結合表示が出来ない為、結合後文字の置換テーブル

/* ヒンディー語用 置換テーブル */
#define LIGATULE_TABLE_LEN_HI    8
static CString ligatureTable_hi[LIGATULE_TABLE_LEN_HI][2] = {
    {_T("\u0905\u093E\u0945"), _T("\u0911")},
    {_T("\u0905\u093E"), _T("\u0906")},
    {_T("\u0905\u094A"), _T("\u0912")},
    {_T("\u0905\u094B"), _T("\u0913")},
    {_T("\u0905\u094C"), _T("\u0914")},
    {_T("\u090F\u0945"), _T("\u090D")},
    {_T("\u090F\u0946"), _T("\u090E")},
    {_T("\u090F\u0947"), _T("\u0910")}
};
/* タミル語用 置換テーブル */
#define LIGATULE_TABLE_LEN_TA    4
static CString ligatureTable_ta[LIGATULE_TABLE_LEN_TA][2] = {
    {_T("\u0BC6\u0BB3"), _T("\u0BCC")},
    {_T("\u0B92\u0BB3"), _T("\u0B94")},
    {_T("\u0BC6\u0BBE"), _T("\u0BCA")},
    {_T("\u0BC7\u0BBE"), _T("\u0BCB")}
};

/////////////////////////////////////////////////////////////////////////////
// アプリケーションのバージョン情報で使われている CAboutDlg ダイアログ

class CAboutDlg : public CDialog
{
public:
    CAboutDlg();

// ダイアログ データ
    //{{AFX_DATA(CAboutDlg)
    enum { IDD = IDD_ABOUTBOX };
    //}}AFX_DATA

    // ClassWizard は仮想関数のオーバーライドを生成します
    //{{AFX_VIRTUAL(CAboutDlg)
protected:
    virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV のサポート
    //}}AFX_VIRTUAL

// インプリメンテーション
protected:
    //{{AFX_MSG(CAboutDlg)
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
    //{{AFX_DATA_INIT(CAboutDlg)
    //}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CAboutDlg)
    //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
    //{{AFX_MSG_MAP(CAboutDlg)
        // メッセージ ハンドラがありません。
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CIWnnSampleDlg ダイアログ

CIWnnSampleDlg::CIWnnSampleDlg(CWnd* pParent /*=NULL*/)
    : CDialog(CIWnnSampleDlg::IDD, pParent)
{
    //{{AFX_DATA_INIT(CIWnnSampleDlg)
    m_Output = _T("");
    m_richedit1v = _T("");
    m_CandModeText = _T("");
    m_SoftKeyLB = _T("");
    m_SoftKeyLT = _T("");
    m_SoftKeyRB = _T("");
    m_SoftKeyRT = _T("");
    m_CandText = _T("");
    m_CNYomiText = _T("");
    m_LangText = _T("");
    //}}AFX_DATA_INIT
    // メモ: LoadIcon は Win32 の DestroyIcon のサブシーケンスを要求しません。
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

    m_YomiIndex             = 0;
    m_FixedString           = "";;
    m_SelectingString       = "";;
    m_SelectingStringLength = 0;
    m_ConvertedString       = "";;
    m_YomiFixedString       = "";;
    m_SelectingYomiLength   = 0;
    m_YomiUnspecifiedString = "";;

    m_CandText = _T("");

    m_IsShift = FALSE;
    m_IsALT = FALSE;

    m_cIWnnLanguage         = NULL;
    m_cIWnnSituationSetDlg  = NULL;
    m_cIWnnDirectInputDlg  = NULL;
}

CIWnnSampleDlg::~CIWnnSampleDlg()
{
    if (m_cIWnnLanguage != NULL) {
        // 言語保存＆言語解放処理
        wfc_save_dic_set(m_wfcClass, m_cIWnnLanguage->m_Lang, WFC_SAVE_MKDIR_OFF);
        wfc_free_dic_set(m_wfcClass, m_cIWnnLanguage->m_Lang);
        m_cIWnnLanguage->~CIWnnLanguage();

        wfc_destroy(m_wfcClass);
    }
}

void CIWnnSampleDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CIWnnSampleDlg)
    DDX_Control(pDX, IDC_BACK_FULL, m_stBitmap);
    DDX_Control(pDX, IDC_RICHEDIT_EXTRA, m_RichEditExtra);
    DDX_Control(pDX, IDC_CANDAREA, m_CandEdit);
    DDX_Control(pDX, IDC_STATICMODE, m_colCandModeText);
    DDX_Control(pDX, IDC_EDITAREA, m_richedit1);
    DDX_Text(pDX, IDC_COORDINATES, m_Output);
    DDX_Text(pDX, IDC_EDITAREA, m_richedit1v);
    DDX_Text(pDX, IDC_STATICMODE, m_CandModeText);
    DDX_Text(pDX, IDC_SOFT_LB, m_SoftKeyLB);
    DDX_Text(pDX, IDC_SOFT_LT, m_SoftKeyLT);
    DDX_Text(pDX, IDC_SOFT_RB, m_SoftKeyRB);
    DDX_Text(pDX, IDC_SOFT_RT, m_SoftKeyRT);
    DDX_Text(pDX, IDC_CANDAREA, m_CandText);
    DDX_Text(pDX, IDC_STATIC_CNYOMI, m_CNYomiText);
    DDX_Text(pDX, IDC_STATIC_LANG, m_LangText);
    //}}AFX_DATA_MAP

    // ↓手動で追加
    // DDX_Control(pDX, IDC_CANDAREA, m_CandEdit);
    // DDX_Text(pDX, IDC_CANDAREA, m_CandText);
}

BEGIN_MESSAGE_MAP(CIWnnSampleDlg, CDialog)
    //{{AFX_MSG_MAP(CIWnnSampleDlg)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_COMMAND(IDM_FILE_EXIT, OnFileExit)
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONDBLCLK()
    ON_COMMAND(IDM_SET_KEY, OnSetKey)
    ON_COMMAND(IDM_SET_FKYE, OnSetFkye)
    ON_WM_CTLCOLOR()
    ON_WM_LBUTTONUP()
    ON_COMMAND(IDM_LANG_JAPAN_F, OnLangJapanF)
    ON_COMMAND(IDM_LANG_JAPAN10, OnLangJapan10)
    ON_COMMAND(IDM_LANG_ENGLISH_F, OnLangEnglishF)
    ON_COMMAND(IDM_LANG_ENGLISH_GB_F, OnLangEnglishUKF)
    ON_COMMAND(IDM_LANG_ENGLISH_AU_F, OnLangEnglishAUF)
    ON_COMMAND(IDM_LANG_ENGLISH_ME_F, OnLangEnglishMEF)
    ON_COMMAND(IDM_LANG_ENGLISH_IN_F, OnLangEnglishINF)
    ON_COMMAND(IDM_LANG_CHINAP_10M, OnLangChinap10m)
    ON_COMMAND(IDM_LANG_CHINAP_10S, OnLangChinap10s)
    ON_COMMAND(IDM_LANG_CHINAP_F, OnLangChinapF)
    ON_COMMAND(IDM_LANG_CHINAP_HG, OnLangChinapHg)
    ON_COMMAND(IDM_LANG_CHINAP_W_F, OnLangChinapWF)
    ON_COMMAND(IDM_LANG_CHINAC_10M, OnLangChinaCode10)
    ON_COMMAND(IDM_LANG_CHINAC_F, OnLangChinaCodeFull)
    ON_COMMAND(IDM_LANG_CHINAPH_10M, OnLangChinaph10m)
    ON_COMMAND(IDM_LANG_CHINAPH_10S, OnLangChinaph10s)
    ON_COMMAND(IDM_LANG_CHINAPH_F, OnLangChinaphF)
    ON_COMMAND(IDM_LANG_CHINAB_10M, OnLangChinab10m)
    ON_COMMAND(IDM_LANG_CHINAB_10S, OnLangChinab10s)
    ON_COMMAND(IDM_LANG_CHINAB_F, OnLangChinabF)
    ON_COMMAND(IDM_LANG_CHINACG_FF, OnLangChinacgFF)
    ON_COMMAND(IDM_LANG_CHINACG_FQ, OnLangChinacgFQ)
    ON_COMMAND(IDM_LANG_CHINAYCG_FF, OnLangChinaycgFF)
    ON_COMMAND(IDM_LANG_CHINAYCG_FQ, OnLangChinaycgFQ)
    ON_COMMAND(IDM_LANG_CHINAYGDS, OnLangChinaygdS)
    ON_COMMAND(IDM_LANG_KOREA_F, OnLangKoreaF)
    ON_COMMAND(IDM_LANG_KOREA_10, OnLangKorea10)
    ON_COMMAND(IDM_LANG_KOREA_INITIAL_F, OnLangKoreaInitialF)
    ON_COMMAND(IDM_LANG_FRENCH_F, OnLangFrenchFull)
    ON_COMMAND(IDM_LANG_GERMAN_F, OnLangGermanFull)
    ON_COMMAND(IDM_LANG_ESPANOL_F, OnLangEspanolFull)
    ON_COMMAND(IDM_LANG_PORTUGUESE_F, OnLangPortugueseFull)
    ON_COMMAND(IDM_LANG_PORTUGUESE_BR_F, OnLangPortugueseBRFull)
    ON_COMMAND(IDM_LANG_ITALIAN_F, OnLangItalianFull)
    ON_COMMAND(IDM_LANG_RUSSIAN_F, OnLangRussianFull)
    ON_COMMAND(IDM_LANG_NETHERLANDIC_F, OnLangNetherlandicFull)
    ON_COMMAND(IDM_LANG_CZECH_F, OnLangCzechFull)
    ON_COMMAND(IDM_LANG_POLISH_F, OnLangPolishFull)
    ON_COMMAND(IDM_LANG_SWEDISH_F, OnLangSwedishFull)
    ON_COMMAND(IDM_LANG_NORWEGIAN_F, OnLangNorwegianFull)
    ON_COMMAND(IDM_LANG_FRENCHCANADA_F, OnLangFrenchCanadaFull)
    ON_COMMAND(IDM_LANG_CHINAJP_10M, OnLangChinajp10m)
    ON_COMMAND(IDM_LANG_CHINAJP_10S, OnLangChinajp10s)
    ON_COMMAND(IDM_LANG_CHINAJP_F, OnLangChinajpF)
    ON_COMMAND(IDM_LANG_CHINAYB_10M, OnLangChinayb10m)
    ON_COMMAND(IDM_LANG_CHINAYB_10S, OnLangChinayb10s)
    ON_COMMAND(IDM_LANG_CHINAYB_F, OnLangChinaybF)
    ON_COMMAND(IDM_LANG_CHINAYS, OnLangChinayS)
    ON_COMMAND(IDM_LANG_CHINAGDJP_F, OnLangChinagdjpF)
    ON_COMMAND(IDM_LANG_DANISH_F, OnLangDanishFull)
    ON_COMMAND(IDM_LANG_FINNISH_F, OnLangFinnishFull)
    ON_COMMAND(IDM_LANG_TURKISH_F, OnLangTurkishFull)
    ON_COMMAND(IDM_LANG_HUNGARIAN_F, OnLangHungarianFull)
    ON_COMMAND(IDM_LANG_ARABIC_F, OnLangArabicFull)
    ON_COMMAND(IDM_LANG_HEBREW_F, OnLangHebrewFull)
    ON_COMMAND(IDM_LANG_VIETNAMESE_F, OnLangVietnameseFull)
    ON_COMMAND(IDM_LANG_INDONESIAN_F, OnLangIndonesianFull)
    ON_COMMAND(IDM_LANG_THAI_F, OnLangThaiFull)
    ON_COMMAND(IDM_LANG_MEXICANSPANISH_F, OnLangMexicanSpanishFull)
    ON_COMMAND(IDM_LANG_UKRAINIAN_F, OnLangUkrainianFull)
    ON_COMMAND(IDM_LANG_ROMANIAN_F, OnLangRomanianFull)
    ON_COMMAND(IDM_LANG_BULGARIAN_F, OnLangBulgarianFull)
    ON_COMMAND(IDM_LANG_CROATIAN_F, OnLangCroatianFull)
    ON_COMMAND(IDM_LANG_SLOVAK_F, OnLangSlovakFull)
    ON_COMMAND(IDM_LANG_SERBIAN_LATIN_F, OnLangSerbianLatinFull)
    ON_COMMAND(IDM_LANG_SERBIAN_CYRILLIC_F, OnLangSerbianCyrillicFull)
    ON_COMMAND(IDM_LANG_MALAY_F, OnLangMalayFull)
    ON_COMMAND(IDM_LANG_GREEK_F, OnLangGreekFull)
    ON_COMMAND(IDM_LANG_HINDI_F, OnLangHindiFull)
    ON_COMMAND(IDM_LANG_BENGALI_INSCRIPT_F, OnLangBengaliInscriptFull)
    ON_COMMAND(IDM_LANG_BENGALI_QWERTY_F, OnLangBengaliQwertyFull)
    ON_COMMAND(IDM_LANG_FLEMISH_F, OnLangFlemishFull)
    ON_COMMAND(IDM_LANG_LITHUANIAN_F, OnLangLithuanianFull)
    ON_COMMAND(IDM_LANG_LATVIAN_F, OnLangLatvianFull)
    ON_COMMAND(IDM_LANG_SLOVENIAN_F, OnLangSlovenianFull)
    ON_COMMAND(IDM_LANG_TAMIL_F, OnLangTamilFull)
    ON_COMMAND(IDM_LANG_EESTI_F, OnLangEestiFull)

    ON_COMMAND(IDM_SETTING_FONT, OnSettingFont)
    ON_COMMAND(IDM_SETTING_TOGGLE, OnSettingToggle)
    ON_COMMAND(IDM_SETTING_SITUATION, OnSettingSituation)
    ON_COMMAND(IDM_SETTING_DIRECTINPUT, OnSettingDirectInput)
    ON_WM_CHAR()
    ON_WM_KEYUP()
    ON_WM_PARENTNOTIFY()
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CIWnnSampleDlg メッセージ ハンドラ

BOOL CIWnnSampleDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    WFC_INT16 ret = 0;

    // "バージョン情報..." メニュー項目をシステム メニューへ追加します。

    // IDM_ABOUTBOX はコマンド メニューの範囲でなければなりません。
    ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
    ASSERT(IDM_ABOUTBOX < 0xF000);

    CIWnnLanguage* pLang    = new CIWnnLanguage_JP();
    CMenu*         pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != NULL)
    {
        CString strAboutMenu;
        strAboutMenu.LoadString(IDS_ABOUTBOX);
        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }

    // このダイアログ用のアイコンを設定します。フレームワークはアプリケーションのメイン
    // ウィンドウがダイアログでない時は自動的に設定しません。
    SetIcon(m_hIcon, TRUE);            // 大きいアイコンを設定
    SetIcon(m_hIcon, FALSE);        // 小さいアイコンを設定
    
    // TODO: 特別な初期化を行う時はこの場所に追加してください。
    //始まり
    m_img.Create(IDB_BITMAP1, 48,1,RGB(255,255,255));
    m_stBitmap.SetIcon(m_img.ExtractIcon(0));
    m_CandModeText = pLang->m_CandModeText;
    m_SoftKeyLT    = pLang->m_SoftKeyLT;
    m_SoftKeyRT    = pLang->m_SoftKeyRT;
    m_SoftKeyLB    = pLang->m_SoftKeyLB;
    m_SoftKeyRB    = pLang->m_SoftKeyRB;
    m_LangText     = pLang->m_LangText;

    static CFont cFont;
    static CFont cFontCh;

    cFontCh.CreateFont(20, 10, 0, 0, FW_NORMAL, FALSE, FALSE,FALSE, 
        GB2312_CHARSET, OUT_CHARACTER_PRECIS, CLIP_CHARACTER_PRECIS, 
        DEFAULT_QUALITY,    FIXED_PITCH | FF_MODERN, _T("NSimSun") );
    m_RichEditExtra.SetFont(&cFontCh, TRUE);

    // 別の手
    CHARFORMAT cf1;
    pLang->BuildCharFormat(cf1);

    m_richedit1.SetDefaultCharFormat(cf1);
    m_richedit1.SetReadOnly();

    m_CandEdit.SetDefaultCharFormat(cf1);
    m_CandEdit.SetReadOnly();


    // m_richedit1.UpdateWindow();
    UpdateData(FALSE);

    // m_brDlg.CreateSolidBrush(RGB(0, 0, 160));

    // 動作モードを予測にて動作させる
    m_ProcessMode = IWNNS_PROMODE_PREDICTION;

    m_wfcClass = NULL;
    m_wfcClass = wfc_get_info(WFC_CHAR_TYPE_UTF16LE, WFC_INFO_OP_PARSE, NULL);
    if (m_wfcClass == NULL) {
        return FALSE;
    }

    ret = wfc_init(m_wfcClass);

    _LoadDic(pLang);

    return TRUE;  // TRUE を返すとコントロールに設定したフォーカスは失われません。
}

void CIWnnSampleDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }
    else
    {
        CDialog::OnSysCommand(nID, lParam);
    }
}

// もしダイアログボックスに最小化ボタンを追加するならば、アイコンを描画する
// コードを以下に記述する必要があります。MFC アプリケーションは document/view
// モデルを使っているので、この処理はフレームワークにより自動的に処理されます。

void CIWnnSampleDlg::OnPaint() 
{
    if (IsIconic())
    {
        CPaintDC dc(this); // 描画用のデバイス コンテキスト

        SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

        // クライアントの矩形領域内の中央
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        // アイコンを描画します。
        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialog::OnPaint();
        
    }
}

// システムは、ユーザーが最小化ウィンドウをドラッグしている間、
// カーソルを表示するためにここを呼び出します。
HCURSOR CIWnnSampleDlg::OnQueryDragIcon()
{
    return (HCURSOR) m_hIcon;
}

void CIWnnSampleDlg::OnFileExit() 
{
    OnOK();
    
}

void CIWnnSampleDlg::Bbitmap()
{   
#if 0
    m_sBitmap = "C:\\Documents and Settings\\033033008\\My Documents\\My Pictures\\sample1.bmp";
    HBITMAP hBitmap = (HBITMAP) ::LoadImage(AfxGetInstanceHandle(),m_sBitmap,IMAGE_BITMAP,0,0,
        LR_LOADFROMFILE | LR_CREATEDIBSECTION);
    //LR_LOADMAP3DCOLORS
    
    if(hBitmap)
    {
        if (m_bmpBitmap.DeleteObject())
            m_bmpBitmap.Detach();

        m_bmpBitmap.Attach(hBitmap);
    }
#endif

}

void CIWnnSampleDlg::OnMouseMove(UINT nFlags, CPoint point) 
{
    //始まり
    long EX,EY;
    EX = point.x;
    EY = point.y;

#if 0
    CDC* pDC = m_stBitmap.GetDC();
    CRect tmpRect = CRect(450, 1, 500, 50);
    if (tmpRect.PtInRect(point)) {
        CPen redPen, *oldP;
        CBrush blueBrush, *oldB;
        redPen.CreatePen( 0, 3, RGB(255, 0, 0) );
        oldP = (CPen*)pDC->SelectObject(&redPen);
        blueBrush.CreateSolidBrush(RGB(0,0,255));
        oldB = pDC->SelectObject(&blueBrush);

        pDC->FrameRect( &tmpRect, &blueBrush ); 

        pDC->SelectObject(oldB); // ブラシを元に戻します。
        pDC->SelectObject( oldP ); // ペンを元に戻します。
    } else {
        InvalidateRect(&tmpRect, TRUE);
    }
#endif

    m_Output.Format(_T("%d,%d"), point.x, point.y);
    // ↓これをすると他のeditの選択が消えちゃうって。
    // UpdateData(FALSE);

    /*m_richedit1v.Format(_T("Hello\x0d\x0aHello\x0d\x0aHello"));
    UpdateData(FALSE);*/

    //コードの終わり
    CDialog::OnMouseMove(nFlags, point);

}

// TODO
void CIWnnSampleDlg::OnLButtonDown(UINT nFlags, CPoint point) 
{
    CClientDC dc(this);
    CRect rect[2];
    GetClientRect(rect);


    m_cIWnnLanguage->OnLButtonDown(this, &m_stBitmap, nFlags, point);
}

void CIWnnSampleDlg::OnLButtonUp(UINT nFlags, CPoint point) 
{
    m_cIWnnLanguage->OnLButtonUp(nFlags, point,
                m_wfcClass,
                &m_stBitmap,
                m_IsShift,
                m_IsALT,
                m_YomiIndex,
                &m_CandEdit,
                m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiFixedString,
                m_YomiUnspecifiedString,
                m_SelectingStringLength,
                m_SelectingYomiLength,
                m_ProcessMode);

    // 以下読み部分表示処理
    _DispText();

}

void CIWnnSampleDlg::OnLButtonDblClk(UINT nFlags, CPoint point) 
{

    // だいじょうぶかなぁ
    OnLButtonDown(nFlags, point);
    
    CDialog::OnLButtonDblClk(nFlags, point);
}



void CIWnnSampleDlg::OnSetKey() 
{
#if 0
    // 10キーモード
    m_IsTenKey = TRUE;
    m_stBitmap.SetBitmap((HBITMAP)m_TenkeyBmp);
    // tenkeyBmp.DeleteObject();
    InvalidateRect(NULL, TRUE);
    // とりあえず入力画面だけupdate
    m_richedit1.UpdateWindow();
#endif /* 0 */
}

void CIWnnSampleDlg::OnSetFkye() 
{
#if 0
    // FULLキーモード
    m_IsTenKey = FALSE;
    m_stBitmap.SetBitmap((HBITMAP)m_FullkeyBmp);
    // fullkeyBmp.DeleteObject();    
    InvalidateRect(NULL, TRUE);
    // とりあえず入力画面だけupdate
    m_richedit1.UpdateWindow();
#endif /* 0 */
}



HBRUSH CIWnnSampleDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) 
{
    HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    
    // TODO: この位置で DC のアトリビュートを変更してください
    switch (pWnd->GetDlgCtrlID())
    {
    case IDC_STATICMODE:
        pDC->SetBkMode(OPAQUE);
        pDC->SetBkColor(RGB(0, 0, 160));
        pDC->SetTextColor(RGB(255, 255, 255));
        return (HBRUSH) m_brDlg;
    }
    // TODO: デフォルトのブラシが望みのものでない場合には、違うブラシを返してください
    return hbr;
    
}

void CIWnnSampleDlg::OnChar(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
    CDialog::OnChar(nChar, nRepCnt, nFlags);
}

void CIWnnSampleDlg::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
    m_Output.Format(_T("%d"), nChar);
    // ↓これをすると他のeditの選択が消えちゃうって。
    UpdateData(FALSE);

    int buttonIndex = m_cIWnnLanguage->OnKeyUp(nChar, nRepCnt, nFlags);

    if(buttonIndex != -1) {
        CPoint point(0, 0);
        OnLButtonUp(0, point);
    }
    else {
        CDialog::OnKeyUp(nChar, nRepCnt, nFlags);
    }
}

BOOL CIWnnSampleDlg::PreTranslateMessage(MSG* pMsg)
{
    if(pMsg->message == WM_KEYDOWN) {
        return TRUE;
    }

    if(m_cIWnnLanguage->PreTranslateMessage(pMsg, m_cIWnnLanguage) >= 0) {
        OnKeyUp((UINT)pMsg->wParam, 0, 0);
    }

    return CDialog::PreTranslateMessage(pMsg);
}


void CIWnnSampleDlg::_DispText()
{
    CHARFORMAT   cf1;
    CHARFORMAT   cf2;
    CString      allStr;
    CString      cand;
    int          selLen;
    int          fixedLen;
    int          allLen;
    CString      softKeyRB;
    CString      softKeyLB;

    // 表示用文字列
    allStr = m_FixedString + m_SelectingString + m_ConvertedString + m_YomiUnspecifiedString
        + m_cIWnnLanguage->m_YomiHunHunString;

    // ヒンディー語のみの処理
    if (m_cIWnnLanguage->m_LangMode == LANGID_HI) {
        int ret;
        for (int i = 0; i < LIGATULE_TABLE_LEN_HI; i++) {
            ret = allStr.Find(ligatureTable_hi[i][0]);
            if (ret >= 0) {
                allStr.Replace(ligatureTable_hi[i][0], ligatureTable_hi[i][1]);
                break;
            }
        }
    }
    // タミル語のみの処理
    if (m_cIWnnLanguage->m_LangMode == LANGID_TA) {
        int ret;
        for (int i = 0; i < LIGATULE_TABLE_LEN_TA; i++) {
            ret = allStr.Find(ligatureTable_ta[i][0]);
            if (ret >= 0) {
                allStr.Replace(ligatureTable_ta[i][0], ligatureTable_ta[i][1]);
                break;
            }
        }
    }
    
    // m_richedit1v = allStr;
    _SetUnicode(m_richedit1, allStr);

    allLen   = allStr.GetLength();
    fixedLen = m_FixedString.GetLength();
    selLen   = m_SelectingString.GetLength();

    // UpdateData(FALSE);

    // 全体装飾なし（＝アンダーバーを消す）
    cf1.cbSize = sizeof(cf1);
    cf1.dwMask = CFM_UNDERLINE;
    cf1.dwEffects = 0;
    // cf1.crTextColor = RGB(255, 0, 0);

    m_richedit1.SetSel(0, allLen);
    m_richedit1.SetSelectionCharFormat(cf1);
    m_richedit1.SetFocus();
// m_Output.Format(_T("%d"), allLen);

    // 読み部分だけアンダーバー
    if ((allLen - fixedLen) > 0) {

        cf2.cbSize = sizeof(cf2);
        // cf.dwMask = CFM_COLOR| CFM_BACKCOLOR | CFM_UNDERLINE;
        // cf.crBackColor = RGB(255, 0, 0);
        // cf.crTextColor = RGB(0, 0, 0);
        cf2.dwMask = CFM_UNDERLINE;
        cf2.dwEffects = CFE_UNDERLINE;

        m_richedit1.SetSel(fixedLen, allLen);
        m_richedit1.SetSelectionCharFormat(cf2);
    } // else do nothing

    if (selLen > 0) {
        // 候補選択部分だけ選択状態
        m_richedit1.SetSel(fixedLen, fixedLen + selLen);
    } else {
        // キャレットを末尾に
        m_richedit1.SetSel(allLen, allLen);
    }
    m_richedit1.HideSelection(FALSE, TRUE);

    // m_richedit1.UpdateWindow();

    // pre候補一覧表示 for 中single
    if (m_cIWnnLanguage->GetPreCandidateList(cand) == TRUE) {
        struct CAND_LIST *cp;
        _SetUnicode(m_RichEditExtra, cand);

        if (m_cIWnnLanguage->GetPreCandidateSelect(&cp) == TRUE) {
            // カレントだけ選択状態
            m_RichEditExtra.SetSel(cp->index, cp->index + cp->length);
            m_RichEditExtra.HideSelection(FALSE, TRUE);
        }
    }
    else {
        // 候補表示クリア
        _SetUnicode(m_RichEditExtra, "");
    }

    /* 候補リストの候補にカーソルが当たっている場合 */
    if (m_cIWnnLanguage->GetCandidateSelecting()) {
        softKeyLB = "Delete";
    } else {
        softKeyLB = "";
    }
    if(softKeyLB != m_SoftKeyLB) {
        m_SoftKeyLB = softKeyLB;
        UpdateData(FALSE);
    }

    // 候補一覧表示
    if(m_cIWnnLanguage->GetCandidateList(cand) == TRUE) {
        // ヒンディー語のみの処理
        if (m_cIWnnLanguage->m_LangMode == LANGID_HI) {
            int ret;
            for (int i = 0; i < LIGATULE_TABLE_LEN_HI; i++) {
                ret = cand.Find(ligatureTable_hi[i][0]);
                if (ret >= 0) {
                    cand.Replace(ligatureTable_hi[i][0], ligatureTable_hi[i][1]);
                    break;
                }
            }
        }
        // タミル語のみの処理
        if (m_cIWnnLanguage->m_LangMode == LANGID_TA) {
            int ret;
            for (int i = 0; i < LIGATULE_TABLE_LEN_TA; i++) {
                ret = cand.Find(ligatureTable_ta[i][0]);
                if (ret >= 0) {
                    cand.Replace(ligatureTable_ta[i][0], ligatureTable_ta[i][1]);
                    break;
                }
            }
        }

        _SetUnicode(m_CandEdit, cand);

        m_cIWnnLanguage->DecorateCandidates(m_CandEdit,
                        IWnnSituationSetDlg::m_bColoring);
    } else {
        // カーソルを先頭に
        m_CandEdit.SetSel(0, 1);
        // 候補表示クリア
        _SetUnicode(m_CandEdit, "");
    }

//    UpdateData(TRUE);
//    UpdateData(FALSE);

    // Updateが不要な、つまりDDXによる文字列更新は、ここより下に
    if (m_IsShift) {
        softKeyRB = "SHIFT";
    }
    else if (m_IsALT) {
        softKeyRB = "ALT";
    }
    else {
        softKeyRB = "";
    }

    if(softKeyRB != m_SoftKeyRB) {
        m_SoftKeyRB                      = softKeyRB;
        m_cIWnnLanguage->m_RenewModeDisp = TRUE;
    }

    // 中国・Single読み or 筆画入力表示
    if(m_cIWnnLanguage->RenewCNYomi(m_CNYomiText) == TRUE) {
        UpdateData(FALSE);
    }

    if (m_cIWnnLanguage->m_RenewModeDisp) {
        m_cIWnnLanguage->m_RenewModeDisp = FALSE;
        if (m_ProcessMode == IWNNS_PROMODE_PREDICTION) {
            /* 予測モード */
            m_CandModeText = "Prediction";
            m_SoftKeyLT = "Conversion";

        } else if (m_ProcessMode == IWNNS_PROMODE_CONVERSION) {
            /* 変換モード */
            m_CandModeText = "Conversion";
            m_SoftKeyLT = "Prediction";
        }
//        m_SoftKeyLB = m_cIWnnLanguage->m_SoftKeyLB;
        m_SoftKeyRT = m_cIWnnLanguage->m_SoftKeyRT;
        m_SoftKeyRB = m_cIWnnLanguage->m_SoftKeyRB;

        UpdateData(FALSE);
    }

    if (m_cIWnnLanguage->m_RenewAllDisp) {
        // 全画面再描画
        InvalidateRect(NULL, FALSE);
        // 入力画面update
        // m_richedit1.UpdateWindow();
        // m_CandEdit.UpdateWindow();
        // UpdateData(FALSE);
        m_cIWnnLanguage->m_RenewAllDisp = FALSE;
    } else {
        // ボタンだけ再描画
        m_cIWnnLanguage->m_ButtonDrawRect.left   -= 5;
        m_cIWnnLanguage->m_ButtonDrawRect.top    -= 5;
        m_cIWnnLanguage->m_ButtonDrawRect.right  += 10;
        m_cIWnnLanguage->m_ButtonDrawRect.bottom += 10;
        InvalidateRect(m_cIWnnLanguage->m_ButtonDrawRect, TRUE);
    }

    
    // CDialog::OnLButtonUp(nFlags, point);
}

void CIWnnSampleDlg::_SetUnicode(CRichEditCtrl& ctl, CString str)
{

    // 日本語以外のUNICODEをRichTextに表示する場合、
    // m_richedit1v = str では化けるので、下記のようにする
    // 必要がある。

    SETTEXTEX stex;
//#define ST_DEFAULT 0
//#define ST_KEEPUNDO 1
//#define ST_SELECTION 2
//#define ST_NEWCHARS 4
    stex.flags = ST_DEFAULT;
    stex.codepage = 1200;           // UNICODE
    ctl.SendMessage(EM_SETTEXTEX, (WPARAM)&stex, (LPARAM)str.GetBuffer(1));

#if 0
    CString tmpstr;
    int i;
    tmpstr = "";
    ctl.SendMessage(EM_SETTEXTEX, (WPARAM)&stex, (LPARAM)tmpstr.GetBuffer(1));

    stex.flags = ST_SELECTION;
    for (i = 0; i < str.GetLength(); i++) {
        ctl.SetSel(i, i);
        tmpstr = str.Mid(i, 1);
        ctl.SendMessage(EM_SETTEXTEX, (WPARAM)&stex, (LPARAM)tmpstr.GetBuffer(1));
    }
#endif
    str.ReleaseBuffer();
    UpdateData(TRUE);
}

BOOL CIWnnSampleDlg::_LoadDic(CIWnnLanguage* pLang)
{

    if( (m_cIWnnLanguage   != NULL)
     && (pLang->m_Lang     == m_cIWnnLanguage->m_Lang)
     && (pLang->m_LangText == m_cIWnnLanguage->m_LangText)) {
        return FALSE;
    }

    // 念のため
    if(m_cIWnnLanguage != NULL) {
        m_cIWnnLanguage->FixString(m_wfcClass,
                        m_FixedString,
                        m_SelectingString,
                        m_ConvertedString,
                        m_YomiFixedString,
                        m_YomiUnspecifiedString,
                        m_SelectingYomiLength,
                        m_ProcessMode);

        m_SelectingYomiLength = 0;

        // 言語保存＆言語解放処理
        wfc_save_dic_set(m_wfcClass, m_cIWnnLanguage->m_Lang, WFC_SAVE_MKDIR_OFF);
        wfc_free_dic_set(m_wfcClass, m_cIWnnLanguage->m_Lang);

        delete m_cIWnnLanguage;
    }

    m_cIWnnLanguage = pLang;
    m_cIWnnLanguage->SetBitmap(m_IsShift, m_IsALT, &m_stBitmap);


    CHARFORMAT cf1;

    m_cIWnnLanguage->LoadDic(m_wfcClass, cf1);

    m_richedit1.SetDefaultCharFormat(cf1);
    m_CandEdit.SetDefaultCharFormat(cf1);

    // テキスト領域も含む再描画
    // InvalidateRect(NULL, FALSE);
    // とりあえず入力画面だけupdate
    // m_richedit1.UpdateWindow();
    m_cIWnnLanguage->m_RenewAllDisp  = TRUE;
    _DispText();

    return TRUE;
}

void CIWnnSampleDlg::OnLangJapan10() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_JP_ten();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangJapanF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_JP();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangEnglishF() 
{
    CDirector_US    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_EN(director);


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangEnglishUKF() 
{
    CDirector_GB    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_EN(director);


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangEnglishAUF() 
{
    CDirector_AU    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_EN(director);


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangEnglishMEF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_EN_ME();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangEnglishINF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_EN_IN();
    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinap10m() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_CN_M_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinap10s() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_CN_S_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinapF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_CN();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinapHg() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_CN_Stroke_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinapWF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_CN_Wubi();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaph10m() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TW_M_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaph10s() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TW_S_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaphF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TW();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinab10m() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TWB_M_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinab10s() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TWB_S_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinabF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TWB();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinacgFF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TWCG();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinacgFQ() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TWCG_FQ();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaygdS() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_GD_Stroke_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaycgFF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HKCG();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaycgFQ() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HKCG_FQ();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangKoreaF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_KO();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangKorea10()
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_KO_ten();


    m_LangText = pLang->m_LangText;
    m_SoftKeyRT = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if (_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangKoreaInitialF()
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_KO_INITIAL();


    m_LangText = pLang->m_LangText;
    m_SoftKeyRT = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if (_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaCode10() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_CN_Code_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaCodeFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_CN_Code();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangFrenchFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_FR();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangGermanFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_DE();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangEspanolFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_ES();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangPortugueseFull() 
{
    CDirector_PT    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_PT(director);


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangPortugueseBRFull() 
{
    CDirector_BR    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_PT(director);


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangItalianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_IT();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangRussianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_RU();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangNetherlandicFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_NL();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangCzechFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_CS();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangPolishFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_PL();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangSwedishFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_SV();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangNorwegianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_NO();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangFrenchCanadaFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_FR_CA();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinagdjpF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_GD();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinajp10m() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HK_M_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinajp10s() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HK_S_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinajpF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HK();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinayS() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HK_Stroke_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinayb10m() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HKB_M_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinayb10s() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HKB_S_ten();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangChinaybF() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HKB();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangDanishFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_DA();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangFinnishFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_FI();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangTurkishFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TR();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangHungarianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HU();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if ( (pLang->IsOpeningSentence(m_FixedString,
                                   m_SelectingString,
                                   m_ConvertedString,
                                   m_YomiUnspecifiedString) == TRUE)
                                   && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if (_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangArabicFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_AR();

    m_LangText  = pLang->m_LangText;
    m_SoftKeyRT = pLang->m_SoftKeyRT;
    m_IsShift   = FALSE;
    m_IsALT     = FALSE;

    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangHebrewFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HE();

    m_LangText  = pLang->m_LangText;
    m_SoftKeyRT = pLang->m_SoftKeyRT;
    m_IsShift   = FALSE;
    m_IsALT     = FALSE;

    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangVietnameseFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_VI();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if ( (pLang->IsOpeningSentence(m_FixedString,
                                   m_SelectingString,
                                   m_ConvertedString,
                                   m_YomiUnspecifiedString) == TRUE)
                                   && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if (_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangIndonesianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_ID();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if ( (pLang->IsOpeningSentence(m_FixedString,
                                   m_SelectingString,
                                   m_ConvertedString,
                                   m_YomiUnspecifiedString) == TRUE)
                                   && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if (_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangThaiFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TH();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    m_IsShift   = FALSE;
    m_IsALT     = FALSE;

    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangMexicanSpanishFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_ES_MX();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangUkrainianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_UK();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangRomanianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_RO();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangBulgarianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_BG();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangCroatianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HR();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangSlovakFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_SK();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangSerbianLatinFull() 
{
    CDirector_latin    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_SR(director);


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangSerbianCyrillicFull() 
{
    CDirector_cyrillic    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_SR(director);


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangMalayFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_MS();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangGreekFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_GR();


    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangHindiFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_HI();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    m_IsShift   = FALSE;
    m_IsALT     = FALSE;

    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangBengaliInscriptFull() 
{
    CDirector_inscript    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_BN(director);

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    m_IsShift   = FALSE;
    m_IsALT     = FALSE;

    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangBengaliQwertyFull() 
{
    CDirector_qwerty    director;
    CIWnnLanguage*  pLang = new CIWnnLanguage_BN(director);

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    m_IsShift   = FALSE;
    m_IsALT     = FALSE;

    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangFlemishFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_NL_BE();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}


void CIWnnSampleDlg::OnLangLatvianFull()
{
    CIWnnLanguage* pLang = new CIWnnLanguage_LV();
    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangLithuanianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_LT();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangSlovenianFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_SL();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangTamilFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_TA();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = FALSE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnLangEestiFull() 
{
    CIWnnLanguage*  pLang = new CIWnnLanguage_ET();

    m_LangText    = pLang->m_LangText;
    m_SoftKeyRT   = pLang->m_SoftKeyRT;
    if( (pLang->IsOpeningSentence(m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiUnspecifiedString) == TRUE)
     && (m_ProcessMode == IWNNS_PROMODE_PREDICTION)) {
        /*
         * 文字が未入力の場合、Shift ONで開始
         */
        m_IsShift   = TRUE;
        m_IsALT     = FALSE;
    }
    UpdateData(FALSE);
    if(_LoadDic(pLang) == FALSE) {
        delete pLang;
    }
}

void CIWnnSampleDlg::OnSettingFont() 
{
    // TODO: この位置にコマンド ハンドラ用のコードを追加してください
    CFontSet dlg;

    dlg.m_LangMode = m_cIWnnLanguage->m_LangMode;
    strcpy(dlg.m_szFontJP, CIWnnLanguage_JP::m_szFont);
    strcpy(dlg.m_szFontEN, CIWnnLanguage_EN::m_szFont);
    strcpy(dlg.m_szFontCN, CIWnnLanguage_CN::m_szFont);
    strcpy(dlg.m_szFontTW, CIWnnLanguage_TW::m_szFont);
    strcpy(dlg.m_szFontKO, CIWnnLanguage_KO::m_szFont);
    strcpy(dlg.m_szFontFR, CIWnnLanguage_FR::m_szFont);    /* フランス語 */
    strcpy(dlg.m_szFontDE, CIWnnLanguage_DE::m_szFont);    /* ドイツ語 */
    strcpy(dlg.m_szFontES, CIWnnLanguage_ES::m_szFont);    /* スペイン語 */
    strcpy(dlg.m_szFontPT, CIWnnLanguage_PT::m_szFont);    /* ポルトガル語 */
    strcpy(dlg.m_szFontIT, CIWnnLanguage_IT::m_szFont);    /* イタリア語 */
    strcpy(dlg.m_szFontRU, CIWnnLanguage_RU::m_szFont);    /* ロシア語 */
    strcpy(dlg.m_szFontNL, CIWnnLanguage_NL::m_szFont);    /* オランダ語 */
    strcpy(dlg.m_szFontCS, CIWnnLanguage_CS::m_szFont);    /* チェコ語 */
    strcpy(dlg.m_szFontPL, CIWnnLanguage_PL::m_szFont);    /* ポーランド語 */
    strcpy(dlg.m_szFontSV, CIWnnLanguage_SV::m_szFont);    /* スウェーデン語 */
    strcpy(dlg.m_szFontNO, CIWnnLanguage_NO::m_szFont);    /* ノルウェー語 */
    strcpy(dlg.m_szFontFR_CA, CIWnnLanguage_FR_CA::m_szFont);    /* カナダフランス語(ケベック語) */
    strcpy(dlg.m_szFontGD, CIWnnLanguage_GD::m_szFont);    /* 広東語(簡体字) */
    strcpy(dlg.m_szFontHK, CIWnnLanguage_HK::m_szFont);    /* 広東語(繁体字) */
    strcpy(dlg.m_szFontDA, CIWnnLanguage_DA::m_szFont);    /* デンマーク語 */
    strcpy(dlg.m_szFontFI, CIWnnLanguage_FI::m_szFont);    /* フィンランド語 */
    strcpy(dlg.m_szFontTR, CIWnnLanguage_TR::m_szFont);    /* トルコ語 */
    strcpy(dlg.m_szFontHU, CIWnnLanguage_HU::m_szFont);    /* ハンガリー語 */
    strcpy(dlg.m_szFontAR, CIWnnLanguage_AR::m_szFont);    /* アラビア語 */
    strcpy(dlg.m_szFontHE, CIWnnLanguage_HE::m_szFont);    /* ヘブライ語 */
    strcpy(dlg.m_szFontVI, CIWnnLanguage_VI::m_szFont);    /* ベトナム語 */
    strcpy(dlg.m_szFontID, CIWnnLanguage_ID::m_szFont);    /* インドネシア語 */
    strcpy(dlg.m_szFontTH, CIWnnLanguage_TH::m_szFont);    /* タイ語 */
    strcpy(dlg.m_szFontES_MX, CIWnnLanguage_ES_MX::m_szFont); /* メキシコスペイン語 */
    strcpy(dlg.m_szFontUK, CIWnnLanguage_UK::m_szFont);    /* ウクライナ語 */
    strcpy(dlg.m_szFontRO, CIWnnLanguage_RO::m_szFont);    /* ルーマニア語 */
    strcpy(dlg.m_szFontBG, CIWnnLanguage_BG::m_szFont);    /* ブルガリア語 */
    strcpy(dlg.m_szFontHR, CIWnnLanguage_HR::m_szFont);    /* クロアチア語 */
    strcpy(dlg.m_szFontSK, CIWnnLanguage_SK::m_szFont);    /* スロバキア語 */
    strcpy(dlg.m_szFontSR, CIWnnLanguage_SR::m_szFont);    /* セルビア  語 */
    strcpy(dlg.m_szFontMS, CIWnnLanguage_MS::m_szFont);    /* マレー    語 */
    strcpy(dlg.m_szFontGR, CIWnnLanguage_GR::m_szFont);    /* ギリシャ  語 */
    strcpy(dlg.m_szFontHI, CIWnnLanguage_HI::m_szFont);    /* ヒンディー語 */
    strcpy(dlg.m_szFontBN, CIWnnLanguage_BN::m_szFont);    /* ベンガル  語 */
    strcpy(dlg.m_szFontNL_BE, CIWnnLanguage_NL_BE::m_szFont);    /* フラマン語 */
    strcpy(dlg.m_szFontLT, CIWnnLanguage_LT::m_szFont);    /* リトアニア語 */
    strcpy(dlg.m_szFontLV, CIWnnLanguage_LV::m_szFont);    /* ラトビア語   */
    strcpy(dlg.m_szFontSL, CIWnnLanguage_SL::m_szFont);    /* スロベニア語 */
    strcpy(dlg.m_szFontEN, CIWnnLanguage_EN_ME::m_szFont); /* 中東英語     */
    strcpy(dlg.m_szFontEN_IN, CIWnnLanguage_EN_IN::m_szFont); /* インド英語     */
    strcpy(dlg.m_szFontTA, CIWnnLanguage_TA::m_szFont); /* タミル語     */
    strcpy(dlg.m_szFontET, CIWnnLanguage_ET::m_szFont); /* エストニア語     */

    // OK ボタンが押された場合は、各言語のフォント名を更新し、
    // 入力フィールドおよび候補フィールドのフォントを、
    // 現在の入力言語用に応じて変更する
    if (dlg.DoModal() == IDOK) {
        strcpy(CIWnnLanguage_JP::m_szFont, dlg.m_szFontJP);
        strcpy(CIWnnLanguage_EN::m_szFont, dlg.m_szFontEN);
        strcpy(CIWnnLanguage_CN::m_szFont, dlg.m_szFontCN);
        strcpy(CIWnnLanguage_TW::m_szFont, dlg.m_szFontTW);
        strcpy(CIWnnLanguage_KO::m_szFont, dlg.m_szFontKO);
        strcpy(CIWnnLanguage_FR::m_szFont, dlg.m_szFontFR);    /* フランス語 */
        strcpy(CIWnnLanguage_DE::m_szFont, dlg.m_szFontDE);    /* ドイツ語 */
        strcpy(CIWnnLanguage_ES::m_szFont, dlg.m_szFontES);    /* スペイン語 */
        strcpy(CIWnnLanguage_PT::m_szFont, dlg.m_szFontPT);    /* ポルトガル語 */
        strcpy(CIWnnLanguage_IT::m_szFont, dlg.m_szFontIT);    /* イタリア語 */
        strcpy(CIWnnLanguage_RU::m_szFont, dlg.m_szFontRU);    /* ロシア語 */
        strcpy(CIWnnLanguage_NL::m_szFont, dlg.m_szFontNL);    /* オランダ語 */
        strcpy(CIWnnLanguage_CS::m_szFont, dlg.m_szFontCS);    /* チェコ語 */
        strcpy(CIWnnLanguage_PL::m_szFont, dlg.m_szFontPL);    /* ポーランド語 */
        strcpy(CIWnnLanguage_SV::m_szFont, dlg.m_szFontSV);    /* スウェーデン語 */
        strcpy(CIWnnLanguage_NO::m_szFont, dlg.m_szFontNO);    /* ノルウェー語 */
        strcpy(CIWnnLanguage_FR_CA::m_szFont, dlg.m_szFontFR_CA);    /* カナダフランス語(ケベック語) */
        strcpy(CIWnnLanguage_GD::m_szFont, dlg.m_szFontGD);    /* 広東語(簡体字) */
        strcpy(CIWnnLanguage_HK::m_szFont, dlg.m_szFontHK);    /* 広東語(繁体字) */
        strcpy(CIWnnLanguage_DA::m_szFont, dlg.m_szFontDA);    /* デンマーク語 */
        strcpy(CIWnnLanguage_FI::m_szFont, dlg.m_szFontFI);    /* フィンランド語 */
        strcpy(CIWnnLanguage_TR::m_szFont, dlg.m_szFontTR);    /* トルコ語 */
        strcpy(CIWnnLanguage_HU::m_szFont, dlg.m_szFontHU);    /* ハンガリー語 */
        strcpy(CIWnnLanguage_AR::m_szFont, dlg.m_szFontAR);    /* アラビア語 */
        strcpy(CIWnnLanguage_HE::m_szFont, dlg.m_szFontHE);    /* ヘブライ語 */
        strcpy(CIWnnLanguage_VI::m_szFont, dlg.m_szFontVI);    /* ベトナム語 */
        strcpy(CIWnnLanguage_ID::m_szFont, dlg.m_szFontID);    /* インドネシア語 */
        strcpy(CIWnnLanguage_TH::m_szFont, dlg.m_szFontTH);    /* タイ語 */
        strcpy(CIWnnLanguage_ES_MX::m_szFont, dlg.m_szFontES_MX);    /* メキシコスペイン語 */
        strcpy(CIWnnLanguage_UK::m_szFont, dlg.m_szFontUK);    /* ウクライナ語 */
        strcpy(CIWnnLanguage_RO::m_szFont, dlg.m_szFontRO);    /* ルーマニア語 */
        strcpy(CIWnnLanguage_BG::m_szFont, dlg.m_szFontBG);    /* ブルガリア語 */
        strcpy(CIWnnLanguage_HR::m_szFont, dlg.m_szFontHR);    /* クロアチア語 */
        strcpy(CIWnnLanguage_SK::m_szFont, dlg.m_szFontSK);    /* スロバキア語 */
        strcpy(CIWnnLanguage_SR::m_szFont, dlg.m_szFontSR);    /* セルビア語   */
        strcpy(CIWnnLanguage_MS::m_szFont, dlg.m_szFontMS);    /* マレー語     */
        strcpy(CIWnnLanguage_GR::m_szFont, dlg.m_szFontGR);    /* ギリシャ語   */
        strcpy(CIWnnLanguage_HI::m_szFont, dlg.m_szFontHI);    /* ヒンディー語 */
        strcpy(CIWnnLanguage_BN::m_szFont, dlg.m_szFontBN);    /* ベンガル語   */
        strcpy(CIWnnLanguage_NL_BE::m_szFont, dlg.m_szFontNL_BE);    /* フラマン語 */
        strcpy(CIWnnLanguage_LT::m_szFont, dlg.m_szFontLT);    /* リトアニア語 */
        strcpy(CIWnnLanguage_LV::m_szFont, dlg.m_szFontLV);    /* ラトビア語   */
        strcpy(CIWnnLanguage_SL::m_szFont, dlg.m_szFontSL);    /* スロベニア語 */
        strcpy(CIWnnLanguage_EN_ME::m_szFont, dlg.m_szFontEN); /* 中東英語     */
        strcpy(CIWnnLanguage_EN_IN::m_szFont, dlg.m_szFontEN_IN); /* インド英語     */
        strcpy(CIWnnLanguage_TA::m_szFont, dlg.m_szFontTA); /* タミル語     */
        strcpy(CIWnnLanguage_ET::m_szFont, dlg.m_szFontET); /* エストニア語     */

        CHARFORMAT cf1;
        m_cIWnnLanguage->BuildCharFormat(cf1);

        m_richedit1.SetDefaultCharFormat(cf1);
        m_CandEdit.SetDefaultCharFormat(cf1);
    }

}

void CIWnnSampleDlg::OnSettingToggle() 
{
    IWnnToggleSetDlg   dlg(this);

    if (dlg.DoModal() == IDOK) {
    }
}

void CIWnnSampleDlg::OnSettingSituation() 
{
    if(m_cIWnnSituationSetDlg == NULL) {
        m_cIWnnSituationSetDlg = new IWnnSituationSetDlg(this);
        m_cIWnnSituationSetDlg->Create(this);
    }
    else {
        m_cIWnnSituationSetDlg->BringWindowToTop();
    }
}


void CIWnnSampleDlg::OnParentNotify(UINT message, LPARAM lParam) 
{
    if( (lParam == IDD_SITUATION_SET)
     && (m_cIWnnSituationSetDlg != NULL)) {
        if(message == WM_DESTROY) {
            delete m_cIWnnSituationSetDlg;
            m_cIWnnSituationSetDlg = NULL;
        }
    }
    CDialog::OnParentNotify(message, lParam);

}

void CIWnnSampleDlg::OnSettingDirectInput() 
{
    IWnnDirectInputDlg   dlg(this);

    if (dlg.DoModal() == IDOK) {
    }
}


void CIWnnSampleDlg::SetDirectInput(CString str)
{
    /* 直接入力文字列を読み入力文字列に設定 */
    m_YomiFixedString = str;
    m_YomiUnspecifiedString = "";

    /* デモエリアに未確定文字列として表示＋予測候補取得 */
    m_cIWnnLanguage->SetDirectInput(m_wfcClass,
                &m_stBitmap,
                m_IsShift,
                m_IsALT,
                m_YomiIndex,
                &m_CandEdit,
                m_FixedString,
                m_SelectingString,
                m_ConvertedString,
                m_YomiFixedString,
                m_YomiUnspecifiedString,
                m_SelectingStringLength,
                m_SelectingYomiLength,
                m_ProcessMode);

    // 以下読み部分表示処理
    _DispText();
    str.ReleaseBuffer();
    UpdateData(TRUE);

}
