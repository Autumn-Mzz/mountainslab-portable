#include "StdAfx.h"
#include "PortableMainFrm.h"
#include "PortableApp.h"
#include "core/m11_pdf_exporter.hpp"
#include "core/m11_batch_stats.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <fstream>
#include <limits>

namespace {

std::wstring utf8_to_wide_local(const std::string& u8)
{
    if (u8.empty()) return L"";
    const int n = ::MultiByteToWideChar(CP_UTF8, 0, u8.data(), static_cast<int>(u8.size()), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring out(static_cast<size_t>(n), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, u8.data(), static_cast<int>(u8.size()), &out[0], n);
    return out;
}

bool ends_with_ext_ci(const std::wstring& path, const wchar_t* ext)
{
    if (!ext || !*ext) return false;
    const size_t elen = std::wcslen(ext);
    return path.size() >= elen && _wcsicmp(path.c_str() + path.size() - elen, ext) == 0;
}

bool ends_with_m11_ext(const std::wstring& path)
{
    return ends_with_ext_ci(path, L".m11");
}

bool ends_with_m11cube_ext(const std::wstring& path)
{
    return ends_with_ext_ci(path, L".m11cube");
}

bool ends_with_m11tpl_ext(const std::wstring& path)
{
    return ends_with_ext_ci(path, L".m11tpl");
}

std::wstring lower_ext_of(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    const size_t dot = path.find_last_of(L'.');
    if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash))
        return L"";
    std::wstring ext = path.substr(dot);
    for (wchar_t& ch : ext) ch = static_cast<wchar_t>(std::towlower(ch));
    return ext;
}

struct ScopedExportFlag
{
    m11::CanvasViewState& vs;
    bool prev = false;
    explicit ScopedExportFlag(m11::CanvasViewState& s) noexcept : vs(s), prev(s.for_export) { vs.for_export = true; }
    ~ScopedExportFlag() noexcept { vs.for_export = prev; }
    ScopedExportFlag(const ScopedExportFlag&) = delete;
    ScopedExportFlag& operator=(const ScopedExportFlag&) = delete;
};

void append_watershed_export_rows(std::vector<m11::ExportParamRow>& rows, const mt::MetrologyResults& res)
{
    const auto& ws = res.watershed_study;
    if (!ws.valid) return;
    for (auto& r : rows)
    {
        if (r.symbol == L"Spd")
        {
            r.symbol = L"Spd_loc";
            r.name_zh = L"局部峰密度 (8-邻域)";
        }
    }
    const double spdMm2 = (ws.spd_per_mm2 > 0.0) ? ws.spd_per_mm2 : (ws.spd * 1e6);
    struct WsRowSpec { const wchar_t* sym; const wchar_t* name; double val; const wchar_t* unit; };
    const WsRowSpec specs[9] = {
        { L"Spd",  L"峰密度 (分水岭)",         spdMm2, L"1/mm\x00B2" },
        { L"Spc",  L"平均峰曲率 (分水岭)",     ws.spc,  L"1/mm" },
        { L"S10z", L"十点高度 (分水岭)",       ws.s10z, L"\x00B5m" },
        { L"S5p",  L"五峰平均高度 (分水岭)",   ws.s5p,  L"\x00B5m" },
        { L"S5v",  L"五谷平均深度 (分水岭)",   ws.s5v,  L"\x00B5m" },
        { L"Sda",  L"闭合山丘平均面积",        ws.sda,  L"\x00B5m\x00B2" },
        { L"Sha",  L"闭合洼地平均面积",        ws.sha,  L"\x00B5m\x00B2" },
        { L"Sdv",  L"闭合山丘平均体积",        ws.sdv,  L"\x00B5m\x00B3" },
        { L"Shv",  L"闭合洼地平均体积",        ws.shv,  L"\x00B5m\x00B3" }
    };
    for (const auto& sp : specs)
    {
        m11::ExportParamRow r;
        r.symbol = sp.sym;
        r.name_zh = sp.name;
        r.val_str = m11::fmt_num(sp.val);
        r.unit = sp.unit;
        r.std_tag = L"ISO 25178-2";
        r.category = 2;
        rows.push_back(std::move(r));
    }
}

std::wstring ResolvePageSetupIniPath(const std::wstring& exeDir)
{
    if (exeDir.empty()) return L"portable_page_setup.ini";
    return exeDir + L"\\portable_page_setup.ini";
}

std::wstring format_ready_status_text(bool docLocked, const std::wstring& statusTip)
{
    if (m11::i18n::IsEnglish())
    {
        std::wstring tip = m11::i18n::TranslateStatusTip(statusTip);
        if (tip.empty() || tip == L"Ready")
        {
            return docLocked ? L"[Locked] Ready" : L"Ready";
        }
        if (tip.rfind(L"Ready | ", 0) == 0)
        {
            tip = tip.substr(8);
        }
        const std::wstring prefix = docLocked ? L"[Locked] Ready | " : L"Ready | ";
        return prefix + tip;
    }
    const std::wstring prefix = docLocked ? L"[锁定] ML11 | " : L"ML11 | ";
    return prefix + statusTip;
}

std::wstring format_page_info_text(const m11::CanvasViewState& vs)
{
    const int cur = vs.current_page + 1;
    const int total = (std::max)(1, static_cast<int>(vs.pages.size()));
    wchar_t buf[64]{};
    std::swprintf(buf, 64, m11::i18n::IsEnglish() ? L"Page %d/%d" : L"页面 %d/%d", cur, total);
    return buf;
}

void apply_level_dlg_to_op(const m11::ui::LevelDlgParams& lp, mt::OpRecord& op, bool formModeOnly = false)
{
    op.aux_nx = 0;
    op.aux_ny = 0;
    op.aux_z_um.clear();
    if (formModeOnly && (lp.mode == 0 || lp.mode == 1))
    {
        op.op_id = "level_plane";
        op.label = L"1阶平面去形状";
        op.p1 = 0.0;
        op.p2 = 0.0;
        op.flag1 = false;
        return;
    }
    if (lp.mode == 1)
    {
        op.op_id = "level_row";
        op.label = L"逐行校平 (LSLI)";
        op.p1 = 0.0; op.p2 = 0.0; op.flag1 = false;
    }
    else if (lp.mode == 2)
    {
        op.op_id = "form_poly2";
        op.label = formModeOnly ? L"2阶多项式去形状" : L"二次多项式去形状";
        op.p1 = 0.0; op.p2 = 0.0; op.flag1 = false;
    }
    else if (lp.mode == 3)
    {
        op.op_id = "form_poly3";
        op.label = formModeOnly ? L"3阶多项式去形状" : L"三次多项式去形状";
        op.p1 = 0.0; op.p2 = 0.0; op.flag1 = false;
    }
    else if (lp.mode == 4)
    {
        if (formModeOnly)
        {
            op.op_id = "form_sphere";
            op.label = L"球面拟合去形状 (Sphere)";
        }
        else
        {
            op.op_id = "level_mean";
            op.label = L"减去均值";
        }
        op.p1 = 0.0; op.p2 = 0.0; op.flag1 = false;
    }
    else if (lp.mode == 5)
    {
        if (formModeOnly)
        {
            op.op_id = "form_cylinder";
            op.label = L"圆柱拟合去形状 (Cylinder)";
            op.p1 = 0.0; op.p2 = 0.0; op.flag1 = false;
        }
        else
        {
            op.op_id = "level_mzpl";
            op.label = L"最小区域平面校平 (MZPL)";
            op.p1 = 1.0;
            op.p2 = static_cast<double>(lp.roi_mode);
            op.flag1 = !lp.subtract_mean;
            op.aux_z_um = { lp.roi_x0_pct, lp.roi_y0_pct, lp.roi_x1_pct, lp.roi_y1_pct };
        }
    }
    else if (lp.mode == 6)
    {
        if (formModeOnly)
        {
            op.op_id = "form_cone";
            op.label = L"圆锥拟合去形状 (Cone)";
            op.p1 = 0.0; op.p2 = 0.0; op.flag1 = false;
        }
        else
        {
            op.op_id = "level_3pt";
            op.label = L"三点基准校平 (3-Point)";
            op.p1 = 2.0; op.p2 = 0.0; op.flag1 = false;
            op.aux_z_um.assign(std::begin(lp.pts3_pct), std::end(lp.pts3_pct));
        }
    }
    else if (lp.mode == 7)
    {
        if (formModeOnly)
        {
            op.op_id = "form_asphere";
            op.label = L"四阶非球面去形状 (Asphere)";
        }
        else
        {
            op.op_id = "level_tlspl";
            op.label = L"总体最小二乘平面校平 (TLSPL)";
        }
        op.p1 = 0.0; op.p2 = 0.0; op.flag1 = false;
    }
    else
    {
        op.op_id = "level_plane";
        op.label = (lp.roi_mode == 1)
                 ? L"ROI 排除校平 (LSPL)"
                 : ((lp.roi_mode == 2) ? L"ROI 包含校平 (LSPL)" : L"平面校平 (LSPL)");
        op.p1 = 0.0;
        op.p2 = static_cast<double>(lp.roi_mode);
        op.flag1 = !lp.subtract_mean;
        if (lp.roi_mode != 0 || !lp.subtract_mean)
            op.aux_z_um = { lp.roi_x0_pct, lp.roi_y0_pct, lp.roi_x1_pct, lp.roi_y1_pct };
    }
    // Keep 1D aux parameter vectors valid for m11_project_io / m11_template_io is_valid_grid_dims checks.
    if (!op.aux_z_um.empty())
    {
        op.aux_nx = static_cast<int>(op.aux_z_um.size());
        op.aux_ny = 1;
    }
}

void op_to_level_dlg(const mt::OpRecord& op, m11::ui::LevelDlgParams& lp)
{
    lp = m11::ui::LevelDlgParams{};
    if (op.op_id == "level_row") lp.mode = 1;
    else if (op.op_id == "form_poly2") lp.mode = 2;
    else if (op.op_id == "form_poly3") lp.mode = 3;
    else if (op.op_id == "level_mean" || op.op_id == "form_sphere") lp.mode = 4;
    else if (op.op_id == "level_mzpl" || op.op_id == "form_cylinder") lp.mode = 5;
    else if (op.op_id == "level_3pt" || op.op_id == "form_cone") lp.mode = 6;
    else if (op.op_id == "level_tlspl" || op.op_id == "form_asphere") lp.mode = 7;
    else lp.mode = 0;

    lp.subtract_mean = !op.flag1;
    lp.roi_mode = (std::clamp)(static_cast<int>(std::llround(op.p2)), 0, 2);
    if (op.op_id == "level_3pt" && op.aux_z_um.size() >= 6)
    {
        for (int i = 0; i < 6; ++i) lp.pts3_pct[i] = op.aux_z_um[static_cast<size_t>(i)];
    }
    else if (op.aux_z_um.size() >= 4)
    {
        lp.roi_x0_pct = op.aux_z_um[0];
        lp.roi_y0_pct = op.aux_z_um[1];
        lp.roi_x1_pct = op.aux_z_um[2];
        lp.roi_y1_pct = op.aux_z_um[3];
    }
}

int op_to_filter_kind(const std::string& opId)
{
    if (opId == "iso_gaussian_w") return 1;
    if (opId == "spatial_gaussian") return 2;
    if (opId == "spatial_gaussian_5x5") return 3;
    if (opId == "spatial_median") return 4;
    if (opId == "spatial_mexican_hat") return 5;
    if (opId == "spatial_mexican_hat_13") return 6;
    if (opId == "fft_lowpass") return 7;
    if (opId == "iso_robust_gaussian_r") return 8;
    if (opId == "iso_robust_gaussian_w") return 9;
    if (opId == "iso_spline_r") return 10;
    if (opId == "iso_spline_w") return 11;
    return 0;
}

void apply_filter_dlg_to_op(const m11::ui::FilterDlgParams& fp, mt::OpRecord& op)
{
    op.cutoff_um = fp.cutoff_um;
    switch (fp.kind)
    {
    case 1:  op.op_id = "iso_gaussian_w";        op.label = L"ISO 波纹度 (λc)";        op.waviness_band = true;  break;
    case 2:  op.op_id = "spatial_gaussian";      op.label = L"高斯平滑 3×3";           op.waviness_band = false; break;
    case 3:  op.op_id = "spatial_gaussian_5x5";  op.label = L"高斯平滑 5×5";           op.waviness_band = false; break;
    case 4:  op.op_id = "spatial_median";        op.label = L"中值滤波 3×3";           op.waviness_band = false; break;
    case 5:  op.op_id = "spatial_mexican_hat";   op.label = L"墨西哥帽滤波 7×7";       op.waviness_band = false; break;
    case 6:  op.op_id = "spatial_mexican_hat_13";op.label = L"墨西哥帽滤波 13×13";     op.waviness_band = false; break;
    case 7:  op.op_id = "fft_lowpass";           op.label = L"FFT 低通滤波";           op.waviness_band = false; break;
    case 8:  op.op_id = "iso_robust_gaussian_r"; op.label = L"鲁棒高斯粗糙度 (ISO)";   op.waviness_band = false; break;
    case 9:  op.op_id = "iso_robust_gaussian_w"; op.label = L"鲁棒高斯波纹度 (ISO)";   op.waviness_band = true;  break;
    case 10: op.op_id = "iso_spline_r";          op.label = L"三次样条粗糙度 (ISO)";   op.waviness_band = false; break;
    case 11: op.op_id = "iso_spline_w";          op.label = L"三次样条波纹度 (ISO)";   op.waviness_band = true;  break;
    default: op.op_id = "iso_gaussian_r";        op.label = L"ISO 粗糙度 (λc)";        op.waviness_band = false; break;
    }
}

std::wstring ResolvePortableSamplePath(const wchar_t* rel)
{
    if (!rel || !*rel) return L"";
    const std::wstring samplesDir = m11::portable::ResolveSamplesDir();
    if (!samplesDir.empty())
    {
        const std::wstring cand = samplesDir + L"\\" + rel;
        if (::GetFileAttributesW(cand.c_str()) != INVALID_FILE_ATTRIBUTES)
            return cand;
    }
    return mt::find_portable_sample(rel);
}

} // namespace

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

BEGIN_MESSAGE_MAP(CPortableMainFrame, CFrameWndEx)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_CLOSE()
    ON_WM_NCCALCSIZE()
    ON_WM_SIZE()
    ON_MESSAGE(WM_DPICHANGED, OnDpiChangedMsg)
    ON_WM_SETFOCUS()
    ON_WM_DROPFILES()

    ON_COMMAND(ID_INDICATOR_ZOOMSLIDER, OnZoomSliderChanged)
    ON_COMMAND(ID_INDICATOR_ORIENT_PORTRAIT, OnStatusOrientPortrait)
    ON_COMMAND(ID_INDICATOR_ORIENT_LANDSCAPE, OnStatusOrientLandscape)
    ON_COMMAND(ID_INDICATOR_ZOOM, OnStatusZoomReset)
    ON_COMMAND(ID_INDICATOR_PAGE_INFO, OnStatusPageCycle)

    ON_UPDATE_COMMAND_UI(ID_INDICATOR_READY, OnUpdateIndicatorReady)
    ON_UPDATE_COMMAND_UI(ID_INDICATOR_CURSOR_DIM, OnUpdateIndicatorCursorDim)
    ON_UPDATE_COMMAND_UI(ID_INDICATOR_PAGE_INFO, OnUpdateIndicatorPageInfo)
    ON_UPDATE_COMMAND_UI(ID_INDICATOR_ORIENT_PORTRAIT, OnUpdateIndicatorOrientPortrait)
    ON_UPDATE_COMMAND_UI(ID_INDICATOR_ORIENT_LANDSCAPE, OnUpdateIndicatorOrientLandscape)
    ON_UPDATE_COMMAND_UI(ID_INDICATOR_ZOOM, OnUpdateIndicatorZoom)
    ON_UPDATE_COMMAND_UI(ID_INDICATOR_ZOOMSLIDER, OnUpdateIndicatorZoomSlider)

    ON_COMMAND_RANGE(4001, 4699, OnM11Command)
    ON_UPDATE_COMMAND_UI_RANGE(4001, 4699, OnUpdateM11Command)
    ON_COMMAND_RANGE(ID_M11_RECENT_SAMPLE_BASE, ID_M11_RECENT_SAMPLE_MAX, OnM11Command)
    ON_UPDATE_COMMAND_UI_RANGE(ID_M11_RECENT_SAMPLE_BASE, ID_M11_RECENT_SAMPLE_MAX, OnUpdateM11Command)
    ON_MESSAGE(m11::ui::WM_M11_UNDO_STEPS, OnM11UndoSteps)
    ON_MESSAGE(m11::ui::WM_M11_REDO_STEPS, OnM11RedoSteps)
END_MESSAGE_MAP()

CPortableMainFrame::CPortableMainFrame()
{
    m_viewState.ensure_initial_page();
    m_tolParams.enabled = false;
    m_tolParams.param_idx = 0;
    m_tolParams.min_val = 0.0;
    m_tolParams.max_val = 10.0;
}

CPortableMainFrame::~CPortableMainFrame() = default;

BOOL CPortableMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CFrameWndEx::PreCreateWindow(cs))
        return FALSE;

    cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
    cs.style |= WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS;

    RECT wa{};
    ::SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    const int workW = static_cast<int>(wa.right - wa.left);
    const int workH = static_cast<int>(wa.bottom - wa.top);
    cs.cx = (std::min)(1480, workW * 94 / 100);
    cs.cy = (std::min)(920, workH * 92 / 100);
    cs.x = wa.left + (workW - cs.cx) / 2;
    cs.y = wa.top + (workH - cs.cy) / 2;
    cs.lpszName = _T("MountainsLab® Premium 11 便携专业版");
    return TRUE;
}

BOOL CPortableMainFrame::OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo)
{
    if (m_wndView.GetSafeHwnd() && m_wndView.OnCmdMsg(nID, nCode, pExtra, pHandlerInfo))
        return TRUE;
    return CFrameWndEx::OnCmdMsg(nID, nCode, pExtra, pHandlerInfo);
}

BOOL CPortableMainFrame::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg && pMsg->message == WM_KEYDOWN)
    {
        auto isFocusClass = [](bool includeTreeOrList) -> bool {
            HWND hFocus = ::GetFocus();
            if (!hFocus) return false;
            wchar_t cls[64]{};
            ::GetClassNameW(hFocus, cls, 64);
            if (_wcsicmp(cls, L"Edit") == 0 ||
                _wcsicmp(cls, L"ComboBox") == 0 ||
                _wcsicmp(cls, L"RICHEDIT50W") == 0)
            {
                return true;
            }
            if (includeTreeOrList &&
                (_wcsicmp(cls, L"SysTreeView32") == 0 || _wcsicmp(cls, L"ListBox") == 0))
            {
                return true;
            }
            return false;
        };

        const UINT nChar = static_cast<UINT>(pMsg->wParam);
        const bool isNavKey = (nChar == VK_LEFT || nChar == VK_RIGHT || nChar == VK_UP || nChar == VK_DOWN ||
                               nChar == VK_PRIOR || nChar == VK_NEXT);
        if (isFocusClass(isNavKey))
        {
            if (nChar != VK_SHIFT && nChar != VK_CONTROL && nChar != VK_MENU)
                m_nudgeUndoMerged = false;
            return CFrameWndEx::PreTranslateMessage(pMsg);
        }

        const bool ctrl = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
        const bool shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
        const bool alt = (::GetKeyState(VK_MENU) & 0x8000) != 0;

        if (HandleKeyShortcut(nChar, ctrl, shift, alt))
            return TRUE;
    }
    return CFrameWndEx::PreTranslateMessage(pMsg);
}

bool CPortableMainFrame::HandleKeyShortcut(UINT nChar, bool ctrl, bool shift, bool alt)
{
    if (alt)
    {
        m_nudgeUndoMerged = false;
        return false;
    }

    const bool isArrow = (nChar == VK_LEFT || nChar == VK_RIGHT || nChar == VK_UP || nChar == VK_DOWN);
    if (!isArrow && nChar != VK_SHIFT && nChar != VK_CONTROL && nChar != VK_MENU)
        m_nudgeUndoMerged = false;

    if (!ctrl && !shift)
    {
        switch (nChar)
        {
        case VK_F1:
            OpenHelpQuickGuideDialog(0);
            return true;
        case VK_F11:
            OnM11Command(m11::portable_ui::CMD_VIEW_IMMERSIVE);
            return true;
        case VK_DELETE:
            OnM11Command(m11::CMD_DELETE_FRAME);
            return true;
        case VK_PRIOR:
            if (m_viewState.pages.size() > 1 && m_viewState.current_page > 0)
            {
                m_viewState.switch_to_page(m_viewState.current_page - 1);
                m_statusTip = format_page_info_text(m_viewState);
                SyncAllPanes();
                m_wndView.RefreshCanvas();
                return true;
            }
            return false;
        case VK_NEXT:
            if (m_viewState.pages.size() > 1 &&
                m_viewState.current_page + 1 < static_cast<int>(m_viewState.pages.size()))
            {
                m_viewState.switch_to_page(m_viewState.current_page + 1);
                m_statusTip = format_page_info_text(m_viewState);
                SyncAllPanes();
                m_wndView.RefreshCanvas();
                return true;
            }
            return false;
        default:
            break;
        }
    }

    if (!ctrl && isArrow)
    {
        if (m_viewState.doc_locked)
        {
            m_statusTip = m11::i18n::Tr(L"文档已锁定 — 请先解除锁定", L"Document is locked — unlock first");
            UpdateStatusBarWidgets();
            return true;
        }

        const float step = shift ? 0.0125f : 0.0025f;
        const float dx = (nChar == VK_LEFT) ? -step : ((nChar == VK_RIGHT) ? step : 0.0f);
        const float dy = (nChar == VK_UP) ? -step : ((nChar == VK_DOWN) ? step : 0.0f);

        if (m_viewState.selected_annot_idx >= 0 &&
            m_viewState.selected_annot_idx < static_cast<int>(m_viewState.annotations.size()))
        {
            if (!m_nudgeUndoMerged)
            {
                PushUndoSnapshot(L"微调批注位置");
                m_nudgeUndoMerged = true;
            }
            auto& ann = m_viewState.annotations[static_cast<size_t>(m_viewState.selected_annot_idx)];
            ann.norm_x = (std::clamp)(ann.norm_x + dx, 0.0f, (std::max)(0.0f, 1.0f - ann.norm_w));
            ann.norm_y = (std::clamp)(ann.norm_y + dy, 0.0f, (std::max)(0.0f, 1.0f - ann.norm_h));
            m_viewState.save_current_page_state();
            wchar_t tip[128]{};
            std::swprintf(tip, 128,
                          m11::i18n::IsEnglish() ? L"Nudged frame position (%.3f, %.3f)"
                                                 : L"已微调框架位置 (%.3f, %.3f)",
                          ann.norm_x, ann.norm_y);
            m_statusTip = tip;
            UpdateStatusBarWidgets();
            m_wndView.RefreshCanvas();
            return true;
        }

        bool movedAny = false;
        float repX = 0.0f, repY = 0.0f;
        for (int i = 0; i < static_cast<int>(m_viewState.frames.size()); ++i)
        {
            const auto& f = m_viewState.frames[static_cast<size_t>(i)];
            if (f.visible && (f.selected || i == m_viewState.active_frame_idx))
            {
                if (!movedAny && !m_nudgeUndoMerged)
                {
                    PushUndoSnapshot(L"微调框架位置");
                    m_nudgeUndoMerged = true;
                }
                auto& mf = m_viewState.frames[static_cast<size_t>(i)];
                mf.nx = (std::clamp)(mf.nx + dx, 0.0f, (std::max)(0.0f, 1.0f - mf.nw));
                mf.ny = (std::clamp)(mf.ny + dy, 0.0f, (std::max)(0.0f, 1.0f - mf.nh));
                if (!movedAny || i == m_viewState.active_frame_idx)
                {
                    repX = mf.nx;
                    repY = mf.ny;
                }
                movedAny = true;
            }
        }
        if (movedAny)
        {
            m_viewState.sync_legacy_from_frames();
            m_viewState.save_current_page_state();
            wchar_t tip[128]{};
            std::swprintf(tip, 128,
                          m11::i18n::IsEnglish() ? L"Nudged frame position (%.3f, %.3f)"
                                                 : L"已微调框架位置 (%.3f, %.3f)",
                          repX, repY);
            m_statusTip = tip;
            UpdateStatusBarWidgets();
            m_wndView.RefreshCanvas();
            return true;
        }
        return false;
    }

    if (ctrl)
    {
        switch (nChar)
        {
        case 'O':
            if (!shift) { PromptOpenSampleFile(); return true; }
            break;
        case 'S':
            if (shift) PromptSaveSurFile();
            else PromptSaveProjectM11();
            return true;
        case 'P':
            if (!shift) { PromptExportPdf(); return true; }
            break;
        case 'Z':
            if (!shift) { UndoOp(); return true; }
            break;
        case 'Y':
            if (!shift) { RedoOp(); return true; }
            break;
        case 'C':
            if (shift) CopyToSystemClipboard(true);
            else OnM11Command(m11::CMD_CLIP_COPY_IMG);
            return true;
        case 'V':
            if (!shift) { OnM11Command(m11::CMD_CLIP_PASTE); return true; }
            break;
        case 'D':
            if (!shift) { OnM11Command(m11::CMD_DUPLICATE_FRAME); return true; }
            break;
        case 'A':
            if (!shift) { OnM11Command(m11::CMD_SELECT_ALL_FRAMES); return true; }
            break;
        case 'L':
            if (!shift) { OnM11Command(m11::CMD_OP_LEVEL_PLANE_FAST); return true; }
            break;
        case '0':
        case VK_NUMPAD0:
            if (!shift) { OnM11Command(m11::CMD_VIEW_ZOOM_FIT); return true; }
            break;
        case '1':
        case VK_NUMPAD1:
            if (!shift) { OnM11Command(m11::CMD_VIEW_ZOOM_100); return true; }
            break;
        case VK_OEM_PLUS:
        case VK_ADD:
            if (!shift) { OnM11Command(m11::CMD_VIEW_ZOOM_IN); return true; }
            break;
        case VK_OEM_MINUS:
        case VK_SUBTRACT:
            if (!shift) { OnM11Command(m11::CMD_VIEW_ZOOM_OUT); return true; }
            break;
        default:
            break;
        }
    }
    return false;
}

int CPortableMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CFrameWndEx::OnCreate(lpCreateStruct) == -1)
        return -1;

    m_exeDir = theApp.GetExeDir();
    m11::product::LoadProductConfigIni(m_exeDir, m_productConfig);
    LoadPageSetupIni();
    {
        const std::wstring prefsPath = m11::ui::ResolveGlobalPrefsIniPath(m_exeDir);
        if (::GetFileAttributesW(prefsPath.c_str()) != INVALID_FILE_ATTRIBUTES)
        {
            m_globalPrefs = m11::ui::LoadGlobalOpPrefs(m_exeDir);
            ApplyGlobalPrefs(m_globalPrefs);
        }
    }
    m11::ui::GlobalDialogDarkTheme() = m_viewState.dark_theme;
    m_cppDll.init(m_exeDir);

    DiscoverInitialSamples();
    std::vector<std::wstring> sampleNames;
    sampleNames.reserve(m_samples.size());
    for (const auto& s : m_samples)
        sampleNames.push_back(s.label);

    // Detach default Win32 menu bar from LoadFrame before attaching Ribbon
    {
        CMenu menu;
        if (HMENU hOldMenu = ::GetMenu(m_hWnd))
            menu.Attach(hOldMenu);
        SetMenu(nullptr);
    }

    // Build pure MFC Feature Pack Ribbon + Petroleum Blue Dark Visual Manager with per-monitor DPI metrics
    const int useDpi = m11::portable_ui::GetWindowRibbonDpi(m_hWnd);
    if (!m11::portable_ui::BuildPortableRibbonBar(this, m_wndRibbonBar, m_viewState.dark_theme, sampleNames, useDpi))
        return -1;

    if (!CreateStatusBar())
        return -1;

    if (!m_wndWorkspace.CreateWorkspace(this, AFX_IDW_PANE_FIRST))
        return -1;
    if (!m_wndView.CreateView(&m_wndWorkspace, 101))
        return -1;
    m_wndWorkspace.AttachCanvasView(&m_wndView, this);
    m_wndWorkspace.SetDarkTheme(m_viewState.dark_theme);
    m_wndView.BindDocument(&m_viewState, &m_curGrid, &m_results, this);

    // Create 4 portable docking pane child windows
    const std::wstring samplesDir = m11::portable::ResolveSamplesDir();
    m_panePageViewer.CreatePaneWnd(this, m11::ui::ID_PANE_PAGE_VIEWER);
    m_paneFileExplorer.CreatePaneWnd(this, m11::ui::ID_PANE_FILE_EXPLORER, samplesDir);
    m_paneWorkflow.CreatePaneWnd(this, m11::ui::ID_PANE_WORKFLOW);
    m_paneResults.CreatePaneWnd(this, m11::ui::ID_PANE_RESULTS);

    m_panePageViewer.SetNotifyTarget(this);
    m_paneFileExplorer.SetNotifyTarget(this);
    m_paneWorkflow.SetNotifyTarget(this);
    m_paneResults.SetNotifyTarget(this);

    m_panePageViewer.on_page_selected = [this](int pg) {
        m_nudgeUndoMerged = false;
        if (pg != m_viewState.current_page)
            PushUndoSnapshot(L"切换页面");
        m_viewState.switch_to_page(pg);
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    };
    m_panePageViewer.on_clone_page = [this](int pg) {
        CloneReportPage(pg);
    };
    m_panePageViewer.on_move_page = [this](int pg, int delta) {
        MoveReportPage(pg, delta);
    };
    m_panePageViewer.on_command = [this](UINT cmd) {
        PostMessage(WM_COMMAND, MAKEWPARAM(cmd, 0), 0);
    };

    m_paneFileExplorer.on_load_sample = [this](const mt::SampleDescriptor& desc) {
        LoadSampleDescriptor(desc);
    };
    m_paneFileExplorer.on_folder_changed = [this](const std::wstring& dir) {
        m_statusTip = std::wstring(m11::i18n::Tr(L"工作区样本目录: ", L"Workspace folder: ")) + dir;
        UpdateStatusBarWidgets();
    };
    m_paneFileExplorer.on_file_info = [this](const mt::SampleDescriptor& desc) {
        const bool en = m11::i18n::IsEnglish();
        ULONGLONG bytes = 0;
        if (!desc.path.empty())
        {
            WIN32_FILE_ATTRIBUTE_DATA fad{};
            if (::GetFileAttributesExW(desc.path.c_str(), GetFileExInfoStandard, &fad))
                bytes = (static_cast<ULONGLONG>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
        }
        std::wstring ext = L"-";
        if (!desc.path.empty())
        {
            const size_t dot = desc.path.find_last_of(L'.');
            if (dot != std::wstring::npos) ext = desc.path.substr(dot);
        }
        wchar_t msg[1024]{};
        if (!m_baseGrid.empty() && !desc.path.empty() && _wcsicmp(m_baseGrid.filepath.c_str(), desc.path.c_str()) == 0)
        {
            std::swprintf(
                msg, 1024,
                en ? L"Sample: %ls\nPath: %ls\nType: %ls\nSize: %llu bytes\nGrid: %d x %d (%.3f x %.3f um)"
                   : L"样本名称: %ls\n文件路径: %ls\n格式类型: %ls\n文件大小: %llu 字节\n网格尺寸: %d x %d (%.3f x %.3f um)",
                desc.label.c_str(), desc.path.c_str(), ext.c_str(), bytes,
                m_baseGrid.nx, m_baseGrid.ny, m_baseGrid.nx * m_baseGrid.dx_um, m_baseGrid.ny * m_baseGrid.dy_um
            );
        }
        else
        {
            std::swprintf(
                msg, 1024,
                en ? L"Sample: %ls\nPath: %ls\nType: %ls\nSize: %llu bytes"
                   : L"样本名称: %ls\n文件路径: %ls\n格式类型: %ls\n文件大小: %llu 字节",
                desc.label.c_str(), desc.path.empty() ? L"(built-in)" : desc.path.c_str(), ext.c_str(), bytes
            );
        }
        m_statusTip = std::wstring(m11::i18n::Tr(L"样本详情: ", L"Sample info: ")) + desc.label;
        UpdateStatusBarWidgets();
        ::MessageBoxW(GetSafeHwnd(), msg, en ? L"Sample File Info" : L"样本文件信息", MB_OK | MB_ICONINFORMATION);
    };

    m_paneWorkflow.on_delete_op = [this](int opIdx) {
        if (m_viewState.doc_locked)
        {
            m_statusTip = m11::i18n::Tr(L"文档已锁定，无法删除算子", L"Document is locked — cannot delete operator");
            UpdateStatusBarWidgets();
            return;
        }
        if (opIdx >= 0 && opIdx < static_cast<int>(m_ops.size()))
        {
            PushUndoSnapshot(L"删除算子");
            m_ops.erase(m_ops.begin() + opIdx);
            m_statusTip = m11::i18n::Tr(L"已移除算子", L"Removed operator");
            ExecutePipeline();
        }
    };
    m_paneWorkflow.on_edit_op = [this](int opIdx) {
        EditOpAtIndex(opIdx);
    };
    m_paneWorkflow.on_move_op = [this](int opIdx, int delta) {
        if (m_viewState.doc_locked)
        {
            m_statusTip = m11::i18n::Tr(L"文档已锁定，无法调整算子顺序", L"Document is locked — cannot reorder operators");
            UpdateStatusBarWidgets();
            return;
        }
        const int target = opIdx + delta;
        if (opIdx >= 0 && opIdx < static_cast<int>(m_ops.size()) &&
            target >= 0 && target < static_cast<int>(m_ops.size()))
        {
            PushUndoSnapshot(L"调整算子顺序");
            std::swap(m_ops[static_cast<size_t>(opIdx)], m_ops[static_cast<size_t>(target)]);
            m_statusTip = m11::i18n::Tr(L"已调整算子顺序", L"Reordered operators");
            ExecutePipeline();
        }
    };
    m_paneWorkflow.on_select_frame = [this](int frameIdx) {
        if (frameIdx >= 0 && frameIdx < static_cast<int>(m_viewState.frames.size()))
        {
            OnCanvasFrameSelected(frameIdx);
            m_wndView.RefreshCanvas();
        }
    };
    m_paneWorkflow.on_op_toggle = [this](int opIdx) {
        if (m_viewState.doc_locked)
        {
            m_statusTip = m11::i18n::Tr(L"文档已锁定，无法切换算子旁路", L"Document is locked — cannot toggle operator bypass");
            UpdateStatusBarWidgets();
            return;
        }
        if (opIdx >= 0 && opIdx < static_cast<int>(m_ops.size()))
        {
            auto& op = m_ops[static_cast<size_t>(opIdx)];
            PushUndoSnapshot(op.enabled ? L"旁路算子" : L"启用算子");
            op.enabled = !op.enabled;
            m_statusTip = (op.enabled
                ? m11::i18n::Tr(L"已启用算子: ", L"Enabled operator: ")
                : m11::i18n::Tr(L"已旁路算子: ", L"Bypassed operator: ")) + op.label;
            ExecutePipeline();
        }
    };
    m_paneWorkflow.on_op_edit = m_paneWorkflow.on_edit_op;
    m_paneWorkflow.on_op_move = m_paneWorkflow.on_move_op;
    m_paneWorkflow.on_op_delete = m_paneWorkflow.on_delete_op;
    m_paneWorkflow.on_op_clear = [this]() {
        OnM11Command(m11::CMD_OP_CLEAR_ALL);
    };
    m_paneWorkflow.on_save_smartflow = [this]() {
        OpenSmartFlowManagerDialog();
    };
    m_paneWorkflow.on_frame_focus = m_paneWorkflow.on_select_frame;
    m_paneWorkflow.on_frame_props = [this](int frameIdx) {
        OnCanvasFramePropsRequested(frameIdx);
    };
    m_paneWorkflow.on_frame_quickmax = [this](int frameIdx) {
        if (frameIdx >= 0 && frameIdx < static_cast<int>(m_viewState.frames.size()))
        {
            OnCanvasFrameSelected(frameIdx);
            m_viewState.fullscreen_frame = !m_viewState.fullscreen_frame;
            OnCanvasQuickMaximizeToggled(m_viewState.fullscreen_frame);
            m_wndView.RefreshCanvas();
        }
    };
    m_paneWorkflow.on_frame_clone = [this](int frameIdx) {
        if (m_viewState.doc_locked)
        {
            m_statusTip = m11::i18n::Tr(L"文档已锁定，无法克隆视图", L"Document is locked — cannot duplicate frame");
            UpdateStatusBarWidgets();
            return;
        }
        if (frameIdx >= 0 && frameIdx < static_cast<int>(m_viewState.frames.size()))
        {
            OnCanvasFrameSelected(frameIdx);
            OnM11Command(m11::CMD_DUPLICATE_FRAME);
        }
    };
    m_paneWorkflow.on_frame_hide_or_del = [this](int frameIdx) {
        if (m_viewState.doc_locked)
        {
            m_statusTip = m11::i18n::Tr(L"文档已锁定，无法隐藏或删除视图", L"Document is locked — cannot hide or delete frame");
            UpdateStatusBarWidgets();
            return;
        }
        if (frameIdx >= 0 && frameIdx < static_cast<int>(m_viewState.frames.size()))
        {
            OnCanvasFrameSelected(frameIdx);
            OnM11Command(m11::CMD_DELETE_FRAME);
        }
    };
    m_paneWorkflow.on_command = [this](UINT cmd) {
        PostMessage(WM_COMMAND, MAKEWPARAM(cmd, 0), 0);
    };
    m_paneWorkflow.on_undo_steps = [this](int steps) {
        PerformUndoSteps(steps);
    };
    m_paneWorkflow.on_redo_steps = [this](int steps) {
        PerformRedoSteps(steps);
    };

    m_paneResults.SetViewState(&m_viewState);
    m_paneResults.on_filter_changed = [this](int /*cat*/) {
        m_paneResults.SetViewState(&m_viewState);
        m_paneResults.SetResults(
            m_results, m_tolParams.enabled, m_tolParams.param_idx, m_tolParams.min_val, m_tolParams.max_val,
            &m_userVars, m_curGrid.is_profile(), m_viewState.display_z_in_nm ? 1 : 0
        );
    };
    m_paneResults.on_param_dblclk = [this](int paramIdx) {
        OpenToleranceDialog(paramIdx);
    };
    m_paneResults.on_command = [this](UINT cmd) {
        PostMessage(WM_COMMAND, MAKEWPARAM(cmd, 0), 0);
    };

    // Host 4 CDockablePane docking containers around the central A4 view
    m_dockPanes = m11::ui::InitM11PortableDockingPanes(
        this,
        m_hostPageViewer,
        m_hostFileExplorer,
        m_hostWorkflow,
        m_hostResults,
        &m_panePageViewer,
        &m_paneFileExplorer,
        &m_paneWorkflow,
        &m_paneResults,
        m_viewState.dark_theme
    );

    m11::ui::SetM11PortableResultsCopyCallback(
        m_dockPanes,
        [this](const std::wstring& summary, int rowCount) {
            if (!summary.empty())
            {
                m_statusTip = summary;
            }
            else if (rowCount > 1)
            {
                wchar_t buf[128]{};
                std::swprintf(
                    buf, 128,
                    m11::i18n::IsEnglish()
                        ? L"Copied full results table to clipboard (%d rows)"
                        : L"已复制全部参数表到剪贴板 (%d 行)",
                    rowCount
                );
                m_statusTip = buf;
            }
            else
            {
                m_statusTip = m11::i18n::Tr(L"已复制参数到剪贴板", L"Copied parameter to clipboard");
            }
            UpdateStatusBarWidgets();
        }
    );

    m11::portable_ui::SetPortableRibbonDarkTheme(m_wndRibbonBar, m_viewState.dark_theme);
    m11::ui::ApplyM11PortableDockingTheme(m_dockPanes, m_viewState.dark_theme);

    // Load CLI --open file (.m11 project or sample) if provided, otherwise default portable <exe_dir>\samples\3D Step Height.sur
    bool loadedInitial = false;
    bool applyBenchmarkCalibration = false;
    if (theApp.HasCliOpenPath())
    {
        const std::wstring& cliOpen = theApp.GetInitialOpenPath();
        if (ends_with_m11_ext(cliOpen))
            loadedInitial = LoadProjectM11FromPath(cliOpen);
        else if (ends_with_m11cube_ext(cliOpen))
            loadedInitial = LoadHyperspectralCubeFromPath(cliOpen);
        else
            loadedInitial = LoadSampleFilePath(cliOpen, mt::filename_of(cliOpen));
    }

    if (!loadedInitial)
    {
        m_suppressMruWrite = true;
        const std::wstring stepSur = mt::find_portable_sample(L"3D Step Height.sur");
        if (!stepSur.empty())
        {
            loadedInitial = LoadSampleFilePath(stepSur, L"3D Step Height.sur");
            if (loadedInitial)
            {
                applyBenchmarkCalibration = true;
                for (size_t i = 0; i < m_samples.size(); ++i)
                {
                    if (_wcsicmp(m_samples[i].path.c_str(), stepSur.c_str()) == 0)
                    {
                        m_activeSampleIdx = static_cast<int>(i);
                        break;
                    }
                }
            }
        }
        m_suppressMruWrite = false;
    }

    if (!loadedInitial && !m_samples.empty())
    {
        m_suppressMruWrite = true;
        int startIdx = 0;
        for (size_t i = 0; i < m_samples.size(); ++i)
        {
            if (_wcsicmp(m_samples[i].label.c_str(), L"3D Step Height.sur") == 0)
            {
                startIdx = static_cast<int>(i);
                break;
            }
        }
        loadedInitial = LoadSampleByIndex(startIdx);
        applyBenchmarkCalibration = loadedInitial && (m_samples[static_cast<size_t>(startIdx)].label == L"3D Step Height.sur");
        m_suppressMruWrite = false;
    }

    if (loadedInitial && applyBenchmarkCalibration)
    {
        m_viewState.apply_benchmark_report_layout();
        m_viewState.cut_x0 = 0.569;
        m_viewState.cut_y0 = 0.056;
        m_viewState.cut_x1 = 0.868;
        m_viewState.cut_y1 = 0.880;
        m_viewState.cursor_norm_x = 0.63915;
        m_viewState.cursor_norm_y = 0.8039;
        m_viewState.prof_zoom_enabled = true;
        m_viewState.prof_zoom_x0_um = 125.6;
        m_viewState.prof_zoom_x1_um = 144.0;
        m_viewState.rot_yaw = 0.62;
        m_viewState.rot_pitch = 0.50;
        m_viewState.zoom_3d = 1.0;
        PushOp("level_plane", L"平面校平 (LSPL)");
    }
    else
    {
        SyncAllPanes();
    }

    m_isDirty = false;

    DragAcceptFiles(TRUE);
    if (GetSafeHwnd())
        ::ChangeWindowMessageFilterEx(GetSafeHwnd(), WM_DROPFILES, MSGFLT_ALLOW, nullptr);

    RecalcLayout(FALSE);
    SendMessageToDescendants(0x02E3 /*WM_DPICHANGED_AFTERPARENT*/, 0, 0, TRUE, TRUE);
    m_wndWorkspace.UpdateChildLayout();
    m_wndView.SetAutoFitZoom(true, 0);
    m_wndView.ApplyAutoFitZoomNow();
    RefreshCustomPaletteCachedState();
    UpdateFrameTitle();
    UpdateStatusBarWidgets();
    return 0;
}

void CPortableMainFrame::OnDestroy()
{
    m11::ClearRuntimeGdiplusCaches();
    m11::ui::ClearDockingCaches();
    CFrameWndEx::OnDestroy();
}

void CPortableMainFrame::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp)
{
    CFrameWndEx::OnNcCalcSize(bCalcValidRects, lpncsp);
    if (bCalcValidRects && lpncsp && GetSafeHwnd() && IsZoomed())
    {
        HMONITOR hMon = ::MonitorFromWindow(m_hWnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (hMon && ::GetMonitorInfoW(hMon, &mi))
        {
            if (lpncsp->rgrc[0].top < mi.rcWork.top)
                lpncsp->rgrc[0].top = mi.rcWork.top;
            if (lpncsp->rgrc[0].left < mi.rcWork.left)
                lpncsp->rgrc[0].left = mi.rcWork.left;
            if (lpncsp->rgrc[0].right > mi.rcWork.right)
                lpncsp->rgrc[0].right = mi.rcWork.right;
            if (lpncsp->rgrc[0].bottom > mi.rcWork.bottom)
                lpncsp->rgrc[0].bottom = mi.rcWork.bottom;
        }
    }
}

void CPortableMainFrame::OnSize(UINT nType, int cx, int cy)
{
    CFrameWndEx::OnSize(nType, cx, cy);
    if (nType != SIZE_MINIMIZED && cx > 120 && ::IsWindow(m_hostPageViewer.GetSafeHwnd()))
    {
        m11::ui::AdjustDockWidthsForClientWidth(m_dockPanes, this, cx);
    }
    if (nType != SIZE_MINIMIZED && m_wndRibbonBar.GetSafeHwnd())
    {
        m_wndRibbonBar.LayoutOwnerDrawCaptionButtons();
    }
    if (nType != SIZE_MINIMIZED && m_wndView.GetSafeHwnd() && m_wndView.IsAutoFitZoom())
    {
        m_wndView.ApplyAutoFitZoomNow();
    }
}

LRESULT CPortableMainFrame::OnDpiChangedMsg(WPARAM wParam, LPARAM lParam)
{
    OnDpiChanged(
        static_cast<UINT>(LOWORD(wParam)),
        static_cast<UINT>(HIWORD(wParam)),
        reinterpret_cast<LPRECT>(lParam)
    );
    return 0;
}

void CPortableMainFrame::OnDpiChanged(UINT nDpiX, UINT /*nDpiY*/, LPRECT pRect)
{
    const int newDpi = m11::portable_ui::ClampRibbonDpi(static_cast<int>(nDpiX));
    m11::portable_ui::SetPortableRibbonDpi(m_wndRibbonBar, newDpi, m_viewState.dark_theme);
    m_wndStatusBar.SetStatusDpi(newDpi);
    m_wndStatusBar.RecalcLayout();
    if (pRect && GetSafeHwnd())
    {
        ::SetWindowPos(
            m_hWnd, nullptr,
            pRect->left, pRect->top,
            pRect->right - pRect->left, pRect->bottom - pRect->top,
            SWP_NOZORDER | SWP_NOACTIVATE
        );
    }
    RecalcLayout(FALSE);
    SendMessageToDescendants(0x02E3 /*WM_DPICHANGED_AFTERPARENT*/, 0, 0, TRUE, TRUE);
    if (m_wndView.GetSafeHwnd() && m_wndView.IsAutoFitZoom())
    {
        m_wndView.ApplyAutoFitZoomNow();
    }
}

void CPortableMainFrame::OnClose()
{
    m_cppDll.shutdown();
    CFrameWndEx::OnClose();
}

void CPortableMainFrame::OnSetFocus(CWnd* /*pOldWnd*/)
{
    if (m_wndView.GetSafeHwnd())
        m_wndView.SetFocus();
}

void CPortableMainFrame::OnDropFiles(HDROP hDropInfo)
{
    if (!hDropInfo)
        return;

    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定 — 请先解除锁定", L"Document is locked — unlock first");
        UpdateStatusBarWidgets();
        ::DragFinish(hDropInfo);
        return;
    }

    const UINT count = ::DragQueryFileW(hDropInfo, 0xFFFFFFFFu, nullptr, 0);
    std::vector<std::wstring> dropped;
    dropped.reserve(count);
    for (UINT i = 0; i < count; ++i)
    {
        const UINT len = ::DragQueryFileW(hDropInfo, i, nullptr, 0);
        if (len > 0)
        {
            std::wstring path(static_cast<size_t>(len) + 1, L'\0');
            const UINT got = ::DragQueryFileW(hDropInfo, i, &path[0], len + 1);
            if (got > 0)
            {
                path.resize(got);
                dropped.push_back(std::move(path));
            }
        }
    }
    ::DragFinish(hDropInfo);

    if (dropped.empty())
        return;

    auto isDataExt = [](const std::wstring& ext) -> bool {
        return ext == L".sur" || ext == L".pro" || ext == L".mnt" || ext == L".spm" ||
               ext == L".vk4" || ext == L".opd" || ext == L".opdx" || ext == L".x3p" ||
               ext == L".nid" || ext == L".xyz" || ext == L".asc" || ext == L".sdf" ||
               ext == L".csv" || ext == L".txt" ||
               ext == L".stl" || ext == L".obj" || ext == L".ply";
    };
    auto isImgExt = [](const std::wstring& ext) -> bool {
        return ext == L".png" || ext == L".jpg" || ext == L".jpeg" || ext == L".bmp";
    };

    if (dropped.size() == 1)
    {
        const std::wstring& path = dropped[0];
        const std::wstring ext = lower_ext_of(path);
        if (ext == L".m11")
        {
            LoadProjectM11FromPath(path);
        }
        else if (ext == L".m11tpl")
        {
            ApplyTemplateFileFromPath(path);
        }
        else if (ext == L".m11cube")
        {
            LoadHyperspectralCubeFromPath(path);
        }
        else if (isImgExt(ext))
        {
            const int ans = ::MessageBoxW(
                GetSafeHwnd(),
                L"是否将该图像作为【光学真彩共定位图层】叠加到当前表面？\n\n选择“是(Y)”：载入共定位视图并自动对准\n选择“否(N)”：作为普通图片注释插入报告页面",
                L"拖入图像文件",
                MB_YESNOCANCEL | MB_ICONQUESTION
            );
            if (ans == IDYES)
            {
                m11::coloc::ColocLayerData cl;
                if (m11::coloc::LoadColocRgbFromImageFile(path, cl))
                {
                    if (const mt::StudiableGrid* pTopo = GetPreviewGrid(); pTopo && !pTopo->empty())
                        m11::coloc::AutoRegisterColocEdgeNCC(*pTopo, cl);
                    PushUndoSnapshot(L"拖入光学共定位图层");
                    m_viewState.coloc_layer = std::move(cl);
                    FocusOrInsertStudyFrame(16, 0, L"", false);
                    m_statusTip = L"已载入光学共定位图层: " + mt::filename_of(path);
                    UpdateStatusBarWidgets();
                }
                else
                {
                    m_statusTip = L"载入共定位图像失败: " + mt::filename_of(path);
                    UpdateStatusBarWidgets();
                }
            }
            else if (ans == IDNO)
            {
                InsertImageAnnotationFromPath(path);
            }
        }
        else if (isDataExt(ext))
        {
            LoadSampleFilePath(path, L"");
        }
        return;
    }

    std::vector<std::wstring> validPaths;
    validPaths.reserve(dropped.size());
    for (const auto& p : dropped)
    {
        const DWORD attr = ::GetFileAttributesW(p.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0 &&
            isDataExt(lower_ext_of(p)))
        {
            validPaths.push_back(p);
        }
    }

    if (validPaths.size() >= 2)
    {
        const m11::ui::MultiDropChoice ch = m11::ui::ShowMultiDropActionDlg(this, validPaths);
        if (ch == m11::ui::MultiDropChoice::BatchSpc)
            OpenBatchProcessDialogWithFiles(validPaths);
        else if (ch == m11::ui::MultiDropChoice::AutoStitch)
            OpenStitchingDialogWithFiles(validPaths);
    }
    else if (validPaths.size() == 1)
    {
        LoadSampleFilePath(validPaths[0], L"");
    }
}

BOOL CPortableMainFrame::CreateStatusBar()
{
    if (!m_wndStatusBar.Create(this))
        return FALSE;

    const int useDpi = m11::portable_ui::GetWindowRibbonDpi(m_hWnd);
    const double dpiSc = m11::portable_ui::GetRibbonDpiScaleForDpi(useDpi);
    m_wndStatusBar.SetStatusDpi(useDpi);

    auto* pReady = new CMFCRibbonStatusBarPane(
        ID_INDICATOR_READY, m11::i18n::Tr(L"就绪", L"Ready"), TRUE, nullptr,
        _T("已锁定 | 已切换至原版标杆报告布局                 ")
    );
    m_wndStatusBar.AddElement(pReady, m11::i18n::Tr(L"就绪", L"Ready"));
    m_wndStatusBar.AddSeparator();

    auto* pDim = new CMFCRibbonStatusBarPane(
        ID_INDICATOR_CURSOR_DIM, _T("X: --  Y: --  Z: --"), TRUE, nullptr,
        _T("256×256 点 | 500.0×500.0 µm | Sa=11.4743 µm  ")
    );
    m_wndStatusBar.AddElement(pDim, m11::i18n::Tr(L"坐标与尺寸", L"Coords & Size"));

    auto* pPage = new CMFCRibbonStatusBarPane(
        ID_INDICATOR_PAGE_INFO, m11::i18n::Tr(L"页面 1/1", L"Page 1/1"), FALSE, nullptr, _T("Page 99/99")
    );
    pPage->SetToolTipText(m11::i18n::Tr(L"点击切换分析页面", L"Click to switch analysis page"));
    m_wndStatusBar.AddExtendedElement(pPage, m11::i18n::Tr(L"页面", L"Page"));

    auto* pPort = new CMFCRibbonStatusBarPane(
        ID_INDICATOR_ORIENT_PORTRAIT, m11::i18n::Tr(L"竖向", L"Portrait"), FALSE, nullptr, _T("Portrait")
    );
    pPort->SetToolTipText(m11::i18n::Tr(L"竖向 A4 页面", L"Portrait A4 Page"));
    m_wndStatusBar.AddExtendedElement(pPort, m11::i18n::Tr(L"竖向", L"Portrait"));

    auto* pLand = new CMFCRibbonStatusBarPane(
        ID_INDICATOR_ORIENT_LANDSCAPE, m11::i18n::Tr(L"横向", L"Landscape"), FALSE, nullptr, _T("Landscape")
    );
    pLand->SetToolTipText(m11::i18n::Tr(L"横向 A4 页面", L"Landscape A4 Page"));
    m_wndStatusBar.AddExtendedElement(pLand, m11::i18n::Tr(L"横向", L"Landscape"));

    auto* pZoom = new CMFCRibbonStatusBarPane(
        ID_INDICATOR_ZOOM, _T("92%"), FALSE, nullptr, _T("400%")
    );
    pZoom->SetTextAlign(TA_CENTER);
    pZoom->SetToolTipText(m11::i18n::Tr(L"点击恢复 100% 视图缩放", L"Click to reset view zoom to 100%"));
    m_wndStatusBar.AddExtendedElement(pZoom, m11::i18n::Tr(L"缩放", L"Zoom"));

    const int sliderW = (std::max)(112, static_cast<int>(std::lround(112.0 * dpiSc)));
    auto* pSlider = new CMFCRibbonSlider(ID_INDICATOR_ZOOMSLIDER, sliderW);
    pSlider->SetRange(25, 400);
    pSlider->SetPos(100);
    pSlider->SetZoomButtons(TRUE);
    pSlider->SetZoomIncrement(10);
    pSlider->SetToolTipText(m11::i18n::Tr(L"拖动调整页面缩放 (25%~400%)", L"Drag to adjust page zoom (25%~400%)"));
    m_wndStatusBar.AddExtendedElement(pSlider, m11::i18n::Tr(L"页面缩放", L"Page Zoom"));

    return TRUE;
}

namespace {
std::wstring format_hover_scalar_um(double v)
{
    if (!std::isfinite(v))
        return L"NaN";
    const double av = std::abs(v);
    wchar_t buf[64]{};
    if (av > 0.0 && av < 1e-4)
        std::swprintf(buf, 64, L"%.3e", v);
    else if (av > 0.0 && av < 1.0)
        std::swprintf(buf, 64, L"%.3f", v);
    else
        std::swprintf(buf, 64, L"%.2f", v);
    return buf;
}
} // namespace

std::wstring CPortableMainFrame::FormatReadyStatusTextForTest() const
{
    return format_ready_status_text(m_viewState.doc_locked, m_statusTip);
}

std::wstring CPortableMainFrame::FormatCursorDimText() const
{
    if (!m_hoverChartText.empty())
        return m_hoverChartText;

    const bool useNm = m_viewState.display_z_in_nm;
    const double zScale = useNm ? 1000.0 : 1.0;
    const wchar_t* zUnit = useNm ? L"nm" : L"µm";
    wchar_t buf[160]{};
    if (m_hoverValid)
    {
        std::swprintf(buf, 160, L"X=%ls µm  Y=%ls µm  Z=%ls %ls",
                      format_hover_scalar_um(m_hoverX).c_str(),
                      format_hover_scalar_um(m_hoverY).c_str(),
                      format_hover_scalar_um(m_hoverZ * zScale).c_str(),
                      zUnit);
    }
    else if (!m_curGrid.empty() && m_curGrid.is_profile())
    {
        std::swprintf(buf, 160,
                      m11::i18n::IsEnglish() ? L"%d pts (1D Profile) | L=%.1f µm | Ra=%ls %ls"
                                             : L"%d 点 (1D 轮廓) | L=%.1f µm | Ra=%ls %ls",
                      m_curGrid.nx, m_curGrid.nx * m_curGrid.dx_um,
                      m11::fmt_num(m_results.all41[21] * zScale).c_str(), zUnit);
    }
    else if (!m_curGrid.empty())
    {
        std::swprintf(buf, 160,
                      m11::i18n::IsEnglish() ? L"%d×%d pts | %.1f×%.1f µm | Sa=%ls %ls"
                                             : L"%d×%d 点 | %.1f×%.1f µm | Sa=%ls %ls",
                      m_curGrid.nx, m_curGrid.ny,
                      m_curGrid.nx * m_curGrid.dx_um,
                      m_curGrid.ny * m_curGrid.dy_um,
                      m11::fmt_num(m_results.all41[0] * zScale).c_str(), zUnit);
    }
    else
    {
        std::swprintf(buf, 160, L"X: --  Y: --  Z: --");
    }
    return buf;
}

void CPortableMainFrame::UpdateStatusBarWidgets()
{
    if (!m_wndStatusBar.GetSafeHwnd())
        return;

    bool changed = false;
    auto setPaneTextIfChanged = [&changed](CMFCRibbonStatusBarPane* pPane, const std::wstring& nextText) {
        if (!pPane) return;
        const LPCTSTR cur = pPane->GetText();
        if (!cur || nextText != cur)
        {
            pPane->SetText(nextText.c_str());
            changed = true;
        }
    };

    const bool en = m11::i18n::IsEnglish();
    static bool s_lastLangEn = false;
    const bool langChanged = (s_lastLangEn != en);

    const int zoomPct = static_cast<int>(std::llround((std::clamp)(m_viewState.page_zoom, 0.25, 4.0) * 100.0));
    if (auto* pSlider = DYNAMIC_DOWNCAST(CMFCRibbonSlider, m_wndStatusBar.FindElement(ID_INDICATOR_ZOOMSLIDER)))
    {
        const int clampedPos = (std::clamp)(zoomPct, 25, 400);
        if (pSlider->GetPos() != clampedPos)
        {
            pSlider->SetPos(clampedPos, TRUE);
            changed = true;
        }
        if (langChanged)
        {
            pSlider->SetToolTipText(m11::i18n::Tr(L"拖动调整页面缩放 (25%~400%)", L"Drag to adjust page zoom (25%~400%)"));
            changed = true;
        }
    }
    if (auto* pZoom = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_ZOOM)))
    {
        wchar_t zbuf[32]{};
        std::swprintf(zbuf, 32, L"%d%%", zoomPct);
        setPaneTextIfChanged(pZoom, zbuf);
        if (langChanged)
        {
            pZoom->SetToolTipText(m11::i18n::Tr(L"点击恢复 100% 视图缩放", L"Click to reset view zoom to 100%"));
            changed = true;
        }
    }
    if (auto* pPage = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_PAGE_INFO)))
    {
        setPaneTextIfChanged(pPage, format_page_info_text(m_viewState));
        if (langChanged)
        {
            pPage->SetToolTipText(m11::i18n::Tr(L"点击切换分析页面", L"Click to switch analysis page"));
            changed = true;
        }
    }
    if (auto* pPort = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_ORIENT_PORTRAIT)))
    {
        setPaneTextIfChanged(pPort, m11::i18n::Tr(L"竖向", L"Portrait"));
        if (langChanged)
        {
            pPort->SetToolTipText(m11::i18n::Tr(L"竖向 A4 页面", L"Portrait A4 Page"));
            changed = true;
        }
    }
    if (auto* pLand = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_ORIENT_LANDSCAPE)))
    {
        setPaneTextIfChanged(pLand, m11::i18n::Tr(L"横向", L"Landscape"));
        if (langChanged)
        {
            pLand->SetToolTipText(m11::i18n::Tr(L"横向 A4 页面", L"Landscape A4 Page"));
            changed = true;
        }
    }
    if (auto* pDim = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_CURSOR_DIM)))
    {
        setPaneTextIfChanged(pDim, FormatCursorDimText());
    }
    if (auto* pReady = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_READY)))
    {
        setPaneTextIfChanged(pReady, format_ready_status_text(m_viewState.doc_locked, m_statusTip));
    }
    s_lastLangEn = en;
    if (changed)
    {
        m_wndStatusBar.RecalcLayout();
        m_wndStatusBar.Invalidate(FALSE);
    }
}

std::wstring CPortableMainFrame::FormatDocumentTitle() const
{
    const bool en = m11::i18n::IsEnglish();
    const std::wstring sampleName = m_baseGrid.name.empty()
        ? std::wstring(en ? L"Untitled" : L"未命名")
        : m_baseGrid.name;
    const auto& prod = m11::product::GetProductInfo(m_productConfig.selected_product_idx);
    const std::wstring prodName = (prod.full_name && prod.full_name[0])
                                ? prod.full_name
                                : L"MountainsLab\x00AE Premium";
    const std::wstring dirtyMark = m_isDirty ? L"*" : L"";
    const std::wstring lockTag = m_viewState.doc_locked
        ? (en ? L" [Locked]" : L" [已锁定]")
        : L"";
    const std::wstring editionTag = en ? L" 11 Portable Pro" : L" 11 便携专业版";
    return sampleName + dirtyMark + lockTag + L" - " + prodName + editionTag;
}

void CPortableMainFrame::UpdateFrameTitle()
{
    if (GetSafeHwnd())
        SetWindowTextW(FormatDocumentTitle().c_str());

    const bool en = m11::i18n::IsEnglish();
    const std::wstring sampleName = m_baseGrid.name.empty()
        ? std::wstring(en ? L"Untitled" : L"未命名")
        : m_baseGrid.name;
    const std::wstring dirtyMark = m_isDirty ? L"*" : L"";
    const std::wstring lockTag = m_viewState.doc_locked
        ? (en ? L" [Locked]" : L" [已锁定]")
        : L"";
    m_wndWorkspace.SetTabTitle(sampleName + dirtyMark + lockTag);
}

void CPortableMainFrame::SyncAllPanes()
{
    m_viewState.applied_ops_snapshot = m_ops;
    m_viewState.custom_vars_snapshot = m_userVars;
    m_viewState.tol_enabled = m_tolParams.enabled;
    m_viewState.tol_param_idx = (std::clamp)(m_tolParams.param_idx, 0, mt::kParamCount - 1);
    m_viewState.tol_min = m_tolParams.min_val;
    m_viewState.tol_max = m_tolParams.max_val;
    m_viewState.save_current_page_state();
    m_panePageViewer.SetData(&m_viewState, &m_curGrid);
    m_paneWorkflow.SetWorkflowData(&m_curGrid, &m_ops, &m_viewState, m_undoStack.CanUndo(), m_undoStack.CanRedo());
    SyncWorkflowUndoHistory();
    m_paneResults.SetViewState(&m_viewState);
    m_paneResults.SetResultsForGrid(
        m_curGrid, m_results, m_tolParams.enabled, m_tolParams.param_idx, m_tolParams.min_val, m_tolParams.max_val,
        &m_userVars, m_viewState.display_z_in_nm ? 1 : 0
    );
    if (!m_baseGrid.filepath.empty())
        m_paneFileExplorer.SetActiveSample(m_baseGrid.filepath);
    else if (!m_baseGrid.name.empty())
        m_paneFileExplorer.SetActiveSample(m_baseGrid.name);

    m11::portable_ui::SetPortableContextTabVisible(m_wndRibbonBar, IsActiveFrameSurfaceContext());
    UpdateFrameTitle();
    UpdateStatusBarWidgets();
}

void CPortableMainFrame::DiscoverInitialSamples()
{
    mt::discover_samples(m11::portable::ResolveSamplesDir(), m_samples, false);
}

bool CPortableMainFrame::LoadSampleByIndex(int idx)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定 — 请先解除锁定";
        UpdateStatusBarWidgets();
        return false;
    }
    if (idx < 0 || idx >= static_cast<int>(m_samples.size()))
        return false;
    m_activeSampleIdx = idx;
    return LoadSampleDescriptor(m_samples[static_cast<size_t>(idx)]);
}

bool CPortableMainFrame::LoadSampleDescriptor(const mt::SampleDescriptor& desc)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，请先解锁后再加载新案例";
        UpdateStatusBarWidgets();
        return false;
    }

    mt::StudiableGrid loaded;
    bool ok = false;
    if (desc.is_synth)
    {
        loaded = mt::generate_synthetic(desc.synth_kind);
        ok = !loaded.empty();
    }
    else
    {
        ok = mt::load_file_native(desc.path, m_cppDll, loaded) && !loaded.empty();
    }
    if (!ok)
        return false;

    m_baseGrid = std::move(loaded);
    if (m_baseGrid.name.empty())
        m_baseGrid.name = desc.label;
    if (m_baseGrid.filepath.empty())
        m_baseGrid.filepath = desc.path;
    m_baseGridSnap = std::make_shared<mt::StudiableGrid>(m_baseGrid);

    if (!desc.is_synth)
        AutoPopulateNominalCadForPath(desc.path);

    if (m_baseGrid.studiable_type == 37 || m_baseGrid.studiable_type == 26)
        m_pipeCfg.force_vol_cfg.source_path = m_baseGrid.filepath;
    else
        m_pipeCfg.force_vol_cfg.source_path.clear();
    m_viewState.force_vol_cfg = m_pipeCfg.force_vol_cfg;

    if (m_baseGrid.studiable_type == 40)
        m_pipeCfg.tomo_cfg.source_path = m_baseGrid.filepath;
    else
        m_pipeCfg.tomo_cfg.source_path.clear();
    m_viewState.tomo_cfg = m_pipeCfg.tomo_cfg;

    m_ops.clear();
    m_undoStack.Clear();

    const double spanX = (std::max)(m_baseGrid.nx * m_baseGrid.dx_um, 1.0);
    m_pipeCfg.iso_cutoff_um = (std::max)(m_baseGrid.dx_um * 16.0, spanX / 5.0);
    m_viewState.cut_x0 = 0.0;
    m_viewState.cut_y0 = 0.5;
    m_viewState.cut_x1 = 1.0;
    m_viewState.cut_y1 = 0.5;

    m_statusTip = L"就绪 | " + m_baseGrid.name;
    m_isDirty = false;
    if (!desc.is_synth)
        RecordUserMruIfAllowed(desc.path);
    ExecutePipeline();
    UpdateFrameTitle();
    if (m_wndView.IsAutoFitZoom())
        m_wndView.ApplyAutoFitZoomNow();
    return true;
}

bool CPortableMainFrame::LoadSampleFilePath(const std::wstring& path, const std::wstring& label)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定 — 请先解除锁定", L"Document is locked — unlock first");
        UpdateStatusBarWidgets();
        return false;
    }
    if (ends_with_m11_ext(path))
        return LoadProjectM11FromPath(path);
    if (ends_with_m11cube_ext(path))
        return LoadHyperspectralCubeFromPath(path);
    if (ends_with_m11tpl_ext(path))
        return ApplyTemplateFileFromPath(path);

    mt::SampleDescriptor desc;
    desc.path = path;
    desc.label = label.empty() ? mt::filename_of(path) : label;
    desc.is_synth = false;
    return LoadSampleDescriptor(desc);
}

bool CPortableMainFrame::ApplyTemplateFileFromPath(const std::wstring& path)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，请先解锁后再套用模板";
        UpdateStatusBarWidgets();
        return false;
    }

    m11::tpl::ReportTemplate tpl;
    if (!m11::tpl::LoadTemplateM11tpl(path, tpl))
        return false;

    PushUndoSnapshot(L"套用报告模板");
    m11::tpl::ApplyTemplateToViewState(tpl, m_ops, m_pipeCfg, m_viewState);
    m_pipeCfg.vol_smr1_pct = m_viewState.vol_smr1_pct;
    m_pipeCfg.vol_smr2_pct = m_viewState.vol_smr2_pct;
    m_viewState.afm_force_cfg = m_pipeCfg.afm_force_cfg;
    m_viewState.fiber_cfg = m_pipeCfg.fiber_cfg;
    m_viewState.thickness_cfg = m_pipeCfg.thickness_cfg;
    m_viewState.force_vol_cfg = m_pipeCfg.force_vol_cfg;
    m_viewState.tomo_cfg = m_pipeCfg.tomo_cfg;
    m_viewState.page_bg_color = (m_viewState.bg_mode == 1)
                              ? RGB(240, 244, 248)
                              : (m_viewState.bg_mode == 2 ? RGB(18, 42, 60) : RGB(255, 255, 255));
    m_tolParams.enabled = tpl.tol_enabled;
    m_tolParams.param_idx = (std::clamp)(tpl.tol_param_idx, 0, mt::kParamCount - 1);
    m_tolParams.min_val = tpl.tol_min;
    m_tolParams.max_val = tpl.tol_max;

    m_statusTip = L"已套用报告模板: " + (tpl.title.empty() ? mt::filename_of(path) : tpl.title);
    ExecutePipeline();
    if (m_wndView.IsAutoFitZoom())
        m_wndView.ApplyAutoFitZoomNow();
    SyncAllPanes();
    UpdateFrameTitle();
    UpdateStatusBarWidgets();
    m_wndView.RefreshCanvas();
    return true;
}

bool CPortableMainFrame::LoadHyperspectralCubeFromPath(const std::wstring& path)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，请先解锁后再加载高光谱立方体";
        UpdateStatusBarWidgets();
        return false;
    }

    m11::hyper::HyperspectralCube cube;
    if (!m11::hyper::LoadHyperspectralCube(path, cube) || cube.empty())
        return false;

    const bool wasEmpty = m_baseGrid.empty();
    if (!wasEmpty)
        PushUndoSnapshot(L"加载高光谱立方体");

    m_viewState.hyper_cube = std::move(cube);
    if (wasEmpty)
    {
        m_baseGrid = m11::hyper::BuildBandMapGrid(
            m_viewState.hyper_cube,
            m_viewState.hyper_cube.band_lo,
            m_viewState.hyper_cube.band_hi
        );
        m_baseGridSnap = m_baseGrid.empty() ? nullptr : std::make_shared<mt::StudiableGrid>(m_baseGrid);
        m_ops.clear();
        m_undoStack.Clear();
        if (!m_baseGrid.empty())
        {
            const double spanX = (std::max)(m_baseGrid.nx * m_baseGrid.dx_um, 1.0);
            m_pipeCfg.iso_cutoff_um = (std::max)(m_baseGrid.dx_um * 16.0, spanX / 5.0);
            ExecutePipeline();
        }
    }

    FocusOrInsertStudyFrame(15, 0, L"", false);
    m_statusTip = L"已加载高光谱数据立方体: " + mt::filename_of(path);
    RecordUserMruIfAllowed(path);
    UpdateFrameTitle();
    UpdateStatusBarWidgets();
    return true;
}

bool CPortableMainFrame::SaveProjectM11ToPath(const std::wstring& path)
{
    m11::project::PortableProjectData proj;
    proj.base_grid = m_baseGrid;
    proj.ops = m_ops;
    proj.redo_ops.clear();
    proj.user_vars = m_userVars;
    proj.pipe_cfg = m_pipeCfg;
    proj.tol_enabled = m_tolParams.enabled;
    proj.tol_param_idx = m_tolParams.param_idx;
    proj.tol_min = m_tolParams.min_val;
    proj.tol_max = m_tolParams.max_val;

    m_viewState.applied_ops_snapshot = m_ops;
    m_viewState.custom_vars_snapshot = m_userVars;
    m_viewState.tol_enabled = m_tolParams.enabled;
    m_viewState.tol_param_idx = (std::clamp)(m_tolParams.param_idx, 0, mt::kParamCount - 1);
    m_viewState.tol_min = m_tolParams.min_val;
    m_viewState.tol_max = m_tolParams.max_val;
    m_viewState.save_current_page_state();
    proj.view_state = m_viewState;

    return m11::project::SaveProjectM11(path, proj);
}

bool CPortableMainFrame::LoadProjectM11FromPath(const std::wstring& path)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，请先解锁后再打开工程";
        UpdateStatusBarWidgets();
        return false;
    }

    m11::project::PortableProjectData proj;
    if (!m11::project::LoadProjectM11(path, proj))
        return false;

    m_baseGrid = std::move(proj.base_grid);
    m_baseGridSnap = m_baseGrid.empty() ? nullptr : std::make_shared<mt::StudiableGrid>(m_baseGrid);
    m_ops = std::move(proj.ops);
    m_undoStack.Clear();
    m_userVars = std::move(proj.user_vars);
    m_pipeCfg = proj.pipe_cfg;
    m_tolParams.enabled = proj.tol_enabled;
    m_tolParams.param_idx = (std::clamp)(proj.tol_param_idx, 0, mt::kParamCount - 1);
    m_tolParams.min_val = proj.tol_min;
    m_tolParams.max_val = proj.tol_max;

    if (!m_baseGrid.empty())
    {
        mt::execute_pipeline(m_baseGrid, m_ops, m_cppDll, m_pipeCfg, m_curGrid, m_results);
        RefreshCurGridZBounds();

        std::vector<mt::CustomUserVar> prevVars;
        prevVars.reserve(m_userVars.size());
        for (auto& v : m_userVars)
        {
            double newVal = 0.0;
            std::wstring err;
            if (mt::eval_result_expression(v.expr, m_results.all41, prevVars, newVal, err))
                v.value = newVal;
            else
                v.value = std::numeric_limits<double>::quiet_NaN();
            prevVars.push_back(v);
        }
    }
    else
    {
        m_curGrid = mt::StudiableGrid{};
        m_results = mt::MetrologyResults{};
    }

    const uint64_t nextRev = (std::max)(m_viewState.grid_revision, proj.view_state.grid_revision) + 1;
    m_viewState = std::move(proj.view_state);
    m_viewState.grid_revision = nextRev;
    m_viewState.ensure_initial_page();
    m_pipeCfg.vol_smr1_pct = m_viewState.vol_smr1_pct;
    m_pipeCfg.vol_smr2_pct = m_viewState.vol_smr2_pct;
    m_viewState.afm_force_cfg = m_pipeCfg.afm_force_cfg;
    m_viewState.fiber_cfg = m_pipeCfg.fiber_cfg;
    m_viewState.thickness_cfg = m_pipeCfg.thickness_cfg;
    m_viewState.force_vol_cfg = m_pipeCfg.force_vol_cfg;
    m_viewState.tomo_cfg = m_pipeCfg.tomo_cfg;
    m_isDirty = false;
    m_statusTip = L"已加载多页工程: " + mt::filename_of(path);
    RecordUserMruIfAllowed(path);
    UpdateFrameTitle();
    SyncAllPanes();
    m_wndView.RefreshCanvas();
    return true;
}

void CPortableMainFrame::RecordUserMruIfAllowed(const std::wstring& path)
{
    if (m_suppressMruWrite || theApp.IsSelfTestMode() || path.empty())
        return;
    m11::ui::RecordPortableMruEntry(path, 15);
}

void CPortableMainFrame::PromptSaveProjectM11()
{
    std::wstring defName = m_baseGrid.name.empty() ? L"MountainsLab_Project.m11" : m_baseGrid.name;
    if (!ends_with_m11_ext(defName))
    {
        const size_t dot = defName.find_last_of(L'.');
        if (dot != std::wstring::npos && dot > 0)
            defName = defName.substr(0, dot);
        defName += L".m11";
    }

    CFileDialog dlg(
        FALSE, _T("m11"), defName.c_str(),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("MountainsLab 多页工程 (*.m11)|*.m11|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring path = dlg.GetPathName().GetString();
        if (SaveProjectM11ToPath(path))
        {
            m_isDirty = false;
            m_statusTip = L"已保存工程文档: " + mt::filename_of(path);
            RecordUserMruIfAllowed(path);
            UpdateFrameTitle();
        }
        else
        {
            m_statusTip = L"保存工程文档失败";
        }
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::PromptOpenProjectM11()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定 — 请先解除锁定";
        UpdateStatusBarWidgets();
        return;
    }

    CFileDialog dlg(
        TRUE, _T("m11"), nullptr,
        OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("MountainsLab 多页工程 (*.m11)|*.m11|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring path = dlg.GetPathName().GetString();
        if (!LoadProjectM11FromPath(path))
        {
            m_statusTip = L"打开工程文档失败: " + mt::filename_of(path);
            UpdateStatusBarWidgets();
        }
    }
}

void CPortableMainFrame::ExecutePipeline()
{
    if (m_baseGrid.empty())
        return;

    m_pipeCfg.cut_x0 = m_viewState.cut_x0;
    m_pipeCfg.cut_y0 = m_viewState.cut_y0;
    m_pipeCfg.cut_x1 = m_viewState.cut_x1;
    m_pipeCfg.cut_y1 = m_viewState.cut_y1;
    m_pipeCfg.cartesian_y_up = (m_viewState.layout_mode == 3);
    m_pipeCfg.vol_smr1_pct = m_viewState.vol_smr1_pct;
    m_pipeCfg.vol_smr2_pct = m_viewState.vol_smr2_pct;

    mt::execute_pipeline(m_baseGrid, m_ops, m_cppDll, m_pipeCfg, m_curGrid, m_results);
    RefreshCurGridZBounds();
    m_results.lead_twist_study.lead32_active =
        (m_results.lead_twist_study.valid &&
         m_results.lead_twist_study.anisotropy_ratio >= 0.25 &&
         m_results.lead_twist_study.dt_um > 1e-9);
    {
        const bool sourceChanged = (m_afmLoadedSourcePath != m_pipeCfg.afm_force_cfg.source_path);
        if (!m_afmForceData.valid || sourceChanged ||
            m_afmForceData.active_curve_idx != m_pipeCfg.afm_force_cfg.curve_index)
        {
            m11::spip::BuildDefaultForceCurve(m11::portable::ResolveSamplesDir(), m_pipeCfg.afm_force_cfg, m_afmForceData);
            m_afmLoadedSourcePath = m_pipeCfg.afm_force_cfg.source_path;
        }
        m_results.afm_force_study = m11::spip::AnalyzeForceCurve(m_afmForceData, m_pipeCfg.afm_force_cfg);
    }

    std::vector<mt::CustomUserVar> prevVars;
    prevVars.reserve(m_userVars.size());
    for (auto& v : m_userVars)
    {
        double newVal = 0.0;
        std::wstring err;
        if (mt::eval_result_expression(v.expr, m_results.all41, prevVars, newVal, err))
            v.value = newVal;
        else
            v.value = std::numeric_limits<double>::quiet_NaN();
        prevVars.push_back(v);
    }

    ++m_viewState.grid_revision;
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::PushOp(
    const std::string& opId,
    const std::wstring& label,
    double cutoff,
    bool waviness,
    double p1,
    double p2,
    double p3,
    bool flag1
)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法应用算子";
        UpdateStatusBarWidgets();
        return;
    }

    PushUndoSnapshot(L"应用算子: " + label);
    mt::OpRecord op;
    op.op_id = opId;
    op.label = label;
    op.cutoff_um = cutoff;
    op.waviness_band = waviness;
    op.p1 = p1;
    op.p2 = p2;
    op.p3 = p3;
    op.flag1 = flag1;
    m_ops.push_back(std::move(op));
    m_statusTip = L"已应用算子: " + label;
    ExecutePipeline();
}

m11::PortableDocSnapshot CPortableMainFrame::CaptureCurrentSnapshot(const std::wstring& label)
{
    m_viewState.applied_ops_snapshot = m_ops;
    m_viewState.custom_vars_snapshot = m_userVars;
    m_viewState.tol_enabled = m_tolParams.enabled;
    m_viewState.tol_param_idx = (std::clamp)(m_tolParams.param_idx, 0, mt::kParamCount - 1);
    m_viewState.tol_min = m_tolParams.min_val;
    m_viewState.tol_max = m_tolParams.max_val;
    m_viewState.save_current_page_state();
    if (!m_baseGridSnap && !m_baseGrid.empty())
        m_baseGridSnap = std::make_shared<mt::StudiableGrid>(m_baseGrid);

    m11::PortableDocSnapshot snap;
    snap.base_grid_ptr = m_baseGridSnap;
    snap.active_sample_idx = m_activeSampleIdx;
    snap.ops = m_ops;
    snap.user_vars = m_userVars;
    snap.pipe_cfg = m_pipeCfg;
    snap.tol_enabled = m_tolParams.enabled;
    snap.tol_param_idx = m_tolParams.param_idx;
    snap.tol_min = m_tolParams.min_val;
    snap.tol_max = m_tolParams.max_val;
    snap.view_state = m_viewState;
    snap.action_label = label;
    return snap;
}

void CPortableMainFrame::PushUndoSnapshot(const std::wstring& label)
{
    m_nudgeUndoMerged = false;
    m_undoStack.PushSnapshot(CaptureCurrentSnapshot(label));
    m_isDirty = true;
    SyncWorkflowUndoHistory();
}

void CPortableMainFrame::SyncWorkflowUndoHistory()
{
    m_paneWorkflow.SetUndoRedoHistory(
        m_undoStack.GetUndoDescriptions(16),
        m_undoStack.GetRedoDescriptions(16)
    );
}

void CPortableMainFrame::RestoreSnapshot(const m11::PortableDocSnapshot& snap)
{
    m_nudgeUndoMerged = false;
    if (snap.base_grid_ptr && m_baseGridSnap != snap.base_grid_ptr)
    {
        m_baseGrid = *snap.base_grid_ptr;
        m_baseGridSnap = snap.base_grid_ptr;
    }
    m_activeSampleIdx = snap.active_sample_idx;
    m_ops = snap.ops;
    m_userVars = snap.user_vars;
    m_pipeCfg = snap.pipe_cfg;
    m_pipeCfg.cut_x0 = snap.view_state.cut_x0;
    m_pipeCfg.cut_y0 = snap.view_state.cut_y0;
    m_pipeCfg.cut_x1 = snap.view_state.cut_x1;
    m_pipeCfg.cut_y1 = snap.view_state.cut_y1;
    m_pipeCfg.cartesian_y_up = (snap.view_state.layout_mode == 3);
    m_pipeCfg.vol_smr1_pct = snap.view_state.vol_smr1_pct;
    m_pipeCfg.vol_smr2_pct = snap.view_state.vol_smr2_pct;
    m_pipeCfg.motif_a_um = snap.pipe_cfg.motif_a_um;
    m_pipeCfg.motif_b_um = snap.pipe_cfg.motif_b_um;
    m_pipeCfg.cd_params = snap.pipe_cfg.cd_params;
    m_pipeCfg.shell_cad_params = snap.pipe_cfg.shell_cad_params;
    m_tolParams.enabled = snap.tol_enabled;
    m_tolParams.param_idx = (std::clamp)(snap.tol_param_idx, 0, mt::kParamCount - 1);
    m_tolParams.min_val = snap.tol_min;
    m_tolParams.max_val = snap.tol_max;

    // Sync cutline/cartesian/volume flags on m_viewState before ExecutePipeline, then restore full view_state afterwards
    m_viewState.cut_x0 = snap.view_state.cut_x0;
    m_viewState.cut_y0 = snap.view_state.cut_y0;
    m_viewState.cut_x1 = snap.view_state.cut_x1;
    m_viewState.cut_y1 = snap.view_state.cut_y1;
    m_viewState.layout_mode = snap.view_state.layout_mode;
    m_viewState.vol_smr1_pct = snap.view_state.vol_smr1_pct;
    m_viewState.vol_smr2_pct = snap.view_state.vol_smr2_pct;
    m_viewState.afm_force_cfg = snap.view_state.afm_force_cfg;
    m_viewState.fiber_cfg = snap.view_state.fiber_cfg;
    m_viewState.thickness_cfg = snap.view_state.thickness_cfg;
    m_viewState.force_vol_cfg = snap.view_state.force_vol_cfg;
    m_viewState.tomo_cfg = snap.view_state.tomo_cfg;

    ExecutePipeline();

    const uint64_t nextRev = (std::max)(m_viewState.grid_revision, snap.view_state.grid_revision) + 1;
    m_viewState = snap.view_state;
    m_viewState.grid_revision = nextRev;
    m_viewState.ensure_initial_page();
    SyncAllPanes();
    UpdateFrameTitle();
    UpdateStatusBarWidgets();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::PerformUndoSteps(int steps)
{
    if (m_viewState.doc_locked || steps <= 0 || !m_undoStack.CanUndo())
        return;

    m11::PortableDocSnapshot target;
    int doneCount = 0;
    while (doneCount < steps && m_undoStack.CanUndo())
    {
        m11::PortableDocSnapshot cur = (doneCount == 0)
            ? CaptureCurrentSnapshot(L"")
            : std::move(target);
        if (!m_undoStack.Undo(std::move(cur), target))
            break;
        ++doneCount;
    }
    if (doneCount <= 0)
        return;

    const std::wstring lbl = target.action_label;
    RestoreSnapshot(target);
    if (doneCount == 1)
    {
        m_statusTip = lbl.empty() ? L"已撤销上一步操作" : (L"已撤销: " + lbl);
    }
    else
    {
        wchar_t msg[128]{};
        std::swprintf(msg, 128, L"已撤销 %d 步", doneCount);
        m_statusTip = lbl.empty() ? std::wstring(msg) : (std::wstring(msg) + L": " + lbl);
    }
    UpdateStatusBarWidgets();
}

void CPortableMainFrame::PerformRedoSteps(int steps)
{
    if (m_viewState.doc_locked || steps <= 0 || !m_undoStack.CanRedo())
        return;

    m11::PortableDocSnapshot target;
    int doneCount = 0;
    while (doneCount < steps && m_undoStack.CanRedo())
    {
        m11::PortableDocSnapshot cur = (doneCount == 0)
            ? CaptureCurrentSnapshot(L"")
            : std::move(target);
        if (!m_undoStack.Redo(std::move(cur), target))
            break;
        ++doneCount;
    }
    if (doneCount <= 0)
        return;

    const std::wstring lbl = target.action_label;
    RestoreSnapshot(target);
    if (doneCount == 1)
    {
        m_statusTip = lbl.empty() ? L"已重做操作" : (L"已重做: " + lbl);
    }
    else
    {
        wchar_t msg[128]{};
        std::swprintf(msg, 128, L"已重做 %d 步", doneCount);
        m_statusTip = lbl.empty() ? std::wstring(msg) : (std::wstring(msg) + L": " + lbl);
    }
    UpdateStatusBarWidgets();
}

LRESULT CPortableMainFrame::OnM11UndoSteps(WPARAM wParam, LPARAM /*lParam*/)
{
    PerformUndoSteps(static_cast<int>(wParam));
    return 0;
}

LRESULT CPortableMainFrame::OnM11RedoSteps(WPARAM wParam, LPARAM /*lParam*/)
{
    PerformRedoSteps(static_cast<int>(wParam));
    return 0;
}

void CPortableMainFrame::UndoOp()
{
    PerformUndoSteps(1);
}

void CPortableMainFrame::RedoOp()
{
    PerformRedoSteps(1);
}

bool CPortableMainFrame::RunStep12UndoSelfTest(std::string& outLog)
{
    auto countVisibleFrames = [](const m11::CanvasViewState& vs) -> int {
        int c = 0;
        for (const auto& f : vs.frames)
            if (f.visible) ++c;
        return c;
    };

    m_viewState.doc_locked = false;
    m_viewState.apply_template_layout(2);
    m_viewState.caliper_mode = 0;
    m_viewState.cal_c1 = 0.24;
    m_viewState.cal_c2 = 0.72;
    m_ops.clear();
    m_undoStack.Clear();
    ExecutePipeline();

    const size_t s0Ops = m_ops.size();
    const size_t s0Pages = m_viewState.pages.size();
    const int s0CurPage = m_viewState.current_page;
    const size_t s0Frames = m_viewState.frames.size();
    const int s0VisFrames = countVisibleFrames(m_viewState);
    const float s0Nx = m_viewState.frames.empty() ? 0.0f : m_viewState.frames[0].nx;
    const int s0CalMode = m_viewState.caliper_mode;
    const double s0C1 = m_viewState.cal_c1;
    const double s0C2 = m_viewState.cal_c2;

    // (a) PushOp
    PushOp("level_plane", L"平面校平 (LSPL)");
    // (b) Move active frame
    OnCanvasBeforeInteractiveChange();
    if (!m_viewState.frames.empty())
        m_viewState.frames[0].nx += 0.06f;
    OnCanvasGeometryChanged();
    // (c) Change caliper mode & coordinates
    OnCanvasBeforeInteractiveChange();
    m_viewState.caliper_mode = 1;
    m_viewState.cal_c1 = 0.31;
    m_viewState.cal_c2 = 0.69;
    OnCanvasGeometryChanged();
    // (d) Insert new page (4022)
    SendMessage(WM_COMMAND, m11::CMD_PAGE_INSERT, 0);
    // (e) Delete active frame (4014)
    SendMessage(WM_COMMAND, m11::CMD_DELETE_FRAME, 0);

    const size_t s5Ops = m_ops.size();
    const size_t s5Pages = m_viewState.pages.size();
    const int s5CurPage = m_viewState.current_page;
    const size_t s5Frames = m_viewState.frames.size();
    const int s5VisFrames = countVisibleFrames(m_viewState);
    const float s5Nx = m_viewState.frames.empty() ? 0.0f : m_viewState.frames[0].nx;
    const int s5CalMode = m_viewState.caliper_mode;
    const double s5C1 = m_viewState.cal_c1;
    const double s5C2 = m_viewState.cal_c2;

    const bool mutatedOk = (m_undoStack.UndoSize() == 5) &&
                           (s5Ops == s0Ops + 1) &&
                           (s5Pages == s0Pages + 1) &&
                           (s5CurPage != s0CurPage) &&
                           (s5VisFrames != s0VisFrames || s5Frames != s0Frames);

    // 5x Undo (4008)
    for (int i = 0; i < 5; ++i)
        SendMessage(WM_COMMAND, m11::CMD_UNDO_OP, 0);

    const bool undo5Ok = mutatedOk &&
                         !m_undoStack.CanUndo() &&
                         (m_undoStack.RedoSize() == 5) &&
                         (m_ops.size() == s0Ops) &&
                         (m_viewState.pages.size() == s0Pages) &&
                         (m_viewState.current_page == s0CurPage) &&
                         (m_viewState.frames.size() == s0Frames) &&
                         (countVisibleFrames(m_viewState) == s0VisFrames) &&
                         (!m_viewState.frames.empty() && std::abs(m_viewState.frames[0].nx - s0Nx) < 1e-6f) &&
                         (m_viewState.caliper_mode == s0CalMode) &&
                         (std::abs(m_viewState.cal_c1 - s0C1) < 1e-9) &&
                         (std::abs(m_viewState.cal_c2 - s0C2) < 1e-9);

    // 5x Redo (4009)
    for (int i = 0; i < 5; ++i)
        SendMessage(WM_COMMAND, m11::CMD_REDO_OP, 0);

    const bool redo5Ok = undo5Ok &&
                         (m_undoStack.UndoSize() == 5) &&
                         !m_undoStack.CanRedo() &&
                         (m_ops.size() == s5Ops) &&
                         (m_viewState.pages.size() == s5Pages) &&
                         (m_viewState.current_page == s5CurPage) &&
                         (m_viewState.frames.size() == s5Frames) &&
                         (countVisibleFrames(m_viewState) == s5VisFrames) &&
                         (!m_viewState.frames.empty() && std::abs(m_viewState.frames[0].nx - s5Nx) < 1e-6f) &&
                         (m_viewState.caliper_mode == s5CalMode) &&
                         (std::abs(m_viewState.cal_c1 - s5C1) < 1e-9) &&
                         (std::abs(m_viewState.cal_c2 - s5C2) < 1e-9);

    char buf[256]{};
    std::snprintf(buf, sizeof(buf), "undo5_exact=%d redo5_exact=%d s0=(ops=%zu,pg=%zu,cur=%d) s5=(ops=%zu,pg=%zu,cur=%d)",
                  undo5Ok ? 1 : 0, redo5Ok ? 1 : 0, s0Ops, s0Pages, s0CurPage, s5Ops, s5Pages, s5CurPage);
    outLog = buf;
    return undo5Ok && redo5Ok;
}

void CPortableMainFrame::EditOpAtIndex(int opIdx)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法编辑算子参数";
        UpdateStatusBarWidgets();
        return;
    }
    if (opIdx < 0 || opIdx >= static_cast<int>(m_ops.size()))
        return;

    auto& op = m_ops[static_cast<size_t>(opIdx)];
    if (op.op_id == "iso_gaussian_r" || op.op_id == "iso_gaussian_w" ||
        op.op_id == "iso_robust_gaussian_r" || op.op_id == "iso_robust_gaussian_w" ||
        op.op_id == "iso_spline_r" || op.op_id == "iso_spline_w" ||
        op.op_id == "spatial_gaussian" || op.op_id == "spatial_gaussian_5x5" ||
        op.op_id == "spatial_median" || op.op_id == "spatial_mexican_hat" ||
        op.op_id == "spatial_mexican_hat_13" || op.op_id == "fft_lowpass")
    {
        m11::ui::FilterDlgParams fp;
        fp.cutoff_um = (op.cutoff_um > 0.0) ? op.cutoff_um : m_pipeCfg.iso_cutoff_um;
        fp.kind = op_to_filter_kind(op.op_id);

        if (m11::ui::ShowFilterSettingsDlg(this, fp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑滤波算子参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            m_pipeCfg.iso_cutoff_um = fp.cutoff_um;
            apply_filter_dlg_to_op(fp, opEdit);
            m_statusTip = L"已更新算子参数: " + opEdit.label;
            ExecutePipeline();
        }
    }
    else if (op.op_id == "level_plane" || op.op_id == "level_mzpl" ||
             op.op_id == "level_3pt" || op.op_id == "level_row" ||
             op.op_id == "level_mean" || op.op_id == "level_tlspl")
    {
        m11::ui::LevelDlgParams lp;
        op_to_level_dlg(op, lp);

        if (m11::ui::ShowLevelingDlg(this, lp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑校平算子参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            apply_level_dlg_to_op(lp, opEdit, false);
            m_statusTip = L"已更新算子参数: " + opEdit.label;
            ExecutePipeline();
        }
    }
    else if (op.op_id == "fft_spectrum_filter")
    {
        const mt::StudiableGrid* pGrid = GetPreviewGrid();
        if (pGrid && !pGrid->empty())
        {
            m11::ui::FftSpectrumFilterParams fp;
            fp.mode = (std::clamp)(static_cast<int>(std::llround(op.p1)), 0, 3);
            fp.lambda1_um = (op.cutoff_um > 0.0) ? op.cutoff_um : 80.0;
            fp.lambda2_um = (op.p2 > 0.0) ? op.p2 : 20.0;
            fp.angle_deg = op.p3;
            fp.wedge_half_deg = (op.aux_p1 > 0.5) ? op.aux_p1 : 25.0;
            if (m11::ui::ShowFftSpectrumFilterDlg(this, *pGrid, fp))
            {
                PushUndoSnapshot(L"编辑 FFT 频谱掩膜滤波");
                auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
                opEdit.p1 = static_cast<double>(fp.mode);
                opEdit.cutoff_um = fp.lambda1_um;
                opEdit.p2 = fp.lambda2_um;
                opEdit.p3 = fp.angle_deg;
                opEdit.aux_p1 = fp.wedge_half_deg;
                m_statusTip = L"已更新 FFT 频谱滤波参数";
                ExecutePipeline();
            }
        }
    }
    else if (op.op_id == "spatial_custom_kernel")
    {
        const mt::StudiableGrid* pGrid = GetPreviewGrid();
        if (pGrid && !pGrid->empty())
        {
            m11::ui::SpatialFilterDlgParams sp;
            sp.preset_idx = 5;
            sp.kernel.valid = (op.aux_nx >= 3 && op.aux_ny >= 3 &&
                               op.aux_z_um.size() == static_cast<size_t>(op.aux_nx) * static_cast<size_t>(op.aux_ny));
            sp.kernel.name = op.aux_name.empty() ? op.label : op.aux_name;
            sp.kernel.kx = op.aux_nx;
            sp.kernel.ky = op.aux_ny;
            sp.kernel.divider = (std::abs(op.p1) > 1e-12) ? op.p1 : 1.0;
            sp.kernel.weights = op.aux_z_um;
            if (m11::ui::ShowSpatialFilterDlg(this, *pGrid, sp) && sp.kernel.valid)
            {
                PushUndoSnapshot(L"编辑空间卷积核参数");
                auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
                opEdit.label = sp.kernel.name.empty() ? L"自定义空间核滤波" : sp.kernel.name;
                opEdit.p1 = sp.kernel.divider;
                opEdit.aux_nx = sp.kernel.kx;
                opEdit.aux_ny = sp.kernel.ky;
                opEdit.aux_name = sp.kernel.name;
                opEdit.aux_z_um = std::move(sp.kernel.weights);
                m_statusTip = L"已更新空间卷积核: " + opEdit.label;
                ExecutePipeline();
            }
        }
    }
    else if (op.op_id == "rot270" || op.op_id == "rotate_ccw90" || op.op_id == "rot90")
    {
        PushUndoSnapshot(L"切换旋转方向");
        auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
        if (opEdit.op_id == "rot90")
        {
            opEdit.op_id = "rot270";
            opEdit.label = L"逆时针旋转 90°";
        }
        else
        {
            opEdit.op_id = "rot90";
            opEdit.label = L"顺时针旋转 90°";
        }
        m_statusTip = L"已切换旋转算子: " + opEdit.label;
        ExecutePipeline();
    }
    else if (op.op_id == "form_poly2" || op.op_id == "form_poly3" ||
             op.op_id == "form_sphere" || op.op_id == "form_cylinder" ||
             op.op_id == "form_cone" || op.op_id == "form_asphere")
    {
        m11::ui::LevelDlgParams lp;
        op_to_level_dlg(op, lp);
        if (m11::ui::ShowFormRemovalDlg(this, lp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑去形状算子参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            apply_level_dlg_to_op(lp, opEdit, true);
            m_statusTip = L"已更新算子参数: " + opEdit.label;
            ExecutePipeline();
        }
    }
    else if (op.op_id == "threshold")
    {
        m11::ui::ThreshDlgParams tp;
        tp.low_pct = (op.p1 >= 0.0) ? op.p1 : 1.0;
        tp.high_pct = (op.p2 > op.p1) ? op.p2 : 99.0;
        tp.set_nmp = op.flag1;
        if (m11::ui::ShowThresholdDlg(this, tp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑阈值截断参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            opEdit.p1 = tp.low_pct;
            opEdit.p2 = tp.high_pct;
            opEdit.flag1 = tp.set_nmp;
            m_statusTip = L"已更新阈值截断参数";
            ExecutePipeline();
        }
    }
    else if (op.op_id == "z_scale_offset")
    {
        m11::ui::ZScaleDlgParams zp;
        zp.scale_z = (op.p1 != 0.0) ? op.p1 : 1.0;
        zp.offset_um = op.p2;
        zp.zero_min = op.flag1;
        zp.invert_z = (zp.scale_z < 0.0);
        if (zp.invert_z) zp.scale_z = std::abs(zp.scale_z);
        if (m11::ui::ShowZScaleOffsetDlg(this, zp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑 Z 缩放/偏移参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            opEdit.p1 = zp.invert_z ? -zp.scale_z : zp.scale_z;
            opEdit.p2 = zp.offset_um;
            opEdit.flag1 = zp.zero_min;
            m_statusTip = L"已更新 Z 缩放/偏移参数";
            ExecutePipeline();
        }
    }
    else if (op.op_id == "resample")
    {
        m11::ui::ResampleDlgParams rp;
        rp.scale_factor = (op.p1 > 0.05) ? op.p1 : 0.5;
        rp.orig_nx = m_curGrid.nx > 0 ? m_curGrid.nx : 256;
        rp.orig_ny = m_curGrid.ny > 0 ? m_curGrid.ny : 256;
        if (m11::ui::ShowResampleDlg(this, rp))
        {
            PushUndoSnapshot(L"编辑重采样参数");
            m_ops[static_cast<size_t>(opIdx)].p1 = rp.scale_factor;
            m_statusTip = L"已更新重采样倍率";
            ExecutePipeline();
        }
    }
    else if (op.op_id == "extract_roi")
    {
        m11::ui::RoiDlgParams roi;
        roi.x0_pct = op.p1;
        roi.y0_pct = op.p2;
        roi.w_pct = (op.p3 > 1.0) ? op.p3 : 50.0;
        roi.h_pct = (op.cutoff_um > 1.0) ? op.cutoff_um : 50.0;
        roi.orig_nx = m_curGrid.nx > 0 ? m_curGrid.nx : 256;
        roi.orig_ny = m_curGrid.ny > 0 ? m_curGrid.ny : 256;
        if (m11::ui::ShowExtractRoiDlg(this, roi, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑 ROI 参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            opEdit.p1 = roi.x0_pct;
            opEdit.p2 = roi.y0_pct;
            opEdit.p3 = roi.w_pct;
            opEdit.cutoff_um = roi.h_pct;
            m_statusTip = L"已更新 ROI 提取区域";
            ExecutePipeline();
        }
    }
    else if (op.op_id == "tip_deconv")
    {
        m11::ui::TipDeconvDlgParams td;
        td.conical = op.flag1;
        td.radius_um = (op.p1 > 0.0) ? op.p1 : 2.0;
        td.half_angle_deg = (op.p2 > 0.0) ? op.p2 : 35.0;
        if (m11::ui::ShowTipDeconvDlg(this, td, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑探针去卷积参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            opEdit.flag1 = td.conical;
            opEdit.p1 = td.radius_um;
            opEdit.p2 = td.half_angle_deg;
            opEdit.label = td.conical ? L"圆锥探针去卷积" : L"球形探针去卷积";
            m_statusTip = L"已更新探针去卷积参数";
            ExecutePipeline();
        }
    }
    else if (op.op_id == "morph_open" || op.op_id == "morph_close")
    {
        m11::ui::MorphFilterDlgParams mp;
        mp.is_closing = (op.op_id == "morph_close");
        mp.radius_px = (op.p1 >= 1.0) ? op.p1 : 2.0;
        if (m11::ui::ShowMorphFilterDlg(this, mp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑形态学滤波参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            opEdit.op_id = mp.is_closing ? "morph_close" : "morph_open";
            opEdit.label = mp.is_closing ? L"形态学闭运算" : L"形态学开运算";
            opEdit.p1 = mp.radius_px;
            m_statusTip = L"已更新形态学滤波参数";
            ExecutePipeline();
        }
    }
    else if (op.op_id == "bandpass_iso")
    {
        m11::ui::BandpassDlgParams bp;
        bp.short_cutoff_um = (op.p1 > 0.0) ? op.p1 : 8.0;
        bp.long_cutoff_um = (op.p2 > bp.short_cutoff_um) ? op.p2 : 80.0;
        if (m11::ui::ShowBandpassDlg(this, bp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"编辑 ISO 带通参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            opEdit.p1 = bp.short_cutoff_um;
            opEdit.p2 = bp.long_cutoff_um;
            m_statusTip = L"已更新 ISO 带通滤波参数";
            ExecutePipeline();
        }
    }
    else if (op.op_id == "remove_outliers" || op.op_id == "outliers_remove")
    {
        const mt::StudiableGrid* pGrid = GetPreviewGrid();
        if (pGrid && !pGrid->empty())
        {
            double sk = (op.p1 > 0.1) ? op.p1 : 2.5;
            double maxSlope = (op.p2 > 1.0) ? op.p2 : 75.0;
            bool fillNmp = (op.p3 > 0.5) ? op.flag1 : true;
            if (m11::ui::ShowOutliersRemoveDlg(this, *pGrid, sk, maxSlope, fillNmp))
            {
                PushUndoSnapshot(L"编辑异常点剔除参数");
                auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
                opEdit.op_id = "remove_outliers";
                opEdit.label = L"剔除异常点与 NMP 填补";
                opEdit.p1 = sk;
                opEdit.p2 = maxSlope;
                opEdit.p3 = 1.0;
                opEdit.flag1 = fillNmp;
                m_statusTip = L"已更新异常点剔除参数";
                ExecutePipeline();
            }
        }
    }
    else if (op.op_id == "math_transform")
    {
        m11::ui::MathTransformDlgParams mtp;
        mtp.mode = (std::clamp)(static_cast<int>(std::llround(op.p1)), 0, 3);
        if (m11::ui::ShowMathTransformDlg(this, mtp))
        {
            PushUndoSnapshot(L"编辑数学变换参数");
            auto& opEdit = m_ops[static_cast<size_t>(opIdx)];
            opEdit.p1 = static_cast<double>(mtp.mode);
            static const wchar_t* kMathNames[4] = {
                L"数学变换: 高度平方 z²", L"数学变换: 梯度幅值 |∇z|", L"数学变换: 对数增强", L"数学变换: 归一化 [0,1]"
            };
            opEdit.label = kMathNames[mtp.mode];
            m_statusTip = L"已更新数学变换模式";
            ExecutePipeline();
        }
    }
    else if (op.op_id == "edit_mask")
    {
        OpenMaskEditorDialog(opIdx);
    }
    else
    {
        m_statusTip = L"算子 \"" + op.label + L"\" 为无参数操作";
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::ApplyZoomDouble(double newZoom)
{
    m_viewState.page_zoom = (std::clamp)(newZoom, 0.25, 4.0);
    UpdateStatusBarWidgets();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::ApplyZoomPercent(int zoomPct)
{
    ApplyZoomDouble(static_cast<double>((std::clamp)(zoomPct, 25, 400)) / 100.0);
}

void CPortableMainFrame::SetStudySubmode(int submode)
{
    m_viewState.study_mode = (std::clamp)(submode, 0, 2);
    for (size_t i = 0; i < m_viewState.frames.size(); ++i)
    {
        if (m_viewState.frames[i].kind == 3)
        {
            m_viewState.frames[i].study_submode = m_viewState.study_mode;
            m_viewState.frames[i].visible = true;
            m_viewState.active_frame_idx = static_cast<int>(i);
        }
    }
    for (size_t i = 0; i < m_viewState.frames.size(); ++i)
    {
        m_viewState.frames[i].selected = (static_cast<int>(i) == m_viewState.active_frame_idx);
    }
    m_viewState.sync_legacy_from_frames();
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::ToggleTheme()
{
    m_viewState.dark_theme = !m_viewState.dark_theme;
    m11::ui::GlobalDialogDarkTheme() = m_viewState.dark_theme;
    m11::portable_ui::SetPortableRibbonDarkTheme(m_wndRibbonBar, m_viewState.dark_theme);
    m11::ui::ApplyM11PortableDockingTheme(m_dockPanes, m_viewState.dark_theme);

    m_panePageViewer.SetDarkTheme(m_viewState.dark_theme);
    m_paneFileExplorer.SetDarkTheme(m_viewState.dark_theme);
    m_paneWorkflow.SetDarkTheme(m_viewState.dark_theme);
    m_paneResults.SetDarkTheme(m_viewState.dark_theme);
    m_wndWorkspace.SetDarkTheme(m_viewState.dark_theme);

    m_statusTip = m_viewState.dark_theme ? L"已切换至深色石油蓝主题" : L"已切换至浅色办公主题";
    UpdateStatusBarWidgets();
    m_wndView.RefreshCanvas();
}

bool CPortableMainFrame::IsLeftPanelVisible() const
{
    return (m_hostPageViewer.GetSafeHwnd() && m_hostPageViewer.IsVisible()) ||
           (m_hostFileExplorer.GetSafeHwnd() && m_hostFileExplorer.IsVisible());
}

void CPortableMainFrame::SetLeftPanelVisible(bool visible)
{
    if (m_hostPageViewer.GetSafeHwnd()) m_hostPageViewer.ShowPane(visible ? TRUE : FALSE, FALSE, FALSE);
    if (m_hostFileExplorer.GetSafeHwnd()) m_hostFileExplorer.ShowPane(visible ? TRUE : FALSE, FALSE, FALSE);
    AdjustDockingLayout();
    RecalcLayout();
}

bool CPortableMainFrame::IsWorkflowPanelVisible() const
{
    return m_hostWorkflow.GetSafeHwnd() && m_hostWorkflow.IsVisible();
}

void CPortableMainFrame::SetWorkflowPanelVisible(bool visible)
{
    if (m_hostWorkflow.GetSafeHwnd()) m_hostWorkflow.ShowPane(visible ? TRUE : FALSE, FALSE, FALSE);
    AdjustDockingLayout();
    RecalcLayout();
}

bool CPortableMainFrame::IsResultsPanelVisible() const
{
    return m_hostResults.GetSafeHwnd() && m_hostResults.IsVisible();
}

void CPortableMainFrame::SetResultsPanelVisible(bool visible)
{
    if (m_hostResults.GetSafeHwnd()) m_hostResults.ShowPane(visible ? TRUE : FALSE, FALSE, FALSE);
    AdjustDockingLayout();
    RecalcLayout();
}

bool CPortableMainFrame::IsRightPanelVisible() const
{
    return IsWorkflowPanelVisible() || IsResultsPanelVisible();
}

void CPortableMainFrame::SetRightPanelVisible(bool visible)
{
    if (m_hostWorkflow.GetSafeHwnd()) m_hostWorkflow.ShowPane(visible ? TRUE : FALSE, FALSE, FALSE);
    if (m_hostResults.GetSafeHwnd()) m_hostResults.ShowPane(visible ? TRUE : FALSE, FALSE, FALSE);
    AdjustDockingLayout();
    RecalcLayout();
}

bool CPortableMainFrame::IsStatusBarVisible() const
{
    return m_wndStatusBar.GetSafeHwnd() && m_wndStatusBar.IsVisible();
}

void CPortableMainFrame::SetStatusBarVisible(bool visible)
{
    if (m_wndStatusBar.GetSafeHwnd())
    {
        m_wndStatusBar.ShowPane(visible ? TRUE : FALSE, FALSE, TRUE);
        RecalcLayout();
    }
}

void CPortableMainFrame::ResetDefaultDockLayout()
{
    if (m_hostPageViewer.GetSafeHwnd()) m_hostPageViewer.ShowPane(TRUE, FALSE, FALSE);
    if (m_hostFileExplorer.GetSafeHwnd()) m_hostFileExplorer.ShowPane(TRUE, FALSE, FALSE);
    if (m_hostWorkflow.GetSafeHwnd()) m_hostWorkflow.ShowPane(TRUE, FALSE, FALSE);
    if (m_hostResults.GetSafeHwnd()) m_hostResults.ShowPane(TRUE, FALSE, FALSE);
    SetStatusBarVisible(true);
    AdjustDockingLayout();
    RecalcLayout();
    m_statusTip = L"已重置默认工作区布局";
    UpdateStatusBarWidgets();
}

void CPortableMainFrame::PromptOpenSampleFile()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定 — 请先解除锁定";
        UpdateStatusBarWidgets();
        return;
    }

    CFileDialog dlg(
        TRUE, _T("sur"), nullptr,
        OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("MountainsLab 工程、表面与网格 (*.sur;*.pro;*.mnt;*.spm;*.vk4;*.opd;*.opdx;*.nid;*.xyz;*.asc;*.sdf;*.x3p;*.stl;*.obj;*.ply;*.m11;*.m11cube;*.m11tpl;*.csv;*.txt)|*.sur;*.pro;*.mnt;*.spm;*.vk4;*.opd;*.opdx;*.nid;*.xyz;*.asc;*.sdf;*.x3p;*.stl;*.obj;*.ply;*.m11;*.m11cube;*.m11tpl;*.csv;*.txt|CAD 网格 (*.stl;*.obj;*.ply)|*.stl;*.obj;*.ply|MountainsLab 多页工程 (*.m11)|*.m11|报告模板 (*.m11tpl)|*.m11tpl|高光谱立方体 (*.m11cube)|*.m11cube|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring path = dlg.GetPathName().GetString();
        if (!LoadSampleFilePath(path, L""))
        {
            m_statusTip = L"打开文件失败: " + mt::filename_of(path);
            UpdateStatusBarWidgets();
        }
    }
}

void CPortableMainFrame::PromptSaveSurFile()
{
    if (m_curGrid.empty())
        return;

    std::wstring defName = m_curGrid.name.empty() ? L"Surface_Processed.sur" : m_curGrid.name;
    if (defName.size() < 4 || _wcsicmp(defName.c_str() + defName.size() - 4, L".sur") != 0)
        defName += L".sur";

    CFileDialog dlg(
        FALSE, _T("sur"), defName.c_str(),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("表面测量文件 (*.sur)|*.sur|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring path = dlg.GetPathName().GetString();
        if (mt::save_sur_native(path, m_curGrid))
        {
            m_isDirty = false;
            m_statusTip = L"已保存 .sur 文件: " + mt::filename_of(path);
            RecordUserMruIfAllowed(path);
            UpdateFrameTitle();
        }
        else
        {
            m_statusTip = L"保存 .sur 文件失败";
        }
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::PromptExportPdf()
{
    CFileDialog dlg(
        FALSE, _T("pdf"), _T("MountainsLab_Report.pdf"),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("PDF 计量报告 (*.pdf)|*.pdf||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring outPath = dlg.GetPathName().GetString();
        std::string diag;
        ScopedExportFlag exportGuard(m_viewState);
        if (m11::pdf::ExportDocumentPdf(outPath, m_viewState, m_curGrid, m_results, 200, &diag))
        {
            const int pages = (std::max)(1, static_cast<int>(m_viewState.pages.size()));
            m_statusTip = L"已导出多页 PDF 报告 (" + std::to_wstring(pages) + L" 页): " + mt::filename_of(outPath);
        }
        else
        {
            m_statusTip = L"导出 PDF 报告失败";
        }
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::PromptExportHtmlReport()
{
    const bool en = m11::i18n::IsEnglish();
    CFileDialog dlg(
        FALSE, _T("html"), _T("MountainsLab_Report.html"),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        en ? _T("HTML Interactive Report (*.html)|*.html||")
           : _T("HTML 交互式网页报告 (*.html)|*.html||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring outPath = dlg.GetPathName().GetString();
        std::wstring diag;
        ScopedExportFlag exportGuard(m_viewState);
        if (m11::pdf::ExportInteractiveHtmlReport(outPath, m_viewState, m_curGrid, m_results, &diag))
        {
            m_statusTip = std::wstring(m11::i18n::Tr(L"已导出 HTML 网页报告: ", L"Exported HTML report: ")) +
                          mt::filename_of(outPath);
        }
        else
        {
            m_statusTip = diag.empty()
                ? std::wstring(m11::i18n::Tr(L"导出 HTML 网页报告失败", L"Failed to export HTML report"))
                : diag;
        }
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::PromptExportPublicationSubFigures()
{
    if (m_curGrid.empty())
        return;

    const bool en = m11::i18n::IsEnglish();
    CFolderPickerDialog dlg(nullptr, OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR, this, 0);
    dlg.m_ofn.lpstrTitle = en
        ? _T("Select Output Folder for Publication Sub-Figures Pack (300-DPI PNG + Captions)")
        : _T("选择论文单框组图包输出目录 (1600×1200 高清 PNG + 双语图注)");
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring dir = dlg.GetPathName().GetString();
        std::wstring summary;
        int outCount = 0;
        ScopedExportFlag exportGuard(m_viewState);
        if (m11::pdf::ExportPublicationSubFiguresToDir(
                dir, m_viewState, m_curGrid, m_results, m_ops, &summary, &outCount) &&
            outCount > 0)
        {
            m_statusTip = std::wstring(m11::i18n::Tr(
                L"已导出论文单框组图与图注: ", L"Exported publication sub-figures & captions: ")) + dir;
        }
        else
        {
            m_statusTip = summary.empty()
                ? std::wstring(m11::i18n::Tr(L"导出论文单框组图失败", L"Failed to export publication sub-figures"))
                : summary;
        }
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::PromptExportPngImg()
{
    CFileDialog dlg(
        FALSE, _T("png"), _T("MountainsLab_Report_A4.png"),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("高清 PNG 图像 (*.png)|*.png||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring outPath = dlg.GetPathName().GetString();
        ScopedExportFlag exportGuard(m_viewState);
        if (m11::pdf::ExportPagePngHighRes(outPath, m_viewState, m_viewState.current_page, m_curGrid, m_results, 2.2))
            m_statusTip = L"已导出高清页面 PNG: " + mt::filename_of(outPath);
        else
            m_statusTip = L"导出高清 PNG 图像失败";
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::PromptExportRtfOrTxt()
{
    CFileDialog dlg(
        FALSE, _T("rtf"), _T("MountainsLab_Report.rtf"),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("RTF 富文本图文报告 (*.rtf)|*.rtf|TXT 参数报告 (*.txt)|*.txt||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring outPath = dlg.GetPathName().GetString();
        if (ends_with_ext_ci(outPath, L".txt"))
        {
            std::vector<std::wstring> opLabels;
            opLabels.reserve(m_ops.size());
            for (const auto& op : m_ops)
                opLabels.push_back(op.label);
            auto rows = m11::pdf::detail::build_export_rows_scaled(
                m_results, m_tolParams.enabled, m_tolParams.param_idx, m_tolParams.min_val, m_tolParams.max_val,
                m_viewState.display_z_in_nm
            );
            m11::pdf::detail::append_watershed_and_motif_rows(rows, m_results, m_viewState.display_z_in_nm);
            if (m11::write_summary_txt_utf8(
                    outPath, m_curGrid.name,
                    m_curGrid.nx, m_curGrid.ny, m_curGrid.dx_um, m_curGrid.dy_um, opLabels, rows))
            {
                m_statusTip = L"已导出分析报告 TXT: " + mt::filename_of(outPath);
            }
            else
            {
                m_statusTip = L"导出 TXT 失败";
            }
        }
        else
        {
            ScopedExportFlag exportGuard(m_viewState);
            if (m11::pdf::export_document_rtf(
                    outPath, m_viewState, m_curGrid, m_results, m_ops,
                    m_tolParams.enabled, m_tolParams.param_idx, m_tolParams.min_val, m_tolParams.max_val, 150))
            {
                m_statusTip = L"已导出 RTF 富文本图文报告: " + mt::filename_of(outPath);
            }
            else
            {
                m_statusTip = L"导出 RTF 图文报告失败";
            }
        }
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::PromptPrintNativeDialog()
{
    CPrintDialog dlg(FALSE, PD_ALLPAGES | PD_RETURNDC, this);
    if (dlg.DoModal() == IDOK)
    {
        HDC hPrn = dlg.GetPrinterDC();
        if (hPrn)
        {
            ScopedExportFlag exportGuard(m_viewState);
            if (m11::pdf::print_document_to_hdc(hPrn, m_viewState, m_curGrid, m_results))
                m_statusTip = L"已向打印机发送多页计量报告";
            else
                m_statusTip = L"打印输出失败";
            ::DeleteDC(hPrn);
        }
        else
        {
            m_statusTip = L"未能获取有效打印机设备上下文 (HDC)";
        }
        UpdateStatusBarWidgets();
    }
}

bool CPortableMainFrame::ExportDeliveryBundleToDir(
    const std::wstring& targetParentDir,
    const std::wstring& explicitBundleFolder,
    m11::pdf::DeliveryBundleSummary* outSummary
)
{
    m_viewState.save_current_page_state();
    ScopedExportFlag exportGuard(m_viewState);
    const m11::pdf::DeliveryBundleSummary summary = m11::pdf::ExportFullDeliveryBundle(
        targetParentDir,
        m_viewState,
        m_baseGrid,
        m_curGrid,
        m_results,
        m_ops,
        m_pipeCfg,
        m_tolParams.enabled,
        m_tolParams.param_idx,
        m_tolParams.min_val,
        m_tolParams.max_val,
        m_userVars,
        explicitBundleFolder
    );
    if (outSummary)
        *outSummary = summary;

    if (!summary.ok)
    {
        m_statusTip = L"导出全套交付数据包失败";
        UpdateStatusBarWidgets();
        return false;
    }

    wchar_t tip[256]{};
    std::swprintf(
        tip, 256,
        L"已导出全套交付数据包 (%d页PDF, %d帧PNG, 1024点剖面CSV): %ls",
        summary.page_png_count,
        summary.frame_png_count,
        mt::filename_of(summary.bundle_dir).c_str()
    );
    m_statusTip = tip;
    UpdateStatusBarWidgets();

    const wchar_t* cmdLine = ::GetCommandLineW();
    const bool isSelfTest = (cmdLine != nullptr) && (std::wcsstr(cmdLine, L"--self-test") != nullptr);
    if (!isSelfTest && GetSafeHwnd() != nullptr && ::IsWindowVisible(GetSafeHwnd()))
    {
        std::wstring msg = L"已一键生成 7 类标准计量交付数据包：\n\n";
        msg += L"输出目录: " + summary.bundle_dir + L"\n\n";
        msg += L"1. 01_Full_Report.pdf (整套多页 PDF 报告)\n";
        msg += L"2. 02_Page_*.png (" + std::to_wstring(summary.page_png_count) + L" 页 300-DPI 高清整页 PNG)\n";
        msg += L"3. 03_Frames\\*.png (" + std::to_wstring(summary.frame_png_count) + L" 帧高清研究框插图)\n";
        msg += L"4. 04_ISO_Parameters.csv (ISO 25178 / 4287 / Motif 参数表)\n";
        msg += L"5. 05_Extracted_Profile_XZ.csv (精确 1024 点提取剖面曲线)\n";
        msg += L"6. 06_Processed_Surface.sur (处理后标准 .sur 数据)\n";
        msg += L"7. 07_Project.m11 (可复现工程工程文件)\n";
        MessageBoxW(msg.c_str(), L"导出全套交付数据包完成", MB_OK | MB_ICONINFORMATION);
    }
    return true;
}

bool CPortableMainFrame::ExportCsvToPath(const std::wstring& outPath, bool exportBatchSpc)
{
    if (outPath.empty())
        return false;
    if (exportBatchSpc)
    {
        if (!m11::batch::ExportBatchSpcCsv(outPath, m_viewState.batch_spc))
            return false;
        m11::ui::dlg_detail::ensure_file_utf8_bom(outPath);
        return true;
    }
    auto rows = m11::pdf::detail::build_export_rows_scaled(
        m_results, m_tolParams.enabled, m_tolParams.param_idx, m_tolParams.min_val, m_tolParams.max_val,
        m_viewState.display_z_in_nm
    );
    m11::pdf::detail::append_watershed_and_motif_rows(rows, m_results, m_viewState.display_z_in_nm);
    if (!m11::write_params_csv_utf8(outPath, rows))
        return false;
    if (!m_userVars.empty())
    {
        std::wstring extra = L"\r\n[自定义计算变量]\r\n变量名,公式,数值,单位\r\n";
        for (const auto& uv : m_userVars)
        {
            wchar_t vbuf[64]{};
            if (std::isfinite(uv.value))
                std::swprintf(vbuf, 64, L"%.6g", uv.value);
            else
                ::wcscpy_s(vbuf, L"NaN");
            extra += m11::detail::csv_escape_field(uv.name) + L",";
            extra += m11::detail::csv_escape_field(uv.expr) + L",";
            extra += m11::detail::csv_escape_field(vbuf) + L",";
            extra += m11::detail::csv_escape_field(uv.unit) + L"\r\n";
        }
        const std::string utf8Extra = mt::wide_to_utf8(extra);
        std::ofstream ofs(outPath.c_str(), std::ios::binary | std::ios::app);
        if (ofs.good())
            ofs.write(utf8Extra.data(), static_cast<std::streamsize>(utf8Extra.size()));
    }
    m11::ui::dlg_detail::ensure_file_utf8_bom(outPath);
    return true;
}

void CPortableMainFrame::PromptExportCsv()
{
    const bool exportBatchSpc =
        m_viewState.batch_spc.active &&
        (m_viewState.active_frame_idx >= 0) &&
        (m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size())) &&
        m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].visible &&
        (m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].kind == 17);

    CFileDialog dlg(
        FALSE, _T("csv"),
        exportBatchSpc ? _T("MountainsLab_BatchSPC.csv") : _T("MountainsLab_Params41.csv"),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("CSV 参数表 (*.csv)|*.csv|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring outPath = dlg.GetPathName().GetString();
        if (ExportCsvToPath(outPath, exportBatchSpc))
        {
            m_statusTip = exportBatchSpc
                ? m11::i18n::Tr(L"已导出多样本 SPC 统计 CSV", L"Exported batch SPC CSV")
                : m11::i18n::Tr(L"已导出计量参数 CSV", L"Exported metrology parameters CSV");
        }
        else
        {
            m_statusTip = m11::i18n::Tr(L"导出 CSV 失败", L"Failed to export CSV");
        }
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::PromptExportTxt()
{
    CFileDialog dlg(
        FALSE, _T("txt"), _T("MountainsLab_Summary.txt"),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("TXT 分析摘要 (*.txt)|*.txt|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring outPath = dlg.GetPathName().GetString();
        std::vector<std::wstring> opLabels;
        opLabels.reserve(m_ops.size());
        for (const auto& op : m_ops)
            opLabels.push_back(op.label);
        auto rows = m11::pdf::detail::build_export_rows_scaled(
            m_results, m_tolParams.enabled, m_tolParams.param_idx, m_tolParams.min_val, m_tolParams.max_val,
            m_viewState.display_z_in_nm
        );
        m11::pdf::detail::append_watershed_and_motif_rows(rows, m_results, m_viewState.display_z_in_nm);
        if (m11::write_summary_txt_utf8(
                outPath, m_curGrid.name,
                m_curGrid.nx, m_curGrid.ny, m_curGrid.dx_um, m_curGrid.dy_um, opLabels, rows))
        {
            if (!m_userVars.empty())
            {
                std::wstring extra = L"\r\n[自定义计算变量]\r\n";
                extra += L"变量名        数值            单位        表达式\r\n";
                extra += L"------------------------------------------------------------------------\r\n";
                for (const auto& uv : m_userVars)
                {
                    wchar_t vbuf[64]{};
                    if (std::isfinite(uv.value))
                        std::swprintf(vbuf, 64, L"%.6g", uv.value);
                    else
                        ::wcscpy_s(vbuf, L"NaN");
                    wchar_t line[512]{};
                    std::swprintf(
                        line, 512, L"%-12ls  %-14ls  %-10ls  %ls\r\n",
                        uv.name.c_str(), vbuf, uv.unit.c_str(), uv.expr.c_str()
                    );
                    extra += line;
                }
                const std::string utf8Extra = mt::wide_to_utf8(extra);
                std::ofstream ofs(outPath.c_str(), std::ios::binary | std::ios::app);
                if (ofs.good())
                    ofs.write(utf8Extra.data(), static_cast<std::streamsize>(utf8Extra.size()));
            }
            m_statusTip = L"已导出分析报告 TXT";
        }
        else
        {
            m_statusTip = L"导出 TXT 失败";
        }
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::OpenBackstageDialog()
{
    std::vector<std::wstring> recents;
    recents.reserve(m_samples.size());
    for (const auto& s : m_samples)
        recents.push_back(s.path.empty() ? s.label : s.path);

    const std::vector<std::wstring> mruList = m11::ui::LoadPortableMruList(15);
    std::wstring selectedMruPath;
    int actionCmd = 0;
    if (m11::ui::ShowPortableBackstageDlg(
            this, m_baseGrid.name, recents, m_viewState.dark_theme, actionCmd, &mruList, &selectedMruPath) &&
        actionCmd != 0)
    {
        if (actionCmd >= 4950 && !selectedMruPath.empty())
        {
            if (!LoadSampleFilePath(selectedMruPath, L""))
            {
                m_statusTip = m11::i18n::Tr(L"无法打开最近文档: ", L"Failed to open recent file: ") +
                              mt::filename_of(selectedMruPath);
                UpdateStatusBarWidgets();
            }
        }
        else if (static_cast<UINT>(actionCmd) == m11::portable_ui::CMD_EXPORT_HTML_REPORT)
        {
            PromptExportHtmlReport();
        }
        else if (static_cast<UINT>(actionCmd) == m11::portable_ui::CMD_EXPORT_SUBFIGURES_DIR)
        {
            PromptExportPublicationSubFigures();
        }
        else
        {
            PostMessage(WM_COMMAND, MAKEWPARAM(static_cast<UINT>(actionCmd), 0), 0);
        }
    }
}

void CPortableMainFrame::OpenLevelingDialog()
{
    m11::ui::LevelDlgParams lp;
    lp.mode = 0;
    if (m11::ui::ShowLevelingDlg(this, lp, GetPreviewGrid()))
    {
        mt::OpRecord rec;
        apply_level_dlg_to_op(lp, rec, false);
        PushOp(rec.op_id, rec.label, 0.0, false, rec.p1, rec.p2, 0.0, rec.flag1);
        if (!rec.aux_z_um.empty() && !m_ops.empty())
        {
            m_ops.back().aux_nx = rec.aux_nx;
            m_ops.back().aux_ny = rec.aux_ny;
            m_ops.back().aux_z_um = std::move(rec.aux_z_um);
            ExecutePipeline();
        }
    }
}

void CPortableMainFrame::OpenFormRemovalDialog()
{
    m11::ui::LevelDlgParams lp;
    lp.mode = 2;
    if (m11::ui::ShowFormRemovalDlg(this, lp, GetPreviewGrid()))
    {
        mt::OpRecord rec;
        apply_level_dlg_to_op(lp, rec, true);
        PushOp(rec.op_id, rec.label);
    }
}

void CPortableMainFrame::OpenFilterSettingsDialog(int preselectKind)
{
    m11::ui::FilterDlgParams fp;
    fp.kind = (std::clamp)(preselectKind, 0, 11);
    fp.cutoff_um = m_pipeCfg.iso_cutoff_um;
    if (m11::ui::ShowFilterSettingsDlg(this, fp, GetPreviewGrid()))
    {
        m_pipeCfg.iso_cutoff_um = fp.cutoff_um;
        mt::OpRecord rec;
        apply_filter_dlg_to_op(fp, rec);
        PushOp(rec.op_id, rec.label, rec.cutoff_um, rec.waviness_band);
    }
}

void CPortableMainFrame::OpenSpatialFilterDialog(int presetIdx)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法应用空间卷积核滤波";
        UpdateStatusBarWidgets();
        return;
    }
    const mt::StudiableGrid* pGrid = GetPreviewGrid();
    if (!pGrid || pGrid->empty())
        return;

    m11::ui::SpatialFilterDlgParams sp;
    sp.preset_idx = (std::clamp)(presetIdx, 0, 5);
    if (m11::ui::ShowSpatialFilterDlg(this, *pGrid, sp) && sp.kernel.valid)
    {
        PushUndoSnapshot(L"应用空间卷积核滤波");
        mt::OpRecord op;
        op.op_id = "spatial_custom_kernel";
        op.label = sp.kernel.name.empty() ? L"空间卷积核滤波" : sp.kernel.name;
        op.p1 = sp.kernel.divider;
        op.aux_nx = sp.kernel.kx;
        op.aux_ny = sp.kernel.ky;
        op.aux_name = sp.kernel.name;
        op.aux_z_um = std::move(sp.kernel.weights);
        m_ops.push_back(std::move(op));
        m_statusTip = L"已应用空间卷积核: " + m_ops.back().label;
        ExecutePipeline();
    }
}

void CPortableMainFrame::OpenFftSpectrumFilterDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法应用 FFT 频谱滤波";
        UpdateStatusBarWidgets();
        return;
    }
    const mt::StudiableGrid* pGrid = GetPreviewGrid();
    if (!pGrid || pGrid->empty())
        return;

    m11::ui::FftSpectrumFilterParams fp;
    fp.lambda1_um = (m_pipeCfg.iso_cutoff_um > 0.1) ? m_pipeCfg.iso_cutoff_um : 80.0;
    if (m11::ui::ShowFftSpectrumFilterDlg(this, *pGrid, fp))
    {
        static const wchar_t* kFftNames[4] = {
            L"FFT 频谱低通", L"FFT 频谱高通", L"FFT 频谱带阻", L"FFT 方向楔形陷波"
        };
        const int modeIdx = (std::clamp)(fp.mode, 0, 3);
        PushUndoSnapshot(L"应用 FFT 频谱掩膜滤波");
        mt::OpRecord op;
        op.op_id = "fft_spectrum_filter";
        op.label = kFftNames[modeIdx];
        op.cutoff_um = fp.lambda1_um;
        op.p1 = static_cast<double>(modeIdx);
        op.p2 = fp.lambda2_um;
        op.p3 = fp.angle_deg;
        op.aux_p1 = fp.wedge_half_deg;
        m_ops.push_back(std::move(op));
        m_statusTip = L"已应用: " + m_ops.back().label;
        ExecutePipeline();
    }
}

void CPortableMainFrame::OpenSmartFlowManagerDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法修改算子流";
        UpdateStatusBarWidgets();
        return;
    }
    m11::ui::SmartFlowManagerResult res;
    if (m11::ui::ShowSmartFlowManagerDlg(this, m_exeDir, m_ops, res))
    {
        if (res.action == m11::ui::SmartFlowAction::Run && !res.selected_ops.empty())
        {
            PushUndoSnapshot(L"运行 SmartFlow 预设流程: " + res.selected_name);
            m_ops.insert(m_ops.end(), res.selected_ops.begin(), res.selected_ops.end());
            m_statusTip = L"已执行 SmartFlow: " + res.selected_name;
            ExecutePipeline();
        }
        else if (!res.selected_name.empty())
        {
            m_statusTip = L"SmartFlow 已更新: " + res.selected_name;
            UpdateStatusBarWidgets();
        }
    }
}

void CPortableMainFrame::ApplyGlobalPrefs(const m11::ui::GlobalOpPrefs& prefs)
{
    m_globalPrefs = prefs;
    m_pipeCfg.iso_cutoff_um = (std::clamp)(prefs.default_lambda_c_um, 0.1, 10000.0);
    m_viewState.palette_idx = (std::clamp)(prefs.default_palette, 0, m11::lut::kPaletteCount - 1);
    m_viewState.colorbar.reset_for_palette(m_viewState.palette_idx);
    m_viewState.auto_robust_lut = (prefs.robust_lut_low_pct > 0.0 || prefs.robust_lut_high_pct < 100.0);
}

void CPortableMainFrame::OpenGlobalPrefsDialog()
{
    m11::ui::GlobalOpPrefs prefs = m_globalPrefs;
    const std::wstring iniPath = m11::ui::ResolveGlobalPrefsIniPath(m_exeDir);
    if (m11::ui::ShowGlobalOpPrefsDlg(this, prefs, iniPath))
    {
        ApplyGlobalPrefs(prefs);
        m_statusTip = L"已保存全局首选项并更新默认滤波/色标设置";
        ExecutePipeline();
    }
}

void CPortableMainFrame::OpenExamplesBrowserDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定 — 请先解除锁定";
        UpdateStatusBarWidgets();
        return;
    }
    std::wstring selPath;
    int synthKind = -1;
    if (m11::ui::ShowExamplesBrowserDlg(this, m_samples, selPath, &synthKind))
    {
        if (synthKind >= 0)
        {
            mt::SampleDescriptor d;
            d.label = selPath.empty() ? L"[校准样件]" : selPath;
            d.is_synth = true;
            d.synth_kind = synthKind;
            LoadSampleDescriptor(d);
        }
        else if (!selPath.empty())
        {
            LoadSampleFilePath(selPath, mt::filename_of(selPath));
        }
    }
}

void CPortableMainFrame::OpenTrajectoryGifDialog()
{
    const mt::StudiableGrid* pGrid = GetPreviewGrid();
    if (!pGrid || pGrid->empty())
    {
        m_statusTip = L"当前无有效 3D 形貌网格";
        UpdateStatusBarWidgets();
        return;
    }
    m11::gl::Mre3DRenderParams rp;
    rp.z_data = pGrid->z_um.data();
    rp.nx = pGrid->nx;
    rp.ny = pGrid->ny;
    rp.dx_um = pGrid->dx_um;
    rp.dy_um = pGrid->dy_um;
    rp.z_amp = m_viewState.z_amp;
    rp.wireframe = m_viewState.wireframe;
    rp.palette_idx = m_viewState.palette_idx;
    rp.pal_invert = m_viewState.pal_invert;
    rp.yaw_rad = m_viewState.rot_yaw;
    rp.pitch_rad = m_viewState.rot_pitch;
    rp.zoom = m_viewState.zoom_3d;
    rp.pan_x = m_viewState.pan_3d_x;
    rp.pan_y = m_viewState.pan_3d_y;
    rp.ortho_proj = m_viewState.ortho_3d;
    rp.light_azim_deg = m_viewState.light_azim_deg;
    rp.light_elev_deg = m_viewState.light_elev_deg;
    rp.auto_robust_lut = m_viewState.auto_robust_lut;
    std::wstring gifPath;
    if (m11::ui::Show3DTrajectoryGifDlg(this, *pGrid, rp, &gifPath) && !gifPath.empty())
    {
        m_statusTip = L"已导出 3D 轨迹动画 GIF: " + mt::filename_of(gifPath);
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::ToggleUiLanguage()
{
    m11::i18n::ToggleLang();
    const bool en = m11::i18n::IsEnglish();
    m11::portable_ui::ApplyPortableRibbonLanguage(m_wndRibbonBar, en);
    m11::ui::ApplyM11PortableDockingLanguage(m_dockPanes, en);
    m_statusTip = en ? L"UI language switched to English" : L"界面语言已切换为简体中文";
    UpdateFrameTitle();
    UpdateStatusBarWidgets();
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::LoadPageSetupIni()
{
    const std::wstring iniPath = ResolvePageSetupIniPath(m_exeDir);
    std::ifstream ifs(iniPath.c_str(), std::ios::binary);
    if (!ifs.good()) return;
    std::string line;
    bool ls = m_viewState.landscape_a4;
    while (std::getline(ifs, line))
    {
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string k = line.substr(0, eq);
        const int v = std::atoi(line.substr(eq + 1).c_str());
        if (k == "PaperSize") m_viewState.paper_size = (std::clamp)(v, 0, 3);
        else if (k == "Landscape") ls = (v != 0);
        else if (k == "ShowMargins") m_viewState.show_margins = (v != 0);
        else if (k == "ShowNonprint") m_viewState.show_nonprint = (v != 0);
        else if (k == "SnapGrid") m_viewState.snap_grid = (v != 0);
    }
    m_viewState.set_page_orientation(ls);
}

void CPortableMainFrame::SavePageSetupIni() const
{
    const std::wstring iniPath = ResolvePageSetupIniPath(m_exeDir);
    std::ofstream ofs(iniPath.c_str(), std::ios::binary | std::ios::trunc);
    if (!ofs.good()) return;
    ofs << "[PageSetup]\r\n"
        << "PaperSize=" << m_viewState.paper_size << "\r\n"
        << "Landscape=" << (m_viewState.landscape_a4 ? 1 : 0) << "\r\n"
        << "ShowMargins=" << (m_viewState.show_margins ? 1 : 0) << "\r\n"
        << "ShowNonprint=" << (m_viewState.show_nonprint ? 1 : 0) << "\r\n"
        << "SnapGrid=" << (m_viewState.snap_grid ? 1 : 0) << "\r\n";
}

void CPortableMainFrame::OpenToleranceDialog(int preselectParamIdx)
{
    m11::ui::ToleranceDlgParams tolTmp = m_tolParams;
    if (preselectParamIdx >= 0 && preselectParamIdx < mt::kParamCount)
        tolTmp.param_idx = preselectParamIdx;

    if (m11::ui::ShowToleranceCalcDlg(this, tolTmp, m_results.all41))
    {
        PushUndoSnapshot(L"设置公差控制限");
        m_tolParams = tolTmp;
        ++m_viewState.grid_revision;
        m_statusTip = m_tolParams.enabled
            ? m11::i18n::Tr(L"已更新公差限判定", L"Updated tolerance QC limits")
            : m11::i18n::Tr(L"已关闭公差限判定", L"Disabled tolerance QC check");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OpenViewPropsDialog()
{
    const int vp = (std::clamp)(m_viewState.selected_vp, 0, 3);
    const bool hasActive = (m_viewState.active_frame_idx >= 0 &&
                            m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()));
    m11::ui::ViewPropsDlgParams vpParams;
    vpParams.apply_current_frame_only = hasActive;
    vpParams.ortho_3d = m_viewState.ortho_3d;
    vpParams.cutaway_3d = m_viewState.cutaway_3d;
    vpParams.show_colorbar_hist = m_viewState.colorbar_hist;
    vpParams.show_cursor = m_viewState.cursor_active;
    vpParams.show_contours_2d = m_viewState.show_contours_2d;
    vpParams.show_xy_marginals_2d = m_viewState.show_xy_marginals_2d;
    vpParams.custom_title = m11::i18n::IsEnglish()
        ? std::wstring(m11::i18n::StudyFrameTitle(vp, 0))
        : m_viewState.vp_titles[vp];
    if (hasActive)
    {
        const auto& fr = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
        vpParams.z_amp = fr.use_custom_style ? fr.custom_z_amp : m_viewState.z_amp;
        vpParams.wireframe = fr.use_custom_style ? fr.custom_wireframe : m_viewState.wireframe;
        vpParams.palette_idx = fr.use_custom_style ? fr.custom_palette_idx : m_viewState.palette_idx;
        vpParams.pal_invert = fr.use_custom_style ? fr.custom_pal_invert : m_viewState.pal_invert;
        vpParams.show_contours_2d = fr.use_custom_style ? fr.custom_contours_2d : m_viewState.show_contours_2d;
        vpParams.show_xy_marginals_2d = fr.use_custom_style ? fr.custom_xy_marginals_2d : m_viewState.show_xy_marginals_2d;
        vpParams.use_custom_axis = fr.use_custom_axis;
        vpParams.axis_z_min = fr.axis_z_min;
        vpParams.axis_z_max = fr.axis_z_max;
        vpParams.axis_xy_ticks = (fr.axis_xy_ticks >= 2) ? fr.axis_xy_ticks : 5;
        if (!fr.custom_title.empty())
            vpParams.custom_title = fr.custom_title;
        else
            vpParams.custom_title = m11::i18n::StudyFrameTitle(fr.kind, fr.study_submode);
    }
    else
    {
        vpParams.z_amp = m_viewState.z_amp;
        vpParams.wireframe = m_viewState.wireframe;
        vpParams.palette_idx = m_viewState.palette_idx;
        vpParams.pal_invert = m_viewState.pal_invert;
    }
    if (!vpParams.use_custom_axis && !m_curGrid.empty())
    {
        double zlo = 1e30, zhi = -1e30;
        for (double v : m_curGrid.z_um)
        {
            if (std::isfinite(v))
            {
                if (v < zlo) zlo = v;
                if (v > zhi) zhi = v;
            }
        }
        if (zhi > zlo)
        {
            vpParams.axis_z_min = zlo;
            vpParams.axis_z_max = zhi;
        }
    }

    const std::wstring origTitle = vpParams.custom_title;
    if (m11::ui::ShowViewAxisPropsDlg(this, vpParams))
    {
        PushUndoSnapshot(L"修改视图属性");
        m_viewState.colorbar_hist = vpParams.show_colorbar_hist;
        m_viewState.cursor_active = vpParams.show_cursor;
        m_viewState.ortho_3d = vpParams.ortho_3d;
        m_viewState.cutaway_3d = vpParams.cutaway_3d;
        const bool titleEdited = !vpParams.custom_title.empty() && (vpParams.custom_title != origTitle);

        if (vpParams.apply_current_frame_only && hasActive)
        {
            auto& fr = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
            fr.use_custom_style = true;
            fr.custom_palette_idx = (std::clamp)(vpParams.palette_idx, 0, m11::lut::kPaletteCount - 1);
            fr.custom_pal_invert = vpParams.pal_invert;
            fr.custom_contours_2d = vpParams.show_contours_2d;
            fr.custom_xy_marginals_2d = vpParams.show_xy_marginals_2d;
            fr.custom_z_amp = vpParams.z_amp;
            fr.custom_wireframe = vpParams.wireframe;
            fr.use_custom_axis = vpParams.use_custom_axis;
            fr.axis_z_min = vpParams.axis_z_min;
            fr.axis_z_max = vpParams.axis_z_max;
            fr.axis_xy_ticks = (std::clamp)(vpParams.axis_xy_ticks, 2, 12);
            if (titleEdited)
                fr.custom_title = vpParams.custom_title;
        }
        else
        {
            for (auto& fr : m_viewState.frames)
            {
                fr.use_custom_style = false;
                fr.custom_contours_2d = false;
                fr.custom_xy_marginals_2d = false;
                fr.use_custom_axis = false;
            }
            const bool palChanged = (m_viewState.palette_idx != vpParams.palette_idx);
            m_viewState.z_amp = vpParams.z_amp;
            m_viewState.wireframe = vpParams.wireframe;
            m_viewState.show_contours_2d = vpParams.show_contours_2d;
            m_viewState.show_xy_marginals_2d = vpParams.show_xy_marginals_2d;
            m_viewState.palette_idx = (std::clamp)(vpParams.palette_idx, 0, m11::lut::kPaletteCount - 1);
            if (palChanged)
                m_viewState.colorbar.reset_for_palette(m_viewState.palette_idx);
            m_viewState.pal_invert = vpParams.pal_invert;
            if (titleEdited)
            {
                m_viewState.vp_titles[vp] = vpParams.custom_title;
                if (hasActive)
                    m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].custom_title = vpParams.custom_title;
            }
        }
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OpenWelcomeDialog()
{
    std::vector<std::wstring> recents;
    recents.reserve(m_samples.size());
    for (const auto& s : m_samples)
        recents.push_back(s.path.empty() ? s.label : s.path);

    int actionCmd = 0;
    if (m11::ui::ShowWelcomeTemplateDlg(this, recents, actionCmd) && actionCmd != 0)
    {
        PostMessage(WM_COMMAND, MAKEWPARAM(static_cast<UINT>(actionCmd), 0), 0);
    }
}

void CPortableMainFrame::OpenHelpQuickGuideDialog(int initialTab)
{
    m11::ui::ShowHelpQuickGuideDlg(this, initialTab);
}

void CPortableMainFrame::OpenZoomDialog()
{
    m11::ui::ZoomDlgParams zp;
    zp.custom_pct = (std::clamp)(m_viewState.page_zoom * 100.0, 25.0, 500.0);
    const int rounded = static_cast<int>(std::llround(zp.custom_pct));
    if (rounded == 200) zp.mode = 1;
    else if (rounded == 150) zp.mode = 2;
    else if (rounded == 100) zp.mode = 3;
    else if (rounded == 75) zp.mode = 4;
    else if (rounded == 50) zp.mode = 5;
    else zp.mode = 0;

    if (m11::ui::ShowZoomDlg(this, zp))
    {
        if (zp.mode == 6)
        {
            m_wndView.SetAutoFitZoom(true, 0);
            if (!m_wndView.ApplyAutoFitZoomNow() && m_wndView.GetSafeHwnd())
            {
                CRect vrc;
                m_wndView.GetClientRect(&vrc);
                ApplyZoomDouble(m_viewState.calc_fit_whole_page_zoom(vrc.Width(), vrc.Height()));
            }
        }
        else if (zp.mode == 7)
        {
            m_wndView.SetAutoFitZoom(true, 1);
            if (!m_wndView.ApplyAutoFitZoomNow() && m_wndView.GetSafeHwnd())
            {
                CRect vrc;
                m_wndView.GetClientRect(&vrc);
                ApplyZoomDouble(m_viewState.calc_fit_page_width_zoom(vrc.Width(), vrc.Height()));
            }
        }
        else
        {
            m_wndView.SetAutoFitZoom(false);
            ApplyZoomDouble(zp.custom_pct / 100.0);
        }
    }
}

void CPortableMainFrame::OpenPageSetupDialog()
{
    if (m_viewState.doc_locked)
        return;

    m11::ui::PageSetupDlgParams pp;
    pp.paper_size = (std::clamp)(m_viewState.paper_size, 0, 3);
    pp.landscape = m_viewState.landscape_a4;
    pp.show_margins = m_viewState.show_margins;
    pp.show_nonprint = m_viewState.show_nonprint;
    pp.snap_grid = m_viewState.snap_grid;

    if (m11::ui::ShowPageSetupDlg(this, pp))
    {
        PushUndoSnapshot(L"页面设置");
        m_viewState.paper_size = (std::clamp)(pp.paper_size, 0, 3);
        m_viewState.set_page_orientation(pp.landscape);
        m_viewState.show_margins = pp.show_margins;
        m_viewState.show_nonprint = pp.show_nonprint;
        m_viewState.snap_grid = pp.snap_grid;
        if (m_wndView.IsAutoFitZoom())
            m_wndView.ApplyAutoFitZoomNow();
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OpenPortableEngineStatusDialog()
{
    const std::wstring glWide = utf8_to_wide_local(m11::gl::GetGlDiagnosticsSummary());
    m11::ui::ShowPortableEngineStatusDlg(
        this,
        m_cppDll,
        m_curGrid,
        glWide,
        m11::gl::ResolveDefaultMreMediaPath()
    );
}

void CPortableMainFrame::OpenPortableAboutDialog()
{
    m11::ui::ShowPortableAboutDlg(this);
}

void CPortableMainFrame::OpenProductConfigDialog()
{
    if (m11::ui::ShowProductConfigDlg(this, m_productConfig, true))
    {
        m11::product::SaveProductConfigIni(m_exeDir, m_productConfig);
        const auto& prod = m11::product::GetProductInfo(m_productConfig.selected_product_idx);
        const std::wstring prodName = (prod.full_name && prod.full_name[0])
                                    ? prod.full_name
                                    : L"MountainsLab\x00AE Premium";
        m_statusTip = L"已切换产品级别: " + prodName + L" 11 便携专业版";
        UpdateFrameTitle();
        UpdateStatusBarWidgets();
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OpenCdTrenchDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法修改 SEMI P47 CD/Trench 分析参数";
        UpdateStatusBarWidgets();
        return;
    }

    const mt::StudiableGrid* pGrid = GetPreviewGrid();
    if (!pGrid || pGrid->empty())
    {
        m_statusTip = m11::i18n::Tr(L"当前无有效形貌数据，无法执行 SEMI P47 CD/Trench 分析", L"No valid surface data for SEMI P47 CD/Trench analysis");
        UpdateStatusBarWidgets();
        return;
    }

    m11::cdtrench::CdTrenchParams cdParams = m_pipeCfg.cd_params;
    if (m11::ui::ShowCdTrenchDlg(this, *pGrid, cdParams))
    {
        PushUndoSnapshot(L"SEMI P47 临界尺寸与沟槽分析");
        m_pipeCfg.cd_params = cdParams;
        m_statusTip = m11::i18n::Tr(L"已完成 SEMI P47 临界尺寸与沟槽分析 (CD / SWA / LER / LWR)", L"SEMI P47 CD / Trench analysis complete (CD / SWA / LER / LWR)");
        ExecutePipeline();
        FocusOrInsertStudyFrame(22, 0);
    }
}

void CPortableMainFrame::AutoPopulateNominalCadForPath(const std::wstring& loadedPath)
{
    const std::wstring ext = lower_ext_of(loadedPath);
    if (ext != L".stl" && ext != L".obj" && ext != L".ply")
        return;

    if (!m_pipeCfg.shell_cad_params.nominal_path.empty() &&
        m11::portable::FileExistsW(m_pipeCfg.shell_cad_params.nominal_path))
        return;

    const size_t sl = loadedPath.find_last_of(L"\\/");
    if (sl == std::wstring::npos)
        return;

    const std::wstring nomCandidate = loadedPath.substr(0, sl + 1) + L"Turbine_Blade_Nominal.stl";
    if (m11::portable::FileExistsW(nomCandidate))
    {
        m_pipeCfg.shell_cad_params.nominal_path = nomCandidate;
        m_pipeCfg.shell_cad_params.nominal_mode = 0;
    }
}

void CPortableMainFrame::OpenShellCadDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法修改 Free-form Shell / CAD 比对参数", L"Document is locked — cannot modify Shell / CAD compare parameters");
        UpdateStatusBarWidgets();
        return;
    }

    const mt::StudiableGrid* pGrid = GetPreviewGrid();
    if (!pGrid || pGrid->empty())
    {
        m_statusTip = m11::i18n::Tr(L"当前无有效形貌或网格数据，无法执行 CAD 比对", L"No valid surface or mesh data for CAD comparison");
        UpdateStatusBarWidgets();
        return;
    }

    m11::shellcad::ShellCadParams cadParams = m_pipeCfg.shell_cad_params;
    if (m11::ui::ShowShellCadCompareDlg(this, *pGrid, cadParams))
    {
        PushUndoSnapshot(L"Shell / CAD 自由曲面偏差比对");
        m_pipeCfg.shell_cad_params = cadParams;
        m_statusTip = m11::i18n::Tr(L"已完成 Free-form Shell / CAD 全场偏差比对", L"Free-form Shell / CAD deviation comparison complete");
        ExecutePipeline();
        FocusOrInsertStudyFrame(23, 0);
    }
}

void CPortableMainFrame::OpenSem3DReconDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法执行 SEM 四象限 3D 重建", L"Document is locked — cannot run SEM 4-quadrant 3D reconstruction");
        UpdateStatusBarWidgets();
        return;
    }

    mt::StudiableGrid outReconGrid;
    if (m11::ui::ShowSem3DReconDlg(this, m_sem3dParams, outReconGrid) && !outReconGrid.empty())
    {
        PushUndoSnapshot(L"SEM 四象限光度立体三维重建");
        m_baseGrid = std::move(outReconGrid);
        m_baseGridSnap = std::make_shared<mt::StudiableGrid>(m_baseGrid);
        m_ops.clear();
        const double spanX = (std::max)(m_baseGrid.nx * m_baseGrid.dx_um, 1.0);
        m_pipeCfg.iso_cutoff_um = (std::max)(m_baseGrid.dx_um * 16.0, spanX / 5.0);
        m_statusTip = std::wstring(m11::i18n::Tr(L"已完成 SEM 四象限 3D 重建: ", L"SEM 3D reconstruction complete: ")) + m_baseGrid.name;
        ExecutePipeline();
    }
}

void CPortableMainFrame::OpenSemColorizeDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法修改 SEM 多相伪彩分割参数", L"Document is locked — cannot modify SEM colorize parameters");
        UpdateStatusBarWidgets();
        return;
    }

    const mt::StudiableGrid* pGrid = GetPreviewGrid();
    if (!pGrid || pGrid->empty())
    {
        m_statusTip = m11::i18n::Tr(L"当前无有效表面数据，无法执行 SEM 伪彩上色", L"No valid surface data for SEM colorization");
        UpdateStatusBarWidgets();
        return;
    }

    m11::sem::SemColorizeConfig semCfg = m_viewState.sem_color_cfg;
    if (m11::ui::ShowSemColorizeDlg(this, *pGrid, semCfg))
    {
        PushUndoSnapshot(L"SEM 多相伪彩分割上色");
        m_viewState.sem_color_cfg = semCfg;
        m_viewState.save_current_page_state();
        m_statusTip = m11::i18n::Tr(L"已完成 SEM 表面多相伪彩分割上色", L"SEM multi-phase colorization complete");
        FocusOrInsertStudyFrame(24, 0);
    }
}

bool CPortableMainFrame::IsSurfaceContextKind(int kind) noexcept
{
    switch (kind)
    {
    case 0: case 1: case 15: case 16: case 23: case 24: case 28: case 29:
        return true;
    default:
        return false;
    }
}

bool CPortableMainFrame::IsActiveFrameSurfaceContext() const
{
    if (m_viewState.active_frame_idx >= 0 &&
        m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
    {
        const auto& f = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
        if (f.visible)
            return IsSurfaceContextKind(f.kind);
    }
    return IsSurfaceContextKind(m_viewState.selected_vp);
}

bool CPortableMainFrame::TestCommandEnabledForPreview(const mt::StudiableGrid& previewGrid, bool docLocked, UINT id)
{
    class CTestCmdUI : public CCmdUI {
    public:
        BOOL enabled = TRUE;
        void Enable(BOOL bOn = TRUE) override { enabled = bOn; }
        void SetCheck(int = 1) override {}
        void SetRadio(BOOL = TRUE) override {}
        void SetText(LPCTSTR) override {}
    };
    m_curGrid = previewGrid;
    m_viewState.doc_locked = docLocked;
    CTestCmdUI cui;
    cui.m_nID = id;
    OnUpdateM11Command(&cui);
    return cui.enabled != FALSE;
}

void CPortableMainFrame::OpenAfmForceDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法修改 AFM 力-压入曲线参数", L"Document is locked — cannot modify AFM force curve parameters");
        UpdateStatusBarWidgets();
        return;
    }

    m11::spip::ForceCurveConfig fcCfg = m_pipeCfg.afm_force_cfg;
    m11::spip::ForceCurveResult fcRes;
    if (m11::ui::ShowAfmForceCurveDlg(this, m11::portable::ResolveSamplesDir(), fcCfg, fcRes))
    {
        PushUndoSnapshot(L"AFM 力-压入曲线分析");
        m_pipeCfg.afm_force_cfg = fcCfg;
        m_viewState.afm_force_cfg = fcCfg;
        m_viewState.save_current_page_state();
        m11::spip::BuildDefaultForceCurve(m11::portable::ResolveSamplesDir(), fcCfg, m_afmForceData);
        m_afmLoadedSourcePath = fcCfg.source_path;
        m_statusTip = m11::i18n::Tr(L"已完成 AFM 力-压入曲线与 DMT/Hertz/Sneddon 纳米力学拟合", L"AFM force-indentation nanomechanical fit complete");
        ExecutePipeline();
        FocusOrInsertStudyFrame(25, 0);
    }
}

void CPortableMainFrame::OpenFiberAnalysisDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法修改纤维直径与取向分析参数", L"Document is locked — cannot modify fiber analysis parameters");
        UpdateStatusBarWidgets();
        return;
    }

    const mt::StudiableGrid* pGrid = GetPreviewGrid();
    if (!pGrid || pGrid->empty())
    {
        m_statusTip = m11::i18n::Tr(L"当前无有效形貌数据，无法执行纤维直径与取向分析", L"No valid surface data for fiber diameter & orientation analysis");
        UpdateStatusBarWidgets();
        return;
    }
    if (pGrid->is_profile())
    {
        m_statusTip = m11::i18n::Tr(L"1D 轮廓不支持 2D 纤维直径与取向分析", L"1D profiles do not support 2D fiber analysis");
        UpdateStatusBarWidgets();
        return;
    }

    m11::spip::FiberAnalysisConfig fibCfg = m_pipeCfg.fiber_cfg;
    m11::spip::FiberAnalysisResult fibRes;
    if (m11::ui::ShowFiberAnalysisDlg(this, *pGrid, fibCfg, fibRes))
    {
        PushUndoSnapshot(L"纤维直径与取向分析");
        m_pipeCfg.fiber_cfg = fibCfg;
        m_viewState.fiber_cfg = fibCfg;
        m_viewState.save_current_page_state();
        m_statusTip = m11::i18n::Tr(L"已完成纤维直径分布、取向玫瑰图与孔隙率分析", L"Fiber diameter & orientation rose analysis complete");
        ExecutePipeline();
        FocusOrInsertStudyFrame(26, 0);
    }
}

void CPortableMainFrame::OpenThicknessDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法修改厚度分析参数", L"Document is locked — cannot modify thickness parameters");
        UpdateStatusBarWidgets();
        return;
    }

    const mt::StudiableGrid* pGrid = GetPreviewGrid();
    if (!pGrid || pGrid->empty())
    {
        m_statusTip = m11::i18n::Tr(L"当前无有效轮廓或表面数据，无法执行厚度分析", L"No valid profile or surface data for thickness analysis");
        UpdateStatusBarWidgets();
        return;
    }

    m11::stage22::ThicknessConfig cfg = m_pipeCfg.thickness_cfg;
    if (pGrid->studiable_type != 17 && m_pipeCfg.thickness_cfg.source_mode != 1)
    {
        cfg.nominal_thickness_um = 0.0;
    }
    m11::stage22::ThicknessStudy res;
    if (m11::ui::ShowThicknessAnalysisDlg(this, *pGrid, cfg, res))
    {
        PushUndoSnapshot(L"双轮廓厚度与间隙分析");
        m_pipeCfg.thickness_cfg = cfg;
        m_viewState.thickness_cfg = cfg;
        m_viewState.save_current_page_state();
        m_statusTip = m11::i18n::Tr(L"已完成双轮廓厚度与最小/最大间隙分析", L"Dual-profile thickness & gap analysis complete");
        ExecutePipeline();
        FocusOrInsertStudyFrame(27, 0);
    }
}

void CPortableMainFrame::OpenForceVolumeDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法修改 AFM 力阵列分析参数", L"Document is locked — cannot modify Force Volume parameters");
        UpdateStatusBarWidgets();
        return;
    }

    const std::wstring samplesDir = m11::portable::ResolveSamplesDir();
    m11::stage22::ForceVolumeConfig cfg = m_pipeCfg.force_vol_cfg;
    if (cfg.source_path.empty())
    {
        std::wstring demo = mt::find_portable_sample(L"Collagen fibril Force volume.sur");
        if (demo.empty() && !samplesDir.empty())
            demo = samplesDir + L"\\Collagen fibril Force volume.sur";
        if (m11::portable::FileExistsW(demo))
            cfg.source_path = demo;
    }

    m11::stage22::ForceVolumeStudy res;
    if (m11::ui::ShowForceVolumeDlg(this, samplesDir, cfg, res))
    {
        PushUndoSnapshot(L"AFM 力阵列纳米力学分布");
        m_pipeCfg.force_vol_cfg = cfg;
        m_viewState.force_vol_cfg = cfg;
        m_viewState.save_current_page_state();
        m_statusTip = m11::i18n::Tr(L"已完成 AFM Force Volume 杨氏模量与粘附力映射", L"AFM Force Volume modulus & adhesion map complete");
        ExecutePipeline();
        FocusOrInsertStudyFrame(28, 0);
    }
}

void CPortableMainFrame::OpenTomographyDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法修改三维层析立方体参数", L"Document is locked — cannot modify Tomography Cube parameters");
        UpdateStatusBarWidgets();
        return;
    }

    const std::wstring samplesDir = m11::portable::ResolveSamplesDir();
    m11::stage22::TomographyConfig cfg = m_pipeCfg.tomo_cfg;
    if (cfg.source_path.empty())
    {
        std::wstring demo = mt::find_portable_sample(L"EDS-FIB cube small.sur");
        if (demo.empty() && !samplesDir.empty())
            demo = samplesDir + L"\\EDS-FIB cube small.sur";
        if (m11::portable::FileExistsW(demo))
            cfg.source_path = demo;
    }

    m11::stage22::TomographyStudy res;
    if (m11::ui::ShowTomographyCubeDlg(this, samplesDir, cfg, res))
    {
        PushUndoSnapshot(L"三维多通道层析成像立方体");
        m_pipeCfg.tomo_cfg = cfg;
        m_viewState.tomo_cfg = cfg;
        m_viewState.save_current_page_state();
        m_statusTip = m11::i18n::Tr(L"已完成三维多通道层析切片与 MIP 体绘制", L"3D multi-channel tomography slicing & MIP complete");
        ExecutePipeline();
        FocusOrInsertStudyFrame(29, 0);
    }
}

void CPortableMainFrame::OnCanvasForceVolumePixelChanged(int ix, int iy)
{
    if (m_viewState.doc_locked)
        return;
    m_pipeCfg.force_vol_cfg.sel_ix = ix;
    m_pipeCfg.force_vol_cfg.sel_iy = iy;
    m_viewState.force_vol_cfg.sel_ix = ix;
    m_viewState.force_vol_cfg.sel_iy = iy;
    m_results.force_vol_study = m11::stage22::LoadAndAnalyzeForceVolume(
        m11::portable::ResolveSamplesDir(), m_pipeCfg.force_vol_cfg
    );
    wchar_t tip[128]{};
    std::swprintf(tip, 128,
                  m11::i18n::IsEnglish() ? L"Force Volume pixel (%d, %d): E=%.2f MPa"
                                         : L"Force Volume 像素 (%d, %d): E=%.2f MPa",
                  ix, iy, m_results.force_vol_study.sel_modulus_mpa);
    m_statusTip = tip;
    ++m_viewState.grid_revision;
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::OnCanvasTomographySliceChanged(int sx, int sy, int sz)
{
    if (m_viewState.doc_locked)
        return;
    m_pipeCfg.tomo_cfg.slice_x = sx;
    m_pipeCfg.tomo_cfg.slice_y = sy;
    m_pipeCfg.tomo_cfg.slice_z = sz;
    m_viewState.tomo_cfg.slice_x = sx;
    m_viewState.tomo_cfg.slice_y = sy;
    m_viewState.tomo_cfg.slice_z = sz;
    m_results.tomo_study = m11::stage22::LoadAndSliceTomographyCube(
        m11::portable::ResolveSamplesDir(), m_pipeCfg.tomo_cfg
    );
    wchar_t tip[128]{};
    std::swprintf(tip, 128,
                  m11::i18n::IsEnglish() ? L"Tomography slice: X=%d, Y=%d, Z=%d"
                                         : L"层析切片位置: X=%d, Y=%d, Z=%d",
                  sx, sy, sz);
    m_statusTip = tip;
    ++m_viewState.grid_revision;
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::OpenStudiablePropsDialog(bool readOnlyDeviceInfo)
{
    m11::ui::StudiablePropsDlgParams sp;
    sp.name = m_baseGrid.name;
    sp.filepath = m_baseGrid.filepath;
    sp.nx = m_baseGrid.nx;
    sp.ny = m_baseGrid.ny;
    sp.dx_um = m_baseGrid.dx_um;
    sp.dy_um = m_baseGrid.dy_um;
    sp.z_scale = 1.0;

    double zMin = 0.0, zMax = 0.0;
    bool hasZ = false;
    int nmpCount = 0;
    for (double v : m_baseGrid.z_um)
    {
        if (!std::isfinite(v))
        {
            ++nmpCount;
            continue;
        }
        if (!hasZ) { zMin = zMax = v; hasZ = true; }
        else
        {
            if (v < zMin) zMin = v;
            if (v > zMax) zMax = v;
        }
    }
    sp.z_min = zMin;
    sp.z_max = zMax;
    sp.nmp_count = nmpCount;

    if (m11::ui::ShowStudiablePropsDlg(this, sp, readOnlyDeviceInfo) && !readOnlyDeviceInfo && !m_viewState.doc_locked)
    {
        PushUndoSnapshot(L"修改案例材料属性");
        if (!sp.name.empty()) m_baseGrid.name = sp.name;
        if (sp.dx_um > 0.0) m_baseGrid.dx_um = sp.dx_um;
        if (sp.dy_um > 0.0) m_baseGrid.dy_um = sp.dy_um;
        if (std::isfinite(sp.z_scale) && std::abs(sp.z_scale - 1.0) > 1e-6 && sp.z_scale != 0.0)
        {
            for (double& v : m_baseGrid.z_um)
            {
                if (std::isfinite(v)) v *= sp.z_scale;
            }
        }
        m_baseGridSnap = std::make_shared<mt::StudiableGrid>(m_baseGrid);
        m_statusTip = L"已更新案例材料属性";
        ExecutePipeline();
    }
}

void CPortableMainFrame::OpenRenameStudiableDialog()
{
    if (m_viewState.doc_locked)
        return;

    std::wstring name = m_baseGrid.name;
    if (m11::ui::ShowRenameStudiableDlg(this, name) && !name.empty())
    {
        PushUndoSnapshot(L"重命名案例材料");
        m_baseGrid.name = name;
        m_baseGridSnap = std::make_shared<mt::StudiableGrid>(m_baseGrid);
        m_curGrid.name = name;
        m_statusTip = L"已重命名案例: " + name;
        UpdateFrameTitle();
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::PromptReplaceStudiable()
{
    if (m_viewState.doc_locked)
        return;

    CFileDialog dlg(
        TRUE, _T("sur"), nullptr,
        OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("表面、轮廓与 CAD 网格 (*.sur;*.pro;*.mnt;*.nid;*.x3p;*.stl;*.obj;*.ply;*.sdf;*.xyz;*.csv;*.txt)|*.sur;*.pro;*.mnt;*.nid;*.x3p;*.stl;*.obj;*.ply;*.sdf;*.xyz;*.csv;*.txt|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        const std::wstring path = dlg.GetPathName().GetString();
        mt::StudiableGrid loaded;
        if (mt::load_file_native(path, m_cppDll, loaded) && !loaded.empty())
        {
            PushUndoSnapshot(L"替换案例材料");
            m_baseGrid = std::move(loaded);
            if (m_baseGrid.name.empty()) m_baseGrid.name = mt::filename_of(path);
            if (m_baseGrid.filepath.empty()) m_baseGrid.filepath = path;
            m_baseGridSnap = std::make_shared<mt::StudiableGrid>(m_baseGrid);
            AutoPopulateNominalCadForPath(path);
            const double spanX = (std::max)(m_baseGrid.nx * m_baseGrid.dx_um, 1.0);
            if (m_pipeCfg.iso_cutoff_um <= 0.0 || m_pipeCfg.iso_cutoff_um > spanX)
                m_pipeCfg.iso_cutoff_um = (std::max)(m_baseGrid.dx_um * 16.0, spanX / 5.0);
            m_statusTip = L"已替换基础案例材料并重算流程: " + m_baseGrid.name;
            ExecutePipeline();
            UpdateFrameTitle();
        }
        else
        {
            m_statusTip = L"替换案例材料失败: 无法解析所选文件";
            UpdateStatusBarWidgets();
        }
    }
}

void CPortableMainFrame::PromptReplaceCubeOrStudiable()
{
    if (m_viewState.doc_locked)
        return;

    CFileDialog dlg(
        TRUE, _T("m11cube"), nullptr,
        OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("高光谱立方体与表面文件 (*.m11cube;*.sur;*.pro;*.mnt;*.nid;*.x3p;*.xyz;*.csv)|*.m11cube;*.sur;*.pro;*.mnt;*.nid;*.x3p;*.xyz;*.csv|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() != IDOK)
        return;

    const std::wstring path = dlg.GetPathName().GetString();
    if (ends_with_m11cube_ext(path))
    {
        LoadHyperspectralCubeFromPath(path);
        return;
    }

    mt::StudiableGrid loaded;
    if (mt::load_file_native(path, m_cppDll, loaded) && !loaded.empty())
    {
        PushUndoSnapshot(L"替换立方体/案例数据");
        m_baseGrid = std::move(loaded);
        if (m_baseGrid.name.empty()) m_baseGrid.name = mt::filename_of(path);
        if (m_baseGrid.filepath.empty()) m_baseGrid.filepath = path;
        m_baseGridSnap = std::make_shared<mt::StudiableGrid>(m_baseGrid);
        AutoPopulateNominalCadForPath(path);
        const double spanX = (std::max)(m_baseGrid.nx * m_baseGrid.dx_um, 1.0);
        if (m_pipeCfg.iso_cutoff_um <= 0.0 || m_pipeCfg.iso_cutoff_um > spanX)
            m_pipeCfg.iso_cutoff_um = (std::max)(m_baseGrid.dx_um * 16.0, spanX / 5.0);
        m_statusTip = m11::i18n::Tr(L"已替换立方体/表面数据: ", L"Replaced cube/studiable: ") + m_baseGrid.name;
        ExecutePipeline();
        UpdateFrameTitle();
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
    else
    {
        m_statusTip = m11::i18n::Tr(L"替换立方体失败: 无法解析所选文件", L"Replace cube failed: unable to parse file");
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::DeleteCurrentStudiable()
{
    if (m_viewState.doc_locked)
        return;

    if (!m_ops.empty())
    {
        PushUndoSnapshot(L"清除算子链并恢复原始案例");
        m_ops.clear();
        m_statusTip = m11::i18n::Tr(L"已清空当前案例算子链并恢复原始表面", L"Cleared operator chain & restored raw studiable");
        ExecutePipeline();
        UpdateFrameTitle();
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        return;
    }

    if (!m_baseGrid.empty())
    {
        PushUndoSnapshot(L"删除当前案例材料");
        m_baseGrid = mt::StudiableGrid{};
        m_baseGridSnap.reset();
        m_curGrid = mt::StudiableGrid{};
        m_results = mt::MetrologyResults{};
        ++m_viewState.grid_revision;
        RefreshCurGridZBounds();
        m_statusTip = m11::i18n::Tr(L"已清空当前案例材料 (可按 Ctrl+Z 撤销)", L"Cleared current studiable (Ctrl+Z to undo)");
        UpdateFrameTitle();
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::PromptExportThisStudiable()
{
    if (m_curGrid.empty())
    {
        m_statusTip = m11::i18n::Tr(L"当前没有可导出的案例材料", L"No active studiable to export");
        UpdateStatusBarWidgets();
        return;
    }

    std::wstring defName = m_curGrid.name.empty() ? L"Studiable_Export" : m_curGrid.name;
    for (auto& ch : defName)
    {
        if (ch == L'\\' || ch == L'/' || ch == L':' || ch == L'*' || ch == L'?' || ch == L'"' || ch == L'<' || ch == L'>' || ch == L'|')
            ch = L'_';
    }

    CFileDialog dlg(
        FALSE, _T("sur"), defName.c_str(),
        OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("Mountains 表面文件 (*.sur)|*.sur|XYZ 点云 (*.xyz)|*.xyz|CSV 计量表 (*.csv)|*.csv|文本矩阵 (*.txt)|*.txt||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() != IDOK)
        return;

    const std::wstring outPath = dlg.GetPathName().GetString();
    std::wstring ext;
    const size_t dotPos = outPath.find_last_of(L'.');
    if (dotPos != std::wstring::npos)
        ext = outPath.substr(dotPos);
    for (auto& c : ext)
        c = static_cast<wchar_t>(std::towlower(c));

    bool ok = false;
    if (ext == L".sur")
    {
        ok = mt::save_sur_native(outPath, m_curGrid);
    }
    else if (ext == L".csv")
    {
        ok = ExportCsvToPath(outPath, false);
    }
    else
    {
        std::ofstream ofs(outPath.c_str(), std::ios::binary);
        if (ofs)
        {
            ofs << "# MountainsLab Portable Export (" << m_curGrid.nx << "x" << m_curGrid.ny << ")\r\n";
            ofs << "# X_um\tY_um\tZ_um\r\n";
            char lineBuf[128]{};
            for (int y = 0; y < m_curGrid.ny; ++y)
            {
                const double yUm = static_cast<double>(y) * m_curGrid.dy_um;
                for (int x = 0; x < m_curGrid.nx; ++x)
                {
                    const double xUm = static_cast<double>(x) * m_curGrid.dx_um;
                    const double zUm = m_curGrid.z_um[static_cast<size_t>(y) * static_cast<size_t>(m_curGrid.nx) + static_cast<size_t>(x)];
                    if (std::isfinite(zUm))
                    {
                        std::snprintf(lineBuf, sizeof(lineBuf), "%.6f\t%.6f\t%.6f\r\n", xUm, yUm, zUm);
                    }
                    else
                    {
                        std::snprintf(lineBuf, sizeof(lineBuf), "%.6f\t%.6f\tNaN\r\n", xUm, yUm);
                    }
                    ofs << lineBuf;
                }
            }
            ok = ofs.good();
        }
    }

    if (ok)
    {
        m_statusTip = m11::i18n::Tr(L"已导出当前案例材料: ", L"Exported current studiable: ") + mt::filename_of(outPath);
    }
    else
    {
        m_statusTip = m11::i18n::Tr(L"导出案例材料失败", L"Failed to export studiable");
    }
    UpdateStatusBarWidgets();
}

void CPortableMainFrame::OpenResultCalculatorDialog()
{
    if (m_viewState.doc_locked)
        return;

    m11::ui::ResultCalcDlgParams rcp;
    if (!m_userVars.empty())
    {
        wchar_t defName[32]{};
        std::swprintf(defName, 32, L"U_Var%zu", m_userVars.size() + 1);
        rcp.var_name = defName;
    }

    if (m11::ui::ShowResultCalculatorDlg(this, rcp, m_results.all41, m_userVars))
    {
        PushUndoSnapshot(L"添加/更新自定义变量");
        mt::CustomUserVar uv;
        uv.name = rcp.var_name;
        uv.expr = rcp.expr;
        uv.unit = rcp.unit;
        uv.value = rcp.result_val;

        bool replaced = false;
        for (auto& existing : m_userVars)
        {
            if (_wcsicmp(existing.name.c_str(), uv.name.c_str()) == 0)
            {
                existing = uv;
                replaced = true;
                break;
            }
        }
        if (!replaced)
            m_userVars.push_back(std::move(uv));
        ++m_viewState.grid_revision;

        m_statusTip = replaced ? (L"已更新自定义变量: " + rcp.var_name) : (L"已添加自定义变量: " + rcp.var_name);
        SyncAllPanes();
        m_paneResults.EnsureCustomVarsVisible();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OpenHyperspectralDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法更改高光谱数据";
        UpdateStatusBarWidgets();
        return;
    }

    m11::ui::HyperspectralDlgParams p;
    p.cube = m_viewState.hyper_cube;
    p.default_cube_path = ResolvePortableSamplePath(L"Si_PMMA_Raman_Cube.m11cube");
    p.fallback_grid = GetPreviewGrid();
    if (m11::ui::ShowHyperspectralDlg(this, p) && !p.cube.empty())
    {
        PushUndoSnapshot(L"高光谱光谱库分析");
        m_viewState.hyper_cube = std::move(p.cube);
        FocusOrInsertStudyFrame(15, 0, L"", false);
        m_statusTip = L"已应用高光谱光谱库分析: " + m_viewState.hyper_cube.name;
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::OpenStitchingDialog()
{
    OpenStitchingDialogWithFiles({});
}

void CPortableMainFrame::OpenStitchingDialogWithFiles(const std::vector<std::wstring>& presetFiles)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法执行表面拼接";
        UpdateStatusBarWidgets();
        return;
    }

    m11::ui::StitchDlgParams p;
    p.default_demo_dir = ResolvePortableSamplePath(L"stitching_demo");
    p.preset_files = presetFiles;
    if (m11::ui::ShowStitchingDlg(this, p) && p.result.ok && !p.result.stitched.empty())
    {
        PushUndoSnapshot(L"多视场表面拼接");
        mt::OpRecord op;
        op.op_id = "stitch_surface";
        op.label = L"表面拼接 (" + std::to_wstring(p.cfg.rows) + L"x" + std::to_wstring(p.cfg.cols) + L")";
        op.p1 = static_cast<double>(p.cfg.rows);
        op.p2 = static_cast<double>(p.cfg.cols);
        op.p3 = p.cfg.est_overlap_pct;
        op.flag1 = p.cfg.serpentine;
        op.aux_nx = p.result.stitched.nx;
        op.aux_ny = p.result.stitched.ny;
        op.aux_dx_um = p.result.stitched.dx_um;
        op.aux_dy_um = p.result.stitched.dy_um;
        op.aux_name = p.result.stitched.name;
        op.aux_z_um = std::move(p.result.stitched.z_um);
        m_ops.push_back(std::move(op));
        m_statusTip = L"已完成多视场表面拼接";
        ExecutePipeline();
    }
}

void CPortableMainFrame::OpenSurfaceSubtractDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法执行表面减法差分";
        UpdateStatusBarWidgets();
        return;
    }

    const mt::StudiableGrid* pSurfA = GetPreviewGrid();
    if (!pSurfA || pSurfA->empty())
    {
        m_statusTip = L"当前无有效基准表面 (Surface A)";
        UpdateStatusBarWidgets();
        return;
    }

    m11::ui::SurfaceSubtractDlgParams p;
    p.default_wear_path = ResolvePortableSamplePath(L"StepHeight_AfterWear.sur");
    if (m11::ui::ShowSurfaceSubtractDlg(this, p, pSurfA) && p.result.ok && !p.result.aligned_b.empty())
    {
        PushUndoSnapshot(L"表面减法差分");
        mt::OpRecord op;
        op.op_id = "surface_subtract";
        op.label = L"表面减法差分 (A - B)";
        op.p1 = p.result.z_bias_um;
        op.p2 = p.result.shift_x_px;
        op.p3 = p.result.shift_y_px;
        op.flag1 = p.auto_align_xy;
        op.aux_nx = p.result.aligned_b.nx;
        op.aux_ny = p.result.aligned_b.ny;
        op.aux_dx_um = p.result.aligned_b.dx_um;
        op.aux_dy_um = p.result.aligned_b.dy_um;
        op.aux_name = p.result.aligned_b.name;
        op.aux_z_um = std::move(p.result.aligned_b.z_um);
        m_ops.push_back(std::move(op));
        m_statusTip = L"已完成对齐表面减法差分";
        ExecutePipeline();
    }
}

void CPortableMainFrame::OpenColocalizationDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法更改共定位叠加";
        UpdateStatusBarWidgets();
        return;
    }

    m11::ui::ColocDlgParams p;
    p.layer = m_viewState.coloc_layer;
    p.overlay_3d = m_viewState.coloc_overlay_3d;
    p.default_rgb_path = ResolvePortableSamplePath(L"StepHeight_Optical_RGB.png");
    if (m11::ui::ShowColocalizationDlg(this, p, GetPreviewGrid()))
    {
        PushUndoSnapshot(L"真彩光学共定位叠加");
        m_viewState.coloc_layer = std::move(p.layer);
        m_viewState.coloc_overlay_3d = p.overlay_3d;
        FocusOrInsertStudyFrame(16, 0, L"", false);
        m_statusTip = L"已应用真彩光学共定位叠加";
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::OpenBatchProcessDialog()
{
    OpenBatchProcessDialogWithFiles({});
}

void CPortableMainFrame::OpenBatchProcessDialogWithFiles(const std::vector<std::wstring>& presetFiles)
{
    m11::ui::BatchProcessDlgParams dp;
    dp.samples_dir = m11::portable::ResolveSamplesDir();
    dp.preset_files = presetFiles;
    dp.ops = m_ops;
    dp.cpp_dll = &m_cppDll;
    dp.pipe_cfg = m_pipeCfg;
    dp.param_idx = m_curGrid.is_profile() ? 21 : 0;
    dp.use_custom_tol = m_tolParams.enabled;
    dp.tol_min = m_tolParams.min_val;
    dp.tol_max = m_tolParams.max_val;
    dp.on_export_pdf_book = [this](const std::vector<std::wstring>& samplePaths,
                                   const std::wstring& savePdfPath,
                                   std::wstring& outStatus) -> bool {
        int pages = 0;
        ScopedExportFlag exportGuard(m_viewState);
        const bool ok = m11::pdf::ExportBatchPdfBook(
            savePdfPath, samplePaths, m_ops, m_pipeCfg, m_viewState, m_cppDll, &outStatus, &pages
        );
        m_statusTip = !outStatus.empty()
            ? outStatus
            : (ok ? (std::wstring(m11::i18n::Tr(L"已导出批处理 PDF 报告册: ", L"Exported batch PDF book: ")) + mt::filename_of(savePdfPath))
                  : std::wstring(m11::i18n::Tr(L"导出批处理 PDF 报告册失败", L"Failed to export batch PDF book")));
        UpdateStatusBarWidgets();
        return ok;
    };
    if (m11::ui::ShowBatchProcessDlg(this, dp) && dp.summary.active)
    {
        PushUndoSnapshot(L"多样本 SPC 控制图");
        m_viewState.batch_spc = std::move(dp.summary);
        FocusOrInsertStudyFrame(17, 0, L"", false);
        wchar_t tip[256]{};
        std::swprintf(
            tip, 256,
            L"已生成多样本 SPC 控制图: 均值=%.4g %s | 合格率=%.1f%% | Cpk=%.3f",
            m_viewState.batch_spc.mean,
            m_viewState.batch_spc.param_unit.c_str(),
            m_viewState.batch_spc.pass_rate_pct,
            m_viewState.batch_spc.cpk
        );
        m_statusTip = tip;
        UpdateStatusBarWidgets();
    }
}

void CPortableMainFrame::OpenMaskEditorDialog(int editOpIdx)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法编辑缺陷掩膜";
        UpdateStatusBarWidgets();
        return;
    }

    mt::StudiableGrid previewGrid;
    m11::ui::MaskEditorDlgParams mp;
    const bool isEdit = (editOpIdx >= 0 && editOpIdx < static_cast<int>(m_ops.size()));
    if (isEdit)
    {
        if (!m_baseGrid.empty())
        {
            std::vector<mt::OpRecord> prefixOps(m_ops.begin(), m_ops.begin() + editOpIdx);
            mt::MetrologyResults dummyRes;
            mt::execute_pipeline(m_baseGrid, prefixOps, m_cppDll, m_pipeCfg, previewGrid, dummyRes);
        }
        if (previewGrid.empty())
            previewGrid = m_baseGrid;

        const auto& existingOp = m_ops[static_cast<size_t>(editOpIdx)];
        if (!previewGrid.empty() &&
            existingOp.aux_nx == previewGrid.nx &&
            existingOp.aux_ny == previewGrid.ny &&
            existingOp.aux_z_um.size() == static_cast<size_t>(previewGrid.nx) * static_cast<size_t>(previewGrid.ny))
        {
            mp.mask_nmp.resize(existingOp.aux_z_um.size(), 0);
            for (size_t i = 0; i < existingOp.aux_z_um.size(); ++i)
            {
                const double v = existingOp.aux_z_um[i];
                mp.mask_nmp[i] = (!std::isfinite(v) || v <= 0.5) ? 1 : 0;
            }
        }
    }
    else
    {
        previewGrid = !m_curGrid.empty() ? m_curGrid : m_baseGrid;
    }

    if (previewGrid.empty())
    {
        m_statusTip = L"当前无活动表面网格，无法编辑掩膜";
        UpdateStatusBarWidgets();
        return;
    }

    if (m11::ui::ShowMaskEditorDlg(this, previewGrid, mp))
    {
        PushUndoSnapshot(L"编辑缺陷掩膜");

        const size_t total = static_cast<size_t>(previewGrid.nx) * static_cast<size_t>(previewGrid.ny);
        mt::OpRecord op;
        op.op_id = "edit_mask";
        op.aux_nx = previewGrid.nx;
        op.aux_ny = previewGrid.ny;
        op.aux_dx_um = previewGrid.dx_um;
        op.aux_dy_um = previewGrid.dy_um;
        op.aux_z_um.resize(total, 1.0);
        size_t maskedPts = 0;
        for (size_t i = 0; i < total; ++i)
        {
            const bool isMasked = (i < mp.mask_nmp.size()) && (mp.mask_nmp[i] != 0);
            if (isMasked)
            {
                op.aux_z_um[i] = 0.0;
                ++maskedPts;
            }
        }
        const double pct = (total > 0) ? (100.0 * static_cast<double>(maskedPts) / static_cast<double>(total)) : 0.0;
        wchar_t lbl[96]{};
        std::swprintf(lbl, 96, L"缺陷掩膜抠除 (NMP %.1f%%)", pct);
        op.label = lbl;

        if (isEdit)
            m_ops[static_cast<size_t>(editOpIdx)] = std::move(op);
        else
            m_ops.push_back(std::move(op));

        m_statusTip = L"已应用" + std::wstring(lbl);
        ExecutePipeline();
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OpenTemplateGalleryDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法套用行业模板";
        UpdateStatusBarWidgets();
        return;
    }

    m11::ui::TemplateGalleryDlgParams params;
    m_viewState.save_current_page_state();
    params.cur_ops = m_ops;
    params.cur_pipe_cfg = m_pipeCfg;
    params.cur_tol_enabled = m_tolParams.enabled;
    params.cur_tol_param_idx = m_tolParams.param_idx;
    params.cur_tol_min = m_tolParams.min_val;
    params.cur_tol_max = m_tolParams.max_val;
    params.cur_view_state = m_viewState;

    if (m11::ui::ShowTemplateGalleryDlg(this, params) && params.applied)
    {
        PushUndoSnapshot(L"套用行业报告模板");
        m11::tpl::ApplyTemplateToViewState(params.chosen_template, m_ops, m_pipeCfg, m_viewState);
        m_pipeCfg.vol_smr1_pct = m_viewState.vol_smr1_pct;
        m_pipeCfg.vol_smr2_pct = m_viewState.vol_smr2_pct;
        m_viewState.page_bg_color = (m_viewState.bg_mode == 1)
                                  ? RGB(240, 244, 248)
                                  : (m_viewState.bg_mode == 2 ? RGB(18, 42, 60) : RGB(255, 255, 255));
        m_tolParams.enabled = params.chosen_template.tol_enabled;
        m_tolParams.param_idx = (std::clamp)(params.chosen_template.tol_param_idx, 0, mt::kParamCount - 1);
        m_tolParams.min_val = params.chosen_template.tol_min;
        m_tolParams.max_val = params.chosen_template.tol_max;

        m_statusTip = L"已套用行业报告模板: " + params.chosen_template.title;
        ExecutePipeline();
        SyncAllPanes();
        UpdateFrameTitle();
        UpdateStatusBarWidgets();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OpenReportHeaderSetupDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法修改报告页眉页脚";
        UpdateStatusBarWidgets();
        return;
    }

    m11::ui::ReportHeaderDlgParams hp;
    hp.report_title = m_viewState.report_title;
    hp.lab_name = m_viewState.lab_name;
    hp.operator_name = m_viewState.operator_name;
    hp.instrument_model = m_viewState.instrument_model;
    hp.show_header_logo = m_viewState.show_header_logo;
    hp.footer_style = m_viewState.footer_style;

    if (m11::ui::ShowReportHeaderSetupDlg(this, hp))
    {
        PushUndoSnapshot(L"设置报告页眉页脚");
        m_viewState.report_title = hp.report_title;
        m_viewState.lab_name = hp.lab_name;
        m_viewState.operator_name = hp.operator_name;
        m_viewState.instrument_model = hp.instrument_model;
        m_viewState.show_header_logo = hp.show_header_logo;
        m_viewState.footer_style = (std::clamp)(hp.footer_style, 0, 2);
        m_viewState.doc_note = hp.report_title;
        m_viewState.user_info_text = hp.operator_name;
        m_statusTip = L"已更新报告页眉页脚与机构标识";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OpenMotifAnalysisDialog()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = L"文档已锁定，无法修改 ISO 12085 Motif 参数";
        UpdateStatusBarWidgets();
        return;
    }

    std::vector<double> xUm = m_results.prof_study.x_um;
    std::vector<double> zUm = m_results.prof_study.primary;
    if ((xUm.size() < 4 || zUm.size() < 4 || xUm.size() != zUm.size()) && !m_curGrid.empty())
    {
        const int yRow = m_curGrid.ny / 2;
        xUm.resize(static_cast<size_t>(m_curGrid.nx));
        zUm.resize(static_cast<size_t>(m_curGrid.nx));
        for (int x = 0; x < m_curGrid.nx; ++x)
        {
            xUm[static_cast<size_t>(x)] = static_cast<double>(x) * m_curGrid.dx_um;
            zUm[static_cast<size_t>(x)] = m_curGrid.z_um[static_cast<size_t>(yRow) * static_cast<size_t>(m_curGrid.nx) + static_cast<size_t>(x)];
        }
    }
    if (xUm.size() < 4 || zUm.size() < 4)
    {
        m_statusTip = L"当前样本点数不足，无法执行 ISO 12085 Motif 分析";
        UpdateStatusBarWidgets();
        return;
    }

    m11::ui::MotifDlgParams mp{ m_pipeCfg.motif_a_um, m_pipeCfg.motif_b_um };
    if (m11::ui::ShowMotifAnalysisDlg(this, xUm, zUm, mp))
    {
        PushUndoSnapshot(L"ISO 12085 Motif 参数");
        m_pipeCfg.motif_a_um = mp.a_limit_um;
        m_pipeCfg.motif_b_um = mp.b_limit_um;
        m_statusTip = m11::i18n::Tr(L"已应用 ISO 12085 沟纹 Motif 参数", L"ISO 12085 Motif parameters applied");
        ExecutePipeline();
        FocusOrInsertStudyFrame(21, 0);
    }
}

void CPortableMainFrame::PinCaliperOrCursorAnnotation()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法钉入页面批注", L"Document is locked — cannot pin callout");
        UpdateStatusBarWidgets();
        return;
    }

    const bool en = m11::i18n::IsEnglish();
    const int activeKind = (m_viewState.active_frame_idx >= 0 &&
                            m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
        ? m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].kind
        : -1;
    const bool is1DProfileFrame = (activeKind == 2 || activeKind == 19);

    if (m_viewState.caliper_mode == 1 && !m_curGrid.empty() && m_curGrid.ny > 1 && !is1DProfileFrame)
    {
        float midNx = 0.5f, midNy = 0.5f;
        const std::wstring txt = m11::Format2DRulerCalloutText(m_viewState, m_curGrid, en, midNx, midNy);
        PushUndoSnapshot(L"钉入 2D 测量批注");
        m11::DocAnnotation ann;
        ann.kind = 3;
        ann.text = txt;
        ann.norm_w = 0.24f;
        ann.norm_h = 0.095f;
        const float prefX = (midNx + 0.04f + ann.norm_w <= 0.96f) ? (midNx + 0.04f) : (midNx - ann.norm_w - 0.04f);
        const float prefY = (midNy - ann.norm_h - 0.04f >= 0.04f) ? (midNy - ann.norm_h - 0.04f) : (midNy + 0.04f);
        ann.norm_x = (std::clamp)(prefX, 0.03f, 0.97f - ann.norm_w);
        ann.norm_y = (std::clamp)(prefY, 0.03f, 0.97f - ann.norm_h);
        ann.target_nx = midNx;
        ann.target_ny = midNy;
        ann.bg_col = RGB(255, 250, 212);

        m_viewState.annotations.push_back(std::move(ann));
        m_viewState.selected_annot_idx = static_cast<int>(m_viewState.annotations.size()) - 1;
        m_statusTip = m11::i18n::Tr(L"已钉入 2D 测量批注", L"Pinned 2D ruler callout");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        return;
    }

    const auto& ps = m_results.prof_study;
    const bool hasProf = (ps.x_um.size() >= 2 && ps.primary.size() >= 2);
    const double xLo = hasProf ? ps.x_um.front() : 0.0;
    const double xHi = hasProf ? ps.x_um.back() : (std::max)(1.0, m_curGrid.nx * m_curGrid.dx_um);

    wchar_t txtBuf[256]{};
    if (m_viewState.caliper_mode == 1 && hasProf)
    {
        const auto m = m11::evaluate_dual_caliper(ps, m_viewState.cal_c1, m_viewState.cal_c2, xLo, xHi);
        if (m.valid)
        {
            std::swprintf(txtBuf, 256,
                          en ? L"\xD83D\xDCCC Dual Calipers\n\x0394X = %.2f \x00B5m\n\x0394Z = %.3f \x00B5m"
                             : L"\xD83D\xDCCC 双卡尺读数\n\x0394X = %.2f \x00B5m\n\x0394Z = %.3f \x00B5m",
                          m.dx_um, m.dz_um);
        }
    }
    else if (m_viewState.caliper_mode == 2 && hasProf)
    {
        const auto m = m11::evaluate_4caliper_step_groove(
            ps, m_viewState.step_a1, m_viewState.step_a2, m_viewState.step_b1, m_viewState.step_b2, xLo, xHi);
        if (m.valid)
        {
            std::swprintf(txtBuf, 256,
                          en ? L"\xD83D\xDCCC 4-Caliper Step\nStep H = %.3f \x00B5m\nGroove W = %.2f \x00B5m"
                             : L"\xD83D\xDCCC 四卡尺台阶测量\nStep H = %.3f \x00B5m\n槽宽 W = %.2f \x00B5m",
                          m.step_height_um, m.groove_width_um);
        }
    }
    else if (m_viewState.caliper_mode == 3 && hasProf)
    {
        const auto m = m11::evaluate_3pt_arc_radius(ps, m_viewState.arc_x, xLo, xHi);
        if (m.valid)
        {
            std::swprintf(txtBuf, 256,
                          en ? L"\xD83D\xDCCC 3-Point Arc Fit\nR = %.2f \x00B5m"
                             : L"\xD83D\xDCCC 三点圆弧拟合\nR = %.2f \x00B5m",
                          m.radius_um);
        }
    }

    if (txtBuf[0] == L'\0')
    {
        double cx = m_hoverX, cz = m_hoverZ;
        if (!m_hoverValid && !m_curGrid.empty())
        {
            double cy = 0.0;
            cz = mt::sample_surface_bilinear_zero_based_um(
                m_curGrid, m_viewState.cursor_norm_x, m_viewState.cursor_norm_y,
                &cx, &cy, (m_viewState.layout_mode == 3));
        }
        const double stepH = ps.step_height_um;
        const double raVal = hasProf ? ps.cut_ra : m_results.all41[21];
        std::swprintf(
            txtBuf, 256,
            en ? L"\xD83D\xDCCC Profile & Cursor\nStep H = %.3f \x00B5m | Ra = %.4f \x00B5m\nCursor X=%.2f \x00B5m, Z=%.3f \x00B5m"
               : L"\xD83D\xDCCC 剖面与光标读数\nStep H = %.3f \x00B5m | Ra = %.4f \x00B5m\n光标 X=%.2f \x00B5m, Z=%.3f \x00B5m",
            stepH, raVal, cx, cz
        );
    }

    PushUndoSnapshot(L"钉入卡尺批注");
    m11::DocAnnotation ann;
    ann.kind = 2;
    ann.text = txtBuf;
    ann.norm_w = 0.25f;
    ann.norm_h = 0.10f;
    ann.bg_col = RGB(255, 250, 212);

    float ax = 0.70f;
    float ay = 0.12f;
    if (m_viewState.active_frame_idx >= 0 &&
        m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
    {
        const auto& fr = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
        if (fr.visible)
        {
            ax = (std::clamp)(fr.nx + fr.nw - ann.norm_w - 0.02f, 0.03f, 0.73f);
            ay = (std::clamp)(fr.ny + 0.06f, 0.06f, 0.82f);
        }
    }
    const float stagger = static_cast<float>((m_viewState.annotations.size() % 4) * 0.025f);
    ann.norm_x = (std::min)(0.73f, ax);
    ann.norm_y = (std::min)(0.84f, ay + stagger);

    m_viewState.annotations.push_back(std::move(ann));
    m_viewState.selected_annot_idx = static_cast<int>(m_viewState.annotations.size()) - 1;
    m_statusTip = m11::i18n::Tr(L"已将当前测量读数钉入页面批注", L"Pinned measurement callout");
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::CopyToSystemClipboard(bool forceFullPage)
{
    const bool hasActiveFrame =
        (m_viewState.active_frame_idx >= 0) &&
        (m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size())) &&
        m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].visible;
    const bool singleActiveFrame = !forceFullPage && hasActiveFrame;
    ScopedExportFlag exportGuard(m_viewState);
    if (m11::CopyCanvasOrFrameToClipboard(GetSafeHwnd(), m_viewState, m_curGrid, m_results, singleActiveFrame))
        m_statusTip = L"已复制 300-DPI 高清图像到系统剪贴板";
    else
        m_statusTip = L"复制到系统剪贴板失败";
    UpdateStatusBarWidgets();
}

void CPortableMainFrame::FocusOrInsertStudyFrame(int kind, int submode, const std::wstring& customTitle, bool pushUndo)
{
    if (pushUndo)
        PushUndoSnapshot(L"切换/插入分析视图");
    const int idx = m_viewState.insert_or_focus_study_frame(kind, submode, customTitle, false);
    if (idx >= 0 && idx < static_cast<int>(m_viewState.frames.size()))
    {
        const auto& f = m_viewState.frames[static_cast<size_t>(idx)];
        const wchar_t* title = (!m11::i18n::IsEnglish() && !f.custom_title.empty())
            ? f.custom_title.c_str()
            : m11::CanvasViewState::default_frame_title_for_kind(f.kind, f.study_submode);
        m_statusTip = std::wstring(m11::i18n::Tr(L"当前分析视图: ", L"Active study: ")) + title;
    }
    SyncAllPanes();
    UpdateStatusBarWidgets();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::SetStudyLayoutKinds(const std::vector<std::pair<int, int>>& studyFrames)
{
    if (studyFrames.empty())
        return;

    m_viewState.layout_mode = 2;
    m_viewState.show_filepath_banner = false;
    m_viewState.frames.clear();
    for (size_t i = 0; i < studyFrames.size(); ++i)
    {
        m11::StudyFrameItem item;
        item.badge_num = static_cast<int>(i) + 1;
        item.kind = studyFrames[i].first;
        item.study_submode = studyFrames[i].second;
        item.visible = true;
        item.selected = (i == 0);
        m_viewState.frames.push_back(std::move(item));
    }
    m_viewState.active_frame_idx = 0;
    m_viewState.fullscreen_frame = false;
    m_viewState.auto_pack_visible_frames_grid();
    m_viewState.sync_legacy_from_frames();
    m_viewState.save_current_page_state();
}

void CPortableMainFrame::ApplySmartFlowPreset(const wchar_t* presetId, const std::vector<std::pair<int, int>>& studyFrames)
{
    if (m_viewState.doc_locked || !presetId)
        return;

    std::wstring xmlPath;
    std::wstring presetName = presetId;
    for (const auto& sf : m11::res::kSmartFlowPresets)
    {
        if (_wcsicmp(sf.id, presetId) == 0)
        {
            xmlPath = sf.xml_path ? sf.xml_path : L"";
            presetName = (sf.name_zh && sf.name_zh[0]) ? sf.name_zh : sf.id;
            break;
        }
    }
    if (xmlPath.empty())
    {
        for (const auto& sp : m11::res::kSpatialFilterPresets)
        {
            if (_wcsicmp(sp.id, presetId) == 0)
            {
                xmlPath = sp.xml_path ? sp.xml_path : L"";
                presetName = (sp.name_zh && sp.name_zh[0]) ? sp.name_zh : sp.id;
                break;
            }
        }
    }

    if (!xmlPath.empty() && !m_exeDir.empty())
    {
        std::wstring absXml = m_exeDir + L"\\" + xmlPath;
        if (m11::portable::FileExistsW(absXml))
            xmlPath = absXml;
    }

    PushUndoSnapshot(L"SmartFlow: " + presetName);
    m_ops = mt::build_smartflow_ops_from_xml(presetId, xmlPath, m_pipeCfg.iso_cutoff_um);
    SetStudyLayoutKinds(studyFrames);
    m_statusTip = L"已运行 SmartFlow: " + presetName;
    ExecutePipeline();
}

void CPortableMainFrame::InsertAnnotationInteractive(
    int kind,
    const std::wstring& defaultText,
    float normW,
    float normH,
    COLORREF bgCol,
    bool showDialog
)
{
    if (m_viewState.doc_locked)
        return;

    m11::DocAnnotation ann;
    ann.kind = kind;
    if (!defaultText.empty())
    {
        ann.text = defaultText;
    }
    else
    {
        switch (kind)
        {
        case 0: ann.text = m11::i18n::Tr(L"表面形貌特征说明", L"Surface topography notes"); break;
        case 1: ann.text = m11::i18n::Tr(L"ISO 25178 计量分析注释", L"ISO 25178 Metrology Annotation"); break;
        case 2: ann.text = m11::i18n::Tr(L"屏幕说明：重点观察台阶边缘与粗糙度滤波结果。", L"Screen note: inspect step edges and roughness filtering."); break;
        case 3: ann.text = m11::i18n::Tr(L"关键台阶区域", L"Key step region"); break;
        case 10:
            ann.text = (m11::i18n::IsEnglish() && m_viewState.user_info_text == L"检验员: MountainsLab Metrology")
                ? L"Inspector: MountainsLab Metrology"
                : m_viewState.user_info_text;
            break;
        default: break;
        }
    }
    const float stagger = static_cast<float>((m_viewState.annotations.size() % 5) * 0.03f);
    ann.norm_x = (std::min)(0.72f, 0.14f + stagger);
    ann.norm_y = (std::min)(0.72f, 0.12f + stagger);
    ann.norm_w = normW;
    ann.norm_h = normH;
    ann.bg_col = bgCol;
    ann.ensure_callout_target();

    if (showDialog && !m11::ui::ShowAnnotationDlg(this, ann))
        return;

    ann.ensure_callout_target();
    PushUndoSnapshot(L"插入页面注释");
    if (ann.kind == 10 && !ann.text.empty())
        m_viewState.user_info_text = ann.text;

    m_viewState.annotations.push_back(std::move(ann));
    m_viewState.selected_annot_idx = static_cast<int>(m_viewState.annotations.size()) - 1;
    m_statusTip = m11::i18n::Tr(L"已插入页面注释", L"Inserted page annotation");
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::PromptInsertImageAnnotation()
{
    if (m_viewState.doc_locked)
        return;

    CFileDialog dlg(
        TRUE, _T("png"), nullptr,
        OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
        _T("图像文件 (*.png;*.jpg;*.jpeg;*.bmp)|*.png;*.jpg;*.jpeg;*.bmp|所有文件 (*.*)|*.*||"),
        this, 0, FALSE
    );
    if (dlg.DoModal() == IDOK)
    {
        InsertImageAnnotationFromPath(dlg.GetPathName().GetString());
    }
}

bool CPortableMainFrame::InsertImageAnnotationFromPath(const std::wstring& path)
{
    if (m_viewState.doc_locked || path.empty())
        return false;

    const DWORD attr = ::GetFileAttributesW(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY) != 0)
        return false;

    m11::DocAnnotation ann;
    ann.kind = 12;
    ann.text = mt::filename_of(path);
    ann.image_path = path;
    const float stagger = static_cast<float>((m_viewState.annotations.size() % 4) * 0.03f);
    ann.norm_x = 0.62f - stagger;
    ann.norm_y = 0.10f + stagger;
    ann.norm_w = 0.24f;
    ann.norm_h = 0.22f;
    ann.bg_col = RGB(255, 255, 255);

    PushUndoSnapshot(L"插入图像注释");
    m_viewState.annotations.push_back(std::move(ann));
    m_viewState.selected_annot_idx = static_cast<int>(m_viewState.annotations.size()) - 1;
    m_statusTip = L"已插入图像: " + mt::filename_of(path);
    SyncAllPanes();
    m_wndView.RefreshCanvas();
    return true;
}

void CPortableMainFrame::EditAnnotationAtIndex(int annotIdx)
{
    if (m_viewState.doc_locked || annotIdx < 0 ||
        annotIdx >= static_cast<int>(m_viewState.annotations.size()))
    {
        return;
    }

    auto& ann = m_viewState.annotations[static_cast<size_t>(annotIdx)];
    if (ann.kind == 12)
    {
        CFileDialog dlg(
            TRUE, _T("png"), ann.image_path.c_str(),
            OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
            _T("图像文件 (*.png;*.jpg;*.jpeg;*.bmp)|*.png;*.jpg;*.jpeg;*.bmp|所有文件 (*.*)|*.*||"),
            this, 0, FALSE
        );
        if (dlg.DoModal() == IDOK)
        {
            PushUndoSnapshot(L"编辑图像注释");
            auto& annEdit = m_viewState.annotations[static_cast<size_t>(annotIdx)];
            annEdit.image_path = dlg.GetPathName().GetString();
            annEdit.text = mt::filename_of(annEdit.image_path);
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        return;
    }

    m11::DocAnnotation annEdit = ann;
    if (m11::ui::ShowAnnotationDlg(this, annEdit))
    {
        PushUndoSnapshot(L"编辑注释");
        m_viewState.annotations[static_cast<size_t>(annotIdx)] = annEdit;
        if (annEdit.kind == 10 && !annEdit.text.empty())
            m_viewState.user_info_text = annEdit.text;
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OnCanvasBeforeInteractiveChange()
{
    PushUndoSnapshot(L"画布交互");
}

void CPortableMainFrame::OnCanvasFrameSelected(int frameIdx)
{
    m_nudgeUndoMerged = false;
    if (frameIdx >= 0 && frameIdx < static_cast<int>(m_viewState.frames.size()))
    {
        m_viewState.active_frame_idx = frameIdx;
        for (size_t i = 0; i < m_viewState.frames.size(); ++i)
            m_viewState.frames[i].selected = (static_cast<int>(i) == frameIdx);
        m_viewState.sync_legacy_from_frames();
    }
    SyncAllPanes();
}

void CPortableMainFrame::OnCanvasAnnotationSelected(int annotIdx)
{
    m_nudgeUndoMerged = false;
    m_viewState.selected_annot_idx = annotIdx;
}

bool CPortableMainFrame::CloneReportPage(int pageIdx)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法克隆页面", L"Document is locked — cannot clone page");
        UpdateStatusBarWidgets();
        return false;
    }
    m_viewState.ensure_initial_page();
    if (pageIdx >= 0 && pageIdx < static_cast<int>(m_viewState.pages.size()) && pageIdx != m_viewState.current_page)
        m_viewState.switch_to_page(pageIdx);
    PushUndoSnapshot(L"克隆分析页面");
    const int newIdx = m_viewState.duplicate_current_page();
    wchar_t tip[128]{};
    std::swprintf(tip, 128,
                  m11::i18n::IsEnglish() ? L"Cloned page to Page %d/%zu" : L"已克隆生成第 %d/%zu 页",
                  newIdx + 1, m_viewState.pages.size());
    m_statusTip = tip;
    SyncAllPanes();
    m_wndView.RefreshCanvas();
    return true;
}

bool CPortableMainFrame::MoveReportPage(int pageIdx, int delta)
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法调整页面顺序", L"Document is locked — cannot reorder pages");
        UpdateStatusBarWidgets();
        return false;
    }
    m_viewState.ensure_initial_page();
    m_viewState.save_current_page_state();
    const int n = static_cast<int>(m_viewState.pages.size());
    const int src = (pageIdx >= 0 && pageIdx < n) ? pageIdx : m_viewState.current_page;
    const int dst = src + ((delta < 0) ? -1 : 1);
    if (src < 0 || src >= n || dst < 0 || dst >= n || src == dst)
        return false;

    PushUndoSnapshot(L"调整页面顺序");
    std::swap(m_viewState.pages[static_cast<size_t>(src)], m_viewState.pages[static_cast<size_t>(dst)]);
    if (m_viewState.current_page == src)
        m_viewState.load_page_state(dst);
    else if (m_viewState.current_page == dst)
        m_viewState.load_page_state(src);
    m_statusTip = m11::i18n::Tr(L"已调整页面顺序", L"Reordered report pages");
    SyncAllPanes();
    m_wndView.RefreshCanvas();
    return true;
}

void CPortableMainFrame::OnCanvasAnnotationEditRequested(int annotIdx)
{
    EditAnnotationAtIndex(annotIdx);
}

void CPortableMainFrame::OnCanvasAnnotationDeleted(int annotIdx)
{
    if (m_viewState.doc_locked || annotIdx < 0 ||
        annotIdx >= static_cast<int>(m_viewState.annotations.size()))
    {
        return;
    }
    PushUndoSnapshot(L"删除注释");
    m_viewState.annotations.erase(m_viewState.annotations.begin() + annotIdx);
    m_viewState.selected_annot_idx = -1;
    m_statusTip = L"已删除选中注释";
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::OnCanvasGeometryChanged()
{
    SyncAllPanes();
}

void CPortableMainFrame::OnCanvasCutlineChanged(double x0, double y0, double x1, double y1, bool recompute)
{
    m_viewState.cut_x0 = x0;
    m_viewState.cut_y0 = y0;
    m_viewState.cut_x1 = x1;
    m_viewState.cut_y1 = y1;
    m_pipeCfg.cut_x0 = x0;
    m_pipeCfg.cut_y0 = y0;
    m_pipeCfg.cut_x1 = x1;
    m_pipeCfg.cut_y1 = y1;
    m_pipeCfg.cartesian_y_up = (m_viewState.layout_mode == 3);
    if (!recompute)
    {
        if (!m_curGrid.empty())
        {
            mt::recompute_profile_study_only(
                m_curGrid, m_results.waviness_grid, m_results.roughness_grid,
                m_pipeCfg, m_results.prof_study
            );
        }
        m_wndView.RefreshCanvas();
    }
    else
    {
        ExecutePipeline();
    }
}

void CPortableMainFrame::OnCanvasVolumeSmrChanged(double smr1Pct, double smr2Pct, bool commit)
{
    const double p = (std::clamp)(smr1Pct, 1.0, 95.0);
    const double q = (std::clamp)(smr2Pct, p + 4.0, 99.0);
    m_viewState.vol_smr1_pct = p;
    m_viewState.vol_smr2_pct = q;
    m_pipeCfg.vol_smr1_pct = p;
    m_pipeCfg.vol_smr2_pct = q;

    double vmp = 0.0, vmc = 0.0, vvc = 0.0, vvv = 0.0;
    if (mt::calc_volume_by_smr(m_results.abbott_study, p, q, vmp, vmc, vvc, vvv))
    {
        m_results.all41[17] = vmp;
        m_results.all41[18] = vmc;
        m_results.all41[19] = vvc;
        m_results.all41[20] = vvv;
        m_results.params36[17] = vmp;
        m_results.params36[18] = vmc;
        m_results.params36[19] = vvc;
        m_results.params36[20] = vvv;
    }

    m_paneResults.SetResultsForGrid(
        m_curGrid, m_results, m_tolParams.enabled, m_tolParams.param_idx, m_tolParams.min_val, m_tolParams.max_val, &m_userVars
    );
    m_wndView.RefreshCanvas();

    if (commit)
    {
        wchar_t tip[128]{};
        std::swprintf(tip, 128, L"已更新体积分界 Smr1=%.1f%% / Smr2=%.1f%%", p, q);
        m_statusTip = tip;
        SyncAllPanes();
    }
}

void CPortableMainFrame::OnCanvasCursorPointChanged(double normX, double normY)
{
    m_viewState.cursor_norm_x = (std::clamp)(normX, 0.0, 1.0);
    m_viewState.cursor_norm_y = (std::clamp)(normY, 0.0, 1.0);
    if (!m_curGrid.empty())
    {
        double px = 0.0, py = 0.0;
        const double pz = mt::sample_surface_bilinear_zero_based_um(
            m_curGrid, m_viewState.cursor_norm_x, m_viewState.cursor_norm_y,
            &px, &py, (m_viewState.layout_mode == 3)
        );
        OnCanvasCursorMoved(true, px, py, pz);
    }
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::RefreshCurGridZBounds()
{
    m_curGridZBoundsValid = false;
    m_curGridZMin = 0.0;
    m_curGridZMax = 0.0;
    if (m_curGrid.empty())
        return;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : m_curGrid.z_um)
    {
        if (std::isfinite(v))
        {
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (std::isfinite(zmin) && std::isfinite(zmax))
    {
        m_curGridZMin = zmin;
        m_curGridZMax = zmax;
        m_curGridZBoundsValid = true;
    }
}

void CPortableMainFrame::UpdateCursorDimPane(bool immediate)
{
    const ULONGLONG nowTick = ::GetTickCount64();
    if (!immediate && (nowTick - m_lastStatusRedrawTick) < 16ULL)
        return;

    if (auto* pDim = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_CURSOR_DIM)))
    {
        const std::wstring nextText = FormatCursorDimText();
        const LPCTSTR cur = pDim->GetText();
        if (!cur || nextText != cur)
        {
            pDim->SetText(nextText.c_str());
            pDim->Redraw();
        }
        m_lastStatusRedrawTick = nowTick;
    }
}

void CPortableMainFrame::OnCanvasCursorMoved(bool valid, double xUm, double yUm, double zUm)
{
    double normZ = zUm;
    if (valid && std::isfinite(normZ) && !m_curGrid.empty())
    {
        if (!m_curGridZBoundsValid)
            RefreshCurGridZBounds();
        if (m_curGridZBoundsValid)
        {
            const double zMin = m_curGridZMin;
            const double zMax = m_curGridZMax;
            const double spanZ = (std::max)(0.0, zMax - zMin);
            if (std::abs(zMin) > 100.0 * (std::max)(spanZ, 1e-9))
            {
                if (normZ >= zMin - 0.05 * std::abs(zMin) && normZ <= zMax + 0.05 * std::abs(zMin))
                    normZ -= zMin;
            }
        }
    }

    m_hoverChartText.clear();
    m_hoverValid = valid;
    m_hoverX = xUm;
    m_hoverY = yUm;
    m_hoverZ = normZ;
    UpdateCursorDimPane(!valid);
}

void CPortableMainFrame::OnCanvasChartHoverText(const std::wstring& readout)
{
    if (m_hoverChartText == readout)
        return;
    m_hoverChartText = readout;
    if (!readout.empty())
        m_hoverValid = false;
    UpdateCursorDimPane(readout.empty());
}

void CPortableMainFrame::OnCanvasQuickMaximizeToggled(bool fullscreen)
{
    m_statusTip = fullscreen
        ? m11::i18n::Tr(L"已开启单图框全画布聚焦 (按 ESC 还原)", L"Single-frame focus active (press ESC to restore)")
        : m11::i18n::Tr(L"已还原多图框布局", L"Restored multi-frame layout");
    SyncAllPanes();
    UpdateStatusBarWidgets();
}

void CPortableMainFrame::OnCanvasZoomChanged(double newZoom)
{
    m_wndView.SetAutoFitZoom(false);
    ApplyZoomDouble(newZoom);
}

void CPortableMainFrame::OnCanvasAutoFitZoomChanged(double /*newZoom*/)
{
    UpdateStatusBarWidgets();
}

void CPortableMainFrame::OnWorkspaceCloseTabRequested()
{
    if (m_viewState.doc_locked)
    {
        m_statusTip = m11::i18n::Tr(L"文档已锁定，无法关闭当前文档", L"Document is locked — unlock first");
        UpdateStatusBarWidgets();
        return;
    }
    OnM11Command(m11::CMD_NEW_DOC_BLANK);
}

void CPortableMainFrame::OnCanvasFramePropsRequested(int frameIdx)
{
    OnCanvasFrameSelected(frameIdx);
    OpenViewPropsDialog();
}

bool CPortableMainFrame::BuildCanvasFrameContextMenu(CMenu& menu, int frameIdx) const
{
    if (menu.GetSafeHmenu() == nullptr && !menu.CreatePopupMenu())
        return false;

    CMenu subStudies;
    CMenu subPalette;
    CMenu sub3dPresets;
    CMenu subAlign;
    if (!subStudies.CreatePopupMenu() ||
        !subPalette.CreatePopupMenu() ||
        !sub3dPresets.CreatePopupMenu() ||
        !subAlign.CreatePopupMenu())
        return false;

    size_t visFrameCount = 0;
    for (const auto& f : m_viewState.frames)
    {
        if (f.visible)
            ++visFrameCount;
    }

    const UINT lockFlag = m_viewState.doc_locked ? MF_GRAYED : 0u;
    const int effFrameIdx = (frameIdx >= 0) ? frameIdx : m_viewState.active_frame_idx;
    const int effFrameKind = (effFrameIdx >= 0 && effFrameIdx < static_cast<int>(m_viewState.frames.size()))
        ? m_viewState.frames[static_cast<size_t>(effFrameIdx)].kind
        : -1;

    subStudies.AppendMenu(MF_STRING | lockFlag, m11::CMD_STUDY_ABBOTT_VIEW,
                          m11::i18n::Tr(L"Abbott-Firestone 承载率曲线", L"Abbott-Firestone Bearing Curve"));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::CMD_STUDY_PSD_VIEW,
                          m11::i18n::Tr(L"FFT 功率谱密度 (PSD)", L"FFT Power Spectral Density (PSD)"));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_LEAD_TWIST,
                          m11::i18n::Tr(L"导程与扭曲频谱 (Lead)", L"Lead & Twist Spectrum"));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_MOTIF_DLG,
                          m11::i18n::Tr(L"ISO 12085 沟纹 Motif 分析...", L"ISO 12085 Motif Analysis..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_CD_TRENCH,
                          m11::i18n::Tr(L"SEMI P47 临界尺寸与沟槽分析...", L"SEMI P47 CD & Trench Analysis..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_SHELL_CAD,
                          m11::i18n::Tr(L"Shell / CAD 自由曲面偏差比对...", L"Shell / CAD Freeform Deviation..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_SEM_COLORIZE,
                          m11::i18n::Tr(L"SEM 多相伪彩分割上色...", L"SEM Multiphase Colorization..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_AFM_FORCE,
                          m11::i18n::Tr(L"AFM 力-压入曲线与纳米力学...", L"AFM Force-Indentation & Nanomechanics..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_FIBER_ANALYSIS,
                          m11::i18n::Tr(L"纤维直径与取向分析...", L"Fiber Diameter & Orientation..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_THICKNESS,
                          m11::i18n::Tr(L"双轮廓厚度与间隙分析...", L"Dual-Profile Thickness & Gap..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_FORCE_VOLUME,
                          m11::i18n::Tr(L"AFM 力阵列分析 (Force Volume)...", L"AFM Force Volume Analysis..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_STUDY_TOMOGRAPHY,
                          m11::i18n::Tr(L"三维多通道层析立方体...", L"3D Multi-Channel Tomography..."));
    subStudies.AppendMenu(MF_SEPARATOR);
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::CMD_STUDY_PARTICLES_DLG,
                          m11::i18n::Tr(L"颗粒阈值分割...", L"Particle Threshold Segmentation..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::CMD_STUDY_PORES_DLG,
                          m11::i18n::Tr(L"孔洞阈值分割...", L"Pore Threshold Segmentation..."));
    subStudies.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_PIN_CALIPER_ANNOT,
                          m11::i18n::Tr(L"将当前卡尺/光标读数钉为页面批注", L"Pin Caliper / Cursor Readout as Annotation"));

    subPalette.AppendMenu(MF_STRING | lockFlag | (m_viewState.auto_robust_lut ? MF_CHECKED : 0),
                          m11::portable_ui::CMD_CTX_ROBUST_LUT,
                          m11::i18n::Tr(L"自动优化色标 (P1~P99%)", L"Auto Robust Contrast (P1%~P99%)"));
    subPalette.AppendMenu(MF_SEPARATOR);
    {
        const bool enCtx = m11::i18n::IsEnglish();
        static constexpr UINT kCtxPalCmds[m11::lut::kPaletteCount] = {
            m11::CMD_CTX_PAL_RAINBOW,
            m11::CMD_CTX_PAL_VIRIDIS,
            m11::CMD_CTX_PAL_COPPER,
            m11::CMD_CTX_PAL_GRAY,
            m11::portable_ui::CMD_CTX_PAL_AFM_GOLD,
            m11::portable_ui::CMD_CTX_PAL_IRON,
            m11::portable_ui::CMD_CTX_PAL_TURBO,
            m11::portable_ui::CMD_CTX_PAL_COOLWARM
        };
        for (int pi = 0; pi < m11::lut::kPaletteCount; ++pi)
        {
            subPalette.AppendMenu(
                MF_STRING | lockFlag | ((m_viewState.palette_idx == pi) ? (MF_CHECKED | MFT_RADIOCHECK) : 0),
                kCtxPalCmds[pi],
                m11::lut::GetPaletteName(pi, enCtx)
            );
        }
    }
    subPalette.AppendMenu(MF_STRING | lockFlag | (m_viewState.pal_invert ? MF_CHECKED : 0),
                          m11::CMD_CTX_PAL_INVERT,
                          m11::i18n::Tr(L"反转色标", L"Invert Colorbar"));
    subPalette.AppendMenu(MF_SEPARATOR);
    subPalette.AppendMenu(MF_STRING | lockFlag | (m_viewState.frame_border ? MF_CHECKED : 0),
                          m11::CMD_CTX_FRAME_BORDER,
                          m11::i18n::Tr(L"框架轮廓", L"Frame Border"));
    subPalette.AppendMenu(MF_STRING | lockFlag | (m_viewState.frame_fill ? MF_CHECKED : 0),
                          m11::CMD_CTX_FRAME_FILL,
                          m11::i18n::Tr(L"框架填充", L"Frame Fill"));
    subPalette.AppendMenu(MF_STRING | lockFlag | (m_viewState.frame_title ? MF_CHECKED : 0),
                          m11::CMD_CTX_FRAME_TITLE,
                          m11::i18n::Tr(L"显示标题", L"Show Frame Title"));
    subPalette.AppendMenu(MF_STRING | lockFlag | (m_viewState.cursor_active ? MF_CHECKED : 0),
                          m11::CMD_CTX_CURSOR_TOGGLE,
                          m11::i18n::Tr(L"交互光标", L"Interactive Cursor"));

    sub3dPresets.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_3D_VIEW_ISO,
                            m11::i18n::Tr(L"标准等轴测 (Isometric)", L"Isometric"));
    sub3dPresets.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_3D_VIEW_TOP,
                            m11::i18n::Tr(L"俯视正交 (Top XY)", L"Top XY"));
    sub3dPresets.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_3D_VIEW_FRONT,
                            m11::i18n::Tr(L"正视截面 (Front XZ)", L"Front XZ"));
    sub3dPresets.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_3D_VIEW_SIDE,
                            m11::i18n::Tr(L"侧视截面 (Side YZ)", L"Side YZ"));
    sub3dPresets.AppendMenu(MF_SEPARATOR);
    sub3dPresets.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_3D_VIEW_RESET,
                            m11::i18n::Tr(L"重置 3D 视角与平移", L"Reset 3D View"));

    subAlign.AppendMenu(MF_STRING | lockFlag | ((visFrameCount < 2) ? MF_GRAYED : 0u),
                        m11::portable_ui::CMD_ALIGN_FRAMES_LEFT,
                        m11::i18n::Tr(L"左对齐", L"Align Left"));
    subAlign.AppendMenu(MF_STRING | lockFlag | ((visFrameCount < 2) ? MF_GRAYED : 0u),
                        m11::portable_ui::CMD_ALIGN_FRAMES_TOP,
                        m11::i18n::Tr(L"顶部对齐", L"Align Top"));
    subAlign.AppendMenu(MF_STRING | lockFlag | ((visFrameCount < 2) ? MF_GRAYED : 0u),
                        m11::portable_ui::CMD_ALIGN_FRAMES_SAME_SIZE,
                        m11::i18n::Tr(L"统一宽高尺寸", L"Make Same Size"));
    subAlign.AppendMenu(MF_STRING | lockFlag | ((visFrameCount < 3) ? MF_GRAYED : 0u),
                        m11::portable_ui::CMD_ALIGN_FRAMES_DISTRIBUTE,
                        m11::i18n::Tr(L"水平等距分布", L"Distribute Horizontally"));

    menu.AppendMenu(MF_STRING | lockFlag, m11::CMD_CTX_QUICK_PREPROC,
                    m11::i18n::Tr(L"快速预处理 (填充NMP + 校平)", L"Quick Preprocess (Fill NMP + Level)"));
    menu.AppendMenu(MF_SEPARATOR);
    menu.AppendMenu(MF_STRING | lockFlag, CMD_FRAME_BRING_FRONT,
                    m11::i18n::Tr(L"置于顶层", L"Bring to Front"));
    menu.AppendMenu(MF_STRING | lockFlag, CMD_FRAME_SEND_BACK,
                    m11::i18n::Tr(L"置于底层", L"Send to Back"));
    menu.AppendMenu(MF_STRING | lockFlag, CMD_FRAME_AUTO_GRID,
                    m11::i18n::Tr(L"自动网格整齐排布", L"Auto Grid Layout"));
    if (visFrameCount >= 2)
    {
        menu.AppendMenu(MF_POPUP, reinterpret_cast<UINT_PTR>(subAlign.Detach()),
                        m11::i18n::Tr(L"多框对齐与分布 ▸", L"Align & Distribute ▸"));
    }
    menu.AppendMenu(MF_POPUP, reinterpret_cast<UINT_PTR>(subStudies.Detach()),
                    m11::i18n::Tr(L"插入专项研究视图 ▸", L"Insert Study View ▸"));
    menu.AppendMenu(MF_POPUP, reinterpret_cast<UINT_PTR>(subPalette.Detach()),
                    m11::i18n::Tr(L"伪彩色标与调色板 ▸", L"Palette & Frame Style ▸"));
    if (effFrameKind == 1 || effFrameKind == 23)
    {
        menu.AppendMenu(MF_POPUP, reinterpret_cast<UINT_PTR>(sub3dPresets.Detach()),
                        m11::i18n::Tr(L"3D 视角预设 ▸", L"3D View Presets ▸"));
    }
    if (effFrameKind == 2)
    {
        menu.AppendMenu(
            MF_STRING | lockFlag | (m_viewState.has_ref_profile ? MF_CHECKED : 0),
            m11::portable_ui::CMD_PROFILE_LOCK_REF,
            m_viewState.has_ref_profile
                ? m11::i18n::Tr(L"清除参考剖面", L"Clear Reference Profile")
                : m11::i18n::Tr(L"锁定参考剖面", L"Lock Reference Profile")
        );
    }
    menu.AppendMenu(MF_SEPARATOR);
    {
        const bool contourChecked = (m_viewState.active_frame_idx >= 0 &&
                                     m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()) &&
                                     m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].use_custom_style)
            ? m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].custom_contours_2d
            : m_viewState.show_contours_2d;
        menu.AppendMenu(MF_STRING | lockFlag | (contourChecked ? MF_CHECKED : 0),
                        m11::portable_ui::CMD_CTX_CONTOUR_OVERLAY,
                        m11::i18n::Tr(L"2D 等高线叠加", L"2D Contour Lines"));
        if (effFrameKind == 0)
        {
            const bool xyMargChecked = (effFrameIdx >= 0 &&
                                        effFrameIdx < static_cast<int>(m_viewState.frames.size()) &&
                                        m_viewState.frames[static_cast<size_t>(effFrameIdx)].use_custom_style)
                ? m_viewState.frames[static_cast<size_t>(effFrameIdx)].custom_xy_marginals_2d
                : m_viewState.show_xy_marginals_2d;
            menu.AppendMenu(MF_STRING | lockFlag | (xyMargChecked ? MF_CHECKED : 0),
                            m11::portable_ui::CMD_CTX_XY_MARGINALS,
                            m11::i18n::Tr(L"2D 正交双截面", L"2D X-Y Marginal Profiles"));
            menu.AppendMenu(MF_STRING | (m_viewState.show_2d_loupe ? MF_CHECKED : 0),
                            m11::portable_ui::CMD_CTX_2D_LOUPE,
                            m11::i18n::Tr(L"2D 4× 局部放大镜 (Alt 悬停)", L"2D 4x Loupe (Hold Alt)"));
            menu.AppendMenu(MF_STRING | (m_viewState.show_2d_roi_stats ? MF_CHECKED : 0),
                            m11::portable_ui::CMD_CTX_2D_ROI_STATS,
                            m11::i18n::Tr(L"微区实时统计框", L"Live ROI Quick-Stats"));
            menu.AppendMenu(MF_STRING | lockFlag,
                            m11::portable_ui::CMD_CTX_2D_ROI_EXTRACT,
                            m11::i18n::Tr(L"将当前微区提取为新算子", L"Extract ROI to Workflow"));
        }
    }
    menu.AppendMenu(MF_STRING | lockFlag | (m_viewState.wireframe ? MF_CHECKED : 0),
                    m11::CMD_CTX_WIREFRAME,
                    m11::i18n::Tr(L"3D 网格线框", L"3D Wireframe"));
    menu.AppendMenu(MF_STRING | lockFlag | (m_viewState.ortho_3d ? MF_CHECKED : 0),
                    m11::portable_ui::CMD_CTX_ORTHO_3D,
                    m11::i18n::Tr(L"3D 正交投影", L"3D Orthographic Projection"));
    if (effFrameKind == 1)
    {
        menu.AppendMenu(MF_STRING | (m_viewState.cutaway_3d ? MF_CHECKED : 0),
                        m11::portable_ui::CMD_CTX_3D_CUTAWAY,
                        m11::i18n::Tr(L"3D 剖切截面", L"3D Cutaway"));
    }
    menu.AppendMenu(MF_STRING | (m_viewState.fullscreen_frame ? MF_CHECKED : 0),
                    m11::CMD_CTX_FULLSCREEN_TOGGLE,
                    m11::i18n::Tr(L"全屏模式", L"Fullscreen Frame"));
    menu.AppendMenu(MF_STRING | lockFlag, m11::CMD_CTX_HIDE_FRAME,
                    m11::i18n::Tr(L"隐藏当前框架", L"Hide Frame"));
    menu.AppendMenu(MF_STRING, CMD_FRAME_COPY_CLIP_SINGLE,
                    m11::i18n::Tr(L"复制此视图高清图到剪贴板 (300 DPI)", L"Copy Frame to Clipboard (300 DPI)"));
    menu.AppendMenu(MF_STRING, m11::CMD_CTX_EXPORT_FRAME_PNG,
                    m11::i18n::Tr(L"导出为图像 PNG...", L"Export Frame as PNG..."));
    menu.AppendMenu(MF_STRING | lockFlag, m11::CMD_CTX_PROPS_DLG,
                    m11::i18n::Tr(L"视图属性...", L"Frame Properties..."));
    return true;
}

void CPortableMainFrame::OnCanvasFrameContextMenu(CPoint screenPt, int frameIdx)
{
    if (frameIdx >= 0 && frameIdx < static_cast<int>(m_viewState.frames.size()))
    {
        size_t selVisCount = 0;
        for (const auto& f : m_viewState.frames)
        {
            if (f.visible && f.selected)
                ++selVisCount;
        }
        if (m_viewState.frames[static_cast<size_t>(frameIdx)].selected && selVisCount >= 2)
        {
            m_viewState.active_frame_idx = frameIdx;
            m_viewState.sync_legacy_from_frames();
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        else
        {
            OnCanvasFrameSelected(frameIdx);
        }
    }

    CMenu menu;
    if (!BuildCanvasFrameContextMenu(menu, frameIdx))
        return;

    menu.TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, screenPt.x, screenPt.y, this);
}

void CPortableMainFrame::OnCanvasColorbarStopColorPick(int stopIdx)
{
    if (m_viewState.doc_locked || stopIdx < 0 || stopIdx > 6)
        return;

    m_viewState.colorbar.ensure_synced_palette(m_viewState.palette_idx);
    auto& stop = m_viewState.colorbar.stops[static_cast<size_t>(stopIdx)];
    CColorDialog dlg(RGB(stop.r, stop.g, stop.b), CC_FULLOPEN | CC_RGBINIT, this);
    if (dlg.DoModal() == IDOK)
    {
        PushUndoSnapshot(L"修改色带节点颜色");
        const COLORREF col = dlg.GetColor();
        stop.r = GetRValue(col);
        stop.g = GetGValue(col);
        stop.b = GetBValue(col);
        m_viewState.colorbar.custom_active = true;
        m_viewState.save_current_page_state();
        m_statusTip = m11::i18n::Tr(L"已修改色带关键节点颜色", L"Updated colorbar stop color");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

bool CPortableMainFrame::BuildColorbarContextMenu(CMenu& menu) const
{
    constexpr UINT kCbMenuReset   = 9101u;
    constexpr UINT kCbMenuRobust  = 9102u;
    constexpr UINT kCbMenuInvert  = 9103u;
    constexpr UINT kCbMenuPalBase = 9110u;

    if (menu.GetSafeHmenu() == nullptr && !menu.CreatePopupMenu())
        return false;

    const bool enCb = m11::i18n::IsEnglish();
    const UINT lockFlag = m_viewState.doc_locked ? MF_GRAYED : 0u;
    menu.AppendMenu(MF_STRING | lockFlag, kCbMenuReset,
                    m11::i18n::Tr(L"重置默认色标游标", L"Reset Colorbar Handles"));
    menu.AppendMenu(MF_STRING | lockFlag | (m_viewState.auto_robust_lut ? MF_CHECKED : 0), kCbMenuRobust,
                    m11::i18n::Tr(L"自动鲁棒拉伸 (P1%~P99%)", L"Auto Robust Contrast (P1%~P99%)"));
    menu.AppendMenu(MF_STRING | lockFlag | (m_viewState.pal_invert ? MF_CHECKED : 0), kCbMenuInvert,
                    m11::i18n::Tr(L"反转色带", L"Invert Colorbar"));
    menu.AppendMenu(MF_SEPARATOR);
    for (int pi = 0; pi < m11::lut::kPaletteCount; ++pi)
    {
        menu.AppendMenu(
            MF_STRING | lockFlag | ((m_viewState.palette_idx == pi) ? (MF_CHECKED | MFT_RADIOCHECK) : 0),
            kCbMenuPalBase + static_cast<UINT>(pi),
            m11::lut::GetPaletteName(pi, enCb)
        );
    }
    menu.AppendMenu(MF_SEPARATOR);
    const std::wstring customPalPath = ResolveCustomPaletteIniPath();
    const bool hasCustomPal = m11::lut::CustomPaletteIniExists(customPalPath);
    menu.AppendMenu(MF_STRING | lockFlag, m11::portable_ui::CMD_CB_SAVE_CUSTOM,
                    m11::i18n::Tr(L"保存为自定义色板", L"Save Custom Palette"));
    menu.AppendMenu(MF_STRING | ((m_viewState.doc_locked || !hasCustomPal) ? MF_GRAYED : 0u),
                    m11::portable_ui::CMD_CB_LOAD_CUSTOM,
                    m11::i18n::Tr(L"载入自定义色板", L"Load Custom Palette"));
    return true;
}

void CPortableMainFrame::OnCanvasColorbarContextMenu(CPoint screenPt)
{
    constexpr UINT kCbMenuReset   = 9101u;
    constexpr UINT kCbMenuRobust  = 9102u;
    constexpr UINT kCbMenuInvert  = 9103u;
    constexpr UINT kCbMenuPalBase = 9110u;
    constexpr UINT kCbMenuPalMax  = kCbMenuPalBase + static_cast<UINT>(m11::lut::kPaletteCount) - 1u;

    CMenu menu;
    if (!BuildColorbarContextMenu(menu))
        return;

    const UINT chosen = static_cast<UINT>(menu.TrackPopupMenu(
        GetColorbarTrackPopupFlags(), screenPt.x, screenPt.y, this
    ));
    if (chosen == 0u)
        return;
    if (chosen == m11::portable_ui::CMD_CB_SAVE_CUSTOM || chosen == m11::portable_ui::CMD_CB_LOAD_CUSTOM)
    {
        OnM11Command(chosen);
        return;
    }
    if (m_viewState.doc_locked)
        return;

    if (chosen == kCbMenuReset)
    {
        PushUndoSnapshot(L"重置色标游标");
        m_viewState.colorbar.reset_for_palette(m_viewState.palette_idx);
        m_viewState.save_current_page_state();
        m_statusTip = m11::i18n::Tr(L"已重置默认色标游标", L"Reset default colorbar handles");
    }
    else if (chosen == kCbMenuRobust)
    {
        PushUndoSnapshot(L"切换自动鲁棒拉伸");
        m_viewState.auto_robust_lut = !m_viewState.auto_robust_lut;
        m_statusTip = m_viewState.auto_robust_lut
                    ? m11::i18n::Tr(L"已开启自动鲁棒拉伸 (P1%~P99%)", L"Enabled auto robust stretch (P1%~P99%)")
                    : m11::i18n::Tr(L"已关闭自动鲁棒拉伸", L"Disabled auto robust stretch");
    }
    else if (chosen == kCbMenuInvert)
    {
        PushUndoSnapshot(L"反转色带");
        m_viewState.pal_invert = !m_viewState.pal_invert;
        m_statusTip = m11::i18n::Tr(L"已切换色带反转", L"Toggled colorbar inversion");
    }
    else if (chosen >= kCbMenuPalBase && chosen <= kCbMenuPalMax)
    {
        const int pal = static_cast<int>(chosen - kCbMenuPalBase);
        PushUndoSnapshot(L"切换色带调色板");
        m_viewState.palette_idx = pal;
        m_viewState.colorbar.reset_for_palette(m_viewState.palette_idx);
        m_viewState.save_current_page_state();
        m_statusTip = std::wstring(m11::i18n::Tr(L"已切换色标: ", L"Switched palette: ")) +
                      m11::lut::GetPaletteName(pal, m11::i18n::IsEnglish());
    }
    else
    {
        return;
    }

    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::OnZoomSliderChanged()
{
    if (auto* pSlider = DYNAMIC_DOWNCAST(CMFCRibbonSlider, m_wndStatusBar.FindElement(ID_INDICATOR_ZOOMSLIDER)))
    {
        int zoomPct = (std::clamp)(pSlider->GetPos(), 25, 400);
        if (zoomPct >= 97 && zoomPct <= 103)
            zoomPct = 100;
        m_wndView.SetAutoFitZoom(false);
        ApplyZoomPercent(zoomPct);
    }
}

void CPortableMainFrame::OnStatusOrientPortrait()
{
    if (m_viewState.doc_locked) return;
    PushUndoSnapshot(L"切换纵向页面");
    m_viewState.set_page_orientation(false);
    if (m_wndView.IsAutoFitZoom())
        m_wndView.ApplyAutoFitZoomNow();
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::OnStatusOrientLandscape()
{
    if (m_viewState.doc_locked) return;
    PushUndoSnapshot(L"切换横向页面");
    m_viewState.set_page_orientation(true);
    if (m_wndView.IsAutoFitZoom())
        m_wndView.ApplyAutoFitZoomNow();
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::OnStatusZoomReset()
{
    m_wndView.SetAutoFitZoom(false);
    ApplyZoomPercent(100);
}

void CPortableMainFrame::OnStatusPageCycle()
{
    m_viewState.ensure_initial_page();
    const int nPages = static_cast<int>(m_viewState.pages.size());
    if (nPages > 1)
    {
        PushUndoSnapshot(L"切换页面");
        m_viewState.switch_to_page((m_viewState.current_page + 1) % nPages);
        SyncAllPanes();
        m_wndView.RefreshCanvas();
    }
}

void CPortableMainFrame::OnUpdateIndicatorReady(CCmdUI* pCmdUI)
{
    const std::wstring nextText = format_ready_status_text(m_viewState.doc_locked, m_statusTip);
    if (auto* pPane = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_READY)))
    {
        if (pPane->IsDisabled())
            pCmdUI->Enable(TRUE);
        const LPCTSTR cur = pPane->GetText();
        if (!cur || nextText != cur)
            pCmdUI->SetText(nextText.c_str());
        return;
    }
    pCmdUI->Enable(TRUE);
    pCmdUI->SetText(nextText.c_str());
}

void CPortableMainFrame::OnUpdateIndicatorCursorDim(CCmdUI* pCmdUI)
{
    const std::wstring nextText = FormatCursorDimText();
    if (auto* pPane = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_CURSOR_DIM)))
    {
        if (pPane->IsDisabled())
            pCmdUI->Enable(TRUE);
        const LPCTSTR cur = pPane->GetText();
        if (!cur || nextText != cur)
            pCmdUI->SetText(nextText.c_str());
        return;
    }
    pCmdUI->Enable(TRUE);
    pCmdUI->SetText(nextText.c_str());
}

void CPortableMainFrame::OnUpdateIndicatorPageInfo(CCmdUI* pCmdUI)
{
    const std::wstring nextText = format_page_info_text(m_viewState);
    if (auto* pPane = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_PAGE_INFO)))
    {
        if (pPane->IsDisabled())
            pCmdUI->Enable(TRUE);
        const LPCTSTR cur = pPane->GetText();
        if (!cur || nextText != cur)
            pCmdUI->SetText(nextText.c_str());
        return;
    }
    pCmdUI->Enable(TRUE);
    pCmdUI->SetText(nextText.c_str());
}

void CPortableMainFrame::OnUpdateIndicatorOrientPortrait(CCmdUI* pCmdUI)
{
    const bool wantEnable = !m_viewState.doc_locked;
    const int wantCheck = !m_viewState.landscape_a4 ? 1 : 0;
    const std::wstring nextText = m11::i18n::Tr(L"竖向", L"Portrait");
    if (auto* pPane = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_ORIENT_PORTRAIT)))
    {
        const bool curEnabled = !pPane->IsDisabled();
        if (curEnabled != wantEnable)
            pCmdUI->Enable(wantEnable ? TRUE : FALSE);
        if ((pPane->IsChecked() ? 1 : 0) != wantCheck)
            pCmdUI->SetCheck(wantCheck);
        const LPCTSTR cur = pPane->GetText();
        if (!cur || nextText != cur)
            pCmdUI->SetText(nextText.c_str());
        return;
    }
    pCmdUI->Enable(wantEnable ? TRUE : FALSE);
    pCmdUI->SetCheck(wantCheck);
    pCmdUI->SetText(nextText.c_str());
}

void CPortableMainFrame::OnUpdateIndicatorOrientLandscape(CCmdUI* pCmdUI)
{
    const bool wantEnable = !m_viewState.doc_locked;
    const int wantCheck = m_viewState.landscape_a4 ? 1 : 0;
    const std::wstring nextText = m11::i18n::Tr(L"横向", L"Landscape");
    if (auto* pPane = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_ORIENT_LANDSCAPE)))
    {
        const bool curEnabled = !pPane->IsDisabled();
        if (curEnabled != wantEnable)
            pCmdUI->Enable(wantEnable ? TRUE : FALSE);
        if ((pPane->IsChecked() ? 1 : 0) != wantCheck)
            pCmdUI->SetCheck(wantCheck);
        const LPCTSTR cur = pPane->GetText();
        if (!cur || nextText != cur)
            pCmdUI->SetText(nextText.c_str());
        return;
    }
    pCmdUI->Enable(wantEnable ? TRUE : FALSE);
    pCmdUI->SetCheck(wantCheck);
    pCmdUI->SetText(nextText.c_str());
}

void CPortableMainFrame::OnUpdateIndicatorZoom(CCmdUI* pCmdUI)
{
    const int zoomPct = static_cast<int>(std::llround((std::clamp)(m_viewState.page_zoom, 0.25, 4.0) * 100.0));
    wchar_t buf[32]{};
    std::swprintf(buf, 32, L"%d%%", zoomPct);
    if (auto* pPane = DYNAMIC_DOWNCAST(CMFCRibbonStatusBarPane, m_wndStatusBar.FindElement(ID_INDICATOR_ZOOM)))
    {
        if (pPane->IsDisabled())
            pCmdUI->Enable(TRUE);
        const LPCTSTR cur = pPane->GetText();
        if (!cur || std::wcscmp(cur, buf) != 0)
            pCmdUI->SetText(buf);
        return;
    }
    pCmdUI->Enable(TRUE);
    pCmdUI->SetText(buf);
}

void CPortableMainFrame::OnUpdateIndicatorZoomSlider(CCmdUI* pCmdUI)
{
    pCmdUI->Enable(TRUE);
}

bool CPortableMainFrame::IsCommandExplicitlyHandled(UINT nID, size_t sampleCount)
{
    const size_t maxRecent = (std::min)(sampleCount, static_cast<size_t>(16));
    if (nID >= m11::portable_ui::CMD_PORTABLE_RECENT_BASE &&
        nID < m11::portable_ui::CMD_PORTABLE_RECENT_BASE + static_cast<UINT>(maxRecent))
    {
        return true;
    }

    switch (nID)
    {
    case m11::portable_ui::CMD_PORTABLE_FILE_BACKSTAGE: // 4001
    case m11::CMD_NEW_DOC_BLANK:
    case m11::CMD_NEW_DOC_SINGLE:
    case m11::CMD_NEW_DOC_DUAL:
    case m11::CMD_NEW_DOC_QUAD:
    case m11::CMD_OPEN_SAMPLE_FILE:
    case m11::CMD_SAVE_SUR_FILE:
    case m11::CMD_UNDO_OP:
    case m11::CMD_REDO_OP:
    case m11::CMD_CLIP_CUT:
    case m11::CMD_CLIP_COPY_IMG:
    case m11::CMD_CLIP_PASTE:
    case m11::CMD_SELECT_ALL_FRAMES:
    case m11::CMD_DELETE_FRAME:
    case m11::CMD_DUPLICATE_FRAME:
    case m11::CMD_PAGE_SIZE_DLG:
    case m11::CMD_PAGE_PORTRAIT:
    case m11::CMD_PAGE_LANDSCAPE:
    case m11::CMD_PAGE_SAVE_SETUP:
    case m11::CMD_DOC_LOCK:
    case m11::CMD_BG_MODE_MENU:
    case m11::CMD_PAGE_INSERT:
    case m11::CMD_PAGE_DELETE:
    case m11::CMD_EXPORT_PDF_PRINT:
    case m11::CMD_EXPORT_RTF_TXT:
    case m11::CMD_EXPORT_PNG_IMG:
    case m11::CMD_EXPORT_CSV_TABLE:
    case m11::CMD_APP_EXIT:
    case m11::portable_ui::CMD_BG_WHITE_A4:             // 4029
    case m11::portable_ui::CMD_BG_LIGHT_GRAY:           // 4030
    case m11::portable_ui::CMD_BG_DARK_CANVAS:          // 4031
    case m11::portable_ui::CMD_BENCHMARK_REPORT_LAYOUT: // 4032
    case m11::portable_ui::CMD_SAVE_PROJECT_M11:        // 4033
    case m11::portable_ui::CMD_OPEN_PROJECT_M11:        // 4034
    case m11::portable_ui::CMD_TEMPLATE_GALLERY:        // 4035
    case m11::portable_ui::CMD_PRINT_NATIVE_DLG:        // 4036
    case m11::portable_ui::CMD_EXPORT_HTML_REPORT:      // 4037
    case m11::portable_ui::CMD_EXPORT_SUBFIGURES_DIR:   // 4038

    case m11::CMD_ILLUST_TEXTBOX:
    case m11::CMD_ILLUST_TEXT:
    case m11::CMD_ILLUST_NOTE:
    case m11::CMD_ILLUST_CALLOUT:
    case m11::CMD_ILLUST_COLOR_BG:
    case m11::CMD_ILLUST_IMG_FILE:
    case m11::CMD_ILLUST_SHAPE_RECT:
    case m11::CMD_ILLUST_SHAPE_CIRCLE:
    case m11::CMD_ILLUST_SHAPE_ARROW:
    case m11::CMD_ILLUST_SHAPE_LINE:
    case m11::CMD_ILLUST_DATE:
    case m11::CMD_ILLUST_PAGENUM:
    case m11::CMD_ILLUST_USERINFO:
    case m11::CMD_ILLUST_LOGO:
    case m11::CMD_ILLUST_CLEAR_ANNOTS:
    case m11::portable_ui::CMD_REPORT_HEADER_DLG:       // 4115

    case m11::CMD_STUD_LOAD:
    case m11::CMD_STUD_MULTICHANNEL:
    case m11::CMD_STUD_SAVE:
    case m11::CMD_STUD_DEVICE_INFO:
    case m11::CMD_STUD_REPLACE:
    case m11::CMD_STUD_MULTI_REPLACE:
    case m11::CMD_STUD_RENAME:
    case m11::CMD_STUD_EDIT_PROPS:
    case m11::CMD_STUD_DELETE_UNUSED:
    case m11::CMD_STUD_SYNTH_STEP:
    case m11::CMD_STUD_SYNTH_WAVE:
    case m11::CMD_STUD_SYNTH_PILLARS:

    case m11::CMD_OP_ROTATE_90:
    case m11::CMD_OP_FLIP_X:
    case m11::CMD_OP_FLIP_Y:
    case m11::CMD_OP_INVERT_Z:
    case m11::CMD_OP_Z_OFFSET_DLG:
    case m11::CMD_OP_LEVEL_DLG:
    case m11::CMD_OP_LEVEL_PLANE_FAST:
    case m11::CMD_OP_LEVEL_ROW:
    case m11::CMD_OP_FORM_DLG:
    case m11::CMD_OP_FORM_POLY2_FAST:
    case m11::CMD_OP_RESAMPLE:
    case m11::CMD_OP_FILL_NMP:
    case m11::CMD_OP_THRESH_DLG:
    case m11::CMD_OP_OUTLIERS_REMOVE:
    case m11::CMD_OP_SMOOTH_MEDIAN:
    case m11::CMD_OP_SMOOTH_GAUSS:
    case m11::CMD_OP_TIP_DECONV:
    case m11::CMD_OP_FILTER_DLG:
    case m11::CMD_OP_ISO_ROUGH_FAST:
    case m11::CMD_OP_ISO_WAVE_FAST:
    case m11::CMD_OP_FFT_FILTER:
    case m11::CMD_OP_MORPH_FILTER:
    case m11::CMD_OP_MEXICAN_7:
    case m11::CMD_OP_BANDPASS:
    case m11::CMD_OP_EXTRACT_PROF_H:
    case m11::CMD_OP_EXTRACT_PROF_DIAG:
    case m11::CMD_OP_EXTRACT_AREA:
    case m11::CMD_OP_STITCH_INFO:
    case m11::CMD_OP_MATH_DIFF:
    case m11::CMD_OP_MATH_SQ:
    case m11::CMD_OP_CLEAR_ALL:
    case m11::portable_ui::CMD_OP_EDIT_MASK:            // 4231
    case m11::portable_ui::CMD_OP_ROTATE_CCW90:         // 4232
    case m11::portable_ui::CMD_OP_SPATIAL_DLG:          // 4233

    case m11::CMD_STUDY_PSEUDO:
    case m11::CMD_STUDY_3D:
    case m11::CMD_STUDY_COLOC:
    case m11::CMD_STUDY_PARAM_TABLE:
    case m11::CMD_STUDY_DIST_MEAS:
    case m11::CMD_STUDY_STEP_HEIGHT:
    case m11::CMD_STUDY_STEP_TIGHT:
    case m11::CMD_STUDY_STEP_WIDE:
    case m11::CMD_STUDY_PARTICLES_DLG:
    case m11::CMD_STUDY_PORES_DLG:
    case m11::CMD_STUDY_SCALE_SENS:
    case m11::CMD_STUDY_SLOPE_DIST:
    case m11::CMD_STUDY_PSD_VIEW:
    case m11::CMD_STUDY_ISOTROPY:
    case m11::CMD_STUDY_ABBOTT_VIEW:
    case m11::CMD_STUDY_VOLUME_PARAMS:
    case m11::CMD_STUDY_ID_CARD:
    case m11::CMD_STUDY_OP_SUMMARY:
    case m11::portable_ui::CMD_CALIPER_DUAL:            // 4318
    case m11::portable_ui::CMD_CALIPER_STEP4:           // 4319
    case m11::portable_ui::CMD_CALIPER_ARC3:            // 4320
    case m11::portable_ui::CMD_CALIPER_OFF:             // 4321
    case m11::portable_ui::CMD_STUDY_ACF_VIEW:          // 4322
    case m11::portable_ui::CMD_STUDY_WATERFALL:         // 4323
    case m11::portable_ui::CMD_STUDY_LEAD_TWIST:        // 4324
    case m11::portable_ui::CMD_STUDY_MOTIF_DLG:         // 4325
    case m11::portable_ui::CMD_PIN_CALIPER_ANNOT:       // 4326
    case m11::portable_ui::CMD_STUDY_CD_TRENCH:         // 4327
    case m11::portable_ui::CMD_STUDY_SHELL_CAD:         // 4328
    case m11::portable_ui::CMD_OP_SEM_3D_RECON:         // 4329
    case m11::portable_ui::CMD_STUDY_SEM_COLORIZE:      // 4330
    case m11::portable_ui::CMD_STUDY_AFM_FORCE:         // 4331
    case m11::portable_ui::CMD_STUDY_FIBER_ANALYSIS:    // 4332
    case m11::portable_ui::CMD_STUDY_THICKNESS:         // 4333
    case m11::portable_ui::CMD_STUDY_FORCE_VOLUME:      // 4334
    case m11::portable_ui::CMD_STUDY_TOMOGRAPHY:        // 4335

    case m11::CMD_RES_ADD_VAR:
    case m11::CMD_RES_CALC_DLG:
    case m11::CMD_RES_STATS_SUMMARY:
    case m11::CMD_RES_HISTOGRAM:
    case m11::CMD_RES_TOLERANCE_DLG:
    case m11::CMD_RES_TOLERANCE_TOGGLE:
    case m11::CMD_RES_FILTER_ALL:
    case m11::CMD_RES_FILTER_3D:
    case m11::CMD_RES_FILTER_2D:
    case m11::CMD_RES_FILTER_SPATIAL:
    case m11::CMD_RES_EXPORT_CSV:
    case m11::CMD_RES_EXPORT_TXT:

    case m11::CMD_AUTO_SMARTFLOW_MENU:
    case m11::CMD_AUTO_SF_BASIC:
    case m11::CMD_AUTO_SF_ROUGHNESS:
    case m11::CMD_AUTO_SF_PROFILE:
    case m11::CMD_AUTO_SF_REPAIR:
    case m11::CMD_AUTO_SF_MEXICAN:
    case m11::CMD_AUTO_APPLY_TEMPLATE_QUAD:
    case m11::CMD_AUTO_APPLY_TEMPLATE_SINGLE:
    case m11::CMD_AUTO_OP_SETTINGS:
    case m11::portable_ui::CMD_AUTO_SMARTFLOW_MGR:      // 4459

    case m11::CMD_VIEW_PAGE_PANEL:
    case m11::CMD_VIEW_FAV_PANEL:
    case m11::CMD_VIEW_STATUSBAR:
    case m11::CMD_VIEW_RIGHT_PANEL:
    case m11::CMD_VIEW_SNAP_GRID:
    case m11::CMD_VIEW_SHOW_DOTS:
    case m11::CMD_VIEW_SHOW_LINES:
    case m11::CMD_VIEW_MARGINS:
    case m11::CMD_VIEW_NONPRINT:
    case m11::CMD_VIEW_ZOOM_DLG:
    case m11::CMD_VIEW_ZOOM_100:
    case m11::CMD_VIEW_ZOOM_FIT:
    case m11::CMD_VIEW_ZOOM_WIDTH:
    case m11::CMD_VIEW_ZOOM_IN:
    case m11::CMD_VIEW_ZOOM_OUT:
    case m11::CMD_VIEW_THEME_TOGGLE:
    case m11::portable_ui::CMD_VIEW_CONTINUOUS_PAGES:   // 4516
    case m11::portable_ui::CMD_VIEW_SINGLE_PAGE:        // 4517
    case m11::portable_ui::CMD_VIEW_SCREEN_FRAMES_ONLY: // 4518

    case m11::CMD_HELP_HOME_WELCOME:
    case m11::CMD_HELP_5WORDS:
    case m11::CMD_HELP_TUTORIAL:
    case m11::CMD_HELP_EXAMPLES_MENU:
    case m11::CMD_HELP_REF_GUIDE:
    case m11::CMD_HELP_DIAG_SUPPORT:
    case m11::CMD_HELP_LICENSE:
    case m11::CMD_HELP_SELECT_PRODUCT:
    case m11::portable_ui::CMD_LOCAL_COMPUTE_ENGINE:    // 4558
    case m11::portable_ui::CMD_HELP_ABOUT_PORTABLE:     // 4559
    case m11::portable_ui::CMD_TOGGLE_UI_LANG:          // 4560

    case m11::CMD_CTX_QUICK_PREPROC:
    case m11::CMD_CTX_QUICK_EXTRACT:
    case m11::CMD_CTX_FRAME_BORDER:
    case m11::CMD_CTX_FRAME_FILL:
    case m11::CMD_CTX_FRAME_TITLE:
    case m11::CMD_CTX_CURSOR_TOGGLE:
    case m11::CMD_CTX_PALETTE_MENU:
    case m11::CMD_CTX_PAL_RAINBOW:
    case m11::CMD_CTX_PAL_VIRIDIS:
    case m11::CMD_CTX_PAL_COPPER:
    case m11::CMD_CTX_PAL_GRAY:
    case m11::CMD_CTX_PAL_INVERT:
    case m11::CMD_CTX_COLORBAR_HIST:
    case m11::CMD_CTX_ENHANCE_Z_UP:
    case m11::CMD_CTX_ENHANCE_Z_DOWN:
    case m11::CMD_CTX_AXIS_DLG:
    case m11::CMD_CTX_WIREFRAME:
    case m11::CMD_CTX_EXPORT_FRAME_PNG:
    case m11::CMD_CTX_FULLSCREEN_TOGGLE:
    case m11::CMD_CTX_HIDE_FRAME:
    case m11::CMD_CTX_PROPS_DLG:
    case m11::portable_ui::CMD_TOGGLE_LIGHT_ORB:        // 4621
    case m11::portable_ui::CMD_CTX_ROBUST_LUT:          // 4622
    case CMD_FRAME_BRING_FRONT:                         // 4623
    case CMD_FRAME_SEND_BACK:                           // 4624
    case CMD_FRAME_AUTO_GRID:                           // 4625
    case CMD_FRAME_COPY_CLIP_SINGLE:                    // 4626
    case m11::portable_ui::CMD_3D_TRAJECTORY_EXPORT:    // 4627
    case m11::portable_ui::CMD_CTX_FIT_CONTENT:         // 4628
    case m11::portable_ui::CMD_CTX_ORTHO_3D:            // 4629
    case m11::portable_ui::CMD_CTX_PAL_AFM_GOLD:        // 4630
    case m11::portable_ui::CMD_CTX_PAL_IRON:            // 4631
    case m11::portable_ui::CMD_CTX_PAL_TURBO:           // 4632
    case m11::portable_ui::CMD_CTX_PAL_COOLWARM:        // 4633
    case m11::portable_ui::CMD_CTX_CONTOUR_OVERLAY:     // 4634
    case m11::portable_ui::CMD_3D_VIEW_ISO:             // 4635
    case m11::portable_ui::CMD_3D_VIEW_TOP:             // 4636
    case m11::portable_ui::CMD_3D_VIEW_FRONT:           // 4637
    case m11::portable_ui::CMD_3D_VIEW_SIDE:            // 4638
    case m11::portable_ui::CMD_3D_VIEW_RESET:           // 4639
    case m11::portable_ui::CMD_PROFILE_LOCK_REF:        // 4640
    case m11::portable_ui::CMD_CTX_XY_MARGINALS:        // 4641
    case m11::portable_ui::CMD_ALIGN_FRAMES_LEFT:       // 4642
    case m11::portable_ui::CMD_ALIGN_FRAMES_TOP:        // 4643
    case m11::portable_ui::CMD_ALIGN_FRAMES_SAME_SIZE:  // 4644
    case m11::portable_ui::CMD_ALIGN_FRAMES_DISTRIBUTE: // 4645
    case m11::portable_ui::CMD_CTX_2D_LOUPE:            // 4646
    case m11::portable_ui::CMD_CTX_3D_CUTAWAY:          // 4647
    case m11::portable_ui::CMD_TOGGLE_Z_UNIT_NM:        // 4648
    case m11::portable_ui::CMD_CTX_2D_ROI_STATS:        // 4649
    case m11::portable_ui::CMD_CTX_2D_ROI_EXTRACT:      // 4650
    case m11::portable_ui::CMD_VIEW_IMMERSIVE:          // 4651
    case m11::portable_ui::CMD_CB_SAVE_CUSTOM:          // 4652
    case m11::portable_ui::CMD_CB_LOAD_CUSTOM:          // 4653
    case 4654u:                                         // CMD_STUD_REPLACE_CUBE
    case 4655u:                                         // CMD_STUD_RENAME_ELEMENTS
    case 4656u:                                         // CMD_STUD_DELETE_CURRENT
    case 4657u:                                         // CMD_STUD_EXPORT_THIS
        return true;
    default:
        return false;
    }
}

bool CPortableMainFrame::IsPortableCommandSupported(UINT nID) const
{
    if (nID >= ID_M11_RECENT_SAMPLE_BASE && nID <= ID_M11_RECENT_SAMPLE_MAX)
    {
        const size_t idx = static_cast<size_t>(nID - ID_M11_RECENT_SAMPLE_BASE);
        return idx < m_samples.size();
    }

    return IsCommandExplicitlyHandled(nID, m_samples.size());
}

bool CPortableMainFrame::IsCommandBlockedWhenLocked(UINT nID) const
{
    if (!m_viewState.doc_locked)
        return false;

    if (nID >= ID_M11_RECENT_SAMPLE_BASE && nID <= ID_M11_RECENT_SAMPLE_MAX)
        return true;

    switch (nID)
    {
    case m11::CMD_NEW_DOC_BLANK:
    case m11::CMD_NEW_DOC_SINGLE:
    case m11::CMD_NEW_DOC_DUAL:
    case m11::CMD_NEW_DOC_QUAD:
    case m11::CMD_OPEN_SAMPLE_FILE:
    case m11::portable_ui::CMD_OPEN_PROJECT_M11: // 4034u
    case m11::portable_ui::CMD_TEMPLATE_GALLERY: // 4035u
    case m11::portable_ui::CMD_OP_EDIT_MASK:     // 4231u
    case m11::portable_ui::CMD_OP_ROTATE_CCW90:  // 4232u
    case m11::portable_ui::CMD_OP_SPATIAL_DLG:   // 4233u
    case m11::portable_ui::CMD_AUTO_SMARTFLOW_MGR:// 4459u
    case m11::portable_ui::CMD_CTX_FIT_CONTENT:  // 4628u
    case m11::portable_ui::CMD_CTX_ORTHO_3D:     // 4629u
    case m11::CMD_UNDO_OP:
    case m11::CMD_REDO_OP:
    case m11::CMD_CLIP_CUT:
    case m11::CMD_CLIP_PASTE:
    case m11::CMD_DELETE_FRAME:
    case m11::CMD_DUPLICATE_FRAME:
    case m11::CMD_PAGE_SIZE_DLG:
    case m11::CMD_PAGE_PORTRAIT:
    case m11::CMD_PAGE_LANDSCAPE:
    case m11::CMD_PAGE_SAVE_SETUP:
    case m11::CMD_BG_MODE_MENU:
    case m11::CMD_PAGE_INSERT:
    case m11::CMD_PAGE_DELETE:
    case 4029u:
    case 4030u:
    case 4031u:
    case m11::portable_ui::CMD_BENCHMARK_REPORT_LAYOUT:
    case m11::CMD_STUD_LOAD:
    case m11::CMD_STUD_MULTICHANNEL:
    case m11::CMD_STUD_REPLACE:
    case m11::CMD_STUD_RENAME:
    case m11::CMD_STUD_EDIT_PROPS:
    case m11::CMD_STUD_SYNTH_STEP:
    case m11::CMD_STUD_SYNTH_WAVE:
    case m11::CMD_STUD_SYNTH_PILLARS:
    case m11::CMD_STUDY_COLOC:
    case m11::CMD_RES_ADD_VAR:
    case m11::CMD_RES_CALC_DLG:
    case m11::CMD_CTX_QUICK_PREPROC:
    case m11::CMD_CTX_AXIS_DLG:
    case m11::CMD_CTX_HIDE_FRAME:
    case m11::CMD_CTX_PROPS_DLG:
    case m11::portable_ui::CMD_REPORT_HEADER_DLG: // 4115u
    case m11::portable_ui::CMD_STUDY_MOTIF_DLG:   // 4325u
    case m11::portable_ui::CMD_PIN_CALIPER_ANNOT: // 4326u
    case m11::portable_ui::CMD_STUDY_CD_TRENCH:   // 4327u
    case m11::portable_ui::CMD_STUDY_SHELL_CAD:   // 4328u
    case m11::portable_ui::CMD_OP_SEM_3D_RECON:   // 4329u
    case m11::portable_ui::CMD_STUDY_SEM_COLORIZE:// 4330u
    case m11::portable_ui::CMD_STUDY_AFM_FORCE:   // 4331u
    case m11::portable_ui::CMD_STUDY_FIBER_ANALYSIS:// 4332u
    case m11::portable_ui::CMD_STUDY_THICKNESS:   // 4333u
    case m11::portable_ui::CMD_STUDY_FORCE_VOLUME:// 4334u
    case m11::portable_ui::CMD_STUDY_TOMOGRAPHY:  // 4335u
    case m11::CMD_RES_TOLERANCE_DLG:
    case m11::CMD_RES_TOLERANCE_TOGGLE:
    case CMD_FRAME_BRING_FRONT:                   // 4623u
    case CMD_FRAME_SEND_BACK:                     // 4624u
    case CMD_FRAME_AUTO_GRID:                     // 4625u
    case m11::portable_ui::CMD_CTX_2D_ROI_EXTRACT:// 4650u
    case m11::portable_ui::CMD_CB_LOAD_CUSTOM:    // 4653u
    case 4654u:                                   // CMD_STUD_REPLACE_CUBE
    case 4655u:                                   // CMD_STUD_RENAME_ELEMENTS
    case 4656u:                                   // CMD_STUD_DELETE_CURRENT
        return true;
    default:
        return (nID >= m11::CMD_ILLUST_TEXTBOX && nID <= m11::CMD_ILLUST_CLEAR_ANNOTS) ||
               (nID >= m11::CMD_OP_ROTATE_90 && nID <= m11::CMD_OP_CLEAR_ALL) ||
               (nID >= m11::CMD_STUDY_PSEUDO && nID <= m11::portable_ui::CMD_STUDY_TOMOGRAPHY) ||
               (nID >= m11::CMD_AUTO_SMARTFLOW_MENU && nID <= m11::CMD_AUTO_OP_SETTINGS) ||
               (nID >= m11::portable_ui::CMD_CTX_PAL_AFM_GOLD && nID <= m11::portable_ui::CMD_ALIGN_FRAMES_DISTRIBUTE) ||
               (nID >= 4600u && nID <= 4626u &&
                nID != m11::CMD_CTX_EXPORT_FRAME_PNG &&
                nID != m11::CMD_CTX_FULLSCREEN_TOGGLE &&
                nID != CMD_FRAME_COPY_CLIP_SINGLE);
    }
}

void CPortableMainFrame::OnM11Command(UINT nID)
{
    if (nID >= ID_M11_RECENT_SAMPLE_BASE && nID <= ID_M11_RECENT_SAMPLE_MAX)
    {
        const int idx = static_cast<int>(nID - ID_M11_RECENT_SAMPLE_BASE);
        LoadSampleByIndex(idx);
        return;
    }

    if (!IsPortableCommandSupported(nID))
        return;

    if (IsCommandBlockedWhenLocked(nID))
    {
        m_statusTip = L"文档已锁定 — 请先解除锁定";
        UpdateStatusBarWidgets();
        return;
    }

    if (!m11::product::IsCommandAllowedByProductPersona(nID, m_productConfig))
    {
        m_statusTip = m11::product::GetPersonaBlockedReason(nID, m_productConfig);
        UpdateStatusBarWidgets();
        return;
    }

    switch (nID)
    {
    case m11::portable_ui::CMD_PORTABLE_FILE_BACKSTAGE: // 4001u
        OpenBackstageDialog();
        break;
    case m11::CMD_NEW_DOC_BLANK:
        PushUndoSnapshot(L"新建空白文档");
        m_viewState.layout_mode = 2;
        m_viewState.reset_frames_blank();
        m_viewState.annotations.clear();
        m_viewState.selected_annot_idx = -1;
        m_statusTip = L"已新建空白 A4 文档";
        ExecutePipeline();
        break;
    case m11::CMD_NEW_DOC_SINGLE:
        PushUndoSnapshot(L"单视图模板");
        m_viewState.apply_template_layout(0);
        m_statusTip = L"已切换至单视图模板";
        ExecutePipeline();
        break;
    case m11::CMD_NEW_DOC_DUAL:
        PushUndoSnapshot(L"双视图模板");
        m_viewState.apply_template_layout(1);
        m_statusTip = L"已切换至双视图模板";
        ExecutePipeline();
        break;
    case m11::CMD_NEW_DOC_QUAD:
        PushUndoSnapshot(L"四视图模板");
        m_viewState.apply_template_layout(2);
        m_statusTip = L"已切换至四视图模板";
        ExecutePipeline();
        break;
    case m11::CMD_OPEN_SAMPLE_FILE:
    case m11::CMD_STUD_LOAD:
        PromptOpenSampleFile();
        break;
    case m11::CMD_SAVE_SUR_FILE:
    case m11::CMD_STUD_SAVE:
        PromptSaveSurFile();
        break;
    case m11::CMD_UNDO_OP:
        UndoOp();
        break;
    case m11::CMD_REDO_OP:
        RedoOp();
        break;

    // Clipboard & Frame operations
    case m11::CMD_CLIP_CUT:
        if (m_viewState.selected_annot_idx >= 0 &&
            m_viewState.selected_annot_idx < static_cast<int>(m_viewState.annotations.size()))
        {
            PushUndoSnapshot(L"剪切注释");
            m_clipAnnot = m_viewState.annotations[static_cast<size_t>(m_viewState.selected_annot_idx)];
            m_clipHasAnnot = true;
            m_clipHasFrame = false;
            m_viewState.annotations.erase(m_viewState.annotations.begin() + m_viewState.selected_annot_idx);
            m_viewState.selected_annot_idx = -1;
            m_statusTip = L"已剪切选中注释";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        else if (m_viewState.active_frame_idx >= 0 &&
                 m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
        {
            m_clipFrame = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
            m_clipHasFrame = true;
            m_clipHasAnnot = false;
            SendMessage(WM_COMMAND, m11::CMD_DELETE_FRAME, 0);
            m_statusTip = L"已剪切研究框架";
            UpdateStatusBarWidgets();
        }
        break;
    case m11::CMD_CLIP_COPY_IMG:
        if (m_viewState.selected_annot_idx >= 0 &&
            m_viewState.selected_annot_idx < static_cast<int>(m_viewState.annotations.size()))
        {
            m_clipAnnot = m_viewState.annotations[static_cast<size_t>(m_viewState.selected_annot_idx)];
            m_clipHasAnnot = true;
            m_clipHasFrame = false;
        }
        else if (m_viewState.active_frame_idx >= 0 &&
                 m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
        {
            m_clipFrame = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
            m_clipHasFrame = true;
            m_clipHasAnnot = false;
        }
        CopyToSystemClipboard(false);
        break;
    case m11::CMD_CLIP_PASTE:
        if (m_clipHasAnnot)
        {
            PushUndoSnapshot(L"粘贴注释");
            m11::DocAnnotation pasted = m_clipAnnot;
            pasted.norm_x = (std::min)(0.85f, pasted.norm_x + 0.03f);
            pasted.norm_y = (std::min)(0.85f, pasted.norm_y + 0.03f);
            m_viewState.annotations.push_back(std::move(pasted));
            m_viewState.selected_annot_idx = static_cast<int>(m_viewState.annotations.size()) - 1;
            m_statusTip = L"已粘贴注释";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        else if (m_clipHasFrame)
        {
            PushUndoSnapshot(L"粘贴研究框架");
            m11::StudyFrameItem pasted = m_clipFrame;
            int maxBadge = 0;
            for (const auto& f : m_viewState.frames) maxBadge = (std::max)(maxBadge, f.badge_num);
            pasted.badge_num = maxBadge + 1;
            pasted.visible = true;
            pasted.selected = true;
            pasted.nx = (std::min)(1.0f - pasted.nw, pasted.nx + 0.03f);
            pasted.ny = (std::min)(1.0f - pasted.nh, pasted.ny + 0.03f);
            for (auto& f : m_viewState.frames) f.selected = false;
            m_viewState.frames.push_back(std::move(pasted));
            m_viewState.active_frame_idx = static_cast<int>(m_viewState.frames.size()) - 1;
            m_viewState.sync_legacy_from_frames();
            m_statusTip = L"已粘贴研究框架";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        break;
    case m11::CMD_SELECT_ALL_FRAMES:
        for (auto& f : m_viewState.frames)
        {
            if (f.visible) f.selected = true;
        }
        m_statusTip = L"已全选当前页面研究框架";
        UpdateStatusBarWidgets();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_DELETE_FRAME:
        if (m_viewState.selected_annot_idx >= 0 &&
            m_viewState.selected_annot_idx < static_cast<int>(m_viewState.annotations.size()))
        {
            OnCanvasAnnotationDeleted(m_viewState.selected_annot_idx);
        }
        else if (m_viewState.active_frame_idx >= 0 &&
                 m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
        {
            PushUndoSnapshot(L"删除研究框架");
            const size_t idx = static_cast<size_t>(m_viewState.active_frame_idx);
            if (m_viewState.frames.size() > 4)
                m_viewState.frames.erase(m_viewState.frames.begin() + m_viewState.active_frame_idx);
            else
            {
                m_viewState.frames[idx].visible = false;
                m_viewState.frames[idx].selected = false;
            }
            m_viewState.active_frame_idx = -1;
            for (size_t i = 0; i < m_viewState.frames.size(); ++i)
            {
                if (m_viewState.frames[i].visible)
                {
                    m_viewState.active_frame_idx = static_cast<int>(i);
                    m_viewState.frames[i].selected = true;
                    break;
                }
            }
            m_viewState.sync_legacy_from_frames();
            m_statusTip = L"已删除选中研究框架";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        break;
    case m11::CMD_DUPLICATE_FRAME:
        if (m_viewState.selected_annot_idx >= 0 &&
            m_viewState.selected_annot_idx < static_cast<int>(m_viewState.annotations.size()))
        {
            PushUndoSnapshot(L"克隆注释副本");
            m11::DocAnnotation dup = m_viewState.annotations[static_cast<size_t>(m_viewState.selected_annot_idx)];
            dup.norm_x = (std::min)(0.85f, dup.norm_x + 0.03f);
            dup.norm_y = (std::min)(0.85f, dup.norm_y + 0.03f);
            if (dup.kind == 3 && dup.target_nx >= 0.0f && dup.target_ny >= 0.0f)
            {
                dup.target_nx = (std::clamp)(dup.target_nx + 0.03f, 0.01f, 0.99f);
                dup.target_ny = (std::clamp)(dup.target_ny + 0.03f, 0.01f, 0.99f);
            }
            m_viewState.annotations.push_back(std::move(dup));
            m_viewState.selected_annot_idx = static_cast<int>(m_viewState.annotations.size()) - 1;
            m_statusTip = L"已克隆注释副本";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        else if (m_viewState.active_frame_idx >= 0 &&
                 m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
        {
            PushUndoSnapshot(L"复制研究框架副本");
            m11::StudyFrameItem dup = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
            int maxBadge = 0;
            for (const auto& f : m_viewState.frames) maxBadge = (std::max)(maxBadge, f.badge_num);
            dup.badge_num = maxBadge + 1;
            dup.visible = true;
            dup.selected = true;
            dup.nx = (std::min)(1.0f - dup.nw, dup.nx + 0.03f);
            dup.ny = (std::min)(1.0f - dup.nh, dup.ny + 0.03f);
            for (auto& f : m_viewState.frames) f.selected = false;
            m_viewState.frames.push_back(std::move(dup));
            m_viewState.active_frame_idx = static_cast<int>(m_viewState.frames.size()) - 1;
            m_viewState.sync_legacy_from_frames();
            m_statusTip = L"已复制研究框架副本";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        break;

    // Page Setup & Layout & Exports
    case m11::CMD_PAGE_SIZE_DLG:
        OpenPageSetupDialog();
        break;
    case m11::CMD_PAGE_PORTRAIT:
        OnStatusOrientPortrait();
        break;
    case m11::CMD_PAGE_LANDSCAPE:
        OnStatusOrientLandscape();
        break;
    case m11::CMD_PAGE_SAVE_SETUP:
        m_viewState.save_current_page_state();
        SavePageSetupIni();
        m_statusTip = L"已保存当前页面设置到 portable_page_setup.ini";
        UpdateStatusBarWidgets();
        break;
    case m11::CMD_DOC_LOCK:
        m_viewState.doc_locked = !m_viewState.doc_locked;
        m_statusTip = m_viewState.doc_locked ? L"文档已锁定" : L"文档已解锁";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_BG_MODE_MENU:
        PushUndoSnapshot(L"切换画布背景");
        m_viewState.bg_mode = (m_viewState.bg_mode + 1) % 3;
        m_viewState.page_bg_color = (m_viewState.bg_mode == 1)
                                  ? RGB(240, 244, 248)
                                  : (m_viewState.bg_mode == 2 ? RGB(18, 42, 60) : RGB(255, 255, 255));
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_BG_WHITE_A4: // 4029u
        PushUndoSnapshot(L"白底 A4 纸张背景");
        m_viewState.bg_mode = 0;
        m_viewState.page_bg_color = RGB(255, 255, 255);
        m_statusTip = L"画布背景：白底 A4 纸张";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_BG_LIGHT_GRAY: // 4030u
        PushUndoSnapshot(L"浅灰工作台背景");
        m_viewState.bg_mode = 1;
        m_viewState.page_bg_color = RGB(240, 244, 248);
        m_statusTip = L"画布背景：浅灰工作台";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_BG_DARK_CANVAS: // 4031u
        PushUndoSnapshot(L"深色无纸画布背景");
        m_viewState.bg_mode = 2;
        m_viewState.page_bg_color = RGB(18, 42, 60);
        m_statusTip = L"画布背景：深色无纸画布";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_BENCHMARK_REPORT_LAYOUT:
    {
        PushUndoSnapshot(L"切换原版标杆报告布局");
        m_viewState.apply_benchmark_report_layout();
        m_viewState.cut_x0 = 0.569;
        m_viewState.cut_y0 = 0.056;
        m_viewState.cut_x1 = 0.868;
        m_viewState.cut_y1 = 0.880;
        m_viewState.cursor_norm_x = 0.63915;
        m_viewState.cursor_norm_y = 0.8039;
        const double physSpanX = m_baseGrid.empty() ? 0.0 : (m_baseGrid.nx * m_baseGrid.dx_um);
        const bool isStepSample = (physSpanX > 0.0 && physSpanX <= 600.0) &&
            (m_baseGrid.name.find(L"Step") != std::wstring::npos ||
             m_baseGrid.name.find(L"step") != std::wstring::npos ||
             m_baseGrid.filepath.find(L"Step") != std::wstring::npos ||
             m_baseGrid.filepath.find(L"step") != std::wstring::npos);
        if (isStepSample)
        {
            m_viewState.prof_zoom_enabled = true;
            m_viewState.prof_zoom_x0_um = 125.6;
            m_viewState.prof_zoom_x1_um = 144.0;
        }
        else
        {
            m_viewState.prof_zoom_enabled = false;
        }
        m_viewState.rot_yaw = 0.62;
        m_viewState.rot_pitch = 0.50;
        m_viewState.zoom_3d = 1.0;
        m_statusTip = L"已切换至原版标杆报告布局";
        ExecutePipeline();
        if (m_wndView.IsAutoFitZoom())
            m_wndView.ApplyAutoFitZoomNow();
        break;
    }
    case m11::portable_ui::CMD_SAVE_PROJECT_M11: // 4033u
        PromptSaveProjectM11();
        break;
    case m11::portable_ui::CMD_OPEN_PROJECT_M11: // 4034u
        PromptOpenProjectM11();
        break;
    case m11::portable_ui::CMD_TEMPLATE_GALLERY: // 4035u
        OpenTemplateGalleryDialog();
        break;
    case m11::CMD_PAGE_INSERT: // 4022
        PushUndoSnapshot(L"插入新页面");
        m_viewState.insert_new_page();
        m_statusTip = L"已插入新分析页面";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_PAGE_DELETE: // 4023
        if (m_viewState.pages.size() > 1)
            PushUndoSnapshot(L"删除当前页面");
        m_viewState.delete_current_page();
        m_statusTip = L"已删除当前页面";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_EXPORT_PDF_PRINT: // 4024
        PromptExportPdf();
        break;
    case m11::portable_ui::CMD_PRINT_NATIVE_DLG: // 4036
        PromptPrintNativeDialog();
        break;
    case m11::portable_ui::CMD_EXPORT_HTML_REPORT: // 4037
        PromptExportHtmlReport();
        break;
    case m11::portable_ui::CMD_EXPORT_SUBFIGURES_DIR: // 4038
        PromptExportPublicationSubFigures();
        break;
    case m11::CMD_EXPORT_PNG_IMG: // 4026
        PromptExportPngImg();
        break;
    case m11::CMD_CTX_EXPORT_FRAME_PNG: // 4617
    {
        int frameIdx = m_viewState.active_frame_idx;
        if (frameIdx < 0 || frameIdx >= static_cast<int>(m_viewState.frames.size()) ||
            !m_viewState.frames[static_cast<size_t>(frameIdx)].visible)
        {
            frameIdx = -1;
            for (int fi = 0; fi < static_cast<int>(m_viewState.frames.size()); ++fi)
            {
                if (m_viewState.frames[static_cast<size_t>(fi)].visible)
                {
                    frameIdx = fi;
                    break;
                }
            }
        }
        if (frameIdx >= 0)
        {
            CFileDialog dlg(
                FALSE, _T("png"), _T("MountainsLab_Frame.png"),
                OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                _T("高清视图 PNG 图像 (*.png)|*.png||"),
                this, 0, FALSE
            );
            if (dlg.DoModal() == IDOK)
            {
                const std::wstring outPath = dlg.GetPathName().GetString();
                ScopedExportFlag exportGuard(m_viewState);
                if (m11::export_single_study_frame_png(outPath, m_viewState, frameIdx, m_curGrid, m_results, 1280, 900))
                    m_statusTip = L"已导出单视图高清 PNG: " + mt::filename_of(outPath);
                else
                    m_statusTip = L"导出单视图 PNG 失败";
                UpdateStatusBarWidgets();
            }
        }
        else
        {
            m11::prompt_and_save_window_png(GetSafeHwnd(), m_wndView.GetSafeHwnd(), L"MountainsLab_View.png");
        }
        break;
    }
    case m11::CMD_EXPORT_CSV_TABLE: // 4027 一键导出全套交付数据包
    {
        CFolderPickerDialog dlg(nullptr, OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR, this, 0);
        dlg.m_ofn.lpstrTitle = _T("选择全套交付数据包输出文件夹 (7 类标准产物)");
        if (dlg.DoModal() == IDOK)
        {
            ExportDeliveryBundleToDir(dlg.GetPathName().GetString());
        }
        break;
    }
    case m11::CMD_RES_EXPORT_CSV:   // 4410
        PromptExportCsv();
        break;
    case m11::CMD_EXPORT_RTF_TXT:   // 4025
        PromptExportRtfOrTxt();
        break;
    case m11::CMD_RES_EXPORT_TXT:   // 4411
        PromptExportTxt();
        break;
    case m11::CMD_APP_EXIT:         // 4028
        PostMessage(WM_CLOSE);
        break;

    // Tab 1: 插图 (4100..4114)
    case m11::CMD_ILLUST_TEXTBOX:
        InsertAnnotationInteractive(0, m11::i18n::Tr(L"表面形貌特征说明", L"Surface topography notes"), 0.24f, 0.11f, RGB(255, 252, 232), true);
        break;
    case m11::CMD_ILLUST_TEXT:
        InsertAnnotationInteractive(1, m11::i18n::Tr(L"ISO 25178 计量分析注释", L"ISO 25178 Metrology Annotation"), 0.24f, 0.08f, RGB(255, 255, 255), true);
        break;
    case m11::CMD_ILLUST_NOTE:
        InsertAnnotationInteractive(2, m11::i18n::Tr(L"屏幕说明：重点观察台阶边缘与粗糙度滤波结果。", L"Screen note: inspect step edges and roughness filtering."), 0.24f, 0.12f, RGB(255, 250, 205), true);
        break;
    case m11::CMD_ILLUST_CALLOUT:
        InsertAnnotationInteractive(3, m11::i18n::Tr(L"关键台阶区域", L"Key step region"), 0.20f, 0.10f, RGB(230, 245, 255), true);
        break;
    case m11::CMD_ILLUST_COLOR_BG: {
        COLORREF initCol = m_viewState.page_bg_color;
        if (m_viewState.selected_annot_idx >= 0 &&
            m_viewState.selected_annot_idx < static_cast<int>(m_viewState.annotations.size()))
        {
            initCol = m_viewState.annotations[static_cast<size_t>(m_viewState.selected_annot_idx)].bg_col;
        }
        CColorDialog dlg(initCol, CC_FULLOPEN, this);
        if (dlg.DoModal() == IDOK)
        {
            PushUndoSnapshot(L"修改背景色");
            if (m_viewState.selected_annot_idx >= 0 &&
                m_viewState.selected_annot_idx < static_cast<int>(m_viewState.annotations.size()))
            {
                m_viewState.annotations[static_cast<size_t>(m_viewState.selected_annot_idx)].bg_col = dlg.GetColor();
            }
            else
            {
                m_viewState.bg_mode = 0;
                m_viewState.page_bg_color = dlg.GetColor();
            }
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        break;
    }
    case m11::CMD_ILLUST_IMG_FILE:
        PromptInsertImageAnnotation();
        break;
    case m11::CMD_ILLUST_SHAPE_RECT:
        InsertAnnotationInteractive(4, L"", 0.18f, 0.12f, RGB(65, 158, 217), false);
        break;
    case m11::CMD_ILLUST_SHAPE_CIRCLE:
        InsertAnnotationInteractive(5, L"", 0.16f, 0.16f, RGB(65, 158, 217), false);
        break;
    case m11::CMD_ILLUST_SHAPE_ARROW:
        InsertAnnotationInteractive(6, L"", 0.16f, 0.08f, RGB(220, 45, 45), false);
        break;
    case m11::CMD_ILLUST_SHAPE_LINE:
        InsertAnnotationInteractive(7, L"", 0.18f, 0.06f, RGB(24, 92, 148), false);
        break;
    case m11::CMD_ILLUST_DATE:
        InsertAnnotationInteractive(8, L"", 0.16f, 0.06f, RGB(240, 248, 255), false);
        break;
    case m11::CMD_ILLUST_PAGENUM:
        InsertAnnotationInteractive(9, L"", 0.14f, 0.06f, RGB(240, 248, 255), false);
        break;
    case m11::CMD_ILLUST_USERINFO:
    {
        const std::wstring userTxt = (m11::i18n::IsEnglish() && m_viewState.user_info_text == L"检验员: MountainsLab Metrology")
            ? L"Inspector: MountainsLab Metrology"
            : m_viewState.user_info_text;
        InsertAnnotationInteractive(10, userTxt, 0.24f, 0.07f, RGB(245, 250, 255), true);
        break;
    }
    case m11::CMD_ILLUST_LOGO:
        InsertAnnotationInteractive(11, L"MountainsLab® Premium 11", 0.22f, 0.09f, RGB(11, 47, 76), false);
        break;
    case m11::CMD_ILLUST_CLEAR_ANNOTS:
        if (!m_viewState.annotations.empty())
            PushUndoSnapshot(L"清除全部注释");
        m_viewState.annotations.clear();
        m_viewState.selected_annot_idx = -1;
        m_statusTip = L"已清除当前页面全部注释";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_REPORT_HEADER_DLG: // 4115u
        OpenReportHeaderSetupDialog();
        break;

    // Tab 2: 案例材料 (4150..4161)
    case m11::CMD_STUD_MULTICHANNEL: // 4151
        OpenHyperspectralDialog();
        break;
    case m11::CMD_STUD_DEVICE_INFO:  // 4153
        OpenStudiablePropsDialog(true);
        break;
    case m11::CMD_STUD_REPLACE:       // 4154
        PromptReplaceStudiable();
        break;
    case m11::CMD_STUD_MULTI_REPLACE: // 4155
        OpenBatchProcessDialog();
        break;
    case m11::CMD_STUD_RENAME:        // 4156
        OpenRenameStudiableDialog();
        break;
    case m11::CMD_STUD_EDIT_PROPS:    // 4157
        OpenStudiablePropsDialog(false);
        break;
    case m11::CMD_STUD_DELETE_UNUSED: // 4158
    {
        const size_t undoSnapCnt = m_undoStack.UndoSize() + m_undoStack.RedoSize();
        const size_t gridBytesEst = (m_baseGrid.z_um.size() + m_curGrid.z_um.size()) * sizeof(double);
        const size_t undoBytesEst = undoSnapCnt * (sizeof(m11::PortableDocSnapshot) + gridBytesEst / 8ULL + m_ops.size() * 128ULL);
        m_undoStack.Clear();
        const size_t cacheBytesFreed = mt::purge_engine_caches();
        m_curGrid.z_um.shrink_to_fit();
        m_results.roughness_grid.shrink_to_fit();
        m_results.waviness_grid.shrink_to_fit();
        const size_t totalBytes = undoBytesEst + cacheBytesFreed;
        wchar_t msgBuf[160]{};
        if (totalBytes >= 1024ULL * 1024ULL)
        {
            std::swprintf(msgBuf, 160, L"已清理未引用快照与计算缓存，释放 %.2f MB 内存",
                          static_cast<double>(totalBytes) / (1024.0 * 1024.0));
        }
        else
        {
            std::swprintf(msgBuf, 160, L"已清理未引用快照与计算缓存，释放 %.1f KB (%zu B)",
                          static_cast<double>(totalBytes) / 1024.0, totalBytes);
        }
        m_statusTip = msgBuf;
        SyncAllPanes();
        break;
    }
    case m11::CMD_STUD_SYNTH_STEP: {
        mt::SampleDescriptor d{L"[校准] Calibration_Step_5um", L"", true, 0};
        LoadSampleDescriptor(d);
        break;
    }
    case m11::CMD_STUD_SYNTH_WAVE: {
        mt::SampleDescriptor d{L"[校准] Calibration_Waviness_NMP", L"", true, 1};
        LoadSampleDescriptor(d);
        break;
    }
    case m11::CMD_STUD_SYNTH_PILLARS: {
        mt::SampleDescriptor d{L"[校准] Calibration_MicroPillars", L"", true, 2};
        LoadSampleDescriptor(d);
        break;
    }

    // Tab 3: 运算符 (4200..4233)
    case m11::CMD_OP_ROTATE_90:
        PushOp("rot90", L"顺时针旋转 90°");
        break;
    case m11::portable_ui::CMD_OP_ROTATE_CCW90: // 4232
        PushOp("rot270", L"逆时针旋转 90°");
        break;
    case m11::CMD_OP_FLIP_X:
        PushOp("flip_x", L"水平镜像翻转 (Flip X)");
        break;
    case m11::CMD_OP_FLIP_Y:
        PushOp("flip_y", L"垂直镜像翻转 (Flip Y)");
        break;
    case m11::CMD_OP_INVERT_Z:
        PushOp("invert_z", L"Z 轴高度反转");
        break;
    case m11::CMD_OP_Z_OFFSET_DLG: {
        m11::ui::ZScaleDlgParams zp;
        if (m11::ui::ShowZScaleOffsetDlg(this, zp, GetPreviewGrid()))
        {
            if (zp.invert_z && std::abs(zp.scale_z - 1.0) < 1e-9 &&
                std::abs(zp.offset_um) < 1e-9 && !zp.zero_min)
            {
                PushOp("invert_z", L"Z 轴高度反转");
            }
            else
            {
                const double sc = zp.invert_z ? -zp.scale_z : zp.scale_z;
                PushOp("z_scale_offset", L"Z 缩放与偏移", 0.0, false, sc, zp.offset_um, 0.0, zp.zero_min);
            }
        }
        break;
    }
    case m11::CMD_OP_LEVEL_DLG:
        OpenLevelingDialog();
        break;
    case m11::CMD_OP_LEVEL_PLANE_FAST:
        PushOp("level_plane", L"平面校平 (LSPL)");
        break;
    case m11::CMD_OP_MATH_DIFF: // 4228u
        OpenSurfaceSubtractDialog();
        break;
    case m11::CMD_OP_LEVEL_ROW:
        PushOp("level_row", L"逐行校平 (LSLI)");
        break;
    case m11::CMD_OP_FORM_DLG:
        OpenFormRemovalDialog();
        break;
    case m11::CMD_OP_FORM_POLY2_FAST:
        PushOp("form_poly2", L"二次形状去除 (Poly2)");
        break;
    case m11::CMD_OP_RESAMPLE: {
        m11::ui::ResampleDlgParams rp;
        rp.scale_factor = 0.5;
        rp.orig_nx = m_curGrid.nx > 0 ? m_curGrid.nx : 256;
        rp.orig_ny = m_curGrid.ny > 0 ? m_curGrid.ny : 256;
        if (m11::ui::ShowResampleDlg(this, rp))
            PushOp("resample", L"重采样", 0.0, false, rp.scale_factor);
        break;
    }
    case m11::CMD_OP_FILL_NMP:
        PushOp("fill_nmp", L"填充 NMP");
        break;
    case m11::CMD_OP_THRESH_DLG: {
        m11::ui::ThreshDlgParams tp;
        if (m11::ui::ShowThresholdDlg(this, tp, GetPreviewGrid()))
            PushOp("threshold", L"阈值截断", 0.0, false, tp.low_pct, tp.high_pct, 0.0, tp.set_nmp);
        break;
    }
    case m11::CMD_OP_OUTLIERS_REMOVE: {
        const mt::StudiableGrid* pGrid = GetPreviewGrid();
        if (!pGrid || pGrid->empty()) break;
        double sk = 2.5;
        double maxSlope = 75.0;
        bool fillNmp = true;
        if (m11::ui::ShowOutliersRemoveDlg(this, *pGrid, sk, maxSlope, fillNmp))
            PushOp("remove_outliers", L"剔除异常点与 NMP 填补", 0.0, false, sk, maxSlope, 1.0, fillNmp);
        break;
    }
    case m11::CMD_OP_SMOOTH_MEDIAN:
        OpenFilterSettingsDialog(4);
        break;
    case m11::CMD_OP_SMOOTH_GAUSS:
        OpenSpatialFilterDialog(2);
        break;
    case m11::CMD_OP_STITCH_INFO: // 4227u
        OpenStitchingDialog();
        break;
    case m11::CMD_OP_TIP_DECONV: {
        m11::ui::TipDeconvDlgParams td;
        if (m11::ui::ShowTipDeconvDlg(this, td, GetPreviewGrid()))
        {
            PushOp("tip_deconv", td.conical ? L"圆锥探针去卷积" : L"球形探针去卷积",
                   0.0, false, td.radius_um, td.half_angle_deg, 0.0, td.conical);
        }
        break;
    }
    case m11::CMD_OP_FILTER_DLG:
        OpenFilterSettingsDialog(0);
        break;
    case m11::CMD_AUTO_OP_SETTINGS:
        OpenGlobalPrefsDialog();
        break;
    case m11::CMD_OP_ISO_ROUGH_FAST:
        PushOp("iso_gaussian_r", L"ISO 粗糙度 (λc)", m_pipeCfg.iso_cutoff_um, false);
        break;
    case m11::CMD_OP_ISO_WAVE_FAST:
        PushOp("iso_gaussian_w", L"ISO 波纹度 (λc)", m_pipeCfg.iso_cutoff_um, true);
        break;
    case m11::CMD_OP_FFT_FILTER:
        OpenFftSpectrumFilterDialog();
        break;
    case m11::CMD_OP_MORPH_FILTER: {
        m11::ui::MorphFilterDlgParams mp;
        if (m11::ui::ShowMorphFilterDlg(this, mp, GetPreviewGrid()))
        {
            PushOp(mp.is_closing ? "morph_close" : "morph_open",
                   mp.is_closing ? L"形态学闭运算" : L"形态学开运算",
                   0.0, false, mp.radius_px);
        }
        break;
    }
    case m11::CMD_OP_MEXICAN_7:
    case m11::portable_ui::CMD_OP_SPATIAL_DLG: // 4233
        OpenSpatialFilterDialog(0);
        break;
    case m11::CMD_OP_BANDPASS: {
        m11::ui::BandpassDlgParams bp;
        if (m11::ui::ShowBandpassDlg(this, bp, GetPreviewGrid()))
            PushOp("bandpass_iso", L"ISO 带通滤波", 0.0, false, bp.short_cutoff_um, bp.long_cutoff_um);
        break;
    }
    case m11::CMD_OP_EXTRACT_PROF_H:
        PushUndoSnapshot(L"提取水平剖面");
        m_viewState.cut_x0 = 0.0;
        m_viewState.cut_y0 = 0.5;
        m_viewState.cut_x1 = 1.0;
        m_viewState.cut_y1 = 0.5;
        m_viewState.free_cutline_armed = false;
        ExecutePipeline();
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::CMD_OP_EXTRACT_PROF_DIAG:
        m_viewState.free_cutline_armed = true;
        m_viewState.free_cutline_dragging = false;
        m_statusTip = L"请在 2D 视图上按住左键拖拽提取自由剖线（按住 Shift 可叠加多条，Esc 取消）";
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::CMD_OP_EXTRACT_AREA: {
        m11::ui::RoiDlgParams roi;
        roi.orig_nx = m_curGrid.nx > 0 ? m_curGrid.nx : 256;
        roi.orig_ny = m_curGrid.ny > 0 ? m_curGrid.ny : 256;
        if (m11::ui::ShowExtractRoiDlg(this, roi, GetPreviewGrid()))
            PushOp("extract_roi", L"ROI 区域提取", roi.h_pct, false, roi.x0_pct, roi.y0_pct, roi.w_pct);
        break;
    }
    case m11::CMD_OP_MATH_SQ: {
        m11::ui::MathTransformDlgParams mtp;
        if (m11::ui::ShowMathTransformDlg(this, mtp))
        {
            static const wchar_t* kMathNames[4] = {
                L"数学变换: 高度平方 z²", L"数学变换: 梯度幅值 |∇z|", L"数学变换: 对数增强", L"数学变换: 归一化 [0,1]"
            };
            const int idx = (std::clamp)(mtp.mode, 0, 3);
            PushOp("math_transform", kMathNames[idx], 0.0, false, static_cast<double>(idx));
        }
        break;
    }
    case m11::CMD_OP_CLEAR_ALL: // 4230
        if (!m_ops.empty())
            PushUndoSnapshot(L"清空全部算子");
        m_ops.clear();
        m_statusTip = m11::i18n::Tr(L"已清空全部算子", L"Cleared all operators");
        ExecutePipeline();
        break;
    case m11::portable_ui::CMD_OP_EDIT_MASK: // 4231
        OpenMaskEditorDialog(-1);
        break;

    // Tab 4: 案例 (4300..4317)
    case m11::CMD_STUDY_PSEUDO:
        FocusOrInsertStudyFrame(0, 0);
        break;
    case m11::CMD_STUDY_3D:
        FocusOrInsertStudyFrame(1, 0);
        break;
    case m11::CMD_STUDY_COLOC: // 4302
        OpenColocalizationDialog();
        break;
    case m11::CMD_STUDY_PARAM_TABLE:
        FocusOrInsertStudyFrame(10, 0);
        break;
    case m11::CMD_STUDY_DIST_MEAS: // 4304
        PushUndoSnapshot(L"启用双卡尺距离测量");
        m_viewState.cursor_active = true;
        m_viewState.caliper_mode = 1;
        m_statusTip = L"已启用双卡尺距离测量";
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::CMD_STUDY_STEP_HEIGHT: // 4305
        PushUndoSnapshot(L"启用四卡尺台阶/沟槽测量");
        m_pipeCfg.step_x1 = 0.35;
        m_pipeCfg.step_x2 = 0.65;
        m_viewState.caliper_mode = 2;
        ExecutePipeline();
        m_statusTip = L"已启用四卡尺台阶/沟槽测量";
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::portable_ui::CMD_CALIPER_DUAL: // 4318
        PushUndoSnapshot(L"切换双卡尺模式");
        m_viewState.caliper_mode = 1;
        m_statusTip = L"已切换至双卡尺模式 (C1/C2)";
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::portable_ui::CMD_CALIPER_STEP4: // 4319
        PushUndoSnapshot(L"切换四卡尺模式");
        m_viewState.caliper_mode = 2;
        m_statusTip = L"已切换至四卡尺台阶/沟槽模式";
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::portable_ui::CMD_CALIPER_ARC3: // 4320
        PushUndoSnapshot(L"切换三点圆弧半径模式");
        m_viewState.caliper_mode = 3;
        m_statusTip = L"已切换至三点圆弧半径模式";
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::portable_ui::CMD_CALIPER_OFF: // 4321
        PushUndoSnapshot(L"清除交互卡尺");
        m_viewState.caliper_mode = 0;
        m_statusTip = L"已清除交互卡尺";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_STUDY_ACF_VIEW: // 4322
        FocusOrInsertStudyFrame(18, 0);
        break;
    case m11::portable_ui::CMD_STUDY_WATERFALL: // 4323
        FocusOrInsertStudyFrame(19, 0);
        break;
    case m11::portable_ui::CMD_STUDY_LEAD_TWIST: // 4324
        FocusOrInsertStudyFrame(20, 0);
        break;
    case m11::portable_ui::CMD_STUDY_MOTIF_DLG: // 4325
        OpenMotifAnalysisDialog();
        break;
    case m11::portable_ui::CMD_PIN_CALIPER_ANNOT: // 4326
        PinCaliperOrCursorAnnotation();
        break;
    case m11::portable_ui::CMD_STUDY_CD_TRENCH: // 4327
        OpenCdTrenchDialog();
        break;
    case m11::portable_ui::CMD_STUDY_SHELL_CAD: // 4328
        OpenShellCadDialog();
        break;
    case m11::portable_ui::CMD_OP_SEM_3D_RECON: // 4329
        OpenSem3DReconDialog();
        break;
    case m11::portable_ui::CMD_STUDY_SEM_COLORIZE: // 4330
        OpenSemColorizeDialog();
        break;
    case m11::portable_ui::CMD_STUDY_AFM_FORCE: // 4331
        OpenAfmForceDialog();
        break;
    case m11::portable_ui::CMD_STUDY_FIBER_ANALYSIS: // 4332
        OpenFiberAnalysisDialog();
        break;
    case m11::portable_ui::CMD_STUDY_THICKNESS: // 4333
        OpenThicknessDialog();
        break;
    case m11::portable_ui::CMD_STUDY_FORCE_VOLUME: // 4334
        OpenForceVolumeDialog();
        break;
    case m11::portable_ui::CMD_STUDY_TOMOGRAPHY: // 4335
        OpenTomographyDialog();
        break;
    case m11::CMD_STUDY_STEP_TIGHT:
        PushUndoSnapshot(L"切换窄台阶卡尺窗口");
        m_pipeCfg.step_x1 = 0.43;
        m_pipeCfg.step_x2 = 0.57;
        m_viewState.caliper_mode = 2;
        ExecutePipeline();
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::CMD_STUDY_STEP_WIDE:
        PushUndoSnapshot(L"切换宽台阶卡尺窗口");
        m_pipeCfg.step_x1 = 0.22;
        m_pipeCfg.step_x2 = 0.78;
        m_viewState.caliper_mode = 2;
        ExecutePipeline();
        FocusOrInsertStudyFrame(2, 0, L"", false);
        break;
    case m11::CMD_STUDY_PARTICLES_DLG: {
        m11::ui::ParticleDlgParams pp{false, m_pipeCfg.particle_thresh_pct, m_pipeCfg.particle_min_area_um2};
        if (m11::ui::ShowParticlePoreDlg(this, pp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"粒子/孔隙分析");
            m_pipeCfg.pore_mode = pp.pore_mode;
            m_pipeCfg.particle_thresh_pct = pp.thresh_pct;
            m_pipeCfg.particle_min_area_um2 = pp.min_area_um2;
            ExecutePipeline();
            FocusOrInsertStudyFrame(5, pp.pore_mode ? 1 : 0, L"", false);
        }
        break;
    }
    case m11::CMD_STUDY_PORES_DLG: {
        m11::ui::ParticleDlgParams pp{true, m_pipeCfg.particle_thresh_pct, m_pipeCfg.particle_min_area_um2};
        if (m11::ui::ShowParticlePoreDlg(this, pp, GetPreviewGrid()))
        {
            PushUndoSnapshot(L"粒子/孔隙分析");
            m_pipeCfg.pore_mode = pp.pore_mode;
            m_pipeCfg.particle_thresh_pct = pp.thresh_pct;
            m_pipeCfg.particle_min_area_um2 = pp.min_area_um2;
            ExecutePipeline();
            FocusOrInsertStudyFrame(5, pp.pore_mode ? 1 : 0, L"", false);
        }
        break;
    }
    case m11::CMD_STUDY_SCALE_SENS:
        FocusOrInsertStudyFrame(8, 0);
        break;
    case m11::CMD_STUDY_SLOPE_DIST:
        FocusOrInsertStudyFrame(6, 0);
        break;
    case m11::CMD_STUDY_PSD_VIEW:
        FocusOrInsertStudyFrame(4, 0);
        break;
    case m11::CMD_STUDY_ISOTROPY:
        FocusOrInsertStudyFrame(7, 0);
        break;
    case m11::CMD_STUDY_ABBOTT_VIEW:
        FocusOrInsertStudyFrame(3, 0);
        break;
    case m11::CMD_STUDY_VOLUME_PARAMS:
        FocusOrInsertStudyFrame(13, 0);
        break;
    case m11::CMD_STUDY_ID_CARD:
        FocusOrInsertStudyFrame(11, 0);
        break;
    case m11::CMD_STUDY_OP_SUMMARY:
        FocusOrInsertStudyFrame(12, 0);
        break;

    // Tab 5: 结果 (4400..4411)
    case m11::CMD_RES_ADD_VAR: // 4400
        OpenResultCalculatorDialog();
        break;
    case m11::CMD_RES_CALC_DLG: // 4401
        OpenResultCalculatorDialog();
        break;
    case m11::CMD_RES_STATS_SUMMARY: // 4402
        OpenBatchProcessDialog();
        break;
    case m11::CMD_RES_HISTOGRAM: // 4403
        FocusOrInsertStudyFrame(9, 0);
        break;
    case m11::CMD_RES_TOLERANCE_DLG: // 4404
        OpenToleranceDialog(-1);
        break;
    case m11::CMD_RES_TOLERANCE_TOGGLE: // 4405
        PushUndoSnapshot(L"切换公差限判定");
        m_tolParams.enabled = !m_tolParams.enabled;
        m_viewState.tol_enabled = m_tolParams.enabled;
        m_viewState.tol_param_idx = (std::clamp)(m_tolParams.param_idx, 0, mt::kParamCount - 1);
        m_viewState.tol_min = m_tolParams.min_val;
        m_viewState.tol_max = m_tolParams.max_val;
        ++m_viewState.grid_revision;
        m_statusTip = m_tolParams.enabled
            ? m11::i18n::Tr(L"已开启公差限判定", L"Enabled tolerance QC check")
            : m11::i18n::Tr(L"已关闭公差限判定", L"Disabled tolerance QC check");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_RES_FILTER_ALL: // 4406
        m_paneResults.SetFilterCategory(0);
        break;
    case m11::CMD_RES_FILTER_3D: // 4407
        m_paneResults.SetFilterCategory(1);
        break;
    case m11::CMD_RES_FILTER_2D: // 4408
        m_paneResults.SetFilterCategory(2);
        break;
    case m11::CMD_RES_FILTER_SPATIAL: // 4409
        m_paneResults.SetFilterCategory(3);
        break;

    // Tab 6: 自动化 (4450..4458) & 帮助 (4550..4559)
    case m11::CMD_AUTO_SMARTFLOW_MENU:
    case m11::CMD_AUTO_SF_BASIC:
        ApplySmartFlowPreset(L"basic_texture_analysis", {{0, 0}, {1, 0}, {7, 0}, {10, 0}});
        break;
    case m11::CMD_AUTO_SF_ROUGHNESS:
        ApplySmartFlowPreset(L"roughness_analysis", {{0, 0}, {2, 0}, {3, 0}, {10, 2}});
        break;
    case m11::CMD_AUTO_SF_PROFILE:
        ApplySmartFlowPreset(L"profile_extraction_and_analysis", {{0, 0}, {2, 0}, {3, 0}});
        break;
    case m11::CMD_AUTO_SF_REPAIR:
        ApplySmartFlowPreset(L"repair_median", {{0, 0}, {9, 0}});
        break;
    case m11::CMD_AUTO_SF_MEXICAN:
        ApplySmartFlowPreset(L"mexican_hat_7x7", {{0, 0}, {4, 0}});
        break;
    case m11::CMD_AUTO_APPLY_TEMPLATE_QUAD:
        OpenTemplateGalleryDialog();
        break;
    case m11::CMD_AUTO_APPLY_TEMPLATE_SINGLE:
        PushUndoSnapshot(L"应用统计分析四视图模板");
        m_viewState.layout_mode = 2;
        SetStudyLayoutKinds({{0, 0}, {9, 0}, {13, 0}, {10, 0}});
        m_statusTip = L"已新建统计分析四视图文档";
        ExecutePipeline();
        break;
    case m11::portable_ui::CMD_AUTO_SMARTFLOW_MGR: // 4459
        OpenSmartFlowManagerDialog();
        break;
    case m11::CMD_HELP_HOME_WELCOME:
    case m11::CMD_HELP_TUTORIAL:
        OpenHelpQuickGuideDialog(0);
        break;
    case m11::CMD_HELP_REF_GUIDE:
        OpenHelpQuickGuideDialog(1);
        break;
    case m11::CMD_HELP_5WORDS:
        OpenHelpQuickGuideDialog(2);
        break;
    case m11::CMD_HELP_EXAMPLES_MENU:
        OpenExamplesBrowserDialog();
        break;
    case m11::CMD_HELP_LICENSE:
        m11::ui::ShowStandaloneLicenseInfoDlg(this);
        break;
    case m11::CMD_HELP_SELECT_PRODUCT:
        OpenProductConfigDialog();
        break;
    case m11::CMD_HELP_DIAG_SUPPORT:
    case m11::portable_ui::CMD_LOCAL_COMPUTE_ENGINE: // 4558u
        OpenPortableEngineStatusDialog();
        break;
    case m11::portable_ui::CMD_HELP_ABOUT_PORTABLE: // 4559u
        OpenPortableAboutDialog();
        break;
    case m11::portable_ui::CMD_TOGGLE_UI_LANG: // 4560u
        ToggleUiLanguage();
        break;

    // Tab 7: 视图 (4500..4518)
    case m11::CMD_VIEW_PAGE_PANEL: // 4500 "页面浏览器"
        SetLeftPanelVisible(!IsLeftPanelVisible());
        UpdateStatusBarWidgets();
        break;
    case m11::CMD_VIEW_FAV_PANEL:   // 4501 "工作流/收藏夹"
        SetWorkflowPanelVisible(!IsWorkflowPanelVisible());
        UpdateStatusBarWidgets();
        break;
    case m11::CMD_VIEW_RIGHT_PANEL: // 4503 "结果管理器"
        SetResultsPanelVisible(!IsResultsPanelVisible());
        UpdateStatusBarWidgets();
        break;
    case m11::CMD_VIEW_STATUSBAR: // 4502 "状态栏"
        if (m_wndStatusBar.GetSafeHwnd())
        {
            m_wndStatusBar.ShowPane(!m_wndStatusBar.IsVisible(), FALSE, TRUE);
            RecalcLayout();
        }
        UpdateStatusBarWidgets();
        break;
    case m11::CMD_VIEW_SNAP_GRID: // 4504 "对齐网格"
        m_viewState.snap_grid = !m_viewState.snap_grid;
        m_statusTip = m_viewState.snap_grid ? L"已开启磁栅吸附 (16px)" : L"已关闭磁栅吸附";
        UpdateStatusBarWidgets();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_VIEW_SHOW_DOTS: // 4505 "网格点"
        m_viewState.show_dots = !m_viewState.show_dots;
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_VIEW_SHOW_LINES: // 4506 "网格线"
        m_viewState.show_grid_lines = !m_viewState.show_grid_lines;
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_VIEW_MARGINS: // 4507 "页边距"
        m_viewState.show_margins = !m_viewState.show_margins;
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_VIEW_NONPRINT: // 4508 "非打印标记"
        m_viewState.show_nonprint = !m_viewState.show_nonprint;
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_VIEW_ZOOM_DLG: // 4509
        OpenZoomDialog();
        break;
    case m11::CMD_VIEW_ZOOM_100: // 4510 "100%"
        m_wndView.SetAutoFitZoom(false);
        ApplyZoomPercent(100);
        break;
    case m11::CMD_VIEW_ZOOM_FIT: // 4511 "整个页面"
        {
            m_wndView.SetAutoFitZoom(true, 0);
            if (!m_wndView.ApplyAutoFitZoomNow() && m_wndView.GetSafeHwnd())
            {
                CRect vrc;
                m_wndView.GetClientRect(&vrc);
                ApplyZoomDouble(m_viewState.calc_fit_whole_page_zoom(vrc.Width(), vrc.Height()));
            }
        }
        break;
    case m11::CMD_VIEW_ZOOM_WIDTH: // 4512 "页宽"
        {
            m_wndView.SetAutoFitZoom(true, 1);
            if (!m_wndView.ApplyAutoFitZoomNow() && m_wndView.GetSafeHwnd())
            {
                CRect vrc;
                m_wndView.GetClientRect(&vrc);
                ApplyZoomDouble(m_viewState.calc_fit_page_width_zoom(vrc.Width(), vrc.Height()));
            }
        }
        break;
    case m11::CMD_VIEW_ZOOM_IN: // 4513
        m_wndView.SetAutoFitZoom(false);
        ApplyZoomPercent(static_cast<int>(std::llround(m_viewState.page_zoom * 100.0)) + 15);
        break;
    case m11::CMD_VIEW_ZOOM_OUT: // 4514
        m_wndView.SetAutoFitZoom(false);
        ApplyZoomPercent(static_cast<int>(std::llround(m_viewState.page_zoom * 100.0)) - 15);
        break;
    case m11::CMD_VIEW_THEME_TOGGLE: // 4515
        ToggleTheme();
        break;
    case m11::portable_ui::CMD_VIEW_CONTINUOUS_PAGES: // 4516 "连续显示"
        m_viewState.continuous_pages = true;
        m_statusTip = L"页面显示模式：连续显示";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_VIEW_SINGLE_PAGE: // 4517 "逐页显示"
        m_viewState.continuous_pages = false;
        m_viewState.scroll_y = 0.0;
        m_statusTip = L"页面显示模式：逐页显示";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_VIEW_SCREEN_FRAMES_ONLY: // 4518 "仅屏幕显示框架"
        m_viewState.screen_frames_only = !m_viewState.screen_frames_only;
        m_statusTip = m_viewState.screen_frames_only
            ? L"已切换至仅屏幕显示框架模式"
            : L"已恢复完整纸张报告视图";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;

    // Tab 9: 表面视图 Contextual Surface View (4600..4621)
    case m11::CMD_CTX_QUICK_PREPROC: // 4600 "一键预处理"
        PushOp("fill_nmp", L"填充 NMP");
        PushOp("level_plane", L"平面校平 (LSPL)");
        break;
    case m11::CMD_CTX_QUICK_EXTRACT: // 4601 "快速提取剖面"
        SendMessage(WM_COMMAND, m11::CMD_OP_EXTRACT_PROF_H, 0);
        break;
    case m11::CMD_CTX_FRAME_BORDER: // 4602 "框架边框"
        PushUndoSnapshot(L"切换框架边框");
        m_viewState.frame_border = !m_viewState.frame_border;
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_FRAME_FILL: // 4603 "框架填充"
        PushUndoSnapshot(L"切换框架填充");
        m_viewState.frame_fill = !m_viewState.frame_fill;
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_FRAME_TITLE: // 4604 "框架标题"
        PushUndoSnapshot(L"切换框架标题");
        m_viewState.frame_title = !m_viewState.frame_title;
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_CURSOR_TOGGLE: // 4605
        PushUndoSnapshot(L"切换交互光标");
        m_viewState.cursor_active = !m_viewState.cursor_active;
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_PALETTE_MENU: // 4606
    case m11::CMD_CTX_PAL_RAINBOW: // 4607
    case m11::CMD_CTX_PAL_VIRIDIS: // 4608
    case m11::CMD_CTX_PAL_COPPER: // 4609
    case m11::CMD_CTX_PAL_GRAY: // 4610
    case m11::portable_ui::CMD_CTX_PAL_AFM_GOLD: // 4630
    case m11::portable_ui::CMD_CTX_PAL_IRON: // 4631
    case m11::portable_ui::CMD_CTX_PAL_TURBO: // 4632
    case m11::portable_ui::CMD_CTX_PAL_COOLWARM: // 4633
    {
        int pal = (m_viewState.palette_idx + 1) % m11::lut::kPaletteCount;
        switch (nID)
        {
        case m11::CMD_CTX_PAL_RAINBOW:             pal = 0; break;
        case m11::CMD_CTX_PAL_VIRIDIS:             pal = 1; break;
        case m11::CMD_CTX_PAL_COPPER:              pal = 2; break;
        case m11::CMD_CTX_PAL_GRAY:                pal = 3; break;
        case m11::portable_ui::CMD_CTX_PAL_AFM_GOLD: pal = 4; break;
        case m11::portable_ui::CMD_CTX_PAL_IRON:     pal = 5; break;
        case m11::portable_ui::CMD_CTX_PAL_TURBO:    pal = 6; break;
        case m11::portable_ui::CMD_CTX_PAL_COOLWARM: pal = 7; break;
        default: break;
        }
        const wchar_t* palName = m11::lut::GetPaletteName(pal, m11::i18n::IsEnglish());
        PushUndoSnapshot(std::wstring(L"切换色标: ") + palName);
        m_viewState.palette_idx = pal;
        m_viewState.colorbar.reset_for_palette(m_viewState.palette_idx);
        m_viewState.save_current_page_state();
        m_statusTip = std::wstring(m11::i18n::Tr(L"已切换色标: ", L"Palette: ")) + palName;
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    }
    case m11::CMD_CTX_PAL_INVERT: // 4611
        PushUndoSnapshot(L"反转色标");
        m_viewState.pal_invert = !m_viewState.pal_invert;
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_COLORBAR_HIST: // 4612
        PushUndoSnapshot(L"切换色标直方图");
        m_viewState.colorbar_hist = !m_viewState.colorbar_hist;
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_ENHANCE_Z_UP: // 4613
        PushUndoSnapshot(L"增强 Z 轴缩放");
        m_viewState.z_amp = (std::min)(5.0, m_viewState.z_amp + 0.3);
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_ENHANCE_Z_DOWN: // 4614
        PushUndoSnapshot(L"减弱 Z 轴缩放");
        m_viewState.z_amp = (std::max)(0.4, m_viewState.z_amp - 0.3);
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_AXIS_DLG: // 4615
        OpenViewPropsDialog();
        break;
    case m11::CMD_CTX_WIREFRAME: // 4616
        PushUndoSnapshot(L"切换 3D 线框");
        m_viewState.wireframe = !m_viewState.wireframe;
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_FULLSCREEN_TOGGLE: // 4618
        m_viewState.fullscreen_frame = !m_viewState.fullscreen_frame;
        m_wndView.RefreshCanvas();
        break;
    case m11::CMD_CTX_HIDE_FRAME: // 4619
        if (m_viewState.active_frame_idx >= 0 &&
            m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
        {
            PushUndoSnapshot(L"隐藏当前框架");
            m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].visible = false;
            m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].selected = false;
            m_viewState.active_frame_idx = -1;
            for (size_t i = 0; i < m_viewState.frames.size(); ++i)
            {
                if (m_viewState.frames[i].visible)
                {
                    m_viewState.active_frame_idx = static_cast<int>(i);
                    m_viewState.frames[i].selected = true;
                    break;
                }
            }
            m_viewState.sync_legacy_from_frames();
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        break;
    case m11::CMD_CTX_PROPS_DLG: // 4620
        OpenViewPropsDialog();
        break;
    case m11::portable_ui::CMD_TOGGLE_LIGHT_ORB: // 4621
        PushUndoSnapshot(L"切换 3D 光源球");
        m_viewState.show_light_orb = !m_viewState.show_light_orb;
        m_statusTip = m_viewState.show_light_orb ? L"已显示 3D 光源球 (LightOrb)" : L"已隐藏 3D 光源球";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_CTX_ROBUST_LUT: // 4622
        PushUndoSnapshot(L"切换鲁棒分位色标");
        m_viewState.auto_robust_lut = !m_viewState.auto_robust_lut;
        m_statusTip = m_viewState.auto_robust_lut
                    ? L"已开启 P1%~P99% 鲁棒分位色阶增强"
                    : L"已关闭 P1%~P99% 鲁棒分位色阶增强";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case CMD_FRAME_BRING_FRONT: // 4623
        if (m_viewState.active_frame_idx >= 0 &&
            m_viewState.active_frame_idx + 1 < static_cast<int>(m_viewState.frames.size()))
        {
            PushUndoSnapshot(L"视图置于顶层");
            auto it = m_viewState.frames.begin() + m_viewState.active_frame_idx;
            std::rotate(it, it + 1, m_viewState.frames.end());
            m_viewState.active_frame_idx = static_cast<int>(m_viewState.frames.size()) - 1;
            for (size_t i = 0; i < m_viewState.frames.size(); ++i)
                m_viewState.frames[i].selected = (static_cast<int>(i) == m_viewState.active_frame_idx);
            m_viewState.sync_legacy_from_frames();
            m_statusTip = L"已将活动视图置于顶层";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        break;
    case CMD_FRAME_SEND_BACK: // 4624
        if (m_viewState.active_frame_idx > 0 &&
            m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
        {
            PushUndoSnapshot(L"视图置于底层");
            auto it = m_viewState.frames.begin() + m_viewState.active_frame_idx;
            std::rotate(m_viewState.frames.begin(), it, it + 1);
            m_viewState.active_frame_idx = 0;
            for (size_t i = 0; i < m_viewState.frames.size(); ++i)
                m_viewState.frames[i].selected = (i == 0);
            m_viewState.sync_legacy_from_frames();
            m_statusTip = L"已将活动视图置于底层";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        break;
    case CMD_FRAME_AUTO_GRID: // 4625
    {
        std::vector<size_t> vis;
        for (size_t i = 0; i < m_viewState.frames.size(); ++i)
        {
            if (m_viewState.frames[i].visible)
                vis.push_back(i);
        }
        if (!vis.empty())
        {
            PushUndoSnapshot(L"自动网格整齐排布");
            const int n = static_cast<int>(vis.size());
            int cols = 1;
            if (n == 1) cols = 1;
            else if (n == 2) cols = m_viewState.landscape_a4 ? 2 : 1;
            else if (n <= 4) cols = 2;
            else if (n <= 6) cols = m_viewState.landscape_a4 ? 3 : 2;
            else cols = static_cast<int>(std::ceil(std::sqrt(static_cast<double>(n))));
            const int rows = (n + cols - 1) / cols;

            const float margin = 0.010f;
            const float gap = 0.015f;
            const float cellW = (1.0f - 2.0f * margin - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
            const float cellH = (1.0f - 2.0f * margin - gap * static_cast<float>(rows - 1)) / static_cast<float>(rows);
            for (int k = 0; k < n; ++k)
            {
                const int r = k / cols;
                const int c = k % cols;
                auto& f = m_viewState.frames[vis[static_cast<size_t>(k)]];
                f.nx = margin + static_cast<float>(c) * (cellW + gap);
                f.ny = margin + static_cast<float>(r) * (cellH + gap);
                f.nw = cellW;
                f.nh = cellH;
            }
            m_viewState.fullscreen_frame = false;
            m_viewState.sync_legacy_from_frames();
            m_statusTip = L"已自动网格整齐排布当前页视图";
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        break;
    }
    case CMD_FRAME_COPY_CLIP_SINGLE: // 4626
        CopyToSystemClipboard(false);
        break;
    case m11::portable_ui::CMD_3D_TRAJECTORY_EXPORT: // 4627
        OpenTrajectoryGifDialog();
        break;
    case m11::portable_ui::CMD_CTX_FIT_CONTENT: // 4628
        PushUndoSnapshot(L"自动调整内容视图");
        m_viewState.zoom_3d = 1.0;
        m_viewState.pan_3d_x = 0.0;
        m_viewState.pan_3d_y = 0.0;
        m_viewState.z_amp = 1.4;
        m_viewState.rot_yaw = 0.62;
        m_viewState.rot_pitch = 0.56;
        m_viewState.prof_zoom_enabled = false;
        if (m_viewState.active_frame_idx >= 0 &&
            m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()))
        {
            auto& fr = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
            if (fr.use_custom_style) fr.custom_z_amp = 1.4;
        }
        m_statusTip = L"已重置 3D/2D 视图缩放与平移位置";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_CTX_ORTHO_3D: // 4629
        PushUndoSnapshot(L"切换正交/透视投影");
        m_viewState.ortho_3d = !m_viewState.ortho_3d;
        m_statusTip = m_viewState.ortho_3d ? L"已切换为 3D 正交投影" : L"已切换为 3D 透视投影";
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_CTX_CONTOUR_OVERLAY: // 4634
    {
        PushUndoSnapshot(L"切换 2D 等高线叠加");
        bool nextOn = !m_viewState.show_contours_2d;
        if (m_viewState.active_frame_idx >= 0 &&
            m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()) &&
            m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].use_custom_style)
        {
            auto& fr = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
            fr.custom_contours_2d = !fr.custom_contours_2d;
            nextOn = fr.custom_contours_2d;
        }
        else
        {
            m_viewState.show_contours_2d = nextOn;
        }
        m_statusTip = nextOn
            ? m11::i18n::Tr(L"已开启 2D 等高线叠加", L"Enabled 2D contour lines")
            : m11::i18n::Tr(L"已关闭 2D 等高线叠加", L"Disabled 2D contour lines");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    }
    case m11::portable_ui::CMD_3D_VIEW_ISO:   // 4635
    case m11::portable_ui::CMD_3D_VIEW_TOP:   // 4636
    case m11::portable_ui::CMD_3D_VIEW_FRONT: // 4637
    case m11::portable_ui::CMD_3D_VIEW_SIDE:  // 4638
    case m11::portable_ui::CMD_3D_VIEW_RESET: // 4639
    {
        PushUndoSnapshot(L"切换 3D 视角预设");
        double yaw = 0.62, pitch = 0.50;
        bool ortho = false;
        const wchar_t* labelZh = L"已切换至标准等轴测视角";
        const wchar_t* labelEn = L"Switched 3D view: Isometric";
        if (nID == m11::portable_ui::CMD_3D_VIEW_TOP)
        {
            yaw = 0.0; pitch = 1.55; ortho = true;
            labelZh = L"已切换至俯视正交 (Top XY)";
            labelEn = L"Switched 3D view: Top XY";
        }
        else if (nID == m11::portable_ui::CMD_3D_VIEW_FRONT)
        {
            yaw = 0.0; pitch = 0.05; ortho = true;
            labelZh = L"已切换至正视截面 (Front XZ)";
            labelEn = L"Switched 3D view: Front XZ";
        }
        else if (nID == m11::portable_ui::CMD_3D_VIEW_SIDE)
        {
            yaw = 1.5708; pitch = 0.05; ortho = true;
            labelZh = L"已切换至侧视截面 (Side YZ)";
            labelEn = L"Switched 3D view: Side YZ";
        }
        else if (nID == m11::portable_ui::CMD_3D_VIEW_RESET)
        {
            yaw = 0.62; pitch = 0.50; ortho = false;
            m_viewState.zoom_3d = 1.0;
            m_viewState.pan_3d_x = 0.0;
            m_viewState.pan_3d_y = 0.0;
            m_viewState.z_amp = 1.4;
            m_viewState.shell_zoom = 0.0;
            m_viewState.shell_yaw = 0.0;
            m_viewState.shell_pitch = 0.0;
            labelZh = L"已重置 3D 视角与平移";
            labelEn = L"Reset 3D view & pan";
        }
        m_viewState.rot_yaw = yaw;
        m_viewState.rot_pitch = pitch;
        m_viewState.ortho_3d = ortho;
        if (nID != m11::portable_ui::CMD_3D_VIEW_RESET && m_viewState.shell_zoom > 0.0)
        {
            m_viewState.shell_yaw = yaw;
            m_viewState.shell_pitch = pitch;
        }
        m_statusTip = m11::i18n::Tr(labelZh, labelEn);
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    }
    case m11::portable_ui::CMD_PROFILE_LOCK_REF: // 4640
        PushUndoSnapshot(m_viewState.has_ref_profile ? L"清除参考剖面" : L"锁定参考剖面");
        m11::ToggleOrLockReferenceProfile(m_viewState, m_curGrid, m_results);
        m_viewState.save_current_page_state();
        m_statusTip = m_viewState.has_ref_profile
            ? m11::i18n::Tr(L"已锁定当前剖面为参考基准", L"Locked reference profile")
            : m11::i18n::Tr(L"已清除参考剖面", L"Cleared reference profile");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_CTX_XY_MARGINALS: // 4641
    {
        PushUndoSnapshot(L"切换 2D 正交双截面");
        bool nextOn = !m_viewState.show_xy_marginals_2d;
        if (m_viewState.active_frame_idx >= 0 &&
            m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()) &&
            m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].use_custom_style)
        {
            auto& fr = m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)];
            fr.custom_xy_marginals_2d = !fr.custom_xy_marginals_2d;
            nextOn = fr.custom_xy_marginals_2d;
        }
        else
        {
            m_viewState.show_xy_marginals_2d = nextOn;
        }
        m_viewState.save_current_page_state();
        m_statusTip = nextOn
            ? m11::i18n::Tr(L"已开启 2D 正交双截面", L"Enabled 2D X-Y marginal profiles")
            : m11::i18n::Tr(L"已关闭 2D 正交双截面", L"Disabled 2D X-Y marginal profiles");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    }
    case m11::portable_ui::CMD_ALIGN_FRAMES_LEFT:       // 4642
    case m11::portable_ui::CMD_ALIGN_FRAMES_TOP:        // 4643
    case m11::portable_ui::CMD_ALIGN_FRAMES_SAME_SIZE:  // 4644
    case m11::portable_ui::CMD_ALIGN_FRAMES_DISTRIBUTE: // 4645
        AlignOrDistributeFrames(nID);
        break;
    case m11::portable_ui::CMD_CTX_2D_LOUPE:            // 4646
        m_viewState.show_2d_loupe = !m_viewState.show_2d_loupe;
        m_statusTip = m_viewState.show_2d_loupe
            ? m11::i18n::Tr(L"已开启 2D 4× 放大镜", L"2D 4x loupe enabled")
            : m11::i18n::Tr(L"已关闭 2D 放大镜", L"2D loupe disabled");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_CTX_3D_CUTAWAY:          // 4647
        PushUndoSnapshot(m_viewState.cutaway_3d ? L"关闭 3D 剖切截面" : L"开启 3D 剖切截面");
        m_viewState.cutaway_3d = !m_viewState.cutaway_3d;
        m_viewState.save_current_page_state();
        m_statusTip = m_viewState.cutaway_3d
            ? m11::i18n::Tr(L"已开启 3D 实体剖切截面", L"3D solid cutaway enabled")
            : m11::i18n::Tr(L"已关闭 3D 剖切截面", L"3D cutaway disabled");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_TOGGLE_Z_UNIT_NM:        // 4648
        PushUndoSnapshot(m_viewState.display_z_in_nm ? L"切换为微米显示 (µm)" : L"切换为纳米显示 (nm)");
        m_viewState.display_z_in_nm = !m_viewState.display_z_in_nm;
        m_viewState.save_current_page_state();
        m_statusTip = m_viewState.display_z_in_nm
            ? m11::i18n::Tr(L"已切换为纳米显示 (nm)", L"Switched height unit to nm")
            : m11::i18n::Tr(L"已切换为微米显示 (µm)", L"Switched height unit to µm");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_CTX_2D_ROI_STATS:        // 4649
        PushUndoSnapshot(m_viewState.show_2d_roi_stats ? L"关闭 2D 微区统计框" : L"开启 2D 微区统计框");
        m_viewState.show_2d_roi_stats = !m_viewState.show_2d_roi_stats;
        m_viewState.save_current_page_state();
        m_statusTip = m_viewState.show_2d_roi_stats
            ? m11::i18n::Tr(L"已开启 2D 微区实时统计框", L"Enabled 2D live ROI quick-stats")
            : m11::i18n::Tr(L"已关闭 2D 微区实时统计框", L"Disabled 2D live ROI quick-stats");
        SyncAllPanes();
        m_wndView.RefreshCanvas();
        break;
    case m11::portable_ui::CMD_CTX_2D_ROI_EXTRACT:      // 4650
        ExtractRoiToWorkflow();
        break;
    case m11::portable_ui::CMD_VIEW_IMMERSIVE:          // 4651
        ToggleImmersiveCanvasMode();
        break;
    case m11::portable_ui::CMD_CB_SAVE_CUSTOM:          // 4652
    {
        m_viewState.colorbar.ensure_synced_palette(m_viewState.palette_idx);
        const std::wstring palPath = ResolveCustomPaletteIniPath();
        if (m11::lut::SaveCustomPaletteIni(palPath, m_viewState.colorbar, m_viewState.palette_idx, m_viewState.pal_invert))
        {
            RefreshCustomPaletteCachedState();
            m_statusTip = std::wstring(m11::i18n::Tr(
                L"已保存自定义多停靠点色板: ", L"Saved custom multi-stop palette: ")) + mt::filename_of(palPath);
        }
        else
        {
            m_statusTip = m11::i18n::Tr(L"保存自定义色板失败", L"Failed to save custom palette");
        }
        UpdateStatusBarWidgets();
        break;
    }
    case m11::portable_ui::CMD_CB_LOAD_CUSTOM:          // 4653
    {
        const std::wstring palPath = ResolveCustomPaletteIniPath();
        m11::lut::InteractiveColorbarState loadedCb = m_viewState.colorbar;
        int loadedPal = m_viewState.palette_idx;
        bool loadedInv = m_viewState.pal_invert;
        if (m11::lut::LoadCustomPaletteIni(palPath, loadedCb, &loadedPal, &loadedInv))
        {
            RefreshCustomPaletteCachedState();
            PushUndoSnapshot(L"载入自定义色板");
            m_viewState.colorbar = loadedCb;
            m_viewState.palette_idx = loadedPal;
            m_viewState.pal_invert = loadedInv;
            m_viewState.save_current_page_state();
            m_statusTip = std::wstring(m11::i18n::Tr(
                L"已载入自定义多停靠点色板: ", L"Loaded custom multi-stop palette: ")) + mt::filename_of(palPath);
            SyncAllPanes();
            m_wndView.RefreshCanvas();
        }
        else
        {
            m_statusTip = m11::i18n::Tr(L"尚未保存自定义色板", L"No saved custom palette found");
            UpdateStatusBarWidgets();
        }
        break;
    }
    case 4654u: // CMD_STUD_REPLACE_CUBE
        PromptReplaceCubeOrStudiable();
        break;
    case 4655u: // CMD_STUD_RENAME_ELEMENTS
        OpenRenameStudiableDialog();
        break;
    case 4656u: // CMD_STUD_DELETE_CURRENT
        DeleteCurrentStudiable();
        break;
    case 4657u: // CMD_STUD_EXPORT_THIS
        PromptExportThisStudiable();
        break;
    default:
        break;
    }
}

void CPortableMainFrame::ExtractRoiToWorkflow()
{
    if (m_viewState.doc_locked || m_curGrid.empty() || m_curGrid.ny <= 1)
        return;

    double x0 = (std::clamp)(m_viewState.roi_nx0, 0.0, 1.0);
    double y0 = (std::clamp)(m_viewState.roi_ny0, 0.0, 1.0);
    double x1 = (std::clamp)(m_viewState.roi_nx1, 0.0, 1.0);
    double y1 = (std::clamp)(m_viewState.roi_ny1, 0.0, 1.0);
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);

    const double wPct = (std::max)(2.0, (x1 - x0) * 100.0);
    const double hPct = (std::max)(2.0, (y1 - y0) * 100.0);
    PushOp("extract_roi", L"微区提取 (ROI)", hPct, false, x0 * 100.0, y0 * 100.0, wPct, false);
    m_viewState.show_2d_roi_stats = false;
    m_viewState.roi_nx0 = 0.25;
    m_viewState.roi_ny0 = 0.25;
    m_viewState.roi_nx1 = 0.75;
    m_viewState.roi_ny1 = 0.75;
    m_viewState.save_current_page_state();
    SyncAllPanes();
    m_wndView.RefreshCanvas();
    m_statusTip = m11::i18n::Tr(L"已提取微区为工作流算子", L"Extracted ROI as workflow operator");
    UpdateStatusBarWidgets();
}

void CPortableMainFrame::ToggleImmersiveCanvasMode()
{
    if (!m_bImmersiveMode)
    {
        m_preImmersivePageVis = (m_hostPageViewer.GetSafeHwnd() != nullptr) && (m_hostPageViewer.IsVisible() != FALSE);
        m_preImmersiveExplorerVis = (m_hostFileExplorer.GetSafeHwnd() != nullptr) && (m_hostFileExplorer.IsVisible() != FALSE);
        m_preImmersiveWorkflowVis = (m_hostWorkflow.GetSafeHwnd() != nullptr) && (m_hostWorkflow.IsVisible() != FALSE);
        m_preImmersiveResultsVis = (m_hostResults.GetSafeHwnd() != nullptr) && (m_hostResults.IsVisible() != FALSE);

        if (m_hostPageViewer.GetSafeHwnd())   m_hostPageViewer.ShowPane(FALSE, FALSE, FALSE);
        if (m_hostFileExplorer.GetSafeHwnd()) m_hostFileExplorer.ShowPane(FALSE, FALSE, FALSE);
        if (m_hostWorkflow.GetSafeHwnd())     m_hostWorkflow.ShowPane(FALSE, FALSE, FALSE);
        if (m_hostResults.GetSafeHwnd())      m_hostResults.ShowPane(FALSE, FALSE, FALSE);
        m_wndWorkspace.SetTabBarVisible(false);
        m_bImmersiveMode = true;
        m_statusTip = m11::i18n::Tr(L"已进入 F11 沉浸大画布模式", L"Entered F11 immersive canvas mode");
    }
    else
    {
        if (m_hostPageViewer.GetSafeHwnd())   m_hostPageViewer.ShowPane(m_preImmersivePageVis ? TRUE : FALSE, FALSE, FALSE);
        if (m_hostFileExplorer.GetSafeHwnd()) m_hostFileExplorer.ShowPane(m_preImmersiveExplorerVis ? TRUE : FALSE, FALSE, FALSE);
        if (m_hostWorkflow.GetSafeHwnd())     m_hostWorkflow.ShowPane(m_preImmersiveWorkflowVis ? TRUE : FALSE, FALSE, FALSE);
        if (m_hostResults.GetSafeHwnd())      m_hostResults.ShowPane(m_preImmersiveResultsVis ? TRUE : FALSE, FALSE, FALSE);
        m_wndWorkspace.SetTabBarVisible(true);
        m_bImmersiveMode = false;
        m_statusTip = m11::i18n::Tr(L"已退出沉浸模式并恢复侧边栏", L"Exited immersive mode & restored panes");
    }

    AdjustDockingLayout();
    RecalcLayout();
    m_wndWorkspace.UpdateChildLayout();
    m_wndView.SetAutoFitZoom(true, 0);
    if (!m_wndView.ApplyAutoFitZoomNow() && m_wndView.GetSafeHwnd())
    {
        CRect vrc;
        m_wndView.GetClientRect(&vrc);
        if (vrc.Width() > 40 && vrc.Height() > 40)
            ApplyZoomDouble(m_viewState.calc_fit_whole_page_zoom(vrc.Width(), vrc.Height()));
    }
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

std::wstring CPortableMainFrame::ResolveCustomPaletteIniPath() const
{
    if (!m_customPaletteOverridePath.empty())
        return m_customPaletteOverridePath;
    return m11::lut::GetDefaultCustomPaletteIniPath();
}

void CPortableMainFrame::RefreshCustomPaletteCachedState()
{
    m_hasCustomPaletteCached = m11::lut::CustomPaletteIniExists(ResolveCustomPaletteIniPath());
}

void CPortableMainFrame::AlignOrDistributeFrames(UINT cmdId)
{
    std::vector<size_t> selVis;
    std::vector<size_t> allVis;
    for (size_t i = 0; i < m_viewState.frames.size(); ++i)
    {
        const auto& fr = m_viewState.frames[i];
        if (!fr.visible)
            continue;
        allVis.push_back(i);
        if (fr.selected)
            selVis.push_back(i);
    }

    const size_t minNeeded = (cmdId == m11::portable_ui::CMD_ALIGN_FRAMES_DISTRIBUTE) ? 3u : 2u;
    std::vector<size_t> targets = (selVis.size() >= minNeeded) ? selVis : allVis;
    if (targets.size() < minNeeded)
        return;

    PushUndoSnapshot(L"对齐与分布研究框");

    if (cmdId == m11::portable_ui::CMD_ALIGN_FRAMES_LEFT)
    {
        float minNx = 1.0f;
        for (size_t idx : targets)
            minNx = (std::min)(minNx, m_viewState.frames[idx].nx);
        for (size_t idx : targets)
        {
            auto& fr = m_viewState.frames[idx];
            fr.nx = (std::clamp)(minNx, 0.0f, (std::max)(0.0f, 1.0f - fr.nw));
        }
    }
    else if (cmdId == m11::portable_ui::CMD_ALIGN_FRAMES_TOP)
    {
        float minNy = 1.0f;
        for (size_t idx : targets)
            minNy = (std::min)(minNy, m_viewState.frames[idx].ny);
        for (size_t idx : targets)
        {
            auto& fr = m_viewState.frames[idx];
            fr.ny = (std::clamp)(minNy, 0.0f, (std::max)(0.0f, 1.0f - fr.nh));
        }
    }
    else if (cmdId == m11::portable_ui::CMD_ALIGN_FRAMES_SAME_SIZE)
    {
        size_t refIdx = targets[0];
        if (m_viewState.active_frame_idx >= 0)
        {
            const size_t act = static_cast<size_t>(m_viewState.active_frame_idx);
            if (std::find(targets.begin(), targets.end(), act) != targets.end())
                refIdx = act;
        }
        const float refW = (std::clamp)(m_viewState.frames[refIdx].nw, 0.05f, 1.0f);
        const float refH = (std::clamp)(m_viewState.frames[refIdx].nh, 0.05f, 1.0f);
        for (size_t idx : targets)
        {
            auto& fr = m_viewState.frames[idx];
            fr.nx = (std::min)(fr.nx, (std::max)(0.0f, 1.0f - refW));
            fr.ny = (std::min)(fr.ny, (std::max)(0.0f, 1.0f - refH));
            fr.nw = refW;
            fr.nh = refH;
        }
    }
    else if (cmdId == m11::portable_ui::CMD_ALIGN_FRAMES_DISTRIBUTE)
    {
        std::sort(targets.begin(), targets.end(), [&](size_t a, size_t b) {
            const auto& fa = m_viewState.frames[a];
            const auto& fb = m_viewState.frames[b];
            if (std::abs(fa.nx - fb.nx) > 1e-4f)
                return fa.nx < fb.nx;
            if (std::abs(fa.ny - fb.ny) > 1e-4f)
                return fa.ny < fb.ny;
            return a < b;
        });

        constexpr float kMinGap = 0.014f;
        const size_t n = targets.size();
        const float leftMost = m_viewState.frames[targets.front()].nx;
        float rightMost = 0.0f;
        float sumW = 0.0f;
        for (size_t idx : targets)
        {
            auto& fr = m_viewState.frames[idx];
            fr.nw = (std::max)(0.05f, fr.nw);
            fr.nh = (std::max)(0.05f, fr.nh);
            rightMost = (std::max)(rightMost, fr.nx + fr.nw);
            sumW += fr.nw;
        }

        const float minGapTotal = kMinGap * static_cast<float>(n - 1);
        const float rawSpan = rightMost - leftMost;
        if (sumW + minGapTotal <= rawSpan + 1e-5f && leftMost >= 0.0f && rightMost <= 0.99f)
        {
            const float gap = (rawSpan - sumW) / static_cast<float>(n - 1);
            float curX = m_viewState.frames[targets.front()].nx + m_viewState.frames[targets.front()].nw + gap;
            for (size_t k = 1; k + 1 < n; ++k)
            {
                auto& fr = m_viewState.frames[targets[k]];
                fr.nx = (std::clamp)(curX, 0.0f, (std::max)(0.0f, 1.0f - fr.nw));
                curX = fr.nx + fr.nw + gap;
            }
        }
        else
        {
            const float leftStart = 0.015f;
            const float availSpan = (std::min)(0.985f - leftStart, (std::max)(rawSpan, 0.97f));
            const float usableW = (std::max)(0.05f * static_cast<float>(n), availSpan - minGapTotal);
            if (sumW > usableW + 1e-6f)
            {
                const float scale = usableW / sumW;
                for (size_t idx : targets)
                {
                    auto& fr = m_viewState.frames[idx];
                    fr.nw = (std::max)(0.05f, fr.nw * scale);
                }
            }
            float newSumW = 0.0f;
            for (size_t idx : targets)
                newSumW += m_viewState.frames[idx].nw;
            const float gap = (std::max)(kMinGap, (availSpan - newSumW) / static_cast<float>(n - 1));
            float curX = leftStart;
            for (size_t k = 0; k < n; ++k)
            {
                auto& fr = m_viewState.frames[targets[k]];
                fr.nx = curX;
                if (fr.nx + fr.nw > 0.988f)
                    fr.nw = (std::max)(0.04f, 0.988f - fr.nx);
                curX = fr.nx + fr.nw + gap;
            }

            // Stage 34A: Smart row-pack — align packed row top to min_ny and avoid overlapping unselected lower frames
            float minNy = 1.0f;
            for (size_t idx : targets)
                minNy = (std::min)(minNy, (std::clamp)(m_viewState.frames[idx].ny, 0.015f, 0.90f));
            bool hasLowerUnselected = false;
            float unselectedMinNy = 1.0f;
            for (size_t fi = 0; fi < m_viewState.frames.size(); ++fi)
            {
                const auto& ufr = m_viewState.frames[fi];
                if (!ufr.visible) continue;
                if (std::find(targets.begin(), targets.end(), fi) != targets.end())
                    continue;
                if (ufr.ny > minNy + 0.15f)
                {
                    hasLowerUnselected = true;
                    unselectedMinNy = (std::min)(unselectedMinNy, ufr.ny);
                }
            }
            const float maxRowH = hasLowerUnselected
                ? (std::max)(0.12f, unselectedMinNy - minNy - 0.015f)
                : (0.985f - minNy);
            for (size_t idx : targets)
            {
                auto& fr = m_viewState.frames[idx];
                fr.ny = minNy;
                fr.nh = (std::min)(fr.nh, maxRowH);
            }
        }

        for (size_t idx : targets)
        {
            auto& fr = m_viewState.frames[idx];
            fr.ny = (std::clamp)(fr.ny, 0.015f, 0.935f);
            if (fr.ny + fr.nh > 0.985f)
            {
                const float vScale = (0.985f - fr.ny) / (std::max)(fr.nh, 0.05f);
                fr.nh = (std::max)(0.05f, fr.nh * vScale);
            }
        }
    }

    m_viewState.fullscreen_frame = false;
    m_viewState.sync_legacy_from_frames();
    m_viewState.save_current_page_state();
    m_statusTip = m11::i18n::Tr(L"已对齐多个研究框", L"Aligned multiple study frames");
    SyncAllPanes();
    m_wndView.RefreshCanvas();
}

void CPortableMainFrame::OnUpdateM11Command(CCmdUI* pCmdUI)
{
    const UINT id = pCmdUI->m_nID;
    if (!IsPortableCommandSupported(id))
    {
        pCmdUI->Enable(FALSE);
        pCmdUI->SetCheck(0);
        return;
    }

    bool bEnable = !IsCommandBlockedWhenLocked(id);

    const mt::StudiableGrid* pUpdGrid = GetPreviewGrid();
    const bool hasGrid = (pUpdGrid && !pUpdGrid->empty());
    const bool is1D = hasGrid && (pUpdGrid->nx <= 1 || pUpdGrid->ny <= 1);
    const bool can2D = hasGrid && !is1D;

    switch (id)
    {
    case m11::CMD_OP_ROTATE_90:
    case m11::portable_ui::CMD_OP_ROTATE_CCW90:
    case m11::portable_ui::CMD_OP_SPATIAL_DLG:
    case m11::CMD_OP_MATH_DIFF:
    case m11::CMD_OP_STITCH_INFO:
    case m11::CMD_OP_EXTRACT_PROF_H:
    case m11::CMD_OP_EXTRACT_PROF_DIAG:
    case m11::CMD_OP_EXTRACT_AREA:
    case m11::portable_ui::CMD_OP_EDIT_MASK:
    case m11::CMD_STUDY_COLOC:
    case m11::CMD_STUDY_PARTICLES_DLG:
    case m11::CMD_STUDY_PORES_DLG:
        bEnable = !m_viewState.doc_locked && can2D;
        break;
    case m11::CMD_STUDY_3D:
    case m11::portable_ui::CMD_3D_TRAJECTORY_EXPORT:
    case m11::CMD_STUDY_SLOPE_DIST:
    case m11::CMD_STUDY_ISOTROPY:
    case m11::CMD_STUDY_VOLUME_PARAMS:
    case m11::portable_ui::CMD_STUDY_ACF_VIEW:
    case m11::portable_ui::CMD_STUDY_WATERFALL:
        bEnable = can2D;
        break;
    case m11::CMD_UNDO_OP:
        if (!m_viewState.doc_locked) bEnable = m_undoStack.CanUndo();
        break;
    case m11::CMD_REDO_OP:
        if (!m_viewState.doc_locked) bEnable = m_undoStack.CanRedo();
        break;
    case m11::CMD_OP_CLEAR_ALL:
        if (!m_viewState.doc_locked) bEnable = !m_ops.empty();
        break;
    case m11::CMD_CLIP_PASTE:
        if (!m_viewState.doc_locked) bEnable = (m_clipHasAnnot || m_clipHasFrame);
        break;
    case m11::CMD_CLIP_CUT:
    case m11::CMD_DELETE_FRAME:
    case m11::CMD_DUPLICATE_FRAME:
        if (!m_viewState.doc_locked)
        {
            const bool hasSel = (m_viewState.selected_annot_idx >= 0) ||
                                (m_viewState.active_frame_idx >= 0 &&
                                 m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()) &&
                                 m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].visible);
            bEnable = hasSel;
        }
        break;
    case m11::CMD_PAGE_DELETE:
        if (!m_viewState.doc_locked) bEnable = (m_viewState.pages.size() > 1);
        break;
    case m11::CMD_DOC_LOCK:
        pCmdUI->SetCheck(m_viewState.doc_locked ? 1 : 0);
        break;
    case m11::CMD_PAGE_PORTRAIT:
        pCmdUI->SetCheck(!m_viewState.landscape_a4 ? 1 : 0);
        break;
    case m11::CMD_PAGE_LANDSCAPE:
        pCmdUI->SetCheck(m_viewState.landscape_a4 ? 1 : 0);
        break;
    case m11::CMD_NEW_DOC_SINGLE:
        pCmdUI->SetCheck(m_viewState.layout_mode == 0 ? 1 : 0);
        break;
    case m11::CMD_NEW_DOC_DUAL:
        pCmdUI->SetCheck(m_viewState.layout_mode == 1 ? 1 : 0);
        break;
    case m11::CMD_NEW_DOC_QUAD:
        pCmdUI->SetCheck(m_viewState.layout_mode == 2 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_BENCHMARK_REPORT_LAYOUT:
        pCmdUI->SetCheck(m_viewState.layout_mode == 3 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_BG_WHITE_A4:
        pCmdUI->SetRadio(m_viewState.bg_mode == 0 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_BG_LIGHT_GRAY:
        pCmdUI->SetRadio(m_viewState.bg_mode == 1 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_BG_DARK_CANVAS:
        pCmdUI->SetRadio(m_viewState.bg_mode == 2 ? 1 : 0);
        break;
    case m11::CMD_VIEW_PAGE_PANEL:
        pCmdUI->SetCheck(IsLeftPanelVisible() ? 1 : 0);
        break;
    case m11::CMD_VIEW_FAV_PANEL:
        pCmdUI->SetCheck(IsWorkflowPanelVisible() ? 1 : 0);
        break;
    case m11::CMD_VIEW_RIGHT_PANEL:
        pCmdUI->SetCheck(IsResultsPanelVisible() ? 1 : 0);
        break;
    case m11::portable_ui::CMD_VIEW_SCREEN_FRAMES_ONLY: // 4518
        pCmdUI->SetCheck(m_viewState.screen_frames_only ? 1 : 0);
        break;
    case m11::CMD_VIEW_STATUSBAR:
        pCmdUI->SetCheck((m_wndStatusBar.GetSafeHwnd() && m_wndStatusBar.IsVisible()) ? 1 : 0);
        break;
    case m11::CMD_VIEW_SNAP_GRID:
        pCmdUI->SetCheck(m_viewState.snap_grid ? 1 : 0);
        break;
    case m11::CMD_VIEW_SHOW_DOTS:
        pCmdUI->SetCheck(m_viewState.show_dots ? 1 : 0);
        break;
    case m11::CMD_VIEW_SHOW_LINES:
        pCmdUI->SetCheck(m_viewState.show_grid_lines ? 1 : 0);
        break;
    case m11::CMD_VIEW_MARGINS:
        pCmdUI->SetCheck(m_viewState.show_margins ? 1 : 0);
        break;
    case m11::CMD_VIEW_NONPRINT:
        pCmdUI->SetCheck(m_viewState.show_nonprint ? 1 : 0);
        break;
    case m11::CMD_VIEW_THEME_TOGGLE:
        pCmdUI->SetCheck(m_viewState.dark_theme ? 1 : 0);
        break;
    case m11::portable_ui::CMD_VIEW_CONTINUOUS_PAGES: // 4516
        pCmdUI->SetRadio(m_viewState.continuous_pages ? 1 : 0);
        break;
    case m11::portable_ui::CMD_VIEW_SINGLE_PAGE: // 4517
        pCmdUI->SetRadio(!m_viewState.continuous_pages ? 1 : 0);
        break;
    case m11::CMD_CTX_FRAME_BORDER:
        pCmdUI->SetCheck(m_viewState.frame_border ? 1 : 0);
        break;
    case m11::CMD_CTX_FRAME_FILL:
        pCmdUI->SetCheck(m_viewState.frame_fill ? 1 : 0);
        break;
    case m11::CMD_CTX_FRAME_TITLE:
        pCmdUI->SetCheck(m_viewState.frame_title ? 1 : 0);
        break;
    case m11::CMD_RES_TOLERANCE_TOGGLE:
        pCmdUI->SetCheck(m_tolParams.enabled ? 1 : 0);
        break;
    case m11::CMD_RES_FILTER_ALL:
        pCmdUI->SetRadio(m_paneResults.GetFilterCategory() == 0 ? 1 : 0);
        break;
    case m11::CMD_RES_FILTER_3D:
        pCmdUI->SetRadio(m_paneResults.GetFilterCategory() == 1 ? 1 : 0);
        break;
    case m11::CMD_RES_FILTER_2D:
        pCmdUI->SetRadio(m_paneResults.GetFilterCategory() == 2 ? 1 : 0);
        break;
    case m11::CMD_RES_FILTER_SPATIAL:
        pCmdUI->SetRadio(m_paneResults.GetFilterCategory() == 3 ? 1 : 0);
        break;
    case m11::CMD_CTX_CURSOR_TOGGLE:
        pCmdUI->SetCheck(m_viewState.cursor_active ? 1 : 0);
        break;
    case m11::CMD_CTX_PAL_RAINBOW:
        pCmdUI->SetRadio(m_viewState.palette_idx == 0 ? 1 : 0);
        break;
    case m11::CMD_CTX_PAL_VIRIDIS:
        pCmdUI->SetRadio(m_viewState.palette_idx == 1 ? 1 : 0);
        break;
    case m11::CMD_CTX_PAL_COPPER:
        pCmdUI->SetRadio(m_viewState.palette_idx == 2 ? 1 : 0);
        break;
    case m11::CMD_CTX_PAL_GRAY:
        pCmdUI->SetRadio(m_viewState.palette_idx == 3 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CTX_PAL_AFM_GOLD:
        pCmdUI->SetRadio(m_viewState.palette_idx == 4 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CTX_PAL_IRON:
        pCmdUI->SetRadio(m_viewState.palette_idx == 5 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CTX_PAL_TURBO:
        pCmdUI->SetRadio(m_viewState.palette_idx == 6 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CTX_PAL_COOLWARM:
        pCmdUI->SetRadio(m_viewState.palette_idx == 7 ? 1 : 0);
        break;
    case m11::CMD_CTX_PAL_INVERT:
        pCmdUI->SetCheck(m_viewState.pal_invert ? 1 : 0);
        break;
    case m11::CMD_CTX_COLORBAR_HIST:
        pCmdUI->SetCheck(m_viewState.colorbar_hist ? 1 : 0);
        break;
    case m11::CMD_CTX_WIREFRAME:
        pCmdUI->SetCheck(m_viewState.wireframe ? 1 : 0);
        break;
    case m11::CMD_STUDY_DIST_MEAS:
    case m11::portable_ui::CMD_CALIPER_DUAL: // 4318
        pCmdUI->SetCheck(m_viewState.caliper_mode == 1 ? 1 : 0);
        break;
    case m11::CMD_STUDY_STEP_HEIGHT:
    case m11::portable_ui::CMD_CALIPER_STEP4: // 4319
        pCmdUI->SetCheck(m_viewState.caliper_mode == 2 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CALIPER_ARC3: // 4320
        pCmdUI->SetCheck(m_viewState.caliper_mode == 3 ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CALIPER_OFF: // 4321
        pCmdUI->SetCheck(m_viewState.caliper_mode == 0 ? 1 : 0);
        break;
    case m11::CMD_CTX_FULLSCREEN_TOGGLE:
        pCmdUI->SetCheck(m_viewState.fullscreen_frame ? 1 : 0);
        break;
    case m11::portable_ui::CMD_STUDY_LEAD_TWIST: // 4324
        bEnable = !m_viewState.doc_locked && can2D && m_productConfig.mod_lead_twist;
        break;
    case m11::CMD_STUDY_SCALE_SENS: // 4317
        bEnable = !m_viewState.doc_locked && can2D && m_productConfig.mod_scale_sens;
        break;
    case m11::portable_ui::CMD_STUDY_CD_TRENCH: // 4327
        bEnable = !m_viewState.doc_locked && can2D && m_productConfig.mod_cd_trench;
        break;
    case m11::portable_ui::CMD_STUDY_SHELL_CAD: // 4328
        bEnable = !m_viewState.doc_locked && can2D && m_productConfig.mod_shell_cad;
        break;
    case m11::portable_ui::CMD_OP_SEM_3D_RECON: // 4329
        bEnable = !m_viewState.doc_locked;
        break;
    case m11::portable_ui::CMD_STUDY_SEM_COLORIZE: // 4330
        bEnable = !m_viewState.doc_locked && can2D;
        break;
    case m11::portable_ui::CMD_STUDY_AFM_FORCE: // 4331
        bEnable = !m_viewState.doc_locked;
        break;
    case m11::portable_ui::CMD_STUDY_FIBER_ANALYSIS: // 4332
        bEnable = !m_viewState.doc_locked && can2D;
        break;
    case m11::portable_ui::CMD_STUDY_THICKNESS: // 4333
        bEnable = !m_viewState.doc_locked && hasGrid;
        break;
    case m11::portable_ui::CMD_STUDY_FORCE_VOLUME: // 4334
    case m11::portable_ui::CMD_STUDY_TOMOGRAPHY: // 4335
        bEnable = !m_viewState.doc_locked;
        break;
    case m11::portable_ui::CMD_TOGGLE_LIGHT_ORB: // 4621
        pCmdUI->SetCheck(m_viewState.show_light_orb ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CTX_ROBUST_LUT: // 4622
        pCmdUI->SetCheck(m_viewState.auto_robust_lut ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CTX_ORTHO_3D: // 4629
        pCmdUI->SetCheck(m_viewState.ortho_3d ? 1 : 0);
        break;
    case m11::portable_ui::CMD_CTX_CONTOUR_OVERLAY: // 4634
    {
        const bool contourChecked = (m_viewState.active_frame_idx >= 0 &&
                                     m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()) &&
                                     m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].use_custom_style)
            ? m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].custom_contours_2d
            : m_viewState.show_contours_2d;
        pCmdUI->SetCheck(contourChecked ? 1 : 0);
        break;
    }
    case m11::portable_ui::CMD_EXPORT_HTML_REPORT: // 4037
    case m11::portable_ui::CMD_EXPORT_SUBFIGURES_DIR: // 4038
        bEnable = hasGrid;
        break;
    case m11::portable_ui::CMD_3D_VIEW_ISO:
    case m11::portable_ui::CMD_3D_VIEW_TOP:
    case m11::portable_ui::CMD_3D_VIEW_FRONT:
    case m11::portable_ui::CMD_3D_VIEW_SIDE:
    case m11::portable_ui::CMD_3D_VIEW_RESET:
        bEnable = !m_viewState.doc_locked && hasGrid;
        break;
    case m11::portable_ui::CMD_PROFILE_LOCK_REF: // 4640
        pCmdUI->SetCheck(m_viewState.has_ref_profile ? 1 : 0);
        bEnable = !m_viewState.doc_locked && hasGrid;
        break;
    case m11::portable_ui::CMD_CTX_XY_MARGINALS: // 4641
    {
        const bool xyMargChecked = (m_viewState.active_frame_idx >= 0 &&
                                    m_viewState.active_frame_idx < static_cast<int>(m_viewState.frames.size()) &&
                                    m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].use_custom_style)
            ? m_viewState.frames[static_cast<size_t>(m_viewState.active_frame_idx)].custom_xy_marginals_2d
            : m_viewState.show_xy_marginals_2d;
        pCmdUI->SetCheck(xyMargChecked ? 1 : 0);
        bEnable = !m_viewState.doc_locked && can2D;
        break;
    }
    case m11::portable_ui::CMD_ALIGN_FRAMES_LEFT:       // 4642
    case m11::portable_ui::CMD_ALIGN_FRAMES_TOP:        // 4643
    case m11::portable_ui::CMD_ALIGN_FRAMES_SAME_SIZE:  // 4644
    case m11::portable_ui::CMD_ALIGN_FRAMES_DISTRIBUTE: // 4645
    {
        size_t visCount = 0;
        for (const auto& f : m_viewState.frames)
        {
            if (f.visible)
                ++visCount;
        }
        const size_t minNeeded = (id == m11::portable_ui::CMD_ALIGN_FRAMES_DISTRIBUTE) ? 3u : 2u;
        bEnable = !m_viewState.doc_locked && (visCount >= minNeeded);
        break;
    }
    case m11::portable_ui::CMD_CTX_2D_LOUPE: // 4646
        pCmdUI->SetCheck(m_viewState.show_2d_loupe ? 1 : 0);
        bEnable = can2D;
        break;
    case m11::portable_ui::CMD_CTX_3D_CUTAWAY: // 4647
        pCmdUI->SetCheck(m_viewState.cutaway_3d ? 1 : 0);
        bEnable = can2D;
        break;
    case m11::portable_ui::CMD_TOGGLE_Z_UNIT_NM: // 4648
        pCmdUI->SetCheck(m_viewState.display_z_in_nm ? 1 : 0);
        bEnable = hasGrid;
        break;
    case m11::portable_ui::CMD_CTX_2D_ROI_STATS: // 4649
        pCmdUI->SetCheck(m_viewState.show_2d_roi_stats ? 1 : 0);
        bEnable = can2D;
        break;
    case m11::portable_ui::CMD_CTX_2D_ROI_EXTRACT: // 4650
        bEnable = !m_viewState.doc_locked && can2D;
        break;
    case m11::portable_ui::CMD_VIEW_IMMERSIVE: // 4651
        pCmdUI->SetCheck(m_bImmersiveMode ? 1 : 0);
        bEnable = true;
        break;
    case m11::portable_ui::CMD_CB_SAVE_CUSTOM: // 4652
        bEnable = true;
        break;
    case m11::portable_ui::CMD_CB_LOAD_CUSTOM: // 4653
        bEnable = !m_viewState.doc_locked && m_hasCustomPaletteCached;
        break;
    case 4654u: // CMD_STUD_REPLACE_CUBE
        bEnable = !m_viewState.doc_locked;
        break;
    case 4655u: // CMD_STUD_RENAME_ELEMENTS
        bEnable = !m_viewState.doc_locked && hasGrid;
        break;
    case 4656u: // CMD_STUD_DELETE_CURRENT
        bEnable = !m_viewState.doc_locked && (hasGrid || !m_ops.empty());
        break;
    case 4657u: // CMD_STUD_EXPORT_THIS
        bEnable = hasGrid;
        break;
    default:
        break;
    }

    if (!m11::product::IsCommandAllowedByProductPersona(id, m_productConfig))
        bEnable = false;

    pCmdUI->Enable(bEnable ? TRUE : FALSE);
}
