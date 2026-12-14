// display_2.cpp - the "Select new Direct3D Driver" dialog.
//
// Part of the d3denum code, which follows the DirectX 6 SDK sample
// framework. The dialog is built in memory (there is no dialog
// resource) and is never shown: its only caller is itself never called.
//
// The local names are the ones the frame layout asks for; they are also
// the names of the SDK sample.

#include "Common.h"
#include "D3DEnum.h"

// The control ids of the dialog.
#define IDC_DRIVER_COMBO    1000
#define IDC_DEVICE_COMBO    1001
#define IDC_MODE_COMBO      1002

// Build the dialog template: 179 x 84 dialog units, OK and Cancel, three
// combo boxes and their labels. The caller frees it.
DLGTEMPLATE* __cdecl _BuildDriverSelectTemplate()
{
    // 50 DLGTEMPLATE structures (900 bytes) are more than enough.
    DLGTEMPLATE* pDlgTemplate = new DLGTEMPLATE[50];
    if (NULL == pDlgTemplate)
        return NULL;
    ZeroMemory(pDlgTemplate, 50 * sizeof(DLGTEMPLATE));

    DLGTEMPLATE* pdt     = pDlgTemplate;
    pdt->style           = DS_MODALFRAME | DS_NOIDLEMSG | DS_SETFOREGROUND |
                           DS_3DLOOK | DS_CENTER | WS_POPUP | WS_VISIBLE |
                           WS_CAPTION | WS_SYSMENU | DS_SETFONT;
    pdt->dwExtendedStyle = 0L;
    pdt->cdit            = 8;
    pdt->x               = 0;
    pdt->y               = 0;
    pdt->cx              = 179;
    pdt->cy              = 84;

    // No menu, the default class, the title, then the font.
    WORD* pw = (WORD*)(++pdt);
    *pw++ = L'\0';
    *pw++ = L'\0';
    _CopyStringToWideChar((WCHAR**)&pw, TEXT("Select new Direct3D Driver"));
    *pw++ = 8;
    _CopyStringToWideChar((WCHAR**)&pw, TEXT("Arial"));

    _AddDlgItemTemplate(&pw, WS_TABSTOP, 65, 65, 51, 14, IDOK,
                        TEXT("BUTTON"), TEXT("OK"));
    _AddDlgItemTemplate(&pw, WS_TABSTOP, 123, 65, 51, 14, IDCANCEL,
                        TEXT("BUTTON"), TEXT("Cancel"));
    _AddDlgItemTemplate(&pw, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                        36, 5, 138, 45, IDC_DRIVER_COMBO,
                        TEXT("COMBOBOX"), TEXT(""));
    _AddDlgItemTemplate(&pw, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                        36, 24, 138, 45, IDC_DEVICE_COMBO,
                        TEXT("COMBOBOX"), TEXT(""));
    _AddDlgItemTemplate(&pw, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
                        36, 44, 138, 45, IDC_MODE_COMBO,
                        TEXT("COMBOBOX"), TEXT(""));
    _AddDlgItemTemplate(&pw, 0, 5, 5, 22, 13, 0xffff,
                        TEXT("STATIC"), TEXT("Driver:"));
    _AddDlgItemTemplate(&pw, 0, 5, 24, 25, 13, 0xffff,
                        TEXT("STATIC"), TEXT("Device:"));
    _AddDlgItemTemplate(&pw, 0, 5, 44, 22, 13, 0xffff,
                        TEXT("STATIC"), TEXT("Mode:"));

    return pDlgTemplate;
}

// Copy an ANSI string to *pstrOut as a wide string with its terminator,
// and move *pstrOut past it.
VOID __fastcall _CopyStringToWideChar(WCHAR** pstrOut, TCHAR* strIn)
{
    DWORD dwLen = lstrlen(strIn);
    WCHAR* strOut = *pstrOut;

    dwLen = MultiByteToWideChar(CP_ACP, 0, strIn, dwLen, strOut, dwLen);
    strOut[dwLen++] = L'\0';

    *pstrOut += dwLen;
}

// Append one control to the template at *ppw: a DWORD-aligned
// DLGITEMTEMPLATE, the class and the caption, and an empty
// creation-data word.
VOID __fastcall _AddDlgItemTemplate(WORD** ppw, DWORD dwStyle,
                                           SHORT x, SHORT y, SHORT cx,
                                           SHORT cy, WORD id,
                                           TCHAR* strClassName,
                                           TCHAR* strTitle)
{
    DLGITEMTEMPLATE* pdit = (DLGITEMTEMPLATE*)((((DWORD)*ppw + 3) >> 2) << 2);

    pdit->style           = dwStyle | WS_CHILD | WS_VISIBLE;
    pdit->dwExtendedStyle = 0L;
    pdit->x               = x;
    pdit->y               = y;
    pdit->cx              = cx;
    pdit->cy              = cy;
    pdit->id              = id;

    *ppw = (WORD*)(++pdit);

    _CopyStringToWideChar((WCHAR**)ppw, strClassName);
    _CopyStringToWideChar((WCHAR**)ppw, strTitle);

    (*ppw)++;
}

// The dialog procedure. The selection is kept in variables while
// the dialog is open and written back to the driver list on OK.
BOOL CALLBACK _DriverSelectProc(HWND hDlg, UINT msg, WPARAM wParam,
                       LPARAM lParam)
{
    static D3DEnum_DriverInfo* pOldDriver;
    static D3DEnum_DeviceInfo* pOldDevice;
    static D3DEnum_ModeInfo*   pOldMode;
    static BOOL                bOldWindowed;
    static D3DEnum_DriverInfo* pDriver;
    static D3DEnum_DeviceInfo* pDevice;
    static D3DEnum_ModeInfo*   pMode;
    static BOOL                bWindowed;

    if (WM_INITDIALOG == msg)
    {
        // Start from the current driver, device, mode and windowed flag.
        // The fill below is given the addresses of the "old" copies,
        // while every later fill uses the working copies. Both hold the
        // same values at this point, so the dialog looks the same.
        pDriver = pOldDriver = g_pCurrentDriver;
        pDevice = pOldDevice = pOldDriver->pCurrentDevice;
        pMode = pOldMode = pOldDevice->pCurrentMode;
        bWindowed = bOldWindowed = pOldDevice->bWindowed;

        _UpdateComboBoxesContent(hDlg, &pOldDriver, &pOldDevice, &pOldMode,
                                 bOldWindowed);
        return TRUE;
    }
    else if (WM_COMMAND == msg)
    {
        if (IDOK == LOWORD(wParam))
        {
            g_pCurrentDriver = pDriver;
            g_pCurrentDriver->pCurrentDevice = pDevice;
            g_pCurrentDriver->pCurrentDevice->pCurrentMode = pMode;
            g_pCurrentDriver->pCurrentDevice->bWindowed = bWindowed;

            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        else if (IDCANCEL == LOWORD(wParam))
        {
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        else if (CBN_SELENDOK == HIWORD(wParam))
        {
            DWORD dwIndex = SendMessage((HWND)lParam, CB_GETCURSEL, 0, 0);
            DWORD dwData  = SendMessage((HWND)lParam, CB_GETITEMDATA, dwIndex, 0);
            if (CB_ERR == dwIndex)
                return TRUE;

            switch (LOWORD(wParam))
            {
                case IDC_DRIVER_COMBO:
                    if (dwData && dwData != (DWORD)pDriver)
                    {
                        pDriver   = (D3DEnum_DriverInfo*)dwData;
                        pDevice   = pDriver->pCurrentDevice;
                        pMode     = pDevice->pCurrentMode;
                        bWindowed = pDevice->bWindowed;
                    }
                    break;

                case IDC_DEVICE_COMBO:
                    if (dwData && dwData != (DWORD)pDevice)
                    {
                        pDevice   = (D3DEnum_DeviceInfo*)dwData;
                        pMode     = pDevice->pCurrentMode;
                        bWindowed = pDevice->bWindowed;
                    }
                    break;

                case IDC_MODE_COMBO:
                    if (dwData)
                    {
                        pMode     = (D3DEnum_ModeInfo*)dwData;
                        bWindowed = FALSE;
                    }
                    else
                        bWindowed = TRUE;
                    break;
            }

            _UpdateComboBoxesContent(hDlg, &pDriver, &pDevice, &pMode,
                                     bWindowed);
            return TRUE;
        }
    }

    return FALSE;
}

// Fill the three combo boxes: every driver, the devices of the chosen
// driver, then "Windowed mode" (when the driver can render to a window)
// and the full-screen modes of the chosen device. The current entries
// are selected.
VOID __fastcall _UpdateComboBoxesContent(HWND hDlg,
                                                D3DEnum_DriverInfo** ppCurrentDriver,
                                                D3DEnum_DeviceInfo** ppCurrentDevice,
                                                D3DEnum_ModeInfo** ppCurrentMode,
                                                BOOL bWindowed)
{
    if (NULL == ppCurrentDriver || NULL == ppCurrentDevice || NULL == ppCurrentMode)
        return;

    if (NULL == *ppCurrentDriver)
        *ppCurrentDriver = D3DEnum_GetFirstDriver();
    if (NULL == *ppCurrentDevice)
        *ppCurrentDevice = (*ppCurrentDriver)->pFirstDevice;

    SendDlgItemMessage(hDlg, IDC_DRIVER_COMBO, CB_RESETCONTENT, 0, 0);
    SendDlgItemMessage(hDlg, IDC_DEVICE_COMBO, CB_RESETCONTENT, 0, 0);
    SendDlgItemMessage(hDlg, IDC_MODE_COMBO,   CB_RESETCONTENT, 0, 0);

    D3DEnum_DriverInfo* pDriver;
    D3DEnum_DeviceInfo* pDevice;
    D3DEnum_ModeInfo*   pMode;

    for (pDriver = D3DEnum_GetFirstDriver(); pDriver; pDriver = pDriver->pNext)
    {
        DWORD dwItem = SendDlgItemMessage(hDlg, IDC_DRIVER_COMBO,
                                          CB_ADDSTRING, 0,
                                          (LPARAM)pDriver->strDesc);
        SendDlgItemMessage(hDlg, IDC_DRIVER_COMBO, CB_SETITEMDATA,
                           dwItem, (LPARAM)pDriver);
        if (pDriver == *ppCurrentDriver)
            SendDlgItemMessage(hDlg, IDC_DRIVER_COMBO, CB_SETCURSEL,
                               dwItem, 0);
    }

    for (pDevice = (*ppCurrentDriver)->pFirstDevice; pDevice; pDevice = pDevice->pNext)
    {
        DWORD dwItem = SendDlgItemMessage(hDlg, IDC_DEVICE_COMBO,
                                          CB_ADDSTRING, 0,
                                          (LPARAM)pDevice->strName);
        SendDlgItemMessage(hDlg, IDC_DEVICE_COMBO, CB_SETITEMDATA,
                           dwItem, (LPARAM)pDevice);
        if (pDevice == *ppCurrentDevice)
            SendDlgItemMessage(hDlg, IDC_DEVICE_COMBO, CB_SETCURSEL,
                               dwItem, 0);
    }

    // Windowed rendering is offered for the primary display only.
    if ((*ppCurrentDriver)->ddDriverCaps.dwCaps2 & DDCAPS2_CANRENDERWINDOWED)
    {
        if (NULL == (*ppCurrentDriver)->pGUID &&
            (*ppCurrentDevice)->bCompatibleWithDesktop)
        {
            DWORD dwItem = SendDlgItemMessage(hDlg, IDC_MODE_COMBO,
                                              CB_ADDSTRING, 0,
                                              (LPARAM)TEXT("Windowed mode"));
            SendDlgItemMessage(hDlg, IDC_MODE_COMBO, CB_SETITEMDATA,
                               dwItem, 0);
            if (bWindowed)
                SendDlgItemMessage(hDlg, IDC_MODE_COMBO, CB_SETCURSEL,
                                   dwItem, 0);
        }
    }

    for (pMode = (*ppCurrentDevice)->pFirstMode; pMode; pMode = pMode->pNext)
    {
        DWORD dwItem = SendDlgItemMessage(hDlg, IDC_MODE_COMBO,
                                          CB_ADDSTRING, 0,
                                          (LPARAM)pMode->strDesc);
        SendDlgItemMessage(hDlg, IDC_MODE_COMBO, CB_SETITEMDATA,
                           dwItem, (LPARAM)pMode);
        if (FALSE == bWindowed && pMode == *ppCurrentMode)
            SendDlgItemMessage(hDlg, IDC_MODE_COMBO, CB_SETCURSEL,
                               dwItem, 0);
    }
}

