// FontSet.cpp : インプリメンテーション ファイル
//

#include "stdafx.h"
#include "IWnnSample.h"
#include "FontSet.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CFontSet ダイアログ


CFontSet::CFontSet(CWnd* pParent /*=NULL*/)
    : CDialog(CFontSet::IDD, pParent)
{
    //{{AFX_DATA_INIT(CFontSet)
        // メモ - ClassWizard はこの位置にマッピング用のマクロを追加または削除します。
    //}}AFX_DATA_INIT
}


void CFontSet::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    //{{AFX_DATA_MAP(CFontSet)
    DDX_Control(pDX, IDC_LIST_FONTS, m_lst_Fonts);
    DDX_Control(pDX, IDC_CMB_SELECT_LANG, m_cmb_SelectLang);
    //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CFontSet, CDialog)
    //{{AFX_MSG_MAP(CFontSet)
    ON_LBN_SELCHANGE(IDC_LIST_FONTS, OnSelchangeListFonts)
    ON_CBN_SELCHANGE(IDC_CMB_SELECT_LANG, OnSelchangeCmbSelectLang)
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CFontSet メッセージ ハンドラ

BOOL CFontSet::OnInitDialog() 
{
    CDialog::OnInitDialog();
    
    // TODO: この位置に初期化の補足処理を追加してください
    m_cmb_SelectLang.SetCurSel(m_LangMode);    // 起動直後は先頭を選択
    m_cmb_SelectLang.GetLBText(m_LangMode, m_csLangName);

    LOGFONT lf;
    memset(&lf, 0, sizeof(LOGFONT));

    if (m_LangMode == LANGID_JP)             /* 日本語                       */
        lf.lfCharSet = SHIFTJIS_CHARSET;
    else if (m_LangMode == LANGID_EN)        /* 英語                         */
        lf.lfCharSet = VIETNAMESE_CHARSET;
    else if (m_LangMode == LANGID_CN)        /* 中国語(簡体字)               */
        lf.lfCharSet = GB2312_CHARSET;
    else if (m_LangMode == LANGID_TW)        /* 中国語(繁体字)               */
        lf.lfCharSet = CHINESEBIG5_CHARSET;
    else if (m_LangMode == LANGID_KO)        /* 韓国語                       */
        lf.lfCharSet = HANGEUL_CHARSET;
    else if (m_LangMode == LANGID_FR)        /* フランス語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_DE)        /* ドイツ語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_ES)        /* スペイン語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_PT)        /* ポルトガル語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_IT)        /* イタリア語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_RU)        /* ロシア語                     */
        lf.lfCharSet = RUSSIAN_CHARSET;
    else if (m_LangMode == LANGID_NL)        /* オランダ語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_CS)        /* チェコ語                     */
        lf.lfCharSet = EASTEUROPE_CHARSET;
    else if (m_LangMode == LANGID_PL)        /* ポーランド語                 */
        lf.lfCharSet = EASTEUROPE_CHARSET;
    else if (m_LangMode == LANGID_SV)        /* スウェーデン語               */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_NO)        /* ノルウェー語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_FR_CA)     /* カナダフランス語(ケベック語) */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_GD)        /* 広東語(簡体字)               */
        lf.lfCharSet = GB2312_CHARSET;
    else if (m_LangMode == LANGID_HK)        /* 広東語(繁体字)               */
        lf.lfCharSet = CHINESEBIG5_CHARSET;
    else if (m_LangMode == LANGID_DA)        /* デンマーク語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_FI)        /* フィンランド語               */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_TR)        /* トルコ語                     */
        lf.lfCharSet = TURKISH_CHARSET;
    else if (m_LangMode == LANGID_HU)        /* ハンガリー語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_AR)        /* アラビア語                   */
        lf.lfCharSet = ARABIC_CHARSET;
    else if (m_LangMode == LANGID_HE)        /* ヘブライ語                   */
        lf.lfCharSet = HEBREW_CHARSET;
    else if (m_LangMode == LANGID_VI)        /* ベトナム語                   */
        lf.lfCharSet = VIETNAMESE_CHARSET;
    else if (m_LangMode == LANGID_ID)        /* インドネシア語               */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_TH)        /* タイ語                       */
        lf.lfCharSet = THAI_CHARSET;
    else if (m_LangMode == LANGID_ES_MX)     /* メキシコスペイン語           */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_UK)        /* ウクライナ語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_RO)        /* ルーマニア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_BG)        /* ブルガリア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_HR)        /* クロアチア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_SK)        /* スロバキア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_SR)        /* セルビア語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_MS)        /* マレー語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_GR)        /* ギリシャ語                   */
        lf.lfCharSet = GREEK_CHARSET;
    else if (m_LangMode == LANGID_HI)        /* ヒンディー語                 */
        lf.lfCharSet = DEFAULT_CHARSET;
    else if (m_LangMode == LANGID_BN)        /* ベンガル語                   */
        lf.lfCharSet = DEFAULT_CHARSET;
    else if (m_LangMode == LANGID_NL_BE)     /* フラマン語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_LT)        /* リトアニア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_LV)        /* ラトビア語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_SL)        /* スロベニア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_EN_ME)     /* 中東英語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_EN_IN)     /* インド英語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_TA)        /* タミル語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_ET)        /* エストニア語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else
        lf.lfCharSet = SHIFTJIS_CHARSET;

    m_lst_Fonts.ResetContent();
    CDC *cdc = m_lst_Fonts.GetWindowDC();
    if (cdc) {
        HDC hDC = cdc->m_hDC;
        ::EnumFontFamiliesEx(hDC, &lf, (FONTENUMPROC)EnumFamEx, (LPARAM)this, NULL);
        m_lst_Fonts.ReleaseDC(cdc);
    }

    CString csFontName;
    if (m_LangMode == LANGID_JP)             /* 日本語                       */
        csFontName = m_szFontJP;
    else if (m_LangMode == LANGID_EN)        /* 英語                         */
        csFontName = m_szFontEN;
    else if (m_LangMode == LANGID_CN)        /* 中国語(簡体字)               */
        csFontName = m_szFontCN;
    else if (m_LangMode == LANGID_TW)        /* 中国語(繁体字)               */
        csFontName = m_szFontTW;
    else if (m_LangMode == LANGID_KO)        /* 韓国語                       */
        csFontName = m_szFontKO;
    else if (m_LangMode == LANGID_FR)        /* フランス語                   */
        csFontName = m_szFontFR;
    else if (m_LangMode == LANGID_DE)        /* ドイツ語                     */
        csFontName = m_szFontDE;
    else if (m_LangMode == LANGID_ES)        /* スペイン語                   */
        csFontName = m_szFontES;
    else if (m_LangMode == LANGID_PT)        /* ポルトガル語                 */
        csFontName = m_szFontPT;
    else if (m_LangMode == LANGID_IT)        /* イタリア語                   */
        csFontName = m_szFontIT;
    else if (m_LangMode == LANGID_RU)        /* ロシア語                     */
        csFontName = m_szFontRU;
    else if (m_LangMode == LANGID_NL)        /* オランダ語                   */
        csFontName = m_szFontNL;
    else if (m_LangMode == LANGID_CS)        /* チェコ語                     */
        csFontName = m_szFontCS;
    else if (m_LangMode == LANGID_PL)        /* ポーランド語                 */
        csFontName = m_szFontPL;
    else if (m_LangMode == LANGID_SV)        /* スウェーデン語               */
        csFontName = m_szFontSV;
    else if (m_LangMode == LANGID_NO)        /* ノルウェー語                 */
        csFontName = m_szFontNO;
    else if (m_LangMode == LANGID_FR_CA)     /* カナダフランス語(ケベック語) */
        csFontName = m_szFontFR_CA;
    else if (m_LangMode == LANGID_GD)        /* 広東語(簡体字)               */
        csFontName = m_szFontGD;
    else if (m_LangMode == LANGID_HK)        /* 広東語(繁体字)               */
        csFontName = m_szFontHK;
    else if (m_LangMode == LANGID_DA)        /* デンマーク語                 */
        csFontName = m_szFontDA;
    else if (m_LangMode == LANGID_FI)        /* フィンランド語               */
        csFontName = m_szFontFI;
    else if (m_LangMode == LANGID_TR)        /* トルコ語                     */
        csFontName = m_szFontTR;
    else if (m_LangMode == LANGID_HU)        /* ハンガリー語                 */
        csFontName = m_szFontHU;
    else if (m_LangMode == LANGID_AR)        /* アラビア語                   */
        csFontName = m_szFontAR;
    else if (m_LangMode == LANGID_HE)        /* ヘブライ語                   */
        csFontName = m_szFontHE;
    else if (m_LangMode == LANGID_VI)        /* ベトナム語                   */
        csFontName = m_szFontVI;
    else if (m_LangMode == LANGID_ID)        /* インドネシア語               */
        csFontName = m_szFontID;
    else if (m_LangMode == LANGID_TH)        /* タイ語                       */
        csFontName = m_szFontTH;
    else if (m_LangMode == LANGID_ES_MX)     /* メキシコスペイン語           */
        csFontName = m_szFontES_MX;
    else if (m_LangMode == LANGID_UK)        /* ウクライナ語                 */
        csFontName = m_szFontUK;
    else if (m_LangMode == LANGID_RO)        /* ルーマニア語                 */
        csFontName = m_szFontRO;
    else if (m_LangMode == LANGID_BG)        /* ブルガリア語                 */
        csFontName = m_szFontBG;
    else if (m_LangMode == LANGID_HR)        /* クロアチア語                 */
        csFontName = m_szFontHR;
    else if (m_LangMode == LANGID_SK)        /* スロバキア語                 */
        csFontName = m_szFontSK;
    else if (m_LangMode == LANGID_SR)        /* セルビア語                   */
        csFontName = m_szFontSR;
    else if (m_LangMode == LANGID_MS)        /* マレー語                     */
        csFontName = m_szFontMS;
    else if (m_LangMode == LANGID_GR)        /* ギリシャ語                   */
        csFontName = m_szFontGR;
    else if (m_LangMode == LANGID_HI)        /* ヒンディー語                 */
        csFontName = m_szFontHI;
    else if (m_LangMode == LANGID_BN)        /* ベンガル語                   */
        csFontName = m_szFontBN;
    else if (m_LangMode == LANGID_NL_BE)     /* フラマン語                   */
        csFontName = m_szFontNL_BE;
    else if (m_LangMode == LANGID_LT)        /* リトアニア語                 */
        csFontName = m_szFontLT;
    else if (m_LangMode == LANGID_LV)        /* ラトビア語                   */
        csFontName = m_szFontLV;
    else if (m_LangMode == LANGID_SL)        /* スロベニア語                 */
        csFontName = m_szFontSL;
    else if (m_LangMode == LANGID_EN_ME)     /* 中東英語                     */
        csFontName = m_szFontEN;
    else if (m_LangMode == LANGID_EN_IN)     /* インド英語                   */
        csFontName = m_szFontEN;
    else if (m_LangMode == LANGID_TA)        /* タミル語                     */
        csFontName = m_szFontTA;
    else if (m_LangMode == LANGID_ET)        /* エストニア語                 */
        csFontName = m_szFontET;
    else
        csFontName = m_szFontJP;

    m_lst_Fonts.SelectString(-1, csFontName);

    return TRUE;  // コントロールにフォーカスを設定しないとき、戻り値は TRUE となります
                  // 例外: OCX プロパティ ページの戻り値は FALSE となります
}

//フォント取得用のコールバック
BOOL CALLBACK AFX_EXPORT CFontSet::EnumFamEx(ENUMLOGFONTEX* pelf, NEWTEXTMETRICEX* /*lpntm*/, int FontType, LPVOID pThis)
{
    if (FontType & RASTER_FONTTYPE)
        return 1;
    DWORD dwData = (FontType & TRUETYPE_FONTTYPE) ? TRUETYPE_FONTTYPE : 0;
    AddDataFont((ENUMLOGFONT*)pelf, pThis);
    return 1;
}

void CFontSet::AddDataFont(ENUMLOGFONT* pelf, LPVOID pThis)
{
    LOGFONT& lf = pelf->elfLogFont;

    if ((GetSystemMetrics(SM_DBCSENABLED)) && (lf.lfFaceName[0] == '@'))
        return;
    ((CFontSet *)pThis)->m_lst_Fonts.InsertString(-1, lf.lfFaceName);
}

void CFontSet::OnOK() 
{
    // TODO: この位置にその他の検証用のコードを追加してください
    SetFontName();

    CDialog::OnOK();
}

void CFontSet::SetFontName()
{
    CString csFontName;
    int len = 0;
    int nPos = m_lst_Fonts.GetCurSel();

    m_lst_Fonts.GetText(nPos, csFontName);
    if (m_LangMode == LANGID_JP) {
    /* 日本語 */
        len = WideCharToMultiByte(932, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontJP, FONTNAMELEN, NULL, NULL);
        m_szFontJP[len] = '\0';
    }
    else if (m_LangMode == LANGID_EN) {
    /* 英語 */
        len = WideCharToMultiByte(CP_ACP, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontEN, FONTNAMELEN, NULL, NULL);
        m_szFontEN[len] = '\0';
    }
    else if (m_LangMode == LANGID_CN) {
    /* 中国語(簡体字) */
        len = WideCharToMultiByte(936, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontCN, FONTNAMELEN, NULL, NULL);
        m_szFontCN[len] = '\0';
    }
    else if (m_LangMode == LANGID_TW) {
    /* 中国語(繁体字) */
        len = WideCharToMultiByte(950, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontTW, FONTNAMELEN, NULL, NULL);
        m_szFontTW[len] = '\0';
    }
    else if (m_LangMode == LANGID_KO) {
    /* 韓国語 */
        len = WideCharToMultiByte(949, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontKO, FONTNAMELEN, NULL, NULL);
        m_szFontKO[len] = '\0';
    }
    else if (m_LangMode == LANGID_FR) {
    /* フランス語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontFR, FONTNAMELEN, NULL, NULL);
        m_szFontFR[len] = '\0';
    }
    else if (m_LangMode == LANGID_DE) {
    /* ドイツ語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontDE, FONTNAMELEN, NULL, NULL);
        m_szFontDE[len] = '\0';
    }
    else if (m_LangMode == LANGID_ES) {
    /* スペイン語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontES, FONTNAMELEN, NULL, NULL);
        m_szFontES[len] = '\0';
    }
    else if (m_LangMode == LANGID_PT) {
    /* ポルトガル語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontPT, FONTNAMELEN, NULL, NULL);
        m_szFontPT[len] = '\0';
    }
    else if (m_LangMode == LANGID_IT) {
    /* イタリア語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontIT, FONTNAMELEN, NULL, NULL);
        m_szFontIT[len] = '\0';
    }
    else if (m_LangMode == LANGID_RU) {
    /* ロシア語 */
        len = WideCharToMultiByte(1251, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontRU, FONTNAMELEN, NULL, NULL);
        m_szFontRU[len] = '\0';
    }
    else if (m_LangMode == LANGID_NL) {
    /* オランダ語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontNL, FONTNAMELEN, NULL, NULL);
        m_szFontNL[len] = '\0';
    }
    else if (m_LangMode == LANGID_CS) {
    /* チェコ語 */
        len = WideCharToMultiByte(1250, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontCS, FONTNAMELEN, NULL, NULL);
        m_szFontCS[len] = '\0';
    }
    else if (m_LangMode == LANGID_PL) {
    /* ポーランド語 */
        len = WideCharToMultiByte(1250, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontPL, FONTNAMELEN, NULL, NULL);
        m_szFontPL[len] = '\0';
    }
    else if (m_LangMode == LANGID_SV) {
    /* スウェーデン語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontSV, FONTNAMELEN, NULL, NULL);
        m_szFontSV[len] = '\0';
    }
    else if (m_LangMode == LANGID_NO) {
    /* ノルウェー語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontNO, FONTNAMELEN, NULL, NULL);
        m_szFontNO[len] = '\0';
    }
    else if (m_LangMode == LANGID_FR_CA) {
    /* カナダフランス語(ケベック語) */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontFR_CA, FONTNAMELEN, NULL, NULL);
        m_szFontFR_CA[len] = '\0';
    }
    else if (m_LangMode == LANGID_GD) {
    /* 広東語(簡体字) */
        len = WideCharToMultiByte(936, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontGD, FONTNAMELEN, NULL, NULL);
        m_szFontGD[len] = '\0';
    }
    else if (m_LangMode == LANGID_HK) {
    /* 広東語(繁体字) */
        len = WideCharToMultiByte(950, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontHK, FONTNAMELEN, NULL, NULL);
        m_szFontHK[len] = '\0';
    }
    else if (m_LangMode == LANGID_DA) {
    /* デンマーク語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontDA, FONTNAMELEN, NULL, NULL);
        m_szFontDA[len] = '\0';
    }
    else if (m_LangMode == LANGID_FI) {
    /* フィンランド語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontFI, FONTNAMELEN, NULL, NULL);
        m_szFontFI[len] = '\0';
    }
    else if (m_LangMode == LANGID_TR) {
    /* トルコ語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontTR, FONTNAMELEN, NULL, NULL);
        m_szFontTR[len] = '\0';
    }
    else if (m_LangMode == LANGID_HU) {
    /* ハンガリー語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontHU, FONTNAMELEN, NULL, NULL);
        m_szFontHU[len] = '\0';
    }
    else if (m_LangMode == LANGID_AR) {
    /* アラビア語 */
        len = WideCharToMultiByte(1256, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontAR, FONTNAMELEN, NULL, NULL);
        m_szFontAR[len] = '\0';
    }
    else if (m_LangMode == LANGID_HE) {
    /* ヘブライ語 */
        len = WideCharToMultiByte(1255, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontHE, FONTNAMELEN, NULL, NULL);
        m_szFontHE[len] = '\0';
    }
    else if (m_LangMode == LANGID_VI) {
    /* ベトナム語 */
        len = WideCharToMultiByte(1258, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontVI, FONTNAMELEN, NULL, NULL);
        m_szFontVI[len] = '\0';
    }
    else if (m_LangMode == LANGID_ID) {
    /* インドネシア語 */
        len = WideCharToMultiByte(CP_ACP, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontID, FONTNAMELEN, NULL, NULL);
        m_szFontID[len] = '\0';
    }
    else if (m_LangMode == LANGID_GR) {
    /* ギリシャ語 */
        len = WideCharToMultiByte(CP_ACP, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontGR, FONTNAMELEN, NULL, NULL);
        m_szFontGR[len] = '\0';
    }
    else if (m_LangMode == LANGID_HI) {
    /* ヒンディー語 */
        len = WideCharToMultiByte(57002, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontHI, FONTNAMELEN, NULL, NULL);
        m_szFontHI[len] = '\0';
    }
    else if (m_LangMode == LANGID_BN) {
    /* ベンガル語 */
        len = WideCharToMultiByte(57003, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontBN, FONTNAMELEN, NULL, NULL);
        m_szFontBN[len] = '\0';
    }
    else if (m_LangMode == LANGID_NL_BE) {
    /* フラマン語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontNL_BE, FONTNAMELEN, NULL, NULL);
        m_szFontNL_BE[len] = '\0';
    }
    else if (m_LangMode == LANGID_LT) {
    /* リトアニア語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontLT, FONTNAMELEN, NULL, NULL);
        m_szFontLT[len] = '\0';
    }
    else if (m_LangMode == LANGID_LV) {
    /* ラトビア語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontLV, FONTNAMELEN, NULL, NULL);
        m_szFontLV[len] = '\0';
    }
    else if (m_LangMode == LANGID_SL) {
    /* スロベニア語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontSL, FONTNAMELEN, NULL, NULL);
        m_szFontSL[len] = '\0';
    }
    else if (m_LangMode == LANGID_EN_ME) {
    /* 中東英語 */
        len = WideCharToMultiByte(CP_ACP, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontEN, FONTNAMELEN, NULL, NULL);
        m_szFontEN[len] = '\0';
    }
    else if (m_LangMode == LANGID_EN_IN) {
    /* インド英語 */
        len = WideCharToMultiByte(CP_ACP, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontEN_IN, FONTNAMELEN, NULL, NULL);
        m_szFontEN_IN[len] = '\0';
    }
    else if (m_LangMode == LANGID_TA) {
    /* タミル語 */
        len = WideCharToMultiByte(57004, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontTA, FONTNAMELEN, NULL, NULL);
        m_szFontTA[len] = '\0';
    }
    else if (m_LangMode == LANGID_ET) {
    /* エストニア語 */
        len = WideCharToMultiByte(1252, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontET, FONTNAMELEN, NULL, NULL);
        m_szFontET[len] = '\0';
    }
    else {
        len = WideCharToMultiByte(932, 0, (LPCTSTR)csFontName, (int)wcslen((LPCTSTR)csFontName), m_szFontJP, FONTNAMELEN, NULL, NULL);
        m_szFontJP[len] = '\0';
    }
}

void CFontSet::OnSelchangeListFonts() 
{
    // TODO: この位置にコントロール通知ハンドラ用のコードを追加してください
    SetFontName();
}

void CFontSet::OnSelchangeCmbSelectLang() 
{
    // TODO: この位置にコントロール通知ハンドラ用のコードを追加してください
    m_LangMode = m_cmb_SelectLang.GetCurSel();
    m_cmb_SelectLang.GetLBText(m_LangMode, m_csLangName);

    LOGFONT lf;
    memset(&lf, 0, sizeof(LOGFONT));

    if (m_LangMode == LANGID_JP)                 /* 日本語                       */
        lf.lfCharSet = SHIFTJIS_CHARSET;
    else if (m_LangMode == LANGID_EN)            /* 英語                         */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_CN)            /* 中国語(簡体字)               */
        lf.lfCharSet = GB2312_CHARSET;
    else if (m_LangMode == LANGID_TW)            /* 中国語(繁体字)               */
        lf.lfCharSet = CHINESEBIG5_CHARSET;
    else if (m_LangMode == LANGID_KO)            /* 韓国語                       */
        lf.lfCharSet = HANGEUL_CHARSET;
    else if (m_LangMode == LANGID_FR)            /* フランス語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_DE)            /* ドイツ語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_ES)            /* スペイン語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_PT)            /* ポルトガル語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_IT)            /* イタリア語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_RU)            /* ロシア語                     */
        lf.lfCharSet = RUSSIAN_CHARSET;
    else if (m_LangMode == LANGID_NL)            /* オランダ語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_CS)            /* チェコ語                     */
        lf.lfCharSet = EASTEUROPE_CHARSET;
    else if (m_LangMode == LANGID_PL)            /* ポーランド語                 */
        lf.lfCharSet = EASTEUROPE_CHARSET;
    else if (m_LangMode == LANGID_SV)            /* スウェーデン語               */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_NO)            /* ノルウェー語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_FR_CA)         /* カナダフランス語(ケベック語) */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_GD)            /* 広東語(簡体字)               */
        lf.lfCharSet = GB2312_CHARSET;
    else if (m_LangMode == LANGID_HK)            /* 広東語(繁体字)               */
        lf.lfCharSet = CHINESEBIG5_CHARSET;
    else if (m_LangMode == LANGID_DA)            /* デンマーク語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_FI)            /* フィンランド語               */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_TR)            /* トルコ語                     */
        lf.lfCharSet = TURKISH_CHARSET;
    else if (m_LangMode == LANGID_HU)            /* ハンガリー語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_AR)            /* アラビア語                   */
        lf.lfCharSet = ARABIC_CHARSET;
    else if (m_LangMode == LANGID_HE)            /* ヘブライ語                   */
        lf.lfCharSet = HEBREW_CHARSET;
    else if (m_LangMode == LANGID_VI)            /* ベトナム語                   */
        lf.lfCharSet = VIETNAMESE_CHARSET;
    else if (m_LangMode == LANGID_ID)            /* インドネシア語               */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_TH)            /* タイ語                       */
        lf.lfCharSet = THAI_CHARSET;
    else if (m_LangMode == LANGID_ES_MX)         /* メキシコスペイン語           */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_UK)            /* ウクライナ語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_RO)            /* ルーマニア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_BG)            /* ブルガリア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_HR)            /* クロアチア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_SK)            /* スロバキア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_SR)            /* セルビア語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_MS)            /* マレー語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_GR)            /* ギリシャ語                   */
        lf.lfCharSet = GREEK_CHARSET;
    else if (m_LangMode == LANGID_HI)            /* ヒンディー語                 */
        lf.lfCharSet = DEFAULT_CHARSET;
    else if (m_LangMode == LANGID_BN)            /* ベンガル語                   */
        lf.lfCharSet = DEFAULT_CHARSET;
    else if (m_LangMode == LANGID_NL_BE)         /* フラマン語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_LT)            /* リトアニア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_LV)            /* ラトビア語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_SL)            /* スロベニア語                 */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_EN_ME)         /* 中東英語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_EN_IN)         /* インド英語                   */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_TA)            /* タミル語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else if (m_LangMode == LANGID_ET)            /* エストニア語                     */
        lf.lfCharSet = ANSI_CHARSET;
    else
        lf.lfCharSet = SHIFTJIS_CHARSET;

    m_lst_Fonts.ResetContent();
    CDC *cdc = m_lst_Fonts.GetWindowDC();
    if (cdc) {
        HDC hDC = cdc->m_hDC;
        ::EnumFontFamiliesEx(hDC, &lf, (FONTENUMPROC)EnumFamEx, (LPARAM)this, NULL);
        m_lst_Fonts.ReleaseDC(cdc);
    }

    CString csFontName;
    if (m_LangMode == LANGID_AR)            /* アラビア語                   */
        csFontName = m_szFontAR;
    else if (m_LangMode == LANGID_BN)       /* ベンガル語                   */
        csFontName = m_szFontBN;
    else if (m_LangMode == LANGID_BG)       /* ブルガリア語                 */
        csFontName = m_szFontBG;
    else if (m_LangMode == LANGID_CS)       /* チェコ語                     */
        csFontName = m_szFontCS;
    else if (m_LangMode == LANGID_DA)       /* デンマーク語                 */
        csFontName = m_szFontDA;
    else if (m_LangMode == LANGID_DE)       /* ドイツ語                     */
        csFontName = m_szFontDE;
    else if (m_LangMode == LANGID_ES)       /* スペイン語                   */
        csFontName = m_szFontES;
    else if (m_LangMode == LANGID_ES_MX)    /* メキシコスペイン語           */
        csFontName = m_szFontES_MX;
    else if (m_LangMode == LANGID_EN)       /* 英語                         */
        csFontName = m_szFontEN;
    else if (m_LangMode == LANGID_EN_ME)    /* 中東英語                     */
        csFontName = m_szFontEN;
    else if (m_LangMode == LANGID_EN_IN)    /* インド英語                   */
        csFontName = m_szFontEN;
    else if (m_LangMode == LANGID_FR)       /* フランス語                   */
        csFontName = m_szFontFR;
    else if (m_LangMode == LANGID_FR_CA)    /* カナダフランス語(ケベック語) */
        csFontName = m_szFontFR_CA;
    else if (m_LangMode == LANGID_GD)       /* 広東語(簡体字)               */
        csFontName = m_szFontGD;
    else if (m_LangMode == LANGID_GR)       /* ギリシャ語                   */
        csFontName = m_szFontGR;
    else if (m_LangMode == LANGID_CN)       /* 中国語(簡体字)               */
        csFontName = m_szFontCN;
    else if (m_LangMode == LANGID_TW)       /* 中国語(繁体字)               */
        csFontName = m_szFontTW;
    else if (m_LangMode == LANGID_KO)       /* 韓国語                       */
        csFontName = m_szFontKO;
    else if (m_LangMode == LANGID_JP)       /* 日本語                       */
        csFontName = m_szFontJP;
    else if (m_LangMode == LANGID_PT)       /* ポルトガル語                 */
        csFontName = m_szFontPT;
    else if (m_LangMode == LANGID_RU)       /* ロシア語                     */
        csFontName = m_szFontRU;
    else if (m_LangMode == LANGID_PL)       /* ポーランド語                 */
        csFontName = m_szFontPL;
    else if (m_LangMode == LANGID_NO)       /* ノルウェー語                 */
        csFontName = m_szFontNO;
    else if (m_LangMode == LANGID_NL)       /* オランダ語                   */
        csFontName = m_szFontNL;
    else if (m_LangMode == LANGID_NL_BE)    /* フラマン語                   */
        csFontName = m_szFontNL_BE;
    else if (m_LangMode == LANGID_HI)       /* ヒンディー語                 */
        csFontName = m_szFontHI;
    else if (m_LangMode == LANGID_FI)       /* フィンランド語               */
        csFontName = m_szFontFI;
    else if (m_LangMode == LANGID_HK)       /* 広東語(繁体字)               */
        csFontName = m_szFontHK;
    else if (m_LangMode == LANGID_HU)       /* ハンガリー語                 */
        csFontName = m_szFontHU;
    else if (m_LangMode == LANGID_IT)       /* イタリア語                   */
        csFontName = m_szFontIT;
    else if (m_LangMode == LANGID_HE)       /* ヘブライ語                   */
        csFontName = m_szFontHE;
    else if (m_LangMode == LANGID_VI)       /* ベトナム語                   */
        csFontName = m_szFontVI;
    else if (m_LangMode == LANGID_ID)       /* インドネシア語               */
        csFontName = m_szFontID;
    else if (m_LangMode == LANGID_RO)       /* ルーマニア語                 */
        csFontName = m_szFontRO;
    else if (m_LangMode == LANGID_SK)       /* スロバキア語                 */
        csFontName = m_szFontSK;
    else if (m_LangMode == LANGID_SR)       /* セルビア語                   */
        csFontName = m_szFontSR;
    else if (m_LangMode == LANGID_SL)       /* スロベニア語                 */
        csFontName = m_szFontSL;
    else if (m_LangMode == LANGID_SV)       /* スウェーデン語               */
        csFontName = m_szFontSV;
    else if (m_LangMode == LANGID_TH)       /* タイ語                       */
        csFontName = m_szFontTH;
    else if (m_LangMode == LANGID_TR)       /* トルコ語                     */
        csFontName = m_szFontTR;
    else if (m_LangMode == LANGID_UK)       /* ウクライナ語                 */
        csFontName = m_szFontUK;
    else if (m_LangMode == LANGID_HR)       /* クロアチア語                 */
        csFontName = m_szFontHR;
    else if (m_LangMode == LANGID_LT)       /* リトアニア語                 */
        csFontName = m_szFontLT;
    else if (m_LangMode == LANGID_LV)       /* ラトビア語                   */
        csFontName = m_szFontLV;
    else if (m_LangMode == LANGID_MS)       /* マレー語                     */
        csFontName = m_szFontMS;
    else if (m_LangMode == LANGID_TA)       /* タミル語                     */
        csFontName = m_szFontTA;
    else if (m_LangMode == LANGID_ET)       /* エストニア語                 */
        csFontName = m_szFontET;
    else
        csFontName = m_szFontJP;

    m_lst_Fonts.SelectString(-1, csFontName);
}
