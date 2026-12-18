// SetUpDlg.h : header file
//

#if !defined(AFX_SETUPDLG_H__INCLUDED_)
#define AFX_SETUPDLG_H__INCLUDED_

#include "AudioSetupDlg.h"
#include "VideoSetupDlg.h"
#include "KeySetupDlg.h"

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// CSetUpDlg dialog

class CSetUpDlg : public CDialog
{
// Construction
public:
	CSetUpDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	//{{AFX_DATA(CSetUpDlg)
	enum { IDD = IDD_SETUP_DIALOG };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA

	CAudioSetupDlg	m_AudioSetupDlg;	// +05C
	CVideoSetupDlg	m_VideoSetupDlg;	// +16C
	CKeySetupDlg	m_KeySetupDlg;		// +248

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSetUpDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	HICON m_hIcon;						// +2A4

	// Generated message map functions
	//{{AFX_MSG(CSetUpDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	virtual void OnOK();
	afx_msg void OnButtonKey();
	afx_msg void OnButtonAudio();
	afx_msg void OnButtonVideo();
	virtual void OnCancel();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SETUPDLG_H__INCLUDED_)
