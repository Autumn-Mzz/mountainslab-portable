#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <afxwin.h>
#include <afxext.h>
#include <afxcmn.h>
#include <afxcontrolbars.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include "../core/m11_compute_engine.hpp"
#include "../core/m11_canvas_renderer.hpp"
#include "../core/m11_i18n_lang.hpp"

namespace m11::ui {

// ============================================================================
// Docking Pane IDs & Custom Parent Notification Messages
// ============================================================================

inline constexpr UINT ID_PANE_PAGE_VIEWER  = 5101;
inline constexpr UINT ID_PANE_FILE_EXPLORER = 5102;
inline constexpr UINT ID_PANE_WORKFLOW     = 5103;
inline constexpr UINT ID_PANE_RESULTS      = 5104;

inline constexpr UINT WM_M11_PAGE_SELECTED       = WM_APP + 101; // wParam = (WPARAM)pageIdx
inline constexpr UINT WM_M11_LOAD_SAMPLE         = WM_APP + 102; // lParam = (LPARAM)const mt::SampleDescriptor*
inline constexpr UINT WM_M11_WF_DELETE_OP        = WM_APP + 103; // wParam = (WPARAM)opIdx
inline constexpr UINT WM_M11_WF_EDIT_OP          = WM_APP + 104; // wParam = (WPARAM)opIdx
inline constexpr UINT WM_M11_WF_MOVE_OP          = WM_APP + 105; // wParam = (WPARAM)opIdx, lParam = (LPARAM)delta
inline constexpr UINT WM_M11_WF_SELECT_FRAME     = WM_APP + 106; // wParam = (WPARAM)frameIdx
inline constexpr UINT WM_M11_RESULT_FILTER_CAT   = WM_APP + 107; // wParam = (WPARAM)cat (0..3)
inline constexpr UINT WM_M11_RESULT_PARAM_DBLCLK = WM_APP + 108; // wParam = (WPARAM)paramIdx
inline constexpr UINT WM_M11_RESULT_COPIED       = WM_APP + 109; // wParam = (WPARAM)copiedRowCount
inline constexpr UINT WM_M11_PAGE_CLONE          = WM_APP + 110; // wParam = (WPARAM)pageIdx
inline constexpr UINT WM_M11_PAGE_MOVE           = WM_APP + 111; // wParam = (WPARAM)pageIdx, lParam = (LPARAM)delta (-1/+1)
inline constexpr UINT WM_M11_WF_TOGGLE_OP        = WM_APP + 112; // wParam = (WPARAM)opIdx
inline constexpr UINT WM_M11_WF_SAVE_SMARTFLOW   = WM_APP + 113;
inline constexpr UINT WM_M11_WF_FRAME_ACTION     = WM_APP + 114; // wParam = (WPARAM)frameIdx, lParam = action (1=focus,2=props,3=quickmax,4=clone,5=hide_or_del)
inline constexpr UINT WM_M11_CLEAR_SEARCH        = WM_APP + 115;
inline constexpr UINT WM_M11_UNDO_STEPS          = WM_APP + 116; // wParam = steps (>= 1)
inline constexpr UINT WM_M11_REDO_STEPS          = WM_APP + 117; // wParam = steps (>= 1)

// ============================================================================
// Shared Petroleum-Blue / Light Theme Palette & Win32 Utilities
// ============================================================================

struct PanePalette {
    COLORREF bg;
    COLORREF alt_row;
    COLORREF header;
    COLORREF toolbar;
    COLORREF gridline;
    COLORREF border;
    COLORREF selection;
    COLORREF hover;
    COLORREF text;
    COLORREF text_dim;
    COLORREF accent_green;
    COLORREF accent_blue;
    COLORREF edit_bg;
};

inline const PanePalette& get_pane_palette(bool dark) {
    static constexpr PanePalette kDark = {
        RGB(13, 32, 46),    // #0D202E bg
        RGB(17, 42, 60),    // #112A3C subtle zebra alt_row
        RGB(11, 47, 76),    // #0B2F4C header
        RGB(14, 57, 81),    // #0E3951 toolbar
        RGB(30, 72, 99),    // #1E4863 gridline
        RGB(47, 99, 127),   // #2F637F border
        RGB(10, 54, 88),    // #0A3658 selection
        RGB(24, 78, 114),   // #184E72 crisp hover
        RGB(240, 240, 240), // #F0F0F0 text
        RGB(165, 190, 210), // text_dim
        RGB(12, 105, 12),   // #0C690C accent_green
        RGB(65, 158, 217),  // accent_blue
        RGB(9, 24, 36),     // edit_bg
    };
    static constexpr PanePalette kLight = {
        RGB(255, 255, 255), // bg
        RGB(244, 249, 253), // subtle zebra alt_row
        RGB(231, 239, 247), // header
        RGB(238, 243, 249), // toolbar
        RGB(214, 226, 238), // gridline
        RGB(190, 208, 224), // border
        RGB(205, 228, 247), // selection
        RGB(223, 238, 252), // crisp hover
        RGB(22, 36, 54),    // text
        RGB(84, 105, 130),  // text_dim
        RGB(12, 105, 12),   // #0C690C accent_green
        RGB(2, 132, 199),   // accent_blue
        RGB(255, 255, 255), // edit_bg
    };
    return dark ? kDark : kLight;
}

inline float get_dock_dpi_scale(HWND hWnd) noexcept {
    using FnGetDpiForWindow = UINT(WINAPI*)(HWND);
    static const FnGetDpiForWindow pGetDpiForWindow = []() noexcept -> FnGetDpiForWindow {
        HMODULE hUser = ::GetModuleHandleW(L"user32.dll");
        return hUser ? reinterpret_cast<FnGetDpiForWindow>(::GetProcAddress(hUser, "GetDpiForWindow")) : nullptr;
    }();
    UINT dpi = 0;
    if (pGetDpiForWindow && hWnd && ::IsWindow(hWnd)) {
        dpi = pGetDpiForWindow(hWnd);
    }
    if (dpi == 0) {
        HDC hdc = ::GetDC(hWnd);
        if (hdc) {
            const int devDpi = ::GetDeviceCaps(hdc, LOGPIXELSY);
            if (devDpi > 0) dpi = static_cast<UINT>(devDpi);
            ::ReleaseDC(hWnd, hdc);
        }
    }
    if (dpi == 0) dpi = 96;
    return (std::clamp)(static_cast<float>(dpi) / 96.0f, 1.0f, 2.5f);
}

namespace detail {

inline Gdiplus::Color gp_col(COLORREF c, BYTE a = 255) {
    return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}

inline float get_dock_dpi_scale(HWND hWnd = nullptr) noexcept {
    return ::m11::ui::get_dock_dpi_scale(hWnd);
}

inline int dpi_scale_f(int px, float scale) noexcept {
    return static_cast<int>(std::lround(static_cast<float>(px) * scale));
}

inline int dpi_scale(int px, HWND hWnd = nullptr) noexcept {
    return dpi_scale_f(px, ::m11::ui::get_dock_dpi_scale(hWnd));
}

inline std::wstring to_lower_w(const std::wstring& s) {
    std::wstring out = s;
    for (wchar_t& ch : out) ch = static_cast<wchar_t>(std::towlower(ch));
    return out;
}

inline bool contains_ci_w(const std::wstring& haystack, const std::wstring& needle) {
    if (needle.empty()) return true;
    return to_lower_w(haystack).find(to_lower_w(needle)) != std::wstring::npos;
}

inline bool dir_exists_w(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attr = ::GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & FILE_ATTRIBUTE_DIRECTORY) != 0);
}

inline std::wstring get_exe_dir_w() {
    wchar_t buf[MAX_PATH * 2]{};
    DWORD n = ::GetModuleFileNameW(nullptr, buf, MAX_PATH * 2);
    if (n == 0) return L".";
    std::wstring p(buf, n);
    size_t pos = p.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"." : p.substr(0, pos);
}

inline std::wstring resolve_portable_samples_dir() {
    const std::wstring exeDir = get_exe_dir_w();
    const std::wstring c1 = exeDir + L"\\samples";
    if (dir_exists_w(c1)) return c1;
    const std::wstring c2 = exeDir + L"\\assets\\samples";
    if (dir_exists_w(c2)) return c2;
    const std::wstring c3 = exeDir + L"\\..\\samples";
    if (dir_exists_w(c3)) return c3;
    return c1;
}

inline bool is_supported_sample_ext(const std::wstring& filename) {
    size_t dot = filename.find_last_of(L'.');
    if (dot == std::wstring::npos) return false;
    std::wstring ext = to_lower_w(filename.substr(dot));
    static constexpr const wchar_t* kSupportedExts[] = {
        L".sur", L".pro", L".mnt", L".x3p", L".sdf", L".nid",
        L".spm", L".vk4", L".opd", L".opdx", L".stl", L".obj",
        L".ply", L".xyz", L".asc", L".csv", L".txt", L".m11cube"
    };
    for (const wchar_t* e : kSupportedExts) {
        if (ext == e) return true;
    }
    return false;
}

template <typename T, typename = void>
struct has_paper_size_member : std::false_type {};

template <typename T>
struct has_paper_size_member<T, std::void_t<decltype(std::declval<const T&>().paper_size)>> : std::true_type {};

template <typename T>
inline int get_paper_size_or_default(const T& obj) {
    if constexpr (has_paper_size_member<T>::value) {
        return static_cast<int>(obj.paper_size);
    } else {
        return 0;
    }
}

inline std::vector<std::wstring> scan_portable_samples_dir(const std::wstring& dir) {
    std::vector<std::wstring> files;
    if (!dir_exists_w(dir)) return files;
    std::wstring pattern = dir;
    if (pattern.back() != L'\\' && pattern.back() != L'/') pattern += L'\\';
    std::wstring prefix = pattern;
    pattern += L"*.*";

    WIN32_FIND_DATAW fd{};
    HANDLE hFind = ::FindFirstFileW(pattern.c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) return files;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
        std::wstring fn = fd.cFileName;
        if (is_supported_sample_ext(fn)) {
            files.push_back(prefix + fn);
        }
    } while (::FindNextFileW(hFind, &fd));
    ::FindClose(hFind);

    std::sort(files.begin(), files.end(), [](const std::wstring& a, const std::wstring& b) {
        return to_lower_w(a) < to_lower_w(b);
    });
    return files;
}

inline bool OpenClipboardWithRetry(HWND hWnd, int maxRetries = 10, DWORD sleepMs = 12) {
    const int attempts = (std::max)(1, maxRetries);
    for (int i = 0; i < attempts; ++i) {
        if (::OpenClipboard(hWnd)) return true;
        if (i + 1 < attempts && sleepMs > 0) ::Sleep(sleepMs);
    }
    return false;
}

inline bool copy_text_to_clipboard_w(HWND hwndOwner, const std::wstring& text) {
    if (!OpenClipboardWithRetry(hwndOwner)) return false;
    ::EmptyClipboard();
    const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!hMem) {
        ::CloseClipboard();
        return false;
    }
    void* pDst = ::GlobalLock(hMem);
    if (pDst) {
        std::memcpy(pDst, text.c_str(), bytes);
        ::GlobalUnlock(hMem);
        ::SetClipboardData(CF_UNICODETEXT, hMem);
    } else {
        ::GlobalFree(hMem);
        ::CloseClipboard();
        return false;
    }
    ::CloseClipboard();
    return true;
}

inline void dispatch_cmd(CWnd* pTarget, CWnd* pFallbackParent, UINT cmdId) {
    CWnd* dst = pTarget ? pTarget : pFallbackParent;
    if (dst && ::IsWindow(dst->GetSafeHwnd())) {
        dst->PostMessage(WM_COMMAND, MAKEWPARAM(cmdId, 0), 0);
    }
}

inline void draw_rounded_rect(Gdiplus::Graphics& g, Gdiplus::REAL x, Gdiplus::REAL y,
                              Gdiplus::REAL w, Gdiplus::REAL h, Gdiplus::REAL r,
                              const Gdiplus::Brush* fill, const Gdiplus::Pen* stroke) {
    if (w <= 1.0f || h <= 1.0f) return;
    const Gdiplus::REAL d = (std::min)(r * 2.0f, (std::min)(w, h));
    Gdiplus::GraphicsPath path;
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
    if (fill) g.FillPath(fill, &path);
    if (stroke) g.DrawPath(stroke, &path);
}

inline LRESULT CALLBACK SearchEditHookProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    WNDPROC prev = reinterpret_cast<WNDPROC>(::GetPropW(hWnd, L"M11_SEARCH_PREV"));
    if (msg == WM_GETDLGCODE && lParam) {
        const MSG* pMsg = reinterpret_cast<const MSG*>(lParam);
        if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ESCAPE) {
            return DLGC_WANTALLKEYS;
        }
    } else if (msg == WM_KEYDOWN && wParam == VK_ESCAPE) {
        ::SetWindowTextW(hWnd, L"");
        HWND hParent = ::GetParent(hWnd);
        if (hParent && ::IsWindow(hParent)) {
            ::SendMessageW(hParent, WM_M11_CLEAR_SEARCH, 0, 0);
        }
        return 0;
    } else if (msg == WM_CHAR && wParam == VK_ESCAPE) {
        return 0;
    } else if (msg == WM_NCDESTROY) {
        if (prev) {
            ::SetWindowLongPtrW(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(prev));
        }
        ::RemovePropW(hWnd, L"M11_SEARCH_PREV");
    }
    return prev ? ::CallWindowProcW(prev, hWnd, msg, wParam, lParam) : ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

inline void AttachSearchEscHook(HWND hEdit) {
    if (!hEdit || !::IsWindow(hEdit) || ::GetPropW(hEdit, L"M11_SEARCH_PREV")) return;
    WNDPROC prev = reinterpret_cast<WNDPROC>(
        ::SetWindowLongPtrW(hEdit, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(SearchEditHookProc)));
    if (prev) {
        ::SetPropW(hEdit, L"M11_SEARCH_PREV", reinterpret_cast<HANDLE>(prev));
    }
}

inline RECT calc_search_clear_rect(int W, int barH = 28, float dpiScale = 1.0f) {
    const int minW = dpi_scale_f(30, dpiScale);
    if (W <= minW) return {0, 0, 0, 0};
    const int padY = dpi_scale_f(4, dpiScale);
    const int btnW = dpi_scale_f(20, dpiScale);
    const int rightPad = dpi_scale_f(5, dpiScale);
    return {W - rightPad - btnW, padY, W - rightPad, barH - padY};
}

inline void draw_search_clear_btn(Gdiplus::Graphics& g, const RECT& rc, const PanePalette& P,
                                  bool dark, bool hasText, bool hovered) {
    const int rw = rc.right - rc.left;
    const int rh = rc.bottom - rc.top;
    if (rw <= 4 || rh <= 4) return;
    const Gdiplus::REAL x = static_cast<Gdiplus::REAL>(rc.left);
    const Gdiplus::REAL y = static_cast<Gdiplus::REAL>(rc.top);
    const Gdiplus::REAL w = static_cast<Gdiplus::REAL>(rw);
    const Gdiplus::REAL h = static_cast<Gdiplus::REAL>(rh);
    const Gdiplus::Color fillCol = hasText
        ? (hovered ? Gdiplus::Color(235, 220, 38, 38)
                   : gp_col(dark ? RGB(26, 62, 86) : RGB(214, 226, 238)))
        : gp_col(P.header);
    const Gdiplus::Color rimCol = hasText
        ? (hovered ? Gdiplus::Color(255, 248, 113, 113) : gp_col(P.accent_blue, 195))
        : gp_col(P.border, 90);
    Gdiplus::SolidBrush fillBr(fillCol);
    Gdiplus::Pen rimPen(rimCol, 1.0f);
    draw_rounded_rect(g, x, y, w, h, 3.2f, &fillBr, &rimPen);

    const Gdiplus::Color xCol = hasText
        ? (hovered ? Gdiplus::Color(255, 255, 255, 255) : gp_col(P.text))
        : gp_col(P.text_dim, 110);
    const Gdiplus::REAL arm = (std::max)(3.3f, (std::min)(w, h) * 0.165f);
    Gdiplus::Pen xPen(xCol, (arm > 4.2f) ? 1.6f : 1.35f);
    xPen.SetStartCap(Gdiplus::LineCapRound);
    xPen.SetEndCap(Gdiplus::LineCapRound);
    const Gdiplus::REAL cx = x + w * 0.5f;
    const Gdiplus::REAL cy = y + h * 0.5f;
    g.DrawLine(&xPen, cx - arm, cy - arm, cx + arm, cy + arm);
    g.DrawLine(&xPen, cx + arm, cy - arm, cx - arm, cy + arm);
}

inline void ensure_ui_font(CFont& font, int ptHeight = 10, BOOL bold = FALSE, HWND hWnd = nullptr) {
    if (font.GetSafeHandle()) return;
    const int dpiY = static_cast<int>(std::lround(::m11::ui::get_dock_dpi_scale(hWnd) * 96.0f));
    LOGFONTW lf{};
    lf.lfHeight = -::MulDiv(ptHeight, (std::max)(96, dpiY), 72);
    lf.lfWeight = bold ? FW_SEMIBOLD : FW_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    wcscpy_s(lf.lfFaceName, L"Microsoft YaHei UI");
    font.CreateFontIndirectW(&lf);
}

// Draws crisp 11x11 anti-aliased toolbar vector glyph centered at (cx, cy).
// action: 1=undo, 2=redo, 3=expand, 4=collapse, 5=clear, 6=add_page, 7=del_page, 8=prev_page, 9=next_page
inline void draw_wf_toolbar_glyph(Gdiplus::Graphics& g, int action,
                                  Gdiplus::REAL cx, Gdiplus::REAL cy,
                                  Gdiplus::Color col) {
    Gdiplus::Pen pen(col, 1.45f);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    if (action == 1 || action == 2) {
        const Gdiplus::REAL s = (action == 1) ? 1.0f : -1.0f;
        g.DrawArc(&pen, cx - 4.0f, cy - 3.0f, 8.0f, 7.0f, (action == 1) ? 200.0f : 340.0f, (action == 1) ? 160.0f : -160.0f);
        const Gdiplus::REAL ax = cx - 3.8f * s;
        const Gdiplus::REAL ay = cy - 0.6f;
        Gdiplus::PointF head[3] = {
            {ax + 2.4f * s, ay - 2.3f},
            {ax, ay},
            {ax + 2.7f * s, ay + 1.2f}
        };
        g.DrawLines(&pen, head, 3);
    } else if (action == 3 || action == 4) {
        const Gdiplus::REAL dir = (action == 3) ? 1.0f : -1.0f;
        for (int k = 0; k < 2; ++k) {
            const Gdiplus::REAL dy = cy + (k == 0 ? -2.2f : 1.6f) * dir;
            Gdiplus::PointF chev[3] = {
                {cx - 3.4f, dy - 1.6f * dir},
                {cx, dy + 1.2f * dir},
                {cx + 3.4f, dy - 1.6f * dir}
            };
            g.DrawLines(&pen, chev, 3);
        }
    } else if (action == 5) {
        g.DrawLine(&pen, cx - 4.0f, cy - 2.8f, cx + 4.0f, cy - 2.8f);
        g.DrawLine(&pen, cx - 1.5f, cy - 4.2f, cx + 1.5f, cy - 4.2f);
        g.DrawRectangle(&pen, cx - 3.0f, cy - 2.2f, 6.0f, 6.4f);
        Gdiplus::Pen thin(col, 1.0f);
        g.DrawLine(&thin, cx - 1.0f, cy - 0.5f, cx - 1.0f, cy + 2.5f);
        g.DrawLine(&thin, cx + 1.0f, cy - 0.5f, cx + 1.0f, cy + 2.5f);
    } else if (action == 6) {
        g.DrawLine(&pen, cx - 3.6f, cy, cx + 3.6f, cy);
        g.DrawLine(&pen, cx, cy - 3.6f, cx, cy + 3.6f);
    } else if (action == 7) {
        g.DrawLine(&pen, cx - 3.6f, cy, cx + 3.6f, cy);
    } else if (action == 8 || action == 9) {
        const Gdiplus::REAL dir = (action == 8) ? -1.0f : 1.0f;
        g.DrawLine(&pen, cx, cy - 3.4f, cx, cy + 3.4f);
        Gdiplus::PointF head[3] = {
            {cx - 3.0f, cy + 0.6f * dir},
            {cx, cy + 3.6f * dir},
            {cx + 3.0f, cy + 0.6f * dir}
        };
        g.DrawLines(&pen, head, 3);
    } else if (action == 10) {
        g.DrawRectangle(&pen, cx - 3.6f, cy - 1.6f, 5.2f, 5.6f);
        g.DrawLine(&pen, cx - 1.4f, cy - 3.6f, cx + 3.6f, cy - 3.6f);
        g.DrawLine(&pen, cx + 3.6f, cy - 3.6f, cx + 3.6f, cy + 1.8f);
    } else if (action == 11) {
        g.DrawEllipse(&pen, cx - 3.8f, cy - 3.8f, 7.6f, 7.6f);
        g.DrawLine(&pen, cx, cy - 2.1f, cx, cy);
        g.DrawLine(&pen, cx, cy, cx + 1.9f, cy + 1.1f);
    }
}

inline bool is_results_linear_z_param(int paramIdx) {
    if (paramIdx >= 0 && paramIdx < mt::kParamCount) {
        return m11::detail::is_linear_z_param_idx(paramIdx);
    }
    // Watershed linear Z height parameters: S10z (2402), S5p (2403), S5v (2404)
    return (paramIdx == 2402 || paramIdx == 2403 || paramIdx == 2404);
}

inline int classify_op_icon(const std::string& opId) {
    if (opId.rfind("level_", 0) == 0 || opId.rfind("form_", 0) == 0) return 0;
    if (opId.rfind("iso_", 0) == 0 || opId.rfind("spatial_", 0) == 0 ||
        opId.rfind("fft_", 0) == 0 || opId.rfind("bandpass", 0) == 0 ||
        opId.rfind("morph_", 0) == 0 || opId == "tip_deconv" ||
        opId == "remove_outliers" || opId == "outliers_remove") {
        return 1;
    }
    return 2;
}

inline void draw_wf_tree_icon(Gdiplus::Graphics& g, int group, int subKind, int submode,
                              bool dark, bool activeGreen, Gdiplus::REAL x, Gdiplus::REAL y) {
    const Gdiplus::Color cWhite(255, 248, 252, 255);
    const Gdiplus::Color cCyan(255, dark ? 56 : 2, dark ? 189 : 132, dark ? 248 : 199);
    const Gdiplus::Color cAmber(255, dark ? 251 : 217, dark ? 191 : 119, dark ? 36 : 6);
    const Gdiplus::Color cEmerald(255, dark ? 52 : 16, dark ? 211 : 145, dark ? 153 : 92);
    const Gdiplus::Color cRed(255, 248, 113, 113);
    const Gdiplus::Color cInk = activeGreen ? cWhite : (dark ? Gdiplus::Color(255, 224, 238, 248) : Gdiplus::Color(255, 30, 58, 95));

    if (group == 0) {
        // 18x18 golden 3D isometric surface cube (#F5B027)
        Gdiplus::SolidBrush topBr(Gdiplus::Color(255, 245, 176, 39));
        Gdiplus::SolidBrush leftBr(Gdiplus::Color(255, 214, 140, 22));
        Gdiplus::SolidBrush rightBr(Gdiplus::Color(255, 176, 108, 14));
        Gdiplus::PointF pTop[4] = {{x + 9.0f, y + 1.5f}, {x + 16.5f, y + 5.2f}, {x + 9.0f, y + 9.0f}, {x + 1.5f, y + 5.2f}};
        Gdiplus::PointF pLeft[4] = {{x + 1.5f, y + 5.2f}, {x + 9.0f, y + 9.0f}, {x + 9.0f, y + 16.2f}, {x + 1.5f, y + 12.2f}};
        Gdiplus::PointF pRight[4] = {{x + 9.0f, y + 9.0f}, {x + 16.5f, y + 5.2f}, {x + 16.5f, y + 12.2f}, {x + 9.0f, y + 16.2f}};
        g.FillPolygon(&topBr, pTop, 4);
        g.FillPolygon(&leftBr, pLeft, 4);
        g.FillPolygon(&rightBr, pRight, 4);
        Gdiplus::Pen hiPen(Gdiplus::Color(220, 255, 232, 148), 0.9f);
        g.DrawLine(&hiPen, x + 5.2f, y + 3.4f, x + 12.8f, y + 7.1f);
        g.DrawLine(&hiPen, x + 5.2f, y + 7.1f, x + 12.8f, y + 3.4f);
        Gdiplus::Pen rimPen(Gdiplus::Color(235, 138, 78, 8), 1.0f);
        g.DrawPolygon(&rimPen, pTop, 4);
        g.DrawPolygon(&rimPen, pLeft, 4);
        g.DrawPolygon(&rimPen, pRight, 4);
        return;
    }

    if (group == 1) {
        // 18x18 vibrant orange rounded operator square RGB(232, 108, 31) with white vector glyph
        Gdiplus::SolidBrush bg(Gdiplus::Color(255, 232, 108, 31));
        Gdiplus::Pen rim(Gdiplus::Color(255, 251, 146, 60), 1.0f);
        draw_rounded_rect(g, x + 0.5f, y + 0.5f, 17.0f, 17.0f, 3.5f, &bg, &rim);
        Gdiplus::Pen inner(Gdiplus::Color(255, 255, 255, 255), 1.5f);
        inner.SetStartCap(Gdiplus::LineCapRound);
        inner.SetEndCap(Gdiplus::LineCapRound);
        inner.SetLineJoin(Gdiplus::LineJoinRound);
        if (subKind == 0) {
            g.DrawLine(&inner, x + 3.5f, y + 12.5f, x + 14.5f, y + 12.5f);
            g.DrawLine(&inner, x + 4.0f, y + 8.8f, x + 14.0f, y + 4.8f);
        } else if (subKind == 1) {
            Gdiplus::PointF wv[5] = {
                {x + 3.2f, y + 9.5f}, {x + 6.0f, y + 4.8f}, {x + 9.0f, y + 13.2f},
                {x + 12.0f, y + 5.2f}, {x + 14.8f, y + 9.2f}
            };
            g.DrawLines(&inner, wv, 5);
        } else {
            g.DrawRectangle(&inner, x + 4.0f, y + 4.5f, 10.0f, 9.0f);
            g.DrawLine(&inner, x + 4.0f, y + 4.5f, x + 14.0f, y + 13.5f);
        }
        return;
    }

    // group == 2: 16x16 vivid colored square icon for study frames
    Gdiplus::Color tileBg(dark ? 225 : 245, dark ? 16 : 246, dark ? 50 : 250, dark ? 76 : 255);
    Gdiplus::Color tileRim = activeGreen ? Gdiplus::Color(255, 56, 189, 248)
                                         : Gdiplus::Color(215, cCyan.GetR(), cCyan.GetG(), cCyan.GetB());
    if (subKind == 2) {
        tileBg = Gdiplus::Color(255, 232, 108, 31);
        tileRim = Gdiplus::Color(255, 251, 146, 60);
    } else if (subKind == 3 && submode == 0) {
        tileBg = Gdiplus::Color(255, 242, 248, 255);
    } else if (subKind == 10) {
        tileBg = Gdiplus::Color(255, 248, 252, 255);
    }
    Gdiplus::SolidBrush cardBg(tileBg);
    Gdiplus::Pen cardRim(tileRim, 1.0f);
    draw_rounded_rect(g, x + 0.5f, y + 0.5f, 15.0f, 15.0f, 2.8f, &cardBg, &cardRim);

    const int effKind = (subKind == 3 && submode == 1) ? 4 : ((subKind == 3 && submode == 2) ? 5 : subKind);
    Gdiplus::Pen pInk(subKind == 2 ? Gdiplus::Color(255, 255, 255, 255)
                                   : ((subKind == 3 || subKind == 10) ? Gdiplus::Color(255, 22, 42, 64) : cInk), 1.25f);
    pInk.SetStartCap(Gdiplus::LineCapRound);
    pInk.SetEndCap(Gdiplus::LineCapRound);

    switch (effKind) {
    case 0: {
        Gdiplus::SolidBrush b0(Gdiplus::Color(245, 37, 99, 235));
        Gdiplus::SolidBrush b1(Gdiplus::Color(245, 16, 185, 129));
        Gdiplus::SolidBrush b2(Gdiplus::Color(245, 245, 158, 11));
        Gdiplus::SolidBrush b3(Gdiplus::Color(245, 239, 68, 68));
        g.FillRectangle(&b0, x + 2.0f, y + 2.0f, 3.0f, 12.0f);
        g.FillRectangle(&b1, x + 5.0f, y + 2.0f, 3.0f, 12.0f);
        g.FillRectangle(&b2, x + 8.0f, y + 2.0f, 3.0f, 12.0f);
        g.FillRectangle(&b3, x + 11.0f, y + 2.0f, 3.0f, 12.0f);
        break;
    }
    case 1: {
        Gdiplus::SolidBrush topB(Gdiplus::Color(255, 245, 176, 39));
        Gdiplus::SolidBrush sideB(Gdiplus::Color(255, 200, 124, 18));
        Gdiplus::PointF topP[4] = {{x + 8.0f, y + 2.4f}, {x + 13.4f, y + 5.4f}, {x + 8.0f, y + 8.4f}, {x + 2.6f, y + 5.4f}};
        Gdiplus::PointF sideP[4] = {{x + 2.6f, y + 5.4f}, {x + 8.0f, y + 8.4f}, {x + 8.0f, y + 13.4f}, {x + 2.6f, y + 10.4f}};
        g.FillPolygon(&topB, topP, 4);
        g.FillPolygon(&sideB, sideP, 4);
        g.DrawLine(&pInk, x + 8.0f, y + 8.4f, x + 13.4f, y + 5.4f);
        g.DrawLine(&pInk, x + 13.4f, y + 5.4f, x + 13.4f, y + 10.4f);
        g.DrawLine(&pInk, x + 8.0f, y + 13.4f, x + 13.4f, y + 10.4f);
        break;
    }
    case 2: {
        Gdiplus::Pen pWave(Gdiplus::Color(255, 56, 189, 248), 1.45f);
        pWave.SetStartCap(Gdiplus::LineCapRound);
        pWave.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&pInk, x + 2.4f, y + 4.4f, x + 13.6f, y + 4.4f);
        Gdiplus::PointF pts[5] = {
            {x + 2.4f, y + 10.5f}, {x + 5.2f, y + 6.5f}, {x + 8.0f, y + 12.2f},
            {x + 10.8f, y + 6.8f}, {x + 13.6f, y + 10.2f}
        };
        g.DrawLines(&pWave, pts, 5);
        break;
    }
    case 3:
    case 13: {
        Gdiplus::SolidBrush barB(Gdiplus::Color(235, 37, 99, 235));
        g.FillRectangle(&barB, x + 2.5f, y + 3.2f, 4.5f, 2.0f);
        g.FillRectangle(&barB, x + 2.5f, y + 6.0f, 8.2f, 2.2f);
        g.FillRectangle(&barB, x + 2.5f, y + 9.0f, 6.2f, 2.2f);
        Gdiplus::Pen pCurv(Gdiplus::Color(255, 220, 38, 38), 1.4f);
        Gdiplus::PointF pts[4] = {{x + 2.5f, y + 2.8f}, {x + 6.2f, y + 6.8f}, {x + 9.8f, y + 9.6f}, {x + 13.5f, y + 13.0f}};
        g.DrawLines(&pCurv, pts, 4);
        g.DrawLine(&pInk, x + 2.5f, y + 13.0f, x + 13.5f, y + 13.0f);
        break;
    }
    case 4: {
        Gdiplus::SolidBrush barBr(cCyan);
        g.FillRectangle(&barBr, x + 2.6f, y + 7.0f, 2.1f, 6.2f);
        g.FillRectangle(&barBr, x + 5.5f, y + 3.4f, 2.1f, 9.8f);
        g.FillRectangle(&barBr, x + 8.4f, y + 5.6f, 2.1f, 7.6f);
        g.FillRectangle(&barBr, x + 11.3f, y + 9.2f, 2.1f, 4.0f);
        break;
    }
    case 5: {
        Gdiplus::SolidBrush p1(cEmerald), p2(cAmber);
        g.FillEllipse(&p1, x + 2.8f, y + 3.4f, 4.6f, 4.6f);
        g.FillEllipse(&p2, x + 8.4f, y + 3.2f, 4.4f, 4.4f);
        g.FillEllipse(&p1, x + 5.4f, y + 8.2f, 5.2f, 4.6f);
        break;
    }
    case 6: {
        Gdiplus::Pen pCurv(cAmber, 1.2f);
        g.DrawLine(&pInk, x + 2.2f, y + 11.2f, x + 11.8f, y + 11.2f);
        Gdiplus::PointF pts[4] = {{x + 2.4f, y + 10.8f}, {x + 5.4f, y + 3.6f}, {x + 8.6f, y + 7.8f}, {x + 11.6f, y + 10.8f}};
        g.DrawLines(&pCurv, pts, 4);
        break;
    }
    case 7: {
        g.DrawEllipse(&pInk, x + 2.3f, y + 2.3f, 9.4f, 9.4f);
        Gdiplus::Pen pArrow(cRed, 1.4f);
        g.DrawLine(&pArrow, x + 7.0f, y + 7.0f, x + 10.5f, y + 3.5f);
        break;
    }
    case 8: {
        g.DrawLine(&pInk, x + 2.4f, y + 2.4f, x + 2.4f, y + 11.4f);
        g.DrawLine(&pInk, x + 2.4f, y + 11.4f, x + 11.6f, y + 11.4f);
        Gdiplus::Pen pLine(cEmerald, 1.3f);
        g.DrawLine(&pLine, x + 3.0f, y + 10.0f, x + 11.0f, y + 3.4f);
        break;
    }
    case 9: {
        Gdiplus::SolidBrush hBr(cCyan);
        g.FillRectangle(&hBr, x + 2.5f, y + 8.2f, 2.0f, 3.2f);
        g.FillRectangle(&hBr, x + 5.0f, y + 4.2f, 2.0f, 7.2f);
        g.FillRectangle(&hBr, x + 7.5f, y + 5.6f, 2.0f, 5.8f);
        g.FillRectangle(&hBr, x + 10.0f, y + 9.0f, 1.8f, 2.4f);
        break;
    }
    case 10: {
        Gdiplus::SolidBrush hdr(Gdiplus::Color(255, 14, 99, 119));
        g.FillRectangle(&hdr, x + 2.0f, y + 2.2f, 12.0f, 3.2f);
        g.DrawRectangle(&pInk, x + 2.0f, y + 2.2f, 12.0f, 11.4f);
        g.DrawLine(&pInk, x + 7.5f, y + 5.4f, x + 7.5f, y + 13.6f);
        g.DrawLine(&pInk, x + 2.0f, y + 9.2f, x + 14.0f, y + 9.2f);
        break;
    }
    case 11: {
        g.DrawRectangle(&pInk, x + 2.2f, y + 2.6f, 9.6f, 8.8f);
        Gdiplus::SolidBrush dot(cCyan);
        g.FillRectangle(&dot, x + 3.2f, y + 4.0f, 3.0f, 3.5f);
        g.DrawLine(&pInk, x + 7.2f, y + 4.8f, x + 10.6f, y + 4.8f);
        g.DrawLine(&pInk, x + 7.2f, y + 7.4f, x + 10.6f, y + 7.4f);
        break;
    }
    case 12: {
        g.DrawLine(&pInk, x + 3.0f, y + 4.0f, x + 11.0f, y + 4.0f);
        g.DrawLine(&pInk, x + 3.0f, y + 7.0f, x + 11.0f, y + 7.0f);
        g.DrawLine(&pInk, x + 3.0f, y + 10.0f, x + 9.0f, y + 10.0f);
        break;
    }
    case 14: {
        Gdiplus::Pen px(cRed, 1.35f), py(cEmerald, 1.35f), pz(cCyan, 1.35f);
        g.DrawLine(&pz, x + 4.0f, y + 9.5f, x + 4.0f, y + 2.5f);
        g.DrawLine(&px, x + 4.0f, y + 9.5f, x + 11.5f, y + 9.5f);
        g.DrawLine(&py, x + 4.0f, y + 9.5f, x + 9.0f, y + 4.8f);
        break;
    }
    case 22: {
        Gdiplus::PointF tr[6] = {
            {x + 2.0f, y + 4.0f}, {x + 4.2f, y + 4.0f}, {x + 5.2f, y + 10.5f},
            {x + 8.8f, y + 10.5f}, {x + 9.8f, y + 4.0f}, {x + 12.0f, y + 4.0f}
        };
        g.DrawLines(&pInk, tr, 6);
        Gdiplus::Pen pCd(cCyan, 1.2f);
        g.DrawLine(&pCd, x + 4.6f, y + 7.2f, x + 9.4f, y + 7.2f);
        break;
    }
    case 23: {
        // Shell CAD 3D mesh + bipolar deviation (blue/green/red)
        Gdiplus::SolidBrush tL(Gdiplus::Color(220, 56, 189, 248));
        Gdiplus::SolidBrush tM(Gdiplus::Color(220, 34, 197, 94));
        Gdiplus::SolidBrush tR(Gdiplus::Color(220, 239, 68, 68));
        Gdiplus::PointF pL[3] = {{x + 2.0f, y + 9.5f}, {x + 7.0f, y + 2.5f}, {x + 6.0f, y + 11.2f}};
        Gdiplus::PointF pM[3] = {{x + 7.0f, y + 2.5f}, {x + 10.5f, y + 5.5f}, {x + 6.0f, y + 11.2f}};
        Gdiplus::PointF pR[3] = {{x + 10.5f, y + 5.5f}, {x + 12.0f, y + 10.2f}, {x + 6.0f, y + 11.2f}};
        g.FillPolygon(&tL, pL, 3);
        g.FillPolygon(&tM, pM, 3);
        g.FillPolygon(&tR, pR, 3);
        g.DrawPolygon(&pInk, pL, 3);
        g.DrawPolygon(&pInk, pR, 3);
        break;
    }
    case 24: {
        // SEM multi-phase colorized micrograph + split curtain
        Gdiplus::SolidBrush grayB(Gdiplus::Color(220, 148, 163, 184));
        Gdiplus::SolidBrush phaseA(Gdiplus::Color(220, 56, 189, 248));
        Gdiplus::SolidBrush phaseB(Gdiplus::Color(220, 245, 158, 11));
        g.FillRectangle(&grayB, x + 2.0f, y + 2.4f, 4.8f, 9.2f);
        g.FillRectangle(&phaseA, x + 7.2f, y + 2.4f, 4.8f, 4.6f);
        g.FillRectangle(&phaseB, x + 7.2f, y + 7.0f, 4.8f, 4.6f);
        g.DrawLine(&pInk, x + 7.0f, y + 2.2f, x + 7.0f, y + 11.8f);
        break;
    }
    case 25: {
        // AFM Force-Z approach/retract hysteresis + contact point marker
        Gdiplus::Pen pApp(cCyan, 1.2f), pRet(cAmber, 1.2f);
        pApp.SetStartCap(Gdiplus::LineCapRound); pApp.SetEndCap(Gdiplus::LineCapRound);
        pRet.SetStartCap(Gdiplus::LineCapRound); pRet.SetEndCap(Gdiplus::LineCapRound);
        Gdiplus::PointF app[4] = {{x + 2.2f, y + 8.5f}, {x + 6.2f, y + 8.5f}, {x + 8.6f, y + 5.8f}, {x + 11.6f, y + 2.4f}};
        Gdiplus::PointF ret[4] = {{x + 11.6f, y + 2.4f}, {x + 8.0f, y + 11.0f}, {x + 6.2f, y + 8.8f}, {x + 2.2f, y + 8.8f}};
        g.DrawLines(&pApp, app, 4);
        g.DrawLines(&pRet, ret, 4);
        Gdiplus::SolidBrush cDot(cRed);
        g.FillEllipse(&cDot, x + 5.1f, y + 7.4f, 2.6f, 2.6f);
        break;
    }
    case 26: {
        // Intersecting fiber network + miniature orientation rose sector
        Gdiplus::Pen pFib(cCyan, 1.15f), pFib2(cEmerald, 1.0f);
        g.DrawLine(&pFib, x + 2.2f, y + 10.2f, x + 11.4f, y + 3.0f);
        g.DrawLine(&pFib, x + 2.2f, y + 6.5f, x + 9.2f, y + 2.2f);
        g.DrawLine(&pFib2, x + 3.5f, y + 2.6f, x + 11.5f, y + 9.8f);
        Gdiplus::SolidBrush roseBr(Gdiplus::Color(200, 251, 191, 36));
        g.FillPie(&roseBr, x + 6.8f, y + 6.8f, 5.2f, 5.2f, 210.0f, 60.0f);
        break;
    }
    case 27: {
        // Dual-profile thickness band
        Gdiplus::SolidBrush bandBr(Gdiplus::Color(90, 56, 189, 248));
        Gdiplus::PointF band[6] = {
            {x + 2.0f, y + 4.8f}, {x + 7.0f, y + 3.4f}, {x + 12.0f, y + 4.6f},
            {x + 12.0f, y + 9.6f}, {x + 7.0f, y + 10.4f}, {x + 2.0f, y + 9.4f}
        };
        g.FillPolygon(&bandBr, band, 6);
        Gdiplus::Pen pUp(cCyan, 1.25f), pLo(cAmber, 1.25f);
        g.DrawLines(&pUp, band, 3);
        g.DrawLines(&pLo, band + 3, 3);
        g.DrawLine(&pInk, x + 7.0f, y + 4.0f, x + 7.0f, y + 9.8f);
        break;
    }
    case 28: {
        // 2D force-volume grid matrix
        Gdiplus::SolidBrush c0(cCyan), c1(cAmber), c2(cEmerald), c3(Gdiplus::Color(220, 248, 113, 113));
        g.FillRectangle(&c0, x + 2.2f, y + 2.2f, 4.4f, 4.4f);
        g.FillRectangle(&c1, x + 7.4f, y + 2.2f, 4.4f, 4.4f);
        g.FillRectangle(&c2, x + 2.2f, y + 7.4f, 4.4f, 4.4f);
        g.FillRectangle(&c3, x + 7.4f, y + 7.4f, 4.4f, 4.4f);
        break;
    }
    case 29: {
        // 3D tri-planar tomography cube
        Gdiplus::Pen pCube(cCyan, 1.15f), pSl(cAmber, 1.0f);
        g.DrawRectangle(&pCube, x + 2.2f, y + 4.4f, 7.2f, 7.2f);
        g.DrawLine(&pCube, x + 2.2f, y + 4.4f, x + 4.8f, y + 2.2f);
        g.DrawLine(&pCube, x + 9.4f, y + 4.4f, x + 11.8f, y + 2.2f);
        g.DrawLine(&pCube, x + 9.4f, y + 11.6f, x + 11.8f, y + 9.4f);
        g.DrawLine(&pCube, x + 4.8f, y + 2.2f, x + 11.8f, y + 2.2f);
        g.DrawLine(&pCube, x + 11.8f, y + 2.2f, x + 11.8f, y + 9.4f);
        g.DrawLine(&pSl, x + 2.4f, y + 8.0f, x + 9.2f, y + 8.0f);
        g.DrawLine(&pSl, x + 5.8f, y + 4.6f, x + 5.8f, y + 11.4f);
        break;
    }
    default: {
        g.DrawEllipse(&pInk, x + 3.5f, y + 3.5f, 7.0f, 7.0f);
        break;
    }
    }
}

struct DockCacheNode {
    virtual ~DockCacheNode() = default;
    virtual void ReleaseDockCache(bool gdiplusAlive) = 0;
};

struct DockCacheRegistry {
    std::mutex mu;
    std::vector<DockCacheNode*> nodes;
    bool alive = true;
    ~DockCacheRegistry() { alive = false; }
};

inline DockCacheRegistry& dock_cache_registry() {
    static DockCacheRegistry reg;
    return reg;
}

inline void register_dock_cache_node(DockCacheNode* node) {
    if (!node) return;
    auto& reg = dock_cache_registry();
    if (!reg.alive) return;
    std::lock_guard<std::mutex> lk(reg.mu);
    if (std::find(reg.nodes.begin(), reg.nodes.end(), node) == reg.nodes.end()) {
        reg.nodes.push_back(node);
    }
}

inline void unregister_dock_cache_node(DockCacheNode* node) {
    auto& reg = dock_cache_registry();
    if (!reg.alive) return;
    std::lock_guard<std::mutex> lk(reg.mu);
    reg.nodes.erase(std::remove(reg.nodes.begin(), reg.nodes.end(), node), reg.nodes.end());
}

inline void clear_all_dock_caches() {
    auto& reg = dock_cache_registry();
    if (!reg.alive) return;
    std::vector<DockCacheNode*> snap;
    {
        std::lock_guard<std::mutex> lk(reg.mu);
        snap = reg.nodes;
    }
    for (DockCacheNode* node : snap) {
        if (node) node->ReleaseDockCache(true);
    }
}

struct DockPersistentMemDC : public DockCacheNode {
    HDC hdc = nullptr;
    HBITMAP hbmp = nullptr;
    HGDIOBJ oldBmp = nullptr;
    int capW = 0;
    int capH = 0;

    DockPersistentMemDC() { register_dock_cache_node(this); }
    ~DockPersistentMemDC() override {
        unregister_dock_cache_node(this);
        ReleaseDockCache(false);
    }
    DockPersistentMemDC(const DockPersistentMemDC&) = delete;
    DockPersistentMemDC& operator=(const DockPersistentMemDC&) = delete;

    HDC Acquire(HDC refDC, int w, int h, bool* outRebuilt = nullptr) {
        if (outRebuilt) *outRebuilt = false;
        if (!refDC || w <= 0 || h <= 0) return nullptr;
        if (!hdc) {
            hdc = ::CreateCompatibleDC(refDC);
            if (!hdc) return nullptr;
        }
        if (!hbmp || w > capW || h > capH) {
            const int newW = (std::max)(w, capW);
            const int newH = (std::max)(h, capH);
            BITMAPINFO bmi{};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = newW;
            bmi.bmiHeader.biHeight = -newH; // top-down 32bpp DIB
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;
            void* pBits = nullptr;
            HBITMAP nextBmp = ::CreateDIBSection(refDC, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
            if (!nextBmp) return nullptr;
            if (oldBmp) {
                ::SelectObject(hdc, oldBmp);
                oldBmp = nullptr;
            }
            if (hbmp) {
                ::DeleteObject(hbmp);
                hbmp = nullptr;
            }
            hbmp = nextBmp;
            oldBmp = ::SelectObject(hdc, hbmp);
            capW = newW;
            capH = newH;
            if (outRebuilt) *outRebuilt = true;
        }
        return hdc;
    }

    void ReleaseDockCache(bool /*gdiplusAlive*/) override {
        if (hdc && oldBmp) {
            ::SelectObject(hdc, oldBmp);
            oldBmp = nullptr;
        }
        if (hbmp) {
            ::DeleteObject(hbmp);
            hbmp = nullptr;
        }
        if (hdc) {
            ::DeleteDC(hdc);
            hdc = nullptr;
        }
        capW = 0;
        capH = 0;
    }
};

struct PageViewerMiniCache : public DockCacheNode {
    std::unique_ptr<Gdiplus::Bitmap> bmp;
    uint64_t cachedGridFp = 0;
    uint64_t cachedCbHash = 0;
    int cachedTw = 0;
    int cachedTh = 0;
    int cachedPalIdx = -1;
    bool cachedPalInv = false;
    bool valid = false;
    size_t buildCount = 0;

    PageViewerMiniCache() { register_dock_cache_node(this); }
    ~PageViewerMiniCache() override {
        unregister_dock_cache_node(this);
        ReleaseDockCache(false);
    }
    PageViewerMiniCache(const PageViewerMiniCache&) = delete;
    PageViewerMiniCache& operator=(const PageViewerMiniCache&) = delete;

    void ReleaseDockCache(bool gdiplusAlive) override {
        if (bmp) {
            if (gdiplusAlive) {
                bmp.reset();
            } else {
                // Never call GdipDisposeImage after GdiplusShutdown at CRT teardown.
                bmp.release();
            }
        }
        valid = false;
        cachedGridFp = 0;
        cachedCbHash = 0;
        cachedTw = 0;
        cachedTh = 0;
        cachedPalIdx = -1;
        cachedPalInv = false;
    }

    Gdiplus::Bitmap* Acquire(const mt::StudiableGrid* pGrid,
                             const m11::CanvasViewState* pViewState,
                             int palIdx,
                             bool palInv) {
        if (!pGrid || pGrid->empty()) {
            ReleaseDockCache(true);
            return nullptr;
        }
        const int nx = pGrid->nx;
        const int ny = (std::max)(1, pGrid->ny);
        const int tw = (std::min)(96, nx);
        const int th = (std::min)(96, ny);
        const uint64_t gridFp = m11::detail::compute_grid_base_hash(
            *pGrid, pViewState ? pViewState->grid_revision : 1ULL);
        const uint64_t cbHash = pViewState
            ? m11::detail::hash_colorbar_state(0ULL, pViewState->colorbar) : 0ULL;

        if (valid && bmp && tw == cachedTw && th == cachedTh &&
            palIdx == cachedPalIdx && palInv == cachedPalInv &&
            gridFp == cachedGridFp && cbHash == cachedCbHash) {
            return bmp.get();
        }

        auto nextBmp = std::make_unique<Gdiplus::Bitmap>(tw, th, PixelFormat32bppARGB);
        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (double v : pGrid->z_um) {
            if (std::isfinite(v)) {
                zmin = (std::min)(zmin, v);
                zmax = (std::max)(zmax, v);
            }
        }
        if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
        const double span = (std::max)(zmax - zmin, 1e-12);

        const m11::lut::InteractiveColorbarState defaultCb{};
        const m11::lut::InteractiveColorbarState& cb = pViewState ? pViewState->colorbar : defaultCb;
        std::array<uint32_t, 256> lutArgb{};
        m11::lut::BuildLut256(cb, palIdx, palInv, lutArgb);

        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lr(0, 0, tw, th);
        if (nextBmp->LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            for (int y = 0; y < th; ++y) {
                const int gy = y * ny / th;
                uint32_t* row = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride);
                for (int x = 0; x < tw; ++x) {
                    const int gx = x * nx / tw;
                    const double v = pGrid->z_um[static_cast<size_t>(gy) * nx + gx];
                    const double t = std::isfinite(v) ? (std::clamp)((v - zmin) / span, 0.0, 1.0) : 0.0;
                    const int li = (std::clamp)(static_cast<int>(t * 255.0 + 0.5), 0, 255);
                    row[x] = lutArgb[static_cast<size_t>(li)];
                }
            }
            nextBmp->UnlockBits(&bd);
        }

        bmp = std::move(nextBmp);
        cachedGridFp = gridFp;
        cachedCbHash = cbHash;
        cachedTw = tw;
        cachedTh = th;
        cachedPalIdx = palIdx;
        cachedPalInv = palInv;
        valid = true;
        ++buildCount;
        return bmp.get();
    }
};

} // namespace detail

// ============================================================================
// 1. CM11PageViewerPane (Left Top, ID_PANE_PAGE_VIEWER = 5101)
// ============================================================================

class CM11PageViewerPane : public CWnd {
public:
    std::function<void(int)> on_page_selected;
    std::function<void(int)> on_clone_page;
    std::function<void(int, int)> on_move_page;
    std::function<void(UINT)> on_command;

    CM11PageViewerPane() = default;
    ~CM11PageViewerPane() override = default;

    int GetToolbarBtnCount() const { return static_cast<int>(m_tbBtns.size()); }

    bool TriggerCloneCurrentPage() {
        if (m_pViewState && m_pViewState->doc_locked) return false;
        const int totalPages = (m_pViewState && !m_pViewState->pages.empty())
                             ? static_cast<int>(m_pViewState->pages.size()) : 1;
        const int curPage = m_pViewState
                          ? (std::clamp)(m_pViewState->current_page, 0, totalPages - 1) : 0;
        NotifyClonePage(curPage);
        return true;
    }

    bool TriggerMoveCurrentPage(int delta) {
        if (m_pViewState && m_pViewState->doc_locked) return false;
        const int totalPages = (m_pViewState && !m_pViewState->pages.empty())
                             ? static_cast<int>(m_pViewState->pages.size()) : 1;
        const int curPage = m_pViewState
                          ? (std::clamp)(m_pViewState->current_page, 0, totalPages - 1) : 0;
        if (delta < 0 && curPage <= 0) return false;
        if (delta > 0 && curPage + 1 >= totalPages) return false;
        NotifyMovePage(curPage, (delta < 0) ? -1 : +1);
        return true;
    }

    BOOL CreatePaneWnd(CWnd* pParent, UINT nID = ID_PANE_PAGE_VIEWER) {
        m_pNotifyTarget = pParent;
        LPCTSTR cls = AfxRegisterWndClass(
            CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW,
            ::LoadCursor(nullptr, IDC_ARROW),
            nullptr,
            nullptr);
        return CWnd::Create(cls, _T("页面浏览器"),
                            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                            CRect(0, 0, 185, 250), pParent, nID);
    }

    void SetNotifyTarget(CWnd* pTarget) { m_pNotifyTarget = pTarget; }

    void SetDarkTheme(bool dark) {
        m_bDarkTheme = dark;
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    void RefreshLanguage() {
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    void SetData(const m11::CanvasViewState* pState, const mt::StudiableGrid* pGrid) {
        m_pViewState = pState;
        m_pGrid = pGrid;
        m_bodyCacheValid = false;
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    void RefreshView() {
        m_bodyCacheValid = false;
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    size_t GetMiniThumbBuildCountForTest() const { return m_miniCache.buildCount; }

protected:
    static constexpr int kToolbarH = 32;

    int ToolbarH() const noexcept {
        return detail::dpi_scale(kToolbarH, m_hWnd);
    }

    struct PvBtn {
        UINT cmd_id;
        int action; // 6=add, 7=del, 8=prev, 9=next
        const wchar_t* label;
        RECT rc;
        bool enabled;
    };

    LRESULT WindowProc(UINT msg, WPARAM wParam, LPARAM lParam) override {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            OnPaintImpl();
            return 0;
        case WM_SIZE:
            Invalidate(FALSE);
            return 0;
        case 0x02E3: // WM_DPICHANGED_AFTERPARENT
            m_bodyCacheValid = false;
            Invalidate(FALSE);
            return 0;
        case WM_DESTROY:
            m_memDC.ReleaseDockCache(true);
            m_miniCache.ReleaseDockCache(true);
            m_bodyCacheValid = false;
            break;
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            const int step = (delta > 0) ? -detail::dpi_scale(36, m_hWnd) : detail::dpi_scale(36, m_hWnd);
            CRect rc;
            GetClientRect(&rc);
            const int tbH = ToolbarH();
            int viewH = (std::max)(1, rc.Height() - tbH);
            int maxScroll = (std::max)(0, m_totalContentH - viewH);
            m_scrollY = (std::clamp)(m_scrollY + step, 0, maxScroll);
            Invalidate(FALSE);
            return 0;
        }
        case WM_MOUSEMOVE: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (!m_bTrackingLeave) {
                TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, m_hWnd, 0};
                ::TrackMouseEvent(&tme);
                m_bTrackingLeave = true;
            }
            const int tbH = ToolbarH();
            int hovBtn = HitTestToolbar(pt);
            int hovPg = (pt.y >= tbH) ? HitTestPage(pt) : -1;
            if (hovBtn != m_hoverBtn || hovPg != m_hoverPage) {
                const bool pgChanged = (hovPg != m_hoverPage);
                m_hoverBtn = hovBtn;
                m_hoverPage = hovPg;
                if (pgChanged) {
                    Invalidate(FALSE);
                } else {
                    CRect rc;
                    GetClientRect(&rc);
                    CRect tbRc(0, 0, rc.Width(), tbH);
                    InvalidateRect(&tbRc, FALSE);
                }
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            m_bTrackingLeave = false;
            if (m_hoverPage != -1 || m_hoverBtn != -1) {
                const bool pgChanged = (m_hoverPage != -1);
                m_hoverPage = -1;
                m_hoverBtn = -1;
                if (pgChanged) {
                    Invalidate(FALSE);
                } else {
                    CRect rc;
                    GetClientRect(&rc);
                    CRect tbRc(0, 0, rc.Width(), ToolbarH());
                    InvalidateRect(&tbRc, FALSE);
                }
            }
            return 0;
        case WM_LBUTTONDOWN: {
            SetFocus();
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            int bIdx = HitTestToolbar(pt);
            if (bIdx >= 0 && m_tbBtns[bIdx].enabled) {
                const auto& b = m_tbBtns[bIdx];
                const bool locked = (m_pViewState && m_pViewState->doc_locked);
                const int totalPages = (m_pViewState && !m_pViewState->pages.empty())
                                     ? static_cast<int>(m_pViewState->pages.size()) : 1;
                const int curPage = m_pViewState
                                  ? (std::clamp)(m_pViewState->current_page, 0, totalPages - 1) : 0;
                if (b.action == 8 && curPage > 0) {
                    NotifyPageSelected(curPage - 1);
                } else if (b.action == 9 && curPage + 1 < totalPages) {
                    NotifyPageSelected(curPage + 1);
                } else if (b.action == 10 && !locked) {
                    NotifyClonePage(curPage);
                } else if (b.cmd_id != 0) {
                    NotifyCommand(b.cmd_id);
                }
                return 0;
            }
            if (pt.y >= ToolbarH()) {
                int pg = HitTestPage(pt);
                if (pg >= 0) {
                    NotifyPageSelected(pg);
                }
            }
            return 0;
        }
        case WM_RBUTTONUP: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (pt.y >= ToolbarH()) {
                int pg = HitTestPage(pt);
                if (pg >= 0) NotifyPageSelected(pg);
            }
            ShowContextMenu(pt);
            return 0;
        }
        case WM_CONTEXTMENU: {
            CPoint scr(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            CPoint pt(12, ToolbarH() + 12);
            if (scr.x != -1 || scr.y != -1) {
                pt = scr;
                ScreenToClient(&pt);
            }
            ShowContextMenu(pt);
            return 0;
        }
        default:
            break;
        }
        return CWnd::WindowProc(msg, wParam, lParam);
    }

private:
    int HitTestToolbar(CPoint pt) const {
        for (int i = 0; i < static_cast<int>(m_tbBtns.size()); ++i) {
            if (::PtInRect(&m_tbBtns[i].rc, pt)) return i;
        }
        return -1;
    }

    int HitTestPage(CPoint pt) const {
        for (int i = 0; i < static_cast<int>(m_pageRects.size()); ++i) {
            if (::PtInRect(&m_pageRects[i], pt)) return i;
        }
        return -1;
    }

    void NotifyCommand(UINT cmd) {
        if (on_command) on_command(cmd);
        else detail::dispatch_cmd(m_pNotifyTarget, GetParent(), cmd);
    }

    void NotifyPageSelected(int pg) {
        if (on_page_selected) {
            on_page_selected(pg);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->SendMessage(WM_M11_PAGE_SELECTED, static_cast<WPARAM>(pg), 0);
            }
        }
        Invalidate(FALSE);
    }

    void NotifyClonePage(int pg) {
        if (on_clone_page) {
            on_clone_page(pg);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_PAGE_CLONE, static_cast<WPARAM>(pg), 0);
            }
        }
        Invalidate(FALSE);
    }

    void NotifyMovePage(int pg, int delta) {
        if (on_move_page) {
            on_move_page(pg, delta);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_PAGE_MOVE, static_cast<WPARAM>(pg), static_cast<LPARAM>(delta));
            }
        }
        Invalidate(FALSE);
    }

    void ShowContextMenu(CPoint clientPt) {
        CPoint scr = clientPt;
        ClientToScreen(&scr);
        const bool en = m11::i18n::IsEnglish();
        const bool locked = (m_pViewState && m_pViewState->doc_locked);
        const int totalPages = (m_pViewState && !m_pViewState->pages.empty())
                             ? static_cast<int>(m_pViewState->pages.size()) : 1;
        const int curPage = m_pViewState
                          ? (std::clamp)(m_pViewState->current_page, 0, totalPages - 1) : 0;
        CMenu menu;
        menu.CreatePopupMenu();
        menu.AppendMenu(MF_STRING | (locked ? MF_GRAYED : 0), 4022, en ? _T("Add Blank Page") : _T("新增空白页"));
        menu.AppendMenu(MF_STRING | (locked ? MF_GRAYED : 0), 10,   en ? _T("Clone Page") : _T("克隆此页"));
        menu.AppendMenu(MF_STRING | ((locked || curPage <= 0) ? MF_GRAYED : 0), 11, en ? _T("Move Page Up") : _T("上移此页"));
        menu.AppendMenu(MF_STRING | ((locked || curPage + 1 >= totalPages) ? MF_GRAYED : 0), 12, en ? _T("Move Page Down") : _T("下移此页"));
        menu.AppendMenu(MF_STRING | ((locked || totalPages <= 1) ? MF_GRAYED : 0), 4023, en ? _T("Delete Page") : _T("删除此页"));
        menu.AppendMenu(MF_SEPARATOR, 0, _T(""));
        menu.AppendMenu(MF_STRING | (locked ? MF_GRAYED : 0), 4018, en ? _T("Landscape A4") : _T("横向 A4 页面"));
        menu.AppendMenu(MF_STRING | (locked ? MF_GRAYED : 0), 4017, en ? _T("Portrait A4") : _T("竖向 A4 页面"));
        UINT cmd = static_cast<UINT>(menu.TrackPopupMenu(
            TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_RIGHTBUTTON, scr.x, scr.y, this));
        if (cmd == 10 && !locked) {
            NotifyClonePage(curPage);
        } else if (cmd == 11 && !locked && curPage > 0) {
            NotifyMovePage(curPage, -1);
        } else if (cmd == 12 && !locked && curPage + 1 < totalPages) {
            NotifyMovePage(curPage, +1);
        } else if (cmd != 0) {
            NotifyCommand(cmd);
        }
    }

    void OnPaintImpl() {
        CPaintDC dc(this);
        CRect rc;
        GetClientRect(&rc);
        const int W = rc.Width();
        const int H = rc.Height();
        if (W <= 0 || H <= 0) return;

        const bool dark = m_pViewState ? m_pViewState->dark_theme : m_bDarkTheme;
        const PanePalette& P = get_pane_palette(dark);
        const float dpiScale = get_dock_dpi_scale(m_hWnd);
        const int tbH = detail::dpi_scale_f(kToolbarH, dpiScale);

        bool rebuiltMemDc = false;
        HDC memHdc = m_memDC.Acquire(dc.GetSafeHdc(), W, H, &rebuiltMemDc);
        if (!memHdc) return;

        const int totalPages = (m_pViewState && !m_pViewState->pages.empty())
                             ? static_cast<int>(m_pViewState->pages.size()) : 1;
        const int curPage = m_pViewState
                          ? (std::clamp)(m_pViewState->current_page, 0, totalPages - 1) : 0;
        const bool locked = (m_pViewState && m_pViewState->doc_locked);
        const bool globalLandscape = m_pViewState ? m_pViewState->landscape_a4 : true;
        const int palIdx = m_pViewState ? m_pViewState->palette_idx : 0;
        const bool palInv = m_pViewState ? m_pViewState->pal_invert : false;
        const int activeFrameIdx = m_pViewState ? m_pViewState->active_frame_idx : 0;
        const int globalPaperSize = m_pViewState ? detail::get_paper_size_or_default(*m_pViewState) : 0;

        uint64_t bodyKey = 14695981039346656037ULL;
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(W));
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(H));
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(std::lround(dpiScale * 100.0f)));
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(m_scrollY));
        bodyKey = m11::detail::hash_u64(bodyKey, dark ? 1ULL : 0ULL);
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(totalPages));
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(curPage));
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(m_hoverPage + 10));
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(activeFrameIdx));
        bodyKey = m11::detail::hash_u64(bodyKey, globalLandscape ? 1ULL : 0ULL);
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(globalPaperSize));
        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(palIdx));
        bodyKey = m11::detail::hash_u64(bodyKey, palInv ? 1ULL : 0ULL);
        if (m_pGrid && !m_pGrid->empty()) {
            bodyKey = m11::detail::hash_u64(bodyKey, m11::detail::compute_grid_base_hash(
                *m_pGrid, m_pViewState ? m_pViewState->grid_revision : 1ULL));
        }
        if (m_pViewState) {
            bodyKey = m11::detail::hash_colorbar_state(bodyKey, m_pViewState->colorbar);
            for (int pg = 0; pg < totalPages; ++pg) {
                const bool hasPg = (pg < static_cast<int>(m_pViewState->pages.size()));
                if (hasPg) {
                    const auto& p = m_pViewState->pages[pg];
                    bodyKey = m11::detail::hash_u64(bodyKey, p.landscape_a4 ? 1ULL : 0ULL);
                    bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(detail::get_paper_size_or_default(p)));
                    bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(p.layout_mode));
                    bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(p.study_mode));
                }
                const auto* pFr = (pg == curPage && !m_pViewState->frames.empty())
                    ? &m_pViewState->frames
                    : (hasPg && !m_pViewState->pages[pg].frames.empty() ? &m_pViewState->pages[pg].frames : nullptr);
                if (pFr) {
                    bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(pFr->size()));
                    for (const auto& f : *pFr) {
                        bodyKey = m11::detail::hash_u64(bodyKey, static_cast<uint64_t>(f.kind));
                        bodyKey = m11::detail::hash_u64(bodyKey, f.visible ? 1ULL : 0ULL);
                        bodyKey = m11::detail::hash_u64(bodyKey, f.selected ? 1ULL : 0ULL);
                        bodyKey = m11::detail::hash_double(bodyKey, f.nx);
                        bodyKey = m11::detail::hash_double(bodyKey, f.ny);
                        bodyKey = m11::detail::hash_double(bodyKey, f.nw);
                        bodyKey = m11::detail::hash_double(bodyKey, f.nh);
                    }
                }
            }
        }
        const bool needBodyPaint = rebuiltMemDc || !m_bodyCacheValid || (bodyKey != m_cachedBodyKey);
        const bool toolbarOnlyClip = !needBodyPaint && (dc.m_ps.rcPaint.bottom > 0) && (dc.m_ps.rcPaint.bottom <= tbH);

        {
            Gdiplus::Graphics g(memHdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

            // Top mini toolbar (Add / Delete / Prev / Next)
            Gdiplus::SolidBrush tbBr(detail::gp_col(P.toolbar));
            g.FillRectangle(&tbBr, 0, 0, W, tbH);
            Gdiplus::Pen sepPen(detail::gp_col(P.gridline), 1.0f);
            g.DrawLine(&sepPen, 0, tbH - 1, W, tbH - 1);

            const bool en = m11::i18n::IsEnglish();
            m_tbBtns = {
                {4022, 6,  en ? L"Add"   : L"新增", {}, !locked},
                {0,    10, en ? L"Clone" : L"克隆", {}, !locked},
                {4023, 7,  en ? L"Del"   : L"删除", {}, !locked && totalPages > 1},
                {0,    8,  L"",                     {}, curPage > 0},
                {0,    9,  L"",                     {}, curPage + 1 < totalPages},
            };

            const int padX = detail::dpi_scale_f(4, dpiScale);
            const int gap = detail::dpi_scale_f(3, dpiScale);
            const int btnPadY = detail::dpi_scale_f(4, dpiScale);
            const int iconBtnW = detail::dpi_scale_f(24, dpiScale);
            const int textBtnW = (std::max)(detail::dpi_scale_f(30, dpiScale), (W - padX * 2 - gap * 4 - iconBtnW * 2) / 3);
            const Gdiplus::Font& fTb = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei,
                ((textBtnW < detail::dpi_scale_f(64, dpiScale)) ? 8.0f : 9.0f) * dpiScale);
            Gdiplus::StringFormat sfC;
            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

            int bx = padX;
            for (int i = 0; i < static_cast<int>(m_tbBtns.size()); ++i) {
                auto& b = m_tbBtns[i];
                const int bw = (i < 3) ? textBtnW : iconBtnW;
                b.rc = {bx, btnPadY, bx + bw, tbH - btnPadY};
                const bool hov = (i == m_hoverBtn) && b.enabled;
                Gdiplus::SolidBrush bFill(hov
                    ? detail::gp_col(P.hover)
                    : detail::gp_col(dark ? RGB(11, 43, 68) : RGB(248, 250, 253)));
                Gdiplus::Pen bPen(detail::gp_col(hov ? P.accent_blue : P.border), 1.0f);
                detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(b.rc.left),
                                          static_cast<Gdiplus::REAL>(b.rc.top),
                                          static_cast<Gdiplus::REAL>(bw),
                                          static_cast<Gdiplus::REAL>(b.rc.bottom - b.rc.top),
                                          3.2f, &bFill, &bPen);
                const Gdiplus::Color fg = detail::gp_col(b.enabled ? P.text : P.text_dim, b.enabled ? 255 : 120);
                const Gdiplus::REAL bCy = static_cast<Gdiplus::REAL>(b.rc.top + b.rc.bottom) * 0.5f;
                const Gdiplus::REAL bH = static_cast<Gdiplus::REAL>(b.rc.bottom - b.rc.top);
                if (i < 3 && bw >= detail::dpi_scale_f(52, dpiScale)) {
                    const Gdiplus::Color gCol = b.enabled
                        ? (b.action == 7 ? Gdiplus::Color(255, 248, 113, 113) : detail::gp_col(P.accent_blue))
                        : fg;
                    const Gdiplus::REAL glyphOff = 8.5f * dpiScale;
                    const Gdiplus::REAL textOff = 12.0f * dpiScale;
                    detail::draw_wf_toolbar_glyph(g, b.action, static_cast<Gdiplus::REAL>(b.rc.left) + glyphOff, bCy, gCol);
                    Gdiplus::SolidBrush tBr(fg);
                    g.DrawString(b.label, -1, &fTb,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(b.rc.left) + textOff,
                                                static_cast<Gdiplus::REAL>(b.rc.top),
                                                static_cast<Gdiplus::REAL>(bw) - textOff - 1.0f, bH),
                                 &sfC, &tBr);
                } else if (i < 3) {
                    Gdiplus::SolidBrush tBr(fg);
                    g.DrawString(b.label, -1, &fTb,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(b.rc.left),
                                                static_cast<Gdiplus::REAL>(b.rc.top),
                                                static_cast<Gdiplus::REAL>(bw), bH),
                                 &sfC, &tBr);
                } else {
                    detail::draw_wf_toolbar_glyph(g, b.action,
                                                  static_cast<Gdiplus::REAL>(b.rc.left) + bw * 0.5f,
                                                  bCy, fg);
                }
                bx += bw + gap;
            }

            // Body background + clip (cached when only top toolbar buttons hover/update)
            if (needBodyPaint) {
                Gdiplus::SolidBrush bgBr(detail::gp_col(P.bg));
                g.FillRectangle(&bgBr, 0, tbH, W, (std::max)(0, H - tbH));
                g.SetClip(Gdiplus::Rect(0, tbH, W, (std::max)(0, H - tbH)));

                m_pageRects.clear();

                const int pw = (std::clamp)(W - detail::dpi_scale_f(26, dpiScale),
                                            detail::dpi_scale_f(96, dpiScale),
                                            detail::dpi_scale_f(380, dpiScale));
                int py = tbH + detail::dpi_scale_f(10, dpiScale) - m_scrollY;

                const Gdiplus::Font& fNum = m11::font_pool::GetCachedFont(
                    m11::font_pool::FamilyId::SegoeUI, 9.0f * dpiScale, Gdiplus::FontStyleBold);

                Gdiplus::Bitmap* miniBmp = m_miniCache.Acquire(m_pGrid, m_pViewState, palIdx, palInv);

                int totalH = 12;
                auto drawMiniFrameSketch = [&](const m11::StudyFrameItem& f, float fx, float fy, float fw, float fh, bool actF) {
                    if (fw < 3.0f || fh < 3.0f) return;
                    const int k = f.kind;
                    const bool isMapKind = (k == 0 || k == 1 || k == 11 || k == 15 || k == 16 || k == 24 || k == 29);
                    const bool isCurveKind = (k == 2 || k == 4 || k == 6 || k == 8 ||
                                              k == 13 || k == 18 || k == 19 || k == 20 || k == 21 || k == 25 || k == 27);
                    const bool isBarKind = (k == 5 || k == 7 || k == 9 || k == 12 || k == 26);

                    Gdiplus::Color fillCol(255, 250, 252, 255);
                    if (isMapKind) fillCol = Gdiplus::Color(255, 238, 246, 253);
                    else if (isBarKind) fillCol = Gdiplus::Color(255, 242, 250, 246);
                    Gdiplus::SolidBrush fBg(fillCol);
                    g.FillRectangle(&fBg, fx, fy, fw, fh);

                    if (isMapKind && miniBmp && fw > 6.0f && fh > 6.0f) {
                        const float padM = (k == 1 && fw > 24.0f) ? 3.0f : 1.5f;
                        g.DrawImage(miniBmp, fx + padM, fy + padM, fw - padM * 2.0f, fh - padM * 2.0f);
                        if (k == 1 && fw > 16.0f && fh > 14.0f) {
                            Gdiplus::Pen boxPen(Gdiplus::Color(175, 110, 128, 148), 0.8f);
                            g.DrawRectangle(&boxPen, fx + 2.5f, fy + 2.5f, fw - 5.0f, fh - 5.0f);
                        }
                    } else if (k == 3 && fw > 10.0f && fh > 8.0f) {
                        Gdiplus::Pen axP(Gdiplus::Color(220, 90, 110, 130), 0.8f);
                        g.DrawLine(&axP, fx + 3.0f, fy + 2.5f, fx + 3.0f, fy + fh - 2.5f);
                        g.DrawLine(&axP, fx + 3.0f, fy + fh - 2.5f, fx + fw - 3.0f, fy + fh - 2.5f);
                        const int nb = 6;
                        const float barH = (std::max)(1.4f, (fh - 7.0f) / (nb * 1.25f));
                        const float barFrac[6] = {0.18f, 0.34f, 0.62f, 0.82f, 0.56f, 0.28f};
                        Gdiplus::SolidBrush bBr(Gdiplus::Color(225, 45, 128, 210));
                        for (int bi = 0; bi < nb; ++bi) {
                            const float bw = (fw - 8.0f) * barFrac[bi];
                            const float by = fy + 3.0f + bi * (barH * 1.22f);
                            if (by + barH < fy + fh - 2.5f) {
                                g.FillRectangle(&bBr, fx + 3.5f, by, bw, barH);
                            }
                        }
                        Gdiplus::Pen pRed(Gdiplus::Color(240, 215, 38, 56), 1.3f);
                        Gdiplus::PointF cPts[4] = {
                            {fx + 3.5f, fy + 3.0f},
                            {fx + fw * 0.34f, fy + fh * 0.42f},
                            {fx + fw * 0.65f, fy + fh * 0.72f},
                            {fx + fw - 3.5f, fy + fh - 3.0f}
                        };
                        g.DrawLines(&pRed, cPts, 4);
                    } else if (isCurveKind && fw > 8.0f && fh > 6.0f) {
                        Gdiplus::Pen pBase(Gdiplus::Color(150, 148, 163, 184), 0.7f);
                        const float midY = fy + fh * 0.55f;
                        g.DrawLine(&pBase, fx + 2.5f, midY, fx + fw - 2.5f, midY);
                        Gdiplus::Pen pProf(k == 25 ? Gdiplus::Color(255, 217, 119, 6)
                                                   : Gdiplus::Color(255, 14, 98, 145), 1.35f);
                        const float amp = (std::min)(fh * 0.30f, 11.0f);
                        Gdiplus::PointF pts[5] = {
                            {fx + 2.5f, midY + amp * 0.35f},
                            {fx + fw * 0.28f, midY - amp},
                            {fx + fw * 0.52f, midY + amp * 0.62f},
                            {fx + fw * 0.76f, midY - amp * 0.75f},
                            {fx + fw - 2.5f, midY + amp * 0.2f}
                        };
                        g.DrawLines(&pProf, pts, 5);
                    } else if (isBarKind && fw > 8.0f && fh > 6.0f) {
                        if (k == 7 || k == 26) {
                            Gdiplus::Pen pRose(Gdiplus::Color(255, 16, 128, 104), 1.1f);
                            const float r = (std::min)(fw, fh) * 0.34f;
                            const float cx = fx + fw * 0.5f, cy = fy + fh * 0.5f;
                            g.DrawEllipse(&pRose, cx - r, cy - r, r * 2.0f, r * 2.0f);
                            g.DrawLine(&pRose, cx - r * 0.9f, cy + r * 0.4f, cx + r * 0.9f, cy - r * 0.4f);
                        } else {
                            Gdiplus::SolidBrush barBr(Gdiplus::Color(255, 59, 130, 246));
                            const int nb = 5;
                            const float bw = (std::max)(2.0f, (fw - 8.0f) / (nb * 1.35f));
                            const float hFrac[5] = {0.35f, 0.72f, 0.55f, 0.80f, 0.28f};
                            for (int bi = 0; bi < nb; ++bi) {
                                float bh = (fh - 5.0f) * hFrac[bi];
                                g.FillRectangle(&barBr, fx + 3.5f + bi * (bw * 1.32f), fy + fh - 2.5f - bh, bw, bh);
                            }
                        }
                    } else if (fw > 10.0f && fh > 8.0f) {
                        const float hdrH = (std::clamp)(fh * 0.18f, 4.0f, 9.0f);
                        Gdiplus::SolidBrush hdrTeal(Gdiplus::Color(255, 14, 99, 119));
                        g.FillRectangle(&hdrTeal, fx + 1.5f, fy + 1.5f, fw - 3.0f, hdrH);
                        Gdiplus::SolidBrush zBr(Gdiplus::Color(255, 226, 234, 242));
                        Gdiplus::Pen pTab(Gdiplus::Color(255, 178, 194, 210), 0.75f);
                        float ry = fy + 2.0f + hdrH;
                        int rowIdx = 0;
                        while (ry + 3.0f < fy + fh - 2.0f) {
                            const float step = (std::max)(3.5f, (fh - hdrH - 4.0f) / 5.0f);
                            if (rowIdx % 2 == 1) {
                                g.FillRectangle(&zBr, fx + 1.5f, ry, fw - 3.0f, (std::min)(step, fy + fh - 2.0f - ry));
                            }
                            g.DrawLine(&pTab, fx + 2.0f, ry, fx + fw - 2.0f, ry);
                            ry += step;
                            ++rowIdx;
                        }
                    }

                    if (actF) {
                        Gdiplus::Pen pAct(Gdiplus::Color(255, 14, 165, 233), 1.6f);
                        g.DrawRectangle(&pAct, fx, fy, fw, fh);
                    } else {
                        Gdiplus::Pen pSub(Gdiplus::Color(255, 165, 188, 208), 0.9f);
                        g.DrawRectangle(&pSub, fx, fy, fw, fh);
                    }
                };

                for (int pg = 0; pg < totalPages; ++pg) {
                    const bool hasPageObj = (m_pViewState && pg < static_cast<int>(m_pViewState->pages.size()));
                    const bool pgLandscape = hasPageObj ? m_pViewState->pages[pg].landscape_a4 : globalLandscape;
                    const int pgPaperSize = hasPageObj ? detail::get_paper_size_or_default(m_pViewState->pages[pg]) : globalPaperSize;
                    int dimW = 794, dimH = 1123;
                    m11::get_paper_base_dims(pgPaperSize, pgLandscape, dimW, dimH);
                    const int pgW = (dimW > dimH)
                        ? (std::clamp)(W - detail::dpi_scale_f(20, dpiScale),
                                       detail::dpi_scale_f(104, dpiScale),
                                       detail::dpi_scale_f(380, dpiScale))
                        : pw;
                    const int ph = (std::max)(detail::dpi_scale_f(64, dpiScale),
                                              (std::min)(detail::dpi_scale_f(460, dpiScale),
                                                         pgW * dimH / (std::max)(1, dimW)));
                    const int px = (W - pgW) / 2;

                RECT itemRc{px, py, px + pgW, py + ph};
                m_pageRects.push_back(itemRc);

                if (py + ph >= tbH - 10 && py <= H + 20) {
                    Gdiplus::SolidBrush sh(Gdiplus::Color(95, 0, 0, 0));
                    g.FillRectangle(&sh, px + 3, py + 3, pgW, ph);

                    Gdiplus::SolidBrush paper(Gdiplus::Color(255, 255, 255, 255));
                    g.FillRectangle(&paper, px, py, pgW, ph);

                    Gdiplus::SolidBrush titleBar(Gdiplus::Color(255, 226, 236, 245));
                    g.FillRectangle(&titleBar, px + 3, py + 3, pgW - 6, 4);

                    const int layoutMode = hasPageObj ? m_pViewState->pages[pg].layout_mode
                                                      : (m_pViewState ? m_pViewState->layout_mode : 2);
                    const int studyMode = hasPageObj ? m_pViewState->pages[pg].study_mode
                                                     : (m_pViewState ? m_pViewState->study_mode : 0);

                    const std::vector<m11::StudyFrameItem>* pPageFrames = nullptr;
                    std::vector<m11::StudyFrameItem> fallbackFrames;
                    if (m_pViewState && pg == curPage && !m_pViewState->frames.empty()) {
                        pPageFrames = &m_pViewState->frames;
                    } else if (hasPageObj && !m_pViewState->pages[pg].frames.empty()) {
                        pPageFrames = &m_pViewState->pages[pg].frames;
                    } else {
                        fallbackFrames = m11::detail::make_layout_frames(layoutMode, pgLandscape, studyMode, 0);
                        pPageFrames = &fallbackFrames;
                    }

                    const float ix = static_cast<float>(px + 4);
                    const float iy = static_cast<float>(py + 9);
                    const float iw = static_cast<float>((std::max)(8, pgW - 8));
                    const float ih = static_cast<float>((std::max)(8, ph - 13));
                    for (int fi = 0; fi < static_cast<int>(pPageFrames->size()); ++fi) {
                        const auto& f = (*pPageFrames)[static_cast<size_t>(fi)];
                        if (!f.visible) continue;
                        const float fx = ix + f.nx * iw;
                        const float fy = iy + f.ny * ih;
                        const float fw = (std::max)(4.0f, f.nw * iw - 1.5f);
                        const float fh = (std::max)(4.0f, f.nh * ih - 1.5f);
                        const bool actF = (pg == curPage) && (fi == activeFrameIdx || f.selected);
                        drawMiniFrameSketch(f, fx, fy, fw, fh, actF);
                    }

                    if (pg == curPage) {
                        Gdiplus::Pen pRed(Gdiplus::Color(255, 220, 38, 38), 2.0f);
                        g.DrawRectangle(&pRed, px, py, pgW, ph);
                        Gdiplus::SolidBrush botBar(Gdiplus::Color(255, 220, 38, 38));
                        g.FillRectangle(&botBar, px, py + ph - 3, pgW, 3);
                    } else if (pg == m_hoverPage) {
                        Gdiplus::Pen pHov(detail::gp_col(P.accent_blue), 1.6f);
                        g.DrawRectangle(&pHov, px, py, pgW, ph);
                    } else {
                        Gdiplus::Pen pIdle(Gdiplus::Color(255, 130, 152, 172), 1.0f);
                        g.DrawRectangle(&pIdle, px, py, pgW, ph);
                    }

                    wchar_t pgLbl[24]{};
                    std::swprintf(pgLbl, 24, L"%d/%d", pg + 1, totalPages);
                    const Gdiplus::REAL pillW = 42.0f * dpiScale;
                    const Gdiplus::REAL pillH = 18.0f * dpiScale;
                    const Gdiplus::REAL pillGap = 4.0f * dpiScale;
                    Gdiplus::SolidBrush pillBr(pg == curPage
                        ? Gdiplus::Color(255, 185, 28, 28)
                        : detail::gp_col(P.header));
                    detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(px),
                                              static_cast<Gdiplus::REAL>(py + ph) + pillGap,
                                              pillW, pillH, 4.0f, &pillBr, nullptr);
                    Gdiplus::SolidBrush txtBr(pg == curPage
                        ? Gdiplus::Color(255, 255, 255, 255)
                        : detail::gp_col(P.text));
                    g.DrawString(pgLbl, -1, &fNum,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(px),
                                                static_cast<Gdiplus::REAL>(py + ph) + pillGap,
                                                pillW, pillH),
                                 &sfC, &txtBr);
                }

                    const int itemStep = ph + detail::dpi_scale_f(28, dpiScale);
                    py += itemStep;
                    totalH += itemStep;
                }
                m_totalContentH = totalH;
                m_cachedBodyKey = bodyKey;
                m_bodyCacheValid = true;
            }
        }

        ::BitBlt(dc.GetSafeHdc(), 0, 0, W, toolbarOnlyClip ? tbH : H, memHdc, 0, 0, SRCCOPY);
    }

    const m11::CanvasViewState* m_pViewState = nullptr;
    const mt::StudiableGrid* m_pGrid = nullptr;
    CWnd* m_pNotifyTarget = nullptr;
    bool m_bDarkTheme = true;
    bool m_bTrackingLeave = false;
    int m_scrollY = 0;
    int m_totalContentH = 0;
    int m_hoverPage = -1;
    int m_hoverBtn = -1;
    uint64_t m_cachedBodyKey = 0;
    bool m_bodyCacheValid = false;
    std::vector<RECT> m_pageRects;
    std::vector<PvBtn> m_tbBtns;
    detail::DockPersistentMemDC m_memDC;
    detail::PageViewerMiniCache m_miniCache;
};

// ============================================================================
// 2. CM11FileExplorerPane (Left Bottom, ID_PANE_FILE_EXPLORER = 5102)
// ============================================================================

class CM11FileExplorerPane : public CWnd {
public:
    std::function<void(const mt::SampleDescriptor&)> on_load_sample;
    std::function<void(const std::wstring&)> on_folder_changed;
    std::function<void(const mt::SampleDescriptor&)> on_file_info;

    CM11FileExplorerPane() = default;
    ~CM11FileExplorerPane() override = default;

    BOOL CreatePaneWnd(CWnd* pParent, UINT nID = ID_PANE_FILE_EXPLORER,
                       const std::wstring& workspaceSamplesDir = L"") {
        m_pNotifyTarget = pParent;
        m_workspaceSamplesDir = workspaceSamplesDir.empty()
            ? detail::resolve_portable_samples_dir()
            : workspaceSamplesDir;
        m_defaultWorkspaceSamplesDir = m_workspaceSamplesDir;

        LPCTSTR cls = AfxRegisterWndClass(
            CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW,
            ::LoadCursor(nullptr, IDC_ARROW),
            nullptr,
            nullptr);
        if (!CWnd::Create(cls, _T("文件浏览器"),
                          WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                          CRect(0, 0, 185, 320), pParent, nID)) {
            return FALSE;
        }

        detail::ensure_ui_font(m_font, 10, FALSE, m_hWnd);
        detail::ensure_ui_font(m_fontBold, 10, TRUE, m_hWnd);

        const int initSearchH = SearchH();
        const int initBodyTop = BodyTop();
        m_wndSearch.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                           CRect(detail::dpi_scale(6, m_hWnd), detail::dpi_scale(4, m_hWnd),
                                 151, (std::max)(20, initSearchH - detail::dpi_scale(4, m_hWnd))),
                           this, IDC_SEARCH_EDIT);
        m_wndSearch.SetFont(&m_font);
        m_wndSearch.SendMessage(EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(
            m11::i18n::Tr(L"搜索样本 .sur / .pro...", L"Search .sur / .pro...")));
        detail::AttachSearchEscHook(m_wndSearch.GetSafeHwnd());

        m_wndTree.Create(WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                         TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT |
                         TVS_SHOWSELALWAYS | TVS_FULLROWSELECT,
                         CRect(0, initBodyTop, 185, 320), this, IDC_SAMPLE_TREE);
        m_wndTree.SetFont(&m_font);
        m_wndTree.SetItemHeight(static_cast<SHORT>(detail::dpi_scale(24, m_hWnd)));

        ApplyTreeTheme();
        PopulateSamples(m_workspaceSamplesDir);
        return TRUE;
    }

    void SetNotifyTarget(CWnd* pTarget) { m_pNotifyTarget = pTarget; }

    void SetDarkTheme(bool dark) {
        m_bDarkTheme = dark;
        ApplyTreeTheme();
        if (::IsWindow(m_hWnd)) {
            Invalidate(TRUE);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
                m_wndSearch.RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE);
            }
            if (::IsWindow(m_wndTree.GetSafeHwnd())) {
                m_wndTree.RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE);
            }
        }
    }

    void RefreshLanguage() {
        if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
            m_wndSearch.SendMessage(EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(
                m11::i18n::Tr(L"搜索样本 .sur / .pro...", L"Search .sur / .pro...")));
        }
        if (::IsWindow(m_wndTree.GetSafeHwnd())) {
            RebuildTree();
        }
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    void PopulateSamples(const std::wstring& workspaceSamplesDir = L"") {
        if (!workspaceSamplesDir.empty()) {
            m_workspaceSamplesDir = workspaceSamplesDir;
        } else if (m_workspaceSamplesDir.empty()) {
            m_workspaceSamplesDir = detail::resolve_portable_samples_dir();
        }
        if (m_defaultWorkspaceSamplesDir.empty()) {
            m_defaultWorkspaceSamplesDir = m_workspaceSamplesDir;
        }
        m_allEntries.clear();
        m_workspaceCount = 0;

        // 1) Local portable samples (<exe_dir>\samples) + Synthetic Standards
        std::vector<mt::SampleDescriptor> localAndSynth;
        mt::discover_samples(m_workspaceSamplesDir, localAndSynth);

        std::vector<mt::SampleDescriptor> localOnly;
        std::vector<mt::SampleDescriptor> synthOnly;
        std::vector<std::wstring> seenLabels;
        for (auto& d : localAndSynth) {
            if (d.is_synth) {
                synthOnly.push_back(std::move(d));
            } else {
                seenLabels.push_back(detail::to_lower_w(d.label));
                localOnly.push_back(std::move(d));
            }
        }

        // Also scan directory directly to catch all supported topography/CAD/volume/mesh/tabular files
        for (const auto& full : detail::scan_portable_samples_dir(m_workspaceSamplesDir)) {
            size_t pos = full.find_last_of(L"\\/");
            std::wstring fn = (pos == std::wstring::npos) ? full : full.substr(pos + 1);
            std::wstring low = detail::to_lower_w(fn);
            if (std::find(seenLabels.begin(), seenLabels.end(), low) != seenLabels.end()) continue;
            seenLabels.push_back(std::move(low));
            mt::SampleDescriptor d;
            d.label = fn;
            d.path = full;
            d.is_synth = false;
            d.synth_kind = 0;
            localOnly.push_back(std::move(d));
        }

        m_workspaceCount = localOnly.size();
        for (const auto& d : localOnly) {
            m_allEntries.push_back({Category::Workspace, d});
        }
        for (const auto& d : synthOnly) {
            m_allEntries.push_back({Category::Synthetic, d});
        }

        RebuildTree();
    }

    void SwitchWorkspaceFolder(const std::wstring& dir) {
        if (dir.empty()) return;
        PopulateSamples(dir);
        if (on_folder_changed) on_folder_changed(m_workspaceSamplesDir);
    }

    void ResetToDefaultSamples() {
        const std::wstring defDir = m_defaultWorkspaceSamplesDir.empty()
            ? detail::resolve_portable_samples_dir()
            : m_defaultWorkspaceSamplesDir;
        m_workspaceSamplesDir = defDir;
        PopulateSamples(defDir);
        if (on_folder_changed) on_folder_changed(m_workspaceSamplesDir);
    }

    bool BrowseAndSwitchWorkspaceFolder() {
        std::wstring chosen;
        HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const bool needUninit = SUCCEEDED(hr);
        bool picked = false;

        IFileOpenDialog* pDlg = nullptr;
        if (SUCCEEDED(::CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                         IID_PPV_ARGS(&pDlg))) && pDlg) {
            DWORD opts = 0;
            if (SUCCEEDED(pDlg->GetOptions(&opts))) {
                pDlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
            }
            pDlg->SetTitle(m11::i18n::Tr(L"选择工作区样本目录", L"Select Workspace Samples Folder"));
            if (!m_workspaceSamplesDir.empty() && detail::dir_exists_w(m_workspaceSamplesDir)) {
                IShellItem* pInitFolder = nullptr;
                if (SUCCEEDED(::SHCreateItemFromParsingName(m_workspaceSamplesDir.c_str(), nullptr,
                                                            IID_PPV_ARGS(&pInitFolder))) && pInitFolder) {
                    pDlg->SetFolder(pInitFolder);
                    pInitFolder->Release();
                }
            }
            if (SUCCEEDED(pDlg->Show(m_hWnd))) {
                IShellItem* pItem = nullptr;
                if (SUCCEEDED(pDlg->GetResult(&pItem)) && pItem) {
                    PWSTR pszPath = nullptr;
                    if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath) {
                        chosen = pszPath;
                        ::CoTaskMemFree(pszPath);
                        picked = !chosen.empty();
                    }
                    pItem->Release();
                }
            }
            pDlg->Release();
        } else {
            BROWSEINFOW bi{};
            bi.hwndOwner = m_hWnd;
            bi.lpszTitle = m11::i18n::Tr(L"选择工作区样本目录", L"Select Workspace Samples Folder");
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            if (PIDLIST_ABSOLUTE pidl = ::SHBrowseForFolderW(&bi)) {
                wchar_t pathBuf[MAX_PATH]{};
                if (::SHGetPathFromIDListW(pidl, pathBuf)) {
                    chosen = pathBuf;
                    picked = !chosen.empty();
                }
                ::CoTaskMemFree(pidl);
            }
        }
        if (needUninit) ::CoUninitialize();

        if (picked) {
            SwitchWorkspaceFolder(chosen);
            return true;
        }
        return false;
    }

    const std::wstring& GetWorkspaceFolder() const { return m_workspaceSamplesDir; }
    const std::wstring& GetDefaultWorkspaceFolder() const { return m_defaultWorkspaceSamplesDir; }
    size_t GetWorkspaceSampleCount() const { return m_workspaceCount; }

    CRect GetClearSearchBtnRect() const {
        if (!::IsWindow(m_hWnd)) return CRect{};
        CRect rc;
        GetClientRect(&rc);
        return detail::calc_search_clear_rect(rc.Width(), SearchH(), get_dock_dpi_scale(m_hWnd));
    }

    std::wstring GetSearchText() const {
        if (!::IsWindow(m_wndSearch.GetSafeHwnd())) return m_searchQuery;
        CString txt;
        m_wndSearch.GetWindowText(txt);
        return static_cast<LPCWSTR>(txt);
    }

    void TriggerClearSearch() { ClearSearch(); }

    void SetActiveSample(const std::wstring& pathOrLabel) {
        m_activeSampleKey = pathOrLabel;
        if (!::IsWindow(m_wndTree.GetSafeHwnd())) return;
        for (const auto& item : m_treeBindings) {
            if (item.entry_idx < m_allEntries.size()) {
                const auto& desc = m_allEntries[item.entry_idx].desc;
                if ((!desc.path.empty() && _wcsicmp(desc.path.c_str(), pathOrLabel.c_str()) == 0) ||
                    _wcsicmp(desc.label.c_str(), pathOrLabel.c_str()) == 0) {
                    m_bPopulating = true;
                    m_wndTree.SelectItem(item.hItem);
                    m_bPopulating = false;
                    break;
                }
            }
        }
    }

protected:
    static constexpr UINT IDC_SEARCH_EDIT = 5201;
    static constexpr UINT IDC_SAMPLE_TREE = 5202;
    static constexpr int  kSearchH = 28;
    static constexpr int  kToolbarH = 30;
    static constexpr int  kBodyTop = kSearchH + kToolbarH;

    int SearchH() const noexcept { return detail::dpi_scale(kSearchH, m_hWnd); }
    int ToolbarH() const noexcept { return detail::dpi_scale(kToolbarH, m_hWnd); }
    int BodyTop() const noexcept { return SearchH() + ToolbarH(); }

    enum class Category : int { Workspace = 0, Synthetic = 1 };

    struct SampleEntry {
        Category cat;
        mt::SampleDescriptor desc;
    };

    struct TreeBinding {
        HTREEITEM hItem;
        size_t entry_idx;
    };

    void ApplyTreeTheme() {
        const PanePalette& P = get_pane_palette(m_bDarkTheme);
        m_brushBg.DeleteObject();
        m_brushBg.CreateSolidBrush(P.bg);
        m_brushHeader.DeleteObject();
        m_brushHeader.CreateSolidBrush(P.header);
        m_brushEdit.DeleteObject();
        m_brushEdit.CreateSolidBrush(P.edit_bg);

        if (::IsWindow(m_wndTree.GetSafeHwnd())) {
            m_wndTree.SetBkColor(P.bg);
            m_wndTree.SetTextColor(P.text);
            m_wndTree.SetLineColor(P.border);
        }
    }

    void RebuildTree() {
        if (!::IsWindow(m_wndTree.GetSafeHwnd())) return;
        m_bPopulating = true;
        m_wndTree.SetRedraw(FALSE);
        m_wndTree.DeleteAllItems();
        m_treeBindings.clear();

        std::vector<size_t> wsIdx, synIdx;
        for (size_t i = 0; i < m_allEntries.size(); ++i) {
            const auto& e = m_allEntries[i];
            if (!m_searchQuery.empty() &&
                !detail::contains_ci_w(e.desc.label, m_searchQuery) &&
                !detail::contains_ci_w(e.desc.path, m_searchQuery)) {
                continue;
            }
            if (e.cat == Category::Workspace) wsIdx.push_back(i);
            else synIdx.push_back(i);
        }

        auto addGroup = [&](const wchar_t* title, const std::vector<size_t>& indices, bool expand) {
            wchar_t hdr[128]{};
            std::swprintf(hdr, 128, L"%ls (%zu)", title, indices.size());
            HTREEITEM hRoot = m_wndTree.InsertItem(hdr, TVI_ROOT, TVI_LAST);
            m_wndTree.SetItemData(hRoot, 0);
            for (size_t idx : indices) {
                HTREEITEM hChild = m_wndTree.InsertItem(m_allEntries[idx].desc.label.c_str(), hRoot, TVI_LAST);
                m_wndTree.SetItemData(hChild, static_cast<DWORD_PTR>(idx + 1));
                m_treeBindings.push_back({hChild, idx});
                if (!m_activeSampleKey.empty()) {
                    const auto& d = m_allEntries[idx].desc;
                    if ((!d.path.empty() && _wcsicmp(d.path.c_str(), m_activeSampleKey.c_str()) == 0) ||
                        _wcsicmp(d.label.c_str(), m_activeSampleKey.c_str()) == 0) {
                        m_wndTree.SelectItem(hChild);
                    }
                }
            }
            if (expand || !m_searchQuery.empty()) {
                m_wndTree.Expand(hRoot, TVE_EXPAND);
            }
        };

        const bool en = m11::i18n::IsEnglish();
        addGroup(en ? m11::i18n::DockTitleEn(L"工作区样本库") : L"工作区样本库", wsIdx, true);
        addGroup(en ? m11::i18n::DockTitleEn(L"标准校准样件") : L"标准校准样件", synIdx, true);

        m_wndTree.SetRedraw(TRUE);
        m_wndTree.Invalidate(FALSE);
        m_bPopulating = false;
    }

    void TriggerLoadByItem(HTREEITEM hItem) {
        if (!hItem) return;
        DWORD_PTR data = m_wndTree.GetItemData(hItem);
        if (data == 0) return;
        size_t idx = static_cast<size_t>(data - 1);
        if (idx >= m_allEntries.size()) return;
        const mt::SampleDescriptor& desc = m_allEntries[idx].desc;
        m_activeSampleKey = desc.path.empty() ? desc.label : desc.path;
        if (on_load_sample) {
            on_load_sample(desc);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->SendMessage(WM_M11_LOAD_SAMPLE, 0, reinterpret_cast<LPARAM>(&desc));
            }
        }
    }

    void ShowSampleFileInfo(const mt::SampleDescriptor& desc) {
        if (on_file_info) {
            on_file_info(desc);
            return;
        }
        const bool en = m11::i18n::IsEnglish();
        std::wstring ext = L"(built-in)";
        if (!desc.path.empty()) {
            size_t dot = desc.path.find_last_of(L'.');
            ext = (dot != std::wstring::npos) ? desc.path.substr(dot) : L"-";
        }
        ULONGLONG bytes = 0;
        if (!desc.path.empty()) {
            WIN32_FILE_ATTRIBUTE_DATA fad{};
            if (::GetFileAttributesExW(desc.path.c_str(), GetFileExInfoStandard, &fad)) {
                bytes = (static_cast<ULONGLONG>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
            }
        }
        wchar_t msg[1024]{};
        std::swprintf(msg, 1024,
                      en ? L"Name: %ls\nType: %ls\nSize: %.1f KB (%llu B)\nPath: %ls"
                         : L"文件名: %ls\n格式类型: %ls\n文件大小: %.1f KB (%llu B)\n路径: %ls",
                      desc.label.c_str(), ext.c_str(),
                      static_cast<double>(bytes) / 1024.0,
                      static_cast<unsigned long long>(bytes),
                      desc.path.empty() ? (en ? L"(Built-in Calibration Standard)" : L"(内置标准校准样件)") : desc.path.c_str());
        ::MessageBoxW(m_hWnd, msg, en ? L"File Info" : L"文件信息", MB_OK | MB_ICONINFORMATION);
    }

    void ShowTreeContextMenu(CPoint scr, HTREEITEM hHit) {
        const bool en = m11::i18n::IsEnglish();
        CMenu menu;
        menu.CreatePopupMenu();
        DWORD_PTR data = hHit ? m_wndTree.GetItemData(hHit) : 0;
        const bool hasEntry = (data > 0 && static_cast<size_t>(data - 1) < m_allEntries.size());
        const bool hasDiskPath = hasEntry && !m_allEntries[static_cast<size_t>(data - 1)].desc.path.empty();
        if (hasEntry) {
            menu.AppendMenu(MF_STRING, 1, en ? _T("Open Sample") : _T("加载此样本"));
            menu.AppendMenu(MF_STRING | (hasDiskPath ? 0 : MF_GRAYED), 6,
                            en ? _T("Show in Explorer") : _T("在资源管理器中定位文件"));
            menu.AppendMenu(MF_STRING, 7, en ? _T("File Info...") : _T("查看文件信息"));
            menu.AppendMenu(MF_STRING | (hasDiskPath ? 0 : MF_GRAYED), 2,
                            en ? _T("Copy Sample Path") : _T("复制样本路径"));
            menu.AppendMenu(MF_SEPARATOR, 0, _T(""));
        }
        menu.AppendMenu(MF_STRING, 8, en ? _T("Switch Workspace Folder...") : _T("切换工作区目录..."));
        menu.AppendMenu(MF_STRING, 9, en ? _T("Reset to Built-in Samples") : _T("重置为自带样本库"));
        menu.AppendMenu(MF_SEPARATOR, 0, _T(""));
        menu.AppendMenu(MF_STRING, 3, en ? _T("Expand All") : _T("全部展开"));
        menu.AppendMenu(MF_STRING, 4, en ? _T("Collapse All") : _T("全部折叠"));
        menu.AppendMenu(MF_STRING, 5, en ? _T("Refresh List") : _T("刷新样本列表"));

        UINT cmd = static_cast<UINT>(menu.TrackPopupMenu(
            TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_RIGHTBUTTON, scr.x, scr.y, this));
        if (cmd == 1 && hHit) {
            TriggerLoadByItem(hHit);
        } else if (cmd == 2 && hasDiskPath) {
            detail::copy_text_to_clipboard_w(m_hWnd, m_allEntries[static_cast<size_t>(data - 1)].desc.path);
        } else if (cmd == 6 && hasDiskPath) {
            std::wstring arg = L"/select,\"" + m_allEntries[static_cast<size_t>(data - 1)].desc.path + L"\"";
            ::ShellExecuteW(m_hWnd, L"open", L"explorer.exe", arg.c_str(), nullptr, SW_SHOWNORMAL);
        } else if (cmd == 7 && hasEntry) {
            ShowSampleFileInfo(m_allEntries[static_cast<size_t>(data - 1)].desc);
        } else if (cmd == 8) {
            BrowseAndSwitchWorkspaceFolder();
        } else if (cmd == 9) {
            ResetToDefaultSamples();
        } else if (cmd == 3 || cmd == 4) {
            HTREEITEM hRoot = m_wndTree.GetRootItem();
            while (hRoot) {
                m_wndTree.Expand(hRoot, cmd == 3 ? TVE_EXPAND : TVE_COLLAPSE);
                hRoot = m_wndTree.GetNextSiblingItem(hRoot);
            }
        } else if (cmd == 5) {
            PopulateSamples(m_workspaceSamplesDir);
        }
    }

    int HitTestToolbarBtn(CPoint pt) const {
        for (int i = 0; i < 2; ++i) {
            if (::PtInRect(&m_tbRects[i], pt)) return i;
        }
        return -1;
    }

    void ClearSearch() {
        m_searchQuery.clear();
        if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
            CString cur;
            m_wndSearch.GetWindowText(cur);
            if (!cur.IsEmpty()) m_wndSearch.SetWindowTextW(L"");
        }
        RebuildTree();
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    LRESULT WindowProc(UINT msg, WPARAM wParam, LPARAM lParam) override {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            CPaintDC dc(this);
            CRect rc;
            GetClientRect(&rc);
            const int W = rc.Width();
            const int H = rc.Height();
            if (W <= 0 || H <= 0) return 0;
            const PanePalette& P = get_pane_palette(m_bDarkTheme);
            const float dpiScale = get_dock_dpi_scale(m_hWnd);
            const int searchH = detail::dpi_scale_f(kSearchH, dpiScale);
            const int tbH = detail::dpi_scale_f(kToolbarH, dpiScale);
            const int bodyTop = searchH + tbH;

            HDC memHdc = m_memDC.Acquire(dc.GetSafeHdc(), W, bodyTop);
            if (!memHdc) return 0;
            {
                Gdiplus::Graphics g(memHdc);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

                Gdiplus::SolidBrush hdrBr(detail::gp_col(P.header));
                g.FillRectangle(&hdrBr, 0, 0, W, searchH);
                m_clearSearchRc = detail::calc_search_clear_rect(W, searchH, dpiScale);
                detail::draw_search_clear_btn(g, m_clearSearchRc, P, m_bDarkTheme,
                                              !m_searchQuery.empty(), m_hoverClearSearch);

                Gdiplus::SolidBrush tbBr(detail::gp_col(P.toolbar));
                g.FillRectangle(&tbBr, 0, searchH, W, tbH);
                Gdiplus::Pen sepPen(detail::gp_col(P.gridline), 1.0f);
                g.DrawLine(&sepPen, 0, bodyTop - 1, W, bodyTop - 1);

                const bool en = m11::i18n::IsEnglish();
                const wchar_t* labels[2] = {
                    en ? L"Folder..." : L"切换目录...",
                    en ? L"Default"   : L"默认样本"
                };
                const int padX = detail::dpi_scale_f(6, dpiScale);
                const int padY = detail::dpi_scale_f(3, dpiScale);
                const int gap = detail::dpi_scale_f(4, dpiScale);
                const int availW = (std::max)(detail::dpi_scale_f(60, dpiScale), W - padX * 2 - gap);
                const int w0 = availW * 55 / 100;
                const int w1 = availW - w0;
                m_tbRects[0] = {padX, searchH + padY, padX + w0, bodyTop - padY};
                m_tbRects[1] = {padX + w0 + gap, searchH + padY, padX + w0 + gap + w1, bodyTop - padY};

                const Gdiplus::Font& fBtn = m11::font_pool::GetCachedFont(
                    m11::font_pool::FamilyId::YaHei,
                    ((W < detail::dpi_scale_f(230, dpiScale)) ? 8.2f : 9.0f) * dpiScale);
                Gdiplus::StringFormat sfC;
                sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
                sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sfC.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                for (int i = 0; i < 2; ++i) {
                    const bool hov = (i == m_hoverTbBtn);
                    const bool isCustom = (i == 1 && !m_defaultWorkspaceSamplesDir.empty() &&
                                           _wcsicmp(m_workspaceSamplesDir.c_str(), m_defaultWorkspaceSamplesDir.c_str()) != 0);
                    Gdiplus::SolidBrush bFill(hov
                        ? detail::gp_col(P.hover)
                        : detail::gp_col(m_bDarkTheme ? RGB(11, 43, 68) : RGB(248, 250, 253)));
                    Gdiplus::Pen bPen(detail::gp_col((hov || isCustom) ? P.accent_blue : P.border), 1.0f);
                    const auto& br = m_tbRects[i];
                    detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(br.left),
                                              static_cast<Gdiplus::REAL>(br.top),
                                              static_cast<Gdiplus::REAL>(br.right - br.left),
                                              static_cast<Gdiplus::REAL>(br.bottom - br.top),
                                              3.2f, &bFill, &bPen);
                    Gdiplus::SolidBrush tBr(detail::gp_col(P.text));
                    g.DrawString(labels[i], -1, &fBtn,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(br.left),
                                                static_cast<Gdiplus::REAL>(br.top),
                                                static_cast<Gdiplus::REAL>(br.right - br.left),
                                                static_cast<Gdiplus::REAL>(br.bottom - br.top)),
                                 &sfC, &tBr);
                }
            }
            ::BitBlt(dc.GetSafeHdc(), 0, 0, W, bodyTop, memHdc, 0, 0, SRCCOPY);

            if (H > bodyTop) {
                dc.FillSolidRect(0, bodyTop, W, H - bodyTop, P.bg);
            }
            return 0;
        }
        case WM_MOUSEMOVE: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (!m_bTrackingLeave) {
                TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, m_hWnd, 0};
                ::TrackMouseEvent(&tme);
                m_bTrackingLeave = true;
            }
            int hov = HitTestToolbarBtn(pt);
            const bool hovClr = (::PtInRect(&m_clearSearchRc, pt) != FALSE);
            if (hov != m_hoverTbBtn || hovClr != m_hoverClearSearch) {
                m_hoverTbBtn = hov;
                m_hoverClearSearch = hovClr;
                Invalidate(FALSE);
            }
            return 0;
        }
        case WM_SETCURSOR: {
            if (m_hoverClearSearch && !m_searchQuery.empty()) {
                ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
                return TRUE;
            }
            break;
        }
        case WM_MOUSELEAVE:
            m_bTrackingLeave = false;
            if (m_hoverTbBtn != -1 || m_hoverClearSearch) {
                m_hoverTbBtn = -1;
                m_hoverClearSearch = false;
                Invalidate(FALSE);
            }
            return 0;
        case WM_LBUTTONUP: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (::PtInRect(&m_clearSearchRc, pt)) {
                ClearSearch();
                return 0;
            }
            int hit = HitTestToolbarBtn(pt);
            if (hit == 0) {
                BrowseAndSwitchWorkspaceFolder();
                return 0;
            }
            if (hit == 1) {
                ResetToDefaultSamples();
                return 0;
            }
            break;
        }
        case WM_SIZE: {
            int cx = LOWORD(lParam);
            int cy = HIWORD(lParam);
            const float s = get_dock_dpi_scale(m_hWnd);
            const int searchH = detail::dpi_scale_f(kSearchH, s);
            const int bodyTop = searchH + detail::dpi_scale_f(kToolbarH, s);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
                const int padX = detail::dpi_scale_f(6, s);
                const int padY = detail::dpi_scale_f(3, s);
                const int rightReserve = detail::dpi_scale_f(34, s);
                m_wndSearch.MoveWindow(padX, padY, (std::max)(20, cx - rightReserve),
                                       (std::max)(16, searchH - padY * 2 - 1));
            }
            if (::IsWindow(m_wndTree.GetSafeHwnd())) {
                m_wndTree.MoveWindow(0, bodyTop, cx, (std::max)(0, cy - bodyTop));
            }
            Invalidate(FALSE);
            return 0;
        }
        case 0x02E3: { // WM_DPICHANGED_AFTERPARENT
            m_font.DeleteObject();
            m_fontBold.DeleteObject();
            detail::ensure_ui_font(m_font, 10, FALSE, m_hWnd);
            detail::ensure_ui_font(m_fontBold, 10, TRUE, m_hWnd);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) m_wndSearch.SetFont(&m_font);
            if (::IsWindow(m_wndTree.GetSafeHwnd())) {
                m_wndTree.SetFont(&m_font);
                m_wndTree.SetItemHeight(static_cast<SHORT>(detail::dpi_scale(24, m_hWnd)));
            }
            CRect rc;
            GetClientRect(&rc);
            SendMessage(WM_SIZE, SIZE_RESTORED, MAKELPARAM(rc.Width(), rc.Height()));
            return 0;
        }
        case WM_M11_CLEAR_SEARCH:
            ClearSearch();
            return 0;
        case WM_CONTEXTMENU: {
            CPoint scr(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            HTREEITEM hHit = m_wndTree.GetSelectedItem();
            if (scr.x == -1 && scr.y == -1) {
                CRect trc{};
                if (hHit && m_wndTree.GetItemRect(hHit, &trc, TRUE)) {
                    scr = CPoint(trc.left + 12, (trc.top + trc.bottom) / 2);
                } else {
                    scr = CPoint(20, 20);
                }
                m_wndTree.ClientToScreen(&scr);
            } else {
                CPoint cl = scr;
                m_wndTree.ScreenToClient(&cl);
                UINT flags = 0;
                if (HTREEITEM hAt = m_wndTree.HitTest(cl, &flags)) {
                    hHit = hAt;
                    m_wndTree.SelectItem(hHit);
                }
            }
            ShowTreeContextMenu(scr, hHit);
            return 0;
        }
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            const PanePalette& P = get_pane_palette(m_bDarkTheme);
            ::SetTextColor(hdc, P.text);
            ::SetBkColor(hdc, P.edit_bg);
            return reinterpret_cast<LRESULT>(static_cast<HBRUSH>(m_brushEdit.GetSafeHandle()));
        }
        case WM_DESTROY:
            m_memDC.ReleaseDockCache(true);
            m_font.DeleteObject();
            m_fontBold.DeleteObject();
            m_brushBg.DeleteObject();
            m_brushHeader.DeleteObject();
            m_brushEdit.DeleteObject();
            break;
        case WM_COMMAND: {
            if (LOWORD(wParam) == IDC_SEARCH_EDIT && HIWORD(wParam) == EN_CHANGE) {
                CString txt;
                m_wndSearch.GetWindowText(txt);
                m_searchQuery = static_cast<LPCWSTR>(txt);
                RebuildTree();
                Invalidate(FALSE);
                return 0;
            }
            break;
        }
        case WM_NOTIFY: {
            NMHDR* pNmh = reinterpret_cast<NMHDR*>(lParam);
            if (pNmh && pNmh->idFrom == IDC_SAMPLE_TREE) {
                if (pNmh->code == NM_CUSTOMDRAW) {
                    auto* pTVCD = reinterpret_cast<NMTVCUSTOMDRAW*>(lParam);
                    const PanePalette& P = get_pane_palette(m_bDarkTheme);
                    if (pTVCD->nmcd.dwDrawStage == CDDS_PREPAINT) {
                        return CDRF_NOTIFYITEMDRAW;
                    }
                    if (pTVCD->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                        const bool sel = (pTVCD->nmcd.uItemState & CDIS_SELECTED) != 0;
                        const bool hot = (pTVCD->nmcd.uItemState & CDIS_HOT) != 0;
                        const bool isGroup = (pTVCD->nmcd.lItemlParam == 0);
                        if (sel) {
                            pTVCD->clrTextBk = P.selection;
                            pTVCD->clrText = m_bDarkTheme ? RGB(255, 255, 255) : P.text;
                        } else if (hot) {
                            pTVCD->clrTextBk = P.hover;
                            pTVCD->clrText = P.text;
                        } else {
                            pTVCD->clrTextBk = P.bg;
                            pTVCD->clrText = isGroup ? P.accent_blue : P.text;
                        }
                        if (isGroup) {
                            ::SelectObject(pTVCD->nmcd.hdc, m_fontBold.GetSafeHandle());
                            return CDRF_NEWFONT;
                        }
                        return CDRF_DODEFAULT;
                    }
                } else if (pNmh->code == TVN_SELCHANGED) {
                    auto* pTV = reinterpret_cast<NMTREEVIEW*>(lParam);
                    if (!m_bPopulating && pTV->action != TVC_UNKNOWN) {
                        TriggerLoadByItem(pTV->itemNew.hItem);
                    }
                    return 0;
                } else if (pNmh->code == NM_DBLCLK) {
                    CPoint pt;
                    ::GetCursorPos(&pt);
                    m_wndTree.ScreenToClient(&pt);
                    UINT flags = 0;
                    HTREEITEM hHit = m_wndTree.HitTest(pt, &flags);
                    if (hHit && (flags & TVHT_ONITEM)) {
                        TriggerLoadByItem(hHit);
                    }
                    return 0;
                } else if (pNmh->code == NM_RCLICK) {
                    CPoint scr, cl;
                    ::GetCursorPos(&scr);
                    cl = scr;
                    m_wndTree.ScreenToClient(&cl);
                    UINT flags = 0;
                    HTREEITEM hHit = m_wndTree.HitTest(cl, &flags);
                    if (hHit) m_wndTree.SelectItem(hHit);
                    ShowTreeContextMenu(scr, hHit);
                    return 0;
                }
            }
            break;
        }
        default:
            break;
        }
        return CWnd::WindowProc(msg, wParam, lParam);
    }

    CWnd* m_pNotifyTarget = nullptr;
    bool m_bDarkTheme = true;
    bool m_bPopulating = false;
    bool m_bTrackingLeave = false;
    bool m_hoverClearSearch = false;
    int m_hoverTbBtn = -1;
    RECT m_clearSearchRc{};
    RECT m_tbRects[2]{};
    size_t m_workspaceCount = 0;
    std::wstring m_defaultWorkspaceSamplesDir;
    std::wstring m_workspaceSamplesDir;
    std::wstring m_searchQuery;
    std::wstring m_activeSampleKey;
    std::vector<SampleEntry> m_allEntries;
    std::vector<TreeBinding> m_treeBindings;

    CEdit m_wndSearch;
    CTreeCtrl m_wndTree;
    CFont m_font;
    CFont m_fontBold;
    CBrush m_brushBg;
    CBrush m_brushHeader;
    CBrush m_brushEdit;
    detail::DockPersistentMemDC m_memDC;
};

// ============================================================================
// 3. CM11WorkflowPane (Right Top, ID_PANE_WORKFLOW = 5103)
// ============================================================================

class CM11WorkflowPane : public CWnd {
public:
    std::function<void(int)> on_delete_op;
    std::function<void(int)> on_edit_op;
    std::function<void(int, int)> on_move_op;
    std::function<void(int)> on_select_frame;
    std::function<void(UINT)> on_command;
    std::function<void(int)> on_undo_steps;
    std::function<void(int)> on_redo_steps;

    // Stage 28 explicit operator & study-frame callbacks
    std::function<void(int)> on_op_toggle;
    std::function<void(int)> on_op_edit;
    std::function<void(int, int)> on_op_move;
    std::function<void(int)> on_op_delete;
    std::function<void()> on_op_clear;
    std::function<void()> on_save_smartflow;
    std::function<void(int)> on_frame_focus;
    std::function<void(int)> on_frame_props;
    std::function<void(int)> on_frame_quickmax;
    std::function<void(int)> on_frame_clone;
    std::function<void(int)> on_frame_hide_or_del;

    CM11WorkflowPane() = default;
    ~CM11WorkflowPane() override = default;

    BOOL CreatePaneWnd(CWnd* pParent, UINT nID = ID_PANE_WORKFLOW) {
        m_pNotifyTarget = pParent;
        LPCTSTR cls = AfxRegisterWndClass(
            CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW,
            ::LoadCursor(nullptr, IDC_ARROW),
            nullptr,
            nullptr);
        if (!CWnd::Create(cls, _T("工作流程"),
                          WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                          CRect(0, 0, 350, 290), pParent, nID)) {
            return FALSE;
        }

        detail::ensure_ui_font(m_font, 10, FALSE, m_hWnd);
        m_wndSearch.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                           CRect(6, 3, 316, 24), this, IDC_SEARCH_EDIT);
        m_wndSearch.SetFont(&m_font);
        m_wndSearch.SendMessage(EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(
            m11::i18n::Tr(L"筛选算子或研究视图...", L"Filter operators or frames...")));
        detail::AttachSearchEscHook(m_wndSearch.GetSafeHwnd());
        UpdateThemeBrushes();
        return TRUE;
    }

    void SetNotifyTarget(CWnd* pTarget) { m_pNotifyTarget = pTarget; }

    void SetDarkTheme(bool dark) {
        m_bDarkTheme = dark;
        UpdateThemeBrushes();
        if (::IsWindow(m_hWnd)) {
            Invalidate(FALSE);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
                m_wndSearch.RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE);
            }
        }
    }

    void RefreshLanguage() {
        if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
            m_wndSearch.SendMessage(EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(
                m11::i18n::Tr(L"筛选算子或研究视图...", L"Filter operators or frames...")));
        }
        RefreshToolbarAndInvalidate();
    }

    void SetWorkflowData(const mt::StudiableGrid* pGrid,
                         const std::vector<mt::OpRecord>* pOps,
                         const m11::CanvasViewState* pViewState,
                         bool canUndo = false,
                         bool canRedo = false) {
        m_pGrid = pGrid;
        m_pOps = pOps;
        m_pViewState = pViewState;
        m_bCanUndo = canUndo;
        m_bCanRedo = canRedo;
        RefreshToolbarAndInvalidate();
    }

    void SetWorkflow(const mt::StudiableGrid* pGrid,
                     const std::vector<mt::OpRecord>* pOps,
                     const m11::CanvasViewState* pViewState,
                     bool canUndo = false,
                     bool canRedo = false) {
        SetWorkflowData(pGrid, pOps, pViewState, canUndo, canRedo);
    }

    void SetUndoRedoHistory(std::vector<std::wstring> undoDescs,
                            std::vector<std::wstring> redoDescs) {
        if (undoDescs.size() > 16) undoDescs.resize(16);
        if (redoDescs.size() > 16) redoDescs.resize(16);
        m_undoHistory = std::move(undoDescs);
        m_redoHistory = std::move(redoDescs);
        m_bCanUndo = !m_undoHistory.empty();
        m_bCanRedo = !m_redoHistory.empty();
        RefreshToolbarAndInvalidate();
    }

    static std::vector<std::wstring> FormatHistoryEntries(const std::vector<std::wstring>& raw, bool isRedo) {
        const bool en = m11::i18n::IsEnglish();
        const wchar_t* prefix = isRedo ? (en ? L"Redo to: " : L"重做至: ")
                                       : (en ? L"Undo to: " : L"撤销至: ");
        std::vector<std::wstring> out;
        const size_t n = (std::min<size_t>)(16, raw.size());
        out.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            const std::wstring& src = raw[i];
            std::wstring desc = src;
            if (en && m11::i18n::detail::ContainsCjkW(src)) {
                std::wstring tr = m11::i18n::TranslateStatusTip(src);
                desc = (tr == L"Ready" || m11::i18n::detail::ContainsCjkW(tr))
                    ? (L"Step #" + std::to_wstring(i + 1))
                    : tr;
            }
            out.push_back(std::wstring(prefix) + std::to_wstring(i + 1) + L". " + desc);
        }
        return out;
    }

    std::vector<std::wstring> GetUndoHistoryEntriesForTest() const {
        return FormatHistoryEntries(m_undoHistory, false);
    }

    std::vector<std::wstring> GetRedoHistoryEntriesForTest() const {
        return FormatHistoryEntries(m_redoHistory, true);
    }

    bool GetUndoRedoBtnRectsForTest(CRect& outUndo, CRect& outRedo, CRect& outHistory) const {
        if (::IsWindow(m_hWnd)) {
            CRect rc;
            GetClientRect(&rc);
            if (rc.Width() > 0) {
                const_cast<CM11WorkflowPane*>(this)->UpdateToolbarLayout(rc.Width());
            }
        }
        bool hasU = false, hasR = false, hasH = false;
        for (const auto& b : m_tbBtns) {
            if (b.action == 1) { outUndo = b.rc; hasU = true; }
            else if (b.action == 2) { outRedo = b.rc; hasR = true; }
            else if (b.action == 11) { outHistory = b.rc; hasH = true; }
        }
        return hasU && hasR && hasH;
    }

    bool IsDocLocked() const {
        return m_pViewState && m_pViewState->doc_locked;
    }

    bool GetOpNodeClientRect(int opIdx, CRect& outRect) const {
        for (const auto& n : m_nodeRects) {
            if (n.kind == NodeKind::OpItem && n.index == opIdx) {
                outRect = n.rc;
                return true;
            }
        }
        return false;
    }

    bool GetOpNodeToggleRect(int opIdx, CRect& outRect) const {
        for (const auto& n : m_nodeRects) {
            if (n.kind == NodeKind::OpItem && n.index == opIdx) {
                outRect = n.rc_toggle;
                return true;
            }
        }
        return false;
    }

    int HitTestOpToggle(CPoint pt) const {
        bool onClose = false, onToggle = false;
        int idx = HitTestTree(pt, &onClose, &onToggle);
        if (idx >= 0 && onToggle && m_nodeRects[static_cast<size_t>(idx)].kind == NodeKind::OpItem) {
            return m_nodeRects[static_cast<size_t>(idx)].index;
        }
        return -1;
    }

    bool TriggerToggleOp(int opIdx) {
        if (IsDocLocked() || !m_pOps || opIdx < 0 || opIdx >= static_cast<int>(m_pOps->size())) return false;
        NotifyToggleOp(opIdx);
        return true;
    }

    void ExpandAllBranches() {
        m_opsExpanded = true;
        m_studiesExpanded = true;
        Invalidate(FALSE);
    }

    void CollapseAllBranches() {
        m_opsExpanded = false;
        m_studiesExpanded = false;
        Invalidate(FALSE);
    }

    CRect GetClearSearchBtnRect() const {
        if (!::IsWindow(m_hWnd)) return CRect{};
        CRect rc;
        GetClientRect(&rc);
        return detail::calc_search_clear_rect(rc.Width(), SearchBarH(), get_dock_dpi_scale(m_hWnd));
    }

    std::wstring GetSearchText() const {
        if (!::IsWindow(m_wndSearch.GetSafeHwnd())) return m_searchQuery;
        CString txt;
        m_wndSearch.GetWindowText(txt);
        return static_cast<LPCWSTR>(txt);
    }

    void TriggerClearSearch() { ClearSearch(); }

protected:
    static constexpr UINT IDC_SEARCH_EDIT = 5301;
    static constexpr int kSearchBarH = 28;
    static constexpr int kToolbarH   = 32;
    static constexpr int kBodyTop    = kSearchBarH + kToolbarH;

    int SearchBarH() const noexcept { return detail::dpi_scale(kSearchBarH, m_hWnd); }
    int ToolbarH() const noexcept { return detail::dpi_scale(kToolbarH, m_hWnd); }
    int BodyTop() const noexcept { return SearchBarH() + ToolbarH(); }

    enum class NodeKind : int {
        Root = 0,
        OpsHeader = 1,
        OpItem = 2,
        StudiesHeader = 3,
        StudyFrame = 4,
    };

    struct TreeNodeRect {
        NodeKind kind;
        int index = -1;
        RECT rc{};
        RECT rc_close{};
        RECT rc_toggle{};
    };

    struct ToolbarBtn {
        UINT cmd_id;
        int action; // 1=undo, 2=redo, 3=expand, 4=collapse, 5=clear
        const wchar_t* label;
        RECT rc;
        bool enabled;
    };

    void RefreshToolbarAndInvalidate() {
        if (::IsWindow(m_hWnd)) {
            CRect rc;
            GetClientRect(&rc);
            if (rc.Width() > 0) UpdateToolbarLayout(rc.Width());
            Invalidate(FALSE);
        }
    }

    void UpdateThemeBrushes() {
        const PanePalette& P = get_pane_palette(m_bDarkTheme);
        m_brushEdit.DeleteObject();
        m_brushEdit.CreateSolidBrush(P.edit_bg);
    }

    int HitTestToolbar(CPoint pt) const {
        for (int i = 0; i < static_cast<int>(m_tbBtns.size()); ++i) {
            if (::PtInRect(&m_tbBtns[i].rc, pt)) return i;
        }
        return -1;
    }

    int HitTestTree(CPoint pt, bool* pOnClose = nullptr, bool* pOnToggle = nullptr) const {
        if (pOnClose) *pOnClose = false;
        if (pOnToggle) *pOnToggle = false;
        for (int i = 0; i < static_cast<int>(m_nodeRects.size()); ++i) {
            if (::PtInRect(&m_nodeRects[i].rc, pt)) {
                if (m_nodeRects[i].kind == NodeKind::OpItem) {
                    if (pOnClose && ::PtInRect(&m_nodeRects[i].rc_close, pt)) {
                        *pOnClose = true;
                    }
                    if (pOnToggle && ::PtInRect(&m_nodeRects[i].rc_toggle, pt)) {
                        *pOnToggle = true;
                    }
                }
                return i;
            }
        }
        return -1;
    }

    void NotifyToggleOp(int opIdx) {
        if (on_op_toggle) {
            on_op_toggle(opIdx);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_WF_TOGGLE_OP, static_cast<WPARAM>(opIdx), 0);
            }
        }
    }

    void NotifyDeleteOp(int opIdx) {
        if (on_op_delete) {
            on_op_delete(opIdx);
        } else if (on_delete_op) {
            on_delete_op(opIdx);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_WF_DELETE_OP, static_cast<WPARAM>(opIdx), 0);
            }
        }
    }

    void NotifyEditOp(int opIdx) {
        if (on_op_edit) {
            on_op_edit(opIdx);
        } else if (on_edit_op) {
            on_edit_op(opIdx);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_WF_EDIT_OP, static_cast<WPARAM>(opIdx), 0);
            }
        }
    }

    void NotifyMoveOp(int opIdx, int delta) {
        if (on_op_move) {
            on_op_move(opIdx, delta);
        } else if (on_move_op) {
            on_move_op(opIdx, delta);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_WF_MOVE_OP, static_cast<WPARAM>(opIdx), static_cast<LPARAM>(delta));
            }
        }
    }

    void NotifyClearOps() {
        if (on_op_clear) {
            on_op_clear();
        } else {
            NotifyCommand(4230);
        }
    }

    void NotifySaveSmartFlow() {
        if (on_save_smartflow) {
            on_save_smartflow();
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_WF_SAVE_SMARTFLOW, 0, 0);
            } else {
                NotifyCommand(4459);
            }
        }
    }

    void NotifySelectFrame(int frameIdx) {
        if (on_frame_focus) {
            on_frame_focus(frameIdx);
        } else if (on_select_frame) {
            on_select_frame(frameIdx);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_WF_SELECT_FRAME, static_cast<WPARAM>(frameIdx), 0);
            }
        }
    }

    void NotifyFrameProps(int frameIdx) {
        if (on_frame_props) {
            on_frame_props(frameIdx);
        } else {
            NotifySelectFrame(frameIdx);
            NotifyCommand(4620);
        }
    }

    void NotifyFrameQuickMax(int frameIdx) {
        if (on_frame_quickmax) {
            on_frame_quickmax(frameIdx);
        } else {
            NotifySelectFrame(frameIdx);
            NotifyCommand(4618);
        }
    }

    void NotifyFrameClone(int frameIdx) {
        if (on_frame_clone) {
            on_frame_clone(frameIdx);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_WF_FRAME_ACTION, static_cast<WPARAM>(frameIdx), 4);
            }
        }
    }

    void NotifyFrameHideOrDel(int frameIdx) {
        if (on_frame_hide_or_del) {
            on_frame_hide_or_del(frameIdx);
        } else {
            NotifySelectFrame(frameIdx);
            NotifyCommand(4014);
        }
    }

    void NotifyCommand(UINT cmdId) {
        if (on_command) {
            on_command(cmdId);
        } else {
            detail::dispatch_cmd(m_pNotifyTarget, GetParent(), cmdId);
        }
    }

    void NotifyUndoSteps(int steps) {
        if (IsDocLocked()) return;
        const int s = (std::max)(1, steps);
        if (on_undo_steps) {
            on_undo_steps(s);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_UNDO_STEPS, static_cast<WPARAM>(s), 0);
            }
        }
    }

    void NotifyRedoSteps(int steps) {
        if (IsDocLocked()) return;
        const int s = (std::max)(1, steps);
        if (on_redo_steps) {
            on_redo_steps(s);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_REDO_STEPS, static_cast<WPARAM>(s), 0);
            }
        }
    }

    void UpdateToolbarLayout(int W) {
        const bool locked = IsDocLocked();
        const int opCount = m_pOps ? static_cast<int>(m_pOps->size()) : 0;
        const bool canUndo = !locked && (m_bCanUndo || !m_undoHistory.empty() || opCount > 0);
        const bool canRedo = !locked && (m_bCanRedo || !m_redoHistory.empty());
        const bool canHistory = !locked && (canUndo || canRedo || !m_undoHistory.empty() || !m_redoHistory.empty());
        const bool canClear = !locked && opCount > 0;
        const bool en = m11::i18n::IsEnglish();
        m_tbBtns = {
            {4008, 1,  en ? L"Undo"      : L"撤销",   {}, canUndo},
            {4009, 2,  en ? L"Redo"      : L"重做",   {}, canRedo},
            {0,    11, en ? L"History ▾" : L"历史 ▾", {}, canHistory},
            {0,    3,  en ? L"Exp"       : L"展开",   {}, true},
            {0,    4,  en ? L"Col"       : L"折叠",   {}, true},
            {4230, 5,  en ? L"Clr"       : L"清空",   {}, canClear},
        };
        const float dpiScale = get_dock_dpi_scale(m_hWnd);
        const int searchH = detail::dpi_scale_f(kSearchBarH, dpiScale);
        const int bodyTop = searchH + detail::dpi_scale_f(kToolbarH, dpiScale);
        const int nBtns = static_cast<int>(m_tbBtns.size());
        const int gap = detail::dpi_scale_f(3, dpiScale);
        const int padX = detail::dpi_scale_f(4, dpiScale);
        const int padY = detail::dpi_scale_f(4, dpiScale);
        const int minBtnW = detail::dpi_scale_f(24, dpiScale);
        const int availW = (std::max)(nBtns * minBtnW, W - padX * 2 - gap * (nBtns - 1));
        static constexpr int kWeights[6] = {11, 11, 13, 10, 10, 10}; // sum = 65
        int bx = padX;
        int used = 0;
        for (int i = 0; i < nBtns; ++i) {
            const int bw = (i == nBtns - 1) ? (std::max)(minBtnW, availW - used)
                                            : (std::max)(minBtnW, (availW * kWeights[i]) / 65);
            used += bw;
            m_tbBtns[i].rc = {bx, searchH + padY, bx + bw, bodyTop - padY};
            bx += bw + gap;
        }
    }

    void ShowUndoRedoHistoryMenu(CPoint clientPt) {
        CPoint scr = clientPt;
        ClientToScreen(&scr);
        CMenu menu;
        menu.CreatePopupMenu();
        const bool en = m11::i18n::IsEnglish();
        const bool locked = IsDocLocked();
        const auto undoEntries = GetUndoHistoryEntriesForTest();
        const auto redoEntries = GetRedoHistoryEntriesForTest();
        const UINT lockFlag = locked ? MF_GRAYED : 0;

        for (size_t i = 0; i < undoEntries.size(); ++i) {
            menu.AppendMenu(MF_STRING | lockFlag, static_cast<UINT>(101 + i), undoEntries[i].c_str());
        }
        if (!undoEntries.empty() && !redoEntries.empty()) {
            menu.AppendMenu(MF_SEPARATOR, 0, _T(""));
        }
        for (size_t i = 0; i < redoEntries.size(); ++i) {
            menu.AppendMenu(MF_STRING | lockFlag, static_cast<UINT>(201 + i), redoEntries[i].c_str());
        }
        if (undoEntries.empty() && redoEntries.empty()) {
            menu.AppendMenu(MF_STRING | MF_GRAYED, 0,
                            en ? _T("(No undo/redo history)") : _T("(暂无撤销/重做历史)"));
        }

        const UINT cmd = static_cast<UINT>(menu.TrackPopupMenu(
            TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_RIGHTBUTTON, scr.x, scr.y, this));
        if (!locked && cmd >= 101 && cmd <= 116) {
            NotifyUndoSteps(static_cast<int>(cmd - 100));
        } else if (!locked && cmd >= 201 && cmd <= 216) {
            NotifyRedoSteps(static_cast<int>(cmd - 200));
        }
    }

    static void FormatOpDisplayText(int idx, const mt::OpRecord& op, wchar_t* buf, size_t cap) {
        if (!buf || cap == 0) return;
        const std::string& id = op.op_id;
        const std::wstring opLbl = m11::i18n::WorkflowOpEn(id, op.label);
        const wchar_t* bypassPfx = !op.enabled
            ? (m11::i18n::IsEnglish() ? L"[Bypass] " : L"[旁路] ")
            : L"";
        if (id == "threshold") {
            std::swprintf(buf, cap, L"%d. %ls%ls (%.1f..%.1f%%)", idx + 1, bypassPfx, opLbl.c_str(), op.p1, op.p2);
        } else if (id == "resample") {
            const double scale = (op.p1 > 0.0) ? op.p1 : 0.5;
            std::swprintf(buf, cap, L"%d. %ls%ls (%.2g×)", idx + 1, bypassPfx, opLbl.c_str(), scale);
        } else if (id == "tip_deconv") {
            const double rad = (op.p1 > 0.0) ? op.p1 : 2.0;
            std::swprintf(buf, cap, L"%d. %ls%ls (R=%.1fµm)", idx + 1, bypassPfx, opLbl.c_str(), rad);
        } else if (id == "bandpass_iso") {
            std::swprintf(buf, cap, L"%d. %ls%ls (%.1f..%.1fµm)", idx + 1, bypassPfx, opLbl.c_str(), op.p1, op.p2);
        } else if (id == "bandpass") {
            const double hiCut = (op.p1 > op.cutoff_um) ? op.p1 : (op.cutoff_um * 4.0);
            std::swprintf(buf, cap, L"%d. %ls%ls (%.1f..%.1fµm)", idx + 1, bypassPfx, opLbl.c_str(), op.cutoff_um, hiCut);
        } else if (id == "extract_roi") {
            std::swprintf(buf, cap, L"%d. %ls%ls (ROI %.2g×%.2g)", idx + 1, bypassPfx, opLbl.c_str(), op.p3, op.cutoff_um);
        } else if (id == "remove_outliers" || id == "outliers_remove") {
            const double sig = (op.p1 > 0.0) ? op.p1 : 3.0;
            std::swprintf(buf, cap, L"%d. %ls%ls (%.1fσ)", idx + 1, bypassPfx, opLbl.c_str(), sig);
        } else if (id == "morph_open" || id == "morph_close" || id == "morph_filter") {
            const int r = (op.p1 > 0.0) ? static_cast<int>(std::llround(op.p1)) : 2;
            std::swprintf(buf, cap, L"%d. %ls%ls (r=%d)", idx + 1, bypassPfx, opLbl.c_str(), r);
        } else if (id == "z_scale_offset") {
            const double sc = (op.p1 != 0.0) ? op.p1 : 1.0;
            std::swprintf(buf, cap, L"%d. %ls%ls (×%.2g%+.2g)", idx + 1, bypassPfx, opLbl.c_str(), sc, op.p2);
        } else if (op.cutoff_um > 0.0) {
            std::swprintf(buf, cap, L"%d. %ls%ls (%.1f µm)", idx + 1, bypassPfx, opLbl.c_str(), op.cutoff_um);
        } else {
            std::swprintf(buf, cap, L"%d. %ls%ls", idx + 1, bypassPfx, opLbl.c_str());
        }
    }

    void ClearSearch() {
        m_searchQuery.clear();
        if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
            CString cur;
            m_wndSearch.GetWindowText(cur);
            if (!cur.IsEmpty()) m_wndSearch.SetWindowTextW(L"");
        }
        m_scrollY = 0;
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    LRESULT WindowProc(UINT msg, WPARAM wParam, LPARAM lParam) override {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            OnPaintImpl();
            return 0;
        case WM_SIZE: {
            int cx = LOWORD(lParam);
            const float s = get_dock_dpi_scale(m_hWnd);
            const int searchH = detail::dpi_scale_f(kSearchBarH, s);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
                const int padX = detail::dpi_scale_f(6, s);
                const int padY = detail::dpi_scale_f(3, s);
                const int rightReserve = detail::dpi_scale_f(34, s);
                m_wndSearch.MoveWindow(padX, padY, (std::max)(20, cx - rightReserve),
                                       (std::max)(16, searchH - padY * 2 - 1));
            }
            UpdateToolbarLayout(cx);
            Invalidate(FALSE);
            return 0;
        }
        case 0x02E3: { // WM_DPICHANGED_AFTERPARENT
            m_font.DeleteObject();
            detail::ensure_ui_font(m_font, 10, FALSE, m_hWnd);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) m_wndSearch.SetFont(&m_font);
            CRect rc;
            GetClientRect(&rc);
            SendMessage(WM_SIZE, SIZE_RESTORED, MAKELPARAM(rc.Width(), rc.Height()));
            return 0;
        }
        case WM_M11_CLEAR_SEARCH:
            ClearSearch();
            return 0;
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            const PanePalette& P = get_pane_palette(m_bDarkTheme);
            ::SetTextColor(hdc, P.text);
            ::SetBkColor(hdc, P.edit_bg);
            return reinterpret_cast<LRESULT>(static_cast<HBRUSH>(m_brushEdit.GetSafeHandle()));
        }
        case WM_DESTROY:
            m_memDC.ReleaseDockCache(true);
            m_font.DeleteObject();
            m_brushEdit.DeleteObject();
            break;
        case WM_COMMAND: {
            if (LOWORD(wParam) == IDC_SEARCH_EDIT && HIWORD(wParam) == EN_CHANGE) {
                CString txt;
                m_wndSearch.GetWindowText(txt);
                m_searchQuery = static_cast<LPCWSTR>(txt);
                m_scrollY = 0;
                Invalidate(FALSE);
                return 0;
            }
            break;
        }
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            const int step = (delta > 0) ? -detail::dpi_scale(28, m_hWnd) : detail::dpi_scale(28, m_hWnd);
            CRect rc;
            GetClientRect(&rc);
            int viewH = (std::max)(1, rc.Height() - BodyTop());
            int maxScroll = (std::max)(0, m_totalBodyH - viewH);
            m_scrollY = (std::clamp)(m_scrollY + step, 0, maxScroll);
            Invalidate(FALSE);
            return 0;
        }
        case WM_MOUSEMOVE: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (!m_bTrackingLeave) {
                TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, m_hWnd, 0};
                ::TrackMouseEvent(&tme);
                m_bTrackingLeave = true;
            }
            int hovTb = HitTestToolbar(pt);
            bool onClose = false, onToggle = false;
            int hovNode = (pt.y >= BodyTop()) ? HitTestTree(pt, &onClose, &onToggle) : -1;
            const bool hovClr = (::PtInRect(&m_clearSearchRc, pt) != FALSE);
            if (hovTb != m_hoverTb || hovNode != m_hoverNode ||
                onClose != m_hoverOnClose || onToggle != m_hoverOnToggle || hovClr != m_hoverClearSearch) {
                m_hoverTb = hovTb;
                m_hoverNode = hovNode;
                m_hoverOnClose = onClose;
                m_hoverOnToggle = onToggle;
                m_hoverClearSearch = hovClr;
                Invalidate(FALSE);
            }
            return 0;
        }
        case WM_SETCURSOR: {
            if ((m_hoverClearSearch && !m_searchQuery.empty()) ||
                (!IsDocLocked() && (m_hoverOnToggle || m_hoverOnClose))) {
                ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
                return TRUE;
            }
            break;
        }
        case WM_MOUSELEAVE:
            m_bTrackingLeave = false;
            if (m_hoverTb != -1 || m_hoverNode != -1 || m_hoverOnClose || m_hoverOnToggle || m_hoverClearSearch) {
                m_hoverTb = -1;
                m_hoverNode = -1;
                m_hoverOnClose = false;
                m_hoverOnToggle = false;
                m_hoverClearSearch = false;
                Invalidate(FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            SetFocus();
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (::PtInRect(&m_clearSearchRc, pt)) {
                ClearSearch();
                return 0;
            }
            const bool locked = IsDocLocked();
            int tbIdx = HitTestToolbar(pt);
            if (tbIdx >= 0 && m_tbBtns[tbIdx].enabled) {
                const auto btn = m_tbBtns[tbIdx];
                if (btn.action == 1) {
                    if (!locked) NotifyUndoSteps(1);
                } else if (btn.action == 2) {
                    if (!locked) NotifyRedoSteps(1);
                } else if (btn.action == 11) {
                    ShowUndoRedoHistoryMenu(CPoint(btn.rc.left, btn.rc.bottom));
                } else if (btn.action == 3) {
                    ExpandAllBranches();
                } else if (btn.action == 4) {
                    CollapseAllBranches();
                } else if (btn.action == 5) {
                    if (!locked) NotifyClearOps();
                } else if (btn.cmd_id != 0) {
                    const bool mutates = (btn.cmd_id == 4008 || btn.cmd_id == 4009 || btn.cmd_id == 4230);
                    if (!locked || !mutates) {
                        NotifyCommand(btn.cmd_id);
                    }
                }
                return 0;
            }
            if (pt.y >= BodyTop()) {
                bool onClose = false, onToggle = false;
                int nIdx = HitTestTree(pt, &onClose, &onToggle);
                if (nIdx >= 0) {
                    const auto& n = m_nodeRects[nIdx];
                    if (n.kind == NodeKind::OpsHeader) {
                        m_opsExpanded = !m_opsExpanded;
                        Invalidate(FALSE);
                    } else if (n.kind == NodeKind::StudiesHeader) {
                        m_studiesExpanded = !m_studiesExpanded;
                        Invalidate(FALSE);
                    } else if (n.kind == NodeKind::OpItem) {
                        if (onToggle) {
                            if (!locked) NotifyToggleOp(n.index);
                        } else if (onClose) {
                            if (!locked) NotifyDeleteOp(n.index);
                        } else {
                            m_selectedOp = n.index;
                            Invalidate(FALSE);
                        }
                    } else if (n.kind == NodeKind::StudyFrame) {
                        NotifySelectFrame(n.index);
                    }
                }
            }
            return 0;
        }
        case WM_LBUTTONDBLCLK: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (pt.y >= BodyTop()) {
                bool onClose = false, onToggle = false;
                int nIdx = HitTestTree(pt, &onClose, &onToggle);
                if (nIdx >= 0 && !onClose && !onToggle) {
                    const auto& n = m_nodeRects[nIdx];
                    if (n.kind == NodeKind::OpItem) {
                        m_selectedOp = n.index;
                        NotifyEditOp(n.index);
                    } else if (n.kind == NodeKind::StudyFrame) {
                        NotifyFrameProps(n.index);
                    }
                }
            }
            return 0;
        }
        case WM_RBUTTONUP: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            const int tbIdx = HitTestToolbar(pt);
            if (tbIdx >= 0 && (m_tbBtns[tbIdx].action == 1 || m_tbBtns[tbIdx].action == 2 || m_tbBtns[tbIdx].action == 11)) {
                ShowUndoRedoHistoryMenu(pt);
                return 0;
            }
            if (pt.y >= BodyTop()) {
                int nIdx = HitTestTree(pt, nullptr, nullptr);
                ShowContextMenu(pt, nIdx);
            }
            return 0;
        }
        case WM_CONTEXTMENU: {
            CPoint scr(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            const int bodyTop = BodyTop();
            CPoint pt(18, bodyTop + 12);
            int nIdx = -1;
            if (scr.x == -1 && scr.y == -1) {
                if (m_selectedOp >= 0) {
                    CRect orc{};
                    if (GetOpNodeClientRect(m_selectedOp, orc)) {
                        pt = CPoint((orc.left + orc.right) / 2, (orc.top + orc.bottom) / 2);
                        nIdx = HitTestTree(pt, nullptr, nullptr);
                    }
                }
            } else {
                pt = scr;
                ScreenToClient(&pt);
                const int tbIdx = HitTestToolbar(pt);
                if (tbIdx >= 0 && (m_tbBtns[tbIdx].action == 1 || m_tbBtns[tbIdx].action == 2 || m_tbBtns[tbIdx].action == 11)) {
                    ShowUndoRedoHistoryMenu(pt);
                    return 0;
                }
                if (pt.y >= bodyTop) nIdx = HitTestTree(pt, nullptr, nullptr);
            }
            ShowContextMenu(pt, nIdx);
            return 0;
        }
        default:
            break;
        }
        return CWnd::WindowProc(msg, wParam, lParam);
    }

    void ShowContextMenu(CPoint clientPt, int nodeIdx) {
        CPoint scr = clientPt;
        ClientToScreen(&scr);
        CMenu menu;
        menu.CreatePopupMenu();
        const bool en = m11::i18n::IsEnglish();
        const bool locked = IsDocLocked();
        const bool hasHist = !m_undoHistory.empty() || !m_redoHistory.empty() || m_bCanUndo || m_bCanRedo;

        if (nodeIdx >= 0 && m_nodeRects[nodeIdx].kind == NodeKind::OpItem) {
            int opIdx = m_nodeRects[nodeIdx].index;
            int opCount = m_pOps ? static_cast<int>(m_pOps->size()) : 0;
            const bool validOp = (opIdx >= 0 && opIdx < opCount);
            const bool opEnabled = validOp ? (*m_pOps)[static_cast<size_t>(opIdx)].enabled : true;
            const UINT lockDis = (locked || !validOp) ? MF_GRAYED : 0;
            menu.AppendMenu(MF_STRING | lockDis, 1, en ? _T("Edit Operator Parameters...") : _T("编辑算子参数..."));
            menu.AppendMenu(MF_STRING | lockDis, 5,
                            opEnabled ? (en ? _T("Bypass Operator") : _T("旁路此算子"))
                                      : (en ? _T("Enable Operator") : _T("启用此算子")));
            menu.AppendMenu(MF_STRING | ((locked || !validOp || opIdx <= 0) ? MF_GRAYED : 0), 3, en ? _T("Move Up ↑") : _T("上移一步 ↑"));
            menu.AppendMenu(MF_STRING | ((locked || !validOp || opIdx + 1 >= opCount) ? MF_GRAYED : 0), 4, en ? _T("Move Down ↓") : _T("下移一步 ↓"));
            menu.AppendMenu(MF_STRING | lockDis, 2, en ? _T("Delete Operator") : _T("删除此算子"));
            menu.AppendMenu(MF_SEPARATOR, 0, _T(""));
            menu.AppendMenu(MF_STRING | ((locked || !hasHist) ? MF_GRAYED : 0), 12,
                            en ? _T("Undo/Redo History") : _T("撤销/重做历史"));
            menu.AppendMenu(MF_STRING | ((locked || opCount == 0) ? MF_GRAYED : 0), 6, en ? _T("Clear All Operators") : _T("清空全部算子"));
            menu.AppendMenu(MF_STRING | (opCount == 0 ? MF_GRAYED : 0), 7, en ? _T("Save as SmartFlow...") : _T("保存为 SmartFlow..."));

            UINT cmd = static_cast<UINT>(menu.TrackPopupMenu(
                TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_RIGHTBUTTON, scr.x, scr.y, this));
            if (cmd == 1 && !locked && validOp) NotifyEditOp(opIdx);
            else if (cmd == 5 && !locked && validOp) NotifyToggleOp(opIdx);
            else if (cmd == 2 && !locked && validOp) NotifyDeleteOp(opIdx);
            else if (cmd == 3 && !locked && validOp && opIdx > 0) NotifyMoveOp(opIdx, -1);
            else if (cmd == 4 && !locked && validOp && opIdx + 1 < opCount) NotifyMoveOp(opIdx, +1);
            else if (cmd == 12 && !locked) ShowUndoRedoHistoryMenu(clientPt);
            else if (cmd == 6 && !locked && opCount > 0) NotifyClearOps();
            else if (cmd == 7 && opCount > 0) NotifySaveSmartFlow();
        } else if (nodeIdx >= 0 && m_nodeRects[nodeIdx].kind == NodeKind::StudyFrame) {
            int frameIdx = m_nodeRects[nodeIdx].index;
            NotifySelectFrame(frameIdx);
            menu.AppendMenu(MF_STRING, 20, en ? _T("Focus Study Frame") : _T("聚焦此视图"));
            menu.AppendMenu(MF_STRING, 21, en ? _T("View & Axis Properties...") : _T("视图与坐标轴属性..."));
            menu.AppendMenu(MF_STRING, 22, en ? _T("Toggle Fullscreen Frame [⤢]") : _T("单框全屏聚焦 [⤢]"));
            menu.AppendMenu(MF_STRING | (locked ? MF_GRAYED : 0), 23, en ? _T("Duplicate Study Frame") : _T("克隆此视图"));
            menu.AppendMenu(MF_STRING | (locked ? MF_GRAYED : 0), 24, en ? _T("Hide / Delete Study Frame") : _T("隐藏或删除视图"));
            menu.AppendMenu(MF_SEPARATOR, 0, _T(""));
            menu.AppendMenu(MF_STRING | ((locked || !hasHist) ? MF_GRAYED : 0), 12,
                            en ? _T("Undo/Redo History") : _T("撤销/重做历史"));
            UINT cmd = static_cast<UINT>(menu.TrackPopupMenu(
                TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_RIGHTBUTTON, scr.x, scr.y, this));
            if (cmd == 20) NotifySelectFrame(frameIdx);
            else if (cmd == 21) NotifyFrameProps(frameIdx);
            else if (cmd == 22) NotifyFrameQuickMax(frameIdx);
            else if (cmd == 23 && !locked) NotifyFrameClone(frameIdx);
            else if (cmd == 24 && !locked) NotifyFrameHideOrDel(frameIdx);
            else if (cmd == 12 && !locked) ShowUndoRedoHistoryMenu(clientPt);
        } else {
            const int opCount = m_pOps ? static_cast<int>(m_pOps->size()) : 0;
            menu.AppendMenu(MF_STRING | ((!locked && (m_bCanUndo || !m_undoHistory.empty())) ? 0 : MF_GRAYED), 4008, en ? _T("Undo") : _T("撤销"));
            menu.AppendMenu(MF_STRING | ((!locked && (m_bCanRedo || !m_redoHistory.empty())) ? 0 : MF_GRAYED), 4009, en ? _T("Redo") : _T("重做"));
            menu.AppendMenu(MF_STRING | ((locked || !hasHist) ? MF_GRAYED : 0), 12,
                            en ? _T("Undo/Redo History") : _T("撤销/重做历史"));
            menu.AppendMenu(MF_SEPARATOR, 0, _T(""));
            menu.AppendMenu(MF_STRING, 10, en ? _T("Expand All") : _T("全部展开"));
            menu.AppendMenu(MF_STRING, 11, en ? _T("Collapse All") : _T("全部折叠"));
            menu.AppendMenu(MF_STRING | ((!locked && opCount > 0) ? 0 : MF_GRAYED), 6, en ? _T("Clear All Operators") : _T("清空全部算子"));
            menu.AppendMenu(MF_STRING | (opCount == 0 ? MF_GRAYED : 0), 7, en ? _T("Save as SmartFlow...") : _T("保存为 SmartFlow..."));
            UINT cmd = static_cast<UINT>(menu.TrackPopupMenu(
                TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_RIGHTBUTTON, scr.x, scr.y, this));
            if (cmd == 10) ExpandAllBranches();
            else if (cmd == 11) CollapseAllBranches();
            else if (cmd == 12 && !locked) ShowUndoRedoHistoryMenu(clientPt);
            else if (cmd == 6 && !locked && opCount > 0) NotifyClearOps();
            else if (cmd == 7 && opCount > 0) NotifySaveSmartFlow();
            else if (cmd != 0) NotifyCommand(cmd);
        }
    }

    void OnPaintImpl() {
        CPaintDC dc(this);
        CRect rc;
        GetClientRect(&rc);
        const int W = rc.Width();
        const int H = rc.Height();
        if (W <= 0 || H <= 0) return;

        const bool dark = m_pViewState ? m_pViewState->dark_theme : m_bDarkTheme;
        const PanePalette& P = get_pane_palette(dark);
        const float dpiScale = get_dock_dpi_scale(m_hWnd);
        const int searchH = detail::dpi_scale_f(kSearchBarH, dpiScale);
        const int tbH = detail::dpi_scale_f(kToolbarH, dpiScale);
        const int bodyTop = searchH + tbH;

        HDC memHdc = m_memDC.Acquire(dc.GetSafeHdc(), W, H);
        if (!memHdc) return;

        {
            Gdiplus::Graphics g(memHdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

            Gdiplus::SolidBrush hdrBr(detail::gp_col(P.header));
            g.FillRectangle(&hdrBr, 0, 0, W, searchH);
            m_clearSearchRc = detail::calc_search_clear_rect(W, searchH, dpiScale);
            detail::draw_search_clear_btn(g, m_clearSearchRc, P, dark,
                                          !m_searchQuery.empty(), m_hoverClearSearch);

            Gdiplus::SolidBrush tbBr(detail::gp_col(P.toolbar));
            g.FillRectangle(&tbBr, 0, searchH, W, tbH);
            Gdiplus::Pen sepPen(detail::gp_col(P.gridline), 1.0f);
            g.DrawLine(&sepPen, 0, bodyTop - 1, W, bodyTop - 1);

            const bool en = m11::i18n::IsEnglish();
            const bool locked = IsDocLocked();
            const int opCount = m_pOps ? static_cast<int>(m_pOps->size()) : 0;
            UpdateToolbarLayout(W);

            const Gdiplus::Font& fTb = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei,
                ((W < detail::dpi_scale_f(300, dpiScale)) ? 7.8f : 8.8f) * dpiScale);
            Gdiplus::StringFormat sfC;
            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

            const int lblMinW = detail::dpi_scale_f(46, dpiScale);
            const int wideBtnW = detail::dpi_scale_f(64, dpiScale);
            for (int i = 0; i < static_cast<int>(m_tbBtns.size()); ++i) {
                const auto& b = m_tbBtns[i];
                const int btnW = b.rc.right - b.rc.left;
                const bool hov = (i == m_hoverTb) && b.enabled;
                Gdiplus::SolidBrush bFill(hov
                    ? detail::gp_col(P.hover)
                    : detail::gp_col(dark ? RGB(11, 43, 68) : RGB(248, 250, 253)));
                Gdiplus::Pen bPen(detail::gp_col(hov ? P.accent_blue : P.border), 1.0f);
                detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(b.rc.left),
                                          static_cast<Gdiplus::REAL>(b.rc.top),
                                          static_cast<Gdiplus::REAL>(btnW),
                                          static_cast<Gdiplus::REAL>(b.rc.bottom - b.rc.top),
                                          3.5f, &bFill, &bPen);
                const Gdiplus::Color fgCol = detail::gp_col(b.enabled ? P.text : P.text_dim, b.enabled ? 255 : 130);
                Gdiplus::SolidBrush tBr(fgCol);
                const Gdiplus::REAL btnCy = static_cast<Gdiplus::REAL>(b.rc.top + b.rc.bottom) * 0.5f;
                const Gdiplus::REAL btnH = static_cast<Gdiplus::REAL>(b.rc.bottom - b.rc.top);
                if (b.action == 11 && btnW >= lblMinW) {
                    g.DrawString(b.label, -1, &fTb,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(b.rc.left) + 1.0f,
                                                static_cast<Gdiplus::REAL>(b.rc.top),
                                                static_cast<Gdiplus::REAL>(btnW) - 2.0f,
                                                btnH),
                                 &sfC, &tBr);
                } else if (btnW >= lblMinW) {
                    const Gdiplus::REAL glyphCx = static_cast<Gdiplus::REAL>(b.rc.left) + ((btnW < wideBtnW) ? 8.5f : 10.0f) * dpiScale;
                    const Gdiplus::REAL textOff = ((btnW < wideBtnW) ? 13.0f : 14.5f) * dpiScale;
                    const Gdiplus::Color gCol = b.enabled
                        ? (b.action == 5 ? Gdiplus::Color(255, 248, 113, 113) : detail::gp_col(P.accent_blue))
                        : fgCol;
                    detail::draw_wf_toolbar_glyph(g, b.action, glyphCx, btnCy, gCol);
                    g.DrawString(b.label, -1, &fTb,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(b.rc.left) + textOff,
                                                static_cast<Gdiplus::REAL>(b.rc.top),
                                                static_cast<Gdiplus::REAL>(btnW) - textOff - 1.0f,
                                                btnH),
                                 &sfC, &tBr);
                } else {
                    detail::draw_wf_toolbar_glyph(g, b.action,
                                                  static_cast<Gdiplus::REAL>(b.rc.left) + btnW * 0.5f,
                                                  btnCy, fgCol);
                }
            }

            Gdiplus::SolidBrush bodyBr(detail::gp_col(P.bg));
            g.FillRectangle(&bodyBr, 0, bodyTop, W, (std::max)(0, H - bodyTop));
            g.SetClip(Gdiplus::Rect(0, bodyTop, W, (std::max)(0, H - bodyTop)));

            m_nodeRects.clear();
            const Gdiplus::Font& fBold = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, 9.5f * dpiScale, Gdiplus::FontStyleBold);
            const Gdiplus::Font& fReg = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, 9.5f * dpiScale, Gdiplus::FontStyleRegular);
            const Gdiplus::Font& fRegItalic = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, 9.5f * dpiScale, Gdiplus::FontStyleItalic);
            const Gdiplus::Font& fDim = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::SegoeUI, 8.8f * dpiScale, Gdiplus::FontStyleRegular);
            const Gdiplus::Font& fDimItalic = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::SegoeUI, 8.8f * dpiScale, Gdiplus::FontStyleItalic);
            Gdiplus::StringFormat sfL;
            sfL.SetAlignment(Gdiplus::StringAlignmentNear);
            sfL.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfL.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sfL.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

            Gdiplus::StringFormat sfR;
            sfR.SetAlignment(Gdiplus::StringAlignmentFar);
            sfR.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfR.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

            const int rowH = detail::dpi_scale_f(26, dpiScale);
            const int kGutterW = detail::dpi_scale_f(26, dpiScale);
            const int stepIndent = detail::dpi_scale_f(16, dpiScale);
            const int baseOffX = detail::dpi_scale_f(10, dpiScale);
            const int topPad = detail::dpi_scale_f(6, dpiScale);
            int y = bodyTop + topPad - m_scrollY;
            int totalH = topPad;
            int gutterStep = 1;

            const Gdiplus::Color stepNumCol = dark
                ? Gdiplus::Color(255, 132, 178, 206)
                : Gdiplus::Color(255, 86, 112, 138);
            const Gdiplus::Color treeCol = dark
                ? Gdiplus::Color(255, 92, 146, 178)
                : Gdiplus::Color(255, 138, 166, 192);
            Gdiplus::Pen treePen(treeCol, 1.1f);
            Gdiplus::SolidBrush stepBr(stepNumCol);
            auto drawGutterNum = [&](int rowY, int num) {
                wchar_t nb[16]{};
                std::swprintf(nb, 16, L"%d", num);
                g.DrawString(nb, -1, &fDim,
                             Gdiplus::RectF(2.0f, static_cast<Gdiplus::REAL>(rowY),
                                            static_cast<Gdiplus::REAL>(kGutterW - detail::dpi_scale_f(6, dpiScale)),
                                            static_cast<Gdiplus::REAL>(rowH)),
                             &sfR, &stepBr);
            };

            // Step 1: Root Studiable node
            wchar_t rootLbl[256]{};
            if (m_pGrid && !m_pGrid->empty()) {
                std::swprintf(rootLbl, 256, L"%ls (%d×%d)",
                              m_pGrid->name.empty() ? (en ? L"Studiable" : L"研究对象") : m_pGrid->name.c_str(),
                              m_pGrid->nx, m_pGrid->ny);
            } else {
                std::swprintf(rootLbl, 256, L"%ls", en ? L"No Studiable Loaded" : L"未加载研究对象");
            }
            {
                const int rootX = kGutterW + detail::dpi_scale_f(4, dpiScale);
                const int chevW = detail::dpi_scale_f(14, dpiScale);
                const int rootTxtOff = chevW + detail::dpi_scale_f(22, dpiScale);
                TreeNodeRect rn{NodeKind::OpsHeader, 0, {rootX, y, W - 4, y + rowH}, {}};
                const int rIdx = static_cast<int>(m_nodeRects.size());
                m_nodeRects.push_back(rn);
                if (rIdx == m_hoverNode) {
                    Gdiplus::SolidBrush hovBr(detail::gp_col(P.hover));
                    detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(rootX), static_cast<Gdiplus::REAL>(y + 1),
                                              static_cast<Gdiplus::REAL>((std::max)(20, W - rootX - 6)), static_cast<Gdiplus::REAL>(rowH - 2),
                                              4.0f, &hovBr, nullptr);
                }
                drawGutterNum(y, gutterStep++);
                Gdiplus::SolidBrush chevBr(detail::gp_col(P.text_dim));
                g.DrawString((m_opsExpanded || opCount == 0) ? L"▾" : L"▸", -1, &fDim,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(rootX), static_cast<Gdiplus::REAL>(y),
                                            static_cast<Gdiplus::REAL>(chevW), static_cast<Gdiplus::REAL>(rowH)),
                             &sfC, &chevBr);
                detail::draw_wf_tree_icon(g, 0, 0, 0, dark, false,
                                          static_cast<Gdiplus::REAL>(rootX + chevW),
                                          static_cast<Gdiplus::REAL>(y + (rowH - 18) / 2));
                Gdiplus::SolidBrush txtBr(detail::gp_col(P.text));
                g.DrawString(rootLbl, -1, &fBold,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(rootX + rootTxtOff), static_cast<Gdiplus::REAL>(y),
                                            static_cast<Gdiplus::REAL>((std::max)(24, W - rootX - rootTxtOff - 6)),
                                            static_cast<Gdiplus::REAL>(rowH)),
                             &sfL, &txtBr);
                y += rowH;
                totalH += rowH;
            }

            // Stepped Operator & Derived Surface Genealogy Chain
            int curDepth = 0;
            std::wstring activeDerivedName = rootLbl;
            if ((m_opsExpanded || !m_searchQuery.empty()) && m_pOps && opCount > 0) {
                int lastEnabledOp = -1;
                for (int i = 0; i < opCount; ++i) {
                    if ((*m_pOps)[i].enabled) lastEnabledOp = i;
                }
                for (int i = 0; i < opCount; ++i) {
                    const auto& op = (*m_pOps)[i];
                    const std::wstring opDispLbl = m11::i18n::WorkflowOpEn(op.op_id, op.label);
                    if (!m_searchQuery.empty() &&
                        !detail::contains_ci_w(op.label, m_searchQuery) &&
                        !detail::contains_ci_w(opDispLbl, m_searchQuery)) {
                        continue;
                    }
                    const int xLvl = kGutterW + baseOffX + curDepth * stepIndent;
                    const int stemX = xLvl + detail::dpi_scale_f(5, dpiScale);
                    const int closeSz = detail::dpi_scale_f(16, dpiScale);
                    const int rightMargin = detail::dpi_scale_f(8, dpiScale);
                    const int closeLeft = (std::max)(xLvl + detail::dpi_scale_f(84, dpiScale), W - rightMargin - closeSz);
                    RECT closeRc{closeLeft, y + (rowH - closeSz) / 2, closeLeft + closeSz, y + (rowH + closeSz) / 2};
                    const int chkSz = detail::dpi_scale_f(14, dpiScale);
                    const int chkLeft = stemX + detail::dpi_scale_f(8, dpiScale);
                    RECT toggleRc{chkLeft, y + (rowH - chkSz) / 2, chkLeft + chkSz, y + (rowH + chkSz) / 2};
                    TreeNodeRect on{NodeKind::OpItem, i, {chkLeft - 2, y, W - 6, y + rowH - 1}, closeRc, toggleRc};
                    int nIdx = static_cast<int>(m_nodeRects.size());
                    m_nodeRects.push_back(on);

                    const bool opEnabled = op.enabled;
                    const bool hov = (nIdx == m_hoverNode);
                    const bool sel = (i == m_selectedOp);
                    if (sel || hov) {
                        Gdiplus::SolidBrush rBr(detail::gp_col(sel ? P.selection : P.hover));
                        detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(chkLeft - 3), static_cast<Gdiplus::REAL>(y + 1),
                                                  static_cast<Gdiplus::REAL>((std::max)(24, W - chkLeft - 4)), static_cast<Gdiplus::REAL>(rowH - 2),
                                                  3.5f, &rBr, nullptr);
                    }

                    g.DrawLine(&treePen, stemX, y, stemX, y + rowH / 2);
                    g.DrawLine(&treePen, stemX, y + rowH / 2, chkLeft - 1, y + rowH / 2);

                    const bool hovToggle = !locked && hov && m_hoverOnToggle;
                    {
                        const Gdiplus::REAL tx = static_cast<Gdiplus::REAL>(toggleRc.left);
                        const Gdiplus::REAL ty = static_cast<Gdiplus::REAL>(toggleRc.top);
                        const Gdiplus::REAL tsz = static_cast<Gdiplus::REAL>(chkSz);
                        const Gdiplus::REAL ts = tsz / 14.0f;
                        if (opEnabled) {
                            Gdiplus::SolidBrush chkBg(hovToggle
                                ? Gdiplus::Color(225, 14, 165, 233)
                                : Gdiplus::Color(195, 16, 185, 129));
                            Gdiplus::Pen chkRim(hovToggle
                                ? Gdiplus::Color(255, 125, 211, 252)
                                : Gdiplus::Color(255, 52, 211, 153), 1.05f);
                            detail::draw_rounded_rect(g, tx, ty, tsz, tsz, 2.8f, &chkBg, &chkRim);
                            Gdiplus::Pen chkTick(Gdiplus::Color(255, 255, 255, 255), 1.6f * ts);
                            chkTick.SetStartCap(Gdiplus::LineCapRound);
                            chkTick.SetEndCap(Gdiplus::LineCapRound);
                            chkTick.SetLineJoin(Gdiplus::LineJoinRound);
                            Gdiplus::PointF tickPts[3] = {
                                {tx + 3.0f * ts, ty + 7.2f * ts},
                                {tx + 5.8f * ts, ty + 10.2f * ts},
                                {tx + 11.0f * ts, ty + 3.8f * ts}
                            };
                            g.DrawLines(&chkTick, tickPts, 3);
                        } else {
                            Gdiplus::SolidBrush chkBg(hovToggle
                                ? detail::gp_col(P.hover)
                                : detail::gp_col(dark ? RGB(22, 34, 48) : RGB(236, 241, 246)));
                            Gdiplus::Pen chkRim(hovToggle
                                ? detail::gp_col(P.accent_blue)
                                : Gdiplus::Color(255, 118, 134, 152), 1.0f);
                            detail::draw_rounded_rect(g, tx, ty, tsz, tsz, 2.8f, &chkBg, &chkRim);
                        }
                    }

                    wchar_t opTxt[192]{};
                    FormatOpDisplayText(i, op, opTxt, 192);
                    const int msBoxW = detail::dpi_scale_f(54, dpiScale);
                    const int msLeft = (std::max)(chkLeft + chkSz + detail::dpi_scale_f(46, dpiScale), closeLeft - 4 - msBoxW);
                    const int iconX = chkLeft + chkSz + detail::dpi_scale_f(4, dpiScale);
                    const int opTextX = iconX + detail::dpi_scale_f(22, dpiScale);
                    const int opTextMaxW = (std::max)(24, msLeft - 4 - opTextX);

                    detail::draw_wf_tree_icon(g, 1, detail::classify_op_icon(op.op_id), 0,
                                              dark, false, static_cast<Gdiplus::REAL>(iconX),
                                              static_cast<Gdiplus::REAL>(y + (rowH - 18) / 2));

                    const Gdiplus::Color slateGray = dark
                        ? Gdiplus::Color(255, 128, 146, 166)
                        : Gdiplus::Color(255, 116, 132, 150);
                    Gdiplus::SolidBrush txtBr(opEnabled ? detail::gp_col(P.text) : slateGray);
                    g.DrawString(opTxt, -1, opEnabled ? &fReg : &fRegItalic,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(opTextX), static_cast<Gdiplus::REAL>(y),
                                                static_cast<Gdiplus::REAL>(opTextMaxW), static_cast<Gdiplus::REAL>(rowH)),
                                 &sfL, &txtBr);

                    wchar_t msTxt[24]{};
                    std::swprintf(msTxt, 24, L"%.1fms", opEnabled ? op.cpp_ms : 0.0);
                    Gdiplus::SolidBrush msBr(opEnabled ? detail::gp_col(P.text_dim) : slateGray);
                    g.DrawString(msTxt, -1, opEnabled ? &fDim : &fDimItalic,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(msLeft), static_cast<Gdiplus::REAL>(y),
                                                static_cast<Gdiplus::REAL>(msBoxW), static_cast<Gdiplus::REAL>(rowH)),
                                 &sfR, &msBr);

                    const bool hovClose = !locked && hov && m_hoverOnClose;
                    Gdiplus::SolidBrush xPill(hovClose
                        ? Gdiplus::Color(255, 220, 38, 38)
                        : detail::gp_col(dark ? RGB(26, 62, 86) : RGB(214, 226, 238), locked ? 110 : 255));
                    detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(closeRc.left),
                                              static_cast<Gdiplus::REAL>(closeRc.top),
                                              static_cast<Gdiplus::REAL>(closeSz),
                                              static_cast<Gdiplus::REAL>(closeSz),
                                              3.0f, &xPill, nullptr);
                    Gdiplus::SolidBrush xTxt(hovClose
                        ? Gdiplus::Color(255, 255, 255, 255)
                        : detail::gp_col(locked ? P.text_dim : P.text, locked ? 130 : 255));
                    g.DrawString(L"×", -1, &fBold,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(closeRc.left),
                                                static_cast<Gdiplus::REAL>(closeRc.top - 1),
                                                static_cast<Gdiplus::REAL>(closeSz),
                                                static_cast<Gdiplus::REAL>(closeSz)),
                                 &sfC, &xTxt);

                    y += rowH;
                    totalH += rowH;

                    if (opEnabled) {
                        activeDerivedName = opDispLbl;
                        if (opCount <= 2 || i == lastEnabledOp) {
                            const int derStemX = iconX + detail::dpi_scale_f(8, dpiScale);
                            curDepth = (std::min)(curDepth + 1, 3);
                            const int derX = kGutterW + baseOffX + curDepth * stepIndent;
                            const int derChevW = detail::dpi_scale_f(12, dpiScale);
                            const int derIconOff = detail::dpi_scale_f(14, dpiScale);
                            const int derTxtOff = derIconOff + detail::dpi_scale_f(22, dpiScale);
                            drawGutterNum(y, gutterStep++);
                            g.DrawLine(&treePen, derStemX, y, derStemX, y + rowH / 2);
                            g.DrawLine(&treePen, derStemX, y + rowH / 2, derX + 2, y + rowH / 2);

                            Gdiplus::SolidBrush chevBr(detail::gp_col(P.text_dim));
                            g.DrawString(L"▾", -1, &fDim,
                                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(derX + 2), static_cast<Gdiplus::REAL>(y),
                                                        static_cast<Gdiplus::REAL>(derChevW), static_cast<Gdiplus::REAL>(rowH)),
                                         &sfC, &chevBr);
                            detail::draw_wf_tree_icon(g, 0, 0, 0, dark, false,
                                                      static_cast<Gdiplus::REAL>(derX + derIconOff),
                                                      static_cast<Gdiplus::REAL>(y + (rowH - 18) / 2));
                            const std::wstring derLbl = (i == lastEnabledOp && !en)
                                ? (L"已处理表面: " + opDispLbl)
                                : ((i == lastEnabledOp && en) ? (L"Derived: " + opDispLbl) : opDispLbl);
                            Gdiplus::SolidBrush derBr(detail::gp_col(P.text));
                            g.DrawString(derLbl.c_str(), -1, &fReg,
                                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(derX + derTxtOff), static_cast<Gdiplus::REAL>(y),
                                                        static_cast<Gdiplus::REAL>((std::max)(24, W - derX - derTxtOff - 6)),
                                                        static_cast<Gdiplus::REAL>(rowH)),
                                         &sfL, &derBr);
                            y += rowH;
                            totalH += rowH;
                        }
                    }
                }
            }

            const int secGap = detail::dpi_scale_f(4, dpiScale);
            y += secGap;
            totalH += secGap;

            // Study Frames Branch hanging off active surface
            {
                const int frameCount = m_pViewState ? static_cast<int>(m_pViewState->frames.size()) : 0;
                const int baseStudyX = kGutterW + baseOffX + curDepth * stepIndent;
                wchar_t stHdr[64]{};
                std::swprintf(stHdr, 64, L"%ls %ls (%d)",
                              m_studiesExpanded ? L"▾" : L"▸",
                              en ? L"Study Frames" : L"分析研究视图",
                              frameCount);
                TreeNodeRect sn{NodeKind::StudiesHeader, 0, {baseStudyX, y, W - 6, y + rowH}, {}};
                int sIdx = static_cast<int>(m_nodeRects.size());
                m_nodeRects.push_back(sn);
                if (sIdx == m_hoverNode) {
                    Gdiplus::SolidBrush hovBr(detail::gp_col(P.hover));
                    detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(baseStudyX), static_cast<Gdiplus::REAL>(y + 1),
                                              static_cast<Gdiplus::REAL>((std::max)(20, W - baseStudyX - 8)), static_cast<Gdiplus::REAL>(rowH - 2),
                                              3.5f, &hovBr, nullptr);
                }
                Gdiplus::SolidBrush hdrTxt(detail::gp_col(P.accent_blue));
                g.DrawString(stHdr, -1, &fBold,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(baseStudyX + 4), static_cast<Gdiplus::REAL>(y),
                                            static_cast<Gdiplus::REAL>((std::max)(24, W - baseStudyX - 10)), static_cast<Gdiplus::REAL>(rowH)),
                             &sfL, &hdrTxt);
                y += rowH;
                totalH += rowH;

                if (m_studiesExpanded || !m_searchQuery.empty()) {
                    const int activeFrame = m_pViewState ? m_pViewState->active_frame_idx : 0;
                    std::vector<int> visFrames;
                    visFrames.reserve(static_cast<size_t>(frameCount));
                    for (int fi = 0; fi < frameCount; ++fi) {
                        const auto& f = m_pViewState->frames[fi];
                        const wchar_t* title = !f.custom_title.empty()
                            ? f.custom_title.c_str()
                            : m11::i18n::StudyFrameTitle(f.kind, f.study_submode, en);
                        wchar_t line[192]{};
                        std::swprintf(line, 192, L"[%d] %ls%ls", f.badge_num, title,
                                      f.visible ? L"" : (en ? L" (Hidden)" : L" (隐藏)"));
                        if (m_searchQuery.empty() || detail::contains_ci_w(line, m_searchQuery)) {
                            visFrames.push_back(fi);
                        }
                    }

                    if (visFrames.empty()) {
                        Gdiplus::SolidBrush dimBr(detail::gp_col(P.text_dim));
                        g.DrawString(en ? L"(No study frames)" : L"(暂无分析研究视图)", -1, &fReg,
                                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(baseStudyX + detail::dpi_scale_f(18, dpiScale)),
                                                    static_cast<Gdiplus::REAL>(y),
                                                    static_cast<Gdiplus::REAL>((std::max)(24, W - baseStudyX - detail::dpi_scale_f(24, dpiScale))),
                                                    static_cast<Gdiplus::REAL>(rowH)),
                                     &sfL, &dimBr);
                        y += rowH;
                        totalH += rowH;
                    }
                    const int stStemX = baseStudyX + detail::dpi_scale_f(8, dpiScale);
                    const int stRowX = stStemX + detail::dpi_scale_f(10, dpiScale);
                    const int stTxtOff = detail::dpi_scale_f(23, dpiScale);
                    for (size_t vi = 0; vi < visFrames.size(); ++vi) {
                        const int fi = visFrames[vi];
                        const bool isLast = (vi + 1 == visFrames.size());
                        const auto& f = m_pViewState->frames[fi];
                        const wchar_t* title = !f.custom_title.empty()
                            ? f.custom_title.c_str()
                            : m11::i18n::StudyFrameTitle(f.kind, f.study_submode, en);
                        wchar_t line[192]{};
                        std::swprintf(line, 192, L"[%d] %ls%ls", f.badge_num, title,
                                      f.visible ? L"" : (en ? L" (Hidden)" : L" (隐藏)"));

                        TreeNodeRect fn{NodeKind::StudyFrame, fi, {stRowX - 2, y, W - 6, y + rowH - 1}, {}};
                        int fIdx = static_cast<int>(m_nodeRects.size());
                        m_nodeRects.push_back(fn);

                        const bool active = (fi == activeFrame);
                        const bool hov = (fIdx == m_hoverNode);
                        if (active) {
                            Gdiplus::SolidBrush actBr(detail::gp_col(dark ? RGB(16, 74, 114) : RGB(205, 228, 247)));
                            detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(stRowX - 2), static_cast<Gdiplus::REAL>(y + 1),
                                                      static_cast<Gdiplus::REAL>((std::max)(24, W - stRowX - 5)), static_cast<Gdiplus::REAL>(rowH - 2),
                                                      3.5f, &actBr, nullptr);
                            Gdiplus::SolidBrush barBr(detail::gp_col(dark ? RGB(34, 211, 238) : RGB(2, 132, 199)));
                            g.FillRectangle(&barBr, static_cast<Gdiplus::REAL>(stRowX - 2), static_cast<Gdiplus::REAL>(y + 2),
                                            3.0f, static_cast<Gdiplus::REAL>(rowH - 4));
                        } else if (hov) {
                            Gdiplus::SolidBrush hovBr(detail::gp_col(P.hover));
                            detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(stRowX - 2), static_cast<Gdiplus::REAL>(y + 1),
                                                      static_cast<Gdiplus::REAL>((std::max)(24, W - stRowX - 5)), static_cast<Gdiplus::REAL>(rowH - 2),
                                                      3.5f, &hovBr, nullptr);
                        }

                        g.DrawLine(&treePen, stStemX, y, stStemX, isLast ? (y + rowH / 2) : (y + rowH));
                        g.DrawLine(&treePen, stStemX, y + rowH / 2, stRowX - 1, y + rowH / 2);

                        detail::draw_wf_tree_icon(g, 2, f.kind, f.study_submode, dark, active,
                                                  static_cast<Gdiplus::REAL>(stRowX + 3),
                                                  static_cast<Gdiplus::REAL>(y + (rowH - 16) / 2));

                        Gdiplus::SolidBrush txtBr(active
                            ? (dark ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 11, 51, 92))
                            : detail::gp_col(f.visible ? P.text : P.text_dim));
                        g.DrawString(line, -1, active ? &fBold : &fReg,
                                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(stRowX + stTxtOff), static_cast<Gdiplus::REAL>(y),
                                                    static_cast<Gdiplus::REAL>((std::max)(24, W - stRowX - stTxtOff - 6)),
                                                    static_cast<Gdiplus::REAL>(rowH)),
                                     &sfL, &txtBr);
                        y += rowH;
                        totalH += rowH;
                    }
                }
            }

            m_totalBodyH = totalH + detail::dpi_scale_f(8, dpiScale);
        }

        ::BitBlt(dc.GetSafeHdc(), 0, 0, W, H, memHdc, 0, 0, SRCCOPY);
    }

    const mt::StudiableGrid* m_pGrid = nullptr;
    const std::vector<mt::OpRecord>* m_pOps = nullptr;
    const m11::CanvasViewState* m_pViewState = nullptr;
    CWnd* m_pNotifyTarget = nullptr;
    bool m_bDarkTheme = true;
    bool m_bCanUndo = false;
    bool m_bCanRedo = false;
    bool m_opsExpanded = true;
    bool m_studiesExpanded = true;
    bool m_bTrackingLeave = false;
    int m_scrollY = 0;
    int m_totalBodyH = 0;
    int m_hoverTb = -1;
    int m_hoverNode = -1;
    bool m_hoverOnClose = false;
    bool m_hoverOnToggle = false;
    bool m_hoverClearSearch = false;
    int m_selectedOp = -1;
    RECT m_clearSearchRc{};

    std::wstring m_searchQuery;
    std::vector<std::wstring> m_undoHistory;
    std::vector<std::wstring> m_redoHistory;
    std::vector<ToolbarBtn> m_tbBtns;
    std::vector<TreeNodeRect> m_nodeRects;

    CEdit m_wndSearch;
    CFont m_font;
    CBrush m_brushEdit;
    detail::DockPersistentMemDC m_memDC;
};

// ============================================================================
// 4. CM11PortableGridCtrl + CM11ResultsPane (Right Bottom, ID_PANE_RESULTS = 5104)
// ============================================================================

struct PortableResultRow {
    bool is_group = false;
    int category = 0;       // 0:ISO 25178, 1:ISO 4287, 2:Spatial, 3:CustomUserVars
    int param_idx = -1;     // 0..40 for ISO, 1000+k for custom vars
    int tol_state = 0;      // 0:none, 1:pass, -1:fail
    std::wstring group_caption;
    std::wstring symbol;
    std::wstring value_str;
    std::wstring unit_str;
    std::wstring name_str;  // pure name or custom formula description
    std::wstring tol_range_str;
};

class CM11PortableGridCtrl : public CWnd {
public:
    std::function<void(int)> on_row_dblclk;
    std::function<void(const PortableResultRow*)> on_row_copy_dblclk;
    std::function<void(CPoint, const PortableResultRow*)> on_row_rclick;

    CM11PortableGridCtrl() = default;
    ~CM11PortableGridCtrl() override = default;

    BOOL CreateGridCtrl(CWnd* pParent, UINT nID, const CRect& rc) {
        LPCTSTR cls = AfxRegisterWndClass(
            CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW,
            ::LoadCursor(nullptr, IDC_ARROW),
            nullptr,
            nullptr);
        return CWnd::Create(cls, _T("M11PortableResultsGrid"),
                            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                            rc, pParent, nID);
    }

    void SetDarkTheme(bool dark) {
        m_bDarkTheme = dark;
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    void RefreshLanguage() {
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    void SetSampleName(const std::wstring& name) {
        m_sampleName = name;
    }

    void SetData(const std::vector<PortableResultRow>& allRows, bool scrollToCustomVars = false) {
        m_allRows = allRows;
        RebuildVisibleRows();
        if (scrollToCustomVars) {
            EnsureCustomVarsVisible();
        } else {
            ClampScroll();
            if (::IsWindow(m_hWnd)) Invalidate(FALSE);
        }
    }

    void ExpandGroupOnModeSwitch(int catToExpand) {
        if (catToExpand >= 0 && catToExpand < 4) {
            m_groupCollapsed[catToExpand] = false;
        }
        m_scrollY = 0;
    }

    void ResetScroll() {
        m_scrollY = 0;
    }

    void SetScrollY(int sy) {
        m_scrollY = sy;
        ClampScroll();
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    int GetScrollY() const { return m_scrollY; }

    void EnsureCustomVarsVisible() {
        m_groupCollapsed[3] = false;
        RebuildVisibleRows();
        int targetVisIdx = -1;
        for (int i = static_cast<int>(m_visRows.size()) - 1; i >= 0; --i) {
            const auto& r = m_allRows[m_visRows[i].all_idx];
            if (!r.is_group && r.param_idx >= 1000) {
                targetVisIdx = i;
                break;
            }
        }
        if (targetVisIdx >= 0 && ::IsWindow(m_hWnd)) {
            CRect rc;
            GetClientRect(&rc);
            const int bodyH = (std::max)(1, rc.Height() - ColHdrH());
            const int rowTop = m_visRows[targetVisIdx].y_off;
            const int rowBot = rowTop + m_visRows[targetVisIdx].h;
            if (rowBot > m_scrollY + bodyH) {
                m_scrollY = rowBot - bodyH + 4;
            } else if (rowTop < m_scrollY) {
                m_scrollY = rowTop;
            }
            ClampScroll();
            Invalidate(FALSE);
        }
    }

    const PortableResultRow* GetSelectedRow() const {
        if (m_selectedParamIdx < 0) return nullptr;
        for (const auto& r : m_allRows) {
            if (!r.is_group && r.param_idx == m_selectedParamIdx) return &r;
        }
        return nullptr;
    }

    int GetHoverVisIdx() const { return m_hoverVisIdx; }

    std::vector<const PortableResultRow*> GetVisibleDataRows() const {
        std::vector<const PortableResultRow*> rows;
        rows.reserve(m_visRows.size());
        for (const auto& ve : m_visRows) {
            if (ve.all_idx < m_allRows.size()) {
                const auto& r = m_allRows[ve.all_idx];
                if (!r.is_group) rows.push_back(&r);
            }
        }
        return rows;
    }

    bool GetVisRowRect(int visIdx, RECT& outRc) const {
        if (!::IsWindow(m_hWnd) || visIdx < 0 || visIdx >= static_cast<int>(m_visRows.size())) {
            return false;
        }
        CRect rc;
        GetClientRect(&rc);
        const int colHdrH = ColHdrH();
        if (rc.Width() <= 0 || rc.Height() <= colHdrH) return false;
        const auto& ve = m_visRows[static_cast<size_t>(visIdx)];
        const int top = (std::max)(colHdrH, colHdrH + ve.y_off - m_scrollY);
        const int bot = (std::min)(static_cast<int>(rc.Height()), colHdrH + ve.y_off + ve.h - m_scrollY);
        if (bot <= top) return false;
        outRc = {0, top, rc.Width(), bot};
        return true;
    }

protected:
    static constexpr int kColHdrH = 28;
    static constexpr int kGroupH  = 28;
    static constexpr int kRowH    = 26;

    int ColHdrH() const noexcept { return detail::dpi_scale(kColHdrH, m_hWnd); }
    int GroupH() const noexcept { return detail::dpi_scale(kGroupH, m_hWnd); }
    int RowH() const noexcept { return detail::dpi_scale(kRowH, m_hWnd); }

    struct VisEntry {
        size_t all_idx = 0;
        int y_off = 0;
        int h = 0;
    };

    void RebuildVisibleRows() {
        m_visRows.clear();
        const int groupH = GroupH();
        const int rowH = RowH();
        m_lastRowDpiH = rowH;
        int y = 0;
        for (size_t i = 0; i < m_allRows.size(); ++i) {
            const auto& r = m_allRows[i];
            const int cat = (std::clamp)(r.category, 0, 11);
            if (r.is_group) {
                m_visRows.push_back({i, y, groupH});
                y += groupH;
            } else if (!m_groupCollapsed[cat]) {
                m_visRows.push_back({i, y, rowH});
                y += rowH;
            }
        }
        m_totalH = y;
    }

    void ClampScroll() {
        if (!::IsWindow(m_hWnd)) return;
        CRect rc;
        GetClientRect(&rc);
        const int bodyH = (std::max)(1, rc.Height() - ColHdrH());
        const int maxScroll = (std::max)(0, m_totalH - bodyH);
        m_scrollY = (std::clamp)(m_scrollY, 0, maxScroll);
    }

    void InvalidateHoverDiff(int oldVisIdx, int newVisIdx) {
        if (!::IsWindow(m_hWnd)) return;
        RECT rcRow{};
        if (GetVisRowRect(oldVisIdx, rcRow)) InvalidateRect(&rcRow, FALSE);
        if (GetVisRowRect(newVisIdx, rcRow)) InvalidateRect(&rcRow, FALSE);
    }

    int HitTestVisRow(CPoint pt) const {
        const int colHdrH = ColHdrH();
        if (pt.y < colHdrH) return -1;
        const int vy = pt.y - colHdrH + m_scrollY;
        for (int i = 0; i < static_cast<int>(m_visRows.size()); ++i) {
            const auto& v = m_visRows[i];
            if (vy >= v.y_off && vy < v.y_off + v.h) return i;
        }
        return -1;
    }

    LRESULT WindowProc(UINT msg, WPARAM wParam, LPARAM lParam) override {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            OnPaintImpl();
            return 0;
        case WM_SIZE:
            if (m_lastRowDpiH != RowH()) RebuildVisibleRows();
            ClampScroll();
            Invalidate(FALSE);
            return 0;
        case 0x02E3: // WM_DPICHANGED_AFTERPARENT
            RebuildVisibleRows();
            ClampScroll();
            Invalidate(FALSE);
            return 0;
        case WM_DESTROY:
            m_memDC.ReleaseDockCache(true);
            break;
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            const int step = (delta > 0) ? -detail::dpi_scale(48, m_hWnd) : detail::dpi_scale(48, m_hWnd);
            m_scrollY += step;
            ClampScroll();
            Invalidate(FALSE);
            return 0;
        }
        case WM_MOUSEMOVE: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (!m_bTrackingLeave) {
                TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, m_hWnd, 0};
                ::TrackMouseEvent(&tme);
                m_bTrackingLeave = true;
            }
            if (m_draggingThumb) {
                CRect rc;
                GetClientRect(&rc);
                const int bodyH = (std::max)(1, rc.Height() - ColHdrH());
                const int maxScroll = (std::max)(0, m_totalH - bodyH);
                if (maxScroll > 0 && bodyH > 20) {
                    const int dy = pt.y - m_dragStartY;
                    m_scrollY = m_dragStartScroll + ::MulDiv(dy, m_totalH, bodyH);
                    ClampScroll();
                    Invalidate(FALSE);
                }
                return 0;
            }
            int hov = HitTestVisRow(pt);
            if (hov != m_hoverVisIdx) {
                const int oldHov = m_hoverVisIdx;
                m_hoverVisIdx = hov;
                InvalidateHoverDiff(oldHov, hov);
            }
            return 0;
        }
        case WM_MOUSELEAVE:
            m_bTrackingLeave = false;
            if (m_hoverVisIdx != -1) {
                const int oldHov = m_hoverVisIdx;
                m_hoverVisIdx = -1;
                InvalidateHoverDiff(oldHov, -1);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            SetFocus();
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            CRect rc;
            GetClientRect(&rc);
            const int colHdrH = ColHdrH();
            const int bodyH = (std::max)(1, rc.Height() - colHdrH);
            if (m_totalH > bodyH && pt.x >= rc.Width() - detail::dpi_scale(10, m_hWnd) && pt.y >= colHdrH) {
                m_draggingThumb = true;
                m_dragStartY = pt.y;
                m_dragStartScroll = m_scrollY;
                SetCapture();
                return 0;
            }
            int visIdx = HitTestVisRow(pt);
            if (visIdx >= 0) {
                const auto& r = m_allRows[m_visRows[visIdx].all_idx];
                if (r.is_group) {
                    const int cat = (std::clamp)(r.category, 0, 11);
                    m_groupCollapsed[cat] = !m_groupCollapsed[cat];
                    RebuildVisibleRows();
                    ClampScroll();
                    Invalidate(FALSE);
                } else {
                    m_selectedParamIdx = r.param_idx;
                    Invalidate(FALSE);
                }
            }
            return 0;
        }
        case WM_LBUTTONUP:
            if (m_draggingThumb) {
                m_draggingThumb = false;
                ::ReleaseCapture();
            }
            return 0;
        case WM_LBUTTONDBLCLK: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            int visIdx = HitTestVisRow(pt);
            if (visIdx >= 0) {
                const auto& r = m_allRows[m_visRows[visIdx].all_idx];
                if (r.is_group) {
                    const int cat = (std::clamp)(r.category, 0, 11);
                    m_groupCollapsed[cat] = !m_groupCollapsed[cat];
                    RebuildVisibleRows();
                    ClampScroll();
                    Invalidate(FALSE);
                } else {
                    m_selectedParamIdx = r.param_idx;
                    Invalidate(FALSE);
                    if (on_row_copy_dblclk) {
                        on_row_copy_dblclk(&r);
                    } else if (on_row_dblclk) {
                        on_row_dblclk(r.param_idx);
                    }
                }
            }
            return 0;
        }
        case WM_RBUTTONUP: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            int visIdx = HitTestVisRow(pt);
            const PortableResultRow* pHitRow = nullptr;
            if (visIdx >= 0) {
                pHitRow = &m_allRows[m_visRows[visIdx].all_idx];
                if (!pHitRow->is_group) {
                    m_selectedParamIdx = pHitRow->param_idx;
                    Invalidate(FALSE);
                }
            } else {
                pHitRow = GetSelectedRow();
            }
            CPoint scr = pt;
            ClientToScreen(&scr);
            if (on_row_rclick) on_row_rclick(scr, pHitRow);
            return 0;
        }
        case WM_CONTEXTMENU: {
            CPoint scr(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            const PortableResultRow* pHitRow = nullptr;
            if (scr.x == -1 && scr.y == -1) {
                pHitRow = GetSelectedRow();
                CRect rc;
                GetClientRect(&rc);
                CPoint pt(rc.Width() / 2, ColHdrH() + 12);
                if (pHitRow) {
                    for (int vi = 0; vi < static_cast<int>(m_visRows.size()); ++vi) {
                        if (!m_allRows[m_visRows[vi].all_idx].is_group &&
                            m_allRows[m_visRows[vi].all_idx].param_idx == pHitRow->param_idx) {
                            RECT rr{};
                            if (GetVisRowRect(vi, rr)) pt.y = (rr.top + rr.bottom) / 2;
                            break;
                        }
                    }
                }
                scr = pt;
                ClientToScreen(&scr);
            } else {
                CPoint pt = scr;
                ScreenToClient(&pt);
                int visIdx = HitTestVisRow(pt);
                if (visIdx >= 0) {
                    pHitRow = &m_allRows[m_visRows[visIdx].all_idx];
                } else {
                    pHitRow = GetSelectedRow();
                }
            }
            if (on_row_rclick) on_row_rclick(scr, pHitRow);
            return 0;
        }
        default:
            break;
        }
        return CWnd::WindowProc(msg, wParam, lParam);
    }

    void OnPaintImpl() {
        CPaintDC dc(this);
        CRect rc;
        GetClientRect(&rc);
        const int W = rc.Width();
        const int H = rc.Height();
        if (W <= 0 || H <= 0) return;

        const PanePalette& P = get_pane_palette(m_bDarkTheme);
        const float dpiScale = get_dock_dpi_scale(m_hWnd);
        const int colHdrH = detail::dpi_scale_f(kColHdrH, dpiScale);
        const int curRowH = detail::dpi_scale_f(kRowH, dpiScale);
        if (m_lastRowDpiH != curRowH) {
            RebuildVisibleRows();
            ClampScroll();
        }
        HDC memHdc = m_memDC.Acquire(dc.GetSafeHdc(), W, H);
        if (!memHdc) return;

        {
            Gdiplus::Graphics g(memHdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

            Gdiplus::SolidBrush bgBr(detail::gp_col(P.bg));
            g.FillRectangle(&bgBr, 0, 0, W, H);

            const int bodyH = (std::max)(0, H - colHdrH);
            const bool hasScroll = (m_totalH > bodyH);
            const int sbW = detail::dpi_scale_f(7, dpiScale);
            const int contentW = hasScroll ? (std::max)(120, W - sbW - 1) : W;

            const Gdiplus::Font& fHdr = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, 9.5f * dpiScale, Gdiplus::FontStyleBold);
            const Gdiplus::Font& fGrp = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, 9.5f * dpiScale, Gdiplus::FontStyleBold);
            const Gdiplus::Font& fSym = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, 9.5f * dpiScale, Gdiplus::FontStyleBold);
            const Gdiplus::Font& fVal = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::SegoeUI, 9.5f * dpiScale, Gdiplus::FontStyleRegular);
            const Gdiplus::Font& fTxt = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, 9.5f * dpiScale, Gdiplus::FontStyleRegular);
            const Gdiplus::Font& fBadge = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, 8.0f * dpiScale, Gdiplus::FontStyleBold);

            Gdiplus::StringFormat sfL, sfR, sfC, sfBadge, sfUnit;
            sfL.SetAlignment(Gdiplus::StringAlignmentNear);
            sfL.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfL.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sfL.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            sfR.SetAlignment(Gdiplus::StringAlignmentFar);
            sfR.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfR.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfBadge.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfBadge.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfBadge.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            sfBadge.SetTrimming(Gdiplus::StringTrimmingNone);
            sfUnit.SetAlignment(Gdiplus::StringAlignmentNear);
            sfUnit.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfUnit.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            sfUnit.SetTrimming(Gdiplus::StringTrimmingNone);

            // Measure DPI-scaled strings so "Smc_mr2" and "µm³/µm²" never clip at 100%-200% DPI.
            auto measureW = [&](const wchar_t* s, const Gdiplus::Font& f, const Gdiplus::StringFormat& sf) -> int {
                Gdiplus::RectF box;
                Gdiplus::PointF origin(0.0f, 0.0f);
                g.MeasureString(s, -1, &f, origin, &sf, &box);
                return static_cast<int>(std::ceil(box.Width));
            };
            const bool en = m11::i18n::IsEnglish();
            const int needSymW  = (std::max)(measureW(L"Smc_mr2", fSym, sfL), measureW(L"U_StepRatio", fSym, sfL)) + detail::dpi_scale_f(14, dpiScale);
            const int needUnitW = (std::max)(measureW(L"µm³/µm²", fTxt, sfUnit), measureW(en ? L"Unit" : L"单位", fHdr, sfUnit)) + detail::dpi_scale_f(10, dpiScale);
            const int needValW  = measureW(L"-99999.99", fVal, sfR) + detail::dpi_scale_f(14, dpiScale);

            int c0W = (std::clamp)((std::max)(contentW * 22 / 100, needSymW), detail::dpi_scale_f(68, dpiScale), (std::max)(detail::dpi_scale_f(116, dpiScale), contentW * 28 / 100));
            int c1W = (std::clamp)((std::max)(contentW * 21 / 100, needValW), detail::dpi_scale_f(72, dpiScale), (std::max)(detail::dpi_scale_f(112, dpiScale), contentW * 26 / 100));
            int c2W = (std::clamp)((std::max)(contentW * 16 / 100, needUnitW), detail::dpi_scale_f(58, dpiScale), (std::max)(detail::dpi_scale_f(104, dpiScale), contentW * 22 / 100));
            const int minC3W = (std::min)(detail::dpi_scale_f(110, dpiScale), contentW / 3);
            if (c0W + c1W + c2W > contentW - minC3W) {
                const int avail = (std::max)(90, contentW - minC3W);
                const int sum = (std::max)(1, c0W + c1W + c2W);
                c0W = avail * c0W / sum;
                c1W = avail * c1W / sum;
                c2W = avail - c0W - c1W;
            }
            const int c0X = 0;
            const int c1X = c0X + c0W;
            const int c2X = c1X + c1W;
            const int c3X = c2X + c2W;
            const int c3W = (std::max)(40, contentW - c3X);

            Gdiplus::Pen gridPen(detail::gp_col(P.gridline), 1.0f);

            // Body Clip (strictly below column header bar)
            g.SetClip(Gdiplus::Rect(0, colHdrH, W, bodyH));

            if (m_visRows.empty()) {
                Gdiplus::SolidBrush emptyBr(detail::gp_col(P.text_dim));
                g.DrawString(en ? L"No matching parameters" : L"无匹配参数", -1, &fTxt,
                             Gdiplus::RectF(0.0f, static_cast<Gdiplus::REAL>(colHdrH + detail::dpi_scale_f(16, dpiScale)),
                                            static_cast<Gdiplus::REAL>(W), 28.0f * dpiScale),
                             &sfC, &emptyBr);
            } else {
                const Gdiplus::Color symCol = m_bDarkTheme ? Gdiplus::Color(255, 112, 208, 255) : Gdiplus::Color(255, 11, 51, 92);
                const Gdiplus::Color grpTxtCol = m_bDarkTheme ? Gdiplus::Color(255, 178, 224, 250) : Gdiplus::Color(255, 11, 51, 92);
                const Gdiplus::Color passTxt = m_bDarkTheme ? Gdiplus::Color(255, 74, 222, 128) : Gdiplus::Color(255, 22, 163, 74);
                const Gdiplus::Color failTxt = m_bDarkTheme ? Gdiplus::Color(255, 248, 113, 113) : Gdiplus::Color(255, 220, 38, 38);

                int zebra = 0;
                for (int vi = 0; vi < static_cast<int>(m_visRows.size()); ++vi) {
                    const auto& ve = m_visRows[vi];
                    const auto& r = m_allRows[ve.all_idx];
                    const int ry = colHdrH + ve.y_off - m_scrollY;
                    if (r.is_group) {
                        zebra = 0;
                    } else {
                        ++zebra;
                    }
                    if (ry + ve.h <= colHdrH || ry >= H) continue;

                    if (r.is_group) {
                        const int cat = (std::clamp)(r.category, 0, 11);
                        const bool hov = (vi == m_hoverVisIdx);
                        Gdiplus::SolidBrush gBg(detail::gp_col(hov ? P.hover : P.toolbar));
                        g.FillRectangle(&gBg, 0, ry, contentW, ve.h);
                        g.DrawLine(&gridPen, 0, ry + ve.h - 1, contentW, ry + ve.h - 1);

                        // Chevron glyph
                        Gdiplus::Pen chevPen(grpTxtCol, 1.4f * dpiScale);
                        chevPen.SetStartCap(Gdiplus::LineCapRound);
                        chevPen.SetEndCap(Gdiplus::LineCapRound);
                        const Gdiplus::REAL cx = 11.0f * dpiScale;
                        const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(ry) + ve.h * 0.5f;
                        if (m_groupCollapsed[cat]) {
                            Gdiplus::PointF pts[3] = {
                                {cx - 2.0f * dpiScale, cy - 3.5f * dpiScale},
                                {cx + 2.5f * dpiScale, cy},
                                {cx - 2.0f * dpiScale, cy + 3.5f * dpiScale}
                            };
                            g.DrawLines(&chevPen, pts, 3);
                        } else {
                            Gdiplus::PointF pts[3] = {
                                {cx - 3.5f * dpiScale, cy - 2.0f * dpiScale},
                                {cx, cy + 2.5f * dpiScale},
                                {cx + 3.5f * dpiScale, cy - 2.0f * dpiScale}
                            };
                            g.DrawLines(&chevPen, pts, 3);
                        }

                        Gdiplus::SolidBrush gTxtBr(grpTxtCol);
                        const std::wstring dispGroup = (!m_sampleName.empty() && r.category <= 2)
                            ? (m_sampleName + L"  \x203A  " + r.group_caption)
                            : r.group_caption;
                        const Gdiplus::REAL grpTxtX = 21.0f * dpiScale;
                        g.DrawString(dispGroup.c_str(), -1, &fGrp,
                                     Gdiplus::RectF(grpTxtX, static_cast<Gdiplus::REAL>(ry),
                                                    static_cast<Gdiplus::REAL>(contentW) - grpTxtX - 5.0f,
                                                    static_cast<Gdiplus::REAL>(ve.h - 1)),
                                     &sfL, &gTxtBr);
                    } else {
                        const bool sel = (r.param_idx >= 0 && r.param_idx == m_selectedParamIdx);
                        const bool hov = (vi == m_hoverVisIdx);
                        COLORREF rowBg = (zebra % 2 == 0) ? P.alt_row : P.bg;
                        if (r.tol_state > 0) {
                            rowBg = m_bDarkTheme ? RGB(16, 56, 40) : RGB(232, 245, 233); // #E8F5E9 in light
                        } else if (r.tol_state < 0) {
                            rowBg = m_bDarkTheme ? RGB(62, 24, 34) : RGB(255, 235, 238); // #FFEBEE in light
                        }
                        if (sel) rowBg = P.selection;
                        else if (hov) rowBg = P.hover;

                        Gdiplus::SolidBrush rBgBr(detail::gp_col(rowBg));
                        g.FillRectangle(&rBgBr, 0, ry, contentW, ve.h);
                        if (hov && !sel) {
                            Gdiplus::SolidBrush accentBr(detail::gp_col(P.accent_blue));
                            g.FillRectangle(&accentBr, 0, ry + 1, 3, (std::max)(1, ve.h - 2));
                        }
                        g.DrawLine(&gridPen, 0, ry + ve.h - 1, contentW, ry + ve.h - 1);
                        g.DrawLine(&gridPen, c1X, ry, c1X, ry + ve.h);
                        g.DrawLine(&gridPen, c2X, ry, c2X, ry + ve.h);
                        g.DrawLine(&gridPen, c3X, ry, c3X, ry + ve.h);

                        Gdiplus::SolidBrush symBr(sel && m_bDarkTheme ? Gdiplus::Color(255, 255, 255, 255) : symCol);
                        Gdiplus::SolidBrush valBr(sel && m_bDarkTheme ? Gdiplus::Color(255, 255, 255, 255) : detail::gp_col(P.text));
                        Gdiplus::SolidBrush dimBr(sel && m_bDarkTheme ? Gdiplus::Color(255, 224, 242, 254) : detail::gp_col(P.text_dim));

                        g.DrawString(r.symbol.c_str(), -1, &fSym,
                                     Gdiplus::RectF(6.0f, static_cast<Gdiplus::REAL>(ry),
                                                    static_cast<Gdiplus::REAL>(c0W - 8), static_cast<Gdiplus::REAL>(ve.h - 1)),
                                     &sfL, &symBr);
                        g.DrawString(r.value_str.c_str(), -1, &fVal,
                                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(c1X + 3), static_cast<Gdiplus::REAL>(ry),
                                                    static_cast<Gdiplus::REAL>(c1W - 8), static_cast<Gdiplus::REAL>(ve.h - 1)),
                                     &sfR, &valBr);
                        g.DrawString(r.unit_str.c_str(), -1, &fTxt,
                                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(c2X + 2), static_cast<Gdiplus::REAL>(ry),
                                                    static_cast<Gdiplus::REAL>(c2W - 4), static_cast<Gdiplus::REAL>(ve.h - 1)),
                                     &sfUnit, &dimBr);

                        if (r.tol_state != 0 && c3W > detail::dpi_scale_f(74, dpiScale)) {
                            const bool pass = (r.tol_state > 0);
                            const int badgeW = detail::dpi_scale_f(48, dpiScale);
                            const int rangeW = (!r.tol_range_str.empty() && c3W >= detail::dpi_scale_f(140, dpiScale))
                                ? (std::min)(detail::dpi_scale_f(130, dpiScale),
                                             (std::min)(c3W / 2, measureW(r.tol_range_str.c_str(), fBadge, sfR) + 6))
                                : 0;
                            const int nameW = (std::max)(20, c3W - badgeW - rangeW - 12);
                            g.DrawString(r.name_str.c_str(), -1, &fTxt,
                                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(c3X + 6), static_cast<Gdiplus::REAL>(ry),
                                                        static_cast<Gdiplus::REAL>(nameW), static_cast<Gdiplus::REAL>(ve.h - 1)),
                                         &sfL, &valBr);

                            const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(c3X + c3W - badgeW - 4);
                            if (rangeW > 0) {
                                g.DrawString(r.tol_range_str.c_str(), -1, &fBadge,
                                             Gdiplus::RectF(bx - static_cast<Gdiplus::REAL>(rangeW + 4),
                                                            static_cast<Gdiplus::REAL>(ry),
                                                            static_cast<Gdiplus::REAL>(rangeW),
                                                            static_cast<Gdiplus::REAL>(ve.h - 1)),
                                             &sfR, &dimBr);
                            }

                            const Gdiplus::Color pillFill = pass
                                ? Gdiplus::Color(255, 22, 163, 74)   // #16A34A
                                : Gdiplus::Color(255, 220, 38, 38);  // #DC2626
                            const Gdiplus::Color pillRim = pass
                                ? Gdiplus::Color(255, 21, 128, 61)
                                : Gdiplus::Color(255, 185, 28, 28);
                            Gdiplus::SolidBrush bFill(pillFill);
                            Gdiplus::Pen bPen(pillRim, 0.8f);
                            const int pillPad = detail::dpi_scale_f(3, dpiScale);
                            detail::draw_rounded_rect(g, bx, static_cast<Gdiplus::REAL>(ry + pillPad),
                                                      static_cast<Gdiplus::REAL>(badgeW),
                                                      static_cast<Gdiplus::REAL>(ve.h - pillPad * 2 - 1),
                                                      4.0f, &bFill, &bPen);
                            Gdiplus::SolidBrush bTxtBr(Gdiplus::Color(255, 255, 255, 255));
                            g.DrawString(pass ? (en ? L"PASS" : L"合格") : (en ? L"FAIL" : L"超差"), -1, &fBadge,
                                         Gdiplus::RectF(bx - 1.0f, static_cast<Gdiplus::REAL>(ry + 1),
                                                        static_cast<Gdiplus::REAL>(badgeW + 2), static_cast<Gdiplus::REAL>(ve.h - 3)),
                                         &sfBadge, &bTxtBr);
                        } else {
                            g.DrawString(r.name_str.c_str(), -1, &fTxt,
                                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(c3X + 6), static_cast<Gdiplus::REAL>(ry),
                                                        static_cast<Gdiplus::REAL>(c3W - 10), static_cast<Gdiplus::REAL>(ve.h - 1)),
                                         &sfL, &valBr);
                        }
                    }
                }
            }

            // Custom Thin Scrollbar
            if (hasScroll && bodyH > 16) {
                Gdiplus::SolidBrush trackBr(detail::gp_col(P.header, 160));
                g.FillRectangle(&trackBr, W - sbW, colHdrH, sbW, bodyH);
                const int thumbH = (std::max)(detail::dpi_scale_f(24, dpiScale), bodyH * bodyH / (std::max)(1, m_totalH));
                const int maxScroll = (std::max)(1, m_totalH - bodyH);
                const int thumbY = colHdrH + ::MulDiv(m_scrollY, bodyH - thumbH, maxScroll);
                Gdiplus::SolidBrush thumbBr(detail::gp_col(P.border, 220));
                detail::draw_rounded_rect(g, static_cast<Gdiplus::REAL>(W - sbW + 1),
                                          static_cast<Gdiplus::REAL>(thumbY + 1),
                                          static_cast<Gdiplus::REAL>((std::max)(3, sbW - 2)),
                                          static_cast<Gdiplus::REAL>(thumbH - 2),
                                          2.5f, &thumbBr, nullptr);
            }

            // Paint opaque Column Header Bar LAST after ResetClip so scrolled rows never bleed into 0..colHdrH
            g.ResetClip();
            Gdiplus::SolidBrush hdrBr(detail::gp_col(P.header));
            g.FillRectangle(&hdrBr, 0, 0, W, colHdrH);
            g.DrawLine(&gridPen, 0, colHdrH - 1, W, colHdrH - 1);
            g.DrawLine(&gridPen, c1X, 3, c1X, colHdrH - 4);
            g.DrawLine(&gridPen, c2X, 3, c2X, colHdrH - 4);
            g.DrawLine(&gridPen, c3X, 3, c3X, colHdrH - 4);

            Gdiplus::SolidBrush hdrTxtBr(detail::gp_col(m_bDarkTheme ? RGB(224, 238, 248) : P.text));
            g.DrawString(en ? L"Param" : L"参数", -1, &fHdr, Gdiplus::RectF(6.0f, 0.0f, static_cast<Gdiplus::REAL>(c0W - 8), static_cast<Gdiplus::REAL>(colHdrH - 1)), &sfL, &hdrTxtBr);
            g.DrawString(en ? L"Value" : L"数值", -1, &fHdr, Gdiplus::RectF(static_cast<Gdiplus::REAL>(c1X + 3), 0.0f, static_cast<Gdiplus::REAL>(c1W - 8), static_cast<Gdiplus::REAL>(colHdrH - 1)), &sfR, &hdrTxtBr);
            g.DrawString(en ? L"Unit" : L"单位", -1, &fHdr, Gdiplus::RectF(static_cast<Gdiplus::REAL>(c2X + 2), 0.0f, static_cast<Gdiplus::REAL>(c2W - 4), static_cast<Gdiplus::REAL>(colHdrH - 1)), &sfUnit, &hdrTxtBr);
            g.DrawString(en ? L"Name / Status" : L"名称 / 判定", -1, &fHdr, Gdiplus::RectF(static_cast<Gdiplus::REAL>(c3X + 6), 0.0f, static_cast<Gdiplus::REAL>(c3W - 10), static_cast<Gdiplus::REAL>(colHdrH - 1)), &sfL, &hdrTxtBr);
        }

        ::BitBlt(dc.GetSafeHdc(), 0, 0, W, H, memHdc, 0, 0, SRCCOPY);
    }

    bool m_bDarkTheme = true;
    bool m_bTrackingLeave = false;
    bool m_draggingThumb = false;
    int m_dragStartY = 0;
    int m_dragStartScroll = 0;
    int m_scrollY = 0;
    int m_totalH = 0;
    int m_lastRowDpiH = 0;
    int m_hoverVisIdx = -1;
    int m_selectedParamIdx = -1;
    bool m_groupCollapsed[12] = {};

    std::wstring m_sampleName;
    std::vector<PortableResultRow> m_allRows;
    std::vector<VisEntry> m_visRows;
    detail::DockPersistentMemDC m_memDC;
};

class CM11ResultsPane : public CWnd {
public:
    CM11PortableGridCtrl m_wndGrid;

    std::function<void(int)> on_filter_changed;
    std::function<void(int)> on_param_dblclk;
    std::function<void(UINT)> on_command;
    std::function<void(const std::wstring&, int)> on_clipboard_copied;

    void SetClipboardCopyCallback(std::function<void(const std::wstring&, int)> cb) {
        on_clipboard_copied = std::move(cb);
    }

    CM11ResultsPane() = default;
    ~CM11ResultsPane() override = default;

    BOOL CreatePaneWnd(CWnd* pParent, UINT nID = ID_PANE_RESULTS) {
        m_pNotifyTarget = pParent;
        LPCTSTR cls = AfxRegisterWndClass(
            CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW,
            ::LoadCursor(nullptr, IDC_ARROW),
            nullptr,
            nullptr);
        if (!CWnd::Create(cls, _T("结果管理器"),
                          WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
                          CRect(0, 0, 350, 390), pParent, nID)) {
            return FALSE;
        }

        detail::ensure_ui_font(m_font, 10, FALSE, m_hWnd);
        const int initSearchH = SearchH();
        const int initGridTop = GridTop();
        m_wndSearch.Create(WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                           CRect(detail::dpi_scale(6, m_hWnd), detail::dpi_scale(4, m_hWnd),
                                 316, (std::max)(20, initSearchH - detail::dpi_scale(4, m_hWnd))),
                           this, IDC_SEARCH_EDIT);
        m_wndSearch.SetFont(&m_font);
        m_wndSearch.SendMessage(EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(
            m11::i18n::Tr(L"搜索 Sa, Ra, Sdr...", L"Search Sa, Ra, Sdr...")));
        detail::AttachSearchEscHook(m_wndSearch.GetSafeHwnd());

        m_wndGrid.CreateGridCtrl(this, IDC_GRID_CTRL, CRect(0, initGridTop, 350, 390));
        m_wndGrid.on_row_copy_dblclk = [this](const PortableResultRow* pRow) {
            CopyRowToClipboard(pRow);
        };
        m_wndGrid.on_row_dblclk = [this](int paramIdx) {
            if (on_param_dblclk) {
                on_param_dblclk(paramIdx);
            } else {
                CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
                if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                    dst->PostMessage(WM_M11_RESULT_PARAM_DBLCLK, static_cast<WPARAM>(paramIdx), 0);
                }
            }
        };
        m_wndGrid.on_row_rclick = [this](CPoint screenPt, const PortableResultRow* pRow) {
            ShowGridContextMenu(screenPt, pRow);
        };

        UpdateThemeBrushes();
        ApplyGridTheme();
        PopulateGrid(false);
        return TRUE;
    }

    void SetNotifyTarget(CWnd* pTarget) { m_pNotifyTarget = pTarget; }

    void SetViewState(const m11::CanvasViewState* pViewState) {
        m_pViewState = pViewState;
        m_hasDisplayZOverride = false;
        PopulateGrid(false);
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    void SetDisplayZInNm(bool inNm) {
        m_displayZInNm = inNm;
        m_hasDisplayZOverride = true;
        PopulateGrid(false);
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    bool IsDisplayZInNm() const {
        return m_hasDisplayZOverride ? m_displayZInNm
                                     : (m_pViewState ? m_pViewState->display_z_in_nm : m_displayZInNm);
    }

    void SetDarkTheme(bool dark) {
        m_bDarkTheme = dark;
        UpdateThemeBrushes();
        ApplyGridTheme();
        if (::IsWindow(m_hWnd)) {
            Invalidate(FALSE);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
                m_wndSearch.RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE);
            }
        }
    }

    void RefreshLanguage() {
        if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
            m_wndSearch.SendMessage(EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(
                m11::i18n::Tr(L"搜索 Sa, Ra, Sdr...", L"Search Sa, Ra, Sdr...")));
        }
        PopulateGrid(false);
        m_wndGrid.RefreshLanguage();
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    void SetFilterCategory(int cat0to3) {
        int clamped = (std::clamp)(cat0to3, 0, 3);
        if (m_filterCat != clamped) {
            m_filterCat = clamped;
            m_wndGrid.ResetScroll();
            PopulateGrid(false);
            Invalidate(FALSE);
        }
    }

    int GetFilterCategory() const { return m_filterCat; }

    void SetResults(const mt::MetrologyResults& res,
                    bool tolEnabled = false,
                    int tolParamIdx = -1,
                    double tolMin = 0.0,
                    double tolMax = 0.0,
                    const std::vector<mt::CustomUserVar>* pUserVars = nullptr,
                    bool isProfile1D = false,
                    int displayZInNmOverride = -1) {
        const size_t prevUvCount = m_cachedUserVars.size();
        m_lastRes = res;
        m_hasResults = res.has_params;
        m_tolEnabled = tolEnabled;
        m_tolParamIdx = tolParamIdx;
        m_tolMin = tolMin;
        m_tolMax = tolMax;
        if (displayZInNmOverride >= 0) {
            m_displayZInNm = (displayZInNmOverride != 0);
            m_hasDisplayZOverride = true;
        }
        if (pUserVars) {
            m_cachedUserVars = *pUserVars;
        }
        if (!m_hasInitProfileMode || m_isProfile1D != isProfile1D) {
            m_hasInitProfileMode = true;
            m_isProfile1D = isProfile1D;
            m_wndGrid.ExpandGroupOnModeSwitch(isProfile1D ? 1 : 0);
        }
        const bool ensureNewCustomVar = (pUserVars != nullptr) && (m_cachedUserVars.size() > prevUvCount);
        PopulateGrid(ensureNewCustomVar);
    }

    void SetResultsForGrid(const mt::StudiableGrid& grid,
                           const mt::MetrologyResults& res,
                           bool tolEnabled = false,
                           int tolParamIdx = -1,
                           double tolMin = 0.0,
                           double tolMax = 0.0,
                           const std::vector<mt::CustomUserVar>* pUserVars = nullptr,
                           int displayZInNmOverride = -1) {
        m_wndGrid.SetSampleName(grid.name);
        SetResults(res, tolEnabled, tolParamIdx, tolMin, tolMax, pUserVars, grid.is_profile(), displayZInNmOverride);
    }

    void EnsureCustomVarsVisible() {
        m_wndGrid.EnsureCustomVarsVisible();
    }

    CRect GetClearSearchBtnRect() const {
        if (!::IsWindow(m_hWnd)) return CRect{};
        CRect rc;
        GetClientRect(&rc);
        return detail::calc_search_clear_rect(rc.Width(), SearchH(), get_dock_dpi_scale(m_hWnd));
    }

    std::wstring GetSearchText() const {
        if (!::IsWindow(m_wndSearch.GetSafeHwnd())) return {};
        CString txt;
        m_wndSearch.GetWindowText(txt);
        return static_cast<LPCWSTR>(txt);
    }

    void TriggerClearSearch() { ClearSearch(); }

    void CopyAllCsvToClipboard() {
        const bool en = m11::i18n::IsEnglish();
        const bool nmMode = IsDisplayZInNm();
        auto rows = m11::build_export_rows(m_lastRes, m_tolEnabled, m_tolParamIdx, m_tolMin, m_tolMax);
        std::wstring csv = en ? L"Symbol,Name,Value,Unit,Standard,Status\r\n"
                              : L"符号,名称,数值,单位,标准,公差状态\r\n";
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& r = rows[i];
            const wchar_t* tolStr = (r.tol_state > 0) ? (en ? L"Pass" : L"合格")
                                  : ((r.tol_state < 0) ? (en ? L"Fail" : L"超差") : L"-");
            const std::wstring sym = (i == 39 && r.symbol == L"Spd") ? std::wstring(L"Spd_loc") : r.symbol;
            std::wstring nm = r.name_zh;
            if (i == 39 && r.symbol == L"Spd") {
                nm = en ? L"Local peak density" : L"局部峰点密度";
            } else if (en) {
                const wchar_t* enNm = m11::i18n::ResultsParamNameEn(sym);
                nm = enNm ? enNm : mt::get_param_meta(i).desc;
            }
            const bool scaleZ = nmMode && m11::detail::is_linear_z_param_idx(i);
            const std::wstring valStr = scaleZ ? m11::fmt_num(m_lastRes.all41[i] * 1000.0) : r.val_str;
            const std::wstring unitStr = scaleZ ? L"nm" : r.unit;
            csv += sym + L"," + nm + L"," + valStr + L"," +
                   unitStr + L"," + r.std_tag + L"," + tolStr + L"\r\n";
        }
        for (const auto& uv : m_cachedUserVars) {
            std::wstring valStr = std::isfinite(uv.value) ? m11::fmt_num(uv.value) : L"NaN";
            csv += uv.name + (en ? L",Formula: " : L",自定义公式: ") + uv.expr + L"," + valStr + L"," +
                   uv.unit + L",Custom,-\r\n";
        }
        if (m_hasResults && m_lastRes.cd_trench_study.valid) {
            StudyMetricSpec cdRows[8]{};
            FillCdSpecs(m_lastRes.cd_trench_study, cdRows);
            AppendStudyMetricCsv(csv, cdRows, 8, 2000, nmMode, L"SEMI P47");
        }
        if (m_hasResults && m_lastRes.shell_cad_study.valid) {
            StudyMetricSpec cadRows[6]{};
            FillShellCadSpecs(m_lastRes.shell_cad_study, cadRows);
            AppendStudyMetricCsv(csv, cadRows, 6, 2100, nmMode, L"Shell CAD");
        }
        if (m_hasResults && m_lastRes.afm_force_study.valid) {
            StudyMetricSpec afmRows[7]{};
            FillAfmSpecs(m_lastRes.afm_force_study, afmRows);
            AppendStudyMetricCsv(csv, afmRows, 7, 2200, nmMode, L"SPIP AFM");
        }
        if (m_hasResults && m_lastRes.fiber_study.valid) {
            StudyMetricSpec fibRows[7]{};
            FillFiberSpecs(m_lastRes.fiber_study, fibRows);
            AppendStudyMetricCsv(csv, fibRows, 7, 2300, nmMode, L"Fiber");
        }
        if (m_hasResults && m_lastRes.watershed_study.valid) {
            StudyMetricSpec wsRows[9]{};
            FillWatershedSpecs(m_lastRes.watershed_study, wsRows);
            AppendStudyMetricCsv(csv, wsRows, 9, 2400, nmMode, L"ISO 25178-2");
        }
        if (m_hasResults && m_lastRes.thickness_study.valid) {
            StudyMetricSpec thRows[6]{};
            FillThicknessSpecs(m_lastRes.thickness_study, thRows);
            AppendStudyMetricCsv(csv, thRows, 6, 2500, nmMode, L"Thickness");
        }
        if (m_hasResults && m_lastRes.force_vol_study.valid) {
            StudyMetricSpec fvRows[6]{};
            FillForceVolSpecs(m_lastRes.force_vol_study, fvRows);
            AppendStudyMetricCsv(csv, fvRows, 6, 2600, nmMode, L"Force Volume");
        }
        if (m_hasResults && m_lastRes.tomo_study.valid) {
            StudyMetricSpec tmRows[6]{};
            FillTomoSpecs(m_lastRes.tomo_study, tmRows);
            AppendStudyMetricCsv(csv, tmRows, 6, 2700, nmMode, L"3D Tomography");
        }
        detail::copy_text_to_clipboard_w(m_hWnd, csv);
    }

    std::wstring FormatRowTsv(const PortableResultRow* pRow) const {
        if (!pRow) return {};
        if (pRow->is_group) return pRow->group_caption;
        const bool en = m11::i18n::IsEnglish();
        std::wstring statusStr = pRow->name_str;
        if (pRow->tol_state > 0) statusStr += (en ? L" · ✓ Pass" : L" · ✓ 合格");
        else if (pRow->tol_state < 0) statusStr += (en ? L" · ✗ Fail" : L" · ✗ 超差");
        return pRow->symbol + L"\t" + pRow->value_str + L"\t" +
               pRow->unit_str + L"\t" + statusStr;
    }

    std::wstring FormatSelectedRowTsv() const {
        return FormatRowTsv(m_wndGrid.GetSelectedRow());
    }

    std::wstring FormatVisibleTableTsv(int* outRowCount = nullptr) const {
        const bool en = m11::i18n::IsEnglish();
        auto visData = m_wndGrid.GetVisibleDataRows();
        std::wstring tsv = en ? L"Symbol\tValue\tUnit\tName\r\n"
                              : L"参数\t数值\t单位\t名称\r\n";
        for (const PortableResultRow* r : visData) {
            if (!r) continue;
            tsv += FormatRowTsv(r) + L"\r\n";
        }
        if (outRowCount) *outRowCount = static_cast<int>(visData.size());
        return tsv;
    }

    bool CopyRowToClipboard(const PortableResultRow* pRow) {
        if (!pRow) return false;
        const bool en = m11::i18n::IsEnglish();
        const std::wstring text = FormatRowTsv(pRow);
        std::wstring summary;
        if (pRow->is_group) {
            summary = en ? (L"Copied group: " + pRow->group_caption)
                         : (L"已复制分组: " + pRow->group_caption);
        } else {
            summary = en ? (L"Copied " + pRow->symbol + L" = " + pRow->value_str +
                            (pRow->unit_str.empty() ? L"" : L" " + pRow->unit_str) + L" to clipboard")
                         : (L"已复制 " + pRow->symbol + L" = " + pRow->value_str +
                            (pRow->unit_str.empty() ? L"" : L" " + pRow->unit_str) + L" 到剪贴板");
        }
        if (!detail::copy_text_to_clipboard_w(m_hWnd, text)) return false;
        NotifyClipboardCopied(summary, 1);
        return true;
    }

    int CopyVisibleTableTsvToClipboard() {
        const bool en = m11::i18n::IsEnglish();
        int count = 0;
        const std::wstring tsv = FormatVisibleTableTsv(&count);
        if (!detail::copy_text_to_clipboard_w(m_hWnd, tsv)) return 0;
        wchar_t msg[128]{};
        std::swprintf(msg, 128,
                      en ? L"Copied %d parameters (TSV) to clipboard" : L"已复制 %d 项参数表 (TSV) 到剪贴板",
                      count);
        NotifyClipboardCopied(msg, count);
        return count;
    }

protected:
    static constexpr UINT IDC_SEARCH_EDIT = 5401;
    static constexpr UINT IDC_GRID_CTRL   = 5402;
    static constexpr int kSearchH = 28;
    static constexpr int kFilterH = 30;
    static constexpr int kGridTop = kSearchH + kFilterH;

    int SearchH() const noexcept { return detail::dpi_scale(kSearchH, m_hWnd); }
    int FilterH() const noexcept { return detail::dpi_scale(kFilterH, m_hWnd); }
    int GridTop() const noexcept { return SearchH() + FilterH(); }

    struct StudyMetricSpec {
        const wchar_t* sym;
        double val;
        const wchar_t* unit;
        const wchar_t* name;
    };

    static void FillCdSpecs(const m11::cdtrench::CdTrenchStudy& cd, StudyMetricSpec out[8]) {
        using m11::i18n::Tr;
        out[0] = {L"Mid_CD",   cd.mid_cd_um, L"µm", Tr(L"中部关键尺寸 (50%)", L"Mid CD (50%)")};
        out[1] = {L"Top_CD",   cd.top_cd_um, L"µm", Tr(L"顶部关键尺寸", L"Top CD")};
        out[2] = {L"Bot_CD",   cd.bot_cd_um, L"µm", Tr(L"底部关键尺寸", L"Bottom CD")};
        out[3] = {L"Pitch",    cd.pitch_um,  L"µm", Tr(L"周期节距", L"Pitch")};
        out[4] = {L"Trench_H", cd.depth_um,  L"µm", Tr(L"沟槽/台阶高度", L"Trench / Step Depth")};
        out[5] = {L"SWA_Mean", 0.5 * (cd.swa_left_deg + cd.swa_right_deg), L"°", Tr(L"平均侧壁倾角", L"Mean Sidewall Angle")};
        out[6] = {L"LER_3s",   0.5 * (cd.ler_left_3s_nm + cd.ler_right_3s_nm), L"nm", Tr(L"线边缘粗糙度 (3σ)", L"Line Edge Roughness (3σ)")};
        out[7] = {L"LWR_3s",   cd.lwr_3s_nm, L"nm", Tr(L"线宽粗糙度 (3σ)", L"Line Width Roughness (3σ)")};
    }

    static void FillShellCadSpecs(const m11::shellcad::ShellCadStudy& sc, StudyMetricSpec out[6]) {
        using m11::i18n::Tr;
        out[0] = {L"In_Tol",   sc.in_tol_pct,     L"%",   Tr(L"公差合格率", L"In-Tolerance Ratio")};
        out[1] = {L"CAD_RMS",  sc.rms_dev_um,     L"µm",  Tr(L"均方根形态偏差", L"RMS Form Deviation")};
        out[2] = {L"CAD_MaxP", sc.max_pos_dev_um, L"µm",  Tr(L"最大正偏差", L"Max Positive Deviation")};
        out[3] = {L"CAD_MaxN", sc.max_neg_dev_um, L"µm",  Tr(L"最大负偏差", L"Max Negative Deviation")};
        out[4] = {L"CAD_Mean", sc.mean_dev_um,    L"µm",  Tr(L"平均有符号偏差", L"Mean Signed Deviation")};
        out[5] = {L"CAD_Tol",  sc.tol_um,         L"±µm", Tr(L"允许公差限", L"Tolerance Limit")};
    }

    static void FillAfmSpecs(const m11::spip::ForceCurveResult& afm, StudyMetricSpec out[7]) {
        using m11::i18n::Tr;
        out[0] = {L"E_Mod",     afm.youngs_modulus_mpa, L"MPa", Tr(L"弹性模量 E", L"Young's Modulus E")};
        out[1] = {L"F_Adh",     afm.adhesion_force_nn,  L"nN",  Tr(L"粘附力 F_adh", L"Adhesion Force F_adh")};
        out[2] = {L"Stiff",     afm.stiffness_n_per_m,  L"N/m", Tr(L"接触刚度 S", L"Contact Stiffness S")};
        out[3] = {L"W_Diss",    afm.dissipation_aj,     L"aJ",  Tr(L"耗散能 W_diss", L"Dissipation Energy W_diss")};
        out[4] = {L"Z0",        afm.contact_z0_nm,      L"nm",  Tr(L"接触点 z₀", L"Contact Point z₀")};
        out[5] = {L"Delta_Max", afm.max_indent_nm,      L"nm",  Tr(L"最大压深 δ_max", L"Max Indentation δ_max")};
        out[6] = {L"Fit_R2",    afm.r_squared,          L"-",   Tr(L"拟合优度 R²", L"Goodness of Fit R²")};
    }

    static void FillFiberSpecs(const m11::spip::FiberAnalysisResult& fib, StudyMetricSpec out[7]) {
        using m11::i18n::Tr;
        out[0] = {L"Fib_MeanD",  fib.mean_diam_um,       L"µm", Tr(L"平均直径", L"Mean Diameter")};
        out[1] = {L"Fib_MedD",   fib.median_diam_um,     L"µm", Tr(L"中位直径", L"Median Diameter")};
        out[2] = {L"Fib_StdD",   fib.std_diam_um,        L"µm", Tr(L"直径标准差", L"Diameter Std Dev")};
        out[3] = {L"Fib_Theta0", fib.dominant_angle_deg, L"°",  Tr(L"主导取向角 θ₀", L"Dominant Angle θ₀")};
        out[4] = {L"Fib_OrderS", fib.order_param_S,      L"-",  Tr(L"取向序参数 S", L"Order Parameter S")};
        out[5] = {L"Fib_Len",    fib.total_length_um,    L"µm", Tr(L"纤维总长", L"Total Fiber Length")};
        out[6] = {L"Fib_Poros",  fib.porosity_pct,       L"%",  Tr(L"孔隙率", L"Porosity")};
    }

    static void FillWatershedSpecs(const mt::WatershedFeatureStudy& ws, StudyMetricSpec out[9]) {
        using m11::i18n::Tr;
        out[0] = {L"Spd",  ws.spd * 1e6, L"1/mm²", Tr(L"峰点密度", L"Density of peaks")};
        out[1] = {L"Spc",  ws.spc,       L"1/µm",  Tr(L"平均峰曲率", L"Arithmetic mean peak curvature")};
        out[2] = {L"S10z", ws.s10z,      L"µm",    Tr(L"十点特征高度", L"Ten-point height")};
        out[3] = {L"S5p",  ws.s5p,       L"µm",    Tr(L"五峰高度", L"Five-point peak height")};
        out[4] = {L"S5v",  ws.s5v,       L"µm",    Tr(L"五谷深度", L"Five-point pit depth")};
        out[5] = {L"Sda",  ws.sda,       L"µm²",   Tr(L"平均封闭谷面积", L"Mean dale area")};
        out[6] = {L"Sha",  ws.sha,       L"µm²",   Tr(L"平均封闭山丘面积", L"Mean hill area")};
        out[7] = {L"Sdv",  ws.sdv,       L"µm³",   Tr(L"平均谷体积", L"Mean dale volume")};
        out[8] = {L"Shv",  ws.shv,       L"µm³",   Tr(L"平均丘体积", L"Mean hill volume")};
    }

    static void FillThicknessSpecs(const m11::stage22::ThicknessStudy& th, StudyMetricSpec out[6]) {
        using m11::i18n::Tr;
        out[0] = {L"T_Mean",  th.mean_t_um,      L"µm", Tr(L"平均厚度", L"Mean Thickness")};
        out[1] = {L"T_Min",   th.min_t_um,       L"µm", Tr(L"最小厚度", L"Minimum Thickness")};
        out[2] = {L"T_Max",   th.max_t_um,       L"µm", Tr(L"最大厚度", L"Maximum Thickness")};
        out[3] = {L"T_Std",   th.std_t_um,       L"µm", Tr(L"厚度标准差", L"Thickness Std Dev")};
        out[4] = {L"T_Range", th.range_t_um,     L"µm", Tr(L"厚度极差", L"Thickness Range")};
        out[5] = {L"T_Unif",  th.uniformity_pct, L"%",  Tr(L"厚度均匀性", L"Thickness Uniformity")};
    }

    static void FillForceVolSpecs(const m11::stage22::ForceVolumeStudy& fv, StudyMetricSpec out[6]) {
        using m11::i18n::Tr;
        out[0] = {L"FV_MeanE",    fv.mean_modulus_mpa,   L"MPa", Tr(L"平均弹性模量", L"Mean Modulus E")};
        out[1] = {L"FV_MedE",     fv.median_modulus_mpa, L"MPa", Tr(L"中位弹性模量", L"Median Modulus E")};
        out[2] = {L"FV_P10E",     fv.p10_modulus_mpa,    L"MPa", Tr(L"P10 弹性模量", L"P10 Modulus E")};
        out[3] = {L"FV_P90E",     fv.p90_modulus_mpa,    L"MPa", Tr(L"P90 弹性模量", L"P90 Modulus E")};
        out[4] = {L"FV_MeanFadh", fv.mean_adhesion_nn,   L"nN",  Tr(L"平均粘附力", L"Mean Adhesion Force")};
        out[5] = {L"FV_SelE",     fv.sel_modulus_mpa,    L"MPa", Tr(L"选点弹性模量", L"Selected Point Modulus")};
    }

    static void FillTomoSpecs(const m11::stage22::TomographyStudy& tm, StudyMetricSpec out[6]) {
        using m11::i18n::Tr;
        out[0] = {L"Tomo_Nx",     static_cast<double>(tm.nx),              L"px",                    Tr(L"X 体素网格", L"X Voxel Grid")};
        out[1] = {L"Tomo_Ny",     static_cast<double>(tm.ny),              L"px",                    Tr(L"Y 体素网格", L"Y Voxel Grid")};
        out[2] = {L"Tomo_Nz",     static_cast<double>(tm.nz),              Tr(L"层", L"slices"),      Tr(L"Z 切片层数", L"Z Slices")};
        out[3] = {L"Tomo_Ch",     static_cast<double>(tm.channels.size()), L"ch",                    Tr(L"多通道数", L"Channels")};
        out[4] = {L"Tomo_MeanI",  tm.mean_intensity,                       L"-",                     Tr(L"平均体素强度", L"Mean Voxel Intensity")};
        out[5] = {L"Tomo_ActVol", tm.active_vol_pct,                       L"%",                     Tr(L"有效体积占比", L"Active Volume Ratio")};
    }

    static void AppendStudyMetricCsv(std::wstring& csv, const StudyMetricSpec* specs, int count,
                                     int baseParamIdx, bool nmMode, const wchar_t* stdTag) {
        for (int k = 0; k < count; ++k) {
            const auto& r = specs[k];
            const bool scaleZ = nmMode && detail::is_results_linear_z_param(baseParamIdx + k);
            const double val = scaleZ ? (r.val * 1000.0) : r.val;
            const wchar_t* unit = scaleZ ? L"nm" : r.unit;
            std::wstring valStr = std::isfinite(val) ? m11::fmt_num(val) : L"-";
            csv += std::wstring(r.sym) + L"," + r.name + L"," + valStr + L"," +
                   unit + L"," + stdTag + L",-\r\n";
        }
    }

    static void AppendStudyMetricGroup(std::vector<PortableResultRow>& out,
                                       const StudyMetricSpec* specs,
                                       int count,
                                       int category,
                                       int baseParamIdx,
                                       const wchar_t* groupCaption,
                                       const wchar_t* stdTag,
                                       const std::wstring& query,
                                       bool nmMode) {
        std::vector<PortableResultRow> items;
        items.reserve(static_cast<size_t>(count));
        for (int k = 0; k < count; ++k) {
            const auto& s = specs[k];
            if (!query.empty() &&
                !detail::contains_ci_w(s.sym, query) &&
                !detail::contains_ci_w(s.name, query) &&
                !detail::contains_ci_w(stdTag, query)) {
                continue;
            }
            const int pidx = baseParamIdx + k;
            const bool scaleZ = nmMode && detail::is_results_linear_z_param(pidx);
            const double val = scaleZ ? (s.val * 1000.0) : s.val;
            PortableResultRow item{};
            item.is_group = false;
            item.category = category;
            item.param_idx = pidx;
            item.tol_state = 0;
            item.symbol = s.sym;
            item.value_str = std::isfinite(val) ? m11::fmt_num(val) : L"-";
            item.unit_str = scaleZ ? L"nm" : s.unit;
            item.name_str = s.name;
            items.push_back(std::move(item));
        }
        if (!items.empty()) {
            const wchar_t* cap = m11::i18n::IsEnglish() ? m11::i18n::ResultsGroupByCatEn(category) : groupCaption;
            PortableResultRow grp{};
            grp.is_group = true;
            grp.category = category;
            grp.group_caption = cap ? cap : groupCaption;
            out.push_back(std::move(grp));
            for (auto& it : items) out.push_back(std::move(it));
        }
    }

    void UpdateThemeBrushes() {
        const PanePalette& P = get_pane_palette(m_bDarkTheme);
        m_brushEdit.DeleteObject();
        m_brushEdit.CreateSolidBrush(P.edit_bg);
    }

    void ApplyGridTheme() {
        m_wndGrid.SetDarkTheme(m_bDarkTheme);
    }

    int CalcTotalParamCount() const {
        int n = mt::kParamCount;
        if (m_hasResults) {
            if (m_lastRes.watershed_study.valid && !m_isProfile1D) n += 9;
            if (m_lastRes.cd_trench_study.valid) n += 8;
            if (m_lastRes.shell_cad_study.valid) n += 6;
            if (m_lastRes.afm_force_study.valid) n += 7;
            if (m_lastRes.fiber_study.valid) n += 7;
            if (m_lastRes.thickness_study.valid) n += 6;
            if (m_lastRes.force_vol_study.valid) n += 6;
            if (m_lastRes.tomo_study.valid) n += 6;
        }
        n += static_cast<int>(m_cachedUserVars.size());
        return n;
    }

    static const wchar_t* GroupCaptionForCat(int cat) {
        if (m11::i18n::IsEnglish()) return m11::i18n::ResultsGroupByCatEn(cat);
        if (cat == 0) return L"ISO 25178 三维面粗糙度 [21项]";
        if (cat == 1) return L"ISO 4287 / 13565 二维线粗糙度 [15项]";
        return L"空间与混合特征参数 [5项]";
    }

    void PopulateGrid(bool ensureNewCustomVar = false) {
        if (!::IsWindow(m_wndGrid.GetSafeHwnd())) return;

        std::wstring query;
        if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
            CString filterStr;
            m_wndSearch.GetWindowText(filterStr);
            query = static_cast<LPCWSTR>(filterStr);
        }

        const bool en = m11::i18n::IsEnglish();
        const bool nmMode = IsDisplayZInNm();
        std::vector<PortableResultRow> out;
        auto rows = m11::build_export_rows(m_lastRes, m_tolEnabled, m_tolParamIdx, m_tolMin, m_tolMax);
        const int catOrder[3] = {
            (m_isProfile1D && m_filterCat == 0) ? 1 : 0,
            (m_isProfile1D && m_filterCat == 0) ? 0 : 1,
            2
        };
        for (int targetCat : catOrder) {
            bool addedGroup = false;
            for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
                const auto& r = rows[i];
                if (r.category != targetCat) {
                    continue;
                }
                if (m_filterCat != 0 && (r.category + 1) != m_filterCat) {
                    continue;
                }
                const bool isLegacySpd = (i == 39 && r.symbol == L"Spd");
                const std::wstring sym = isLegacySpd ? std::wstring(L"Spd_loc") : r.symbol;
                const wchar_t* enLookup = m11::i18n::ResultsParamNameEn(sym);
                const std::wstring enName = enLookup ? std::wstring(enLookup) : std::wstring(mt::get_param_meta(i).desc);
                const std::wstring zhName = isLegacySpd ? std::wstring(L"局部峰点密度") : r.name_zh;
                const std::wstring& dispName = en ? enName : zhName;
                if (!query.empty() &&
                    !detail::contains_ci_w(sym, query) &&
                    !detail::contains_ci_w(zhName, query) &&
                    !detail::contains_ci_w(enName, query) &&
                    !detail::contains_ci_w(r.std_tag, query)) {
                    continue;
                }
                if (!addedGroup) {
                    addedGroup = true;
                    PortableResultRow grp{};
                    grp.is_group = true;
                    grp.category = r.category;
                    grp.group_caption = GroupCaptionForCat(r.category);
                    out.push_back(std::move(grp));
                }
                const bool scaleZ = nmMode && m11::detail::is_linear_z_param_idx(i);
                PortableResultRow item{};
                item.is_group = false;
                item.category = r.category;
                item.param_idx = i;
                item.tol_state = r.tol_state;
                item.symbol = sym;
                item.value_str = m_hasResults ? m11::fmt_num(scaleZ ? (m_lastRes.all41[i] * 1000.0) : m_lastRes.all41[i]) : L"-";
                item.unit_str = scaleZ ? L"nm" : r.unit;
                item.name_str = dispName;
                if (item.tol_state != 0) {
                    const double tSc = scaleZ ? 1000.0 : 1.0;
                    item.tol_range_str = L"[" + m11::fmt_num(m_tolMin * tSc) + L".." + m11::fmt_num(m_tolMax * tSc) + L"]";
                }
                out.push_back(std::move(item));
            }
        }

        if (m_hasResults && m_lastRes.watershed_study.valid && !m_isProfile1D &&
            (m_filterCat == 0 || m_filterCat == 1 || m_filterCat == 3)) {
            StudyMetricSpec wsSpecs[9]{};
            FillWatershedSpecs(m_lastRes.watershed_study, wsSpecs);
            AppendStudyMetricGroup(out, wsSpecs, 9, 8, 2400,
                                   L"ISO 25178-2 分水岭特征参数 [9项]", L"ISO 25178-2", query, nmMode);
        }

        if (m_filterCat == 0 && !m_cachedUserVars.empty()) {
            const bool en = m11::i18n::IsEnglish();
            std::vector<PortableResultRow> uvItems;
            for (size_t k = 0; k < m_cachedUserVars.size(); ++k) {
                const auto& uv = m_cachedUserVars[k];
                std::wstring desc = std::wstring(en ? L"Formula: " : L"自定义公式: ") + uv.expr;
                if (!query.empty() &&
                    !detail::contains_ci_w(uv.name, query) &&
                    !detail::contains_ci_w(desc, query)) {
                    continue;
                }
                PortableResultRow item{};
                item.is_group = false;
                item.category = 3;
                item.param_idx = 1000 + static_cast<int>(k);
                item.tol_state = 0;
                item.symbol = uv.name;
                item.value_str = std::isfinite(uv.value) ? m11::fmt_num(uv.value) : L"NaN";
                item.unit_str = uv.unit;
                item.name_str = std::move(desc);
                uvItems.push_back(std::move(item));
            }
            if (!uvItems.empty()) {
                wchar_t uvGrp[96]{};
                std::swprintf(uvGrp, 96, en ? L"5. Custom Variables [%zu]" : L"5. 自定义计算变量 [%zu项]", m_cachedUserVars.size());
                PortableResultRow grp{};
                grp.is_group = true;
                grp.category = 3;
                grp.group_caption = uvGrp;
                out.push_back(std::move(grp));
                for (auto& it : uvItems) out.push_back(std::move(it));
            }
        }

        if (m_hasResults && m_lastRes.cd_trench_study.valid && (m_filterCat == 0 || m_filterCat == 3)) {
            StudyMetricSpec cdSpecs[8]{};
            FillCdSpecs(m_lastRes.cd_trench_study, cdSpecs);
            AppendStudyMetricGroup(out, cdSpecs, 8, 4, 2000,
                                   L"6. SEMI P47 临界尺寸与沟槽 [8项]", L"SEMI P47", query, nmMode);
        }

        if (m_hasResults && m_lastRes.shell_cad_study.valid && (m_filterCat == 0 || m_filterCat == 3)) {
            StudyMetricSpec cadSpecs[6]{};
            FillShellCadSpecs(m_lastRes.shell_cad_study, cadSpecs);
            AppendStudyMetricGroup(out, cadSpecs, 6, 5, 2100,
                                   L"7. Shell CAD 形态偏差 (GD&T) [6项]", L"Shell CAD", query, nmMode);
        }

        if (m_hasResults && m_lastRes.afm_force_study.valid && (m_filterCat == 0 || m_filterCat == 3)) {
            StudyMetricSpec afmSpecs[7]{};
            FillAfmSpecs(m_lastRes.afm_force_study, afmSpecs);
            AppendStudyMetricGroup(out, afmSpecs, 7, 6, 2200,
                                   L"8. AFM 纳米力学 (SPIP) [7项]", L"SPIP AFM", query, nmMode);
        }

        if (m_hasResults && m_lastRes.fiber_study.valid && (m_filterCat == 0 || m_filterCat == 3)) {
            StudyMetricSpec fibSpecs[7]{};
            FillFiberSpecs(m_lastRes.fiber_study, fibSpecs);
            AppendStudyMetricGroup(out, fibSpecs, 7, 7, 2300,
                                   L"9. 纤维直径与取向 [7项]", L"Fiber", query, nmMode);
        }

        if (m_hasResults && m_lastRes.thickness_study.valid && (m_filterCat == 0 || m_filterCat == 3)) {
            StudyMetricSpec thSpecs[6]{};
            FillThicknessSpecs(m_lastRes.thickness_study, thSpecs);
            AppendStudyMetricGroup(out, thSpecs, 6, 9, 2500,
                                   L"10. 双轮廓厚度分析 [6项]", L"Thickness", query, nmMode);
        }

        if (m_hasResults && m_lastRes.force_vol_study.valid && (m_filterCat == 0 || m_filterCat == 3)) {
            StudyMetricSpec fvSpecs[6]{};
            FillForceVolSpecs(m_lastRes.force_vol_study, fvSpecs);
            AppendStudyMetricGroup(out, fvSpecs, 6, 10, 2600,
                                   L"11. AFM 力阵列映射 [6项]", L"Force Volume", query, nmMode);
        }

        if (m_hasResults && m_lastRes.tomo_study.valid && (m_filterCat == 0 || m_filterCat == 3)) {
            StudyMetricSpec tmSpecs[6]{};
            FillTomoSpecs(m_lastRes.tomo_study, tmSpecs);
            AppendStudyMetricGroup(out, tmSpecs, 6, 11, 2700,
                                   L"12. 3D 层析成像立方体 [6项]", L"3D Tomography", query, nmMode);
        }

        m_wndGrid.SetData(out, ensureNewCustomVar);
    }

    int HitTestFilterBtn(CPoint pt) const {
        for (int i = 0; i < 4; ++i) {
            if (::PtInRect(&m_filterRects[i], pt)) return i;
        }
        return -1;
    }

    void NotifyClipboardCopied(const std::wstring& summary, int rowCount) {
        if (on_clipboard_copied) {
            on_clipboard_copied(summary, rowCount);
        } else {
            CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
            if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                dst->PostMessage(WM_M11_RESULT_COPIED, static_cast<WPARAM>(rowCount), 0);
            }
        }
    }

    void ShowGridContextMenu(CPoint screenPt, const PortableResultRow* pRow) {
        const bool en = m11::i18n::IsEnglish();
        CMenu menu;
        menu.CreatePopupMenu();
        menu.AppendMenu(MF_STRING | ((pRow && !pRow->is_group) ? 0 : MF_GRAYED), 1,
                        en ? _T("Copy Selected Parameter") : _T("复制当前参数"));
        menu.AppendMenu(MF_STRING, 2,
                        en ? _T("Copy Full Table (TSV)") : _T("复制全部参数表 (TSV)"));
        menu.AppendMenu(MF_SEPARATOR, 0, _T(""));
        menu.AppendMenu(MF_STRING, 4401, en ? _T("Calculator / Add Variable...") : _T("结果计算器 / 添加变量..."));
        menu.AppendMenu(MF_STRING, 4404, en ? _T("Tolerance Limits...") : _T("设置公差限制..."));
        menu.AppendMenu(MF_STRING | (IsDisplayZInNm() ? MF_CHECKED : 0), 4648u,
                        en ? _T("Nanometer (nm)") : _T("纳米单位 (nm)"));
        menu.AppendMenu(MF_STRING, 4410, en ? _T("Export CSV...") : _T("导出 CSV..."));

        UINT cmd = static_cast<UINT>(menu.TrackPopupMenu(
            TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_RIGHTBUTTON, screenPt.x, screenPt.y, this));
        if (cmd == 1) {
            CopyRowToClipboard(pRow);
        } else if (cmd == 2) {
            CopyVisibleTableTsvToClipboard();
        } else if (cmd == 4401 || cmd == 4404 || cmd == 4410 || cmd == 4648u) {
            if (on_command) on_command(cmd);
            else detail::dispatch_cmd(m_pNotifyTarget, GetParent(), cmd);
        }
    }

    void ClearSearch() {
        if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
            CString cur;
            m_wndSearch.GetWindowText(cur);
            if (!cur.IsEmpty()) m_wndSearch.SetWindowTextW(L"");
        }
        PopulateGrid(false);
        if (::IsWindow(m_hWnd)) Invalidate(FALSE);
    }

    LRESULT WindowProc(UINT msg, WPARAM wParam, LPARAM lParam) override {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            OnPaintTopBar();
            return 0;
        case WM_SIZE: {
            int cx = LOWORD(lParam);
            int cy = HIWORD(lParam);
            const float s = get_dock_dpi_scale(m_hWnd);
            const int searchH = detail::dpi_scale_f(kSearchH, s);
            const int gridTop = searchH + detail::dpi_scale_f(kFilterH, s);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) {
                const int padX = detail::dpi_scale_f(6, s);
                const int padY = detail::dpi_scale_f(3, s);
                const int rightReserve = detail::dpi_scale_f(34, s);
                m_wndSearch.MoveWindow(padX, padY, (std::max)(20, cx - rightReserve),
                                       (std::max)(16, searchH - padY * 2 - 1));
            }
            if (::IsWindow(m_wndGrid.GetSafeHwnd())) {
                m_wndGrid.MoveWindow(0, gridTop, cx, (std::max)(0, cy - gridTop));
            }
            Invalidate(FALSE);
            return 0;
        }
        case 0x02E3: { // WM_DPICHANGED_AFTERPARENT
            m_font.DeleteObject();
            detail::ensure_ui_font(m_font, 10, FALSE, m_hWnd);
            if (::IsWindow(m_wndSearch.GetSafeHwnd())) m_wndSearch.SetFont(&m_font);
            CRect rc;
            GetClientRect(&rc);
            SendMessage(WM_SIZE, SIZE_RESTORED, MAKELPARAM(rc.Width(), rc.Height()));
            return 0;
        }
        case WM_M11_CLEAR_SEARCH:
            ClearSearch();
            return 0;
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            const PanePalette& P = get_pane_palette(m_bDarkTheme);
            ::SetTextColor(hdc, P.text);
            ::SetBkColor(hdc, P.edit_bg);
            return reinterpret_cast<LRESULT>(static_cast<HBRUSH>(m_brushEdit.GetSafeHandle()));
        }
        case WM_DESTROY:
            m_memDC.ReleaseDockCache(true);
            m_font.DeleteObject();
            m_brushEdit.DeleteObject();
            break;
        case WM_COMMAND: {
            if (LOWORD(wParam) == IDC_SEARCH_EDIT && HIWORD(wParam) == EN_CHANGE) {
                PopulateGrid(false);
                Invalidate(FALSE);
                return 0;
            }
            break;
        }
        case WM_MOUSEMOVE: {
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (!m_bTrackingLeave) {
                TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, m_hWnd, 0};
                ::TrackMouseEvent(&tme);
                m_bTrackingLeave = true;
            }
            int hov = HitTestFilterBtn(pt);
            const bool hovClr = (::PtInRect(&m_clearSearchRc, pt) != FALSE);
            if (hov != m_hoverFilter || hovClr != m_hoverClearSearch) {
                m_hoverFilter = hov;
                m_hoverClearSearch = hovClr;
                Invalidate(FALSE);
            }
            return 0;
        }
        case WM_SETCURSOR: {
            if (m_hoverClearSearch && !GetSearchText().empty()) {
                ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
                return TRUE;
            }
            break;
        }
        case WM_MOUSELEAVE:
            m_bTrackingLeave = false;
            if (m_hoverFilter != -1 || m_hoverClearSearch) {
                m_hoverFilter = -1;
                m_hoverClearSearch = false;
                Invalidate(FALSE);
            }
            return 0;
        case WM_LBUTTONDOWN: {
            SetFocus();
            CPoint pt(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            if (::PtInRect(&m_clearSearchRc, pt)) {
                ClearSearch();
                return 0;
            }
            int hit = HitTestFilterBtn(pt);
            if (hit >= 0) {
                SetFilterCategory(hit);
                if (on_filter_changed) {
                    on_filter_changed(hit);
                } else {
                    CWnd* dst = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
                    if (dst && ::IsWindow(dst->GetSafeHwnd())) {
                        dst->PostMessage(WM_M11_RESULT_FILTER_CAT, static_cast<WPARAM>(hit), 0);
                    }
                }
                return 0;
            }
            break;
        }
        default:
            break;
        }
        return CWnd::WindowProc(msg, wParam, lParam);
    }

    void OnPaintTopBar() {
        CPaintDC dc(this);
        CRect rc;
        GetClientRect(&rc);
        const int W = rc.Width();
        if (W <= 0) return;

        const PanePalette& P = get_pane_palette(m_bDarkTheme);
        const float dpiScale = get_dock_dpi_scale(m_hWnd);
        const int searchH = detail::dpi_scale_f(kSearchH, dpiScale);
        const int filterH = detail::dpi_scale_f(kFilterH, dpiScale);
        const int gridTop = searchH + filterH;
        HDC memHdc = m_memDC.Acquire(dc.GetSafeHdc(), W, gridTop);
        if (!memHdc) return;

        {
            Gdiplus::Graphics g(memHdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

            Gdiplus::SolidBrush hdrBr(detail::gp_col(P.header));
            g.FillRectangle(&hdrBr, 0, 0, W, searchH);
            m_clearSearchRc = detail::calc_search_clear_rect(W, searchH, dpiScale);
            detail::draw_search_clear_btn(g, m_clearSearchRc, P, m_bDarkTheme,
                                          !GetSearchText().empty(), m_hoverClearSearch);

            Gdiplus::SolidBrush barBr(detail::gp_col(P.toolbar));
            g.FillRectangle(&barBr, 0, searchH, W, filterH);
            Gdiplus::Pen sepPen(detail::gp_col(P.gridline), 1.0f);
            g.DrawLine(&sepPen, 0, gridTop - 1, W, gridTop - 1);

            const bool en = m11::i18n::IsEnglish();
            wchar_t allTabLbl[32]{};
            std::swprintf(allTabLbl, 32, en ? L"All %d" : L"全部 %d", CalcTotalParamCount());
            const wchar_t* const kLabels[4] = {
                allTabLbl,
                L"ISO 25178",
                L"ISO 4287",
                en ? L"Spatial" : L"空间特征"
            };
            const float tabPt = ((W < detail::dpi_scale_f(360, dpiScale)) ? 8.2f : 9.0f) * dpiScale;
            const Gdiplus::Font& fBtn = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, tabPt, Gdiplus::FontStyleRegular);
            const Gdiplus::Font& fBtnBold = m11::font_pool::GetCachedFont(
                m11::font_pool::FamilyId::YaHei, tabPt, Gdiplus::FontStyleBold);
            Gdiplus::StringFormat sfC;
            sfC.SetAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sfC.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

            const int narrowW = detail::dpi_scale_f(390, dpiScale);
            const int padX = detail::dpi_scale_f((W < narrowW) ? 6 : 8, dpiScale);
            const int gap = detail::dpi_scale_f((W < narrowW) ? 4 : 6, dpiScale);
            const int padTop = detail::dpi_scale_f(3, dpiScale);
            const int padBot = detail::dpi_scale_f(2, dpiScale);
            const int minTabW = detail::dpi_scale_f(36, dpiScale);
            const int availW = (std::max)(detail::dpi_scale_f(160, dpiScale), W - padX * 2 - gap * 3);
            static constexpr int kTabWeights[4] = {19, 31, 29, 21};
            int bx = padX;
            int usedW = 0;
            for (int i = 0; i < 4; ++i) {
                const int btnW = (i == 3) ? (std::max)(minTabW, availW - usedW)
                                          : (std::max)(minTabW, availW * kTabWeights[i] / 100);
                usedW += btnW;
                m_filterRects[i] = {bx, searchH + padTop, bx + btnW, gridTop - padBot};
                const bool active = (m_filterCat == i);
                const bool hov = (m_hoverFilter == i);
                const Gdiplus::REAL rLeft = static_cast<Gdiplus::REAL>(m_filterRects[i].left);
                const Gdiplus::REAL rTop = static_cast<Gdiplus::REAL>(m_filterRects[i].top);
                const Gdiplus::REAL rH = static_cast<Gdiplus::REAL>(m_filterRects[i].bottom - m_filterRects[i].top);

                Gdiplus::SolidBrush bFill(active
                    ? detail::gp_col(m_bDarkTheme ? RGB(10, 68, 102) : RGB(219, 238, 252))
                    : (hov ? detail::gp_col(P.hover)
                           : detail::gp_col(m_bDarkTheme ? RGB(11, 41, 64) : RGB(244, 248, 252))));
                Gdiplus::Pen bPen(detail::gp_col(active ? P.accent_blue : (hov ? P.accent_blue : P.border),
                                                 active ? 255 : 185),
                                  active ? 1.15f : 0.9f);
                detail::draw_rounded_rect(g, rLeft, rTop, static_cast<Gdiplus::REAL>(btnW), rH,
                                          4.0f, &bFill, &bPen);
                if (active) {
                    Gdiplus::SolidBrush underBr(m_bDarkTheme
                        ? Gdiplus::Color(255, 56, 189, 248)
                        : Gdiplus::Color(255, 2, 132, 199));
                    g.FillRectangle(&underBr, rLeft + 4.0f, rTop + rH - 2.6f,
                                    static_cast<Gdiplus::REAL>(btnW) - 8.0f, 2.4f);
                }
                Gdiplus::SolidBrush tBr(active
                    ? (m_bDarkTheme ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 7, 65, 118))
                    : detail::gp_col(P.text_dim));
                g.DrawString(kLabels[i], -1, active ? &fBtnBold : &fBtn,
                             Gdiplus::RectF(rLeft, rTop - (active ? 1.0f : 0.0f),
                                            static_cast<Gdiplus::REAL>(btnW), rH),
                             &sfC, &tBr);
                bx += btnW + gap;
            }
        }

        ::BitBlt(dc.GetSafeHdc(), 0, 0, W, gridTop, memHdc, 0, 0, SRCCOPY);
    }

    CWnd* m_pNotifyTarget = nullptr;
    const m11::CanvasViewState* m_pViewState = nullptr;
    CEdit m_wndSearch;
    CFont m_font;
    CBrush m_brushEdit;

    bool m_bDarkTheme = true;
    bool m_displayZInNm = false;
    bool m_hasDisplayZOverride = false;
    bool m_bTrackingLeave = false;
    bool m_hoverClearSearch = false;
    bool m_hasResults = false;
    bool m_isProfile1D = false;
    bool m_hasInitProfileMode = false;
    bool m_tolEnabled = false;
    int m_tolParamIdx = -1;
    double m_tolMin = 0.0;
    double m_tolMax = 0.0;
    int m_filterCat = 0; // 0:All, 1:ISO 25178, 2:ISO 4287, 3:Spatial
    int m_hoverFilter = -1;
    RECT m_clearSearchRc{};
    RECT m_filterRects[4]{};
    mt::MetrologyResults m_lastRes{};
    std::vector<mt::CustomUserVar> m_cachedUserVars;
    detail::DockPersistentMemDC m_memDC;
};

// ============================================================================
// 5. Microsoft CDockablePane Host & Portable Docking Layout Initializer
// ============================================================================

class CM11DockPaneHost : public CDockablePane {
public:
    CM11DockPaneHost() = default;
    ~CM11DockPaneHost() override = default;

    void SetChild(CWnd* pChild) {
        m_pChild = pChild;
        if (::IsWindow(m_hWnd) && m_pChild && ::IsWindow(m_pChild->GetSafeHwnd())) {
            m_pChild->SetParent(this);
            LayoutChild();
        }
    }

    CWnd* GetChild() const { return m_pChild; }

    void SetDarkTheme(bool dark) {
        m_bDarkTheme = dark;
        if (m_onThemeChanged) {
            m_onThemeChanged(dark);
        }
        if (::IsWindow(m_hWnd)) Invalidate(TRUE);
    }

    void SetThemeCallback(std::function<void(bool)> cb) {
        m_onThemeChanged = std::move(cb);
    }

protected:
    void LayoutChild() {
        if (!m_pChild || !::IsWindow(m_pChild->GetSafeHwnd()) || !::IsWindow(m_hWnd)) return;
        CRect rc;
        GetClientRect(&rc);
        m_pChild->SetWindowPos(nullptr, rc.left, rc.top, rc.Width(), rc.Height(),
                               SWP_NOZORDER | SWP_NOACTIVATE);
    }

    LRESULT WindowProc(UINT msg, WPARAM wParam, LPARAM lParam) override {
        switch (msg) {
        case WM_CREATE: {
            LRESULT lr = CDockablePane::WindowProc(msg, wParam, lParam);
            if (lr == -1) return -1;
            if (m_pChild && ::IsWindow(m_pChild->GetSafeHwnd())) {
                m_pChild->SetParent(this);
                LayoutChild();
            }
            return lr;
        }
        case WM_SIZE: {
            LRESULT lr = CDockablePane::WindowProc(msg, wParam, lParam);
            LayoutChild();
            return lr;
        }
        case WM_SETFOCUS: {
            LRESULT lr = CDockablePane::WindowProc(msg, wParam, lParam);
            if (m_pChild && ::IsWindow(m_pChild->GetSafeHwnd())) {
                m_pChild->SetFocus();
            }
            return lr;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            CPaintDC dc(this);
            CRect rc;
            GetClientRect(&rc);
            dc.FillSolidRect(&rc, get_pane_palette(m_bDarkTheme).bg);
            return 0;
        }
        default:
            break;
        }
        return CDockablePane::WindowProc(msg, wParam, lParam);
    }

    CWnd* m_pChild = nullptr;
    bool m_bDarkTheme = true;
    std::function<void(bool)> m_onThemeChanged;
};

struct M11PortableDockingPanes {
    CM11DockPaneHost* pPageViewer = nullptr;
    CM11DockPaneHost* pFileExplorer = nullptr;
    CM11DockPaneHost* pWorkflow = nullptr;
    CM11DockPaneHost* pResults = nullptr;

    CM11PageViewerPane* PageViewerPane() const {
        return pPageViewer ? dynamic_cast<CM11PageViewerPane*>(pPageViewer->GetChild()) : nullptr;
    }
    CM11FileExplorerPane* FileExplorerPane() const {
        return pFileExplorer ? dynamic_cast<CM11FileExplorerPane*>(pFileExplorer->GetChild()) : nullptr;
    }
    CM11WorkflowPane* WorkflowPane() const {
        return pWorkflow ? dynamic_cast<CM11WorkflowPane*>(pWorkflow->GetChild()) : nullptr;
    }
    CM11ResultsPane* ResultsPane() const {
        return pResults ? dynamic_cast<CM11ResultsPane*>(pResults->GetChild()) : nullptr;
    }
};

inline void ApplyM11PortableDockingTheme(M11PortableDockingPanes& panes, bool darkTheme) {
    if (panes.pPageViewer) panes.pPageViewer->SetDarkTheme(darkTheme);
    if (panes.pFileExplorer) panes.pFileExplorer->SetDarkTheme(darkTheme);
    if (panes.pWorkflow) panes.pWorkflow->SetDarkTheme(darkTheme);
    if (panes.pResults) panes.pResults->SetDarkTheme(darkTheme);
}

inline bool OpenClipboardWithRetry(HWND hWnd, int maxRetries = 10, DWORD sleepMs = 12) {
    return detail::OpenClipboardWithRetry(hWnd, maxRetries, sleepMs);
}

inline void SetM11PortableResultsCopyCallback(
    M11PortableDockingPanes& panes,
    std::function<void(const std::wstring&, int)> cb) {
    if (!panes.pResults) return;
    if (auto* pRes = dynamic_cast<CM11ResultsPane*>(panes.pResults->GetChild())) {
        pRes->SetClipboardCopyCallback(std::move(cb));
    }
}

inline void ApplyM11PortableDockingLanguage(M11PortableDockingPanes& panes, bool english) {
    m11::i18n::SetEnglish(english);
    auto setPaneTitleAndRefresh = [&](CM11DockPaneHost* host, const wchar_t* zhTitle) {
        if (!host || !::IsWindow(host->GetSafeHwnd())) return;
        const wchar_t* title = english ? m11::i18n::DockTitleEn(zhTitle) : zhTitle;
        if (title) {
            host->SetWindowTextW(title);
            host->RedrawWindow(nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW);
        }
        CWnd* ch = host->GetChild();
        if (!ch || !::IsWindow(ch->GetSafeHwnd())) return;
        if (auto* pv = dynamic_cast<CM11PageViewerPane*>(ch)) pv->RefreshLanguage();
        else if (auto* fe = dynamic_cast<CM11FileExplorerPane*>(ch)) fe->RefreshLanguage();
        else if (auto* wf = dynamic_cast<CM11WorkflowPane*>(ch)) wf->RefreshLanguage();
        else if (auto* rs = dynamic_cast<CM11ResultsPane*>(ch)) rs->RefreshLanguage();
    };
    setPaneTitleAndRefresh(panes.pPageViewer, L"页面浏览器");
    setPaneTitleAndRefresh(panes.pFileExplorer, L"文件浏览器");
    setPaneTitleAndRefresh(panes.pWorkflow, L"工作流程");
    setPaneTitleAndRefresh(panes.pResults, L"结果管理器");
}

inline void AdjustDockWidthsForClientWidth(M11PortableDockingPanes& panes, CFrameWndEx* pFrame, int frameClientW) {
    if (!pFrame || !::IsWindow(pFrame->GetSafeHwnd())) return;
    HWND hWndFrame = pFrame->GetSafeHwnd();
    static std::unordered_map<HWND, int> s_lastClientW;
    auto itLast = s_lastClientW.find(hWndFrame);
    if (itLast != s_lastClientW.end() && std::abs(frameClientW - itLast->second) <= 12) {
        return;
    }
    s_lastClientW[hWndFrame] = frameClientW;

    const bool wide = (frameClientW >= 1150);
    int targetLeftW = 0, minLeftW = 0, targetRightW = 0, minRightW = 0;
    if (wide) {
        targetLeftW  = (std::clamp)(frameClientW * 135 / 1000,
                                    detail::dpi_scale(220, hWndFrame),
                                    detail::dpi_scale(360, hWndFrame));
        minLeftW     = detail::dpi_scale(180, hWndFrame);
        const int maxRightByRatio = (std::max)(detail::dpi_scale(340, hWndFrame), frameClientW * 28 / 100);
        targetRightW = (std::clamp)(frameClientW * 225 / 1000,
                                    detail::dpi_scale(340, hWndFrame),
                                    (std::min)(detail::dpi_scale(560, hWndFrame), maxRightByRatio));
        minRightW    = detail::dpi_scale(280, hWndFrame);
    } else {
        targetLeftW  = (std::clamp)(frameClientW > 0 ? (frameClientW * 150 / 1000) : detail::dpi_scale(165, hWndFrame),
                                    detail::dpi_scale(135, hWndFrame),
                                    detail::dpi_scale(185, hWndFrame));
        minLeftW     = detail::dpi_scale(110, hWndFrame);
        targetRightW = (std::clamp)(frameClientW > 0 ? (frameClientW * 260 / 1000) : detail::dpi_scale(270, hWndFrame),
                                    detail::dpi_scale(225, hWndFrame),
                                    detail::dpi_scale(310, hWndFrame));
        minRightW    = detail::dpi_scale(190, hWndFrame);
    }

    auto applyMin = [&](CM11DockPaneHost* host, int minW, int minHBase) {
        if (host && ::IsWindow(host->GetSafeHwnd())) {
            host->SetMinSize(CSize(minW, detail::dpi_scale(minHBase, hWndFrame)));
        }
    };
    applyMin(panes.pPageViewer, minLeftW, 140);
    applyMin(panes.pFileExplorer, minLeftW, 160);
    applyMin(panes.pWorkflow, minRightW, 180);
    applyMin(panes.pResults, minRightW, 200);

    bool changed = false;
    auto adjustColumn = [&](CM11DockPaneHost* primary, CM11DockPaneHost* secondary, int targetW, bool isRight) {
        CM11DockPaneHost* pDock = nullptr;
        auto isDockedVisible = [](CM11DockPaneHost* h) {
            return h && ::IsWindow(h->GetSafeHwnd()) && h->IsWindowVisible() &&
                   !h->IsFloating() && !h->IsAutoHideMode();
        };
        if (isDockedVisible(primary)) pDock = primary;
        else if (isDockedVisible(secondary)) pDock = secondary;
        if (!pDock) return;

        CRect rc{};
        pDock->GetWindowRect(&rc);
        const int curW = rc.Width();
        if (std::abs(curW - targetW) <= 2) return;

        if (CPaneDivider* pDiv = pDock->GetDefaultPaneDivider()) {
            const int dx = isRight ? (curW - targetW) : (targetW - curW);
            CPoint ptDelta(dx, 0);
            pDiv->Move(ptDelta, TRUE);
            changed = true;
        }
    };

    adjustColumn(panes.pPageViewer, panes.pFileExplorer, targetLeftW, false);
    adjustColumn(panes.pWorkflow, panes.pResults, targetRightW, true);
    if (changed) {
        pFrame->RecalcLayout(FALSE);
    }
}

inline M11PortableDockingPanes InitM11PortableDockingPanes(CFrameWndEx* pFrame,
                                                           CM11DockPaneHost& hostPageViewer,
                                                           CM11DockPaneHost& hostFileExplorer,
                                                           CM11DockPaneHost& hostWorkflow,
                                                           CM11DockPaneHost& hostResults,
                                                           CM11PageViewerPane* pPageViewerWnd,
                                                           CM11FileExplorerPane* pFileExplorerWnd,
                                                           CM11WorkflowPane* pWorkflowWnd,
                                                           CM11ResultsPane* pResultsWnd,
                                                           bool darkTheme = true) {
    M11PortableDockingPanes out;
    if (!pFrame) return out;

    CDockingManager::SetDockingMode(DT_SMART);
    pFrame->EnableAutoHidePanes(CBRS_ALIGN_ANY);

    HWND hWndFrame = pFrame->GetSafeHwnd();
    CRect rcFrm{};
    if (hWndFrame && ::IsWindow(hWndFrame)) pFrame->GetClientRect(&rcFrm);
    const int fw = rcFrm.Width();
    const bool wideInit = (fw >= 1150);
    const int leftW = wideInit
        ? (std::clamp)(fw * 135 / 1000, detail::dpi_scale(220, hWndFrame), detail::dpi_scale(360, hWndFrame))
        : detail::dpi_scale(185, hWndFrame);
    const int pvH = detail::dpi_scale(320, hWndFrame);
    const int feH = detail::dpi_scale(320, hWndFrame);
    const int rightW = wideInit
        ? (std::clamp)(fw * 225 / 1000, detail::dpi_scale(340, hWndFrame),
                       (std::min)(detail::dpi_scale(560, hWndFrame), (std::max)(detail::dpi_scale(340, hWndFrame), fw * 28 / 100)))
        : detail::dpi_scale(350, hWndFrame);
    const int wfH = detail::dpi_scale(340, hWndFrame);
    const int resH = detail::dpi_scale(380, hWndFrame);

    const DWORD leftStyle = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_LEFT | CBRS_FLOAT_MULTI;
    const DWORD rightStyle = WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_RIGHT | CBRS_FLOAT_MULTI;

    hostPageViewer.SetDarkTheme(darkTheme);
    if (hostPageViewer.Create(_T("页面浏览器"), pFrame, CRect(0, 0, leftW, pvH), TRUE, ID_PANE_PAGE_VIEWER, leftStyle)) {
        hostPageViewer.SetMinSize(CSize(detail::dpi_scale(140, hWndFrame), detail::dpi_scale(140, hWndFrame)));
        hostPageViewer.EnableDocking(CBRS_ALIGN_ANY);
        if (pPageViewerWnd) {
            if (!::IsWindow(pPageViewerWnd->GetSafeHwnd())) pPageViewerWnd->CreatePaneWnd(&hostPageViewer, ID_PANE_PAGE_VIEWER);
            pPageViewerWnd->SetNotifyTarget(pFrame);
            pPageViewerWnd->SetDarkTheme(darkTheme);
            hostPageViewer.SetChild(pPageViewerWnd);
            hostPageViewer.SetThemeCallback([pPageViewerWnd](bool dark) {
                pPageViewerWnd->SetDarkTheme(dark);
            });
        }
        pFrame->DockPane(&hostPageViewer);
        out.pPageViewer = &hostPageViewer;
    }

    hostFileExplorer.SetDarkTheme(darkTheme);
    if (hostFileExplorer.Create(_T("文件浏览器"), pFrame, CRect(0, 0, leftW, feH), TRUE, ID_PANE_FILE_EXPLORER, leftStyle)) {
        hostFileExplorer.SetMinSize(CSize(detail::dpi_scale(140, hWndFrame), detail::dpi_scale(160, hWndFrame)));
        hostFileExplorer.EnableDocking(CBRS_ALIGN_ANY);
        if (pFileExplorerWnd) {
            if (!::IsWindow(pFileExplorerWnd->GetSafeHwnd())) pFileExplorerWnd->CreatePaneWnd(&hostFileExplorer, ID_PANE_FILE_EXPLORER);
            pFileExplorerWnd->SetNotifyTarget(pFrame);
            pFileExplorerWnd->SetDarkTheme(darkTheme);
            hostFileExplorer.SetChild(pFileExplorerWnd);
            hostFileExplorer.SetThemeCallback([pFileExplorerWnd](bool dark) {
                pFileExplorerWnd->SetDarkTheme(dark);
            });
        }
        if (out.pPageViewer) {
            hostFileExplorer.DockToWindow(&hostPageViewer, CBRS_ALIGN_BOTTOM);
        } else {
            pFrame->DockPane(&hostFileExplorer);
        }
        out.pFileExplorer = &hostFileExplorer;
    }

    hostWorkflow.SetDarkTheme(darkTheme);
    if (hostWorkflow.Create(_T("工作流程"), pFrame, CRect(0, 0, rightW, wfH), TRUE, ID_PANE_WORKFLOW, rightStyle)) {
        hostWorkflow.SetMinSize(CSize(detail::dpi_scale(260, hWndFrame), detail::dpi_scale(180, hWndFrame)));
        hostWorkflow.EnableDocking(CBRS_ALIGN_ANY);
        if (pWorkflowWnd) {
            if (!::IsWindow(pWorkflowWnd->GetSafeHwnd())) pWorkflowWnd->CreatePaneWnd(&hostWorkflow, ID_PANE_WORKFLOW);
            pWorkflowWnd->SetNotifyTarget(pFrame);
            pWorkflowWnd->SetDarkTheme(darkTheme);
            hostWorkflow.SetChild(pWorkflowWnd);
            hostWorkflow.SetThemeCallback([pWorkflowWnd](bool dark) {
                pWorkflowWnd->SetDarkTheme(dark);
            });
        }
        pFrame->DockPane(&hostWorkflow);
        out.pWorkflow = &hostWorkflow;
    }

    hostResults.SetDarkTheme(darkTheme);
    if (hostResults.Create(_T("结果管理器"), pFrame, CRect(0, 0, rightW, resH), TRUE, ID_PANE_RESULTS, rightStyle)) {
        hostResults.SetMinSize(CSize(detail::dpi_scale(260, hWndFrame), detail::dpi_scale(200, hWndFrame)));
        hostResults.EnableDocking(CBRS_ALIGN_ANY);
        if (pResultsWnd) {
            if (!::IsWindow(pResultsWnd->GetSafeHwnd())) pResultsWnd->CreatePaneWnd(&hostResults, ID_PANE_RESULTS);
            pResultsWnd->SetNotifyTarget(pFrame);
            pResultsWnd->SetDarkTheme(darkTheme);
            hostResults.SetChild(pResultsWnd);
            hostResults.SetThemeCallback([pResultsWnd](bool dark) {
                pResultsWnd->SetDarkTheme(dark);
            });
        }
        if (out.pWorkflow) {
            hostResults.DockToWindow(&hostWorkflow, CBRS_ALIGN_BOTTOM);
        } else {
            pFrame->DockPane(&hostResults);
        }
        out.pResults = &hostResults;
    }

    return out;
}

inline void ClearDockingCaches() {
    detail::clear_all_dock_caches();
    m11::font_pool::ClearFontCache();
}

} // namespace m11::ui
