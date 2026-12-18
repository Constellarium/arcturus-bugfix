#if !defined(AFX_KEYSETUPDLG_H__INCLUDED_)
#define AFX_KEYSETUPDLG_H__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// KeySetupDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CKeySetupDlg dialog ("Key Setup", IDD 133: only OK and Cancel)

class CKeySetupDlg : public CDialog
{
// Construction
public:
	CKeySetupDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CKeySetupDlg)
	enum { IDD = IDD_KEY_SETUP };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CKeySetupDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CKeySetupDlg)
		// NOTE: the ClassWizard will add member functions here
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_KEYSETUPDLG_H__INCLUDED_)
