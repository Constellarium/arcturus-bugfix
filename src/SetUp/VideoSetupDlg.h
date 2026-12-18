#if !defined(AFX_VIDEOSETUPDLG_H__INCLUDED_)
#define AFX_VIDEOSETUPDLG_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// VideoSetupDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CVideoSetupDlg dialog ("Video Setup", IDD 131)

class CVideoSetupDlg : public CDialog
{
// Construction
public:
	CVideoSetupDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CVideoSetupDlg)
	enum { IDD = IDD_VIDEO_SETUP };
	CComboBox	m_comboMode;
	CComboBox	m_comboDevice;
	BOOL	m_bFiltering;
	BOOL	m_bFrameSkip;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CVideoSetupDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CVideoSetupDlg)
	virtual void OnOK();
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangeComboDevice();
	afx_msg void OnSelchangeComboMode();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_VIDEOSETUPDLG_H__INCLUDED_)
