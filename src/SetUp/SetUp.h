// SetUp.h : main header file for the SETUP application
//

#if !defined(AFX_SETUP_H__INCLUDED_)
#define AFX_SETUP_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// The settings the game reads from HKLM\Software\Gravity Soft\Arcturus
// (inferred names; the value names are the registry's). One instance,
// g_Setting (00423CE8).

struct CSetting
{
	GUID	GuidDevice;			// +00 "GuidDevice"
	GUID	GuidDriver;			// +10 "GuidDriver"
	char	DeviceName[40];		// +20 "DeviceName"
	DWORD	isFullScreenMode;	// +48
	DWORD	Width;				// +4C
	DWORD	Height;				// +50
	DWORD	BitPerPixel;		// +54
	DWORD	DeviceCnt;			// +58 index of the device in the list
	DWORD	ModeCnt;			// +5C index of the mode in the combo box
	DWORD	FrameSkip;			// +60
	DWORD	Filtering;			// +64
	DWORD	Use3dSound;			// +68
	DWORD	SoundOutPut;		// +6C an FSOUND_OUTPUT_ value
	DWORD	SoundDriver;		// +70

	void	SetDefault();		// 00401C00
};

// A display mode for the mode combo box (entry 0 is "Window Mode").
struct CVideoMode
{
	DWORD	Width;
	DWORD	Height;
	DWORD	BitPerPixel;

	CVideoMode() { Width = 640; Height = 480; BitPerPixel = 16; }
};

extern CSetting		g_Setting;
extern CVideoMode	g_VideoMode[40];

/////////////////////////////////////////////////////////////////////////////
// CSetUpApp:
// See SetUp.cpp for the implementation of this class
//

class CSetUpApp : public CWinApp
{
public:
	CSetUpApp();
	BOOL	CheckDevice();
	void	LoadSetting();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSetUpApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// Implementation

	//{{AFX_MSG(CSetUpApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SETUP_H__INCLUDED_)
