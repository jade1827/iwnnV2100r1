// IWnnSample.cpp : アプリケーション用クラスの定義を行います。
//

#include "stdafx.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CIWnnSampleApp

BEGIN_MESSAGE_MAP(CIWnnSampleApp, CWinApp)
	//{{AFX_MSG_MAP(CIWnnSampleApp)
		// メモ - ClassWizard はこの位置にマッピング用のマクロを追加または削除します。
		//        この位置に生成されるコードを編集しないでください。
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CIWnnSampleApp クラスの構築

CIWnnSampleApp::CIWnnSampleApp()
{
	// TODO: この位置に構築用のコードを追加してください。
	// ここに InitInstance 中の重要な初期化処理をすべて記述してください。
}

/////////////////////////////////////////////////////////////////////////////
// 唯一の CIWnnSampleApp オブジェクト

CIWnnSampleApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CIWnnSampleApp クラスの初期化

BOOL CIWnnSampleApp::InitInstance()
{
	AfxEnableControlContainer();
	// 標準的な初期化処理
	// もしこれらの機能を使用せず、実行ファイルのサイズを小さくしたけ
	//  れば以下の特定の初期化ルーチンの中から不必要なものを削除して
	//  ください。

#ifdef _AFXDLL
#ifndef IWNN_SAMPLE_ENV_VC2005
	Enable3dControls();			// 共有 DLL 内で MFC を使う場合はここをコールしてください。
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
#else
#ifndef IWNN_SAMPLE_ENV_VC2005
	Enable3dControlsStatic();	// MFC と静的にリンクする場合はここをコールしてください。
#endif /* !IWNN_SAMPLE_ENV_VC2005 */
#endif

	CIWnnSampleDlg dlg;
	m_pMainWnd = &dlg;
	AfxInitRichEdit();
	int nResponse = (int)dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: ダイアログが <OK> で消された時のコードを
		//       記述してください。
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: ダイアログが <ｷｬﾝｾﾙ> で消された時のコードを
		//       記述してください。
	}

	// ダイアログが閉じられてからアプリケーションのメッセージ ポンプを開始するよりは、
	// アプリケーションを終了するために FALSE を返してください。
	return FALSE;
}
