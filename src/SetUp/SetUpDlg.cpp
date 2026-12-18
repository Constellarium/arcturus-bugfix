// SetUpDlg.cpp : implementation file
//

#include "stdafx.h"
#include "SetUp.h"
#include "SetUpDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSetUpDlg dialog

// 004024D0
CSetUpDlg::CSetUpDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CSetUpDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CSetUpDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
	// Note that LoadIcon does not require a subsequent DestroyIcon in Win32
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

// 00402590
void CSetUpDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSetUpDlg)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}

// 004025A0 (GetMessageMap)
BEGIN_MESSAGE_MAP(CSetUpDlg, CDialog)
	//{{AFX_MSG_MAP(CSetUpDlg)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BUTTON_KEY, OnButtonKey)
	ON_BN_CLICKED(IDC_BUTTON_AUDIO, OnButtonAudio)
	ON_BN_CLICKED(IDC_BUTTON_VIDEO, OnButtonVideo)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSetUpDlg message handlers

// 004025B0
BOOL CSetUpDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here

	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

// 004025F0
void CSetUpDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, (WPARAM) dc.GetSafeHdc(), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// The system calls this to obtain the cursor to display while the user drags
//  the minimized window.
// 004026B0
HCURSOR CSetUpDlg::OnQueryDragIcon()
{
	return (HCURSOR) m_hIcon;
}

// 004026C0
void CSetUpDlg::OnOK()
{
	// TODO: Add extra validation here

	CDialog::OnOK();
}

// 004026D0
void CSetUpDlg::OnButtonKey()
{
	m_KeySetupDlg.DoModal();
}

// 004026F0
void CSetUpDlg::OnButtonAudio()
{
	m_AudioSetupDlg.DoModal();
}

// 00402700: the dialog's check boxes are the frame skip and filtering
// settings; only those two are written back here (OnOK of the video dialog
// writes the rest).
void CSetUpDlg::OnButtonVideo()
{
	HKEY	hKey;
	LONG	lResult;

	m_VideoSetupDlg.m_bFrameSkip = g_Setting.FrameSkip;
	m_VideoSetupDlg.m_bFiltering = g_Setting.Filtering;
	if (m_VideoSetupDlg.DoModal() == IDOK)
	{
		lResult = RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Video Setup", 0, KEY_QUERY_VALUE, &hKey);
		g_Setting.FrameSkip = m_VideoSetupDlg.m_bFrameSkip;
		g_Setting.Filtering = m_VideoSetupDlg.m_bFiltering;
		if (lResult == ERROR_SUCCESS)
		{
			RegSetValueEx(hKey, "FrameSkip", 0, REG_DWORD, (LPBYTE)&g_Setting.FrameSkip, 4);
			RegSetValueEx(hKey, "Filtering", 0, REG_DWORD, (LPBYTE)&g_Setting.Filtering, 4);
			RegCloseKey(hKey);
		}
	}
}

// 004027B0
void CSetUpDlg::OnCancel()
{
	// TODO: Add extra cleanup here

	CDialog::OnCancel();
}
