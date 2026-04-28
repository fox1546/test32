#include "framework.h"
#include "mfc_demo.h"
#include "HexEdit.h"
#include <commdlg.h>
#include <strsafe.h>
#include <string>

#define MAX_LOADSTRING 100

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

CHexEdit* g_pHexEdit = NULL;

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);
std::wstring ShowOpenDialog(HWND hWnd);
std::wstring ShowSaveDialog(HWND hWnd);
void UpdateWindowTitle(HWND hWnd);
BOOL CheckModified(HWND hWnd);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    g_pHexEdit = new CHexEdit();
    g_pHexEdit->RegisterClass(hInstance);

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    g_pHexEdit->Create(hWnd, hInstance);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        switch (wmId)
        {
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;

        case IDM_OPEN:
        {
            if (CheckModified(hWnd))
            {
                std::wstring strFileName = ShowOpenDialog(hWnd);
                if (!strFileName.empty())
                {
                    if (g_pHexEdit->LoadFile(strFileName))
                    {
                        UpdateWindowTitle(hWnd);
                    }
                    else
                    {
                        MessageBox(hWnd, TEXT("无法打开文件！"), TEXT("错误"), MB_ICONERROR);
                    }
                }
            }
            break;
        }

        case IDM_SAVE:
        {
            if (g_pHexEdit->GetFileName().empty())
            {
                SendMessage(hWnd, WM_COMMAND, IDM_SAVEAS, 0);
            }
            else
            {
                if (g_pHexEdit->SaveFile(g_pHexEdit->GetFileName()))
                {
                    UpdateWindowTitle(hWnd);
                }
                else
                {
                    MessageBox(hWnd, TEXT("无法保存文件！"), TEXT("错误"), MB_ICONERROR);
                }
            }
            break;
        }

        case IDM_SAVEAS:
        {
            std::wstring strFileName = ShowSaveDialog(hWnd);
            if (!strFileName.empty())
            {
                if (g_pHexEdit->SaveFile(strFileName))
                {
                    UpdateWindowTitle(hWnd);
                }
                else
                {
                    MessageBox(hWnd, TEXT("无法保存文件！"), TEXT("错误"), MB_ICONERROR);
                }
            }
            break;
        }

        case IDM_INSERT:
        {
            g_pHexEdit->InsertByte(0x00);
            UpdateWindowTitle(hWnd);
            break;
        }

        case IDM_DELETE:
        {
            g_pHexEdit->DeleteByte();
            UpdateWindowTitle(hWnd);
            break;
        }

        case IDM_EXIT:
        {
            if (CheckModified(hWnd))
            {
                DestroyWindow(hWnd);
            }
            break;
        }

        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;

    case WM_SIZE:
    {
        RECT rcClient;
        GetClientRect(hWnd, &rcClient);
        if (g_pHexEdit)
        {
            MoveWindow(g_pHexEdit->GetHWND(), 0, 0,
                rcClient.right - rcClient.left,
                rcClient.bottom - rcClient.top, TRUE);
        }
        break;
    }

    case WM_SETFOCUS:
    {
        if (g_pHexEdit && g_pHexEdit->GetHWND())
        {
            SetFocus(g_pHexEdit->GetHWND());
        }
        break;
    }

    case WM_CLOSE:
    {
        if (CheckModified(hWnd))
        {
            DestroyWindow(hWnd);
        }
        break;
    }

    case WM_DESTROY:
    {
        if (g_pHexEdit)
        {
            delete g_pHexEdit;
            g_pHexEdit = NULL;
        }
        PostQuitMessage(0);
        break;
    }

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

std::wstring ShowOpenDialog(HWND hWnd)
{
    OPENFILENAME ofn;
    TCHAR szFileName[MAX_PATH] = { 0 };
    TCHAR szFilter[] = TEXT("所有文件\0*.*\0二进制文件\0*.bin;*.dat\0文本文件\0*.txt\0\0");

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = szFilter;
    ofn.lpstrFile = szFileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_PATHMUSTEXIST;
    ofn.lpstrTitle = TEXT("打开文件");

    if (GetOpenFileName(&ofn))
    {
        return std::wstring(szFileName);
    }
    return std::wstring();
}

std::wstring ShowSaveDialog(HWND hWnd)
{
    OPENFILENAME ofn;
    TCHAR szFileName[MAX_PATH] = { 0 };
    TCHAR szFilter[] = TEXT("所有文件\0*.*\0二进制文件\0*.bin;*.dat\0文本文件\0*.txt\0\0");

    if (g_pHexEdit && !g_pHexEdit->GetFileName().empty())
    {
        StringCchCopy(szFileName, MAX_PATH, g_pHexEdit->GetFileName().c_str());
    }

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFilter = szFilter;
    ofn.lpstrFile = szFileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_PATHMUSTEXIST;
    ofn.lpstrTitle = TEXT("另存为");

    if (GetSaveFileName(&ofn))
    {
        return std::wstring(szFileName);
    }
    return std::wstring();
}

void UpdateWindowTitle(HWND hWnd)
{
    std::wstring strTitle;

    if (g_pHexEdit)
    {
        if (!g_pHexEdit->GetFileName().empty())
        {
            size_t nPos = g_pHexEdit->GetFileName().find_last_of(L"\\/");
            if (nPos != std::wstring::npos)
            {
                strTitle = g_pHexEdit->GetFileName().substr(nPos + 1);
            }
            else
            {
                strTitle = g_pHexEdit->GetFileName();
            }
        }
        else
        {
            strTitle = TEXT("无标题");
        }

        if (g_pHexEdit->IsModified())
        {
            strTitle += TEXT(" *");
        }

        strTitle += TEXT(" - ");
    }

    strTitle += szTitle;
    SetWindowText(hWnd, strTitle.c_str());
}

BOOL CheckModified(HWND hWnd)
{
    if (g_pHexEdit && g_pHexEdit->IsModified())
    {
        int nResult = MessageBox(hWnd,
            TEXT("文件已修改，是否保存更改？"),
            TEXT("确认"),
            MB_YESNOCANCEL | MB_ICONQUESTION);

        if (nResult == IDYES)
        {
            SendMessage(hWnd, WM_COMMAND, IDM_SAVE, 0);
            return TRUE;
        }
        else if (nResult == IDNO)
        {
            return TRUE;
        }
        else
        {
            return FALSE;
        }
    }
    return TRUE;
}
