// IWnnSample.h : IWNNSAMPLE アプリケーションのメイン ヘッダー ファイルです。
//

#if !defined(AFX_IWNNSAMPLE_H__C0B65AF3_ECC4_4292_B44A_8C1AE223B28C__INCLUDED_)
#define AFX_IWNNSAMPLE_H__C0B65AF3_ECC4_4292_B44A_8C1AE223B28C__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// メイン シンボル

/////////////////////////////////////////////////////////////////////////////
// CIWnnSampleApp:
// このクラスの動作の定義に関しては IWnnSample.cpp ファイルを参照してください。
//

class CIWnnSampleApp : public CWinApp
{
public:
	CIWnnSampleApp();

// オーバーライド
	// ClassWizard は仮想関数のオーバーライドを生成します。
	//{{AFX_VIRTUAL(CIWnnSampleApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// インプリメンテーション

	//{{AFX_MSG(CIWnnSampleApp)
		// メモ - ClassWizard はこの位置にメンバ関数を追加または削除します。
		//        この位置に生成されるコードを編集しないでください。
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ は前行の直前に追加の宣言を挿入します。

#endif // !defined(AFX_IWNNSAMPLE_H__C0B65AF3_ECC4_4292_B44A_8C1AE223B28C__INCLUDED_)
