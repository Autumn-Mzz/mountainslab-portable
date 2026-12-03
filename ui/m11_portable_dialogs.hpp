#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#if !defined(__AFXWIN_H__) && !defined(_WINDOWS_)
#include <afxwin.h>
#endif
#if !defined(__AFXDLGS_H__)
#include <afxdlgs.h>
#endif
#include <commdlg.h>
#include <commctrl.h>
#include <shellapi.h>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "../core/m11_compute_engine.hpp"
#include "../core/m11_canvas_renderer.hpp"
#include "../core/m11_portable_native_helpers.hpp"
#include "../core/m11_stitching_engine.hpp"
#include "../core/m11_hyperspectral.hpp"
#include "../core/m11_coloc_subtract.hpp"
#include "../core/m11_batch_stats.hpp"
#include "../core/m11_template_io.hpp"
#include "../core/m11_motif_iso12085.hpp"
#include "../core/m11_cd_trench.hpp"
#include "../core/m11_shell_cad.hpp"
#include "../core/m11_sem_module.hpp"
#include "../core/m11_spip_fiber.hpp"
#include "../core/m11_stage22_studies.hpp"
#include "../core/m11_product_config.hpp"
#include "../core/m11_gif_trajectory.hpp"
#include "../core/m11_i18n_lang.hpp"
#include "../generated/m11_dialogs_menus.hpp"

namespace m11::ui {

inline bool& GlobalDialogDarkTheme() {
    static bool s_dark = true;
    return s_dark;
}

inline bool ClampDialogToMonitorWorkArea(HWND hDlg, int desiredMaxW = 0, int desiredMaxH = 0) {
    if (!hDlg || !::IsWindow(hDlg)) return false;

    RECT wa{};
    HMONITOR hMon = ::MonitorFromWindow(hDlg, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{ sizeof(mi) };
    if (hMon && ::GetMonitorInfoW(hMon, &mi)) {
        wa = mi.rcWork;
    } else {
        ::SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    }

    const int workW = (std::max)(320, static_cast<int>(wa.right - wa.left));
    const int workH = (std::max)(240, static_cast<int>(wa.bottom - wa.top));
    const int capW = (workW * 86) / 100;
    const int capH = (workH * 86) / 100;
    const int maxW = (desiredMaxW > 0) ? (std::min)(desiredMaxW, capW) : capW;
    const int maxH = (desiredMaxH > 0) ? (std::min)(desiredMaxH, capH) : capH;

    RECT wrc{};
    RECT crc{};
    ::GetWindowRect(hDlg, &wrc);
    ::GetClientRect(hDlg, &crc);
    const int curW = static_cast<int>(wrc.right - wrc.left);
    const int curH = static_cast<int>(wrc.bottom - wrc.top);
    const int oldCW = (std::max)(1, static_cast<int>(crc.right - crc.left));
    const int oldCH = (std::max)(1, static_cast<int>(crc.bottom - crc.top));

    if (curW > maxW || curH > maxH) {
        const int newW = (std::min)(curW, maxW);
        const int newH = (std::min)(curH, maxH);
        const int ncW = (std::max)(0, curW - oldCW);
        const int ncH = (std::max)(0, curH - oldCH);
        const int newCW = (std::max)(120, newW - ncW);
        const int newCH = (std::max)(120, newH - ncH);
        const double sx = static_cast<double>(newCW) / static_cast<double>(oldCW);
        const double sy = static_cast<double>(newCH) / static_cast<double>(oldCH);

        std::vector<HWND> children;
        for (HWND ch = ::GetWindow(hDlg, GW_CHILD); ch; ch = ::GetWindow(ch, GW_HWNDNEXT)) {
            if (::GetParent(ch) == hDlg) children.push_back(ch);
        }

        int bottomBarTop = newCH;
        for (HWND ch : children) {
            RECT r{};
            ::GetWindowRect(ch, &r);
            ::MapWindowPoints(HWND_DESKTOP, hDlg, reinterpret_cast<LPPOINT>(&r), 2);
            const int ctrlId = ::GetDlgCtrlID(ch);
            const int chH = static_cast<int>(r.bottom - r.top);
            const bool isBottomAction = (r.bottom >= oldCH - 64) && (chH <= 42) &&
                                        (ctrlId == IDOK || ctrlId == IDCANCEL || r.top >= oldCH - 68);
            if (isBottomAction) {
                const int distBot = (std::min)(18, (std::max)(6, oldCH - static_cast<int>(r.bottom)));
                const int ny = (std::max)(4, newCH - distBot - chH);
                if (ny < bottomBarTop) bottomBarTop = ny;
            }
        }

        for (HWND ch : children) {
            RECT r{};
            ::GetWindowRect(ch, &r);
            ::MapWindowPoints(HWND_DESKTOP, hDlg, reinterpret_cast<LPPOINT>(&r), 2);
            const int chW = (std::max)(4, static_cast<int>(r.right - r.left));
            const int chH = (std::max)(4, static_cast<int>(r.bottom - r.top));
            const int ctrlId = ::GetDlgCtrlID(ch);
            const bool isBottomAction = (r.bottom >= oldCH - 64) && (chH <= 42) &&
                                        (ctrlId == IDOK || ctrlId == IDCANCEL || r.top >= oldCH - 68);

            const int nx = (std::max)(2, static_cast<int>(std::lround(r.left * sx)));
            const int nw = (std::max)(8, (std::min)(newCW - nx - 2, static_cast<int>(std::lround(chW * sx))));
            int ny = 0;
            int nh = chH;
            if (isBottomAction) {
                const int distBot = (std::min)(18, (std::max)(6, oldCH - static_cast<int>(r.bottom)));
                ny = (std::max)(4, newCH - distBot - chH);
            } else {
                ny = (std::max)(2, static_cast<int>(std::lround(r.top * sy)));
                if (chH > 36) {
                    nh = (std::max)(20, static_cast<int>(std::lround(chH * sy)));
                    if (bottomBarTop < newCH && ny + nh > bottomBarTop - 6) {
                        nh = (std::max)(18, (bottomBarTop - 6) - ny);
                    }
                } else if (bottomBarTop < newCH && ny + nh > bottomBarTop - 4) {
                    ny = (std::max)(2, (bottomBarTop - 4) - nh);
                }
            }
            ::MoveWindow(ch, nx, ny, nw, nh, FALSE);
        }

        const int newX = wa.left + (workW - newW) / 2;
        const int newY = wa.top + (workH - newH) / 2;
        ::SetWindowPos(hDlg, nullptr, newX, newY, newW, newH, SWP_NOZORDER | SWP_NOACTIVATE);
        ::InvalidateRect(hDlg, nullptr, TRUE);
        return true;
    }

    if (wrc.left < wa.left || wrc.top < wa.top || wrc.right > wa.right || wrc.bottom > wa.bottom) {
        const int nx = std::clamp(static_cast<int>(wrc.left), static_cast<int>(wa.left),
                                  static_cast<int>(wa.right - curW));
        const int ny = std::clamp(static_cast<int>(wrc.top), static_cast<int>(wa.top),
                                  static_cast<int>(wa.bottom - curH));
        ::SetWindowPos(hDlg, nullptr, nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    return false;
}

// ============================================================================
// Parameter Structs for MountainsLab 11 Modal Dialogs
// ============================================================================

struct LevelDlgParams {
    int mode = 0;          // 0:LSPL, 1:LSLI, 2:Poly2, 3:Poly3, 4:Mean, 5:MZPL, 6:3-Point
    bool subtract_mean = true;
    int roi_mode = 0;      // 0:全域拟合, 1:排除矩形区 Exclude ROI, 2:仅包含矩形区 Include ROI
    double roi_x0_pct = 25.0;
    double roi_y0_pct = 25.0;
    double roi_x1_pct = 75.0;
    double roi_y1_pct = 75.0;
    double pts3_pct[6] = { 15.0, 15.0, 85.0, 15.0, 50.0, 85.0 };
};

struct FilterDlgParams {
    int kind = 0;          // 0..7 + 8:RobustGaussR, 9:RobustGaussW, 10:SplineR, 11:SplineW
    double cutoff_um = 80.0;
};

struct ThreshDlgParams {
    double low_pct = 1.0;
    double high_pct = 99.0;
    bool set_nmp = false;  // false:钳位至边界, true:设置为非测量点(NMP)
};

struct ZScaleDlgParams {
    double scale_z = 1.0;
    double offset_um = 0.0;
    bool zero_min = false;
    bool invert_z = false;
};

struct ParticleDlgParams {
    bool pore_mode = false; // false:粒子/峰, true:孔洞/谷
    double thresh_pct = 68.0;
    double min_area_um2 = 0.0;
};

struct ViewPropsDlgParams {
    double z_amp = 1.4;
    bool wireframe = false;
    bool show_colorbar_hist = true;
    bool show_cursor = true;
    bool show_contours_2d = false;
    bool show_xy_marginals_2d = false;
    int palette_idx = 0;   // 0..7: Rainbow, Viridis, Copper, Grayscale, AFM Gold, Thermal Iron, Turbo, Cool-Warm
    bool pal_invert = false;
    std::wstring custom_title;
    bool apply_current_frame_only = true;
    bool ortho_3d = false;
    bool use_custom_axis = false;
    double axis_z_min = -10.0;
    double axis_z_max = 10.0;
    int axis_xy_ticks = 5;
    bool cutaway_3d = false;
};

struct ToleranceDlgParams {
    bool enabled = false;
    int param_idx = 0;     // 0..40 (36 ISO 25178/4287 + 5 extra: Sal, Str, Std, Spd, Spc)
    double min_val = 0.0;
    double max_val = 20.0;
};

struct ZoomDlgParams {
    int mode = 0;          // 0:custom%, 1:200%, 2:150%, 3:100%, 4:75%, 5:50%, 6:整个页面, 7:页面宽度
    double custom_pct = 100.0;
};

struct PageSetupDlgParams {
    int paper_size = 0;    // 0:A4 (210x297 mm)
    bool landscape = true;
    bool show_margins = true;
    bool show_nonprint = false;
    bool snap_grid = true;
};

struct ResampleDlgParams {
    double scale_factor = 0.5;
    int orig_nx = 256;
    int orig_ny = 256;
};

struct RoiDlgParams {
    double x0_pct = 25.0;
    double y0_pct = 25.0;
    double w_pct = 50.0;
    double h_pct = 50.0;
    int orig_nx = 256;
    int orig_ny = 256;
};

struct TipDeconvDlgParams {
    bool conical = false;
    double radius_um = 2.0;
    double half_angle_deg = 35.0;
};

struct MorphFilterDlgParams {
    bool is_closing = false;
    double radius_px = 2.0;
};

struct BandpassDlgParams {
    double short_cutoff_um = 8.0;
    double long_cutoff_um = 80.0;
};

struct MathTransformDlgParams {
    int mode = 1; // 0:高度平方 z^2, 1:表面梯度幅值 |∇z|, 2:对数增强, 3:归一化 [0,1]
};

struct StudiablePropsDlgParams {
    std::wstring name;
    std::wstring filepath;
    int nx = 0;
    int ny = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    double z_scale = 1.0;
    double z_min = 0.0;
    double z_max = 0.0;
    int nmp_count = 0;
};

struct ResultCalcDlgParams {
    std::wstring var_name = L"U_Ratio";
    std::wstring expr = L"Sa * 2 + Sz";
    std::wstring unit = L"µm";
    double result_val = 0.0;
};

// ============================================================================
// Live Preview Computation Engine (Headless & Modal Dialog Shared)
// ============================================================================

struct LivePreviewResult {
    mt::StudiableGrid orig_grid;
    mt::StudiableGrid proc_grid;
    double orig_sa = 0.0;
    double orig_sq = 0.0;
    double orig_sz = 0.0;
    double proc_sa = 0.0;
    double proc_sq = 0.0;
    double proc_sz = 0.0;
    int orig_nmp = 0;
    int proc_nmp = 0;
    double elapsed_ms = 0.0;
    bool ok = false;
};

struct LivePreviewVerifyReport {
    bool ok = false;
    double thresh_ms = 0.0;
    double iso_ms = 0.0;
    int orig_nmp = 0;
    int thresh_nmp = 0;
    double orig_sa = 0.0;
    double thresh_sa = 0.0;
    double iso_sa = 0.0;
    std::wstring summary;
};

inline void ComputeGridSaSqSzNmp(
    const mt::StudiableGrid& g,
    double& out_sa,
    double& out_sq,
    double& out_sz,
    int& out_nmp,
    double* out_min = nullptr,
    double* out_max = nullptr,
    double* out_mean = nullptr
) {
    out_sa = 0.0;
    out_sq = 0.0;
    out_sz = 0.0;
    out_nmp = 0;
    double zmin = 0.0, zmax = 0.0, mean = 0.0;
    if (g.empty()) {
        if (out_min) *out_min = 0.0;
        if (out_max) *out_max = 0.0;
        if (out_mean) *out_mean = 0.0;
        return;
    }

    int valid_n = 0;
    double sum = 0.0;
    zmin = 1e300;
    zmax = -1e300;
    for (double v : g.z_um) {
        if (std::isfinite(v)) {
            sum += v;
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
            ++valid_n;
        } else {
            ++out_nmp;
        }
    }
    if (valid_n > 0) {
        mean = sum / static_cast<double>(valid_n);
        double sa_acc = 0.0, sq_acc = 0.0;
        for (double v : g.z_um) {
            if (std::isfinite(v)) {
                const double d = v - mean;
                sa_acc += std::abs(d);
                sq_acc += d * d;
            }
        }
        out_sa = sa_acc / static_cast<double>(valid_n);
        out_sq = std::sqrt(sq_acc / static_cast<double>(valid_n));
        out_sz = (std::max)(0.0, zmax - zmin);
    } else {
        zmin = 0.0;
        zmax = 0.0;
        mean = 0.0;
    }
    if (out_min) *out_min = zmin;
    if (out_max) *out_max = zmax;
    if (out_mean) *out_mean = mean;
}

inline mt::StudiableGrid MakeDownsampledPreviewGrid(const mt::StudiableGrid& src, int max_dim = 96) {
    if (src.empty() || src.nx <= 0 || src.ny <= 0) {
        return mt::StudiableGrid{};
    }
    const int cap = (std::max)(8, max_dim);
    if (src.nx <= cap && src.ny <= cap) {
        return src;
    }

    const double scale = static_cast<double>((std::max)(src.nx, src.ny)) / static_cast<double>(cap);
    const int nx_out = (src.nx <= 1) ? 1 : (std::clamp)(static_cast<int>(std::llround(src.nx / scale)), 1, cap);
    const int ny_out = (src.ny <= 1) ? 1 : (std::clamp)(static_cast<int>(std::llround(src.ny / scale)), 1, cap);

    mt::StudiableGrid dst = src;
    dst.nx = nx_out;
    dst.ny = ny_out;
    dst.dx_um = src.dx_um * (static_cast<double>(src.nx) / static_cast<double>(nx_out));
    dst.dy_um = src.dy_um * (static_cast<double>(src.ny) / static_cast<double>(ny_out));
    dst.z_um.resize(static_cast<std::size_t>(nx_out) * static_cast<std::size_t>(ny_out));

    for (int y = 0; y < ny_out; ++y) {
        const int sy = (src.ny <= 1)
            ? 0
            : (std::min)(src.ny - 1, static_cast<int>(std::floor((y + 0.5) * src.ny / static_cast<double>(ny_out))));
        for (int x = 0; x < nx_out; ++x) {
            const int sx = (src.nx <= 1)
                ? 0
                : (std::min)(src.nx - 1, static_cast<int>(std::floor((x + 0.5) * src.nx / static_cast<double>(nx_out))));
            dst.z_um[static_cast<std::size_t>(y) * nx_out + x] =
                src.z_um[static_cast<std::size_t>(sy) * src.nx + sx];
        }
    }
    return dst;
}

inline LivePreviewResult ComputeLivePreviewSample(
    const mt::StudiableGrid& preview_or_src,
    const std::vector<mt::OpRecord>& ops,
    int max_dim = 96,
    mt::CppRefDll* shared_dll = nullptr
) {
    LivePreviewResult out;
    if (preview_or_src.empty()) {
        return out;
    }

    auto t0 = std::chrono::high_resolution_clock::now();
    out.orig_grid = MakeDownsampledPreviewGrid(preview_or_src, max_dim);
    ComputeGridSaSqSzNmp(out.orig_grid, out.orig_sa, out.orig_sq, out.orig_sz, out.orig_nmp);

    mt::CppRefDll local_dll;
    mt::CppRefDll* dll_ptr = shared_dll;
    if (!dll_ptr) {
        local_dll.init(m11::portable::ResolveExeDir());
        dll_ptr = &local_dll;
    }

    mt::PipelineConfig cfg{};
    mt::MetrologyResults study{};
    std::vector<mt::OpRecord> local_ops = ops;
    mt::execute_pipeline(out.orig_grid, local_ops, *dll_ptr, cfg, out.proc_grid, study);

    ComputeGridSaSqSzNmp(out.proc_grid, out.proc_sa, out.proc_sq, out.proc_sz, out.proc_nmp);
    if (study.has_params) {
        if (std::isfinite(study.all41[0])) out.proc_sa = study.all41[0];
        if (std::isfinite(study.all41[1])) out.proc_sq = study.all41[1];
        if (std::isfinite(study.all41[2])) out.proc_sz = study.all41[2];
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    out.elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    out.ok = !out.proc_grid.empty();
    return out;
}

inline LivePreviewVerifyReport VerifyLivePreviewComputations(const mt::StudiableGrid& src, int max_dim = 96) {
    LivePreviewVerifyReport rep;
    if (src.empty()) {
        rep.summary = m11::i18n::IsEnglish()
            ? L"Input surface grid is empty; cannot verify live preview."
            : L"输入表面网格为空，无法验证实时预览计算。";
        return rep;
    }

    mt::StudiableGrid small_grid = MakeDownsampledPreviewGrid(src, max_dim);
    mt::CppRefDll dll;
    dll.init(m11::portable::ResolveExeDir());

    mt::OpRecord op_thresh;
    op_thresh.op_id = "threshold";
    op_thresh.label = L"Threshold 1-99% NMP";
    op_thresh.p1 = 1.0;
    op_thresh.p2 = 99.0;
    op_thresh.flag1 = true;

    LivePreviewResult r_thresh = ComputeLivePreviewSample(small_grid, { op_thresh }, max_dim, &dll);

    mt::OpRecord op_iso;
    op_iso.op_id = "iso_gaussian_r";
    op_iso.label = L"ISO 16610 Roughness";
    op_iso.cutoff_um = 80.0;

    LivePreviewResult r_iso = ComputeLivePreviewSample(small_grid, { op_iso }, max_dim, &dll);

    rep.thresh_ms = r_thresh.elapsed_ms;
    rep.iso_ms = r_iso.elapsed_ms;
    rep.orig_nmp = r_thresh.orig_nmp;
    rep.thresh_nmp = r_thresh.proc_nmp;
    rep.orig_sa = r_thresh.orig_sa;
    rep.thresh_sa = r_thresh.proc_sa;
    rep.iso_sa = r_iso.proc_sa;

    const bool nmp_changed = (r_thresh.proc_nmp > r_thresh.orig_nmp);
    const bool iso_changed = (std::abs(r_iso.proc_sa - r_iso.orig_sa) > 1e-6);
    rep.ok = r_thresh.ok && r_iso.ok && nmp_changed && iso_changed;

    wchar_t buf[320]{};
    std::swprintf(buf, 320,
                  L"Preview(%dx%d): Thresh(1-99%% NMP)=%.2f ms [NMP %d->%d, Sa %.4f->%.4f]; "
                  L"ISO16610(80um)=%.2f ms [Sa %.4f->%.4f]",
                  small_grid.nx, small_grid.ny,
                  rep.thresh_ms, rep.orig_nmp, rep.thresh_nmp, rep.orig_sa, rep.thresh_sa,
                  rep.iso_ms, rep.orig_sa, rep.iso_sa);
    rep.summary = buf;
    return rep;
}

// ============================================================================
// Internal In-Memory DLGTEMPLATE Builder & Helpers
// ============================================================================

namespace dlg_detail {

inline HWND safe_parent_hwnd(CWnd* pParent) noexcept {
    if (pParent != nullptr) {
        HWND hw = pParent->GetSafeHwnd();
        if (hw != nullptr && ::IsWindow(hw)) {
            return hw;
        }
    }
    return nullptr;
}

struct ParentArg {
    HWND hwnd = nullptr;
    ParentArg() noexcept = default;
    ParentArg(std::nullptr_t) noexcept : hwnd(nullptr) {}
    ParentArg(HWND h) noexcept : hwnd(h) {}
    ParentArg(CWnd* p) noexcept : hwnd(safe_parent_hwnd(p)) {}
};

inline const wchar_t* tr_ui(const wchar_t* zh, const wchar_t* en) noexcept {
    return m11::i18n::IsEnglish() ? en : zh;
}

inline const wchar_t* translate_ui_if_en(const wchar_t* text) noexcept {
    if (!text || !text[0] || !m11::i18n::IsEnglish()) return text;
    struct Pair { const wchar_t* zh; const wchar_t* en; };
    static constexpr Pair kUiMap[] = {
        // Standard buttons across all dialogs
        { L"确定", L"OK" },
        { L"确定应用", L"Apply" },
        { L"应用", L"Apply" },
        { L"应用卷积", L"Apply Kernel" },
        { L"应用滤波", L"Apply Filter" },
        { L"应用至表面", L"Apply" },
        { L"应用去除", L"Apply" },
        { L"取消", L"Cancel" },
        { L"关闭", L"Close" },
        { L"浏览...", L"Browse..." },
        { L"浏览", L"Browse" },
        { L"导出 CSV...", L"Export CSV..." },
        { L"导出偏差 CSV...", L"Export CSV..." },
        { L"导出厚度 CSV...", L"Export CSV..." },
        { L"导出切片 CSV...", L"Export CSV..." },
        { L"导出直径 CSV...", L"Export CSV..." },
        { L"导出结果 CSV...", L"Export CSV..." },
        { L"导出单颗粒明细 CSV...", L"Export Particle CSV..." },
        { L"导出逐行 CSV...", L"Export Row CSV..." },
        { L"导出受力数据 CSV...", L"Export Force CSV..." },
        { L"导出纤维统计 CSV...", L"Export Fiber CSV..." },
        { L"导出力阵列 CSV...", L"Export Force Array CSV..." },
        { L"导出批次汇总 CSV...", L"Export Batch CSV..." },
        { L"重置", L"Reset" },
        { L"是", L"Yes" },
        { L"否", L"No" },
        { L"打开", L"Open" },
        { L"保存", L"Save" },
        { L"保存应用", L"Save && Apply" },
        { L"删除", L"Delete" },
        { L"添加", L"Add" },
        { L"编辑...", L"Edit..." },
        { L"返回工作区", L"Return to Workspace" },
        { L"打开选中样本", L"Open Selected" },
        { L"打开选中示例", L"Open Selected" },
        { L"应用选中模板", L"Apply Template" },
        { L"立即套用选中模板", L"Apply Template" },
        { L"运行选中流程", L"Run Selected" },
        { L"删除选中流程", L"Delete Selected" },
        // Live preview controls
        { L"实时图形预览 (Mountains 视图)", L"Live Graphic Preview (Mountains View)" },
        { L"实时预览", L"Live Preview" },
        { L"前后并排对比", L"Side-by-Side" },
        { L"仅处理后预览", L"Processed Only" },
        { L"原: --  ->  预: --", L"Orig: --  ->  Prev: --" },
        // Missing fallback titles for portable cmd IDs not in RC table
        { L"表面拼接", L"Surface Stitching" },
        { L"多通道 / 高光谱化学成像", L"Hyperspectral / Multi-Channel Chemical Imaging" },
        { L"真彩光学共定位", L"True-Color Optical Colocalization" },
        { L"表面减法差分", L"Surface Subtraction (Delta Z)" },
        // Stage 30 additions (30A, 30B, 30C)
        { L"2D 等高线叠加", L"2D Contour Lines" },
        { L"2D 正交双截面", L"2D X-Y Marginal Profiles" },
        { L"3D 剖切截面", L"3D Cutaway" },
        { L"导出多页批处理 PDF 报告册...", L"Export Batch PDF Book..." },
        { L"HTML 网页报告", L"HTML Interactive Report" },
        // Shell CAD analytic nominal labels from m11_shell_cad.hpp
        { L"拟合基准平面 (Plane)", L"Fitted Datum Plane (Plane)" },
        { L"解析柱面 (Cylinder)", L"Analytic Cylinder (Cylinder)" },
        { L"解析球面 (Sphere)", L"Analytic Sphere (Sphere)" },
        { L"解析非球面 (Asphere)", L"Analytic Asphere (Asphere)" },
        // Leveling dialog
        { L"校平（表面）", L"Leveling (Surface)" },
        { L"要移除的平面 / 校平方式", L"Plane / Leveling Method to Subtract" },
        { L"最小二乘平面（LSPL）", L"Least-Squares Plane (LSPL)" },
        { L"逐行校平 — 最小二乘线 (LSLI)", L"Line-by-Line Leveling (LSLI)" },
        { L"二次曲面拟合 (Poly2)", L"2nd-Order Polynomial (Poly2)" },
        { L"三次曲面拟合 (Poly3)", L"3rd-Order Polynomial (Poly3)" },
        { L"减去均值 (Z 轴原点设为平均值)", L"Subtract Mean (Zero Mean Z)" },
        { L"最小区域平面 (MZPL / Chebyshev)", L"Minimum Zone Plane (MZPL / Chebyshev)" },
        { L"三点基准平面 (3-Point，可在左图点选 P1~P3)", L"3-Point Plane (Click P1..P3 on preview)" },
        { L"总体最小二乘正交平面 (TLSPL)", L"Total Least-Squares Plane (TLSPL)" },
        { L"校平后将 Z 轴原点设为包含区域平均值 (减去均值)", L"Set Z origin to mean of included region after leveling" },
        { L"ROI 区域掩膜:", L"ROI Mask:" },
        { L"快捷预设:", L"Presets:" },
        { L"Exclude 台阶区稳健", L"Exclude Step ROI" },
        // Form removal dialog
        { L"去除形状（表面）", L"Form Removal (Surface)" },
        { L"要除去的几何形状", L"Geometric Form to Remove" },
        { L"平面 1 阶 — 最小二乘平面 (LSPL)", L"1st-Order Plane (LSPL)" },
        { L"二次多项式 2 阶 (Poly2)", L"2nd-Order Polynomial (Poly2)" },
        { L"三次多项式 3 阶 (Poly3)", L"3rd-Order Polynomial (Poly3)" },
        { L"球面 (Sphere — 总体最小二乘球拟合)", L"Sphere (Total Least-Squares Fit)" },
        { L"圆柱面 (Cylinder — 倾斜柱面与轴角)", L"Cylinder (Tilted Cylinder & Axis)" },
        { L"圆锥面 (Cone — 旋转锥半角 α)", L"Cone (Revolution Half-Angle α)" },
        { L"四阶非球面 (Asphere — 球面 + A4 项)", L"Asphere (Sphere + A4 Term)" },
        { L"使用减法除去形状 (Z) — 操作后减去均值", L"Subtract form from Z and zero mean" },
        { L"平面 1 阶", L"Plane 1st" },
        { L"二次 2 阶", L"Poly 2nd" },
        { L"球面 (Sphere)", L"Sphere" },
        // Filter settings dialog
        { L"滤波器设置", L"Filter Settings" },
        { L"滤波器类型:", L"Filter Type:" },
        { L"截止（嵌套索引） λc", L"Cutoff (Nesting Index) λc" },
        { L"截止大小 (λc):", L"Cutoff (λc):" },
        { L"标准截止预设:", L"Std Cutoffs:" },
        // Threshold dialog
        { L"阈值处理（表面）", L"Threshold (Surface)" },
        { L"阈值参考基准", L"Threshold Reference" },
        { L"百分比 (%)", L"Percentile (%)" },
        { L"距离最低点 (µm)", L"Above Min (µm)" },
        { L"距离平均面 (µm)", L"Relative to Mean (µm)" },
        { L"距离最高点深度 (µm)", L"Depth from Max (µm)" },
        { L"阈值截断区间", L"Threshold Bounds" },
        { L"下限:", L"Low:" },
        { L"上限:", L"High:" },
        { L"常用:", L"Presets:" },
        { L"截断操作与预览", L"Clipping Mode && Preview" },
        { L"钳位至边界", L"Clamp to Bounds" },
        { L"设为非测量点 (NMP)", L"Set as NMP" },
        { L"排除区域预览 (高亮显示被截除区域)", L"Highlight Excluded Region in Preview" },
        { L"高度分布直方图 (拖动红色游标实时交互):", L"Height Histogram (Drag Red Cursors):" },
        // Z-Scale & Offset
        { L"调整 Z 偏移", L"Z-Scale & Offset Adjustment" },
        { L"Z 位移方法 (Z' = Z × Z缩放 + Z偏移)", L"Z Transform (Z' = Z * Scale + Offset)" },
        { L"Z 缩放:", L"Z Scale:" },
        { L"Z 偏移:", L"Z Offset:" },
        { L"最低点归零 (将最小值设为 0)", L"Zero Minimum Height (Set Zmin = 0)" },
        { L"镜像反转 Z (沿 Z 轴方向反转)", L"Invert Z Axis (Mirror Z)" },
        { L"快捷换算:", L"Quick Scale:" },
        { L"恢复 1:1", L"Reset 1:1" },
        // Particle / Pore dialog
        { L"颗粒与孔洞分割分析", L"Particles & Pores Analysis" },
        { L"分割特征目标", L"Segmentation Target" },
        { L"峰颗粒分割 (Peaks — 高于阈值岛屿)", L"Peaks / Grains (Islands Above Threshold)" },
        { L"孔隙孔洞 (Pores — 低于阈值凹谷)", L"Pores / Valleys (Cavities Below Threshold)" },
        { L"阈值与面积过滤", L"Threshold && Area Filtering" },
        { L"高度阈值 (%):", L"Threshold (%):" },
        { L"最小颗粒面积 (µm²):", L"Min Feature Area (µm²):" },
        // Outliers removal dialog
        { L"剔除离群点 (Outliers Removal)", L"Outliers Removal" },
        { L"去除离群点与局部毛刺 (实时对比预览)", L"Outliers && Spike Removal (Live Preview)" },
        { L"离群点判定阈值", L"Outlier Criteria" },
        { L"σ-阈值 (1.5..6.0):", L"σ-Threshold (1.5..6.0):" },
        { L"最大坡度 (° 45..89):", L"Max Slope (° 45..89):" },
        { L"严苛去噪 2.0σ (68°)", L"Strict 2.0σ (68°)" },
        { L"标准去噪 2.5σ (75°)", L"Standard 2.5σ (75°)" },
        { L"保守去噪 3.5σ (82°)", L"Mild 3.5σ (82°)" },
        { L"剔除准则与插值选项", L"Outlier Criteria && Interpolation" },
        { L"σ-阈值 (默认 2.5):", L"σ-Threshold (2.5):" },
        { L"最大局部坡度 (°):", L"Max Slope (°):" },
        { L"自动谐波填补剔除后空白点 (NMP)", L"Auto-fill removed spikes as NMP" },
        { L"快捷预设", L"Presets" },
        { L"严苛去噪 2.0σ", L"Strict 2.0σ" },
        { L"标准 2.5σ", L"Standard 2.5σ" },
        { L"保守 3.5σ", L"Mild 3.5σ" },
        // View / Axis props dialog
        { L"X/Y/Z 轴的设置 · 属性", L"X/Y/Z Axis && View Properties" },
        { L"3D 渲染与案例调色板", L"3D Rendering && Color Palette" },
        { L"3D Z 放大倍率:", L"3D Z Amplification:" },
        { L"案例的调色板:", L"Color Palette:" },
        { L"反转色标 (反转颜色)", L"Invert Colorbar" },
        { L"线框网格 (使用彩色网孔进行 3D 渲染)", L"Wireframe Mesh (3D Colored Grid)" },
        { L"3D 正交投影 (关闭透视畸变，用于工程比对)", L"3D Orthographic Projection" },
        { L"颜色标度直方图 (在 Z 轴颜色标度上显示柱状图)", L"Colorbar Histogram" },
        { L"测量光标 (在研究中显示十字光标)", L"Show Measurement Cursor" },
        { L"X/Y/Z 坐标轴范围与刻度", L"X/Y/Z Axis Range && Ticks" },
        { L"使用自定义 Z 轴范围 (µm)", L"Custom Z Axis Range (µm)" },
        { L"XY 轴刻度数:", L"XY Ticks:" },
        { L"属性应用作用域", L"Apply Properties Scope" },
        { L"仅应用到当前选中框架", L"Current Selected Frame Only" },
        { L"应用到本页所有同类型框架", L"All Same-Type Frames on Page" },
        { L"自定义框标题:", L"Frame Title:" },
        // Annotation dialog
        { L"编辑标签", L"Edit Annotation" },
        { L"标注类型:", L"Type:" },
        { L"标签文本:", L"Label Text:" },
        { L"X 位置 (0-1):", L"Pos X (0-1):" },
        { L"Y 位置 (0-1):", L"Pos Y (0-1):" },
        { L"左上角", L"Top-L" },
        { L"右上角", L"Top-R" },
        { L"居中", L"Center" },
        { L"左下角", L"Bot-L" },
        { L"填充颜色:", L"Fill Color:" },
        { L"颜色...", L"Color..." },
        { L"便签黄", L"Yellow" },
        { L"浅蓝", L"Blue" },
        { L"纯白", L"White" },
        // Tolerance dialog
        { L"定义公差限制", L"Define Tolerance Limits" },
        { L"在‘结果管理器’与报告中启用公差限制 (合格/超差)", L"Enable tolerance limits in Results Manager && Reports" },
        { L"监控参数 (41):", L"Parameter (41):" },
        { L"实时测量值:", L"Measured:" },
        { L"极限", L"Limits" },
        { L"快捷容差:", L"Quick:" },
        { L"±10% 范围", L"±10% Band" },
        { L"±20% 范围", L"±20% Band" },
        { L"0 ~ 2x 范围", L"0..2x Band" },
        { L"判定预览: --", L"Status Preview: --" },
        // Welcome / Backstage / About / Help
        { L"欢迎使用 MountainsLab\x00AE Premium 11 便携专业版 (VS2022 x64 Release 无锁版)", L"Welcome to MountainsLab\x00AE Premium 11 Portable (VS2022 x64 Release)" },
        { L"新建文档与加载样本", L"New Document && Load Sample" },
        { L"四视图分析报告模板 (2D/3D/剖面/Abbott)", L"4-View Report (2D/3D/Profile/Abbott)" },
        { L"双视图对比文档 (2D + 3D)", L"Dual-View Document (2D + 3D)" },
        { L"单页 / 单视图文档", L"Single-View Document" },
        { L"新建空白文档", L"New Blank Document" },
        { L"打开文件 (.sur / .pro / .txt)...", L"Open File (.sur / .pro / .txt)..." },
        { L"合成标准台阶样本", L"Synthetic Step Height Sample" },
        { L"校准轮廓波纹样本", L"Calibrated Profile Wave Sample" },
        { L"合成微柱阵列表面", L"Synthetic Micropillar Array" },
        { L"最近的文档与示例表面 (.sur / .pro)", L"Recent Documents && Samples (.sur / .pro)" },
        { L"提示：双击右侧列表中的任意样本即可直接载入表面并运行完整 41 项 ISO 分析。", L"Tip: Double-click any sample on the right to load and run full 41 ISO parameters." },
        { L"文件中心 — MountainsLab\x00AE Premium 11 便携专业版", L"File Center — MountainsLab\x00AE Premium 11 Portable" },
        { L"关于 MountainsLab\x00AE Premium 11 便携专业版", L"About MountainsLab\x00AE Premium 11 Portable" },
        { L"MountainsLab\x00AE Premium 11 便携专业版 — 本地引擎与模块状态", L"MountainsLab\x00AE Premium 11 Portable — Engine && Module Status" },
        { L"全部本地可解耦计量引擎、渲染资源与 VC143 Release 运行时自检状态：", L"Self-check status of native metrology engines, shaders, and VC143 Release runtime:" },
        { L"当前文档:", L"Current Document:" },
        { L"路径: ", L"Path: " },
        { L"文档操作、导出与设置", L"Document Actions, Export && Settings" },
        { L"新建四视图报告", L"New 4-View Report" },
        { L"标杆四联布局", L"Benchmark 4-Layout" },
        { L"打开样本文件...", L"Open Sample..." },
        { L"保存为 .sur...", L"Save as .sur..." },
        { L"导出多页 PDF...", L"Export PDF..." },
        { L"导出高分 PNG...", L"Export PNG..." },
        { L"导出参数 CSV...", L"Export CSV..." },
        { L"论文单框组图", L"Sub-Figures Pack" },
        { L"页面大小设置...", L"Page Setup..." },
        { L"切换深色 / 浅色外观主题", L"Toggle Dark / Light Theme" },
        { L"本地计算引擎与模块状态...", L"Engine && Module Status..." },
        { L"便携样本库 (<exe_dir>\\samples)", L"Portable Samples (<exe_dir>\\samples)" },
        { L"内置样本库", L"Built-in Samples" },
        { L"最近打开", L"Recent Files" },
        { L"最近打开 (%LOCALAPPDATA%)", L"Recent Files (%LOCALAPPDATA%)" },
        { L"暂无最近打开记录", L"No recent files yet" },
        { L"MountainsLab\x00AE Premium 11 便携专业版 — 快速入门与全套速查", L"MountainsLab\x00AE Premium 11 Portable — Quick Guide & Reference" },
        { L"全套快捷键与交互指南", L"Shortcuts && Interaction Guide" },
        { L"支持格式与 7 类交付包", L"Formats && Deliverables Pack" },
        { L"计量能力矩阵 (22 视图)", L"Metrology Matrix (22 Views)" },
        { L"计量能力矩阵 (30 视图)", L"Metrology Matrix (30 Views)" },
        { L"打开随包使用说明_README.txt", L"Open README.txt" },
        // Zoom / Page Setup / Resample / ROI
        { L"缩放", L"Zoom" },
        { L"缩放因子", L"Zoom Factor" },
        { L"整个页面", L"Fit Whole Page" },
        { L"页面宽度", L"Fit Page Width" },
        { L"自定义：", L"Custom:" },
        { L"范围: 25% ~ 500%\n(Ctrl+滚轮可实时缩放)", L"Range: 25% ~ 500%\n(Ctrl+Wheel zooms)" },
        { L"页面大小选择", L"Page Setup" },
        { L"使用纸张尺寸", L"Paper Size" },
        { L"纸张大小:", L"Paper:" },
        { L"页面格式", L"Orientation" },
        { L"竖向 (Portrait)", L"Portrait" },
        { L"横向 (Landscape)", L"Landscape" },
        { L"边距与磁栅参考", L"Margins && Snap Grid" },
        { L"显示位置边距 (推荐工作区域边框)", L"Show printable margins (recommended workspace)" },
        { L"显示非打印区域 (打印机出血参考)", L"Show non-printable bleed frame" },
        { L"磁栅 (框架移动/缩放吸附到 16px 网格)", L"Magnetic Grid (snap frames to 16px grid)" },
        { L"重新取样", L"Resample" },
        { L"重采样空间分辨率缩放", L"Spatial Resolution Resampling" },
        { L"缩放倍率:", L"Scale Factor:" },
        { L"目标分辨率预览: --", L"Target Resolution: --" },
        { L"提取区域 (ROI 感兴趣区域)", L"Extract Area (ROI)" },
        { L"提取区域范围 (%) — 可在右图直接拖拽绿框", L"ROI Bounds (%) — Drag green box on preview" },
        { L"起始 X (%):", L"Start X (%):" },
        { L"起始 Y (%):", L"Start Y (%):" },
        { L"宽度 W (%):", L"Width W (%):" },
        { L"高度 H (%):", L"Height H (%):" },
        { L"中心 50%", L"Center 50%" },
        { L"去边缘 10%", L"Trim 10%" },
        { L"左上象限", L"Top-Left" },
        { L"像素裁剪预览: --", L"Crop Preview: --" },
        // Tip Deconv / Morph / Bandpass / Math / Studiable Props / Calculator
        { L"尖端反褶积", L"Tip Deconvolution" },
        { L"探针针尖几何模型", L"Stylus / Tip Geometry Model" },
        { L"球形探针 (Spherical Tip — 接触式触针/球形针尖)", L"Spherical Tip (Contact Stylus / Sphere)" },
        { L"圆锥探针 (锥体球形 Conispherical)", L"Conispherical Tip (Cone + Sphere)" },
        { L"针尖半径 R (µm):", L"Tip Radius R (µm):" },
        { L"半锥角 (°):", L"Half-Angle (°):" },
        { L"° (圆锥有效)", L"° (Cone only)" },
        { L"标准探针:", L"Std Tips:" },
        { L"2.0 µm 触针", L"2.0 µm Tip" },
        { L"5.0 µm 标准触针", L"5.0 µm Std Tip" },
        { L"形态滤波", L"Morphological Filter" },
        { L"形态学运算类型", L"Morphological Operation" },
        { L"形态学开运算 (Opening — 腐蚀后膨胀，消除尖峰)", L"Opening (Erode then Dilate — remove spikes)" },
        { L"形态学闭运算 (Closing — 膨胀后腐蚀，填充凹谷)", L"Closing (Dilate then Erode — fill valleys)" },
        { L"圆盘结构元半径:", L"Disk Radius (px):" },
        { L"半径预设:", L"Presets:" },
        { L"表面带通滤波", L"Surface Bandpass Filter" },
        { L"ISO 16610-61 双高斯带通区间 W(λs) - W(λc)", L"ISO 16610-61 Dual-Gaussian Bandpass W(λs) - W(λc)" },
        { L"短波截止 λs (µm):", L"Short Cutoff λs (µm):" },
        { L"长波截止 λc (µm):", L"Long Cutoff λc (µm):" },
        { L"标准频带:", L"Std Bands:" },
        { L"数学运算与表面变换", L"Math Operations & Surface Transform" },
        { L"点对点数学运算模式", L"Point-wise Math Operation" },
        { L"0: 高度平方 z² (能量分布放大)", L"0: Squared Height z² (Energy)" },
        { L"1: 表面梯度幅值 |∇z| (局部斜率特征)", L"1: Gradient Magnitude |∇z| (Slope)" },
        { L"2: 对数增强 ln(1 + |z - zmin|)", L"2: Log Enhance ln(1 + |z - zmin|)" },
        { L"3: 线性归一化 [0, 1]", L"3: Linear Normalize [0, 1]" },
        { L"重新命名当前案例", L"Rename Current Studiable" },
        { L"案例材料基本信息", L"Studiable Information" },
        { L"名称:", L"Name:" },
        { L"源文件:", L"Source:" },
        { L"网格点数:", L"Grid Size:" },
        { L"物理尺寸:", L"Span:" },
        { L"Z 高度范围:", L"Z Range:" },
        { L"采样步长与校准参数", L"Sampling & Calibration" },
        { L"步长 dx (µm):", L"dx (µm):" },
        { L"步长 dy (µm):", L"dy (µm):" },
        { L"Z 校准系数:", L"Z Scale:" },
        { L"未测点 NMP:", L"NMP:" },
        { L"单个结果计算器", L"Single Result Calculator" },
        { L"计算器设置", L"Calculator Settings" },
        { L"单位:", L"Unit:" },
        { L"公式:", L"Formula:" },
        { L"快捷插入:", L"Quick Insert:" },
        { L"输出结果", L"Output" },
        { L"求值结果: --", L"Result: --" },
        { L"立即求值", L"Evaluate" },
        { L"添加到结果管理器", L"Add to Results" },
        // Stitching / Hyperspectral / Colocalization / Surface Subtract / Batch SPC
        { L"网格阵列与扫描参数", L"Grid Array && Scan Settings" },
        { L"行数:", L"Rows:" },
        { L"列数:", L"Cols:" },
        { L"蛇形扫描 (偶数行反向)", L"Snake Scan (reverse even rows)" },
        { L"估计重叠率 (%):", L"Est. Overlap (%):" },
        { L"配准与接缝平差选项", L"Registration && Blending Options" },
        { L"FFT 相位相关亚像素配准", L"FFT Phase-Correlation Sub-pixel Align" },
        { L"全局 Z 偏移/倾斜平差", L"Global Z Offset / Tilt Adjustment" },
        { L"Overlap 羽化融合", L"Overlap Feather Blending" },
        { L"加载 2×2 标准拼接样件", L"Load 2x2 Standard Stitch Tiles" },
        { L"选择图块文件...", L"Select Tile Files..." },
        { L"重新计算拼接", L"Recompute Stitch" },
        { L"状态: 等待载入图块...", L"Status: Waiting for tiles..." },
        { L"高光谱立方体数据源", L"Hyperspectral Cube Source" },
        { L"加载 Si/PMMA 拉曼立方体", L"Load Si/PMMA Raman Cube" },
        { L"导入 .m11cube / .csv", L"Import .m11cube / .csv" },
        { L"从当前表面生成多尺度立方体", L"Generate Synthetic Cube from Surface" },
        { L"空间图像合成模式", L"Spatial Image Synthesis Mode" },
        { L"RGB 化学三波段合成", L"RGB 3-Band Chemical Composite" },
        { L"单波段窗口积分", L"Single-Band Window Integral" },
        { L"波段窗口与典型峰定位", L"Band Window && Peak Locator" },
        { L"主峰读数: --", L"Main Peak: --" },
        { L"共定位真彩图像源", L"Colocalized True-Color Image Source" },
        { L"加载配套光学真彩图", L"Load Matching Optical Image" },
        { L"导入外部图像/表面 (PNG/JPG/BMP/SUR)", L"Import Image / Surface (PNG/JPG/BMP/SUR)" },
        { L"配准变换与 Alpha 混合", L"Registration && Alpha Blending" },
        { L"自动边缘互相关配准", L"Auto Edge Cross-Correlation Align" },
        { L"开启 3D 表面真彩纹理叠加", L"Enable 3D True-Color Texture Overlay" },
        { L"卷帘分屏 Wipe 模式 (拖动白线)", L"Wipe Split Mode (Drag White Line)" },
        { L"对比表面 B 数据源", L"Comparison Surface B Source" },
        { L"加载磨损后对比样件", L"Load Worn Reference Sample" },
        { L"导入表面 B (.sur/.txt/.csv)", L"Import Surface B (.sur/.txt/.csv)" },
        { L"配准与基准扣除选项", L"Alignment && Datum Options" },
        { L"自动 XY 相位相关对齐与基准配准", L"Auto XY Phase-Correlation Alignment" },
        { L"自动扣除全局 Z 偏差", L"Auto Subtract Global Z Bias" },
        { L"立即计算 \u0394Z", L"Compute \u0394Z Now" },
        { L"三联预览: Surface A | Surface B | ΔZ (A - B)", L"3-View Preview: Surface A | Surface B | ΔZ (A - B)" },
        { L"多样本批量统计与 SPC 控制图", L"Batch Multi-Sample Statistics & SPC Chart" },
        { L"统计参数与控制限 (LCL / UCL)", L"SPC Parameter && Control Limits (LCL / UCL)" },
        { L"参数:", L"Param:" },
        { L"启用上下公差控制限 (LCL / UCL)", L"Enable Tolerance Limits (LCL / UCL)" },
        { L"批量样本源与操作", L"Batch Sample Source && Actions" },
        { L"一键加载内置样件批次", L"Load Built-in Batch Samples" },
        { L"多选磁盘样件...", L"Select Files on Disk..." },
        { L"重新计算 SPC 统计", L"Recompute SPC Stats" },
        { L"已选择样件数: 0", L"Selected Samples: 0" },
        { L"插入 SPC 控制图到报告", L"Insert SPC to Report" },
        // Mask Editor / Multi-drop / Template Gallery / Report Header / Motif
        { L"编辑表面缺陷掩膜 (Mask Editor)", L"Edit Surface Defect Mask (Mask Editor)" },
        { L"选择工具", L"Selection Tool" },
        { L"矩形框选掩膜", L"Rectangle Mask" },
        { L"圆形 / 椭圆掩膜", L"Circle / Ellipse Mask" },
        { L"自由画笔涂抹", L"Freehand Brush" },
        { L"涂抹模式", L"Paint Mode" },
        { L"设为排除 NMP", L"Mark as Excluded NMP" },
        { L"擦除恢复有效点", L"Erase (Restore Valid)" },
        { L"画笔半径: 8 px", L"Brush Radius: 8 px" },
        { L"反选掩膜", L"Invert Mask" },
        { L"清空掩膜", L"Clear Mask" },
        { L"自动抠除 2% 尖峰", L"Auto Mask Top 2% Spikes" },
        { L"鲁棒分位色阶增强 (P1%~P99%)", L"Robust Quantile LUT (P1%~P99%)" },
        { L"多文件拖放批量处理", L"Multi-File Drag & Drop Batch Action" },
        { L"已拖入多个计量文件:", L"Dropped Metrology Files:" },
        { L"送入多样本批次 SPC 统计", L"Batch SPC Control Chart" },
        { L"送入多视场自动拼接融合", L"Multi-Tile Stitching" },
        { L"行业标准报告模板画廊 & .m11tpl 管理", L"Report Template Gallery & .m11tpl Manager" },
        { L"用户自定义模板 (<exe_dir>\\templates\\*.m11tpl)", L"Custom User Templates (<exe_dir>\\templates\\*.m11tpl)" },
        { L"保存当前算子+多页版式为 .m11tpl...", L"Save Pipeline + Layout as .m11tpl..." },
        { L"定制化报告页眉 / 页脚与实验室标识", L"Custom Report Header / Footer & Lab Logo" },
        { L"报告页眉与溯源信息", L"Header && Traceability Info" },
        { L"报告主标题:", L"Report Title:" },
        { L"检测机构/实验室:", L"Lab / Institute:" },
        { L"操作员/审核员:", L"Operator:" },
        { L"测量仪器型号:", L"Instrument:" },
        { L"显示页眉实验室圆形精密徽标", L"Show circular lab emblem in header" },
        { L"页脚样式", L"Footer Style" },
        { L"中文全页脚 (实验室溯源)", L"Full Lab Traceability Footer" },
        { L"英文技术页脚 (Page/Inst)", L"Tech Footer (Page/Inst)" },
        { L"仅居中页码", L"Page # Only" },
        { L"ISO 12085 轮廓图形参数法 (Motif R/W) 分析", L"ISO 12085 Motif Profile Analysis (R / W)" },
        { L"Motif 合并限制间距 (µm)", L"Motif Combination Limits (µm)" },
        { L"粗糙度限制 A (µm):", L"Roughness Limit A (µm):" },
        { L"500 (标准)", L"500 (Std)" },
        { L"波纹度限制 B (µm):", L"Waviness Limit B (µm):" },
        { L"2500 (标准)", L"2500 (Std)" },
        // Stage 19-22 Advanced Dialogs (CD Trench, Shell CAD, SEM 3D, SEM Colorize, AFM Force, Fiber, Thickness, Force Volume, Tomography)
        { L"SEMI P47 半导体临界尺寸与沟槽分析 (CD / LER / LWR)", L"SEMI P47 Semiconductor CD / LER / LWR Trench Analysis" },
        { L"CD / 沟槽参数设置", L"CD / Trench Parameters" },
        { L"栅线方向:", L"Orientation:" },
        { L"特征极性:", L"Polarity:" },
        { L"底部 %:", L"Bot %:" },
        { L"中部 %:", L"Mid %:" },
        { L"顶部 %:", L"Top %:" },
        { L"Shell CAD 自由曲面网格形态偏差比对 (6-DOF ICP / GD&T)", L"Shell CAD Freeform Deviation Comparison (6-DOF ICP / GD&T)" },
        { L"名义模型与配准设置", L"Nominal Model && Alignment" },
        { L"参考名义曲面:", L"Nominal Surface:" },
        { L"外部 CAD 路径 (.stl/.obj/.ply):", L"External CAD (.stl/.obj/.ply):" },
        { L"载入标杆叶片 STL...", L"Load Demo Blade STL..." },
        { L"启用 6-DOF ICP 刚体配准", L"Enable 6-DOF ICP Registration" },
        { L"公差 ±Tol (µm):", L"Tolerance ±Tol (µm):" },
        { L"SEM 四象限背散射光度立体 3D 重建 (MountainsSEM\x00AE)", L"SEM 4-Quadrant BSE Photometric Stereo 3D (MountainsSEM\x00AE)" },
        { L"四象限 BSE 输入与光度参数", L"4-Quadrant BSE Inputs && Photometry" },
        { L"北 N:", L"N:" },
        { L"南 S:", L"S:" },
        { L"东 E:", L"E:" },
        { L"西 W:", L"W:" },
        { L"载入内置四象限 BSE 样本", L"Load Built-in 4-Quad BSE Demo" },
        { L"像素尺寸 (µm/px):", L"Pixel Size (µm/px):" },
        { L"探测仰角 (°):", L"Elevation Angle (°):" },
        { L"Z 缩放系数:", L"Z Scale Factor:" },
        { L"刷新重建预览", L"Refresh Preview" },
        { L"执行三维重建并载入", L"Reconstruct && Load" },
        { L"MountainsSEM\x00AE 显微图像多相伪彩着色配置", L"MountainsSEM\x00AE Multi-Phase Image Colorization" },
        { L"相分割与色彩映射", L"Phase Segmentation && Palette" },
        { L"相数量 (2..5):", L"Phases (2..5):" },
        { L"金属相", L"Metal" },
        { L"生物相", L"Bio" },
        { L"半导体", L"Semi" },
        { L"色彩饱和度 (%):", L"Saturation (%):" },
        { L"分屏对比帘幕 (%):", L"Split Wipe (%):" },
        { L"MountainsSPIP\x00AE AFM 力曲线纳米力学压痕分析 (Hertz / DMT / Sneddon)", L"MountainsSPIP\x00AE AFM Force Curve Nanomechanics (Hertz / DMT / Sneddon)" },
        { L"力曲线数据源与探针力学参数", L"Force Curve Source && Probe Mechanics" },
        { L"内置示例 / 外部力曲线:", L"Preset / External Curve:" },
        { L"曲线序号:", L"Curve #:" },
        { L"力学模型:", L"Model:" },
        { L"悬臂弹性常数 k (N/m):", L"Spring Const k (N/m):" },
        { L"针尖曲率半径 R (nm):", L"Tip Radius R (nm):" },
        { L"半锥角 α (°):", L"Half-Angle α (°):" },
        { L"样品泊松比 ν:", L"Poisson Ratio ν:" },
        { L"光杠杆灵敏度 (nm/V):", L"Sensitivity (nm/V):" },
        { L"拟合区间 %:", L"Fit Range %:" },
        { L"MountainsSPIP\x00AE 纤维直径分布与极坐标取向分析", L"MountainsSPIP\x00AE Fiber Diameter & Orientation Analysis" },
        { L"纤维分割与骨架修剪参数", L"Fiber Segmentation && Skeleton Pruning" },
        { L"Otsu 自动阈值分割", L"Otsu Auto Threshold" },
        { L"手动阈值 %:", L"Manual Thr %:" },
        { L"高斯平滑 σ:", L"Gaussian σ:" },
        { L"暗纤维反相分割 (暗沟纤维)", L"Invert Dark Fibers" },
        { L"最小毛刺长度 (px):", L"Min Spur Length (px):" },
        { L"薄板 / 涂覆层双轮廓厚度分布分析 (Thickness Study)", L"Dual-Profile Film / Coating Thickness Analysis" },
        { L"双轮廓与包络参数设置", L"Profile && Envelope Settings" },
        { L"计算方式:", L"Method:" },
        { L"参考下轮廓路径:", L"Lower Profile Path:" },
        { L"标称厚度 (µm):", L"Nominal (µm):" },
        { L"包络滑窗 (µm):", L"Envelope Win (µm):" },
        { L"AFM 力学阵列映射分析 (Force Volume Mapping)", L"AFM Force Volume Array Mapping" },
        { L"力阵列源文件与拟合模型", L"Force Volume Source && Fit Model" },
        { L"Force Volume 路径 (.sur):", L"Force Volume Path (.sur):" },
        { L"载入内置 Collagen Force Volume", L"Load Built-in Collagen Force Volume" },
        { L"弹性常数 k (N/m):", L"Spring Const k (N/m):" },
        { L"针尖半径 R (nm):", L"Tip Radius R (nm):" },
        { L"灵敏度 (nm/V):", L"Sensitivity (nm/V):" },
        { L"多通道 3D 层析成像立方体切片与元素合成 (Tomography Cube)", L"Multi-Channel 3D Tomography Cube & Slices" },
        { L"层析体通道与正交切片控制", L"Channel && Orthogonal Slice Controls" },
        { L"层析立方体文件 (.sur):", L"Tomography Cube (.sur):" },
        { L"载入内置 EDS-FIB Cube", L"Load Built-in EDS-FIB Cube" },
        { L"元素通道:", L"Channel:" },
        { L"X 切片:", L"X Slice:" },
        { L"Y 切片:", L"Y Slice:" },
        { L"Z 切片:", L"Z Slice:" },
        { L"等值面阈值 (%):", L"Isosurface Thr (%):" },
        { L"多通道 MIP 合成", L"Multi-Channel MIP Composite" },
        // Stage 23-24 SmartFlow / Prefs / Examples / License / Spatial / FFT / 3D GIF
        { L"SmartFlow 智能批处理流程管理器", L"SmartFlow Batch Pipeline Manager" },
        { L"已保存分析流程 (portable_smartflows.ini)", L"Saved Pipelines (portable_smartflows.ini)" },
        { L"将当前算子链路另存为 SmartFlow", L"Save Current Pipeline as SmartFlow" },
        { L"方案名称:", L"Name:" },
        { L"保存当前链路到列表", L"Save Pipeline to List" },
        { L"全局算子默认参数与渲染首选项", L"Global Operator Defaults & Render Preferences" },
        { L"ISO 16610 默认截止波长 λc", L"ISO 16610 Default Cutoff λc" },
        { L"默认 λc (µm):", L"Default λc (µm):" },
        { L"伪彩 LUT 分位色阶与默认调色板", L"Quantile LUT Scale && Default Palette" },
        { L"下分位 %:", L"Low %:" },
        { L"上分位 %:", L"High %:" },
        { L"推荐 P1%~P99%", L"P1%~P99%" },
        { L"默认调色板:", L"Default LUT:" },
        { L"空白点修复与分水岭颗粒分割", L"NMP Fill && Watershed Segmentation" },
        { L"剔除离群点后自动启用拉普拉斯谐波填补 NMP", L"Auto harmonic NMP fill after outlier removal" },
        { L"分水岭 Wolf 剪枝合并阈值 (%):", L"Watershed Wolf Pruning (%):" },
        { L"配置文件: portable_prefs.ini", L"Config file: portable_prefs.ini" },
        { L"7 大学科计量示例数据浏览器 (Examples Browser)", L"7-Discipline Metrology Examples Browser" },
        { L"学科领域分组", L"Disciplines" },
        { L"可用测量样本与校准标准件", L"Available Samples && Calibration Artifacts" },
        { L"便携版架构与模块化能力信息", L"Portable Architecture & Capabilities" },
        { L"空间卷积核滤波 (Spatial Filter & XML Kernel)", L"Spatial Convolution Filter (XML Kernel)" },
        { L"卷积核选择与矩阵权重", L"Kernel Selection && Matrix Weights" },
        { L"卷积核预设 / XML:", L"Kernel Preset / XML:" },
        { L"浏览并载入 XML 核文件...", L"Browse && Load XML Kernel..." },
        { L"XML: (内置)", L"XML: (Built-in)" },
        { L"Sz 对比...", L"Sz Comparison..." },
        { L"2D FFT 频谱掩膜交互滤波 (Frequency Spectrum Filter)", L"2D FFT Interactive Spectrum Filter" },
        { L"频域掩膜参数与快捷预设", L"Frequency Mask Parameters && Presets" },
        { L"频谱滤波模式:", L"Spectrum Filter Mode:" },
        { L"波长 λ1 (µm):", L"Wavelength λ1 (µm):" },
        { L"带阻下限 λ2 (µm):", L"Stopband λ2 (µm):" },
        { L"主纹理方向角 (°):", L"Texture Angle θ (°):" },
        { L"楔形半宽 Δθ (°):", L"Wedge Half Δθ (°):" },
        { L"低通 80 µm", L"Low-Pass 80 µm" },
        { L"高通 25 µm", L"High-Pass 25 µm" },
        { L"带阻 20~80 µm", L"Band-Stop 20~80" },
        { L"方向陷波 90°±20°", L"Dir Notch 90°±20°" },
        { L"频域通带...", L"Passband..." },
        { L"3D 相机轨迹动画与循环 GIF 导出 (.trj)", L"3D Camera Trajectory & Looping GIF Export (.trj)" },
        { L"轨迹预设与输出参数", L"Trajectory Presets && Output" },
        { L"选择 .trj 空间轨迹:", L"Select .trj Trajectory:" },
        { L"载入外部 .trj 轨迹文件...", L"Load External .trj File..." },
        { L"动画总帧数:", L"Total Frames:" },
        { L"播放帧率 (FPS):", L"Frame Rate (FPS):" },
        { L"输出分辨率:", L"Resolution:" },
        { L"关键帧时间轴拖拽预览:", L"Timeline Scrub Preview:" },
        { L"播放轨迹预览", L"Play Preview" },
        { L"暂停轨迹预览", L"Pause Preview" },
        { L"导出循环 GIF 动画...", L"Export Looping GIF..." },
        { L"轨迹...", L"Trajectory..." }
    };
    for (const auto& kv : kUiMap) {
        if (std::wcscmp(text, kv.zh) == 0) return kv.en;
    }
    return text;
}

inline std::wstring loc_dlg_title(std::uint32_t dlg_id, const wchar_t* fallback) {
    if (m11::i18n::IsEnglish()) {
        if (const auto* e = m11::res::find_dialog_loc(dlg_id)) {
            if (e->text_en && e->text_en[0]) {
                return std::wstring(e->text_en);
            }
        }
        return fallback ? std::wstring(translate_ui_if_en(fallback)) : std::wstring();
    }
    std::wstring_view sv = m11::res::find_dialog_title_zh(dlg_id);
    if (!sv.empty()) {
        return std::wstring(sv);
    }
    return fallback ? std::wstring(fallback) : std::wstring();
}

inline std::wstring loc_cmd_label(std::uint32_t cmd_id, const wchar_t* fallback) {
    if (m11::i18n::IsEnglish()) {
        if (const auto* e = m11::res::find_loc_entry(cmd_id)) {
            if (e->text_en && e->text_en[0]) {
                std::wstring_view full(e->text_en);
                const auto pos = full.rfind(L'\n');
                if (pos != std::wstring_view::npos && pos + 1 < full.size()) {
                    return std::wstring(full.substr(pos + 1));
                }
                return std::wstring(full);
            }
        }
        return fallback ? std::wstring(translate_ui_if_en(fallback)) : std::wstring();
    }
    std::wstring_view sv = m11::res::find_loc_label_zh(cmd_id);
    if (!sv.empty()) {
        return std::wstring(sv);
    }
    return fallback ? std::wstring(fallback) : std::wstring();
}

class DlgBuilder {
public:
    DlgBuilder(const wchar_t* title, short cx, short cy, DWORD extra_style = 0) {
        buf_.reserve(4096);
        DLGTEMPLATE dt{};
        dt.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER | DS_SETFONT | extra_style;
        dt.dwExtendedStyle = 0;
        dt.cdit = 0;
        dt.x = 0;
        dt.y = 0;
        dt.cx = cx;
        dt.cy = cy;
        append_raw(&dt, sizeof(dt));
        append_word(0x0000); // no menu
        append_word(0x0000); // default dialog class
        append_wstr(translate_ui_if_en(title ? title : L""));
        append_word(9);      // 9pt font
        append_wstr(L"Microsoft YaHei UI");
    }

    void add_label(WORD id, short x, short y, short cx, short cy, const wchar_t* text, DWORD extra_style = 0) {
        add_item(0x0082, id, x, y, cx, cy,
                 WS_CHILD | WS_VISIBLE | SS_LEFT | extra_style, 0, text);
    }

    void add_groupbox(WORD id, short x, short y, short cx, short cy, const wchar_t* text) {
        add_item(0x0080, id, x, y, cx, cy,
                 WS_CHILD | WS_VISIBLE | BS_GROUPBOX | WS_GROUP, 0, text);
    }

    void add_edit(WORD id, short x, short y, short cx, short cy, DWORD extra_style = 0) {
        add_item(0x0081, id, x, y, cx, cy,
                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL | extra_style,
                 WS_EX_CLIENTEDGE, L"");
    }

    void add_multiline_edit(WORD id, short x, short y, short cx, short cy) {
        add_item(0x0081, id, x, y, cx, cy,
                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | WS_VSCROLL |
                 ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                 WS_EX_CLIENTEDGE, L"");
    }

    void add_multiline_readonly_edit(WORD id, short x, short y, short cx, short cy) {
        add_item(0x0081, id, x, y, cx, cy,
                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | WS_VSCROLL |
                 ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                 WS_EX_CLIENTEDGE, L"");
    }

    void add_button(WORD id, short x, short y, short cx, short cy, const wchar_t* text,
                    bool is_default = false, bool new_group = false) {
        DWORD st = WS_CHILD | WS_VISIBLE | WS_TABSTOP | (is_default ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON);
        if (new_group) st |= WS_GROUP;
        add_item(0x0080, id, x, y, cx, cy, st, 0, text);
    }

    void add_checkbox(WORD id, short x, short y, short cx, short cy, const wchar_t* text, bool new_group = true) {
        DWORD st = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX;
        if (new_group) st |= WS_GROUP;
        add_item(0x0080, id, x, y, cx, cy, st, 0, text);
    }

    void add_radio(WORD id, short x, short y, short cx, short cy, const wchar_t* text, bool first_in_group = false) {
        DWORD st = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON;
        if (first_in_group) st |= WS_GROUP;
        add_item(0x0080, id, x, y, cx, cy, st, 0, text);
    }

    void add_combo(WORD id, short x, short y, short cx, short drop_cy, DWORD extra_style = 0) {
        add_item(0x0085, id, x, y, cx, drop_cy,
                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_HASSTRINGS | extra_style,
                 0, L"");
    }

    void add_listbox(WORD id, short x, short y, short cx, short cy, DWORD extra_style = 0) {
        add_item(0x0083, id, x, y, cx, cy,
                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | extra_style,
                 WS_EX_CLIENTEDGE, L"");
    }

    void add_ownerdraw_static(WORD id, short x, short y, short cx, short cy, bool clickable = false) {
        DWORD st = WS_CHILD | WS_VISIBLE | SS_OWNERDRAW;
        if (clickable) st |= SS_NOTIFY;
        add_item(0x0082, id, x, y, cx, cy, st, 0, L"");
    }

    void add_static_notify(WORD id, short x, short y, short cx, short cy) {
        add_item(0x0082, id, x, y, cx, cy,
                 WS_CHILD | WS_VISIBLE | SS_NOTIFY, 0, L"");
    }

    void add_trackbar(WORD id, short x, short y, short cx, short cy, DWORD extra_style = 0) {
        INITCOMMONCONTROLSEX icex{};
        icex.dwSize = sizeof(icex);
        icex.dwICC = ICC_BAR_CLASSES;
        ::InitCommonControlsEx(&icex);
        add_item_str(L"msctls_trackbar32", id, x, y, cx, cy,
                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_HORZ | TBS_AUTOTICKS | extra_style,
                     0, L"");
    }

    INT_PTR run(HWND owner, DLGPROC proc, LPARAM lparam) {
        align_dword();
        reinterpret_cast<DLGTEMPLATE*>(buf_.data())->cdit = item_count_;
        struct WrapCtx {
            DLGPROC user_proc;
            LPARAM user_lparam;
        } ctx{ proc, lparam };

        auto wrap_proc = [](HWND hdlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
            auto dark_bg_brush = []() -> HBRUSH {
                static HBRUSH s_br = ::CreateSolidBrush(RGB(27, 36, 48));
                return s_br;
            };
            auto dark_edit_brush = []() -> HBRUSH {
                static HBRUSH s_br = ::CreateSolidBrush(RGB(17, 24, 36));
                return s_br;
            };
            auto light_bg_brush = []() -> HBRUSH {
                static HBRUSH s_br = ::CreateSolidBrush(RGB(248, 250, 252)); // #F8FAFC
                return s_br;
            };
            auto light_ro_brush = []() -> HBRUSH {
                static HBRUSH s_br = ::CreateSolidBrush(RGB(241, 245, 249)); // #F1F5F9
                return s_br;
            };
            auto light_edit_brush = []() -> HBRUSH {
                static HBRUSH s_br = ::CreateSolidBrush(RGB(255, 255, 255)); // #FFFFFF
                return s_br;
            };
            auto apply_theme_chrome = [](HWND dlg, bool enable_dark) {
                if (HMODULE dwm = ::LoadLibraryW(L"dwmapi.dll")) {
                    using FnDwmSet = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
                    auto fn = reinterpret_cast<FnDwmSet>(::GetProcAddress(dwm, "DwmSetWindowAttribute"));
                    if (fn) {
                        BOOL v = enable_dark ? TRUE : FALSE;
                        if (FAILED(fn(dlg, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &v, sizeof(v)))) {
                            fn(dlg, 19, &v, sizeof(v));
                        }
                    }
                    ::FreeLibrary(dwm);
                }
                if (HMODULE uxt = ::LoadLibraryW(L"uxtheme.dll")) {
                    using FnSetTheme = HRESULT (WINAPI*)(HWND, LPCWSTR, LPCWSTR);
                    auto fn_theme = reinterpret_cast<FnSetTheme>(::GetProcAddress(uxt, "SetWindowTheme"));
                    if (fn_theme) {
                        for (HWND ch = ::GetWindow(dlg, GW_CHILD); ch; ch = ::GetWindow(ch, GW_HWNDNEXT)) {
                            if (::GetParent(ch) != dlg) continue;
                            wchar_t cls[64]{};
                            ::GetClassNameW(ch, cls, 64);
                            if (_wcsicmp(cls, L"Button") == 0) {
                                const LONG st = ::GetWindowLongW(ch, GWL_STYLE);
                                const LONG bt = st & BS_TYPEMASK;
                                if (bt == BS_GROUPBOX || bt == BS_AUTOCHECKBOX || bt == BS_CHECKBOX ||
                                    bt == BS_AUTORADIOBUTTON || bt == BS_RADIOBUTTON || bt == BS_AUTO3STATE) {
                                    // Clear visual-style override so WM_CTLCOLORSTATIC renders high-contrast text
                                    fn_theme(ch, L"", L"");
                                } else {
                                    fn_theme(ch, enable_dark ? L"DarkMode_Explorer" : nullptr, nullptr);
                                }
                            } else if (_wcsicmp(cls, L"Edit") == 0 || _wcsicmp(cls, L"ComboBox") == 0 ||
                                       _wcsicmp(cls, L"ListBox") == 0 || _wcsicmp(cls, L"msctls_trackbar32") == 0 ||
                                       _wcsicmp(cls, L"SysListView32") == 0 || _wcsicmp(cls, L"SysTreeView32") == 0) {
                                fn_theme(ch, enable_dark ? L"DarkMode_Explorer" : nullptr, nullptr);
                            }
                        }
                    }
                    ::FreeLibrary(uxt);
                }
            };

            if (msg == WM_INITDIALOG) {
                const auto* c = reinterpret_cast<const WrapCtx*>(lp);
                ::SetPropW(hdlg, L"M11DlgUserProc", reinterpret_cast<HANDLE>(c->user_proc));
                INT_PTR ret = c->user_proc ? c->user_proc(hdlg, WM_INITDIALOG, wp, c->user_lparam) : TRUE;
                m11::ui::ClampDialogToMonitorWorkArea(hdlg, 1320, 820);
                apply_theme_chrome(hdlg, m11::ui::GlobalDialogDarkTheme());
                return ret;
            }
            auto user_p = reinterpret_cast<DLGPROC>(::GetPropW(hdlg, L"M11DlgUserProc"));
            if (msg == WM_NCDESTROY) {
                ::RemovePropW(hdlg, L"M11DlgUserProc");
            }
            INT_PTR handled = user_p ? user_p(hdlg, msg, wp, lp) : FALSE;
            if (handled != FALSE) return handled;

            HDC hdc = reinterpret_cast<HDC>(wp);
            if (m11::ui::GlobalDialogDarkTheme()) {
                switch (msg) {
                case WM_CTLCOLORDLG:
                    return reinterpret_cast<INT_PTR>(dark_bg_brush());
                case WM_CTLCOLORSTATIC: {
                    HWND hctl = reinterpret_cast<HWND>(lp);
                    wchar_t cls[32]{};
                    if (hctl) ::GetClassNameW(hctl, cls, 32);
                    if (_wcsicmp(cls, L"Edit") == 0) {
                        ::SetTextColor(hdc, RGB(220, 232, 246));
                        ::SetBkColor(hdc, RGB(17, 24, 36));
                        return reinterpret_cast<INT_PTR>(dark_edit_brush());
                    }
                    ::SetTextColor(hdc, RGB(230, 238, 248));
                    ::SetBkColor(hdc, RGB(27, 36, 48));
                    return reinterpret_cast<INT_PTR>(dark_bg_brush());
                }
                case WM_CTLCOLORBTN:
                    ::SetTextColor(hdc, RGB(230, 238, 248));
                    ::SetBkColor(hdc, RGB(27, 36, 48));
                    return reinterpret_cast<INT_PTR>(dark_bg_brush());
                case WM_CTLCOLOREDIT:
                case WM_CTLCOLORLISTBOX:
                    ::SetTextColor(hdc, RGB(230, 238, 248));
                    ::SetBkColor(hdc, RGB(17, 24, 36));
                    return reinterpret_cast<INT_PTR>(dark_edit_brush());
                default:
                    break;
                }
            } else {
                switch (msg) {
                case WM_CTLCOLORDLG:
                    return reinterpret_cast<INT_PTR>(light_bg_brush());
                case WM_CTLCOLORSTATIC: {
                    HWND hctl = reinterpret_cast<HWND>(lp);
                    wchar_t cls[32]{};
                    if (hctl) ::GetClassNameW(hctl, cls, 32);
                    if (_wcsicmp(cls, L"Edit") == 0) {
                        ::SetTextColor(hdc, RGB(15, 23, 42));
                        ::SetBkColor(hdc, RGB(241, 245, 249));
                        return reinterpret_cast<INT_PTR>(light_ro_brush());
                    }
                    ::SetTextColor(hdc, RGB(15, 23, 42));
                    ::SetBkColor(hdc, RGB(248, 250, 252));
                    return reinterpret_cast<INT_PTR>(light_bg_brush());
                }
                case WM_CTLCOLORBTN:
                    ::SetTextColor(hdc, RGB(15, 23, 42));
                    ::SetBkColor(hdc, RGB(248, 250, 252));
                    return reinterpret_cast<INT_PTR>(light_bg_brush());
                case WM_CTLCOLOREDIT:
                case WM_CTLCOLORLISTBOX:
                    ::SetTextColor(hdc, RGB(15, 23, 42));
                    ::SetBkColor(hdc, RGB(255, 255, 255));
                    return reinterpret_cast<INT_PTR>(light_edit_brush());
                default:
                    break;
                }
            }
            return FALSE;
        };

        return ::DialogBoxIndirectParamW(
            ::GetModuleHandleW(nullptr),
            reinterpret_cast<LPCDLGTEMPLATEW>(buf_.data()),
            owner,
            wrap_proc,
            reinterpret_cast<LPARAM>(&ctx));
    }

private:
    std::vector<std::uint8_t> buf_;
    WORD item_count_ = 0;

    void append_raw(const void* data, std::size_t n) {
        const auto* p = static_cast<const std::uint8_t*>(data);
        buf_.insert(buf_.end(), p, p + n);
    }

    void append_word(WORD w) {
        append_raw(&w, sizeof(w));
    }

    void append_wstr(const wchar_t* s) {
        if (!s) s = L"";
        std::size_t len = std::wcslen(s) + 1;
        append_raw(s, len * sizeof(wchar_t));
    }

    void align_dword() {
        while ((buf_.size() & 3u) != 0) {
            buf_.push_back(0);
        }
    }

    void add_item(WORD cls_atom, WORD id, short x, short y, short cx, short cy,
                  DWORD style, DWORD ex_style, const wchar_t* text) {
        align_dword();
        DLGITEMTEMPLATE item{};
        item.style = style;
        item.dwExtendedStyle = ex_style;
        item.x = x;
        item.y = y;
        item.cx = cx;
        item.cy = cy;
        item.id = id;
        append_raw(&item, sizeof(item));
        append_word(0xFFFF);
        append_word(cls_atom);
        append_wstr(translate_ui_if_en(text));
        append_word(0x0000);
        ++item_count_;
    }

    void add_item_str(const wchar_t* cls_name, WORD id, short x, short y, short cx, short cy,
                      DWORD style, DWORD ex_style, const wchar_t* text) {
        align_dword();
        DLGITEMTEMPLATE item{};
        item.style = style;
        item.dwExtendedStyle = ex_style;
        item.x = x;
        item.y = y;
        item.cx = cx;
        item.cy = cy;
        item.id = id;
        append_raw(&item, sizeof(item));
        append_wstr(cls_name);
        append_wstr(translate_ui_if_en(text));
        append_word(0x0000);
        ++item_count_;
    }
};

inline std::wstring get_dlg_text(HWND dlg, int id) {
    HWND ctrl = ::GetDlgItem(dlg, id);
    if (!ctrl) return L"";
    int len = ::GetWindowTextLengthW(ctrl);
    if (len <= 0) return L"";
    std::wstring s(static_cast<std::size_t>(len) + 1, L'\0');
    int got = ::GetWindowTextW(ctrl, &s[0], len + 1);
    s.resize(got > 0 ? static_cast<std::size_t>(got) : 0);
    return s;
}

inline std::wstring trim_wstr(const std::wstring& s) {
    std::size_t b = 0;
    while (b < s.size() && std::iswspace(s[b])) ++b;
    std::size_t e = s.size();
    while (e > b && std::iswspace(s[e - 1])) --e;
    return s.substr(b, e - b);
}

inline bool parse_double(HWND dlg, int id, double& out) {
    std::wstring s = trim_wstr(get_dlg_text(dlg, id));
    if (s.empty()) return false;
    wchar_t* endptr = nullptr;
    double val = std::wcstod(s.c_str(), &endptr);
    if (endptr == s.c_str() || *endptr != L'\0' || !std::isfinite(val)) {
        return false;
    }
    out = val;
    return true;
}

inline std::wstring format_num(double v, int max_dec = 4) {
    if (!std::isfinite(v)) return L"0";
    if (std::fabs(v) < 1e-12) v = 0.0;
    wchar_t buf[64]{};
    if (std::fabs(v) >= 1e6 || (v != 0.0 && std::fabs(v) < 1e-4)) {
        std::swprintf(buf, 64, L"%.4g", v);
        return buf;
    }
    std::swprintf(buf, 64, L"%.*f", max_dec, v);
    std::wstring s = buf;
    auto dot = s.find(L'.');
    if (dot != std::wstring::npos) {
        while (!s.empty() && s.back() == L'0') s.pop_back();
        if (!s.empty() && s.back() == L'.') s.pop_back();
    }
    if (s == L"-0") s = L"0";
    return s;
}

inline void set_dlg_num(HWND dlg, int id, double v, int max_dec = 4) {
    std::wstring s = format_num(v, max_dec);
    ::SetDlgItemTextW(dlg, id, s.c_str());
}

inline void warn_msg(HWND owner, const wchar_t* msg) {
    ::MessageBoxW(owner, msg, tr_ui(L"参数输入提示", L"Input Validation"), MB_OK | MB_ICONWARNING);
}

inline std::wstring extract_filename(const std::wstring& path) {
    auto pos = path.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? path : path.substr(pos + 1);
}

inline std::wstring format_sample_list_row(const std::wstring& full) {
    std::wstring fname = extract_filename(full);
    if (fname.empty()) fname = full;
    std::wstring ext = L"FILE";
    auto dot = fname.find_last_of(L'.');
    if (dot != std::wstring::npos && dot + 1 < fname.size()) {
        ext.clear();
        for (size_t i = dot + 1; i < fname.size(); ++i) {
            wchar_t ch = fname[i];
            if (ch >= L'a' && ch <= L'z') ch = static_cast<wchar_t>(ch - L'a' + L'A');
            ext.push_back(ch);
        }
        if (ext.empty()) ext = L"FILE";
    }
    WIN32_FILE_ATTRIBUTE_DATA fad{};
    if (!full.empty() && ::GetFileAttributesExW(full.c_str(), GetFileExInfoStandard, &fad) &&
        (fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        const unsigned long long bytes =
            (static_cast<unsigned long long>(fad.nFileSizeHigh) << 32) |
            static_cast<unsigned long long>(fad.nFileSizeLow);
        wchar_t szbuf[48]{};
        if (bytes >= 1024ULL * 1024ULL) {
            std::swprintf(szbuf, 48, L"%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
        } else if (bytes >= 1024ULL) {
            const unsigned long long kb = (std::max)(1ULL, (bytes + 512ULL) / 1024ULL);
            std::swprintf(szbuf, 48, L"%llu KB", kb);
        } else {
            std::swprintf(szbuf, 48, L"%llu B", bytes);
        }
        return fname + L"   [" + szbuf + L" \x00B7 " + ext + L"]";
    }
    return fname + L"   [" + ext + L"]";
}

inline void draw_welcome_banner(HDC hdc, const RECT& rc) {
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;

    // Petroleum-blue gradient background matching MountainsLab 11 Office2016WordBlueGradient
    int strips = (std::max)(1, w);
    for (int x = 0; x < strips; ++x) {
        double t = static_cast<double>(x) / static_cast<double>(strips);
        int r = static_cast<int>(9  + t * (0  - 9));
        int g = static_cast<int>(49 + t * (120 - 49));
        int b = static_cast<int>(79 + t * (175 - 79));
        HPEN pen = ::CreatePen(PS_SOLID, 1, RGB(r, g, b));
        HGDIOBJ oldP = ::SelectObject(hdc, pen);
        ::MoveToEx(hdc, rc.left + x, rc.top, nullptr);
        ::LineTo(hdc, rc.left + x, rc.bottom);
        ::SelectObject(hdc, oldP);
        ::DeleteObject(pen);
    }

    // Bottom gold/cyan accent rule
    HPEN accPen = ::CreatePen(PS_SOLID, 2, RGB(252, 195, 10));
    HGDIOBJ oldAcc = ::SelectObject(hdc, accPen);
    ::MoveToEx(hdc, rc.left, rc.bottom - 1, nullptr);
    ::LineTo(hdc, rc.right, rc.bottom - 1);
    ::SelectObject(hdc, oldAcc);
    ::DeleteObject(accPen);

    // Twin-mountain wireframe emblem on left
    int cx = rc.left + 44;
    int cy = rc.top + h / 2 - 2;
    HPEN peakPen = ::CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    HGDIOBJ oldPeak = ::SelectObject(hdc, peakPen);
    POINT leftPeak[3] = { {cx - 26, cy + 16}, {cx - 8, cy - 12}, {cx + 10, cy + 16} };
    ::Polyline(hdc, leftPeak, 3);
    POINT rightPeak[3] = { {cx - 4, cy + 8}, {cx + 10, cy - 17}, {cx + 28, cy + 16} };
    ::Polyline(hdc, rightPeak, 3);
    ::MoveToEx(hdc, cx - 28, cy + 17, nullptr);
    ::LineTo(hdc, cx + 29, cy + 17);
    ::SelectObject(hdc, oldPeak);
    ::DeleteObject(peakPen);

    // Title & subtitle
    ::SetBkMode(hdc, TRANSPARENT);
    HFONT hFontTitle = ::CreateFontW(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
    HFONT hFontSub = ::CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                   DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                   CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");

    HGDIOBJ oldFont = ::SelectObject(hdc, hFontTitle);
    ::SetTextColor(hdc, RGB(255, 255, 255));
    RECT trTitle{ rc.left + 84, rc.top + 10, rc.right - 14, rc.top + 38 };
    ::DrawTextW(hdc, L"MountainsLab\x00AE Premium 11", -1, &trTitle, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    ::SelectObject(hdc, hFontSub);
    ::SetTextColor(hdc, RGB(190, 224, 245));
    RECT trSub{ rc.left + 85, rc.top + 38, rc.right - 14, rc.bottom - 8 };
    ::DrawTextW(hdc,
                m11::i18n::IsEnglish()
                    ? L"MountainsLab\x00AE Premium 11 Portable Edition (VS2022 x64 Release, Lock-Free)"
                    : L"MountainsLab\x00AE Premium 11 \x4FBF\x643A\x4E13\x4E1A\x7248 (VS2022 x64 Release \x65E0\x9501\x7248)",
                -1, &trSub, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    ::SelectObject(hdc, oldFont);
    ::DeleteObject(hFontTitle);
    ::DeleteObject(hFontSub);
}

inline constexpr const wchar_t* kResultCalcQuickSyms[10] = {
    L"Sa", L"Sq", L"Sz", L"Sp", L"Sv", L"Sdr", L"Sdq", L"Sk", L"Str", L"Ra"
};

inline constexpr WORD IDC_PREVIEW_GRP       = 2400;
inline constexpr WORD IDC_PREVIEW_ENABLE    = 2401;
inline constexpr WORD IDC_PREVIEW_MODE_SIDE = 2402;
inline constexpr WORD IDC_PREVIEW_MODE_PROC = 2403;
inline constexpr WORD IDC_PREVIEW_STATS     = 2404;
inline constexpr WORD IDC_PREVIEW_CANVAS    = 2405;
inline constexpr WORD IDC_CUST_HISTOGRAM    = 2410;

struct DibSurface {
    HDC mem_dc = nullptr;
    HBITMAP bmp = nullptr;
    HGDIOBJ old_bmp = nullptr;
    std::uint32_t* bits = nullptr;
    int w = 0;
    int h = 0;

    ~DibSurface() { release(); }

    void release() {
        if (mem_dc) {
            if (old_bmp) {
                ::SelectObject(mem_dc, old_bmp);
                old_bmp = nullptr;
            }
            if (bmp) {
                ::DeleteObject(bmp);
                bmp = nullptr;
            }
            ::DeleteDC(mem_dc);
            mem_dc = nullptr;
        }
        bits = nullptr;
        w = 0;
        h = 0;
    }

    bool ensure(HDC ref_dc, int nw, int nh) {
        if (nw <= 0 || nh <= 0) return false;
        if (mem_dc && bmp && bits && nw == w && nh == h) return true;
        release();
        mem_dc = ::CreateCompatibleDC(ref_dc);
        if (!mem_dc) return false;
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = nw;
        bmi.bmiHeader.biHeight = -nh;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void* raw = nullptr;
        bmp = ::CreateDIBSection(ref_dc, &bmi, DIB_RGB_COLORS, &raw, nullptr, 0);
        if (!bmp || !raw) {
            release();
            return false;
        }
        old_bmp = ::SelectObject(mem_dc, bmp);
        bits = static_cast<std::uint32_t*>(raw);
        w = nw;
        h = nh;
        return true;
    }

    static constexpr std::uint32_t rgb(std::uint8_t r, std::uint8_t g, std::uint8_t b) noexcept {
        return (static_cast<std::uint32_t>(r) << 16) |
               (static_cast<std::uint32_t>(g) << 8)  |
               static_cast<std::uint32_t>(b);
    }

    void fill_rect(int x0, int y0, int rw, int rh, std::uint32_t c) {
        if (!bits) return;
        const int x1 = (std::min)(w, x0 + rw);
        const int y1 = (std::min)(h, y0 + rh);
        const int sx = (std::max)(0, x0);
        const int sy = (std::max)(0, y0);
        for (int y = sy; y < y1; ++y) {
            std::uint32_t* row = bits + static_cast<std::size_t>(y) * w;
            for (int x = sx; x < x1; ++x) row[x] = c;
        }
    }

    void blend_rect(int x0, int y0, int rw, int rh, std::uint8_t r, std::uint8_t g, std::uint8_t b, int alpha255) {
        if (!bits) return;
        const int x1 = (std::min)(w, x0 + rw);
        const int y1 = (std::min)(h, y0 + rh);
        const int sx = (std::max)(0, x0);
        const int sy = (std::max)(0, y0);
        const int inv = 255 - alpha255;
        for (int y = sy; y < y1; ++y) {
            std::uint32_t* row = bits + static_cast<std::size_t>(y) * w;
            for (int x = sx; x < x1; ++x) {
                const std::uint32_t dst = row[x];
                const int dr = (dst >> 16) & 0xFF;
                const int dg = (dst >> 8) & 0xFF;
                const int db = dst & 0xFF;
                const std::uint8_t nr = static_cast<std::uint8_t>((dr * inv + r * alpha255) / 255);
                const std::uint8_t ng = static_cast<std::uint8_t>((dg * inv + g * alpha255) / 255);
                const std::uint8_t nb = static_cast<std::uint8_t>((db * inv + b * alpha255) / 255);
                row[x] = rgb(nr, ng, nb);
            }
        }
    }

    void draw_rect_outline(int x0, int y0, int rw, int rh, std::uint32_t c, int thick = 1) {
        fill_rect(x0, y0, rw, thick, c);
        fill_rect(x0, y0 + rh - thick, rw, thick, c);
        fill_rect(x0, y0, thick, rh, c);
        fill_rect(x0 + rw - thick, y0, thick, rh, c);
    }
};

inline void add_preview_pane_controls(DlgBuilder& db, short px, short py, short pw, short ph) {
    db.add_groupbox(IDC_PREVIEW_GRP, px, py, pw, ph, L"实时图形预览 (Mountains 视图)");
    db.add_checkbox(IDC_PREVIEW_ENABLE, px + 8, py + 12, 64, 12, L"实时预览", true);
    db.add_radio(IDC_PREVIEW_MODE_SIDE, px + 76,  py + 12, 68, 12, L"前后并排对比", true);
    db.add_radio(IDC_PREVIEW_MODE_PROC, px + 148, py + 12, 68, 12, L"仅处理后预览", false);
    db.add_label(IDC_PREVIEW_STATS, px + 6, py + 26, pw - 12, 12, L"原: --  ->  预: --", SS_ENDELLIPSIS | SS_NOPREFIX);
    db.add_static_notify(IDC_PREVIEW_CANVAS, px + 6, py + 40, pw - 12, ph - 46);
}

inline void sync_trackbar_to_edit(HWND dlg, WORD sld_id, WORD edt_id, double val, int prec,
                                  int pos, bool& syncing) {
    syncing = true;
    set_dlg_num(dlg, edt_id, val, prec);
    ::SendDlgItemMessageW(dlg, sld_id, TBM_SETPOS, TRUE, static_cast<LPARAM>(pos));
    syncing = false;
}

inline double dpi_scale_of(HWND hwnd) noexcept;
inline void draw_grid_tile_to_dib(
    DibSurface& dib, const mt::StudiableGrid& g,
    int tx, int ty, int tw, int th,
    const wchar_t* caption, const wchar_t* unit_lbl,
    HFONT hfont, double dpi_scale, int palette_idx = 0, RECT* out_img_rc = nullptr,
    bool use_custom_zbounds = false, double custom_zmin = 0.0, double custom_zmax = 0.0);

class LivePreviewCtrl {
public:
    bool enabled = true;
    bool side_by_side = true;
    bool roi_mode = false;
    int roi_style = 0;     // 0:Crop Green, 1:Exclude Dashed Red, 2:Include Dashed Green
    bool three_pt_mode = false;
    double* p_pts3_pct = nullptr;
    int drag_pt_idx = -1;
    int next_pt_idx = 0;
    std::function<void()> on_pts3_changed;
    bool thresh_invert_preview = false;
    double thresh_low_pct = 1.0;
    double thresh_high_pct = 99.0;
    RoiDlgParams* p_roi = nullptr;
    std::function<void()> on_roi_changed;

    void attach(HWND dlg, const mt::StudiableGrid* src_grid, int max_dim = 80) {
        dlg_ = dlg;
        canvas_ = ::GetDlgItem(dlg, IDC_PREVIEW_CANVAS);
        m11::coloc::detail::ensure_gdiplus_started();
        cpp_dll_.init(m11::portable::ResolveExeDir());

        if (src_grid && !src_grid->empty()) {
            orig_small_ = MakeDownsampledPreviewGrid(*src_grid, max_dim);
            ComputeGridSaSqSzNmp(orig_small_, orig_sa_, orig_sq_, orig_sz_, orig_nmp_);
            proc_small_ = orig_small_;
            proc_sa_ = orig_sa_;
            proc_sq_ = orig_sq_;
            proc_sz_ = orig_sz_;
            proc_nmp_ = orig_nmp_;
        }

        ::CheckDlgButton(dlg, IDC_PREVIEW_ENABLE, enabled ? BST_CHECKED : BST_UNCHECKED);
        ::CheckRadioButton(dlg, IDC_PREVIEW_MODE_SIDE, IDC_PREVIEW_MODE_PROC,
                           side_by_side ? IDC_PREVIEW_MODE_SIDE : IDC_PREVIEW_MODE_PROC);
        update_stats_label();

        if (canvas_ && ::IsWindow(canvas_)) {
            ::SetPropW(canvas_, L"M11PreviewPtr", this);
            WNDPROC old_p = reinterpret_cast<WNDPROC>(::SetWindowLongPtrW(
                canvas_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&LivePreviewCtrl::wnd_proc)));
            ::SetPropW(canvas_, L"M11PreviewOldProc", reinterpret_cast<HANDLE>(old_p));
            ::InvalidateRect(canvas_, nullptr, FALSE);
        }
    }

    void detach() {
        if (canvas_ && ::IsWindow(canvas_)) {
            auto old_p = reinterpret_cast<WNDPROC>(::GetPropW(canvas_, L"M11PreviewOldProc"));
            if (old_p) {
                ::SetWindowLongPtrW(canvas_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(old_p));
            }
            ::RemovePropW(canvas_, L"M11PreviewPtr");
            ::RemovePropW(canvas_, L"M11PreviewOldProc");
        }
        canvas_ = nullptr;
        dlg_ = nullptr;
    }

    bool handle_command(WORD id) {
        if (id == IDC_PREVIEW_ENABLE) {
            enabled = (::IsDlgButtonChecked(dlg_, IDC_PREVIEW_ENABLE) == BST_CHECKED);
            if (enabled && !last_ops_.empty()) {
                update_ops(last_ops_);
            } else {
                update_stats_label();
                invalidate();
            }
            return true;
        }
        if (id == IDC_PREVIEW_MODE_SIDE || id == IDC_PREVIEW_MODE_PROC) {
            side_by_side = (::IsDlgButtonChecked(dlg_, IDC_PREVIEW_MODE_SIDE) == BST_CHECKED);
            invalidate();
            return true;
        }
        return false;
    }

    void update_ops(const std::vector<mt::OpRecord>& ops) {
        last_ops_ = ops;
        if (!enabled || orig_small_.empty()) {
            update_stats_label();
            invalidate();
            return;
        }
        LivePreviewResult r = ComputeLivePreviewSample(orig_small_, ops, 96, &cpp_dll_);
        if (r.ok) {
            proc_small_ = std::move(r.proc_grid);
            proc_sa_ = r.proc_sa;
            proc_sq_ = r.proc_sq;
            proc_sz_ = r.proc_sz;
            proc_nmp_ = r.proc_nmp;
            last_ms_ = r.elapsed_ms;
        }
        update_stats_label();
        invalidate();
    }

    void invalidate() {
        if (canvas_ && ::IsWindow(canvas_)) {
            ::InvalidateRect(canvas_, nullptr, FALSE);
        }
    }

    const mt::StudiableGrid& orig_grid() const noexcept { return orig_small_; }

private:
    HWND dlg_ = nullptr;
    HWND canvas_ = nullptr;
    DibSurface dib_;
    mt::CppRefDll cpp_dll_;
    mt::StudiableGrid orig_small_;
    mt::StudiableGrid proc_small_;
    std::vector<mt::OpRecord> last_ops_;
    double orig_sa_ = 0.0, orig_sq_ = 0.0, orig_sz_ = 0.0;
    double proc_sa_ = 0.0, proc_sq_ = 0.0, proc_sz_ = 0.0;
    int orig_nmp_ = 0, proc_nmp_ = 0;
    double last_ms_ = 0.0;

    RECT orig_img_rc_{};
    int drag_hit_ = 0; // 1:TL, 2:TR, 3:BL, 4:BR, 5:Move
    double drag_start_mx_ = 0.0, drag_start_my_ = 0.0;
    RoiDlgParams drag_start_roi_{};

    void update_stats_label() {
        if (!dlg_) return;
        const bool en = m11::i18n::IsEnglish();
        if (orig_small_.empty()) {
            ::SetDlgItemTextW(dlg_, IDC_PREVIEW_STATS,
                              en ? L"No surface grid to preview (parameters only)"
                                 : L"无当前文档预览数据 (独立参数配置)");
            return;
        }
        if (!enabled) {
            ::SetDlgItemTextW(dlg_, IDC_PREVIEW_STATS,
                              en ? L"Live preview paused (check 'Live Preview' to resume)"
                                 : L"实时预览已暂停 (勾选「实时预览」恢复计算)");
            return;
        }
        wchar_t buf[256]{};
        if (proc_nmp_ != orig_nmp_) {
            std::swprintf(buf, 256,
                          en ? L"Orig Sa=%.2f Sz=%.2f \x2192 Prev Sa'=%.2f Sz'=%.2f | NMP=%d (%.1fms)"
                             : L"原 Sa=%.2f Sz=%.2f \x2192 预 Sa'=%.2f Sz'=%.2f | NMP=%d (%.1fms)",
                          orig_sa_, orig_sz_, proc_sa_, proc_sz_, proc_nmp_, last_ms_);
        } else {
            std::swprintf(buf, 256,
                          en ? L"Orig Sa=%.2f Sq=%.2f \x2192 Prev Sa'=%.2f Sq'=%.2f Sz'=%.2f (%.1fms)"
                             : L"原 Sa=%.2f Sq=%.2f \x2192 预 Sa'=%.2f Sq'=%.2f Sz'=%.2f (%.1fms)",
                          orig_sa_, orig_sq_, proc_sa_, proc_sq_, proc_sz_, last_ms_);
        }
        ::SetDlgItemTextW(dlg_, IDC_PREVIEW_STATS, buf);
    }

    static double quantile_sorted(const std::vector<double>& s, double pct) {
        if (s.empty()) return 0.0;
        const double u = (std::clamp)(pct / 100.0, 0.0, 1.0) * static_cast<double>(s.size() - 1);
        const std::size_t i0 = static_cast<std::size_t>(std::floor(u));
        const std::size_t i1 = (std::min)(s.size() - 1, i0 + 1);
        const double f = u - static_cast<double>(i0);
        return s[i0] * (1.0 - f) + s[i1] * f;
    }

    mt::StudiableGrid build_display_proc_grid() const {
        if (!thresh_invert_preview || orig_small_.empty()) {
            return proc_small_;
        }
        std::vector<double> vals;
        vals.reserve(orig_small_.z_um.size());
        for (double v : orig_small_.z_um) {
            if (std::isfinite(v)) vals.push_back(v);
        }
        if (vals.empty()) return proc_small_;
        std::sort(vals.begin(), vals.end());
        const double qlo = quantile_sorted(vals, thresh_low_pct);
        const double qhi = quantile_sorted(vals, thresh_high_pct);
        mt::StudiableGrid inv = orig_small_;
        for (double& v : inv.z_um) {
            if (std::isfinite(v) && v >= qlo && v <= qhi) {
                v = std::numeric_limits<double>::quiet_NaN();
            }
        }
        return inv;
    }

    void draw_heatmap_tile(const mt::StudiableGrid& g, int tx, int ty, int tw, int th,
                           const wchar_t* caption, HFONT hfont, RECT* out_img_rc = nullptr) {
        draw_grid_tile_to_dib(dib_, g, tx, ty, tw, th, caption, L"µm", hfont,
                              dlg_ ? dpi_scale_of(dlg_) : 1.0, 0, out_img_rc);
    }

    void draw_roi_overlay() {
        const int iw = orig_img_rc_.right - orig_img_rc_.left;
        const int ih = orig_img_rc_.bottom - orig_img_rc_.top;
        if (iw <= 4 || ih <= 4) return;

        if (three_pt_mode && p_pts3_pct) {
            POINT ppts[3]{};
            for (int k = 0; k < 3; ++k) {
                const double xp = (std::clamp)(p_pts3_pct[k * 2 + 0], 0.0, 100.0);
                const double yp = (std::clamp)(p_pts3_pct[k * 2 + 1], 0.0, 100.0);
                ppts[k].x = orig_img_rc_.left + static_cast<int>(std::llround(xp / 100.0 * iw));
                ppts[k].y = orig_img_rc_.top  + static_cast<int>(std::llround(yp / 100.0 * ih));
            }
            {
                Gdiplus::Graphics gr(dib_.mem_dc);
                gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                Gdiplus::Pen tri_pen(Gdiplus::Color(220, 56, 189, 248), 1.8f);
                tri_pen.SetDashStyle(Gdiplus::DashStyleDash);
                gr.DrawLine(&tri_pen, static_cast<Gdiplus::REAL>(ppts[0].x), static_cast<Gdiplus::REAL>(ppts[0].y),
                            static_cast<Gdiplus::REAL>(ppts[1].x), static_cast<Gdiplus::REAL>(ppts[1].y));
                gr.DrawLine(&tri_pen, static_cast<Gdiplus::REAL>(ppts[1].x), static_cast<Gdiplus::REAL>(ppts[1].y),
                            static_cast<Gdiplus::REAL>(ppts[2].x), static_cast<Gdiplus::REAL>(ppts[2].y));
                gr.DrawLine(&tri_pen, static_cast<Gdiplus::REAL>(ppts[2].x), static_cast<Gdiplus::REAL>(ppts[2].y),
                            static_cast<Gdiplus::REAL>(ppts[0].x), static_cast<Gdiplus::REAL>(ppts[0].y));
            }
            const wchar_t* tags[3] = { L"P1", L"P2", L"P3" };
            const std::uint32_t pcols[3] = {
                DibSurface::rgb(239, 68, 68),
                DibSurface::rgb(16, 185, 129),
                DibSurface::rgb(59, 130, 246)
            };
            HFONT hf = reinterpret_cast<HFONT>(::SendMessageW(dlg_, WM_GETFONT, 0, 0));
            if (!hf) hf = static_cast<HFONT>(::GetStockObject(DEFAULT_GUI_FONT));
            HGDIOBJ of = ::SelectObject(dib_.mem_dc, hf);
            ::SetBkMode(dib_.mem_dc, TRANSPARENT);
            for (int k = 0; k < 3; ++k) {
                const int px = ppts[k].x, py = ppts[k].y;
                dib_.fill_rect(px - 6, py - 1, 13, 3, DibSurface::rgb(255, 255, 255));
                dib_.fill_rect(px - 1, py - 6, 3, 13, DibSurface::rgb(255, 255, 255));
                dib_.fill_rect(px - 4, py - 4, 9, 9, pcols[k]);
                dib_.draw_rect_outline(px - 4, py - 4, 9, 9, DibSurface::rgb(255, 255, 255), 1);
                RECT tr{ px + 6, py - 8, px + 34, py + 8 };
                ::SetTextColor(dib_.mem_dc, RGB(255, 255, 255));
                ::DrawTextW(dib_.mem_dc, tags[k], -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }
            ::SelectObject(dib_.mem_dc, of);
        }

        if (!roi_mode || !p_roi) return;

        const double x0 = (std::clamp)(p_roi->x0_pct, 0.0, 95.0);
        const double y0 = (std::clamp)(p_roi->y0_pct, 0.0, 95.0);
        const double w  = (std::clamp)(p_roi->w_pct, 5.0, 100.0 - x0);
        const double h  = (std::clamp)(p_roi->h_pct, 5.0, 100.0 - y0);

        const int rx0 = orig_img_rc_.left + static_cast<int>(std::llround(x0 / 100.0 * iw));
        const int ry0 = orig_img_rc_.top  + static_cast<int>(std::llround(y0 / 100.0 * ih));
        const int rx1 = orig_img_rc_.left + static_cast<int>(std::llround((x0 + w) / 100.0 * iw));
        const int ry1 = orig_img_rc_.top  + static_cast<int>(std::llround((y0 + h) / 100.0 * ih));

        if (roi_style == 1) {
            // Exclude ROI: tint inside red & draw dashed red outline
            dib_.blend_rect(rx0, ry0, (std::max)(4, rx1 - rx0), (std::max)(4, ry1 - ry0), 239, 68, 68, 72);
            Gdiplus::Graphics gr(dib_.mem_dc);
            Gdiplus::Pen p(Gdiplus::Color(255, 239, 68, 68), 2.0f);
            p.SetDashStyle(Gdiplus::DashStyleDash);
            gr.DrawRectangle(&p, static_cast<Gdiplus::REAL>(rx0), static_cast<Gdiplus::REAL>(ry0),
                             static_cast<Gdiplus::REAL>((std::max)(4, rx1 - rx0)),
                             static_cast<Gdiplus::REAL>((std::max)(4, ry1 - ry0)));
        } else {
            // Dim outside ROI
            dib_.blend_rect(orig_img_rc_.left, orig_img_rc_.top, iw, ry0 - orig_img_rc_.top, 18, 24, 36, 110);
            dib_.blend_rect(orig_img_rc_.left, ry1, iw, orig_img_rc_.bottom - ry1, 18, 24, 36, 110);
            dib_.blend_rect(orig_img_rc_.left, ry0, rx0 - orig_img_rc_.left, ry1 - ry0, 18, 24, 36, 110);
            dib_.blend_rect(rx1, ry0, orig_img_rc_.right - rx1, ry1 - ry0, 18, 24, 36, 110);
            if (roi_style == 2) {
                Gdiplus::Graphics gr(dib_.mem_dc);
                Gdiplus::Pen p(Gdiplus::Color(255, 16, 210, 130), 2.0f);
                p.SetDashStyle(Gdiplus::DashStyleDash);
                gr.DrawRectangle(&p, static_cast<Gdiplus::REAL>(rx0), static_cast<Gdiplus::REAL>(ry0),
                                 static_cast<Gdiplus::REAL>((std::max)(4, rx1 - rx0)),
                                 static_cast<Gdiplus::REAL>((std::max)(4, ry1 - ry0)));
            } else {
                dib_.draw_rect_outline(rx0, ry0, (std::max)(4, rx1 - rx0), (std::max)(4, ry1 - ry0),
                                       DibSurface::rgb(16, 210, 130), 2);
            }
        }
        const int hs = 4;
        const std::uint32_t hcol = (roi_style == 1) ? DibSurface::rgb(185, 28, 28) : DibSurface::rgb(12, 120, 75);
        const int pts[4][2] = { {rx0, ry0}, {rx1, ry0}, {rx0, ry1}, {rx1, ry1} };
        for (const auto& pt : pts) {
            dib_.fill_rect(pt[0] - hs, pt[1] - hs, hs * 2 + 1, hs * 2 + 1, DibSurface::rgb(255, 255, 255));
            dib_.draw_rect_outline(pt[0] - hs, pt[1] - hs, hs * 2 + 1, hs * 2 + 1, hcol, 1);
        }
    }

    int hit_test_roi(int mx, int my) const {
        if (!roi_mode || !p_roi) return 0;
        const int iw = orig_img_rc_.right - orig_img_rc_.left;
        const int ih = orig_img_rc_.bottom - orig_img_rc_.top;
        if (iw <= 4 || ih <= 4) return 0;

        const int rx0 = orig_img_rc_.left + static_cast<int>(std::llround(p_roi->x0_pct / 100.0 * iw));
        const int ry0 = orig_img_rc_.top  + static_cast<int>(std::llround(p_roi->y0_pct / 100.0 * ih));
        const int rx1 = orig_img_rc_.left + static_cast<int>(std::llround((p_roi->x0_pct + p_roi->w_pct) / 100.0 * iw));
        const int ry1 = orig_img_rc_.top  + static_cast<int>(std::llround((p_roi->y0_pct + p_roi->h_pct) / 100.0 * ih));

        constexpr int kTol = 8;
        if (std::abs(mx - rx0) <= kTol && std::abs(my - ry0) <= kTol) return 1;
        if (std::abs(mx - rx1) <= kTol && std::abs(my - ry0) <= kTol) return 2;
        if (std::abs(mx - rx0) <= kTol && std::abs(my - ry1) <= kTol) return 3;
        if (std::abs(mx - rx1) <= kTol && std::abs(my - ry1) <= kTol) return 4;
        if (mx >= rx0 && mx <= rx1 && my >= ry0 && my <= ry1) return 5;
        return 0;
    }

    void paint(HWND hwnd) {
        PAINTSTRUCT ps{};
        HDC hdc = ::BeginPaint(hwnd, &ps);
        RECT rc{};
        ::GetClientRect(hwnd, &rc);
        const int cw = rc.right - rc.left;
        const int ch = rc.bottom - rc.top;
        if (cw > 4 && ch > 4 && dib_.ensure(hdc, cw, ch)) {
            dib_.fill_rect(0, 0, cw, ch, DibSurface::rgb(245, 247, 250));
            dib_.draw_rect_outline(0, 0, cw, ch, DibSurface::rgb(200, 208, 220));
            HFONT hfont = reinterpret_cast<HFONT>(::SendMessageW(dlg_, WM_GETFONT, 0, 0));
            if (!hfont) hfont = static_cast<HFONT>(::GetStockObject(DEFAULT_GUI_FONT));

            orig_img_rc_ = RECT{};
            if (!enabled || orig_small_.empty()) {
                HGDIOBJ old_f = ::SelectObject(dib_.mem_dc, hfont);
                ::SetBkMode(dib_.mem_dc, TRANSPARENT);
                ::SetTextColor(dib_.mem_dc, RGB(110, 122, 138));
                RECT tr{ 10, 10, cw - 10, ch - 10 };
                const bool en = m11::i18n::IsEnglish();
                const wchar_t* msg = orig_small_.empty()
                    ? (en ? L"No surface grid available for preview\n(Will apply to active surface on OK)"
                          : L"当前文档无可预览地形网格\n(确定后将应用于活动表面)")
                    : (en ? L"Live preview paused" : L"实时预览已暂停");
                ::DrawTextW(dib_.mem_dc, msg, -1, &tr, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
                ::SelectObject(dib_.mem_dc, old_f);
            } else {
                mt::StudiableGrid disp_proc = build_display_proc_grid();
                const bool en = m11::i18n::IsEnglish();
                const wchar_t* lbl_orig = en ? L"Original" : L"原始表面 (Original)";
                const wchar_t* lbl_proc = thresh_invert_preview
                    ? (en ? L"Excluded Region" : L"排除区域高亮 (Excluded)")
                    : (en ? L"Processed Preview" : L"处理后预览 (Preview)");
                if (side_by_side) {
                    const int gap = 6;
                    const int tile_w = (cw - gap * 3) / 2;
                    const int tile_h = ch - gap * 2;
                    draw_heatmap_tile(orig_small_, gap, gap, tile_w, tile_h, lbl_orig, hfont, &orig_img_rc_);
                    draw_heatmap_tile(disp_proc, gap * 2 + tile_w, gap, tile_w, tile_h, lbl_proc, hfont);
                    draw_roi_overlay();
                } else {
                    const int gap = 6;
                    draw_heatmap_tile(disp_proc, gap, gap, cw - gap * 2, ch - gap * 2,
                                      lbl_proc,
                                      hfont, (roi_mode || three_pt_mode) ? &orig_img_rc_ : nullptr);
                    draw_roi_overlay();
                }
            }
            ::BitBlt(hdc, 0, 0, cw, ch, dib_.mem_dc, 0, 0, SRCCOPY);
        }
        ::EndPaint(hwnd, &ps);
    }

    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        auto* self = reinterpret_cast<LivePreviewCtrl*>(::GetPropW(hwnd, L"M11PreviewPtr"));
        auto old_p = reinterpret_cast<WNDPROC>(::GetPropW(hwnd, L"M11PreviewOldProc"));

        if (msg == WM_NCDESTROY) {
            if (old_p) ::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(old_p));
            ::RemovePropW(hwnd, L"M11PreviewPtr");
            ::RemovePropW(hwnd, L"M11PreviewOldProc");
            return old_p ? ::CallWindowProcW(old_p, hwnd, msg, wp, lp) : 0;
        }
        if (self) {
            if (msg == WM_ERASEBKGND) return 1;
            if (msg == WM_PAINT) {
                self->paint(hwnd);
                return 0;
            }
            if (self->three_pt_mode && self->p_pts3_pct) {
                const int iw = (std::max)(1, static_cast<int>(self->orig_img_rc_.right - self->orig_img_rc_.left));
                const int ih = (std::max)(1, static_cast<int>(self->orig_img_rc_.bottom - self->orig_img_rc_.top));
                if (msg == WM_SETCURSOR) {
                    POINT pt{};
                    ::GetCursorPos(&pt);
                    ::ScreenToClient(hwnd, &pt);
                    if (::PtInRect(&self->orig_img_rc_, pt)) {
                        ::SetCursor(::LoadCursorW(nullptr, IDC_CROSS));
                        return TRUE;
                    }
                } else if (msg == WM_LBUTTONDOWN) {
                    const int mx = static_cast<short>(LOWORD(lp));
                    const int my = static_cast<short>(HIWORD(lp));
                    POINT pt{ mx, my };
                    if (::PtInRect(&self->orig_img_rc_, pt)) {
                        int hit_k = -1;
                        for (int k = 0; k < 3; ++k) {
                            const int px = self->orig_img_rc_.left + static_cast<int>(std::llround(self->p_pts3_pct[k * 2 + 0] / 100.0 * iw));
                            const int py = self->orig_img_rc_.top  + static_cast<int>(std::llround(self->p_pts3_pct[k * 2 + 1] / 100.0 * ih));
                            if (std::abs(mx - px) <= 10 && std::abs(my - py) <= 10) {
                                hit_k = k;
                                break;
                            }
                        }
                        if (hit_k < 0) {
                            hit_k = self->next_pt_idx;
                            self->next_pt_idx = (self->next_pt_idx + 1) % 3;
                        }
                        self->drag_pt_idx = hit_k;
                        self->p_pts3_pct[hit_k * 2 + 0] = (std::clamp)((mx - self->orig_img_rc_.left) * 100.0 / iw, 0.0, 100.0);
                        self->p_pts3_pct[hit_k * 2 + 1] = (std::clamp)((my - self->orig_img_rc_.top) * 100.0 / ih, 0.0, 100.0);
                        ::SetCapture(hwnd);
                        if (self->on_pts3_changed) self->on_pts3_changed();
                        return 0;
                    }
                } else if (msg == WM_MOUSEMOVE && self->drag_pt_idx >= 0) {
                    const int mx = static_cast<short>(LOWORD(lp));
                    const int my = static_cast<short>(HIWORD(lp));
                    self->p_pts3_pct[self->drag_pt_idx * 2 + 0] = (std::clamp)((mx - self->orig_img_rc_.left) * 100.0 / iw, 0.0, 100.0);
                    self->p_pts3_pct[self->drag_pt_idx * 2 + 1] = (std::clamp)((my - self->orig_img_rc_.top) * 100.0 / ih, 0.0, 100.0);
                    if (self->on_pts3_changed) self->on_pts3_changed();
                    return 0;
                } else if (msg == WM_LBUTTONUP && self->drag_pt_idx >= 0) {
                    self->drag_pt_idx = -1;
                    ::ReleaseCapture();
                    return 0;
                }
            }
            if (self->roi_mode && self->p_roi) {
                if (msg == WM_SETCURSOR) {
                    POINT pt{};
                    ::GetCursorPos(&pt);
                    ::ScreenToClient(hwnd, &pt);
                    const int hit = self->hit_test_roi(pt.x, pt.y);
                    LPCWSTR cur = IDC_ARROW;
                    if (hit == 1 || hit == 4) cur = IDC_SIZENWSE;
                    else if (hit == 2 || hit == 3) cur = IDC_SIZENESW;
                    else if (hit == 5) cur = IDC_SIZEALL;
                    else if (::PtInRect(&self->orig_img_rc_, pt)) cur = IDC_CROSS;
                    if (hit != 0 || ::PtInRect(&self->orig_img_rc_, pt)) {
                        ::SetCursor(::LoadCursorW(nullptr, cur));
                        return TRUE;
                    }
                } else if (msg == WM_LBUTTONDOWN) {
                    const int mx = static_cast<short>(LOWORD(lp));
                    const int my = static_cast<short>(HIWORD(lp));
                    const int hit = self->hit_test_roi(mx, my);
                    if (hit != 0) {
                        self->drag_hit_ = hit;
                        self->drag_start_mx_ = mx;
                        self->drag_start_my_ = my;
                        self->drag_start_roi_ = *self->p_roi;
                        ::SetCapture(hwnd);
                        return 0;
                    }
                    POINT pt{ mx, my };
                    if (::PtInRect(&self->orig_img_rc_, pt)) {
                        const int iw = (std::max)(1, static_cast<int>(self->orig_img_rc_.right - self->orig_img_rc_.left));
                        const int ih = (std::max)(1, static_cast<int>(self->orig_img_rc_.bottom - self->orig_img_rc_.top));
                        self->drag_hit_ = 6;
                        self->drag_start_mx_ = mx;
                        self->drag_start_my_ = my;
                        self->drag_start_roi_.x0_pct = (std::clamp)((mx - self->orig_img_rc_.left) * 100.0 / iw, 0.0, 95.0);
                        self->drag_start_roi_.y0_pct = (std::clamp)((my - self->orig_img_rc_.top) * 100.0 / ih, 0.0, 95.0);
                        ::SetCapture(hwnd);
                        return 0;
                    }
                } else if (msg == WM_MOUSEMOVE && self->drag_hit_ != 0) {
                    const int mx = static_cast<short>(LOWORD(lp));
                    const int my = static_cast<short>(HIWORD(lp));
                    const int iw = (std::max)(1, static_cast<int>(self->orig_img_rc_.right - self->orig_img_rc_.left));
                    const int ih = (std::max)(1, static_cast<int>(self->orig_img_rc_.bottom - self->orig_img_rc_.top));
                    const double dx_pct = (mx - self->drag_start_mx_) * 100.0 / iw;
                    const double dy_pct = (my - self->drag_start_my_) * 100.0 / ih;
                    auto& r = *self->p_roi;
                    const auto& s = self->drag_start_roi_;
                    constexpr double kMinPct = 5.0;
                    if (self->drag_hit_ == 6) {
                        const double cx = (std::clamp)((mx - self->orig_img_rc_.left) * 100.0 / iw, 0.0, 100.0);
                        const double cy = (std::clamp)((my - self->orig_img_rc_.top) * 100.0 / ih, 0.0, 100.0);
                        const double x0 = (std::min)(s.x0_pct, cx);
                        const double y0 = (std::min)(s.y0_pct, cy);
                        const double x1 = (std::max)(x0 + kMinPct, (std::max)(s.x0_pct, cx));
                        const double y1 = (std::max)(y0 + kMinPct, (std::max)(s.y0_pct, cy));
                        r.x0_pct = (std::min)(x0, 100.0 - kMinPct);
                        r.y0_pct = (std::min)(y0, 100.0 - kMinPct);
                        r.w_pct = (std::min)(100.0 - r.x0_pct, x1 - r.x0_pct);
                        r.h_pct = (std::min)(100.0 - r.y0_pct, y1 - r.y0_pct);
                    } else if (self->drag_hit_ == 5) {
                        r.x0_pct = (std::clamp)(s.x0_pct + dx_pct, 0.0, 100.0 - s.w_pct);
                        r.y0_pct = (std::clamp)(s.y0_pct + dy_pct, 0.0, 100.0 - s.h_pct);
                        r.w_pct = s.w_pct;
                        r.h_pct = s.h_pct;
                    } else {
                        double x0 = s.x0_pct, y0 = s.y0_pct, x1 = s.x0_pct + s.w_pct, y1 = s.y0_pct + s.h_pct;
                        if (self->drag_hit_ == 1 || self->drag_hit_ == 3) {
                            x0 = (std::clamp)(s.x0_pct + dx_pct, 0.0, x1 - kMinPct);
                        }
                        if (self->drag_hit_ == 2 || self->drag_hit_ == 4) {
                            x1 = (std::clamp)(s.x0_pct + s.w_pct + dx_pct, x0 + kMinPct, 100.0);
                        }
                        if (self->drag_hit_ == 1 || self->drag_hit_ == 2) {
                            y0 = (std::clamp)(s.y0_pct + dy_pct, 0.0, y1 - kMinPct);
                        }
                        if (self->drag_hit_ == 3 || self->drag_hit_ == 4) {
                            y1 = (std::clamp)(s.y0_pct + s.h_pct + dy_pct, y0 + kMinPct, 100.0);
                        }
                        r.x0_pct = x0;
                        r.y0_pct = y0;
                        r.w_pct = x1 - x0;
                        r.h_pct = y1 - y0;
                    }
                    if (self->on_roi_changed) self->on_roi_changed();
                    return 0;
                } else if (msg == WM_LBUTTONUP && self->drag_hit_ != 0) {
                    self->drag_hit_ = 0;
                    ::ReleaseCapture();
                    return 0;
                }
            }
        }
        return old_p ? ::CallWindowProcW(old_p, hwnd, msg, wp, lp)
                     : ::DefWindowProcW(hwnd, msg, wp, lp);
    }
};

class ThreshHistogramCtrl {
public:
    double low_pct = 1.0;
    double high_pct = 99.0;
    bool exclude_inside = false;
    std::function<void(double, double)> on_cursors_changed;

    void attach(HWND dlg, WORD ctrl_id, const mt::StudiableGrid* grid) {
        dlg_ = dlg;
        hwnd_ = ::GetDlgItem(dlg, ctrl_id);
        bins_.assign(64, 0.0);
        z_min_ = 0.0;
        z_max_ = 100.0;

        if (grid && !grid->empty()) {
            double zmin = 1e300, zmax = -1e300;
            int cnt = 0;
            for (double v : grid->z_um) {
                if (std::isfinite(v)) {
                    if (v < zmin) zmin = v;
                    if (v > zmax) zmax = v;
                    ++cnt;
                }
            }
            if (cnt > 0 && zmax > zmin + 1e-12) {
                z_min_ = zmin;
                z_max_ = zmax;
                const double inv = 1.0 / (zmax - zmin);
                double peak = 1.0;
                for (double v : grid->z_um) {
                    if (std::isfinite(v)) {
                        int b = (std::clamp)(static_cast<int>(((v - zmin) * inv) * 63.999), 0, 63);
                        bins_[b] += 1.0;
                        if (bins_[b] > peak) peak = bins_[b];
                    }
                }
                for (double& b : bins_) b /= peak;
            } else if (cnt > 0) {
                bins_[31] = 1.0;
            }
        } else {
            // Synthetic bell distribution when opened standalone
            for (int i = 0; i < 64; ++i) {
                const double u = (i - 31.5) / 12.0;
                bins_[i] = std::exp(-0.5 * u * u);
            }
        }

        if (hwnd_ && ::IsWindow(hwnd_)) {
            ::SetPropW(hwnd_, L"M11HistPtr", this);
            WNDPROC old_p = reinterpret_cast<WNDPROC>(::SetWindowLongPtrW(
                hwnd_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&ThreshHistogramCtrl::wnd_proc)));
            ::SetPropW(hwnd_, L"M11HistOldProc", reinterpret_cast<HANDLE>(old_p));
            ::InvalidateRect(hwnd_, nullptr, FALSE);
        }
    }

    void detach() {
        if (hwnd_ && ::IsWindow(hwnd_)) {
            auto old_p = reinterpret_cast<WNDPROC>(::GetPropW(hwnd_, L"M11HistOldProc"));
            if (old_p) ::SetWindowLongPtrW(hwnd_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(old_p));
            ::RemovePropW(hwnd_, L"M11HistPtr");
            ::RemovePropW(hwnd_, L"M11HistOldProc");
        }
        hwnd_ = nullptr;
        dlg_ = nullptr;
    }

    void set_range(double lo, double hi, bool excl) {
        low_pct = (std::clamp)(lo, 0.0, 99.5);
        high_pct = (std::clamp)(hi, low_pct + 0.5, 100.0);
        exclude_inside = excl;
        if (hwnd_ && ::IsWindow(hwnd_)) {
            ::InvalidateRect(hwnd_, nullptr, FALSE);
        }
    }

private:
    HWND dlg_ = nullptr;
    HWND hwnd_ = nullptr;
    DibSurface dib_;
    std::vector<double> bins_;
    double z_min_ = 0.0, z_max_ = 100.0;
    int drag_which_ = 0; // 0:none, 1:low, 2:high
    RECT plot_rc_{};

    int pct_to_x(double pct) const {
        const int pw = (std::max)(1, static_cast<int>(plot_rc_.right - plot_rc_.left));
        return plot_rc_.left + static_cast<int>(std::llround((std::clamp)(pct, 0.0, 100.0) / 100.0 * pw));
    }

    double x_to_pct(int x) const {
        const int pw = (std::max)(1, static_cast<int>(plot_rc_.right - plot_rc_.left));
        return (std::clamp)(static_cast<double>(x - plot_rc_.left) * 100.0 / static_cast<double>(pw), 0.0, 100.0);
    }

    int hit_cursor(int mx) const {
        const int xl = pct_to_x(low_pct);
        const int xh = pct_to_x(high_pct);
        const int dl = std::abs(mx - xl);
        const int dh = std::abs(mx - xh);
        if (dl <= 7 && dl <= dh) return 1;
        if (dh <= 7) return 2;
        return 0;
    }

    void paint(HWND hwnd) {
        PAINTSTRUCT ps{};
        HDC hdc = ::BeginPaint(hwnd, &ps);
        RECT rc{};
        ::GetClientRect(hwnd, &rc);
        const int cw = rc.right - rc.left;
        const int ch = rc.bottom - rc.top;
        if (cw > 8 && ch > 8 && dib_.ensure(hdc, cw, ch)) {
            dib_.fill_rect(0, 0, cw, ch, DibSurface::rgb(252, 253, 255));
            dib_.draw_rect_outline(0, 0, cw, ch, DibSurface::rgb(196, 205, 218));

            HFONT hfont = reinterpret_cast<HFONT>(::SendMessageW(dlg_, WM_GETFONT, 0, 0));
            if (!hfont) hfont = static_cast<HFONT>(::GetStockObject(DEFAULT_GUI_FONT));
            HGDIOBJ old_f = ::SelectObject(dib_.mem_dc, hfont);
            TEXTMETRICW tm{};
            ::GetTextMetricsW(dib_.mem_dc, &tm);
            const int bot_lbl_h = (std::max)(20, static_cast<int>(tm.tmHeight) + 6);

            plot_rc_ = RECT{ 8, 12, cw - 8, (std::max)(28, ch - bot_lbl_h) };
            const int pw = (std::max)(16, static_cast<int>(plot_rc_.right - plot_rc_.left));
            const int ph = (std::max)(16, static_cast<int>(plot_rc_.bottom - plot_rc_.top));

            // Subtle horizontal gridlines
            for (int k = 1; k <= 3; ++k) {
                const int gy = plot_rc_.top + (ph * k) / 4;
                dib_.fill_rect(plot_rc_.left, gy, pw, 1, DibSurface::rgb(236, 240, 246));
            }

            // 64 histogram bars
            for (int i = 0; i < 64; ++i) {
                const int bx0 = plot_rc_.left + (i * pw) / 64;
                const int bx1 = plot_rc_.left + ((i + 1) * pw) / 64;
                const int bw = (std::max)(1, bx1 - bx0 - 1);
                const int bh = static_cast<int>(std::llround(bins_[i] * (ph - 2)));
                const double bin_pct = (i + 0.5) * (100.0 / 64.0);
                const bool in_band = (bin_pct >= low_pct && bin_pct <= high_pct);
                const bool active = exclude_inside ? !in_band : in_band;
                const std::uint32_t col = active ? DibSurface::rgb(59, 130, 208)
                                                 : DibSurface::rgb(194, 200, 210);
                if (bh > 0) {
                    dib_.fill_rect(bx0, plot_rc_.bottom - bh, bw, bh, col);
                }
            }

            // Translucent red exclusion shading
            const int xl = pct_to_x(low_pct);
            const int xh = pct_to_x(high_pct);
            if (!exclude_inside) {
                if (xl > plot_rc_.left) {
                    dib_.blend_rect(plot_rc_.left, plot_rc_.top, xl - plot_rc_.left, ph, 225, 48, 48, 48);
                }
                if (xh < plot_rc_.right) {
                    dib_.blend_rect(xh, plot_rc_.top, plot_rc_.right - xh, ph, 225, 48, 48, 48);
                }
            } else if (xh > xl) {
                dib_.blend_rect(xl, plot_rc_.top, xh - xl, ph, 225, 48, 48, 48);
            }

            // Axis baseline
            dib_.fill_rect(plot_rc_.left, plot_rc_.bottom, pw, 1, DibSurface::rgb(148, 158, 174));

            // Two draggable red vertical cursors + top grab handles
            const std::uint32_t red = DibSurface::rgb(220, 38, 38);
            const std::uint32_t dark_red = DibSurface::rgb(153, 27, 27);
            dib_.fill_rect(xl - 1, plot_rc_.top - 2, 2, ph + 4, red);
            dib_.fill_rect(xh - 1, plot_rc_.top - 2, 2, ph + 4, red);
            dib_.fill_rect(xl - 5, plot_rc_.top - 8, 10, 8, red);
            dib_.draw_rect_outline(xl - 5, plot_rc_.top - 8, 10, 8, dark_red);
            dib_.fill_rect(xh - 5, plot_rc_.top - 8, 10, 8, red);
            dib_.draw_rect_outline(xh - 5, plot_rc_.top - 8, 10, 8, dark_red);

            ::SetBkMode(dib_.mem_dc, TRANSPARENT);
            ::SetTextColor(dib_.mem_dc, RGB(180, 30, 30));
            wchar_t lbl[64]{};
            std::swprintf(lbl, 64,
                          m11::i18n::IsEnglish() ? L"%.1f%% ~ %.1f%% (Drag Red Cursors)"
                                                 : L"%.1f%% ~ %.1f%% (拖动红线)",
                          low_pct, high_pct);
            RECT tr{ plot_rc_.left + 2, plot_rc_.bottom + 2, plot_rc_.right - 2, ch - 2 };
            ::DrawTextW(dib_.mem_dc, lbl, -1, &tr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            ::SelectObject(dib_.mem_dc, old_f);

            ::BitBlt(hdc, 0, 0, cw, ch, dib_.mem_dc, 0, 0, SRCCOPY);
        }
        ::EndPaint(hwnd, &ps);
    }

    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        auto* self = reinterpret_cast<ThreshHistogramCtrl*>(::GetPropW(hwnd, L"M11HistPtr"));
        auto old_p = reinterpret_cast<WNDPROC>(::GetPropW(hwnd, L"M11HistOldProc"));

        if (msg == WM_NCDESTROY) {
            if (old_p) ::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(old_p));
            ::RemovePropW(hwnd, L"M11HistPtr");
            ::RemovePropW(hwnd, L"M11HistOldProc");
            return old_p ? ::CallWindowProcW(old_p, hwnd, msg, wp, lp) : 0;
        }
        if (self) {
            if (msg == WM_ERASEBKGND) return 1;
            if (msg == WM_PAINT) {
                self->paint(hwnd);
                return 0;
            }
            if (msg == WM_SETCURSOR) {
                POINT pt{};
                ::GetCursorPos(&pt);
                ::ScreenToClient(hwnd, &pt);
                if (self->hit_cursor(pt.x) != 0) {
                    ::SetCursor(::LoadCursorW(nullptr, IDC_SIZEWE));
                    return TRUE;
                }
            } else if (msg == WM_LBUTTONDOWN) {
                const int mx = static_cast<short>(LOWORD(lp));
                int hit = self->hit_cursor(mx);
                if (hit == 0) {
                    const double click_pct = self->x_to_pct(mx);
                    hit = (std::abs(click_pct - self->low_pct) <= std::abs(click_pct - self->high_pct)) ? 1 : 2;
                }
                self->drag_which_ = hit;
                ::SetCapture(hwnd);
                const double pct = self->x_to_pct(mx);
                if (hit == 1) self->low_pct = (std::clamp)(pct, 0.0, self->high_pct - 0.5);
                else self->high_pct = (std::clamp)(pct, self->low_pct + 0.5, 100.0);
                ::InvalidateRect(hwnd, nullptr, FALSE);
                if (self->on_cursors_changed) self->on_cursors_changed(self->low_pct, self->high_pct);
                return 0;
            } else if (msg == WM_MOUSEMOVE && self->drag_which_ != 0) {
                const int mx = static_cast<short>(LOWORD(lp));
                const double pct = self->x_to_pct(mx);
                if (self->drag_which_ == 1) {
                    self->low_pct = (std::clamp)(pct, 0.0, self->high_pct - 0.5);
                } else {
                    self->high_pct = (std::clamp)(pct, self->low_pct + 0.5, 100.0);
                }
                ::InvalidateRect(hwnd, nullptr, FALSE);
                if (self->on_cursors_changed) self->on_cursors_changed(self->low_pct, self->high_pct);
                return 0;
            } else if (msg == WM_LBUTTONUP && self->drag_which_ != 0) {
                self->drag_which_ = 0;
                ::ReleaseCapture();
                return 0;
            }
        }
        return old_p ? ::CallWindowProcW(old_p, hwnd, msg, wp, lp)
                     : ::DefWindowProcW(hwnd, msg, wp, lp);
    }
};

inline double dpi_scale_of(HWND hwnd) noexcept {
    using FnGetDpi = UINT(WINAPI*)(HWND);
    static FnGetDpi fn = []() -> FnGetDpi {
        HMODULE u32 = ::GetModuleHandleW(L"user32.dll");
        return u32 ? reinterpret_cast<FnGetDpi>(::GetProcAddress(u32, "GetDpiForWindow")) : nullptr;
    }();
    if (fn && hwnd && ::IsWindow(hwnd)) {
        const UINT d = fn(hwnd);
        if (d >= 72u && d <= 480u) return static_cast<double>(d) / 96.0;
    }
    HDC hdc = ::GetDC(hwnd);
    double sc = 1.0;
    if (hdc) {
        sc = (std::max)(1.0, static_cast<double>(::GetDeviceCaps(hdc, LOGPIXELSY)) / 96.0);
        ::ReleaseDC(hwnd, hdc);
    }
    return sc;
}

inline bool parse_int_safe(HWND dlg, WORD id, int& out) noexcept {
    std::wstring s = get_dlg_text(dlg, id);
    const wchar_t* p = s.c_str();
    while (*p && std::iswspace(*p)) ++p;
    if (*p == L'\0') return false;
    wchar_t* endp = nullptr;
    long v = std::wcstol(p, &endp, 10);
    if (endp == p) return false;
    while (*endp && std::iswspace(*endp)) ++endp;
    if (*endp != L'\0') return false;
    out = static_cast<int>(v);
    return true;
}

inline bool browse_files_open(
    HWND owner,
    const wchar_t* filter,
    const wchar_t* title,
    bool multiselect,
    std::vector<std::wstring>& out_paths
) {
    out_paths.clear();
    std::vector<wchar_t> buf(32768, L'\0');
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = buf.data();
    ofn.nMaxFile = static_cast<DWORD>(buf.size());
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (multiselect) ofn.Flags |= OFN_ALLOWMULTISELECT;
    if (!::GetOpenFileNameW(&ofn)) return false;

    const wchar_t* p = buf.data();
    std::wstring first(p);
    if (first.empty()) return false;
    p += first.size() + 1;
    if (*p == L'\0') {
        out_paths.push_back(first);
    } else {
        std::wstring dir = first;
        if (dir.back() != L'\\' && dir.back() != L'/') dir.push_back(L'\\');
        while (*p != L'\0') {
            std::wstring fn(p);
            out_paths.push_back(dir + fn);
            p += fn.size() + 1;
        }
    }
    return !out_paths.empty();
}

inline bool browse_file_save(
    HWND owner,
    const wchar_t* filter,
    const wchar_t* def_ext,
    const wchar_t* def_name,
    const wchar_t* title,
    std::wstring& out_path
) {
    out_path.clear();
    wchar_t buf[MAX_PATH]{};
    if (def_name) ::wcsncpy_s(buf, MAX_PATH, def_name, _TRUNCATE);
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrDefExt = def_ext;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = title;
    ofn.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!::GetSaveFileNameW(&ofn)) return false;
    out_path = buf;
    return !out_path.empty();
}

inline bool ensure_file_utf8_bom(const std::wstring& path) {
    if (path.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return false;
    std::string data;
    char buf[4096];
    for (;;) {
        const std::size_t nr = std::fread(buf, 1, sizeof(buf), fp);
        if (nr == 0) break;
        data.append(buf, nr);
    }
    std::fclose(fp);
    if (data.size() >= 3 &&
        static_cast<unsigned char>(data[0]) == 0xEF &&
        static_cast<unsigned char>(data[1]) == 0xBB &&
        static_cast<unsigned char>(data[2]) == 0xBF) {
        return true;
    }
    FILE* out = nullptr;
    if (_wfopen_s(&out, path.c_str(), L"wb") != 0 || !out) return false;
    static constexpr unsigned char kBom[3] = { 0xEF, 0xBB, 0xBF };
    std::fwrite(kBom, 1, 3, out);
    if (!data.empty()) std::fwrite(data.data(), 1, data.size(), out);
    std::fclose(out);
    return true;
}

inline bool zero_ref_display_range(double z_lo, double z_hi, double& out_lo, double& out_hi) noexcept {
    out_lo = z_lo;
    out_hi = z_hi;
    if (!std::isfinite(z_lo) || !std::isfinite(z_hi)) return false;
    const double span_z = z_hi - z_lo;
    if (span_z > 1e-12 && std::abs(z_lo) > 100.0 * span_z) {
        out_lo = 0.0;
        out_hi = span_z;
        return true;
    }
    return false;
}

inline void draw_grid_tile_to_dib(
    DibSurface& dib,
    const mt::StudiableGrid& g,
    int tx, int ty, int tw, int th,
    const wchar_t* caption,
    const wchar_t* unit_lbl,
    HFONT hfont,
    double dpi_scale,
    int palette_idx,
    RECT* out_img_rc,
    bool use_custom_zbounds,
    double custom_zmin,
    double custom_zmax
) {
    dib.fill_rect(tx, ty, tw, th, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(tx, ty, tw, th, DibSurface::rgb(205, 214, 226));

    const int hdr_h = static_cast<int>(std::llround(20.0 * dpi_scale));
    const int bar_w = static_cast<int>(std::llround(10.0 * dpi_scale));
    const int right_lbl_w = static_cast<int>(std::llround(50.0 * dpi_scale));
    const int pad = static_cast<int>(std::llround(6.0 * dpi_scale));
    const int plot_x = tx + pad;
    const int plot_y = ty + hdr_h;
    const int plot_w = (std::max)(20, tw - pad * 2 - bar_w - right_lbl_w - 4);
    const int plot_h = (std::max)(20, th - hdr_h - pad);

    int img_x = plot_x;
    int img_y = plot_y;
    int img_w = plot_w;
    int img_h = plot_h;
    const bool is_1d_prof = (!g.empty() && g.ny <= 1 && g.nx >= 2 && plot_h >= 24);
    if (!g.empty() && g.nx > 0 && g.ny > 0 && !is_1d_prof) {
        const double phys_w = (std::max)(1e-9, static_cast<double>(g.nx) * (g.dx_um > 1e-12 ? g.dx_um : 1.0));
        const double phys_h = (std::max)(1e-9, static_cast<double>(g.ny) * (g.dy_um > 1e-12 ? g.dy_um : 1.0));
        const double asp = phys_w / phys_h;
        const double box_asp = static_cast<double>(plot_w) / static_cast<double>(plot_h);
        if (asp >= box_asp) {
            img_w = plot_w;
            img_h = (std::max)(12, static_cast<int>(std::llround(static_cast<double>(plot_w) / asp)));
        } else {
            img_h = plot_h;
            img_w = (std::max)(12, static_cast<int>(std::llround(static_cast<double>(plot_h) * asp)));
        }
        img_w = (std::min)(img_w, plot_w);
        img_h = (std::min)(img_h, plot_h);
        img_x = plot_x + (plot_w - img_w) / 2;
        img_y = plot_y + (plot_h - img_h) / 2;
    }

    if (out_img_rc) {
        *out_img_rc = RECT{ img_x, img_y, img_x + img_w, img_y + img_h };
    }

    double zmin = 1e300, zmax = -1e300;
    int valid = 0;
    if (use_custom_zbounds && std::isfinite(custom_zmin) && std::isfinite(custom_zmax)) {
        zmin = custom_zmin;
        zmax = custom_zmax;
        if (zmax < zmin) std::swap(zmin, zmax);
        valid = 1;
    } else {
        for (double v : g.z_um) {
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
                ++valid;
            }
        }
        if (valid == 0) {
            zmin = 0.0;
            zmax = 0.0;
        }
    }
    const double span = zmax - zmin;

    std::uint32_t lut[256]{};
    for (int i = 0; i < 256; ++i) {
        std::uint8_t r = 0, gg = 0, b = 0;
        const double t_u = static_cast<double>(i) / 255.0;
        if (palette_idx >= 4) {
            m11::lut::eval_palette_lut_01(palette_idx, t_u, r, gg, b);
        } else {
            m11::colormap_rgb(t_u, palette_idx, false, r, gg, b);
        }
        lut[i] = DibSurface::rgb(r, gg, b);
    }

    if (!g.empty() && g.nx > 0 && g.ny > 0) {
        const double inv_span = (span > 1e-12) ? (255.0 / span) : 0.0;
        if (g.ny <= 1 && g.nx >= 2 && plot_h >= 24) {
            // 1D profile: top 76% line plot + bottom 24% pseudocolor ribbon
            const int strip_h = (std::clamp)(plot_h / 5, 8, 24);
            const int strip_y = plot_y + plot_h - strip_h;
            const int curve_h = (std::max)(12, strip_y - plot_y - 3);
            dib.fill_rect(plot_x, plot_y, plot_w, curve_h, DibSurface::rgb(252, 253, 255));
            dib.fill_rect(plot_x, plot_y + curve_h / 2, plot_w, 1, DibSurface::rgb(226, 232, 240));

            for (int py = 0; py < strip_h; ++py) {
                std::uint32_t* row = dib.bits + static_cast<std::size_t>(strip_y + py) * dib.w + plot_x;
                for (int px = 0; px < plot_w; ++px) {
                    const int gx = (std::min)(g.nx - 1, (px * g.nx) / plot_w);
                    const double z = g.z_um[static_cast<std::size_t>(gx)];
                    if (!std::isfinite(z)) {
                        const bool hatch = (((plot_x + px) + (strip_y + py)) % 6) == 0;
                        row[px] = hatch ? DibSurface::rgb(150, 158, 170) : DibSurface::rgb(228, 232, 238);
                    } else if (inv_span == 0.0) {
                        row[px] = lut[128];
                    } else {
                        const int idx = (std::clamp)(static_cast<int>((z - zmin) * inv_span + 0.5), 0, 255);
                        row[px] = lut[idx];
                    }
                }
            }
            dib.draw_rect_outline(plot_x, strip_y, plot_w, strip_h, DibSurface::rgb(192, 200, 212));

            m11::coloc::detail::ensure_gdiplus_started();
            Gdiplus::Graphics gr(dib.mem_dc);
            gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            Gdiplus::Pen pen(Gdiplus::Color(255, 29, 78, 216), static_cast<Gdiplus::REAL>(1.6 * dpi_scale));
            std::vector<Gdiplus::PointF> seg;
            seg.reserve(static_cast<std::size_t>(g.nx));
            const double den_x = static_cast<double>(g.nx - 1);
            for (int gx = 0; gx < g.nx; ++gx) {
                const double z = g.z_um[static_cast<std::size_t>(gx)];
                if (!std::isfinite(z)) {
                    if (seg.size() >= 2) gr.DrawLines(&pen, seg.data(), static_cast<INT>(seg.size()));
                    seg.clear();
                    continue;
                }
                const double norm = (span > 1e-12) ? ((z - zmin) / span) : 0.5;
                const Gdiplus::REAL px = static_cast<Gdiplus::REAL>(plot_x + (gx / den_x) * (plot_w - 1));
                const Gdiplus::REAL py = static_cast<Gdiplus::REAL>(plot_y + curve_h - 3 - norm * (curve_h - 6));
                seg.emplace_back(px, py);
            }
            if (seg.size() >= 2) gr.DrawLines(&pen, seg.data(), static_cast<INT>(seg.size()));
        } else {
            if (img_x != plot_x || img_y != plot_y || img_w != plot_w || img_h != plot_h) {
                dib.fill_rect(plot_x, plot_y, plot_w, plot_h, DibSurface::rgb(233, 238, 246));
            }
            std::vector<int> gx_map(static_cast<std::size_t>(img_w));
            for (int px = 0; px < img_w; ++px) {
                gx_map[static_cast<std::size_t>(px)] = (g.nx <= 1) ? 0 : (std::min)(g.nx - 1, (px * g.nx) / img_w);
            }
            for (int py = 0; py < img_h; ++py) {
                const int gy = (g.ny <= 1) ? 0 : (std::min)(g.ny - 1, (py * g.ny) / img_h);
                const double* zrow = g.z_um.data() + static_cast<std::size_t>(gy) * g.nx;
                std::uint32_t* row = dib.bits + static_cast<std::size_t>(img_y + py) * dib.w + img_x;
                for (int px = 0; px < img_w; ++px) {
                    const double z = zrow[gx_map[static_cast<std::size_t>(px)]];
                    if (!std::isfinite(z)) {
                        const bool hatch = (((img_x + px) + (img_y + py)) % 6) == 0;
                        row[px] = hatch ? DibSurface::rgb(150, 158, 170)
                                        : DibSurface::rgb(228, 232, 238);
                    } else if (inv_span == 0.0) {
                        row[px] = lut[128];
                    } else {
                        const int idx = (std::clamp)(static_cast<int>((z - zmin) * inv_span + 0.5), 0, 255);
                        row[px] = lut[idx];
                    }
                }
            }
        }
    } else {
        dib.fill_rect(plot_x, plot_y, plot_w, plot_h, DibSurface::rgb(241, 245, 249));
    }
    dib.draw_rect_outline(img_x, img_y, img_w, img_h, DibSurface::rgb(175, 184, 196));

    const int bx = plot_x + plot_w + static_cast<int>(std::llround(4.0 * dpi_scale));
    for (int py = 0; py < plot_h; ++py) {
        const int idx = (std::clamp)(static_cast<int>(
            (1.0 - static_cast<double>(py) / static_cast<double>((std::max)(1, plot_h - 1))) * 255.0 + 0.5), 0, 255);
        dib.fill_rect(bx, plot_y + py, bar_w, 1, lut[idx]);
    }
    dib.draw_rect_outline(bx, plot_y, bar_w, plot_h, DibSurface::rgb(160, 168, 178));

    HGDIOBJ old_f = ::SelectObject(dib.mem_dc, hfont);
    ::SetBkMode(dib.mem_dc, TRANSPARENT);
    ::SetTextColor(dib.mem_dc, RGB(28, 42, 62));
    RECT tr_cap{ tx + pad, ty + 2, tx + tw - pad, ty + hdr_h };
    ::DrawTextW(dib.mem_dc, caption ? caption : L"", -1, &tr_cap, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    ::SetTextColor(dib.mem_dc, RGB(70, 82, 98));
    HFONT small_f = nullptr;
    LOGFONTW lf{};
    if (::GetObjectW(hfont, sizeof(lf), &lf) > 0 && lf.lfHeight != 0) {
        const int sign = (lf.lfHeight < 0) ? -1 : 1;
        const int mag = (std::max)(9, (std::abs(static_cast<int>(lf.lfHeight)) * 78) / 100);
        lf.lfHeight = sign * mag;
        small_f = ::CreateFontIndirectW(&lf);
    }
    if (small_f) ::SelectObject(dib.mem_dc, small_f);
    double disp_zmin = zmin, disp_zmax = zmax;
    zero_ref_display_range(zmin, zmax, disp_zmin, disp_zmax);
    wchar_t bmax[32]{}, bmin[32]{};
    std::swprintf(bmax, 32, (std::abs(disp_zmax) >= 100.0) ? L"%.0f" : L"%.1f", disp_zmax);
    std::swprintf(bmin, 32, (std::abs(disp_zmin) >= 100.0) ? L"%.0f" : L"%.1f", disp_zmin);
    const int lbl_x = bx + bar_w + 3;
    const int lbl_r = tx + tw - 5;
    RECT tr_max{ lbl_x, plot_y - 1, lbl_r, plot_y + hdr_h };
    RECT tr_min{ lbl_x, plot_y + plot_h - hdr_h, lbl_r, plot_y + plot_h + 1 };
    ::DrawTextW(dib.mem_dc, bmax, -1, &tr_max, DT_LEFT | DT_TOP | DT_SINGLELINE);
    ::DrawTextW(dib.mem_dc, bmin, -1, &tr_min, DT_LEFT | DT_BOTTOM | DT_SINGLELINE);
    if (unit_lbl && unit_lbl[0] != L'\0') {
        RECT tr_u{ lbl_x, plot_y + plot_h / 2 - 8, lbl_r, plot_y + plot_h / 2 + 8 };
        ::DrawTextW(dib.mem_dc, unit_lbl, -1, &tr_u, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    ::SelectObject(dib.mem_dc, old_f);
    if (small_f) ::DeleteObject(small_f);
}

class OwnerCanvasCtrl {
public:
    LPCWSTR hover_cursor = IDC_ARROW;
    bool track_hover = false;
    std::function<void(DibSurface&, int cw, int ch, HFONT hfont, double dpi_scale)> on_paint;
    std::function<void(int mx, int my, int cw, int ch, UINT msg)> on_mouse;
    std::function<void(int mx, int my, int cw, int ch)> on_dblclick;

    void attach(HWND dlg, WORD ctrl_id) {
        dlg_ = dlg;
        hwnd_ = ::GetDlgItem(dlg, ctrl_id);
        m11::coloc::detail::ensure_gdiplus_started();
        if (hwnd_ && ::IsWindow(hwnd_)) {
            ::SetPropW(hwnd_, L"M11OCPtr", this);
            WNDPROC old_p = reinterpret_cast<WNDPROC>(::SetWindowLongPtrW(
                hwnd_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&OwnerCanvasCtrl::wnd_proc)));
            ::SetPropW(hwnd_, L"M11OCOldProc", reinterpret_cast<HANDLE>(old_p));
            ::InvalidateRect(hwnd_, nullptr, FALSE);
        }
    }

    void detach() {
        if (hwnd_ && ::IsWindow(hwnd_)) {
            auto old_p = reinterpret_cast<WNDPROC>(::GetPropW(hwnd_, L"M11OCOldProc"));
            if (old_p) ::SetWindowLongPtrW(hwnd_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(old_p));
            ::RemovePropW(hwnd_, L"M11OCPtr");
            ::RemovePropW(hwnd_, L"M11OCOldProc");
        }
        hwnd_ = nullptr;
        dlg_ = nullptr;
    }

    void invalidate() {
        if (hwnd_ && ::IsWindow(hwnd_)) {
            ::InvalidateRect(hwnd_, nullptr, FALSE);
        }
    }

private:
    HWND dlg_ = nullptr;
    HWND hwnd_ = nullptr;
    DibSurface dib_;
    bool dragging_ = false;
    ULONGLONG last_click_ms_ = 0;
    int last_click_x_ = -9999;
    int last_click_y_ = -9999;

    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        auto* self = reinterpret_cast<OwnerCanvasCtrl*>(::GetPropW(hwnd, L"M11OCPtr"));
        auto old_p = reinterpret_cast<WNDPROC>(::GetPropW(hwnd, L"M11OCOldProc"));
        if (msg == WM_NCDESTROY) {
            if (old_p) ::SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(old_p));
            ::RemovePropW(hwnd, L"M11OCPtr");
            ::RemovePropW(hwnd, L"M11OCOldProc");
            return old_p ? ::CallWindowProcW(old_p, hwnd, msg, wp, lp) : 0;
        }
        if (self) {
            if (msg == WM_ERASEBKGND) return 1;
            if (msg == WM_PAINT) {
                PAINTSTRUCT ps{};
                HDC hdc = ::BeginPaint(hwnd, &ps);
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                const int cw = rc.right - rc.left;
                const int ch = rc.bottom - rc.top;
                if (cw > 4 && ch > 4 && self->dib_.ensure(hdc, cw, ch)) {
                    self->dib_.fill_rect(0, 0, cw, ch, DibSurface::rgb(245, 247, 251));
                    self->dib_.draw_rect_outline(0, 0, cw, ch, DibSurface::rgb(196, 206, 220));
                    HFONT hf = reinterpret_cast<HFONT>(::SendMessageW(self->dlg_, WM_GETFONT, 0, 0));
                    if (!hf) hf = static_cast<HFONT>(::GetStockObject(DEFAULT_GUI_FONT));
                    if (self->on_paint) {
                        self->on_paint(self->dib_, cw, ch, hf, dpi_scale_of(hwnd));
                    }
                    ::BitBlt(hdc, 0, 0, cw, ch, self->dib_.mem_dc, 0, 0, SRCCOPY);
                }
                ::EndPaint(hwnd, &ps);
                return 0;
            }
            if (msg == WM_SETCURSOR && self->hover_cursor &&
                (self->track_hover || self->hover_cursor != IDC_ARROW)) {
                ::SetCursor(::LoadCursorW(nullptr, self->hover_cursor));
                return TRUE;
            }
            if (msg == WM_MOUSELEAVE && self->track_hover && self->on_mouse) {
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                self->on_mouse(-1, -1, rc.right - rc.left, rc.bottom - rc.top, WM_MOUSELEAVE);
                return 0;
            }
            if (msg == WM_LBUTTONDBLCLK && self->on_dblclick) {
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                self->on_dblclick(static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp)),
                                  rc.right - rc.left, rc.bottom - rc.top);
                return 0;
            }
            if ((self->on_mouse || self->on_dblclick) &&
                (msg == WM_LBUTTONDOWN || (msg == WM_MOUSEMOVE && (self->dragging_ || self->track_hover)) || msg == WM_LBUTTONUP)) {
                RECT rc{};
                ::GetClientRect(hwnd, &rc);
                const int cw = rc.right - rc.left;
                const int ch = rc.bottom - rc.top;
                const int mx = static_cast<short>(LOWORD(lp));
                const int my = static_cast<short>(HIWORD(lp));
                if (msg == WM_MOUSEMOVE && self->track_hover && !self->dragging_) {
                    TRACKMOUSEEVENT tme{};
                    tme.cbSize = sizeof(tme);
                    tme.dwFlags = TME_LEAVE;
                    tme.hwndTrack = hwnd;
                    ::TrackMouseEvent(&tme);
                }
                if (msg == WM_LBUTTONDOWN) {
                    const ULONGLONG now = ::GetTickCount64();
                    const bool is_dbl = self->on_dblclick &&
                                        (now - self->last_click_ms_ <= ::GetDoubleClickTime()) &&
                                        (std::abs(mx - self->last_click_x_) <= 6) &&
                                        (std::abs(my - self->last_click_y_) <= 6);
                    self->last_click_ms_ = now;
                    self->last_click_x_ = mx;
                    self->last_click_y_ = my;
                    if (is_dbl) {
                        self->dragging_ = false;
                        self->last_click_ms_ = 0;
                        self->on_dblclick(mx, my, cw, ch);
                        return 0;
                    }
                    self->dragging_ = true;
                    ::SetCapture(hwnd);
                } else if (msg == WM_LBUTTONUP) {
                    self->dragging_ = false;
                    ::ReleaseCapture();
                }
                if (self->on_mouse) {
                    self->on_mouse(mx, my, cw, ch, msg);
                }
                return 0;
            }
        }
        return old_p ? ::CallWindowProcW(old_p, hwnd, msg, wp, lp)
                     : ::DefWindowProcW(hwnd, msg, wp, lp);
    }
};

inline void draw_particle_preview_to_dib(
    DibSurface& dib,
    const mt::StudiableGrid* grid,
    const mt::ParticleStudy& ps,
    int cw, int ch, HFONT hf, double dpi
) {
    dib.fill_rect(4, 4, cw - 8, ch - 8, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(4, 4, cw - 8, ch - 8, DibSurface::rgb(205, 214, 226));

    const bool en_ui = m11::i18n::IsEnglish();
    if (!grid || grid->empty()) {
        HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
        ::SetBkMode(dib.mem_dc, TRANSPARENT);
        ::SetTextColor(dib.mem_dc, RGB(96, 110, 128));
        RECT tr{ 16, 16, cw - 16, ch - 16 };
        ::DrawTextW(dib.mem_dc,
                    en_ui ? L"No active surface grid\n(Parameters will apply to Particle / Pore analysis)"
                          : L"当前无活动表面预览网格\n(确定参数后将应用到颗粒 / 孔洞检测分析)",
                    -1, &tr, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
        ::SelectObject(dib.mem_dc, of);
        return;
    }

    const int pad = static_cast<int>(std::llround(8.0 * dpi));
    const int hdr_h = static_cast<int>(std::llround(20.0 * dpi));
    const int up_h = ((ch - pad * 3) * 58) / 100;
    const int lo_y = pad * 2 + up_h;
    const int lo_h = (std::max)(40, ch - lo_y - pad);

    // 1. Upper half: Watershed label_map + centroid IDs
    const int map_x = pad + 4;
    const int map_y = pad + hdr_h;
    const int map_w = (std::max)(24, cw - (pad + 4) * 2);
    const int map_h = (std::max)(24, up_h - hdr_h - 4);
    dib.fill_rect(pad, pad, cw - pad * 2, up_h, DibSurface::rgb(248, 250, 252));
    dib.draw_rect_outline(pad, pad, cw - pad * 2, up_h, DibSurface::rgb(212, 220, 232));

    static constexpr std::uint32_t kPal[16] = {
        DibSurface::rgb(59, 130, 246),  DibSurface::rgb(16, 185, 129),
        DibSurface::rgb(245, 158, 11),  DibSurface::rgb(239, 68, 68),
        DibSurface::rgb(168, 85, 247),  DibSurface::rgb(6, 182, 212),
        DibSurface::rgb(236, 72, 153),  DibSurface::rgb(132, 204, 22),
        DibSurface::rgb(249, 115, 22),  DibSurface::rgb(99, 102, 241),
        DibSurface::rgb(20, 184, 166),  DibSurface::rgb(234, 179, 8),
        DibSurface::rgb(14, 165, 233),  DibSurface::rgb(244, 63, 94),
        DibSurface::rgb(34, 197, 94),   DibSurface::rgb(139, 92, 246)
    };

    const int mnx = ps.mask_nx, mny = ps.mask_ny;
    if (mnx > 0 && mny > 0 && ps.label_map.size() >= static_cast<std::size_t>(mnx) * mny) {
        std::vector<int> gx_map(static_cast<std::size_t>(map_w));
        for (int x = 0; x < map_w; ++x) gx_map[static_cast<std::size_t>(x)] = (std::min)(mnx - 1, (x * mnx) / map_w);
        for (int y = 0; y < map_h; ++y) {
            const int gy = (std::min)(mny - 1, (y * mny) / map_h);
            const int* lrow = ps.label_map.data() + static_cast<std::size_t>(gy) * mnx;
            std::uint32_t* row = dib.bits + static_cast<std::size_t>(map_y + y) * dib.w + map_x;
            for (int x = 0; x < map_w; ++x) {
                const int gx = gx_map[static_cast<std::size_t>(x)];
                const int lbl = lrow[gx];
                if (lbl <= 0) {
                    row[x] = DibSurface::rgb(30, 41, 59);
                } else {
                    const bool border = (gx > 0 && lrow[gx - 1] != lbl) || (gy > 0 && ps.label_map[static_cast<std::size_t>(gy - 1) * mnx + gx] != lbl);
                    row[x] = border ? DibSurface::rgb(15, 23, 42) : kPal[static_cast<std::size_t>(lbl - 1) & 15u];
                }
            }
        }
    } else {
        dib.fill_rect(map_x, map_y, map_w, map_h, DibSurface::rgb(30, 41, 59));
    }
    dib.draw_rect_outline(map_x, map_y, map_w, map_h, DibSurface::rgb(148, 163, 184));

    m11::coloc::detail::ensure_gdiplus_started();
    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::StringFormat sf_ctr;
    sf_ctr.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_ctr.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_ctr.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

    const double span_x = (std::max)(1e-9, grid->nx * (std::max)(grid->dx_um, 1e-9));
    const double span_y = (std::max)(1e-9, grid->ny * (std::max)(grid->dy_um, 1e-9));
    Gdiplus::Font id_font(L"Microsoft YaHei UI", 7.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush br_pill(Gdiplus::Color(190, 15, 23, 42));
    Gdiplus::SolidBrush br_white(Gdiplus::Color(255, 255, 255, 255));
    const std::size_t max_lbls = (std::min)(ps.grains.size(), static_cast<std::size_t>(20));
    for (std::size_t i = 0; i < max_lbls; ++i) {
        const auto& pg = ps.grains[i];
        if (!std::isfinite(pg.cx_um) || !std::isfinite(pg.cy_um)) continue;
        const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(map_x + (std::clamp)(pg.cx_um / span_x, 0.02, 0.98) * map_w);
        const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(map_y + (std::clamp)(pg.cy_um / span_y, 0.04, 0.96) * map_h);
        wchar_t ibuf[16]{};
        std::swprintf(ibuf, 16, L"%d", pg.id);
        Gdiplus::RectF pr(cx - 9.0f * static_cast<Gdiplus::REAL>(dpi),
                          cy - 6.5f * static_cast<Gdiplus::REAL>(dpi),
                          18.0f * static_cast<Gdiplus::REAL>(dpi),
                          13.0f * static_cast<Gdiplus::REAL>(dpi));
        gr.FillRectangle(&br_pill, pr);
        gr.DrawString(ibuf, -1, &id_font, pr, &sf_ctr, &br_white);
    }

    HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
    ::SetBkMode(dib.mem_dc, TRANSPARENT);
    ::SetTextColor(dib.mem_dc, RGB(28, 42, 62));
    wchar_t uhdr[128]{};
    if (en_ui) {
        std::swprintf(uhdr, 128, L"Watershed %s Map (N=%d | Coverage %.2f%%)",
                      ps.pore_mode ? L"Pores" : L"Grains", ps.count, ps.coverage_pct);
    } else {
        std::swprintf(uhdr, 128, L"分水岭%s分割彩图 (N=%d | 覆盖率 %.2f%%)",
                      ps.pore_mode ? L"孔隙" : L"晶粒", ps.count, ps.coverage_pct);
    }
    RECT tr_uh{ pad + 4, pad + 2, cw - pad - 4, map_y };
    ::DrawTextW(dib.mem_dc, uhdr, -1, &tr_uh, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

    // 2. Lower half: Equivalent Circular Diameter Deq Histogram
    dib.fill_rect(pad, lo_y, cw - pad * 2, lo_h, DibSurface::rgb(252, 253, 255));
    dib.draw_rect_outline(pad, lo_y, cw - pad * 2, lo_h, DibSurface::rgb(212, 220, 232));
    RECT tr_lh{ pad + 4, lo_y + 2, cw - pad - 4, lo_y + hdr_h };
    ::DrawTextW(dib.mem_dc,
                en_ui ? L"Equivalent Diameter Deq (µm) Histogram" : L"等效圆直径 Deq (µm) 分布直方图",
                -1, &tr_lh,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    ::SelectObject(dib.mem_dc, of);

    const int hx = pad + static_cast<int>(std::llround(18.0 * dpi));
    const int hy = lo_y + hdr_h + 4;
    const int hw = (std::max)(24, cw - pad * 2 - static_cast<int>(std::llround(28.0 * dpi)));
    const int hh = (std::max)(18, lo_h - hdr_h - static_cast<int>(std::llround(22.0 * dpi)));

    const int nbins = static_cast<int>(ps.diam_hist_counts.size());
    int max_cnt = 0;
    for (int c : ps.diam_hist_counts) if (c > max_cnt) max_cnt = c;

    if (nbins <= 0 || max_cnt <= 0) {
        HGDIOBJ of2 = ::SelectObject(dib.mem_dc, hf);
        ::SetTextColor(dib.mem_dc, RGB(100, 116, 139));
        RECT tr_empty{ hx, hy, hx + hw, hy + hh };
        ::DrawTextW(dib.mem_dc,
                    en_ui ? L"(No valid particles under current threshold & area filter)"
                          : L"(当前阈值与面积过滤条件下无有效颗粒)",
                    -1, &tr_empty,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        ::SelectObject(dib.mem_dc, of2);
        return;
    }

    dib.fill_rect(hx, hy + hh, hw, 1, DibSurface::rgb(148, 163, 184));
    Gdiplus::Font hfont_s(L"Microsoft YaHei UI", 7.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::SolidBrush br_lbl(Gdiplus::Color(255, 51, 65, 85));
    const Gdiplus::REAL dpi_f = static_cast<Gdiplus::REAL>(dpi);
    for (int i = 0; i < nbins; ++i) {
        const int bx0 = hx + (i * hw) / nbins + 3;
        const int bx1 = hx + ((i + 1) * hw) / nbins - 3;
        const int bw = (std::max)(4, bx1 - bx0);
        const int cnt = ps.diam_hist_counts[static_cast<std::size_t>(i)];
        const int bh = (cnt > 0) ? (std::max)(3, (cnt * (hh - 14)) / max_cnt) : 0;
        if (bh > 0) {
            dib.fill_rect(bx0, hy + hh - bh, bw, bh, DibSurface::rgb(37, 99, 235));
            dib.draw_rect_outline(bx0, hy + hh - bh, bw, bh, DibSurface::rgb(29, 78, 216));
            wchar_t cbuf[16]{};
            std::swprintf(cbuf, 16, L"%d", cnt);
            gr.DrawString(cbuf, -1, &hfont_s,
                          Gdiplus::RectF(static_cast<Gdiplus::REAL>(bx0 - 4),
                                         static_cast<Gdiplus::REAL>(hy + hh - bh - 14.0f * dpi_f),
                                         static_cast<Gdiplus::REAL>(bw + 8), 14.0f * dpi_f),
                          &sf_ctr, &br_lbl);
        }
        if (i < static_cast<int>(ps.diam_hist_centers.size())) {
            wchar_t dbuf[16]{};
            std::swprintf(dbuf, 16, L"%.1f", ps.diam_hist_centers[static_cast<std::size_t>(i)]);
            gr.DrawString(dbuf, -1, &hfont_s,
                          Gdiplus::RectF(static_cast<Gdiplus::REAL>(bx0 - 4),
                                         static_cast<Gdiplus::REAL>(hy + hh + 2),
                                         static_cast<Gdiplus::REAL>(bw + 8), 15.0f * dpi_f),
                          &sf_ctr, &br_lbl);
        }
    }
}

} // namespace dlg_detail

// ============================================================================
// 1. 表面校平设置对话框 (IDD_OP_LEVELLING = 277, GAP-01 Upgraded)
// ============================================================================
inline bool ShowLevelingDlg(CWnd* pParent, LevelDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_MODE     = 101,
        IDC_RAD_LSPL     = 102,
        IDC_RAD_LSLI     = 103,
        IDC_RAD_POLY2    = 104,
        IDC_RAD_POLY3    = 105,
        IDC_RAD_MEAN     = 106,
        IDC_RAD_MZPL     = 107,
        IDC_RAD_3PT      = 108,
        IDC_RAD_TLSPL    = 109,
        IDC_CHK_SUB_MEAN = 110,
        IDC_LBL_ROI      = 111,
        IDC_CMB_ROI      = 112,
        IDC_LBL_RX0      = 113,
        IDC_EDT_RX0      = 114,
        IDC_LBL_RY0      = 115,
        IDC_EDT_RY0      = 116,
        IDC_LBL_RX1      = 117,
        IDC_EDT_RX1      = 118,
        IDC_LBL_RY1      = 119,
        IDC_EDT_RY1      = 120,
        IDC_LBL_PRE      = 121,
        IDC_PRE_LSPL     = 122,
        IDC_PRE_MZPL     = 123,
        IDC_PRE_EXCL     = 124
    };

    struct State {
        LevelDlgParams* p;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
        RoiDlgParams roi_box;
        bool syncing = false;
    } st{ &p, pPreviewGrid };

    struct Helper {
        static int rad_to_mode(HWND dlg) {
            if (::IsDlgButtonChecked(dlg, IDC_RAD_LSLI) == BST_CHECKED) return 1;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_POLY2) == BST_CHECKED) return 2;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_POLY3) == BST_CHECKED) return 3;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_MEAN) == BST_CHECKED) return 4;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_MZPL) == BST_CHECKED) return 5;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_3PT) == BST_CHECKED) return 6;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_TLSPL) == BST_CHECKED) return 7;
            return 0;
        }
        static void read_roi_edits(HWND dlg, LevelDlgParams& lp) {
            double x0 = lp.roi_x0_pct, y0 = lp.roi_y0_pct, x1 = lp.roi_x1_pct, y1 = lp.roi_y1_pct;
            dlg_detail::parse_double(dlg, IDC_EDT_RX0, x0);
            dlg_detail::parse_double(dlg, IDC_EDT_RY0, y0);
            dlg_detail::parse_double(dlg, IDC_EDT_RX1, x1);
            dlg_detail::parse_double(dlg, IDC_EDT_RY1, y1);
            x0 = std::clamp(x0, 0.0, 95.0);
            y0 = std::clamp(y0, 0.0, 95.0);
            x1 = std::clamp(x1, x0 + 5.0, 100.0);
            y1 = std::clamp(y1, y0 + 5.0, 100.0);
            lp.roi_x0_pct = x0;
            lp.roi_y0_pct = y0;
            lp.roi_x1_pct = x1;
            lp.roi_y1_pct = y1;
        }
        static void sync_roi_to_box(HWND dlg, State* s) {
            const int rm = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_ROI, CB_GETCURSEL, 0, 0));
            s->p->roi_mode = std::clamp(rm, 0, 2);
            const int m = rad_to_mode(dlg);
            const bool allow_roi = (m == 0 || m == 5 || m == 7);
            const bool show_roi = allow_roi && (s->p->roi_mode != 0);
            s->roi_box.x0_pct = s->p->roi_x0_pct;
            s->roi_box.y0_pct = s->p->roi_y0_pct;
            s->roi_box.w_pct = (std::max)(5.0, s->p->roi_x1_pct - s->p->roi_x0_pct);
            s->roi_box.h_pct = (std::max)(5.0, s->p->roi_y1_pct - s->p->roi_y0_pct);
            s->preview.roi_mode = show_roi;
            s->preview.roi_style = (s->p->roi_mode == 1) ? 1 : 2;
            s->preview.three_pt_mode = (m == 6);
            s->preview.p_pts3_pct = s->p->pts3_pct;
            const BOOL en = show_roi ? TRUE : FALSE;
            ::EnableWindow(::GetDlgItem(dlg, IDC_CMB_ROI), allow_roi ? TRUE : FALSE);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_RX0), en);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_RY0), en);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_RX1), en);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_RY1), en);
        }
        static void write_roi_edits(HWND dlg, State* s) {
            s->syncing = true;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_RX0, s->p->roi_x0_pct, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_RY0, s->p->roi_y0_pct, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_RX1, s->p->roi_x1_pct, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_RY1, s->p->roi_y1_pct, 1);
            s->syncing = false;
        }
        static std::vector<mt::OpRecord> build_ops(HWND dlg, State* s) {
            const int chosen = rad_to_mode(dlg);
            const bool sub_mean = (::IsDlgButtonChecked(dlg, IDC_CHK_SUB_MEAN) == BST_CHECKED);
            std::vector<mt::OpRecord> ops;
            mt::OpRecord op;
            op.label = L"Level preview";
            if (chosen == 0 || chosen == 5 || chosen == 7) {
                op.op_id = (chosen == 7) ? "level_tlspl" : ((chosen == 5) ? "level_mzpl" : "level_plane");
                op.p1 = (chosen == 7) ? 3.0 : ((chosen == 5) ? 1.0 : 0.0);
                op.p2 = static_cast<double>(s->p->roi_mode);
                op.flag1 = !sub_mean;
                op.aux_z_um = {
                    s->p->roi_x0_pct, s->p->roi_y0_pct,
                    s->p->roi_x1_pct, s->p->roi_y1_pct,
                    s->p->pts3_pct[0], s->p->pts3_pct[1], s->p->pts3_pct[2],
                    s->p->pts3_pct[3], s->p->pts3_pct[4], s->p->pts3_pct[5]
                };
                ops.push_back(std::move(op));
            } else if (chosen == 6) {
                op.op_id = "level_3pt";
                op.p1 = 2.0;
                op.p2 = 0.0;
                op.flag1 = !sub_mean;
                op.aux_z_um.assign(s->p->pts3_pct, s->p->pts3_pct + 6);
                ops.push_back(std::move(op));
            } else {
                static constexpr const char* kIds[5] = {
                    "level_plane", "level_row", "form_poly2", "form_poly3", "level_mean"
                };
                op.op_id = kIds[chosen];
                ops.push_back(std::move(op));
                if (chosen != 4 && sub_mean) {
                    mt::OpRecord op2;
                    op2.op_id = "level_mean";
                    op2.label = L"Subtract mean";
                    ops.push_back(std::move(op2));
                }
            }
            return ops;
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            const int m = std::clamp(s->p->mode, 0, 7);
            ::CheckRadioButton(dlg, IDC_RAD_LSPL, IDC_RAD_TLSPL, IDC_RAD_LSPL + m);
            ::CheckDlgButton(dlg, IDC_CHK_SUB_MEAN, s->p->subtract_mean ? BST_CHECKED : BST_UNCHECKED);

            HWND hRoi = ::GetDlgItem(dlg, IDC_CMB_ROI);
            const bool en = m11::i18n::IsEnglish();
            ::SendMessageW(hRoi, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en ? L"Full Surface Fit" : L"全域拟合 (全表面点)"));
            ::SendMessageW(hRoi, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en ? L"Exclude Rectangle (ROI)" : L"排除矩形区 (Exclude ROI)"));
            ::SendMessageW(hRoi, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en ? L"Include Rectangle (ROI)" : L"仅包含矩形区 (Include ROI)"));
            ::SendMessageW(hRoi, CB_SETCURSEL, std::clamp(s->p->roi_mode, 0, 2), 0);

            Helper::write_roi_edits(dlg, s);
            s->preview.p_roi = &s->roi_box;
            s->preview.p_pts3_pct = s->p->pts3_pct;
            s->preview.on_roi_changed = [dlg, s]() {
                s->p->roi_x0_pct = std::clamp(s->roi_box.x0_pct, 0.0, 95.0);
                s->p->roi_y0_pct = std::clamp(s->roi_box.y0_pct, 0.0, 95.0);
                s->p->roi_x1_pct = std::clamp(s->roi_box.x0_pct + s->roi_box.w_pct, s->p->roi_x0_pct + 5.0, 100.0);
                s->p->roi_y1_pct = std::clamp(s->roi_box.y0_pct + s->roi_box.h_pct, s->p->roi_y0_pct + 5.0, 100.0);
                Helper::write_roi_edits(dlg, s);
                s->preview.update_ops(Helper::build_ops(dlg, s));
            };
            s->preview.on_pts3_changed = [dlg, s]() {
                s->preview.update_ops(Helper::build_ops(dlg, s));
            };
            Helper::sync_roi_to_box(dlg, s);
            s->preview.attach(dlg, s->grid);
            s->preview.update_ops(Helper::build_ops(dlg, s));
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;
            if (s->preview.handle_command(id)) {
                return TRUE;
            }
            if (id == IDC_PRE_LSPL || id == IDC_PRE_MZPL || id == IDC_PRE_EXCL) {
                if (id == IDC_PRE_LSPL) {
                    ::CheckRadioButton(dlg, IDC_RAD_LSPL, IDC_RAD_TLSPL, IDC_RAD_LSPL);
                    ::SendDlgItemMessageW(dlg, IDC_CMB_ROI, CB_SETCURSEL, 0, 0);
                } else if (id == IDC_PRE_MZPL) {
                    ::CheckRadioButton(dlg, IDC_RAD_LSPL, IDC_RAD_TLSPL, IDC_RAD_MZPL);
                    ::SendDlgItemMessageW(dlg, IDC_CMB_ROI, CB_SETCURSEL, 0, 0);
                } else {
                    ::CheckRadioButton(dlg, IDC_RAD_LSPL, IDC_RAD_TLSPL, IDC_RAD_LSPL);
                    ::SendDlgItemMessageW(dlg, IDC_CMB_ROI, CB_SETCURSEL, 1, 0);
                    s->p->roi_x0_pct = 10.0; s->p->roi_y0_pct = 45.0;
                    s->p->roi_x1_pct = 90.0; s->p->roi_y1_pct = 88.0;
                    Helper::write_roi_edits(dlg, s);
                }
                ::CheckDlgButton(dlg, IDC_CHK_SUB_MEAN, BST_CHECKED);
                Helper::sync_roi_to_box(dlg, s);
                s->preview.update_ops(Helper::build_ops(dlg, s));
                return TRUE;
            }
            if ((id >= IDC_RAD_LSPL && id <= IDC_CHK_SUB_MEAN) ||
                (id == IDC_CMB_ROI && code == CBN_SELCHANGE)) {
                Helper::sync_roi_to_box(dlg, s);
                s->preview.update_ops(Helper::build_ops(dlg, s));
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing &&
                (id == IDC_EDT_RX0 || id == IDC_EDT_RY0 || id == IDC_EDT_RX1 || id == IDC_EDT_RY1)) {
                Helper::read_roi_edits(dlg, *s->p);
                Helper::sync_roi_to_box(dlg, s);
                s->preview.update_ops(Helper::build_ops(dlg, s));
                return TRUE;
            }
            if (id == IDOK) {
                Helper::read_roi_edits(dlg, *s->p);
                s->p->mode = Helper::rad_to_mode(dlg);
                s->p->roi_mode = std::clamp(static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_ROI, CB_GETCURSEL, 0, 0)), 0, 2);
                s->p->subtract_mean = (::IsDlgButtonChecked(dlg, IDC_CHK_SUB_MEAN) == BST_CHECKED);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->preview.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(277u, L"校平（表面）");
    dlg_detail::DlgBuilder db(title.c_str(), 528, 302);
    db.add_groupbox(IDC_GRP_MODE, 10, 8, 250, 144, L"要移除的平面 / 校平方式");
    db.add_radio(IDC_RAD_LSPL,  20, 22, 232, 13, L"最小二乘平面（LSPL）", true);
    db.add_radio(IDC_RAD_LSLI,  20, 38, 232, 13, L"逐行校平 — 最小二乘线 (LSLI)");
    db.add_radio(IDC_RAD_POLY2, 20, 54, 232, 13, L"二次曲面拟合 (Poly2)");
    db.add_radio(IDC_RAD_POLY3, 20, 70, 232, 13, L"三次曲面拟合 (Poly3)");
    db.add_radio(IDC_RAD_MEAN,  20, 86, 232, 13, L"减去均值 (Z 轴原点设为平均值)");
    db.add_radio(IDC_RAD_MZPL,  20, 102, 232, 13, L"最小区域平面 (MZPL / Chebyshev)");
    db.add_radio(IDC_RAD_3PT,   20, 118, 232, 13, L"三点基准平面 (3-Point，可在左图点选 P1~P3)");
    db.add_radio(IDC_RAD_TLSPL, 20, 134, 232, 13, L"总体最小二乘正交平面 (TLSPL)");

    db.add_checkbox(IDC_CHK_SUB_MEAN, 12, 158, 246, 13, L"校平后将 Z 轴原点设为包含区域平均值 (减去均值)", true);

    db.add_label(IDC_LBL_ROI, 12, 178, 56, 12, L"ROI 区域掩膜:");
    db.add_combo(IDC_CMB_ROI, 70, 175, 190, 90);

    db.add_label(IDC_LBL_RX0, 12, 200, 22, 12, L"X0%");
    db.add_edit(IDC_EDT_RX0,  36, 198, 34, 14);
    db.add_label(IDC_LBL_RY0, 74, 200, 22, 12, L"Y0%");
    db.add_edit(IDC_EDT_RY0,  98, 198, 34, 14);
    db.add_label(IDC_LBL_RX1, 136, 200, 22, 12, L"X1%");
    db.add_edit(IDC_EDT_RX1,  160, 198, 34, 14);
    db.add_label(IDC_LBL_RY1, 198, 200, 22, 12, L"Y1%");
    db.add_edit(IDC_EDT_RY1,  222, 198, 36, 14);

    db.add_label(IDC_LBL_PRE, 12, 222, 44, 12, L"快捷预设:");
    db.add_button(IDC_PRE_LSPL, 58,  220, 50, 16, L"LSPL", false, true);
    db.add_button(IDC_PRE_MZPL, 112, 220, 52, 16, L"MZPL");
    db.add_button(IDC_PRE_EXCL, 168, 220, 92, 16, L"Exclude 台阶区稳健");

    dlg_detail::add_preview_pane_controls(db, 268, 8, 250, 262);

    db.add_button(IDOK,     402, 276, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 462, 276, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 2. 去除形状对话框 (IDD_OP_FORMREMOVAL = 337, GAP-01 Analytical Forms)
// ============================================================================
inline bool ShowFormRemovalDlg(CWnd* pParent, LevelDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_FORM     = 101,
        IDC_RAD_DEG1     = 102,
        IDC_RAD_DEG2     = 103,
        IDC_RAD_DEG3     = 104,
        IDC_RAD_SPHERE   = 105,
        IDC_RAD_CYLINDER = 106,
        IDC_RAD_CONE     = 107,
        IDC_RAD_ASPHERE  = 108,
        IDC_CHK_SUB_MEAN = 109,
        IDC_LBL_PRE      = 110,
        IDC_PRE_D1       = 111,
        IDC_PRE_D2       = 112,
        IDC_PRE_SPH      = 113,
        IDC_LBL_INFO     = 114
    };

    struct State {
        LevelDlgParams* p;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
    } st{ &p, pPreviewGrid };

    struct Helper {
        static int rad_to_mode(HWND dlg) {
            if (::IsDlgButtonChecked(dlg, IDC_RAD_DEG1) == BST_CHECKED) return 0;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_DEG3) == BST_CHECKED) return 3;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_SPHERE) == BST_CHECKED) return 4;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_CYLINDER) == BST_CHECKED) return 5;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_CONE) == BST_CHECKED) return 6;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_ASPHERE) == BST_CHECKED) return 7;
            return 2;
        }
        static std::vector<mt::OpRecord> build_ops(HWND dlg) {
            const int mode = rad_to_mode(dlg);
            const char* op_id = "form_poly2";
            switch (mode) {
            case 0: op_id = "level_plane"; break;
            case 2: op_id = "form_poly2"; break;
            case 3: op_id = "form_poly3"; break;
            case 4: op_id = "form_sphere"; break;
            case 5: op_id = "form_cylinder"; break;
            case 6: op_id = "form_cone"; break;
            case 7: op_id = "form_asphere"; break;
            default: op_id = "form_poly2"; break;
            }
            std::vector<mt::OpRecord> ops;
            mt::OpRecord op;
            op.op_id = op_id;
            op.label = L"Form removal preview";
            ops.push_back(std::move(op));
            if (::IsDlgButtonChecked(dlg, IDC_CHK_SUB_MEAN) == BST_CHECKED) {
                mt::OpRecord op2;
                op2.op_id = "level_mean";
                op2.label = L"Subtract mean";
                ops.push_back(std::move(op2));
            }
            return ops;
        }
        static void update_fit_info(HWND dlg, const State* s) {
            const int mode = rad_to_mode(dlg);
            const bool en = m11::i18n::IsEnglish();
            if (mode >= 4 && s && s->grid && !s->grid->empty()) {
                mt::StudiableGrid tmp = MakeDownsampledPreviewGrid(*s->grid, 96);
                mt::AnalyticalFormFit fit{};
                mt::op_form_analytical(tmp.z_um, tmp.nx, tmp.ny, tmp.dx_um, tmp.dy_um, mode, &fit);
                if (fit.valid) {
                    wchar_t msg[256]{};
                    if (mode == 4) {
                        std::swprintf(msg, 256,
                                      en ? L"Fit: Radius R = %.1f µm\r\nResidual Sz: %.3f -> %.3f µm"
                                         : L"拟合参数: 曲率半径 R = %.1f µm\r\n残差 Sz: %.3f -> %.3f µm",
                                      fit.radius_um, fit.sz_before, fit.sz_after);
                    } else if (mode == 5) {
                        std::swprintf(msg, 256,
                                      en ? L"Fit: Cylinder R = %.1f µm | Axis φ = %.2f°\r\nResidual Sz: %.3f -> %.3f µm"
                                         : L"拟合参数: 柱面 R = %.1f µm | 轴角 φ = %.2f°\r\n残差 Sz: %.3f -> %.3f µm",
                                      fit.radius_um, fit.angle_deg, fit.sz_before, fit.sz_after);
                    } else if (mode == 6) {
                        std::swprintf(msg, 256,
                                      en ? L"Fit: Half-Cone Angle α = %.2f°\r\nResidual Sz: %.3f -> %.3f µm"
                                         : L"拟合参数: 半锥角 α = %.2f°\r\n残差 Sz: %.3f -> %.3f µm",
                                      fit.half_angle_deg, fit.sz_before, fit.sz_after);
                    } else {
                        std::swprintf(msg, 256,
                                      en ? L"Fit: Asphere R = %.1f µm | A4 = %.3e\r\nResidual Sz: %.3f -> %.3f µm"
                                         : L"拟合参数: 非球面 R = %.1f µm | A4 = %.3e\r\n残差 Sz: %.3f -> %.3f µm",
                                      fit.radius_um, fit.a4_coeff, fit.sz_before, fit.sz_after);
                    }
                    ::SetDlgItemTextW(dlg, IDC_LBL_INFO, msg);
                    return;
                }
            }
            ::SetDlgItemTextW(dlg, IDC_LBL_INFO,
                              en ? L"Remove polynomial or analytical geometric form (Sphere / Cylinder / Cone / Asphere) with live residual preview."
                                 : L"除去多项式形状或解析几何曲面（球面/圆柱/圆锥/非球面），并在右侧实时预览拟合残差。");
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            int rad_id = IDC_RAD_DEG2;
            switch (s->p->mode) {
            case 0: rad_id = IDC_RAD_DEG1; break;
            case 3: rad_id = IDC_RAD_DEG3; break;
            case 4: rad_id = IDC_RAD_SPHERE; break;
            case 5: rad_id = IDC_RAD_CYLINDER; break;
            case 6: rad_id = IDC_RAD_CONE; break;
            case 7: rad_id = IDC_RAD_ASPHERE; break;
            default: rad_id = IDC_RAD_DEG2; break;
            }
            ::CheckRadioButton(dlg, IDC_RAD_DEG1, IDC_RAD_ASPHERE, rad_id);
            ::CheckDlgButton(dlg, IDC_CHK_SUB_MEAN, s->p->subtract_mean ? BST_CHECKED : BST_UNCHECKED);
            s->preview.attach(dlg, s->grid);
            s->preview.update_ops(Helper::build_ops(dlg));
            Helper::update_fit_info(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            if (s && s->preview.handle_command(id)) {
                return TRUE;
            }
            if (id == IDC_PRE_D1 || id == IDC_PRE_D2 || id == IDC_PRE_SPH) {
                const int target = (id == IDC_PRE_D1) ? IDC_RAD_DEG1 : (id == IDC_PRE_D2 ? IDC_RAD_DEG2 : IDC_RAD_SPHERE);
                ::CheckRadioButton(dlg, IDC_RAD_DEG1, IDC_RAD_ASPHERE, target);
                ::CheckDlgButton(dlg, IDC_CHK_SUB_MEAN, BST_CHECKED);
                if (s) {
                    s->preview.update_ops(Helper::build_ops(dlg));
                    Helper::update_fit_info(dlg, s);
                }
                return TRUE;
            }
            if ((id >= IDC_RAD_DEG1 && id <= IDC_CHK_SUB_MEAN) && s) {
                s->preview.update_ops(Helper::build_ops(dlg));
                Helper::update_fit_info(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                s->p->mode = Helper::rad_to_mode(dlg);
                s->p->subtract_mean = (::IsDlgButtonChecked(dlg, IDC_CHK_SUB_MEAN) == BST_CHECKED);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->preview.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(337u, L"去除形状（表面）");
    dlg_detail::DlgBuilder db(title.c_str(), 528, 286);
    db.add_groupbox(IDC_GRP_FORM, 10, 8, 250, 128, L"要除去的几何形状");
    db.add_radio(IDC_RAD_DEG1,     20, 22, 232, 13, L"平面 1 阶 — 最小二乘平面 (LSPL)", true);
    db.add_radio(IDC_RAD_DEG2,     20, 38, 232, 13, L"二次多项式 2 阶 (Poly2)");
    db.add_radio(IDC_RAD_DEG3,     20, 54, 232, 13, L"三次多项式 3 阶 (Poly3)");
    db.add_radio(IDC_RAD_SPHERE,   20, 70, 232, 13, L"球面 (Sphere — 总体最小二乘球拟合)");
    db.add_radio(IDC_RAD_CYLINDER, 20, 86, 232, 13, L"圆柱面 (Cylinder — 倾斜柱面与轴角)");
    db.add_radio(IDC_RAD_CONE,     20, 102, 232, 13, L"圆锥面 (Cone — 旋转锥半角 α)");
    db.add_radio(IDC_RAD_ASPHERE,  20, 118, 232, 13, L"四阶非球面 (Asphere — 球面 + A4 项)");

    db.add_checkbox(IDC_CHK_SUB_MEAN, 12, 144, 246, 13, L"使用减法除去形状 (Z) — 操作后减去均值", true);

    db.add_label(IDC_LBL_PRE, 12, 166, 44, 12, L"快捷预设:");
    db.add_button(IDC_PRE_D1,  58,  164, 58, 16, L"平面 1 阶", false, true);
    db.add_button(IDC_PRE_D2,  120, 164, 64, 16, L"二次 2 阶");
    db.add_button(IDC_PRE_SPH, 188, 164, 72, 16, L"球面 (Sphere)");

    db.add_label(IDC_LBL_INFO, 12, 190, 246, 46, L"");

    dlg_detail::add_preview_pane_controls(db, 268, 8, 250, 246);

    db.add_button(IDOK,     402, 260, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 462, 260, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 3. 滤波器设置对话框 (IDS_FILTER_SETTINGS = 133 / IDD_OP_FILTRE = 262, GAP-01 12-Kind)
// ============================================================================
inline bool ShowFilterSettingsDlg(CWnd* pParent, FilterDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_LBL_KIND = 101,
        IDC_CMB_KIND = 102,
        IDC_GRP_CUT = 103,
        IDC_LBL_CUT = 104,
        IDC_EDT_CUT = 105,
        IDC_LBL_UNIT = 106,
        IDC_SLD_CUT = 107,
        IDC_LBL_PRE = 108,
        IDC_PRE_2_5 = 109,
        IDC_PRE_8   = 110,
        IDC_PRE_25  = 111,
        IDC_PRE_80  = 112,
        IDC_PRE_250 = 113,
        IDC_PRE_800 = 114,
        IDC_LBL_NOTE = 115
    };

    struct State {
        FilterDlgParams* p;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
        bool syncing = false;
    } st{ &p, pPreviewGrid };

    struct Helper {
        static int cut_to_pos(double cut) {
            const double c = (std::clamp)(cut, 1.0, 1000.0);
            return (std::clamp)(static_cast<int>(std::llround(std::log10(c) * 100.0)), 0, 300);
        }
        static double pos_to_cut(int pos) {
            return std::pow(10.0, (std::clamp)(pos, 0, 300) / 100.0);
        }
        static bool uses_cutoff_for(int sel) {
            return (sel == 0 || sel == 1 || sel == 7 || sel == 8 || sel == 9 || sel == 10 || sel == 11);
        }
        static void update_note(HWND dlg) {
            const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_KIND, CB_GETCURSEL, 0, 0));
            const bool uses_cutoff = uses_cutoff_for(sel);
            const BOOL en = uses_cutoff ? TRUE : FALSE;
            ::EnableWindow(::GetDlgItem(dlg, IDC_SLD_CUT), en);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_CUT), en);
            for (int pid = IDC_PRE_2_5; pid <= IDC_PRE_800; ++pid) {
                ::EnableWindow(::GetDlgItem(dlg, pid), en);
            }
            const bool en_ui = m11::i18n::IsEnglish();
            const wchar_t* note = en_ui
                ? L"Note: Spatial kernel filters (3x3 / 5x5 / Mexican Hat) use fixed kernel dimensions."
                : L"提示：空间矩阵滤波器 (3x3 / 5x5 / Mexican Hat 7x7 / 13x13) 使用固定核大小。";
            if (sel == 8 || sel == 9) {
                note = en_ui
                    ? L"ISO 16610-31/71 Robust Gaussian Regression (IRLS Tukey): suppresses step batwings."
                    : L"ISO 16610-31/71 鲁棒高斯回归 (IRLS Tukey)：抑制台阶蝙蝠翼与边缘过冲。";
            } else if (sel == 10 || sel == 11) {
                note = en_ui
                    ? L"ISO 16610-22/62 Cubic Spline Filter: zero boundary shrinkage & fast band separation."
                    : L"ISO 16610-22/62 三次样条滤波器：零边界收缩与快速带状分离。";
            } else if (uses_cutoff) {
                note = en_ui
                    ? L"Uses cutoff nesting index λc for ISO 16610 Gaussian or FFT frequency separation."
                    : L"当前滤波器使用截止（嵌套索引）λc 进行 ISO 16610 高斯或 FFT 频域分离。";
            }
            ::SetDlgItemTextW(dlg, IDC_LBL_NOTE, note);
        }
        static void refresh_preview(HWND dlg, State* s) {
            if (!s) return;
            int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_KIND, CB_GETCURSEL, 0, 0));
            if (sel < 0 || sel >= 12) sel = 0;
            double cut = 80.0;
            if (!dlg_detail::parse_double(dlg, IDC_EDT_CUT, cut) || cut <= 0.0) return;
            static constexpr const char* kOpIds[12] = {
                "iso_gaussian_r", "iso_gaussian_w", "spatial_gaussian", "spatial_gaussian_5x5",
                "spatial_median", "spatial_mexican_hat", "spatial_mexican_hat_13", "fft_lowpass",
                "iso_robust_gaussian_r", "iso_robust_gaussian_w", "iso_spline_r", "iso_spline_w"
            };
            mt::OpRecord op;
            op.op_id = kOpIds[sel];
            op.cutoff_um = cut;
            op.label = L"Filter preview";
            s->preview.update_ops({ op });
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        static constexpr double kPresets[6] = { 2.5, 8.0, 25.0, 80.0, 250.0, 800.0 };
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            const bool en = m11::i18n::IsEnglish();
            const wchar_t* items_zh[12] = {
                L"ISO 16610 高斯粗糙度高通 (S-L 粗度表面)",
                L"ISO 16610 高斯波纹度低通 (S-F 波度表面)",
                L"空间高斯平滑 3x3 (Gaussian)",
                L"空间高斯平滑 5x5 (Gaussian)",
                L"空间中值去噪 3x3 (Median)",
                L"Mexican Hat 7x7 (墨西哥帽小波核)",
                L"Mexican Hat 13x13 (墨西哥帽小波核)",
                L"FFT 低通滤波 (频谱过滤)",
                L"ISO 16610-31/71 鲁棒高斯回归粗糙度 (无蝙蝠翼)",
                L"ISO 16610-31/71 鲁棒高斯回归波纹度 (零边缘振铃)",
                L"ISO 16610-22/62 三次样条粗糙度 (Cubic Spline)",
                L"ISO 16610-22/62 三次样条波纹度 (Cubic Spline)"
            };
            const wchar_t* items_en[12] = {
                L"ISO 16610 Gaussian Roughness (S-L Surface)",
                L"ISO 16610 Gaussian Waviness (S-F Surface)",
                L"Spatial Gaussian Smooth 3x3",
                L"Spatial Gaussian Smooth 5x5",
                L"Spatial Median Denoise 3x3",
                L"Mexican Hat 7x7 Wavelet Kernel",
                L"Mexican Hat 13x13 Wavelet Kernel",
                L"FFT Low-Pass Spectrum Filter",
                L"ISO 16610-31/71 Robust Gaussian Roughness",
                L"ISO 16610-31/71 Robust Gaussian Waviness",
                L"ISO 16610-22/62 Cubic Spline Roughness",
                L"ISO 16610-22/62 Cubic Spline Waviness"
            };
            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_KIND);
            for (int i = 0; i < 12; ++i) {
                ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en ? items_en[i] : items_zh[i]));
            }
            int k = (s->p->kind >= 0 && s->p->kind < 12) ? s->p->kind : 0;
            ::SendMessageW(cmb, CB_SETCURSEL, static_cast<WPARAM>(k), 0);
            ::SendDlgItemMessageW(dlg, IDC_SLD_CUT, TBM_SETRANGE, FALSE, MAKELPARAM(0, 300));
            ::SendDlgItemMessageW(dlg, IDC_SLD_CUT, TBM_SETTICFREQ, 50, 0);
            const double c0 = (s->p->cutoff_um > 0.0) ? s->p->cutoff_um : 80.0;
            dlg_detail::sync_trackbar_to_edit(dlg, IDC_SLD_CUT, IDC_EDT_CUT, c0, 4,
                                              Helper::cut_to_pos(c0), s->syncing);
            Helper::update_note(dlg);
            s->preview.attach(dlg, s->grid);
            Helper::refresh_preview(dlg, s);
            return TRUE;
        }
        case WM_HSCROLL: {
            if (s && !s->syncing && reinterpret_cast<HWND>(lp) == ::GetDlgItem(dlg, IDC_SLD_CUT)) {
                const int pos = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_CUT, TBM_GETPOS, 0, 0));
                const double cut = Helper::pos_to_cut(pos);
                s->syncing = true;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_CUT, cut, 3);
                s->syncing = false;
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (s && s->preview.handle_command(id)) {
                return TRUE;
            }
            if (id == IDC_CMB_KIND && code == CBN_SELCHANGE) {
                Helper::update_note(dlg);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDC_EDT_CUT && code == EN_CHANGE && s && !s->syncing) {
                double cut = 0.0;
                if (dlg_detail::parse_double(dlg, IDC_EDT_CUT, cut) && cut > 0.0) {
                    s->syncing = true;
                    ::SendDlgItemMessageW(dlg, IDC_SLD_CUT, TBM_SETPOS, TRUE,
                                          static_cast<LPARAM>(Helper::cut_to_pos(cut)));
                    s->syncing = false;
                    Helper::refresh_preview(dlg, s);
                }
                return TRUE;
            }
            if (id >= IDC_PRE_2_5 && id <= IDC_PRE_800) {
                double val = kPresets[id - IDC_PRE_2_5];
                if (s) {
                    dlg_detail::sync_trackbar_to_edit(dlg, IDC_SLD_CUT, IDC_EDT_CUT, val, 4,
                                                      Helper::cut_to_pos(val), s->syncing);
                    Helper::refresh_preview(dlg, s);
                }
                return TRUE;
            }
            if (id == IDOK) {
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_KIND, CB_GETCURSEL, 0, 0));
                if (sel < 0 || sel >= 12) sel = 0;
                double cut = 80.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_CUT, cut) || cut <= 0.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请输入大于 0 的有效截止波长 λc (µm)。", L"Please enter a positive cutoff wavelength λc (µm)."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_CUT));
                    return TRUE;
                }
                s->p->kind = sel;
                s->p->cutoff_um = cut;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->preview.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(133u, L"滤波器设置");
    dlg_detail::DlgBuilder db(title.c_str(), 518, 250);
    db.add_label(IDC_LBL_KIND, 12, 13, 50, 12, L"滤波器类型:");
    db.add_combo(IDC_CMB_KIND, 64, 10, 204, 160);

    db.add_groupbox(IDC_GRP_CUT, 10, 32, 258, 112, L"截止（嵌套索引） λc");
    db.add_label(IDC_LBL_CUT,  20, 48, 70, 12, L"截止大小 (λc):");
    db.add_edit(IDC_EDT_CUT,   94, 45, 90, 15);
    db.add_label(IDC_LBL_UNIT, 190, 48, 36, 12, L"µm");
    db.add_trackbar(IDC_SLD_CUT, 18, 66, 240, 18);

    db.add_label(IDC_LBL_PRE, 20, 92, 66, 12, L"标准截止预设:");
    db.add_button(IDC_PRE_2_5, 92,  90, 52, 16, L"2.5 µm", false, true);
    db.add_button(IDC_PRE_8,   148, 90, 52, 16, L"8 µm");
    db.add_button(IDC_PRE_25,  204, 90, 52, 16, L"25 µm");
    db.add_button(IDC_PRE_80,  92,  110, 52, 16, L"80 µm");
    db.add_button(IDC_PRE_250, 148, 110, 52, 16, L"250 µm");
    db.add_button(IDC_PRE_800, 204, 110, 52, 16, L"800 µm");

    db.add_label(IDC_LBL_NOTE, 12, 152, 254, 34, L"");

    dlg_detail::add_preview_pane_controls(db, 276, 8, 232, 212);

    db.add_button(IDOK,     392, 226, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 452, 226, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 4. 阈值处理对话框 (IDD_OP_THRESHOLDING = 276)
// ============================================================================
inline bool ShowThresholdDlg(CWnd* pParent, ThreshDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_REF      = 101,
        IDC_RAD_REF_PCT  = 102,
        IDC_RAD_REF_MIN  = 103,
        IDC_RAD_REF_MEAN = 104,
        IDC_RAD_REF_MAX  = 105,
        IDC_GRP_PCT      = 106,
        IDC_LBL_LOW      = 107,
        IDC_EDT_LOW      = 108,
        IDC_LBL_U1       = 109,
        IDC_LBL_HI       = 110,
        IDC_EDT_HI       = 111,
        IDC_LBL_U2       = 112,
        IDC_GRP_OP       = 113,
        IDC_RAD_CLAMP    = 114,
        IDC_RAD_NMP      = 115,
        IDC_LBL_PRE      = 116,
        IDC_PRE_05       = 117,
        IDC_PRE_1        = 118,
        IDC_PRE_2        = 119,
        IDC_PRE_5        = 120,
        IDC_CHK_EXCL     = 121
    };

    struct State {
        ThreshDlgParams* p;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
        dlg_detail::ThreshHistogramCtrl hist;
        int ref_mode = 0; // 0:%, 1:from min(µm), 2:from mean(µm), 3:depth from max(µm)
        double lo_pct = 1.0;
        double hi_pct = 99.0;
        double z_min = 0.0;
        double z_max = 100.0;
        double z_mean = 50.0;
        bool has_z_span = false;
        bool exclude_prev = false;
        bool syncing = false;
    } st{ &p, pPreviewGrid };

    struct Helper {
        static void pct_to_disp(const State* s, double pct, double& out_val) {
            const double span = s->has_z_span ? (s->z_max - s->z_min) : 100.0;
            const double z = s->z_min + (pct / 100.0) * span;
            switch (s->ref_mode) {
            case 1: out_val = z - s->z_min; break;
            case 2: out_val = z - s->z_mean; break;
            case 3: out_val = s->z_max - z; break;
            default: out_val = pct; break;
            }
        }
        static bool disp_to_pct(const State* s, double v, double& out_pct) {
            const double span = s->has_z_span ? (s->z_max - s->z_min) : 100.0;
            if (span <= 1e-12) return false;
            double z = 0.0;
            switch (s->ref_mode) {
            case 1: z = s->z_min + v; break;
            case 2: z = s->z_mean + v; break;
            case 3: z = s->z_max - v; break;
            default: out_pct = v; return true;
            }
            out_pct = (z - s->z_min) * 100.0 / span;
            return true;
        }
        static void sync_edits_from_pct(HWND dlg, State* s) {
            s->syncing = true;
            double d1 = s->lo_pct, d2 = s->hi_pct;
            if (s->ref_mode == 3) {
                pct_to_disp(s, s->hi_pct, d1);
                pct_to_disp(s, s->lo_pct, d2);
            } else {
                pct_to_disp(s, s->lo_pct, d1);
                pct_to_disp(s, s->hi_pct, d2);
            }
            const wchar_t* unit = (s->ref_mode == 0) ? L"%" : L"µm";
            const int prec = (s->ref_mode == 0) ? 2 : 3;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_LOW, d1, prec);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_HI,  d2, prec);
            ::SetDlgItemTextW(dlg, IDC_LBL_U1, unit);
            ::SetDlgItemTextW(dlg, IDC_LBL_U2, unit);
            const bool en_ui = m11::i18n::IsEnglish();
            ::SetDlgItemTextW(dlg, IDC_LBL_LOW, (s->ref_mode == 3)
                ? (en_ui ? L"Shallow:" : L"浅限 (深度):")
                : (en_ui ? L"Low:" : L"下限:"));
            ::SetDlgItemTextW(dlg, IDC_LBL_HI,  (s->ref_mode == 3)
                ? (en_ui ? L"Deep:" : L"深限 (深度):")
                : (en_ui ? L"High:" : L"上限:"));
            s->syncing = false;
        }
        static void refresh_preview(HWND dlg, State* s) {
            if (!s) return;
            const bool set_nmp = (::IsDlgButtonChecked(dlg, IDC_RAD_NMP) == BST_CHECKED);
            s->exclude_prev = (::IsDlgButtonChecked(dlg, IDC_CHK_EXCL) == BST_CHECKED);
            s->hist.set_range(s->lo_pct, s->hi_pct, s->exclude_prev);
            s->preview.thresh_low_pct = s->lo_pct;
            s->preview.thresh_high_pct = s->hi_pct;
            s->preview.thresh_invert_preview = s->exclude_prev;

            mt::OpRecord op;
            op.op_id = "threshold";
            op.label = L"Threshold preview";
            op.p1 = s->lo_pct;
            op.p2 = s->hi_pct;
            op.flag1 = set_nmp;
            s->preview.update_ops({ op });
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            s->lo_pct = (std::clamp)(s->p->low_pct, 0.0, 99.5);
            s->hi_pct = (std::clamp)(s->p->high_pct, s->lo_pct + 0.5, 100.0);

            if (s->grid && !s->grid->empty()) {
                double sa = 0, sq = 0, sz = 0, zmin = 0, zmax = 0, zmean = 0;
                int nmp = 0;
                ComputeGridSaSqSzNmp(*s->grid, sa, sq, sz, nmp, &zmin, &zmax, &zmean);
                if (zmax > zmin + 1e-12) {
                    s->z_min = zmin;
                    s->z_max = zmax;
                    s->z_mean = zmean;
                    s->has_z_span = true;
                }
            }

            ::CheckRadioButton(dlg, IDC_RAD_REF_PCT, IDC_RAD_REF_MAX, IDC_RAD_REF_PCT);
            ::CheckRadioButton(dlg, IDC_RAD_CLAMP, IDC_RAD_NMP,
                               s->p->set_nmp ? IDC_RAD_NMP : IDC_RAD_CLAMP);
            ::CheckDlgButton(dlg, IDC_CHK_EXCL, BST_UNCHECKED);

            s->preview.attach(dlg, s->grid);
            s->hist.attach(dlg, dlg_detail::IDC_CUST_HISTOGRAM, s->grid ? s->grid : &s->preview.orig_grid());
            s->hist.on_cursors_changed = [dlg, s](double lo, double hi) {
                s->lo_pct = lo;
                s->hi_pct = hi;
                Helper::sync_edits_from_pct(dlg, s);
                Helper::refresh_preview(dlg, s);
            };
            Helper::sync_edits_from_pct(dlg, s);
            Helper::refresh_preview(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (s && s->preview.handle_command(id)) {
                return TRUE;
            }
            if (id >= IDC_RAD_REF_PCT && id <= IDC_RAD_REF_MAX && s) {
                s->ref_mode = id - IDC_RAD_REF_PCT;
                Helper::sync_edits_from_pct(dlg, s);
                return TRUE;
            }
            if ((id == IDC_RAD_CLAMP || id == IDC_RAD_NMP || id == IDC_CHK_EXCL) && s) {
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if ((id == IDC_EDT_LOW || id == IDC_EDT_HI) && code == EN_CHANGE && s && !s->syncing) {
                double v1 = 0.0, v2 = 0.0, p1 = 0.0, p2 = 0.0;
                if (dlg_detail::parse_double(dlg, IDC_EDT_LOW, v1) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_HI, v2) &&
                    Helper::disp_to_pct(s, v1, p1) &&
                    Helper::disp_to_pct(s, v2, p2)) {
                    double lo = (s->ref_mode == 3) ? p2 : p1;
                    double hi = (s->ref_mode == 3) ? p1 : p2;
                    lo = (std::clamp)(lo, 0.0, 99.5);
                    hi = (std::clamp)(hi, lo + 0.5, 100.0);
                    s->lo_pct = lo;
                    s->hi_pct = hi;
                    Helper::refresh_preview(dlg, s);
                }
                return TRUE;
            }
            if (id >= IDC_PRE_05 && id <= IDC_PRE_5 && s) {
                static constexpr double kLo[4] = { 0.5, 1.0, 2.0, 5.0 };
                static constexpr double kHi[4] = { 99.5, 99.0, 98.0, 95.0 };
                int idx = id - IDC_PRE_05;
                s->lo_pct = kLo[idx];
                s->hi_pct = kHi[idx];
                Helper::sync_edits_from_pct(dlg, s);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDOK && s) {
                double v1 = 0.0, v2 = 0.0, p1 = 0.0, p2 = 0.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_LOW, v1) ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_HI, v2) ||
                    !Helper::disp_to_pct(s, v1, p1) ||
                    !Helper::disp_to_pct(s, v2, p2)) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请输入有效的阈值上下限数值。", L"Please enter valid threshold bounds."));
                    return TRUE;
                }
                double lo = (s->ref_mode == 3) ? p2 : p1;
                double hi = (s->ref_mode == 3) ? p1 : p2;
                if (lo < -1e-6 || hi > 100.0 + 1e-6 || lo >= hi) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"阈值区间需满足 0 ≤ 下限% < 上限% ≤ 100。", L"Threshold bounds must satisfy 0 <= Low% < High% <= 100."));
                    return TRUE;
                }
                s->p->low_pct = (std::clamp)(lo, 0.0, 100.0);
                s->p->high_pct = (std::clamp)(hi, 0.0, 100.0);
                s->p->set_nmp = (::IsDlgButtonChecked(dlg, IDC_RAD_NMP) == BST_CHECKED);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) {
                s->hist.detach();
                s->preview.detach();
            }
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(276u, L"阈值处理（表面）");
    dlg_detail::DlgBuilder db(title.c_str(), 500, 264);
    db.add_groupbox(IDC_GRP_REF, 10, 6, 238, 44, L"阈值参考基准");
    db.add_radio(IDC_RAD_REF_PCT,  18, 19, 104, 12, L"百分比 (%)", true);
    db.add_radio(IDC_RAD_REF_MIN,  128, 19, 114, 12, L"距离最低点 (µm)");
    db.add_radio(IDC_RAD_REF_MEAN, 18, 34, 104, 12, L"距离平均面 (µm)");
    db.add_radio(IDC_RAD_REF_MAX,  128, 34, 114, 12, L"距离最高点深度 (µm)");

    db.add_groupbox(IDC_GRP_PCT, 10, 52, 238, 44, L"阈值截断区间");
    db.add_label(IDC_LBL_LOW, 18, 65, 50, 12, L"下限:");
    db.add_edit(IDC_EDT_LOW,  70, 63, 44, 14);
    db.add_label(IDC_LBL_U1,  116, 65, 16, 12, L"%");
    db.add_label(IDC_LBL_HI,  134, 65, 50, 12, L"上限:");
    db.add_edit(IDC_EDT_HI,   184, 63, 44, 14);
    db.add_label(IDC_LBL_U2,  230, 65, 14, 12, L"%");

    db.add_label(IDC_LBL_PRE, 18, 80, 34, 11, L"常用:");
    db.add_button(IDC_PRE_05, 54,  78, 46, 14, L"0.5-99.5%", false, true);
    db.add_button(IDC_PRE_1,  104, 78, 42, 14, L"1-99%");
    db.add_button(IDC_PRE_2,  150, 78, 42, 14, L"2-98%");
    db.add_button(IDC_PRE_5,  196, 78, 42, 14, L"5-95%");

    db.add_groupbox(IDC_GRP_OP, 10, 99, 238, 42, L"截断操作与预览");
    db.add_radio(IDC_RAD_CLAMP, 18, 111, 108, 12, L"钳位至边界", true);
    db.add_radio(IDC_RAD_NMP,   130, 111, 114, 12, L"设为非测量点 (NMP)");
    db.add_checkbox(IDC_CHK_EXCL, 18, 125, 224, 12, L"排除区域预览 (高亮显示被截除区域)", true);

    db.add_label(0xFFFF, 10, 144, 238, 11, L"高度分布直方图 (拖动红色游标实时交互):");
    db.add_static_notify(dlg_detail::IDC_CUST_HISTOGRAM, 10, 156, 238, 80);

    dlg_detail::add_preview_pane_controls(db, 256, 6, 234, 230);

    db.add_button(IDOK,     376, 241, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 436, 241, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 5. Z 轴缩放与偏移对话框 (IDD_OP_Z_OFFSET_ADJUSTMENT = 14024 / 753)
// ============================================================================
inline bool ShowZScaleOffsetDlg(CWnd* pParent, ZScaleDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_Z = 101,
        IDC_LBL_SCALE = 102,
        IDC_EDT_SCALE = 103,
        IDC_LBL_OFF = 104,
        IDC_EDT_OFF = 105,
        IDC_LBL_UNIT = 106,
        IDC_CHK_ZERO = 107,
        IDC_CHK_INV  = 108,
        IDC_LBL_PRE  = 109,
        IDC_PRE_DEF  = 110,
        IDC_PRE_NM2UM = 111,
        IDC_PRE_UM2NM = 112
    };

    struct State {
        ZScaleDlgParams* p;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
    } st{ &p, pPreviewGrid };

    struct Helper {
        static void refresh_preview(HWND dlg, State* s) {
            if (!s) return;
            double sc = 1.0, off = 0.0;
            if (!dlg_detail::parse_double(dlg, IDC_EDT_SCALE, sc) || sc == 0.0) return;
            if (!dlg_detail::parse_double(dlg, IDC_EDT_OFF, off)) return;
            mt::OpRecord op;
            op.op_id = "z_scale_offset";
            op.label = L"Z scale/offset preview";
            op.p1 = sc;
            op.p2 = off;
            op.flag1 = (::IsDlgButtonChecked(dlg, IDC_CHK_ZERO) == BST_CHECKED);
            std::vector<mt::OpRecord> ops{ op };
            if (::IsDlgButtonChecked(dlg, IDC_CHK_INV) == BST_CHECKED) {
                mt::OpRecord inv;
                inv.op_id = "invert_z";
                inv.label = L"Invert Z";
                ops.push_back(std::move(inv));
            }
            s->preview.update_ops(ops);
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SCALE, s->p->scale_z, 6);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_OFF,   s->p->offset_um, 6);
            ::CheckDlgButton(dlg, IDC_CHK_ZERO, s->p->zero_min ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_INV,  s->p->invert_z ? BST_CHECKED : BST_UNCHECKED);
            s->preview.attach(dlg, s->grid);
            Helper::refresh_preview(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (s && s->preview.handle_command(id)) {
                return TRUE;
            }
            if (id == IDC_PRE_DEF) {
                dlg_detail::set_dlg_num(dlg, IDC_EDT_SCALE, 1.0, 4);
                dlg_detail::set_dlg_num(dlg, IDC_EDT_OFF,   0.0, 4);
                ::CheckDlgButton(dlg, IDC_CHK_ZERO, BST_UNCHECKED);
                ::CheckDlgButton(dlg, IDC_CHK_INV,  BST_UNCHECKED);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDC_PRE_NM2UM) {
                dlg_detail::set_dlg_num(dlg, IDC_EDT_SCALE, 0.001, 4);
                dlg_detail::set_dlg_num(dlg, IDC_EDT_OFF,   0.0, 4);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDC_PRE_UM2NM) {
                dlg_detail::set_dlg_num(dlg, IDC_EDT_SCALE, 1000.0, 4);
                dlg_detail::set_dlg_num(dlg, IDC_EDT_OFF,   0.0, 4);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (((id == IDC_EDT_SCALE || id == IDC_EDT_OFF) && code == EN_CHANGE) ||
                id == IDC_CHK_ZERO || id == IDC_CHK_INV) {
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                double sc = 1.0, off = 0.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_SCALE, sc) || sc == 0.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"Z 缩放系数必须为非零有效数值。", L"Z scale factor must be a non-zero number."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_SCALE));
                    return TRUE;
                }
                if (!dlg_detail::parse_double(dlg, IDC_EDT_OFF, off)) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请输入有效的 Z 偏移量 (µm)。", L"Please enter a valid Z offset (µm)."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_OFF));
                    return TRUE;
                }
                s->p->scale_z = sc;
                s->p->offset_um = off;
                s->p->zero_min = (::IsDlgButtonChecked(dlg, IDC_CHK_ZERO) == BST_CHECKED);
                s->p->invert_z = (::IsDlgButtonChecked(dlg, IDC_CHK_INV) == BST_CHECKED);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->preview.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(14024u, L"调整 Z 偏移");
    dlg_detail::DlgBuilder db(title.c_str(), 496, 242);
    db.add_groupbox(IDC_GRP_Z, 10, 8, 238, 66, L"Z 位移方法 (Z' = Z × Z缩放 + Z偏移)");
    db.add_label(IDC_LBL_SCALE, 20, 26, 74, 12, L"Z 缩放:");
    db.add_edit(IDC_EDT_SCALE,  98, 23, 94, 15);
    db.add_label(IDC_LBL_OFF,   20, 48, 74, 12, L"Z 偏移:");
    db.add_edit(IDC_EDT_OFF,    98, 45, 94, 15);
    db.add_label(IDC_LBL_UNIT,  198, 48, 28, 12, L"µm");

    db.add_checkbox(IDC_CHK_ZERO, 12, 82, 234, 13, L"最低点归零 (将最小值设为 0)", true);
    db.add_checkbox(IDC_CHK_INV,  12, 99, 234, 13, L"镜像反转 Z (沿 Z 轴方向反转)", false);

    db.add_label(IDC_LBL_PRE, 12, 124, 44, 12, L"快捷换算:");
    db.add_button(IDC_PRE_DEF,    58,  122, 54, 16, L"恢复 1:1", false, true);
    db.add_button(IDC_PRE_NM2UM,  116, 122, 60, 16, L"nm → µm");
    db.add_button(IDC_PRE_UM2NM,  180, 122, 60, 16, L"µm → nm");

    dlg_detail::add_preview_pane_controls(db, 256, 8, 230, 206);

    db.add_button(IDOK,     370, 218, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 430, 218, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 6. 粒子与孔洞阈值检测对话框 (IDD_PARTICLE_THRESHOLD_DETECTION = 1907)
// ============================================================================
inline bool ShowParticlePoreDlg(CWnd* pParent, ParticleDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_MODE    = 101,
        IDC_RAD_PART    = 102,
        IDC_RAD_PORE    = 103,
        IDC_GRP_THR     = 104,
        IDC_LBL_THR     = 105,
        IDC_EDT_THR     = 106,
        IDC_SLD_THR     = 107,
        IDC_LBL_AREA    = 108,
        IDC_EDT_AREA    = 109,
        IDC_PRE_50      = 110,
        IDC_PRE_68      = 111,
        IDC_PRE_75      = 112,
        IDC_PRE_85      = 113,
        IDC_EDT_METRICS = 114,
        IDC_BTN_CSV     = 115,
        IDC_LBL_CSVSTAT = 116,
        IDC_CANVAS      = 117
    };

    struct State {
        ParticleDlgParams* p;
        const mt::StudiableGrid* grid;
        bool pore_mode = false;
        double thresh_pct = 68.0;
        double min_area_um2 = 0.0;
        mt::ParticleStudy preview_ps;
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
    } st{ &p, pPreviewGrid, p.pore_mode, p.thresh_pct, p.min_area_um2 };

    struct Helper {
        static void recompute(HWND dlg, State* s) {
            if (!s) return;
            s->pore_mode = (::IsDlgButtonChecked(dlg, IDC_RAD_PORE) == BST_CHECKED);
            double t = s->thresh_pct;
            if (dlg_detail::parse_double(dlg, IDC_EDT_THR, t)) {
                s->thresh_pct = (std::clamp)(t, 1.0, 99.0);
            }
            double ma = s->min_area_um2;
            if (dlg_detail::parse_double(dlg, IDC_EDT_AREA, ma) && ma >= 0.0) {
                s->min_area_um2 = ma;
            }
            const bool en_ui = m11::i18n::IsEnglish();
            if (s->grid && !s->grid->empty()) {
                s->preview_ps = mt::calc_particles(
                    s->grid->z_um, s->grid->nx, s->grid->ny, s->grid->dx_um, s->grid->dy_um,
                    s->thresh_pct, s->pore_mode, s->min_area_um2);
                const double avg_vol = (s->preview_ps.count > 0)
                    ? (s->preview_ps.total_volume_um3 / static_cast<double>(s->preview_ps.count)) : 0.0;
                wchar_t mbuf[320]{};
                std::swprintf(mbuf, 320,
                              en_ui ? L"Feature Count N: %d\r\n"
                                      L"Area Coverage: %.2f %%\r\n"
                                      L"Mean Eq. Diameter Deq: %.3f µm\r\n"
                                      L"Mean Feature Area: %.3f µm²\r\n"
                                      L"Mean Volume: %.3f µm³"
                                    : L"颗粒数量 N: %d\r\n"
                                      L"面积覆盖率: %.2f %%\r\n"
                                      L"平均等效圆直径 Deq: %.3f µm\r\n"
                                      L"平均单颗粒面积: %.3f µm²\r\n"
                                      L"平均颗粒体积: %.3f µm³",
                              s->preview_ps.count, s->preview_ps.coverage_pct,
                              s->preview_ps.mean_eq_diam_um, s->preview_ps.mean_area_um2, avg_vol);
                ::SetDlgItemTextW(dlg, IDC_EDT_METRICS, mbuf);
            } else {
                s->preview_ps = mt::ParticleStudy{};
                ::SetDlgItemTextW(dlg, IDC_EDT_METRICS,
                                  en_ui ? L"No active surface grid.\r\nParameters will be saved on OK."
                                        : L"无当前活动表面网格数据。\r\n点击「确定」后参数将保存并应用。");
            }
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::CheckRadioButton(dlg, IDC_RAD_PART, IDC_RAD_PORE,
                               s->pore_mode ? IDC_RAD_PORE : IDC_RAD_PART);
            ::SendDlgItemMessageW(dlg, IDC_SLD_THR, TBM_SETRANGE, FALSE, MAKELPARAM(5, 95));
            ::SendDlgItemMessageW(dlg, IDC_SLD_THR, TBM_SETTICFREQ, 10, 0);
            s->syncing = true;
            const double t0 = (std::clamp)(s->thresh_pct, 5.0, 95.0);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_THR, s->thresh_pct, 2);
            ::SendDlgItemMessageW(dlg, IDC_SLD_THR, TBM_SETPOS, TRUE, static_cast<LPARAM>(std::llround(t0)));
            dlg_detail::set_dlg_num(dlg, IDC_EDT_AREA, (std::max)(0.0, s->min_area_um2), 2);
            s->syncing = false;

            const bool has_grid = (s->grid != nullptr && !s->grid->empty());
            ::EnableWindow(::GetDlgItem(dlg, IDC_BTN_CSV), has_grid ? TRUE : FALSE);

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_particle_preview_to_dib(dib, s->grid, s->preview_ps, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_HSCROLL: {
            if (s && !s->syncing && reinterpret_cast<HWND>(lp) == ::GetDlgItem(dlg, IDC_SLD_THR)) {
                const int pos = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_THR, TBM_GETPOS, 0, 0));
                s->syncing = true;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_THR, static_cast<double>(pos), 1);
                s->syncing = false;
                Helper::recompute(dlg, s);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_RAD_PART || id == IDC_RAD_PORE) {
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id >= IDC_PRE_50 && id <= IDC_PRE_85) {
                static constexpr double kThr[4] = { 50.0, 68.0, 75.0, 85.0 };
                const double tv = kThr[id - IDC_PRE_50];
                dlg_detail::sync_trackbar_to_edit(dlg, IDC_SLD_THR, IDC_EDT_THR, tv, 1,
                                                  static_cast<int>(tv), s->syncing);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if ((id == IDC_EDT_THR || id == IDC_EDT_AREA) && code == EN_CHANGE && !s->syncing) {
                double tv = 68.0;
                if (id == IDC_EDT_THR && dlg_detail::parse_double(dlg, IDC_EDT_THR, tv)) {
                    s->syncing = true;
                    ::SendDlgItemMessageW(dlg, IDC_SLD_THR, TBM_SETPOS, TRUE,
                                          static_cast<LPARAM>(std::llround((std::clamp)(tv, 5.0, 95.0))));
                    s->syncing = false;
                }
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_CSV) {
                if (!s->grid || s->grid->empty()) return TRUE;
                const bool en_ui = m11::i18n::IsEnglish();
                std::wstring out_csv;
                if (dlg_detail::browse_file_save(
                        dlg,
                        en_ui ? L"CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0"
                              : L"CSV 文件 (*.csv)\0*.csv\0所有文件 (*.*)\0*.*\0",
                        L"csv", L"particles_grains.csv",
                        en_ui ? L"Export Particle Details CSV" : L"导出单颗粒明细 CSV", out_csv)) {
                    if (mt::ExportParticlesCsv(out_csv, s->preview_ps)) {
                        dlg_detail::ensure_file_utf8_bom(out_csv);
                        wchar_t okbuf[128]{};
                        std::swprintf(okbuf, 128,
                                      en_ui ? L"Exported %zu particle rows to CSV."
                                            : L"已导出 %zu 条颗粒明细至 CSV。",
                                      s->preview_ps.grains.size());
                        ::SetDlgItemTextW(dlg, IDC_LBL_CSVSTAT, okbuf);
                    } else {
                        dlg_detail::warn_msg(dlg, en_ui ? L"Failed to export particle CSV." : L"导出单颗粒明细 CSV 失败，请检查目标路径权限。");
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                double t = 68.0, ma = 0.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_THR, t) || t <= 0.0 || t >= 100.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"高度分位阈值 (%) 需在 (0, 100) 区间内。", L"Threshold percentile (%) must be in (0, 100)."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_THR));
                    return TRUE;
                }
                if (!dlg_detail::parse_double(dlg, IDC_EDT_AREA, ma) || ma < 0.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"最小颗粒面积过滤 (µm²) 必须为非负数值。", L"Minimum feature area (µm²) must be non-negative."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_AREA));
                    return TRUE;
                }
                s->p->pore_mode = (::IsDlgButtonChecked(dlg, IDC_RAD_PORE) == BST_CHECKED);
                s->p->thresh_pct = t;
                s->p->min_area_um2 = ma;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(1907u, L"颗粒与孔洞分割分析");
    dlg_detail::DlgBuilder db(title.c_str(), 520, 286);
    db.add_groupbox(IDC_GRP_MODE, 10, 8, 224, 46, L"分割特征目标");
    db.add_radio(IDC_RAD_PART, 18, 22, 206, 13, L"峰颗粒分割 (Peaks — 高于阈值岛屿)", true);
    db.add_radio(IDC_RAD_PORE, 18, 37, 206, 13, L"孔隙孔洞 (Pores — 低于阈值凹谷)");

    db.add_groupbox(IDC_GRP_THR, 10, 60, 224, 88, L"阈值与面积过滤");
    db.add_label(IDC_LBL_THR, 18, 76, 68, 12, L"高度阈值 (%):");
    db.add_edit(IDC_EDT_THR,  88, 73, 44, 15);
    db.add_trackbar(IDC_SLD_THR, 136, 71, 92, 18);

    db.add_button(IDC_PRE_50, 18,  94, 46, 15, L"50%", false, true);
    db.add_button(IDC_PRE_68, 68,  94, 46, 15, L"68%");
    db.add_button(IDC_PRE_75, 118, 94, 46, 15, L"75%");
    db.add_button(IDC_PRE_85, 168, 94, 46, 15, L"85%");

    db.add_label(IDC_LBL_AREA, 18, 120, 104, 12, L"最小颗粒面积 (µm²):");
    db.add_edit(IDC_EDT_AREA,  126, 117, 94, 15);

    db.add_multiline_readonly_edit(IDC_EDT_METRICS, 10, 154, 224, 72);
    db.add_button(IDC_BTN_CSV, 10, 232, 224, 18, L"导出单颗粒明细 CSV...", false, true);
    db.add_label(IDC_LBL_CSVSTAT, 10, 254, 224, 14, L"", SS_ENDELLIPSIS | SS_NOPREFIX);

    db.add_static_notify(IDC_CANVAS, 242, 8, 268, 246);

    db.add_button(IDOK,     396, 260, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 456, 260, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 7. 视图属性与 X/Y/Z 轴设置对话框 (IDD_XYZ_AXIS_MESH_DISPLAY_PREFS = 2083)
// ============================================================================
inline bool ShowViewAxisPropsDlg(CWnd* pParent, ViewPropsDlgParams& p) {
    enum {
        IDC_GRP_3D    = 101,
        IDC_LBL_AMP   = 102,
        IDC_EDT_AMP   = 103,
        IDC_PRE_08    = 104,
        IDC_PRE_14    = 105,
        IDC_PRE_25    = 106,
        IDC_PRE_40    = 107,
        IDC_LBL_PAL   = 108,
        IDC_CMB_PAL   = 109,
        IDC_CHK_INV   = 110,
        IDC_CHK_WF    = 111,
        IDC_CHK_ORTHO = 112,
        IDC_CHK_CB    = 113,
        IDC_CHK_CUR   = 114,
        IDC_GRP_AXIS  = 115,
        IDC_CHK_CAXIS = 116,
        IDC_LBL_ZMIN  = 117,
        IDC_EDT_ZMIN  = 118,
        IDC_LBL_ZMAX  = 119,
        IDC_EDT_ZMAX  = 120,
        IDC_LBL_TICKS = 121,
        IDC_EDT_TICKS = 122,
        IDC_GRP_SCOPE = 123,
        IDC_RAD_CUR   = 124,
        IDC_RAD_ALL   = 125,
        IDC_LBL_TTL   = 126,
        IDC_EDT_TTL   = 127,
        IDC_CHK_CONT  = 128,
        IDC_CHK_XYMARG = 129,
        IDC_CHK_CUTAWAY = 130
    };

    struct State {
        ViewPropsDlgParams* p;
    } st{ &p };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        auto sync_axis_enable = [dlg]() {
            const BOOL en = (::IsDlgButtonChecked(dlg, IDC_CHK_CAXIS) == BST_CHECKED) ? TRUE : FALSE;
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_ZMIN), en);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_ZMAX), en);
        };
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            dlg_detail::set_dlg_num(dlg, IDC_EDT_AMP, s->p->z_amp, 3);

            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_PAL);
            const bool en_ui = m11::i18n::IsEnglish();
            for (int i = 0; i < m11::lut::kPaletteCount; ++i) {
                std::wstring item = std::to_wstring(i) + L": " + m11::lut::GetPaletteName(i, en_ui);
                ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
            }
            int pal = (s->p->palette_idx >= 0 && s->p->palette_idx < m11::lut::kPaletteCount) ? s->p->palette_idx : 0;
            ::SendMessageW(cmb, CB_SETCURSEL, static_cast<WPARAM>(pal), 0);

            ::CheckDlgButton(dlg, IDC_CHK_INV,   s->p->pal_invert ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_WF,    s->p->wireframe ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_ORTHO, s->p->ortho_3d ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_CB,    s->p->show_colorbar_hist ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_CUR,   s->p->show_cursor ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_CONT,  s->p->show_contours_2d ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_XYMARG, s->p->show_xy_marginals_2d ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_CUTAWAY, s->p->cutaway_3d ? BST_CHECKED : BST_UNCHECKED);

            ::CheckDlgButton(dlg, IDC_CHK_CAXIS, s->p->use_custom_axis ? BST_CHECKED : BST_UNCHECKED);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ZMIN, s->p->axis_z_min, 3);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ZMAX, s->p->axis_z_max, 3);
            wchar_t tbuf[16]{};
            std::swprintf(tbuf, 16, L"%d", (std::clamp)(s->p->axis_xy_ticks, 2, 20));
            ::SetDlgItemTextW(dlg, IDC_EDT_TICKS, tbuf);
            sync_axis_enable();

            ::CheckRadioButton(dlg, IDC_RAD_CUR, IDC_RAD_ALL,
                               s->p->apply_current_frame_only ? IDC_RAD_CUR : IDC_RAD_ALL);
            ::SetDlgItemTextW(dlg, IDC_EDT_TTL, s->p->custom_title.c_str());
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (id >= IDC_PRE_08 && id <= IDC_PRE_40) {
                static constexpr double kAmps[4] = { 0.8, 1.4, 2.5, 4.0 };
                dlg_detail::set_dlg_num(dlg, IDC_EDT_AMP, kAmps[id - IDC_PRE_08], 2);
                return TRUE;
            }
            if (id == IDC_CHK_CAXIS) {
                sync_axis_enable();
                return TRUE;
            }
            if (id == IDOK) {
                double amp = 1.4;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_AMP, amp) || amp <= 0.0 || amp > 50.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"3D Z 放大倍率需在 (0, 50] 区间内。", L"3D Z amplification must be in (0, 50]."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_AMP));
                    return TRUE;
                }
                const bool use_ca = (::IsDlgButtonChecked(dlg, IDC_CHK_CAXIS) == BST_CHECKED);
                double zmin = s->p->axis_z_min, zmax = s->p->axis_z_max;
                if (use_ca) {
                    if (!dlg_detail::parse_double(dlg, IDC_EDT_ZMIN, zmin) ||
                        !dlg_detail::parse_double(dlg, IDC_EDT_ZMAX, zmax) || zmax <= zmin) {
                        dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"自定义 Z 轴范围要求 Z Max > Z Min。", L"Custom Z axis requires Z Max > Z Min."));
                        ::SetFocus(::GetDlgItem(dlg, IDC_EDT_ZMIN));
                        return TRUE;
                    }
                }
                double ticks_d = static_cast<double>(s->p->axis_xy_ticks);
                if (!dlg_detail::parse_double(dlg, IDC_EDT_TICKS, ticks_d) || ticks_d < 2.0 || ticks_d > 20.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"XY 轴刻度数需在 2 ~ 20 之间。", L"XY tick count must be between 2 and 20."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_TICKS));
                    return TRUE;
                }

                int pal = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PAL, CB_GETCURSEL, 0, 0));
                if (pal < 0 || pal >= m11::lut::kPaletteCount) pal = 0;
                s->p->z_amp = amp;
                s->p->palette_idx = pal;
                s->p->pal_invert = (::IsDlgButtonChecked(dlg, IDC_CHK_INV) == BST_CHECKED);
                s->p->wireframe = (::IsDlgButtonChecked(dlg, IDC_CHK_WF) == BST_CHECKED);
                s->p->ortho_3d = (::IsDlgButtonChecked(dlg, IDC_CHK_ORTHO) == BST_CHECKED);
                s->p->show_colorbar_hist = (::IsDlgButtonChecked(dlg, IDC_CHK_CB) == BST_CHECKED);
                s->p->show_cursor = (::IsDlgButtonChecked(dlg, IDC_CHK_CUR) == BST_CHECKED);
                s->p->show_contours_2d = (::IsDlgButtonChecked(dlg, IDC_CHK_CONT) == BST_CHECKED);
                s->p->show_xy_marginals_2d = (::IsDlgButtonChecked(dlg, IDC_CHK_XYMARG) == BST_CHECKED);
                s->p->cutaway_3d = (::IsDlgButtonChecked(dlg, IDC_CHK_CUTAWAY) == BST_CHECKED);
                s->p->use_custom_axis = use_ca;
                s->p->axis_z_min = zmin;
                s->p->axis_z_max = zmax;
                s->p->axis_xy_ticks = static_cast<int>(std::llround(ticks_d));
                s->p->apply_current_frame_only = (::IsDlgButtonChecked(dlg, IDC_RAD_CUR) == BST_CHECKED);
                s->p->custom_title = dlg_detail::get_dlg_text(dlg, IDC_EDT_TTL);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(2083u, L"X/Y/Z 轴的设置");
    title += dlg_detail::tr_ui(L" · 属性", L" \x00B7 Properties");
    dlg_detail::DlgBuilder db(title.c_str(), 284, 348);
    db.add_groupbox(IDC_GRP_3D, 10, 8, 264, 78, L"3D 渲染与案例调色板");
    db.add_label(IDC_LBL_AMP, 20, 24, 72, 12, L"3D Z 放大倍率:");
    db.add_edit(IDC_EDT_AMP,  96, 21, 52, 15);
    db.add_button(IDC_PRE_08, 156, 21, 24, 15, L"0.8", false, true);
    db.add_button(IDC_PRE_14, 182, 21, 24, 15, L"1.4");
    db.add_button(IDC_PRE_25, 208, 21, 24, 15, L"2.5");
    db.add_button(IDC_PRE_40, 234, 21, 24, 15, L"4.0");

    db.add_label(IDC_LBL_PAL, 20, 45, 72, 12, L"案例的调色板:");
    db.add_combo(IDC_CMB_PAL, 96, 42, 162, 96);
    db.add_checkbox(IDC_CHK_INV,   96, 64, 162, 13, L"反转色标 (反转颜色)", true);

    db.add_checkbox(IDC_CHK_WF,      12, 92,  260, 13, L"线框网格 (使用彩色网孔进行 3D 渲染)", true);
    db.add_checkbox(IDC_CHK_ORTHO,   12, 108, 260, 13, L"3D 正交投影 (关闭透视畸变，用于工程比对)", false);
    db.add_checkbox(IDC_CHK_CUTAWAY, 12, 124, 260, 13, L"3D 剖切截面", false);
    db.add_checkbox(IDC_CHK_CB,      12, 140, 260, 13, L"颜色标度直方图 (在 Z 轴颜色标度上显示柱状图)", false);
    db.add_checkbox(IDC_CHK_CUR,     12, 156, 260, 13, L"测量光标 (在研究中显示十字光标)", false);
    db.add_checkbox(IDC_CHK_CONT,    12, 172, 260, 13, L"2D 等高线叠加", false);
    db.add_checkbox(IDC_CHK_XYMARG,  12, 188, 260, 13, L"2D 正交双截面", false);

    db.add_groupbox(IDC_GRP_AXIS, 10, 206, 264, 58, L"X/Y/Z 坐标轴范围与刻度");
    db.add_checkbox(IDC_CHK_CAXIS, 20, 221, 132, 13, L"使用自定义 Z 轴范围 (µm)", true);
    db.add_label(IDC_LBL_TICKS, 160, 222, 56, 12, L"XY 轴刻度数:");
    db.add_edit(IDC_EDT_TICKS, 220, 219, 42, 15);
    db.add_label(IDC_LBL_ZMIN, 20, 242, 42, 12, L"Z Min:");
    db.add_edit(IDC_EDT_ZMIN,  64, 239, 68, 15);
    db.add_label(IDC_LBL_ZMAX, 146, 242, 42, 12, L"Z Max:");
    db.add_edit(IDC_EDT_ZMAX,  190, 239, 72, 15);

    db.add_groupbox(IDC_GRP_SCOPE, 10, 270, 264, 32, L"属性应用作用域");
    db.add_radio(IDC_RAD_CUR, 20, 284, 114, 13, L"仅应用到当前选中框架", true);
    db.add_radio(IDC_RAD_ALL, 140, 284, 126, 13, L"应用到本页所有同类型框架");

    db.add_label(IDC_LBL_TTL, 12, 310, 72, 12, L"自定义框标题:");
    db.add_edit(IDC_EDT_TTL,  86, 307, 188, 15);

    db.add_button(IDOK,     160, 326, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 220, 326, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 8. 报告标注编辑对话框 (IDD_CONTOUR_LABEL_TEXT = 10658)
// ============================================================================
inline bool ShowAnnotationDlg(CWnd* pParent, m11::DocAnnotation& ann) {
    enum {
        IDC_LBL_KIND = 101,
        IDC_CMB_KIND = 102,
        IDC_LBL_TXT  = 103,
        IDC_EDT_TXT  = 104,
        IDC_LBL_X    = 105,
        IDC_EDT_X    = 106,
        IDC_LBL_Y    = 107,
        IDC_EDT_Y    = 108,
        IDC_PRE_TL   = 109,
        IDC_PRE_TR   = 110,
        IDC_PRE_CTR  = 111,
        IDC_PRE_BL   = 112,
        IDC_LBL_COL  = 113,
        IDC_SWATCH   = 114,
        IDC_BTN_COL  = 115,
        IDC_COL_YEL  = 116,
        IDC_COL_BLU  = 117,
        IDC_COL_WHT  = 118
    };

    struct State {
        m11::DocAnnotation* ann;
        COLORREF col;
        COLORREF cust[16]{};
        int init_cidx;
        bool kind_touched;
    } st{ &ann, ann.bg_col, {}, 0, false };

    static constexpr int kAnnotKindMap[5] = { 0, 1, 2, 3, 10 };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_KIND);
            const bool en_ui = m11::i18n::IsEnglish();
            const wchar_t* kinds_zh[5] = {
                L"文本框 (带边框文本编辑框)",
                L"文本 (无背景透明文本框)",
                L"屏幕说明 (仅屏幕显示注释)",
                L"气泡 (评论气泡)",
                L"用户信息 (用户与文档注释)"
            };
            const wchar_t* kinds_en[5] = {
                L"Text Box (Framed)",
                L"Text (Transparent)",
                L"Screen Note (On-Screen Only)",
                L"Callout Bubble",
                L"User Info (Document Note)"
            };
            for (int i = 0; i < 5; ++i) {
                ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? kinds_en[i] : kinds_zh[i]));
            }
            int kidx = -1;
            for (int i = 0; i < 5; ++i) {
                if (s->ann->kind == kAnnotKindMap[i]) {
                    kidx = i;
                    break;
                }
            }
            if (kidx < 0) kidx = 0;
            s->init_cidx = kidx;
            s->kind_touched = false;
            ::SendMessageW(cmb, CB_SETCURSEL, static_cast<WPARAM>(kidx), 0);
            ::SetDlgItemTextW(dlg, IDC_EDT_TXT, s->ann->text.c_str());
            dlg_detail::set_dlg_num(dlg, IDC_EDT_X, s->ann->norm_x, 3);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_Y, s->ann->norm_y, 3);
            return TRUE;
        }
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lp);
            if (dis && dis->CtlID == IDC_SWATCH && s) {
                HBRUSH br = ::CreateSolidBrush(s->col);
                ::FillRect(dis->hDC, &dis->rcItem, br);
                ::DeleteObject(br);
                // Crisp 1px #64748B outer border so white / pale-yellow swatches stay visible in both themes
                HBRUSH fr = ::CreateSolidBrush(RGB(100, 116, 139));
                ::FrameRect(dis->hDC, &dis->rcItem, fr);
                ::DeleteObject(fr);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (id == IDC_CMB_KIND && code == CBN_SELCHANGE) {
                if (s) s->kind_touched = true;
                return TRUE;
            }
            if (id == IDC_PRE_TL || id == IDC_PRE_TR || id == IDC_PRE_CTR || id == IDC_PRE_BL) {
                static constexpr double kPx[4] = { 0.06, 0.58, 0.35, 0.06 };
                static constexpr double kPy[4] = { 0.08, 0.08, 0.45, 0.80 };
                int i = id - IDC_PRE_TL;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_X, kPx[i], 2);
                dlg_detail::set_dlg_num(dlg, IDC_EDT_Y, kPy[i], 2);
                return TRUE;
            }
            if (id == IDC_COL_YEL) {
                s->col = RGB(255, 250, 205);
                ::InvalidateRect(::GetDlgItem(dlg, IDC_SWATCH), nullptr, FALSE);
                return TRUE;
            }
            if (id == IDC_COL_BLU) {
                s->col = RGB(224, 242, 254);
                ::InvalidateRect(::GetDlgItem(dlg, IDC_SWATCH), nullptr, FALSE);
                return TRUE;
            }
            if (id == IDC_COL_WHT) {
                s->col = RGB(255, 255, 255);
                ::InvalidateRect(::GetDlgItem(dlg, IDC_SWATCH), nullptr, FALSE);
                return TRUE;
            }
            if (id == IDC_BTN_COL || id == IDC_SWATCH) {
                CHOOSECOLORW cc{};
                cc.lStructSize = sizeof(cc);
                cc.hwndOwner = dlg;
                cc.rgbResult = s->col;
                cc.lpCustColors = s->cust;
                cc.Flags = CC_FULLOPEN | CC_RGBINIT;
                if (::ChooseColorW(&cc)) {
                    s->col = cc.rgbResult;
                    ::InvalidateRect(::GetDlgItem(dlg, IDC_SWATCH), nullptr, FALSE);
                }
                return TRUE;
            }
            if (id == IDOK) {
                double nx = 0.55, ny = 0.08;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_X, nx) ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_Y, ny) ||
                    nx < 0.0 || nx > 1.0 || ny < 0.0 || ny > 1.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"归一化位置 X, Y 需在 [0.0, 1.0] 范围内。", L"Normalized X, Y position must be within [0.0, 1.0]."));
                    return TRUE;
                }
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_KIND, CB_GETCURSEL, 0, 0));
                if (sel >= 0 && sel < 5) {
                    bool was_mapped = false;
                    for (int k : kAnnotKindMap) {
                        if (s->ann->kind == k) {
                            was_mapped = true;
                            break;
                        }
                    }
                    if (was_mapped || s->kind_touched) {
                        s->ann->kind = kAnnotKindMap[sel];
                    }
                }
                s->ann->text = dlg_detail::get_dlg_text(dlg, IDC_EDT_TXT);
                s->ann->norm_x = static_cast<float>(nx);
                s->ann->norm_y = static_cast<float>(ny);
                s->ann->bg_col = s->col;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(10658u, L"编辑标签");
    dlg_detail::DlgBuilder db(title.c_str(), 268, 208);
    db.add_label(IDC_LBL_KIND, 12, 13, 46, 12, L"标注类型:");
    db.add_combo(IDC_CMB_KIND, 62, 10, 194, 96);

    db.add_label(IDC_LBL_TXT, 12, 33, 60, 12, L"标签文本:");
    db.add_multiline_edit(IDC_EDT_TXT, 12, 47, 244, 52);

    db.add_label(IDC_LBL_X, 12, 108, 52, 12, L"X 位置 (0-1):");
    db.add_edit(IDC_EDT_X,  66, 105, 50, 15);
    db.add_label(IDC_LBL_Y, 128, 108, 52, 12, L"Y 位置 (0-1):");
    db.add_edit(IDC_EDT_Y,  182, 105, 50, 15);

    db.add_button(IDC_PRE_TL,  66,  125, 40, 15, L"左上角", false, true);
    db.add_button(IDC_PRE_TR,  110, 125, 40, 15, L"右上角");
    db.add_button(IDC_PRE_CTR, 154, 125, 40, 15, L"居中");
    db.add_button(IDC_PRE_BL,  198, 125, 40, 15, L"左下角");

    db.add_label(IDC_LBL_COL, 12, 150, 48, 12, L"填充颜色:");
    db.add_ownerdraw_static(IDC_SWATCH, 66, 148, 28, 15, true);
    db.add_button(IDC_BTN_COL, 98,  148, 46, 15, L"颜色...", false, true);
    db.add_button(IDC_COL_YEL, 148, 148, 34, 15, L"便签黄");
    db.add_button(IDC_COL_BLU, 186, 148, 34, 15, L"浅蓝");
    db.add_button(IDC_COL_WHT, 224, 148, 32, 15, L"纯白");

    db.add_button(IDOK,     144, 182, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 202, 182, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 9. 公差限制与计算器对话框 (IDD_RESULTS_TOLERANCE_MANAGER = 10760 / 10787)
// ============================================================================
inline bool ShowToleranceCalcDlg(CWnd* pParent, ToleranceDlgParams& tol, const double params41[41]) {
    enum {
        IDC_CHK_EN   = 101,
        IDC_LBL_PAR  = 102,
        IDC_CMB_PAR  = 103,
        IDC_LBL_VAL  = 104,
        IDC_TXT_VAL  = 105,
        IDC_GRP_BND  = 106,
        IDC_LBL_MIN  = 107,
        IDC_EDT_MIN  = 108,
        IDC_LBL_MAX  = 109,
        IDC_EDT_MAX  = 110,
        IDC_LBL_PRE  = 111,
        IDC_PRE_10   = 112,
        IDC_PRE_20   = 113,
        IDC_PRE_02X  = 114,
        IDC_TXT_STAT = 115
    };

    struct State {
        ToleranceDlgParams* tol;
        const double* params41;
    } st{ &tol, params41 };

    struct Helper {
        static void refresh(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            int idx = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PAR, CB_GETCURSEL, 0, 0));
            if (idx < 0 || idx >= mt::kParamCount || !s->params41) {
                ::SetDlgItemTextW(dlg, IDC_TXT_VAL, L"--");
                ::SetDlgItemTextW(dlg, IDC_TXT_STAT, en_ui ? L"Status Preview: No parameter data" : L"判定预览: 无可用参数数据");
                return;
            }
            const wchar_t* zh_name = nullptr;
            const mt::ParamMeta& pm = mt::get_param_meta(idx, &zh_name);
            double cur = s->params41[idx];

            std::wstring val_str = dlg_detail::format_num(cur, 4);
            if (pm.unit && pm.unit[0] != L'\0' && std::wcscmp(pm.unit, L"-") != 0) {
                val_str += L" ";
                val_str += pm.unit;
            }
            ::SetDlgItemTextW(dlg, IDC_TXT_VAL, val_str.c_str());

            double vmin = 0.0, vmax = 0.0;
            bool en = (::IsDlgButtonChecked(dlg, IDC_CHK_EN) == BST_CHECKED);
            if (!en) {
                ::SetDlgItemTextW(dlg, IDC_TXT_STAT, en_ui ? L"Status Preview: Tolerance disabled" : L"判定预览: 公差限制未启用");
            } else if (!dlg_detail::parse_double(dlg, IDC_EDT_MIN, vmin) ||
                       !dlg_detail::parse_double(dlg, IDC_EDT_MAX, vmax) || vmin > vmax) {
                ::SetDlgItemTextW(dlg, IDC_TXT_STAT, en_ui ? L"Status Preview: Invalid limits (Low <= High required)" : L"判定预览: 定义的公差值不正确（需满足下限 ≤ 上限）");
            } else if (!std::isfinite(cur)) {
                ::SetDlgItemTextW(dlg, IDC_TXT_STAT, en_ui ? L"Status Preview: Current value is invalid" : L"判定预览: 当前参数值为无效值");
            } else if (cur >= vmin && cur <= vmax) {
                ::SetDlgItemTextW(dlg, IDC_TXT_STAT, en_ui ? L"Status Preview: PASS" : L"判定预览: 合格 (PASS)");
            } else {
                ::SetDlgItemTextW(dlg, IDC_TXT_STAT, en_ui ? L"Status Preview: FAIL (Out of tolerance)" : L"判定预览: 超差 (超出公差范围 FAIL)");
            }
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::CheckDlgButton(dlg, IDC_CHK_EN, s->tol->enabled ? BST_CHECKED : BST_UNCHECKED);

            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_PAR);
            const bool en_ui = m11::i18n::IsEnglish();
            for (int i = 0; i < mt::kParamCount; ++i) {
                const wchar_t* zh_name = nullptr;
                const mt::ParamMeta& pm = mt::get_param_meta(i, &zh_name);
                std::wstring line = pm.symbol ? pm.symbol : L"";
                const wchar_t* desc = en_ui ? pm.desc : zh_name;
                if (desc && desc[0] != L'\0') {
                    line += L"  ";
                    line += desc;
                }
                if (pm.unit && pm.unit[0] != L'\0' && std::wcscmp(pm.unit, L"-") != 0) {
                    line += L"  (";
                    line += pm.unit;
                    line += L")";
                }
                ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
            }
            int sel = (s->tol->param_idx >= 0 && s->tol->param_idx < mt::kParamCount) ? s->tol->param_idx : 0;
            ::SendMessageW(cmb, CB_SETCURSEL, static_cast<WPARAM>(sel), 0);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_MIN, s->tol->min_val, 4);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_MAX, s->tol->max_val, 4);
            Helper::refresh(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if ((id == IDC_CMB_PAR && code == CBN_SELCHANGE) ||
                ((id == IDC_EDT_MIN || id == IDC_EDT_MAX) && code == EN_CHANGE) ||
                id == IDC_CHK_EN) {
                if (s) Helper::refresh(dlg, s);
                return TRUE;
            }
            if (id == IDC_PRE_10 || id == IDC_PRE_20 || id == IDC_PRE_02X) {
                int idx = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PAR, CB_GETCURSEL, 0, 0));
                if (s && s->params41 && idx >= 0 && idx < mt::kParamCount) {
                    double cur = std::isfinite(s->params41[idx]) ? s->params41[idx] : 0.0;
                    double lo = 0.0, hi = 20.0;
                    if (id == IDC_PRE_10) {
                        lo = cur * 0.9;
                        hi = cur * 1.1;
                    } else if (id == IDC_PRE_20) {
                        lo = cur * 0.8;
                        hi = cur * 1.2;
                    } else {
                        lo = 0.0;
                        hi = (cur > 0.0) ? (cur * 2.0) : 10.0;
                    }
                    if (lo > hi) std::swap(lo, hi);
                    dlg_detail::set_dlg_num(dlg, IDC_EDT_MIN, lo, 4);
                    dlg_detail::set_dlg_num(dlg, IDC_EDT_MAX, hi, 4);
                    ::CheckDlgButton(dlg, IDC_CHK_EN, BST_CHECKED);
                    Helper::refresh(dlg, s);
                }
                return TRUE;
            }
            if (id == IDOK) {
                double vmin = 0.0, vmax = 20.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_MIN, vmin) ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_MAX, vmax)) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"定义的公差值不正确，请输入有效数字。", L"Invalid tolerance values; please enter valid numbers."));
                    return TRUE;
                }
                if (vmin > vmax) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"定义的公差值不正确：下限不能大于上限。", L"Invalid tolerance: Low limit cannot exceed High limit."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_MIN));
                    return TRUE;
                }
                int idx = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PAR, CB_GETCURSEL, 0, 0));
                if (idx < 0 || idx >= mt::kParamCount) idx = 0;
                s->tol->enabled = (::IsDlgButtonChecked(dlg, IDC_CHK_EN) == BST_CHECKED);
                s->tol->param_idx = idx;
                s->tol->min_val = vmin;
                s->tol->max_val = vmax;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(10760u, L"定义公差限制");
    title += dlg_detail::tr_ui(L" · ‘公差限制’管理器", L" \x00B7 Tolerance Manager");
    dlg_detail::DlgBuilder db(title.c_str(), 274, 182);
    db.add_checkbox(IDC_CHK_EN, 12, 10, 248, 13, L"在‘结果管理器’与报告中启用公差限制 (合格/超差)", true);

    db.add_label(IDC_LBL_PAR, 12, 31, 56, 12, L"监控参数 (41):");
    db.add_combo(IDC_CMB_PAR, 72, 28, 190, 150);

    db.add_label(IDC_LBL_VAL, 12, 50, 56, 12, L"实时测量值:");
    db.add_label(IDC_TXT_VAL, 72, 50, 190, 12, L"--");

    db.add_groupbox(IDC_GRP_BND, 10, 67, 254, 64, L"极限");
    db.add_label(IDC_LBL_MIN, 20, 84,  48, 12, L"下限:");
    db.add_edit(IDC_EDT_MIN,  70, 81,  68, 15);
    db.add_label(IDC_LBL_MAX, 148, 84, 34, 12, L"上限:");
    db.add_edit(IDC_EDT_MAX,  184, 81, 68, 15);

    db.add_label(IDC_LBL_PRE, 20, 107, 48, 12, L"快捷容差:");
    db.add_button(IDC_PRE_10,  70,  105, 56, 15, L"±10% 范围", false, true);
    db.add_button(IDC_PRE_20,  130, 105, 56, 15, L"±20% 范围");
    db.add_button(IDC_PRE_02X, 190, 105, 62, 15, L"0 ~ 2x 范围");

    db.add_label(IDC_TXT_STAT, 12, 137, 250, 12, L"判定预览: --");

    db.add_button(IDOK,     150, 156, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 210, 156, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 10a. 通用文本输入 / 重命名对话框 (IDD_RENAME_CURRENT_STUDIABLE = 10645)
// ============================================================================
inline bool ShowTextPromptDlg(CWnd* pParent, const wchar_t* title, const wchar_t* prompt, std::wstring& ioVal) {
    enum {
        IDC_LBL_PROMPT = 101,
        IDC_EDT_TEXT   = 102
    };

    struct State {
        const wchar_t* prompt;
        std::wstring* text;
    } st{ (prompt && prompt[0] != L'\0') ? prompt : dlg_detail::tr_ui(L"请输入文本内容:", L"Enter text:"), &ioVal };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::SetDlgItemTextW(dlg, IDC_LBL_PROMPT, s->prompt);
            HWND edt = ::GetDlgItem(dlg, IDC_EDT_TEXT);
            ::SetWindowTextW(edt, s->text->c_str());
            ::SetFocus(edt);
            ::SendMessageW(edt, EM_SETSEL, 0, -1);
            return FALSE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (id == IDOK) {
                *(s->text) = dlg_detail::get_dlg_text(dlg, IDC_EDT_TEXT);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring defTitle = dlg_detail::loc_dlg_title(10645u, L"重新命名当前案例");
    const wchar_t* cap = (title && title[0] != L'\0') ? title : defTitle.c_str();
    dlg_detail::DlgBuilder db(cap, 244, 88);
    db.add_label(IDC_LBL_PROMPT, 12, 12, 220, 13, L"");
    db.add_edit(IDC_EDT_TEXT,    12, 28, 220, 16);
    db.add_button(IDOK,     122, 60, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 182, 60, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 10b. MountainsLab(R) Premium 11 欢迎与模板启动模态框
// ============================================================================
inline bool ShowWelcomeTemplateDlg(CWnd* pParent,
                                   const std::vector<std::wstring>& recentSamples,
                                   int& outActionCmd) {
    enum {
        IDC_BANNER        = 101,
        IDC_GRP_ACTIONS   = 102,
        IDC_BTN_QUAD      = 103,
        IDC_BTN_SINGLE    = 104,
        IDC_BTN_DUAL      = 105,
        IDC_BTN_BLANK     = 106,
        IDC_BTN_OPEN_FILE = 107,
        IDC_BTN_STEP      = 108,
        IDC_BTN_WAVE      = 109,
        IDC_BTN_PILLARS   = 110,
        IDC_GRP_RECENT    = 111,
        IDC_LST_RECENT    = 112,
        IDC_BTN_OPEN_SEL  = 113,
        IDC_LBL_HINT      = 114
    };

    outActionCmd = 0;

    struct State {
        const std::vector<std::wstring>* samples;
        int* out_cmd;
    } st{ &recentSamples, &outActionCmd };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            HWND lst = ::GetDlgItem(dlg, IDC_LST_RECENT);
            if (s->samples && !s->samples->empty()) {
                for (std::size_t i = 0; i < s->samples->size(); ++i) {
                    const std::wstring label = dlg_detail::format_sample_list_row((*s->samples)[i]);
                    ::SendMessageW(lst, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
                }
                ::SendMessageW(lst, LB_SETCURSEL, 0, 0);
            } else {
                ::SendMessageW(
                    lst, LB_ADDSTRING, 0,
                    reinterpret_cast<LPARAM>(m11::i18n::IsEnglish()
                        ? L"(No recent samples — click left to load an example or open a file)"
                        : L"(暂无最近样本 — 请点击左侧加载示例或打开本地文件)"));
                ::EnableWindow(::GetDlgItem(dlg, IDC_BTN_OPEN_SEL), FALSE);
            }
            return TRUE;
        }
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lp);
            if (dis && dis->CtlID == IDC_BANNER) {
                dlg_detail::draw_welcome_banner(dis->hDC, dis->rcItem);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            auto finish_cmd = [&](int cmd) {
                if (s && s->out_cmd) *(s->out_cmd) = cmd;
                ::EndDialog(dlg, IDOK);
            };
            if (id == IDC_BTN_QUAD)      { finish_cmd(4005); return TRUE; }
            if (id == IDC_BTN_SINGLE)    { finish_cmd(4003); return TRUE; }
            if (id == IDC_BTN_DUAL)      { finish_cmd(4004); return TRUE; }
            if (id == IDC_BTN_BLANK)     { finish_cmd(4002); return TRUE; }
            if (id == IDC_BTN_OPEN_FILE) { finish_cmd(4006); return TRUE; }
            if (id == IDC_BTN_STEP)      { finish_cmd(4159); return TRUE; }
            if (id == IDC_BTN_WAVE)      { finish_cmd(4160); return TRUE; }
            if (id == IDC_BTN_PILLARS)   { finish_cmd(4161); return TRUE; }

            if (id == IDC_BTN_OPEN_SEL || id == IDOK || (id == IDC_LST_RECENT && code == LBN_DBLCLK)) {
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_RECENT, LB_GETCURSEL, 0, 0));
                if (s && s->samples && sel >= 0 && sel < static_cast<int>(s->samples->size())) {
                    finish_cmd(4900 + sel);
                    return TRUE;
                }
                if (id == IDOK) {
                    ::EndDialog(dlg, IDCANCEL);
                    return TRUE;
                }
                return TRUE;
            }
            if (id == IDCANCEL) {
                if (s && s->out_cmd) *(s->out_cmd) = 0;
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            if (s && s->out_cmd) *(s->out_cmd) = 0;
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"欢迎使用 MountainsLab\x00AE Premium 11 便携专业版 (VS2022 x64 Release 无锁版)", 404, 248);
    db.add_ownerdraw_static(IDC_BANNER, 0, 0, 404, 42, false);

    db.add_groupbox(IDC_GRP_ACTIONS, 10, 48, 178, 168, L"新建文档与加载样本");
    db.add_button(IDC_BTN_QUAD,      18, 63,  162, 18, L"四视图分析报告模板 (2D/3D/剖面/Abbott)", false, true);
    db.add_button(IDC_BTN_DUAL,      18, 84,  162, 17, L"双视图对比文档 (2D + 3D)");
    db.add_button(IDC_BTN_SINGLE,    18, 104, 162, 17, L"单页 / 单视图文档");
    db.add_button(IDC_BTN_BLANK,     18, 124, 162, 17, L"新建空白文档");
    db.add_button(IDC_BTN_OPEN_FILE, 18, 144, 162, 17, L"打开文件 (.sur / .pro / .txt)...");
    db.add_button(IDC_BTN_STEP,      18, 164, 162, 16, L"合成标准台阶样本");
    db.add_button(IDC_BTN_WAVE,      18, 182, 162, 16, L"校准轮廓波纹样本");
    db.add_button(IDC_BTN_PILLARS,   18, 200, 162, 14, L"合成微柱阵列表面");

    db.add_groupbox(IDC_GRP_RECENT, 196, 48, 198, 168, L"最近的文档与示例表面 (.sur / .pro)");
    db.add_listbox(IDC_LST_RECENT,  204, 63, 182, 126);
    db.add_button(IDC_BTN_OPEN_SEL, 204, 193, 182, 18, L"打开选中样本", true, true);

    db.add_label(IDC_LBL_HINT, 12, 224, 286, 12, L"提示：双击右侧列表中的任意样本即可直接载入表面并运行完整 41 项 ISO 分析。");
    db.add_button(IDCANCEL, 326, 221, 68, 18, L"关闭");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 11. 文档缩放对话框 (IDD_ZOOM_OF_THE_DOCUMENT = 1447)
// ============================================================================
inline bool ShowZoomDlg(CWnd* pParent, ZoomDlgParams& p) {
    enum {
        IDC_GRP_ZOOM   = 101,
        IDC_RAD_CUSTOM = 102,
        IDC_RAD_200    = 103,
        IDC_RAD_150    = 104,
        IDC_RAD_100    = 105,
        IDC_RAD_75     = 106,
        IDC_RAD_50     = 107,
        IDC_RAD_WHOLE  = 108,
        IDC_RAD_WIDTH  = 109,
        IDC_EDT_PCT    = 110,
        IDC_LBL_PCT    = 111,
        IDC_LBL_RANGE  = 112
    };

    struct State {
        ZoomDlgParams* p;
    } st{ &p };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        static constexpr double kModePcts[6] = { 100.0, 200.0, 150.0, 100.0, 75.0, 50.0 };
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            int m = (s->p->mode >= 0 && s->p->mode <= 7) ? s->p->mode : 0;
            ::CheckRadioButton(dlg, IDC_RAD_CUSTOM, IDC_RAD_WIDTH, IDC_RAD_CUSTOM + m);
            double pct = (s->p->custom_pct > 0.0) ? s->p->custom_pct : 100.0;
            if (m >= 1 && m <= 5) pct = kModePcts[m];
            dlg_detail::set_dlg_num(dlg, IDC_EDT_PCT, pct, 1);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_PCT), m == 0 ? TRUE : FALSE);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (id >= IDC_RAD_CUSTOM && id <= IDC_RAD_WIDTH) {
                int m = id - IDC_RAD_CUSTOM;
                ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_PCT), m == 0 ? TRUE : FALSE);
                if (m >= 1 && m <= 5) {
                    dlg_detail::set_dlg_num(dlg, IDC_EDT_PCT, kModePcts[m], 1);
                } else if (m == 0) {
                    HWND edt = ::GetDlgItem(dlg, IDC_EDT_PCT);
                    ::SetFocus(edt);
                    ::SendMessageW(edt, EM_SETSEL, 0, -1);
                }
                return TRUE;
            }
            if (id == IDOK) {
                int chosen = 0;
                for (int i = 0; i <= 7; ++i) {
                    if (::IsDlgButtonChecked(dlg, IDC_RAD_CUSTOM + i) == BST_CHECKED) {
                        chosen = i;
                        break;
                    }
                }
                if (chosen == 0) {
                    double pct = 100.0;
                    if (!dlg_detail::parse_double(dlg, IDC_EDT_PCT, pct) || pct < 25.0 || pct > 500.0) {
                        dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"自定义缩放比例需在 25% ~ 500% 范围内。", L"Custom zoom percentage must be within 25% ~ 500%."));
                        ::SetFocus(::GetDlgItem(dlg, IDC_EDT_PCT));
                        return TRUE;
                    }
                    s->p->custom_pct = pct;
                } else if (chosen >= 1 && chosen <= 5) {
                    s->p->custom_pct = kModePcts[chosen];
                }
                s->p->mode = chosen;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(1447u, L"缩放");
    dlg_detail::DlgBuilder db(title.c_str(), 218, 178);
    db.add_groupbox(IDC_GRP_ZOOM, 10, 8, 198, 134, L"缩放因子");
    db.add_radio(IDC_RAD_200,    22, 24,  94, 12, L"200%", true);
    db.add_radio(IDC_RAD_150,    22, 39,  94, 12, L"150%");
    db.add_radio(IDC_RAD_100,    22, 54,  94, 12, L"100%");
    db.add_radio(IDC_RAD_75,     22, 69,  94, 12, L"75%");
    db.add_radio(IDC_RAD_50,     22, 84,  94, 12, L"50%");
    db.add_radio(IDC_RAD_WHOLE,  22, 99,  140, 12, L"整个页面");
    db.add_radio(IDC_RAD_WIDTH,  22, 114, 140, 12, L"页面宽度");
    db.add_radio(IDC_RAD_CUSTOM, 122, 24, 58, 12, L"自定义：");
    db.add_edit(IDC_EDT_PCT,     122, 40, 48, 15, WS_GROUP);
    db.add_label(IDC_LBL_PCT,    174, 43, 18, 12, L"%");
    db.add_label(IDC_LBL_RANGE,  122, 60, 78, 28, L"范围: 25% ~ 500%\n(Ctrl+滚轮可实时缩放)");

    db.add_button(IDOK,     94,  152, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 154, 152, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 12. 页面大小与布局设置对话框 (IDD_PAGE_FORMAT_SELECTION = 10776)
// ============================================================================
inline bool ShowPageSetupDlg(CWnd* pParent, PageSetupDlgParams& p) {
    enum {
        IDC_GRP_PAPER  = 101,
        IDC_LBL_PAPER  = 102,
        IDC_CMB_PAPER  = 103,
        IDC_GRP_ORIENT = 104,
        IDC_RAD_PORT   = 105,
        IDC_RAD_LAND   = 106,
        IDC_GRP_GUIDES = 107,
        IDC_CHK_MARG   = 108,
        IDC_CHK_NONPR  = 109,
        IDC_CHK_SNAP   = 110
    };

    struct State {
        PageSetupDlgParams* p;
    } st{ &p };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_PAPER);
            const bool en_ui = m11::i18n::IsEnglish();
            const wchar_t* papers[4] = {
                L"A4 (210 × 297 mm)",
                L"A3 (297 × 420 mm)",
                L"Letter (215.9 × 279.4 mm)",
                en_ui ? L"16:9 Widescreen (338.7 × 190.5 mm)" : L"16:9 宽屏报告 (338.7 × 190.5 mm)"
            };
            for (const wchar_t* item : papers) {
                ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
            }
            const int psel = (s->p->paper_size >= 0 && s->p->paper_size < 4) ? s->p->paper_size : 0;
            ::SendMessageW(cmb, CB_SETCURSEL, static_cast<WPARAM>(psel), 0);

            ::CheckRadioButton(dlg, IDC_RAD_PORT, IDC_RAD_LAND,
                               s->p->landscape ? IDC_RAD_LAND : IDC_RAD_PORT);
            ::CheckDlgButton(dlg, IDC_CHK_MARG,  s->p->show_margins ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_NONPR, s->p->show_nonprint ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_SNAP,  s->p->snap_grid ? BST_CHECKED : BST_UNCHECKED);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (id == IDOK) {
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PAPER, CB_GETCURSEL, 0, 0));
                s->p->paper_size = (sel >= 0) ? sel : 0;
                s->p->landscape = (::IsDlgButtonChecked(dlg, IDC_RAD_LAND) == BST_CHECKED);
                s->p->show_margins = (::IsDlgButtonChecked(dlg, IDC_CHK_MARG) == BST_CHECKED);
                s->p->show_nonprint = (::IsDlgButtonChecked(dlg, IDC_CHK_NONPR) == BST_CHECKED);
                s->p->snap_grid = (::IsDlgButtonChecked(dlg, IDC_CHK_SNAP) == BST_CHECKED);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(10776u, L"页面大小选择");
    dlg_detail::DlgBuilder db(title.c_str(), 248, 180);
    db.add_groupbox(IDC_GRP_PAPER, 10, 8, 228, 36, L"使用纸张尺寸");
    db.add_label(IDC_LBL_PAPER, 20, 23, 52, 12, L"纸张大小:");
    db.add_combo(IDC_CMB_PAPER, 76, 20, 150, 60);

    db.add_groupbox(IDC_GRP_ORIENT, 10, 48, 228, 36, L"页面格式");
    db.add_radio(IDC_RAD_PORT, 20, 63, 96, 13, L"竖向 (Portrait)", true);
    db.add_radio(IDC_RAD_LAND, 126, 63, 100, 13, L"横向 (Landscape)");

    db.add_groupbox(IDC_GRP_GUIDES, 10, 88, 228, 58, L"边距与磁栅参考");
    db.add_checkbox(IDC_CHK_MARG,  20, 102, 206, 12, L"显示位置边距 (推荐工作区域边框)", true);
    db.add_checkbox(IDC_CHK_NONPR, 20, 116, 206, 12, L"显示非打印区域 (打印机出血参考)", false);
    db.add_checkbox(IDC_CHK_SNAP,  20, 130, 206, 12, L"磁栅 (框架移动/缩放吸附到 16px 网格)", false);

    db.add_button(IDOK,     124, 154, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 184, 154, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 13. 重采样对话框 (ID_OPERATORS_RESAMPLING = 63106)
// ============================================================================
inline bool ShowResampleDlg(CWnd* pParent, ResampleDlgParams& p) {
    enum {
        IDC_GRP_RES   = 101,
        IDC_LBL_SCALE = 102,
        IDC_EDT_SCALE = 103,
        IDC_LBL_RANGE = 104,
        IDC_LBL_PRE   = 105,
        IDC_PRE_025   = 106,
        IDC_PRE_05    = 107,
        IDC_PRE_15    = 108,
        IDC_PRE_20    = 109,
        IDC_LBL_PREV  = 110
    };

    struct State {
        ResampleDlgParams* p;
    } st{ &p };

    struct Helper {
        static void refresh(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            double sc = 0.5;
            if (!dlg_detail::parse_double(dlg, IDC_EDT_SCALE, sc)) {
                ::SetDlgItemTextW(dlg, IDC_LBL_PREV,
                                  en_ui ? L"Target Resolution: Enter valid factor (0.125 ~ 4.0)"
                                        : L"目标分辨率预览: 请输入有效缩放倍率 (0.125 ~ 4.0)");
                return;
            }
            double clamped = (std::clamp)(sc, 0.125, 4.0);
            int ox = (std::max)(1, s->p->orig_nx);
            int oy = (std::max)(1, s->p->orig_ny);
            int nx = (std::clamp)(static_cast<int>(std::lround(ox * clamped)), 8, 1024);
            int ny = (oy <= 1) ? 1 : (std::clamp)(static_cast<int>(std::lround(oy * clamped)), 8, 1024);
            wchar_t buf[160]{};
            std::swprintf(buf, 160,
                          en_ui ? L"Target Resolution: %d × %d pts  →  %d × %d pts"
                                : L"目标分辨率预览: %d × %d 点  →  %d × %d 点",
                          ox, oy, nx, ny);
            ::SetDlgItemTextW(dlg, IDC_LBL_PREV, buf);
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        static constexpr double kScales[4] = { 0.25, 0.5, 1.5, 2.0 };
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            double sc = (s->p->scale_factor > 0.0) ? s->p->scale_factor : 0.5;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SCALE, sc, 4);
            Helper::refresh(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (id == IDC_EDT_SCALE && code == EN_CHANGE && s) {
                Helper::refresh(dlg, s);
                return TRUE;
            }
            if (id >= IDC_PRE_025 && id <= IDC_PRE_20) {
                dlg_detail::set_dlg_num(dlg, IDC_EDT_SCALE, kScales[id - IDC_PRE_025], 2);
                if (s) Helper::refresh(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                double sc = 0.5;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_SCALE, sc) || sc < 0.125 || sc > 4.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"重采样缩放倍率需在 [0.125, 4.0] 范围内。", L"Resampling scale factor must be in [0.125, 4.0]."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_SCALE));
                    return TRUE;
                }
                s->p->scale_factor = sc;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(63106u, L"重新取样");
    dlg_detail::DlgBuilder db(title.c_str(), 256, 138);
    db.add_groupbox(IDC_GRP_RES, 10, 8, 236, 74, L"重采样空间分辨率缩放");
    db.add_label(IDC_LBL_SCALE, 20, 26, 56, 12, L"缩放倍率:");
    db.add_edit(IDC_EDT_SCALE,  80, 23, 86, 15);
    db.add_label(IDC_LBL_RANGE, 172, 26, 66, 12, L"× (0.125 ~ 4.0)");

    db.add_label(IDC_LBL_PRE, 20, 50, 48, 12, L"快捷预设:");
    db.add_button(IDC_PRE_025, 72,  48, 38, 16, L"0.25×", false, true);
    db.add_button(IDC_PRE_05,  114, 48, 38, 16, L"0.5×");
    db.add_button(IDC_PRE_15,  156, 48, 38, 16, L"1.5×");
    db.add_button(IDC_PRE_20,  198, 48, 38, 16, L"2.0×");

    db.add_label(IDC_LBL_PREV, 12, 90, 232, 13, L"目标分辨率预览: --");

    db.add_button(IDOK,     132, 112, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 192, 112, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 14. 提取区域 ROI 裁剪对话框 (ID_OPERATORS_ZOOM_PROFILE = 63155)
// ============================================================================
inline bool ShowExtractRoiDlg(CWnd* pParent, RoiDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_ROI  = 101,
        IDC_LBL_X0   = 102,
        IDC_EDT_X0   = 103,
        IDC_LBL_Y0   = 104,
        IDC_EDT_Y0   = 105,
        IDC_LBL_W    = 106,
        IDC_EDT_W    = 107,
        IDC_LBL_H    = 108,
        IDC_EDT_H    = 109,
        IDC_LBL_PRE  = 110,
        IDC_PRE_CTR  = 111,
        IDC_PRE_TRIM = 112,
        IDC_PRE_TL   = 113,
        IDC_LBL_PREV = 114
    };

    struct State {
        RoiDlgParams* p;
        RoiDlgParams cur;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
        bool syncing = false;
    } st{ &p, p, pPreviewGrid };

    struct Helper {
        static void sync_edits(HWND dlg, State* s) {
            s->syncing = true;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_X0, s->cur.x0_pct, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_Y0, s->cur.y0_pct, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_W,  s->cur.w_pct,  2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_H,  s->cur.h_pct,  2);
            s->syncing = false;
        }
        static void refresh(HWND dlg, State* s, bool from_edits) {
            const bool en_ui = m11::i18n::IsEnglish();
            double x0 = s->cur.x0_pct, y0 = s->cur.y0_pct, w = s->cur.w_pct, h = s->cur.h_pct;
            if (from_edits) {
                if (!dlg_detail::parse_double(dlg, IDC_EDT_X0, x0) ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_Y0, y0) ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_W,  w)  ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_H,  h)) {
                    ::SetDlgItemTextW(dlg, IDC_LBL_PREV,
                                      en_ui ? L"Crop Preview: Enter valid percentage values"
                                            : L"像素裁剪预览: 请输入有效的百分比数值");
                    return;
                }
                if (x0 < 0.0 || y0 < 0.0 || w <= 0.0 || h <= 0.0 ||
                    x0 + w > 100.0 + 1e-6 || y0 + h > 100.0 + 1e-6) {
                    ::SetDlgItemTextW(dlg, IDC_LBL_PREV,
                                      en_ui ? L"Crop Preview: Region out of bounds (Start + Size <= 100%)"
                                            : L"像素裁剪预览: 区域越界 (需满足起始+尺寸 ≤ 100%)");
                    return;
                }
                s->cur.x0_pct = x0;
                s->cur.y0_pct = y0;
                s->cur.w_pct  = (std::min)(w, 100.0 - x0);
                s->cur.h_pct  = (std::min)(h, 100.0 - y0);
            }

            int ox = (std::max)(1, s->cur.orig_nx);
            int oy = (std::max)(1, s->cur.orig_ny);
            int ix0 = (std::clamp)(static_cast<int>(std::floor(ox * s->cur.x0_pct / 100.0)), 0, ox - 1);
            int ix1 = (std::clamp)(static_cast<int>(std::ceil(ox * (s->cur.x0_pct + s->cur.w_pct) / 100.0)), ix0 + 1, ox);
            int iy0 = (oy <= 1) ? 0 : (std::clamp)(static_cast<int>(std::floor(oy * s->cur.y0_pct / 100.0)), 0, oy - 1);
            int iy1 = (oy <= 1) ? 1 : (std::clamp)(static_cast<int>(std::ceil(oy * (s->cur.y0_pct + s->cur.h_pct) / 100.0)), iy0 + 1, oy);
            wchar_t buf[160]{};
            std::swprintf(buf, 160,
                          en_ui ? L"Crop Preview: X[%d..%d], Y[%d..%d]  (%d × %d pts)"
                                : L"像素裁剪预览: X[%d..%d], Y[%d..%d]  (%d × %d 点)",
                          ix0, ix1, iy0, iy1, ix1 - ix0, iy1 - iy0);
            ::SetDlgItemTextW(dlg, IDC_LBL_PREV, buf);

            mt::OpRecord op;
            op.op_id = "extract_roi";
            op.label = L"Extract ROI preview";
            op.p1 = s->cur.x0_pct;
            op.p2 = s->cur.y0_pct;
            op.p3 = s->cur.w_pct;
            op.cutoff_um = s->cur.h_pct;
            s->preview.update_ops({ op });
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            Helper::sync_edits(dlg, s);
            s->preview.roi_mode = true;
            s->preview.p_roi = &s->cur;
            s->preview.on_roi_changed = [dlg, s]() {
                Helper::sync_edits(dlg, s);
                Helper::refresh(dlg, s, false);
            };
            s->preview.attach(dlg, s->grid);
            Helper::refresh(dlg, s, false);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (s && s->preview.handle_command(id)) {
                return TRUE;
            }
            if ((id >= IDC_EDT_X0 && id <= IDC_EDT_H) && code == EN_CHANGE && s && !s->syncing) {
                Helper::refresh(dlg, s, true);
                return TRUE;
            }
            if ((id == IDC_PRE_CTR || id == IDC_PRE_TRIM || id == IDC_PRE_TL) && s) {
                static constexpr double kX[3] = { 25.0, 10.0, 0.0 };
                static constexpr double kY[3] = { 25.0, 10.0, 0.0 };
                static constexpr double kW[3] = { 50.0, 80.0, 50.0 };
                static constexpr double kH[3] = { 50.0, 80.0, 50.0 };
                int i = id - IDC_PRE_CTR;
                s->cur.x0_pct = kX[i];
                s->cur.y0_pct = kY[i];
                s->cur.w_pct  = kW[i];
                s->cur.h_pct  = kH[i];
                Helper::sync_edits(dlg, s);
                Helper::refresh(dlg, s, false);
                return TRUE;
            }
            if (id == IDOK && s) {
                double x0 = 25.0, y0 = 25.0, w = 50.0, h = 50.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_X0, x0) ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_Y0, y0) ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_W,  w)  ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_H,  h)) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请输入有效的 ROI 百分比坐标与尺寸。", L"Please enter valid ROI percentage coordinates and size."));
                    return TRUE;
                }
                if (x0 < 0.0 || y0 < 0.0 || w <= 0.0 || h <= 0.0 ||
                    x0 + w > 100.0 + 1e-6 || y0 + h > 100.0 + 1e-6) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"ROI 区域需满足 0 ≤ X,Y 且 X+宽度 ≤ 100%, Y+高度 ≤ 100%。", L"ROI must satisfy 0 <= X,Y and X+W <= 100%, Y+H <= 100%."));
                    return TRUE;
                }
                s->p->x0_pct = x0;
                s->p->y0_pct = y0;
                s->p->w_pct  = (std::min)(w, 100.0 - x0);
                s->p->h_pct  = (std::min)(h, 100.0 - y0);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->preview.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(63155u, L"提取区域");
    title += dlg_detail::tr_ui(L" (ROI 感兴趣区域)", L" (ROI)");
    dlg_detail::DlgBuilder db(title.c_str(), 496, 242);
    db.add_groupbox(IDC_GRP_ROI, 10, 8, 238, 104, L"提取区域范围 (%) — 可在右图直接拖拽绿框");
    db.add_label(IDC_LBL_X0, 18,  28, 46, 12, L"起始 X (%):");
    db.add_edit(IDC_EDT_X0,  66,  25, 50, 15);
    db.add_label(IDC_LBL_Y0, 126, 28, 46, 12, L"起始 Y (%):");
    db.add_edit(IDC_EDT_Y0,  174, 25, 50, 15);

    db.add_label(IDC_LBL_W,  18,  52, 46, 12, L"宽度 W (%):");
    db.add_edit(IDC_EDT_W,   66,  49, 50, 15);
    db.add_label(IDC_LBL_H,  126, 52, 46, 12, L"高度 H (%):");
    db.add_edit(IDC_EDT_H,   174, 49, 50, 15);

    db.add_label(IDC_LBL_PRE, 18, 80, 44, 12, L"快捷预设:");
    db.add_button(IDC_PRE_CTR,  66,  78, 52, 16, L"中心 50%", false, true);
    db.add_button(IDC_PRE_TRIM, 122, 78, 56, 16, L"去边缘 10%");
    db.add_button(IDC_PRE_TL,   182, 78, 52, 16, L"左上象限");

    db.add_label(IDC_LBL_PREV, 12, 122, 234, 24, L"像素裁剪预览: --");

    dlg_detail::add_preview_pane_controls(db, 256, 8, 230, 206);

    db.add_button(IDOK,     370, 218, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 430, 218, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 15. 尖端反褶积对话框 (ID_OPERATORS_TIP_DECONVOLUTION = 63166)
// ============================================================================
inline bool ShowTipDeconvDlg(CWnd* pParent, TipDeconvDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_TIP  = 101,
        IDC_RAD_SPH  = 102,
        IDC_RAD_CON  = 103,
        IDC_LBL_RAD  = 104,
        IDC_EDT_RAD  = 105,
        IDC_LBL_RU   = 106,
        IDC_SLD_RAD  = 107,
        IDC_LBL_ANG  = 108,
        IDC_EDT_ANG  = 109,
        IDC_LBL_AU   = 110,
        IDC_LBL_PRE  = 111,
        IDC_PRE_AFM  = 112,
        IDC_PRE_ST2  = 113,
        IDC_PRE_ST5  = 114
    };

    struct State {
        TipDeconvDlgParams* p;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
        bool syncing = false;
    } st{ &p, pPreviewGrid };

    struct Helper {
        static int rad_to_pos(double r) {
            return (std::clamp)(static_cast<int>(std::llround(r * 10.0)), 1, 100);
        }
        static void refresh_preview(HWND dlg, State* s) {
            if (!s) return;
            double r = 2.0, ang = 35.0;
            if (!dlg_detail::parse_double(dlg, IDC_EDT_RAD, r) || r <= 0.0) return;
            const bool is_con = (::IsDlgButtonChecked(dlg, IDC_RAD_CON) == BST_CHECKED);
            if (!dlg_detail::parse_double(dlg, IDC_EDT_ANG, ang) || ang <= 0.0 || ang >= 89.0) ang = 35.0;
            mt::OpRecord op;
            op.op_id = "tip_deconv";
            op.label = L"Tip deconv preview";
            op.p1 = r;
            op.p2 = ang;
            op.flag1 = is_con;
            s->preview.update_ops({ op });
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::CheckRadioButton(dlg, IDC_RAD_SPH, IDC_RAD_CON,
                               s->p->conical ? IDC_RAD_CON : IDC_RAD_SPH);
            const double r0 = (s->p->radius_um > 0.0) ? s->p->radius_um : 2.0;
            ::SendDlgItemMessageW(dlg, IDC_SLD_RAD, TBM_SETRANGE, FALSE, MAKELPARAM(1, 100));
            ::SendDlgItemMessageW(dlg, IDC_SLD_RAD, TBM_SETTICFREQ, 10, 0);
            dlg_detail::sync_trackbar_to_edit(dlg, IDC_SLD_RAD, IDC_EDT_RAD, r0, 4,
                                              Helper::rad_to_pos(r0), s->syncing);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ANG, s->p->half_angle_deg > 0.0 ? s->p->half_angle_deg : 35.0, 2);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_ANG), s->p->conical ? TRUE : FALSE);
            s->preview.attach(dlg, s->grid);
            Helper::refresh_preview(dlg, s);
            return TRUE;
        }
        case WM_HSCROLL: {
            if (s && !s->syncing && reinterpret_cast<HWND>(lp) == ::GetDlgItem(dlg, IDC_SLD_RAD)) {
                const int pos = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_RAD, TBM_GETPOS, 0, 0));
                const double r = pos / 10.0;
                s->syncing = true;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_RAD, r, 2);
                s->syncing = false;
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (s && s->preview.handle_command(id)) {
                return TRUE;
            }
            if (id == IDC_RAD_SPH || id == IDC_RAD_CON) {
                BOOL is_con = (::IsDlgButtonChecked(dlg, IDC_RAD_CON) == BST_CHECKED) ? TRUE : FALSE;
                ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_ANG), is_con);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDC_EDT_RAD && code == EN_CHANGE && s && !s->syncing) {
                double r = 0.0;
                if (dlg_detail::parse_double(dlg, IDC_EDT_RAD, r) && r > 0.0) {
                    s->syncing = true;
                    ::SendDlgItemMessageW(dlg, IDC_SLD_RAD, TBM_SETPOS, TRUE,
                                          static_cast<LPARAM>(Helper::rad_to_pos(r)));
                    s->syncing = false;
                    Helper::refresh_preview(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_EDT_ANG && code == EN_CHANGE && s) {
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if ((id == IDC_PRE_AFM || id == IDC_PRE_ST2 || id == IDC_PRE_ST5) && s) {
                static constexpr double kRad[3] = { 0.02, 2.0, 5.0 };
                static constexpr double kAng[3] = { 18.0, 35.0, 45.0 };
                int i = id - IDC_PRE_AFM;
                dlg_detail::sync_trackbar_to_edit(dlg, IDC_SLD_RAD, IDC_EDT_RAD, kRad[i], 3,
                                                  Helper::rad_to_pos(kRad[i]), s->syncing);
                dlg_detail::set_dlg_num(dlg, IDC_EDT_ANG, kAng[i], 1);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                double r = 2.0, ang = 35.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_RAD, r) || r <= 0.0 || r > 500.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请输入有效的针尖半径 R (0 < R ≤ 500 µm)。", L"Please enter a valid tip radius R (0 < R <= 500 µm)."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_RAD));
                    return TRUE;
                }
                bool is_con = (::IsDlgButtonChecked(dlg, IDC_RAD_CON) == BST_CHECKED);
                if (!dlg_detail::parse_double(dlg, IDC_EDT_ANG, ang) || ang <= 0.0 || ang >= 89.0) {
                    if (is_con) {
                        dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"圆锥半锥角需在 (0°, 89°) 区间内。", L"Conical half-angle must be within (0°, 89°)."));
                        ::SetFocus(::GetDlgItem(dlg, IDC_EDT_ANG));
                        return TRUE;
                    }
                    ang = 35.0;
                }
                s->p->conical = is_con;
                s->p->radius_um = r;
                s->p->half_angle_deg = ang;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->preview.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(63166u, L"尖端反褶积");
    dlg_detail::DlgBuilder db(title.c_str(), 496, 242);
    db.add_groupbox(IDC_GRP_TIP, 10, 8, 238, 46, L"探针针尖几何模型");
    db.add_radio(IDC_RAD_SPH, 20, 22, 220, 13, L"球形探针 (Spherical Tip — 接触式触针/球形针尖)", true);
    db.add_radio(IDC_RAD_CON, 20, 37, 220, 13, L"圆锥探针 (锥体球形 Conispherical)");

    db.add_label(IDC_LBL_RAD, 12, 63, 74, 12, L"针尖半径 R (µm):");
    db.add_edit(IDC_EDT_RAD,  90, 60, 84, 15);
    db.add_label(IDC_LBL_RU,  180, 63, 36, 12, L"µm");
    db.add_trackbar(IDC_SLD_RAD, 12, 79, 234, 18);

    db.add_label(IDC_LBL_ANG, 12, 105, 74, 12, L"半锥角 (°):");
    db.add_edit(IDC_EDT_ANG,  90, 102, 84, 15);
    db.add_label(IDC_LBL_AU,  180, 105, 66, 12, L"° (圆锥有效)");

    db.add_label(IDC_LBL_PRE, 12, 130, 44, 12, L"标准探针:");
    db.add_button(IDC_PRE_AFM, 58,  128, 56, 16, L"0.02 µm AFM", false, true);
    db.add_button(IDC_PRE_ST2, 118, 128, 58, 16, L"2.0 µm 触针");
    db.add_button(IDC_PRE_ST5, 180, 128, 66, 16, L"5.0 µm 标准触针");

    dlg_detail::add_preview_pane_controls(db, 256, 8, 230, 206);

    db.add_button(IDOK,     370, 218, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 430, 218, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 16. 形态学滤波对话框 (ID_OPERATORS_MORPHOLOGICAL_FILTERING = 63148)
// ============================================================================
inline bool ShowMorphFilterDlg(CWnd* pParent, MorphFilterDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_MORPH = 101,
        IDC_RAD_OPEN  = 102,
        IDC_RAD_CLOSE = 103,
        IDC_LBL_RAD   = 104,
        IDC_EDT_RAD   = 105,
        IDC_LBL_UNIT  = 106,
        IDC_SLD_RAD   = 107,
        IDC_LBL_PRE   = 108,
        IDC_PRE_1     = 109,
        IDC_PRE_2     = 110,
        IDC_PRE_3     = 111,
        IDC_PRE_5     = 112
    };

    struct State {
        MorphFilterDlgParams* p;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
        bool syncing = false;
    } st{ &p, pPreviewGrid };

    struct Helper {
        static void refresh_preview(HWND dlg, State* s) {
            if (!s) return;
            double r = 2.0;
            if (!dlg_detail::parse_double(dlg, IDC_EDT_RAD, r) || r < 1.0 || r > 8.0) return;
            mt::OpRecord op;
            op.op_id = (::IsDlgButtonChecked(dlg, IDC_RAD_CLOSE) == BST_CHECKED) ? "morph_close" : "morph_open";
            op.label = L"Morph preview";
            op.p1 = r;
            s->preview.update_ops({ op });
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::CheckRadioButton(dlg, IDC_RAD_OPEN, IDC_RAD_CLOSE,
                               s->p->is_closing ? IDC_RAD_CLOSE : IDC_RAD_OPEN);
            double r = (s->p->radius_px >= 1.0 && s->p->radius_px <= 8.0) ? s->p->radius_px : 2.0;
            ::SendDlgItemMessageW(dlg, IDC_SLD_RAD, TBM_SETRANGE, FALSE, MAKELPARAM(1, 8));
            ::SendDlgItemMessageW(dlg, IDC_SLD_RAD, TBM_SETTICFREQ, 1, 0);
            dlg_detail::sync_trackbar_to_edit(dlg, IDC_SLD_RAD, IDC_EDT_RAD, r, 1,
                                              (std::clamp)(static_cast<int>(std::llround(r)), 1, 8), s->syncing);
            s->preview.attach(dlg, s->grid);
            Helper::refresh_preview(dlg, s);
            return TRUE;
        }
        case WM_HSCROLL: {
            if (s && !s->syncing && reinterpret_cast<HWND>(lp) == ::GetDlgItem(dlg, IDC_SLD_RAD)) {
                const int pos = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_RAD, TBM_GETPOS, 0, 0));
                s->syncing = true;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_RAD, static_cast<double>(pos), 0);
                s->syncing = false;
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (s && s->preview.handle_command(id)) {
                return TRUE;
            }
            if ((id == IDC_RAD_OPEN || id == IDC_RAD_CLOSE) && s) {
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDC_EDT_RAD && code == EN_CHANGE && s && !s->syncing) {
                double r = 2.0;
                if (dlg_detail::parse_double(dlg, IDC_EDT_RAD, r) && r >= 1.0 && r <= 8.0) {
                    s->syncing = true;
                    ::SendDlgItemMessageW(dlg, IDC_SLD_RAD, TBM_SETPOS, TRUE,
                                          static_cast<LPARAM>(std::llround(r)));
                    s->syncing = false;
                    Helper::refresh_preview(dlg, s);
                }
                return TRUE;
            }
            if (id >= IDC_PRE_1 && id <= IDC_PRE_5 && s) {
                static constexpr double kR[4] = { 1.0, 2.0, 3.0, 5.0 };
                double r = kR[id - IDC_PRE_1];
                dlg_detail::sync_trackbar_to_edit(dlg, IDC_SLD_RAD, IDC_EDT_RAD, r, 0,
                                                  static_cast<int>(r), s->syncing);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                double r = 2.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_RAD, r) || r < 1.0 || r > 8.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"圆盘结构元半径需在 [1, 8] 像素范围内。", L"Disk structuring radius must be within [1, 8] px."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_RAD));
                    return TRUE;
                }
                s->p->is_closing = (::IsDlgButtonChecked(dlg, IDC_RAD_CLOSE) == BST_CHECKED);
                s->p->radius_px = r;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->preview.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(63148u, L"形态滤波");
    dlg_detail::DlgBuilder db(title.c_str(), 496, 242);
    db.add_groupbox(IDC_GRP_MORPH, 10, 8, 238, 48, L"形态学运算类型");
    db.add_radio(IDC_RAD_OPEN,  20, 23, 220, 13, L"形态学开运算 (Opening — 腐蚀后膨胀，消除尖峰)", true);
    db.add_radio(IDC_RAD_CLOSE, 20, 39, 220, 13, L"形态学闭运算 (Closing — 膨胀后腐蚀，填充凹谷)");

    db.add_label(IDC_LBL_RAD,  12, 66, 76, 12, L"圆盘结构元半径:");
    db.add_edit(IDC_EDT_RAD,   92, 63, 84, 15);
    db.add_label(IDC_LBL_UNIT, 182, 66, 48, 12, L"px (1 ~ 8)");
    db.add_trackbar(IDC_SLD_RAD, 12, 83, 234, 18);

    db.add_label(IDC_LBL_PRE, 12, 110, 44, 12, L"半径预设:");
    db.add_button(IDC_PRE_1, 60,  108, 42, 16, L"1 px", false, true);
    db.add_button(IDC_PRE_2, 106, 108, 42, 16, L"2 px");
    db.add_button(IDC_PRE_3, 152, 108, 42, 16, L"3 px");
    db.add_button(IDC_PRE_5, 198, 108, 42, 16, L"5 px");

    dlg_detail::add_preview_pane_controls(db, 256, 8, 230, 206);

    db.add_button(IDOK,     370, 218, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 430, 218, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 17. ISO 带通滤波对话框 (IDD_OP_SURFACE_BANDPASS_FILTERING = 10917)
// ============================================================================
inline bool ShowBandpassDlg(CWnd* pParent, BandpassDlgParams& p, const mt::StudiableGrid* pPreviewGrid = nullptr) {
    enum {
        IDC_GRP_BP  = 101,
        IDC_LBL_S   = 102,
        IDC_EDT_S   = 103,
        IDC_LBL_SU  = 104,
        IDC_LBL_C   = 105,
        IDC_EDT_C   = 106,
        IDC_LBL_CU  = 107,
        IDC_LBL_PRE = 108,
        IDC_PRE_1   = 109,
        IDC_PRE_2   = 110,
        IDC_PRE_3   = 111,
        IDC_PRE_4   = 112
    };

    struct State {
        BandpassDlgParams* p;
        const mt::StudiableGrid* grid;
        dlg_detail::LivePreviewCtrl preview;
    } st{ &p, pPreviewGrid };

    struct Helper {
        static void refresh_preview(HWND dlg, State* s) {
            if (!s) return;
            double ls = 8.0, lc = 80.0;
            if (!dlg_detail::parse_double(dlg, IDC_EDT_S, ls) ||
                !dlg_detail::parse_double(dlg, IDC_EDT_C, lc)) return;
            if (ls <= 0.0 || ls >= lc) return;
            mt::OpRecord op;
            op.op_id = "bandpass_iso";
            op.label = L"ISO Bandpass preview";
            op.p1 = ls;
            op.p2 = lc;
            s->preview.update_ops({ op });
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            dlg_detail::set_dlg_num(dlg, IDC_EDT_S, s->p->short_cutoff_um > 0.0 ? s->p->short_cutoff_um : 8.0, 3);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_C, s->p->long_cutoff_um > 0.0 ? s->p->long_cutoff_um : 80.0, 3);
            s->preview.attach(dlg, s->grid);
            Helper::refresh_preview(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (s && s->preview.handle_command(id)) {
                return TRUE;
            }
            if ((id == IDC_EDT_S || id == IDC_EDT_C) && code == EN_CHANGE && s) {
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id >= IDC_PRE_1 && id <= IDC_PRE_4 && s) {
                static constexpr double kLs[4] = { 2.5, 8.0, 25.0, 80.0 };
                static constexpr double kLc[4] = { 25.0, 80.0, 250.0, 800.0 };
                int i = id - IDC_PRE_1;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_S, kLs[i], 1);
                dlg_detail::set_dlg_num(dlg, IDC_EDT_C, kLc[i], 1);
                Helper::refresh_preview(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                double ls = 8.0, lc = 80.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_S, ls) ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_C, lc)) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请输入有效的截止波长 λs 与 λc (µm)。", L"Please enter valid cutoff wavelengths λs and λc (µm)."));
                    return TRUE;
                }
                if (ls <= 0.0 || ls >= lc) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"必须满足 0 < 短波截止 λs < 长波截止 λc。", L"Must satisfy 0 < Short cutoff λs < Long cutoff λc."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_EDT_S));
                    return TRUE;
                }
                s->p->short_cutoff_um = ls;
                s->p->long_cutoff_um = lc;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->preview.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(10917u, L"表面带通滤波");
    dlg_detail::DlgBuilder db(title.c_str(), 496, 242);
    db.add_groupbox(IDC_GRP_BP, 10, 8, 238, 66, L"ISO 16610-61 双高斯带通区间 W(λs) - W(λc)");
    db.add_label(IDC_LBL_S,  18, 26, 78, 12, L"短波截止 λs (µm):");
    db.add_edit(IDC_EDT_S,   100, 23, 92, 15);
    db.add_label(IDC_LBL_SU, 198, 26, 28, 12, L"µm");

    db.add_label(IDC_LBL_C,  18, 48, 78, 12, L"长波截止 λc (µm):");
    db.add_edit(IDC_EDT_C,   100, 45, 92, 15);
    db.add_label(IDC_LBL_CU, 198, 48, 28, 12, L"µm");

    db.add_label(IDC_LBL_PRE, 12, 86, 44, 12, L"标准频带:");
    db.add_button(IDC_PRE_1, 58,  84, 42, 16, L"2.5~25", false, true);
    db.add_button(IDC_PRE_2, 104, 84, 42, 16, L"8~80");
    db.add_button(IDC_PRE_3, 150, 84, 46, 16, L"25~250");
    db.add_button(IDC_PRE_4, 200, 84, 46, 16, L"80~800");

    dlg_detail::add_preview_pane_controls(db, 256, 8, 230, 206);

    db.add_button(IDOK,     370, 218, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 430, 218, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 18. 数学运算与表面变换对话框 (ID_OPERATORS_SPECTRUM_DIVISION = 63455)
// ============================================================================
inline bool ShowMathTransformDlg(CWnd* pParent, MathTransformDlgParams& p) {
    enum {
        IDC_GRP_MATH = 101,
        IDC_RAD_SQ   = 102,
        IDC_RAD_GRAD = 103,
        IDC_RAD_LOG  = 104,
        IDC_RAD_NORM = 105
    };

    struct State {
        MathTransformDlgParams* p;
    } st{ &p };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            int m = (s->p->mode >= 0 && s->p->mode <= 3) ? s->p->mode : 1;
            ::CheckRadioButton(dlg, IDC_RAD_SQ, IDC_RAD_NORM, IDC_RAD_SQ + m);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (id == IDOK) {
                int m = 1;
                for (int i = 0; i < 4; ++i) {
                    if (::IsDlgButtonChecked(dlg, IDC_RAD_SQ + i) == BST_CHECKED) {
                        m = i;
                        break;
                    }
                }
                s->p->mode = m;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"数学运算与表面变换", 244, 126);
    db.add_groupbox(IDC_GRP_MATH, 10, 8, 224, 80, L"点对点数学运算模式");
    db.add_radio(IDC_RAD_SQ,   20, 23, 204, 13, L"0: 高度平方 z² (能量分布放大)", true);
    db.add_radio(IDC_RAD_GRAD, 20, 39, 204, 13, L"1: 表面梯度幅值 |∇z| (局部斜率特征)");
    db.add_radio(IDC_RAD_LOG,  20, 55, 204, 13, L"2: 对数增强 ln(1 + |z - zmin|)");
    db.add_radio(IDC_RAD_NORM, 20, 71, 204, 13, L"3: 线性归一化 [0, 1]");

    db.add_button(IDOK,     120, 98, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 180, 98, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 19. 案例材料重命名与属性对话框 (IDD_RENAME_CURRENT_STUDIABLE / 40026)
// ============================================================================
inline bool ShowRenameStudiableDlg(CWnd* pParent, std::wstring& inOutName) {
    std::wstring title = dlg_detail::loc_dlg_title(10645u, L"重新命名当前案例");
    std::wstring candidate = inOutName;
    if (!ShowTextPromptDlg(pParent, title.c_str(),
                           dlg_detail::tr_ui(L"为当前案例材料定义新名称:", L"Enter new name for studiable:"),
                           candidate)) {
        return false;
    }
    candidate = dlg_detail::trim_wstr(candidate);
    if (candidate.empty()) {
        dlg_detail::warn_msg(dlg_detail::safe_parent_hwnd(pParent),
                             dlg_detail::tr_ui(L"案例材料名称不能为空。", L"Studiable name cannot be empty."));
        return false;
    }
    inOutName = std::move(candidate);
    return true;
}

inline bool ShowStudiablePropsDlg(CWnd* pParent, StudiablePropsDlgParams& p, bool readOnlyDeviceInfo) {
    enum {
        IDC_GRP_META = 101,
        IDC_LBL_NAME = 102,
        IDC_EDT_NAME = 103,
        IDC_LBL_FILE = 104,
        IDC_EDT_FILE = 105,
        IDC_LBL_PTS  = 106,
        IDC_TXT_PTS  = 107,
        IDC_LBL_SZ   = 108,
        IDC_TXT_SZ   = 109,
        IDC_LBL_ZMM  = 110,
        IDC_TXT_ZMM  = 111,
        IDC_LBL_NMP  = 112,
        IDC_TXT_NMP  = 113,
        IDC_GRP_CAL  = 114,
        IDC_LBL_DX   = 115,
        IDC_EDT_DX   = 116,
        IDC_LBL_DY   = 117,
        IDC_EDT_DY   = 118,
        IDC_LBL_ZS   = 119,
        IDC_EDT_ZS   = 120
    };

    struct State {
        StudiablePropsDlgParams* p;
        bool ro;
    } st{ &p, readOnlyDeviceInfo };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            const bool en_ui = m11::i18n::IsEnglish();
            ::SetDlgItemTextW(dlg, IDC_EDT_NAME, s->p->name.c_str());
            ::SetDlgItemTextW(dlg, IDC_EDT_FILE, s->p->filepath.empty()
                ? (en_ui ? L"(Synthetic / In-Memory Studiable)" : L"(合成/内存案例材料)")
                : s->p->filepath.c_str());

            wchar_t buf[160]{};
            std::swprintf(buf, 160, en_ui ? L"%d × %d pts" : L"%d × %d 点", s->p->nx, s->p->ny);
            ::SetDlgItemTextW(dlg, IDC_TXT_PTS, buf);

            double sx = s->p->nx * s->p->dx_um;
            double sy = s->p->ny * s->p->dy_um;
            std::swprintf(buf, 160, L"%.3f × %.3f µm", sx, sy);
            ::SetDlgItemTextW(dlg, IDC_TXT_SZ, buf);

            std::swprintf(buf, 160, L"%.4f ~ %.4f µm (ΔZ = %.4f µm)",
                          s->p->z_min, s->p->z_max, s->p->z_max - s->p->z_min);
            ::SetDlgItemTextW(dlg, IDC_TXT_ZMM, buf);

            int total = (std::max)(1, s->p->nx * s->p->ny);
            std::swprintf(buf, 160, en_ui ? L"%d pts (%.2f%%)" : L"%d 点 (%.2f%%)",
                          s->p->nmp_count, 100.0 * s->p->nmp_count / total);
            ::SetDlgItemTextW(dlg, IDC_TXT_NMP, buf);

            dlg_detail::set_dlg_num(dlg, IDC_EDT_DX, s->p->dx_um, 4);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_DY, s->p->dy_um, 4);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ZS, s->p->z_scale, 4);

            if (s->ro) {
                ::SendDlgItemMessageW(dlg, IDC_EDT_NAME, EM_SETREADONLY, TRUE, 0);
                ::SendDlgItemMessageW(dlg, IDC_EDT_DX,   EM_SETREADONLY, TRUE, 0);
                ::SendDlgItemMessageW(dlg, IDC_EDT_DY,   EM_SETREADONLY, TRUE, 0);
                ::SendDlgItemMessageW(dlg, IDC_EDT_ZS,   EM_SETREADONLY, TRUE, 0);
            }
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (id == IDOK) {
                if (!s->ro) {
                    std::wstring nm = dlg_detail::trim_wstr(dlg_detail::get_dlg_text(dlg, IDC_EDT_NAME));
                    double dx = 1.0, dy = 1.0, zs = 1.0;
                    if (nm.empty()) {
                        dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"案例材料名称不能为空。", L"Studiable name cannot be empty."));
                        ::SetFocus(::GetDlgItem(dlg, IDC_EDT_NAME));
                        return TRUE;
                    }
                    if (!dlg_detail::parse_double(dlg, IDC_EDT_DX, dx) || dx <= 0.0 ||
                        !dlg_detail::parse_double(dlg, IDC_EDT_DY, dy) || dy <= 0.0) {
                        dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"横向步长 dx, dy (µm) 必须大于 0。", L"Lateral steps dx, dy (µm) must be > 0."));
                        return TRUE;
                    }
                    if (!dlg_detail::parse_double(dlg, IDC_EDT_ZS, zs) || zs == 0.0) {
                        dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"Z 轴比例因子不能为 0。", L"Z scale factor cannot be 0."));
                        ::SetFocus(::GetDlgItem(dlg, IDC_EDT_ZS));
                        return TRUE;
                    }
                    s->p->name = std::move(nm);
                    s->p->dx_um = dx;
                    s->p->dy_um = dy;
                    s->p->z_scale = zs;
                }
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    const wchar_t* title = readOnlyDeviceInfo
        ? dlg_detail::tr_ui(L"设备采集与案例材料信息", L"Device Acquisition & Studiable Information")
        : dlg_detail::tr_ui(L"案例材料信息 — 编辑属性", L"Studiable Properties — Edit");
    dlg_detail::DlgBuilder db(title, 276, 206);
    db.add_groupbox(IDC_GRP_META, 10, 8, 256, 102, L"案例材料基本信息");
    db.add_label(IDC_LBL_NAME, 20, 23, 50, 12, L"名称:");
    db.add_edit(IDC_EDT_NAME,  74, 20, 182, 15);
    db.add_label(IDC_LBL_FILE, 20, 41, 50, 12, L"源文件:");
    db.add_edit(IDC_EDT_FILE,  74, 38, 182, 15, ES_READONLY);

    db.add_label(IDC_LBL_PTS, 20, 60, 50, 12, L"网格点数:");
    db.add_label(IDC_TXT_PTS, 74, 60, 182, 12, L"--");
    db.add_label(IDC_LBL_SZ,  20, 74, 50, 12, L"物理尺寸:");
    db.add_label(IDC_TXT_SZ,  74, 74, 182, 12, L"--");
    db.add_label(IDC_LBL_ZMM, 20, 88, 50, 12, L"Z 高度范围:");
    db.add_label(IDC_TXT_ZMM, 74, 88, 182, 12, L"--");

    db.add_groupbox(IDC_GRP_CAL, 10, 114, 256, 62, L"采样步长与校准参数");
    db.add_label(IDC_LBL_DX,  20, 130, 56, 12, L"步长 dx (µm):");
    db.add_edit(IDC_EDT_DX,   78, 127, 52, 15);
    db.add_label(IDC_LBL_DY,  140, 130, 56, 12, L"步长 dy (µm):");
    db.add_edit(IDC_EDT_DY,   198, 127, 58, 15);

    db.add_label(IDC_LBL_ZS,  20, 152, 56, 12, L"Z 校准系数:");
    db.add_edit(IDC_EDT_ZS,   78, 149, 52, 15);
    db.add_label(IDC_LBL_NMP, 140, 152, 46, 12, L"未测点 NMP:");
    db.add_label(IDC_TXT_NMP, 188, 152, 70, 12, L"--");

    if (readOnlyDeviceInfo) {
        db.add_button(IDOK, 212, 182, 54, 18, L"关闭", true, true);
    } else {
        db.add_button(IDOK,     152, 182, 54, 18, L"确定", true, true);
        db.add_button(IDCANCEL, 212, 182, 54, 18, L"取消");
    }

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 20. 单结果公式计算器对话框 (IDD_SINGLE_RESULT_CALCULATOR = 10899 / 63099)
//     稳定控件 ID:
//       IDC_CALC_NAME     = 3201 (变量名称编辑框)
//       IDC_CALC_UNIT     = 3202 (输出单位编辑框)
//       IDC_CALC_EXPR     = 3203 (公式表达式编辑框)
//       IDC_CALC_PREVIEW  = 3204 (实时求值结果/错误预览标签)
//       IDC_CALC_EVAL_BTN = 3205 ([立即求值]按钮)
//       3210..3219               (10个快捷插入ISO符号按钮: Sa, Sq, Sz, Sp, Sv, Sdr, Sdq, Sk, Str, Ra)
// ============================================================================
inline bool ShowResultCalculatorDlg(CWnd* pParent,
                                    ResultCalcDlgParams& p,
                                    const double all41[41],
                                    const std::vector<mt::CustomUserVar>& existingVars) {
    enum : WORD {
        IDC_CALC_NAME     = 3201,
        IDC_CALC_UNIT     = 3202,
        IDC_CALC_EXPR     = 3203,
        IDC_CALC_PREVIEW  = 3204,
        IDC_CALC_EVAL_BTN = 3205,
        IDC_CALC_SYM_BASE = 3210  // 3210..3219
    };

    enum {
        IDC_GRP_SET   = 3101,
        IDC_LBL_NAME  = 3102,
        IDC_LBL_UNIT  = 3103,
        IDC_LBL_EXPR  = 3104,
        IDC_LBL_SYMS  = 3105,
        IDC_GRP_OUT   = 3106,
        IDC_LBL_HELP  = 3107
    };

    struct State {
        ResultCalcDlgParams* p;
        const double* all41;
        const std::vector<mt::CustomUserVar>* existing;
    } st{ &p, all41, &existingVars };

    struct Helper {
        static bool eval_and_show(HWND dlg, State* s, double& out_val) {
            const bool en_ui = m11::i18n::IsEnglish();
            std::wstring expr = dlg_detail::get_dlg_text(dlg, IDC_CALC_EXPR);
            std::wstring unit = dlg_detail::trim_wstr(dlg_detail::get_dlg_text(dlg, IDC_CALC_UNIT));
            std::wstring err;
            static const std::vector<mt::CustomUserVar> kEmptyVars;
            const auto& vars = s->existing ? *(s->existing) : kEmptyVars;
            double dummy41[41]{};
            const double* arr = s->all41 ? s->all41 : dummy41;
            if (mt::eval_result_expression(expr, arr, vars, out_val, err)) {
                std::wstring msg = (en_ui ? L"Result: " : L"求值结果: ") + dlg_detail::format_num(out_val, 5);
                if (!unit.empty() && unit != L"-") {
                    msg += L" " + unit;
                }
                ::SetDlgItemTextW(dlg, IDC_CALC_PREVIEW, msg.c_str());
                return true;
            }
            if (err.empty()) err = en_ui ? L"Invalid formula" : L"公式无效";
            std::wstring msg = (en_ui ? L"Expr Error: " : L"表达式错误: ") + err;
            ::SetDlgItemTextW(dlg, IDC_CALC_PREVIEW, msg.c_str());
            return false;
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::SetDlgItemTextW(dlg, IDC_CALC_NAME, s->p->var_name.c_str());
            ::SetDlgItemTextW(dlg, IDC_CALC_UNIT, s->p->unit.c_str());
            ::SetDlgItemTextW(dlg, IDC_CALC_EXPR, s->p->expr.c_str());
            double v = 0.0;
            Helper::eval_and_show(dlg, s, v);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if ((id == IDC_CALC_EXPR || id == IDC_CALC_UNIT) && code == EN_CHANGE && s) {
                double v = 0.0;
                Helper::eval_and_show(dlg, s, v);
                return TRUE;
            }
            if (id == IDC_CALC_EVAL_BTN && s) {
                double v = 0.0;
                Helper::eval_and_show(dlg, s, v);
                return TRUE;
            }
            if (id >= IDC_CALC_SYM_BASE && id < IDC_CALC_SYM_BASE + 10) {
                const wchar_t* sym = dlg_detail::kResultCalcQuickSyms[id - IDC_CALC_SYM_BASE];
                HWND edt = ::GetDlgItem(dlg, IDC_CALC_EXPR);
                ::SetFocus(edt);
                ::SendMessageW(edt, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(sym));
                if (s) {
                    double v = 0.0;
                    Helper::eval_and_show(dlg, s, v);
                }
                return TRUE;
            }
            if (id == IDOK) {
                std::wstring nm = dlg_detail::trim_wstr(dlg_detail::get_dlg_text(dlg, IDC_CALC_NAME));
                if (nm.empty()) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请输入非空的自定义变量名称。", L"Please enter a non-empty variable name."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_CALC_NAME));
                    return TRUE;
                }
                double val = 0.0;
                if (!Helper::eval_and_show(dlg, s, val)) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"公式表达式求值失败，请检查语法、参数符号或除零错误。", L"Formula evaluation failed; check syntax, parameter names, or division by zero."));
                    ::SetFocus(::GetDlgItem(dlg, IDC_CALC_EXPR));
                    return TRUE;
                }
                s->p->var_name = std::move(nm);
                s->p->unit = dlg_detail::trim_wstr(dlg_detail::get_dlg_text(dlg, IDC_CALC_UNIT));
                s->p->expr = dlg_detail::trim_wstr(dlg_detail::get_dlg_text(dlg, IDC_CALC_EXPR));
                s->p->result_val = val;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_dlg_title(10899u, L"单个结果计算器");
    dlg_detail::DlgBuilder db(title.c_str(), 296, 206);
    db.add_groupbox(IDC_GRP_SET, 10, 8, 276, 128, L"计算器设置");
    db.add_label(IDC_LBL_NAME, 20, 25, 42, 12, L"名称:");
    db.add_edit(IDC_CALC_NAME, 66, 22, 110, 15);
    db.add_label(IDC_LBL_UNIT, 186, 25, 28, 12, L"单位:");
    db.add_edit(IDC_CALC_UNIT, 218, 22, 58, 15);

    db.add_label(IDC_LBL_EXPR, 20, 46, 42, 12, L"公式:");
    db.add_edit(IDC_CALC_EXPR, 66, 43, 210, 16);

    db.add_label(IDC_LBL_SYMS, 20, 68, 42, 12, L"快捷插入:");
    for (int i = 0; i < 5; ++i) {
        db.add_button(static_cast<WORD>(IDC_CALC_SYM_BASE + i),
                      static_cast<short>(66 + i * 42), 65, 39, 16, dlg_detail::kResultCalcQuickSyms[i], false, i == 0);
    }
    for (int i = 5; i < 10; ++i) {
        db.add_button(static_cast<WORD>(IDC_CALC_SYM_BASE + i),
                      static_cast<short>(66 + (i - 5) * 42), 84, 39, 16, dlg_detail::kResultCalcQuickSyms[i], false, false);
    }

    db.add_label(IDC_LBL_HELP, 20, 107, 256, 24,
                 dlg_detail::tr_ui(
                     L"支持运算: + - * / ^ ( )，函数: sqrt, abs, log, log10, exp, sin, cos, min, max\n"
                     L"可直接引用全部 41 项 ISO 参数 (Sa..Spc) 与已添加的自定义变量。",
                     L"Operators: + - * / ^ ( ), Functions: sqrt, abs, log, log10, exp, sin, cos, min, max\n"
                     L"Reference any of the 41 ISO parameters (Sa..Spc) and custom variables."));

    db.add_groupbox(IDC_GRP_OUT, 10, 140, 276, 34, L"输出结果");
    db.add_label(IDC_CALC_PREVIEW, 20, 155, 198, 13, L"求值结果: --");
    db.add_button(IDC_CALC_EVAL_BTN, 224, 152, 52, 16, L"立即求值", false, true);

    db.add_button(IDOK,     138, 180, 86, 18, L"添加到结果管理器", true, true);
    db.add_button(IDCANCEL, 230, 180, 56, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 21. 便携专业版：本地计算引擎与可解耦模块状态对话框
// ============================================================================
struct PortableEngineStatusInfo {
    const mt::CppRefDll* cpp_dll = nullptr;
    const mt::StudiableGrid* grid = nullptr;
    std::wstring gl_info;
    std::wstring mre_media_path;
};

inline INT_PTR ShowPortableEngineStatusDlg(CWnd* pParent, const PortableEngineStatusInfo& info) {
    enum {
        IDC_LBL_HDR = 3301,
        IDC_EDT_LOG = 3302
    };

    const std::wstring exeDir = m11::portable::ResolveExeDir();
    const std::wstring mrePath = info.mre_media_path.empty()
        ? m11::portable::ResolveAssetPath(L"MRE.media")
        : info.mre_media_path;
    const bool mreExists = m11::portable::FileExistsW(mrePath);

    const bool en_ui = m11::i18n::IsEnglish();
    std::wostringstream ws;
    if (en_ui) {
        ws << L"MountainsLab\x00AE Premium 11 Portable (VS2022 x64 Release, Lock-Free)\r\n"
           << L"Exe Directory (<exe_dir>): " << (exeDir.empty() ? L"(current)" : exeDir) << L"\r\n\r\n";

        ws << L"[1] Local Metrology Math Library (mountains_cpp_ref.dll)\r\n";
        if (info.cpp_dll) {
            ws << L"  Path: " << (info.cpp_dll->dll_path.empty() ? L"(exe_dir\\mountains_cpp_ref.dll)" : info.cpp_dll->dll_path) << L"\r\n"
               << L"  Status: " << (info.cpp_dll->ready() ? L"Ready (ISO 25178 / 4287 / 16610 bound)" : L"Not loaded (using native C++ built-in core)") << L"\r\n\r\n";
        } else {
            ws << L"  Status: Built-in Native C++17 Metrology Engine Ready\r\n\r\n";
        }

        ws << L"[2] Pure C++ Binary .sur / DSCOMPRESSED Reader\r\n"
           << L"  Decoder: Native C++ SURF1 / DSCOMPRESSED (RFC-1951 inflate), zero external deps\r\n";
        if (info.grid && !info.grid->empty()) {
            double zmin = 0.0, zmax = 0.0;
            int nmp = 0;
            bool first = true;
            for (double z : info.grid->z_um) {
                if (!std::isfinite(z)) { ++nmp; continue; }
                if (first) { zmin = zmax = z; first = false; }
                else { if (z < zmin) zmin = z; if (z > zmax) zmax = z; }
            }
            ws << L"  Active Studiable: " << (info.grid->name.empty() ? L"(Untitled)" : info.grid->name)
               << L" | " << info.grid->nx << L" x " << info.grid->ny << L" pts"
               << L" | dx=" << info.grid->dx_um << L" µm, dy=" << info.grid->dy_um << L" µm\r\n"
               << L"  Z Range: [" << zmin << L", " << zmax << L"] µm | NMP=" << nmp << L"\r\n\r\n";
        } else {
            ws << L"  Active Studiable: None loaded\r\n\r\n";
        }

        ws << L"[3] OpenGL 3.3 / MRE.media Hardware 3D Pipeline\r\n"
           << L"  MRE.media: " << mrePath << L" (" << (mreExists ? L"Present" : L"Using built-in GLSL fallback") << L")\r\n"
           << L"  GL Status: " << (info.gl_info.empty() ? L"OpenGL Pipeline Ready" : info.gl_info) << L"\r\n\r\n";

        ws << L"[4] Native Metrology Extension Engines (100% Lock-Free C++17)\r\n"
           << L"  • Lead / Twist 2D Helix & Periodic Texture FFT (m11::lead)\r\n"
           << L"  • Shell CAD Freeform Mesh 6-DOF ICP Deviation (m11::shellcad)\r\n"
           << L"  • MountainsSEM\x00AE 4-Quad BSE 3D & Colorization (m11::sem)\r\n"
           << L"  • MountainsSPIP\x00AE AFM Force Curve & Fiber Topology (m11::spip)\r\n\r\n";

        ws << L"[5] VC143 x64 Release Runtime Isolation\r\n"
           << L"  Runtime: Clean VC143 x64 Release (mfc140u.dll / vcruntime140.dll)\r\n"
           << L"  Portability: Zero trial components, zero debug CRT, zero registry dependencies";
    } else {
        ws << L"MountainsLab\x00AE Premium 11 便携专业版 (VS2022 x64 Release 无锁版)\r\n"
           << L"运行目录 (<exe_dir>): " << (exeDir.empty() ? L"(当前目录)" : exeDir) << L"\r\n\r\n";

        ws << L"[1] 本地计量数学库 (mountains_cpp_ref.dll)\r\n";
        if (info.cpp_dll) {
            ws << L"  路径: " << (info.cpp_dll->dll_path.empty() ? L"(exe_dir\\mountains_cpp_ref.dll)" : info.cpp_dll->dll_path) << L"\r\n"
               << L"  状态: " << (info.cpp_dll->ready() ? L"就绪 (ISO 25178 / 4287 / 16610 导出已绑定)" : L"未加载 (使用纯 C++ 内置算法)") << L"\r\n\r\n";
        } else {
            ws << L"  状态: 内置纯 C++17 计量引擎就绪\r\n\r\n";
        }

        ws << L"[2] 纯 C++ 二进制 .sur / DSCOMPRESSED 读取器\r\n"
           << L"  解码器: 原生 C++ SURF1 / DSCOMPRESSED (RFC-1951 inflate)，零外部依赖\r\n";
        if (info.grid && !info.grid->empty()) {
            double zmin = 0.0, zmax = 0.0;
            int nmp = 0;
            bool first = true;
            for (double z : info.grid->z_um) {
                if (!std::isfinite(z)) { ++nmp; continue; }
                if (first) { zmin = zmax = z; first = false; }
                else { if (z < zmin) zmin = z; if (z > zmax) zmax = z; }
            }
            ws << L"  当前案例: " << (info.grid->name.empty() ? L"(未命名)" : info.grid->name)
               << L" | " << info.grid->nx << L" x " << info.grid->ny << L" 点"
               << L" | dx=" << info.grid->dx_um << L" µm, dy=" << info.grid->dy_um << L" µm\r\n"
               << L"  高度范围: [" << zmin << L", " << zmax << L"] µm | NMP=" << nmp << L"\r\n\r\n";
        } else {
            ws << L"  当前案例: 尚未载入表面\r\n\r\n";
        }

        ws << L"[3] OpenGL 3.3 / MRE.media 硬件三维渲染管线\r\n"
           << L"  MRE.media: " << mrePath << L" (" << (mreExists ? L"存在" : L"使用内置 GLSL 回退") << L")\r\n"
           << L"  GL 状态: " << (info.gl_info.empty() ? L"OpenGL 渲染管线就绪" : info.gl_info) << L"\r\n\r\n";

        ws << L"[4] 原生计量扩展引擎 (100% Lock-Free Native C++17)\r\n"
           << L"  • Lead / Twist 2D 导程与周期纹理 FFT 分析 (m11::lead)\r\n"
           << L"  • Shell CAD 自由曲面网格 6-DOF ICP 形态偏差比对 (m11::shellcad)\r\n"
           << L"  • MountainsSEM\x00AE 四象限 BSE 3D 重建与多相伪彩着色 (m11::sem)\r\n"
           << L"  • MountainsSPIP\x00AE AFM 力曲线压痕与纳米纤维拓扑分析 (m11::spip)\r\n\r\n";

        ws << L"[5] VC143 x64 Release 运行时隔离\r\n"
           << L"  运行时: 纯净 VC143 x64 Release (mfc140u.dll / vcruntime140.dll)\r\n"
           << L"  独立性: 零第三方试用组件、零调试运行时、零外部安装路径依赖、永久无锁运行";
    }

    struct State {
        std::wstring text;
    } st{ ws.str() };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG:
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::SetDlgItemTextW(dlg, IDC_EDT_LOG, s->text.c_str());
            return TRUE;
        case WM_COMMAND:
            if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) {
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDOK);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"MountainsLab\x00AE Premium 11 便携专业版 — 本地引擎与模块状态", 396, 280);
    db.add_label(IDC_LBL_HDR, 10, 8, 376, 12, L"全部本地可解耦计量引擎、渲染资源与 VC143 Release 运行时自检状态：");
    db.add_multiline_readonly_edit(IDC_EDT_LOG, 10, 22, 376, 228);
    db.add_button(IDOK, 330, 256, 56, 18, L"关闭", true, true);

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
}

inline INT_PTR ShowPortableEngineStatusDlg(CWnd* pParent,
                                           const mt::CppRefDll& cppDll,
                                           const mt::StudiableGrid& grid,
                                           const std::wstring& glInfo,
                                           const std::wstring& mreMediaPath = L"") {
    PortableEngineStatusInfo info;
    info.cpp_dll = &cppDll;
    info.grid = &grid;
    info.gl_info = glInfo;
    info.mre_media_path = mreMediaPath;
    return ShowPortableEngineStatusDlg(pParent, info);
}

// ============================================================================
// 22. 便携专业版：关于对话框 (无任何试用/授权弹窗文案)
// ============================================================================
inline void ShowPortableAboutDlg(CWnd* pParent) {
    enum {
        IDC_BANNER  = 3401,
        IDC_TXT_INF = 3402
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        switch (msg) {
        case WM_INITDIALOG:
            ::SetDlgItemTextW(
                dlg,
                IDC_TXT_INF,
                m11::i18n::IsEnglish()
                    ? L"Edition: MountainsLab\x00AE Premium 11 Portable (VS2022 x64 Release, Lock-Free)\r\n"
                      L"Architecture: Native MFC (CMFCRibbonBar / CDockablePane) + VC143 x64 Release\r\n"
                      L"Compute Core: Native C++17 Engine (41+ ISO 25178 / 4287 / 16610 Parameters)\r\n"
                      L"Formats: Pure C++ .sur / .pro / .mnt / .spm / .vk4 / .opd / .stl / PDF & PNG\r\n"
                      L"3D Engine: OpenGL 3.3 MRE Phong Pipeline + Vector Annotations & A4 Reports\r\n"
                      L"Deployment: Zero-install standalone portable directory, permanently unlocked."
                    : L"版本: MountainsLab\x00AE Premium 11 便携专业版 (VS2022 x64 Release 无锁版)\r\n"
                      L"架构: 标准 Microsoft MFC (CMFCRibbonBar / CDockablePane) + VC143 x64 Release\r\n"
                      L"计量内核: mountains_cpp_ref.dll (41 项 ISO 25178 / 4287 / 16610 参数)\r\n"
                      L"格式支持: 纯 C++ 二进制 .sur (SURF1 / DSCOMPRESSED) / .pro / ASCII / 高分 PDF & PNG\r\n"
                      L"三维渲染: OpenGL 3.3 MRE.media Phong 着色管线 + 矢量标注与多页 A4 报告系统\r\n"
                      L"部署特性: 单目录便携运行，零外部安装路径依赖，永久免授权无锁使用。");
            return TRUE;
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lp);
            if (dis && dis->CtlID == IDC_BANNER) {
                dlg_detail::draw_welcome_banner(dis->hDC, dis->rcItem);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND:
            if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) {
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDOK);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"关于 MountainsLab\x00AE Premium 11 便携专业版", 356, 174);
    db.add_ownerdraw_static(IDC_BANNER, 0, 0, 356, 42, false);
    db.add_multiline_readonly_edit(IDC_TXT_INF, 12, 50, 332, 92);
    db.add_button(IDOK, 290, 148, 54, 18, L"确定", true, true);
    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, 0);
}

// ============================================================================
// 23. 便携专业版：零污染本地 MRU (%LOCALAPPDATA%) 与 Backstage 文件中心
// ============================================================================
namespace dlg_detail {

inline std::wstring mru_trim_path(std::wstring p) {
    while (!p.empty() && (p.front() == L' ' || p.front() == L'\t' || p.front() == L'\r' || p.front() == L'\n')) {
        p.erase(p.begin());
    }
    while (!p.empty() && (p.back() == L' ' || p.back() == L'\t' || p.back() == L'\r' || p.back() == L'\n')) {
        p.pop_back();
    }
    if (p.size() >= 2 && p.front() == L'"' && p.back() == L'"') {
        p = p.substr(1, p.size() - 2);
    }
    return p;
}

inline bool mru_equals_icase(const std::wstring& a, const std::wstring& b) {
    if (a.size() != b.size()) return false;
    return ::CompareStringOrdinal(a.c_str(), static_cast<int>(a.size()),
                                  b.c_str(), static_cast<int>(b.size()), TRUE) == CSTR_EQUAL;
}

inline bool mru_ensure_dir_exists(const std::wstring& dir) {
    if (dir.empty()) return false;
    std::wstring clean = dir;
    while (!clean.empty() && (clean.back() == L'\\' || clean.back() == L'/')) {
        clean.pop_back();
    }
    if (clean.empty()) return false;
    DWORD attr = ::GetFileAttributesW(clean.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) return true;

    std::size_t pos = 0;
    if (clean.size() >= 2 && clean[1] == L':') pos = 3;
    else if (clean.size() >= 2 && clean[0] == L'\\' && clean[1] == L'\\') pos = 2;

    for (std::size_t i = pos; i <= clean.size(); ++i) {
        if (i == clean.size() || clean[i] == L'\\' || clean[i] == L'/') {
            std::wstring sub = clean.substr(0, i);
            if (!sub.empty() && !(sub.size() == 2 && sub[1] == L':')) {
                ::CreateDirectoryW(sub.c_str(), nullptr);
            }
        }
    }
    attr = ::GetFileAttributesW(clean.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

} // namespace dlg_detail

inline std::wstring GetPortableMruDir(const wchar_t* overrideDir = nullptr) {
    if (overrideDir && overrideDir[0] != L'\0') {
        std::wstring d(overrideDir);
        while (!d.empty() && (d.back() == L'\\' || d.back() == L'/')) d.pop_back();
        if (!d.empty()) return d;
    }
    wchar_t buf[1024]{};
    DWORD n = ::GetEnvironmentVariableW(L"LOCALAPPDATA", buf, 1024);
    if (n > 0 && n < 1024) {
        std::wstring base(buf, n);
        while (!base.empty() && (base.back() == L'\\' || base.back() == L'/')) base.pop_back();
        return base + L"\\MountainsLab11_Portable";
    }
    n = ::GetEnvironmentVariableW(L"USERPROFILE", buf, 1024);
    if (n > 0 && n < 1024) {
        std::wstring base(buf, n);
        while (!base.empty() && (base.back() == L'\\' || base.back() == L'/')) base.pop_back();
        return base + L"\\AppData\\Local\\MountainsLab11_Portable";
    }
    n = ::GetTempPathW(1024, buf);
    std::wstring base(buf, n);
    while (!base.empty() && (base.back() == L'\\' || base.back() == L'/')) base.pop_back();
    return base + L"\\MountainsLab11_Portable";
}

inline std::wstring GetPortableMruFilePath(const wchar_t* overrideDir = nullptr) {
    return GetPortableMruDir(overrideDir) + L"\\recent_mru.txt";
}

inline std::vector<std::wstring> LoadPortableMruList(std::size_t maxEntries = 15,
                                                     const wchar_t* overrideDir = nullptr) {
    std::vector<std::wstring> out;
    if (maxEntries == 0) return out;
    const std::wstring mruPath = GetPortableMruFilePath(overrideDir);
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, mruPath.c_str(), L"rb") != 0 || !fp) return out;

    std::string raw;
    char buf[4096];
    for (;;) {
        const std::size_t nr = std::fread(buf, 1, sizeof(buf), fp);
        if (nr == 0) break;
        raw.append(buf, nr);
    }
    std::fclose(fp);

    if (raw.size() >= 3 &&
        static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB &&
        static_cast<unsigned char>(raw[2]) == 0xBF) {
        raw.erase(0, 3);
    }

    std::size_t start = 0;
    while (start <= raw.size() && out.size() < maxEntries) {
        std::size_t nl = raw.find('\n', start);
        std::string line = (nl == std::string::npos) ? raw.substr(start) : raw.substr(start, nl - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) {
            std::wstring w = dlg_detail::mru_trim_path(mt::utf8_to_wide(line));
            if (!w.empty()) {
                bool dup = false;
                for (const auto& existing : out) {
                    if (dlg_detail::mru_equals_icase(existing, w)) {
                        dup = true;
                        break;
                    }
                }
                if (!dup) out.push_back(std::move(w));
            }
        }
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return out;
}

inline bool RecordPortableMruEntry(const std::wstring& path,
                                   std::size_t maxEntries = 15,
                                   const wchar_t* overrideDir = nullptr) {
    if (maxEntries == 0) return false;
    const std::wstring clean = dlg_detail::mru_trim_path(path);
    if (clean.empty()) return false;

    std::vector<std::wstring> entries = LoadPortableMruList((std::max)(maxEntries, static_cast<std::size_t>(64)), overrideDir);
    entries.erase(
        std::remove_if(entries.begin(), entries.end(), [&](const std::wstring& item) {
            return dlg_detail::mru_equals_icase(item, clean);
        }),
        entries.end());
    entries.insert(entries.begin(), clean);
    if (entries.size() > maxEntries) entries.resize(maxEntries);

    const std::wstring dir = GetPortableMruDir(overrideDir);
    if (!dlg_detail::mru_ensure_dir_exists(dir)) return false;

    const std::wstring mruPath = GetPortableMruFilePath(overrideDir);
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, mruPath.c_str(), L"wb") != 0 || !fp) return false;

    std::string payload;
    for (const auto& item : entries) {
        payload += mt::wide_to_utf8(item);
        payload += "\r\n";
    }
    if (!payload.empty()) {
        std::fwrite(payload.data(), 1, payload.size(), fp);
    }
    std::fclose(fp);
    return true;
}

inline bool ShowPortableBackstageDlg(CWnd* pParent,
                                     const std::wstring& currentDoc,
                                     const std::vector<std::wstring>& recentSamples,
                                     bool darkTheme,
                                     int& outActionCmd,
                                     const std::vector<std::wstring>* pMruFiles = nullptr,
                                     std::wstring* pOutSelectedPath = nullptr) {
    enum {
        IDC_BANNER           = 3501,
        IDC_LBL_DOC          = 3502,
        IDC_GRP_FILE         = 3503,
        IDC_BTN_NEW_QUAD     = 3504,
        IDC_BTN_BENCH4       = 3505,
        IDC_BTN_OPEN         = 3506,
        IDC_BTN_SAVE_SUR     = 3507,
        IDC_BTN_PAGE_SET     = 3508,
        IDC_BTN_EXP_PDF      = 3509,
        IDC_BTN_EXP_PNG      = 3510,
        IDC_BTN_EXP_CSV      = 3511,
        IDC_BTN_THEME        = 3512,
        IDC_BTN_ENGINE       = 3513,
        IDC_BTN_ABOUT        = 3514,
        IDC_GRP_REC          = 3515,
        IDC_LST_REC          = 3516,
        IDC_BTN_OPEN_REC     = 3517,
        IDC_LBL_REC_PATH     = 3518,
        IDC_BTN_EXP_HTML     = 3519,
        IDC_BTN_MODE_SAMPLES = 3520,
        IDC_BTN_MODE_MRU     = 3521,
        IDC_BTN_EXP_SUBFIGS  = 3522
    };

    outActionCmd = 0;
    if (pOutSelectedPath) pOutSelectedPath->clear();

    struct State {
        std::wstring doc;
        const std::vector<std::wstring>* samples;
        std::vector<std::wstring> mru;
        int mode; // 0 = built-in samples, 1 = recent MRU files
        bool dark;
        int* out_cmd;
        std::wstring* out_path;
    } st{
        currentDoc,
        &recentSamples,
        pMruFiles ? *pMruFiles : LoadPortableMruList(15),
        0,
        darkTheme,
        &outActionCmd,
        pOutSelectedPath
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        auto active_list = [](const State* stPtr) -> const std::vector<std::wstring>* {
            if (!stPtr) return nullptr;
            return (stPtr->mode == 1) ? &stPtr->mru : stPtr->samples;
        };
        auto update_rec_path = [&](HWND hDlg, const State* stPtr) {
            const bool en = m11::i18n::IsEnglish();
            const auto* lstData = active_list(stPtr);
            int sel = static_cast<int>(::SendDlgItemMessageW(hDlg, IDC_LST_REC, LB_GETCURSEL, 0, 0));
            if (lstData && sel >= 0 && sel < static_cast<int>(lstData->size())) {
                std::wstring ptxt = (en ? L"Path: " : L"路径: ") + (*lstData)[static_cast<std::size_t>(sel)];
                ::SetDlgItemTextW(hDlg, IDC_LBL_REC_PATH, ptxt.c_str());
            } else {
                ::SetDlgItemTextW(
                    hDlg, IDC_LBL_REC_PATH,
                    en ? L"Path: (No sample selected)" : L"路径: (未选中样本)");
            }
        };
        auto refresh_right_list = [&](HWND hDlg, const State* stPtr) {
            if (!stPtr) return;
            const bool en = m11::i18n::IsEnglish();
            const bool mruMode = (stPtr->mode == 1);

            const std::wstring tabSamples = mruMode
                ? (en ? L"Built-in Samples" : L"内置样本库")
                : (en ? L"\x2713 Built-in Samples" : L"\x2713 内置样本库");
            const std::wstring tabMru = mruMode
                ? (en ? L"\x2713 Recent Files" : L"\x2713 最近打开")
                : (en ? L"Recent Files" : L"最近打开");
            ::SetDlgItemTextW(hDlg, IDC_BTN_MODE_SAMPLES, tabSamples.c_str());
            ::SetDlgItemTextW(hDlg, IDC_BTN_MODE_MRU, tabMru.c_str());
            ::SetDlgItemTextW(
                hDlg, IDC_GRP_REC,
                mruMode
                    ? (en ? L"Recent Files (%LOCALAPPDATA%)" : L"最近打开 (%LOCALAPPDATA%)")
                    : (en ? L"Portable Samples (<exe_dir>\\samples)" : L"便携样本库 (<exe_dir>\\samples)"));

            HWND lst = ::GetDlgItem(hDlg, IDC_LST_REC);
            ::SendMessageW(lst, LB_RESETCONTENT, 0, 0);
            const auto* lstData = active_list(stPtr);
            if (lstData && !lstData->empty()) {
                for (const auto& full : *lstData) {
                    const std::wstring label = dlg_detail::format_sample_list_row(full);
                    ::SendMessageW(lst, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
                }
                ::SendMessageW(lst, LB_SETCURSEL, 0, 0);
                ::EnableWindow(::GetDlgItem(hDlg, IDC_BTN_OPEN_REC), TRUE);
            } else {
                const wchar_t* emptyMsg = mruMode
                    ? (en ? L"No recent files yet" : L"暂无最近打开记录")
                    : (en ? L"(No sample files found in samples folder)" : L"(当前目录 samples 下暂无示例文件)");
                ::SendMessageW(lst, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(emptyMsg));
                ::EnableWindow(::GetDlgItem(hDlg, IDC_BTN_OPEN_REC), FALSE);
            }
            update_rec_path(hDlg, stPtr);
        };
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            const bool en = m11::i18n::IsEnglish();
            std::wstring docInfo = (en ? L"Current Document: " : L"当前文档: ") +
                (s->doc.empty() ? (en ? L"(Untitled Surface)" : L"(未命名表面)") : s->doc);
            ::SetDlgItemTextW(dlg, IDC_LBL_DOC, docInfo.c_str());
            ::SetDlgItemTextW(dlg, IDC_BTN_THEME,
                              s->dark ? (en ? L"Switch to Light Theme" : L"切换浅色外观主题")
                                      : (en ? L"Switch to Dark Theme" : L"切换深色石油蓝主题"));
            refresh_right_list(dlg, s);
            return TRUE;
        }
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<LPDRAWITEMSTRUCT>(lp);
            if (dis && dis->CtlID == IDC_BANNER) {
                dlg_detail::draw_welcome_banner(dis->hDC, dis->rcItem);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            auto pick = [&](int cmd) {
                if (s && s->out_cmd) *(s->out_cmd) = cmd;
                ::EndDialog(dlg, IDOK);
            };
            if (id == IDC_BTN_MODE_SAMPLES && s) {
                s->mode = 0;
                refresh_right_list(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_MODE_MRU && s) {
                s->mode = 1;
                refresh_right_list(dlg, s);
                return TRUE;
            }
            if (id == IDC_LST_REC && code == LBN_SELCHANGE) {
                update_rec_path(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_NEW_QUAD) { pick(4005); return TRUE; }
            if (id == IDC_BTN_BENCH4)   { pick(4032); return TRUE; }
            if (id == IDC_BTN_OPEN)     { pick(4006); return TRUE; }
            if (id == IDC_BTN_SAVE_SUR) { pick(4007); return TRUE; }
            if (id == IDC_BTN_PAGE_SET) { pick(4016); return TRUE; }
            if (id == IDC_BTN_EXP_PDF)  { pick(4024); return TRUE; }
            if (id == IDC_BTN_EXP_PNG)  { pick(4026); return TRUE; }
            if (id == IDC_BTN_EXP_CSV)     { pick(4410); return TRUE; }
            if (id == IDC_BTN_EXP_HTML)    { pick(4037); return TRUE; }
            if (id == IDC_BTN_EXP_SUBFIGS) { pick(4038); return TRUE; }
            if (id == IDC_BTN_THEME)       { pick(4515); return TRUE; }
            if (id == IDC_BTN_ENGINE)   { pick(4558); return TRUE; }
            if (id == IDC_BTN_ABOUT)    { pick(4559); return TRUE; }

            if (id == IDC_BTN_OPEN_REC || id == IDOK || (id == IDC_LST_REC && code == LBN_DBLCLK)) {
                const auto* lstData = active_list(s);
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_REC, LB_GETCURSEL, 0, 0));
                if (lstData && sel >= 0 && sel < static_cast<int>(lstData->size())) {
                    if (s && s->out_path) *(s->out_path) = (*lstData)[static_cast<std::size_t>(sel)];
                    pick(((s && s->mode == 1) ? 4950 : 4900) + sel);
                    return TRUE;
                }
                if (id == IDOK) {
                    ::EndDialog(dlg, IDCANCEL);
                    return TRUE;
                }
                return TRUE;
            }
            if (id == IDCANCEL) {
                if (s && s->out_cmd) *(s->out_cmd) = 0;
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            if (s && s->out_cmd) *(s->out_cmd) = 0;
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"文件中心 — MountainsLab\x00AE Premium 11 便携专业版", 424, 298);
    db.add_ownerdraw_static(IDC_BANNER, 0, 0, 424, 42, false);
    db.add_label(IDC_LBL_DOC, 12, 48, 400, 12, L"当前文档:");

    db.add_groupbox(IDC_GRP_FILE, 10, 64, 198, 202, L"文档操作、导出与设置");
    db.add_button(IDC_BTN_NEW_QUAD, 18, 78,  90, 17, L"新建四视图报告", false, true);
    db.add_button(IDC_BTN_BENCH4,   112, 78, 88, 17, L"标杆四联布局");
    db.add_button(IDC_BTN_OPEN,     18, 98,  90, 17, L"打开样本文件...");
    db.add_button(IDC_BTN_SAVE_SUR, 112, 98, 88, 17, L"保存为 .sur...");
    db.add_button(IDC_BTN_EXP_PDF,  18, 118, 90, 17, L"导出多页 PDF...");
    db.add_button(IDC_BTN_EXP_PNG,  112, 118, 88, 17, L"导出高分 PNG...");
    db.add_button(IDC_BTN_EXP_CSV,  18, 138, 90, 17, L"导出参数 CSV...");
    db.add_button(IDC_BTN_PAGE_SET, 112, 138, 88, 17, L"页面大小设置...");
    db.add_button(IDC_BTN_EXP_HTML,    18, 158, 182, 17, L"HTML 网页报告");
    db.add_button(IDC_BTN_EXP_SUBFIGS, 18, 178, 182, 17, L"论文单框组图");
    db.add_button(IDC_BTN_THEME,       18, 200, 182, 17, L"切换深色 / 浅色外观主题");
    db.add_button(IDC_BTN_ENGINE,      18, 220, 182, 17, L"本地计算引擎与模块状态...");
    db.add_button(IDC_BTN_ABOUT,       18, 240, 182, 17, L"关于 MountainsLab\x00AE Premium 11 便携专业版");

    db.add_groupbox(IDC_GRP_REC, 216, 64, 198, 202, L"便携样本库 (<exe_dir>\\samples)");
    db.add_button(IDC_BTN_MODE_SAMPLES, 224, 76, 89, 15, L"内置样本库", true);
    db.add_button(IDC_BTN_MODE_MRU,     317, 76, 89, 15, L"最近打开");
    db.add_listbox(IDC_LST_REC,  224, 94, 182, 118);
    db.add_label(IDC_LBL_REC_PATH, 224, 215, 182, 22, L"路径: ", SS_NOPREFIX);
    db.add_button(IDC_BTN_OPEN_REC, 224, 241, 182, 18, L"打开选中样本", true, true);

    db.add_button(IDCANCEL, 330, 274, 84, 18, L"返回工作区");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// Step 9 Dialogs: Stitching, Hyperspectral, Colocalization, Surface Subtraction
// ============================================================================

struct StitchDlgParams {
    m11::stitch::StitchConfig cfg;
    std::vector<m11::stitch::StitchTileInput> tiles;
    m11::stitch::StitchResult result;
    std::wstring default_demo_dir;
    std::vector<std::wstring> preset_files;
};
using StitchingDlgParams = StitchDlgParams;

struct HyperspectralDlgParams {
    m11::hyper::HyperspectralCube cube;
    std::wstring default_cube_path;
    const mt::StudiableGrid* fallback_grid = nullptr;
};

struct ColocDlgParams {
    m11::coloc::ColocLayerData layer;
    bool overlay_3d = true;
    std::wstring default_rgb_path;
};

struct SurfaceSubtractDlgParams {
    mt::StudiableGrid surf_b;
    m11::coloc::SurfaceDiffResult result;
    bool auto_align_xy = true;
    bool level_z_bias = true;
    std::wstring default_wear_path;
};

// ============================================================================
// 24. 表面拼接对话框 (CMD 4227)
// ============================================================================
inline bool ShowStitchingDlg(CWnd* pParent, StitchDlgParams& p) {
    enum {
        IDC_GRP_GRID   = 101,
        IDC_LBL_ROWS   = 102,
        IDC_EDT_ROWS   = 103,
        IDC_LBL_COLS   = 104,
        IDC_EDT_COLS   = 105,
        IDC_CHK_SERP   = 106,
        IDC_LBL_OVLP   = 107,
        IDC_EDT_OVLP   = 108,
        IDC_GRP_ALG    = 109,
        IDC_CHK_FFT    = 110,
        IDC_CHK_ZADJ   = 111,
        IDC_CHK_FEATH  = 112,
        IDC_BTN_DEMO   = 113,
        IDC_BTN_BROWSE = 114,
        IDC_BTN_RUN    = 115,
        IDC_LBL_STAT   = 116,
        IDC_CANVAS     = 117,
        IDC_EDT_REG    = 118
    };

    struct State {
        StitchDlgParams* p;
        m11::stitch::StitchConfig cfg;
        std::vector<m11::stitch::StitchTileInput> tiles;
        m11::stitch::StitchResult res;
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
    } st{ &p, p.cfg, p.tiles, p.result };

    struct Helper {
        static bool read_cfg(HWND dlg, State* s) {
            int r = 2, c = 2;
            double ov = 25.0;
            if (!dlg_detail::parse_int_safe(dlg, IDC_EDT_ROWS, r) ||
                !dlg_detail::parse_int_safe(dlg, IDC_EDT_COLS, c) ||
                !dlg_detail::parse_double(dlg, IDC_EDT_OVLP, ov)) {
                return false;
            }
            s->cfg.rows = (std::clamp)(r, 1, 16);
            s->cfg.cols = (std::clamp)(c, 1, 16);
            s->cfg.est_overlap_pct = (std::clamp)(ov, 5.0, 75.0);
            s->cfg.serpentine = (::IsDlgButtonChecked(dlg, IDC_CHK_SERP) == BST_CHECKED);
            s->cfg.enable_fft_align = (::IsDlgButtonChecked(dlg, IDC_CHK_FFT) == BST_CHECKED);
            s->cfg.enable_z_adjust = (::IsDlgButtonChecked(dlg, IDC_CHK_ZADJ) == BST_CHECKED);
            s->cfg.enable_feather = (::IsDlgButtonChecked(dlg, IDC_CHK_FEATH) == BST_CHECKED);
            return true;
        }

        static void update_ui(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            if (!s->res.ok) {
                wchar_t sbuf[160]{};
                std::swprintf(sbuf, 160,
                              en_ui ? L"Loaded %zu tiles (set Rows/Cols & click Recompute Stitch)"
                                    : L"已载入 %zu 个图块 (请设置行列数并点击「重新计算拼接」)",
                              s->tiles.size());
                ::SetDlgItemTextW(dlg, IDC_LBL_STAT, sbuf);
                ::SetDlgItemTextW(dlg, IDC_EDT_REG, en_ui ? L"Stitching not yet computed." : L"尚未执行拼接计算。");
                s->canvas.invalidate();
                return;
            }
            ::SetDlgItemTextW(dlg, IDC_LBL_STAT, s->res.summary.c_str());

            std::wstring txt;
            txt.reserve(512);
            for (std::size_t i = 0; i < s->res.placed.size(); ++i) {
                const auto& pt = s->res.placed[i];
                wchar_t line[180]{};
                std::swprintf(line, 180,
                              L"Tile %zu (r=%d,c=%d): dX=%6.2f px, dY=%6.2f px, dZ=%+6.3f µm, NCC=%.4f\r\n",
                              i, pt.row, pt.col, pt.offset_x_px, pt.offset_y_px, pt.offset_z_um, pt.pair_ncc);
                txt += line;
            }
            wchar_t tail[160]{};
            std::swprintf(tail, 160,
                          en_ui ? L"Global Seam RMS = %.4f µm  |  Max Closure Err = %.4f px"
                                : L"全局接缝 RMS = %.4f µm  |  最大闭合误差 = %.4f px",
                          s->res.seam_rms_um, s->res.max_reg_err_px);
            txt += tail;
            ::SetDlgItemTextW(dlg, IDC_EDT_REG, txt.c_str());
            s->canvas.invalidate();
        }

        static void run_stitch(HWND dlg, State* s) {
            read_cfg(dlg, s);
            if (!s->tiles.empty()) {
                s->res = m11::stitch::RunStitching(s->tiles, s->cfg);
            } else {
                s->res = m11::stitch::StitchResult{};
            }
            update_ui(dlg, s);
        }

        static void load_demo(HWND dlg, State* s) {
            std::wstring dir = s->p->default_demo_dir;
            if (dir.empty()) {
                dir = m11::portable::ResolveExeDir() + L"\\samples\\stitch_demo";
            }
            std::vector<m11::stitch::StitchTileInput> loaded;
            m11::stitch::LoadTilesFromFolder(dir, loaded);
            if (loaded.size() < 4) {
                m11::stitch::GenerateStandardStitchingDemoTiles(dir);
                m11::stitch::LoadTilesFromFolder(dir, loaded);
            }
            if (!loaded.empty()) {
                s->tiles = std::move(loaded);
                s->syncing = true;
                ::SetDlgItemTextW(dlg, IDC_EDT_ROWS, L"2");
                ::SetDlgItemTextW(dlg, IDC_EDT_COLS, L"2");
                dlg_detail::set_dlg_num(dlg, IDC_EDT_OVLP, 25.0, 1);
                ::CheckDlgButton(dlg, IDC_CHK_SERP, BST_UNCHECKED);
                ::CheckDlgButton(dlg, IDC_CHK_FFT, BST_CHECKED);
                ::CheckDlgButton(dlg, IDC_CHK_ZADJ, BST_CHECKED);
                ::CheckDlgButton(dlg, IDC_CHK_FEATH, BST_CHECKED);
                s->syncing = false;
                run_stitch(dlg, s);
            } else {
                dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"未能在标准目录加载或生成 2×2 拼接图块样件。", L"Failed to load or generate 2x2 demo stitch tiles."));
            }
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            s->syncing = true;
            wchar_t rbuf[16]{}, cbuf[16]{};
            std::swprintf(rbuf, 16, L"%d", (std::max)(1, s->cfg.rows));
            std::swprintf(cbuf, 16, L"%d", (std::max)(1, s->cfg.cols));
            ::SetDlgItemTextW(dlg, IDC_EDT_ROWS, rbuf);
            ::SetDlgItemTextW(dlg, IDC_EDT_COLS, cbuf);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_OVLP, s->cfg.est_overlap_pct, 1);
            ::CheckDlgButton(dlg, IDC_CHK_SERP, s->cfg.serpentine ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_FFT, s->cfg.enable_fft_align ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_ZADJ, s->cfg.enable_z_adjust ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_FEATH, s->cfg.enable_feather ? BST_CHECKED : BST_UNCHECKED);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                const bool en_ui = m11::i18n::IsEnglish();
                if (!s->res.ok || s->res.stitched.empty()) {
                    HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                    ::SetBkMode(dib.mem_dc, TRANSPARENT);
                    ::SetTextColor(dib.mem_dc, RGB(96, 110, 128));
                    RECT tr{ 12, 12, cw - 12, ch - 12 };
                    ::DrawTextW(dib.mem_dc,
                                en_ui ? L"Click 'Load 2x2 Standard Stitch Tiles' or 'Select Tile Files...' to preview"
                                      : L"请点击「加载 2×2 标准拼接样件」或「选择图块文件...」预览全景拼接图",
                                -1, &tr, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
                    ::SelectObject(dib.mem_dc, of);
                    return;
                }
                RECT img_rc{};
                dlg_detail::draw_grid_tile_to_dib(
                    dib, s->res.stitched, 4, 4, cw - 8, ch - 8,
                    en_ui ? L"Sub-pixel Stitched Panorama (Dashed = Aligned Tile Bounds)"
                          : L"亚像素拼接全景图 (虚线框 = 原始图块配准边界)",
                    L"µm", hf, dpi, 0, &img_rc);

                const int iw = img_rc.right - img_rc.left;
                const int ih = img_rc.bottom - img_rc.top;
                if (iw > 8 && ih > 8 && s->res.stitched.nx > 0 && s->res.stitched.ny > 0) {
                    Gdiplus::Graphics g(dib.mem_dc);
                    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                    Gdiplus::Pen pen(Gdiplus::Color(235, 255, 255, 255), static_cast<Gdiplus::REAL>(1.4 * dpi));
                    pen.SetDashStyle(Gdiplus::DashStyleDash);
                    Gdiplus::SolidBrush bg_br(Gdiplus::Color(180, 15, 23, 42));
                    Gdiplus::SolidBrush fg_br(Gdiplus::Color(255, 248, 250, 252));
                    Gdiplus::Font fnt(L"Microsoft YaHei UI", static_cast<Gdiplus::REAL>(8.0), Gdiplus::FontStyleBold);

                    for (std::size_t k = 0; k < s->res.placed.size() && k < s->tiles.size(); ++k) {
                        const auto& pt = s->res.placed[k];
                        const auto& tg = s->tiles[k].grid;
                        const Gdiplus::REAL rx = static_cast<Gdiplus::REAL>(
                            img_rc.left + (pt.offset_x_px / s->res.stitched.nx) * iw);
                        const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(
                            img_rc.top + (pt.offset_y_px / s->res.stitched.ny) * ih);
                        const Gdiplus::REAL rw = static_cast<Gdiplus::REAL>(
                            (static_cast<double>(tg.nx) / s->res.stitched.nx) * iw);
                        const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(
                            (static_cast<double>(tg.ny) / s->res.stitched.ny) * ih);
                        g.DrawRectangle(&pen, rx, ry, rw, rh);

                        wchar_t lbl[32]{};
                        std::swprintf(lbl, 32, L"Tile %zu", k);
                        Gdiplus::RectF box(rx + 3.0f, ry + 3.0f,
                                           static_cast<Gdiplus::REAL>(44.0 * dpi),
                                           static_cast<Gdiplus::REAL>(15.0 * dpi));
                        g.FillRectangle(&bg_br, box);
                        g.DrawString(lbl, -1, &fnt, Gdiplus::PointF(box.X + 3.0f, box.Y + 1.0f), &fg_br);
                    }
                }
            };
            s->canvas.attach(dlg, IDC_CANVAS);

            if (s->tiles.empty() && !s->p->preset_files.empty()) {
                mt::CppRefDll dummy;
                for (const auto& fp : s->p->preset_files) {
                    mt::StudiableGrid g;
                    if (mt::load_file_native(fp, dummy, g) && !g.empty()) {
                        s->tiles.push_back({ dlg_detail::extract_filename(fp), std::move(g) });
                    }
                }
                if (!s->tiles.empty()) {
                    const int nt = static_cast<int>(s->tiles.size());
                    int r = 1, c = nt;
                    if (nt == 4) { r = 2; c = 2; }
                    else if (nt == 6) { r = 2; c = 3; }
                    else if (nt == 9) { r = 3; c = 3; }
                    s->syncing = true;
                    wchar_t rb[16]{}, cb[16]{};
                    std::swprintf(rb, 16, L"%d", r);
                    std::swprintf(cb, 16, L"%d", c);
                    ::SetDlgItemTextW(dlg, IDC_EDT_ROWS, rb);
                    ::SetDlgItemTextW(dlg, IDC_EDT_COLS, cb);
                    s->syncing = false;
                }
            }
            if (s->tiles.empty() && !s->p->default_demo_dir.empty()) {
                m11::stitch::LoadTilesFromFolder(s->p->default_demo_dir, s->tiles);
            }
            if (!s->tiles.empty() && !s->res.ok) {
                Helper::run_stitch(dlg, s);
            } else {
                Helper::update_ui(dlg, s);
            }
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (!s) break;
            if (id == IDC_BTN_DEMO) {
                Helper::load_demo(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_BROWSE) {
                const bool en_ui = m11::i18n::IsEnglish();
                std::vector<std::wstring> files;
                if (dlg_detail::browse_files_open(
                        dlg,
                        en_ui ? L"Mountains Surface (*.sur)\0*.sur\0All Files (*.*)\0*.*\0"
                              : L"Mountains 表面文件 (*.sur)\0*.sur\0所有文件 (*.*)\0*.*\0",
                        en_ui ? L"Select Ordered Tile Files (.sur)"
                              : L"选择多个有序图块文件 (.sur)", true, files)) {
                    mt::CppRefDll dummy;
                    std::vector<m11::stitch::StitchTileInput> loaded;
                    for (const auto& fp : files) {
                        mt::StudiableGrid g;
                        if (mt::load_file_native(fp, dummy, g) && !g.empty()) {
                            loaded.push_back({ dlg_detail::extract_filename(fp), std::move(g) });
                        }
                    }
                    if (!loaded.empty()) {
                        s->tiles = std::move(loaded);
                        Helper::run_stitch(dlg, s);
                    } else {
                        dlg_detail::warn_msg(dlg, en_ui ? L"Failed to load valid surface grids from selected files." : L"未能从选中文件读取有效表面网格。");
                    }
                }
                return TRUE;
            }
            if (id == IDC_BTN_RUN || id == IDC_CHK_SERP || id == IDC_CHK_FFT ||
                id == IDC_CHK_ZADJ || id == IDC_CHK_FEATH) {
                if (!s->syncing) Helper::run_stitch(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                if (!Helper::read_cfg(dlg, s)) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请输入有效的行数、列数与重叠率 (%)。", L"Please enter valid rows, columns, and overlap (%)."));
                    return TRUE;
                }
                if (!s->tiles.empty() && !s->res.ok) {
                    s->res = m11::stitch::RunStitching(s->tiles, s->cfg);
                }
                s->p->cfg = s->cfg;
                s->p->tiles = std::move(s->tiles);
                s->p->result = std::move(s->res);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(4227u, L"表面拼接");
    title += dlg_detail::tr_ui(L" (2D/3D 亚像素拼接与配准)", L" (2D/3D Sub-pixel Alignment)");
    dlg_detail::DlgBuilder db(title.c_str(), 548, 294);
    db.add_groupbox(IDC_GRP_GRID, 10, 8, 200, 74, L"网格阵列与扫描参数");
    db.add_label(IDC_LBL_ROWS, 18, 25, 36, 12, L"行数:");
    db.add_edit(IDC_EDT_ROWS,  56, 22, 42, 15);
    db.add_label(IDC_LBL_COLS, 110, 25, 36, 12, L"列数:");
    db.add_edit(IDC_EDT_COLS,  148, 22, 48, 15);
    db.add_checkbox(IDC_CHK_SERP, 18, 44, 180, 12, L"蛇形扫描 (偶数行反向)", true);
    db.add_label(IDC_LBL_OVLP, 18, 62, 76, 12, L"估计重叠率 (%):");
    db.add_edit(IDC_EDT_OVLP,  98, 59, 64, 15);

    db.add_groupbox(IDC_GRP_ALG, 10, 88, 200, 68, L"配准与接缝平差选项");
    db.add_checkbox(IDC_CHK_FFT,   18, 103, 182, 12, L"FFT 相位相关亚像素配准", true);
    db.add_checkbox(IDC_CHK_ZADJ,  18, 120, 182, 12, L"全局 Z 偏移/倾斜平差", false);
    db.add_checkbox(IDC_CHK_FEATH, 18, 137, 182, 12, L"Overlap 羽化融合", false);

    db.add_button(IDC_BTN_DEMO,   10, 166, 200, 18, L"加载 2×2 标准拼接样件", false, true);
    db.add_button(IDC_BTN_BROWSE, 10, 188, 200, 18, L"选择图块文件...");
    db.add_button(IDC_BTN_RUN,    10, 210, 200, 18, L"重新计算拼接");

    db.add_label(IDC_LBL_STAT, 218, 10, 320, 13, L"状态: 等待载入图块...", SS_ENDELLIPSIS | SS_NOPREFIX);
    db.add_static_notify(IDC_CANVAS, 218, 26, 320, 174);
    db.add_multiline_readonly_edit(IDC_EDT_REG, 218, 204, 320, 58);

    db.add_button(IDOK,     424, 268, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 484, 268, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 25. 多通道 / 高光谱分析对话框 (CMD 4151)
// ============================================================================
inline bool ShowHyperspectralDlg(CWnd* pParent, HyperspectralDlgParams& p) {
    enum {
        IDC_GRP_SRC  = 101,
        IDC_BTN_DEMO = 102,
        IDC_BTN_IMP  = 103,
        IDC_BTN_SURF = 104,
        IDC_GRP_MODE = 105,
        IDC_RAD_RGB  = 106,
        IDC_RAD_BAND = 107,
        IDC_GRP_BAND = 108,
        IDC_LBL_BLO  = 109,
        IDC_EDT_BLO  = 110,
        IDC_SLD_BLO  = 111,
        IDC_LBL_BHI  = 112,
        IDC_EDT_BHI  = 113,
        IDC_SLD_BHI  = 114,
        IDC_BTN_SI   = 115,
        IDC_BTN_PMMA = 116,
        IDC_LBL_PEAK = 117,
        IDC_CANVAS   = 118
    };

    struct State {
        HyperspectralDlgParams* p;
        m11::hyper::HyperspectralCube cube;
        dlg_detail::OwnerCanvasCtrl canvas;
        RECT map_rc{};
        bool syncing = false;
    } st{ &p, p.cube };

    struct Helper {
        static void sync_controls(HWND dlg, State* s) {
            s->syncing = true;
            const int max_b = (std::max)(1, s->cube.nl - 1);
            ::SendDlgItemMessageW(dlg, IDC_SLD_BLO, TBM_SETRANGE, FALSE, MAKELPARAM(0, max_b));
            ::SendDlgItemMessageW(dlg, IDC_SLD_BHI, TBM_SETRANGE, FALSE, MAKELPARAM(0, max_b));
            s->cube.band_lo = (std::clamp)(s->cube.band_lo, 0, max_b);
            s->cube.band_hi = (std::clamp)(s->cube.band_hi, s->cube.band_lo, max_b);
            ::SendDlgItemMessageW(dlg, IDC_SLD_BLO, TBM_SETPOS, TRUE, static_cast<LPARAM>(s->cube.band_lo));
            ::SendDlgItemMessageW(dlg, IDC_SLD_BHI, TBM_SETPOS, TRUE, static_cast<LPARAM>(s->cube.band_hi));
            wchar_t b1[16]{}, b2[16]{};
            std::swprintf(b1, 16, L"%d", s->cube.band_lo);
            std::swprintf(b2, 16, L"%d", s->cube.band_hi);
            ::SetDlgItemTextW(dlg, IDC_EDT_BLO, b1);
            ::SetDlgItemTextW(dlg, IDC_EDT_BHI, b2);
            ::CheckRadioButton(dlg, IDC_RAD_RGB, IDC_RAD_BAND, s->cube.rgb_composite ? IDC_RAD_RGB : IDC_RAD_BAND);
            s->syncing = false;
            update_peak_label(dlg, s);
            s->canvas.invalidate();
        }

        static void update_peak_label(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            if (s->cube.empty()) {
                ::SetDlgItemTextW(dlg, IDC_LBL_PEAK, en_ui ? L"No valid hyperspectral cube data." : L"无有效高光谱立方体数据。");
                return;
            }
            std::vector<double> spec;
            double pk_lam = 0.0, pk_val = 0.0;
            m11::hyper::ExtractSpectrumAt(s->cube, s->cube.cursor_x, s->cube.cursor_y, spec, pk_lam, pk_val);
            const double lam_lo = (s->cube.band_lo < static_cast<int>(s->cube.lambda_axis.size()))
                ? s->cube.lambda_axis[static_cast<std::size_t>(s->cube.band_lo)] : 0.0;
            const double lam_hi = (s->cube.band_hi < static_cast<int>(s->cube.lambda_axis.size()))
                ? s->cube.lambda_axis[static_cast<std::size_t>(s->cube.band_hi)] : 0.0;
            wchar_t buf[200]{};
            std::swprintf(buf, 200,
                          en_ui ? L"Cube %dx%dx%d | Cursor(%.2f,%.2f) Peak=%.1f %s (I=%.1f) | Win[%.0f..%.0f]"
                                : L"立方体 %dx%dx%d | 指针(%.2f,%.2f) 主峰=%.1f %s (I=%.1f) | 窗口[%.0f..%.0f]",
                          s->cube.nx, s->cube.ny, s->cube.nl, s->cube.cursor_x, s->cube.cursor_y,
                          pk_lam, s->cube.axis_unit.c_str(), pk_val, lam_lo, lam_hi);
            ::SetDlgItemTextW(dlg, IDC_LBL_PEAK, buf);
        }

        static int find_nearest_band(const m11::hyper::HyperspectralCube& c, double target_lam) {
            if (c.lambda_axis.empty()) return 0;
            int best = 0;
            double bd = 1e30;
            for (int i = 0; i < static_cast<int>(c.lambda_axis.size()); ++i) {
                const double d = std::abs(c.lambda_axis[static_cast<std::size_t>(i)] - target_lam);
                if (d < bd) { bd = d; best = i; }
            }
            return best;
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            if (s->cube.empty()) {
                if (s->p->default_cube_path.empty() ||
                    !m11::hyper::LoadHyperspectralCube(s->p->default_cube_path, s->cube)) {
                    s->cube = m11::hyper::CreateSiPmmaRamanCube();
                }
            }

            s->canvas.hover_cursor = IDC_CROSS;
            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                if (s->cube.empty()) return;
                const int pad = 6;
                const int left_w = (cw - pad * 3) / 2;
                const int right_x = pad * 2 + left_w;
                const int right_w = cw - right_x - pad;
                const int box_h = ch - pad * 2;

                if (s->cube.rgb_composite) {
                    dib.fill_rect(pad, pad, left_w, box_h, dlg_detail::DibSurface::rgb(255, 255, 255));
                    dib.draw_rect_outline(pad, pad, left_w, box_h, dlg_detail::DibSurface::rgb(205, 214, 226));
                    const int hdr_h = static_cast<int>(std::llround(20.0 * dpi));
                    const int ip = static_cast<int>(std::llround(6.0 * dpi));
                    const int box_px = pad + ip, box_py = pad + hdr_h;
                    const int box_pw = (std::max)(20, left_w - ip * 2);
                    const int box_ph = (std::max)(20, box_h - hdr_h - ip);

                    std::vector<std::uint8_t> rgb;
                    int rw = 0, rh = 0;
                    int px = box_px, py = box_py, pw = box_pw, ph = box_ph;
                    if (m11::hyper::BuildRgbChemicalImage(s->cube, rgb, rw, rh) && rw > 0 && rh > 0) {
                        const double dxu = (s->cube.dx_um > 1e-9) ? s->cube.dx_um : 1.0;
                        const double dyu = (s->cube.dy_um > 1e-9) ? s->cube.dy_um : 1.0;
                        const double asp = (static_cast<double>(rw) * dxu) / (static_cast<double>(rh) * dyu);
                        const double box_asp = static_cast<double>(box_pw) / static_cast<double>(box_ph);
                        if (asp >= box_asp) {
                            pw = box_pw;
                            ph = (std::max)(12, static_cast<int>(std::llround(box_pw / asp)));
                        } else {
                            ph = box_ph;
                            pw = (std::max)(12, static_cast<int>(std::llround(box_ph * asp)));
                        }
                        pw = (std::min)(pw, box_pw);
                        ph = (std::min)(ph, box_ph);
                        px = box_px + (box_pw - pw) / 2;
                        py = box_py + (box_ph - ph) / 2;
                        if (px != box_px || py != box_py || pw != box_pw || ph != box_ph) {
                            dib.fill_rect(box_px, box_py, box_pw, box_ph, dlg_detail::DibSurface::rgb(233, 238, 246));
                        }
                        for (int y = 0; y < ph; ++y) {
                            const int gy = (std::min)(rh - 1, (y * rh) / ph);
                            std::uint32_t* row = dib.bits + static_cast<std::size_t>(py + y) * dib.w;
                            for (int x = 0; x < pw; ++x) {
                                const int gx = (std::min)(rw - 1, (x * rw) / pw);
                                const std::size_t si = (static_cast<std::size_t>(gy) * rw + gx) * 3ULL;
                                row[px + x] = dlg_detail::DibSurface::rgb(rgb[si], rgb[si + 1], rgb[si + 2]);
                            }
                        }
                    }
                    s->map_rc = RECT{ px, py, px + pw, py + ph };
                    dib.draw_rect_outline(px, py, pw, ph, dlg_detail::DibSurface::rgb(175, 184, 196));
                    HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                    ::SetBkMode(dib.mem_dc, TRANSPARENT);
                    ::SetTextColor(dib.mem_dc, RGB(28, 42, 62));
                    RECT tr_c{ pad + ip, pad + 2, pad + left_w - ip, pad + hdr_h };
                    ::DrawTextW(dib.mem_dc,
                                m11::i18n::IsEnglish() ? L"RGB 3-Band Chemical Map (Click Point)"
                                                       : L"RGB 化学三波段合成图 (点击选点)",
                                -1, &tr_c,
                                DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    ::SelectObject(dib.mem_dc, of);
                } else {
                    mt::StudiableGrid bgrid = m11::hyper::BuildBandMapGrid(s->cube, s->cube.band_lo, s->cube.band_hi);
                    wchar_t cap[80]{};
                    const double l0 = (s->cube.band_lo < static_cast<int>(s->cube.lambda_axis.size()))
                        ? s->cube.lambda_axis[static_cast<std::size_t>(s->cube.band_lo)] : 0.0;
                    const double l1 = (s->cube.band_hi < static_cast<int>(s->cube.lambda_axis.size()))
                        ? s->cube.lambda_axis[static_cast<std::size_t>(s->cube.band_hi)] : 0.0;
                    std::swprintf(cap, 80,
                                  m11::i18n::IsEnglish() ? L"Band Integral [%.0f..%.0f %s] (Click)"
                                                         : L"波段积分图 [%.0f..%.0f %s] (点击选点)",
                                  l0, l1, s->cube.axis_unit.c_str());
                    dlg_detail::draw_grid_tile_to_dib(dib, bgrid, pad, pad, left_w, box_h, cap, L"I", hf, dpi, 0, &s->map_rc);
                }

                // Draw spatial crosshair at (cursor_x, cursor_y)
                const int mw = s->map_rc.right - s->map_rc.left;
                const int mh = s->map_rc.bottom - s->map_rc.top;
                if (mw > 4 && mh > 4) {
                    const int cx = s->map_rc.left + static_cast<int>(std::llround(s->cube.cursor_x * mw));
                    const int cy = s->map_rc.top + static_cast<int>(std::llround(s->cube.cursor_y * mh));
                    dib.fill_rect(cx - 8, cy - 1, 17, 3, dlg_detail::DibSurface::rgb(255, 255, 255));
                    dib.fill_rect(cx - 1, cy - 8, 3, 17, dlg_detail::DibSurface::rgb(255, 255, 255));
                    dib.fill_rect(cx - 7, cy, 15, 1, dlg_detail::DibSurface::rgb(220, 38, 38));
                    dib.fill_rect(cx, cy - 7, 1, 15, dlg_detail::DibSurface::rgb(220, 38, 38));
                }

                // Right half: Live Spectrum Curve
                dib.fill_rect(right_x, pad, right_w, box_h, dlg_detail::DibSurface::rgb(255, 255, 255));
                dib.draw_rect_outline(right_x, pad, right_w, box_h, dlg_detail::DibSurface::rgb(205, 214, 226));
                const int shdr = static_cast<int>(std::llround(22.0 * dpi));
                const int spx = right_x + static_cast<int>(std::llround(36.0 * dpi));
                const int spy = pad + shdr;
                const int spw = (std::max)(24, right_w - static_cast<int>(std::llround(46.0 * dpi)));
                const int sph = (std::max)(24, box_h - shdr - static_cast<int>(std::llround(22.0 * dpi)));

                std::vector<double> spec;
                double pk_lam = 0.0, pk_val = 0.0;
                m11::hyper::ExtractSpectrumAt(s->cube, s->cube.cursor_x, s->cube.cursor_y, spec, pk_lam, pk_val);
                double spec_min = 0.0, spec_max = 100.0;
                bool spec_has_range = false;
                if (spec.size() >= 2) {
                    double smin = spec[0], smax = spec[0];
                    for (double v : spec) {
                        if (v < smin) smin = v;
                        if (v > smax) smax = v;
                    }
                    spec_min = smin;
                    spec_max = smax;
                    spec_has_range = true;
                    const double sspan = (std::max)(1e-6, smax - smin);
                    const int nl = static_cast<int>(spec.size());

                    if (!s->cube.rgb_composite) {
                        const int bx0 = spx + (s->cube.band_lo * spw) / (nl - 1);
                        const int bx1 = spx + (s->cube.band_hi * spw) / (nl - 1);
                        dib.blend_rect(bx0, spy, (std::max)(2, bx1 - bx0), sph, 59, 130, 246, 48);
                    }

                    Gdiplus::Graphics g(dib.mem_dc);
                    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                    Gdiplus::Pen grid_p(Gdiplus::Color(255, 234, 239, 246), 1.0f);
                    for (int k = 1; k <= 3; ++k) {
                        const Gdiplus::REAL gy = static_cast<Gdiplus::REAL>(spy + (sph * k) / 4);
                        g.DrawLine(&grid_p, static_cast<Gdiplus::REAL>(spx), gy,
                                   static_cast<Gdiplus::REAL>(spx + spw), gy);
                    }
                    dib.draw_rect_outline(spx, spy, spw, sph, dlg_detail::DibSurface::rgb(175, 184, 196));

                    if (s->cube.rgb_composite) {
                        const Gdiplus::Color cols[3] = {
                            Gdiplus::Color(170, 220, 38, 38),
                            Gdiplus::Color(170, 22, 163, 74),
                            Gdiplus::Color(170, 37, 99, 235)
                        };
                        for (int c = 0; c < 3; ++c) {
                            const int b = (std::clamp)(s->cube.rgb_bands[c], 0, nl - 1);
                            const Gdiplus::REAL vx = static_cast<Gdiplus::REAL>(spx + (b * spw) / (nl - 1));
                            Gdiplus::Pen cp(cols[c], 1.3f);
                            cp.SetDashStyle(Gdiplus::DashStyleDash);
                            g.DrawLine(&cp, vx, static_cast<Gdiplus::REAL>(spy), vx, static_cast<Gdiplus::REAL>(spy + sph));
                        }
                    }

                    std::vector<Gdiplus::PointF> pts(spec.size());
                    int pk_idx = 0;
                    for (int i = 0; i < nl; ++i) {
                        const Gdiplus::REAL px = static_cast<Gdiplus::REAL>(spx + (i * spw) / (nl - 1));
                        const double norm = (spec[static_cast<std::size_t>(i)] - smin) / sspan;
                        const Gdiplus::REAL py = static_cast<Gdiplus::REAL>(spy + sph - norm * (sph - 4) - 2);
                        pts[static_cast<std::size_t>(i)] = Gdiplus::PointF(px, py);
                        if (spec[static_cast<std::size_t>(i)] >= pk_val - 1e-9) pk_idx = i;
                    }
                    Gdiplus::Pen curve_p(Gdiplus::Color(255, 37, 99, 235), static_cast<Gdiplus::REAL>(1.8 * dpi));
                    g.DrawLines(&curve_p, pts.data(), nl);

                    Gdiplus::SolidBrush dot_br(Gdiplus::Color(255, 220, 38, 38));
                    const auto& pk_pt = pts[static_cast<std::size_t>(pk_idx)];
                    g.FillEllipse(&dot_br, pk_pt.X - 3.5f, pk_pt.Y - 3.5f, 7.0f, 7.0f);
                }

                HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                ::SetBkMode(dib.mem_dc, TRANSPARENT);
                ::SetTextColor(dib.mem_dc, RGB(28, 42, 62));
                wchar_t sc_hdr[80]{};
                std::swprintf(sc_hdr, 80,
                              m11::i18n::IsEnglish() ? L"Live Spectrum | Peak %.1f %s"
                                                     : L"单点实时光谱 | 主峰 %.1f %s",
                              pk_lam, s->cube.axis_unit.c_str());
                RECT tr_sh{ right_x + 8, pad + 2, right_x + right_w - 6, pad + shdr };
                ::DrawTextW(dib.mem_dc, sc_hdr, -1, &tr_sh, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                if (spec_has_range) {
                    ::SetTextColor(dib.mem_dc, RGB(80, 94, 112));
                    auto fmt_y = [](double v, wchar_t* out, std::size_t n) {
                        if (std::abs(v) >= 1000.0) std::swprintf(out, n, L"%.0f", v);
                        else if (std::abs(v) >= 10.0) std::swprintf(out, n, L"%.1f", v);
                        else std::swprintf(out, n, L"%.2f", v);
                    };
                    const double yvals[3] = { spec_max, 0.5 * (spec_min + spec_max), spec_min };
                    const int ys[3] = { spy, spy + sph / 2, spy + sph };
                    for (int k = 0; k < 3; ++k) {
                        dib.fill_rect(spx - 3, ys[k], 3, 1, dlg_detail::DibSurface::rgb(148, 163, 184));
                        wchar_t ybuf[24]{};
                        fmt_y(yvals[k], ybuf, 24);
                        RECT try_rc{ right_x + 2, ys[k] - 8, spx - 4, ys[k] + 8 };
                        ::DrawTextW(dib.mem_dc, ybuf, -1, &try_rc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                    }
                }
                if (!s->cube.lambda_axis.empty()) {
                    wchar_t ax_l[32]{}, ax_r[32]{};
                    std::swprintf(ax_l, 32, L"%.0f", s->cube.lambda_axis.front());
                    std::swprintf(ax_r, 32, L"%.0f %s", s->cube.lambda_axis.back(), s->cube.axis_unit.c_str());
                    ::SetTextColor(dib.mem_dc, RGB(80, 94, 112));
                    RECT tr_ax0{ spx, spy + sph + 2, spx + 60, pad + box_h - 1 };
                    RECT tr_ax1{ spx + spw - 90, spy + sph + 2, spx + spw, pad + box_h - 1 };
                    ::DrawTextW(dib.mem_dc, ax_l, -1, &tr_ax0, DT_LEFT | DT_TOP | DT_SINGLELINE);
                    ::DrawTextW(dib.mem_dc, ax_r, -1, &tr_ax1, DT_RIGHT | DT_TOP | DT_SINGLELINE);
                }
                ::SelectObject(dib.mem_dc, of);
            };

            s->canvas.on_mouse = [dlg, s](int mx, int my, int, int, UINT msg) {
                if (msg != WM_LBUTTONDOWN && msg != WM_MOUSEMOVE) return;
                const int mw = s->map_rc.right - s->map_rc.left;
                const int mh = s->map_rc.bottom - s->map_rc.top;
                if (mw <= 2 || mh <= 2) return;
                if (mx < s->map_rc.left || mx > s->map_rc.right || my < s->map_rc.top || my > s->map_rc.bottom) {
                    if (msg == WM_LBUTTONDOWN) return;
                }
                s->cube.cursor_x = (std::clamp)(static_cast<double>(mx - s->map_rc.left) / mw, 0.0, 1.0);
                s->cube.cursor_y = (std::clamp)(static_cast<double>(my - s->map_rc.top) / mh, 0.0, 1.0);
                Helper::update_peak_label(dlg, s);
                s->canvas.invalidate();
            };

            s->canvas.attach(dlg, IDC_CANVAS);
            Helper::sync_controls(dlg, s);
            return TRUE;
        }
        case WM_HSCROLL: {
            if (s && !s->syncing) {
                HWND hw = reinterpret_cast<HWND>(lp);
                if (hw == ::GetDlgItem(dlg, IDC_SLD_BLO) || hw == ::GetDlgItem(dlg, IDC_SLD_BHI)) {
                    int lo = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_BLO, TBM_GETPOS, 0, 0));
                    int hi = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_BHI, TBM_GETPOS, 0, 0));
                    if (hw == ::GetDlgItem(dlg, IDC_SLD_BLO) && lo > hi) hi = lo;
                    if (hw == ::GetDlgItem(dlg, IDC_SLD_BHI) && hi < lo) lo = hi;
                    s->cube.band_lo = lo;
                    s->cube.band_hi = hi;
                    s->cube.rgb_composite = false;
                    Helper::sync_controls(dlg, s);
                    return TRUE;
                }
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_BTN_DEMO) {
                if (s->p->default_cube_path.empty() ||
                    !m11::hyper::LoadHyperspectralCube(s->p->default_cube_path, s->cube)) {
                    s->cube = m11::hyper::CreateSiPmmaRamanCube();
                }
                Helper::sync_controls(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_IMP) {
                const bool en_ui = m11::i18n::IsEnglish();
                std::vector<std::wstring> files;
                if (dlg_detail::browse_files_open(
                        dlg,
                        en_ui ? L"Hyperspectral Cube (*.m11cube;*.csv)\0*.m11cube;*.csv\0All Files (*.*)\0*.*\0"
                              : L"高光谱立方体 (*.m11cube;*.csv)\0*.m11cube;*.csv\0所有文件 (*.*)\0*.*\0",
                        en_ui ? L"Import Hyperspectral Cube (.m11cube / .csv)"
                              : L"导入高光谱立方体 (.m11cube / .csv)", false, files)) {
                    m11::hyper::HyperspectralCube loaded;
                    if (m11::hyper::LoadHyperspectralCube(files[0], loaded)) {
                        s->cube = std::move(loaded);
                        Helper::sync_controls(dlg, s);
                    } else {
                        dlg_detail::warn_msg(dlg, en_ui ? L"Failed to parse selected .m11cube or .csv file." : L"未能解析所选 .m11cube 或 .csv 文件。");
                    }
                }
                return TRUE;
            }
            if (id == IDC_BTN_SURF) {
                if (s->p->fallback_grid && !s->p->fallback_grid->empty()) {
                    s->cube = m11::hyper::CreateCubeFromSurface(*s->p->fallback_grid);
                } else {
                    s->cube = m11::hyper::CreateSiPmmaRamanCube();
                }
                Helper::sync_controls(dlg, s);
                return TRUE;
            }
            if (id == IDC_RAD_RGB || id == IDC_RAD_BAND) {
                s->cube.rgb_composite = (::IsDlgButtonChecked(dlg, IDC_RAD_RGB) == BST_CHECKED);
                Helper::update_peak_label(dlg, s);
                s->canvas.invalidate();
                return TRUE;
            }
            if (id == IDC_BTN_SI || id == IDC_BTN_PMMA) {
                const double target_wn = (id == IDC_BTN_SI) ? 520.0 : 1730.0;
                const int b = Helper::find_nearest_band(s->cube, target_wn);
                s->cube.band_lo = (std::max)(0, b - 2);
                s->cube.band_hi = (std::min)((std::max)(0, s->cube.nl - 1), b + 2);
                s->cube.rgb_composite = false;
                Helper::sync_controls(dlg, s);
                return TRUE;
            }
            if ((id == IDC_EDT_BLO || id == IDC_EDT_BHI) && code == EN_CHANGE && !s->syncing) {
                int lo = s->cube.band_lo, hi = s->cube.band_hi;
                if (dlg_detail::parse_int_safe(dlg, IDC_EDT_BLO, lo) &&
                    dlg_detail::parse_int_safe(dlg, IDC_EDT_BHI, hi)) {
                    const int max_b = (std::max)(0, s->cube.nl - 1);
                    s->cube.band_lo = (std::clamp)(lo, 0, max_b);
                    s->cube.band_hi = (std::clamp)(hi, s->cube.band_lo, max_b);
                    s->syncing = true;
                    ::SendDlgItemMessageW(dlg, IDC_SLD_BLO, TBM_SETPOS, TRUE, static_cast<LPARAM>(s->cube.band_lo));
                    ::SendDlgItemMessageW(dlg, IDC_SLD_BHI, TBM_SETPOS, TRUE, static_cast<LPARAM>(s->cube.band_hi));
                    s->syncing = false;
                    Helper::update_peak_label(dlg, s);
                    s->canvas.invalidate();
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->p->cube = std::move(s->cube);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(4151u, L"多通道 / 高光谱化学成像");
    dlg_detail::DlgBuilder db(title.c_str(), 556, 288);
    db.add_groupbox(IDC_GRP_SRC, 10, 8, 198, 72, L"高光谱立方体数据源");
    db.add_button(IDC_BTN_DEMO, 18, 22, 182, 16, L"加载 Si/PMMA 拉曼立方体", false, true);
    db.add_button(IDC_BTN_IMP,  18, 41, 182, 16, L"导入 .m11cube / .csv");
    db.add_button(IDC_BTN_SURF, 18, 60, 182, 16, L"从当前表面生成多尺度立方体");

    db.add_groupbox(IDC_GRP_MODE, 10, 86, 198, 42, L"空间图像合成模式");
    db.add_radio(IDC_RAD_RGB,  18, 100, 180, 12, L"RGB 化学三波段合成", true);
    db.add_radio(IDC_RAD_BAND, 18, 114, 180, 12, L"单波段窗口积分");

    db.add_groupbox(IDC_GRP_BAND, 10, 134, 198, 112, L"波段窗口与典型峰定位");
    db.add_label(IDC_LBL_BLO, 18, 150, 48, 12, L"Band Lo:");
    db.add_edit(IDC_EDT_BLO,  68, 147, 42, 14);
    db.add_trackbar(IDC_SLD_BLO, 114, 145, 88, 18);

    db.add_label(IDC_LBL_BHI, 18, 174, 48, 12, L"Band Hi:");
    db.add_edit(IDC_EDT_BHI,  68, 171, 42, 14);
    db.add_trackbar(IDC_SLD_BHI, 114, 169, 88, 18);

    db.add_button(IDC_BTN_SI,   18,  198, 86, 16, L"Si 520 cm\u207b\u00b9", false, true);
    db.add_button(IDC_BTN_PMMA, 110, 198, 90, 16, L"PMMA 1730 cm\u207b\u00b9");
    db.add_label(IDC_LBL_PEAK, 18, 219, 184, 24, L"主峰读数: --");

    db.add_static_notify(IDC_CANVAS, 216, 10, 330, 244);

    db.add_button(IDOK,     432, 262, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 492, 262, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 26. 真彩光学共定位对话框 (CMD 4302)
// ============================================================================
inline bool ShowColocalizationDlg(CWnd* pParent, ColocDlgParams& p, const mt::StudiableGrid* pTopo) {
    enum {
        IDC_GRP_SRC    = 101,
        IDC_BTN_DEMO   = 102,
        IDC_BTN_IMP    = 103,
        IDC_GRP_XFORM  = 104,
        IDC_LBL_ALPHA  = 105,
        IDC_EDT_ALPHA  = 106,
        IDC_SLD_ALPHA  = 107,
        IDC_LBL_SX     = 108,
        IDC_EDT_SX     = 109,
        IDC_LBL_SY     = 110,
        IDC_EDT_SY     = 111,
        IDC_LBL_ROT    = 112,
        IDC_EDT_ROT    = 113,
        IDC_LBL_SCALE  = 114,
        IDC_EDT_SCALE  = 115,
        IDC_BTN_REG    = 116,
        IDC_CHK_3D     = 117,
        IDC_CHK_WIPE   = 118,
        IDC_LBL_PEARS  = 119,
        IDC_CANVAS     = 120
    };

    struct State {
        ColocDlgParams* p;
        const mt::StudiableGrid* topo;
        m11::coloc::ColocLayerData layer;
        bool overlay_3d = true;
        dlg_detail::OwnerCanvasCtrl canvas;
        RECT img_rc{};
        bool syncing = false;
    } st{ &p, pTopo, p.layer, p.overlay_3d };

    struct Helper {
        static void sync_from_layer(HWND dlg, State* s) {
            s->syncing = true;
            const int apct = (std::clamp)(static_cast<int>(std::llround(s->layer.alpha * 100.0)), 0, 100);
            ::SendDlgItemMessageW(dlg, IDC_SLD_ALPHA, TBM_SETPOS, TRUE, static_cast<LPARAM>(apct));
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ALPHA, static_cast<double>(apct), 0);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SX, s->layer.shift_x_px, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SY, s->layer.shift_y_px, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ROT, s->layer.rot_deg, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SCALE, s->layer.scale, 3);
            ::CheckDlgButton(dlg, IDC_CHK_3D, s->overlay_3d ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_WIPE, s->layer.wipe_mode ? BST_CHECKED : BST_UNCHECKED);
            s->syncing = false;
            update_pearson_label(dlg, s);
            s->canvas.invalidate();
        }

        static void update_pearson_label(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            wchar_t buf[160]{};
            if (!s->layer.active || s->layer.rgb.empty()) {
                std::swprintf(buf, 160,
                              en_ui ? L"Colocalization layer not loaded (click above to load image)"
                                    : L"共定位图层未加载 (点击上方按钮加载光学图像)");
            } else {
                std::swprintf(buf, 160,
                              en_ui ? L"Src: %s (%dx%d) | Pearson r = %.4f"
                                    : L"源: %s (%dx%d) | Pearson r = %.4f",
                              s->layer.source_name.empty() ? L"RGB" : s->layer.source_name.c_str(),
                              s->layer.w, s->layer.h, s->layer.pearson_r);
            }
            ::SetDlgItemTextW(dlg, IDC_LBL_PEARS, buf);
        }

        static void load_demo(HWND dlg, State* s) {
            bool ok = false;
            if (!s->p->default_rgb_path.empty()) {
                ok = m11::coloc::LoadColocRgbFromImageFile(s->p->default_rgb_path, s->layer);
                if (!ok && s->topo && !s->topo->empty()) {
                    if (m11::coloc::GenerateOpticalColocSamplePng(*s->topo, s->p->default_rgb_path)) {
                        ok = m11::coloc::LoadColocRgbFromImageFile(s->p->default_rgb_path, s->layer);
                    }
                }
            }
            if (!ok && s->topo && !s->topo->empty()) {
                const std::wstring tmp_png = m11::portable::ResolveExeDir() + L"\\samples\\StepHeight_Optical_RGB.png";
                if (m11::coloc::GenerateOpticalColocSamplePng(*s->topo, tmp_png)) {
                    ok = m11::coloc::LoadColocRgbFromImageFile(tmp_png, s->layer);
                }
            }
            if (ok) {
                s->layer.shift_x_px = 0.0;
                s->layer.shift_y_px = 0.0;
                s->layer.rot_deg = 0.0;
                s->layer.scale = 1.0;
                sync_from_layer(dlg, s);
            } else {
                dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"未能加载配套光学真彩图，请先打开一个表面文档或手动导入图像。", L"Failed to load matching optical image; open a surface or import an image."));
            }
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::SendDlgItemMessageW(dlg, IDC_SLD_ALPHA, TBM_SETRANGE, FALSE, MAKELPARAM(0, 100));
            ::SendDlgItemMessageW(dlg, IDC_SLD_ALPHA, TBM_SETTICFREQ, 10, 0);

            s->canvas.hover_cursor = IDC_SIZEWE;
            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dib.fill_rect(4, 4, cw - 8, ch - 8, dlg_detail::DibSurface::rgb(255, 255, 255));
                dib.draw_rect_outline(4, 4, cw - 8, ch - 8, dlg_detail::DibSurface::rgb(205, 214, 226));
                const int hdr_h = static_cast<int>(std::llround(22.0 * dpi));
                const int pad = static_cast<int>(std::llround(10.0 * dpi));
                const int px = pad, py = 4 + hdr_h;
                const int pw = (std::max)(24, cw - pad * 2);
                const int ph = (std::max)(24, ch - hdr_h - pad - 4);
                s->img_rc = RECT{ px, py, px + pw, py + ph };

                const bool has_topo = (s->topo && !s->topo->empty());
                const bool has_rgb = (s->layer.active && !s->layer.rgb.empty());
                if (!has_topo && !has_rgb) {
                    HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                    ::SetBkMode(dib.mem_dc, TRANSPARENT);
                    ::SetTextColor(dib.mem_dc, RGB(96, 110, 128));
                    RECT tr{ px, py, px + pw, py + ph };
                    ::DrawTextW(dib.mem_dc,
                                m11::i18n::IsEnglish()
                                    ? L"Click 'Load Matching Optical Image' or 'Import Image / Surface'"
                                    : L"请点击「加载配套光学真彩图」或「导入外部图像/表面」",
                                -1, &tr, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
                    ::SelectObject(dib.mem_dc, of);
                    return;
                }

                double zmin = 1e300, zmax = -1e300;
                int zvalid = 0;
                if (has_topo) {
                    for (double v : s->topo->z_um) {
                        if (std::isfinite(v)) {
                            if (v < zmin) zmin = v;
                            if (v > zmax) zmax = v;
                            ++zvalid;
                        }
                    }
                }
                if (zvalid == 0) { zmin = 0.0; zmax = 0.0; }
                const double zspan = zmax - zmin;
                const double a = (std::clamp)(s->layer.alpha, 0.0, 1.0);
                const int wipe_px = px + static_cast<int>(std::llround((std::clamp)(s->layer.wipe_x, 0.05, 0.95) * pw));

                for (int y = 0; y < ph; ++y) {
                    const double v = static_cast<double>(y) / (std::max)(1, ph - 1);
                    const double fy_t = has_topo ? v * (s->topo->ny - 1) : 0.0;
                    std::uint32_t* row = dib.bits + static_cast<std::size_t>(py + y) * dib.w;
                    for (int x = 0; x < pw; ++x) {
                        const double u = static_cast<double>(x) / (std::max)(1, pw - 1);
                        std::uint8_t tr = 228, tg = 232, tb = 238;
                        if (has_topo) {
                            const double fx_t = u * (s->topo->nx - 1);
                            const double z = mt::sample_bilinear(s->topo->z_um, s->topo->nx, s->topo->ny, fx_t, fy_t);
                            if (std::isfinite(z)) {
                                const double t = (zspan > 1e-12) ? (z - zmin) / zspan : 0.5;
                                m11::colormap_rgb(t, 0, false, tr, tg, tb);
                            }
                        }
                        if (!has_rgb) {
                            row[px + x] = dlg_detail::DibSurface::rgb(tr, tg, tb);
                            continue;
                        }
                        std::uint8_t cr = 0, cg = 0, cb = 0;
                        m11::coloc::SampleAlignedColocRgb(s->layer, u, v, cr, cg, cb);
                        if (s->layer.wipe_mode) {
                            row[px + x] = ((px + x) < wipe_px)
                                ? dlg_detail::DibSurface::rgb(tr, tg, tb)
                                : dlg_detail::DibSurface::rgb(cr, cg, cb);
                        } else {
                            const std::uint8_t mr = static_cast<std::uint8_t>(std::llround((1.0 - a) * tr + a * cr));
                            const std::uint8_t mg = static_cast<std::uint8_t>(std::llround((1.0 - a) * tg + a * cg));
                            const std::uint8_t mb = static_cast<std::uint8_t>(std::llround((1.0 - a) * tb + a * cb));
                            row[px + x] = dlg_detail::DibSurface::rgb(mr, mg, mb);
                        }
                    }
                }
                dib.draw_rect_outline(px, py, pw, ph, dlg_detail::DibSurface::rgb(175, 184, 196));
                if (has_rgb && s->layer.wipe_mode) {
                    dib.fill_rect(wipe_px - 1, py, 3, ph, dlg_detail::DibSurface::rgb(255, 255, 255));
                    dib.fill_rect(wipe_px, py, 1, ph, dlg_detail::DibSurface::rgb(14, 165, 233));
                }

                HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                ::SetBkMode(dib.mem_dc, TRANSPARENT);
                ::SetTextColor(dib.mem_dc, RGB(28, 42, 62));
                wchar_t hdr[128]{};
                const bool en_ui = m11::i18n::IsEnglish();
                std::swprintf(hdr, 128,
                              en_ui ? L"Colocalization (%s) | Pearson r = %.4f"
                                    : L"共定位预览 (%s) | Pearson r = %.4f",
                              s->layer.wipe_mode
                                  ? (en_ui ? L"Left: Topo / Right: RGB Wipe" : L"左:形貌 / 右:真彩 卷帘")
                                  : (en_ui ? L"Alpha Blend" : L"Alpha 混合叠加"),
                              s->layer.pearson_r);
                RECT tr_h{ px, 6, px + pw, py };
                ::DrawTextW(dib.mem_dc, hdr, -1, &tr_h, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                ::SelectObject(dib.mem_dc, of);
            };

            s->canvas.on_mouse = [s](int mx, int, int, int, UINT msg) {
                if (!s->layer.wipe_mode || (msg != WM_LBUTTONDOWN && msg != WM_MOUSEMOVE)) return;
                const int pw = s->img_rc.right - s->img_rc.left;
                if (pw <= 4) return;
                s->layer.wipe_x = (std::clamp)(static_cast<double>(mx - s->img_rc.left) / pw, 0.05, 0.95);
                s->canvas.invalidate();
            };

            s->canvas.attach(dlg, IDC_CANVAS);
            if (!s->layer.active && !s->p->default_rgb_path.empty()) {
                m11::coloc::LoadColocRgbFromImageFile(s->p->default_rgb_path, s->layer);
            }
            Helper::sync_from_layer(dlg, s);
            return TRUE;
        }
        case WM_HSCROLL: {
            if (s && !s->syncing && reinterpret_cast<HWND>(lp) == ::GetDlgItem(dlg, IDC_SLD_ALPHA)) {
                const int ap = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_ALPHA, TBM_GETPOS, 0, 0));
                s->layer.alpha = ap / 100.0;
                s->syncing = true;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_ALPHA, static_cast<double>(ap), 0);
                s->syncing = false;
                s->canvas.invalidate();
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_BTN_DEMO) {
                Helper::load_demo(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_IMP) {
                const bool en_ui = m11::i18n::IsEnglish();
                std::vector<std::wstring> files;
                if (dlg_detail::browse_files_open(
                        dlg,
                        en_ui ? L"Image & Surface (*.png;*.jpg;*.jpeg;*.bmp;*.sur)\0*.png;*.jpg;*.jpeg;*.bmp;*.sur\0All Files (*.*)\0*.*\0"
                              : L"图像与表面 (*.png;*.jpg;*.jpeg;*.bmp;*.sur)\0*.png;*.jpg;*.jpeg;*.bmp;*.sur\0所有文件 (*.*)\0*.*\0",
                        en_ui ? L"Import External Image or Surface Layer"
                              : L"导入外部图像或表面图层", false, files)) {
                    std::wstring low = files[0];
                    for (wchar_t& c : low) c = static_cast<wchar_t>(std::towlower(c));
                    const bool is_sur = (low.size() >= 4 && low.compare(low.size() - 4, 4, L".sur") == 0);
                    const bool ok = is_sur
                        ? m11::coloc::LoadColocFromSurfaceFile(files[0], s->layer)
                        : m11::coloc::LoadColocRgbFromImageFile(files[0], s->layer);
                    if (ok) {
                        Helper::sync_from_layer(dlg, s);
                    } else {
                        dlg_detail::warn_msg(dlg, en_ui ? L"Failed to read selected image or .sur file." : L"未能读取所选图像或 .sur 文件。");
                    }
                }
                return TRUE;
            }
            if (id == IDC_BTN_REG) {
                const bool en_ui = m11::i18n::IsEnglish();
                if (!s->topo || s->topo->empty()) {
                    dlg_detail::warn_msg(dlg, en_ui ? L"No reference 3D surface grid for edge NCC registration." : L"当前无基准三维表面网格，无法执行边缘互相关配准。");
                    return TRUE;
                }
                if (!s->layer.active || s->layer.rgb.empty()) {
                    Helper::load_demo(dlg, s);
                }
                if (s->layer.active && m11::coloc::AutoRegisterColocEdgeNCC(*s->topo, s->layer)) {
                    Helper::sync_from_layer(dlg, s);
                } else {
                    dlg_detail::warn_msg(dlg, en_ui ? L"Auto edge NCC alignment failed; check image and surface dimensions." : L"自动边缘互相关配准失败，请检查图像与表面尺寸。");
                }
                return TRUE;
            }
            if (id == IDC_CHK_3D || id == IDC_CHK_WIPE) {
                s->overlay_3d = (::IsDlgButtonChecked(dlg, IDC_CHK_3D) == BST_CHECKED);
                s->layer.wipe_mode = (::IsDlgButtonChecked(dlg, IDC_CHK_WIPE) == BST_CHECKED);
                s->canvas.invalidate();
                return TRUE;
            }
            if ((id >= IDC_EDT_ALPHA && id <= IDC_EDT_SCALE) && code == EN_CHANGE && !s->syncing) {
                double val = 0.0;
                if (id == IDC_EDT_ALPHA && dlg_detail::parse_double(dlg, IDC_EDT_ALPHA, val)) {
                    s->layer.alpha = (std::clamp)(val / 100.0, 0.0, 1.0);
                    s->syncing = true;
                    ::SendDlgItemMessageW(dlg, IDC_SLD_ALPHA, TBM_SETPOS, TRUE,
                                          static_cast<LPARAM>(std::llround(s->layer.alpha * 100.0)));
                    s->syncing = false;
                    s->canvas.invalidate();
                } else if (id == IDC_EDT_SX && dlg_detail::parse_double(dlg, IDC_EDT_SX, val)) {
                    s->layer.shift_x_px = val;
                    s->canvas.invalidate();
                } else if (id == IDC_EDT_SY && dlg_detail::parse_double(dlg, IDC_EDT_SY, val)) {
                    s->layer.shift_y_px = val;
                    s->canvas.invalidate();
                } else if (id == IDC_EDT_ROT && dlg_detail::parse_double(dlg, IDC_EDT_ROT, val)) {
                    s->layer.rot_deg = val;
                    s->canvas.invalidate();
                } else if (id == IDC_EDT_SCALE && dlg_detail::parse_double(dlg, IDC_EDT_SCALE, val) && val >= 0.1) {
                    s->layer.scale = val;
                    s->canvas.invalidate();
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->p->layer = std::move(s->layer);
                s->p->overlay_3d = s->overlay_3d;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(4302u, L"真彩光学共定位");
    dlg_detail::DlgBuilder db(title.c_str(), 536, 278);
    db.add_groupbox(IDC_GRP_SRC, 10, 8, 216, 54, L"共定位真彩图像源");
    db.add_button(IDC_BTN_DEMO, 18, 22, 200, 16, L"加载配套光学真彩图", false, true);
    db.add_button(IDC_BTN_IMP,  18, 41, 200, 16, L"导入外部图像/表面 (PNG/JPG/BMP/SUR)");

    db.add_groupbox(IDC_GRP_XFORM, 10, 68, 216, 128, L"配准变换与 Alpha 混合");
    db.add_label(IDC_LBL_ALPHA, 18, 84, 52, 12, L"Alpha (%):");
    db.add_edit(IDC_EDT_ALPHA,  72, 81, 36, 14);
    db.add_trackbar(IDC_SLD_ALPHA, 112, 79, 106, 18);

    db.add_label(IDC_LBL_SX, 18,  108, 46, 12, L"Shift X:");
    db.add_edit(IDC_EDT_SX,  66,  105, 44, 14);
    db.add_label(IDC_LBL_SY, 118, 108, 46, 12, L"Shift Y:");
    db.add_edit(IDC_EDT_SY,  166, 105, 50, 14);

    db.add_label(IDC_LBL_ROT,   18,  130, 46, 12, L"Rot (°):");
    db.add_edit(IDC_EDT_ROT,    66,  127, 44, 14);
    db.add_label(IDC_LBL_SCALE, 118, 130, 46, 12, L"Scale:");
    db.add_edit(IDC_EDT_SCALE,  166, 127, 50, 14);

    db.add_button(IDC_BTN_REG, 18, 150, 200, 18, L"自动边缘互相关配准", false, true);
    db.add_checkbox(IDC_CHK_3D,   18, 173, 200, 12, L"开启 3D 表面真彩纹理叠加", true);
    db.add_checkbox(IDC_CHK_WIPE, 18, 188, 200, 12, L"卷帘分屏 Wipe 模式 (拖动白线)", false);

    db.add_label(IDC_LBL_PEARS, 10, 206, 216, 32, L"Pearson r = --");

    db.add_static_notify(IDC_CANVAS, 234, 8, 292, 236);

    db.add_button(IDOK,     412, 252, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 472, 252, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 27. 表面减法差分对话框 (CMD 4228)
// ============================================================================
inline bool ShowSurfaceSubtractDlg(CWnd* pParent, SurfaceSubtractDlgParams& p, const mt::StudiableGrid* pSurfA) {
    enum {
        IDC_GRP_B    = 101,
        IDC_BTN_DEMO = 102,
        IDC_BTN_IMP  = 103,
        IDC_GRP_OPT  = 104,
        IDC_CHK_XY   = 105,
        IDC_CHK_Z    = 106,
        IDC_BTN_RUN  = 107,
        IDC_EDT_MET  = 108,
        IDC_LBL_STAT = 109,
        IDC_CANVAS   = 110
    };

    struct State {
        SurfaceSubtractDlgParams* p;
        const mt::StudiableGrid* surf_a;
        mt::StudiableGrid surf_b;
        m11::coloc::SurfaceDiffResult res;
        bool auto_xy = true;
        bool level_z = true;
        dlg_detail::OwnerCanvasCtrl canvas;
    } st{ &p, pSurfA, p.surf_b, p.result, p.auto_align_xy, p.level_z_bias };

    struct Helper {
        static void update_metrics_ui(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            if (!s->res.ok) {
                ::SetDlgItemTextW(dlg, IDC_LBL_STAT,
                                  en_ui ? L"3-View Preview: Surface A | Surface B | ΔZ (A - B)"
                                        : L"三联预览: Surface A | Surface B | ΔZ (A - B)");
                ::SetDlgItemTextW(dlg, IDC_EDT_MET,
                                  en_ui ? L"Load or import comparison Surface B, then click 'Compute ΔZ Now'."
                                        : L"请加载或导入对比表面 B，然后点击「立即计算 ΔZ」。");
                s->canvas.invalidate();
                return;
            }
            wchar_t hdr[180]{};
            std::swprintf(hdr, 180,
                          en_ui ? L"Shift=(%.2f, %.2f) px | ZBias=%.3f µm | ΔV⁻=%.1f µm³ | RMS=%.3f µm"
                                : L"对齐=(%.2f, %.2f) px | ZBias=%.3f µm | ΔV⁻=%.1f µm³ | RMS=%.3f µm",
                          s->res.shift_x_px, s->res.shift_y_px, s->res.z_bias_um,
                          s->res.wear_vol_um3, s->res.rms_um);
            ::SetDlgItemTextW(dlg, IDC_LBL_STAT, hdr);

            wchar_t met[384]{};
            std::swprintf(met, 384,
                          en_ui ? L"XY Shift: (%.3f, %.3f) px\r\n"
                                  L"Global Z Bias: %.4f µm\r\n"
                                  L"Wear Volume ΔV⁻: %.2f µm³\r\n"
                                  L"Deposit Volume ΔV⁺: %.2f µm³\r\n"
                                  L"Max Abs Dev: %.4f µm\r\n"
                                  L"RMS Deviation: %.4f µm"
                                : L"XY 配准位移: (%.3f, %.3f) px\r\n"
                                  L"全局 Z 偏差: %.4f µm\r\n"
                                  L"磨损体积 ΔV⁻: %.2f µm³\r\n"
                                  L"沉积体积 ΔV⁺: %.2f µm³\r\n"
                                  L"最大绝对偏差: %.4f µm\r\n"
                                  L"均方根差 RMS: %.4f µm",
                          s->res.shift_x_px, s->res.shift_y_px, s->res.z_bias_um,
                          s->res.wear_vol_um3, s->res.deposit_vol_um3,
                          s->res.max_abs_um, s->res.rms_um);
            ::SetDlgItemTextW(dlg, IDC_EDT_MET, met);
            s->canvas.invalidate();
        }

        static void run_diff(HWND dlg, State* s) {
            s->auto_xy = (::IsDlgButtonChecked(dlg, IDC_CHK_XY) == BST_CHECKED);
            s->level_z = (::IsDlgButtonChecked(dlg, IDC_CHK_Z) == BST_CHECKED);
            if (s->surf_a && !s->surf_a->empty() && !s->surf_b.empty()) {
                s->res = m11::coloc::ComputeSurfaceSubtraction(*s->surf_a, s->surf_b, s->auto_xy, s->level_z);
            } else {
                s->res = m11::coloc::SurfaceDiffResult{};
            }
            update_metrics_ui(dlg, s);
        }

        static void load_demo(HWND dlg, State* s) {
            mt::CppRefDll dummy;
            std::wstring path = s->p->default_wear_path;
            if (path.empty()) {
                path = m11::portable::ResolveExeDir() + L"\\samples\\StepHeight_AfterWear.sur";
            }
            mt::StudiableGrid g;
            bool ok = mt::load_file_native(path, dummy, g);
            if (!ok && s->surf_a && !s->surf_a->empty()) {
                if (m11::coloc::GenerateWearSampleSur(*s->surf_a, path)) {
                    ok = mt::load_file_native(path, dummy, g);
                }
            }
            if (ok && !g.empty()) {
                s->surf_b = std::move(g);
                run_diff(dlg, s);
            } else {
                dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"未能加载磨损后对比样件，请确认已打开基准表面 A 或手动导入表面 B。", L"Failed to load worn sample; open Surface A first or import Surface B."));
            }
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::CheckDlgButton(dlg, IDC_CHK_XY, s->auto_xy ? BST_CHECKED : BST_UNCHECKED);
            ::CheckDlgButton(dlg, IDC_CHK_Z, s->level_z ? BST_CHECKED : BST_UNCHECKED);

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                const int gap = 4;
                const int tile_w = (cw - gap * 4) / 3;
                const int tile_h = ch - gap * 2;
                mt::StudiableGrid empty_g;
                const mt::StudiableGrid& gA = (s->surf_a && !s->surf_a->empty()) ? *s->surf_a : empty_g;
                const mt::StudiableGrid& gB = s->res.ok ? s->res.aligned_b : s->surf_b;
                const mt::StudiableGrid& gD = s->res.ok ? s->res.diff_grid : empty_g;

                const bool en_ui = m11::i18n::IsEnglish();
                dlg_detail::draw_grid_tile_to_dib(dib, gA, gap, gap, tile_w, tile_h,
                                                 en_ui ? L"Surface A (Ref)" : L"Surface A (参考)", L"µm", hf, dpi, 0);
                dlg_detail::draw_grid_tile_to_dib(dib, gB, gap * 2 + tile_w, gap, tile_w, tile_h,
                                                 en_ui ? L"Surface B (Aligned)" : L"Surface B (对齐)", L"µm", hf, dpi, 0);
                dlg_detail::draw_grid_tile_to_dib(dib, gD, gap * 3 + tile_w * 2, gap,
                                                 cw - (gap * 4 + tile_w * 2), tile_h,
                                                 L"\u0394Z (A - B)", L"µm", hf, dpi, 0);
            };
            s->canvas.attach(dlg, IDC_CANVAS);

            if (s->surf_b.empty() && !s->p->default_wear_path.empty()) {
                mt::CppRefDll dummy;
                mt::load_file_native(s->p->default_wear_path, dummy, s->surf_b);
            }
            if (s->surf_a && !s->surf_a->empty() && !s->surf_b.empty() && !s->res.ok) {
                Helper::run_diff(dlg, s);
            } else {
                Helper::update_metrics_ui(dlg, s);
            }
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (!s) break;
            if (id == IDC_BTN_DEMO) {
                Helper::load_demo(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_IMP) {
                const bool en_ui = m11::i18n::IsEnglish();
                std::vector<std::wstring> files;
                if (dlg_detail::browse_files_open(
                        dlg,
                        en_ui ? L"Surface Files (*.sur;*.txt;*.csv)\0*.sur;*.txt;*.csv\0All Files (*.*)\0*.*\0"
                              : L"表面数据 (*.sur;*.txt;*.csv)\0*.sur;*.txt;*.csv\0所有文件 (*.*)\0*.*\0",
                        en_ui ? L"Import Comparison Surface B (.sur/.txt/.csv)"
                              : L"导入对比表面 B (.sur/.txt/.csv)", false, files)) {
                    mt::CppRefDll dummy;
                    mt::StudiableGrid g;
                    if (mt::load_file_native(files[0], dummy, g) && !g.empty()) {
                        s->surf_b = std::move(g);
                        Helper::run_diff(dlg, s);
                    } else {
                        dlg_detail::warn_msg(dlg, en_ui ? L"Failed to read selected Surface B file." : L"未能读取所选对比表面文件。");
                    }
                }
                return TRUE;
            }
            if (id == IDC_CHK_XY || id == IDC_CHK_Z || id == IDC_BTN_RUN) {
                Helper::run_diff(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                if (s->surf_a && !s->surf_a->empty() && !s->surf_b.empty() && !s->res.ok) {
                    s->res = m11::coloc::ComputeSurfaceSubtraction(*s->surf_a, s->surf_b, s->auto_xy, s->level_z);
                }
                s->p->surf_b = std::move(s->surf_b);
                s->p->result = std::move(s->res);
                s->p->auto_align_xy = s->auto_xy;
                s->p->level_z_bias = s->level_z;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = dlg_detail::loc_cmd_label(4228u, L"表面减法差分");
    title += L" (\u0394Z = Surface A - Surface B)";
    dlg_detail::DlgBuilder db(title.c_str(), 592, 278);
    db.add_groupbox(IDC_GRP_B, 10, 8, 192, 54, L"对比表面 B 数据源");
    db.add_button(IDC_BTN_DEMO, 18, 22, 176, 16, L"加载磨损后对比样件", false, true);
    db.add_button(IDC_BTN_IMP,  18, 41, 176, 16, L"导入表面 B (.sur/.txt/.csv)");

    db.add_groupbox(IDC_GRP_OPT, 10, 68, 192, 68, L"配准与基准扣除选项");
    db.add_checkbox(IDC_CHK_XY, 18, 83, 178, 12, L"自动 XY 相位相关对齐与基准配准", true);
    db.add_checkbox(IDC_CHK_Z,  18, 99, 178, 12, L"自动扣除全局 Z 偏差", false);
    db.add_button(IDC_BTN_RUN,  18, 114, 176, 17, L"立即计算 \u0394Z", false, true);

    db.add_multiline_readonly_edit(IDC_EDT_MET, 10, 144, 192, 100);

    db.add_label(IDC_LBL_STAT, 210, 10, 372, 13, L"三联预览: Surface A | Surface B | ΔZ (A - B)", SS_ENDELLIPSIS | SS_NOPREFIX);
    db.add_static_notify(IDC_CANVAS, 210, 26, 372, 218);

    db.add_button(IDOK,     468, 252, 54, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 528, 252, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 28. 多样本批量统计与 SPC 控制图对话框 (Step 11)
// ============================================================================
struct BatchProcessDlgParams {
    std::vector<std::wstring> selected_files;
    std::wstring samples_dir;
    std::vector<mt::OpRecord> ops;
    mt::CppRefDll* cpp_dll = nullptr;
    mt::PipelineConfig pipe_cfg;
    int param_idx = 0; // default Sa (or 21 Ra for 1D profile)
    bool use_custom_tol = false;
    double tol_min = 0.0;
    double tol_max = 25.0;
    m11::batch::BatchSpcSummary summary;
    std::vector<std::wstring> preset_files;
    std::function<bool(const std::vector<std::wstring>& samplePaths,
                       const std::wstring& savePdfPath,
                       std::wstring& outStatus)> on_export_pdf_book;
};

namespace dlg_detail {

inline std::vector<std::wstring> scan_batch_sample_files(const std::wstring& dir_in) {
    std::vector<std::wstring> files;
    std::wstring dir = dir_in.empty() ? (m11::portable::ResolveExeDir() + L"\\samples") : dir_in;
    if (dir.empty()) return files;
    if (dir.back() != L'\\' && dir.back() != L'/') dir.push_back(L'\\');
    std::wstring pat = dir + L"*.*";
    WIN32_FIND_DATAW fd{};
    HANDLE hf = ::FindFirstFileW(pat.c_str(), &fd);
    if (hf == INVALID_HANDLE_VALUE) return files;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        std::wstring fn(fd.cFileName);
        std::wstring low = fn;
        for (wchar_t& c : low) c = static_cast<wchar_t>(std::towlower(c));
        auto has_ext = [&](const wchar_t* ext) {
            const std::size_t el = std::wcslen(ext);
            return low.size() >= el && low.compare(low.size() - el, el, ext) == 0;
        };
        if (has_ext(L".sur") || has_ext(L".pro") || has_ext(L".xyz") ||
            has_ext(L".sdf") || has_ext(L".x3p")) {
            files.push_back(dir + fn);
        }
    } while (::FindNextFileW(hf, &fd));
    ::FindClose(hf);
    std::sort(files.begin(), files.end());
    return files;
}

inline void draw_spc_chart_to_dib(
    DibSurface& dib,
    const m11::batch::BatchSpcSummary& spc,
    int cw, int ch, HFONT hf, double dpi
) {
    dib.fill_rect(4, 4, cw - 8, ch - 8, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(4, 4, cw - 8, ch - 8, DibSurface::rgb(205, 214, 226));

    const bool en_ui = m11::i18n::IsEnglish();
    if (spc.rows.empty()) {
        HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
        ::SetBkMode(dib.mem_dc, TRANSPARENT);
        ::SetTextColor(dib.mem_dc, RGB(96, 110, 128));
        RECT tr{ 14, 14, cw - 14, ch - 14 };
        ::DrawTextW(dib.mem_dc,
                    en_ui ? L"Click 'Load Built-in Batch Samples' or 'Select Files on Disk...' to run SPC analysis"
                          : L"请点击「一键加载内置样件批次」或「多选磁盘样件...」运行多样本 SPC 控制图分析",
                    -1, &tr, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
        ::SelectObject(dib.mem_dc, of);
        return;
    }

    const int hdr_h = static_cast<int>(std::llround(38.0 * dpi));
    const int pad_l = static_cast<int>(std::llround(64.0 * dpi));
    const int pad_r = static_cast<int>(std::llround(106.0 * dpi));
    const int pad_b = static_cast<int>(std::llround(24.0 * dpi));
    const int px = 4 + pad_l;
    const int py = 4 + hdr_h;
    const int pw = (std::max)(32, cw - 8 - pad_l - pad_r);
    const int ph = (std::max)(32, ch - 8 - hdr_h - pad_b);

    double y_lo = (std::isfinite(spc.lcl) && std::isfinite(spc.min_val))
        ? (std::min)(spc.lcl, spc.min_val) : 0.0;
    double y_hi = (std::isfinite(spc.ucl) && std::isfinite(spc.max_val))
        ? (std::max)(spc.ucl, spc.max_val) : 1.0;
    for (const auto& r : spc.rows) {
        if (r.ok && std::isfinite(r.param_val)) {
            y_lo = (std::min)(y_lo, r.param_val);
            y_hi = (std::max)(y_hi, r.param_val);
        }
    }
    if (!std::isfinite(y_lo) || !std::isfinite(y_hi)) { y_lo = 0.0; y_hi = 1.0; }
    double span = y_hi - y_lo;
    if (span < 1e-6) {
        const double center = std::isfinite(spc.mean) ? spc.mean : y_lo;
        y_lo = center - 1.0;
        y_hi = center + 1.0;
    } else {
        y_lo -= span * 0.12;
        y_hi += span * 0.12;
    }
    const double eff_span = (std::max)(1e-9, y_hi - y_lo);
    auto val_to_y = [&](double v) -> Gdiplus::REAL {
        const double fv = std::isfinite(v) ? v : y_lo;
        const double t = (std::clamp)((fv - y_lo) / eff_span, 0.0, 1.0);
        return static_cast<Gdiplus::REAL>(py + ph - t * (ph - 4) - 2);
    };

    m11::coloc::detail::ensure_gdiplus_started();
    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    Gdiplus::Pen grid_pen(Gdiplus::Color(255, 234, 240, 247), 1.0f);
    for (int k = 1; k <= 3; ++k) {
        const Gdiplus::REAL gy = static_cast<Gdiplus::REAL>(py + (ph * k) / 4);
        gr.DrawLine(&grid_pen, static_cast<Gdiplus::REAL>(px), gy,
                    static_cast<Gdiplus::REAL>(px + pw), gy);
    }
    dib.draw_rect_outline(px, py, pw, ph, DibSurface::rgb(175, 184, 196));

    // Red dashed UCL & LCL
    Gdiplus::Pen lim_pen(Gdiplus::Color(230, 220, 38, 38), static_cast<Gdiplus::REAL>(1.3 * dpi));
    lim_pen.SetDashStyle(Gdiplus::DashStyleDash);
    const Gdiplus::REAL y_ucl = val_to_y(spc.ucl);
    const Gdiplus::REAL y_lcl = val_to_y(spc.lcl);
    gr.DrawLine(&lim_pen, static_cast<Gdiplus::REAL>(px), y_ucl, static_cast<Gdiplus::REAL>(px + pw), y_ucl);
    gr.DrawLine(&lim_pen, static_cast<Gdiplus::REAL>(px), y_lcl, static_cast<Gdiplus::REAL>(px + pw), y_lcl);

    // Green dashed Mean
    Gdiplus::Pen mean_pen(Gdiplus::Color(235, 22, 163, 74), static_cast<Gdiplus::REAL>(1.5 * dpi));
    mean_pen.SetDashStyle(Gdiplus::DashStyleDash);
    const Gdiplus::REAL y_mean = val_to_y(spc.mean);
    gr.DrawLine(&mean_pen, static_cast<Gdiplus::REAL>(px), y_mean, static_cast<Gdiplus::REAL>(px + pw), y_mean);

    // Data polyline + Pass/Fail points
    const int n = static_cast<int>(spc.rows.size());
    std::vector<Gdiplus::PointF> pts;
    std::vector<bool> pass_flags;
    pts.reserve(static_cast<std::size_t>(n));
    pass_flags.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        const auto& r = spc.rows[static_cast<std::size_t>(i)];
        if (!r.ok || !std::isfinite(r.param_val)) continue;
        const Gdiplus::REAL cx = (n <= 1)
            ? static_cast<Gdiplus::REAL>(px + pw * 0.5)
            : static_cast<Gdiplus::REAL>(px + 10 + (static_cast<double>(i) / (n - 1)) * (std::max)(8, pw - 20));
        pts.emplace_back(cx, val_to_y(r.param_val));
        pass_flags.push_back(r.pass);
    }
    if (pts.size() >= 2) {
        Gdiplus::Pen line_pen(Gdiplus::Color(255, 37, 99, 235), static_cast<Gdiplus::REAL>(1.6 * dpi));
        gr.DrawLines(&line_pen, pts.data(), static_cast<INT>(pts.size()));
    }
    Gdiplus::SolidBrush br_pass(Gdiplus::Color(255, 22, 163, 74));
    Gdiplus::SolidBrush br_fail(Gdiplus::Color(255, 220, 38, 38));
    Gdiplus::Pen pt_edge(Gdiplus::Color(255, 255, 255, 255), 1.0f);
    const Gdiplus::REAL rad = static_cast<Gdiplus::REAL>(3.6 * dpi);
    for (std::size_t i = 0; i < pts.size(); ++i) {
        Gdiplus::SolidBrush* br = pass_flags[i] ? &br_pass : &br_fail;
        gr.FillEllipse(br, pts[i].X - rad, pts[i].Y - rad, rad * 2.0f, rad * 2.0f);
        gr.DrawEllipse(&pt_edge, pts[i].X - rad, pts[i].Y - rad, rad * 2.0f, rad * 2.0f);
    }

    HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
    ::SetBkMode(dib.mem_dc, TRANSPARENT);
    ::SetTextColor(dib.mem_dc, RGB(28, 42, 62));
    wchar_t hdr[160]{};
    std::swprintf(hdr, 160,
                  en_ui ? L"%s (%s) SPC Chart | Pass %.1f%% | Mean=%.3f | Cpk=%.2f"
                        : L"%s (%s) SPC 控制图 | 合格 %.1f%% | Mean=%.3f | Cpk=%.2f",
                  spc.param_name.c_str(), spc.param_unit.c_str(),
                  spc.pass_rate_pct, spc.mean, spc.cpk);
    const int title_bot = 4 + static_cast<int>(std::llround(20.0 * dpi));
    RECT tr_h{ 10, 4, cw - 10, (std::min)(py - static_cast<int>(std::llround(10.0 * dpi)), title_bot) };
    ::DrawTextW(dib.mem_dc, hdr, -1, &tr_h, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    ::SelectObject(dib.mem_dc, of);

    // GDI+ NoWrap | NoClip crisp Y-axis ticks & right-side UCL/μ/LCL labels
    const Gdiplus::REAL dpi_f = static_cast<Gdiplus::REAL>(dpi);
    Gdiplus::Font tick_font(L"Microsoft YaHei UI", 8.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::StringFormat sf_right;
    sf_right.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_right.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_right.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

    Gdiplus::StringFormat sf_left;
    sf_left.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_left.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_left.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

    Gdiplus::SolidBrush br_axis(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::SolidBrush br_lim(Gdiplus::Color(255, 185, 28, 28));
    Gdiplus::SolidBrush br_mu(Gdiplus::Color(255, 21, 128, 61));

    wchar_t btop[32]{}, bbot[32]{};
    std::swprintf(btop, 32, L"%.2f", y_hi);
    std::swprintf(bbot, 32, L"%.2f", y_lo);
    const Gdiplus::REAL lbl_h = 20.0f * dpi_f;
    gr.DrawString(btop, -1, &tick_font,
                  Gdiplus::RectF(4.0f, static_cast<Gdiplus::REAL>(py) - 10.0f * dpi_f,
                                 static_cast<Gdiplus::REAL>(pad_l) - 6.0f, lbl_h),
                  &sf_right, &br_axis);
    gr.DrawString(bbot, -1, &tick_font,
                  Gdiplus::RectF(4.0f, static_cast<Gdiplus::REAL>(py + ph) - 10.0f * dpi_f,
                                 static_cast<Gdiplus::REAL>(pad_l) - 6.0f, lbl_h),
                  &sf_right, &br_axis);

    const Gdiplus::REAL rx = static_cast<Gdiplus::REAL>(px + pw + 4);
    const Gdiplus::REAL rw = (std::max)(24.0f, static_cast<Gdiplus::REAL>(pad_r) - 8.0f);
    Gdiplus::REAL ty_ucl = y_ucl;
    Gdiplus::REAL ty_mu = y_mean;
    Gdiplus::REAL ty_lcl = y_lcl;
    const Gdiplus::REAL min_gap = 13.0f * dpi_f;
    if (std::abs(ty_ucl - ty_mu) < min_gap) ty_ucl = ty_mu - min_gap;
    if (std::abs(ty_lcl - ty_mu) < min_gap) ty_lcl = ty_mu + min_gap;

    wchar_t bucl[40]{}, blcl[40]{}, bmu[40]{};
    std::swprintf(bucl, 40, L"UCL %.2f", spc.ucl);
    std::swprintf(blcl, 40, L"LCL %.2f", spc.lcl);
    std::swprintf(bmu,  40, L"\u03BC %.2f", spc.mean);
    gr.DrawString(bucl, -1, &tick_font, Gdiplus::RectF(rx, ty_ucl - 10.0f * dpi_f, rw, lbl_h), &sf_left, &br_lim);
    gr.DrawString(bmu,  -1, &tick_font, Gdiplus::RectF(rx, ty_mu  - 10.0f * dpi_f, rw, lbl_h), &sf_left, &br_mu);
    gr.DrawString(blcl, -1, &tick_font, Gdiplus::RectF(rx, ty_lcl - 10.0f * dpi_f, rw, lbl_h), &sf_left, &br_lim);

    HGDIOBJ of2 = ::SelectObject(dib.mem_dc, hf);
    ::SetTextColor(dib.mem_dc, RGB(80, 94, 112));
    wchar_t bx_l[24]{}, bx_r[24]{};
    std::swprintf(bx_l, 24, L"#1");
    std::swprintf(bx_r, 24, L"#%d", n);
    RECT tr_xl{ px, py + ph + 3, px + 44, ch - 5 };
    RECT tr_xr{ px + pw - 54, py + ph + 3, px + pw, ch - 5 };
    ::DrawTextW(dib.mem_dc, bx_l, -1, &tr_xl, DT_LEFT | DT_TOP | DT_SINGLELINE);
    ::DrawTextW(dib.mem_dc, bx_r, -1, &tr_xr, DT_RIGHT | DT_TOP | DT_SINGLELINE);
    ::SelectObject(dib.mem_dc, of2);
}

} // namespace dlg_detail

inline bool ShowBatchProcessDlg(CWnd* pParent, BatchProcessDlgParams& p) {
    enum {
        IDC_GRP_PARAM  = 101,
        IDC_LBL_PARAM  = 102,
        IDC_CMB_PARAM  = 103,
        IDC_CHK_TOL    = 104,
        IDC_LBL_LCL    = 105,
        IDC_EDT_LCL    = 106,
        IDC_LBL_UCL    = 107,
        IDC_EDT_UCL    = 108,
        IDC_GRP_FILES  = 109,
        IDC_BTN_DEMO   = 110,
        IDC_BTN_BROWSE = 111,
        IDC_BTN_RUN    = 112,
        IDC_BTN_CSV    = 113,
        IDC_LBL_FILES   = 114,
        IDC_CANVAS      = 115,
        IDC_EDT_SPC     = 116,
        IDC_BTN_PDFBOOK = 117
    };

    struct State {
        BatchProcessDlgParams* p;
        std::vector<std::wstring> files;
        int param_idx = 0;
        bool use_tol = false;
        double lcl = 0.0;
        double ucl = 25.0;
        m11::batch::BatchSpcSummary summary;
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
    } st{ &p, p.selected_files, p.param_idx, p.use_custom_tol, p.tol_min, p.tol_max, p.summary };

    struct Helper {
        static void update_ui(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            wchar_t fbuf[128]{};
            std::swprintf(fbuf, 128, en_ui ? L"Selected Samples: %zu" : L"已选择样件数: %zu", s->files.size());
            ::SetDlgItemTextW(dlg, IDC_LBL_FILES, fbuf);

            if (s->summary.rows.empty()) {
                ::SetDlgItemTextW(dlg, IDC_EDT_SPC,
                                  en_ui ? L"No batch evaluation results yet. Load built-in samples or pick files from disk."
                                        : L"暂无批次评估结果。请加载内置样件或从磁盘多选文件。");
                s->canvas.invalidate();
                return;
            }

            std::size_t ok_n = 0;
            for (const auto& r : s->summary.rows) if (r.ok) ++ok_n;

            std::wstring txt;
            txt.reserve(768);
            wchar_t head[256]{};
            std::swprintf(head, 256,
                          en_ui ? L"Samples N=%zu (Valid %zu) | Pass %.1f%% | Mean=%.4f | σ=%.4f\r\n"
                                  L"Min=%.4f..Max=%.4f | Range=%.4f | Cp=%.3f | Cpk=%.3f\r\n"
                                : L"样本数 N=%zu (有效 %zu) | 合格率 %.1f%% | Mean=%.4f | σ=%.4f\r\n"
                                  L"Min=%.4f..Max=%.4f | Range=%.4f | Cp=%.3f | Cpk=%.3f\r\n",
                          s->summary.rows.size(), ok_n, s->summary.pass_rate_pct,
                          s->summary.mean, s->summary.stddev,
                          s->summary.min_val, s->summary.max_val, s->summary.range_val,
                          s->summary.cp, s->summary.cpk);
            txt += head;

            const std::size_t show_n = (std::min)(s->summary.rows.size(), static_cast<std::size_t>(12));
            for (std::size_t i = 0; i < show_n; ++i) {
                const auto& r = s->summary.rows[i];
                wchar_t line[200]{};
                if (r.ok) {
                    const wchar_t* pf = r.pass ? (en_ui ? L"PASS" : L"合格") : (en_ui ? L"FAIL" : L"超差");
                    std::swprintf(line, 200, L"#%zu [%s] %s: %.4f %s (Sa=%.3f, Sq=%.3f, Sz=%.3f)\r\n",
                                  i + 1, pf,
                                  r.name.c_str(), r.param_val, s->summary.param_unit.c_str(),
                                  r.sa, r.sq, r.sz);
                } else {
                    std::swprintf(line, 200, en_ui ? L"#%zu [ERR] %s\r\n" : L"#%zu [失败] %s\r\n", i + 1, r.name.c_str());
                }
                txt += line;
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_SPC, txt.c_str());
            s->canvas.invalidate();
        }

        static void run_eval(HWND dlg, State* s) {
            int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PARAM, CB_GETCURSEL, 0, 0));
            s->param_idx = (sel >= 0 && sel < mt::kParamCount) ? sel : 0;
            s->use_tol = (::IsDlgButtonChecked(dlg, IDC_CHK_TOL) == BST_CHECKED);
            double v1 = s->lcl, v2 = s->ucl;
            if (dlg_detail::parse_double(dlg, IDC_EDT_LCL, v1)) s->lcl = v1;
            if (dlg_detail::parse_double(dlg, IDC_EDT_UCL, v2)) s->ucl = v2;
            if (s->lcl > s->ucl) std::swap(s->lcl, s->ucl);

            if (!s->files.empty()) {
                mt::CppRefDll local_dummy;
                mt::CppRefDll& dll_ref = (s->p->cpp_dll != nullptr) ? *(s->p->cpp_dll) : local_dummy;
                s->summary = m11::batch::RunBatchSpcEvaluation(
                    s->files, dll_ref, s->p->ops, s->p->pipe_cfg,
                    s->param_idx, s->use_tol, s->lcl, s->ucl);
                s->summary.active = !s->summary.rows.empty();
            } else {
                s->summary = m11::batch::BatchSpcSummary{};
            }
            update_ui(dlg, s);
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_PARAM);
            const bool en_ui = m11::i18n::IsEnglish();
            for (int i = 0; i < mt::kParamCount; ++i) {
                const wchar_t* zh = nullptr;
                const auto& meta = mt::get_param_meta(i, &zh);
                const wchar_t* desc = en_ui ? meta.desc : (zh ? zh : meta.desc);
                wchar_t item[160]{};
                std::swprintf(item, 160, L"%s (%s) \x2014 %s",
                              meta.symbol ? meta.symbol : L"?",
                              meta.unit ? meta.unit : L"",
                              desc ? desc : L"");
                ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
            }
            const int pid = (std::clamp)(s->param_idx, 0, mt::kParamCount - 1);
            ::SendMessageW(cmb, CB_SETCURSEL, static_cast<WPARAM>(pid), 0);

            s->syncing = true;
            ::CheckDlgButton(dlg, IDC_CHK_TOL, s->use_tol ? BST_CHECKED : BST_UNCHECKED);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_LCL, s->lcl, 3);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_UCL, s->ucl, 3);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_LCL), s->use_tol ? TRUE : FALSE);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_UCL), s->use_tol ? TRUE : FALSE);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_spc_chart_to_dib(dib, s->summary, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_CANVAS);

            if (!s->p->preset_files.empty()) {
                s->files = s->p->preset_files;
                Helper::run_eval(dlg, s);
            } else if (!s->files.empty() && !s->summary.active) {
                Helper::run_eval(dlg, s);
            } else {
                Helper::update_ui(dlg, s);
            }
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_CHK_TOL) {
                const BOOL en = (::IsDlgButtonChecked(dlg, IDC_CHK_TOL) == BST_CHECKED) ? TRUE : FALSE;
                ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_LCL), en);
                ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_UCL), en);
                if (!s->syncing && !s->files.empty()) Helper::run_eval(dlg, s);
                return TRUE;
            }
            if (id == IDC_CMB_PARAM && code == CBN_SELCHANGE) {
                if (!s->syncing && !s->files.empty()) Helper::run_eval(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_DEMO) {
                std::vector<std::wstring> found = dlg_detail::scan_batch_sample_files(s->p->samples_dir);
                if (!found.empty()) {
                    s->files = std::move(found);
                    Helper::run_eval(dlg, s);
                } else {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"未在 samples 目录找到受支持样件 (.sur/.pro/.xyz/.sdf/.x3p)。", L"No supported sample files found in samples folder (.sur/.pro/.xyz/.sdf/.x3p)."));
                }
                return TRUE;
            }
            if (id == IDC_BTN_BROWSE) {
                const bool en_ui = m11::i18n::IsEnglish();
                std::vector<std::wstring> picked;
                if (dlg_detail::browse_files_open(
                        dlg,
                        en_ui ? L"Metrology Files (*.sur;*.pro;*.xyz;*.sdf;*.x3p)\0*.sur;*.pro;*.xyz;*.sdf;*.x3p\0All Files (*.*)\0*.*\0"
                              : L"计量表面/轮廓文件 (*.sur;*.pro;*.xyz;*.sdf;*.x3p)\0*.sur;*.pro;*.xyz;*.sdf;*.x3p\0所有文件 (*.*)\0*.*\0",
                        en_ui ? L"Select Multiple Sample Files for Batch SPC"
                              : L"多选磁盘样件进行批量 SPC 评估", true, picked)) {
                    s->files = std::move(picked);
                    Helper::run_eval(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_RUN) {
                Helper::run_eval(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_CSV) {
                const bool en_ui = m11::i18n::IsEnglish();
                if (s->summary.rows.empty()) {
                    dlg_detail::warn_msg(dlg, en_ui ? L"Load samples and compute SPC statistics before exporting CSV." : L"请先加载样件并计算 SPC 统计后再导出 CSV。");
                    return TRUE;
                }
                std::wstring out_csv;
                if (dlg_detail::browse_file_save(
                        dlg,
                        en_ui ? L"CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0"
                              : L"CSV 文件 (*.csv)\0*.csv\0所有文件 (*.*)\0*.*\0",
                        L"csv", L"Batch_SPC_Summary.csv",
                        en_ui ? L"Export Batch SPC Summary CSV" : L"导出批次汇总 CSV", out_csv)) {
                    if (!m11::batch::ExportBatchSpcCsv(out_csv, s->summary)) {
                        dlg_detail::warn_msg(dlg, en_ui ? L"Failed to export CSV; check path permissions." : L"导出 CSV 失败，请检查目标路径权限。");
                    } else {
                        dlg_detail::ensure_file_utf8_bom(out_csv);
                    }
                }
                return TRUE;
            }
            if (id == IDC_BTN_PDFBOOK) {
                const bool en_ui = m11::i18n::IsEnglish();
                if (s->files.empty()) {
                    dlg_detail::warn_msg(dlg, en_ui ? L"Load samples before exporting Batch PDF Book."
                                                    : L"请先加载样件后再导出多页批处理 PDF 报告册。");
                    return TRUE;
                }
                if (!s->p->on_export_pdf_book) {
                    dlg_detail::warn_msg(dlg, en_ui ? L"Batch PDF Book exporter callback is not connected."
                                                    : L"批处理 PDF 报告册导出回调未连接。");
                    return TRUE;
                }
                std::wstring out_pdf;
                if (dlg_detail::browse_file_save(
                        dlg,
                        en_ui ? L"PDF Files (*.pdf)\0*.pdf\0All Files (*.*)\0*.*\0"
                              : L"PDF 文件 (*.pdf)\0*.pdf\0所有文件 (*.*)\0*.*\0",
                        L"pdf", L"Batch_SPC_Book.pdf",
                        en_ui ? L"Export Batch PDF Book" : L"导出多页批处理 PDF 报告册", out_pdf)) {
                    std::wstring status;
                    const bool ok = s->p->on_export_pdf_book(s->files, out_pdf, status);
                    if (status.empty()) {
                        status = ok
                            ? (en_ui ? L"Batch PDF Book exported." : L"多页批处理 PDF 报告册导出成功。")
                            : (en_ui ? L"Failed to export Batch PDF Book." : L"多页批处理 PDF 报告册导出失败。");
                    }
                    ::SetDlgItemTextW(dlg, IDC_LBL_FILES, status.c_str());
                    std::wstring cur_spc = dlg_detail::get_dlg_text(dlg, IDC_EDT_SPC);
                    std::wstring updated = L"[PDF Book] " + status + (cur_spc.empty() ? L"" : (L"\r\n" + cur_spc));
                    ::SetDlgItemTextW(dlg, IDC_EDT_SPC, updated.c_str());
                    if (!ok) {
                        dlg_detail::warn_msg(dlg, status.c_str());
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                if (!s->files.empty() && !s->summary.active) {
                    Helper::run_eval(dlg, s);
                }
                s->p->selected_files = std::move(s->files);
                s->p->param_idx = s->param_idx;
                s->p->use_custom_tol = s->use_tol;
                s->p->tol_min = s->lcl;
                s->p->tol_max = s->ucl;
                s->p->summary = std::move(s->summary);
                s->p->summary.active = !s->p->summary.rows.empty();
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    std::wstring title = L"多样本批量统计与 SPC 控制图";
    dlg_detail::DlgBuilder db(title.c_str(), 578, 294);
    db.add_groupbox(IDC_GRP_PARAM, 10, 8, 202, 86, L"统计参数与控制限 (LCL / UCL)");
    db.add_label(IDC_LBL_PARAM, 18, 24, 34, 12, L"参数:");
    db.add_combo(IDC_CMB_PARAM, 54, 21, 150, 180);
    db.add_checkbox(IDC_CHK_TOL, 18, 44, 188, 12, L"启用上下公差控制限 (LCL / UCL)", true);
    db.add_label(IDC_LBL_LCL, 18,  66, 26, 12, L"LCL:");
    db.add_edit(IDC_EDT_LCL,  46,  63, 52, 15);
    db.add_label(IDC_LBL_UCL, 108, 66, 26, 12, L"UCL:");
    db.add_edit(IDC_EDT_UCL,  136, 63, 66, 15);

    db.add_groupbox(IDC_GRP_FILES, 10, 102, 202, 144, L"批量样本源与操作");
    db.add_button(IDC_BTN_DEMO,    18, 118, 186, 17, L"一键加载内置样件批次", false, true);
    db.add_button(IDC_BTN_BROWSE,  18, 138, 186, 17, L"多选磁盘样件...");
    db.add_button(IDC_BTN_RUN,     18, 158, 186, 17, L"重新计算 SPC 统计");
    db.add_button(IDC_BTN_CSV,     18, 178, 186, 17, L"导出批次汇总 CSV...");
    db.add_button(IDC_BTN_PDFBOOK, 18, 198, 186, 18, L"导出多页批处理 PDF 报告册...");
    db.add_label(IDC_LBL_FILES,    18, 220, 186, 20, L"已选择样件数: 0", SS_ENDELLIPSIS | SS_NOPREFIX);

    db.add_static_notify(IDC_CANVAS, 220, 10, 348, 178);
    db.add_multiline_readonly_edit(IDC_EDT_SPC, 220, 192, 348, 70);

    db.add_button(IDOK,     396, 268, 112, 18, L"插入 SPC 控制图到报告", true, true);
    db.add_button(IDCANCEL, 514, 268, 54,  18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// Step 13 Dialogs: Mask Editor, Multi-Drop Action, Report Template Gallery
// ============================================================================

struct MaskEditorDlgParams {
    std::vector<std::uint8_t> mask_nmp; // nx*ny, 1=设为排除NMP, 0=有效点
    int brush_radius_px = 8;
    bool robust_lut = true;
    mt::MaskPreviewStats out_stats{};
};

static constexpr UINT IDC_MASK_CANVAS = 3910u;

namespace dlg_detail {

inline void apply_mask_shape(
    std::vector<std::uint8_t>& mask,
    int nx, int ny,
    int tool, // 0:rect, 1:ellipse, 2:brush
    bool erase_mode,
    int radius_px,
    int x0, int y0, int x1, int y1
) {
    if (nx <= 0 || ny <= 0 || mask.size() < static_cast<std::size_t>(nx) * ny) return;
    const std::uint8_t val = erase_mode ? 0u : 1u;
    if (tool == 0) {
        const int lx0 = (std::clamp)((std::min)(x0, x1), 0, nx - 1);
        const int lx1 = (std::clamp)((std::max)(x0, x1), 0, nx - 1);
        const int ly0 = (std::clamp)((std::min)(y0, y1), 0, ny - 1);
        const int ly1 = (std::clamp)((std::max)(y0, y1), 0, ny - 1);
        for (int y = ly0; y <= ly1; ++y) {
            std::uint8_t* row = mask.data() + static_cast<std::size_t>(y) * nx;
            for (int x = lx0; x <= lx1; ++x) row[x] = val;
        }
    } else if (tool == 1) {
        const double cx = 0.5 * (x0 + x1);
        const double cy = 0.5 * (y0 + y1);
        const double rx = (std::max)(1.0, 0.5 * std::abs(x1 - x0));
        const double ry = (std::max)(1.0, 0.5 * std::abs(y1 - y0));
        const int lx0 = (std::clamp)(static_cast<int>(std::floor(cx - rx)), 0, nx - 1);
        const int lx1 = (std::clamp)(static_cast<int>(std::ceil(cx + rx)), 0, nx - 1);
        const int ly0 = (std::clamp)(static_cast<int>(std::floor(cy - ry)), 0, ny - 1);
        const int ly1 = (std::clamp)(static_cast<int>(std::ceil(cy + ry)), 0, ny - 1);
        for (int y = ly0; y <= ly1; ++y) {
            const double dy = (y - cy) / ry;
            std::uint8_t* row = mask.data() + static_cast<std::size_t>(y) * nx;
            for (int x = lx0; x <= lx1; ++x) {
                const double dx = (x - cx) / rx;
                if (dx * dx + dy * dy <= 1.0) row[x] = val;
            }
        }
    } else {
        const int r = (std::clamp)(radius_px, 1, 64);
        const int r2 = r * r;
        const int steps = (std::max)(1, (std::max)(std::abs(x1 - x0), std::abs(y1 - y0)));
        for (int s = 0; s <= steps; ++s) {
            const double t = static_cast<double>(s) / static_cast<double>(steps);
            const int cx = static_cast<int>(std::llround(x0 + (x1 - x0) * t));
            const int cy = static_cast<int>(std::llround(y0 + (y1 - y0) * t));
            const int lx0 = (std::clamp)(cx - r, 0, nx - 1);
            const int lx1 = (std::clamp)(cx + r, 0, nx - 1);
            const int ly0 = (std::clamp)(cy - r, 0, ny - 1);
            const int ly1 = (std::clamp)(cy + r, 0, ny - 1);
            for (int y = ly0; y <= ly1; ++y) {
                const int dy = y - cy;
                std::uint8_t* row = mask.data() + static_cast<std::size_t>(y) * nx;
                for (int x = lx0; x <= lx1; ++x) {
                    const int dx = x - cx;
                    if (dx * dx + dy * dy <= r2) row[x] = val;
                }
            }
        }
    }
}

inline void draw_mask_editor_to_dib(
    DibSurface& dib,
    DibSurface& base_cache,
    const mt::StudiableGrid& grid,
    const std::vector<std::uint8_t>& mask,
    RECT& out_img_rc,
    int tool,
    int brush_rad_px,
    bool drag_active,
    int d_gx0, int d_gy0, int d_gx1, int d_gy1,
    int cw, int ch, HFONT hf, double dpi,
    bool robust_lut = true
) {
    if (!dib.bits) return;
    if (base_cache.w != cw || base_cache.h != ch || !base_cache.bits) {
        HDC ref = ::GetDC(nullptr);
        if (ref && base_cache.ensure(ref, cw, ch)) {
            base_cache.fill_rect(0, 0, cw, ch, DibSurface::rgb(245, 247, 251));
            base_cache.draw_rect_outline(0, 0, cw, ch, DibSurface::rgb(196, 206, 220));
            double dispLo = 0.0, dispHi = 0.0;
            bool use_rob = false;
            if (robust_lut && mt::calc_robust_percentile_bounds(grid.z_um, 1.0, 99.0, dispLo, dispHi) &&
                dispHi > dispLo + 1e-12) {
                use_rob = true;
            }
            const bool en_ui = m11::i18n::IsEnglish();
            draw_grid_tile_to_dib(
                base_cache, grid, 4, 4, cw - 8, ch - 8,
                use_rob ? (en_ui ? L"Surface Defect Mask Canvas (P1~99% Robust | Left Drag)"
                                 : L"表面缺陷掩膜画布 (P1~99% 鲁棒增强 | 左键涂抹)")
                        : (en_ui ? L"Surface Defect Mask Canvas (Min-Max LUT | Left Drag)"
                                 : L"表面缺陷掩膜画布 (原始极值色阶 | 左键涂抹)"),
                use_rob ? L"P1~99" : L"µm",
                hf, dpi, 0, &out_img_rc, use_rob, dispLo, dispHi);
        }
        if (ref) ::ReleaseDC(nullptr, ref);
    }
    if (base_cache.bits && base_cache.w == cw && base_cache.h == ch) {
        std::memcpy(dib.bits, base_cache.bits, static_cast<std::size_t>(cw) * ch * 4ULL);
    }

    const int iw = out_img_rc.right - out_img_rc.left;
    const int ih = out_img_rc.bottom - out_img_rc.top;
    if (iw <= 4 || ih <= 4 || grid.nx <= 0 || grid.ny <= 0) return;

    if (mask.size() >= static_cast<std::size_t>(grid.nx) * grid.ny) {
        std::vector<int> gx_map(static_cast<std::size_t>(iw));
        for (int px = 0; px < iw; ++px) {
            gx_map[static_cast<std::size_t>(px)] = (grid.nx <= 1) ? 0 : (std::min)(grid.nx - 1, (px * grid.nx) / iw);
        }
        for (int py = 0; py < ih; ++py) {
            const int gy = (grid.ny <= 1) ? 0 : (std::min)(grid.ny - 1, (py * grid.ny) / ih);
            const std::uint8_t* mrow = mask.data() + static_cast<std::size_t>(gy) * grid.nx;
            std::uint32_t* row = dib.bits + static_cast<std::size_t>(out_img_rc.top + py) * dib.w + out_img_rc.left;
            for (int px = 0; px < iw; ++px) {
                if (mrow[gx_map[static_cast<std::size_t>(px)]] != 0) {
                    const std::uint32_t dst = row[px];
                    const bool stripe = (((out_img_rc.left + px) + (out_img_rc.top + py)) % 7) < 2;
                    const int mr = stripe ? 239 : 249;
                    const int mg = stripe ? 68  : 115;
                    const int mb = stripe ? 68  : 22;
                    const int alpha = stripe ? 185 : 105;
                    const int inv = 255 - alpha;
                    const int dr = (dst >> 16) & 0xFF;
                    const int dg = (dst >> 8) & 0xFF;
                    const int db = dst & 0xFF;
                    row[px] = DibSurface::rgb(
                        static_cast<std::uint8_t>((dr * inv + mr * alpha) / 255),
                        static_cast<std::uint8_t>((dg * inv + mg * alpha) / 255),
                        static_cast<std::uint8_t>((db * inv + mb * alpha) / 255));
                }
            }
        }
    }

    if (drag_active) {
        m11::coloc::detail::ensure_gdiplus_started();
        Gdiplus::Graphics gr(dib.mem_dc);
        gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::Pen pen(Gdiplus::Color(240, 255, 255, 255), static_cast<Gdiplus::REAL>(1.6 * dpi));
        pen.SetDashStyle(Gdiplus::DashStyleDash);
        auto gx_to_px = [&](int gx) -> Gdiplus::REAL {
            return static_cast<Gdiplus::REAL>(out_img_rc.left + (static_cast<double>(gx) / (std::max)(1, grid.nx)) * iw);
        };
        auto gy_to_py = [&](int gy) -> Gdiplus::REAL {
            return static_cast<Gdiplus::REAL>(out_img_rc.top + (static_cast<double>(gy) / (std::max)(1, grid.ny)) * ih);
        };
        if (tool == 0 || tool == 1) {
            const Gdiplus::REAL x0 = (std::min)(gx_to_px(d_gx0), gx_to_px(d_gx1));
            const Gdiplus::REAL y0 = (std::min)(gy_to_py(d_gy0), gy_to_py(d_gy1));
            const Gdiplus::REAL rw = (std::max)(2.0f, std::abs(gx_to_px(d_gx1) - gx_to_px(d_gx0)));
            const Gdiplus::REAL rh = (std::max)(2.0f, std::abs(gy_to_py(d_gy1) - gy_to_py(d_gy0)));
            if (tool == 0) gr.DrawRectangle(&pen, x0, y0, rw, rh);
            else gr.DrawEllipse(&pen, x0, y0, rw, rh);
        } else {
            const Gdiplus::REAL cx = gx_to_px(d_gx1);
            const Gdiplus::REAL cy = gy_to_py(d_gy1);
            const Gdiplus::REAL rx = static_cast<Gdiplus::REAL>((static_cast<double>(brush_rad_px) / (std::max)(1, grid.nx)) * iw);
            const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>((static_cast<double>(brush_rad_px) / (std::max)(1, grid.ny)) * ih);
            gr.DrawEllipse(&pen, cx - rx, cy - ry, (std::max)(4.0f, rx * 2.0f), (std::max)(4.0f, ry * 2.0f));
        }
    }
}

inline int hit_template_gallery_card(int mx, int my, int cw, int ch) noexcept {
    const int pad = 8;
    const int card_w = (cw - pad * 4) / 3;
    const int card_h = (ch - pad * 3) / 2;
    if (card_w <= 10 || card_h <= 10) return -1;
    for (int r = 0; r < 2; ++r) {
        for (int c = 0; c < 3; ++c) {
            const int cx = pad + c * (card_w + pad);
            const int cy = pad + r * (card_h + pad);
            if (mx >= cx && mx <= cx + card_w && my >= cy && my <= cy + card_h) {
                return r * 3 + c;
            }
        }
    }
    return -1;
}

inline void draw_template_gallery_to_dib(
    DibSurface& dib,
    const std::vector<m11::tpl::ReportTemplate>& builtins,
    int selected_idx,
    int cw, int ch, double dpi
) {
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(241, 245, 250));
    dib.draw_rect_outline(0, 0, cw, ch, DibSurface::rgb(203, 213, 225));

    m11::coloc::detail::ensure_gdiplus_started();
    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    const Gdiplus::REAL dpi_f = static_cast<Gdiplus::REAL>(dpi);
    Gdiplus::Font f_title(L"Microsoft YaHei UI", 9.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font f_cat(L"Microsoft YaHei UI", 7.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::Font f_desc(L"Microsoft YaHei UI", 7.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::StringFormat sf_left;
    sf_left.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_left.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_left.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_left.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    Gdiplus::StringFormat sf_wrap;
    sf_wrap.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_wrap.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_wrap.SetTrimming(Gdiplus::StringTrimmingEllipsisWord);

    const int pad = 8;
    const int card_w = (cw - pad * 4) / 3;
    const int card_h = (ch - pad * 3) / 2;
    const std::size_t n = (std::min)(builtins.size(), static_cast<std::size_t>(6));

    for (std::size_t idx = 0; idx < n; ++idx) {
        const auto& tpl = builtins[idx];
        const int r = static_cast<int>(idx) / 3;
        const int c = static_cast<int>(idx) % 3;
        const int cx = pad + c * (card_w + pad);
        const int cy = pad + r * (card_h + pad);
        const bool is_sel = (static_cast<int>(idx) == selected_idx);

        dib.fill_rect(cx, cy, card_w, card_h, DibSurface::rgb(255, 255, 255));
        const std::uint32_t acc = static_cast<std::uint32_t>(tpl.accent_argb != 0 ? tpl.accent_argb : 0xFF0E6377);
        const std::uint8_t ar = static_cast<std::uint8_t>((acc >> 16) & 0xFF);
        const std::uint8_t ag = static_cast<std::uint8_t>((acc >> 8) & 0xFF);
        const std::uint8_t ab = static_cast<std::uint8_t>(acc & 0xFF);
        const int stripe_h = static_cast<int>(std::llround(5.0 * dpi));
        dib.fill_rect(cx, cy, card_w, stripe_h, DibSurface::rgb(ar, ag, ab));
        dib.draw_rect_outline(cx, cy, card_w, card_h,
                              is_sel ? DibSurface::rgb(ar, ag, ab) : DibSurface::rgb(203, 213, 225),
                              is_sel ? 2 : 1);

        // Miniature multi-viewport schematic inside upper card area
        const int th_x = cx + 8;
        const int th_y = cy + stripe_h + 6;
        const int th_w = (std::max)(24, card_w - 16);
        const int th_h = (std::max)(24, (card_h * 46) / 100);
        dib.fill_rect(th_x, th_y, th_w, th_h, DibSurface::rgb(248, 250, 252));
        dib.draw_rect_outline(th_x, th_y, th_w, th_h, DibSurface::rgb(226, 232, 240));

        if (!tpl.pages.empty()) {
            for (const auto& fr : tpl.pages[0].frames) {
                const int fx = th_x + 3 + static_cast<int>(std::llround(fr.nx * (th_w - 6)));
                const int fy = th_y + 3 + static_cast<int>(std::llround(fr.ny * (th_h - 6)));
                const int fw = (std::max)(6, static_cast<int>(std::llround(fr.nw * (th_w - 6))) - 2);
                const int fh = (std::max)(6, static_cast<int>(std::llround(fr.nh * (th_h - 6))) - 2);
                std::uint32_t fill = DibSurface::rgb(226, 232, 240);
                if (fr.kind == 0) fill = DibSurface::rgb(56, 189, 248);       // 2D pseudocolor
                else if (fr.kind == 1) fill = DibSurface::rgb(129, 140, 248); // 3D cube
                else if (fr.kind == 2) fill = DibSurface::rgb(52, 211, 153);  // Profile
                else if (fr.kind == 5) fill = DibSurface::rgb(168, 85, 247);  // Particles
                else if (fr.kind == 15 || fr.kind == 16) fill = DibSurface::rgb(248, 113, 113); // Hyper/Coloc
                else if (fr.kind == 17) fill = DibSurface::rgb(14, 165, 233); // SPC
                else if (fr.kind == 18) fill = DibSurface::rgb(139, 92, 246); // ACF
                else if (fr.kind == 19) fill = DibSurface::rgb(245, 158, 11); // Waterfall
                dib.fill_rect(fx, fy, fw, fh, fill);
                dib.draw_rect_outline(fx, fy, fw, fh, DibSurface::rgb(148, 163, 184));
            }
        }

        const Gdiplus::REAL tx = static_cast<Gdiplus::REAL>(cx + 8);
        const Gdiplus::REAL tw = static_cast<Gdiplus::REAL>(card_w - 16);
        const Gdiplus::REAL ty_title = static_cast<Gdiplus::REAL>(th_y + th_h + 4);
        Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
        Gdiplus::SolidBrush br_cat(Gdiplus::Color(255, ar, ag, ab));
        Gdiplus::SolidBrush br_mut(Gdiplus::Color(255, 71, 85, 105));

        const bool en_ui = m11::i18n::IsEnglish();
        auto tr_tpl = [en_ui](const std::wstring& s) -> std::wstring {
            if (!en_ui) return s;
            struct Pair { const wchar_t* zh; const wchar_t* en; };
            static constexpr Pair kMap[] = {
                { L"ISO 25178 台阶与三维标杆报告", L"ISO 25178 Step & 3D Benchmark Report" },
                { L"通用表面计量", L"General Surface Metrology" },
                { L"最小二乘校平 + 2D/3D/剖面/Abbott 四视图与原生标杆页组合分析", L"LSPL leveling + 2D/3D/Profile/Abbott 4-view benchmark analysis" },
                { L"ISO 4287 机加工轮廓分离报告", L"ISO 4287 Machined Profile Separation" },
                { L"精密机械加工", L"Precision Machining" },
                { L"二次多项式去形状 + ISO 16610 高斯波纹/粗糙度分离 (λc=80µm) + PSD 与 4287 表", L"Poly2 form removal + ISO 16610 W/R separation (λc=80µm) + PSD & 4287 table" },
                { L"晶圆微柱颗粒与 2D ACF 纹理报告", L"Wafer Micropillars & 2D ACF Texture" },
                { L"半导体 / MEMS", L"Semiconductor / MEMS" },
                { L"平面校平 + 分水岭粒子定量分割 + 2D Wiener-Khinchin 空间自相关函数 ACF", L"Plane leveling + Watershed particle analysis + 2D Wiener-Khinchin ACF" },
                { L"表面磨损对齐与多剖面瀑布流对比报告", L"Wear Alignment & Multi-Profile Waterfall" },
                { L"摩擦磨损与台阶", L"Tribology & Step Height" },
                { L"基准校平 + 5 平行剖面瀑布流均匀性 (kind=19) + 台阶高度定量对比", L"Datum leveling + 5-profile waterfall uniformity + step height comparison" },
                { L"多样本批次 SPC 质检报告", L"Batch Multi-Sample SPC QC Report" },
                { L"产线品质管控", L"Production Quality Control" },
                { L"平面校平 + 高度分布高斯对比 + ISO 25178 参数表 + 批次 SPC 控制图 (kind=17)", L"Plane leveling + height distribution + ISO 25178 table + Batch SPC chart" },
                { L"高光谱与真彩共定位多模态报告", L"Hyperspectral & True-Color Colocalization" },
                { L"光学 / 拉曼多模态", L"Optical / Raman Multimodal" },
                { L"形貌伪彩 + 3D MRE + 真彩光学共定位卷帘 (kind=16) + 高光谱立方体 (kind=15)", L"Topography + 3D MRE + Optical Coloc Wipe + Hyperspectral Cube" },
                { L"用户自定义模板", L"Custom User Template" },
                { L"从当前工作区保存的算子流水线与多页报告版式", L"Saved operator pipeline & multi-page report layout" }
            };
            for (const auto& kv : kMap) {
                if (s == kv.zh) return kv.en;
            }
            return s;
        };

        const std::wstring disp_title = tr_tpl(tpl.title);
        const std::wstring disp_cat = tr_tpl(tpl.category);
        gr.DrawString(disp_title.c_str(), -1, &f_title,
                      Gdiplus::RectF(tx, ty_title, tw, 17.0f * dpi_f), &sf_left, &br_dark);

        wchar_t meta_line[96]{};
        std::swprintf(meta_line, 96,
                      en_ui ? L"[%s]  \x2022  %zu ops  \x2022  %zu pgs"
                            : L"[%s]  \x2022  %zu 个算子  \x2022  %zu 页",
                      disp_cat.c_str(), tpl.ops.size(), tpl.pages.size());
        gr.DrawString(meta_line, -1, &f_cat,
                      Gdiplus::RectF(tx, ty_title + 17.0f * dpi_f, tw, 14.0f * dpi_f), &sf_left, &br_cat);

        auto strip_kind_tags = [](std::wstring s) {
            for (;;) {
                std::size_t pos = s.find(L"(kind=");
                if (pos == std::wstring::npos) break;
                std::size_t close = s.find(L')', pos);
                if (close == std::wstring::npos) {
                    s.erase(pos);
                    break;
                }
                if (pos > 0 && s[pos - 1] == L' ') {
                    --pos;
                }
                s.erase(pos, close - pos + 1);
            }
            return s;
        };
        const std::wstring clean_desc = tr_tpl(strip_kind_tags(tpl.desc));
        gr.DrawString(clean_desc.c_str(), -1, &f_desc,
                      Gdiplus::RectF(tx, ty_title + 32.0f * dpi_f, tw,
                                     (std::max)(14.0f, static_cast<Gdiplus::REAL>(cy + card_h - 4) - (ty_title + 32.0f * dpi_f))),
                      &sf_wrap, &br_mut);
    }
}

} // namespace dlg_detail

// ============================================================================
// 29. 交互式缺陷掩膜编辑器对话框 (CMD 4231)
// ============================================================================
inline bool ShowMaskEditorDlg(CWnd* pParent, const mt::StudiableGrid& srcGrid, MaskEditorDlgParams& ioParams) {
    enum {
        IDC_GRP_TOOL   = 101,
        IDC_RAD_RECT   = 102,
        IDC_RAD_ELLIP  = 103,
        IDC_RAD_BRUSH  = 104,
        IDC_GRP_MODE   = 105,
        IDC_RAD_MASK   = 106,
        IDC_RAD_ERASE  = 107,
        IDC_LBL_BRUSH  = 108,
        IDC_SLD_BRUSH  = 109,
        IDC_BTN_INV    = 110,
        IDC_BTN_CLEAR  = 111,
        IDC_BTN_TOP2   = 112,
        IDC_EDT_STATS  = 113,
        IDC_CHK_ROBUST = 114
    };

    if (srcGrid.empty() || srcGrid.nx <= 0 || srcGrid.ny <= 0) {
        dlg_detail::warn_msg(dlg_detail::safe_parent_hwnd(pParent),
                             dlg_detail::tr_ui(L"当前无活动表面网格，请先打开表面文件后再编辑掩膜。", L"No active surface grid; open a surface first before editing the mask."));
        return false;
    }

    struct State {
        const mt::StudiableGrid* grid;
        MaskEditorDlgParams* p;
        std::vector<std::uint8_t> cur_mask;
        int tool = 0; // 0:rect, 1:ellipse, 2:brush
        bool erase_mode = false;
        int brush_rad = 8;
        bool robust_lut = true;
        bool drag_active = false;
        int d_gx0 = 0, d_gy0 = 0, d_gx1 = 0, d_gy1 = 0;
        RECT img_rc{};
        dlg_detail::DibSurface base_cache;
        dlg_detail::OwnerCanvasCtrl canvas;
        mt::MaskPreviewStats cur_stats{};
        bool syncing = false;
    } st{ &srcGrid, &ioParams };

    st.brush_rad = (std::clamp)(ioParams.brush_radius_px, 2, 36);
    st.robust_lut = ioParams.robust_lut;
    const std::size_t need_n = static_cast<std::size_t>(srcGrid.nx) * srcGrid.ny;
    st.cur_mask.assign(need_n, 0u);
    if (ioParams.mask_nmp.size() == need_n) {
        st.cur_mask = ioParams.mask_nmp;
    }

    struct Helper {
        static void refresh_stats(HWND dlg, State* s) {
            if (!s) return;
            const bool en_ui = m11::i18n::IsEnglish();
            s->cur_stats = mt::ComputeMaskStatsPreview(*s->grid, s->cur_mask);
            wchar_t buf[384]{};
            std::swprintf(buf, 384,
                          en_ui ? L"Valid Pts: %.1f%% \x2192 %.1f%%\r\n"
                                  L"Excluded: %d / %d\r\n"
                                  L"Sa: %.4f \x2192 %.4f µm\r\n"
                                  L"Sq: %.4f \x2192 %.4f µm\r\n"
                                  L"Sz: %.4f \x2192 %.4f µm"
                                : L"有效点率: %.1f%% \x2192 %.1f%%\r\n"
                                  L"已排除点数: %d / %d\r\n"
                                  L"Sa: %.4f \x2192 %.4f µm\r\n"
                                  L"Sq: %.4f \x2192 %.4f µm\r\n"
                                  L"Sz: %.4f \x2192 %.4f µm",
                          s->cur_stats.before_valid_pct, s->cur_stats.after_valid_pct,
                          s->cur_stats.masked_pts, s->cur_stats.total_pts,
                          s->cur_stats.before_sa, s->cur_stats.after_sa,
                          s->cur_stats.before_sq, s->cur_stats.after_sq,
                          s->cur_stats.before_sz, s->cur_stats.after_sz);
            ::SetDlgItemTextW(dlg, IDC_EDT_STATS, buf);
            s->canvas.invalidate();
        }
        static void update_brush_label(HWND dlg, int r) {
            wchar_t b[64]{};
            std::swprintf(b, 64, m11::i18n::IsEnglish() ? L"Brush Radius: %d px" : L"画笔半径: %d px", r);
            ::SetDlgItemTextW(dlg, IDC_LBL_BRUSH, b);
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            ::CheckRadioButton(dlg, IDC_RAD_RECT, IDC_RAD_BRUSH, IDC_RAD_RECT);
            ::CheckRadioButton(dlg, IDC_RAD_MASK, IDC_RAD_ERASE, IDC_RAD_MASK);
            ::CheckDlgButton(dlg, IDC_CHK_ROBUST, s->robust_lut ? BST_CHECKED : BST_UNCHECKED);
            ::SendDlgItemMessageW(dlg, IDC_SLD_BRUSH, TBM_SETRANGE, FALSE, MAKELPARAM(2, 36));
            ::SendDlgItemMessageW(dlg, IDC_SLD_BRUSH, TBM_SETTICFREQ, 4, 0);
            ::SendDlgItemMessageW(dlg, IDC_SLD_BRUSH, TBM_SETPOS, TRUE, static_cast<LPARAM>(s->brush_rad));
            Helper::update_brush_label(dlg, s->brush_rad);

            s->canvas.hover_cursor = IDC_CROSS;
            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_mask_editor_to_dib(
                    dib, s->base_cache, *s->grid, s->cur_mask, s->img_rc,
                    s->tool, s->brush_rad, s->drag_active,
                    s->d_gx0, s->d_gy0, s->d_gx1, s->d_gy1, cw, ch, hf, dpi, s->robust_lut);
            };
            s->canvas.on_mouse = [dlg, s](int mx, int my, int, int, UINT mmsg) {
                const int iw = s->img_rc.right - s->img_rc.left;
                const int ih = s->img_rc.bottom - s->img_rc.top;
                if (iw <= 2 || ih <= 2) return;
                const int gx = (std::clamp)(static_cast<int>(((mx - s->img_rc.left) * s->grid->nx) / iw), 0, s->grid->nx - 1);
                const int gy = (std::clamp)(static_cast<int>(((my - s->img_rc.top) * s->grid->ny) / ih), 0, s->grid->ny - 1);
                if (mmsg == WM_LBUTTONDOWN) {
                    s->drag_active = true;
                    s->d_gx0 = gx; s->d_gy0 = gy;
                    s->d_gx1 = gx; s->d_gy1 = gy;
                    if (s->tool == 2) {
                        dlg_detail::apply_mask_shape(s->cur_mask, s->grid->nx, s->grid->ny, 2, s->erase_mode,
                                                     s->brush_rad, gx, gy, gx, gy);
                        Helper::refresh_stats(dlg, s);
                    } else {
                        s->canvas.invalidate();
                    }
                } else if (mmsg == WM_MOUSEMOVE && s->drag_active) {
                    if (s->tool == 2) {
                        dlg_detail::apply_mask_shape(s->cur_mask, s->grid->nx, s->grid->ny, 2, s->erase_mode,
                                                     s->brush_rad, s->d_gx1, s->d_gy1, gx, gy);
                        s->d_gx1 = gx; s->d_gy1 = gy;
                        Helper::refresh_stats(dlg, s);
                    } else {
                        s->d_gx1 = gx; s->d_gy1 = gy;
                        s->canvas.invalidate();
                    }
                } else if (mmsg == WM_LBUTTONUP && s->drag_active) {
                    s->drag_active = false;
                    s->d_gx1 = gx; s->d_gy1 = gy;
                    if (s->tool == 0 || s->tool == 1) {
                        dlg_detail::apply_mask_shape(s->cur_mask, s->grid->nx, s->grid->ny, s->tool, s->erase_mode,
                                                     s->brush_rad, s->d_gx0, s->d_gy0, gx, gy);
                    }
                    Helper::refresh_stats(dlg, s);
                }
            };
            s->canvas.attach(dlg, static_cast<WORD>(IDC_MASK_CANVAS));
            Helper::refresh_stats(dlg, s);
            return TRUE;
        }
        case WM_HSCROLL: {
            if (s && reinterpret_cast<HWND>(lp) == ::GetDlgItem(dlg, IDC_SLD_BRUSH)) {
                s->brush_rad = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_BRUSH, TBM_GETPOS, 0, 0));
                Helper::update_brush_label(dlg, s->brush_rad);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (!s) break;
            if (id >= IDC_RAD_RECT && id <= IDC_RAD_BRUSH) {
                s->tool = id - IDC_RAD_RECT;
                return TRUE;
            }
            if (id == IDC_RAD_MASK || id == IDC_RAD_ERASE) {
                s->erase_mode = (::IsDlgButtonChecked(dlg, IDC_RAD_ERASE) == BST_CHECKED);
                return TRUE;
            }
            if (id == IDC_CHK_ROBUST) {
                s->robust_lut = (::IsDlgButtonChecked(dlg, IDC_CHK_ROBUST) == BST_CHECKED);
                s->base_cache.release();
                s->canvas.invalidate();
                return TRUE;
            }
            if (id == IDC_BTN_INV) {
                for (auto& m : s->cur_mask) m = (m != 0) ? 0u : 1u;
                Helper::refresh_stats(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_CLEAR) {
                std::fill(s->cur_mask.begin(), s->cur_mask.end(), 0u);
                Helper::refresh_stats(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_TOP2) {
                std::vector<double> vals;
                vals.reserve(s->grid->z_um.size());
                for (double v : s->grid->z_um) if (std::isfinite(v)) vals.push_back(v);
                if (!vals.empty()) {
                    const std::size_t k = (std::min)(vals.size() - 1, (vals.size() * 98) / 100);
                    std::nth_element(vals.begin(), vals.begin() + static_cast<std::ptrdiff_t>(k), vals.end());
                    const double thresh = vals[k];
                    for (std::size_t i = 0; i < s->cur_mask.size(); ++i) {
                        const double v = s->grid->z_um[i];
                        if (std::isfinite(v) && v >= thresh) s->cur_mask[i] = 1u;
                    }
                    Helper::refresh_stats(dlg, s);
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->p->mask_nmp = std::move(s->cur_mask);
                s->p->brush_radius_px = s->brush_rad;
                s->p->robust_lut = s->robust_lut;
                s->p->out_stats = s->cur_stats;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"编辑表面缺陷掩膜 (Mask Editor)", 524, 310);
    db.add_groupbox(IDC_GRP_TOOL, 10, 8, 194, 62, L"选择工具");
    db.add_radio(IDC_RAD_RECT,  18, 22, 178, 13, L"矩形框选掩膜", true);
    db.add_radio(IDC_RAD_ELLIP, 18, 37, 178, 13, L"圆形 / 椭圆掩膜");
    db.add_radio(IDC_RAD_BRUSH, 18, 52, 178, 13, L"自由画笔涂抹");

    db.add_groupbox(IDC_GRP_MODE, 10, 74, 194, 42, L"涂抹模式");
    db.add_radio(IDC_RAD_MASK,  18, 87, 178, 12, L"设为排除 NMP", true);
    db.add_radio(IDC_RAD_ERASE, 18, 101, 178, 12, L"擦除恢复有效点");

    db.add_label(IDC_LBL_BRUSH, 10, 122, 194, 12, L"画笔半径: 8 px");
    db.add_trackbar(IDC_SLD_BRUSH, 10, 135, 194, 18);

    db.add_button(IDC_BTN_INV,   10,  158, 94, 16, L"反选掩膜", false, true);
    db.add_button(IDC_BTN_CLEAR, 110, 158, 94, 16, L"清空掩膜");
    db.add_button(IDC_BTN_TOP2,  10,  178, 194, 17, L"自动抠除 2% 尖峰");
    db.add_checkbox(IDC_CHK_ROBUST, 10, 199, 194, 13, L"鲁棒分位色阶增强 (P1%~P99%)", true);

    db.add_multiline_readonly_edit(IDC_EDT_STATS, 10, 215, 194, 65);

    db.add_static_notify(static_cast<WORD>(IDC_MASK_CANVAS), 212, 8, 302, 272);

    db.add_button(IDOK,     398, 286, 56, 18, L"确定", true, true);
    db.add_button(IDCANCEL, 460, 286, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 30. 资源管理器多文件拖放动作选择对话框
// ============================================================================
enum class MultiDropChoice : int {
    Cancel = 0,
    BatchSpc = 1,
    AutoStitch = 2
};

inline MultiDropChoice ShowMultiDropActionDlg(CWnd* pParent, const std::vector<std::wstring>& droppedPaths) {
    enum {
        IDC_LBL_HDR    = 101,
        IDC_EDT_LIST   = 102,
        IDC_BTN_SPC    = 103,
        IDC_BTN_STITCH = 104
    };

    struct State {
        const std::vector<std::wstring>* paths;
        MultiDropChoice choice = MultiDropChoice::Cancel;
    } st{ &droppedPaths };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            const bool en_ui = m11::i18n::IsEnglish();
            wchar_t hbuf[128]{};
            std::swprintf(hbuf, 128,
                          en_ui ? L"Dropped %zu metrology files; choose batch workflow:"
                                : L"已拖入 %zu 个计量数据文件，请选择批量处理工作流：",
                          s->paths->size());
            ::SetDlgItemTextW(dlg, IDC_LBL_HDR, hbuf);

            std::wstring list_txt;
            const std::size_t show_n = (std::min)(s->paths->size(), static_cast<std::size_t>(24));
            for (std::size_t i = 0; i < show_n; ++i) {
                list_txt += dlg_detail::extract_filename((*s->paths)[i]) + L"  (" + (*s->paths)[i] + L")\r\n";
            }
            if (s->paths->size() > show_n) {
                wchar_t tail[64]{};
                std::swprintf(tail, 64,
                              en_ui ? L"... and %zu more files" : L"... 以及其余 %zu 个文件",
                              s->paths->size() - show_n);
                list_txt += tail;
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_LIST, list_txt.c_str());
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (!s) break;
            if (id == IDC_BTN_SPC || id == IDOK) {
                s->choice = MultiDropChoice::BatchSpc;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDC_BTN_STITCH) {
                s->choice = MultiDropChoice::AutoStitch;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                s->choice = MultiDropChoice::Cancel;
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            if (s) s->choice = MultiDropChoice::Cancel;
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"多文件拖放批量处理", 320, 186);
    db.add_label(IDC_LBL_HDR, 12, 10, 296, 13, L"已拖入多个计量文件:");
    db.add_multiline_readonly_edit(IDC_EDT_LIST, 12, 26, 296, 118);
    db.add_button(IDC_BTN_SPC,    12,  154, 112, 20, L"送入多样本批次 SPC 统计", true, true);
    db.add_button(IDC_BTN_STITCH, 130, 154, 112, 20, L"送入多视场自动拼接融合");
    db.add_button(IDCANCEL,       248, 154, 60,  20, L"取消");

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    return st.choice;
}

// ============================================================================
// 31. 图形化 6 大行业报告模板画廊与 .m11tpl 管理对话框 (CMD 4035)
// ============================================================================
struct TemplateGalleryDlgParams {
    std::vector<mt::OpRecord> cur_ops;
    mt::PipelineConfig cur_pipe_cfg;
    bool cur_tol_enabled = false;
    int cur_tol_param_idx = 0;
    double cur_tol_min = 0.0;
    double cur_tol_max = 0.0;
    m11::CanvasViewState cur_view_state;
    m11::tpl::ReportTemplate chosen_template;
    bool applied = false;
};

inline bool ShowTemplateGalleryDlg(CWnd* pParent, TemplateGalleryDlgParams& ioParams) {
    enum {
        IDC_TPL_CANVAS = 3920,
        IDC_GRP_USER   = 101,
        IDC_LST_USER   = 102,
        IDC_BTN_SAVE   = 103
    };

    struct State {
        TemplateGalleryDlgParams* p;
        std::vector<m11::tpl::ReportTemplate> builtins;
        std::vector<m11::tpl::ReportTemplate> users;
        int sel_builtin = 0;
        int sel_user = -1;
        dlg_detail::OwnerCanvasCtrl canvas;
    } st{ &ioParams };

    st.builtins = m11::tpl::BuildBuiltinTemplates();

    struct Helper {
        static void reload_user_list(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            s->users = m11::tpl::DiscoverUserTemplates();
            HWND lst = ::GetDlgItem(dlg, IDC_LST_USER);
            ::SendMessageW(lst, LB_RESETCONTENT, 0, 0);
            if (s->users.empty()) {
                ::SendMessageW(lst, LB_ADDSTRING, 0,
                               reinterpret_cast<LPARAM>(
                                   en_ui ? L"(No custom .m11tpl templates yet; click Save on right)"
                                         : L"(暂无自定义 .m11tpl 模板，可点击右侧按钮保存当前多页版式)"));
            } else {
                for (const auto& u : s->users) {
                    wchar_t item[180]{};
                    std::swprintf(item, 180,
                                  en_ui ? L"%s  [%s | %zu ops | %zu pgs]"
                                        : L"%s  [%s | %zu 算子 | %zu 页]",
                                  u.title.c_str(), u.category.c_str(), u.ops.size(), u.pages.size());
                    ::SendMessageW(lst, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
                }
            }
        }
        static bool commit_selection(HWND dlg, State* s) {
            if (s->sel_user >= 0 && s->sel_user < static_cast<int>(s->users.size())) {
                s->p->chosen_template = s->users[static_cast<std::size_t>(s->sel_user)];
            } else if (s->sel_builtin >= 0 && s->sel_builtin < static_cast<int>(s->builtins.size())) {
                s->p->chosen_template = s->builtins[static_cast<std::size_t>(s->sel_builtin)];
            } else {
                return false;
            }
            s->p->applied = true;
            ::EndDialog(dlg, IDOK);
            return true;
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            Helper::reload_user_list(dlg, s);

            s->canvas.hover_cursor = IDC_HAND;
            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT, double dpi) {
                dlg_detail::draw_template_gallery_to_dib(dib, s->builtins, s->sel_builtin, cw, ch, dpi);
            };
            s->canvas.on_mouse = [dlg, s](int mx, int my, int cw, int ch, UINT mmsg) {
                if (mmsg != WM_LBUTTONDOWN) return;
                const int hit = dlg_detail::hit_template_gallery_card(mx, my, cw, ch);
                if (hit >= 0 && hit < static_cast<int>(s->builtins.size())) {
                    s->sel_builtin = hit;
                    s->sel_user = -1;
                    ::SendDlgItemMessageW(dlg, IDC_LST_USER, LB_SETCURSEL, static_cast<WPARAM>(-1), 0);
                    s->canvas.invalidate();
                }
            };
            s->canvas.on_dblclick = [dlg, s](int mx, int my, int cw, int ch) {
                const int hit = dlg_detail::hit_template_gallery_card(mx, my, cw, ch);
                if (hit >= 0 && hit < static_cast<int>(s->builtins.size())) {
                    s->sel_builtin = hit;
                    s->sel_user = -1;
                    Helper::commit_selection(dlg, s);
                }
            };
            s->canvas.attach(dlg, IDC_TPL_CANVAS);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_LST_USER && code == LBN_SELCHANGE) {
                const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_USER, LB_GETCURSEL, 0, 0));
                if (sel >= 0 && sel < static_cast<int>(s->users.size())) {
                    s->sel_user = sel;
                    s->sel_builtin = -1;
                    s->canvas.invalidate();
                }
                return TRUE;
            }
            if (id == IDC_LST_USER && code == LBN_DBLCLK) {
                const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_USER, LB_GETCURSEL, 0, 0));
                if (sel >= 0 && sel < static_cast<int>(s->users.size())) {
                    s->sel_user = sel;
                    s->sel_builtin = -1;
                    Helper::commit_selection(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_SAVE) {
                const bool en_ui = m11::i18n::IsEnglish();
                std::wstring tdir = m11::tpl::ResolveTemplatesDir(true);
                wchar_t fbuf[MAX_PATH] = L"Custom_Report.m11tpl";
                OPENFILENAMEW ofn{};
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = dlg;
                ofn.lpstrFilter = en_ui
                    ? L"MountainsLab Template (*.m11tpl)\0*.m11tpl\0All Files (*.*)\0*.*\0"
                    : L"MountainsLab 模板 (*.m11tpl)\0*.m11tpl\0所有文件 (*.*)\0*.*\0";
                ofn.lpstrDefExt = L"m11tpl";
                ofn.lpstrInitialDir = tdir.empty() ? nullptr : tdir.c_str();
                ofn.lpstrFile = fbuf;
                ofn.nMaxFile = MAX_PATH;
                ofn.lpstrTitle = en_ui
                    ? L"Save Current Pipeline & Multi-Page Layout as .m11tpl"
                    : L"保存当前算子流水线与多页版式为 .m11tpl";
                ofn.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
                if (::GetSaveFileNameW(&ofn)) {
                    m11::tpl::ReportTemplate nt;
                    nt.id = L"user_" + dlg_detail::extract_filename(fbuf);
                    nt.title = dlg_detail::extract_filename(fbuf);
                    nt.category = en_ui ? L"Custom User Template" : L"用户自定义模板";
                    nt.desc = en_ui
                        ? L"Saved operator pipeline & multi-page report layout"
                        : L"从当前工作区保存的算子流水线与多页报告版式";
                    nt.accent_argb = 0xFF0E6377;
                    nt.ops = s->p->cur_ops;
                    nt.pipe_cfg = s->p->cur_pipe_cfg;
                    nt.tol_enabled = s->p->cur_tol_enabled;
                    nt.tol_param_idx = s->p->cur_tol_param_idx;
                    nt.tol_min = s->p->cur_tol_min;
                    nt.tol_max = s->p->cur_tol_max;
                    s->p->cur_view_state.save_current_page_state();
                    nt.pages = s->p->cur_view_state.pages;
                    nt.landscape = s->p->cur_view_state.landscape_a4;
                    nt.bg_mode = s->p->cur_view_state.bg_mode;
                    if (m11::tpl::SaveTemplateM11tpl(fbuf, nt)) {
                        Helper::reload_user_list(dlg, s);
                        if (!s->users.empty()) {
                            s->sel_user = 0;
                            s->sel_builtin = -1;
                            ::SendDlgItemMessageW(dlg, IDC_LST_USER, LB_SETCURSEL, 0, 0);
                            s->canvas.invalidate();
                        }
                    } else {
                        dlg_detail::warn_msg(dlg, en_ui ? L"Failed to save .m11tpl template; check directory permissions." : L"保存 .m11tpl 模板文件失败，请检查目标目录权限。");
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                Helper::commit_selection(dlg, s);
                return TRUE;
            }
            if (id == IDCANCEL) {
                s->p->applied = false;
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            if (s) s->p->applied = false;
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"行业标准报告模板画廊 & .m11tpl 管理", 538, 316);
    db.add_static_notify(IDC_TPL_CANVAS, 10, 8, 518, 206);

    db.add_groupbox(IDC_GRP_USER, 10, 218, 518, 66, L"用户自定义模板 (<exe_dir>\\templates\\*.m11tpl)");
    db.add_listbox(IDC_LST_USER, 18, 231, 318, 46);
    db.add_button(IDC_BTN_SAVE, 344, 234, 176, 20, L"保存当前算子+多页版式为 .m11tpl...", false, true);

    db.add_button(IDOK,     344, 290, 122, 18, L"立即套用选中模板", true, true);
    db.add_button(IDCANCEL, 472, 290, 56,  18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 32. 定制化报告页眉 / 页脚 / 实验室标识设置对话框 (Step 14)
// ============================================================================
struct ReportHeaderDlgParams {
    std::wstring report_title;
    std::wstring lab_name;
    std::wstring operator_name;
    std::wstring instrument_model;
    bool show_header_logo = true;
    int footer_style = 0; // 0: 中文全页脚, 1: 英文技术页脚, 2: 极简页码
};

namespace dlg_detail {

inline void draw_report_header_preview_to_dib(
    DibSurface& dib,
    const ReportHeaderDlgParams& hp,
    int cw, int ch, double dpi
) {
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(0, 0, cw, ch, DibSurface::rgb(203, 213, 225));

    m11::coloc::detail::ensure_gdiplus_started();
    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    const Gdiplus::REAL dpi_f = static_cast<Gdiplus::REAL>(dpi);
    const int hdr_h = static_cast<int>(std::llround(28.0 * dpi));
    const int ftr_y = (std::max)(hdr_h + 6, ch - static_cast<int>(std::llround(22.0 * dpi)));
    dib.fill_rect(1, 1, cw - 2, hdr_h, DibSurface::rgb(244, 248, 252));
    dib.fill_rect(1, hdr_h + 1, cw - 2, 1, DibSurface::rgb(14, 99, 119));
    dib.fill_rect(1, ftr_y, cw - 2, 1, DibSurface::rgb(203, 213, 225));
    dib.fill_rect(1, ftr_y + 1, cw - 2, ch - ftr_y - 2, DibSurface::rgb(248, 250, 252));

    Gdiplus::REAL tx = 10.0f * dpi_f;
    if (hp.show_header_logo) {
        const Gdiplus::REAL r = 9.0f * dpi_f;
        const Gdiplus::REAL cx = 16.0f * dpi_f;
        const Gdiplus::REAL cy = 15.0f * dpi_f;
        Gdiplus::SolidBrush br_em(Gdiplus::Color(255, 14, 99, 119));
        Gdiplus::Pen pen_ring(Gdiplus::Color(255, 56, 189, 248), 1.4f * dpi_f);
        Gdiplus::Pen pen_wave(Gdiplus::Color(255, 255, 255, 255), 1.3f * dpi_f);
        gr.FillEllipse(&br_em, cx - r, cy - r, r * 2.0f, r * 2.0f);
        gr.DrawEllipse(&pen_ring, cx - r, cy - r, r * 2.0f, r * 2.0f);
        Gdiplus::PointF pts[4] = {
            Gdiplus::PointF(cx - r * 0.55f, cy + r * 0.25f),
            Gdiplus::PointF(cx - r * 0.15f, cy - r * 0.30f),
            Gdiplus::PointF(cx + r * 0.18f, cy + r * 0.12f),
            Gdiplus::PointF(cx + r * 0.55f, cy - r * 0.25f)
        };
        gr.DrawLines(&pen_wave, pts, 4);
        tx = 32.0f * dpi_f;
    }

    Gdiplus::Font f_hdr(L"Microsoft YaHei UI", 8.8f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font f_sub(L"Microsoft YaHei UI", 7.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::StringFormat sf_l, sf_r, sf_c;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_mut(Gdiplus::Color(255, 71, 85, 105));
    const bool en_ui = m11::i18n::IsEnglish();
    const std::wstring ttl = hp.report_title.empty()
        ? (en_ui ? L"Surface Topography & Roughness Metrology Report" : L"表面形貌与粗糙度计量分析报告")
        : hp.report_title;
    const std::wstring lab = hp.lab_name.empty() ? L"Precision Surface Metrology Lab" : hp.lab_name;
    const std::wstring op  = hp.operator_name.empty() ? L"Engineer" : hp.operator_name;
    const std::wstring ins = hp.instrument_model.empty() ? L"Confocal / WLI" : hp.instrument_model;

    gr.DrawString(ttl.c_str(), -1, &f_hdr,
                  Gdiplus::RectF(tx, 2.0f, static_cast<Gdiplus::REAL>(cw) * 0.56f - tx, static_cast<Gdiplus::REAL>(hdr_h - 2)),
                  &sf_l, &br_dark);
    gr.DrawString(lab.c_str(), -1, &f_sub,
                  Gdiplus::RectF(static_cast<Gdiplus::REAL>(cw) * 0.56f, 2.0f,
                                 static_cast<Gdiplus::REAL>(cw) * 0.44f - 8.0f * dpi_f, static_cast<Gdiplus::REAL>(hdr_h - 2)),
                  &sf_r, &br_mut);

    const Gdiplus::REAL fy = static_cast<Gdiplus::REAL>(ftr_y + 2);
    const Gdiplus::REAL fh = static_cast<Gdiplus::REAL>(ch - ftr_y - 4);
    if (hp.footer_style == 2) {
        gr.DrawString(en_ui ? L"\x2014 Page 1 / 2 \x2014" : L"\x2014 第 1 页 / 共 2 页 \x2014", -1, &f_sub,
                      Gdiplus::RectF(8.0f, fy, static_cast<Gdiplus::REAL>(cw - 16), fh), &sf_c, &br_mut);
    } else if (hp.footer_style == 1 || en_ui) {
        std::wstring left = L"Lab: " + lab + L"  |  Inst: " + ins + L"  |  Op: " + op;
        gr.DrawString(left.c_str(), -1, &f_sub,
                      Gdiplus::RectF(8.0f, fy, static_cast<Gdiplus::REAL>(cw) * 0.76f, fh), &sf_l, &br_mut);
        gr.DrawString(L"Page 1 of 2", -1, &f_sub,
                      Gdiplus::RectF(static_cast<Gdiplus::REAL>(cw) * 0.76f, fy,
                                     static_cast<Gdiplus::REAL>(cw) * 0.24f - 8.0f, fh), &sf_r, &br_mut);
    } else {
        std::wstring left = L"检测机构: " + lab + L"  |  仪器: " + ins + L"  |  操作员: " + op;
        gr.DrawString(left.c_str(), -1, &f_sub,
                      Gdiplus::RectF(8.0f, fy, static_cast<Gdiplus::REAL>(cw) * 0.76f, fh), &sf_l, &br_mut);
        gr.DrawString(L"第 1 页 / 共 2 页", -1, &f_sub,
                      Gdiplus::RectF(static_cast<Gdiplus::REAL>(cw) * 0.76f, fy,
                                     static_cast<Gdiplus::REAL>(cw) * 0.24f - 8.0f, fh), &sf_r, &br_mut);
    }
}

} // namespace dlg_detail

inline bool ShowReportHeaderSetupDlg(CWnd* pParent, ReportHeaderDlgParams& ioParams) {
    enum {
        IDC_GRP_INFO   = 101,
        IDC_LBL_TITLE  = 102,
        IDC_EDT_TITLE  = 103,
        IDC_LBL_LAB    = 104,
        IDC_EDT_LAB    = 105,
        IDC_LBL_OPER   = 106,
        IDC_EDT_OPER   = 107,
        IDC_LBL_INST   = 108,
        IDC_EDT_INST   = 109,
        IDC_CHK_LOGO   = 110,
        IDC_GRP_FTR    = 111,
        IDC_RAD_FTR0   = 112,
        IDC_RAD_FTR1   = 113,
        IDC_RAD_FTR2   = 114,
        IDC_HDR_PREV   = 115
    };

    struct State {
        ReportHeaderDlgParams* p;
        ReportHeaderDlgParams cur;
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
    } st{ &ioParams, ioParams };

    struct Helper {
        static void read_from_ui(HWND dlg, State* s) {
            if (!s) return;
            s->cur.report_title = dlg_detail::get_dlg_text(dlg, IDC_EDT_TITLE);
            s->cur.lab_name = dlg_detail::get_dlg_text(dlg, IDC_EDT_LAB);
            s->cur.operator_name = dlg_detail::get_dlg_text(dlg, IDC_EDT_OPER);
            s->cur.instrument_model = dlg_detail::get_dlg_text(dlg, IDC_EDT_INST);
            s->cur.show_header_logo = (::IsDlgButtonChecked(dlg, IDC_CHK_LOGO) == BST_CHECKED);
            int fs = 0;
            if (::IsDlgButtonChecked(dlg, IDC_RAD_FTR1) == BST_CHECKED) fs = 1;
            else if (::IsDlgButtonChecked(dlg, IDC_RAD_FTR2) == BST_CHECKED) fs = 2;
            s->cur.footer_style = fs;
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            s->syncing = true;
            ::SetDlgItemTextW(dlg, IDC_EDT_TITLE, s->cur.report_title.c_str());
            ::SetDlgItemTextW(dlg, IDC_EDT_LAB,   s->cur.lab_name.c_str());
            ::SetDlgItemTextW(dlg, IDC_EDT_OPER,  s->cur.operator_name.c_str());
            ::SetDlgItemTextW(dlg, IDC_EDT_INST,  s->cur.instrument_model.c_str());
            ::CheckDlgButton(dlg, IDC_CHK_LOGO, s->cur.show_header_logo ? BST_CHECKED : BST_UNCHECKED);
            const int fs = (std::clamp)(s->cur.footer_style, 0, 2);
            ::CheckRadioButton(dlg, IDC_RAD_FTR0, IDC_RAD_FTR2, IDC_RAD_FTR0 + fs);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT, double dpi) {
                dlg_detail::draw_report_header_preview_to_dib(dib, s->cur, cw, ch, dpi);
            };
            s->canvas.attach(dlg, IDC_HDR_PREV);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (!s->syncing &&
                (((id == IDC_EDT_TITLE || id == IDC_EDT_LAB || id == IDC_EDT_OPER || id == IDC_EDT_INST) && code == EN_CHANGE) ||
                 id == IDC_CHK_LOGO || (id >= IDC_RAD_FTR0 && id <= IDC_RAD_FTR2))) {
                Helper::read_from_ui(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                Helper::read_from_ui(dlg, s);
                *(s->p) = s->cur;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"定制化报告页眉 / 页脚与实验室标识", 322, 250);
    db.add_groupbox(IDC_GRP_INFO, 10, 8, 302, 102, L"报告页眉与溯源信息");
    db.add_label(IDC_LBL_TITLE, 18, 25, 76, 12, L"报告主标题:");
    db.add_edit(IDC_EDT_TITLE,  98, 22, 204, 15);
    db.add_label(IDC_LBL_LAB,   18, 45, 76, 12, L"检测机构/实验室:");
    db.add_edit(IDC_EDT_LAB,    98, 42, 204, 15);
    db.add_label(IDC_LBL_OPER,  18, 65, 76, 12, L"操作员/审核员:");
    db.add_edit(IDC_EDT_OPER,   98, 62, 204, 15);
    db.add_label(IDC_LBL_INST,  18, 85, 76, 12, L"测量仪器型号:");
    db.add_edit(IDC_EDT_INST,   98, 82, 204, 15);

    db.add_checkbox(IDC_CHK_LOGO, 12, 114, 296, 13, L"显示页眉实验室圆形精密徽标", true);

    db.add_groupbox(IDC_GRP_FTR, 10, 130, 302, 34, L"页脚样式");
    db.add_radio(IDC_RAD_FTR0, 18,  144, 108, 12, L"中文全页脚 (实验室溯源)", true);
    db.add_radio(IDC_RAD_FTR1, 130, 144, 104, 12, L"英文技术页脚 (Page/Inst)");
    db.add_radio(IDC_RAD_FTR2, 238, 144, 66,  12, L"仅居中页码");

    db.add_static_notify(IDC_HDR_PREV, 10, 170, 302, 48);

    db.add_button(IDOK,     190, 224, 58, 18, L"确定应用", true, true);
    db.add_button(IDCANCEL, 254, 224, 58, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 33. ISO 12085 Motif 轮廓图形参数法分析对话框 (Step 15)
// ============================================================================
struct MotifDlgParams {
    double a_limit_um = 500.0;
    double b_limit_um = 2500.0;
};

static constexpr UINT IDC_MOTIF_CANVAS = 3920u;

namespace dlg_detail {

inline void draw_motif_preview_to_dib(
    DibSurface& dib,
    const m11::motif::MotifStudy& ms,
    int cw, int ch, HFONT hf, double dpi
) {
    dib.fill_rect(4, 4, cw - 8, ch - 8, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(4, 4, cw - 8, ch - 8, DibSurface::rgb(205, 214, 226));

    const bool en_ui = m11::i18n::IsEnglish();
    if (!ms.valid || ms.x_um.size() < 4 || ms.z_um.size() < 4) {
        HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
        ::SetBkMode(dib.mem_dc, TRANSPARENT);
        ::SetTextColor(dib.mem_dc, RGB(96, 110, 128));
        RECT tr{ 16, 16, cw - 16, ch - 16 };
        ::DrawTextW(dib.mem_dc,
                    en_ui ? L"Insufficient valid profile points; open or extract a profile to run ISO 12085 Motif analysis."
                          : L"当前轮廓有效点数不足，请先打开或提取轮廓后再运行 ISO 12085 图形参数法分析。",
                    -1, &tr, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
        ::SelectObject(dib.mem_dc, of);
        return;
    }

    const int pad_l = static_cast<int>(std::llround(52.0 * dpi));
    const int pad_r = static_cast<int>(std::llround(16.0 * dpi));
    const int pad_t = static_cast<int>(std::llround(36.0 * dpi));
    const int pad_b = static_cast<int>(std::llround(26.0 * dpi));
    const int px = 4 + pad_l;
    const int py = 4 + pad_t;
    const int pw = (std::max)(32, cw - 8 - pad_l - pad_r);
    const int ph = (std::max)(32, ch - 8 - pad_t - pad_b);

    double xmin = ms.x_um.front(), xmax = ms.x_um.back();
    double zmin = ms.z_um.front(), zmax = ms.z_um.front();
    for (std::size_t i = 0; i < ms.x_um.size() && i < ms.z_um.size(); ++i) {
        const double x = ms.x_um[i], z = ms.z_um[i];
        if (x < xmin) xmin = x;
        if (x > xmax) xmax = x;
        if (z < zmin) zmin = z;
        if (z > zmax) zmax = z;
    }
    for (const auto& ep : ms.waviness_envelope) {
        if (ep.second < zmin) zmin = ep.second;
        if (ep.second > zmax) zmax = ep.second;
    }
    const double x_span = (std::max)(1e-6, xmax - xmin);
    double z_span = zmax - zmin;
    if (z_span < 1e-9) {
        zmin -= 1.0;
        zmax += 1.0;
    } else {
        zmin -= z_span * 0.12;
        zmax += z_span * 0.14;
    }
    const double eff_zspan = (std::max)(1e-9, zmax - zmin);

    auto map_x = [&](double x) -> Gdiplus::REAL {
        const double t = (std::clamp)((x - xmin) / x_span, 0.0, 1.0);
        return static_cast<Gdiplus::REAL>(px + t * pw);
    };
    auto map_z = [&](double z) -> Gdiplus::REAL {
        const double t = (std::clamp)((z - zmin) / eff_zspan, 0.0, 1.0);
        return static_cast<Gdiplus::REAL>(py + ph - t * ph);
    };

    m11::coloc::detail::ensure_gdiplus_started();
    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    // Grid & border
    Gdiplus::Pen grid_p(Gdiplus::Color(255, 236, 241, 248), 1.0f);
    for (int k = 1; k <= 3; ++k) {
        const Gdiplus::REAL gy = static_cast<Gdiplus::REAL>(py + (ph * k) / 4);
        const Gdiplus::REAL gx = static_cast<Gdiplus::REAL>(px + (pw * k) / 4);
        gr.DrawLine(&grid_p, static_cast<Gdiplus::REAL>(px), gy, static_cast<Gdiplus::REAL>(px + pw), gy);
        gr.DrawLine(&grid_p, gx, static_cast<Gdiplus::REAL>(py), gx, static_cast<Gdiplus::REAL>(py + ph));
    }
    dib.draw_rect_outline(px, py, pw, ph, DibSurface::rgb(175, 184, 196));

    // 1. Blue translucent U-shaped Roughness Motif troughs (r_motifs)
    Gdiplus::SolidBrush br_motif(Gdiplus::Color(44, 37, 99, 235));
    Gdiplus::Pen pen_motif(Gdiplus::Color(195, 29, 78, 216), static_cast<Gdiplus::REAL>(1.25 * dpi));
    for (const auto& rm : ms.r_motifs) {
        const Gdiplus::REAL x0 = map_x(rm.x_start_um);
        const Gdiplus::REAL x1 = map_x(rm.x_end_um);
        const Gdiplus::REAL z1 = map_z(rm.z_p1_um);
        const Gdiplus::REAL zv = map_z(rm.z_v_um);
        const Gdiplus::REAL z2 = map_z(rm.z_p2_um);
        Gdiplus::PointF u_pts[4] = {
            Gdiplus::PointF(x0, z1),
            Gdiplus::PointF(x0, zv),
            Gdiplus::PointF(x1, zv),
            Gdiplus::PointF(x1, z2)
        };
        gr.FillPolygon(&br_motif, u_pts, 4);
        gr.DrawLines(&pen_motif, u_pts, 4);
    }

    // 2. Original profile solid dark-navy polyline
    const std::size_t npts = (std::min)(ms.x_um.size(), ms.z_um.size());
    if (npts >= 2) {
        std::vector<Gdiplus::PointF> pts;
        pts.reserve(npts);
        const std::size_t step = (npts > 800) ? (npts / 800) : 1;
        for (std::size_t i = 0; i < npts; i += step) {
            pts.emplace_back(map_x(ms.x_um[i]), map_z(ms.z_um[i]));
        }
        if ((npts - 1) % step != 0) {
            pts.emplace_back(map_x(ms.x_um[npts - 1]), map_z(ms.z_um[npts - 1]));
        }
        Gdiplus::Pen pen_prof(Gdiplus::Color(245, 15, 23, 42), static_cast<Gdiplus::REAL>(1.4 * dpi));
        gr.DrawLines(&pen_prof, pts.data(), static_cast<INT>(pts.size()));
    }

    // 3. Thick orange Waviness upper envelope (waviness_envelope)
    if (ms.waviness_envelope.size() >= 2) {
        std::vector<Gdiplus::PointF> epts;
        epts.reserve(ms.waviness_envelope.size());
        for (const auto& ep : ms.waviness_envelope) {
            epts.emplace_back(map_x(ep.first), map_z(ep.second));
        }
        Gdiplus::Pen pen_env(Gdiplus::Color(245, 234, 88, 12), static_cast<Gdiplus::REAL>(2.3 * dpi));
        gr.DrawLines(&pen_env, epts.data(), static_cast<INT>(epts.size()));
        Gdiplus::SolidBrush br_env(Gdiplus::Color(255, 234, 88, 12));
        const Gdiplus::REAL er = static_cast<Gdiplus::REAL>(2.4 * dpi);
        for (const auto& pt : epts) {
            gr.FillEllipse(&br_env, pt.X - er, pt.Y - er, er * 2.0f, er * 2.0f);
        }
    }

    // Header + Legend & Axis Labels
    const Gdiplus::REAL dpi_f = static_cast<Gdiplus::REAL>(dpi);
    Gdiplus::Font f_hdr(L"Microsoft YaHei UI", 8.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font f_sm(L"Microsoft YaHei UI", 7.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
    Gdiplus::StringFormat sf_l, sf_r;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_ax(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::SolidBrush br_blu(Gdiplus::Color(255, 29, 78, 216));
    Gdiplus::SolidBrush br_org(Gdiplus::Color(255, 234, 88, 12));

    gr.DrawString(en_ui ? L"ISO 12085 Motif Profile Live Preview" : L"ISO 12085 轮廓图形法实时预览",
                  -1, &f_hdr,
                  Gdiplus::RectF(10.0f * dpi_f, 6.0f, static_cast<Gdiplus::REAL>(cw - 20), 17.0f * dpi_f),
                  &sf_l, &br_dark);
    gr.DrawString(en_ui ? L"\x25A0 Blue U = Roughness (R)    \x2501 Orange = Waviness Env (W)    \x2501 Profile"
                        : L"\x25A0 蓝U型框 = 粗糙度沟纹 (R)    \x2501 橙粗线 = 波纹度上包络 (W)    \x2501 轮廓曲线",
                  -1, &f_sm,
                  Gdiplus::RectF(10.0f * dpi_f, 21.0f * dpi_f, static_cast<Gdiplus::REAL>(cw - 20), 14.0f * dpi_f),
                  &sf_l, &br_blu);
    (void)br_org;

    double disp_zmin = zmin, disp_zmax = zmax;
    zero_ref_display_range(zmin, zmax, disp_zmin, disp_zmax);
    wchar_t zt[32]{}, zb[32]{}, xl[32]{}, xr[40]{};
    std::swprintf(zt, 32, L"%.2f", disp_zmax);
    std::swprintf(zb, 32, L"%.2f", disp_zmin);
    std::swprintf(xl, 32, L"%.0f", xmin);
    std::swprintf(xr, 40, L"%.0f µm", xmax);

    gr.DrawString(zt, -1, &f_sm,
                  Gdiplus::RectF(4.0f, static_cast<Gdiplus::REAL>(py) - 8.0f * dpi_f,
                                 static_cast<Gdiplus::REAL>(pad_l) - 6.0f, 16.0f * dpi_f),
                  &sf_r, &br_ax);
    gr.DrawString(zb, -1, &f_sm,
                  Gdiplus::RectF(4.0f, static_cast<Gdiplus::REAL>(py + ph) - 8.0f * dpi_f,
                                 static_cast<Gdiplus::REAL>(pad_l) - 6.0f, 16.0f * dpi_f),
                  &sf_r, &br_ax);
    gr.DrawString(xl, -1, &f_sm,
                  Gdiplus::RectF(static_cast<Gdiplus::REAL>(px), static_cast<Gdiplus::REAL>(py + ph + 3),
                                 70.0f * dpi_f, 16.0f * dpi_f),
                  &sf_l, &br_ax);
    gr.DrawString(xr, -1, &f_sm,
                  Gdiplus::RectF(static_cast<Gdiplus::REAL>(px + pw) - 90.0f * dpi_f, static_cast<Gdiplus::REAL>(py + ph + 3),
                                 90.0f * dpi_f, 16.0f * dpi_f),
                  &sf_r, &br_ax);
}

} // namespace dlg_detail

inline bool ShowMotifAnalysisDlg(
    CWnd* pParent,
    const std::vector<double>& x_um,
    const std::vector<double>& z_um,
    MotifDlgParams& ioParams
) {
    enum {
        IDC_GRP_PARAM  = 101,
        IDC_LBL_A      = 102,
        IDC_EDT_A      = 103,
        IDC_PRE_A200   = 104,
        IDC_PRE_A500   = 105,
        IDC_PRE_A800   = 106,
        IDC_LBL_B      = 107,
        IDC_EDT_B      = 108,
        IDC_PRE_B1000  = 109,
        IDC_PRE_B2500  = 110,
        IDC_PRE_B5000  = 111,
        IDC_EDT_READ   = 112
    };

    struct State {
        const std::vector<double>* xs;
        const std::vector<double>* zs;
        MotifDlgParams* p;
        double cur_a = 500.0;
        double cur_b = 2500.0;
        m11::motif::MotifStudy study;
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
    } st{ &x_um, &z_um, &ioParams,
          (ioParams.a_limit_um > 1e-6) ? ioParams.a_limit_um : 500.0,
          (ioParams.b_limit_um > 1e-6) ? ioParams.b_limit_um : 2500.0 };

    struct Helper {
        static void recompute(HWND dlg, State* s) {
            if (!s) return;
            const bool en_ui = m11::i18n::IsEnglish();
            s->study = m11::motif::ComputeIso12085Motif(*s->xs, *s->zs, s->cur_a, s->cur_b);
            wchar_t rbuf[512]{};
            if (!s->study.valid) {
                std::swprintf(rbuf, 512,
                              en_ui ? L"Insufficient valid profile points for ISO 12085 Motif."
                                    : L"轮廓有效点数不足，无法计算 ISO 12085 Motif 参数。");
            } else {
                std::swprintf(rbuf, 512,
                              en_ui ? L"R  (Mean Depth): %.4f µm\r\n"
                                      L"Rx (Max Depth):  %.4f µm\r\n"
                                      L"AR (Mean Spacing): %.2f µm\r\n"
                                      L"W  (Waviness Depth): %.4f µm\r\n"
                                      L"Wx (Max Waviness): %.4f µm\r\n"
                                      L"AW (Waviness Pitch): %.2f µm\r\n"
                                      L"Detected Motifs: R = %zu | W = %zu"
                                    : L"R  (粗糙度平均深): %.4f µm\r\n"
                                      L"Rx (粗糙度最大深): %.4f µm\r\n"
                                      L"AR (平均沟纹间距): %.2f µm\r\n"
                                      L"W  (波纹度平均深): %.4f µm\r\n"
                                      L"Wx (波纹度最大深): %.4f µm\r\n"
                                      L"AW (波纹度平均距): %.2f µm\r\n"
                                      L"检出槽数: R = %zu 个 | W = %zu 个",
                              s->study.r_um, s->study.rx_um, s->study.ar_um,
                              s->study.w_um, s->study.wx_um, s->study.aw_um,
                              s->study.r_motifs.size(), s->study.w_motifs.size());
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_READ, rbuf);
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            s->syncing = true;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_A, s->cur_a, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_B, s->cur_b, 1);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_motif_preview_to_dib(dib, s->study, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, static_cast<WORD>(IDC_MOTIF_CANVAS));
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id >= IDC_PRE_A200 && id <= IDC_PRE_A800) {
                static constexpr double kA[3] = { 200.0, 500.0, 800.0 };
                s->cur_a = kA[id - IDC_PRE_A200];
                s->syncing = true;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_A, s->cur_a, 1);
                s->syncing = false;
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id >= IDC_PRE_B1000 && id <= IDC_PRE_B5000) {
                static constexpr double kB[3] = { 1000.0, 2500.0, 5000.0 };
                s->cur_b = kB[id - IDC_PRE_B1000];
                s->syncing = true;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_B, s->cur_b, 1);
                s->syncing = false;
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if ((id == IDC_EDT_A || id == IDC_EDT_B) && code == EN_CHANGE && !s->syncing) {
                double va = s->cur_a, vb = s->cur_b;
                if (dlg_detail::parse_double(dlg, IDC_EDT_A, va) && va > 0.0 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_B, vb) && vb > 0.0) {
                    s->cur_a = va;
                    s->cur_b = vb;
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDOK) {
                double va = 500.0, vb = 2500.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_A, va) || va <= 0.0 ||
                    !dlg_detail::parse_double(dlg, IDC_EDT_B, vb) || vb <= va) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请确保 0 < 粗糙度限制间距 A < 波纹度限制间距 B (µm)。", L"Ensure 0 < Roughness Limit A < Waviness Limit B (µm)."));
                    return TRUE;
                }
                s->p->a_limit_um = va;
                s->p->b_limit_um = vb;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"ISO 12085 轮廓图形参数法 (Motif R/W) 分析", 494, 274);
    db.add_groupbox(IDC_GRP_PARAM, 10, 8, 186, 104, L"Motif 合并限制间距 (µm)");
    db.add_label(IDC_LBL_A, 18, 24, 92, 12, L"粗糙度限制 A (µm):");
    db.add_edit(IDC_EDT_A,  114, 21, 74, 15);
    db.add_button(IDC_PRE_A200, 18,  41, 50, 15, L"200", false, true);
    db.add_button(IDC_PRE_A500, 72,  41, 62, 15, L"500 (标准)");
    db.add_button(IDC_PRE_A800, 138, 41, 50, 15, L"800");

    db.add_label(IDC_LBL_B, 18, 66, 92, 12, L"波纹度限制 B (µm):");
    db.add_edit(IDC_EDT_B,  114, 63, 74, 15);
    db.add_button(IDC_PRE_B1000, 18,  83, 50, 15, L"1000", false, true);
    db.add_button(IDC_PRE_B2500, 72,  83, 62, 15, L"2500 (标准)");
    db.add_button(IDC_PRE_B5000, 138, 83, 50, 15, L"5000");

    db.add_multiline_readonly_edit(IDC_EDT_READ, 10, 118, 186, 124);

    db.add_static_notify(static_cast<WORD>(IDC_MOTIF_CANVAS), 204, 8, 280, 234);

    db.add_button(IDOK,     364, 248, 60, 18, L"确定应用", true, true);
    db.add_button(IDCANCEL, 430, 248, 54, 18, L"取消");

    return db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ============================================================================
// 34. 分栏帮助速查对话框 (Step 16)
// ============================================================================
namespace dlg_detail {

inline void draw_help_guide_to_dib(
    DibSurface& dib,
    int tab_idx,
    int cw, int ch, double dpi
) {
    const bool dark_ui = m11::ui::GlobalDialogDarkTheme();
    const std::uint32_t col_bg        = dark_ui ? DibSurface::rgb(15, 23, 42)   : DibSurface::rgb(244, 247, 251); // #0F172A / #F4F7FB
    const std::uint32_t col_border    = dark_ui ? DibSurface::rgb(51, 65, 85)   : DibSurface::rgb(203, 213, 225); // #334155 / #CBD5E1
    const std::uint32_t col_hdr       = dark_ui ? DibSurface::rgb(15, 76, 92)   : DibSurface::rgb(14, 99, 119);
    const std::uint32_t col_card      = dark_ui ? DibSurface::rgb(30, 41, 59)   : DibSurface::rgb(255, 255, 255); // #1E293B / #FFFFFF
    const std::uint32_t col_card_hdr  = dark_ui ? DibSurface::rgb(39, 53, 73)   : DibSurface::rgb(241, 245, 249);
    const std::uint32_t col_card_div  = dark_ui ? DibSurface::rgb(51, 65, 85)   : DibSurface::rgb(226, 232, 240);
    const std::uint32_t col_badge_bd  = dark_ui ? DibSurface::rgb(56, 189, 248) : DibSurface::rgb(186, 200, 218);

    dib.fill_rect(0, 0, cw, ch, col_bg);
    dib.draw_rect_outline(0, 0, cw, ch, col_border);

    m11::coloc::detail::ensure_gdiplus_started();
    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    const Gdiplus::REAL dpi_f = static_cast<Gdiplus::REAL>(dpi);
    const int hdr_h = static_cast<int>(std::llround(36.0 * dpi));
    dib.fill_rect(1, 1, cw - 2, hdr_h, col_hdr);

    Gdiplus::Font f_top(L"Microsoft YaHei UI", 10.7f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font f_grp(L"Microsoft YaHei UI", 9.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font f_key(L"Consolas", 8.7f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font f_key_cjk(L"Microsoft YaHei UI", 8.5f, Gdiplus::FontStyleBold, Gdiplus::UnitPoint);
    Gdiplus::Font f_txt(L"Microsoft YaHei UI", 8.7f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);

    Gdiplus::StringFormat sf_l, sf_c, sf_wrap;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

    sf_wrap.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_wrap.SetLineAlignment(Gdiplus::StringAlignmentNear);

    Gdiplus::SolidBrush br_white(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_sub(dark_ui ? Gdiplus::Color(255, 148, 163, 184) : Gdiplus::Color(230, 207, 232, 242)); // #94A3B8 in dark
    Gdiplus::SolidBrush br_dark(dark_ui ? Gdiplus::Color(255, 241, 245, 249) : Gdiplus::Color(255, 15, 23, 42));  // #F1F5F9 in dark
    Gdiplus::SolidBrush br_mut(dark_ui ? Gdiplus::Color(255, 241, 245, 249) : Gdiplus::Color(255, 51, 65, 85));   // #F1F5F9 main text in dark
    Gdiplus::SolidBrush br_accent(Gdiplus::Color(255, 14, 99, 119));

    const bool en_ui = m11::i18n::IsEnglish();
    static constexpr const wchar_t* kTabTitlesZh[3] = {
        L"全套快捷键与交互指南",
        L"19+ 支持格式与全套交付导出",
        L"计量能力矩阵 (30 视图)"
    };
    static constexpr const wchar_t* kTabTitlesEn[3] = {
        L"Shortcuts & Interactive Guide",
        L"19+ Formats & Export Deliverables",
        L"Metrology Capabilities (30 Views)"
    };
    const int safe_tab = (std::clamp)(tab_idx, 0, 2);
    gr.DrawString(en_ui ? L"MountainsLab\x00AE Premium 11 Portable — Quick Guide & Reference"
                        : L"MountainsLab\x00AE Premium 11 便携专业版 — 快速入门与全套速查",
                  -1, &f_top,
                  Gdiplus::RectF(12.0f * dpi_f, 2.0f, static_cast<Gdiplus::REAL>(cw) * 0.65f, static_cast<Gdiplus::REAL>(hdr_h - 4)),
                  &sf_l, &br_white);
    gr.DrawString(en_ui ? kTabTitlesEn[safe_tab] : kTabTitlesZh[safe_tab], -1, &f_grp,
                  Gdiplus::RectF(static_cast<Gdiplus::REAL>(cw) * 0.64f, 2.0f,
                                 static_cast<Gdiplus::REAL>(cw) * 0.36f - 12.0f * dpi_f, static_cast<Gdiplus::REAL>(hdr_h - 4)),
                  &sf_c, &br_sub);

    const int pad = static_cast<int>(std::llround(10.0 * dpi));
    const int body_y = hdr_h + pad;
    const int body_h = (std::max)(60, ch - body_y - pad);

    auto draw_card = [&](int x, int y, int w, int h, const wchar_t* title, std::uint32_t stripe_rgb) {
        dib.fill_rect(x, y, w, h, col_card);
        dib.draw_rect_outline(x, y, w, h, col_border);
        const int sh = static_cast<int>(std::llround(23.0 * dpi));
        dib.fill_rect(x + 1, y + 1, w - 2, sh, col_card_hdr);
        dib.fill_rect(x + 1, y + 1, static_cast<int>(std::llround(4.0 * dpi)), sh, stripe_rgb);
        dib.fill_rect(x + 1, y + sh + 1, w - 2, 1, col_card_div);
        gr.DrawString(title, -1, &f_grp,
                      Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + 10 * dpi_f), static_cast<Gdiplus::REAL>(y + 2),
                                     static_cast<Gdiplus::REAL>(w - 16 * dpi_f), static_cast<Gdiplus::REAL>(sh)),
                      &sf_l, &br_dark);
        return y + sh + static_cast<int>(std::llround(6.0 * dpi));
    };

    auto draw_badge_row = [&](int x, int y, int w, int badge_w, const wchar_t* key, const wchar_t* desc,
                              std::uint32_t bg_col, std::uint32_t fg_col) {
        const int bh = static_cast<int>(std::llround(18.0 * dpi));
        const std::uint32_t eff_bg = dark_ui ? DibSurface::rgb(2, 132, 199) : bg_col;       // #0284C7 blue pill
        const std::uint32_t eff_fg = dark_ui ? DibSurface::rgb(255, 255, 255) : fg_col;     // white text
        dib.fill_rect(x, y, badge_w, bh, eff_bg);
        dib.draw_rect_outline(x, y, badge_w, bh, col_badge_bd);
        const std::uint8_t fr = static_cast<std::uint8_t>((eff_fg >> 16) & 0xFF);
        const std::uint8_t fg = static_cast<std::uint8_t>((eff_fg >> 8) & 0xFF);
        const std::uint8_t fb = static_cast<std::uint8_t>(eff_fg & 0xFF);
        Gdiplus::SolidBrush br_k(Gdiplus::Color(255, fr, fg, fb));
        bool has_non_ascii = false;
        for (const wchar_t* p = key; p && *p; ++p) {
            if (*p > 0x7F) { has_non_ascii = true; break; }
        }
        gr.DrawString(key, -1, has_non_ascii ? &f_key_cjk : &f_key,
                      Gdiplus::RectF(static_cast<Gdiplus::REAL>(x), static_cast<Gdiplus::REAL>(y),
                                     static_cast<Gdiplus::REAL>(badge_w), static_cast<Gdiplus::REAL>(bh)),
                      &sf_c, &br_k);
        gr.DrawString(desc, -1, &f_txt,
                      Gdiplus::RectF(static_cast<Gdiplus::REAL>(x + badge_w + 8.0 * dpi_f), static_cast<Gdiplus::REAL>(y),
                                     static_cast<Gdiplus::REAL>(w - badge_w - 12.0 * dpi_f), static_cast<Gdiplus::REAL>(bh + 2)),
                      &sf_l, &br_mut);
    };

    if (safe_tab == 0) {
        const int col_w = (cw - pad * 3) / 2;
        const int lx = pad, rx = pad * 2 + col_w;
        int y0 = draw_card(lx, body_y, col_w, body_h,
                           en_ui ? L"Document, Page & Multi-Frame Shortcuts" : L"文档、翻页与多框编组快捷键",
                           DibSurface::rgb(14, 99, 119));
        struct KeyItem { const wchar_t* k; const wchar_t* d; };
        static constexpr KeyItem kDocKeysZh[12] = {
            { L"Ctrl+O",       L"打开 19+ 格式样本 / .m11 工程 / .m11tpl" },
            { L"Ctrl+S/Sh+S",  L"保存当前多页工程 (.m11) / 另存为" },
            { L"Ctrl+P",       L"导出多页高清 PDF / Batch PDF 报告册" },
            { L"Ctrl+Z / Y",   L"撤销/重做算子链与工作流 [历史 ▾] 多步跳转" },
            { L"Ctrl+C/Sh+C",  L"复制单框 300-DPI DIB / 整页白底 A4 位图" },
            { L"Ctrl+V / Del", L"粘贴图片注释 / 删除选中研究框或批注" },
            { L"方向键微调",   L"方向键精调选中框位置 (+Shift 步进加快)" },
            { L"Shift+Click",  L"多选研究框 (青色虚线) 并同步编组拖拽" },
            { L"对齐4642-4645",L"左对齐 / 顶对齐 / 等宽等高 / 无重叠均匀分布" },
            { L"PageUp / Dn",  L"快速切换多页 A4 报告页码 (上/下一页)" },
            { L"F11 (4651u)",  L"沉浸大画布模式 (收起/还原 4 停靠栏并居中画布)" },
            { L"Ctrl+0 / F1",  L"A4 整页复位 / 打开本 30 视图速查指南" }
        };
        static constexpr KeyItem kDocKeysEn[12] = {
            { L"Ctrl+O",       L"Open 19+ formats / .m11 project / .m11tpl" },
            { L"Ctrl+S/Sh+S",  L"Save multi-page .m11 project / Save As" },
            { L"Ctrl+P",       L"Export multi-page PDF / Batch PDF Book" },
            { L"Ctrl+Z / Y",   L"Undo/Redo pipeline & Workflow [History ▾] jump" },
            { L"Ctrl+C/Sh+C",  L"Copy 300-DPI frame DIB / full white A4 sheet" },
            { L"Ctrl+V / Del", L"Paste image note / Delete frame or annotation" },
            { L"Arrow Nudge",  L"Nudge selected frame (+Shift for larger step)" },
            { L"Shift+Click",  L"Multi-select frames (cyan dash) & group drag" },
            { L"Align 4642-45",L"Left / Top / Same-Size / Non-Overlap Distribute" },
            { L"PageUp / Dn",  L"Switch active page in multi-page A4 report" },
            { L"F11 (4651u)",  L"Immersive Canvas Mode (Hide/Restore 4 Panes)" },
            { L"Ctrl+0 / F1",  L"Fit whole A4 page / Open 30-View Quick Guide" }
        };
        const KeyItem* doc_keys = en_ui ? kDocKeysEn : kDocKeysZh;
        const int bw = static_cast<int>(std::llround(108.0 * dpi));
        const int step = (std::max)(18, (body_h - static_cast<int>(std::llround(32.0 * dpi))) / 12);
        for (int i = 0; i < 12; ++i) {
            draw_badge_row(lx + pad, y0 + i * step, col_w - pad * 2, bw, doc_keys[i].k, doc_keys[i].d,
                           DibSurface::rgb(239, 246, 255), DibSurface::rgb(14, 99, 119));
        }

        const int top_h = (body_h - pad) / 2;
        const int bot_h = body_h - top_h - pad;
        int y1 = draw_card(rx, body_y, col_w, top_h,
                           en_ui ? L"2D/3D Canvas, Loupe & View Presets" : L"画布 2D/3D 交互、放大镜与视角预设",
                           DibSurface::rgb(37, 99, 235));
        static constexpr KeyItem kCanvasKeysZh[6] = {
            { L"左键 / 中键", L"移动/缩放 8 手柄视图框；按住中键平移画布" },
            { L"Alt / 4646u", L"2D 悬停 136×136 4× 双线性局部放大镜与微标" },
            { L"4641u 双截面",L"开启 2D 正交 X-Y 边际剖面 (ΔZx / ΔZy)" },
            { L"4634u 等高线",L"切换 2D Marching-Squares 等高线与色标数值" },
            { L"4635-39u/47u",L"3D 视角预设 (Iso/XY/XZ/YZ) + 4647u 3D 剖切截面" },
            { L"4648u µm/nm", L"切换 Z 轴标尺与 21 项粗糙度参数 µm / nm 单位" }
        };
        static constexpr KeyItem kCanvasKeysEn[6] = {
            { L"Drag/MidPan", L"Move/resize 8 handles; middle-drag to pan A4" },
            { L"Alt / 4646u", L"2D hover 136x136 4x bilinear loupe & scale bar" },
            { L"4641u X-Y",   L"Toggle 2D orthogonal X-Y marginals (ΔZx / ΔZy)" },
            { L"4634u Cont.", L"Toggle 2D Marching-Squares contour overlay" },
            { L"4635-39u/47u",L"3D Presets (Iso/XY/XZ/YZ) + 4647u 3D Cutaway" },
            { L"4648u µm/nm", L"Toggle Z scale & 21 roughness units (µm / nm)" }
        };
        const KeyItem* canvas_keys = en_ui ? kCanvasKeysEn : kCanvasKeysZh;
        const int bw2 = static_cast<int>(std::llround(110.0 * dpi));
        const int step2 = (std::max)(18, (top_h - static_cast<int>(std::llround(32.0 * dpi))) / 6);
        for (int i = 0; i < 6; ++i) {
            draw_badge_row(rx + pad, y1 + i * step2, col_w - pad * 2, bw2, canvas_keys[i].k, canvas_keys[i].d,
                           DibSurface::rgb(239, 246, 255), DibSurface::rgb(29, 78, 216));
        }

        int y2 = draw_card(rx, body_y + top_h + pad, col_w, bot_h,
                           en_ui ? L"2D ROI, Custom Palette & Metrology Tools" : L"微区统计、色板定制与精密测量工具",
                           DibSurface::rgb(217, 119, 6));
        static constexpr KeyItem kToolKeysZh[6] = {
            { L"4649-50u ROI",L"2D 微区实时统计框 & 右键提取至工作流" },
            { L"4652-53u 色板",L"色标尺右键保存/载入自定义色板 (custom_palette.ini)" },
            { L"4640u 参考线",L"锁定/清除 A/B 参考剖面 (琥珀虚线 + ΔZ/ΔRa)" },
            { L"卡尺 / 圆弧", L"双游标 ΔZ、四游标台阶 H 与三点圆弧 R" },
            { L"Smr / 掩膜",  L"拖拽 Smr1/Smr2 分割线与矩形/画笔 NMP 掩膜" },
            { L"拖放直投",    L"资源管理器拖入单/多文件直开、SPC 或拼接" }
        };
        static constexpr KeyItem kToolKeysEn[6] = {
            { L"4649-50u ROI",L"Live 2D ROI Quick-Stats & Extract to Workflow" },
            { L"4652-53u Pal",L"Save/Load Custom Palette (custom_palette.ini)" },
            { L"4640u Ref",   L"Lock/Clear A/B reference profile (ΔZ / ΔRa)" },
            { L"Caliper/Arc", L"2-cursor ΔZ, 4-cursor step H & 3-pt arc R" },
            { L"Smr / Mask",  L"Drag Smr1/Smr2 bars & Rect/Brush NMP mask" },
            { L"Drag & Drop", L"Drop files to open, batch SPC or stitch" }
        };
        const KeyItem* tool_keys = en_ui ? kToolKeysEn : kToolKeysZh;
        const int step3 = (std::max)(18, (bot_h - static_cast<int>(std::llround(32.0 * dpi))) / 6);
        for (int i = 0; i < 6; ++i) {
            draw_badge_row(rx + pad, y2 + i * step3, col_w - pad * 2, bw2, tool_keys[i].k, tool_keys[i].d,
                           DibSurface::rgb(255, 247, 237), DibSurface::rgb(180, 83, 9));
        }
    } else if (safe_tab == 1) {
        const int top_h = (body_h * 46) / 100;
        const int bot_h = body_h - top_h - pad;
        int y0 = draw_card(pad, body_y, cw - pad * 2, top_h,
                           en_ui ? L"19+ Supported Instrument Data & Project Formats (Pure C++ Core)"
                                 : L"19+ 种原生支持的仪器数据与工程格式 (纯 C++ 解耦核心)",
                           DibSurface::rgb(14, 99, 119));
        struct FmtItem { const wchar_t* ext; const wchar_t* desc; };
        static constexpr FmtItem kFmtsZh[10] = {
            { L".sur/.pro/.mnt", L"Mountains 2D 表面与 1D 轮廓 (IEEE-754)" },
            { L".m11 / .m11tpl", L"多页工程 (.m11 v19) 与行业报告模板 (.m11tpl v14)" },
            { L".m11cube",       L"三维高光谱 / 拉曼光谱立方体 (X, Y, λ) 化学成像" },
            { L".x3p / .nid",    L"ISO 5436-2 OpenGPS XML/Zip 与 Nanosurf AFM 数据" },
            { L".vk4/.opd/.opdx",L"Keyence VK4 激光共聚焦与 Wyko/Bruker OPD/OPDX" },
            { L".spm",           L"Bruker/Veeco AFM 扫描探针力曲线与形貌通道" },
            { L".xyz/.asc/.sdf", L"点云矩阵、ASCII 高程网格与 Surfstand SDF 标准" },
            { L".stl/.obj/.ply", L"3D CAD 自由曲面三角网格 (6-DOF ICP 偏差比对)" },
            { L".csv / .txt",    L"ASCII 矩阵 / XZ 轮廓导入及 UTF-8 BOM CSV 导出" },
            { L".png/.jpg/.bmp", L"光学真彩共定位图像 (Edge-NCC) 与四象限 SEM" }
        };
        static constexpr FmtItem kFmtsEn[10] = {
            { L".sur/.pro/.mnt", L"Mountains SUR/MNT 2D surfaces & 1D profiles (IEEE-754)" },
            { L".m11 / .m11tpl", L"Multi-page project (.m11 v19) & templates (.m11tpl v14)" },
            { L".m11cube",       L"3D Hyperspectral / Raman cube (X, Y, λ) imaging" },
            { L".x3p / .nid",    L"ISO 5436-2 OpenGPS XML/Zip & Nanosurf AFM native" },
            { L".vk4/.opd/.opdx",L"Keyence VK4 laser confocal & Wyko/Bruker OPD/OPDX" },
            { L".spm",           L"Bruker/Veeco AFM topography & force-volume data" },
            { L".xyz/.asc/.sdf", L"Point cloud matrix, ASCII grid & Surfstand SDF" },
            { L".stl/.obj/.ply", L"3D CAD triangle meshes (6-DOF ICP / GD&T compare)" },
            { L".csv / .txt",    L"ASCII matrix / XZ profile import & UTF-8 BOM CSV" },
            { L".png/.jpg/.bmp", L"Optical true-color colocalization & 4-quad SEM" }
        };
        const FmtItem* fmts = en_ui ? kFmtsEn : kFmtsZh;
        const int col_w = (cw - pad * 4) / 2;
        const int bw = static_cast<int>(std::llround(116.0 * dpi));
        const int step = (std::max)(18, (top_h - static_cast<int>(std::llround(32.0 * dpi))) / 5);
        for (int i = 0; i < 10; ++i) {
            const int x = (i < 5) ? (pad * 2) : (pad * 3 + col_w);
            const int y = y0 + (i % 5) * step;
            draw_badge_row(x, y, col_w - pad, bw, fmts[i].ext, fmts[i].desc,
                           DibSurface::rgb(236, 253, 245), DibSurface::rgb(4, 120, 87));
        }

        int y1 = draw_card(pad, body_y + top_h + pad, cw - pad * 2, bot_h,
                           en_ui ? L"All Export Capabilities & 7-File Delivery Pack (PDF / HTML5 / RTF / Sub-Figures / GIF)"
                                 : L"全套导出能力与 7 类交付包 (PDF / 批次册 / HTML5 / RTF / 论文组图 / GIF)",
                           DibSurface::rgb(2, 132, 199));
        static constexpr FmtItem kAssetsZh[7] = {
            { L"PDF / Batch Book",         L"01_Full_Report.pdf 多页排版报告 (200 DPI) + 多样本批处理 PDF 报告册" },
            { L"300-DPI 论文单框组图",      L"4038u 导出各页 Fig_a..*.png (1600×1200) + 双语 Figure_Captions_and_Methods.txt" },
            { L"离线 3D HTML5 / RTF",       L"4037u 交互式 3D Canvas HTML5 (含 µm 刻度与 BOM CSV) + Word RTF 文档" },
            { L"3D 相机轨迹 GIF (.trj)",    L"导出环绕/俯仰/扫描等 3D 相机轨迹循环 GIF 动画用于汇报展示" },
            { L"02_Page & 03_Frames",      L"300-DPI 无边框 A4 整页 PNG + 2.4x 纯净单框无选框插图" },
            { L"04_ISO & 05_Profile.csv",  L"UTF-8 BOM CSV: 41 项 ISO + Motif + 批次 SPC + 1024 点 XZ 轮廓" },
            { L"06_Surface & 07_Proj",     L"处理后标准 .sur 表面网格 + 可继续编辑的完整多页 .m11 工程归档" }
        };
        static constexpr FmtItem kAssetsEn[7] = {
            { L"PDF / Batch Book",         L"01_Full_Report.pdf (200 DPI) + Multi-Sample Batch SPC PDF Book" },
            { L"300-DPI Sub-Figures 4038u",L"Exports Fig_a..*.png (1600x1200) + bilingual Figure_Captions_and_Methods.txt" },
            { L"Offline HTML5 / RTF",      L"4037u interactive 3D HTML5 (µm colorbar + BOM CSV) + Word RTF report" },
            { L"3D Trajectory GIF (.trj)", L"Exports orbiting/tilting 3D camera trajectory looping GIF animations" },
            { L"02_Page & 03_Frames",      L"300-DPI borderless A4 PNG sheets + 2.4x clean frame illustrations" },
            { L"04_ISO & 05_Profile.csv",  L"UTF-8 BOM CSV: 41 ISO + Motif + Batch SPC + 1024-pt XZ profile" },
            { L"06_Surface & 07_Proj",     L"Processed .sur surface grid + editable multi-page .m11 archive" }
        };
        const FmtItem* assets = en_ui ? kAssetsEn : kAssetsZh;
        const int bw_a = static_cast<int>(std::llround(170.0 * dpi));
        const int step_a = (std::max)(17, (bot_h - static_cast<int>(std::llround(32.0 * dpi))) / 7);
        for (int i = 0; i < 7; ++i) {
            draw_badge_row(pad * 2, y1 + i * step_a, cw - pad * 4, bw_a, assets[i].ext, assets[i].desc,
                           DibSurface::rgb(240, 249, 255), DibSurface::rgb(3, 105, 161));
        }
    } else {
        const int col_w = (cw - pad * 3) / 2;
        const int row_h = (body_h - pad) / 2;
        struct MatrixCard {
            const wchar_t* title;
            std::uint32_t col;
            const wchar_t* lines[6];
        };
        const MatrixCard cards_zh[4] = {
            {
                L"1. 基础形貌、剖面与纹理分布 [0..7]",
                DibSurface::rgb(14, 99, 119),
                {
                    L"• [0] 2D 伪彩形貌图：等高线、X-Y 正交双截面、Alt 4× 局部放大镜",
                    L"• [1] 3D 渲染视图：Iso/XY/XZ/YZ 预设、剖切截面 (4647u) 与灯光球",
                    L"• [2] XZ 轮廓剖面：锁定参考线 A/B (ΔZ/ΔRa)、双卡尺/四游标/圆弧",
                    L"• [3] Abbott 承载率曲线与 ISO 13565 核心粗糙度 (Rpk / Rk / Rvk)",
                    L"• [4] 2D 功率谱密度 (PSD) 频域能量与空间频率特征分析",
                    L"• [5][6][7] 颗粒/孔洞分水岭统计、局部斜率分布、方向各向同性玫瑰图"
                }
            },
            {
                L"2. 尺度、ISO 25178 全参数与体积功用 [8..14]",
                DibSurface::rgb(37, 99, 235),
                {
                    L"• [8] 尺度敏感性与多尺度分形复杂性曲线 (Scale-Sensitive)",
                    L"• [9] 高度分布直方图与双红游标交互式阈值分割 (P1%~P99%)",
                    L"• [10] 41 项 ISO 25178/4287 全参数表 + 公差红绿判定 + 自定义变量",
                    L"• [11] 样本身份信息卡片 (尺寸、采样步长、校准与仪器元数据)",
                    L"• [12] 算子处理流水线总览 (校平/去形/滤波/反褶积/形态学/掩膜)",
                    L"• [13][14] 表面体积功用图 (Smr1/Smr2 拖拽 Vmp/Vmc) 与 X/Y/Z 轴卡"
                }
            },
            {
                L"3. 多模态成像、SPC 与特种轮廓/半导体 [15..22]",
                DibSurface::rgb(124, 58, 237),
                {
                    L"• [15] 高光谱 / 拉曼立方体 (.m11cube)：三波段 RGB 合成 + 点击光谱",
                    L"• [16] 光学真彩共定位：Edge-NCC 自动配准、卷帘对比与 3D 纹理映射",
                    L"• [17] 多样本批次 SPC：Mean / UCL / LCL 控制图、合格率与 Cp/Cpk",
                    L"• [18][19] 2D 自相关函数 (ACF) 与 5 剖面瀑布流 (Ra / 台阶均匀性)",
                    L"• [20] 轴类导程与扭曲 (Lead/Twist)：γ 扭曲角、Dr/Dt 与 1~12 阶谐波",
                    L"• [21][22] ISO 12085 沟纹 Motif (R/W) 与 SEMI P47 CD/沟槽 (LER/LWR)"
                }
            },
            {
                L"4. CAD 比对、SEM、AFM/SPIP 与 3D 层析 [23..29]",
                DibSurface::rgb(217, 119, 6),
                {
                    L"• [23] Shell CAD 自由曲面偏差比对：6-DOF ICP 配准与 GD&T 误差色图",
                    L"• [24] MountainsSEM 多相伪彩分割着色与四象限 BSE 光度立体 3D",
                    L"• [25] AFM 力曲线纳米力学 (Hertz / DMT / Sneddon)：E、F_adh、W_diss",
                    L"• [26] 纤维直径分布与极坐标取向玫瑰图 (Otsu 分割 + 骨架修剪)",
                    L"• [27] 双轮廓薄板/涂覆层厚度分布 T(x) 与均匀性统计",
                    L"• [28][29] Force Volume 力学模量映射 E(x,y) 与多通道 3D 层析立方体"
                }
            }
        };
        const MatrixCard cards_en[4] = {
            {
                L"1. Topography, Profile & Texture Studies [0..7]",
                DibSurface::rgb(14, 99, 119),
                {
                    L"• [0] 2D Pseudocolor: Contours, X-Y Marginals, Alt 4x Bilinear Loupe",
                    L"• [1] 3D View: Iso/XY/XZ/YZ presets, Cutaway (4647u), Light Orb & Mesh",
                    L"• [2] XZ Profile: Lock Ref A/B (ΔZ/ΔRa), Dual-Caliper, Step & 3-Pt Arc",
                    L"• [3] Abbott Bearing Ratio & ISO 13565 Core Roughness (Rpk/Rk/Rvk)",
                    L"• [4] 2D Power Spectral Density (PSD) Spatial Frequency Analysis",
                    L"• [5][6][7] Watershed Particles/Pores, Local Slope & Isotropy Rose"
                }
            },
            {
                L"2. Scale, ISO 25178 Parameters & Volume [8..14]",
                DibSurface::rgb(37, 99, 235),
                {
                    L"• [8] Scale-Sensitive & Multiscale Complexity Analysis",
                    L"• [9] Height Histogram & Dual-Cursor Interactive Thresholding",
                    L"• [10] 41 ISO 25178/4287 Params + Pass/Fail Tolerances + Formulas",
                    L"• [11] Sample Identity Card (Dimensions, Step, Calibration Metadata)",
                    L"• [12] Operator Pipeline Summary (Level/Form/Filter/Deconv/Morph/Mask)",
                    L"• [13][14] Surface Volume (Smr1/Smr2 drag Vmp/Vmc) & X/Y/Z Axes Card"
                }
            },
            {
                L"3. Multimodal, Batch SPC & Semicon [15..22]",
                DibSurface::rgb(124, 58, 237),
                {
                    L"• [15] Hyperspectral / Raman Cube (.m11cube): RGB + Live Spectrum",
                    L"• [16] True-Color Colocalization: Edge-NCC Align, Wipe & 3D Texture",
                    L"• [17] Batch SPC Control Chart: Mean / UCL / LCL, Yield & Cp/Cpk",
                    L"• [18][19] 2D Autocorrelation (ACF) & 5-Section Profile Waterfall",
                    L"• [20] Shaft Lead & Twist: γ Twist Angle, Dr/Dt & 1..12 Harmonics",
                    L"• [21][22] ISO 12085 Motif (R/W) & SEMI P47 CD/Trench (LER/LWR)"
                }
            },
            {
                L"4. CAD, SEM, AFM/SPIP & 3D Tomography [23..29]",
                DibSurface::rgb(217, 119, 6),
                {
                    L"• [23] Shell CAD Mesh Compare: 6-DOF ICP Alignment & GD&T Map",
                    L"• [24] MountainsSEM Multi-Phase Colorize & 4-Quad BSE 3D Stereo",
                    L"• [25] AFM Force Curve (Hertz/DMT/Sneddon): E, F_adh & W_diss",
                    L"• [26] Fiber Diameter & Polar Orientation (Otsu + Skeleton)",
                    L"• [27] Dual-Profile Film Thickness Distribution T(x) & Uniformity",
                    L"• [28][29] Force Volume Mapping E(x,y) & Multi-Channel 3D Tomography"
                }
            }
        };
        const MatrixCard* cards = en_ui ? cards_en : cards_zh;
        Gdiplus::Font f_mat(L"Microsoft YaHei UI", 8.3f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
        for (int idx = 0; idx < 4; ++idx) {
            const int r = idx / 2, c = idx % 2;
            const int cx = pad + c * (col_w + pad);
            const int cy = body_y + r * (row_h + pad);
            const int ty = draw_card(cx, cy, col_w, row_h, cards[idx].title, cards[idx].col);
            const int step = (std::max)(15, (row_h - (ty - cy) - 6) / 6);
            for (int li = 0; li < 6; ++li) {
                gr.DrawString(cards[idx].lines[li], -1, &f_mat,
                              Gdiplus::RectF(static_cast<Gdiplus::REAL>(cx + pad),
                                             static_cast<Gdiplus::REAL>(ty + li * step),
                                             static_cast<Gdiplus::REAL>(col_w - pad * 2),
                                             static_cast<Gdiplus::REAL>(step + 2)),
                              &sf_l, &br_mut);
            }
        }
    }
}

} // namespace dlg_detail

inline void ShowHelpQuickGuideDlg(CWnd* pParent, int initialTab = 0) {
    enum {
        IDC_TAB_0       = 101,
        IDC_TAB_1       = 102,
        IDC_TAB_2       = 103,
        IDC_HELP_CANVAS = 3930,
        IDC_BTN_README  = 104
    };

    struct State {
        int cur_tab = 0;
        dlg_detail::OwnerCanvasCtrl canvas;
    } st{ (std::clamp)(initialTab, 0, 2) };

    struct Helper {
        static void sync_tabs(HWND dlg, State* s) {
            const bool en = m11::i18n::IsEnglish();
            static constexpr const wchar_t* kLabelsZh[3] = {
                L"全套快捷键与交互指南",
                L"支持格式与 7 类交付包",
                L"计量能力矩阵 (30 视图)"
            };
            static constexpr const wchar_t* kLabelsEn[3] = {
                L"Shortcuts && Guide",
                L"Formats && Deliverables",
                L"Metrology Matrix (30 Views)"
            };
            for (int i = 0; i < 3; ++i) {
                const wchar_t* lbl = en ? kLabelsEn[i] : kLabelsZh[i];
                std::wstring t = (i == s->cur_tab) ? (L"\x25B6 " + std::wstring(lbl)) : std::wstring(lbl);
                ::SetDlgItemTextW(dlg, IDC_TAB_0 + i, t.c_str());
            }
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT, double dpi) {
                dlg_detail::draw_help_guide_to_dib(dib, s->cur_tab, cw, ch, dpi);
            };
            s->canvas.attach(dlg, static_cast<WORD>(IDC_HELP_CANVAS));
            Helper::sync_tabs(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (!s) break;
            if (id >= IDC_TAB_0 && id <= IDC_TAB_2) {
                s->cur_tab = id - IDC_TAB_0;
                Helper::sync_tabs(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_README) {
                const std::wstring exe_dir = m11::portable::ResolveExeDir();
                std::wstring rpath = exe_dir + L"\\使用说明_README.txt";
                if (!m11::portable::FileExistsW(rpath)) {
                    const std::wstring parent_path = exe_dir + L"\\..\\使用说明_README.txt";
                    if (m11::portable::FileExistsW(parent_path)) rpath = parent_path;
                }
                if (m11::portable::FileExistsW(rpath)) {
                    ::ShellExecuteW(dlg, L"open", rpath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                } else {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"未在程序所在目录找到「使用说明_README.txt」。", L"'README.txt' was not found in the application directory."));
                }
                return TRUE;
            }
            if (id == IDOK || id == IDCANCEL) {
                ::EndDialog(dlg, id);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"MountainsLab\x00AE Premium 11 便携专业版 — 快速入门与全套速查", 568, 328);
    db.add_button(IDC_TAB_0, 10,  8, 176, 18, L"全套快捷键与交互指南", false, true);
    db.add_button(IDC_TAB_1, 196, 8, 176, 18, L"支持格式与 7 类交付包");
    db.add_button(IDC_TAB_2, 382, 8, 176, 18, L"计量能力矩阵 (30 视图)");

    db.add_static_notify(static_cast<WORD>(IDC_HELP_CANVAS), 10, 30, 548, 266);

    db.add_button(IDC_BTN_README, 10, 302, 166, 18, L"打开随包使用说明_README.txt", false, true);
    db.add_button(IDOK, 500, 302, 58, 18, L"关闭", true, true);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
}

// ============================================================================
// Stage 19: Product Level Configuration Dialog ("产品级别的配置")
// ============================================================================
inline bool ShowProductConfigDlg(CWnd* pParent,
                                  m11::product::ProductConfigState& ioCfg,
                                  bool auto_save_ini = true) {
    struct State {
        m11::product::ProductConfigState cfg{};
        m11::product::ProductConfigLayout layout{};
        m11::product::ProductConfigHover hover{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool accepted = false;
        bool pressed_launch = false;
    } st;
    st.cfg = ioCfg;
    if (st.cfg.selected_product_idx < 0 || st.cfg.selected_product_idx >= m11::product::kProductCount) {
        st.cfg.selected_product_idx = 23;
    }

    static constexpr WORD IDC_PROD_CANVAS = 2401;

    auto proc = [](HWND hdlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(hdlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(hdlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            RECT wa{};
            HMONITOR hmon = ::MonitorFromWindow(hdlg, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi{ sizeof(mi) };
            if (::GetMonitorInfoW(hmon, &mi)) {
                wa = mi.rcWork;
            } else {
                ::SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
            }
            const int work_w = (std::max)(400, static_cast<int>(wa.right - wa.left));
            const int work_h = (std::max)(320, static_cast<int>(wa.bottom - wa.top));

            const double dpi = dlg_detail::dpi_scale_of(hdlg);
            const int base_cw = static_cast<int>(std::lround(1060.0 * dpi));
            const int base_ch = static_cast<int>(std::lround(690.0 * dpi));

            RECT wr{ 0, 0, base_cw, base_ch };
            const DWORD style = static_cast<DWORD>(::GetWindowLongPtrW(hdlg, GWL_STYLE));
            const DWORD exstyle = static_cast<DWORD>(::GetWindowLongPtrW(hdlg, GWL_EXSTYLE));
            ::AdjustWindowRectEx(&wr, style, FALSE, exstyle);
            const int nc_w = (wr.right - wr.left) - base_cw;
            const int nc_h = (wr.bottom - wr.top) - base_ch;
            const int max_win_w = (work_w * 86) / 100;
            const int max_win_h = (work_h * 86) / 100;
            const int target_cw = (std::min)(base_cw, (std::max)(480, max_win_w - nc_w));
            const int target_ch = (std::min)(base_ch, (std::max)(360, max_win_h - nc_h));

            const int win_w = target_cw + nc_w;
            const int win_h = target_ch + nc_h;
            const int px = wa.left + (work_w - win_w) / 2;
            const int py = wa.top + (work_h - win_h) / 2;
            ::SetWindowPos(hdlg, nullptr, px, py, win_w, win_h, SWP_NOZORDER | SWP_NOACTIVATE);

            RECT cr{};
            ::GetClientRect(hdlg, &cr);
            HWND hCanv = ::GetDlgItem(hdlg, IDC_PROD_CANVAS);
            if (hCanv) {
                ::MoveWindow(hCanv, 0, 0, cr.right - cr.left, cr.bottom - cr.top, FALSE);
            }

            s->canvas.track_hover = true;
            s->canvas.on_paint = [s](dlg_detail::DibSurface& surf, int cw, int ch, HFONT, double paint_dpi) {
                m11::product::RenderProductConfigPanel(
                    surf.mem_dc, cw, ch, s->cfg, s->layout, paint_dpi, s->hover, GlobalDialogDarkTheme());
            };
            s->canvas.on_mouse = [s, hdlg](int mx, int my, int, int, UINT mmsg) {
                if (mmsg == WM_MOUSELEAVE) {
                    s->pressed_launch = false;
                    if (s->hover.kind != m11::product::HoverTargetKind::None || s->hover.index != -1) {
                        s->hover = {};
                        s->canvas.hover_cursor = IDC_ARROW;
                        s->canvas.invalidate();
                    }
                    return;
                }
                const auto hit = m11::product::HitTestProductConfigLayout(s->layout, mx, my);
                const bool interactive = (hit.kind != m11::product::HoverTargetKind::None);
                s->canvas.hover_cursor = interactive ? IDC_HAND : IDC_ARROW;

                if (mmsg == WM_MOUSEMOVE) {
                    if (hit.kind != s->hover.kind || hit.index != s->hover.index) {
                        s->hover = hit;
                        s->canvas.invalidate();
                    }
                    return;
                }
                if (mmsg == WM_LBUTTONDOWN) {
                    s->pressed_launch = (hit.kind == m11::product::HoverTargetKind::LaunchButton);
                    bool changed = false;
                    if (hit.kind == m11::product::HoverTargetKind::ProductTile &&
                        hit.index >= 0 && hit.index < m11::product::kProductCount) {
                        if (s->cfg.selected_product_idx != hit.index) {
                            s->cfg.selected_product_idx = hit.index;
                            changed = true;
                        }
                    } else if (hit.kind == m11::product::HoverTargetKind::Module) {
                        if (bool* pMod = s->cfg.module_ptr(hit.index)) {
                            *pMod = !(*pMod);
                            changed = true;
                        }
                    } else if (hit.kind == m11::product::HoverTargetKind::AllModules) {
                        s->cfg.set_all_modules(!s->cfg.all_modules_enabled());
                        changed = true;
                    } else if (hit.kind == m11::product::HoverTargetKind::ShowOnStartup) {
                        s->cfg.show_on_startup = !s->cfg.show_on_startup;
                        changed = true;
                    }
                    s->hover = hit;
                    if (changed) {
                        s->canvas.invalidate();
                    }
                    return;
                }
                if (mmsg == WM_LBUTTONUP) {
                    const bool launch = s->pressed_launch &&
                                        (hit.kind == m11::product::HoverTargetKind::LaunchButton);
                    s->pressed_launch = false;
                    if (launch) {
                        s->accepted = true;
                        ::EndDialog(hdlg, IDOK);
                    }
                    return;
                }
            };
            s->canvas.on_dblclick = [s, hdlg](int mx, int my, int, int) {
                const auto hit = m11::product::HitTestProductConfigLayout(s->layout, mx, my);
                if (hit.kind == m11::product::HoverTargetKind::ProductTile &&
                    hit.index >= 0 && hit.index < m11::product::kProductCount) {
                    s->cfg.selected_product_idx = hit.index;
                    s->accepted = true;
                    ::EndDialog(hdlg, IDOK);
                }
            };
            s->canvas.attach(hdlg, IDC_PROD_CANVAS);
            return TRUE;
        }
        case WM_SIZE: {
            HWND hCanv = ::GetDlgItem(hdlg, IDC_PROD_CANVAS);
            if (hCanv) {
                ::MoveWindow(hCanv, 0, 0, LOWORD(lp), HIWORD(lp), TRUE);
            }
            return TRUE;
        }
        case WM_COMMAND:
            if (LOWORD(wp) == IDOK && s) {
                s->accepted = true;
                ::EndDialog(hdlg, IDOK);
                return TRUE;
            }
            if (LOWORD(wp) == IDCANCEL) {
                ::EndDialog(hdlg, IDCANCEL);
                return TRUE;
            }
            break;
        case WM_DESTROY:
            if (s) {
                s->canvas.detach();
            }
            break;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(
        m11::i18n::IsEnglish()
            ? L"MountainsLab\x00AE 11 Portable — Product & Module Configuration"
            : L"产品级别的配置",
        620, 390);
    db.add_static_notify(IDC_PROD_CANVAS, 0, 0, 620, 390);
    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));

    if (st.accepted) {
        ioCfg = st.cfg;
        if (auto_save_ini) {
            m11::product::SaveProductConfigIni(ioCfg);
        }
        return true;
    }
    return false;
}

// ============================================================================
// Stage 19 Wave 2: SEMI P47 CD / SWA / LER / LWR Dialog ("临界尺寸与沟槽分析")
// ============================================================================
namespace dlg_detail {

inline void draw_cd_trench_preview_to_dib(
    DibSurface& dib,
    const mt::StudiableGrid& grid,
    const m11::cdtrench::CdTrenchStudy& st,
    int cw, int ch,
    HFONT, double dpi_scale
) {
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int top_h = (std::max)(110, static_cast<int>(std::lround((ch - pad * 2 - gap) * 0.54)));
    const int bot_y = pad + top_h + gap;
    const int bot_h = (std::max)(90, ch - bot_y - pad);
    const int bot_lw = (std::max)(140, static_cast<int>(std::lround((cw - pad * 2 - gap) * 0.56)));
    const int bot_rx = pad + bot_lw + gap;
    const int bot_rw = (std::max)(110, cw - bot_rx - pad);

    const RECT rc_top{ pad, pad, cw - pad, pad + top_h };
    const RECT rc_prof{ pad, bot_y, pad + bot_lw, bot_y + bot_h };
    const RECT rc_stat{ bot_rx, bot_y, bot_rx + bot_rw, bot_y + bot_h };

    // Top panel: 2D pseudo-color surface + colorbar
    dib.fill_rect(rc_top.left, rc_top.top, rc_top.right - rc_top.left, rc_top.bottom - rc_top.top,
                  DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(rc_top.left, rc_top.top, rc_top.right - rc_top.left, rc_top.bottom - rc_top.top,
                          DibSurface::rgb(203, 213, 225));

    const int hdr_h = static_cast<int>(std::lround(22.0 * sc));
    const int cbar_w = static_cast<int>(std::lround(14.0 * sc));
    const int cbar_lbl_w = static_cast<int>(std::lround(52.0 * sc));
    const int plot_l = rc_top.left + static_cast<int>(std::lround(8.0 * sc));
    const int plot_t = rc_top.top + hdr_h;
    const int plot_r = rc_top.right - cbar_w - cbar_lbl_w - static_cast<int>(std::lround(14.0 * sc));
    const int plot_b = rc_top.bottom - static_cast<int>(std::lround(16.0 * sc));
    const int avail_pw = (std::max)(24, plot_r - plot_l);
    const int avail_ph = (std::max)(24, plot_b - plot_t);

    double zmin = 0.0, zmax = 1.0;
    bool has_grid = (!grid.empty() && grid.nx > 0 && grid.ny > 0);
    if (has_grid) {
        zmin = std::numeric_limits<double>::infinity();
        zmax = -std::numeric_limits<double>::infinity();
        for (double zv : grid.z_um) {
            if (std::isfinite(zv)) {
                if (zv < zmin) zmin = zv;
                if (zv > zmax) zmax = zv;
            }
        }
        if (!std::isfinite(zmin) || !std::isfinite(zmax)) {
            has_grid = false;
            zmin = 0.0;
            zmax = 1.0;
        } else if (zmax - zmin < 1e-12) {
            zmax = zmin + 1e-6;
        }
    }

    const double phys_w = has_grid ? (std::max)(1e-9, grid.nx * grid.dx_um) : 1.0;
    const double phys_h = has_grid ? (std::max)(1e-9, grid.ny * grid.dy_um) : 1.0;
    double scale_xy = (std::min)(static_cast<double>(avail_pw) / phys_w,
                                 static_cast<double>(avail_ph) / phys_h);
    int img_w = static_cast<int>(std::lround(phys_w * scale_xy));
    int img_h = static_cast<int>(std::lround(phys_h * scale_xy));
    if (img_w < static_cast<int>(avail_pw * 0.35) || img_h < static_cast<int>(avail_ph * 0.35)) {
        img_w = avail_pw;
        img_h = avail_ph;
    }
    const int img_x = plot_l + (avail_pw - img_w) / 2;
    const int img_y = plot_t + (avail_ph - img_h) / 2;

    std::uint32_t lut[256]{};
    for (int i = 0; i < 256; ++i) {
        std::uint8_t r = 0, gg = 0, b = 0;
        m11::colormap_rgb(static_cast<double>(i) / 255.0, 0, false, r, gg, b);
        lut[i] = DibSurface::rgb(r, gg, b);
    }

    if (has_grid && img_w > 1 && img_h > 1) {
        const double inv_span = 255.0 / (zmax - zmin);
        for (int py = 0; py < img_h; ++py) {
            const int dst_y = img_y + py;
            if (dst_y < 0 || dst_y >= dib.h) continue;
            const int sy = (std::clamp)(static_cast<int>((py + 0.5) * grid.ny / static_cast<double>(img_h)), 0, grid.ny - 1);
            std::uint32_t* dst_row = dib.bits + dst_y * dib.w;
            const double* src_row = grid.z_um.data() + static_cast<size_t>(sy) * static_cast<size_t>(grid.nx);
            for (int px = 0; px < img_w; ++px) {
                const int dst_x = img_x + px;
                if (dst_x < 0 || dst_x >= dib.w) continue;
                const int sx = (std::clamp)(static_cast<int>((px + 0.5) * grid.nx / static_cast<double>(img_w)), 0, grid.nx - 1);
                const double zv = src_row[sx];
                if (!std::isfinite(zv)) {
                    dst_row[dst_x] = DibSurface::rgb(120, 128, 138);
                } else {
                    const int cidx = (std::clamp)(static_cast<int>((zv - zmin) * inv_span + 0.5), 0, 255);
                    dst_row[dst_x] = lut[cidx];
                }
            }
        }
        dib.draw_rect_outline(img_x, img_y, img_w, img_h, DibSurface::rgb(71, 85, 105));

        // Vertical colorbar next to surface
        const int bx = plot_r + static_cast<int>(std::lround(8.0 * sc));
        const int by = img_y;
        const int bh = (std::max)(20, img_h);
        for (int py = 0; py < bh; ++py) {
            const int cidx = (std::clamp)(255 - py * 255 / (std::max)(1, bh - 1), 0, 255);
            dib.fill_rect(bx, by + py, cbar_w, 1, lut[cidx]);
        }
        dib.draw_rect_outline(bx, by, cbar_w, bh, DibSurface::rgb(148, 163, 184));
    }

    // GDI+ vector overlays (contours, cross-section trapezoid, and crisp metrics card)
    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.5f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 10.2f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font f_val(&ff, 10.6f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_stat(&ff, 10.4f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_muted(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::SolidBrush br_white(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::Pen border_pen(Gdiplus::Color(255, 203, 213, 225), 1.0f);

    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    const bool en_ui = m11::i18n::IsEnglish();
    // Top panel header & colorbar min/max labels
    gr.DrawString(en_ui ? L"2D Surface & Edge Contour Extraction (Cyan: Left / Magenta: Right)"
                        : L"2D 表面与边缘轮廓提取 (青色: 左边缘 / 品红: 右边缘)",
                  -1, &f_hdr,
                  Gdiplus::PointF(static_cast<Gdiplus::REAL>(rc_top.left + 8 * sc),
                                  static_cast<Gdiplus::REAL>(rc_top.top + 4 * sc)),
                  &sf_l, &br_dark);

    if (has_grid) {
        double disp_zmin = zmin, disp_zmax = zmax;
        zero_ref_display_range(zmin, zmax, disp_zmin, disp_zmax);
        const int bx = plot_r + static_cast<int>(std::lround(8.0 * sc));
        wchar_t zbuf[64]{};
        std::swprintf(zbuf, 64, L"%.3g µm", disp_zmax);
        gr.DrawString(zbuf, -1, &f_sm,
                      Gdiplus::PointF(static_cast<Gdiplus::REAL>(bx + cbar_w + 4 * sc),
                                      static_cast<Gdiplus::REAL>(img_y - 2)),
                      &sf_l, &br_muted);
        std::swprintf(zbuf, 64, L"%.3g µm", disp_zmin);
        gr.DrawString(zbuf, -1, &f_sm,
                      Gdiplus::PointF(static_cast<Gdiplus::REAL>(bx + cbar_w + 4 * sc),
                                      static_cast<Gdiplus::REAL>(img_y + img_h - 12 * sc)),
                      &sf_l, &br_muted);

        std::swprintf(zbuf, 64, L"%.1f × %.1f µm  (%d × %d px)", phys_w, phys_h, grid.nx, grid.ny);
        gr.DrawString(zbuf, -1, &f_sm,
                      Gdiplus::PointF(static_cast<Gdiplus::REAL>(img_x),
                                      static_cast<Gdiplus::REAL>(img_y + img_h + 2)),
                      &sf_l, &br_muted);
    }

    // Cyan / Magenta sidewall contour overlays on 2D surface
    if (has_grid && st.valid && !st.scanlines.empty()) {
        const size_t n_pts = (std::min)(st.scanlines.size(),
            (std::min)(st.all_left_contours_um.size(), st.all_right_contours_um.size()));
        if (n_pts >= 2) {
            std::vector<Gdiplus::PointF> pts_l;
            std::vector<Gdiplus::PointF> pts_r;
            pts_l.reserve(n_pts);
            pts_r.reserve(n_pts);

            auto map_pt = [&](double x_um, double y_um) -> Gdiplus::PointF {
                const float fx = static_cast<float>(img_x + std::clamp(x_um / phys_w, 0.0, 1.0) * img_w);
                const float fy = static_cast<float>(img_y + std::clamp(y_um / phys_h, 0.0, 1.0) * img_h);
                return Gdiplus::PointF(fx, fy);
            };

            for (size_t i = 0; i < n_pts; ++i) {
                const double pos_o = st.scanlines[i].pos_ortho_um;
                const double cl = st.all_left_contours_um[i];
                const double cr = st.all_right_contours_um[i];
                if (!std::isfinite(pos_o) || !std::isfinite(cl) || !std::isfinite(cr)) continue;
                if (st.resolved_orientation == 1) {
                    pts_l.push_back(map_pt(cl, pos_o));
                    pts_r.push_back(map_pt(cr, pos_o));
                } else {
                    pts_l.push_back(map_pt(pos_o, cl));
                    pts_r.push_back(map_pt(pos_o, cr));
                }
            }
            if (pts_l.size() >= 2) {
                Gdiplus::Pen pen_shadow(Gdiplus::Color(180, 15, 23, 42), 3.2f * sc);
                Gdiplus::Pen pen_cyan(Gdiplus::Color(255, 0, 229, 255), 1.8f * sc);
                Gdiplus::Pen pen_mag(Gdiplus::Color(255, 255, 46, 245), 1.8f * sc);
                gr.DrawLines(&pen_shadow, pts_l.data(), static_cast<int>(pts_l.size()));
                gr.DrawLines(&pen_shadow, pts_r.data(), static_cast<int>(pts_r.size()));
                gr.DrawLines(&pen_cyan, pts_l.data(), static_cast<int>(pts_l.size()));
                gr.DrawLines(&pen_mag, pts_r.data(), static_cast<int>(pts_r.size()));

                // CD arrow across middle scanline
                const size_t mid_i = pts_l.size() / 2;
                const Gdiplus::PointF pl = pts_l[mid_i];
                const Gdiplus::PointF pr = pts_r[mid_i];
                Gdiplus::Pen pen_cd(Gdiplus::Color(255, 255, 202, 8), 2.0f * sc);
                gr.DrawLine(&pen_cd, pl, pr);
                Gdiplus::SolidBrush br_badge(Gdiplus::Color(210, 15, 23, 42));
                wchar_t cd_txt[48]{};
                std::swprintf(cd_txt, 48, L"CD=%.3f µm", st.mid_cd_um);
                const float mx = 0.5f * (pl.X + pr.X);
                const float my = 0.5f * (pl.Y + pr.Y) - 18.0f * sc;
                Gdiplus::RectF brc(mx - 44.0f * sc, my, 88.0f * sc, 16.0f * sc);
                gr.FillRectangle(&br_badge, brc);
                gr.DrawString(cd_txt, -1, &f_sm, Gdiplus::PointF(brc.X + 4.0f * sc, brc.Y + 1.0f * sc), &sf_l, &br_white);
            }
        }
    }

    // Bottom-left card: Averaged cross-section trapezoid profile + 20%/50%/80% dashed thresholds
    Gdiplus::RectF rprof(static_cast<Gdiplus::REAL>(rc_prof.left), static_cast<Gdiplus::REAL>(rc_prof.top),
                         static_cast<Gdiplus::REAL>(rc_prof.right - rc_prof.left),
                         static_cast<Gdiplus::REAL>(rc_prof.bottom - rc_prof.top));
    gr.FillRectangle(&br_card, rprof);
    gr.DrawRectangle(&border_pen, rprof);
    gr.DrawString(en_ui ? L"Averaged Cross-Section & Threshold Trapezoid Model"
                        : L"平均截面轮廓与阈值梯形模型",
                  -1, &f_hdr,
                  Gdiplus::PointF(rprof.X + 8.0f * sc, rprof.Y + 4.0f * sc), &sf_l, &br_dark);

    const float px0 = rprof.X + 38.0f * sc;
    const float py0 = rprof.Y + 26.0f * sc;
    const float pw = (std::max)(40.0f, rprof.Width - 50.0f * sc);
    const float ph = (std::max)(36.0f, rprof.Height - 46.0f * sc);

    if (st.valid && st.avg_prof_x_um.size() >= 2 && st.avg_prof_z_um.size() == st.avg_prof_x_um.size()) {
        double xmin = st.avg_prof_x_um.front(), xmax = st.avg_prof_x_um.back();
        if (xmax - xmin < 1e-9) xmax = xmin + 1.0;
        double pzmin = std::numeric_limits<double>::infinity();
        double pzmax = -std::numeric_limits<double>::infinity();
        for (double zv : st.avg_prof_z_um) {
            if (std::isfinite(zv)) {
                if (zv < pzmin) pzmin = zv;
                if (zv > pzmax) pzmax = zv;
            }
        }
        if (!std::isfinite(pzmin) || pzmax - pzmin < 1e-12) {
            pzmin = 0.0;
            pzmax = 1.0;
        }
        const double zpad = 0.08 * (pzmax - pzmin);
        pzmin -= zpad;
        pzmax += zpad;

        auto map_px = [&](double xv) -> float {
            return px0 + static_cast<float>((xv - xmin) / (xmax - xmin)) * pw;
        };
        auto map_pz = [&](double zv) -> float {
            return py0 + ph - static_cast<float>((zv - pzmin) / (pzmax - pzmin)) * ph;
        };

        std::vector<Gdiplus::PointF> prof_pts;
        prof_pts.reserve(st.avg_prof_x_um.size());
        for (size_t i = 0; i < st.avg_prof_x_um.size(); ++i) {
            if (std::isfinite(st.avg_prof_z_um[i])) {
                prof_pts.emplace_back(map_px(st.avg_prof_x_um[i]), map_pz(st.avg_prof_z_um[i]));
            }
        }

        if (prof_pts.size() >= 2) {
            // Soft fill under curve
            std::vector<Gdiplus::PointF> fill_pts = prof_pts;
            fill_pts.emplace_back(prof_pts.back().X, py0 + ph);
            fill_pts.emplace_back(prof_pts.front().X, py0 + ph);
            Gdiplus::SolidBrush br_fill(Gdiplus::Color(90, 59, 130, 246));
            gr.FillPolygon(&br_fill, fill_pts.data(), static_cast<int>(fill_pts.size()));

            Gdiplus::Pen pen_prof(Gdiplus::Color(255, 30, 58, 138), 1.8f * sc);
            gr.DrawLines(&pen_prof, prof_pts.data(), static_cast<int>(prof_pts.size()));
        }

        // Dashed threshold lines (bot / mid / top)
        const double z_lo = (std::min)(st.z_base_um, st.z_plat_um);
        const double z_hi = (std::max)(st.z_base_um, st.z_plat_um);
        const double z_span = (std::max)(1e-12, z_hi - z_lo);
        const double pcts[3] = { st.thr_bot_pct, st.thr_mid_pct, st.thr_top_pct };
        const Gdiplus::Color thr_cols[3] = {
            Gdiplus::Color(220, 234, 88, 12),   // orange
            Gdiplus::Color(235, 16, 185, 129),  // emerald
            Gdiplus::Color(220, 139, 92, 246)   // violet
        };
        const double xl_pts[3] = { st.avg_xl_20, st.avg_xl_50, st.avg_xl_80 };
        const double xr_pts[3] = { st.avg_xr_20, st.avg_xr_50, st.avg_xr_80 };

        for (int ti = 0; ti < 3; ++ti) {
            const double zt = z_lo + (pcts[ti] / 100.0) * z_span;
            const float yt = std::clamp(map_pz(zt), py0, py0 + ph);
            Gdiplus::Pen dash_pen(thr_cols[ti], 1.2f * sc);
            dash_pen.SetDashStyle(Gdiplus::DashStyleDash);
            gr.DrawLine(&dash_pen, px0, yt, px0 + pw, yt);

            const float xlx = std::clamp(map_px(xl_pts[ti]), px0, px0 + pw);
            const float xrx = std::clamp(map_px(xr_pts[ti]), px0, px0 + pw);
            Gdiplus::SolidBrush br_dot_l(Gdiplus::Color(255, 0, 180, 216));
            Gdiplus::SolidBrush br_dot_r(Gdiplus::Color(255, 219, 39, 119));
            const float dr = 3.2f * sc;
            gr.FillEllipse(&br_dot_l, xlx - dr, yt - dr, dr * 2.0f, dr * 2.0f);
            gr.FillEllipse(&br_dot_r, xrx - dr, yt - dr, dr * 2.0f, dr * 2.0f);
        }

        // Trapezoid sidewall segments
        {
            const float y20 = std::clamp(map_pz(z_lo + (st.thr_bot_pct / 100.0) * z_span), py0, py0 + ph);
            const float y80 = std::clamp(map_pz(z_lo + (st.thr_top_pct / 100.0) * z_span), py0, py0 + ph);
            Gdiplus::Pen pen_sw_l(Gdiplus::Color(255, 0, 180, 216), 2.0f * sc);
            Gdiplus::Pen pen_sw_r(Gdiplus::Color(255, 219, 39, 119), 2.0f * sc);
            gr.DrawLine(&pen_sw_l, std::clamp(map_px(st.avg_xl_20), px0, px0 + pw), y20,
                        std::clamp(map_px(st.avg_xl_80), px0, px0 + pw), y80);
            gr.DrawLine(&pen_sw_r, std::clamp(map_px(st.avg_xr_20), px0, px0 + pw), y20,
                        std::clamp(map_px(st.avg_xr_80), px0, px0 + pw), y80);
        }

        // Axis ticks
        Gdiplus::Pen ax_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&ax_pen, px0, py0, pw, ph);
        double dpzmin = pzmin, dpzmax = pzmax;
        zero_ref_display_range(pzmin, pzmax, dpzmin, dpzmax);
        wchar_t tbuf[48]{};
        std::swprintf(tbuf, 48, L"%.3g", dpzmax);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::RectF(rprof.X + 2.0f, py0 - 6.0f * sc, 34.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(tbuf, 48, L"%.3g", dpzmin);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::RectF(rprof.X + 2.0f, py0 + ph - 8.0f * sc, 34.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(tbuf, 48, L"0 .. %.1f µm  (SWA=%.1f° / %.1f°)", xmax - xmin, st.swa_left_deg, st.swa_right_deg);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(px0, py0 + ph + 3.0f * sc), &sf_l, &br_muted);
    } else {
        gr.DrawString(en_ui ? L"No valid periodic/trench features detected under current settings"
                            : L"当前设置下未检出有效周期/台阶特征",
                      -1, &f_stat,
                      Gdiplus::PointF(px0, py0 + ph * 0.42f), &sf_l, &br_muted);
    }

    // Bottom-right card: SEMI P47 Metrology Metrics Summary
    Gdiplus::RectF rstat(static_cast<Gdiplus::REAL>(rc_stat.left), static_cast<Gdiplus::REAL>(rc_stat.top),
                         static_cast<Gdiplus::REAL>(rc_stat.right - rc_stat.left),
                         static_cast<Gdiplus::REAL>(rc_stat.bottom - rc_stat.top));
    gr.FillRectangle(&br_card, rstat);
    gr.DrawRectangle(&border_pen, rstat);
    gr.DrawString(en_ui ? L"SEMI P47 Metrology Summary" : L"SEMI P47 计量结果汇总", -1, &f_hdr,
                  Gdiplus::PointF(rstat.X + 8.0f * sc, rstat.Y + 4.0f * sc), &sf_l, &br_dark);

    if (st.valid) {
        struct MetricRow {
            std::wstring label;
            std::wstring value;
        };
        auto fmt = [](const wchar_t* spec, double a, double b = 0.0) {
            wchar_t bfr[96]{};
            std::swprintf(bfr, 96, spec, a, b);
            return std::wstring(bfr);
        };
        wchar_t hdr_val[96]{};
        std::swprintf(hdr_val, 96,
                      en_ui ? L"%s / %s (%d lines)" : L"%s / %s (%d线)",
                      st.resolved_orientation == 1
                          ? (en_ui ? L"Vertical X" : L"垂直X")
                          : (en_ui ? L"Horizontal Y" : L"水平Y"),
                      st.resolved_polarity == 1 ? L"Ridge" : L"Trench",
                      st.valid_scanlines);

        const MetricRow rows[] = {
            { en_ui ? L"Mode & Lines" : L"模式与采样", hdr_val },
            { L"Mid CD (50%)", fmt(L"%.4f µm  (3σ=%.4f)", st.mid_cd_um, st.cd_3sigma_um) },
            { L"Top / Bot CD", fmt(L"%.4f / %.4f µm", st.top_cd_um, st.bot_cd_um) },
            { L"Pitch / Depth", fmt(L"%.3f / %.4f µm", st.pitch_um, st.depth_um) },
            { en_ui ? L"SWA (L / R)" : L"SWA (左 / 右)", fmt(L"%.2f° / %.2f°", st.swa_left_deg, st.swa_right_deg) },
            { L"3σ LER (L / R)", fmt(L"%.2f / %.2f nm", st.ler_left_3s_nm, st.ler_right_3s_nm) },
            { L"3σ LWR", fmt(L"%.2f nm", st.lwr_3s_nm) },
            { L"ξ / α (PSD)", fmt(L"%.3f µm / %.2f", st.corr_len_xi_um, st.rough_exp_alpha) }
        };

        const float row_y0 = rstat.Y + 26.0f * sc;
        const float row_h = (std::max)(15.0f * sc, (rstat.Height - 32.0f * sc) / 8.0f);
        const float lw = rstat.Width * 0.44f;
        const float vw = rstat.Width - lw - 16.0f * sc;
        for (int r = 0; r < 8; ++r) {
            const float y = row_y0 + r * row_h;
            if (r % 2 == 1) {
                Gdiplus::SolidBrush alt_bg(Gdiplus::Color(255, 248, 250, 252));
                gr.FillRectangle(&alt_bg, rstat.X + 4.0f * sc, y - 1.0f, rstat.Width - 8.0f * sc, row_h);
            }
            gr.DrawString(rows[r].label.c_str(), -1, &f_stat,
                          Gdiplus::RectF(rstat.X + 8.0f * sc, y, lw, row_h), &sf_l, &br_muted);
            gr.DrawString(rows[r].value.c_str(), -1, &f_val,
                          Gdiplus::RectF(rstat.X + 8.0f * sc + lw, y, vw, row_h), &sf_r, &br_dark);
        }
    } else {
        gr.DrawString(en_ui ? L"Invalid data or missing closed trench/step feature"
                            : L"数据无效或缺少闭合槽/台阶特征",
                      -1, &f_stat,
                      Gdiplus::PointF(rstat.X + 10.0f * sc, rstat.Y + 40.0f * sc), &sf_l, &br_muted);
    }
}

} // namespace dlg_detail

inline bool ShowCdTrenchDlg(
    CWnd* pParent,
    const mt::StudiableGrid& grid,
    m11::cdtrench::CdTrenchParams& ioParams
) {
    enum : WORD {
        IDC_GRP_PARAM      = 2411,
        IDC_LBL_ORI        = 2412,
        IDC_CMB_ORI        = 2413,
        IDC_LBL_POL        = 2414,
        IDC_CMB_POL        = 2415,
        IDC_LBL_TBOT       = 2416,
        IDC_EDT_TBOT       = 2417,
        IDC_LBL_TMID       = 2418,
        IDC_EDT_TMID       = 2419,
        IDC_LBL_TTOP       = 2420,
        IDC_EDT_TTOP       = 2421,
        IDC_BTN_PRE_105090 = 2422,
        IDC_BTN_PRE_205080 = 2423,
        IDC_BTN_EXPORT_CSV = 2424,
        IDC_EDT_STATUS     = 2425,
        IDC_CD_CANVAS      = 2426
    };

    struct State {
        const mt::StudiableGrid* grid = nullptr;
        m11::cdtrench::CdTrenchParams params{};
        m11::cdtrench::CdTrenchStudy study{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.grid = &grid;
    st.params = ioParams;
    st.params.orientation = std::clamp(st.params.orientation, 0, 2);
    st.params.polarity = std::clamp(st.params.polarity, 0, 2);
    if (!std::isfinite(st.params.thr_bot_pct) || st.params.thr_bot_pct < 1.0 || st.params.thr_bot_pct > 90.0) st.params.thr_bot_pct = 20.0;
    if (!std::isfinite(st.params.thr_mid_pct) || st.params.thr_mid_pct <= st.params.thr_bot_pct || st.params.thr_mid_pct > 95.0) st.params.thr_mid_pct = 50.0;
    if (!std::isfinite(st.params.thr_top_pct) || st.params.thr_top_pct <= st.params.thr_mid_pct || st.params.thr_top_pct > 99.0) st.params.thr_top_pct = 80.0;

    struct Helper {
        static void recompute(HWND dlg, State* s) {
            if (!s || !s->grid || s->grid->empty()) {
                s->study = {};
            } else {
                s->study = m11::cdtrench::ComputeCdTrenchStudy(
                    s->grid->z_um.data(), s->grid->nx, s->grid->ny,
                    s->grid->dx_um, s->grid->dy_um, s->params);
            }
            const bool en_ui = m11::i18n::IsEnglish();
            wchar_t rbuf[512]{};
            if (!s->study.valid) {
                std::swprintf(rbuf, 512,
                              en_ui ? L"No valid periodic grating or trench detected.\r\n"
                                      L"Try switching Orientation (X/Y) or Polarity (Ridge/Trench)."
                                    : L"未检测到有效的周期栅线或沟槽特征。\r\n"
                                      L"请尝试切换扫描方向 (X/Y) 或特征极性 (Ridge/Trench)。");
            } else {
                std::swprintf(rbuf, 512,
                              en_ui ? L"Orient: %s | Polarity: %s\r\n"
                                      L"Features: %d | Valid Lines: %d\r\n"
                                      L"Mid CD: %.4f µm | Depth: %.4f µm\r\n"
                                      L"3σ LER (L/R): %.2f / %.2f nm\r\n"
                                      L"3σ LWR: %.2f nm | SWA: %.1f° / %.1f°"
                                    : L"解析方向: %s | 极性: %s\r\n"
                                      L"检出特征: %d 个 | 有效扫描线: %d 条\r\n"
                                      L"Mid CD: %.4f µm | Depth: %.4f µm\r\n"
                                      L"3σ LER (L/R): %.2f / %.2f nm\r\n"
                                      L"3σ LWR: %.2f nm | SWA: %.1f° / %.1f°",
                              s->study.resolved_orientation == 1
                                  ? (en_ui ? L"Vertical (X)" : L"垂直栅线 (X)")
                                  : (en_ui ? L"Horizontal (Y)" : L"水平栅线 (Y)"),
                              s->study.resolved_polarity == 1
                                  ? (en_ui ? L"Ridge" : L"Ridge (凸起)")
                                  : (en_ui ? L"Trench" : L"Trench (凹槽)"),
                              s->study.feature_count, s->study.valid_scanlines,
                              s->study.mid_cd_um, s->study.depth_um,
                              s->study.ler_left_3s_nm, s->study.ler_right_3s_nm,
                              s->study.lwr_3s_nm, s->study.swa_left_deg, s->study.swa_right_deg);
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_STATUS, rbuf);
            s->canvas.invalidate();
        }

        static void sync_edits(HWND dlg, State* s) {
            s->syncing = true;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_TBOT, s->params.thr_bot_pct, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_TMID, s->params.thr_mid_pct, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_TTOP, s->params.thr_top_pct, 1);
            s->syncing = false;
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            const bool en_ui = m11::i18n::IsEnglish();
            HWND hOri = ::GetDlgItem(dlg, IDC_CMB_ORI);
            ::SendMessageW(hOri, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Auto Detect" : L"自动检测"));
            ::SendMessageW(hOri, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Vertical Lines (X Scan)" : L"垂直栅线 (X 扫描)"));
            ::SendMessageW(hOri, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Horizontal Lines (Y Scan)" : L"水平栅线 (Y 扫描)"));
            ::SendMessageW(hOri, CB_SETCURSEL, s->params.orientation, 0);

            HWND hPol = ::GetDlgItem(dlg, IDC_CMB_POL);
            ::SendMessageW(hPol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Auto Detect" : L"自动检测"));
            ::SendMessageW(hPol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Ridge (Protruding)" : L"凸起线条 (Ridge)"));
            ::SendMessageW(hPol, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Trench (Recessed)" : L"凹陷沟槽 (Trench)"));
            ::SendMessageW(hPol, CB_SETCURSEL, s->params.polarity, 0);

            Helper::sync_edits(dlg, s);

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_cd_trench_preview_to_dib(dib, *s->grid, s->study, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_CD_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (code == CBN_SELCHANGE && (id == IDC_CMB_ORI || id == IDC_CMB_POL)) {
                int ori = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_ORI, CB_GETCURSEL, 0, 0));
                int pol = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_POL, CB_GETCURSEL, 0, 0));
                s->params.orientation = std::clamp(ori, 0, 2);
                s->params.polarity = std::clamp(pol, 0, 2);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing &&
                (id == IDC_EDT_TBOT || id == IDC_EDT_TMID || id == IDC_EDT_TTOP)) {
                double vb = s->params.thr_bot_pct;
                double vm = s->params.thr_mid_pct;
                double vt = s->params.thr_top_pct;
                if (dlg_detail::parse_double(dlg, IDC_EDT_TBOT, vb) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_TMID, vm) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_TTOP, vt) &&
                    vb >= 1.0 && vb < vm && vm < vt && vt <= 99.0) {
                    s->params.thr_bot_pct = vb;
                    s->params.thr_mid_pct = vm;
                    s->params.thr_top_pct = vt;
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_PRE_105090) {
                s->params.thr_bot_pct = 10.0;
                s->params.thr_mid_pct = 50.0;
                s->params.thr_top_pct = 90.0;
                Helper::sync_edits(dlg, s);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_PRE_205080) {
                s->params.thr_bot_pct = 20.0;
                s->params.thr_mid_pct = 50.0;
                s->params.thr_top_pct = 80.0;
                Helper::sync_edits(dlg, s);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_EXPORT_CSV) {
                const bool en_ui = m11::i18n::IsEnglish();
                if (!s->study.valid) {
                    ::MessageBoxW(dlg,
                                 en_ui ? L"No valid CD / trench scan data to export." : L"当前无可导出的有效 CD / 沟槽扫描数据。",
                                 en_ui ? L"Export CSV" : L"导出 CSV", MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                CFileDialog fdlg(
                    FALSE, L"csv", L"cd_trench_study.csv",
                    OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    en_ui ? L"CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"
                          : L"CSV 文件 (*.csv)|*.csv|所有文件 (*.*)|*.*||",
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    const std::wstring out_path(fdlg.GetPathName());
                    if (m11::cdtrench::ExportCdTrenchCsv(out_path, s->study)) {
                        dlg_detail::ensure_file_utf8_bom(out_path);
                        ::MessageBoxW(dlg,
                                     en_ui ? L"Exported SEMI P47 row-wise CD / LER / LWR CSV."
                                           : L"已成功导出 SEMI P47 逐行 CD / LER / LWR 报告 CSV。",
                                     en_ui ? L"Export Complete" : L"导出成功", MB_ICONINFORMATION | MB_OK);
                    } else {
                        ::MessageBoxW(dlg,
                                     en_ui ? L"Failed to write CSV file; check target permissions."
                                           : L"写入 CSV 文件失败，请检查目标路径权限。",
                                     en_ui ? L"Export Failed" : L"导出失败", MB_ICONERROR | MB_OK);
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                double vb = s->params.thr_bot_pct, vm = s->params.thr_mid_pct, vt = s->params.thr_top_pct;
                if (dlg_detail::parse_double(dlg, IDC_EDT_TBOT, vb) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_TMID, vm) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_TTOP, vt) &&
                    vb >= 1.0 && vb < vm && vm < vt && vt <= 99.0) {
                    s->params.thr_bot_pct = vb;
                    s->params.thr_mid_pct = vm;
                    s->params.thr_top_pct = vt;
                }
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"SEMI P47 半导体临界尺寸与沟槽分析 (CD / LER / LWR)", 568, 328);
    db.add_groupbox(IDC_GRP_PARAM, 8, 8, 152, 206, L"CD / 沟槽参数设置");

    db.add_label(IDC_LBL_ORI, 16, 26, 136, 12, L"栅线方向:");
    db.add_combo(IDC_CMB_ORI, 16, 40, 136, 80);

    db.add_label(IDC_LBL_POL, 16, 62, 136, 12, L"特征极性:");
    db.add_combo(IDC_CMB_POL, 16, 76, 136, 80);

    db.add_label(IDC_LBL_TBOT, 16, 100, 44, 12, L"底部 %:");
    db.add_edit(IDC_EDT_TBOT, 62, 98, 90, 15);

    db.add_label(IDC_LBL_TMID, 16, 120, 44, 12, L"中部 %:");
    db.add_edit(IDC_EDT_TMID, 62, 118, 90, 15);

    db.add_label(IDC_LBL_TTOP, 16, 140, 44, 12, L"顶部 %:");
    db.add_edit(IDC_EDT_TTOP, 62, 138, 90, 15);

    db.add_button(IDC_BTN_PRE_105090, 16, 162, 65, 18, L"10 / 50 / 90");
    db.add_button(IDC_BTN_PRE_205080, 87, 162, 65, 18, L"20 / 50 / 80");
    db.add_button(IDC_BTN_EXPORT_CSV, 16, 186, 136, 20, L"导出逐行 CSV...");

    db.add_multiline_readonly_edit(IDC_EDT_STATUS, 8, 220, 152, 74);

    db.add_button(IDOK, 8, 302, 72, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 88, 302, 72, 18, L"取消");

    db.add_static_notify(IDC_CD_CANVAS, 166, 8, 394, 312);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioParams = st.params;
        return true;
    }
    return false;
}

// ============================================================================
// Stage 20 Wave 2: Shell CAD Compare, SEM 3D Recon, and SEM Colorization Dialogs
// ============================================================================
namespace dlg_detail {

inline std::wstring resolve_sample_rel_path(const wchar_t* rel_path) {
    if (!rel_path || !rel_path[0]) return std::wstring();
    std::vector<std::wstring> bases;
    std::wstring exe_dir = m11::portable::ResolveExeDir();
    if (!exe_dir.empty()) {
        std::wstring cur = exe_dir;
        for (int up = 0; up < 5 && !cur.empty(); ++up) {
            bases.push_back(cur);
            const size_t sl = cur.find_last_of(L"\\/");
            if (sl == std::wstring::npos || sl < 2) break;
            cur = cur.substr(0, sl);
        }
    }
    wchar_t cwd[MAX_PATH]{};
    if (::GetCurrentDirectoryW(MAX_PATH, cwd) > 0) {
        std::wstring cur(cwd);
        bases.push_back(cur);
        const size_t sl = cur.find_last_of(L"\\/");
        if (sl != std::wstring::npos && sl >= 2) {
            bases.push_back(cur.substr(0, sl));
        }
    }
    for (const auto& b : bases) {
        std::wstring base = b;
        if (!base.empty() && base.back() != L'\\' && base.back() != L'/') base.push_back(L'\\');
        std::wstring cand = base + rel_path;
        if (m11::portable::FileExistsW(cand)) {
            return cand;
        }
        std::wstring cand2 = base + L"portable_app\\" + rel_path;
        if (m11::portable::FileExistsW(cand2)) {
            return cand2;
        }
    }
    return std::wstring();
}

inline Gdiplus::Color bipolar_dev_color(double dev, double tol, double shade) noexcept {
    const double t = (std::max)(1e-6, tol);
    double r = 16.0, g = 185.0, b = 129.0; // emerald inside [-Tol, +Tol]
    if (dev > t) {
        const double u = std::clamp((dev - t) / (2.0 * t), 0.0, 1.0);
        r = 245.0 - 6.0 * u;
        g = 158.0 - 90.0 * u;
        b = 11.0 + 57.0 * u; // amber -> crimson #EF4444
    } else if (dev < -t) {
        const double u = std::clamp((-dev - t) / (2.0 * t), 0.0, 1.0);
        r = 56.0 - 19.0 * u;
        g = 189.0 - 90.0 * u;
        b = 248.0 - 13.0 * u; // cyan -> cobalt #2563EB
    }
    const double lit = std::clamp(shade, 0.35, 1.15);
    return Gdiplus::Color(
        255,
        static_cast<BYTE>(std::clamp(std::lround(r * lit), 0L, 255L)),
        static_cast<BYTE>(std::clamp(std::lround(g * lit), 0L, 255L)),
        static_cast<BYTE>(std::clamp(std::lround(b * lit), 0L, 255L)));
}

inline void draw_shell_cad_preview_to_dib(
    DibSurface& dib,
    const m11::shellcad::ShellCadStudy& st,
    int cw, int ch,
    HFONT, double dpi_scale,
    bool enable_icp = false
) {
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int left_w = (std::max)(160, static_cast<int>(std::lround((cw - pad * 2 - gap) * 0.53)));
    const int right_x = pad + left_w + gap;
    const int right_w = (std::max)(120, cw - right_x - pad);
    const int top_rh = (std::max)(90, static_cast<int>(std::lround((ch - pad * 2 - gap) * 0.48)));
    const int bot_ry = pad + top_rh + gap;
    const int bot_rh = (std::max)(90, ch - bot_ry - pad);

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.4f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 9.8f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font f_val(&ff, 9.8f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_muted(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::Pen border_pen(Gdiplus::Color(255, 203, 213, 225), 1.0f);

    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    const bool en_ui = m11::i18n::IsEnglish();
    // 1. Left panel: Phong-shaded 3D bipolar deviation mesh + tolerance colorbar
    const Gdiplus::RectF r3d(static_cast<Gdiplus::REAL>(pad), static_cast<Gdiplus::REAL>(pad),
                             static_cast<Gdiplus::REAL>(left_w), static_cast<Gdiplus::REAL>(ch - pad * 2));
    gr.FillRectangle(&br_card, r3d);
    gr.DrawRectangle(&border_pen, r3d);
    gr.DrawString(en_ui ? L"Shell CAD 3D Bipolar Deviation Map" : L"Shell CAD 3D 双极性偏差渲染",
                  -1, &f_hdr,
                  Gdiplus::PointF(r3d.X + 8.0f * sc, r3d.Y + 6.0f * sc), &sf_l, &br_dark);

    const float cbar_w = 14.0f * sc;
    const float cbar_lbl_w = 54.0f * sc;
    const float mesh_x = r3d.X + 10.0f * sc;
    const float mesh_y = r3d.Y + 28.0f * sc;
    const float mesh_w = (std::max)(40.0f, r3d.Width - cbar_w - cbar_lbl_w - 24.0f * sc);
    const float mesh_h = (std::max)(40.0f, r3d.Height - 44.0f * sc);

    if (st.valid && !st.disp_verts.empty() && !st.disp_tris.empty() &&
        st.disp_dev_um.size() == st.disp_verts.size()) {
        // Compute centered isometric projection
        double minx = 1e30, maxx = -1e30, miny = 1e30, maxy = -1e30, minz = 1e30, maxz = -1e30;
        for (const auto& v : st.disp_verts) {
            if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) continue;
            if (v.x < minx) minx = v.x;
            if (v.x > maxx) maxx = v.x;
            if (v.y < miny) miny = v.y;
            if (v.y > maxy) maxy = v.y;
            if (v.z < minz) minz = v.z;
            if (v.z > maxz) maxz = v.z;
        }
        const double cx3 = 0.5 * (minx + maxx), cy3 = 0.5 * (miny + maxy), cz3 = 0.5 * (minz + maxz);
        const double span_xy = (std::max)(1e-6, (std::max)(maxx - minx, maxy - miny));
        const double span_z = (std::max)(1e-6, maxz - minz);
        const double z_exag = (span_z < 0.18 * span_xy) ? (0.18 * span_xy / span_z) : 1.0;

        constexpr double yaw = 0.62;   // ~35.5 deg
        constexpr double pitch = 0.52; // ~30 deg
        const double cyaw = std::cos(yaw), syaw = std::sin(yaw);
        const double cp = std::cos(pitch), sp = std::sin(pitch);

        struct ProjVert { float sx, sy, depth; };
        std::vector<ProjVert> pv(st.disp_verts.size());
        float pmin_x = 1e30f, pmax_x = -1e30f, pmin_y = 1e30f, pmax_y = -1e30f;
        for (size_t i = 0; i < st.disp_verts.size(); ++i) {
            const double x = st.disp_verts[i].x - cx3;
            const double y = st.disp_verts[i].y - cy3;
            const double z = (st.disp_verts[i].z - cz3) * z_exag;
            const double rx = cyaw * x - syaw * y;
            const double ry = syaw * x + cyaw * y;
            const double sy3 = cp * ry - sp * z;
            const double depth = sp * ry + cp * z;
            pv[i] = { static_cast<float>(rx), static_cast<float>(-sy3), static_cast<float>(depth) };
            if (pv[i].sx < pmin_x) pmin_x = pv[i].sx;
            if (pv[i].sx > pmax_x) pmax_x = pv[i].sx;
            if (pv[i].sy < pmin_y) pmin_y = pv[i].sy;
            if (pv[i].sy > pmax_y) pmax_y = pv[i].sy;
        }
        const float pw = (std::max)(1e-4f, pmax_x - pmin_x);
        const float ph = (std::max)(1e-4f, pmax_y - pmin_y);
        const float psc = (std::min)(mesh_w / pw, mesh_h / ph) * 0.92f;
        const float off_x = mesh_x + 0.5f * mesh_w - 0.5f * (pmin_x + pmax_x) * psc;
        const float off_y = mesh_y + 0.5f * mesh_h - 0.5f * (pmin_y + pmax_y) * psc;
        for (auto& p : pv) {
            p.sx = p.sx * psc + off_x;
            p.sy = p.sy * psc + off_y;
        }

        struct TriSort { uint32_t idx; float depth; };
        std::vector<TriSort> order;
        order.reserve(st.disp_tris.size());
        for (uint32_t ti = 0; ti < static_cast<uint32_t>(st.disp_tris.size()); ++ti) {
            const auto& t = st.disp_tris[ti];
            if (t.v0 >= pv.size() || t.v1 >= pv.size() || t.v2 >= pv.size()) continue;
            const float d = (pv[t.v0].depth + pv[t.v1].depth + pv[t.v2].depth) * (1.0f / 3.0f);
            order.push_back({ ti, d });
        }
        std::sort(order.begin(), order.end(), [](const TriSort& a, const TriSort& b) {
            return a.depth < b.depth;
        });

        // Light vector
        const double lx = -0.35, ly = -0.45, lz = 0.82;
        Gdiplus::SolidBrush tri_brush(Gdiplus::Color(255, 16, 185, 129));
        for (const auto& ts : order) {
            const auto& t = st.disp_tris[ts.idx];
            const auto& a = st.disp_verts[t.v0];
            const auto& b = st.disp_verts[t.v1];
            const auto& c = st.disp_verts[t.v2];
            const double ux = b.x - a.x, uy = b.y - a.y, uz = (b.z - a.z) * z_exag;
            const double vx = c.x - a.x, vy = c.y - a.y, vz = (c.z - a.z) * z_exag;
            double nx3 = uy * vz - uz * vy;
            double ny3 = uz * vx - ux * vz;
            double nz3 = ux * vy - uy * vx;
            const double nl = std::sqrt(nx3 * nx3 + ny3 * ny3 + nz3 * nz3);
            double shade = 0.85;
            if (nl > 1e-12) {
                nx3 /= nl; ny3 /= nl; nz3 /= nl;
                if (nz3 < 0.0) { nx3 = -nx3; ny3 = -ny3; nz3 = -nz3; }
                shade = 0.45 + 0.65 * (std::max)(0.0, nx3 * lx + ny3 * ly + nz3 * lz);
            }
            const double dev = (st.disp_dev_um[t.v0] + st.disp_dev_um[t.v1] + st.disp_dev_um[t.v2]) / 3.0;
            tri_brush.SetColor(bipolar_dev_color(dev, st.tol_um, shade));
            Gdiplus::PointF pts[3] = {
                Gdiplus::PointF(pv[t.v0].sx, pv[t.v0].sy),
                Gdiplus::PointF(pv[t.v1].sx, pv[t.v1].sy),
                Gdiplus::PointF(pv[t.v2].sx, pv[t.v2].sy)
            };
            gr.FillPolygon(&tri_brush, pts, 3);
        }

        // Vertical bipolar tolerance colorbar
        const float bx = mesh_x + mesh_w + 8.0f * sc;
        const int by_i = static_cast<int>(std::lround(mesh_y + 8.0f * sc));
        const int bh_i = (std::max)(40, static_cast<int>(std::lround(mesh_h - 16.0f * sc)));
        const double max_abs = (std::max)(st.tol_um * 2.5, (std::max)(std::abs(st.max_pos_dev_um), std::abs(st.max_neg_dev_um)));
        for (int py = 0; py < bh_i; ++py) {
            const double dev_s = max_abs * (1.0 - 2.0 * py / static_cast<double>((std::max)(1, bh_i - 1)));
            const Gdiplus::Color col = bipolar_dev_color(dev_s, st.tol_um, 1.0);
            dib.fill_rect(static_cast<int>(std::lround(bx)), by_i + py,
                          static_cast<int>(std::lround(cbar_w)), 1,
                          DibSurface::rgb(col.GetRed(), col.GetGreen(), col.GetBlue()));
        }
        Gdiplus::Pen cb_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&cb_pen, bx, static_cast<float>(by_i), cbar_w, static_cast<float>(bh_i));

        auto draw_cb_lbl = [&](double val, float y_frac, const wchar_t* fmt) {
            wchar_t tbuf[32]{};
            std::swprintf(tbuf, 32, fmt, val);
            gr.DrawString(tbuf, -1, &f_sm,
                          Gdiplus::PointF(bx + cbar_w + 4.0f * sc,
                                          static_cast<float>(by_i) + y_frac * bh_i - 6.0f * sc),
                          &sf_l, &br_muted);
        };
        draw_cb_lbl(max_abs, 0.0f, L"+%.1f");
        draw_cb_lbl(st.tol_um, 0.30f, L"+%.1f");
        draw_cb_lbl(0.0, 0.50f, L"0 µm");
        draw_cb_lbl(-st.tol_um, 0.70f, L"%.1f");
        draw_cb_lbl(-max_abs, 1.0f, L"%.1f");
    } else {
        gr.DrawString(en_ui ? L"Waiting for valid measured surface or nominal CAD mesh..."
                            : L"正在等待有效的测量表面或名义 CAD 网格...",
                      -1, &f_sm,
                      Gdiplus::PointF(mesh_x + 12.0f * sc, mesh_y + mesh_h * 0.45f), &sf_l, &br_muted);
    }

    // 2. Top-right card: Signed Deviation Histogram + ±Tol dashed lines
    const Gdiplus::RectF rhist(static_cast<Gdiplus::REAL>(right_x), static_cast<Gdiplus::REAL>(pad),
                               static_cast<Gdiplus::REAL>(right_w), static_cast<Gdiplus::REAL>(top_rh));
    gr.FillRectangle(&br_card, rhist);
    gr.DrawRectangle(&border_pen, rhist);
    gr.DrawString(en_ui ? L"Signed Deviation Histogram (±Tol Green Band)"
                        : L"有符号偏差分布直方图 (±Tol 绿色公差带)",
                  -1, &f_hdr,
                  Gdiplus::PointF(rhist.X + 8.0f * sc, rhist.Y + 6.0f * sc), &sf_l, &br_dark);

    if (st.valid && st.hist_centers_um.size() >= 2 && st.hist_pct.size() == st.hist_centers_um.size()) {
        const float hx = rhist.X + 32.0f * sc;
        const float hy = rhist.Y + 28.0f * sc;
        const float hw = (std::max)(40.0f, rhist.Width - 44.0f * sc);
        const float hh = (std::max)(36.0f, rhist.Height - 48.0f * sc);

        double xmin = st.hist_centers_um.front(), xmax = st.hist_centers_um.back();
        if (xmax - xmin < 1e-6) { xmin -= 1.0; xmax += 1.0; }
        double pmax = 1.0;
        for (double p : st.hist_pct) pmax = (std::max)(pmax, p);
        pmax *= 1.12;

        // Green in-tolerance zone shading
        const float x_tol_l = hx + static_cast<float>(std::clamp((-st.tol_um - xmin) / (xmax - xmin), 0.0, 1.0)) * hw;
        const float x_tol_r = hx + static_cast<float>(std::clamp((st.tol_um - xmin) / (xmax - xmin), 0.0, 1.0)) * hw;
        if (x_tol_r > x_tol_l) {
            Gdiplus::SolidBrush br_band(Gdiplus::Color(28, 16, 185, 129));
            gr.FillRectangle(&br_band, x_tol_l, hy, x_tol_r - x_tol_l, hh);
        }

        const float bw = (std::max)(2.0f, hw / static_cast<float>(st.hist_centers_um.size()) - 1.0f);
        Gdiplus::SolidBrush br_bar(Gdiplus::Color(220, 16, 185, 129));
        for (size_t i = 0; i < st.hist_centers_um.size(); ++i) {
            const double xc = st.hist_centers_um[i];
            const float bh = static_cast<float>((st.hist_pct[i] / pmax) * hh);
            const float bx = hx + static_cast<float>((xc - xmin) / (xmax - xmin)) * hw - 0.5f * bw;
            if (xc > st.tol_um) br_bar.SetColor(Gdiplus::Color(220, 239, 68, 68));
            else if (xc < -st.tol_um) br_bar.SetColor(Gdiplus::Color(220, 37, 99, 235));
            else br_bar.SetColor(Gdiplus::Color(220, 16, 185, 129));
            gr.FillRectangle(&br_bar, std::clamp(bx, hx, hx + hw - bw), hy + hh - bh, bw, bh);
        }

        Gdiplus::Pen tol_pen(Gdiplus::Color(255, 5, 150, 105), 1.4f * sc);
        tol_pen.SetDashStyle(Gdiplus::DashStyleDash);
        gr.DrawLine(&tol_pen, x_tol_l, hy, x_tol_l, hy + hh);
        gr.DrawLine(&tol_pen, x_tol_r, hy, x_tol_r, hy + hh);

        Gdiplus::Pen ax_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&ax_pen, hx, hy, hw, hh);

        wchar_t lbl[64]{};
        std::swprintf(lbl, 64, L"%.1f%%", pmax);
        gr.DrawString(lbl, -1, &f_sm, Gdiplus::RectF(rhist.X + 2.0f, hy - 5.0f, 28.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(lbl, 64, L"%.1f .. +%.1f µm  (±%.1f)", xmin, xmax, st.tol_um);
        gr.DrawString(lbl, -1, &f_sm, Gdiplus::PointF(hx, hy + hh + 3.0f * sc), &sf_l, &br_muted);
    }

    // 3. Bottom-right card: GD&T & ICP Summary Table
    const Gdiplus::RectF rtab(static_cast<Gdiplus::REAL>(right_x), static_cast<Gdiplus::REAL>(bot_ry),
                              static_cast<Gdiplus::REAL>(right_w), static_cast<Gdiplus::REAL>(bot_rh));
    gr.FillRectangle(&br_card, rtab);
    gr.DrawRectangle(&border_pen, rtab);
    gr.DrawString(en_ui ? L"GD&T Deviation & 6-DOF ICP Summary" : L"GD&T 偏差与 6-DOF ICP 配准汇总",
                  -1, &f_hdr,
                  Gdiplus::PointF(rtab.X + 8.0f * sc, rtab.Y + 6.0f * sc), &sf_l, &br_dark);

    if (st.valid) {
        struct Row { std::wstring k; std::wstring v; };
        auto fmt1 = [](const wchar_t* f, double a) {
            wchar_t b[64]{}; std::swprintf(b, 64, f, a); return std::wstring(b);
        };
        auto fmt2 = [](const wchar_t* f, double a, double b) {
            wchar_t bf[64]{}; std::swprintf(bf, 64, f, a, b); return std::wstring(bf);
        };
        const Row rows[] = {
            { en_ui ? L"Nominal Reference" : L"名义参考模型",
              st.nominal_label.empty() ? std::wstring(L"Nominal") : std::wstring(translate_ui_if_en(st.nominal_label.c_str())) },
            { en_ui ? L"In-Tolerance" : L"公差带合格率 In-Tol", fmt1(L"%.2f %%", st.in_tol_pct) },
            { en_ui ? L"Out-of-Tol (+ / -)" : L"超差 (+Over / -Under)", fmt2(L"%.1f%% / %.1f%%", st.over_tol_pct, st.under_tol_pct) },
            { en_ui ? L"RMS / Mean Dev" : L"RMS / 均值偏差", fmt2(L"%.3f / %.3f µm", st.rms_dev_um, st.mean_dev_um) },
            { en_ui ? L"Peak (+Max / -Max)" : L"极值 (+Max / -Max)", fmt2(L"+%.2f / %.2f µm", st.max_pos_dev_um, st.max_neg_dev_um) },
            { en_ui ? L"ICP Pre -> Post RMS" : L"ICP 配准前 -> 后 RMS", (st.icp_applied || enable_icp)
                ? fmt2(en_ui ? L"%.2f -> %.2f µm (Converged)" : L"%.2f -> %.2f µm (已最优收敛)", st.rms_before_icp_um, st.rms_dev_um)
                : (en_ui ? L"ICP Disabled" : L"未启用 ICP") },
            { en_ui ? L"ICP Shift (ΔX,ΔY,ΔZ)" : L"ICP 平移 (ΔX,ΔY,ΔZ)", st.icp_applied ? [&]() {
                wchar_t bf[96]{};
                std::swprintf(bf, 96, L"%.1f, %.1f, %.1f µm", st.icp_trans_um[0], st.icp_trans_um[1], st.icp_trans_um[2]);
                return std::wstring(bf);
            }() : L"\x2014" }
        };
        const float y0 = rtab.Y + 28.0f * sc;
        const float rh = (std::max)(16.0f * sc, (rtab.Height - 34.0f * sc) / 7.0f);
        const float lw = rtab.Width * 0.40f;
        const float vw = rtab.Width - lw - 14.0f * sc;
        for (int i = 0; i < 7; ++i) {
            const float y = y0 + i * rh;
            if (i % 2 == 1) {
                Gdiplus::SolidBrush alt(Gdiplus::Color(255, 248, 250, 252));
                gr.FillRectangle(&alt, rtab.X + 4.0f * sc, y - 1.0f, rtab.Width - 8.0f * sc, rh);
            }
            gr.DrawString(rows[i].k.c_str(), -1, &f_sm, Gdiplus::RectF(rtab.X + 8.0f * sc, y, lw, rh), &sf_l, &br_muted);
            gr.DrawString(rows[i].v.c_str(), -1, &f_val, Gdiplus::RectF(rtab.X + 8.0f * sc + lw, y, vw, rh), &sf_r, &br_dark);
        }
    }
}

} // namespace dlg_detail

inline bool ShowShellCadCompareDlg(
    CWnd* pParent,
    const mt::StudiableGrid& grid,
    m11::shellcad::ShellCadParams& ioParams
) {
    enum : WORD {
        IDC_GRP_CAD        = 2441,
        IDC_LBL_NOM        = 2442,
        IDC_CMB_NOM        = 2443,
        IDC_LBL_CADPATH    = 2444,
        IDC_EDT_CADPATH    = 2445,
        IDC_BTN_BROWSE_CAD = 2446,
        IDC_BTN_LOAD_BLADE = 2447,
        IDC_CHK_ICP        = 2448,
        IDC_LBL_TOL        = 2449,
        IDC_EDT_TOL        = 2450,
        IDC_BTN_TOL2       = 2451,
        IDC_BTN_TOL5       = 2452,
        IDC_BTN_TOL10      = 2453,
        IDC_BTN_EXPORT_CAD = 2454,
        IDC_EDT_CAD_STAT   = 2455,
        IDC_CAD_CANVAS     = 2456
    };

    struct State {
        const mt::StudiableGrid* grid = nullptr;
        m11::shellcad::ShellCadParams params{};
        m11::shellcad::ShellCadStudy study{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.grid = &grid;
    st.params = ioParams;
    if (!std::isfinite(st.params.tol_um) || st.params.tol_um <= 0.0) st.params.tol_um = 5.0;

    struct Helper {
        static int mode_to_combo(int mode, const std::wstring& path) {
            if (mode == 4 || (!path.empty() && mode == 0)) return 0;
            if (mode == 0) return 1;
            if (mode == 1) return 2;
            if (mode == 2) return 3;
            if (mode == 3) return 4;
            return 1;
        }
        static int combo_to_mode(int sel) {
            switch (sel) {
            case 0: return 4;
            case 1: return 0;
            case 2: return 1;
            case 3: return 2;
            case 4: return 3;
            default: return 0;
            }
        }
        static void recompute(HWND dlg, State* s) {
            if (!s || !s->grid || s->grid->empty()) {
                s->study = {};
            } else {
                m11::shellcad::ShellCadParams effective = s->params;
                if (effective.nominal_mode != 4) effective.nominal_path.clear();
                s->study = m11::shellcad::ComputeShellCadCompare(
                    s->grid->z_um.data(), s->grid->nx, s->grid->ny,
                    s->grid->dx_um, s->grid->dy_um, effective);
            }
            const bool en_ui = m11::i18n::IsEnglish();
            wchar_t rbuf[512]{};
            if (!s->study.valid) {
                std::swprintf(rbuf, 512,
                              en_ui ? L"Shell CAD comparison not ready.\r\n"
                                      L"If External CAD is selected, browse .stl/.obj/.ply or load demo Blade STL."
                                    : L"Shell CAD 形态比对未就绪。\r\n"
                                      L"如选择了“外部 CAD”，请浏览有效 .stl/.obj/.ply 或点击载入叶片标杆。");
            } else {
                std::swprintf(rbuf, 512,
                              en_ui ? L"Ref: %s\r\n"
                                      L"In-Tol (±%.1f µm): %.2f %%\r\n"
                                      L"RMS Dev: %.3f µm (Pre-ICP: %.3f)\r\n"
                                      L"+Max / -Max: +%.2f / %.2f µm"
                                    : L"参考: %s\r\n"
                                      L"In-Tol (±%.1f µm): %.2f %%\r\n"
                                      L"RMS 偏差: %.3f µm (ICP前: %.3f)\r\n"
                                      L"+Max / -Max: +%.2f / %.2f µm",
                              dlg_detail::translate_ui_if_en(s->study.nominal_label.c_str()),
                              s->study.tol_um, s->study.in_tol_pct,
                              s->study.rms_dev_um, s->study.rms_before_icp_um,
                              s->study.max_pos_dev_um, s->study.max_neg_dev_um);
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_CAD_STAT, rbuf);
            s->canvas.invalidate();
        }
        static void update_cad_enable(HWND dlg, const State* s) {
            const bool ext = (s->params.nominal_mode == 4);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_CADPATH), ext ? TRUE : FALSE);
            ::EnableWindow(::GetDlgItem(dlg, IDC_BTN_BROWSE_CAD), ext ? TRUE : FALSE);
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            const bool en_ui = m11::i18n::IsEnglish();
            HWND hNom = ::GetDlgItem(dlg, IDC_CMB_NOM);
            ::SendMessageW(hNom, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"External CAD (.stl/.obj/.ply)" : L"外部 CAD (.stl/.obj/.ply)"));
            ::SendMessageW(hNom, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Plane" : L"平面 (Plane)"));
            ::SendMessageW(hNom, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Cylinder" : L"圆柱 (Cylinder)"));
            ::SendMessageW(hNom, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Sphere" : L"球面 (Sphere)"));
            ::SendMessageW(hNom, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(en_ui ? L"Asphere" : L"非球面 (Asphere)"));
            const int csel = Helper::mode_to_combo(s->params.nominal_mode, s->params.nominal_path);
            s->params.nominal_mode = Helper::combo_to_mode(csel);
            ::SendMessageW(hNom, CB_SETCURSEL, csel, 0);

            s->syncing = true;
            ::SetDlgItemTextW(dlg, IDC_EDT_CADPATH, s->params.nominal_path.c_str());
            ::CheckDlgButton(dlg, IDC_CHK_ICP, s->params.enable_icp ? BST_CHECKED : BST_UNCHECKED);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_TOL, s->params.tol_um, 2);
            s->syncing = false;
            Helper::update_cad_enable(dlg, s);

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_shell_cad_preview_to_dib(dib, s->study, cw, ch, hf, dpi, s->params.enable_icp);
            };
            s->canvas.attach(dlg, IDC_CAD_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (code == CBN_SELCHANGE && id == IDC_CMB_NOM) {
                const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_NOM, CB_GETCURSEL, 0, 0));
                s->params.nominal_mode = Helper::combo_to_mode(sel);
                Helper::update_cad_enable(dlg, s);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_CHK_ICP) {
                s->params.enable_icp = (::IsDlgButtonChecked(dlg, IDC_CHK_ICP) == BST_CHECKED);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing && id == IDC_EDT_TOL) {
                double vt = s->params.tol_um;
                if (dlg_detail::parse_double(dlg, IDC_EDT_TOL, vt) && vt > 0.01 && vt <= 1e5) {
                    s->params.tol_um = vt;
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (code == EN_KILLFOCUS && !s->syncing && id == IDC_EDT_CADPATH) {
                wchar_t buf[1024]{};
                ::GetDlgItemTextW(dlg, IDC_EDT_CADPATH, buf, 1024);
                s->params.nominal_path = buf;
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_TOL2 || id == IDC_BTN_TOL5 || id == IDC_BTN_TOL10) {
                s->params.tol_um = (id == IDC_BTN_TOL2) ? 2.0 : (id == IDC_BTN_TOL5 ? 5.0 : 10.0);
                s->syncing = true;
                dlg_detail::set_dlg_num(dlg, IDC_EDT_TOL, s->params.tol_um, 1);
                s->syncing = false;
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_BROWSE_CAD) {
                const bool en_ui = m11::i18n::IsEnglish();
                CFileDialog fdlg(
                    TRUE, L"stl", nullptr,
                    OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    en_ui ? L"3D Mesh Models (*.stl;*.obj;*.ply)|*.stl;*.obj;*.ply|All Files (*.*)|*.*||"
                          : L"3D 网格模型 (*.stl;*.obj;*.ply)|*.stl;*.obj;*.ply|所有文件 (*.*)|*.*||",
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    s->params.nominal_mode = 4;
                    s->params.nominal_path = std::wstring(fdlg.GetPathName());
                    ::SendDlgItemMessageW(dlg, IDC_CMB_NOM, CB_SETCURSEL, 0, 0);
                    s->syncing = true;
                    ::SetDlgItemTextW(dlg, IDC_EDT_CADPATH, s->params.nominal_path.c_str());
                    s->syncing = false;
                    Helper::update_cad_enable(dlg, s);
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_LOAD_BLADE) {
                const bool en_ui = m11::i18n::IsEnglish();
                std::wstring blade = dlg_detail::resolve_sample_rel_path(L"samples\\Turbine_Blade_Nominal.stl");
                if (blade.empty()) {
                    ::MessageBoxW(dlg,
                                 en_ui ? L"Turbine_Blade_Nominal.stl was not found in exe or samples\\ directory."
                                       : L"未在程序目录或 samples\\ 下找到 Turbine_Blade_Nominal.stl。",
                                 en_ui ? L"Load Demo Blade" : L"载入叶片标杆", MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                s->params.nominal_mode = 4;
                s->params.nominal_path = blade;
                ::SendDlgItemMessageW(dlg, IDC_CMB_NOM, CB_SETCURSEL, 0, 0);
                s->syncing = true;
                ::SetDlgItemTextW(dlg, IDC_EDT_CADPATH, blade.c_str());
                s->syncing = false;
                Helper::update_cad_enable(dlg, s);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_EXPORT_CAD) {
                const bool en_ui = m11::i18n::IsEnglish();
                if (!s->study.valid) {
                    ::MessageBoxW(dlg,
                                 en_ui ? L"No valid Shell CAD deviation result to export."
                                       : L"当前无可导出的有效 Shell CAD 偏差结果。",
                                 en_ui ? L"Export Deviation CSV" : L"导出偏差 CSV", MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                CFileDialog fdlg(
                    FALSE, L"csv", L"shell_cad_deviation.csv",
                    OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    en_ui ? L"CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"
                          : L"CSV 文件 (*.csv)|*.csv|所有文件 (*.*)|*.*||",
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    const std::wstring out_path(fdlg.GetPathName());
                    if (m11::shellcad::ExportShellCadCsv(out_path, s->study)) {
                        dlg_detail::ensure_file_utf8_bom(out_path);
                        ::MessageBoxW(dlg,
                                     en_ui ? L"Exported Shell CAD deviation histogram & GD&T report CSV."
                                           : L"已成功导出 Shell CAD 偏差直方图与 GD&T 报告 CSV。",
                                     en_ui ? L"Export Complete" : L"导出成功", MB_ICONINFORMATION | MB_OK);
                    } else {
                        ::MessageBoxW(dlg,
                                     en_ui ? L"Failed to export CSV; check write permissions."
                                           : L"导出 CSV 文件失败，请检查写入权限。",
                                     en_ui ? L"Export Failed" : L"导出失败", MB_ICONERROR | MB_OK);
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                wchar_t buf[1024]{};
                ::GetDlgItemTextW(dlg, IDC_EDT_CADPATH, buf, 1024);
                s->params.nominal_path = buf;
                double vt = s->params.tol_um;
                if (dlg_detail::parse_double(dlg, IDC_EDT_TOL, vt) && vt > 0.01) s->params.tol_um = vt;
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"Shell CAD 自由曲面网格形态偏差比对 (6-DOF ICP / GD&T)", 612, 336);
    db.add_groupbox(IDC_GRP_CAD, 8, 8, 186, 224, L"名义模型与配准设置");

    db.add_label(IDC_LBL_NOM, 16, 24, 170, 12, L"参考名义曲面:");
    db.add_combo(IDC_CMB_NOM, 16, 38, 170, 90);

    db.add_label(IDC_LBL_CADPATH, 16, 58, 170, 12, L"外部 CAD 路径 (.stl/.obj/.ply):");
    db.add_edit(IDC_EDT_CADPATH, 16, 72, 126, 15);
    db.add_button(IDC_BTN_BROWSE_CAD, 144, 72, 42, 15, L"浏览...");
    db.add_button(IDC_BTN_LOAD_BLADE, 16, 92, 170, 18, L"载入标杆叶片 STL...");

    db.add_checkbox(IDC_CHK_ICP, 16, 118, 170, 14, L"启用 6-DOF ICP 刚体配准");

    db.add_label(IDC_LBL_TOL, 16, 140, 88, 12, L"公差 ±Tol (µm):");
    db.add_edit(IDC_EDT_TOL, 108, 138, 78, 15);

    db.add_button(IDC_BTN_TOL2, 16, 160, 52, 18, L"2.0");
    db.add_button(IDC_BTN_TOL5, 75, 160, 52, 18, L"5.0");
    db.add_button(IDC_BTN_TOL10, 134, 160, 52, 18, L"10.0");
    db.add_button(IDC_BTN_EXPORT_CAD, 16, 186, 170, 20, L"导出偏差 CSV...");

    db.add_multiline_readonly_edit(IDC_EDT_CAD_STAT, 8, 238, 186, 62);
    db.add_button(IDOK, 8, 308, 90, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 104, 308, 90, 18, L"取消");

    db.add_static_notify(IDC_CAD_CANVAS, 200, 8, 404, 320);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioParams = st.params;
        return true;
    }
    return false;
}

namespace dlg_detail {

struct SemQuadThumb {
    int w = 0;
    int h = 0;
    std::vector<double> gray;
};

inline void draw_sem_3d_preview_to_dib(
    DibSurface& dib,
    const SemQuadThumb thumbs[4],
    const m11::sem::Sem3DReconResult& res,
    int cw, int ch,
    HFONT, double dpi_scale
) {
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int strip_h = (std::max)(78, static_cast<int>(std::lround((ch - pad * 2 - gap) * 0.28)));
    const int main_y = pad + strip_h + gap;
    const int main_h = (std::max)(110, ch - main_y - pad);

    const Gdiplus::RectF r_top(static_cast<Gdiplus::REAL>(pad), static_cast<Gdiplus::REAL>(pad),
                               static_cast<Gdiplus::REAL>(cw - pad * 2), static_cast<Gdiplus::REAL>(strip_h));
    const Gdiplus::RectF r_bot(static_cast<Gdiplus::REAL>(pad), static_cast<Gdiplus::REAL>(main_y),
                               static_cast<Gdiplus::REAL>(cw - pad * 2), static_cast<Gdiplus::REAL>(main_h));

    // Top 4-quadrant thumbnails
    dib.fill_rect(pad, pad, cw - pad * 2, strip_h, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(pad, pad, cw - pad * 2, strip_h, DibSurface::rgb(203, 213, 225));

    const int q_gap = static_cast<int>(std::lround(8.0 * sc));
    const int q_top = pad + static_cast<int>(std::lround(22.0 * sc));
    const int q_h = (std::max)(24, strip_h - static_cast<int>(std::lround(30.0 * sc)));
    const int q_w = (std::max)(24, (cw - pad * 2 - q_gap * 5) / 4);
    for (int qi = 0; qi < 4; ++qi) {
        const int qx = pad + q_gap + qi * (q_w + q_gap);
        const SemQuadThumb& tb = thumbs[qi];
        if (tb.w > 0 && tb.h > 0 && tb.gray.size() == static_cast<size_t>(tb.w) * tb.h) {
            const int draw_sz = (std::min)(q_w, q_h);
            const int dx = qx + (q_w - draw_sz) / 2;
            const int dy = q_top + (q_h - draw_sz) / 2;
            for (int py = 0; py < draw_sz; ++py) {
                const int dst_y = dy + py;
                if (dst_y < 0 || dst_y >= dib.h) continue;
                const int sy = (std::clamp)(static_cast<int>((py + 0.5) * tb.h / static_cast<double>(draw_sz)), 0, tb.h - 1);
                std::uint32_t* drow = dib.bits + dst_y * dib.w;
                const double* srow = tb.gray.data() + static_cast<size_t>(sy) * tb.w;
                for (int px = 0; px < draw_sz; ++px) {
                    const int dst_x = dx + px;
                    if (dst_x < 0 || dst_x >= dib.w) continue;
                    const int sx = (std::clamp)(static_cast<int>((px + 0.5) * tb.w / static_cast<double>(draw_sz)), 0, tb.w - 1);
                    const std::uint8_t v = static_cast<std::uint8_t>(std::clamp(std::lround(srow[sx] * 255.0), 0L, 255L));
                    drow[dst_x] = DibSurface::rgb(v, v, v);
                }
            }
            dib.draw_rect_outline(dx, dy, draw_sz, draw_sz, DibSurface::rgb(100, 116, 139));
        } else {
            dib.fill_rect(qx, q_top, q_w, q_h, DibSurface::rgb(241, 245, 249));
            dib.draw_rect_outline(qx, q_top, q_w, q_h, DibSurface::rgb(203, 213, 225));
        }
    }

    // Bottom 3D shaded relief reconstruction
    dib.fill_rect(pad, main_y, cw - pad * 2, main_h, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(pad, main_y, cw - pad * 2, main_h, DibSurface::rgb(203, 213, 225));

    const int cbar_w = static_cast<int>(std::lround(14.0 * sc));
    const int cbar_lbl = static_cast<int>(std::lround(56.0 * sc));
    const int map_l = pad + static_cast<int>(std::lround(10.0 * sc));
    const int map_t = main_y + static_cast<int>(std::lround(26.0 * sc));
    const int map_r = cw - pad - cbar_w - cbar_lbl - static_cast<int>(std::lround(14.0 * sc));
    const int map_b = main_y + main_h - static_cast<int>(std::lround(22.0 * sc));
    const int avail_w = (std::max)(32, map_r - map_l);
    const int avail_h = (std::max)(32, map_b - map_t);

    double zmin = 0.0, zmax = 1.0;
    int img_x = map_l, img_y = map_t, img_w = avail_w, img_h = avail_h;
    if (res.valid && res.nx >= 2 && res.ny >= 2 && res.z_um.size() == static_cast<size_t>(res.nx) * res.ny) {
        zmin = 1e30;
        zmax = -1e30;
        for (double zv : res.z_um) {
            if (std::isfinite(zv)) {
                if (zv < zmin) zmin = zv;
                if (zv > zmax) zmax = zv;
            }
        }
        if (!std::isfinite(zmin) || zmax - zmin < 1e-12) { zmin = 0.0; zmax = 1.0; }

        const double sxy = (std::min)(static_cast<double>(avail_w) / res.nx, static_cast<double>(avail_h) / res.ny);
        img_w = (std::max)(24, static_cast<int>(std::lround(res.nx * sxy)));
        img_h = (std::max)(24, static_cast<int>(std::lround(res.ny * sxy)));
        img_x = map_l + (avail_w - img_w) / 2;
        img_y = map_t + (avail_h - img_h) / 2;

        std::uint8_t lut_r[256]{}, lut_g[256]{}, lut_b[256]{};
        for (int i = 0; i < 256; ++i) {
            m11::colormap_rgb(static_cast<double>(i) / 255.0, 0, false, lut_r[i], lut_g[i], lut_b[i]);
        }

        const double inv_span = 255.0 / (zmax - zmin);
        const double inv_2dx = 1.0 / (2.0 * (std::max)(1e-6, res.dx_um));
        const double inv_2dy = 1.0 / (2.0 * (std::max)(1e-6, res.dy_um));
        const double lx = -0.55, ly = -0.55, lz = 0.63;

        for (int py = 0; py < img_h; ++py) {
            const int dst_y = img_y + py;
            if (dst_y < 0 || dst_y >= dib.h) continue;
            const int sy = (std::clamp)(static_cast<int>((py + 0.5) * res.ny / static_cast<double>(img_h)), 0, res.ny - 1);
            const int sy0 = (std::max)(0, sy - 1);
            const int sy1 = (std::min)(res.ny - 1, sy + 1);
            std::uint32_t* drow = dib.bits + dst_y * dib.w;
            for (int px = 0; px < img_w; ++px) {
                const int dst_x = img_x + px;
                if (dst_x < 0 || dst_x >= dib.w) continue;
                const int sx = (std::clamp)(static_cast<int>((px + 0.5) * res.nx / static_cast<double>(img_w)), 0, res.nx - 1);
                const int sx0 = (std::max)(0, sx - 1);
                const int sx1 = (std::min)(res.nx - 1, sx + 1);
                const double zv = res.z_um[static_cast<size_t>(sy) * res.nx + sx];
                const double dzdx = (res.z_um[static_cast<size_t>(sy) * res.nx + sx1] -
                                     res.z_um[static_cast<size_t>(sy) * res.nx + sx0]) * inv_2dx;
                const double dzdy = (res.z_um[static_cast<size_t>(sy1) * res.nx + sx] -
                                     res.z_um[static_cast<size_t>(sy0) * res.nx + sx]) * inv_2dy;
                const double nlen = std::sqrt(dzdx * dzdx + dzdy * dzdy + 1.0);
                const double shade = std::clamp(0.55 + 0.55 * ((-dzdx * lx - dzdy * ly + lz) / nlen), 0.35, 1.15);
                const int ci = (std::clamp)(static_cast<int>((zv - zmin) * inv_span + 0.5), 0, 255);
                const std::uint8_t rr = static_cast<std::uint8_t>(std::clamp(std::lround(lut_r[ci] * shade), 0L, 255L));
                const std::uint8_t gg = static_cast<std::uint8_t>(std::clamp(std::lround(lut_g[ci] * shade), 0L, 255L));
                const std::uint8_t bb = static_cast<std::uint8_t>(std::clamp(std::lround(lut_b[ci] * shade), 0L, 255L));
                drow[dst_x] = DibSurface::rgb(rr, gg, bb);
            }
        }
        dib.draw_rect_outline(img_x, img_y, img_w, img_h, DibSurface::rgb(71, 85, 105));

        const int bx = map_r + static_cast<int>(std::lround(8.0 * sc));
        for (int py = 0; py < img_h; ++py) {
            const int ci = (std::clamp)(255 - py * 255 / (std::max)(1, img_h - 1), 0, 255);
            dib.fill_rect(bx, img_y + py, cbar_w, 1, DibSurface::rgb(lut_r[ci], lut_g[ci], lut_b[ci]));
        }
        dib.draw_rect_outline(bx, img_y, cbar_w, img_h, DibSurface::rgb(148, 163, 184));
    }

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.4f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 10.0f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_muted(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);

    const bool en_ui = m11::i18n::IsEnglish();
    gr.DrawString(en_ui ? L"4-Quadrant BSE Directional Micrographs (N / S / E / W)"
                        : L"四象限 BSE 方向显微图像 (N / S / E / W)",
                  -1, &f_hdr,
                  Gdiplus::PointF(r_top.X + 8.0f * sc, r_top.Y + 4.0f * sc), &sf_l, &br_dark);
    const wchar_t* q_names_zh[4] = { L"北 (N)", L"南 (S)", L"东 (E)", L"西 (W)" };
    const wchar_t* q_names_en[4] = { L"North (N)", L"South (S)", L"East (E)", L"West (W)" };
    const wchar_t** q_names = en_ui ? q_names_en : q_names_zh;
    for (int qi = 0; qi < 4; ++qi) {
        const float qx = static_cast<float>(pad + q_gap + qi * (q_w + q_gap));
        gr.DrawString(q_names[qi], -1, &f_sm,
                      Gdiplus::PointF(qx, static_cast<float>(q_top + q_h + 1)), &sf_l, &br_muted);
    }

    gr.DrawString(en_ui ? L"2D FFT Frankot-Chellappa Poisson 3D Topography (Shaded Relief)"
                        : L"2D FFT Frankot-Chellappa 泊松积分 3D 重建地形 (阴影浮雕)",
                  -1, &f_hdr,
                  Gdiplus::PointF(r_bot.X + 8.0f * sc, r_bot.Y + 5.0f * sc), &sf_l, &br_dark);
    if (res.valid) {
        const int bx = map_r + static_cast<int>(std::lround(8.0 * sc));
        wchar_t tbuf[128]{};
        std::swprintf(tbuf, 128, L"%.3f µm", zmax);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(bx + cbar_w + 4 * sc), static_cast<float>(img_y - 2)), &sf_l, &br_muted);
        std::swprintf(tbuf, 128, L"%.3f µm", zmin);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(bx + cbar_w + 4 * sc), static_cast<float>(img_y + img_h - 12 * sc)), &sf_l, &br_muted);
        std::swprintf(tbuf, 128, L"%d×%d px | %.2f×%.2f µm | Sa=%.3f µm | Sq=%.3f µm | Sz=%.3f µm (%.1f ms)",
                      res.nx, res.ny, res.nx * res.dx_um, res.ny * res.dy_um,
                      res.sa_um, res.sq_um, res.sz_um, res.elapsed_ms);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(map_l), static_cast<float>(img_y + img_h + 3)), &sf_l, &br_dark);
    } else {
        gr.DrawString(res.error_msg.empty()
                          ? (en_ui ? L"Load 4 quadrant BSE images to preview 3D topography reconstruction"
                                   : L"请加载 4 张四象限 BSE 图像以预览三维形貌重建")
                          : res.error_msg.c_str(),
                      -1, &f_sm, Gdiplus::PointF(static_cast<float>(map_l), static_cast<float>(map_t + avail_h * 0.44f)),
                      &sf_l, &br_muted);
    }
}

inline void draw_sem_colorize_preview_to_dib(
    DibSurface& dib,
    const mt::StudiableGrid& grid,
    const m11::sem::SemColorizeConfig& cfg,
    const m11::sem::SemColorizeResult& res,
    int cw, int ch,
    HFONT, double dpi_scale
) {
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int top_h = (std::max)(120, static_cast<int>(std::lround((ch - pad * 2 - gap) * 0.67)));
    const int bot_y = pad + top_h + gap;
    const int bot_h = (std::max)(76, ch - bot_y - pad);

    dib.fill_rect(pad, pad, cw - pad * 2, top_h, DibSurface::rgb(18, 22, 28));
    dib.draw_rect_outline(pad, pad, cw - pad * 2, top_h, DibSurface::rgb(51, 65, 85));

    const int sem_bar_h = static_cast<int>(std::lround(24.0 * sc));
    const int img_avail_w = (std::max)(32, cw - pad * 2 - static_cast<int>(std::lround(16.0 * sc)));
    const int img_avail_h = (std::max)(32, top_h - sem_bar_h - static_cast<int>(std::lround(16.0 * sc)));
    int img_x = pad + static_cast<int>(std::lround(8.0 * sc));
    int img_y = pad + static_cast<int>(std::lround(8.0 * sc));
    int img_w = img_avail_w, img_h = img_avail_h;

    if (res.valid && res.nx >= 2 && res.ny >= 2 &&
        res.argb_pixels.size() == static_cast<size_t>(res.nx) * res.ny) {
        const double sxy = (std::min)(static_cast<double>(img_avail_w) / res.nx,
                                      static_cast<double>(img_avail_h) / res.ny);
        img_w = (std::max)(24, static_cast<int>(std::lround(res.nx * sxy)));
        img_h = (std::max)(24, static_cast<int>(std::lround(res.ny * sxy)));
        img_x = pad + (cw - pad * 2 - img_w) / 2;
        img_y = pad + static_cast<int>(std::lround(6.0 * sc)) + (img_avail_h - img_h) / 2;

        for (int py = 0; py < img_h; ++py) {
            const int dst_y = img_y + py;
            if (dst_y < 0 || dst_y >= dib.h) continue;
            const int sy = (std::clamp)(static_cast<int>((py + 0.5) * res.ny / static_cast<double>(img_h)), 0, res.ny - 1);
            std::uint32_t* drow = dib.bits + dst_y * dib.w;
            const std::uint32_t* srow = res.argb_pixels.data() + static_cast<size_t>(sy) * res.nx;
            for (int px = 0; px < img_w; ++px) {
                const int dst_x = img_x + px;
                if (dst_x < 0 || dst_x >= dib.w) continue;
                const int sx = (std::clamp)(static_cast<int>((px + 0.5) * res.nx / static_cast<double>(img_w)), 0, res.nx - 1);
                drow[dst_x] = srow[sx] & 0x00FFFFFFu;
            }
        }
        dib.draw_rect_outline(img_x, img_y, img_w, img_h, DibSurface::rgb(71, 85, 105));
    }

    // Authentic dark SEM bottom info strip
    const int bar_y = pad + top_h - sem_bar_h;
    dib.fill_rect(pad + 1, bar_y, cw - pad * 2 - 2, sem_bar_h - 1, DibSurface::rgb(12, 16, 22));

    // Bottom phase summary card
    dib.fill_rect(pad, bot_y, cw - pad * 2, bot_h, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(pad, bot_y, cw - pad * 2, bot_h, DibSurface::rgb(203, 213, 225));

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 10.0f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font f_val(&ff, 10.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_muted(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::SolidBrush br_light(Gdiplus::Color(255, 226, 232, 240));

    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    if (res.valid && cfg.split_curtain > 0.01 && cfg.split_curtain < 0.99) {
        const float cx = static_cast<float>(img_x) + static_cast<float>(std::clamp(cfg.split_curtain, 0.0, 1.0)) * img_w;
        Gdiplus::Pen cur_pen(Gdiplus::Color(235, 255, 202, 8), 1.8f * sc);
        cur_pen.SetDashStyle(Gdiplus::DashStyleDash);
        gr.DrawLine(&cur_pen, cx, static_cast<float>(img_y), cx, static_cast<float>(img_y + img_h));
    }

    const double fov_um = (!grid.empty() && grid.nx > 0) ? (grid.nx * grid.dx_um) : 0.0;
    wchar_t sem_info[128]{};
    std::swprintf(sem_info, 128, L"%.1f kV | WD %.1f mm | BSE/SE | FOV %.2f µm | Lum R=%.3f",
                  cfg.hv_kv, cfg.wd_mm, fov_um, res.luminance_corr);
    gr.DrawString(sem_info, -1, &f_sm,
                  Gdiplus::PointF(static_cast<float>(pad + 10 * sc), static_cast<float>(bar_y + 5 * sc)),
                  &sf_l, &br_light);

    // 1-2-5 rounded white proportional scale bar on the right of the dark SEM bar
    if (fov_um > 1e-6 && img_w > 40) {
        static constexpr double kNiceBars[] = {
            0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 20.0, 50.0, 100.0, 200.0, 500.0
        };
        double bar_um = kNiceBars[0];
        const double target_um = fov_um * 0.22;
        for (double v : kNiceBars) {
            if (v <= target_um * 1.15) bar_um = v;
        }
        const float bar_px = std::clamp(static_cast<float>((bar_um / fov_um) * img_w),
                                        18.0f * sc, static_cast<float>(img_w) * 0.42f);
        const float bar_r = static_cast<float>(cw - pad - 10 * sc);
        const float bar_l = bar_r - bar_px;
        const float bar_cy = static_cast<float>(bar_y) + 14.0f * sc;
        Gdiplus::Pen wpen(Gdiplus::Color(255, 255, 255, 255), 2.2f * sc);
        gr.DrawLine(&wpen, bar_l, bar_cy, bar_r, bar_cy);
        gr.DrawLine(&wpen, bar_l, bar_cy - 3.0f * sc, bar_l, bar_cy + 3.0f * sc);
        gr.DrawLine(&wpen, bar_r, bar_cy - 3.0f * sc, bar_r, bar_cy + 3.0f * sc);

        wchar_t sblbl[32]{};
        std::swprintf(sblbl, 32, L"%.4g µm", bar_um);
        gr.DrawString(sblbl, -1, &f_sm,
                      Gdiplus::RectF(bar_l - 62.0f * sc, static_cast<float>(bar_y + 4 * sc),
                                     58.0f * sc, 16.0f * sc),
                      &sf_r, &br_light);
    }

    gr.DrawString(m11::i18n::IsEnglish()
                      ? L"Phase Segmentation Area & Mean Height (Luminance-Preserving Colorization)"
                      : L"相分割面积占比与均值特征 (Luminance-Preserving Colorization)",
                  -1, &f_hdr,
                  Gdiplus::PointF(static_cast<float>(pad + 8 * sc), static_cast<float>(bot_y + 5 * sc)),
                  &sf_l, &br_dark);

    if (res.valid) {
        const int K = (std::clamp)(res.num_phases, 2, 5);
        const float y0 = static_cast<float>(bot_y) + 25.0f * sc;
        const float rh = (std::max)(14.0f * sc, (bot_h - 30.0f * sc) / static_cast<float>(K));
        for (int k = 0; k < K; ++k) {
            const float y = y0 + k * rh;
            const COLORREF cr = cfg.phase_colors[k];
            Gdiplus::SolidBrush sw_br(Gdiplus::Color(255, GetRValue(cr), GetGValue(cr), GetBValue(cr)));
            gr.FillRectangle(&sw_br, static_cast<float>(pad + 10 * sc), y + 2.0f * sc, 14.0f * sc, rh - 5.0f * sc);
            gr.DrawString(cfg.phase_names[k].c_str(), -1, &f_sm,
                          Gdiplus::RectF(static_cast<float>(pad + 30 * sc), y, (cw - pad * 2) * 0.45f, rh),
                          &sf_l, &br_dark);
            wchar_t stat_b[64]{};
            std::swprintf(stat_b, 64, L"Area: %.1f%%   |   Mean Z: %.3f µm",
                          res.phase_area_pct[k], res.phase_mean_z_um[k]);
            gr.DrawString(stat_b, -1, &f_val,
                          Gdiplus::RectF(static_cast<float>(pad) + (cw - pad * 2) * 0.46f, y,
                                         (cw - pad * 2) * 0.50f, rh),
                          &sf_r, &br_muted);
        }
    }
}

} // namespace dlg_detail

inline bool ShowSem3DReconDlg(
    CWnd* pParent,
    m11::sem::Sem3DReconParams& ioParams,
    mt::StudiableGrid& outReconGrid
) {
    enum : WORD {
        IDC_GRP_SEM3D      = 2461,
        IDC_LBL_N          = 2462,
        IDC_EDT_N          = 2463,
        IDC_BTN_N          = 2464,
        IDC_LBL_S          = 2465,
        IDC_EDT_S          = 2466,
        IDC_BTN_S          = 2467,
        IDC_LBL_E          = 2468,
        IDC_EDT_E          = 2469,
        IDC_BTN_E          = 2470,
        IDC_LBL_W          = 2471,
        IDC_EDT_W          = 2472,
        IDC_BTN_W          = 2473,
        IDC_BTN_LOAD_DEMO  = 2474,
        IDC_LBL_PXSZ       = 2475,
        IDC_EDT_PXSZ       = 2476,
        IDC_LBL_ELEV       = 2477,
        IDC_EDT_ELEV       = 2478,
        IDC_LBL_ZSC        = 2479,
        IDC_EDT_ZSC        = 2480,
        IDC_BTN_PREVIEW    = 2481,
        IDC_EDT_SEM3D_STAT = 2482,
        IDC_SEM3D_CANVAS   = 2483
    };

    struct State {
        m11::sem::Sem3DReconParams params{};
        m11::sem::Sem3DReconResult result{};
        dlg_detail::SemQuadThumb thumbs[4]{};
        std::wstring cached_paths[4]{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.params = ioParams;
    if (!std::isfinite(st.params.pixel_size_um) || st.params.pixel_size_um <= 0.0) st.params.pixel_size_um = 0.25;
    if (!std::isfinite(st.params.takeoff_angle_deg) || st.params.takeoff_angle_deg < 5.0) st.params.takeoff_angle_deg = 35.0;
    if (!std::isfinite(st.params.z_scale) || st.params.z_scale <= 0.0) st.params.z_scale = 1.0;

    struct Helper {
        static std::wstring* path_ptr(State* s, int idx) {
            switch (idx) {
            case 0: return &s->params.north_path;
            case 1: return &s->params.south_path;
            case 2: return &s->params.east_path;
            case 3: return &s->params.west_path;
            default: return nullptr;
            }
        }
        static void pull_edits(HWND dlg, State* s) {
            const WORD edt_ids[4] = { IDC_EDT_N, IDC_EDT_S, IDC_EDT_E, IDC_EDT_W };
            for (int i = 0; i < 4; ++i) {
                wchar_t buf[1024]{};
                ::GetDlgItemTextW(dlg, edt_ids[i], buf, 1024);
                *path_ptr(s, i) = buf;
            }
            double v = 0.0;
            if (dlg_detail::parse_double(dlg, IDC_EDT_PXSZ, v) && v > 1e-4 && v <= 1e4) s->params.pixel_size_um = v;
            if (dlg_detail::parse_double(dlg, IDC_EDT_ELEV, v) && v >= 5.0 && v <= 82.0) s->params.takeoff_angle_deg = v;
            if (dlg_detail::parse_double(dlg, IDC_EDT_ZSC, v) && v >= 0.05 && v <= 20.0) s->params.z_scale = v;
        }
        static void refresh_thumbs(State* s) {
            for (int i = 0; i < 4; ++i) {
                const std::wstring& p = *path_ptr(s, i);
                if (p != s->cached_paths[i]) {
                    s->cached_paths[i] = p;
                    s->thumbs[i] = {};
                    if (!p.empty()) {
                        m11::sem::detail::load_grayscale_gdiplus(
                            p, s->thumbs[i].w, s->thumbs[i].h, s->thumbs[i].gray);
                    }
                }
            }
        }
        static void run_recon(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            pull_edits(dlg, s);
            refresh_thumbs(s);
            const bool have_all = !s->params.north_path.empty() && !s->params.south_path.empty() &&
                                  !s->params.east_path.empty() && !s->params.west_path.empty();
            if (have_all) {
                s->result = m11::sem::ReconstructSemQuadBse3D(s->params);
            } else {
                s->result = {};
                s->result.error_msg = en_ui
                    ? L"Specify N / S / E / W quadrant BSE images, or load built-in demo."
                    : L"请指定 N / S / E / W 四张象限 BSE 图像，或点击载入内置样本。";
            }
            wchar_t rbuf[512]{};
            if (s->result.valid) {
                std::swprintf(rbuf, 512,
                              en_ui ? L"Reconstructed: %d × %d px (%.2f ms)\r\n"
                                      L"Sa = %.4f µm | Sq = %.4f µm\r\n"
                                      L"Sz = %.4f µm | Pixel = %.3f µm"
                                    : L"重建完成: %d × %d px (%.2f ms)\r\n"
                                      L"Sa = %.4f µm | Sq = %.4f µm\r\n"
                                      L"Sz = %.4f µm | 像素 = %.3f µm",
                              s->result.nx, s->result.ny, s->result.elapsed_ms,
                              s->result.sa_um, s->result.sq_um,
                              s->result.sz_um, s->params.pixel_size_um);
            } else {
                std::swprintf(rbuf, 512, L"%s", s->result.error_msg.c_str());
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_SEM3D_STAT, rbuf);
            ::EnableWindow(::GetDlgItem(dlg, IDOK), s->result.valid ? TRUE : FALSE);
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            s->syncing = true;
            ::SetDlgItemTextW(dlg, IDC_EDT_N, s->params.north_path.c_str());
            ::SetDlgItemTextW(dlg, IDC_EDT_S, s->params.south_path.c_str());
            ::SetDlgItemTextW(dlg, IDC_EDT_E, s->params.east_path.c_str());
            ::SetDlgItemTextW(dlg, IDC_EDT_W, s->params.west_path.c_str());
            dlg_detail::set_dlg_num(dlg, IDC_EDT_PXSZ, s->params.pixel_size_um, 3);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ELEV, s->params.takeoff_angle_deg, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ZSC, s->params.z_scale, 2);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_sem_3d_preview_to_dib(dib, s->thumbs, s->result, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_SEM3D_CANVAS);
            Helper::run_recon(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (id == IDC_BTN_N || id == IDC_BTN_S || id == IDC_BTN_E || id == IDC_BTN_W) {
                const bool en_ui = m11::i18n::IsEnglish();
                const int qi = (id == IDC_BTN_N) ? 0 : (id == IDC_BTN_S ? 1 : (id == IDC_BTN_E ? 2 : 3));
                const WORD edt_ids[4] = { IDC_EDT_N, IDC_EDT_S, IDC_EDT_E, IDC_EDT_W };
                CFileDialog fdlg(
                    TRUE, L"png", nullptr,
                    OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    en_ui ? L"Image Files (*.png;*.bmp;*.jpg;*.tif)|*.png;*.bmp;*.jpg;*.jpeg;*.tif;*.tiff|All Files (*.*)|*.*||"
                          : L"图像文件 (*.png;*.bmp;*.jpg;*.tif)|*.png;*.bmp;*.jpg;*.jpeg;*.tif;*.tiff|所有文件 (*.*)|*.*||",
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    const std::wstring p(fdlg.GetPathName());
                    *Helper::path_ptr(s, qi) = p;
                    ::SetDlgItemTextW(dlg, edt_ids[qi], p.c_str());
                    Helper::run_recon(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_LOAD_DEMO) {
                const bool en_ui = m11::i18n::IsEnglish();
                const wchar_t* rels[4] = {
                    L"samples\\sem_quad_demo\\BSE_North.png",
                    L"samples\\sem_quad_demo\\BSE_South.png",
                    L"samples\\sem_quad_demo\\BSE_East.png",
                    L"samples\\sem_quad_demo\\BSE_West.png"
                };
                std::wstring resolved[4];
                bool ok = true;
                for (int i = 0; i < 4; ++i) {
                    resolved[i] = dlg_detail::resolve_sample_rel_path(rels[i]);
                    if (resolved[i].empty()) ok = false;
                }
                if (!ok) {
                    ::MessageBoxW(dlg,
                                 en_ui ? L"samples\\sem_quad_demo\\BSE_{North,South,East,West}.png not found."
                                       : L"未找到 samples\\sem_quad_demo\\BSE_{North,South,East,West}.png 样本文件。",
                                 en_ui ? L"Load 4-Quad BSE Demo" : L"载入四象限 BSE 样本", MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                s->syncing = true;
                ::SetDlgItemTextW(dlg, IDC_EDT_N, resolved[0].c_str());
                ::SetDlgItemTextW(dlg, IDC_EDT_S, resolved[1].c_str());
                ::SetDlgItemTextW(dlg, IDC_EDT_E, resolved[2].c_str());
                ::SetDlgItemTextW(dlg, IDC_EDT_W, resolved[3].c_str());
                s->syncing = false;
                Helper::run_recon(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_PREVIEW ||
                (code == EN_KILLFOCUS && !s->syncing &&
                 (id == IDC_EDT_PXSZ || id == IDC_EDT_ELEV || id == IDC_EDT_ZSC ||
                  id == IDC_EDT_N || id == IDC_EDT_S || id == IDC_EDT_E || id == IDC_EDT_W))) {
                Helper::run_recon(dlg, s);
                return TRUE;
            }
            if (id == IDOK) {
                const bool en_ui = m11::i18n::IsEnglish();
                Helper::run_recon(dlg, s);
                if (!s->result.valid) {
                    ::MessageBoxW(dlg,
                                 en_ui ? L"Provide 4 valid same-size quadrant BSE images and preview reconstruction first."
                                       : L"请先提供 4 张有效的同尺寸四象限 BSE 图像并成功预览重建。",
                                 en_ui ? L"3D Reconstruction Incomplete" : L"三维重建未完成", MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"SEM 四象限背散射光度立体 3D 重建 (MountainsSEM\x00AE)", 592, 336);
    db.add_groupbox(IDC_GRP_SEM3D, 8, 8, 166, 224, L"四象限 BSE 输入与光度参数");

    db.add_label(IDC_LBL_N, 16, 24, 24, 12, L"北 N:");
    db.add_edit(IDC_EDT_N, 42, 22, 92, 14);
    db.add_button(IDC_BTN_N, 136, 22, 30, 14, L"浏览");

    db.add_label(IDC_LBL_S, 16, 42, 24, 12, L"南 S:");
    db.add_edit(IDC_EDT_S, 42, 40, 92, 14);
    db.add_button(IDC_BTN_S, 136, 40, 30, 14, L"浏览");

    db.add_label(IDC_LBL_E, 16, 60, 24, 12, L"东 E:");
    db.add_edit(IDC_EDT_E, 42, 58, 92, 14);
    db.add_button(IDC_BTN_E, 136, 58, 30, 14, L"浏览");

    db.add_label(IDC_LBL_W, 16, 78, 24, 12, L"西 W:");
    db.add_edit(IDC_EDT_W, 42, 76, 92, 14);
    db.add_button(IDC_BTN_W, 136, 76, 30, 14, L"浏览");

    db.add_button(IDC_BTN_LOAD_DEMO, 16, 98, 150, 18, L"载入内置四象限 BSE 样本");

    db.add_label(IDC_LBL_PXSZ, 16, 124, 78, 12, L"像素尺寸 (µm/px):");
    db.add_edit(IDC_EDT_PXSZ, 98, 122, 68, 15);

    db.add_label(IDC_LBL_ELEV, 16, 144, 78, 12, L"探测仰角 (°):");
    db.add_edit(IDC_EDT_ELEV, 98, 142, 68, 15);

    db.add_label(IDC_LBL_ZSC, 16, 164, 78, 12, L"Z 缩放系数:");
    db.add_edit(IDC_EDT_ZSC, 98, 162, 68, 15);

    db.add_button(IDC_BTN_PREVIEW, 16, 188, 150, 18, L"刷新重建预览");

    db.add_multiline_readonly_edit(IDC_EDT_SEM3D_STAT, 8, 238, 166, 60);
    db.add_button(IDOK, 8, 306, 108, 20, L"执行三维重建并载入", true, true);
    db.add_button(IDCANCEL, 122, 306, 52, 20, L"取消");

    db.add_static_notify(IDC_SEM3D_CANVAS, 180, 8, 404, 320);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted && st.result.valid) {
        ioParams = st.params;
        outReconGrid = mt::StudiableGrid{};
        outReconGrid.nx = st.result.nx;
        outReconGrid.ny = st.result.ny;
        outReconGrid.dx_um = st.result.dx_um;
        outReconGrid.dy_um = st.result.dy_um;
        outReconGrid.z_um = st.result.z_um;
        outReconGrid.name = L"SEM_Quad_3D_Reconstruction";
        outReconGrid.filepath = st.params.north_path;
        outReconGrid.type_label = L"SEM Quad 3D Surface";
        outReconGrid.studiable_type = 2;
        outReconGrid.load_ms = st.result.elapsed_ms;
        return true;
    }
    return false;
}

inline bool ShowSemColorizeDlg(
    CWnd* pParent,
    const mt::StudiableGrid& grid,
    m11::sem::SemColorizeConfig& ioCfg
) {
    enum : WORD {
        IDC_GRP_SEMCOL   = 2491,
        IDC_LBL_PHASES   = 2492,
        IDC_CMB_PHASES   = 2493,
        IDC_BTN_PAL0     = 2494,
        IDC_BTN_PAL1     = 2495,
        IDC_BTN_PAL2     = 2496,
        IDC_BTN_COL0     = 2497,
        IDC_BTN_COL1     = 2498,
        IDC_BTN_COL2     = 2499,
        IDC_BTN_COL3     = 2500,
        IDC_BTN_COL4     = 2501,
        IDC_LBL_PHNAME0  = 2502,
        IDC_LBL_PHNAME1  = 2503,
        IDC_LBL_PHNAME2  = 2504,
        IDC_LBL_PHNAME3  = 2505,
        IDC_LBL_PHNAME4  = 2506,
        IDC_LBL_SAT      = 2507,
        IDC_EDT_SAT      = 2508,
        IDC_LBL_SPLIT    = 2509,
        IDC_EDT_SPLIT    = 2510,
        IDC_EDT_COL_STAT = 2511,
        IDC_SEMCOL_CANVAS = 2512
    };

    struct State {
        const mt::StudiableGrid* grid = nullptr;
        m11::sem::SemColorizeConfig cfg{};
        m11::sem::SemColorizeResult res{};
        COLORREF cust_colors[16]{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.grid = &grid;
    st.cfg = ioCfg;
    st.cfg.num_phases = std::clamp(st.cfg.num_phases, 2, 5);
    st.cfg.saturation = std::clamp(st.cfg.saturation, 0.0, 1.0);
    st.cfg.split_curtain = std::clamp(st.cfg.split_curtain, 0.0, 1.0);

    struct Helper {
        static void sync_phase_rows(HWND dlg, const State* s) {
            for (int i = 0; i < 5; ++i) {
                const bool act = (i < s->cfg.num_phases);
                HWND hSw = ::GetDlgItem(dlg, IDC_BTN_COL0 + i);
                HWND hLb = ::GetDlgItem(dlg, IDC_LBL_PHNAME0 + i);
                ::EnableWindow(hSw, act ? TRUE : FALSE);
                ::EnableWindow(hLb, act ? TRUE : FALSE);
                ::SetDlgItemTextW(dlg, IDC_LBL_PHNAME0 + i, s->cfg.phase_names[i].c_str());
                if (hSw) ::InvalidateRect(hSw, nullptr, FALSE);
            }
        }
        static void recompute(HWND dlg, State* s) {
            const bool en_ui = m11::i18n::IsEnglish();
            if (!s || !s->grid || s->grid->empty()) {
                s->res = {};
            } else {
                s->res = m11::sem::ComputeSemColorization(
                    nullptr, s->grid->z_um.data(), s->grid->nx, s->grid->ny, s->cfg);
            }
            wchar_t rbuf[512]{};
            if (!s->res.valid) {
                std::swprintf(rbuf, 512, en_ui ? L"No valid surface data for SEM colorization." : L"无有效表面数据可供 SEM 相分割着色。");
            } else {
                std::wstring msg = en_ui ? L"Luminance Corr R = " : L"亮度相关度 R = ";
                wchar_t num[48]{};
                std::swprintf(num, 48, L"%.4f", s->res.luminance_corr);
                msg += num;
                for (int i = 0; i < s->res.num_phases; ++i) {
                    std::swprintf(num, 48, en_ui ? L"\r\nPhase %d: %.1f%% (%.3f µm)" : L"\r\n相%d: %.1f%% (%.3f µm)",
                                  i + 1, s->res.phase_area_pct[i], s->res.phase_mean_z_um[i]);
                    msg += num;
                }
                ::wcsncpy_s(rbuf, 512, msg.c_str(), _TRUNCATE);
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_COL_STAT, rbuf);
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            const bool en_ui = m11::i18n::IsEnglish();
            HWND hPh = ::GetDlgItem(dlg, IDC_CMB_PHASES);
            for (int k = 2; k <= 5; ++k) {
                wchar_t lb[16]{};
                std::swprintf(lb, 16, en_ui ? L"%d Phases" : L"%d 相", k);
                ::SendMessageW(hPh, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(lb));
            }
            ::SendMessageW(hPh, CB_SETCURSEL, std::clamp(s->cfg.num_phases - 2, 0, 3), 0);

            s->syncing = true;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SAT, s->cfg.saturation * 100.0, 0);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SPLIT, s->cfg.split_curtain * 100.0, 0);
            s->syncing = false;
            Helper::sync_phase_rows(dlg, s);

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_sem_colorize_preview_to_dib(dib, *s->grid, s->cfg, s->res, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_SEMCOL_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_DRAWITEM: {
            const auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
            if (s && dis && dis->CtlID >= IDC_BTN_COL0 && dis->CtlID <= IDC_BTN_COL4) {
                const int idx = static_cast<int>(dis->CtlID - IDC_BTN_COL0);
                const bool enabled = (idx < s->cfg.num_phases);
                const COLORREF col = enabled ? s->cfg.phase_colors[idx] : RGB(215, 220, 226);
                HBRUSH br = ::CreateSolidBrush(col);
                ::FillRect(dis->hDC, &dis->rcItem, br);
                ::DeleteObject(br);
                ::FrameRect(dis->hDC, &dis->rcItem,
                            static_cast<HBRUSH>(::GetStockObject(enabled ? BLACK_BRUSH : GRAY_BRUSH)));
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (code == CBN_SELCHANGE && id == IDC_CMB_PHASES) {
                const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PHASES, CB_GETCURSEL, 0, 0));
                s->cfg.num_phases = std::clamp(sel + 2, 2, 5);
                Helper::sync_phase_rows(dlg, s);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_PAL0 || id == IDC_BTN_PAL1 || id == IDC_BTN_PAL2) {
                s->cfg.apply_preset(id == IDC_BTN_PAL0 ? 0 : (id == IDC_BTN_PAL1 ? 1 : 2));
                Helper::sync_phase_rows(dlg, s);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id >= IDC_BTN_COL0 && id <= IDC_BTN_COL4) {
                const int idx = static_cast<int>(id - IDC_BTN_COL0);
                if (idx < s->cfg.num_phases) {
                    CColorDialog cdlg(s->cfg.phase_colors[idx], CC_FULLOPEN | CC_RGBINIT, CWnd::FromHandle(dlg));
                    if (cdlg.DoModal() == IDOK) {
                        s->cfg.phase_colors[idx] = cdlg.GetColor();
                        ::InvalidateRect(::GetDlgItem(dlg, id), nullptr, FALSE);
                        Helper::recompute(dlg, s);
                    }
                }
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing && (id == IDC_EDT_SAT || id == IDC_EDT_SPLIT)) {
                double vsat = s->cfg.saturation * 100.0;
                double vspl = s->cfg.split_curtain * 100.0;
                if (dlg_detail::parse_double(dlg, IDC_EDT_SAT, vsat) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_SPLIT, vspl)) {
                    s->cfg.saturation = std::clamp(vsat / 100.0, 0.0, 1.0);
                    s->cfg.split_curtain = std::clamp(vspl / 100.0, 0.0, 1.0);
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDOK) {
                double vsat = s->cfg.saturation * 100.0, vspl = s->cfg.split_curtain * 100.0;
                if (dlg_detail::parse_double(dlg, IDC_EDT_SAT, vsat)) s->cfg.saturation = std::clamp(vsat / 100.0, 0.0, 1.0);
                if (dlg_detail::parse_double(dlg, IDC_EDT_SPLIT, vspl)) s->cfg.split_curtain = std::clamp(vspl / 100.0, 0.0, 1.0);
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"MountainsSEM\x00AE 显微图像多相伪彩着色配置", 576, 336);
    db.add_groupbox(IDC_GRP_SEMCOL, 8, 8, 160, 218, L"相分割与色彩映射");

    db.add_label(IDC_LBL_PHASES, 16, 26, 62, 12, L"相数量 (2..5):");
    db.add_combo(IDC_CMB_PHASES, 82, 24, 78, 80);

    db.add_button(IDC_BTN_PAL0, 16, 46, 46, 17, L"金属相");
    db.add_button(IDC_BTN_PAL1, 65, 46, 46, 17, L"生物相");
    db.add_button(IDC_BTN_PAL2, 114, 46, 46, 17, L"半导体");

    for (int i = 0; i < 5; ++i) {
        const short ry = static_cast<short>(70 + i * 19);
        db.add_ownerdraw_static(static_cast<WORD>(IDC_BTN_COL0 + i), 16, ry, 24, 14, true);
        db.add_label(static_cast<WORD>(IDC_LBL_PHNAME0 + i), 46, static_cast<short>(ry + 1), 114, 13, L"");
    }

    db.add_label(IDC_LBL_SAT, 16, 172, 74, 12, L"色彩饱和度 (%):");
    db.add_edit(IDC_EDT_SAT, 94, 170, 66, 15);

    db.add_label(IDC_LBL_SPLIT, 16, 194, 74, 12, L"分屏对比帘幕 (%):");
    db.add_edit(IDC_EDT_SPLIT, 94, 192, 66, 15);

    db.add_multiline_readonly_edit(IDC_EDT_COL_STAT, 8, 232, 160, 68);
    db.add_button(IDOK, 8, 308, 76, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 90, 308, 78, 18, L"取消");

    db.add_static_notify(IDC_SEMCOL_CANVAS, 174, 8, 394, 320);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioCfg = st.cfg;
        return true;
    }
    return false;
}

// ============================================================================
// Stage 21 BUG-06: Live-Preview Outliers Removal Dialog ("去除离群点与 NMP 修复")
// ============================================================================
namespace dlg_detail {

inline void draw_outliers_preview_to_dib(
    DibSurface& dib,
    const mt::StudiableGrid& orig,
    const mt::StudiableGrid& cleaned,
    double orig_sz,
    double clean_sz,
    int removed_pts,
    int cw, int ch,
    HFONT hfont, double dpi_scale
) {
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(8.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int banner_h = static_cast<int>(std::lround(44.0 * sc));
    const int tile_h = (std::max)(80, ch - pad * 2 - gap - banner_h);
    const int tile_w = (std::max)(80, (cw - pad * 2 - gap) / 2);

    const bool en_ui = m11::i18n::IsEnglish();
    wchar_t cap_orig[96]{};
    wchar_t cap_clean[96]{};
    std::swprintf(cap_orig, 96, en_ui ? L"Original (Sz = %.3f µm)" : L"原始表面 (Sz = %.3f µm)", orig_sz);
    std::swprintf(cap_clean, 96, en_ui ? L"Cleaned (Sz = %.3f µm)" : L"净化后表面 (Sz = %.3f µm)", clean_sz);

    draw_grid_tile_to_dib(dib, orig, pad, pad, tile_w, tile_h, cap_orig, L"µm",
                          hfont, dpi_scale, 0, nullptr, false, 0.0, 0.0);
    draw_grid_tile_to_dib(dib, cleaned, pad + tile_w + gap, pad, tile_w, tile_h, cap_clean, L"µm",
                          hfont, dpi_scale, 0, nullptr, false, 0.0, 0.0);

    const int by = pad + tile_h + gap;
    dib.fill_rect(pad, by, cw - pad * 2, banner_h, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(pad, by, cw - pad * 2, banner_h, DibSurface::rgb(203, 213, 225));

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.4f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 10.2f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_green(Gdiplus::Color(255, 5, 150, 105));
    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);

    wchar_t info[160]{};
    std::swprintf(info, 160,
                  en_ui ? L"Live Denoise: Orig Sz = %.4f µm  ->  Clean Sz = %.4f µm   |   Outliers Removed = %d pts"
                        : L"实时去噪统计: 原始 Sz = %.4f µm  ->  净化后 Sz = %.4f µm   |   剔除离群点数 = %d 点",
                  orig_sz, clean_sz, removed_pts);
    gr.DrawString(info, -1, &f_hdr,
                  Gdiplus::PointF(static_cast<float>(pad + 10 * sc), static_cast<float>(by + 6 * sc)),
                  &sf_l, &br_dark);
    gr.DrawString(en_ui
                      ? L"Note: Left map uses independent Z scale; right map restores real surface contrast after spike removal."
                      : L"提示: 左图为独立标尺（受尖峰压缩主表面对比度），右图为剔除局部尖峰与陡峭毛刺后的真实表面分布。",
                  -1, &f_sm,
                  Gdiplus::PointF(static_cast<float>(pad + 10 * sc), static_cast<float>(by + 24 * sc)),
                  &sf_l, &br_green);
}

inline void draw_afm_force_curve_preview_to_dib(
    DibSurface& dib,
    const m11::spip::ForceCurveData& data,
    const m11::spip::ForceCurveResult& res,
    const m11::spip::ForceCurveConfig& cfg,
    int cw, int ch,
    HFONT, double dpi_scale
) {
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int top_h = (std::max)(110, static_cast<int>(std::lround((ch - pad * 2 - gap) * 0.49)));
    const int bot_y = pad + top_h + gap;
    const int bot_h = (std::max)(100, ch - bot_y - pad);
    const int bot_lw = (std::max)(150, static_cast<int>(std::lround((cw - pad * 2 - gap) * 0.57)));
    const int bot_rx = pad + bot_lw + gap;
    const int bot_rw = (std::max)(110, cw - bot_rx - pad);

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 9.8f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font f_val(&ff, 10.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_muted(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::Pen border_pen(Gdiplus::Color(255, 203, 213, 225), 1.0f);

    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    const bool en_ui = m11::i18n::IsEnglish();
    // 1. Top Panel: F-Z Approach (Blue) & Retract (Crimson)
    const Gdiplus::RectF rtop(static_cast<float>(pad), static_cast<float>(pad),
                              static_cast<float>(cw - pad * 2), static_cast<float>(top_h));
    gr.FillRectangle(&br_card, rtop);
    gr.DrawRectangle(&border_pen, rtop);
    gr.DrawString(en_ui ? L"AFM Force-Distance Curve (Blue: Approach / Red: Retract)"
                        : L"AFM 探针力-距离曲线 (蓝: 进针 Approach / 红: 退针 Retract)",
                  -1, &f_hdr,
                  Gdiplus::PointF(rtop.X + 8.0f * sc, rtop.Y + 5.0f * sc), &sf_l, &br_dark);

    if (res.valid && res.app_z_nm.size() >= 2 && res.app_f_corr_nn.size() == res.app_z_nm.size()) {
        const float px0 = rtop.X + 58.0f * sc;
        const float py0 = rtop.Y + 26.0f * sc;
        const float pw = (std::max)(40.0f, rtop.Width - 70.0f * sc);
        const float ph = (std::max)(36.0f, rtop.Height - 44.0f * sc);

        double zmin = 1e30, zmax = -1e30, fmin = 1e30, fmax = -1e30;
        auto scan_vf = [&](const std::vector<double>& zv, const std::vector<double>& fv) {
            for (size_t i = 0; i < zv.size() && i < fv.size(); ++i) {
                if (std::isfinite(zv[i]) && std::isfinite(fv[i])) {
                    if (zv[i] < zmin) zmin = zv[i];
                    if (zv[i] > zmax) zmax = zv[i];
                    if (fv[i] < fmin) fmin = fv[i];
                    if (fv[i] > fmax) fmax = fv[i];
                }
            }
        };
        scan_vf(res.app_z_nm, res.app_f_corr_nn);
        scan_vf(res.ret_z_nm, res.ret_f_corr_nn);
        if (!std::isfinite(zmin) || zmax - zmin < 1e-6) { zmin = 0.0; zmax = 100.0; }
        if (!std::isfinite(fmin) || fmax - fmin < 1e-6) { fmin = -10.0; fmax = 50.0; }
        const double fpad = 0.08 * (fmax - fmin);
        fmin -= fpad;
        fmax += fpad;

        auto mx = [&](double z) -> float { return px0 + static_cast<float>((z - zmin) / (zmax - zmin)) * pw; };
        auto my = [&](double f) -> float { return py0 + ph - static_cast<float>((f - fmin) / (fmax - fmin)) * ph; };

        // Zero-force baseline dashed line
        if (0.0 >= fmin && 0.0 <= fmax) {
            const float y0 = my(0.0);
            Gdiplus::Pen zero_pen(Gdiplus::Color(160, 100, 116, 139), 1.0f);
            zero_pen.SetDashStyle(Gdiplus::DashStyleDash);
            gr.DrawLine(&zero_pen, px0, y0, px0 + pw, y0);
        }

        auto draw_curve = [&](const std::vector<double>& zv, const std::vector<double>& fv,
                              Gdiplus::Color col, float width) {
            std::vector<Gdiplus::PointF> pts;
            pts.reserve(zv.size());
            for (size_t i = 0; i < zv.size() && i < fv.size(); ++i) {
                if (std::isfinite(zv[i]) && std::isfinite(fv[i])) {
                    pts.emplace_back(std::clamp(mx(zv[i]), px0, px0 + pw),
                                     std::clamp(my(fv[i]), py0, py0 + ph));
                }
            }
            if (pts.size() >= 2) {
                Gdiplus::Pen p(col, width);
                gr.DrawLines(&p, pts.data(), static_cast<int>(pts.size()));
            }
        };
        draw_curve(res.ret_z_nm, res.ret_f_corr_nn, Gdiplus::Color(255, 225, 29, 72), 1.8f * sc);
        draw_curve(res.app_z_nm, res.app_f_corr_nn, Gdiplus::Color(255, 37, 99, 235), 1.9f * sc);

        Gdiplus::Pen ax_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&ax_pen, px0, py0, pw, ph);

        wchar_t tbuf[64]{};
        std::swprintf(tbuf, 64, L"%.1f nN", fmax);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::RectF(rtop.X + 2.0f, py0 - 6.0f * sc, 54.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(tbuf, 64, L"%.1f nN", fmin);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::RectF(rtop.X + 2.0f, py0 + ph - 8.0f * sc, 54.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(tbuf, 64, L"Z: %.1f .. %.1f nm  |  %s", zmin, zmax,
                      data.source_label.empty() ? L"Force Curve" : data.source_label.c_str());
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(px0, py0 + ph + 2.0f * sc), &sf_l, &br_muted);
    } else {
        gr.DrawString(en_ui ? L"No valid force-distance curve data" : L"无有效力-距离曲线数据", -1, &f_sm,
                      Gdiplus::PointF(rtop.X + 16.0f * sc, rtop.Y + rtop.Height * 0.45f), &sf_l, &br_muted);
    }

    // 2. Bottom-left: Force vs Indentation (F vs delta) + Green Fit Curve
    const Gdiplus::RectF rbotl(static_cast<float>(pad), static_cast<float>(bot_y),
                               static_cast<float>(bot_lw), static_cast<float>(bot_h));
    gr.FillRectangle(&br_card, rbotl);
    gr.DrawRectangle(&border_pen, rbotl);
    gr.DrawString(en_ui ? L"Force vs Indentation F-\x03B4 (Blue: Data / Green: Model Fit)"
                        : L"压痕载荷曲线 F-\x03B4 (蓝点: 实测 / 绿线: 模型拟合)",
                  -1, &f_hdr,
                  Gdiplus::PointF(rbotl.X + 8.0f * sc, rbotl.Y + 5.0f * sc), &sf_l, &br_dark);

    if (res.valid && res.indent_nm.size() >= 2 && res.indent_f_nn.size() == res.indent_nm.size()) {
        const float px0 = rbotl.X + 56.0f * sc;
        const float py0 = rbotl.Y + 26.0f * sc;
        const float pw = (std::max)(40.0f, rbotl.Width - 66.0f * sc);
        const float ph = (std::max)(36.0f, rbotl.Height - 44.0f * sc);

        double dmax = 1.0, fmin = 0.0, fmax = 1.0;
        for (size_t i = 0; i < res.indent_nm.size(); ++i) {
            if (std::isfinite(res.indent_nm[i])) dmax = (std::max)(dmax, res.indent_nm[i]);
            if (std::isfinite(res.indent_f_nn[i])) {
                if (res.indent_f_nn[i] < fmin) fmin = res.indent_f_nn[i];
                if (res.indent_f_nn[i] > fmax) fmax = res.indent_f_nn[i];
            }
            if (i < res.fit_f_nn.size() && std::isfinite(res.fit_f_nn[i])) {
                if (res.fit_f_nn[i] < fmin) fmin = res.fit_f_nn[i];
                if (res.fit_f_nn[i] > fmax) fmax = res.fit_f_nn[i];
            }
        }
        if (fmax - fmin < 1e-6) fmax = fmin + 1.0;
        const double fpad = 0.08 * (fmax - fmin);
        fmin -= fpad;
        fmax += fpad;

        auto mx = [&](double d) -> float { return px0 + static_cast<float>(std::clamp(d / dmax, 0.0, 1.0)) * pw; };
        auto my = [&](double f) -> float { return py0 + ph - static_cast<float>(std::clamp((f - fmin) / (fmax - fmin), 0.0, 1.0)) * ph; };

        // Fit interval highlight band
        const double flo_band = (cfg.fit_min_pct / 100.0) * res.max_force_nn;
        const double fhi_band = (cfg.fit_max_pct / 100.0) * res.max_force_nn;
        const float y_hi = my(fhi_band);
        const float y_lo = my(flo_band);
        if (y_lo > y_hi) {
            Gdiplus::SolidBrush band_br(Gdiplus::Color(24, 16, 185, 129));
            gr.FillRectangle(&band_br, px0, y_hi, pw, y_lo - y_hi);
        }

        std::vector<Gdiplus::PointF> pts_m, pts_fit;
        pts_m.reserve(res.indent_nm.size());
        pts_fit.reserve(res.fit_f_nn.size());
        for (size_t i = 0; i < res.indent_nm.size(); ++i) {
            pts_m.emplace_back(mx(res.indent_nm[i]), my(res.indent_f_nn[i]));
            if (i < res.fit_f_nn.size() && std::isfinite(res.fit_f_nn[i])) {
                pts_fit.emplace_back(mx(res.indent_nm[i]), my(res.fit_f_nn[i]));
            }
        }
        if (pts_m.size() >= 2) {
            Gdiplus::Pen pm(Gdiplus::Color(220, 37, 99, 235), 2.0f * sc);
            gr.DrawLines(&pm, pts_m.data(), static_cast<int>(pts_m.size()));
        }
        if (pts_fit.size() >= 2) {
            Gdiplus::Pen pf(Gdiplus::Color(255, 16, 185, 129), 2.0f * sc);
            pf.SetDashStyle(Gdiplus::DashStyleDash);
            gr.DrawLines(&pf, pts_fit.data(), static_cast<int>(pts_fit.size()));
        }
        Gdiplus::Pen ax_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&ax_pen, px0, py0, pw, ph);

        wchar_t tbuf[64]{};
        std::swprintf(tbuf, 64, L"%.1f nN", fmax);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::RectF(rbotl.X + 2.0f, py0 - 6.0f * sc, 52.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(tbuf, 64,
                      en_ui ? L"0 .. %.2f nm (Fit: %.0f%%-%.0f%%)" : L"0 .. %.2f nm (拟合: %.0f%%-%.0f%%)",
                      dmax, cfg.fit_min_pct, cfg.fit_max_pct);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(px0, py0 + ph + 2.0f * sc), &sf_l, &br_muted);
    }

    // 3. Bottom-right: Mechanics Metrics Table
    const Gdiplus::RectF rbotr(static_cast<float>(bot_rx), static_cast<float>(bot_y),
                               static_cast<float>(bot_rw), static_cast<float>(bot_h));
    gr.FillRectangle(&br_card, rbotr);
    gr.DrawRectangle(&border_pen, rbotr);
    gr.DrawString(en_ui ? L"Nanomechanics Summary" : L"纳米力学定量结果", -1, &f_hdr,
                  Gdiplus::PointF(rbotr.X + 8.0f * sc, rbotr.Y + 5.0f * sc), &sf_l, &br_dark);

    if (res.valid) {
        const wchar_t* mod_lbl = (res.model_type == 0)
            ? (en_ui ? L"Hertz Sphere" : L"Hertz 球形")
            : (res.model_type == 2 ? (en_ui ? L"Sneddon Cone" : L"Sneddon 圆锥")
                                   : (en_ui ? L"DMT Adhesion" : L"DMT 粘附"));
        auto fmt = [](const wchar_t* spec, double a, double b = 0.0) {
            wchar_t bfr[64]{}; std::swprintf(bfr, 64, spec, a, b); return std::wstring(bfr);
        };
        wchar_t mhdr[64]{};
        std::swprintf(mhdr, 64, L"%s (#%d/%d)", mod_lbl, res.active_curve_idx + 1, res.curve_count);
        struct Row { std::wstring k; std::wstring v; };
        const Row rows[] = {
            { en_ui ? L"Model / Curve" : L"力学模型 / 曲线", std::wstring(mhdr) },
            { en_ui ? L"Modulus E" : L"弹性模量 E", fmt(L"%.2f MPa", res.youngs_modulus_mpa) },
            { en_ui ? L"Adhesion F_adh" : L"粘附力 F_adh", fmt(L"%.3f nN", res.adhesion_force_nn) },
            { en_ui ? L"Snap-in Force" : L"突跳力 Snap-in", fmt(L"%.3f nN", res.snap_in_nn) },
            { en_ui ? L"Stiffness S" : L"接触刚度 S", fmt(L"%.3f N/m", res.stiffness_n_per_m) },
            { en_ui ? L"Dissipation W" : L"能量耗散 W_diss", fmt(L"%.2f aJ", res.dissipation_aj) },
            { en_ui ? L"Fit R\x00B2" : L"决定系数 R²", fmt(L"%.5f", res.r_squared) },
            { en_ui ? L"Max Indent \x03B4" : L"最大压深 \x03B4_max", fmt(L"%.2f nm (z0=%.1f)", res.max_indent_nm, res.contact_z0_nm) }
        };
        const float y0 = rbotr.Y + 25.0f * sc;
        const float rh = (std::max)(15.0f * sc, (rbotr.Height - 30.0f * sc) / 8.0f);
        const float lw = rbotr.Width * 0.45f;
        const float vw = rbotr.Width - lw - 16.0f * sc;
        for (int i = 0; i < 8; ++i) {
            const float y = y0 + i * rh;
            if (i % 2 == 1) {
                Gdiplus::SolidBrush alt(Gdiplus::Color(255, 248, 250, 252));
                gr.FillRectangle(&alt, rbotr.X + 4.0f * sc, y - 1.0f, rbotr.Width - 8.0f * sc, rh);
            }
            gr.DrawString(rows[i].k.c_str(), -1, &f_sm, Gdiplus::RectF(rbotr.X + 8.0f * sc, y, lw, rh), &sf_l, &br_muted);
            gr.DrawString(i == 0 ? mhdr : rows[i].v.c_str(), -1, &f_val,
                          Gdiplus::RectF(rbotr.X + 8.0f * sc + lw, y, vw, rh), &sf_r, &br_dark);
        }
    }
}

inline void draw_fiber_analysis_preview_to_dib(
    DibSurface& dib,
    const m11::spip::FiberAnalysisResult& res,
    int cw, int ch,
    HFONT, double dpi_scale
) {
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int left_w = (std::max)(160, static_cast<int>(std::lround((cw - pad * 2 - gap) * 0.54)));
    const int right_x = pad + left_w + gap;
    const int right_w = (std::max)(120, cw - right_x - pad);
    const int top_rh = (std::max)(95, static_cast<int>(std::lround((ch - pad * 2 - gap) * 0.45)));
    const int bot_ry = pad + top_rh + gap;
    const int bot_rh = (std::max)(105, ch - bot_ry - pad);

    // 1. Left panel: Background grayscale + diameter-LUT skeleton + junctions
    dib.fill_rect(pad, pad, left_w, ch - pad * 2, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(pad, pad, left_w, ch - pad * 2, DibSurface::rgb(203, 213, 225));

    const int cbar_w = static_cast<int>(std::lround(12.0 * sc));
    const int cbar_lbl = static_cast<int>(std::lround(46.0 * sc));
    const int map_l = pad + static_cast<int>(std::lround(8.0 * sc));
    const int map_t = pad + static_cast<int>(std::lround(26.0 * sc));
    const int map_r = pad + left_w - cbar_w - cbar_lbl - static_cast<int>(std::lround(14.0 * sc));
    const int map_b = ch - pad - static_cast<int>(std::lround(26.0 * sc));
    const int avail_w = (std::max)(32, map_r - map_l);
    const int avail_h = (std::max)(32, map_b - map_t);

    int img_x = map_l, img_y = map_t, img_w = avail_w, img_h = avail_h;
    double d_lo = 0.0, d_hi = 1.0;

    std::uint32_t lut[256]{};
    for (int i = 0; i < 256; ++i) {
        std::uint8_t r = 0, gg = 0, b = 0;
        m11::colormap_rgb(static_cast<double>(i) / 255.0, 0, false, r, gg, b);
        lut[i] = DibSurface::rgb(r, gg, b);
    }

    if (res.valid && res.nx >= 4 && res.ny >= 4 &&
        res.bg_gray_norm.size() == static_cast<size_t>(res.nx) * res.ny) {
        const double sxy = (std::min)(static_cast<double>(avail_w) / res.nx, static_cast<double>(avail_h) / res.ny);
        img_w = (std::max)(24, static_cast<int>(std::lround(res.nx * sxy)));
        img_h = (std::max)(24, static_cast<int>(std::lround(res.ny * sxy)));
        img_x = map_l + (avail_w - img_w) / 2;
        img_y = map_t + (avail_h - img_h) / 2;

        for (int py = 0; py < img_h; ++py) {
            const int dst_y = img_y + py;
            if (dst_y < 0 || dst_y >= dib.h) continue;
            const int sy = (std::clamp)(static_cast<int>((py + 0.5) * res.ny / static_cast<double>(img_h)), 0, res.ny - 1);
            std::uint32_t* drow = dib.bits + dst_y * dib.w;
            const float* brow = res.bg_gray_norm.data() + static_cast<size_t>(sy) * res.nx;
            const uint8_t* mrow = res.fiber_mask.size() == res.bg_gray_norm.size()
                                      ? (res.fiber_mask.data() + static_cast<size_t>(sy) * res.nx)
                                      : nullptr;
            for (int px = 0; px < img_w; ++px) {
                const int dst_x = img_x + px;
                if (dst_x < 0 || dst_x >= dib.w) continue;
                const int sx = (std::clamp)(static_cast<int>((px + 0.5) * res.nx / static_cast<double>(img_w)), 0, res.nx - 1);
                const float gv = std::clamp(brow[sx], 0.0f, 1.0f);
                const std::uint8_t base_v = static_cast<std::uint8_t>(std::lround(gv * 210.0f));
                if (mrow && mrow[sx]) {
                    // Subtle teal tint over segmented fiber body
                    drow[dst_x] = DibSurface::rgb(
                        static_cast<std::uint8_t>(base_v * 0.72),
                        static_cast<std::uint8_t>((std::min)(255.0, base_v * 0.92 + 24.0)),
                        static_cast<std::uint8_t>((std::min)(255.0, base_v * 0.95 + 30.0)));
                } else {
                    drow[dst_x] = DibSurface::rgb(base_v, base_v, base_v);
                }
            }
        }
        dib.draw_rect_outline(img_x, img_y, img_w, img_h, DibSurface::rgb(71, 85, 105));

        d_lo = (std::max)(0.0, res.min_diam_um);
        d_hi = (res.max_diam_um > d_lo + 1e-6) ? res.max_diam_um : (d_lo + 1.0);
        const int bx = map_r + static_cast<int>(std::lround(6.0 * sc));
        for (int py = 0; py < img_h; ++py) {
            const int ci = (std::clamp)(255 - py * 255 / (std::max)(1, img_h - 1), 0, 255);
            dib.fill_rect(bx, img_y + py, cbar_w, 1, lut[ci]);
        }
        dib.draw_rect_outline(bx, img_y, cbar_w, img_h, DibSurface::rgb(148, 163, 184));
    }

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 9.8f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_muted(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::Pen border_pen(Gdiplus::Color(255, 203, 213, 225), 1.0f);

    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    const bool en_ui = m11::i18n::IsEnglish();
    gr.DrawString(en_ui ? L"Fiber Skeleton (Color = Diameter) & Junctions (Yellow)"
                        : L"纤维中轴骨架 (颜色=局部直径) & 交叉节点 (黄点)",
                  -1, &f_hdr,
                  Gdiplus::PointF(static_cast<float>(pad + 8 * sc), static_cast<float>(pad + 5 * sc)),
                  &sf_l, &br_dark);

    if (res.valid) {
        // Overlay diameter-LUT skeleton points & junction dots
        const double inv_d = 1.0 / (std::max)(1e-9, d_hi - d_lo);
        const float p_r = (std::max)(1.4f, 1.7f * sc);
        Gdiplus::SolidBrush sk_br(Gdiplus::Color(255, 255, 200, 0));
        for (const auto& sp : res.skeleton_pts) {
            const double t = std::clamp((sp.diam_um - d_lo) * inv_d, 0.0, 1.0);
            std::uint8_t r = 0, g = 0, b = 0;
            m11::colormap_rgb(t, 0, false, r, g, b);
            sk_br.SetColor(Gdiplus::Color(245, r, g, b));
            const float fx = static_cast<float>(img_x) + static_cast<float>((sp.x + 0.5) / res.nx) * img_w;
            const float fy = static_cast<float>(img_y) + static_cast<float>((sp.y + 0.5) / res.ny) * img_h;
            gr.FillEllipse(&sk_br, fx - p_r, fy - p_r, p_r * 2.0f, p_r * 2.0f);
        }
        Gdiplus::SolidBrush j_fill(Gdiplus::Color(255, 255, 224, 0));
        Gdiplus::Pen j_ring(Gdiplus::Color(255, 185, 28, 28), 1.2f * sc);
        const float jr = 2.6f * sc;
        const size_t max_j = (std::min<size_t>)(res.junction_pts.size(), 400);
        for (size_t ji = 0; ji < max_j; ++ji) {
            const float fx = static_cast<float>(img_x) + static_cast<float>((res.junction_pts[ji].first + 0.5) / res.nx) * img_w;
            const float fy = static_cast<float>(img_y) + static_cast<float>((res.junction_pts[ji].second + 0.5) / res.ny) * img_h;
            gr.FillEllipse(&j_fill, fx - jr, fy - jr, jr * 2.0f, jr * 2.0f);
            gr.DrawEllipse(&j_ring, fx - jr, fy - jr, jr * 2.0f, jr * 2.0f);
        }

        const int bx = map_r + static_cast<int>(std::lround(6.0 * sc));
        wchar_t dbuf[64]{};
        std::swprintf(dbuf, 64, L"%.2f µm", d_hi);
        gr.DrawString(dbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(bx + cbar_w + 3 * sc), static_cast<float>(img_y - 2)), &sf_l, &br_muted);
        std::swprintf(dbuf, 64, L"%.2f µm", d_lo);
        gr.DrawString(dbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(bx + cbar_w + 3 * sc), static_cast<float>(img_y + img_h - 12 * sc)), &sf_l, &br_muted);

        std::swprintf(dbuf, 64,
                      en_ui ? L"Porosity: %.1f%% | Skeleton: %.2f µm | Junctions: %d"
                            : L"孔隙率: %.1f%% | 总骨架长: %.2f µm | 交叉节点: %d",
                      res.porosity_pct, res.total_length_um, res.junction_count);
        gr.DrawString(dbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(map_l), static_cast<float>(img_y + img_h + 4)), &sf_l, &br_dark);
    } else {
        gr.DrawString(en_ui ? L"No valid fiber network structure" : L"无有效纤维网络结构", -1, &f_sm,
                      Gdiplus::PointF(static_cast<float>(map_l), static_cast<float>(map_t + avail_h * 0.45f)), &sf_l, &br_muted);
    }

    // 2. Top-right: 16-bin Diameter Distribution Histogram + Gaussian Fit
    const Gdiplus::RectF rhist(static_cast<float>(right_x), static_cast<float>(pad),
                               static_cast<float>(right_w), static_cast<float>(top_rh));
    gr.FillRectangle(&br_card, rhist);
    gr.DrawRectangle(&border_pen, rhist);
    gr.DrawString(en_ui ? L"Fiber Diameter Histogram (16-Bin + Gaussian Fit)"
                        : L"纤维直径分布直方图 (16-Bin + 高斯包络)",
                  -1, &f_hdr,
                  Gdiplus::PointF(rhist.X + 8.0f * sc, rhist.Y + 5.0f * sc), &sf_l, &br_dark);

    if (res.valid && res.hist_centers_um.size() >= 2 && res.hist_counts.size() == res.hist_centers_um.size()) {
        const float hx = rhist.X + 32.0f * sc;
        const float hy = rhist.Y + 26.0f * sc;
        const float hw = (std::max)(40.0f, rhist.Width - 44.0f * sc);
        const float hh = (std::max)(32.0f, rhist.Height - 46.0f * sc);

        double cmax = 1.0;
        for (double c : res.hist_counts) cmax = (std::max)(cmax, c);
        for (double c : res.hist_fit) cmax = (std::max)(cmax, c);
        cmax *= 1.12;

        const float bw = (std::max)(3.0f, hw / static_cast<float>(res.hist_counts.size()) - 2.0f);
        Gdiplus::SolidBrush bar_br(Gdiplus::Color(210, 14, 165, 233));
        std::vector<Gdiplus::PointF> fit_pts;
        fit_pts.reserve(res.hist_centers_um.size());
        for (size_t i = 0; i < res.hist_centers_um.size(); ++i) {
            const float cx = hx + (static_cast<float>(i) + 0.5f) * (hw / static_cast<float>(res.hist_centers_um.size()));
            const float bh = static_cast<float>((res.hist_counts[i] / cmax) * hh);
            gr.FillRectangle(&bar_br, cx - 0.5f * bw, hy + hh - bh, bw, bh);
            if (i < res.hist_fit.size()) {
                fit_pts.emplace_back(cx, hy + hh - static_cast<float>((res.hist_fit[i] / cmax) * hh));
            }
        }
        if (fit_pts.size() >= 2) {
            Gdiplus::Pen fpen(Gdiplus::Color(255, 239, 68, 68), 1.8f * sc);
            gr.DrawLines(&fpen, fit_pts.data(), static_cast<int>(fit_pts.size()));
        }
        Gdiplus::Pen ax_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&ax_pen, hx, hy, hw, hh);
        wchar_t hl[64]{};
        std::swprintf(hl, 64, L"Mean D = %.3f ± %.3f µm (Med = %.3f)",
                      res.mean_diam_um, res.std_diam_um, res.median_diam_um);
        gr.DrawString(hl, -1, &f_sm, Gdiplus::PointF(hx, hy + hh + 2.0f * sc), &sf_l, &br_dark);
    }

    // 3. Bottom-right: 180-deg Polar Orientation Rose + Order Parameter S
    const Gdiplus::RectF rrose(static_cast<float>(right_x), static_cast<float>(bot_ry),
                               static_cast<float>(right_w), static_cast<float>(bot_rh));
    gr.FillRectangle(&br_card, rrose);
    gr.DrawRectangle(&border_pen, rrose);
    gr.DrawString(en_ui ? L"180° Fiber Orientation Polar Rose"
                        : L"180° 纤维取向极坐标玫瑰图 (Orientation Rose)",
                  -1, &f_hdr,
                  Gdiplus::PointF(rrose.X + 8.0f * sc, rrose.Y + 5.0f * sc), &sf_l, &br_dark);

    if (res.valid) {
        const float avail_r = (std::min)(rrose.Width - 28.0f * sc, rrose.Height - 52.0f * sc) * 0.46f;
        const float R = (std::max)(24.0f, avail_r);
        const float cx = rrose.X + rrose.Width * 0.50f;
        const float cy = rrose.Y + 26.0f * sc + R;

        Gdiplus::Pen grid_pen(Gdiplus::Color(255, 203, 213, 225), 1.0f);
        gr.DrawEllipse(&grid_pen, cx - R, cy - R, R * 2.0f, R * 2.0f);
        gr.DrawEllipse(&grid_pen, cx - R * 0.5f, cy - R * 0.5f, R, R);
        gr.DrawLine(&grid_pen, cx - R, cy, cx + R, cy);
        gr.DrawLine(&grid_pen, cx, cy - R, cx, cy + R);

        double rmax = 1e-6;
        for (double v : res.rose_sectors_18) rmax = (std::max)(rmax, v);

        Gdiplus::SolidBrush rose_fill(Gdiplus::Color(150, 16, 185, 129));
        Gdiplus::Pen rose_edge(Gdiplus::Color(235, 5, 150, 105), 1.2f * sc);
        constexpr double kDeg2Rad = 3.14159265358979323846 / 180.0;
        for (int b = 0; b < 18; ++b) {
            const double frac = std::clamp(res.rose_sectors_18[static_cast<size_t>(b)] / rmax, 0.0, 1.0);
            const float rr = static_cast<float>(frac) * R;
            if (rr < 2.0f) continue;
            const float a0 = static_cast<float>(b * 10.0);
            // Draw mirrored sector pairs (a0 and a0 + 180)
            for (int half = 0; half < 2; ++half) {
                Gdiplus::GraphicsPath path;
                path.AddPie(cx - rr, cy - rr, rr * 2.0f, rr * 2.0f, -(a0 + half * 180.0f), -10.0f);
                gr.FillPath(&rose_fill, &path);
                gr.DrawPath(&rose_edge, &path);
            }
        }
        // Dominant orientation axis arrow
        const double dom_rad = res.dominant_angle_deg * kDeg2Rad;
        const float dx = static_cast<float>(std::cos(dom_rad)) * R * 0.96f;
        const float dy = -static_cast<float>(std::sin(dom_rad)) * R * 0.96f;
        Gdiplus::Pen dom_pen(Gdiplus::Color(255, 225, 29, 72), 2.0f * sc);
        gr.DrawLine(&dom_pen, cx - dx, cy - dy, cx + dx, cy + dy);

        wchar_t olbl[96]{};
        std::swprintf(olbl, 96,
                      en_ui ? L"Main Angle: %.1f°   |   Order Param S = %.3f"
                            : L"主取向角: %.1f°   |   取向有序度 S = %.3f",
                      res.dominant_angle_deg, res.order_param_S);
        gr.DrawString(olbl, -1, &f_sm,
                      Gdiplus::PointF(rrose.X + 10.0f * sc, rrose.Y + rrose.Height - 19.0f * sc),
                      &sf_l, &br_dark);
    }
}

} // namespace dlg_detail

inline bool ShowOutliersRemoveDlg(
    CWnd* pParent,
    const mt::StudiableGrid& grid,
    double& ioSigmaK,
    double& ioMaxSlopeDeg,
    bool& ioFillNmp
) {
    enum : WORD {
        IDC_GRP_OUTL     = 2521,
        IDC_LBL_SIGMA    = 2522,
        IDC_EDT_SIGMA    = 2523,
        IDC_LBL_SLOPE    = 2524,
        IDC_EDT_SLOPE    = 2525,
        IDC_CHK_FILL_NMP = 2526,
        IDC_BTN_PRE_STR  = 2527,
        IDC_BTN_PRE_STD  = 2528,
        IDC_BTN_PRE_CON  = 2529,
        IDC_EDT_OUTL_LOG = 2530,
        IDC_OUTL_CANVAS  = 2531
    };

    struct State {
        mt::StudiableGrid preview_orig;
        mt::StudiableGrid preview_clean;
        double sigma_k = 2.5;
        double max_slope_deg = 75.0;
        bool fill_nmp = true;
        double orig_sz = 0.0;
        double clean_sz = 0.0;
        int removed_pts = 0;
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.sigma_k = (std::isfinite(ioSigmaK) && ioSigmaK >= 1.5 && ioSigmaK <= 6.0) ? ioSigmaK : 2.5;
    st.max_slope_deg = (std::isfinite(ioMaxSlopeDeg) && ioMaxSlopeDeg >= 45.0 && ioMaxSlopeDeg <= 89.0) ? ioMaxSlopeDeg : 75.0;
    st.fill_nmp = ioFillNmp;
    st.preview_orig = MakeDownsampledPreviewGrid(grid, 192);

    struct Helper {
        static double calc_sz(const mt::StudiableGrid& g) {
            double zlo = 1e30, zhi = -1e30;
            for (double v : g.z_um) {
                if (std::isfinite(v)) {
                    if (v < zlo) zlo = v;
                    if (v > zhi) zhi = v;
                }
            }
            return std::isfinite(zlo) ? (std::max)(0.0, zhi - zlo) : 0.0;
        }
        static void recompute(HWND dlg, State* s) {
            if (!s) return;
            s->preview_clean = s->preview_orig;
            if (!s->preview_clean.empty()) {
                // Count replaced/removed points by comparing against fill_nmp=false first, then applying requested fill_nmp
                mt::StudiableGrid mask_test = s->preview_orig;
                mt::op_outliers_remove_ex(mask_test.z_um, mask_test.nx, mask_test.ny,
                                          s->sigma_k, s->max_slope_deg, mask_test.dx_um, mask_test.dy_um, false);
                int cnt = 0;
                for (size_t i = 0; i < mask_test.z_um.size(); ++i) {
                    if (std::isfinite(s->preview_orig.z_um[i]) && !std::isfinite(mask_test.z_um[i])) {
                        ++cnt;
                    }
                }
                s->removed_pts = cnt;
                if (s->fill_nmp) {
                    mt::op_outliers_remove_ex(s->preview_clean.z_um, s->preview_clean.nx, s->preview_clean.ny,
                                              s->sigma_k, s->max_slope_deg, s->preview_clean.dx_um, s->preview_clean.dy_um, true);
                } else {
                    s->preview_clean = std::move(mask_test);
                }
            } else {
                s->removed_pts = 0;
            }
            s->orig_sz = calc_sz(s->preview_orig);
            s->clean_sz = calc_sz(s->preview_clean);

            const bool en_ui = m11::i18n::IsEnglish();
            wchar_t buf[384]{};
            std::swprintf(buf, 384,
                          en_ui ? L"Orig Sz:   %.4f µm\r\n"
                                  L"Clean Sz:  %.4f µm\r\n"
                                  L"Removed:   %d pts (Preview %dx%d)\r\n"
                                  L"Fill Mode: %s"
                                : L"原始预览 Sz: %.4f µm\r\n"
                                  L"净化后 Sz:   %.4f µm\r\n"
                                  L"剔除离群点: %d 点 (预览网格 %dx%d)\r\n"
                                  L"填补模式:   %s",
                          s->orig_sz, s->clean_sz, s->removed_pts,
                          s->preview_orig.nx, s->preview_orig.ny,
                          s->fill_nmp ? (en_ui ? L"Auto Harmonic Fill" : L"自动谐波插值填补")
                                      : (en_ui ? L"Leave as NMP" : L"保留为无效点 (NMP)"));
            ::SetDlgItemTextW(dlg, IDC_EDT_OUTL_LOG, buf);
            s->canvas.invalidate();
        }
        static void sync_controls(HWND dlg, State* s) {
            s->syncing = true;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SIGMA, s->sigma_k, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SLOPE, s->max_slope_deg, 1);
            ::CheckDlgButton(dlg, IDC_CHK_FILL_NMP, s->fill_nmp ? BST_CHECKED : BST_UNCHECKED);
            s->syncing = false;
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            Helper::sync_controls(dlg, s);
            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_outliers_preview_to_dib(
                    dib, s->preview_orig, s->preview_clean,
                    s->orig_sz, s->clean_sz, s->removed_pts, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_OUTL_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (id == IDC_CHK_FILL_NMP) {
                s->fill_nmp = (::IsDlgButtonChecked(dlg, IDC_CHK_FILL_NMP) == BST_CHECKED);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_PRE_STR || id == IDC_BTN_PRE_STD || id == IDC_BTN_PRE_CON) {
                if (id == IDC_BTN_PRE_STR) { s->sigma_k = 2.0; s->max_slope_deg = 68.0; }
                else if (id == IDC_BTN_PRE_STD) { s->sigma_k = 2.5; s->max_slope_deg = 75.0; }
                else { s->sigma_k = 3.5; s->max_slope_deg = 82.0; }
                Helper::sync_controls(dlg, s);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing && (id == IDC_EDT_SIGMA || id == IDC_EDT_SLOPE)) {
                double sk = s->sigma_k, sl = s->max_slope_deg;
                if (dlg_detail::parse_double(dlg, IDC_EDT_SIGMA, sk) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_SLOPE, sl) &&
                    sk >= 1.5 && sk <= 6.0 && sl >= 45.0 && sl <= 89.0) {
                    s->sigma_k = sk;
                    s->max_slope_deg = sl;
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDOK) {
                double sk = s->sigma_k, sl = s->max_slope_deg;
                if (dlg_detail::parse_double(dlg, IDC_EDT_SIGMA, sk)) s->sigma_k = std::clamp(sk, 1.5, 6.0);
                if (dlg_detail::parse_double(dlg, IDC_EDT_SLOPE, sl)) s->max_slope_deg = std::clamp(sl, 45.0, 89.0);
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"去除离群点与局部毛刺 (实时对比预览)", 548, 290);
    db.add_groupbox(IDC_GRP_OUTL, 8, 8, 152, 174, L"离群点判定阈值");
    db.add_label(IDC_LBL_SIGMA, 16, 28, 72, 12, L"σ-阈值 (1.5..6.0):");
    db.add_edit(IDC_EDT_SIGMA, 92, 26, 60, 15);
    db.add_label(IDC_LBL_SLOPE, 16, 50, 72, 12, L"最大坡度 (° 45..89):");
    db.add_edit(IDC_EDT_SLOPE, 92, 48, 60, 15);
    db.add_checkbox(IDC_CHK_FILL_NMP, 16, 72, 138, 14, L"自动谐波填补剔除后空白点 (NMP)");

    db.add_button(IDC_BTN_PRE_STR, 16, 98, 136, 18, L"严苛去噪 2.0σ (68°)");
    db.add_button(IDC_BTN_PRE_STD, 16, 122, 136, 18, L"标准去噪 2.5σ (75°)");
    db.add_button(IDC_BTN_PRE_CON, 16, 146, 136, 18, L"保守去噪 3.5σ (82°)");

    db.add_multiline_readonly_edit(IDC_EDT_OUTL_LOG, 8, 190, 152, 66);
    db.add_button(IDOK, 8, 264, 72, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 88, 264, 72, 18, L"取消");
    db.add_static_notify(IDC_OUTL_CANVAS, 166, 8, 374, 274);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioSigmaK = st.sigma_k;
        ioMaxSlopeDeg = st.max_slope_deg;
        ioFillNmp = st.fill_nmp;
        return true;
    }
    return false;
}

// ============================================================================
// Stage 21A: AFM Force-Indentation Curve Dialog ("AFM 力曲线纳米力学分析")
// ============================================================================
inline bool ShowAfmForceCurveDlg(
    CWnd* pParent,
    const std::wstring& samplesDir,
    m11::spip::ForceCurveConfig& ioCfg,
    m11::spip::ForceCurveResult& outRes
) {
    enum : WORD {
        IDC_GRP_AFM       = 2541,
        IDC_LBL_SRC       = 2542,
        IDC_CMB_SRC       = 2543,
        IDC_BTN_BROWSE_FC = 2544,
        IDC_LBL_CRVIDX    = 2545,
        IDC_CMB_CRVIDX    = 2546,
        IDC_LBL_MODEL     = 2547,
        IDC_CMB_MODEL     = 2548,
        IDC_LBL_K         = 2549,
        IDC_EDT_K         = 2550,
        IDC_LBL_R         = 2551,
        IDC_EDT_R         = 2552,
        IDC_LBL_ANG       = 2553,
        IDC_EDT_ANG       = 2554,
        IDC_LBL_NU        = 2555,
        IDC_EDT_NU        = 2556,
        IDC_LBL_SENS      = 2557,
        IDC_EDT_SENS      = 2558,
        IDC_LBL_FMIN      = 2559,
        IDC_EDT_FMIN      = 2560,
        IDC_LBL_FMAX      = 2561,
        IDC_EDT_FMAX      = 2562,
        IDC_BTN_EXP_FC    = 2563,
        IDC_EDT_FC_STAT   = 2564,
        IDC_FC_CANVAS     = 2565
    };

    struct State {
        std::wstring samples_dir;
        m11::spip::ForceCurveConfig cfg{};
        m11::spip::ForceCurveData data{};
        m11::spip::ForceCurveResult res{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.samples_dir = samplesDir;
    st.cfg = ioCfg;
    st.cfg.model_type = std::clamp(st.cfg.model_type, 0, 2);
    if (!std::isfinite(st.cfg.spring_k_n_per_m) || st.cfg.spring_k_n_per_m <= 0.0) st.cfg.spring_k_n_per_m = 2.0;
    if (!std::isfinite(st.cfg.tip_radius_nm) || st.cfg.tip_radius_nm <= 0.0) st.cfg.tip_radius_nm = 20.0;
    if (!std::isfinite(st.cfg.cone_half_angle_deg) || st.cfg.cone_half_angle_deg <= 0.0) st.cfg.cone_half_angle_deg = 18.0;
    if (!std::isfinite(st.cfg.poisson_nu) || st.cfg.poisson_nu <= 0.0 || st.cfg.poisson_nu >= 0.5) st.cfg.poisson_nu = 0.35;
    if (!std::isfinite(st.cfg.sensitivity_nm_per_v) || st.cfg.sensitivity_nm_per_v <= 0.0) st.cfg.sensitivity_nm_per_v = 55.0;
    if (!std::isfinite(st.cfg.fit_min_pct) || st.cfg.fit_min_pct < 0.0) st.cfg.fit_min_pct = 10.0;
    if (!std::isfinite(st.cfg.fit_max_pct) || st.cfg.fit_max_pct <= st.cfg.fit_min_pct) st.cfg.fit_max_pct = 85.0;

    struct Helper {
        static std::wstring resolve_preset_path(const std::wstring& samplesDir, int idx) {
            static constexpr const wchar_t* kNames[3] = {
                L"Polymer_AFM_ForceCurve.csv",
                L"Textile - Series of force curves.pro",
                L"PS-PCL.pro"
            };
            const wchar_t* fn = kNames[std::clamp(idx, 0, 2)];
            if (!samplesDir.empty()) {
                std::wstring p = samplesDir;
                if (p.back() != L'\\' && p.back() != L'/') p.push_back(L'\\');
                p += fn;
                if (m11::portable::FileExistsW(p)) return p;
            }
            std::wstring rel = std::wstring(L"samples\\") + fn;
            return dlg_detail::resolve_sample_rel_path(rel.c_str());
        }
        static void sync_curve_combo(HWND dlg, const State* s) {
            HWND hCmb = ::GetDlgItem(dlg, IDC_CMB_CRVIDX);
            if (!hCmb) return;
            ::SendMessageW(hCmb, CB_RESETCONTENT, 0, 0);
            const int cnt = (std::max)(1, s->data.curve_count);
            for (int i = 0; i < cnt; ++i) {
                wchar_t lb[40]{};
                std::swprintf(lb, 40, dlg_detail::tr_ui(L"曲线 #%d / %d", L"Curve #%d / %d"), i + 1, cnt);
                ::SendMessageW(hCmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(lb));
            }
            ::SendMessageW(hCmb, CB_SETCURSEL, std::clamp(s->cfg.curve_index, 0, cnt - 1), 0);
            ::EnableWindow(hCmb, cnt > 1 ? TRUE : FALSE);
        }
        static void reload_and_analyze(HWND dlg, State* s, bool reload_data) {
            if (reload_data) {
                m11::spip::BuildDefaultForceCurve(s->samples_dir, s->cfg, s->data);
                s->cfg.curve_index = std::clamp(s->cfg.curve_index, 0, (std::max)(0, s->data.curve_count - 1));
                sync_curve_combo(dlg, s);
            }
            s->res = m11::spip::AnalyzeForceCurve(s->data, s->cfg);
            wchar_t rbuf[512]{};
            if (!s->res.valid) {
                std::swprintf(rbuf, 512,
                              dlg_detail::tr_ui(L"未能解析有效力曲线，请检查数据源路径。",
                                                L"Failed to parse a valid force curve. Please check the data source path."));
            } else {
                std::swprintf(rbuf, 512,
                              dlg_detail::tr_ui(
                                  L"来源: %s\r\n"
                                  L"E = %.2f MPa | F_adh = %.3f nN\r\n"
                                  L"S = %.3f N/m | W_diss = %.2f aJ\r\n"
                                  L"R² = %.5f | δ_max = %.2f nm",
                                  L"Source: %s\r\n"
                                  L"E = %.2f MPa | F_adh = %.3f nN\r\n"
                                  L"S = %.3f N/m | W_diss = %.2f aJ\r\n"
                                  L"R² = %.5f | δ_max = %.2f nm"),
                              s->res.source_label.c_str(),
                              s->res.youngs_modulus_mpa, s->res.adhesion_force_nn,
                              s->res.stiffness_n_per_m, s->res.dissipation_aj,
                              s->res.r_squared, s->res.max_indent_nm);
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_FC_STAT, rbuf);
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            HWND hSrc = ::GetDlgItem(dlg, IDC_CMB_SRC);
            ::SendMessageW(hSrc, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"Polymer_AFM_ForceCurve.csv (DMT 聚合物)", L"Polymer_AFM_ForceCurve.csv (DMT Polymer)")));
            ::SendMessageW(hSrc, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"Textile - Series of force curves.pro (15 曲线)", L"Textile - Series of force curves.pro (15 Curves)")));
            ::SendMessageW(hSrc, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"PS-PCL.pro (QNM 多通道)", L"PS-PCL.pro (QNM Multi-Ch)")));
            int src_sel = 0;
            if (s->cfg.source_path.find(L"Textile") != std::wstring::npos) src_sel = 1;
            else if (s->cfg.source_path.find(L"PS-PCL") != std::wstring::npos) src_sel = 2;
            ::SendMessageW(hSrc, CB_SETCURSEL, src_sel, 0);
            if (s->cfg.source_path.empty()) {
                std::wstring p = Helper::resolve_preset_path(s->samples_dir, src_sel);
                if (!p.empty()) s->cfg.source_path = p;
            }

            HWND hMod = ::GetDlgItem(dlg, IDC_CMB_MODEL);
            ::SendMessageW(hMod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"Hertz 球形", L"Hertz Sphere")));
            ::SendMessageW(hMod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"DMT 粘附球形", L"DMT Adhesive Sphere")));
            ::SendMessageW(hMod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"Sneddon 圆锥", L"Sneddon Cone")));
            ::SendMessageW(hMod, CB_SETCURSEL, std::clamp(s->cfg.model_type, 0, 2), 0);

            s->syncing = true;
            dlg_detail::set_dlg_num(dlg, IDC_EDT_K, s->cfg.spring_k_n_per_m, 3);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_R, s->cfg.tip_radius_nm, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ANG, s->cfg.cone_half_angle_deg, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_NU, s->cfg.poisson_nu, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SENS, s->cfg.sensitivity_nm_per_v, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_FMIN, s->cfg.fit_min_pct, 0);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_FMAX, s->cfg.fit_max_pct, 0);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_afm_force_curve_preview_to_dib(dib, s->data, s->res, s->cfg, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_FC_CANVAS);
            Helper::reload_and_analyze(dlg, s, true);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (code == CBN_SELCHANGE && id == IDC_CMB_SRC) {
                const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_SRC, CB_GETCURSEL, 0, 0));
                std::wstring p = Helper::resolve_preset_path(s->samples_dir, sel);
                if (!p.empty()) s->cfg.source_path = p;
                s->cfg.curve_index = 0;
                Helper::reload_and_analyze(dlg, s, true);
                return TRUE;
            }
            if (code == CBN_SELCHANGE && id == IDC_CMB_CRVIDX) {
                const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_CRVIDX, CB_GETCURSEL, 0, 0));
                s->cfg.curve_index = (std::max)(0, sel);
                Helper::reload_and_analyze(dlg, s, true);
                return TRUE;
            }
            if (code == CBN_SELCHANGE && id == IDC_CMB_MODEL) {
                const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_MODEL, CB_GETCURSEL, 0, 0));
                s->cfg.model_type = std::clamp(sel, 0, 2);
                Helper::reload_and_analyze(dlg, s, false);
                return TRUE;
            }
            if (id == IDC_BTN_BROWSE_FC) {
                CFileDialog fdlg(
                    TRUE, L"csv", nullptr,
                    OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"AFM 力曲线 (*.csv;*.pro;*.nid;*.txt)|*.csv;*.pro;*.nid;*.txt|所有文件 (*.*)|*.*||",
                                      L"AFM Force Curves (*.csv;*.pro;*.nid;*.txt)|*.csv;*.pro;*.nid;*.txt|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    s->cfg.source_path = std::wstring(fdlg.GetPathName());
                    s->cfg.curve_index = 0;
                    Helper::reload_and_analyze(dlg, s, true);
                }
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing &&
                (id == IDC_EDT_K || id == IDC_EDT_R || id == IDC_EDT_ANG ||
                 id == IDC_EDT_NU || id == IDC_EDT_SENS || id == IDC_EDT_FMIN || id == IDC_EDT_FMAX)) {
                double vk = s->cfg.spring_k_n_per_m, vr = s->cfg.tip_radius_nm, va = s->cfg.cone_half_angle_deg;
                double vnu = s->cfg.poisson_nu, vs = s->cfg.sensitivity_nm_per_v;
                double vf0 = s->cfg.fit_min_pct, vf1 = s->cfg.fit_max_pct;
                if (dlg_detail::parse_double(dlg, IDC_EDT_K, vk) && vk > 1e-4 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_R, vr) && vr > 0.1 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_ANG, va) && va > 0.5 && va < 85.0 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_NU, vnu) && vnu > 0.0 && vnu < 0.5 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_SENS, vs) && vs > 0.1 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_FMIN, vf0) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_FMAX, vf1) &&
                    vf0 >= 0.0 && vf0 < vf1 && vf1 <= 100.0) {
                    s->cfg.spring_k_n_per_m = vk;
                    s->cfg.tip_radius_nm = vr;
                    s->cfg.cone_half_angle_deg = va;
                    s->cfg.poisson_nu = vnu;
                    s->cfg.sensitivity_nm_per_v = vs;
                    s->cfg.fit_min_pct = vf0;
                    s->cfg.fit_max_pct = vf1;
                    Helper::reload_and_analyze(dlg, s, false);
                }
                return TRUE;
            }
            if (id == IDC_BTN_EXP_FC) {
                if (!s->res.valid) {
                    ::MessageBoxW(dlg,
                                 dlg_detail::tr_ui(L"当前无有效的 AFM 力曲线分析结果可导出。",
                                                   L"No valid AFM force curve analysis results to export."),
                                 dlg_detail::tr_ui(L"导出受力数据 CSV", L"Export Force Curve CSV"), MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                CFileDialog fdlg(
                    FALSE, L"csv", L"afm_force_curve.csv",
                    OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"CSV 文件 (*.csv)|*.csv|所有文件 (*.*)|*.*||",
                                      L"CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    const std::wstring out_path(fdlg.GetPathName());
                    if (m11::spip::ExportForceCurveCsv(out_path, s->data, s->res, s->cfg)) {
                        dlg_detail::ensure_file_utf8_bom(out_path);
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"已成功导出 AFM 力-压痕拟合数据 CSV。",
                                                       L"Successfully exported AFM force-indentation fit data CSV."),
                                     dlg_detail::tr_ui(L"导出成功", L"Export Succeeded"), MB_ICONINFORMATION | MB_OK);
                    } else {
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"写入 CSV 文件失败，请检查权限。",
                                                       L"Failed to write CSV file. Please check permissions."),
                                     dlg_detail::tr_ui(L"导出失败", L"Export Failed"), MB_ICONERROR | MB_OK);
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"MountainsSPIP\x00AE AFM 力曲线纳米力学压痕分析 (Hertz / DMT / Sneddon)", 604, 344);
    db.add_groupbox(IDC_GRP_AFM, 8, 8, 174, 240, L"力曲线数据源与探针力学参数");

    db.add_label(IDC_LBL_SRC, 16, 24, 158, 12, L"内置示例 / 外部力曲线:");
    db.add_combo(IDC_CMB_SRC, 16, 38, 120, 80);
    db.add_button(IDC_BTN_BROWSE_FC, 138, 38, 36, 15, L"浏览...");

    db.add_label(IDC_LBL_CRVIDX, 16, 58, 56, 12, L"曲线序号:");
    db.add_combo(IDC_CMB_CRVIDX, 74, 56, 100, 90);

    db.add_label(IDC_LBL_MODEL, 16, 78, 56, 12, L"力学模型:");
    db.add_combo(IDC_CMB_MODEL, 74, 76, 100, 80);

    db.add_label(IDC_LBL_K, 16, 98, 92, 12, L"悬臂弹性常数 k (N/m):");
    db.add_edit(IDC_EDT_K, 112, 96, 62, 14);

    db.add_label(IDC_LBL_R, 16, 116, 92, 12, L"针尖曲率半径 R (nm):");
    db.add_edit(IDC_EDT_R, 112, 114, 62, 14);

    db.add_label(IDC_LBL_ANG, 16, 134, 92, 12, L"半锥角 α (°):");
    db.add_edit(IDC_EDT_ANG, 112, 132, 62, 14);

    db.add_label(IDC_LBL_NU, 16, 152, 92, 12, L"样品泊松比 ν:");
    db.add_edit(IDC_EDT_NU, 112, 150, 62, 14);

    db.add_label(IDC_LBL_SENS, 16, 170, 92, 12, L"光杠杆灵敏度 (nm/V):");
    db.add_edit(IDC_EDT_SENS, 112, 168, 62, 14);

    db.add_label(IDC_LBL_FMIN, 16, 188, 54, 12, L"拟合区间 %:");
    db.add_edit(IDC_EDT_FMIN, 74, 186, 44, 14);
    db.add_label(IDC_LBL_FMAX, 121, 188, 8, 12, L"~");
    db.add_edit(IDC_EDT_FMAX, 130, 186, 44, 14);

    db.add_button(IDC_BTN_EXP_FC, 16, 214, 158, 20, L"导出受力数据 CSV...");

    db.add_multiline_readonly_edit(IDC_EDT_FC_STAT, 8, 254, 174, 54);
    db.add_button(IDOK, 8, 316, 84, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 98, 316, 84, 18, L"取消");

    db.add_static_notify(IDC_FC_CANVAS, 188, 8, 408, 326);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioCfg = st.cfg;
        outRes = st.res;
        return true;
    }
    return false;
}

// ============================================================================
// Stage 21B: Fiber Diameter, Orientation & Morphology Dialog ("纤维分析")
// ============================================================================
inline bool ShowFiberAnalysisDlg(
    CWnd* pParent,
    const mt::StudiableGrid& grid,
    m11::spip::FiberAnalysisConfig& ioCfg,
    m11::spip::FiberAnalysisResult& outRes
) {
    enum : WORD {
        IDC_GRP_FIB      = 2571,
        IDC_CHK_OTSU     = 2572,
        IDC_LBL_THRPCT   = 2573,
        IDC_EDT_THRPCT   = 2574,
        IDC_LBL_SIGMA    = 2575,
        IDC_EDT_SIGMA    = 2576,
        IDC_CHK_INVERT   = 2577,
        IDC_LBL_SPUR     = 2578,
        IDC_EDT_SPUR     = 2579,
        IDC_BTN_EXP_FIB  = 2580,
        IDC_EDT_FIB_STAT = 2581,
        IDC_FIB_CANVAS   = 2582
    };

    struct State {
        const mt::StudiableGrid* grid = nullptr;
        m11::spip::FiberAnalysisConfig cfg{};
        m11::spip::FiberAnalysisResult res{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.grid = &grid;
    st.cfg = ioCfg;
    if (!std::isfinite(st.cfg.threshold_pct) || st.cfg.threshold_pct < 5.0 || st.cfg.threshold_pct > 95.0) st.cfg.threshold_pct = 55.0;
    if (!std::isfinite(st.cfg.smooth_sigma) || st.cfg.smooth_sigma < 0.0 || st.cfg.smooth_sigma > 5.0) st.cfg.smooth_sigma = 1.0;
    st.cfg.min_branch_px = std::clamp(st.cfg.min_branch_px, 0, 64);

    struct Helper {
        static void recompute(HWND dlg, State* s) {
            if (!s || !s->grid || s->grid->empty()) {
                s->res = {};
            } else {
                s->res = m11::spip::AnalyzeFibers(
                    s->grid->z_um.data(), s->grid->nx, s->grid->ny,
                    s->grid->dx_um, s->grid->dy_um, s->cfg);
            }
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_THRPCT), s->cfg.auto_otsu ? FALSE : TRUE);

            wchar_t rbuf[512]{};
            if (!s->res.valid) {
                std::swprintf(rbuf, 512,
                              dlg_detail::tr_ui(L"当前表面数据无法提取有效纤维网络，请调整分割阈值或极性。",
                                                L"Unable to extract a valid fiber network from current surface; adjust threshold or polarity."));
            } else {
                std::swprintf(rbuf, 512,
                              dlg_detail::tr_ui(
                                  L"平均直径: %.4f ± %.4f µm\r\n"
                                  L"中位直径: %.4f µm\r\n"
                                  L"主取向角: %.1f° (有序度 S=%.3f)\r\n"
                                  L"孔隙率:   %.2f %% | 交叉点: %d\r\n"
                                  L"总骨架长: %.2f µm",
                                  L"Mean Diam:   %.4f ± %.4f µm\r\n"
                                  L"Median Diam: %.4f µm\r\n"
                                  L"Orient:      %.1f° (Order S=%.3f)\r\n"
                                  L"Porosity:    %.2f %% | Junctions: %d\r\n"
                                  L"Total Len:   %.2f µm"),
                              s->res.mean_diam_um, s->res.std_diam_um,
                              s->res.median_diam_um,
                              s->res.dominant_angle_deg, s->res.order_param_S,
                              s->res.porosity_pct, s->res.junction_count,
                              s->res.total_length_um);
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_FIB_STAT, rbuf);
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            s->syncing = true;
            ::CheckDlgButton(dlg, IDC_CHK_OTSU, s->cfg.auto_otsu ? BST_CHECKED : BST_UNCHECKED);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_THRPCT, s->cfg.threshold_pct, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SIGMA, s->cfg.smooth_sigma, 2);
            ::CheckDlgButton(dlg, IDC_CHK_INVERT, s->cfg.invert_dark_fibers ? BST_CHECKED : BST_UNCHECKED);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_SPUR, static_cast<double>(s->cfg.min_branch_px), 0);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_fiber_analysis_preview_to_dib(dib, s->res, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_FIB_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (id == IDC_CHK_OTSU) {
                s->cfg.auto_otsu = (::IsDlgButtonChecked(dlg, IDC_CHK_OTSU) == BST_CHECKED);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_CHK_INVERT) {
                s->cfg.invert_dark_fibers = (::IsDlgButtonChecked(dlg, IDC_CHK_INVERT) == BST_CHECKED);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing &&
                (id == IDC_EDT_THRPCT || id == IDC_EDT_SIGMA || id == IDC_EDT_SPUR)) {
                double vt = s->cfg.threshold_pct, vs = s->cfg.smooth_sigma, vsp = static_cast<double>(s->cfg.min_branch_px);
                if (dlg_detail::parse_double(dlg, IDC_EDT_THRPCT, vt) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_SIGMA, vs) &&
                    dlg_detail::parse_double(dlg, IDC_EDT_SPUR, vsp) &&
                    vt >= 5.0 && vt <= 95.0 && vs >= 0.0 && vs <= 5.0 && vsp >= 0.0 && vsp <= 64.0) {
                    s->cfg.threshold_pct = vt;
                    s->cfg.smooth_sigma = vs;
                    s->cfg.min_branch_px = static_cast<int>(std::lround(vsp));
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_EXP_FIB) {
                if (!s->res.valid) {
                    ::MessageBoxW(dlg,
                                 dlg_detail::tr_ui(L"当前无有效的纤维分析统计结果可导出。",
                                                   L"No valid fiber analysis results to export."),
                                 dlg_detail::tr_ui(L"导出纤维统计 CSV", L"Export Fiber Summary CSV"), MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                CFileDialog fdlg(
                    FALSE, L"csv", L"fiber_morphology.csv",
                    OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"CSV 文件 (*.csv)|*.csv|所有文件 (*.*)|*.*||",
                                      L"CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    const std::wstring out_path(fdlg.GetPathName());
                    if (m11::spip::ExportFiberSummaryCsv(out_path, s->res)) {
                        dlg_detail::ensure_file_utf8_bom(out_path);
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"已成功导出纤维直径分布与取向统计 CSV。",
                                                       L"Successfully exported fiber diameter and orientation statistics CSV."),
                                     dlg_detail::tr_ui(L"导出成功", L"Export Succeeded"), MB_ICONINFORMATION | MB_OK);
                    } else {
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"写入 CSV 文件失败，请检查权限。",
                                                       L"Failed to write CSV file. Please check permissions."),
                                     dlg_detail::tr_ui(L"导出失败", L"Export Failed"), MB_ICONERROR | MB_OK);
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"MountainsSPIP\x00AE 纤维直径分布与极坐标取向分析", 596, 336);
    db.add_groupbox(IDC_GRP_FIB, 8, 8, 162, 188, L"纤维分割与骨架修剪参数");

    db.add_checkbox(IDC_CHK_OTSU, 16, 28, 146, 14, L"Otsu 自动阈值分割");
    db.add_label(IDC_LBL_THRPCT, 16, 50, 76, 12, L"手动阈值 %:");
    db.add_edit(IDC_EDT_THRPCT, 96, 48, 66, 15);

    db.add_label(IDC_LBL_SIGMA, 16, 72, 76, 12, L"高斯平滑 σ:");
    db.add_edit(IDC_EDT_SIGMA, 96, 70, 66, 15);

    db.add_checkbox(IDC_CHK_INVERT, 16, 94, 146, 14, L"暗纤维反相分割 (暗沟纤维)");

    db.add_label(IDC_LBL_SPUR, 16, 118, 76, 12, L"最小毛刺长度 (px):");
    db.add_edit(IDC_EDT_SPUR, 96, 116, 66, 15);

    db.add_button(IDC_BTN_EXP_FIB, 16, 148, 146, 20, L"导出纤维统计 CSV...");

    db.add_multiline_readonly_edit(IDC_EDT_FIB_STAT, 8, 204, 162, 96);
    db.add_button(IDOK, 8, 308, 76, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 90, 308, 80, 18, L"取消");

    db.add_static_notify(IDC_FIB_CANVAS, 176, 8, 412, 320);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioCfg = st.cfg;
        outRes = st.res;
        return true;
    }
    return false;
}

// ============================================================================
// Stage 22A / 22B / 22C Live-Preview Dialogs (Thickness, Force Volume, Tomography)
// ============================================================================
namespace dlg_detail {

inline void draw_thickness_preview_to_dib(
    DibSurface& dib,
    const m11::stage22::ThicknessStudy& st,
    const m11::stage22::ThicknessConfig& cfg,
    int cw, int ch,
    HFONT, double dpi_scale
) {
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int top_h = (std::max)(110, static_cast<int>(std::lround((ch - pad * 2 - gap) * 0.52)));
    const int bot_y = pad + top_h + gap;
    const int bot_h = (std::max)(96, ch - bot_y - pad);
    const int bot_lw = (std::max)(150, static_cast<int>(std::lround((cw - pad * 2 - gap) * 0.56)));
    const int bot_rx = pad + bot_lw + gap;
    const int bot_rw = (std::max)(110, cw - bot_rx - pad);

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 9.8f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font f_val(&ff, 10.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_muted(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::Pen border_pen(Gdiplus::Color(255, 203, 213, 225), 1.0f);

    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    // 1. Top Panel: Upper/Lower envelope + shaded film layer + Min/Max thickness callouts
    const Gdiplus::RectF rtop(static_cast<float>(pad), static_cast<float>(pad),
                              static_cast<float>(cw - pad * 2), static_cast<float>(top_h));
    gr.FillRectangle(&br_card, rtop);
    gr.DrawRectangle(&border_pen, rtop);
    gr.DrawString(m11::i18n::IsEnglish()
                      ? L"Upper/Lower Envelope & Layer Profile (Blue: Z_upper / Gray: Z_lower / Arrows: Min/Max)"
                      : L"上下轮廓包络与层厚横截面 (蓝: Z_upper / 灰: Z_lower / 橙红箭头: Min/Max)",
                  -1, &f_hdr,
                  Gdiplus::PointF(rtop.X + 8.0f * sc, rtop.Y + 5.0f * sc), &sf_l, &br_dark);

    if (st.valid && st.x_um.size() >= 2 &&
        st.z_upper_um.size() == st.x_um.size() &&
        st.z_lower_um.size() == st.x_um.size()) {
        const float px0 = rtop.X + 44.0f * sc;
        const float py0 = rtop.Y + 26.0f * sc;
        const float pw = (std::max)(40.0f, rtop.Width - 56.0f * sc);
        const float ph = (std::max)(36.0f, rtop.Height - 44.0f * sc);

        const double xmin = st.x_um.front(), xmax = (st.x_um.back() > xmin) ? st.x_um.back() : (xmin + 1.0);
        // 25A: subtract z_ref = min(z_lower) for plotting ONLY so Y-axis shows compact relative heights (e.g. 0..59.5 um)
        double z_ref = 1e30;
        for (double v : st.z_lower_um) {
            if (std::isfinite(v) && v < z_ref) z_ref = v;
        }
        if (!std::isfinite(z_ref) || z_ref > 1e29) {
            z_ref = 1e30;
            for (double v : st.z_upper_um) {
                if (std::isfinite(v) && v < z_ref) z_ref = v;
            }
            if (!std::isfinite(z_ref) || z_ref > 1e29) z_ref = 0.0;
        }
        double zlo = 1e30, zhi = -1e30;
        for (size_t i = 0; i < st.x_um.size(); ++i) {
            if (std::isfinite(st.z_upper_um[i])) {
                const double zu = st.z_upper_um[i] - z_ref;
                zlo = (std::min)(zlo, zu);
                zhi = (std::max)(zhi, zu);
            }
            if (std::isfinite(st.z_lower_um[i])) {
                const double zl = st.z_lower_um[i] - z_ref;
                zlo = (std::min)(zlo, zl);
                zhi = (std::max)(zhi, zl);
            }
        }
        if (!std::isfinite(zlo) || zhi - zlo < 1e-6) { zlo = 0.0; zhi = 1.0; }
        const double zpad = 0.08 * (zhi - zlo);
        zlo = (std::max)(0.0, zlo - zpad);
        zhi += zpad;

        auto mx = [&](double x) -> float { return px0 + static_cast<float>((x - xmin) / (xmax - xmin)) * pw; };
        auto my = [&](double z) -> float { return py0 + ph - static_cast<float>((z - zlo) / (zhi - zlo)) * ph; };

        std::vector<Gdiplus::PointF> up_pts, lo_pts, poly_pts;
        up_pts.reserve(st.x_um.size());
        lo_pts.reserve(st.x_um.size());
        for (size_t i = 0; i < st.x_um.size(); ++i) {
            if (std::isfinite(st.z_upper_um[i]) && std::isfinite(st.z_lower_um[i])) {
                up_pts.emplace_back(mx(st.x_um[i]), my(st.z_upper_um[i] - z_ref));
                lo_pts.emplace_back(mx(st.x_um[i]), my(st.z_lower_um[i] - z_ref));
            }
        }
        if (up_pts.size() >= 2) {
            poly_pts = up_pts;
            for (auto it = lo_pts.rbegin(); it != lo_pts.rend(); ++it) poly_pts.push_back(*it);
            Gdiplus::SolidBrush fill_br(Gdiplus::Color(70, 20, 184, 166));
            gr.FillPolygon(&fill_br, poly_pts.data(), static_cast<int>(poly_pts.size()));
            Gdiplus::Pen pen_up(Gdiplus::Color(255, 37, 99, 235), 2.0f * sc);
            Gdiplus::Pen pen_lo(Gdiplus::Color(255, 71, 85, 105), 1.8f * sc);
            gr.DrawLines(&pen_up, up_pts.data(), static_cast<int>(up_pts.size()));
            gr.DrawLines(&pen_lo, lo_pts.data(), static_cast<int>(lo_pts.size()));
        }

        // Min & Max vertical callout arrows
        auto draw_marker = [&](int idx, Gdiplus::Color col, const wchar_t* tag) {
            if (idx < 0 || idx >= static_cast<int>(st.x_um.size())) return;
            const size_t ui = static_cast<size_t>(idx);
            if (!std::isfinite(st.z_upper_um[ui]) || !std::isfinite(st.z_lower_um[ui])) return;
            const float x = mx(st.x_um[ui]);
            const float y_u = my(st.z_upper_um[ui] - z_ref);
            const float y_l = my(st.z_lower_um[ui] - z_ref);
            Gdiplus::Pen apen(col, 2.0f * sc);
            apen.SetStartCap(Gdiplus::LineCapArrowAnchor);
            apen.SetEndCap(Gdiplus::LineCapArrowAnchor);
            gr.DrawLine(&apen, x, y_u, x, y_l);
            Gdiplus::SolidBrush br_t(col);
            gr.DrawString(tag, -1, &f_sm, Gdiplus::PointF(std::clamp(x + 3.0f * sc, px0, px0 + pw - 52.0f * sc),
                          0.5f * (y_u + y_l) - 7.0f * sc), &sf_l, &br_t);
        };
        draw_marker(st.idx_min, Gdiplus::Color(255, 234, 88, 12), L"Min");
        draw_marker(st.idx_max, Gdiplus::Color(255, 220, 38, 38), L"Max");

        Gdiplus::Pen ax_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&ax_pen, px0, py0, pw, ph);
        wchar_t buf[64]{};
        std::swprintf(buf, 64, L"%.1f", zhi);
        gr.DrawString(buf, -1, &f_sm, Gdiplus::RectF(rtop.X + 2.0f, py0 - 6.0f * sc, 40.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(buf, 64, L"%.1f", zlo);
        gr.DrawString(buf, -1, &f_sm, Gdiplus::RectF(rtop.X + 2.0f, py0 + ph - 8.0f * sc, 40.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(buf, 64, L"X: 0 .. %.1f µm | %s", xmax - xmin, translate_ui_if_en(st.source_desc.c_str()));
        gr.DrawString(buf, -1, &f_sm, Gdiplus::PointF(px0, py0 + ph + 2.0f * sc), &sf_l, &br_muted);
    } else {
        gr.DrawString(tr_ui(L"无有效双轮廓厚度数据", L"No valid upper/lower thickness data"), -1, &f_sm,
                      Gdiplus::PointF(rtop.X + 16.0f * sc, rtop.Y + rtop.Height * 0.45f), &sf_l, &br_muted);
    }

    // 2. Bottom-left: T(x) Curve + Nominal/Mean Dashed References
    const Gdiplus::RectF rbotl(static_cast<float>(pad), static_cast<float>(bot_y),
                               static_cast<float>(bot_lw), static_cast<float>(bot_h));
    gr.FillRectangle(&br_card, rbotl);
    gr.DrawRectangle(&border_pen, rbotl);
    gr.DrawString(m11::i18n::IsEnglish()
                      ? L"Thickness Profile T(x) (Green: Mean / Gray: Nominal)"
                      : L"沿程厚度变化曲线 T(x) (绿虚线: 均值 / 灰虚线: 标称值)",
                  -1, &f_hdr,
                  Gdiplus::PointF(rbotl.X + 8.0f * sc, rbotl.Y + 5.0f * sc), &sf_l, &br_dark);

    if (st.valid && st.thickness_um.size() >= 2 && st.x_um.size() == st.thickness_um.size()) {
        const float px0 = rbotl.X + 42.0f * sc;
        const float py0 = rbotl.Y + 26.0f * sc;
        const float pw = (std::max)(40.0f, rbotl.Width - 52.0f * sc);
        const float ph = (std::max)(36.0f, rbotl.Height - 44.0f * sc);
        const double xmin = st.x_um.front(), xmax = (st.x_um.back() > xmin) ? st.x_um.back() : (xmin + 1.0);
        double tlo = st.min_t_um;
        double thi = st.max_t_um;
        const bool show_nom = (cfg.nominal_thickness_um > 1e-6 &&
                               cfg.nominal_thickness_um <= 2.5 * (std::max)(1e-6, st.max_t_um));
        if (show_nom) {
            tlo = (std::min)(tlo, cfg.nominal_thickness_um);
            thi = (std::max)(thi, cfg.nominal_thickness_um);
        }
        if (thi - tlo < 1e-6) { tlo -= 1.0; thi += 1.0; }
        const double tpad = 0.10 * (thi - tlo);
        tlo -= tpad;
        thi += tpad;

        auto mx = [&](double x) -> float { return px0 + static_cast<float>((x - xmin) / (xmax - xmin)) * pw; };
        auto my = [&](double t) -> float { return py0 + ph - static_cast<float>((t - tlo) / (thi - tlo)) * ph; };

        {
            if (show_nom) {
                const float yn = std::clamp(my(cfg.nominal_thickness_um), py0, py0 + ph);
                Gdiplus::Pen np(Gdiplus::Color(180, 100, 116, 139), 1.2f * sc);
                np.SetDashStyle(Gdiplus::DashStyleDot);
                gr.DrawLine(&np, px0, yn, px0 + pw, yn);
            }
            const float ym = std::clamp(my(st.mean_t_um), py0, py0 + ph);
            Gdiplus::Pen mp(Gdiplus::Color(220, 16, 185, 129), 1.4f * sc);
            mp.SetDashStyle(Gdiplus::DashStyleDash);
            gr.DrawLine(&mp, px0, ym, px0 + pw, ym);
        }

        std::vector<Gdiplus::PointF> pts;
        pts.reserve(st.thickness_um.size());
        for (size_t i = 0; i < st.thickness_um.size(); ++i) {
            if (std::isfinite(st.thickness_um[i])) {
                pts.emplace_back(mx(st.x_um[i]), std::clamp(my(st.thickness_um[i]), py0, py0 + ph));
            }
        }
        if (pts.size() >= 2) {
            Gdiplus::Pen tp(Gdiplus::Color(255, 13, 148, 136), 1.9f * sc);
            gr.DrawLines(&tp, pts.data(), static_cast<int>(pts.size()));
        }
        Gdiplus::Pen ax_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&ax_pen, px0, py0, pw, ph);
        wchar_t tbuf[64]{};
        std::swprintf(tbuf, 64, L"%.1f", thi);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::RectF(rbotl.X + 2.0f, py0 - 6.0f * sc, 38.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(tbuf, 64, L"%.1f", tlo);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::RectF(rbotl.X + 2.0f, py0 + ph - 8.0f * sc, 38.0f * sc, 14.0f * sc), &sf_r, &br_muted);
    }

    // 3. Bottom-right: Thickness Metrics Table
    const Gdiplus::RectF rbotr(static_cast<float>(bot_rx), static_cast<float>(bot_y),
                               static_cast<float>(bot_rw), static_cast<float>(bot_h));
    gr.FillRectangle(&br_card, rbotr);
    gr.DrawRectangle(&border_pen, rbotr);
    gr.DrawString(m11::i18n::IsEnglish() ? L"Thickness Statistics" : L"厚度分布统计结果", -1, &f_hdr,
                  Gdiplus::PointF(rbotr.X + 8.0f * sc, rbotr.Y + 5.0f * sc), &sf_l, &br_dark);

    if (st.valid) {
        auto fmt = [](const wchar_t* s, double v) {
            wchar_t b[64]{}; std::swprintf(b, 64, s, v); return std::wstring(b);
        };
        struct Row { const wchar_t* k; std::wstring v; };
        const bool en_ui = m11::i18n::IsEnglish();
        const Row rows[] = {
            { en_ui ? L"Mean Thickness Mean_T" : L"平均厚度 Mean_T", fmt(L"%.3f µm", st.mean_t_um) },
            { en_ui ? L"Min Thickness Min_T"   : L"最小厚度 Min_T",  fmt(L"%.3f µm", st.min_t_um) },
            { en_ui ? L"Max Thickness Max_T"   : L"最大厚度 Max_T",  fmt(L"%.3f µm", st.max_t_um) },
            { en_ui ? L"Std Dev Std_T"         : L"标准偏差 Std_T",  fmt(L"%.3f µm", st.std_t_um) },
            { en_ui ? L"Range_T"               : L"极差 Range_T",    fmt(L"%.3f µm", st.range_t_um) },
            { en_ui ? L"Uniformity Unif"       : L"厚度均匀性 Unif", fmt(L"%.3f %%", st.uniformity_pct) }
        };
        const float y0 = rbotr.Y + 26.0f * sc;
        const float rh = (std::max)(16.0f * sc, (rbotr.Height - 32.0f * sc) / 6.0f);
        const float lw = rbotr.Width * 0.48f;
        const float vw = rbotr.Width - lw - 16.0f * sc;
        for (int i = 0; i < 6; ++i) {
            const float y = y0 + i * rh;
            if (i % 2 == 1) {
                Gdiplus::SolidBrush alt(Gdiplus::Color(255, 248, 250, 252));
                gr.FillRectangle(&alt, rbotr.X + 4.0f * sc, y - 1.0f, rbotr.Width - 8.0f * sc, rh);
            }
            gr.DrawString(rows[i].k, -1, &f_sm, Gdiplus::RectF(rbotr.X + 8.0f * sc, y, lw, rh), &sf_l, &br_muted);
            gr.DrawString(rows[i].v.c_str(), -1, &f_val, Gdiplus::RectF(rbotr.X + 8.0f * sc + lw, y, vw, rh), &sf_r, &br_dark);
        }
    }
}

inline RECT calc_force_volume_map_rect(int cw, int ch, double dpi_scale, int nx, int ny) noexcept {
    if (cw <= 24 || ch <= 24 || nx < 2 || ny < 2) return RECT{};
    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int left_w = (std::max)(160, static_cast<int>(std::lround((cw - pad * 2 - gap) * 0.50)));
    const int cbar_w = static_cast<int>(std::lround(13.0 * sc));
    const int cbar_lbl = static_cast<int>(std::lround(52.0 * sc));
    const int map_l = pad + static_cast<int>(std::lround(8.0 * sc));
    const int map_t = pad + static_cast<int>(std::lround(26.0 * sc));
    const int map_r = pad + left_w - cbar_w - cbar_lbl - static_cast<int>(std::lround(14.0 * sc));
    const int map_b = ch - pad - static_cast<int>(std::lround(24.0 * sc));
    const int avail_w = (std::max)(32, map_r - map_l);
    const int avail_h = (std::max)(32, map_b - map_t);
    const double sxy = (std::min)(static_cast<double>(avail_w) / nx, static_cast<double>(avail_h) / ny);
    const int img_w = (std::max)(24, static_cast<int>(std::lround(nx * sxy)));
    const int img_h = (std::max)(24, static_cast<int>(std::lround(ny * sxy)));
    const int img_x = map_l + (avail_w - img_w) / 2;
    const int img_y = map_t + (avail_h - img_h) / 2;
    return RECT{ img_x, img_y, img_x + img_w, img_y + img_h };
}

inline void draw_force_volume_preview_to_dib(
    DibSurface& dib,
    const m11::stage22::ForceVolumeStudy& fv,
    int cw, int ch,
    HFONT, double dpi_scale,
    RECT& outMapRc
) {
    outMapRc = RECT{};
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int left_w = (std::max)(160, static_cast<int>(std::lround((cw - pad * 2 - gap) * 0.50)));
    const int right_x = pad + left_w + gap;
    const int right_w = (std::max)(130, cw - right_x - pad);
    const int top_rh = (std::max)(100, static_cast<int>(std::lround((ch - pad * 2 - gap) * 0.50)));
    const int bot_ry = pad + top_rh + gap;
    const int bot_rh = (std::max)(96, ch - bot_ry - pad);

    // 1. Left panel: E(x, y) Modulus Map + Colorbar + Crosshair
    dib.fill_rect(pad, pad, left_w, ch - pad * 2, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(pad, pad, left_w, ch - pad * 2, DibSurface::rgb(203, 213, 225));

    const int cbar_w = static_cast<int>(std::lround(13.0 * sc));
    const int cbar_lbl = static_cast<int>(std::lround(52.0 * sc));
    const int map_l = pad + static_cast<int>(std::lround(8.0 * sc));
    const int map_t = pad + static_cast<int>(std::lround(26.0 * sc));
    const int map_r = pad + left_w - cbar_w - cbar_lbl - static_cast<int>(std::lround(14.0 * sc));
    const int map_b = ch - pad - static_cast<int>(std::lround(24.0 * sc));
    const int avail_w = (std::max)(32, map_r - map_l);
    const int avail_h = (std::max)(32, map_b - map_t);

    double elo = 0.0, ehi = 100.0;
    int img_x = map_l, img_y = map_t, img_w = avail_w, img_h = avail_h;

    std::uint32_t lut[256]{};
    for (int i = 0; i < 256; ++i) {
        std::uint8_t r = 0, g = 0, b = 0;
        m11::colormap_rgb(static_cast<double>(i) / 255.0, 0, false, r, g, b);
        lut[i] = DibSurface::rgb(r, g, b);
    }

    if (fv.valid && fv.nx >= 2 && fv.ny >= 2 &&
        fv.modulus_mpa.size() == static_cast<size_t>(fv.nx) * fv.ny) {
        elo = (std::max)(0.0, fv.p10_modulus_mpa * 0.6);
        ehi = (std::max)(elo + 1.0, fv.p90_modulus_mpa * 1.35);
        const double inv_e = 255.0 / (ehi - elo);

        outMapRc = calc_force_volume_map_rect(cw, ch, dpi_scale, fv.nx, fv.ny);
        img_x = outMapRc.left;
        img_y = outMapRc.top;
        img_w = (std::max)(1, static_cast<int>(outMapRc.right - outMapRc.left));
        img_h = (std::max)(1, static_cast<int>(outMapRc.bottom - outMapRc.top));

        for (int py = 0; py < img_h; ++py) {
            const int dst_y = img_y + py;
            if (dst_y < 0 || dst_y >= dib.h) continue;
            const int sy = (std::clamp)(static_cast<int>((py + 0.5) * fv.ny / static_cast<double>(img_h)), 0, fv.ny - 1);
            std::uint32_t* drow = dib.bits + dst_y * dib.w;
            const double* srow = fv.modulus_mpa.data() + static_cast<size_t>(sy) * fv.nx;
            for (int px = 0; px < img_w; ++px) {
                const int dst_x = img_x + px;
                if (dst_x < 0 || dst_x >= dib.w) continue;
                const int sx = (std::clamp)(static_cast<int>((px + 0.5) * fv.nx / static_cast<double>(img_w)), 0, fv.nx - 1);
                const double ev = srow[sx];
                if (!std::isfinite(ev)) drow[dst_x] = DibSurface::rgb(96, 108, 120);
                else drow[dst_x] = lut[(std::clamp)(static_cast<int>((ev - elo) * inv_e + 0.5), 0, 255)];
            }
        }
        dib.draw_rect_outline(img_x, img_y, img_w, img_h, DibSurface::rgb(71, 85, 105));

        const int bx = map_r + static_cast<int>(std::lround(6.0 * sc));
        for (int py = 0; py < img_h; ++py) {
            const int ci = (std::clamp)(255 - py * 255 / (std::max)(1, img_h - 1), 0, 255);
            dib.fill_rect(bx, img_y + py, cbar_w, 1, lut[ci]);
        }
        dib.draw_rect_outline(bx, img_y, cbar_w, img_h, DibSurface::rgb(148, 163, 184));
    }

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 11.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 9.8f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font f_val(&ff, 10.2f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::SolidBrush br_muted(Gdiplus::Color(255, 71, 85, 105));
    Gdiplus::Pen border_pen(Gdiplus::Color(255, 203, 213, 225), 1.0f);

    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    gr.DrawString(tr_ui(L"弹性模量空间映射 E(x,y) (点击热力图跳转像元力曲线)",
                        L"Modulus Map E(x,y) (Click Heatmap for Pixel F-Z)"),
                  -1, &f_hdr,
                  Gdiplus::PointF(static_cast<float>(pad + 8 * sc), static_cast<float>(pad + 5 * sc)), &sf_l, &br_dark);

    if (fv.valid) {
        // Crosshair at selected pixel (sel_ix, sel_iy)
        const float cx = static_cast<float>(img_x) + (static_cast<float>(fv.sel_ix) + 0.5f) / fv.nx * img_w;
        const float cy = static_cast<float>(img_y) + (static_cast<float>(fv.sel_iy) + 0.5f) / fv.ny * img_h;
        Gdiplus::Pen cpen_bg(Gdiplus::Color(210, 15, 23, 42), 3.0f * sc);
        Gdiplus::Pen cpen_fg(Gdiplus::Color(255, 255, 255, 255), 1.5f * sc);
        gr.DrawLine(&cpen_bg, cx - 10.0f * sc, cy, cx + 10.0f * sc, cy);
        gr.DrawLine(&cpen_bg, cx, cy - 10.0f * sc, cx, cy + 10.0f * sc);
        gr.DrawLine(&cpen_fg, cx - 10.0f * sc, cy, cx + 10.0f * sc, cy);
        gr.DrawLine(&cpen_fg, cx, cy - 10.0f * sc, cx, cy + 10.0f * sc);

        const int bx = map_r + static_cast<int>(std::lround(6.0 * sc));
        wchar_t tbuf[96]{};
        std::swprintf(tbuf, 96, L"%.0f MPa", ehi);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(bx + cbar_w + 3 * sc), static_cast<float>(img_y - 2)), &sf_l, &br_muted);
        std::swprintf(tbuf, 96, L"%.0f MPa", elo);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(bx + cbar_w + 3 * sc), static_cast<float>(img_y + img_h - 12 * sc)), &sf_l, &br_muted);
        std::swprintf(tbuf, 96, tr_ui(L"像元 (%d,%d): E = %.2f MPa | F_adh = %.3f nN",
                                      L"Pixel (%d,%d): E = %.2f MPa | F_adh = %.3f nN"),
                      fv.sel_ix, fv.sel_iy, fv.sel_modulus_mpa, fv.sel_adhesion_nn);
        gr.DrawString(tbuf, -1, &f_sm, Gdiplus::PointF(static_cast<float>(map_l), static_cast<float>(img_y + img_h + 4)), &sf_l, &br_dark);
    }

    // 2. Top-right: Selected Pixel F-Z Curve
    const Gdiplus::RectF rtopr(static_cast<float>(right_x), static_cast<float>(pad),
                               static_cast<float>(right_w), static_cast<float>(top_rh));
    gr.FillRectangle(&br_card, rtopr);
    gr.DrawRectangle(&border_pen, rtopr);
    gr.DrawString(tr_ui(L"选中像元单点 F-Z 力学曲线", L"Selected Pixel F-Z Force Curve"), -1, &f_hdr,
                  Gdiplus::PointF(rtopr.X + 8.0f * sc, rtopr.Y + 5.0f * sc), &sf_l, &br_dark);

    const auto& scv = fv.sel_curve_res;
    if (fv.valid && scv.valid && scv.app_z_nm.size() >= 2) {
        const float px0 = rtopr.X + 54.0f * sc;
        const float py0 = rtopr.Y + 26.0f * sc;
        const float pw = (std::max)(40.0f, rtopr.Width - 64.0f * sc);
        const float ph = (std::max)(34.0f, rtopr.Height - 50.0f * sc);
        double zmin = 1e30, zmax = -1e30, fmin = 1e30, fmax = -1e30;
        for (size_t i = 0; i < scv.app_z_nm.size() && i < scv.app_f_corr_nn.size(); ++i) {
            zmin = (std::min)(zmin, scv.app_z_nm[i]); zmax = (std::max)(zmax, scv.app_z_nm[i]);
            fmin = (std::min)(fmin, scv.app_f_corr_nn[i]); fmax = (std::max)(fmax, scv.app_f_corr_nn[i]);
        }
        for (size_t i = 0; i < scv.ret_z_nm.size() && i < scv.ret_f_corr_nn.size(); ++i) {
            zmin = (std::min)(zmin, scv.ret_z_nm[i]); zmax = (std::max)(zmax, scv.ret_z_nm[i]);
            fmin = (std::min)(fmin, scv.ret_f_corr_nn[i]); fmax = (std::max)(fmax, scv.ret_f_corr_nn[i]);
        }
        if (zmax - zmin < 1e-6) zmax = zmin + 10.0;
        if (fmax - fmin < 1e-6) fmax = fmin + 10.0;
        auto mx = [&](double z) -> float { return px0 + static_cast<float>((z - zmin) / (zmax - zmin)) * pw; };
        auto my = [&](double f) -> float { return py0 + ph - static_cast<float>((f - fmin) / (fmax - fmin)) * ph; };

        auto draw_c = [&](const std::vector<double>& zv, const std::vector<double>& fv_v, Gdiplus::Color col) {
            std::vector<Gdiplus::PointF> pts;
            pts.reserve(zv.size());
            for (size_t i = 0; i < zv.size() && i < fv_v.size(); ++i) {
                pts.emplace_back(std::clamp(mx(zv[i]), px0, px0 + pw), std::clamp(my(fv_v[i]), py0, py0 + ph));
            }
            if (pts.size() >= 2) {
                Gdiplus::Pen p(col, 1.7f * sc);
                gr.DrawLines(&p, pts.data(), static_cast<int>(pts.size()));
            }
        };
        draw_c(scv.ret_z_nm, scv.ret_f_corr_nn, Gdiplus::Color(255, 225, 29, 72));
        draw_c(scv.app_z_nm, scv.app_f_corr_nn, Gdiplus::Color(255, 37, 99, 235));
        Gdiplus::Pen ax_pen(Gdiplus::Color(255, 148, 163, 184), 1.0f);
        gr.DrawRectangle(&ax_pen, px0, py0, pw, ph);
        wchar_t rbuf[96]{};
        std::swprintf(rbuf, 96, L"%.1f nN", fmax);
        gr.DrawString(rbuf, -1, &f_sm, Gdiplus::RectF(rtopr.X + 2.0f, py0 - 6.0f * sc, 50.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        std::swprintf(rbuf, 96, L"%.1f nN", fmin);
        gr.DrawString(rbuf, -1, &f_sm, Gdiplus::RectF(rtopr.X + 2.0f, py0 + ph - 8.0f * sc, 50.0f * sc, 14.0f * sc), &sf_r, &br_muted);
        gr.DrawString(L"F (nN)", -1, &f_sm, Gdiplus::RectF(rtopr.X + 2.0f, py0 + ph * 0.5f - 7.0f * sc, 50.0f * sc, 14.0f * sc), &sf_r, &br_dark);
        std::swprintf(rbuf, 96, L"Z / δ: %.0f..%.0f nm | R²=%.3f", zmin, zmax, scv.r_squared);
        gr.DrawString(rbuf, -1, &f_sm, Gdiplus::PointF(px0, py0 + ph + 3.0f * sc), &sf_l, &br_muted);
    }

    // 3. Bottom-right: Global Force Volume Statistics
    const Gdiplus::RectF rbotr(static_cast<float>(right_x), static_cast<float>(bot_ry),
                               static_cast<float>(right_w), static_cast<float>(bot_rh));
    gr.FillRectangle(&br_card, rbotr);
    gr.DrawRectangle(&border_pen, rbotr);
    gr.DrawString(tr_ui(L"全域纳米力学阵列表征汇总", L"Global Nanomechanical Volume Summary"), -1, &f_hdr,
                  Gdiplus::PointF(rbotr.X + 8.0f * sc, rbotr.Y + 5.0f * sc), &sf_l, &br_dark);

    if (fv.valid) {
        auto fmt = [](const wchar_t* s, double a, double b = 0.0) {
            wchar_t bfr[64]{}; std::swprintf(bfr, 64, s, a, b); return std::wstring(bfr);
        };
        struct Row { const wchar_t* k; std::wstring v; };
        const Row rows[] = {
            { tr_ui(L"阵列分辨率", L"Array Size"), fmt(L"%.0f × %.0f", static_cast<double>(fv.nx), static_cast<double>(fv.ny)) },
            { tr_ui(L"均值 / 中位 E", L"Mean / Median E"), fmt(L"%.1f / %.1f MPa", fv.mean_modulus_mpa, fv.median_modulus_mpa) },
            { tr_ui(L"P10 / P90 分位 E", L"P10 / P90 E"), fmt(L"%.1f / %.1f MPa", fv.p10_modulus_mpa, fv.p90_modulus_mpa) },
            { tr_ui(L"平均 / 最大粘附力", L"Mean / Max F_adh"), fmt(L"%.2f / %.2f nN", fv.mean_adhesion_nn, fv.max_adhesion_nn) },
            { tr_ui(L"选中像元 E", L"Selected Pixel E"), fmt(L"%.2f MPa", fv.sel_modulus_mpa) },
            { tr_ui(L"选中像元 F_adh", L"Selected F_adh"), fmt(L"%.3f nN", fv.sel_adhesion_nn) }
        };
        const float y0 = rbotr.Y + 26.0f * sc;
        const float rh = (std::max)(15.0f * sc, (rbotr.Height - 32.0f * sc) / 6.0f);
        const float lw = rbotr.Width * 0.45f;
        const float vw = rbotr.Width - lw - 16.0f * sc;
        for (int i = 0; i < 6; ++i) {
            const float y = y0 + i * rh;
            if (i % 2 == 1) {
                Gdiplus::SolidBrush alt(Gdiplus::Color(255, 248, 250, 252));
                gr.FillRectangle(&alt, rbotr.X + 4.0f * sc, y - 1.0f, rbotr.Width - 8.0f * sc, rh);
            }
            gr.DrawString(rows[i].k, -1, &f_sm, Gdiplus::RectF(rbotr.X + 8.0f * sc, y, lw, rh), &sf_l, &br_muted);
            gr.DrawString(rows[i].v.c_str(), -1, &f_val, Gdiplus::RectF(rbotr.X + 8.0f * sc + lw, y, vw, rh), &sf_r, &br_dark);
        }
    }
}

inline void draw_tomography_preview_to_dib(
    DibSurface& dib,
    const m11::stage22::TomographyStudy& tomo,
    int cw, int ch,
    HFONT, double dpi_scale,
    RECT outSliceRcs[3]
) {
    for (int i = 0; i < 3; ++i) outSliceRcs[i] = RECT{};
    if (!dib.bits || cw <= 24 || ch <= 24) return;
    dib.fill_rect(0, 0, cw, ch, DibSurface::rgb(248, 250, 252));

    const float sc = static_cast<float>((std::max)(0.75, dpi_scale));
    const int pad = static_cast<int>(std::lround(10.0 * sc));
    const int gap = static_cast<int>(std::lround(8.0 * sc));
    const int foot_h = static_cast<int>(std::lround(26.0 * sc));
    const int grid_w = (std::max)(80, (cw - pad * 2 - gap) / 2);
    const int grid_h = (std::max)(76, (ch - pad * 2 - gap - foot_h) / 2);

    const RECT cells[4] = {
        { pad, pad, pad + grid_w, pad + grid_h },
        { pad + grid_w + gap, pad, pad + grid_w * 2 + gap, pad + grid_h },
        { pad, pad + grid_h + gap, pad + grid_w, pad + grid_h * 2 + gap },
        { pad + grid_w + gap, pad + grid_h + gap, pad + grid_w * 2 + gap, pad + grid_h * 2 + gap }
    };

    auto blit_argb_cell = [&](int idx, const std::vector<uint32_t>& argb, int sw, int sh, RECT* out_rc) {
        const RECT& c = cells[idx];
        const int cell_w = c.right - c.left;
        const int cell_h = c.bottom - c.top;
        dib.fill_rect(c.left, c.top, cell_w, cell_h, DibSurface::rgb(15, 20, 28));
        dib.draw_rect_outline(c.left, c.top, cell_w, cell_h, DibSurface::rgb(71, 85, 105));

        const int hdr_h = static_cast<int>(std::lround(20.0 * sc));
        const int av_w = (std::max)(16, cell_w - 16);
        const int av_h = (std::max)(16, cell_h - hdr_h - 8);
        if (sw >= 2 && sh >= 2 && argb.size() == static_cast<size_t>(sw) * sh) {
            const double sxy = (std::min)(static_cast<double>(av_w) / sw, static_cast<double>(av_h) / sh);
            const int dw = (std::max)(12, static_cast<int>(std::lround(sw * sxy)));
            const int dh = (std::max)(12, static_cast<int>(std::lround(sh * sxy)));
            const int dx = c.left + (cell_w - dw) / 2;
            const int dy = c.top + hdr_h + (av_h - dh) / 2;
            if (out_rc) *out_rc = RECT{ dx, dy, dx + dw, dy + dh };
            for (int py = 0; py < dh; ++py) {
                const int dst_y = dy + py;
                if (dst_y < 0 || dst_y >= dib.h) continue;
                const int sy = (std::clamp)(static_cast<int>((py + 0.5) * sh / static_cast<double>(dh)), 0, sh - 1);
                std::uint32_t* drow = dib.bits + dst_y * dib.w;
                const std::uint32_t* srow = argb.data() + static_cast<size_t>(sy) * sw;
                for (int px = 0; px < dw; ++px) {
                    const int dst_x = dx + px;
                    if (dst_x < 0 || dst_x >= dib.w) continue;
                    const int sx = (std::clamp)(static_cast<int>((px + 0.5) * sw / static_cast<double>(dw)), 0, sw - 1);
                    drow[dst_x] = srow[sx] & 0x00FFFFFFu;
                }
            }
            dib.draw_rect_outline(dx, dy, dw, dh, DibSurface::rgb(100, 116, 139));
        }
    };

    if (tomo.valid) {
        blit_argb_cell(0, tomo.slice_xy_argb, tomo.nx, tomo.ny, &outSliceRcs[0]);
        blit_argb_cell(1, tomo.slice_xz_argb, tomo.nx, tomo.nz, &outSliceRcs[1]);
        blit_argb_cell(2, tomo.slice_yz_argb, tomo.ny, tomo.nz, &outSliceRcs[2]);
        blit_argb_cell(3, tomo.mip_argb, tomo.mip_w, tomo.mip_h, nullptr);
    } else {
        for (int i = 0; i < 4; ++i) {
            dib.fill_rect(cells[i].left, cells[i].top, cells[i].right - cells[i].left,
                          cells[i].bottom - cells[i].top, DibSurface::rgb(255, 255, 255));
            dib.draw_rect_outline(cells[i].left, cells[i].top, cells[i].right - cells[i].left,
                                  cells[i].bottom - cells[i].top, DibSurface::rgb(203, 213, 225));
        }
    }

    const int fy = cells[2].bottom + gap;
    dib.fill_rect(pad, fy, cw - pad * 2, foot_h, DibSurface::rgb(255, 255, 255));
    dib.draw_rect_outline(pad, fy, cw - pad * 2, foot_h, DibSurface::rgb(203, 213, 225));

    Gdiplus::Graphics gr(dib.mem_dc);
    gr.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    gr.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font f_hdr(&ff, 10.8f * sc, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font f_sm(&ff, 10.0f * sc, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush br_light(Gdiplus::Color(255, 226, 232, 240));
    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentNear);

    wchar_t ctitles[4][80]{};
    if (tomo.valid) {
        std::swprintf(ctitles[0], 80, tr_ui(L"XY 水平切片 (Z = %d / %d)", L"XY Slice (Z = %d / %d)"), tomo.slice_z, tomo.nz - 1);
        std::swprintf(ctitles[1], 80, tr_ui(L"XZ 正视切片 (Y = %d / %d)", L"XZ Slice (Y = %d / %d)"), tomo.slice_y, tomo.ny - 1);
        std::swprintf(ctitles[2], 80, tr_ui(L"YZ 侧视切片 (X = %d / %d)", L"YZ Slice (X = %d / %d)"), tomo.slice_x, tomo.nx - 1);
        std::swprintf(ctitles[3], 80, tr_ui(L"3D MIP 体渲染投影 (阈值体积: %.1f%%)", L"3D MIP Projection (Active Vol: %.1f%%)"), tomo.active_vol_pct);
    } else {
        std::swprintf(ctitles[0], 80, tr_ui(L"XY 切片", L"XY Slice"));
        std::swprintf(ctitles[1], 80, tr_ui(L"XZ 切片", L"XZ Slice"));
        std::swprintf(ctitles[2], 80, tr_ui(L"YZ 切片", L"YZ Slice"));
        std::swprintf(ctitles[3], 80, tr_ui(L"3D MIP 投影", L"3D MIP Projection"));
    }
    for (int i = 0; i < 4; ++i) {
        gr.DrawString(ctitles[i], -1, &f_hdr,
                      Gdiplus::PointF(static_cast<float>(cells[i].left + 8 * sc),
                                      static_cast<float>(cells[i].top + 4 * sc)),
                      &sf_l, tomo.valid ? &br_light : &br_dark);
    }

    if (tomo.valid) {
        auto draw_cross = [&](const RECT& rc, int ix, int nx, int iy, int ny) {
            if (rc.right <= rc.left || rc.bottom <= rc.top || nx <= 0 || ny <= 0) return;
            const float x = static_cast<float>(rc.left) + (static_cast<float>(ix) + 0.5f) / nx * (rc.right - rc.left);
            const float y = static_cast<float>(rc.top) + (static_cast<float>(iy) + 0.5f) / ny * (rc.bottom - rc.top);
            Gdiplus::Pen cp(Gdiplus::Color(220, 255, 202, 8), 1.3f * sc);
            cp.SetDashStyle(Gdiplus::DashStyleDash);
            gr.DrawLine(&cp, static_cast<float>(rc.left), y, static_cast<float>(rc.right), y);
            gr.DrawLine(&cp, x, static_cast<float>(rc.top), x, static_cast<float>(rc.bottom));
        };
        draw_cross(outSliceRcs[0], tomo.slice_x, tomo.nx, tomo.slice_y, tomo.ny);
        draw_cross(outSliceRcs[1], tomo.slice_x, tomo.nx, tomo.slice_z, tomo.nz);
        draw_cross(outSliceRcs[2], tomo.slice_y, tomo.ny, tomo.slice_z, tomo.nz);

        const std::wstring ch_name = (tomo.active_channel >= 0 &&
                                      tomo.active_channel < static_cast<int>(tomo.channels.size()))
            ? tomo.channels[static_cast<size_t>(tomo.active_channel)].short_name
            : L"Channel";

        // Draw intensity gradient bar inside right edge of MIP panel (cells[3])
        {
            const RECT& mip_rc = cells[3];
            const int bar_w = static_cast<int>(std::lround(10.0 * sc));
            const int bar_h = (std::max)(24, static_cast<int>(mip_rc.bottom - mip_rc.top - 34 * sc));
            const int bx = mip_rc.right - bar_w - static_cast<int>(std::lround(32.0 * sc));
            const int by = mip_rc.top + static_cast<int>(std::lround(24.0 * sc));
            for (int py = 0; py < bar_h; ++py) {
                const double t = 1.0 - static_cast<double>(py) / static_cast<double>((std::max)(1, bar_h - 1));
                std::uint8_t r = 0, g_c = 0, b = 0;
                m11::colormap_rgb(t, 0, false, r, g_c, b);
                dib.fill_rect(bx, by + py, bar_w, 1, DibSurface::rgb(r, g_c, b));
            }
            dib.draw_rect_outline(bx, by, bar_w, bar_h, DibSurface::rgb(148, 163, 184));
            gr.DrawString(L"255", -1, &f_sm, Gdiplus::PointF(static_cast<float>(bx + bar_w + 3), static_cast<float>(by - 2)), &sf_l, &br_light);
            gr.DrawString(L"0", -1, &f_sm, Gdiplus::PointF(static_cast<float>(bx + bar_w + 3), static_cast<float>(by + bar_h - 11 * sc)), &sf_l, &br_light);
        }

        // Draw channel color badges (e.g. Ce / Fe / Nd / Pr) along right side of footer
        const int nch = static_cast<int>((std::min)(tomo.channels.size(), static_cast<size_t>(6)));
        int badge_rx = cw - pad - static_cast<int>(std::lround(6.0 * sc));
        const std::uint32_t ch_cols[6] = {
            DibSurface::rgb(56, 189, 248),
            DibSurface::rgb(251, 146, 60),
            DibSurface::rgb(52, 211, 153),
            DibSurface::rgb(192, 132, 252),
            DibSurface::rgb(248, 113, 113),
            DibSurface::rgb(250, 204, 21)
        };
        for (int ci = nch - 1; ci >= 0; --ci) {
            const auto& ch = tomo.channels[static_cast<size_t>(ci)];
            const std::wstring& sname = !ch.short_name.empty() ? ch.short_name : ch.name;
            const int bw = static_cast<int>(std::lround((20.0 + sname.size() * 6.5) * sc));
            const int bh = static_cast<int>(std::lround(16.0 * sc));
            const int bx = badge_rx - bw;
            const int by = fy + (foot_h - bh) / 2;
            const bool active = (ci == tomo.active_channel);
            const std::uint32_t c32 = ch_cols[ci % 6];
            const std::uint8_t cr = static_cast<std::uint8_t>((c32 >> 16) & 0xFF);
            const std::uint8_t cg = static_cast<std::uint8_t>((c32 >> 8) & 0xFF);
            const std::uint8_t cb = static_cast<std::uint8_t>(c32 & 0xFF);
            Gdiplus::SolidBrush bbr(active ? Gdiplus::Color(255, cr, cg, cb) : Gdiplus::Color(48, cr, cg, cb));
            Gdiplus::Pen bpen(Gdiplus::Color(255, cr, cg, cb), active ? 1.6f : 1.0f);
            Gdiplus::RectF brc(static_cast<float>(bx), static_cast<float>(by), static_cast<float>(bw), static_cast<float>(bh));
            gr.FillRectangle(&bbr, brc);
            gr.DrawRectangle(&bpen, brc);
            Gdiplus::SolidBrush tbr(active ? Gdiplus::Color(255, 15, 23, 42) : Gdiplus::Color(255, 30, 41, 59));
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            gr.DrawString(sname.c_str(), -1, &f_sm, brc, &sf_c, &tbr);
            badge_rx = bx - static_cast<int>(std::lround(4.0 * sc));
        }

        wchar_t fbuf[160]{};
        std::swprintf(fbuf, 160,
                      tr_ui(L"通道: %s | 体素: %d×%d×%d | 均值: %.1f | 激活: %.1f%%",
                            L"Ch: %s | Voxels: %d×%d×%d | Mean: %.1f | Active: %.1f%%"),
                      ch_name.c_str(), tomo.nx, tomo.ny, tomo.nz,
                      tomo.mean_intensity, tomo.active_vol_pct);
        gr.DrawString(fbuf, -1, &f_sm,
                      Gdiplus::RectF(static_cast<float>(pad + 8 * sc), static_cast<float>(fy + 4 * sc),
                                     static_cast<float>((std::max)(80, badge_rx - pad - 12)),
                                     static_cast<float>(foot_h - 6 * sc)),
                      &sf_l, &br_dark);
    }
}

} // namespace dlg_detail

inline bool ShowThicknessAnalysisDlg(
    CWnd* pParent,
    const mt::StudiableGrid& grid,
    m11::stage22::ThicknessConfig& ioCfg,
    m11::stage22::ThicknessStudy& outRes
) {
    enum : WORD {
        IDC_GRP_THK       = 2591,
        IDC_LBL_THK_MODE  = 2592,
        IDC_CMB_THK_MODE  = 2593,
        IDC_LBL_THK_PATH  = 2594,
        IDC_EDT_THK_PATH  = 2595,
        IDC_BTN_THK_BRW   = 2596,
        IDC_LBL_THK_NOM   = 2597,
        IDC_EDT_THK_NOM   = 2598,
        IDC_LBL_THK_WIN   = 2599,
        IDC_EDT_THK_WIN   = 2600,
        IDC_BTN_THK_EXP   = 2601,
        IDC_EDT_THK_STAT  = 2602,
        IDC_THK_CANVAS    = 2603
    };

    struct State {
        const mt::StudiableGrid* grid = nullptr;
        m11::stage22::ThicknessConfig cfg{};
        m11::stage22::ThicknessStudy res{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.grid = &grid;
    st.cfg = ioCfg;
    st.cfg.source_mode = std::clamp(st.cfg.source_mode, 0, 2);
    const bool single_layer_grid = (st.cfg.source_mode != 1 && grid.studiable_type != 17);
    if (single_layer_grid) {
        st.cfg.nominal_thickness_um = 0.0;
    } else if (!std::isfinite(st.cfg.nominal_thickness_um) || st.cfg.nominal_thickness_um <= 0.0) {
        st.cfg.nominal_thickness_um = 500.0;
    }
    if (!std::isfinite(st.cfg.envelope_window_um) || st.cfg.envelope_window_um <= 0.0) st.cfg.envelope_window_um = 250.0;

    struct Helper {
        static void recompute(HWND dlg, State* s) {
            if (!s || !s->grid || s->grid->empty()) {
                s->res = {};
            } else {
                s->res = m11::stage22::ComputeThicknessStudy(
                    s->grid->z_um.data(), s->grid->nx, s->grid->ny,
                    s->grid->dx_um, s->grid->dy_um,
                    s->grid->studiable_type, s->grid->filepath, s->cfg);
            }
            const BOOL ext = (s->cfg.source_mode == 1) ? TRUE : FALSE;
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_THK_PATH), ext);
            ::EnableWindow(::GetDlgItem(dlg, IDC_BTN_THK_BRW), ext);

            wchar_t rbuf[512]{};
            if (!s->res.valid) {
                std::swprintf(rbuf, 512,
                              dlg_detail::tr_ui(L"未能生成有效的上下轮廓厚度分布，请切换计算模式或检查参考文件。",
                                                L"Failed to generate valid upper/lower thickness profiles; switch mode or check reference file."));
            } else {
                std::swprintf(rbuf, 512,
                              dlg_detail::tr_ui(
                                  L"模式: %s\r\n"
                                  L"平均厚度: %.3f µm | Std: %.3f µm\r\n"
                                  L"Min/Max: %.3f / %.3f µm\r\n"
                                  L"均匀性: %.3f %%",
                                  L"Mode: %s\r\n"
                                  L"Mean T:  %.3f µm | Std: %.3f µm\r\n"
                                  L"Min/Max: %.3f / %.3f µm\r\n"
                                  L"Uniformity: %.3f %%"),
                              dlg_detail::translate_ui_if_en(s->res.source_desc.c_str()),
                              s->res.mean_t_um, s->res.std_t_um,
                              s->res.min_t_um, s->res.max_t_um,
                              s->res.uniformity_pct);
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_THK_STAT, rbuf);
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            HWND hM = ::GetDlgItem(dlg, IDC_CMB_THK_MODE);
            ::SendMessageW(hM, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"自动轮廓 / 包络检测", L"Auto Profile / Envelope Detection")));
            ::SendMessageW(hM, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"加载外部下表面轮廓文件", L"Load External Lower Profile File")));
            ::SendMessageW(hM, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"2D 上下 Y-带对比剖面", L"2D Upper/Lower Y-Band Profile")));
            ::SendMessageW(hM, CB_SETCURSEL, s->cfg.source_mode, 0);

            s->syncing = true;
            ::SetDlgItemTextW(dlg, IDC_EDT_THK_PATH, s->cfg.lower_profile_path.c_str());
            if (s->cfg.nominal_thickness_um <= 1e-6) {
                ::SetDlgItemTextW(dlg, IDC_EDT_THK_NOM, dlg_detail::tr_ui(L"自动 / N/A", L"Auto / N/A"));
            } else {
                dlg_detail::set_dlg_num(dlg, IDC_EDT_THK_NOM, s->cfg.nominal_thickness_um, 2);
            }
            dlg_detail::set_dlg_num(dlg, IDC_EDT_THK_WIN, s->cfg.envelope_window_um, 1);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_thickness_preview_to_dib(dib, s->res, s->cfg, cw, ch, hf, dpi);
            };
            s->canvas.attach(dlg, IDC_THK_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (code == CBN_SELCHANGE && id == IDC_CMB_THK_MODE) {
                s->cfg.source_mode = std::clamp(
                    static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_THK_MODE, CB_GETCURSEL, 0, 0)), 0, 2);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_THK_BRW) {
                CFileDialog fdlg(
                    TRUE, L"pro", nullptr,
                    OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"轮廓/表面文件 (*.pro;*.sur;*.csv;*.txt)|*.pro;*.sur;*.csv;*.txt|所有文件 (*.*)|*.*||",
                                      L"Profile/Surface Files (*.pro;*.sur;*.csv;*.txt)|*.pro;*.sur;*.csv;*.txt|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    s->cfg.source_mode = 1;
                    s->cfg.lower_profile_path = std::wstring(fdlg.GetPathName());
                    ::SendDlgItemMessageW(dlg, IDC_CMB_THK_MODE, CB_SETCURSEL, 1, 0);
                    ::SetDlgItemTextW(dlg, IDC_EDT_THK_PATH, s->cfg.lower_profile_path.c_str());
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing && (id == IDC_EDT_THK_NOM || id == IDC_EDT_THK_WIN)) {
                double vn = s->cfg.nominal_thickness_um, vw = s->cfg.envelope_window_um;
                const bool nom_ok = dlg_detail::parse_double(dlg, IDC_EDT_THK_NOM, vn) && vn >= 0.0;
                if (id == IDC_EDT_THK_NOM && !nom_ok) vn = 0.0;
                if (dlg_detail::parse_double(dlg, IDC_EDT_THK_WIN, vw) && vw > 1e-3) {
                    s->cfg.nominal_thickness_um = vn;
                    s->cfg.envelope_window_um = vw;
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_THK_EXP) {
                if (!s->res.valid) {
                    ::MessageBoxW(dlg,
                                 dlg_detail::tr_ui(L"当前无有效的厚度分析结果可导出。",
                                                   L"No valid thickness analysis results to export."),
                                 dlg_detail::tr_ui(L"导出厚度 CSV", L"Export Thickness CSV"), MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                CFileDialog fdlg(
                    FALSE, L"csv", L"thickness_profile.csv",
                    OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"CSV 文件 (*.csv)|*.csv|所有文件 (*.*)|*.*||",
                                      L"CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    const std::wstring out_path(fdlg.GetPathName());
                    if (m11::stage22::ExportThicknessCsv(out_path, s->res)) {
                        dlg_detail::ensure_file_utf8_bom(out_path);
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"已成功导出上下包络与逐点厚度分布 CSV。",
                                                       L"Successfully exported upper/lower envelopes and thickness distribution CSV."),
                                     dlg_detail::tr_ui(L"导出成功", L"Export Succeeded"), MB_ICONINFORMATION | MB_OK);
                    } else {
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"写入 CSV 文件失败。", L"Failed to write CSV file."),
                                     dlg_detail::tr_ui(L"导出失败", L"Export Failed"), MB_ICONERROR | MB_OK);
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"薄板 / 涂覆层双轮廓厚度分布分析 (Thickness Study)", 584, 330);
    db.add_groupbox(IDC_GRP_THK, 8, 8, 162, 198, L"双轮廓与包络参数设置");

    db.add_label(IDC_LBL_THK_MODE, 16, 26, 146, 12, L"计算方式:");
    db.add_combo(IDC_CMB_THK_MODE, 16, 40, 146, 80);

    db.add_label(IDC_LBL_THK_PATH, 16, 64, 146, 12, L"参考下轮廓路径:");
    db.add_edit(IDC_EDT_THK_PATH, 16, 78, 102, 15);
    db.add_button(IDC_BTN_THK_BRW, 120, 78, 42, 15, L"浏览...");

    db.add_label(IDC_LBL_THK_NOM, 16, 104, 82, 12, L"标称厚度 (µm):");
    db.add_edit(IDC_EDT_THK_NOM, 102, 102, 60, 15);

    db.add_label(IDC_LBL_THK_WIN, 16, 126, 82, 12, L"包络滑窗 (µm):");
    db.add_edit(IDC_EDT_THK_WIN, 102, 124, 60, 15);

    db.add_button(IDC_BTN_THK_EXP, 16, 160, 146, 20, L"导出厚度 CSV...");

    db.add_multiline_readonly_edit(IDC_EDT_THK_STAT, 8, 214, 162, 82);
    db.add_button(IDOK, 8, 304, 78, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 92, 304, 78, 18, L"取消");
    db.add_static_notify(IDC_THK_CANVAS, 176, 8, 400, 314);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioCfg = st.cfg;
        outRes = st.res;
        return true;
    }
    return false;
}

inline bool ShowForceVolumeDlg(
    CWnd* pParent,
    const std::wstring& samplesDir,
    m11::stage22::ForceVolumeConfig& ioCfg,
    m11::stage22::ForceVolumeStudy& outRes
) {
    enum : WORD {
        IDC_GRP_FV      = 2611,
        IDC_LBL_FV_PATH = 2612,
        IDC_EDT_FV_PATH = 2613,
        IDC_BTN_FV_BRW  = 2614,
        IDC_BTN_FV_DEMO = 2615,
        IDC_LBL_FV_MOD  = 2616,
        IDC_CMB_FV_MOD  = 2617,
        IDC_LBL_FV_K    = 2618,
        IDC_EDT_FV_K    = 2619,
        IDC_LBL_FV_R    = 2620,
        IDC_EDT_FV_R    = 2621,
        IDC_LBL_FV_NU   = 2622,
        IDC_EDT_FV_NU   = 2623,
        IDC_LBL_FV_SENS = 2624,
        IDC_EDT_FV_SENS = 2625,
        IDC_BTN_FV_EXP  = 2626,
        IDC_EDT_FV_STAT = 2627,
        IDC_FV_CANVAS   = 2628
    };

    struct State {
        std::wstring samples_dir;
        m11::stage22::ForceVolumeConfig cfg{};
        m11::stage22::ForceVolumeStudy res{};
        RECT heatmap_rc{};
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.samples_dir = samplesDir;
    st.cfg = ioCfg;
    st.cfg.model_type = std::clamp(st.cfg.model_type, 0, 1);
    if (!std::isfinite(st.cfg.spring_k_n_per_m) || st.cfg.spring_k_n_per_m <= 0.0) st.cfg.spring_k_n_per_m = 2.0;
    if (!std::isfinite(st.cfg.tip_radius_nm) || st.cfg.tip_radius_nm <= 0.0) st.cfg.tip_radius_nm = 20.0;
    if (!std::isfinite(st.cfg.poisson_nu) || st.cfg.poisson_nu <= 0.0 || st.cfg.poisson_nu >= 0.5) st.cfg.poisson_nu = 0.35;
    if (!std::isfinite(st.cfg.sensitivity_nm_per_v) || st.cfg.sensitivity_nm_per_v <= 0.0) st.cfg.sensitivity_nm_per_v = 55.0;

    struct Helper {
        static std::wstring find_collagen_fv(const std::wstring& samplesDir) {
            if (!samplesDir.empty()) {
                std::wstring p = samplesDir;
                if (p.back() != L'\\' && p.back() != L'/') p.push_back(L'\\');
                p += L"Collagen fibril Force volume.sur";
                if (m11::portable::FileExistsW(p)) return p;
            }
            return dlg_detail::resolve_sample_rel_path(L"samples\\Collagen fibril Force volume.sur");
        }
        static void recompute(HWND dlg, State* s) {
            if (!s) return;
            s->res = m11::stage22::LoadAndAnalyzeForceVolume(s->samples_dir, s->cfg);
            wchar_t rbuf[512]{};
            if (!s->res.valid) {
                std::swprintf(rbuf, 512,
                              dlg_detail::tr_ui(L"未能加载 Force Volume 立方体 (.sur)，请浏览文件或载入内置 Collagen 样本。",
                                                L"Failed to load Force Volume cube (.sur). Browse for a file or load the built-in Collagen sample."));
            } else {
                std::swprintf(rbuf, 512,
                              dlg_detail::tr_ui(
                                  L"阵列: %d×%d×%d | Mean E: %.2f MPa\r\n"
                                  L"Median E: %.2f MPa | Max Adh: %.2f nN\r\n"
                                  L"当前像元 (%d,%d): E = %.2f MPa (R²=%.4f)",
                                  L"Array: %d×%d×%d | Mean E: %.2f MPa\r\n"
                                  L"Median E: %.2f MPa | Max Adh: %.2f nN\r\n"
                                  L"Pixel (%d,%d): E = %.2f MPa (R²=%.4f)"),
                              s->res.nx, s->res.ny, s->res.pts_per_curve, s->res.mean_modulus_mpa,
                              s->res.median_modulus_mpa, s->res.max_adhesion_nn,
                              s->res.sel_ix, s->res.sel_iy, s->res.sel_modulus_mpa,
                              s->res.sel_curve_res.r_squared);
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_FV_STAT, rbuf);
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            if (s->cfg.source_path.empty()) {
                std::wstring def = Helper::find_collagen_fv(s->samples_dir);
                if (!def.empty()) s->cfg.source_path = def;
            }
            HWND hMod = ::GetDlgItem(dlg, IDC_CMB_FV_MOD);
            ::SendMessageW(hMod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"Hertz 球形", L"Hertz Sphere")));
            ::SendMessageW(hMod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(dlg_detail::tr_ui(L"DMT 粘附球形", L"DMT Adhesive Sphere")));
            ::SendMessageW(hMod, CB_SETCURSEL, s->cfg.model_type, 0);

            s->syncing = true;
            ::SetDlgItemTextW(dlg, IDC_EDT_FV_PATH, s->cfg.source_path.c_str());
            dlg_detail::set_dlg_num(dlg, IDC_EDT_FV_K, s->cfg.spring_k_n_per_m, 3);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_FV_R, s->cfg.tip_radius_nm, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_FV_NU, s->cfg.poisson_nu, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_FV_SENS, s->cfg.sensitivity_nm_per_v, 1);
            s->syncing = false;

            s->canvas.hover_cursor = IDC_HAND;
            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_force_volume_preview_to_dib(dib, s->res, cw, ch, hf, dpi, s->heatmap_rc);
            };
            s->canvas.on_mouse = [s, dlg](int mx, int my, int cw, int ch, UINT mmsg) {
                if (!s->res.valid || s->res.nx <= 0 || s->res.ny <= 0) return;
                if (mmsg != WM_LBUTTONDOWN && mmsg != WM_MOUSEMOVE) return;
                if (::IsRectEmpty(&s->heatmap_rc)) {
                    s->heatmap_rc = dlg_detail::calc_force_volume_map_rect(
                        cw, ch, dlg_detail::dpi_scale_of(dlg), s->res.nx, s->res.ny);
                }
                POINT pt{ mx, my };
                if (!::PtInRect(&s->heatmap_rc, pt)) return;
                const int rw = (std::max)(1, static_cast<int>(s->heatmap_rc.right - s->heatmap_rc.left));
                const int rh = (std::max)(1, static_cast<int>(s->heatmap_rc.bottom - s->heatmap_rc.top));
                const int ix = std::clamp(static_cast<int>(std::floor((mx - s->heatmap_rc.left) * s->res.nx / static_cast<double>(rw))), 0, s->res.nx - 1);
                const int iy = std::clamp(static_cast<int>(std::floor((my - s->heatmap_rc.top) * s->res.ny / static_cast<double>(rh))), 0, s->res.ny - 1);
                if (ix != s->cfg.sel_ix || iy != s->cfg.sel_iy) {
                    s->cfg.sel_ix = ix;
                    s->cfg.sel_iy = iy;
                    Helper::recompute(dlg, s);
                }
            };
            s->canvas.attach(dlg, IDC_FV_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (id == IDC_BTN_FV_BRW) {
                CFileDialog fdlg(
                    TRUE, L"sur", nullptr,
                    OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"Force Volume 表面 (*.sur)|*.sur|所有文件 (*.*)|*.*||",
                                      L"Force Volume Surface (*.sur)|*.sur|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    s->cfg.source_path = std::wstring(fdlg.GetPathName());
                    ::SetDlgItemTextW(dlg, IDC_EDT_FV_PATH, s->cfg.source_path.c_str());
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_FV_DEMO) {
                std::wstring def = Helper::find_collagen_fv(s->samples_dir);
                if (def.empty()) {
                    ::MessageBoxW(dlg,
                                 dlg_detail::tr_ui(L"未找到 samples\\Collagen fibril Force volume.sur 样本文件。",
                                                   L"Sample file samples\\Collagen fibril Force volume.sur not found."),
                                 dlg_detail::tr_ui(L"载入 Force Volume", L"Load Force Volume"), MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                s->cfg.source_path = def;
                ::SetDlgItemTextW(dlg, IDC_EDT_FV_PATH, def.c_str());
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (code == CBN_SELCHANGE && id == IDC_CMB_FV_MOD) {
                s->cfg.model_type = std::clamp(
                    static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_FV_MOD, CB_GETCURSEL, 0, 0)), 0, 1);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing &&
                (id == IDC_EDT_FV_K || id == IDC_EDT_FV_R || id == IDC_EDT_FV_NU || id == IDC_EDT_FV_SENS)) {
                double vk = s->cfg.spring_k_n_per_m, vr = s->cfg.tip_radius_nm;
                double vnu = s->cfg.poisson_nu, vs = s->cfg.sensitivity_nm_per_v;
                if (dlg_detail::parse_double(dlg, IDC_EDT_FV_K, vk) && vk > 1e-4 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_FV_R, vr) && vr > 0.1 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_FV_NU, vnu) && vnu > 0.0 && vnu < 0.5 &&
                    dlg_detail::parse_double(dlg, IDC_EDT_FV_SENS, vs) && vs > 0.1) {
                    s->cfg.spring_k_n_per_m = vk;
                    s->cfg.tip_radius_nm = vr;
                    s->cfg.poisson_nu = vnu;
                    s->cfg.sensitivity_nm_per_v = vs;
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_FV_EXP) {
                if (!s->res.valid) {
                    ::MessageBoxW(dlg,
                                 dlg_detail::tr_ui(L"当前无有效的力阵列数据可导出。", L"No valid force volume data to export."),
                                 dlg_detail::tr_ui(L"导出力阵列 CSV", L"Export Force Volume CSV"), MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                CFileDialog fdlg(
                    FALSE, L"csv", L"force_volume_map.csv",
                    OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"CSV 文件 (*.csv)|*.csv|所有文件 (*.*)|*.*||",
                                      L"CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    const std::wstring out_path(fdlg.GetPathName());
                    if (m11::stage22::ExportForceVolumeCsv(out_path, s->res)) {
                        dlg_detail::ensure_file_utf8_bom(out_path);
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"已成功导出 Force Volume 模量与粘附力阵列 CSV。",
                                                       L"Successfully exported Force Volume modulus and adhesion array CSV."),
                                     dlg_detail::tr_ui(L"导出成功", L"Export Succeeded"), MB_ICONINFORMATION | MB_OK);
                    } else {
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"写入 CSV 文件失败。", L"Failed to write CSV file."),
                                     dlg_detail::tr_ui(L"导出失败", L"Export Failed"), MB_ICONERROR | MB_OK);
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"AFM 力学阵列映射分析 (Force Volume Mapping)", 604, 344);
    db.add_groupbox(IDC_GRP_FV, 8, 8, 174, 232, L"力阵列源文件与拟合模型");

    db.add_label(IDC_LBL_FV_PATH, 16, 24, 158, 12, L"Force Volume 路径 (.sur):");
    db.add_edit(IDC_EDT_FV_PATH, 16, 38, 118, 15);
    db.add_button(IDC_BTN_FV_BRW, 136, 38, 38, 15, L"浏览...");
    db.add_button(IDC_BTN_FV_DEMO, 16, 58, 158, 18, L"载入内置 Collagen Force Volume");

    db.add_label(IDC_LBL_FV_MOD, 16, 84, 58, 12, L"力学模型:");
    db.add_combo(IDC_CMB_FV_MOD, 78, 82, 96, 80);

    db.add_label(IDC_LBL_FV_K, 16, 108, 92, 12, L"弹性常数 k (N/m):");
    db.add_edit(IDC_EDT_FV_K, 112, 106, 62, 15);

    db.add_label(IDC_LBL_FV_R, 16, 130, 92, 12, L"针尖半径 R (nm):");
    db.add_edit(IDC_EDT_FV_R, 112, 128, 62, 15);

    db.add_label(IDC_LBL_FV_NU, 16, 152, 92, 12, L"样品泊松比 ν:");
    db.add_edit(IDC_EDT_FV_NU, 112, 150, 62, 15);

    db.add_label(IDC_LBL_FV_SENS, 16, 174, 92, 12, L"灵敏度 (nm/V):");
    db.add_edit(IDC_EDT_FV_SENS, 112, 172, 62, 15);

    db.add_button(IDC_BTN_FV_EXP, 16, 206, 158, 20, L"导出力阵列 CSV...");

    db.add_multiline_readonly_edit(IDC_EDT_FV_STAT, 8, 246, 174, 62);
    db.add_button(IDOK, 8, 316, 84, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 98, 316, 84, 18, L"取消");
    db.add_static_notify(IDC_FV_CANVAS, 188, 8, 408, 326);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioCfg = st.cfg;
        outRes = st.res;
        return true;
    }
    return false;
}

inline bool ShowTomographyCubeDlg(
    CWnd* pParent,
    const std::wstring& samplesDir,
    m11::stage22::TomographyConfig& ioCfg,
    m11::stage22::TomographyStudy& outRes
) {
    enum : WORD {
        IDC_GRP_TOMO     = 2631,
        IDC_LBL_TM_PATH  = 2632,
        IDC_EDT_TM_PATH  = 2633,
        IDC_BTN_TM_BRW   = 2634,
        IDC_BTN_TM_DEMO  = 2635,
        IDC_LBL_TM_CH    = 2636,
        IDC_CMB_TM_CH    = 2637,
        IDC_LBL_SLX      = 2638,
        IDC_SLD_SLX      = 2639,
        IDC_LBL_SLY      = 2640,
        IDC_SLD_SLY      = 2641,
        IDC_LBL_SLZ      = 2642,
        IDC_SLD_SLZ      = 2643,
        IDC_LBL_ISO      = 2644,
        IDC_EDT_ISO      = 2645,
        IDC_CHK_MIP      = 2646,
        IDC_BTN_TM_EXP   = 2647,
        IDC_TM_CANVAS    = 2648
    };

    struct State {
        std::wstring samples_dir;
        m11::stage22::TomographyConfig cfg{};
        m11::stage22::TomographyStudy res{};
        RECT slice_rcs[3]{};
        std::wstring populated_path;
        dlg_detail::OwnerCanvasCtrl canvas;
        bool syncing = false;
        bool accepted = false;
    } st;
    st.samples_dir = samplesDir;
    st.cfg = ioCfg;
    if (!std::isfinite(st.cfg.iso_thresh_pct) || st.cfg.iso_thresh_pct < 1.0 || st.cfg.iso_thresh_pct > 99.0) {
        st.cfg.iso_thresh_pct = 35.0;
    }

    struct Helper {
        static std::wstring find_eds_fib(const std::wstring& samplesDir) {
            if (!samplesDir.empty()) {
                std::wstring p = samplesDir;
                if (p.back() != L'\\' && p.back() != L'/') p.push_back(L'\\');
                p += L"EDS-FIB cube small.sur";
                if (m11::portable::FileExistsW(p)) return p;
            }
            return dlg_detail::resolve_sample_rel_path(L"samples\\EDS-FIB cube small.sur");
        }
        static void sync_ui_from_study(HWND dlg, State* s) {
            if (!s->res.valid) return;
            s->syncing = true;
            if (s->populated_path != s->cfg.source_path) {
                s->populated_path = s->cfg.source_path;
                HWND hCh = ::GetDlgItem(dlg, IDC_CMB_TM_CH);
                ::SendMessageW(hCh, CB_RESETCONTENT, 0, 0);
                for (size_t i = 0; i < s->res.channels.size(); ++i) {
                    const auto& ch = s->res.channels[i];
                    const wchar_t* label = !ch.short_name.empty() ? ch.short_name.c_str() : ch.name.c_str();
                    ::SendMessageW(hCh, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
                }
                ::SendMessageW(hCh, CB_SETCURSEL, std::clamp(s->res.active_channel, 0, (std::max)(0, static_cast<int>(s->res.channels.size()) - 1)), 0);
            }
            ::SendDlgItemMessageW(dlg, IDC_SLD_SLX, TBM_SETRANGE, FALSE, MAKELPARAM(0, (std::max)(1, s->res.nx - 1)));
            ::SendDlgItemMessageW(dlg, IDC_SLD_SLY, TBM_SETRANGE, FALSE, MAKELPARAM(0, (std::max)(1, s->res.ny - 1)));
            ::SendDlgItemMessageW(dlg, IDC_SLD_SLZ, TBM_SETRANGE, FALSE, MAKELPARAM(0, (std::max)(1, s->res.nz - 1)));
            ::SendDlgItemMessageW(dlg, IDC_SLD_SLX, TBM_SETPOS, TRUE, s->res.slice_x);
            ::SendDlgItemMessageW(dlg, IDC_SLD_SLY, TBM_SETPOS, TRUE, s->res.slice_y);
            ::SendDlgItemMessageW(dlg, IDC_SLD_SLZ, TBM_SETPOS, TRUE, s->res.slice_z);
            wchar_t lbl[48]{};
            std::swprintf(lbl, 48, dlg_detail::tr_ui(L"X 切片 (%d/%d):", L"X Slice (%d/%d):"), s->res.slice_x, s->res.nx - 1);
            ::SetDlgItemTextW(dlg, IDC_LBL_SLX, lbl);
            std::swprintf(lbl, 48, dlg_detail::tr_ui(L"Y 切片 (%d/%d):", L"Y Slice (%d/%d):"), s->res.slice_y, s->res.ny - 1);
            ::SetDlgItemTextW(dlg, IDC_LBL_SLY, lbl);
            std::swprintf(lbl, 48, dlg_detail::tr_ui(L"Z 切片 (%d/%d):", L"Z Slice (%d/%d):"), s->res.slice_z, s->res.nz - 1);
            ::SetDlgItemTextW(dlg, IDC_LBL_SLZ, lbl);
            s->syncing = false;
        }
        static void recompute(HWND dlg, State* s) {
            if (!s) return;
            s->res = m11::stage22::LoadAndSliceTomographyCube(s->samples_dir, s->cfg);
            if (s->res.valid) {
                s->cfg.slice_x = s->res.slice_x;
                s->cfg.slice_y = s->res.slice_y;
                s->cfg.slice_z = s->res.slice_z;
                s->cfg.active_channel = s->res.active_channel;
                sync_ui_from_study(dlg, s);
            }
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            if (s->cfg.source_path.empty()) {
                std::wstring def = Helper::find_eds_fib(s->samples_dir);
                if (!def.empty()) s->cfg.source_path = def;
            }
            s->syncing = true;
            ::SetDlgItemTextW(dlg, IDC_EDT_TM_PATH, s->cfg.source_path.c_str());
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ISO, s->cfg.iso_thresh_pct, 1);
            ::CheckDlgButton(dlg, IDC_CHK_MIP, s->cfg.mip_composite ? BST_CHECKED : BST_UNCHECKED);
            s->syncing = false;

            s->canvas.hover_cursor = IDC_CROSS;
            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dlg_detail::draw_tomography_preview_to_dib(dib, s->res, cw, ch, hf, dpi, s->slice_rcs);
            };
            s->canvas.on_mouse = [s, dlg](int mx, int my, int, int, UINT mmsg) {
                if (!s->res.valid) return;
                if (mmsg != WM_LBUTTONDOWN && mmsg != WM_MOUSEMOVE) return;
                POINT pt{ mx, my };
                bool moved = false;
                if (::PtInRect(&s->slice_rcs[0], pt)) {
                    const int w = (std::max)(1, static_cast<int>(s->slice_rcs[0].right - s->slice_rcs[0].left));
                    const int h = (std::max)(1, static_cast<int>(s->slice_rcs[0].bottom - s->slice_rcs[0].top));
                    s->cfg.slice_x = std::clamp(static_cast<int>(std::floor((mx - s->slice_rcs[0].left) * s->res.nx / static_cast<double>(w))), 0, s->res.nx - 1);
                    s->cfg.slice_y = std::clamp(static_cast<int>(std::floor((my - s->slice_rcs[0].top) * s->res.ny / static_cast<double>(h))), 0, s->res.ny - 1);
                    moved = true;
                } else if (::PtInRect(&s->slice_rcs[1], pt)) {
                    const int w = (std::max)(1, static_cast<int>(s->slice_rcs[1].right - s->slice_rcs[1].left));
                    const int h = (std::max)(1, static_cast<int>(s->slice_rcs[1].bottom - s->slice_rcs[1].top));
                    s->cfg.slice_x = std::clamp(static_cast<int>(std::floor((mx - s->slice_rcs[1].left) * s->res.nx / static_cast<double>(w))), 0, s->res.nx - 1);
                    s->cfg.slice_z = std::clamp(static_cast<int>(std::floor((my - s->slice_rcs[1].top) * s->res.nz / static_cast<double>(h))), 0, s->res.nz - 1);
                    moved = true;
                } else if (::PtInRect(&s->slice_rcs[2], pt)) {
                    const int w = (std::max)(1, static_cast<int>(s->slice_rcs[2].right - s->slice_rcs[2].left));
                    const int h = (std::max)(1, static_cast<int>(s->slice_rcs[2].bottom - s->slice_rcs[2].top));
                    s->cfg.slice_y = std::clamp(static_cast<int>(std::floor((mx - s->slice_rcs[2].left) * s->res.ny / static_cast<double>(w))), 0, s->res.ny - 1);
                    s->cfg.slice_z = std::clamp(static_cast<int>(std::floor((my - s->slice_rcs[2].top) * s->res.nz / static_cast<double>(h))), 0, s->res.nz - 1);
                    moved = true;
                }
                if (moved) {
                    Helper::recompute(dlg, s);
                }
            };
            s->canvas.attach(dlg, IDC_TM_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_HSCROLL: {
            if (s && !s->syncing) {
                HWND hCtrl = reinterpret_cast<HWND>(lp);
                if (hCtrl == ::GetDlgItem(dlg, IDC_SLD_SLX)) {
                    s->cfg.slice_x = static_cast<int>(::SendMessageW(hCtrl, TBM_GETPOS, 0, 0));
                    Helper::recompute(dlg, s);
                    return TRUE;
                }
                if (hCtrl == ::GetDlgItem(dlg, IDC_SLD_SLY)) {
                    s->cfg.slice_y = static_cast<int>(::SendMessageW(hCtrl, TBM_GETPOS, 0, 0));
                    Helper::recompute(dlg, s);
                    return TRUE;
                }
                if (hCtrl == ::GetDlgItem(dlg, IDC_SLD_SLZ)) {
                    s->cfg.slice_z = static_cast<int>(::SendMessageW(hCtrl, TBM_GETPOS, 0, 0));
                    Helper::recompute(dlg, s);
                    return TRUE;
                }
            }
            break;
        }
        case WM_COMMAND: {
            const WORD id = LOWORD(wp);
            const WORD code = HIWORD(wp);
            if (!s) break;

            if (id == IDC_BTN_TM_BRW) {
                CFileDialog fdlg(
                    TRUE, L"sur", nullptr,
                    OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"3D 层析成像立方体 (*.sur)|*.sur|所有文件 (*.*)|*.*||",
                                      L"3D Tomography Cube (*.sur)|*.sur|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    s->cfg.source_path = std::wstring(fdlg.GetPathName());
                    s->cfg.slice_x = -1; s->cfg.slice_y = -1; s->cfg.slice_z = -1;
                    s->populated_path.clear();
                    ::SetDlgItemTextW(dlg, IDC_EDT_TM_PATH, s->cfg.source_path.c_str());
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_TM_DEMO) {
                std::wstring def = Helper::find_eds_fib(s->samples_dir);
                if (def.empty()) {
                    ::MessageBoxW(dlg,
                                 dlg_detail::tr_ui(L"未找到 samples\\EDS-FIB cube small.sur 样本文件。",
                                                   L"Sample file samples\\EDS-FIB cube small.sur not found."),
                                 dlg_detail::tr_ui(L"载入 EDS-FIB Cube", L"Load EDS-FIB Cube"), MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                s->cfg.source_path = def;
                s->cfg.slice_x = -1; s->cfg.slice_y = -1; s->cfg.slice_z = -1;
                s->populated_path.clear();
                ::SetDlgItemTextW(dlg, IDC_EDT_TM_PATH, def.c_str());
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (code == CBN_SELCHANGE && id == IDC_CMB_TM_CH) {
                const int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_TM_CH, CB_GETCURSEL, 0, 0));
                if (sel >= 0) {
                    s->cfg.active_channel = sel;
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_CHK_MIP) {
                s->cfg.mip_composite = (::IsDlgButtonChecked(dlg, IDC_CHK_MIP) == BST_CHECKED);
                Helper::recompute(dlg, s);
                return TRUE;
            }
            if (code == EN_CHANGE && !s->syncing && id == IDC_EDT_ISO) {
                double vi = s->cfg.iso_thresh_pct;
                if (dlg_detail::parse_double(dlg, IDC_EDT_ISO, vi) && vi >= 1.0 && vi <= 99.0) {
                    s->cfg.iso_thresh_pct = vi;
                    Helper::recompute(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_BTN_TM_EXP) {
                if (!s->res.valid) {
                    ::MessageBoxW(dlg,
                                 dlg_detail::tr_ui(L"当前无有效的层析立方体切片可导出。", L"No valid tomography cube slices to export."),
                                 dlg_detail::tr_ui(L"导出切片 CSV", L"Export Slice CSV"), MB_ICONWARNING | MB_OK);
                    return TRUE;
                }
                CFileDialog fdlg(
                    FALSE, L"csv", L"tomography_slice.csv",
                    OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR,
                    dlg_detail::tr_ui(L"CSV 文件 (*.csv)|*.csv|所有文件 (*.*)|*.*||",
                                      L"CSV Files (*.csv)|*.csv|All Files (*.*)|*.*||"),
                    CWnd::FromHandle(dlg));
                if (fdlg.DoModal() == IDOK) {
                    const std::wstring out_path(fdlg.GetPathName());
                    if (m11::stage22::ExportTomographyCsv(out_path, s->res)) {
                        dlg_detail::ensure_file_utf8_bom(out_path);
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"已成功导出层析立方体正交切片 CSV。",
                                                       L"Successfully exported tomography cube orthogonal slice CSV."),
                                     dlg_detail::tr_ui(L"导出成功", L"Export Succeeded"), MB_ICONINFORMATION | MB_OK);
                    } else {
                        ::MessageBoxW(dlg,
                                     dlg_detail::tr_ui(L"写入 CSV 文件失败。", L"Failed to write CSV file."),
                                     dlg_detail::tr_ui(L"导出失败", L"Export Failed"), MB_ICONERROR | MB_OK);
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->accepted = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"多通道 3D 层析成像立方体切片与元素合成 (Tomography Cube)", 616, 350);
    db.add_groupbox(IDC_GRP_TOMO, 8, 8, 174, 294, L"层析体通道与正交切片控制");

    db.add_label(IDC_LBL_TM_PATH, 16, 24, 158, 12, L"层析立方体文件 (.sur):");
    db.add_edit(IDC_EDT_TM_PATH, 16, 38, 118, 15);
    db.add_button(IDC_BTN_TM_BRW, 136, 38, 38, 15, L"浏览...");
    db.add_button(IDC_BTN_TM_DEMO, 16, 58, 158, 18, L"载入内置 EDS-FIB Cube");

    db.add_label(IDC_LBL_TM_CH, 16, 84, 58, 12, L"元素通道:");
    db.add_combo(IDC_CMB_TM_CH, 76, 82, 98, 90);

    db.add_label(IDC_LBL_SLX, 16, 108, 158, 12, L"X 切片:");
    db.add_trackbar(IDC_SLD_SLX, 14, 120, 162, 18);

    db.add_label(IDC_LBL_SLY, 16, 144, 158, 12, L"Y 切片:");
    db.add_trackbar(IDC_SLD_SLY, 14, 156, 162, 18);

    db.add_label(IDC_LBL_SLZ, 16, 180, 158, 12, L"Z 切片:");
    db.add_trackbar(IDC_SLD_SLZ, 14, 192, 162, 18);

    db.add_label(IDC_LBL_ISO, 16, 220, 86, 12, L"等值面阈值 (%):");
    db.add_edit(IDC_EDT_ISO, 106, 218, 68, 15);

    db.add_checkbox(IDC_CHK_MIP, 16, 242, 158, 14, L"多通道 MIP 合成");
    db.add_button(IDC_BTN_TM_EXP, 16, 268, 158, 20, L"导出切片 CSV...");

    db.add_button(IDOK, 8, 322, 84, 18, L"应用", true, true);
    db.add_button(IDCANCEL, 98, 322, 84, 18, L"取消");
    db.add_static_notify(IDC_TM_CANVAS, 188, 8, 420, 332);

    db.run(dlg_detail::safe_parent_hwnd(pParent), proc, reinterpret_cast<LPARAM>(&st));
    if (st.accepted) {
        ioCfg = st.cfg;
        outRes = st.res;
        return true;
    }
    return false;
}

// ============================================================================
// Stage 23 (BUG-11 + 空间卷积 / FFT 频谱滤波 / 3D 轨迹 GIF 导出)
// ============================================================================

namespace stage23_detail {

inline std::wstring utf8_to_wide_s23(const std::string& s) {
    if (s.empty()) return {};
    int n = ::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

inline std::string wide_to_utf8_s23(const std::wstring& w) {
    if (w.empty()) return {};
    int n = ::WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string s(static_cast<std::size_t>(n), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

inline std::wstring trim_w(std::wstring v) {
    while (!v.empty() && (v.front() == L' ' || v.front() == L'\t' || v.front() == L'\r' || v.front() == L'\n')) {
        v.erase(v.begin());
    }
    while (!v.empty() && (v.back() == L' ' || v.back() == L'\t' || v.back() == L'\r' || v.back() == L'\n')) {
        v.pop_back();
    }
    return v;
}

inline std::vector<std::wstring> split_pipe_w(const std::wstring& s) {
    std::vector<std::wstring> out;
    std::size_t start = 0;
    for (;;) {
        std::size_t pos = s.find(L'|', start);
        if (pos == std::wstring::npos) {
            out.push_back(s.substr(start));
            break;
        }
        out.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    return out;
}

inline std::wstring resolve_exe_dir_s23(const std::wstring& hint = L"") {
    if (!hint.empty()) return hint;
    std::wstring d = mt::portable_exe_dir();
    return d.empty() ? L"." : d;
}

inline std::wstring resolve_spatial_filter_dir() {
    const std::wstring exe = mt::portable_exe_dir();
    const std::vector<std::wstring> cands = {
        exe.empty() ? L"" : (exe + L"\\assets\\SpatialFilter"),
        exe.empty() ? L"" : (exe + L"\\..\\assets\\SpatialFilter"),
        exe.empty() ? L"" : (exe + L"\\..\\..\\portable_app\\assets\\SpatialFilter"),
        L"assets\\SpatialFilter",
        L"portable_app\\assets\\SpatialFilter"
    };
    for (const auto& d : cands) {
        if (d.empty()) continue;
        DWORD a = ::GetFileAttributesW(d.c_str());
        if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) return d;
    }
    return {};
}

inline bool read_utf8_lines(const std::wstring& path, std::vector<std::wstring>& outLines) {
    outLines.clear();
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return false;
    std::string raw;
    char buf[4096];
    for (;;) {
        const std::size_t nr = std::fread(buf, 1, sizeof(buf), fp);
        if (nr == 0) break;
        raw.append(buf, nr);
    }
    std::fclose(fp);
    if (raw.size() >= 3 &&
        static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB &&
        static_cast<unsigned char>(raw[2]) == 0xBF) {
        raw.erase(0, 3);
    }
    std::size_t start = 0;
    while (start <= raw.size()) {
        std::size_t nl = raw.find('\n', start);
        std::string line = (nl == std::string::npos) ? raw.substr(start) : raw.substr(start, nl - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        outLines.push_back(utf8_to_wide_s23(line));
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return true;
}

inline bool write_utf8_text(const std::wstring& path, const std::wstring& text) {
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    std::fwrite(bom, 1, 3, fp);
    std::string utf8 = wide_to_utf8_s23(text);
    if (!utf8.empty()) std::fwrite(utf8.data(), 1, utf8.size(), fp);
    std::fclose(fp);
    return true;
}

inline int classify_sample_discipline(const mt::SampleDescriptor& s) {
    std::wstring low = s.label + L" " + s.path;
    for (wchar_t& c : low) c = static_cast<wchar_t>(std::towlower(c));
    if (s.is_synth || low.find(L"calib") != std::wstring::npos ||
        low.find(L"hyper") != std::wstring::npos || low.find(L"raman") != std::wstring::npos ||
        low.find(L"coloc") != std::wstring::npos) {
        return 7; // 高光谱、共定位与校准
    }
    if (low.find(L"sem") != std::wstring::npos || low.find(L"tomo") != std::wstring::npos ||
        low.find(L"eds") != std::wstring::npos || low.find(L"fib") != std::wstring::npos) {
        return 4; // 电子显微 SEM 3D / 层析
    }
    if (low.find(L"afm") != std::wstring::npos || low.find(L".spm") != std::wstring::npos ||
        low.find(L"force") != std::wstring::npos || low.find(L"fiber") != std::wstring::npos ||
        low.find(L"spip") != std::wstring::npos) {
        return 3; // 原子力显微 SPM / 力学纤维
    }
    if (low.find(L"vlsi") != std::wstring::npos || low.find(L"step") != std::wstring::npos ||
        low.find(L"trench") != std::wstring::npos || low.find(L".opd") != std::wstring::npos ||
        low.find(L".vk4") != std::wstring::npos || low.find(L"mems") != std::wstring::npos) {
        return 2; // 光学干涉与台阶 MEMS
    }
    if (low.find(L"blade") != std::wstring::npos || low.find(L"turbine") != std::wstring::npos ||
        low.find(L"lead") != std::wstring::npos || low.find(L"twist") != std::wstring::npos ||
        low.find(L"motif") != std::wstring::npos || low.find(L".pro") != std::wstring::npos) {
        return 5; // 轮廓沟纹、导程与 CAD 比对
    }
    if (low.find(L"grain") != std::wstring::npos || low.find(L"particle") != std::wstring::npos ||
        low.find(L"pore") != std::wstring::npos || low.find(L"stitch") != std::wstring::npos ||
        low.find(L"batch") != std::wstring::npos) {
        return 6; // 颗粒孔隙与多样本 SPC 拼接
    }
    return 1; // 表面形貌与 ISO 粗糙度
}

inline const wchar_t* discipline_name(int idx) {
    switch (idx) {
    case 1: return dlg_detail::tr_ui(L"1. 表面形貌与 ISO 粗糙度", L"1. Surface Topography & ISO Roughness");
    case 2: return dlg_detail::tr_ui(L"2. 光学干涉与台阶 MEMS", L"2. Optical Interferometry & Step MEMS");
    case 3: return dlg_detail::tr_ui(L"3. 原子力显微 SPM / 力学纤维", L"3. AFM / SPM & Force-Fiber");
    case 4: return dlg_detail::tr_ui(L"4. 电子显微 SEM 3D / 层析", L"4. SEM 3D & Tomography");
    case 5: return dlg_detail::tr_ui(L"5. 轮廓沟纹、导程与 CAD 比对", L"5. Motif, Lead/Twist & CAD Compare");
    case 6: return dlg_detail::tr_ui(L"6. 颗粒孔隙与多样本 SPC 拼接", L"6. Particles, Pores, SPC & Stitching");
    case 7: return dlg_detail::tr_ui(L"7. 高光谱拉曼、共定位与校准", L"7. Hyperspectral, Colocalization & Calib.");
    default: return dlg_detail::tr_ui(L"0. 全部学科与示例库", L"0. All Disciplines & Samples");
    }
}

} // namespace stage23_detail

// ----------------------------------------------------------------------------
// A. SmartFlow 管理器对话框 (portable_smartflows.ini: 运行 / 删除 / 保存当前)
// ----------------------------------------------------------------------------
struct SmartFlowItem {
    std::wstring name;
    std::wstring desc;
    std::vector<mt::OpRecord> ops;
};

enum class SmartFlowAction {
    None = 0,
    Run = 1,
    Delete = 2,
    SaveCurrent = 3
};

struct SmartFlowManagerResult {
    SmartFlowAction action = SmartFlowAction::None;
    std::wstring selected_name;
    std::vector<mt::OpRecord> selected_ops;
};

inline std::vector<SmartFlowItem> BuildDefaultSmartFlows() {
    std::vector<SmartFlowItem> items;
    {
        SmartFlowItem f;
        f.name = dlg_detail::tr_ui(L"ISO 25178 粗糙度标准校平与滤波", L"ISO 25178 Standard Level & Roughness Filter");
        f.desc = dlg_detail::tr_ui(L"最小二乘平面 (LSPL) -> ISO 16610 高斯高通 λc=80 µm",
                                   L"Least-Squares Plane (LSPL) -> ISO 16610 Gaussian High-Pass λc=80 µm");
        mt::OpRecord op1; op1.op_id = "level_plane"; op1.flag1 = true;
        mt::OpRecord op2; op2.op_id = "iso_gaussian_r"; op2.cutoff_um = 80.0;
        f.ops = { op1, op2 };
        items.push_back(std::move(f));
    }
    {
        SmartFlowItem f;
        f.name = dlg_detail::tr_ui(L"台阶/微沟槽稳健去噪与拉平", L"Step / Micro-Trench Robust Denoise & Level");
        f.desc = dlg_detail::tr_ui(L"局部最小区域平面 (MZPL) -> 离群点 σ=2.5 剔除并自动填补 NMP",
                                   L"Minimum-Zone Plane (MZPL) -> Outlier Removal σ=2.5 + Auto Fill NMP");
        mt::OpRecord op1; op1.op_id = "level_mzpl"; op1.flag1 = true;
        mt::OpRecord op2; op2.op_id = "outliers_remove"; op2.p1 = 2.5; op2.p2 = 75.0; op2.flag1 = true;
        f.ops = { op1, op2 };
        items.push_back(std::move(f));
    }
    {
        SmartFlowItem f;
        f.name = dlg_detail::tr_ui(L"颗粒与晶界定量前处理链路", L"Particle & Grain Boundary Pre-Processing Chain");
        f.desc = dlg_detail::tr_ui(L"二次曲面去形 -> 3x3 中值去噪 -> 最小谷底归零",
                                   L"Poly2 Form Removal -> 3x3 Median Denoise -> Zero Z Min");
        mt::OpRecord op1; op1.op_id = "form_poly2";
        mt::OpRecord op2; op2.op_id = "spatial_median_3";
        mt::OpRecord op3; op3.op_id = "z_zero_min";
        f.ops = { op1, op2, op3 };
        items.push_back(std::move(f));
    }
    return items;
}

inline std::wstring ResolveSmartFlowsIniPath(const std::wstring& exeDir = L"") {
    return stage23_detail::resolve_exe_dir_s23(exeDir) + L"\\portable_smartflows.ini";
}

inline bool SaveSmartFlowsIni(const std::wstring& exeDir, const std::vector<SmartFlowItem>& items) {
    std::wostringstream oss;
    oss << L"[Meta]\r\nCount=" << items.size() << L"\r\n\r\n";
    for (std::size_t i = 0; i < items.size(); ++i) {
        const auto& it = items[i];
        oss << L"[Flow_" << i << L"]\r\n";
        oss << L"Name=" << it.name << L"\r\n";
        oss << L"Desc=" << it.desc << L"\r\n";
        oss << L"OpCount=" << it.ops.size() << L"\r\n";
        for (std::size_t j = 0; j < it.ops.size(); ++j) {
            const auto& op = it.ops[j];
            oss << L"Op" << j << L"="
                << stage23_detail::utf8_to_wide_s23(op.op_id) << L"|"
                << op.cutoff_um << L"|"
                << op.p1 << L"|"
                << op.p2 << L"|"
                << op.p3 << L"|"
                << op.aux_p1 << L"|"
                << (op.flag1 ? 1 : 0) << L"\r\n";
        }
        oss << L"\r\n";
    }
    return stage23_detail::write_utf8_text(ResolveSmartFlowsIniPath(exeDir), oss.str());
}

inline std::vector<SmartFlowItem> LoadSmartFlowsIni(const std::wstring& exeDir) {
    std::vector<std::wstring> lines;
    const std::wstring path = ResolveSmartFlowsIniPath(exeDir);
    if (!stage23_detail::read_utf8_lines(path, lines)) {
        auto defs = BuildDefaultSmartFlows();
        SaveSmartFlowsIni(exeDir, defs);
        return defs;
    }

    std::vector<SmartFlowItem> items;
    SmartFlowItem cur;
    bool in_flow = false;
    auto flush = [&]() {
        if (in_flow && !cur.name.empty()) {
            items.push_back(std::move(cur));
        }
        cur = SmartFlowItem{};
        in_flow = false;
    };
    for (const auto& raw : lines) {
        std::wstring ln = stage23_detail::trim_w(raw);
        if (ln.empty() || ln.front() == L';' || ln.front() == L'#') continue;
        if (ln.front() == L'[' && ln.back() == L']') {
            std::wstring sec = ln.substr(1, ln.size() - 2);
            if (sec.rfind(L"Flow_", 0) == 0) {
                flush();
                in_flow = true;
            } else {
                flush();
            }
            continue;
        }
        if (!in_flow) continue;
        std::size_t eq = ln.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring key = stage23_detail::trim_w(ln.substr(0, eq));
        std::wstring val = stage23_detail::trim_w(ln.substr(eq + 1));
        if (key == L"Name") cur.name = val;
        else if (key == L"Desc") cur.desc = val;
        else if (key.rfind(L"Op", 0) == 0 && key != L"OpCount") {
            auto parts = stage23_detail::split_pipe_w(val);
            if (!parts.empty() && !parts[0].empty()) {
                mt::OpRecord op;
                op.op_id = stage23_detail::wide_to_utf8_s23(parts[0]);
                if (parts.size() > 1) op.cutoff_um = std::wcstod(parts[1].c_str(), nullptr);
                if (parts.size() > 2) op.p1 = std::wcstod(parts[2].c_str(), nullptr);
                if (parts.size() > 3) op.p2 = std::wcstod(parts[3].c_str(), nullptr);
                if (parts.size() > 4) op.p3 = std::wcstod(parts[4].c_str(), nullptr);
                if (parts.size() > 5) op.aux_p1 = std::wcstod(parts[5].c_str(), nullptr);
                if (parts.size() > 6) op.flag1 = (std::wcstol(parts[6].c_str(), nullptr, 10) != 0);
                cur.ops.push_back(std::move(op));
            }
        }
    }
    flush();
    if (items.empty()) {
        items = BuildDefaultSmartFlows();
    }
    return items;
}

inline bool ShowSmartFlowManagerDlg(
    dlg_detail::ParentArg pParent,
    const std::wstring& exeDir,
    const std::vector<mt::OpRecord>& curOps,
    SmartFlowManagerResult& outResult
) {
    enum {
        IDC_GRP_LIST  = 101,
        IDC_LST_FLOWS = 102,
        IDC_EDT_DET   = 103,
        IDC_GRP_SAVE  = 104,
        IDC_LBL_NAME  = 105,
        IDC_EDT_NAME  = 106,
        IDC_BTN_SAVE  = 107,
        IDC_BTN_DEL   = 108,
        IDC_BTN_RUN   = 109
    };

    outResult = SmartFlowManagerResult{};
    struct State {
        std::wstring exe_dir;
        const std::vector<mt::OpRecord>* cur_ops;
        std::vector<SmartFlowItem> items;
        SmartFlowManagerResult* out;
        bool ok = false;
    } st{ stage23_detail::resolve_exe_dir_s23(exeDir), &curOps, LoadSmartFlowsIni(exeDir), &outResult };

    struct Helper {
        static std::wstring tr_flow_text(const std::wstring& s) {
            if (!m11::i18n::IsEnglish()) return s;
            if (s == L"ISO 25178 粗糙度标准校平与滤波") return L"ISO 25178 Standard Level & Roughness Filter";
            if (s == L"最小二乘平面 (LSPL) -> ISO 16610 高斯高通 λc=80 µm") return L"Least-Squares Plane (LSPL) -> ISO 16610 Gaussian High-Pass λc=80 µm";
            if (s == L"台阶/微沟槽稳健去噪与拉平") return L"Step / Micro-Trench Robust Denoise & Level";
            if (s == L"局部最小区域平面 (MZPL) -> 离群点 σ=2.5 剔除并自动填补 NMP") return L"Minimum-Zone Plane (MZPL) -> Outlier Removal σ=2.5 + Auto Fill NMP";
            if (s == L"颗粒与晶界定量前处理链路") return L"Particle & Grain Boundary Pre-Processing Chain";
            if (s == L"二次曲面去形 -> 3x3 中值去噪 -> 最小谷底归零") return L"Poly2 Form Removal -> 3x3 Median Denoise -> Zero Z Min";
            return std::wstring(dlg_detail::translate_ui_if_en(s.c_str()));
        }
        static void populate_list(HWND dlg, State* s, int sel = 0) {
            HWND lst = ::GetDlgItem(dlg, IDC_LST_FLOWS);
            ::SendMessageW(lst, LB_RESETCONTENT, 0, 0);
            for (const auto& it : s->items) {
                wchar_t row[220]{};
                std::swprintf(row, 220, dlg_detail::tr_ui(L"%s  (%zu 算子)", L"%s  (%zu ops)"),
                              tr_flow_text(it.name).c_str(), it.ops.size());
                ::SendMessageW(lst, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(row));
            }
            if (!s->items.empty()) {
                sel = (std::clamp)(sel, 0, static_cast<int>(s->items.size()) - 1);
                ::SendMessageW(lst, LB_SETCURSEL, static_cast<WPARAM>(sel), 0);
            }
            show_details(dlg, s);
        }
        static void show_details(HWND dlg, State* s) {
            int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_FLOWS, LB_GETCURSEL, 0, 0));
            if (sel < 0 || sel >= static_cast<int>(s->items.size())) {
                ::SetDlgItemTextW(dlg, IDC_EDT_DET,
                                  dlg_detail::tr_ui(L"(未选中 SmartFlow 流程)", L"(No SmartFlow selected)"));
                return;
            }
            const auto& it = s->items[static_cast<std::size_t>(sel)];
            std::wostringstream oss;
            oss << dlg_detail::tr_ui(L"流程名称: ", L"Flow Name: ") << tr_flow_text(it.name) << L"\r\n";
            if (!it.desc.empty()) oss << dlg_detail::tr_ui(L"说明: ", L"Description: ") << tr_flow_text(it.desc) << L"\r\n";
            oss << dlg_detail::tr_ui(L"算子步骤 (", L"Operator Steps (") << it.ops.size() << L"):\r\n";
            for (std::size_t i = 0; i < it.ops.size(); ++i) {
                const auto& op = it.ops[i];
                oss << L"  " << (i + 1) << L". " << stage23_detail::utf8_to_wide_s23(op.op_id)
                    << L"  (λc=" << op.cutoff_um << L", p1=" << op.p1 << L", p2=" << op.p2 << L")\r\n";
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_DET, oss.str().c_str());
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            wchar_t def_name[96]{};
            std::swprintf(def_name, 96, dlg_detail::tr_ui(L"自定义流程 (%zu 个算子)", L"Custom Flow (%zu ops)"), s->cur_ops->size());
            ::SetDlgItemTextW(dlg, IDC_EDT_NAME, def_name);
            ::EnableWindow(::GetDlgItem(dlg, IDC_BTN_SAVE), s->cur_ops->empty() ? FALSE : TRUE);
            Helper::populate_list(dlg, s, 0);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_LST_FLOWS && code == LBN_SELCHANGE) {
                Helper::show_details(dlg, s);
                return TRUE;
            }
            if ((id == IDC_LST_FLOWS && code == LBN_DBLCLK) || id == IDC_BTN_RUN || id == IDOK) {
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_FLOWS, LB_GETCURSEL, 0, 0));
                if (sel < 0 || sel >= static_cast<int>(s->items.size())) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请先在列表中选择一个 SmartFlow 算子流程。",
                                                                L"Please select a SmartFlow operator chain from the list first."));
                    return TRUE;
                }
                const auto& it = s->items[static_cast<std::size_t>(sel)];
                s->out->action = SmartFlowAction::Run;
                s->out->selected_name = it.name;
                s->out->selected_ops = it.ops;
                s->ok = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDC_BTN_DEL) {
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_FLOWS, LB_GETCURSEL, 0, 0));
                if (sel < 0 || sel >= static_cast<int>(s->items.size())) return TRUE;
                s->items.erase(s->items.begin() + sel);
                SaveSmartFlowsIni(s->exe_dir, s->items);
                Helper::populate_list(dlg, s, sel);
                return TRUE;
            }
            if (id == IDC_BTN_SAVE) {
                if (s->cur_ops->empty()) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"当前文档算子链为空，无法保存。",
                                                                L"Current document operator chain is empty and cannot be saved."));
                    return TRUE;
                }
                std::wstring nm = stage23_detail::trim_w(dlg_detail::get_dlg_text(dlg, IDC_EDT_NAME));
                if (nm.empty()) nm = dlg_detail::tr_ui(L"未命名 SmartFlow", L"Untitled SmartFlow");
                SmartFlowItem ni;
                ni.name = nm;
                std::wostringstream desc;
                desc << dlg_detail::tr_ui(L"保存自当前分析链 (", L"Saved from current analysis chain (")
                     << s->cur_ops->size() << dlg_detail::tr_ui(L" 步)", L" steps)");
                ni.desc = desc.str();
                ni.ops = *s->cur_ops;
                s->items.insert(s->items.begin(), std::move(ni));
                SaveSmartFlowsIni(s->exe_dir, s->items);
                Helper::populate_list(dlg, s, 0);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"SmartFlow 智能批处理流程管理器", 430, 276);
    db.add_groupbox(IDC_GRP_LIST, 10, 8, 410, 182, L"已保存分析流程 (portable_smartflows.ini)");
    db.add_listbox(IDC_LST_FLOWS, 18, 22, 198, 160);
    db.add_multiline_readonly_edit(IDC_EDT_DET, 224, 22, 188, 160);

    db.add_groupbox(IDC_GRP_SAVE, 10, 196, 410, 44, L"将当前算子链路另存为 SmartFlow");
    db.add_label(IDC_LBL_NAME, 18, 214, 52, 12, L"方案名称:");
    db.add_edit(IDC_EDT_NAME, 72, 211, 212, 16);
    db.add_button(IDC_BTN_SAVE, 290, 210, 122, 18, L"保存当前链路到列表");

    db.add_button(IDC_BTN_DEL, 10, 248, 88, 18, L"删除选中流程");
    db.add_button(IDOK,        240, 248, 114, 18, L"运行选中流程", true, true);
    db.add_button(IDCANCEL,    360, 248, 60, 18, L"关闭");

    db.run(pParent.hwnd, proc, reinterpret_cast<LPARAM>(&st));
    return st.ok;
}

// ----------------------------------------------------------------------------
// B. 全局算子与首选项设置对话框 (portable_prefs.ini)
// ----------------------------------------------------------------------------
struct GlobalOpPrefs {
    double default_lambda_c_um = 80.0;
    double robust_lut_low_pct = 1.0;
    double robust_lut_high_pct = 99.0;
    int default_palette = 0;
    bool auto_fill_nmp = true;
    double watershed_pruning_pct = 10.0;
};

inline std::wstring ResolveGlobalPrefsIniPath(const std::wstring& iniOrExeDir = L"") {
    if (!iniOrExeDir.empty()) {
        if (iniOrExeDir.size() >= 4) {
            std::wstring tail = iniOrExeDir.substr(iniOrExeDir.size() - 4);
            for (wchar_t& c : tail) c = static_cast<wchar_t>(std::towlower(c));
            if (tail == L".ini") return iniOrExeDir;
        }
        return iniOrExeDir + L"\\portable_prefs.ini";
    }
    return stage23_detail::resolve_exe_dir_s23() + L"\\portable_prefs.ini";
}

inline GlobalOpPrefs LoadGlobalOpPrefs(const std::wstring& iniPath = L"") {
    GlobalOpPrefs p;
    std::vector<std::wstring> lines;
    const std::wstring path = ResolveGlobalPrefsIniPath(iniPath);
    if (!stage23_detail::read_utf8_lines(path, lines)) return p;
    for (const auto& raw : lines) {
        std::wstring ln = stage23_detail::trim_w(raw);
        if (ln.empty() || ln.front() == L'[' || ln.front() == L';' || ln.front() == L'#') continue;
        std::size_t eq = ln.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring k = stage23_detail::trim_w(ln.substr(0, eq));
        std::wstring v = stage23_detail::trim_w(ln.substr(eq + 1));
        if (k == L"DefaultLambdaCUm") p.default_lambda_c_um = (std::clamp)(std::wcstod(v.c_str(), nullptr), 0.1, 10000.0);
        else if (k == L"RobustLutLowPct") p.robust_lut_low_pct = (std::clamp)(std::wcstod(v.c_str(), nullptr), 0.0, 49.0);
        else if (k == L"RobustLutHighPct") p.robust_lut_high_pct = (std::clamp)(std::wcstod(v.c_str(), nullptr), 51.0, 100.0);
        else if (k == L"DefaultPalette") p.default_palette = (std::clamp)(static_cast<int>(std::wcstol(v.c_str(), nullptr, 10)), 0, m11::lut::kPaletteCount - 1);
        else if (k == L"AutoFillNmp") p.auto_fill_nmp = (std::wcstol(v.c_str(), nullptr, 10) != 0);
        else if (k == L"WatershedPruningPct") p.watershed_pruning_pct = (std::clamp)(std::wcstod(v.c_str(), nullptr), 0.0, 50.0);
    }
    return p;
}

inline bool SaveGlobalOpPrefs(const std::wstring& iniPath, const GlobalOpPrefs& p) {
    std::wostringstream oss;
    oss << L"[GlobalPreferences]\r\n";
    oss << L"DefaultLambdaCUm=" << p.default_lambda_c_um << L"\r\n";
    oss << L"RobustLutLowPct=" << p.robust_lut_low_pct << L"\r\n";
    oss << L"RobustLutHighPct=" << p.robust_lut_high_pct << L"\r\n";
    oss << L"DefaultPalette=" << p.default_palette << L"\r\n";
    oss << L"AutoFillNmp=" << (p.auto_fill_nmp ? 1 : 0) << L"\r\n";
    oss << L"WatershedPruningPct=" << p.watershed_pruning_pct << L"\r\n";
    return stage23_detail::write_utf8_text(ResolveGlobalPrefsIniPath(iniPath), oss.str());
}

inline bool ShowGlobalOpPrefsDlg(dlg_detail::ParentArg pParent, GlobalOpPrefs& ioPrefs, const std::wstring& iniPath = L"") {
    enum {
        IDC_GRP_FILT  = 101,
        IDC_LBL_LC    = 102,
        IDC_EDT_LC    = 103,
        IDC_PRE_25    = 104,
        IDC_PRE_80    = 105,
        IDC_PRE_250   = 106,
        IDC_GRP_LUT   = 107,
        IDC_LBL_PLO   = 108,
        IDC_EDT_PLO   = 109,
        IDC_LBL_PHI   = 110,
        IDC_EDT_PHI   = 111,
        IDC_BTN_P199  = 112,
        IDC_LBL_PAL   = 113,
        IDC_CMB_PAL   = 114,
        IDC_GRP_ALG   = 115,
        IDC_CHK_NMP   = 116,
        IDC_LBL_PRUNE = 117,
        IDC_EDT_PRUNE = 118,
        IDC_LBL_INI   = 119
    };

    struct State {
        GlobalOpPrefs* p;
        std::wstring ini;
    } st{ &ioPrefs, ResolveGlobalPrefsIniPath(iniPath) };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));
            dlg_detail::set_dlg_num(dlg, IDC_EDT_LC, s->p->default_lambda_c_um, 2);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_PLO, s->p->robust_lut_low_pct, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_PHI, s->p->robust_lut_high_pct, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_PRUNE, s->p->watershed_pruning_pct, 1);
            ::CheckDlgButton(dlg, IDC_CHK_NMP, s->p->auto_fill_nmp ? BST_CHECKED : BST_UNCHECKED);

            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_PAL);
            const bool en_ui = m11::i18n::IsEnglish();
            for (int i = 0; i < m11::lut::kPaletteCount; ++i) {
                std::wstring item = std::to_wstring(i) + L": " + m11::lut::GetPaletteName(i, en_ui);
                ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
            }
            ::SendMessageW(cmb, CB_SETCURSEL, static_cast<WPARAM>((std::clamp)(s->p->default_palette, 0, m11::lut::kPaletteCount - 1)), 0);

            std::wstring hint = std::wstring(dlg_detail::tr_ui(L"配置文件: ", L"Config File: ")) + s->ini;
            ::SetDlgItemTextW(dlg, IDC_LBL_INI, hint.c_str());
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            if (!s) break;
            if (id == IDC_PRE_25) { dlg_detail::set_dlg_num(dlg, IDC_EDT_LC, 25.0, 1); return TRUE; }
            if (id == IDC_PRE_80) { dlg_detail::set_dlg_num(dlg, IDC_EDT_LC, 80.0, 1); return TRUE; }
            if (id == IDC_PRE_250) { dlg_detail::set_dlg_num(dlg, IDC_EDT_LC, 250.0, 1); return TRUE; }
            if (id == IDC_BTN_P199) {
                dlg_detail::set_dlg_num(dlg, IDC_EDT_PLO, 1.0, 1);
                dlg_detail::set_dlg_num(dlg, IDC_EDT_PHI, 99.0, 1);
                return TRUE;
            }
            if (id == IDOK) {
                double lc = 80.0, plo = 1.0, phi = 99.0, prune = 10.0;
                if (!dlg_detail::parse_double(dlg, IDC_EDT_LC, lc) || lc <= 0.0 || lc > 10000.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"默认滤波截止波长 λc 需在 (0, 10000] µm。",
                                                                L"Default cutoff wavelength λc must be in (0, 10000] µm."));
                    return TRUE;
                }
                if (!dlg_detail::parse_double(dlg, IDC_EDT_PLO, plo) || !dlg_detail::parse_double(dlg, IDC_EDT_PHI, phi) ||
                    plo < 0.0 || phi > 100.0 || phi <= plo) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"鲁棒分位色阶需满足 0 <= P_low < P_high <= 100。",
                                                                L"Robust percentile LUT must satisfy 0 <= P_low < P_high <= 100."));
                    return TRUE;
                }
                if (!dlg_detail::parse_double(dlg, IDC_EDT_PRUNE, prune) || prune < 0.0 || prune > 50.0) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"分水岭剪枝阈值需在 0 ~ 50% 之间。",
                                                                L"Watershed pruning threshold must be between 0 and 50%."));
                    return TRUE;
                }
                int pal = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PAL, CB_GETCURSEL, 0, 0));
                s->p->default_lambda_c_um = lc;
                s->p->robust_lut_low_pct = plo;
                s->p->robust_lut_high_pct = phi;
                s->p->default_palette = (std::clamp)(pal, 0, m11::lut::kPaletteCount - 1);
                s->p->auto_fill_nmp = (::IsDlgButtonChecked(dlg, IDC_CHK_NMP) == BST_CHECKED);
                s->p->watershed_pruning_pct = prune;
                SaveGlobalOpPrefs(s->ini, *s->p);
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"全局算子默认参数与渲染首选项", 304, 240);
    db.add_groupbox(IDC_GRP_FILT, 10, 8, 284, 42, L"ISO 16610 默认截止波长 λc");
    db.add_label(IDC_LBL_LC, 20, 25, 68, 12, L"默认 λc (µm):");
    db.add_edit(IDC_EDT_LC,  90, 22, 60, 15);
    db.add_button(IDC_PRE_25,  158, 22, 36, 15, L"25");
    db.add_button(IDC_PRE_80,  198, 22, 36, 15, L"80");
    db.add_button(IDC_PRE_250, 238, 22, 44, 15, L"250");

    db.add_groupbox(IDC_GRP_LUT, 10, 56, 284, 68, L"伪彩 LUT 分位色阶与默认调色板");
    db.add_label(IDC_LBL_PLO, 20, 73, 48, 12, L"下分位 %:");
    db.add_edit(IDC_EDT_PLO,  70, 70, 40, 15);
    db.add_label(IDC_LBL_PHI, 118, 73, 48, 12, L"上分位 %:");
    db.add_edit(IDC_EDT_PHI,  168, 70, 40, 15);
    db.add_button(IDC_BTN_P199, 214, 70, 70, 15, L"推荐 P1%~P99%");
    db.add_label(IDC_LBL_PAL, 20, 96, 68, 12, L"默认调色板:");
    db.add_combo(IDC_CMB_PAL, 90, 93, 194, 96);

    db.add_groupbox(IDC_GRP_ALG, 10, 130, 284, 60, L"空白点修复与分水岭颗粒分割");
    db.add_checkbox(IDC_CHK_NMP, 20, 145, 260, 13, L"剔除离群点后自动启用拉普拉斯谐波填补 NMP", true);
    db.add_label(IDC_LBL_PRUNE, 20, 166, 134, 12, L"分水岭 Wolf 剪枝合并阈值 (%):");
    db.add_edit(IDC_EDT_PRUNE, 158, 163, 56, 15);

    db.add_label(IDC_LBL_INI, 10, 196, 284, 12, L"配置文件: portable_prefs.ini", SS_ENDELLIPSIS | SS_NOPREFIX);
    db.add_button(IDOK,     176, 214, 56, 18, L"保存应用", true, true);
    db.add_button(IDCANCEL, 238, 214, 56, 18, L"取消");

    return db.run(pParent.hwnd, proc, reinterpret_cast<LPARAM>(&st)) == IDOK;
}

// ----------------------------------------------------------------------------
// C. 7 大学科示例数据浏览器对话框 (Examples Browser)
// ----------------------------------------------------------------------------
inline bool ShowExamplesBrowserDlg(
    dlg_detail::ParentArg pParent,
    const std::vector<mt::SampleDescriptor>& samples,
    std::wstring& outSelectedPath,
    int* outSynthKind = nullptr
) {
    enum {
        IDC_GRP_DISC  = 101,
        IDC_LST_DISC  = 102,
        IDC_GRP_SAMP  = 103,
        IDC_LST_SAMP  = 104,
        IDC_EDT_INFO  = 105,
        IDC_CANVAS    = 106
    };

    struct State {
        std::vector<mt::SampleDescriptor> all_samples;
        std::vector<int> filtered_indices;
        int cur_disc = 0; // 0 = All, 1..7 = 7 disciplines
        std::wstring sel_path;
        int sel_synth = -1;
        bool ok = false;
        dlg_detail::OwnerCanvasCtrl canvas;
    } st;

    st.all_samples = samples;
    if (st.all_samples.empty()) {
        mt::discover_samples(L"", st.all_samples);
    }

    struct Helper {
        static void refresh_samples(HWND dlg, State* s) {
            s->filtered_indices.clear();
            HWND lst = ::GetDlgItem(dlg, IDC_LST_SAMP);
            ::SendMessageW(lst, LB_RESETCONTENT, 0, 0);
            for (int i = 0; i < static_cast<int>(s->all_samples.size()); ++i) {
                const auto& sp = s->all_samples[static_cast<std::size_t>(i)];
                const int disc = stage23_detail::classify_sample_discipline(sp);
                if (s->cur_disc == 0 || s->cur_disc == disc) {
                    s->filtered_indices.push_back(i);
                    wchar_t row[260]{};
                    std::swprintf(row, 260, dlg_detail::tr_ui(L"[学科 %d]  %s", L"[Disc. %d]  %s"),
                                  disc, dlg_detail::translate_ui_if_en(sp.label.c_str()));
                    ::SendMessageW(lst, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(row));
                }
            }
            if (!s->filtered_indices.empty()) {
                ::SendMessageW(lst, LB_SETCURSEL, 0, 0);
            }
            update_selection_info(dlg, s);
            s->canvas.invalidate();
        }
        static const mt::SampleDescriptor* current_sample(HWND dlg, const State* s) {
            int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_SAMP, LB_GETCURSEL, 0, 0));
            if (sel < 0 || sel >= static_cast<int>(s->filtered_indices.size())) return nullptr;
            return &s->all_samples[static_cast<std::size_t>(s->filtered_indices[static_cast<std::size_t>(sel)])];
        }
        static void update_selection_info(HWND dlg, const State* s) {
            const auto* sp = current_sample(dlg, s);
            if (!sp) {
                ::SetDlgItemTextW(dlg, IDC_EDT_INFO,
                                  dlg_detail::tr_ui(L"该学科分组下暂无样本文件。",
                                                    L"No sample files available in this discipline group."));
                return;
            }
            const int disc = stage23_detail::classify_sample_discipline(*sp);
            std::wostringstream oss;
            oss << dlg_detail::tr_ui(L"样本标签: ", L"Sample Label: ")
                << dlg_detail::translate_ui_if_en(sp->label.c_str()) << L"\r\n";
            oss << dlg_detail::tr_ui(L"所属学科: ", L"Discipline: ")
                << stage23_detail::discipline_name(disc) << L"\r\n";
            if (sp->is_synth) {
                oss << dlg_detail::tr_ui(L"来源类型: 内置纯 C++ 校准合成表面 (SynthKind=",
                                         L"Source: Built-in Native C++ Calibration Surface (SynthKind=")
                    << sp->synth_kind << L")\r\n";
            } else {
                WIN32_FILE_ATTRIBUTE_DATA fad{};
                double kb = 0.0;
                if (::GetFileAttributesExW(sp->path.c_str(), GetFileExInfoStandard, &fad)) {
                    const ULONGLONG sz = (static_cast<ULONGLONG>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
                    kb = static_cast<double>(sz) / 1024.0;
                }
                oss << dlg_detail::tr_ui(L"文件路径: ", L"File Path: ") << sp->path << L"\r\n";
                oss << dlg_detail::tr_ui(L"文件大小: ", L"File Size: ") << kb << L" KB\r\n";
            }
            ::SetDlgItemTextW(dlg, IDC_EDT_INFO, oss.str().c_str());
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            HWND ld = ::GetDlgItem(dlg, IDC_LST_DISC);
            for (int d = 0; d <= 7; ++d) {
                int cnt = 0;
                for (const auto& sp : s->all_samples) {
                    if (d == 0 || stage23_detail::classify_sample_discipline(sp) == d) ++cnt;
                }
                wchar_t buf[128]{};
                std::swprintf(buf, 128, L"%s (%d)", stage23_detail::discipline_name(d), cnt);
                ::SendMessageW(ld, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(buf));
            }
            ::SendMessageW(ld, LB_SETCURSEL, 0, 0);

            s->canvas.on_paint = [dlg, s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dib.fill_rect(0, 0, cw, ch, dlg_detail::DibSurface::rgb(248, 250, 252));
                const auto* sp = Helper::current_sample(dlg, s);
                if (!sp) return;
                if (sp->is_synth) {
                    mt::StudiableGrid g = mt::generate_synthetic(sp->synth_kind);
                    dlg_detail::draw_grid_tile_to_dib(dib, g, 4, 4, cw - 8, ch - 8,
                                                      dlg_detail::translate_ui_if_en(sp->label.c_str()), L"µm", hf, dpi, 0);
                } else {
                    const int disc = stage23_detail::classify_sample_discipline(*sp);
                    dib.draw_rect_outline(4, 4, cw - 8, ch - 8, dlg_detail::DibSurface::rgb(203, 213, 225));
                    dib.fill_rect(4, 4, cw - 8, static_cast<int>(std::llround(22.0 * dpi)), dlg_detail::DibSurface::rgb(14, 99, 119));
                    HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                    ::SetBkMode(dib.mem_dc, TRANSPARENT);
                    ::SetTextColor(dib.mem_dc, RGB(255, 255, 255));
                    RECT hr{ 10, 4, cw - 10, 4 + static_cast<int>(std::llround(22.0 * dpi)) };
                    ::DrawTextW(dib.mem_dc, stage23_detail::discipline_name(disc), -1, &hr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                    ::SetTextColor(dib.mem_dc, RGB(30, 41, 59));
                    RECT br{ 12, 34, cw - 12, ch - 12 };
                    std::wstring msg_txt = m11::i18n::IsEnglish()
                        ? (std::wstring(L"Sample File: ") + dlg_detail::translate_ui_if_en(sp->label.c_str()) +
                           L"\n\nDouble-click item or click \"Open Sample\"\nto load directly into workspace.")
                        : (L"样本文件: " + sp->label + L"\n\n双击条目或点击「打开选中示例」\n直接载入主工作区并建立研究页。");
                    ::DrawTextW(dib.mem_dc, msg_txt.c_str(), -1, &br, DT_LEFT | DT_WORDBREAK);
                    ::SelectObject(dib.mem_dc, of);
                }
            };
            s->canvas.attach(dlg, IDC_CANVAS);
            Helper::refresh_samples(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_LST_DISC && code == LBN_SELCHANGE) {
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_LST_DISC, LB_GETCURSEL, 0, 0));
                if (sel >= 0 && sel <= 7) {
                    s->cur_disc = sel;
                    Helper::refresh_samples(dlg, s);
                }
                return TRUE;
            }
            if (id == IDC_LST_SAMP && code == LBN_SELCHANGE) {
                Helper::update_selection_info(dlg, s);
                s->canvas.invalidate();
                return TRUE;
            }
            if ((id == IDC_LST_SAMP && code == LBN_DBLCLK) || id == IDOK) {
                const auto* sp = Helper::current_sample(dlg, s);
                if (!sp) {
                    dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"请先选择一个示例文件。", L"Please select a sample file first."));
                    return TRUE;
                }
                s->sel_path = sp->is_synth ? sp->label : sp->path;
                s->sel_synth = sp->is_synth ? sp->synth_kind : -1;
                s->ok = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"7 大学科计量示例数据浏览器 (Examples Browser)", 520, 290);
    db.add_groupbox(IDC_GRP_DISC, 10, 8, 174, 244, L"学科领域分组");
    db.add_listbox(IDC_LST_DISC, 18, 22, 158, 222);

    db.add_groupbox(IDC_GRP_SAMP, 192, 8, 318, 134, L"可用测量样本与校准标准件");
    db.add_listbox(IDC_LST_SAMP, 200, 22, 302, 112);

    db.add_multiline_readonly_edit(IDC_EDT_INFO, 192, 148, 154, 104);
    db.add_static_notify(IDC_CANVAS, 352, 148, 158, 104);

    db.add_button(IDOK,     382, 262, 66, 18, L"打开选中示例", true, true);
    db.add_button(IDCANCEL, 454, 262, 56, 18, L"取消");

    db.run(pParent.hwnd, proc, reinterpret_cast<LPARAM>(&st));
    if (st.ok) {
        outSelectedPath = st.sel_path;
        if (outSynthKind) *outSynthKind = st.sel_synth;
        return true;
    }
    return false;
}

// ----------------------------------------------------------------------------
// D. 无锁独立便携架构与能力声明对话框 (Standalone Architecture Info)
// ----------------------------------------------------------------------------
inline void ShowStandaloneLicenseInfoDlg(dlg_detail::ParentArg pParent) {
    enum {
        IDC_CANVAS   = 101,
        IDC_EDT_BODY = 102
    };

    struct State {
        dlg_detail::OwnerCanvasCtrl canvas;
    } st;

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            s->canvas.on_paint = [](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dib.fill_rect(0, 0, cw, ch, dlg_detail::DibSurface::rgb(15, 23, 42));
                dib.fill_rect(0, 0, cw, 4, dlg_detail::DibSurface::rgb(14, 165, 233));
                dib.draw_rect_outline(0, 0, cw, ch, dlg_detail::DibSurface::rgb(51, 65, 85));
                HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                ::SetBkMode(dib.mem_dc, TRANSPARENT);
                ::SetTextColor(dib.mem_dc, RGB(240, 249, 255));
                RECT r1{ 14, 10, cw - 14, static_cast<int>(std::llround(30.0 * dpi)) };
                ::DrawTextW(dib.mem_dc,
                            dlg_detail::tr_ui(L"MountainsLab® 11 Portable Workstation — 完全独立无锁 C++17 版",
                                              L"MountainsLab® 11 Portable Workstation — Lock-Free Standalone C++17"),
                            -1, &r1, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                ::SetTextColor(dib.mem_dc, RGB(56, 189, 248));
                RECT r2{ 14, static_cast<int>(std::llround(30.0 * dpi)), cw - 14, ch - 8 };
                ::DrawTextW(dib.mem_dc,
                            dlg_detail::tr_ui(L"状态: 全模块永久解锁 (7 大学科 / 24 专业配置 / 零外部运行时依赖)",
                                              L"Status: All Modules Unlocked (7 Disciplines / 24 Profiles / Zero External Runtime)"),
                            -1, &r2, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                ::SelectObject(dib.mem_dc, of);
            };
            s->canvas.attach(dlg, IDC_CANVAS);

            const wchar_t* info = dlg_detail::tr_ui(
                L"1. 运行架构与独立性\r\n"
                L"   • 100% 原生 Win32/MFC C++17 静态自包含便携架构，绿色免安装即拷即用。\r\n"
                L"   • 全部二进制解析器 (.sur / .pro / .opd / .vk4 / .spm / .x3p / .sdf / .stl) 均以纯 C++ 实现，无第三方闭源依赖。\r\n\r\n"
                L"2. 全功能模块已启用\r\n"
                L"   • 形貌校平与去形: LSPL / LSLI / Poly2 / Poly3 / 最小区域 MZPL / 三点基准 / 球柱锥非球面\r\n"
                L"   • 滤波与频谱分析: ISO 16610 高斯与鲁棒回归 / 三次样条 / XML 空间核卷积 / 2D FFT 交互掩膜滤波\r\n"
                L"   • 高级专题模块: 41 项 ISO 25178/4287/13565 参数、导程扭曲、Shell CAD 6-DOF ICP、SEM 3D/染色、AFM 力曲线、多通道层析与 3D 轨迹 GIF 导出\r\n\r\n"
                L"3. 配置与数据持久化\r\n"
                L"   • 支持 .m11tpl 多页版式模板、portable_smartflows.ini 批处理流及 portable_prefs.ini 全局参数保存。",
                L"1. Architecture & Standalone Runtime\r\n"
                L"   • 100% native Win32/MFC C++17 static self-contained portable architecture.\r\n"
                L"   • All binary parsers (.sur / .pro / .opd / .vk4 / .spm / .x3p / .sdf / .stl) run in pure C++ with zero external dependencies.\r\n\r\n"
                L"2. Enabled Metrology Modules\r\n"
                L"   • Leveling & Form Removal: LSPL / LSLI / Poly2 / Poly3 / Min-Zone MZPL / 3-Point / Sphere-Cylinder-Cone-Asphere\r\n"
                L"   • Filtering & Spectrum: ISO 16610 Gaussian & Robust Regression / Cubic Spline / XML Spatial Kernel / 2D FFT Mask\r\n"
                L"   • Specialized Modules: 41 ISO 25178/4287/13565 Parameters, Lead & Twist, Shell CAD 6-DOF ICP, SEM 3D/Colorize, AFM Force Curve, Tomography & 3D Orbit GIF\r\n\r\n"
                L"3. Configuration & Persistence\r\n"
                L"   • Supports .m11tpl multi-page templates, portable_smartflows.ini batch chains, and portable_prefs.ini preferences.");
            ::SetDlgItemTextW(dlg, IDC_EDT_BODY, info);
            return TRUE;
        }
        case WM_COMMAND:
            if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) {
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            break;
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDOK);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"便携版架构与模块化能力信息", 380, 224);
    db.add_static_notify(IDC_CANVAS, 10, 8, 360, 44);
    db.add_multiline_readonly_edit(IDC_EDT_BODY, 10, 58, 360, 134);
    db.add_button(IDOK, 310, 198, 60, 18, L"确定", true, true);
    db.run(pParent.hwnd, proc, reinterpret_cast<LPARAM>(&st));
}

// ----------------------------------------------------------------------------
// E. 空间卷积核滤波预览对话框 (支持 assets/SpatialFilter/*.xml 与实时 Before/After)
// ----------------------------------------------------------------------------
struct SpatialFilterDlgParams {
    int preset_idx = 0; // 0:MexHat7 XML, 1:MexHat13 XML, 2:Gauss3, 3:Gauss5, 4:Laplacian3, 5:Custom XML
    mt::SpatialKernelSpec kernel;
    std::wstring xml_path;
};

inline bool ShowSpatialFilterDlg(
    dlg_detail::ParentArg pParent,
    const mt::StudiableGrid& grid,
    SpatialFilterDlgParams& ioParams
) {
    enum {
        IDC_GRP_KRN  = 101,
        IDC_LBL_PRE  = 102,
        IDC_CMB_PRE  = 103,
        IDC_BTN_BRW  = 104,
        IDC_LBL_XML  = 105,
        IDC_EDT_MAT  = 106,
        IDC_LBL_STAT = 107,
        IDC_CANVAS   = 108
    };

    struct State {
        const mt::StudiableGrid* src;
        SpatialFilterDlgParams* p;
        mt::SpatialKernelSpec cur_k;
        mt::StudiableGrid filtered;
        double sz_before = 0.0;
        double sz_after = 0.0;
        bool ok = false;
        dlg_detail::OwnerCanvasCtrl canvas;
    } st{ &grid, &ioParams };

    struct Helper {
        static mt::SpatialKernelSpec build_builtin_kernel(int idx, std::wstring& ioXmlPath) {
            const std::wstring dir = stage23_detail::resolve_spatial_filter_dir();
            if (idx == 0 && !dir.empty()) {
                std::wstring xp = dir + L"\\Mexican hat 7x7.xml";
                mt::SpatialKernelSpec sp;
                if (mt::LoadSpatialFilterXml(xp, sp)) {
                    ioXmlPath = xp;
                    return sp;
                }
            }
            if (idx == 1 && !dir.empty()) {
                std::wstring xp = dir + L"\\Mexican hat 13x13.xml";
                mt::SpatialKernelSpec sp;
                if (mt::LoadSpatialFilterXml(xp, sp)) {
                    ioXmlPath = xp;
                    return sp;
                }
            }
            mt::SpatialKernelSpec sp;
            sp.valid = true;
            if (idx == 0) {
                sp.name = L"Mexican Hat 7x7 (Fallback)";
                sp.kx = 7; sp.ky = 7; sp.divider = 1.0;
                sp.weights.resize(49, 0.0);
                double sum = 0.0;
                for (int y = -3; y <= 3; ++y) {
                    for (int x = -3; x <= 3; ++x) {
                        const double r2 = (x * x + y * y) / 2.2;
                        const double v = (1.0 - r2) * std::exp(-r2);
                        sp.weights[static_cast<std::size_t>((y + 3) * 7 + (x + 3))] = v;
                        sum += v;
                    }
                }
                const double mean = sum / 49.0;
                for (double& w : sp.weights) w -= mean;
                return sp;
            }
            if (idx == 1) {
                sp.name = L"Mexican Hat 13x13 (Fallback)";
                sp.kx = 13; sp.ky = 13; sp.divider = 1.0;
                sp.weights.resize(169, 0.0);
                double sum = 0.0;
                for (int y = -6; y <= 6; ++y) {
                    for (int x = -6; x <= 6; ++x) {
                        const double r2 = (x * x + y * y) / 6.0;
                        const double v = (1.0 - r2) * std::exp(-r2);
                        sp.weights[static_cast<std::size_t>((y + 6) * 13 + (x + 6))] = v;
                        sum += v;
                    }
                }
                const double mean = sum / 169.0;
                for (double& w : sp.weights) w -= mean;
                return sp;
            }
            if (idx == 2) {
                sp.name = L"Gaussian Smooth 3x3";
                sp.kx = 3; sp.ky = 3; sp.divider = 16.0;
                sp.weights = { 1, 2, 1, 2, 4, 2, 1, 2, 1 };
                return sp;
            }
            if (idx == 3) {
                sp.name = L"Gaussian Smooth 5x5";
                sp.kx = 5; sp.ky = 5; sp.divider = 273.0;
                sp.weights = {
                    1, 4, 7, 4, 1,
                    4, 16, 26, 16, 4,
                    7, 26, 41, 26, 7,
                    4, 16, 26, 16, 4,
                    1, 4, 7, 4, 1
                };
                return sp;
            }
            sp.name = L"Laplacian Edge Enhance 3x3";
            sp.kx = 3; sp.ky = 3; sp.divider = 1.0;
            sp.weights = { 0, -1, 0, -1, 5, -1, 0, -1, 0 };
            return sp;
        }
        static double calc_sz(const mt::StudiableGrid& g) {
            double mn = 1e300, mx = -1e300;
            int cnt = 0;
            for (double v : g.z_um) {
                if (std::isfinite(v)) {
                    if (v < mn) mn = v;
                    if (v > mx) mx = v;
                    ++cnt;
                }
            }
            return (cnt > 0) ? (mx - mn) : 0.0;
        }
        static void recompute(HWND dlg, State* s) {
            if (!s->cur_k.valid || s->cur_k.weights.empty()) {
                std::wstring xp = s->p->xml_path;
                s->cur_k = build_builtin_kernel(s->p->preset_idx, xp);
                s->p->xml_path = xp;
            }
            std::wostringstream mat;
            mat << dlg_detail::tr_ui(L"核名: ", L"Kernel: ") << s->cur_k.name << L"  (" << s->cur_k.kx << L"x" << s->cur_k.ky
                << dlg_detail::tr_ui(L", 归一化因子=", L", Div=") << s->cur_k.divider << L")\r\n";
            const int show_r = (std::min)(s->cur_k.ky, 7);
            const int show_c = (std::min)(s->cur_k.kx, 7);
            for (int r = 0; r < show_r; ++r) {
                for (int c = 0; c < show_c; ++c) {
                    wchar_t cell[24]{};
                    std::swprintf(cell, 24, L"%6.2f", s->cur_k.weights[static_cast<std::size_t>(r) * s->cur_k.kx + c]);
                    mat << cell;
                }
                if (s->cur_k.kx > 7) mat << L" ...";
                mat << L"\r\n";
            }
            if (s->cur_k.ky > 7) mat << L"...\r\n";
            ::SetDlgItemTextW(dlg, IDC_EDT_MAT, mat.str().c_str());

            std::wstring xlbl = s->p->xml_path.empty()
                ? dlg_detail::tr_ui(L"XML 来源: 内置定义", L"XML Source: Built-in")
                : (L"XML: " + s->p->xml_path);
            ::SetDlgItemTextW(dlg, IDC_LBL_XML, xlbl.c_str());

            s->filtered = *s->src;
            s->sz_before = calc_sz(*s->src);
            if (!s->filtered.empty() && s->cur_k.valid) {
                mt::op_spatial_custom_kernel(
                    s->filtered.z_um, s->filtered.nx, s->filtered.ny,
                    s->cur_k.weights.data(), s->cur_k.kx, s->cur_k.ky, s->cur_k.divider);
            }
            s->sz_after = calc_sz(s->filtered);
            wchar_t stbuf[160]{};
            std::swprintf(stbuf, 160,
                          dlg_detail::tr_ui(L"Sz 对比: 原始 %.3f µm  ->  卷积后 %.3f µm  (%dx%d)",
                                            L"Sz Compare: Raw %.3f µm -> Filtered %.3f µm (%dx%d)"),
                          s->sz_before, s->sz_after, s->cur_k.kx, s->cur_k.ky);
            ::SetDlgItemTextW(dlg, IDC_LBL_STAT, stbuf);
            s->canvas.invalidate();
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_PRE);
            const wchar_t* items[6] = {
                dlg_detail::tr_ui(L"0: Mexican Hat 7×7 (XML 斑点增强)", L"0: Mexican Hat 7×7 (XML Blob Enhance)"),
                dlg_detail::tr_ui(L"1: Mexican Hat 13×13 (XML 大尺度)", L"1: Mexican Hat 13×13 (XML Large Scale)"),
                dlg_detail::tr_ui(L"2: 高斯平滑 3×3 (Gaussian 3×3)", L"2: Gaussian Smooth 3×3"),
                dlg_detail::tr_ui(L"3: 高斯平滑 5×5 (Gaussian 5×5)", L"3: Gaussian Smooth 5×5"),
                dlg_detail::tr_ui(L"4: 拉普拉斯锐化 3×3 (Laplacian)", L"4: Laplacian Sharpen 3×3"),
                dlg_detail::tr_ui(L"5: 自定义 XML 空间核", L"5: Custom XML Spatial Kernel")
            };
            for (const wchar_t* it : items) ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(it));
            const int psel = (std::clamp)(s->p->preset_idx, 0, 5);
            ::SendMessageW(cmb, CB_SETCURSEL, static_cast<WPARAM>(psel), 0);

            if (s->p->kernel.valid && psel == 5) {
                s->cur_k = s->p->kernel;
            } else {
                std::wstring xp = s->p->xml_path;
                s->cur_k = Helper::build_builtin_kernel(psel, xp);
                s->p->xml_path = xp;
            }

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dib.fill_rect(0, 0, cw, ch, dlg_detail::DibSurface::rgb(241, 245, 249));
                const int half = (cw - 12) / 2;
                dlg_detail::draw_grid_tile_to_dib(dib, *s->src, 4, 4, half, ch - 8,
                                                  dlg_detail::tr_ui(L"原始表面 (Before)", L"Original Surface (Before)"), L"µm", hf, dpi, 0);
                dlg_detail::draw_grid_tile_to_dib(dib, s->filtered, 8 + half, 4, cw - (12 + half), ch - 8,
                                                  dlg_detail::tr_ui(L"卷积滤波后 (After)", L"Convolved (After)"), L"µm", hf, dpi, 0);
            };
            s->canvas.attach(dlg, IDC_CANVAS);
            Helper::recompute(dlg, s);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_CMB_PRE && code == CBN_SELCHANGE) {
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_PRE, CB_GETCURSEL, 0, 0));
                if (sel >= 0 && sel <= 4) {
                    s->p->preset_idx = sel;
                    s->p->xml_path.clear();
                    s->cur_k = Helper::build_builtin_kernel(sel, s->p->xml_path);
                    Helper::recompute(dlg, s);
                } else if (sel == 5 && !s->p->xml_path.empty()) {
                    mt::SpatialKernelSpec sp;
                    if (mt::LoadSpatialFilterXml(s->p->xml_path, sp)) {
                        s->p->preset_idx = 5;
                        s->cur_k = sp;
                        Helper::recompute(dlg, s);
                    }
                }
                return TRUE;
            }
            if (id == IDC_BTN_BRW) {
                const std::wstring dir = stage23_detail::resolve_spatial_filter_dir();
                wchar_t fbuf[MAX_PATH]{};
                OPENFILENAMEW ofn{};
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = dlg;
                ofn.lpstrFilter = dlg_detail::tr_ui(L"空间滤波核 (*.xml)\0*.xml\0所有文件 (*.*)\0*.*\0",
                                                    L"Spatial Filter Kernel (*.xml)\0*.xml\0All Files (*.*)\0*.*\0");
                ofn.lpstrInitialDir = dir.empty() ? nullptr : dir.c_str();
                ofn.lpstrFile = fbuf;
                ofn.nMaxFile = MAX_PATH;
                ofn.lpstrTitle = dlg_detail::tr_ui(L"选择空间卷积核 XML 文件", L"Select Spatial Convolution Kernel XML");
                ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
                if (::GetOpenFileNameW(&ofn)) {
                    mt::SpatialKernelSpec sp;
                    if (mt::LoadSpatialFilterXml(fbuf, sp)) {
                        s->p->preset_idx = 5;
                        s->p->xml_path = fbuf;
                        s->cur_k = sp;
                        ::SendDlgItemMessageW(dlg, IDC_CMB_PRE, CB_SETCURSEL, 5, 0);
                        Helper::recompute(dlg, s);
                    } else {
                        dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L"XML 核文件解析失败，请确认包含矩阵权重定义。",
                                                                    L"Failed to parse XML kernel file; verify matrix weights."));
                    }
                }
                return TRUE;
            }
            if (id == IDOK) {
                s->p->kernel = s->cur_k;
                s->ok = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"空间卷积核滤波 (Spatial Filter & XML Kernel)", 560, 290);
    db.add_groupbox(IDC_GRP_KRN, 10, 8, 198, 244, L"卷积核选择与矩阵权重");
    db.add_label(IDC_LBL_PRE, 18, 24, 180, 12, L"卷积核预设 / XML:");
    db.add_combo(IDC_CMB_PRE, 18, 38, 182, 120);
    db.add_button(IDC_BTN_BRW, 18, 60, 182, 18, L"浏览并载入 XML 核文件...");
    db.add_label(IDC_LBL_XML, 18, 84, 182, 12, L"XML: (内置)", SS_ENDELLIPSIS | SS_NOPREFIX);
    db.add_multiline_readonly_edit(IDC_EDT_MAT, 18, 100, 182, 144);

    db.add_label(IDC_LBL_STAT, 216, 10, 334, 13, L"Sz 对比...", SS_ENDELLIPSIS | SS_NOPREFIX);
    db.add_static_notify(IDC_CANVAS, 216, 26, 334, 226);

    db.add_button(IDOK,     430, 262, 58, 18, L"应用卷积", true, true);
    db.add_button(IDCANCEL, 494, 262, 56, 18, L"取消");

    db.run(pParent.hwnd, proc, reinterpret_cast<LPARAM>(&st));
    return st.ok;
}

// ----------------------------------------------------------------------------
// F. 2D FFT 频谱掩膜滤波实时预览对话框
// ----------------------------------------------------------------------------
struct FftSpectrumFilterParams {
    int mode = 0; // 0:低通, 1:高通, 2:带阻, 3:方向楔形陷波
    double lambda1_um = 80.0;
    double lambda2_um = 20.0;
    double angle_deg = 0.0;
    double wedge_half_deg = 25.0;
};

inline bool ShowFftSpectrumFilterDlg(
    dlg_detail::ParentArg pParent,
    const mt::StudiableGrid& grid,
    FftSpectrumFilterParams& ioParams
) {
    enum {
        IDC_GRP_MOD  = 101,
        IDC_LBL_MOD  = 102,
        IDC_CMB_MOD  = 103,
        IDC_LBL_L1   = 104,
        IDC_EDT_L1   = 105,
        IDC_LBL_L2   = 106,
        IDC_EDT_L2   = 107,
        IDC_LBL_ANG  = 108,
        IDC_EDT_ANG  = 109,
        IDC_LBL_WDG  = 110,
        IDC_EDT_WDG  = 111,
        IDC_BTN_LP   = 112,
        IDC_BTN_HP   = 113,
        IDC_BTN_BS   = 114,
        IDC_BTN_AN   = 115,
        IDC_LBL_STAT = 116,
        IDC_CANVAS   = 117
    };

    struct State {
        const mt::StudiableGrid* src;
        FftSpectrumFilterParams* p;
        FftSpectrumFilterParams cur;
        std::vector<double> spec_log;
        std::vector<std::uint8_t> mask01;
        int spec_n = 160;
        mt::StudiableGrid filtered;
        bool syncing = false;
        bool ok = false;
        dlg_detail::OwnerCanvasCtrl canvas;
    } st{ &grid, &ioParams, ioParams };

    struct Helper {
        static void read_and_recompute(HWND dlg, State* s) {
            if (s->syncing) return;
            int m = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_MOD, CB_GETCURSEL, 0, 0));
            s->cur.mode = (std::clamp)(m, 0, 3);
            double v = 0.0;
            if (dlg_detail::parse_double(dlg, IDC_EDT_L1, v) && v > 0.0) s->cur.lambda1_um = v;
            if (dlg_detail::parse_double(dlg, IDC_EDT_L2, v) && v > 0.0) s->cur.lambda2_um = v;
            if (dlg_detail::parse_double(dlg, IDC_EDT_ANG, v)) s->cur.angle_deg = v;
            if (dlg_detail::parse_double(dlg, IDC_EDT_WDG, v) && v >= 1.0 && v <= 89.0) s->cur.wedge_half_deg = v;

            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_L2), (s->cur.mode == 2) ? TRUE : FALSE);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_ANG), (s->cur.mode == 3) ? TRUE : FALSE);
            ::EnableWindow(::GetDlgItem(dlg, IDC_EDT_WDG), (s->cur.mode == 3) ? TRUE : FALSE);

            mt::OpRecord mop;
            mop.op_id = "fft_spectrum_filter";
            mop.p1 = static_cast<double>(s->cur.mode);
            mop.cutoff_um = s->cur.lambda1_um;
            mop.p2 = s->cur.lambda2_um;
            mop.p3 = s->cur.angle_deg;
            mop.aux_p1 = s->cur.wedge_half_deg;

            mt::ComputeFftLogSpectrumPreview(*s->src, s->spec_n, s->spec_log, &mop, s->mask01);
            s->filtered = *s->src;
            if (!s->filtered.empty()) {
                mt::op_fft_spectrum_filter(
                    s->filtered.z_um, s->filtered.nx, s->filtered.ny,
                    s->filtered.dx_um, s->filtered.dy_um,
                    s->cur.mode, s->cur.lambda1_um, s->cur.lambda2_um,
                    s->cur.angle_deg, s->cur.wedge_half_deg);
            }

            std::size_t kept = 0;
            for (std::uint8_t b : s->mask01) if (b) ++kept;
            const double pass_pct = s->mask01.empty() ? 100.0
                : (100.0 * static_cast<double>(kept) / static_cast<double>(s->mask01.size()));
            wchar_t stbuf[160]{};
            std::swprintf(stbuf, 160,
                          (pass_pct < 1.0)
                              ? dlg_detail::tr_ui(L"频域通带比例: %.2f%% | λ1=%.1f µm | 模式=%d",
                                                  L"Passband Ratio: %.2f%% | λ1=%.1f µm | Mode=%d")
                              : dlg_detail::tr_ui(L"频域通带比例: %.1f%% | λ1=%.1f µm | 模式=%d",
                                                  L"Passband Ratio: %.1f%% | λ1=%.1f µm | Mode=%d"),
                          pass_pct, s->cur.lambda1_um, s->cur.mode);
            ::SetDlgItemTextW(dlg, IDC_LBL_STAT, stbuf);
            s->canvas.invalidate();
        }
        static void apply_preset(HWND dlg, State* s, int mode, double l1, double l2, double ang, double wdg) {
            s->syncing = true;
            ::SendDlgItemMessageW(dlg, IDC_CMB_MOD, CB_SETCURSEL, mode, 0);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_L1, l1, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_L2, l2, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_ANG, ang, 1);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_WDG, wdg, 1);
            s->syncing = false;
            read_and_recompute(dlg, s);
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            HWND cmb = ::GetDlgItem(dlg, IDC_CMB_MOD);
            const wchar_t* mods[4] = {
                dlg_detail::tr_ui(L"0: 圆形低通 (保留波纹度, λ > λ1)", L"0: Circular Low-Pass (Waviness, λ > λ1)"),
                dlg_detail::tr_ui(L"1: 圆形高通 (提取粗糙度, λ < λ1)", L"1: Circular High-Pass (Roughness, λ < λ1)"),
                dlg_detail::tr_ui(L"2: 环形带阻 (剔除 λ2 ~ λ1 周期条纹)", L"2: Annular Band-Stop (Remove λ2 ~ λ1)"),
                dlg_detail::tr_ui(L"3: 方向楔形陷波 (剔除 θ±Δθ 划痕纹理)", L"3: Directional Wedge Notch (Remove θ±Δθ)")
            };
            for (const wchar_t* it : mods) ::SendMessageW(cmb, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(it));

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dib.fill_rect(0, 0, cw, ch, dlg_detail::DibSurface::rgb(241, 245, 249));
                const int half = (cw - 12) / 2;

                // Left: 2D FFT Log-Spectrum + Mask Overlay
                const int lx = 4, ly = 4, lw = half, lh = ch - 8;
                dib.fill_rect(lx, ly, lw, lh, dlg_detail::DibSurface::rgb(17, 24, 39));
                dib.draw_rect_outline(lx, ly, lw, lh, dlg_detail::DibSurface::rgb(100, 116, 139));
                const int hdr_h = static_cast<int>(std::llround(20.0 * dpi));
                const int pad = static_cast<int>(std::llround(6.0 * dpi));
                const int side = (std::max)(24, (std::min)(lw - pad * 2, lh - hdr_h - pad));
                const int sx0 = lx + (lw - side) / 2;
                const int sy0 = ly + hdr_h + (lh - hdr_h - pad - side) / 2;

                if (static_cast<int>(s->spec_log.size()) == s->spec_n * s->spec_n) {
                    for (int y = 0; y < side; ++y) {
                        const int gy = (std::min)(s->spec_n - 1, (y * s->spec_n) / side);
                        std::uint32_t* row = dib.bits + static_cast<std::size_t>(sy0 + y) * dib.w + sx0;
                        for (int x = 0; x < side; ++x) {
                            const int gx = (std::min)(s->spec_n - 1, (x * s->spec_n) / side);
                            const std::size_t idx = static_cast<std::size_t>(gy) * s->spec_n + gx;
                            const double v = (std::clamp)(s->spec_log[idx], 0.0, 1.0);
                            std::uint8_t r = 0, g = 0, b = 0;
                            m11::colormap_rgb(v, 1 /* Viridis */, false, r, g, b);
                            if (idx < s->mask01.size() && s->mask01[idx] == 0) {
                                // Blocked frequency band tinted dark crimson
                                r = static_cast<std::uint8_t>((r * 35 + 180 * 65) / 100);
                                g = static_cast<std::uint8_t>((g * 25) / 100);
                                b = static_cast<std::uint8_t>((b * 35) / 100);
                            }
                            row[x] = dlg_detail::DibSurface::rgb(r, g, b);
                        }
                    }
                    // DC crosshair
                    const int cx = sx0 + side / 2, cy = sy0 + side / 2;
                    dib.fill_rect(cx - 6, cy, 13, 1, dlg_detail::DibSurface::rgb(56, 189, 248));
                    dib.fill_rect(cx, cy - 6, 1, 13, dlg_detail::DibSurface::rgb(56, 189, 248));
                }
                HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                ::SetBkMode(dib.mem_dc, TRANSPARENT);
                ::SetTextColor(dib.mem_dc, RGB(226, 232, 240));
                RECT tr_l{ lx + pad, ly + 2, lx + lw - pad, ly + hdr_h };
                ::DrawTextW(dib.mem_dc,
                            dlg_detail::tr_ui(L"2D FFT 对数频谱 (红区为阻带掩膜)", L"2D FFT Log Spectrum (Red = Stopband Mask)"),
                            -1, &tr_l, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                ::SelectObject(dib.mem_dc, of);

                // Right: Live Inverse-FFT Filtered Surface Preview
                dlg_detail::draw_grid_tile_to_dib(dib, s->filtered, 8 + half, 4, cw - (12 + half), ch - 8,
                                                  dlg_detail::tr_ui(L"IFFT 频谱滤波结果", L"IFFT Spectrum Filtered"), L"µm", hf, dpi, 0);
            };
            s->canvas.attach(dlg, IDC_CANVAS);
            Helper::apply_preset(dlg, s, s->cur.mode, s->cur.lambda1_um, s->cur.lambda2_um, s->cur.angle_deg, s->cur.wedge_half_deg);
            return TRUE;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if ((id == IDC_CMB_MOD && code == CBN_SELCHANGE) ||
                ((id == IDC_EDT_L1 || id == IDC_EDT_L2 || id == IDC_EDT_ANG || id == IDC_EDT_WDG) && code == EN_CHANGE)) {
                Helper::read_and_recompute(dlg, s);
                return TRUE;
            }
            if (id == IDC_BTN_LP) { Helper::apply_preset(dlg, s, 0, 80.0, 20.0, 0.0, 25.0); return TRUE; }
            if (id == IDC_BTN_HP) { Helper::apply_preset(dlg, s, 1, 25.0, 10.0, 0.0, 25.0); return TRUE; }
            if (id == IDC_BTN_BS) { Helper::apply_preset(dlg, s, 2, 80.0, 20.0, 0.0, 25.0); return TRUE; }
            if (id == IDC_BTN_AN) { Helper::apply_preset(dlg, s, 3, 80.0, 20.0, 90.0, 20.0); return TRUE; }
            if (id == IDOK) {
                Helper::read_and_recompute(dlg, s);
                *s->p = s->cur;
                s->ok = true;
                ::EndDialog(dlg, IDOK);
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) s->canvas.detach();
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"2D FFT 频谱掩膜交互滤波 (Frequency Spectrum Filter)", 576, 294);
    db.add_groupbox(IDC_GRP_MOD, 10, 8, 198, 248, L"频域掩膜参数与快捷预设");
    db.add_label(IDC_LBL_MOD, 18, 24, 180, 12, L"频谱滤波模式:");
    db.add_combo(IDC_CMB_MOD, 18, 38, 182, 100);

    db.add_label(IDC_LBL_L1,  18, 64, 96, 12, L"波长 λ1 (µm):");
    db.add_edit(IDC_EDT_L1,   118, 61, 82, 15);
    db.add_label(IDC_LBL_L2,  18, 86, 96, 12, L"带阻下限 λ2 (µm):");
    db.add_edit(IDC_EDT_L2,   118, 83, 82, 15);
    db.add_label(IDC_LBL_ANG, 18, 108, 96, 12, L"主纹理方向角 (°):");
    db.add_edit(IDC_EDT_ANG,  118, 105, 82, 15);
    db.add_label(IDC_LBL_WDG, 18, 130, 96, 12, L"楔形半宽 Δθ (°):");
    db.add_edit(IDC_EDT_WDG,  118, 127, 82, 15);

    db.add_button(IDC_BTN_LP, 18, 158, 88, 18, L"低通 80 µm", false, true);
    db.add_button(IDC_BTN_HP, 112, 158, 88, 18, L"高通 25 µm");
    db.add_button(IDC_BTN_BS, 18, 182, 88, 18, L"带阻 20~80 µm");
    db.add_button(IDC_BTN_AN, 112, 182, 88, 18, L"方向陷波 90°±20°");

    db.add_label(IDC_LBL_STAT, 216, 10, 350, 13, L"频域通带...", SS_ENDELLIPSIS | SS_NOPREFIX);
    db.add_static_notify(IDC_CANVAS, 216, 26, 350, 230);

    db.add_button(IDOK,     444, 266, 60, 18, L"应用滤波", true, true);
    db.add_button(IDCANCEL, 510, 266, 56, 18, L"取消");

    db.run(pParent.hwnd, proc, reinterpret_cast<LPARAM>(&st));
    return st.ok;
}

// ----------------------------------------------------------------------------
// G. 3D 轨迹动画 GIF 导出对话框 (.trj 轨迹加载、关键帧预览与循环 GIF89a 导出)
// ----------------------------------------------------------------------------
inline bool Show3DTrajectoryGifDlg(
    dlg_detail::ParentArg pParent,
    const mt::StudiableGrid& grid,
    const m11::gl::Mre3DRenderParams& baseParams,
    std::wstring* outExportedGifPath = nullptr
) {
    enum {
        IDC_GRP_TRJ  = 101,
        IDC_LBL_TRJ  = 102,
        IDC_CMB_TRJ  = 103,
        IDC_BTN_BRW  = 104,
        IDC_LBL_FRM  = 105,
        IDC_EDT_FRM  = 106,
        IDC_LBL_FPS  = 107,
        IDC_EDT_FPS  = 108,
        IDC_LBL_SZ   = 109,
        IDC_CMB_SZ   = 110,
        IDC_LBL_SCR  = 111,
        IDC_SLD_SCR  = 112,
        IDC_BTN_PLAY = 113,
        IDC_BTN_EXP  = 114,
        IDC_LBL_STAT = 115,
        IDC_CANVAS   = 116
    };

    struct State {
        const mt::StudiableGrid* grid;
        m11::gl::Mre3DRenderParams base_rp;
        std::vector<m11::gif::TrajectorySpec> trajs;
        int cur_traj = 0;
        m11::gif::GifExportParams gif_cfg;
        double preview_t01 = 0.0;
        bool playing = false;
        bool exported = false;
        std::wstring exported_path;
        bool syncing = false;
        dlg_detail::OwnerCanvasCtrl canvas;
    } st{ &grid, baseParams, m11::gif::LoadBuiltinTrajectories() };

    constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;
    constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
    st.base_rp.z_data = grid.z_um.data();
    st.base_rp.nx = grid.nx;
    st.base_rp.ny = grid.ny;
    st.base_rp.dx_um = grid.dx_um;
    st.base_rp.dy_um = grid.dy_um;
    st.base_rp.for_export = true;
    st.base_rp.show_light_orb = false;
    st.gif_cfg.base_yaw_deg = baseParams.yaw_rad * kRadToDeg;
    st.gif_cfg.base_pitch_deg = baseParams.pitch_rad * kRadToDeg;
    st.gif_cfg.base_zoom = (baseParams.zoom > 0.1) ? baseParams.zoom : 1.0;

    struct Helper {
        static void read_cfg(HWND dlg, State* s) {
            if (s->syncing) return;
            double v = 0.0;
            if (dlg_detail::parse_double(dlg, IDC_EDT_FRM, v)) {
                s->gif_cfg.frame_count = (std::clamp)(static_cast<int>(std::llround(v)), 8, 120);
            }
            if (dlg_detail::parse_double(dlg, IDC_EDT_FPS, v)) {
                s->gif_cfg.fps = (std::clamp)(static_cast<int>(std::llround(v)), 4, 30);
            }
            int sz_sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_SZ, CB_GETCURSEL, 0, 0));
            static constexpr int kW[4] = { 480, 640, 320, 800 };
            static constexpr int kH[4] = { 340, 480, 240, 600 };
            sz_sel = (std::clamp)(sz_sel, 0, 3);
            s->gif_cfg.width = kW[sz_sel];
            s->gif_cfg.height = kH[sz_sel];
        }
        static void update_status(HWND dlg, State* s) {
            if (s->trajs.empty()) return;
            const auto& tr = s->trajs[static_cast<std::size_t>((std::clamp)(s->cur_traj, 0, static_cast<int>(s->trajs.size()) - 1))];
            double yaw_d = 0.0, pitch_d = 0.0, zoom_d = 1.0;
            m11::gif::EvaluateTrajectoryPose(tr, s->preview_t01,
                                             s->gif_cfg.base_yaw_deg, s->gif_cfg.base_pitch_deg, s->gif_cfg.base_zoom,
                                             yaw_d, pitch_d, zoom_d);
            const int delay_ms = 1000 / (std::max)(1, s->gif_cfg.fps);
            wchar_t buf[200]{};
            std::swprintf(buf, 200,
                          dlg_detail::tr_ui(
                              L"轨迹: %s (%zu 点) | %d 帧 @ %d fps (%d ms) | %dx%d | 姿态 Yaw=%.0f° Pitch=%.0f°",
                              L"Trajectory: %s (%zu pts) | %d frames @ %d fps (%d ms) | %dx%d | Pose Yaw=%.0f° Pitch=%.0f°"),
                          dlg_detail::translate_ui_if_en(tr.name.c_str()), tr.points.size(), s->gif_cfg.frame_count,
                          s->gif_cfg.fps, delay_ms, s->gif_cfg.width, s->gif_cfg.height,
                          yaw_d, pitch_d);
            ::SetDlgItemTextW(dlg, IDC_LBL_STAT, buf);
        }
    };

    auto proc = [](HWND dlg, UINT msg, WPARAM wp, LPARAM lp) -> INT_PTR {
        auto* s = reinterpret_cast<State*>(::GetWindowLongPtrW(dlg, DWLP_USER));
        switch (msg) {
        case WM_INITDIALOG: {
            s = reinterpret_cast<State*>(lp);
            ::SetWindowLongPtrW(dlg, DWLP_USER, reinterpret_cast<LONG_PTR>(s));

            s->syncing = true;
            HWND cmb_t = ::GetDlgItem(dlg, IDC_CMB_TRJ);
            for (const auto& tr : s->trajs) {
                wchar_t item[160]{};
                std::swprintf(item, 160, dlg_detail::tr_ui(L"%s  (%zu 关键点%s)", L"%s  (%zu keypts%s)"),
                              dlg_detail::translate_ui_if_en(tr.name.c_str()), tr.points.size(),
                              tr.is_looping ? dlg_detail::tr_ui(L", 循环", L", Loop") : L"");
                ::SendMessageW(cmb_t, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item));
            }
            ::SendMessageW(cmb_t, CB_SETCURSEL, 0, 0);

            dlg_detail::set_dlg_num(dlg, IDC_EDT_FRM, static_cast<double>(s->gif_cfg.frame_count), 0);
            dlg_detail::set_dlg_num(dlg, IDC_EDT_FPS, static_cast<double>(s->gif_cfg.fps), 0);

            HWND cmb_s = ::GetDlgItem(dlg, IDC_CMB_SZ);
            const wchar_t* sizes[4] = {
                dlg_detail::tr_ui(L"480 × 340 (标准报告 GIF)", L"480 × 340 (Standard Report GIF)"),
                dlg_detail::tr_ui(L"640 × 480 (高清演示 GIF)", L"640 × 480 (HD Presentation GIF)"),
                dlg_detail::tr_ui(L"320 × 240 (轻量邮件 GIF)", L"320 × 240 (Compact Email GIF)"),
                dlg_detail::tr_ui(L"800 × 600 (大屏汇报 GIF)", L"800 × 600 (Large Screen GIF)")
            };
            for (const wchar_t* sz : sizes) ::SendMessageW(cmb_s, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(sz));
            ::SendMessageW(cmb_s, CB_SETCURSEL, 0, 0);

            ::SendDlgItemMessageW(dlg, IDC_SLD_SCR, TBM_SETRANGE, FALSE, MAKELPARAM(0, 100));
            ::SendDlgItemMessageW(dlg, IDC_SLD_SCR, TBM_SETPOS, TRUE, 0);
            s->syncing = false;

            s->canvas.on_paint = [s](dlg_detail::DibSurface& dib, int cw, int ch, HFONT hf, double dpi) {
                dib.fill_rect(0, 0, cw, ch, dlg_detail::DibSurface::rgb(255, 255, 255));
                if (!s->trajs.empty() && s->grid && !s->grid->empty()) {
                    const auto& tr = s->trajs[static_cast<std::size_t>((std::clamp)(s->cur_traj, 0, static_cast<int>(s->trajs.size()) - 1))];
                    double yaw_d = 0.0, pitch_d = 0.0, zoom_d = 1.0;
                    m11::gif::EvaluateTrajectoryPose(tr, s->preview_t01,
                                                     s->gif_cfg.base_yaw_deg, s->gif_cfg.base_pitch_deg, s->gif_cfg.base_zoom,
                                                     yaw_d, pitch_d, zoom_d);
                    m11::gl::Mre3DRenderParams rp = s->base_rp;
                    rp.width = cw;
                    rp.height = ch;
                    rp.yaw_rad = yaw_d * (3.14159265358979323846 / 180.0);
                    rp.pitch_rad = pitch_d * (3.14159265358979323846 / 180.0);
                    rp.zoom = zoom_d;
                    rp.draw_colorbar = true;
                    rp.for_export = true;
                    rp.show_light_orb = false;

                    m11::coloc::detail::ensure_gdiplus_started();
                    Gdiplus::Graphics gr(dib.mem_dc);
                    m11::gl::RenderToGdiPlus(gr, Gdiplus::RectF(0.0f, 0.0f, static_cast<float>(cw), static_cast<float>(ch)), rp);
                }
                dib.draw_rect_outline(0, 0, cw, ch, dlg_detail::DibSurface::rgb(148, 163, 184));

                HGDIOBJ of = ::SelectObject(dib.mem_dc, hf);
                ::SetBkMode(dib.mem_dc, TRANSPARENT);
                ::SetTextColor(dib.mem_dc, RGB(15, 23, 42));
                wchar_t ovl[96]{};
                std::swprintf(ovl, 96, dlg_detail::tr_ui(L"关键帧进度 %.0f%% (t=%.2f)  |  %dx%d GIF89a",
                                                         L"Keyframe %.0f%% (t=%.2f)  |  %dx%d GIF89a"),
                              s->preview_t01 * 100.0, s->preview_t01, s->gif_cfg.width, s->gif_cfg.height);
                RECT trc{ 8, 4, cw - 8, static_cast<int>(std::llround(20.0 * dpi)) };
                ::DrawTextW(dib.mem_dc, ovl, -1, &trc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                ::SelectObject(dib.mem_dc, of);
            };
            s->canvas.attach(dlg, IDC_CANVAS);
            Helper::update_status(dlg, s);
            return TRUE;
        }
        case WM_TIMER: {
            if (s && wp == 1 && s->playing) {
                s->preview_t01 += 1.0 / static_cast<double>((std::max)(8, s->gif_cfg.frame_count));
                if (s->preview_t01 >= 1.0) s->preview_t01 = 0.0;
                ::SendDlgItemMessageW(dlg, IDC_SLD_SCR, TBM_SETPOS, TRUE,
                                      static_cast<LPARAM>(std::llround(s->preview_t01 * 100.0)));
                Helper::update_status(dlg, s);
                s->canvas.invalidate();
                return TRUE;
            }
            break;
        }
        case WM_HSCROLL: {
            if (s && !s->syncing) {
                const int pos = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_SLD_SCR, TBM_GETPOS, 0, 0));
                s->preview_t01 = (std::clamp)(pos / 100.0, 0.0, 1.0);
                Helper::update_status(dlg, s);
                s->canvas.invalidate();
                return TRUE;
            }
            break;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wp);
            WORD code = HIWORD(wp);
            if (!s) break;
            if (id == IDC_CMB_TRJ && code == CBN_SELCHANGE) {
                int sel = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_TRJ, CB_GETCURSEL, 0, 0));
                if (sel >= 0 && sel < static_cast<int>(s->trajs.size())) {
                    s->cur_traj = sel;
                    Helper::update_status(dlg, s);
                    s->canvas.invalidate();
                }
                return TRUE;
            }
            if ((id == IDC_CMB_SZ && code == CBN_SELCHANGE) ||
                ((id == IDC_EDT_FRM || id == IDC_EDT_FPS) && code == EN_CHANGE)) {
                Helper::read_cfg(dlg, s);
                Helper::update_status(dlg, s);
                s->canvas.invalidate();
                return TRUE;
            }
            if (id == IDC_BTN_BRW) {
                const std::wstring dir = m11::gif::ResolveTrajectoriesDir();
                wchar_t fbuf[MAX_PATH]{};
                OPENFILENAMEW ofn{};
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = dlg;
                ofn.lpstrFilter = dlg_detail::tr_ui(L"3D 相机轨迹 (*.trj)\0*.trj\0所有文件 (*.*)\0*.*\0",
                                                    L"3D Camera Trajectory (*.trj)\0*.trj\0All Files (*.*)\0*.*\0");
                ofn.lpstrInitialDir = dir.empty() ? nullptr : dir.c_str();
                ofn.lpstrFile = fbuf;
                ofn.nMaxFile = MAX_PATH;
                ofn.lpstrTitle = dlg_detail::tr_ui(L"载入自定义 .trj 轨迹文件", L"Load Custom .trj Trajectory File");
                ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
                if (::GetOpenFileNameW(&ofn)) {
                    m11::gif::TrajectorySpec trj;
                    if (m11::gif::ParseTrajectoryTrj(fbuf, trj)) {
                        s->trajs.push_back(std::move(trj));
                        s->cur_traj = static_cast<int>(s->trajs.size()) - 1;
                        const auto& added = s->trajs.back();
                        wchar_t item[160]{};
                        std::swprintf(item, 160, dlg_detail::tr_ui(L"%s  (%zu 关键点)", L"%s  (%zu keypts)"),
                                      dlg_detail::translate_ui_if_en(added.name.c_str()), added.points.size());
                        int idx = static_cast<int>(::SendDlgItemMessageW(dlg, IDC_CMB_TRJ, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item)));
                        ::SendDlgItemMessageW(dlg, IDC_CMB_TRJ, CB_SETCURSEL, static_cast<WPARAM>(idx), 0);
                        Helper::update_status(dlg, s);
                        s->canvas.invalidate();
                    } else {
                        dlg_detail::warn_msg(dlg, dlg_detail::tr_ui(L".trj 轨迹文件格式无效。", L"Invalid .trj trajectory file format."));
                    }
                }
                return TRUE;
            }
            if (id == IDC_BTN_PLAY) {
                s->playing = !s->playing;
                if (s->playing) {
                    ::SetDlgItemTextW(dlg, IDC_BTN_PLAY, dlg_detail::tr_ui(L"暂停轨迹预览", L"Pause Orbit"));
                    ::SetTimer(dlg, 1, static_cast<UINT>(1000 / (std::max)(4, s->gif_cfg.fps)), nullptr);
                } else {
                    ::KillTimer(dlg, 1);
                    ::SetDlgItemTextW(dlg, IDC_BTN_PLAY, dlg_detail::tr_ui(L"播放轨迹预览", L"Play Orbit"));
                }
                return TRUE;
            }
            if (id == IDC_BTN_EXP || id == IDOK) {
                if (s->trajs.empty()) return TRUE;
                Helper::read_cfg(dlg, s);
                wchar_t fbuf[MAX_PATH] = L"MountainsLab_3D_Orbit.gif";
                OPENFILENAMEW ofn{};
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = dlg;
                ofn.lpstrFilter = dlg_detail::tr_ui(L"循环动画 GIF (*.gif)\0*.gif\0所有文件 (*.*)\0*.*\0",
                                                    L"Animated Loop GIF (*.gif)\0*.gif\0All Files (*.*)\0*.*\0");
                ofn.lpstrDefExt = L"gif";
                ofn.lpstrFile = fbuf;
                ofn.nMaxFile = MAX_PATH;
                ofn.lpstrTitle = dlg_detail::tr_ui(L"导出 3D 轨迹循环 GIF 动画", L"Export 3D Trajectory Loop GIF");
                ofn.Flags = OFN_EXPLORER | OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
                if (::GetSaveFileNameW(&ofn)) {
                    const auto& tr = s->trajs[static_cast<std::size_t>((std::clamp)(s->cur_traj, 0, static_cast<int>(s->trajs.size()) - 1))];
                    int frames_written = 0;
                    std::string err_utf8;
                    if (m11::gif::ExportTrajectory3DGif(fbuf, s->base_rp, tr, s->gif_cfg, &frames_written, &err_utf8)) {
                        s->exported = true;
                        s->exported_path = fbuf;
                        wchar_t done_msg[240]{};
                        std::swprintf(done_msg, 240,
                                      dlg_detail::tr_ui(L"已成功导出 %d 帧 GIF 动画:\r\n%s",
                                                        L"Successfully exported %d-frame GIF animation:\r\n%s"),
                                      frames_written, fbuf);
                        ::MessageBoxW(dlg, done_msg, dlg_detail::tr_ui(L"3D GIF 导出完成", L"3D GIF Export Complete"),
                                     MB_OK | MB_ICONINFORMATION);
                        ::EndDialog(dlg, IDOK);
                    } else {
                        const std::wstring err_w = stage23_detail::utf8_to_wide_s23(err_utf8);
                        dlg_detail::warn_msg(dlg, err_w.empty()
                                                      ? dlg_detail::tr_ui(L"GIF 导出失败。", L"GIF export failed.")
                                                      : err_w.c_str());
                    }
                }
                return TRUE;
            }
            if (id == IDCANCEL) {
                ::EndDialog(dlg, s->exported ? IDOK : IDCANCEL);
                return TRUE;
            }
            break;
        }
        case WM_DESTROY:
            if (s) {
                if (s->playing) ::KillTimer(dlg, 1);
                s->canvas.detach();
            }
            break;
        case WM_CLOSE:
            ::EndDialog(dlg, (s && s->exported) ? IDOK : IDCANCEL);
            return TRUE;
        }
        return FALSE;
    };

    dlg_detail::DlgBuilder db(L"3D 相机轨迹动画与循环 GIF 导出 (.trj)", 576, 304);
    db.add_groupbox(IDC_GRP_TRJ, 10, 8, 198, 258, L"轨迹预设与输出参数");
    db.add_label(IDC_LBL_TRJ, 18, 24, 180, 12, L"选择 .trj 空间轨迹:");
    db.add_combo(IDC_CMB_TRJ, 18, 38, 182, 110);
    db.add_button(IDC_BTN_BRW, 18, 60, 182, 18, L"载入外部 .trj 轨迹文件...");

    db.add_label(IDC_LBL_FRM, 18, 88, 90, 12, L"动画总帧数:");
    db.add_edit(IDC_EDT_FRM,  112, 85, 88, 15);
    db.add_label(IDC_LBL_FPS, 18, 110, 90, 12, L"播放帧率 (FPS):");
    db.add_edit(IDC_EDT_FPS,  112, 107, 88, 15);
    db.add_label(IDC_LBL_SZ,  18, 132, 90, 12, L"输出分辨率:");
    db.add_combo(IDC_CMB_SZ,  18, 146, 182, 90);

    db.add_label(IDC_LBL_SCR, 18, 174, 180, 12, L"关键帧时间轴拖拽预览:");
    db.add_trackbar(IDC_SLD_SCR, 14, 188, 186, 18);
    db.add_button(IDC_BTN_PLAY, 18, 212, 182, 18, L"播放轨迹预览");
    db.add_button(IDC_BTN_EXP,  18, 236, 182, 20, L"导出循环 GIF 动画...", true, true);

    db.add_label(IDC_LBL_STAT, 216, 10, 350, 13, L"轨迹...", SS_ENDELLIPSIS | SS_NOPREFIX);
    db.add_static_notify(IDC_CANVAS, 216, 26, 350, 240);

    db.add_button(IDCANCEL, 510, 274, 56, 18, L"关闭");

    db.run(pParent.hwnd, proc, reinterpret_cast<LPARAM>(&st));
    if (st.exported && outExportedGifPath) {
        *outExportedGifPath = st.exported_path;
    }
    return st.exported;
}

// ============================================================================
// Stage 26B: Full Modal Dialogs Bilingual Self-Audit (53 Dialogs >= 49)
// ============================================================================
inline int AuditAll49DialogsBilingual(std::vector<std::wstring>& outFailures) {
    outFailures.clear();
    struct LangGuard {
        bool prev;
        explicit LangGuard() noexcept : prev(m11::i18n::IsEnglish()) {
            m11::i18n::SetEnglish(true);
        }
        ~LangGuard() noexcept {
            m11::i18n::SetEnglish(prev);
        }
    } guard;

    auto has_cjk = [](const std::wstring& s) noexcept -> bool {
        for (wchar_t ch : s) {
            const unsigned int u = static_cast<unsigned int>(ch);
            if ((u >= 0x4E00u && u <= 0x9FFFu) ||
                (u >= 0x3400u && u <= 0x4DBFu) ||
                (u >= 0xF900u && u <= 0xFAFFu) ||
                (u >= 0x3000u && u <= 0x303Fu) ||
                (u >= 0xFF00u && u <= 0xFFEFu)) {
                return true;
            }
        }
        return false;
    };

    struct DialogAuditEntry {
        const wchar_t* name;
        std::wstring title;
        const wchar_t* btn1;
        const wchar_t* btn2;
        const wchar_t* label1;
        const wchar_t* label2;
    };

    const std::vector<DialogAuditEntry> entries = {
        { L"ShowLevelingDlg", dlg_detail::loc_dlg_title(277u, L"校平（表面）"), L"确定", L"取消", L"要移除的平面 / 校平方式", L"最小二乘平面（LSPL）" },
        { L"ShowFormRemovalDlg", dlg_detail::loc_dlg_title(337u, L"去除形状（表面）"), L"确定", L"取消", L"要除去的几何形状", L"平面 1 阶 — 最小二乘平面 (LSPL)" },
        { L"ShowFilterSettingsDlg", dlg_detail::loc_cmd_label(133u, L"滤波器设置"), L"确定", L"取消", L"滤波器类型:", L"截止（嵌套索引） λc" },
        { L"ShowThresholdDlg", dlg_detail::loc_dlg_title(276u, L"阈值处理（表面）"), L"确定", L"取消", L"阈值参考基准", L"百分比 (%)" },
        { L"ShowZScaleOffsetDlg", dlg_detail::loc_dlg_title(14024u, L"调整 Z 偏移"), L"确定", L"取消", L"Z 位移方法 (Z' = Z × Z缩放 + Z偏移)", L"Z 缩放:" },
        { L"ShowParticlePoreDlg", dlg_detail::loc_dlg_title(1907u, L"颗粒与孔洞分割分析"), L"确定应用", L"取消", L"分割特征目标", L"峰颗粒分割 (Peaks — 高于阈值岛屿)" },
        { L"ShowViewAxisPropsDlg", dlg_detail::loc_dlg_title(2083u, L"X/Y/Z 轴的设置"), L"确定", L"取消", L"3D 渲染与案例调色板", L"3D Z 放大倍率:" },
        { L"ShowAnnotationDlg", dlg_detail::loc_dlg_title(10658u, L"编辑标签"), L"确定", L"取消", L"标注类型:", L"标签文本:" },
        { L"ShowToleranceCalcDlg", dlg_detail::loc_dlg_title(10760u, L"定义公差限制"), L"确定", L"取消", L"在‘结果管理器’与报告中启用公差限制 (合格/超差)", L"监控参数 (41):" },
        { L"ShowTextPromptDlg", dlg_detail::loc_dlg_title(10645u, L"重新命名当前案例"), L"确定", L"取消", L"名称:", nullptr },
        { L"ShowWelcomeTemplateDlg", L"欢迎使用 MountainsLab\x00AE Premium 11 便携专业版 (VS2022 x64 Release 无锁版)", L"四视图分析报告模板 (2D/3D/剖面/Abbott)", L"关闭", L"新建文档与加载样本", L"最近的文档与示例表面 (.sur / .pro)" },
        { L"ShowZoomDlg", dlg_detail::loc_dlg_title(1447u, L"缩放"), L"确定", L"取消", L"缩放因子", L"自定义：" },
        { L"ShowPageSetupDlg", dlg_detail::loc_dlg_title(10776u, L"页面大小选择"), L"确定", L"取消", L"使用纸张尺寸", L"纸张大小:" },
        { L"ShowResampleDlg", dlg_detail::loc_cmd_label(63106u, L"重新取样"), L"确定", L"取消", L"重采样空间分辨率缩放", L"缩放倍率:" },
        { L"ShowExtractRoiDlg", dlg_detail::loc_cmd_label(63155u, L"提取区域"), L"确定", L"取消", L"提取区域范围 (%) — 可在右图直接拖拽绿框", L"起始 X (%):" },
        { L"ShowTipDeconvDlg", dlg_detail::loc_cmd_label(63166u, L"尖端反褶积"), L"确定", L"取消", L"探针针尖几何模型", L"针尖半径 R (µm):" },
        { L"ShowMorphFilterDlg", dlg_detail::loc_cmd_label(63148u, L"形态滤波"), L"确定", L"取消", L"形态学运算类型", L"圆盘结构元半径:" },
        { L"ShowBandpassDlg", dlg_detail::loc_dlg_title(10917u, L"表面带通滤波"), L"确定", L"取消", L"ISO 16610-61 双高斯带通区间 W(λs) - W(λc)", L"短波截止 λs (µm):" },
        { L"ShowMathTransformDlg", L"数学运算与表面变换", L"确定", L"取消", L"点对点数学运算模式", L"0: 高度平方 z² (能量分布放大)" },
        { L"ShowStudiablePropsDlg", dlg_detail::tr_ui(L"案例材料信息 — 编辑属性", L"Studiable Properties — Edit"), L"确定", L"取消", L"案例材料基本信息", L"采样步长与校准参数" },
        { L"ShowResultCalculatorDlg", dlg_detail::loc_dlg_title(10899u, L"单个结果计算器"), L"添加到结果管理器", L"取消", L"计算器设置", L"求值结果: --" },
        { L"ShowPortableEngineStatusDlg", L"MountainsLab\x00AE Premium 11 便携专业版 — 本地引擎与模块状态", L"关闭", nullptr, L"全部本地可解耦计量引擎、渲染资源与 VC143 Release 运行时自检状态：", nullptr },
        { L"ShowPortableAboutDlg", L"关于 MountainsLab\x00AE Premium 11 便携专业版", L"确定", nullptr, nullptr, nullptr },
        { L"ShowPortableBackstageDlg", L"文件中心 — MountainsLab\x00AE Premium 11 便携专业版", L"返回工作区", L"打开选中样本", L"文档操作、导出与设置", L"便携样本库 (<exe_dir>\\samples)" },
        { L"ShowStitchingDlg", dlg_detail::loc_cmd_label(4227u, L"表面拼接"), L"应用", L"取消", L"网格阵列与扫描参数", L"行数:" },
        { L"ShowHyperspectralDlg", dlg_detail::loc_cmd_label(4151u, L"多通道 / 高光谱化学成像"), L"应用", L"取消", L"高光谱立方体数据源", L"加载 Si/PMMA 拉曼立方体" },
        { L"ShowColocalizationDlg", dlg_detail::loc_cmd_label(4302u, L"真彩光学共定位"), L"应用", L"取消", L"共定位真彩图像源", L"加载配套光学真彩图" },
        { L"ShowSurfaceSubtractDlg", dlg_detail::loc_cmd_label(4228u, L"表面减法差分"), L"确定", L"取消", L"对比表面 B 数据源", L"自动 XY 相位相关对齐与基准配准" },
        { L"ShowBatchProcessDlg", dlg_detail::tr_ui(L"多样本批量统计与 SPC 控制图", L"Batch Statistics & SPC Control Chart"), L"导出批次汇总 CSV...", L"关闭", L"统计参数与控制限 (LCL / UCL)", L"参数:" },
        { L"ShowMaskEditorDlg", L"编辑表面缺陷掩膜 (Mask Editor)", L"确定", L"取消", L"选择工具", L"涂抹模式" },
        { L"ShowMultiDropActionDlg", L"多文件拖放批量处理", L"确定", L"取消", L"已拖入多个计量文件:", L"送入多样本批次 SPC 统计" },
        { L"ShowTemplateGalleryDlg", L"行业标准报告模板画廊 & .m11tpl 管理", L"立即套用选中模板", L"取消", L"用户自定义模板 (<exe_dir>\\templates\\*.m11tpl)", L"保存当前算子+多页版式为 .m11tpl..." },
        { L"ShowReportHeaderSetupDlg", L"定制化报告页眉 / 页脚与实验室标识", L"确定", L"取消", L"报告页眉与溯源信息", L"报告主标题:" },
        { L"ShowMotifAnalysisDlg", L"ISO 12085 轮廓图形参数法 (Motif R/W) 分析", L"确定", L"取消", L"Motif 合并限制间距 (µm)", L"粗糙度限制 A (µm):" },
        { L"ShowHelpQuickGuideDlg", L"MountainsLab\x00AE Premium 11 便携专业版 — 快速入门与全套速查", L"关闭", nullptr, L"全套快捷键与交互指南", L"支持格式与 7 类交付包" },
        { L"ShowProductConfigDlg", L"MountainsLab\x00AE 11 Portable — Product & Module Configuration", L"确定", L"取消", dlg_detail::tr_ui(L"产品级别的配置", L"Product & Module Configuration"), nullptr },
        { L"ShowCdTrenchDlg", L"SEMI P47 半导体临界尺寸与沟槽分析 (CD / LER / LWR)", L"应用", L"取消", L"CD / 沟槽参数设置", L"栅线方向:" },
        { L"ShowShellCadCompareDlg", L"Shell CAD 自由曲面网格形态偏差比对 (6-DOF ICP / GD&T)", L"应用", L"取消", L"名义模型与配准设置", L"参考名义曲面:" },
        { L"ShowSem3DReconDlg", L"SEM 四象限背散射光度立体 3D 重建 (MountainsSEM\x00AE)", L"应用", L"取消", L"四象限 BSE 输入与光度参数", L"北 N:" },
        { L"ShowSemColorizeDlg", L"MountainsSEM\x00AE 显微图像多相伪彩着色配置", L"应用", L"取消", L"相分割与色彩映射", L"相数量 (2..5):" },
        { L"ShowOutliersRemoveDlg", L"去除离群点与局部毛刺 (实时对比预览)", L"应用去除", L"取消", L"离群点判定阈值", L"σ-阈值 (1.5..6.0):" },
        { L"ShowAfmForceCurveDlg", L"MountainsSPIP\x00AE AFM 力曲线纳米力学压痕分析 (Hertz / DMT / Sneddon)", L"应用", L"取消", L"力曲线数据源与探针力学参数", L"内置示例 / 外部力曲线:" },
        { L"ShowFiberAnalysisDlg", L"MountainsSPIP\x00AE 纤维直径分布与极坐标取向分析", L"应用", L"取消", L"纤维分割与骨架修剪参数", L"Otsu 自动阈值分割" },
        { L"ShowThicknessAnalysisDlg", L"薄板 / 涂覆层双轮廓厚度分布分析 (Thickness Study)", L"应用", L"取消", L"双轮廓与包络参数设置", L"计算方式:" },
        { L"ShowForceVolumeDlg", L"AFM 力学阵列映射分析 (Force Volume Mapping)", L"应用", L"取消", L"力阵列源文件与拟合模型", L"Force Volume 路径 (.sur):" },
        { L"ShowTomographyCubeDlg", L"多通道 3D 层析成像立方体切片与元素合成 (Tomography Cube)", L"应用", L"取消", L"层析体通道与正交切片控制", L"层析立方体文件 (.sur):" },
        { L"ShowSmartFlowManagerDlg", L"SmartFlow 智能批处理流程管理器", L"运行选中流程", L"关闭", L"已保存分析流程 (portable_smartflows.ini)", L"将当前算子链路另存为 SmartFlow" },
        { L"ShowGlobalOpPrefsDlg", L"全局算子默认参数与渲染首选项", L"保存应用", L"取消", L"ISO 16610 默认截止波长 λc", L"默认 λc (µm):" },
        { L"ShowExamplesBrowserDlg", L"7 大学科计量示例数据浏览器 (Examples Browser)", L"打开选中示例", L"取消", L"学科领域分组", L"可用测量样本与校准标准件" },
        { L"ShowStandaloneLicenseInfoDlg", L"便携版架构与模块化能力信息", L"确定", nullptr, nullptr, nullptr },
        { L"ShowSpatialFilterDlg", L"空间卷积核滤波 (Spatial Filter & XML Kernel)", L"应用卷积", L"取消", L"卷积核选择与矩阵权重", L"卷积核预设 / XML:" },
        { L"ShowFftSpectrumFilterDlg", L"2D FFT 频谱掩膜交互滤波 (Frequency Spectrum Filter)", L"应用滤波", L"取消", L"频域掩膜参数与快捷预设", L"频谱滤波模式:" },
        { L"Show3DTrajectoryGifDlg", L"3D 相机轨迹动画与循环 GIF 导出 (.trj)", L"导出循环 GIF 动画...", L"关闭", L"轨迹预设与输出参数", L"选择 .trj 空间轨迹:" }
    };

    auto check_field = [&](const wchar_t* dlg_name, const wchar_t* field, const std::wstring& val) {
        if (val.empty()) {
            outFailures.push_back(std::wstring(dlg_name) + L" [" + field + L"] is empty");
        } else if (has_cjk(val)) {
            outFailures.push_back(std::wstring(dlg_name) + L" [" + field + L"] untranslated CJK: " + val);
        }
    };

    for (const auto& e : entries) {
        const std::wstring title_en = dlg_detail::translate_ui_if_en(e.title.c_str());
        check_field(e.name, L"title", title_en);
        if (e.btn1) check_field(e.name, L"btn1", dlg_detail::translate_ui_if_en(e.btn1));
        if (e.btn2) check_field(e.name, L"btn2", dlg_detail::translate_ui_if_en(e.btn2));
        if (e.label1) check_field(e.name, L"label1", dlg_detail::translate_ui_if_en(e.label1));
        if (e.label2) check_field(e.name, L"label2", dlg_detail::translate_ui_if_en(e.label2));
    }

    for (int d = 0; d <= 7; ++d) {
        check_field(L"ShowExamplesBrowserDlg", L"discipline", stage23_detail::discipline_name(d));
    }
    const auto flows = BuildDefaultSmartFlows();
    for (const auto& f : flows) {
        check_field(L"ShowSmartFlowManagerDlg", L"flow.name", f.name);
        check_field(L"ShowSmartFlowManagerDlg", L"flow.desc", f.desc);
    }
    const auto b_row = dlg_detail::format_sample_list_row(L"C:\\samples\\3D Step Height.sur");
    if (b_row.find(L"\\") != std::wstring::npos || b_row.find(L"[") == std::wstring::npos) {
        outFailures.push_back(L"ShowPortableBackstageDlg [format_sample_list_row] unexpected format: " + b_row);
    }
    const wchar_t* cad_noms[4] = {
        L"拟合基准平面 (Plane)", L"解析柱面 (Cylinder)", L"解析球面 (Sphere)", L"解析非球面 (Asphere)"
    };
    for (const wchar_t* nm : cad_noms) {
        check_field(L"ShowShellCadCompareDlg", L"nominal_label", dlg_detail::translate_ui_if_en(nm));
    }
    for (int p = 0; p < m11::lut::kPaletteCount; ++p) {
        check_field(L"ShowViewAxisPropsDlg", L"palette_name", m11::lut::GetPaletteName(p, true));
    }
    check_field(L"ShowViewAxisPropsDlg", L"contours_2d", dlg_detail::translate_ui_if_en(L"2D 等高线叠加"));
    check_field(L"ShowViewAxisPropsDlg", L"xy_marginals_2d", dlg_detail::translate_ui_if_en(L"2D 正交双截面"));
    check_field(L"ShowViewAxisPropsDlg", L"cutaway_3d", dlg_detail::translate_ui_if_en(L"3D 剖切截面"));
    check_field(L"ShowBatchProcessDlg", L"pdf_book_btn", dlg_detail::translate_ui_if_en(L"导出多页批处理 PDF 报告册..."));
    check_field(L"ShowPortableBackstageDlg", L"html_btn", dlg_detail::translate_ui_if_en(L"HTML 网页报告"));
    check_field(L"ShowPortableBackstageDlg", L"subfigs_btn", dlg_detail::translate_ui_if_en(L"论文单框组图"));
    check_field(L"ShowPortableBackstageDlg", L"samples_tab", dlg_detail::translate_ui_if_en(L"内置样本库"));
    check_field(L"ShowPortableBackstageDlg", L"mru_tab", dlg_detail::translate_ui_if_en(L"最近打开"));
    check_field(L"ShowPortableBackstageDlg", L"mru_group", dlg_detail::translate_ui_if_en(L"最近打开 (%LOCALAPPDATA%)"));
    check_field(L"ShowPortableBackstageDlg", L"mru_empty", dlg_detail::translate_ui_if_en(L"暂无最近打开记录"));
    check_field(L"ShowHelpQuickGuideDlg", L"matrix_30_tab", dlg_detail::translate_ui_if_en(L"计量能力矩阵 (30 视图)"));
    double zlo_chk = 0.0, zhi_chk = 0.0;
    if (!dlg_detail::zero_ref_display_range(18161641.2, 18161690.4, zlo_chk, zhi_chk) ||
        zlo_chk != 0.0 || std::abs(zhi_chk - 49.2) > 1e-5) {
        outFailures.push_back(L"zero_ref_display_range failed on offset surface check");
    }
    return static_cast<int>(entries.size());
}

} // namespace m11::ui

namespace m11 {
namespace pdlg = ui;
} // namespace m11
