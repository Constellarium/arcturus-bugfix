// VideoSetupDlg.cpp : implementation file
//

#include "stdafx.h"
#include <stdio.h>
#include "SetUp.h"
#include "VideoSetupDlg.h"
#include "D3DEnum.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CVideoSetupDlg dialog


// 004027C0
CVideoSetupDlg::CVideoSetupDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CVideoSetupDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CVideoSetupDlg)
	m_bFiltering = FALSE;
	m_bFrameSkip = FALSE;
	//}}AFX_DATA_INIT
}


// 00402870
void CVideoSetupDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CVideoSetupDlg)
	DDX_Control(pDX, IDC_COMBO_MODE, m_comboMode);
	DDX_Control(pDX, IDC_COMBO_DEVICE, m_comboDevice);
	DDX_Check(pDX, IDC_CHECK2, m_bFiltering);
	DDX_Check(pDX, IDC_CHECK1, m_bFrameSkip);
	//}}AFX_DATA_MAP
}


// 004028D0 (GetMessageMap)
BEGIN_MESSAGE_MAP(CVideoSetupDlg, CDialog)
	//{{AFX_MSG_MAP(CVideoSetupDlg)
	ON_CBN_SELCHANGE(IDC_COMBO_MODE, OnSelchangeComboMode)
	ON_CBN_SELCHANGE(IDC_COMBO_DEVICE, OnSelchangeComboDevice)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CVideoSetupDlg message handlers

// 004028E0
void CVideoSetupDlg::OnOK()
{
	HKEY	hKey;
	DWORD	dwDisposition;

	dwDisposition = 0;
	if (RegCreateKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Video Setup", 0, NULL,
		REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hKey, &dwDisposition) == ERROR_SUCCESS)
	{
		RegSetValueEx(hKey, "isFullScreenMode", 0, REG_DWORD, (LPBYTE)&g_Setting.isFullScreenMode, 4);
		RegSetValueEx(hKey, "Width", 0, REG_DWORD, (LPBYTE)&g_Setting.Width, 4);
		RegSetValueEx(hKey, "Height", 0, REG_DWORD, (LPBYTE)&g_Setting.Height, 4);
		RegSetValueEx(hKey, "BitPerPixel", 0, REG_DWORD, (LPBYTE)&g_Setting.BitPerPixel, 4);
		RegSetValueEx(hKey, "ModeCnt", 0, REG_DWORD, (LPBYTE)&g_Setting.ModeCnt, 4);
		RegSetValueEx(hKey, "FrameSkip", 0, REG_DWORD, (LPBYTE)&g_Setting.FrameSkip, 4);
		RegSetValueEx(hKey, "Filtering", 0, REG_DWORD, (LPBYTE)&g_Setting.Filtering, 4);
		RegSetValueEx(hKey, "DeviceCnt", 0, REG_DWORD, (LPBYTE)&g_Setting.DeviceCnt, 4);
		RegSetValueEx(hKey, "DeviceName", 0, REG_SZ, (LPBYTE)g_Setting.DeviceName, 40);
		RegSetValueEx(hKey, "GuidDevice", 0, REG_BINARY, (LPBYTE)&g_Setting.GuidDevice, 16);
		RegSetValueEx(hKey, "GuidDriver", 0, REG_BINARY, (LPBYTE)&g_Setting.GuidDriver, 16);
		RegCloseKey(hKey);
	}

	CDialog::OnOK();
}

// 00402A40
BOOL CVideoSetupDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	char	szMode[256];
	DWORD	i, j;
	DWORD	nSkip = 0;
	D3DEnum_DeviceInfo*	pDevice = D3DEnum_GetDevices();
	DWORD	dwNumDevice = D3DEnum_GetNumEnumerated();
	D3DEnum_GetNumDevices();

	m_comboDevice.ResetContent();
	m_comboMode.ResetContent();

	g_VideoMode[0].Width = 640;
	g_VideoMode[0].Height = 480;
	g_VideoMode[0].BitPerPixel = 16;
	m_comboMode.AddString("Window Mode");

	for (i = 0; i < dwNumDevice; i++)
	{
		m_comboDevice.AddString(pDevice[i].strDesc);
		if (g_Setting.DeviceCnt == i)
		{
			for (j = 0; j < pDevice[i].dwNumModes; j++)
			{
				DWORD	dwWidth = pDevice[i].pddsdModes[j].dwWidth;
				DWORD	dwHeight = pDevice[i].pddsdModes[j].dwHeight;
				DWORD	dwBitPerPixel = pDevice[i].pddsdModes[j].ddpfPixelFormat.dwRGBBitCount;

				if (dwHeight >= 480 && dwBitPerPixel == 16)
				{
					sprintf(szMode, "%d x %d x %d", dwWidth, dwHeight, dwBitPerPixel);
					m_comboMode.AddString(szMode);
					g_VideoMode[j - nSkip + 1].Width = dwWidth;
					g_VideoMode[j - nSkip + 1].Height = dwHeight;
					g_VideoMode[j - nSkip + 1].BitPerPixel = dwBitPerPixel;
				}
				else
					nSkip++;
			}
		}
	}

	m_comboDevice.SetCurSel(g_Setting.DeviceCnt);
	m_comboMode.SetCurSel(g_Setting.ModeCnt);
	if (!g_Setting.isFullScreenMode)
		m_comboMode.SetCurSel(0);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

// 00402C20
void CVideoSetupDlg::OnSelchangeComboDevice()
{
	char	szMode[256];
	DWORD	j;
	D3DEnum_DeviceInfo*	pDevice = D3DEnum_GetDevices();
	int		nSel = m_comboDevice.GetCurSel();

	strcpy(g_Setting.DeviceName, pDevice[nSel].strDesc);
	g_Setting.DeviceCnt = nSel;
	g_Setting.GuidDevice = pDevice[nSel].guidDevice;
	g_Setting.GuidDriver = pDevice[nSel].guidDriver;
	g_Setting.DeviceCnt = nSel;

	m_comboMode.ResetContent();
	D3DEnum_GetNumEnumerated();
	D3DEnum_GetNumDevices();
	m_comboMode.AddString("Window Mode");

	for (j = 0; j < pDevice[nSel].dwNumModes; j++)
	{
		DWORD	dwWidth = pDevice[nSel].pddsdModes[j].dwWidth;
		DWORD	dwHeight = pDevice[nSel].pddsdModes[j].dwHeight;
		DWORD	dwBitPerPixel = pDevice[nSel].pddsdModes[j].ddpfPixelFormat.dwRGBBitCount;

		if (dwHeight >= 480 && dwBitPerPixel == 16)
		{
			sprintf(szMode, "%d x %d x %d", dwWidth, dwHeight, dwBitPerPixel);
			m_comboMode.AddString(szMode);
		}
	}

	m_comboMode.SetCurSel(g_Setting.ModeCnt);
}

// 00402D90
void CVideoSetupDlg::OnSelchangeComboMode()
{
	g_Setting.isFullScreenMode = m_comboMode.GetCurSel() != 0;
	g_Setting.ModeCnt = m_comboMode.GetCurSel();
	g_Setting.Width = g_VideoMode[g_Setting.ModeCnt].Width;
	g_Setting.Height = g_VideoMode[g_Setting.ModeCnt].Height;
	g_Setting.BitPerPixel = g_VideoMode[g_Setting.ModeCnt].BitPerPixel;
}
