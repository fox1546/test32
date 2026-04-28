#include "framework.h"
#include "HexEdit.h"
#include <commdlg.h>

const TCHAR CHexEdit::m_szClassName[] = TEXT("HexEditControl");

CHexEdit* CHexEdit::GetThisFromHWND(HWND hWnd)
{
    return (CHexEdit*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
}

CHexEdit::CHexEdit()
    : m_hWnd(NULL)
    , m_hWndParent(NULL)
    , m_hInstance(NULL)
    , m_bModified(FALSE)
    , m_nCursorPos(0)
    , m_nCursorNibble(0)
    , m_nScrollPos(0)
    , m_nLinesPerPage(0)
    , m_hFont(NULL)
    , m_nFontHeight(0)
    , m_nCharWidth(0)
    , m_eEditMode(EDIT_HEX)
{
}

CHexEdit::~CHexEdit()
{
    if (m_hFont)
    {
        DeleteObject(m_hFont);
    }
    if (m_hWnd)
    {
        DestroyWindow(m_hWnd);
    }
}

BOOL CHexEdit::RegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = sizeof(CHexEdit*);
    wcex.hInstance = hInstance;
    wcex.hIcon = NULL;
    wcex.hCursor = LoadCursor(NULL, IDC_IBEAM);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = m_szClassName;
    wcex.hIconSm = NULL;

    return RegisterClassExW(&wcex) != 0;
}

HWND CHexEdit::Create(HWND hWndParent, HINSTANCE hInstance)
{
    m_hWndParent = hWndParent;
    m_hInstance = hInstance;

    m_hFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, TEXT("Consolas"));

    if (m_hFont)
    {
        HDC hdc = GetDC(hWndParent);
        HFONT hOldFont = (HFONT)SelectObject(hdc, m_hFont);
        TEXTMETRIC tm;
        GetTextMetrics(hdc, &tm);
        m_nFontHeight = tm.tmHeight + tm.tmExternalLeading;
        m_nCharWidth = tm.tmAveCharWidth;
        SelectObject(hdc, hOldFont);
        ReleaseDC(hWndParent, hdc);
    }

    m_hWnd = CreateWindowExW(WS_EX_CLIENTEDGE, m_szClassName, NULL,
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL,
        0, 0, 0, 0, hWndParent, NULL, hInstance, this);

    return m_hWnd;
}

LRESULT CALLBACK CHexEdit::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    CHexEdit* pThis = NULL;

    if (message == WM_CREATE)
    {
        LPCREATESTRUCT pcs = (LPCREATESTRUCT)lParam;
        pThis = (CHexEdit*)pcs->lpCreateParams;
        SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)pThis);
        pThis->m_hWnd = hWnd;
    }
    else
    {
        pThis = GetThisFromHWND(hWnd);
    }

    if (pThis)
    {
        switch (message)
        {
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            LRESULT result = pThis->OnPaint(hdc);
            EndPaint(hWnd, &ps);
            return result;
        }
        case WM_KEYDOWN:
            return pThis->OnKeyDown(wParam, lParam);
        case WM_CHAR:
            return pThis->OnChar(wParam, lParam);
        case WM_SETFOCUS:
            return pThis->OnSetFocus();
        case WM_KILLFOCUS:
            return pThis->OnKillFocus();
        case WM_SIZE:
            return pThis->OnSize(LOWORD(lParam), HIWORD(lParam));
        case WM_VSCROLL:
            return pThis->OnVScroll(wParam, lParam);
        case WM_MOUSEMOVE:
            return pThis->OnMouseMove(wParam, lParam);
        case WM_LBUTTONDOWN:
            return pThis->OnLButtonDown(wParam, lParam);
        case WM_SETCURSOR:
            return pThis->OnSetCursor((HWND)wParam, LOWORD(lParam), HIWORD(lParam));
        case WM_DESTROY:
            SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}

BOOL CHexEdit::LoadFile(const std::wstring& strFileName)
{
    HANDLE hFile = CreateFile(strFileName.c_str(), GENERIC_READ, FILE_SHARE_READ,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hFile == INVALID_HANDLE_VALUE)
    {
        return FALSE;
    }

    LARGE_INTEGER liFileSize;
    if (!GetFileSizeEx(hFile, &liFileSize))
    {
        CloseHandle(hFile);
        return FALSE;
    }

    std::vector<BYTE> vData;
    if (liFileSize.QuadPart > 0)
    {
        vData.resize((size_t)liFileSize.QuadPart);
        DWORD dwBytesRead;
        if (!ReadFile(hFile, vData.data(), (DWORD)liFileSize.QuadPart, &dwBytesRead, NULL))
        {
            CloseHandle(hFile);
            return FALSE;
        }
    }

    CloseHandle(hFile);

    m_vData = vData;
    m_strFileName = strFileName;
    m_bModified = FALSE;
    m_nCursorPos = 0;
    m_nCursorNibble = 0;
    m_nScrollPos = 0;

    UpdateScrollInfo();
    InvalidateRect(m_hWnd, NULL, TRUE);

    return TRUE;
}

BOOL CHexEdit::SaveFile(const std::wstring& strFileName)
{
    HANDLE hFile = CreateFile(strFileName.c_str(), GENERIC_WRITE, 0,
        NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

    if (hFile == INVALID_HANDLE_VALUE)
    {
        return FALSE;
    }

    if (!m_vData.empty())
    {
        DWORD dwBytesWritten;
        if (!WriteFile(hFile, m_vData.data(), (DWORD)m_vData.size(), &dwBytesWritten, NULL))
        {
            CloseHandle(hFile);
            return FALSE;
        }
    }

    CloseHandle(hFile);

    m_strFileName = strFileName;
    m_bModified = FALSE;

    return TRUE;
}

void CHexEdit::InsertByte(BYTE bValue)
{
    if (m_nCursorPos < 0)
    {
        m_nCursorPos = 0;
    }
    else if (m_nCursorPos > (int)m_vData.size())
    {
        m_nCursorPos = (int)m_vData.size();
    }

    if (m_nCursorPos >= (int)m_vData.size())
    {
        m_vData.push_back(bValue);
    }
    else
    {
        m_vData.insert(m_vData.begin() + m_nCursorPos, bValue);
    }

    m_bModified = TRUE;
    m_nCursorNibble = 0;

    UpdateScrollInfo();
    EnsureVisible();
    InvalidateRect(m_hWnd, NULL, TRUE);
}

void CHexEdit::DeleteByte()
{
    if (IsValidPos(m_nCursorPos))
    {
        m_vData.erase(m_vData.begin() + m_nCursorPos);
        m_bModified = TRUE;
        m_nCursorNibble = 0;

        if (m_nCursorPos >= (int)m_vData.size())
        {
            m_nCursorPos = (int)m_vData.size() - 1;
            if (m_nCursorPos < 0)
            {
                m_nCursorPos = 0;
            }
        }

        UpdateScrollInfo();
        EnsureVisible();
        InvalidateRect(m_hWnd, NULL, TRUE);
    }
}

void CHexEdit::SetData(const std::vector<BYTE>& data)
{
    m_vData = data;
    m_bModified = TRUE;
    m_nCursorPos = 0;
    m_nCursorNibble = 0;
    m_nScrollPos = 0;

    UpdateScrollInfo();
    InvalidateRect(m_hWnd, NULL, TRUE);
}

LRESULT CHexEdit::OnPaint(HDC hdc)
{
    HFONT hOldFont = (HFONT)SelectObject(hdc, m_hFont);

    RECT rcClient;
    GetClientRect(m_hWnd, &rcClient);

    int nClientWidth = rcClient.right - rcClient.left;
    int nClientHeight = rcClient.bottom - rcClient.top;

    m_nLinesPerPage = nClientHeight / m_nFontHeight;
    if (m_nLinesPerPage < 1)
    {
        m_nLinesPerPage = 1;
    }

    int nAddressChars = 10;
    int nHexChars = BYTES_PER_LINE * 3;
    int nAsciiChars = BYTES_PER_LINE;

    int nAddressWidth = nAddressChars * m_nCharWidth + 10;
    int nHexWidth = nHexChars * m_nCharWidth;
    int nAsciiWidth = nAsciiChars * m_nCharWidth;

    int nXAddress = 10;
    int nXHex = nXAddress + nAddressWidth;
    int nXAscii = nXHex + nHexWidth + 20;

    for (int i = 0; i < m_nLinesPerPage; i++)
    {
        int nLine = m_nScrollPos + i;
        int nY = i * m_nFontHeight;

        if (nLine < GetTotalLines())
        {
            DrawLine(hdc, nLine, nY);
        }
    }

    if (GetFocus() == m_hWnd && !m_vData.empty())
    {
        int nCursorLine = GetLineFromPos(m_nCursorPos);
        if (nCursorLine >= m_nScrollPos && nCursorLine < m_nScrollPos + m_nLinesPerPage)
        {
            int nDisplayLine = nCursorLine - m_nScrollPos;
            int nColumn = GetColumnFromPos(m_nCursorPos);
            int nY = nDisplayLine * m_nFontHeight;

            if (m_eEditMode == EDIT_HEX)
            {
                int nX = nXHex + (nColumn * 3 + m_nCursorNibble * 2) * m_nCharWidth;
                RECT rcCursor;
                rcCursor.left = nX;
                rcCursor.top = nY;
                rcCursor.right = nX + m_nCharWidth * 2;
                rcCursor.bottom = nY + m_nFontHeight;
                InvertRect(hdc, &rcCursor);
            }
            else
            {
                int nX = nXAscii + nColumn * m_nCharWidth;
                RECT rcCursor;
                rcCursor.left = nX;
                rcCursor.top = nY;
                rcCursor.right = nX + m_nCharWidth;
                rcCursor.bottom = nY + m_nFontHeight;
                InvertRect(hdc, &rcCursor);
            }
        }
    }

    SelectObject(hdc, hOldFont);
    return 0;
}

void CHexEdit::DrawLine(HDC hdc, int nLine, int nY)
{
    int nAddressChars = 10;
    int nHexChars = BYTES_PER_LINE * 3;
    int nAsciiChars = BYTES_PER_LINE;

    int nAddressWidth = nAddressChars * m_nCharWidth + 10;
    int nHexWidth = nHexChars * m_nCharWidth;

    int nXAddress = 10;
    int nXHex = nXAddress + nAddressWidth;
    int nXAscii = nXHex + nHexWidth + 20;

    TCHAR szAddress[32];
    StringCchPrintf(szAddress, _countof(szAddress), TEXT("%08X:"), nLine * BYTES_PER_LINE);
    TextOut(hdc, nXAddress, nY, szAddress, (int)_tcslen(szAddress));

    int nStartPos = nLine * BYTES_PER_LINE;
    TCHAR szHex[64];
    TCHAR szAscii[32];

    for (int i = 0; i < BYTES_PER_LINE; i++)
    {
        int nPos = nStartPos + i;
        if (nPos < (int)m_vData.size())
        {
            BYTE b = m_vData[nPos];
            StringCchPrintf(szHex, _countof(szHex), TEXT("%02X "), b);
            TextOut(hdc, nXHex + i * 3 * m_nCharWidth, nY, szHex, 3);

            BYTE ch = (b >= 32 && b < 127) ? b : '.';
            szAscii[i] = ch;
        }
        else
        {
            TextOut(hdc, nXHex + i * 3 * m_nCharWidth, nY, TEXT("   "), 3);
            szAscii[i] = ' ';
        }
    }
    szAscii[BYTES_PER_LINE] = 0;
    TextOut(hdc, nXAscii, nY, szAscii, BYTES_PER_LINE);
}

void CHexEdit::UpdateScrollInfo()
{
    SCROLLINFO si;
    si.cbSize = sizeof(SCROLLINFO);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = GetTotalLines() - 1;
    si.nPage = m_nLinesPerPage;
    si.nPos = m_nScrollPos;

    SetScrollInfo(m_hWnd, SB_VERT, &si, TRUE);
}

void CHexEdit::EnsureVisible()
{
    int nCursorLine = GetLineFromPos(m_nCursorPos);

    if (nCursorLine < m_nScrollPos)
    {
        m_nScrollPos = nCursorLine;
    }
    else if (nCursorLine >= m_nScrollPos + m_nLinesPerPage)
    {
        m_nScrollPos = nCursorLine - m_nLinesPerPage + 1;
    }

    if (m_nScrollPos < 0)
    {
        m_nScrollPos = 0;
    }

    UpdateScrollInfo();
}

void CHexEdit::MoveCursor(int nNewPos, int nNewNibble)
{
    if (m_vData.empty())
    {
        m_nCursorPos = 0;
        m_nCursorNibble = 0;
        return;
    }

    if (nNewPos < 0)
    {
        nNewPos = 0;
    }
    else if (nNewPos >= (int)m_vData.size())
    {
        nNewPos = (int)m_vData.size() - 1;
    }

    m_nCursorPos = nNewPos;
    m_nCursorNibble = nNewNibble;

    EnsureVisible();
    InvalidateRect(m_hWnd, NULL, TRUE);
}

void CHexEdit::SetEditMode(EditMode mode)
{
    if (m_eEditMode != mode)
    {
        m_eEditMode = mode;
        InvalidateRect(m_hWnd, NULL, TRUE);
    }
}

LRESULT CHexEdit::OnKeyDown(WPARAM wParam, LPARAM lParam)
{
    switch (wParam)
    {
    case VK_LEFT:
        if (m_eEditMode == EDIT_HEX && m_nCursorNibble == 1)
        {
            m_nCursorNibble = 0;
            InvalidateRect(m_hWnd, NULL, TRUE);
        }
        else
        {
            MoveCursor(m_nCursorPos - 1, 1);
        }
        return 0;

    case VK_RIGHT:
        if (m_eEditMode == EDIT_HEX && m_nCursorNibble == 0)
        {
            m_nCursorNibble = 1;
            InvalidateRect(m_hWnd, NULL, TRUE);
        }
        else
        {
            MoveCursor(m_nCursorPos + 1, 0);
        }
        return 0;

    case VK_UP:
        MoveCursor(m_nCursorPos - BYTES_PER_LINE, m_nCursorNibble);
        return 0;

    case VK_DOWN:
        MoveCursor(m_nCursorPos + BYTES_PER_LINE, m_nCursorNibble);
        return 0;

    case VK_PRIOR:
        MoveCursor(m_nCursorPos - m_nLinesPerPage * BYTES_PER_LINE, m_nCursorNibble);
        return 0;

    case VK_NEXT:
        MoveCursor(m_nCursorPos + m_nLinesPerPage * BYTES_PER_LINE, m_nCursorNibble);
        return 0;

    case VK_HOME:
        if (GetKeyState(VK_CONTROL) < 0)
        {
            MoveCursor(0, 0);
        }
        else
        {
            int nLineStart = GetLineFromPos(m_nCursorPos) * BYTES_PER_LINE;
            MoveCursor(nLineStart, 0);
        }
        return 0;

    case VK_END:
        if (GetKeyState(VK_CONTROL) < 0)
        {
            MoveCursor((int)m_vData.size() - 1, 1);
        }
        else
        {
            int nLineEnd = (GetLineFromPos(m_nCursorPos) + 1) * BYTES_PER_LINE - 1;
            if (nLineEnd >= (int)m_vData.size())
            {
                nLineEnd = (int)m_vData.size() - 1;
            }
            MoveCursor(nLineEnd, 1);
        }
        return 0;

    case VK_TAB:
        SetEditMode(m_eEditMode == EDIT_HEX ? EDIT_ASCII : EDIT_HEX);
        return 0;

    default:
        break;
    }

    return DefWindowProc(m_hWnd, WM_KEYDOWN, wParam, lParam);
}

LRESULT CHexEdit::OnChar(WPARAM wParam, LPARAM lParam)
{
    if (m_vData.empty())
    {
        return 0;
    }

    if (m_eEditMode == EDIT_HEX)
    {
        BYTE nibble = 0;
        if (wParam >= '0' && wParam <= '9')
        {
            nibble = (BYTE)(wParam - '0');
        }
        else if (wParam >= 'A' && wParam <= 'F')
        {
            nibble = (BYTE)(wParam - 'A' + 10);
        }
        else if (wParam >= 'a' && wParam <= 'f')
        {
            nibble = (BYTE)(wParam - 'a' + 10);
        }
        else
        {
            return 0;
        }

        if (IsValidPos(m_nCursorPos))
        {
            BYTE& b = m_vData[m_nCursorPos];
            if (m_nCursorNibble == 0)
            {
                b = (BYTE)((b & 0x0F) | (nibble << 4));
                m_nCursorNibble = 1;
            }
            else
            {
                b = (BYTE)((b & 0xF0) | nibble);
                m_nCursorNibble = 0;
                if (m_nCursorPos < (int)m_vData.size() - 1)
                {
                    m_nCursorPos++;
                }
            }
            m_bModified = TRUE;
            InvalidateRect(m_hWnd, NULL, TRUE);
        }
    }
    else
    {
        if (IsValidPos(m_nCursorPos) && wParam >= 32 && wParam < 127)
        {
            m_vData[m_nCursorPos] = (BYTE)wParam;
            m_bModified = TRUE;
            if (m_nCursorPos < (int)m_vData.size() - 1)
            {
                m_nCursorPos++;
            }
            InvalidateRect(m_hWnd, NULL, TRUE);
        }
    }

    return 0;
}

LRESULT CHexEdit::OnSetFocus()
{
    InvalidateRect(m_hWnd, NULL, TRUE);
    return 0;
}

LRESULT CHexEdit::OnKillFocus()
{
    InvalidateRect(m_hWnd, NULL, TRUE);
    return 0;
}

LRESULT CHexEdit::OnSize(int cx, int cy)
{
    m_nLinesPerPage = cy / m_nFontHeight;
    if (m_nLinesPerPage < 1)
    {
        m_nLinesPerPage = 1;
    }
    UpdateScrollInfo();
    return 0;
}

LRESULT CHexEdit::OnVScroll(WPARAM wParam, LPARAM lParam)
{
    int nNewPos = m_nScrollPos;

    switch (LOWORD(wParam))
    {
    case SB_LINEUP:
        nNewPos = m_nScrollPos - 1;
        break;

    case SB_LINEDOWN:
        nNewPos = m_nScrollPos + 1;
        break;

    case SB_PAGEUP:
        nNewPos = m_nScrollPos - m_nLinesPerPage;
        break;

    case SB_PAGEDOWN:
        nNewPos = m_nScrollPos + m_nLinesPerPage;
        break;

    case SB_THUMBTRACK:
        nNewPos = HIWORD(wParam);
        break;

    case SB_TOP:
        nNewPos = 0;
        break;

    case SB_BOTTOM:
        nNewPos = GetTotalLines() - 1;
        break;

    default:
        break;
    }

    if (nNewPos < 0)
    {
        nNewPos = 0;
    }
    if (nNewPos > GetTotalLines() - 1)
    {
        nNewPos = GetTotalLines() - 1;
    }

    if (nNewPos != m_nScrollPos)
    {
        m_nScrollPos = nNewPos;
        UpdateScrollInfo();
        InvalidateRect(m_hWnd, NULL, TRUE);
    }

    return 0;
}

LRESULT CHexEdit::OnMouseMove(WPARAM wParam, LPARAM lParam)
{
    return 0;
}

LRESULT CHexEdit::OnLButtonDown(WPARAM wParam, LPARAM lParam)
{
    SetFocus(m_hWnd);

    int nX = LOWORD(lParam);
    int nY = HIWORD(lParam);

    int nAddressChars = 10;
    int nHexChars = BYTES_PER_LINE * 3;

    int nAddressWidth = nAddressChars * m_nCharWidth + 10;
    int nHexWidth = nHexChars * m_nCharWidth;

    int nXAddress = 10;
    int nXHex = nXAddress + nAddressWidth;
    int nXAscii = nXHex + nHexWidth + 20;

    int nLine = m_nScrollPos + (nY / m_nFontHeight);
    int nPos = nLine * BYTES_PER_LINE;

    if (nX >= nXHex && nX < nXAscii)
    {
        int nColumn = (nX - nXHex) / (3 * m_nCharWidth);
        int nNibbleX = (nX - nXHex) % (3 * m_nCharWidth);
        int nNibble = 0;
        if (nNibbleX >= m_nCharWidth * 2)
        {
            nNibble = 1;
        }
        else
        {
            nNibble = 0;
        }
        nPos += nColumn;
        m_eEditMode = EDIT_HEX;
        MoveCursor(nPos, nNibble);
    }
    else if (nX >= nXAscii)
    {
        int nColumn = (nX - nXAscii) / m_nCharWidth;
        nPos += nColumn;
        m_eEditMode = EDIT_ASCII;
        MoveCursor(nPos, 0);
    }

    return 0;
}

LRESULT CHexEdit::OnSetCursor(HWND hWndCursor, UINT nHitTest, UINT message)
{
    if (nHitTest == HTCLIENT)
    {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(m_hWnd, &pt);

        int nAddressChars = 10;
        int nHexChars = BYTES_PER_LINE * 3;

        int nAddressWidth = nAddressChars * m_nCharWidth + 10;
        int nHexWidth = nHexChars * m_nCharWidth;

        int nXAddress = 10;
        int nXHex = nXAddress + nAddressWidth;

        if (pt.x >= nXHex)
        {
            SetCursor(LoadCursor(NULL, IDC_IBEAM));
            return TRUE;
        }
        else
        {
            SetCursor(LoadCursor(NULL, IDC_ARROW));
            return TRUE;
        }
    }

    return DefWindowProc(m_hWnd, WM_SETCURSOR, (WPARAM)hWndCursor, MAKELPARAM(nHitTest, message));
}
