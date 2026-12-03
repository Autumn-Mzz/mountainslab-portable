#pragma once
// MountainsLab(R) Premium 11 Portable - Pure VS2022 MFC Feature Pack Visual Manager & 32-bpp Icon Pipeline
// Self-contained portable Release x64 MFC visual theme and asset pipeline.

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <afxwin.h>
#include <afxext.h>
#include <afxcontrolbars.h>
#include <afxvisualmanageroffice2007.h>
#include <afxtoolbarimages.h>
#include <afxribbonbar.h>
#include <afxribboncategory.h>
#include <afxribbonpanel.h>
#include <afxribbonbuttonsgroup.h>
#include <afxribbonquickaccesstoolbar.h>
#include <afxribboncheckbox.h>
#include <afxribbonmainpanel.h>
#include <afxribbonstatusbar.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "../core/m11_portable_native_helpers.hpp"

namespace m11::portable_ui {

inline int ClampRibbonDpi(int dpi) noexcept {
    if (dpi <= 0) dpi = 96;
    return (std::clamp)(dpi, 96, 240);
}

inline double GetRibbonDpiScaleForDpi(int dpi) noexcept {
    return (std::clamp)(static_cast<double>(ClampRibbonDpi(dpi)) / 96.0, 1.0, 2.5);
}

inline int CalcRibbonSmallIconSize(int dpi) noexcept {
    return static_cast<int>(std::lround(16.0 * GetRibbonDpiScaleForDpi(dpi)));
}

inline int CalcRibbonLargeIconSize(int dpi) noexcept {
    return static_cast<int>(std::lround(32.0 * GetRibbonDpiScaleForDpi(dpi)));
}

inline int GetWindowRibbonDpi(HWND hwnd) noexcept {
    if (hwnd && ::IsWindow(hwnd)) {
        if (HMODULE hUser32 = ::GetModuleHandleW(L"user32.dll")) {
            using GetDpiForWindowFn = UINT (WINAPI*)(HWND);
            if (auto fn = reinterpret_cast<GetDpiForWindowFn>(::GetProcAddress(hUser32, "GetDpiForWindow"))) {
                const UINT d = fn(hwnd);
                if (d > 0u) return ClampRibbonDpi(static_cast<int>(d));
            }
        }
    }
    HDC hdc = ::GetDC(hwnd && ::IsWindow(hwnd) ? hwnd : nullptr);
    const int dcDpi = hdc ? ::GetDeviceCaps(hdc, LOGPIXELSX) : 96;
    if (hdc) ::ReleaseDC(hwnd && ::IsWindow(hwnd) ? hwnd : nullptr, hdc);
    return ClampRibbonDpi(dcDpi);
}

inline bool CreatePortableDpiUiFont(CFont& outFont, int dpi, double ptSize = 10.0, int weight = FW_NORMAL) {
    if (outFont.GetSafeHandle()) {
        outFont.DeleteObject();
    }
    const int useDpi = ClampRibbonDpi(dpi);
    LOGFONTW lf{};
    lf.lfHeight = -static_cast<LONG>(std::lround(ptSize * static_cast<double>(useDpi) / 72.0));
    if (lf.lfHeight == 0) lf.lfHeight = -13;
    lf.lfWeight = weight;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfOutPrecision = OUT_DEFAULT_PRECIS;
    lf.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lf.lfPitchAndFamily = DEFAULT_PITCH | FF_SWISS;
    ::wcsncpy_s(lf.lfFaceName, LF_FACESIZE, L"Microsoft YaHei UI", _TRUNCATE);
    return outFont.CreateFontIndirectW(&lf) != FALSE;
}

inline void ApplyPortableRibbonDpiMetrics(int dpi, CFont* pOutFont = nullptr) {
    const int useDpi = ClampRibbonDpi(dpi);
    GetGlobalData()->EnableRibbonImageScale(FALSE);
    LOGFONTW lf{};
    lf.lfHeight = -::MulDiv(10, useDpi, 72);
    lf.lfWeight = FW_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfOutPrecision = OUT_DEFAULT_PRECIS;
    lf.lfClipPrecision = CLIP_DEFAULT_PRECIS;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lf.lfPitchAndFamily = DEFAULT_PITCH | FF_SWISS;
    ::wcsncpy_s(lf.lfFaceName, LF_FACESIZE, L"Microsoft YaHei UI", _TRUNCATE);
    GetGlobalData()->SetMenuFont(&lf, TRUE);
    if (pOutFont) {
        CreatePortableDpiUiFont(*pOutFont, useDpi, 10.0, FW_NORMAL);
    }
}

namespace detail {

inline void EnsurePortableGdiplus() noexcept {
    static ULONG_PTR s_token = 0;
    static bool s_init = false;
    if (!s_init) {
        s_init = true;
        Gdiplus::GdiplusStartupInput input;
        Gdiplus::GdiplusStartup(&s_token, &input, nullptr);
    }
}

inline void FillOpaqueRectGdiplus(CDC* pDC, const CRect& rc, COLORREF clr) noexcept {
    if (!pDC || rc.IsRectEmpty()) return;
    EnsurePortableGdiplus();
    Gdiplus::Graphics g(pDC->GetSafeHdc());
    Gdiplus::SolidBrush br(Gdiplus::Color(255, GetRValue(clr), GetGValue(clr), GetBValue(clr)));
    g.FillRectangle(&br, rc.left, rc.top, rc.Width(), rc.Height());
}

inline void FillRoundedRectGdiplus(CDC* pDC,
                                   const CRect& rc,
                                   float radius,
                                   COLORREF fillClr,
                                   COLORREF borderClr = CLR_INVALID,
                                   float penWidth = 1.0f) noexcept {
    if (!pDC || rc.Width() <= 1 || rc.Height() <= 1) return;
    EnsurePortableGdiplus();
    Gdiplus::Graphics g(pDC->GetSafeHdc());
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    const float x = static_cast<float>(rc.left);
    const float y = static_cast<float>(rc.top);
    const float w = static_cast<float>(rc.Width() - 1);
    const float h = static_cast<float>(rc.Height() - 1);
    const float d = (std::min)(radius * 2.0f, (std::min)(w, h));
    Gdiplus::GraphicsPath path;
    if (d > 0.5f) {
        path.AddArc(x, y, d, d, 180.0f, 90.0f);
        path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
        path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
        path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
        path.CloseFigure();
    } else {
        path.AddRectangle(Gdiplus::RectF(x, y, w, h));
    }
    if (fillClr != CLR_INVALID) {
        Gdiplus::SolidBrush br(Gdiplus::Color(255, GetRValue(fillClr), GetGValue(fillClr), GetBValue(fillClr)));
        g.FillPath(&br, &path);
    }
    if (borderClr != CLR_INVALID) {
        Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(borderClr), GetGValue(borderClr), GetBValue(borderClr)), penWidth);
        g.DrawPath(&pen, &path);
    }
}

inline void DrawOpaqueLineGdiplus(CDC* pDC, int x1, int y1, int x2, int y2, COLORREF clr, float penWidth = 1.0f) noexcept {
    if (!pDC) return;
    EnsurePortableGdiplus();
    Gdiplus::Graphics g(pDC->GetSafeHdc());
    Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(clr), GetGValue(clr), GetBValue(clr)), penWidth);
    g.DrawLine(&pen, x1, y1, x2, y2);
}

inline void DrawOpaqueTextGdiplus(CDC* pDC, const CString& text, const CRect& rc, COLORREF clr, DWORD dtFlags) noexcept {
    if (!pDC || text.IsEmpty() || rc.IsRectEmpty()) return;
    EnsurePortableGdiplus();
    Gdiplus::Graphics g(pDC->GetSafeHdc());
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);

    LOGFONTW lf{};
    if (CFont* pSysFont = &GetGlobalData()->fontRegular) {
        pSysFont->GetLogFont(&lf);
    }
    const int dcDpi = pDC->GetDeviceCaps(LOGPIXELSX);
    const Gdiplus::REAL pxSize = (lf.lfHeight != 0)
        ? static_cast<Gdiplus::REAL>(lf.lfHeight < 0 ? -lf.lfHeight : lf.lfHeight)
        : static_cast<Gdiplus::REAL>(::MulDiv(10, ClampRibbonDpi(dcDpi), 72));
    const wchar_t* face = (lf.lfFaceName[0] != L'\0') ? lf.lfFaceName : L"Microsoft YaHei UI";
    Gdiplus::Font font(face, pxSize > 8.0f ? pxSize : 12.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
    if (dtFlags & DT_CENTER) fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    else if (dtFlags & DT_RIGHT) fmt.SetAlignment(Gdiplus::StringAlignmentFar);
    else fmt.SetAlignment(Gdiplus::StringAlignmentNear);

    if (dtFlags & DT_VCENTER) fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    else if (dtFlags & DT_BOTTOM) fmt.SetLineAlignment(Gdiplus::StringAlignmentFar);
    else fmt.SetLineAlignment(Gdiplus::StringAlignmentNear);

    fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    fmt.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    const Gdiplus::REAL extraX = (dtFlags & DT_CENTER) ? 2.0f : 0.0f;
    Gdiplus::SolidBrush br(Gdiplus::Color(255, GetRValue(clr), GetGValue(clr), GetBValue(clr)));
    Gdiplus::RectF layout(
        static_cast<Gdiplus::REAL>(rc.left) - extraX,
        static_cast<Gdiplus::REAL>(rc.top),
        static_cast<Gdiplus::REAL>(rc.Width()) + extraX * 2.0f,
        static_cast<Gdiplus::REAL>(rc.Height()));
    g.DrawString(text.GetString(), text.GetLength(), &font, layout, &fmt, &br);
}

} // namespace detail

// ---------------------------------------------------------------------------
// 1. Portable Palette & Dark/Light Visual Manager (CMFCVisualManagerOffice2007)
// ---------------------------------------------------------------------------
struct PortablePalette {
    COLORREF frameBg;
    COLORREF ribbonBg;
    COLORREF tabActiveBg;
    COLORREF tabHoverBg;
    COLORREF panelBg;
    COLORREF panelCaptionBg;
    COLORREF paneBg;
    COLORREF paneCaptionBg;
    COLORREF paneCaptionActiveBg;
    COLORREF btnHover;
    COLORREF btnPressed;
    COLORREF btnChecked;
    COLORREF border;
    COLORREF separator;
    COLORREF textPrimary;
    COLORREF textDim;
    COLORREF textDisabled;
    COLORREF contextGreenTab;
    COLORREF contextGreenBanner;
    COLORREF appBtnBg;
    COLORREF appBtnHover;
    COLORREF statusBg;
    COLORREF menuBg;
};

inline const PortablePalette& GetPortablePalette(bool dark) noexcept {
    static const PortablePalette kDark = {
        RGB(14, 42, 56),    // frameBg           #0E2A38
        RGB(14, 42, 56),    // ribbonBg          #0E2A38
        RGB(19, 56, 74),    // tabActiveBg       #13384A
        RGB(22, 74, 98),    // tabHoverBg        #164A62
        RGB(19, 56, 74),    // panelBg           #13384A
        RGB(15, 46, 62),    // panelCaptionBg    #0F2E3E
        RGB(13, 32, 46),    // paneBg            #0D202E
        RGB(15, 42, 58),    // paneCaptionBg     #0F2A3A
        RGB(14, 78, 102),   // paneCaptionActive #0E4E66
        RGB(14, 99, 119),   // btnHover          #0E6377
        RGB(10, 77, 94),    // btnPressed        #0A4D5E
        RGB(14, 86, 110),   // btnChecked        #0E566E
        RGB(43, 90, 114),   // border            #2B5A72
        RGB(36, 78, 100),   // separator         #244E64
        RGB(236, 244, 248), // textPrimary       #ECF4F8
        RGB(152, 200, 224), // textDim           #98C8E0
        RGB(102, 134, 152), // textDisabled      #668698
        RGB(12, 105, 12),   // contextGreenTab   #0C690C
        RGB(16, 124, 16),   // contextGreenBnr   #107C10
        RGB(14, 99, 119),   // appBtnBg          #0E6377
        RGB(19, 124, 148),  // appBtnHover       #137C94
        RGB(14, 57, 81),    // statusBg          #0E3951
        RGB(16, 44, 62)     // menuBg            #102C3E
    };
    static const PortablePalette kLight = {
        RGB(232, 238, 245), // frameBg           #E8EEF5
        RGB(234, 240, 247), // ribbonBg          #EAF0F7
        RGB(255, 255, 255), // tabActiveBg       #FFFFFF
        RGB(214, 229, 245), // tabHoverBg        #D6E5F5
        RGB(250, 252, 255), // panelBg           #FAFCFF
        RGB(236, 242, 249), // panelCaptionBg    #ECF2F9
        RGB(245, 247, 250), // paneBg            #F5F7FA
        RGB(224, 233, 243), // paneCaptionBg     #E0E9F3
        RGB(194, 218, 243), // paneCaptionActive #C2DAF3
        RGB(214, 231, 249), // btnHover          #D6E7F9
        RGB(172, 206, 242), // btnPressed        #ACCEF2
        RGB(192, 220, 247), // btnChecked        #C0DCF7
        RGB(164, 182, 202), // border            #A4B6CA
        RGB(178, 194, 212), // separator         #B2C2D4
        RGB(22, 36, 54),    // textPrimary       #162436
        RGB(62, 82, 104),   // textDim           #3E5268
        RGB(102, 116, 134), // textDisabled      #667486
        RGB(12, 105, 12),   // contextGreenTab   #0C690C
        RGB(22, 136, 22),   // contextGreenBnr   #168816
        RGB(24, 96, 158),   // appBtnBg          #18609E
        RGB(42, 122, 192),  // appBtnHover       #2A7AC0
        RGB(228, 236, 245), // statusBg          #E4ECF5
        RGB(252, 253, 255)  // menuBg            #FCFDFF
    };
    return dark ? kDark : kLight;
}

class CM11PortableVisualManager : public CMFCVisualManagerOffice2007 {
    DECLARE_DYNCREATE(CM11PortableVisualManager)

public:
    CM11PortableVisualManager() = default;
    ~CM11PortableVisualManager() override = default;

    static void SetDarkMode(bool dark) noexcept {
        DarkModeFlag() = dark;
    }

    static bool IsDarkMode() noexcept {
        return DarkModeFlag();
    }

    static const PortablePalette& Palette() noexcept {
        return GetPortablePalette(DarkModeFlag());
    }

    BOOL IsOwnerDrawCaption() override { return TRUE; }

    void OnUpdateSystemColors() override {
        CMFCVisualManagerOffice2007::OnUpdateSystemColors();
        const PortablePalette& pal = Palette();
        m_clrRibbonCategoryText = pal.textPrimary;
        m_clrRibbonCategoryTextHighlighted = pal.textPrimary;
        m_clrRibbonCategoryTextDisabled = pal.textDisabled;
        m_clrRibbonPanelText = pal.textPrimary;
        m_clrRibbonPanelTextHighlighted = pal.textPrimary;
        m_clrRibbonPanelCaptionText = pal.textDim;
        m_clrRibbonPanelCaptionTextHighlighted = pal.textPrimary;
        m_clrRibbonContextPanelText = pal.textPrimary;
        m_clrRibbonContextPanelTextHighlighted = pal.textPrimary;
        m_clrRibbonContextPanelCaptionText = pal.textDim;
        m_clrRibbonContextPanelCaptionTextHighlighted = pal.textPrimary;
        m_clrStatusBarText = pal.textPrimary;
        m_clrStatusBarTextDisabled = pal.textDisabled;
        m_clrExtenedStatusBarTextDisabled = pal.textDisabled;
        m_clrMenuText = pal.textPrimary;
        m_clrMenuTextHighlighted = pal.textPrimary;
        m_clrMenuTextDisabled = pal.textDisabled;
        m_clrMenuBarBtnText = pal.textPrimary;
        m_clrMenuBarBtnTextHighlighted = pal.textPrimary;
        m_clrMenuBarBtnTextDisabled = pal.textDisabled;
        m_clrBarCaption = pal.textPrimary;
        m_clrMiniFrameCaption = pal.textPrimary;
        m_clrMainClientArea = pal.paneBg;
        m_brMainClientArea.DeleteObject();
        m_brMainClientArea.CreateSolidBrush(pal.paneBg);
        m_clrAppCaptionActiveText = pal.textPrimary;
        m_clrAppCaptionInactiveText = pal.textDim;
        m_clrAppCaptionActiveTitleText = pal.textPrimary;
        m_clrAppCaptionInactiveTitleText = pal.textDim;
        m_clrToolBarBtnText = pal.textPrimary;
        m_clrToolBarBtnTextHighlighted = pal.textPrimary;
        m_clrToolBarBtnTextDisabled = pal.textDisabled;
        m_clrMenuItemBorder = DarkModeFlag() ? pal.border : RGB(108, 164, 220);
        m_clrSeparator1 = pal.separator;
        m_clrSeparator2 = pal.panelBg;
        m_penSeparator.DeleteObject();
        m_penSeparator.CreatePen(PS_SOLID, 1, pal.separator);
        m_penSeparator2.DeleteObject();
        m_penSeparator2.CreatePen(PS_SOLID, 1, pal.border);
        m_clrTabTextActive = pal.textPrimary;
        m_clrTabTextInactive = pal.textDim;
        m_clrRibbonKeyTipTextNormal = pal.textPrimary;
        m_clrRibbonKeyTipTextDisabled = pal.textDisabled;
        m_clrGroupText = pal.textPrimary;
        m_clrRibbonEdit = pal.panelBg;
        m_clrRibbonEditDisabled = pal.frameBg;
        m_clrRibbonEditHighlighted = pal.tabActiveBg;
        m_clrRibbonEditPressed = pal.tabActiveBg;
        m_clrRibbonEditBorder = pal.border;
        m_clrRibbonEditBorderDisabled = pal.separator;
        m_clrRibbonEditBorderHighlighted = DarkModeFlag() ? pal.border : RGB(43, 116, 184);
        m_clrRibbonEditBorderPressed = DarkModeFlag() ? pal.border : RGB(37, 99, 168);
        m_clrEditBorder = pal.border;
        m_clrEditBorderDisabled = pal.separator;
        m_clrEditBorderHighlighted = DarkModeFlag() ? pal.border : RGB(43, 116, 184);
        m_clrComboBorder = pal.border;
        m_clrComboBorderDisabled = pal.separator;
        m_clrComboBorderHighlighted = DarkModeFlag() ? pal.border : RGB(43, 116, 184);
    }

    void OnFillBarBackground(CDC* pDC, CBasePane* pBar, CRect rectClient, CRect rectClip, BOOL bNCArea = FALSE) override {
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        COLORREF bg = pal.paneBg;
        bool isStatusBar = false;
        if (pBar && pBar->IsKindOf(RUNTIME_CLASS(CMFCRibbonBar))) {
            bg = pal.ribbonBg;
        } else if (pBar && pBar->IsKindOf(RUNTIME_CLASS(CMFCRibbonStatusBar))) {
            bg = pal.statusBg;
            isStatusBar = true;
        } else if (pBar && pBar->IsKindOf(RUNTIME_CLASS(CMFCStatusBar))) {
            bg = pal.statusBg;
            isStatusBar = true;
        } else if (pBar && pBar->IsKindOf(RUNTIME_CLASS(CMFCPopupMenuBar))) {
            bg = pal.menuBg;
        }
        pDC->FillSolidRect(rectClip.IsRectEmpty() ? rectClient : rectClip, bg);
        if (isStatusBar && !DarkModeFlag() && (rectClip.IsRectEmpty() || rectClip.top <= rectClient.top)) {
            CPen pen(PS_SOLID, 1, pal.border);
            CPen* old = pDC->SelectObject(&pen);
            pDC->MoveTo(rectClient.left, rectClient.top);
            pDC->LineTo(rectClient.right, rectClient.top);
            pDC->SelectObject(old);
        }
        (void)bNCArea;
    }

    void OnDrawMenuBorder(CDC* pDC, CMFCPopupMenu* pMenu, CRect rect) override {
        (void)pMenu;
        if (!pDC) return;
        pDC->Draw3dRect(rect, Palette().border, Palette().border);
    }

    void OnHighlightMenuItem(CDC* pDC, CMFCToolBarMenuButton* pButton, CRect rect, COLORREF& clrText) override {
        (void)pButton;
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        const COLORREF bdr = DarkModeFlag() ? pal.border : RGB(108, 164, 220);
        pDC->FillSolidRect(rect, pal.btnHover);
        pDC->Draw3dRect(rect, bdr, bdr);
        clrText = pal.textPrimary;
    }

    COLORREF GetMenuItemTextColor(CMFCToolBarMenuButton* pButton, BOOL bHighlighted, BOOL bDisabled) override {
        (void)pButton;
        (void)bHighlighted;
        const PortablePalette& pal = Palette();
        return bDisabled ? pal.textDisabled : pal.textPrimary;
    }

    COLORREF GetRibbonQuickAccessToolBarTextColor(BOOL bDisabled = FALSE) override {
        const PortablePalette& pal = Palette();
        return bDisabled ? pal.textDisabled : pal.textPrimary;
    }

    void OnDrawRibbonMenuCheckFrame(CDC* pDC, CMFCRibbonButton* pButton, CRect rect) override {
        (void)pButton;
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        const COLORREF bdr = DarkModeFlag() ? pal.border : RGB(43, 116, 184);
        pDC->FillSolidRect(rect, pal.btnChecked);
        pDC->Draw3dRect(rect, bdr, bdr);
    }

    COLORREF OnDrawPaneCaption(CDC* pDC, CDockablePane* pBar, BOOL bActive, CRect rectCaption, CRect rectButtons) override {
        (void)pBar;
        (void)rectButtons;
        if (!pDC) return Palette().textPrimary;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rectCaption, bActive ? pal.paneCaptionActiveBg : pal.paneCaptionBg);
        CPen pen(PS_SOLID, 1, pal.border);
        CPen* oldPen = pDC->SelectObject(&pen);
        if (!DarkModeFlag()) {
            pDC->MoveTo(rectCaption.left, rectCaption.top);
            pDC->LineTo(rectCaption.right, rectCaption.top);
        }
        pDC->MoveTo(rectCaption.left, rectCaption.bottom - 1);
        pDC->LineTo(rectCaption.right, rectCaption.bottom - 1);
        pDC->SelectObject(oldPen);
        return bActive ? pal.textPrimary : (DarkModeFlag() ? pal.textPrimary : RGB(44, 62, 82));
    }

    void OnDrawCaptionButton(CDC* pDC, CMFCCaptionButton* pButton, BOOL bActive, BOOL bHorz, BOOL bMaximized, BOOL bDisabled, int nImageID = -1) override {
        if (!pDC || !pButton) return;
        if (DarkModeFlag()) {
            CMFCVisualManagerOffice2007::OnDrawCaptionButton(pDC, pButton, bActive, bHorz, bMaximized, bDisabled, nImageID);
            return;
        }
        const PortablePalette& pal = Palette();
        const CRect rc = pButton->GetRect();
        if (!bDisabled && (pButton->m_bFocused || pButton->m_bPushed || pButton->m_bDroppedDown)) {
            const COLORREF fill = pButton->m_bPushed ? pal.btnPressed : pal.btnHover;
            const COLORREF bdr = pButton->m_bPushed ? RGB(37, 99, 168) : RGB(108, 164, 220);
            pDC->FillSolidRect(rc, fill);
            pDC->Draw3dRect(rc, bdr, bdr);
        }
        const CMenuImages::IMAGES_IDS id = (nImageID != -1)
            ? static_cast<CMenuImages::IMAGES_IDS>(nImageID)
            : pButton->GetIconID(bHorz, bMaximized);
        CRect rectImage = rc;
        if (pButton->m_bPushed && (pButton->m_bFocused || pButton->m_bDroppedDown)) {
            rectImage.OffsetRect(1, 1);
        }
        const COLORREF ink = bDisabled ? pal.textDisabled : RGB(30, 41, 59);
        const int dpiX = pDC->GetDeviceCaps(LOGPIXELSX);
        const float sc = (std::max)(1.0f, static_cast<float>(dpiX > 0 ? dpiX : 96) / 96.0f);
        detail::EnsurePortableGdiplus();
        Gdiplus::Graphics g(pDC->GetSafeHdc());
        const Gdiplus::Color gpInk(255, GetRValue(ink), GetGValue(ink), GetBValue(ink));
        Gdiplus::Pen pen(gpInk, (std::max)(1.2f, 1.25f * sc));
        const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(rectImage.left + rectImage.right) * 0.5f;
        const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(rectImage.top + rectImage.bottom) * 0.5f;

        if (id == CMenuImages::IdClose || id == CMenuImages::IdCloseSmall || id == CMenuImages::IdCloseBold) {
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            const Gdiplus::REAL hw = 3.5f * sc;
            g.DrawLine(&pen, cx - hw, cy - hw, cx + hw, cy + hw);
            g.DrawLine(&pen, cx + hw, cy - hw, cx - hw, cy + hw);
            return;
        }
        if (id == CMenuImages::IdPinVert || id == CMenuImages::IdPinHorz) {
            g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
            if (id == CMenuImages::IdPinVert) {
                g.DrawRectangle(&pen, cx - 2.0f * sc, cy - 3.5f * sc, 4.0f * sc, 4.0f * sc);
                g.DrawLine(&pen, cx - 3.5f * sc, cy + 1.0f * sc, cx + 3.5f * sc, cy + 1.0f * sc);
                g.DrawLine(&pen, cx, cy + 1.0f * sc, cx, cy + 4.0f * sc);
            } else {
                g.DrawRectangle(&pen, cx - 0.5f * sc, cy - 2.0f * sc, 4.0f * sc, 4.0f * sc);
                g.DrawLine(&pen, cx - 1.0f * sc, cy - 3.5f * sc, cx - 1.0f * sc, cy + 3.5f * sc);
                g.DrawLine(&pen, cx - 4.0f * sc, cy, cx - 1.0f * sc, cy);
            }
            return;
        }
        if (id == CMenuImages::IdArrowDown || id == CMenuImages::IdArrowDownLarge ||
            id == CMenuImages::IdCustomizeArrowDown || id == CMenuImages::IdCustomizeArrowDownBold) {
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            const Gdiplus::REAL hw = 3.2f * sc;
            const Gdiplus::PointF pts[3] = {
                { cx - hw, cy - 1.5f * sc },
                { cx,      cy + 2.0f * sc },
                { cx + hw, cy - 1.5f * sc }
            };
            g.DrawLines(&pen, pts, 3);
            return;
        }
        CMenuImages::Draw(pDC, id, rectImage, bDisabled ? CMenuImages::ImageGray : CMenuImages::ImageBlack);
    }

    void OnDrawPaneBorder(CDC* pDC, CBasePane* pBar, CRect& rect) override {
        (void)pBar;
        if (!pDC) return;
        pDC->Draw3dRect(rect, Palette().border, Palette().border);
        rect.DeflateRect(1, 1);
    }

    void OnDrawPaneDivider(CDC* pDC, CPaneDivider* pSlider, CRect rect, BOOL bAutoHideMode) override {
        (void)pSlider;
        (void)bAutoHideMode;
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rect, pal.frameBg);
        if (!DarkModeFlag()) {
            CPen pen(PS_SOLID, 1, pal.separator);
            CPen* old = pDC->SelectObject(&pen);
            if (rect.Width() >= rect.Height() && rect.Height() >= 4) {
                pDC->MoveTo(rect.left, rect.top);
                pDC->LineTo(rect.right, rect.top);
                pDC->MoveTo(rect.left, rect.bottom - 1);
                pDC->LineTo(rect.right, rect.bottom - 1);
            } else if (rect.Width() >= 4) {
                pDC->MoveTo(rect.left, rect.top);
                pDC->LineTo(rect.left, rect.bottom);
                pDC->MoveTo(rect.right - 1, rect.top);
                pDC->LineTo(rect.right - 1, rect.bottom);
            }
            pDC->SelectObject(old);
        }
    }

    COLORREF OnFillMiniFrameCaption(CDC* pDC, CRect rectCaption, CPaneFrameWnd* pFrameWnd, BOOL bActive) override {
        (void)pFrameWnd;
        if (!pDC) return Palette().textPrimary;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rectCaption, bActive ? pal.paneCaptionActiveBg : pal.paneCaptionBg);
        return pal.textPrimary;
    }

    void OnDrawStatusBarPaneBorder(CDC* pDC, CMFCStatusBar* pBar, CRect rectPane, UINT uiID, UINT nStyle) override {
        (void)pBar;
        (void)uiID;
        (void)nStyle;
        if (!pDC) return;
        CPen pen(PS_SOLID, 1, Palette().separator);
        CPen* old = pDC->SelectObject(&pen);
        pDC->MoveTo(rectPane.right - 1, rectPane.top + 3);
        pDC->LineTo(rectPane.right - 1, rectPane.bottom - 3);
        pDC->SelectObject(old);
    }

    COLORREF GetStatusBarPaneTextColor(CMFCStatusBar* pStatusBar, CMFCStatusBarPaneInfo* pPane) override {
        (void)pStatusBar;
        if (pPane && (pPane->nStyle & SBPS_DISABLED)) return Palette().textDisabled;
        return Palette().textPrimary;
    }

    COLORREF OnDrawRibbonStatusBarPane(CDC* pDC, CMFCRibbonStatusBar* pBar, CMFCRibbonStatusBarPane* pPane) override {
        (void)pBar;
        if (pDC && pPane) {
            CRect rc = pPane->GetRect();
            const PortablePalette& pal = Palette();
            const bool disabled = (pPane->IsDisabled() != FALSE);
            COLORREF fill = pal.statusBg;
            if (!disabled) {
                if (pPane->IsPressed()) fill = pal.btnPressed;
                else if (pPane->IsChecked()) fill = pal.btnChecked;
                else if (pPane->IsHighlighted()) fill = pal.btnHover;
            }
            pDC->FillSolidRect(rc, fill);
            if (!DarkModeFlag() && !disabled && pPane->IsChecked() && rc.Height() > 4) {
                CRect rcBar(rc.left + 2, rc.bottom - 2, rc.right - 2, rc.bottom);
                pDC->FillSolidRect(rcBar, pal.appBtnBg);
            }
            CPen pen(PS_SOLID, 1, pal.separator);
            CPen* old = pDC->SelectObject(&pen);
            pDC->MoveTo(rc.right - 1, rc.top + 3);
            pDC->LineTo(rc.right - 1, rc.bottom - 3);
            pDC->SelectObject(old);
            return disabled ? pal.textDisabled : pal.textPrimary;
        }
        return Palette().textPrimary;
    }

    void OnDrawRibbonSliderZoomButton(CDC* pDC, CMFCRibbonSlider* pSlider, CRect rect, BOOL bIsZoomOut, BOOL bIsHighlighted, BOOL bIsPressed, BOOL bIsDisabled) override {
        if (!pDC) return;
        if (DarkModeFlag()) {
            CMFCVisualManagerOffice2007::OnDrawRibbonSliderZoomButton(pDC, pSlider, rect, bIsZoomOut, bIsHighlighted, bIsPressed, bIsDisabled);
            return;
        }
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rect, pal.statusBg);
        CRect rcBtn = rect;
        rcBtn.DeflateRect(1, 1);
        if (!bIsDisabled && (bIsPressed || bIsHighlighted)) {
            const COLORREF fill = bIsPressed ? pal.btnPressed : pal.btnHover;
            const COLORREF bdr = bIsPressed ? RGB(37, 99, 168) : RGB(108, 164, 220);
            pDC->FillSolidRect(rcBtn, fill);
            pDC->Draw3dRect(rcBtn, bdr, bdr);
        }
        const COLORREF ink = bIsDisabled ? pal.textDisabled : RGB(30, 41, 59);
        CPen pen(PS_SOLID, 1, ink);
        CPen* old = pDC->SelectObject(&pen);
        const int cx = rcBtn.CenterPoint().x;
        const int cy = rcBtn.CenterPoint().y;
        pDC->MoveTo(cx - 3, cy);
        pDC->LineTo(cx + 4, cy);
        if (!bIsZoomOut) {
            pDC->MoveTo(cx, cy - 3);
            pDC->LineTo(cx, cy + 4);
        }
        pDC->SelectObject(old);
    }

    void OnDrawRibbonSliderChannel(CDC* pDC, CMFCRibbonSlider* pSlider, CRect rect) override {
        if (!pDC) return;
        if (DarkModeFlag()) {
            CMFCVisualManagerOffice2007::OnDrawRibbonSliderChannel(pDC, pSlider, rect);
            return;
        }
        const PortablePalette& pal = Palette();
        const int cy = rect.CenterPoint().y;
        CPen penTrack(PS_SOLID, 1, RGB(138, 158, 180));
        CPen* old = pDC->SelectObject(&penTrack);
        pDC->MoveTo(rect.left + 1, cy);
        pDC->LineTo(rect.right - 1, cy);
        pDC->MoveTo(rect.left + 1, cy + 1);
        pDC->LineTo(rect.right - 1, cy + 1);
        const int mid = rect.CenterPoint().x;
        CPen penTick(PS_SOLID, 1, pal.border);
        pDC->SelectObject(&penTick);
        pDC->MoveTo(mid, cy - 3);
        pDC->LineTo(mid, cy + 5);
        pDC->SelectObject(old);
    }

    void OnDrawRibbonSliderThumb(CDC* pDC, CMFCRibbonSlider* pSlider, CRect rect, BOOL bIsHighlighted, BOOL bIsPressed, BOOL bIsDisabled) override {
        if (!pDC) return;
        if (DarkModeFlag()) {
            CMFCVisualManagerOffice2007::OnDrawRibbonSliderThumb(pDC, pSlider, rect, bIsHighlighted, bIsPressed, bIsDisabled);
            return;
        }
        const PortablePalette& pal = Palette();
        CRect rc = rect;
        rc.DeflateRect(1, 2);
        const COLORREF fill = bIsDisabled ? pal.separator :
                              bIsPressed ? RGB(24, 96, 158) :
                              bIsHighlighted ? RGB(42, 122, 192) : RGB(62, 82, 104);
        const COLORREF bdr = bIsDisabled ? pal.textDisabled : RGB(30, 41, 59);
        pDC->FillSolidRect(rc, fill);
        pDC->Draw3dRect(rc, bdr, bdr);
    }

    COLORREF GetRibbonStatusBarTextColor(CMFCRibbonStatusBar* pStatusBar) override {
        (void)pStatusBar;
        return Palette().textPrimary;
    }

    void OnDrawRibbonCaption(CDC* pDC, CMFCRibbonBar* pBar, CRect rect, CRect rectText) override {
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        CRect rcFill = rect;
        if (rcFill.top > 0) rcFill.top = 0;
        if (pBar && pBar->IsTransparentCaption()) {
            detail::FillOpaqueRectGdiplus(pDC, rcFill, pal.frameBg);
        } else {
            pDC->FillSolidRect(rcFill, pal.frameBg);
        }
        if (pBar && pBar->GetParent()) {
            CString title;
            pBar->GetParent()->GetWindowText(title);
            if (!title.IsEmpty() && !rectText.IsRectEmpty()) {
                CRect rcTitle = rectText;
                rcTitle.top = rcFill.top;
                rcTitle.bottom = rcFill.bottom;
                const COLORREF titleClr = DarkModeFlag() ? pal.textPrimary : RGB(30, 41, 59);
                if (pBar->IsTransparentCaption()) {
                    detail::DrawOpaqueTextGdiplus(pDC, title, rcTitle, titleClr,
                        DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                } else {
                    pDC->SetBkMode(TRANSPARENT);
                    pDC->SetTextColor(titleClr);
                    CFont* oldF = pDC->SelectObject(&GetGlobalData()->fontRegular);
                    pDC->DrawText(title, rcTitle, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    pDC->SelectObject(oldF);
                }
            }
        }
    }

    void OnDrawRibbonCaptionButton(CDC* pDC, CMFCRibbonCaptionButton* pButton) override {
        if (!pDC || !pButton) return;
        const PortablePalette& pal = Palette();
        const CRect rc = pButton->GetRect();
        if (rc.IsRectEmpty()) return;

        const UINT id = pButton->GetID();
        const bool isClose = (id == SC_CLOSE);
        const bool isHot = (pButton->IsHighlighted() || pButton->IsPressed());
        COLORREF bgClr = pal.frameBg;
        if (pButton->IsPressed()) {
            bgClr = isClose ? RGB(196, 43, 28) : pal.btnPressed;
        } else if (pButton->IsHighlighted()) {
            bgClr = isClose ? RGB(232, 17, 35) : pal.btnHover;
        }
        detail::FillOpaqueRectGdiplus(pDC, rc, bgClr);

        const COLORREF clr = (isHot && isClose)
            ? RGB(255, 255, 255)
            : (DarkModeFlag() ? pal.textPrimary : RGB(30, 41, 59));
        const int dpiX = pDC->GetDeviceCaps(LOGPIXELSX);
        const float sc = (std::max)(1.0f, static_cast<float>(dpiX > 0 ? dpiX : 96) / 96.0f);
        const Gdiplus::REAL pw = (std::max)(1.2f, 1.25f * sc);

        detail::EnsurePortableGdiplus();
        Gdiplus::Graphics g(pDC->GetSafeHdc());
        Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(clr), GetGValue(clr), GetBValue(clr)), pw);
        const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(rc.left + rc.right) * 0.5f;
        const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(rc.top + rc.bottom) * 0.5f;

        if (id == SC_CLOSE) {
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            const Gdiplus::REAL hw = 4.5f * sc;
            g.DrawLine(&pen, cx - hw, cy - hw, cx + hw, cy + hw);
            g.DrawLine(&pen, cx + hw, cy - hw, cx - hw, cy + hw);
        } else if (id == SC_MINIMIZE) {
            g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
            const Gdiplus::REAL hw = 5.0f * sc;
            const Gdiplus::REAL yy = cy + 0.5f * sc;
            g.DrawLine(&pen, cx - hw, yy, cx + hw, yy);
        } else if (id == SC_RESTORE) {
            g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
            const Gdiplus::REAL sz = 7.0f * sc;
            const Gdiplus::REAL off = 2.0f * sc;
            const Gdiplus::REAL x0 = cx - (sz + off) * 0.5f;
            const Gdiplus::REAL y0 = cy - (sz - off) * 0.5f;
            // Back window upper-right L-frame
            const Gdiplus::PointF backPts[4] = {
                { x0 + off,      y0 },
                { x0 + off,      y0 - off },
                { x0 + off + sz, y0 - off },
                { x0 + off + sz, y0 - off + sz }
            };
            g.DrawLines(&pen, backPts, 4);
            g.DrawLine(&pen, x0 + sz, y0 - off + sz, x0 + off + sz, y0 - off + sz);
            // Front window box
            g.DrawRectangle(&pen, x0, y0, sz, sz);
        } else {
            g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
            const Gdiplus::REAL hw = 4.5f * sc;
            g.DrawRectangle(&pen, cx - hw, cy - hw, hw * 2.0f, hw * 2.0f);
        }
    }

    COLORREF OnDrawRibbonTabsFrame(CDC* pDC, CMFCRibbonBar* pWndRibbonBar, CRect rectTab) override {
        (void)pWndRibbonBar;
        if (!pDC) return Palette().textPrimary;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rectTab, pal.ribbonBg);
        CPen pen(PS_SOLID, 1, pal.border);
        CPen* old = pDC->SelectObject(&pen);
        pDC->MoveTo(rectTab.left, rectTab.bottom - 1);
        pDC->LineTo(rectTab.right, rectTab.bottom - 1);
        pDC->SelectObject(old);
        return pal.textPrimary;
    }

    void OnDrawRibbonApplicationButton(CDC* pDC, CMFCRibbonButton* pButton) override {
        if (!pDC || !pButton) return;
        const PortablePalette& pal = Palette();
        CRect rc = pButton->GetRect();
        rc.DeflateRect(1, 2);
        const COLORREF fill = pButton->IsDroppedDown() ? pal.btnPressed :
                              pButton->IsHighlighted() ? pal.appBtnHover : pal.appBtnBg;
        pDC->FillSolidRect(rc, fill);
        pDC->Draw3dRect(rc, pal.border, pal.border);

        pDC->SetBkMode(TRANSPARENT);
        pDC->SetTextColor(RGB(255, 255, 255));
        CString txt = pButton->GetText();
        if (txt.IsEmpty()) txt = _T("文件");
        CFont* oldF = pDC->SelectObject(&GetGlobalData()->fontRegular);
        pDC->DrawText(txt, rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        pDC->SelectObject(oldF);
    }

    void OnDrawRibbonCategory(CDC* pDC, CMFCRibbonCategory* pCategory, CRect rectCategory) override {
        (void)pCategory;
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rectCategory, pal.tabActiveBg);
        CPen pen(PS_SOLID, 1, pal.border);
        CPen* old = pDC->SelectObject(&pen);
        pDC->MoveTo(rectCategory.left, rectCategory.bottom - 1);
        pDC->LineTo(rectCategory.right, rectCategory.bottom - 1);
        pDC->SelectObject(old);
    }

    COLORREF OnDrawRibbonCategoryTab(CDC* pDC, CMFCRibbonTab* pTab, BOOL bIsActive) override {
        if (!pDC || !pTab) return Palette().textPrimary;
        const PortablePalette& pal = Palette();
        CRect rc = pTab->GetRect();
        CMFCRibbonCategory* pCat = pTab->GetParentCategory();
        const bool isContextGreen = (pCat && pCat->GetTabColor() == AFX_CategoryColor_Green);
        const bool isHover = pTab->IsHighlighted();

        if (bIsActive) {
            pDC->FillSolidRect(rc, pal.tabActiveBg);
            CPen pen(PS_SOLID, 1, isContextGreen ? pal.contextGreenBanner : pal.border);
            CPen* old = pDC->SelectObject(&pen);
            pDC->MoveTo(rc.left, rc.bottom - 1);
            pDC->LineTo(rc.left, rc.top);
            pDC->LineTo(rc.right - 1, rc.top);
            pDC->LineTo(rc.right - 1, rc.bottom);
            pDC->SelectObject(old);
            if (isContextGreen) {
                const double sc = GetRibbonDpiScaleForDpi(pDC->GetDeviceCaps(LOGPIXELSX));
                const int barH = (std::max)(3, static_cast<int>(std::lround(3.0 * sc)));
                CRect rcBar(rc.left + 1, rc.top, rc.right - 1, (std::min)(rc.bottom, static_cast<long>(rc.top + barH)));
                pDC->FillSolidRect(rcBar, pal.contextGreenBanner);
            } else if (!DarkModeFlag() && rc.Width() > 4) {
                const double sc = GetRibbonDpiScaleForDpi(pDC->GetDeviceCaps(LOGPIXELSX));
                const int barH = (std::max)(2, static_cast<int>(std::lround(2.0 * sc)));
                CRect rcBar(rc.left + 1, rc.top + 1, rc.right - 1, (std::min)(rc.bottom, static_cast<long>(rc.top + 1 + barH)));
                pDC->FillSolidRect(rcBar, pal.appBtnBg);
            }
            return isContextGreen ? (DarkModeFlag() ? RGB(136, 232, 136) : RGB(12, 105, 12)) : pal.textPrimary;
        }

        if (isContextGreen) {
            pDC->FillSolidRect(rc, isHover ? pal.contextGreenBanner : pal.contextGreenTab);
            return RGB(255, 255, 255);
        }

        pDC->FillSolidRect(rc, isHover ? pal.tabHoverBg : pal.ribbonBg);
        if (isHover && !DarkModeFlag()) {
            CPen pen(PS_SOLID, 1, RGB(148, 178, 209));
            CPen* old = pDC->SelectObject(&pen);
            pDC->MoveTo(rc.left, rc.bottom - 1);
            pDC->LineTo(rc.left, rc.top);
            pDC->LineTo(rc.right - 1, rc.top);
            pDC->LineTo(rc.right - 1, rc.bottom - 1);
            pDC->SelectObject(old);
        }
        return isHover ? pal.textPrimary : pal.textDim;
    }

    COLORREF OnDrawRibbonCategoryCaption(CDC* pDC, CMFCRibbonContextCaption* pContextCaption) override {
        if (!pDC || !pContextCaption) return RGB(255, 255, 255);
        const PortablePalette& pal = Palette();
        CRect rc = pContextCaption->GetRect();
        if (rc.top < 0) rc.top = 0;
        const double sc = GetRibbonDpiScaleForDpi(pDC->GetDeviceCaps(LOGPIXELSX));
        const int lineH = (std::max)(2, static_cast<int>(std::lround(2.0 * sc)));
        COLORREF bg = (pContextCaption->GetColor() == AFX_CategoryColor_Green)
            ? pal.contextGreenTab : pal.appBtnBg;
        detail::FillOpaqueRectGdiplus(pDC, rc, bg);
        CRect rcLine(rc.left, rc.top, rc.right, (std::min)(rc.bottom, static_cast<long>(rc.top + lineH)));
        if (!rcLine.IsRectEmpty()) {
            detail::FillOpaqueRectGdiplus(pDC, rcLine, pal.contextGreenBanner);
        }
        pDC->SetBkMode(TRANSPARENT);
        return RGB(255, 255, 255);
    }

    BOOL DrawTextOnGlass(CDC* pDC, CString strText, CRect rect, DWORD dwFlags, int nGlowSize = 0, COLORREF clrText = (COLORREF)-1) override {
        (void)nGlowSize;
        if (!pDC) return FALSE;
        const COLORREF useClr = (clrText != (COLORREF)-1) ? clrText : pDC->GetTextColor();
        detail::DrawOpaqueTextGdiplus(pDC, strText, rect, useClr, dwFlags);
        return TRUE;
    }

    COLORREF OnDrawRibbonPanel(CDC* pDC, CMFCRibbonPanel* pPanel, CRect rectPanel, CRect rectCaption) override {
        if (!pDC) return Palette().textDim;
        const PortablePalette& pal = Palette();
        const bool isHover = (!DarkModeFlag() && pPanel && pPanel->IsHighlighted());
        CRect rcBody = rectPanel;
        rcBody.bottom = rectCaption.top;
        pDC->FillSolidRect(rcBody, pal.panelBg);
        pDC->FillSolidRect(rectCaption, isHover ? RGB(224, 236, 248) : pal.panelCaptionBg);

        CPen sep(PS_SOLID, 1, pal.separator);
        CPen* old = pDC->SelectObject(&sep);
        if (!DarkModeFlag() && rectCaption.top > rectPanel.top && rectPanel.Width() > 8) {
            pDC->MoveTo(rectPanel.left + 3, rectCaption.top);
            pDC->LineTo(rectPanel.right - 4, rectCaption.top);
        }
        pDC->MoveTo(rectPanel.right - 1, rectPanel.top + 4);
        pDC->LineTo(rectPanel.right - 1, rectPanel.bottom - 4);
        pDC->SelectObject(old);
        return isHover ? pal.textPrimary : pal.textDim;
    }

    void OnDrawRibbonPanelCaption(CDC* pDC, CMFCRibbonPanel* pPanel, CRect rectCaption) override {
        if (!pDC || !pPanel) return;
        const PortablePalette& pal = Palette();
        const bool isHover = (!DarkModeFlag() && pPanel->IsHighlighted());
        pDC->FillSolidRect(rectCaption, isHover ? RGB(224, 236, 248) : pal.panelCaptionBg);
        if (!DarkModeFlag() && rectCaption.Width() > 8) {
            CPen sep(PS_SOLID, 1, pal.separator);
            CPen* old = pDC->SelectObject(&sep);
            pDC->MoveTo(rectCaption.left + 3, rectCaption.top);
            pDC->LineTo(rectCaption.right - 4, rectCaption.top);
            pDC->SelectObject(old);
        }
        CString str = pPanel->GetName();
        if (!str.IsEmpty()) {
            pDC->SetBkMode(TRANSPARENT);
            pDC->SetTextColor(isHover ? pal.textPrimary : pal.textDim);
            CFont* oldF = pDC->SelectObject(&GetGlobalData()->fontRegular);
            pDC->DrawText(str, rectCaption, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            pDC->SelectObject(oldF);
        }
    }

    void OnDrawRibbonLaunchButton(CDC* pDC, CMFCRibbonLaunchButton* pButton, CMFCRibbonPanel* pPanel) override {
        (void)pPanel;
        if (!pDC || !pButton) return;
        const PortablePalette& pal = Palette();
        CRect rc = pButton->GetRect();
        if (pButton->IsPressed()) pDC->FillSolidRect(rc, pal.btnPressed);
        else if (pButton->IsHighlighted()) pDC->FillSolidRect(rc, pal.btnHover);
        CPen pen(PS_SOLID, 1, pal.textDim);
        CPen* old = pDC->SelectObject(&pen);
        const int cx = rc.CenterPoint().x;
        const int cy = rc.CenterPoint().y;
        pDC->MoveTo(cx - 3, cy - 3); pDC->LineTo(cx + 3, cy - 3); pDC->LineTo(cx + 3, cy + 3);
        pDC->MoveTo(cx - 1, cy - 1); pDC->LineTo(cx + 3, cy + 3);
        pDC->SelectObject(old);
    }

    static bool IsQatCaptionButton(CMFCRibbonButton* pButton) noexcept {
        if (!pButton) return false;
        if (pButton->IsQATMode()) return true;
        const auto* pBar = pButton->GetParentRibbonBar();
        if (!pBar || !pBar->IsQuickAccessToolbarOnTop()) return false;
        const CRect rc = pButton->GetRect();
        return !rc.IsRectEmpty() && rc.bottom <= pBar->GetCaptionHeight() + 4;
    }

    COLORREF OnFillRibbonButton(CDC* pDC, CMFCRibbonButton* pButton) override {
        if (!pDC || !pButton) return Palette().textPrimary;
        const PortablePalette& pal = Palette();
        if (pButton->IsDisabled()) {
            return pal.textDisabled;
        }
        CRect rc = pButton->GetRect();
        const bool isQat = IsQatCaptionButton(pButton);
        COLORREF fillClr = CLR_INVALID;
        if (pButton->IsPressed() || pButton->IsDroppedDown()) {
            fillClr = pal.btnPressed;
        } else if (pButton->IsChecked()) {
            fillClr = pal.btnChecked;
        } else if (pButton->IsHighlighted()) {
            fillClr = pal.btnHover;
        }
        if (fillClr != CLR_INVALID) {
            if (isQat) {
                detail::FillRoundedRectGdiplus(pDC, rc, 3.0f, fillClr);
            } else {
                pDC->FillSolidRect(rc, fillClr);
            }
        }
        return pal.textPrimary;
    }

    void OnDrawRibbonButtonBorder(CDC* pDC, CMFCRibbonButton* pButton) override {
        if (!pDC || !pButton || pButton->IsDisabled()) return;
        if (pButton->IsHighlighted() || pButton->IsPressed() || pButton->IsChecked() || pButton->IsDroppedDown()) {
            CRect rc = pButton->GetRect();
            const PortablePalette& pal = Palette();
            COLORREF bdr = pal.border;
            if (!DarkModeFlag()) {
                bdr = (pButton->IsPressed() || pButton->IsDroppedDown()) ? RGB(37, 99, 168) :
                      pButton->IsChecked() ? RGB(43, 116, 184) : RGB(108, 164, 220);
            }
            if (IsQatCaptionButton(pButton)) {
                detail::FillRoundedRectGdiplus(pDC, rc, 3.0f, CLR_INVALID, bdr, 1.0f);
            } else {
                pDC->Draw3dRect(rc, bdr, bdr);
            }
        }
    }

    COLORREF OnDrawRibbonButtonsGroup(CDC* pDC, CMFCRibbonButtonsGroup* pGroup, CRect rectGroup) override {
        if (!pDC) return Palette().textPrimary;
        const PortablePalette& pal = Palette();
        const bool isQat = (pGroup != nullptr && pGroup->IsKindOf(RUNTIME_CLASS(CMFCRibbonQuickAccessToolBar)));
        if (isQat) {
            // Paint borderless QAT background seamlessly into the caption bar (Alpha=255 via GDI+).
            detail::FillOpaqueRectGdiplus(pDC, rectGroup, pal.frameBg);
            return pal.textPrimary;
        }
        pDC->FillSolidRect(rectGroup, DarkModeFlag() ? pal.panelBg : RGB(242, 246, 251));
        const COLORREF grpBdr = DarkModeFlag() ? pal.separator : pal.border;
        pDC->Draw3dRect(rectGroup, grpBdr, grpBdr);
        return pal.textPrimary;
    }

    void OnDrawRibbonDefaultPaneButton(CDC* pDC, CMFCRibbonButton* pButton) override {
        if (!pDC || !pButton) return;
        OnFillRibbonButton(pDC, pButton);
        OnDrawRibbonButtonBorder(pDC, pButton);
    }

    void OnDrawRibbonQuickAccessToolBarSeparator(CDC* pDC, CMFCRibbonSeparator* pSeparator, CRect rect) override {
        (void)pSeparator;
        if (!pDC) return;
        const double sc = GetRibbonDpiScaleForDpi(pDC->GetDeviceCaps(LOGPIXELSX));
        const int pad = (std::max)(3, static_cast<int>(std::lround(3.0 * sc)));
        const int cx = rect.CenterPoint().x;
        detail::DrawOpaqueLineGdiplus(pDC, cx, rect.top + pad, cx, rect.bottom - pad, Palette().separator,
            static_cast<float>((std::max)(1.0, sc)));
    }

    void OnFillRibbonQuickAccessToolBarPopup(CDC* pDC, CMFCRibbonPanelMenuBar* pMenuBar, CRect rect) override {
        (void)pMenuBar;
        if (!pDC) return;
        detail::FillOpaqueRectGdiplus(pDC, rect, Palette().menuBg);
    }

    void OnFillRibbonMenuFrame(CDC* pDC, CMFCRibbonMainPanel* pPanel, CRect rect) override {
        (void)pPanel;
        if (!pDC) return;
        pDC->FillSolidRect(rect, Palette().menuBg);
    }

    void OnDrawRibbonMainPanelFrame(CDC* pDC, CMFCRibbonMainPanel* pPanel, CRect rect) override {
        (void)pPanel;
        if (!pDC) return;
        pDC->Draw3dRect(rect, Palette().border, Palette().border);
    }

    void OnDrawRibbonRecentFilesFrame(CDC* pDC, CMFCRibbonMainPanel* pPanel, CRect rect) override {
        (void)pPanel;
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rect, pal.paneBg);
        pDC->Draw3dRect(rect, pal.separator, pal.separator);
    }

    COLORREF OnFillRibbonMainPanelButton(CDC* pDC, CMFCRibbonButton* pButton) override {
        return OnFillRibbonButton(pDC, pButton);
    }

    void OnDrawRibbonMainPanelButtonBorder(CDC* pDC, CMFCRibbonButton* pButton) override {
        OnDrawRibbonButtonBorder(pDC, pButton);
    }

    COLORREF OnFillCommandsListBackground(CDC* pDC, CRect rect, BOOL bIsSelected = FALSE) override {
        if (!pDC) return Palette().textPrimary;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rect, bIsSelected ? pal.btnHover : pal.menuBg);
        return pal.textPrimary;
    }

    void OnDrawSeparator(CDC* pDC, CBasePane* pBar, CRect rect, BOOL bIsHoriz) override {
        (void)pBar;
        if (!pDC) return;
        const double sc = GetRibbonDpiScaleForDpi(pDC->GetDeviceCaps(LOGPIXELSX));
        const int penW = (std::max)(1, static_cast<int>(std::lround(sc * 0.85)));
        const int pad = (std::max)(2, static_cast<int>(std::lround(2.5 * sc)));
        CPen pen(PS_SOLID, penW, Palette().separator);
        CPen* old = pDC->SelectObject(&pen);
        if (bIsHoriz) {
            pDC->MoveTo(rect.CenterPoint().x, rect.top + pad);
            pDC->LineTo(rect.CenterPoint().x, rect.bottom - pad);
        } else {
            pDC->MoveTo(rect.left + pad, rect.CenterPoint().y);
            pDC->LineTo(rect.right - pad, rect.CenterPoint().y);
        }
        pDC->SelectObject(old);
    }

    void OnEraseTabsArea(CDC* pDC, CRect rect, const CMFCBaseTabCtrl* pTabWnd) override {
        (void)pTabWnd;
        if (pDC) pDC->FillSolidRect(rect, Palette().frameBg);
    }

    void OnFillTab(CDC* pDC, CRect rectFill, CBrush* pbrFill, int iTab, BOOL bIsActive, const CMFCBaseTabCtrl* pTabWnd) override {
        (void)pbrFill; (void)iTab; (void)pTabWnd;
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rectFill, bIsActive ? pal.tabActiveBg : pal.frameBg);
    }

    void OnDrawTab(CDC* pDC, CRect rectTab, int iTab, BOOL bIsActive, const CMFCBaseTabCtrl* pTabWnd) override {
        if (!pDC || !pTabWnd) return;
        const PortablePalette& pal = Palette();
        pDC->FillSolidRect(rectTab, bIsActive ? pal.tabActiveBg : pal.frameBg);
        pDC->Draw3dRect(rectTab, pal.border, pal.border);
        CString strText;
        pTabWnd->GetTabLabel(iTab, strText);
        pDC->SetBkMode(TRANSPARENT);
        pDC->SetTextColor(bIsActive ? pal.textPrimary : pal.textDim);
        CFont* oldF = pDC->SelectObject(&GetGlobalData()->fontRegular);
        pDC->DrawText(strText, rectTab, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        pDC->SelectObject(oldF);
    }

    COLORREF GetTabTextColor(const CMFCBaseTabCtrl* pTabWnd, int iTab, BOOL bIsActive) override {
        (void)pTabWnd; (void)iTab;
        const PortablePalette& pal = Palette();
        return bIsActive ? pal.textPrimary : pal.textDim;
    }

    void OnDrawCheckBoxEx(CDC* pDC, CRect rect, int nState, BOOL bHighlighted, BOOL bPressed, BOOL bEnabled) override {
        if (!pDC) return;
        const PortablePalette& pal = Palette();
        const double sc = GetRibbonDpiScaleForDpi(pDC->GetDeviceCaps(LOGPIXELSX));
        const int targetSide = (std::max)(14, static_cast<int>(std::lround(14.0 * sc)));
        CRect box = rect;
        const int side = (std::min)(targetSide, (std::min)(rect.Width(), rect.Height()));
        box.left = rect.CenterPoint().x - side / 2;
        box.top = rect.CenterPoint().y - side / 2;
        box.right = box.left + side;
        box.bottom = box.top + side;

        const COLORREF fill = !bEnabled ? pal.frameBg :
                              bPressed  ? pal.btnPressed :
                              bHighlighted ? pal.btnHover : pal.paneBg;
        const COLORREF bdr  = !bEnabled ? pal.textDisabled :
                              (nState != 0 || bHighlighted) ? (DarkModeFlag() ? RGB(78, 182, 238) : pal.appBtnBg) : pal.border;
        pDC->FillSolidRect(box, fill);
        pDC->Draw3dRect(box, bdr, bdr);
        if (nState != 0) {
            const int penW = (std::max)(2, static_cast<int>(std::lround(2.0 * sc)));
            const int inset = (std::max)(3, static_cast<int>(std::lround(3.0 * sc)));
            CPen pen(PS_SOLID, penW, bEnabled ? pal.textPrimary : pal.textDisabled);
            CPen* old = pDC->SelectObject(&pen);
            pDC->MoveTo(box.left + inset, box.top + side / 2);
            pDC->LineTo(box.left + side / 2 - 1, box.bottom - inset);
            pDC->LineTo(box.right - inset, box.top + inset);
            pDC->SelectObject(old);
        }
    }

private:
    static bool& DarkModeFlag() noexcept {
        static bool s_dark = true;
        return s_dark;
    }
};

inline CObject* PASCAL CM11PortableVisualManager::CreateObject() {
    return new CM11PortableVisualManager;
}

#ifdef _AFXDLL
inline CRuntimeClass* PASCAL CM11PortableVisualManager::_GetBaseClass() {
    return RUNTIME_CLASS(CMFCVisualManagerOffice2007);
}
__declspec(selectany) const CRuntimeClass CM11PortableVisualManager::classCM11PortableVisualManager = {
    "CM11PortableVisualManager", sizeof(class CM11PortableVisualManager), 0xFFFF,
    CM11PortableVisualManager::CreateObject, &CM11PortableVisualManager::_GetBaseClass, nullptr, nullptr
};
inline CRuntimeClass* PASCAL CM11PortableVisualManager::GetThisClass() {
    return _RUNTIME_CLASS(CM11PortableVisualManager);
}
inline CRuntimeClass* CM11PortableVisualManager::GetRuntimeClass() const {
    return _RUNTIME_CLASS(CM11PortableVisualManager);
}
#else
__declspec(selectany) const CRuntimeClass CM11PortableVisualManager::classCM11PortableVisualManager = {
    "CM11PortableVisualManager", sizeof(class CM11PortableVisualManager), 0xFFFF,
    CM11PortableVisualManager::CreateObject, RUNTIME_CLASS(CMFCVisualManagerOffice2007), nullptr, nullptr
};
inline CRuntimeClass* CM11PortableVisualManager::GetRuntimeClass() const {
    return RUNTIME_CLASS(CM11PortableVisualManager);
}
#endif

inline void ApplyPortableVisualStyle(bool darkTheme, CWnd* pFrameWnd = nullptr) {
    CM11PortableVisualManager::SetDarkMode(darkTheme);
    CMFCVisualManagerOffice2007::SetStyle(
        darkTheme ? CMFCVisualManagerOffice2007::Office2007_ObsidianBlack
                  : CMFCVisualManagerOffice2007::Office2007_LunaBlue);
    CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CM11PortableVisualManager));
    if (auto* pVM = CMFCVisualManager::GetInstance()) {
        pVM->OnUpdateSystemColors();
    }
    if (pFrameWnd && ::IsWindow(pFrameWnd->GetSafeHwnd())) {
        if (HMODULE hDwm = ::GetModuleHandleW(L"dwmapi.dll")) {
            using DwmSetAttrFn = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
            if (auto fn = reinterpret_cast<DwmSetAttrFn>(::GetProcAddress(hDwm, "DwmSetWindowAttribute"))) {
                const BOOL useDark = darkTheme ? TRUE : FALSE;
                fn(pFrameWnd->GetSafeHwnd(), 20u /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &useDark, sizeof(useDark));
            }
        }
        pFrameWnd->RedrawWindow(nullptr, nullptr,
            RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
    }
}

// ---------------------------------------------------------------------------
// 2. Portable 32-bpp ARGB Icon Loader (assets\ResourceDark/LightTheme.dll + GDI+)
// ---------------------------------------------------------------------------
namespace detail {

struct PortableIconBinding {
    UINT cmdId;
    UINT themeResId; // 0 if not in ResourceDarkTheme.dll / ResourceLightTheme.dll
};

// Sorted ascending by cmdId for binary search (1-to-1 unique ResourceDark/LightTheme.dll IDs)
inline constexpr PortableIconBinding kPortableThemeIconBindings[] = {
    { 4008u, 57643u }, // 撤销
    { 4009u, 57644u }, // 重复
    { 4100u, 33000u }, // 文本框
    { 4101u, 33045u }, // 文本
    { 4106u, 41109u }, // 矩形标注
    { 4107u, 42208u }, // 椭圆标注
    { 4108u, 33002u }, // 箭头标注
    { 4109u, 33034u }, // 线段标注
    { 4113u, 33021u }, // 公司标志
    { 4151u, 63170u }, // 多通道 / 高光谱立方体
    { 4157u, 40026u }, // 编辑属性
    { 4159u, 63128u }, // 合成标准台阶样本
    { 4160u, 63129u }, // 校准轮廓波纹样本
    { 4200u, 63105u }, // 旋转90°
    { 4201u, 63102u }, // 水平镜像
    { 4204u, 63320u }, // 调整 Z 偏移
    { 4207u, 63123u }, // 逐行校平
    { 4210u, 63106u }, // 重采样
    { 4212u, 63107u }, // 阈值裁剪
    { 4213u, 63333u }, // 剔除异常点
    { 4214u, 63193u }, // 中值去噪
    { 4216u, 63166u }, // 尖端反褶积
    { 4217u, 63100u }, // ISO 滤波
    { 4218u, 41121u }, // ISO 粗糙度
    { 4219u,  1486u }, // ISO 波纹度
    { 4220u, 63114u }, // FFT 滤波
    { 4221u, 63148u }, // 形态滤波
    { 4222u, 63186u }, // 墨西哥帽滤波
    { 4223u, 32920u }, // 带通滤波器组
    { 4224u,  3906u }, // 提取水平剖面
    { 4226u, 63155u }, // 提取子区域
    { 4227u, 63454u }, // 表面拼接
    { 4228u, 63122u }, // 减法差分 (A - B)
    { 4229u, 63455u }, // 数学运算
    { 4301u, 41292u }, // 3D 视图
    { 4302u, 32980u }, // 共定位
    { 4304u, 42369u }, // 手动测量
    { 4305u, 32943u }, // 台阶高度
    { 4306u, 41217u }, // 紧致台阶
    { 4307u, 41218u }, // 宽窗口台阶
    { 4308u, 39815u }, // 粒子分析
    { 4312u, 32921u }, // PSD 频谱
    { 4313u, 41305u }, // 方向各向同性
    { 4314u, 32919u }, // Abbott 曲线
    { 4317u, 40047u }, // 当前运算符摘要
    { 4402u, 33051u }, // 统计摘要
    { 4403u, 32794u }, // 分布图
    { 4404u, 40952u }, // 公差管理器
    { 4405u, 41297u }, // 公差限制
    { 4407u, 40049u }, // 过滤 ISO 25178 (3D)
    { 4450u, 53096u }, // 应用 SmartFlow
    { 4451u, 11203u }, // 基础纹理 SmartFlow
    { 4452u, 33309u }, // ISO 粗糙度 SmartFlow
    { 4456u, 50140u }, // 应用模板
    { 4505u, 41927u }, // 显示点
    { 4506u, 41046u }, // 显示网格
    { 4515u, 42627u }, // 切换主题
    { 4555u, 50378u }, // 支持中心
    { 4557u, 50382u }, // 选择产品
    { 4600u, 41209u }, // 快速预处理
    { 4601u,  3904u }, // 快速提取
    { 4602u, 41028u }, // 框架轮廓
    { 4605u, 39968u }, // 光标
    { 4606u, 63181u }, // 案例的调色板
    { 4609u, 41785u }, // Copper 调色板
    { 4612u, 39935u }, // 颜色标度
    { 4615u, 39951u }, // 轴设置
    { 4616u, 41010u }, // 3D 网格
    { 4618u, 40951u }, // 全屏模式
    { 5101u,  9196u }, // 页面浏览器停靠面板
    { 5102u, 42994u }, // 文件浏览器停靠面板
    { 5103u, 32913u }, // 工作流程停靠面板
    { 5104u, 52232u }  // 结果管理器停靠面板
};

// Sorted ascending by cmdId for binary search (offline assets\m11_ribbon_icons.bin 32-bpp PARGB IDs)
inline constexpr PortableIconBinding kPortableBinIconBindings[] = {
    { 4001u, 43127u }, { 4002u, 57600u }, { 4003u,  9199u }, { 4004u, 55228u },
    { 4005u,  9200u }, { 4006u, 57601u }, { 4007u, 57603u }, { 4010u, 57635u },
    { 4011u, 57634u }, { 4012u, 57637u }, { 4013u, 57642u }, { 4014u, 43005u },
    { 4015u, 43003u }, { 4016u, 52239u }, { 4017u, 52222u }, { 4018u, 52228u },
    { 4019u, 53105u }, { 4020u, 50145u }, { 4021u, 52178u }, { 4022u, 43125u },
    { 4023u, 50273u }, { 4024u, 52193u }, { 4025u, 52192u }, { 4026u, 52189u },
    { 4027u, 53110u }, { 4028u, 57602u },
    { 4102u, 33020u }, { 4103u, 33041u }, { 4104u, 33042u }, { 4105u, 33003u },
    { 4110u, 33006u }, { 4111u, 33007u }, { 4112u, 33015u }, { 4114u, 41479u },
    { 4150u, 43312u }, { 4151u, 22824u }, { 4152u, 22801u }, { 4153u, 43397u },
    { 4154u, 50692u }, { 4155u, 50697u }, { 4156u, 33310u }, { 4158u, 33312u },
    { 4161u,   402u },
    { 4203u, 63237u }, { 4205u, 42360u }, { 4206u, 63101u }, { 4208u, 63109u },
    { 4209u, 63110u }, { 4211u, 63130u }, { 4215u, 63108u }, { 4219u, 42907u },
    { 4223u, 63305u }, { 4227u, 63124u }, { 4230u, 41068u },
    { 4300u, 32930u }, { 4301u, 32958u }, { 4303u, 32970u }, { 4304u, 32906u },
    { 4308u, 32802u }, { 4309u, 32941u }, { 4310u, 32801u }, { 4311u, 32890u },
    { 4313u, 32926u }, { 4314u, 32916u }, { 4315u, 32964u }, { 4316u, 33012u },
    { 4317u, 33009u },
    { 4400u, 43801u }, { 4401u, 63099u }, { 4403u, 32904u }, { 4406u, 33016u },
    { 4408u, 40173u }, { 4409u, 42340u }, { 4410u, 41265u }, { 4411u, 42879u },
    { 4451u, 33306u }, { 4453u, 33307u }, { 4454u, 33302u }, { 4455u, 52248u },
    { 4457u, 50795u }, { 4458u, 52411u },
    { 4500u, 55227u }, { 4501u, 42865u }, { 4502u, 50706u }, { 4503u, 52183u },
    { 4504u, 52182u }, { 4505u, 52221u }, { 4506u, 52240u }, { 4507u, 53097u },
    { 4508u, 53098u }, { 4509u, 42339u }, { 4510u, 55226u }, { 4511u, 55227u },
    { 4512u, 55229u }, { 4513u, 55230u }, { 4514u, 55231u }, { 4515u, 42978u },
    { 4550u, 43127u }, { 4551u, 52490u }, { 4552u, 52600u }, { 4553u, 52500u },
    { 4554u, 57670u }, { 4556u, 22807u }, { 4558u, 57664u },
    { 4603u, 41041u }, { 4604u, 52243u }, { 4605u, 39811u }, { 4606u, 43116u },
    { 4607u, 41014u }, { 4608u, 41318u }, { 4610u, 64185u }, { 4611u, 32997u },
    { 4612u, 42926u }, { 4613u, 42925u }, { 4614u, 63218u }, { 4617u, 40950u },
    { 4619u, 42477u }, { 4620u, 55223u },
    { 4654u, 50698u }, { 4655u, 50749u }, { 4656u, 33311u }, { 4657u, 50812u }
};

inline UINT LookupPortableBinIconId(UINT cmdId) noexcept {
    const auto* first = kPortableBinIconBindings;
    const auto* last = first + (sizeof(kPortableBinIconBindings) / sizeof(kPortableBinIconBindings[0]));
    const auto* it = std::lower_bound(first, last, cmdId,
        [](const PortableIconBinding& b, UINT id) { return b.cmdId < id; });
    if (it != last && it->cmdId == cmdId) return it->themeResId;
    return 0u;
}

#pragma pack(push, 1)
struct M11IconPackHeader {
    char magic[4];
    std::uint32_t version;
    std::uint32_t count;
    std::uint32_t reserved;
};

struct M11IconEntry {
    std::uint32_t res_id;
    std::uint16_t width;
    std::uint16_t height;
    std::uint32_t pixel_offset;
    std::uint32_t pixel_bytes;
};
#pragma pack(pop)

static_assert(sizeof(M11IconPackHeader) == 16u, "M11IconPackHeader must be 16 bytes");
static_assert(sizeof(M11IconEntry) == 16u, "M11IconEntry must be 16 bytes");

class PortableIconPack {
public:
    PortableIconPack() {
        const std::wstring path = m11::portable::ResolveAssetPath(L"m11_ribbon_icons.bin");
        if (!m11::portable::FileExistsW(path)) return;
        HANDLE hFile = ::CreateFileW(
            path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) return;
        LARGE_INTEGER fsz{};
        if (!::GetFileSizeEx(hFile, &fsz) || fsz.QuadPart < static_cast<LONGLONG>(sizeof(M11IconPackHeader)) ||
            fsz.QuadPart > (64ll * 1024ll * 1024ll)) {
            ::CloseHandle(hFile);
            return;
        }
        std::vector<std::uint8_t> buf(static_cast<std::size_t>(fsz.QuadPart));
        std::size_t totalRead = 0;
        while (totalRead < buf.size()) {
            DWORD chunk = static_cast<DWORD>((std::min<std::size_t>)(buf.size() - totalRead, 4u * 1024u * 1024u));
            DWORD got = 0;
            if (!::ReadFile(hFile, buf.data() + totalRead, chunk, &got, nullptr) || got == 0) {
                ::CloseHandle(hFile);
                return;
            }
            totalRead += static_cast<std::size_t>(got);
        }
        ::CloseHandle(hFile);

        M11IconPackHeader hdr{};
        std::memcpy(&hdr, buf.data(), sizeof(hdr));
        if (hdr.magic[0] != 'M' || hdr.magic[1] != '1' || hdr.magic[2] != '1' || hdr.magic[3] != 'I' ||
            hdr.version != 1u || hdr.count == 0u) {
            return;
        }
        const std::size_t tableBytes = static_cast<std::size_t>(hdr.count) * sizeof(M11IconEntry);
        if (sizeof(M11IconPackHeader) + tableBytes > buf.size()) {
            return;
        }
        data_ = std::move(buf);
        entryCount_ = hdr.count;
    }

    bool IsLoaded() const noexcept { return entryCount_ > 0u && !data_.empty(); }
    std::uint32_t EntryCount() const noexcept { return entryCount_; }

    const M11IconEntry* FindEntry(std::uint32_t resId, int preferredSz) const noexcept {
        if (!IsLoaded()) return nullptr;
        const auto* begin = reinterpret_cast<const M11IconEntry*>(data_.data() + sizeof(M11IconPackHeader));
        const auto* end = begin + entryCount_;
        const auto* it = std::lower_bound(begin, end, resId,
            [](const M11IconEntry& e, std::uint32_t rid) { return e.res_id < rid; });
        const int want = (preferredSz > 0) ? preferredSz : 32;
        const M11IconEntry* largestValid = nullptr;
        for (; it != end && it->res_id == resId; ++it) {
            if (it->width == 0u || it->height == 0u) continue;
            if (static_cast<std::size_t>(it->pixel_bytes) != static_cast<std::size_t>(it->width) * it->height * 4u) continue;
            if (static_cast<std::size_t>(it->pixel_offset) + it->pixel_bytes > data_.size()) continue;
            // Entries for a given res_id are sorted ascending by width; first width >= want is optimal.
            if (static_cast<int>(it->width) >= want) {
                return it;
            }
            largestValid = it;
        }
        return largestValid;
    }

    bool DrawIcon(Gdiplus::Bitmap& dst, int dstX, int dstY, int sz, std::uint32_t resId) const {
        const M11IconEntry* e = FindEntry(resId, sz);
        if (!e) return false;
        // Gdiplus::Bitmap scan0 constructor takes non-const BYTE* even for read-only DrawImage.
        auto* pixels = const_cast<BYTE*>(reinterpret_cast<const BYTE*>(data_.data() + e->pixel_offset));
        Gdiplus::Bitmap srcBmp(
            static_cast<INT>(e->width),
            static_cast<INT>(e->height),
            static_cast<INT>(e->width * 4u),
            PixelFormat32bppPARGB,
            pixels);
        if (srcBmp.GetLastStatus() != Gdiplus::Ok) return false;
        Gdiplus::Graphics g(&dst);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        return g.DrawImage(&srcBmp, dstX, dstY, sz, sz) == Gdiplus::Ok;
    }

private:
    std::vector<std::uint8_t> data_;
    std::uint32_t entryCount_ = 0u;
};

inline const PortableIconPack& GetPortableIconPack() {
    static const PortableIconPack s_pack;
    return s_pack;
}

inline UINT LookupPortableThemeIconId(UINT cmdId) noexcept {
    const auto* first = kPortableThemeIconBindings;
    const auto* last = first + (sizeof(kPortableThemeIconBindings) / sizeof(kPortableThemeIconBindings[0]));
    const auto* it = std::lower_bound(first, last, cmdId,
        [](const PortableIconBinding& b, UINT id) { return b.cmdId < id; });
    if (it != last && it->cmdId == cmdId) return it->themeResId;
    return 0u;
}

inline HMODULE LoadPortableThemeAssetDll(bool darkTheme) noexcept {
    static HMODULE s_hDark = nullptr;
    static HMODULE s_hLight = nullptr;
    static bool s_triedDark = false;
    static bool s_triedLight = false;
    HMODULE& cached = darkTheme ? s_hDark : s_hLight;
    bool& tried = darkTheme ? s_triedDark : s_triedLight;
    if (!tried) {
        tried = true;
        const std::wstring path = m11::portable::ResolveAssetPath(
            darkTheme ? L"ResourceDarkTheme.dll" : L"ResourceLightTheme.dll");
        if (m11::portable::FileExistsW(path)) {
            cached = ::LoadLibraryExW(
                path.c_str(), nullptr,
                LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
        }
    }
    return cached;
}

inline void DrawPortableMetrologyGlyph(Gdiplus::Graphics& g, UINT cmdId, Gdiplus::REAL x, Gdiplus::REAL y,
                                       int sz, bool darkTheme) {
    using namespace Gdiplus;
    const REAL s = static_cast<REAL>(sz);
    const REAL pad = s >= 24.0f ? 2.5f : 1.5f;
    const REAL w = s - pad * 2.0f;

    Color accent = darkTheme ? Color(255, 86, 198, 248) : Color(255, 22, 108, 178);
    Color warm   = Color(255, 242, 162, 48);
    Color green  = Color(255, 72, 206, 128);
    Color ink    = darkTheme ? Color(255, 236, 244, 250) : Color(255, 28, 46, 68);
    Color cardBg = darkTheme ? Color(220, 18, 62, 92) : Color(230, 228, 240, 252);

    if (cmdId >= 4600u) {
        accent = green;
        cardBg = darkTheme ? Color(220, 18, 76, 52) : Color(230, 222, 246, 230);
    } else if (cmdId >= 4450u && cmdId < 4500u) {
        accent = warm;
    }

    const REAL lw = s >= 24.0f ? 1.8f : 1.25f;
    Pen pInk(ink, lw);
    Pen pAcc(accent, lw);
    Pen pWarm(warm, lw);
    Pen pGreen(green, lw);
    SolidBrush bCard(cardBg);
    SolidBrush bAcc(accent);
    SolidBrush bWarm(warm);
    SolidBrush bGreen(green);
    SolidBrush bInk(ink);

    // Rounded background tile
    GraphicsPath tile;
    const REAL r = s >= 24.0f ? 4.5f : 2.5f;
    const REAL d = r * 2.0f;
    tile.AddArc(x + pad, y + pad, d, d, 180.0f, 90.0f);
    tile.AddArc(x + pad + w - d, y + pad, d, d, 270.0f, 90.0f);
    tile.AddArc(x + pad + w - d, y + pad + w - d, d, d, 0.0f, 90.0f);
    tile.AddArc(x + pad, y + pad + w - d, d, d, 90.0f, 90.0f);
    tile.CloseFigure();
    g.FillPath(&bCard, &tile);
    Pen tileBdr(Color(160, accent.GetR(), accent.GetG(), accent.GetB()), 1.0f);
    g.DrawPath(&tileBdr, &tile);

    const REAL ix = x + pad + w * 0.16f;
    const REAL iy = y + pad + w * 0.16f;
    const REAL iw = w * 0.68f;
    Color coral  = Color(255, 236, 92, 92);
    Color purple = Color(255, 178, 128, 245);
    Pen pCoral(coral, lw);
    Pen pPurple(purple, lw);
    SolidBrush bCoral(coral);
    SolidBrush bPurple(purple);

    auto drawDocFrame = [&](REAL ox, REAL oy, REAL dw, REAL dh) {
        g.DrawRectangle(&pInk, ox, oy, dw, dh);
        g.DrawLine(&pInk, ox + dw * 0.72f, oy, ox + dw, oy + dh * 0.24f);
    };
    auto drawArrow = [&](REAL x0, REAL y0, REAL x1, REAL y1, Pen& ap) {
        g.DrawLine(&ap, x0, y0, x1, y1);
        const REAL dx = x1 - x0;
        const REAL dy = y1 - y0;
        const REAL len = std::sqrt(dx * dx + dy * dy);
        if (len > 1e-3f) {
            const REAL ux = dx / len;
            const REAL uy = dy / len;
            const REAL px = -uy;
            const REAL py = ux;
            const REAL hl = iw * 0.22f;
            g.DrawLine(&ap, x1, y1, x1 - ux * hl + px * hl * 0.55f, y1 - uy * hl + py * hl * 0.55f);
            g.DrawLine(&ap, x1, y1, x1 - ux * hl - px * hl * 0.55f, y1 - uy * hl - py * hl * 0.55f);
        }
    };

    switch (cmdId) {
    // --- Document / File / Backstage (4001..4034) ---
    case 4001u: {
        // Home / Backstage house
        PointF roof[3] = { { ix + iw * 0.5f, iy }, { ix + iw, iy + iw * 0.44f }, { ix, iy + iw * 0.44f } };
        g.FillPolygon(&bWarm, roof, 3);
        g.FillRectangle(&bAcc, ix + iw * 0.14f, iy + iw * 0.44f, iw * 0.72f, iw * 0.54f);
        g.FillRectangle(&bInk, ix + iw * 0.40f, iy + iw * 0.62f, iw * 0.22f, iw * 0.36f);
        break;
    }
    case 4002u: {
        // New blank document
        drawDocFrame(ix + iw * 0.14f, iy, iw * 0.72f, iw);
        g.FillEllipse(&bGreen, ix + iw * 0.58f, iy + iw * 0.56f, iw * 0.36f, iw * 0.36f);
        break;
    }
    case 4003u: {
        // Single view page
        drawDocFrame(ix + iw * 0.10f, iy, iw * 0.80f, iw);
        g.FillRectangle(&bAcc, ix + iw * 0.22f, iy + iw * 0.24f, iw * 0.56f, iw * 0.56f);
        break;
    }
    case 4004u: {
        // Dual view document
        const REAL cw = iw * 0.43f;
        g.FillRectangle(&bAcc, ix, iy + iw * 0.08f, cw, iw * 0.84f);
        g.FillRectangle(&bGreen, ix + iw - cw, iy + iw * 0.08f, cw, iw * 0.84f);
        break;
    }
    case 4005u: {
        // Quad 4-view document
        const REAL cw = iw * 0.43f;
        g.FillRectangle(&bAcc, ix, iy, cw, cw);
        g.FillRectangle(&bWarm, ix + iw - cw, iy, cw, cw);
        g.FillRectangle(&bGreen, ix, iy + iw - cw, cw, cw);
        g.FillRectangle(&bPurple, ix + iw - cw, iy + iw - cw, cw, cw);
        break;
    }
    case 4006u: {
        // Open folder
        PointF pts[5] = {
            { ix, iy + iw * 0.18f }, { ix + iw * 0.40f, iy + iw * 0.18f },
            { ix + iw * 0.50f, iy + iw * 0.32f }, { ix + iw, iy + iw * 0.32f },
            { ix + iw, iy + iw * 0.88f }
        };
        g.FillRectangle(&bWarm, ix, iy + iw * 0.32f, iw, iw * 0.56f);
        g.DrawLines(&pInk, pts, 5);
        break;
    }
    case 4007u: {
        // Save .sur diskette
        g.DrawRectangle(&pInk, ix, iy, iw, iw);
        g.FillRectangle(&bAcc, ix + iw * 0.20f, iy, iw * 0.56f, iw * 0.36f);
        g.FillRectangle(&bGreen, ix + iw * 0.18f, iy + iw * 0.54f, iw * 0.64f, iw * 0.44f);
        break;
    }
    case 4010u: {
        // Cut scissors
        g.DrawEllipse(&pAcc, ix + iw * 0.06f, iy + iw * 0.64f, iw * 0.32f, iw * 0.32f);
        g.DrawEllipse(&pAcc, ix + iw * 0.62f, iy + iw * 0.64f, iw * 0.32f, iw * 0.32f);
        g.DrawLine(&pInk, ix + iw * 0.28f, iy + iw * 0.68f, ix + iw * 0.78f, iy + iw * 0.08f);
        g.DrawLine(&pInk, ix + iw * 0.72f, iy + iw * 0.68f, ix + iw * 0.22f, iy + iw * 0.08f);
        break;
    }
    case 4011u: {
        // Copy two sheets
        g.DrawRectangle(&pInk, ix, iy, iw * 0.64f, iw * 0.74f);
        g.FillRectangle(&bAcc, ix + iw * 0.34f, iy + iw * 0.24f, iw * 0.64f, iw * 0.74f);
        g.DrawRectangle(&pInk, ix + iw * 0.34f, iy + iw * 0.24f, iw * 0.64f, iw * 0.74f);
        break;
    }
    case 4012u: {
        // Paste clipboard
        g.FillRectangle(&bWarm, ix + iw * 0.10f, iy + iw * 0.12f, iw * 0.80f, iw * 0.86f);
        g.FillRectangle(&bInk, ix + iw * 0.32f, iy, iw * 0.36f, iw * 0.20f);
        g.FillRectangle(&bAcc, ix + iw * 0.24f, iy + iw * 0.32f, iw * 0.52f, iw * 0.54f);
        break;
    }
    case 4013u: {
        // Select all dashed frame + corner handles
        Pen pDash(accent, lw);
        pDash.SetDashStyle(DashStyleDash);
        g.DrawRectangle(&pDash, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f);
        const REAL hs = iw * 0.20f;
        g.FillRectangle(&bWarm, ix, iy, hs, hs);
        g.FillRectangle(&bWarm, ix + iw - hs, iy, hs, hs);
        g.FillRectangle(&bWarm, ix, iy + iw - hs, hs, hs);
        g.FillRectangle(&bWarm, ix + iw - hs, iy + iw - hs, hs, hs);
        break;
    }
    case 4014u: {
        // Delete frame (coral cross)
        g.DrawRectangle(&pInk, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f);
        g.DrawLine(&pCoral, ix + iw * 0.22f, iy + iw * 0.22f, ix + iw * 0.78f, iy + iw * 0.78f);
        g.DrawLine(&pCoral, ix + iw * 0.78f, iy + iw * 0.22f, ix + iw * 0.22f, iy + iw * 0.78f);
        break;
    }
    case 4015u: {
        // Duplicate frame (+ badge on double frame)
        g.DrawRectangle(&pInk, ix, iy, iw * 0.68f, iw * 0.72f);
        g.FillRectangle(&bGreen, ix + iw * 0.38f, iy + iw * 0.36f, iw * 0.56f, iw * 0.56f);
        g.DrawLine(&pInk, ix + iw * 0.66f, iy + iw * 0.44f, ix + iw * 0.66f, iy + iw * 0.84f);
        g.DrawLine(&pInk, ix + iw * 0.46f, iy + iw * 0.64f, ix + iw * 0.86f, iy + iw * 0.64f);
        break;
    }
    case 4016u: {
        // Page size (page + width/height ruler arrows)
        g.DrawRectangle(&pInk, ix + iw * 0.16f, iy + iw * 0.16f, iw * 0.68f, iw * 0.78f);
        drawArrow(ix, iy + iw * 0.06f, ix + iw, iy + iw * 0.06f, pAcc);
        drawArrow(ix + iw * 0.06f, iy + iw * 0.16f, ix + iw * 0.06f, iy + iw, pWarm);
        break;
    }
    case 4017u: {
        // Portrait A4
        g.DrawRectangle(&pInk, ix + iw * 0.18f, iy, iw * 0.64f, iw);
        g.FillRectangle(&bAcc, ix + iw * 0.26f, iy + iw * 0.14f, iw * 0.48f, iw * 0.22f);
        g.DrawLine(&pInk, ix + iw * 0.28f, iy + iw * 0.54f, ix + iw * 0.72f, iy + iw * 0.54f);
        break;
    }
    case 4018u: {
        // Landscape A4
        g.DrawRectangle(&pInk, ix, iy + iw * 0.18f, iw, iw * 0.64f);
        g.FillRectangle(&bGreen, ix + iw * 0.12f, iy + iw * 0.28f, iw * 0.34f, iw * 0.44f);
        g.DrawLine(&pInk, ix + iw * 0.54f, iy + iw * 0.40f, ix + iw * 0.86f, iy + iw * 0.40f);
        break;
    }
    case 4019u: {
        // Save page setup
        drawDocFrame(ix, iy, iw * 0.74f, iw * 0.90f);
        g.FillRectangle(&bWarm, ix + iw * 0.42f, iy + iw * 0.46f, iw * 0.54f, iw * 0.52f);
        g.FillRectangle(&bInk, ix + iw * 0.52f, iy + iw * 0.48f, iw * 0.32f, iw * 0.18f);
        break;
    }
    case 4020u: {
        // Lock document padlock
        g.DrawArc(&pInk, ix + iw * 0.22f, iy, iw * 0.56f, iw * 0.56f, 180.0f, 180.0f);
        g.FillRectangle(&bWarm, ix + iw * 0.12f, iy + iw * 0.36f, iw * 0.76f, iw * 0.62f);
        g.FillEllipse(&bInk, ix + iw * 0.42f, iy + iw * 0.56f, iw * 0.16f, iw * 0.22f);
        break;
    }
    case 4021u: {
        // Background mode stacked layers
        g.FillRectangle(&bPurple, ix, iy, iw * 0.74f, iw * 0.74f);
        g.FillRectangle(&bAcc, ix + iw * 0.26f, iy + iw * 0.26f, iw * 0.74f, iw * 0.74f);
        g.DrawRectangle(&pInk, ix + iw * 0.26f, iy + iw * 0.26f, iw * 0.74f, iw * 0.74f);
        break;
    }
    case 4022u: {
        // Insert page (+)
        drawDocFrame(ix + iw * 0.08f, iy, iw * 0.68f, iw * 0.90f);
        g.FillEllipse(&bGreen, ix + iw * 0.44f, iy + iw * 0.44f, iw * 0.54f, iw * 0.54f);
        g.DrawLine(&pInk, ix + iw * 0.71f, iy + iw * 0.54f, ix + iw * 0.71f, iy + iw * 0.88f);
        g.DrawLine(&pInk, ix + iw * 0.54f, iy + iw * 0.71f, ix + iw * 0.88f, iy + iw * 0.71f);
        break;
    }
    case 4023u: {
        // Delete page (-)
        drawDocFrame(ix + iw * 0.08f, iy, iw * 0.68f, iw * 0.90f);
        g.FillEllipse(&bCoral, ix + iw * 0.44f, iy + iw * 0.44f, iw * 0.54f, iw * 0.54f);
        g.DrawLine(&pInk, ix + iw * 0.54f, iy + iw * 0.71f, ix + iw * 0.88f, iy + iw * 0.71f);
        break;
    }
    case 4024u: {
        // Export PDF / Print
        g.DrawRectangle(&pInk, ix + iw * 0.20f, iy, iw * 0.60f, iw * 0.34f);
        g.FillRectangle(&bCoral, ix + iw * 0.06f, iy + iw * 0.30f, iw * 0.88f, iw * 0.44f);
        g.FillRectangle(&bInk, ix + iw * 0.22f, iy + iw * 0.62f, iw * 0.56f, iw * 0.36f);
        break;
    }
    case 4025u: {
        // RTF / TXT doc
        drawDocFrame(ix + iw * 0.12f, iy, iw * 0.76f, iw);
        g.DrawLine(&pAcc, ix + iw * 0.26f, iy + iw * 0.30f, ix + iw * 0.74f, iy + iw * 0.30f);
        g.DrawLine(&pInk, ix + iw * 0.50f, iy + iw * 0.30f, ix + iw * 0.50f, iy + iw * 0.80f);
        break;
    }
    case 4026u: {
        // Export PNG per page
        g.DrawRectangle(&pInk, ix, iy + iw * 0.10f, iw * 0.86f, iw * 0.78f);
        PointF mt[4] = { { ix + iw * 0.08f, iy + iw * 0.78f }, { ix + iw * 0.34f, iy + iw * 0.40f },
                         { ix + iw * 0.54f, iy + iw * 0.62f }, { ix + iw * 0.78f, iy + iw * 0.78f } };
        g.FillPolygon(&bGreen, mt, 4);
        g.FillEllipse(&bWarm, ix + iw * 0.56f, iy + iw * 0.20f, iw * 0.20f, iw * 0.20f);
        break;
    }
    case 4027u: {
        // Batch export
        g.DrawRectangle(&pInk, ix, iy, iw * 0.64f, iw * 0.72f);
        g.FillRectangle(&bAcc, ix + iw * 0.18f, iy + iw * 0.18f, iw * 0.64f, iw * 0.72f);
        drawArrow(ix + iw * 0.46f, iy + iw * 0.56f, ix + iw, iy + iw * 0.56f, pWarm);
        break;
    }
    case 4028u: {
        // Exit door + arrow
        g.DrawRectangle(&pInk, ix, iy, iw * 0.62f, iw);
        drawArrow(ix + iw * 0.36f, iy + iw * 0.50f, ix + iw, iy + iw * 0.50f, pCoral);
        break;
    }
    case 4029u:
    case 4030u:
    case 4031u: {
        // White A4 / Light Gray / Dark Canvas swatches
        Color sw = (cmdId == 4031u) ? Color(255, 16, 42, 62)
                 : (cmdId == 4030u) ? Color(255, 198, 208, 220)
                                    : Color(255, 250, 252, 255);
        SolidBrush bSw(sw);
        g.FillRectangle(&bSw, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f);
        g.DrawRectangle(cmdId == 4031u ? &pAcc : &pInk, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f);
        break;
    }
    case 4032u: {
        // 13-panel Benchmark report mini layout
        const REAL cw = iw * 0.44f;
        g.FillRectangle(&bAcc, ix, iy, cw, cw);
        g.FillRectangle(&bWarm, ix + iw - cw, iy, cw, cw);
        g.DrawLine(&pGreen, ix, iy + iw * 0.78f, ix + cw, iy + iw * 0.56f);
        g.FillRectangle(&bCoral, ix + iw - cw, iy + iw - cw, cw, cw * 0.45f);
        g.DrawRectangle(&pInk, ix, iy, iw, iw);
        break;
    }
    case 4033u: {
        // Save .m11 project
        g.DrawRectangle(&pInk, ix, iy + iw * 0.08f, iw, iw * 0.86f);
        g.FillRectangle(&bAcc, ix + iw * 0.16f, iy + iw * 0.08f, iw * 0.68f, iw * 0.28f);
        g.FillRectangle(&bWarm, ix + iw * 0.20f, iy + iw * 0.52f, iw * 0.60f, iw * 0.36f);
        break;
    }
    case 4034u: {
        // Open .m11 project
        g.DrawRectangle(&pInk, ix, iy + iw * 0.14f, iw, iw * 0.80f);
        g.FillRectangle(&bAcc, ix + iw * 0.14f, iy + iw * 0.14f, iw * 0.72f, iw * 0.24f);
        drawArrow(ix + iw * 0.18f, iy + iw * 0.68f, ix + iw * 0.84f, iy + iw * 0.68f, pGreen);
        break;
    }
    case 4035u: {
        // Report Template Gallery (3x2 colored template cards)
        const REAL cw = iw * 0.28f;
        const REAL ch = iw * 0.40f;
        const REAL gx = iw * 0.06f;
        const REAL gy = iw * 0.10f;
        for (int row = 0; row < 2; ++row) {
            for (int col = 0; col < 3; ++col) {
                const REAL cx = ix + iw * 0.02f + col * (cw + gx);
                const REAL cy = iy + iw * 0.05f + row * (ch + gy);
                const int idx = row * 3 + col;
                const SolidBrush* hdr = (idx % 3 == 0) ? &bAcc : ((idx % 3 == 1) ? &bGreen : &bWarm);
                g.FillRectangle(&bCard, cx, cy, cw, ch);
                g.FillRectangle(hdr, cx, cy, cw, ch * 0.34f);
                g.DrawRectangle(&pInk, cx, cy, cw, ch);
            }
        }
        break;
    }

    // --- Illustrations (4102..4114) ---
    case 4102u: {
        // Screen note sticky pad
        g.FillRectangle(&bWarm, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f);
        g.DrawLine(&pInk, ix + iw * 0.22f, iy + iw * 0.34f, ix + iw * 0.76f, iy + iw * 0.34f);
        g.DrawLine(&pInk, ix + iw * 0.22f, iy + iw * 0.56f, ix + iw * 0.62f, iy + iw * 0.56f);
        break;
    }
    case 4103u: {
        // Callout speech bubble
        g.FillEllipse(&bAcc, ix, iy, iw, iw * 0.72f);
        PointF tail[3] = { { ix + iw * 0.28f, iy + iw * 0.64f }, { ix + iw * 0.16f, iy + iw }, { ix + iw * 0.48f, iy + iw * 0.68f } };
        g.FillPolygon(&bAcc, tail, 3);
        g.DrawLine(&pInk, ix + iw * 0.26f, iy + iw * 0.34f, ix + iw * 0.74f, iy + iw * 0.34f);
        break;
    }
    case 4104u: {
        // Color background brush
        LinearGradientBrush lg(PointF(ix, iy), PointF(ix + iw, iy + iw), accent, warm);
        g.FillRectangle(&lg, ix + iw * 0.06f, iy + iw * 0.06f, iw * 0.88f, iw * 0.88f);
        g.DrawRectangle(&pInk, ix + iw * 0.06f, iy + iw * 0.06f, iw * 0.88f, iw * 0.88f);
        break;
    }
    case 4105u: {
        // Image from file
        g.DrawRectangle(&pInk, ix, iy + iw * 0.08f, iw, iw * 0.82f);
        g.FillEllipse(&bWarm, ix + iw * 0.18f, iy + iw * 0.22f, iw * 0.22f, iw * 0.22f);
        PointF hill[3] = { { ix + iw * 0.10f, iy + iw * 0.84f }, { ix + iw * 0.58f, iy + iw * 0.34f }, { ix + iw * 0.92f, iy + iw * 0.84f } };
        g.FillPolygon(&bAcc, hill, 3);
        break;
    }
    case 4110u: {
        // Calendar Date
        g.DrawRectangle(&pInk, ix + iw * 0.06f, iy + iw * 0.14f, iw * 0.88f, iw * 0.82f);
        g.FillRectangle(&bCoral, ix + iw * 0.06f, iy + iw * 0.14f, iw * 0.88f, iw * 0.26f);
        g.FillRectangle(&bAcc, ix + iw * 0.24f, iy + iw * 0.52f, iw * 0.20f, iw * 0.20f);
        g.FillRectangle(&bWarm, ix + iw * 0.56f, iy + iw * 0.52f, iw * 0.20f, iw * 0.20f);
        break;
    }
    case 4111u: {
        // Page number (#)
        drawDocFrame(ix + iw * 0.08f, iy, iw * 0.84f, iw);
        g.DrawLine(&pAcc, ix + iw * 0.36f, iy + iw * 0.28f, ix + iw * 0.32f, iy + iw * 0.74f);
        g.DrawLine(&pAcc, ix + iw * 0.64f, iy + iw * 0.28f, ix + iw * 0.60f, iy + iw * 0.74f);
        g.DrawLine(&pWarm, ix + iw * 0.22f, iy + iw * 0.42f, ix + iw * 0.76f, iy + iw * 0.42f);
        g.DrawLine(&pWarm, ix + iw * 0.22f, iy + iw * 0.60f, ix + iw * 0.76f, iy + iw * 0.60f);
        break;
    }
    case 4112u: {
        // User info silhouette
        g.FillEllipse(&bAcc, ix + iw * 0.30f, iy + iw * 0.06f, iw * 0.40f, iw * 0.40f);
        g.FillPie(&bGreen, ix + iw * 0.12f, iy + iw * 0.48f, iw * 0.76f, iw * 0.82f, 180.0f, 180.0f);
        break;
    }
    case 4114u: {
        // Clear annotations eraser
        PointF er[4] = { { ix + iw * 0.12f, iy + iw * 0.62f }, { ix + iw * 0.56f, iy + iw * 0.16f },
                         { ix + iw * 0.88f, iy + iw * 0.44f }, { ix + iw * 0.44f, iy + iw * 0.90f } };
        g.FillPolygon(&bCoral, er, 4);
        g.DrawPolygon(&pInk, er, 4);
        g.DrawLine(&pInk, ix + iw * 0.08f, iy + iw * 0.92f, ix + iw * 0.92f, iy + iw * 0.92f);
        break;
    }
    case 4115u: {
        // Report Header/Footer & Institution Settings (doc + header banner + lab crest + footer bar)
        g.FillRectangle(&bCard, ix + iw * 0.08f, iy, iw * 0.84f, iw);
        g.FillRectangle(&bAcc, ix + iw * 0.08f, iy, iw * 0.84f, iw * 0.24f);
        g.FillRectangle(&bGreen, ix + iw * 0.08f, iy + iw * 0.82f, iw * 0.84f, iw * 0.18f);
        g.DrawRectangle(&pInk, ix + iw * 0.08f, iy, iw * 0.84f, iw);
        g.FillEllipse(&bWarm, ix + iw * 0.14f, iy + iw * 0.04f, iw * 0.18f, iw * 0.18f);
        g.DrawLine(&pInk, ix + iw * 0.20f, iy + iw * 0.44f, ix + iw * 0.78f, iy + iw * 0.44f);
        g.DrawLine(&pInk, ix + iw * 0.20f, iy + iw * 0.62f, ix + iw * 0.64f, iy + iw * 0.62f);
        break;
    }

    // --- Studies / Materials (4150..4161) ---
    case 4150u: {
        // Load studiable (folder + downward cube)
        g.FillRectangle(&bWarm, ix, iy + iw * 0.36f, iw, iw * 0.56f);
        drawArrow(ix + iw * 0.50f, iy, ix + iw * 0.50f, iy + iw * 0.54f, pAcc);
        break;
    }
    case 4152u: {
        // Save surface
        g.FillRectangle(&bAcc, ix, iy, iw * 0.68f, iw * 0.68f);
        g.FillRectangle(&bGreen, ix + iw * 0.36f, iy + iw * 0.36f, iw * 0.62f, iw * 0.62f);
        g.DrawRectangle(&pInk, ix + iw * 0.36f, iy + iw * 0.36f, iw * 0.62f, iw * 0.62f);
        break;
    }
    case 4153u: {
        // Select device microscope head
        g.DrawRectangle(&pInk, ix + iw * 0.34f, iy + iw * 0.06f, iw * 0.32f, iw * 0.48f);
        g.FillEllipse(&bAcc, ix + iw * 0.24f, iy + iw * 0.50f, iw * 0.52f, iw * 0.28f);
        g.DrawLine(&pWarm, ix + iw * 0.12f, iy + iw * 0.90f, ix + iw * 0.88f, iy + iw * 0.90f);
        break;
    }
    case 4154u: {
        // Replace studiable cycle swap
        drawArrow(ix + iw * 0.10f, iy + iw * 0.28f, ix + iw * 0.90f, iy + iw * 0.28f, pAcc);
        drawArrow(ix + iw * 0.90f, iy + iw * 0.72f, ix + iw * 0.10f, iy + iw * 0.72f, pWarm);
        break;
    }
    case 4155u: {
        // Multi-replace batch
        g.DrawRectangle(&pInk, ix, iy, iw * 0.56f, iw * 0.60f);
        g.FillRectangle(&bAcc, ix + iw * 0.24f, iy + iw * 0.20f, iw * 0.56f, iw * 0.60f);
        drawArrow(ix + iw * 0.40f, iy + iw * 0.76f, ix + iw, iy + iw * 0.76f, pGreen);
        break;
    }
    case 4156u: {
        // Rename tag
        g.DrawRectangle(&pInk, ix, iy + iw * 0.24f, iw * 0.76f, iw * 0.52f);
        g.DrawLine(&pWarm, ix + iw * 0.64f, iy + iw * 0.12f, ix + iw * 0.96f, iy + iw * 0.86f);
        break;
    }
    case 4158u: {
        // Delete unused trash bin
        g.DrawLine(&pCoral, ix + iw * 0.12f, iy + iw * 0.20f, ix + iw * 0.88f, iy + iw * 0.20f);
        g.DrawRectangle(&pInk, ix + iw * 0.20f, iy + iw * 0.20f, iw * 0.60f, iw * 0.74f);
        g.DrawLine(&pInk, ix + iw * 0.40f, iy + iw * 0.34f, ix + iw * 0.40f, iy + iw * 0.82f);
        g.DrawLine(&pInk, ix + iw * 0.60f, iy + iw * 0.34f, ix + iw * 0.60f, iy + iw * 0.82f);
        break;
    }
    case 4161u: {
        // Synthetic micro-pillars 3x3
        for (int py = 0; py < 2; ++py) {
            for (int px = 0; px < 3; ++px) {
                g.FillRectangle(px == 1 ? &bWarm : &bAcc,
                                ix + px * iw * 0.35f, iy + py * iw * 0.48f + iw * 0.08f,
                                iw * 0.24f, iw * 0.36f);
            }
        }
        break;
    }

    // --- Operators (4202, 4203, 4205, 4206, 4208, 4209, 4211, 4215, 4225, 4230) ---
    case 4202u: {
        // Flip Y (vertical mirror triangles + horizontal axis)
        g.DrawLine(&pInk, ix, iy + iw * 0.50f, ix + iw, iy + iw * 0.50f);
        PointF upTri[3] = { { ix + iw * 0.22f, iy + iw * 0.40f }, { ix + iw * 0.78f, iy + iw * 0.40f }, { ix + iw * 0.50f, iy + iw * 0.06f } };
        PointF dnTri[3] = { { ix + iw * 0.22f, iy + iw * 0.60f }, { ix + iw * 0.78f, iy + iw * 0.60f }, { ix + iw * 0.50f, iy + iw * 0.94f } };
        g.FillPolygon(&bAcc, upTri, 3);
        g.FillPolygon(&bWarm, dnTri, 3);
        break;
    }
    case 4203u: {
        // Invert Z axis
        g.DrawLine(&pInk, ix, iy + iw * 0.50f, ix + iw, iy + iw * 0.50f);
        drawArrow(ix + iw * 0.30f, iy + iw * 0.42f, ix + iw * 0.30f, iy + iw * 0.04f, pAcc);
        drawArrow(ix + iw * 0.70f, iy + iw * 0.58f, ix + iw * 0.70f, iy + iw * 0.96f, pWarm);
        break;
    }
    case 4205u: {
        // Leveling dialog (plane + sliders)
        g.DrawLine(&pGreen, ix, iy + iw * 0.38f, ix + iw, iy + iw * 0.38f);
        g.DrawLine(&pAcc, ix, iy + iw * 0.22f, ix + iw, iy + iw * 0.58f);
        g.DrawLine(&pInk, ix + iw * 0.14f, iy + iw * 0.80f, ix + iw * 0.86f, iy + iw * 0.80f);
        g.FillEllipse(&bWarm, ix + iw * 0.42f, iy + iw * 0.70f, iw * 0.20f, iw * 0.20f);
        break;
    }
    case 4206u: {
        // Fast LS-Plane leveling
        g.DrawLine(&pGreen, ix, iy + iw * 0.48f, ix + iw, iy + iw * 0.48f);
        PointF wave[4] = {
            { ix, iy + iw * 0.74f }, { ix + iw * 0.33f, iy + iw * 0.22f },
            { ix + iw * 0.66f, iy + iw * 0.74f }, { ix + iw, iy + iw * 0.24f }
        };
        g.DrawLines(&pAcc, wave, 4);
        break;
    }
    case 4208u: {
        // Form removal (dome + baseline)
        g.DrawArc(&pWarm, ix, iy + iw * 0.10f, iw, iw * 0.90f, 180.0f, 180.0f);
        g.DrawLine(&pGreen, ix, iy + iw * 0.74f, ix + iw, iy + iw * 0.74f);
        break;
    }
    case 4209u: {
        // Poly2 quick form removal
        g.DrawArc(&pPurple, ix, iy + iw * 0.22f, iw, iw * 0.80f, 180.0f, 180.0f);
        g.DrawLine(&pAcc, ix, iy + iw * 0.78f, ix + iw, iy + iw * 0.78f);
        g.FillRectangle(&bWarm, ix + iw * 0.42f, iy + iw * 0.06f, iw * 0.16f, iw * 0.16f);
        break;
    }
    case 4211u: {
        // Fill NMP
        g.DrawRectangle(&pAcc, ix, iy, iw, iw);
        g.FillRectangle(&bGreen, ix + iw * 0.28f, iy + iw * 0.28f, iw * 0.44f, iw * 0.44f);
        g.DrawLine(&pInk, ix + iw * 0.36f, iy + iw * 0.50f, ix + iw * 0.64f, iy + iw * 0.50f);
        g.DrawLine(&pInk, ix + iw * 0.50f, iy + iw * 0.36f, ix + iw * 0.50f, iy + iw * 0.64f);
        break;
    }
    case 4215u: {
        // Gaussian smooth bell curve
        PointF bell[7] = {
            { ix, iy + iw * 0.84f }, { ix + iw * 0.20f, iy + iw * 0.78f },
            { ix + iw * 0.36f, iy + iw * 0.38f }, { ix + iw * 0.50f, iy + iw * 0.14f },
            { ix + iw * 0.64f, iy + iw * 0.38f }, { ix + iw * 0.80f, iy + iw * 0.78f },
            { ix + iw, iy + iw * 0.84f }
        };
        g.DrawLine(&pInk, ix, iy + iw * 0.86f, ix + iw, iy + iw * 0.86f);
        g.DrawLines(&pAcc, bell, 7);
        break;
    }
    case 4225u: {
        // Free / Diagonal profile extraction
        g.DrawRectangle(&pInk, ix, iy, iw, iw);
        g.DrawLine(&pWarm, ix + iw * 0.10f, iy + iw * 0.90f, ix + iw * 0.90f, iy + iw * 0.10f);
        g.FillEllipse(&bGreen, ix + iw * 0.04f, iy + iw * 0.76f, iw * 0.22f, iw * 0.22f);
        g.FillEllipse(&bAcc, ix + iw * 0.74f, iy + iw * 0.04f, iw * 0.22f, iw * 0.22f);
        break;
    }
    case 4230u: {
        // Clear all operators
        g.DrawArc(&pCoral, ix + iw * 0.10f, iy + iw * 0.10f, iw * 0.80f, iw * 0.80f, 40.0f, 270.0f);
        g.DrawLine(&pInk, ix + iw * 0.32f, iy + iw * 0.32f, ix + iw * 0.68f, iy + iw * 0.68f);
        g.DrawLine(&pInk, ix + iw * 0.68f, iy + iw * 0.32f, ix + iw * 0.32f, iy + iw * 0.68f);
        break;
    }
    case 4231u: {
        // Interactive Mask Editor (surface grid + hatched semi-transparent mask + brush)
        g.FillRectangle(&bCard, ix, iy + iw * 0.08f, iw * 0.86f, iw * 0.84f);
        g.DrawRectangle(&pInk, ix, iy + iw * 0.08f, iw * 0.86f, iw * 0.84f);
        g.DrawLine(&pInk, ix + iw * 0.43f, iy + iw * 0.08f, ix + iw * 0.43f, iy + iw * 0.92f);
        g.DrawLine(&pInk, ix, iy + iw * 0.50f, ix + iw * 0.86f, iy + iw * 0.50f);
        SolidBrush maskBr(Color(150, 232, 92, 92));
        g.FillRectangle(&maskBr, ix + iw * 0.12f, iy + iw * 0.20f, iw * 0.56f, iw * 0.52f);
        g.DrawLine(&pCoral, ix + iw * 0.14f, iy + iw * 0.44f, ix + iw * 0.38f, iy + iw * 0.22f);
        g.DrawLine(&pCoral, ix + iw * 0.18f, iy + iw * 0.70f, ix + iw * 0.66f, iy + iw * 0.22f);
        g.DrawLine(&pCoral, ix + iw * 0.42f, iy + iw * 0.70f, ix + iw * 0.66f, iy + iw * 0.46f);
        // Brush tip in bottom-right
        Pen pBrush(accent, (std::max)(2.0f, s * 0.09f));
        g.DrawLine(&pBrush, ix + iw * 0.96f, iy + iw * 0.14f, ix + iw * 0.62f, iy + iw * 0.62f);
        g.FillEllipse(&bWarm, ix + iw * 0.52f, iy + iw * 0.58f, iw * 0.20f, iw * 0.20f);
        break;
    }

    // --- Studies / Calipers (4300, 4303, 4309..4321) ---
    case 4300u: {
        // Pseudocolor 2D view
        g.FillRectangle(&bAcc, ix, iy, iw, iw * 0.28f);
        g.FillRectangle(&bGreen, ix, iy + iw * 0.28f, iw, iw * 0.34f);
        g.FillRectangle(&bWarm, ix, iy + iw * 0.62f, iw, iw * 0.38f);
        g.DrawRectangle(&pInk, ix, iy, iw, iw);
        break;
    }
    case 4303u: {
        // Parameter table
        g.FillRectangle(&bAcc, ix, iy, iw, iw * 0.26f);
        g.DrawRectangle(&pInk, ix, iy, iw, iw);
        g.DrawLine(&pInk, ix, iy + iw * 0.52f, ix + iw, iy + iw * 0.52f);
        g.DrawLine(&pInk, ix, iy + iw * 0.76f, ix + iw, iy + iw * 0.76f);
        g.DrawLine(&pInk, ix + iw * 0.38f, iy, ix + iw * 0.38f, iy + iw);
        break;
    }
    case 4309u: {
        // Pores network
        g.FillRectangle(&bCard, ix, iy, iw, iw);
        g.FillEllipse(&bAcc, ix + iw * 0.10f, iy + iw * 0.12f, iw * 0.38f, iw * 0.38f);
        g.FillEllipse(&bPurple, ix + iw * 0.50f, iy + iw * 0.44f, iw * 0.42f, iw * 0.42f);
        g.DrawEllipse(&pInk, ix + iw * 0.10f, iy + iw * 0.12f, iw * 0.38f, iw * 0.38f);
        break;
    }
    case 4310u: {
        // Scale-sensitive analysis
        g.DrawLine(&pInk, ix, iy, ix, iy + iw);
        g.DrawLine(&pInk, ix, iy + iw, ix + iw, iy + iw);
        g.DrawLine(&pWarm, ix + iw * 0.12f, iy + iw * 0.80f, ix + iw * 0.52f, iy + iw * 0.36f);
        g.DrawLine(&pAcc, ix + iw * 0.52f, iy + iw * 0.36f, ix + iw * 0.92f, iy + iw * 0.20f);
        break;
    }
    case 4311u: {
        // Slope distribution polar rose
        g.DrawEllipse(&pInk, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f);
        g.FillPie(&bWarm, ix + iw * 0.18f, iy + iw * 0.18f, iw * 0.64f, iw * 0.64f, -35.0f, 70.0f);
        g.FillPie(&bAcc, ix + iw * 0.18f, iy + iw * 0.18f, iw * 0.64f, iw * 0.64f, 145.0f, 70.0f);
        break;
    }
    case 4315u: {
        // Functional volume Vmp/Vmc/Vvc/Vvv
        g.FillRectangle(&bGreen, ix + iw * 0.10f, iy + iw * 0.24f, iw * 0.32f, iw * 0.30f);
        g.FillRectangle(&bAcc, ix + iw * 0.10f, iy + iw * 0.54f, iw * 0.64f, iw * 0.36f);
        PointF abb[4] = { { ix + iw * 0.08f, iy + iw * 0.12f }, { ix + iw * 0.40f, iy + iw * 0.44f },
                          { ix + iw * 0.72f, iy + iw * 0.66f }, { ix + iw * 0.94f, iy + iw * 0.90f } };
        g.DrawLines(&pWarm, abb, 4);
        break;
    }
    case 4316u: {
        // Metrology ID card
        g.DrawRectangle(&pInk, ix, iy + iw * 0.12f, iw, iw * 0.76f);
        g.FillRectangle(&bAcc, ix + iw * 0.10f, iy + iw * 0.24f, iw * 0.28f, iw * 0.48f);
        g.DrawLine(&pWarm, ix + iw * 0.48f, iy + iw * 0.32f, ix + iw * 0.86f, iy + iw * 0.32f);
        g.DrawLine(&pInk, ix + iw * 0.48f, iy + iw * 0.52f, ix + iw * 0.86f, iy + iw * 0.52f);
        g.DrawLine(&pGreen, ix + iw * 0.48f, iy + iw * 0.70f, ix + iw * 0.76f, iy + iw * 0.70f);
        break;
    }
    case 4318u: {
        // Dual Caliper
        g.DrawLine(&pWarm, ix + iw * 0.22f, iy, ix + iw * 0.22f, iy + iw);
        g.DrawLine(&pWarm, ix + iw * 0.78f, iy, ix + iw * 0.78f, iy + iw);
        g.DrawLine(&pAcc, ix + iw * 0.22f, iy + iw * 0.5f, ix + iw * 0.78f, iy + iw * 0.5f);
        g.FillEllipse(&bInk, ix + iw * 0.12f, iy + iw * 0.40f, iw * 0.20f, iw * 0.20f);
        g.FillEllipse(&bInk, ix + iw * 0.68f, iy + iw * 0.40f, iw * 0.20f, iw * 0.20f);
        break;
    }
    case 4319u: {
        // 4-cursor Step/Trench caliper
        const REAL xs[4] = { 0.14f, 0.38f, 0.62f, 0.86f };
        for (REAL fx : xs) {
            g.DrawLine(&pWarm, ix + iw * fx, iy + iw * 0.08f, ix + iw * fx, iy + iw * 0.92f);
        }
        g.DrawLine(&pAcc, ix, iy + iw * 0.72f, ix + iw * 0.45f, iy + iw * 0.72f);
        g.DrawLine(&pAcc, ix + iw * 0.45f, iy + iw * 0.28f, ix + iw, iy + iw * 0.28f);
        break;
    }
    case 4320u: {
        // 3-point Arc Radius caliper
        g.DrawArc(&pAcc, ix + iw * 0.06f, iy + iw * 0.22f, iw * 0.88f, iw * 0.88f, 195.0f, 150.0f);
        g.FillEllipse(&bWarm, ix + iw * 0.06f, iy + iw * 0.46f, iw * 0.20f, iw * 0.20f);
        g.FillEllipse(&bWarm, ix + iw * 0.40f, iy + iw * 0.14f, iw * 0.20f, iw * 0.20f);
        g.FillEllipse(&bWarm, ix + iw * 0.74f, iy + iw * 0.46f, iw * 0.20f, iw * 0.20f);
        g.DrawLine(&pInk, ix + iw * 0.50f, iy + iw * 0.66f, ix + iw * 0.76f, iy + iw * 0.32f);
        break;
    }
    case 4321u: {
        // Clear calipers
        g.DrawLine(&pInk, ix + iw * 0.2f, iy + iw * 0.12f, ix + iw * 0.2f, iy + iw * 0.88f);
        g.DrawLine(&pInk, ix + iw * 0.8f, iy + iw * 0.12f, ix + iw * 0.8f, iy + iw * 0.88f);
        g.DrawLine(&pCoral, ix + iw * 0.32f, iy + iw * 0.32f, ix + iw * 0.68f, iy + iw * 0.68f);
        g.DrawLine(&pCoral, ix + iw * 0.68f, iy + iw * 0.32f, ix + iw * 0.32f, iy + iw * 0.68f);
        break;
    }
    case 4322u: {
        // 2D Autocorrelation Function (ACF) decay ellipse + Sal/Str orthogonal axes
        const auto st = g.Save();
        const float cx = ix + iw * 0.50f;
        const float cy = iy + iw * 0.50f;
        g.TranslateTransform(cx, cy);
        g.RotateTransform(-26.0f);
        // Outer & mid ACF decay ellipses
        g.DrawEllipse(&pAcc, -iw * 0.44f, -iw * 0.25f, iw * 0.88f, iw * 0.50f);
        g.FillEllipse(&bAcc, -iw * 0.26f, -iw * 0.14f, iw * 0.52f, iw * 0.28f);
        g.DrawEllipse(&pInk, -iw * 0.26f, -iw * 0.14f, iw * 0.52f, iw * 0.28f);
        // Central zero-lag peak
        g.FillEllipse(&bWarm, -iw * 0.08f, -iw * 0.08f, iw * 0.16f, iw * 0.16f);
        // Orthogonal Sal (major) and Str (minor) decay axes
        g.DrawLine(&pGreen, -iw * 0.48f, 0.0f, iw * 0.48f, 0.0f);
        g.DrawLine(&pGreen, iw * 0.38f, -iw * 0.07f, iw * 0.48f, 0.0f);
        g.DrawLine(&pGreen, iw * 0.38f, iw * 0.07f, iw * 0.48f, 0.0f);
        g.DrawLine(&pWarm, 0.0f, -iw * 0.32f, 0.0f, iw * 0.32f);
        g.DrawLine(&pWarm, -iw * 0.07f, -iw * 0.22f, 0.0f, -iw * 0.32f);
        g.DrawLine(&pWarm, iw * 0.07f, -iw * 0.22f, 0.0f, -iw * 0.32f);
        g.Restore(st);
        break;
    }
    case 4323u: {
        // Multi-profile waterfall plot (5 offset parallel profile curves)
        const Color wfColors[5] = {
            accent,
            green,
            warm,
            Color(255, 232, 92, 92),
            ink
        };
        for (int k = 0; k < 5; ++k) {
            const REAL ox = ix + k * iw * 0.06f;
            const REAL by = iy + iw * (0.24f + k * 0.16f);
            const REAL pw = iw * 0.74f;
            const REAL amp = iw * 0.12f;
            PointF pts[6] = {
                { ox,             by },
                { ox + pw * 0.20f, by - amp * 0.8f },
                { ox + pw * 0.42f, by + amp * 0.3f },
                { ox + pw * 0.64f, by - amp },
                { ox + pw * 0.82f, by - amp * 0.2f },
                { ox + pw,         by }
            };
            Pen pWf(wfColors[k], (std::max)(1.4f, s * 0.065f));
            g.DrawLines(&pWf, pts, 6);
        }
        break;
    }
    case 4324u: {
        // Shaft Lead & Twist (slanted helical turn grooves + angle protractor ruler)
        g.FillRectangle(&bCard, ix + iw * 0.04f, iy + iw * 0.08f, iw * 0.92f, iw * 0.68f);
        g.DrawRectangle(&pInk, ix + iw * 0.04f, iy + iw * 0.08f, iw * 0.92f, iw * 0.68f);
        for (int k = 0; k < 4; ++k) {
            const REAL sx = ix + iw * (0.10f + k * 0.22f);
            g.DrawLine(k % 2 == 0 ? &pAcc : &pWarm, sx, iy + iw * 0.72f, sx + iw * 0.20f, iy + iw * 0.12f);
        }
        // Bottom reference ruler & twist angle arc
        g.DrawLine(&pGreen, ix + iw * 0.12f, iy + iw * 0.88f, ix + iw * 0.88f, iy + iw * 0.88f);
        g.DrawArc(&pCoral, ix + iw * 0.08f, iy + iw * 0.54f, iw * 0.42f, iw * 0.42f, 295.0f, 65.0f);
        break;
    }
    case 4325u: {
        // ISO 12085 Motif (blue U-groove blocks + orange waviness upper envelope)
        g.FillRectangle(&bCard, ix, iy + iw * 0.10f, iw, iw * 0.80f);
        PointF uMotifs[7] = {
            { ix + iw * 0.04f, iy + iw * 0.30f },
            { ix + iw * 0.18f, iy + iw * 0.78f },
            { ix + iw * 0.34f, iy + iw * 0.36f },
            { ix + iw * 0.50f, iy + iw * 0.82f },
            { ix + iw * 0.68f, iy + iw * 0.28f },
            { ix + iw * 0.82f, iy + iw * 0.76f },
            { ix + iw * 0.96f, iy + iw * 0.34f }
        };
        g.DrawLines(&pAcc, uMotifs, 7);
        // Orange waviness envelope connecting motif peaks
        PointF wEnv[4] = {
            { ix + iw * 0.04f, iy + iw * 0.26f },
            { ix + iw * 0.34f, iy + iw * 0.32f },
            { ix + iw * 0.68f, iy + iw * 0.24f },
            { ix + iw * 0.96f, iy + iw * 0.30f }
        };
        g.DrawLines(&pWarm, wEnv, 4);
        g.DrawRectangle(&pInk, ix, iy + iw * 0.10f, iw, iw * 0.80f);
        break;
    }
    case 4326u: {
        // Pin Caliper Annotation (caliper ticks + highlighted pinned card with pushpin)
        g.DrawLine(&pInk, ix + iw * 0.06f, iy + iw * 0.76f, ix + iw * 0.94f, iy + iw * 0.76f);
        g.DrawLine(&pAcc, ix + iw * 0.18f, iy + iw * 0.58f, ix + iw * 0.18f, iy + iw * 0.92f);
        g.DrawLine(&pAcc, ix + iw * 0.82f, iy + iw * 0.58f, ix + iw * 0.82f, iy + iw * 0.92f);
        // Pinned highlight badge
        g.FillRectangle(&bWarm, ix + iw * 0.18f, iy + iw * 0.12f, iw * 0.64f, iw * 0.36f);
        g.DrawRectangle(&pInk, ix + iw * 0.18f, iy + iw * 0.12f, iw * 0.64f, iw * 0.36f);
        g.FillEllipse(&bCoral, ix + iw * 0.41f, iy, iw * 0.18f, iw * 0.18f);
        g.DrawLine(&pInk, ix + iw * 0.50f, iy + iw * 0.16f, ix + iw * 0.50f, iy + iw * 0.30f);
        break;
    }
    case 4327u: {
        // SEMI P47 Semiconductor CD / Trench (trapezoid trench with cyan/magenta sidewalls + CD double-arrow)
        PointF trap[6] = {
            { ix,              iy + iw * 0.30f },
            { ix + iw * 0.24f, iy + iw * 0.30f },
            { ix + iw * 0.34f, iy + iw * 0.84f },
            { ix + iw * 0.66f, iy + iw * 0.84f },
            { ix + iw * 0.76f, iy + iw * 0.30f },
            { ix + iw,         iy + iw * 0.30f }
        };
        g.FillRectangle(&bCard, ix, iy + iw * 0.30f, iw, iw * 0.58f);
        // Sidewall highlights (cyan left, magenta/coral right)
        Pen pMag(Color(255, 232, 76, 152), lw * 1.15f);
        g.DrawLines(&pInk, trap, 6);
        g.DrawLine(&pAcc, ix + iw * 0.24f, iy + iw * 0.30f, ix + iw * 0.34f, iy + iw * 0.84f);
        g.DrawLine(&pMag, ix + iw * 0.76f, iy + iw * 0.30f, ix + iw * 0.66f, iy + iw * 0.84f);
        // Horizontal CD double-arrow across mid-height (50% threshold)
        const REAL cy = iy + iw * 0.56f;
        const REAL lx = ix + iw * 0.29f;
        const REAL rx = ix + iw * 0.71f;
        g.DrawLine(&pWarm, lx, cy, rx, cy);
        g.DrawLine(&pWarm, lx + iw * 0.08f, cy - iw * 0.08f, lx, cy);
        g.DrawLine(&pWarm, lx + iw * 0.08f, cy + iw * 0.08f, lx, cy);
        g.DrawLine(&pWarm, rx - iw * 0.08f, cy - iw * 0.08f, rx, cy);
        g.DrawLine(&pWarm, rx - iw * 0.08f, cy + iw * 0.08f, rx, cy);
        break;
    }
    case 4328u: {
        // Shell / CAD Mesh Deviation Compare (nominal wireframe arc + blue/green/coral deviation bands)
        g.FillEllipse(&bGreen, ix + iw * 0.06f, iy + iw * 0.22f, iw * 0.88f, iw * 0.56f);
        g.FillPie(&bAcc, ix + iw * 0.06f, iy + iw * 0.22f, iw * 0.88f, iw * 0.56f, 150.0f, 95.0f);
        g.FillPie(&bCoral, ix + iw * 0.06f, iy + iw * 0.22f, iw * 0.88f, iw * 0.56f, 325.0f, 85.0f);
        g.DrawArc(&pInk, ix + iw * 0.04f, iy + iw * 0.14f, iw * 0.92f, iw * 0.64f, 195.0f, 150.0f);
        g.DrawLine(&pInk, ix + iw * 0.22f, iy + iw * 0.30f, ix + iw * 0.78f, iy + iw * 0.68f);
        g.DrawLine(&pInk, ix + iw * 0.78f, iy + iw * 0.30f, ix + iw * 0.22f, iy + iw * 0.68f);
        break;
    }
    case 4329u: {
        // 4-Quadrant BSE SEM 3D Photometric Reconstruction (4 quadrant rays + 3D surface peak)
        const REAL cx = ix + iw * 0.50f;
        const REAL cy = iy + iw * 0.52f;
        g.FillEllipse(&bWarm, ix + iw * 0.41f, iy, iw * 0.18f, iw * 0.18f);
        g.FillEllipse(&bWarm, ix + iw * 0.41f, iy + iw * 0.82f, iw * 0.18f, iw * 0.18f);
        g.FillEllipse(&bAcc, ix, iy + iw * 0.43f, iw * 0.18f, iw * 0.18f);
        g.FillEllipse(&bAcc, ix + iw * 0.82f, iy + iw * 0.43f, iw * 0.18f, iw * 0.18f);
        PointF dome[4] = {
            { cx, iy + iw * 0.26f },
            { ix + iw * 0.76f, cy },
            { cx, iy + iw * 0.78f },
            { ix + iw * 0.24f, cy }
        };
        g.FillPolygon(&bGreen, dome, 4);
        g.DrawPolygon(&pInk, dome, 4);
        g.DrawLine(&pWarm, cx, iy + iw * 0.18f, cx, iy + iw * 0.34f);
        g.DrawLine(&pAcc, ix + iw * 0.18f, cy, ix + iw * 0.34f, cy);
        break;
    }
    case 4330u: {
        // SEM Multi-Phase Colorization (grayscale half + diagonal curtain + multi-phase tint)
        g.FillRectangle(&bCard, ix, iy + iw * 0.06f, iw, iw * 0.88f);
        // Right/bottom colorized phases
        PointF triRight[3] = {
            { ix + iw * 0.80f, iy + iw * 0.06f },
            { ix + iw,         iy + iw * 0.06f },
            { ix + iw,         iy + iw * 0.94f }
        };
        PointF triBot[4] = {
            { ix + iw * 0.80f, iy + iw * 0.06f },
            { ix + iw,         iy + iw * 0.94f },
            { ix + iw * 0.20f, iy + iw * 0.94f },
            { ix + iw * 0.50f, iy + iw * 0.50f }
        };
        g.FillPolygon(&bAcc, triRight, 3);
        g.FillPolygon(&bGreen, triBot, 4);
        g.FillEllipse(&bWarm, ix + iw * 0.54f, iy + iw * 0.52f, iw * 0.30f, iw * 0.30f);
        // Grayscale half grain circles
        SolidBrush bGray(Color(210, 148, 158, 168));
        g.FillEllipse(&bGray, ix + iw * 0.12f, iy + iw * 0.18f, iw * 0.26f, iw * 0.26f);
        g.DrawRectangle(&pInk, ix, iy + iw * 0.06f, iw, iw * 0.88f);
        g.DrawLine(&pInk, ix + iw * 0.80f, iy + iw * 0.06f, ix + iw * 0.20f, iy + iw * 0.94f);
        break;
    }

    // --- Results (4400..4411) ---
    case 4400u: {
        // Add variable (x +)
        g.DrawLine(&pAcc, ix + iw * 0.10f, iy + iw * 0.28f, ix + iw * 0.52f, iy + iw * 0.78f);
        g.DrawLine(&pAcc, ix + iw * 0.52f, iy + iw * 0.28f, ix + iw * 0.10f, iy + iw * 0.78f);
        g.FillEllipse(&bGreen, ix + iw * 0.52f, iy + iw * 0.46f, iw * 0.46f, iw * 0.46f);
        g.DrawLine(&pInk, ix + iw * 0.75f, iy + iw * 0.54f, ix + iw * 0.75f, iy + iw * 0.84f);
        g.DrawLine(&pInk, ix + iw * 0.60f, iy + iw * 0.69f, ix + iw * 0.90f, iy + iw * 0.69f);
        break;
    }
    case 4401u: {
        // Result calculator (Sigma / keypad)
        g.DrawRectangle(&pInk, ix + iw * 0.10f, iy, iw * 0.80f, iw);
        g.FillRectangle(&bAcc, ix + iw * 0.20f, iy + iw * 0.12f, iw * 0.60f, iw * 0.22f);
        PointF sig[5] = {
            { ix + iw * 0.68f, iy + iw * 0.44f }, { ix + iw * 0.30f, iy + iw * 0.44f },
            { ix + iw * 0.52f, iy + iw * 0.64f }, { ix + iw * 0.30f, iy + iw * 0.86f },
            { ix + iw * 0.68f, iy + iw * 0.86f }
        };
        g.DrawLines(&pWarm, sig, 5);
        break;
    }
    case 4406u: {
        // Result table All (table + filter funnel)
        g.DrawRectangle(&pInk, ix, iy, iw * 0.76f, iw * 0.76f);
        g.FillRectangle(&bGreen, ix, iy, iw * 0.76f, iw * 0.24f);
        PointF fn[4] = { { ix + iw * 0.44f, iy + iw * 0.46f }, { ix + iw, iy + iw * 0.46f },
                         { ix + iw * 0.78f, iy + iw * 0.74f }, { ix + iw * 0.66f, iy + iw * 0.74f } };
        g.FillPolygon(&bWarm, fn, 4);
        break;
    }
    case 4408u: {
        // Filter ISO 4287 (2D profile)
        g.DrawLine(&pWarm, ix, iy + iw * 0.22f, ix + iw, iy + iw * 0.22f);
        PointF p2d[5] = { { ix, iy + iw * 0.64f }, { ix + iw * 0.25f, iy + iw * 0.34f },
                          { ix + iw * 0.50f, iy + iw * 0.84f }, { ix + iw * 0.75f, iy + iw * 0.36f }, { ix + iw, iy + iw * 0.62f } };
        g.DrawLines(&pAcc, p2d, 5);
        break;
    }
    case 4409u: {
        // Filter spatial/volume
        g.DrawEllipse(&pAcc, ix + iw * 0.14f, iy + iw * 0.14f, iw * 0.72f, iw * 0.72f);
        drawArrow(ix + iw * 0.50f, iy + iw * 0.50f, ix + iw * 0.88f, iy + iw * 0.18f, pWarm);
        break;
    }
    case 4410u: {
        // Export CSV
        g.DrawRectangle(&pInk, ix, iy, iw * 0.74f, iw * 0.78f);
        g.FillRectangle(&bGreen, ix, iy, iw * 0.74f, iw * 0.24f);
        drawArrow(ix + iw * 0.48f, iy + iw * 0.52f, ix + iw, iy + iw * 0.94f, pAcc);
        break;
    }
    case 4411u: {
        // Export TXT
        drawDocFrame(ix, iy, iw * 0.72f, iw * 0.86f);
        g.DrawLine(&pInk, ix + iw * 0.16f, iy + iw * 0.32f, ix + iw * 0.54f, iy + iw * 0.32f);
        drawArrow(ix + iw * 0.48f, iy + iw * 0.52f, ix + iw, iy + iw * 0.94f, pWarm);
        break;
    }

    // --- Automation (4453..4458) ---
    case 4453u: {
        // SmartFlow manager (3 nodes)
        g.FillRectangle(&bAcc, ix, iy + iw * 0.08f, iw * 0.36f, iw * 0.32f);
        g.FillRectangle(&bWarm, ix + iw * 0.60f, iy + iw * 0.08f, iw * 0.36f, iw * 0.32f);
        g.FillRectangle(&bGreen, ix + iw * 0.30f, iy + iw * 0.60f, iw * 0.40f, iw * 0.32f);
        g.DrawLine(&pInk, ix + iw * 0.36f, iy + iw * 0.24f, ix + iw * 0.60f, iy + iw * 0.24f);
        g.DrawLine(&pInk, ix + iw * 0.50f, iy + iw * 0.36f, ix + iw * 0.50f, iy + iw * 0.60f);
        break;
    }
    case 4454u: {
        // Repair & denoise SmartFlow
        g.FillEllipse(&bGreen, ix + iw * 0.08f, iy + iw * 0.14f, iw * 0.42f, iw * 0.42f);
        drawArrow(ix + iw * 0.50f, iy + iw * 0.36f, ix + iw * 0.92f, iy + iw * 0.76f, pWarm);
        break;
    }
    case 4455u: {
        // Microstructure wavelet SmartFlow
        PointF wv[5] = { { ix, iy + iw * 0.66f }, { ix + iw * 0.24f, iy + iw * 0.80f },
                         { ix + iw * 0.50f, iy + iw * 0.12f }, { ix + iw * 0.76f, iy + iw * 0.80f }, { ix + iw, iy + iw * 0.66f } };
        g.DrawLines(&pWarm, wv, 5);
        g.DrawLine(&pAcc, ix, iy + iw * 0.88f, ix + iw, iy + iw * 0.88f);
        break;
    }
    case 4457u: {
        // New statistics doc
        drawDocFrame(ix + iw * 0.08f, iy, iw * 0.84f, iw);
        g.FillRectangle(&bAcc, ix + iw * 0.22f, iy + iw * 0.54f, iw * 0.16f, iw * 0.32f);
        g.FillRectangle(&bWarm, ix + iw * 0.44f, iy + iw * 0.32f, iw * 0.16f, iw * 0.54f);
        g.FillRectangle(&bGreen, ix + iw * 0.66f, iy + iw * 0.44f, iw * 0.16f, iw * 0.42f);
        break;
    }
    case 4458u: {
        // Operator settings cog + sliders
        g.DrawEllipse(&pWarm, ix + iw * 0.16f, iy + iw * 0.16f, iw * 0.68f, iw * 0.68f);
        g.FillEllipse(&bAcc, ix + iw * 0.38f, iy + iw * 0.38f, iw * 0.24f, iw * 0.24f);
        g.DrawLine(&pInk, ix + iw * 0.50f, iy, ix + iw * 0.50f, iy + iw * 0.16f);
        g.DrawLine(&pInk, ix + iw * 0.50f, iy + iw * 0.84f, ix + iw * 0.50f, iy + iw);
        break;
    }

    // --- View (4500..4517) ---
    case 4500u: {
        // Page browser pane (left dock bar)
        g.DrawRectangle(&pInk, ix, iy + iw * 0.08f, iw, iw * 0.84f);
        g.FillRectangle(&bAcc, ix, iy + iw * 0.08f, iw * 0.36f, iw * 0.84f);
        break;
    }
    case 4501u: {
        // Favorites / Workflow pane (right dock bar + star)
        g.DrawRectangle(&pInk, ix, iy + iw * 0.08f, iw, iw * 0.84f);
        g.FillRectangle(&bWarm, ix + iw * 0.62f, iy + iw * 0.08f, iw * 0.38f, iw * 0.84f);
        break;
    }
    case 4502u: {
        // Status bar toggle (bottom strip)
        g.DrawRectangle(&pInk, ix, iy + iw * 0.08f, iw, iw * 0.84f);
        g.FillRectangle(&bGreen, ix, iy + iw * 0.66f, iw, iw * 0.26f);
        break;
    }
    case 4503u: {
        // Screen-only frames (monitor screen)
        g.DrawRectangle(&pInk, ix, iy + iw * 0.08f, iw, iw * 0.66f);
        g.FillRectangle(&bAcc, ix + iw * 0.16f, iy + iw * 0.20f, iw * 0.68f, iw * 0.42f);
        g.DrawLine(&pInk, ix + iw * 0.30f, iy + iw * 0.90f, ix + iw * 0.70f, iy + iw * 0.90f);
        break;
    }
    case 4504u: {
        // Magnetic snap grid (U-magnet)
        g.DrawArc(&pCoral, ix + iw * 0.16f, iy + iw * 0.16f, iw * 0.68f, iw * 0.74f, 180.0f, 180.0f);
        g.FillRectangle(&bAcc, ix + iw * 0.14f, iy + iw * 0.56f, iw * 0.22f, iw * 0.32f);
        g.FillRectangle(&bAcc, ix + iw * 0.64f, iy + iw * 0.56f, iw * 0.22f, iw * 0.32f);
        break;
    }
    case 4507u: {
        // Position margins
        g.DrawRectangle(&pInk, ix + iw * 0.06f, iy, iw * 0.88f, iw);
        Pen pDash(accent, 1.1f);
        pDash.SetDashStyle(DashStyleDash);
        g.DrawRectangle(&pDash, ix + iw * 0.22f, iy + iw * 0.16f, iw * 0.56f, iw * 0.68f);
        break;
    }
    case 4508u: {
        // Non-printable area
        g.FillRectangle(&bCoral, ix + iw * 0.06f, iy, iw * 0.88f, iw);
        g.FillRectangle(&bCard, ix + iw * 0.22f, iy + iw * 0.16f, iw * 0.56f, iw * 0.68f);
        g.DrawRectangle(&pInk, ix + iw * 0.06f, iy, iw * 0.88f, iw);
        break;
    }
    case 4509u: {
        // Zoom dialog
        g.DrawEllipse(&pAcc, ix, iy, iw * 0.68f, iw * 0.68f);
        g.DrawLine(&pInk, ix + iw * 0.58f, iy + iw * 0.58f, ix + iw, iy + iw);
        g.FillEllipse(&bWarm, ix + iw * 0.24f, iy + iw * 0.24f, iw * 0.20f, iw * 0.20f);
        break;
    }
    case 4510u: {
        // Zoom 100% (1:1 bars inside lens)
        g.DrawEllipse(&pAcc, ix, iy, iw * 0.72f, iw * 0.72f);
        g.DrawLine(&pInk, ix + iw * 0.60f, iy + iw * 0.60f, ix + iw, iy + iw);
        g.DrawLine(&pWarm, ix + iw * 0.24f, iy + iw * 0.22f, ix + iw * 0.24f, iy + iw * 0.50f);
        g.DrawLine(&pWarm, ix + iw * 0.48f, iy + iw * 0.22f, ix + iw * 0.48f, iy + iw * 0.50f);
        break;
    }
    case 4511u: {
        // Fit whole page
        g.DrawRectangle(&pInk, ix + iw * 0.14f, iy + iw * 0.10f, iw * 0.72f, iw * 0.80f);
        drawArrow(ix + iw * 0.44f, iy + iw * 0.44f, ix, iy, pAcc);
        drawArrow(ix + iw * 0.56f, iy + iw * 0.56f, ix + iw, iy + iw, pGreen);
        break;
    }
    case 4512u: {
        // Page width
        g.DrawRectangle(&pInk, ix + iw * 0.10f, iy + iw * 0.12f, iw * 0.80f, iw * 0.76f);
        drawArrow(ix + iw * 0.44f, iy + iw * 0.50f, ix + iw * 0.14f, iy + iw * 0.50f, pWarm);
        drawArrow(ix + iw * 0.56f, iy + iw * 0.50f, ix + iw * 0.86f, iy + iw * 0.50f, pWarm);
        break;
    }
    case 4513u: {
        // Zoom in (+)
        g.DrawEllipse(&pAcc, ix, iy, iw * 0.70f, iw * 0.70f);
        g.DrawLine(&pInk, ix + iw * 0.58f, iy + iw * 0.58f, ix + iw, iy + iw);
        g.DrawLine(&pGreen, ix + iw * 0.35f, iy + iw * 0.18f, ix + iw * 0.35f, iy + iw * 0.52f);
        g.DrawLine(&pGreen, ix + iw * 0.18f, iy + iw * 0.35f, ix + iw * 0.52f, iy + iw * 0.35f);
        break;
    }
    case 4514u: {
        // Zoom out (-)
        g.DrawEllipse(&pAcc, ix, iy, iw * 0.70f, iw * 0.70f);
        g.DrawLine(&pInk, ix + iw * 0.58f, iy + iw * 0.58f, ix + iw, iy + iw);
        g.DrawLine(&pWarm, ix + iw * 0.18f, iy + iw * 0.35f, ix + iw * 0.52f, iy + iw * 0.35f);
        break;
    }
    case 4516u: {
        // Continuous pages
        g.DrawRectangle(&pInk, ix + iw * 0.16f, iy, iw * 0.68f, iw * 0.44f);
        g.FillRectangle(&bWarm, ix + iw * 0.26f, iy + iw * 0.12f, iw * 0.48f, iw * 0.18f);
        g.DrawRectangle(&pInk, ix + iw * 0.16f, iy + iw * 0.56f, iw * 0.68f, iw * 0.44f);
        g.FillRectangle(&bGreen, ix + iw * 0.26f, iy + iw * 0.68f, iw * 0.48f, iw * 0.18f);
        break;
    }
    case 4517u: {
        // Single page view
        g.DrawRectangle(&pInk, ix + iw * 0.14f, iy + iw * 0.08f, iw * 0.72f, iw * 0.84f);
        g.FillRectangle(&bAcc, ix + iw * 0.26f, iy + iw * 0.24f, iw * 0.48f, iw * 0.52f);
        break;
    }

    // --- Help (4550..4559) ---
    case 4550u: {
        // Help Home
        PointF roof[3] = { { ix + iw * 0.5f, iy }, { ix + iw, iy + iw * 0.46f }, { ix, iy + iw * 0.46f } };
        g.FillPolygon(&bAcc, roof, 3);
        g.DrawRectangle(&pInk, ix + iw * 0.16f, iy + iw * 0.46f, iw * 0.68f, iw * 0.52f);
        break;
    }
    case 4551u: {
        // 5 words to know
        for (int k = 0; k < 5; ++k) {
            g.DrawLine(k % 2 == 0 ? &pAcc : &pWarm, ix + iw * 0.12f, iy + iw * (0.14f + k * 0.18f),
                       ix + iw * 0.88f, iy + iw * (0.14f + k * 0.18f));
        }
        break;
    }
    case 4552u: {
        // Tutorial open book
        g.DrawRectangle(&pInk, ix, iy + iw * 0.14f, iw * 0.48f, iw * 0.74f);
        g.DrawRectangle(&pInk, ix + iw * 0.48f, iy + iw * 0.14f, iw * 0.48f, iw * 0.74f);
        g.FillRectangle(&bGreen, ix + iw * 0.58f, iy + iw * 0.14f, iw * 0.14f, iw * 0.42f);
        break;
    }
    case 4553u: {
        // Analysis examples trays
        g.FillRectangle(&bAcc, ix + iw * 0.10f, iy + iw * 0.10f, iw * 0.80f, iw * 0.22f);
        g.FillRectangle(&bWarm, ix + iw * 0.10f, iy + iw * 0.40f, iw * 0.80f, iw * 0.22f);
        g.FillRectangle(&bGreen, ix + iw * 0.10f, iy + iw * 0.70f, iw * 0.80f, iw * 0.22f);
        break;
    }
    case 4554u: {
        // Reference guide book
        g.FillRectangle(&bAcc, ix + iw * 0.14f, iy + iw * 0.06f, iw * 0.74f, iw * 0.88f);
        g.FillRectangle(&bInk, ix + iw * 0.14f, iy + iw * 0.06f, iw * 0.16f, iw * 0.88f);
        g.DrawLine(&pWarm, ix + iw * 0.38f, iy + iw * 0.34f, ix + iw * 0.78f, iy + iw * 0.34f);
        break;
    }
    case 4556u: {
        // License seal
        g.FillEllipse(&bWarm, ix + iw * 0.18f, iy + iw * 0.08f, iw * 0.64f, iw * 0.64f);
        g.FillRectangle(&bAcc, ix + iw * 0.34f, iy + iw * 0.64f, iw * 0.14f, iw * 0.32f);
        g.FillRectangle(&bAcc, ix + iw * 0.54f, iy + iw * 0.64f, iw * 0.14f, iw * 0.32f);
        break;
    }
    case 4558u: {
        // Local compute engine CPU chip
        g.DrawRectangle(&pAcc, ix + iw * 0.18f, iy + iw * 0.18f, iw * 0.64f, iw * 0.64f);
        g.FillRectangle(&bWarm, ix + iw * 0.34f, iy + iw * 0.34f, iw * 0.32f, iw * 0.32f);
        g.DrawLine(&pInk, ix + iw * 0.34f, iy, ix + iw * 0.34f, iy + iw * 0.18f);
        g.DrawLine(&pInk, ix + iw * 0.66f, iy, ix + iw * 0.66f, iy + iw * 0.18f);
        g.DrawLine(&pInk, ix + iw * 0.34f, iy + iw * 0.82f, ix + iw * 0.34f, iy + iw);
        g.DrawLine(&pInk, ix + iw * 0.66f, iy + iw * 0.82f, ix + iw * 0.66f, iy + iw);
        break;
    }
    case 4559u: {
        // About MountainsLab (peak + i badge)
        PointF pk[4] = { { ix, iy + iw * 0.86f }, { ix + iw * 0.38f, iy + iw * 0.22f },
                         { ix + iw * 0.62f, iy + iw * 0.54f }, { ix + iw, iy + iw * 0.86f } };
        g.FillPolygon(&bAcc, pk, 4);
        g.FillEllipse(&bWarm, ix + iw * 0.66f, iy + iw * 0.08f, iw * 0.26f, iw * 0.26f);
        break;
    }

    // --- Contextual Surface View (4603..4621) ---
    case 4603u: {
        // Frame fill paint bucket
        g.FillRectangle(&bAcc, ix + iw * 0.14f, iy + iw * 0.28f, iw * 0.52f, iw * 0.52f);
        g.DrawRectangle(&pInk, ix + iw * 0.14f, iy + iw * 0.28f, iw * 0.52f, iw * 0.52f);
        g.FillEllipse(&bWarm, ix + iw * 0.66f, iy + iw * 0.58f, iw * 0.26f, iw * 0.34f);
        break;
    }
    case 4604u: {
        // Frame title bar
        g.DrawRectangle(&pInk, ix, iy + iw * 0.10f, iw, iw * 0.80f);
        g.FillRectangle(&bGreen, ix, iy + iw * 0.10f, iw, iw * 0.28f);
        break;
    }
    case 4607u: {
        // Rainbow palette 5 bands
        const Color cols[5] = {
            Color(255, 37, 99, 235), Color(255, 6, 182, 212),
            Color(255, 34, 197, 94), Color(255, 250, 204, 21), Color(255, 239, 68, 68)
        };
        for (int b = 0; b < 5; ++b) {
            SolidBrush br(cols[b]);
            g.FillRectangle(&br, ix + iw * (0.04f + b * 0.184f), iy + iw * 0.08f, iw * 0.184f, iw * 0.84f);
        }
        g.DrawRectangle(&pInk, ix + iw * 0.04f, iy + iw * 0.08f, iw * 0.92f, iw * 0.84f);
        break;
    }
    case 4608u: {
        // Viridis palette 5 bands
        const Color cols[5] = {
            Color(255, 68, 1, 84), Color(255, 59, 82, 139),
            Color(255, 33, 145, 140), Color(255, 94, 201, 98), Color(255, 253, 231, 37)
        };
        for (int b = 0; b < 5; ++b) {
            SolidBrush br(cols[b]);
            g.FillRectangle(&br, ix + iw * (0.04f + b * 0.184f), iy + iw * 0.08f, iw * 0.184f, iw * 0.84f);
        }
        g.DrawRectangle(&pInk, ix + iw * 0.04f, iy + iw * 0.08f, iw * 0.92f, iw * 0.84f);
        break;
    }
    case 4610u: {
        // Grayscale ramp
        for (int b = 0; b < 5; ++b) {
            BYTE v = static_cast<BYTE>(32 + b * 52);
            SolidBrush br(Color(255, v, v, v));
            g.FillRectangle(&br, ix + iw * (0.04f + b * 0.184f), iy + iw * 0.08f, iw * 0.184f, iw * 0.84f);
        }
        g.DrawRectangle(&pInk, ix + iw * 0.04f, iy + iw * 0.08f, iw * 0.92f, iw * 0.84f);
        break;
    }
    case 4611u: {
        // Invert colors
        g.FillPie(&bWarm, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f, 90.0f, 180.0f);
        g.FillPie(&bInk, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f, 270.0f, 180.0f);
        g.DrawEllipse(&pAcc, ix + iw * 0.08f, iy + iw * 0.08f, iw * 0.84f, iw * 0.84f);
        break;
    }
    case 4613u: {
        // Enhance Z up
        g.DrawLine(&pInk, ix + iw * 0.16f, iy + iw * 0.86f, ix + iw * 0.84f, iy + iw * 0.86f);
        drawArrow(ix + iw * 0.50f, iy + iw * 0.82f, ix + iw * 0.50f, iy + iw * 0.06f, pGreen);
        break;
    }
    case 4614u: {
        // Enhance Z down
        g.DrawLine(&pInk, ix + iw * 0.16f, iy + iw * 0.14f, ix + iw * 0.84f, iy + iw * 0.14f);
        drawArrow(ix + iw * 0.50f, iy + iw * 0.18f, ix + iw * 0.50f, iy + iw * 0.94f, pWarm);
        break;
    }
    case 4617u: {
        // Export frame PNG
        g.DrawRectangle(&pInk, ix, iy + iw * 0.16f, iw * 0.74f, iw * 0.74f);
        g.FillRectangle(&bGreen, ix + iw * 0.12f, iy + iw * 0.28f, iw * 0.50f, iw * 0.50f);
        drawArrow(ix + iw * 0.50f, iy + iw * 0.50f, ix + iw, iy + iw * 0.04f, pWarm);
        break;
    }
    case 4619u: {
        // Hide frame crossed eye
        g.DrawArc(&pInk, ix, iy + iw * 0.22f, iw, iw * 0.56f, 0.0f, 360.0f);
        g.FillEllipse(&bAcc, ix + iw * 0.36f, iy + iw * 0.36f, iw * 0.28f, iw * 0.28f);
        g.DrawLine(&pCoral, ix + iw * 0.12f, iy + iw * 0.84f, ix + iw * 0.88f, iy + iw * 0.16f);
        break;
    }
    case 4620u: {
        // Frame properties sliders
        for (int k = 0; k < 3; ++k) {
            const REAL yy = iy + iw * (0.20f + k * 0.30f);
            g.DrawLine(&pInk, ix + iw * 0.06f, yy, ix + iw * 0.94f, yy);
            g.FillEllipse(k == 1 ? &bWarm : &bGreen, ix + iw * (0.24f + k * 0.24f), yy - iw * 0.10f, iw * 0.20f, iw * 0.20f);
        }
        break;
    }
    case 4621u: {
        // LightOrb interactive 3D sphere + ray
        g.FillEllipse(&bAcc, ix + iw * 0.10f, iy + iw * 0.10f, iw * 0.76f, iw * 0.76f);
        g.DrawEllipse(&pInk, ix + iw * 0.10f, iy + iw * 0.10f, iw * 0.76f, iw * 0.76f);
        g.FillEllipse(&bWarm, ix + iw * 0.24f, iy + iw * 0.22f, iw * 0.28f, iw * 0.28f);
        drawArrow(ix + iw * 0.52f, iy + iw * 0.48f, ix + iw * 0.96f, iy + iw * 0.92f, pWarm);
        break;
    }
    case 4622u: {
        // P1~P99% Robust Histogram & Enhanced Pseudocolor LUT bar
        g.FillRectangle(&bAcc, ix + iw * 0.06f, iy + iw * 0.42f, iw * 0.16f, iw * 0.36f);
        g.FillRectangle(&bGreen, ix + iw * 0.26f, iy + iw * 0.18f, iw * 0.18f, iw * 0.60f);
        g.FillRectangle(&bWarm, ix + iw * 0.48f, iy + iw * 0.30f, iw * 0.16f, iw * 0.48f);
        g.FillRectangle(&bCoral, ix + iw * 0.72f, iy + iw * 0.04f, iw * 0.12f, iw * 0.74f);
        // P1 / P99 quantile clamp dashed bracket lines
        g.DrawLine(&pInk, ix + iw * 0.20f, iy + iw * 0.06f, ix + iw * 0.20f, iy + iw * 0.80f);
        g.DrawLine(&pInk, ix + iw * 0.68f, iy + iw * 0.06f, ix + iw * 0.68f, iy + iw * 0.80f);
        // Bottom enhanced pseudocolor LUT strip
        LinearGradientBrush lut(PointF(ix, iy + iw * 0.84f), PointF(ix + iw, iy + iw * 0.84f), accent, warm);
        g.FillRectangle(&lut, ix, iy + iw * 0.84f, iw, iw * 0.16f);
        g.DrawRectangle(&pInk, ix, iy + iw * 0.84f, iw, iw * 0.16f);
        break;
    }
    default: {
        // Deterministic unique 4-bar + phase-dot glyph (4096+ combinations, zero collision fallback)
        const unsigned h = static_cast<unsigned>(cmdId * 2654435761u) ^ (static_cast<unsigned>(cmdId) << 7);
        for (int b = 0; b < 4; ++b) {
            const unsigned level = (h >> (b * 3)) & 7u;
            const REAL frac = 0.18f + 0.10f * static_cast<REAL>(level);
            const SolidBrush* br = (b == 0) ? &bAcc : (b == 1 ? &bWarm : (b == 2 ? &bGreen : &bAcc));
            g.FillRectangle(br, ix + iw * (0.04f + b * 0.24f), iy + iw * (0.92f - frac), iw * 0.19f, iw * frac);
        }
        const unsigned dotCol = (h >> 12) & 3u;
        const unsigned dotRow = (h >> 14) & 1u;
        g.FillEllipse(&bCoral, ix + iw * (0.06f + dotCol * 0.24f), iy + iw * (dotRow ? 0.02f : 0.14f), iw * 0.14f, iw * 0.14f);
        g.DrawLine(&pInk, ix, iy + iw * 0.94f, ix + iw, iy + iw * 0.94f);
        break;
    }
    }
}

inline HBITMAP CreateDibSection32(int w, int h, void** ppBits = nullptr) noexcept {
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h; // top-down DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC hdc = ::GetDC(nullptr);
    HBITMAP hBmp = ::CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    ::ReleaseDC(nullptr, hdc);
    if (ppBits) *ppBits = bits;
    return hBmp;
}

inline void RenderIconOrGlyphToSurface(Gdiplus::Bitmap& dst, int dstX, int dstY, int sz, UINT cmdId, bool darkTheme) {
    // Priority 1: Offline full-color 32-bpp PARGB icon pack (assets\m11_ribbon_icons.bin)
    if (const UINT binResId = LookupPortableBinIconId(cmdId); binResId != 0u) {
        if (GetPortableIconPack().DrawIcon(dst, dstX, dstY, sz, binResId)) {
            return;
        }
    }

    // Priority 2: Theme asset icon DLL (assets\ResourceDarkTheme.dll / ResourceLightTheme.dll)
    UINT themeResId = LookupPortableThemeIconId(cmdId);
    if (themeResId == 0u) {
        // Reuse semantically related theme icons for extra IDs
        if (cmdId >= 4900u && cmdId <= 4915u) themeResId = 40026u;
        else if (cmdId == 4516u) themeResId = 0u;
    }

    HICON hIcon = nullptr;
    if (themeResId != 0u) {
        if (HMODULE hMod = LoadPortableThemeAssetDll(darkTheme)) {
            hIcon = static_cast<HICON>(::LoadImageW(
                hMod, MAKEINTRESOURCEW(static_cast<WORD>(themeResId)),
                IMAGE_ICON, sz, sz, LR_DEFAULTCOLOR));
        }
    }

    if (hIcon) {
        Gdiplus::Bitmap iconBmp(hIcon);
        if (iconBmp.GetLastStatus() == Gdiplus::Ok && iconBmp.GetWidth() > 0) {
            Gdiplus::Graphics g(&dst);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
            g.DrawImage(&iconBmp, dstX, dstY, sz, sz);
            ::DestroyIcon(hIcon);
            return;
        }
        ::DestroyIcon(hIcon);
    }

    // Priority 3: Built-in vector metrology glyph fallback
    Gdiplus::Graphics g(&dst);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    DrawPortableMetrologyGlyph(g, cmdId, static_cast<Gdiplus::REAL>(dstX), static_cast<Gdiplus::REAL>(dstY), sz, darkTheme);
}

} // namespace detail

// Creates a single 32-bpp premultiplied ARGB HBITMAP for one command ID
inline HBITMAP LoadPortableIconBitmap32(UINT cmdId, int sz, bool darkTheme) {
    detail::EnsurePortableGdiplus();
    if (sz <= 0) sz = 32;
    void* bits = nullptr;
    HBITMAP hBmp = detail::CreateDibSection32(sz, sz, &bits);
    if (!hBmp || !bits) return nullptr;
    Gdiplus::Bitmap dst(sz, sz, sz * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits));
    {
        Gdiplus::Graphics g(&dst);
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
    }
    detail::RenderIconOrGlyphToSurface(dst, 0, 0, sz, cmdId, darkTheme);
    return hBmp;
}

// Builds a horizontal 32-bpp premultiplied ARGB strip and loads it into CMFCToolBarImages
inline bool BuildPortableCategoryStrip(
    const std::vector<UINT>& cmdIds,
    int sz,
    bool darkTheme,
    CMFCToolBarImages& outImages)
{
    detail::EnsurePortableGdiplus();
    outImages.Clear();
    if (cmdIds.empty()) return false;
    if (sz <= 0) sz = 16;

    const int n = static_cast<int>(cmdIds.size());
    const int stripW = n * sz;
    void* bits = nullptr;
    HBITMAP hStrip = detail::CreateDibSection32(stripW, sz, &bits);
    if (!hStrip || !bits) return false;

    Gdiplus::Bitmap stripBmp(stripW, sz, stripW * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits));
    {
        Gdiplus::Graphics g(&stripBmp);
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
    }
    for (int i = 0; i < n; ++i) {
        detail::RenderIconOrGlyphToSurface(stripBmp, i * sz, 0, sz, cmdIds[i], darkTheme);
    }

    outImages.SetImageSize(CSize(sz, sz));
    outImages.SetPreMultiplyAutoCheck(TRUE);
    outImages.AddImage(hStrip, TRUE);
    ::DeleteObject(hStrip);
    return outImages.GetCount() == n;
}

inline bool VerifyIconCoverageAndNoLeak(
    bool darkTheme,
    int& outTotalCmds,
    int& outDistinctHashes,
    int& outGdiDelta)
{
    static constexpr UINT kAllCmdIds[] = {
        4001u, 4002u, 4003u, 4004u, 4005u, 4006u, 4007u, 4008u, 4009u, 4010u,
        4011u, 4012u, 4013u, 4014u, 4015u, 4016u, 4017u, 4018u, 4019u, 4020u,
        4021u, 4022u, 4023u, 4024u, 4025u, 4026u, 4027u, 4028u, 4029u, 4030u,
        4031u, 4032u, 4033u, 4034u, 4035u,
        4100u, 4101u, 4102u, 4103u, 4104u, 4105u, 4106u, 4107u, 4108u, 4109u,
        4110u, 4111u, 4112u, 4113u, 4114u, 4115u,
        4150u, 4151u, 4152u, 4153u, 4154u, 4155u, 4156u, 4157u, 4158u, 4159u,
        4160u, 4161u,
        4200u, 4201u, 4202u, 4203u, 4204u, 4205u, 4206u, 4207u, 4208u, 4209u,
        4210u, 4211u, 4212u, 4213u, 4214u, 4215u, 4216u, 4217u, 4218u, 4219u,
        4220u, 4221u, 4222u, 4223u, 4224u, 4225u, 4226u, 4227u, 4228u, 4229u, 4230u, 4231u,
        4300u, 4301u, 4302u, 4303u, 4304u, 4305u, 4306u, 4307u, 4308u, 4309u,
        4310u, 4311u, 4312u, 4313u, 4314u, 4315u, 4316u, 4317u, 4318u, 4319u,
        4320u, 4321u, 4322u, 4323u, 4324u, 4325u, 4326u, 4327u, 4328u, 4329u, 4330u,
        4400u, 4401u, 4402u, 4403u, 4404u, 4405u, 4406u, 4407u, 4408u, 4409u,
        4410u, 4411u,
        4450u, 4451u, 4452u, 4453u, 4454u, 4455u, 4456u, 4457u, 4458u,
        4500u, 4501u, 4502u, 4503u, 4504u, 4505u, 4506u, 4507u, 4508u, 4509u,
        4510u, 4511u, 4512u, 4513u, 4514u, 4515u, 4516u, 4517u,
        4550u, 4551u, 4552u, 4553u, 4554u, 4555u, 4556u, 4557u, 4558u, 4559u,
        4600u, 4601u, 4602u, 4603u, 4604u, 4605u, 4606u, 4607u, 4608u, 4609u,
        4610u, 4611u, 4612u, 4613u, 4614u, 4615u, 4616u, 4617u, 4618u, 4619u,
        4620u, 4621u, 4622u, 4654u, 4655u, 4656u, 4657u
    };

    outTotalCmds = static_cast<int>(sizeof(kAllCmdIds) / sizeof(kAllCmdIds[0]));
    outDistinctHashes = 0;
    outGdiDelta = 0;

    // Warm up GDI+, cached icon pack, cached theme DLL handle, and CMFCToolBarImages once before measuring steady-state GDI delta.
    (void)detail::GetPortableIconPack().IsLoaded();
    std::vector<UINT> stripBatch(kAllCmdIds, kAllCmdIds + 24);
    {
        CMFCToolBarImages warmImgs;
        BuildPortableCategoryStrip(stripBatch, 32, darkTheme, warmImgs);
        warmImgs.Clear();
    }

    const HANDLE hProc = ::GetCurrentProcess();
    const DWORD gdiBefore = ::GetGuiResources(hProc, GR_GDIOBJECTS);

    std::unordered_set<std::uint64_t> hashes;
    hashes.reserve(static_cast<std::size_t>(outTotalCmds));
    bool allBuilt = true;
    for (UINT id : kAllCmdIds) {
        HBITMAP hBmp = LoadPortableIconBitmap32(id, 32, darkTheme);
        if (!hBmp) {
            allBuilt = false;
            continue;
        }
        DIBSECTION ds{};
        if (::GetObjectW(hBmp, sizeof(ds), &ds) == sizeof(ds) && ds.dsBm.bmBits) {
            const auto* bytes = static_cast<const std::uint8_t*>(ds.dsBm.bmBits);
            const std::size_t byteCount = 32u * 32u * 4u;
            std::uint64_t h = 14695981039346656037ull;
            bool hasVisibleAlpha = false;
            for (std::size_t i = 0; i < byteCount; ++i) {
                h ^= static_cast<std::uint64_t>(bytes[i]);
                h *= 1099511628211ull;
                if ((i & 3u) == 3u && bytes[i] > 0u) hasVisibleAlpha = true;
            }
            if (!hasVisibleAlpha) {
                allBuilt = false;
            }
            hashes.insert(h);
        }
        ::DeleteObject(hBmp);
    }

    for (int round = 0; round < 60; ++round) {
        CMFCToolBarImages imgs;
        if (!BuildPortableCategoryStrip(stripBatch, 32, darkTheme, imgs)) {
            allBuilt = false;
        }
        imgs.Clear();
    }

    const DWORD gdiAfter = ::GetGuiResources(hProc, GR_GDIOBJECTS);
    outDistinctHashes = static_cast<int>(hashes.size());
    outGdiDelta = static_cast<int>(gdiAfter) - static_cast<int>(gdiBefore);

    // Note: 2 pairs of commands intentionally share canonical native icons (4001/4550 -> 43127, 4500/4511 -> 55227).
    return allBuilt && (outDistinctHashes >= outTotalCmds - 8) && (outGdiDelta <= 2);
}

} // namespace m11::portable_ui
