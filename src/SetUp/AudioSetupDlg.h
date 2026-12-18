#if !defined(AFX_AUDIOSETUPDLG_H__INCLUDED_)
#define AFX_AUDIOSETUPDLG_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// AudioSetupDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CAudioSetupDlg dialog ("Audio Setup", IDD 132)

class CAudioSetupDlg : public CDialog
{
// Construction
public:
	CAudioSetupDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CAudioSetupDlg)
	enum { IDD = IDD_AUDIO_SETUP };
	CButton	m_check3dSound;
	CComboBox	m_comboOutput;
	CComboBox	m_comboDriver;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAudioSetupDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CAudioSetupDlg)
	virtual void OnOK();
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangeComboOutput();
	afx_msg void OnSelchangeComboDriver();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_AUDIOSETUPDLG_H__INCLUDED_)
