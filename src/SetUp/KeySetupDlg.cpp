// KeySetupDlg.cpp : implementation file
//

#include "stdafx.h"
#include "SetUp.h"
#include "KeySetupDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CKeySetupDlg dialog


// 00401B00
CKeySetupDlg::CKeySetupDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CKeySetupDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CKeySetupDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CKeySetupDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CKeySetupDlg)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


// 00401B50 (GetMessageMap)
BEGIN_MESSAGE_MAP(CKeySetupDlg, CDialog)
	//{{AFX_MSG_MAP(CKeySetupDlg)
		// NOTE: the ClassWizard will add message map macros here
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CKeySetupDlg message handlers
