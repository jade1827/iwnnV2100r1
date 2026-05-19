#if !defined(AFX_FONTSET_H__30F6D074_F39C_4B9D_B8DF_C1EA0F61BC5B__INCLUDED_)
#define AFX_FONTSET_H__30F6D074_F39C_4B9D_B8DF_C1EA0F61BC5B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// FontSet.h : ヘッダー ファイル
//

#define	LANGID_JP       0    /**< 日本語         */
#define	LANGID_EN       1    /**< 英語           */
#define	LANGID_CN       2    /**< 中国語(簡体字) */
#define	LANGID_TW       3    /**< 中国語(繁体字) */
#define	LANGID_GD       4    /**< 広東語(簡体字) */
#define	LANGID_HK       5    /**< 広東語(繁体字) */
#define	LANGID_KO       6    /**< 韓国語         */
#define	LANGID_FR       7    /**< フランス語     */
#define	LANGID_FR_CA    8    /**< カナダフランス語(ケベック語) */
#define	LANGID_DE       9    /**< ドイツ語       */
#define	LANGID_ES      10    /**< スペイン語     */
#define	LANGID_ES_MX   11    /**< メキシコスペイン語 */
#define	LANGID_PT      12    /**< ポルトガル語   */
#define	LANGID_IT      13    /**< イタリア語     */
#define	LANGID_RU      14    /**< ロシア語       */
#define	LANGID_NL      15    /**< オランダ語     */
#define	LANGID_CS      16    /**< チェコ語       */
#define	LANGID_PL      17    /**< ポーランド語   */
#define	LANGID_SV      18    /**< スウェーデン語 */
#define	LANGID_NO      19    /**< ノルウェー語   */
#define	LANGID_DA      20    /**< デンマーク語   */
#define	LANGID_FI      21    /**< フィンランド語 */
#define	LANGID_TR      22    /**< トルコ語       */
#define	LANGID_HU      23    /**< ハンガリー語   */
#define	LANGID_AR      24    /**< アラビア語     */
#define	LANGID_HE      25    /**< ヘブライ語     */
#define	LANGID_VI      26    /**< ベトナム語     */
#define	LANGID_ID      27    /**< インドネシア語 */
#define	LANGID_TH      28    /**< タイ語         */
#define	LANGID_UK      29    /**< ウクライナ語   */
#define	LANGID_RO      30    /**< ルーマニア語   */
#define	LANGID_BG      31    /**< ブルガリア語   */
#define	LANGID_HR      32    /**< クロアチア語   */
#define	LANGID_SK      33    /**< スロバキア語   */
#define	LANGID_SR      34    /**< セルビア語     */
#define	LANGID_MS      35    /**< マレー語       */
#define	LANGID_GR      36    /**< ギリシャ語     */
#define	LANGID_HI      37    /**< ヒンディー語   */
#define	LANGID_BN      38    /**< ベンガル語     */
#define	LANGID_NL_BE   39    /**< フラマン語     */
#define	LANGID_LT      40    /**< リトアニア語   */
#define	LANGID_LV      41    /**< ラトビア語     */
#define	LANGID_SL      42    /**< スロベニア語   */
#define	LANGID_EN_ME   43    /**< 中東英語       */
#define	LANGID_EN_IN   44    /**< インド英語     */
#define	LANGID_TA      45    /**< タミル語       */
#define	LANGID_ET      46    /**< エストニア語   */

#define	FONTNAMELEN	100

/////////////////////////////////////////////////////////////////////////////
// CFontSet ダイアログ

class CFontSet : public CDialog
{
// コンストラクション
public:
	CFontSet(CWnd* pParent = NULL);   // 標準のコンストラクタ

	CString m_csLangName;
	int m_LangMode;
	char m_szFontJP[FONTNAMELEN];
	char m_szFontEN[FONTNAMELEN];
	char m_szFontCN[FONTNAMELEN];
	char m_szFontTW[FONTNAMELEN];
	char m_szFontKO[FONTNAMELEN];
	char m_szFontRU[FONTNAMELEN];
	char m_szFontFR[FONTNAMELEN];
	char m_szFontDE[FONTNAMELEN];
	char m_szFontES[FONTNAMELEN];
	char m_szFontPT[FONTNAMELEN];
	char m_szFontIT[FONTNAMELEN];
	char m_szFontNL[FONTNAMELEN];
	char m_szFontCS[FONTNAMELEN];
	char m_szFontPL[FONTNAMELEN];
	char m_szFontSV[FONTNAMELEN];
	char m_szFontNO[FONTNAMELEN];
	char m_szFontFR_CA[FONTNAMELEN];
	char m_szFontHK[FONTNAMELEN];
	char m_szFontDA[FONTNAMELEN];
	char m_szFontFI[FONTNAMELEN];
	char m_szFontTR[FONTNAMELEN];
	char m_szFontHU[FONTNAMELEN];
	char m_szFontAR[FONTNAMELEN];
	char m_szFontHE[FONTNAMELEN];
	char m_szFontVI[FONTNAMELEN];
	char m_szFontID[FONTNAMELEN];
	char m_szFontGD[FONTNAMELEN];
	char m_szFontTH[FONTNAMELEN];
	char m_szFontES_MX[FONTNAMELEN];
	char m_szFontUK[FONTNAMELEN];
	char m_szFontRO[FONTNAMELEN];
	char m_szFontBG[FONTNAMELEN];
	char m_szFontHR[FONTNAMELEN];
	char m_szFontSK[FONTNAMELEN];
	char m_szFontSR[FONTNAMELEN];
	char m_szFontMS[FONTNAMELEN];
	char m_szFontGR[FONTNAMELEN];
	char m_szFontHI[FONTNAMELEN];
	char m_szFontBN[FONTNAMELEN];
	char m_szFontNL_BE[FONTNAMELEN];
	char m_szFontLT[FONTNAMELEN];
	char m_szFontLV[FONTNAMELEN];
	char m_szFontSL[FONTNAMELEN];
	char m_szFontEN_IN[FONTNAMELEN];
	char m_szFontTA[FONTNAMELEN];
	char m_szFontET[FONTNAMELEN];
	static BOOL CALLBACK AFX_EXPORT EnumFamEx(ENUMLOGFONTEX* pelf, NEWTEXTMETRICEX* /*lpntm*/, int FontType, LPVOID pThis);
	static void AddDataFont(ENUMLOGFONT* pelf, LPVOID pThis);
	void SetFontName();

// ダイアログ データ
	//{{AFX_DATA(CFontSet)
	enum { IDD = IDD_FONT_SET };
	CListBox	m_lst_Fonts;
	CComboBox	m_cmb_SelectLang;
	//}}AFX_DATA


// オーバーライド
	// ClassWizard は仮想関数のオーバーライドを生成します。
	//{{AFX_VIRTUAL(CFontSet)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV サポート
	//}}AFX_VIRTUAL

// インプリメンテーション
protected:

	// 生成されたメッセージ マップ関数
	//{{AFX_MSG(CFontSet)
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	afx_msg void OnSelchangeListFonts();
	afx_msg void OnSelchangeCmbSelectLang();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ は前行の直前に追加の宣言を挿入します。

#endif // !defined(AFX_FONTSET_H__30F6D074_F39C_4B9D_B8DF_C1EA0F61BC5B__INCLUDED_)
