// AudioSetupDlg.cpp : implementation file
//

#include "stdafx.h"
#include "SetUp.h"
#include "AudioSetupDlg.h"
#include "fmod.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CAudioSetupDlg dialog


// 00401000
CAudioSetupDlg::CAudioSetupDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CAudioSetupDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CAudioSetupDlg)
	//}}AFX_DATA_INIT
}


// 00401120
void CAudioSetupDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAudioSetupDlg)
	DDX_Control(pDX, IDC_CHECK1, m_check3dSound);
	DDX_Control(pDX, IDC_COMBO_OUTPUT, m_comboOutput);
	DDX_Control(pDX, IDC_COMBO_DRIVER, m_comboDriver);
	//}}AFX_DATA_MAP
}


// 00401160 (GetMessageMap)
BEGIN_MESSAGE_MAP(CAudioSetupDlg, CDialog)
	//{{AFX_MSG_MAP(CAudioSetupDlg)
	ON_CBN_SELCHANGE(IDC_COMBO_OUTPUT, OnSelchangeComboOutput)
	ON_CBN_SELCHANGE(IDC_COMBO_DRIVER, OnSelchangeComboDriver)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CAudioSetupDlg message handlers

// 00401170
void CAudioSetupDlg::OnOK()
{
	HKEY	hKey;
	DWORD	dwDisposition;

	g_Setting.Use3dSound = m_check3dSound.GetCheck();
	g_Setting.SoundDriver = m_comboDriver.GetCurSel();
	switch (m_comboOutput.GetCurSel())
	{
	case 0:
		g_Setting.SoundOutPut = FSOUND_OUTPUT_DSOUND;
		break;
	case 1:
		g_Setting.SoundOutPut = FSOUND_OUTPUT_WINMM;
		break;
	case 2:
		g_Setting.SoundOutPut = FSOUND_OUTPUT_A3D;
		break;
	case 3:
		g_Setting.SoundOutPut = FSOUND_OUTPUT_NOSOUND;
		break;
	}

	dwDisposition = 0;
	if (RegCreateKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Sound Setup", 0, NULL,
		REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, &dwDisposition) == ERROR_SUCCESS)
	{
		RegSetValueEx(hKey, "Use3dSound", 0, REG_DWORD, (LPBYTE)&g_Setting.Use3dSound, 4);
		RegSetValueEx(hKey, "SoundDriver", 0, REG_DWORD, (LPBYTE)&g_Setting.SoundDriver, 4);
		RegSetValueEx(hKey, "SoundOutPut", 0, REG_DWORD, (LPBYTE)&g_Setting.SoundOutPut, 4);
		RegCloseKey(hKey);
		CDialog::OnOK();
	}
	else
	{
		AfxMessageBox("Error Write Sound Registry ");
		CDialog::OnOK();
	}
}

// 004012C0
BOOL CAudioSetupDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_check3dSound.SetCheck(g_Setting.Use3dSound);

	m_comboOutput.AddString("Direct Sound");
	m_comboOutput.AddString("Windows Multimedia Waveout");
	m_comboOutput.AddString("A3D");
	m_comboOutput.AddString("No Sound");

	switch (g_Setting.SoundOutPut)
	{
	case FSOUND_OUTPUT_NOSOUND:
		m_comboOutput.SetCurSel(3);
		break;
	case FSOUND_OUTPUT_WINMM:
		m_comboOutput.SetCurSel(1);
		break;
	case FSOUND_OUTPUT_DSOUND:
		m_comboOutput.SetCurSel(0);
		break;
	case FSOUND_OUTPUT_A3D:
		m_comboOutput.SetCurSel(2);
		break;
	}

	switch (g_Setting.SoundOutPut)
	{
	case FSOUND_OUTPUT_DSOUND:
		FSOUND_SetOutput(FSOUND_OUTPUT_DSOUND);
		break;
	case FSOUND_OUTPUT_WINMM:
		FSOUND_SetOutput(FSOUND_OUTPUT_WINMM);
		break;
	case FSOUND_OUTPUT_A3D:
		FSOUND_SetOutput(FSOUND_OUTPUT_A3D);
		break;
	case FSOUND_OUTPUT_NOSOUND:
		FSOUND_SetOutput(FSOUND_OUTPUT_NOSOUND);
		break;
	}

	for (int i = 0; i < FSOUND_GetNumDrivers(); i++)
		m_comboDriver.AddString(FSOUND_GetDriverName(i));
	m_comboDriver.SetCurSel(g_Setting.SoundDriver);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

// 00401420
void CAudioSetupDlg::OnSelchangeComboOutput()
{
	switch (m_comboOutput.GetCurSel())
	{
	case 0:
		FSOUND_SetOutput(FSOUND_OUTPUT_DSOUND);
		break;
	case 1:
		FSOUND_SetOutput(FSOUND_OUTPUT_WINMM);
		break;
	case 2:
		FSOUND_SetOutput(FSOUND_OUTPUT_A3D);
		break;
	case 3:
		FSOUND_SetOutput(FSOUND_OUTPUT_NOSOUND);
		break;
	}

	m_comboDriver.ResetContent();
	for (int i = 0; i < FSOUND_GetNumDrivers(); i++)
		m_comboDriver.AddString(FSOUND_GetDriverName(i));
	g_Setting.SoundDriver = 0;
	m_comboDriver.SetCurSel(0);
}

// 004014D0
void CAudioSetupDlg::OnSelchangeComboDriver()
{
	g_Setting.SoundDriver = m_comboDriver.GetCurSel();
	FSOUND_SetDriver(g_Setting.SoundDriver);
}
