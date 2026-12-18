// SetUp.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "SetUp.h"
#include "SetUpDlg.h"
#include "D3DEnum.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

// Defined here, before the message map: with the precompiled header this
// gives retail's .bss order in this unit (g_VideoMode, theApp, g_Setting).
CSetting	g_Setting;

/////////////////////////////////////////////////////////////////////////////
// CSetUpApp

// 00401B60 (GetMessageMap)
BEGIN_MESSAGE_MAP(CSetUpApp, CWinApp)
	//{{AFX_MSG_MAP(CSetUpApp)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG
	ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSetUpApp construction

// 00401B70
CSetUpApp::CSetUpApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CSetUpApp object

CSetUpApp theApp;

/////////////////////////////////////////////////////////////////////////////
// Settings

// 00401C00: the defaults: fullscreen 640x480x16, frame skip and filtering
// on, the first hardware device and its 640x480 and larger 16-bit modes,
// DirectSound on the first driver.
void CSetting::SetDefault()
{
	DWORD	i, j;
	BOOL	bFound = FALSE;
	DWORD	nSkip;

	isFullScreenMode = TRUE;
	nSkip = 0;
	Width = 640;
	Height = 480;
	BitPerPixel = 16;
	FrameSkip = TRUE;
	Filtering = TRUE;

	D3DEnum_DeviceInfo*	pDevice = D3DEnum_GetDevices();
	DWORD	dwNumDevice = D3DEnum_GetNumEnumerated();
	D3DEnum_GetNumDevices();

	g_VideoMode[0].Width = 640;
	g_VideoMode[0].Height = 480;
	g_VideoMode[0].BitPerPixel = 16;

	for (i = 0; i < dwNumDevice; i++)
	{
		if (pDevice[i].bHardware && !bFound)
		{
			strcpy(DeviceName, pDevice[i].strDesc);
			GuidDevice = pDevice[i].guidDevice;
			GuidDriver = pDevice[i].guidDriver;
			DeviceCnt = i;
			for (j = 0; j < pDevice[i].dwNumModes; j++)
			{
				DWORD	dwWidth = pDevice[i].pddsdModes[j].dwWidth;
				DWORD	dwHeight = pDevice[i].pddsdModes[j].dwHeight;
				DWORD	dwBitPerPixel = pDevice[i].pddsdModes[j].ddpfPixelFormat.dwRGBBitCount;

				if (dwWidth == 640 && dwHeight == 480 && dwBitPerPixel == 16)
					ModeCnt = j - nSkip + 1;
				else
					nSkip++;
				if (Height >= 480 && BitPerPixel == 16)
				{
					g_VideoMode[j - nSkip + 1].Width = dwWidth;
					g_VideoMode[j - nSkip + 1].Height = dwHeight;
					g_VideoMode[j - nSkip + 1].BitPerPixel = dwBitPerPixel;
				}
			}
			bFound = TRUE;
		}
	}

	Use3dSound = TRUE;
	SoundOutPut = 2;
	SoundDriver = 0;
}

// 00401DC0: accept every device. Not static: retail has it before
// CheckDevice (VC6 emits a static function after its first caller).
HRESULT ConfirmDevice(DDCAPS* pddDriverCaps, D3DDEVICEDESC7* pd3dDeviceDesc)
{
	return S_OK;
}

// 00401DD0
BOOL CSetUpApp::CheckDevice()
{
	return SUCCEEDED(D3DEnum_EnumerateDevices(ConfirmDevice));
}

// 00401DF0: read the settings from the registry, or write the defaults if
// the game's key is not there yet. Each branch has its own key handle (they
// share one stack slot, 0x14; with one function-scope handle it is used most
// and VC6 moves it below dwType and dwSize).
void CSetUpApp::LoadSetting()
{
	HKEY	hKey;
	DWORD	dwDisposition;
	DWORD	dwType;
	DWORD	dwSize;
	LONG	lResult;

	g_Setting.SetDefault();

	lResult = RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus", 0, KEY_QUERY_VALUE, &hKey);
	RegCloseKey(hKey);

	if (lResult == ERROR_SUCCESS)
	{
		HKEY	hSubKey;

		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Video Setup", 0, KEY_QUERY_VALUE, &hSubKey) == ERROR_SUCCESS)
		{
			dwType = REG_DWORD;
			dwSize = 4;
			RegQueryValueEx(hSubKey, "isFullScreenMode", 0, &dwType, (LPBYTE)&g_Setting.isFullScreenMode, &dwSize);
			RegQueryValueEx(hSubKey, "Width", 0, &dwType, (LPBYTE)&g_Setting.Width, &dwSize);
			RegQueryValueEx(hSubKey, "Height", 0, &dwType, (LPBYTE)&g_Setting.Height, &dwSize);
			RegQueryValueEx(hSubKey, "BitPerPixel", 0, &dwType, (LPBYTE)&g_Setting.BitPerPixel, &dwSize);
			RegQueryValueEx(hSubKey, "ModeCnt", 0, &dwType, (LPBYTE)&g_Setting.ModeCnt, &dwSize);
			RegQueryValueEx(hSubKey, "DeviceCnt", 0, &dwType, (LPBYTE)&g_Setting.DeviceCnt, &dwSize);
			RegQueryValueEx(hSubKey, "FrameSkip", 0, &dwType, (LPBYTE)&g_Setting.FrameSkip, &dwSize);
			RegQueryValueEx(hSubKey, "Filtering", 0, &dwType, (LPBYTE)&g_Setting.Filtering, &dwSize);
			dwType = REG_SZ;
			dwSize = 40;
			RegQueryValueEx(hSubKey, "DeviceName", 0, &dwType, (LPBYTE)g_Setting.DeviceName, &dwSize);
			dwType = REG_BINARY;
			dwSize = 16;
			RegQueryValueEx(hSubKey, "GuidDevice", 0, &dwType, (LPBYTE)&g_Setting.GuidDevice, &dwSize);
			RegQueryValueEx(hSubKey, "GuidDriver", 0, &dwType, (LPBYTE)&g_Setting.GuidDriver, &dwSize);
			RegCloseKey(hSubKey);
		}
		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Sound Setup", 0, KEY_QUERY_VALUE, &hSubKey) == ERROR_SUCCESS)
		{
			dwType = REG_DWORD;
			dwSize = 4;
			RegQueryValueEx(hSubKey, "Use3dSound", 0, &dwType, (LPBYTE)&g_Setting.Use3dSound, &dwSize);
			RegQueryValueEx(hSubKey, "SoundDriver", 0, &dwType, (LPBYTE)&g_Setting.SoundDriver, &dwSize);
			RegQueryValueEx(hSubKey, "SoundOutPut", 0, &dwType, (LPBYTE)&g_Setting.SoundOutPut, &dwSize);
			RegCloseKey(hSubKey);
		}
	}
	else
	{
		HKEY	hSubKey;

		dwDisposition = 0;
		if (RegCreateKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Video Setup", 0, NULL,
			REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hSubKey, &dwDisposition) == ERROR_SUCCESS)
		{
			RegSetValueEx(hSubKey, "isFullScreenMode", 0, REG_DWORD, (LPBYTE)&g_Setting.isFullScreenMode, 4);
			RegSetValueEx(hSubKey, "Width", 0, REG_DWORD, (LPBYTE)&g_Setting.Width, 4);
			RegSetValueEx(hSubKey, "Height", 0, REG_DWORD, (LPBYTE)&g_Setting.Height, 4);
			RegSetValueEx(hSubKey, "BitPerPixel", 0, REG_DWORD, (LPBYTE)&g_Setting.BitPerPixel, 4);
			RegSetValueEx(hSubKey, "ModeCnt", 0, REG_DWORD, (LPBYTE)&g_Setting.ModeCnt, 4);
			RegSetValueEx(hSubKey, "FrameSkip", 0, REG_DWORD, (LPBYTE)&g_Setting.FrameSkip, 4);
			RegSetValueEx(hSubKey, "Filtering", 0, REG_DWORD, (LPBYTE)&g_Setting.Filtering, 4);
			RegSetValueEx(hSubKey, "DeviceCnt", 0, REG_DWORD, (LPBYTE)&g_Setting.DeviceCnt, 4);
			RegSetValueEx(hSubKey, "DeviceName", 0, REG_SZ, (LPBYTE)g_Setting.DeviceName, 40);
			RegSetValueEx(hSubKey, "GuidDevice", 0, REG_BINARY, (LPBYTE)&g_Setting.GuidDevice, 16);
			RegSetValueEx(hSubKey, "GuidDriver", 0, REG_BINARY, (LPBYTE)&g_Setting.GuidDriver, 16);
			RegCloseKey(hSubKey);
		}
		// The sound values go to the Video Setup key here (Sound Setup is
		// only created by the Audio Setup dialog).
		if (RegCreateKeyEx(HKEY_LOCAL_MACHINE, "Software\\Gravity Soft\\Arcturus\\Video Setup", 0, NULL,
			REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &hSubKey, &dwDisposition) == ERROR_SUCCESS)
		{
			RegSetValueEx(hSubKey, "Use3dSound", 0, REG_DWORD, (LPBYTE)&g_Setting.Use3dSound, 4);
			RegSetValueEx(hSubKey, "SoundDriver", 0, REG_DWORD, (LPBYTE)&g_Setting.SoundDriver, 4);
			RegSetValueEx(hSubKey, "SoundOutPut", 0, REG_DWORD, (LPBYTE)&g_Setting.SoundOutPut, 4);
			RegCloseKey(hSubKey);
		}
	}
}

// Defined here: its initialiser and its vector constructor call (00402220,
// 00402230) sit between LoadSetting and InitInstance.
CVideoMode	g_VideoMode[40];

/////////////////////////////////////////////////////////////////////////////
// CSetUpApp initialization

// 00402260
BOOL CSetUpApp::InitInstance()
{
	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	Enable3dControlsStatic();	// Call this when linking to MFC statically
#endif

	CheckDevice();
	LoadSetting();

	CSetUpDlg dlg;
	m_pMainWnd = &dlg;
	int nResponse = dlg.DoModal();
	if (nResponse == IDOK)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with OK
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: Place code here to handle when the dialog is
		//  dismissed with Cancel
	}

	// Since the dialog has been closed, return FALSE so that we exit the
	//  application, rather than start the application's message pump.
	return FALSE;
}
