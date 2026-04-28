#pragma once

#include <windows.h>
#include <strsafe.h>
#include <vector>
#include <string>

#define BYTES_PER_LINE 16
#define HEX_COLUMN_WIDTH 50
#define ASCII_COLUMN_WIDTH 200
#define ADDRESS_COLUMN_WIDTH 80
#define LINE_HEIGHT 20

class CHexEdit
{
public:
    CHexEdit();
    ~CHexEdit();

    BOOL RegisterClass(HINSTANCE hInstance);
    HWND Create(HWND hWndParent, HINSTANCE hInstance);

    BOOL LoadFile(const std::wstring& strFileName);
    BOOL SaveFile(const std::wstring& strFileName);
    BOOL IsModified() const { return m_bModified; }
    const std::wstring& GetFileName() const { return m_strFileName; }

    void InsertByte(BYTE bValue);
    void DeleteByte();
    void SetData(const std::vector<BYTE>& data);
    const std::vector<BYTE>& GetData() const { return m_vData; }
    HWND GetHWND() const { return m_hWnd; }

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

private:
    HWND m_hWnd;
    HWND m_hWndParent;
    HINSTANCE m_hInstance;

    std::vector<BYTE> m_vData;
    std::wstring m_strFileName;
    BOOL m_bModified;

    int m_nCursorPos;
    int m_nCursorNibble;
    int m_nScrollPos;
    int m_nLinesPerPage;

    HFONT m_hFont;
    int m_nFontHeight;
    int m_nCharWidth;

    enum EditMode { EDIT_HEX, EDIT_ASCII } m_eEditMode;

    static const TCHAR m_szClassName[];
    static CHexEdit* GetThisFromHWND(HWND hWnd);

    LRESULT OnPaint(HDC hdc);
    LRESULT OnKeyDown(WPARAM wParam, LPARAM lParam);
    LRESULT OnChar(WPARAM wParam, LPARAM lParam);
    LRESULT OnSetFocus();
    LRESULT OnKillFocus();
    LRESULT OnSize(int cx, int cy);
    LRESULT OnVScroll(WPARAM wParam, LPARAM lParam);
    LRESULT OnMouseMove(WPARAM wParam, LPARAM lParam);
    LRESULT OnLButtonDown(WPARAM wParam, LPARAM lParam);
    LRESULT OnSetCursor(HWND hWndCursor, UINT nHitTest, UINT message);

    void DrawLine(HDC hdc, int nLine, int nY);
    void UpdateScrollInfo();
    void EnsureVisible();
    void MoveCursor(int nNewPos, int nNewNibble = 0);
    void SetEditMode(EditMode mode);

    int GetLineFromPos(int nPos) const { return nPos / BYTES_PER_LINE; }
    int GetColumnFromPos(int nPos) const { return nPos % BYTES_PER_LINE; }
    int GetTotalLines() const { return (int)((m_vData.size() + BYTES_PER_LINE - 1) / BYTES_PER_LINE); }

    BOOL IsValidPos(int nPos) const { return nPos >= 0 && nPos < (int)m_vData.size(); }
};
