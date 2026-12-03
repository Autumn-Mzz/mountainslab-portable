#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WINDOWS_
#include <windows.h>
#endif
#include <commdlg.h>
#include <objidl.h>
#include <gdiplus.h>
#include <gl/gl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "m11_compute_engine.hpp"
#include "m11_colorbar_lut.hpp"
#include "m11_gl_mre_renderer.hpp"
#include "m11_sem_module.hpp"
#include "m11_hyperspectral.hpp"
#include "m11_coloc_subtract.hpp"
#include "m11_batch_stats.hpp"
#include "m11_i18n_lang.hpp"

namespace m11 {

// ============================================================================
// 1. Theme, Palette & Formatting Utilities
// ============================================================================

struct ThemeColors {
    COLORREF bg_app;
    COLORREF bg_panel;
    COLORREF bg_card;
    COLORREF bg_ribbon;
    COLORREF bg_header;
    COLORREF border;
    COLORREF text;
    COLORREF text_dim;
    COLORREF accent;
    COLORREF accent_blue;
    COLORREF ok;
};

// MountainsLab 11.1 Dark Petroleum Blue (OFFICE2016WORDBLUEGRADIENT_INI)
inline constexpr ThemeColors kDarkTheme = {
    RGB(11, 47, 76),
    RGB(13, 32, 46),
    RGB(13, 32, 46),
    RGB(9, 49, 79),
    RGB(11, 47, 76),
    RGB(47, 99, 127),
    RGB(240, 240, 240),
    RGB(165, 190, 210),
    RGB(252, 195, 10),
    RGB(65, 158, 217),
    RGB(12, 105, 12),
};

inline constexpr ThemeColors kLightTheme = {
    RGB(231, 237, 245),
    RGB(247, 249, 252),
    RGB(255, 255, 255),
    RGB(243, 246, 250),
    RGB(11, 51, 92),
    RGB(198, 211, 227),
    RGB(22, 36, 54),
    RGB(84, 105, 130),
    RGB(217, 119, 6),
    RGB(2, 132, 199),
    RGB(22, 163, 74),
};

inline const ThemeColors& theme_colors(bool dark_theme) {
    return dark_theme ? kDarkTheme : kLightTheme;
}

inline Gdiplus::Color gdi_col(COLORREF c, BYTE a = 255) {
    return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}

inline void colormap_rgb(double t, int pal, bool pal_invert, uint8_t& r, uint8_t& g, uint8_t& b) {
    double u = (std::clamp)(t, 0.0, 1.0);
    if (pal_invert) u = 1.0 - u;
    m11::lut::eval_palette_lut_01(pal, u, r, g, b);
}

inline std::wstring fmt_num(double v) {
    if (!std::isfinite(v)) return L"-";
    double av = std::abs(v);
    if (av == 0.0) return L"0.0000";
    wchar_t buf[64]{};
    if (av < 1e-3 || av > 999999.0) std::swprintf(buf, 64, L"%.3e", v);
    else if (av >= 10000.0) std::swprintf(buf, 64, L"%.1f", v);
    else if (av >= 1000.0) std::swprintf(buf, 64, L"%.2f", v);
    else if (av >= 100.0) std::swprintf(buf, 64, L"%.3f", v);
    else std::swprintf(buf, 64, L"%.4f", v);
    return buf;
}

inline std::wstring fmt_sci(double v) {
    if (!std::isfinite(v)) return L"-";
    wchar_t buf[64]{};
    std::swprintf(buf, 64, L"%.2e", v);
    return buf;
}

inline std::wstring fmt_axis(double v) {
    if (!std::isfinite(v)) return L"-";
    const double av = std::abs(v);
    if (av < 1e-12) return L"0";
    wchar_t buf[48]{};
    if (av >= 1e6) std::swprintf(buf, 48, L"%.2e", v);
    else if (av >= 100.0 || (av >= 1.0 && std::abs(v - std::round(v)) < 1e-6)) std::swprintf(buf, 48, L"%lld", static_cast<long long>(std::llround(v)));
    else if (av >= 10.0) std::swprintf(buf, 48, L"%.1f", v);
    else if (av >= 0.01) std::swprintf(buf, 48, L"%.2f", v);
    else if (av >= 0.001) std::swprintf(buf, 48, L"%.3f", v);
    else std::swprintf(buf, 48, L"%.2e", v);
    return buf;
}

inline std::wstring fmt_sig4(double v) {
    if (!std::isfinite(v)) return L"-";
    const double av = std::abs(v);
    if (av == 0.0) return L"0";
    wchar_t buf[64]{};
    if (av >= 100000.0) std::swprintf(buf, 64, L"%.0f", v);
    else if (av >= 1000.0) std::swprintf(buf, 64, L"%.1f", v);
    else if (av >= 100.0) std::swprintf(buf, 64, L"%.1f", v);
    else if (av >= 10.0) std::swprintf(buf, 64, L"%.2f", v);
    else if (av >= 1.0) std::swprintf(buf, 64, L"%.3f", v);
    else if (av >= 1e-3) std::swprintf(buf, 64, L"%.4f", v);
    else std::swprintf(buf, 64, L"%.3e", v);
    return buf;
}

inline std::wstring format_chain_title(
    const mt::StudiableGrid& grid,
    const std::vector<mt::OpRecord>& ops
) {
    std::wstring stem = grid.name.empty() ? L"Surface" : grid.name;
    const size_t slash = stem.find_last_of(L"\\/");
    if (slash != std::wstring::npos) stem = stem.substr(slash + 1);
    const size_t dot = stem.find_last_of(L'.');
    if (dot != std::wstring::npos && dot > 0) {
        std::wstring ext = stem.substr(dot);
        for (auto& ch : ext) ch = static_cast<wchar_t>(std::towlower(ch));
        if (ext == L".sur" || ext == L".pro" || ext == L".mnt" || ext == L".csv" || ext == L".txt" ||
            ext == L".spm" || ext == L".vk4" || ext == L".opd" || ext == L".opdx") {
            stem = stem.substr(0, dot);
        }
    }
    if (ops.empty()) return stem;

    std::wstring chain = stem;
    for (const auto& op : ops) {
        std::wstring tag;
        if (op.op_id == "level_plane") tag = m11::i18n::Tr(L"已校平 (LSPL)", L"Leveled (LSPL)");
        else if (op.op_id == "level_tlspl") tag = m11::i18n::Tr(L"已校平 (TLSPL)", L"Leveled (TLSPL)");
        else if (op.op_id == "level_row") tag = m11::i18n::Tr(L"行调平", L"Row Aligned");
        else if (op.op_id == "form_poly2" || op.op_id == "form_poly3") tag = m11::i18n::Tr(L"去形状", L"Form Removed");
        else if (op.op_id == "fill_nmp") tag = m11::i18n::Tr(L"填充NMP", L"NMP Filled");
        else if (op.op_id == "remove_outliers") tag = m11::i18n::Tr(L"去奇异点", L"Outliers Removed");
        else if (op.op_id == "iso_gaussian_r") tag = m11::i18n::Tr(L"粗糙度(λc)", L"Roughness (λc)");
        else if (op.op_id == "iso_gaussian_w") tag = m11::i18n::Tr(L"波纹度(λc)", L"Waviness (λc)");
        else if (op.op_id == "spatial_custom_kernel") tag = m11::i18n::Tr(L"空间滤波", L"Spatial Filter");
        else if (op.op_id == "fft_spectrum_filter") tag = m11::i18n::Tr(L"FFT滤波", L"FFT Filter");
        else if (op.op_id == "rot90") tag = m11::i18n::Tr(L"顺时针旋转90°", L"Rotate 90° CW");
        else if (op.op_id == "rot270") tag = m11::i18n::Tr(L"逆时针旋转90°", L"Rotate 90° CCW");
        else tag = op.label;
        if (!tag.empty()) {
            chain += L" > ";
            chain += tag;
        }
    }
    return chain;
}

// ============================================================================
// 2. Document, Multi-Page, Layout & Illustration Annotation Model
// ============================================================================

struct DocAnnotation {
    int kind = 0; // 0:文本框, 1:纯文本, 2:屏幕说明便签, 3:气泡, 4:矩形, 5:椭圆, 6:箭头, 7:直线, 8:日期, 9:页码, 10:用户信息, 11:公司标志, 12:图像来自文件
    std::wstring text;
    std::wstring image_path;
    float norm_x = 0.55f;
    float norm_y = 0.08f;
    float norm_w = 0.18f;
    float norm_h = 0.10f;
    float target_nx = -1.0f;
    float target_ny = -1.0f;
    COLORREF bg_col = RGB(255, 250, 205);
    COLORREF border_col = RGB(24, 92, 148);

    void ensure_callout_target() noexcept {
        if (kind == 3 && (target_nx < 0.0f || target_ny < 0.0f)) {
            target_nx = (std::clamp)(norm_x - 0.03f, 0.02f, 0.98f);
            target_ny = (std::clamp)(norm_y + norm_h + 0.04f, 0.02f, 0.98f);
        }
    }
};

struct StudyFrameItem {
    int badge_num = 1;
    int kind = 0;          // 0:2D, 1:3D+ID, 2:Profile, 3:Study(Abbott/PSD/Particles)
    int study_submode = 0; // 0:Abbott, 1:PSD, 2:Particles/Pores
    float nx = 0.0f, ny = 0.0f, nw = 0.49f, nh = 0.49f;
    bool visible = true;
    bool selected = false;
    std::wstring custom_title;
    bool use_custom_style = false;
    int custom_palette_idx = 0;
    bool custom_pal_invert = false;
    double custom_z_amp = 1.4;
    bool custom_wireframe = false;
    bool custom_contours_2d = false;
    bool custom_xy_marginals_2d = false;
    bool use_custom_axis = false;
    double axis_z_min = 0.0;
    double axis_z_max = 0.0;
    int axis_xy_ticks = 5;
};

inline void get_paper_base_dims(int paper_size, bool landscape, int& outW, int& outH) {
    int pw = 794, ph = 1123;
    switch (paper_size) {
    case 1: pw = 1123; ph = 1587; break; // A3
    case 2: pw = 816;  ph = 1056; break; // Letter
    case 3: pw = 632;  ph = 1123; break; // 16:9 widescreen
    case 0:
    default: pw = 794; ph = 1123; break; // A4
    }
    if (landscape) {
        outW = (std::max)(pw, ph);
        outH = (std::min)(pw, ph);
    } else {
        outW = (std::min)(pw, ph);
        outH = (std::max)(pw, ph);
    }
}

struct A4SheetMetrics {
    int view_w = 0, view_h = 0, sb_size = 0;
    int sheet_x = 0, sheet_y = 0, sheet_w = 0, sheet_h = 0;
    int inner_x = 0, inner_y = 0, inner_w = 0, inner_h = 0;
    int band_w = 0;
    int max_scroll_x = 0, max_scroll_y = 0;
    RECT vscroll_track{}, vscroll_thumb{}, hscroll_track{}, hscroll_thumb{};
};

namespace detail {

inline std::vector<StudyFrameItem> make_layout_frames(int mode, bool landscape, int study_mode, int active_kind) {
    std::vector<StudyFrameItem> out(4);
    out[0].badge_num = 1; out[0].kind = 0; out[0].study_submode = 0;
    out[1].badge_num = 2; out[1].kind = 1; out[1].study_submode = 0;
    out[2].badge_num = 3; out[2].kind = 2; out[2].study_submode = 0;
    out[3].badge_num = 4; out[3].kind = 3; out[3].study_submode = study_mode;

    if (mode == 0) {
        int act = (std::clamp)(active_kind, 0, 3);
        for (int i = 0; i < 4; ++i) {
            out[static_cast<size_t>(i)].visible = (i == act);
            out[static_cast<size_t>(i)].selected = (i == act);
            out[static_cast<size_t>(i)].nx = 0.01f;
            out[static_cast<size_t>(i)].ny = 0.01f;
            out[static_cast<size_t>(i)].nw = 0.98f;
            out[static_cast<size_t>(i)].nh = 0.98f;
        }
    } else if (mode == 1) {
        if (landscape) {
            out[0].nx = 0.01f; out[0].ny = 0.01f; out[0].nw = 0.48f; out[0].nh = 0.98f; out[0].visible = true;
            out[1].nx = 0.51f; out[1].ny = 0.01f; out[1].nw = 0.48f; out[1].nh = 0.98f; out[1].visible = true;
        } else {
            out[0].nx = 0.01f; out[0].ny = 0.01f; out[0].nw = 0.98f; out[0].nh = 0.48f; out[0].visible = true;
            out[1].nx = 0.01f; out[1].ny = 0.51f; out[1].nw = 0.98f; out[1].nh = 0.48f; out[1].visible = true;
        }
        out[2].visible = false;
        out[3].visible = false;
        out[0].selected = true;
    } else {
        out[0].nx = 0.005f; out[0].ny = 0.005f; out[0].nw = 0.485f; out[0].nh = 0.505f; out[0].visible = true;
        out[1].nx = 0.505f; out[1].ny = 0.005f; out[1].nw = 0.490f; out[1].nh = 0.505f; out[1].visible = true;
        out[2].nx = 0.005f; out[2].ny = 0.525f; out[2].nw = 0.485f; out[2].nh = 0.470f; out[2].visible = true;
        out[3].nx = 0.505f; out[3].ny = 0.525f; out[3].nw = 0.490f; out[3].nh = 0.470f; out[3].visible = true;
        int act = (std::clamp)(active_kind, 0, 3);
        out[static_cast<size_t>(act)].selected = true;
    }
    return out;
}

} // namespace detail

struct DocPage {
    std::wstring title = L"表面形貌测量分析报告";
    int layout_mode = 2; // 0:单视图, 1:双视图(2D+3D), 2:四视图报告, 3:原版标杆报告
    bool frame_visible[4] = {true, true, true, true};
    int selected_vp = 0;
    int study_mode = 0;
    bool landscape_a4 = true;
    int paper_size = 0; // 0:A4, 1:A3, 2:Letter, 3:16:9
    COLORREF page_bg_color = RGB(255, 255, 255);
    int active_frame_idx = 0;
    bool show_filepath_banner = true;
    bool show_contours_2d = false;
    bool show_xy_marginals_2d = false;
    bool has_ref_profile = false;
    std::vector<double> ref_profile_y;
    double ref_ra_um = 0.0;
    double ref_mean_z = 0.0;
    double cursor_norm_x = 0.6392;
    double cursor_norm_y = 0.8039;
    bool prof_zoom_enabled = true;
    double prof_zoom_x0_um = 125.6;
    double prof_zoom_x1_um = 144.2;
    double light_azim_deg = 38.0;
    double light_elev_deg = 42.0;
    bool show_light_orb = true;
    double pan_3d_x = 0.0;
    double pan_3d_y = 0.0;
    bool ortho_3d = false;
    int caliper_mode = 0; // 0:default/off, 1:dual-caliper, 2:4-caliper ISO step&groove, 3:3-point arc radius
    double cal_c1 = 0.24, cal_c2 = 0.72;
    double cal2d_x0 = 0.22, cal2d_y0 = 0.32, cal2d_x1 = 0.78, cal2d_y1 = 0.68;
    double step_a1 = 0.10, step_a2 = 0.34, step_b1 = 0.56, step_b2 = 0.86;
    double arc_x[3] = { 0.28, 0.50, 0.72 };
    std::vector<std::array<double, 4>> extra_cutlines;
    m11::lut::InteractiveColorbarState colorbar;
    m11::sem::SemColorizeConfig sem_color_cfg;
    m11::spip::ForceCurveConfig afm_force_cfg;
    m11::spip::FiberAnalysisConfig fiber_cfg;
    m11::stage22::ThicknessConfig thickness_cfg;
    m11::stage22::ForceVolumeConfig force_vol_cfg;
    m11::stage22::TomographyConfig tomo_cfg;
    std::vector<StudyFrameItem> frames;
    std::vector<DocAnnotation> annotations;
};

struct CanvasViewState {
    bool dark_theme = true;
    int selected_vp = 0;     // 0:[1]伪色视图, 1:[2]3D+身份证, 2:[3]剖面轮廓, 3:[4]Abbott/PSD/颗粒
    int palette_idx = 0;     // 0:Digital Surf Rainbow, 1:Viridis, 2:Copper, 3:Gray
    bool pal_invert = false;
    int study_mode = 0;      // 0:Abbott, 1:PSD, 2:Particles/Pores

    int layout_mode = 2;     // 0:single, 1:dual 2D+3D, 2:4-frame quad, 3:benchmark report
    bool frame_visible[4] = {true, true, true, true};
    bool fullscreen_frame = false;
    bool frame_border = true;
    bool frame_fill = true;
    bool frame_title = true;
    bool cursor_active = true;
    bool colorbar_hist = true;
    bool show_contours_2d = false;
    bool show_xy_marginals_2d = false;
    bool show_2d_loupe = false;
    bool runtime_alt_loupe = false;
    bool cutaway_3d = false;
    bool display_z_in_nm = false;
    bool show_2d_roi_stats = false;
    double roi_nx0 = 0.25;
    double roi_ny0 = 0.25;
    double roi_nx1 = 0.75;
    double roi_ny1 = 0.75;
    bool runtime_interactive_drag = false;
    uint64_t grid_revision = 1;

    bool show_dots = true;
    bool show_grid_lines = false;
    bool snap_grid = true;
    bool show_margins = true;
    bool show_nonprint = false;
    bool doc_locked = false;
    bool landscape_a4 = true;
    int paper_size = 0; // 0:A4, 1:A3, 2:Letter, 3:16:9
    bool screen_frames_only = false;
    bool for_export = false;
    double page_zoom = 1.0;
    int bg_mode = 0;         // 0:A4白纸, 1:浅灰背景, 2:无纸张深色画布

    bool continuous_pages = false;
    double scroll_x = 0.0;
    double scroll_y = 0.0;
    COLORREF page_bg_color = RGB(255, 255, 255);
    std::wstring user_info_text = L"检验员: MountainsLab Metrology";
    int active_frame_idx = 0;
    int selected_annot_idx = -1;
    std::vector<StudyFrameItem> frames;

    bool show_filepath_banner = true;
    int hovered_frame_idx = -1;
    double cursor_norm_x = 0.6392;
    double cursor_norm_y = 0.8039;
    bool prof_zoom_enabled = true;
    double prof_zoom_x0_um = 125.6;
    double prof_zoom_x1_um = 144.2;

    // Cached rectangles in unscaled A4 paper pixel coords [0..paper_w, 0..paper_h]
    mutable RECT a4_2d_plot_rc{};
    mutable RECT a4_2d_colorbar_rc{};
    mutable RECT a4_prof_plot_rc{};
    mutable RECT a4_prof_zoom_btn_rc{};
    mutable RECT a4_light_orb_rc{};
    mutable RECT a4_3d_plot_rc{};
    mutable RECT a4_3d_colorbar_rc{};
    mutable RECT a4_hyper_left_rc{};
    mutable RECT a4_hyper_right_rc{};
    mutable RECT a4_coloc_plot_rc{};
    mutable RECT a4_vol_plot_rc{};
    mutable RECT a4_fv_map_rc{};
    mutable RECT a4_tomo_xy_rc{};
    mutable RECT a4_tomo_xz_rc{};
    mutable RECT a4_tomo_yz_rc{};
    mutable int hovered_cb_handle = -1;
    mutable bool hovered_cb_zone = false;
    int hovered_quick_max_frame_idx = -1;
    mutable A4SheetMetrics last_a4_metrics{};

    // Step 14 Robust LUT, Volume Smr1/Smr2 & Custom Report Header/Footer
    bool auto_robust_lut = false;
    m11::lut::InteractiveColorbarState colorbar;
    m11::sem::SemColorizeConfig sem_color_cfg;
    m11::spip::ForceCurveConfig afm_force_cfg;
    m11::spip::FiberAnalysisConfig fiber_cfg;
    m11::stage22::ThicknessConfig thickness_cfg;
    m11::stage22::ForceVolumeConfig force_vol_cfg;
    m11::stage22::TomographyConfig tomo_cfg;
    double vol_smr1_pct = 10.0;
    double vol_smr2_pct = 80.0;
    std::wstring report_title = L"表面形貌测量分析报告";
    std::wstring lab_name = L"表面微纳计量实验室";
    std::wstring operator_name = L"MountainsLab Metrology";
    std::wstring instrument_model = L"White-Light / Confocal 3D";
    bool show_header_logo = true;
    int footer_style = 0; // 0: 第 X 页 / 共 Y 页 · 实验室/操作员, 1: Page X of Y · 仪器型号, 2: 极简仅页码

    // Step 9 Multimodal Data (Hyperspectral Cube & True-Color Colocalization)
    m11::hyper::HyperspectralCube hyper_cube;
    m11::coloc::ColocLayerData coloc_layer;
    bool coloc_overlay_3d = true;

    // Step 11 Batch SPC Summary
    m11::batch::BatchSpcSummary batch_spc;

    // Interactive 3D LightOrb & Caliper modes
    double light_azim_deg = 38.0;
    double light_elev_deg = 42.0;
    bool show_light_orb = true;

    int caliper_mode = 0; // 0:default/off, 1:dual-caliper, 2:4-caliper ISO step&groove, 3:3-point arc radius
    double cal_c1 = 0.24, cal_c2 = 0.72;
    double cal2d_x0 = 0.22, cal2d_y0 = 0.32, cal2d_x1 = 0.78, cal2d_y1 = 0.68;
    double step_a1 = 0.10, step_a2 = 0.34, step_b1 = 0.56, step_b2 = 0.86;
    double arc_x[3] = { 0.28, 0.50, 0.72 };

    std::wstring doc_note = L"表面形貌测量分析报告";
    std::wstring vp_titles[4] = {
        L"表面的伪色视图",
        L"3D 视图 & 身份证 (Identity card)",
        L"剖面轮廓 · P/W/R & 台阶高度",
        L"Abbott-Firestone 承载率曲线"
    };

    // 3D Camera & Z Amplification
    double z_amp = 1.4;
    bool wireframe = false;
    double rot_yaw = 0.62;
    double rot_pitch = 0.56;
    double zoom_3d = 1.0;
    double pan_3d_x = 0.0;
    double pan_3d_y = 0.0;
    bool ortho_3d = false;
    double shell_yaw = 0.0;
    double shell_pitch = 0.0;
    double shell_zoom = 0.0;

    // Profile Cutline & Step Height Bands
    double cut_x0 = 0.0, cut_y0 = 0.5, cut_x1 = 1.0, cut_y1 = 0.5;
    double step_x1 = 0.35, step_x2 = 0.65;
    bool band_p = true, band_w = true, band_r = true;
    std::vector<std::array<double, 4>> extra_cutlines;
    bool free_cutline_armed = false;
    bool free_cutline_dragging = false;
    double free_drag_x0 = 0.0, free_drag_y0 = 0.0, free_drag_x1 = 0.0, free_drag_y1 = 0.0;

    // Smart Snap Alignment Guides (0..1 normalized inside inner bounds; transient UI overlay)
    std::vector<float> snap_guides_v;
    std::vector<float> snap_guides_h;

    // Stage 29D: Factory QC Tolerance Monitoring
    bool tol_enabled = false;
    int tol_param_idx = 0; // 0..40 (default 0: Sa)
    double tol_min = 0.0;
    double tol_max = 0.0;

    // Stage 31C: Lockable Reference Profile A/B Overlay
    bool has_ref_profile = false;
    std::vector<double> ref_profile_y;
    double ref_ra_um = 0.0;
    double ref_mean_z = 0.0;

    // Runtime zero-copy overrides during export or per-frame custom rendering
    mutable bool runtime_export_active = false;
    mutable bool runtime_style_active = false;
    mutable int runtime_palette_idx = 0;
    mutable bool runtime_pal_invert = false;
    mutable double runtime_z_amp = 1.4;
    mutable bool runtime_wireframe = false;
    mutable bool runtime_contours_2d = false;
    mutable bool runtime_xy_marginals_2d = false;
    mutable bool runtime_axis_active = false;
    mutable double runtime_axis_z_min = 0.0;
    mutable double runtime_axis_z_max = 0.0;
    mutable int runtime_axis_xy_ticks = 5;

    std::vector<DocPage> pages;
    int current_page = 0;
    std::vector<DocAnnotation> annotations;
    std::vector<mt::OpRecord> applied_ops_snapshot;
    std::vector<mt::CustomUserVar> custom_vars_snapshot;

    static const wchar_t* default_frame_title_for_kind(int kind, int submode = 0) {
        return m11::i18n::StudyFrameTitle(kind, submode);
    }

    POINT a4_to_client_pt(POINT a4Pt, const A4SheetMetrics& m) const {
        const double z = (std::clamp)(page_zoom, 0.25, 4.0);
        const int page_gap = 24;
        const int page_count = (continuous_pages && pages.size() > 1)
                             ? static_cast<int>(pages.size()) : 1;
        const int active_idx = (continuous_pages && pages.size() > 1)
                             ? (std::clamp)(current_page, 0, page_count - 1) : 0;
        const int active_sheet_y = m.sheet_y + active_idx * (m.sheet_h + page_gap);
        return POINT{
            m.sheet_x + static_cast<LONG>(std::lround(static_cast<double>(a4Pt.x) * z)),
            active_sheet_y + static_cast<LONG>(std::lround(static_cast<double>(a4Pt.y) * z))
        };
    }

    POINT a4_to_client_pt(POINT a4Pt) const {
        return a4_to_client_pt(a4Pt, last_a4_metrics);
    }

    POINT client_to_a4_pt(POINT clientPt, const A4SheetMetrics& m) const {
        const double z = (std::clamp)(page_zoom, 0.25, 4.0);
        const int page_gap = 24;
        const int page_count = (continuous_pages && pages.size() > 1)
                             ? static_cast<int>(pages.size()) : 1;
        const int active_idx = (continuous_pages && pages.size() > 1)
                             ? (std::clamp)(current_page, 0, page_count - 1) : 0;
        const int active_sheet_y = m.sheet_y + active_idx * (m.sheet_h + page_gap);
        return POINT{
            static_cast<LONG>(std::lround(static_cast<double>(clientPt.x - m.sheet_x) / z)),
            static_cast<LONG>(std::lround(static_cast<double>(clientPt.y - active_sheet_y) / z))
        };
    }

    POINT client_to_a4_pt(POINT clientPt) const {
        return client_to_a4_pt(clientPt, last_a4_metrics);
    }

    RECT a4_to_client_rect(const RECT& a4Rc, const A4SheetMetrics& m) const {
        const POINT tl = a4_to_client_pt(POINT{a4Rc.left, a4Rc.top}, m);
        const POINT br = a4_to_client_pt(POINT{a4Rc.right, a4Rc.bottom}, m);
        return RECT{tl.x, tl.y, br.x, br.y};
    }

    RECT a4_to_client_rect(const RECT& a4Rc) const {
        return a4_to_client_rect(a4Rc, last_a4_metrics);
    }

    CanvasViewState() {
        frames = detail::make_layout_frames(layout_mode, landscape_a4, study_mode, selected_vp);
        active_frame_idx = 0;
        sync_legacy_from_frames();
    }

    void auto_pack_visible_frames_grid() {
        std::vector<size_t> vis_indices;
        vis_indices.reserve(frames.size());
        for (size_t i = 0; i < frames.size(); ++i) {
            if (frames[i].visible) vis_indices.push_back(i);
        }
        const int n = static_cast<int>(vis_indices.size());
        if (n <= 0) return;

        int cols = 1;
        int rows = 1;
        if (n == 1) {
            cols = 1; rows = 1;
        } else if (n == 2) {
            cols = landscape_a4 ? 2 : 1;
            rows = landscape_a4 ? 1 : 2;
        } else if (n <= 4) {
            cols = 2; rows = 2;
        } else if (n <= 6) {
            cols = landscape_a4 ? 3 : 2;
            rows = landscape_a4 ? 2 : 3;
        } else if (n <= 9) {
            cols = 3; rows = 3;
        } else {
            cols = landscape_a4 ? 4 : 3;
            rows = (n + cols - 1) / cols;
        }

        const float margin = 0.005f;
        const float gap = 0.014f;
        const float cell_w = (1.0f - 2.0f * margin - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
        const float cell_h = (1.0f - 2.0f * margin - gap * static_cast<float>(rows - 1)) / static_cast<float>(rows);

        for (int k = 0; k < n; ++k) {
            const int r = k / cols;
            const int c = k % cols;
            auto& f = frames[vis_indices[static_cast<size_t>(k)]];
            f.nx = margin + static_cast<float>(c) * (cell_w + gap);
            f.ny = margin + static_cast<float>(r) * (cell_h + gap);
            f.nw = (std::max)(0.08f, cell_w);
            f.nh = (std::max)(0.08f, cell_h);
        }
        sync_legacy_from_frames();
    }

    int insert_or_focus_study_frame(
        int kind,
        int submode = 0,
        const std::wstring& customTitle = L"",
        bool forceNew = false
    ) {
        auto focus_existing_on_current_page = [&]() -> int {
            if (forceNew) return -1;
            for (size_t i = 0; i < frames.size(); ++i) {
                const auto& f = frames[i];
                if (!f.visible) continue;
                if (f.kind == kind && f.study_submode == submode) {
                    for (auto& item : frames) item.selected = false;
                    frames[i].selected = true;
                    active_frame_idx = static_cast<int>(i);
                    fullscreen_frame = false;
                    sync_legacy_from_frames();
                    save_current_page_state();
                    return active_frame_idx;
                }
            }
            return -1;
        };

        const int hitSame = focus_existing_on_current_page();
        if (hitSame >= 0) return hitSame;

        if (layout_mode == 3) {
            save_current_page_state();
            int target_page = -1;
            for (size_t p_i = 0; p_i < pages.size(); ++p_i) {
                if (pages[p_i].layout_mode != 3) {
                    target_page = static_cast<int>(p_i);
                    break;
                }
            }
            if (target_page >= 0) {
                switch_to_page(target_page);
                const int hitOnTarget = focus_existing_on_current_page();
                if (hitOnTarget >= 0) return hitOnTarget;
            } else {
                insert_new_page();
            }
        }

        int maxBadge = 0;
        for (auto& f : frames) {
            maxBadge = (std::max)(maxBadge, f.badge_num);
            f.selected = false;
        }

        StudyFrameItem item;
        item.badge_num = maxBadge + 1;
        item.kind = kind;
        item.study_submode = submode;
        item.visible = true;
        item.selected = true;
        item.custom_title = customTitle;
        frames.push_back(std::move(item));

        active_frame_idx = static_cast<int>(frames.size()) - 1;
        fullscreen_frame = false;
        auto_pack_visible_frames_grid();
        sync_legacy_from_frames();
        save_current_page_state();
        return active_frame_idx;
    }

    void sync_legacy_from_frames() {
        for (int i = 0; i < 4; ++i) frame_visible[i] = false;
        int first_study_mode = study_mode;
        bool has_study = false;
        for (const auto& f : frames) {
            if (f.kind >= 0 && f.kind < 4) {
                if (f.visible) frame_visible[f.kind] = true;
                if (f.kind == 3 && !has_study) {
                    first_study_mode = f.study_submode;
                    has_study = true;
                }
            }
        }
        if (active_frame_idx >= 0 && active_frame_idx < static_cast<int>(frames.size())) {
            const auto& af = frames[static_cast<size_t>(active_frame_idx)];
            if (af.kind >= 0 && af.kind < 4) selected_vp = af.kind;
            if (af.kind == 3) study_mode = af.study_submode;
            else if (has_study) study_mode = first_study_mode;
        } else if (has_study) {
            study_mode = first_study_mode;
        }
    }

    void reset_frames_blank() {
        frames.clear();
        active_frame_idx = -1;
        fullscreen_frame = false;
        for (int i = 0; i < 4; ++i) frame_visible[i] = false;
        sync_legacy_from_frames();
    }

    void apply_benchmark_report_layout() {
        layout_mode = 3;
        landscape_a4 = false;
        fullscreen_frame = false;
        show_filepath_banner = true;
        show_margins = false;
        show_dots = true;
        show_grid_lines = false;
        bg_mode = 0;
        page_bg_color = RGB(255, 255, 255);
        scroll_x = 0.0;
        scroll_y = 0.0;

        frames.clear();
        frames.push_back({5,  1, 0, 0.015f, 0.036f, 0.640f, 0.288f, true, true,  L""});
        frames.push_back({6, 14, 0, 0.668f, 0.036f, 0.317f, 0.236f, true, false, L""});
        frames.push_back({2,  2, 0, 0.015f, 0.333f, 0.970f, 0.215f, true, false, L""});
        frames.push_back({1,  0, 0, 0.015f, 0.558f, 0.445f, 0.272f, true, false, L""});
        frames.push_back({4,  3, 0, 0.478f, 0.558f, 0.507f, 0.272f, true, false, L""});
        frames.push_back({3, 10, 3, 0.015f, 0.840f, 0.970f, 0.145f, true, false, L""});
        active_frame_idx = 0;
        hovered_frame_idx = -1;
        hovered_cb_handle = -1;
        hovered_cb_zone = false;
        selected_vp = 1;
        sync_legacy_from_frames();
    }

    void apply_template_layout(int mode) {
        if (mode == 3) {
            apply_benchmark_report_layout();
            return;
        }
        layout_mode = (std::clamp)(mode, 0, 2);
        fullscreen_frame = false;
        if (frames.size() < 4) {
            frames = detail::make_layout_frames(layout_mode, landscape_a4, study_mode, selected_vp);
            active_frame_idx = (layout_mode == 0) ? (std::clamp)(selected_vp, 0, 3) : 0;
            sync_legacy_from_frames();
            return;
        }
        if (layout_mode == 0) {
            int act = (active_frame_idx >= 0 && active_frame_idx < static_cast<int>(frames.size()))
                    ? active_frame_idx
                    : (std::clamp)(selected_vp, 0, static_cast<int>(frames.size()) - 1);
            for (size_t i = 0; i < frames.size(); ++i) {
                const bool is_act = (static_cast<int>(i) == act);
                frames[i].visible = is_act;
                frames[i].selected = is_act;
                if (is_act) {
                    frames[i].nx = 0.01f;
                    frames[i].ny = 0.01f;
                    frames[i].nw = 0.98f;
                    frames[i].nh = 0.98f;
                }
            }
            active_frame_idx = act;
        } else if (layout_mode == 1) {
            for (size_t i = 0; i < frames.size(); ++i) {
                frames[i].visible = (i < 2);
                frames[i].selected = (i == 0);
            }
            if (landscape_a4) {
                frames[0].nx = 0.01f; frames[0].ny = 0.01f; frames[0].nw = 0.48f; frames[0].nh = 0.98f;
                frames[1].nx = 0.51f; frames[1].ny = 0.01f; frames[1].nw = 0.48f; frames[1].nh = 0.98f;
            } else {
                frames[0].nx = 0.01f; frames[0].ny = 0.01f; frames[0].nw = 0.98f; frames[0].nh = 0.48f;
                frames[1].nx = 0.01f; frames[1].ny = 0.51f; frames[1].nw = 0.98f; frames[1].nh = 0.48f;
            }
            active_frame_idx = 0;
        } else {
            frames[0].nx = 0.005f; frames[0].ny = 0.005f; frames[0].nw = 0.485f; frames[0].nh = 0.505f;
            frames[1].nx = 0.505f; frames[1].ny = 0.005f; frames[1].nw = 0.490f; frames[1].nh = 0.505f;
            frames[2].nx = 0.005f; frames[2].ny = 0.525f; frames[2].nw = 0.485f; frames[2].nh = 0.470f;
            frames[3].nx = 0.505f; frames[3].ny = 0.525f; frames[3].nw = 0.490f; frames[3].nh = 0.470f;
            if (active_frame_idx < 0 || active_frame_idx >= 4) {
                active_frame_idx = 0;
            }
            for (size_t i = 0; i < frames.size(); ++i) {
                frames[i].visible = (i < 4);
                frames[i].selected = (i < 4 && static_cast<int>(i) == active_frame_idx);
            }
        }
        sync_legacy_from_frames();
    }

    void set_page_orientation(bool landscape) {
        if (landscape_a4 == landscape) return;
        landscape_a4 = landscape;
        if (layout_mode == 1 && frames.size() >= 2) {
            if (landscape_a4) {
                frames[0].nx = 0.01f; frames[0].ny = 0.01f; frames[0].nw = 0.48f; frames[0].nh = 0.98f;
                frames[1].nx = 0.51f; frames[1].ny = 0.01f; frames[1].nw = 0.48f; frames[1].nh = 0.98f;
            } else {
                frames[0].nx = 0.01f; frames[0].ny = 0.01f; frames[0].nw = 0.98f; frames[0].nh = 0.48f;
                frames[1].nx = 0.01f; frames[1].ny = 0.51f; frames[1].nw = 0.98f; frames[1].nh = 0.48f;
            }
        } else {
            for (auto& f : frames) {
                f.nx = (std::clamp)(f.nx, 0.0f, 0.92f);
                f.ny = (std::clamp)(f.ny, 0.0f, 0.92f);
                f.nw = (std::clamp)(f.nw, 0.08f, 1.0f - f.nx);
                f.nh = (std::clamp)(f.nh, 0.08f, 1.0f - f.ny);
            }
        }
        scroll_x = 0.0;
        scroll_y = 0.0;
        if (!pages.empty()) {
            int idx = (std::clamp)(current_page, 0, static_cast<int>(pages.size()) - 1);
            pages[static_cast<size_t>(idx)].landscape_a4 = landscape_a4;
        }
        sync_legacy_from_frames();
    }

    double calc_fit_whole_page_zoom(int client_w, int client_h) const {
        const double avail_w = static_cast<double>((std::max)(100, client_w - 28));
        const double avail_h = static_cast<double>((std::max)(100, client_h - 24));
        int bw = 1123, bh = 794;
        get_paper_base_dims(paper_size, landscape_a4, bw, bh);
        const double base_w = static_cast<double>(bw);
        const double base_h = static_cast<double>(bh);
        return (std::clamp)((std::min)(avail_w / base_w, avail_h / base_h), 0.25, 4.0);
    }

    double calc_fit_page_width_zoom(int client_w, int /*client_h*/) const {
        const double avail_w = static_cast<double>((std::max)(100, client_w - 28));
        int bw = 1123, bh = 794;
        get_paper_base_dims(paper_size, landscape_a4, bw, bh);
        return (std::clamp)(avail_w / static_cast<double>(bw), 0.25, 4.0);
    }

    void ensure_initial_page() {
        if (pages.empty()) {
            DocPage p;
            p.title = doc_note;
            p.layout_mode = layout_mode;
            for (int i = 0; i < 4; ++i) p.frame_visible[i] = frame_visible[i];
            p.selected_vp = selected_vp;
            p.study_mode = study_mode;
            p.landscape_a4 = landscape_a4;
            p.paper_size = paper_size;
            p.page_bg_color = page_bg_color;
            p.active_frame_idx = active_frame_idx;
            p.show_filepath_banner = show_filepath_banner;
            p.show_contours_2d = show_contours_2d;
            p.show_xy_marginals_2d = show_xy_marginals_2d;
            p.has_ref_profile = has_ref_profile;
            p.ref_profile_y = ref_profile_y;
            p.ref_ra_um = ref_ra_um;
            p.ref_mean_z = ref_mean_z;
            p.cursor_norm_x = cursor_norm_x;
            p.cursor_norm_y = cursor_norm_y;
            p.prof_zoom_enabled = prof_zoom_enabled;
            p.prof_zoom_x0_um = prof_zoom_x0_um;
            p.prof_zoom_x1_um = prof_zoom_x1_um;
            p.light_azim_deg = light_azim_deg;
            p.light_elev_deg = light_elev_deg;
            p.show_light_orb = show_light_orb;
            p.pan_3d_x = pan_3d_x;
            p.pan_3d_y = pan_3d_y;
            p.ortho_3d = ortho_3d;
            p.caliper_mode = caliper_mode;
            p.cal_c1 = cal_c1; p.cal_c2 = cal_c2;
            p.cal2d_x0 = cal2d_x0; p.cal2d_y0 = cal2d_y0; p.cal2d_x1 = cal2d_x1; p.cal2d_y1 = cal2d_y1;
            p.step_a1 = step_a1; p.step_a2 = step_a2; p.step_b1 = step_b1; p.step_b2 = step_b2;
            for (int k = 0; k < 3; ++k) p.arc_x[k] = arc_x[k];
            p.extra_cutlines = extra_cutlines;
            p.colorbar = colorbar;
            p.sem_color_cfg = sem_color_cfg;
            p.afm_force_cfg = afm_force_cfg;
            p.fiber_cfg = fiber_cfg;
            p.thickness_cfg = thickness_cfg;
            p.force_vol_cfg = force_vol_cfg;
            p.tomo_cfg = tomo_cfg;
            p.frames = frames;
            p.annotations = annotations;
            pages.push_back(std::move(p));
            current_page = 0;
        }
    }

    void save_current_page_state() {
        ensure_initial_page();
        int idx = (std::clamp)(current_page, 0, static_cast<int>(pages.size()) - 1);
        auto& pg = pages[static_cast<size_t>(idx)];
        pg.title = doc_note;
        pg.layout_mode = layout_mode;
        for (int i = 0; i < 4; ++i) pg.frame_visible[i] = frame_visible[i];
        pg.selected_vp = selected_vp;
        pg.study_mode = study_mode;
        pg.landscape_a4 = landscape_a4;
        pg.paper_size = paper_size;
        pg.page_bg_color = page_bg_color;
        pg.active_frame_idx = active_frame_idx;
        pg.show_filepath_banner = show_filepath_banner;
        pg.show_contours_2d = show_contours_2d;
        pg.show_xy_marginals_2d = show_xy_marginals_2d;
        pg.has_ref_profile = has_ref_profile;
        pg.ref_profile_y = ref_profile_y;
        pg.ref_ra_um = ref_ra_um;
        pg.ref_mean_z = ref_mean_z;
        pg.cursor_norm_x = cursor_norm_x;
        pg.cursor_norm_y = cursor_norm_y;
        pg.prof_zoom_enabled = prof_zoom_enabled;
        pg.prof_zoom_x0_um = prof_zoom_x0_um;
        pg.prof_zoom_x1_um = prof_zoom_x1_um;
        pg.light_azim_deg = light_azim_deg;
        pg.light_elev_deg = light_elev_deg;
        pg.show_light_orb = show_light_orb;
        pg.pan_3d_x = pan_3d_x;
        pg.pan_3d_y = pan_3d_y;
        pg.ortho_3d = ortho_3d;
        pg.caliper_mode = caliper_mode;
        pg.cal_c1 = cal_c1; pg.cal_c2 = cal_c2;
        pg.cal2d_x0 = cal2d_x0; pg.cal2d_y0 = cal2d_y0; pg.cal2d_x1 = cal2d_x1; pg.cal2d_y1 = cal2d_y1;
        pg.step_a1 = step_a1; pg.step_a2 = step_a2; pg.step_b1 = step_b1; pg.step_b2 = step_b2;
        for (int k = 0; k < 3; ++k) pg.arc_x[k] = arc_x[k];
        pg.extra_cutlines = extra_cutlines;
        pg.colorbar = colorbar;
        pg.sem_color_cfg = sem_color_cfg;
        pg.afm_force_cfg = afm_force_cfg;
        pg.fiber_cfg = fiber_cfg;
        pg.thickness_cfg = thickness_cfg;
        pg.force_vol_cfg = force_vol_cfg;
        pg.tomo_cfg = tomo_cfg;
        pg.frames = frames;
        pg.annotations = annotations;
    }

    void load_page_state(int idx) {
        if (pages.empty()) return;
        hovered_frame_idx = -1;
        hovered_cb_handle = -1;
        hovered_cb_zone = false;
        hovered_quick_max_frame_idx = -1;
        current_page = (std::clamp)(idx, 0, static_cast<int>(pages.size()) - 1);
        const auto& pg = pages[static_cast<size_t>(current_page)];
        doc_note = pg.title;
        layout_mode = pg.layout_mode;
        for (int i = 0; i < 4; ++i) frame_visible[i] = pg.frame_visible[i];
        selected_vp = pg.selected_vp;
        study_mode = pg.study_mode;
        landscape_a4 = pg.landscape_a4;
        paper_size = pg.paper_size;
        page_bg_color = pg.page_bg_color;
        active_frame_idx = pg.active_frame_idx;
        show_filepath_banner = pg.show_filepath_banner;
        show_contours_2d = pg.show_contours_2d;
        show_xy_marginals_2d = pg.show_xy_marginals_2d;
        has_ref_profile = pg.has_ref_profile;
        ref_profile_y = pg.ref_profile_y;
        ref_ra_um = pg.ref_ra_um;
        ref_mean_z = pg.ref_mean_z;
        cursor_norm_x = pg.cursor_norm_x;
        cursor_norm_y = pg.cursor_norm_y;
        prof_zoom_enabled = pg.prof_zoom_enabled;
        prof_zoom_x0_um = pg.prof_zoom_x0_um;
        prof_zoom_x1_um = pg.prof_zoom_x1_um;
        light_azim_deg = pg.light_azim_deg;
        light_elev_deg = pg.light_elev_deg;
        show_light_orb = pg.show_light_orb;
        pan_3d_x = pg.pan_3d_x;
        pan_3d_y = pg.pan_3d_y;
        ortho_3d = pg.ortho_3d;
        caliper_mode = pg.caliper_mode;
        cal_c1 = pg.cal_c1; cal_c2 = pg.cal_c2;
        cal2d_x0 = pg.cal2d_x0; cal2d_y0 = pg.cal2d_y0; cal2d_x1 = pg.cal2d_x1; cal2d_y1 = pg.cal2d_y1;
        step_a1 = pg.step_a1; step_a2 = pg.step_a2; step_b1 = pg.step_b1; step_b2 = pg.step_b2;
        for (int k = 0; k < 3; ++k) arc_x[k] = pg.arc_x[k];
        extra_cutlines = pg.extra_cutlines;
        colorbar = pg.colorbar;
        sem_color_cfg = pg.sem_color_cfg;
        afm_force_cfg = pg.afm_force_cfg;
        fiber_cfg = pg.fiber_cfg;
        thickness_cfg = pg.thickness_cfg;
        force_vol_cfg = pg.force_vol_cfg;
        tomo_cfg = pg.tomo_cfg;
        frames = pg.frames;
        if (frames.empty() && (pg.frame_visible[0] || pg.frame_visible[1] || pg.frame_visible[2] || pg.frame_visible[3])) {
            frames = detail::make_layout_frames(layout_mode, landscape_a4, study_mode, selected_vp);
            for (size_t i = 0; i < 4 && i < frames.size(); ++i) {
                frames[i].visible = pg.frame_visible[i];
            }
        }
        annotations = pg.annotations;
        if (selected_annot_idx >= static_cast<int>(annotations.size())) {
            selected_annot_idx = -1;
        }
        sync_legacy_from_frames();
    }

    void switch_to_page(int idx) {
        if (pages.empty()) return;
        save_current_page_state();
        load_page_state(idx);
    }

    void insert_new_page() {
        save_current_page_state();
        DocPage p;
        wchar_t buf[64]{};
        std::swprintf(buf, 64,
                      m11::i18n::IsEnglish() ? L"Surface Topography Report (Page %zu)" : L"表面形貌测量分析报告 (第 %zu 页)",
                      pages.size() + 1);
        p.title = buf;
        const int new_layout = (layout_mode == 3) ? 2 : layout_mode;
        const bool new_land = (layout_mode == 3) ? true : landscape_a4;
        p.layout_mode = new_layout;
        p.landscape_a4 = new_land;
        p.page_bg_color = page_bg_color;
        p.study_mode = study_mode;
        p.selected_vp = 0;
        p.active_frame_idx = 0;
        p.light_azim_deg = light_azim_deg;
        p.light_elev_deg = light_elev_deg;
        p.show_light_orb = show_light_orb;
        p.frames = detail::make_layout_frames(new_layout, new_land, study_mode, 0);
        for (size_t i = 0; i < 4 && i < p.frames.size(); ++i) {
            p.frame_visible[i] = p.frames[i].visible;
        }
        pages.insert(pages.begin() + current_page + 1, std::move(p));
        load_page_state(current_page + 1);
    }

    int duplicate_current_page() {
        save_current_page_state();
        const int src_idx = (std::clamp)(current_page, 0, static_cast<int>(pages.size()) - 1);
        DocPage dup = pages[static_cast<size_t>(src_idx)];
        const wchar_t* suf_zh = L" (\x526F\x672C)";
        const wchar_t* suf_en = L" (Copy)";
        const wchar_t* suf = m11::i18n::IsEnglish() ? suf_en : suf_zh;
        if (dup.title.empty()) {
            wchar_t buf[64]{};
            std::swprintf(buf, 64,
                          m11::i18n::IsEnglish() ? L"Surface Topography Report (Page %zu)" : L"表面形貌测量分析报告 (第 %zu 页)",
                          pages.size() + 1);
            dup.title = buf;
        } else if (dup.title.find(suf_zh) == std::wstring::npos && dup.title.find(suf_en) == std::wstring::npos) {
            dup.title += suf;
        }
        int next_badge = 1;
        for (auto& fr : dup.frames) {
            fr.badge_num = next_badge++;
        }
        const int new_idx = src_idx + 1;
        pages.insert(pages.begin() + new_idx, std::move(dup));
        load_page_state(new_idx);
        return new_idx;
    }

    void delete_current_page() {
        if (pages.size() <= 1) return;
        pages.erase(pages.begin() + current_page);
        if (current_page >= static_cast<int>(pages.size())) {
            current_page = static_cast<int>(pages.size()) - 1;
        }
        load_page_state(current_page);
    }

    void compute_frame_rects(int canvas_w, int canvas_h, RECT out_rcs[4], bool out_vis[4]) const {
        for (int i = 0; i < 4; ++i) {
            out_rcs[i] = {0, 0, 0, 0};
            out_vis[i] = false;
        }
        const int pad_l = show_margins ? 32 : 14;
        const int pad_r = 26;
        const int pad_top = 40;
        const int pad_bot = 26;
        const int inner_w = (std::max)(120, canvas_w - pad_l - pad_r);
        const int inner_h = (std::max)(100, canvas_h - pad_top - pad_bot);

        if (!frames.empty()) {
            if (fullscreen_frame) {
                int act = (active_frame_idx >= 0 && active_frame_idx < static_cast<int>(frames.size()))
                        ? active_frame_idx
                        : (std::clamp)(selected_vp, 0, static_cast<int>(frames.size()) - 1);
                const auto& f = frames[static_cast<size_t>(act)];
                if (f.visible && f.kind >= 0 && f.kind < 4) {
                    out_vis[f.kind] = true;
                    out_rcs[f.kind] = {pad_l, pad_top, pad_l + inner_w, pad_top + inner_h};
                }
                return;
            }
            for (const auto& f : frames) {
                if (!f.visible || f.kind < 0 || f.kind >= 4 || out_vis[f.kind]) continue;
                int x0 = pad_l + static_cast<int>(std::lround(static_cast<double>(f.nx) * inner_w));
                int y0 = pad_top + static_cast<int>(std::lround(static_cast<double>(f.ny) * inner_h));
                int fw = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(f.nw) * inner_w)));
                int fh = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(f.nh) * inner_h)));
                out_vis[f.kind] = true;
                out_rcs[f.kind] = {x0, y0, x0 + fw, y0 + fh};
            }
            return;
        }

        if (fullscreen_frame || layout_mode == 0) {
            int active = (std::clamp)(selected_vp, 0, 3);
            if (frame_visible[active]) {
                out_vis[active] = true;
                out_rcs[active] = {pad_l, pad_top, pad_l + inner_w, pad_top + inner_h};
            }
        } else if (layout_mode == 1) {
            int half_w = (inner_w - 8) / 2;
            for (int i = 0; i < 2; ++i) {
                if (frame_visible[i]) {
                    out_vis[i] = true;
                    int fx = pad_l + (i == 1 ? half_w + 8 : 0);
                    int fw = (i == 0) ? half_w : (inner_w - half_w - 8);
                    out_rcs[i] = {fx, pad_top, fx + fw, pad_top + inner_h};
                }
            }
        } else {
            int half_w = (inner_w - 8) / 2;
            int top_h = (inner_h - 8) * 52 / 100;
            int bot_h = inner_h - 8 - top_h;
            RECT rcs[4] = {
                {pad_l,              pad_top,             pad_l + half_w,     pad_top + top_h},
                {pad_l + half_w + 8, pad_top,             pad_l + inner_w,    pad_top + top_h},
                {pad_l,              pad_top + top_h + 8, pad_l + half_w,     pad_top + top_h + 8 + bot_h},
                {pad_l + half_w + 8, pad_top + top_h + 8, pad_l + inner_w,    pad_top + top_h + 8 + bot_h},
            };
            for (int i = 0; i < 4; ++i) {
                if (frame_visible[i]) {
                    out_vis[i] = true;
                    out_rcs[i] = rcs[i];
                }
            }
        }
    }
};

inline A4SheetMetrics compute_a4_metrics(
    int client_w,
    int client_h,
    const CanvasViewState& st,
    bool with_scrollbars = true,
    bool pure_sheet_export = false
) {
    A4SheetMetrics m{};
    m.view_w = (std::max)(1, client_w);
    m.view_h = (std::max)(1, client_h);
    m.sb_size = 0;

    const int avail_w = (std::max)(64, m.view_w);
    const int avail_h = (std::max)(64, m.view_h);
    const double z = (std::clamp)(st.page_zoom, 0.25, 4.0);
    int base_w = 1123, base_h = 794;
    get_paper_base_dims(st.paper_size, st.landscape_a4, base_w, base_h);
    const int margin = 20;
    const int page_gap = 24;

    if (st.screen_frames_only && !pure_sheet_export) {
        m.sheet_x = 8;
        m.sheet_y = 8;
        m.sheet_w = (std::max)(64, avail_w - 16);
        m.sheet_h = (std::max)(64, avail_h - 16);
        m.max_scroll_x = 0;
        m.max_scroll_y = 0;
        m.band_w = 0;
        m.inner_x = m.sheet_x + 4;
        m.inner_y = m.sheet_y + 4;
        m.inner_w = (std::max)(40, m.sheet_w - 8);
        m.inner_h = (std::max)(40, m.sheet_h - 8);
        return m;
    }

    m.sheet_w = (std::max)(64, static_cast<int>(std::lround(static_cast<double>(base_w) * z)));
    m.sheet_h = (std::max)(64, static_cast<int>(std::lround(static_cast<double>(base_h) * z)));

    const int page_count = (!pure_sheet_export && st.continuous_pages && st.pages.size() > 1)
                         ? static_cast<int>(st.pages.size()) : 1;
    const int stacked_h = (page_count == 1)
                        ? m.sheet_h
                        : (page_count * (m.sheet_h + page_gap) - page_gap);

    if (pure_sheet_export) {
        m.max_scroll_x = 0;
        m.max_scroll_y = 0;
        m.sheet_x = 0;
        m.sheet_y = 0;
    } else {
        if (m.sheet_w + 2 * margin <= avail_w) {
            m.max_scroll_x = 0;
            m.sheet_x = (avail_w - m.sheet_w) / 2;
        } else {
            m.max_scroll_x = (m.sheet_w + 2 * margin) - avail_w;
            const double sx = (std::clamp)(st.scroll_x, 0.0, static_cast<double>(m.max_scroll_x));
            m.sheet_x = margin - static_cast<int>(std::lround(sx));
        }

        if (stacked_h + 2 * margin <= avail_h) {
            m.max_scroll_y = 0;
            m.sheet_y = (avail_h - stacked_h) / 2;
        } else {
            m.max_scroll_y = (stacked_h + 2 * margin) - avail_h;
            const double sy = (std::clamp)(st.scroll_y, 0.0, static_cast<double>(m.max_scroll_y));
            m.sheet_y = margin - static_cast<int>(std::lround(sy));
        }
    }

    const int active_page_idx = (!pure_sheet_export && st.continuous_pages && st.pages.size() > 1)
                              ? (std::clamp)(st.current_page, 0, page_count - 1) : 0;
    const int active_sheet_y = m.sheet_y + active_page_idx * (m.sheet_h + page_gap);

    m.band_w = (!pure_sheet_export && st.show_margins && st.layout_mode != 3) ? static_cast<int>(std::lround(18.0 * z)) : 0;
    const int hdr_h = (st.layout_mode == 3)
                    ? static_cast<int>(std::lround(14.0 * z))
                    : static_cast<int>(std::lround(36.0 * z));
    const int pad_l = (st.layout_mode == 3)
                    ? static_cast<int>(std::lround(10.0 * z))
                    : (st.show_margins ? static_cast<int>(std::lround(12.0 * z)) : static_cast<int>(std::lround(10.0 * z)));
    const int pad_r = (st.layout_mode == 3)
                    ? static_cast<int>(std::lround(10.0 * z))
                    : (st.show_margins ? static_cast<int>(std::lround(16.0 * z)) : static_cast<int>(std::lround(10.0 * z)));
    const int pad_b = (st.layout_mode == 3)
                    ? static_cast<int>(std::lround(12.0 * z))
                    : (st.show_margins ? static_cast<int>(std::lround(22.0 * z)) : static_cast<int>(std::lround(18.0 * z)));

    m.inner_x = m.sheet_x + m.band_w + pad_l;
    m.inner_y = active_sheet_y + hdr_h;
    m.inner_w = (std::max)(40, m.sheet_w - m.band_w - pad_l - pad_r);
    m.inner_h = (std::max)(40, m.sheet_h - hdr_h - pad_b);

    if (with_scrollbars && !pure_sheet_export) {
        constexpr int kBarThick = 6;
        constexpr int kEdgePad = 3;
        if (m.max_scroll_y > 0) {
            const int end_gap = (m.max_scroll_x > 0) ? (kBarThick + kEdgePad * 2 + 2) : kEdgePad;
            const int v_top = kEdgePad;
            const int v_bot = (std::max)(v_top + 16, avail_h - end_gap);
            const int v_len = v_bot - v_top;
            const int vx = (std::max)(0, m.view_w - kEdgePad - kBarThick);
            m.vscroll_track = RECT{vx, v_top, vx + kBarThick, v_bot};
            const int v_content = stacked_h + 2 * margin;
            int th = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(avail_h) * v_len / (std::max)(1, v_content))));
            th = (std::min)(th, v_len);
            const double frac = (std::clamp)(st.scroll_y, 0.0, static_cast<double>(m.max_scroll_y)) / static_cast<double>(m.max_scroll_y);
            const int ty = v_top + static_cast<int>(std::lround(frac * (std::max)(0, v_len - th)));
            m.vscroll_thumb = RECT{vx, ty, vx + kBarThick, ty + th};
        }
        if (m.max_scroll_x > 0) {
            const int end_gap = (m.max_scroll_y > 0) ? (kBarThick + kEdgePad * 2 + 2) : kEdgePad;
            const int h_left = kEdgePad;
            const int h_right = (std::max)(h_left + 16, avail_w - end_gap);
            const int h_len = h_right - h_left;
            const int hy = (std::max)(0, m.view_h - kEdgePad - kBarThick);
            m.hscroll_track = RECT{h_left, hy, h_right, hy + kBarThick};
            const int h_content = m.sheet_w + 2 * margin;
            int tw = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(avail_w) * h_len / (std::max)(1, h_content))));
            tw = (std::min)(tw, h_len);
            const double frac = (std::clamp)(st.scroll_x, 0.0, static_cast<double>(m.max_scroll_x)) / static_cast<double>(m.max_scroll_x);
            const int tx = h_left + static_cast<int>(std::lround(frac * (std::max)(0, h_len - tw)));
            m.hscroll_thumb = RECT{tx, hy, tx + tw, hy + kBarThick};
        }
    }
    return m;
}

inline RECT frame_pixel_rect(const A4SheetMetrics& m, const StudyFrameItem& f) {
    const int x0 = m.inner_x + static_cast<int>(std::lround(static_cast<double>(f.nx) * m.inner_w));
    const int y0 = m.inner_y + static_cast<int>(std::lround(static_cast<double>(f.ny) * m.inner_h));
    const int w = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(f.nw) * m.inner_w)));
    const int h = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(f.nh) * m.inner_h)));
    return RECT{x0, y0, x0 + w, y0 + h};
}

namespace detail {

inline thread_local bool g_reserve_quick_max_in_header = false;
inline thread_local bool g_exporting_render_active = false;

struct ScopedQuickMaxHeaderReserve {
    bool prev;
    explicit ScopedQuickMaxHeaderReserve(bool active) noexcept : prev(g_reserve_quick_max_in_header) {
        g_reserve_quick_max_in_header = active;
    }
    ~ScopedQuickMaxHeaderReserve() { g_reserve_quick_max_in_header = prev; }
};

inline void compute_quick_max_local_rect(
    int log_w,
    bool inline_hdr,
    double& lx0,
    double& ly0,
    double& bw,
    double& bh
) noexcept {
    bw = 18.0;
    bh = 16.0;
    if (inline_hdr) {
        lx0 = static_cast<double>(log_w) - 32.0;
        ly0 = 25.0;
    } else {
        lx0 = static_cast<double>(log_w) - 62.0;
        ly0 = 5.0;
    }
}

} // namespace detail

/// Returns the exact screen-client pixel hit-test rectangle for the `[⤢]`/`[❐]` quick-maximize
/// button on a study frame header, synced 1:1 with `detail::draw_frame_quick_max_btn`.
inline RECT GetFrameQuickMaxBtnRect(
    const StudyFrameItem& f,
    const CanvasViewState& st,
    const A4SheetMetrics& m
) {
    if (!f.visible) return RECT{0, 0, 0, 0};
    const RECT frc = st.fullscreen_frame
        ? RECT{m.inner_x, m.inner_y, m.inner_x + m.inner_w, m.inner_y + m.inner_h}
        : frame_pixel_rect(m, f);
    const int fw = frc.right - frc.left;
    const int fh = frc.bottom - frc.top;
    if (fw <= 4 || fh <= 4) return RECT{0, 0, 0, 0};
    const double z = (std::clamp)(st.page_zoom, 0.25, 4.0);
    const int log_w = (std::max)(40, static_cast<int>(std::lround(static_cast<double>(fw) / z)));
    const int log_h = (std::max)(40, static_cast<int>(std::lround(static_cast<double>(fh) / z)));
    if (log_w < 110 || log_h < 50) return RECT{0, 0, 0, 0};
    const bool inline_hdr = (st.frame_title && st.layout_mode != 3);
    double lx0 = 0.0, ly0 = 0.0, bw = 0.0, bh = 0.0;
    detail::compute_quick_max_local_rect(log_w, inline_hdr, lx0, ly0, bw, bh);
    return RECT{
        frc.left + static_cast<LONG>(std::lround(lx0 * z)),
        frc.top  + static_cast<LONG>(std::lround(ly0 * z)),
        frc.left + static_cast<LONG>(std::lround((lx0 + bw) * z)),
        frc.top  + static_cast<LONG>(std::lround((ly0 + bh) * z))
    };
}

inline RECT annot_pixel_rect(const A4SheetMetrics& m, const DocAnnotation& ann) {
    const int x0 = m.inner_x + static_cast<int>(std::lround(static_cast<double>(ann.norm_x) * m.inner_w));
    const int y0 = m.inner_y + static_cast<int>(std::lround(static_cast<double>(ann.norm_y) * m.inner_h));
    const int min_w = (ann.kind == 6 || ann.kind == 7) ? 16 : 24;
    const int min_h = (ann.kind == 6 || ann.kind == 7) ? 12 : 18;
    const int w = (std::max)(min_w, static_cast<int>(std::lround(static_cast<double>(ann.norm_w) * m.inner_w)));
    const int h = (std::max)(min_h, static_cast<int>(std::lround(static_cast<double>(ann.norm_h) * m.inner_h)));
    return RECT{x0, y0, x0 + w, y0 + h};
}

/// Returns the client-pixel position of the Callout (`kind == 3`) leader tip (`◆`).
inline POINT GetCalloutTipClientPt(
    const DocAnnotation& a,
    const CanvasViewState& st,
    const A4SheetMetrics& m
) {
    (void)st;
    DocAnnotation tmp = a;
    if (tmp.target_nx < 0.0f || tmp.target_ny < 0.0f) {
        tmp.target_nx = (std::clamp)(tmp.norm_x - 0.03f, 0.02f, 0.98f);
        tmp.target_ny = (std::clamp)(tmp.norm_y + tmp.norm_h + 0.04f, 0.02f, 0.98f);
    }
    return POINT{
        m.inner_x + static_cast<LONG>(std::lround(static_cast<double>(tmp.target_nx) * m.inner_w)),
        m.inner_y + static_cast<LONG>(std::lround(static_cast<double>(tmp.target_ny) * m.inner_h))
    };
}

/// Returns `true` when `clientPt` hits the draggable Callout (`kind == 3`) leader tip (`◆`).
inline bool HitTestCalloutTip(
    const DocAnnotation& a,
    const CanvasViewState& st,
    const A4SheetMetrics& m,
    POINT clientPt,
    int radiusPx = 8
) {
    if (a.kind != 3) return false;
    const POINT tip = GetCalloutTipClientPt(a, st, m);
    const int dx = static_cast<int>(clientPt.x - tip.x);
    const int dy = static_cast<int>(clientPt.y - tip.y);
    const int r = (std::max)(1, radiusPx);
    return (dx * dx + dy * dy) <= (r * r);
}

/// Computes Stage 29C 2D ruler measurements (`L_xy`, `ΔZ`, elevation slope angle `∠`)
/// and formats a ready-to-pin Callout string plus normalized A4 inner midpoint `(outMidNx, outMidNy)`.
inline std::wstring Format2DRulerCalloutText(
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    bool english,
    float& outMidNx,
    float& outMidNy
) {
    const bool bench = (st.layout_mode == 3);
    const double u0 = (std::clamp)(st.cal2d_x0, 0.0, 1.0);
    const double v0 = (std::clamp)(st.cal2d_y0, 0.0, 1.0);
    const double u1 = (std::clamp)(st.cal2d_x1, 0.0, 1.0);
    const double v1 = (std::clamp)(st.cal2d_y1, 0.0, 1.0);

    double x0_um = 0.0, y0_um = 0.0, x1_um = 0.0, y1_um = 0.0;
    const double z0_um = mt::sample_surface_bilinear_zero_based_um(grid, u0, v0, &x0_um, &y0_um, bench);
    const double z1_um = mt::sample_surface_bilinear_zero_based_um(grid, u1, v1, &x1_um, &y1_um, bench);
    const double ddx = x1_um - x0_um;
    const double ddy = y1_um - y0_um;
    const double ddz = (std::isfinite(z1_um) && std::isfinite(z0_um)) ? (z1_um - z0_um) : 0.0;
    const double dist2d = std::hypot(ddx, ddy);
    const double slope_deg = (dist2d > 1e-12)
        ? (std::atan2(ddz, dist2d) * (180.0 / 3.14159265358979323846))
        : 0.0;

    const double mid_u = 0.5 * (u0 + u1);
    const double mid_v = 0.5 * (v0 + v1);
    const double plot_v = bench ? (1.0 - mid_v) : mid_v;

    if (st.a4_2d_plot_rc.right > st.a4_2d_plot_rc.left && st.last_a4_metrics.inner_w > 10) {
        const double z = (std::clamp)(st.page_zoom, 0.25, 4.0);
        const double ox_in = st.screen_frames_only ? 4.0 : static_cast<double>(st.last_a4_metrics.band_w + 16);
        const double oy_in = st.screen_frames_only ? 4.0 : 34.0;
        const double iw_log = (std::max)(40.0, static_cast<double>(st.last_a4_metrics.inner_w) / z);
        const double ih_log = (std::max)(40.0, static_cast<double>(st.last_a4_metrics.inner_h) / z);
        const double px = static_cast<double>(st.a4_2d_plot_rc.left) +
                          mid_u * static_cast<double>(st.a4_2d_plot_rc.right - st.a4_2d_plot_rc.left);
        const double py = static_cast<double>(st.a4_2d_plot_rc.top) +
                          plot_v * static_cast<double>(st.a4_2d_plot_rc.bottom - st.a4_2d_plot_rc.top);
        outMidNx = static_cast<float>((std::clamp)((px - ox_in) / iw_log, 0.02, 0.98));
        outMidNy = static_cast<float>((std::clamp)((py - oy_in) / ih_log, 0.02, 0.98));
    } else {
        const StudyFrameItem* f2d = nullptr;
        for (const auto& f : st.frames) {
            if (f.visible && f.kind == 0) { f2d = &f; break; }
        }
        if (f2d) {
            outMidNx = static_cast<float>((std::clamp)(static_cast<double>(f2d->nx) + static_cast<double>(f2d->nw) * (0.12 + 0.68 * mid_u), 0.02, 0.98));
            outMidNy = static_cast<float>((std::clamp)(static_cast<double>(f2d->ny) + static_cast<double>(f2d->nh) * (0.18 + 0.68 * plot_v), 0.02, 0.98));
        } else {
            outMidNx = static_cast<float>((std::clamp)(mid_u, 0.02, 0.98));
            outMidNy = static_cast<float>((std::clamp)(plot_v, 0.02, 0.98));
        }
    }

    wchar_t zbuf[48]{};
    if (st.display_z_in_nm) {
        const double ddz_nm = ddz * 1000.0;
        std::swprintf(zbuf, 48, (std::abs(ddz_nm) >= 1000.0) ? L"%.0f nm" : L"%.1f nm", ddz_nm);
    } else {
        std::swprintf(zbuf, 48, L"%.2f \x00B5m", ddz);
    }
    wchar_t buf[192]{};
    if (english) {
        std::swprintf(buf, 192, L"L=%.1f \x00B5m | \x0394Z=%ls\nSlope=%.2f\x00B0",
                      dist2d, zbuf, slope_deg);
    } else {
        std::swprintf(buf, 192, L"L=%.1f \x00B5m | \x0394Z=%ls\n\x503E\x89D2=%.2f\x00B0",
                      dist2d, zbuf, slope_deg);
    }
    return std::wstring(buf);
}

/// Stage 31C: Toggles or locks the current active 1D profile into `st` as an A/B reference overlay.
inline void ToggleOrLockReferenceProfile(
    CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res
) {
    if (st.has_ref_profile) {
        st.has_ref_profile = false;
        st.ref_profile_y.clear();
        st.ref_ra_um = 0.0;
        st.ref_mean_z = 0.0;
        return;
    }

    std::vector<double> vals;
    double ra = 0.0;
    if (res.prof_study.primary.size() >= 2) {
        vals = res.prof_study.primary;
        ra = res.prof_study.cut_ra;
    } else if (!grid.empty()) {
        const int n_smp = (std::clamp)((std::max)(grid.nx, grid.ny), 32, 512);
        vals.reserve(static_cast<size_t>(n_smp));
        const bool bench = (st.layout_mode == 3);
        double grid_zmin = std::numeric_limits<double>::infinity();
        for (double gz : grid.z_um) {
            if (std::isfinite(gz) && gz < grid_zmin) grid_zmin = gz;
        }
        if (!std::isfinite(grid_zmin)) grid_zmin = 0.0;
        for (int i = 0; i < n_smp; ++i) {
            const double t = static_cast<double>(i) / static_cast<double>(n_smp - 1);
            const double u = st.cut_x0 + (st.cut_x1 - st.cut_x0) * t;
            const double v = st.cut_y0 + (st.cut_y1 - st.cut_y0) * t;
            const double zv = mt::sample_surface_bilinear_zero_based_um(grid, u, v, nullptr, nullptr, bench);
            vals.push_back(std::isfinite(zv) ? (zv + grid_zmin) : std::numeric_limits<double>::quiet_NaN());
        }
    }
    if (vals.size() < 2) return;

    double mean = 0.0;
    int cnt = 0;
    for (double v : vals) {
        if (std::isfinite(v)) { mean += v; ++cnt; }
    }
    if (cnt < 2) return;
    mean /= static_cast<double>(cnt);

    if (!std::isfinite(ra) || ra <= 0.0) {
        double abs_sum = 0.0;
        for (double v : vals) {
            if (std::isfinite(v)) abs_sum += std::abs(v - mean);
        }
        ra = abs_sum / static_cast<double>(cnt);
    }

    st.ref_profile_y = std::move(vals);
    st.ref_mean_z = mean;
    st.ref_ra_um = ra;
    st.has_ref_profile = true;
}

inline int hit_test_8_handles(const RECT& rc, POINT pt, int radius = 7) {
    const int cx = (rc.left + rc.right) / 2;
    const int cy = (rc.top + rc.bottom) / 2;
    const POINT handles[8] = {
        {rc.left,  rc.top},
        {cx,       rc.top},
        {rc.right, rc.top},
        {rc.right, cy},
        {rc.right, rc.bottom},
        {cx,       rc.bottom},
        {rc.left,  rc.bottom},
        {rc.left,  cy}
    };
    for (int i = 0; i < 8; ++i) {
        if (std::abs(pt.x - handles[i].x) <= radius && std::abs(pt.y - handles[i].y) <= radius) {
            return i;
        }
    }
    return -1;
}

inline LPCTSTR cursor_for_handle(int h) {
    switch (h) {
    case 0: case 4: return IDC_SIZENWSE;
    case 1: case 5: return IDC_SIZENS;
    case 2: case 6: return IDC_SIZENESW;
    case 3: case 7: return IDC_SIZEWE;
    default: return IDC_ARROW;
    }
}

inline bool hit_test_frame_move_zone(const RECT& rc, POINT pt) {
    if (!::PtInRect(&rc, pt)) return false;
    if (pt.y <= rc.top + 44) return true;
    if (pt.x <= rc.left + 7 || pt.x >= rc.right - 7 ||
        pt.y <= rc.top + 7 || pt.y >= rc.bottom - 7) {
        return true;
    }
    return false;
}

inline float snap_norm_coord(float norm_val, int inner_span_px, double zoom, bool snap_on) {
    if (!snap_on || inner_span_px <= 0) return norm_val;
    const double step_px = (std::max)(4.0, 16.0 * (std::clamp)(zoom, 0.25, 4.0));
    const double px = static_cast<double>(norm_val) * static_cast<double>(inner_span_px);
    const double snapped_px = std::round(px / step_px) * step_px;
    return static_cast<float>(snapped_px / static_cast<double>(inner_span_px));
}

// ============================================================================
// 3. Shared Study Frame Chrome & Double-Buffer Helper
// ============================================================================

namespace detail {

inline thread_local HDC g_active_target_hdc = nullptr;
inline thread_local bool g_active_target_gdiplus_dirty = false;
inline thread_local double g_active_target_scale = 1.0;

struct ScopedActiveTargetHdc {
    HDC prev_hdc;
    bool prev_dirty;
    double prev_scale;
    explicit ScopedActiveTargetHdc(HDC target_hdc, bool dirty = false, double scale = 1.0) noexcept
        : prev_hdc(g_active_target_hdc),
          prev_dirty(g_active_target_gdiplus_dirty),
          prev_scale(g_active_target_scale) {
        g_active_target_hdc = target_hdc;
        g_active_target_gdiplus_dirty = dirty;
        g_active_target_scale = scale;
    }
    ~ScopedActiveTargetHdc() {
        g_active_target_hdc = prev_hdc;
        g_active_target_gdiplus_dirty = prev_dirty;
        g_active_target_scale = prev_scale;
    }
};

struct CachedDibSurface {
    HDC hdc = nullptr;
    HBITMAP hbmp = nullptr;
    HGDIOBJ old_bmp = nullptr;
    void* bits = nullptr;
    int w = 0;
    int h = 0;
    std::unique_ptr<Gdiplus::Bitmap> gdi_wrap;

    CachedDibSurface() = default;
    CachedDibSurface(const CachedDibSurface&) = delete;
    CachedDibSurface& operator=(const CachedDibSurface&) = delete;
    CachedDibSurface(CachedDibSurface&& o) noexcept
        : hdc(o.hdc), hbmp(o.hbmp), old_bmp(o.old_bmp), bits(o.bits), w(o.w), h(o.h), gdi_wrap(std::move(o.gdi_wrap)) {
        o.hdc = nullptr; o.hbmp = nullptr; o.old_bmp = nullptr; o.bits = nullptr; o.w = 0; o.h = 0;
    }
    CachedDibSurface& operator=(CachedDibSurface&& o) noexcept {
        if (this != &o) {
            destroy(true);
            hdc = o.hdc; hbmp = o.hbmp; old_bmp = o.old_bmp; bits = o.bits; w = o.w; h = o.h;
            gdi_wrap = std::move(o.gdi_wrap);
            o.hdc = nullptr; o.hbmp = nullptr; o.old_bmp = nullptr; o.bits = nullptr; o.w = 0; o.h = 0;
        }
        return *this;
    }
    ~CachedDibSurface() { destroy(true); }

    bool create(int nw, int nh) {
        destroy(true);
        if (nw <= 0 || nh <= 0 || nw > 4096 || nh > 4096) return false;
        HDC ref = g_active_target_hdc ? g_active_target_hdc : ::GetDC(nullptr);
        const bool release_ref = (g_active_target_hdc == nullptr) && (ref != nullptr);
        hdc = ::CreateCompatibleDC(ref);
        if (hdc) {
            BITMAPINFO bmi{};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = nw;
            bmi.bmiHeader.biHeight = -nh;
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;
            hbmp = ::CreateDIBSection(ref, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (hbmp) {
                old_bmp = ::SelectObject(hdc, hbmp);
                w = nw;
                h = nh;
                gdi_wrap = std::make_unique<Gdiplus::Bitmap>(
                    nw, nh, nw * 4, PixelFormat32bppRGB, static_cast<BYTE*>(bits)
                );
            }
        }
        if (release_ref) ::ReleaseDC(nullptr, ref);
        if (!hbmp || !gdi_wrap) {
            destroy(true);
            return false;
        }
        return true;
    }

    void destroy(bool dispose_gdiplus) noexcept {
        if (dispose_gdiplus) gdi_wrap.reset();
        else gdi_wrap.release();
        if (hdc) {
            if (old_bmp) { ::SelectObject(hdc, old_bmp); old_bmp = nullptr; }
            if (hbmp) { ::DeleteObject(hbmp); hbmp = nullptr; }
            ::DeleteDC(hdc);
            hdc = nullptr;
        } else if (hbmp) {
            ::DeleteObject(hbmp);
            hbmp = nullptr;
        }
        bits = nullptr;
        w = 0;
        h = 0;
    }

    void blit_to(
        Gdiplus::Graphics& g,
        int dst_x, int dst_y, int cw, int ch,
        int src_x = 0, int src_y = 0,
        bool gdi_fallback_full = false
    ) const {
        if (cw <= 0 || ch <= 0 || !hdc) return;
        if (g_active_target_hdc) {
            if (std::abs(g_active_target_scale - 1.0) < 1e-4 && cw <= w && ch <= h) {
                if (g_active_target_gdiplus_dirty) {
                    g.Flush(Gdiplus::FlushIntentionSync);
                    g_active_target_gdiplus_dirty = false;
                }
                ::BitBlt(g_active_target_hdc, dst_x, dst_y, cw, ch, hdc, src_x, src_y, SRCCOPY);
                return;
            }
            if (gdi_fallback_full && dst_x == 0 && dst_y == 0 && src_x == 0 && src_y == 0) {
                const int exp_pw = (std::max)(cw, static_cast<int>(std::lround(static_cast<double>(cw) * g_active_target_scale)));
                const int exp_ph = (std::max)(ch, static_cast<int>(std::lround(static_cast<double>(ch) * g_active_target_scale)));
                if (w == exp_pw && h == exp_ph) {
                    if (g_active_target_gdiplus_dirty) {
                        g.Flush(Gdiplus::FlushIntentionSync);
                        g_active_target_gdiplus_dirty = false;
                    }
                    ::BitBlt(g_active_target_hdc, 0, 0, w, h, hdc, 0, 0, SRCCOPY);
                    return;
                }
            }
        }
        if (gdi_wrap) {
            const Gdiplus::CompositingMode prev_cm = g.GetCompositingMode();
            const Gdiplus::InterpolationMode prev_im = g.GetInterpolationMode();
            g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
            g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
            if (gdi_fallback_full || (src_x == 0 && src_y == 0 && cw == w && ch == h)) {
                g.DrawImage(gdi_wrap.get(), dst_x, dst_y, cw, ch);
            } else {
                g.DrawImage(gdi_wrap.get(),
                            Gdiplus::Rect(dst_x, dst_y, cw, ch),
                            src_x, src_y, cw, ch,
                            Gdiplus::UnitPixel);
            }
            g.SetInterpolationMode(prev_im);
            g.SetCompositingMode(prev_cm);
            g_active_target_gdiplus_dirty = true;
        }
    }
};

class PersistentMemDC {
public:
    HDC hdc = nullptr;
    HBITMAP hbmp = nullptr;
    HGDIOBJ old_bmp = nullptr;
    int cap_w = 0;
    int cap_h = 0;
    void* dib_bits = nullptr;
    std::mutex mu;

    static PersistentMemDC& instance() {
        static PersistentMemDC inst;
        return inst;
    }

    ~PersistentMemDC() { release_locked(); }

    void clear() {
        std::lock_guard<std::mutex> lk(mu);
        release_locked();
    }

    template <typename DrawFn>
    void render(HDC hdc_in, int W, int H, DrawFn&& fn) {
        if (!hdc_in || W <= 0 || H <= 0) return;
        std::lock_guard<std::mutex> lk(mu);
        if (!hdc || W > cap_w || H > cap_h) {
            const int new_w = (std::max)(W, cap_w);
            const int new_h = (std::max)(H, cap_h);
            release_locked();
            hdc = ::CreateCompatibleDC(hdc_in);
            if (!hdc) return;
            BITMAPINFO bmi{};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = new_w;
            bmi.bmiHeader.biHeight = -new_h;
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;
            hbmp = ::CreateDIBSection(hdc_in, &bmi, DIB_RGB_COLORS, &dib_bits, nullptr, 0);
            if (!hbmp) {
                release_locked();
                return;
            }
            old_bmp = ::SelectObject(hdc, hbmp);
            cap_w = new_w;
            cap_h = new_h;
        }
        {
            Gdiplus::Graphics g(hdc);
            g.SetClip(Gdiplus::Rect(0, 0, W, H), Gdiplus::CombineModeReplace);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
            ScopedActiveTargetHdc target_guard(hdc, false, 1.0);
            fn(g);
        }
        ::BitBlt(hdc_in, 0, 0, W, H, hdc, 0, 0, SRCCOPY);
    }

private:
    void release_locked() noexcept {
        if (hdc) {
            if (old_bmp) { ::SelectObject(hdc, old_bmp); old_bmp = nullptr; }
            if (hbmp) { ::DeleteObject(hbmp); hbmp = nullptr; }
            ::DeleteDC(hdc);
            hdc = nullptr;
        } else if (hbmp) {
            ::DeleteObject(hbmp);
            hbmp = nullptr;
        }
        dib_bits = nullptr;
        cap_w = 0;
        cap_h = 0;
    }
};

template <typename DrawFn>
inline void paint_double_buffered(HDC hdc_in, int W, int H, DrawFn&& fn) {
    PersistentMemDC::instance().render(hdc_in, W, H, std::forward<DrawFn>(fn));
}

inline std::wstring to_utf8_and_write_bom(const std::wstring& path, const std::wstring& content) {
    if (path.empty()) return L"";
    HANDLE hFile = CreateFileW(
        path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr
    );
    if (hFile == INVALID_HANDLE_VALUE) return L"";
    const unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
    DWORD written = 0;
    bool ok = WriteFile(hFile, bom, 3, &written, nullptr) && written == 3;
    if (ok && !content.empty()) {
        std::string utf8 = mt::wide_to_utf8(content);
        const DWORD total = static_cast<DWORD>(utf8.size());
        DWORD offset = 0;
        while (offset < total) {
            DWORD chunk = 0;
            if (!WriteFile(hFile, utf8.data() + offset, total - offset, &chunk, nullptr) || chunk == 0) {
                ok = false;
                break;
            }
            offset += chunk;
        }
    }
    CloseHandle(hFile);
    return ok ? path : L"";
}

inline std::wstring csv_escape_field(const std::wstring& s) {
    bool needs_quote = false;
    for (wchar_t ch : s) {
        if (ch == L',' || ch == L'"' || ch == L'\n' || ch == L'\r') {
            needs_quote = true;
            break;
        }
    }
    if (!needs_quote) return s;
    std::wstring out = L"\"";
    for (wchar_t ch : s) {
        if (ch == L'"') out += L"\"\"";
        else out += ch;
    }
    out += L"\"";
    return out;
}

inline Gdiplus::REAL draw_left_axis_text(
    Gdiplus::Graphics& g,
    const Gdiplus::Font& f,
    const Gdiplus::Brush& br,
    const wchar_t* txt,
    int padL,
    Gdiplus::REAL yTop,
    Gdiplus::REAL boxH = 20.0f
) {
    const Gdiplus::REAL rightX = static_cast<Gdiplus::REAL>(padL) - 5.0f;
    if (!txt || !txt[0]) return rightX;
    const Gdiplus::REAL maxW = (std::max)(8.0f, rightX - 2.0f);
    const Gdiplus::REAL effBoxH = (std::max)(20.0f, boxH);
    const Gdiplus::REAL effYTop = yTop - (effBoxH - boxH) * 0.5f;
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentFar);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetTrimming(Gdiplus::StringTrimmingNone);
    sf.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

    size_t len = 0;
    bool all_ascii = true;
    for (; txt[len] && len < 8; ++len) {
        if (txt[len] > 0x7Fu) { all_ascii = false; }
    }
    const Gdiplus::REAL raw_sz = f.GetSize();
    const Gdiplus::REAL font_pt = (f.GetUnit() == Gdiplus::UnitPixel) ? (raw_sz * 0.75f) : raw_sz;
    if (all_ascii && len <= 7 && font_pt <= 9.5f && maxW >= (static_cast<Gdiplus::REAL>(len) * 5.8f + 4.0f)) {
        g.DrawString(txt, -1, &f, Gdiplus::RectF(2.0f, effYTop, maxW, effBoxH), &sf, &br);
        return (std::max)(2.0f, rightX - static_cast<Gdiplus::REAL>(len) * 5.6f);
    }

    Gdiplus::RectF meas{};
    g.MeasureString(txt, -1, &f, Gdiplus::PointF(0.0f, 0.0f), &sf, &meas);
    if (meas.Width <= maxW) {
        g.DrawString(txt, -1, &f, Gdiplus::RectF(2.0f, effYTop, maxW, effBoxH), &sf, &br);
        return (std::max)(2.0f, rightX - meas.Width);
    }

    Gdiplus::FontFamily ff;
    const bool has_ff = (f.GetFamily(&ff) == Gdiplus::Ok) && ff.IsAvailable();
    m11::font_pool::FamilyId fam_id = m11::font_pool::FamilyId::Consolas;
    if (has_ff) {
        wchar_t fam_name[LF_FACESIZE]{};
        if (ff.GetFamilyName(fam_name) == Gdiplus::Ok && fam_name[0]) {
            if (fam_name[0] == L'M' || fam_name[0] == L'm') fam_id = m11::font_pool::FamilyId::YaHei;
            else if (fam_name[0] == L'S' || fam_name[0] == L's') fam_id = m11::font_pool::FamilyId::SegoeUI;
            else if (fam_name[0] == L'A' || fam_name[0] == L'a') fam_id = m11::font_pool::FamilyId::SansFallback;
        }
    }
    Gdiplus::REAL pt = font_pt;
    const INT style = f.GetStyle();

    while (pt > 5.45f) {
        pt = (std::max)(5.4f, pt - 0.35f);
        const Gdiplus::Font& f_shrunk = m11::font_pool::GetCachedFont(fam_id, static_cast<float>(pt), static_cast<int>(style));
        g.MeasureString(txt, -1, &f_shrunk, Gdiplus::PointF(0.0f, 0.0f), &sf, &meas);
        if (meas.Width <= maxW || pt <= 5.45f) {
            g.DrawString(txt, -1, &f_shrunk, Gdiplus::RectF(2.0f, effYTop, maxW, effBoxH), &sf, &br);
            return (std::max)(2.0f, rightX - meas.Width);
        }
    }
    g.DrawString(txt, -1, &f, Gdiplus::RectF(2.0f, effYTop, maxW, effBoxH), &sf, &br);
    return (std::max)(2.0f, rightX - meas.Width);
}

} // namespace detail

inline void draw_frame_header(
    Gdiplus::Graphics& g,
    int w,
    const wchar_t* title,
    const wchar_t* right_badge
) {
    Gdiplus::SolidBrush hdr_br(Gdiplus::Color(255, 229, 243, 251));
    g.FillRectangle(&hdr_br, 12, 22, (std::max)(40, w - 24), 25);
    Gdiplus::Pen bpen(Gdiplus::Color(255, 25, 90, 115), 1.0f);
    g.DrawLine(&bpen, 12, 22, w - 12, 22);
    g.DrawLine(&bpen, 12, 47, w - 12, 47);

    const Gdiplus::Font& f_title = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(9.5f), Gdiplus::FontStyleBold);
    const Gdiplus::Font& f_badge = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(8.5f), Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush tbr(Gdiplus::Color(255, 16, 62, 84));
    Gdiplus::SolidBrush bbr(Gdiplus::Color(255, 18, 92, 130));

    const Gdiplus::REAL left_x = 16.0f;
    const Gdiplus::REAL quick_max_reserve_left = static_cast<Gdiplus::REAL>(w) - ((detail::g_reserve_quick_max_in_header && w >= 110) ? 40.0f : 16.0f);
    const Gdiplus::REAL total_avail = (std::max)(24.0f, quick_max_reserve_left - left_x);

    Gdiplus::StringFormat sf_t;
    sf_t.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_t.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_t.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_t.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    const wchar_t* safe_title = title ? title : L"";
    Gdiplus::RectF tmeas{};
    g.MeasureString(safe_title, -1, &f_title, Gdiplus::PointF(0.0f, 0.0f), &sf_t, &tmeas);

    Gdiplus::REAL title_w = total_avail;
    if (right_badge && right_badge[0] && w >= 200) {
        Gdiplus::StringFormat sf_b;
        sf_b.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_b.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_b.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_b.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        Gdiplus::RectF bmeas{};
        g.MeasureString(right_badge, -1, &f_badge, Gdiplus::PointF(0.0f, 0.0f), &sf_b, &bmeas);

        const Gdiplus::REAL min_title_w = (std::min)(tmeas.Width + 4.0f, total_avail * 0.56f);
        const Gdiplus::REAL max_badge_avail = (std::max)(0.0f, total_avail - min_title_w - 10.0f);
        const Gdiplus::REAL badge_w = (std::min)(bmeas.Width + 6.0f, max_badge_avail);
        if (badge_w > 12.0f) {
            title_w = (std::max)(24.0f, (std::min)(tmeas.Width + 4.0f, total_avail - badge_w - 10.0f));
            const Gdiplus::REAL title_right = left_x + title_w;
            const Gdiplus::REAL badge_left = title_right + 10.0f;
            const Gdiplus::REAL badge_box_w = (std::max)(0.0f, quick_max_reserve_left - badge_left);
            if (badge_box_w > 10.0f) {
                g.DrawString(right_badge, -1, &f_badge,
                             Gdiplus::RectF(badge_left, 23.0f, badge_box_w, 21.0f),
                             &sf_b, &bbr);
            }
        }
    }

    g.DrawString(safe_title, -1, &f_title, Gdiplus::RectF(left_x, 23.0f, title_w, 21.0f), &sf_t, &tbr);
}

inline void draw_reserve_selection_chrome(
    Gdiplus::Graphics& g,
    int W,
    int H,
    int vp_idx,
    int selected_vp,
    int num_badge,
    bool draw_border = true,
    bool benchmark_mode = false,
    bool for_export = false
) {
    const bool real_exp = for_export || detail::g_exporting_render_active;
    const int eff_sel = real_exp ? -1 : selected_vp;
    if (eff_sel == vp_idx) {
        Gdiplus::Pen p_sel(Gdiplus::Color(255, 52, 130, 198), 1.0f);
        g.DrawRectangle(&p_sel, 0, 0, W - 1, H - 1);

        const int hx[3] = {3, W / 2, W - 4};
        const int hy[3] = {3, H / 2, H - 4};
        Gdiplus::SolidBrush hfill(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::Pen hout(Gdiplus::Color(255, 52, 130, 198), 1.0f);
        for (int iy = 0; iy < 3; ++iy) {
            for (int ix = 0; ix < 3; ++ix) {
                if (ix == 1 && iy == 1) continue;
                const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(hx[ix]);
                const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(hy[iy]);
                g.FillRectangle(&hfill, cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
                g.DrawRectangle(&hout, cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
            }
        }
    } else if (draw_border) {
        Gdiplus::Pen p_idle(benchmark_mode ? Gdiplus::Color(255, 195, 208, 220) : Gdiplus::Color(255, 190, 210, 224), 1.0f);
        g.DrawRectangle(&p_idle, 0, 0, W - 1, H - 1);
    }

    if (!real_exp && (!benchmark_mode || eff_sel == vp_idx)) {
        wchar_t idx_txt[16]{};
        std::swprintf(idx_txt, 16, L"[%d]", num_badge);
        const Gdiplus::Font& f_idx = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(8.0f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_idx(Gdiplus::Color(185, 92, 112, 132));
        Gdiplus::StringFormat sf_r;
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        g.DrawString(idx_txt, -1, &f_idx, Gdiplus::RectF(static_cast<Gdiplus::REAL>(W - 56), 5.0f, 44.0f, 15.0f), &sf_r, &br_idx);
    }
}

namespace detail {

inline void draw_frame_quick_max_btn(
    Gdiplus::Graphics& g,
    int log_w,
    int log_h,
    bool inline_hdr,
    bool is_fullscreen,
    bool is_hovered
) {
    if (log_w < 110 || log_h < 50) return;
    double lx0 = 0.0, ly0 = 0.0, bw_d = 0.0, bh_d = 0.0;
    compute_quick_max_local_rect(log_w, inline_hdr, lx0, ly0, bw_d, bh_d);
    const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(lx0);
    const Gdiplus::REAL by = static_cast<Gdiplus::REAL>(ly0);
    const Gdiplus::REAL bw = static_cast<Gdiplus::REAL>(bw_d);
    const Gdiplus::REAL bh = static_cast<Gdiplus::REAL>(bh_d);
    const Gdiplus::REAL rad = 3.0f;

    Gdiplus::GraphicsPath gp;
    gp.AddArc(bx, by, rad * 2.0f, rad * 2.0f, 180.0f, 90.0f);
    gp.AddArc(bx + bw - rad * 2.0f, by, rad * 2.0f, rad * 2.0f, 270.0f, 90.0f);
    gp.AddArc(bx + bw - rad * 2.0f, by + bh - rad * 2.0f, rad * 2.0f, rad * 2.0f, 0.0f, 90.0f);
    gp.AddArc(bx, by + bh - rad * 2.0f, rad * 2.0f, rad * 2.0f, 90.0f, 90.0f);
    gp.CloseFigure();

    Gdiplus::SolidBrush br_fill(is_hovered ? Gdiplus::Color(255, 214, 236, 252) : Gdiplus::Color(238, 240, 247, 255));
    Gdiplus::Pen p_bd(is_hovered ? Gdiplus::Color(255, 24, 96, 158) : Gdiplus::Color(220, 52, 108, 152), is_hovered ? 1.2f : 1.0f);
    const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.FillPath(&br_fill, &gp);
    g.DrawPath(&p_bd, &gp);

    Gdiplus::Pen p_ico(is_hovered ? Gdiplus::Color(255, 11, 60, 93) : Gdiplus::Color(255, 30, 77, 114), 1.35f);
    p_ico.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapFlat);
    if (!is_fullscreen) {
        // Maximize diagonal arrows [⤢]
        const Gdiplus::REAL x0 = bx + 4.0f, y0 = by + 3.5f;
        const Gdiplus::REAL x1 = bx + bw - 4.0f, y1 = by + bh - 3.5f;
        g.DrawLine(&p_ico, x0 + 1.0f, y1 - 1.0f, x1 - 1.0f, y0 + 1.0f);
        g.DrawLine(&p_ico, x1 - 4.2f, y0 + 0.5f, x1 - 0.5f, y0 + 0.5f);
        g.DrawLine(&p_ico, x1 - 0.5f, y0 + 0.5f, x1 - 0.5f, y0 + 4.2f);
        g.DrawLine(&p_ico, x0 + 0.5f, y1 - 4.2f, x0 + 0.5f, y1 - 0.5f);
        g.DrawLine(&p_ico, x0 + 0.5f, y1 - 0.5f, x0 + 4.2f, y1 - 0.5f);
    } else {
        // Restore overlapping squares [❐]
        g.DrawRectangle(&p_ico, bx + 6.5f, by + 3.5f, 6.5f, 5.5f);
        Gdiplus::SolidBrush br_cover(is_hovered ? Gdiplus::Color(255, 214, 236, 252) : Gdiplus::Color(255, 240, 247, 255));
        g.FillRectangle(&br_cover, bx + 4.5f, by + 6.0f, 6.5f, 5.5f);
        g.DrawRectangle(&p_ico, bx + 4.5f, by + 6.0f, 6.5f, 5.5f);
    }
    g.SetSmoothingMode(prev_sm);
}

} // namespace detail

// ============================================================================
// 4. Page Viewer & A4 Document Sheet Renderer (incl. Illustration Annotations)
// ============================================================================

inline void render_page_viewer(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    std::vector<RECT>* out_page_rcs = nullptr
) {
    const ThemeColors& T = theme_colors(st.dark_theme);
    Gdiplus::SolidBrush bg(gdi_col(T.bg_panel));
    g.FillRectangle(&bg, 0, 0, W, H);

    Gdiplus::SolidBrush hdr(gdi_col(T.bg_header));
    g.FillRectangle(&hdr, 0, 0, W, 24);
    const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.5f), Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush wh(Gdiplus::Color(255, 255, 255, 255));
    g.DrawString(m11::i18n::Tr(L"页面浏览器", L"Page Viewer"), -1, &f_h, Gdiplus::PointF(6.0f, 4.0f), &wh);
    Gdiplus::Pen p_wh(Gdiplus::Color(220, 225, 235, 245), 1.2f);
    g.DrawRectangle(&p_wh, W - 34, 7, 6, 7);
    g.DrawLine(&p_wh, W - 31, 14, W - 31, 18);
    g.DrawLine(&p_wh, W - 18, 8, W - 10, 16);
    g.DrawLine(&p_wh, W - 10, 8, W - 18, 16);

    if (out_page_rcs) out_page_rcs->clear();
    int total_pages = (std::max)(1, static_cast<int>(st.pages.size()));
    int base_pw = 1123, base_ph = 794;
    get_paper_base_dims(st.paper_size, st.landscape_a4, base_pw, base_ph);
    int pw = (std::clamp)(W - 22, 64, 114);
    int ph = (std::max)(36, static_cast<int>(std::lround(static_cast<double>(pw) * base_ph / (std::max)(1, base_pw))));
    ph = (std::min)(ph, (std::max)(46, H - 56));
    int px = (W - pw) / 2;
    int py = 30;
    const Gdiplus::Font& f_num = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(8.0f), Gdiplus::FontStyleBold);
    Gdiplus::StringFormat sf_c;
    sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);

    for (int pg_i = 0; pg_i < total_pages && py + ph < H - 18; ++pg_i) {
        if (out_page_rcs) out_page_rcs->push_back({px, py, px + pw, py + ph});
        Gdiplus::SolidBrush sh(Gdiplus::Color(90, 0, 0, 0));
        g.FillRectangle(&sh, px + 3, py + 3, pw, ph);
        Gdiplus::SolidBrush paper(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&paper, px, py, pw, ph);

        const std::vector<StudyFrameItem>* pgFrames = nullptr;
        if (pg_i == st.current_page) {
            pgFrames = &st.frames;
        } else if (pg_i < static_cast<int>(st.pages.size())) {
            pgFrames = &st.pages[static_cast<size_t>(pg_i)].frames;
        }

        const int ix = px + 4;
        const int iy = py + 7;
        const int iw = (std::max)(8, pw - 8);
        const int ih = (std::max)(8, ph - 11);
        Gdiplus::Pen p_mini(Gdiplus::Color(255, 170, 195, 214), 1.0f);
        if (pgFrames && !pgFrames->empty()) {
            for (const auto& f : *pgFrames) {
                if (!f.visible) continue;
                const int fx = ix + static_cast<int>(std::lround(f.nx * static_cast<float>(iw)));
                const int fy = iy + static_cast<int>(std::lround(f.ny * static_cast<float>(ih)));
                const int fw = (std::max)(6, static_cast<int>(std::lround(f.nw * static_cast<float>(iw))));
                const int fh = (std::max)(6, static_cast<int>(std::lround(f.nh * static_cast<float>(ih))));
                if (f.kind == 0 && !grid.empty() && fw > 4 && fh > 4) {
                    int nx = grid.nx, ny = grid.ny;
                    Gdiplus::Bitmap miniBmp((std::min)(32, nx), (std::min)(32, (std::max)(1, ny)), PixelFormat32bppARGB);
                    Gdiplus::BitmapData bd{};
                    Gdiplus::Rect lr(0, 0, static_cast<INT>(miniBmp.GetWidth()), static_cast<INT>(miniBmp.GetHeight()));
                    double zmin = std::numeric_limits<double>::infinity(), zmax = -std::numeric_limits<double>::infinity();
                    for (double v : grid.z_um) {
                        if (std::isfinite(v)) { zmin = (std::min)(zmin, v); zmax = (std::max)(zmax, v); }
                    }
                    if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
                    double span = (std::max)(zmax - zmin, 1e-12);
                    std::array<uint32_t, 256> lut256{};
                    m11::lut::BuildLut256(st.colorbar, st.palette_idx, st.pal_invert, lut256);
                    if (miniBmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                        for (UINT y = 0; y < miniBmp.GetHeight(); ++y) {
                            int gy = static_cast<int>(y * static_cast<UINT>(ny) / miniBmp.GetHeight());
                            uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * static_cast<UINT>(bd.Stride);
                            for (UINT x = 0; x < miniBmp.GetWidth(); ++x) {
                                int gx = static_cast<int>(x * static_cast<UINT>(nx) / miniBmp.GetWidth());
                                double v = grid.z_um[static_cast<size_t>(gy) * nx + gx];
                                uint8_t r, gr, b;
                                m11::lut::SampleLut256(lut256, std::isfinite(v) ? (v - zmin) / span : 0.0, r, gr, b);
                                row[x * 4 + 0] = b; row[x * 4 + 1] = gr; row[x * 4 + 2] = r; row[x * 4 + 3] = 255;
                            }
                        }
                        miniBmp.UnlockBits(&bd);
                    }
                    g.DrawImage(&miniBmp, fx, fy, fw, fh);
                } else if ((f.kind >= 10 && f.kind <= 12) || f.kind == 14) {
                    Gdiplus::SolidBrush hdrBr(Gdiplus::Color(255, 11, 85, 108));
                    g.FillRectangle(&hdrBr, fx + 1, fy + 1, (std::max)(2, fw - 2), (std::min)(4, fh));
                    for (int row = 6; row + 2 < fh; row += 4) {
                        g.DrawLine(&p_mini, fx + 2, fy + row, fx + fw - 2, fy + row);
                    }
                } else if (f.kind == 7) {
                    const int d = (std::max)(4, (std::min)(fw, fh) - 6);
                    g.DrawEllipse(&p_mini, fx + (fw - d) / 2, fy + (fh - d) / 2, d, d);
                } else if (f.kind == 22) {
                    Gdiplus::Pen p_trap(Gdiplus::Color(230, 0, 175, 220), 1.3f);
                    const int x0 = fx + 2, x1 = fx + fw / 4, x2 = fx + (fw * 3) / 4, x3 = fx + fw - 2;
                    const int y0 = fy + fh - 3, y1 = fy + 4;
                    g.DrawLine(&p_trap, x0, y0, x1, y0);
                    g.DrawLine(&p_trap, x1, y0, x1 + 2, y1);
                    g.DrawLine(&p_trap, x1 + 2, y1, x2 - 2, y1);
                    g.DrawLine(&p_trap, x2 - 2, y1, x2, y0);
                    g.DrawLine(&p_trap, x2, y0, x3, y0);
                } else if (f.kind == 23) {
                    Gdiplus::SolidBrush br_g(Gdiplus::Color(210, 34, 186, 108));
                    Gdiplus::SolidBrush br_r(Gdiplus::Color(210, 224, 58, 62));
                    Gdiplus::PointF t1[3] = { {fx + 3.0f, fy + fh - 3.0f}, {fx + fw * 0.5f, fy + 3.0f}, {fx + fw - 3.0f, fy + fh * 0.5f} };
                    Gdiplus::PointF t2[3] = { {fx + 3.0f, fy + fh - 3.0f}, {fx + fw - 3.0f, fy + fh * 0.5f}, {fx + fw - 3.0f, fy + fh - 3.0f} };
                    g.FillPolygon(&br_g, t1, 3);
                    g.FillPolygon(&br_r, t2, 3);
                } else if (f.kind == 24) {
                    Gdiplus::SolidBrush br_sem_g(Gdiplus::Color(220, 128, 134, 142));
                    Gdiplus::SolidBrush br_sem_c(Gdiplus::Color(220, 64, 178, 128));
                    const int midx = fw / 2;
                    g.FillRectangle(&br_sem_g, fx + 2, fy + 2, (std::max)(1, midx - 2), (std::max)(2, fh - 4));
                    g.FillRectangle(&br_sem_c, fx + midx, fy + 2, (std::max)(1, fw - midx - 2), (std::max)(2, fh - 4));
                } else if (f.kind == 25) {
                    Gdiplus::Pen p_app(Gdiplus::Color(230, 29, 78, 216), 1.3f);
                    Gdiplus::Pen p_ret(Gdiplus::Color(230, 220, 38, 38), 1.3f);
                    const int y0 = fy + fh - 4, y1 = fy + 4, xm = fx + (fw * 3) / 5;
                    g.DrawLine(&p_app, fx + 2, y0 - 2, xm, y0 - 2);
                    g.DrawLine(&p_app, xm, y0 - 2, fx + fw - 3, y1);
                    g.DrawLine(&p_ret, fx + fw - 3, y1 + 1, xm - 2, y0);
                    g.DrawLine(&p_ret, xm - 2, y0, fx + 2, y0 - 2);
                } else if (f.kind == 26) {
                    Gdiplus::Pen p_fib(Gdiplus::Color(230, 13, 148, 136), 1.3f);
                    g.DrawLine(&p_fib, fx + 3, fy + fh - 4, fx + fw - 4, fy + 4);
                    g.DrawLine(&p_fib, fx + 4, fy + 5, fx + fw - 3, fy + fh - 5);
                    g.DrawEllipse(&p_fib, fx + fw / 2 - 3, fy + fh / 2 - 3, 6, 6);
                } else if (f.kind == 27) {
                    Gdiplus::Pen p_up(Gdiplus::Color(230, 15, 76, 129), 1.3f);
                    Gdiplus::Pen p_lo(Gdiplus::Color(230, 180, 83, 9), 1.3f);
                    g.DrawLine(&p_up, fx + 2, fy + 5, fx + fw - 2, fy + 7);
                    g.DrawLine(&p_lo, fx + 2, fy + fh - 5, fx + fw - 2, fy + fh - 6);
                    Gdiplus::Pen p_cal(Gdiplus::Color(230, 220, 38, 38), 1.1f);
                    g.DrawLine(&p_cal, fx + fw / 2, fy + 6, fx + fw / 2, fy + fh - 5);
                } else if (f.kind == 28) {
                    const int hw = (std::max)(2, (fw - 5) / 2), hh = (std::max)(2, (fh - 5) / 2);
                    Gdiplus::SolidBrush b1(Gdiplus::Color(220, 14, 116, 144));
                    Gdiplus::SolidBrush b2(Gdiplus::Color(220, 217, 119, 6));
                    Gdiplus::Pen p_fz(Gdiplus::Color(230, 29, 78, 216), 1.1f);
                    g.FillRectangle(&b1, fx + 2, fy + 2, hw, hh);
                    g.FillRectangle(&b2, fx + 2, fy + 3 + hh, hw, hh);
                    g.DrawLine(&p_fz, fx + 4 + hw, fy + hh, fx + fw - 3, fy + 3);
                } else if (f.kind == 29) {
                    const int hw = (std::max)(2, (fw - 5) / 2), hh = (std::max)(2, (fh - 5) / 2);
                    Gdiplus::SolidBrush c1(Gdiplus::Color(220, 20, 35, 65));
                    Gdiplus::SolidBrush c2(Gdiplus::Color(220, 30, 90, 120));
                    g.FillRectangle(&c1, fx + 2, fy + 2, hw, hh);
                    g.FillRectangle(&c2, fx + 3 + hw, fy + 2, hw, hh);
                    g.FillRectangle(&c2, fx + 2, fy + 3 + hh, hw, hh);
                    g.DrawRectangle(&p_mini, fx + 3 + hw, fy + 3 + hh, hw, hh);
                } else if (f.kind == 6 || f.kind == 9) {
                    Gdiplus::SolidBrush barBr(Gdiplus::Color(200, 56, 152, 218));
                    const int nb = 4;
                    const int bw = (std::max)(2, (fw - 6) / nb);
                    for (int b = 0; b < nb; ++b) {
                        const int bh = (std::max)(2, (fh - 6) * ((b == 1 || b == 2) ? 3 : 2) / 4);
                        g.FillRectangle(&barBr, fx + 3 + b * bw, fy + fh - 3 - bh, (std::max)(1, bw - 1), bh);
                    }
                } else if (f.kind >= 4) {
                    Gdiplus::Pen p_curv(Gdiplus::Color(220, 22, 130, 85), 1.2f);
                    g.DrawLine(&p_curv, fx + 2, fy + fh - 3, fx + fw / 2, fy + fh / 3);
                    g.DrawLine(&p_curv, fx + fw / 2, fy + fh / 3, fx + fw - 2, fy + fh / 2);
                }
                g.DrawRectangle(&p_mini, fx, fy, fw, fh);
            }
        } else {
            int mw = (pw - 12) / 2, mh = (ph - 18) / 2;
            g.DrawRectangle(&p_mini, px + 4, py + 8, mw, mh);
            g.DrawRectangle(&p_mini, px + 8 + mw, py + 8, mw, mh);
            g.DrawRectangle(&p_mini, px + 4, py + 12 + mh, mw, mh);
            g.DrawRectangle(&p_mini, px + 8 + mw, py + 12 + mh, mw, mh);
        }

        if (pg_i == st.current_page) {
            Gdiplus::Pen p_red(Gdiplus::Color(255, 220, 38, 38), 1.8f);
            g.DrawRectangle(&p_red, px, py, pw, ph);
        } else {
            Gdiplus::Pen p_idle(Gdiplus::Color(255, 140, 160, 180), 1.0f);
            g.DrawRectangle(&p_idle, px, py, pw, ph);
        }

        wchar_t pg_lbl[24]{};
        std::swprintf(pg_lbl, 24, L"%d/%d", pg_i + 1, total_pages);
        Gdiplus::SolidBrush pill(Gdiplus::Color(255, 10, 20, 30));
        g.FillRectangle(&pill, px + pw / 2 - 18, py + ph + 3, 36, 14);
        g.DrawString(pg_lbl, -1, &f_num, Gdiplus::RectF(0.0f, static_cast<Gdiplus::REAL>(py + ph + 3), static_cast<Gdiplus::REAL>(W), 15.0f), &sf_c, &wh);
        py += ph + 22;
    }

    Gdiplus::Pen p_frm(gdi_col(T.border));
    g.DrawRectangle(&p_frm, 0, 0, W - 1, H - 1);
}

inline void paint_page_viewer(
    HDC hdc_in,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    std::vector<RECT>* out_page_rcs = nullptr
) {
    detail::paint_double_buffered(hdc_in, W, H, [&](Gdiplus::Graphics& g) {
        render_page_viewer(g, W, H, st, grid, out_page_rcs);
    });
}

namespace detail {

inline std::shared_ptr<Gdiplus::Bitmap> load_cached_annotation_image(const std::wstring& path) {
    if (path.empty()) return nullptr;
    static auto* cache = new std::map<std::wstring, std::shared_ptr<Gdiplus::Bitmap>>();
    auto it = cache->find(path);
    if (it != cache->end()) return it->second;
    std::shared_ptr<Gdiplus::Bitmap> bmp(Gdiplus::Bitmap::FromFile(path.c_str(), FALSE));
    if (!bmp || bmp->GetLastStatus() != Gdiplus::Ok || bmp->GetWidth() == 0 || bmp->GetHeight() == 0) {
        return nullptr;
    }
    (*cache)[path] = bmp;
    return bmp;
}

inline void draw_digital_surf_logo(
    Gdiplus::Graphics& g,
    Gdiplus::REAL ax,
    Gdiplus::REAL ay,
    Gdiplus::REAL aw,
    Gdiplus::REAL ah,
    COLORREF border_col
) {
    Gdiplus::SolidBrush card_br(Gdiplus::Color(246, 250, 253, 255));
    Gdiplus::Pen card_pen(gdi_col(border_col, 220), 1.2f);
    g.FillRectangle(&card_br, ax, ay, aw, ah);
    g.DrawRectangle(&card_pen, ax, ay, aw, ah);

    const Gdiplus::REAL icon_s = (std::min)(ah - 8.0f, (std::max)(18.0f, aw * 0.28f));
    const Gdiplus::REAL ix = ax + 6.0f;
    const Gdiplus::REAL iy = ay + (ah - icon_s) * 0.5f;

    Gdiplus::SolidBrush badge_br(Gdiplus::Color(255, 11, 79, 108));
    g.FillRectangle(&badge_br, ix, iy, icon_s, icon_s);

    // Stylized 3D surface peaks / mountain wave inside emblem
    Gdiplus::PointF peak1[4] = {
        {ix + icon_s * 0.10f, iy + icon_s * 0.82f},
        {ix + icon_s * 0.36f, iy + icon_s * 0.28f},
        {ix + icon_s * 0.62f, iy + icon_s * 0.62f},
        {ix + icon_s * 0.90f, iy + icon_s * 0.82f}
    };
    Gdiplus::SolidBrush p1_br(Gdiplus::Color(235, 56, 189, 248));
    g.FillPolygon(&p1_br, peak1, 4);

    Gdiplus::PointF peak2[4] = {
        {ix + icon_s * 0.32f, iy + icon_s * 0.82f},
        {ix + icon_s * 0.62f, iy + icon_s * 0.20f},
        {ix + icon_s * 0.88f, iy + icon_s * 0.58f},
        {ix + icon_s * 0.92f, iy + icon_s * 0.82f}
    };
    Gdiplus::SolidBrush p2_br(Gdiplus::Color(240, 240, 249, 255));
    g.FillPolygon(&p2_br, peak2, 4);

    Gdiplus::Pen wave_pen(Gdiplus::Color(255, 252, 195, 10), 1.6f);
    g.DrawLine(&wave_pen,
               ix + icon_s * 0.12f, iy + icon_s * 0.84f,
               ix + icon_s * 0.88f, iy + icon_s * 0.84f);

    const Gdiplus::REAL tx = ix + icon_s + 6.0f;
    const Gdiplus::REAL tw = (std::max)(20.0f, aw - (tx - ax) - 4.0f);
    const Gdiplus::REAL pt_main = (std::clamp)(ah * 0.22f, 7.0f, 12.0f);
    const Gdiplus::REAL pt_sub = (std::clamp)(ah * 0.15f, 6.0f, 9.0f);

    const Gdiplus::Font& f_ds = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(pt_main), Gdiplus::FontStyleBold);
    const Gdiplus::Font& f_ml = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt_sub), Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_ds(Gdiplus::Color(255, 11, 72, 108));
    Gdiplus::SolidBrush br_ml(Gdiplus::Color(255, 65, 95, 118));
    Gdiplus::StringFormat sf;
    sf.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    g.DrawString(L"MountainsLab\x00AE", -1, &f_ds,
                 Gdiplus::RectF(tx, ay + ah * 0.14f, tw, ah * 0.44f), &sf, &br_ds);
    g.DrawString(L"MountainsLab\x00AE 11", -1, &f_ml,
                 Gdiplus::RectF(tx, ay + ah * 0.54f, tw, ah * 0.36f), &sf, &br_ml);
}

inline void draw_single_annotation(
    Gdiplus::Graphics& g,
    const DocAnnotation& ann,
    const RECT& rc,
    bool is_selected,
    bool dark_paper,
    int current_page_1based,
    int total_pages,
    const std::wstring& user_info_fallback,
    double zoom,
    const POINT* callout_tip_pt = nullptr
) {
    const Gdiplus::REAL ax = static_cast<Gdiplus::REAL>(rc.left);
    const Gdiplus::REAL ay = static_cast<Gdiplus::REAL>(rc.top);
    const Gdiplus::REAL aw = static_cast<Gdiplus::REAL>((std::max)(8L, rc.right - rc.left));
    const Gdiplus::REAL ah = static_cast<Gdiplus::REAL>((std::max)(8L, rc.bottom - rc.top));
    const Gdiplus::REAL tip_x = callout_tip_pt ? static_cast<Gdiplus::REAL>(callout_tip_pt->x) : (ax + 6.0f);
    const Gdiplus::REAL tip_y = callout_tip_pt ? static_cast<Gdiplus::REAL>(callout_tip_pt->y) : (ay + ah + 10.0f);
    const Gdiplus::REAL font_pt = static_cast<Gdiplus::REAL>((std::clamp)(8.5 * zoom, 6.0, 18.0));
    const Gdiplus::Font& f_ann = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(font_pt), Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_bold = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(font_pt), Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush br_ink(dark_paper ? Gdiplus::Color(255, 232, 240, 248) : Gdiplus::Color(255, 22, 36, 54));
    Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 22, 36, 54));

    switch (ann.kind) {
    case 4: { // 矩形
        Gdiplus::SolidBrush sbr(Gdiplus::Color(70, GetRValue(ann.bg_col), GetGValue(ann.bg_col), GetBValue(ann.bg_col)));
        Gdiplus::Pen spen(gdi_col(ann.border_col, 235), 1.8f);
        g.FillRectangle(&sbr, ax, ay, aw, ah);
        g.DrawRectangle(&spen, ax, ay, aw, ah);
        if (!ann.text.empty()) {
            Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(ann.text.c_str(), -1, &f_ann, Gdiplus::RectF(ax + 4.0f, ay + 4.0f, aw - 8.0f, ah - 8.0f), &sf, &br_ink);
        }
        break;
    }
    case 5: { // 椭圆
        Gdiplus::SolidBrush sbr(Gdiplus::Color(70, GetRValue(ann.bg_col), GetGValue(ann.bg_col), GetBValue(ann.bg_col)));
        Gdiplus::Pen spen(gdi_col(ann.border_col, 235), 1.8f);
        g.FillEllipse(&sbr, ax, ay, aw, ah);
        g.DrawEllipse(&spen, ax, ay, aw, ah);
        if (!ann.text.empty()) {
            Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(ann.text.c_str(), -1, &f_ann, Gdiplus::RectF(ax + 4.0f, ay + 4.0f, aw - 8.0f, ah - 8.0f), &sf, &br_ink);
        }
        break;
    }
    case 6: // 箭头
    case 7: { // 直线
        Gdiplus::Pen apen(gdi_col(ann.border_col, 242), 2.2f);
        if (ann.kind == 6) {
            Gdiplus::AdjustableArrowCap cap(5.0f, 4.0f, TRUE);
            apen.SetCustomEndCap(&cap);
        }
        const bool flat = (ah <= 26.0f);
        const Gdiplus::REAL x0 = ax + 2.0f;
        const Gdiplus::REAL y0 = flat ? (ay + ah * 0.5f) : (ay + 2.0f);
        const Gdiplus::REAL x1 = ax + aw - 2.0f;
        const Gdiplus::REAL y1 = flat ? (ay + ah * 0.5f) : (ay + ah - 2.0f);
        g.DrawLine(&apen, x0, y0, x1, y1);
        break;
    }
    case 8: { // 日期
        SYSTEMTIME lt{};
        GetLocalTime(&lt);
        wchar_t dbuf[64]{};
        if (ann.text.empty()) {
            std::swprintf(dbuf, 64, L"%04u-%02u-%02u", lt.wYear, lt.wMonth, lt.wDay);
        } else {
            std::swprintf(dbuf, 64, L"%ls %04u-%02u-%02u", ann.text.c_str(), lt.wYear, lt.wMonth, lt.wDay);
        }
        Gdiplus::SolidBrush nbr(gdi_col(ann.bg_col, 232));
        Gdiplus::Pen npen(gdi_col(ann.border_col, 200), 1.1f);
        g.FillRectangle(&nbr, ax, ay, aw, ah);
        g.DrawRectangle(&npen, ax, ay, aw, ah);
        Gdiplus::StringFormat sf;
        sf.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        g.DrawString(dbuf, -1, &f_ann, Gdiplus::RectF(ax + 4.0f, ay + 2.0f, aw - 8.0f, ah - 4.0f), &sf, &br_dark);
        break;
    }
    case 9: { // 页码
        wchar_t pbuf[64]{};
        std::swprintf(pbuf, 64, m11::i18n::IsEnglish() ? L"Page %d / %d" : L"第 %d / %d 页", current_page_1based, total_pages);
        Gdiplus::SolidBrush nbr(gdi_col(ann.bg_col, 232));
        Gdiplus::Pen npen(gdi_col(ann.border_col, 200), 1.1f);
        g.FillRectangle(&nbr, ax, ay, aw, ah);
        g.DrawRectangle(&npen, ax, ay, aw, ah);
        Gdiplus::StringFormat sf;
        sf.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(pbuf, -1, &f_bold, Gdiplus::RectF(ax + 4.0f, ay + 2.0f, aw - 8.0f, ah - 4.0f), &sf, &br_dark);
        break;
    }
    case 10: { // 用户信息
        const std::wstring en_def_user = L"Operator: MountainsLab Metrology";
        const bool is_def_user = (user_info_fallback == L"检验员: MountainsLab Metrology");
        const std::wstring& info = ann.text.empty()
            ? ((m11::i18n::IsEnglish() && is_def_user) ? en_def_user : user_info_fallback)
            : ann.text;
        Gdiplus::SolidBrush nbr(gdi_col(ann.bg_col, 238));
        Gdiplus::Pen npen(gdi_col(ann.border_col, 210), 1.1f);
        g.FillRectangle(&nbr, ax, ay, aw, ah);
        g.DrawRectangle(&npen, ax, ay, aw, ah);
        Gdiplus::SolidBrush bar(gdi_col(ann.border_col, 240));
        g.FillRectangle(&bar, ax, ay, 4.0f, ah);
        Gdiplus::StringFormat sf;
        sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        g.DrawString(info.c_str(), -1, &f_ann, Gdiplus::RectF(ax + 8.0f, ay + 3.0f, aw - 12.0f, ah - 6.0f), &sf, &br_dark);
        break;
    }
    case 11: { // 公司标志 (Digital Surf 矢量 Logo)
        draw_digital_surf_logo(g, ax, ay, aw, ah, ann.border_col);
        break;
    }
    case 12: { // 图像来自文件
        auto bmp = load_cached_annotation_image(ann.image_path);
        if (bmp) {
            const double iw = static_cast<double>(bmp->GetWidth());
            const double ih = static_cast<double>(bmp->GetHeight());
            const double box_w = static_cast<double>((std::max)(4.0f, aw - 4.0f));
            const double box_h = static_cast<double>((std::max)(4.0f, ah - 4.0f));
            const double scale = (std::min)(box_w / iw, box_h / ih);
            const Gdiplus::REAL dw = static_cast<Gdiplus::REAL>(iw * scale);
            const Gdiplus::REAL dh = static_cast<Gdiplus::REAL>(ih * scale);
            const Gdiplus::REAL dx = ax + (aw - dw) * 0.5f;
            const Gdiplus::REAL dy = ay + (ah - dh) * 0.5f;
            Gdiplus::SolidBrush bg_img(Gdiplus::Color(220, 255, 255, 255));
            g.FillRectangle(&bg_img, ax, ay, aw, ah);
            auto old_interp = g.GetInterpolationMode();
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.DrawImage(bmp.get(), dx, dy, dw, dh);
            g.SetInterpolationMode(old_interp);
            Gdiplus::Pen fpen(gdi_col(ann.border_col, 210), 1.1f);
            g.DrawRectangle(&fpen, ax, ay, aw, ah);
        } else {
            Gdiplus::SolidBrush ph_br(Gdiplus::Color(220, 240, 245, 250));
            Gdiplus::Pen ph_pen(gdi_col(ann.border_col, 200), 1.2f);
            ph_pen.SetDashStyle(Gdiplus::DashStyleDash);
            g.FillRectangle(&ph_br, ax, ay, aw, ah);
            g.DrawRectangle(&ph_pen, ax, ay, aw, ah);
            Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            const wchar_t* msg = ann.image_path.empty() ? L"[图像占位]" : L"[无法加载图像]";
            g.DrawString(msg, -1, &f_ann, Gdiplus::RectF(ax + 4.0f, ay + 4.0f, aw - 8.0f, ah - 8.0f), &sf, &br_dark);
        }
        break;
    }
    case 1: { // 纯文本 (无边框透明)
        g.DrawString(ann.text.c_str(), -1, &f_ann,
                     Gdiplus::RectF(ax + 4.0f, ay + 2.0f, aw - 8.0f, ah - 4.0f), nullptr, &br_ink);
        break;
    }
    case 2: { // 屏幕说明便签
        Gdiplus::SolidBrush nbr(gdi_col(ann.bg_col, 245));
        Gdiplus::Pen npen(gdi_col(ann.border_col, 210), 1.2f);
        g.FillRectangle(&nbr, ax, ay, aw, ah);
        g.DrawRectangle(&npen, ax, ay, aw, ah);
        const Gdiplus::REAL fold = (std::min)(10.0f, (std::min)(aw, ah) * 0.3f);
        Gdiplus::PointF tri[3] = {
            {ax + aw - fold, ay},
            {ax + aw, ay + fold},
            {ax + aw - fold, ay + fold}
        };
        Gdiplus::SolidBrush fbr(Gdiplus::Color(110, 120, 100, 30));
        g.FillPolygon(&fbr, tri, 3);
        g.DrawString(ann.text.c_str(), -1, &f_ann,
                     Gdiplus::RectF(ax + 6.0f, ay + 4.0f, aw - 14.0f, ah - 8.0f), nullptr, &br_dark);
        break;
    }
    case 3: { // 气泡 / 批注引线 (Stage 29A: shadow + opaque card + white halo leader & solid arrowhead)
        const Gdiplus::Color raw_border = gdi_col(ann.border_col, 245);
        const double lum = 0.299 * raw_border.GetR() + 0.587 * raw_border.GetG() + 0.114 * raw_border.GetB();
        const Gdiplus::Color core_col = (lum > 195.0) ? Gdiplus::Color(245, 30, 41, 59) : raw_border;
        Gdiplus::SolidBrush shadow_br(Gdiplus::Color(52, 15, 23, 42));
        Gdiplus::SolidBrush nbr(gdi_col(ann.bg_col, 248));
        Gdiplus::Pen npen(core_col, 1.5f);

        g.FillRectangle(&shadow_br, ax + 3.0f, ay + 3.0f, aw, ah);

        const Gdiplus::REAL bcx = ax + 0.5f * aw;
        const Gdiplus::REAL bcy = ay + 0.5f * ah;
        const Gdiplus::REAL vx = tip_x - bcx;
        const Gdiplus::REAL vy = tip_y - bcy;
        const Gdiplus::REAL dist = std::hypot(vx, vy);
        if (dist > 2.0f) {
            const Gdiplus::REAL ux = vx / dist;
            const Gdiplus::REAL uy = vy / dist;
            const Gdiplus::REAL px = -uy;
            const Gdiplus::REAL py = ux;
            const Gdiplus::REAL tx_lim = (std::abs(ux) > 1e-4f) ? ((0.5f * aw) / std::abs(ux)) : 1e6f;
            const Gdiplus::REAL ty_lim = (std::abs(uy) > 1e-4f) ? ((0.5f * ah) / std::abs(uy)) : 1e6f;
            const Gdiplus::REAL t_edge = (std::min)(tx_lim, ty_lim);
            if (dist > t_edge + 2.0f) {
                const Gdiplus::REAL base_t = (std::max)(0.0f, t_edge - 2.0f);
                const Gdiplus::REAL bx = bcx + ux * base_t;
                const Gdiplus::REAL by = bcy + uy * base_t;
                const Gdiplus::REAL half_w = (std::min)(6.5f, (std::min)(aw, ah) * 0.22f);
                const Gdiplus::REAL arrow_len = static_cast<Gdiplus::REAL>((std::clamp)(9.5 * zoom, 7.5, 14.0));
                const Gdiplus::REAL arrow_hw = arrow_len * 0.44f;
                const Gdiplus::REAL abx = tip_x - ux * arrow_len * 0.85f;
                const Gdiplus::REAL aby = tip_y - uy * arrow_len * 0.85f;
                const Gdiplus::PointF wedge[3] = {
                    {bx + px * half_w, by + py * half_w},
                    {bx - px * half_w, by - py * half_w},
                    {abx, aby}
                };
                const Gdiplus::PointF ahead[3] = {
                    {tip_x, tip_y},
                    {tip_x - ux * arrow_len + px * arrow_hw, tip_y - uy * arrow_len + py * arrow_hw},
                    {tip_x - ux * arrow_len - px * arrow_hw, tip_y - uy * arrow_len - py * arrow_hw}
                };

                const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                Gdiplus::Pen white_halo(Gdiplus::Color(245, 255, 255, 255), 2.5f);
                white_halo.SetLineJoin(Gdiplus::LineJoinRound);
                Gdiplus::Pen core_pen(core_col, 1.5f);
                core_pen.SetLineJoin(Gdiplus::LineJoinRound);
                Gdiplus::SolidBrush core_br(core_col);

                g.DrawLine(&white_halo, wedge[0], wedge[2]);
                g.DrawLine(&white_halo, wedge[2], wedge[1]);
                g.DrawPolygon(&white_halo, ahead, 3);

                g.FillPolygon(&nbr, wedge, 3);
                g.DrawLine(&core_pen, wedge[0], wedge[2]);
                g.DrawLine(&core_pen, wedge[2], wedge[1]);
                g.FillPolygon(&core_br, ahead, 3);
                g.DrawPolygon(&core_pen, ahead, 3);
                g.SetSmoothingMode(prev_sm);
            }
        }
        g.FillRectangle(&nbr, ax, ay, aw, ah);
        g.DrawRectangle(&npen, ax, ay, aw, ah);
        g.DrawString(ann.text.c_str(), -1, &f_ann,
                     Gdiplus::RectF(ax + 6.0f, ay + 4.0f, aw - 12.0f, ah - 8.0f), nullptr, &br_dark);
        break;
    }
    case 0:
    default: { // 文本框
        Gdiplus::SolidBrush nbr(gdi_col(ann.bg_col, 242));
        Gdiplus::Pen npen(gdi_col(ann.border_col, 225), 1.3f);
        g.FillRectangle(&nbr, ax, ay, aw, ah);
        g.DrawRectangle(&npen, ax, ay, aw, ah);
        g.DrawString(ann.text.c_str(), -1, &f_ann,
                     Gdiplus::RectF(ax + 6.0f, ay + 4.0f, aw - 12.0f, ah - 8.0f), nullptr, &br_dark);
        break;
    }
    }

    if (is_selected) {
        Gdiplus::Pen sel_pen(Gdiplus::Color(255, 0, 188, 212), 1.6f);
        sel_pen.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawRectangle(&sel_pen, ax, ay, aw, ah);

        const Gdiplus::REAL hxs[8] = {
            ax, ax + aw * 0.5f, ax + aw, ax + aw,
            ax + aw, ax + aw * 0.5f, ax, ax
        };
        const Gdiplus::REAL hys[8] = {
            ay, ay, ay, ay + ah * 0.5f,
            ay + ah, ay + ah, ay + ah, ay + ah * 0.5f
        };
        Gdiplus::SolidBrush hfill(Gdiplus::Color(255, 224, 247, 250));
        Gdiplus::Pen hout(Gdiplus::Color(255, 0, 131, 143), 1.3f);
        for (int hi = 0; hi < 8; ++hi) {
            g.FillEllipse(&hfill, hxs[hi] - 3.5f, hys[hi] - 3.5f, 7.0f, 7.0f);
            g.DrawEllipse(&hout, hxs[hi] - 3.5f, hys[hi] - 3.5f, 7.0f, 7.0f);
        }
        if (ann.kind == 3) {
            const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            const Gdiplus::REAL r = 5.5f;
            const Gdiplus::PointF dia[4] = {
                {tip_x,     tip_y - r},
                {tip_x + r, tip_y},
                {tip_x,     tip_y + r},
                {tip_x - r, tip_y}
            };
            Gdiplus::SolidBrush br_dia(Gdiplus::Color(255, 245, 158, 11));
            Gdiplus::Pen p_dia(Gdiplus::Color(255, 120, 53, 15), 1.4f);
            g.FillPolygon(&br_dia, dia, 4);
            g.DrawPolygon(&p_dia, dia, 4);
            g.SetSmoothingMode(prev_sm);
        }
    }
}

inline void draw_scrollbars(Gdiplus::Graphics& g, const A4SheetMetrics& m) {
    if (m.max_scroll_x <= 0 && m.max_scroll_y <= 0) return;

    auto fill_pill = [&](const RECT& r, Gdiplus::Color col) {
        const float rw = static_cast<float>(r.right - r.left);
        const float rh = static_cast<float>(r.bottom - r.top);
        if (rw <= 0.5f || rh <= 0.5f) return;
        const float rad = (std::min)(rw, rh) * 0.5f;
        const float d = rad * 2.0f;
        const float x = static_cast<float>(r.left);
        const float y = static_cast<float>(r.top);
        Gdiplus::GraphicsPath gp;
        if (rh >= rw) {
            gp.AddArc(x, y, rw, d, 180.0f, 180.0f);
            gp.AddArc(x, y + rh - d, rw, d, 0.0f, 180.0f);
        } else {
            gp.AddArc(x, y, d, rh, 90.0f, 180.0f);
            gp.AddArc(x + rw - d, y, d, rh, 270.0f, 180.0f);
        }
        gp.CloseFigure();
        Gdiplus::SolidBrush br(col);
        g.FillPath(&br, &gp);
    };

    const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    const Gdiplus::Color track_col(42, 15, 23, 42);
    const Gdiplus::Color thumb_col(175, 100, 145, 175);
    if (m.max_scroll_y > 0) {
        fill_pill(m.vscroll_track, track_col);
        fill_pill(m.vscroll_thumb, thumb_col);
    }
    if (m.max_scroll_x > 0) {
        fill_pill(m.hscroll_track, track_col);
        fill_pill(m.hscroll_thumb, thumb_col);
    }
    g.SetSmoothingMode(prev_sm);
}

class SheetBaseCache {
public:
    struct Entry {
        uint64_t key = 0;
        int w = 0;
        int h = 0;
        uint64_t tick = 0;
        CachedDibSurface surf;
    };

    std::mutex mu;
    std::vector<Entry> entries;
    uint64_t clock_tick = 0;
    static constexpr size_t kMaxEntries = 8;

    static SheetBaseCache& instance() {
        static SheetBaseCache inst;
        return inst;
    }

    ~SheetBaseCache() {
        for (auto& e : entries) {
            e.surf.destroy(false);
        }
        entries.clear();
    }

    void clear() {
        std::lock_guard<std::mutex> lk(mu);
        entries.clear();
    }

    bool blit_if_hit(
        uint64_t key, int cw_req, int ch_req,
        int dst_x, int dst_y, int cw, int ch, int src_x, int src_y,
        Gdiplus::Graphics& g
    ) {
        std::lock_guard<std::mutex> lk(mu);
        for (auto& e : entries) {
            if (e.key == key && e.w == cw_req && e.h == ch_req && e.surf.hdc) {
                e.tick = ++clock_tick;
                e.surf.blit_to(g, dst_x, dst_y, cw, ch, src_x, src_y, false);
                return true;
            }
        }
        return false;
    }

    void store(uint64_t key, int cw_req, int ch_req, CachedDibSurface surf) {
        if (!surf.hdc) return;
        std::lock_guard<std::mutex> lk(mu);
        for (auto& e : entries) {
            if (e.key == key && e.w == cw_req && e.h == ch_req) {
                e.tick = ++clock_tick;
                e.surf = std::move(surf);
                return;
            }
        }
        if (entries.size() >= kMaxEntries) {
            auto oldest = std::min_element(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
                return a.tick < b.tick;
            });
            if (oldest != entries.end()) entries.erase(oldest);
        }
        Entry ne;
        ne.key = key;
        ne.w = cw_req;
        ne.h = ch_req;
        ne.tick = ++clock_tick;
        ne.surf = std::move(surf);
        entries.push_back(std::move(ne));
    }
};

inline uint64_t hash_sheet_u64(uint64_t h, uint64_t v) noexcept {
    h ^= v + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
    return h;
}

inline uint64_t hash_sheet_wstr(uint64_t h, const std::wstring& s) noexcept {
    h = hash_sheet_u64(h, static_cast<uint64_t>(s.size()));
    for (wchar_t ch : s) h = hash_sheet_u64(h, static_cast<uint64_t>(ch));
    return h;
}

inline void render_single_sheet_page(
    Gdiplus::Graphics& g,
    int sx,
    int sy,
    int page_inner_x,
    int page_inner_y,
    const A4SheetMetrics& m,
    int pg_i,
    int active_idx,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    Gdiplus::Color paper_col,
    bool dark_paper,
    bool exporting,
    bool screen_only,
    bool pure_sheet_export,
    const SYSTEMTIME& lt
) {
    const double z = (std::clamp)(st.page_zoom, 0.25, 4.0);
    const int page_inner_w = m.inner_w;
    const int page_inner_h = m.inner_h;

    if (!exporting && !screen_only) {
        const int alphas[4] = {
            st.dark_theme ? 24 : 14,
            st.dark_theme ? 36 : 20,
            st.dark_theme ? 50 : 28,
            st.dark_theme ? 68 : 38
        };
        const int offsets[4] = {8, 6, 4, 2};
        const int spreads[4] = {4, 3, 2, 1};
        for (int li = 0; li < 4; ++li) {
            Gdiplus::SolidBrush sh(Gdiplus::Color(static_cast<BYTE>(alphas[li]), 10, 20, 32));
            g.FillRectangle(&sh, sx + offsets[li], sy + offsets[li],
                            m.sheet_w + spreads[li], m.sheet_h + spreads[li]);
        }

        if (st.show_nonprint) {
            const int bleed = (std::max)(4, static_cast<int>(std::lround(12.0 * z)));
            Gdiplus::Pen p_bleed(st.dark_theme ? Gdiplus::Color(210, 120, 195, 230) : Gdiplus::Color(210, 190, 95, 20), 1.1f);
            p_bleed.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawRectangle(&p_bleed, sx - bleed, sy - bleed, m.sheet_w + 2 * bleed, m.sheet_h + 2 * bleed);

            g.DrawLine(&p_bleed, sx - bleed, sy, sx - 2, sy);
            g.DrawLine(&p_bleed, sx, sy - bleed, sx, sy - 2);
            g.DrawLine(&p_bleed, sx + m.sheet_w + 2, sy, sx + m.sheet_w + bleed, sy);
            g.DrawLine(&p_bleed, sx + m.sheet_w, sy - bleed, sx + m.sheet_w, sy - 2);
            g.DrawLine(&p_bleed, sx - bleed, sy + m.sheet_h, sx - 2, sy + m.sheet_h);
            g.DrawLine(&p_bleed, sx, sy + m.sheet_h + 2, sx, sy + m.sheet_h + bleed);
            g.DrawLine(&p_bleed, sx + m.sheet_w + 2, sy + m.sheet_h, sx + m.sheet_w + bleed, sy + m.sheet_h);
            g.DrawLine(&p_bleed, sx + m.sheet_w, sy + m.sheet_h + 2, sx + m.sheet_w, sy + m.sheet_h + bleed);
        }
    }

    Gdiplus::SolidBrush sheet(paper_col);
    g.FillRectangle(&sheet, sx, sy, m.sheet_w, m.sheet_h);
    if (!exporting && !screen_only) {
        Gdiplus::Pen p_sheet(st.dark_theme ? Gdiplus::Color(255, 76, 102, 124) : Gdiplus::Color(255, 134, 152, 170), 1.0f);
        g.DrawRectangle(&p_sheet, sx, sy, m.sheet_w, m.sheet_h);
    }

    if (!exporting && !screen_only && st.show_margins && m.band_w > 0) {
        Gdiplus::SolidBrush band_br(Gdiplus::Color(255, 24, 92, 116));
        g.FillRectangle(&band_br, sx + 1, sy + 1, m.band_w, m.sheet_h - 2);
        Gdiplus::Pen p_band(Gdiplus::Color(255, 48, 126, 152), 1.0f);
        const int step_band = (std::max)(12, static_cast<int>(std::lround(38.0 * z)));
        for (int yy = sy + static_cast<int>(std::lround(36.0 * z)); yy < sy + m.sheet_h - 10; yy += step_band) {
            g.DrawLine(&p_band, sx + 1, yy, sx + m.band_w, yy);
        }
        if (m.band_w >= 10) {
            Gdiplus::Pen p_wh2(Gdiplus::Color(255, 255, 255, 255), 1.3f);
            const Gdiplus::REAL bw = static_cast<Gdiplus::REAL>(m.band_w);
            g.DrawEllipse(&p_wh2, static_cast<Gdiplus::REAL>(sx) + bw * 0.16f, static_cast<Gdiplus::REAL>(sy) + 5.0f * static_cast<Gdiplus::REAL>(z), bw * 0.68f, bw * 0.68f);
        }
    }

    if (!exporting && !screen_only && st.show_margins) {
        Gdiplus::Pen p_inner(Gdiplus::Color(165, 24, 130, 155), 1.0f);
        p_inner.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawRectangle(&p_inner, page_inner_x, page_inner_y, page_inner_w, page_inner_h);
    }

    if (!exporting && !screen_only && pg_i == active_idx) {
        const double step = (std::max)(4.0, 16.0 * z);
        if (st.show_grid_lines) {
            Gdiplus::Pen p_gl_sub(Gdiplus::Color(65, 140, 165, 185), 1.0f);
            Gdiplus::Pen p_gl_maj(Gdiplus::Color(115, 95, 130, 158), 1.0f);
            for (int iy = 0; ; ++iy) {
                int yy = page_inner_y + static_cast<int>(std::lround(iy * step));
                if (yy >= page_inner_y + page_inner_h) break;
                g.DrawLine((iy % 5 == 0) ? &p_gl_maj : &p_gl_sub, page_inner_x, yy, page_inner_x + page_inner_w, yy);
            }
            for (int ix = 0; ; ++ix) {
                int xx = page_inner_x + static_cast<int>(std::lround(ix * step));
                if (xx >= page_inner_x + page_inner_w) break;
                g.DrawLine((ix % 5 == 0) ? &p_gl_maj : &p_gl_sub, xx, page_inner_y, xx, page_inner_y + page_inner_h);
            }
        } else if (st.show_dots) {
            Gdiplus::SolidBrush dot_fine(dark_paper ? Gdiplus::Color(90, 180, 200, 220) : Gdiplus::Color(255, 206, 214, 222));
            Gdiplus::SolidBrush dot_maj(dark_paper ? Gdiplus::Color(145, 200, 220, 238) : Gdiplus::Color(255, 148, 166, 184));
            for (int iy = 0; ; ++iy) {
                int yy = page_inner_y + static_cast<int>(std::lround(iy * step));
                if (yy >= page_inner_y + page_inner_h) break;
                bool maj_y = (iy % 5) == 0;
                for (int ix = 0; ; ++ix) {
                    int xx = page_inner_x + static_cast<int>(std::lround(ix * step));
                    if (xx >= page_inner_x + page_inner_w) break;
                    bool maj_x = (ix % 5) == 0;
                    const int ds = (maj_x && maj_y) ? 2 : 1;
                    g.FillRectangle((maj_x && maj_y) ? &dot_maj : &dot_fine, xx, yy, ds, ds);
                }
            }
        }
    }

    if (!screen_only) {
        const bool en_doc = m11::i18n::IsEnglish();
        if (st.layout_mode == 3) {
            if (st.show_filepath_banner && pg_i == active_idx) {
                const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(page_inner_x) + 0.015f * static_cast<Gdiplus::REAL>(page_inner_w);
                const Gdiplus::REAL by = static_cast<Gdiplus::REAL>(page_inner_y) + 0.002f * static_cast<Gdiplus::REAL>(page_inner_h);
                const Gdiplus::REAL bw = 0.970f * static_cast<Gdiplus::REAL>(page_inner_w);
                const Gdiplus::REAL bh = (std::max)(14.0f, 0.025f * static_cast<Gdiplus::REAL>(page_inner_h));
                const Gdiplus::REAL lw = (std::min)(bw * 0.25f, static_cast<Gdiplus::REAL>(76.0 * z));
                Gdiplus::SolidBrush lbl_br(Gdiplus::Color(255, 205, 228, 233));
                Gdiplus::SolidBrush val_br(Gdiplus::Color(255, 255, 255, 255));
                Gdiplus::Pen b_pen(Gdiplus::Color(255, 110, 126, 138), 1.0f);
                g.FillRectangle(&lbl_br, bx, by, lw, bh);
                g.FillRectangle(&val_br, bx + lw, by, bw - lw, bh);
                g.DrawRectangle(&b_pen, bx, by, bw, bh);
                g.DrawLine(&b_pen, bx + lw, by, bx + lw, by + bh);

                const Gdiplus::REAL b_pt = static_cast<Gdiplus::REAL>((std::clamp)(7.8 * z, 5.5, 15.0));
                const Gdiplus::Font& f_fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(b_pt), Gdiplus::FontStyleRegular);
                Gdiplus::SolidBrush ink(Gdiplus::Color(255, 32, 42, 52));
                Gdiplus::StringFormat sf_lc, sf_lp;
                sf_lc.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_lc.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_lc.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                sf_lp.SetAlignment(Gdiplus::StringAlignmentNear);
                sf_lp.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_lp.SetTrimming(Gdiplus::StringTrimmingEllipsisPath);
                sf_lp.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                g.DrawString(m11::i18n::Tr(L"文件路径:", L"File Path:"), -1, &f_fp, Gdiplus::RectF(bx + 2.0f, by, lw - 4.0f, bh), &sf_lc, &ink);
                const std::wstring& fp_str = !grid.filepath.empty() ? grid.filepath : (grid.name.empty() ? L"Surface" : grid.name);
                const Gdiplus::REAL lock_reserve = (st.doc_locked && !exporting) ? static_cast<Gdiplus::REAL>(90.0 * z) : 0.0f;
                g.DrawString(fp_str.c_str(), -1, &f_fp, Gdiplus::RectF(bx + lw + 6.0f, by, (std::max)(20.0f, bw - lw - 12.0f - lock_reserve), bh), &sf_lp, &ink);

                if (st.doc_locked && !exporting) {
                    const wchar_t* lock_lbl = en_doc ? L"[\xD83D\xDD12 Locked]" : L"[\xD83D\xDD12 \x5DF2\x9501\x5B9A]";
                    const Gdiplus::REAL pill_w = static_cast<Gdiplus::REAL>(82.0 * z);
                    const Gdiplus::REAL pill_x = bx + bw - pill_w - 2.0f;
                    const Gdiplus::REAL pill_y = by + 1.5f;
                    const Gdiplus::REAL pill_h = (std::max)(10.0f, bh - 3.0f);
                    Gdiplus::SolidBrush pill_bg(Gdiplus::Color(235, 185, 56, 36));
                    g.FillRectangle(&pill_bg, pill_x, pill_y, pill_w, pill_h);
                    const Gdiplus::Font& f_lock = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(static_cast<Gdiplus::REAL>((std::clamp)(7.0 * z, 5.2, 13.0))), Gdiplus::FontStyleBold);
                    Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
                    g.DrawString(lock_lbl, -1, &f_lock, Gdiplus::RectF(pill_x, pill_y, pill_w, pill_h), &sf_lc, &br_wh);
                }
            }
        } else {
            const int hdr_line_y = sy + static_cast<int>(std::lround(30.0 * z));
            Gdiplus::Pen p_hdr(Gdiplus::Color(255, 24, 92, 116), 1.4f);
            g.DrawLine(&p_hdr, sx + m.band_w + static_cast<int>(std::lround(8.0 * z)), hdr_line_y,
                       sx + m.sheet_w - static_cast<int>(std::lround(10.0 * z)), hdr_line_y);

            wchar_t date_buf[48]{};
            std::swprintf(date_buf, 48, L"%04u-%02u-%02u", lt.wYear, lt.wMonth, lt.wDay);

            const Gdiplus::REAL date_pt = static_cast<Gdiplus::REAL>((std::clamp)(8.0 * z, 5.5, 16.0));
            const Gdiplus::REAL title_pt = static_cast<Gdiplus::REAL>((std::clamp)(9.6 * z, 6.4, 19.0));
            const Gdiplus::Font& f_date = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(date_pt), Gdiplus::FontStyleRegular);
            const Gdiplus::Font& f_t = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(title_pt), Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush br_title(dark_paper ? Gdiplus::Color(255, 165, 215, 240) : Gdiplus::Color(255, 22, 74, 98));
            Gdiplus::SolidBrush br_ink(dark_paper ? Gdiplus::Color(255, 200, 218, 232) : Gdiplus::Color(255, 50, 62, 74));

            const Gdiplus::REAL hdr_left = static_cast<Gdiplus::REAL>(sx + m.band_w) + static_cast<Gdiplus::REAL>(12.0 * z);
            Gdiplus::REAL logo_offset = 0.0f;
            if (st.show_header_logo) {
                const Gdiplus::REAL lsz = static_cast<Gdiplus::REAL>(17.0 * z);
                const Gdiplus::REAL lx = hdr_left;
                const Gdiplus::REAL ly = static_cast<Gdiplus::REAL>(sy) + static_cast<Gdiplus::REAL>(6.5 * z);
                Gdiplus::SolidBrush br_ring(dark_paper ? Gdiplus::Color(255, 56, 168, 216) : Gdiplus::Color(255, 20, 92, 128));
                Gdiplus::SolidBrush br_core(dark_paper ? Gdiplus::Color(255, 18, 42, 60) : Gdiplus::Color(255, 242, 249, 255));
                Gdiplus::Pen p_ring(dark_paper ? Gdiplus::Color(255, 118, 214, 248) : Gdiplus::Color(255, 16, 74, 106), static_cast<Gdiplus::REAL>((std::max)(1.0, 1.3 * z)));
                g.FillEllipse(&br_ring, lx, ly, lsz, lsz);
                const Gdiplus::REAL pad_c = lsz * 0.16f;
                g.FillEllipse(&br_core, lx + pad_c, ly + pad_c, lsz - 2.0f * pad_c, lsz - 2.0f * pad_c);
                g.DrawEllipse(&p_ring, lx, ly, lsz, lsz);
                Gdiplus::Pen p_wave(dark_paper ? Gdiplus::Color(255, 92, 224, 184) : Gdiplus::Color(255, 22, 118, 152), static_cast<Gdiplus::REAL>((std::max)(1.0, 1.4 * z)));
                p_wave.SetLineJoin(Gdiplus::LineJoinRound);
                const Gdiplus::PointF wpts[5] = {
                    Gdiplus::PointF(lx + lsz * 0.22f, ly + lsz * 0.56f),
                    Gdiplus::PointF(lx + lsz * 0.38f, ly + lsz * 0.34f),
                    Gdiplus::PointF(lx + lsz * 0.50f, ly + lsz * 0.62f),
                    Gdiplus::PointF(lx + lsz * 0.64f, ly + lsz * 0.36f),
                    Gdiplus::PointF(lx + lsz * 0.78f, ly + lsz * 0.54f)
                };
                g.DrawLines(&p_wave, wpts, 5);
                logo_offset = lsz + static_cast<Gdiplus::REAL>(6.0 * z);
            }

            const Gdiplus::REAL date_x = hdr_left + logo_offset;
            Gdiplus::StringFormat sf_l;
            sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
            sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
            Gdiplus::RectF date_box{};
            g.MeasureString(date_buf, -1, &f_date, Gdiplus::PointF(0.0f, 0.0f), &sf_l, &date_box);
            const Gdiplus::REAL date_w = (std::max)(static_cast<Gdiplus::REAL>(64.0 * z), date_box.Width + static_cast<Gdiplus::REAL>(4.0 * z));
            g.DrawString(date_buf, -1, &f_date,
                         Gdiplus::RectF(date_x, static_cast<Gdiplus::REAL>(sy) + static_cast<Gdiplus::REAL>(4.0 * z),
                                        date_w + 4.0f, static_cast<Gdiplus::REAL>(22.0 * z)),
                         &sf_l, &br_ink);
            Gdiplus::REAL left_end = date_x + date_w;

            if (st.doc_locked && pg_i == active_idx && !exporting) {
                const wchar_t* lock_lbl = en_doc ? L"[\xD83D\xDD12 Locked]" : L"[\xD83D\xDD12 \x5DF2\x9501\x5B9A]";
                const Gdiplus::Font& f_lock = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(static_cast<Gdiplus::REAL>((std::clamp)(7.6 * z, 5.5, 14.0))), Gdiplus::FontStyleBold);
                Gdiplus::StringFormat sf_c;
                sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                Gdiplus::RectF lock_box{};
                g.MeasureString(lock_lbl, -1, &f_lock, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &lock_box);
                const Gdiplus::REAL pill_x = left_end + static_cast<Gdiplus::REAL>(6.0 * z);
                const Gdiplus::REAL pill_y = static_cast<Gdiplus::REAL>(sy) + static_cast<Gdiplus::REAL>(6.0 * z);
                const Gdiplus::REAL pill_w = (std::max)(static_cast<Gdiplus::REAL>(74.0 * z), lock_box.Width + static_cast<Gdiplus::REAL>(12.0 * z));
                const Gdiplus::REAL pill_h = static_cast<Gdiplus::REAL>(18.0 * z);
                Gdiplus::SolidBrush pill_bg(Gdiplus::Color(235, 185, 56, 36));
                g.FillRectangle(&pill_bg, pill_x, pill_y, pill_w, pill_h);
                Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
                g.DrawString(lock_lbl, -1, &f_lock, Gdiplus::RectF(pill_x, pill_y, pill_w, pill_h), &sf_c, &br_wh);
                left_end = pill_x + pill_w;
            }

            const std::wstring& page_title = (pg_i < static_cast<int>(st.pages.size())) ? st.pages[static_cast<size_t>(pg_i)].title : st.doc_note;
            const std::wstring& base_rep = !st.report_title.empty() ? st.report_title : st.doc_note;
            const std::wstring& raw_sub = (pg_i == active_idx) ? base_rep : page_title;
            const std::wstring right_sub = (en_doc && raw_sub == L"\x8868\x9762\x5F62\x8C8C\x6D4B\x91CF\x5206\x6790\x62A5\x544A")
                ? std::wstring(L"Surface Topography Analysis Report")
                : raw_sub;
            wchar_t doc_hdr[320]{};
            if (!st.lab_name.empty()) {
                const std::wstring disp_lab = (en_doc && st.lab_name == L"\x8868\x9762\x5FAE\x7EB3\x8BA1\x91CF\x5B9E\x9A8C\x5BA4")
                    ? std::wstring(L"Surface Metrology Lab")
                    : st.lab_name;
                std::swprintf(doc_hdr, 320, L"%ls \x2014 %ls \x00B7 %ls",
                              grid.name.empty() ? L"Surface" : grid.name.c_str(),
                              right_sub.c_str(), disp_lab.c_str());
            } else {
                std::swprintf(doc_hdr, 320, L"%ls \x2014 %ls",
                              grid.name.empty() ? L"Surface" : grid.name.c_str(),
                              right_sub.c_str());
            }
            Gdiplus::StringFormat sf_r;
            sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
            sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            const Gdiplus::REAL sheet_right = static_cast<Gdiplus::REAL>(sx + m.sheet_w) - static_cast<Gdiplus::REAL>(12.0 * z);
            const Gdiplus::REAL title_x = left_end + static_cast<Gdiplus::REAL>(14.0 * z);
            const Gdiplus::REAL title_w = (std::max)(24.0f, sheet_right - title_x);
            g.DrawString(doc_hdr, -1, &f_t,
                         Gdiplus::RectF(title_x, static_cast<Gdiplus::REAL>(sy) + static_cast<Gdiplus::REAL>(3.0 * z), title_w, static_cast<Gdiplus::REAL>(25.5 * z)),
                         &sf_r, &br_title);

            const int total_pgs = (std::max)(1, static_cast<int>(st.pages.size()));
            const int disp_pg = (!pure_sheet_export && st.continuous_pages && st.pages.size() > 1)
                              ? (pg_i + 1)
                              : ((std::clamp)(st.current_page, 0, total_pgs - 1) + 1);
            const Gdiplus::REAL foot_line_y = static_cast<Gdiplus::REAL>(sy + m.sheet_h) - static_cast<Gdiplus::REAL>(19.5 * z);
            const Gdiplus::REAL foot_y = foot_line_y + static_cast<Gdiplus::REAL>(1.5 * z);
            const Gdiplus::REAL foot_h = static_cast<Gdiplus::REAL>(16.0 * z);
            const Gdiplus::REAL foot_x0 = hdr_left;
            const Gdiplus::REAL foot_x1 = sheet_right;
            const Gdiplus::REAL foot_w = (std::max)(40.0f, foot_x1 - foot_x0);

            Gdiplus::Pen p_foot(dark_paper ? Gdiplus::Color(140, 88, 138, 168) : Gdiplus::Color(150, 176, 194, 208), 0.9f);
            g.DrawLine(&p_foot, foot_x0, foot_line_y, foot_x1, foot_line_y);

            const Gdiplus::REAL foot_pt = static_cast<Gdiplus::REAL>((std::clamp)(7.0 * z, 5.2, 13.5));
            const Gdiplus::Font& f_foot = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(foot_pt), Gdiplus::FontStyleRegular);
            Gdiplus::SolidBrush br_foot(dark_paper ? Gdiplus::Color(220, 172, 198, 218) : Gdiplus::Color(225, 76, 92, 108));
            Gdiplus::StringFormat sf_fl, sf_fr, sf_fc;
            sf_fl.SetAlignment(Gdiplus::StringAlignmentNear);
            sf_fr.SetAlignment(Gdiplus::StringAlignmentFar);
            sf_fc.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_fl.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_fr.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_fc.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_fl.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_fr.SetTrimming(Gdiplus::StringTrimmingNone);
            sf_fc.SetTrimming(Gdiplus::StringTrimmingNone);
            sf_fl.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            sf_fr.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
            sf_fc.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

            wchar_t foot_left[256]{}, foot_right[64]{};
            if (st.footer_style == 2) {
                std::swprintf(foot_right, 64,
                              en_doc ? L"\x2014 Page %d of %d \x2014" : L"\x2014 \x7B2C %d \x9875 / \x5171 %d \x9875 \x2014",
                              disp_pg, total_pgs);
                g.DrawString(foot_right, -1, &f_foot, Gdiplus::RectF(foot_x0, foot_y, foot_w, foot_h), &sf_fc, &br_foot);
            } else {
                const wchar_t* op = !st.operator_name.empty() ? st.operator_name.c_str() : L"MountainsLab";
                const std::wstring disp_lab = st.lab_name.empty()
                    ? std::wstring(en_doc ? L"Surface Metrology Lab" : L"\x8868\x9762\x8BA1\x91CF\x5B9E\x9A8C\x5BA4")
                    : ((en_doc && st.lab_name == L"\x8868\x9762\x5FAE\x7EB3\x8BA1\x91CF\x5B9E\x9A8C\x5BA4")
                        ? std::wstring(L"Surface Metrology Lab")
                        : st.lab_name);
                const wchar_t* inst = !st.instrument_model.empty()
                    ? st.instrument_model.c_str()
                    : ((st.footer_style == 1) ? L"3D Metrology" : L"3D Profilometer");
                if (st.footer_style == 1 || en_doc) {
                    if (st.footer_style == 1) {
                        std::swprintf(foot_left, 256, L"Operator: %ls | Instrument: %ls", op, inst);
                    } else {
                        std::swprintf(foot_left, 256, L"Operator: %ls | Lab: %ls | Instrument: %ls", op, disp_lab.c_str(), inst);
                    }
                    std::swprintf(foot_right, 64, L"Page %d of %d", disp_pg, total_pgs);
                } else {
                    std::swprintf(foot_left, 256, L"\x68C0\x9A8C\x5458: %ls | \x5B9E\x9A8C\x5BA4: %ls | \x4EEA\x5668: %ls", op, disp_lab.c_str(), inst);
                    std::swprintf(foot_right, 64, L"\x7B2C %d \x9875 / \x5171 %d \x9875", disp_pg, total_pgs);
                }
                Gdiplus::RectF r_box{};
                g.MeasureString(foot_right, -1, &f_foot, Gdiplus::PointF(0.0f, 0.0f), &sf_fr, &r_box);
                const Gdiplus::REAL r_w = (std::min)(foot_w * 0.45f, (std::max)(static_cast<Gdiplus::REAL>(54.0 * z), r_box.Width + static_cast<Gdiplus::REAL>(6.0 * z)));
                const Gdiplus::REAL page_num_left = foot_x1 - r_w;
                const Gdiplus::REAL left_w = (std::max)(24.0f, page_num_left - foot_x0 - static_cast<Gdiplus::REAL>(14.0 * z));
                g.DrawString(foot_left, -1, &f_foot, Gdiplus::RectF(foot_x0, foot_y, left_w, foot_h), &sf_fl, &br_foot);
                g.DrawString(foot_right, -1, &f_foot, Gdiplus::RectF(page_num_left, foot_y, r_w, foot_h), &sf_fr, &br_foot);
            }
        }
    }

    if (pg_i != active_idx && pg_i < static_cast<int>(st.pages.size())) {
        const auto& pg = st.pages[static_cast<size_t>(pg_i)];
        Gdiplus::Pen p_sub(Gdiplus::Color(150, 140, 168, 190), 1.0f);
        for (const auto& f : pg.frames) {
            if (!f.visible) continue;
            int fx = page_inner_x + static_cast<int>(std::lround(static_cast<double>(f.nx) * page_inner_w));
            int fy = page_inner_y + static_cast<int>(std::lround(static_cast<double>(f.ny) * page_inner_h));
            int fw = (std::max)(12, static_cast<int>(std::lround(static_cast<double>(f.nw) * page_inner_w)));
            int fh = (std::max)(12, static_cast<int>(std::lround(static_cast<double>(f.nh) * page_inner_h)));
            g.DrawRectangle(&p_sub, fx, fy, fw, fh);
        }
    }
}

inline void render_doc_sheets_base(
    Gdiplus::Graphics& g,
    const A4SheetMetrics& m,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    bool pure_sheet_export = false
) {
    Gdiplus::Color paper_col = (st.bg_mode == 1)
        ? Gdiplus::Color(255, 240, 244, 248)
        : (st.bg_mode == 2 ? Gdiplus::Color(255, 18, 42, 60) : gdi_col(st.page_bg_color));
    const bool dark_paper = (st.bg_mode == 2) ||
        (st.bg_mode == 0 && (GetRValue(st.page_bg_color) + GetGValue(st.page_bg_color) + GetBValue(st.page_bg_color)) < 360);

    const bool exporting = pure_sheet_export || st.for_export || st.runtime_export_active;
    const bool screen_only = st.screen_frames_only && !pure_sheet_export;
    const COLORREF desk_rgb = exporting
        ? RGB(paper_col.GetRed(), paper_col.GetGreen(), paper_col.GetBlue())
        : (st.dark_theme ? RGB(13, 32, 46) : RGB(158, 171, 186));
    const Gdiplus::Color desk_col = exporting ? paper_col : gdi_col(desk_rgb);

    if (g_active_target_hdc && std::abs(g_active_target_scale - 1.0) < 1e-4) {
        if (g_active_target_gdiplus_dirty) {
            g.Flush(Gdiplus::FlushIntentionSync);
            g_active_target_gdiplus_dirty = false;
        }
        RECT full_rc{0, 0, m.view_w, m.view_h};
        ::SetBkColor(g_active_target_hdc, desk_rgb);
        ::ExtTextOutW(g_active_target_hdc, 0, 0, ETO_OPAQUE, &full_rc, nullptr, 0, nullptr);
    } else {
        Gdiplus::SolidBrush desk(desk_col);
        g.FillRectangle(&desk, 0, 0, m.view_w, m.view_h);
        g_active_target_gdiplus_dirty = true;
    }

    const int avail_w = (std::max)(1, m.view_w - m.sb_size);
    const int avail_h = (std::max)(1, m.view_h - m.sb_size);
    const double z = (std::clamp)(st.page_zoom, 0.25, 4.0);
    const int page_gap = 24;
    const int page_count = (!pure_sheet_export && !screen_only && st.continuous_pages && st.pages.size() > 1)
                         ? static_cast<int>(st.pages.size()) : 1;
    const int active_idx = (!pure_sheet_export && !screen_only && st.continuous_pages && st.pages.size() > 1)
                         ? (std::clamp)(st.current_page, 0, page_count - 1) : 0;
    const int rel_inner_x = m.inner_x - m.sheet_x;
    const int rel_inner_y = m.inner_y - (m.sheet_y + active_idx * (m.sheet_h + page_gap));

    SYSTEMTIME lt{};
    GetLocalTime(&lt);

    const bool use_cache = (!exporting && !screen_only);
    const int bleed = (use_cache && st.show_nonprint) ? (std::max)(4, static_cast<int>(std::lround(12.0 * z))) : 0;
    const int padL = (std::max)(2, bleed + 4);
    const int padT = (std::max)(2, bleed + 4);
    const int padR = (std::max)(14, bleed + 4);
    const int padB = (std::max)(14, bleed + 4);
    const int cache_w = m.sheet_w + padL + padR;
    const int cache_h = m.sheet_h + padT + padB;
    const bool cache_dim_ok = use_cache && cache_w > 8 && cache_h > 8 && cache_w <= 4096 && cache_h <= 4096;

    const bool direct_clip_needed = !cache_dim_ok;
    Gdiplus::GraphicsState ws_saved = 0;
    if (direct_clip_needed) {
        ws_saved = g.Save();
        g.SetClip(Gdiplus::Rect(0, 0, avail_w, avail_h));
    }

    for (int pg_i = 0; pg_i < page_count; ++pg_i) {
        const int sx = m.sheet_x;
        const int sy = m.sheet_y + pg_i * (m.sheet_h + page_gap);
        if (sy + m.sheet_h < -32 || sy > avail_h + 32) continue;

        if (cache_dim_ok) {
            uint64_t sk = 14695981039346656037ULL;
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(m.sheet_w));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(m.sheet_h));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(m.band_w));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(rel_inner_x));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(rel_inner_y));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(m.inner_w));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(m.inner_h));
            uint64_t zb = 0;
            std::memcpy(&zb, &z, sizeof(zb));
            sk = hash_sheet_u64(sk, zb);
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(pg_i));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(active_idx));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(page_count));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(st.bg_mode));
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(st.page_bg_color));
            sk = hash_sheet_u64(sk, st.dark_theme ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, st.show_nonprint ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, st.show_margins ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, st.show_grid_lines ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, st.show_dots ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(st.layout_mode));
            sk = hash_sheet_u64(sk, st.show_filepath_banner ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, st.doc_locked ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, st.show_header_logo ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, m11::i18n::IsEnglish() ? 1ULL : 0ULL);
            sk = hash_sheet_u64(sk, static_cast<uint64_t>(st.footer_style));
            sk = hash_sheet_u64(sk, (static_cast<uint64_t>(lt.wYear) << 16) | (static_cast<uint64_t>(lt.wMonth) << 8) | static_cast<uint64_t>(lt.wDay));
            sk = hash_sheet_wstr(sk, grid.filepath);
            sk = hash_sheet_wstr(sk, grid.name);
            sk = hash_sheet_wstr(sk, st.report_title);
            sk = hash_sheet_wstr(sk, st.doc_note);
            sk = hash_sheet_wstr(sk, st.lab_name);
            sk = hash_sheet_wstr(sk, st.operator_name);
            sk = hash_sheet_wstr(sk, st.instrument_model);
            if (pg_i < static_cast<int>(st.pages.size())) {
                sk = hash_sheet_wstr(sk, st.pages[static_cast<size_t>(pg_i)].title);
                if (pg_i != active_idx) {
                    const auto& pg = st.pages[static_cast<size_t>(pg_i)];
                    sk = hash_sheet_u64(sk, static_cast<uint64_t>(pg.frames.size()));
                    for (const auto& f : pg.frames) {
                        sk = hash_sheet_u64(sk, f.visible ? 1ULL : 0ULL);
                        uint32_t fb[4]{};
                        std::memcpy(&fb[0], &f.nx, sizeof(float));
                        std::memcpy(&fb[1], &f.ny, sizeof(float));
                        std::memcpy(&fb[2], &f.nw, sizeof(float));
                        std::memcpy(&fb[3], &f.nh, sizeof(float));
                        sk = hash_sheet_u64(sk, (static_cast<uint64_t>(fb[0]) << 32) | fb[1]);
                        sk = hash_sheet_u64(sk, (static_cast<uint64_t>(fb[2]) << 32) | fb[3]);
                    }
                }
            }

            const int box_x = sx - padL;
            const int box_y = sy - padT;
            const int dst_x0 = (std::max)(0, box_x);
            const int dst_y0 = (std::max)(0, box_y);
            const int dst_x1 = (std::min)(avail_w, box_x + cache_w);
            const int dst_y1 = (std::min)(avail_h, box_y + cache_h);
            const int cw = dst_x1 - dst_x0;
            const int ch = dst_y1 - dst_y0;
            if (cw > 0 && ch > 0) {
                if (!SheetBaseCache::instance().blit_if_hit(sk, cache_w, cache_h, dst_x0, dst_y0, cw, ch, dst_x0 - box_x, dst_y0 - box_y, g)) {
                    CachedDibSurface surf;
                    if (surf.create(cache_w, cache_h)) {
                        {
                            RECT sfull{0, 0, cache_w, cache_h};
                            ::SetBkColor(surf.hdc, desk_rgb);
                            ::ExtTextOutW(surf.hdc, 0, 0, ETO_OPAQUE, &sfull, nullptr, 0, nullptr);
                            Gdiplus::Graphics sg(surf.hdc);
                            sg.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                            sg.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
                            ScopedActiveTargetHdc sg_tgt(surf.hdc, false, 1.0);
                            render_single_sheet_page(
                                sg, padL, padT, padL + rel_inner_x, padT + rel_inner_y,
                                m, pg_i, active_idx, st, grid, paper_col, dark_paper, false, false, false, lt
                            );
                        }
                        surf.blit_to(g, dst_x0, dst_y0, cw, ch, dst_x0 - box_x, dst_y0 - box_y, false);
                        SheetBaseCache::instance().store(sk, cache_w, cache_h, std::move(surf));
                    } else {
                        Gdiplus::GraphicsState fb_cs = g.Save();
                        g.SetClip(Gdiplus::Rect(0, 0, avail_w, avail_h));
                        render_single_sheet_page(
                            g, sx, sy, m.inner_x, sy + rel_inner_y,
                            m, pg_i, active_idx, st, grid, paper_col, dark_paper, exporting, screen_only, pure_sheet_export, lt
                        );
                        g.Restore(fb_cs);
                        g_active_target_gdiplus_dirty = true;
                    }
                }
            }
        } else {
            render_single_sheet_page(
                g, sx, sy, m.inner_x, sy + rel_inner_y,
                m, pg_i, active_idx, st, grid, paper_col, dark_paper, exporting, screen_only, pure_sheet_export, lt
            );
            g_active_target_gdiplus_dirty = true;
        }
    }

    if (direct_clip_needed) {
        g.Restore(ws_saved);
    }
}

} // namespace detail

namespace detail {

inline bool is_exporting(const CanvasViewState& st) noexcept {
    return st.for_export || st.runtime_export_active;
}
inline int eff_palette_idx(const CanvasViewState& st) noexcept {
    return st.runtime_style_active ? st.runtime_palette_idx : st.palette_idx;
}
inline bool eff_pal_invert(const CanvasViewState& st) noexcept {
    return st.runtime_style_active ? st.runtime_pal_invert : st.pal_invert;
}
inline double eff_z_amp(const CanvasViewState& st) noexcept {
    return st.runtime_style_active ? st.runtime_z_amp : st.z_amp;
}
inline bool eff_wireframe(const CanvasViewState& st) noexcept {
    return st.runtime_style_active ? st.runtime_wireframe : st.wireframe;
}
inline bool eff_contours_2d(const CanvasViewState& st) noexcept {
    return st.runtime_style_active ? st.runtime_contours_2d : st.show_contours_2d;
}
inline bool eff_xy_marginals_2d(const CanvasViewState& st) noexcept {
    return st.runtime_style_active ? st.runtime_xy_marginals_2d : st.show_xy_marginals_2d;
}

struct ScopedFrameOverride {
    const CanvasViewState& st;
    bool prev_style = false;
    int prev_pal = 0;
    bool prev_inv = false;
    double prev_zamp = 1.4;
    bool prev_wire = false;
    bool prev_contours_2d = false;
    bool prev_xy_marginals_2d = false;
    bool prev_axis = false;
    double prev_zmin = 0.0;
    double prev_zmax = 0.0;
    int prev_ticks = 5;

    ScopedFrameOverride(const CanvasViewState& s, const StudyFrameItem& f)
        : st(s),
          prev_style(s.runtime_style_active), prev_pal(s.runtime_palette_idx),
          prev_inv(s.runtime_pal_invert), prev_zamp(s.runtime_z_amp),
          prev_wire(s.runtime_wireframe), prev_contours_2d(s.runtime_contours_2d),
          prev_xy_marginals_2d(s.runtime_xy_marginals_2d),
          prev_axis(s.runtime_axis_active),
          prev_zmin(s.runtime_axis_z_min), prev_zmax(s.runtime_axis_z_max),
          prev_ticks(s.runtime_axis_xy_ticks) {
        if (f.use_custom_style) {
            st.runtime_style_active = true;
            st.runtime_palette_idx = (std::clamp)(f.custom_palette_idx, 0, m11::lut::kPaletteCount - 1);
            st.runtime_pal_invert = f.custom_pal_invert;
            st.runtime_z_amp = (std::clamp)(f.custom_z_amp, 0.1, 10.0);
            st.runtime_wireframe = f.custom_wireframe;
            st.runtime_contours_2d = f.custom_contours_2d;
            st.runtime_xy_marginals_2d = f.custom_xy_marginals_2d;
        }
        if (f.use_custom_axis) {
            st.runtime_axis_active = true;
            st.runtime_axis_z_min = f.axis_z_min;
            st.runtime_axis_z_max = f.axis_z_max;
            st.runtime_axis_xy_ticks = (std::clamp)(f.axis_xy_ticks, 2, 20);
        }
    }
    ~ScopedFrameOverride() {
        st.runtime_style_active = prev_style;
        st.runtime_palette_idx = prev_pal;
        st.runtime_pal_invert = prev_inv;
        st.runtime_z_amp = prev_zamp;
        st.runtime_wireframe = prev_wire;
        st.runtime_contours_2d = prev_contours_2d;
        st.runtime_xy_marginals_2d = prev_xy_marginals_2d;
        st.runtime_axis_active = prev_axis;
        st.runtime_axis_z_min = prev_zmin;
        st.runtime_axis_z_max = prev_zmax;
        st.runtime_axis_xy_ticks = prev_ticks;
    }
};

} // namespace detail

inline void render_annotations(
    Gdiplus::Graphics& g,
    const A4SheetMetrics& m,
    const CanvasViewState& st
) {
    const int avail_w = (std::max)(1, m.view_w - m.sb_size);
    const int avail_h = (std::max)(1, m.view_h - m.sb_size);
    Gdiplus::GraphicsState saved = g.Save();
    g.SetClip(Gdiplus::Rect(0, 0, avail_w, avail_h), Gdiplus::CombineModeReplace);

    const bool dark_paper = (st.bg_mode == 2) ||
        (st.bg_mode == 0 && (GetRValue(st.page_bg_color) + GetGValue(st.page_bg_color) + GetBValue(st.page_bg_color)) < 360);
    const int total_pages = (std::max)(1, static_cast<int>(st.pages.size()));
    const int cur_pg = (std::clamp)(st.current_page, 0, total_pages - 1) + 1;
    const double z = (std::clamp)(st.page_zoom, 0.25, 4.0);
    const bool exp = detail::is_exporting(st);

    for (size_t i = 0; i < st.annotations.size(); ++i) {
        const auto& ann = st.annotations[i];
        const RECT rc = annot_pixel_rect(m, ann);
        const bool is_sel = (!exp) && (static_cast<int>(i) == st.selected_annot_idx);
        POINT tip_pt{};
        if (ann.kind == 3) tip_pt = GetCalloutTipClientPt(ann, st, m);
        detail::draw_single_annotation(
            g, ann, rc, is_sel, dark_paper, cur_pg, total_pages, st.user_info_text, z,
            (ann.kind == 3) ? &tip_pt : nullptr
        );
    }

    g.Restore(saved);
}

inline void render_annotations(
    Gdiplus::Graphics& g,
    int m,
    int band_w,
    int sw,
    int sh,
    const std::vector<DocAnnotation>& annotations
) {
    A4SheetMetrics metrics{};
    metrics.view_w = m * 2 + sw;
    metrics.view_h = m * 2 + sh;
    metrics.sb_size = 0;
    metrics.sheet_x = m;
    metrics.sheet_y = m;
    metrics.sheet_w = sw;
    metrics.sheet_h = sh;
    metrics.band_w = band_w;
    metrics.inner_x = m + band_w + 16;
    metrics.inner_y = m + 34;
    metrics.inner_w = (std::max)(100, sw - band_w - 32);
    metrics.inner_h = (std::max)(80, sh - 48);

    CanvasViewState dummy_st;
    for (const auto& ann : annotations) {
        const RECT rc = annot_pixel_rect(metrics, ann);
        POINT tip_pt{};
        if (ann.kind == 3) tip_pt = GetCalloutTipClientPt(ann, dummy_st, metrics);
        detail::draw_single_annotation(
            g, ann, rc, false, false, 1, 1,
            m11::i18n::Tr(L"检验员: MountainsLab Metrology", L"Operator: MountainsLab Metrology"), 1.0,
            (ann.kind == 3) ? &tip_pt : nullptr
        );
    }
}

inline void render_doc_canvas(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    bool include_scrollbars = true
) {
    const A4SheetMetrics m = compute_a4_metrics(W, H, st, include_scrollbars);
    detail::render_doc_sheets_base(g, m, st, grid);
    render_annotations(g, m, st);
    if (include_scrollbars) {
        detail::draw_scrollbars(g, m);
    }
}

inline void paint_doc_canvas(
    HDC hdc_in,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid
) {
    detail::paint_double_buffered(hdc_in, W, H, [&](Gdiplus::Graphics& g) {
        render_doc_canvas(g, W, H, st, grid, true);
    });
}

// ============================================================================
// 5. Study Frame [1]: 表面的伪色视图 (Pseudo-color + Colorbar + Depth Hist + Cutline)
// ============================================================================

inline bool vp2d_hit_test(
    int W,
    int H,
    int mx,
    int my,
    const mt::StudiableGrid& grid,
    double& out_fx,
    double& out_fy,
    double& out_x_um,
    double& out_y_um,
    double& out_z_um
) {
    const int padL = 52, padR = 112, padT = 60, padB = 30;
    const int pW = (std::max)(24, W - padL - padR);
    const int pH = (std::max)(24, H - padT - padB);
    out_fx = (std::clamp)(static_cast<double>(mx - padL) / pW, 0.0, 1.0);
    out_fy = (std::clamp)(static_cast<double>(my - padT) / pH, 0.0, 1.0);
    if (grid.empty()) return false;
    int gx = (std::clamp)(static_cast<int>(std::llround(out_fx * (grid.nx - 1))), 0, grid.nx - 1);
    int gy = (std::clamp)(static_cast<int>(std::llround(out_fy * (grid.ny - 1))), 0, grid.ny - 1);
    out_x_um = gx * grid.dx_um;
    out_y_um = gy * grid.dy_um;
    out_z_um = grid.z_um[static_cast<size_t>(gy) * grid.nx + gx];
    return true;
}

namespace detail {

inline bool is_linear_z_param_idx(int idx41) {
    switch (idx41) {
    case 0:  // Sa
    case 1:  // Sq
    case 2:  // Sz
    case 3:  // Sp
    case 4:  // Sv
    case 9:  // Sk
    case 10: // Spk
    case 11: // Svk
    case 15: // Smc (Smc_mr50)
    case 16: // Sxp
    case 21: // Ra
    case 22: // Rq
    case 23: // Rz
    case 24: // Rp
    case 25: // Rv
    case 31: // Rk
    case 32: // Rpk
    case 33: // Rvk
        return true;
    default:
        return false;
    }
}

inline double z_disp_scale(const CanvasViewState& st) {
    return st.display_z_in_nm ? 1000.0 : 1.0;
}

inline const wchar_t* z_disp_unit(const CanvasViewState& st) {
    return st.display_z_in_nm ? L"nm" : L"\x00B5m";
}

inline double nice_tick_125(double span, int target_ticks) {
    return m11::lut::detail::nice_step_lut(span, target_ticks);
}

inline double xy_disp_scale(double len_um) noexcept {
    return (len_um >= 2000.0) ? 0.001 : 1.0;
}

inline const wchar_t* xy_disp_unit(double len_um) noexcept {
    return (len_um >= 2000.0) ? L"mm" : L"\x00B5m";
}

inline std::wstring fmt_z_compact(double v_scaled, bool in_nm) {
    if (!std::isfinite(v_scaled)) return L"-";
    wchar_t buf[48]{};
    if (in_nm) {
        std::swprintf(buf, 48, (std::abs(v_scaled) >= 1000.0) ? L"%.0f" : L"%.1f", v_scaled);
    } else {
        std::swprintf(buf, 48, L"%.2f", v_scaled);
    }
    return std::wstring(buf);
}

/// Computes P_lo..P_hi bounds, stride-sampling large grids (>65536 points) to keep 2D rendering O(1) fast.
inline bool calc_fast_percentile_bounds(
    const std::vector<double>& z,
    double lo_pct,
    double hi_pct,
    double& out_lo,
    double& out_hi
) {
    if (z.size() <= 65536ULL) {
        return mt::calc_robust_percentile_bounds(z, lo_pct, hi_pct, out_lo, out_hi);
    }
    out_lo = 0.0;
    out_hi = 0.0;
    const size_t stride = (std::max)(static_cast<size_t>(1), z.size() / 65536ULL);
    std::vector<double> sample;
    sample.reserve(65536 + 64);
    for (size_t i = 0; i < z.size(); i += stride) {
        const double v = z[i];
        if (std::isfinite(v)) sample.push_back(v);
    }
    if (sample.empty()) return false;
    if (sample.size() < 10) {
        auto mm = std::minmax_element(sample.begin(), sample.end());
        out_lo = *mm.first;
        out_hi = *mm.second;
        return true;
    }
    double p0 = (std::clamp)(lo_pct, 0.0, 100.0);
    double p1 = (std::clamp)(hi_pct, 0.0, 100.0);
    if (p1 < p0) std::swap(p0, p1);
    std::sort(sample.begin(), sample.end());
    auto quantile = [&](double pct) -> double {
        const double pos = (pct / 100.0) * static_cast<double>(sample.size() - 1);
        const size_t i0 = static_cast<size_t>(std::floor(pos));
        const size_t i1 = (std::min)(sample.size() - 1, i0 + 1);
        const double f = pos - static_cast<double>(i0);
        return sample[i0] * (1.0 - f) + sample[i1] * f;
    };
    out_lo = quantile(p0);
    out_hi = quantile(p1);
    if (!std::isfinite(out_lo) || !std::isfinite(out_hi) || (out_hi - out_lo) < 1e-12) {
        out_lo = sample.front();
        out_hi = sample.back();
    }
    return std::isfinite(out_lo) && std::isfinite(out_hi);
}

inline void add_round_rect_path(
    Gdiplus::GraphicsPath& gp,
    Gdiplus::REAL x,
    Gdiplus::REAL y,
    Gdiplus::REAL w,
    Gdiplus::REAL h,
    Gdiplus::REAL rad
) {
    const Gdiplus::REAL d = (std::min)((std::max)(1.0f, rad * 2.0f), (std::min)(w, h));
    gp.Reset();
    gp.AddArc(x, y, d, d, 180.0f, 90.0f);
    gp.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    gp.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    gp.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    gp.CloseFigure();
}

inline void fill_round_rect(
    Gdiplus::Graphics& g,
    Gdiplus::REAL x,
    Gdiplus::REAL y,
    Gdiplus::REAL w,
    Gdiplus::REAL h,
    Gdiplus::REAL rad,
    const Gdiplus::Brush& fill_br,
    const Gdiplus::Pen* border_pen = nullptr
) {
    if (w <= 1.0f || h <= 1.0f) return;
    Gdiplus::GraphicsPath gp;
    add_round_rect_path(gp, x, y, w, h, rad);
    const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.FillPath(&fill_br, &gp);
    if (border_pen) g.DrawPath(border_pen, &gp);
    g.SetSmoothingMode(prev_sm);
}

inline void render_2d_contours_overlay(
    Gdiplus::Graphics& g,
    int padL,
    int padT,
    int pW,
    int pH,
    const mt::StudiableGrid& grid,
    double z_lo,
    double z_hi,
    double colorbar_z_origin = 0.0,
    double z_disp_scale = 1.0
) {
    if (grid.nx < 2 || grid.ny < 2 || pW < 12 || pH < 12 || grid.z_um.empty()) return;
    if (!std::isfinite(z_lo) || !std::isfinite(z_hi) || z_hi <= z_lo + 1e-12) return;
    const double c_span = z_hi - z_lo;

    const int cw = (std::min)(128, grid.nx);
    const int ch = (std::min)(128, grid.ny);
    std::vector<double> fld(static_cast<size_t>(cw) * ch, 0.0);
    for (int y = 0; y < ch; ++y) {
        const int gy = (ch == grid.ny) ? y : ((ch > 1) ? static_cast<int>(static_cast<long long>(y) * (grid.ny - 1) / (ch - 1)) : 0);
        const double* src = grid.z_um.data() + static_cast<size_t>(gy) * grid.nx;
        double* dst = fld.data() + static_cast<size_t>(y) * cw;
        for (int x = 0; x < cw; ++x) {
            const int gx = (cw == grid.nx) ? x : ((cw > 1) ? static_cast<int>(static_cast<long long>(x) * (grid.nx - 1) / (cw - 1)) : 0);
            dst[x] = src[gx];
        }
    }

    constexpr int kLevels = 10;
    double levels[kLevels]{};
    for (int k = 0; k < kLevels; ++k) {
        levels[k] = z_lo + (static_cast<double>(k + 1) / static_cast<double>(kLevels + 1)) * c_span;
    }

    std::array<Gdiplus::GraphicsPath, kLevels> paths;
    struct LabelCand {
        bool valid = false;
        double len2 = 0.0;
        Gdiplus::REAL cx = 0.0f;
        Gdiplus::REAL cy = 0.0f;
    };
    LabelCand best_lbl[kLevels]{};

    static constexpr int kMsEdges[16][4] = {
        {-1, -1, -1, -1}, // 0
        { 3,  0, -1, -1}, // 1
        { 0,  1, -1, -1}, // 2
        { 3,  1, -1, -1}, // 3
        { 1,  2, -1, -1}, // 4
        { 3,  0,  1,  2}, // 5 (resolved below via vc)
        { 0,  2, -1, -1}, // 6
        { 3,  2, -1, -1}, // 7
        { 2,  3, -1, -1}, // 8
        { 0,  2, -1, -1}, // 9
        { 3,  2,  0,  1}, // 10 (resolved below via vc)
        { 1,  2, -1, -1}, // 11
        { 3,  1, -1, -1}, // 12
        { 0,  1, -1, -1}, // 13
        { 3,  0, -1, -1}, // 14
        {-1, -1, -1, -1}  // 15
    };

    const double sx = static_cast<double>(pW) / static_cast<double>(cw - 1);
    const double sy = static_cast<double>(pH) / static_cast<double>(ch - 1);
    const double step_z = c_span / static_cast<double>(kLevels + 1);
    const Gdiplus::REAL margin_px = 18.0f;

    for (int iy = 0; iy < ch - 1; ++iy) {
        const double* r0 = fld.data() + static_cast<size_t>(iy) * cw;
        const double* r1 = fld.data() + static_cast<size_t>(iy + 1) * cw;
        for (int ix = 0; ix < cw - 1; ++ix) {
            const double v00 = r0[ix];
            const double v10 = r0[ix + 1];
            const double v11 = r1[ix + 1];
            const double v01 = r1[ix];
            if (!std::isfinite(v00) || !std::isfinite(v10) || !std::isfinite(v11) || !std::isfinite(v01)) continue;

            const double cmin = (std::min)((std::min)(v00, v10), (std::min)(v11, v01));
            const double cmax = (std::max)((std::max)(v00, v10), (std::max)(v11, v01));
            if (cmax <= levels[0] || cmin >= levels[kLevels - 1]) continue;

            const int k0 = (std::max)(0, static_cast<int>(std::floor((cmin - z_lo) / step_z)) - 1);
            const int k1 = (std::min)(kLevels - 1, static_cast<int>(std::ceil((cmax - z_lo) / step_z)));
            const double vc = 0.25 * (v00 + v10 + v11 + v01);

            for (int k = k0; k <= k1; ++k) {
                const double L = levels[k];
                if (L < cmin || L > cmax) continue;
                const int mask = ((v00 >= L) ? 1 : 0) | ((v10 >= L) ? 2 : 0) | ((v11 >= L) ? 4 : 0) | ((v01 >= L) ? 8 : 0);
                if (mask == 0 || mask == 15) continue;

                int e[4] = { kMsEdges[mask][0], kMsEdges[mask][1], kMsEdges[mask][2], kMsEdges[mask][3] };
                if (mask == 5) {
                    if (vc >= L) { e[0] = 3; e[1] = 2; e[2] = 0; e[3] = 1; }
                    else         { e[0] = 3; e[1] = 0; e[2] = 1; e[3] = 2; }
                } else if (mask == 10) {
                    if (vc >= L) { e[0] = 3; e[1] = 0; e[2] = 1; e[3] = 2; }
                    else         { e[0] = 3; e[1] = 2; e[2] = 0; e[3] = 1; }
                }

                auto edge_pt = [&](int ed) -> Gdiplus::PointF {
                    double fx = static_cast<double>(ix), fy = static_cast<double>(iy);
                    auto interp = [&](double a, double b) -> double {
                        const double d = b - a;
                        return (std::abs(d) > 1e-15) ? (std::clamp)((L - a) / d, 0.0, 1.0) : 0.5;
                    };
                    switch (ed) {
                    case 0: fx += interp(v00, v10); break;
                    case 1: fx += 1.0; fy += interp(v10, v11); break;
                    case 2: fx += interp(v01, v11); fy += 1.0; break;
                    case 3: default: fy += interp(v00, v01); break;
                    }
                    return Gdiplus::PointF(
                        static_cast<Gdiplus::REAL>(padL + fx * sx),
                        static_cast<Gdiplus::REAL>(padT + fy * sy)
                    );
                };

                for (int s = 0; s < 4; s += 2) {
                    if (e[s] < 0 || e[s + 1] < 0) break;
                    const Gdiplus::PointF p0 = edge_pt(e[s]);
                    const Gdiplus::PointF p1 = edge_pt(e[s + 1]);
                    paths[k].StartFigure();
                    paths[k].AddLine(p0, p1);
                    if ((k % 2 == 1) && pW >= 90 && pH >= 70) {
                        const Gdiplus::REAL mx = 0.5f * (p0.X + p1.X);
                        const Gdiplus::REAL my = 0.5f * (p0.Y + p1.Y);
                        if (mx >= padL + margin_px && mx <= padL + pW - margin_px &&
                            my >= padT + margin_px && my <= padT + pH - margin_px) {
                            const double dxp = static_cast<double>(p1.X - p0.X);
                            const double dyp = static_cast<double>(p1.Y - p0.Y);
                            const double l2 = dxp * dxp + dyp * dyp;
                            if (!best_lbl[k].valid || l2 > best_lbl[k].len2) {
                                best_lbl[k] = LabelCand{true, l2, mx, my};
                            }
                        }
                    }
                }
            }
        }
    }

    Gdiplus::GraphicsState cs = g.Save();
    g.IntersectClip(Gdiplus::Rect(padL, padT, pW, pH));
    const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    Gdiplus::Pen p_minor(Gdiplus::Color(155, 15, 23, 42), 0.9f);
    Gdiplus::Pen p_halo(Gdiplus::Color(165, 255, 255, 255), 2.3f);
    Gdiplus::Pen p_major(Gdiplus::Color(235, 15, 23, 42), 1.4f);

    for (int k = 0; k < kLevels; ++k) {
        if (paths[k].GetPointCount() < 2) continue;
        if (k % 2 == 1) {
            g.DrawPath(&p_halo, &paths[k]);
            g.DrawPath(&p_major, &paths[k]);
        } else {
            g.DrawPath(&p_minor, &paths[k]);
        }
    }

    const bool large_offset = (std::abs(z_lo - colorbar_z_origin) > 100.0 * c_span);
    const Gdiplus::Font& f_lbl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.5f), Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush br_lbl_bg(Gdiplus::Color(220, 255, 255, 255));
    Gdiplus::Pen p_lbl_bd(Gdiplus::Color(215, 30, 41, 59), 0.9f);
    Gdiplus::SolidBrush br_lbl_txt(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::StringFormat sf_c;
    sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    std::vector<Gdiplus::PointF> placed_lbls;
    for (int k = 1; k < kLevels; k += 2) {
        if (!best_lbl[k].valid) continue;
        bool too_close = false;
        for (const auto& pt : placed_lbls) {
            if (std::hypot(best_lbl[k].cx - pt.X, best_lbl[k].cy - pt.Y) < 28.0f) {
                too_close = true;
                break;
            }
        }
        if (too_close) continue;

        double disp_v = (large_offset ? (levels[k] - z_lo) : (levels[k] - colorbar_z_origin)) * z_disp_scale;
        const double scaled_span = c_span * z_disp_scale;
        if (!std::isfinite(disp_v) || std::abs(disp_v) < 0.05) disp_v = 0.0;
        wchar_t lbuf[32]{};
        if (scaled_span >= 15.0) std::swprintf(lbuf, 32, L"%.0f", disp_v);
        else if (scaled_span >= 1.5) std::swprintf(lbuf, 32, L"%.1f", disp_v);
        else std::swprintf(lbuf, 32, L"%.2f", disp_v);
        if (lbuf[0] == L'-' && std::abs(disp_v) < 0.05) {
            std::swprintf(lbuf, 32, (scaled_span >= 15.0) ? L"0" : ((scaled_span >= 1.5) ? L"0.0" : L"0.00"));
        }

        Gdiplus::RectF meas{};
        g.MeasureString(lbuf, -1, &f_lbl, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &meas);
        const Gdiplus::REAL lw = (std::max)(16.0f, meas.Width + 6.0f);
        const Gdiplus::REAL lh = 12.0f;
        const Gdiplus::REAL lx = (std::clamp)(best_lbl[k].cx - lw * 0.5f, static_cast<Gdiplus::REAL>(padL + 2), (std::max)(static_cast<Gdiplus::REAL>(padL + 2), static_cast<Gdiplus::REAL>(padL + pW) - lw - 2.0f));
        const Gdiplus::REAL ly = (std::clamp)(best_lbl[k].cy - lh * 0.5f, static_cast<Gdiplus::REAL>(padT + 2), (std::max)(static_cast<Gdiplus::REAL>(padT + 2), static_cast<Gdiplus::REAL>(padT + pH) - lh - 2.0f));
        fill_round_rect(g, lx, ly, lw, lh, 3.0f, br_lbl_bg, &p_lbl_bd);
        g.DrawString(lbuf, -1, &f_lbl, Gdiplus::RectF(lx, ly, lw, lh), &sf_c, &br_lbl_txt);
        placed_lbls.push_back(Gdiplus::PointF(best_lbl[k].cx, best_lbl[k].cy));
    }

    g.SetSmoothingMode(prev_sm);
    g.Restore(cs);
}

inline void render_2d_xy_marginals(
    Gdiplus::Graphics& g,
    const RECT& xprof_rc,
    const RECT& yprof_rc,
    int padL,
    int padT,
    int pW,
    int pH,
    const mt::StudiableGrid& grid,
    double cursor_nx,
    double cursor_ny,
    bool bench,
    bool display_z_in_nm = false
) {
    if (grid.nx < 2 || grid.ny < 2 || grid.z_um.empty()) return;
    const int xw = xprof_rc.right - xprof_rc.left;
    const int xh = xprof_rc.bottom - xprof_rc.top;
    const int yw = yprof_rc.right - yprof_rc.left;
    const int yh = yprof_rc.bottom - yprof_rc.top;
    if (xw < 24 || xh < 18 || yw < 18 || yh < 24) return;

    const double u_cur = (std::clamp)(cursor_nx, 0.0, 1.0);
    const double v_cur = bench ? (1.0 - (std::clamp)(cursor_ny, 0.0, 1.0)) : (std::clamp)(cursor_ny, 0.0, 1.0);
    const int gx_cur = (std::clamp)(static_cast<int>(std::lround(u_cur * static_cast<double>(grid.nx - 1))), 0, grid.nx - 1);
    const int gy_cur = (std::clamp)(static_cast<int>(std::lround(v_cur * static_cast<double>(grid.ny - 1))), 0, grid.ny - 1);

    Gdiplus::SolidBrush br_bg(Gdiplus::Color(255, 248, 251, 255));
    Gdiplus::Pen p_bd(Gdiplus::Color(255, 148, 163, 184), 1.0f);
    Gdiplus::Pen p_cur(Gdiplus::Color(220, 2, 132, 199), 1.1f);
    p_cur.SetDashStyle(Gdiplus::DashStyleDash);
    Gdiplus::SolidBrush br_fill(Gdiplus::Color(42, 2, 132, 199));
    Gdiplus::Pen p_curve_x(Gdiplus::Color(245, 2, 132, 199), 1.35f);
    Gdiplus::Pen p_curve_y(Gdiplus::Color(245, 15, 118, 110), 1.35f);
    Gdiplus::SolidBrush br_fill_y(Gdiplus::Color(42, 15, 118, 110));
    const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.3f), Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush br_tag_bg(Gdiplus::Color(215, 255, 255, 255));
    Gdiplus::SolidBrush br_tag_fg(Gdiplus::Color(255, 15, 23, 42));
    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    auto draw_marg_tag = [&](const RECT& rc, const wchar_t* tag_txt) {
        const Gdiplus::REAL max_w = (std::max)(22.0f, static_cast<Gdiplus::REAL>(rc.right - rc.left - 4));
        const size_t tlen = tag_txt ? std::wcslen(tag_txt) : 0;
        Gdiplus::REAL pt = 5.8f;
        Gdiplus::REAL est_w = static_cast<Gdiplus::REAL>(tlen) * 4.5f + 6.0f;
        if (est_w > max_w) {
            pt = 5.0f;
            est_w = static_cast<Gdiplus::REAL>(tlen) * 3.9f + 6.0f;
        }
        const Gdiplus::REAL lw = (std::min)(max_w, (std::max)(24.0f, est_w));
        const Gdiplus::REAL tx = static_cast<Gdiplus::REAL>(rc.right) - lw - 2.0f;
        const Gdiplus::REAL ty = static_cast<Gdiplus::REAL>(rc.top + 1);
        const Gdiplus::Font& f_use = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(pt), Gdiplus::FontStyleBold);
        g.FillRectangle(&br_tag_bg, tx, ty, lw, 11.5f);
        g.DrawString(tag_txt, -1, &f_use, Gdiplus::RectF(tx, ty, lw, 11.5f), &sf_r, &br_tag_fg);
    };

    thread_local std::vector<double> tl_vals;
    thread_local std::vector<Gdiplus::PointF> tl_pts;
    thread_local std::vector<Gdiplus::PointF> tl_poly;

    // 1. Horizontal X-Profile Z(x, y_cur) below heatmap
    {
        const int nX = (std::min)(96, (std::max)(24, xw));
        tl_vals.resize(static_cast<size_t>(nX));
        double lo = std::numeric_limits<double>::infinity();
        double hi = -std::numeric_limits<double>::infinity();
        const double* row = grid.z_um.data() + static_cast<size_t>(gy_cur) * grid.nx;
        for (int i = 0; i < nX; ++i) {
            const int gx = (i * (grid.nx - 1)) / (nX - 1);
            const double v = row[gx];
            tl_vals[static_cast<size_t>(i)] = v;
            if (std::isfinite(v)) {
                if (v < lo) lo = v;
                if (v > hi) hi = v;
            }
        }
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
        g.FillRectangle(&br_bg, xprof_rc.left, xprof_rc.top, xw, xh);
        if (std::isfinite(lo) && std::isfinite(hi)) {
            const double raw_sp = hi - lo;
            const double sp = (raw_sp < 1e-9) ? 1.0 : raw_sp;
            const double zlo = lo - 0.10 * sp;
            const double zsp = sp * 1.20;
            tl_pts.clear();
            tl_poly.clear();
            const Gdiplus::REAL bot_y = static_cast<Gdiplus::REAL>(xprof_rc.bottom - 1);
            for (int i = 0; i < nX; ++i) {
                const double v = tl_vals[static_cast<size_t>(i)];
                if (!std::isfinite(v)) continue;
                const Gdiplus::REAL px = static_cast<Gdiplus::REAL>(xprof_rc.left) +
                    (static_cast<Gdiplus::REAL>(i) / static_cast<Gdiplus::REAL>(nX - 1)) * static_cast<Gdiplus::REAL>(xw);
                const Gdiplus::REAL py = static_cast<Gdiplus::REAL>(xprof_rc.top + 2) +
                    static_cast<Gdiplus::REAL>(1.0 - (v - zlo) / zsp) * static_cast<Gdiplus::REAL>((std::max)(4, xh - 4));
                tl_pts.emplace_back(px, py);
            }
            if (tl_pts.size() >= 2) {
                tl_poly.emplace_back(tl_pts.front().X, bot_y);
                tl_poly.insert(tl_poly.end(), tl_pts.begin(), tl_pts.end());
                tl_poly.emplace_back(tl_pts.back().X, bot_y);
                Gdiplus::GraphicsState cs = g.Save();
                g.IntersectClip(Gdiplus::Rect(xprof_rc.left, xprof_rc.top, xw, xh));
                g.FillPolygon(&br_fill, tl_poly.data(), static_cast<INT>(tl_poly.size()));
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                g.DrawLines(&p_curve_x, tl_pts.data(), static_cast<INT>(tl_pts.size()));
                g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
                const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(padL + u_cur * pW);
                g.DrawLine(&p_cur, cx, static_cast<Gdiplus::REAL>(xprof_rc.top), cx, static_cast<Gdiplus::REAL>(xprof_rc.bottom));
                g.Restore(cs);
            }
            wchar_t lbl[40]{};
            if (display_z_in_nm) {
                const double sp_nm = raw_sp * 1000.0;
                std::swprintf(lbl, 40, (sp_nm >= 1000.0) ? L"\x0394Zx=%.0fnm" : L"\x0394Zx=%.1fnm", sp_nm);
            } else {
                std::swprintf(lbl, 40, L"\x0394Zx=%.1f\x00B5m", raw_sp);
            }
            draw_marg_tag(xprof_rc, lbl);
        }
        g.DrawRectangle(&p_bd, xprof_rc.left, xprof_rc.top, xw, xh);
    }

    // 2. Vertical Y-Profile Z(x_cur, y) right of heatmap
    {
        const int nY = (std::min)(96, (std::max)(24, yh));
        tl_vals.resize(static_cast<size_t>(nY));
        double lo = std::numeric_limits<double>::infinity();
        double hi = -std::numeric_limits<double>::infinity();
        for (int i = 0; i < nY; ++i) {
            const int gy = (i * (grid.ny - 1)) / (nY - 1);
            const double v = grid.z_um[static_cast<size_t>(gy) * grid.nx + static_cast<size_t>(gx_cur)];
            tl_vals[static_cast<size_t>(i)] = v;
            if (std::isfinite(v)) {
                if (v < lo) lo = v;
                if (v > hi) hi = v;
            }
        }
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
        g.FillRectangle(&br_bg, yprof_rc.left, yprof_rc.top, yw, yh);
        if (std::isfinite(lo) && std::isfinite(hi)) {
            const double raw_sp = hi - lo;
            const double sp = (raw_sp < 1e-9) ? 1.0 : raw_sp;
            const double zlo = lo - 0.10 * sp;
            const double zsp = sp * 1.20;
            tl_pts.clear();
            tl_poly.clear();
            const Gdiplus::REAL left_x = static_cast<Gdiplus::REAL>(yprof_rc.left + 1);
            for (int i = 0; i < nY; ++i) {
                const double v = tl_vals[static_cast<size_t>(i)];
                if (!std::isfinite(v)) continue;
                const Gdiplus::REAL py = static_cast<Gdiplus::REAL>(yprof_rc.top) +
                    (static_cast<Gdiplus::REAL>(i) / static_cast<Gdiplus::REAL>(nY - 1)) * static_cast<Gdiplus::REAL>(yh);
                const Gdiplus::REAL px = static_cast<Gdiplus::REAL>(yprof_rc.left + 2) +
                    static_cast<Gdiplus::REAL>((v - zlo) / zsp) * static_cast<Gdiplus::REAL>((std::max)(4, yw - 4));
                tl_pts.emplace_back(px, py);
            }
            if (tl_pts.size() >= 2) {
                tl_poly.emplace_back(left_x, tl_pts.front().Y);
                tl_poly.insert(tl_poly.end(), tl_pts.begin(), tl_pts.end());
                tl_poly.emplace_back(left_x, tl_pts.back().Y);
                Gdiplus::GraphicsState cs = g.Save();
                g.IntersectClip(Gdiplus::Rect(yprof_rc.left, yprof_rc.top, yw, yh));
                g.FillPolygon(&br_fill_y, tl_poly.data(), static_cast<INT>(tl_poly.size()));
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                g.DrawLines(&p_curve_y, tl_pts.data(), static_cast<INT>(tl_pts.size()));
                g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
                const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(padT + v_cur * pH);
                g.DrawLine(&p_cur, static_cast<Gdiplus::REAL>(yprof_rc.left), cy, static_cast<Gdiplus::REAL>(yprof_rc.right), cy);
                g.Restore(cs);
            }
            wchar_t lbl[40]{};
            if (display_z_in_nm) {
                const double sp_nm = raw_sp * 1000.0;
                std::swprintf(lbl, 40, (sp_nm >= 1000.0) ? L"\x0394Zy=%.0fnm" : L"\x0394Zy=%.1fnm", sp_nm);
            } else {
                std::swprintf(lbl, 40, L"\x0394Zy=%.1f\x00B5m", raw_sp);
            }
            draw_marg_tag(yprof_rc, lbl);
        }
        g.DrawRectangle(&p_bd, yprof_rc.left, yprof_rc.top, yw, yh);
    }

    g.SetSmoothingMode(prev_sm);
}

class LoupeSurfaceCache {
public:
    std::mutex mu;
    CachedDibSurface surf;

    static LoupeSurfaceCache& instance() {
        static LoupeSurfaceCache inst;
        return inst;
    }

    ~LoupeSurfaceCache() {
        surf.destroy(false);
    }

    void clear() {
        std::lock_guard<std::mutex> lk(mu);
        surf.destroy(true);
    }
};

inline void render_2d_loupe_lens(
    Gdiplus::Graphics& g,
    int padL,
    int padT,
    int pW,
    int pH,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const std::array<uint32_t, 256>& lut256,
    double disp_zmin,
    double disp_span,
    bool flat_span,
    double cb_z_origin,
    double len_x,
    bool bench
) {
    if (grid.nx < 2 || grid.ny < 2 || pW < 60 || pH < 60 || grid.z_um.empty()) return;
    if (!std::isfinite(st.cursor_norm_x) || !std::isfinite(st.cursor_norm_y) ||
        st.cursor_norm_x < 0.0 || st.cursor_norm_x > 1.0 ||
        st.cursor_norm_y < 0.0 || st.cursor_norm_y > 1.0) {
        return;
    }

    const int L = (pW >= 152 && pH >= 152) ? 136 : (std::max)(56, (std::min)(136, (std::min)(pW - 10, pH - 10)));
    const double u_cur = (std::clamp)(st.cursor_norm_x, 0.0, 1.0);
    const double v_cur = bench ? (1.0 - (std::clamp)(st.cursor_norm_y, 0.0, 1.0)) : (std::clamp)(st.cursor_norm_y, 0.0, 1.0);
    const Gdiplus::REAL cur_px = static_cast<Gdiplus::REAL>(padL + u_cur * pW);
    const Gdiplus::REAL cur_py = static_cast<Gdiplus::REAL>(padT + v_cur * pH);

    const Gdiplus::REAL lf = static_cast<Gdiplus::REAL>(L);
    const Gdiplus::REAL min_x = static_cast<Gdiplus::REAL>(padL + 5);
    const Gdiplus::REAL max_x = (std::max)(min_x, static_cast<Gdiplus::REAL>(padL + pW - 5) - lf);
    const Gdiplus::REAL min_y = static_cast<Gdiplus::REAL>(padT + 5);
    const Gdiplus::REAL max_y = (std::max)(min_y, static_cast<Gdiplus::REAL>(padT + pH - 5) - lf);
    const Gdiplus::REAL off = 16.0f;

    const Gdiplus::REAL cands[4][2] = {
        {cur_px + off, cur_py + off},
        {cur_px - off - lf, cur_py + off},
        {cur_px + off, cur_py - off - lf},
        {cur_px - off - lf, cur_py - off - lf}
    };
    Gdiplus::REAL lx = min_x, ly = min_y;
    bool placed = false;
    for (int ci = 0; ci < 4; ++ci) {
        if (cands[ci][0] >= min_x && cands[ci][0] <= max_x &&
            cands[ci][1] >= min_y && cands[ci][1] <= max_y) {
            lx = cands[ci][0];
            ly = cands[ci][1];
            placed = true;
            break;
        }
    }
    if (!placed) {
        lx = (cur_px <= padL + pW * 0.5f) ? max_x : min_x;
        ly = (cur_py <= padT + pH * 0.5f) ? max_y : min_y;
        const bool covers_cur = (cur_px >= lx - 5.0f && cur_px <= lx + lf + 5.0f &&
                                 cur_py >= ly - 5.0f && cur_py <= ly + lf + 5.0f);
        if (covers_cur) {
            const Gdiplus::REAL alt_x = (std::abs(cur_px - min_x) > std::abs(cur_px - max_x)) ? min_x : max_x;
            const Gdiplus::REAL alt_y = (std::abs(cur_py - min_y) > std::abs(cur_py - max_y)) ? min_y : max_y;
            if (std::abs(alt_x - cur_px) >= std::abs(alt_y - cur_py)) lx = alt_x;
            else ly = alt_y;
        }
    }

    // Build 4x bilinear interpolated lens image into persistent 32bpp DIB surface (zero per-frame Bitmap alloc)
    std::lock_guard<std::mutex> loupe_lk(LoupeSurfaceCache::instance().mu);
    CachedDibSurface& loupeSurf = LoupeSurfaceCache::instance().surf;
    if (!loupeSurf.hdc || loupeSurf.w != L || loupeSurf.h != L) {
        if (!loupeSurf.create(L, L)) return;
    }
    double loc_zmin = std::numeric_limits<double>::infinity();
    double loc_zmax = -std::numeric_limits<double>::infinity();
    {
        uint32_t* base = static_cast<uint32_t*>(loupeSurf.bits);
        const double du_px = 0.25 / static_cast<double>(pW);
        const double dv_px = 0.25 / static_cast<double>(pH);
        const double inv_span = 1.0 / (std::max)(disp_span, 1e-12);
        const double half_L = 0.5 * static_cast<double>(L - 1);
        const int gnx1 = grid.nx - 1;
        const int gny1 = grid.ny - 1;
        const double fnx1 = static_cast<double>(gnx1);
        const double fny1 = static_cast<double>(gny1);
        const double* zdata = grid.z_um.data();
        for (int y = 0; y < L; ++y) {
            const double v = v_cur + (static_cast<double>(y) - half_L) * dv_px;
            uint32_t* row = base + static_cast<size_t>(y) * static_cast<size_t>(L);
            if (v < 0.0 || v > 1.0) {
                for (int x = 0; x < L; ++x) row[x] = 0xFF182230U;
                continue;
            }
            const double fy = v * fny1;
            const int y0 = (std::min)(gny1, static_cast<int>(fy));
            const int y1 = (std::min)(gny1, y0 + 1);
            const double ty = fy - static_cast<double>(y0);
            const double* row0 = zdata + static_cast<size_t>(y0) * static_cast<size_t>(grid.nx);
            const double* row1 = zdata + static_cast<size_t>(y1) * static_cast<size_t>(grid.nx);
            for (int x = 0; x < L; ++x) {
                const double u = u_cur + (static_cast<double>(x) - half_L) * du_px;
                uint32_t pxcol = 0xFF182230U;
                if (u >= 0.0 && u <= 1.0) {
                    const double fx = u * fnx1;
                    const int x0 = (std::min)(gnx1, static_cast<int>(fx));
                    const int x1 = (std::min)(gnx1, x0 + 1);
                    const double tx = fx - static_cast<double>(x0);
                    const double z00 = row0[x0];
                    const double z10 = row0[x1];
                    const double z01 = row1[x0];
                    const double z11 = row1[x1];
                    double zv = std::numeric_limits<double>::quiet_NaN();
                    if (std::isfinite(z00) && std::isfinite(z10) && std::isfinite(z01) && std::isfinite(z11)) {
                        const double z0 = z00 + (z10 - z00) * tx;
                        const double z1 = z01 + (z11 - z01) * tx;
                        zv = z0 + (z1 - z0) * ty;
                    } else if (std::isfinite(z00)) {
                        zv = z00;
                    }
                    if (!std::isfinite(zv)) {
                        pxcol = 0xFFFFF9A6U;
                    } else {
                        if (zv < loc_zmin) loc_zmin = zv;
                        if (zv > loc_zmax) loc_zmax = zv;
                        const double t = flat_span ? 0.5 : (std::clamp)((zv - disp_zmin) * inv_span, 0.0, 1.0);
                        const int lut_i = (std::clamp)(static_cast<int>(t * 255.0 + 0.5), 0, 255);
                        pxcol = lut256[static_cast<size_t>(lut_i)] | 0xFF000000U;
                    }
                }
                row[x] = pxcol;
            }
        }
    }

    const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    // 1) Soft shadow
    {
        Gdiplus::SolidBrush br_sh(Gdiplus::Color(70, 15, 23, 42));
        fill_round_rect(g, lx + 3.0f, ly + 4.0f, lf, lf, 10.0f, br_sh);
    }

    // 2) Clipped rounded 4x bilinear image + center reticle + HUD badges + micro-scale bar
    {
        Gdiplus::GraphicsState ls = g.Save();
        Gdiplus::GraphicsPath clip_gp;
        add_round_rect_path(clip_gp, lx, ly, lf, lf, 10.0f);
        g.SetClip(&clip_gp, Gdiplus::CombineModeIntersect);
        if (loupeSurf.gdi_wrap) {
            const Gdiplus::CompositingMode prev_cm = g.GetCompositingMode();
            g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
            g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
            g.DrawImage(loupeSurf.gdi_wrap.get(), static_cast<INT>(std::lround(lx)), static_cast<INT>(std::lround(ly)), L, L);
            g.SetCompositingMode(prev_cm);
        }

        // Center crosshair reticle
        const Gdiplus::REAL cx = lx + lf * 0.5f;
        const Gdiplus::REAL cy = ly + lf * 0.5f;
        Gdiplus::Pen p_ret_w(Gdiplus::Color(220, 248, 250, 252), 2.4f);
        Gdiplus::Pen p_ret_b(Gdiplus::Color(245, 14, 165, 233), 1.2f);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
        g.DrawLine(&p_ret_w, cx - 14.0f, cy, cx - 4.0f, cy);
        g.DrawLine(&p_ret_w, cx + 4.0f, cy, cx + 14.0f, cy);
        g.DrawLine(&p_ret_w, cx, cy - 14.0f, cx, cy - 4.0f);
        g.DrawLine(&p_ret_w, cx, cy + 4.0f, cx, cy + 14.0f);
        g.DrawLine(&p_ret_b, cx - 14.0f, cy, cx - 4.0f, cy);
        g.DrawLine(&p_ret_b, cx + 4.0f, cy, cx + 14.0f, cy);
        g.DrawLine(&p_ret_b, cx, cy - 14.0f, cx, cy - 4.0f);
        g.DrawLine(&p_ret_b, cx, cy + 4.0f, cx, cy + 14.0f);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.DrawEllipse(&p_ret_w, cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);
        g.DrawEllipse(&p_ret_b, cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);

        // Top-left 4x pill
        {
            Gdiplus::SolidBrush br_4x(Gdiplus::Color(228, 14, 165, 233));
            Gdiplus::SolidBrush br_w(Gdiplus::Color(255, 255, 255, 255));
            const Gdiplus::Font& f_4x = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.8f), Gdiplus::FontStyleBold);
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
            g.FillRectangle(&br_4x, lx + 6.0f, ly + 6.0f, 22.0f, 13.5f);
            g.DrawString(L"4\x00D7", -1, &f_4x, Gdiplus::RectF(lx + 6.0f, ly + 6.0f, 22.0f, 13.5f), &sf_c, &br_w);
        }

        // Top-right [min..max µm/nm] local height badge (aligned with colorbar_z_origin)
        if (std::isfinite(loc_zmin) && std::isfinite(loc_zmax) && lf >= 88.0f) {
            const double z_sc = st.display_z_in_nm ? 1000.0 : 1.0;
            const bool large_off = (std::abs(disp_zmin - cb_z_origin) > 100.0 * (std::max)(disp_span, 1e-12));
            double dlo = (large_off ? (loc_zmin - disp_zmin) : (loc_zmin - cb_z_origin)) * z_sc;
            double dhi = (large_off ? (loc_zmax - disp_zmin) : (loc_zmax - cb_z_origin)) * z_sc;
            if (std::abs(dlo) < 0.05) dlo = 0.0;
            if (std::abs(dhi) < 0.05) dhi = 0.0;
            const double scaled_span = disp_span * z_sc;
            wchar_t zbuf[48]{};
            if (st.display_z_in_nm) {
                std::swprintf(zbuf, 48, (scaled_span >= 20.0) ? L"[%.0f..%.0fnm]" : L"[%.1f..%.1fnm]", dlo, dhi);
            } else {
                std::swprintf(zbuf, 48, (disp_span >= 20.0) ? L"[%.1f..%.1f\x00B5m]" : L"[%.2f..%.2f\x00B5m]", dlo, dhi);
            }
            const Gdiplus::Font& f_z = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(5.8f), Gdiplus::FontStyleBold);
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            const Gdiplus::REAL zb_w = static_cast<Gdiplus::REAL>(std::wcslen(zbuf)) * 4.4f + 2.0f;
            const Gdiplus::REAL zw = (std::min)(lf - 36.0f, (std::max)(44.0f, zb_w + 8.0f));
            const Gdiplus::REAL zx = lx + lf - zw - 5.0f;
            const Gdiplus::REAL zy = ly + 6.0f;
            Gdiplus::SolidBrush br_zbg(Gdiplus::Color(208, 15, 23, 42));
            Gdiplus::SolidBrush br_zw(Gdiplus::Color(255, 248, 250, 252));
            g.FillRectangle(&br_zbg, zx, zy, zw, 13.5f);
            g.DrawString(zbuf, -1, &f_z, Gdiplus::RectF(zx, zy, zw, 13.5f), &sf_c, &br_zw);
        }

        // Bottom-right physical micro-scale bar
        if (len_x > 1e-6 && lf >= 76.0f) {
            const double lens_phys_w = (static_cast<double>(L) * 0.25 / static_cast<double>(pW)) * len_x;
            static constexpr double kNice[10] = { 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0 };
            const double target_um = lens_phys_w * 0.30;
            double nice_um = kNice[0];
            double best_d = std::abs(kNice[0] - target_um);
            for (double v : kNice) {
                const double d = std::abs(v - target_um);
                if (d < best_d) { best_d = d; nice_um = v; }
            }
            const int sb_px = (std::clamp)(static_cast<int>(std::lround((nice_um / (std::max)(lens_phys_w, 1e-9)) * L)), 14, L / 2);
            const Gdiplus::REAL sx1 = lx + lf - 8.0f;
            const Gdiplus::REAL sx0 = sx1 - static_cast<Gdiplus::REAL>(sb_px);
            const Gdiplus::REAL sy = ly + lf - 9.0f;
            Gdiplus::SolidBrush br_sb_bg(Gdiplus::Color(190, 15, 23, 42));
            Gdiplus::SolidBrush br_sb_fg(Gdiplus::Color(255, 248, 250, 252));
            Gdiplus::Pen p_sb_out(Gdiplus::Color(235, 15, 23, 42), 1.0f);
            g.FillRectangle(&br_sb_bg, sx0 - 4.0f, sy - 13.0f, static_cast<Gdiplus::REAL>(sb_px) + 8.0f, 18.0f);
            g.FillRectangle(&br_sb_fg, sx0, sy, static_cast<Gdiplus::REAL>(sb_px), 3.0f);
            g.DrawRectangle(&p_sb_out, sx0, sy, static_cast<Gdiplus::REAL>(sb_px), 3.0f);
            wchar_t sbuf[24]{};
            std::swprintf(sbuf, 24, (nice_um >= 1.0) ? L"%.0f\x00B5m" : L"%.1f\x00B5m", nice_um);
            const Gdiplus::Font& f_sb = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(5.8f), Gdiplus::FontStyleBold);
            Gdiplus::StringFormat sf_sb;
            sf_sb.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_sb.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(sbuf, -1, &f_sb, Gdiplus::RectF(sx0 - 4.0f, sy - 12.5f, static_cast<Gdiplus::REAL>(sb_px) + 8.0f, 11.5f), &sf_sb, &br_sb_fg);
        }

        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.Restore(ls);
    }

    // 3) Double rounded border: outer #F8FAFC + inner #0EA5E9
    {
        Gdiplus::GraphicsPath gp;
        add_round_rect_path(gp, lx, ly, lf, lf, 10.0f);
        Gdiplus::Pen p_outer(Gdiplus::Color(245, 248, 250, 252), 2.8f);
        Gdiplus::Pen p_inner(Gdiplus::Color(250, 14, 165, 233), 1.5f);
        g.DrawPath(&p_outer, &gp);
        g.DrawPath(&p_inner, &gp);
    }

    g.SetSmoothingMode(prev_sm);
}

inline void compute_2d_plot_layout(
    int W,
    int H,
    const CanvasViewState& st,
    bool xy_marg,
    int& padL,
    int& padT,
    int& pW,
    int& pH,
    RECT& xprof_rc,
    RECT& yprof_rc
) {
    const bool bench = (st.layout_mode == 3);
    padL = 56;
    padT = 68;
    pW = (std::max)(24, W - 176);
    pH = (std::max)(24, H - 100);
    if (bench) {
        const int availW = (std::max)(36, W - 54 - 88);
        const int availH = (std::max)(36, H - 48 - (st.cursor_active ? 74 : 66));
        const int side = (std::min)(availW, availH);
        padL = 52;
        padT = 45;
        pW = side;
        pH = side;
    }
    const int full_pW = pW;
    const int full_pH = pH;
    xprof_rc = RECT{0, 0, 0, 0};
    yprof_rc = RECT{0, 0, 0, 0};
    if (xy_marg && full_pW >= 96 && full_pH >= 96) {
        const int marg_gap = 6;
        const int marg_h = (std::clamp)(static_cast<int>(std::lround(full_pH * 0.22)), 24, 72);
        const int marg_w = (std::clamp)(static_cast<int>(std::lround(full_pW * 0.20)), 24, 72);
        pW = (std::max)(32, full_pW - marg_w - marg_gap);
        pH = (std::max)(32, full_pH - marg_h - marg_gap);
        xprof_rc = RECT{ padL, padT + pH + marg_gap, padL + pW, padT + pH + marg_gap + marg_h };
        yprof_rc = RECT{ padL + pW + marg_gap, padT, padL + pW + marg_gap + marg_w, padT + pH };
    }
}

} // namespace detail

struct RoiQuickStats2D {
    bool valid = false;
    int sample_count = 0;
    double width_um = 0.0;
    double height_um = 0.0;
    double sa_um = 0.0;
    double sq_um = 0.0;
    double sz_um = 0.0;
    double mean_delta_z_um = 0.0;
};

/// Fast (<1 ms even on multi-megapixel grids) local sub-region statistics for 2D ROI overlay.
inline RoiQuickStats2D Compute2DRoiQuickStats(
    const mt::StudiableGrid& grid,
    const CanvasViewState& st
) {
    RoiQuickStats2D out;
    if (grid.nx < 2 || grid.ny < 2 || grid.z_um.size() < static_cast<size_t>(grid.nx) * grid.ny) return out;

    double u0 = (std::clamp)(st.roi_nx0, 0.0, 1.0);
    double u1 = (std::clamp)(st.roi_nx1, 0.0, 1.0);
    double v0 = (std::clamp)(st.roi_ny0, 0.0, 1.0);
    double v1 = (std::clamp)(st.roi_ny1, 0.0, 1.0);
    if (u0 > u1) std::swap(u0, u1);
    if (v0 > v1) std::swap(v0, v1);

    const double len_x = static_cast<double>(grid.nx - 1) * (std::max)(grid.dx_um, 1e-9);
    const double len_y = static_cast<double>(grid.ny - 1) * (std::max)(grid.dy_um, 1e-9);
    out.width_um = (u1 - u0) * len_x;
    out.height_um = (v1 - v0) * len_y;

    const int ix0 = (std::clamp)(static_cast<int>(std::floor(u0 * static_cast<double>(grid.nx - 1))), 0, grid.nx - 1);
    const int ix1 = (std::clamp)(static_cast<int>(std::ceil(u1 * static_cast<double>(grid.nx - 1))), ix0, grid.nx - 1);
    const int iy0 = (std::clamp)(static_cast<int>(std::floor(v0 * static_cast<double>(grid.ny - 1))), 0, grid.ny - 1);
    const int iy1 = (std::clamp)(static_cast<int>(std::ceil(v1 * static_cast<double>(grid.ny - 1))), iy0, grid.ny - 1);

    const long long roi_nx = static_cast<long long>(ix1 - ix0 + 1);
    const long long roi_ny = static_cast<long long>(iy1 - iy0 + 1);
    const long long roi_total = roi_nx * roi_ny;
    int step = 1;
    if (roi_total > 4096LL) {
        step = (std::max)(1, static_cast<int>(std::ceil(std::sqrt(static_cast<double>(roi_total) / 2304.0))));
    }

    double sum = 0.0;
    double zlo = std::numeric_limits<double>::infinity();
    double zhi = -std::numeric_limits<double>::infinity();
    int cnt = 0;
    for (int y = iy0; y <= iy1; y += step) {
        const double* row = grid.z_um.data() + static_cast<size_t>(y) * grid.nx;
        for (int x = ix0; x <= ix1; x += step) {
            const double v = row[x];
            if (!std::isfinite(v)) continue;
            sum += v;
            if (v < zlo) zlo = v;
            if (v > zhi) zhi = v;
            ++cnt;
        }
    }
    if (cnt <= 0) return out;
    const double roi_mean = sum / static_cast<double>(cnt);

    double abs_dev = 0.0;
    double sq_dev = 0.0;
    for (int y = iy0; y <= iy1; y += step) {
        const double* row = grid.z_um.data() + static_cast<size_t>(y) * grid.nx;
        for (int x = ix0; x <= ix1; x += step) {
            const double v = row[x];
            if (!std::isfinite(v)) continue;
            const double d = v - roi_mean;
            abs_dev += std::abs(d);
            sq_dev += d * d;
        }
    }

    const size_t full_total = grid.z_um.size();
    const size_t full_stride = (full_total > 4096u) ? (full_total / 4096u) : 1u;
    double full_sum = 0.0;
    size_t full_cnt = 0;
    for (size_t i = 0; i < full_total; i += full_stride) {
        const double v = grid.z_um[i];
        if (std::isfinite(v)) {
            full_sum += v;
            ++full_cnt;
        }
    }
    const double full_mean = (full_cnt > 0) ? (full_sum / static_cast<double>(full_cnt)) : roi_mean;

    out.valid = true;
    out.sample_count = cnt;
    out.sa_um = abs_dev / static_cast<double>(cnt);
    out.sq_um = std::sqrt(sq_dev / static_cast<double>(cnt));
    out.sz_um = (std::isfinite(zlo) && std::isfinite(zhi)) ? (std::max)(0.0, zhi - zlo) : 0.0;
    out.mean_delta_z_um = roi_mean - full_mean;
    return out;
}

/// Returns frame-local logical plot bounds and 2D ROI rectangle for drag/corner-resize hit-testing.
inline void Get2DRoiPlotAndBoxRects(
    int logW,
    int logH,
    const CanvasViewState& st,
    RECT& outPlotRc,
    RECT& outRoiRc
) {
    int padL = 0, padT = 0, pW = 0, pH = 0;
    RECT xr{}, yr{};
    detail::compute_2d_plot_layout(logW, logH, st, detail::eff_xy_marginals_2d(st), padL, padT, pW, pH, xr, yr);
    outPlotRc = RECT{ padL, padT, padL + pW, padT + pH };

    double u0 = (std::clamp)(st.roi_nx0, 0.0, 1.0);
    double u1 = (std::clamp)(st.roi_nx1, 0.0, 1.0);
    double v0 = (std::clamp)(st.roi_ny0, 0.0, 1.0);
    double v1 = (std::clamp)(st.roi_ny1, 0.0, 1.0);
    if (u0 > u1) std::swap(u0, u1);
    if (v0 > v1) std::swap(v0, v1);

    int rx0 = padL + static_cast<int>(std::lround(u0 * static_cast<double>(pW)));
    int ry0 = padT + static_cast<int>(std::lround(v0 * static_cast<double>(pH)));
    int rx1 = padL + static_cast<int>(std::lround(u1 * static_cast<double>(pW)));
    int ry1 = padT + static_cast<int>(std::lround(v1 * static_cast<double>(pH)));
    if (rx1 < rx0 + 4) rx1 = (std::min)(padL + pW, rx0 + 4);
    if (ry1 < ry0 + 4) ry1 = (std::min)(padT + pH, ry0 + 4);
    outRoiRc = RECT{ rx0, ry0, rx1, ry1 };
}

namespace detail {

inline void render_2d_roi_stats_overlay(
    Gdiplus::Graphics& g,
    int padL,
    int padT,
    int pW,
    int pH,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    bool exp
) {
    if (!st.show_2d_roi_stats || grid.nx < 2 || grid.ny < 2 || pW < 24 || pH < 24) return;
    struct RoiStatsMemo {
        const double* z_ptr = nullptr;
        size_t z_sz = 0;
        int nx = 0, ny = 0;
        double dx = 0.0, dy = 0.0, z_first = 0.0, z_mid = 0.0, z_last = 0.0;
        uint64_t rev = 0;
        double r0 = 0.0, r1 = 0.0, r2 = 0.0, r3 = 0.0;
        bool bench_mode = false;
        RoiQuickStats2D stats{};
    };
    thread_local RoiStatsMemo tl_roi_memo;
    const bool bench_now = (st.layout_mode == 3);
    const size_t z_sz = grid.z_um.size();
    const double z_first = (z_sz > 0 && std::isfinite(grid.z_um[0])) ? grid.z_um[0] : -999999.0;
    const double z_mid = (z_sz > 0 && std::isfinite(grid.z_um[z_sz / 2])) ? grid.z_um[z_sz / 2] : -999999.0;
    const double z_last = (z_sz > 0 && std::isfinite(grid.z_um[z_sz - 1])) ? grid.z_um[z_sz - 1] : -999999.0;
    const bool hit_roi_memo = (tl_roi_memo.stats.valid &&
        tl_roi_memo.z_ptr == grid.z_um.data() && tl_roi_memo.z_sz == z_sz &&
        tl_roi_memo.nx == grid.nx && tl_roi_memo.ny == grid.ny &&
        tl_roi_memo.dx == grid.dx_um && tl_roi_memo.dy == grid.dy_um &&
        tl_roi_memo.z_first == z_first && tl_roi_memo.z_mid == z_mid && tl_roi_memo.z_last == z_last &&
        tl_roi_memo.rev == st.grid_revision && tl_roi_memo.bench_mode == bench_now &&
        tl_roi_memo.r0 == st.roi_nx0 && tl_roi_memo.r1 == st.roi_ny0 &&
        tl_roi_memo.r2 == st.roi_nx1 && tl_roi_memo.r3 == st.roi_ny1);
    if (!hit_roi_memo) {
        tl_roi_memo.z_ptr = grid.z_um.data();
        tl_roi_memo.z_sz = z_sz;
        tl_roi_memo.nx = grid.nx; tl_roi_memo.ny = grid.ny;
        tl_roi_memo.dx = grid.dx_um; tl_roi_memo.dy = grid.dy_um;
        tl_roi_memo.z_first = z_first; tl_roi_memo.z_mid = z_mid; tl_roi_memo.z_last = z_last;
        tl_roi_memo.rev = st.grid_revision;
        tl_roi_memo.bench_mode = bench_now;
        tl_roi_memo.r0 = st.roi_nx0; tl_roi_memo.r1 = st.roi_ny0;
        tl_roi_memo.r2 = st.roi_nx1; tl_roi_memo.r3 = st.roi_ny1;
        tl_roi_memo.stats = Compute2DRoiQuickStats(grid, st);
    }
    const RoiQuickStats2D& rs = tl_roi_memo.stats;
    if (!rs.valid) return;

    double u0 = (std::clamp)(st.roi_nx0, 0.0, 1.0);
    double u1 = (std::clamp)(st.roi_nx1, 0.0, 1.0);
    double v0 = (std::clamp)(st.roi_ny0, 0.0, 1.0);
    double v1 = (std::clamp)(st.roi_ny1, 0.0, 1.0);
    if (u0 > u1) std::swap(u0, u1);
    if (v0 > v1) std::swap(v0, v1);

    const Gdiplus::REAL rx0 = static_cast<Gdiplus::REAL>(padL) + static_cast<Gdiplus::REAL>(u0 * pW);
    const Gdiplus::REAL ry0 = static_cast<Gdiplus::REAL>(padT) + static_cast<Gdiplus::REAL>(v0 * pH);
    const Gdiplus::REAL rx1 = (std::max)(rx0 + 6.0f, static_cast<Gdiplus::REAL>(padL) + static_cast<Gdiplus::REAL>(u1 * pW));
    const Gdiplus::REAL ry1 = (std::max)(ry0 + 6.0f, static_cast<Gdiplus::REAL>(padT) + static_cast<Gdiplus::REAL>(v1 * pH));
    const Gdiplus::REAL rw = rx1 - rx0;
    const Gdiplus::REAL rh = ry1 - ry0;

    Gdiplus::GraphicsState cs = g.Save();
    g.IntersectClip(Gdiplus::Rect(padL, padT, pW, pH));
    const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    Gdiplus::SolidBrush br_fill(Gdiplus::Color(26, 6, 182, 212));
    g.FillRectangle(&br_fill, rx0, ry0, rw, rh);

    Gdiplus::Pen p_halo(Gdiplus::Color(175, 15, 23, 42), 2.6f);
    Gdiplus::Pen p_roi(Gdiplus::Color(250, 250, 204, 21), 1.6f);
    static constexpr Gdiplus::REAL kRoiDash[2] = {5.0f, 3.0f};
    p_roi.SetDashPattern(kRoiDash, 2);
    g.DrawRectangle(&p_halo, rx0, ry0, rw, rh);
    g.DrawRectangle(&p_roi, rx0, ry0, rw, rh);

    if (!exp) {
        const Gdiplus::REAL hs = 6.0f;
        const Gdiplus::REAL h2 = hs * 0.5f;
        const Gdiplus::REAL min_cx = static_cast<Gdiplus::REAL>(padL) + h2 + 0.5f;
        const Gdiplus::REAL max_cx = static_cast<Gdiplus::REAL>(padL + pW) - h2 - 0.5f;
        const Gdiplus::REAL min_cy = static_cast<Gdiplus::REAL>(padT) + h2 + 0.5f;
        const Gdiplus::REAL max_cy = static_cast<Gdiplus::REAL>(padT + pH) - h2 - 0.5f;
        const Gdiplus::PointF corners[4] = {
            {(std::clamp)(rx0, min_cx, max_cx), (std::clamp)(ry0, min_cy, max_cy)},
            {(std::clamp)(rx1, min_cx, max_cx), (std::clamp)(ry0, min_cy, max_cy)},
            {(std::clamp)(rx0, min_cx, max_cx), (std::clamp)(ry1, min_cy, max_cy)},
            {(std::clamp)(rx1, min_cx, max_cx), (std::clamp)(ry1, min_cy, max_cy)}
        };
        Gdiplus::SolidBrush br_h(Gdiplus::Color(255, 250, 204, 21));
        Gdiplus::Pen p_h(Gdiplus::Color(255, 15, 23, 42), 1.1f);
        for (const auto& c : corners) {
            g.FillRectangle(&br_h, c.X - h2, c.Y - h2, hs, hs);
            g.DrawRectangle(&p_h, c.X - h2, c.Y - h2, hs, hs);
        }
    }

    if (pW >= 80 && pH >= 64) {
        const bool en = m11::i18n::IsEnglish();
        const double z_sc = z_disp_scale(st);
        const wchar_t* zu = z_disp_unit(st);
        const std::wstring s_sa = fmt_z_compact(rs.sa_um * z_sc, st.display_z_in_nm);
        const std::wstring s_sq = fmt_z_compact(rs.sq_um * z_sc, st.display_z_in_nm);
        const std::wstring s_sz = fmt_z_compact(rs.sz_um * z_sc, st.display_z_in_nm);
        const double dz_sc = rs.mean_delta_z_um * z_sc;
        const std::wstring s_dz = fmt_z_compact(std::abs(dz_sc), st.display_z_in_nm);
        const wchar_t* dz_sgn = (dz_sc >= 0.0) ? L"+" : L"-";

        wchar_t l1[96]{}, l2[96]{}, l3[96]{}, l4[96]{};
        std::swprintf(l1, 96, en ? L"Size: %.1f\x00D7%.1f \x00B5m" : L"\x5C3A\x5BF8: %.1f\x00D7%.1f \x00B5m", rs.width_um, rs.height_um);
        std::swprintf(l2, 96, L"Sa=%ls  Sq=%ls %ls", s_sa.c_str(), s_sq.c_str(), zu);
        std::swprintf(l3, 96, L"Sz=%ls %ls", s_sz.c_str(), zu);
        std::swprintf(l4, 96, en ? L"Mean \x0394Z=%ls%ls %ls" : L"\x5747\x503C \x0394Z=%ls%ls %ls", dz_sgn, s_dz.c_str(), zu);
        const wchar_t* lines[4] = { l1, l2, l3, l4 };

        Gdiplus::StringFormat sf_l;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        const Gdiplus::REAL max_card_w = (std::max)(56.0f, static_cast<Gdiplus::REAL>(pW) - 8.0f);
        Gdiplus::REAL card_pt = (pW >= 240) ? 6.6f : 5.9f;
        size_t max_len_i = 1;
        for (size_t li = 2; li < 4; ++li) {
            if (std::wcslen(lines[li]) > std::wcslen(lines[max_len_i])) max_len_i = li;
        }
        Gdiplus::RectF b0{}, b1{};
        const Gdiplus::Font& f_probe0 = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(card_pt), Gdiplus::FontStyleBold);
        const Gdiplus::Font& f_probe1 = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(card_pt), Gdiplus::FontStyleRegular);
        g.MeasureString(lines[0], -1, &f_probe0, Gdiplus::PointF(0.0f, 0.0f), &sf_l, &b0);
        g.MeasureString(lines[max_len_i], -1, &f_probe1, Gdiplus::PointF(0.0f, 0.0f), &sf_l, &b1);
        Gdiplus::REAL txt_w = (std::max)(b0.Width, b1.Width);
        if (txt_w + 12.0f > max_card_w) {
            card_pt = 5.0f;
            const Gdiplus::Font& f_sm = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, 5.0f, Gdiplus::FontStyleBold);
            g.MeasureString(lines[max_len_i], -1, &f_sm, Gdiplus::PointF(0.0f, 0.0f), &sf_l, &b0);
            txt_w = b0.Width;
        }
        const Gdiplus::REAL line_h = (card_pt >= 6.0f) ? 12.0f : 10.5f;
        const Gdiplus::REAL cw = (std::min)(max_card_w, (std::max)(60.0f, txt_w + 12.0f));
        const Gdiplus::REAL ch = line_h * 4.0f + 6.0f;

        const Gdiplus::REAL boundL = static_cast<Gdiplus::REAL>(padL + 3);
        const Gdiplus::REAL boundT = static_cast<Gdiplus::REAL>(padT + 3);
        const Gdiplus::REAL boundR = static_cast<Gdiplus::REAL>(padL + pW - 3);
        const Gdiplus::REAL boundB = static_cast<Gdiplus::REAL>(padT + pH - 3);

        Gdiplus::REAL cx = boundR - cw;
        Gdiplus::REAL cy = boundB - ch;
        const Gdiplus::REAL gap = 6.0f;
        if (rx1 + gap + cw <= boundR) {
            cx = rx1 + gap;
            cy = (std::clamp)(ry0, boundT, (std::max)(boundT, boundB - ch));
        } else if (rx0 - gap - cw >= boundL) {
            cx = rx0 - gap - cw;
            cy = (std::clamp)(ry0, boundT, (std::max)(boundT, boundB - ch));
        } else if (ry1 + gap + ch <= boundB) {
            cx = (std::clamp)(rx0, boundL, (std::max)(boundL, boundR - cw));
            cy = ry1 + gap;
        } else if (ry0 - gap - ch >= boundT) {
            cx = (std::clamp)(rx0, boundL, (std::max)(boundL, boundR - cw));
            cy = ry0 - gap - ch;
        } else {
            cx = (std::max)(boundL, boundR - cw);
            cy = boundT;
        }

        Gdiplus::SolidBrush cbg(Gdiplus::Color(228, 15, 23, 42));
        Gdiplus::Pen cbd(Gdiplus::Color(240, 250, 204, 21), 1.1f);
        fill_round_rect(g, cx, cy, cw, ch, 5.0f, cbg, &cbd);

        const Gdiplus::Font& f_hdr = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(card_pt), Gdiplus::FontStyleBold);
        const Gdiplus::Font& f_val = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(card_pt), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 250, 204, 21));
        Gdiplus::SolidBrush br_val(Gdiplus::Color(255, 241, 245, 249));
        for (int i = 0; i < 4; ++i) {
            g.DrawString(
                lines[i], -1, (i == 0) ? &f_hdr : &f_val,
                Gdiplus::RectF(cx + 6.0f, cy + 3.0f + static_cast<Gdiplus::REAL>(i) * line_h, (std::max)(16.0f, cw - 12.0f), line_h),
                &sf_l, (i == 0) ? &br_hdr : &br_val
            );
        }
    }

    g.SetSmoothingMode(prev_sm);
    g.Restore(cs);
}

inline uint64_t hash_u64(uint64_t seed, uint64_t val) noexcept {
    seed ^= val + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
    return seed;
}

inline uint64_t hash_double(uint64_t seed, double v) noexcept {
    uint64_t bits = 0;
    const double norm = (v == 0.0) ? 0.0 : v;
    std::memcpy(&bits, &norm, sizeof(bits));
    return hash_u64(seed, bits);
}

inline uint64_t hash_wstring(uint64_t seed, const std::wstring& s) noexcept {
    seed = hash_u64(seed, static_cast<uint64_t>(s.size()));
    for (wchar_t ch : s) {
        seed = hash_u64(seed, static_cast<uint64_t>(ch));
    }
    return seed;
}

inline uint64_t hash_colorbar_state(uint64_t seed, const m11::lut::InteractiveColorbarState& cb) noexcept {
    seed = hash_double(seed, cb.clip_lo);
    seed = hash_double(seed, cb.clip_hi);
    seed = hash_double(seed, cb.midpoint);
    seed = hash_u64(seed, cb.custom_active ? 1ULL : 0ULL);
    seed = hash_u64(seed, static_cast<uint64_t>(cb.synced_palette_idx));
    seed = hash_u64(seed, static_cast<uint64_t>(cb.end_lo_rgb[0]) | (static_cast<uint64_t>(cb.end_lo_rgb[1]) << 8) | (static_cast<uint64_t>(cb.end_lo_rgb[2]) << 16));
    seed = hash_u64(seed, static_cast<uint64_t>(cb.end_hi_rgb[0]) | (static_cast<uint64_t>(cb.end_hi_rgb[1]) << 8) | (static_cast<uint64_t>(cb.end_hi_rgb[2]) << 16));
    for (int i = 0; i < 7; ++i) {
        seed = hash_double(seed, cb.stops[i].pos);
        seed = hash_u64(seed, static_cast<uint64_t>(cb.stops[i].r) | (static_cast<uint64_t>(cb.stops[i].g) << 8) | (static_cast<uint64_t>(cb.stops[i].b) << 16));
    }
    return seed;
}

inline uint64_t compute_grid_base_hash(const mt::StudiableGrid& grid, uint64_t grid_revision) noexcept {
    uint64_t h = 14695981039346656037ULL;
    h = hash_u64(h, grid_revision);
    h = hash_u64(h, static_cast<uint64_t>(grid.nx));
    h = hash_u64(h, static_cast<uint64_t>(grid.ny));
    h = hash_u64(h, static_cast<uint64_t>(grid.studiable_type));
    h = hash_double(h, grid.dx_um);
    h = hash_double(h, grid.dy_um);
    const size_t zn = grid.z_um.size();
    h = hash_u64(h, static_cast<uint64_t>(zn));
    h = hash_u64(h, reinterpret_cast<uintptr_t>(grid.z_um.data()));
    if (zn > 0) {
        const size_t idxs[5] = { 0u, zn / 4u, zn / 2u, (zn * 3u) / 4u, zn - 1u };
        for (size_t idx : idxs) h = hash_double(h, grid.z_um[idx]);
    }
    h = hash_wstring(h, grid.name);
    h = hash_wstring(h, grid.filepath);
    return h;
}

inline uint64_t compute_grid_res_hash(
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    uint64_t grid_revision
) noexcept {
    uint64_t h = compute_grid_base_hash(grid, grid_revision);
    h = hash_double(h, res.all41[0]);
    h = hash_double(h, res.all41[1]);
    h = hash_double(h, res.all41[2]);
    h = hash_double(h, res.all41[8]);
    h = hash_double(h, res.all41[17]);
    h = hash_double(h, res.all41[21]);
    h = hash_double(h, res.all41[36]);
    h = hash_double(h, res.all41[39]);
    h = hash_u64(h, static_cast<uint64_t>(res.prof_study.x_um.size()));
    h = hash_double(h, res.prof_study.step_height_um);
    h = hash_double(h, res.prof_study.cut_ra);
    h = hash_u64(h, static_cast<uint64_t>(res.part_study.count));
    h = hash_u64(h, res.watershed_study.valid ? 1ULL : 0ULL);
    h = hash_double(h, res.watershed_study.spd);
    h = hash_u64(h, res.afm_force_study.valid ? 1ULL : 0ULL);
    h = hash_u64(h, res.fiber_study.valid ? 1ULL : 0ULL);
    h = hash_u64(h, res.thickness_study.valid ? 1ULL : 0ULL);
    h = hash_u64(h, res.force_vol_study.valid ? 1ULL : 0ULL);
    h = hash_u64(h, res.tomo_study.valid ? 1ULL : 0ULL);
    h = hash_u64(h, res.shell_cad_study.valid ? 1ULL : 0ULL);
    return h;
}

struct Base2DMeta {
    int padL = 0, padT = 0, pW = 0, pH = 0;
    RECT xprof_rc{};
    RECT yprof_rc{};
    int cbX = 0, cbW = 0;
    double zmin = 0.0, zmax = 1.0, raw_span = 1.0;
    double disp_zmin = 0.0, disp_zmax = 1.0, disp_span = 1.0;
    bool flat_span = false;
    bool robust_lut_active = false;
    bool has_nmp_nan = false;
    double prof_mean_1d = 0.0;
    double len_x = 1.0, len_y = 1.0;
    std::array<uint32_t, 256> lut256{};
};

class Base2DCache {
public:
    struct Entry {
        uint64_t key = 0;
        int w = 0;
        int h = 0;
        uint64_t tick = 0;
        Base2DMeta meta{};
        CachedDibSurface surf;
    };

    std::mutex mu;
    std::vector<Entry> entries;
    uint64_t clock_tick = 0;
    static constexpr size_t kMaxEntries = 16;

    static Base2DCache& instance() {
        static Base2DCache inst;
        return inst;
    }

    ~Base2DCache() {
        for (auto& e : entries) {
            e.surf.destroy(false);
        }
        entries.clear();
    }

    void clear() {
        std::lock_guard<std::mutex> lk(mu);
        entries.clear();
    }

    bool copy_and_draw_if_hit(uint64_t key, int W, int H, int physW, int physH, Gdiplus::Graphics& g, Base2DMeta& out_meta) {
        std::lock_guard<std::mutex> lk(mu);
        for (auto& e : entries) {
            if (e.key == key && e.w == physW && e.h == physH && e.surf.hdc) {
                e.tick = ++clock_tick;
                out_meta = e.meta;
                e.surf.blit_to(g, 0, 0, W, H, 0, 0, true);
                return true;
            }
        }
        return false;
    }

    void store(uint64_t key, int physW, int physH, const Base2DMeta& meta, CachedDibSurface surf) {
        if (!surf.hdc) return;
        std::lock_guard<std::mutex> lk(mu);
        for (auto& e : entries) {
            if (e.key == key && e.w == physW && e.h == physH) {
                e.tick = ++clock_tick;
                e.meta = meta;
                e.surf = std::move(surf);
                return;
            }
        }
        if (entries.size() >= kMaxEntries) {
            auto oldest = std::min_element(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
                return a.tick < b.tick;
            });
            if (oldest != entries.end()) entries.erase(oldest);
        }
        Entry ne;
        ne.key = key;
        ne.w = physW;
        ne.h = physH;
        ne.tick = ++clock_tick;
        ne.meta = meta;
        ne.surf = std::move(surf);
        entries.push_back(std::move(ne));
    }
};

inline void render_vp_2d_base_layer(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    bool exp,
    int eff_pal,
    bool eff_inv,
    bool bench,
    bool badge_visible,
    const wchar_t* title_override,
    bool include_static_badge,
    Base2DMeta& meta
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    if (bench) {
        std::wstring auto_title = format_chain_title(grid, st.applied_ops_snapshot);
        const wchar_t* title = (title_override && title_override[0]) ? title_override : auto_title.c_str();
        const Gdiplus::Font& f_t = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, 9.5f, Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush tbr(Gdiplus::Color(255, 24, 30, 38));
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        const Gdiplus::REAL tr_w = (std::max)(24.0f, static_cast<Gdiplus::REAL>(W) - (badge_visible ? 50.0f : 16.0f));
        g.DrawString(title, -1, &f_t, Gdiplus::RectF(8.0f, 6.0f, tr_w, 19.0f), &sf_c, &tbr);
    } else if (st.frame_title) {
        const wchar_t* title = (title_override && title_override[0])
            ? title_override
            : (m11::i18n::IsEnglish() ? m11::i18n::StudyFrameTitle(0, 0, true) : st.vp_titles[0].c_str());
        if (include_static_badge) {
            wchar_t badge[96]{};
            std::swprintf(badge, 96, L"Y=%.0f%% (%d×%d)", st.cut_y0 * 100.0, grid.nx, grid.ny);
            draw_frame_header(g, W, title, badge);
        } else {
            draw_frame_header(g, W, title, (W >= 200) ? L"                " : L"");
        }
    }

    if (grid.empty()) return;

    const bool xy_marg = eff_xy_marginals_2d(st) && (grid.nx > 1) && (grid.ny > 1);
    compute_2d_plot_layout(W, H, st, xy_marg, meta.padL, meta.padT, meta.pW, meta.pH, meta.xprof_rc, meta.yprof_rc);

    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    bool has_nmp = false;
    for (double v : grid.z_um) {
        if (std::isfinite(v)) {
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        } else {
            has_nmp = true;
        }
    }
    if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
    meta.zmin = zmin;
    meta.zmax = zmax;
    meta.raw_span = zmax - zmin;
    meta.flat_span = (meta.raw_span < 1e-9);
    meta.has_nmp_nan = has_nmp;

    meta.disp_zmin = zmin;
    meta.disp_zmax = zmax;
    meta.robust_lut_active = false;
    if (st.runtime_axis_active && st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12) {
        meta.disp_zmin = st.runtime_axis_z_min;
        meta.disp_zmax = st.runtime_axis_z_max;
    } else if (st.auto_robust_lut && !meta.flat_span) {
        if (calc_fast_percentile_bounds(grid.z_um, 1.0, 99.0, meta.disp_zmin, meta.disp_zmax) &&
            meta.disp_zmax > meta.disp_zmin + 1e-12) {
            meta.robust_lut_active = true;
        } else {
            meta.disp_zmin = zmin;
            meta.disp_zmax = zmax;
        }
    }
    meta.disp_span = (std::max)(meta.disp_zmax - meta.disp_zmin, 1e-12);
    m11::lut::BuildLut256(st.colorbar, eff_pal, eff_inv, meta.lut256);

    const int padL = meta.padL, padT = meta.padT, pW = meta.pW, pH = meta.pH;
    Gdiplus::Pen p_box(Gdiplus::Color(255, 30, 30, 30), 1.0f);
    const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, bench ? 8.5f : 8.8f, Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 30, 30, 30));
    meta.len_x = static_cast<double>((std::max)(1, grid.nx - 1)) * (std::max)(grid.dx_um, 1e-9);
    meta.len_y = static_cast<double>((std::max)(1, grid.ny - 1)) * (std::max)(grid.dy_um, 1e-9);

    meta.prof_mean_1d = 0.0;
    if (grid.ny <= 1) {
        int p_cnt = 0;
        for (double v : grid.z_um) {
            if (std::isfinite(v)) { meta.prof_mean_1d += v; ++p_cnt; }
        }
        if (p_cnt > 0) meta.prof_mean_1d /= static_cast<double>(p_cnt);

        const int stripH = (std::clamp)(pH * 24 / 100, 14, 34);
        const int curveH = (std::max)(16, pH - stripH);
        Gdiplus::Bitmap mapBmp((std::max)(1, grid.nx), 1, PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lockR(0, 0, static_cast<INT>(mapBmp.GetWidth()), 1);
        if (mapBmp.LockBits(&lockR, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            uint8_t* row = static_cast<uint8_t*>(bd.Scan0);
            for (int x = 0; x < grid.nx; ++x) {
                const double v = grid.z_um[static_cast<size_t>(x)];
                uint8_t r = 0, gr = 0, b = 0;
                if (!std::isfinite(v)) { r = 255; gr = 249; b = 166; }
                else m11::lut::SampleLut256(meta.lut256, meta.flat_span ? 0.5 : (std::clamp)((v - meta.disp_zmin) / meta.disp_span, 0.0, 1.0), r, gr, b);
                row[x * 4 + 0] = b; row[x * 4 + 1] = gr; row[x * 4 + 2] = r; row[x * 4 + 3] = 255;
            }
            mapBmp.UnlockBits(&bd);
        }
        Gdiplus::SolidBrush br_pbg(Gdiplus::Color(255, 248, 251, 254));
        g.FillRectangle(&br_pbg, padL, padT, pW, curveH);
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        g.DrawImage(&mapBmp, padL, padT + curveH, pW, stripH);

        Gdiplus::Pen p_sep(Gdiplus::Color(160, 120, 140, 158), 1.0f);
        g.DrawLine(&p_sep, padL, padT + curveH, padL + pW, padT + curveH);

        const bool use_custom_1d = (st.runtime_axis_active && st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12);
        const double y_lo = use_custom_1d ? meta.disp_zmin : (meta.flat_span ? -1.0 : (zmin - meta.prof_mean_1d - 0.06 * meta.raw_span));
        const double y_hi = use_custom_1d ? meta.disp_zmax : (meta.flat_span ? 1.0 : (zmax - meta.prof_mean_1d + 0.06 * meta.raw_span));
        const double y_sp = (std::max)(y_hi - y_lo, 1e-9);
        Gdiplus::Pen p_prof(Gdiplus::Color(255, 14, 102, 188), 1.5f);
        Gdiplus::GraphicsState cs = g.Save();
        g.SetClip(Gdiplus::Rect(padL, padT, pW, curveH));
        std::vector<Gdiplus::PointF> seg;
        const size_t step = (std::max<size_t>)(1, static_cast<size_t>(grid.nx) / 600);
        for (int x = 0; x < grid.nx; x += static_cast<int>(step)) {
            const double v = grid.z_um[static_cast<size_t>(x)];
            if (std::isfinite(v)) {
                const double dv = use_custom_1d ? v : (v - meta.prof_mean_1d);
                const Gdiplus::REAL px = static_cast<Gdiplus::REAL>(padL + (static_cast<double>(x) / (std::max)(1, grid.nx - 1)) * pW);
                const Gdiplus::REAL py = static_cast<Gdiplus::REAL>(padT + (1.0 - (dv - y_lo) / y_sp) * curveH);
                seg.push_back(Gdiplus::PointF(px, py));
            } else {
                if (seg.size() >= 2) g.DrawLines(&p_prof, seg.data(), static_cast<INT>(seg.size()));
                seg.clear();
            }
        }
        if (seg.size() >= 2) g.DrawLines(&p_prof, seg.data(), static_cast<INT>(seg.size()));
        g.Restore(cs);

        g.DrawRectangle(&p_box, padL, padT, pW, pH);
        draw_left_axis_text(g, f_ax, br_ink, L"\x00B5m", padL, static_cast<Gdiplus::REAL>(padT - 19));
        draw_left_axis_text(g, f_ax, br_ink, fmt_axis(y_hi).c_str(), padL, static_cast<Gdiplus::REAL>(padT + 1));
        draw_left_axis_text(g, f_ax, br_ink, fmt_axis(y_lo).c_str(), padL, static_cast<Gdiplus::REAL>(padT + curveH - 14));
        const double x_sc_1d = xy_disp_scale(meta.len_x);
        wchar_t sx_txt[64]{};
        std::swprintf(sx_txt, 64, L"0 .. %ls %ls (%d pts)", fmt_axis(meta.len_x * x_sc_1d).c_str(), xy_disp_unit(meta.len_x), grid.nx);
        g.DrawString(sx_txt, -1, &f_ax, Gdiplus::PointF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT + pH + 7)), &br_ink);
    } else {
        uint8_t lut_rgb[1024][3]{};
        for (int li = 0; li < 1024; ++li) {
            const double t_lut = meta.flat_span ? 0.5 : (static_cast<double>(li) / 1023.0);
            m11::lut::SampleLut256(meta.lut256, t_lut, lut_rgb[li][0], lut_rgb[li][1], lut_rgb[li][2]);
        }
        const int bmp_nx = (grid.nx <= 512 && grid.ny <= 512) ? grid.nx : (std::min)(grid.nx, (std::max)(512, pW));
        const int bmp_ny = (grid.nx <= 512 && grid.ny <= 512) ? grid.ny : (std::min)(grid.ny, (std::max)(512, pH));
        const double inv_disp_span = 1023.0 / meta.disp_span;
        Gdiplus::Bitmap mapBmp(bmp_nx, bmp_ny, PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lockR(0, 0, bmp_nx, bmp_ny);
        if (mapBmp.LockBits(&lockR, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            for (int y = 0; y < bmp_ny; ++y) {
                const int gy = (bmp_ny == grid.ny) ? y : ((bmp_ny > 1) ? static_cast<int>(static_cast<long long>(y) * (grid.ny - 1) / (bmp_ny - 1)) : 0);
                const double* z_row = grid.z_um.data() + static_cast<size_t>(gy) * grid.nx;
                uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                for (int x = 0; x < bmp_nx; ++x) {
                    const int gx = (bmp_nx == grid.nx) ? x : ((bmp_nx > 1) ? static_cast<int>(static_cast<long long>(x) * (grid.nx - 1) / (bmp_nx - 1)) : 0);
                    const double v = z_row[gx];
                    uint8_t r, gr, b;
                    if (!std::isfinite(v)) {
                        r = 255; gr = 249; b = 166;
                    } else if (meta.flat_span) {
                        r = lut_rgb[512][0]; gr = lut_rgb[512][1]; b = lut_rgb[512][2];
                    } else {
                        int idx = static_cast<int>((v - meta.disp_zmin) * inv_disp_span + 0.5);
                        if (idx < 0) idx = 0;
                        else if (idx > 1023) idx = 1023;
                        r = lut_rgb[idx][0]; gr = lut_rgb[idx][1]; b = lut_rgb[idx][2];
                    }
                    row[x * 4 + 0] = b; row[x * 4 + 1] = gr; row[x * 4 + 2] = r; row[x * 4 + 3] = 255;
                }
            }
            mapBmp.UnlockBits(&bd);
        }
        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.DrawImage(&mapBmp, padL, padT, pW, pH);
        if (eff_contours_2d(st) && !meta.flat_span) {
            const bool custom_z_on_2d = (st.runtime_axis_active && st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12);
            const double lbl_base_2d = custom_z_on_2d ? meta.disp_zmin : (meta.robust_lut_active ? meta.disp_zmin : 0.0);
            const double cb_z_origin = meta.disp_zmin - lbl_base_2d;
            render_2d_contours_overlay(g, padL, padT, pW, pH, grid, meta.disp_zmin, meta.disp_zmax, cb_z_origin, z_disp_scale(st));
        }
        g.DrawRectangle(&p_box, padL, padT, pW, pH);

        const double x_sc = xy_disp_scale(meta.len_x);
        const double y_sc = xy_disp_scale(meta.len_y);
        const wchar_t* xu = xy_disp_unit(meta.len_x);
        const wchar_t* yu = xy_disp_unit(meta.len_y);
        const double disp_lx = meta.len_x * x_sc;
        const double disp_ly = meta.len_y * y_sc;

        if (bench) {
            const int ntk = st.runtime_axis_active ? (std::clamp)(st.runtime_axis_xy_ticks, 2, 12) : 0;
            const double xstep = (ntk >= 2) ? (disp_lx / static_cast<double>(ntk)) : (std::max)(1e-9, nice_tick_125(disp_lx, 4));
            const double ystep = (ntk >= 2) ? (disp_ly / static_cast<double>(ntk)) : (std::max)(1e-9, nice_tick_125(disp_ly, 4));
            Gdiplus::StringFormat sf_c, sf_u;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
            sf_u.SetAlignment(Gdiplus::StringAlignmentNear);
            sf_u.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

            const int x_bot_y = (meta.xprof_rc.bottom > padT) ? meta.xprof_rc.bottom : (padT + pH);
            const int x_max_k = (std::min)(64, static_cast<int>(std::floor(disp_lx / xstep + 1e-6)));
            Gdiplus::REAL last_x_right = -1e6f;
            Gdiplus::REAL unit_x_pos = static_cast<Gdiplus::REAL>(padL + pW + 3);
            for (int k = 0; k <= x_max_k; ++k) {
                const double xv = static_cast<double>(k) * xstep;
                const int tx = padL + static_cast<int>(std::lround((xv / (std::max)(disp_lx, 1e-9)) * pW));
                g.DrawLine(&p_box, tx, padT, tx, padT - 4);
                g.DrawLine(&p_box, tx, padT + pH, tx, padT + pH + 4);
                const std::wstring nb = m11::lut::detail::fmt_tick_lut(xv, xstep);
                const Gdiplus::REAL est_w = (std::max)(14.0f, static_cast<Gdiplus::REAL>(nb.size()) * 6.4f + 4.0f);
                const Gdiplus::REAL lx0 = static_cast<Gdiplus::REAL>(tx) - est_w * 0.5f;
                const Gdiplus::REAL lx1 = static_cast<Gdiplus::REAL>(tx) + est_w * 0.5f;
                if (lx0 >= last_x_right + 4.0f && lx1 <= static_cast<Gdiplus::REAL>(padL + pW + 12)) {
                    g.DrawString(nb.c_str(), -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx - 24), static_cast<Gdiplus::REAL>(x_bot_y + 4), 48.0f, 20.0f), &sf_c, &br_ink);
                    last_x_right = lx1;
                    unit_x_pos = (std::max)(unit_x_pos, lx1 + 3.0f);
                }
                const double xv_half = (static_cast<double>(k) + 0.5) * xstep;
                if (xv_half <= disp_lx + 1e-6) {
                    const int mtx = padL + static_cast<int>(std::lround((xv_half / (std::max)(disp_lx, 1e-9)) * pW));
                    g.DrawLine(&p_box, mtx, padT, mtx, padT - 2);
                    g.DrawLine(&p_box, mtx, padT + pH, mtx, padT + pH + 2);
                }
            }
            const int est_cbX = (meta.yprof_rc.right > padL + pW) ? (meta.yprof_rc.right + (bench ? 19 : 20)) : (bench ? (padL + pW + 19) : (padL + pW + 20));
            if (meta.has_nmp_nan && unit_x_pos + 22.0f > static_cast<Gdiplus::REAL>(est_cbX - 2)) {
                g.DrawString(xu, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>((std::max)(padL, padL + pW - 22)), static_cast<Gdiplus::REAL>(x_bot_y + 18), 32.0f, 20.0f), &sf_u, &br_ink);
            } else {
                g.DrawString(xu, -1, &f_ax, Gdiplus::RectF(unit_x_pos, static_cast<Gdiplus::REAL>(x_bot_y + 4), 32.0f, 20.0f), &sf_u, &br_ink);
            }

            const int y_max_k = (std::min)(64, static_cast<int>(std::floor(disp_ly / ystep + 1e-6)));
            Gdiplus::REAL last_y_ty = 1e6f;
            for (int k = 0; k <= y_max_k; ++k) {
                const double yv = static_cast<double>(k) * ystep;
                const int ty = padT + pH - static_cast<int>(std::lround((yv / (std::max)(disp_ly, 1e-9)) * pH));
                g.DrawLine(&p_box, padL - 4, ty, padL, ty);
                g.DrawLine(&p_box, padL + pW, ty, padL + pW + 4, ty);
                if (last_y_ty > 1e5f || std::abs(static_cast<Gdiplus::REAL>(ty) - last_y_ty) >= 15.0f) {
                    draw_left_axis_text(g, f_ax, br_ink, m11::lut::detail::fmt_tick_lut(yv, ystep).c_str(), padL, static_cast<Gdiplus::REAL>(ty - 10), 20.0f);
                    last_y_ty = static_cast<Gdiplus::REAL>(ty);
                }
                const double yv_half = (static_cast<double>(k) + 0.5) * ystep;
                if (yv_half <= disp_ly + 1e-6) {
                    const int mty = padT + pH - static_cast<int>(std::lround((yv_half / (std::max)(disp_ly, 1e-9)) * pH));
                    g.DrawLine(&p_box, padL - 2, mty, padL, mty);
                    g.DrawLine(&p_box, padL + pW, mty, padL + pW + 2, mty);
                }
            }
            draw_left_axis_text(g, f_ax, br_ink, yu, padL, static_cast<Gdiplus::REAL>(padT - 24), 20.0f);
        } else {
            const int ntk = st.runtime_axis_active ? (std::clamp)(st.runtime_axis_xy_ticks, 2, 12) * 2 : 10;
            const int x_bot_y = (meta.xprof_rc.bottom > padT) ? meta.xprof_rc.bottom : (padT + pH);
            for (int t = 0; t <= ntk; ++t) {
                int tx = padL + t * pW / ntk;
                int ty = padT + t * pH / ntk;
                int len = (t % 2 == 0) ? 5 : 3;
                g.DrawLine(&p_box, tx, padT, tx, padT - len);
                g.DrawLine(&p_box, tx, padT + pH, tx, padT + pH + len);
                g.DrawLine(&p_box, padL - len, ty, padL, ty);
                g.DrawLine(&p_box, padL + pW, ty, padL + pW + len, ty);
            }
            draw_left_axis_text(g, f_ax, br_ink, yu, padL, static_cast<Gdiplus::REAL>(padT - 23), 20.0f);
            draw_left_axis_text(g, f_ax, br_ink, fmt_axis(disp_ly).c_str(), padL, static_cast<Gdiplus::REAL>(padT - 1), 20.0f);
            draw_left_axis_text(g, f_ax, br_ink, L"0", padL, static_cast<Gdiplus::REAL>(padT + pH - 16), 20.0f);
            wchar_t sx_txt[64]{};
            std::swprintf(sx_txt, 64, L"0 .. %ls %ls", fmt_axis(disp_lx).c_str(), xu);
            Gdiplus::StringFormat sf_nb;
            sf_nb.SetAlignment(Gdiplus::StringAlignmentNear);
            sf_nb.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
            g.DrawString(sx_txt, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(x_bot_y + 6), static_cast<Gdiplus::REAL>((std::max)(40, pW)), 20.0f), &sf_nb, &br_ink);
        }
    }

    meta.cbX = (meta.yprof_rc.right > padL + pW) ? (meta.yprof_rc.right + (bench ? 19 : 20)) : (bench ? (padL + pW + 19) : (padL + pW + 20));
    meta.cbW = bench ? 12 : 13;
    const bool custom_z_on = (st.runtime_axis_active && st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12);
    const double label_offset_base_um = custom_z_on
        ? meta.disp_zmin
        : ((grid.ny <= 1) ? (meta.disp_zmin - meta.prof_mean_1d) : (meta.robust_lut_active ? meta.disp_zmin : 0.0));
    const double z_sc = z_disp_scale(st);
    const double* cb_z_ptr = grid.z_um.data();
    size_t cb_z_cnt = grid.z_um.size();
    std::vector<double> nm_hist_buf;
    if (st.display_z_in_nm && st.colorbar_hist && cb_z_ptr != nullptr && cb_z_cnt >= 4u) {
        const size_t stride = (cb_z_cnt > 65536u) ? (cb_z_cnt / 65536u) : 1u;
        nm_hist_buf.reserve((std::min)(cb_z_cnt, size_t(65537)));
        for (size_t i = 0; i < cb_z_cnt; i += stride) {
            const double v = cb_z_ptr[i];
            nm_hist_buf.push_back(std::isfinite(v) ? (v * 1000.0) : v);
        }
        cb_z_ptr = nm_hist_buf.data();
        cb_z_cnt = nm_hist_buf.size();
    }
    m11::lut::DrawInteractiveColorbar(
        g,
        static_cast<float>(meta.cbX),
        static_cast<float>(padT),
        static_cast<float>(meta.cbW),
        static_cast<float>(pH),
        static_cast<float>(W - 4),
        meta.disp_zmin * z_sc,
        meta.flat_span ? 0.0 : (meta.disp_span * z_sc),
        label_offset_base_um * z_sc,
        eff_pal,
        eff_inv,
        meta.robust_lut_active,
        st.colorbar,
        meta.lut256,
        cb_z_ptr,
        cb_z_cnt,
        st.colorbar_hist,
        -1,
        false,
        meta.has_nmp_nan
    );
    if (st.display_z_in_nm) {
        const float right_span_w = (std::max)(24.0f, static_cast<float>(W - 4) - static_cast<float>(meta.cbX + meta.cbW) - 2.0f);
        const Gdiplus::RectF unit_rc(static_cast<float>(meta.cbX + meta.cbW) + 3.0f, static_cast<float>(padT) - 22.0f, (std::min)(right_span_w + 1.0f, 34.0f), 17.5f);
        g.FillRectangle(&bg, unit_rc);
        const Gdiplus::Font& f_cb_lbl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, 8.0f, Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_cb_ink(Gdiplus::Color(255, 22, 26, 32));
        Gdiplus::StringFormat sf_cb_l;
        sf_cb_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_cb_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(L"nm", -1, &f_cb_lbl,
                     Gdiplus::RectF(static_cast<float>(meta.cbX + meta.cbW) + 4.0f, static_cast<float>(padT) - 21.0f, right_span_w, 16.0f),
                     &sf_cb_l, &br_cb_ink);
    }
}

} // namespace detail

inline void render_vp_2d(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    RECT* out_local_plot_rc = nullptr,
    RECT* out_local_cb_rc = nullptr
) {
    if (out_local_plot_rc) *out_local_plot_rc = RECT{0, 0, 0, 0};
    if (out_local_cb_rc) *out_local_cb_rc = RECT{0, 0, 0, 0};

    const bool exp = detail::is_exporting(st);
    const int eff_pal = detail::eff_palette_idx(st);
    const bool eff_inv = detail::eff_pal_invert(st);
    const bool bench = (st.layout_mode == 3);
    const int sel_cmp_hdr = (selected_override != -2) ? selected_override : st.selected_vp;
    const bool badge_visible = (!exp) && (!bench || sel_cmp_hdr == 0);
    const bool contours_on = detail::eff_contours_2d(st);
    const bool xy_marg = detail::eff_xy_marginals_2d(st) && (grid.nx > 1) && (grid.ny > 1);

    detail::Base2DMeta meta{};
    if (!exp && !grid.empty() && W > 8 && H > 8) {
        const double tgt_scale = (std::clamp)(detail::g_active_target_scale, 1.0, 4.0);
        const int physW = (std::max)(W, static_cast<int>(std::lround(static_cast<double>(W) * tgt_scale)));
        const int physH = (std::max)(H, static_cast<int>(std::lround(static_cast<double>(H) * tgt_scale)));
        uint64_t bk = 14695981039346656037ULL;
        bk = detail::hash_u64(bk, static_cast<uint64_t>(W));
        bk = detail::hash_u64(bk, static_cast<uint64_t>(H));
        bk = detail::hash_u64(bk, static_cast<uint64_t>(physW));
        bk = detail::hash_u64(bk, static_cast<uint64_t>(physH));
        bk = detail::hash_u64(bk, bench ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, (bench && st.cursor_active) ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, st.frame_fill ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, st.frame_title ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, badge_visible ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, detail::g_reserve_quick_max_in_header ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, m11::i18n::IsEnglish() ? 1ULL : 0ULL);
        if (title_override && title_override[0]) {
            bk = detail::hash_wstring(bk, std::wstring(title_override));
        } else if (!bench) {
            bk = detail::hash_wstring(bk, st.vp_titles[0]);
        } else {
            bk = detail::hash_u64(bk, static_cast<uint64_t>(st.applied_ops_snapshot.size()));
            if (!st.applied_ops_snapshot.empty()) {
                bk = detail::hash_wstring(bk, st.applied_ops_snapshot.back().label);
            }
        }
        bk = detail::hash_u64(bk, detail::compute_grid_base_hash(grid, st.grid_revision));
        bk = detail::hash_u64(bk, static_cast<uint64_t>(eff_pal));
        bk = detail::hash_u64(bk, eff_inv ? 1ULL : 0ULL);
        bk = detail::hash_colorbar_state(bk, st.colorbar);
        bk = detail::hash_u64(bk, st.colorbar_hist ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, st.auto_robust_lut ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, st.display_z_in_nm ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, xy_marg ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, contours_on ? 1ULL : 0ULL);
        bk = detail::hash_u64(bk, st.runtime_axis_active ? 1ULL : 0ULL);
        if (st.runtime_axis_active) {
            bk = detail::hash_double(bk, st.runtime_axis_z_min);
            bk = detail::hash_double(bk, st.runtime_axis_z_max);
            bk = detail::hash_u64(bk, static_cast<uint64_t>(st.runtime_axis_xy_ticks));
        }

        if (!detail::Base2DCache::instance().copy_and_draw_if_hit(bk, W, H, physW, physH, g, meta)) {
            detail::CachedDibSurface surf;
            if (surf.create(physW, physH)) {
                {
                    Gdiplus::Graphics bg_g(surf.hdc);
                    bg_g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                    bg_g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
                    if (physW != W || physH != H) {
                        bg_g.ScaleTransform(
                            static_cast<Gdiplus::REAL>(physW) / static_cast<Gdiplus::REAL>(W),
                            static_cast<Gdiplus::REAL>(physH) / static_cast<Gdiplus::REAL>(H)
                        );
                    }
                    detail::ScopedActiveTargetHdc bg_tgt(surf.hdc, false, tgt_scale);
                    detail::render_vp_2d_base_layer(bg_g, W, H, st, grid, false, eff_pal, eff_inv, bench, badge_visible, title_override, false, meta);
                }
                surf.blit_to(g, 0, 0, W, H, 0, 0, true);
                detail::Base2DCache::instance().store(bk, physW, physH, meta, std::move(surf));
            } else {
                detail::render_vp_2d_base_layer(g, W, H, st, grid, false, eff_pal, eff_inv, bench, badge_visible, title_override, false, meta);
                detail::g_active_target_gdiplus_dirty = true;
            }
        }

        if (!bench && st.frame_title && W >= 200) {
            wchar_t badge[96]{};
            std::swprintf(badge, 96, L"Y=%.0f%% (%d×%d)", st.cut_y0 * 100.0, grid.nx, grid.ny);
            const Gdiplus::Font& f_badge = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, 7.8f, Gdiplus::FontStyleRegular);
            Gdiplus::SolidBrush bbr(Gdiplus::Color(255, 18, 92, 130));
            Gdiplus::StringFormat sf_b;
            sf_b.SetAlignment(Gdiplus::StringAlignmentFar);
            sf_b.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_b.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_b.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            const Gdiplus::REAL qm_left = static_cast<Gdiplus::REAL>(W) - ((detail::g_reserve_quick_max_in_header && W >= 110) ? 40.0f : 16.0f);
            const Gdiplus::REAL badge_w = (std::min)(130.0f, (std::max)(24.0f, qm_left - 120.0f));
            g.DrawString(badge, -1, &f_badge, Gdiplus::RectF(qm_left - badge_w, 23.0f, badge_w, 21.0f), &sf_b, &bbr);
            detail::g_active_target_gdiplus_dirty = true;
        }
    } else {
        detail::render_vp_2d_base_layer(g, W, H, st, grid, exp, eff_pal, eff_inv, bench, badge_visible, title_override, true, meta);
        detail::g_active_target_gdiplus_dirty = true;
    }

    if (!grid.empty()) {
        const int padL = meta.padL, padT = meta.padT, pW = meta.pW, pH = meta.pH;
        const RECT xprof_rc = meta.xprof_rc, yprof_rc = meta.yprof_rc;
        const int cbX = meta.cbX, cbW = meta.cbW;
        const double zmin = meta.zmin;
        const double disp_zmin = meta.disp_zmin, disp_span = meta.disp_span;
        const bool flat_span = meta.flat_span, robust_lut_active = meta.robust_lut_active;
        const double prof_mean_1d = meta.prof_mean_1d, len_x = meta.len_x;
        const auto& lut256 = meta.lut256;
        Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 30, 30, 30));

        if (out_local_plot_rc) {
            *out_local_plot_rc = RECT{padL, padT, padL + pW, padT + pH};
        }
        if (out_local_cb_rc) {
            *out_local_cb_rc = exp ? RECT{0, 0, 0, 0} : RECT{cbX, padT, cbX + cbW, padT + pH};
        }

        if (xprof_rc.right > xprof_rc.left && yprof_rc.bottom > yprof_rc.top) {
            detail::render_2d_xy_marginals(
                g, xprof_rc, yprof_rc, padL, padT, pW, pH, grid,
                st.cursor_norm_x, st.cursor_norm_y, bench, st.display_z_in_nm
            );
        }

        // Repaint colorbar strip ONLY while actively hovering colorbar handle or colorbar zone (Base2DCache holds handleless state).
        if (!exp && (st.hovered_cb_handle >= 0 || st.hovered_cb_zone) && cbW > 0 && pH >= 24) {
            const int repX = (std::max)(0, cbX - 9);
            const int repY = (std::max)(0, padT - 23);
            const int repW = (std::max)(8, W - repX);
            const int repH = (std::min)(H - repY, pH + 56);
            Gdiplus::GraphicsState cb_cs = g.Save();
            g.SetClip(Gdiplus::Rect(repX, repY, repW, repH));
            g.FillRectangle(&bg, repX, repY, repW, repH);
            const bool custom_z_on = (st.runtime_axis_active && st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12);
            const double label_offset_base_um = custom_z_on
                ? disp_zmin
                : ((grid.ny <= 1) ? (disp_zmin - prof_mean_1d) : (robust_lut_active ? disp_zmin : 0.0));
            const double z_sc = detail::z_disp_scale(st);
            const double* cb_z_ptr = grid.z_um.data();
            size_t cb_z_cnt = grid.z_um.size();
            std::vector<double> nm_hist_buf;
            if (st.display_z_in_nm && st.colorbar_hist && cb_z_ptr != nullptr && cb_z_cnt >= 4u) {
                const size_t stride = (cb_z_cnt > 65536u) ? (cb_z_cnt / 65536u) : 1u;
                nm_hist_buf.reserve((std::min)(cb_z_cnt, size_t(65537)));
                for (size_t i = 0; i < cb_z_cnt; i += stride) {
                    const double v = cb_z_ptr[i];
                    nm_hist_buf.push_back(std::isfinite(v) ? (v * 1000.0) : v);
                }
                cb_z_ptr = nm_hist_buf.data();
                cb_z_cnt = nm_hist_buf.size();
            }
            m11::lut::DrawInteractiveColorbar(
                g,
                static_cast<float>(cbX),
                static_cast<float>(padT),
                static_cast<float>(cbW),
                static_cast<float>(pH),
                static_cast<float>(W - 4),
                disp_zmin * z_sc,
                flat_span ? 0.0 : (disp_span * z_sc),
                label_offset_base_um * z_sc,
                eff_pal,
                eff_inv,
                robust_lut_active,
                st.colorbar,
                lut256,
                cb_z_ptr,
                cb_z_cnt,
                st.colorbar_hist,
                st.hovered_cb_handle,
                true,
                meta.has_nmp_nan
            );
            if (st.display_z_in_nm) {
                const float right_span_w = (std::max)(24.0f, static_cast<float>(W - 4) - static_cast<float>(cbX + cbW) - 2.0f);
                const Gdiplus::RectF unit_rc(static_cast<float>(cbX + cbW) + 3.0f, static_cast<float>(padT) - 22.0f, (std::min)(right_span_w + 1.0f, 34.0f), 17.5f);
                g.FillRectangle(&bg, unit_rc);
                const Gdiplus::Font& f_cb_lbl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, 8.0f, Gdiplus::FontStyleRegular);
                Gdiplus::SolidBrush br_cb_ink(Gdiplus::Color(255, 22, 26, 32));
                Gdiplus::StringFormat sf_cb_l;
                sf_cb_l.SetAlignment(Gdiplus::StringAlignmentNear);
                sf_cb_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                g.DrawString(L"nm", -1, &f_cb_lbl,
                             Gdiplus::RectF(static_cast<float>(cbX + cbW) + 4.0f, static_cast<float>(padT) - 21.0f, right_span_w, 16.0f),
                             &sf_cb_l, &br_cb_ink);
            }
            g.Restore(cb_cs);
        }

        // Interactive Cutline + Multi-Cutlines + Rubber-band Drag
        if (st.cursor_active && grid.ny > 1) {
            if (bench) {
                const Gdiplus::REAL x0 = static_cast<Gdiplus::REAL>(padL + st.cut_x0 * pW);
                const Gdiplus::REAL y0 = static_cast<Gdiplus::REAL>(padT + (1.0 - st.cut_y0) * pH);
                const Gdiplus::REAL x1 = static_cast<Gdiplus::REAL>(padL + st.cut_x1 * pW);
                const Gdiplus::REAL y1 = static_cast<Gdiplus::REAL>(padT + (1.0 - st.cut_y1) * pH);
                Gdiplus::Pen p_cut(Gdiplus::Color(255, 16, 20, 26), 1.6f);
                Gdiplus::AdjustableArrowCap acap(4.5f, 3.8f, TRUE);
                p_cut.SetCustomEndCap(&acap);
                g.DrawLine(&p_cut, x0, y0, x1, y1);

                if (!exp) {
                    Gdiplus::SolidBrush br_w(Gdiplus::Color(255, 255, 255, 255));
                    Gdiplus::SolidBrush br_g(Gdiplus::Color(255, 42, 204, 64));
                    Gdiplus::Pen p_circ(Gdiplus::Color(255, 18, 22, 28), 1.2f);
                    g.FillEllipse(&br_w, x0 - 3.8f, y0 - 3.8f, 7.6f, 7.6f);
                    g.DrawEllipse(&p_circ, x0 - 3.8f, y0 - 3.8f, 7.6f, 7.6f);
                    g.FillEllipse(&br_g, x1 - 3.8f, y1 - 3.8f, 7.6f, 7.6f);
                    g.DrawEllipse(&p_circ, x1 - 3.8f, y1 - 3.8f, 7.6f, 7.6f);
                }

                // Black dashed crosshair at (cursor_norm_x, cursor_norm_y)
                const Gdiplus::REAL chx = static_cast<Gdiplus::REAL>(padL + (std::clamp)(st.cursor_norm_x, 0.0, 1.0) * pW);
                const Gdiplus::REAL chy = static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)(st.cursor_norm_y, 0.0, 1.0)) * pH);
                Gdiplus::Pen p_xh(Gdiplus::Color(235, 16, 20, 26), 1.2f);
                p_xh.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawLine(&p_xh, static_cast<Gdiplus::REAL>(padL), chy, static_cast<Gdiplus::REAL>(padL + pW), chy);
                g.DrawLine(&p_xh, chx, static_cast<Gdiplus::REAL>(padT), chx, static_cast<Gdiplus::REAL>(padT + pH));
            } else {
                Gdiplus::REAL x0 = static_cast<Gdiplus::REAL>(padL + st.cut_x0 * pW);
                Gdiplus::REAL y0 = static_cast<Gdiplus::REAL>(padT + st.cut_y0 * pH);
                Gdiplus::REAL x1 = static_cast<Gdiplus::REAL>(padL + st.cut_x1 * pW);
                Gdiplus::REAL y1 = static_cast<Gdiplus::REAL>(padT + st.cut_y1 * pH);
                Gdiplus::Pen p_cut(Gdiplus::Color(240, 255, 255, 255), 2.0f);
                p_cut.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawLine(&p_cut, x0, y0, x1, y1);
                if (!exp) {
                    Gdiplus::SolidBrush br_dot(Gdiplus::Color(255, 242, 169, 0));
                    g.FillEllipse(&br_dot, x0 - 4.0f, y0 - 4.0f, 8.0f, 8.0f);
                    g.FillEllipse(&br_dot, x1 - 4.0f, y1 - 4.0f, 8.0f, 8.0f);
                }
            }
        }
        if (xy_marg && grid.ny > 1 && !(bench && st.cursor_active)) {
            const Gdiplus::REAL chx = static_cast<Gdiplus::REAL>(padL + (std::clamp)(st.cursor_norm_x, 0.0, 1.0) * pW);
            const Gdiplus::REAL chy = static_cast<Gdiplus::REAL>(padT + (bench ? (1.0 - (std::clamp)(st.cursor_norm_y, 0.0, 1.0)) : (std::clamp)(st.cursor_norm_y, 0.0, 1.0)) * pH);
            Gdiplus::Pen p_xh_halo(Gdiplus::Color(190, 255, 255, 255), 2.4f);
            Gdiplus::Pen p_xh(Gdiplus::Color(235, 2, 132, 199), 1.2f);
            p_xh.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_xh_halo, static_cast<Gdiplus::REAL>(padL), chy, static_cast<Gdiplus::REAL>(padL + pW), chy);
            g.DrawLine(&p_xh_halo, chx, static_cast<Gdiplus::REAL>(padT), chx, static_cast<Gdiplus::REAL>(padT + pH));
            g.DrawLine(&p_xh, static_cast<Gdiplus::REAL>(padL), chy, static_cast<Gdiplus::REAL>(padL + pW), chy);
            g.DrawLine(&p_xh, chx, static_cast<Gdiplus::REAL>(padT), chx, static_cast<Gdiplus::REAL>(padT + pH));
        }

        // Multi-Cutlines (extra_cutlines) + Rubber-band Free Cutline Drag
        if (grid.ny > 1 && !st.extra_cutlines.empty()) {
            static const COLORREF kCutCols[5] = {
                RGB(245, 158, 11), RGB(16, 185, 129), RGB(236, 72, 153), RGB(139, 92, 246), RGB(56, 189, 248)
            };
            const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.2f), Gdiplus::FontStyleBold);
            for (size_t ci = 0; ci < st.extra_cutlines.size(); ++ci) {
                const auto& ec = st.extra_cutlines[ci];
                const Gdiplus::REAL ex0 = static_cast<Gdiplus::REAL>(padL + (std::clamp)(ec[0], 0.0, 1.0) * pW);
                const Gdiplus::REAL ey0 = static_cast<Gdiplus::REAL>(padT + (bench ? (1.0 - (std::clamp)(ec[1], 0.0, 1.0)) : (std::clamp)(ec[1], 0.0, 1.0)) * pH);
                const Gdiplus::REAL ex1 = static_cast<Gdiplus::REAL>(padL + (std::clamp)(ec[2], 0.0, 1.0) * pW);
                const Gdiplus::REAL ey1 = static_cast<Gdiplus::REAL>(padT + (bench ? (1.0 - (std::clamp)(ec[3], 0.0, 1.0)) : (std::clamp)(ec[3], 0.0, 1.0)) * pH);
                const COLORREF col = kCutCols[ci % 5];
                Gdiplus::Pen p_ec_bg(Gdiplus::Color(180, 15, 23, 42), 2.8f);
                Gdiplus::Pen p_ec(gdi_col(col, 240), 1.6f);
                g.DrawLine(&p_ec_bg, ex0, ey0, ex1, ey1);
                g.DrawLine(&p_ec, ex0, ey0, ex1, ey1);
                wchar_t tag[16]{};
                std::swprintf(tag, 16, L"L%zu", ci + 2);
                Gdiplus::SolidBrush b_ec(gdi_col(col, 255));
                g.DrawString(tag, -1, &f_tag, Gdiplus::PointF(ex0 + 2.0f, ey0 - 10.0f), &b_ec);
            }
        }
        if (!exp && st.free_cutline_dragging && grid.ny > 1) {
            const Gdiplus::REAL rx0 = static_cast<Gdiplus::REAL>(padL + (std::clamp)(st.free_drag_x0, 0.0, 1.0) * pW);
            const Gdiplus::REAL ry0 = static_cast<Gdiplus::REAL>(padT + (bench ? (1.0 - (std::clamp)(st.free_drag_y0, 0.0, 1.0)) : (std::clamp)(st.free_drag_y0, 0.0, 1.0)) * pH);
            const Gdiplus::REAL rx1 = static_cast<Gdiplus::REAL>(padL + (std::clamp)(st.free_drag_x1, 0.0, 1.0) * pW);
            const Gdiplus::REAL ry1 = static_cast<Gdiplus::REAL>(padT + (bench ? (1.0 - (std::clamp)(st.free_drag_y1, 0.0, 1.0)) : (std::clamp)(st.free_drag_y1, 0.0, 1.0)) * pH);
            Gdiplus::Pen p_rb(Gdiplus::Color(245, 250, 204, 21), 2.0f);
            p_rb.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_rb, rx0, ry0, rx1, ry1);
            Gdiplus::Pen p_xh(Gdiplus::Color(240, 255, 255, 255), 1.2f);
            g.DrawLine(&p_xh, rx1 - 6.0f, ry1, rx1 + 6.0f, ry1);
            g.DrawLine(&p_xh, rx1, ry1 - 6.0f, rx1, ry1 + 6.0f);
        }

        // Interactive 2D Point-to-Point Line Caliper (caliper_mode == 1, UI-only !exp)
        if (st.caliper_mode == 1 && !exp && grid.nx > 1) {
            const Gdiplus::REAL cx0 = static_cast<Gdiplus::REAL>(padL + (std::clamp)(st.cal2d_x0, 0.0, 1.0) * pW);
            const Gdiplus::REAL cy0 = static_cast<Gdiplus::REAL>(padT + (bench ? (1.0 - (std::clamp)(st.cal2d_y0, 0.0, 1.0)) : (std::clamp)(st.cal2d_y0, 0.0, 1.0)) * pH);
            const Gdiplus::REAL cx1 = static_cast<Gdiplus::REAL>(padL + (std::clamp)(st.cal2d_x1, 0.0, 1.0) * pW);
            const Gdiplus::REAL cy1 = static_cast<Gdiplus::REAL>(padT + (bench ? (1.0 - (std::clamp)(st.cal2d_y1, 0.0, 1.0)) : (std::clamp)(st.cal2d_y1, 0.0, 1.0)) * pH);

            Gdiplus::GraphicsState cal_clip = g.Save();
            g.IntersectClip(Gdiplus::Rect(padL, padT, (std::max)(8, pW), (std::max)(8, pH)));
            const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

            Gdiplus::Pen p_cal_bg(Gdiplus::Color(225, 255, 255, 255), 3.0f);
            p_cal_bg.SetDashStyle(Gdiplus::DashStyleDash);
            Gdiplus::Pen p_cal(Gdiplus::Color(255, 0, 200, 238), 1.8f);
            p_cal.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_cal_bg, cx0, cy0, cx1, cy1);
            g.DrawLine(&p_cal, cx0, cy0, cx1, cy1);

            auto draw_crosshair_pt = [&](Gdiplus::REAL px, Gdiplus::REAL py, const wchar_t* tag) {
                Gdiplus::Pen p_ch_bg(Gdiplus::Color(235, 255, 255, 255), 2.8f);
                Gdiplus::Pen p_ch(Gdiplus::Color(255, 0, 212, 255), 1.5f);
                g.DrawLine(&p_ch_bg, px - 6.5f, py, px + 6.5f, py);
                g.DrawLine(&p_ch_bg, px, py - 6.5f, px, py + 6.5f);
                g.DrawLine(&p_ch, px - 6.0f, py, px + 6.0f, py);
                g.DrawLine(&p_ch, px, py - 6.0f, px, py + 6.0f);
                Gdiplus::SolidBrush br_pt(Gdiplus::Color(255, 0, 228, 255));
                Gdiplus::Pen p_pt(Gdiplus::Color(255, 10, 32, 48), 1.2f);
                g.FillEllipse(&br_pt, px - 3.0f, py - 3.0f, 6.0f, 6.0f);
                g.DrawEllipse(&p_pt, px - 3.0f, py - 3.0f, 6.0f, 6.0f);

                const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.8f), Gdiplus::FontStyleBold);
                Gdiplus::SolidBrush br_tag_bg(Gdiplus::Color(200, 15, 23, 42));
                Gdiplus::SolidBrush br_tag_fg(Gdiplus::Color(255, 240, 249, 255));
                const Gdiplus::REAL tw_tag = 18.0f, th_tag = 12.0f;
                const Gdiplus::REAL tx_tag = (std::clamp)(px + 6.0f, static_cast<Gdiplus::REAL>(padL + 2), (std::max)(static_cast<Gdiplus::REAL>(padL + 2), static_cast<Gdiplus::REAL>(padL + pW) - tw_tag - 2.0f));
                const Gdiplus::REAL ty_tag = (std::clamp)(py - 14.0f, static_cast<Gdiplus::REAL>(padT + 2), (std::max)(static_cast<Gdiplus::REAL>(padT + 2), static_cast<Gdiplus::REAL>(padT + pH) - th_tag - 2.0f));
                detail::fill_round_rect(g, tx_tag, ty_tag, tw_tag, th_tag, 3.0f, br_tag_bg);
                Gdiplus::StringFormat sf_c;
                sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                g.DrawString(tag, -1, &f_tag, Gdiplus::RectF(tx_tag, ty_tag, tw_tag, th_tag), &sf_c, &br_tag_fg);
            };
            draw_crosshair_pt(cx0, cy0, L"P1");
            draw_crosshair_pt(cx1, cy1, L"P2");

            double x0_um = 0.0, y0_um = 0.0, x1_um = 0.0, y1_um = 0.0;
            const double z0_um = mt::sample_surface_bilinear_zero_based_um(grid, st.cal2d_x0, st.cal2d_y0, &x0_um, &y0_um, bench);
            const double z1_um = mt::sample_surface_bilinear_zero_based_um(grid, st.cal2d_x1, st.cal2d_y1, &x1_um, &y1_um, bench);
            const double ddx = x1_um - x0_um;
            const double ddy = y1_um - y0_um;
            const double ddz = (std::isfinite(z1_um) && std::isfinite(z0_um)) ? (z1_um - z0_um) : 0.0;
            const double dist2d = std::hypot(ddx, ddy);
            const double slope_deg = (dist2d > 1e-12)
                ? (std::atan2(ddz, dist2d) * (180.0 / 3.14159265358979323846))
                : 0.0;

            wchar_t dz_txt[48]{};
            if (st.display_z_in_nm) {
                const double ddz_nm = ddz * 1000.0;
                std::swprintf(dz_txt, 48, (std::abs(ddz_nm) >= 1000.0) ? L"%.0f nm" : L"%.1f nm", ddz_nm);
            } else {
                std::swprintf(dz_txt, 48, L"%.2f \x00B5m", ddz);
            }
            wchar_t l1_1[128]{};
            std::swprintf(l1_1, 128, L"L=%.1f \x00B5m | \x0394Z=%ls | \x2220=%.2f\x00B0", dist2d, dz_txt, slope_deg);
            wchar_t l2_1[96]{}, l2_2[96]{};
            std::swprintf(l2_1, 96, L"L=%.1f \x00B5m | \x2220=%.2f\x00B0", dist2d, slope_deg);
            std::swprintf(l2_2, 96, L"\x0394Z=%ls", dz_txt);
            wchar_t l3_1[64]{}, l3_2[64]{}, l3_3[64]{};
            std::swprintf(l3_1, 64, L"L=%.1f \x00B5m", dist2d);
            std::swprintf(l3_2, 64, L"\x0394Z=%ls", dz_txt);
            std::swprintf(l3_3, 64, L"\x2220=%.2f\x00B0", slope_deg);

            Gdiplus::StringFormat sf_h;
            sf_h.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

            const Gdiplus::REAL avail_w = (std::max)(34.0f, static_cast<Gdiplus::REAL>(pW - 6));
            const Gdiplus::REAL max_txt_w = (std::max)(22.0f, avail_w - 14.0f);

            const wchar_t* lines1[1] = { l1_1 };
            const wchar_t* lines2[2] = { l2_1, l2_2 };
            const wchar_t* lines3[3] = { l3_1, l3_2, l3_3 };
            const wchar_t* const* chosen_lines = lines1;
            int line_count = 1;
            Gdiplus::REAL hud_pt = 7.4f;
            Gdiplus::REAL max_w = 0.0f;

            auto measure_lines = [&](const wchar_t* const* arr, int cnt, Gdiplus::REAL pt) -> Gdiplus::REAL {
                const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
                Gdiplus::REAL mw = 0.0f;
                for (int i = 0; i < cnt; ++i) {
                    Gdiplus::RectF b{};
                    g.MeasureString(arr[i], -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_h, &b);
                    mw = (std::max)(mw, b.Width);
                }
                return mw;
            };

            bool fitted = false;
            for (Gdiplus::REAL pt = 7.4f; pt >= 5.95f; pt -= 0.25f) {
                hud_pt = pt;
                max_w = measure_lines(lines1, 1, pt);
                if (max_w <= max_txt_w) { fitted = true; break; }
            }
            if (!fitted) {
                chosen_lines = lines2;
                line_count = 2;
                for (Gdiplus::REAL pt = 7.0f; pt >= 5.45f; pt -= 0.25f) {
                    hud_pt = pt;
                    max_w = measure_lines(lines2, 2, pt);
                    if (max_w <= max_txt_w) { fitted = true; break; }
                }
            }
            if (!fitted) {
                chosen_lines = lines3;
                line_count = 3;
                for (Gdiplus::REAL pt = 6.4f; pt >= 4.45f; pt -= 0.25f) {
                    hud_pt = pt;
                    max_w = measure_lines(lines3, 3, pt);
                    if (max_w <= max_txt_w) break;
                }
            }

            const Gdiplus::Font& f_hud = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(hud_pt), Gdiplus::FontStyleBold);
            const Gdiplus::REAL hw = (std::min)(avail_w, (std::max)(34.0f, max_w + 14.0f));
            const Gdiplus::REAL line_h = (line_count == 1) ? 16.0f : ((line_count == 2) ? 14.0f : 12.5f);
            const Gdiplus::REAL hh = static_cast<Gdiplus::REAL>(line_count) * line_h + 4.0f;
            const Gdiplus::REAL mid_x = (cx0 + cx1) * 0.5f;
            const Gdiplus::REAL mid_y = (cy0 + cy1) * 0.5f;
            Gdiplus::REAL hx = mid_x - hw * 0.5f;
            Gdiplus::REAL hy = (mid_y - hh - 10.0f >= static_cast<Gdiplus::REAL>(padT + 3))
                             ? (mid_y - hh - 10.0f)
                             : (mid_y + 10.0f);
            hx = (std::clamp)(hx, static_cast<Gdiplus::REAL>(padL + 3), (std::max)(static_cast<Gdiplus::REAL>(padL + 3), static_cast<Gdiplus::REAL>(padL + pW) - hw - 3.0f));
            hy = (std::clamp)(hy, static_cast<Gdiplus::REAL>(padT + 3), (std::max)(static_cast<Gdiplus::REAL>(padT + 3), static_cast<Gdiplus::REAL>(padT + pH) - hh - 3.0f));

            Gdiplus::SolidBrush hbg(Gdiplus::Color(222, 15, 23, 42));
            Gdiplus::Pen hpen(Gdiplus::Color(235, 34, 211, 238), 1.1f);
            Gdiplus::SolidBrush htxt(Gdiplus::Color(255, 232, 248, 255));
            detail::fill_round_rect(g, hx, hy, hw, hh, 5.0f, hbg, &hpen);
            const Gdiplus::REAL txt_w = (std::max)(12.0f, hw - 10.0f);
            for (int i = 0; i < line_count; ++i) {
                g.DrawString(
                    chosen_lines[i], -1, &f_hud,
                    Gdiplus::RectF(hx + 5.0f, hy + 2.0f + static_cast<Gdiplus::REAL>(i) * line_h, txt_w, line_h),
                    &sf_h, &htxt);
            }
            g.SetSmoothingMode(prev_sm);
            g.Restore(cal_clip);
        }

        // Stage 35B: Interactive 2D ROI Quick Stats Box + Floating Card
        if (st.show_2d_roi_stats && grid.ny > 1) {
            detail::render_2d_roi_stats_overlay(g, padL, padT, pW, pH, st, grid, exp);
        }

        // Stage 33B: 136x136 4x Bilinear Magnifier Loupe (view-only, never exported)
        if ((st.show_2d_loupe || st.runtime_alt_loupe) && !exp && grid.ny > 1) {
            const bool custom_z_on_l = (st.runtime_axis_active && st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12);
            const double lbl_base_l = custom_z_on_l ? disp_zmin : (robust_lut_active ? disp_zmin : 0.0);
            const double cb_z_origin_l = disp_zmin - lbl_base_l;
            detail::render_2d_loupe_lens(
                g, padL, padT, pW, pH, st, grid, lut256,
                disp_zmin, disp_span, flat_span, cb_z_origin_l, len_x, bench
            );
        }

        // Benchmark Live Cursor X | Y | Z Table + bottom decorative scrollbar (ONLY when cursor_active)
        if (bench && st.cursor_active) {
            double phys_x = 0.0, phys_y = 0.0;
            const double raw_phys_z = mt::sample_surface_bilinear_zero_based_um(
                grid, st.cursor_norm_x, st.cursor_norm_y, &phys_x, &phys_y, true
            );
            const double phys_z = (grid.ny <= 1 && std::isfinite(raw_phys_z))
                ? (raw_phys_z + zmin - prof_mean_1d)
                : raw_phys_z;
            const int tx = 14;
            const int tw = (std::max)(80, W - 28);
            const int ty = ((xprof_rc.bottom > padT) ? xprof_rc.bottom : (padT + pH)) + 28;
            const int rh = 16;
            if (ty + rh * 2 + 6 <= H) {
                Gdiplus::SolidBrush hdr_br(Gdiplus::Color(255, 183, 217, 223));
                Gdiplus::SolidBrush val_br(Gdiplus::Color(255, 255, 255, 255));
                Gdiplus::Pen tpen(Gdiplus::Color(255, 160, 178, 190), 1.0f);
                g.FillRectangle(&hdr_br, tx, ty, tw, rh);
                g.FillRectangle(&val_br, tx, ty + rh, tw, rh);
                g.DrawRectangle(&tpen, tx, ty, tw, rh * 2);
                g.DrawLine(&tpen, tx, ty + rh, tx + tw, ty + rh);

                const int c1 = tw / 3;
                const int c2 = tw * 2 / 3;
                g.DrawLine(&tpen, tx + c1, ty, tx + c1, ty + rh * 2);
                g.DrawLine(&tpen, tx + c2, ty, tx + c2, ty + rh * 2);

                const Gdiplus::Font& f_th = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.4f), Gdiplus::FontStyleRegular);
                const Gdiplus::Font& f_tv = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.4f), Gdiplus::FontStyleRegular);
                Gdiplus::StringFormat sf_c;
                sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

                g.DrawString(m11::i18n::Tr(L"光标 X", L"Cursor X"), -1, &f_th, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx), static_cast<Gdiplus::REAL>(ty), static_cast<Gdiplus::REAL>(c1), static_cast<Gdiplus::REAL>(rh)), &sf_c, &br_ink);
                g.DrawString(L"Y", -1, &f_th, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c1), static_cast<Gdiplus::REAL>(ty), static_cast<Gdiplus::REAL>(c2 - c1), static_cast<Gdiplus::REAL>(rh)), &sf_c, &br_ink);
                g.DrawString(L"Z", -1, &f_th, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c2), static_cast<Gdiplus::REAL>(ty), static_cast<Gdiplus::REAL>(tw - c2), static_cast<Gdiplus::REAL>(rh)), &sf_c, &br_ink);

                wchar_t bx[32]{}, by[32]{}, bz[32]{};
                std::swprintf(bx, 32, L"%.1f µm", phys_x);
                std::swprintf(by, 32, L"%.0f µm", phys_y);
                if (std::isfinite(phys_z)) {
                    if (st.display_z_in_nm) {
                        const double pz_nm = phys_z * 1000.0;
                        std::swprintf(bz, 32, (std::abs(pz_nm) >= 1000.0) ? L"%.0f nm" : L"%.1f nm", pz_nm);
                    } else {
                        std::swprintf(bz, 32, L"%.2f µm", phys_z);
                    }
                } else {
                    std::swprintf(bz, 32, L"NMP");
                }

                g.DrawString(bx, -1, &f_tv, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx), static_cast<Gdiplus::REAL>(ty + rh), static_cast<Gdiplus::REAL>(c1), static_cast<Gdiplus::REAL>(rh)), &sf_c, &br_ink);
                g.DrawString(by, -1, &f_tv, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c1), static_cast<Gdiplus::REAL>(ty + rh), static_cast<Gdiplus::REAL>(c2 - c1), static_cast<Gdiplus::REAL>(rh)), &sf_c, &br_ink);
                g.DrawString(bz, -1, &f_tv, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c2), static_cast<Gdiplus::REAL>(ty + rh), static_cast<Gdiplus::REAL>(tw - c2), static_cast<Gdiplus::REAL>(rh)), &sf_c, &br_ink);

                const int sby = H - 11;
                if (sby > ty + rh * 2 + 1) {
                    Gdiplus::SolidBrush sb_tr(Gdiplus::Color(255, 232, 236, 240));
                    Gdiplus::SolidBrush sb_th(Gdiplus::Color(255, 168, 176, 184));
                    g.FillRectangle(&sb_tr, tx, sby, tw, 8);
                    g.FillRectangle(&sb_th, tx + 10, sby + 1, (std::max)(24, tw * 45 / 100), 6);
                }
            }
        }
    }

    const int sel_cmp = exp ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 0, sel_cmp, badge_num, st.frame_border, bench, exp);
    detail::g_active_target_gdiplus_dirty = true;
}

inline void paint_vp_2d(
    HDC hdc_in,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res
) {
    detail::paint_double_buffered(hdc_in, W, H, [&](Gdiplus::Graphics& g) {
        render_vp_2d(g, W, H, st, grid, res);
    });
}

// ============================================================================
// 6. Study Frame [2]: 3D 视图 & 身份证 (GDI+ Software Mesh + OpenGL 3D Renderer)
// ============================================================================

class GlSurfaceRenderer {
public:
    HDC hDC = nullptr;
    HGLRC hRC = nullptr;
    bool ready = false;

    bool init(HWND hwnd) {
        shutdown(hwnd);
        if (!hwnd) return false;
        hDC = GetDC(hwnd);
        if (!hDC) return false;

        PIXELFORMATDESCRIPTOR pfd{};
        pfd.nSize = sizeof(pfd);
        pfd.nVersion = 1;
        pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfd.iPixelType = PFD_TYPE_RGBA;
        pfd.cColorBits = 24;
        pfd.cDepthBits = 24;
        pfd.iLayerType = PFD_MAIN_PLANE;
        int pf = ChoosePixelFormat(hDC, &pfd);
        if (pf != 0 && SetPixelFormat(hDC, pf, &pfd)) {
            hRC = wglCreateContext(hDC);
            if (hRC) {
                wglMakeCurrent(hDC, hRC);
                glEnable(GL_DEPTH_TEST);
                glDepthFunc(GL_LEQUAL);
                glShadeModel(GL_SMOOTH);
                ready = true;
                wglMakeCurrent(nullptr, nullptr);
            }
        }
        return ready;
    }

    void shutdown(HWND hwnd = nullptr) {
        if (hRC) {
            wglMakeCurrent(nullptr, nullptr);
            wglDeleteContext(hRC);
            hRC = nullptr;
        }
        if (hDC) {
            if (hwnd) ReleaseDC(hwnd, hDC);
            hDC = nullptr;
        }
        ready = false;
    }

    void render_surface(int vp_x, int vp_y, int vp_w, int vp_h, const CanvasViewState& st, const mt::StudiableGrid& grid) {
        if (!ready || !hDC || !hRC || vp_w <= 4 || vp_h <= 4 || grid.empty()) return;
        wglMakeCurrent(hDC, hRC);

        glViewport(vp_x, vp_y, vp_w, vp_h);
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        const double aspect = static_cast<double>(vp_w) / static_cast<double>(vp_h);
        const double fov_rad = 38.0 * mt::kPi / 180.0;
        const double znear = 0.1, zfar = 20.0;
        const double top = znear * std::tan(fov_rad * 0.5);
        const double right = top * aspect;
        glFrustum(-right, right, -top, top, znear, zfar);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslated(0.0, 0.0, -2.9 / (std::max)(0.4, st.zoom_3d));
        glRotated(st.rot_pitch * 180.0 / mt::kPi - 90.0, 1.0, 0.0, 0.0);
        glRotated(st.rot_yaw * 180.0 / mt::kPi, 0.0, 0.0, 1.0);

        int nx = grid.nx, ny = grid.ny;
        int sx = (std::max)(1, nx / 64);
        int sy = (std::max)(1, ny / 64);
        std::vector<int> xs, ys;
        for (int x = 0; x < nx; x += sx) xs.push_back(x);
        for (int y = 0; y < ny; y += sy) ys.push_back(y);
        if (ny == 1) { for (int k = 0; k < 6; ++k) ys.push_back(0); }

        double zmin = std::numeric_limits<double>::infinity(), zmax = -std::numeric_limits<double>::infinity();
        for (double v : grid.z_um) {
            if (std::isfinite(v)) { zmin = (std::min)(zmin, v); zmax = (std::max)(zmax, v); }
        }
        if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
        double span = (std::max)(zmax - zmin, 1e-12);

        glPolygonMode(GL_FRONT_AND_BACK, st.wireframe ? GL_LINE : GL_FILL);
        int ny_s = static_cast<int>(ys.size()), nx_s = static_cast<int>(xs.size());
        auto emit_vertex = [&](int ix, int iy) {
            double wx = (static_cast<double>(ix) / (std::max)(1, nx_s - 1) - 0.5) * 1.4;
            double wy = (static_cast<double>(iy) / (std::max)(1, ny_s - 1) - 0.5) * 1.4;
            double raw = grid.z_um[static_cast<size_t>(ys[static_cast<size_t>(iy)]) * nx + xs[static_cast<size_t>(ix)]];
            double zn = std::isfinite(raw) ? ((raw - zmin) / span) : 0.0;
            double wz = (zn - 0.5) * 0.45 * st.z_amp;
            uint8_t r, g, b;
            colormap_rgb(zn, st.palette_idx, st.pal_invert, r, g, b);
            glColor3ub(r, g, b);
            glVertex3d(wx, wy, wz);
        };

        for (int iy = 0; iy < ny_s - 1; ++iy) {
            glBegin(GL_QUAD_STRIP);
            for (int ix = 0; ix < nx_s; ++ix) {
                emit_vertex(ix, iy);
                emit_vertex(ix, iy + 1);
            }
            glEnd();
        }
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glFlush();
        SwapBuffers(hDC);
        wglMakeCurrent(nullptr, nullptr);
    }
};

inline void render_vp_3d(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    RECT* out_local_plot_rc = nullptr,
    RECT* out_local_light_orb_rc = nullptr,
    RECT* out_local_3d_cb_rc = nullptr,
    bool suppress_colorbar = false,
    bool suppress_light_orb = false
) {
    if (out_local_plot_rc) *out_local_plot_rc = RECT{0, 0, 0, 0};
    if (out_local_light_orb_rc) *out_local_light_orb_rc = RECT{0, 0, 0, 0};
    if (out_local_3d_cb_rc) *out_local_3d_cb_rc = RECT{0, 0, 0, 0};
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const bool exp = detail::is_exporting(st);
    const int eff_pal = detail::eff_palette_idx(st);
    const bool eff_inv = detail::eff_pal_invert(st);
    const double eff_zamp = detail::eff_z_amp(st);
    const bool eff_wire = detail::eff_wireframe(st);
    const bool bench = (st.layout_mode == 3);
    const int sel_cmp_hdr = (selected_override != -2) ? selected_override : st.selected_vp;
    const bool badge_visible = (!exp) && (!bench || sel_cmp_hdr == 1);
    if (bench) {
        std::wstring auto_title = format_chain_title(grid, st.applied_ops_snapshot);
        const wchar_t* title = (title_override && title_override[0]) ? title_override : auto_title.c_str();
        const Gdiplus::Font& f_t = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(9.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush tbr(Gdiplus::Color(255, 22, 28, 36));
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        const Gdiplus::REAL tr_w = (std::max)(24.0f, static_cast<Gdiplus::REAL>(W) - (badge_visible ? 50.0f : 16.0f));
        g.DrawString(title, -1, &f_t, Gdiplus::RectF(8.0f, 6.0f, tr_w, 19.0f), &sf_c, &tbr);
    } else {
        wchar_t badge[96]{};
        if (m11::i18n::IsEnglish()) {
            std::swprintf(badge, 96, L"Z=%.1fx%ls%ls%ls", eff_zamp, st.ortho_3d ? L" · Ortho" : L"", eff_wire ? L" · Wire" : L"", st.cutaway_3d ? L" · Cutaway" : L"");
        } else {
            std::swprintf(badge, 96, L"Z=%.1fx%ls%ls%ls", eff_zamp, st.ortho_3d ? L" · 正交" : L"", eff_wire ? L" · 线框" : L"", st.cutaway_3d ? L" · 剖切" : L"");
        }
        const wchar_t* title = (title_override && title_override[0])
            ? title_override
            : (m11::i18n::IsEnglish() ? m11::i18n::StudyFrameTitle(1, 0, true) : st.vp_titles[1].c_str());
        if (st.frame_title) draw_frame_header(g, W, title, badge);
    }

    const bool show_id_card = (!bench && W >= 420);
    const int splitX = show_id_card ? (W * 60 / 100) : (W - 8);
    if (!grid.empty() && grid.nx > 1 && grid.ny >= 1) {
        const Gdiplus::REAL px = 24.0f;
        const Gdiplus::REAL py = bench ? 37.0f : 48.0f;
        const Gdiplus::REAL ph = (std::max)(24.0f, static_cast<Gdiplus::REAL>(H) - py - 10.0f);
        const Gdiplus::REAL pw = (std::max)(24.0f, static_cast<Gdiplus::REAL>(splitX) - px - 6.0f);
        const Gdiplus::RectF plotRc(px, py, pw, ph);
        if (out_local_plot_rc) {
            *out_local_plot_rc = RECT{
                static_cast<LONG>(std::lround(plotRc.X)),
                static_cast<LONG>(std::lround(plotRc.Y)),
                static_cast<LONG>(std::lround(plotRc.X + plotRc.Width)),
                static_cast<LONG>(std::lround(plotRc.Y + plotRc.Height))
            };
        }

        std::array<uint32_t, 256> lut256{};
        m11::lut::BuildLut256(st.colorbar, eff_pal, eff_inv, lut256);

        m11::gl::Mre3DRenderParams params{};
        params.width = (std::max)(16, static_cast<int>(std::lround(plotRc.Width)));
        params.height = (std::max)(16, static_cast<int>(std::lround(plotRc.Height)));
        params.z_data = grid.z_um.data();
        params.nx = grid.nx;
        params.ny = grid.ny;
        params.dx_um = grid.dx_um;
        params.dy_um = grid.dy_um;
        params.z_amp = eff_zamp;
        params.palette_idx = eff_pal;
        params.pal_invert = eff_inv;
        params.wireframe = eff_wire;
        params.yaw_rad = st.rot_yaw;
        params.pitch_rad = st.rot_pitch;
        params.zoom = st.zoom_3d;
        params.pan_x = st.pan_3d_x;
        params.pan_y = st.pan_3d_y;
        params.ortho_proj = st.ortho_3d;
        params.cutaway_3d = st.cutaway_3d;
        params.cutaway_y_norm = (std::clamp)(st.cursor_active ? st.cursor_norm_y : 0.5 * (st.cut_y0 + st.cut_y1), 0.12, 0.88);
        params.display_z_in_nm = st.display_z_in_nm;
        params.interactive_drag = (!exp) && st.runtime_interactive_drag;
        params.for_export = exp;
        params.show_cut_curtain = (bench || st.cursor_active);
        params.cut_x0 = st.cut_x0;
        params.cut_y0 = st.cut_y0;
        params.cut_x1 = st.cut_x1;
        params.cut_y1 = st.cut_y1;
        params.benchmark_style = bench;
        params.draw_colorbar = !suppress_colorbar;
        params.light_azim_deg = st.light_azim_deg;
        params.light_elev_deg = st.light_elev_deg;
        params.show_light_orb = (!exp) && (!suppress_light_orb) && st.show_light_orb;
        params.draw_outer_axes = true;
        params.auto_robust_lut = st.auto_robust_lut;
        if (st.runtime_axis_active) {
            if (st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12) {
                params.use_custom_z_range = true;
                params.custom_z_min_um = st.runtime_axis_z_min;
                params.custom_z_max_um = st.runtime_axis_z_max;
            }
            params.axis_tick_target = (std::clamp)(st.runtime_axis_xy_ticks, 2, 20);
        }
        params.custom_lut256 = lut256.data();
        params.colorbar_state = &st.colorbar;
        params.hovered_cb_handle = exp ? -1 : st.hovered_cb_handle;
        params.show_colorbar_hist = st.colorbar_hist;
        if (st.coloc_overlay_3d && st.coloc_layer.active &&
            st.coloc_layer.w > 1 && st.coloc_layer.h > 1 &&
            st.coloc_layer.rgb.size() >= static_cast<size_t>(st.coloc_layer.w) * st.coloc_layer.h * 3ULL) {
            params.coloc_rgb = st.coloc_layer.rgb.data();
            params.coloc_w = st.coloc_layer.w;
            params.coloc_h = st.coloc_layer.h;
            params.coloc_alpha = (std::clamp)(st.coloc_layer.alpha, 0.0, 1.0);
            params.coloc_shift_x_px = st.coloc_layer.shift_x_px;
            params.coloc_shift_y_px = st.coloc_layer.shift_y_px;
            params.coloc_rot_deg = st.coloc_layer.rot_deg;
            params.coloc_scale = st.coloc_layer.scale;
        }

        Gdiplus::RectF orbRc{}, cbBarRc{};
        if (!m11::gl::RenderToGdiPlus(g, plotRc, params, &orbRc, &cbBarRc)) {
            const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.5f), Gdiplus::FontStyleRegular);
            Gdiplus::SolidBrush br_msg(Gdiplus::Color(255, 80, 96, 112));
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(m11::i18n::Tr(L"OpenGL 3D 渲染准备中...", L"Preparing OpenGL 3D render..."), -1, &f_msg, plotRc, &sf_c, &br_msg);
        } else {
            if (!exp && out_local_light_orb_rc && orbRc.Width > 1.0f && orbRc.Height > 1.0f) {
                *out_local_light_orb_rc = RECT{
                    static_cast<LONG>(std::floor(orbRc.X)),
                    static_cast<LONG>(std::floor(orbRc.Y)),
                    static_cast<LONG>(std::ceil(orbRc.X + orbRc.Width)),
                    static_cast<LONG>(std::ceil(orbRc.Y + orbRc.Height))
                };
            }
            if (!exp && out_local_3d_cb_rc && cbBarRc.Width > 1.0f && cbBarRc.Height > 1.0f) {
                *out_local_3d_cb_rc = RECT{
                    static_cast<LONG>(std::lround(cbBarRc.X)),
                    static_cast<LONG>(std::lround(cbBarRc.Y)),
                    static_cast<LONG>(std::lround(cbBarRc.X + cbBarRc.Width)),
                    static_cast<LONG>(std::lround(cbBarRc.Y + cbBarRc.Height))
                };
            }
        }

        if (show_id_card) {
            double zmin = std::numeric_limits<double>::infinity(), zmax = -std::numeric_limits<double>::infinity();
            for (double v : grid.z_um) {
                if (std::isfinite(v)) { if (v < zmin) zmin = v; if (v > zmax) zmax = v; }
            }
            if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }

            int tx = splitX + 4;
            int tw = (std::max)(80, W - tx - 14);
            int ty = 52;
            const int rh = 22;
            Gdiplus::SolidBrush br_gray(Gdiplus::Color(255, 224, 227, 232));
            Gdiplus::SolidBrush br_teal(Gdiplus::Color(255, 11, 85, 108));
            Gdiplus::SolidBrush br_pale(Gdiplus::Color(255, 166, 200, 212));
            Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
            Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 25, 35, 45));
            Gdiplus::Pen p_tbl(Gdiplus::Color(255, 90, 110, 125), 1.0f);
            const Gdiplus::Font& f_tb = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.8f), Gdiplus::FontStyleBold);
            const Gdiplus::Font& f_tr = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(8.8f), Gdiplus::FontStyleRegular);
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            Gdiplus::StringFormat sf_l;
            sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
            sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

            g.FillRectangle(&br_gray, tx, ty, tw, rh);
            g.DrawRectangle(&p_tbl, tx, ty, tw, rh);
            g.DrawString(m11::i18n::Tr(L"身份证", L"Identity Card"), -1, &f_tb,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx), static_cast<Gdiplus::REAL>(ty),
                                        static_cast<Gdiplus::REAL>(tw), static_cast<Gdiplus::REAL>(rh)),
                         &sf_c, &br_ink);
            ty += rh;

            int c1 = tw * 36 / 100;
            auto draw_row = [&](const wchar_t* k, const wchar_t* v, int style) {
                if (ty + rh > H - 10) return;
                Gdiplus::SolidBrush* row_br = (style == 1) ? &br_teal : (style == 2 ? &br_pale : &bg);
                Gdiplus::SolidBrush* txt_br = (style == 1) ? &br_wh : &br_ink;
                g.FillRectangle(row_br, tx, ty, tw, rh);
                g.DrawRectangle(&p_tbl, tx, ty, tw, rh);
                g.DrawLine(&p_tbl, tx + c1, ty, tx + c1, ty + rh);
                g.DrawString(k, -1, &f_tb,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 4), static_cast<Gdiplus::REAL>(ty),
                                            static_cast<Gdiplus::REAL>(c1 - 6), static_cast<Gdiplus::REAL>(rh)),
                             &sf_l, txt_br);
                g.DrawString(v, -1, (style == 1) ? &f_tb : &f_tr,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c1 + 4), static_cast<Gdiplus::REAL>(ty),
                                            static_cast<Gdiplus::REAL>(tw - c1 - 6), static_cast<Gdiplus::REAL>(rh)),
                             &sf_l, txt_br);
                ty += rh;
            };

            draw_row(m11::i18n::Tr(L"名称:", L"Name:"), grid.name.c_str(), 1);
            draw_row(m11::i18n::Tr(L"类型:", L"Type:"),
                     grid.is_profile() ? m11::i18n::Tr(L"轮廓 (2D)", L"Profile (2D)") : m11::i18n::Tr(L"表面 (3D)", L"Surface (3D)"), 0);
            wchar_t b_x[64]{}, b_y[64]{}, b_z[64]{}, b_s[64]{};
            const double lx_3d = static_cast<double>((std::max)(1, grid.nx - 1)) * grid.dx_um;
            const double ly_3d = static_cast<double>((std::max)(1, grid.ny - 1)) * grid.dy_um;
            if (lx_3d >= 2000.0) {
                std::swprintf(b_x, 64, L"%.2f mm (%d)", lx_3d * 0.001, grid.nx);
            } else {
                std::swprintf(b_x, 64, L"%.1f µm (%d)", lx_3d, grid.nx);
            }
            if (grid.is_profile()) {
                std::swprintf(b_y, 64, m11::i18n::IsEnglish() ? L"— (1D Profile)" : L"— (1D 轮廓)");
            } else if (ly_3d >= 2000.0) {
                std::swprintf(b_y, 64, L"%.2f mm (%d)", ly_3d * 0.001, grid.ny);
            } else {
                std::swprintf(b_y, 64, L"%.1f µm (%d)", ly_3d, grid.ny);
            }
            std::swprintf(b_z, 64, L"%ls %ls", fmt_num((zmax - zmin) * detail::z_disp_scale(st)).c_str(), detail::z_disp_unit(st));
            std::swprintf(b_s, 64, L"%ls / %ls", fmt_num(res.extra5[0]).c_str(), fmt_num(res.extra5[1]).c_str());
            draw_row(m11::i18n::Tr(L"轴 X:", L"Axis X:"), b_x, 0);
            draw_row(m11::i18n::Tr(L"轴 Y:", L"Axis Y:"), b_y, 0);
            draw_row(m11::i18n::Tr(L"轴 Z:", L"Axis Z:"), b_z, 2);
            draw_row(L"Sal/Str:", b_s, 0);
        }
    } else if (!grid.empty()) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_msg(Gdiplus::Color(255, 80, 96, 112));
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"2D 轮廓数据 — 无 3D 网格视图", L"2D Profile Data — No 3D Mesh View"),
                     -1, &f_msg, Gdiplus::RectF(10.0f, 48.0f, static_cast<Gdiplus::REAL>(W - 20), static_cast<Gdiplus::REAL>(H - 58)), &sf_c, &br_msg);
    }

    const int sel_cmp = exp ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
    const int badge_num = (badge_override > 0) ? badge_override : 2;
    draw_reserve_selection_chrome(g, W, H, 1, sel_cmp, badge_num, st.frame_border, bench, exp);
}

inline void paint_vp_3d(
    HDC hdc_in,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res
) {
    detail::paint_double_buffered(hdc_in, W, H, [&](Gdiplus::Graphics& g) {
        render_vp_3d(g, W, H, st, grid, res);
    });
}

// ============================================================================
// 7. Study Frame [3]: 剖面轮廓 P/W/R & 交互卡尺评估器
// ============================================================================

struct DualCaliperMetrics {
    double x1_um = 0.0, z1_um = 0.0;
    double x2_um = 0.0, z2_um = 0.0;
    double dx_um = 0.0, dz_um = 0.0;
    double dist_um = 0.0, angle_deg = 0.0;
    double rz_um = 0.0, rp_um = 0.0, rv_um = 0.0, ra_um = 0.0;
    bool valid = false;
};

struct StepGrooveMetrics {
    double a1_um = 0.0, a2_um = 0.0, b1_um = 0.0, b2_um = 0.0;
    double mean_z_a = 0.0, mean_z_b = 0.0;
    double slope_a = 0.0, intercept_a = 0.0;
    double slope_b = 0.0, intercept_b = 0.0;
    double mid_x_um = 0.0;
    double step_height_um = 0.0;
    double groove_width_um = 0.0;
    bool valid = false;
};

struct ArcRadiusMetrics {
    double px_um[3]{};
    double pz_um[3]{};
    double cx_um = 0.0;
    double cz_um = 0.0;
    double radius_um = 0.0;
    double max_dev_um = 0.0;
    bool valid = false;
};

namespace detail {

inline double sample_profile_z_at_x(const mt::ProfileStudy& ps, double x_um) {
    const size_t n = (std::min)(ps.x_um.size(), ps.primary.size());
    if (n == 0) return 0.0;
    if (n == 1) return std::isfinite(ps.primary[0]) ? ps.primary[0] : 0.0;
    if (x_um <= ps.x_um.front()) {
        for (size_t i = 0; i < n; ++i) if (std::isfinite(ps.primary[i])) return ps.primary[i];
        return 0.0;
    }
    if (x_um >= ps.x_um[n - 1]) {
        for (size_t i = n; i > 0; --i) if (std::isfinite(ps.primary[i - 1])) return ps.primary[i - 1];
        return 0.0;
    }
    auto it = std::lower_bound(ps.x_um.begin(), ps.x_um.begin() + static_cast<ptrdiff_t>(n), x_um);
    size_t idx = static_cast<size_t>(it - ps.x_um.begin());
    if (idx == 0) idx = 1;
    const size_t i0 = idx - 1;
    const size_t i1 = idx;
    const double z0 = ps.primary[i0];
    const double z1 = ps.primary[i1];
    if (!std::isfinite(z0) && !std::isfinite(z1)) return 0.0;
    if (!std::isfinite(z0)) return z1;
    if (!std::isfinite(z1)) return z0;
    const double dx = ps.x_um[i1] - ps.x_um[i0];
    if (dx <= 1e-12) return 0.5 * (z0 + z1);
    const double t = (std::clamp)((x_um - ps.x_um[i0]) / dx, 0.0, 1.0);
    return z0 + t * (z1 - z0);
}

inline void resolve_profile_x_window(
    const mt::ProfileStudy& ps,
    double x_lo_um,
    double x_hi_um,
    double& out_lo,
    double& out_hi
) {
    const size_t n = (std::min)(ps.x_um.size(), ps.primary.size());
    if (n < 2) {
        out_lo = 0.0;
        out_hi = 1.0;
        return;
    }
    const double x_start = ps.x_um.front();
    const double x_end = ps.x_um[n - 1];
    if (x_lo_um >= 0.0 && x_hi_um > x_lo_um + 1e-6) {
        out_lo = (std::clamp)(x_lo_um, x_start, x_end);
        out_hi = (std::clamp)(x_hi_um, out_lo + 1e-6, (std::max)(x_end, out_lo + 1e-6));
    } else {
        out_lo = x_start;
        out_hi = (std::max)(x_end, x_start + 1e-6);
    }
}

inline void ols_fit_interval(
    const mt::ProfileStudy& ps,
    double lo_um,
    double hi_um,
    double& out_mean_z,
    double& out_slope,
    double& out_intercept
) {
    const size_t n = (std::min)(ps.x_um.size(), ps.primary.size());
    double sum_x = 0.0, sum_z = 0.0;
    int cnt = 0;
    for (size_t i = 0; i < n; ++i) {
        const double x = ps.x_um[i];
        const double z = ps.primary[i];
        if (x >= lo_um - 1e-9 && x <= hi_um + 1e-9 && std::isfinite(z)) {
            sum_x += x;
            sum_z += z;
            ++cnt;
        }
    }
    if (cnt == 0) {
        const double xm = 0.5 * (lo_um + hi_um);
        out_mean_z = sample_profile_z_at_x(ps, xm);
        out_slope = 0.0;
        out_intercept = out_mean_z;
        return;
    }
    const double mx = sum_x / static_cast<double>(cnt);
    const double mz = sum_z / static_cast<double>(cnt);
    out_mean_z = mz;
    double sxx = 0.0, sxz = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double x = ps.x_um[i];
        const double z = ps.primary[i];
        if (x >= lo_um - 1e-9 && x <= hi_um + 1e-9 && std::isfinite(z)) {
            const double dx = x - mx;
            sxx += dx * dx;
            sxz += dx * (z - mz);
        }
    }
    out_slope = (sxx > 1e-12) ? (sxz / sxx) : 0.0;
    out_intercept = mz - out_slope * mx;
}

} // namespace detail

inline DualCaliperMetrics evaluate_dual_caliper(
    const mt::ProfileStudy& ps,
    double c1,
    double c2,
    double x_lo_um = -1.0,
    double x_hi_um = -1.0
) {
    DualCaliperMetrics m{};
    const size_t n = (std::min)(ps.x_um.size(), ps.primary.size());
    if (n < 2) return m;

    double lo = 0.0, hi = 1.0;
    detail::resolve_profile_x_window(ps, x_lo_um, x_hi_um, lo, hi);
    const double span = hi - lo;

    m.x1_um = lo + (std::clamp)(c1, 0.0, 1.0) * span;
    m.x2_um = lo + (std::clamp)(c2, 0.0, 1.0) * span;
    m.z1_um = detail::sample_profile_z_at_x(ps, m.x1_um);
    m.z2_um = detail::sample_profile_z_at_x(ps, m.x2_um);
    m.dx_um = m.x2_um - m.x1_um;
    m.dz_um = m.z2_um - m.z1_um;
    m.dist_um = std::hypot(m.dx_um, m.dz_um);
    m.angle_deg = std::atan2(m.dz_um, (std::abs(m.dx_um) > 1e-12) ? m.dx_um : 1e-12) * (180.0 / 3.14159265358979323846);

    const double rx0 = (std::min)(m.x1_um, m.x2_um);
    const double rx1 = (std::max)(m.x1_um, m.x2_um);
    std::vector<double> vals;
    vals.reserve(n);
    vals.push_back(detail::sample_profile_z_at_x(ps, rx0));
    for (size_t i = 0; i < n; ++i) {
        if (ps.x_um[i] >= rx0 && ps.x_um[i] <= rx1 && std::isfinite(ps.primary[i])) {
            vals.push_back(ps.primary[i]);
        }
    }
    vals.push_back(detail::sample_profile_z_at_x(ps, rx1));

    double mean = 0.0;
    for (double v : vals) mean += v;
    mean /= static_cast<double>(vals.size());

    double zmin = vals.front(), zmax = vals.front(), sum_abs = 0.0;
    for (double v : vals) {
        if (v < zmin) zmin = v;
        if (v > zmax) zmax = v;
        sum_abs += std::abs(v - mean);
    }
    m.rp_um = zmax - mean;
    m.rv_um = mean - zmin;
    m.rz_um = zmax - zmin;
    m.ra_um = sum_abs / static_cast<double>(vals.size());
    m.valid = true;
    return m;
}

inline StepGrooveMetrics evaluate_4caliper_step_groove(
    const mt::ProfileStudy& ps,
    double a1,
    double a2,
    double b1,
    double b2,
    double x_lo_um = -1.0,
    double x_hi_um = -1.0
) {
    StepGrooveMetrics m{};
    const size_t n = (std::min)(ps.x_um.size(), ps.primary.size());
    if (n < 2) return m;

    double lo = 0.0, hi = 1.0;
    detail::resolve_profile_x_window(ps, x_lo_um, x_hi_um, lo, hi);
    const double span = hi - lo;

    const double sa1 = (std::min)((std::clamp)(a1, 0.0, 1.0), (std::clamp)(a2, 0.0, 1.0));
    const double sa2 = (std::max)((std::clamp)(a1, 0.0, 1.0), (std::clamp)(a2, 0.0, 1.0));
    const double sb1 = (std::min)((std::clamp)(b1, 0.0, 1.0), (std::clamp)(b2, 0.0, 1.0));
    const double sb2 = (std::max)((std::clamp)(b1, 0.0, 1.0), (std::clamp)(b2, 0.0, 1.0));

    m.a1_um = lo + sa1 * span;
    m.a2_um = lo + sa2 * span;
    m.b1_um = lo + sb1 * span;
    m.b2_um = lo + sb2 * span;

    detail::ols_fit_interval(ps, m.a1_um, m.a2_um, m.mean_z_a, m.slope_a, m.intercept_a);
    detail::ols_fit_interval(ps, m.b1_um, m.b2_um, m.mean_z_b, m.slope_b, m.intercept_b);

    if (m.b1_um >= m.a2_um) {
        m.groove_width_um = m.b1_um - m.a2_um;
        m.mid_x_um = 0.5 * (m.a2_um + m.b1_um);
    } else if (m.a1_um >= m.b2_um) {
        m.groove_width_um = m.a1_um - m.b2_um;
        m.mid_x_um = 0.5 * (m.b2_um + m.a1_um);
    } else {
        m.groove_width_um = 0.0;
        m.mid_x_um = 0.5 * (0.5 * (m.a1_um + m.a2_um) + 0.5 * (m.b1_um + m.b2_um));
    }

    const double za_mid = m.slope_a * m.mid_x_um + m.intercept_a;
    const double zb_mid = m.slope_b * m.mid_x_um + m.intercept_b;
    const double diff_ols = std::abs(za_mid - zb_mid);
    const double diff_mean = std::abs(m.mean_z_a - m.mean_z_b);
    m.step_height_um = (std::isfinite(diff_ols) && diff_ols < 1e9) ? diff_ols : diff_mean;
    m.valid = true;
    return m;
}

inline ArcRadiusMetrics evaluate_3pt_arc_radius(
    const mt::ProfileStudy& ps,
    const double arc_x[3],
    double x_lo_um = -1.0,
    double x_hi_um = -1.0
) {
    ArcRadiusMetrics m{};
    const size_t n = (std::min)(ps.x_um.size(), ps.primary.size());
    if (n < 3) return m;

    double lo = 0.0, hi = 1.0;
    detail::resolve_profile_x_window(ps, x_lo_um, x_hi_um, lo, hi);
    const double span = hi - lo;

    for (int k = 0; k < 3; ++k) {
        m.px_um[k] = lo + (std::clamp)(arc_x[k], 0.0, 1.0) * span;
        m.pz_um[k] = detail::sample_profile_z_at_x(ps, m.px_um[k]);
    }

    const double x1 = m.px_um[0], y1 = m.pz_um[0];
    const double x2 = m.px_um[1], y2 = m.pz_um[1];
    const double x3 = m.px_um[2], y3 = m.pz_um[2];
    const double d = 2.0 * (x1 * (y2 - y3) + x2 * (y3 - y1) + x3 * (y1 - y2));
    if (std::abs(d) <= 1e-9) {
        m.valid = false;
        return m;
    }

    const double r1 = x1 * x1 + y1 * y1;
    const double r2 = x2 * x2 + y2 * y2;
    const double r3 = x3 * x3 + y3 * y3;
    m.cx_um = (r1 * (y2 - y3) + r2 * (y3 - y1) + r3 * (y1 - y2)) / d;
    m.cz_um = (r1 * (x3 - x2) + r2 * (x1 - x3) + r3 * (x2 - x1)) / d;
    m.radius_um = std::hypot(x1 - m.cx_um, y1 - m.cz_um);
    m.valid = std::isfinite(m.radius_um) && (m.radius_um > 0.0) && (m.radius_um < 1e9);

    if (m.valid) {
        const double xmin = (std::min)(x1, (std::min)(x2, x3));
        const double xmax = (std::max)(x1, (std::max)(x2, x3));
        double max_dev = 0.0;
        for (size_t i = 0; i < n; ++i) {
            if (ps.x_um[i] >= xmin && ps.x_um[i] <= xmax && std::isfinite(ps.primary[i])) {
                const double dev = std::abs(std::hypot(ps.x_um[i] - m.cx_um, ps.primary[i] - m.cz_um) - m.radius_um);
                if (dev > max_dev) max_dev = dev;
            }
        }
        m.max_dev_um = max_dev;
    }
    return m;
}

namespace detail {

inline void draw_profile_hud_pill(
    Gdiplus::Graphics& g,
    int padL,
    int padT,
    int pW,
    const wchar_t* text,
    Gdiplus::Color borderCol
) {
    if (!text || !text[0] || pW <= 16) return;
    const Gdiplus::REAL avail_w = (std::max)(24.0f, static_cast<Gdiplus::REAL>(pW - 8));
    const Gdiplus::REAL max_txt_w = (std::max)(16.0f, avail_w - 10.0f);

    Gdiplus::StringFormat sf_measure;
    sf_measure.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_measure.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_measure.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_measure.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    auto measure_line = [&](const std::wstring& s, Gdiplus::REAL pt) -> Gdiplus::REAL {
        const Gdiplus::Font& f = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
        Gdiplus::RectF b{};
        g.MeasureString(s.c_str(), -1, &f, Gdiplus::PointF(0.0f, 0.0f), &sf_measure, &b);
        return b.Width;
    };

    const std::wstring full_txt(text);
    Gdiplus::REAL chosen_pt = 7.1f;
    Gdiplus::REAL measured_w = 0.0f;
    bool fitted_single = false;
    for (Gdiplus::REAL pt = 7.1f; pt >= 5.35f; pt -= 0.25f) {
        chosen_pt = pt;
        measured_w = measure_line(full_txt, pt);
        if (measured_w <= max_txt_w) {
            fitted_single = true;
            break;
        }
    }

    std::vector<std::wstring> lines;
    if (fitted_single) {
        lines.push_back(full_txt);
    } else {
        std::wstring line1, line2;
        const size_t sep = full_txt.find(L" | ");
        if (sep != std::wstring::npos) {
            line1 = full_txt.substr(0, sep);
            line2 = full_txt.substr(sep + 3);
        } else {
            const size_t mid = full_txt.size() / 2;
            size_t best_sp = std::wstring::npos;
            size_t best_dist = full_txt.size();
            for (size_t i = 1; i + 1 < full_txt.size(); ++i) {
                if (full_txt[i] == L' ') {
                    const size_t dist = (i >= mid) ? (i - mid) : (mid - i);
                    if (dist < best_dist) {
                        best_dist = dist;
                        best_sp = i;
                    }
                }
            }
            if (best_sp != std::wstring::npos) {
                line1 = full_txt.substr(0, best_sp);
                line2 = full_txt.substr(best_sp + 1);
            }
        }

        if (!line1.empty() && !line2.empty()) {
            lines.push_back(line1);
            lines.push_back(line2);
            for (Gdiplus::REAL pt = 6.5f; pt >= 4.55f; pt -= 0.25f) {
                chosen_pt = pt;
                measured_w = (std::max)(measure_line(lines[0], pt), measure_line(lines[1], pt));
                if (measured_w <= max_txt_w) break;
            }
        } else {
            lines.push_back(full_txt);
            chosen_pt = 5.0f;
            measured_w = max_txt_w;
        }
    }

    const Gdiplus::REAL hw = (std::min)(avail_w, (std::max)(28.0f, measured_w + 12.0f));
    const Gdiplus::REAL line_h = (lines.size() == 1) ? 16.0f : 12.5f;
    const Gdiplus::REAL hh = (lines.size() == 1) ? 18.0f : (static_cast<Gdiplus::REAL>(lines.size()) * line_h + 4.0f);
    const Gdiplus::REAL hx = static_cast<Gdiplus::REAL>(padL + pW) - hw - 4.0f;
    const Gdiplus::REAL hy = static_cast<Gdiplus::REAL>(padT + 4);
    Gdiplus::SolidBrush hbg(Gdiplus::Color(228, 12, 30, 44));
    Gdiplus::Pen hpen(borderCol, 1.1f);
    Gdiplus::SolidBrush htxt(Gdiplus::Color(255, 240, 248, 255));
    g.FillRectangle(&hbg, hx, hy, hw, hh);
    g.DrawRectangle(&hpen, hx, hy, hw, hh);

    const Gdiplus::Font& f_hud = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(chosen_pt), Gdiplus::FontStyleBold);
    const Gdiplus::REAL text_y0 = hy + (hh - static_cast<Gdiplus::REAL>(lines.size()) * line_h) * 0.5f;
    for (size_t i = 0; i < lines.size(); ++i) {
        g.DrawString(
            lines[i].c_str(), -1, &f_hud,
            Gdiplus::RectF(hx + 3.0f, text_y0 + static_cast<Gdiplus::REAL>(i) * line_h, (std::max)(12.0f, hw - 6.0f), line_h),
            &sf_measure, &htxt);
    }
}

inline void draw_top_handle_triangle(Gdiplus::Graphics& g, Gdiplus::REAL x, Gdiplus::REAL y_top, Gdiplus::Color fillCol) {
    Gdiplus::PointF tri[3] = {
        Gdiplus::PointF(x - 5.0f, y_top),
        Gdiplus::PointF(x + 5.0f, y_top),
        Gdiplus::PointF(x, y_top + 8.0f)
    };
    Gdiplus::SolidBrush br(fillCol);
    Gdiplus::Pen p(Gdiplus::Color(255, 16, 24, 32), 1.0f);
    g.FillPolygon(&br, tri, 3);
    g.DrawPolygon(&p, tri, 3);
}

inline void render_profile_calipers_overlay(
    Gdiplus::Graphics& g,
    int padL,
    int padT,
    int pW,
    int pH,
    int curveTop,
    int curveH,
    double x_lo,
    double x_hi,
    double mean,
    double ymin,
    double ymax,
    const CanvasViewState& st,
    const mt::ProfileStudy& ps,
    Gdiplus::RectF* out_card_rc = nullptr,
    Gdiplus::RectF* out_dx_rc = nullptr
) {
    if (out_card_rc) *out_card_rc = Gdiplus::RectF(0.0f, 0.0f, 0.0f, 0.0f);
    if (out_dx_rc) *out_dx_rc = Gdiplus::RectF(0.0f, 0.0f, 0.0f, 0.0f);
    if (st.caliper_mode <= 0 || ps.x_um.size() < 2 || ps.primary.size() < 2) return;
    const double xspan = (std::max)(x_hi - x_lo, 1e-6);
    const double yspan = (std::max)(ymax - ymin, 1e-6);
    auto mx = [&](double x) { return static_cast<Gdiplus::REAL>(padL + ((x - x_lo) / xspan) * pW); };
    auto my = [&](double dv) { return static_cast<Gdiplus::REAL>(curveTop + (1.0 - (dv - ymin) / yspan) * curveH); };

    if (st.caliper_mode == 1) {
        const DualCaliperMetrics m = evaluate_dual_caliper(ps, st.cal_c1, st.cal_c2, x_lo, x_hi);
        if (!m.valid) return;
        const Gdiplus::REAL x1p = mx(m.x1_um);
        const Gdiplus::REAL x2p = mx(m.x2_um);
        const Gdiplus::REAL z1p = my(m.z1_um - mean);
        const Gdiplus::REAL z2p = my(m.z2_um - mean);

        Gdiplus::Pen p_c1(Gdiplus::Color(235, 0, 148, 210), 1.5f);
        Gdiplus::Pen p_c2(Gdiplus::Color(235, 224, 92, 24), 1.5f);
        p_c1.SetDashStyle(Gdiplus::DashStyleDash);
        p_c2.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&p_c1, x1p, static_cast<Gdiplus::REAL>(padT), x1p, static_cast<Gdiplus::REAL>(padT + pH));
        g.DrawLine(&p_c2, x2p, static_cast<Gdiplus::REAL>(padT), x2p, static_cast<Gdiplus::REAL>(padT + pH));

        Gdiplus::Pen p_chord(Gdiplus::Color(210, 32, 48, 68), 1.2f);
        p_chord.SetDashStyle(Gdiplus::DashStyleDot);
        g.DrawLine(&p_chord, x1p, z1p, x2p, z2p);

        Gdiplus::SolidBrush br_c1(Gdiplus::Color(255, 0, 178, 240));
        Gdiplus::SolidBrush br_c2(Gdiplus::Color(255, 242, 112, 32));
        Gdiplus::Pen p_dot(Gdiplus::Color(255, 20, 28, 36), 1.2f);
        g.FillEllipse(&br_c1, x1p - 4.0f, z1p - 4.0f, 8.0f, 8.0f);
        g.DrawEllipse(&p_dot, x1p - 4.0f, z1p - 4.0f, 8.0f, 8.0f);
        g.FillEllipse(&br_c2, x2p - 4.0f, z2p - 4.0f, 8.0f, 8.0f);
        g.DrawEllipse(&p_dot, x2p - 4.0f, z2p - 4.0f, 8.0f, 8.0f);

        if (!detail::is_exporting(st)) {
            draw_top_handle_triangle(g, x1p, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 0, 178, 240));
            draw_top_handle_triangle(g, x2p, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 242, 112, 32));
        }

        // Stage 30D: White C1-Dual Caliper readout card docked at Track 0 top-right,
        // with >= 10px strict clearance against the cyan [ΔX] arrow capsule.
        const bool en_p = m11::i18n::IsEnglish();
        const double z_sc = detail::z_disp_scale(st);
        const wchar_t* zu = detail::z_disp_unit(st);
        const std::wstring dz_s = detail::fmt_z_compact(m.dz_um * z_sc, st.display_z_in_nm);
        const std::wstring rz_s = detail::fmt_z_compact(m.rz_um * z_sc, st.display_z_in_nm);
        const std::wstring ra_s = detail::fmt_z_compact(m.ra_um * z_sc, st.display_z_in_nm);
        wchar_t card_l1[96]{}, card_l2[96]{};
        std::swprintf(card_l1, 96, en_p ? L"C1-Dual Caliper: \x0394Z=%ls %ls" : L"C1-\x53CC\x5361\x5C3A\x8BFB\x6570: \x0394Z=%ls %ls", dz_s.c_str(), zu);
        std::swprintf(card_l2, 96, L"D=%.1f \x00B5m \x03B8=%.1f\x00B0 | Rz=%ls Ra=%ls", m.dist_um, m.angle_deg, rz_s.c_str(), ra_s.c_str());

        Gdiplus::StringFormat sf_card;
        sf_card.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_card.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_card.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_card.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        const Gdiplus::REAL max_card_w = (std::max)(44.0f, static_cast<Gdiplus::REAL>(pW) - 16.0f);
        Gdiplus::REAL card_pt = 6.8f;
        Gdiplus::REAL card_txt_w = 0.0f;
        for (Gdiplus::REAL pt = 6.8f; pt >= 4.95f; pt -= 0.25f) {
            card_pt = pt;
            const Gdiplus::Font& f_p = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
            Gdiplus::RectF b1{}, b2{};
            g.MeasureString(card_l1, -1, &f_p, Gdiplus::PointF(0.0f, 0.0f), &sf_card, &b1);
            g.MeasureString(card_l2, -1, &f_p, Gdiplus::PointF(0.0f, 0.0f), &sf_card, &b2);
            card_txt_w = (std::max)(b1.Width, b2.Width);
            if (card_txt_w + 12.0f <= max_card_w) break;
        }
        const Gdiplus::REAL card_w = (std::min)(max_card_w, (std::max)(44.0f, card_txt_w + 12.0f));
        const Gdiplus::REAL card_lh = (card_pt >= 6.0f) ? 12.0f : 10.5f;
        const Gdiplus::REAL card_h = card_lh * 2.0f + 4.0f;
        const Gdiplus::REAL card_x = static_cast<Gdiplus::REAL>(padL + pW) - card_w - 4.0f;
        const Gdiplus::REAL card_y = static_cast<Gdiplus::REAL>(padT + 3);
        const Gdiplus::RectF card_rc(card_x, card_y, card_w, card_h);

        wchar_t dx_txt[48]{};
        std::swprintf(dx_txt, 48, L"\x0394X=%.1f \x00B5m", m.dx_um);
        const Gdiplus::Font& f_dx = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((pW >= 240) ? 6.8f : 6.0f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        Gdiplus::RectF dx_meas{};
        g.MeasureString(dx_txt, -1, &f_dx, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &dx_meas);
        const Gdiplus::REAL dx_w = (std::min)(static_cast<Gdiplus::REAL>(pW - 8), (std::max)(46.0f, dx_meas.Width + 10.0f));
        const Gdiplus::REAL dx_h = 14.0f;

        const Gdiplus::REAL track_top_lim = static_cast<Gdiplus::REAL>(curveTop + 2);
        const Gdiplus::REAL track_bot_lim = (std::max)(track_top_lim, static_cast<Gdiplus::REAL>(curveTop + curveH) - dx_h - 2.0f);
        const Gdiplus::REAL full_bot_lim = (std::max)(track_top_lim, static_cast<Gdiplus::REAL>(padT + pH) - dx_h - 2.0f);

        Gdiplus::REAL dx_x = (std::clamp)(0.5f * (x1p + x2p) - dx_w * 0.5f,
                                          static_cast<Gdiplus::REAL>(padL + 3),
                                          (std::max)(static_cast<Gdiplus::REAL>(padL + 3), static_cast<Gdiplus::REAL>(padL + pW) - dx_w - 3.0f));
        Gdiplus::REAL dx_y = track_bot_lim;

        auto has_clear_gap = [&](Gdiplus::REAL rx, Gdiplus::REAL ry) -> bool {
            return (rx + dx_w + 10.0f <= card_rc.X) ||
                   (card_rc.GetRight() + 10.0f <= rx) ||
                   (ry + dx_h + 10.0f <= card_rc.Y) ||
                   (card_rc.GetBottom() + 10.0f <= ry);
        };

        if (!has_clear_gap(dx_x, dx_y)) {
            const Gdiplus::REAL below_card_y = card_rc.GetBottom() + 10.5f;
            if (below_card_y <= track_bot_lim) {
                dx_y = below_card_y;
            } else if (card_rc.X - 10.5f - dx_w >= static_cast<Gdiplus::REAL>(padL + 3)) {
                dx_x = card_rc.X - 10.5f - dx_w;
            } else if (below_card_y <= full_bot_lim) {
                dx_y = below_card_y;
            } else {
                dx_y = full_bot_lim;
            }
        }
        const Gdiplus::REAL dimY = dx_y + dx_h * 0.5f;

        if (std::abs(x2p - x1p) >= 10.0f) {
            Gdiplus::Pen p_dim(Gdiplus::Color(235, 8, 145, 178), 1.4f);
            Gdiplus::AdjustableArrowCap acap(4.0f, 3.5f, TRUE);
            p_dim.SetCustomStartCap(&acap);
            p_dim.SetCustomEndCap(&acap);
            g.DrawLine(&p_dim, x1p, dimY, x2p, dimY);
        }

        Gdiplus::SolidBrush dx_bg(Gdiplus::Color(240, 8, 145, 178));
        Gdiplus::Pen dx_bd(Gdiplus::Color(245, 224, 247, 254), 1.0f);
        Gdiplus::SolidBrush dx_fg(Gdiplus::Color(255, 255, 255, 255));
        fill_round_rect(g, dx_x, dx_y, dx_w, dx_h, 4.0f, dx_bg, &dx_bd);
        g.DrawString(dx_txt, -1, &f_dx, Gdiplus::RectF(dx_x, dx_y, dx_w, dx_h), &sf_c, &dx_fg);

        Gdiplus::SolidBrush cbg(Gdiplus::Color(242, 255, 255, 255));
        Gdiplus::Pen cbd(Gdiplus::Color(235, 0, 148, 210), 1.1f);
        Gdiplus::SolidBrush c_ink(Gdiplus::Color(255, 15, 23, 42));
        fill_round_rect(g, card_rc.X, card_rc.Y, card_rc.Width, card_rc.Height, 4.0f, cbg, &cbd);
        const Gdiplus::Font& f_card_b = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(card_pt), Gdiplus::FontStyleBold);
        const Gdiplus::Font& f_card_r = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(card_pt), Gdiplus::FontStyleRegular);
        g.DrawString(card_l1, -1, &f_card_b,
                     Gdiplus::RectF(card_rc.X + 5.0f, card_rc.Y + 2.0f, (std::max)(12.0f, card_rc.Width - 10.0f), card_lh),
                     &sf_card, &c_ink);
        g.DrawString(card_l2, -1, &f_card_r,
                     Gdiplus::RectF(card_rc.X + 5.0f, card_rc.Y + 2.0f + card_lh, (std::max)(12.0f, card_rc.Width - 10.0f), card_lh),
                     &sf_card, &c_ink);
        if (out_card_rc) *out_card_rc = card_rc;
        if (out_dx_rc) *out_dx_rc = Gdiplus::RectF(dx_x, dx_y, dx_w, dx_h);
    } else if (st.caliper_mode == 2) {
        const StepGrooveMetrics m = evaluate_4caliper_step_groove(ps, st.step_a1, st.step_a2, st.step_b1, st.step_b2, x_lo, x_hi);
        if (!m.valid) return;
        const Gdiplus::REAL xa1 = mx(m.a1_um), xa2 = mx(m.a2_um);
        const Gdiplus::REAL xb1 = mx(m.b1_um), xb2 = mx(m.b2_um);

        Gdiplus::SolidBrush br_za(Gdiplus::Color(36, 18, 128, 215));
        Gdiplus::SolidBrush br_zb(Gdiplus::Color(38, 235, 138, 12));
        g.FillRectangle(&br_za, xa1, static_cast<Gdiplus::REAL>(padT), (std::max)(2.0f, xa2 - xa1), static_cast<Gdiplus::REAL>(pH));
        g.FillRectangle(&br_zb, xb1, static_cast<Gdiplus::REAL>(padT), (std::max)(2.0f, xb2 - xb1), static_cast<Gdiplus::REAL>(pH));

        Gdiplus::Pen p_a(Gdiplus::Color(225, 14, 108, 192), 1.4f);
        Gdiplus::Pen p_b(Gdiplus::Color(225, 216, 108, 8), 1.4f);
        g.DrawLine(&p_a, xa1, static_cast<Gdiplus::REAL>(padT), xa1, static_cast<Gdiplus::REAL>(padT + pH));
        g.DrawLine(&p_a, xa2, static_cast<Gdiplus::REAL>(padT), xa2, static_cast<Gdiplus::REAL>(padT + pH));
        g.DrawLine(&p_b, xb1, static_cast<Gdiplus::REAL>(padT), xb1, static_cast<Gdiplus::REAL>(padT + pH));
        g.DrawLine(&p_b, xb2, static_cast<Gdiplus::REAL>(padT), xb2, static_cast<Gdiplus::REAL>(padT + pH));

        {
            Gdiplus::GraphicsState cs = g.Save();
            g.SetClip(Gdiplus::Rect(padL, curveTop, pW, curveH));
            const double x_ext_a0 = (std::min)(m.a1_um, m.mid_x_um);
            const double x_ext_a1 = (std::max)(m.a2_um, m.mid_x_um);
            const double x_ext_b0 = (std::min)(m.b1_um, m.mid_x_um);
            const double x_ext_b1 = (std::max)(m.b2_um, m.mid_x_um);
            Gdiplus::Pen p_reg_a(Gdiplus::Color(245, 8, 92, 178), 2.0f);
            Gdiplus::Pen p_reg_b(Gdiplus::Color(245, 208, 92, 6), 2.0f);
            g.DrawLine(&p_reg_a, mx(x_ext_a0), my(m.slope_a * x_ext_a0 + m.intercept_a - mean),
                                 mx(x_ext_a1), my(m.slope_a * x_ext_a1 + m.intercept_a - mean));
            g.DrawLine(&p_reg_b, mx(x_ext_b0), my(m.slope_b * x_ext_b0 + m.intercept_b - mean),
                                 mx(x_ext_b1), my(m.slope_b * x_ext_b1 + m.intercept_b - mean));

            const Gdiplus::REAL xm = mx(m.mid_x_um);
            const Gdiplus::REAL yma = my(m.slope_a * m.mid_x_um + m.intercept_a - mean);
            const Gdiplus::REAL ymb = my(m.slope_b * m.mid_x_um + m.intercept_b - mean);
            if (std::abs(ymb - yma) >= 8.0f) {
                Gdiplus::Pen p_step_arr(Gdiplus::Color(245, 214, 38, 48), 1.6f);
                Gdiplus::AdjustableArrowCap acap(4.5f, 3.8f, TRUE);
                p_step_arr.SetCustomStartCap(&acap);
                p_step_arr.SetCustomEndCap(&acap);
                g.DrawLine(&p_step_arr, xm, yma, xm, ymb);
            }
            if (m.groove_width_um > 1e-6 && xb1 > xa2 + 10.0f) {
                const Gdiplus::REAL yw = 0.5f * (yma + ymb);
                Gdiplus::Pen p_w_arr(Gdiplus::Color(235, 16, 132, 120), 1.3f);
                Gdiplus::AdjustableArrowCap acap2(4.0f, 3.2f, TRUE);
                p_w_arr.SetCustomStartCap(&acap2);
                p_w_arr.SetCustomEndCap(&acap2);
                g.DrawLine(&p_w_arr, xa2, yw, xb1, yw);
            }
            g.Restore(cs);
        }

        if (!detail::is_exporting(st)) {
            draw_top_handle_triangle(g, xa1, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 24, 138, 224));
            draw_top_handle_triangle(g, xa2, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 24, 138, 224));
            draw_top_handle_triangle(g, xb1, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 238, 136, 18));
            draw_top_handle_triangle(g, xb2, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 238, 136, 18));
        }

        const double z_sc = detail::z_disp_scale(st);
        const wchar_t* zu = detail::z_disp_unit(st);
        const std::wstring sh_s = detail::fmt_z_compact(m.step_height_um * z_sc, st.display_z_in_nm);
        wchar_t hud[128]{};
        std::swprintf(hud, 128,
                      m11::i18n::IsEnglish() ? L"Step H = %ls %ls | Groove W = %.2f µm" : L"台阶高 H = %ls %ls | 沟槽宽 W = %.2f µm",
                      sh_s.c_str(), zu, m.groove_width_um);
        draw_profile_hud_pill(g, padL, padT, pW, hud, Gdiplus::Color(235, 228, 142, 24));
    } else if (st.caliper_mode == 3) {
        const ArcRadiusMetrics m = evaluate_3pt_arc_radius(ps, st.arc_x, x_lo, x_hi);
        if (m.valid) {
            Gdiplus::GraphicsState cs = g.Save();
            g.SetClip(Gdiplus::Rect(padL, curveTop, pW, curveH));

            const double xmin_a = (std::min)(m.px_um[0], (std::min)(m.px_um[1], m.px_um[2]));
            const double xmax_a = (std::max)(m.px_um[0], (std::max)(m.px_um[1], m.px_um[2]));
            const int upper_votes =
                (m.pz_um[0] >= m.cz_um ? 1 : -1) +
                (m.pz_um[1] >= m.cz_um ? 1 : -1) +
                (m.pz_um[2] >= m.cz_um ? 1 : -1);
            const double sgn = (upper_votes >= 0) ? 1.0 : -1.0;

            std::vector<Gdiplus::PointF> arc_pts;
            constexpr int kArcSegs = 48;
            arc_pts.reserve(kArcSegs + 1);
            const double arc_span = (std::max)(xmax_a - xmin_a, 1e-6);
            for (int i = 0; i <= kArcSegs; ++i) {
                const double x = xmin_a + (static_cast<double>(i) / kArcSegs) * arc_span;
                const double dx = x - m.cx_um;
                const double r2_diff = m.radius_um * m.radius_um - dx * dx;
                if (r2_diff >= 0.0) {
                    const double z = m.cz_um + sgn * std::sqrt(r2_diff);
                    arc_pts.push_back(Gdiplus::PointF(mx(x), my(z - mean)));
                }
            }
            if (arc_pts.size() >= 2) {
                Gdiplus::Pen p_arc(Gdiplus::Color(245, 220, 38, 104), 2.0f);
                g.DrawLines(&p_arc, arc_pts.data(), static_cast<INT>(arc_pts.size()));
            }

            Gdiplus::Pen p_ray(Gdiplus::Color(180, 220, 38, 104), 1.1f);
            p_ray.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_ray, mx(m.px_um[1]), my(m.pz_um[1] - mean), mx(m.cx_um), my(m.cz_um - mean));
            g.Restore(cs);
        }

        Gdiplus::Pen p_guide(Gdiplus::Color(145, 215, 48, 110), 1.0f);
        p_guide.SetDashStyle(Gdiplus::DashStyleDot);
        Gdiplus::SolidBrush br_anc(Gdiplus::Color(255, 255, 214, 40));
        Gdiplus::Pen p_anc(Gdiplus::Color(255, 178, 16, 72), 1.5f);
        const bool exp_cal = detail::is_exporting(st);
        for (int k = 0; k < 3; ++k) {
            const Gdiplus::REAL px = mx(m.px_um[k]);
            const Gdiplus::REAL pz = my(m.pz_um[k] - mean);
            g.DrawLine(&p_guide, px, static_cast<Gdiplus::REAL>(padT), px, static_cast<Gdiplus::REAL>(padT + pH));
            if (!exp_cal) {
                draw_top_handle_triangle(g, px, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 232, 48, 112));
            }
            g.FillEllipse(&br_anc, px - 5.0f, pz - 5.0f, 10.0f, 10.0f);
            g.DrawEllipse(&p_anc, px - 5.0f, pz - 5.0f, 10.0f, 10.0f);
        }

        wchar_t hud[128]{};
        if (m.valid) {
            std::swprintf(hud, 128,
                          m11::i18n::IsEnglish() ? L"Arc Radius R = %.1f µm | Dev %.2f µm" : L"圆弧半径 R = %.1f µm | 偏差 %.2f µm",
                          m.radius_um, m.max_dev_um);
        } else {
            std::swprintf(hud, 128, m11::i18n::IsEnglish() ? L"Arc Radius R = ∞ (Collinear)" : L"圆弧半径 R = ∞ (三点共线)");
        }
        draw_profile_hud_pill(g, padL, padT, pW, hud, Gdiplus::Color(235, 224, 52, 116));
    }
}

inline void draw_locked_reference_profile_overlay(
    Gdiplus::Graphics& g,
    int clipL,
    int clipT,
    int clipW,
    int clipH,
    double x_lo,
    double x_hi,
    double xmax_full,
    double ymin,
    double ymax,
    const CanvasViewState& st
) {
    if (!st.has_ref_profile || st.ref_profile_y.size() < 2 || clipW < 12 || clipH < 12) return;
    const double xspan = (std::max)(x_hi - x_lo, 1e-6);
    const double yspan = (std::max)(ymax - ymin, 1e-9);
    const size_t nref = st.ref_profile_y.size();
    const int n_draw = (std::min)(480, (std::max)(64, clipW));

    Gdiplus::GraphicsState cs = g.Save();
    g.SetClip(Gdiplus::Rect(clipL, clipT, clipW, clipH));
    const Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    std::vector<Gdiplus::PointF> pts;
    pts.reserve(static_cast<size_t>(n_draw));
    Gdiplus::Pen p_halo(Gdiplus::Color(150, 255, 255, 255), 2.5f);
    Gdiplus::Pen p_ref(Gdiplus::Color(235, 217, 119, 6), 1.6f); // #D97706 amber dashed
    p_ref.SetDashStyle(Gdiplus::DashStyleDash);

    auto flush_pts = [&]() {
        if (pts.size() >= 2) {
            g.DrawLines(&p_halo, pts.data(), static_cast<INT>(pts.size()));
            g.DrawLines(&p_ref, pts.data(), static_cast<INT>(pts.size()));
        }
        pts.clear();
    };

    for (int i = 0; i <= n_draw; ++i) {
        const double x_cur = x_lo + (static_cast<double>(i) / static_cast<double>(n_draw)) * xspan;
        const double u = (xmax_full > 1e-9) ? (std::clamp)(x_cur / xmax_full, 0.0, 1.0) : 0.0;
        const double fidx = u * static_cast<double>(nref - 1);
        const size_t i0 = static_cast<size_t>(std::floor(fidx));
        const size_t i1 = (std::min)(nref - 1, i0 + 1);
        const double frac = fidx - static_cast<double>(i0);
        const double v0 = st.ref_profile_y[i0];
        const double v1 = st.ref_profile_y[i1];
        if (std::isfinite(v0) && std::isfinite(v1)) {
            const double zv = (v0 * (1.0 - frac) + v1 * frac) - st.ref_mean_z;
            const Gdiplus::REAL px = static_cast<Gdiplus::REAL>(clipL + ((x_cur - x_lo) / xspan) * clipW);
            const Gdiplus::REAL py = static_cast<Gdiplus::REAL>(clipT + (1.0 - (zv - ymin) / yspan) * clipH);
            pts.push_back(Gdiplus::PointF(px, py));
        } else {
            flush_pts();
        }
    }
    flush_pts();
    g.SetSmoothingMode(prev_sm);
    g.Restore(cs);
}

inline void draw_locked_reference_pill(
    Gdiplus::Graphics& g,
    int padL,
    int padT,
    int pW,
    int track0Top,
    int track0H,
    bool is_bench,
    double cur_mean_z,
    double cur_ra_um,
    const CanvasViewState& st,
    const Gdiplus::RectF& cal_card_rc,
    const Gdiplus::RectF& cal_dx_rc
) {
    if (!st.has_ref_profile || st.ref_profile_y.size() < 2 || pW < 60) return;
    const double z_sc = detail::z_disp_scale(st);
    const wchar_t* zu = detail::z_disp_unit(st);
    const double eps_zero = st.display_z_in_nm ? 0.05 : 0.005;
    double dz = (cur_mean_z - st.ref_mean_z) * z_sc;
    double dra = (cur_ra_um - st.ref_ra_um) * z_sc;
    if (!std::isfinite(dz) || std::abs(dz) < eps_zero) dz = 0.0;
    if (!std::isfinite(dra) || std::abs(dra) < eps_zero) dra = 0.0;

    wchar_t full_txt[96]{}, short_txt[64]{};
    if (st.display_z_in_nm) {
        std::swprintf(full_txt, 96, L"Ref \x0394Z=%+.1f | \x0394Ra=%+.1f %ls", dz, dra, zu);
        std::swprintf(short_txt, 64, L"Ref \x0394Z=%+.0f \x0394Ra=%+.0f", dz, dra);
    } else {
        std::swprintf(full_txt, 96, L"Ref \x0394Z=%+.2f | \x0394Ra=%+.2f %ls", dz, dra, zu);
        std::swprintf(short_txt, 64, L"Ref \x0394Z=%+.1f \x0394Ra=%+.1f", dz, dra);
    }

    const Gdiplus::REAL left_min = is_bench ? static_cast<Gdiplus::REAL>(padL + 26) : static_cast<Gdiplus::REAL>(padL + 88);
    Gdiplus::REAL right_max = static_cast<Gdiplus::REAL>(padL + pW - 4);
    if (cal_card_rc.Width > 1.0f) {
        right_max = (std::min)(right_max, cal_card_rc.X - 8.0f);
    } else if (st.caliper_mode == 2 || st.caliper_mode == 3) {
        right_max = (std::min)(right_max, static_cast<Gdiplus::REAL>(padL) + static_cast<Gdiplus::REAL>(pW) * 0.48f);
    }

    Gdiplus::StringFormat sf_c;
    sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    const Gdiplus::REAL top_avail = (std::max)(20.0f, right_max - left_min);
    const wchar_t* chosen_txt = full_txt;
    Gdiplus::REAL chosen_pt = 6.6f;
    Gdiplus::REAL meas_w = 0.0f;
    bool fits_top = false;
    for (int pass = 0; pass < 2 && !fits_top; ++pass) {
        const wchar_t* cand = (pass == 0) ? full_txt : short_txt;
        for (Gdiplus::REAL pt = 6.6f; pt >= 5.15f; pt -= 0.25f) {
            const Gdiplus::Font& f_p = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
            Gdiplus::RectF b{};
            g.MeasureString(cand, -1, &f_p, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &b);
            if (b.Width + 10.0f <= top_avail) {
                chosen_txt = cand;
                chosen_pt = pt;
                meas_w = b.Width;
                fits_top = true;
                break;
            }
        }
    }

    Gdiplus::REAL pw = fits_top ? (meas_w + 10.0f) : (std::min)(static_cast<Gdiplus::REAL>(pW - 8), 118.0f);
    const Gdiplus::REAL ph = 14.0f;
    Gdiplus::REAL px = fits_top ? left_min : static_cast<Gdiplus::REAL>(padL + 4);
    Gdiplus::REAL py = fits_top ? static_cast<Gdiplus::REAL>(padT + 2)
                                : static_cast<Gdiplus::REAL>(track0Top + ((track0H >= 34) ? 3 : 2));
    if (!fits_top) {
        chosen_txt = short_txt;
        chosen_pt = 5.4f;
        const Gdiplus::Font& f_p = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(chosen_pt), Gdiplus::FontStyleBold);
        Gdiplus::RectF b{};
        g.MeasureString(chosen_txt, -1, &f_p, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &b);
        pw = (std::min)(static_cast<Gdiplus::REAL>(pW - 8), (std::max)(44.0f, b.Width + 10.0f));
    }

    auto overlaps = [&](const Gdiplus::RectF& r, Gdiplus::REAL margin) -> bool {
        if (r.Width <= 1.0f || r.Height <= 1.0f) return false;
        return !(px + pw + margin <= r.X || r.GetRight() + margin <= px ||
                 py + ph + margin <= r.Y || r.GetBottom() + margin <= py);
    };
    if (overlaps(cal_card_rc, 8.0f) || overlaps(cal_dx_rc, 8.0f)) {
        if (cal_card_rc.Width > 1.0f && cal_card_rc.X - 8.0f - pw >= static_cast<Gdiplus::REAL>(padL + 3)) {
            px = static_cast<Gdiplus::REAL>(padL + 4);
            if (overlaps(cal_dx_rc, 8.0f)) py = static_cast<Gdiplus::REAL>(padT + 2);
        } else if (cal_card_rc.Width > 1.0f) {
            py = cal_card_rc.GetBottom() + 6.0f;
            if (overlaps(cal_dx_rc, 8.0f)) py = cal_dx_rc.GetBottom() + 6.0f;
        }
    }

    Gdiplus::SolidBrush rbg(Gdiplus::Color(238, 255, 251, 235));
    Gdiplus::Pen rbd(Gdiplus::Color(235, 217, 119, 6), 1.1f);
    Gdiplus::SolidBrush rfg(Gdiplus::Color(255, 146, 64, 14));
    fill_round_rect(g, px, py, pw, ph, 4.0f, rbg, &rbd);
    const Gdiplus::Font& f_ref = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(chosen_pt), Gdiplus::FontStyleBold);
    g.DrawString(chosen_txt, -1, &f_ref, Gdiplus::RectF(px, py, pw, ph), &sf_c, &rfg);
}

} // namespace detail

namespace detail {

inline void draw_profile_zoom_btn(Gdiplus::Graphics& g, int zx, int zy, int zs, bool zoom_enabled) {
    Gdiplus::SolidBrush zbg(zoom_enabled ? Gdiplus::Color(225, 224, 242, 254) : Gdiplus::Color(215, 245, 248, 252));
    Gdiplus::Pen zpen(Gdiplus::Color(220, 28, 86, 138), 1.2f);
    g.FillRectangle(&zbg, zx, zy, zs, zs);
    g.DrawEllipse(&zpen, static_cast<Gdiplus::REAL>(zx + 3), static_cast<Gdiplus::REAL>(zy + 3), 8.0f, 8.0f);
    g.DrawLine(&zpen, static_cast<Gdiplus::REAL>(zx + 10), static_cast<Gdiplus::REAL>(zy + 10),
               static_cast<Gdiplus::REAL>(zx + 14), static_cast<Gdiplus::REAL>(zy + 14));
    g.DrawLine(&zpen, static_cast<Gdiplus::REAL>(zx + 5), static_cast<Gdiplus::REAL>(zy + 7),
               static_cast<Gdiplus::REAL>(zx + 9), static_cast<Gdiplus::REAL>(zy + 7));
    if (!zoom_enabled) {
        g.DrawLine(&zpen, static_cast<Gdiplus::REAL>(zx + 7), static_cast<Gdiplus::REAL>(zy + 5),
                   static_cast<Gdiplus::REAL>(zx + 7), static_cast<Gdiplus::REAL>(zy + 9));
    }
}

} // namespace detail

inline void render_vp_profile(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    RECT* out_local_plot_rc = nullptr,
    RECT* out_local_zoom_btn_rc = nullptr,
    const mt::StudiableGrid* pGrid = nullptr
) {
    if (out_local_plot_rc) *out_local_plot_rc = RECT{0, 0, 0, 0};
    if (out_local_zoom_btn_rc) *out_local_zoom_btn_rc = RECT{0, 0, 0, 0};
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const bool exp = detail::is_exporting(st);
    const auto& ps = res.prof_study;
    const bool bench = (st.layout_mode == 3);
    const int sel_cmp_hdr = (selected_override != -2) ? selected_override : st.selected_vp;
    const bool badge_visible = (!exp) && (!bench || sel_cmp_hdr == 2);
    if (bench) {
        const wchar_t* title = (title_override && title_override[0])
            ? title_override
            : m11::i18n::Tr(L"已提取的轮廓 1", L"Extracted Profile 1");
        const Gdiplus::Font& f_t = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(9.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush tbr(Gdiplus::Color(255, 24, 30, 38));
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        const Gdiplus::REAL tr_w = (std::max)(24.0f, static_cast<Gdiplus::REAL>(W) - (badge_visible ? 50.0f : 16.0f));
        g.DrawString(title, -1, &f_t, Gdiplus::RectF(8.0f, 6.0f, tr_w, 19.0f), &sf_c, &tbr);
    } else {
        const double z_sc = detail::z_disp_scale(st);
        const wchar_t* zu = detail::z_disp_unit(st);
        wchar_t badge[128]{};
        std::swprintf(badge, 128, L"Step=%ls %ls | Ra=%ls %ls",
                      fmt_num(ps.step_height_um * z_sc).c_str(), zu,
                      fmt_num(ps.cut_ra * z_sc).c_str(), zu);
        const wchar_t* title = (title_override && title_override[0])
            ? title_override
            : (m11::i18n::IsEnglish() ? m11::i18n::StudyFrameTitle(2, 0, true) : st.vp_titles[2].c_str());
        if (st.frame_title) draw_frame_header(g, W, title, badge);
    }

    auto draw_extra_cutlines_overlay = [&](int clipL, int clipT, int clipW, int clipH,
                                            double x_lo_v, double x_hi_v, double xmax_full_v,
                                            double ref_mean, double ymin_v, double ymax_v) {
        if (!pGrid || pGrid->empty() || st.extra_cutlines.empty() || xmax_full_v <= 1e-9) return;
        static const Gdiplus::ARGB kExtraCols[4] = {
            Gdiplus::Color::MakeARGB(235, 16, 163, 74),
            Gdiplus::Color::MakeARGB(235, 139, 92, 246),
            Gdiplus::Color::MakeARGB(235, 234, 88, 12),
            Gdiplus::Color::MakeARGB(235, 219, 39, 119)
        };
        const double xspan_v = (std::max)(x_hi_v - x_lo_v, 1e-6);
        const double yspan_v = (std::max)(ymax_v - ymin_v, 1e-9);
        const int n_smp = (std::max)(32, (std::min)(512, pGrid->nx));
        double grid_zmin = std::numeric_limits<double>::infinity();
        for (double gz : pGrid->z_um) {
            if (std::isfinite(gz) && gz < grid_zmin) grid_zmin = gz;
        }
        if (!std::isfinite(grid_zmin)) grid_zmin = 0.0;

        Gdiplus::GraphicsState cs = g.Save();
        g.SetClip(Gdiplus::Rect(clipL, clipT, clipW, clipH));
        for (size_t ci = 0; ci < st.extra_cutlines.size(); ++ci) {
            const auto& cl = st.extra_cutlines[ci];
            std::vector<Gdiplus::PointF> epts;
            epts.reserve(static_cast<size_t>(n_smp));
            Gdiplus::Pen p_ex(Gdiplus::Color(kExtraCols[ci % 4]), 1.35f);
            for (int si = 0; si < n_smp; ++si) {
                const double t = static_cast<double>(si) / static_cast<double>(n_smp - 1);
                const double xv = t * xmax_full_v;
                if (xv < x_lo_v - xspan_v * 0.05 || xv > x_hi_v + xspan_v * 0.05) continue;
                const double u = cl[0] + (cl[2] - cl[0]) * t;
                const double v = cl[1] + (cl[3] - cl[1]) * t;
                const double zv = mt::sample_surface_bilinear_zero_based_um(*pGrid, u, v, nullptr, nullptr, true) + grid_zmin;
                if (std::isfinite(zv)) {
                    const Gdiplus::REAL px = static_cast<Gdiplus::REAL>(clipL + ((xv - x_lo_v) / xspan_v) * clipW);
                    const Gdiplus::REAL py = static_cast<Gdiplus::REAL>(clipT + (1.0 - ((zv - ref_mean) - ymin_v) / yspan_v) * clipH);
                    epts.push_back(Gdiplus::PointF(px, py));
                } else if (epts.size() >= 2) {
                    g.DrawLines(&p_ex, epts.data(), static_cast<INT>(epts.size()));
                    epts.clear();
                } else {
                    epts.clear();
                }
            }
            if (epts.size() >= 2) {
                g.DrawLines(&p_ex, epts.data(), static_cast<INT>(epts.size()));
            }
        }
        g.Restore(cs);
    };

    if (bench && ps.x_um.size() >= 2 && ps.primary.size() == ps.x_um.size()) {
        const int padL = 56, padR = 38, padT = 38, padB = 29;
        const int pW = (std::max)(40, W - padL - padR);
        const int pH = (std::max)(40, H - padT - padB);
        if (out_local_plot_rc) *out_local_plot_rc = RECT{padL, padT, padL + pW, padT + pH};

        const double xmax_full = (std::max)(ps.x_um.back(), 1e-6);
        double x_lo = 0.0, x_hi = xmax_full;
        if (st.prof_zoom_enabled) {
            double zlo = (std::clamp)(st.prof_zoom_x0_um, 0.0, xmax_full);
            double zhi = (std::clamp)(st.prof_zoom_x1_um, 0.0, xmax_full);
            if (zhi > zlo + 1e-3) {
                x_lo = zlo;
                x_hi = zhi;
            }
        }
        const double xspan = (std::max)(x_hi - x_lo, 1e-6);

        double mean = 0.0;
        int vcnt = 0;
        for (double v : ps.primary) if (std::isfinite(v)) { mean += v; ++vcnt; }
        if (vcnt > 0) mean /= static_cast<double>(vcnt);

        double ymin = std::numeric_limits<double>::infinity();
        double ymax = -std::numeric_limits<double>::infinity();
        for (size_t i = 0; i < ps.x_um.size(); ++i) {
            if (ps.x_um[i] >= x_lo - 1e-6 && ps.x_um[i] <= x_hi + 1e-6 && std::isfinite(ps.primary[i])) {
                const double dv = ps.primary[i] - mean;
                if (dv < ymin) ymin = dv;
                if (dv > ymax) ymax = dv;
            }
        }
        if (!std::isfinite(ymin)) { ymin = -10.0; ymax = 10.0; }
        double yspan = ymax - ymin;
        if (yspan < 1e-6) { ymin -= 1.0; ymax += 1.0; }
        else { ymin -= 0.08 * yspan; ymax += 0.08 * yspan; }
        if (st.runtime_axis_active && st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12) {
            ymin = st.runtime_axis_z_min;
            ymax = st.runtime_axis_z_max;
        }

        auto mx = [&](double x) { return static_cast<Gdiplus::REAL>(padL + ((x - x_lo) / xspan) * pW); };
        auto my = [&](double dv) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (dv - ymin) / (ymax - ymin)) * pH); };

        const double x_sc = detail::xy_disp_scale(xmax_full);
        const wchar_t* xu = detail::xy_disp_unit(xmax_full);
        const double disp_xlo = x_lo * x_sc;
        const double disp_xhi = x_hi * x_sc;
        const double disp_xspan = (std::max)(disp_xhi - disp_xlo, 1e-9);
        const double z_sc = detail::z_disp_scale(st);
        const double disp_ymin = ymin * z_sc;
        const double disp_ymax = ymax * z_sc;
        const double disp_yspan = (std::max)(disp_ymax - disp_ymin, 1e-9);

        const int max_ticks = st.runtime_axis_active
            ? (std::clamp)(st.runtime_axis_xy_ticks, 2, 20)
            : (std::max)(2, pW / 54);
        const int max_yticks = (std::max)(2, pH / 32);
        const double xtick = (std::max)(1e-9, detail::nice_tick_125(disp_xspan, max_ticks));
        const double ytick_disp = (std::max)(1e-9, detail::nice_tick_125(disp_yspan, max_yticks));

        Gdiplus::Pen p_grid(Gdiplus::Color(110, 185, 195, 206), 1.0f);
        p_grid.SetDashStyle(Gdiplus::DashStyleDot);
        Gdiplus::Pen p_axis(Gdiplus::Color(255, 22, 26, 32), 1.0f);
        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(8.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 22, 26, 32));
        Gdiplus::StringFormat sf_c, sf_r, sf_u;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_u.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_u.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

        Gdiplus::REAL last_lbl_right = -1e6f;
        const Gdiplus::REAL x_lbl_max_right = static_cast<Gdiplus::REAL>(padL + pW + 2);
        const int kx_start = static_cast<int>(std::ceil(disp_xlo / xtick - 1e-6));
        const int kx_end = (std::min)(kx_start + 64, static_cast<int>(std::floor(disp_xhi / xtick + 1e-6)));
        for (int kx = kx_start; kx <= kx_end; ++kx) {
            const double xv_disp = static_cast<double>(kx) * xtick;
            const double xv_um = xv_disp / x_sc;
            const Gdiplus::REAL px = mx(xv_um);
            g.DrawLine(&p_grid, px, static_cast<Gdiplus::REAL>(padT), px, static_cast<Gdiplus::REAL>(padT + pH));
            g.DrawLine(&p_axis, px, static_cast<Gdiplus::REAL>(padT), px, static_cast<Gdiplus::REAL>(padT - 4));
            g.DrawLine(&p_axis, px, static_cast<Gdiplus::REAL>(padT + pH), px, static_cast<Gdiplus::REAL>(padT + pH + 4));
            const std::wstring xb = m11::lut::detail::fmt_tick_lut(xv_disp, xtick);
            const Gdiplus::REAL mw = (std::max)(14.0f, static_cast<Gdiplus::REAL>(xb.size()) * 6.4f + 4.0f);
            const Gdiplus::REAL lx = px - mw * 0.5f;
            const Gdiplus::REAL rx = px + mw * 0.5f;
            if (lx >= last_lbl_right + 4.0f && rx <= x_lbl_max_right) {
                g.DrawString(xb.c_str(), -1, &f_ax,
                             Gdiplus::RectF(lx - 4.0f, static_cast<Gdiplus::REAL>(padT + pH + 5), mw + 8.0f, 20.0f),
                             &sf_c, &br_ink);
                last_lbl_right = rx;
            }
        }
        // Minor X ticks pointing outside top & bottom
        const double xminor = xtick * 0.25;
        const int kxm_start = static_cast<int>(std::ceil(disp_xlo / xminor - 1e-6));
        const int kxm_end = (std::min)(kxm_start + 200, static_cast<int>(std::floor(disp_xhi / xminor + 1e-6)));
        for (int km = kxm_start; km <= kxm_end; ++km) {
            const Gdiplus::REAL px = mx((static_cast<double>(km) * xminor) / x_sc);
            g.DrawLine(&p_axis, px, static_cast<Gdiplus::REAL>(padT), px, static_cast<Gdiplus::REAL>(padT - 2));
            g.DrawLine(&p_axis, px, static_cast<Gdiplus::REAL>(padT + pH), px, static_cast<Gdiplus::REAL>(padT + pH + 2));
        }

        Gdiplus::REAL last_y_lbl_bottom = -1e6f;
        const int ky_start = static_cast<int>(std::ceil(disp_ymin / ytick_disp - 1e-6));
        const int ky_end = (std::min)(ky_start + 64, static_cast<int>(std::floor(disp_ymax / ytick_disp + 1e-6)));
        for (int ky = ky_start; ky <= ky_end; ++ky) {
            const double yv_disp = static_cast<double>(ky) * ytick_disp;
            const Gdiplus::REAL py = my(yv_disp / z_sc);
            g.DrawLine(&p_grid, static_cast<Gdiplus::REAL>(padL), py, static_cast<Gdiplus::REAL>(padL + pW), py);
            g.DrawLine(&p_axis, static_cast<Gdiplus::REAL>(padL - 4), py, static_cast<Gdiplus::REAL>(padL), py);
            g.DrawLine(&p_axis, static_cast<Gdiplus::REAL>(padL + pW), py, static_cast<Gdiplus::REAL>(padL + pW + 4), py);
            if (last_y_lbl_bottom < -1e5f || std::abs(py - last_y_lbl_bottom) >= 15.0f) {
                detail::draw_left_axis_text(g, f_ax, br_ink, m11::lut::detail::fmt_tick_lut(yv_disp, ytick_disp).c_str(), padL, py - 10.0f, 20.0f);
                last_y_lbl_bottom = py;
            }
        }

        // Clipped profile polyline + optional 0-baseline
        {
            Gdiplus::GraphicsState psave = g.Save();
            g.SetClip(Gdiplus::Rect(padL, padT, pW, pH));
            if (ymin <= 0.0 && ymax >= 0.0) {
                const Gdiplus::REAL y0_px = my(0.0);
                g.DrawLine(&p_axis, static_cast<Gdiplus::REAL>(padL), y0_px, static_cast<Gdiplus::REAL>(padL + pW), y0_px);
            }
            std::vector<Gdiplus::PointF> pts;
            pts.reserve(ps.x_um.size());
            for (size_t i = 0; i < ps.x_um.size(); ++i) {
                if (ps.x_um[i] >= x_lo - xspan * 0.05 && ps.x_um[i] <= x_hi + xspan * 0.05 && std::isfinite(ps.primary[i])) {
                    pts.push_back(Gdiplus::PointF(mx(ps.x_um[i]), my(ps.primary[i] - mean)));
                }
            }
            if (pts.size() >= 2) {
                Gdiplus::Pen p_prof(Gdiplus::Color(255, 38, 118, 210), 1.4f);
                g.DrawLines(&p_prof, pts.data(), static_cast<INT>(pts.size()));
            }

            if (st.cursor_active) {
                const double cdx = st.cut_x1 - st.cut_x0;
                const double cdy = st.cut_y1 - st.cut_y0;
                const double denom = cdx * cdx + cdy * cdy;
                if (denom > 1e-8) {
                    const double t_proj = ((st.cursor_norm_x - st.cut_x0) * cdx + (st.cursor_norm_y - st.cut_y0) * cdy) / denom;
                    const double x_cur = (std::clamp)(t_proj, 0.0, 1.0) * xmax_full;
                    if (x_cur >= x_lo && x_cur <= x_hi) {
                        Gdiplus::Pen p_cur(Gdiplus::Color(220, 20, 24, 30), 1.1f);
                        p_cur.SetDashStyle(Gdiplus::DashStyleDash);
                        const Gdiplus::REAL cxp = mx(x_cur);
                        g.DrawLine(&p_cur, cxp, static_cast<Gdiplus::REAL>(padT), cxp, static_cast<Gdiplus::REAL>(padT + pH));
                    }
                }
            }
            g.Restore(psave);
        }
        draw_extra_cutlines_overlay(padL, padT, pW, pH, x_lo, x_hi, xmax_full, mean, ymin, ymax);
        detail::draw_locked_reference_profile_overlay(g, padL, padT, pW, pH, x_lo, x_hi, xmax_full, ymin, ymax, st);

        // Box border + solid outward arrowheads on Y-top and y=0 baseline (or X-right bottom)
        g.DrawRectangle(&p_axis, padL, padT, pW, pH);
        Gdiplus::Pen p_arrow(Gdiplus::Color(255, 20, 24, 30), 1.2f);
        Gdiplus::AdjustableArrowCap acap(5.5f, 4.2f, TRUE);
        p_arrow.SetCustomEndCap(&acap);
        g.DrawLine(&p_arrow, static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT + 2),
                   static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT - 15));
        if (ymin <= 0.0 && ymax >= 0.0) {
            const Gdiplus::REAL y0_px = my(0.0);
            g.DrawLine(&p_arrow, static_cast<Gdiplus::REAL>(padL + pW - 2), y0_px,
                       static_cast<Gdiplus::REAL>(padL + pW + 16), y0_px);
        } else {
            g.DrawLine(&p_arrow, static_cast<Gdiplus::REAL>(padL + pW - 2), static_cast<Gdiplus::REAL>(padT + pH),
                       static_cast<Gdiplus::REAL>(padL + pW + 16), static_cast<Gdiplus::REAL>(padT + pH));
        }
        g.DrawString(detail::z_disp_unit(st), -1, &f_ax, Gdiplus::RectF(2.0f, static_cast<Gdiplus::REAL>(padT - 21), static_cast<Gdiplus::REAL>(padL - 8), 20.0f), &sf_r, &br_ink);
        g.DrawString(xu, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + pW + 8), static_cast<Gdiplus::REAL>(padT + pH + 5), 28.0f, 20.0f), &sf_u, &br_ink);

        Gdiplus::RectF cal_card_rc{}, cal_dx_rc{};
        detail::render_profile_calipers_overlay(
            g, padL, padT, pW, pH, padT, pH, x_lo, x_hi, mean, ymin, ymax, st, ps, &cal_card_rc, &cal_dx_rc
        );
        detail::draw_locked_reference_pill(
            g, padL, padT, pW, padT, pH, true, mean, ps.cut_ra, st, cal_card_rc, cal_dx_rc
        );

        // Top-left clickable magnifier zoom toggle button: hit rect always recorded (!exp); rendered in base only when zoom enabled (hover overlay adds it otherwise)
        if (!exp) {
            const int zx = padL + 4, zy = padT + 4, zs = 17;
            if (out_local_zoom_btn_rc) *out_local_zoom_btn_rc = RECT{zx, zy, zx + zs, zy + zs};
            if (st.prof_zoom_enabled) {
                detail::draw_profile_zoom_btn(g, zx, zy, zs, true);
            }
        }
    } else if (ps.x_um.size() >= 2) {
        const int padL = 66, padR = 16, padT = 50;
        const int footerH = 20;
        const int bottomClear = 4;
        const int availH = (std::max)(48, H - padT - bottomClear - footerH);
        const int pW = (std::max)(20, W - padL - padR);
        if (out_local_plot_rc) *out_local_plot_rc = RECT{padL, padT, padL + pW, padT + availH};
        double xmax = (std::max)(ps.x_um.back(), 1e-9);
        auto mx = [&](double x) { return static_cast<Gdiplus::REAL>(padL + (x / xmax) * pW); };

        struct TrackSpec {
            const wchar_t* tag;
            const std::vector<double>* arr;
            COLORREF col;
            bool enabled;
            bool show_step;
        };
        TrackSpec specs[3] = {
            {m11::i18n::Tr(L"P 原始轮廓", L"P Primary"),   &ps.primary,   RGB(14, 120, 195), st.band_p, true},
            {m11::i18n::Tr(L"W 波纹轮廓", L"W Waviness"),  &ps.waviness,  RGB(217, 119,  6), st.band_w, false},
            {m11::i18n::Tr(L"R 粗糙轮廓", L"R Roughness"), &ps.roughness, RGB(22, 145, 65),  st.band_r, false},
        };
        std::vector<const TrackSpec*> active_tracks;
        for (const auto& s : specs) if (s.enabled && !s.arr->empty()) active_tracks.push_back(&s);
        if (active_tracks.empty()) active_tracks.push_back(&specs[0]);

        int nt = static_cast<int>(active_tracks.size());
        const int gap = (availH >= 130) ? 10 : 6;
        int trackH = (std::max)(18, (availH - gap * (nt - 1)) / nt);
        const int tagH = (trackH < 36) ? 15 : 18;
        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(8.5f), Gdiplus::FontStyleRegular);
        const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.2f), Gdiplus::FontStyleBold);
        Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 60, 75, 90));
        Gdiplus::Pen p_grid(Gdiplus::Color(255, 175, 192, 206));
        Gdiplus::StringFormat sf_ax;
        sf_ax.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_ax.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        Gdiplus::StringFormat sf_tag;
        sf_tag.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_tag.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_tag.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

        const int track0_plotTop = padT + tagH;
        const int track0_plotH = (std::max)(10, trackH - tagH - 2);
        double track0_mean = 0.0, track0_ymin = -1.0, track0_ymax = 1.0;
        for (int t_idx = 0; t_idx < nt; ++t_idx) {
            const TrackSpec* ts = active_tracks[static_cast<size_t>(t_idx)];
            int tTop = padT + t_idx * (trackH + gap);
            const int plotTop = tTop + tagH;
            const int plotH = (std::max)(10, trackH - tagH - 2);
            const auto& arr = *(ts->arr);
            if (arr.size() < 2) continue;

            double mean = 0.0;
            int vcnt = 0;
            for (double v : arr) if (std::isfinite(v)) { mean += v; ++vcnt; }
            if (vcnt > 0) mean /= static_cast<double>(vcnt);
            double ymin = std::numeric_limits<double>::infinity();
            double ymax = -std::numeric_limits<double>::infinity();
            for (double v : arr) {
                if (std::isfinite(v)) {
                    double dv = v - mean;
                    if (dv < ymin) ymin = dv;
                    if (dv > ymax) ymax = dv;
                }
            }
            if (!std::isfinite(ymin)) { ymin = -1.0; ymax = 1.0; }
            double span = ymax - ymin;
            if (span < 1e-9) { ymin -= 0.5; ymax += 0.5; }
            else { ymin -= 0.08 * span; ymax += 0.08 * span; }
            if (t_idx == 0) {
                if (st.runtime_axis_active && st.runtime_axis_z_max > st.runtime_axis_z_min + 1e-12) {
                    ymin = st.runtime_axis_z_min;
                    ymax = st.runtime_axis_z_max;
                }
                track0_mean = mean;
                track0_ymin = ymin;
                track0_ymax = ymax;
            }
            auto my = [&](double dv) {
                return static_cast<Gdiplus::REAL>(plotTop + (1.0 - (dv - ymin) / (ymax - ymin)) * plotH);
            };

            const Gdiplus::SmoothingMode tr_sm = g.GetSmoothingMode();
            g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
            if (ts->show_step) {
                Gdiplus::REAL x1p = mx(ps.x1_um), x2p = mx(ps.x2_um);
                Gdiplus::SolidBrush br_step(Gdiplus::Color(28, 242, 169, 0));
                g.FillRectangle(&br_step, x1p, static_cast<Gdiplus::REAL>(plotTop),
                                (std::max)(1.0f, x2p - x1p), static_cast<Gdiplus::REAL>(plotH));
                Gdiplus::Pen p_step(Gdiplus::Color(175, 217, 119, 6), 1.0f);
                p_step.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawLine(&p_step, x1p, static_cast<Gdiplus::REAL>(plotTop), x1p, static_cast<Gdiplus::REAL>(plotTop + plotH));
                g.DrawLine(&p_step, x2p, static_cast<Gdiplus::REAL>(plotTop), x2p, static_cast<Gdiplus::REAL>(plotTop + plotH));
            }
            Gdiplus::REAL y0 = my(0.0);
            Gdiplus::Pen p_zero(Gdiplus::Color(150, 175, 192, 206), 1.0f);
            p_zero.SetDashStyle(Gdiplus::DashStyleDot);
            g.DrawLine(&p_zero, static_cast<Gdiplus::REAL>(padL), y0, static_cast<Gdiplus::REAL>(padL + pW), y0);

            g.DrawRectangle(&p_grid, padL, tTop, pW, trackH);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

            Gdiplus::Pen pen(gdi_col(ts->col), 1.45f);
            size_t step = (std::max<size_t>)(1, arr.size() / 240);
            thread_local std::vector<Gdiplus::PointF> tl_prof_pts;
            tl_prof_pts.clear();
            size_t npts = (std::min)(arr.size(), ps.x_um.size());
            {
                Gdiplus::GraphicsState tcs = g.Save();
                g.SetClip(Gdiplus::Rect(padL, plotTop, pW, plotH));
                for (size_t i = 0; i < npts; i += step) {
                    if (std::isfinite(arr[i])) {
                        tl_prof_pts.push_back(Gdiplus::PointF(mx(ps.x_um[i]), my(arr[i] - mean)));
                    } else if (tl_prof_pts.size() >= 2) {
                        g.DrawLines(&pen, tl_prof_pts.data(), static_cast<INT>(tl_prof_pts.size()));
                        tl_prof_pts.clear();
                    } else {
                        tl_prof_pts.clear();
                    }
                }
                if (tl_prof_pts.size() >= 2) g.DrawLines(&pen, tl_prof_pts.data(), static_cast<INT>(tl_prof_pts.size()));
                g.Restore(tcs);
            }
            if (t_idx == 0) {
                draw_extra_cutlines_overlay(padL, plotTop, pW, plotH, 0.0, xmax, xmax, mean, ymin, ymax);
                detail::draw_locked_reference_profile_overlay(g, padL, plotTop, pW, plotH, 0.0, xmax, xmax, ymin, ymax, st);
            }

            // Semi-transparent white capsule badge behind P/W/R label (prevents peak overlap)
            {
                Gdiplus::REAL tag_est_w = 0.0f;
                for (const wchar_t* pc = ts->tag; pc && *pc; ++pc) {
                    tag_est_w += (*pc > 0x7Fu) ? 11.6f : 6.4f;
                }
                const Gdiplus::REAL px0 = static_cast<Gdiplus::REAL>(padL + 4);
                const Gdiplus::REAL py0 = static_cast<Gdiplus::REAL>(tTop + 2);
                const Gdiplus::REAL pw_pill = (std::min)(static_cast<Gdiplus::REAL>(pW - 8), (std::max)(52.0f, tag_est_w + 12.0f));
                const Gdiplus::REAL ph_pill = 15.5f;
                g.SetSmoothingMode(Gdiplus::SmoothingModeHighSpeed);
                Gdiplus::SolidBrush pill_bg(Gdiplus::Color(225, 255, 255, 255));
                Gdiplus::Pen pill_bd(gdi_col(ts->col, 170), 0.9f);
                g.FillRectangle(&pill_bg, px0, py0, pw_pill, ph_pill);
                g.DrawRectangle(&pill_bd, px0, py0, pw_pill, ph_pill);
                Gdiplus::SolidBrush br_tag(gdi_col(ts->col));
                g.DrawString(ts->tag, -1, &f_tag, Gdiplus::RectF(px0, py0, pw_pill, ph_pill), &sf_tag, &br_tag);
            }
            g.SetSmoothingMode(tr_sm);
            const double z_sc = detail::z_disp_scale(st);
            if (t_idx == 0) {
                detail::draw_left_axis_text(g, f_ax, br_dim, detail::z_disp_unit(st), padL, static_cast<Gdiplus::REAL>(padT - 4), 13.0f);
            }
            detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(ymax * z_sc).c_str(), padL, static_cast<Gdiplus::REAL>(plotTop - 2), 14.0f);
            detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(ymin * z_sc).c_str(), padL, static_cast<Gdiplus::REAL>(plotTop + plotH - 12), 14.0f);
        }

        Gdiplus::RectF cal_card_rc{}, cal_dx_rc{};
        detail::render_profile_calipers_overlay(
            g, padL, padT, pW, availH, track0_plotTop, track0_plotH, 0.0, xmax, track0_mean, track0_ymin, track0_ymax, st, ps, &cal_card_rc, &cal_dx_rc
        );
        detail::draw_locked_reference_pill(
            g, padL, padT, pW, track0_plotTop, track0_plotH, false, track0_mean, ps.cut_ra, st, cal_card_rc, cal_dx_rc
        );

        const double x_sc_nb = detail::xy_disp_scale(xmax);
        wchar_t xrng[96]{};
        std::swprintf(xrng, 96, m11::i18n::IsEnglish() ? L"X: 0..%ls %ls (Step %.0f%%-%.0f%%)" : L"X: 0..%ls %ls (台阶 %.0f%%-%.0f%%)",
                      fmt_axis(xmax * x_sc_nb).c_str(), detail::xy_disp_unit(xmax), st.step_x1 * 100.0, st.step_x2 * 100.0);
        Gdiplus::StringFormat sf_ftr;
        sf_ftr.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_ftr.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_ftr.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        const int ftrTop = (std::max)(padT + availH, H - footerH - 2);
        const int ftrH = (std::max)(12, (H - bottomClear) - ftrTop);
        g.DrawString(xrng, -1, &f_ax,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(ftrTop),
                                    static_cast<Gdiplus::REAL>(pW), static_cast<Gdiplus::REAL>(ftrH)),
                     &sf_ftr, &br_dim);
    }

    const int sel_cmp = exp ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
    const int badge_num = (badge_override > 0) ? badge_override : 3;
    draw_reserve_selection_chrome(g, W, H, 2, sel_cmp, badge_num, st.frame_border, bench, exp);
}

inline void paint_vp_profile(
    HDC hdc_in,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res
) {
    detail::paint_double_buffered(hdc_in, W, H, [&](Gdiplus::Graphics& g) {
        render_vp_profile(g, W, H, st, res);
    });
}

// ============================================================================
// 8. Study Frame [4]: Abbott 承载率曲线 / FFT PSD / 颗粒与孔洞分割
// ============================================================================

inline void render_vp_study(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    int study_submode_override = -1
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const bool exp = detail::is_exporting(st);
    const bool bench = (st.layout_mode == 3);
    const int sm = (study_submode_override >= 0) ? study_submode_override : st.study_mode;
    const int padL = bench ? 54 : 68, padR = bench ? 42 : 16, padT = bench ? ((sm == 0) ? 70 : 63) : 62, padB = bench ? ((sm == 0) ? 54 : 36) : 18;
    const int pW = (std::max)(20, W - padL - padR);
    const int pH = (std::max)(20, H - padT - padB);
    const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(bench ? 8.5f : 8.8f), Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 36, 46, 58));

    if (sm == 0) {
        const auto& ab = res.abbott_study;
        const double z_sc = detail::z_disp_scale(st);
        const wchar_t* zu = detail::z_disp_unit(st);
        if (bench) {
            const wchar_t* title = (title_override && title_override[0])
                ? title_override
                : m11::i18n::Tr(L"柱状图与 Abbott 曲线", L"Histogram & Abbott Curve");
            const int sel_cmp_hdr = (selected_override != -2) ? selected_override : st.selected_vp;
            const bool badge_visible = (!exp) && (sel_cmp_hdr == 3);
            const Gdiplus::Font& f_t = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(9.5f), Gdiplus::FontStyleRegular);
            Gdiplus::SolidBrush tbr(Gdiplus::Color(255, 24, 30, 38));
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
            const Gdiplus::REAL tr_w = (std::max)(24.0f, static_cast<Gdiplus::REAL>(W) - (badge_visible ? 50.0f : 16.0f));
            g.DrawString(title, -1, &f_t, Gdiplus::RectF(8.0f, 4.0f, tr_w, 20.0f), &sf_c, &tbr);
            const Gdiplus::Font& f_zh = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.6f), Gdiplus::FontStyleRegular);
            g.DrawString(m11::i18n::Tr(L"材料比率", L"Material Ratio"), -1, &f_zh,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL), 24.0f, static_cast<Gdiplus::REAL>(pW), 18.0f), &sf_c, &br_dim);
            g.DrawString(m11::i18n::Tr(L"频率", L"Frequency"), -1, &f_zh,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT + pH + 27), static_cast<Gdiplus::REAL>(pW), 20.0f), &sf_c, &br_dim);
        } else {
            wchar_t badge[96]{};
            std::swprintf(badge, 96, L"Sk=%ls %ls Mr1=%.1f%% Mr2=%.1f%%", fmt_num(ab.sk * z_sc).c_str(), zu, ab.mr1, ab.mr2);
            const wchar_t* title = (title_override && title_override[0]) ? title_override : m11::i18n::StudyFrameTitle(3, 0);
            if (st.frame_title) draw_frame_header(g, W, title, badge);
        }
        if (!ab.mr_pct.empty()) {
            if (bench) {
                const double h_zero = ab.heights_um.back();
                const double h_span = (std::max)(ab.heights_um.front() - h_zero, 1e-6);
                auto mx_mr = [&](double mr) { return static_cast<Gdiplus::REAL>(padL + (mr / 100.0) * pW); };
                auto my_zb = [&](double hz) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)(hz / h_span, 0.0, 1.0)) * pH); };

                int sum_c = 0, max_c = 1;
                for (int c : ab.hist_counts) { sum_c += c; max_c = (std::max)(max_c, c); }
                const double raw_max_pct = (sum_c > 0) ? (100.0 * static_cast<double>(max_c) / static_cast<double>(sum_c)) : 15.0;
                const double freq_max = (raw_max_pct <= 22.0) ? 15.0 : std::ceil(raw_max_pct / 5.0) * 5.0;

                const double h_disp = h_span * z_sc;
                const double zstep_disp = (std::max)(1e-9, detail::nice_tick_125(h_disp, 5));
                const double zminor_disp = zstep_disp * 0.2;
                Gdiplus::Pen p_grid(Gdiplus::Color(95, 180, 192, 204), 1.0f);
                p_grid.SetDashStyle(Gdiplus::DashStyleDot);
                Gdiplus::Pen p_box(Gdiplus::Color(255, 35, 45, 55), 1.0f);
                Gdiplus::StringFormat sf_r, sf_c, sf_u;
                sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
                sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
                sf_u.SetAlignment(Gdiplus::StringAlignmentNear);
                sf_u.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

                const int kz_max = (std::min)(64, static_cast<int>(std::floor(h_disp / zstep_disp + 1e-6)));
                Gdiplus::REAL last_ab_yy = 1e6f;
                for (int kz = 0; kz <= kz_max; ++kz) {
                    const double zv_disp = static_cast<double>(kz) * zstep_disp;
                    const Gdiplus::REAL yy = my_zb(zv_disp / z_sc);
                    g.DrawLine(&p_grid, static_cast<Gdiplus::REAL>(padL), yy, static_cast<Gdiplus::REAL>(padL + pW), yy);
                    g.DrawLine(&p_box, static_cast<Gdiplus::REAL>(padL - 4), yy, static_cast<Gdiplus::REAL>(padL), yy);
                    if (last_ab_yy > 1e5f || std::abs(yy - last_ab_yy) >= 15.0f) {
                        detail::draw_left_axis_text(g, f_ax, br_dim, m11::lut::detail::fmt_tick_lut(zv_disp, zstep_disp).c_str(), padL, yy - 10.0f, 20.0f);
                        last_ab_yy = yy;
                    }
                    for (int m = 1; m <= 4; ++m) {
                        const double mv_disp = zv_disp + static_cast<double>(m) * zminor_disp;
                        if (mv_disp > h_disp + 1e-6) break;
                        const Gdiplus::REAL myy = my_zb(mv_disp / z_sc);
                        g.DrawLine(&p_box, static_cast<Gdiplus::REAL>(padL - 2), myy, static_cast<Gdiplus::REAL>(padL), myy);
                    }
                }
                detail::draw_left_axis_text(g, f_ax, br_dim, zu, padL - 8, static_cast<Gdiplus::REAL>(padT - 24), 20.0f);

                Gdiplus::SolidBrush br_hist(Gdiplus::Color(225, 91, 164, 229));
                Gdiplus::Pen p_hbar(Gdiplus::Color(240, 26, 62, 98), 0.9f);
                const Gdiplus::REAL barH = (std::max)(2.5f, static_cast<Gdiplus::REAL>(pH) / (std::max<size_t>)(1, ab.hist_counts.size()) - 0.5f);
                for (size_t i = 0; i < ab.hist_counts.size(); ++i) {
                    const double pct = (sum_c > 0) ? (100.0 * static_cast<double>(ab.hist_counts[i]) / static_cast<double>(sum_c)) : 0.0;
                    const Gdiplus::REAL y = my_zb(ab.hist_centers[i] - h_zero);
                    const Gdiplus::REAL bw = static_cast<Gdiplus::REAL>((std::clamp)(pct / freq_max, 0.0, 1.0) * pW);
                    if (bw > 0.5f) {
                        g.FillRectangle(&br_hist, static_cast<Gdiplus::REAL>(padL), y - barH * 0.5f, bw, barH);
                        g.DrawRectangle(&p_hbar, static_cast<Gdiplus::REAL>(padL), y - barH * 0.5f, bw, barH);
                    }
                }

                Gdiplus::Pen p_ab(Gdiplus::Color(245, 214, 39, 40), 1.5f);
                std::vector<Gdiplus::PointF> pts(ab.mr_pct.size());
                for (size_t i = 0; i < ab.mr_pct.size(); ++i) {
                    pts[i] = Gdiplus::PointF(mx_mr(ab.mr_pct[i]), my_zb(ab.heights_um[i] - h_zero));
                }
                g.DrawLines(&p_ab, pts.data(), static_cast<INT>(pts.size()));
                g.DrawRectangle(&p_box, padL, padT, pW, pH);

                // Top X axis: 材料比率 0..100 %
                for (int t = 0; t <= 10; ++t) {
                    const int tx = padL + t * pW / 10;
                    g.DrawLine(&p_box, tx, padT, tx, padT - ((t % 2 == 0) ? 4 : 2));
                    if (t % 2 == 0) {
                        wchar_t tb[16]{};
                        std::swprintf(tb, 16, L"%d", t * 10);
                        g.DrawString(tb, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx - 22), static_cast<Gdiplus::REAL>(padT - 24), 44.0f, 20.0f), &sf_c, &br_dim);
                    }
                }
                g.DrawString(L"%", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + pW + 17), static_cast<Gdiplus::REAL>(padT - 24), 24.0f, 20.0f), &sf_u, &br_dim);

                // Bottom X axis: 频率 0..15 %
                const int n_int = (freq_max > 16.0) ? 4 : 3;
                for (int t = 0; t <= n_int; ++t) {
                    const double fv = (freq_max / static_cast<double>(n_int)) * t;
                    const int tx = padL + static_cast<int>(std::lround((fv / freq_max) * pW));
                    g.DrawLine(&p_box, tx, padT + pH, tx, padT + pH + 4);
                    wchar_t fb[16]{};
                    std::swprintf(fb, 16, L"%.0f", fv);
                    g.DrawString(fb, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx - 18), static_cast<Gdiplus::REAL>(padT + pH + 5), 36.0f, 20.0f), &sf_c, &br_dim);
                }
                g.DrawString(L"%", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + pW + 18), static_cast<Gdiplus::REAL>(padT + pH + 5), 24.0f, 20.0f), &sf_u, &br_dim);
            } else {
                double hmin = (std::min)(ab.heights_um.back(), ab.h_bot);
                double hmax = (std::max)(ab.heights_um.front(), ab.h_top);
                double span = (std::max)(hmax - hmin, 1e-12);
                auto mx = [&](double mr) { return static_cast<Gdiplus::REAL>(padL + (mr / 100.0) * pW); };
                auto my = [&](double h) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (h - hmin) / span) * pH); };

                int max_c = 1;
                for (int c : ab.hist_counts) max_c = (std::max)(max_c, c);
                Gdiplus::SolidBrush br_hist(Gdiplus::Color(210, 82, 168, 245));
                Gdiplus::Pen p_hbar(Gdiplus::Color(235, 35, 78, 125), 0.9f);
                Gdiplus::REAL barH = (std::max)(3.0f, static_cast<Gdiplus::REAL>(pH) / (std::max<size_t>)(1, ab.hist_counts.size()) - 1.0f);
                for (size_t i = 0; i < ab.hist_counts.size(); ++i) {
                    Gdiplus::REAL y = my(ab.hist_centers[i]);
                    Gdiplus::REAL bw = static_cast<Gdiplus::REAL>(ab.hist_counts[i]) / max_c * (pW * 0.42f);
                    g.FillRectangle(&br_hist, static_cast<Gdiplus::REAL>(padL), y - barH * 0.5f, bw, barH);
                    g.DrawRectangle(&p_hbar, static_cast<Gdiplus::REAL>(padL), y - barH * 0.5f, bw, barH);
                }

                Gdiplus::Pen p_core(Gdiplus::Color(160, 217, 119, 6), 1.0f);
                p_core.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawLine(&p_core, static_cast<Gdiplus::REAL>(padL), my(ab.h_top), static_cast<Gdiplus::REAL>(padL + pW), my(ab.h_top));
                g.DrawLine(&p_core, static_cast<Gdiplus::REAL>(padL), my(ab.h_bot), static_cast<Gdiplus::REAL>(padL + pW), my(ab.h_bot));

                Gdiplus::Pen p_sec(Gdiplus::Color(230, 40, 120, 195), 1.5f);
                g.DrawLine(&p_sec, mx(0.0), my(ab.h_top), mx(100.0), my(ab.h_bot));

                Gdiplus::Pen p_ab(Gdiplus::Color(245, 220, 38, 38), 1.8f);
                std::vector<Gdiplus::PointF> pts(ab.mr_pct.size());
                for (size_t i = 0; i < ab.mr_pct.size(); ++i) pts[i] = Gdiplus::PointF(mx(ab.mr_pct[i]), my(ab.heights_um[i]));
                g.DrawLines(&p_ab, pts.data(), static_cast<INT>(pts.size()));

                Gdiplus::Pen p_box(Gdiplus::Color(255, 35, 45, 55), 1.0f);
                g.DrawRectangle(&p_box, padL, padT, pW, pH);
                Gdiplus::StringFormat sf_c;
                sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
                for (int t = 0; t <= 10; ++t) {
                    const int tx = padL + t * pW / 10;
                    g.DrawLine(&p_box, tx, padT, tx, padT - ((t % 2 == 0) ? 5 : 3));
                    if (t % 2 == 0) {
                        wchar_t tb[16]{};
                        std::swprintf(tb, 16, (t == 10) ? L"100%%" : L"%d", t * 10);
                        g.DrawString(tb, -1, &f_ax,
                                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx - 20), static_cast<Gdiplus::REAL>(padT - 23), 40.0f, 20.0f),
                                     &sf_c, &br_dim);
                    }
                }
                detail::draw_left_axis_text(g, f_ax, br_dim, zu, padL - 8, static_cast<Gdiplus::REAL>(padT) - 23.0f, 20.0f);
                detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(hmax * z_sc).c_str(), padL, static_cast<Gdiplus::REAL>(padT + 1));
                detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(hmin * z_sc).c_str(), padL, static_cast<Gdiplus::REAL>(padT + pH - 13));
            }
        }
    } else if (sm == 1) {
        const auto& psd = res.psd_study;
        wchar_t badge[96]{};
        std::swprintf(badge, 96, L"λ_dom = %ls µm", fmt_num(psd.dominant_wl_um).c_str());
        const wchar_t* title = (title_override && title_override[0]) ? title_override : m11::i18n::Tr(L"FFT 功率谱密度 (PSD)", L"FFT Power Spectral Density (PSD)");
        if (st.frame_title) draw_frame_header(g, W, title, badge);
        if (psd.freq_inv_um.size() >= 2 && psd.psd_db.size() == psd.freq_inv_um.size()) {
            double fmax = (std::max)(psd.freq_inv_um.back(), 1e-9);
            double dmin = std::numeric_limits<double>::infinity();
            double dmax = -std::numeric_limits<double>::infinity();
            for (double v : psd.psd_db) {
                if (std::isfinite(v)) {
                    if (v < dmin) dmin = v;
                    if (v > dmax) dmax = v;
                }
            }
            if (!std::isfinite(dmin)) { dmin = -10.0; dmax = 0.0; }
            dmax = (std::max)(dmax, dmin + 1.0);
            auto mx = [&](double f) { return static_cast<Gdiplus::REAL>(padL + (std::clamp)(f / fmax, 0.0, 1.0) * pW); };
            auto my = [&](double d) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)((d - dmin) / (dmax - dmin), 0.0, 1.0)) * pH); };

            Gdiplus::Pen p_box(Gdiplus::Color(255, 35, 45, 55));
            g.DrawRectangle(&p_box, padL, padT, pW, pH);
            Gdiplus::Pen p_psd(Gdiplus::Color(255, 16, 130, 65), 1.8f);
            std::vector<Gdiplus::PointF> pts;
            pts.reserve(psd.freq_inv_um.size());
            for (size_t i = 0; i < psd.freq_inv_um.size(); ++i) {
                if (std::isfinite(psd.freq_inv_um[i]) && std::isfinite(psd.psd_db[i])) {
                    pts.push_back(Gdiplus::PointF(mx(psd.freq_inv_um[i]), my(psd.psd_db[i])));
                }
            }
            if (pts.size() >= 2) g.DrawLines(&p_psd, pts.data(), static_cast<INT>(pts.size()));

            wchar_t ftxt[64]{};
            std::swprintf(ftxt, 64, L"0 .. %.3f µm⁻¹", fmax);
            g.DrawString(ftxt, -1, &f_ax,
                         Gdiplus::PointF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT + pH + 3)), &br_dim);
        }
    } else {
        const auto& ps = res.part_study;
        wchar_t badge[96]{};
        std::swprintf(badge, 96, L"N=%d (%.1f%%)", ps.count, ps.coverage_pct);
        if (st.frame_title) {
            const wchar_t* def_t = ps.pore_mode
                ? m11::i18n::Tr(L"孔洞阈值分割与体积统计", L"Pore Thresholding & Volume")
                : m11::i18n::Tr(L"颗粒阈值分割与体积统计", L"Particle Thresholding & Volume");
            const wchar_t* title = (title_override && title_override[0]) ? title_override : def_t;
            draw_frame_header(g, W, title, badge);
        }
        if (ps.mask_nx > 0 && ps.mask_ny > 0) {
            int mapW = (std::min)(pH, pW / 2);
            Gdiplus::Bitmap mBmp(ps.mask_nx, ps.mask_ny, PixelFormat32bppARGB);
            Gdiplus::BitmapData bd{};
            Gdiplus::Rect lr(0, 0, ps.mask_nx, ps.mask_ny);
            if (mBmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                for (int y = 0; y < ps.mask_ny; ++y) {
                    uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                    for (int x = 0; x < ps.mask_nx; ++x) {
                        bool hit = ps.mask_ds[static_cast<size_t>(y) * ps.mask_nx + x] != 0;
                        row[x * 4 + 0] = hit ? (ps.pore_mode ? 248 : 11) : 235;
                        row[x * 4 + 1] = hit ? (ps.pore_mode ? 189 : 158) : 240;
                        row[x * 4 + 2] = hit ? (ps.pore_mode ? 56 : 245) : 245;
                        row[x * 4 + 3] = 255;
                    }
                }
                mBmp.UnlockBits(&bd);
            }
            g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
            g.DrawImage(&mBmp, 16, padT, mapW, mapW);

            const Gdiplus::Font& f_stat = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.6f), Gdiplus::FontStyleRegular);
            Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 25, 35, 45));
            const bool en_part_fb = m11::i18n::IsEnglish();
            const double z_sc = detail::z_disp_scale(st);
            const wchar_t* zu = detail::z_disp_unit(st);
            wchar_t stats[256]{};
            std::swprintf(
                stats, 256,
                en_part_fb
                    ? L"Mode: %ls (Thr %.0f%%)\nCount: %d\nArea Ratio: %.2f %%\nMean Area: %ls µm²\nMean Height: %ls %ls\nTotal Vol: %ls µm³"
                    : L"模式: %ls (阈值 %.0f%%)\n识别个数: %d\n面积占比: %.2f %%\n平均面积: %ls µm²\n平均高度: %ls %ls\n总体积: %ls µm³",
                en_part_fb
                    ? (ps.pore_mode ? L"Pores" : L"Particles (Peaks)")
                    : (ps.pore_mode ? L"孔洞 (Pores)" : L"颗粒 (Peaks)"),
                ps.threshold_pct, ps.count, ps.coverage_pct,
                fmt_num(ps.mean_area_um2).c_str(), fmt_num(ps.mean_height_um * z_sc).c_str(), zu, fmt_num(ps.total_volume_um3).c_str()
            );
            g.DrawString(stats, -1, &f_stat,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(24 + mapW), static_cast<Gdiplus::REAL>(padT),
                                        static_cast<Gdiplus::REAL>(W - mapW - 32), static_cast<Gdiplus::REAL>(pH)),
                         nullptr, &br_txt);
        }
    }

    const int sel_cmp = exp ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
    const int badge_num = (badge_override > 0) ? badge_override : 4;
    draw_reserve_selection_chrome(g, W, H, 3, sel_cmp, badge_num, st.frame_border, bench, exp);
}

inline void render_vp_psd(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& psd = res.psd_study;
    wchar_t badge[96]{};
    std::swprintf(badge, 96, L"λ_dom=%ls µm | f=%ls", fmt_num(psd.dominant_wl_um).c_str(), fmt_num(psd.dominant_freq).c_str());
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(4, 0);
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int padL = 56, padR = 18, padT = 56, padB = 28;
    const int pW = (std::max)(24, W - padL - padR);
    const int pH = (std::max)(24, H - padT - padB);
    const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.6f), Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_zh = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.6f), Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 48, 62, 76));

    if (psd.freq_inv_um.size() >= 2 && psd.psd_db.size() == psd.freq_inv_um.size()) {
        const double fmax = (std::max)(psd.freq_inv_um.back(), 1e-9);
        double dmin = std::numeric_limits<double>::infinity();
        double dmax = -std::numeric_limits<double>::infinity();
        for (double v : psd.psd_db) {
            if (std::isfinite(v)) {
                if (v < dmin) dmin = v;
                if (v > dmax) dmax = v;
            }
        }
        if (!std::isfinite(dmin)) { dmin = -10.0; dmax = 0.0; }
        dmax = (std::max)(dmax, dmin + 1.0);
        auto mx = [&](double f) { return static_cast<Gdiplus::REAL>(padL + (std::clamp)(f / fmax, 0.0, 1.0) * pW); };
        auto my = [&](double d) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)((d - dmin) / (dmax - dmin), 0.0, 1.0)) * pH); };

        Gdiplus::Pen p_grid(Gdiplus::Color(110, 185, 200, 214), 1.0f);
        p_grid.SetDashStyle(Gdiplus::DashStyleDot);
        for (int i = 1; i < 4; ++i) {
            int yy = padT + i * pH / 4;
            int xx = padL + i * pW / 4;
            g.DrawLine(&p_grid, padL, yy, padL + pW, yy);
            g.DrawLine(&p_grid, xx, padT, xx, padT + pH);
        }

        std::vector<Gdiplus::PointF> pts;
        pts.reserve(psd.freq_inv_um.size());
        for (size_t i = 0; i < psd.freq_inv_um.size(); ++i) {
            if (std::isfinite(psd.freq_inv_um[i]) && std::isfinite(psd.psd_db[i])) {
                pts.push_back(Gdiplus::PointF(mx(psd.freq_inv_um[i]), my(psd.psd_db[i])));
            }
        }
        if (pts.size() >= 2) {
            std::vector<Gdiplus::PointF> area_pts;
            area_pts.reserve(pts.size() + 2);
            area_pts.push_back(Gdiplus::PointF(pts.front().X, static_cast<Gdiplus::REAL>(padT + pH)));
            for (const auto& pt : pts) area_pts.push_back(pt);
            area_pts.push_back(Gdiplus::PointF(pts.back().X, static_cast<Gdiplus::REAL>(padT + pH)));

            Gdiplus::SolidBrush br_fill(Gdiplus::Color(48, 16, 145, 92));
            g.FillPolygon(&br_fill, area_pts.data(), static_cast<INT>(area_pts.size()));

            Gdiplus::Pen p_psd(Gdiplus::Color(255, 14, 130, 72), 1.9f);
            g.DrawLines(&p_psd, pts.data(), static_cast<INT>(pts.size()));
        }

        if (psd.dominant_freq > 0.0 && psd.dominant_freq <= fmax) {
            Gdiplus::REAL dx = mx(psd.dominant_freq);
            Gdiplus::Pen p_dom(Gdiplus::Color(210, 217, 70, 32), 1.2f);
            p_dom.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_dom, dx, static_cast<Gdiplus::REAL>(padT), dx, static_cast<Gdiplus::REAL>(padT + pH));
            wchar_t dom_lbl[64]{};
            std::swprintf(dom_lbl, 64, m11::i18n::IsEnglish() ? L"Dominant λ=%.2f µm" : L"主周期 λ=%.2f µm", psd.dominant_wl_um);
            Gdiplus::SolidBrush br_dom(Gdiplus::Color(255, 195, 52, 24));
            g.DrawString(dom_lbl, -1, &f_zh, Gdiplus::PointF((std::min)(dx + 4.0f, static_cast<Gdiplus::REAL>(padL + pW - 110)), static_cast<Gdiplus::REAL>(padT + 4)), &br_dom);
        }

        Gdiplus::Pen p_box(Gdiplus::Color(255, 40, 52, 65), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, pH);
        detail::draw_left_axis_text(g, f_ax, br_dim, L"dB", padL, static_cast<Gdiplus::REAL>(padT - 16), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(dmax).c_str(), padL, static_cast<Gdiplus::REAL>(padT), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(dmin).c_str(), padL, static_cast<Gdiplus::REAL>(padT + pH - 13), 14.0f);
        wchar_t xrng[64]{};
        std::swprintf(xrng, 64, m11::i18n::IsEnglish() ? L"Spatial Freq: 0 .. %.3f µm⁻¹" : L"空间频率: 0 .. %.3f µm⁻¹", fmax);
        g.DrawString(xrng, -1, &f_ax, Gdiplus::PointF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT + pH + 5)), &br_dim);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 5;
    draw_reserve_selection_chrome(g, W, H, 4, sel_cmp, badge_num, st.frame_border);
}

inline void render_vp_particles(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    int study_submode = 0,
    double span_x_um = 0.0,
    double span_y_um = 0.0
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& ps = res.part_study;
    const bool pore_ui = ps.pore_mode || (study_submode == 1);
    wchar_t badge[96]{};
    if (ps.mean_eq_diam_um > 0.0) {
        std::swprintf(badge, 96, L"N=%d (%.1f%%) · Deq=%lsµm", ps.count, ps.coverage_pct, fmt_num(ps.mean_eq_diam_um).c_str());
    } else {
        std::swprintf(badge, 96, L"N=%d (%.1f%%)", ps.count, ps.coverage_pct);
    }
    const wchar_t* def_t = CanvasViewState::default_frame_title_for_kind(5, study_submode);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : def_t;
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int padT = 54, padB = 16;
    const int contentW = (std::max)(40, W - 28);
    const int contentH = (std::max)(36, H - padT - padB);

    if (ps.mask_nx > 0 && ps.mask_ny > 0) {
        const int leftPct = (W < 420) ? 54 : 58;
        const int leftW = (std::max)(60, contentW * leftPct / 100 - 4);
        const int rightX = 14 + leftW + 6;
        const int rightW = (std::max)(64, W - rightX - 10);

        const int axL = (leftW >= 120) ? 36 : 8;
        const int axB = (contentH >= 110) ? 18 : 6;
        const int mapAvailW = (std::max)(24, leftW - axL - 6);
        const int mapAvailH = (std::max)(24, contentH - axB - 4);
        const double sx_raw = (span_x_um > 1e-9) ? span_x_um : static_cast<double>(ps.mask_nx);
        const double sy_raw = (span_y_um > 1e-9) ? span_y_um : static_cast<double>(ps.mask_ny);
        const double aspect = (std::clamp)(sx_raw / (std::max)(sy_raw, 1e-9), 0.4, 2.5);
        int mapW = mapAvailW;
        int mapH = static_cast<int>(std::lround(static_cast<double>(mapW) / aspect));
        if (mapH > mapAvailH) {
            mapH = mapAvailH;
            mapW = static_cast<int>(std::lround(static_cast<double>(mapH) * aspect));
        }
        mapW = (std::max)(20, mapW);
        mapH = (std::max)(20, mapH);
        const int mapX = 14 + axL + (mapAvailW - mapW) / 2;
        const int mapY = padT + (mapAvailH - mapH) / 2;

        const bool has_labels = (ps.label_map.size() == static_cast<size_t>(ps.mask_nx) * ps.mask_ny);
        const bool has_mask = (ps.mask_ds.size() == static_cast<size_t>(ps.mask_nx) * ps.mask_ny);

        auto label_at = [&](int x, int y) -> int {
            const size_t idx = static_cast<size_t>(y) * ps.mask_nx + x;
            if (has_labels) return ps.label_map[idx];
            if (has_mask) return (ps.mask_ds[idx] != 0) ? 1 : 0;
            return 0;
        };

        auto golden_color = [&](int lbl, uint8_t& out_r, uint8_t& out_g, uint8_t& out_b) {
            const double hue = std::fmod(static_cast<double>(lbl - 1) * 137.508 + (pore_ui ? 192.0 : 14.0), 360.0);
            const double sat = 0.76 + 0.14 * static_cast<double>((lbl * 5) % 2);
            const double val = 0.90 - 0.12 * static_cast<double>((lbl * 3) % 2);
            const double c = val * sat;
            const double x = c * (1.0 - std::abs(std::fmod(hue / 60.0, 2.0) - 1.0));
            const double m = val - c;
            double r1 = 0, g1 = 0, b1 = 0;
            if (hue < 60.0) { r1 = c; g1 = x; }
            else if (hue < 120.0) { r1 = x; g1 = c; }
            else if (hue < 180.0) { g1 = c; b1 = x; }
            else if (hue < 240.0) { g1 = x; b1 = c; }
            else if (hue < 300.0) { r1 = x; b1 = c; }
            else { r1 = c; b1 = x; }
            out_r = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::lround((r1 + m) * 255.0)), 0, 255));
            out_g = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::lround((g1 + m) * 255.0)), 0, 255));
            out_b = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::lround((b1 + m) * 255.0)), 0, 255));
        };

        struct CentroidAccum { double sx = 0.0, sy = 0.0; int n = 0; };
        std::map<int, CentroidAccum> label_centroids;

        Gdiplus::Bitmap mBmp(ps.mask_nx, ps.mask_ny, PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lr(0, 0, ps.mask_nx, ps.mask_ny);
        if (mBmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            for (int y = 0; y < ps.mask_ny; ++y) {
                uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                for (int x = 0; x < ps.mask_nx; ++x) {
                    const int lbl = label_at(x, y);
                    if (lbl <= 0) {
                        row[x * 4 + 0] = 244;
                        row[x * 4 + 1] = 240;
                        row[x * 4 + 2] = 236;
                        row[x * 4 + 3] = 255;
                    } else {
                        uint8_t r = 0, gc = 0, b = 0;
                        golden_color(lbl, r, gc, b);
                        const bool is_edge =
                            (x > 0 && label_at(x - 1, y) != lbl) ||
                            (y > 0 && label_at(x, y - 1) != lbl);
                        if (is_edge && has_labels) {
                            r = static_cast<uint8_t>(r * 55 / 100);
                            gc = static_cast<uint8_t>(gc * 55 / 100);
                            b = static_cast<uint8_t>(b * 55 / 100);
                        }
                        row[x * 4 + 0] = b;
                        row[x * 4 + 1] = gc;
                        row[x * 4 + 2] = r;
                        row[x * 4 + 3] = 255;
                        auto& acc = label_centroids[lbl];
                        acc.sx += static_cast<double>(x) + 0.5;
                        acc.sy += static_cast<double>(y) + 0.5;
                        acc.n += 1;
                    }
                }
            }
            mBmp.UnlockBits(&bd);
        }

        const Gdiplus::InterpolationMode prev_interp = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
        g.DrawImage(&mBmp, mapX, mapY, mapW, mapH);
        g.SetInterpolationMode(prev_interp);

        Gdiplus::Pen p_img(Gdiplus::Color(255, 80, 98, 114), 1.0f);
        g.DrawRectangle(&p_img, mapX, mapY, mapW, mapH);

        // Draw top largest grain centroid labels (#1, #2...) cleanly without wrapping
        if (mapW >= 105 && mapH >= 85 && !label_centroids.empty()) {
            std::vector<const mt::ParticleGrain*> ranked;
            ranked.reserve(ps.grains.size());
            for (const auto& gr : ps.grains) {
                if (gr.id > 0 && label_centroids.count(gr.id)) ranked.push_back(&gr);
            }
            std::sort(ranked.begin(), ranked.end(), [](const mt::ParticleGrain* a, const mt::ParticleGrain* b) {
                return a->area_um2 > b->area_um2;
            });
            const bool compact_map = (mapW < 185);
            const size_t max_lbl_draw = (std::min)(static_cast<size_t>(compact_map ? 8 : 12), ranked.size());
            const Gdiplus::Font& f_gid = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(compact_map ? 6.3f : 6.8f), Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush br_tag_bg(Gdiplus::Color(196, 16, 24, 34));
            Gdiplus::SolidBrush br_tag_fg(Gdiplus::Color(255, 255, 255, 255));
            Gdiplus::Pen p_dot(Gdiplus::Color(235, 255, 255, 255), 1.0f);
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

            const double total_mask_px = static_cast<double>(ps.mask_nx) * static_cast<double>(ps.mask_ny);
            const double disp_area_px = static_cast<double>(mapW) * static_cast<double>(mapH);
            for (size_t i = 0; i < max_lbl_draw; ++i) {
                const int gid = ranked[i]->id;
                const auto& acc = label_centroids[gid];
                if (acc.n <= 0) continue;
                const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(mapX) + static_cast<Gdiplus::REAL>((acc.sx / acc.n) / ps.mask_nx * mapW);
                const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(mapY) + static_cast<Gdiplus::REAL>((acc.sy / acc.n) / ps.mask_ny * mapH);
                const double grain_disp_px = (static_cast<double>(acc.n) / (std::max)(total_mask_px, 1.0)) * disp_area_px;
                const double est_r_px = std::sqrt(grain_disp_px / 3.14159265358979323846);
                if (est_r_px < 6.5) {
                    g.FillEllipse(&br_tag_bg, cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
                    g.DrawEllipse(&p_dot, cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);
                    continue;
                }
                wchar_t gb[16]{};
                if (compact_map) std::swprintf(gb, 16, L"%d", gid);
                else std::swprintf(gb, 16, L"#%d", gid);
                Gdiplus::RectF meas{};
                g.MeasureString(gb, -1, &f_gid, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &meas);
                const Gdiplus::REAL pw = (std::max)(12.0f, meas.Width + 4.0f);
                const Gdiplus::REAL ph = 11.5f;
                const Gdiplus::REAL px = (std::clamp)(cx - pw * 0.5f, static_cast<Gdiplus::REAL>(mapX + 1), static_cast<Gdiplus::REAL>(mapX + mapW - pw - 1));
                const Gdiplus::REAL py = (std::clamp)(cy - ph * 0.5f, static_cast<Gdiplus::REAL>(mapY + 1), static_cast<Gdiplus::REAL>(mapY + mapH - ph - 1));
                g.FillRectangle(&br_tag_bg, px, py, pw, ph);
                g.DrawString(gb, -1, &f_gid, Gdiplus::RectF(px, py, pw, ph), &sf_c, &br_tag_fg);
            }
        }

        auto fmt_compact_num = [&](double v) -> std::wstring {
            if (!std::isfinite(v)) return L"0";
            wchar_t buf[32]{};
            const double av = std::abs(v);
            if (av >= 100.0 || std::abs(v - std::round(v)) < 1e-4) {
                std::swprintf(buf, 32, L"%.0f", v);
            } else if (av >= 10.0) {
                std::swprintf(buf, 32, L"%.1f", v);
            } else {
                std::swprintf(buf, 32, L"%.2f", v);
            }
            return buf;
        };

        // X/Y scale labels on watershed map
        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.0f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 72, 86, 100));
        Gdiplus::StringFormat sf_n, sf_f;
        sf_n.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_f.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_n.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_f.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        if (axB >= 14 && span_x_um > 1e-9) {
            wchar_t sx_txt[48]{};
            std::swprintf(sx_txt, 48, L"%ls µm", fmt_compact_num(span_x_um).c_str());
            g.DrawString(L"0", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(mapX), static_cast<Gdiplus::REAL>(mapY + mapH + 2), 28.0f, 20.0f), &sf_n, &br_dim);
            g.DrawString(sx_txt, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(mapX + mapW - 88), static_cast<Gdiplus::REAL>(mapY + mapH + 2), 88.0f, 20.0f), &sf_f, &br_dim);
        }
        if (axL >= 30 && span_y_um > 1e-9) {
            const std::wstring sy_str = fmt_compact_num(span_y_um);
            g.DrawString(L"0", -1, &f_ax, Gdiplus::RectF(4.0f, static_cast<Gdiplus::REAL>(mapY - 2), static_cast<Gdiplus::REAL>(mapX - 7), 20.0f), &sf_f, &br_dim);
            g.DrawString(sy_str.c_str(), -1, &f_ax, Gdiplus::RectF(4.0f, static_cast<Gdiplus::REAL>(mapY + mapH - 15), static_cast<Gdiplus::REAL>(mapX - 7), 20.0f), &sf_f, &br_dim);
        }

        // Right ~40%: Upper = Deq Histogram, Lower = Quantitative Metrics Card
        const bool compact_right = (rightW < 185);
        const int histH = (std::max)(44, contentH * 50 / 100);
        const int statY = padT + histH + 7;
        const int statH = (std::max)(36, contentH - histH - 7);

        // Histogram container
        const int hPadL = 24, hPadR = 8, hPadT = 18, hPadB = 18;
        const int hpW = (std::max)(24, rightW - hPadL - hPadR);
        const int hpH = (std::max)(18, histH - hPadT - hPadB);
        const int hpX = rightX + hPadL;
        const int hpY = padT + hPadT;

        Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 249, 251, 254));
        Gdiplus::Pen p_card(Gdiplus::Color(255, 206, 218, 230), 1.0f);
        g.FillRectangle(&br_card, rightX, padT, rightW, histH);
        g.DrawRectangle(&p_card, rightX, padT, rightW, histH);

        const Gdiplus::Font& f_ht = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(compact_right ? 7.2f : 7.8f), Gdiplus::FontStyleBold);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 38, 52));
        Gdiplus::StringFormat sf_ht;
        sf_ht.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_ht.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_ht.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        const wchar_t* htitle = m11::i18n::IsEnglish()
            ? (compact_right ? L"Deq Hist. (µm)" : L"Equiv. Diameter Deq Dist. (µm)")
            : (compact_right ? L"Deq 分布 (µm)" : L"等效圆直径 Deq 分布 (µm)");
        g.DrawString(htitle, -1, &f_ht,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 6), static_cast<Gdiplus::REAL>(padT + 2),
                                    static_cast<Gdiplus::REAL>(rightW - 10), 14.0f), &sf_ht, &br_ink);

        const size_t nbins = (std::min)(ps.diam_hist_centers.size(), ps.diam_hist_counts.size());
        if (nbins > 0) {
            int max_cnt = 1;
            for (size_t i = 0; i < nbins; ++i) {
                if (ps.diam_hist_counts[i] > max_cnt) max_cnt = ps.diam_hist_counts[i];
            }
            Gdiplus::SolidBrush br_bar(pore_ui ? Gdiplus::Color(220, 42, 146, 208) : Gdiplus::Color(220, 22, 128, 178));
            Gdiplus::Pen p_bar_edge(pore_ui ? Gdiplus::Color(255, 22, 98, 148) : Gdiplus::Color(255, 14, 86, 124), 1.0f);
            const Gdiplus::REAL bw = static_cast<Gdiplus::REAL>(hpW) / static_cast<Gdiplus::REAL>(nbins);
            for (size_t i = 0; i < nbins; ++i) {
                const int cnt = ps.diam_hist_counts[i];
                if (cnt <= 0) continue;
                const Gdiplus::REAL bh = (static_cast<Gdiplus::REAL>(cnt) / static_cast<Gdiplus::REAL>(max_cnt)) * static_cast<Gdiplus::REAL>(hpH - 2);
                const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(hpX) + static_cast<Gdiplus::REAL>(i) * bw + 0.8f;
                const Gdiplus::REAL by = static_cast<Gdiplus::REAL>(hpY + hpH) - bh;
                const Gdiplus::REAL rw = (std::max)(1.5f, bw - 1.6f);
                g.FillRectangle(&br_bar, bx, by, rw, bh);
                if (rw >= 3.0f) g.DrawRectangle(&p_bar_edge, bx, by, rw, bh);
            }
            // Mean Deq vertical dashed marker
            const double d_lo = ps.diam_hist_centers.front();
            const double d_hi = ps.diam_hist_centers.back();
            if (ps.mean_eq_diam_um > 0.0 && d_hi > d_lo) {
                const double t = (std::clamp)((ps.mean_eq_diam_um - d_lo) / (d_hi - d_lo), 0.0, 1.0);
                const Gdiplus::REAL mx = static_cast<Gdiplus::REAL>(hpX) + static_cast<Gdiplus::REAL>(t * hpW);
                Gdiplus::Pen p_mean(Gdiplus::Color(235, 214, 58, 38), 1.4f);
                p_mean.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawLine(&p_mean, mx, static_cast<Gdiplus::REAL>(hpY), mx, static_cast<Gdiplus::REAL>(hpY + hpH));
            }
            Gdiplus::Pen p_ax(Gdiplus::Color(255, 86, 102, 118), 1.0f);
            g.DrawLine(&p_ax, hpX, hpY, hpX, hpY + hpH);
            g.DrawLine(&p_ax, hpX, hpY + hpH, hpX + hpW, hpY + hpH);

            wchar_t yc_max[16]{};
            std::swprintf(yc_max, 16, L"%d", max_cnt);
            const std::wstring xd_lo = fmt_compact_num(d_lo);
            const std::wstring xd_hi = fmt_compact_num(d_hi) + (compact_right ? L"" : L" µm");
            g.DrawString(yc_max, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 2), static_cast<Gdiplus::REAL>(hpY - 4), static_cast<Gdiplus::REAL>(hPadL - 4), 20.0f), &sf_f, &br_dim);
            g.DrawString(L"0", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 2), static_cast<Gdiplus::REAL>(hpY + hpH - 14), static_cast<Gdiplus::REAL>(hPadL - 4), 20.0f), &sf_f, &br_dim);
            g.DrawString(xd_lo.c_str(), -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(hpX), static_cast<Gdiplus::REAL>(hpY + hpH + 2), 54.0f, 20.0f), &sf_n, &br_dim);
            g.DrawString(xd_hi.c_str(), -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(hpX + hpW - 76), static_cast<Gdiplus::REAL>(hpY + hpH + 2), 76.0f, 20.0f), &sf_f, &br_dim);
        } else {
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(m11::i18n::Tr(L"无有效颗粒直方图", L"No Valid Particle Histogram"), -1, &f_ax,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(hpX), static_cast<Gdiplus::REAL>(hpY), static_cast<Gdiplus::REAL>(hpW), static_cast<Gdiplus::REAL>(hpH)),
                         &sf_c, &br_dim);
        }

        // Quantitative stats card
        g.FillRectangle(&br_card, rightX, statY, rightW, statH);
        g.DrawRectangle(&p_card, rightX, statY, rightW, statH);

        const bool compact_stats = (compact_right || statH < 105);
        const double mean_vol_um3 = (ps.count > 0) ? (ps.total_volume_um3 / static_cast<double>(ps.count)) : 0.0;
        const bool en_part = m11::i18n::IsEnglish();
        if (compact_stats) {
            wchar_t l1[64]{}, l2[64]{}, l3[64]{}, l4[64]{};
            std::swprintf(l1, 64, en_part ? L"N=%d (%.1f%%)" : L"N=%d 占%.1f%%", ps.count, ps.coverage_pct);
            std::swprintf(l2, 64, L"Deq: %lsµm", fmt_compact_num(ps.mean_eq_diam_um).c_str());
            std::swprintf(l3, 64, en_part ? L"Area: %lsµm²" : L"面积: %lsµm²", fmt_compact_num(ps.mean_area_um2).c_str());
            std::swprintf(l4, 64, en_part ? L"Vol: %lsµm³" : L"体积: %lsµm³", fmt_compact_num(mean_vol_um3).c_str());
            const wchar_t* lines[4] = { l1, l2, l3, l4 };
            const Gdiplus::REAL lineH = (std::clamp)(static_cast<Gdiplus::REAL>(statH - 6) / 4.0f, 10.5f, 18.0f);
            const Gdiplus::REAL boxW = static_cast<Gdiplus::REAL>((std::max)(20, rightW - 8));
            Gdiplus::StringFormat sf_st;
            sf_st.SetAlignment(Gdiplus::StringAlignmentNear);
            sf_st.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_st.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

            Gdiplus::REAL stat_pt = 6.8f;
            while (stat_pt > 5.45f) {
                const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(stat_pt), Gdiplus::FontStyleRegular);
                Gdiplus::REAL max_w = 0.0f;
                for (int li = 0; li < 4; ++li) {
                    Gdiplus::RectF meas{};
                    g.MeasureString(lines[li], -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_st, &meas);
                    if (meas.Width > max_w) max_w = meas.Width;
                }
                if (max_w <= boxW) break;
                stat_pt -= 0.35f;
            }
            const Gdiplus::Font& f_stat = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(stat_pt), Gdiplus::FontStyleRegular);
            for (int li = 0; li < 4; ++li) {
                const Gdiplus::REAL ly = static_cast<Gdiplus::REAL>(statY + 3) + static_cast<Gdiplus::REAL>(li) * lineH;
                if (ly + lineH > static_cast<Gdiplus::REAL>(statY + statH)) break;
                g.DrawString(lines[li], -1, &f_stat,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), ly, boxW, lineH),
                             &sf_st, &br_ink);
            }
        } else {
            const Gdiplus::Font& f_stat = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.0f), Gdiplus::FontStyleRegular);
            wchar_t stats[320]{};
            std::swprintf(
                stats, 320,
                en_part
                    ? L"Mode: %ls (Thresh %.0f%%)\nCount N: %d | Coverage: %.2f%%\nMean Deq: %ls µm | Mean Area: %ls µm²\nMean Vol: %ls µm³ | Total Vol: %ls µm³"
                    : L"模式: %ls (阈值 %.0f%%)\n颗粒数 N: %d | 占比: %.2f%%\n均径 Deq: %ls µm | 均面积: %ls µm²\n均体积: %ls µm³ | 总体积: %ls µm³",
                en_part ? (pore_ui ? L"Pores" : L"Watershed Grains") : (pore_ui ? L"孔隙/孔洞" : L"分水岭颗粒"),
                ps.threshold_pct,
                ps.count, ps.coverage_pct,
                fmt_compact_num(ps.mean_eq_diam_um).c_str(),
                fmt_compact_num(ps.mean_area_um2).c_str(),
                fmt_compact_num(mean_vol_um3).c_str(),
                fmt_compact_num(ps.total_volume_um3).c_str()
            );
            g.DrawString(stats, -1, &f_stat,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 8), static_cast<Gdiplus::REAL>(statY + 5),
                                        static_cast<Gdiplus::REAL>((std::max)(24, rightW - 14)), static_cast<Gdiplus::REAL>((std::max)(20, statH - 8))),
                         nullptr, &br_ink);
        }
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 6;
    draw_reserve_selection_chrome(g, W, H, 5, sel_cmp, badge_num, st.frame_border);
}

inline void render_vp_slope(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& sl = res.slope_study;
    wchar_t badge[96]{};
    std::swprintf(badge, 96, L"Sdq=%ls | θ̄=%.1f°", fmt_num(sl.rms_slope_sdq).c_str(), sl.mean_angle_deg);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(6, 0);
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int padL = 48, padR = 44, padT = 62, padB = 28;
    const int pW = (std::max)(24, W - padL - padR);
    const int pH = (std::max)(24, H - padT - padB);
    const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.4f), Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_zh = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 380) ? 7.1f : 7.6f), Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 48, 62, 76));

    if (!sl.angle_centers_deg.empty() && sl.density_pct.size() == sl.angle_centers_deg.size()) {
        double max_den = 1e-6;
        for (double d : sl.density_pct) if (std::isfinite(d)) max_den = (std::max)(max_den, d);
        max_den *= 1.12;

        auto mx = [&](double deg) { return static_cast<Gdiplus::REAL>(padL + ((std::clamp)(std::isfinite(deg) ? deg : 0.0, 0.0, 90.0) / 90.0) * pW); };
        auto my_den = [&](double d) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)(std::isfinite(d) ? d : 0.0, 0.0, max_den) / max_den) * pH); };
        auto my_cdf = [&](double c) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)(std::isfinite(c) ? c : 0.0, 0.0, 100.0) / 100.0) * pH); };

        Gdiplus::Pen p_grid(Gdiplus::Color(110, 185, 200, 214), 1.0f);
        p_grid.SetDashStyle(Gdiplus::DashStyleDot);
        for (int i = 1; i < 4; ++i) {
            int yy = padT + i * pH / 4;
            g.DrawLine(&p_grid, padL, yy, padL + pW, yy);
        }

        const size_t nb = sl.angle_centers_deg.size();
        const Gdiplus::REAL bw = (std::max)(1.5f, static_cast<Gdiplus::REAL>(pW) / static_cast<Gdiplus::REAL>(nb) - 0.8f);
        Gdiplus::SolidBrush br_bar(Gdiplus::Color(195, 42, 148, 212));
        Gdiplus::Pen p_bar(Gdiplus::Color(220, 18, 92, 142), 0.7f);
        for (size_t i = 0; i < nb; ++i) {
            const Gdiplus::REAL x = mx(sl.angle_centers_deg[i]) - bw * 0.5f;
            const Gdiplus::REAL y = my_den(sl.density_pct[i]);
            const Gdiplus::REAL h = static_cast<Gdiplus::REAL>(padT + pH) - y;
            if (h > 0.5f) {
                g.FillRectangle(&br_bar, x, y, bw, h);
                g.DrawRectangle(&p_bar, x, y, bw, h);
            }
        }

        if (sl.cdf_pct.size() == nb && nb >= 2) {
            std::vector<Gdiplus::PointF> cpts(nb);
            for (size_t i = 0; i < nb; ++i) {
                cpts[i] = Gdiplus::PointF(mx(sl.angle_centers_deg[i]), my_cdf(sl.cdf_pct[i]));
            }
            Gdiplus::Pen p_cdf(Gdiplus::Color(240, 220, 48, 48), 1.8f);
            g.DrawLines(&p_cdf, cpts.data(), static_cast<INT>(cpts.size()));
        }

        Gdiplus::REAL mean_x = mx(sl.mean_angle_deg);
        Gdiplus::Pen p_mean(Gdiplus::Color(210, 217, 119, 6), 1.3f);
        p_mean.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&p_mean, mean_x, static_cast<Gdiplus::REAL>(padT), mean_x, static_cast<Gdiplus::REAL>(padT + pH));

        Gdiplus::Pen p_box(Gdiplus::Color(255, 35, 45, 55), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, pH);
        for (int deg = 0; deg <= 90; deg += 15) {
            int tx = static_cast<int>(std::lround(mx(static_cast<double>(deg))));
            g.DrawLine(&p_box, tx, padT + pH, tx, padT + pH + 4);
            wchar_t dl[16]{};
            std::swprintf(dl, 16, L"%d°", deg);
            g.DrawString(dl, -1, &f_ax, Gdiplus::PointF(static_cast<Gdiplus::REAL>(tx - 10), static_cast<Gdiplus::REAL>(padT + pH + 5)), &br_dim);
        }

        detail::draw_left_axis_text(g, f_zh, br_dim, m11::i18n::Tr(L"密度%", L"Density%"), padL, static_cast<Gdiplus::REAL>(padT - 17), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(max_den).c_str(), padL, static_cast<Gdiplus::REAL>(padT + 1), 14.0f);
        g.DrawString(L"100%", -1, &f_ax, Gdiplus::PointF(static_cast<Gdiplus::REAL>(padL + pW + 3), static_cast<Gdiplus::REAL>(padT)), &br_dim);
        g.DrawString(L"0%", -1, &f_ax, Gdiplus::PointF(static_cast<Gdiplus::REAL>(padL + pW + 3), static_cast<Gdiplus::REAL>(padT + pH - 12)), &br_dim);

        wchar_t info[160]{};
        std::swprintf(info, 160,
                      m11::i18n::IsEnglish() ? L"Sdq: %ls\nMean Slope: %.2f°\nMax Slope: %.2f°" : L"Sdq: %ls\n平均倾角: %.2f°\n最大倾角: %.2f°",
                      fmt_num(sl.rms_slope_sdq).c_str(), sl.mean_angle_deg, sl.max_angle_deg);
        Gdiplus::RectF meas{};
        g.MeasureString(info, -1, &f_zh, Gdiplus::RectF(0.0f, 0.0f, 220.0f, 200.0f), &meas);
        const Gdiplus::REAL cw = (std::max)(128.0f, (std::min)(static_cast<Gdiplus::REAL>(pW - 12), meas.Width + 14.0f));
        const Gdiplus::REAL ch = (std::max)(58.0f, (std::min)(static_cast<Gdiplus::REAL>(pH - 12), meas.Height + 10.0f));
        const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(padL + pW) - cw - 6.0f;
        const Gdiplus::REAL by = static_cast<Gdiplus::REAL>(padT + 6);
        Gdiplus::SolidBrush card_br(Gdiplus::Color(238, 245, 250, 255));
        Gdiplus::Pen card_pen(Gdiplus::Color(210, 80, 120, 150), 1.0f);
        g.FillRectangle(&card_br, bx, by, cw, ch);
        g.DrawRectangle(&card_pen, bx, by, cw, ch);
        g.DrawString(info, -1, &f_zh, Gdiplus::RectF(bx + 6.0f, by + 5.0f, cw - 10.0f, ch - 8.0f), nullptr, &br_dim);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 7;
    draw_reserve_selection_chrome(g, W, H, 6, sel_cmp, badge_num, st.frame_border);
}

inline void render_vp_isotropy(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& iso = res.isotropy_study;
    wchar_t badge[96]{};
    std::swprintf(badge, 96, L"Std=%.1f° | Str=%.3f", iso.std_deg, iso.str_val);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(7, 0);
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int padT = 54, padB = 18;
    const int availH = (std::max)(40, H - padT - padB);
    const int availW = (std::max)(40, W - 28);
    const bool wide = (W >= 290);
    const int polarAreaW = wide ? (availW * (W < 400 ? 58 : 62) / 100) : availW;
    const Gdiplus::REAL R = static_cast<Gdiplus::REAL>((std::min)(polarAreaW, availH)) * 0.39f;
    const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(14 + polarAreaW * 0.5);
    const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(padT + availH * 0.5);

    const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.1f), Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_zh = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 400) ? 7.2f : 8.0f), Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 45, 58, 72));

    if (R > 12.0f) {
        Gdiplus::Pen p_ring(Gdiplus::Color(150, 170, 190, 206), 1.0f);
        for (int ring = 1; ring <= 4; ++ring) {
            const Gdiplus::REAL rr = R * (static_cast<Gdiplus::REAL>(ring) / 4.0f);
            g.DrawEllipse(&p_ring, cx - rr, cy - rr, 2.0f * rr, 2.0f * rr);
        }
        Gdiplus::Pen p_spoke(Gdiplus::Color(115, 175, 195, 210), 1.0f);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        for (int deg = 0; deg < 360; deg += 30) {
            const double rad = static_cast<double>(deg) * mt::kPi / 180.0;
            const Gdiplus::REAL dx = static_cast<Gdiplus::REAL>(std::cos(rad));
            const Gdiplus::REAL dy = static_cast<Gdiplus::REAL>(-std::sin(rad));
            g.DrawLine(&p_spoke, cx, cy, cx + R * dx, cy + R * dy);
            wchar_t albl[12]{};
            std::swprintf(albl, 12, L"%d°", deg);
            g.DrawString(albl, -1, &f_ax,
                         Gdiplus::RectF(cx + (R + 14.0f) * dx - 18.0f, cy + (R + 14.0f) * dy - 10.0f, 36.0f, 20.0f),
                         &sf_c, &br_dim);
        }

        if (!iso.sector_angles_deg.empty() && iso.norm_power.size() == iso.sector_angles_deg.size()) {
            std::vector<Gdiplus::PointF> rose;
            rose.reserve(iso.sector_angles_deg.size());
            for (size_t i = 0; i < iso.sector_angles_deg.size(); ++i) {
                const double ang = std::isfinite(iso.sector_angles_deg[i]) ? iso.sector_angles_deg[i] : 0.0;
                const double rad = ang * mt::kPi / 180.0;
                const double pwr = std::isfinite(iso.norm_power[i]) ? (std::clamp)(iso.norm_power[i], 0.0, 1.0) : 0.0;
                const Gdiplus::REAL rr = static_cast<Gdiplus::REAL>(pwr) * R;
                rose.push_back(Gdiplus::PointF(
                    cx + rr * static_cast<Gdiplus::REAL>(std::cos(rad)),
                    cy - rr * static_cast<Gdiplus::REAL>(std::sin(rad))
                ));
            }
            if (rose.size() >= 3) {
                Gdiplus::SolidBrush rose_br(Gdiplus::Color(115, 14, 155, 195));
                Gdiplus::Pen rose_pen(Gdiplus::Color(240, 11, 92, 130), 1.8f);
                g.FillPolygon(&rose_br, rose.data(), static_cast<INT>(rose.size()));
                g.DrawPolygon(&rose_pen, rose.data(), static_cast<INT>(rose.size()));
            }
        }

        // Red Std principal axis arrow (bidirectional through center)
        const double std_ang = std::isfinite(iso.std_deg) ? iso.std_deg : 0.0;
        const double std_rad = std_ang * mt::kPi / 180.0;
        const Gdiplus::REAL ux = static_cast<Gdiplus::REAL>(std::cos(std_rad));
        const Gdiplus::REAL uy = static_cast<Gdiplus::REAL>(-std::sin(std_rad));
        Gdiplus::Pen p_std(Gdiplus::Color(245, 220, 38, 38), 2.2f);
        Gdiplus::AdjustableArrowCap acap(5.0f, 4.0f, TRUE);
        p_std.SetCustomEndCap(&acap);
        g.DrawLine(&p_std, cx - R * 0.92f * ux, cy - R * 0.92f * uy, cx + R * 0.98f * ux, cy + R * 0.98f * uy);
    }

    if (wide) {
        const Gdiplus::REAL rx = static_cast<Gdiplus::REAL>(18 + polarAreaW);
        const Gdiplus::REAL rw = (std::max)(88.0f, static_cast<Gdiplus::REAL>(W) - rx - 12.0f);
        const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(padT + 10);
        wchar_t info[256]{};
        const bool en_iso = m11::i18n::IsEnglish();
        if (W < 400) {
            std::swprintf(info, 256,
                          en_iso ? L"Std: %.1f°\nSecondary: %.1f°\nStr: %ls\nSal: %ls µm" : L"Std: %.1f°\n次方向: %.1f°\nStr: %ls\nSal: %ls µm",
                          iso.std_deg, iso.secondary_deg, fmt_num(iso.str_val).c_str(), fmt_num(iso.sal_um).c_str());
        } else {
            std::swprintf(info, 256,
                          en_iso ? L"Primary Std: %.2f°\nSecondary: %.2f°\nIsotropy Str: %ls\nAutocorr Sal: %ls µm"
                                 : L"主纹理方向 Std: %.2f°\n次纹理方向: %.2f°\n各向同性比 Str: %ls\n自相关长度 Sal: %ls µm",
                          iso.std_deg, iso.secondary_deg, fmt_num(iso.str_val).c_str(), fmt_num(iso.sal_um).c_str());
        }
        Gdiplus::RectF meas{};
        g.MeasureString(info, -1, &f_zh, Gdiplus::RectF(0.0f, 0.0f, rw - 12.0f, 220.0f), &meas);
        const Gdiplus::REAL ch = (std::max)(86.0f, (std::min)(static_cast<Gdiplus::REAL>(availH - 16), meas.Height + 14.0f));
        Gdiplus::SolidBrush card_br(Gdiplus::Color(240, 245, 250, 255));
        Gdiplus::Pen card_pen(Gdiplus::Color(220, 48, 108, 142), 1.0f);
        g.FillRectangle(&card_br, rx, ry, rw, ch);
        g.DrawRectangle(&card_pen, rx, ry, rw, ch);
        g.DrawString(info, -1, &f_zh, Gdiplus::RectF(rx + 6.0f, ry + 6.0f, rw - 10.0f, ch - 10.0f), nullptr, &br_dim);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 8;
    draw_reserve_selection_chrome(g, W, H, 7, sel_cmp, badge_num, st.frame_border);
}

inline void render_vp_scale(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& sc = res.scale_study;
    wchar_t badge[96]{};
    std::swprintf(badge, 96, L"Ds=%.3f | R²=%.3f", sc.fractal_dim_ds, sc.r_squared);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(8, 0);
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int padL = 56, padR = 18, padT = 62, padB = 28;
    const int pW = (std::max)(24, W - padL - padR);
    const int pH = (std::max)(24, H - padT - padB);
    const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.4f), Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_zh = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 380) ? 7.1f : 7.6f), Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 48, 62, 76));

    const size_t n = sc.log10_scale.size();
    if (n >= 2 && sc.rel_area.size() == n) {
        std::vector<double> yvals(n, 0.0);
        double err_excess = 0.0, err_rel = 0.0;
        const bool has_excess = (sc.log10_excess_area.size() == n);
        for (size_t i = 0; i < n; ++i) {
            const double yhat = sc.reg_slope * sc.log10_scale[i] + sc.reg_intercept;
            const double yrel = std::log10((std::max)(sc.rel_area[i], 1e-12));
            err_rel += std::abs(yrel - yhat);
            if (has_excess) {
                err_excess += std::abs(sc.log10_excess_area[i] - yhat);
            }
        }
        const bool use_excess = has_excess && (err_excess <= err_rel);
        for (size_t i = 0; i < n; ++i) {
            yvals[i] = use_excess ? sc.log10_excess_area[i] : std::log10((std::max)(sc.rel_area[i], 1e-12));
        }

        double xmin = std::numeric_limits<double>::infinity(), xmax = -std::numeric_limits<double>::infinity();
        for (double v : sc.log10_scale) {
            if (std::isfinite(v)) { xmin = (std::min)(xmin, v); xmax = (std::max)(xmax, v); }
        }
        if (!std::isfinite(xmin)) { xmin = 0.0; xmax = 1.0; }
        if (xmax - xmin < 1e-6) { xmin -= 0.5; xmax += 0.5; }
        double ymin = std::numeric_limits<double>::infinity(), ymax = -std::numeric_limits<double>::infinity();
        for (double v : yvals) {
            if (std::isfinite(v)) { ymin = (std::min)(ymin, v); ymax = (std::max)(ymax, v); }
        }
        if (!std::isfinite(ymin)) { ymin = -1.0; ymax = 0.0; }
        for (size_t i = 0; i < n; ++i) {
            if (!std::isfinite(sc.log10_scale[i]) || !std::isfinite(sc.reg_slope) || !std::isfinite(sc.reg_intercept)) continue;
            double yhat = sc.reg_slope * sc.log10_scale[i] + sc.reg_intercept;
            if (std::isfinite(yhat)) {
                ymin = (std::min)(ymin, yhat);
                ymax = (std::max)(ymax, yhat);
            }
        }
        double yspan = ymax - ymin;
        if (yspan < 1e-6) { ymin -= 0.2; ymax += 0.2; }
        else { ymin -= 0.1 * yspan; ymax += 0.1 * yspan; }

        auto mx = [&](double x) { return static_cast<Gdiplus::REAL>(padL + (std::clamp)((x - xmin) / (xmax - xmin), 0.0, 1.0) * pW); };
        auto my = [&](double y) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)((y - ymin) / (ymax - ymin), 0.0, 1.0)) * pH); };

        Gdiplus::Pen p_grid(Gdiplus::Color(110, 185, 200, 214), 1.0f);
        p_grid.SetDashStyle(Gdiplus::DashStyleDot);
        for (int i = 1; i < 4; ++i) {
            int yy = padT + i * pH / 4;
            int xx = padL + i * pW / 4;
            g.DrawLine(&p_grid, padL, yy, padL + pW, yy);
            g.DrawLine(&p_grid, xx, padT, xx, padT + pH);
        }

        // OLS regression line
        if (std::isfinite(sc.reg_slope) && std::isfinite(sc.reg_intercept)) {
            Gdiplus::Pen p_reg(Gdiplus::Color(235, 220, 48, 48), 1.8f);
            p_reg.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_reg, mx(xmin), my(sc.reg_slope * xmin + sc.reg_intercept),
                       mx(xmax), my(sc.reg_slope * xmax + sc.reg_intercept));
        }

        // Data curve & markers
        std::vector<Gdiplus::PointF> pts;
        pts.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            if (std::isfinite(sc.log10_scale[i]) && std::isfinite(yvals[i])) {
                pts.push_back(Gdiplus::PointF(mx(sc.log10_scale[i]), my(yvals[i])));
            }
        }
        Gdiplus::Pen p_line(Gdiplus::Color(220, 14, 118, 185), 1.4f);
        if (pts.size() >= 2) g.DrawLines(&p_line, pts.data(), static_cast<INT>(pts.size()));
        Gdiplus::SolidBrush pt_br(Gdiplus::Color(255, 11, 85, 148));
        for (const auto& pt : pts) {
            g.FillEllipse(&pt_br, pt.X - 3.0f, pt.Y - 3.0f, 6.0f, 6.0f);
        }

        if (sc.src_crossover_um > 0.0) {
            double lx = std::log10(sc.src_crossover_um);
            if (lx >= xmin && lx <= xmax) {
                Gdiplus::Pen p_src(Gdiplus::Color(200, 217, 119, 6), 1.2f);
                p_src.SetDashStyle(Gdiplus::DashStyleDashDot);
                g.DrawLine(&p_src, mx(lx), static_cast<Gdiplus::REAL>(padT), mx(lx), static_cast<Gdiplus::REAL>(padT + pH));
            }
        }

        Gdiplus::Pen p_box(Gdiplus::Color(255, 35, 45, 55), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, pH);
        detail::draw_left_axis_text(g, f_ax, br_dim, use_excess ? L"log10(\x0394A)" : L"log10(Ar)", padL, static_cast<Gdiplus::REAL>(padT - 17), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(ymax).c_str(), padL, static_cast<Gdiplus::REAL>(padT + 2), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(ymin).c_str(), padL, static_cast<Gdiplus::REAL>(padT + pH - 13), 14.0f);
        g.DrawString(m11::i18n::Tr(L"log10(尺度 s / µm)", L"log10(Scale s / µm)"), -1, &f_zh, Gdiplus::PointF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT + pH + 5)), &br_dim);

        wchar_t info[192]{};
        std::swprintf(info, 192,
                      m11::i18n::IsEnglish() ? L"Fractal Dim Ds: %.4f\nSmfc: %ls\nSrc: %ls µm\nR²: %.4f" : L"分形维数 Ds: %.4f\nSmfc: %ls\nSrc: %ls µm\nR²: %.4f",
                      sc.fractal_dim_ds, fmt_num(sc.smfc).c_str(), fmt_num(sc.src_crossover_um).c_str(), sc.r_squared);
        Gdiplus::RectF meas{};
        g.MeasureString(info, -1, &f_zh, Gdiplus::RectF(0.0f, 0.0f, 220.0f, 220.0f), &meas);
        const Gdiplus::REAL cw = (std::max)(132.0f, (std::min)(static_cast<Gdiplus::REAL>(pW - 12), meas.Width + 14.0f));
        const Gdiplus::REAL ch = (std::max)(72.0f, (std::min)(static_cast<Gdiplus::REAL>(pH - 12), meas.Height + 12.0f));
        const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(padL + pW) - cw - 6.0f;
        const Gdiplus::REAL by = static_cast<Gdiplus::REAL>(padT + 6);
        Gdiplus::SolidBrush card_br(Gdiplus::Color(238, 245, 250, 255));
        Gdiplus::Pen card_pen(Gdiplus::Color(210, 80, 120, 150), 1.0f);
        g.FillRectangle(&card_br, bx, by, cw, ch);
        g.DrawRectangle(&card_pen, bx, by, cw, ch);
        g.DrawString(info, -1, &f_zh, Gdiplus::RectF(bx + 6.0f, by + 5.0f, cw - 10.0f, ch - 8.0f), nullptr, &br_dim);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 9;
    draw_reserve_selection_chrome(g, W, H, 8, sel_cmp, badge_num, st.frame_border);
}

inline void render_vp_height_hist(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& hh = res.height_hist_study;
    const double z_sc = detail::z_disp_scale(st);
    const wchar_t* zu = detail::z_disp_unit(st);
    wchar_t badge[96]{};
    std::swprintf(badge, 96, L"Sq=%ls %ls | Ssk=%.2f | Sku=%.2f", fmt_num(hh.std_sq_um * z_sc).c_str(), zu, hh.ssk, hh.sku);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(9, 0);
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int padL = 50, padR = 18, padT = 62, padB = 28;
    const int pW = (std::max)(24, W - padL - padR);
    const int pH = (std::max)(24, H - padT - padB);
    const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.4f), Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_zh = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 380) ? 7.1f : 7.6f), Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 48, 62, 76));

    const size_t nb = hh.bin_centers_um.size();
    if (nb >= 2 && hh.prob_pct.size() == nb) {
        double xmin = hh.bin_centers_um.front();
        double xmax = hh.bin_centers_um.back();
        if (xmax - xmin < 1e-9) { xmin -= 0.5; xmax += 0.5; }
        double pmax = 1e-6;
        for (double p : hh.prob_pct) if (std::isfinite(p)) pmax = (std::max)(pmax, p);
        for (double p : hh.gauss_fit_pct) if (std::isfinite(p)) pmax = (std::max)(pmax, p);
        pmax *= 1.12;

        auto mx = [&](double x) { return static_cast<Gdiplus::REAL>(padL + (std::clamp)(std::isfinite(x) ? ((x - xmin) / (xmax - xmin)) : 0.0, 0.0, 1.0) * pW); };
        auto my = [&](double p) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)(std::isfinite(p) ? p : 0.0, 0.0, pmax) / pmax) * pH); };

        const Gdiplus::REAL bw = (std::max)(1.5f, static_cast<Gdiplus::REAL>(pW) / static_cast<Gdiplus::REAL>(nb) - 0.8f);
        Gdiplus::SolidBrush br_bar(Gdiplus::Color(195, 72, 152, 224));
        Gdiplus::Pen p_bar(Gdiplus::Color(220, 28, 86, 138), 0.7f);
        for (size_t i = 0; i < nb; ++i) {
            const Gdiplus::REAL x = mx(hh.bin_centers_um[i]) - bw * 0.5f;
            const Gdiplus::REAL y = my(hh.prob_pct[i]);
            const Gdiplus::REAL bh = static_cast<Gdiplus::REAL>(padT + pH) - y;
            if (bh > 0.5f) {
                g.FillRectangle(&br_bar, x, y, bw, bh);
                g.DrawRectangle(&p_bar, x, y, bw, bh);
            }
        }

        if (hh.gauss_fit_pct.size() == nb) {
            std::vector<Gdiplus::PointF> gpts(nb);
            for (size_t i = 0; i < nb; ++i) {
                gpts[i] = Gdiplus::PointF(mx(hh.bin_centers_um[i]), my(hh.gauss_fit_pct[i]));
            }
            Gdiplus::Pen p_gauss(Gdiplus::Color(245, 220, 62, 30), 1.9f);
            g.DrawLines(&p_gauss, gpts.data(), static_cast<INT>(gpts.size()));
        }

        if (hh.mean_um >= xmin && hh.mean_um <= xmax) {
            Gdiplus::Pen p_mean(Gdiplus::Color(200, 22, 145, 65), 1.3f);
            p_mean.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_mean, mx(hh.mean_um), static_cast<Gdiplus::REAL>(padT), mx(hh.mean_um), static_cast<Gdiplus::REAL>(padT + pH));
        }

        Gdiplus::Pen p_box(Gdiplus::Color(255, 35, 45, 55), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, pH);
        detail::draw_left_axis_text(g, f_ax, br_dim, L"%", padL, static_cast<Gdiplus::REAL>(padT - 17), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(pmax).c_str(), padL, static_cast<Gdiplus::REAL>(padT + 2), 14.0f);
        wchar_t xrng[80]{};
        std::swprintf(xrng, 80, m11::i18n::IsEnglish() ? L"Height: %ls .. %ls %ls" : L"高度: %ls .. %ls %ls",
                      fmt_num(hh.min_um * z_sc).c_str(), fmt_num(hh.max_um * z_sc).c_str(), zu);
        g.DrawString(xrng, -1, &f_ax, Gdiplus::PointF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT + pH + 5)), &br_dim);

        wchar_t info[192]{};
        std::swprintf(info, 192,
                      m11::i18n::IsEnglish() ? L"Mean: %ls %ls\nSq: %ls %ls\nSsk: %.3f\nSku: %.3f" : L"均值: %ls %ls\nSq: %ls %ls\nSsk: %.3f\nSku: %.3f",
                      fmt_num(hh.mean_um * z_sc).c_str(), zu, fmt_num(hh.std_sq_um * z_sc).c_str(), zu, hh.ssk, hh.sku);
        Gdiplus::RectF meas{};
        g.MeasureString(info, -1, &f_zh, Gdiplus::RectF(0.0f, 0.0f, 220.0f, 220.0f), &meas);
        const Gdiplus::REAL cw = (std::max)(128.0f, (std::min)(static_cast<Gdiplus::REAL>(pW - 12), meas.Width + 14.0f));
        const Gdiplus::REAL ch = (std::max)(72.0f, (std::min)(static_cast<Gdiplus::REAL>(pH - 12), meas.Height + 12.0f));
        const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(padL + pW) - cw - 6.0f;
        const Gdiplus::REAL by = static_cast<Gdiplus::REAL>(padT + 6);
        Gdiplus::SolidBrush card_br(Gdiplus::Color(238, 245, 250, 255));
        Gdiplus::Pen card_pen(Gdiplus::Color(210, 80, 120, 150), 1.0f);
        g.FillRectangle(&card_br, bx, by, cw, ch);
        g.DrawRectangle(&card_pen, bx, by, cw, ch);
        g.DrawString(info, -1, &f_zh, Gdiplus::RectF(bx + 6.0f, by + 5.0f, cw - 10.0f, ch - 8.0f), nullptr, &br_dim);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 10;
    draw_reserve_selection_chrome(g, W, H, 9, sel_cmp, badge_num, st.frame_border);
}

inline void render_vp_params_table(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    int study_submode = 0,
    bool grid_has_nmp = false
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const bool exp = detail::is_exporting(st);
    const bool bench = (st.layout_mode == 3 || study_submode == 3);
    struct WsRowSpec {
        const wchar_t* sym;
        const wchar_t* zh;
        const wchar_t* en;
        const wchar_t* unit;
        double val;
    };
    const double z_sc = detail::z_disp_scale(st);
    const wchar_t* zu = detail::z_disp_unit(st);
    const auto& ws = res.watershed_study;
    const WsRowSpec ws_specs[9] = {
        {L"Spd",  L"波峰密度 (分水岭)", L"Peak density",        L"1/mm²", ws.spd * 1e6},
        {L"Spc",  L"算术平均峰曲率",    L"Mean peak curvature", L"1/µm",  ws.spc},
        {L"S10z", L"十点高度 (分水岭)", L"Ten-point height",    zu,       ws.s10z * z_sc},
        {L"S5p",  L"五点峰高",          L"Five-point peak ht",  zu,       ws.s5p * z_sc},
        {L"S5v",  L"五点谷深",          L"Five-point pit depth", zu,      ws.s5v * z_sc},
        {L"Sda",  L"平均闭合谷面积",    L"Mean dale area",      L"µm²",   ws.sda},
        {L"Sha",  L"平均闭合峰面积",    L"Mean hill area",      L"µm²",   ws.sha},
        {L"Sdv",  L"平均闭合谷体积",    L"Mean dale volume",    L"µm³",   ws.sdv},
        {L"Shv",  L"平均闭合峰体积",    L"Mean hill volume",    L"µm³",   ws.shv},
    };
    const bool en_ui = m11::i18n::IsEnglish();
    const bool tol_active = st.tol_enabled && st.tol_param_idx >= 0 && st.tol_param_idx < mt::kParamCount;
    const double tol_inspected_val = tol_active ? res.all41[st.tol_param_idx] : 0.0;
    const bool tol_overall_pass = tol_active && std::isfinite(tol_inspected_val) &&
                                  (tol_inspected_val >= st.tol_min) && (tol_inspected_val <= st.tol_max);
    wchar_t tol_range_buf[64]{};
    if (tol_active) {
        const double tol_sc = (st.display_z_in_nm && detail::is_linear_z_param_idx(st.tol_param_idx)) ? 1000.0 : 1.0;
        std::swprintf(tol_range_buf, 64, L"[%.3g..%.3g]", st.tol_min * tol_sc, st.tol_max * tol_sc);
    }
    auto draw_qc_pill = [&](Gdiplus::REAL px, Gdiplus::REAL py, Gdiplus::REAL pw, Gdiplus::REAL ph,
                            const wchar_t* label, bool pass, bool dark_hdr = false) {
        Gdiplus::SolidBrush pbr(pass ? Gdiplus::Color(255, 22, 163, 74) : Gdiplus::Color(255, 220, 38, 38));
        Gdiplus::Pen ppen(dark_hdr ? Gdiplus::Color(235, 255, 255, 255) : Gdiplus::Color(220, 255, 255, 255), 1.0f);
        Gdiplus::SolidBrush ptxt(Gdiplus::Color(255, 255, 255, 255));
        detail::fill_round_rect(g, px, py, pw, ph, (std::min)(4.5f, ph * 0.45f), pbr, &ppen);
        const Gdiplus::Font& f_pill = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((ph >= 15.0f) ? 6.8f : 6.1f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString(label, -1, &f_pill, Gdiplus::RectF(px, py, pw, ph), &sf_c, &ptxt);
    };

    if (bench) {
        struct BenchRow {
            std::wstring sym;
            std::wstring val;
            std::wstring unit;
            std::wstring desc;
            int param_idx = -1;
        };
        std::vector<BenchRow> brows;
        brows.push_back({L"Sq",  fmt_sig4(res.all41[1] * z_sc), zu, en_ui ? L"Root mean square height" : L"均方根高度", 1});
        brows.push_back({L"Sz",  fmt_sig4(res.all41[2] * z_sc), zu, en_ui ? L"Maximum height" : L"最大高度", 2});
        brows.push_back({L"Sa",  fmt_sig4(res.all41[0] * z_sc), zu, en_ui ? L"Arithmetical mean height" : L"算术平均高度", 0});
        brows.push_back({L"Sdr", fmt_sig4(res.all41[8]), L"%",  en_ui ? L"Developed interfacial ratio" : L"展开的界面面积比", 8});
        if (tol_active) {
            bool found_tol = false;
            for (const auto& br_it : brows) {
                if (br_it.param_idx == st.tol_param_idx) { found_tol = true; break; }
            }
            if (!found_tol) {
                const wchar_t* tzh = L"";
                const auto& tmeta = mt::get_param_meta(st.tol_param_idx, &tzh);
                const wchar_t* tsym = (st.tol_param_idx == 39) ? L"Spd_loc" : tmeta.symbol;
                const bool tol_scale_z = st.display_z_in_nm && detail::is_linear_z_param_idx(st.tol_param_idx);
                const double tol_disp_v = tol_scale_z ? (res.all41[st.tol_param_idx] * 1000.0) : res.all41[st.tol_param_idx];
                const wchar_t* tol_disp_u = tol_scale_z ? L"nm" : tmeta.unit;
                brows.push_back({tsym, fmt_sig4(tol_disp_v), tol_disp_u,
                                 en_ui ? (tmeta.desc ? tmeta.desc : L"") : (tzh ? tzh : L""), st.tol_param_idx});
            }
        }
        for (const auto& cv : st.custom_vars_snapshot) {
            brows.push_back({cv.name, fmt_sig4(cv.value), cv.unit, cv.expr, -1});
        }
        if (ws.valid && H >= 260) {
            for (const auto& wr : ws_specs) {
                brows.push_back({wr.sym, fmt_sig4(wr.val), wr.unit, en_ui ? wr.en : wr.zh, -1});
            }
        }

        const int tx = 2, ty0 = 7, tw = (std::max)(80, W - 4);
        const int extra_nmp_row = grid_has_nmp ? 1 : 0;
        const int total_rows = static_cast<int>(brows.size()) + 1 + extra_nmp_row;
        const int rh = (std::clamp)((H - ty0 - 2) / (std::max)(1, total_rows), 15, 28);

        Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 14, 99, 119));
        Gdiplus::SolidBrush br_zebra(Gdiplus::Color(255, 238, 246, 248));
        Gdiplus::SolidBrush br_tol_pass(Gdiplus::Color(255, 232, 245, 233)); // #E8F5E9
        Gdiplus::SolidBrush br_tol_fail(Gdiplus::Color(255, 255, 235, 238)); // #FFEBEE
        Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 22, 28, 36));
        Gdiplus::SolidBrush br_desc(Gdiplus::Color(255, 110, 122, 134));
        Gdiplus::Pen p_sep(Gdiplus::Color(255, 212, 224, 232), 1.0f);

        const float pt_hdr  = (rh < 18) ? 8.8f : 10.0f;
        const float pt_body = (rh < 18) ? 8.4f : 9.5f;
        const float pt_desc = (rh < 18) ? 8.2f : 9.2f;
        const Gdiplus::Font& f_hdr = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, pt_hdr, Gdiplus::FontStyleBold);
        const Gdiplus::Font& f_sym = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, pt_body, Gdiplus::FontStyleBold);
        const Gdiplus::Font& f_val = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, pt_body, Gdiplus::FontStyleRegular);
        const Gdiplus::Font& f_desc = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, pt_desc, Gdiplus::FontStyleItalic);

        Gdiplus::StringFormat sf_l, sf_r;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        g.FillRectangle(&br_hdr, tx, ty0, tw, rh);
        const int sel_cmp_hdr = (selected_override != -2) ? selected_override : st.selected_vp;
        const bool badge_visible = (!exp) && (sel_cmp_hdr == 10);
        const wchar_t* hdr_txt = (title_override && title_override[0])
            ? title_override
            : (en_ui ? L"ISO 25178-2 - Primary Surface" : L"ISO 25178-2 - 主要表面");
        const Gdiplus::REAL qc_hdr_w = tol_active ? ((tw >= 200) ? 58.0f : 48.0f) : 0.0f;
        const Gdiplus::REAL hdr_w = (std::max)(24.0f, static_cast<Gdiplus::REAL>(tw) - (badge_visible ? 50.0f : 16.0f) - (tol_active ? (qc_hdr_w + 6.0f) : 0.0f));
        g.DrawString(hdr_txt, -1, &f_hdr,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 8), static_cast<Gdiplus::REAL>(ty0),
                                    hdr_w, static_cast<Gdiplus::REAL>(rh)),
                     &sf_l, &br_wh);
        if (tol_active && tw >= 140) {
            const Gdiplus::REAL qph = (std::clamp)(static_cast<Gdiplus::REAL>(rh) - 4.0f, 12.0f, 17.0f);
            const Gdiplus::REAL qpx = static_cast<Gdiplus::REAL>(tx + tw) - (badge_visible ? 50.0f : 6.0f) - qc_hdr_w;
            const Gdiplus::REAL qpy = static_cast<Gdiplus::REAL>(ty0) + (static_cast<Gdiplus::REAL>(rh) - qph) * 0.5f;
            draw_qc_pill(qpx, qpy, qc_hdr_w, qph, tol_overall_pass ? L"QC: PASS" : L"QC: FAIL", tol_overall_pass, true);
        }

        const int w_sym  = (tw >= 250) ? (std::clamp)(tw * 18 / 100, 48, 76) : (std::max)(38, tw * 25 / 100);
        const int w_val  = (tw >= 250) ? (std::clamp)(tw * 28 / 100, 70, 102) : (std::max)(56, tw * 42 / 100);
        const int w_unit = (tw >= 250) ? (std::clamp)(tw * 14 / 100, 36, 56) : (std::max)(30, tw * 20 / 100);
        const int x_val = tx + w_sym;
        const int x_unit = x_val + w_val;
        const int x_desc = x_unit + w_unit;
        const bool show_desc = (tx + tw - x_desc >= 32);

        const int nmp_reserve = grid_has_nmp ? rh : 0;
        for (size_t i = 0; i < brows.size(); ++i) {
            const int yy = ty0 + static_cast<int>(i + 1) * rh;
            if (yy + rh > H - 2 - nmp_reserve) break;
            const auto& r = brows[i];
            const bool row_tol = tol_active && (r.param_idx == st.tol_param_idx);
            const bool row_pass = row_tol && tol_overall_pass;
            Gdiplus::SolidBrush* row_bg = row_tol ? (row_pass ? &br_tol_pass : &br_tol_fail)
                                                  : ((i % 2 == 1) ? &br_zebra : &bg);
            g.FillRectangle(row_bg, tx, yy, tw, rh);
            g.DrawLine(&p_sep, tx, yy + rh, tx + tw, yy + rh);
            if (show_desc) {
                g.DrawLine(&p_sep, x_desc - 4, yy, x_desc - 4, yy + rh);
            }

            g.DrawString(r.sym.c_str(), -1, &f_sym,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 6), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>((std::max)(16, w_sym - 8)), static_cast<Gdiplus::REAL>(rh)),
                         &sf_l, &br_ink);
            g.DrawString(r.val.c_str(), -1, &f_val,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(x_val), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>((std::max)(16, w_val - 4)), static_cast<Gdiplus::REAL>(rh)),
                         &sf_r, &br_ink);
            if (row_tol) {
                const Gdiplus::REAL pill_w = (tw >= 220) ? 38.0f : 32.0f;
                const Gdiplus::REAL pill_h = (std::clamp)(static_cast<Gdiplus::REAL>(rh) - 4.0f, 11.0f, 15.0f);
                const Gdiplus::REAL pill_x = static_cast<Gdiplus::REAL>(tx + tw) - pill_w - 4.0f;
                const Gdiplus::REAL pill_y = static_cast<Gdiplus::REAL>(yy) + (static_cast<Gdiplus::REAL>(rh) - pill_h) * 0.5f;
                const wchar_t* plbl = en_ui ? (row_pass ? L"PASS" : L"FAIL") : (row_pass ? L"合格" : L"超差");
                const int unit_w = show_desc ? (std::max)(14, w_unit - 6) : (std::max)(10, static_cast<int>(pill_x) - x_unit - 6);
                g.DrawString(r.unit.c_str(), -1, &f_val,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(x_unit + 4), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(unit_w), static_cast<Gdiplus::REAL>(rh)),
                             &sf_l, &br_ink);
                if (show_desc) {
                    const Gdiplus::REAL rng_w = pill_x - static_cast<Gdiplus::REAL>(x_desc + 4);
                    if (rng_w >= 20.0f) {
                        const std::wstring sym_rng = (rng_w >= 62.0f) ? (r.sym + L" " + tol_range_buf) : std::wstring(tol_range_buf);
                        g.DrawString(sym_rng.c_str(), -1, &f_desc,
                                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(x_desc + 2), static_cast<Gdiplus::REAL>(yy), rng_w, static_cast<Gdiplus::REAL>(rh)),
                                     &sf_l, &br_desc);
                    }
                }
                draw_qc_pill(pill_x, pill_y, pill_w, pill_h, plbl, row_pass, false);
            } else {
                g.DrawString(r.unit.c_str(), -1, &f_val,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(x_unit + 4), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>((std::max)(14, w_unit - 6)), static_cast<Gdiplus::REAL>(rh)),
                             &sf_l, &br_ink);
                if (show_desc) {
                    g.DrawString(r.desc.c_str(), -1, &f_desc,
                                 Gdiplus::RectF(static_cast<Gdiplus::REAL>(x_desc + 2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>((std::max)(20, tx + tw - x_desc - 6)), static_cast<Gdiplus::REAL>(rh)),
                                 &sf_l, &br_desc);
                }
            }
        }

        if (grid_has_nmp) {
            const int yy_info = (std::min)(H - rh - 2, ty0 + static_cast<int>(brows.size() + 1) * rh);
            if (yy_info > ty0 + rh) {
                g.FillRectangle(&bg, tx, yy_info, tw, rh);
                g.DrawLine(&p_sep, tx, yy_info + rh, tx + tw, yy_info + rh);
                Gdiplus::SolidBrush br_info_lbl(Gdiplus::Color(255, 14, 99, 119));
                g.DrawString(en_ui ? L"Info" : L"\x4FE1\x606F", -1, &f_sym,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 6), static_cast<Gdiplus::REAL>(yy_info), static_cast<Gdiplus::REAL>((std::max)(16, w_sym - 8)), static_cast<Gdiplus::REAL>(rh)),
                             &sf_l, &br_info_lbl);
                const wchar_t* nmp_msg = en_ui
                    ? L"The studiable contains non-measured points. Calculations are performed only on measured points."
                    : L"\x6848\x4F8B\x6750\x6599\x5305\x542B\x975E\x6D4B\x91CF\x70B9\x3002\x4EC5\x6839\x636E\x6D4B\x91CF\x70B9\x8BA1\x7B97\x7ED3\x679C";
                g.DrawString(nmp_msg, -1, &f_val,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(x_val), static_cast<Gdiplus::REAL>(yy_info), static_cast<Gdiplus::REAL>((std::max)(40, tx + tw - x_val - 6)), static_cast<Gdiplus::REAL>(rh)),
                             &sf_l, &br_ink);
            }
        }

        const int sel_cmp = exp ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
        const int badge_num = (badge_override > 0) ? badge_override : 3;
        draw_reserve_selection_chrome(g, W, H, 10, sel_cmp, badge_num, st.frame_border, true, exp);
        return;
    }

    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(10, study_submode);
    wchar_t badge[64]{};
    std::swprintf(badge, 64, en_ui ? L"Sa=%ls %ls | +Custom:%zu" : L"Sa=%ls %ls | +自定义:%zu",
                  fmt_num(res.all41[0] * z_sc).c_str(), zu, st.custom_vars_snapshot.size());
    if (st.frame_title) {
        if (tol_active && W >= 190) {
            draw_frame_header(g, W, title, (W >= 230) ? L"            " : L"");
            const Gdiplus::REAL right_margin = (detail::g_reserve_quick_max_in_header && W >= 110) ? 40.0f : 16.0f;
            const Gdiplus::REAL qc_pw = (W >= 240) ? 62.0f : 52.0f;
            const Gdiplus::REAL qc_px = static_cast<Gdiplus::REAL>(W) - right_margin - qc_pw;
            draw_qc_pill(qc_px, 25.5f, qc_pw, 16.0f, tol_overall_pass ? L"QC: PASS" : L"QC: FAIL", tol_overall_pass, false);
            if (W >= 420) {
                const Gdiplus::Font& f_b = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.6f), Gdiplus::FontStyleRegular);
                Gdiplus::SolidBrush bbr(Gdiplus::Color(255, 18, 92, 130));
                Gdiplus::StringFormat sf_br;
                sf_br.SetAlignment(Gdiplus::StringAlignmentFar);
                sf_br.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_br.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                const Gdiplus::REAL sb_w = 135.0f;
                g.DrawString(badge, -1, &f_b,
                             Gdiplus::RectF(qc_px - sb_w - 6.0f, 23.0f, sb_w, 21.0f),
                             &sf_br, &bbr);
            }
        } else {
            draw_frame_header(g, W, title, badge);
        }
    }

    struct RowItem {
        std::wstring sym;
        std::wstring zh;
        std::wstring val;
        std::wstring unit;
        bool is_custom = false;
        int param_idx = -1;
        int tol_state = 0; // 0:none, 1:pass, -1:fail
    };
    std::vector<RowItem> items;
    auto push_idx = [&](int idx41, bool front = false) {
        const wchar_t* zh = L"";
        const auto& meta = mt::get_param_meta(idx41, &zh);
        const wchar_t* sym = (idx41 == 39) ? L"Spd_loc" : meta.symbol;
        int tstate = 0;
        if (tol_active && idx41 == st.tol_param_idx) {
            tstate = tol_overall_pass ? 1 : -1;
        }
        const bool scale_z = st.display_z_in_nm && detail::is_linear_z_param_idx(idx41);
        const double disp_v = scale_z ? (res.all41[idx41] * 1000.0) : res.all41[idx41];
        const wchar_t* disp_u = scale_z ? L"nm" : meta.unit;
        RowItem row{sym, en_ui ? (meta.desc ? meta.desc : L"") : (zh ? zh : L""), fmt_num(disp_v), disp_u, false, idx41, tstate};
        if (front) items.insert(items.begin(), std::move(row));
        else items.push_back(std::move(row));
    };

    if (study_submode == 1) {
        for (int i = 0; i <= 20; ++i) push_idx(i);
        const int end_fn = ws.valid ? 38 : 40;
        for (int i = 36; i <= end_fn; ++i) push_idx(i);
    } else if (study_submode == 2) {
        for (int i = 21; i <= 35; ++i) push_idx(i);
    } else {
        static constexpr int kCurated[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 17, 18, 19, 20, 21, 22, 23, 36, 37, 38, 39};
        for (int idx : kCurated) {
            if (ws.valid && idx == 39) continue;
            push_idx(idx);
        }
    }
    if (tol_active) {
        bool has_tol_row = false;
        for (const auto& it : items) {
            if (it.param_idx == st.tol_param_idx) { has_tol_row = true; break; }
        }
        if (!has_tol_row) {
            push_idx(st.tol_param_idx, true);
        }
    }
    if ((study_submode == 0 || study_submode == 1) && ws.valid) {
        for (const auto& wr : ws_specs) {
            items.push_back({wr.sym, en_ui ? wr.en : wr.zh, fmt_num(wr.val), wr.unit, false, -1, 0});
        }
    }
    for (const auto& cv : st.custom_vars_snapshot) {
        items.push_back({cv.name, cv.expr, fmt_num(cv.value), cv.unit, true, -1, 0});
    }

    const int tx = 14, ty0 = 52;
    const int tw = (std::max)(80, W - 28);
    const int info_bar_h = grid_has_nmp ? 22 : 0;
    const int th_avail = (std::max)(40, H - ty0 - 14 - info_bar_h);
    const int cols = (W >= 460 && items.size() > 12) ? 2 : 1;
    const int col_gap = 10;
    const int cw = (cols == 2) ? ((tw - col_gap) / 2) : tw;
    const int rows_per_col = (cols == 2) ? static_cast<int>((items.size() + 1) / 2) : static_cast<int>(items.size());
    const int rh = (std::clamp)(th_avail / (std::max)(1, rows_per_col + 1), 17, 26);

    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 11, 85, 108));
    Gdiplus::SolidBrush br_alt(Gdiplus::Color(255, 240, 246, 251));
    Gdiplus::SolidBrush br_cust(Gdiplus::Color(255, 255, 249, 225));
    Gdiplus::SolidBrush br_tol_pass(Gdiplus::Color(255, 232, 245, 233)); // #E8F5E9
    Gdiplus::SolidBrush br_tol_fail(Gdiplus::Color(255, 255, 235, 238)); // #FFEBEE
    Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 25, 35, 45));
    Gdiplus::Pen p_tbl(Gdiplus::Color(255, 145, 168, 184), 1.0f);
    const float pt_nb_hdr = (rh < 20) ? 8.6f : 10.0f;
    const float pt_nb_txt = (rh < 20) ? 8.2f : 9.5f;
    const Gdiplus::Font& f_hb = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, pt_nb_hdr, Gdiplus::FontStyleBold);
    const Gdiplus::Font& f_txt = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, pt_nb_txt, Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_val = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, pt_nb_txt, Gdiplus::FontStyleRegular);
    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    Gdiplus::StringFormat sf_r;
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    for (int c = 0; c < cols; ++c) {
        const int x0 = tx + c * (cw + col_gap);
        const bool show_name = (cw >= 230);
        const int w_sym  = show_name ? (cw * 24 / 100) : (std::max)(36, cw * 28 / 100);
        const int w_name = show_name ? (cw * 34 / 100) : 0;
        const int w_val  = show_name ? (cw * 24 / 100) : (std::max)(50, cw * 46 / 100);
        const int w_unit = cw - w_sym - w_name - w_val;

        g.FillRectangle(&br_hdr, x0, ty0, cw, rh);
        g.DrawRectangle(&p_tbl, x0, ty0, cw, rh);
        g.DrawString(en_ui ? L"Symbol" : L"符号", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + 3), static_cast<Gdiplus::REAL>(ty0), static_cast<Gdiplus::REAL>(w_sym - 4), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_wh);
        if (show_name) {
            g.DrawString(en_ui ? L"Name" : L"名称", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + 3), static_cast<Gdiplus::REAL>(ty0), static_cast<Gdiplus::REAL>(w_name - 4), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_wh);
        }
        g.DrawString(en_ui ? L"Value" : L"数值", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + w_name + 2), static_cast<Gdiplus::REAL>(ty0), static_cast<Gdiplus::REAL>(w_val - 4), static_cast<Gdiplus::REAL>(rh)), &sf_r, &br_wh);
        g.DrawString(en_ui ? L"Unit" : L"单位", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + w_name + w_val + 3), static_cast<Gdiplus::REAL>(ty0), static_cast<Gdiplus::REAL>(w_unit - 4), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_wh);

        for (int r = 0; r < rows_per_col; ++r) {
            const size_t idx = static_cast<size_t>(c * rows_per_col + r);
            if (idx >= items.size()) break;
            const int yy = ty0 + (r + 1) * rh;
            if (yy + rh > H - 10) break;
            const auto& it = items[idx];
            Gdiplus::SolidBrush* row_bg = (it.tol_state > 0) ? &br_tol_pass
                                        : ((it.tol_state < 0) ? &br_tol_fail
                                        : (it.is_custom ? &br_cust : ((r % 2 == 1) ? &br_alt : &bg)));
            g.FillRectangle(row_bg, x0, yy, cw, rh);
            g.DrawRectangle(&p_tbl, x0, yy, cw, rh);
            g.DrawLine(&p_tbl, x0 + w_sym, yy, x0 + w_sym, yy + rh);
            if (show_name) {
                g.DrawLine(&p_tbl, x0 + w_sym + w_name, yy, x0 + w_sym + w_name, yy + rh);
            }
            g.DrawLine(&p_tbl, x0 + w_sym + w_name + w_val, yy, x0 + w_sym + w_name + w_val, yy + rh);

            g.DrawString(it.sym.c_str(), -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + 3), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(w_sym - 4), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
            if (it.tol_state != 0) {
                const bool rpass = (it.tol_state > 0);
                const wchar_t* plbl = en_ui ? (rpass ? L"PASS" : L"FAIL") : (rpass ? L"合格" : L"超差");
                const Gdiplus::REAL pill_w = show_name ? 34.0f : 29.0f;
                const Gdiplus::REAL pill_h = (std::clamp)(static_cast<Gdiplus::REAL>(rh) - 4.0f, 11.0f, 14.0f);
                const Gdiplus::REAL pill_y = static_cast<Gdiplus::REAL>(yy) + (static_cast<Gdiplus::REAL>(rh) - pill_h) * 0.5f;
                if (show_name) {
                    const Gdiplus::REAL pill_x = static_cast<Gdiplus::REAL>(x0 + w_sym + w_name) - pill_w - 3.0f;
                    const Gdiplus::REAL txt_w_name = (std::max)(12.0f, pill_x - static_cast<Gdiplus::REAL>(x0 + w_sym + 4));
                    const std::wstring name_spec = tol_range_buf[0]
                        ? ((txt_w_name >= 106.0f) ? (it.sym + L" " + tol_range_buf + L" " + it.zh) : (it.sym + L" " + tol_range_buf))
                        : it.zh;
                    g.DrawString(name_spec.c_str(), -1, &f_txt, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + 3), static_cast<Gdiplus::REAL>(yy), txt_w_name, static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
                    draw_qc_pill(pill_x, pill_y, pill_w, pill_h, plbl, rpass, false);
                    g.DrawString(it.val.c_str(), -1, &f_val, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + w_name + 2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(w_val - 4), static_cast<Gdiplus::REAL>(rh)), &sf_r, &br_ink);
                    g.DrawString(it.unit.c_str(), -1, &f_txt, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + w_name + w_val + 3), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(w_unit - 4), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
                } else {
                    const Gdiplus::REAL pill_x = static_cast<Gdiplus::REAL>(x0 + cw) - pill_w - 2.0f;
                    const std::wstring val_spec = tol_range_buf[0] ? (it.val + L" " + tol_range_buf) : it.val;
                    g.DrawString(val_spec.c_str(), -1, &f_val, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + 2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(w_val - 4), static_cast<Gdiplus::REAL>(rh)), &sf_r, &br_ink);
                    const int rem_u = (std::max)(8, static_cast<int>(pill_x) - (x0 + w_sym + w_val + 2));
                    if (rem_u >= 14) {
                        g.DrawString(it.unit.c_str(), -1, &f_txt, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + w_val + 2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(rem_u), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
                    }
                    draw_qc_pill(pill_x, pill_y, pill_w, pill_h, plbl, rpass, false);
                }
            } else {
                if (show_name) {
                    g.DrawString(it.zh.c_str(), -1, &f_txt, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + 3), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(w_name - 4), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
                }
                g.DrawString(it.val.c_str(), -1, &f_val, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + w_name + 2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(w_val - 4), static_cast<Gdiplus::REAL>(rh)), &sf_r, &br_ink);
                g.DrawString(it.unit.c_str(), -1, &f_txt, Gdiplus::RectF(static_cast<Gdiplus::REAL>(x0 + w_sym + w_name + w_val + 3), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(w_unit - 4), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
            }
        }
    }

    if (grid_has_nmp && H >= ty0 + rh + 24) {
        const int iy = H - 25;
        const int iw = 44;
        g.FillRectangle(&bg, tx, iy, tw, 20);
        g.DrawRectangle(&p_tbl, tx, iy, tw, 20);
        Gdiplus::SolidBrush br_info_lbl(Gdiplus::Color(255, 11, 85, 108));
        g.DrawString(en_ui ? L"Info" : L"\x4FE1\x606F", -1, &f_hb,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 4), static_cast<Gdiplus::REAL>(iy), static_cast<Gdiplus::REAL>(iw), 20.0f),
                     &sf_l, &br_info_lbl);
        const wchar_t* nmp_msg = en_ui
            ? L"The studiable contains non-measured points. Calculations are performed only on measured points."
            : L"\x6848\x4F8B\x6750\x6599\x5305\x542B\x975E\x6D4B\x91CF\x70B9\x3002\x4EC5\x6839\x636E\x6D4B\x91CF\x70B9\x8BA1\x7B97\x7ED3\x679C";
        g.DrawString(nmp_msg, -1, &f_txt,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + iw + 4), static_cast<Gdiplus::REAL>(iy), static_cast<Gdiplus::REAL>((std::max)(40, tw - iw - 8)), 20.0f),
                     &sf_l, &br_ink);
    }

    const int sel_cmp = exp ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
    const int badge_num = (badge_override > 0) ? badge_override : 11;
    draw_reserve_selection_chrome(g, W, H, 10, sel_cmp, badge_num, st.frame_border, false, exp);
}

inline void render_vp_identity_card(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(11, 0);
    const bool is_legacy_magic = (grid.format_magic.find(L"DIG") == 0);
    const wchar_t* id_badge = (!grid.format_magic.empty() && !is_legacy_magic)
        ? grid.format_magic.c_str()
        : L"ISO 25178";
    if (st.frame_title) draw_frame_header(g, W, title, id_badge);

    double zmin = std::numeric_limits<double>::infinity(), zmax = -std::numeric_limits<double>::infinity();
    size_t nmp_cnt = 0;
    for (double v : grid.z_um) {
        if (std::isfinite(v)) { zmin = (std::min)(zmin, v); zmax = (std::max)(zmax, v); }
        else ++nmp_cnt;
    }
    if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 0.0; }
    const double nmp_pct = grid.z_um.empty() ? 0.0 : (100.0 * static_cast<double>(nmp_cnt) / static_cast<double>(grid.z_um.size()));

    const int tx = 16, tw = (std::max)(100, W - 32);
    int ty = 54;
    const int rh = (std::clamp)((H - ty - 16) / 8, 20, 28);
    const int c1 = tw * 34 / 100;

    Gdiplus::SolidBrush br_teal(Gdiplus::Color(255, 11, 85, 108));
    Gdiplus::SolidBrush br_pale(Gdiplus::Color(255, 224, 238, 247));
    Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 25, 35, 45));
    Gdiplus::Pen p_tbl(Gdiplus::Color(255, 120, 145, 165), 1.0f);
    const Gdiplus::Font& f_tb = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(9.0f), Gdiplus::FontStyleBold);
    const Gdiplus::Font& f_tr = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(8.8f), Gdiplus::FontStyleRegular);
    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisPath);
    sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    auto draw_row = [&](const wchar_t* k, const wchar_t* v, int style) {
        if (ty + rh > H - 10) return;
        Gdiplus::SolidBrush* rbr = (style == 1) ? &br_teal : (style == 2 ? &br_pale : &bg);
        Gdiplus::SolidBrush* tbr = (style == 1) ? &br_wh : &br_ink;
        g.FillRectangle(rbr, tx, ty, tw, rh);
        g.DrawRectangle(&p_tbl, tx, ty, tw, rh);
        g.DrawLine(&p_tbl, tx + c1, ty, tx + c1, ty + rh);
        g.DrawString(k, -1, &f_tb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 6), static_cast<Gdiplus::REAL>(ty), static_cast<Gdiplus::REAL>(c1 - 8), static_cast<Gdiplus::REAL>(rh)), &sf_l, tbr);
        g.DrawString(v, -1, (style == 1) ? &f_tb : &f_tr, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c1 + 6), static_cast<Gdiplus::REAL>(ty), static_cast<Gdiplus::REAL>(tw - c1 - 8), static_cast<Gdiplus::REAL>(rh)), &sf_l, tbr);
        ty += rh;
    };

    const bool en_id = m11::i18n::IsEnglish();
    const double len_x_id = static_cast<double>((std::max)(1, grid.nx - 1)) * (std::max)(grid.dx_um, 1e-9);
    const double len_y_id = static_cast<double>((std::max)(1, grid.ny - 1)) * (std::max)(grid.dy_um, 1e-9);
    const double z_sc_id = detail::z_disp_scale(st);
    const wchar_t* zu_id = detail::z_disp_unit(st);
    wchar_t b_pts[64]{}, b_step[64]{}, b_dim[112]{}, b_nmp[64]{}, b_core[128]{};
    std::swprintf(b_pts, 64, en_id ? L"%d × %d (%zu pts)" : L"%d × %d (%zu 点)", grid.nx, grid.ny, grid.z_um.size());
    std::swprintf(b_step, 64, L"%.2f × %.2f µm", grid.dx_um, grid.dy_um);
    if (len_x_id >= 2000.0 || len_y_id >= 2000.0) {
        std::swprintf(b_dim, 112, L"%.2f × %.2f mm · Z %ls %ls", len_x_id * 0.001, len_y_id * 0.001, fmt_num((zmax - zmin) * z_sc_id).c_str(), zu_id);
    } else {
        std::swprintf(b_dim, 112, L"%.2f × %.2f µm · Z %ls %ls", len_x_id, len_y_id, fmt_num((zmax - zmin) * z_sc_id).c_str(), zu_id);
    }
    std::swprintf(b_nmp, 64, en_id ? L"%zu pts (%.2f%%)" : L"%zu 点 (%.2f%%)", nmp_cnt, nmp_pct);
    std::swprintf(b_core, 128, L"Sa=%ls | Sq=%ls | Sz=%ls %ls | Sdr=%.2f%%",
                  fmt_num(res.all41[0] * z_sc_id).c_str(), fmt_num(res.all41[1] * z_sc_id).c_str(),
                  fmt_num(res.all41[2] * z_sc_id).c_str(), zu_id, res.all41[8]);

    draw_row(en_id ? L"Sample" : L"样品名称", grid.name.empty() ? (en_id ? L"(Untitled)" : L"(未命名)") : grid.name.c_str(), 1);
    draw_row(en_id ? L"Source File" : L"源文件", grid.filepath.empty() ? (en_id ? L"(Synthetic Standard)" : L"(合成标准样本)") : grid.filepath.c_str(), 0);
    draw_row(en_id ? L"Grid Points" : L"网格点数", b_pts, 0);
    draw_row(en_id ? L"Spacing dx×dy" : L"步长 dx × dy", b_step, 2);
    draw_row(en_id ? L"Size X×Y×Z" : L"物理尺寸 X×Y×Z", b_dim, 0);
    draw_row(en_id ? L"Missing NMP%" : L"未测点 NMP%", b_nmp, 0);
    draw_row(en_id ? L"Core Sa/Sq/Sz" : L"核心 Sa/Sq/Sz/Sdr", b_core, 2);

    const bool exp_id = detail::is_exporting(st);
    const int sel_cmp = exp_id ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
    const int badge_num = (badge_override > 0) ? badge_override : 12;
    draw_reserve_selection_chrome(g, W, H, 11, sel_cmp, badge_num, st.frame_border, false, exp_id);
}

inline void render_vp_ops_summary(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const bool en_ops = m11::i18n::IsEnglish();
    wchar_t badge[48]{};
    std::swprintf(badge, 48, en_ops ? L"%zu Steps" : L"共 %zu 步", st.applied_ops_snapshot.size());
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(12, 0);
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int tx = 16, ty0 = 54, tw = (std::max)(100, W - 32);
    const Gdiplus::Font& f_hb = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.8f), Gdiplus::FontStyleBold);
    const Gdiplus::Font& f_txt = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.6f), Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_val = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.6f), Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 25, 35, 45));

    if (st.applied_ops_snapshot.empty()) {
        Gdiplus::SolidBrush card_br(Gdiplus::Color(255, 242, 247, 252));
        Gdiplus::Pen card_pen(Gdiplus::Color(255, 175, 195, 212), 1.0f);
        g.FillRectangle(&card_br, tx, ty0 + 8, tw, 48);
        g.DrawRectangle(&card_pen, tx, ty0 + 8, tw, 48);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(en_ops ? L"(Raw Surface — No Processing Operators)" : L"(原始表面 — 尚未应用预处理算子)", -1, &f_txt,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx), static_cast<Gdiplus::REAL>(ty0 + 8), static_cast<Gdiplus::REAL>(tw), 48.0f),
                     &sf_c, &br_ink);
    } else {
        const int rh = (std::clamp)((H - ty0 - 34) / (static_cast<int>(st.applied_ops_snapshot.size()) + 1), 17, 24);
        const int c0 = (std::max)(34, tw * 10 / 100);
        const int c1 = tw * 42 / 100;
        const int c2 = tw * 30 / 100;
        const int c3 = tw - c0 - c1 - c2;

        Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 11, 85, 108));
        Gdiplus::SolidBrush br_alt(Gdiplus::Color(255, 240, 246, 251));
        Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::Pen p_tbl(Gdiplus::Color(255, 145, 168, 184), 1.0f);
        Gdiplus::StringFormat sf_l, sf_r;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        g.FillRectangle(&br_hdr, tx, ty0, tw, rh);
        g.DrawRectangle(&p_tbl, tx, ty0, tw, rh);
        g.DrawString(en_ops ? L"#" : L"序号", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 4), static_cast<Gdiplus::REAL>(ty0), static_cast<Gdiplus::REAL>(c0 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_wh);
        g.DrawString(en_ops ? L"Operator" : L"算子名称", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c0 + 4), static_cast<Gdiplus::REAL>(ty0), static_cast<Gdiplus::REAL>(c1 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_wh);
        g.DrawString(en_ops ? L"Parameters" : L"关键参数", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c0 + c1 + 4), static_cast<Gdiplus::REAL>(ty0), static_cast<Gdiplus::REAL>(c2 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_wh);
        g.DrawString(en_ops ? L"Time (ms)" : L"耗时 ms", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c0 + c1 + c2 + 2), static_cast<Gdiplus::REAL>(ty0), static_cast<Gdiplus::REAL>(c3 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_r, &br_wh);

        double total_ms = 0.0;
        for (size_t i = 0; i < st.applied_ops_snapshot.size(); ++i) {
            const auto& op = st.applied_ops_snapshot[i];
            total_ms += op.cpp_ms;
            const int yy = ty0 + static_cast<int>(i + 1) * rh;
            if (yy + rh > H - 24) break;

            wchar_t b_idx[16]{}, b_param[96]{L"-"}, b_ms[32]{};
            std::swprintf(b_idx, 16, L"#%zu", i + 1);
            std::swprintf(b_ms, 32, L"%.2f", op.cpp_ms);
            if (op.op_id == "bandpass_iso") {
                std::swprintf(b_param, 96, L"λs=%.1f, λc=%.1f µm", op.p1, op.p2);
            } else if (op.op_id == "resample") {
                std::swprintf(b_param, 96, en_ops ? L"Scale %.2f×" : L"倍率 %.2f×", op.p1);
            } else if (op.op_id == "tip_deconv") {
                std::swprintf(b_param, 96, L"R=%.2fµm, θ=%.0f°", op.p1, op.p2);
            } else if (op.op_id == "extract_roi") {
                std::swprintf(b_param, 96, L"(%.0f%%,%.0f%%) %.0f×%.0f%%", op.p1, op.p2, op.p3, op.cutoff_um);
            } else if (op.op_id == "threshold") {
                std::swprintf(b_param, 96, L"%.1f..%.1f%%", op.p1, op.p2);
            } else if (op.cutoff_um > 0.0) {
                std::swprintf(b_param, 96, L"λc=%.1f µm%ls", op.cutoff_um, op.waviness_band ? L" (W)" : L"");
            } else if (op.p1 != 0.0) {
                std::swprintf(b_param, 96, L"p1=%.2f", op.p1);
            }

            g.FillRectangle((i % 2 == 1) ? &br_alt : &bg, tx, yy, tw, rh);
            g.DrawRectangle(&p_tbl, tx, yy, tw, rh);
            g.DrawString(b_idx, -1, &f_val, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 4), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(c0 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
            g.DrawString(op.label.c_str(), -1, &f_txt, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c0 + 4), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(c1 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
            g.DrawString(b_param, -1, &f_val, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c0 + c1 + 4), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(c2 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
            g.DrawString(b_ms, -1, &f_val, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c0 + c1 + c2 + 2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(c3 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_r, &br_ink);
        }

        wchar_t ftr[64]{};
        std::swprintf(ftr, 64, en_ops ? L"Total Processing Time: %.2f ms" : L"累计计算耗时: %.2f ms", total_ms);
        g.DrawString(ftr, -1, &f_txt, Gdiplus::PointF(static_cast<Gdiplus::REAL>(tx), static_cast<Gdiplus::REAL>(H - 22)), &br_ink);
    }

    const bool exp_ops = detail::is_exporting(st);
    const int sel_cmp = exp_ops ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
    const int badge_num = (badge_override > 0) ? badge_override : 13;
    draw_reserve_selection_chrome(g, W, H, 12, sel_cmp, badge_num, st.frame_border, false, exp_ops);
}

inline void render_vp_volume_diagram(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    RECT* out_local_vol_rc = nullptr
) {
    if (out_local_vol_rc) *out_local_vol_rc = RECT{0, 0, 0, 0};
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& ab = res.abbott_study;
    wchar_t badge[96]{};
    std::swprintf(badge, 96, L"Vmp=%ls | Vvv=%ls", fmt_num(res.all41[17]).c_str(), fmt_num(res.all41[20]).c_str());
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(13, 0);
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int padL = 56, padR = 16, padT = 62, padB = (W < 420) ? 40 : 34;
    const int pW = (std::max)(24, W - padL - padR);
    const int pH = (std::max)(24, H - padT - padB);
    const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((W < 420) ? 6.8f : 7.5f), Gdiplus::FontStyleRegular);
    const Gdiplus::Font& f_zh = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.6f), Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 42, 54, 68));

    if (ab.mr_pct.size() >= 2 && ab.heights_um.size() == ab.mr_pct.size()) {
        if (out_local_vol_rc) *out_local_vol_rc = RECT{padL, padT, padL + pW, padT + pH};
        const double p_cut = (std::clamp)(st.vol_smr1_pct, 1.0, 95.0);
        const double q_cut = (std::clamp)(st.vol_smr2_pct, p_cut + 4.0, 99.0);
        auto sample_h = [&](double mr_target) -> double {
            for (size_t i = 1; i < ab.mr_pct.size(); ++i) {
                if (ab.mr_pct[i] >= mr_target) {
                    const double d = (std::max)(1e-9, ab.mr_pct[i] - ab.mr_pct[i - 1]);
                    const double t = (mr_target - ab.mr_pct[i - 1]) / d;
                    return ab.heights_um[i - 1] * (1.0 - t) + ab.heights_um[i] * t;
                }
            }
            return ab.heights_um.back();
        };
        const double h10 = sample_h(p_cut);
        const double h80 = sample_h(q_cut);
        const double hmin = ab.heights_um.back();
        const double hmax = ab.heights_um.front();
        const double span = (std::max)(hmax - hmin, 1e-12);

        auto mx = [&](double mr) { return static_cast<Gdiplus::REAL>(padL + (std::clamp)(mr / 100.0, 0.0, 1.0) * pW); };
        auto my = [&](double h) { return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)(std::isfinite(h) ? ((h - hmin) / span) : 0.0, 0.0, 1.0)) * pH); };

        // 1) Vmp: 0..10%, between h(mr) and h10
        {
            std::vector<Gdiplus::PointF> poly;
            poly.push_back(Gdiplus::PointF(mx(0.0), my(h10)));
            for (size_t i = 0; i < ab.mr_pct.size(); ++i) {
                if (ab.mr_pct[i] <= p_cut && std::isfinite(ab.heights_um[i])) poly.push_back(Gdiplus::PointF(mx(ab.mr_pct[i]), my(ab.heights_um[i])));
            }
            poly.push_back(Gdiplus::PointF(mx(p_cut), my(h10)));
            if (poly.size() >= 3) {
                Gdiplus::SolidBrush br_vmp(Gdiplus::Color(150, 239, 68, 68));
                g.FillPolygon(&br_vmp, poly.data(), static_cast<INT>(poly.size()));
            }
        }
        // 2) Vmc: 10..80%, material between h(mr) and h80
        {
            std::vector<Gdiplus::PointF> poly;
            poly.push_back(Gdiplus::PointF(mx(p_cut), my(h80)));
            poly.push_back(Gdiplus::PointF(mx(p_cut), my(h10)));
            for (size_t i = 0; i < ab.mr_pct.size(); ++i) {
                if (ab.mr_pct[i] > p_cut && ab.mr_pct[i] < q_cut && std::isfinite(ab.heights_um[i])) {
                    poly.push_back(Gdiplus::PointF(mx(ab.mr_pct[i]), my(ab.heights_um[i])));
                }
            }
            poly.push_back(Gdiplus::PointF(mx(q_cut), my(h80)));
            if (poly.size() >= 3) {
                Gdiplus::SolidBrush br_vmc(Gdiplus::Color(135, 37, 138, 218));
                g.FillPolygon(&br_vmc, poly.data(), static_cast<INT>(poly.size()));
            }
        }
        // 3) Vvc: 10..80%, void between h10 and h(mr)
        {
            std::vector<Gdiplus::PointF> poly;
            poly.push_back(Gdiplus::PointF(mx(p_cut), my(h10)));
            poly.push_back(Gdiplus::PointF(mx(q_cut), my(h10)));
            poly.push_back(Gdiplus::PointF(mx(q_cut), my(h80)));
            for (size_t i = ab.mr_pct.size(); i > 0; --i) {
                const size_t k = i - 1;
                if (ab.mr_pct[k] > p_cut && ab.mr_pct[k] < q_cut && std::isfinite(ab.heights_um[k])) {
                    poly.push_back(Gdiplus::PointF(mx(ab.mr_pct[k]), my(ab.heights_um[k])));
                }
            }
            if (poly.size() >= 3) {
                Gdiplus::SolidBrush br_vvc(Gdiplus::Color(135, 245, 166, 35));
                g.FillPolygon(&br_vvc, poly.data(), static_cast<INT>(poly.size()));
            }
        }
        // 4) Vvv: 80..100%, void between h80 and h(mr)
        {
            std::vector<Gdiplus::PointF> poly;
            poly.push_back(Gdiplus::PointF(mx(q_cut), my(h80)));
            poly.push_back(Gdiplus::PointF(mx(100.0), my(h80)));
            for (size_t i = ab.mr_pct.size(); i > 0; --i) {
                const size_t k = i - 1;
                if (ab.mr_pct[k] >= q_cut && std::isfinite(ab.heights_um[k])) poly.push_back(Gdiplus::PointF(mx(ab.mr_pct[k]), my(ab.heights_um[k])));
            }
            if (poly.size() >= 3) {
                Gdiplus::SolidBrush br_vvv(Gdiplus::Color(145, 139, 92, 246));
                g.FillPolygon(&br_vvv, poly.data(), static_cast<INT>(poly.size()));
            }
        }

        Gdiplus::Pen p_ref(Gdiplus::Color(190, 55, 70, 88), 1.1f);
        p_ref.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&p_ref, static_cast<Gdiplus::REAL>(padL), my(h10), static_cast<Gdiplus::REAL>(padL + pW), my(h10));
        g.DrawLine(&p_ref, static_cast<Gdiplus::REAL>(padL), my(h80), static_cast<Gdiplus::REAL>(padL + pW), my(h80));

        const Gdiplus::REAL x_p = mx(p_cut);
        const Gdiplus::REAL x_q = mx(q_cut);
        Gdiplus::Pen p_smr1(Gdiplus::Color(235, 224, 62, 42), 1.8f);
        p_smr1.SetDashStyle(Gdiplus::DashStyleDash);
        Gdiplus::Pen p_smr2(Gdiplus::Color(235, 22, 104, 206), 1.8f);
        p_smr2.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&p_smr1, x_p, static_cast<Gdiplus::REAL>(padT), x_p, static_cast<Gdiplus::REAL>(padT + pH));
        g.DrawLine(&p_smr2, x_q, static_cast<Gdiplus::REAL>(padT), x_q, static_cast<Gdiplus::REAL>(padT + pH));

        std::vector<Gdiplus::PointF> pts(ab.mr_pct.size());
        for (size_t i = 0; i < ab.mr_pct.size(); ++i) pts[i] = Gdiplus::PointF(mx(ab.mr_pct[i]), my(ab.heights_um[i]));
        Gdiplus::Pen p_ab(Gdiplus::Color(255, 22, 34, 48), 2.0f);
        g.DrawLines(&p_ab, pts.data(), static_cast<INT>(pts.size()));

        Gdiplus::Pen p_box(Gdiplus::Color(255, 35, 45, 55), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, pH);

        // Top draggable diamond handles on Smr1 & Smr2 vertical lines
        auto draw_diamond = [&](Gdiplus::REAL cx, Gdiplus::REAL cy, Gdiplus::Color fill) {
            const Gdiplus::REAL r = 4.8f;
            const Gdiplus::PointF dpts[4] = {
                Gdiplus::PointF(cx, cy - r), Gdiplus::PointF(cx + r, cy),
                Gdiplus::PointF(cx, cy + r), Gdiplus::PointF(cx - r, cy)
            };
            Gdiplus::SolidBrush br_d(fill);
            Gdiplus::Pen p_d(Gdiplus::Color(255, 255, 255, 255), 1.2f);
            g.FillPolygon(&br_d, dpts, 4);
            g.DrawPolygon(&p_d, dpts, 4);
        };
        draw_diamond(x_p, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 224, 62, 42));
        draw_diamond(x_q, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 22, 104, 206));

        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        const double z_sc = detail::z_disp_scale(st);
        detail::draw_left_axis_text(g, f_ax, br_dim, detail::z_disp_unit(st), padL - 4, static_cast<Gdiplus::REAL>(padT - 17), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(hmax * z_sc).c_str(), padL, static_cast<Gdiplus::REAL>(padT), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_dim, fmt_axis(hmin * z_sc).c_str(), padL, static_cast<Gdiplus::REAL>(padT + pH - 13), 14.0f);

        wchar_t lbl1[32]{}, lbl2[32]{};
        std::swprintf(lbl1, 32, L"Smr1=%.0f%%", p_cut);
        std::swprintf(lbl2, 32, L"Smr2=%.0f%%", q_cut);
        Gdiplus::REAL lx1 = x_p - 30.0f;
        Gdiplus::REAL lx2 = x_q - 30.0f;
        if (lx2 < lx1 + 60.0f) {
            const Gdiplus::REAL mid = (lx1 + lx2) * 0.5f;
            lx1 = mid - 32.0f;
            lx2 = mid + 32.0f;
        }
        Gdiplus::SolidBrush br_s1(Gdiplus::Color(255, 198, 42, 28));
        Gdiplus::SolidBrush br_s2(Gdiplus::Color(255, 18, 84, 178));
        g.DrawString(lbl1, -1, &f_ax, Gdiplus::RectF(lx1, static_cast<Gdiplus::REAL>(padT - 21), 64.0f, 20.0f), &sf_c, &br_s1);
        g.DrawString(lbl2, -1, &f_ax, Gdiplus::RectF(lx2, static_cast<Gdiplus::REAL>(padT - 21), 64.0f, 20.0f), &sf_c, &br_s2);

        g.DrawString(L"Vmp", -1, &f_zh, Gdiplus::PointF(mx(p_cut * 0.2), my(h10) - 15.0f), &br_dim);
        g.DrawString(L"Vmc", -1, &f_zh, Gdiplus::PointF(mx(p_cut + (q_cut - p_cut) * 0.25), (my(h10) + my(h80)) * 0.5f + 4.0f), &br_dim);
        g.DrawString(L"Vvc", -1, &f_zh, Gdiplus::PointF(mx(p_cut + (q_cut - p_cut) * 0.62), (my(h10) + my(h80)) * 0.5f - 10.0f), &br_dim);
        g.DrawString(L"Vvv", -1, &f_zh, Gdiplus::PointF(mx(q_cut + (100.0 - q_cut) * 0.2), my(h80) + 4.0f), &br_dim);

        const Gdiplus::REAL legX = 12.0f;
        const Gdiplus::REAL legW = (std::max)(40.0f, static_cast<Gdiplus::REAL>(W) - 24.0f);
        if (W < 420) {
            wchar_t leg1[96]{}, leg2[96]{};
            std::swprintf(leg1, 96, L"Vmp=%ls | Vmc=%ls", fmt_num(res.all41[17]).c_str(), fmt_num(res.all41[18]).c_str());
            std::swprintf(leg2, 96, L"Vvc=%ls | Vvv=%ls (\x00B5m\x00B3/\x00B5m\x00B2)",
                          fmt_num(res.all41[19]).c_str(), fmt_num(res.all41[20]).c_str());
            Gdiplus::REAL pt = 6.8f;
            while (pt > 4.95f) {
                const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(pt), Gdiplus::FontStyleRegular);
                Gdiplus::RectF m1{}, m2{};
                g.MeasureString(leg1, -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &m1);
                g.MeasureString(leg2, -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &m2);
                if ((std::max)(m1.Width, m2.Width) <= legW - 4.0f) break;
                pt -= 0.3f;
            }
            const Gdiplus::Font& f_leg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            const Gdiplus::REAL y0 = static_cast<Gdiplus::REAL>(padT + pH + 3);
            g.DrawString(leg1, -1, &f_leg, Gdiplus::RectF(legX, y0, legW, 20.0f), &sf_c, &br_dim);
            g.DrawString(leg2, -1, &f_leg, Gdiplus::RectF(legX, y0 + 16.0f, legW, 20.0f), &sf_c, &br_dim);
        } else {
            wchar_t leg[160]{};
            std::swprintf(leg, 160, L"Vmp=%ls | Vmc=%ls | Vvc=%ls | Vvv=%ls (\x00B5m\x00B3/\x00B5m\x00B2)",
                          fmt_num(res.all41[17]).c_str(), fmt_num(res.all41[18]).c_str(),
                          fmt_num(res.all41[19]).c_str(), fmt_num(res.all41[20]).c_str());
            Gdiplus::REAL pt = 7.5f;
            while (pt > 5.25f) {
                const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(pt), Gdiplus::FontStyleRegular);
                Gdiplus::RectF meas{};
                g.MeasureString(leg, -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &meas);
                if (meas.Width <= legW - 4.0f) break;
                pt -= 0.3f;
            }
            const Gdiplus::Font& f_leg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            g.DrawString(leg, -1, &f_leg,
                         Gdiplus::RectF(legX, static_cast<Gdiplus::REAL>(padT + pH + 5), legW, 18.0f),
                         &sf_c, &br_dim);
        }
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 14;
    draw_reserve_selection_chrome(g, W, H, 13, sel_cmp, badge_num, st.frame_border, st.layout_mode == 3);
}

inline void render_vp_axes_card(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const bool bench = (st.layout_mode == 3);
    if (!bench && st.frame_title) {
        const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(14, 0);
        draw_frame_header(g, W, title, L"X / Y / Z");
    }

    double zmin = 0.0, zmax = 0.0, zspan = 0.0;
    if (!grid.empty()) {
        double lo = std::numeric_limits<double>::infinity(), hi = -std::numeric_limits<double>::infinity();
        for (double v : grid.z_um) {
            if (std::isfinite(v)) { lo = (std::min)(lo, v); hi = (std::max)(hi, v); }
        }
        if (std::isfinite(lo) && std::isfinite(hi)) {
            zmin = lo;
            zmax = hi;
            zspan = (std::max)(0.0, hi - lo);
        }
    }

    const double len_x = grid.empty() ? 0.0 : static_cast<double>((std::max)(1, grid.nx - 1)) * grid.dx_um;
    const double len_y = grid.empty() ? 0.0 : static_cast<double>((std::max)(1, grid.ny - 1)) * grid.dy_um;

    const int tx = 5;
    const int ty0 = bench ? 7 : ((H < 210) ? 40 : 50);
    const int tw = (std::max)(80, W - 10);
    const int total_rows = 12; // 3 * (1 header + 3 rows)
    const int rh = (std::clamp)((H - ty0 - 6) / total_rows, 10, 23);

    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 183, 217, 223));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 28, 36, 44));
    Gdiplus::SolidBrush br_lbl(Gdiplus::Color(255, 62, 74, 86));
    Gdiplus::Pen p_grid(Gdiplus::Color(255, 206, 218, 226), 1.0f);
    const float pt_ax_hdr = (rh < 13) ? 6.8f : ((rh < 16) ? 8.0f : 9.0f);
    const float pt_ax_lbl = (rh < 13) ? 6.4f : ((rh < 16) ? 7.8f : 8.8f);
    const Gdiplus::Font& f_hdr = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, pt_ax_hdr, Gdiplus::FontStyleBold);
    const Gdiplus::Font& f_lbl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, pt_ax_lbl, Gdiplus::FontStyleRegular);

    Gdiplus::StringFormat sf_l, sf_r;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
    sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
    sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
    sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

    const int c1 = tw * 26 / 100;
    const int c2 = tw * 44 / 100;
    const int c3 = tw - c1 - c2;

    const bool en_ax = m11::i18n::IsEnglish();
    int yy = ty0;
    auto draw_sec = [&](const wchar_t* axis_name, const wchar_t* r1k, const wchar_t* r1v, const wchar_t* r1u,
                        const wchar_t* r2k, const wchar_t* r2v, const wchar_t* r2u,
                        const wchar_t* r3k, const wchar_t* r3v, const wchar_t* r3u) {
        if (yy + rh > H - 2) return;
        g.FillRectangle(&br_hdr, tx, yy, tw, rh);
        g.DrawRectangle(&p_grid, tx, yy, tw, rh);
        g.DrawString(en_ax ? L"Axis:" : L"轴:", -1, &f_hdr, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 6), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(c1 - 8), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
        g.DrawString(axis_name, -1, &f_hdr, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c1 + 4), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(c2 - 6), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_ink);
        yy += rh;

        const wchar_t* ks[3] = {r1k, r2k, r3k};
        const wchar_t* vs[3] = {r1v, r2v, r3v};
        const wchar_t* us[3] = {r1u, r2u, r3u};
        const Gdiplus::REAL val_w = static_cast<Gdiplus::REAL>((std::max)(18, c2 - 6));
        const Gdiplus::REAL unit_w = static_cast<Gdiplus::REAL>((std::max)(14, c3 - 7));
        for (int i = 0; i < 3; ++i) {
            if (yy + rh > H - 2) return;
            g.FillRectangle(&bg, tx, yy, tw, rh);
            g.DrawRectangle(&p_grid, tx, yy, tw, rh);
            g.DrawLine(&p_grid, tx + c1, yy, tx + c1, yy + rh);
            g.DrawLine(&p_grid, tx + c1 + c2, yy, tx + c1 + c2, yy + rh);
            g.DrawString(ks[i], -1, &f_lbl, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + 5), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>((std::max)(12, c1 - 7)), static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_lbl);
            Gdiplus::REAL vpt = (rh < 13) ? 6.4f : ((rh < 16) ? 7.8f : 8.8f);
            while (vpt > 4.6f) {
                const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(vpt), Gdiplus::FontStyleRegular);
                Gdiplus::RectF b{};
                g.MeasureString(vs[i], -1, &fp, Gdiplus::PointF(0, 0), &sf_r, &b);
                if (b.Width <= val_w) break;
                vpt -= 0.4f;
            }
            const Gdiplus::Font& f_val = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(vpt), Gdiplus::FontStyleRegular);
            g.DrawString(vs[i], -1, &f_val, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c1 + 2), static_cast<Gdiplus::REAL>(yy), val_w, static_cast<Gdiplus::REAL>(rh)), &sf_r, &br_ink);
            g.DrawString(us[i], -1, &f_lbl, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tx + c1 + c2 + 3), static_cast<Gdiplus::REAL>(yy), unit_w, static_cast<Gdiplus::REAL>(rh)), &sf_l, &br_lbl);
            yy += rh;
        }
    };

    const double x_sc_ax = detail::xy_disp_scale(len_x);
    const double y_sc_ax = detail::xy_disp_scale(len_y);
    const wchar_t* xu_ax = detail::xy_disp_unit(len_x);
    const wchar_t* yu_ax = detail::xy_disp_unit(len_y);
    const double z_sc_ax = detail::z_disp_scale(st);
    const wchar_t* zu_ax = detail::z_disp_unit(st);
    const double disp_lx_ax = len_x * x_sc_ax;
    const double disp_ly_ax = len_y * y_sc_ax;
    const double disp_z0_ax = zmin * z_sc_ax;
    const double disp_z1_ax = zmax * z_sc_ax;
    const double disp_zs_ax = zspan * z_sc_ax;

    wchar_t xl[32]{}, xn[32]{}, xd[32]{};
    wchar_t yl[32]{}, yn[32]{}, yd[32]{};
    wchar_t zl[32]{}, z0[32]{}, z1[32]{};
    if (x_sc_ax < 0.5) std::swprintf(xl, 32, L"%.2f", disp_lx_ax);
    else if (std::abs(disp_lx_ax) >= 10000.0) std::swprintf(xl, 32, L"%ls", fmt_sig4(disp_lx_ax).c_str());
    else std::swprintf(xl, 32, L"%.1f", disp_lx_ax);
    std::swprintf(xn, 32, L"%d", grid.nx);
    std::swprintf(xd, 32, L"%.3f", grid.dx_um);
    if (y_sc_ax < 0.5) std::swprintf(yl, 32, L"%.2f", disp_ly_ax);
    else if (std::abs(disp_ly_ax) >= 10000.0) std::swprintf(yl, 32, L"%ls", fmt_sig4(disp_ly_ax).c_str());
    else std::swprintf(yl, 32, L"%.1f", disp_ly_ax);
    std::swprintf(yn, 32, L"%d", grid.ny);
    std::swprintf(yd, 32, L"%.3f", grid.dy_um);
    if (disp_zs_ax >= 10000.0) std::swprintf(zl, 32, L"%ls", fmt_sig4(disp_zs_ax).c_str());
    else std::swprintf(zl, 32, L"%.2f", disp_zs_ax);
    std::swprintf(z0, 32, L"%ls", fmt_sig4(disp_z0_ax).c_str());
    std::swprintf(z1, 32, L"%ls", fmt_sig4(disp_z1_ax).c_str());

    const wchar_t* k_len = en_ax ? L"Length:" : L"长度:";
    const wchar_t* k_pts = en_ax ? L"Points:" : L"点数:";
    const wchar_t* k_sp  = en_ax ? L"Spacing:" : L"间距:";
    const wchar_t* k_min = en_ax ? L"Min:" : L"最小:";
    const wchar_t* k_max = en_ax ? L"Max:" : L"最大:";
    const wchar_t* u_pts = en_ax ? L"pts" : L"点";
    draw_sec(L"X", k_len, xl, xu_ax, k_pts, xn, u_pts, k_sp, xd, L"µm");
    draw_sec(L"Y", k_len, yl, yu_ax, k_pts, yn, u_pts, k_sp, yd, L"µm");
    draw_sec(L"Z", k_len, zl, zu_ax, k_min, z0, zu_ax, k_max, z1, zu_ax);

    const bool exp_ax = detail::is_exporting(st);
    const int sel_cmp = exp_ax ? -1 : ((selected_override != -2) ? selected_override : st.selected_vp);
    const int badge_num = (badge_override > 0) ? badge_override : 6;
    draw_reserve_selection_chrome(g, W, H, 14, sel_cmp, badge_num, st.frame_border, bench, exp_ax);
}

inline void paint_vp_study(
    HDC hdc_in,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res
) {
    detail::paint_double_buffered(hdc_in, W, H, [&](Gdiplus::Graphics& g) {
        render_vp_study(g, W, H, st, res);
    });
}

inline void render_vp_hyperspectral(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    RECT* out_local_left_rc = nullptr,
    RECT* out_local_right_rc = nullptr
) {
    if (out_local_left_rc) *out_local_left_rc = RECT{0, 0, 0, 0};
    if (out_local_right_rc) *out_local_right_rc = RECT{0, 0, 0, 0};

    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& cube = st.hyper_cube;
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(15, 0);
    wchar_t badge[96]{};
    if (cube.empty()) {
        std::swprintf(badge, 96, L"%ls", m11::i18n::Tr(L"未加载立方体", L"No Cube Loaded"));
    } else if (cube.rgb_composite) {
        std::swprintf(badge, 96, m11::i18n::Tr(L"%d×%d×%d · RGB合成", L"%d×%d×%d · RGB Composite"), cube.nx, cube.ny, cube.nl);
    } else {
        std::swprintf(badge, 96, m11::i18n::Tr(L"%d×%d×%d · 波段[%d..%d]", L"%d×%d×%d · Band[%d..%d]"), cube.nx, cube.ny, cube.nl, cube.band_lo, cube.band_hi);
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    if (cube.empty()) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(9.0f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_box(Gdiplus::Color(255, 240, 246, 251));
        Gdiplus::Pen p_box(Gdiplus::Color(255, 175, 198, 214), 1.0f);
        Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 42, 68, 90));
        const Gdiplus::REAL mw = (std::min)(static_cast<Gdiplus::REAL>(W - 24), 340.0f);
        const Gdiplus::REAL mh = 54.0f;
        const Gdiplus::REAL mx0 = (static_cast<Gdiplus::REAL>(W) - mw) * 0.5f;
        const Gdiplus::REAL my0 = 48.0f + (static_cast<Gdiplus::REAL>(H - 56) - mh) * 0.5f;
        g.FillRectangle(&br_box, mx0, my0, mw, mh);
        g.DrawRectangle(&p_box, mx0, my0, mw, mh);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"请在[案例材料 -> 多通道/高光谱]加载数据立方体",
                                   L"Load a data cube via [Samples -> Multichannel / Hyperspectral]"),
                     -1, &f_msg, Gdiplus::RectF(mx0 + 8.0f, my0, mw - 16.0f, mh), &sf_c, &br_txt);
    } else {
        const int padL = 16, padR = 14, padT = 50, padB = 26, gap = 46;
        const int availW = (std::max)(80, W - padL - padR - gap);
        const int leftW = (std::max)(40, availW * 45 / 100);
        const int plotH = (std::max)(44, H - padT - padB);
        const int rightX = padL + leftW + gap;
        const int rightW = (std::max)(40, W - padR - rightX);

        if (out_local_left_rc) *out_local_left_rc = RECT{padL, padT, padL + leftW, padT + plotH};
        if (out_local_right_rc) *out_local_right_rc = RECT{rightX, padT, rightX + rightW, padT + plotH};

        // 1) Left panel: RGB chemical map OR integrated band intensity map
        Gdiplus::Bitmap mapBmp(cube.nx, (std::max)(1, cube.ny), PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lockR(0, 0, static_cast<INT>(mapBmp.GetWidth()), static_cast<INT>(mapBmp.GetHeight()));
        if (cube.rgb_composite) {
            std::vector<uint8_t> rgb;
            int rw = 0, rh = 0;
            if (m11::hyper::BuildRgbChemicalImage(cube, rgb, rw, rh) && rw == cube.nx && rh == cube.ny) {
                if (mapBmp.LockBits(&lockR, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                    for (int y = 0; y < cube.ny; ++y) {
                        uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                        for (int x = 0; x < cube.nx; ++x) {
                            const size_t si = (static_cast<size_t>(y) * cube.nx + x) * 3ULL;
                            row[x * 4 + 0] = rgb[si + 2];
                            row[x * 4 + 1] = rgb[si + 1];
                            row[x * 4 + 2] = rgb[si + 0];
                            row[x * 4 + 3] = 255;
                        }
                    }
                    mapBmp.UnlockBits(&bd);
                }
            }
        } else {
            const mt::StudiableGrid bmap = m11::hyper::BuildBandMapGrid(cube, cube.band_lo, cube.band_hi);
            double zmin = bmap.has_raw_z_bounds ? bmap.raw_z_min_um : 0.0;
            double span = bmap.has_raw_z_bounds ? (std::max)(bmap.raw_z_span_um, 1e-9) : 1.0;
            std::array<uint32_t, 256> lut256{};
            m11::lut::BuildLut256(st.colorbar, detail::eff_palette_idx(st), detail::eff_pal_invert(st), lut256);
            if (mapBmp.LockBits(&lockR, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                for (int y = 0; y < bmap.ny; ++y) {
                    uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                    for (int x = 0; x < bmap.nx; ++x) {
                        const double v = bmap.z_um[static_cast<size_t>(y) * bmap.nx + x];
                        uint8_t r = 0, gr = 0, b = 0;
                        m11::lut::SampleLut256(lut256, (v - zmin) / span, r, gr, b);
                        row[x * 4 + 0] = b; row[x * 4 + 1] = gr; row[x * 4 + 2] = r; row[x * 4 + 3] = 255;
                    }
                }
                mapBmp.UnlockBits(&bd);
            }
        }
        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.DrawImage(&mapBmp, padL, padT, leftW, plotH);
        Gdiplus::Pen p_box(Gdiplus::Color(255, 32, 46, 62), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, leftW, plotH);

        // Spatial crosshair at (cursor_x, cursor_y)
        const double cu = (std::clamp)(cube.cursor_x, 0.0, 1.0);
        const double cv = (std::clamp)(cube.cursor_y, 0.0, 1.0);
        const Gdiplus::REAL cxp = static_cast<Gdiplus::REAL>(padL + cu * leftW);
        const Gdiplus::REAL cyp = static_cast<Gdiplus::REAL>(padT + cv * plotH);
        Gdiplus::Pen p_xh_out(Gdiplus::Color(210, 255, 255, 255), 2.4f);
        Gdiplus::Pen p_xh_in(Gdiplus::Color(255, 255, 148, 16), 1.4f);
        g.DrawLine(&p_xh_out, static_cast<Gdiplus::REAL>(padL), cyp, static_cast<Gdiplus::REAL>(padL + leftW), cyp);
        g.DrawLine(&p_xh_out, cxp, static_cast<Gdiplus::REAL>(padT), cxp, static_cast<Gdiplus::REAL>(padT + plotH));
        g.DrawLine(&p_xh_in, static_cast<Gdiplus::REAL>(padL), cyp, static_cast<Gdiplus::REAL>(padL + leftW), cyp);
        g.DrawLine(&p_xh_in, cxp, static_cast<Gdiplus::REAL>(padT), cxp, static_cast<Gdiplus::REAL>(padT + plotH));
        Gdiplus::SolidBrush br_xh(Gdiplus::Color(255, 42, 224, 96));
        Gdiplus::Pen p_xh_dot(Gdiplus::Color(255, 12, 32, 22), 1.2f);
        g.FillEllipse(&br_xh, cxp - 4.0f, cyp - 4.0f, 8.0f, 8.0f);
        g.DrawEllipse(&p_xh_dot, cxp - 4.0f, cyp - 4.0f, 8.0f, 8.0f);

        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.3f), Gdiplus::FontStyleRegular);
        const Gdiplus::Font& f_zh = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.4f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 28, 38, 50));
        wchar_t left_cap[96]{};
        std::swprintf(left_cap, 96, L"X=%.1f Y=%.1f µm (0..%.0f µm)",
                      cu * (std::max)(1, cube.nx - 1) * cube.dx_um,
                      cv * (std::max)(1, cube.ny - 1) * cube.dy_um,
                      (std::max)(1, cube.nx - 1) * cube.dx_um);
        g.DrawString(left_cap, -1, &f_ax,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL), static_cast<Gdiplus::REAL>(padT + plotH + 4), static_cast<Gdiplus::REAL>(leftW), 16.0f),
                     nullptr, &br_ink);

        // 2) Right panel: Interactive Spectrum I(lambda) + [band_lo, band_hi] drag window
        std::vector<double> spec;
        double peak_lam = 0.0, peak_val = 0.0;
        m11::hyper::ExtractSpectrumAt(cube, cu, cv, spec, peak_lam, peak_val);
        const int nl = static_cast<int>(spec.size());
        double smin = 0.0, smax = 1.0;
        if (!spec.empty()) {
            smin = spec[0];
            smax = spec[0];
            for (double v : spec) {
                if (std::isfinite(v)) {
                    if (v < smin) smin = v;
                    if (v > smax) smax = v;
                }
            }
            if (smax <= smin + 1e-9) smax = smin + 1.0;
            else smax += 0.12 * (smax - smin);
        }
        const double lam0 = (!cube.lambda_axis.empty()) ? cube.lambda_axis.front() : 0.0;
        const double lam1 = (!cube.lambda_axis.empty()) ? cube.lambda_axis.back() : static_cast<double>((std::max)(1, nl - 1));
        const double lam_span = (std::max)(lam1 - lam0, 1e-6);

        auto sx = [&](int l) -> Gdiplus::REAL {
            if (nl <= 1) return static_cast<Gdiplus::REAL>(rightX);
            return static_cast<Gdiplus::REAL>(rightX + (static_cast<double>(l) / static_cast<double>(nl - 1)) * rightW);
        };
        auto sy = [&](double v) -> Gdiplus::REAL {
            const double t = (std::clamp)((v - smin) / (std::max)(smax - smin, 1e-9), 0.0, 1.0);
            return static_cast<Gdiplus::REAL>(padT + (1.0 - t) * plotH);
        };

        Gdiplus::SolidBrush br_plot_bg(Gdiplus::Color(255, 250, 252, 255));
        g.FillRectangle(&br_plot_bg, rightX, padT, rightW, plotH);
        Gdiplus::Pen p_grid(Gdiplus::Color(110, 188, 202, 214), 1.0f);
        p_grid.SetDashStyle(Gdiplus::DashStyleDot);
        for (int k = 1; k < 4; ++k) {
            const Gdiplus::REAL gy = static_cast<Gdiplus::REAL>(padT + k * plotH / 4);
            const Gdiplus::REAL gx = static_cast<Gdiplus::REAL>(rightX + k * rightW / 4);
            g.DrawLine(&p_grid, static_cast<Gdiplus::REAL>(rightX), gy, static_cast<Gdiplus::REAL>(rightX + rightW), gy);
            g.DrawLine(&p_grid, gx, static_cast<Gdiplus::REAL>(padT), gx, static_cast<Gdiplus::REAL>(padT + plotH));
        }

        // Translucent band integration window [band_lo, band_hi]
        if (nl >= 2) {
            const int blo = (std::clamp)(cube.band_lo, 0, nl - 1);
            const int bhi = (std::clamp)((std::max)(blo, cube.band_hi), blo, nl - 1);
            const Gdiplus::REAL xlo = sx(blo);
            const Gdiplus::REAL xhi = sx(bhi);
            Gdiplus::SolidBrush br_band(Gdiplus::Color(44, 14, 152, 184));
            g.FillRectangle(&br_band, xlo, static_cast<Gdiplus::REAL>(padT), (std::max)(2.0f, xhi - xlo), static_cast<Gdiplus::REAL>(plotH));
            Gdiplus::Pen p_bline(Gdiplus::Color(225, 14, 138, 172), 1.4f);
            p_bline.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_bline, xlo, static_cast<Gdiplus::REAL>(padT), xlo, static_cast<Gdiplus::REAL>(padT + plotH));
            g.DrawLine(&p_bline, xhi, static_cast<Gdiplus::REAL>(padT), xhi, static_cast<Gdiplus::REAL>(padT + plotH));
            detail::draw_top_handle_triangle(g, xlo, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 16, 168, 212));
            detail::draw_top_handle_triangle(g, xhi, static_cast<Gdiplus::REAL>(padT), Gdiplus::Color(255, 240, 138, 24));
        }

        if (nl >= 2) {
            std::vector<Gdiplus::PointF> pts;
            std::vector<Gdiplus::PointF> poly;
            pts.reserve(static_cast<size_t>(nl));
            poly.reserve(static_cast<size_t>(nl) + 2);
            poly.push_back(Gdiplus::PointF(sx(0), static_cast<Gdiplus::REAL>(padT + plotH)));
            for (int l = 0; l < nl; ++l) {
                const Gdiplus::PointF pt(sx(l), sy(spec[static_cast<size_t>(l)]));
                pts.push_back(pt);
                poly.push_back(pt);
            }
            poly.push_back(Gdiplus::PointF(sx(nl - 1), static_cast<Gdiplus::REAL>(padT + plotH)));
            Gdiplus::SolidBrush br_fill(Gdiplus::Color(55, 24, 118, 205));
            g.FillPolygon(&br_fill, poly.data(), static_cast<INT>(poly.size()));
            Gdiplus::Pen p_spec(Gdiplus::Color(255, 18, 102, 192), 1.7f);
            g.DrawLines(&p_spec, pts.data(), static_cast<INT>(pts.size()));

            // Mark dominant peak
            const double pfrac = (std::clamp)((peak_lam - lam0) / lam_span, 0.0, 1.0);
            const Gdiplus::REAL pxp = static_cast<Gdiplus::REAL>(rightX + pfrac * rightW);
            const Gdiplus::REAL pyp = sy(peak_val);
            Gdiplus::SolidBrush br_pk(Gdiplus::Color(255, 224, 52, 48));
            g.FillEllipse(&br_pk, pxp - 3.5f, pyp - 3.5f, 7.0f, 7.0f);
        }

        g.DrawRectangle(&p_box, rightX, padT, rightW, plotH);

        Gdiplus::StringFormat sf_r;
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        g.DrawString(fmt_num(smax).c_str(), -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX - gap + 2), static_cast<Gdiplus::REAL>(padT), static_cast<Gdiplus::REAL>(gap - 5), 14.0f), &sf_r, &br_ink);
        g.DrawString(fmt_num(smin).c_str(), -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX - gap + 2), static_cast<Gdiplus::REAL>(padT + plotH - 13), static_cast<Gdiplus::REAL>(gap - 5), 14.0f), &sf_r, &br_ink);

        wchar_t xax[96]{};
        std::swprintf(xax, 96, L"%.0f .. %.0f %ls", lam0, lam1, cube.axis_unit.c_str());
        g.DrawString(xax, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX), static_cast<Gdiplus::REAL>(padT + plotH + 4), static_cast<Gdiplus::REAL>(rightW), 16.0f), nullptr, &br_ink);

        wchar_t pk_hud[96]{};
        std::swprintf(pk_hud, 96, m11::i18n::Tr(L"主峰 %.1f %ls (I=%.0f)", L"Peak %.1f %ls (I=%.0f)"), peak_lam, cube.axis_unit.c_str(), peak_val);
        detail::draw_profile_hud_pill(g, rightX, padT, rightW, pk_hud, Gdiplus::Color(235, 18, 138, 178));
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 15, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_colocalization(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    RECT* out_local_plot_rc = nullptr
) {
    if (out_local_plot_rc) *out_local_plot_rc = RECT{0, 0, 0, 0};
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& cl = st.coloc_layer;
    const bool ready = (cl.active && cl.w > 1 && cl.h > 1 && !cl.rgb.empty() && !grid.empty());
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(16, 0);
    wchar_t badge[96]{};
    if (ready) {
        std::swprintf(badge, 96, L"r=%.3f | %ls", cl.pearson_r,
                      cl.wipe_mode ? m11::i18n::Tr(L"卷帘分屏", L"Split Wipe") : m11::i18n::Tr(L"Alpha混合", L"Alpha Blend"));
    } else {
        std::swprintf(badge, 96, L"%ls", m11::i18n::Tr(L"未激活共定位", L"Colocalization Inactive"));
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    if (!ready) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(9.0f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_box(Gdiplus::Color(255, 240, 246, 251));
        Gdiplus::Pen p_box(Gdiplus::Color(255, 175, 198, 214), 1.0f);
        Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 42, 68, 90));
        const Gdiplus::REAL mw = (std::min)(static_cast<Gdiplus::REAL>(W - 24), 340.0f);
        const Gdiplus::REAL mh = 54.0f;
        const Gdiplus::REAL mx0 = (static_cast<Gdiplus::REAL>(W) - mw) * 0.5f;
        const Gdiplus::REAL my0 = 48.0f + (static_cast<Gdiplus::REAL>(H - 56) - mh) * 0.5f;
        g.FillRectangle(&br_box, mx0, my0, mw, mh);
        g.DrawRectangle(&p_box, mx0, my0, mw, mh);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"请在[案例 -> 共定位]加载光学真彩图并执行自动配准",
                                   L"Load an optical true-color image in [Samples -> Colocalization] and align"),
                     -1, &f_msg, Gdiplus::RectF(mx0 + 8.0f, my0, mw - 16.0f, mh), &sf_c, &br_txt);
    } else {
        const int padL = 16, padR = 16, padT = 50, padB = 28;
        const int pW = (std::max)(40, W - padL - padR);
        const int pH = (std::max)(40, H - padT - padB);
        if (out_local_plot_rc) *out_local_plot_rc = RECT{padL, padT, padL + pW, padT + pH};

        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (double v : grid.z_um) {
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
            }
        }
        if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
        const double span = (std::max)(zmax - zmin, 1e-9);

        const int bw = (std::clamp)(pW, 64, 320);
        const int bh = (std::clamp)(pH, 64, 320);
        const double alpha = (std::clamp)(cl.alpha, 0.0, 1.0);
        const double wipe_u = (std::clamp)(cl.wipe_x, 0.02, 0.98);

        Gdiplus::Bitmap bmp(bw, bh, PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lockR(0, 0, bw, bh);
        std::array<uint32_t, 256> lut256{};
        m11::lut::BuildLut256(st.colorbar, detail::eff_palette_idx(st), detail::eff_pal_invert(st), lut256);
        if (bmp.LockBits(&lockR, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            for (int y = 0; y < bh; ++y) {
                const double v = static_cast<double>(y) / static_cast<double>(bh - 1);
                const double fy_t = (grid.ny > 1) ? (v * static_cast<double>(grid.ny - 1)) : 0.0;
                uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                for (int x = 0; x < bw; ++x) {
                    const double u = static_cast<double>(x) / static_cast<double>(bw - 1);
                    const double fx_t = u * static_cast<double>((std::max)(1, grid.nx - 1));
                    const double z = mt::sample_bilinear(grid.z_um, grid.nx, grid.ny, fx_t, fy_t);
                    uint8_t tr = 0, tg = 0, tb = 0;
                    if (!std::isfinite(z)) { tr = 220; tg = 40; tb = 160; }
                    else m11::lut::SampleLut256(lut256, (z - zmin) / span, tr, tg, tb);

                    uint8_t rr = 0, rg = 0, rb = 0;
                    m11::coloc::SampleAlignedColocRgb(cl, u, v, rr, rg, rb);

                    uint8_t or_c = tr, og_c = tg, ob_c = tb;
                    if (cl.wipe_mode) {
                        if (u >= wipe_u) {
                            or_c = rr; og_c = rg; ob_c = rb;
                        }
                    } else {
                        or_c = static_cast<uint8_t>(std::llround((1.0 - alpha) * tr + alpha * rr));
                        og_c = static_cast<uint8_t>(std::llround((1.0 - alpha) * tg + alpha * rg));
                        ob_c = static_cast<uint8_t>(std::llround((1.0 - alpha) * tb + alpha * rb));
                    }
                    row[x * 4 + 0] = ob_c;
                    row[x * 4 + 1] = og_c;
                    row[x * 4 + 2] = or_c;
                    row[x * 4 + 3] = 255;
                }
            }
            bmp.UnlockBits(&bd);
        }

        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.DrawImage(&bmp, padL, padT, pW, pH);
        Gdiplus::Pen p_box(Gdiplus::Color(255, 32, 46, 62), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, pH);

        if (cl.wipe_mode) {
            const Gdiplus::REAL wx = static_cast<Gdiplus::REAL>(padL + wipe_u * pW);
            const Gdiplus::REAL wy_mid = static_cast<Gdiplus::REAL>(padT) + static_cast<Gdiplus::REAL>(pH) * 0.5f;
            Gdiplus::Pen p_w_bg(Gdiplus::Color(210, 12, 24, 36), 3.0f);
            Gdiplus::Pen p_w_fg(Gdiplus::Color(255, 0, 232, 255), 1.6f);
            g.DrawLine(&p_w_bg, wx, static_cast<Gdiplus::REAL>(padT), wx, static_cast<Gdiplus::REAL>(padT + pH));
            g.DrawLine(&p_w_fg, wx, static_cast<Gdiplus::REAL>(padT), wx, static_cast<Gdiplus::REAL>(padT + pH));

            Gdiplus::SolidBrush br_knob(Gdiplus::Color(245, 14, 72, 102));
            Gdiplus::Pen p_knob(Gdiplus::Color(255, 160, 244, 255), 1.3f);
            g.FillEllipse(&br_knob, wx - 11.0f, wy_mid - 11.0f, 22.0f, 22.0f);
            g.DrawEllipse(&p_knob, wx - 11.0f, wy_mid - 11.0f, 22.0f, 22.0f);

            const Gdiplus::Font& f_arr = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.2f), Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(L"◀▶", -1, &f_arr, Gdiplus::RectF(wx - 11.0f, wy_mid - 11.0f, 22.0f, 22.0f), &sf_c, &br_wh);

            const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.2f), Gdiplus::FontStyleBold);
            const wchar_t* tag_topo = m11::i18n::Tr(L"形貌伪彩", L"Topography");
            const wchar_t* tag_opt = m11::i18n::Tr(L"光学真彩", L"Optical");
            Gdiplus::RectF m_left{}, m_right{};
            g.MeasureString(tag_topo, -1, &f_tag, Gdiplus::PointF(0.0f, 0.0f), &m_left);
            g.MeasureString(tag_opt, -1, &f_tag, Gdiplus::PointF(0.0f, 0.0f), &m_right);
            const Gdiplus::REAL pill_lw = (std::max)(76.0f, std::ceil(m_left.Width) + 14.0f);
            const Gdiplus::REAL pill_rw = (std::max)(76.0f, std::ceil(m_right.Width) + 14.0f);
            const Gdiplus::REAL pill_h = 18.0f;
            if (static_cast<Gdiplus::REAL>(pW) >= pill_lw + pill_rw + 18.0f) {
                Gdiplus::SolidBrush br_pill(Gdiplus::Color(200, 12, 30, 44));
                g.FillRectangle(&br_pill, static_cast<Gdiplus::REAL>(padL + 6), static_cast<Gdiplus::REAL>(padT + 6), pill_lw, pill_h);
                g.DrawString(tag_topo, -1, &f_tag, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + 6), static_cast<Gdiplus::REAL>(padT + 6), pill_lw, pill_h), &sf_c, &br_wh);
                g.FillRectangle(&br_pill, static_cast<Gdiplus::REAL>(padL + pW) - pill_rw - 6.0f, static_cast<Gdiplus::REAL>(padT + 6), pill_rw, pill_h);
                g.DrawString(tag_opt, -1, &f_tag, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + pW) - pill_rw - 6.0f, static_cast<Gdiplus::REAL>(padT + 6), pill_rw, pill_h), &sf_c, &br_wh);
            }
        }

        const Gdiplus::REAL avail_w = static_cast<Gdiplus::REAL>((std::max)(40, W - 16));
        wchar_t cap_full[160]{}, cap_compact[128]{};
        std::swprintf(cap_full, 160, m11::i18n::Tr(L"Pearson r = %.3f | 偏移=(%.2f, %.2f) px | %ls (%ls)",
                                                   L"Pearson r = %.3f | Shift=(%.2f, %.2f) px | %ls (%ls)"),
                      cl.pearson_r, cl.shift_x_px, cl.shift_y_px,
                      cl.wipe_mode ? m11::i18n::Tr(L"拖拽分屏线对比", L"Drag Wipe Divider")
                                   : m11::i18n::Tr(L"Alpha混合", L"Alpha Blend"),
                      cl.source_name.empty() ? m11::i18n::Tr(L"光学图层", L"Optical Layer") : cl.source_name.c_str());
        std::swprintf(cap_compact, 128, m11::i18n::Tr(L"Pearson r = %.3f | 偏移=(%.2f, %.2f) px",
                                                      L"Pearson r = %.3f | Shift=(%.2f, %.2f) px"),
                      cl.pearson_r, cl.shift_x_px, cl.shift_y_px);

        const Gdiplus::Font& f_cap_lg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.5f), Gdiplus::FontStyleRegular);
        const Gdiplus::Font& f_cap_sm = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(6.8f), Gdiplus::FontStyleRegular);
        Gdiplus::RectF m_cap{};
        g.MeasureString(cap_full, -1, &f_cap_lg, Gdiplus::PointF(0.0f, 0.0f), &m_cap);
        const wchar_t* cap_ptr = cap_full;
        const Gdiplus::Font* cap_font = &f_cap_lg;
        if (m_cap.Width > avail_w) {
            cap_ptr = cap_compact;
            g.MeasureString(cap_compact, -1, &f_cap_lg, Gdiplus::PointF(0.0f, 0.0f), &m_cap);
            if (m_cap.Width > avail_w) {
                cap_font = &f_cap_sm;
            }
        }
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 28, 38, 50));
        Gdiplus::StringFormat sf_cap;
        sf_cap.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_cap.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_cap.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_cap.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString(cap_ptr, -1, cap_font, Gdiplus::RectF(8.0f, static_cast<Gdiplus::REAL>(padT + pH + 3), avail_w, 18.0f), &sf_cap, &br_ink);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 16, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_batch_spc(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& spc = st.batch_spc;
    const wchar_t* title = (title_override && title_override[0]) ? title_override : CanvasViewState::default_frame_title_for_kind(17, 0);
    wchar_t badge[96]{};
    if (spc.active && !spc.rows.empty()) {
        std::swprintf(badge, 96, L"N=%zu | %ls | Pass=%.1f%%", spc.rows.size(), spc.param_name.c_str(), spc.pass_rate_pct);
    } else {
        std::swprintf(badge, 96, L"N=0");
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    if (!spc.active || spc.rows.empty()) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(9.0f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_box(Gdiplus::Color(255, 240, 246, 251));
        Gdiplus::Pen p_box(Gdiplus::Color(255, 175, 198, 214), 1.0f);
        Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 42, 68, 90));
        const Gdiplus::REAL mw = (std::min)(static_cast<Gdiplus::REAL>((std::max)(60, W - 24)), 380.0f);
        const Gdiplus::REAL mh = 54.0f;
        const Gdiplus::REAL mx0 = (static_cast<Gdiplus::REAL>(W) - mw) * 0.5f;
        const Gdiplus::REAL my0 = 48.0f + (static_cast<Gdiplus::REAL>((std::max)(60, H - 56)) - mh) * 0.5f;
        g.FillRectangle(&br_box, mx0, my0, mw, mh);
        g.DrawRectangle(&p_box, mx0, my0, mw, mh);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"请在[案例材料 -> 批量多样本 / 统计摘要]加载多组样件并运行 SPC 分析",
                                   L"Load batch samples in [Samples -> Multi-Sample Batch / SPC] and run SPC analysis"),
                     -1, &f_msg, Gdiplus::RectF(mx0 + 8.0f, my0, mw - 16.0f, mh), &sf_c, &br_txt);
    } else {
        const int padT = 50, padB = 12;
        const int availH = (std::max)(80, H - padT - padB);
        const int chartH = (std::max)(44, availH * 54 / 100);
        const int padL = 56;
        const bool narrow_spc = (W < 300);
        const int padR = narrow_spc ? 16 : (std::max)(112, static_cast<int>(std::lround(static_cast<double>(W) * 0.21)));
        const int pW = (std::max)(40, W - padL - padR);

        double y_lo = std::numeric_limits<double>::infinity();
        double y_hi = -std::numeric_limits<double>::infinity();
        auto acc_bound = [&](double v) {
            if (std::isfinite(v)) {
                y_lo = (std::min)(y_lo, v);
                y_hi = (std::max)(y_hi, v);
            }
        };
        acc_bound(spc.lcl);
        acc_bound(spc.ucl);
        acc_bound(spc.mean);
        acc_bound(spc.min_val);
        acc_bound(spc.max_val);
        for (const auto& r : spc.rows) {
            if (r.ok) acc_bound(r.param_val);
        }
        if (!std::isfinite(y_lo)) { y_lo = 0.0; y_hi = 1.0; }
        double yspan = y_hi - y_lo;
        if (yspan < 1e-9) { y_lo -= 1.0; y_hi += 1.0; }
        else { y_lo -= 0.14 * yspan; y_hi += 0.14 * yspan; }
        yspan = (std::max)(y_hi - y_lo, 1e-9);

        const int nr = static_cast<int>(spc.rows.size());
        auto mx = [&](int idx) -> Gdiplus::REAL {
            if (nr <= 1) return static_cast<Gdiplus::REAL>(padL + pW * 0.5);
            return static_cast<Gdiplus::REAL>(padL + 10 + (static_cast<double>(idx) / static_cast<double>(nr - 1)) * (std::max)(8, pW - 20));
        };
        auto my = [&](double v) -> Gdiplus::REAL {
            const double t = std::isfinite(v) ? (std::clamp)((v - y_lo) / yspan, 0.0, 1.0) : 0.5;
            return static_cast<Gdiplus::REAL>(padT + (1.0 - t) * chartH);
        };

        Gdiplus::SolidBrush br_cbg(Gdiplus::Color(255, 250, 252, 255));
        g.FillRectangle(&br_cbg, padL, padT, pW, chartH);
        Gdiplus::Pen p_grid(Gdiplus::Color(110, 185, 200, 214), 1.0f);
        p_grid.SetDashStyle(Gdiplus::DashStyleDot);
        for (int k = 1; k < 4; ++k) {
            const int gy = padT + k * chartH / 4;
            g.DrawLine(&p_grid, padL, gy, padL + pW, gy);
        }

        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.2f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 28, 38, 50));

        // Horizontal UCL / Mean / LCL control lines + right labels (clear of right resize handle >= 12px)
        struct SpcCtrlLbl { double val; Gdiplus::Color col; const wchar_t* tag; Gdiplus::REAL yy; Gdiplus::REAL lbl_y; };
        std::vector<SpcCtrlLbl> ctrl_items;
        auto push_ctrl = [&](double val, Gdiplus::Color col, const wchar_t* tag) {
            if (!std::isfinite(val)) return;
            const Gdiplus::REAL yy = my(val);
            Gdiplus::Pen p_c(col, 1.3f);
            p_c.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_c, static_cast<Gdiplus::REAL>(padL), yy, static_cast<Gdiplus::REAL>(padL + pW), yy);
            ctrl_items.push_back(SpcCtrlLbl{ val, col, tag, yy, yy });
        };
        push_ctrl(spc.ucl, Gdiplus::Color(235, 216, 42, 42), L"UCL");
        push_ctrl(spc.mean, Gdiplus::Color(235, 22, 148, 72), L"Mean");
        push_ctrl(spc.lcl, Gdiplus::Color(235, 216, 42, 42), L"LCL");
        std::sort(ctrl_items.begin(), ctrl_items.end(), [](const SpcCtrlLbl& a, const SpcCtrlLbl& b) {
            return a.yy < b.yy;
        });
        for (size_t ci = 1; ci < ctrl_items.size(); ++ci) {
            if (ctrl_items[ci].lbl_y < ctrl_items[ci - 1].lbl_y + 13.0f) {
                ctrl_items[ci].lbl_y = ctrl_items[ci - 1].lbl_y + 13.0f;
            }
        }
        const Gdiplus::Font& f_ctrl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.9f), Gdiplus::FontStyleRegular);
        for (const auto& item : ctrl_items) {
            Gdiplus::SolidBrush br_lbl(item.col);
            wchar_t lb[48]{};
            std::swprintf(lb, 48, L"%ls %ls", item.tag, fmt_sig4(item.val).c_str());
            Gdiplus::StringFormat sf_ctrl;
            sf_ctrl.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_ctrl.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
            Gdiplus::RectF meas{};
            g.MeasureString(lb, -1, &f_ctrl, Gdiplus::PointF(0.0f, 0.0f), &sf_ctrl, &meas);
            if (!narrow_spc) {
                const Gdiplus::REAL safe_right = static_cast<Gdiplus::REAL>(W - 14);
                const Gdiplus::REAL x_start = static_cast<Gdiplus::REAL>(padL + pW + 4);
                const Gdiplus::REAL avail_w = (std::max)(40.0f, safe_right - x_start);
                const Gdiplus::REAL draw_x = (meas.Width <= avail_w) ? x_start : (std::max)(static_cast<Gdiplus::REAL>(padL + pW + 2), safe_right - meas.Width);
                sf_ctrl.SetAlignment(Gdiplus::StringAlignmentNear);
                g.DrawString(lb, -1, &f_ctrl,
                             Gdiplus::RectF(draw_x, item.lbl_y - 8.0f, safe_right - draw_x, 16.0f),
                             &sf_ctrl, &br_lbl);
            } else {
                const Gdiplus::REAL bw = (std::min)(static_cast<Gdiplus::REAL>(pW - 8), meas.Width + 8.0f);
                const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(padL + pW) - bw - 4.0f;
                const Gdiplus::REAL by = (std::clamp)(item.lbl_y - 7.5f, static_cast<Gdiplus::REAL>(padT + 1), static_cast<Gdiplus::REAL>(padT + chartH - 16));
                Gdiplus::SolidBrush br_pill(Gdiplus::Color(224, 255, 255, 255));
                Gdiplus::Pen p_pill(Gdiplus::Color(160, item.col.GetR(), item.col.GetG(), item.col.GetB()), 0.8f);
                g.FillRectangle(&br_pill, bx, by, bw, 15.0f);
                g.DrawRectangle(&p_pill, bx, by, bw, 15.0f);
                sf_ctrl.SetAlignment(Gdiplus::StringAlignmentCenter);
                g.DrawString(lb, -1, &f_ctrl, Gdiplus::RectF(bx, by, bw, 15.0f), &sf_ctrl, &br_lbl);
            }
        }

        // Blue trend polyline connecting valid points
        std::vector<Gdiplus::PointF> pts;
        pts.reserve(spc.rows.size());
        for (int i = 0; i < nr; ++i) {
            const auto& r = spc.rows[static_cast<size_t>(i)];
            if (r.ok && std::isfinite(r.param_val)) {
                pts.push_back(Gdiplus::PointF(mx(i), my(r.param_val)));
            }
        }
        if (pts.size() >= 2) {
            Gdiplus::Pen p_tr(Gdiplus::Color(255, 24, 112, 204), 1.6f);
            g.DrawLines(&p_tr, pts.data(), static_cast<INT>(pts.size()));
        }

        // Sample points: green pass / red fail
        Gdiplus::SolidBrush br_pass(Gdiplus::Color(255, 22, 168, 78));
        Gdiplus::SolidBrush br_fail(Gdiplus::Color(255, 224, 42, 48));
        Gdiplus::Pen p_pt(Gdiplus::Color(255, 20, 32, 44), 1.0f);
        for (int i = 0; i < nr; ++i) {
            const auto& r = spc.rows[static_cast<size_t>(i)];
            if (!r.ok || !std::isfinite(r.param_val)) continue;
            const Gdiplus::REAL px = mx(i);
            const Gdiplus::REAL py = my(r.param_val);
            g.FillEllipse(r.pass ? &br_pass : &br_fail, px - 3.8f, py - 3.8f, 7.6f, 7.6f);
            g.DrawEllipse(&p_pt, px - 3.8f, py - 3.8f, 7.6f, 7.6f);
        }

        Gdiplus::Pen p_box(Gdiplus::Color(255, 35, 45, 55), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, chartH);

        Gdiplus::StringFormat sf_r, sf_c;
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        detail::draw_left_axis_text(g, f_ax, br_ink, spc.param_unit.c_str(), padL, static_cast<Gdiplus::REAL>(padT - 15), 13.0f);
        detail::draw_left_axis_text(g, f_ax, br_ink, fmt_axis(y_hi).c_str(), padL, static_cast<Gdiplus::REAL>(padT), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_ink, fmt_axis(y_lo).c_str(), padL, static_cast<Gdiplus::REAL>(padT + chartH - 13), 14.0f);

        Gdiplus::REAL last_rx = -1e6f;
        for (int i = 0; i < nr; ++i) {
            const Gdiplus::REAL px = mx(i);
            wchar_t idx_b[16]{};
            std::swprintf(idx_b, 16, L"#%d", i + 1);
            Gdiplus::RectF meas{};
            g.MeasureString(idx_b, -1, &f_ax, Gdiplus::PointF(0.0f, 0.0f), &meas);
            if (px - meas.Width * 0.5f >= last_rx + 6.0f) {
                g.DrawString(idx_b, -1, &f_ax, Gdiplus::RectF(px - meas.Width * 0.5f - 4.0f, static_cast<Gdiplus::REAL>(padT + chartH + 2), meas.Width + 8.0f, 13.0f), &sf_c, &br_ink);
                last_rx = px + meas.Width * 0.5f;
            }
        }

        // Bottom half: Summary Card + Sample Rows Table
        const int botY = padT + chartH + 18;
        const int botH = (std::max)(36, H - botY - 8);
        const int botX = 14;
        const int botW = (std::max)(80, W - 28);
        const bool two_col = (botW >= 380);
        const int sumW = two_col ? (botW * 44 / 100) : botW;

        Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 244, 249, 253));
        Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 14, 99, 119));
        Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::Pen p_card(Gdiplus::Color(255, 160, 184, 202), 1.0f);
        g.FillRectangle(&br_card, botX, botY, sumW, botH);
        g.DrawRectangle(&p_card, botX, botY, sumW, botH);
        const int hdr_rh = (std::min)(18, (std::max)(14, botH / 5));
        g.FillRectangle(&br_hdr, botX, botY, sumW, hdr_rh);

        const Gdiplus::Font& f_hb = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.3f), Gdiplus::FontStyleBold);
        const Gdiplus::Font& f_txt = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(7.2f), Gdiplus::FontStyleRegular);
        Gdiplus::StringFormat sf_l;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString(m11::i18n::Tr(L"SPC 能力与统计汇总", L"SPC Capability & Summary"), -1, &f_hb,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(botX + 6), static_cast<Gdiplus::REAL>(botY), static_cast<Gdiplus::REAL>(sumW - 12), static_cast<Gdiplus::REAL>(hdr_rh)),
                     &sf_l, &br_wh);

        wchar_t stat_txt[320]{};
        std::swprintf(
            stat_txt, 320,
            m11::i18n::Tr(
                L"样本数 N: %zu   合格率: %.1f%%\nMean: %ls %ls   StdDev(σ): %ls\nMin..Max: %ls .. %ls (R=%ls)\nCp: %.3f   Cpk: %.3f",
                L"Samples N: %zu   Pass Rate: %.1f%%\nMean: %ls %ls   StdDev(σ): %ls\nMin..Max: %ls .. %ls (R=%ls)\nCp: %.3f   Cpk: %.3f"),
            spc.rows.size(), spc.pass_rate_pct,
            fmt_sig4(spc.mean).c_str(), spc.param_unit.c_str(), fmt_sig4(spc.stddev).c_str(),
            fmt_sig4(spc.min_val).c_str(), fmt_sig4(spc.max_val).c_str(), fmt_sig4(spc.range_val).c_str(),
            spc.cp, spc.cpk
        );
        g.DrawString(stat_txt, -1, &f_txt,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(botX + 6), static_cast<Gdiplus::REAL>(botY + hdr_rh + 3),
                                    static_cast<Gdiplus::REAL>(sumW - 12), static_cast<Gdiplus::REAL>((std::max)(16, botH - hdr_rh - 6))),
                     nullptr, &br_ink);

        if (two_col) {
            const int tblX = botX + sumW + 8;
            const int tblW = (std::max)(80, botX + botW - tblX);
            g.FillRectangle(&bg, tblX, botY, tblW, botH);
            g.DrawRectangle(&p_card, tblX, botY, tblW, botH);
            g.FillRectangle(&br_hdr, tblX, botY, tblW, hdr_rh);

            const int cw0 = 32;
            const int cw2 = (std::max)(56, tblW * 26 / 100);
            const int cw3 = 44;
            const int cw1 = (std::max)(40, tblW - cw0 - cw2 - cw3);

            g.DrawString(L"#", -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tblX + 4), static_cast<Gdiplus::REAL>(botY), static_cast<Gdiplus::REAL>(cw0 - 4), static_cast<Gdiplus::REAL>(hdr_rh)), &sf_l, &br_wh);
            g.DrawString(m11::i18n::Tr(L"样本", L"Sample"), -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tblX + cw0 + 2), static_cast<Gdiplus::REAL>(botY), static_cast<Gdiplus::REAL>(cw1 - 4), static_cast<Gdiplus::REAL>(hdr_rh)), &sf_l, &br_wh);
            g.DrawString(spc.param_name.c_str(), -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tblX + cw0 + cw1 + 2), static_cast<Gdiplus::REAL>(botY), static_cast<Gdiplus::REAL>(cw2 - 4), static_cast<Gdiplus::REAL>(hdr_rh)), &sf_r, &br_wh);
            g.DrawString(m11::i18n::Tr(L"判定", L"Status"), -1, &f_hb, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tblX + cw0 + cw1 + cw2), static_cast<Gdiplus::REAL>(botY), static_cast<Gdiplus::REAL>(cw3 - 4), static_cast<Gdiplus::REAL>(hdr_rh)), &sf_c, &br_wh);

            const int rowH = 16;
            Gdiplus::SolidBrush br_alt(Gdiplus::Color(255, 240, 246, 250));
            for (int i = 0; i < nr; ++i) {
                const int yy = botY + hdr_rh + i * rowH;
                if (yy + rowH > botY + botH - 1) break;
                const auto& r = spc.rows[static_cast<size_t>(i)];
                if (i % 2 == 1) g.FillRectangle(&br_alt, tblX + 1, yy, tblW - 2, rowH);
                wchar_t b0[12]{}, b2[32]{};
                std::swprintf(b0, 12, L"%d", i + 1);
                if (r.ok) std::swprintf(b2, 32, L"%ls", fmt_sig4(r.param_val).c_str());
                else std::swprintf(b2, 32, L"--");
                g.DrawString(b0, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tblX + 4), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(cw0 - 4), static_cast<Gdiplus::REAL>(rowH)), &sf_l, &br_ink);
                g.DrawString(r.name.c_str(), -1, &f_txt, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tblX + cw0 + 2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(cw1 - 4), static_cast<Gdiplus::REAL>(rowH)), &sf_l, &br_ink);
                g.DrawString(b2, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(tblX + cw0 + cw1 + 2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(cw2 - 4), static_cast<Gdiplus::REAL>(rowH)), &sf_r, &br_ink);
                g.DrawString(r.ok ? (r.pass ? L"PASS" : L"FAIL") : L"ERR", -1, &f_hb,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(tblX + cw0 + cw1 + cw2), static_cast<Gdiplus::REAL>(yy), static_cast<Gdiplus::REAL>(cw3 - 4), static_cast<Gdiplus::REAL>(rowH)),
                             &sf_c, (r.ok && r.pass) ? &br_pass : &br_fail);
            }
        }
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 17, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_acf_2d(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 246, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& acf = res.acf_study;
    wchar_t badge[96]{};
    if (acf.valid) {
        std::swprintf(badge, 96, L"Sal=%.2fµm · Str=%.2f · Std=%.1f°", acf.sal_um, acf.str_val, acf.std_deg);
    } else {
        std::swprintf(badge, 96, L"%ls", m11::i18n::Tr(L"仅 2D 表面可用", L"2D Surface Only"));
    }
    const wchar_t* def_t = CanvasViewState::default_frame_title_for_kind(18);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : def_t;
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const bool has_valid_acf =
        acf.valid && acf.nx >= 4 && acf.ny >= 4 &&
        acf.r_map.size() >= static_cast<size_t>(acf.nx) * static_cast<size_t>(acf.ny);

    if (!has_valid_acf) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.8f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_box(Gdiplus::Color(255, 240, 246, 251));
        Gdiplus::Pen p_box(Gdiplus::Color(255, 175, 198, 214), 1.0f);
        Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 42, 68, 90));
        const Gdiplus::REAL mw = (std::min)(static_cast<Gdiplus::REAL>((std::max)(80, W - 28)), 420.0f);
        const Gdiplus::REAL mh = 62.0f;
        const Gdiplus::REAL mx0 = (static_cast<Gdiplus::REAL>(W) - mw) * 0.5f;
        const Gdiplus::REAL my0 = 50.0f + (static_cast<Gdiplus::REAL>((std::max)(68, H - 60)) - mh) * 0.5f;
        g.FillRectangle(&br_box, mx0, my0, mw, mh);
        g.DrawRectangle(&p_box, mx0, my0, mw, mh);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"当前为 1D 轮廓数据 — 二维自相关函数 ACF 需要 2D/3D 表面数据",
                                   L"1D profile active — 2D Autocorrelation Function (ACF) requires a 2D/3D surface"),
                     -1, &f_msg, Gdiplus::RectF(mx0 + 10.0f, my0, mw - 20.0f, mh), &sf_c, &br_txt);
    } else {
        const bool compact_acf = (W < 420);
        const int sumH = compact_acf ? 30 : 18;
        const int padT = 50;
        const int padB = sumH + 25;
        const int padL = (W >= 240) ? 48 : 24;
        const int cbGap = 8;
        const int cbW = 14;
        const int cbLabelW = (W >= 260) ? 38 : 28;
        const int padR = cbGap + cbW + cbLabelW + 10;

        const int availW = (std::max)(36, W - padL - padR);
        const int availH = (std::max)(36, H - padT - padB);
        const double lagX = (acf.max_lag_x_um > 1e-9) ? acf.max_lag_x_um : static_cast<double>(acf.nx) * 0.5;
        const double lagY = (acf.max_lag_y_um > 1e-9) ? acf.max_lag_y_um : static_cast<double>(acf.ny) * 0.5;
        const double aspect = (std::clamp)(lagX / (std::max)(lagY, 1e-9), 0.35, 2.8);

        int mapW = availW;
        int mapH = static_cast<int>(std::lround(static_cast<double>(mapW) / aspect));
        if (mapH > availH) {
            mapH = availH;
            mapW = static_cast<int>(std::lround(static_cast<double>(mapH) * aspect));
        }
        mapW = (std::max)(28, mapW);
        mapH = (std::max)(28, mapH);
        const int mapX = padL + (availW - mapW) / 2;
        const int mapY = padT + (availH - mapH) / 2;

        auto acf_colormap = [](double rv, uint8_t& out_r, uint8_t& out_g, uint8_t& out_b) {
            const double v = std::isfinite(rv) ? (std::clamp)(rv, -1.0, 1.0) : 0.0;
            auto lerp_rgb = [&](double t, int r0, int g0, int b0, int r1, int g1, int b1) {
                const double tc = (std::clamp)(t, 0.0, 1.0);
                out_r = static_cast<uint8_t>(std::lround(r0 + (r1 - r0) * tc));
                out_g = static_cast<uint8_t>(std::lround(g0 + (g1 - g0) * tc));
                out_b = static_cast<uint8_t>(std::lround(b0 + (b1 - b0) * tc));
            };
            if (v < -0.35) {
                lerp_rgb((v + 1.0) / 0.65, 22, 54, 146, 56, 136, 198);
            } else if (v < 0.0) {
                lerp_rgb((v + 0.35) / 0.35, 56, 136, 198, 226, 236, 246);
            } else if (v < 0.2) {
                lerp_rgb(v / 0.2, 226, 236, 246, 246, 214, 78);
            } else if (v < 0.6) {
                lerp_rgb((v - 0.2) / 0.4, 246, 214, 78, 232, 92, 34);
            } else {
                lerp_rgb((v - 0.6) / 0.4, 232, 92, 34, 168, 18, 28);
            }
        };

        Gdiplus::Bitmap acfBmp(acf.nx, acf.ny, PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lr(0, 0, acf.nx, acf.ny);
        if (acfBmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            for (int y = 0; y < acf.ny; ++y) {
                uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                for (int x = 0; x < acf.nx; ++x) {
                    const float rv = acf.r_map[static_cast<size_t>(y) * static_cast<size_t>(acf.nx) + static_cast<size_t>(x)];
                    uint8_t rr = 0, gg = 0, bb = 0;
                    acf_colormap(static_cast<double>(rv), rr, gg, bb);
                    row[x * 4 + 0] = bb;
                    row[x * 4 + 1] = gg;
                    row[x * 4 + 2] = rr;
                    row[x * 4 + 3] = 255;
                }
            }
            acfBmp.UnlockBits(&bd);
        }

        const Gdiplus::InterpolationMode prev_interp = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.DrawImage(&acfBmp, mapX, mapY, mapW, mapH);
        g.SetInterpolationMode(prev_interp);

        const Gdiplus::REAL cx_px = static_cast<Gdiplus::REAL>(mapX) + static_cast<Gdiplus::REAL>(mapW) * 0.5f;
        const Gdiplus::REAL cy_px = static_cast<Gdiplus::REAL>(mapY) + static_cast<Gdiplus::REAL>(mapH) * 0.5f;
        auto lag_to_pt = [&](double tx_um, double ty_um) -> Gdiplus::PointF {
            const Gdiplus::REAL px = cx_px + static_cast<Gdiplus::REAL>((tx_um / lagX) * (static_cast<double>(mapW) * 0.5));
            const Gdiplus::REAL py = cy_px + static_cast<Gdiplus::REAL>((ty_um / lagY) * (static_cast<double>(mapH) * 0.5));
            return Gdiplus::PointF(px, py);
        };

        {
            Gdiplus::GraphicsState saved_map = g.Save();
            g.IntersectClip(Gdiplus::Rect(mapX, mapY, mapW, mapH));

            // Center (0, 0) lag crosshairs
            Gdiplus::Pen p_cross(Gdiplus::Color(150, 255, 255, 255), 1.0f);
            p_cross.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_cross, static_cast<Gdiplus::REAL>(mapX), cy_px, static_cast<Gdiplus::REAL>(mapX + mapW), cy_px);
            g.DrawLine(&p_cross, cx_px, static_cast<Gdiplus::REAL>(mapY), cx_px, static_cast<Gdiplus::REAL>(mapY + mapH));

            // R = 0.2 threshold contour polygon
            if (acf.contour_02_um.size() >= 3) {
                std::vector<Gdiplus::PointF> poly;
                poly.reserve(acf.contour_02_um.size());
                for (const auto& pt : acf.contour_02_um) {
                    if (std::isfinite(pt.first) && std::isfinite(pt.second)) {
                        poly.push_back(lag_to_pt(static_cast<double>(pt.first), static_cast<double>(pt.second)));
                    }
                }
                if (poly.size() >= 3) {
                    Gdiplus::Pen p_c_halo(Gdiplus::Color(200, 12, 24, 38), 2.8f);
                    Gdiplus::Pen p_c_line(Gdiplus::Color(255, 0, 232, 255), 1.5f);
                    p_c_halo.SetLineJoin(Gdiplus::LineJoinRound);
                    p_c_line.SetLineJoin(Gdiplus::LineJoinRound);
                    g.DrawPolygon(&p_c_halo, poly.data(), static_cast<INT>(poly.size()));
                    g.DrawPolygon(&p_c_line, poly.data(), static_cast<INT>(poly.size()));
                }
            }

            // Directional arrows helper from origin (0, 0) with non-overlapping outer labels
            Gdiplus::RectF placed_arrow_rc(0.0f, 0.0f, 0.0f, 0.0f);
            bool has_placed_arrow = false;
            auto draw_acf_arrow = [&](double len_um, double deg, Gdiplus::Color col, const wchar_t* tag, bool draw_opposite_dash) {
                if (!std::isfinite(len_um) || len_um <= 1e-6 || !std::isfinite(deg)) return;
                const double ang_rad = deg * (3.14159265358979323846 / 180.0);
                const double ex_um = len_um * std::cos(ang_rad);
                const double ey_um = len_um * std::sin(ang_rad);
                const Gdiplus::PointF p0(cx_px, cy_px);
                const Gdiplus::PointF p1 = lag_to_pt(ex_um, ey_um);
                const float vx = p1.X - p0.X;
                const float vy = p1.Y - p0.Y;
                const float vlen = std::sqrt(vx * vx + vy * vy);
                if (vlen < 3.0f) return;

                if (draw_opposite_dash) {
                    const Gdiplus::PointF p_opp = lag_to_pt(-ex_um, -ey_um);
                    Gdiplus::Pen p_opp_pen(Gdiplus::Color(150, col.GetR(), col.GetG(), col.GetB()), 1.3f);
                    p_opp_pen.SetDashStyle(Gdiplus::DashStyleDot);
                    g.DrawLine(&p_opp_pen, p0, p_opp);
                }

                Gdiplus::Pen p_halo(Gdiplus::Color(190, 12, 18, 26), 3.0f);
                Gdiplus::Pen p_arr(col, 1.8f);
                g.DrawLine(&p_halo, p0, p1);
                g.DrawLine(&p_arr, p0, p1);

                const float ux = vx / vlen;
                const float uy = vy / vlen;
                const float nx_v = -uy;
                const float ny_v = ux;
                const float hl = (std::min)(8.0f, (std::max)(4.5f, vlen * 0.25f));
                const float hw = hl * 0.5f;
                const Gdiplus::PointF tri[3] = {
                    p1,
                    Gdiplus::PointF(p1.X - ux * hl + nx_v * hw, p1.Y - uy * hl + ny_v * hw),
                    Gdiplus::PointF(p1.X - ux * hl - nx_v * hw, p1.Y - uy * hl - ny_v * hw)
                };
                Gdiplus::SolidBrush br_arr(col);
                g.FillPolygon(&br_arr, tri, 3);

                if (tag && tag[0] && mapW >= 100) {
                    const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.8f), Gdiplus::FontStyleBold);
                    Gdiplus::SolidBrush br_tbg(Gdiplus::Color(196, 12, 20, 30));
                    Gdiplus::SolidBrush br_tfg(col);
                    Gdiplus::StringFormat sf_tc;
                    sf_tc.SetAlignment(Gdiplus::StringAlignmentCenter);
                    sf_tc.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                    sf_tc.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

                    const float lw = 28.0f, lh = 12.0f;
                    const float radial = (std::max)(vlen + 13.0f, 24.0f);
                    auto make_rc = [&](float dir_x, float dir_y, float dist) -> Gdiplus::RectF {
                        const Gdiplus::REAL rx = (std::clamp)(cx_px + dir_x * dist - lw * 0.5f,
                                                              static_cast<Gdiplus::REAL>(mapX + 2),
                                                              static_cast<Gdiplus::REAL>(mapX + mapW - lw - 2));
                        const Gdiplus::REAL ry = (std::clamp)(cy_px + dir_y * dist - lh * 0.5f,
                                                              static_cast<Gdiplus::REAL>(mapY + 2),
                                                              static_cast<Gdiplus::REAL>(mapY + mapH - lh - 2));
                        return Gdiplus::RectF(rx, ry, lw, lh);
                    };
                    Gdiplus::RectF lbl_rc = make_rc(ux, uy, radial);
                    if (has_placed_arrow && lbl_rc.IntersectsWith(placed_arrow_rc)) {
                        const Gdiplus::RectF opp_rc = make_rc(-ux, -uy, radial);
                        if (!opp_rc.IntersectsWith(placed_arrow_rc) && !draw_opposite_dash) {
                            lbl_rc = make_rc(ux, uy, radial + 15.0f);
                        } else if (!opp_rc.IntersectsWith(placed_arrow_rc)) {
                            lbl_rc = opp_rc;
                        } else {
                            lbl_rc = make_rc(nx_v, ny_v, radial);
                            if (lbl_rc.IntersectsWith(placed_arrow_rc)) {
                                lbl_rc = make_rc(-nx_v, -ny_v, radial);
                            }
                        }
                    }
                    const Gdiplus::PointF bc(lbl_rc.X + lw * 0.5f, lbl_rc.Y + lh * 0.5f);
                    const float bdist = std::sqrt((bc.X - p1.X) * (bc.X - p1.X) + (bc.Y - p1.Y) * (bc.Y - p1.Y));
                    if (bdist > 10.0f) {
                        Gdiplus::Pen p_lead(Gdiplus::Color(175, col.GetR(), col.GetG(), col.GetB()), 1.0f);
                        p_lead.SetDashStyle(Gdiplus::DashStyleDot);
                        g.DrawLine(&p_lead, p1, bc);
                    }
                    g.FillRectangle(&br_tbg, lbl_rc);
                    g.DrawString(tag, -1, &f_tag, lbl_rc, &sf_tc, &br_tfg);
                    placed_arrow_rc = lbl_rc;
                    has_placed_arrow = true;
                }
            };

            draw_acf_arrow(acf.max_decay_um, acf.std_deg, Gdiplus::Color(255, 255, 86, 168), L"Std", true);
            draw_acf_arrow(acf.sal_um, acf.sal_angle_deg, Gdiplus::Color(255, 64, 240, 148), L"Sal", false);

            // Origin dot
            Gdiplus::SolidBrush br_org(Gdiplus::Color(255, 255, 255, 255));
            g.FillEllipse(&br_org, cx_px - 2.5f, cy_px - 2.5f, 5.0f, 5.0f);
            g.Restore(saved_map);
        }

        Gdiplus::Pen p_box(Gdiplus::Color(255, 36, 48, 62), 1.0f);
        g.DrawRectangle(&p_box, mapX, mapY, mapW, mapH);

        auto fmt_acf_tick = [&](double v) -> std::wstring {
            if (!std::isfinite(v)) return L"0";
            wchar_t buf[32]{};
            const double av = std::abs(v);
            if (av >= 9.95 || std::abs(v - std::round(v)) < 1e-4) {
                std::swprintf(buf, 32, L"%.0f", v);
            } else if (av >= 1.0) {
                std::swprintf(buf, 32, L"%.1f", v);
            } else {
                std::swprintf(buf, 32, L"%.2f", v);
            }
            return buf;
        };

        // Axis ticks (-lag .. 0 .. +lag)
        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(7.0f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 32, 44, 56));
        Gdiplus::StringFormat sf_l, sf_c, sf_r;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

        wchar_t lx_neg[24]{}, lx_pos[24]{}, ly_neg[24]{}, ly_pos[24]{};
        std::swprintf(lx_neg, 24, L"-%ls", fmt_acf_tick(lagX).c_str());
        std::swprintf(lx_pos, 24, L"+%ls", fmt_acf_tick(lagX).c_str());
        std::swprintf(ly_neg, 24, L"-%ls", fmt_acf_tick(lagY).c_str());
        std::swprintf(ly_pos, 24, L"+%ls", fmt_acf_tick(lagY).c_str());

        g.DrawString(lx_neg, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(mapX), static_cast<Gdiplus::REAL>(mapY + mapH + 2), 60.0f, 13.0f), &sf_l, &br_ink);
        g.DrawString(L"0 µm", -1, &f_ax, Gdiplus::RectF(cx_px - 24.0f, static_cast<Gdiplus::REAL>(mapY + mapH + 2), 48.0f, 13.0f), &sf_c, &br_ink);
        g.DrawString(lx_pos, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(mapX + mapW - 60), static_cast<Gdiplus::REAL>(mapY + mapH + 2), 60.0f, 13.0f), &sf_r, &br_ink);
        if (padL >= 36) {
            detail::draw_left_axis_text(g, f_ax, br_ink, ly_neg, mapX, static_cast<Gdiplus::REAL>(mapY), 12.0f);
            detail::draw_left_axis_text(g, f_ax, br_ink, L"0", mapX, cy_px - 6.0f, 12.0f);
            detail::draw_left_axis_text(g, f_ax, br_ink, ly_pos, mapX, static_cast<Gdiplus::REAL>(mapY + mapH - 12), 12.0f);
        }

        // Right colorbar [-1.0 .. +1.0]
        const int cbX = mapX + mapW + cbGap;
        const int cbY = mapY;
        const int cbH = mapH;
        Gdiplus::Bitmap cbBmp(1, 64, PixelFormat32bppARGB);
        Gdiplus::BitmapData cbd{};
        Gdiplus::Rect cbr(0, 0, 1, 64);
        if (cbBmp.LockBits(&cbr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &cbd) == Gdiplus::Ok) {
            for (int y = 0; y < 64; ++y) {
                const double rv = 1.0 - 2.0 * (static_cast<double>(y) / 63.0);
                uint8_t rr = 0, gg = 0, bb = 0;
                acf_colormap(rv, rr, gg, bb);
                uint8_t* px = static_cast<uint8_t*>(cbd.Scan0) + y * cbd.Stride;
                px[0] = bb; px[1] = gg; px[2] = rr; px[3] = 255;
            }
            cbBmp.UnlockBits(&cbd);
        }
        g.DrawImage(&cbBmp, cbX, cbY, cbW, cbH);
        g.DrawRectangle(&p_box, cbX, cbY, cbW, cbH);

        // R = 0.2 tick on colorbar
        const Gdiplus::REAL y02 = static_cast<Gdiplus::REAL>(cbY) + static_cast<Gdiplus::REAL>((1.0 - 0.2) * 0.5) * static_cast<Gdiplus::REAL>(cbH);
        Gdiplus::Pen p_cbt(Gdiplus::Color(255, 0, 196, 224), 1.4f);
        g.DrawLine(&p_cbt, static_cast<Gdiplus::REAL>(cbX), y02, static_cast<Gdiplus::REAL>(cbX + cbW + 2), y02);

        g.DrawString(L"+1.0", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(cbX + cbW + 3), static_cast<Gdiplus::REAL>(cbY - 2), static_cast<Gdiplus::REAL>(cbLabelW), 12.0f), &sf_l, &br_ink);
        g.DrawString(L"0.2", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(cbX + cbW + 3), y02 - 6.0f, static_cast<Gdiplus::REAL>(cbLabelW), 12.0f), &sf_l, &br_ink);
        g.DrawString(L"-1.0", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(cbX + cbW + 3), static_cast<Gdiplus::REAL>(cbY + cbH - 11), static_cast<Gdiplus::REAL>(cbLabelW), 12.0f), &sf_l, &br_ink);

        // Compact bottom summary badge (2 lines when W < 420 so Str/Std never clip)
        const Gdiplus::Font& f_sum = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(compact_acf ? 6.8f : 7.6f), Gdiplus::FontStyleBold);
        Gdiplus::SolidBrush br_sum_bg(Gdiplus::Color(255, 240, 246, 252));
        Gdiplus::Pen p_sum(Gdiplus::Color(255, 194, 210, 226), 1.0f);
        const int sumY = H - sumH - 7;
        const int sumW = (std::max)(40, W - 20);
        g.FillRectangle(&br_sum_bg, 10, sumY, sumW, sumH);
        g.DrawRectangle(&p_sum, 10, sumY, sumW, sumH);
        Gdiplus::StringFormat sf_sum;
        sf_sum.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_sum.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_sum.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        if (compact_acf) {
            wchar_t l1[96]{}, l2[96]{};
            std::swprintf(l1, 96, L"R0=1.00 | Sal=%ls µm", fmt_acf_tick(acf.sal_um).c_str());
            std::swprintf(l2, 96, L"Str=%.2f | Std=%.1f°", acf.str_val, acf.std_deg);
            const Gdiplus::REAL halfH = static_cast<Gdiplus::REAL>(sumH) * 0.5f;
            g.DrawString(l1, -1, &f_sum, Gdiplus::RectF(14.0f, static_cast<Gdiplus::REAL>(sumY), static_cast<Gdiplus::REAL>(sumW - 8), halfH), &sf_sum, &br_ink);
            g.DrawString(l2, -1, &f_sum, Gdiplus::RectF(14.0f, static_cast<Gdiplus::REAL>(sumY) + halfH - 1.5f, static_cast<Gdiplus::REAL>(sumW - 8), halfH), &sf_sum, &br_ink);
        } else {
            wchar_t sum_txt[160]{};
            std::swprintf(sum_txt, 160, L"R(0,0)=1.00 | Sal=%ls µm | Str=%.3f | Std=%.1f°",
                          fmt_num(acf.sal_um).c_str(), acf.str_val, acf.std_deg);
            g.DrawString(sum_txt, -1, &f_sum,
                         Gdiplus::RectF(14.0f, static_cast<Gdiplus::REAL>(sumY), static_cast<Gdiplus::REAL>(sumW - 8), static_cast<Gdiplus::REAL>(sumH)),
                         &sf_sum, &br_ink);
        }
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 18, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_waterfall(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 246, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& wf = res.waterfall_study;
    wchar_t badge[96]{};
    if (wf.valid && !wf.profiles.empty()) {
        std::swprintf(badge, 96, m11::i18n::Tr(L"%d剖面 · Step=%lsµm · 均匀%.1f%%", L"%d Prof · Step=%lsµm · Unif %.1f%%"),
                      static_cast<int>(wf.profiles.size()), fmt_num(wf.step_h_mean).c_str(), wf.uniformity_pct);
    } else {
        std::swprintf(badge, 96, L"%ls", m11::i18n::Tr(L"仅 2D 表面可用", L"2D Surface Only"));
    }
    const wchar_t* def_t = CanvasViewState::default_frame_title_for_kind(19);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : def_t;
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    if (!wf.valid || wf.profiles.empty()) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.6f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_box(Gdiplus::Color(255, 240, 246, 251));
        Gdiplus::Pen p_box(Gdiplus::Color(255, 175, 198, 214), 1.0f);
        Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 42, 68, 90));
        const Gdiplus::REAL mw = (std::min)(static_cast<Gdiplus::REAL>((std::max)(80, W - 28)), 430.0f);
        const Gdiplus::REAL mh = 62.0f;
        const Gdiplus::REAL mx0 = (static_cast<Gdiplus::REAL>(W) - mw) * 0.5f;
        const Gdiplus::REAL my0 = 50.0f + (static_cast<Gdiplus::REAL>((std::max)(68, H - 60)) - mh) * 0.5f;
        g.FillRectangle(&br_box, mx0, my0, mw, mh);
        g.DrawRectangle(&p_box, mx0, my0, mw, mh);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"当前为 1D 轮廓样本 — 多平行剖面瀑布流对比需 2D/3D 表面数据",
                                   L"1D profile active — Multi-profile waterfall requires a 2D/3D surface"),
                     -1, &f_msg, Gdiplus::RectF(mx0 + 10.0f, my0, mw - 20.0f, mh), &sf_c, &br_txt);
    } else {
        const bool compact_wf = (W < 420);
        const int sumH = compact_wf ? 44 : 34;
        const int padT = 50;
        const int padB = sumH + 27;
        const int padL = compact_wf ? 50 : 58;
        const int padR = 14;
        const int pW = (std::max)(36, W - padL - padR);
        const int pH = (std::max)(40, H - padT - padB);

        // Global X and Z extents across all finite points
        double x_lo = std::numeric_limits<double>::infinity();
        double x_hi = -std::numeric_limits<double>::infinity();
        double z_lo = std::numeric_limits<double>::infinity();
        double z_hi = -std::numeric_limits<double>::infinity();
        for (const auto& prof : wf.profiles) {
            const size_t npts = (std::min)(prof.x_um.size(), prof.z_um.size());
            for (size_t k = 0; k < npts; ++k) {
                const double xv = prof.x_um[k];
                const double zv = prof.z_um[k];
                if (std::isfinite(xv)) {
                    x_lo = (std::min)(x_lo, xv);
                    x_hi = (std::max)(x_hi, xv);
                }
                if (std::isfinite(zv)) {
                    z_lo = (std::min)(z_lo, zv);
                    z_hi = (std::max)(z_hi, zv);
                }
            }
        }
        if (!std::isfinite(x_lo) || !std::isfinite(x_hi) || x_hi <= x_lo + 1e-12) {
            x_lo = 0.0;
            x_hi = 1.0;
        }
        if (!std::isfinite(z_lo) || !std::isfinite(z_hi)) {
            z_lo = 0.0;
            z_hi = 1.0;
        }
        const double z_span_raw = z_hi - z_lo;
        const double z_span = (z_span_raw > 1e-9) ? z_span_raw : 1.0;
        const double x_span = x_hi - x_lo;

        // Plot frame + pale yellow 35%-65% step reference band
        Gdiplus::SolidBrush br_plot(Gdiplus::Color(255, 251, 253, 255));
        g.FillRectangle(&br_plot, padL, padT, pW, pH);
        const Gdiplus::REAL ref_x0 = static_cast<Gdiplus::REAL>(padL) + 0.35f * static_cast<Gdiplus::REAL>(pW);
        const Gdiplus::REAL ref_w = 0.30f * static_cast<Gdiplus::REAL>(pW);
        Gdiplus::SolidBrush br_step_band(Gdiplus::Color(48, 250, 214, 72));
        g.FillRectangle(&br_step_band, ref_x0, static_cast<Gdiplus::REAL>(padT), ref_w, static_cast<Gdiplus::REAL>(pH));
        Gdiplus::Pen p_band_edge(Gdiplus::Color(120, 212, 168, 36), 1.0f);
        p_band_edge.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawLine(&p_band_edge, ref_x0, static_cast<Gdiplus::REAL>(padT), ref_x0, static_cast<Gdiplus::REAL>(padT + pH));
        g.DrawLine(&p_band_edge, ref_x0 + ref_w, static_cast<Gdiplus::REAL>(padT), ref_x0 + ref_w, static_cast<Gdiplus::REAL>(padT + pH));

        const Gdiplus::Color kPalette5[5] = {
            Gdiplus::Color(255, 14, 99, 119),   // #0E6377
            Gdiplus::Color(255, 30, 136, 229),  // #1E88E5
            Gdiplus::Color(255, 46, 125, 50),   // #2E7D32
            Gdiplus::Color(255, 239, 108, 0),   // #EF6C00
            Gdiplus::Color(255, 142, 36, 170)   // #8E24AA
        };

        const int np = static_cast<int>(wf.profiles.size());
        const double top_margin = 6.0;
        const double bot_margin = 6.0;
        const double usable_h = (std::max)(24.0, static_cast<double>(pH) - top_margin - bot_margin);
        const double amp_h = (np > 1) ? (usable_h / (static_cast<double>(np) * 0.72 + 0.38)) : usable_h * 0.85;
        const double step_y = (np > 1) ? ((usable_h - amp_h) / static_cast<double>(np - 1)) : 0.0;

        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.9f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 32, 44, 56));
        Gdiplus::StringFormat sf_l, sf_r, sf_c;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_r.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_c.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

        {
            Gdiplus::GraphicsState saved_plot = g.Save();
            g.IntersectClip(Gdiplus::Rect(padL, padT, pW, pH));

            for (int i = 0; i < np; ++i) {
                const auto& prof = wf.profiles[static_cast<size_t>(i)];
                const Gdiplus::Color col = kPalette5[static_cast<size_t>(i % 5)];
                const Gdiplus::REAL base_y = static_cast<Gdiplus::REAL>(padT + top_margin + amp_h + static_cast<double>(i) * step_y);

                // Faint dashed baseline projection
                Gdiplus::Pen p_base(Gdiplus::Color(85, col.GetR(), col.GetG(), col.GetB()), 1.0f);
                p_base.SetDashStyle(Gdiplus::DashStyleDot);
                g.DrawLine(&p_base, static_cast<Gdiplus::REAL>(padL), base_y, static_cast<Gdiplus::REAL>(padL + pW), base_y);

                const size_t npts = (std::min)(prof.x_um.size(), prof.z_um.size());
                Gdiplus::Pen p_curve(col, 1.7f);
                p_curve.SetLineJoin(Gdiplus::LineJoinRound);
                Gdiplus::SolidBrush br_fill(Gdiplus::Color(26, col.GetR(), col.GetG(), col.GetB()));

                std::vector<Gdiplus::PointF> seg;
                seg.reserve(npts);
                auto flush_seg = [&]() {
                    if (seg.size() >= 2) {
                        std::vector<Gdiplus::PointF> poly = seg;
                        poly.emplace_back(seg.back().X, base_y);
                        poly.emplace_back(seg.front().X, base_y);
                        g.FillPolygon(&br_fill, poly.data(), static_cast<INT>(poly.size()));
                        g.DrawLines(&p_curve, seg.data(), static_cast<INT>(seg.size()));
                    } else if (seg.size() == 1) {
                        Gdiplus::SolidBrush br_pt(col);
                        g.FillEllipse(&br_pt, seg[0].X - 1.5f, seg[0].Y - 1.5f, 3.0f, 3.0f);
                    }
                    seg.clear();
                };

                for (size_t k = 0; k < npts; ++k) {
                    const double xv = prof.x_um[k];
                    const double zv = prof.z_um[k];
                    if (!std::isfinite(xv) || !std::isfinite(zv)) {
                        flush_seg();
                        continue;
                    }
                    const double tx = (std::clamp)((xv - x_lo) / x_span, 0.0, 1.0);
                    const double tz = (z_span_raw > 1e-9)
                                    ? (std::clamp)((zv - z_lo) / z_span, 0.0, 1.0)
                                    : 0.5;
                    const Gdiplus::REAL px = static_cast<Gdiplus::REAL>(padL) + static_cast<Gdiplus::REAL>(tx * pW);
                    const Gdiplus::REAL py = base_y - static_cast<Gdiplus::REAL>(tz * amp_h);
                    seg.emplace_back(px, py);
                }
                flush_seg();
            }
            g.Restore(saved_plot);
        }

        // Y=15%..85% labels along left edge (fitted inside padL - 6 with StringTrimmingNone)
        const Gdiplus::REAL lbl_avail_w = static_cast<Gdiplus::REAL>((std::max)(24, padL - 6));
        Gdiplus::REAL lbl_pt = compact_wf ? 6.2f : 6.6f;
        while (lbl_pt > 4.85f) {
            const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(lbl_pt), Gdiplus::FontStyleBold);
            Gdiplus::RectF meas{};
            g.MeasureString(L"Y=67.5%", -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_r, &meas);
            if (meas.Width <= lbl_avail_w - 2.0f) break;
            lbl_pt -= 0.3f;
        }
        const Gdiplus::Font& f_lbl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(lbl_pt), Gdiplus::FontStyleBold);
        for (int i = 0; i < np; ++i) {
            const auto& prof = wf.profiles[static_cast<size_t>(i)];
            const Gdiplus::Color col = kPalette5[static_cast<size_t>(i % 5)];
            const Gdiplus::REAL base_y = static_cast<Gdiplus::REAL>(padT + top_margin + amp_h + static_cast<double>(i) * step_y);
            const double pct = prof.y_frac * 100.0;
            wchar_t ytag[24]{};
            if (std::abs(pct - std::round(pct)) < 0.05) {
                std::swprintf(ytag, 24, L"Y=%.0f%%", pct);
            } else {
                std::swprintf(ytag, 24, L"Y=%.1f%%", pct);
            }
            Gdiplus::SolidBrush br_yl(col);
            g.DrawString(ytag, -1, &f_lbl,
                         Gdiplus::RectF(2.0f, base_y - 8.0f, static_cast<Gdiplus::REAL>(padL - 5), 14.0f),
                         &sf_r, &br_yl);
        }

        Gdiplus::Pen p_box(Gdiplus::Color(255, 42, 56, 70), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, pH);

        // X axis ticks
        auto fmt_wf_tick = [&](double v) -> std::wstring {
            if (!std::isfinite(v)) return L"0";
            wchar_t buf[32]{};
            const double av = std::abs(v);
            if (av >= 9.95 || std::abs(v - std::round(v)) < 1e-4) std::swprintf(buf, 32, L"%.0f", v);
            else if (av >= 1.0) std::swprintf(buf, 32, L"%.1f", v);
            else std::swprintf(buf, 32, L"%.2f", v);
            return buf;
        };
        wchar_t x_hi_txt[32]{};
        std::swprintf(x_hi_txt, 32, L"%ls µm", fmt_wf_tick(x_hi).c_str());
        const Gdiplus::REAL xtick_y = static_cast<Gdiplus::REAL>(padT + pH + 2);
        g.DrawString(fmt_wf_tick(x_lo).c_str(), -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL), xtick_y, 44.0f, 13.0f), &sf_l, &br_ink);
        if (pW >= 135) {
            const Gdiplus::REAL mid_cx = ref_x0 + ref_w * 0.5f;
            const Gdiplus::REAL mid_w = (std::max)(ref_w, 64.0f);
            g.DrawString(L"35%~65%", -1, &f_ax, Gdiplus::RectF(mid_cx - mid_w * 0.5f, xtick_y, mid_w, 13.0f), &sf_c, &br_ink);
        }
        g.DrawString(x_hi_txt, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + pW - 72), xtick_y, 72.0f, 13.0f), &sf_r, &br_ink);

        // Quantitative uniformity summary card (adaptive MeasureString + StringTrimmingNone + NoWrap | NoClip)
        const int sumY = H - sumH - 10;
        const int sumW = (std::max)(40, W - 20);
        Gdiplus::SolidBrush br_sum_bg(Gdiplus::Color(255, 240, 246, 252));
        Gdiplus::Pen p_sum(Gdiplus::Color(255, 194, 210, 226), 1.0f);
        g.FillRectangle(&br_sum_bg, 10, sumY, sumW, sumH);
        g.DrawRectangle(&p_sum, 10, sumY, sumW, sumH);

        const Gdiplus::REAL boxW = static_cast<Gdiplus::REAL>((std::max)(24, sumW - 10));
        auto draw_fitted_lines = [&](const wchar_t* const* lines, int nlines, Gdiplus::REAL max_pt, Gdiplus::REAL min_pt) {
            Gdiplus::REAL pt = max_pt;
            while (pt > min_pt + 0.05f) {
                const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
                Gdiplus::REAL max_w = 0.0f;
                for (int li = 0; li < nlines; ++li) {
                    Gdiplus::RectF meas{};
                    g.MeasureString(lines[li], -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &meas);
                    if (meas.Width > max_w) max_w = meas.Width;
                }
                if (max_w <= boxW - 4.0f) break;
                pt -= 0.3f;
            }
            const Gdiplus::Font& f_draw = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
            const Gdiplus::REAL lh = static_cast<Gdiplus::REAL>(sumH - 4) / static_cast<Gdiplus::REAL>(nlines);
            for (int li = 0; li < nlines; ++li) {
                const Gdiplus::REAL ly = static_cast<Gdiplus::REAL>(sumY + 2) + static_cast<Gdiplus::REAL>(li) * lh;
                g.DrawString(lines[li], -1, &f_draw,
                             Gdiplus::RectF(15.0f, ly, boxW, lh), &sf_c, &br_ink);
            }
        };

        wchar_t s_ra[96]{}, s_step[96]{}, s_unif[96]{};
        std::swprintf(s_ra, 96, m11::i18n::Tr(L"%d 剖面 Ra: %ls ± %ls µm", L"%d Profiles Ra: %ls ± %ls µm"),
                      np, fmt_num(wf.ra_mean).c_str(), fmt_num(wf.ra_std).c_str());
        std::swprintf(s_step, 96, L"Step H: %ls ± %ls µm", fmt_num(wf.step_h_mean).c_str(), fmt_num(wf.step_h_std).c_str());
        if (compact_wf) {
            std::swprintf(s_unif, 96, m11::i18n::Tr(L"极差: %ls µm | 均匀性: %.2f%%", L"Range: %ls µm | Unif: %.2f%%"),
                          fmt_num(wf.step_h_range).c_str(), wf.uniformity_pct);
            const wchar_t* lines3[3] = { s_ra, s_step, s_unif };
            draw_fitted_lines(lines3, 3, 6.8f, 4.6f);
        } else {
            std::swprintf(s_unif, 96, m11::i18n::Tr(L"极差 Range: %ls µm | 均匀性: %.2f%%", L"Range: %ls µm | Uniformity: %.2f%%"),
                          fmt_num(wf.step_h_range).c_str(), wf.uniformity_pct);
            wchar_t row1[192]{};
            std::swprintf(row1, 192, L"%ls | %ls", s_ra, s_step);
            const wchar_t* lines2[2] = { row1, s_unif };
            draw_fitted_lines(lines2, 2, 7.6f, 5.2f);
        }
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 19, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_lead_twist(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 246, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& lt = res.lead_twist_study;
    wchar_t badge[96]{};
    if (lt.valid) {
        std::swprintf(badge, 96, L"\x03B3=%.2f\x00B0 \x00B7 Dr=%ls\x00B5m \x00B7 Dt=%ls\x00B5m",
                      lt.twist_angle_deg, fmt_num(lt.dr_um).c_str(), fmt_num(lt.dt_um).c_str());
    } else {
        std::swprintf(badge, 96, L"%ls", m11::i18n::Tr(L"仅 2D 表面可用", L"2D Surface Only"));
    }
    const wchar_t* def_t = CanvasViewState::default_frame_title_for_kind(20);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : def_t;
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    if (!lt.valid || grid.empty() || grid.nx < 8 || grid.ny < 8) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_box(Gdiplus::Color(255, 240, 246, 251));
        Gdiplus::Pen p_box(Gdiplus::Color(255, 175, 198, 214), 1.0f);
        Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 42, 68, 90));
        const Gdiplus::REAL mw = (std::min)(static_cast<Gdiplus::REAL>((std::max)(80, W - 28)), 430.0f);
        const Gdiplus::REAL mh = 62.0f;
        const Gdiplus::REAL mx0 = (static_cast<Gdiplus::REAL>(W) - mw) * 0.5f;
        const Gdiplus::REAL my0 = 50.0f + (static_cast<Gdiplus::REAL>((std::max)(68, H - 60)) - mh) * 0.5f;
        g.FillRectangle(&br_box, mx0, my0, mw, mh);
        g.DrawRectangle(&p_box, mx0, my0, mw, mh);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"当前为 1D 单线轮廓 — 导程与轴向扭曲分析需 2D/3D 表面数据",
                                   L"1D profile active — Lead & Twist analysis requires a 2D/3D surface"),
                     -1, &f_msg, Gdiplus::RectF(mx0 + 10.0f, my0, mw - 20.0f, mh), &sf_c, &br_txt);
    } else {
        const bool compact_lt = (W < 420);
        const int padT = 50, padB = 12, padL = 14, padR = 14;
        const int contentW = (std::max)(40, W - padL - padR);
        const int contentH = (std::max)(48, H - padT - padB);
        const int topH = (std::max)(34, contentH * 52 / 100);
        const int botY = padT + topH + 8;
        const int botH = (std::max)(34, contentH - topH - 8);

        // 1) Upper Zone: Detrended Surface Thumbnail + Oblique Lead Ridge Grid + Twist Arc
        const double len_x = static_cast<double>((std::max)(1, grid.nx - 1)) * (std::max)(grid.dx_um, 1e-9);
        const double len_y = static_cast<double>((std::max)(1, grid.ny - 1)) * (std::max)(grid.dy_um, 1e-9);
        const double aspect = (std::clamp)(len_x / (std::max)(len_y, 1e-9), 0.45, 2.6);
        int mapW = contentW;
        int mapH = static_cast<int>(std::lround(static_cast<double>(mapW) / aspect));
        if (mapH > topH) {
            mapH = topH;
            mapW = static_cast<int>(std::lround(static_cast<double>(mapH) * aspect));
        }
        mapW = (std::max)(28, mapW);
        mapH = (std::max)(24, mapH);
        const int mapX = padL + (contentW - mapW) / 2;
        const int mapY = padT + (topH - mapH) / 2;

        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (double v : grid.z_um) {
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
            }
        }
        if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
        double dmin = zmin, dmax = zmax;
        if (st.auto_robust_lut && zmax - zmin > 1e-9) {
            if (!detail::calc_fast_percentile_bounds(grid.z_um, 1.0, 99.0, dmin, dmax) || dmax <= dmin + 1e-12) {
                dmin = zmin;
                dmax = zmax;
            }
        }
        const double dspan = (std::max)(dmax - dmin, 1e-12);
        const bool flat_z = (zmax - zmin < 1e-9);

        const int ds_nx = (std::min)(grid.nx, 160);
        const int ds_ny = (std::min)(grid.ny, 120);
        Gdiplus::Bitmap ltBmp(ds_nx, ds_ny, PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lr(0, 0, ds_nx, ds_ny);
        std::array<uint32_t, 256> lut256{};
        m11::lut::BuildLut256(st.colorbar, detail::eff_palette_idx(st), detail::eff_pal_invert(st), lut256);
        if (ltBmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            for (int y = 0; y < ds_ny; ++y) {
                const int sy = (ds_ny > 1) ? (y * (grid.ny - 1) / (ds_ny - 1)) : 0;
                uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                for (int x = 0; x < ds_nx; ++x) {
                    const int sx = (ds_nx > 1) ? (x * (grid.nx - 1) / (ds_nx - 1)) : 0;
                    const double v = grid.z_um[static_cast<size_t>(sy) * grid.nx + static_cast<size_t>(sx)];
                    uint8_t rr = 0, gg = 0, bb = 0;
                    if (!std::isfinite(v)) { rr = 220; gg = 40; bb = 160; }
                    else m11::lut::SampleLut256(lut256, flat_z ? 0.5 : (std::clamp)((v - dmin) / dspan, 0.0, 1.0), rr, gg, bb);
                    row[x * 4 + 0] = bb;
                    row[x * 4 + 1] = gg;
                    row[x * 4 + 2] = rr;
                    row[x * 4 + 3] = 255;
                }
            }
            ltBmp.UnlockBits(&bd);
        }
        const Gdiplus::InterpolationMode prev_im = g.GetInterpolationMode();
        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.DrawImage(&ltBmp, mapX, mapY, mapW, mapH);
        g.SetInterpolationMode(prev_im);

        // Overlay oblique lead ridge lines + angle arc around center
        {
            Gdiplus::GraphicsState saved_m = g.Save();
            g.IntersectClip(Gdiplus::Rect(mapX, mapY, mapW, mapH));
            const Gdiplus::REAL cx = static_cast<Gdiplus::REAL>(mapX) + static_cast<Gdiplus::REAL>(mapW) * 0.5f;
            const Gdiplus::REAL cy = static_cast<Gdiplus::REAL>(mapY) + static_cast<Gdiplus::REAL>(mapH) * 0.5f;
            const double ang_rad = lt.twist_angle_deg * (3.14159265358979323846 / 180.0);
            const float ux = static_cast<float>(std::cos(ang_rad));
            const float uy = static_cast<float>(std::sin(ang_rad));
            const float nx_v = -uy;
            const float ny_v = ux;
            const float diag = std::sqrt(static_cast<float>(mapW * mapW + mapH * mapH));

            Gdiplus::Pen p_ridge(Gdiplus::Color(175, 0, 238, 255), 1.2f);
            p_ridge.SetDashStyle(Gdiplus::DashStyleDash);
            const float ridge_step = (std::max)(14.0f, static_cast<float>(mapH) * 0.22f);
            for (int k = -3; k <= 3; ++k) {
                const float ox = cx + nx_v * static_cast<float>(k) * ridge_step;
                const float oy = cy + ny_v * static_cast<float>(k) * ridge_step;
                g.DrawLine(&p_ridge, ox - ux * diag, oy - uy * diag, ox + ux * diag, oy + uy * diag);
            }

            // Horizontal 0-deg reference & solid lead center axis
            Gdiplus::Pen p_href(Gdiplus::Color(180, 255, 255, 255), 1.0f);
            p_href.SetDashStyle(Gdiplus::DashStyleDot);
            const float arc_r = (std::min)(static_cast<float>(mapW), static_cast<float>(mapH)) * 0.34f;
            g.DrawLine(&p_href, cx - arc_r * 1.2f, cy, cx + arc_r * 1.2f, cy);

            Gdiplus::Pen p_lead_axis(Gdiplus::Color(255, 255, 196, 36), 2.0f);
            g.DrawLine(&p_lead_axis, cx - ux * arc_r * 1.35f, cy - uy * arc_r * 1.35f,
                       cx + ux * arc_r * 1.35f, cy + uy * arc_r * 1.35f);

            if (std::abs(lt.twist_angle_deg) > 0.25 && arc_r >= 10.0f) {
                Gdiplus::Pen p_arc(Gdiplus::Color(255, 255, 92, 64), 2.0f);
                g.DrawArc(&p_arc, cx - arc_r, cy - arc_r, arc_r * 2.0f, arc_r * 2.0f,
                          0.0f, static_cast<Gdiplus::REAL>(lt.twist_angle_deg));
            }

            wchar_t ang_tag[48]{};
            std::swprintf(ang_tag, 48, L"Twist \x03B3=%.2f\x00B0", lt.twist_angle_deg);
            const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(compact_lt ? 6.8f : 7.6f), Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush br_tbg(Gdiplus::Color(200, 14, 24, 36));
            Gdiplus::SolidBrush br_tfg(Gdiplus::Color(255, 255, 212, 82));
            Gdiplus::StringFormat sf_tc;
            sf_tc.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_tc.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_tc.SetTrimming(Gdiplus::StringTrimmingNone);
            sf_tc.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
            Gdiplus::RectF meas{};
            g.MeasureString(ang_tag, -1, &f_tag, Gdiplus::PointF(0.0f, 0.0f), &sf_tc, &meas);
            const Gdiplus::REAL tw = meas.Width + 8.0f;
            const Gdiplus::REAL tx = static_cast<Gdiplus::REAL>(mapX + mapW) - tw - 4.0f;
            const Gdiplus::REAL ty = static_cast<Gdiplus::REAL>(mapY + 4);
            g.FillRectangle(&br_tbg, tx, ty, tw, 15.0f);
            g.DrawString(ang_tag, -1, &f_tag, Gdiplus::RectF(tx, ty, tw, 15.0f), &sf_tc, &br_tfg);
            g.Restore(saved_m);
        }
        Gdiplus::Pen p_map_box(Gdiplus::Color(255, 36, 48, 62), 1.0f);
        g.DrawRectangle(&p_map_box, mapX, mapY, mapW, mapH);

        // 2) Lower Zone: Left = 1..12 Harmonic Energy Spectrum, Right = Quantitative Card
        const int leftW = (std::max)(60, contentW * (compact_lt ? 48 : 52) / 100 - 4);
        const int rightX = padL + leftW + 8;
        const int rightW = (std::max)(60, W - padR - rightX);

        Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 249, 251, 254));
        Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 212, 226), 1.0f);
        g.FillRectangle(&br_card, padL, botY, leftW, botH);
        g.DrawRectangle(&p_card, padL, botY, leftW, botH);
        g.FillRectangle(&br_card, rightX, botY, rightW, botH);
        g.DrawRectangle(&p_card, rightX, botY, rightW, botH);

        const Gdiplus::Font& f_ht = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(compact_lt ? 6.8f : 7.4f), Gdiplus::FontStyleBold);
        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 38, 52));
        Gdiplus::SolidBrush br_dim(Gdiplus::Color(255, 76, 92, 108));
        Gdiplus::StringFormat sf_l, sf_c, sf_r;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_c.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_r.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

        {
            Gdiplus::StringFormat sf_ht;
            sf_ht.SetAlignment(Gdiplus::StringAlignmentNear);
            sf_ht.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_ht.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_ht.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            g.DrawString(m11::i18n::Tr(L"1~12 \x9636\x8C10\x6CE2 (%)", L"Harmonics 1-12 (%)"), -1, &f_ht,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + 6), static_cast<Gdiplus::REAL>(botY + 2),
                                        static_cast<Gdiplus::REAL>((std::max)(20, leftW - 12)), 15.0f),
                         &sf_ht, &br_ink);
        }

        const int hpL = padL + 24, hpR = padL + leftW - 6;
        const int hpT = botY + 18, hpB = botY + botH - 16;
        const int hpW = (std::max)(20, hpR - hpL);
        const int hpH = (std::max)(14, hpB - hpT);
        const size_t nh = (std::min)(lt.harmonic_orders.size(), lt.harmonic_energy_pct.size());
        if (nh > 0) {
            double max_e = 10.0;
            for (size_t i = 0; i < nh; ++i) {
                if (std::isfinite(lt.harmonic_energy_pct[i])) max_e = (std::max)(max_e, lt.harmonic_energy_pct[i]);
            }
            const Gdiplus::REAL bw = static_cast<Gdiplus::REAL>(hpW) / static_cast<Gdiplus::REAL>(nh);
            const bool sparse_x = (bw < 16.0f);
            Gdiplus::SolidBrush br_h1(Gdiplus::Color(235, 14, 118, 178));
            Gdiplus::SolidBrush br_hn(Gdiplus::Color(215, 56, 168, 198));
            for (size_t i = 0; i < nh; ++i) {
                const double e = std::isfinite(lt.harmonic_energy_pct[i]) ? (std::max)(0.0, lt.harmonic_energy_pct[i]) : 0.0;
                const Gdiplus::REAL bh = static_cast<Gdiplus::REAL>((e / max_e) * (hpH - 2));
                const Gdiplus::REAL bx = static_cast<Gdiplus::REAL>(hpL) + static_cast<Gdiplus::REAL>(i) * bw + 1.0f;
                const Gdiplus::REAL by = static_cast<Gdiplus::REAL>(hpB) - bh;
                const Gdiplus::REAL rw = (std::max)(2.0f, bw - 2.0f);
                g.FillRectangle((i == 0) ? &br_h1 : &br_hn, bx, by, rw, bh);
                if (nh <= 12 && (!sparse_x || i == 0 || (lt.harmonic_orders[i] % 2 == 0))) {
                    wchar_t ob[8]{};
                    std::swprintf(ob, 8, L"%d", lt.harmonic_orders[i]);
                    g.DrawString(ob, -1, &f_ax, Gdiplus::RectF(bx - 3.0f, static_cast<Gdiplus::REAL>(hpB + 1), rw + 6.0f, 12.0f), &sf_c, &br_dim);
                }
            }
            Gdiplus::Pen p_ax(Gdiplus::Color(255, 92, 108, 124), 1.0f);
            g.DrawLine(&p_ax, hpL, hpT, hpL, hpB);
            g.DrawLine(&p_ax, hpL, hpB, hpR, hpB);
            wchar_t ymax_b[16]{};
            std::swprintf(ymax_b, 16, L"%.0f%%", max_e);
            g.DrawString(ymax_b, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + 1), static_cast<Gdiplus::REAL>(hpT - 2), 22.0f, 12.0f), &sf_r, &br_dim);
            g.DrawString(L"0", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + 1), static_cast<Gdiplus::REAL>(hpB - 10), 22.0f, 12.0f), &sf_r, &br_dim);
        }

        // Right Quantitative Metrics Card (MeasureString auto-shrink + NoWrap | NoClip)
        const bool en_lt = m11::i18n::IsEnglish();
        wchar_t m0[64]{}, m1[64]{}, m2[64]{}, m3[64]{}, m4[64]{};
        std::swprintf(m0, 64, en_lt ? L"Twist \x03B3: %.2f\x00B0" : L"\x626D\x66F2\x89D2 \x03B3: %.2f\x00B0", lt.twist_angle_deg);
        std::swprintf(m1, 64, en_lt ? L"Lead Dr: %ls \x00B5m" : L"\x8F74\x5411\x5BFC\x7A0B Dr: %ls \x00B5m", fmt_num(lt.dr_um).c_str());
        std::swprintf(m2, 64, en_lt ? L"Depth Dt: %ls \x00B5m" : L"\x5BFC\x7A0B\x6DF1\x5EA6 Dt: %ls \x00B5m", fmt_num(lt.dt_um).c_str());
        std::swprintf(m3, 64, en_lt ? L"Waves/rev: %.2f /rev" : L"\x5468\x5411\x6CE2\x6570: %.2f /rev", lt.threads_per_rev);
        std::swprintf(m4, 64, en_lt ? L"Anisotropy: %.3f" : L"\x5404\x5411\x5F02\x6027\x96C6\x4E2D\x5EA6: %.3f", lt.anisotropy_ratio);
        const wchar_t* mlines[5] = { m0, m1, m2, m3, m4 };

        const Gdiplus::REAL boxW = static_cast<Gdiplus::REAL>((std::max)(24, rightW - 10));
        Gdiplus::REAL pt = compact_lt ? 7.0f : 7.8f;
        while (pt > 4.95f) {
            const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            Gdiplus::REAL max_w = 0.0f;
            for (int li = 0; li < 5; ++li) {
                Gdiplus::RectF meas{};
                g.MeasureString(mlines[li], -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_l, &meas);
                if (meas.Width > max_w) max_w = meas.Width;
            }
            if (max_w <= boxW - 2.0f) break;
            pt -= 0.3f;
        }
        const Gdiplus::Font& f_m = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
        const Gdiplus::REAL lh = static_cast<Gdiplus::REAL>((std::max)(10, botH - 6)) / 5.0f;
        for (int li = 0; li < 5; ++li) {
            const Gdiplus::REAL ly = static_cast<Gdiplus::REAL>(botY + 3) + static_cast<Gdiplus::REAL>(li) * lh;
            g.DrawString(mlines[li], -1, &f_m,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 5), ly, boxW, lh),
                         &sf_l, &br_ink);
        }
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 20, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_motif_iso12085(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 246, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& ms = res.motif_study;
    wchar_t badge[96]{};
    if (ms.valid && ms.x_um.size() >= 4) {
        std::swprintf(badge, 96, L"R=%ls\x00B5m \x00B7 W=%ls\x00B5m \x00B7 N_R=%d",
                      fmt_num(ms.r_um).c_str(), fmt_num(ms.w_um).c_str(), static_cast<int>(ms.r_motifs.size()));
    } else {
        std::swprintf(badge, 96, L"%ls", m11::i18n::Tr(L"\x70B9\x6570\x4E0D\x8DB3", L"Too Few Points"));
    }
    const wchar_t* def_t = CanvasViewState::default_frame_title_for_kind(21);
    const wchar_t* title = (title_override && title_override[0]) ? title_override : def_t;
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    if (!ms.valid || ms.x_um.size() < 4 || ms.z_um.size() != ms.x_um.size()) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(8.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_box(Gdiplus::Color(255, 240, 246, 251));
        Gdiplus::Pen p_box(Gdiplus::Color(255, 175, 198, 214), 1.0f);
        Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 42, 68, 90));
        const Gdiplus::REAL mw = (std::min)(static_cast<Gdiplus::REAL>((std::max)(80, W - 28)), 430.0f);
        const Gdiplus::REAL mh = 62.0f;
        const Gdiplus::REAL mx0 = (static_cast<Gdiplus::REAL>(W) - mw) * 0.5f;
        const Gdiplus::REAL my0 = 50.0f + (static_cast<Gdiplus::REAL>((std::max)(68, H - 60)) - mh) * 0.5f;
        g.FillRectangle(&br_box, mx0, my0, mw, mh);
        g.DrawRectangle(&p_box, mx0, my0, mw, mh);
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"\x5F53\x524D\x8F6E\x5ED3\x70B9\x6570\x4E0D\x8DB3 \x2014 \x65E0\x6CD5\x63D0\x53D6 ISO 12085 Motif \x6C9F\x7EB9",
                                   L"Too few profile points to extract ISO 12085 Motif"),
                     -1, &f_msg, Gdiplus::RectF(mx0 + 10.0f, my0, mw - 20.0f, mh), &sf_c, &br_txt);
    } else {
        const bool compact_mf = (W < 420);
        const int sumH = compact_mf ? 44 : 34;
        const int padL = 50, padR = 14, padT = 54, padB = sumH + 26;
        const int pW = (std::max)(36, W - padL - padR);
        const int pH = (std::max)(36, H - padT - padB);

        double x_lo = std::numeric_limits<double>::infinity();
        double x_hi = -std::numeric_limits<double>::infinity();
        double z_lo = std::numeric_limits<double>::infinity();
        double z_hi = -std::numeric_limits<double>::infinity();
        for (size_t i = 0; i < ms.x_um.size(); ++i) {
            const double xv = ms.x_um[i];
            const double zv = ms.z_um[i];
            if (std::isfinite(xv)) {
                x_lo = (std::min)(x_lo, xv);
                x_hi = (std::max)(x_hi, xv);
            }
            if (std::isfinite(zv)) {
                z_lo = (std::min)(z_lo, zv);
                z_hi = (std::max)(z_hi, zv);
            }
        }
        for (const auto& pt : ms.waviness_envelope) {
            if (std::isfinite(pt.second)) {
                z_lo = (std::min)(z_lo, pt.second);
                z_hi = (std::max)(z_hi, pt.second);
            }
        }
        if (!std::isfinite(x_lo) || !std::isfinite(x_hi) || x_hi <= x_lo + 1e-12) {
            x_lo = 0.0;
            x_hi = 1.0;
        }
        if (!std::isfinite(z_lo) || !std::isfinite(z_hi)) {
            z_lo = -1.0;
            z_hi = 1.0;
        }
        const double z_span_raw = z_hi - z_lo;
        if (z_span_raw < 1e-9) {
            z_lo -= 1.0;
            z_hi += 1.0;
        } else {
            z_lo -= 0.09 * z_span_raw;
            z_hi += 0.12 * z_span_raw;
        }
        const double x_span = (std::max)(x_hi - x_lo, 1e-12);
        const double z_span = (std::max)(z_hi - z_lo, 1e-12);

        auto mx = [&](double x) -> Gdiplus::REAL {
            return static_cast<Gdiplus::REAL>(padL + (std::clamp)((x - x_lo) / x_span, 0.0, 1.0) * pW);
        };
        auto my = [&](double z) -> Gdiplus::REAL {
            return static_cast<Gdiplus::REAL>(padT + (1.0 - (std::clamp)((z - z_lo) / z_span, 0.0, 1.0)) * pH);
        };

        Gdiplus::SolidBrush br_plot(Gdiplus::Color(255, 250, 252, 255));
        g.FillRectangle(&br_plot, padL, padT, pW, pH);
        Gdiplus::Pen p_grid(Gdiplus::Color(95, 180, 194, 208), 1.0f);
        p_grid.SetDashStyle(Gdiplus::DashStyleDot);
        for (int k = 1; k < 4; ++k) {
            const int gy = padT + k * pH / 4;
            g.DrawLine(&p_grid, padL, gy, padL + pW, gy);
        }

        {
            Gdiplus::GraphicsState saved_plot = g.Save();
            g.IntersectClip(Gdiplus::Rect(padL, padT, pW, pH));

            // 1) Blue translucent U-shaped roughness motif troughs (r_motifs)
            Gdiplus::SolidBrush br_u_fill(Gdiplus::Color(44, 30, 136, 229));
            Gdiplus::Pen p_u_stroke(Gdiplus::Color(175, 20, 108, 196), 1.1f);
            for (const auto& rm : ms.r_motifs) {
                if (!std::isfinite(rm.x_start_um) || !std::isfinite(rm.x_end_um) ||
                    !std::isfinite(rm.z_p1_um) || !std::isfinite(rm.z_v_um) || !std::isfinite(rm.z_p2_um)) {
                    continue;
                }
                const Gdiplus::REAL x0 = mx(rm.x_start_um);
                const Gdiplus::REAL x1 = mx(rm.x_end_um);
                const Gdiplus::REAL yp1 = my(rm.z_p1_um);
                const Gdiplus::REAL yv = my(rm.z_v_um);
                const Gdiplus::REAL yp2 = my(rm.z_p2_um);
                const Gdiplus::PointF u_pts[4] = {
                    Gdiplus::PointF(x0, yp1),
                    Gdiplus::PointF(x0, yv),
                    Gdiplus::PointF(x1, yv),
                    Gdiplus::PointF(x1, yp2)
                };
                g.FillPolygon(&br_u_fill, u_pts, 4);
                g.DrawLines(&p_u_stroke, u_pts, 4);
            }

            // 2) Original profile curve (NaN-gap safe)
            Gdiplus::Pen p_prof(Gdiplus::Color(255, 22, 40, 64), 1.35f);
            std::vector<Gdiplus::PointF> seg;
            seg.reserve(ms.x_um.size());
            const size_t stride = (std::max<size_t>)(1, ms.x_um.size() / 900);
            for (size_t i = 0; i < ms.x_um.size(); i += stride) {
                if (std::isfinite(ms.x_um[i]) && std::isfinite(ms.z_um[i])) {
                    seg.emplace_back(mx(ms.x_um[i]), my(ms.z_um[i]));
                } else {
                    if (seg.size() >= 2) g.DrawLines(&p_prof, seg.data(), static_cast<INT>(seg.size()));
                    seg.clear();
                }
            }
            if (stride > 1 && !ms.x_um.empty() && std::isfinite(ms.x_um.back()) && std::isfinite(ms.z_um.back())) {
                seg.emplace_back(mx(ms.x_um.back()), my(ms.z_um.back()));
            }
            if (seg.size() >= 2) g.DrawLines(&p_prof, seg.data(), static_cast<INT>(seg.size()));

            // 3) Bold orange waviness upper envelope
            if (ms.waviness_envelope.size() >= 2) {
                std::vector<Gdiplus::PointF> env_pts;
                env_pts.reserve(ms.waviness_envelope.size());
                for (const auto& pt : ms.waviness_envelope) {
                    if (std::isfinite(pt.first) && std::isfinite(pt.second)) {
                        env_pts.emplace_back(mx(pt.first), my(pt.second));
                    }
                }
                if (env_pts.size() >= 2) {
                    Gdiplus::Pen p_env(Gdiplus::Color(245, 238, 108, 12), 2.2f);
                    p_env.SetLineJoin(Gdiplus::LineJoinRound);
                    g.DrawLines(&p_env, env_pts.data(), static_cast<INT>(env_pts.size()));
                    if (env_pts.size() <= 40) {
                        Gdiplus::SolidBrush br_env_pt(Gdiplus::Color(255, 238, 108, 12));
                        for (const auto& ep : env_pts) {
                            g.FillEllipse(&br_env_pt, ep.X - 2.3f, ep.Y - 2.3f, 4.6f, 4.6f);
                        }
                    }
                }
            }

            // Compact top-right legend pill inside plot
            if (pW >= 150) {
                const Gdiplus::Font& f_leg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(6.6f), Gdiplus::FontStyleBold);
                Gdiplus::SolidBrush br_lbg(Gdiplus::Color(215, 255, 255, 255));
                Gdiplus::Pen p_lbox(Gdiplus::Color(180, 178, 194, 210), 0.9f);
                const Gdiplus::REAL lpw = 104.0f, lph = 15.0f;
                const Gdiplus::REAL lpx = static_cast<Gdiplus::REAL>(padL + pW) - lpw - 4.0f;
                const Gdiplus::REAL lpy = static_cast<Gdiplus::REAL>(padT + 4);
                g.FillRectangle(&br_lbg, lpx, lpy, lpw, lph);
                g.DrawRectangle(&p_lbox, lpx, lpy, lpw, lph);
                Gdiplus::SolidBrush br_u(Gdiplus::Color(255, 20, 108, 196));
                Gdiplus::SolidBrush br_w(Gdiplus::Color(255, 224, 96, 8));
                Gdiplus::StringFormat sf_lc;
                sf_lc.SetAlignment(Gdiplus::StringAlignmentNear);
                sf_lc.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_lc.SetTrimming(Gdiplus::StringTrimmingNone);
                sf_lc.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
                g.DrawString(m11::i18n::Tr(L"U\x69FD:R", L"Valley:R"), -1, &f_leg, Gdiplus::RectF(lpx + 4.0f, lpy, 48.0f, lph), &sf_lc, &br_u);
                g.DrawString(m11::i18n::Tr(L"\x5305\x7EDC:W", L"Env:W"), -1, &f_leg, Gdiplus::RectF(lpx + 54.0f, lpy, 48.0f, lph), &sf_lc, &br_w);
            }
            g.Restore(saved_plot);
        }

        Gdiplus::Pen p_box(Gdiplus::Color(255, 38, 50, 64), 1.0f);
        g.DrawRectangle(&p_box, padL, padT, pW, pH);

        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(6.9f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 32, 44, 56));
        detail::draw_left_axis_text(g, f_ax, br_ink, L"\x00B5m", padL, static_cast<Gdiplus::REAL>(padT - 17), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_ink, fmt_axis(z_hi).c_str(), padL, static_cast<Gdiplus::REAL>(padT), 14.0f);
        detail::draw_left_axis_text(g, f_ax, br_ink, fmt_axis(z_lo).c_str(), padL, static_cast<Gdiplus::REAL>(padT + pH - 13), 14.0f);

        Gdiplus::StringFormat sf_l, sf_c, sf_r;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_c.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_r.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        sf_r.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

        wchar_t x_hi_txt[40]{};
        std::swprintf(x_hi_txt, 40, L"%ls \x00B5m", fmt_axis(x_hi).c_str());
        const Gdiplus::REAL xtick_y = static_cast<Gdiplus::REAL>(padT + pH + 2);
        g.DrawString(fmt_axis(x_lo).c_str(), -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL), xtick_y, 52.0f, 13.0f), &sf_l, &br_ink);
        g.DrawString(x_hi_txt, -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(padL + pW - 76), xtick_y, 76.0f, 13.0f), &sf_r, &br_ink);

        // Lower Quantitative Metrics Card (MeasureString auto-fit + NoWrap | NoClip)
        const int sumY = H - sumH - 10;
        const int sumW = (std::max)(40, W - 20);
        Gdiplus::SolidBrush br_sum_bg(Gdiplus::Color(255, 240, 246, 252));
        Gdiplus::Pen p_sum(Gdiplus::Color(255, 194, 210, 226), 1.0f);
        g.FillRectangle(&br_sum_bg, 10, sumY, sumW, sumH);
        g.DrawRectangle(&p_sum, 10, sumY, sumW, sumH);

        const Gdiplus::REAL boxW = static_cast<Gdiplus::REAL>((std::max)(24, sumW - 10));
        auto draw_fitted_lines = [&](const wchar_t* const* lines, int nlines, Gdiplus::REAL max_pt, Gdiplus::REAL min_pt) {
            Gdiplus::REAL pt = max_pt;
            while (pt > min_pt + 0.05f) {
                const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
                Gdiplus::REAL max_w = 0.0f;
                for (int li = 0; li < nlines; ++li) {
                    Gdiplus::RectF meas{};
                    g.MeasureString(lines[li], -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &meas);
                    if (meas.Width > max_w) max_w = meas.Width;
                }
                if (max_w <= boxW - 4.0f) break;
                pt -= 0.3f;
            }
            const Gdiplus::Font& f_draw = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
            const Gdiplus::REAL lh = static_cast<Gdiplus::REAL>(sumH - 4) / static_cast<Gdiplus::REAL>(nlines);
            for (int li = 0; li < nlines; ++li) {
                const Gdiplus::REAL ly = static_cast<Gdiplus::REAL>(sumY + 2) + static_cast<Gdiplus::REAL>(li) * lh;
                g.DrawString(lines[li], -1, &f_draw,
                             Gdiplus::RectF(15.0f, ly, boxW, lh), &sf_c, &br_ink);
            }
        };

        wchar_t l_r[96]{}, l_w[96]{}, l_ab[96]{};
        std::swprintf(l_r, 96, L"R: %ls | Rx: %ls | AR: %ls \x00B5m",
                      fmt_num(ms.r_um).c_str(), fmt_num(ms.rx_um).c_str(), fmt_num(ms.ar_um).c_str());
        std::swprintf(l_w, 96, L"W: %ls | Wx: %ls | AW: %ls \x00B5m",
                      fmt_num(ms.w_um).c_str(), fmt_num(ms.wx_um).c_str(), fmt_num(ms.aw_um).c_str());
        std::swprintf(l_ab, 96, L"A=%.0f \x00B5m | B=%.0f \x00B5m | N_R=%d | N_W=%d",
                      ms.a_limit_um, ms.b_limit_um,
                      static_cast<int>(ms.r_motifs.size()), static_cast<int>(ms.w_motifs.size()));
        if (compact_mf) {
            const wchar_t* lines3[3] = { l_r, l_w, l_ab };
            draw_fitted_lines(lines3, 3, 6.8f, 4.6f);
        } else {
            wchar_t row1[192]{};
            std::swprintf(row1, 192, L"%ls | %ls", l_r, l_w);
            const wchar_t* lines2[2] = { row1, l_ab };
            draw_fitted_lines(lines2, 2, 7.6f, 5.0f);
        }
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 21, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_cd_trench(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& cd = res.cd_trench_study;
    const wchar_t* title = (title_override && title_override[0])
        ? title_override
        : CanvasViewState::default_frame_title_for_kind(22, 0);
    wchar_t badge[64]{};
    if (cd.valid) {
        std::swprintf(badge, 64, L"%ls · Mid=%ls \x00B5m",
                      (cd.resolved_orientation == 2) ? L"H" : L"V",
                      fmt_num(cd.mid_cd_um).c_str());
    } else {
        std::swprintf(badge, 64, L"SEMI P47");
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int topY = st.frame_title ? 44 : 10;
    const int botMargin = 8;
    const int bodyH = (std::max)(40, H - topY - botMargin);

    if (grid.empty() || !cd.valid || cd.scanlines.empty()) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 300) ? 7.2f : 8.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_msg(Gdiplus::Color(255, 84, 98, 114));
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"未检测到有效梯形栅线/沟槽特征 (SEMI P47)",
                                   L"No valid trapezoidal line/trench features detected (SEMI P47)"),
                     -1, &f_msg,
                     Gdiplus::RectF(10.0f, static_cast<Gdiplus::REAL>(topY), static_cast<Gdiplus::REAL>((std::max)(20, W - 20)), static_cast<Gdiplus::REAL>(bodyH)),
                     &sf_c, &br_msg);
        const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
        const int badge_num = (badge_override > 0) ? badge_override : 1;
        draw_reserve_selection_chrome(g, W, H, 22, sel_cmp, badge_num, st.frame_border, false);
        return;
    }

    const int leftX = 8;
    const int leftW = (std::max)(60, (W * 47) / 100 - 12);
    const int rightX = leftX + leftW + 8;
    const int rightW = (std::max)(60, W - rightX - 18);
    const int trH = (std::max)(38, (bodyH * 48) / 100 - 3);
    const int brY = topY + trH + 6;
    const int brH = (std::max)(36, topY + bodyH - brY);

    Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 210, 224), 1.0f);
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 250, 252, 255));
    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 232, 241, 250));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 34, 46));
    Gdiplus::SolidBrush br_sub(Gdiplus::Color(255, 76, 94, 112));

    // 1. Left panel (~47%): 2D pseudocolor + cyan left & magenta right contours + CD/Pitch arrows
    {
        g.FillRectangle(&br_card, leftX, topY, leftW, bodyH);
        const int capH = (H < 210) ? 13 : 16;
        const int imgX = leftX + 3;
        const int imgY = topY + 3;
        const int imgW = (std::max)(16, leftW - 6);
        const int imgH = (std::max)(16, bodyH - capH - 6);

        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (double v : grid.z_um) {
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
            }
        }
        if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
        double dmin = zmin, dmax = zmax;
        if (st.auto_robust_lut && zmax - zmin > 1e-9) {
            if (!detail::calc_fast_percentile_bounds(grid.z_um, 1.0, 99.0, dmin, dmax) || dmax <= dmin + 1e-12) {
                dmin = zmin; dmax = zmax;
            }
        }
        const double dspan = (std::max)(dmax - dmin, 1e-12);
        const bool flat_z = (zmax - zmin < 1e-9);

        std::array<uint32_t, 256> lut256{};
        m11::lut::BuildLut256(st.colorbar, detail::eff_palette_idx(st), detail::eff_pal_invert(st), lut256);

        const int bw = (std::min)(grid.nx, 256);
        const int bh = (std::min)(grid.ny, 256);
        Gdiplus::Bitmap bmp(bw, bh, PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lr(0, 0, bw, bh);
        if (bmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            for (int y = 0; y < bh; ++y) {
                const int sy = (bh > 1) ? (y * (grid.ny - 1) / (bh - 1)) : 0;
                uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                for (int x = 0; x < bw; ++x) {
                    const int sx = (bw > 1) ? (x * (grid.nx - 1) / (bw - 1)) : 0;
                    const double v = grid.z_um[static_cast<size_t>(sy) * grid.nx + static_cast<size_t>(sx)];
                    uint8_t rr = 0, gg = 0, bb = 0;
                    if (!std::isfinite(v)) { rr = 220; gg = 40; bb = 160; }
                    else m11::lut::SampleLut256(lut256, flat_z ? 0.5 : (std::clamp)((v - dmin) / dspan, 0.0, 1.0), rr, gg, bb);
                    row[x * 4 + 0] = bb; row[x * 4 + 1] = gg; row[x * 4 + 2] = rr; row[x * 4 + 3] = 255;
                }
            }
            bmp.UnlockBits(&bd);
        }
        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.DrawImage(&bmp, imgX, imgY, imgW, imgH);

        const double lenX = (std::max)(1e-6, static_cast<double>((std::max)(1, grid.nx - 1)) * (std::max)(grid.dx_um, 1e-9));
        const double lenY = (std::max)(1e-6, static_cast<double>((std::max)(1, grid.ny - 1)) * (std::max)(grid.dy_um, 1e-9));
        auto map_xy = [&](double x_um, double y_um) -> Gdiplus::PointF {
            return Gdiplus::PointF(
                static_cast<Gdiplus::REAL>(imgX + (x_um / lenX) * imgW),
                static_cast<Gdiplus::REAL>(imgY + (y_um / lenY) * imgH)
            );
        };

        Gdiplus::GraphicsState cs = g.Save();
        g.SetClip(Gdiplus::Rect(imgX, imgY, imgW, imgH));

        const size_t n_lines = cd.scanlines.size();
        const double max_jump_scan = (std::max)(cd.mid_cd_um * 1.5, (cd.resolved_orientation == 2 ? lenY : lenX) * 0.25);
        double est_ortho_step = 0.0;
        if (n_lines >= 2) {
            est_ortho_step = std::abs(cd.scanlines.back().pos_ortho_um - cd.scanlines.front().pos_ortho_um) / static_cast<double>(n_lines - 1);
        }
        const double max_jump_ortho = (std::max)(est_ortho_step * 4.5, (cd.resolved_orientation == 2 ? lenX : lenY) * 0.12);

        auto draw_sidewall = [&](const std::vector<double>& cvec, Gdiplus::Color col) {
            if (cvec.size() != n_lines || n_lines == 0) return;
            Gdiplus::Pen pen(col, (W < 320) ? 1.4f : 1.9f);
            Gdiplus::SolidBrush dot_br(col);
            std::vector<Gdiplus::PointF> seg;
            seg.reserve(n_lines);
            double prev_scan = 0.0, prev_ortho = 0.0;
            bool has_prev = false;
            auto flush_seg = [&]() {
                if (seg.size() >= 2) {
                    g.DrawLines(&pen, seg.data(), static_cast<INT>(seg.size()));
                } else if (seg.size() == 1) {
                    g.FillEllipse(&dot_br, seg[0].X - 2.0f, seg[0].Y - 2.0f, 4.0f, 4.0f);
                }
                seg.clear();
            };
            for (size_t i = 0; i < n_lines; ++i) {
                const double scan_u = cvec[i];
                const double ortho_u = cd.scanlines[i].pos_ortho_um;
                if (!std::isfinite(scan_u) || !std::isfinite(ortho_u)) {
                    flush_seg();
                    has_prev = false;
                    continue;
                }
                if (has_prev &&
                    (std::abs(scan_u - prev_scan) > max_jump_scan || std::abs(ortho_u - prev_ortho) > max_jump_ortho)) {
                    flush_seg();
                }
                const double x_u = (cd.resolved_orientation == 2) ? ortho_u : scan_u;
                const double y_u = (cd.resolved_orientation == 2) ? scan_u : ortho_u;
                seg.push_back(map_xy(x_u, y_u));
                prev_scan = scan_u;
                prev_ortho = ortho_u;
                has_prev = true;
            }
            flush_seg();
        };
        draw_sidewall(cd.all_left_contours_um, Gdiplus::Color(245, 0, 238, 255));
        draw_sidewall(cd.all_right_contours_um, Gdiplus::Color(245, 255, 42, 196));

        // Representative CD & Pitch callout arrows
        {
            const auto& mid_smp = cd.scanlines[n_lines / 2];
            const Gdiplus::PointF pL = (cd.resolved_orientation == 2)
                ? map_xy(mid_smp.pos_ortho_um, mid_smp.x_left_um)
                : map_xy(mid_smp.x_left_um, mid_smp.pos_ortho_um);
            const Gdiplus::PointF pR = (cd.resolved_orientation == 2)
                ? map_xy(mid_smp.pos_ortho_um, mid_smp.x_right_um)
                : map_xy(mid_smp.x_right_um, mid_smp.pos_ortho_um);

            Gdiplus::Pen p_cd(Gdiplus::Color(255, 255, 238, 64), 1.8f);
            Gdiplus::AdjustableArrowCap ac_cd(3.8f, 3.2f, TRUE);
            p_cd.SetCustomStartCap(&ac_cd);
            p_cd.SetCustomEndCap(&ac_cd);
            g.DrawLine(&p_cd, pL, pR);

            auto draw_call_pill = [&](const wchar_t* label, const Gdiplus::PointF& anchor, Gdiplus::Color fg_col) {
                if (imgW < 76) return;
                const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((imgW < 130) ? 5.6f : 6.4f), Gdiplus::FontStyleBold);
                Gdiplus::StringFormat sf_tag;
                sf_tag.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_tag.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_tag.SetTrimming(Gdiplus::StringTrimmingNone);
                sf_tag.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                Gdiplus::RectF mb{};
                g.MeasureString(label, -1, &f_tag, Gdiplus::PointF(0.0f, 0.0f), &sf_tag, &mb);
                const Gdiplus::REAL pillW = (std::min)(static_cast<Gdiplus::REAL>(imgW - 4), mb.Width + 6.0f);
                const Gdiplus::REAL pillH = (std::max)(11.0f, mb.Height + 2.0f);
                const Gdiplus::REAL lx = (std::clamp)(anchor.X - pillW * 0.5f, static_cast<Gdiplus::REAL>(imgX + 2), static_cast<Gdiplus::REAL>(imgX + imgW) - pillW - 2.0f);
                const Gdiplus::REAL ly = (std::clamp)(anchor.Y - pillH - 2.0f, static_cast<Gdiplus::REAL>(imgY + 2), static_cast<Gdiplus::REAL>(imgY + imgH) - pillH - 2.0f);
                Gdiplus::SolidBrush br_tagbg(Gdiplus::Color(200, 14, 24, 36));
                Gdiplus::SolidBrush br_fg(fg_col);
                g.FillRectangle(&br_tagbg, lx, ly, pillW, pillH);
                g.DrawString(label, -1, &f_tag, Gdiplus::RectF(lx, ly, pillW, pillH), &sf_tag, &br_fg);
            };

            if (cd.pitch_um > 1e-6) {
                const double mid_scan = 0.5 * (mid_smp.x_left_um + mid_smp.x_right_um);
                const double domain_scan = (cd.resolved_orientation == 2) ? lenY : lenX;
                const double p_end = (mid_scan + cd.pitch_um <= domain_scan * 0.96)
                    ? (mid_scan + cd.pitch_um) : (std::max)(0.0, mid_scan - cd.pitch_um);
                const double p_ortho = (std::min)((cd.resolved_orientation == 2 ? lenX : lenY) * 0.88,
                                                  mid_smp.pos_ortho_um + 0.12 * (cd.resolved_orientation == 2 ? lenX : lenY));
                const Gdiplus::PointF q0 = (cd.resolved_orientation == 2) ? map_xy(p_ortho, mid_scan) : map_xy(mid_scan, p_ortho);
                const Gdiplus::PointF q1 = (cd.resolved_orientation == 2) ? map_xy(p_ortho, p_end) : map_xy(p_end, p_ortho);
                Gdiplus::Pen p_pit(Gdiplus::Color(245, 110, 255, 130), 1.5f);
                p_pit.SetCustomStartCap(&ac_cd);
                p_pit.SetCustomEndCap(&ac_cd);
                g.DrawLine(&p_pit, q0, q1);
                draw_call_pill(L"Pitch", Gdiplus::PointF(0.5f * (q0.X + q1.X), 0.5f * (q0.Y + q1.Y)), Gdiplus::Color(255, 140, 255, 160));
            }
            draw_call_pill(L"CD", Gdiplus::PointF(0.5f * (pL.X + pR.X), 0.5f * (pL.Y + pR.Y)), Gdiplus::Color(255, 255, 240, 96));
        }
        g.Restore(cs);

        Gdiplus::Pen p_img(Gdiplus::Color(255, 60, 74, 90), 1.0f);
        g.DrawRectangle(&p_img, imgX, imgY, imgW, imgH);
        wchar_t cap[80]{};
        std::swprintf(cap, 80, (leftW < 150) ? L"%.1f×%.1f\x00B5m N=%d" : L"%.1f×%.1f \x00B5m (N=%d)", lenX, lenY, cd.feature_count);
        Gdiplus::StringFormat sf_l;
        sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        const Gdiplus::REAL cap_max_w = static_cast<Gdiplus::REAL>((std::max)(20, leftW - 8));
        Gdiplus::REAL cap_pt = (leftW < 150) ? 6.0f : 6.8f;
        while (cap_pt > 4.65f) {
            const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(cap_pt), Gdiplus::FontStyleRegular);
            Gdiplus::RectF cb{};
            g.MeasureString(cap, -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_l, &cb);
            if (cb.Width <= cap_max_w) break;
            cap_pt -= 0.3f;
        }
        const Gdiplus::Font& f_cap = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(cap_pt), Gdiplus::FontStyleRegular);
        g.DrawString(cap, -1, &f_cap,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 4), static_cast<Gdiplus::REAL>(imgY + imgH + 1),
                                    cap_max_w, static_cast<Gdiplus::REAL>(capH)),
                     &sf_l, &br_sub);
        g.DrawRectangle(&p_card, leftX, topY, leftW, bodyH);
    }

    // 2. Top-right card: averaged cross-section profile + 20%/50%/80% dashed lines + trapezoid markers
    {
        g.FillRectangle(&br_card, rightX, topY, rightW, trH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, rightX + 1, topY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 6.0f : 7.0f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        wchar_t hdr_tr[64]{};
        std::swprintf(hdr_tr, 64, L"%ls (%ls)",
                      (W < 320) ? m11::i18n::Tr(L"梯形截面", L"Trapezoid")
                                : m11::i18n::Tr(L"平均截面轮廓 (SEMI P47)", L"Mean Cross-Section (SEMI P47)"),
                      (cd.resolved_polarity == 2) ? L"Trench" : L"Ridge");
        g.DrawString(hdr_tr, -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 5), static_cast<Gdiplus::REAL>(topY + 1),
                                    static_cast<Gdiplus::REAL>(rightW - 10), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int badgeBarH = (trH < 72) ? 12 : 15;
        const int px0 = rightX + 6;
        const int py0 = topY + hdrH + 3;
        const int pw = (std::max)(20, rightW - 12);
        const int ph = (std::max)(18, trH - hdrH - badgeBarH - 6);

        if (cd.avg_prof_x_um.size() >= 2 && cd.avg_prof_z_um.size() == cd.avg_prof_x_um.size()) {
            const double xmin_f = cd.avg_prof_x_um.front();
            const double xmax_f = cd.avg_prof_x_um.back();
            double xl_lo = (std::min)(cd.avg_xl_20, cd.avg_xl_80);
            double xr_hi = (std::max)(cd.avg_xr_20, cd.avg_xr_80);
            if (!std::isfinite(xl_lo) || !std::isfinite(xr_hi) || xr_hi <= xl_lo) {
                xl_lo = xmin_f; xr_hi = xmax_f;
            }
            const double feat_w = (std::max)(xr_hi - xl_lo, 1e-6);
            const double x_lo = (std::max)(xmin_f, xl_lo - feat_w * 0.45);
            const double x_hi = (std::min)(xmax_f, xr_hi + feat_w * 0.45);
            const double x_sp = (std::max)(x_hi - x_lo, 1e-6);

            double zmin = std::numeric_limits<double>::infinity(), zmax = -std::numeric_limits<double>::infinity();
            for (size_t i = 0; i < cd.avg_prof_x_um.size(); ++i) {
                if (cd.avg_prof_x_um[i] >= x_lo && cd.avg_prof_x_um[i] <= x_hi && std::isfinite(cd.avg_prof_z_um[i])) {
                    zmin = (std::min)(zmin, cd.avg_prof_z_um[i]);
                    zmax = (std::max)(zmax, cd.avg_prof_z_um[i]);
                }
            }
            if (!std::isfinite(zmin) || zmax <= zmin + 1e-12) {
                zmin = (std::min)(cd.z_base_um, cd.z_plat_um) - 0.5;
                zmax = (std::max)(cd.z_base_um, cd.z_plat_um) + 0.5;
            }
            const double zpad = (std::max)(1e-6, (zmax - zmin) * 0.14);
            const double y_lo = zmin - zpad;
            const double y_hi = zmax + zpad;
            const double y_sp = (std::max)(y_hi - y_lo, 1e-9);

            auto mx = [&](double x) -> Gdiplus::REAL {
                return static_cast<Gdiplus::REAL>(px0 + ((x - x_lo) / x_sp) * pw);
            };
            auto my = [&](double z) -> Gdiplus::REAL {
                return static_cast<Gdiplus::REAL>(py0 + (1.0 - (z - y_lo) / y_sp) * ph);
            };

            Gdiplus::GraphicsState pcs = g.Save();
            g.SetClip(Gdiplus::Rect(px0, py0, pw, ph));

            // 20% / 50% / 80% dashed threshold lines
            const double pcts[3] = { cd.thr_bot_pct, cd.thr_mid_pct, cd.thr_top_pct };
            const Gdiplus::Color thCols[3] = {
                Gdiplus::Color(205, 224, 128, 24),
                Gdiplus::Color(220, 0, 152, 208),
                Gdiplus::Color(205, 22, 160, 96)
            };
            for (int ti = 0; ti < 3; ++ti) {
                const double z_th = cd.z_base_um + (pcts[ti] / 100.0) * (cd.z_plat_um - cd.z_base_um);
                const Gdiplus::REAL yt = my(z_th);
                Gdiplus::Pen p_th(thCols[ti], 1.0f);
                p_th.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawLine(&p_th, static_cast<Gdiplus::REAL>(px0), yt, static_cast<Gdiplus::REAL>(px0 + pw), yt);
            }

            // Averaged profile curve
            std::vector<Gdiplus::PointF> pts;
            pts.reserve(cd.avg_prof_x_um.size());
            for (size_t i = 0; i < cd.avg_prof_x_um.size(); ++i) {
                if (cd.avg_prof_x_um[i] >= x_lo - x_sp * 0.05 && cd.avg_prof_x_um[i] <= x_hi + x_sp * 0.05 &&
                    std::isfinite(cd.avg_prof_z_um[i])) {
                    pts.push_back(Gdiplus::PointF(mx(cd.avg_prof_x_um[i]), my(cd.avg_prof_z_um[i])));
                }
            }
            if (pts.size() >= 2) {
                Gdiplus::Pen p_prof(Gdiplus::Color(255, 16, 98, 178), (W < 320) ? 1.4f : 1.9f);
                g.DrawLines(&p_prof, pts.data(), static_cast<INT>(pts.size()));
            }

            // Highlighted trapezoid sidewall segments & threshold markers
            const double z20 = cd.z_base_um + (cd.thr_bot_pct / 100.0) * (cd.z_plat_um - cd.z_base_um);
            const double z50 = cd.z_base_um + (cd.thr_mid_pct / 100.0) * (cd.z_plat_um - cd.z_base_um);
            const double z80 = cd.z_base_um + (cd.thr_top_pct / 100.0) * (cd.z_plat_um - cd.z_base_um);
            Gdiplus::Pen p_swL(Gdiplus::Color(240, 0, 185, 220), 1.6f);
            Gdiplus::Pen p_swR(Gdiplus::Color(240, 224, 48, 168), 1.6f);
            g.DrawLine(&p_swL, mx(cd.avg_xl_20), my(z20), mx(cd.avg_xl_80), my(z80));
            g.DrawLine(&p_swR, mx(cd.avg_xr_20), my(z20), mx(cd.avg_xr_80), my(z80));

            Gdiplus::SolidBrush br_L(Gdiplus::Color(255, 0, 195, 232));
            Gdiplus::SolidBrush br_R(Gdiplus::Color(255, 236, 48, 176));
            const float rad = (W < 320) ? 2.2f : 2.8f;
            const double xLs[3] = { cd.avg_xl_20, cd.avg_xl_50, cd.avg_xl_80 };
            const double xRs[3] = { cd.avg_xr_20, cd.avg_xr_50, cd.avg_xr_80 };
            const double zs[3] = { z20, z50, z80 };
            for (int k = 0; k < 3; ++k) {
                g.FillEllipse(&br_L, mx(xLs[k]) - rad, my(zs[k]) - rad, rad * 2.0f, rad * 2.0f);
                g.FillEllipse(&br_R, mx(xRs[k]) - rad, my(zs[k]) - rad, rad * 2.0f, rad * 2.0f);
            }
            g.Restore(pcs);
        }

        // Concise callout badges inside top-right card bottom bar
        wchar_t tr_badges[128]{};
        if (rightW < 235) {
            std::swprintf(tr_badges, 128, L"Top:%.2f Mid:%.2f Bot:%.2f",
                          cd.top_cd_um, cd.mid_cd_um, cd.bot_cd_um);
        } else {
            std::swprintf(tr_badges, 128, L"Top:%ls Mid:%ls Bot:%ls | H:%ls | SWA:%.1f°",
                          fmt_num(cd.top_cd_um).c_str(), fmt_num(cd.mid_cd_um).c_str(),
                          fmt_num(cd.bot_cd_um).c_str(), fmt_num(cd.depth_um).c_str(),
                          0.5 * (cd.swa_left_deg + cd.swa_right_deg));
        }
        const Gdiplus::REAL tr_b_max_w = static_cast<Gdiplus::REAL>((std::max)(20, rightW - 14));
        Gdiplus::REAL tr_b_pt = (rightW < 235) ? 6.0f : 6.4f;
        while (tr_b_pt > 4.6f) {
            const Gdiplus::Font& f_probe = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(tr_b_pt), Gdiplus::FontStyleBold);
            Gdiplus::RectF bb{};
            g.MeasureString(tr_badges, -1, &f_probe, Gdiplus::PointF(0.0f, 0.0f), &sf_h, &bb);
            if (bb.Width <= tr_b_max_w) break;
            tr_b_pt -= 0.25f;
        }
        const Gdiplus::Font& f_b = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(tr_b_pt), Gdiplus::FontStyleBold);
        Gdiplus::SolidBrush br_b(Gdiplus::Color(255, 16, 76, 132));
        g.DrawString(tr_badges, -1, &f_b,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 7), static_cast<Gdiplus::REAL>(topY + trH - badgeBarH - 1),
                                    tr_b_max_w, static_cast<Gdiplus::REAL>(badgeBarH)),
                     &sf_h, &br_b);
        g.DrawRectangle(&p_card, rightX, topY, rightW, trH);
    }

    // 3. Bottom-right card: Adaptive ellipsis-safe SEMI P47 summary metrics
    {
        g.FillRectangle(&br_card, rightX, brY, rightW, brH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, rightX + 1, brY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 6.0f : 7.0f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_m;
        sf_m.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_m.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_m.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_m.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((rightW < 235) ? m11::i18n::Tr(L"SEMI P47 参数汇总", L"SEMI P47 Summary")
                                    : m11::i18n::Tr(L"SEMI P47 临界尺寸与线边缘粗糙度汇总", L"SEMI P47 Critical Dimensions & LER/LWR"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 5), static_cast<Gdiplus::REAL>(brY + 1),
                                    static_cast<Gdiplus::REAL>(rightW - 10), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_m, &br_ink);

        wchar_t m_mid[64]{}, m_tb[64]{}, m_pd[64]{}, m_swa[64]{}, m_ler[64]{}, m_lwr[64]{}, m_xa[64]{};
        std::swprintf(m_mid, 64, L"Mid CD(%.0f%%): %ls \x00B5m", cd.thr_mid_pct, fmt_num(cd.mid_cd_um).c_str());
        std::swprintf(m_tb,  64, L"Top/Bot: %ls / %ls \x00B5m", fmt_num(cd.top_cd_um).c_str(), fmt_num(cd.bot_cd_um).c_str());
        std::swprintf(m_pd,  64, L"Pitch/H: %ls / %ls \x00B5m", fmt_num(cd.pitch_um).c_str(), fmt_num(cd.depth_um).c_str());
        std::swprintf(m_swa, 64, L"SWA L/R: %.1f° / %.1f°", cd.swa_left_deg, cd.swa_right_deg);
        std::swprintf(m_ler, 64, L"3\x03C3 LER: %.1f / %.1f nm", cd.ler_left_3s_nm, cd.ler_right_3s_nm);
        std::swprintf(m_lwr, 64, L"3\x03C3 LWR: %.1f nm", cd.lwr_3s_nm);
        std::swprintf(m_xa,  64, L"\x03BE / \x03B1: %ls \x00B5m / %.2f", fmt_num(cd.corr_len_xi_um).c_str(), cd.rough_exp_alpha);

        const int bodyY = brY + hdrH + 2;
        const int mH = (std::max)(16, brH - hdrH - 4);
        const int mW = (std::max)(24, rightW - 10);

        if (rightW >= 210) {
            const wchar_t* colL[4] = { m_mid, m_tb, m_pd, m_swa };
            const wchar_t* colR[4] = { m_ler, m_lwr, m_xa, L"" };
            const Gdiplus::REAL cw = static_cast<Gdiplus::REAL>(mW - 6) * 0.5f;
            const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(mH) / 4.0f;
            Gdiplus::REAL pt = (H < 280) ? 6.2f : 7.4f;
            while (pt > 5.0f) {
                const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
                Gdiplus::REAL mw = 0.0f;
                for (int r = 0; r < 4; ++r) {
                    Gdiplus::RectF b1{}, b2{};
                    g.MeasureString(colL[r], -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b1);
                    mw = (std::max)(mw, b1.Width);
                    if (colR[r][0]) {
                        g.MeasureString(colR[r], -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b2);
                        mw = (std::max)(mw, b2.Width);
                    }
                }
                if (mw <= cw - 2.0f) break;
                pt -= 0.3f;
            }
            const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            for (int r = 0; r < 4; ++r) {
                const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(bodyY) + static_cast<Gdiplus::REAL>(r) * rh;
                g.DrawString(colL[r], -1, &fd, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 5), ry, cw, rh), &sf_m, &br_ink);
                if (colR[r][0]) {
                    g.DrawString(colR[r], -1, &fd, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 9) + cw, ry, cw, rh), &sf_m, &br_ink);
                }
            }
        } else {
            // Compact narrow card (e.g. 240x170): pack 4 concise single-line rows so all metrics stay readable
            wchar_t c0[96]{}, c1[96]{}, c2[96]{}, c3[96]{};
            std::swprintf(c0, 96, L"Mid:%.2f Top/Bot:%.2f/%.2f", cd.mid_cd_um, cd.top_cd_um, cd.bot_cd_um);
            std::swprintf(c1, 96, L"P:%.2f H:%.2f SWA:%.1f°", cd.pitch_um, cd.depth_um, 0.5 * (cd.swa_left_deg + cd.swa_right_deg));
            std::swprintf(c2, 96, L"LER:%.0f/%.0f LWR:%.0fnm", cd.ler_left_3s_nm, cd.ler_right_3s_nm, cd.lwr_3s_nm);
            std::swprintf(c3, 96, L"\x03BE:%.2f\x00B5m \x03B1:%.2f (N=%d)", cd.corr_len_xi_um, cd.rough_exp_alpha, cd.feature_count);
            const wchar_t* rows[4] = { c0, c1, c2, c3 };
            const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(mH) / 4.0f;
            Gdiplus::REAL pt = 5.8f;
            while (pt > 4.6f) {
                const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
                Gdiplus::REAL mw = 0.0f;
                for (int r = 0; r < 4; ++r) {
                    Gdiplus::RectF b{};
                    g.MeasureString(rows[r], -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b);
                    mw = (std::max)(mw, b.Width);
                }
                if (mw <= static_cast<Gdiplus::REAL>(mW - 2)) break;
                pt -= 0.3f;
            }
            const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            for (int r = 0; r < 4; ++r) {
                const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(bodyY) + static_cast<Gdiplus::REAL>(r) * rh;
                g.DrawString(rows[r], -1, &fd, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), ry, static_cast<Gdiplus::REAL>(mW), rh), &sf_m, &br_ink);
            }
        }
        g.DrawRectangle(&p_card, rightX, brY, rightW, brH);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 22, sel_cmp, badge_num, st.frame_border, false);
}

namespace detail {

inline void bipolar_dev_color(
    double dev,
    double tol,
    double max_abs,
    double shade,
    uint8_t& out_r,
    uint8_t& out_g,
    uint8_t& out_b
) {
    const double safe_tol = (std::max)(tol, 1e-6);
    const double safe_max = (std::max)(max_abs, safe_tol * 1.25);
    double r = 34.0, gr = 186.0, b = 108.0;
    if (std::abs(dev) <= safe_tol) {
        const double u = dev / safe_tol; // -1..+1 -> slight cool-emerald to warm-emerald
        r = 26.0 + (u + 1.0) * 16.0;
        gr = 188.0 - std::abs(u) * 14.0;
        b = 132.0 - (u + 1.0) * 24.0;
    } else if (dev > safe_tol) {
        const double u = (std::clamp)((dev - safe_tol) / (safe_max - safe_tol), 0.0, 1.0);
        r = 242.0 - u * 16.0;
        gr = 156.0 - u * 124.0;
        b = 48.0 - u * 10.0;
    } else {
        const double u = (std::clamp)(((-dev) - safe_tol) / (safe_max - safe_tol), 0.0, 1.0);
        r = 46.0 - u * 20.0;
        gr = 172.0 - u * 104.0;
        b = 232.0 - u * 14.0;
    }
    const double s = (std::clamp)(shade, 0.25, 1.15);
    out_r = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::lround(r * s)), 0, 255));
    out_g = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::lround(gr * s)), 0, 255));
    out_b = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::lround(b * s)), 0, 255));
}

} // namespace detail

inline void render_vp_shell_cad(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& sc = res.shell_cad_study;
    const wchar_t* title = (title_override && title_override[0])
        ? title_override
        : CanvasViewState::default_frame_title_for_kind(23, 0);
    wchar_t badge[64]{};
    if (sc.valid) {
        std::swprintf(badge, 64, L"In-Tol %.1f%% · RMS %ls \x00B5m", sc.in_tol_pct, fmt_num(sc.rms_dev_um).c_str());
    } else {
        std::swprintf(badge, 64, L"Shell CAD");
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int topY = st.frame_title ? 44 : 10;
    const int botMargin = 8;
    const int bodyH = (std::max)(40, H - topY - botMargin);

    if (grid.empty() || !sc.valid || sc.disp_verts.empty() || sc.disp_tris.empty()) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 300) ? 7.2f : 8.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_msg(Gdiplus::Color(255, 84, 98, 114));
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"未检测到有效 Shell CAD 形态偏差比对数据",
                                   L"No valid Shell CAD form-deviation data available"),
                     -1, &f_msg,
                     Gdiplus::RectF(10.0f, static_cast<Gdiplus::REAL>(topY),
                                    static_cast<Gdiplus::REAL>((std::max)(20, W - 24)), static_cast<Gdiplus::REAL>(bodyH)),
                     &sf_c, &br_msg);
        const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
        const int badge_num = (badge_override > 0) ? badge_override : 1;
        draw_reserve_selection_chrome(g, W, H, 23, sel_cmp, badge_num, st.frame_border, false);
        return;
    }

    const int leftX = 8;
    const int leftW = (std::max)(72, (W * 55) / 100 - 10);
    const int rightX = leftX + leftW + 6;
    const int rightW = (std::max)(56, W - rightX - 16);
    const int trH = (std::max)(36, (bodyH * 48) / 100 - 3);
    const int brY = topY + trH + 6;
    const int brH = (std::max)(36, topY + bodyH - brY);

    Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 210, 224), 1.0f);
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 250, 252, 255));
    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 232, 241, 250));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 34, 46));
    Gdiplus::SolidBrush br_sub(Gdiplus::Color(255, 76, 94, 112));

    const double tol = (std::max)(sc.tol_um, 1e-6);
    const double max_abs = (std::max)(tol * 1.35, (std::max)(std::abs(sc.max_pos_dev_um), std::abs(sc.max_neg_dev_um)));

    // 1. Left (~55%): Phong-shaded 3D deviation mesh + Bipolar Tolerance Colorbar
    {
        g.FillRectangle(&br_card, leftX, topY, leftW, bodyH);
        const int cbZoneW = (leftW >= 150) ? 46 : 36;
        const int cbW = (leftW >= 150) ? 10 : 8;
        const int cbX = leftX + leftW - cbZoneW + 2;
        const int meshX = leftX + 3;
        const int meshY = topY + 3;
        const int meshW = (std::max)(24, leftW - cbZoneW - 6);
        const int meshH = (std::max)(24, bodyH - 6);

        const size_t nv = sc.disp_verts.size();
        const size_t nt = sc.disp_tris.size();
        double minx = 1e30, miny = 1e30, minz = 1e30;
        double maxx = -1e30, maxy = -1e30, maxz = -1e30;
        for (size_t i = 0; i < nv; ++i) {
            const auto& v = sc.disp_verts[i];
            if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) continue;
            minx = (std::min)(minx, v.x); maxx = (std::max)(maxx, v.x);
            miny = (std::min)(miny, v.y); maxy = (std::max)(maxy, v.y);
            minz = (std::min)(minz, v.z); maxz = (std::max)(maxz, v.z);
        }
        const double cx = 0.5 * (minx + maxx), cy = 0.5 * (miny + maxy), cz = 0.5 * (minz + maxz);
        const double span3 = (std::max)(1e-6, (std::max)(maxx - minx, (std::max)(maxy - miny, maxz - minz)));
        const bool use_shell_cam = (std::isfinite(st.shell_zoom) && st.shell_zoom > 0.0);
        const double yaw = use_shell_cam
            ? (std::isfinite(st.shell_yaw) ? st.shell_yaw : 0.62)
            : (std::isfinite(st.rot_yaw) ? st.rot_yaw : 0.62);
        const double pitch = use_shell_cam
            ? (std::isfinite(st.shell_pitch) ? st.shell_pitch : 0.56)
            : (std::isfinite(st.rot_pitch) ? st.rot_pitch : 0.56);
        const double eff_shell_zoom = use_shell_cam
            ? (std::clamp)(st.shell_zoom, 0.25, 3.0)
            : ((std::isfinite(st.zoom_3d) && st.zoom_3d > 0.0) ? (std::clamp)(st.zoom_3d, 0.25, 3.0) : 1.0);
        const double cyw = std::cos(yaw), syw = std::sin(yaw);
        const double cph = std::cos(pitch), sph = std::sin(pitch);

        struct ProjV { float x, y, z; };
        std::vector<ProjV> pv(nv);
        float px_lo = 1e30f, px_hi = -1e30f, py_lo = 1e30f, py_hi = -1e30f;
        const double z_stretch = (span3 / (std::max)(1e-6, maxz - minz)) > 8.0 ? 2.2 : 1.0;
        for (size_t i = 0; i < nv; ++i) {
            const double dx = sc.disp_verts[i].x - cx;
            const double dy = sc.disp_verts[i].y - cy;
            const double dz = (sc.disp_verts[i].z - cz) * z_stretch;
            const double x1 = dx * cyw - dy * syw;
            const double y1 = dx * syw + dy * cyw;
            const double y2 = y1 * cph - dz * sph;
            const double z2 = y1 * sph + dz * cph;
            const float fx = static_cast<float>(x1);
            const float fy = static_cast<float>(-z2);
            const float fz = static_cast<float>(y2);
            pv[i] = { fx, fy, fz };
            if (fx < px_lo) px_lo = fx; if (fx > px_hi) px_hi = fx;
            if (fy < py_lo) py_lo = fy; if (fy > py_hi) py_hi = fy;
        }
        const float sc_px = static_cast<float>(eff_shell_zoom) * 0.85f * (std::min)(
            static_cast<float>(meshW) / (std::max)(1e-4f, px_hi - px_lo),
            static_cast<float>(meshH) / (std::max)(1e-4f, py_hi - py_lo));
        const float ox = static_cast<float>(meshX) + 0.5f * static_cast<float>(meshW) - 0.5f * (px_lo + px_hi) * sc_px;
        const float oy = static_cast<float>(meshY) + 0.5f * static_cast<float>(meshH) - 0.5f * (py_lo + py_hi) * sc_px;

        struct SortTri { uint32_t idx; float depth; };
        const size_t tri_step = (!detail::is_exporting(st) && st.runtime_interactive_drag && nt > 4000)
            ? ((nt > 24000) ? 4u : 2u) : 1u;
        std::vector<SortTri> order;
        order.reserve((nt + tri_step - 1u) / tri_step);
        for (size_t t = 0; t < nt; t += tri_step) {
            const auto& tr = sc.disp_tris[t];
            if (tr.v0 >= nv || tr.v1 >= nv || tr.v2 >= nv) continue;
            const float zavg = (pv[tr.v0].z + pv[tr.v1].z + pv[tr.v2].z) / 3.0f;
            order.push_back({ static_cast<uint32_t>(t), zavg });
        }
        std::sort(order.begin(), order.end(), [](const SortTri& a, const SortTri& b) {
            return a.depth < b.depth;
        });

        Gdiplus::GraphicsState mcs = g.Save();
        g.SetClip(Gdiplus::Rect(meshX, meshY, meshW, meshH));
        Gdiplus::SolidBrush mesh_br(Gdiplus::Color(255, 64, 180, 120));
        const bool has_dev = (sc.disp_dev_um.size() == nv);
        for (const auto& item : order) {
            const auto& tr = sc.disp_tris[item.idx];
            const ProjV& a = pv[tr.v0];
            const ProjV& b = pv[tr.v1];
            const ProjV& c = pv[tr.v2];
            const Gdiplus::PointF pts[3] = {
                { ox + a.x * sc_px, oy + a.y * sc_px },
                { ox + b.x * sc_px, oy + b.y * sc_px },
                { ox + c.x * sc_px, oy + c.y * sc_px }
            };
            const double ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
            const double vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
            const double nx_v = uy * vz - uz * vy;
            const double ny_v = uz * vx - ux * vz;
            const double nz_v = ux * vy - uy * vx;
            const double nlen = std::sqrt(nx_v * nx_v + ny_v * ny_v + nz_v * nz_v);
            double shade = 0.72;
            if (nlen > 1e-9) {
                const double ndotl = std::abs((nx_v * 0.30 - ny_v * 0.42 + nz_v * 0.85) / nlen);
                const double spec = std::pow((std::max)(0.0, std::abs(nz_v) / nlen), 10.0);
                shade = 0.42 + 0.56 * ndotl + 0.14 * spec;
            }
            const double dev_t = has_dev
                ? ((sc.disp_dev_um[tr.v0] + sc.disp_dev_um[tr.v1] + sc.disp_dev_um[tr.v2]) / 3.0)
                : 0.0;
            uint8_t cr = 0, cg = 0, cb = 0;
            detail::bipolar_dev_color(dev_t, tol, max_abs, shade, cr, cg, cb);
            mesh_br.SetColor(Gdiplus::Color(255, cr, cg, cb));
            g.FillPolygon(&mesh_br, pts, 3);
        }
        g.Restore(mcs);

        // Bipolar Tolerance Colorbar (+Max, +Tol, 0, -Tol, -Max)
        const int cbTop = topY + 10;
        const int cbBot = topY + bodyH - 10;
        const int cbH = (std::max)(20, cbBot - cbTop);
        Gdiplus::Pen p_cb(Gdiplus::Color(255, 0, 0, 0), 1.0f);
        for (int py = 0; py < cbH; ++py) {
            const double frac = 1.0 - 2.0 * static_cast<double>(py) / static_cast<double>((std::max)(1, cbH - 1));
            uint8_t rr = 0, gg = 0, bb = 0;
            detail::bipolar_dev_color(frac * max_abs, tol, max_abs, 1.0, rr, gg, bb);
            p_cb.SetColor(Gdiplus::Color(255, rr, gg, bb));
            g.DrawLine(&p_cb, cbX, cbTop + py, cbX + cbW, cbTop + py);
        }
        Gdiplus::Pen p_cbb(Gdiplus::Color(255, 42, 54, 68), 1.0f);
        g.DrawRectangle(&p_cbb, cbX, cbTop, cbW, cbH);

        const double tick_vals[5] = { max_abs, tol, 0.0, -tol, -max_abs };
        wchar_t tlbls[5][24]{};
        std::swprintf(tlbls[0], 24, L"+%.1f", max_abs);
        std::swprintf(tlbls[1], 24, L"+%.1f", tol);
        std::swprintf(tlbls[2], 24, L"0");
        std::swprintf(tlbls[3], 24, L"-%.1f", tol);
        std::swprintf(tlbls[4], 24, L"-%.1f", max_abs);
        Gdiplus::StringFormat sf_cb;
        sf_cb.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_cb.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_cb.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_cb.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        const Gdiplus::REAL lblW = static_cast<Gdiplus::REAL>((std::max)(14, leftX + leftW - (cbX + cbW + 3) - 2));
        Gdiplus::REAL cb_pt = (leftW >= 150) ? 5.8f : 4.8f;
        while (cb_pt > 4.2f) {
            const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(cb_pt), Gdiplus::FontStyleRegular);
            Gdiplus::REAL mw = 0.0f;
            for (int ti = 0; ti < 5; ++ti) {
                Gdiplus::RectF b{};
                g.MeasureString(tlbls[ti], -1, &fp, Gdiplus::PointF(0, 0), &sf_cb, &b);
                mw = (std::max)(mw, b.Width);
            }
            if (mw <= lblW) break;
            cb_pt -= 0.25f;
        }
        const Gdiplus::Font& f_cb = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(cb_pt), Gdiplus::FontStyleRegular);
        Gdiplus::Pen p_tolmk(Gdiplus::Color(255, 22, 148, 86), 1.2f);
        for (int ti = 0; ti < 5; ++ti) {
            const float ty = static_cast<float>(cbTop) + static_cast<float>((max_abs - tick_vals[ti]) / (2.0 * max_abs)) * static_cast<float>(cbH);
            g.DrawLine((ti == 1 || ti == 3) ? &p_tolmk : &p_cbb, static_cast<float>(cbX), ty, static_cast<float>(cbX + cbW + 2), ty);
            g.DrawString(tlbls[ti], -1, &f_cb,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(cbX + cbW + 3), ty - 6.0f, lblW, 12.0f),
                         &sf_cb, &br_ink);
        }
        g.DrawRectangle(&p_card, leftX, topY, leftW, bodyH);
    }

    // 2. Top-right: Signed Deviation Histogram + ±Tol dashed vertical lines
    {
        g.FillRectangle(&br_card, rightX, topY, rightW, trH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, rightX + 1, topY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 5.8f : 6.8f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((rightW < 195) ? m11::i18n::Tr(L"偏差直方图 (±Tol)", L"Deviation Hist. (±Tol)")
                                    : m11::i18n::Tr(L"有符号形态偏差直方图 (±Tol)", L"Signed Form Deviation Histogram (±Tol)"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 5), static_cast<Gdiplus::REAL>(topY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(20, rightW - 10)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int px0 = rightX + 6;
        const int py0 = topY + hdrH + 4;
        const int pw = (std::max)(20, rightW - 12);
        const int ph = (std::max)(16, trH - hdrH - 18);
        if (!sc.hist_centers_um.empty() && sc.hist_centers_um.size() == sc.hist_pct.size()) {
            const double xmin = (std::min)(-max_abs, sc.hist_centers_um.front());
            const double xmax = (std::max)(max_abs, sc.hist_centers_um.back());
            const double xsp = (std::max)(1e-6, xmax - xmin);
            double ymax = 1.0;
            for (double p : sc.hist_pct) if (std::isfinite(p)) ymax = (std::max)(ymax, p);
            ymax *= 1.12;

            Gdiplus::GraphicsState hcs = g.Save();
            g.SetClip(Gdiplus::Rect(px0, py0, pw, ph));
            const size_t nb = sc.hist_centers_um.size();
            const float bw = (std::max)(1.5f, static_cast<float>(pw) / static_cast<float>(nb) - 0.8f);
            Gdiplus::SolidBrush br_bar(Gdiplus::Color(255, 34, 186, 108));
            for (size_t i = 0; i < nb; ++i) {
                const double c = sc.hist_centers_um[i];
                const double p = (std::max)(0.0, sc.hist_pct[i]);
                const float bx = static_cast<float>(px0) + static_cast<float>((c - xmin) / xsp) * static_cast<float>(pw) - 0.5f * bw;
                const float bh = static_cast<float>((p / ymax) * static_cast<double>(ph));
                uint8_t rr = 0, gg = 0, bb = 0;
                detail::bipolar_dev_color(c, tol, max_abs, 1.0, rr, gg, bb);
                br_bar.SetColor(Gdiplus::Color(230, rr, gg, bb));
                g.FillRectangle(&br_bar, bx, static_cast<float>(py0 + ph) - bh, bw, bh);
            }
            auto draw_v = [&](double xv, Gdiplus::Color col, bool dashed) {
                if (xv < xmin || xv > xmax) return;
                const float vx = static_cast<float>(px0) + static_cast<float>((xv - xmin) / xsp) * static_cast<float>(pw);
                Gdiplus::Pen pv_l(col, dashed ? 1.3f : 1.0f);
                if (dashed) pv_l.SetDashStyle(Gdiplus::DashStyleDash);
                g.DrawLine(&pv_l, vx, static_cast<float>(py0), vx, static_cast<float>(py0 + ph));
            };
            draw_v(0.0, Gdiplus::Color(170, 90, 102, 118), true);
            draw_v(-tol, Gdiplus::Color(235, 18, 152, 82), true);
            draw_v(+tol, Gdiplus::Color(235, 18, 152, 82), true);
            g.Restore(hcs);
        }
        Gdiplus::Pen p_ax(Gdiplus::Color(255, 120, 134, 150), 1.0f);
        g.DrawLine(&p_ax, px0, py0 + ph, px0 + pw, py0 + ph);
        wchar_t ax_t[64]{};
        std::swprintf(ax_t, 64, L"-\x00B1Tol=%.1f \x00B5m", tol);
        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((rightW < 195) ? 5.0f : 6.0f), Gdiplus::FontStyleRegular);
        g.DrawString(ax_t, -1, &f_ax,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0), static_cast<Gdiplus::REAL>(py0 + ph + 1),
                                    static_cast<Gdiplus::REAL>(pw), 11.0f),
                     &sf_h, &br_sub);
        g.DrawRectangle(&p_card, rightX, topY, rightW, trH);
    }

    // 3. Bottom-right: GD&T & ICP Table
    {
        g.FillRectangle(&br_card, rightX, brY, rightW, brH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, rightX + 1, brY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 5.8f : 6.8f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_m;
        sf_m.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_m.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_m.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_m.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((rightW < 195) ? L"GD&T / ICP"
                                    : m11::i18n::Tr(L"GD&T 公差合格率与 6-DOF ICP", L"GD&T Tolerance Pass & 6-DOF ICP"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 5), static_cast<Gdiplus::REAL>(brY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(20, rightW - 10)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_m, &br_ink);

        wchar_t r0[96]{}, r1[96]{}, r2[96]{}, r3[96]{}, r4[96]{};
        if (rightW < 195) {
            std::swprintf(r0, 96, L"In-Tol:%.1f%% RMS:%.2f", sc.in_tol_pct, sc.rms_dev_um);
            std::swprintf(r1, 96, L"+Max:%.2f -Max:%.2f", sc.max_pos_dev_um, sc.max_neg_dev_um);
            std::swprintf(r2, 96, L"Tol:\x00B1%.1f Over/Und:%.0f/%.0f%%", sc.tol_um, sc.over_tol_pct, sc.under_tol_pct);
            std::swprintf(r3, 96, L"\x0394R:%.1f,%.1f \x0394T:%.0f,%.0f", sc.icp_rot_deg[0], sc.icp_rot_deg[2], sc.icp_trans_um[0], sc.icp_trans_um[2]);
        } else {
            std::swprintf(r0, 96, L"In-Tol: %.1f%% (Over %.1f%% / Under %.1f%%)", sc.in_tol_pct, sc.over_tol_pct, sc.under_tol_pct);
            std::swprintf(r1, 96, L"RMS Dev: %ls \x00B5m   Mean: %ls \x00B5m", fmt_num(sc.rms_dev_um).c_str(), fmt_num(sc.mean_dev_um).c_str());
            std::swprintf(r2, 96, L"+Max / -Max: +%ls / %ls \x00B5m", fmt_num(sc.max_pos_dev_um).c_str(), fmt_num(sc.max_neg_dev_um).c_str());
            std::swprintf(r3, 96, L"Tol Band: \x00B1%ls \x00B5m (%ls)", fmt_num(sc.tol_um).c_str(), sc.nominal_label.c_str());
            std::swprintf(r4, 96, L"ICP \x0394R:(%.2f,%.2f,%.2f)° \x0394T:(%.1f,%.1f,%.1f)\x00B5m",
                          sc.icp_rot_deg[0], sc.icp_rot_deg[1], sc.icp_rot_deg[2],
                          sc.icp_trans_um[0], sc.icp_trans_um[1], sc.icp_trans_um[2]);
        }
        const int nrows = (rightW < 195) ? 4 : 5;
        const wchar_t* rows[5] = { r0, r1, r2, r3, r4 };
        const int bodyY = brY + hdrH + 2;
        const int mH = (std::max)(16, brH - hdrH - 4);
        const Gdiplus::REAL mW = static_cast<Gdiplus::REAL>((std::max)(20, rightW - 10));
        const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(mH) / static_cast<Gdiplus::REAL>(nrows);
        Gdiplus::REAL pt = (rightW < 195) ? 5.8f : 7.0f;
        while (pt > 4.4f) {
            const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            Gdiplus::REAL mw = 0.0f;
            for (int r = 0; r < nrows; ++r) {
                Gdiplus::RectF b{};
                g.MeasureString(rows[r], -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b);
                mw = (std::max)(mw, b.Width);
            }
            if (mw <= mW - 2.0f) break;
            pt -= 0.25f;
        }
        const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
        for (int r = 0; r < nrows; ++r) {
            const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(bodyY) + static_cast<Gdiplus::REAL>(r) * rh;
            g.DrawString(rows[r], -1, &fd, Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 5), ry, mW, rh), &sf_m, &br_ink);
        }
        g.DrawRectangle(&p_card, rightX, brY, rightW, brH);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 23, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_sem_colorize(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    const auto& cfg = st.sem_color_cfg;
    const int K = (std::clamp)(cfg.num_phases, 2, 5);
    const wchar_t* title = (title_override && title_override[0])
        ? title_override
        : CanvasViewState::default_frame_title_for_kind(24, 0);
    wchar_t badge[64]{};
    std::swprintf(badge, 64, m11::i18n::Tr(L"%d 相 · %.1f kV", L"%d Phases · %.1f kV"), K, cfg.hv_kv);
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int topY = st.frame_title ? 44 : 10;
    const int botMargin = 8;
    const int bodyH = (std::max)(40, H - topY - botMargin);

    if (grid.empty() || grid.nx < 4 || grid.ny < 4) {
        const Gdiplus::Font& f_msg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 300) ? 7.2f : 8.5f), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_msg(Gdiplus::Color(255, 84, 98, 114));
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(m11::i18n::Tr(L"当前表面点数不足，无法执行 SEM 多相伪彩分割",
                                   L"Insufficient surface points for SEM multi-phase segmentation"),
                     -1, &f_msg,
                     Gdiplus::RectF(10.0f, static_cast<Gdiplus::REAL>(topY),
                                    static_cast<Gdiplus::REAL>((std::max)(20, W - 24)), static_cast<Gdiplus::REAL>(bodyH)),
                     &sf_c, &br_msg);
        const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
        const int badge_num = (badge_override > 0) ? badge_override : 1;
        draw_reserve_selection_chrome(g, W, H, 24, sel_cmp, badge_num, st.frame_border, false);
        return;
    }

    m11::sem::SemColorizeResult sem_res;
    if (grid.nx > 256 || grid.ny > 256) {
        const int dw = (std::min)(grid.nx, 256);
        const int dh = (std::min)(grid.ny, 256);
        std::vector<double> ds(static_cast<size_t>(dw) * static_cast<size_t>(dh), 0.0);
        for (int y = 0; y < dh; ++y) {
            const int sy = (dh > 1) ? (y * (grid.ny - 1) / (dh - 1)) : 0;
            for (int x = 0; x < dw; ++x) {
                const int sx = (dw > 1) ? (x * (grid.nx - 1) / (dw - 1)) : 0;
                ds[static_cast<size_t>(y) * dw + static_cast<size_t>(x)] =
                    grid.z_um[static_cast<size_t>(sy) * grid.nx + static_cast<size_t>(sx)];
            }
        }
        sem_res = m11::sem::ComputeSemColorization(nullptr, ds.data(), dw, dh, cfg);
    } else {
        sem_res = m11::sem::ComputeSemColorization(nullptr, grid.z_um.data(), grid.nx, grid.ny, cfg);
    }

    const int leftX = 8;
    const int leftW = (std::max)(72, (W * 65) / 100 - 10);
    const int rightX = leftX + leftW + 6;
    const int rightW = (std::max)(54, W - rightX - 16);

    Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 210, 224), 1.0f);
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 250, 252, 255));
    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 232, 241, 250));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 34, 46));
    Gdiplus::SolidBrush br_sub(Gdiplus::Color(255, 76, 94, 112));

    // 1. Left (~66%): Colorized micrograph + split curtain + dark SEM telemetry bottom bar
    {
        g.FillRectangle(&br_card, leftX, topY, leftW, bodyH);
        const int semBarH = (H < 210) ? 15 : 20;
        const int imgX = leftX + 2;
        const int imgY = topY + 2;
        const int imgW = (std::max)(16, leftW - 4);
        const int imgH = (std::max)(16, bodyH - semBarH - 4);

        if (sem_res.valid && sem_res.argb_pixels.size() == static_cast<size_t>(sem_res.nx) * static_cast<size_t>(sem_res.ny)) {
            Gdiplus::Bitmap bmp(sem_res.nx, sem_res.ny, PixelFormat32bppARGB);
            Gdiplus::BitmapData bd{};
            Gdiplus::Rect lr(0, 0, sem_res.nx, sem_res.ny);
            if (bmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                for (int y = 0; y < sem_res.ny; ++y) {
                    const uint32_t* src = sem_res.argb_pixels.data() + static_cast<size_t>(y) * sem_res.nx;
                    std::memcpy(static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride, src, static_cast<size_t>(sem_res.nx) * 4ULL);
                }
                bmp.UnlockBits(&bd);
            }
            g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
            g.DrawImage(&bmp, imgX, imgY, imgW, imgH);
        }

        if (cfg.split_curtain > 0.01 && cfg.split_curtain < 0.99) {
            const float cx_s = static_cast<float>(imgX) + static_cast<float>(cfg.split_curtain) * static_cast<float>(imgW);
            Gdiplus::Pen p_curt(Gdiplus::Color(240, 255, 255, 255), 1.5f);
            p_curt.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_curt, cx_s, static_cast<float>(imgY), cx_s, static_cast<float>(imgY + imgH));
            if (imgW >= 95) {
                const Gdiplus::Font& f_tg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((imgW < 180) ? 5.2f : 6.2f), Gdiplus::FontStyleBold);
                Gdiplus::SolidBrush br_tgbg(Gdiplus::Color(185, 16, 22, 30));
                Gdiplus::SolidBrush br_wh(Gdiplus::Color(255, 240, 246, 255));
                Gdiplus::StringFormat sf_c;
                sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                if (cx_s - static_cast<float>(imgX) >= 28.0f) {
                    g.FillRectangle(&br_tgbg, static_cast<Gdiplus::REAL>(imgX + 3), static_cast<Gdiplus::REAL>(imgY + 3), 24.0f, 11.0f);
                    g.DrawString(L"BSE", -1, &f_tg, Gdiplus::RectF(static_cast<Gdiplus::REAL>(imgX + 3), static_cast<Gdiplus::REAL>(imgY + 3), 24.0f, 11.0f), &sf_c, &br_wh);
                }
                if (static_cast<float>(imgX + imgW) - cx_s >= 34.0f) {
                    const Gdiplus::REAL px_t = (std::min)(static_cast<Gdiplus::REAL>(imgX + imgW - 34), cx_s + 3.0f);
                    g.FillRectangle(&br_tgbg, px_t, static_cast<Gdiplus::REAL>(imgY + 3), 31.0f, 11.0f);
                    g.DrawString(L"Phase", -1, &f_tg, Gdiplus::RectF(px_t, static_cast<Gdiplus::REAL>(imgY + 3), 31.0f, 11.0f), &sf_c, &br_wh);
                }
            }
        }

        // Authentic dark SEM bottom bar: kV | BSE/SE | Nice 1-2-5 Scale Bar µm
        const int barY = imgY + imgH;
        Gdiplus::SolidBrush br_sbg(Gdiplus::Color(255, 16, 20, 26));
        g.FillRectangle(&br_sbg, imgX, barY, imgW, semBarH);

        const double lenX = (std::max)(1e-3, static_cast<double>((std::max)(1, grid.nx - 1)) * (std::max)(grid.dx_um, 1e-6));
        static constexpr double kNiceBars[13] = {0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 20.0, 50.0, 100.0, 200.0, 500.0};
        const double target_um = 0.24 * lenX;
        double nice_um = kNiceBars[0];
        double best_diff = std::abs(target_um - nice_um);
        for (double cand : kNiceBars) {
            const double d = std::abs(target_um - cand);
            if (d < best_diff) {
                best_diff = d;
                nice_um = cand;
            }
        }
        const int sb_w = (std::clamp)(static_cast<int>(std::lround((nice_um / lenX) * static_cast<double>(imgW))),
                                      14, (std::max)(16, imgW / 2));
        wchar_t sc_lbl[40]{};
        if (nice_um >= 1.0) {
            std::swprintf(sc_lbl, 40, L"%.0f \x00B5m", nice_um);
        } else {
            std::swprintf(sc_lbl, 40, L"%.1f \x00B5m", nice_um);
        }

        Gdiplus::StringFormat sf_s;
        sf_s.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_s.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_s.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        Gdiplus::StringFormat sf_sr;
        sf_sr.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_sr.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_sr.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        Gdiplus::SolidBrush br_swh(Gdiplus::Color(255, 232, 240, 248));
        const Gdiplus::REAL bar_f_pt = (imgW < 180) ? 5.2f : 6.4f;
        const Gdiplus::Font& f_sem = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(bar_f_pt), Gdiplus::FontStyleBold);

        Gdiplus::RectF sc_box{};
        g.MeasureString(sc_lbl, -1, &f_sem, Gdiplus::PointF(0, 0), &sf_sr, &sc_box);
        const Gdiplus::REAL right_zone_w = (std::max)(static_cast<Gdiplus::REAL>(sb_w), sc_box.Width) + 10.0f;
        const Gdiplus::REAL info_w = (std::max)(12.0f, static_cast<Gdiplus::REAL>(imgW) - right_zone_w - 6.0f);

        wchar_t info_full[96]{}, info_mid[64]{}, info_min[48]{};
        std::swprintf(info_full, 96, L"%.1f kV | BSE/SE | WD %.1fmm", cfg.hv_kv, cfg.wd_mm);
        std::swprintf(info_mid, 64, L"%.1f kV | BSE", cfg.hv_kv);
        std::swprintf(info_min, 48, L"%.0fkV|BSE", cfg.hv_kv);

        auto measure_w = [&](const wchar_t* s) -> Gdiplus::REAL {
            Gdiplus::RectF b{};
            g.MeasureString(s, -1, &f_sem, Gdiplus::PointF(0, 0), &sf_s, &b);
            return b.Width;
        };
        const wchar_t* chosen_info = info_min;
        if (measure_w(info_full) <= info_w) chosen_info = info_full;
        else if (measure_w(info_mid) <= info_w) chosen_info = info_mid;

        g.DrawString(chosen_info, -1, &f_sem,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(imgX + 4), static_cast<Gdiplus::REAL>(barY), info_w, static_cast<Gdiplus::REAL>(semBarH)),
                     &sf_s, &br_swh);

        const Gdiplus::REAL sb_x1 = static_cast<Gdiplus::REAL>(imgX + imgW - 5);
        const Gdiplus::REAL sb_x0 = sb_x1 - static_cast<Gdiplus::REAL>(sb_w);
        const Gdiplus::REAL sb_y = static_cast<Gdiplus::REAL>(barY + semBarH - 4);
        Gdiplus::Pen p_sb(Gdiplus::Color(255, 240, 248, 255), 1.6f);
        g.DrawLine(&p_sb, sb_x0, sb_y, sb_x1, sb_y);
        g.DrawLine(&p_sb, sb_x0, sb_y - 3.0f, sb_x0, sb_y);
        g.DrawLine(&p_sb, sb_x1, sb_y - 3.0f, sb_x1, sb_y);
        g.DrawString(sc_lbl, -1, &f_sem,
                     Gdiplus::RectF(sb_x1 - right_zone_w + 4.0f, static_cast<Gdiplus::REAL>(barY),
                                    right_zone_w - 4.0f, static_cast<Gdiplus::REAL>(semBarH - 5)),
                     &sf_sr, &br_swh);
        g.DrawRectangle(&p_card, leftX, topY, leftW, bodyH);
    }

    // 2. Right (~34%): Phase Area-Fraction Legend & Swatch Card
    {
        g.FillRectangle(&br_card, rightX, topY, rightW, bodyH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, rightX + 1, topY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 5.6f : 6.8f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_m;
        sf_m.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_m.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_m.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_m.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((rightW < 135) ? m11::i18n::Tr(L"相面积图例", L"Phase Legend")
                                    : m11::i18n::Tr(L"多相区域面积与高度", L"Multi-Phase Area & Height"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), static_cast<Gdiplus::REAL>(topY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, rightW - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_m, &br_ink);

        const int bodyY = topY + hdrH + 3;
        const int availH = (std::max)(20, bodyH - hdrH - 6);
        const Gdiplus::REAL rowH = static_cast<Gdiplus::REAL>(availH) / static_cast<Gdiplus::REAL>(K);
        const bool two_line = (rowH >= 20.0f);
        const Gdiplus::REAL swSz = (rightW < 120) ? 7.0f : 10.0f;
        const Gdiplus::REAL txtX = static_cast<Gdiplus::REAL>(rightX + 6) + swSz + 4.0f;
        const Gdiplus::REAL txtW = (std::max)(16.0f, static_cast<Gdiplus::REAL>(rightX + rightW - 4) - txtX);

        std::vector<std::wstring> l1(static_cast<size_t>(K)), l2(static_cast<size_t>(K));
        for (int k = 0; k < K; ++k) {
            const wchar_t* nm = cfg.phase_names[k].empty() ? L"Phase" : cfg.phase_names[k].c_str();
            wchar_t b1[96]{}, b2[96]{};
            if (two_line && rightW >= 110) {
                std::swprintf(b1, 96, L"%ls", nm);
                std::swprintf(b2, 96, L"Area:%.1f%% Z:%.2f\x00B5m", sem_res.phase_area_pct[k], sem_res.phase_mean_z_um[k]);
            } else if (two_line) {
                std::swprintf(b1, 96, L"P%d %.1f%%", k + 1, sem_res.phase_area_pct[k]);
                std::swprintf(b2, 96, L"Z:%.2f\x00B5m", sem_res.phase_mean_z_um[k]);
            } else {
                std::swprintf(b1, 96, L"P%d %.1f%%", k + 1, sem_res.phase_area_pct[k]);
            }
            l1[static_cast<size_t>(k)] = b1;
            l2[static_cast<size_t>(k)] = b2;
        }
        Gdiplus::REAL pt = (rightW < 120) ? 5.6f : 6.8f;
        while (pt > 4.4f) {
            const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            Gdiplus::REAL mw = 0.0f;
            for (int k = 0; k < K; ++k) {
                Gdiplus::RectF b{};
                if (!two_line || rightW < 110) {
                    g.MeasureString(l1[static_cast<size_t>(k)].c_str(), -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b);
                    mw = (std::max)(mw, b.Width);
                }
                if (two_line) {
                    g.MeasureString(l2[static_cast<size_t>(k)].c_str(), -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b);
                    mw = (std::max)(mw, b.Width);
                }
            }
            if (mw <= txtW - 1.0f) break;
            pt -= 0.25f;
        }
        const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
        const Gdiplus::Font& fd_b = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleBold);
        Gdiplus::Pen p_sw(Gdiplus::Color(255, 36, 46, 58), 1.0f);
        Gdiplus::SolidBrush br_sw(Gdiplus::Color(255, 64, 178, 128));
        for (int k = 0; k < K; ++k) {
            const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(bodyY) + static_cast<Gdiplus::REAL>(k) * rowH;
            const COLORREF cr = cfg.phase_colors[k];
            br_sw.SetColor(Gdiplus::Color(255, GetRValue(cr), GetGValue(cr), GetBValue(cr)));
            const Gdiplus::REAL sy = ry + (rowH - swSz) * 0.5f;
            g.FillRectangle(&br_sw, static_cast<Gdiplus::REAL>(rightX + 5), sy, swSz, swSz);
            g.DrawRectangle(&p_sw, static_cast<Gdiplus::REAL>(rightX + 5), sy, swSz, swSz);
            if (two_line) {
                g.DrawString(l1[static_cast<size_t>(k)].c_str(), -1, &fd_b, Gdiplus::RectF(txtX, ry + 1.0f, txtW, rowH * 0.5f), &sf_m, &br_ink);
                g.DrawString(l2[static_cast<size_t>(k)].c_str(), -1, &fd, Gdiplus::RectF(txtX, ry + rowH * 0.48f, txtW, rowH * 0.5f), &sf_m, &br_sub);
            } else {
                g.DrawString(l1[static_cast<size_t>(k)].c_str(), -1, &fd, Gdiplus::RectF(txtX, ry, txtW, rowH), &sf_m, &br_ink);
            }
        }
        g.DrawRectangle(&p_card, rightX, topY, rightW, bodyH);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 24, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_afm_force_curve(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    m11::spip::ForceCurveResult fc_fallback;
    const m11::spip::ForceCurveResult* fcp = (res.afm_force_study.valid && res.afm_force_study.app_z_nm.size() >= 4)
        ? &res.afm_force_study : nullptr;
    if (!fcp) {
        m11::spip::ForceCurveData tmpData;
        m11::spip::BuildDefaultForceCurve(L"", st.afm_force_cfg, tmpData);
        fc_fallback = m11::spip::AnalyzeForceCurve(tmpData, st.afm_force_cfg);
        fcp = &fc_fallback;
    }
    const auto& fc = *fcp;

    const int mtype = (std::clamp)(fc.model_type, 0, 2);
    const wchar_t* model_lbl = (mtype == 0) ? L"Hertz" : ((mtype == 1) ? L"DMT" : L"Sneddon");
    const wchar_t* title = (title_override && title_override[0])
        ? title_override
        : CanvasViewState::default_frame_title_for_kind(25, 0);
    wchar_t badge[64]{};
    if (std::isfinite(fc.youngs_modulus_mpa) && fc.youngs_modulus_mpa > 0.0) {
        std::swprintf(badge, 64, L"%ls · E=%ls MPa", model_lbl, fmt_num(fc.youngs_modulus_mpa).c_str());
    } else {
        std::swprintf(badge, 64, L"%ls · F-Z", model_lbl);
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int topY = st.frame_title ? 44 : 10;
    const int botMargin = 8;
    const int bodyH = (std::max)(44, H - topY - botMargin);
    const int leftX = 8;
    const int leftW = (std::max)(86, (W * 58) / 100 - 10);
    const int rightX = leftX + leftW + 6;
    const int rightW = (std::max)(74, W - rightX - 16);
    const int trH = (bodyH * 46) / 100;
    const int brY = topY + trH + 5;
    const int brH = (std::max)(44, bodyH - trH - 5);

    Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 210, 224), 1.0f);
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 250, 252, 255));
    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 232, 241, 250));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 34, 46));
    Gdiplus::SolidBrush br_sub(Gdiplus::Color(255, 78, 94, 114));

    auto measure_fit_pt = [&](const std::vector<std::wstring>& lines, Gdiplus::REAL maxW,
                              Gdiplus::REAL startPt, Gdiplus::REAL minPt,
                              const wchar_t* face, const Gdiplus::StringFormat& sf) -> Gdiplus::REAL {
        Gdiplus::REAL pt = startPt;
        const m11::font_pool::FamilyId fam_id = (!face || !face[0] || face[0] == L'M' || face[0] == L'm')
            ? m11::font_pool::FamilyId::YaHei
            : ((face[0] == L'C' || face[0] == L'c') ? m11::font_pool::FamilyId::Consolas
            : ((face[0] == L'S' || face[0] == L's') ? m11::font_pool::FamilyId::SegoeUI : m11::font_pool::FamilyId::SansFallback));
        while (pt > minPt) {
            const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(fam_id, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            Gdiplus::REAL mw = 0.0f;
            for (const auto& ln : lines) {
                Gdiplus::RectF b{};
                g.MeasureString(ln.c_str(), -1, &fp, Gdiplus::PointF(0, 0), &sf, &b);
                mw = (std::max)(mw, b.Width);
            }
            if (mw <= maxW) break;
            pt -= 0.25f;
        }
        return pt;
    };

    // 1. Left (~58%): Approach (#1D4ED8) & Retract (#DC2626) F(Z) + hysteresis + z0 + -F_adh
    {
        g.FillRectangle(&br_card, leftX, topY, leftW, bodyH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, leftX + 1, topY + 1, leftW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 5.5f : 6.8f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((leftW < 180) ? m11::i18n::Tr(L"加卸载 F-Z 曲线", L"F-Z Approach/Retract")
                                   : m11::i18n::Tr(L"加卸载力-位移曲线 F (nN) vs Z (nm)", L"Approach & Retract F (nN) vs Z (nm)"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 5), static_cast<Gdiplus::REAL>(topY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(20, leftW - 10)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int padL = (leftW < 175) ? 24 : 34;
        const int padR = 7;
        const int padT = hdrH + 5;
        const int padB = (H < 210) ? 14 : 20;
        const int px0 = leftX + padL;
        const int py0 = topY + padT;
        const int pw = (std::max)(24, leftW - padL - padR);
        const int ph = (std::max)(24, bodyH - padT - padB);

        const size_t n_app = (std::min)(fc.app_z_nm.size(), fc.app_f_corr_nn.size());
        const size_t n_ret = (std::min)(fc.ret_z_nm.size(), fc.ret_f_corr_nn.size());
        double zlo = 1e30, zhi = -1e30, flo = 1e30, fhi = -1e30;
        auto scan_minmax = [&](const std::vector<double>& zv, const std::vector<double>& fv, size_t n) {
            for (size_t i = 0; i < n; ++i) {
                if (std::isfinite(zv[i]) && std::isfinite(fv[i])) {
                    zlo = (std::min)(zlo, zv[i]); zhi = (std::max)(zhi, zv[i]);
                    flo = (std::min)(flo, fv[i]); fhi = (std::max)(fhi, fv[i]);
                }
            }
        };
        scan_minmax(fc.app_z_nm, fc.app_f_corr_nn, n_app);
        scan_minmax(fc.ret_z_nm, fc.ret_f_corr_nn, n_ret);
        if (!std::isfinite(zlo) || zhi <= zlo) { zlo = 0.0; zhi = 100.0; }
        if (!std::isfinite(flo) || fhi <= flo) { flo = -10.0; fhi = 50.0; }
        const double zsp = (std::max)(1e-6, zhi - zlo);
        const double fpad = (fhi - flo) * 0.08;
        flo -= fpad;
        fhi += fpad;
        const double fsp = (std::max)(1e-6, fhi - flo);

        auto mx = [&](double z) -> float {
            return static_cast<float>(px0) + static_cast<float>((z - zlo) / zsp) * static_cast<float>(pw);
        };
        auto my = [&](double f) -> float {
            return static_cast<float>(py0 + ph) - static_cast<float>((f - flo) / fsp) * static_cast<float>(ph);
        };

        Gdiplus::SolidBrush br_plot(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&br_plot, px0, py0, pw, ph);
        Gdiplus::Pen p_grid(Gdiplus::Color(255, 232, 238, 245), 1.0f);
        for (int gi = 1; gi < 4; ++gi) {
            const float gy = static_cast<float>(py0) + static_cast<float>(gi * ph) / 4.0f;
            const float gx = static_cast<float>(px0) + static_cast<float>(gi * pw) / 4.0f;
            g.DrawLine(&p_grid, static_cast<float>(px0), gy, static_cast<float>(px0 + pw), gy);
            g.DrawLine(&p_grid, gx, static_cast<float>(py0), gx, static_cast<float>(py0 + ph));
        }

        Gdiplus::GraphicsState fcs = g.Save();
        g.SetClip(Gdiplus::Rect(px0, py0, pw, ph));

        if (flo < 0.0 && fhi > 0.0) {
            const float yz = my(0.0);
            Gdiplus::Pen p_zero(Gdiplus::Color(200, 148, 163, 184), 1.0f);
            p_zero.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_zero, static_cast<float>(px0), yz, static_cast<float>(px0 + pw), yz);
        }

        // Translucent hysteresis envelope across overlapping Z range
        if (n_app >= 2 && n_ret >= 2) {
            auto sorted_pairs = [](const std::vector<double>& zv, const std::vector<double>& fv, size_t n) {
                std::vector<std::pair<double, double>> pts;
                pts.reserve(n);
                for (size_t i = 0; i < n; ++i) {
                    if (std::isfinite(zv[i]) && std::isfinite(fv[i])) pts.push_back({zv[i], fv[i]});
                }
                std::sort(pts.begin(), pts.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
                return pts;
            };
            const auto sa = sorted_pairs(fc.app_z_nm, fc.app_f_corr_nn, n_app);
            const auto sr = sorted_pairs(fc.ret_z_nm, fc.ret_f_corr_nn, n_ret);
            if (sa.size() >= 2 && sr.size() >= 2) {
                const double ov_lo = (std::max)(sa.front().first, sr.front().first);
                const double ov_hi = (std::min)(sa.back().first, sr.back().first);
                if (ov_hi > ov_lo + 1e-9) {
                    auto sample_sorted = [](const std::vector<std::pair<double, double>>& pts, double z) -> double {
                        if (z <= pts.front().first) return pts.front().second;
                        if (z >= pts.back().first) return pts.back().second;
                        auto it = std::lower_bound(pts.begin(), pts.end(), z,
                                                   [](const auto& p, double val) { return p.first < val; });
                        if (it == pts.begin()) return it->second;
                        const auto& p1 = *it;
                        const auto& p0 = *(it - 1);
                        const double dz = p1.first - p0.first;
                        const double t = (dz > 1e-12) ? ((z - p0.first) / dz) : 0.0;
                        return p0.second + t * (p1.second - p0.second);
                    };
                    constexpr int kHystN = 36;
                    std::vector<Gdiplus::PointF> poly(static_cast<size_t>(kHystN) * 2ULL);
                    for (int i = 0; i < kHystN; ++i) {
                        const double z = ov_lo + (ov_hi - ov_lo) * static_cast<double>(i) / static_cast<double>(kHystN - 1);
                        const float x = mx(z);
                        poly[static_cast<size_t>(i)] = Gdiplus::PointF(x, my(sample_sorted(sa, z)));
                        poly[static_cast<size_t>(2 * kHystN - 1 - i)] = Gdiplus::PointF(x, my(sample_sorted(sr, z)));
                    }
                    Gdiplus::SolidBrush br_hyst(Gdiplus::Color(42, 219, 39, 119));
                    g.FillPolygon(&br_hyst, poly.data(), kHystN * 2);
                }
            }
        }

        auto draw_curve = [&](const std::vector<double>& zv, const std::vector<double>& fv, size_t n, Gdiplus::Color col) {
            if (n < 2) return;
            const size_t stride = (std::max)(static_cast<size_t>(1), n / 220ULL);
            std::vector<Gdiplus::PointF> pts;
            pts.reserve(n / stride + 2);
            for (size_t i = 0; i < n; i += stride) {
                if (std::isfinite(zv[i]) && std::isfinite(fv[i])) {
                    pts.push_back(Gdiplus::PointF(mx(zv[i]), my(fv[i])));
                }
            }
            if (n > 1 && ((n - 1) % stride) != 0 && std::isfinite(zv[n - 1]) && std::isfinite(fv[n - 1])) {
                pts.push_back(Gdiplus::PointF(mx(zv[n - 1]), my(fv[n - 1])));
            }
            if (pts.size() >= 2) {
                Gdiplus::Pen pen(col, (pw < 140) ? 1.3f : 1.65f);
                g.DrawLines(&pen, pts.data(), static_cast<INT>(pts.size()));
            }
        };
        draw_curve(fc.app_z_nm, fc.app_f_corr_nn, n_app, Gdiplus::Color(255, 29, 78, 216));
        draw_curve(fc.ret_z_nm, fc.ret_f_corr_nn, n_ret, Gdiplus::Color(255, 220, 38, 38));

        // Green dashed vertical contact point z0
        if (std::isfinite(fc.contact_z0_nm) && fc.contact_z0_nm >= zlo && fc.contact_z0_nm <= zhi) {
            const float xz0 = mx(fc.contact_z0_nm);
            Gdiplus::Pen p_z0(Gdiplus::Color(235, 22, 163, 74), 1.3f);
            p_z0.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_z0, xz0, static_cast<float>(py0), xz0, static_cast<float>(py0 + ph));
            const Gdiplus::Font& f_z0 = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((pw < 140) ? 5.0f : 6.0f), Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush br_z0(Gdiplus::Color(255, 21, 128, 61));
            const bool near_leg = (pw >= 88 && xz0 >= static_cast<float>(px0 + pw) - ((pw < 140) ? 62.0f : 82.0f) - 18.0f);
            const float lblx = (xz0 + 22.0f <= static_cast<float>(px0 + pw) && !near_leg) ? (xz0 + 2.0f) : (xz0 - 16.0f);
            const float lbly = near_leg ? static_cast<float>(py0 + 16) : static_cast<float>(py0 + 2);
            g.DrawString(L"z0", -1, &f_z0, Gdiplus::PointF(lblx, lbly), &br_z0);
        }

        // Pull-off adhesion (-F_adh) marker on Retract minimum
        if (n_ret >= 2) {
            size_t min_i = 0;
            double min_f = 1e30;
            for (size_t i = 0; i < n_ret; ++i) {
                if (std::isfinite(fc.ret_z_nm[i]) && std::isfinite(fc.ret_f_corr_nn[i]) && fc.ret_f_corr_nn[i] < min_f) {
                    min_f = fc.ret_f_corr_nn[i];
                    min_i = i;
                }
            }
            if (std::isfinite(min_f)) {
                const float axp = mx(fc.ret_z_nm[min_i]);
                const float ayp = my(min_f);
                const float r_mk = (pw < 140) ? 2.8f : 3.6f;
                Gdiplus::SolidBrush br_adh(Gdiplus::Color(255, 168, 85, 247));
                Gdiplus::Pen p_wh(Gdiplus::Color(255, 255, 255, 255), 1.0f);
                g.FillEllipse(&br_adh, axp - r_mk, ayp - r_mk, 2.0f * r_mk, 2.0f * r_mk);
                g.DrawEllipse(&p_wh, axp - r_mk, ayp - r_mk, 2.0f * r_mk, 2.0f * r_mk);
                if (pw >= 110) {
                    const Gdiplus::Font& f_ad = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((pw < 150) ? 4.8f : 5.8f), Gdiplus::FontStyleBold);
                    Gdiplus::SolidBrush br_ad_t(Gdiplus::Color(255, 126, 34, 206));
                    const float lx = (axp + 38.0f <= static_cast<float>(px0 + pw)) ? (axp + 4.0f) : (axp - 34.0f);
                    const float ly = (ayp - 12.0f >= static_cast<float>(py0)) ? (ayp - 11.0f) : (ayp + 3.0f);
                    g.DrawString(L"-F_adh", -1, &f_ad, Gdiplus::PointF(lx, ly), &br_ad_t);
                }
            }
        }

        // Top-right mini legend inside F-Z plot
        if (pw >= 88) {
            const float legW = (pw < 140) ? 56.0f : 76.0f;
            const float legX = static_cast<float>(px0 + pw) - legW - 3.0f;
            const float legY = static_cast<float>(py0 + 2);
            Gdiplus::SolidBrush br_legbg(Gdiplus::Color(215, 255, 255, 255));
            g.FillRectangle(&br_legbg, legX, legY, legW, 12.0f);
            Gdiplus::Pen p_app(Gdiplus::Color(255, 29, 78, 216), 1.6f);
            Gdiplus::Pen p_ret(Gdiplus::Color(255, 220, 38, 38), 1.6f);
            const Gdiplus::Font& f_lg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((pw < 140) ? 4.5f : 5.4f), Gdiplus::FontStyleRegular);
            g.DrawLine(&p_app, legX + 2.0f, legY + 6.0f, legX + 9.0f, legY + 6.0f);
            g.DrawString(m11::i18n::Tr(L"加载", L"App"), -1, &f_lg, Gdiplus::PointF(legX + 10.0f, legY + 1.0f), &br_ink);
            const float rx = legX + legW * 0.5f;
            g.DrawLine(&p_ret, rx + 2.0f, legY + 6.0f, rx + 9.0f, legY + 6.0f);
            g.DrawString(m11::i18n::Tr(L"卸载", L"Ret"), -1, &f_lg, Gdiplus::PointF(rx + 10.0f, legY + 1.0f), &br_ink);
        }
        g.Restore(fcs);

        Gdiplus::Pen p_ax(Gdiplus::Color(255, 110, 126, 144), 1.0f);
        g.DrawRectangle(&p_ax, px0, py0, pw, ph);

        // Axis ticks & labels
        const Gdiplus::Font& f_tk = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((pw < 140) ? 4.8f : 5.6f), Gdiplus::FontStyleRegular);
        Gdiplus::StringFormat sf_yr, sf_xl, sf_xc;
        sf_yr.SetAlignment(Gdiplus::StringAlignmentFar);
        sf_yr.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_yr.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        sf_xl.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_xl.SetLineAlignment(Gdiplus::StringAlignmentNear);
        sf_xl.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        sf_xc.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_xc.SetLineAlignment(Gdiplus::StringAlignmentNear);
        sf_xc.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);

        wchar_t yt_hi[24]{}, yt_lo[24]{}, xt_lo[24]{}, xt_hi[24]{};
        std::swprintf(yt_hi, 24, L"%.0f", fhi);
        std::swprintf(yt_lo, 24, L"%.0f", flo);
        std::swprintf(xt_lo, 24, L"%.0f", zlo);
        std::swprintf(xt_hi, 24, L"%.0f", zhi);
        g.DrawString(yt_hi, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 1), static_cast<Gdiplus::REAL>(py0 - 3), static_cast<Gdiplus::REAL>(padL - 3), 10.0f), &sf_yr, &br_sub);
        g.DrawString(yt_lo, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 1), static_cast<Gdiplus::REAL>(py0 + ph - 7), static_cast<Gdiplus::REAL>(padL - 3), 10.0f), &sf_yr, &br_sub);
        g.DrawString(L"nN", -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 1), static_cast<Gdiplus::REAL>(py0 + ph / 2 - 5), static_cast<Gdiplus::REAL>(padL - 3), 10.0f), &sf_yr, &br_sub);
        g.DrawString(xt_lo, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0), static_cast<Gdiplus::REAL>(py0 + ph + 1), 32.0f, 11.0f), &sf_xl, &br_sub);
        g.DrawString(L"Z (nm)", -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0), static_cast<Gdiplus::REAL>(py0 + ph + 1), static_cast<Gdiplus::REAL>(pw), 11.0f), &sf_xc, &br_sub);
        g.DrawString(xt_hi, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0 + pw - 34), static_cast<Gdiplus::REAL>(py0 + ph + 1), 34.0f, 11.0f), &sf_yr, &br_sub);
        g.DrawRectangle(&p_card, leftX, topY, leftW, bodyH);
    }

    // 2. Top-Right (~41%): Indentation F vs delta + Green Hertz/DMT/Sneddon fit + Pill
    {
        g.FillRectangle(&br_card, rightX, topY, rightW, trH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, rightX + 1, topY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 5.4f : 6.6f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((rightW < 150) ? m11::i18n::Tr(L"压入拟合 F(\x03B4)", L"Fit F(\x03B4)")
                                    : m11::i18n::Tr(L"压入曲线拟合 F (\x03B4) · 模型对比", L"Indentation Fit F (\x03B4) · Model"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), static_cast<Gdiplus::REAL>(topY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, rightW - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int px0 = rightX + ((rightW < 150) ? 5 : 8);
        const int py0 = topY + hdrH + 4;
        const int pw = (std::max)(16, rightW - ((rightW < 150) ? 10 : 16));
        const int ph = (std::max)(14, trH - hdrH - ((H < 210) ? 14 : 18));

        Gdiplus::SolidBrush br_plot(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&br_plot, px0, py0, pw, ph);

        const size_t ni = (std::min)(fc.indent_nm.size(), fc.indent_f_nn.size());
        if (ni >= 2) {
            double dlo = 1e30, dhi = -1e30, flo = 1e30, fhi = -1e30;
            for (size_t i = 0; i < ni; ++i) {
                const double dv = fc.indent_nm[i], fv = fc.indent_f_nn[i];
                if (std::isfinite(dv) && std::isfinite(fv)) {
                    dlo = (std::min)(dlo, dv); dhi = (std::max)(dhi, dv);
                    flo = (std::min)(flo, fv); fhi = (std::max)(fhi, fv);
                }
                if (i < fc.fit_f_nn.size() && std::isfinite(fc.fit_f_nn[i])) {
                    flo = (std::min)(flo, fc.fit_f_nn[i]);
                    fhi = (std::max)(fhi, fc.fit_f_nn[i]);
                }
            }
            if (!std::isfinite(dlo) || dhi <= dlo) { dlo = 0.0; dhi = 10.0; }
            if (!std::isfinite(flo) || fhi <= flo) { flo = 0.0; fhi = 10.0; }
            const double dsp = (std::max)(1e-6, dhi - dlo);
            const double fsp = (std::max)(1e-6, (fhi - flo) * 1.10);
            auto mdx = [&](double d) -> float {
                return static_cast<float>(px0) + static_cast<float>((d - dlo) / dsp) * static_cast<float>(pw);
            };
            auto mdf = [&](double f) -> float {
                return static_cast<float>(py0 + ph) - static_cast<float>((f - flo) / fsp) * static_cast<float>(ph);
            };

            Gdiplus::GraphicsState ics = g.Save();
            g.SetClip(Gdiplus::Rect(px0, py0, pw, ph));
            const size_t stride = (std::max)(static_cast<size_t>(1), ni / 120ULL);
            Gdiplus::SolidBrush br_pt(Gdiplus::Color(220, 37, 99, 235));
            std::vector<Gdiplus::PointF> fit_pts;
            fit_pts.reserve(ni / stride + 2);
            for (size_t i = 0; i < ni; i += stride) {
                const float xx = mdx(fc.indent_nm[i]);
                if (std::isfinite(fc.indent_f_nn[i])) {
                    const float yy = mdf(fc.indent_f_nn[i]);
                    g.FillEllipse(&br_pt, xx - 1.3f, yy - 1.3f, 2.6f, 2.6f);
                }
                if (i < fc.fit_f_nn.size() && std::isfinite(fc.fit_f_nn[i])) {
                    fit_pts.push_back(Gdiplus::PointF(xx, mdf(fc.fit_f_nn[i])));
                }
            }
            if (fit_pts.size() >= 2) {
                Gdiplus::Pen p_fit(Gdiplus::Color(255, 22, 184, 76), 1.8f);
                g.DrawLines(&p_fit, fit_pts.data(), static_cast<INT>(fit_pts.size()));
            }
            g.Restore(ics);
        }

        // Compact fit pill inside top of indentation plot
        wchar_t pill[96]{};
        if (rightW < 150) {
            std::swprintf(pill, 96, L"%ls E=%ls R\x00B2=%.2f", model_lbl, fmt_num(fc.youngs_modulus_mpa).c_str(), fc.r_squared);
        } else {
            std::swprintf(pill, 96, L"%ls \x00B7 E=%ls MPa \x00B7 R\x00B2=%.3f", model_lbl, fmt_num(fc.youngs_modulus_mpa).c_str(), fc.r_squared);
        }
        Gdiplus::StringFormat sf_pl;
        sf_pl.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_pl.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_pl.SetTrimming(Gdiplus::StringTrimmingNone);
        sf_pl.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        Gdiplus::REAL pill_pt = 6.0f;
        while (pill_pt > 3.6f) {
            const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(pill_pt), Gdiplus::FontStyleBold);
            Gdiplus::RectF b{};
            g.MeasureString(pill, -1, &fp, Gdiplus::PointF(0, 0), &sf_pl, &b);
            if (b.Width <= static_cast<Gdiplus::REAL>(pw - 8)) break;
            pill_pt -= 0.25f;
        }
        const Gdiplus::Font& f_pl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(pill_pt), Gdiplus::FontStyleBold);
        const Gdiplus::REAL pillH = (H < 210) ? 10.5f : 13.0f;
        Gdiplus::SolidBrush br_plbg(Gdiplus::Color(225, 236, 253, 245));
        Gdiplus::Pen p_plbd(Gdiplus::Color(220, 16, 185, 129), 1.0f);
        Gdiplus::SolidBrush br_pltx(Gdiplus::Color(255, 6, 95, 70));
        g.FillRectangle(&br_plbg, static_cast<Gdiplus::REAL>(px0 + 2), static_cast<Gdiplus::REAL>(py0 + 2), static_cast<Gdiplus::REAL>((std::max)(12, pw - 4)), pillH);
        g.DrawRectangle(&p_plbd, static_cast<Gdiplus::REAL>(px0 + 2), static_cast<Gdiplus::REAL>(py0 + 2), static_cast<Gdiplus::REAL>((std::max)(12, pw - 4)), pillH);
        g.DrawString(pill, -1, &f_pl, Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0 + 3), static_cast<Gdiplus::REAL>(py0 + 2), static_cast<Gdiplus::REAL>((std::max)(10, pw - 6)), pillH), &sf_pl, &br_pltx);

        Gdiplus::Pen p_ax(Gdiplus::Color(255, 110, 126, 144), 1.0f);
        g.DrawRectangle(&p_ax, px0, py0, pw, ph);
        const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((rightW < 150) ? 4.6f : 5.5f), Gdiplus::FontStyleRegular);
        g.DrawString(L"\x03B4 (nm)", -1, &f_ax, Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0), static_cast<Gdiplus::REAL>(py0 + ph), static_cast<Gdiplus::REAL>(pw), 11.0f), &sf_pl, &br_sub);
        g.DrawRectangle(&p_card, rightX, topY, rightW, trH);
    }

    // 3. Bottom-Right (~41%): 6-7 row Nano-Mechanics Summary Card
    {
        g.FillRectangle(&br_card, rightX, brY, rightW, brH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, rightX + 1, brY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 5.4f : 6.6f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_m;
        sf_m.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_m.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_m.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_m.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((rightW < 150) ? m11::i18n::Tr(L"纳米力学参数", L"Nanomechanics")
                                    : m11::i18n::Tr(L"纳米力学拟合结果汇总", L"Nanomechanical Fit Summary"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), static_cast<Gdiplus::REAL>(brY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, rightW - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_m, &br_ink);

        const bool en_fc = m11::i18n::IsEnglish();
        std::vector<std::wstring> rows;
        wchar_t b[96]{};
        if (rightW < 155) {
            std::swprintf(b, 96, en_fc ? L"Model: %ls" : L"模型: %ls", model_lbl); rows.push_back(b);
            std::swprintf(b, 96, L"E: %ls MPa", fmt_num(fc.youngs_modulus_mpa).c_str()); rows.push_back(b);
            std::swprintf(b, 96, L"F_adh: %ls nN", fmt_num(fc.adhesion_force_nn).c_str()); rows.push_back(b);
            std::swprintf(b, 96, L"S: %ls N/m", fmt_num(fc.stiffness_n_per_m).c_str()); rows.push_back(b);
            std::swprintf(b, 96, L"W: %ls aJ", fmt_num(fc.dissipation_aj).c_str()); rows.push_back(b);
            std::swprintf(b, 96, L"z0:%.0f \x03B4:%.1f", fc.contact_z0_nm, fc.max_indent_nm); rows.push_back(b);
            if (brH - hdrH >= 52) {
                std::swprintf(b, 96, L"R\x00B2: %.3f", fc.r_squared); rows.push_back(b);
            }
        } else {
            std::swprintf(b, 96, en_fc ? L"Model: %ls (%ls)" : L"模型: %ls (%ls)", model_lbl, fc.source_label.empty() ? L"Calibrated" : fc.source_label.c_str()); rows.push_back(b);
            std::swprintf(b, 96, en_fc ? L"Modulus E: %ls MPa" : L"模量 E: %ls MPa", fmt_num(fc.youngs_modulus_mpa).c_str()); rows.push_back(b);
            std::swprintf(b, 96, en_fc ? L"Adhesion F_adh: %ls nN" : L"粘附力 F_adh: %ls nN", fmt_num(fc.adhesion_force_nn).c_str()); rows.push_back(b);
            std::swprintf(b, 96, en_fc ? L"Stiffness S: %ls N/m" : L"接触刚度 S: %ls N/m", fmt_num(fc.stiffness_n_per_m).c_str()); rows.push_back(b);
            std::swprintf(b, 96, en_fc ? L"Dissipation W: %ls aJ" : L"耗散能 W: %ls aJ", fmt_num(fc.dissipation_aj).c_str()); rows.push_back(b);
            std::swprintf(b, 96, en_fc ? L"Contact z0 / \x03B4_max: %.1f / %.1f nm" : L"接触点 z0 / \x03B4_max: %.1f / %.1f nm", fc.contact_z0_nm, fc.max_indent_nm); rows.push_back(b);
            std::swprintf(b, 96, en_fc ? L"Goodness R\x00B2: %.4f" : L"拟合优度 R\x00B2: %.4f", fc.r_squared); rows.push_back(b);
        }

        const int bodyY = brY + hdrH + 2;
        const int availH = (std::max)(18, brH - hdrH - 4);
        const int nrows = static_cast<int>(rows.size());
        const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(availH) / static_cast<Gdiplus::REAL>((std::max)(1, nrows));
        const Gdiplus::REAL mW = static_cast<Gdiplus::REAL>((std::max)(18, rightW - 8));
        const Gdiplus::REAL pt = measure_fit_pt(rows, mW - 2.0f, (rightW < 155) ? 5.6f : 6.8f, 4.1f, L"Microsoft YaHei UI", sf_m);
        const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
        for (int r = 0; r < nrows; ++r) {
            const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(bodyY) + static_cast<Gdiplus::REAL>(r) * rh;
            g.DrawString(rows[static_cast<size_t>(r)].c_str(), -1, &fd,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), ry, mW, rh),
                         &sf_m, &br_ink);
        }
        g.DrawRectangle(&p_card, rightX, brY, rightW, brH);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 25, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_fiber_analysis(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    m11::spip::FiberAnalysisResult fb_fallback;
    const m11::spip::FiberAnalysisResult* fbp = res.fiber_study.valid ? &res.fiber_study : nullptr;
    if (!fbp && !grid.empty() && grid.nx >= 12 && grid.ny >= 12) {
        fb_fallback = m11::spip::AnalyzeFibers(grid.z_um.data(), grid.nx, grid.ny, grid.dx_um, grid.dy_um, st.fiber_cfg);
        fbp = &fb_fallback;
    }
    const bool has_fb = (fbp && fbp->valid);

    const wchar_t* title = (title_override && title_override[0])
        ? title_override
        : CanvasViewState::default_frame_title_for_kind(26, 0);
    wchar_t badge[64]{};
    if (has_fb) {
        std::swprintf(badge, 64, L"D=%.3f \x00B5m \x00B7 S=%.2f", fbp->mean_diam_um, fbp->order_param_S);
    } else {
        std::swprintf(badge, 64, L"%ls", m11::i18n::Tr(L"纤维统计", L"Fiber Stats"));
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int topY = st.frame_title ? 44 : 10;
    const int botMargin = 8;
    const int bodyH = (std::max)(44, H - topY - botMargin);
    const int leftX = 8;
    const int leftW = (std::max)(76, (W * 54) / 100 - 10);
    const int rightX = leftX + leftW + 6;
    const int rightW = (std::max)(76, W - rightX - 16);
    const int trH = (bodyH * 46) / 100;
    const int brY = topY + trH + 5;
    const int brH = (std::max)(44, bodyH - trH - 5);

    Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 210, 224), 1.0f);
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 250, 252, 255));
    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 232, 241, 250));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 34, 46));
    Gdiplus::SolidBrush br_sub(Gdiplus::Color(255, 76, 94, 112));

    auto diam_rgb = [](double t, uint8_t& r, uint8_t& gr, uint8_t& b) {
        t = (std::clamp)(t, 0.0, 1.0);
        if (t < 0.5) {
            const double u = t * 2.0;
            r = static_cast<uint8_t>(0.0 + u * 250.0);
            gr = static_cast<uint8_t>(212.0 + u * 8.0);
            b = static_cast<uint8_t>(238.0 * (1.0 - u) + 38.0 * u);
        } else {
            const double u = (t - 0.5) * 2.0;
            r = static_cast<uint8_t>(250.0 - u * 14.0);
            gr = static_cast<uint8_t>(220.0 * (1.0 - u) + 56.0 * u);
            b = static_cast<uint8_t>(38.0 + u * 10.0);
        }
    };

    // 1. Left (~54%): Dark-slate topography + diameter-colored skeleton + junctions + legend bar
    {
        g.FillRectangle(&br_card, leftX, topY, leftW, bodyH);
        const int legH = (H < 210) ? 14 : 18;
        const int imgX = leftX + 2;
        const int imgY = topY + 2;
        const int imgW = (std::max)(16, leftW - 4);
        const int imgH = (std::max)(16, bodyH - legH - 4);

        const int bg_nx = (has_fb && fbp->nx > 1 && fbp->bg_gray_norm.size() == static_cast<size_t>(fbp->nx) * static_cast<size_t>(fbp->ny))
            ? fbp->nx : (grid.empty() ? 0 : (std::min)(grid.nx, 160));
        const int bg_ny = (has_fb && fbp->ny > 1 && fbp->bg_gray_norm.size() == static_cast<size_t>(fbp->nx) * static_cast<size_t>(fbp->ny))
            ? fbp->ny : (grid.empty() ? 0 : (std::min)(grid.ny, 160));

        if (bg_nx >= 2 && bg_ny >= 2) {
            Gdiplus::Bitmap bmp(bg_nx, bg_ny, PixelFormat32bppARGB);
            Gdiplus::BitmapData bd{};
            Gdiplus::Rect lr(0, 0, bg_nx, bg_ny);
            double zlo = 0.0, zsp = 1.0;
            const bool use_fb_bg = (has_fb && fbp->nx == bg_nx && fbp->ny == bg_ny &&
                                    fbp->bg_gray_norm.size() == static_cast<size_t>(bg_nx) * static_cast<size_t>(bg_ny));
            if (!use_fb_bg && !grid.empty()) {
                double mn = 1e30, mx_v = -1e30;
                for (double v : grid.z_um) {
                    if (std::isfinite(v)) { mn = (std::min)(mn, v); mx_v = (std::max)(mx_v, v); }
                }
                if (std::isfinite(mn) && mx_v > mn) { zlo = mn; zsp = mx_v - mn; }
            }
            if (bmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                for (int y = 0; y < bg_ny; ++y) {
                    uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                    for (int x = 0; x < bg_nx; ++x) {
                        double norm = 0.25;
                        if (use_fb_bg) {
                            norm = static_cast<double>(fbp->bg_gray_norm[static_cast<size_t>(y) * bg_nx + static_cast<size_t>(x)]);
                        } else if (!grid.empty()) {
                            const int sy = (y * (grid.ny - 1)) / (bg_ny - 1);
                            const int sx = (x * (grid.nx - 1)) / (bg_nx - 1);
                            const double v = grid.z_um[static_cast<size_t>(sy) * grid.nx + static_cast<size_t>(sx)];
                            norm = std::isfinite(v) ? (v - zlo) / zsp : 0.0;
                        }
                        norm = (std::clamp)(norm, 0.0, 1.0);
                        row[x * 4 + 0] = static_cast<uint8_t>(32.0 + norm * 124.0);
                        row[x * 4 + 1] = static_cast<uint8_t>(24.0 + norm * 116.0);
                        row[x * 4 + 2] = static_cast<uint8_t>(18.0 + norm * 108.0);
                        row[x * 4 + 3] = 255;
                    }
                }
                bmp.UnlockBits(&bd);
            }
            g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
            g.DrawImage(&bmp, imgX, imgY, imgW, imgH);
        } else {
            Gdiplus::SolidBrush br_slate(Gdiplus::Color(255, 28, 36, 48));
            g.FillRectangle(&br_slate, imgX, imgY, imgW, imgH);
        }

        if (has_fb && fbp->nx > 0 && fbp->ny > 0) {
            Gdiplus::GraphicsState scs = g.Save();
            g.SetClip(Gdiplus::Rect(imgX, imgY, imgW, imgH));
            const double dmin = fbp->min_diam_um;
            const double dsp = (std::max)(1e-6, fbp->max_diam_um - dmin);
            const float r_sk = (imgW < 150) ? 1.25f : 1.75f;
            Gdiplus::SolidBrush br_sk(Gdiplus::Color(255, 0, 212, 238));
            const size_t nsk = fbp->skeleton_pts.size();
            const size_t step_sk = (std::max)(static_cast<size_t>(1), nsk / 2500ULL);
            for (size_t i = 0; i < nsk; i += step_sk) {
                const auto& pt = fbp->skeleton_pts[i];
                const double t = (pt.diam_um - dmin) / dsp;
                uint8_t cr = 0, cg = 0, cb = 0;
                diam_rgb(t, cr, cg, cb);
                br_sk.SetColor(Gdiplus::Color(235, cr, cg, cb));
                const float px = static_cast<float>(imgX) + (static_cast<float>(pt.x) + 0.5f) / static_cast<float>(fbp->nx) * static_cast<float>(imgW);
                const float py = static_cast<float>(imgY) + (static_cast<float>(pt.y) + 0.5f) / static_cast<float>(fbp->ny) * static_cast<float>(imgH);
                g.FillEllipse(&br_sk, px - r_sk, py - r_sk, 2.0f * r_sk, 2.0f * r_sk);
            }
            const float r_jn = r_sk + 0.7f;
            Gdiplus::SolidBrush br_jn(Gdiplus::Color(245, 224, 255, 255));
            Gdiplus::Pen p_jn(Gdiplus::Color(230, 14, 116, 144), 0.9f);
            const size_t njn = fbp->junction_pts.size();
            const size_t step_jn = (std::max)(static_cast<size_t>(1), njn / 300ULL);
            for (size_t i = 0; i < njn; i += step_jn) {
                const auto& jp = fbp->junction_pts[i];
                const float px = static_cast<float>(imgX) + (static_cast<float>(jp.first) + 0.5f) / static_cast<float>(fbp->nx) * static_cast<float>(imgW);
                const float py = static_cast<float>(imgY) + (static_cast<float>(jp.second) + 0.5f) / static_cast<float>(fbp->ny) * static_cast<float>(imgH);
                g.FillEllipse(&br_jn, px - r_jn, py - r_jn, 2.0f * r_jn, 2.0f * r_jn);
                g.DrawEllipse(&p_jn, px - r_jn, py - r_jn, 2.0f * r_jn, 2.0f * r_jn);
            }
            g.Restore(scs);
        } else {
            const Gdiplus::Font& f_empty = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((imgW < 150) ? 5.6f : 7.2f), Gdiplus::FontStyleRegular);
            Gdiplus::SolidBrush br_em(Gdiplus::Color(235, 226, 232, 240));
            Gdiplus::StringFormat sf_c;
            sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            g.DrawString(m11::i18n::Tr(L"未检测到纤维骨架特征", L"No fiber skeleton features detected"), -1, &f_empty,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(imgX + 4), static_cast<Gdiplus::REAL>(imgY),
                                        static_cast<Gdiplus::REAL>((std::max)(12, imgW - 8)), static_cast<Gdiplus::REAL>(imgH)),
                         &sf_c, &br_em);
        }

        // Compact diameter color legend bar at bottom of left panel
        const int legY = imgY + imgH;
        Gdiplus::SolidBrush br_lbg(Gdiplus::Color(255, 22, 28, 38));
        g.FillRectangle(&br_lbg, imgX, legY, imgW, legH);
        const int barX = imgX + 5;
        const int barW = (std::clamp)(imgW * 42 / 100, 24, 120);
        const int barY = legY + (legH - 6) / 2;
        Gdiplus::Pen p_grad(Gdiplus::Color(255, 0, 212, 238), 1.0f);
        for (int px = 0; px < barW; ++px) {
            uint8_t cr = 0, cg = 0, cb = 0;
            diam_rgb(static_cast<double>(px) / static_cast<double>((std::max)(1, barW - 1)), cr, cg, cb);
            p_grad.SetColor(Gdiplus::Color(255, cr, cg, cb));
            g.DrawLine(&p_grad, barX + px, barY, barX + px, barY + 5);
        }
        Gdiplus::Pen p_bdr(Gdiplus::Color(255, 148, 163, 184), 0.9f);
        g.DrawRectangle(&p_bdr, barX, barY, barW, 5);
        wchar_t leg_txt[64]{};
        if (has_fb) {
            std::swprintf(leg_txt, 64, L"%.2f~%.2f \x00B5m", fbp->min_diam_um, fbp->max_diam_um);
        } else {
            std::swprintf(leg_txt, 64, m11::i18n::Tr(L"直径 LUT (\x00B5m)", L"Diam LUT (\x00B5m)"));
        }
        Gdiplus::StringFormat sf_l;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_l.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        const Gdiplus::REAL ltxtX = static_cast<Gdiplus::REAL>(barX + barW + 5);
        const Gdiplus::REAL ltxtW = (std::max)(14.0f, static_cast<Gdiplus::REAL>(imgX + imgW - 3) - ltxtX);
        Gdiplus::REAL lpt = (imgW < 170) ? 5.0f : 6.0f;
        while (lpt > 4.2f) {
            const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(lpt), Gdiplus::FontStyleRegular);
            Gdiplus::RectF b{};
            g.MeasureString(leg_txt, -1, &fp, Gdiplus::PointF(0, 0), &sf_l, &b);
            if (b.Width <= ltxtW) break;
            lpt -= 0.25f;
        }
        const Gdiplus::Font& f_leg = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(lpt), Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_lwh(Gdiplus::Color(255, 226, 232, 240));
        g.DrawString(leg_txt, -1, &f_leg,
                     Gdiplus::RectF(ltxtX, static_cast<Gdiplus::REAL>(legY), ltxtW, static_cast<Gdiplus::REAL>(legH)),
                     &sf_l, &br_lwh);
        g.DrawRectangle(&p_card, leftX, topY, leftW, bodyH);
    }

    // 2. Top-Right (~45%): Fiber Diameter Histogram + Red Gaussian Bell Curve + Mean ± SD
    {
        g.FillRectangle(&br_card, rightX, topY, rightW, trH);
        const int hdrH = (H < 210) ? 13 : 16;
        g.FillRectangle(&br_hdr, rightX + 1, topY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 5.4f : 6.6f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((rightW < 160) ? m11::i18n::Tr(L"纤维直径分布", L"Diameter Dist.")
                                    : m11::i18n::Tr(L"纤维直径分布与高斯拟合", L"Fiber Diameter & Gaussian Fit"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), static_cast<Gdiplus::REAL>(topY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, rightW - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int px0 = rightX + 6;
        const int py0 = topY + hdrH + 4;
        const int pw = (std::max)(18, rightW - 12);
        const int ph = (std::max)(14, trH - hdrH - 16);

        if (has_fb && !fbp->hist_centers_um.empty() && fbp->hist_centers_um.size() == fbp->hist_counts.size()) {
            const size_t nb = fbp->hist_centers_um.size();
            double ymax = 1.0;
            for (size_t i = 0; i < nb; ++i) {
                if (std::isfinite(fbp->hist_counts[i])) ymax = (std::max)(ymax, fbp->hist_counts[i]);
                if (i < fbp->hist_fit.size() && std::isfinite(fbp->hist_fit[i])) ymax = (std::max)(ymax, fbp->hist_fit[i]);
            }
            ymax *= 1.18;

            Gdiplus::GraphicsState hcs = g.Save();
            g.SetClip(Gdiplus::Rect(px0, py0, pw, ph));
            const float step_w = static_cast<float>(pw) / static_cast<float>(nb);
            const float bw = (std::max)(1.5f, step_w - 1.0f);
            Gdiplus::SolidBrush br_bar(Gdiplus::Color(215, 56, 152, 218));
            std::vector<Gdiplus::PointF> bell;
            bell.reserve(nb);
            for (size_t i = 0; i < nb; ++i) {
                const float cx = static_cast<float>(px0) + (static_cast<float>(i) + 0.5f) * step_w;
                const double cnt = std::isfinite(fbp->hist_counts[i]) ? (std::max)(0.0, fbp->hist_counts[i]) : 0.0;
                const float bh = static_cast<float>((cnt / ymax) * static_cast<double>(ph));
                g.FillRectangle(&br_bar, cx - 0.5f * bw, static_cast<float>(py0 + ph) - bh, bw, bh);
                if (i < fbp->hist_fit.size() && std::isfinite(fbp->hist_fit[i])) {
                    const float fh = static_cast<float>(((std::max)(0.0, fbp->hist_fit[i]) / ymax) * static_cast<double>(ph));
                    bell.push_back(Gdiplus::PointF(cx, static_cast<float>(py0 + ph) - fh));
                }
            }
            if (bell.size() >= 2) {
                Gdiplus::Pen p_bell(Gdiplus::Color(245, 220, 38, 38), 1.6f);
                g.DrawLines(&p_bell, bell.data(), static_cast<INT>(bell.size()));
            }
            g.Restore(hcs);

            wchar_t ms_txt[64]{};
            if (rightW < 155) {
                std::swprintf(ms_txt, 64, L"\x00B5=%.2f\x00B1%.2f", fbp->mean_diam_um, fbp->std_diam_um);
            } else {
                std::swprintf(ms_txt, 64, L"Mean\x00B1SD: %.3f\x00B1%.3f \x00B5m", fbp->mean_diam_um, fbp->std_diam_um);
            }
            Gdiplus::StringFormat sf_mr;
            sf_mr.SetAlignment(Gdiplus::StringAlignmentFar);
            sf_mr.SetLineAlignment(Gdiplus::StringAlignmentNear);
            sf_mr.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::REAL mpt = (rightW < 155) ? 5.0f : 6.0f;
            while (mpt > 4.2f) {
                const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(mpt), Gdiplus::FontStyleBold);
                Gdiplus::RectF b{};
                g.MeasureString(ms_txt, -1, &fp, Gdiplus::PointF(0, 0), &sf_mr, &b);
                if (b.Width <= static_cast<Gdiplus::REAL>(pw - 4)) break;
                mpt -= 0.25f;
            }
            const Gdiplus::Font& f_ms = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(mpt), Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush br_ms(Gdiplus::Color(255, 185, 28, 28));
            g.DrawString(ms_txt, -1, &f_ms,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0 + 2), static_cast<Gdiplus::REAL>(py0 + 1),
                                        static_cast<Gdiplus::REAL>((std::max)(10, pw - 4)), 12.0f),
                         &sf_mr, &br_ms);
        }

        Gdiplus::Pen p_ax(Gdiplus::Color(255, 120, 134, 150), 1.0f);
        g.DrawLine(&p_ax, px0, py0 + ph, px0 + pw, py0 + ph);
        if (has_fb) {
            wchar_t xr_txt[48]{};
            std::swprintf(xr_txt, 48, L"%.2f .. %.2f \x00B5m", fbp->min_diam_um, fbp->max_diam_um);
            const Gdiplus::Font& f_ax = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((rightW < 155) ? 4.6f : 5.5f), Gdiplus::FontStyleRegular);
            g.DrawString(xr_txt, -1, &f_ax,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0), static_cast<Gdiplus::REAL>(py0 + ph),
                                        static_cast<Gdiplus::REAL>(pw), 11.0f),
                         &sf_h, &br_sub);
        }
        g.DrawRectangle(&p_card, rightX, topY, rightW, trH);
    }

    // 3. Bottom-Right (~45%): Split between 180-deg Polar Orientation Rose (left) + Fiber Stats Mini-Table (right)
    {
        const int roseW = (std::max)(40, (rightW * 46) / 100);
        const int statX = rightX + roseW + 4;
        const int statW = (std::max)(36, rightX + rightW - statX);
        const int hdrH = (H < 210) ? 12 : 15;

        // 3A. Polar Rose Chart
        {
            g.FillRectangle(&br_card, rightX, brY, roseW, brH);
            g.FillRectangle(&br_hdr, rightX + 1, brY + 1, roseW - 2, hdrH);
            const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((roseW < 95) ? 5.0f : 6.2f), Gdiplus::FontStyleBold);
            Gdiplus::StringFormat sf_h;
            sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            g.DrawString((roseW < 95) ? m11::i18n::Tr(L"取向玫瑰", L"Orient. Rose")
                                      : m11::i18n::Tr(L"180° 取向玫瑰图", L"180° Orientation Rose"),
                         -1, &f_h,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 3), static_cast<Gdiplus::REAL>(brY + 1),
                                        static_cast<Gdiplus::REAL>((std::max)(12, roseW - 6)), static_cast<Gdiplus::REAL>(hdrH)),
                         &sf_h, &br_ink);

            const float cx = static_cast<float>(rightX) + 0.5f * static_cast<float>(roseW);
            const float cy = static_cast<float>(brY + hdrH) + 0.5f * static_cast<float>(brH - hdrH);
            const float R = (std::max)(8.0f, 0.42f * static_cast<float>((std::min)(roseW - 6, brH - hdrH - 6)));
            Gdiplus::Pen p_ring(Gdiplus::Color(255, 200, 212, 224), 1.0f);
            g.DrawEllipse(&p_ring, cx - R, cy - R, 2.0f * R, 2.0f * R);
            g.DrawEllipse(&p_ring, cx - 0.5f * R, cy - 0.5f * R, R, R);
            g.DrawLine(&p_ring, cx - R, cy, cx + R, cy);
            g.DrawLine(&p_ring, cx, cy - R, cx, cy + R);

            if (has_fb) {
                double max_sec = 1.0;
                for (double s : fbp->rose_sectors_18) max_sec = (std::max)(max_sec, s);
                Gdiplus::SolidBrush br_petal(Gdiplus::Color(175, 13, 148, 136));
                Gdiplus::Pen p_petal(Gdiplus::Color(235, 15, 118, 110), 0.9f);
                for (int sec = 0; sec < 18; ++sec) {
                    const double val = fbp->rose_sectors_18[static_cast<size_t>(sec)];
                    if (val <= 0.0) continue;
                    const float rr = (std::max)(2.0f, R * static_cast<float>(val / max_sec));
                    const float a0_deg = -static_cast<float>(sec * 10 + 10);
                    g.FillPie(&br_petal, cx - rr, cy - rr, 2.0f * rr, 2.0f * rr, a0_deg, 10.0f);
                    g.DrawPie(&p_petal, cx - rr, cy - rr, 2.0f * rr, 2.0f * rr, a0_deg, 10.0f);
                    g.FillPie(&br_petal, cx - rr, cy - rr, 2.0f * rr, 2.0f * rr, a0_deg + 180.0f, 10.0f);
                    g.DrawPie(&p_petal, cx - rr, cy - rr, 2.0f * rr, 2.0f * rr, a0_deg + 180.0f, 10.0f);
                }
                const double dom_rad = fbp->dominant_angle_deg * (3.14159265358979323846 / 180.0);
                const float dx = R * 0.96f * static_cast<float>(std::cos(dom_rad));
                const float dy = -R * 0.96f * static_cast<float>(std::sin(dom_rad));
                Gdiplus::Pen p_dom(Gdiplus::Color(245, 217, 119, 6), 1.9f);
                g.DrawLine(&p_dom, cx - dx, cy - dy, cx + dx, cy + dy);
            }
            g.DrawRectangle(&p_card, rightX, brY, roseW, brH);
        }

        // 3B. Fiber Statistics Mini-Table
        {
            g.FillRectangle(&br_card, statX, brY, statW, brH);
            g.FillRectangle(&br_hdr, statX + 1, brY + 1, statW - 2, hdrH);
            const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((statW < 95) ? 5.0f : 6.2f), Gdiplus::FontStyleBold);
            Gdiplus::StringFormat sf_m;
            sf_m.SetAlignment(Gdiplus::StringAlignmentNear);
            sf_m.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_m.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf_m.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            g.DrawString((statW < 95) ? m11::i18n::Tr(L"纤维统计", L"Fiber Stats")
                                      : m11::i18n::Tr(L"纤维形态统计", L"Fiber Morphology Stats"),
                         -1, &f_h,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(statX + 3), static_cast<Gdiplus::REAL>(brY + 1),
                                        static_cast<Gdiplus::REAL>((std::max)(12, statW - 6)), static_cast<Gdiplus::REAL>(hdrH)),
                         &sf_m, &br_ink);

            const bool en_fb = m11::i18n::IsEnglish();
            std::vector<std::wstring> rows;
            wchar_t rbuf[64]{};
            if (has_fb) {
                if (statW < 105) {
                    std::swprintf(rbuf, 64, en_fb ? L"Diam:%.2f\x00B5m" : L"直径:%.2f\x00B5m", fbp->mean_diam_um); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, L"\x03B8\x2080:%.1f°", fbp->dominant_angle_deg); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Order S:%.2f" : L"序S:%.2f", fbp->order_param_S); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Len:%.1f\x00B5m" : L"长度:%.1f\x00B5m", fbp->total_length_um); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Junc:%d" : L"交叉:%d", fbp->junction_count); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Poros:%.1f%%" : L"孔隙:%.1f%%", fbp->porosity_pct); rows.push_back(rbuf);
                } else {
                    std::swprintf(rbuf, 64, en_fb ? L"Mean Diam: %.3f \x00B5m" : L"平均直径: %.3f \x00B5m", fbp->mean_diam_um); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Dom. Angle \x03B8\x2080: %.1f°" : L"主导角 \x03B8\x2080: %.1f°", fbp->dominant_angle_deg); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Order Param S: %.3f" : L"取向序 S: %.3f", fbp->order_param_S); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Total Len: %.2f \x00B5m" : L"总长度: %.2f \x00B5m", fbp->total_length_um); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Junctions: %d" : L"交叉点数: %d", fbp->junction_count); rows.push_back(rbuf);
                    std::swprintf(rbuf, 64, en_fb ? L"Porosity: %.1f%%" : L"孔隙率: %.1f%%", fbp->porosity_pct); rows.push_back(rbuf);
                }
            } else {
                rows.push_back(m11::i18n::Tr(L"无有效纤维特征", L"No valid fiber features"));
            }

            const int bodyY = brY + hdrH + 2;
            const int availH = (std::max)(16, brH - hdrH - 4);
            const int nrows = static_cast<int>(rows.size());
            const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(availH) / static_cast<Gdiplus::REAL>((std::max)(1, nrows));
            const Gdiplus::REAL mW = static_cast<Gdiplus::REAL>((std::max)(14, statW - 6));
            Gdiplus::REAL pt = (statW < 105) ? 5.2f : 6.4f;
            while (pt > 4.0f) {
                const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
                Gdiplus::REAL mw = 0.0f;
                for (const auto& s : rows) {
                    Gdiplus::RectF b{};
                    g.MeasureString(s.c_str(), -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b);
                    mw = (std::max)(mw, b.Width);
                }
                if (mw <= mW - 1.0f) break;
                pt -= 0.25f;
            }
            const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            for (int r = 0; r < nrows; ++r) {
                const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(bodyY) + static_cast<Gdiplus::REAL>(r) * rh;
                g.DrawString(rows[static_cast<size_t>(r)].c_str(), -1, &fd,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(statX + 3), ry, mW, rh),
                             &sf_m, &br_ink);
            }
            g.DrawRectangle(&p_card, statX, brY, statW, brH);
        }
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 26, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_thickness_analysis(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr
) {
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    m11::stage22::ThicknessStudy ts_fallback;
    const m11::stage22::ThicknessStudy* tsp = res.thickness_study.valid ? &res.thickness_study : nullptr;
    if (!tsp && !grid.empty() && grid.nx >= 4) {
        ts_fallback = m11::stage22::ComputeThicknessStudy(
            grid.z_um.data(), grid.nx, grid.ny, grid.dx_um, grid.dy_um,
            grid.studiable_type, grid.filepath, st.thickness_cfg);
        tsp = &ts_fallback;
    }
    const bool has_ts = (tsp && tsp->valid && tsp->x_um.size() >= 4 &&
                         tsp->z_upper_um.size() == tsp->x_um.size() &&
                         tsp->z_lower_um.size() == tsp->x_um.size() &&
                         tsp->thickness_um.size() == tsp->x_um.size());

    const wchar_t* title = (title_override && title_override[0])
        ? title_override
        : CanvasViewState::default_frame_title_for_kind(27, 0);
    wchar_t badge[64]{};
    if (has_ts) {
        std::swprintf(badge, 64, L"Mean=%ls \x00B5m \x00B7 U=%.1f%%", fmt_num(tsp->mean_t_um).c_str(), tsp->uniformity_pct);
    } else {
        std::swprintf(badge, 64, L"%ls", m11::i18n::Tr(L"双轮廓厚度", L"Dual Thickness"));
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int topY = st.frame_title ? 44 : 10;
    const int botMargin = 8;
    const int bodyH = (std::max)(56, H - topY - botMargin);
    const int leftX = 8;
    const int fullW = (std::max)(110, W - 24);
    const int topH = (bodyH * 52) / 100;
    const int botY = topY + topH + 5;
    const int botH = (std::max)(44, bodyH - topH - 5);
    const int blW = (std::max)(64, (fullW * 56) / 100 - 3);
    const int brX = leftX + blW + 6;
    const int brW = (std::max)(60, fullW - blW - 6);

    Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 210, 224), 1.0f);
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 250, 252, 255));
    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 232, 241, 250));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 34, 46));
    Gdiplus::SolidBrush br_sub(Gdiplus::Color(255, 76, 94, 112));

    auto draw_v_caliper = [&](float cx, float y_top, float y_bot, Gdiplus::Color col, const wchar_t* tag,
                              int px0, int pw, int py0, int ph) {
        if (y_top > y_bot) std::swap(y_top, y_bot);
        const float ah = (std::min)(4.5f, (std::max)(2.0f, 0.25f * (y_bot - y_top)));
        Gdiplus::Pen pc(col, 1.5f);
        g.DrawLine(&pc, cx, y_top, cx, y_bot);
        g.DrawLine(&pc, cx - 2.8f, y_top + ah, cx, y_top);
        g.DrawLine(&pc, cx + 2.8f, y_top + ah, cx, y_top);
        g.DrawLine(&pc, cx - 2.8f, y_bot - ah, cx, y_bot);
        g.DrawLine(&pc, cx + 2.8f, y_bot - ah, cx, y_bot);
        if (pw >= 100) {
            const Gdiplus::Font& ft = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((pw < 180) ? 4.8f : 5.8f), Gdiplus::FontStyleBold);
            Gdiplus::SolidBrush bt(col);
            const float lx = (cx + 28.0f <= static_cast<float>(px0 + pw)) ? (cx + 3.0f) : (cx - 26.0f);
            const float ly = (std::clamp)(0.5f * (y_top + y_bot) - 5.0f, static_cast<float>(py0 + 1), static_cast<float>(py0 + ph - 11));
            g.DrawString(tag, -1, &ft, Gdiplus::PointF(lx, ly), &bt);
        }
    };

    // 1. Top (~52%): Dual-profile envelope Z_upper(x) & Z_lower(x) + material fill + Min/Max calipers
    {
        g.FillRectangle(&br_card, leftX, topY, fullW, topH);
        const int hdrH = (H < 210) ? 12 : 15;
        g.FillRectangle(&br_hdr, leftX + 1, topY + 1, fullW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((W < 320) ? 5.4f : 6.6f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((fullW < 230) ? m11::i18n::Tr(L"双轮廓与 Min/Max 卡尺", L"Dual Profiles & Calipers")
                                   : m11::i18n::Tr(L"上下双轮廓包络 (Z_upper / Z_lower) 与极值定位", L"Dual Envelope (Z_upper / Z_lower) & Min/Max Calipers"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 5), static_cast<Gdiplus::REAL>(topY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(20, fullW - 10)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int padL = (fullW < 230) ? 24 : 34;
        const int px0 = leftX + padL;
        const int py0 = topY + hdrH + 4;
        const int pw = (std::max)(24, fullW - padL - 7);
        const int ph = (std::max)(18, topH - hdrH - ((H < 210) ? 13 : 17));
        Gdiplus::SolidBrush br_plot(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&br_plot, px0, py0, pw, ph);

        if (has_ts) {
            const size_t n = tsp->x_um.size();
            const double xlo = tsp->x_um.front();
            const double xhi = (tsp->x_um.back() > xlo) ? tsp->x_um.back() : (xlo + 1.0);
            double zlo = 1e30, zhi = -1e30;
            for (size_t i = 0; i < n; ++i) {
                if (std::isfinite(tsp->z_upper_um[i])) {
                    zlo = (std::min)(zlo, tsp->z_upper_um[i]);
                    zhi = (std::max)(zhi, tsp->z_upper_um[i]);
                }
                if (std::isfinite(tsp->z_lower_um[i])) {
                    zlo = (std::min)(zlo, tsp->z_lower_um[i]);
                    zhi = (std::max)(zhi, tsp->z_lower_um[i]);
                }
            }
            if (!std::isfinite(zlo) || zhi <= zlo) { zlo = 0.0; zhi = 1.0; }
            const double zpad = 0.10 * (zhi - zlo);
            zlo -= zpad;
            zhi += zpad;
            const double xsp = xhi - xlo;
            const double zsp = (std::max)(1e-9, zhi - zlo);
            auto mx = [&](double x) -> float {
                return static_cast<float>(px0) + static_cast<float>((x - xlo) / xsp) * static_cast<float>(pw);
            };
            auto my = [&](double z) -> float {
                return static_cast<float>(py0 + ph) - static_cast<float>((z - zlo) / zsp) * static_cast<float>(ph);
            };

            const size_t stride = (std::max)(static_cast<size_t>(1), n / 180ULL);
            std::vector<Gdiplus::PointF> up_pts, lo_pts, poly;
            for (size_t i = 0; i < n; i += stride) {
                if (std::isfinite(tsp->z_upper_um[i]) && std::isfinite(tsp->z_lower_um[i])) {
                    const float xx = mx(tsp->x_um[i]);
                    up_pts.push_back(Gdiplus::PointF(xx, my(tsp->z_upper_um[i])));
                    lo_pts.push_back(Gdiplus::PointF(xx, my(tsp->z_lower_um[i])));
                }
            }
            if ((n - 1) % stride != 0 && std::isfinite(tsp->z_upper_um[n - 1]) && std::isfinite(tsp->z_lower_um[n - 1])) {
                const float xx = mx(tsp->x_um[n - 1]);
                up_pts.push_back(Gdiplus::PointF(xx, my(tsp->z_upper_um[n - 1])));
                lo_pts.push_back(Gdiplus::PointF(xx, my(tsp->z_lower_um[n - 1])));
            }

            Gdiplus::GraphicsState tcs = g.Save();
            g.SetClip(Gdiplus::Rect(px0, py0, pw, ph));
            if (up_pts.size() >= 2 && lo_pts.size() == up_pts.size()) {
                poly = up_pts;
                for (auto it = lo_pts.rbegin(); it != lo_pts.rend(); ++it) poly.push_back(*it);
                Gdiplus::SolidBrush br_mat(Gdiplus::Color(52, 14, 165, 233));
                g.FillPolygon(&br_mat, poly.data(), static_cast<INT>(poly.size()));
                Gdiplus::Pen p_up(Gdiplus::Color(255, 15, 76, 129), (pw < 180) ? 1.3f : 1.7f);
                Gdiplus::Pen p_lo(Gdiplus::Color(255, 180, 83, 9), (pw < 180) ? 1.3f : 1.7f);
                g.DrawLines(&p_up, up_pts.data(), static_cast<INT>(up_pts.size()));
                g.DrawLines(&p_lo, lo_pts.data(), static_cast<INT>(lo_pts.size()));
            }
            const int imin = (std::clamp)(tsp->idx_min, 0, static_cast<int>(n - 1));
            const int imax = (std::clamp)(tsp->idx_max, 0, static_cast<int>(n - 1));
            draw_v_caliper(mx(tsp->x_um[static_cast<size_t>(imin)]),
                           my(tsp->z_upper_um[static_cast<size_t>(imin)]),
                           my(tsp->z_lower_um[static_cast<size_t>(imin)]),
                           Gdiplus::Color(245, 220, 38, 38), L"Min", px0, pw, py0, ph);
            draw_v_caliper(mx(tsp->x_um[static_cast<size_t>(imax)]),
                           my(tsp->z_upper_um[static_cast<size_t>(imax)]),
                           my(tsp->z_lower_um[static_cast<size_t>(imax)]),
                           Gdiplus::Color(245, 22, 163, 74), L"Max", px0, pw, py0, ph);
            g.Restore(tcs);

            const Gdiplus::Font& f_tk = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((pw < 180) ? 4.6f : 5.5f), Gdiplus::FontStyleRegular);
            Gdiplus::StringFormat sf_r;
            sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
            sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            wchar_t yh[24]{}, yl[24]{}, xr[32]{};
            std::swprintf(yh, 24, L"%ls", fmt_num(zhi).c_str());
            std::swprintf(yl, 24, L"%ls", fmt_num(zlo).c_str());
            std::swprintf(xr, 32, L"X: %.1f .. %.1f \x00B5m", xlo, xhi);
            g.DrawString(yh, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 1), static_cast<Gdiplus::REAL>(py0 - 2), static_cast<Gdiplus::REAL>(padL - 3), 10.0f), &sf_r, &br_sub);
            g.DrawString(yl, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 1), static_cast<Gdiplus::REAL>(py0 + ph - 7), static_cast<Gdiplus::REAL>(padL - 3), 10.0f), &sf_r, &br_sub);
            g.DrawString(xr, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0), static_cast<Gdiplus::REAL>(py0 + ph), static_cast<Gdiplus::REAL>(pw), 11.0f), &sf_h, &br_sub);
        }
        Gdiplus::Pen p_ax(Gdiplus::Color(255, 118, 132, 148), 1.0f);
        g.DrawRectangle(&p_ax, px0, py0, pw, ph);
        g.DrawRectangle(&p_card, leftX, topY, fullW, topH);
    }

    // 2. Bottom-Left (~56%): T(x) point-by-point thickness profile + Mean dashed line
    {
        g.FillRectangle(&br_card, leftX, botY, blW, botH);
        const int hdrH = (H < 210) ? 12 : 15;
        g.FillRectangle(&br_hdr, leftX + 1, botY + 1, blW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((blW < 150) ? 5.2f : 6.4f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((blW < 145) ? m11::i18n::Tr(L"厚度曲线 T(x)", L"Thickness T(x)")
                                 : m11::i18n::Tr(L"逐点厚度分布 T(x) & 均值线", L"Thickness Profile T(x) & Mean"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 4), static_cast<Gdiplus::REAL>(botY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, blW - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int padL = (blW < 145) ? 24 : 28;
        const int px0 = leftX + padL;
        const int py0 = botY + hdrH + 3;
        const int pw = (std::max)(16, blW - padL - 6);
        const int ph = (std::max)(12, botH - hdrH - ((H < 210) ? 11 : 14));
        Gdiplus::SolidBrush br_plot(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&br_plot, px0, py0, pw, ph);

        if (has_ts) {
            const size_t n = tsp->thickness_um.size();
            const double xlo = tsp->x_um.front();
            const double xhi = (tsp->x_um.back() > xlo) ? tsp->x_um.back() : (xlo + 1.0);
            const double tlo = tsp->min_t_um - 0.12 * (std::max)(1e-6, tsp->range_t_um);
            const double thi = tsp->max_t_um + 0.12 * (std::max)(1e-6, tsp->range_t_um);
            const double tsp_v = (std::max)(1e-6, thi - tlo);
            const double xsp = xhi - xlo;
            auto mx = [&](double x) -> float {
                return static_cast<float>(px0) + static_cast<float>((x - xlo) / xsp) * static_cast<float>(pw);
            };
            auto my = [&](double t) -> float {
                return static_cast<float>(py0 + ph) - static_cast<float>((t - tlo) / tsp_v) * static_cast<float>(ph);
            };

            const size_t stride = (std::max)(static_cast<size_t>(1), n / 160ULL);
            std::vector<Gdiplus::PointF> pts;
            for (size_t i = 0; i < n; i += stride) {
                if (std::isfinite(tsp->thickness_um[i])) pts.push_back(Gdiplus::PointF(mx(tsp->x_um[i]), my(tsp->thickness_um[i])));
            }
            if ((n - 1) % stride != 0 && std::isfinite(tsp->thickness_um[n - 1])) {
                pts.push_back(Gdiplus::PointF(mx(tsp->x_um[n - 1]), my(tsp->thickness_um[n - 1])));
            }

            Gdiplus::GraphicsState bcs = g.Save();
            g.SetClip(Gdiplus::Rect(px0, py0, pw, ph));
            const float ym = my(tsp->mean_t_um);
            Gdiplus::Pen p_mean(Gdiplus::Color(220, 100, 116, 139), 1.2f);
            p_mean.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_mean, static_cast<float>(px0), ym, static_cast<float>(px0 + pw), ym);
            if (pts.size() >= 2) {
                Gdiplus::Pen p_t(Gdiplus::Color(255, 2, 132, 199), 1.6f);
                g.DrawLines(&p_t, pts.data(), static_cast<INT>(pts.size()));
            }
            Gdiplus::SolidBrush br_min(Gdiplus::Color(255, 220, 38, 38));
            Gdiplus::SolidBrush br_max(Gdiplus::Color(255, 22, 163, 74));
            g.FillEllipse(&br_min, mx(tsp->x_at_min_um) - 2.5f, my(tsp->min_t_um) - 2.5f, 5.0f, 5.0f);
            g.FillEllipse(&br_max, mx(tsp->x_at_max_um) - 2.5f, my(tsp->max_t_um) - 2.5f, 5.0f, 5.0f);
            g.Restore(bcs);

            const Gdiplus::Font& f_tk = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((blW < 145) ? 4.5f : 5.3f), Gdiplus::FontStyleRegular);
            Gdiplus::StringFormat sf_r;
            sf_r.SetAlignment(Gdiplus::StringAlignmentFar);
            sf_r.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            wchar_t th_s[24]{}, tl_s[24]{};
            std::swprintf(th_s, 24, (blW < 145 && std::abs(tsp->max_t_um) >= 100.0) ? L"%.0f" : L"%.1f", tsp->max_t_um);
            std::swprintf(tl_s, 24, (blW < 145 && std::abs(tsp->min_t_um) >= 100.0) ? L"%.0f" : L"%.1f", tsp->min_t_um);
            g.DrawString(th_s, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 1), static_cast<Gdiplus::REAL>(py0 - 2), static_cast<Gdiplus::REAL>(padL - 3), 10.0f), &sf_r, &br_sub);
            g.DrawString(tl_s, -1, &f_tk, Gdiplus::RectF(static_cast<Gdiplus::REAL>(leftX + 1), static_cast<Gdiplus::REAL>(py0 + ph - 7), static_cast<Gdiplus::REAL>(padL - 3), 10.0f), &sf_r, &br_sub);
        }
        Gdiplus::Pen p_ax(Gdiplus::Color(255, 118, 132, 148), 1.0f);
        g.DrawRectangle(&p_ax, px0, py0, pw, ph);
        g.DrawRectangle(&p_card, leftX, botY, blW, botH);
    }

    // 3. Bottom-Right (~43%): 6-row Thickness Metrology Card
    {
        g.FillRectangle(&br_card, brX, botY, brW, botH);
        const int hdrH = (H < 210) ? 12 : 15;
        g.FillRectangle(&br_hdr, brX + 1, botY + 1, brW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((brW < 120) ? 5.2f : 6.4f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_m;
        sf_m.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_m.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_m.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_m.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((brW < 130) ? m11::i18n::Tr(L"厚度指标", L"Thickness")
                                 : m11::i18n::Tr(L"厚度计量汇总", L"Thickness Metrology"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(brX + 4), static_cast<Gdiplus::REAL>(botY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, brW - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_m, &br_ink);

        const bool en_ts = m11::i18n::IsEnglish();
        std::vector<std::wstring> rows;
        wchar_t rb[64]{};
        if (has_ts) {
            if (brW < 145) {
                std::swprintf(rb, 64, en_ts ? L"Mean:%.2f \x00B5m" : L"均值:%.2f \x00B5m", tsp->mean_t_um); rows.push_back(rb);
                std::swprintf(rb, 64, en_ts ? L"Min:%.2f \x00B5m" : L"最小:%.2f \x00B5m", tsp->min_t_um); rows.push_back(rb);
                std::swprintf(rb, 64, en_ts ? L"Max:%.2f \x00B5m" : L"最大:%.2f \x00B5m", tsp->max_t_um); rows.push_back(rb);
                std::swprintf(rb, 64, L"\x03C3:%.2f \x00B5m", tsp->std_t_um); rows.push_back(rb);
                std::swprintf(rb, 64, L"\x0394T:%.2f \x00B5m", tsp->range_t_um); rows.push_back(rb);
                std::swprintf(rb, 64, en_ts ? L"Unif:%.1f%%" : L"均匀:%.1f%%", tsp->uniformity_pct); rows.push_back(rb);
            } else {
                std::swprintf(rb, 64, en_ts ? L"Mean Thick: %ls \x00B5m" : L"平均厚度: %ls \x00B5m", fmt_num(tsp->mean_t_um).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_ts ? L"Min Thick: %ls \x00B5m" : L"最小厚度: %ls \x00B5m", fmt_num(tsp->min_t_um).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_ts ? L"Max Thick: %ls \x00B5m" : L"最大厚度: %ls \x00B5m", fmt_num(tsp->max_t_um).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_ts ? L"StdDev \x03C3: %ls \x00B5m" : L"标准差 \x03C3: %ls \x00B5m", fmt_num(tsp->std_t_um).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_ts ? L"Range \x0394T: %ls \x00B5m" : L"极差 \x0394T: %ls \x00B5m", fmt_num(tsp->range_t_um).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_ts ? L"Uniformity: %.2f%%" : L"均匀度: %.2f%%", tsp->uniformity_pct); rows.push_back(rb);
            }
        } else {
            rows.push_back(m11::i18n::Tr(L"剖面点数不足", L"Insufficient profile points"));
        }

        const int bodyY = botY + hdrH + 2;
        const int availH = (std::max)(16, botH - hdrH - 4);
        const int nrows = static_cast<int>(rows.size());
        const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(availH) / static_cast<Gdiplus::REAL>((std::max)(1, nrows));
        const Gdiplus::REAL mW = static_cast<Gdiplus::REAL>((std::max)(16, brW - 8));
        Gdiplus::REAL pt = (brW < 145) ? 5.3f : 6.5f;
        while (pt > 3.9f) {
            const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            Gdiplus::REAL mw = 0.0f;
            for (const auto& s : rows) {
                Gdiplus::RectF b{};
                g.MeasureString(s.c_str(), -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b);
                mw = (std::max)(mw, b.Width);
            }
            if (mw <= mW - 1.0f) break;
            pt -= 0.25f;
        }
        const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
        for (int r = 0; r < nrows; ++r) {
            const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(bodyY) + static_cast<Gdiplus::REAL>(r) * rh;
            g.DrawString(rows[static_cast<size_t>(r)].c_str(), -1, &fd,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(brX + 4), ry, mW, rh), &sf_m, &br_ink);
        }
        g.DrawRectangle(&p_card, brX, botY, brW, botH);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 27, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_force_volume(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    RECT* out_fv_map_rc = nullptr
) {
    if (out_fv_map_rc) *out_fv_map_rc = RECT{0, 0, 0, 0};
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    m11::stage22::ForceVolumeStudy fv_fallback;
    const m11::stage22::ForceVolumeStudy* fvp = res.force_vol_study.valid ? &res.force_vol_study : nullptr;
    if (!fvp) {
        fv_fallback = m11::stage22::LoadAndAnalyzeForceVolume(L"", st.force_vol_cfg);
        fvp = &fv_fallback;
    }
    const bool has_fv = (fvp && fvp->valid && fvp->nx >= 2 && fvp->ny >= 2);

    const wchar_t* title = (title_override && title_override[0])
        ? title_override
        : CanvasViewState::default_frame_title_for_kind(28, 0);
    wchar_t badge[64]{};
    if (has_fv) {
        std::swprintf(badge, 64, L"%dx%d \x00B7 E=%ls MPa", fvp->nx, fvp->ny, fmt_num(fvp->mean_modulus_mpa).c_str());
    } else {
        std::swprintf(badge, 64, L"Force Volume");
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int topY = st.frame_title ? 44 : 10;
    const int botMargin = 8;
    const int bodyH = (std::max)(56, H - topY - botMargin);
    const int leftX = 8;
    const int fullW = (std::max)(110, W - 24);
    const int leftW = (std::max)(56, (fullW * 52) / 100 - 3);
    const int rightX = leftX + leftW + 6;
    const int rightW = (std::max)(56, fullW - leftW - 6);
    const int topH = (bodyH - 5) / 2;
    const int botY = topY + topH + 5;
    const int botH = (std::max)(26, bodyH - topH - 5);

    Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 210, 224), 1.0f);
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 250, 252, 255));
    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 232, 241, 250));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 34, 46));
    Gdiplus::SolidBrush br_sub(Gdiplus::Color(255, 76, 94, 112));

    auto draw_fv_map = [&](int px, int py, int pw, int ph, const wchar_t* hdr_t,
                           const std::vector<double>& vals, bool log_map, int pal_idx,
                           const wchar_t* unit_lbl, RECT* out_rc) {
        g.FillRectangle(&br_card, px, py, pw, ph);
        const int hdrH = (H < 210) ? 12 : 15;
        g.FillRectangle(&br_hdr, px + 1, py + 1, pw - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((pw < 140) ? 5.0f : 6.2f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString(hdr_t, -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(px + 4), static_cast<Gdiplus::REAL>(py + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, pw - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int cbZoneW = (pw < 130) ? 26 : 36;
        const int mapX = px + 3;
        const int mapY = py + hdrH + 3;
        const int mapW = (std::max)(18, pw - cbZoneW - 6);
        const int mapH = (std::max)(16, ph - hdrH - 6);
        if (out_rc) *out_rc = RECT{ mapX, mapY, mapX + mapW, mapY + mapH };

        if (has_fv && vals.size() == static_cast<size_t>(fvp->nx) * static_cast<size_t>(fvp->ny)) {
            double vlo = 1e30, vhi = -1e30;
            for (double v : vals) {
                if (!std::isfinite(v)) continue;
                const double mv = log_map ? std::log10((std::max)(v, 1.0)) : v;
                vlo = (std::min)(vlo, mv);
                vhi = (std::max)(vhi, mv);
            }
            if (!std::isfinite(vlo) || vhi <= vlo) { vlo = 0.0; vhi = 1.0; }
            const double vsp = vhi - vlo;

            std::array<uint32_t, 256> lut256{};
            m11::lut::InteractiveColorbarState tmp_cb;
            tmp_cb.reset_for_palette(pal_idx);
            m11::lut::BuildLut256(tmp_cb, pal_idx, false, lut256);

            Gdiplus::Bitmap bmp(fvp->nx, fvp->ny, PixelFormat32bppARGB);
            Gdiplus::BitmapData bd{};
            Gdiplus::Rect lr(0, 0, fvp->nx, fvp->ny);
            if (bmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                for (int y = 0; y < fvp->ny; ++y) {
                    uint8_t* row = static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride;
                    for (int x = 0; x < fvp->nx; ++x) {
                        const double v = vals[static_cast<size_t>(y) * fvp->nx + static_cast<size_t>(x)];
                        const double mv = std::isfinite(v) ? (log_map ? std::log10((std::max)(v, 1.0)) : v) : vlo;
                        uint8_t r = 0, gr = 0, b = 0;
                        m11::lut::SampleLut256(lut256, (mv - vlo) / vsp, r, gr, b);
                        row[x * 4 + 0] = b; row[x * 4 + 1] = gr; row[x * 4 + 2] = r; row[x * 4 + 3] = 255;
                    }
                }
                bmp.UnlockBits(&bd);
            }
            g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
            g.DrawImage(&bmp, mapX, mapY, mapW, mapH);

            // Crosshair at selected (sel_ix, sel_iy)
            const float cx = static_cast<float>(mapX) + (static_cast<float>(fvp->sel_ix) + 0.5f) / static_cast<float>(fvp->nx) * static_cast<float>(mapW);
            const float cy = static_cast<float>(mapY) + (static_cast<float>(fvp->sel_iy) + 0.5f) / static_cast<float>(fvp->ny) * static_cast<float>(mapH);
            Gdiplus::Pen p_ch0(Gdiplus::Color(200, 15, 23, 42), 2.2f);
            Gdiplus::Pen p_ch1(Gdiplus::Color(245, 224, 255, 255), 1.2f);
            const float arm = (mapW < 60) ? 4.0f : 6.0f;
            g.DrawLine(&p_ch0, cx - arm, cy, cx + arm, cy);
            g.DrawLine(&p_ch0, cx, cy - arm, cx, cy + arm);
            g.DrawLine(&p_ch1, cx - arm, cy, cx + arm, cy);
            g.DrawLine(&p_ch1, cx, cy - arm, cx, cy + arm);

            // Compact right colorbar
            const int cbX = mapX + mapW + 3;
            const int cbW = 7;
            Gdiplus::Pen p_cb(Gdiplus::Color(255, 0, 0, 0), 1.0f);
            for (int ry = 0; ry < mapH; ++ry) {
                const double t = 1.0 - static_cast<double>(ry) / static_cast<double>((std::max)(1, mapH - 1));
                uint8_t r = 0, gr = 0, b = 0;
                m11::lut::SampleLut256(lut256, t, r, gr, b);
                p_cb.SetColor(Gdiplus::Color(255, r, gr, b));
                g.DrawLine(&p_cb, cbX, mapY + ry, cbX + cbW, mapY + ry);
            }
            g.DrawRectangle(&p_card, cbX, mapY, cbW, mapH);

            const double disp_hi = log_map ? std::pow(10.0, vhi) : vhi;
            const double disp_lo = log_map ? std::pow(10.0, vlo) : vlo;
            wchar_t chi[20]{}, clo[20]{};
            std::swprintf(chi, 20, (std::abs(disp_hi) >= 100.0) ? L"%.0f" : L"%.1f", disp_hi);
            std::swprintf(clo, 20, (std::abs(disp_lo) >= 100.0) ? L"%.0f" : L"%.1f", disp_lo);
            Gdiplus::StringFormat sf_cb;
            sf_cb.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_cb.SetTrimming(Gdiplus::StringTrimmingNone);
            sf_cb.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            const Gdiplus::REAL tx_cb = static_cast<Gdiplus::REAL>(cbX + cbW + 2);
            const Gdiplus::REAL tw_cb = (std::max)(10.0f, static_cast<Gdiplus::REAL>(px + pw - 2) - tx_cb);
            Gdiplus::REAL cb_pt = (pw < 130) ? 4.5f : 5.4f;
            while (cb_pt > 3.6f) {
                const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(cb_pt), Gdiplus::FontStyleRegular);
                Gdiplus::RectF b1{}, b2{}, b3{};
                g.MeasureString(chi, -1, &fp, Gdiplus::PointF(0, 0), &sf_cb, &b1);
                g.MeasureString(clo, -1, &fp, Gdiplus::PointF(0, 0), &sf_cb, &b2);
                g.MeasureString(unit_lbl, -1, &fp, Gdiplus::PointF(0, 0), &sf_cb, &b3);
                if ((std::max)(b1.Width, (std::max)(b2.Width, b3.Width)) <= tw_cb) break;
                cb_pt -= 0.25f;
            }
            const Gdiplus::Font& f_cb = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(cb_pt), Gdiplus::FontStyleRegular);
            g.DrawString(chi, -1, &f_cb, Gdiplus::RectF(tx_cb, static_cast<Gdiplus::REAL>(mapY - 1), tw_cb, 10.0f), &sf_cb, &br_ink);
            g.DrawString(unit_lbl, -1, &f_cb, Gdiplus::RectF(tx_cb, static_cast<Gdiplus::REAL>(mapY + mapH / 2 - 5), tw_cb, 10.0f), &sf_cb, &br_sub);
            g.DrawString(clo, -1, &f_cb, Gdiplus::RectF(tx_cb, static_cast<Gdiplus::REAL>(mapY + mapH - 9), tw_cb, 10.0f), &sf_cb, &br_ink);
        }
        g.DrawRectangle(&p_card, mapX, mapY, mapW, mapH);
        g.DrawRectangle(&p_card, px, py, pw, ph);
    };

    if (has_fv) {
        draw_fv_map(leftX, topY, leftW, topH,
                    (leftW < 140) ? m11::i18n::Tr(L"模量 E(x,y)", L"Modulus E(x,y)")
                                  : m11::i18n::Tr(L"杨氏模量分布 E(x,y)", L"Young's Modulus E(x,y)"),
                    fvp->modulus_mpa, true, 1, L"MPa", out_fv_map_rc);
        draw_fv_map(leftX, botY, leftW, botH,
                    (leftW < 140) ? m11::i18n::Tr(L"粘附 F_adh", L"Adhesion F_adh")
                                  : m11::i18n::Tr(L"拉脱粘附力分布 F_adh(x,y)", L"Pull-off Adhesion F_adh(x,y)"),
                    fvp->adhesion_nn, false, 2, L"nN", nullptr);
    } else {
        g.FillRectangle(&br_card, leftX, topY, leftW, bodyH);
        g.DrawRectangle(&p_card, leftX, topY, leftW, bodyH);
    }

    // Top-Right: Selected pixel F-Z curve (Approach blue + Retract red) + DMT fit pill
    {
        g.FillRectangle(&br_card, rightX, topY, rightW, topH);
        const int hdrH = (H < 210) ? 12 : 15;
        g.FillRectangle(&br_hdr, rightX + 1, topY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((rightW < 140) ? 5.0f : 6.2f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        wchar_t rhdr[64]{};
        if (has_fv) std::swprintf(rhdr, 64, m11::i18n::Tr(L"像素 (%d,%d) F-Z", L"Pixel (%d,%d) F-Z"), fvp->sel_ix, fvp->sel_iy);
        else std::swprintf(rhdr, 64, L"%ls", m11::i18n::Tr(L"单点 F-Z 曲线", L"Point F-Z Curve"));
        g.DrawString(rhdr, -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), static_cast<Gdiplus::REAL>(topY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, rightW - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int px0 = rightX + 6;
        const int py0 = topY + hdrH + 3;
        const int pw = (std::max)(16, rightW - 12);
        const int ph = (std::max)(14, topH - hdrH - 6);
        Gdiplus::SolidBrush br_plot(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&br_plot, px0, py0, pw, ph);

        if (has_fv && fvp->sel_curve_res.valid && fvp->sel_curve_res.app_z_nm.size() >= 4) {
            const auto& sc = fvp->sel_curve_res;
            const size_t n_app = (std::min)(sc.app_z_nm.size(), sc.app_f_corr_nn.size());
            const size_t n_ret = (std::min)(sc.ret_z_nm.size(), sc.ret_f_corr_nn.size());
            double zlo = 1e30, zhi = -1e30, flo = 1e30, fhi = -1e30;
            for (size_t i = 0; i < n_app; ++i) {
                if (std::isfinite(sc.app_z_nm[i]) && std::isfinite(sc.app_f_corr_nn[i])) {
                    zlo = (std::min)(zlo, sc.app_z_nm[i]); zhi = (std::max)(zhi, sc.app_z_nm[i]);
                    flo = (std::min)(flo, sc.app_f_corr_nn[i]); fhi = (std::max)(fhi, sc.app_f_corr_nn[i]);
                }
            }
            for (size_t i = 0; i < n_ret; ++i) {
                if (std::isfinite(sc.ret_z_nm[i]) && std::isfinite(sc.ret_f_corr_nn[i])) {
                    zlo = (std::min)(zlo, sc.ret_z_nm[i]); zhi = (std::max)(zhi, sc.ret_z_nm[i]);
                    flo = (std::min)(flo, sc.ret_f_corr_nn[i]); fhi = (std::max)(fhi, sc.ret_f_corr_nn[i]);
                }
            }
            if (!std::isfinite(zlo) || zhi <= zlo) { zlo = 0.0; zhi = 100.0; }
            if (!std::isfinite(flo) || fhi <= flo) { flo = -5.0; fhi = 20.0; }
            const double fpad = 0.14 * (fhi - flo);
            flo -= fpad;
            fhi += fpad;
            const double zsp = zhi - zlo;
            const double fsp = (std::max)(1e-6, fhi - flo);
            auto mx = [&](double z) -> float { return static_cast<float>(px0) + static_cast<float>((z - zlo) / zsp) * static_cast<float>(pw); };
            auto my = [&](double f) -> float { return static_cast<float>(py0 + ph) - static_cast<float>((f - flo) / fsp) * static_cast<float>(ph); };

            Gdiplus::GraphicsState fcs = g.Save();
            g.SetClip(Gdiplus::Rect(px0, py0, pw, ph));
            auto draw_ln = [&](const std::vector<double>& zv, const std::vector<double>& fv, size_t n, Gdiplus::Color col) {
                if (n < 2) return;
                std::vector<Gdiplus::PointF> pts;
                const size_t stride = (std::max)(static_cast<size_t>(1), n / 120ULL);
                for (size_t i = 0; i < n; i += stride) pts.push_back(Gdiplus::PointF(mx(zv[i]), my(fv[i])));
                if ((n - 1) % stride != 0) pts.push_back(Gdiplus::PointF(mx(zv[n - 1]), my(fv[n - 1])));
                if (pts.size() >= 2) {
                    Gdiplus::Pen pn(col, 1.4f);
                    g.DrawLines(&pn, pts.data(), static_cast<INT>(pts.size()));
                }
            };
            draw_ln(sc.app_z_nm, sc.app_f_corr_nn, n_app, Gdiplus::Color(255, 29, 78, 216));
            draw_ln(sc.ret_z_nm, sc.ret_f_corr_nn, n_ret, Gdiplus::Color(255, 220, 38, 38));
            g.Restore(fcs);
        }

        if (has_fv) {
            wchar_t pill[64]{};
            if (rightW < 145) {
                std::swprintf(pill, 64, L"E=%ls F=%ls", fmt_num(fvp->sel_modulus_mpa).c_str(), fmt_num(fvp->sel_adhesion_nn).c_str());
            } else {
                std::swprintf(pill, 64, L"E=%ls MPa \x00B7 F_adh=%ls nN", fmt_num(fvp->sel_modulus_mpa).c_str(), fmt_num(fvp->sel_adhesion_nn).c_str());
            }
            Gdiplus::StringFormat sf_pl;
            sf_pl.SetAlignment(Gdiplus::StringAlignmentCenter);
            sf_pl.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf_pl.SetTrimming(Gdiplus::StringTrimmingNone);
            sf_pl.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::REAL ppt = 5.8f;
            while (ppt > 3.6f) {
                const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(ppt), Gdiplus::FontStyleBold);
                Gdiplus::RectF b{};
                g.MeasureString(pill, -1, &fp, Gdiplus::PointF(0, 0), &sf_pl, &b);
                if (b.Width <= static_cast<Gdiplus::REAL>(pw - 8)) break;
                ppt -= 0.25f;
            }
            const Gdiplus::Font& f_pl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>(ppt), Gdiplus::FontStyleBold);
            const Gdiplus::REAL pillH = (H < 210) ? 9.5f : 12.0f;
            Gdiplus::SolidBrush br_pl(Gdiplus::Color(225, 236, 253, 245));
            Gdiplus::SolidBrush br_ptx(Gdiplus::Color(255, 6, 95, 70));
            g.FillRectangle(&br_pl, static_cast<Gdiplus::REAL>(px0 + 2), static_cast<Gdiplus::REAL>(py0 + 2), static_cast<Gdiplus::REAL>((std::max)(10, pw - 4)), pillH);
            g.DrawString(pill, -1, &f_pl, Gdiplus::RectF(static_cast<Gdiplus::REAL>(px0 + 2), static_cast<Gdiplus::REAL>(py0 + 2), static_cast<Gdiplus::REAL>((std::max)(10, pw - 4)), pillH), &sf_pl, &br_ptx);
        }
        g.DrawRectangle(&p_card, px0, py0, pw, ph);
        g.DrawRectangle(&p_card, rightX, topY, rightW, topH);
    }

    // Bottom-Right: Force Volume Stats Card
    {
        g.FillRectangle(&br_card, rightX, botY, rightW, botH);
        const int hdrH = (H < 210) ? 12 : 15;
        g.FillRectangle(&br_hdr, rightX + 1, botY + 1, rightW - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((rightW < 140) ? 5.0f : 6.2f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_m;
        sf_m.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_m.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_m.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_m.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((rightW < 140) ? m11::i18n::Tr(L"力阵列统计", L"FV Stats")
                                    : m11::i18n::Tr(L"Force Volume 纳米力学统计", L"Force Volume Nanomechanics"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), static_cast<Gdiplus::REAL>(botY + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, rightW - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_m, &br_ink);

        const bool en_fv = m11::i18n::IsEnglish();
        std::vector<std::wstring> rows;
        wchar_t rb[64]{};
        if (has_fv) {
            if (rightW < 150) {
                std::swprintf(rb, 64, en_fv ? L"Grid:%dx%dx%d" : L"网格:%dx%dx%d", fvp->nx, fvp->ny, fvp->pts_per_curve); rows.push_back(rb);
                std::swprintf(rb, 64, en_fv ? L"Mean E:%ls MPa" : L"均E:%ls MPa", fmt_num(fvp->mean_modulus_mpa).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_fv ? L"Med:%ls MPa" : L"中位:%ls MPa", fmt_num(fvp->median_modulus_mpa).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, L"P10..90:%ls..%ls", fmt_num(fvp->p10_modulus_mpa).c_str(), fmt_num(fvp->p90_modulus_mpa).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_fv ? L"Mean Adh:%ls nN" : L"均Adh:%ls nN", fmt_num(fvp->mean_adhesion_nn).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_fv ? L"Px E:%ls MPa" : L"点E:%ls MPa", fmt_num(fvp->sel_modulus_mpa).c_str()); rows.push_back(rb);
            } else {
                std::swprintf(rb, 64, en_fv ? L"Array Grid: %d \x00D7 %d \x00D7 %d" : L"样本网格: %d \x00D7 %d \x00D7 %d", fvp->nx, fvp->ny, fvp->pts_per_curve); rows.push_back(rb);
                std::swprintf(rb, 64, en_fv ? L"Mean E: %ls MPa" : L"平均模量 E: %ls MPa", fmt_num(fvp->mean_modulus_mpa).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_fv ? L"Median E: %ls MPa" : L"中位模量: %ls MPa", fmt_num(fvp->median_modulus_mpa).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, L"P10..P90: %ls .. %ls MPa", fmt_num(fvp->p10_modulus_mpa).c_str(), fmt_num(fvp->p90_modulus_mpa).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_fv ? L"Mean Adh: %ls nN" : L"平均粘附力: %ls nN", fmt_num(fvp->mean_adhesion_nn).c_str()); rows.push_back(rb);
                std::swprintf(rb, 64, en_fv ? L"Pixel(%d,%d) E: %ls MPa" : L"像素(%d,%d) E: %ls MPa", fvp->sel_ix, fvp->sel_iy, fmt_num(fvp->sel_modulus_mpa).c_str()); rows.push_back(rb);
            }
        } else {
            rows.push_back(m11::i18n::Tr(L"无力体积数据", L"No Force Volume data"));
        }

        const int bodyY = botY + hdrH + 2;
        const int availH = (std::max)(16, botH - hdrH - 4);
        const int nrows = static_cast<int>(rows.size());
        const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(availH) / static_cast<Gdiplus::REAL>((std::max)(1, nrows));
        const Gdiplus::REAL mW = static_cast<Gdiplus::REAL>((std::max)(16, rightW - 8));
        Gdiplus::REAL pt = (rightW < 150) ? 5.2f : 6.4f;
        while (pt > 3.8f) {
            const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            Gdiplus::REAL mw = 0.0f;
            for (const auto& s : rows) {
                Gdiplus::RectF b{};
                g.MeasureString(s.c_str(), -1, &fp, Gdiplus::PointF(0, 0), &sf_m, &b);
                mw = (std::max)(mw, b.Width);
            }
            if (mw <= mW - 1.0f) break;
            pt -= 0.25f;
        }
        const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
        for (int r = 0; r < nrows; ++r) {
            const Gdiplus::REAL ry = static_cast<Gdiplus::REAL>(bodyY) + static_cast<Gdiplus::REAL>(r) * rh;
            g.DrawString(rows[static_cast<size_t>(r)].c_str(), -1, &fd,
                         Gdiplus::RectF(static_cast<Gdiplus::REAL>(rightX + 4), ry, mW, rh), &sf_m, &br_ink);
        }
        g.DrawRectangle(&p_card, rightX, botY, rightW, botH);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 28, sel_cmp, badge_num, st.frame_border, false);
}

inline void render_vp_tomography_cube(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::MetrologyResults& res,
    int badge_override = -1,
    int selected_override = -2,
    const wchar_t* title_override = nullptr,
    RECT* out_xy_rc = nullptr,
    RECT* out_xz_rc = nullptr,
    RECT* out_yz_rc = nullptr
) {
    if (out_xy_rc) *out_xy_rc = RECT{0, 0, 0, 0};
    if (out_xz_rc) *out_xz_rc = RECT{0, 0, 0, 0};
    if (out_yz_rc) *out_yz_rc = RECT{0, 0, 0, 0};
    Gdiplus::SolidBrush bg(st.frame_fill ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 248, 252));
    g.FillRectangle(&bg, 0, 0, W, H);

    m11::stage22::TomographyStudy tc_fallback;
    const m11::stage22::TomographyStudy* tcp = res.tomo_study.valid ? &res.tomo_study : nullptr;
    if (!tcp) {
        tc_fallback = m11::stage22::LoadAndSliceTomographyCube(L"", st.tomo_cfg);
        tcp = &tc_fallback;
    }
    const bool has_tc = (tcp && tcp->valid && tcp->nx >= 2 && tcp->ny >= 2 && tcp->nz >= 2);

    const wchar_t* title = (title_override && title_override[0])
        ? title_override
        : CanvasViewState::default_frame_title_for_kind(29, 0);
    wchar_t badge[64]{};
    if (has_tc) {
        std::swprintf(badge, 64, L"%dx%dx%d \x00B7 %zu ch", tcp->nx, tcp->ny, tcp->nz, tcp->channels.size());
    } else {
        std::swprintf(badge, 64, L"3D Tomography");
    }
    if (st.frame_title) draw_frame_header(g, W, title, badge);

    const int topY = st.frame_title ? 44 : 10;
    const int botMargin = 8;
    const int bodyH = (std::max)(56, H - topY - botMargin);
    const int leftX = 8;
    const int fullW = (std::max)(110, W - 24);
    const int col1W = (fullW - 6) / 2;
    const int col2X = leftX + col1W + 6;
    const int col2W = (std::max)(54, fullW - col1W - 6);
    const int row1H = (bodyH - 5) / 2;
    const int row2Y = topY + row1H + 5;
    const int row2H = (std::max)(26, bodyH - row1H - 5);

    Gdiplus::Pen p_card(Gdiplus::Color(255, 198, 210, 224), 1.0f);
    Gdiplus::SolidBrush br_card(Gdiplus::Color(255, 250, 252, 255));
    Gdiplus::SolidBrush br_hdr(Gdiplus::Color(255, 232, 241, 250));
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 24, 34, 46));
    Gdiplus::SolidBrush br_sub(Gdiplus::Color(255, 76, 94, 112));

    auto blit_argb = [&](int dx, int dy, int dw, int dh, const std::vector<uint32_t>& px, int bw, int bh) {
        if (bw <= 0 || bh <= 0 || px.size() != static_cast<size_t>(bw) * static_cast<size_t>(bh)) return;
        Gdiplus::Bitmap bmp(bw, bh, PixelFormat32bppARGB);
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lr(0, 0, bw, bh);
        if (bmp.LockBits(&lr, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
            for (int y = 0; y < bh; ++y) {
                std::memcpy(static_cast<uint8_t*>(bd.Scan0) + y * bd.Stride,
                            px.data() + static_cast<size_t>(y) * bw,
                            static_cast<size_t>(bw) * 4ULL);
            }
            bmp.UnlockBits(&bd);
        }
        g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
        g.DrawImage(&bmp, dx, dy, dw, dh);
    };

    auto draw_slice_panel = [&](int px, int py, int pw, int ph, const wchar_t* hdr_t,
                                const std::vector<uint32_t>& argb, int bw, int bh,
                                double crossU, double crossV, RECT* out_rc) {
        g.FillRectangle(&br_card, px, py, pw, ph);
        const int hdrH = (H < 210) ? 12 : 15;
        g.FillRectangle(&br_hdr, px + 1, py + 1, pw - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((pw < 140) ? 5.0f : 6.2f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString(hdr_t, -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(px + 4), static_cast<Gdiplus::REAL>(py + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, pw - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int ix = px + 3;
        const int iy = py + hdrH + 3;
        const int iw = (std::max)(14, pw - 6);
        const int ih = (std::max)(14, ph - hdrH - 6);
        if (out_rc) *out_rc = RECT{ ix, iy, ix + iw, iy + ih };

        Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 16, 20, 28));
        g.FillRectangle(&br_dark, ix, iy, iw, ih);
        if (has_tc) {
            blit_argb(ix, iy, iw, ih, argb, bw, bh);
            const float cx = static_cast<float>(ix) + static_cast<float>((std::clamp)(crossU, 0.0, 1.0)) * static_cast<float>(iw);
            const float cy = static_cast<float>(iy) + static_cast<float>((std::clamp)(crossV, 0.0, 1.0)) * static_cast<float>(ih);
            Gdiplus::Pen p_ch_y(Gdiplus::Color(210, 250, 204, 21), 1.1f);
            Gdiplus::Pen p_ch_c(Gdiplus::Color(210, 34, 211, 238), 1.1f);
            p_ch_y.SetDashStyle(Gdiplus::DashStyleDash);
            p_ch_c.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&p_ch_y, static_cast<float>(ix), cy, static_cast<float>(ix + iw), cy);
            g.DrawLine(&p_ch_c, cx, static_cast<float>(iy), cx, static_cast<float>(iy + ih));
        }
        g.DrawRectangle(&p_card, ix, iy, iw, ih);
        g.DrawRectangle(&p_card, px, py, pw, ph);
    };

    if (has_tc) {
        const double cu_x = (static_cast<double>(tcp->slice_x) + 0.5) / static_cast<double>(tcp->nx);
        const double cu_y = (static_cast<double>(tcp->slice_y) + 0.5) / static_cast<double>(tcp->ny);
        const double cu_z = (static_cast<double>(tcp->slice_z) + 0.5) / static_cast<double>(tcp->nz);
        wchar_t h_xy[48]{}, h_xz[48]{}, h_yz[48]{};
        std::swprintf(h_xy, 48, L"XY \x00B7 Z=%d/%d", tcp->slice_z, tcp->nz);
        std::swprintf(h_xz, 48, L"XZ \x00B7 Y=%d/%d", tcp->slice_y, tcp->ny);
        std::swprintf(h_yz, 48, L"YZ \x00B7 X=%d/%d", tcp->slice_x, tcp->nx);
        draw_slice_panel(leftX, topY, col1W, row1H, h_xy, tcp->slice_xy_argb, tcp->nx, tcp->ny, cu_x, cu_y, out_xy_rc);
        draw_slice_panel(leftX, row2Y, col1W, row2H, h_xz, tcp->slice_xz_argb, tcp->nx, tcp->nz, cu_x, cu_z, out_xz_rc);
        draw_slice_panel(col2X, topY, col2W, row1H, h_yz, tcp->slice_yz_argb, tcp->ny, tcp->nz, cu_y, cu_z, out_yz_rc);
    } else {
        draw_slice_panel(leftX, topY, col1W, row1H, L"XY", {}, 0, 0, 0.5, 0.5, out_xy_rc);
        draw_slice_panel(leftX, row2Y, col1W, row2H, L"XZ", {}, 0, 0, 0.5, 0.5, out_xz_rc);
        draw_slice_panel(col2X, topY, col2W, row1H, L"YZ", {}, 0, 0, 0.5, 0.5, out_yz_rc);
    }

    // Bottom-Right: 3D Volumetric MIP render + elemental channel pills + stats
    {
        g.FillRectangle(&br_card, col2X, row2Y, col2W, row2H);
        const int hdrH = (H < 210) ? 12 : 15;
        g.FillRectangle(&br_hdr, col2X + 1, row2Y + 1, col2W - 2, hdrH);
        const Gdiplus::Font& f_h = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>((col2W < 140) ? 5.0f : 6.2f), Gdiplus::FontStyleBold);
        Gdiplus::StringFormat sf_h;
        sf_h.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_h.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        sf_h.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
        g.DrawString((col2W < 140) ? m11::i18n::Tr(L"3D MIP & 通道", L"3D MIP & Ch")
                                   : m11::i18n::Tr(L"3D 体积渲染 (MIP) & 元素通道", L"3D Volume MIP & Elemental Channels"),
                     -1, &f_h,
                     Gdiplus::RectF(static_cast<Gdiplus::REAL>(col2X + 4), static_cast<Gdiplus::REAL>(row2Y + 1),
                                    static_cast<Gdiplus::REAL>((std::max)(16, col2W - 8)), static_cast<Gdiplus::REAL>(hdrH)),
                     &sf_h, &br_ink);

        const int bodyY = row2Y + hdrH + 3;
        const int availH = (std::max)(16, row2H - hdrH - 6);
        const int mipW_box = (std::max)(24, (col2W * 52) / 100 - 4);
        const int mipX = col2X + 3;
        Gdiplus::SolidBrush br_dark(Gdiplus::Color(255, 15, 18, 26));
        g.FillRectangle(&br_dark, mipX, bodyY, mipW_box, availH);
        if (has_tc) {
            blit_argb(mipX, bodyY, mipW_box, availH, tcp->mip_argb, tcp->mip_w, tcp->mip_h);
        }
        g.DrawRectangle(&p_card, mipX, bodyY, mipW_box, availH);

        const int infoX = mipX + mipW_box + 4;
        const int infoW = (std::max)(24, col2X + col2W - infoX - 3);
        if (has_tc) {
            // Elemental channel pills at top of info column
            const int nch = (std::min)(static_cast<int>(tcp->channels.size()), 4);
            const Gdiplus::REAL pillAreaH = (availH >= 56) ? 14.0f : 11.0f;
            if (nch > 0) {
                const Gdiplus::REAL pw = static_cast<Gdiplus::REAL>(infoW) / static_cast<Gdiplus::REAL>(nch) - 1.5f;
                const Gdiplus::Font& f_ch = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, static_cast<float>((infoW < 70) ? 4.2f : 5.4f), Gdiplus::FontStyleBold);
                Gdiplus::StringFormat sf_c;
                sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
                sf_c.SetTrimming(Gdiplus::StringTrimmingNone);
                sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
                for (int c = 0; c < nch; ++c) {
                    const auto& ch = tcp->channels[static_cast<size_t>(c)];
                    const bool is_act = (c == tcp->active_channel);
                    const Gdiplus::REAL cx0 = static_cast<Gdiplus::REAL>(infoX) + static_cast<Gdiplus::REAL>(c) * (pw + 1.5f);
                    Gdiplus::SolidBrush br_cbg(is_act ? Gdiplus::Color(235, ch.r, ch.g, ch.b) : Gdiplus::Color(55, ch.r, ch.g, ch.b));
                    Gdiplus::Pen p_cb(Gdiplus::Color(230, ch.r, ch.g, ch.b), is_act ? 1.4f : 0.9f);
                    const int lum = static_cast<int>(ch.r) * 299 + static_cast<int>(ch.g) * 587 + static_cast<int>(ch.b) * 114;
                    Gdiplus::SolidBrush br_ctx((is_act && lum > 140000) ? Gdiplus::Color(255, 16, 22, 30)
                                               : (is_act ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 30, 41, 59)));
                    g.FillRectangle(&br_cbg, cx0, static_cast<Gdiplus::REAL>(bodyY), pw, pillAreaH);
                    g.DrawRectangle(&p_cb, cx0, static_cast<Gdiplus::REAL>(bodyY), pw, pillAreaH);
                    const wchar_t* snm = ch.short_name.empty() ? ch.name.c_str() : ch.short_name.c_str();
                    g.DrawString(snm, -1, &f_ch, Gdiplus::RectF(cx0, static_cast<Gdiplus::REAL>(bodyY), pw, pillAreaH), &sf_c, &br_ctx);
                }
            }

            const bool en_tc = m11::i18n::IsEnglish();
            std::vector<std::wstring> rows;
            wchar_t b[64]{};
            if (infoW < 85) {
                std::swprintf(b, 64, en_tc ? L"Vox:%llu" : L"体素:%llu", static_cast<unsigned long long>(tcp->voxel_count)); rows.push_back(b);
                std::swprintf(b, 64, en_tc ? L"Mean:%.1f" : L"均值:%.1f", tcp->mean_intensity); rows.push_back(b);
                std::swprintf(b, 64, en_tc ? L"Act:%.1f%%" : L"活跃:%.1f%%", tcp->active_vol_pct); rows.push_back(b);
            } else {
                std::swprintf(b, 64, en_tc ? L"Voxels: %llu" : L"体素数: %llu", static_cast<unsigned long long>(tcp->voxel_count)); rows.push_back(b);
                std::swprintf(b, 64, en_tc ? L"Mean Int: %.1f" : L"均值强度: %.1f", tcp->mean_intensity); rows.push_back(b);
                std::swprintf(b, 64, en_tc ? L"Active Vol: %.1f%%" : L"活跃体积: %.1f%%", tcp->active_vol_pct); rows.push_back(b);
            }
            const int stY = bodyY + static_cast<int>(pillAreaH) + 3;
            const int stH = (std::max)(12, bodyY + availH - stY);
            const Gdiplus::REAL rh = static_cast<Gdiplus::REAL>(stH) / static_cast<Gdiplus::REAL>(rows.size());
            Gdiplus::REAL pt = (infoW < 85) ? 4.8f : 6.0f;
            while (pt > 3.6f) {
                const Gdiplus::Font& fp = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
                Gdiplus::REAL mw = 0.0f;
                for (const auto& s : rows) {
                    Gdiplus::RectF box{};
                    g.MeasureString(s.c_str(), -1, &fp, Gdiplus::PointF(0, 0), &sf_h, &box);
                    mw = (std::max)(mw, box.Width);
                }
                if (mw <= static_cast<Gdiplus::REAL>(infoW - 1)) break;
                pt -= 0.25f;
            }
            const Gdiplus::Font& fd = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, static_cast<float>(pt), Gdiplus::FontStyleRegular);
            for (size_t r = 0; r < rows.size(); ++r) {
                g.DrawString(rows[r].c_str(), -1, &fd,
                             Gdiplus::RectF(static_cast<Gdiplus::REAL>(infoX), static_cast<Gdiplus::REAL>(stY) + static_cast<Gdiplus::REAL>(r) * rh,
                                            static_cast<Gdiplus::REAL>(infoW), rh),
                             &sf_h, &br_ink);
            }
        }
        g.DrawRectangle(&p_card, col2X, row2Y, col2W, row2H);
    }

    const int sel_cmp = (selected_override != -2) ? selected_override : st.selected_vp;
    const int badge_num = (badge_override > 0) ? badge_override : 1;
    draw_reserve_selection_chrome(g, W, H, 29, sel_cmp, badge_num, st.frame_border, false);
}

namespace detail {

inline void dispatch_study_frame(
    Gdiplus::Graphics& g,
    int log_w,
    int log_h,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    const StudyFrameItem& f,
    int sel_override,
    const wchar_t* title_ovr,
    RECT* out_2d_rc = nullptr,
    RECT* out_3d_rc = nullptr,
    RECT* out_orb_rc = nullptr,
    RECT* out_prof_rc = nullptr,
    RECT* out_zbtn_rc = nullptr,
    RECT* out_hl_rc = nullptr,
    RECT* out_hr_rc = nullptr,
    RECT* out_coloc_rc = nullptr,
    RECT* out_vol_rc = nullptr,
    RECT* out_2d_cb_rc = nullptr,
    RECT* out_3d_cb_rc = nullptr,
    RECT* out_fv_map_rc = nullptr,
    RECT* out_tomo_xy_rc = nullptr,
    RECT* out_tomo_xz_rc = nullptr,
    RECT* out_tomo_yz_rc = nullptr,
    bool suppress_3d_colorbar = false,
    bool suppress_3d_orb = false
) {
    detail::ScopedFrameOverride frame_ovr(st, f);
    switch (f.kind) {
    case 0:
        render_vp_2d(g, log_w, log_h, st, grid, res, f.badge_num, sel_override, title_ovr, out_2d_rc, out_2d_cb_rc);
        break;
    case 1:
        render_vp_3d(g, log_w, log_h, st, grid, res, f.badge_num, sel_override, title_ovr, out_3d_rc, out_orb_rc, out_3d_cb_rc, suppress_3d_colorbar, suppress_3d_orb);
        break;
    case 2:
        render_vp_profile(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr, out_prof_rc, out_zbtn_rc, &grid);
        break;
    case 4:
        render_vp_psd(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 5:
        render_vp_particles(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr, f.study_submode,
                            grid.nx * grid.dx_um, grid.ny * grid.dy_um);
        break;
    case 6:
        render_vp_slope(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 7:
        render_vp_isotropy(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 8:
        render_vp_scale(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 9:
        render_vp_height_hist(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 10: {
        bool has_nmp = false;
        for (double v : grid.z_um) {
            if (!std::isfinite(v)) { has_nmp = true; break; }
        }
        render_vp_params_table(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr, f.study_submode, has_nmp);
        break;
    }
    case 11:
        render_vp_identity_card(g, log_w, log_h, st, grid, res, f.badge_num, sel_override, title_ovr);
        break;
    case 12:
        render_vp_ops_summary(g, log_w, log_h, st, f.badge_num, sel_override, title_ovr);
        break;
    case 13:
        render_vp_volume_diagram(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr, out_vol_rc);
        break;
    case 14:
        render_vp_axes_card(g, log_w, log_h, st, grid, f.badge_num, sel_override, title_ovr);
        break;
    case 15:
        render_vp_hyperspectral(g, log_w, log_h, st, f.badge_num, sel_override, title_ovr, out_hl_rc, out_hr_rc);
        break;
    case 16:
        render_vp_colocalization(g, log_w, log_h, st, grid, f.badge_num, sel_override, title_ovr, out_coloc_rc);
        break;
    case 17:
        render_vp_batch_spc(g, log_w, log_h, st, f.badge_num, sel_override, title_ovr);
        break;
    case 18:
        render_vp_acf_2d(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 19:
        render_vp_waterfall(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 20:
        render_vp_lead_twist(g, log_w, log_h, st, grid, res, f.badge_num, sel_override, title_ovr);
        break;
    case 21:
        render_vp_motif_iso12085(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 22:
        render_vp_cd_trench(g, log_w, log_h, st, grid, res, f.badge_num, sel_override, title_ovr);
        break;
    case 23:
        render_vp_shell_cad(g, log_w, log_h, st, grid, res, f.badge_num, sel_override, title_ovr);
        break;
    case 24:
        render_vp_sem_colorize(g, log_w, log_h, st, grid, f.badge_num, sel_override, title_ovr);
        break;
    case 25:
        render_vp_afm_force_curve(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr);
        break;
    case 26:
        render_vp_fiber_analysis(g, log_w, log_h, st, grid, res, f.badge_num, sel_override, title_ovr);
        break;
    case 27:
        render_vp_thickness_analysis(g, log_w, log_h, st, grid, res, f.badge_num, sel_override, title_ovr);
        break;
    case 28:
        render_vp_force_volume(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr, out_fv_map_rc);
        break;
    case 29:
        render_vp_tomography_cube(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr, out_tomo_xy_rc, out_tomo_xz_rc, out_tomo_yz_rc);
        break;
    case 3:
    default:
        render_vp_study(g, log_w, log_h, st, res, f.badge_num, sel_override, title_ovr, f.study_submode);
        break;
    }
}

struct CachedFrameRcs {
    RECT rc_2d{}, rc_3d{}, rc_orb{}, rc_prof{}, rc_zbtn{};
    RECT rc_hl{}, rc_hr{}, rc_coloc{}, rc_vol{};
    RECT rc_2d_cb{}, rc_3d_cb{}, rc_fv{}, rc_txy{}, rc_txz{}, rc_tyz{};
};

class FrameRenderCache {
public:
    struct Entry {
        uint64_t key = 0;
        uint64_t slot_tag = 0;
        int fw = 0;
        int fh = 0;
        uint64_t tick = 0;
        CachedFrameRcs rcs{};
        CachedDibSurface surf;
    };

    std::mutex mu;
    std::vector<Entry> entries;
    uint64_t clock_tick = 0;
    static constexpr size_t kMaxEntries = 64;

    static FrameRenderCache& instance() {
        static FrameRenderCache inst;
        return inst;
    }

    ~FrameRenderCache() {
        for (auto& e : entries) {
            e.surf.destroy(false);
        }
        entries.clear();
    }

    void clear() {
        std::lock_guard<std::mutex> lk(mu);
        entries.clear();
    }

    bool copy_and_draw_if_hit(
        uint64_t key, int fw, int fh,
        int dst_x, int dst_y, int cw, int ch, int src_x, int src_y,
        Gdiplus::Graphics& g, CachedFrameRcs& out_rcs
    ) {
        std::lock_guard<std::mutex> lk(mu);
        for (auto& e : entries) {
            if (e.key == key && e.fw == fw && e.fh == fh && e.surf.hdc) {
                e.tick = ++clock_tick;
                out_rcs = e.rcs;
                e.surf.blit_to(g, dst_x, dst_y, cw, ch, src_x, src_y, false);
                return true;
            }
        }
        return false;
    }

    CachedDibSurface take_reusable(uint64_t slot_tag, int fw, int fh) {
        std::lock_guard<std::mutex> lk(mu);
        size_t slot_cnt = 0;
        size_t oldest_slot_idx = entries.size();
        uint64_t oldest_slot_tick = UINT64_MAX;
        for (size_t i = 0; i < entries.size(); ++i) {
            const auto& e = entries[i];
            if (e.slot_tag == slot_tag) {
                ++slot_cnt;
                if (e.tick < oldest_slot_tick) {
                    oldest_slot_tick = e.tick;
                    oldest_slot_idx = i;
                }
            }
        }
        auto pop_entry = [&](size_t idx) -> CachedDibSurface {
            CachedDibSurface s = std::move(entries[idx].surf);
            if (idx + 1 < entries.size()) entries[idx] = std::move(entries.back());
            entries.pop_back();
            return s;
        };
        if (slot_cnt >= 2 && oldest_slot_idx < entries.size()) {
            CachedDibSurface s = pop_entry(oldest_slot_idx);
            if (s.w == fw && s.h == fh && s.hdc && s.hbmp) {
                return s;
            }
            s.destroy(true);
        }
        if (entries.size() >= kMaxEntries) {
            size_t best_i = entries.size();
            uint64_t best_t = UINT64_MAX;
            for (size_t i = 0; i < entries.size(); ++i) {
                const auto& e = entries[i];
                if (e.fw == fw && e.fh == fh && e.surf.hdc && e.surf.hbmp && e.tick < best_t) {
                    best_t = e.tick;
                    best_i = i;
                }
            }
            if (best_i < entries.size()) return pop_entry(best_i);
        }
        return CachedDibSurface{};
    }

    void store(uint64_t key, uint64_t slot_tag, int fw, int fh, const CachedFrameRcs& rcs, CachedDibSurface surf) {
        if (!surf.hdc) return;
        std::lock_guard<std::mutex> lk(mu);
        for (auto& e : entries) {
            if (e.key == key && e.fw == fw && e.fh == fh) {
                e.tick = ++clock_tick;
                e.slot_tag = slot_tag;
                e.rcs = rcs;
                e.surf = std::move(surf);
                return;
            }
        }
        if (entries.size() >= kMaxEntries) {
            auto oldest = std::min_element(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
                return a.tick < b.tick;
            });
            if (oldest != entries.end()) entries.erase(oldest);
        }
        Entry ne;
        ne.key = key;
        ne.slot_tag = slot_tag;
        ne.fw = fw;
        ne.fh = fh;
        ne.tick = ++clock_tick;
        ne.rcs = rcs;
        ne.surf = std::move(surf);
        entries.push_back(std::move(ne));
    }
};

inline uint64_t compute_frame_cache_key(
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    const StudyFrameItem& f,
    int fw,
    int fh,
    int log_w,
    int log_h,
    double zoom,
    int sel_override,
    bool qm_reserve,
    const wchar_t* title_ovr,
    uint64_t grid_res_hash,
    bool suppress_3d_cb = false
) noexcept {
    // Assumes ScopedFrameOverride is active on st so eff_* reflect f's overrides.
    uint64_t h = 14695981039346656037ULL;
    h = hash_u64(h, grid_res_hash);
    h = hash_u64(h, static_cast<uint64_t>(f.kind));
    h = hash_u64(h, static_cast<uint64_t>(f.study_submode));
    h = hash_u64(h, static_cast<uint64_t>(f.badge_num));
    h = hash_u64(h, static_cast<uint64_t>(fw));
    h = hash_u64(h, static_cast<uint64_t>(fh));
    h = hash_u64(h, static_cast<uint64_t>(log_w));
    h = hash_u64(h, static_cast<uint64_t>(log_h));
    h = hash_double(h, zoom);
    h = hash_u64(h, static_cast<uint64_t>(sel_override));
    h = hash_u64(h, qm_reserve ? 1ULL : 0ULL);
    h = hash_u64(h, static_cast<uint64_t>(st.layout_mode));
    h = hash_u64(h, st.frame_border ? 1ULL : 0ULL);
    h = hash_u64(h, st.frame_fill ? 1ULL : 0ULL);
    h = hash_u64(h, st.frame_title ? 1ULL : 0ULL);
    h = hash_u64(h, st.display_z_in_nm ? 1ULL : 0ULL);
    h = hash_u64(h, m11::i18n::IsEnglish() ? 1ULL : 0ULL);
    if (title_ovr && title_ovr[0]) h = hash_wstring(h, std::wstring(title_ovr));
    if (f.kind >= 0 && f.kind < 4) h = hash_wstring(h, st.vp_titles[f.kind]);

    const bool bench = (st.layout_mode == 3);
    if (bench) {
        h = hash_u64(h, static_cast<uint64_t>(st.applied_ops_snapshot.size()));
        if (!st.applied_ops_snapshot.empty()) h = hash_wstring(h, st.applied_ops_snapshot.back().label);
    }

    switch (f.kind) {
    case 0:
        h = hash_u64(h, static_cast<uint64_t>(eff_palette_idx(st)));
        h = hash_u64(h, eff_pal_invert(st) ? 1ULL : 0ULL);
        h = hash_u64(h, eff_contours_2d(st) ? 1ULL : 0ULL);
        h = hash_u64(h, eff_xy_marginals_2d(st) ? 1ULL : 0ULL);
        h = hash_colorbar_state(h, st.colorbar);
        h = hash_u64(h, st.colorbar_hist ? 1ULL : 0ULL);
        h = hash_u64(h, st.auto_robust_lut ? 1ULL : 0ULL);
        h = hash_u64(h, st.runtime_axis_active ? 1ULL : 0ULL);
        if (st.runtime_axis_active) {
            h = hash_double(h, st.runtime_axis_z_min);
            h = hash_double(h, st.runtime_axis_z_max);
            h = hash_u64(h, static_cast<uint64_t>(st.runtime_axis_xy_ticks));
        }
        h = hash_u64(h, st.cursor_active ? 1ULL : 0ULL);
        h = hash_double(h, st.cut_x0);
        h = hash_double(h, st.cut_y0);
        h = hash_double(h, st.cut_x1);
        h = hash_double(h, st.cut_y1);
        h = hash_double(h, st.cursor_norm_x);
        h = hash_double(h, st.cursor_norm_y);
        h = hash_u64(h, static_cast<uint64_t>(st.extra_cutlines.size()));
        for (const auto& cl : st.extra_cutlines) {
            h = hash_double(h, cl[0]); h = hash_double(h, cl[1]);
            h = hash_double(h, cl[2]); h = hash_double(h, cl[3]);
        }
        h = hash_u64(h, st.free_cutline_dragging ? 1ULL : 0ULL);
        if (st.free_cutline_dragging) {
            h = hash_double(h, st.free_drag_x0); h = hash_double(h, st.free_drag_y0);
            h = hash_double(h, st.free_drag_x1); h = hash_double(h, st.free_drag_y1);
        }
        h = hash_u64(h, static_cast<uint64_t>(st.caliper_mode));
        if (st.caliper_mode == 1) {
            h = hash_double(h, st.cal2d_x0); h = hash_double(h, st.cal2d_y0);
            h = hash_double(h, st.cal2d_x1); h = hash_double(h, st.cal2d_y1);
        }
        h = hash_u64(h, (st.show_2d_loupe || st.runtime_alt_loupe) ? 1ULL : 0ULL);
        h = hash_u64(h, st.show_2d_roi_stats ? 1ULL : 0ULL);
        if (st.show_2d_roi_stats) {
            h = hash_double(h, st.roi_nx0); h = hash_double(h, st.roi_ny0);
            h = hash_double(h, st.roi_nx1); h = hash_double(h, st.roi_ny1);
        }
        h = hash_u64(h, static_cast<uint64_t>(st.hovered_cb_handle));
        h = hash_u64(h, st.hovered_cb_zone ? 1ULL : 0ULL);
        break;
    case 1: {
        h = hash_u64(h, static_cast<uint64_t>(eff_palette_idx(st)));
        h = hash_u64(h, eff_pal_invert(st) ? 1ULL : 0ULL);
        h = hash_double(h, eff_z_amp(st));
        h = hash_u64(h, eff_wireframe(st) ? 1ULL : 0ULL);
        h = hash_u64(h, suppress_3d_cb ? 1ULL : 0ULL);
        h = hash_colorbar_state(h, st.colorbar);
        h = hash_u64(h, st.colorbar_hist ? 1ULL : 0ULL);
        h = hash_u64(h, st.auto_robust_lut ? 1ULL : 0ULL);
        h = hash_u64(h, st.ortho_3d ? 1ULL : 0ULL);
        h = hash_double(h, st.rot_yaw);
        h = hash_double(h, st.rot_pitch);
        h = hash_double(h, st.zoom_3d);
        h = hash_double(h, st.pan_3d_x);
        h = hash_double(h, st.pan_3d_y);
        h = hash_double(h, st.light_azim_deg);
        h = hash_double(h, st.light_elev_deg);
        h = hash_u64(h, st.show_light_orb ? 1ULL : 0ULL);
        h = hash_u64(h, st.cutaway_3d ? 1ULL : 0ULL);
        h = hash_u64(h, st.runtime_interactive_drag ? 1ULL : 0ULL);
        h = hash_u64(h, static_cast<uint64_t>(st.hovered_cb_handle));
        h = hash_u64(h, st.hovered_cb_zone ? 1ULL : 0ULL);
        h = hash_u64(h, st.runtime_axis_active ? 1ULL : 0ULL);
        if (st.runtime_axis_active) {
            h = hash_double(h, st.runtime_axis_z_min);
            h = hash_double(h, st.runtime_axis_z_max);
            h = hash_u64(h, static_cast<uint64_t>(st.runtime_axis_xy_ticks));
        }
        const bool show_curtain = (bench || st.cursor_active);
        h = hash_u64(h, show_curtain ? 1ULL : 0ULL);
        if (show_curtain) {
            h = hash_double(h, st.cut_x0); h = hash_double(h, st.cut_y0);
            h = hash_double(h, st.cut_x1); h = hash_double(h, st.cut_y1);
        }
        if (st.cutaway_3d) {
            const double cy_norm = (std::clamp)(st.cursor_active ? st.cursor_norm_y : 0.5 * (st.cut_y0 + st.cut_y1), 0.12, 0.88);
            h = hash_double(h, cy_norm);
        }
        h = hash_u64(h, st.coloc_overlay_3d ? 1ULL : 0ULL);
        if (st.coloc_overlay_3d && st.coloc_layer.active) {
            h = hash_u64(h, static_cast<uint64_t>(st.coloc_layer.rgb.size()));
            h = hash_double(h, st.coloc_layer.pearson_r);
        }
        break;
    }
    case 2:
        h = hash_u64(h, (st.band_p ? 1ULL : 0ULL) | (st.band_w ? 2ULL : 0ULL) | (st.band_r ? 4ULL : 0ULL));
        h = hash_u64(h, st.prof_zoom_enabled ? 1ULL : 0ULL);
        if (st.prof_zoom_enabled) {
            h = hash_double(h, st.prof_zoom_x0_um);
            h = hash_double(h, st.prof_zoom_x1_um);
        }
        h = hash_u64(h, static_cast<uint64_t>(st.caliper_mode));
        h = hash_double(h, st.cal_c1); h = hash_double(h, st.cal_c2);
        h = hash_double(h, st.step_a1); h = hash_double(h, st.step_a2);
        h = hash_double(h, st.step_b1); h = hash_double(h, st.step_b2);
        h = hash_double(h, st.arc_x[0]); h = hash_double(h, st.arc_x[1]); h = hash_double(h, st.arc_x[2]);
        h = hash_u64(h, st.has_ref_profile ? 1ULL : 0ULL);
        if (st.has_ref_profile) {
            h = hash_u64(h, static_cast<uint64_t>(st.ref_profile_y.size()));
            h = hash_double(h, st.ref_mean_z);
            h = hash_double(h, st.ref_ra_um);
        }
        h = hash_u64(h, st.cursor_active ? 1ULL : 0ULL);
        if (st.cursor_active) {
            h = hash_double(h, st.cursor_norm_x);
            h = hash_double(h, st.cursor_norm_y);
        }
        h = hash_double(h, st.cut_x0); h = hash_double(h, st.cut_y0);
        h = hash_double(h, st.cut_x1); h = hash_double(h, st.cut_y1);
        h = hash_u64(h, static_cast<uint64_t>(st.extra_cutlines.size()));
        for (const auto& cl : st.extra_cutlines) {
            h = hash_double(h, cl[0]); h = hash_double(h, cl[1]);
            h = hash_double(h, cl[2]); h = hash_double(h, cl[3]);
        }
        h = hash_double(h, st.step_x1);
        h = hash_double(h, st.step_x2);
        h = hash_u64(h, st.runtime_axis_active ? 1ULL : 0ULL);
        if (st.runtime_axis_active) {
            h = hash_double(h, st.runtime_axis_z_min);
            h = hash_double(h, st.runtime_axis_z_max);
            h = hash_u64(h, static_cast<uint64_t>(st.runtime_axis_xy_ticks));
        }
        break;
    case 10:
        h = hash_u64(h, st.tol_enabled ? 1ULL : 0ULL);
        if (st.tol_enabled) {
            h = hash_u64(h, static_cast<uint64_t>(st.tol_param_idx));
            h = hash_double(h, st.tol_min);
            h = hash_double(h, st.tol_max);
        }
        h = hash_u64(h, static_cast<uint64_t>(st.custom_vars_snapshot.size()));
        for (const auto& cv : st.custom_vars_snapshot) {
            h = hash_wstring(h, cv.name);
            h = hash_double(h, cv.value);
        }
        break;
    case 12:
        h = hash_u64(h, static_cast<uint64_t>(st.applied_ops_snapshot.size()));
        for (const auto& op : st.applied_ops_snapshot) {
            h = hash_wstring(h, op.label);
            h = hash_u64(h, op.enabled ? 1ULL : 0ULL);
        }
        break;
    case 13:
        h = hash_double(h, st.vol_smr1_pct);
        h = hash_double(h, st.vol_smr2_pct);
        break;
    case 15:
        h = hash_u64(h, static_cast<uint64_t>(eff_palette_idx(st)));
        h = hash_u64(h, static_cast<uint64_t>(st.hyper_cube.band_lo));
        h = hash_u64(h, static_cast<uint64_t>(st.hyper_cube.nx));
        h = hash_u64(h, static_cast<uint64_t>(st.hyper_cube.nl));
        h = hash_double(h, st.hyper_cube.cursor_x);
        h = hash_double(h, st.hyper_cube.cursor_y);
        break;
    case 16:
        h = hash_u64(h, st.coloc_layer.active ? 1ULL : 0ULL);
        h = hash_double(h, st.coloc_layer.wipe_x);
        h = hash_u64(h, st.coloc_layer.wipe_mode ? 1ULL : 0ULL);
        h = hash_double(h, st.coloc_layer.alpha);
        h = hash_double(h, st.coloc_layer.pearson_r);
        break;
    case 17:
        h = hash_u64(h, st.batch_spc.active ? 1ULL : 0ULL);
        h = hash_u64(h, static_cast<uint64_t>(st.batch_spc.param_idx));
        h = hash_double(h, st.batch_spc.mean);
        h = hash_double(h, st.batch_spc.lcl);
        h = hash_double(h, st.batch_spc.ucl);
        break;
    case 19:
    case 23:
        h = hash_double(h, st.rot_yaw);
        h = hash_double(h, st.rot_pitch);
        h = hash_double(h, st.zoom_3d);
        h = hash_double(h, st.shell_yaw);
        h = hash_double(h, st.shell_pitch);
        h = hash_double(h, st.shell_zoom);
        h = hash_u64(h, st.runtime_interactive_drag ? 1ULL : 0ULL);
        h = hash_u64(h, static_cast<uint64_t>(eff_palette_idx(st)));
        h = hash_double(h, res.shell_cad_study.rms_dev_um);
        break;
    case 21:
        h = hash_double(h, res.motif_study.r_um);
        h = hash_double(h, res.motif_study.ar_um);
        break;
    case 22:
        h = hash_double(h, res.cd_trench_study.top_cd_um);
        h = hash_double(h, res.cd_trench_study.depth_um);
        break;
    case 24:
        h = hash_u64(h, static_cast<uint64_t>(st.sem_color_cfg.preset_idx));
        h = hash_u64(h, static_cast<uint64_t>(st.sem_color_cfg.num_phases));
        for (int pi = 0; pi < 5; ++pi) h = hash_u64(h, static_cast<uint64_t>(st.sem_color_cfg.phase_colors[pi]));
        break;
    case 25:
        h = hash_u64(h, static_cast<uint64_t>(st.afm_force_cfg.model_type));
        h = hash_double(h, st.afm_force_cfg.spring_k_n_per_m);
        h = hash_double(h, st.afm_force_cfg.tip_radius_nm);
        h = hash_u64(h, static_cast<uint64_t>(st.afm_force_cfg.curve_index));
        break;
    case 26:
        h = hash_double(h, st.fiber_cfg.threshold_pct);
        h = hash_u64(h, st.fiber_cfg.invert_dark_fibers ? 1ULL : 0ULL);
        h = hash_u64(h, st.fiber_cfg.auto_otsu ? 1ULL : 0ULL);
        break;
    case 27:
        h = hash_u64(h, static_cast<uint64_t>(st.thickness_cfg.source_mode));
        h = hash_double(h, st.thickness_cfg.nominal_thickness_um);
        h = hash_double(h, st.thickness_cfg.band_y_upper);
        h = hash_double(h, st.thickness_cfg.band_y_lower);
        break;
    case 28:
        h = hash_u64(h, static_cast<uint64_t>(st.force_vol_cfg.sel_ix));
        h = hash_u64(h, static_cast<uint64_t>(st.force_vol_cfg.sel_iy));
        h = hash_u64(h, static_cast<uint64_t>(st.force_vol_cfg.model_type));
        break;
    case 29:
        h = hash_u64(h, static_cast<uint64_t>(st.tomo_cfg.active_channel));
        h = hash_u64(h, static_cast<uint64_t>(st.tomo_cfg.slice_x));
        h = hash_u64(h, static_cast<uint64_t>(st.tomo_cfg.slice_y));
        h = hash_u64(h, static_cast<uint64_t>(st.tomo_cfg.slice_z));
        h = hash_u64(h, st.tomo_cfg.mip_composite ? 1ULL : 0ULL);
        break;
    default:
        h = hash_u64(h, static_cast<uint64_t>(eff_palette_idx(st)));
        h = hash_u64(h, static_cast<uint64_t>(st.study_mode));
        h = hash_double(h, res.part_study.threshold_pct);
        h = hash_u64(h, res.part_study.pore_mode ? 1ULL : 0ULL);
        h = hash_double(h, res.abbott_study.sk);
        h = hash_double(h, res.psd_study.dominant_wl_um);
        break;
    }
    return h;
}

} // namespace detail

/// Clears all runtime GDI/GDI+ caches safely before GdiplusShutdown / ExitInstance.
inline void ClearRuntimeGdiplusCaches() {
    detail::FrameRenderCache::instance().clear();
    detail::Base2DCache::instance().clear();
    detail::SheetBaseCache::instance().clear();
    detail::LoupeSurfaceCache::instance().clear();
    detail::PersistentMemDC::instance().clear();
    m11::font_pool::ClearFontCache();
}

// ============================================================================
// 9. Unified Offscreen / Print A4 Document Composite Renderer
// ============================================================================

inline void render_a4_document_composite(
    Gdiplus::Graphics& g,
    int W,
    int H,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    bool include_scrollbars = false,
    bool pure_sheet_export = false
) {
    struct ScopedExportFlag {
        const CanvasViewState& st_ref;
        bool prev_val;
        bool prev_tls;
        ScopedExportFlag(const CanvasViewState& s, bool act) noexcept
            : st_ref(s), prev_val(s.runtime_export_active), prev_tls(detail::g_exporting_render_active) {
            st_ref.runtime_export_active = act;
            detail::g_exporting_render_active = act;
        }
        ~ScopedExportFlag() {
            st_ref.runtime_export_active = prev_val;
            detail::g_exporting_render_active = prev_tls;
        }
    } export_guard(st, pure_sheet_export || st.for_export);

    const bool exporting = detail::is_exporting(st);
    const A4SheetMetrics m = compute_a4_metrics(W, H, st, include_scrollbars && !pure_sheet_export, pure_sheet_export);
    st.last_a4_metrics = m;
    st.a4_2d_plot_rc = RECT{0, 0, 0, 0};
    st.a4_2d_colorbar_rc = RECT{0, 0, 0, 0};
    st.a4_prof_plot_rc = RECT{0, 0, 0, 0};
    st.a4_prof_zoom_btn_rc = RECT{0, 0, 0, 0};
    st.a4_light_orb_rc = RECT{0, 0, 0, 0};
    st.a4_3d_plot_rc = RECT{0, 0, 0, 0};
    st.a4_3d_colorbar_rc = RECT{0, 0, 0, 0};
    st.a4_hyper_left_rc = RECT{0, 0, 0, 0};
    st.a4_hyper_right_rc = RECT{0, 0, 0, 0};
    st.a4_coloc_plot_rc = RECT{0, 0, 0, 0};
    st.a4_vol_plot_rc = RECT{0, 0, 0, 0};
    st.a4_fv_map_rc = RECT{0, 0, 0, 0};
    st.a4_tomo_xy_rc = RECT{0, 0, 0, 0};
    st.a4_tomo_xz_rc = RECT{0, 0, 0, 0};
    st.a4_tomo_yz_rc = RECT{0, 0, 0, 0};

    detail::render_doc_sheets_base(g, m, st, grid, pure_sheet_export);

    const int avail_w = (std::max)(1, m.view_w - m.sb_size);
    const int avail_h = (std::max)(1, m.view_h - m.sb_size);
    const double z = (std::clamp)(st.page_zoom, 0.25, 4.0);
    const int page_gap = 24;
    const int page_count = (!pure_sheet_export && st.continuous_pages && st.pages.size() > 1) ? static_cast<int>(st.pages.size()) : 1;
    const int active_idx = (!pure_sheet_export && st.continuous_pages && st.pages.size() > 1) ? (std::clamp)(st.current_page, 0, page_count - 1) : 0;
    const int active_sheet_y = m.sheet_y + active_idx * (m.sheet_h + page_gap);
    const uint64_t grid_res_hash = exporting ? 0ULL : detail::compute_grid_res_hash(grid, res, st.grid_revision);
    bool page_has_2d = false;
    if (!st.fullscreen_frame) {
        for (const auto& fr : st.frames) {
            if (fr.visible && fr.kind == 0) { page_has_2d = true; break; }
        }
    }
    const bool suppress_3d_cb = (!st.fullscreen_frame && page_has_2d) || (st.layout_mode == 3);

    auto draw_study_frame = [&](const StudyFrameItem& f, int idx, const RECT& frc) {
        const int fw = frc.right - frc.left;
        const int fh = frc.bottom - frc.top;
        if (fw <= 4 || fh <= 4) return;
        const int log_w = (std::max)(40, static_cast<int>(std::lround(static_cast<double>(fw) / z)));
        const int log_h = (std::max)(40, static_cast<int>(std::lround(static_cast<double>(fh) / z)));
        const bool is_bench = (st.layout_mode == 3);
        const bool is_sel = !exporting && (is_bench
                          ? (f.selected || idx == st.hovered_frame_idx)
                          : (f.selected || idx == st.active_frame_idx));
        const bool bench_hover_overlay = (!exporting && is_bench && !f.selected && idx == st.hovered_frame_idx);
        const int sel_override = exporting ? -1 : ((is_bench ? f.selected : is_sel) ? f.kind : -1);
        const wchar_t* title_ovr = f.custom_title.empty() ? nullptr : f.custom_title.c_str();

        const double a4_ox = static_cast<double>(frc.left - m.sheet_x) / z;
        const double a4_oy = static_cast<double>(frc.top - active_sheet_y) / z;
        auto store_a4_rc = [&](const RECT& local_rc, RECT& dst) {
            if (local_rc.right > local_rc.left && local_rc.bottom > local_rc.top) {
                dst = RECT{
                    static_cast<LONG>(std::lround(a4_ox + static_cast<double>(local_rc.left))),
                    static_cast<LONG>(std::lround(a4_oy + static_cast<double>(local_rc.top))),
                    static_cast<LONG>(std::lround(a4_ox + static_cast<double>(local_rc.right))),
                    static_cast<LONG>(std::lround(a4_oy + static_cast<double>(local_rc.bottom)))
                };
            }
        };

        const bool show_quick_max = (!exporting && log_w >= 110 && log_h >= 50 &&
                                     (idx == st.hovered_frame_idx || idx == st.hovered_quick_max_frame_idx));
        const bool inline_hdr_qm = (st.frame_title && st.layout_mode != 3);
        detail::CachedFrameRcs rcs{};

        const int cx0 = (std::max)(0, static_cast<int>(frc.left));
        const int cy0 = (std::max)(0, static_cast<int>(frc.top));
        const int cx1 = (std::min)(avail_w, static_cast<int>(frc.right));
        const int cy1 = (std::min)(avail_h, static_cast<int>(frc.bottom));
        const int cw = cx1 - cx0;
        const int ch = cy1 - cy0;

        if (exporting) {
            Gdiplus::GraphicsState saved = g.Save();
            g.SetClip(Gdiplus::Rect(0, 0, avail_w, avail_h));
            g.IntersectClip(Gdiplus::Rect(frc.left, frc.top, fw, fh));
            g.TranslateTransform(static_cast<Gdiplus::REAL>(frc.left), static_cast<Gdiplus::REAL>(frc.top));
            g.ScaleTransform(static_cast<Gdiplus::REAL>(z), static_cast<Gdiplus::REAL>(z));
            detail::dispatch_study_frame(
                g, log_w, log_h, st, grid, res, f, sel_override, title_ovr,
                &rcs.rc_2d, &rcs.rc_3d, &rcs.rc_orb, &rcs.rc_prof, &rcs.rc_zbtn, &rcs.rc_hl, &rcs.rc_hr,
                &rcs.rc_coloc, &rcs.rc_vol, &rcs.rc_2d_cb, &rcs.rc_3d_cb, &rcs.rc_fv, &rcs.rc_txy, &rcs.rc_txz, &rcs.rc_tyz,
                suppress_3d_cb, true
            );
            g.Restore(saved);
            detail::g_active_target_gdiplus_dirty = true;
        } else if (cw > 0 && ch > 0) {
            uint64_t fkey = 0;
            {
                detail::ScopedFrameOverride ovr_guard(st, f);
                fkey = detail::compute_frame_cache_key(
                    st, grid, res, f, fw, fh, log_w, log_h, z, sel_override,
                    show_quick_max && inline_hdr_qm, title_ovr, grid_res_hash, suppress_3d_cb
                );
            }

            const bool use_direct_bitblt = (detail::g_active_target_hdc != nullptr) && (std::abs(detail::g_active_target_scale - 1.0) < 1e-4);
            Gdiplus::GraphicsState saved = 0;
            if (!use_direct_bitblt) {
                saved = g.Save();
                g.SetClip(Gdiplus::Rect(0, 0, avail_w, avail_h));
                g.IntersectClip(Gdiplus::Rect(frc.left, frc.top, fw, fh));
            }

            if (!detail::FrameRenderCache::instance().copy_and_draw_if_hit(
                    fkey, fw, fh, cx0, cy0, cw, ch, cx0 - frc.left, cy0 - frc.top, g, rcs)) {
                const uint64_t slot_tag = (static_cast<uint64_t>(idx) << 16) | static_cast<uint32_t>(f.kind);
                detail::CachedDibSurface surf = detail::FrameRenderCache::instance().take_reusable(slot_tag, fw, fh);
                const bool surf_ok = (surf.hdc && surf.w == fw && surf.h == fh) || surf.create(fw, fh);
                if (surf_ok) {
                    {
                        Gdiplus::Graphics fg(surf.hdc);
                        fg.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                        fg.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
                        fg.ScaleTransform(static_cast<Gdiplus::REAL>(z), static_cast<Gdiplus::REAL>(z));
                        detail::ScopedActiveTargetHdc fg_tgt(surf.hdc, false, z);
                        detail::ScopedQuickMaxHeaderReserve qm_guard(show_quick_max && inline_hdr_qm);
                        detail::dispatch_study_frame(
                            fg, log_w, log_h, st, grid, res, f, sel_override, title_ovr,
                            &rcs.rc_2d, &rcs.rc_3d, &rcs.rc_orb, &rcs.rc_prof, &rcs.rc_zbtn, &rcs.rc_hl, &rcs.rc_hr,
                            &rcs.rc_coloc, &rcs.rc_vol, &rcs.rc_2d_cb, &rcs.rc_3d_cb, &rcs.rc_fv, &rcs.rc_txy, &rcs.rc_txz, &rcs.rc_tyz,
                            suppress_3d_cb, true
                        );
                    }
                    surf.blit_to(g, cx0, cy0, cw, ch, cx0 - frc.left, cy0 - frc.top, false);
                    detail::FrameRenderCache::instance().store(fkey, slot_tag, fw, fh, rcs, std::move(surf));
                } else {
                    if (use_direct_bitblt) {
                        saved = g.Save();
                        g.SetClip(Gdiplus::Rect(0, 0, avail_w, avail_h));
                        g.IntersectClip(Gdiplus::Rect(frc.left, frc.top, fw, fh));
                    }
                    g.TranslateTransform(static_cast<Gdiplus::REAL>(frc.left), static_cast<Gdiplus::REAL>(frc.top));
                    g.ScaleTransform(static_cast<Gdiplus::REAL>(z), static_cast<Gdiplus::REAL>(z));
                    detail::ScopedQuickMaxHeaderReserve qm_guard(show_quick_max && inline_hdr_qm);
                    detail::dispatch_study_frame(
                        g, log_w, log_h, st, grid, res, f, sel_override, title_ovr,
                        &rcs.rc_2d, &rcs.rc_3d, &rcs.rc_orb, &rcs.rc_prof, &rcs.rc_zbtn, &rcs.rc_hl, &rcs.rc_hr,
                        &rcs.rc_coloc, &rcs.rc_vol, &rcs.rc_2d_cb, &rcs.rc_3d_cb, &rcs.rc_fv, &rcs.rc_txy, &rcs.rc_txz, &rcs.rc_tyz,
                        suppress_3d_cb, true
                    );
                    if (use_direct_bitblt) g.Restore(saved);
                    detail::g_active_target_gdiplus_dirty = true;
                }
            }

            const bool show_orb_overlay = (!exporting && f.kind == 1 && st.show_light_orb &&
                                           (idx == st.hovered_frame_idx || st.runtime_interactive_drag) &&
                                           (rcs.rc_3d.right - rcs.rc_3d.left >= 140) &&
                                           (rcs.rc_3d.bottom - rcs.rc_3d.top >= 110));
            const bool show_prof_zoom_overlay = (!exporting && f.kind == 2 && !st.prof_zoom_enabled &&
                                                 idx == st.hovered_frame_idx &&
                                                 (rcs.rc_zbtn.right > rcs.rc_zbtn.left));
            if (!show_orb_overlay) rcs.rc_orb = RECT{0, 0, 0, 0};

            if (bench_hover_overlay || show_quick_max || show_orb_overlay || show_prof_zoom_overlay) {
                Gdiplus::GraphicsState ov_saved = use_direct_bitblt ? g.Save() : 0;
                if (use_direct_bitblt) {
                    g.SetClip(Gdiplus::Rect(cx0, cy0, cw, ch));
                }
                g.TranslateTransform(static_cast<Gdiplus::REAL>(frc.left), static_cast<Gdiplus::REAL>(frc.top));
                g.ScaleTransform(static_cast<Gdiplus::REAL>(z), static_cast<Gdiplus::REAL>(z));
                if (show_orb_overlay) {
                    const Gdiplus::RectF gl_rf(
                        static_cast<Gdiplus::REAL>(rcs.rc_3d.left),
                        static_cast<Gdiplus::REAL>(rcs.rc_3d.top),
                        static_cast<Gdiplus::REAL>(rcs.rc_3d.right - rcs.rc_3d.left),
                        static_cast<Gdiplus::REAL>(rcs.rc_3d.bottom - rcs.rc_3d.top)
                    );
                    Gdiplus::RectF orb_rf{};
                    m11::gl::detail::draw_light_orb_widget(g, gl_rf, st.light_azim_deg, st.light_elev_deg, &orb_rf);
                    rcs.rc_orb = RECT{
                        static_cast<LONG>(std::lround(orb_rf.X)),
                        static_cast<LONG>(std::lround(orb_rf.Y)),
                        static_cast<LONG>(std::lround(orb_rf.GetRight())),
                        static_cast<LONG>(std::lround(orb_rf.GetBottom()))
                    };
                }
                if (show_prof_zoom_overlay) {
                    detail::draw_profile_zoom_btn(
                        g,
                        static_cast<int>(rcs.rc_zbtn.left),
                        static_cast<int>(rcs.rc_zbtn.top),
                        static_cast<int>(rcs.rc_zbtn.right - rcs.rc_zbtn.left),
                        false
                    );
                }
                if (bench_hover_overlay) {
                    draw_reserve_selection_chrome(g, log_w, log_h, f.kind, f.kind, f.badge_num, st.frame_border, true, false);
                }
                if (show_quick_max) {
                    detail::draw_frame_quick_max_btn(g, log_w, log_h, inline_hdr_qm, st.fullscreen_frame, st.hovered_quick_max_frame_idx == idx);
                }
                if (use_direct_bitblt) g.Restore(ov_saved);
                detail::g_active_target_gdiplus_dirty = true;
            }
            if (!use_direct_bitblt) g.Restore(saved);
        }

        store_a4_rc(rcs.rc_2d, st.a4_2d_plot_rc);
        store_a4_rc(rcs.rc_2d_cb, st.a4_2d_colorbar_rc);
        store_a4_rc(rcs.rc_3d, st.a4_3d_plot_rc);
        store_a4_rc(rcs.rc_3d_cb, st.a4_3d_colorbar_rc);
        store_a4_rc(rcs.rc_orb, st.a4_light_orb_rc);
        store_a4_rc(rcs.rc_prof, st.a4_prof_plot_rc);
        store_a4_rc(rcs.rc_zbtn, st.a4_prof_zoom_btn_rc);
        store_a4_rc(rcs.rc_hl, st.a4_hyper_left_rc);
        store_a4_rc(rcs.rc_hr, st.a4_hyper_right_rc);
        store_a4_rc(rcs.rc_coloc, st.a4_coloc_plot_rc);
        store_a4_rc(rcs.rc_vol, st.a4_vol_plot_rc);
        store_a4_rc(rcs.rc_fv, st.a4_fv_map_rc);
        store_a4_rc(rcs.rc_txy, st.a4_tomo_xy_rc);
        store_a4_rc(rcs.rc_txz, st.a4_tomo_xz_rc);
        store_a4_rc(rcs.rc_tyz, st.a4_tomo_yz_rc);
    };

    if (st.fullscreen_frame && !st.frames.empty()) {
        int act = (st.active_frame_idx >= 0 && st.active_frame_idx < static_cast<int>(st.frames.size()))
                ? st.active_frame_idx : 0;
        const auto& f = st.frames[static_cast<size_t>(act)];
        if (f.visible) {
            const RECT full_rc{m.inner_x, m.inner_y, m.inner_x + m.inner_w, m.inner_y + m.inner_h};
            draw_study_frame(f, act, full_rc);
        }
    } else {
        int multi_sel_cnt = 0;
        for (const auto& f : st.frames) {
            if (f.visible && f.selected) ++multi_sel_cnt;
        }
        for (size_t i = 0; i < st.frames.size(); ++i) {
            const auto& f = st.frames[i];
            if (!f.visible) continue;
            const RECT frc = frame_pixel_rect(m, f);
            draw_study_frame(f, static_cast<int>(i), frc);
        }
        // Stage 32C: Multi-selected study frames cyan dashed outline (#00ACC1, UI-only)
        if (!exporting && multi_sel_cnt >= 2) {
            Gdiplus::GraphicsState ms_cs = g.Save();
            g.SetClip(Gdiplus::Rect(0, 0, avail_w, avail_h), Gdiplus::CombineModeReplace);
            Gdiplus::Pen p_msel(Gdiplus::Color(245, 0, 172, 193), 1.6f); // #00ACC1
            p_msel.SetDashStyle(Gdiplus::DashStyleDash);
            Gdiplus::SolidBrush br_msel(Gdiplus::Color(245, 0, 172, 193));
            for (const auto& f : st.frames) {
                if (!f.visible || !f.selected) continue;
                const RECT frc = frame_pixel_rect(m, f);
                const Gdiplus::REAL fx = static_cast<Gdiplus::REAL>(frc.left) + 1.0f;
                const Gdiplus::REAL fy = static_cast<Gdiplus::REAL>(frc.top) + 1.0f;
                const Gdiplus::REAL fw = (std::max)(6.0f, static_cast<Gdiplus::REAL>(frc.right - frc.left) - 2.0f);
                const Gdiplus::REAL fh = (std::max)(6.0f, static_cast<Gdiplus::REAL>(frc.bottom - frc.top) - 2.0f);
                g.DrawRectangle(&p_msel, fx, fy, fw, fh);
                g.FillRectangle(&br_msel, fx - 1.5f, fy - 1.5f, 4.0f, 4.0f);
                g.FillRectangle(&br_msel, fx + fw - 2.5f, fy - 1.5f, 4.0f, 4.0f);
                g.FillRectangle(&br_msel, fx - 1.5f, fy + fh - 2.5f, 4.0f, 4.0f);
                g.FillRectangle(&br_msel, fx + fw - 2.5f, fy + fh - 2.5f, 4.0f, 4.0f);
            }
            g.Restore(ms_cs);
        }
    }

    // Foreground annotations (Tab 1 "插图") ALWAYS drawn ON TOP of all study frames, unclipped by any frame bounds
    if (!st.annotations.empty()) {
        Gdiplus::GraphicsState ann_clip = g.Save();
        const Gdiplus::Rect sheet_clip = pure_sheet_export
            ? Gdiplus::Rect(m.sheet_x, m.sheet_y, m.sheet_w, m.sheet_h)
            : Gdiplus::Rect(0, 0, avail_w, avail_h);
        g.SetClip(sheet_clip, Gdiplus::CombineModeReplace);
        render_annotations(g, m, st);
        g.Restore(ann_clip);
        detail::g_active_target_gdiplus_dirty = true;
    }

    // Stage 25C: Smart Snap Alignment Guides during frame drag/resize (UI-only, never exported)
    if (!exporting && (!st.snap_guides_v.empty() || !st.snap_guides_h.empty())) {
        const int avail_w = (std::max)(1, m.view_w - m.sb_size);
        const int avail_h = (std::max)(1, m.view_h - m.sb_size);
        Gdiplus::GraphicsState gcs = g.Save();
        g.SetClip(Gdiplus::Rect(0, 0, avail_w, avail_h));
        auto is_page_guide = [](float nv) noexcept {
            return (std::abs(nv - 0.5f) <= 0.005f) || (nv <= 0.02f) || (nv >= 0.98f);
        };
        auto draw_tick = [&](float px, float py, Gdiplus::Color col) {
            Gdiplus::SolidBrush br_t(col);
            const Gdiplus::PointF dia[4] = {
                {px, py - 3.0f}, {px + 3.0f, py}, {px, py + 3.0f}, {px - 3.0f, py}
            };
            g.FillPolygon(&br_t, dia, 4);
        };
        const float ix0 = static_cast<float>(m.inner_x);
        const float iy0 = static_cast<float>(m.inner_y);
        const float iw = static_cast<float>(m.inner_w);
        const float ih = static_cast<float>(m.inner_h);
        for (float nv : st.snap_guides_v) {
            if (!std::isfinite(nv)) continue;
            const float gx = ix0 + nv * iw;
            const Gdiplus::Color col = is_page_guide(nv)
                ? Gdiplus::Color(235, 216, 27, 96)   // Magenta #D81B60 for center/margin
                : Gdiplus::Color(235, 0, 172, 193);  // Cyan #00ACC1 for frame alignment
            Gdiplus::Pen pg(col, 1.0f);
            pg.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&pg, gx, iy0, gx, iy0 + ih);
            draw_tick(gx, iy0, col);
            draw_tick(gx, iy0 + ih, col);
        }
        for (float nh : st.snap_guides_h) {
            if (!std::isfinite(nh)) continue;
            const float gy = iy0 + nh * ih;
            const Gdiplus::Color col = is_page_guide(nh)
                ? Gdiplus::Color(235, 216, 27, 96)
                : Gdiplus::Color(235, 0, 172, 193);
            Gdiplus::Pen pg(col, 1.0f);
            pg.SetDashStyle(Gdiplus::DashStyleDash);
            g.DrawLine(&pg, ix0, gy, ix0 + iw, gy);
            draw_tick(ix0, gy, col);
            draw_tick(ix0 + iw, gy, col);
        }
        g.Restore(gcs);
    }

    if (include_scrollbars && !pure_sheet_export && !exporting) {
        detail::draw_scrollbars(g, m);
    }
}

namespace detail {

inline bool sample_monotonic_curve(
    const std::vector<double>& xs,
    const std::vector<double>& ys,
    double xq,
    double& out_y
) {
    const size_t n = (std::min)(xs.size(), ys.size());
    if (n == 0) return false;
    if (n == 1 || xq <= xs.front()) {
        if (!std::isfinite(ys.front())) return false;
        out_y = ys.front();
        return true;
    }
    if (xq >= xs[n - 1]) {
        if (!std::isfinite(ys[n - 1])) return false;
        out_y = ys[n - 1];
        return true;
    }
    auto it = std::lower_bound(xs.begin(), xs.begin() + static_cast<std::ptrdiff_t>(n), xq);
    size_t hi = static_cast<size_t>(it - xs.begin());
    if (hi == 0) hi = 1;
    size_t lo = hi - 1;
    const double dx = xs[hi] - xs[lo];
    const double t = (std::abs(dx) > 1e-12) ? (std::clamp)((xq - xs[lo]) / dx, 0.0, 1.0) : 0.0;
    const double y0 = ys[lo], y1 = ys[hi];
    if (!std::isfinite(y0) || !std::isfinite(y1)) {
        out_y = std::isfinite(y0) ? y0 : y1;
        return std::isfinite(out_y);
    }
    out_y = y0 + t * (y1 - y0);
    return true;
}

inline bool sample_profile_centered(
    const std::vector<double>& xs,
    const std::vector<double>& ys,
    double xq,
    double& out_dz
) {
    double raw_y = 0.0;
    if (!sample_monotonic_curve(xs, ys, xq, raw_y)) return false;
    double mean = 0.0;
    int vcnt = 0;
    for (double v : ys) {
        if (std::isfinite(v)) {
            mean += v;
            ++vcnt;
        }
    }
    if (vcnt > 0) mean /= static_cast<double>(vcnt);
    out_dz = raw_y - mean;
    return std::isfinite(out_dz);
}

} // namespace detail

/// Computes formatted physical coordinates when `clientPt` hovers inside a study plot
/// (`kind == 2` Profile, `kind == 3` Abbott/PSD, `kind == 4` PSD, `kind == 9` Histogram,
/// `kind == 25` AFM Force Curve). Returns `true` and fills `outText` on hit.
inline bool FormatChartHoverReadout(
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    const A4SheetMetrics& m,
    POINT clientPt,
    bool english,
    std::wstring& outText
) {
    (void)grid;
    outText.clear();
    if (st.frames.empty()) return false;

    const StudyFrameItem* hit_frame = nullptr;
    RECT frc{};
    if (st.fullscreen_frame) {
        const int act = (st.active_frame_idx >= 0 && st.active_frame_idx < static_cast<int>(st.frames.size()))
            ? st.active_frame_idx : 0;
        const auto& f = st.frames[static_cast<size_t>(act)];
        if (f.visible) {
            const RECT cand{m.inner_x, m.inner_y, m.inner_x + m.inner_w, m.inner_y + m.inner_h};
            if (::PtInRect(&cand, clientPt)) {
                hit_frame = &f;
                frc = cand;
            }
        }
    } else {
        for (size_t i = st.frames.size(); i-- > 0;) {
            const auto& f = st.frames[i];
            if (!f.visible) continue;
            const RECT cand = frame_pixel_rect(m, f);
            if (::PtInRect(&cand, clientPt)) {
                hit_frame = &f;
                frc = cand;
                break;
            }
        }
    }
    if (!hit_frame) return false;

    const int fw = frc.right - frc.left;
    const int fh = frc.bottom - frc.top;
    if (fw <= 4 || fh <= 4) return false;
    const double z = (std::clamp)(st.page_zoom, 0.25, 4.0);
    const int log_w = (std::max)(40, static_cast<int>(std::lround(static_cast<double>(fw) / z)));
    const int log_h = (std::max)(40, static_cast<int>(std::lround(static_cast<double>(fh) / z)));
    const double lx = static_cast<double>(clientPt.x - frc.left) / z;
    const double ly = static_cast<double>(clientPt.y - frc.top) / z;

    const int eff_kind = (hit_frame->kind == 3 && hit_frame->study_submode == 1) ? 4 : hit_frame->kind;
    wchar_t buf[160]{};

    if (eff_kind == 2) {
        const auto& ps = res.prof_study;
        if (ps.x_um.size() < 2) return false;
        const bool bench = (st.layout_mode == 3);
        const double xmax = (std::max)(ps.x_um.back(), 1e-9);
        if (bench) {
            const int padL = 48, padR = 46, padT = 38, padB = 34;
            const int pW = (std::max)(20, log_w - padL - padR);
            const int pH = (std::max)(20, log_h - padT - padB);
            if (lx < padL || lx > padL + pW || ly < padT || ly > padT + pH) return false;
            const double x_lo = st.prof_zoom_enabled ? (std::clamp)(st.prof_zoom_x0_um, 0.0, xmax) : 0.0;
            const double x_hi = st.prof_zoom_enabled ? (std::clamp)(st.prof_zoom_x1_um, x_lo + 1e-6, xmax) : xmax;
            const double u = (std::clamp)((lx - padL) / static_cast<double>(pW), 0.0, 1.0);
            const double x_um = x_lo + u * (x_hi - x_lo);
            double dz_um = 0.0;
            if (!detail::sample_profile_centered(ps.x_um, ps.primary, x_um, dz_um)) return false;
            std::swprintf(buf, 160, english ? L"Profile: X=%.1f µm, Z=%ls µm" : L"剖面: X=%.1f µm, Z=%ls µm",
                          x_um, fmt_sig4(dz_um).c_str());
            outText = buf;
            return true;
        }
        const int padL = 66, padR = 16, padT = 50, footerH = 20, bottomClear = 4;
        const int availH = (std::max)(48, log_h - padT - bottomClear - footerH);
        const int pW = (std::max)(20, log_w - padL - padR);
        if (lx < padL || lx > padL + pW || ly < padT || ly > padT + availH) return false;
        const std::vector<double>* tracks[3]{};
        int nt = 0;
        if (st.band_p && !ps.primary.empty())   tracks[nt++] = &ps.primary;
        if (st.band_w && !ps.waviness.empty())  tracks[nt++] = &ps.waviness;
        if (st.band_r && !ps.roughness.empty()) tracks[nt++] = &ps.roughness;
        if (nt == 0) {
            if (ps.primary.empty()) return false;
            tracks[nt++] = &ps.primary;
        }
        const int gap = (availH >= 130) ? 10 : 6;
        const int trackH = (std::max)(18, (availH - gap * (nt - 1)) / nt);
        int hit_t = -1;
        for (int t = 0; t < nt; ++t) {
            const int tTop = padT + t * (trackH + gap);
            if (ly >= tTop && ly <= tTop + trackH) { hit_t = t; break; }
        }
        if (hit_t < 0) return false;
        const double u = (std::clamp)((lx - padL) / static_cast<double>(pW), 0.0, 1.0);
        const double x_um = u * xmax;
        double dz_um = 0.0;
        if (!detail::sample_profile_centered(ps.x_um, *tracks[hit_t], x_um, dz_um)) return false;
        const double z_sc = detail::z_disp_scale(st);
        const wchar_t* zu = detail::z_disp_unit(st);
        std::swprintf(buf, 160, english ? L"Profile: X=%.1f µm, Z=%ls %ls" : L"剖面: X=%.1f µm, Z=%ls %ls",
                      x_um, fmt_sig4(dz_um * z_sc).c_str(), zu);
        outText = buf;
        return true;
    }

    if (eff_kind == 3 && hit_frame->study_submode == 0) {
        const auto& ab = res.abbott_study;
        if (ab.mr_pct.empty() || ab.heights_um.empty()) return false;
        const bool bench = (st.layout_mode == 3);
        const int padL = bench ? 48 : 64, padR = bench ? 38 : 16, padT = bench ? 59 : 62, padB = bench ? 44 : 18;
        const int pW = (std::max)(20, log_w - padL - padR);
        const int pH = (std::max)(20, log_h - padT - padB);
        if (lx < padL || lx > padL + pW || ly < padT || ly > padT + pH) return false;
        const double u = (std::clamp)((lx - padL) / static_cast<double>(pW), 0.0, 1.0);
        const double v = (std::clamp)((ly - padT) / static_cast<double>(pH), 0.0, 1.0);
        const double mr = u * 100.0;
        double c_um = 0.0;
        if (bench) {
            const double h_zero = ab.heights_um.back();
            const double h_span = (std::max)(ab.heights_um.front() - h_zero, 1e-6);
            c_um = (1.0 - v) * h_span;
        } else {
            const double hmin = (std::min)(ab.heights_um.back(), ab.h_bot);
            const double hmax = (std::max)(ab.heights_um.front(), ab.h_top);
            const double hspan = (std::max)(hmax - hmin, 1e-9);
            c_um = hmin + (1.0 - v) * hspan;
            if (std::abs(hmin) > 100.0 * hspan) c_um -= hmin;
        }
        const double z_sc = detail::z_disp_scale(st);
        const wchar_t* zu = detail::z_disp_unit(st);
        std::swprintf(buf, 160, english ? L"Abbott: Mr=%.1f%%, c=%ls %ls" : L"Abbott: Mr=%.1f%%, c=%ls %ls",
                      mr, fmt_sig4(c_um * z_sc).c_str(), zu);
        outText = buf;
        return true;
    }

    if (eff_kind == 4) {
        const auto& psd = res.psd_study;
        if (psd.freq_inv_um.size() < 2 || psd.psd_db.size() != psd.freq_inv_um.size()) return false;
        const int padL = 56, padR = 18, padT = 56, padB = 28;
        const int pW = (std::max)(24, log_w - padL - padR);
        const int pH = (std::max)(24, log_h - padT - padB);
        if (lx < padL || lx > padL + pW || ly < padT || ly > padT + pH) return false;
        const double fmax = (std::max)(psd.freq_inv_um.back(), 1e-9);
        double dmin = std::numeric_limits<double>::infinity(), dmax = -std::numeric_limits<double>::infinity();
        for (double val : psd.psd_db) {
            if (std::isfinite(val)) { dmin = (std::min)(dmin, val); dmax = (std::max)(dmax, val); }
        }
        if (!std::isfinite(dmin)) { dmin = -10.0; dmax = 0.0; }
        dmax = (std::max)(dmax, dmin + 1.0);
        const double u = (std::clamp)((lx - padL) / static_cast<double>(pW), 0.0, 1.0);
        const double v = (std::clamp)((ly - padT) / static_cast<double>(pH), 0.0, 1.0);
        const double freq = u * fmax;
        const double pdb = dmin + (1.0 - v) * (dmax - dmin);
        std::swprintf(buf, 160, L"PSD: f=%.3f µm⁻¹, P=%.1f dB", freq, pdb);
        outText = buf;
        return true;
    }

    if (eff_kind == 9) {
        const auto& hh = res.height_hist_study;
        const size_t nb = hh.bin_centers_um.size();
        if (nb < 2 || hh.prob_pct.size() != nb) return false;
        const int padL = 50, padR = 18, padT = 62, padB = 28;
        const int pW = (std::max)(24, log_w - padL - padR);
        const int pH = (std::max)(24, log_h - padT - padB);
        if (lx < padL || lx > padL + pW || ly < padT || ly > padT + pH) return false;
        double xmin = hh.bin_centers_um.front(), xmax = hh.bin_centers_um.back();
        if (xmax - xmin < 1e-9) { xmin -= 0.5; xmax += 0.5; }
        double pmax = 1e-6;
        for (double p : hh.prob_pct) if (std::isfinite(p)) pmax = (std::max)(pmax, p);
        for (double p : hh.gauss_fit_pct) if (std::isfinite(p)) pmax = (std::max)(pmax, p);
        pmax *= 1.12;
        const double u = (std::clamp)((lx - padL) / static_cast<double>(pW), 0.0, 1.0);
        const double v = (std::clamp)((ly - padT) / static_cast<double>(pH), 0.0, 1.0);
        const double zspan_hh = (std::max)(xmax - xmin, 1e-9);
        double z_val = xmin + u * zspan_hh;
        if (std::abs(xmin) > 100.0 * zspan_hh) z_val -= xmin;
        const double p_val = (1.0 - v) * pmax;
        const double z_sc = detail::z_disp_scale(st);
        const wchar_t* zu = detail::z_disp_unit(st);
        std::swprintf(buf, 160, english ? L"Histogram: Z=%ls %ls, p=%.2f%%" : L"直方图: Z=%ls %ls, p=%.2f%%",
                      fmt_sig4(z_val * z_sc).c_str(), zu, p_val);
        outText = buf;
        return true;
    }

    if (eff_kind == 25) {
        m11::spip::ForceCurveResult fc_fallback;
        const m11::spip::ForceCurveResult* fcp = (res.afm_force_study.valid && res.afm_force_study.app_z_nm.size() >= 4)
            ? &res.afm_force_study : nullptr;
        if (!fcp) {
            m11::spip::ForceCurveData tmpData;
            m11::spip::BuildDefaultForceCurve(L"", st.afm_force_cfg, tmpData);
            fc_fallback = m11::spip::AnalyzeForceCurve(tmpData, st.afm_force_cfg);
            fcp = &fc_fallback;
        }
        const auto& fc = *fcp;
        const int topY = st.frame_title ? 44 : 10;
        const int botMargin = 8;
        const int bodyH = (std::max)(44, log_h - topY - botMargin);
        const int leftX = 8;
        const int leftW = (std::max)(86, (log_w * 58) / 100 - 10);
        const int hdrH = (log_h < 210) ? 13 : 16;
        const int padL = (leftW < 175) ? 24 : 34;
        const int padR = 7;
        const int padT = hdrH + 5;
        const int padB = (log_h < 210) ? 14 : 20;
        const int px0 = leftX + padL;
        const int py0 = topY + padT;
        const int pw = (std::max)(24, leftW - padL - padR);
        const int ph = (std::max)(24, bodyH - padT - padB);
        if (lx < px0 || lx > px0 + pw || ly < py0 || ly > py0 + ph) return false;

        double zlo = 1e30, zhi = -1e30, flo = 1e30, fhi = -1e30;
        auto scan = [&](const std::vector<double>& zv, const std::vector<double>& fv) {
            const size_t n = (std::min)(zv.size(), fv.size());
            for (size_t i = 0; i < n; ++i) {
                if (std::isfinite(zv[i]) && std::isfinite(fv[i])) {
                    zlo = (std::min)(zlo, zv[i]); zhi = (std::max)(zhi, zv[i]);
                    flo = (std::min)(flo, fv[i]); fhi = (std::max)(fhi, fv[i]);
                }
            }
        };
        scan(fc.app_z_nm, fc.app_f_corr_nn);
        scan(fc.ret_z_nm, fc.ret_f_corr_nn);
        if (!std::isfinite(zlo) || zhi <= zlo) { zlo = 0.0; zhi = 100.0; }
        if (!std::isfinite(flo) || fhi <= flo) { flo = -10.0; fhi = 50.0; }
        const double fpad = (fhi - flo) * 0.08;
        flo -= fpad;
        fhi += fpad;
        const double u = (std::clamp)((lx - px0) / static_cast<double>(pw), 0.0, 1.0);
        const double v = (std::clamp)((ly - py0) / static_cast<double>(ph), 0.0, 1.0);
        const double z_nm = zlo + u * (zhi - zlo);
        const double f_nn = flo + (1.0 - v) * (fhi - flo);
        std::swprintf(buf, 160, L"AFM: Z=%.1f nm, F=%.2f nN", z_nm, f_nn);
        outText = buf;
        return true;
    }

    return false;
}

// ============================================================================
// 10. PNG / CSV / Summary TXT Export Helpers
// ============================================================================

struct ExportParamRow {
    std::wstring symbol;
    std::wstring name_zh;
    std::wstring val_str;
    std::wstring unit;
    std::wstring std_tag;
    int category = 0;  // 0:ISO 25178, 1:ISO 4287, 2:空间/功能
    int tol_state = 0; // 0:none, 1:pass, -1:fail
};

inline std::vector<ExportParamRow> build_export_rows(
    const mt::MetrologyResults& res,
    bool tol_enabled = false,
    int tol_param_idx = -1,
    double tol_min = 0.0,
    double tol_max = 0.0
) {
    std::vector<ExportParamRow> rows;
    rows.reserve(mt::kParamCount);
    for (int i = 0; i < mt::kParamCount; ++i) {
        const wchar_t* zh = L"";
        const auto& meta = mt::get_param_meta(i, &zh);
        double v = res.all41[i];
        ExportParamRow r;
        r.symbol = meta.symbol;
        r.name_zh = zh;
        r.val_str = fmt_num(v);
        r.unit = meta.unit;
        r.std_tag = meta.standard;
        r.category = (i < 21) ? 0 : ((i < 36) ? 1 : 2);
        if (tol_enabled && tol_param_idx == i && std::isfinite(v)) {
            r.tol_state = (v >= tol_min && v <= tol_max) ? 1 : -1;
        }
        rows.push_back(std::move(r));
    }
    return rows;
}

inline bool get_png_encoder_clsid(CLSID* out_clsid) {
    if (!out_clsid) return false;
    UINT num = 0, size = 0;
    if (Gdiplus::GetImageEncodersSize(&num, &size) != Gdiplus::Ok || size == 0) return false;
    std::vector<BYTE> buf(size);
    auto* encoders = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    if (Gdiplus::GetImageEncoders(num, size, encoders) != Gdiplus::Ok) return false;
    for (UINT i = 0; i < num; ++i) {
        if (encoders[i].MimeType && std::wcscmp(encoders[i].MimeType, L"image/png") == 0) {
            *out_clsid = encoders[i].Clsid;
            return true;
        }
    }
    return false;
}

inline bool save_gdiplus_bitmap_png(Gdiplus::Bitmap& bmp, const std::wstring& out_path) {
    if (out_path.empty() || bmp.GetLastStatus() != Gdiplus::Ok) return false;
    CLSID png_clsid{};
    if (!get_png_encoder_clsid(&png_clsid)) return false;
    if (bmp.Save(out_path.c_str(), &png_clsid, nullptr) != Gdiplus::Ok) return false;
    const DWORD attr = GetFileAttributesW(out_path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES;
}

inline bool save_window_to_png(HWND hwnd, const std::wstring& out_path) {
    if (!hwnd || !IsWindow(hwnd) || out_path.empty()) return false;
    RECT wr{};
    if (!GetWindowRect(hwnd, &wr)) {
        if (!GetClientRect(hwnd, &wr)) return false;
    }
    const int w = static_cast<int>(wr.right - wr.left);
    const int h = static_cast<int>(wr.bottom - wr.top);
    if (w <= 0 || h <= 0) return false;

    CLSID png_clsid{};
    if (!get_png_encoder_clsid(&png_clsid)) return false;

    HDC screenDC = GetDC(nullptr);
    if (!screenDC) return false;
    HDC memDC = CreateCompatibleDC(screenDC);
    HBITMAP hBmp = CreateCompatibleBitmap(screenDC, w, h);
    if (!memDC || !hBmp) {
        if (hBmp) DeleteObject(hBmp);
        if (memDC) DeleteDC(memDC);
        ReleaseDC(nullptr, screenDC);
        return false;
    }

    HGDIOBJ oldBmp = SelectObject(memDC, hBmp);
    RECT fill_rc{0, 0, w, h};
    FillRect(memDC, &fill_rc, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));

    BOOL printed = PrintWindow(hwnd, memDC, 2);
    if (!printed) printed = PrintWindow(hwnd, memDC, 0);
    if (!printed) {
        HDC wndDC = GetWindowDC(hwnd);
        if (wndDC) {
            printed = BitBlt(memDC, 0, 0, w, h, wndDC, 0, 0, SRCCOPY);
            ReleaseDC(hwnd, wndDC);
        }
    }
    SelectObject(memDC, oldBmp);

    bool saved = false;
    if (printed) {
        Gdiplus::Bitmap bmp(hBmp, nullptr);
        saved = save_gdiplus_bitmap_png(bmp, out_path);
    }

    DeleteObject(hBmp);
    DeleteDC(memDC);
    ReleaseDC(nullptr, screenDC);
    return saved;
}

inline bool export_a4_document_png(
    const std::wstring& out_path,
    int width,
    int height,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res
) {
    if (out_path.empty() || width <= 32 || height <= 32) return false;
    Gdiplus::Bitmap bmp(width, height, PixelFormat32bppARGB);
    if (bmp.GetLastStatus() != Gdiplus::Ok) return false;
    {
        Gdiplus::Graphics g(&bmp);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
        render_a4_document_composite(g, width, height, st, grid, res, false);
    }
    return save_gdiplus_bitmap_png(bmp, out_path);
}

inline bool export_single_study_frame_png(
    const std::wstring& outPath,
    const CanvasViewState& st,
    int frameIdx,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    int outW = 1280,
    int outH = 900
) {
    if (outPath.empty() || outW <= 32 || outH <= 32) return false;
    if (frameIdx < 0 || frameIdx >= static_cast<int>(st.frames.size())) return false;
    m11::coloc::detail::ensure_gdiplus_started();

    CanvasViewState copy = st;
    copy.for_export = true;
    copy.hovered_frame_idx = -1;
    copy.hovered_cb_handle = -1;
    copy.hovered_cb_zone = false;
    copy.selected_annot_idx = -1;
    copy.selected_vp = -1;
    for (auto& fr : copy.frames) fr.selected = false;

    Gdiplus::Bitmap bmp(outW, outH, PixelFormat32bppARGB);
    if (bmp.GetLastStatus() != Gdiplus::Ok) return false;
    {
        Gdiplus::Graphics g(&bmp);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        Gdiplus::SolidBrush wh(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&wh, 0, 0, outW, outH);

        const float scale = (outW >= 960 && outH >= 640) ? 2.0f : 1.0f;
        const int log_w = (std::max)(40, static_cast<int>(std::lround(static_cast<float>(outW) / scale)));
        const int log_h = (std::max)(40, static_cast<int>(std::lround(static_cast<float>(outH) / scale)));
        if (scale != 1.0f) {
            g.ScaleTransform(static_cast<Gdiplus::REAL>(outW) / static_cast<Gdiplus::REAL>(log_w),
                             static_cast<Gdiplus::REAL>(outH) / static_cast<Gdiplus::REAL>(log_h));
        }
        const auto& f = copy.frames[static_cast<size_t>(frameIdx)];
        const wchar_t* title_ovr = f.custom_title.empty() ? nullptr : f.custom_title.c_str();
        detail::dispatch_study_frame(g, log_w, log_h, copy, grid, res, f, -1, title_ovr);
    }
    return save_gdiplus_bitmap_png(bmp, outPath);
}

inline bool prompt_and_save_window_png(HWND owner, HWND target_hwnd, const wchar_t* default_name) {
    if (!target_hwnd || !IsWindow(target_hwnd)) return false;

    wchar_t path_buf[MAX_PATH]{};
    if (default_name && default_name[0] != L'\0') {
        wcsncpy_s(path_buf, MAX_PATH, default_name, _TRUNCATE);
    } else {
        wcsncpy_s(path_buf, MAX_PATH, L"MountainsLab_Export.png", _TRUNCATE);
    }

    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"PNG 图像 (*.png)\0*.png\0所有文件 (*.*)\0*.*\0";
    ofn.lpstrFile = path_buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"png";
    ofn.lpstrTitle = L"导出 PNG 图像";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (!GetSaveFileNameW(&ofn)) return false;
    return save_window_to_png(target_hwnd, path_buf);
}

inline bool write_params_csv_utf8(const std::wstring& path, const std::vector<ExportParamRow>& rows) {
    auto cat_label = [](int c) -> const wchar_t* {
        if (c == 0) return L"ISO 25178";
        if (c == 1) return L"ISO 4287";
        if (c == 2) return L"空间/功能";
        return L"其他";
    };
    auto tol_label = [](int t) -> const wchar_t* {
        if (t > 0) return L"合格";
        if (t < 0) return L"超差";
        return L"-";
    };
    std::wstring out = L"符号,名称,数值,单位,标准,分类,公差状态\r\n";
    for (const auto& r : rows) {
        out += detail::csv_escape_field(r.symbol) + L",";
        out += detail::csv_escape_field(r.name_zh) + L",";
        out += detail::csv_escape_field(r.val_str) + L",";
        out += detail::csv_escape_field(r.unit) + L",";
        out += detail::csv_escape_field(r.std_tag) + L",";
        out += detail::csv_escape_field(cat_label(r.category)) + L",";
        out += detail::csv_escape_field(tol_label(r.tol_state)) + L"\r\n";
    }
    return !detail::to_utf8_and_write_bom(path, out).empty();
}

inline bool write_params_csv_utf8(const std::wstring& path, const mt::MetrologyResults& res) {
    return write_params_csv_utf8(path, build_export_rows(res));
}

inline bool write_summary_txt_utf8(
    const std::wstring& path,
    const std::wstring& doc_name,
    int nx,
    int ny,
    double dx,
    double dy,
    const std::vector<std::wstring>& op_labels,
    const std::vector<ExportParamRow>& rows
) {
    auto tol_label = [](int t) -> const wchar_t* {
        if (t > 0) return L"合格";
        if (t < 0) return L"超差";
        return L"-";
    };

    std::wstring out;
    out += L"========================================================================\r\n";
    out += L"MountainsLab® Premium 11 — 表面形貌测量分析报告\r\n";
    out += L"========================================================================\r\n";

    wchar_t meta_buf[512]{};
    std::swprintf(
        meta_buf, 512,
        L"文档名称 : %ls\r\n"
        L"网格尺寸 : %d × %d 点\r\n"
        L"采样间距 : %.4f × %.4f µm\r\n"
        L"视野范围 : %.2f × %.2f µm\r\n\r\n",
        doc_name.empty() ? L"未命名文档" : doc_name.c_str(),
        nx, ny,
        dx, dy,
        static_cast<double>(nx > 1 ? nx - 1 : nx) * dx,
        static_cast<double>(ny > 1 ? ny - 1 : ny) * dy
    );
    out += meta_buf;

    out += L"[处理流程算子]\r\n";
    if (op_labels.empty()) {
        out += L"  (原始表面 — 未应用预处理算子)\r\n";
    } else {
        for (size_t i = 0; i < op_labels.size(); ++i) {
            wchar_t op_line[256]{};
            std::swprintf(op_line, 256, L"  %zu. %ls\r\n", i + 1, op_labels[i].c_str());
            out += op_line;
        }
    }
    out += L"\r\n";

    out += L"[计量学参数结果 (41 项)]\r\n";
    out += L"符号        数值            单位        标准          名称                        公差\r\n";
    out += L"------------------------------------------------------------------------\r\n";
    for (const auto& r : rows) {
        wchar_t row_line[512]{};
        std::swprintf(
            row_line, 512,
            L"%-10ls  %-14ls  %-10ls  %-12ls  %-26ls  %ls\r\n",
            r.symbol.c_str(),
            r.val_str.c_str(),
            r.unit.c_str(),
            r.std_tag.c_str(),
            r.name_zh.c_str(),
            tol_label(r.tol_state)
        );
        out += row_line;
    }

    return !detail::to_utf8_and_write_bom(path, out).empty();
}

inline bool write_summary_txt_utf8(
    const std::wstring& path,
    const mt::StudiableGrid& grid,
    const std::vector<mt::OpRecord>& ops,
    const mt::MetrologyResults& res
) {
    std::vector<std::wstring> labels;
    labels.reserve(ops.size());
    for (const auto& op : ops) labels.push_back(op.label);
    return write_summary_txt_utf8(
        path, grid.name, grid.nx, grid.ny, grid.dx_um, grid.dy_um, labels, build_export_rows(res)
    );
}

inline bool BuildCleanClipboardDib(
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    bool singleActiveFrame,
    std::vector<uint8_t>& outDibBytes
) {
    outDibBytes.clear();
    m11::coloc::detail::ensure_gdiplus_started();

    CanvasViewState copy = st;
    copy.for_export = true;
    copy.hovered_frame_idx = -1;
    copy.hovered_cb_handle = -1;
    copy.hovered_cb_zone = false;
    copy.selected_annot_idx = -1;
    copy.doc_locked = false;
    copy.selected_vp = -1;
    for (auto& f : copy.frames) f.selected = false;

    const bool can_single = singleActiveFrame &&
        !copy.frames.empty() &&
        copy.active_frame_idx >= 0 &&
        copy.active_frame_idx < static_cast<int>(copy.frames.size()) &&
        copy.frames[static_cast<size_t>(copy.active_frame_idx)].visible;

    int W = 0, H = 0;
    if (can_single) {
        W = 1600;
        H = 1100;
    } else {
        copy.page_zoom = 2.2;
        copy.continuous_pages = false;
        copy.scroll_x = 0.0;
        copy.scroll_y = 0.0;
        copy.active_frame_idx = -1;
        copy.show_margins = false;
        copy.show_nonprint = false;
        copy.bg_mode = 0;
        copy.page_bg_color = RGB(255, 255, 255);
        int base_w = 794, base_h = 1123;
        get_paper_base_dims(copy.paper_size, copy.landscape_a4, base_w, base_h);
        W = (std::max)(64, static_cast<int>(std::lround(static_cast<double>(base_w) * copy.page_zoom)));
        H = (std::max)(64, static_cast<int>(std::lround(static_cast<double>(base_h) * copy.page_zoom)));
    }

    Gdiplus::Bitmap bmp(W, H, PixelFormat24bppRGB);
    if (bmp.GetLastStatus() != Gdiplus::Ok) return false;

    {
        Gdiplus::Graphics g(&bmp);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);

        if (can_single) {
            Gdiplus::SolidBrush wh(Gdiplus::Color(255, 255, 255, 255));
            g.FillRectangle(&wh, 0, 0, W, H);
            g.ScaleTransform(2.0f, 2.0f);
            const auto& f = copy.frames[static_cast<size_t>(copy.active_frame_idx)];
            const wchar_t* title_ovr = f.custom_title.empty() ? nullptr : f.custom_title.c_str();
            detail::dispatch_study_frame(g, 800, 550, copy, grid, res, f, -1, title_ovr);
        } else {
            render_a4_document_composite(g, W, H, copy, grid, res, false, true);
        }
    }

    Gdiplus::BitmapData bd{};
    Gdiplus::Rect rc(0, 0, W, H);
    if (bmp.LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat24bppRGB, &bd) != Gdiplus::Ok) {
        return false;
    }

    const uint32_t dst_stride = ((static_cast<uint32_t>(W) * 3u + 3u) & ~3u);
    const uint32_t img_bytes = dst_stride * static_cast<uint32_t>(H);
    outDibBytes.assign(sizeof(BITMAPINFOHEADER) + img_bytes, 0);

    BITMAPINFOHEADER bih{};
    bih.biSize = sizeof(BITMAPINFOHEADER);
    bih.biWidth = W;
    bih.biHeight = H; // > 0: bottom-up DIB scanlines
    bih.biPlanes = 1;
    bih.biBitCount = 24;
    bih.biCompression = BI_RGB;
    bih.biSizeImage = img_bytes;
    bih.biXPelsPerMeter = 11811; // 300 DPI
    bih.biYPelsPerMeter = 11811; // 300 DPI
    std::memcpy(outDibBytes.data(), &bih, sizeof(BITMAPINFOHEADER));

    const uint8_t* src_base = static_cast<const uint8_t*>(bd.Scan0);
    uint8_t* dst_base = outDibBytes.data() + sizeof(BITMAPINFOHEADER);
    const size_t copy_bytes = static_cast<size_t>(W) * 3ULL;
    for (int y = 0; y < H; ++y) {
        const uint8_t* src_row = (bd.Stride >= 0)
            ? (src_base + static_cast<size_t>(y) * static_cast<size_t>(bd.Stride))
            : (src_base + static_cast<size_t>(H - 1 - y) * static_cast<size_t>(-bd.Stride));
        uint8_t* dst_row = dst_base + static_cast<size_t>(H - 1 - y) * dst_stride;
        std::memcpy(dst_row, src_row, copy_bytes);
    }

    bmp.UnlockBits(&bd);
    return true;
}

inline bool CopyCanvasOrFrameToClipboard(
    HWND hOwner,
    const CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res,
    bool singleActiveFrame,
    std::vector<uint8_t>* outDibVerify = nullptr
) {
    std::vector<uint8_t> dib;
    if (!BuildCleanClipboardDib(st, grid, res, singleActiveFrame, dib) || dib.empty()) {
        return false;
    }
    if (outDibVerify) {
        *outDibVerify = dib;
    }

    HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, dib.size());
    if (!hMem) return false;
    void* pMem = ::GlobalLock(hMem);
    if (!pMem) {
        ::GlobalFree(hMem);
        return false;
    }
    std::memcpy(pMem, dib.data(), dib.size());
    ::GlobalUnlock(hMem);

    if (!::OpenClipboard(hOwner)) {
        ::GlobalFree(hMem);
        return false;
    }
    ::EmptyClipboard();
    if (!::SetClipboardData(CF_DIB, hMem)) {
        ::CloseClipboard();
        ::GlobalFree(hMem);
        return false;
    }
    ::CloseClipboard();
    return true;
}

} // namespace m11
