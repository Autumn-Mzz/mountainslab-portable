#pragma once

// Portable VS2022 MFC Feature Pack Ribbon & Backstage menu builder.
// 1:1 aligned with cpp_app/ribbon_keymap.hpp (m11::CMD_* enum constants)
// and mfc_app/ui/m11_xtp_ribbon.hpp, using pure Release x64 MFC Feature Pack.

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "m11_portable_theme.hpp"
#include "../core/m11_i18n_lang.hpp"
#include "m11_ribbon_keymap.hpp"

#include <afxribbonlabel.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace m11::portable_ui {

constexpr UINT CMD_PORTABLE_FILE_BACKSTAGE   = static_cast<UINT>(m11::CMD_BACKSTAGE_OPEN); // 4001u
constexpr UINT CMD_BG_WHITE_A4               = 4029u;
constexpr UINT CMD_BG_LIGHT_GRAY             = 4030u;
constexpr UINT CMD_BG_DARK_CANVAS            = 4031u;
constexpr UINT CMD_BENCHMARK_REPORT_LAYOUT   = 4032u;
constexpr UINT CMD_SAVE_PROJECT_M11          = 4033u;
constexpr UINT CMD_OPEN_PROJECT_M11          = 4034u;
constexpr UINT CMD_TEMPLATE_GALLERY          = 4035u;
constexpr UINT CMD_PRINT_NATIVE_DLG          = 4036u;
constexpr UINT CMD_EXPORT_HTML_REPORT        = 4037u;
constexpr UINT CMD_EXPORT_SUBFIGURES_DIR     = 4038u;
constexpr UINT CMD_REPORT_HEADER_DLG         = 4115u;
constexpr UINT CMD_OP_EDIT_MASK              = 4231u;
constexpr UINT CMD_OP_ROTATE_CCW90           = 4232u;
constexpr UINT CMD_OP_SPATIAL_DLG            = 4233u;
constexpr UINT CMD_CALIPER_DUAL              = 4318u;
constexpr UINT CMD_CALIPER_STEP4             = 4319u;
constexpr UINT CMD_CALIPER_ARC3              = 4320u;
constexpr UINT CMD_CALIPER_OFF               = 4321u;
constexpr UINT CMD_STUDY_ACF_VIEW            = 4322u;
constexpr UINT CMD_STUDY_WATERFALL           = 4323u;
constexpr UINT CMD_STUDY_LEAD_TWIST          = 4324u;
constexpr UINT CMD_STUDY_MOTIF_DLG           = 4325u;
constexpr UINT CMD_PIN_CALIPER_ANNOT         = 4326u;
constexpr UINT CMD_STUDY_CD_TRENCH           = 4327u;
constexpr UINT CMD_STUDY_SHELL_CAD           = 4328u;
constexpr UINT CMD_OP_SEM_3D_RECON           = 4329u;
constexpr UINT CMD_STUDY_SEM_COLORIZE        = 4330u;
constexpr UINT CMD_STUDY_AFM_FORCE           = 4331u; // MountainsSPIP(R) AFM force-indentation & DMT modulus
constexpr UINT CMD_STUDY_FIBER_ANALYSIS      = 4332u; // Fiber diameter (EDT), orientation rose & porosity
constexpr UINT CMD_STUDY_THICKNESS           = 4333u; // Dual-profile thickness & gap analysis (22A)
constexpr UINT CMD_STUDY_FORCE_VOLUME        = 4334u; // AFM Force Volume nanomechanical mapping (22B)
constexpr UINT CMD_STUDY_TOMOGRAPHY          = 4335u; // 3D multi-channel tomography cube (22C)
constexpr UINT CMD_AUTO_SMARTFLOW_MGR        = 4459u;
constexpr UINT CMD_VIEW_CONTINUOUS_PAGES     = 4516u;
constexpr UINT CMD_VIEW_SINGLE_PAGE          = 4517u;
constexpr UINT CMD_VIEW_SCREEN_FRAMES_ONLY   = 4518u;
constexpr UINT CMD_LOCAL_COMPUTE_ENGINE      = 4558u;
constexpr UINT CMD_HELP_ABOUT_PORTABLE       = 4559u;
constexpr UINT CMD_TOGGLE_UI_LANG            = 4560u;
constexpr UINT CTX_SURFACE_VIEW_ID           = static_cast<UINT>(m11::CMD_CTX_QUICK_PREPROC); // 4600u
constexpr UINT CMD_TOGGLE_LIGHT_ORB          = 4621u;
constexpr UINT CMD_CTX_ROBUST_LUT            = 4622u;
constexpr UINT CMD_3D_TRAJECTORY_EXPORT      = 4627u;
constexpr UINT CMD_CTX_FIT_CONTENT           = 4628u;
constexpr UINT CMD_CTX_ORTHO_3D              = 4629u;
constexpr UINT CMD_CTX_PAL_AFM_GOLD          = 4630u;
constexpr UINT CMD_CTX_PAL_IRON              = 4631u;
constexpr UINT CMD_CTX_PAL_TURBO             = 4632u;
constexpr UINT CMD_CTX_PAL_COOLWARM          = 4633u;
constexpr UINT CMD_CTX_CONTOUR_OVERLAY       = 4634u;
constexpr UINT CMD_3D_VIEW_ISO               = 4635u;
constexpr UINT CMD_3D_VIEW_TOP               = 4636u;
constexpr UINT CMD_3D_VIEW_FRONT             = 4637u;
constexpr UINT CMD_3D_VIEW_SIDE              = 4638u;
constexpr UINT CMD_3D_VIEW_RESET             = 4639u;
constexpr UINT CMD_PROFILE_LOCK_REF          = 4640u;
constexpr UINT CMD_CTX_XY_MARGINALS          = 4641u;
constexpr UINT CMD_ALIGN_FRAMES_LEFT         = 4642u;
constexpr UINT CMD_ALIGN_FRAMES_TOP          = 4643u;
constexpr UINT CMD_ALIGN_FRAMES_SAME_SIZE    = 4644u;
constexpr UINT CMD_ALIGN_FRAMES_DISTRIBUTE   = 4645u;
constexpr UINT CMD_CTX_2D_LOUPE              = 4646u;
constexpr UINT CMD_CTX_3D_CUTAWAY            = 4647u;
constexpr UINT CMD_TOGGLE_Z_UNIT_NM          = 4648u;
constexpr UINT CMD_CTX_2D_ROI_STATS          = 4649u;
constexpr UINT CMD_CTX_2D_ROI_EXTRACT        = 4650u;
constexpr UINT CMD_VIEW_IMMERSIVE            = 4651u;
constexpr UINT CMD_CB_SAVE_CUSTOM            = 4652u;
constexpr UINT CMD_CB_LOAD_CUSTOM            = 4653u;
constexpr UINT CMD_STUD_REPLACE_CUBE         = 4654u;
constexpr UINT CMD_STUD_RENAME_ELEMENTS      = 4655u;
constexpr UINT CMD_STUD_DELETE_CUR           = 4656u;
constexpr UINT CMD_STUD_EXPORT_STUDIABLE     = 4657u;
constexpr UINT CMD_PORTABLE_RECENT_BASE      = 4900u;

struct PortableCategoryStripSpec {
    CMFCRibbonCategory* category = nullptr;
    std::vector<UINT> smallCmds;
    std::vector<UINT> largeCmds;
};

struct RibbonAuditReport {
    bool ok = false;
    int checked_buttons = 0;
    int mismatches = 0;
    int unhandled = 0;
    bool context_caption_unclipped = false;
    std::string detail;
};

class CM11PortableRibbonBar : public CMFCRibbonBar {
public:
    CM11PortableRibbonBar() = default;
    ~CM11PortableRibbonBar() override = default;

    void SetRibbonDpi(int dpi) {
        m_ribbonDpi = ClampRibbonDpi(dpi);
        m_bRecalcCategoryHeight = TRUE;
        if (CreatePortableDpiUiFont(m_ribbonFont, m_ribbonDpi, 10.0, FW_NORMAL) && GetSafeHwnd()) {
            SetFont(&m_ribbonFont, FALSE);
        }
    }

    int GetRibbonDpi() const noexcept {
        return m_ribbonDpi;
    }

    void UpdateMainButtonSizeForDpi(int dpi) {
        const double sc = GetRibbonDpiScaleForDpi(dpi);
        m_sizeMainButton = CSize(
            static_cast<int>(std::lround(64.0 * sc)),
            static_cast<int>(std::lround(28.0 * sc)));
    }

    CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz) override {
        CSize sz = CMFCRibbonBar::CalcFixedLayout(bStretch, bHorz);
        const int dcDpi = GetWindowRibbonDpi(m_hWnd);
        const int useDpi = (m_ribbonDpi > 0) ? m_ribbonDpi : dcDpi;
        const double sc = GetRibbonDpiScaleForDpi(useDpi);

        const int oldCapH = m_nCaptionHeight;
        const int oldTabsH = m_nTabsHeight;
        if (m_bReplaceFrameCaption) {
            const int minCapH = static_cast<int>(std::lround(32.0 * sc));
            if (m_nCaptionHeight < minCapH) {
                m_nCaptionHeight = minCapH;
            }
        }
        if ((m_dwHideFlags & AFX_RIBBONBAR_HIDE_ALL) == 0) {
            const int minTabsH = static_cast<int>(std::lround(28.0 * sc));
            if (m_nTabsHeight < minTabsH) {
                m_nTabsHeight = minTabsH;
            }
        }
        const int delta = (m_nCaptionHeight - oldCapH) + (m_nTabsHeight - oldTabsH);
        if (delta > 0) {
            sz.cy += delta;
        }
        return sz;
    }

    void RecalcLayout() override {
        const int dcDpi = GetWindowRibbonDpi(m_hWnd);
        const int useDpi = (m_ribbonDpi > 0) ? m_ribbonDpi : dcDpi;
        const double sc = GetRibbonDpiScaleForDpi(useDpi);
        if (m_bReplaceFrameCaption) {
            const int minCapH = static_cast<int>(std::lround(32.0 * sc));
            if (m_nCaptionHeight < minCapH) {
                m_nCaptionHeight = minCapH;
            }
        }
        if ((m_dwHideFlags & AFX_RIBBONBAR_HIDE_ALL) == 0) {
            const int minTabsH = static_cast<int>(std::lround(28.0 * sc));
            if (m_nTabsHeight < minTabsH) {
                m_nTabsHeight = minTabsH;
            }
        }
        CMFCRibbonBar::RecalcLayout();
        LayoutOwnerDrawCaptionButtons();
    }

    void DWMCompositionChanged() override {
        CMFCRibbonBar::DWMCompositionChanged();
        LayoutOwnerDrawCaptionButtons();
    }

    void LayoutOwnerDrawCaptionButtons() {
        if (!GetSafeHwnd()) return;
        CWnd* pParent = GetParent();
        if (!pParent || !pParent->GetSafeHwnd()) return;

        // Disable DWM glass extension into the ribbon caption so our opaque theme
        // paints cleanly and owner-draw caption buttons remain visible & interactive.
        MARGINS zero{ 0, 0, 0, 0 };
        ::DwmExtendFrameIntoClientArea(pParent->GetSafeHwnd(), &zero);
        m_bIsTransparentCaption = FALSE;

        if (!m_bReplaceFrameCaption || m_rectCaption.IsRectEmpty()) {
            m_rectSysButtons.SetRectEmpty();
            for (int i = 0; i < AFX_RIBBON_CAPTION_BUTTONS; ++i) {
                m_CaptionButtons[i].SetRect(CRect(0, 0, 0, 0));
            }
            return;
        }

        const int dcDpi = GetWindowRibbonDpi(m_hWnd);
        const int useDpi = (m_ribbonDpi > 96) ? m_ribbonDpi : dcDpi;
        const double sc = GetRibbonDpiScaleForDpi(useDpi);
        const int btnW = (std::max)(28, ::MulDiv(45, useDpi, 96));

        const DWORD pStyle = pParent->GetStyle();
        const bool hasMax = (pStyle & WS_MAXIMIZEBOX) != 0;
        const bool hasMin = (pStyle & WS_MINIMIZEBOX) != 0;
        const bool isZoomed = (pParent->IsZoomed() != FALSE);

        const UINT ids[AFX_RIBBON_CAPTION_BUTTONS] = {
            SC_MINIMIZE,
            isZoomed ? static_cast<UINT>(SC_RESTORE) : static_cast<UINT>(SC_MAXIMIZE),
            SC_CLOSE
        };
        const bool enabled[AFX_RIBBON_CAPTION_BUTTONS] = { hasMin, hasMax, true };

        const int btnTop = (std::max)(0L, m_rectCaption.top);
        const int btnBottom = m_rectCaption.bottom;
        int x = m_rectCaption.right;
        for (int i = AFX_RIBBON_CAPTION_BUTTONS - 1; i >= 0; --i) {
            m_CaptionButtons[i].SetID(ids[i]);
            if (!enabled[i]) {
                m_CaptionButtons[i].SetRect(CRect(0, 0, 0, 0));
                continue;
            }
            CRect rcBtn(x - btnW, btnTop, x, btnBottom);
            m_CaptionButtons[i].SetRect(rcBtn);
            x -= btnW;
        }
        m_rectSysButtons = CRect(x, btnTop, m_rectCaption.right, btnBottom);

        const int minCtxH = (std::max)(26, static_cast<int>(std::lround(26.0 * sc)));
        const int safeRight = (std::max)(static_cast<int>(m_rectCaption.left), static_cast<int>(m_rectSysButtons.left) - 6);
        for (INT_PTR c = 0; c < m_arContextCaptions.GetSize(); ++c) {
            if (CMFCRibbonContextCaption* pCap = m_arContextCaptions[c]) {
                CRect rcCap = pCap->GetRect();
                if (!rcCap.IsRectEmpty()) {
                    if (rcCap.right > safeRight) {
                        rcCap.right = safeRight;
                    }
                    rcCap.top = btnTop;
                    rcCap.bottom = btnBottom;
                    if (rcCap.Height() < minCtxH && btnBottom >= minCtxH) {
                        rcCap.top = (std::max)(0L, static_cast<long>(btnBottom - minCtxH));
                    }
                    if (rcCap.left >= rcCap.right) {
                        rcCap.SetRectEmpty();
                    }
                    pCap->SetRect(rcCap);
                }
            }
        }

        // Center window title around the full Ribbon caption bar center while avoiding QAT,
        // contextual green captions, and right-side system buttons with >= 10px margin.
        const int ribbonCenterX = (m_rectCaption.left + m_rectCaption.right) / 2;
        int leftBound = m_rectCaption.left + 10;
        const CRect rcQat = m_QAToolbar.GetRect();
        if (!rcQat.IsRectEmpty()) {
            leftBound = (std::max)(leftBound, static_cast<int>(rcQat.right) + 10);
        }
        int rightBound = (std::max)(leftBound, static_cast<int>(m_rectSysButtons.left) - 10);
        for (INT_PTR c = 0; c < m_arContextCaptions.GetSize(); ++c) {
            if (CMFCRibbonContextCaption* pCap = m_arContextCaptions[c]) {
                const CRect rcCap = pCap->GetRect();
                if (!rcCap.IsRectEmpty()) {
                    if (rcCap.CenterPoint().x < ribbonCenterX) {
                        leftBound = (std::max)(leftBound, static_cast<int>(rcCap.right) + 10);
                    } else {
                        rightBound = (std::min)(rightBound, static_cast<int>(rcCap.left) - 10);
                    }
                }
            }
        }
        if (rightBound < leftBound) rightBound = leftBound;
        const int halfAvail = (std::min)(ribbonCenterX - leftBound, rightBound - ribbonCenterX);
        if (halfAvail >= 80) {
            m_rectCaptionText = CRect(ribbonCenterX - halfAvail, btnTop, ribbonCenterX + halfAvail, btnBottom);
        } else {
            m_rectCaptionText = CRect(leftBound, btnTop, rightBound, btnBottom);
        }

        const bool en = m11::i18n::IsEnglish();
        m_CaptionButtons[0].SetToolTipText(en ? L"Minimize" : L"最小化");
        m_CaptionButtons[1].SetToolTipText(isZoomed
            ? (en ? L"Restore Down" : L"向下还原")
            : (en ? L"Maximize" : L"最大化"));
        m_CaptionButtons[2].SetToolTipText(en ? L"Close" : L"关闭");

        UpdateToolTipsRect();
        InvalidateRect(m_rectCaption, FALSE);
    }

    CRect GetSysCaptionButtonRect(int idx) const {
        if (idx < 0 || idx >= AFX_RIBBON_CAPTION_BUTTONS) {
            return CRect(0, 0, 0, 0);
        }
        return m_CaptionButtons[idx].GetRect();
    }

protected:
    LRESULT WindowProc(UINT msg, WPARAM wParam, LPARAM lParam) override {
        const LRESULT lr = CMFCRibbonBar::WindowProc(msg, wParam, lParam);
        if ((msg == WM_PAINT || msg == WM_PRINTCLIENT) && ::IsWindow(m_hWnd)) {
            CRect rc{};
            GetClientRect(&rc);
            const int useDpi = (m_ribbonDpi > 96) ? m_ribbonDpi : GetWindowRibbonDpi(m_hWnd);
            const int stripeH = (std::max)(3, static_cast<int>(std::lround(3.0 * GetRibbonDpiScaleForDpi(useDpi))));
            if (rc.Width() > 0 && rc.Height() >= stripeH) {
                const COLORREF kRibbonAccent = RGB(20, 150, 162);
                if (msg == WM_PRINTCLIENT && wParam != 0) {
                    CDC::FromHandle(reinterpret_cast<HDC>(wParam))->FillSolidRect(
                        0, rc.bottom - stripeH, rc.Width(), stripeH, kRibbonAccent);
                } else {
                    CClientDC dc(this);
                    if (dc.GetSafeHdc()) {
                        dc.FillSolidRect(0, rc.bottom - stripeH, rc.Width(), stripeH, kRibbonAccent);
                    }
                }
            }
        }
        return lr;
    }

    int m_ribbonDpi = 96;
    CFont m_ribbonFont;
};

class CM11PortableRibbonStatusBar : public CMFCRibbonStatusBar {
public:
    CM11PortableRibbonStatusBar() = default;
    ~CM11PortableRibbonStatusBar() override = default;

    void SetStatusDpi(int dpi) {
        m_statusDpi = ClampRibbonDpi(dpi);
        if (CreatePortableDpiUiFont(m_statusFont, m_statusDpi, 10.0, FW_NORMAL) && GetSafeHwnd()) {
            SetFont(&m_statusFont, FALSE);
        }
    }

    int GetStatusDpi() const noexcept {
        return m_statusDpi;
    }

    CSize CalcFixedLayout(BOOL bStretch, BOOL bHorz) override {
        CSize sz = CMFCRibbonStatusBar::CalcFixedLayout(bStretch, bHorz);
        const int useDpi = (m_statusDpi > 0) ? m_statusDpi : GetWindowRibbonDpi(m_hWnd);
        const double sc = GetRibbonDpiScaleForDpi(useDpi);
        const int minH = static_cast<int>(std::lround(26.0 * sc));
        if (sz.cy < minH) {
            sz.cy = minH;
        }
        return sz;
    }

protected:
    int m_statusDpi = 96;
    CFont m_statusFont;
};

namespace detail {

constexpr UINT Cmd(m11::M11Cmd c) noexcept {
    return static_cast<UINT>(c);
}

class CPortableRibbonAppButton : public CMFCRibbonApplicationButton {
public:
    void OnDraw(CDC* pDC) override {
        if (CMFCVisualManager::GetInstance()) {
            CMFCVisualManager::GetInstance()->OnDrawRibbonApplicationButton(pDC, this);
        }
    }
};

inline std::unordered_map<HWND, std::vector<PortableCategoryStripSpec>>& RibbonStripRegistry() {
    static std::unordered_map<HWND, std::vector<PortableCategoryStripSpec>> reg;
    return reg;
}

inline int AppendStripCmd(std::vector<UINT>& list, UINT cmdId) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i] == cmdId) return static_cast<int>(i);
    }
    list.push_back(cmdId);
    return static_cast<int>(list.size() - 1);
}

struct RibbonMenuItemSpec {
    UINT cmdId = 0;
    const wchar_t* label = L"";
    const wchar_t* tooltip = L"";
};

class CategoryIconBuilder {
public:
    explicit CategoryIconBuilder(CMFCRibbonCategory* cat) : cat_(cat) {}

    CMFCRibbonButton* MakeLarge(UINT cmdId, const wchar_t* label, const wchar_t* tooltip) {
        const int sIdx = AppendStripCmd(spec_.smallCmds, cmdId);
        const int lIdx = AppendStripCmd(spec_.largeCmds, cmdId);
        auto* btn = new CMFCRibbonButton(cmdId, label, sIdx, lIdx);
        btn->SetAlwaysLargeImage(TRUE);
        ApplyTip(btn, label, tooltip);
        return btn;
    }

    CMFCRibbonButton* MakeLarge(m11::M11Cmd c, const wchar_t* label, const wchar_t* tooltip) {
        return MakeLarge(Cmd(c), label, tooltip);
    }

    CMFCRibbonButton* MakeSmall(UINT cmdId, const wchar_t* label, const wchar_t* tooltip) {
        const int sIdx = AppendStripCmd(spec_.smallCmds, cmdId);
        auto* btn = new CMFCRibbonButton(cmdId, label, sIdx, -1);
        ApplyTip(btn, label, tooltip);
        return btn;
    }

    CMFCRibbonButton* MakeSmall(m11::M11Cmd c, const wchar_t* label, const wchar_t* tooltip) {
        return MakeSmall(Cmd(c), label, tooltip);
    }

    CMFCRibbonCheckBox* MakeCheckBox(UINT cmdId, const wchar_t* label, const wchar_t* tooltip) {
        auto* chk = new CMFCRibbonCheckBox(cmdId, label);
        ApplyTip(chk, label, tooltip);
        return chk;
    }

    CMFCRibbonCheckBox* MakeCheckBox(m11::M11Cmd c, const wchar_t* label, const wchar_t* tooltip) {
        return MakeCheckBox(Cmd(c), label, tooltip);
    }

    int RegisterSmall(UINT cmdId) {
        return AppendStripCmd(spec_.smallCmds, cmdId);
    }

    int RegisterSmall(m11::M11Cmd c) {
        return RegisterSmall(Cmd(c));
    }

    CMFCRibbonButton* MakeLargeSplit(
        UINT cmdId,
        const wchar_t* label,
        const wchar_t* tooltip,
        const std::vector<RibbonMenuItemSpec>& subItems,
        bool defaultCommand = true)
    {
        auto* btn = MakeLarge(cmdId, label, tooltip);
        btn->SetDefaultCommand(defaultCommand ? TRUE : FALSE);
        for (const auto& sub : subItems) {
            btn->AddSubItem(MakeSmall(sub.cmdId, sub.label,
                (sub.tooltip && sub.tooltip[0]) ? sub.tooltip : sub.label));
        }
        return btn;
    }

    CMFCRibbonButton* MakeLargeSplit(
        m11::M11Cmd c,
        const wchar_t* label,
        const wchar_t* tooltip,
        const std::vector<RibbonMenuItemSpec>& subItems,
        bool defaultCommand = true)
    {
        return MakeLargeSplit(Cmd(c), label, tooltip, subItems, defaultCommand);
    }

    CMFCRibbonButton* MakeLargeDrop(
        UINT cmdId,
        const wchar_t* label,
        const wchar_t* tooltip,
        const std::vector<RibbonMenuItemSpec>& subItems)
    {
        return MakeLargeSplit(cmdId, label, tooltip, subItems, false);
    }

    CMFCRibbonButton* MakeLargeDrop(
        m11::M11Cmd c,
        const wchar_t* label,
        const wchar_t* tooltip,
        const std::vector<RibbonMenuItemSpec>& subItems)
    {
        return MakeLargeSplit(Cmd(c), label, tooltip, subItems, false);
    }

    CMFCRibbonButton* MakeSmallDrop(
        UINT cmdId,
        const wchar_t* label,
        const wchar_t* tooltip,
        const std::vector<RibbonMenuItemSpec>& subItems,
        bool defaultCommand = true)
    {
        auto* btn = MakeSmall(cmdId, label, tooltip);
        btn->SetDefaultCommand(defaultCommand ? TRUE : FALSE);
        for (const auto& sub : subItems) {
            btn->AddSubItem(MakeSmall(sub.cmdId, sub.label,
                (sub.tooltip && sub.tooltip[0]) ? sub.tooltip : sub.label));
        }
        return btn;
    }

    CMFCRibbonButton* MakeSmallDrop(
        m11::M11Cmd c,
        const wchar_t* label,
        const wchar_t* tooltip,
        const std::vector<RibbonMenuItemSpec>& subItems,
        bool defaultCommand = true)
    {
        return MakeSmallDrop(Cmd(c), label, tooltip, subItems, defaultCommand);
    }

    void Finalize(bool darkTheme, std::vector<PortableCategoryStripSpec>& outRegistry, int dpi = 0) {
        if (!cat_) return;
        int useDpi = dpi;
        if (useDpi <= 0) {
            if (CMFCRibbonBar* pBar = cat_->GetParentRibbonBar()) {
                if (auto* pPortable = dynamic_cast<CM11PortableRibbonBar*>(pBar)) {
                    useDpi = pPortable->GetRibbonDpi();
                } else {
                    useDpi = GetWindowRibbonDpi(pBar->GetSafeHwnd());
                }
            } else {
                useDpi = 96;
            }
        }
        useDpi = ClampRibbonDpi(useDpi);
        const int smallSz = CalcRibbonSmallIconSize(useDpi);
        const int largeSz = CalcRibbonLargeIconSize(useDpi);
        spec_.category = cat_;
        if (!spec_.smallCmds.empty()) {
            BuildPortableCategoryStrip(spec_.smallCmds, smallSz, darkTheme, cat_->GetSmallImages());
        }
        if (!spec_.largeCmds.empty()) {
            BuildPortableCategoryStrip(spec_.largeCmds, largeSz, darkTheme, cat_->GetLargeImages());
        }
        outRegistry.push_back(spec_);
    }

private:
    static void ApplyTip(CMFCRibbonBaseElement* elem, const wchar_t* label, const wchar_t* tooltip) {
        if (!elem) return;
        if (label && label[0]) {
            elem->SetToolTipText(label);
        }
        if (tooltip && tooltip[0]) {
            elem->SetDescription(tooltip);
        } else if (label && label[0]) {
            elem->SetDescription(label);
        }
    }

    CMFCRibbonCategory* cat_ = nullptr;
    PortableCategoryStripSpec spec_{};
};

inline void BuildMainFileMenu(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    const std::vector<std::wstring>& sampleNames,
    std::vector<PortableCategoryStripSpec>& registry)
{
    auto* pAppBtn = new CPortableRibbonAppButton();
    pAppBtn->SetText(L"文件");
    pAppBtn->SetToolTipText(L"文件");
    pAppBtn->SetDescription(L"打开、新建、保存 .m11 工程与最近计量样本");
    wndRibbon.SetWindows7Look(TRUE, FALSE);
    int appDpi = GetWindowRibbonDpi(wndRibbon.GetSafeHwnd());
    if (auto* pPortable = dynamic_cast<CM11PortableRibbonBar*>(&wndRibbon)) {
        appDpi = pPortable->GetRibbonDpi();
    }
    const double appSc = GetRibbonDpiScaleForDpi(appDpi);
    wndRibbon.SetApplicationButton(pAppBtn, CSize(
        static_cast<int>(std::lround(64.0 * appSc)),
        static_cast<int>(std::lround(28.0 * appSc))));

    CMFCRibbonMainPanel* pMain = wndRibbon.AddMainCategory(L"文件", 0, 0);
    if (!pMain) return;

    CategoryIconBuilder ib(wndRibbon.GetMainCategory());
    pMain->Add(ib.MakeLarge(CMD_BENCHMARK_REPORT_LAYOUT, L"原版标杆报告", L"应用 3D + 剖面 + 2D + Abbott 原版标杆报告排版"));
    pMain->Add(ib.MakeLarge(CMD_TEMPLATE_GALLERY, L"报告模板画廊...", L"浏览并应用 6 大行业标准化计量报告模板"));
    pMain->Add(ib.MakeLarge(m11::CMD_NEW_DOC_BLANK, L"新建空白文档", L"新建空白 A4 分析报告文档"));
    pMain->Add(ib.MakeLarge(m11::CMD_NEW_DOC_SINGLE, L"单页 / 单视图文档", L"新建单页单视图文档"));
    pMain->Add(ib.MakeLarge(m11::CMD_NEW_DOC_DUAL, L"双视图文档", L"新建双视图对比文档"));
    pMain->Add(ib.MakeLarge(m11::CMD_NEW_DOC_QUAD, L"四视图文档", L"新建四视图标准分析文档"));
    pMain->Add(ib.MakeLarge(m11::CMD_OPEN_SAMPLE_FILE, L"打开文件 / 样本...", L"打开本地 .sur / .mnt / .m11cube / .csv 表面数据"));
    pMain->Add(ib.MakeLarge(m11::CMD_SAVE_SUR_FILE, L"保存表面 (.sur)", L"将当前表面保存为标准 .sur 文件"));
    pMain->Add(ib.MakeLarge(CMD_OPEN_PROJECT_M11, L"打开工程 (.m11)...", L"打开包含多页、算子链与共定位图层的 .m11 工程"));
    pMain->Add(ib.MakeLarge(CMD_SAVE_PROJECT_M11, L"保存工程 (.m11)...", L"保存完整多页、算子链与卡尺状态的 .m11 工程"));
    pMain->AddSeparator();
    pMain->Add(ib.MakeLarge(m11::CMD_EXPORT_PDF_PRINT, L"PDF 文档 / 打印", L"导出报告为 PDF 文档或打印"));
    pMain->Add(ib.MakeLarge(CMD_PRINT_NATIVE_DLG, L"打印文档...", L"使用系统打印预览与高清页面打印对话框"));
    pMain->Add(ib.MakeLarge(m11::CMD_EXPORT_RTF_TXT, L"导出 RTF / TXT", L"导出计量分析报告为 RTF/TXT"));
    pMain->Add(ib.MakeLarge(m11::CMD_EXPORT_PNG_IMG, L"每页面导出 PNG", L"将每个报告页面导出为高清 PNG"));
    pMain->Add(ib.MakeLarge(m11::CMD_EXPORT_CSV_TABLE, L"批量导出交付包", L"一键导出全套交付数据包 (PDF+高清PNG+单框图+CSV+1024点剖面+SUR+M11)"));
    pMain->AddSeparator();
    pMain->Add(ib.MakeLarge(CMD_PORTABLE_FILE_BACKSTAGE, L"文件总览 (Backstage)", L"打开快速启动模板与最近样本面板"));
    pMain->Add(ib.MakeLarge(m11::CMD_VIEW_THEME_TOGGLE, L"切换深色 / 浅色主题", L"切换深石油蓝 / 浅色办公界面主题"));
    pMain->Add(ib.MakeLarge(m11::CMD_HELP_SELECT_PRODUCT, L"选择产品级别...", L"打开 Mountains 全产品线与可选模块配置面板"));
    pMain->Add(ib.MakeLarge(CMD_LOCAL_COMPUTE_ENGINE, L"本地计算引擎", L"查看纯 C++ 便携计算引擎、OpenGL 3.3 与插件状态"));
    pMain->Add(ib.MakeLarge(CMD_HELP_ABOUT_PORTABLE, L"关于 MountainsLab®", L"关于 MountainsLab® Premium 11 便携版"));

    if (!sampleNames.empty()) {
        pMain->AddToRight(new CMFCRibbonLabel(L"最近表面样本 (点击直接载入)"), 300);
        const std::size_t limit = (std::min<std::size_t>)(sampleNames.size(), 16u);
        for (std::size_t i = 0; i < limit; ++i) {
            const UINT recentId = CMD_PORTABLE_RECENT_BASE + static_cast<UINT>(i);
            auto* recentBtn = ib.MakeSmall(Cmd(m11::CMD_OPEN_SAMPLE_FILE), sampleNames[i].c_str(), L"点击直接载入内置计量样本");
            recentBtn->SetID(recentId);
            pMain->AddToRight(recentBtn, 300);
        }
    } else {
        pMain->AddRecentFilesList(L"最近打开的文档", 300);
    }

    auto* btnPageSetup = new CMFCRibbonMainPanelButton(
        Cmd(m11::CMD_PAGE_SIZE_DLG), L"页面设置(&P)", ib.RegisterSmall(m11::CMD_PAGE_SIZE_DLG));
    btnPageSetup->SetToolTipText(L"页面设置");
    btnPageSetup->SetDescription(L"配置纸张尺寸与页边距");

    auto* btnExit = new CMFCRibbonMainPanelButton(
        Cmd(m11::CMD_APP_EXIT), L"退出(&X)", ib.RegisterSmall(m11::CMD_APP_EXIT));
    btnExit->SetToolTipText(L"退出");
    btnExit->SetDescription(L"关闭 MountainsLab® Portable");

    pMain->AddToBottom(btnPageSetup);
    pMain->AddToBottom(btnExit);

    ib.Finalize(darkTheme, registry);
}

inline void BuildTab0Document(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"文档", 0, 0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pClip = pCat->AddPanel(L"剪贴板")) {
        pClip->Add(ib.MakeLargeSplit(m11::CMD_CLIP_PASTE, L"粘贴", L"从剪贴板粘贴视图或参数 (Ctrl+V)", {
            { Cmd(m11::CMD_CLIP_PASTE), L"粘贴研究框架", L"粘贴已复制的视图框架" },
            { Cmd(m11::CMD_ILLUST_IMG_FILE), L"图像来自文件", L"从本地 PNG/BMP 插入外部图像" }
        }));
        pClip->Add(ib.MakeSmall(m11::CMD_CLIP_CUT, L"剪切", L"剪切当前选中研究框架 (Ctrl+X)"));
        pClip->Add(ib.MakeSmall(m11::CMD_CLIP_COPY_IMG, L"复制", L"复制当前研究图像与数据 (Ctrl+C)"));
        pClip->Add(ib.MakeSmall(m11::CMD_DUPLICATE_FRAME, L"复制(副本)", L"克隆当前选中框架到页面"));
        pClip->Add(ib.MakeSmall(m11::CMD_DELETE_FRAME, L"删除", L"删除当前选中的研究框架 (Del)"));
        pClip->Add(ib.MakeSmall(m11::CMD_SELECT_ALL_FRAMES, L"全选", L"选中当前页面全部研究框架 (Ctrl+A)"));
    }

    if (auto* pUndo = pCat->AddPanel(L"撤销")) {
        pUndo->Add(ib.MakeLargeSplit(m11::CMD_UNDO_OP, L"撤销", L"撤销上一步算子操作 (Ctrl+Z)", {
            { Cmd(m11::CMD_UNDO_OP), L"撤销最近一次操作", L"撤销最近一步表面算子" },
            { Cmd(m11::CMD_OP_CLEAR_ALL), L"清除全部算子", L"清空全部算子并恢复原始表面" }
        }));
        pUndo->Add(ib.MakeLargeSplit(m11::CMD_REDO_OP, L"重复", L"重做已撤销的操作 (Ctrl+Y)", {
            { Cmd(m11::CMD_REDO_OP), L"重做最近一次操作", L"恢复上一步撤销的操作" }
        }));
    }

    if (auto* pPageSetup = pCat->AddPanel(L"页面设置")) {
        pPageSetup->Add(ib.MakeLargeSplit(m11::CMD_PAGE_SIZE_DLG, L"页面大小", L"配置 A4/A3/Letter 纸张尺寸与页眉页脚机构设置", {
            { Cmd(m11::CMD_PAGE_SIZE_DLG), L"页面大小设置...", L"配置纸张尺寸与页边距" },
            { CMD_REPORT_HEADER_DLG, L"页眉页脚与机构设置...", L"配置实验室机构名、操作员、徽标与页脚样式" }
        }));
        pPageSetup->Add(ib.MakeLarge(m11::CMD_PAGE_PORTRAIT, L"竖向", L"切换 A4 纵向页面排版"));
        pPageSetup->Add(ib.MakeLarge(m11::CMD_PAGE_LANDSCAPE, L"横向", L"切换 A4 横向宽幅排版"));
        pPageSetup->Add(ib.MakeLargeDrop(m11::CMD_PAGE_SAVE_SETUP, L"保存设置", L"保存或应用当前页面格式配置", {
            { Cmd(m11::CMD_PAGE_SAVE_SETUP), L"保存当前页面配置", L"记录页面排版参数" },
            { Cmd(m11::CMD_PAGE_SIZE_DLG), L"页面大小设置...", L"打开页面尺寸与边距对话框" }
        }));
    }

    if (auto* pLock = pCat->AddPanel(L"文档保护")) {
        pLock->Add(ib.MakeLarge(m11::CMD_DOC_LOCK, L"锁定文档", L"锁定文档防止误修改形貌参数"));
    }

    if (auto* pBg = pCat->AddPanel(L"页面背景")) {
        pBg->Add(ib.MakeLargeSplit(m11::CMD_BG_MODE_MENU, L"背景模式", L"选择页面纸张/画布背景模式", {
            { CMD_BG_WHITE_A4, L"白色 A4 纸张 (默认)", L"标准白色 A4 打印纸背景" },
            { CMD_BG_LIGHT_GRAY, L"浅灰办公纸张", L"柔和浅灰背景" },
            { CMD_BG_DARK_CANVAS, L"深色工作画布", L"深蓝工作区画布背景" },
            { Cmd(m11::CMD_VIEW_SHOW_DOTS), L"显示点", L"显示/隐藏 A4 对齐点阵" },
            { Cmd(m11::CMD_VIEW_SHOW_LINES), L"显示网格", L"显示/隐藏 A4 辅助网格线" }
        }));
    }

    if (auto* pPages = pCat->AddPanel(L"页面")) {
        pPages->Add(ib.MakeLargeSplit(m11::CMD_PAGE_INSERT, L"插入页面", L"插入空白页或预设形貌报告页", {
            { Cmd(m11::CMD_PAGE_INSERT), L"插入新分析页面", L"追加新的分析页面" },
            { CMD_BENCHMARK_REPORT_LAYOUT, L"原版标杆报告排版", L"生成 13 面板标杆报告页" },
            { Cmd(m11::CMD_NEW_DOC_SINGLE), L"单视图文档", L"插入单视图页" },
            { Cmd(m11::CMD_NEW_DOC_QUAD), L"四视图分析", L"插入四视图页" }
        }));
        pPages->Add(ib.MakeLargeSplit(m11::CMD_PAGE_DELETE, L"删除页面", L"删除当前活动报告页面", {
            { Cmd(m11::CMD_PAGE_DELETE), L"删除当前页", L"移除当前报告页" }
        }));
    }

    if (auto* pExp = pCat->AddPanel(L"导出")) {
        pExp->Add(ib.MakeLargeSplit(m11::CMD_EXPORT_PDF_PRINT, L"PDF文档", L"导出或打印当前报告为 PDF 文档", {
            { CMD_PRINT_NATIVE_DLG, L"打印文档...", L"打开系统打印对话框打印当前分析报告" }
        }));
        pExp->Add(ib.MakeLarge(m11::CMD_EXPORT_RTF_TXT, L"RTF文档", L"导出计量分析报告为 RTF/TXT"));
        pExp->Add(ib.MakeLargeSplit(m11::CMD_EXPORT_PNG_IMG, L"每页面一个图像", L"将每个报告页面导出为高清 PNG 或论文单框组图", {
            { CMD_EXPORT_SUBFIGURES_DIR, L"论文单框组图", L"一键导出全页 1600×1200 高清论文单框组图及中英双语图注说明书" }
        }));
        pExp->Add(ib.MakeLargeSplit(m11::CMD_EXPORT_CSV_TABLE, L"批量导出", L"一键导出全套交付数据包或交互式 HTML5 网页报告", {
            { CMD_EXPORT_HTML_REPORT, L"HTML 网页报告", L"导出支持交互式 3D 与参数检索的 HTML5 网页报告" }
        }));
    }

    ib.Finalize(darkTheme, registry);
}

inline void BuildTab1Illustrations(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"插图", 0, 0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pBg = pCat->AddPanel(L"背景")) {
        pBg->Add(ib.MakeLarge(m11::CMD_BG_MODE_MENU, L"背景模式", L"设置插图页面背景模式"));
    }

    if (auto* pTxt = pCat->AddPanel(L"文本与注释")) {
        pTxt->Add(ib.MakeLarge(m11::CMD_ILLUST_TEXTBOX, L"文本框", L"在页面或视图上添加文本框注释"));
        pTxt->Add(ib.MakeLarge(m11::CMD_ILLUST_TEXT, L"文本", L"添加无边框纯文本说明"));
        pTxt->Add(ib.MakeLarge(m11::CMD_ILLUST_NOTE, L"屏幕说明", L"添加黄色便签式屏幕说明"));
        pTxt->Add(ib.MakeLarge(m11::CMD_ILLUST_CALLOUT, L"气泡", L"添加指向特定特征的气泡标注"));
    }

    if (auto* pImg = pCat->AddPanel(L"图像与几何标注")) {
        pImg->Add(ib.MakeLarge(m11::CMD_ILLUST_COLOR_BG, L"彩色背景", L"设置自定义彩色填充背景"));
        pImg->Add(ib.MakeLargeSplit(m11::CMD_ILLUST_IMG_FILE, L"图像来自文件", L"从本地 PNG/BMP 插入外部图像", {
            { Cmd(m11::CMD_ILLUST_IMG_FILE), L"图像来自文件...", L"浏览本地图像文件" }
        }));
        pImg->Add(ib.MakeSmall(m11::CMD_ILLUST_SHAPE_CIRCLE, L"椭圆标注", L"绘制圆形/椭圆测量标注框"));
        pImg->Add(ib.MakeSmall(m11::CMD_ILLUST_SHAPE_LINE, L"线段标注", L"绘制几何辅助标尺线"));
        pImg->Add(ib.MakeSmall(m11::CMD_ILLUST_SHAPE_ARROW, L"箭头标注", L"绘制单向特征指示箭头"));
        pImg->Add(ib.MakeSmall(m11::CMD_ILLUST_SHAPE_RECT, L"矩形标注", L"绘制矩形选区方框"));
        pImg->Add(ib.MakeSmall(m11::CMD_ILLUST_CLEAR_ANNOTS, L"清除注释", L"清除或重置当前页面矢量注释"));
    }

    if (auto* pHdr = pCat->AddPanel(L"页眉与标识")) {
        pHdr->Add(ib.MakeLarge(m11::CMD_ILLUST_DATE, L"日期", L"插入当前测量日期戳"));
        pHdr->Add(ib.MakeLarge(m11::CMD_ILLUST_PAGENUM, L"页码", L"插入报告页码编号"));
        pHdr->Add(ib.MakeLarge(m11::CMD_ILLUST_USERINFO, L"用户信息", L"插入操作员与实验室溯源信息"));
        pHdr->Add(ib.MakeLarge(m11::CMD_ILLUST_LOGO, L"公司标志", L"插入实验室与仪器溯源徽标"));
        pHdr->Add(ib.MakeSmall(CMD_REPORT_HEADER_DLG, L"页眉页脚与机构设置...", L"定制实验机构名称、仪器型号、Logo 与页脚样式"));
    }

    if (auto* pAlign = pCat->AddPanel(L"排列与对齐")) {
        pAlign->Add(ib.MakeLargeSplit(CMD_ALIGN_FRAMES_LEFT, L"多框对齐与分布", L"对多个选中的研究框执行左对齐、顶对齐、等宽等高与水平均匀分布", {
            { CMD_ALIGN_FRAMES_LEFT,       L"左对齐",   L"将多选研究框左边缘对齐到活动基准框" },
            { CMD_ALIGN_FRAMES_TOP,        L"顶对齐",   L"将多选研究框顶边缘对齐到活动基准框" },
            { CMD_ALIGN_FRAMES_SAME_SIZE,  L"等宽等高", L"使所有选中研究框与活动基准框保持相同宽度与高度" },
            { CMD_ALIGN_FRAMES_DISTRIBUTE, L"均匀分布", L"按水平等间距均匀排列 3 个以上选中研究框" }
        }));
    }

    ib.Finalize(darkTheme, registry);
}

inline void BuildTab2Studies(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"案例材料", 0, 0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pFile = pCat->AddPanel(L"加载并保存")) {
        pFile->Add(ib.MakeLarge(m11::CMD_STUD_LOAD, L"加载案例", L"打开本地 .sur / .mnt / .vk4 / .xyz / .txt / .csv 表面数据"));
        pFile->Add(ib.MakeLarge(m11::CMD_STUD_MULTICHANNEL, L"创建多通道立方体", L"打开 .m11cube 拉曼高光谱立方体或构建多通道表面"));
        pFile->Add(ib.MakeLarge(m11::CMD_STUD_SAVE, L"保存表面", L"保存当前处理后的表面为 .sur 文件"));
    }

    if (auto* pMgr = pCat->AddPanel(L"文档中可用的案例材料")) {
        pMgr->Add(ib.MakeLarge(m11::CMD_STUD_REPLACE, L"替换", L"替换当前研究流中的表面数据并重算"));
        pMgr->Add(ib.MakeLarge(m11::CMD_STUD_MULTI_REPLACE, L"多次替换", L"批量替换文档中多个案例的源数据"));
        pMgr->Add(ib.MakeLarge(CMD_STUD_REPLACE_CUBE, L"替换立方体", L"替换当前多通道/高光谱立方体数据源 (.m11cube / .sur)"));
        pMgr->Add(ib.MakeLarge(m11::CMD_STUD_RENAME, L"重新命名案例", L"修改当前案例材料的显示名称"));
        pMgr->Add(ib.MakeLarge(CMD_STUD_RENAME_ELEMENTS, L"重命名元素", L"自定义重命名多通道元素、通道或坐标轴名称"));
        pMgr->Add(ib.MakeLarge(m11::CMD_STUD_EDIT_PROPS, L"编辑属性", L"编辑空间步长 dx/dy、单位与采样属性"));
        pMgr->Add(ib.MakeLarge(CMD_STUD_DELETE_CUR, L"删除", L"删除当前案例派生算子链并恢复初始表面状态"));
        pMgr->Add(ib.MakeLarge(m11::CMD_STUD_DELETE_UNUSED, L"删除未使用的案例", L"清理文档中未被引用的案例材料"));
    }

    if (auto* pTpl = pCat->AddPanel(L"模板")) {
        pTpl->Add(ib.MakeLarge(CMD_STUD_EXPORT_STUDIABLE, L"导出此案例材料", L"将当前案例材料导出为 .sur / .xyz / .csv / .txt 数据文件"));
    }

    ib.Finalize(darkTheme, registry);
}

inline CMFCRibbonCategory* BuildTab3Operators(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"运算符", 0, 0);
    if (!pCat) return nullptr;
    CategoryIconBuilder ib(pCat);

    if (auto* pPos = pCat->AddPanel(L"调整位置")) {
        pPos->Add(ib.MakeSmall(m11::CMD_OP_FLIP_X, L"水平镜像", L"沿 X 轴水平镜像翻转表面"));
        pPos->Add(ib.MakeSmallDrop(m11::CMD_OP_ROTATE_90, L"旋转90°", L"顺时针旋转表面 90°", {
            { Cmd(m11::CMD_OP_ROTATE_90), L"顺时针旋转 90°", L"将表面顺时针旋转 90°" },
            { CMD_OP_ROTATE_CCW90, L"逆时针旋转 90°", L"将表面逆时针旋转 90°" },
            { Cmd(m11::CMD_OP_FLIP_X), L"水平镜像", L"沿 X 轴水平翻转" },
            { Cmd(m11::CMD_OP_FLIP_Y), L"垂直翻转", L"沿 Y 轴垂直翻转" }
        }));
        pPos->Add(ib.MakeSmall(m11::CMD_OP_INVERT_Z, L"Z轴反转", L"反转 Z 轴高度正负方向 (Z -> -Z)"));
        pPos->Add(ib.MakeLarge(m11::CMD_OP_Z_OFFSET_DLG, L"调整 Z 偏移", L"设置 Z 轴比例因子、偏移量与零点基准"));
    }

    if (auto* pFit = pCat->AddPanel(L"拟合")) {
        pFit->Add(ib.MakeLargeSplit(m11::CMD_OP_LEVEL_DLG, L"校平", L"最小二乘平面/多项式校平对话框", {
            { Cmd(m11::CMD_OP_LEVEL_PLANE_FAST), L"快速平面校平 (LS-Plane)", L"执行全区域最小二乘平面校平" },
            { Cmd(m11::CMD_OP_LEVEL_ROW), L"逐行校平 (LSLI)", L"逐行扫描线基线对齐校平" },
            { Cmd(m11::CMD_OP_LEVEL_DLG), L"校平参数设置...", L"打开带实时预览的校平设置对话框" }
        }));
        pFit->Add(ib.MakeSmall(m11::CMD_OP_LEVEL_PLANE_FAST, L"平面校平", L"快速全区域最小二乘平面校平 (LS-Plane)"));
        pFit->Add(ib.MakeSmall(m11::CMD_OP_FORM_DLG, L"去除形状", L"去除二次/高次曲面/球面几何形状"));
        pFit->Add(ib.MakeSmall(m11::CMD_OP_LEVEL_ROW, L"逐行校平", L"逐行扫描线基线对齐校平 (Line-by-Line)"));
        pFit->Add(ib.MakeSmall(m11::CMD_OP_FORM_POLY2_FAST, L"二次形状去除", L"快速去除二阶多项式曲面形状 (Poly2)"));
        pFit->Add(ib.MakeSmall(m11::CMD_OP_FLIP_Y, L"垂直翻转", L"沿 Y 轴垂直镜像翻转表面"));
    }

    if (auto* pCorr = pCat->AddPanel(L"纠正")) {
        pCorr->Add(ib.MakeSmallDrop(m11::CMD_OP_RESAMPLE, L"重采样", L"双线性重采样调整表面网格分辨率", {
            { Cmd(m11::CMD_OP_RESAMPLE), L"重采样设置...", L"打开重采样网格分辨率对话框" }
        }));
        pCorr->Add(ib.MakeSmall(m11::CMD_OP_FILL_NMP, L"填充 NMP", L"插值修复表面未测点 (Non-Measured)"));
        pCorr->Add(ib.MakeSmall(CMD_OP_EDIT_MASK, L"编辑掩膜...", L"交互式矩形/阈值掩膜抠除异常区域并重建非测点"));
        pCorr->Add(ib.MakeSmallDrop(m11::CMD_OP_THRESH_DLG, L"阈值裁剪", L"按百分位/高度范围裁剪异常极值", {
            { Cmd(m11::CMD_OP_THRESH_DLG), L"阈值裁剪设置...", L"打开带 64-bin 直方图双红游标的阈值对话框" }
        }));
        pCorr->Add(ib.MakeSmall(m11::CMD_OP_OUTLIERS_REMOVE, L"剔除异常点", L"自动检测并剔除孤立尖峰异常点"));
        pCorr->Add(ib.MakeSmallDrop(m11::CMD_OP_SMOOTH_MEDIAN, L"中值去噪", L"3×3 中值滤波消除脉冲毛刺", {
            { Cmd(m11::CMD_OP_SMOOTH_MEDIAN), L"中值去噪 (3×3)", L"执行 3×3 空间中值滤波" },
            { Cmd(m11::CMD_OP_SMOOTH_GAUSS), L"高斯平滑 (3×3)", L"执行 3×3 空间高斯平滑" }
        }));
        pCorr->Add(ib.MakeSmall(m11::CMD_OP_SMOOTH_GAUSS, L"高斯平滑", L"3×3 空间高斯低通平滑滤波"));
        pCorr->Add(ib.MakeLarge(m11::CMD_OP_TIP_DECONV, L"尖端反褶积", L"探针针尖形貌反褶积修正"));
    }

    if (auto* pFilt = pCat->AddPanel(L"滤波")) {
        pFilt->Add(ib.MakeSmall(m11::CMD_OP_FILTER_DLG, L"ISO 滤波", L"配置 ISO 16610-61 高斯滤波器截止波长"));
        pFilt->Add(ib.MakeSmallDrop(m11::CMD_OP_ISO_ROUGH_FAST, L"ISO 粗糙度", L"提取高通粗糙度 S-L 表面 (λc)", {
            { Cmd(m11::CMD_OP_ISO_ROUGH_FAST), L"ISO 粗糙度 (λc=80µm)", L"快速提取粗糙度成分" },
            { Cmd(m11::CMD_OP_ISO_WAVE_FAST), L"ISO 波纹度 (λc=80µm)", L"快速提取波纹度成分" },
            { Cmd(m11::CMD_OP_FILTER_DLG), L"ISO 滤波设置...", L"自定义截止波长 λc" }
        }));
        pFilt->Add(ib.MakeSmall(m11::CMD_OP_FFT_FILTER, L"FFT 滤波", L"2D 快速傅里叶频域滤波"));
        pFilt->Add(ib.MakeSmall(m11::CMD_OP_ISO_WAVE_FAST, L"ISO 波纹度", L"提取低通波纹度 L-F 表面 (λc)"));
        pFilt->Add(ib.MakeSmall(m11::CMD_OP_MEXICAN_7, L"墨西哥帽滤波", L"7×7 墨西哥帽连续小波微结构增强"));
        pFilt->Add(ib.MakeSmall(CMD_OP_SPATIAL_DLG, L"空间核滤波...", L"加载 XML 空间卷积核或高斯/中值/拉普拉斯滤波实时预览"));
        pFilt->Add(ib.MakeSmall(m11::CMD_OP_CLEAR_ALL, L"清除全部算子", L"清空全部处理算子并恢复原始数据"));
        pFilt->Add(ib.MakeLarge(m11::CMD_OP_MORPH_FILTER, L"形态滤波", L"开闭运算与球形结构元形态学滤波"));
        pFilt->Add(ib.MakeLarge(m11::CMD_OP_BANDPASS, L"带通滤波器组", L"多频带通分离微观结构尺度"));
    }

    if (auto* pExt = pCat->AddPanel(L"提取")) {
        pExt->Add(ib.MakeSmall(m11::CMD_OP_EXTRACT_PROF_H, L"提取水平剖面", L"沿水平参考线提取 2D 轮廓剖面"));
        pExt->Add(ib.MakeSmall(m11::CMD_OP_EXTRACT_PROF_DIAG, L"提取自由剖面", L"沿对角或斜线提取 2D 轮廓剖面"));
        pExt->Add(ib.MakeSmall(m11::CMD_OP_EXTRACT_AREA, L"提取子区域", L"裁剪提取中心 ROI 局部矩形表面"));
        pExt->Add(ib.MakeSmall(CMD_STUDY_WATERFALL, L"多剖面瀑布流", L"沿采样方向提取多条平行等距剖面瀑布流"));
    }

    if (auto* pMulti = pCat->AddPanel(L"拼接与数学")) {
        pMulti->Add(ib.MakeLarge(m11::CMD_OP_STITCH_INFO, L"表面拼接", L"2D FFT 相位相关多视场无痕拼接与融合"));
        pMulti->Add(ib.MakeSmall(m11::CMD_OP_MATH_DIFF, L"减法差分", L"计算两层表面高度差与磨损体积 (A - B)"));
        pMulti->Add(ib.MakeSmall(m11::CMD_OP_MATH_SQ, L"数学运算", L"高度场平方能量与公式变换"));
        pMulti->Add(ib.MakeSmall(m11::CMD_CTX_AXIS_DLG, L"调整轴", L"设置 X/Y/Z 坐标轴比例与刻度"));
        pMulti->Add(ib.MakeSmall(CMD_STUDY_SHELL_CAD, L"CAD 网格比对", L"与名义 CAD (.stl/.obj/.ply) 或几何基准进行 6-DOF ICP 偏差比对"));
        pMulti->Add(ib.MakeSmall(CMD_OP_SEM_3D_RECON, L"SEM 三维重建", L"基于 4 象限背散射电子 (BSE) 光度立体法重建真实三维高度"));
    }

    ib.Finalize(darkTheme, registry);
    return pCat;
}

inline void BuildTab4StudiesAnalyze(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"案例", 0, 0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pViews = pCat->AddPanel(L"视图")) {
        pViews->Add(ib.MakeLarge(m11::CMD_STUDY_PSEUDO, L"伪色视图", L"切换到二维伪彩色高度等高视图"));
        pViews->Add(ib.MakeSmall(m11::CMD_STUDY_3D, L"3D 视图", L"切换并聚焦 OpenGL 3D 交互渲染视图"));
        pViews->Add(ib.MakeSmall(m11::CMD_STUDY_COLOC, L"共定位", L"光学真彩与三维形貌亚像素配准共定位"));
        pViews->Add(ib.MakeSmall(CMD_STUDY_SEM_COLORIZE, L"SEM 伪彩上色", L"保留高频纹理亮度的 SEM 多相分割伪彩上色与卷帘对比"));
    }

    if (auto* pTbl = pCat->AddPanel(L"参数表")) {
        pTbl->Add(ib.MakeLargeSplit(m11::CMD_STUDY_PARAM_TABLE, L"参数表", L"生成/切换 ISO 25178 & 4287 参数表", {
            { Cmd(m11::CMD_STUDY_PARAM_TABLE), L"显示完整参数表", L"展示 ISO 25178 与 ISO 4287 全套参数" },
            { Cmd(m11::CMD_RES_FILTER_3D), L"ISO 25178 (3D 区域)", L"仅显示三维面粗糙度参数" },
            { Cmd(m11::CMD_RES_FILTER_2D), L"ISO 4287 (2D 轮廓)", L"仅显示二维轮廓参数" }
        }));
    }

    if (auto* pDist = pCat->AddPanel(L"距离与台阶")) {
        pDist->Add(ib.MakeLarge(m11::CMD_STUDY_DIST_MEAS, L"手动测量", L"在 2D 表面上进行距离与高差测量"));
        pDist->Add(ib.MakeSmall(m11::CMD_STUDY_STEP_HEIGHT, L"台阶高度", L"计算并展示标准 ISO 5436-1 台阶高度"));
        pDist->Add(ib.MakeSmall(m11::CMD_STUDY_STEP_TIGHT, L"紧致台阶", L"按窄窗口(紧致基准)评估台阶高度"));
        pDist->Add(ib.MakeSmall(m11::CMD_STUDY_STEP_WIDE, L"宽窗口台阶", L"按宽窗口(全平台基准)评估台阶高度"));
        pDist->Add(ib.MakeLargeSplit(CMD_CALIPER_DUAL, L"双卡尺测量", L"在 2D 表面与剖面图上拖拽双卡尺交互测量 ΔX/ΔZ", {
            { CMD_CALIPER_DUAL, L"双卡尺测量", L"启动交互双游标卡尺" },
            { CMD_CALIPER_STEP4, L"四卡尺台阶/沟槽", L"启动四游标 OLS 平台回归台阶测量" },
            { CMD_CALIPER_ARC3, L"三点圆弧半径", L"启动三点外接圆拟合圆弧半径测量" },
            { CMD_CALIPER_OFF, L"默认/清除卡尺", L"退出特殊卡尺模式并恢复默认交互" }
        }));
        pDist->Add(ib.MakeSmall(CMD_CALIPER_STEP4, L"四卡尺台阶/沟槽", L"四游标最小二乘回归台阶高度 H 与沟槽宽 W"));
        pDist->Add(ib.MakeSmall(CMD_CALIPER_ARC3, L"三点圆弧半径", L"三锚点圆弧半径 R 与偏差拟合"));
        pDist->Add(ib.MakeSmall(CMD_CALIPER_OFF, L"默认/清除卡尺", L"恢复默认自由剖面交互"));
        pDist->Add(ib.MakeSmall(CMD_STUDY_WATERFALL, L"多剖面瀑布流", L"绘制 5 剖面错位叠加瀑布流与截面形貌演变"));
        pDist->Add(ib.MakeSmall(CMD_STUDY_MOTIF_DLG, L"ISO 12085 沟纹 Motif", L"ISO 12085 轮廓图形参数法 (R / Rx / AR / W / AW)"));
        pDist->Add(ib.MakeSmall(CMD_PIN_CALIPER_ANNOT, L"钉入卡尺批注", L"将当前卡尺台阶高或十字光标读数钉为页面可拖拽批注卡片"));
        pDist->Add(ib.MakeSmall(CMD_PROFILE_LOCK_REF, L"锁定参考剖面", L"锁定/清除当前剖面作为 A/B 参考基准虚线叠加对比"));
        pDist->Add(ib.MakeSmall(CMD_STUDY_CD_TRENCH, L"临界尺寸与沟槽", L"SEMI P47 半导体临界尺寸 CD / 侧壁角 SWA / LER / LWR 分析"));
        pDist->Add(ib.MakeSmall(CMD_STUDY_THICKNESS, L"厚度分析", L"双轮廓/上下表面厚度与极值间隙分析 (kind=27)"));
        pDist->Add(ib.MakeSmall(CMD_CTX_2D_ROI_STATS, L"微区实时统计框", L"开启 2D 表面可拖拽微区矩形与实时 Sa/Sq/Sz/Mean ΔZ 统计浮窗"));
    }

    if (auto* pPart = pCat->AddPanel(L"粒子、孔隙与频率")) {
        pPart->Add(ib.MakeSmall(m11::CMD_STUDY_PARTICLES_DLG, L"粒子分析", L"阈值分割凸起微粒并统计面积/高度"));
        pPart->Add(ib.MakeSmall(m11::CMD_STUDY_PORES_DLG, L"孔隙网络", L"检测低谷孔洞分布与连通面积"));
        pPart->Add(ib.MakeSmall(m11::CMD_STUDY_SCALE_SENS, L"标度敏感分析", L"执行 ASME B46.1 多尺度面积-尺度分析"));
        pPart->Add(ib.MakeSmall(m11::CMD_STUDY_SLOPE_DIST, L"坡度分布", L"统计表面局部倾角与坡度极坐标分布"));
        pPart->Add(ib.MakeSmall(m11::CMD_STUDY_PSD_VIEW, L"PSD 频谱", L"切换研究面板至功率谱密度 (PSD) 分析"));
        pPart->Add(ib.MakeSmall(m11::CMD_STUDY_ISOTROPY, L"方向各向同性", L"计算纹理主方向 Std 与各向同性 Str"));
        pPart->Add(ib.MakeSmall(CMD_STUDY_ACF_VIEW, L"自相关函数", L"计算二维空间自相关函数 ACF 与 Sal/Str 纹理衰减椭圆"));
        pPart->Add(ib.MakeSmall(CMD_STUDY_LEAD_TWIST, L"导程与扭曲", L"分析车削/轴类表面螺旋导程角、导程节距与扭曲周期"));
        pPart->Add(ib.MakeSmall(CMD_STUDY_FIBER_ANALYSIS, L"纤维取向分析", L"纤维骨架直径分布 (EDT)、主导取向角 θ₀ 与 180° 玫瑰图统计 (kind=26)"));
    }

    if (auto* pVol = pCat->AddPanel(L"功能与体积")) {
        pVol->Add(ib.MakeLargeSplit(m11::CMD_STUDY_ABBOTT_VIEW, L"Abbott 曲线", L"切换至 Abbott-Firestone 承载率曲线", {
            { Cmd(m11::CMD_STUDY_ABBOTT_VIEW), L"Abbott-Firestone 曲线", L"显示材料承载率曲线" },
            { Cmd(m11::CMD_RES_HISTOGRAM), L"分布图", L"显示高度分布直方图" },
            { Cmd(m11::CMD_STUDY_VOLUME_PARAMS), L"体积参数", L"计算 Vmp / Vmc / Vvc / Vvv" }
        }));
        pVol->Add(ib.MakeLarge(m11::CMD_STUDY_VOLUME_PARAMS, L"体积参数", L"计算 Vmp / Vmc / Vvc / Vvv 功能体积"));
        pVol->Add(ib.MakeLarge(CMD_STUDY_SHELL_CAD, L"CAD 网格比对", L"三维壳体/网格与名义 CAD 模型 6-DOF ICP 全场偏差分析"));
        pVol->Add(ib.MakeLarge(CMD_STUDY_AFM_FORCE, L"AFM 力曲线", L"MountainsSPIP® AFM 力-压入曲线解析、粘附力与 Hertz/DMT 弹性模量拟合 (kind=25)"));
        pVol->Add(ib.MakeSmall(CMD_STUDY_FORCE_VOLUME, L"力阵列分析", L"AFM Force Volume 2D 杨氏模量与粘附力分布映射 (kind=28)"));
        pVol->Add(ib.MakeSmall(CMD_STUDY_TOMOGRAPHY, L"层析成像立方体", L"三维多通道 XY/XZ/YZ 正交切片与 MIP 体绘制分析 (kind=29)"));
    }

    if (auto* pId = pCat->AddPanel(L"摘要与身份证")) {
        pId->Add(ib.MakeLarge(m11::CMD_STUDY_ID_CARD, L"身份证", L"显示样品全面计量身份证与标准对标"));
        pId->Add(ib.MakeLarge(m11::CMD_STUDY_OP_SUMMARY, L"当前运算符摘要", L"展示当前表面应用的全部算子历史摘要"));
    }

    ib.Finalize(darkTheme, registry);
}

inline void BuildTab5Results(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"结果", 0, 0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pVar = pCat->AddPanel(L"变量与计算")) {
        pVar->Add(ib.MakeLarge(m11::CMD_RES_ADD_VAR, L"添加变量", L"将 ISO 参数注册为自定义报告变量"));
        pVar->Add(ib.MakeLarge(m11::CMD_RES_CALC_DLG, L"结果计算器", L"对多个 ISO 计量参数进行公式计算"));
        pVar->Add(ib.MakeLarge(CMD_TOGGLE_Z_UNIT_NM, L"纳米单位 (nm)", L"切换 2D/3D/剖面/参数表高度与表面粗糙度参数单位显示 (µm <-> nm)"));
    }

    if (auto* pStat = pCat->AddPanel(L"统计图表")) {
        pStat->Add(ib.MakeLarge(m11::CMD_RES_STATS_SUMMARY, L"统计摘要", L"汇总 41 项参数均值/极值/标准差"));
        pStat->Add(ib.MakeLarge(m11::CMD_RES_HISTOGRAM, L"分布图", L"查看表面高度与特征概率分布图"));
    }

    if (auto* pTol = pCat->AddPanel(L"公差限制与过滤")) {
        pTol->Add(ib.MakeLarge(m11::CMD_RES_TOLERANCE_DLG, L"公差管理器", L"设置参数上下公差限 (Pass/Fail)"));
        pTol->Add(ib.MakeLarge(m11::CMD_RES_TOLERANCE_TOGGLE, L"公差限制", L"开启/关闭参数表公差合格红绿灯提示"));
        pTol->Add(ib.MakeLargeDrop(m11::CMD_RES_FILTER_ALL, L"结果表", L"过滤参数表 (全部/ISO25178/4287)", {
            { Cmd(m11::CMD_RES_FILTER_ALL), L"全部 41 项参数", L"显示全部三维与二维参数" },
            { Cmd(m11::CMD_RES_FILTER_3D), L"ISO 25178 (3D 区域)", L"仅显示三维区域参数" },
            { Cmd(m11::CMD_RES_FILTER_2D), L"ISO 4287 (2D 轮廓)", L"仅显示二维轮廓参数" },
            { Cmd(m11::CMD_RES_FILTER_SPATIAL), L"空间与功能体积参数", L"显示空间特征与体积参数" }
        }));
    }

    if (auto* pExp = pCat->AddPanel(L"导出")) {
        pExp->Add(ib.MakeLarge(m11::CMD_RES_EXPORT_TXT, L"导出 TXT", L"导出全部计算结果为 TXT 计量报告"));
        pExp->Add(ib.MakeLarge(m11::CMD_RES_EXPORT_CSV, L"导出 CSV", L"导出选定参数表为 CSV 电子表格"));
    }

    ib.Finalize(darkTheme, registry);
}

inline void BuildTab6Automation(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"自动化", 0, 0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pRep = pCat->AddPanel(L"替换")) {
        pRep->Add(ib.MakeLarge(m11::CMD_STUD_REPLACE, L"替换", L"在自动化流程中替换当前样品"));
        pRep->Add(ib.MakeLarge(m11::CMD_STUD_MULTI_REPLACE, L"多次替换", L"批量代入多组测试样本执行重算"));
    }

    if (auto* pSF = pCat->AddPanel(L"SmartFlow")) {
        pSF->Add(ib.MakeLarge(m11::CMD_AUTO_SF_BASIC, L"基础纹理", L"运行/保存基础纹理分析 SmartFlow"));
        pSF->Add(ib.MakeLarge(m11::CMD_AUTO_SF_ROUGHNESS, L"ISO 粗糙度", L"运行/保存 ISO 粗糙度分离流程"));
        pSF->Add(ib.MakeLarge(CMD_AUTO_SMARTFLOW_MGR, L"SmartFlow 管理器", L"运行/管理用户自定义 SmartFlow 流程宏 (portable_smartflows.ini)"));
        pSF->Add(ib.MakeLargeDrop(m11::CMD_AUTO_SMARTFLOW_MENU, L"应用 SmartFlow", L"选择并一键执行预设 SmartFlow 宏", {
            { Cmd(m11::CMD_AUTO_SF_BASIC), L"基础纹理分析", L"运行基础纹理流程" },
            { Cmd(m11::CMD_AUTO_SF_ROUGHNESS), L"ISO 粗糙度分离", L"运行 ISO 粗糙度分离" },
            { Cmd(m11::CMD_AUTO_SF_PROFILE), L"剖面台阶分析", L"运行剖面台阶分析" },
            { Cmd(m11::CMD_AUTO_SF_REPAIR), L"修复降噪流程", L"运行 NMP 修复与中值去噪" },
            { Cmd(m11::CMD_AUTO_SF_MEXICAN), L"微结构小波", L"运行墨西哥帽小波分析" }
        }));
    }

    if (auto* pTpl = pCat->AddPanel(L"模板与文档")) {
        pTpl->Add(ib.MakeSmall(m11::CMD_AUTO_SF_REPAIR, L"修复降噪流程", L"执行 NMP 修复与中值去噪流程"));
        pTpl->Add(ib.MakeSmallDrop(m11::CMD_AUTO_APPLY_TEMPLATE_QUAD, L"应用模板", L"应用 4 视图标准分析模板或打开模板画廊", {
            { Cmd(m11::CMD_AUTO_APPLY_TEMPLATE_QUAD), L"应用 4 视图标准模板", L"应用 4 视图标准形貌分析模板" },
            { CMD_TEMPLATE_GALLERY, L"报告模板画廊...", L"打开 6 大行业图形报告模板画廊 (.m11tpl)" }
        }, true));
        pTpl->Add(ib.MakeSmall(m11::CMD_DOC_LOCK, L"锁定整个程序", L"锁定当前工作区防止更改流程"));
        pTpl->Add(ib.MakeLarge(m11::CMD_AUTO_APPLY_TEMPLATE_SINGLE, L"新建统计文档", L"应用单视图汇总统计模板（ISO 参数表 + 高度直方图 + 统计摘要）"));
    }

    if (auto* pSet = pCat->AddPanel(L"设置与参考")) {
        pSet->Add(ib.MakeSmall(m11::CMD_AUTO_SF_MEXICAN, L"微结构小波", L"运行微结构小波流程并同步框架"));
        pSet->Add(ib.MakeSmall(m11::CMD_AUTO_OP_SETTINGS, L"运算符设置", L"配置高斯滤波 λc 与默认算子参数"));
        pSet->Add(ib.MakeSmall(m11::CMD_HELP_REF_GUIDE, L"参考指南", L"打开自动化宏与 ISO 标准参考指南"));
        pSet->Add(ib.MakeSmallDrop(m11::CMD_HELP_EXAMPLES_MENU, L"集成示例", L"选择内置演示样本与集成对标包", {
            { Cmd(m11::CMD_STUD_SYNTH_STEP), L"5µm 标准台阶样本", L"生成标准台阶" },
            { Cmd(m11::CMD_STUD_SYNTH_WAVE), L"多尺度波纹校准样本", L"生成波纹样本" },
            { Cmd(m11::CMD_STUD_SYNTH_PILLARS), L"微柱阵列校准表面", L"生成微柱样本" }
        }, false));
    }

    ib.Finalize(darkTheme, registry);
}

inline void BuildTab7View(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"视图", 0, 0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pShow = pCat->AddPanel(L"显示/隐藏")) {
        pShow->Add(ib.MakeCheckBox(m11::CMD_VIEW_PAGE_PANEL, L"页面浏览器", L"显示/隐藏左侧页面缩略图与文件面板"));
        pShow->Add(ib.MakeCheckBox(m11::CMD_VIEW_FAV_PANEL, L"工作流/收藏夹", L"显示/隐藏右侧工作流树与收藏夹面板"));
        pShow->Add(ib.MakeCheckBox(m11::CMD_VIEW_RIGHT_PANEL, L"结果管理器", L"显示/隐藏右侧 ISO 计量结果管理器面板"));
        pShow->Add(ib.MakeCheckBox(m11::CMD_VIEW_STATUSBAR, L"状态栏", L"显示/隐藏底部坐标与缩放状态栏"));
    }

    if (auto* pGrid = pCat->AddPanel(L"网格与辅助线")) {
        pGrid->Add(ib.MakeLargeSplit(m11::CMD_VIEW_SNAP_GRID, L"磁栅", L"开启/配置视图对齐磁栅吸附模式", {
            { Cmd(m11::CMD_VIEW_SNAP_GRID), L"切换对齐磁栅", L"开启或关闭对齐吸附" },
            { Cmd(m11::CMD_VIEW_SHOW_DOTS), L"显示点", L"显示对齐点阵" },
            { Cmd(m11::CMD_VIEW_SHOW_LINES), L"显示网格", L"显示对齐网格" }
        }));
        pGrid->Add(ib.MakeSmall(m11::CMD_VIEW_SHOW_DOTS, L"显示点", L"显示/隐藏 A4 纸张对齐点阵"));
        pGrid->Add(ib.MakeSmall(m11::CMD_VIEW_SHOW_LINES, L"显示网格", L"显示/隐藏 A4 纸张辅助网格线"));
        pGrid->Add(ib.MakeSmallDrop(m11::CMD_VIEW_MARGINS, L"位置边距", L"显示/调整 A4 纸张安全页边距线", {
            { Cmd(m11::CMD_VIEW_MARGINS), L"显示/隐藏页边距", L"切换显示 A4 页边距线" }
        }));
        pGrid->Add(ib.MakeLarge(m11::CMD_VIEW_NONPRINT, L"非打印区域", L"高亮显示页面非打印裁剪边界"));
        pGrid->Add(ib.MakeLarge(CMD_VIEW_SCREEN_FRAMES_ONLY, L"仅屏幕显示框架", L"切换仅屏幕全铺框架模式（隐藏 A4 纸张边距与阴影）"));
    }

    if (auto* pZoom = pCat->AddPanel(L"缩放与显示模式")) {
        pZoom->Add(ib.MakeLarge(m11::CMD_VIEW_ZOOM_DLG, L"缩放", L"自定义文档画布与 3D 视图缩放比例"));
        pZoom->Add(ib.MakeLarge(m11::CMD_VIEW_ZOOM_100, L"100%", L"恢复 100% 原始比例显示"));
        pZoom->Add(ib.MakeLarge(m11::CMD_VIEW_ZOOM_FIT, L"整个页面", L"缩放到整页适应视口大小"));
        pZoom->Add(ib.MakeLarge(m11::CMD_VIEW_ZOOM_WIDTH, L"页面宽度", L"按页面宽度适应窗口显示"));
        pZoom->Add(ib.MakeSmall(m11::CMD_VIEW_ZOOM_IN, L"放大", L"放大文档页面视图 (Ctrl+滚轮向上)"));
        pZoom->Add(ib.MakeSmall(m11::CMD_VIEW_ZOOM_OUT, L"缩小", L"缩小文档页面视图 (Ctrl+滚轮向下)"));
        pZoom->Add(ib.MakeLarge(CMD_VIEW_CONTINUOUS_PAGES, L"连续显示", L"多页连续纵向滚动显示模式"));
        pZoom->Add(ib.MakeLarge(CMD_VIEW_SINGLE_PAGE, L"逐页", L"单页居中聚焦显示模式"));
        pZoom->Add(ib.MakeLarge(CMD_VIEW_IMMERSIVE, L"沉浸大画布 (F11)", L"进入/退出 F11 沉浸大画布模式（自动隐藏/恢复侧边停靠栏）"));
    }

    if (auto* pTheme = pCat->AddPanel(L"主题外观")) {
        pTheme->Add(ib.MakeLarge(m11::CMD_VIEW_THEME_TOGGLE, L"切换主题", L"切换深石油蓝 / 浅色办公外观主题"));
        pTheme->Add(ib.MakeSmall(CMD_3D_TRAJECTORY_EXPORT, L"3D 飞越动画 GIF", L"基于 .trj 轨迹导出循环 3D 飞越动画 GIF89a"));
    }

    if (auto* pLang = pCat->AddPanel(L"界面语言")) {
        pLang->Add(ib.MakeLarge(CMD_TOGGLE_UI_LANG, L"中文 / English", L"实时切换中文 / English 界面语言"));
    }

    ib.Finalize(darkTheme, registry);
}

inline void BuildTab8Help(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddCategory(L"帮助", 0, 0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pDocs = pCat->AddPanel(L"入门与指南")) {
        pDocs->Add(ib.MakeLarge(m11::CMD_HELP_HOME_WELCOME, L"主页", L"打开 MountainsLab® 欢迎主页"));
        pDocs->Add(ib.MakeLarge(m11::CMD_HELP_5WORDS, L"要知道的5个字", L"快速了解核心 5 个计量概念"));
        pDocs->Add(ib.MakeLargeSplit(m11::CMD_HELP_TUTORIAL, L"教程", L"查看表面形貌处理工作流教程", {
            { Cmd(m11::CMD_HELP_TUTORIAL), L"交互式功能教程", L"打开软件操作教程" }
        }));
        pDocs->Add(ib.MakeLargeDrop(m11::CMD_HELP_EXAMPLES_MENU, L"分析示例", L"加载内置 ISO 标准计量演示样本", {
            { Cmd(m11::CMD_STUD_SYNTH_STEP), L"5µm 标准台阶样本", L"生成标准台阶" },
            { Cmd(m11::CMD_STUD_SYNTH_WAVE), L"多尺度波纹校准样本", L"生成波纹样本" },
            { Cmd(m11::CMD_STUD_SYNTH_PILLARS), L"微柱阵列校准表面", L"生成微柱样本" }
        }));
        pDocs->Add(ib.MakeLarge(m11::CMD_HELP_REF_GUIDE, L"参考指南", L"查阅 ISO 25178 / 4287 参数公式指南"));
    }

    if (auto* pDiag = pCat->AddPanel(L"设置与帮助")) {
        pDiag->Add(ib.MakeLarge(m11::CMD_HELP_DIAG_SUPPORT, L"支持中心", L"运行 C++ 引擎状态与 22 项计量自检诊断"));
        pDiag->Add(ib.MakeLarge(m11::CMD_VIEW_THEME_TOGGLE, L"设置向导 / 切换主题", L"切换深石油蓝 / 浅色办公外观主题"));
        pDiag->Add(ib.MakeLarge(CMD_TOGGLE_UI_LANG, L"中文 / English", L"实时切换中文 / English 界面语言"));
    }

    if (auto* pEng = pCat->AddPanel(L"关于与许可证")) {
        pEng->Add(ib.MakeLarge(CMD_LOCAL_COMPUTE_ENGINE, L"本地计算引擎", L"查看纯 C++ 便携计算引擎、OpenGL 3.3 与插件状态"));
        pEng->Add(ib.MakeLarge(m11::CMD_STUD_DEVICE_INFO, L"选择设备", L"查看扫描传感器采集设备与分辨率信息"));
        pEng->Add(ib.MakeLarge(m11::CMD_HELP_LICENSE, L"许可证", L"查看便携专业版无锁授权与本地校验信息"));
        pEng->Add(ib.MakeLarge(m11::CMD_HELP_SELECT_PRODUCT, L"选择产品", L"切换 MountainsLab® Premium 配置模块"));
        pEng->Add(ib.MakeLarge(CMD_HELP_ABOUT_PORTABLE, L"关于 MountainsLab®", L"关于 MountainsLab® Premium 11 便携专业版"));
    }

    ib.Finalize(darkTheme, registry);
}

inline void BuildTab9ContextualSurfaceView(
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    std::vector<PortableCategoryStripSpec>& registry)
{
    CMFCRibbonCategory* pCat = wndRibbon.AddContextCategory(
        L"  伪色与3D视图  ",
        L"表面视图",
        CTX_SURFACE_VIEW_ID,
        AFX_CategoryColor_Green,
        0,
        0);
    if (!pCat) return;
    CategoryIconBuilder ib(pCat);

    if (auto* pQuick = pCat->AddPanel(L"快速处理")) {
        pQuick->Add(ib.MakeLargeSplit(m11::CMD_CTX_QUICK_PREPROC, L"快速预处理", L"一键校平/去噪或选择预处理算子", {
            { Cmd(m11::CMD_OP_LEVEL_PLANE_FAST), L"快速平面校平", L"执行全区域最小二乘平面校平" },
            { Cmd(m11::CMD_OP_FORM_POLY2_FAST), L"二次形状去除", L"快速去除二阶多项式曲面形状" },
            { Cmd(m11::CMD_OP_FILL_NMP), L"填充 NMP", L"插值修复未测点" },
            { CMD_OP_EDIT_MASK, L"编辑掩膜...", L"交互式局部区域掩膜抠除与填充" },
            { Cmd(m11::CMD_OP_SMOOTH_GAUSS), L"高斯平滑", L"3×3 空间高斯平滑" }
        }));
        pQuick->Add(ib.MakeLargeSplit(m11::CMD_CTX_QUICK_EXTRACT, L"快速提取", L"快速提取水平/对角剖面或局部区域", {
            { Cmd(m11::CMD_OP_EXTRACT_PROF_H), L"提取水平剖面", L"沿水平线提取剖面" },
            { Cmd(m11::CMD_OP_EXTRACT_PROF_DIAG), L"提取自由剖面", L"沿对角斜线提取剖面" },
            { Cmd(m11::CMD_OP_EXTRACT_AREA), L"提取子区域", L"提取矩形 ROI 区域" }
        }));
    }

    if (auto* pFrame = pCat->AddPanel(L"框架样式")) {
        pFrame->Add(ib.MakeSmall(m11::CMD_CTX_FRAME_BORDER, L"框架轮廓", L"切换研究框架边框样式"));
        pFrame->Add(ib.MakeSmall(m11::CMD_CTX_FRAME_FILL, L"框架填充", L"设置研究框架背景填充色"));
        pFrame->Add(ib.MakeSmall(m11::CMD_CTX_FRAME_TITLE, L"标题", L"自定义当前研究视图标题栏文字"));
    }

    if (auto* pPal = pCat->AddPanel(L"光标与调色板")) {
        pPal->Add(ib.MakeLarge(m11::CMD_CTX_CURSOR_TOGGLE, L"光标", L"显示/隐藏 2D 交互式剖面切线光标"));
        pPal->Add(ib.MakeSmall(m11::CMD_CTX_PAL_INVERT, L"反转颜色", L"反转伪彩色标方向"));
        pPal->Add(ib.MakeSmallDrop(m11::CMD_CTX_PALETTE_MENU, L"案例的调色板", L"选择 Rainbow/Viridis/Copper/Gray/AFM Gold/Iron/Turbo/Cool-Warm 或鲁棒色标增强", {
            { CMD_CTX_ROBUST_LUT, L"自动优化色标", L"开启/关闭 P1%~P99% 鲁棒分位色阶增强（抗极端尖峰干扰）" },
            { Cmd(m11::CMD_CTX_PAL_RAINBOW), L"Rainbow 彩虹色标", L"经典高对比 Rainbow 伪色" },
            { Cmd(m11::CMD_CTX_PAL_VIRIDIS), L"Viridis 科学色标", L"感知均匀科学色标" },
            { Cmd(m11::CMD_CTX_PAL_COPPER), L"Copper 铜色调色板", L"暖铜色调高光色标" },
            { Cmd(m11::CMD_CTX_PAL_GRAY), L"Grayscale 灰度", L"单色灰度高度映射" },
            { CMD_CTX_PAL_AFM_GOLD, L"AFM Gold 金棕色标", L"探针 AFM 金棕高动态伪彩 (pal=4)" },
            { CMD_CTX_PAL_IRON, L"Thermal Iron 热铁色标", L"热成像 Inferno/Iron 紫红橙白伪彩 (pal=5)" },
            { CMD_CTX_PAL_TURBO, L"Turbo 高对比光谱", L"高对比全光谱平滑伪彩 (pal=6)" },
            { CMD_CTX_PAL_COOLWARM, L"Cool-Warm 蓝白红", L"零均值双向冷暖对称伪彩 (pal=7)" },
            { Cmd(m11::CMD_CTX_PAL_INVERT), L"反转颜色", L"翻转当前调色板方向" }
        }, false));
        pPal->Add(ib.MakeSmall(CMD_CTX_ROBUST_LUT, L"自动优化色标", L"开启/关闭 P1%~P99% 鲁棒分位色阶增强（抗极端尖峰干扰）"));
        pPal->Add(ib.MakeSmall(m11::CMD_CTX_COLORBAR_HIST, L"颜色标度", L"显示/隐藏色标旁的高度直方图分布"));
        pPal->Add(ib.MakeSmall(CMD_CTX_CONTOUR_OVERLAY, L"等高线叠加", L"开关 2D 视图亚像素 Marching-Squares 10 级等高线与高程标注"));
        pPal->Add(ib.MakeSmall(CMD_CTX_XY_MARGINALS, L"正交双截面", L"开关 2D 表面与十字光标 60fps 联动的 X-Y 正交双截面边栏"));
        pPal->Add(ib.MakeSmall(CMD_CTX_2D_LOUPE, L"局部放大镜", L"开关 2D 伪彩表面 4× 双线性局部放大镜（或按住 Alt 键悬停临时启用）"));
        pPal->Add(ib.MakeSmall(CMD_TOGGLE_Z_UNIT_NM, L"纳米单位 (nm)", L"切换高度色标、2D/3D/剖面与结果参数表显示单位 (µm <-> nm)"));
        pPal->Add(ib.MakeSmall(CMD_CTX_2D_ROI_STATS, L"微区实时统计框", L"开关 2D 表面可拖拽/缩放微区实时 Sa/Sq/Sz/Mean ΔZ 统计浮窗"));
        pPal->Add(ib.MakeSmall(CMD_CTX_2D_ROI_EXTRACT, L"提取微区算子", L"将当前 2D 微区矩形裁剪提取为工作流新步骤算子"));
        pPal->Add(ib.MakeLargeSplit(m11::CMD_CTX_ENHANCE_Z_UP, L"增强 Z", L"增大或减弱 Z 轴立体感夸大倍率", {
            { Cmd(m11::CMD_CTX_ENHANCE_Z_UP), L"增强 Z 比例 (上)", L"增大 Z 轴立体感比例" },
            { Cmd(m11::CMD_CTX_ENHANCE_Z_DOWN), L"减弱 Z 比例 (下)", L"减弱 Z 轴立体感比例" }
        }));
    }

    if (auto* pAxis = pCat->AddPanel(L"光照与3D轴")) {
        pAxis->Add(ib.MakeLarge(CMD_TOGGLE_LIGHT_ORB, L"灯光球 LightOrb", L"显示/拖拽 3D Phong 交互式灯光球调整光源方位角与仰角"));
        pAxis->Add(ib.MakeLarge(m11::CMD_CTX_AXIS_DLG, L"轴设置", L"配置 X/Y/Z 坐标轴比例与刻度"));
        pAxis->Add(ib.MakeSmall(m11::CMD_CTX_WIREFRAME, L"3D 网格", L"开关 3D 表面线框/网格线叠加"));
        pAxis->Add(ib.MakeSmall(CMD_CTX_FIT_CONTENT, L"自动调整内容", L"自动缩放伪彩图适配当前框架大小"));
        pAxis->Add(ib.MakeSmall(CMD_CTX_ORTHO_3D, L"正交投影", L"切换 3D 透视投影 / 工程正交投影"));
        pAxis->Add(ib.MakeSmall(CMD_CTX_3D_CUTAWAY, L"3D 剖切截面", L"开关 OpenGL 3D 实体剖切截面墙（按 Alt+左键拖拽切片位置）"));
        pAxis->Add(ib.MakeSmall(m11::CMD_CTX_ENHANCE_Z_DOWN, L"减弱 Z", L"减弱 Z 夸大并同步视图比例"));
        pAxis->Add(ib.MakeLargeSplit(CMD_3D_VIEW_ISO, L"3D 视角预设", L"一键切换标准等轴测 / 俯视 / 正视 / 侧视或重置 3D 视角与平移", {
            { CMD_3D_VIEW_ISO,   L"标准等轴测 (Isometric)", L"切换至标准 3D 等轴测视角" },
            { CMD_3D_VIEW_TOP,   L"俯视正交 (Top XY)",      L"沿 Z 轴垂直俯视 XY 平面" },
            { CMD_3D_VIEW_FRONT, L"正视截面 (Front XZ)",    L"正视 X-Z 剖面方向观察高度轮廓" },
            { CMD_3D_VIEW_SIDE,  L"侧视截面 (Side YZ)",     L"侧视 Y-Z 剖面方向观察表面起伏" },
            { CMD_3D_VIEW_RESET, L"重置 3D 视角与平移",     L"重置 3D 旋转视角、缩放与平移状态" }
        }));
    }

    if (auto* pView = pCat->AddPanel(L"导出与视图")) {
        pView->Add(ib.MakeLarge(m11::CMD_CTX_EXPORT_FRAME_PNG, L"导出为图像", L"将当前 2D 伪彩/3D 视图导出为 PNG"));
        pView->Add(ib.MakeSmall(CMD_3D_TRAJECTORY_EXPORT, L"3D 飞越动画 GIF", L"基于轨迹 .trj 导出循环 3D 旋转飞越动画 GIF89a"));
        pView->Add(ib.MakeLarge(m11::CMD_CTX_FULLSCREEN_TOGGLE, L"全屏模式", L"切换当前研究视图最大化全屏预览"));
        pView->Add(ib.MakeSmall(m11::CMD_CTX_HIDE_FRAME, L"隐藏框架", L"隐藏或还原当前选中的视图框架"));
        pView->Add(ib.MakeSmall(m11::CMD_CTX_PROPS_DLG, L"属性", L"打开当前视图属性设置对话框"));
        pView->Add(ib.MakeSmall(m11::CMD_PAGE_SAVE_SETUP, L"保存/应用设置", L"保存或复用当前伪色视图显示方案"));
    }

    ib.Finalize(darkTheme, registry);
    wndRibbon.ShowContextCategories(CTX_SURFACE_VIEW_ID, TRUE);
}

inline void ConfigureQuickAccessToolbar(CMFCRibbonBar& wndRibbon) {
    CList<UINT, UINT> lstQat;
    const UINT qatIds[] = {
        CMD_PORTABLE_FILE_BACKSTAGE, // 4001
        CMD_BENCHMARK_REPORT_LAYOUT, // 4032
        CMD_OPEN_PROJECT_M11,        // 4034
        CMD_SAVE_PROJECT_M11,        // 4033
        Cmd(m11::CMD_UNDO_OP),       // 4008
        Cmd(m11::CMD_REDO_OP),       // 4009
        Cmd(m11::CMD_EXPORT_PDF_PRINT), // 4024
        CMD_PRINT_NATIVE_DLG         // 4036
    };
    for (UINT id : qatIds) {
        lstQat.AddTail(id);
    }
    wndRibbon.SetQuickAccessToolbarOnTop(TRUE);
    wndRibbon.SetQuickAccessCommands(lstQat, FALSE);
}

struct ExpectedRibbonRule {
    UINT cmdId;
    const wchar_t* const* allowKeywords;
    std::size_t allowCount;
    const wchar_t* const* forbidKeywords;
    std::size_t forbidCount;
};

#define M11_AUDIT_KW(...) __VA_ARGS__

inline bool ContainsAnySubstr(const std::wstring& hay, const wchar_t* const* list, std::size_t count) {
    if (!list || count == 0) return true;
    for (std::size_t i = 0; i < count; ++i) {
        if (list[i] && list[i][0] && hay.find(list[i]) != std::wstring::npos) {
            return true;
        }
    }
    return false;
}

inline bool ContainsForbiddenSubstr(const std::wstring& hay, const wchar_t* const* list, std::size_t count) {
    if (!list || count == 0) return false;
    for (std::size_t i = 0; i < count; ++i) {
        if (list[i] && list[i][0] && hay.find(list[i]) != std::wstring::npos) {
            return true;
        }
    }
    return false;
}

inline bool CheckRibbonLabelSemantics(UINT cmdId, const std::wstring& label, std::string& outReason) {
    if (label.empty()) {
        outReason = "empty label";
        return false;
    }
    if (cmdId >= CMD_PORTABLE_RECENT_BASE && cmdId < CMD_PORTABLE_RECENT_BASE + 64u) {
        return true;
    }

    struct RuleEntry {
        UINT id;
        const wchar_t* allow[5];
        const wchar_t* forbid[3];
    };
    static constexpr RuleEntry kRules[] = {
        { 4001u, { L"Backstage", L"总览", L"主页", L"文件" }, { L"删除" } },
        { 4002u, { L"新建", L"空白" }, {} },
        { 4003u, { L"单视图", L"单页" }, {} },
        { 4004u, { L"双视图" }, {} },
        { 4005u, { L"四视图" }, {} },
        { 4006u, { L"打开" }, {} },
        { 4007u, { L"保存" }, {} },
        { 4008u, { L"撤销" }, {} },
        { 4009u, { L"重复", L"重做" }, {} },
        { 4010u, { L"剪切" }, {} },
        { 4011u, { L"复制" }, {} },
        { 4012u, { L"粘贴" }, {} },
        { 4013u, { L"全选" }, { L"删除" } },
        { 4014u, { L"删除" }, {} },
        { 4015u, { L"复制", L"副本" }, {} },
        { 4016u, { L"页面大小", L"页面设置" }, {} },
        { 4017u, { L"竖向" }, {} },
        { 4018u, { L"横向" }, {} },
        { 4019u, { L"保存", L"设置" }, {} },
        { 4020u, { L"锁定" }, {} },
        { 4021u, { L"背景" }, {} },
        { 4022u, { L"插入" }, {} },
        { 4023u, { L"删除" }, {} },
        { 4024u, { L"PDF", L"打印" }, {} },
        { 4025u, { L"RTF", L"TXT" }, {} },
        { 4026u, { L"PNG", L"图像" }, {} },
        { 4027u, { L"批量导出", L"CSV" }, {} },
        { 4028u, { L"退出", L"关闭" }, {} },
        { 4029u, { L"白", L"A4" }, {} },
        { 4030u, { L"灰" }, {} },
        { 4031u, { L"深色", L"画布" }, {} },
        { 4032u, { L"标杆", L"报告" }, {} },
        { 4033u, { L"保存工程", L".m11" }, {} },
        { 4034u, { L"打开工程", L".m11" }, {} },
        { 4035u, { L"模板", L"画廊" }, {} },
        { 4036u, { L"打印" }, {} },
        { 4037u, { L"HTML", L"网页" }, {} },
        { 4038u, { L"论文", L"单框", L"组图", L"Sub-Figures" }, {} },

        { 4100u, { L"文本框" }, { L"三维", L"3D" } },
        { 4101u, { L"文本" }, {} },
        { 4102u, { L"屏幕说明" }, {} },
        { 4103u, { L"气泡" }, {} },
        { 4104u, { L"彩色背景" }, {} },
        { 4105u, { L"图像" }, {} },
        { 4106u, { L"矩形" }, {} },
        { 4107u, { L"椭圆" }, {} },
        { 4108u, { L"箭头" }, {} },
        { 4109u, { L"线段" }, {} },
        { 4110u, { L"日期" }, {} },
        { 4111u, { L"页码" }, {} },
        { 4112u, { L"用户信息" }, {} },
        { 4113u, { L"标志" }, {} },
        { 4114u, { L"清除" }, {} },
        { 4115u, { L"页眉", L"页脚", L"机构" }, {} },

        { 4150u, { L"加载" }, {} },
        { 4151u, { L"多通道", L"高光谱" }, { L"保存研究" } },
        { 4152u, { L"保存" }, {} },
        { 4153u, { L"设备" }, {} },
        { 4154u, { L"替换" }, {} },
        { 4155u, { L"多次替换" }, {} },
        { 4156u, { L"命名" }, {} },
        { 4157u, { L"属性" }, {} },
        { 4158u, { L"删除" }, {} },
        { 4159u, { L"台阶" }, {} },
        { 4160u, { L"波纹" }, {} },
        { 4161u, { L"微柱" }, {} },

        { 4200u, { L"旋转", L"90" }, { L"调平", L"校平" } },
        { 4201u, { L"水平镜像" }, { L"形状" } },
        { 4202u, { L"垂直翻转" }, { L"异常" } },
        { 4203u, { L"反转", L"Z轴反转" }, { L"滤波" } },
        { 4204u, { L"Z 偏移", L"偏移" }, { L"重采样" } },
        { 4205u, { L"校平" }, { L"提取" } },
        { 4206u, { L"平面校平" }, { L"旋转" } },
        { 4207u, { L"逐行校平" }, {} },
        { 4208u, { L"形状" }, {} },
        { 4209u, { L"二次" }, {} },
        { 4210u, { L"重采样" }, {} },
        { 4211u, { L"NMP", L"填充" }, {} },
        { 4212u, { L"阈值" }, {} },
        { 4213u, { L"异常点" }, {} },
        { 4214u, { L"中值" }, { L"FFT" } },
        { 4215u, { L"高斯" }, { L"拼接" } },
        { 4216u, { L"尖端反褶积", L"反褶积" }, { L"减法" } },
        { 4217u, { L"ISO 滤波", L"滤波" }, {} },
        { 4218u, { L"粗糙度" }, {} },
        { 4219u, { L"波纹度" }, {} },
        { 4220u, { L"FFT" }, {} },
        { 4221u, { L"形态滤波" }, {} },
        { 4222u, { L"墨西哥帽" }, {} },
        { 4223u, { L"带通" }, {} },
        { 4224u, { L"水平剖面" }, {} },
        { 4225u, { L"自由剖面", L"对角剖面" }, {} },
        { 4226u, { L"子区域", L"区域" }, {} },
        { 4227u, { L"拼接" }, { L"平滑" } },
        { 4228u, { L"差分", L"差值" }, { L"倾斜" } },
        { 4229u, { L"数学" }, {} },
        { 4230u, { L"清除全部" }, {} },
        { 4231u, { L"掩膜", L"抠除" }, {} },
        { 4232u, { L"逆时针", L"旋转" }, {} },
        { 4233u, { L"空间核", L"卷积" }, {} },

        { 4300u, { L"伪色" }, {} },
        { 4301u, { L"3D" }, {} },
        { 4302u, { L"共定位" }, { L"4287" } },
        { 4303u, { L"参数表" }, {} },
        { 4304u, { L"手动测量" }, {} },
        { 4305u, { L"台阶高度" }, {} },
        { 4306u, { L"紧致台阶" }, {} },
        { 4307u, { L"宽窗口台阶" }, {} },
        { 4308u, { L"粒子" }, {} },
        { 4309u, { L"孔隙" }, {} },
        { 4310u, { L"标度" }, {} },
        { 4311u, { L"坡度" }, {} },
        { 4312u, { L"PSD" }, {} },
        { 4313u, { L"各向同性" }, {} },
        { 4314u, { L"Abbott" }, {} },
        { 4315u, { L"体积" }, {} },
        { 4316u, { L"身份证" }, {} },
        { 4317u, { L"摘要" }, {} },
        { 4318u, { L"双卡尺" }, {} },
        { 4319u, { L"四卡尺" }, {} },
        { 4320u, { L"圆弧" }, {} },
        { 4321u, { L"清除卡尺" }, {} },
        { 4322u, { L"自相关", L"ACF" }, {} },
        { 4323u, { L"瀑布流", L"多剖面" }, {} },
        { 4324u, { L"导程", L"扭曲" }, {} },
        { 4325u, { L"Motif", L"沟纹", L"12085" }, {} },
        { 4326u, { L"钉入", L"批注", L"卡尺" }, {} },
        { 4327u, { L"临界尺寸", L"沟槽", L"CD" }, {} },
        { 4328u, { L"CAD", L"网格比对" }, {} },
        { 4329u, { L"SEM", L"三维重建" }, {} },
        { 4330u, { L"SEM", L"伪彩上色", L"上色" }, {} },
        { 4331u, { L"AFM", L"力曲线" }, {} },
        { 4332u, { L"纤维", L"取向" }, {} },
        { 4333u, { L"厚度" }, {} },
        { 4334u, { L"力阵列" }, {} },
        { 4335u, { L"层析成像", L"立方体" }, {} },

        { 4400u, { L"添加变量" }, {} },
        { 4401u, { L"计算器" }, {} },
        { 4402u, { L"统计摘要" }, {} },
        { 4403u, { L"分布图", L"直方图" }, {} },
        { 4404u, { L"公差管理器" }, {} },
        { 4405u, { L"公差限制" }, {} },
        { 4406u, { L"结果表", L"全部" }, {} },
        { 4407u, { L"ISO 25178", L"3D" }, {} },
        { 4408u, { L"ISO 4287", L"2D" }, {} },
        { 4409u, { L"空间" }, {} },
        { 4410u, { L"CSV" }, { L"首选项" } },
        { 4411u, { L"TXT" }, { L"属性" } },

        { 4450u, { L"SmartFlow" }, {} },
        { 4451u, { L"基础纹理" }, {} },
        { 4452u, { L"ISO 粗糙度" }, {} },
        { 4453u, { L"SmartFlow", L"剖面台阶" }, {} },
        { 4454u, { L"修复" }, {} },
        { 4455u, { L"小波" }, {} },
        { 4456u, { L"模板" }, {} },
        { 4457u, { L"统计文档" }, {} },
        { 4458u, { L"设置" }, {} },
        { 4459u, { L"SmartFlow", L"管理器" }, {} },

        { 4500u, { L"页面浏览器" }, {} },
        { 4501u, { L"收藏夹" }, {} },
        { 4502u, { L"状态栏" }, {} },
        { 4503u, { L"结果管理器" }, {} },
        { 4504u, { L"磁栅" }, {} },
        { 4505u, { L"点" }, {} },
        { 4506u, { L"网格" }, {} },
        { 4507u, { L"边距" }, {} },
        { 4508u, { L"非打印" }, {} },
        { 4509u, { L"缩放" }, {} },
        { 4510u, { L"100%" }, {} },
        { 4511u, { L"整个页面", L"自动调整" }, {} },
        { 4512u, { L"页面宽度" }, {} },
        { 4513u, { L"放大" }, {} },
        { 4514u, { L"缩小" }, {} },
        { 4515u, { L"主题" }, {} },
        { 4516u, { L"连续显示" }, {} },
        { 4517u, { L"逐页" }, {} },
        { 4518u, { L"屏幕", L"框架" }, {} },

        { 4550u, { L"主页" }, {} },
        { 4551u, { L"5个字" }, {} },
        { 4552u, { L"教程" }, {} },
        { 4553u, { L"示例" }, {} },
        { 4554u, { L"参考指南" }, {} },
        { 4555u, { L"支持中心" }, {} },
        { 4556u, { L"许可证" }, {} },
        { 4557u, { L"选择产品" }, {} },
        { 4558u, { L"计算引擎" }, {} },
        { 4559u, { L"关于" }, {} },
        { 4560u, { L"中文", L"English" }, {} },

        { 4600u, { L"预处理" }, {} },
        { 4601u, { L"提取" }, {} },
        { 4602u, { L"框架轮廓" }, {} },
        { 4603u, { L"框架填充" }, {} },
        { 4604u, { L"标题" }, {} },
        { 4605u, { L"光标" }, {} },
        { 4606u, { L"调色板" }, {} },
        { 4607u, { L"Rainbow" }, { L"方位角" } },
        { 4608u, { L"Viridis" }, { L"仰角" } },
        { 4609u, { L"Copper" }, { L"遮蔽" } },
        { 4610u, { L"Grayscale" }, { L"色标范围" } },
        { 4611u, { L"反转颜色" }, {} },
        { 4612u, { L"颜色标度" }, { L"对数" } },
        { 4613u, { L"增强 Z" }, {} },
        { 4614u, { L"减弱 Z" }, {} },
        { 4615u, { L"轴设置", L"调整轴" }, {} },
        { 4616u, { L"3D 网格" }, { L"图例" } },
        { 4617u, { L"导出为图像" }, { L"零点" } },
        { 4618u, { L"全屏模式" }, { L"峰谷" } },
        { 4619u, { L"隐藏框架" }, { L"掩膜" } },
        { 4620u, { L"属性" }, { L"预览" } },
        { 4621u, { L"LightOrb", L"灯光球" }, {} },
        { 4622u, { L"色标", L"优化", L"鲁棒" }, {} },
        { 4627u, { L"3D", L"GIF", L"飞越" }, {} },
        { 4628u, { L"自动调整", L"适配" }, {} },
        { 4629u, { L"正交投影", L"正交" }, {} },
        { 4630u, { L"AFM Gold", L"金棕" }, {} },
        { 4631u, { L"Thermal Iron", L"Iron", L"热铁" }, {} },
        { 4632u, { L"Turbo", L"光谱" }, {} },
        { 4633u, { L"Cool-Warm", L"蓝白红" }, {} },
        { 4634u, { L"等高线", L"Contour" }, {} },
        { 4635u, { L"3D 视角", L"等轴测", L"Isometric" }, {} },
        { 4636u, { L"俯视", L"Top XY" }, {} },
        { 4637u, { L"正视", L"Front XZ" }, {} },
        { 4638u, { L"侧视", L"Side YZ" }, {} },
        { 4639u, { L"重置 3D", L"Reset 3D" }, {} },
        { 4640u, { L"参考剖面", L"Ref Profile" }, {} },
        { 4641u, { L"正交双截面", L"X-Y Marginal" }, {} },
        { 4642u, { L"多框对齐", L"Align", L"左对齐" }, {} },
        { 4643u, { L"顶对齐", L"Align Top" }, {} },
        { 4644u, { L"等宽等高", L"Match Size" }, {} },
        { 4645u, { L"均匀分布", L"Distribute" }, {} },
        { 4646u, { L"放大镜", L"Loupe" }, {} },
        { 4647u, { L"3D 剖切", L"剖切截面", L"3D Cutaway" }, {} },
        { 4648u, { L"纳米单位", L"nm", L"Nanometer" }, {} },
        { 4649u, { L"微区", L"ROI", L"统计框" }, {} },
        { 4650u, { L"提取微区", L"Extract ROI" }, {} },
        { 4651u, { L"沉浸", L"F11", L"Immersive" }, {} },
        { 4654u, { L"替换立方体", L"Replace Cube" }, {} },
        { 4655u, { L"重命名元素", L"Rename Elements" }, {} },
        { 4656u, { L"删除", L"Delete" }, {} },
        { 4657u, { L"导出此案例材料", L"Export Studiable" }, {} }
    };

    for (const auto& rule : kRules) {
        if (rule.id != cmdId) continue;
        std::size_t allowN = 0;
        while (allowN < 5 && rule.allow[allowN]) ++allowN;
        std::size_t forbidN = 0;
        while (forbidN < 3 && rule.forbid[forbidN]) ++forbidN;

        if (!ContainsAnySubstr(label, rule.allow, allowN)) {
            outReason = "expected keyword missing";
            return false;
        }
        if (ContainsForbiddenSubstr(label, rule.forbid, forbidN)) {
            outReason = "forbidden mismatched keyword";
            return false;
        }
        return true;
    }

    outReason = "unlisted command ID";
    return false;
}

} // namespace detail

inline void SetPortableContextTabVisible(CMFCRibbonBar& wndRibbon, bool visible) {
    wndRibbon.ShowContextCategories(CTX_SURFACE_VIEW_ID, visible ? TRUE : FALSE);
    wndRibbon.RecalcLayout();
    wndRibbon.RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
}

inline void RebuildPortableRibbonIcons(CMFCRibbonBar& wndRibbon, bool darkTheme, int dpi = 0) {
    HWND hwnd = wndRibbon.GetSafeHwnd();
    if (!hwnd) return;
    int useDpi = dpi;
    if (useDpi <= 0) {
        if (auto* pPortable = dynamic_cast<CM11PortableRibbonBar*>(&wndRibbon)) {
            useDpi = pPortable->GetRibbonDpi();
        } else {
            useDpi = GetWindowRibbonDpi(hwnd);
        }
    }
    useDpi = ClampRibbonDpi(useDpi);
    const int smallSz = CalcRibbonSmallIconSize(useDpi);
    const int largeSz = CalcRibbonLargeIconSize(useDpi);
    auto& regMap = detail::RibbonStripRegistry();
    auto it = regMap.find(hwnd);
    if (it != regMap.end()) {
        for (const auto& spec : it->second) {
            if (!spec.category) continue;
            if (!spec.smallCmds.empty()) {
                BuildPortableCategoryStrip(spec.smallCmds, smallSz, darkTheme, spec.category->GetSmallImages());
            }
            if (!spec.largeCmds.empty()) {
                BuildPortableCategoryStrip(spec.largeCmds, largeSz, darkTheme, spec.category->GetLargeImages());
            }
        }
    }
}

inline void SetPortableRibbonDpi(CMFCRibbonBar& wndRibbon, int dpi, bool darkTheme) {
    const int useDpi = ClampRibbonDpi(dpi);
    ApplyPortableRibbonDpiMetrics(useDpi);
    auto* pPortable = dynamic_cast<CM11PortableRibbonBar*>(&wndRibbon);
    if (pPortable) {
        pPortable->SetRibbonDpi(useDpi);
        pPortable->UpdateMainButtonSizeForDpi(useDpi);
    }
    RebuildPortableRibbonIcons(wndRibbon, darkTheme, useDpi);
    CList<UINT, UINT> lstQat;
    wndRibbon.GetQuickAccessCommands(lstQat);
    if (!lstQat.IsEmpty()) {
        wndRibbon.SetQuickAccessCommands(lstQat, FALSE);
    }
    wndRibbon.ForceRecalcLayout();
    if (CWnd* pOwner = wndRibbon.GetParentFrame()) {
        if (auto* pFrame = DYNAMIC_DOWNCAST(CFrameWnd, pOwner)) {
            pFrame->RecalcLayout(FALSE);
        }
    }
    if (pPortable) {
        pPortable->LayoutOwnerDrawCaptionButtons();
    }
    if (wndRibbon.GetSafeHwnd()) {
        wndRibbon.RedrawWindow(nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    }
    if (CWnd* pOwner = wndRibbon.GetParentFrame(); pOwner && pOwner->GetSafeHwnd()) {
        pOwner->RedrawWindow(nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    }
}

inline void SetPortableRibbonDarkTheme(CMFCRibbonBar& wndRibbon, bool darkTheme) {
    CWnd* pOwner = wndRibbon.GetParentFrame();
    if (!pOwner) pOwner = wndRibbon.GetParent();
    ApplyPortableVisualStyle(darkTheme, pOwner);
    RebuildPortableRibbonIcons(wndRibbon, darkTheme);
    CList<UINT, UINT> lstQat;
    wndRibbon.GetQuickAccessCommands(lstQat);
    if (!lstQat.IsEmpty()) {
        wndRibbon.SetQuickAccessCommands(lstQat, FALSE);
    }
    wndRibbon.RecalcLayout();
    wndRibbon.RedrawWindow(nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    if (pOwner && pOwner->GetSafeHwnd()) {
        pOwner->RedrawWindow(nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    }
}

namespace detail {

struct RibbonElemTextBackup {
    std::wstring text;
    std::wstring tooltip;
    std::wstring desc;
};

struct RibbonZhBackup {
    std::unordered_map<const CMFCRibbonCategory*, std::wstring> cats;
    std::unordered_map<const CMFCRibbonPanel*, std::wstring> panels;
    std::unordered_map<const CMFCRibbonBaseElement*, RibbonElemTextBackup> elems;
    std::wstring ctxCaption;
    bool hasCtxCaption = false;
};

inline std::unordered_map<HWND, RibbonZhBackup>& RibbonZhBackups() {
    static std::unordered_map<HWND, RibbonZhBackup> s_map;
    return s_map;
}

class CRibbonPanelNameAccessor : public CMFCRibbonPanel {
public:
    static void SetPanelName(CMFCRibbonPanel* pPanel, const wchar_t* name) {
        if (pPanel && name && name[0]) {
            static_cast<CRibbonPanelNameAccessor*>(pPanel)->m_strName = name;
        }
    }
};

class CRibbonBarContextAccessor : public CMFCRibbonBar {
public:
    static CMFCRibbonContextCaption* FindCtxCaption(CMFCRibbonBar& bar, UINT uiID) {
        return static_cast<CRibbonBarContextAccessor&>(bar).FindContextCaption(uiID);
    }
};

inline void TranslateRibbonElemRecursive(
    CMFCRibbonBaseElement* elem,
    bool english,
    RibbonZhBackup& backup)
{
    if (!elem) return;
    if (backup.elems.find(elem) == backup.elems.end()) {
        RibbonElemTextBackup b;
        b.text = elem->GetText() ? elem->GetText() : L"";
        b.tooltip = elem->GetToolTipText() ? elem->GetToolTipText() : L"";
        b.desc = elem->GetDescription() ? elem->GetDescription() : L"";
        backup.elems.emplace(elem, std::move(b));
    }
    const auto it = backup.elems.find(elem);
    const UINT id = elem->GetID();
    if (english) {
        if (elem->IsKindOf(RUNTIME_CLASS(CMFCRibbonLabel))) {
            elem->SetText(L"Recent Surface Samples (Click to Load)");
        } else if (id >= 4000u && id < CMD_PORTABLE_RECENT_BASE) {
            if (const wchar_t* en = m11::i18n::RibbonCmdEn(id)) {
                elem->SetText(en);
                elem->SetToolTipText(en);
            }
        } else if (elem->IsKindOf(RUNTIME_CLASS(CMFCRibbonApplicationButton))) {
            if (const wchar_t* en = m11::i18n::RibbonCmdEn(4000u)) {
                elem->SetText(en);
                elem->SetToolTipText(en);
            }
        }
    } else if (it != backup.elems.end()) {
        elem->SetText(it->second.text.c_str());
        elem->SetToolTipText(it->second.tooltip.c_str());
        elem->SetDescription(it->second.desc.c_str());
    }

    if (auto* btn = DYNAMIC_DOWNCAST(CMFCRibbonButton, elem)) {
        const auto& subs = btn->GetSubItems();
        for (INT_PTR s = 0; s < subs.GetSize(); ++s) {
            TranslateRibbonElemRecursive(subs[s], english, backup);
        }
    }
}

} // namespace detail

inline void ApplyPortableRibbonLanguage(CMFCRibbonBar& wndRibbon, bool english) {
    HWND hwnd = wndRibbon.GetSafeHwnd();
    if (!hwnd) return;
    auto& backup = detail::RibbonZhBackups()[hwnd];

    if (CMFCRibbonApplicationButton* pApp = wndRibbon.GetApplicationButton()) {
        detail::TranslateRibbonElemRecursive(pApp, english, backup);
    }

    if (CMFCRibbonContextCaption* pCtxCap = detail::CRibbonBarContextAccessor::FindCtxCaption(wndRibbon, CTX_SURFACE_VIEW_ID)) {
        if (!backup.hasCtxCaption) {
            backup.ctxCaption = pCtxCap->GetText() ? pCtxCap->GetText() : L"";
            backup.hasCtxCaption = true;
        }
        if (english) {
            const wchar_t* en = m11::i18n::RibbonCategoryEn(9);
            if (en && en[0]) pCtxCap->SetText(en);
        } else if (!backup.ctxCaption.empty()) {
            pCtxCap->SetText(backup.ctxCaption.c_str());
        }
    }

    if (CMFCRibbonCategory* pMain = wndRibbon.GetMainCategory()) {
        CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> arMain;
        pMain->GetElements(arMain);
        for (INT_PTR i = 0; i < arMain.GetSize(); ++i) {
            detail::TranslateRibbonElemRecursive(arMain[i], english, backup);
        }
    }

    const int catCount = wndRibbon.GetCategoryCount();
    for (int c = 0; c < catCount; ++c) {
        CMFCRibbonCategory* pCat = wndRibbon.GetCategory(c);
        if (!pCat) continue;
        if (backup.cats.find(pCat) == backup.cats.end()) {
            backup.cats.emplace(pCat, pCat->GetName() ? pCat->GetName() : L"");
        }
        if (english) {
            const int dictIdx = (pCat->GetContextID() == CTX_SURFACE_VIEW_ID) ? 9 : c;
            const wchar_t* enCat = (pCat->GetContextID() == CTX_SURFACE_VIEW_ID)
                ? L"  Pseudo-color & 3D View  "
                : m11::i18n::RibbonCategoryEn(dictIdx);
            if (enCat && enCat[0]) {
                pCat->SetName(enCat);
            }
        } else {
            const auto itCat = backup.cats.find(pCat);
            if (itCat != backup.cats.end() && !itCat->second.empty()) {
                pCat->SetName(itCat->second.c_str());
            }
        }

        const int panelCount = pCat->GetPanelCount();
        for (int p = 0; p < panelCount; ++p) {
            CMFCRibbonPanel* pPanel = pCat->GetPanel(p);
            if (!pPanel) continue;
            if (backup.panels.find(pPanel) == backup.panels.end()) {
                backup.panels.emplace(pPanel, pPanel->GetName() ? pPanel->GetName() : L"");
            }
            if (english) {
                const auto itPan = backup.panels.find(pPanel);
                if (itPan != backup.panels.end()) {
                    if (const wchar_t* enPan = m11::i18n::RibbonPanelEn(itPan->second)) {
                        detail::CRibbonPanelNameAccessor::SetPanelName(pPanel, enPan);
                    }
                }
            } else {
                const auto itPan = backup.panels.find(pPanel);
                if (itPan != backup.panels.end() && !itPan->second.empty()) {
                    detail::CRibbonPanelNameAccessor::SetPanelName(pPanel, itPan->second.c_str());
                }
            }
        }

        CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> arElems;
        pCat->GetElements(arElems);
        for (INT_PTR e = 0; e < arElems.GetSize(); ++e) {
            detail::TranslateRibbonElemRecursive(arElems[e], english, backup);
        }
    }

    CList<UINT, UINT> lstQat;
    wndRibbon.GetQuickAccessCommands(lstQat);
    if (!lstQat.IsEmpty()) {
        wndRibbon.SetQuickAccessCommands(lstQat, FALSE);
    }

    wndRibbon.ForceRecalcLayout();
    if (auto* pPortableBar = dynamic_cast<CM11PortableRibbonBar*>(&wndRibbon)) {
        pPortableBar->LayoutOwnerDrawCaptionButtons();
    }
    wndRibbon.RedrawWindow(nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    if (CWnd* pOwner = wndRibbon.GetParentFrame()) {
        pOwner->RedrawWindow(nullptr, nullptr, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
    }
}

inline bool BuildPortableRibbonBar(
    CFrameWndEx* pFrame,
    CMFCRibbonBar& wndRibbon,
    bool darkTheme,
    const std::vector<std::wstring>& sampleNames = {},
    int overrideDpi = 0)
{
    if (!pFrame || !pFrame->GetSafeHwnd()) return false;

    const int useDpi = (overrideDpi > 0)
        ? ClampRibbonDpi(overrideDpi)
        : GetWindowRibbonDpi(pFrame->GetSafeHwnd());

    ApplyPortableRibbonDpiMetrics(useDpi);
    ApplyPortableVisualStyle(darkTheme, pFrame);

    if (!wndRibbon.GetSafeHwnd()) {
        if (!wndRibbon.Create(pFrame)) {
            return false;
        }
    }
    if (auto* pPortable = dynamic_cast<CM11PortableRibbonBar*>(&wndRibbon)) {
        pPortable->SetRibbonDpi(useDpi);
    }
    wndRibbon.RemoveAllCategories();
    detail::RibbonZhBackups().erase(wndRibbon.GetSafeHwnd());
    wndRibbon.EnableToolTips(TRUE, TRUE);
    wndRibbon.EnableKeyTips(TRUE);

    std::vector<PortableCategoryStripSpec> registry;
    detail::BuildMainFileMenu(wndRibbon, darkTheme, sampleNames, registry);
    detail::BuildTab0Document(wndRibbon, darkTheme, registry);
    detail::BuildTab1Illustrations(wndRibbon, darkTheme, registry);
    detail::BuildTab2Studies(wndRibbon, darkTheme, registry);
    CMFCRibbonCategory* pOpCat = detail::BuildTab3Operators(wndRibbon, darkTheme, registry);
    detail::BuildTab4StudiesAnalyze(wndRibbon, darkTheme, registry);
    detail::BuildTab5Results(wndRibbon, darkTheme, registry);
    detail::BuildTab6Automation(wndRibbon, darkTheme, registry);
    detail::BuildTab7View(wndRibbon, darkTheme, registry);
    detail::BuildTab8Help(wndRibbon, darkTheme, registry);
    detail::BuildTab9ContextualSurfaceView(wndRibbon, darkTheme, registry);

    detail::RibbonStripRegistry()[wndRibbon.GetSafeHwnd()] = std::move(registry);
    detail::ConfigureQuickAccessToolbar(wndRibbon);

    // Default active tab: "运算符" (matches MountainsLab 11 workspace).
    if (pOpCat) {
        wndRibbon.SetActiveCategory(pOpCat, FALSE);
    }

    wndRibbon.ForceRecalcLayout();
    pFrame->RecalcLayout(FALSE);
    return true;
}

inline RibbonAuditReport AuditPortableRibbonBar(
    CMFCRibbonBar& wndRibbon,
    std::size_t recentSampleCount,
    bool (*fnIsHandled)(UINT, std::size_t))
{
    RibbonAuditReport report;
    std::ostringstream oss;

    auto auditElement = [&](CMFCRibbonBaseElement* elem, const char* scope, auto& self) -> void {
        if (!elem) return;
        if (elem->IsKindOf(RUNTIME_CLASS(CMFCRibbonDefaultPanelButton)) ||
            elem->IsKindOf(RUNTIME_CLASS(CMFCRibbonSeparator)) ||
            elem->IsKindOf(RUNTIME_CLASS(CMFCRibbonLabel)) ||
            elem->IsKindOf(RUNTIME_CLASS(CMFCRibbonLaunchButton)) ||
            elem->IsKindOf(RUNTIME_CLASS(CMFCRibbonApplicationButton))) {
            return;
        }
        const UINT id = elem->GetID();
        if (id >= AFX_ID_PREVIEW_CLOSE && id <= AFX_ID_PREVIEW_ZOOMOUT) {
            return;
        }
        if (id > 0u) {
            ++report.checked_buttons;
            if (fnIsHandled && !fnIsHandled(id, recentSampleCount)) {
                ++report.unhandled;
                oss << "[unhandled " << scope << " id=" << id << "] ";
            }
            const wchar_t* rawText = elem->GetText();
            const std::wstring label = rawText ? rawText : L"";
            std::string reason;
            if (!detail::CheckRibbonLabelSemantics(id, label, reason)) {
                ++report.mismatches;
                oss << "[mismatch " << scope << " id=" << id
                    << " cls=" << (elem->GetRuntimeClass() ? elem->GetRuntimeClass()->m_lpszClassName : "?")
                    << ": " << reason << "] ";
            }
        }
        if (auto* btn = DYNAMIC_DOWNCAST(CMFCRibbonButton, elem)) {
            const auto& subs = btn->GetSubItems();
            for (INT_PTR s = 0; s < subs.GetSize(); ++s) {
                self(subs[s], "subitem", self);
            }
        }
    };

    auto auditCategory = [&](CMFCRibbonCategory* pCat, const char* scope) {
        if (!pCat) return;
        CArray<CMFCRibbonBaseElement*, CMFCRibbonBaseElement*> arElems;
        pCat->GetElements(arElems);
        for (INT_PTR e = 0; e < arElems.GetSize(); ++e) {
            auditElement(arElems[e], scope, auditElement);
        }
    };

    if (CMFCRibbonCategory* pMain = wndRibbon.GetMainCategory()) {
        auditCategory(pMain, "main");
    }

    CList<UINT, UINT> lstQat;
    wndRibbon.GetQuickAccessCommands(lstQat);
    for (POSITION pos = lstQat.GetHeadPosition(); pos != nullptr;) {
        const UINT qatId = lstQat.GetNext(pos);
        if (qatId == 0u) continue;
        ++report.checked_buttons;
        if (fnIsHandled && !fnIsHandled(qatId, recentSampleCount)) {
            ++report.unhandled;
            oss << "[unhandled qat id=" << qatId << "] ";
        }
        if (CMFCRibbonBaseElement* pFound = wndRibbon.FindByID(qatId, FALSE, TRUE)) {
            const wchar_t* rawText = pFound->GetText();
            std::string reason;
            if (!detail::CheckRibbonLabelSemantics(qatId, rawText ? rawText : L"", reason)) {
                ++report.mismatches;
                oss << "[mismatch qat id=" << qatId << ": " << reason << "] ";
            }
        } else {
            ++report.mismatches;
            oss << "[missing qat target id=" << qatId << "] ";
        }
    }

    const int catCount = wndRibbon.GetCategoryCount();
    int ctxTabWidth = 0;
    for (int i = 0; i < catCount; ++i) {
        CMFCRibbonCategory* pCat = wndRibbon.GetCategory(i);
        if (!pCat) continue;
        auditCategory(pCat, "category");
        if (pCat->GetContextID() == CTX_SURFACE_VIEW_ID) {
            if (CMFCRibbonTab* pTab = pCat->GetTab()) {
                ctxTabWidth += pTab->GetRect().Width();
            }
        }
    }

    if (ctxTabWidth > 0) {
        detail::EnsurePortableGdiplus();
        HDC hdc = ::GetDC(wndRibbon.GetSafeHwnd());
        Gdiplus::Graphics g(hdc);
        LOGFONTW lf{};
        if (CFont* pSysFont = &GetGlobalData()->fontRegular) {
            pSysFont->GetLogFont(&lf);
        }
        const int dcDpi = hdc ? ::GetDeviceCaps(hdc, LOGPIXELSX) : 96;
        const Gdiplus::REAL pxSize = (lf.lfHeight != 0)
            ? static_cast<Gdiplus::REAL>(lf.lfHeight < 0 ? -lf.lfHeight : lf.lfHeight)
            : static_cast<Gdiplus::REAL>(::MulDiv(10, ClampRibbonDpi(dcDpi), 72));
        const wchar_t* face = (lf.lfFaceName[0] != L'\0') ? lf.lfFaceName : L"Microsoft YaHei UI";
        Gdiplus::Font font(face, pxSize > 8.0f ? pxSize : 12.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
        Gdiplus::RectF bounds;
        const wchar_t* ctxTitle = L"表面视图";
        g.MeasureString(ctxTitle, 4, &font, Gdiplus::PointF(0.0f, 0.0f), &fmt, &bounds);
        ::ReleaseDC(wndRibbon.GetSafeHwnd(), hdc);

        const int needed = static_cast<int>(std::ceil(bounds.Width)) + 8;
        report.context_caption_unclipped = (ctxTabWidth >= needed);
        if (!report.context_caption_unclipped) {
            oss << "[ctx_clipped width=" << ctxTabWidth << " needed=" << needed << "] ";
        }
    } else {
        oss << "[ctx_tab_width=0] ";
    }

    report.ok = (report.checked_buttons > 0)
             && (report.mismatches == 0)
             && (report.unhandled == 0)
             && report.context_caption_unclipped;
    oss << "checked=" << report.checked_buttons
        << " mismatches=" << report.mismatches
        << " unhandled=" << report.unhandled
        << " ctx_w=" << ctxTabWidth;
    report.detail = oss.str();
    return report;
}

} // namespace m11::portable_ui
