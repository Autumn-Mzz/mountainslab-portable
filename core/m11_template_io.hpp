#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

#include "m11_compute_engine.hpp"
#include "m11_canvas_renderer.hpp"

namespace m11::tpl {

struct ReportTemplate {
    std::wstring id;
    std::wstring title;
    std::wstring category;
    std::wstring desc;
    int accent_argb = 0;
    std::vector<mt::OpRecord> ops;
    mt::PipelineConfig pipe_cfg;
    bool tol_enabled = false;
    int tol_param_idx = 0;
    double tol_min = 0.0;
    double tol_max = 0.0;
    std::vector<m11::DocPage> pages;
    int page_w_mm = 210;
    int page_h_mm = 297;
    bool landscape = false;
    int bg_mode = 0;
    std::wstring report_title;
    std::wstring lab_name;
    std::wstring operator_name;
    std::wstring instrument_model;
    bool show_header_logo = true;
    int footer_style = 0;
    bool auto_robust_lut = false;
    m11::lut::InteractiveColorbarState colorbar;
    m11::sem::SemColorizeConfig sem_color_cfg;
    bool show_contours_2d = false;
    bool show_xy_marginals_2d = false;
    bool cutaway_3d = false;
    bool display_z_in_nm = false;
    bool show_2d_roi_stats = false;
    double roi_nx0 = 0.25;
    double roi_ny0 = 0.25;
    double roi_nx1 = 0.75;
    double roi_ny1 = 0.75;
};

namespace detail {

inline constexpr char kMagicHead[8] = {'M', '1', '1', 'T', 'P', 'L', '0', '1'};
inline constexpr char kMagicTail[8] = {'M', '1', '1', 'T', 'E', 'N', 'D', '1'};
inline constexpr uint32_t kFormatVersion = 14u;

template <typename T, typename = void>
struct has_step14_tpl_vs_fields : std::false_type {};

template <typename T>
struct has_step14_tpl_vs_fields<T, std::void_t<
    decltype(std::declval<T&>().auto_robust_lut),
    decltype(std::declval<T&>().vol_smr1_pct),
    decltype(std::declval<T&>().vol_smr2_pct),
    decltype(std::declval<T&>().report_title),
    decltype(std::declval<T&>().lab_name),
    decltype(std::declval<T&>().operator_name),
    decltype(std::declval<T&>().instrument_model),
    decltype(std::declval<T&>().show_header_logo),
    decltype(std::declval<T&>().footer_style)
>> : std::true_type {};

template <typename ViewStateT>
inline void apply_step14_tpl_to_vs(const ReportTemplate& tpl, ViewStateT& vs) {
    if constexpr (has_step14_tpl_vs_fields<ViewStateT>::value) {
        if (!tpl.report_title.empty()) vs.report_title = tpl.report_title;
        else if (!tpl.title.empty()) vs.report_title = tpl.title;
        vs.lab_name = tpl.lab_name;
        vs.operator_name = tpl.operator_name;
        vs.instrument_model = tpl.instrument_model;
        vs.show_header_logo = tpl.show_header_logo;
        vs.footer_style = tpl.footer_style;
        vs.auto_robust_lut = tpl.auto_robust_lut;
        vs.vol_smr1_pct = tpl.pipe_cfg.vol_smr1_pct;
        vs.vol_smr2_pct = tpl.pipe_cfg.vol_smr2_pct;
    }
    (void)tpl;
    (void)vs;
}

template <typename ViewStateT>
inline void capture_step14_tpl_from_vs(ReportTemplate& tpl, const ViewStateT& vs) {
    if constexpr (has_step14_tpl_vs_fields<ViewStateT>::value) {
        tpl.report_title = vs.report_title;
        tpl.lab_name = vs.lab_name;
        tpl.operator_name = vs.operator_name;
        tpl.instrument_model = vs.instrument_model;
        tpl.show_header_logo = vs.show_header_logo;
        tpl.footer_style = vs.footer_style;
        tpl.auto_robust_lut = vs.auto_robust_lut;
        tpl.pipe_cfg.vol_smr1_pct = vs.vol_smr1_pct;
        tpl.pipe_cfg.vol_smr2_pct = vs.vol_smr2_pct;
    }
    (void)tpl;
    (void)vs;
}

inline uint32_t calc_crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint32_t>(data[i]);
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
        }
    }
    return ~crc;
}

class TplWriter {
public:
    std::vector<uint8_t> buf;

    void write_bytes(const void* p, size_t n) {
        if (n == 0) return;
        const size_t old = buf.size();
        buf.resize(old + n);
        std::memcpy(buf.data() + old, p, n);
    }
    void write_u8(uint8_t v) { buf.push_back(v); }
    void write_bool(bool v) { write_u8(v ? 1u : 0u); }
    void write_u32(uint32_t v) {
        const uint8_t b[4] = {
            static_cast<uint8_t>(v & 0xFFu),
            static_cast<uint8_t>((v >> 8) & 0xFFu),
            static_cast<uint8_t>((v >> 16) & 0xFFu),
            static_cast<uint8_t>((v >> 24) & 0xFFu)
        };
        write_bytes(b, 4);
    }
    void write_i32(int32_t v) {
        uint32_t u = 0;
        std::memcpy(&u, &v, 4);
        write_u32(u);
    }
    void write_u64(uint64_t v) {
        uint8_t b[8]{};
        for (int i = 0; i < 8; ++i) b[i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFFu);
        write_bytes(b, 8);
    }
    void write_f32(float v) {
        uint32_t u = 0;
        std::memcpy(&u, &v, 4);
        write_u32(u);
    }
    void write_f64(double v) {
        uint64_t u = 0;
        std::memcpy(&u, &v, 8);
        write_u64(u);
    }
    void write_str(const std::string& s) {
        const uint32_t n = static_cast<uint32_t>(s.size());
        write_u32(n);
        if (n > 0) write_bytes(s.data(), n);
    }
    void write_wstr(const std::wstring& ws) {
        write_str(mt::wide_to_utf8(ws));
    }
    void write_op(const mt::OpRecord& op) {
        write_str(op.op_id);
        write_wstr(op.label);
        write_f64(op.cutoff_um);
        write_bool(op.waviness_band);
        write_f64(op.cpp_ms);
        write_f64(op.p1);
        write_f64(op.p2);
        write_f64(op.p3);
        write_bool(op.flag1);
        write_i32(static_cast<int32_t>(op.aux_nx));
        write_i32(static_cast<int32_t>(op.aux_ny));
        write_f64(op.aux_dx_um);
        write_f64(op.aux_dy_um);
        write_wstr(op.aux_name);
        write_u64(static_cast<uint64_t>(op.aux_z_um.size()));
        for (double v : op.aux_z_um) write_f64(v);
        write_f64(op.aux_p1);
        write_bool(op.enabled);
    }
};

class TplReader {
public:
    const uint8_t* data = nullptr;
    size_t size = 0;
    size_t pos = 0;

    bool avail(size_t n) const { return n <= size && pos <= size - n; }
    bool read_bytes(void* dst, size_t n) {
        if (!avail(n)) return false;
        if (n > 0) std::memcpy(dst, data + pos, n);
        pos += n;
        return true;
    }
    bool read_u8(uint8_t& v) { return read_bytes(&v, 1); }
    bool read_bool(bool& v) {
        uint8_t u = 0;
        if (!read_u8(u)) return false;
        v = (u != 0);
        return true;
    }
    bool read_u32(uint32_t& v) {
        uint8_t b[4]{};
        if (!read_bytes(b, 4)) return false;
        v = static_cast<uint32_t>(b[0]) |
            (static_cast<uint32_t>(b[1]) << 8) |
            (static_cast<uint32_t>(b[2]) << 16) |
            (static_cast<uint32_t>(b[3]) << 24);
        return true;
    }
    bool read_i32(int32_t& v) {
        uint32_t u = 0;
        if (!read_u32(u)) return false;
        std::memcpy(&v, &u, 4);
        return true;
    }
    bool read_u64(uint64_t& v) {
        uint8_t b[8]{};
        if (!read_bytes(b, 8)) return false;
        v = 0;
        for (int i = 0; i < 8; ++i) v |= (static_cast<uint64_t>(b[i]) << (i * 8));
        return true;
    }
    bool read_f32(float& v) {
        uint32_t u = 0;
        if (!read_u32(u)) return false;
        std::memcpy(&v, &u, 4);
        return true;
    }
    bool read_f64(double& v) {
        uint64_t u = 0;
        if (!read_u64(u)) return false;
        std::memcpy(&v, &u, 8);
        return true;
    }
    bool read_str(std::string& s, uint32_t max_len = 16u * 1024u * 1024u) {
        uint32_t n = 0;
        if (!read_u32(n) || n > max_len || !avail(n)) return false;
        s.resize(n);
        if (n > 0) {
            std::memcpy(&s[0], data + pos, n);
            pos += n;
        }
        return true;
    }
    bool read_wstr(std::wstring& ws, uint32_t max_len = 16u * 1024u * 1024u) {
        std::string s;
        if (!read_str(s, max_len)) return false;
        ws = mt::utf8_to_wide(s);
        return true;
    }
    bool read_op(mt::OpRecord& op, uint32_t ver = detail::kFormatVersion) {
        int32_t aux_nx = 0, aux_ny = 0;
        uint64_t aux_cnt = 0;
        if (!read_str(op.op_id, 4096) ||
            !read_wstr(op.label, 65536) ||
            !read_f64(op.cutoff_um) ||
            !read_bool(op.waviness_band) ||
            !read_f64(op.cpp_ms) ||
            !read_f64(op.p1) ||
            !read_f64(op.p2) ||
            !read_f64(op.p3) ||
            !read_bool(op.flag1) ||
            !read_i32(aux_nx) ||
            !read_i32(aux_ny) ||
            !read_f64(op.aux_dx_um) ||
            !read_f64(op.aux_dy_um) ||
            !read_wstr(op.aux_name, 65536) ||
            !read_u64(aux_cnt)) {
            return false;
        }
        const bool aux_empty = (aux_nx == 0 && aux_ny == 0 && aux_cnt == 0);
        const bool aux_1d = (aux_ny == 1 && aux_nx >= 1 && aux_nx <= 1048576 && aux_cnt == static_cast<uint64_t>(aux_nx));
        const bool aux_2d = (aux_ny >= 2 && aux_ny <= 8192 && aux_nx >= 1 && aux_nx <= 8192 &&
                             aux_cnt == static_cast<uint64_t>(aux_nx) * static_cast<uint64_t>(aux_ny));
        if ((!aux_empty && !aux_1d && !aux_2d) || aux_cnt > 67108864ULL || !avail(static_cast<size_t>(aux_cnt) * 8ULL)) {
            return false;
        }
        op.aux_nx = static_cast<int>(aux_nx);
        op.aux_ny = static_cast<int>(aux_ny);
        op.aux_z_um.resize(static_cast<size_t>(aux_cnt));
        for (uint64_t i = 0; i < aux_cnt; ++i) {
            if (!read_f64(op.aux_z_um[static_cast<size_t>(i)])) return false;
        }
        if (ver >= 8u) {
            if (!read_f64(op.aux_p1)) return false;
        } else {
            op.aux_p1 = 0.0;
        }
        if (ver >= 9u) {
            if (!read_bool(op.enabled)) return false;
        } else {
            op.enabled = true;
        }
        return true;
    }
};

inline constexpr size_t kColorbarRecordBytes = 112ULL;

inline void write_colorbar_state(TplWriter& w, const m11::lut::InteractiveColorbarState& cb) {
    w.write_f64(cb.clip_lo);
    w.write_f64(cb.clip_hi);
    w.write_f64(cb.midpoint);
    w.write_bool(cb.custom_active);
    w.write_i32(static_cast<int32_t>(cb.synced_palette_idx));
    w.write_bytes(cb.end_lo_rgb, 3);
    w.write_bytes(cb.end_hi_rgb, 3);
    for (int k = 0; k < 7; ++k) {
        const auto& stp = cb.stops[static_cast<size_t>(k)];
        w.write_f64(stp.pos);
        uint8_t rgb[3] = { stp.r, stp.g, stp.b };
        w.write_bytes(rgb, 3);
    }
}

inline bool read_colorbar_state(TplReader& r, m11::lut::InteractiveColorbarState& cb) {
    if (!r.avail(kColorbarRecordBytes)) return false;
    double lo = 0.0, hi = 1.0, mid = 0.50;
    bool custom = false;
    int32_t spal = 0;
    uint8_t end_lo[3]{}, end_hi[3]{};
    if (!r.read_f64(lo) || !r.read_f64(hi) || !r.read_f64(mid) ||
        !r.read_bool(custom) || !r.read_i32(spal) ||
        !r.read_bytes(end_lo, 3) || !r.read_bytes(end_hi, 3)) {
        return false;
    }
    cb.clip_lo = std::isfinite(lo) ? (std::clamp)(lo, 0.0, 0.96) : 0.0;
    cb.clip_hi = std::isfinite(hi) ? (std::clamp)(hi, cb.clip_lo + 0.04, 1.0) : 1.0;
    cb.midpoint = std::isfinite(mid) ? (std::clamp)(mid, 0.05, 0.95) : 0.50;
    cb.custom_active = custom;
    cb.synced_palette_idx = (std::clamp)(static_cast<int>(spal), 0, m11::lut::kPaletteCount - 1);
    std::memcpy(cb.end_lo_rgb, end_lo, 3);
    std::memcpy(cb.end_hi_rgb, end_hi, 3);
    double prev_p = 0.004;
    for (int k = 0; k < 7; ++k) {
        double p = 0.5;
        uint8_t rgb[3]{};
        if (!r.read_f64(p) || !r.read_bytes(rgb, 3)) return false;
        const double pc = std::isfinite(p) ? (std::clamp)(p, 0.005, 0.995) : (0.11 + k * 0.12);
        const double pm = (std::min)(0.995, (std::max)(prev_p + 1e-4, pc));
        prev_p = pm;
        cb.stops[static_cast<size_t>(k)] = { pm, rgb[0], rgb[1], rgb[2] };
    }
    return true;
}

inline constexpr size_t kCdParamsRecordBytes = 40ULL;

inline void write_cd_params(TplWriter& w, const m11::cdtrench::CdTrenchParams& cd) {
    w.write_i32(static_cast<int32_t>(cd.orientation));
    w.write_i32(static_cast<int32_t>(cd.polarity));
    w.write_f64(cd.thr_bot_pct);
    w.write_f64(cd.thr_mid_pct);
    w.write_f64(cd.thr_top_pct);
    w.write_u64(0ULL);
}

inline bool read_cd_params(TplReader& r, m11::cdtrench::CdTrenchParams& cd) {
    if (!r.avail(kCdParamsRecordBytes)) return false;
    int32_t ori = 0, pol = 0;
    double tb = 20.0, tm = 50.0, tt = 80.0;
    uint64_t reserved = 0;
    if (!r.read_i32(ori) || !r.read_i32(pol) ||
        !r.read_f64(tb) || !r.read_f64(tm) || !r.read_f64(tt) ||
        !r.read_u64(reserved)) {
        return false;
    }
    (void)reserved;
    cd.orientation = (std::clamp)(static_cast<int>(ori), 0, 2);
    cd.polarity = (std::clamp)(static_cast<int>(pol), 0, 2);
    cd.thr_bot_pct = std::isfinite(tb) ? (std::clamp)(tb, 5.0, 45.0) : 20.0;
    cd.thr_mid_pct = std::isfinite(tm) ? (std::clamp)(tm, cd.thr_bot_pct + 2.0, 90.0) : 50.0;
    cd.thr_top_pct = std::isfinite(tt) ? (std::clamp)(tt, cd.thr_mid_pct + 2.0, 95.0) : 80.0;
    return true;
}

inline void write_shell_cad_params(TplWriter& w, const m11::shellcad::ShellCadParams& sc) {
    w.write_i32(static_cast<int32_t>(sc.nominal_mode));
    w.write_wstr(sc.nominal_path);
    w.write_bool(sc.enable_icp);
    w.write_f64(sc.tol_um);
}

inline bool read_shell_cad_params(TplReader& r, m11::shellcad::ShellCadParams& sc) {
    int32_t mode = 0;
    std::wstring npath;
    bool icp = true;
    double tol = 5.0;
    if (!r.read_i32(mode) || !r.read_wstr(npath, 4096) || !r.avail(9ULL) ||
        !r.read_bool(icp) || !r.read_f64(tol)) {
        return false;
    }
    sc.nominal_mode = (std::clamp)(static_cast<int>(mode), 0, 4);
    sc.nominal_path = std::move(npath);
    sc.enable_icp = icp;
    sc.tol_um = (std::isfinite(tol) && tol > 0.0) ? (std::clamp)(tol, 0.05, 10000.0) : 5.0;
    return true;
}

inline void write_sem_color_cfg(TplWriter& w, const m11::sem::SemColorizeConfig& cfg) {
    w.write_i32(static_cast<int32_t>(cfg.num_phases));
    w.write_i32(static_cast<int32_t>(cfg.preset_idx));
    w.write_f64(cfg.saturation);
    w.write_f64(cfg.split_curtain);
    w.write_f64(cfg.hv_kv);
    w.write_f64(cfg.wd_mm);
    for (int k = 0; k < 5; ++k) {
        w.write_u32(static_cast<uint32_t>(cfg.phase_colors[k]));
        w.write_wstr(cfg.phase_names[k]);
    }
}

inline bool read_sem_color_cfg(TplReader& r, m11::sem::SemColorizeConfig& cfg) {
    if (!r.avail(80ULL)) return false;
    int32_t nph = 3, pr = 0;
    double sat = 0.68, curt = 0.32, hv = 15.0, wd = 8.4;
    if (!r.read_i32(nph) || !r.read_i32(pr) ||
        !r.read_f64(sat) || !r.read_f64(curt) || !r.read_f64(hv) || !r.read_f64(wd)) {
        return false;
    }
    cfg.num_phases = (std::clamp)(static_cast<int>(nph), 2, 5);
    cfg.preset_idx = (std::clamp)(static_cast<int>(pr), 0, 2);
    cfg.saturation = std::isfinite(sat) ? (std::clamp)(sat, 0.0, 1.0) : 0.68;
    cfg.split_curtain = std::isfinite(curt) ? (std::clamp)(curt, 0.0, 1.0) : 0.32;
    cfg.hv_kv = (std::isfinite(hv) && hv > 0.0) ? (std::clamp)(hv, 0.1, 100.0) : 15.0;
    cfg.wd_mm = (std::isfinite(wd) && wd > 0.0) ? (std::clamp)(wd, 0.5, 100.0) : 8.4;
    for (int k = 0; k < 5; ++k) {
        uint32_t col = 0;
        std::wstring nm;
        if (!r.read_u32(col) || !r.read_wstr(nm, 1024)) return false;
        cfg.phase_colors[k] = static_cast<COLORREF>(col);
        if (!nm.empty()) cfg.phase_names[k] = std::move(nm);
    }
    return true;
}

inline void write_afm_force_cfg(TplWriter& w, const m11::spip::ForceCurveConfig& fc) {
    w.write_i32(static_cast<int32_t>(fc.model_type));
    w.write_f64(fc.spring_k_n_per_m);
    w.write_f64(fc.tip_radius_nm);
    w.write_f64(fc.cone_half_angle_deg);
    w.write_f64(fc.poisson_nu);
    w.write_f64(fc.sensitivity_nm_per_v);
    w.write_f64(fc.fit_min_pct);
    w.write_f64(fc.fit_max_pct);
    w.write_i32(static_cast<int32_t>(fc.curve_index));
    w.write_wstr(fc.source_path);
}

inline bool read_afm_force_cfg(TplReader& r, m11::spip::ForceCurveConfig& fc) {
    if (!r.avail(68ULL)) return false;
    int32_t mtype = 1, cidx = 0;
    double sk = 2.0, tip_r = 20.0, cone_a = 18.0, nu = 0.35, sens = 55.0, fmin = 10.0, fmax = 85.0;
    std::wstring spath;
    if (!r.read_i32(mtype) ||
        !r.read_f64(sk) || !r.read_f64(tip_r) || !r.read_f64(cone_a) ||
        !r.read_f64(nu) || !r.read_f64(sens) || !r.read_f64(fmin) || !r.read_f64(fmax) ||
        !r.read_i32(cidx) || !r.read_wstr(spath, 32768)) {
        return false;
    }
    fc.model_type = (std::clamp)(static_cast<int>(mtype), 0, 2);
    fc.spring_k_n_per_m = (std::isfinite(sk) && sk > 0.0) ? (std::clamp)(sk, 1e-4, 10000.0) : 2.0;
    fc.tip_radius_nm = (std::isfinite(tip_r) && tip_r > 0.0) ? (std::clamp)(tip_r, 0.5, 10000.0) : 20.0;
    fc.cone_half_angle_deg = (std::isfinite(cone_a) && cone_a > 0.0) ? (std::clamp)(cone_a, 1.0, 85.0) : 18.0;
    fc.poisson_nu = std::isfinite(nu) ? (std::clamp)(nu, 0.0, 0.499) : 0.35;
    fc.sensitivity_nm_per_v = (std::isfinite(sens) && sens > 0.0) ? (std::clamp)(sens, 0.1, 10000.0) : 55.0;
    fc.fit_min_pct = std::isfinite(fmin) ? (std::clamp)(fmin, 0.0, 80.0) : 10.0;
    fc.fit_max_pct = std::isfinite(fmax) ? (std::clamp)(fmax, fc.fit_min_pct + 5.0, 100.0) : (std::max)(85.0, fc.fit_min_pct + 5.0);
    fc.curve_index = (std::max)(0, static_cast<int>(cidx));
    fc.source_path = std::move(spath);
    return true;
}

inline void write_fiber_cfg(TplWriter& w, const m11::spip::FiberAnalysisConfig& fb) {
    w.write_bool(fb.auto_otsu);
    w.write_f64(fb.threshold_pct);
    w.write_f64(fb.smooth_sigma);
    w.write_bool(fb.invert_dark_fibers);
    w.write_i32(static_cast<int32_t>(fb.min_branch_px));
    w.write_i32(static_cast<int32_t>(fb.hist_bins));
}

inline bool read_fiber_cfg(TplReader& r, m11::spip::FiberAnalysisConfig& fb) {
    if (!r.avail(26ULL)) return false;
    bool auto_o = true, inv = false;
    double thr = 55.0, sig = 1.0;
    int32_t min_b = 4, hbins = 16;
    if (!r.read_bool(auto_o) || !r.read_f64(thr) || !r.read_f64(sig) ||
        !r.read_bool(inv) || !r.read_i32(min_b) || !r.read_i32(hbins)) {
        return false;
    }
    fb.auto_otsu = auto_o;
    fb.threshold_pct = std::isfinite(thr) ? (std::clamp)(thr, 1.0, 99.0) : 55.0;
    fb.smooth_sigma = std::isfinite(sig) ? (std::clamp)(sig, 0.0, 10.0) : 1.0;
    fb.invert_dark_fibers = inv;
    fb.min_branch_px = (std::clamp)(static_cast<int>(min_b), 0, 256);
    fb.hist_bins = (std::clamp)(static_cast<int>(hbins), 4, 64);
    return true;
}

inline void write_thickness_cfg(TplWriter& w, const m11::stage22::ThicknessConfig& tc) {
    w.write_i32(static_cast<int32_t>(tc.source_mode));
    w.write_f64(tc.nominal_thickness_um);
    w.write_f64(tc.envelope_window_um);
    w.write_f64(tc.band_y_upper);
    w.write_f64(tc.band_y_lower);
    w.write_wstr(tc.lower_profile_path);
}

inline bool read_thickness_cfg(TplReader& r, m11::stage22::ThicknessConfig& tc) {
    if (!r.avail(40ULL)) return false;
    int32_t smode = 0;
    double nom = 500.0, env = 250.0, byu = 0.25, byl = 0.75;
    std::wstring lpath;
    if (!r.read_i32(smode) || !r.read_f64(nom) || !r.read_f64(env) ||
        !r.read_f64(byu) || !r.read_f64(byl) || !r.read_wstr(lpath, 32768)) {
        return false;
    }
    tc.source_mode = (std::clamp)(static_cast<int>(smode), 0, 2);
    tc.nominal_thickness_um = (std::isfinite(nom) && nom > 0.0) ? (std::clamp)(nom, 0.1, 1e6) : 500.0;
    tc.envelope_window_um = (std::isfinite(env) && env > 0.0) ? (std::clamp)(env, 0.1, 1e6) : 250.0;
    tc.band_y_upper = std::isfinite(byu) ? (std::clamp)(byu, 0.0, 0.95) : 0.25;
    tc.band_y_lower = std::isfinite(byl) ? (std::clamp)(byl, tc.band_y_upper + 0.02, 1.0) : 0.75;
    tc.lower_profile_path = std::move(lpath);
    return true;
}

inline void write_force_vol_cfg(TplWriter& w, const m11::stage22::ForceVolumeConfig& fv) {
    w.write_wstr(fv.source_path);
    w.write_i32(static_cast<int32_t>(fv.model_type));
    w.write_f64(fv.spring_k_n_per_m);
    w.write_f64(fv.tip_radius_nm);
    w.write_f64(fv.poisson_nu);
    w.write_f64(fv.sensitivity_nm_per_v);
    w.write_i32(static_cast<int32_t>(fv.sel_ix));
    w.write_i32(static_cast<int32_t>(fv.sel_iy));
}

inline bool read_force_vol_cfg(TplReader& r, m11::stage22::ForceVolumeConfig& fv) {
    if (!r.avail(48ULL)) return false;
    std::wstring spath;
    int32_t mtype = 1, sx = 35, sy = 35;
    double sk = 2.0, tipr = 20.0, nu = 0.35, sens = 55.0;
    if (!r.read_wstr(spath, 32768) || !r.avail(44ULL) ||
        !r.read_i32(mtype) || !r.read_f64(sk) || !r.read_f64(tipr) ||
        !r.read_f64(nu) || !r.read_f64(sens) ||
        !r.read_i32(sx) || !r.read_i32(sy)) {
        return false;
    }
    fv.source_path = std::move(spath);
    fv.model_type = (std::clamp)(static_cast<int>(mtype), 0, 1);
    fv.spring_k_n_per_m = (std::isfinite(sk) && sk > 0.0) ? (std::clamp)(sk, 1e-4, 10000.0) : 2.0;
    fv.tip_radius_nm = (std::isfinite(tipr) && tipr > 0.0) ? (std::clamp)(tipr, 0.5, 10000.0) : 20.0;
    fv.poisson_nu = std::isfinite(nu) ? (std::clamp)(nu, 0.0, 0.499) : 0.35;
    fv.sensitivity_nm_per_v = (std::isfinite(sens) && sens > 0.0) ? (std::clamp)(sens, 1e-3, 10000.0) : 55.0;
    fv.sel_ix = (std::clamp)(static_cast<int>(sx), 0, 4096);
    fv.sel_iy = (std::clamp)(static_cast<int>(sy), 0, 4096);
    return true;
}

inline void write_tomo_cfg(TplWriter& w, const m11::stage22::TomographyConfig& tc) {
    w.write_wstr(tc.source_path);
    w.write_i32(static_cast<int32_t>(tc.active_channel));
    w.write_i32(static_cast<int32_t>(tc.slice_x));
    w.write_i32(static_cast<int32_t>(tc.slice_y));
    w.write_i32(static_cast<int32_t>(tc.slice_z));
    w.write_f64(tc.iso_thresh_pct);
    w.write_bool(tc.mip_composite);
}

inline bool read_tomo_cfg(TplReader& r, m11::stage22::TomographyConfig& tc) {
    if (!r.avail(29ULL)) return false;
    std::wstring spath;
    int32_t ach = 0, sx = -1, sy = -1, sz = -1;
    double iso = 35.0;
    bool mip = true;
    if (!r.read_wstr(spath, 32768) || !r.avail(25ULL) ||
        !r.read_i32(ach) || !r.read_i32(sx) || !r.read_i32(sy) || !r.read_i32(sz) ||
        !r.read_f64(iso) || !r.read_bool(mip)) {
        return false;
    }
    tc.source_path = std::move(spath);
    tc.active_channel = (std::clamp)(static_cast<int>(ach), 0, 32);
    tc.slice_x = (std::clamp)(static_cast<int>(sx), -1, 4096);
    tc.slice_y = (std::clamp)(static_cast<int>(sy), -1, 4096);
    tc.slice_z = (std::clamp)(static_cast<int>(sz), -1, 4096);
    tc.iso_thresh_pct = std::isfinite(iso) ? (std::clamp)(iso, 1.0, 99.0) : 35.0;
    tc.mip_composite = mip;
    return true;
}

inline void write_frame_stage23(TplWriter& w, const m11::StudyFrameItem& fr) {
    w.write_bool(fr.use_custom_style);
    w.write_i32(static_cast<int32_t>(fr.custom_palette_idx));
    w.write_bool(fr.custom_pal_invert);
    w.write_f64(fr.custom_z_amp);
    w.write_bool(fr.custom_wireframe);
    w.write_bool(fr.use_custom_axis);
    w.write_f64(fr.axis_z_min);
    w.write_f64(fr.axis_z_max);
    w.write_i32(static_cast<int32_t>(fr.axis_xy_ticks));
}

inline bool read_frame_stage23(TplReader& r, m11::StudyFrameItem& fr) {
    if (!r.avail(36ULL)) return false;
    int32_t pal = 0, ticks = 5;
    if (!r.read_bool(fr.use_custom_style) ||
        !r.read_i32(pal) ||
        !r.read_bool(fr.custom_pal_invert) ||
        !r.read_f64(fr.custom_z_amp) ||
        !r.read_bool(fr.custom_wireframe) ||
        !r.read_bool(fr.use_custom_axis) ||
        !r.read_f64(fr.axis_z_min) ||
        !r.read_f64(fr.axis_z_max) ||
        !r.read_i32(ticks)) {
        return false;
    }
    fr.custom_palette_idx = (std::clamp)(static_cast<int>(pal), 0, m11::lut::kPaletteCount - 1);
    if (!std::isfinite(fr.custom_z_amp)) fr.custom_z_amp = 1.4;
    if (!std::isfinite(fr.axis_z_min)) fr.axis_z_min = 0.0;
    if (!std::isfinite(fr.axis_z_max)) fr.axis_z_max = 0.0;
    fr.axis_xy_ticks = (std::clamp)(static_cast<int>(ticks), 2, 20);
    return true;
}

inline void write_cutlines_stage23(TplWriter& w, const std::vector<std::array<double, 4>>& cls) {
    const uint32_t n = static_cast<uint32_t>((std::min)(cls.size(), static_cast<size_t>(256)));
    w.write_u32(n);
    for (uint32_t i = 0; i < n; ++i) {
        for (int k = 0; k < 4; ++k) w.write_f64(cls[i][static_cast<size_t>(k)]);
    }
}

inline bool read_cutlines_stage23(TplReader& r, std::vector<std::array<double, 4>>& cls) {
    uint32_t n = 0;
    if (!r.read_u32(n) || n > 256u || !r.avail(static_cast<size_t>(n) * 32ULL)) return false;
    cls.resize(n);
    for (uint32_t i = 0; i < n; ++i) {
        for (int k = 0; k < 4; ++k) {
            if (!r.read_f64(cls[i][static_cast<size_t>(k)])) return false;
            if (!std::isfinite(cls[i][static_cast<size_t>(k)])) cls[i][static_cast<size_t>(k)] = 0.5;
            cls[i][static_cast<size_t>(k)] = (std::clamp)(cls[i][static_cast<size_t>(k)], 0.0, 1.0);
        }
    }
    return true;
}

inline void write_page_stage23(TplWriter& w, const m11::DocPage& pg) {
    w.write_i32(static_cast<int32_t>(pg.paper_size));
    w.write_f64(pg.pan_3d_x);
    w.write_f64(pg.pan_3d_y);
    w.write_bool(pg.ortho_3d);
    write_cutlines_stage23(w, pg.extra_cutlines);
    w.write_u32(static_cast<uint32_t>(pg.frames.size()));
    for (const auto& fr : pg.frames) write_frame_stage23(w, fr);
}

inline bool read_page_stage23(TplReader& r, m11::DocPage& pg) {
    if (!r.avail(25ULL)) return false;
    int32_t psz = 0;
    if (!r.read_i32(psz) || !r.read_f64(pg.pan_3d_x) || !r.read_f64(pg.pan_3d_y) || !r.read_bool(pg.ortho_3d)) {
        return false;
    }
    pg.paper_size = (std::clamp)(static_cast<int>(psz), 0, 3);
    if (!std::isfinite(pg.pan_3d_x)) pg.pan_3d_x = 0.0;
    if (!std::isfinite(pg.pan_3d_y)) pg.pan_3d_y = 0.0;
    if (!read_cutlines_stage23(r, pg.extra_cutlines)) return false;
    uint32_t nfr = 0;
    if (!r.read_u32(nfr) || nfr > 256u || !r.avail(static_cast<size_t>(nfr) * 36ULL)) return false;
    for (uint32_t i = 0; i < nfr; ++i) {
        m11::StudyFrameItem dummy;
        if (!read_frame_stage23(r, (i < pg.frames.size()) ? pg.frames[i] : dummy)) return false;
    }
    return true;
}

inline void write_page_frame_bool_tree(
    TplWriter& w,
    bool rootVal,
    const std::vector<m11::DocPage>& pages,
    bool m11::DocPage::* pgField,
    bool m11::StudyFrameItem::* frField
) {
    w.write_bool(rootVal);
    w.write_u32(static_cast<uint32_t>(pages.size()));
    for (const auto& pg : pages) {
        w.write_bool(pg.*pgField);
        w.write_u32(static_cast<uint32_t>(pg.frames.size()));
        for (const auto& fr : pg.frames) {
            w.write_bool(fr.*frField);
        }
    }
}

inline bool read_page_frame_bool_tree(
    TplReader& r,
    bool& rootVal,
    std::vector<m11::DocPage>& pages,
    bool m11::DocPage::* pgField,
    bool m11::StudyFrameItem::* frField
) {
    if (!r.avail(5ULL)) return false;
    if (!r.read_bool(rootVal)) return false;
    uint32_t npg = 0;
    if (!r.read_u32(npg) || npg > 128u || !r.avail(static_cast<size_t>(npg) * 5ULL)) return false;
    for (uint32_t pi = 0; pi < npg; ++pi) {
        bool pgVal = false;
        uint32_t nfr = 0;
        if (!r.read_bool(pgVal) || !r.read_u32(nfr) || nfr > 64u || !r.avail(static_cast<size_t>(nfr))) {
            return false;
        }
        if (pi < pages.size()) pages[pi].*pgField = pgVal;
        for (uint32_t fi = 0; fi < nfr; ++fi) {
            bool frVal = false;
            if (!r.read_bool(frVal)) return false;
            if (pi < pages.size() && fi < pages[pi].frames.size()) {
                pages[pi].frames[fi].*frField = frVal;
            }
        }
    }
    return true;
}

inline void reset_page_frame_bool_tree(
    bool& rootVal,
    std::vector<m11::DocPage>& pages,
    bool m11::DocPage::* pgField,
    bool m11::StudyFrameItem::* frField
) {
    rootVal = false;
    for (auto& pg : pages) {
        pg.*pgField = false;
        for (auto& fr : pg.frames) {
            fr.*frField = false;
        }
    }
}

inline m11::DocPage make_quad_page(
    const std::wstring& title,
    bool landscape,
    int k0, int sub0,
    int k1, int sub1,
    int k2, int sub2,
    int k3, int sub3
) {
    m11::DocPage pg;
    pg.title = title;
    pg.layout_mode = 2;
    pg.landscape_a4 = landscape;
    pg.study_mode = (k3 == 3) ? sub3 : 0;
    pg.selected_vp = 0;
    pg.active_frame_idx = 0;
    pg.frames.push_back({1, k0, sub0, 0.005f, 0.005f, 0.485f, 0.505f, true, true,  L""});
    pg.frames.push_back({2, k1, sub1, 0.505f, 0.005f, 0.490f, 0.505f, true, false, L""});
    pg.frames.push_back({3, k2, sub2, 0.005f, 0.525f, 0.485f, 0.470f, true, false, L""});
    pg.frames.push_back({4, k3, sub3, 0.505f, 0.525f, 0.490f, 0.470f, true, false, L""});
    return pg;
}

inline m11::DocPage make_benchmark_page(const std::wstring& title) {
    m11::DocPage pg;
    pg.title = title;
    pg.layout_mode = 3;
    pg.landscape_a4 = false;
    pg.selected_vp = 1;
    pg.active_frame_idx = 0;
    pg.frames.push_back({5,  1, 0, 0.015f, 0.036f, 0.640f, 0.288f, true, true,  L""});
    pg.frames.push_back({6, 14, 0, 0.668f, 0.036f, 0.317f, 0.236f, true, false, L""});
    pg.frames.push_back({2,  2, 0, 0.015f, 0.333f, 0.970f, 0.215f, true, false, L""});
    pg.frames.push_back({1,  0, 0, 0.015f, 0.558f, 0.445f, 0.272f, true, false, L""});
    pg.frames.push_back({4,  3, 0, 0.478f, 0.558f, 0.507f, 0.272f, true, false, L""});
    pg.frames.push_back({3, 10, 3, 0.015f, 0.840f, 0.970f, 0.145f, true, false, L""});
    return pg;
}

} // namespace detail

inline std::vector<ReportTemplate> BuildBuiltinTemplates() {
    std::vector<ReportTemplate> out;
    out.reserve(6);

    // 1. ISO 25178 Benchmark & 3D Step Report
    {
        ReportTemplate t;
        t.id = L"iso25178_benchmark";
        t.title = L"ISO 25178 台阶与三维标杆报告";
        t.category = L"通用表面计量";
        t.desc = L"最小二乘校平 + 2D/3D/剖面/Abbott 四视图与原生标杆页组合分析";
        t.accent_argb = 0xFF1F6FEB;
        t.ops = {
            {"level_plane", L"最小二乘平面校平 (LSPL)"}
        };
        t.pipe_cfg.iso_cutoff_um = 80.0;
        t.landscape = true;
        t.page_w_mm = 297;
        t.page_h_mm = 210;
        t.bg_mode = 0;
        t.pages.push_back(detail::make_quad_page(
            L"ISO 25178 三维形貌总览", true,
            0, 0, 1, 0, 2, 0, 3, 0
        ));
        t.pages.push_back(detail::make_benchmark_page(L"ISO 25178-2 原生标杆报告页"));
        out.push_back(std::move(t));
    }

    // 2. ISO 4287 Machining Profile & Filtering Report
    {
        ReportTemplate t;
        t.id = L"iso4287_machining";
        t.title = L"ISO 4287 机加工轮廓分离报告";
        t.category = L"精密机械加工";
        t.desc = L"二次多项式去形状 + ISO 16610 高斯波纹/粗糙度分离 (λc=80µm) + PSD 与 4287 表";
        t.accent_argb = 0xFF0E8A5D;
        mt::OpRecord iso_r{"iso_gaussian_r", L"ISO 16610 高斯滤波 (R)"};
        iso_r.cutoff_um = 80.0;
        t.ops = {
            {"form_poly2", L"二次多项式去形状"},
            iso_r
        };
        t.pipe_cfg.iso_cutoff_um = 80.0;
        t.landscape = true;
        t.page_w_mm = 297;
        t.page_h_mm = 210;
        t.bg_mode = 0;
        t.pages.push_back(detail::make_quad_page(
            L"ISO 4287 机加工粗糙度与频谱分析", true,
            0, 0, 2, 0, 4, 0, 10, 2
        ));
        out.push_back(std::move(t));
    }

    // 3. Wafer Pillars & 2D ACF Texture Report
    {
        ReportTemplate t;
        t.id = L"wafer_pillars_acf";
        t.title = L"晶圆微柱颗粒与 2D ACF 纹理报告";
        t.category = L"半导体 / MEMS";
        t.desc = L"平面校平 + 分水岭粒子定量分割 + 2D Wiener-Khinchin 空间自相关函数 ACF";
        t.accent_argb = 0xFF7B42BC;
        t.ops = {
            {"level_plane", L"最小二乘平面校平 (LSPL)"}
        };
        t.pipe_cfg.particle_thresh_pct = 55.0;
        t.pipe_cfg.particle_min_area_um2 = 10.0;
        t.landscape = true;
        t.page_w_mm = 297;
        t.page_h_mm = 210;
        t.bg_mode = 0;
        t.pages.push_back(detail::make_quad_page(
            L"晶圆微柱分割与各向异性 ACF 研究", true,
            0, 0, 1, 0, 5, 0, 18, 0
        ));
        out.push_back(std::move(t));
    }

    // 4. Surface Wear & Multi-Profile Waterfall Report
    {
        ReportTemplate t;
        t.id = L"wear_diff_waterfall";
        t.title = L"表面磨损对齐与多剖面瀑布流对比报告";
        t.category = L"摩擦磨损与台阶";
        t.desc = L"基准校平 + 5 平行剖面瀑布流均匀性 (kind=19) + 台阶高度定量对比";
        t.accent_argb = 0xFFD97706;
        t.ops = {
            {"level_plane", L"最小二乘基准校平"}
        };
        t.pipe_cfg.iso_cutoff_um = 80.0;
        t.landscape = true;
        t.page_w_mm = 297;
        t.page_h_mm = 210;
        t.bg_mode = 0;
        t.pages.push_back(detail::make_quad_page(
            L"磨损深度与多剖面瀑布流均匀性", true,
            0, 0, 1, 0, 19, 0, 2, 0
        ));
        out.push_back(std::move(t));
    }

    // 5. Batch SPC Quality Control Report
    {
        ReportTemplate t;
        t.id = L"batch_spc_qc";
        t.title = L"多样本批次 SPC 质检报告";
        t.category = L"产线品质管控";
        t.desc = L"平面校平 + 高度分布高斯对比 + ISO 25178 参数表 + 批次 SPC 控制图 (kind=17)";
        t.accent_argb = 0xFF0284C7;
        t.ops = {
            {"level_plane", L"最小二乘平面校平 (LSPL)"}
        };
        t.tol_enabled = true;
        t.tol_param_idx = 0; // Sa
        t.tol_min = 0.0;
        t.tol_max = 5.0;
        t.landscape = true;
        t.page_w_mm = 297;
        t.page_h_mm = 210;
        t.bg_mode = 0;
        t.pages.push_back(detail::make_quad_page(
            L"多样本过程能力 SPC 质检总览", true,
            0, 0, 9, 0, 10, 1, 17, 0
        ));
        out.push_back(std::move(t));
    }

    // 6. Hyperspectral & True-Color Colocalization Report
    {
        ReportTemplate t;
        t.id = L"hyperspectral_coloc";
        t.title = L"高光谱与真彩共定位多模态报告";
        t.category = L"光学 / 拉曼多模态";
        t.desc = L"形貌伪彩 + 3D MRE + 真彩光学共定位卷帘 (kind=16) + 高光谱立方体 (kind=15)";
        t.accent_argb = 0xFFDC2626;
        t.ops = {
            {"level_plane", L"最小二乘平面校平 (LSPL)"}
        };
        t.landscape = true;
        t.page_w_mm = 297;
        t.page_h_mm = 210;
        t.bg_mode = 0;
        t.pages.push_back(detail::make_quad_page(
            L"光学 / 拉曼与三维形貌多模态融合", true,
            0, 0, 1, 0, 16, 0, 15, 0
        ));
        out.push_back(std::move(t));
    }

    return out;
}

inline std::wstring ResolveTemplatesDir(bool createIfMissing = true) {
    const std::wstring exe_dir = mt::detail::resolve_exe_dir();
    if (exe_dir.empty()) return L"";
    const std::wstring dir = exe_dir + L"\\templates";
    if (createIfMissing) {
        const DWORD attr = GetFileAttributesW(dir.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES) {
            CreateDirectoryW(dir.c_str(), nullptr);
        }
    }
    return dir;
}

inline bool SaveTemplateM11tpl(const std::wstring& path, const ReportTemplate& tpl) {
    if (path.empty()) return false;

    detail::TplWriter w;
    w.write_bytes(detail::kMagicHead, 8);
    w.write_u32(detail::kFormatVersion);

    w.write_wstr(tpl.id);
    w.write_wstr(tpl.title);
    w.write_wstr(tpl.category);
    w.write_wstr(tpl.desc);
    w.write_i32(static_cast<int32_t>(tpl.accent_argb));

    w.write_u32(static_cast<uint32_t>(tpl.ops.size()));
    for (const auto& op : tpl.ops) w.write_op(op);

    w.write_f64(tpl.pipe_cfg.iso_cutoff_um);
    w.write_f64(tpl.pipe_cfg.cut_x0);
    w.write_f64(tpl.pipe_cfg.cut_y0);
    w.write_f64(tpl.pipe_cfg.cut_x1);
    w.write_f64(tpl.pipe_cfg.cut_y1);
    w.write_f64(tpl.pipe_cfg.step_x1);
    w.write_f64(tpl.pipe_cfg.step_x2);
    w.write_f64(tpl.pipe_cfg.particle_thresh_pct);
    w.write_f64(tpl.pipe_cfg.particle_min_area_um2);
    w.write_bool(tpl.pipe_cfg.pore_mode);
    w.write_bool(tpl.pipe_cfg.cartesian_y_up);

    w.write_bool(tpl.tol_enabled);
    w.write_i32(static_cast<int32_t>(tpl.tol_param_idx));
    w.write_f64(tpl.tol_min);
    w.write_f64(tpl.tol_max);

    w.write_i32(static_cast<int32_t>(tpl.page_w_mm));
    w.write_i32(static_cast<int32_t>(tpl.page_h_mm));
    w.write_bool(tpl.landscape);
    w.write_i32(static_cast<int32_t>(tpl.bg_mode));

    w.write_u32(static_cast<uint32_t>(tpl.pages.size()));
    for (const auto& pg : tpl.pages) {
        w.write_wstr(pg.title);
        w.write_i32(static_cast<int32_t>(pg.layout_mode));
        for (int i = 0; i < 4; ++i) w.write_bool(pg.frame_visible[i]);
        w.write_i32(static_cast<int32_t>(pg.selected_vp));
        w.write_i32(static_cast<int32_t>(pg.study_mode));
        w.write_bool(pg.landscape_a4);
        w.write_u32(static_cast<uint32_t>(pg.page_bg_color));
        w.write_i32(static_cast<int32_t>(pg.active_frame_idx));
        w.write_bool(pg.show_filepath_banner);
        w.write_f64(pg.cursor_norm_x);
        w.write_f64(pg.cursor_norm_y);
        w.write_bool(pg.prof_zoom_enabled);
        w.write_f64(pg.prof_zoom_x0_um);
        w.write_f64(pg.prof_zoom_x1_um);
        w.write_f64(pg.light_azim_deg);
        w.write_f64(pg.light_elev_deg);
        w.write_bool(pg.show_light_orb);
        w.write_i32(static_cast<int32_t>(pg.caliper_mode));
        w.write_f64(pg.cal_c1);
        w.write_f64(pg.cal_c2);
        w.write_f64(pg.cal2d_x0);
        w.write_f64(pg.cal2d_y0);
        w.write_f64(pg.cal2d_x1);
        w.write_f64(pg.cal2d_y1);
        w.write_f64(pg.step_a1);
        w.write_f64(pg.step_a2);
        w.write_f64(pg.step_b1);
        w.write_f64(pg.step_b2);
        for (int i = 0; i < 3; ++i) w.write_f64(pg.arc_x[i]);

        w.write_u32(static_cast<uint32_t>(pg.frames.size()));
        for (const auto& fr : pg.frames) {
            w.write_i32(static_cast<int32_t>(fr.badge_num));
            w.write_i32(static_cast<int32_t>(fr.kind));
            w.write_i32(static_cast<int32_t>(fr.study_submode));
            w.write_f32(fr.nx);
            w.write_f32(fr.ny);
            w.write_f32(fr.nw);
            w.write_f32(fr.nh);
            w.write_bool(fr.visible);
            w.write_bool(fr.selected);
            w.write_wstr(fr.custom_title);
        }

        w.write_u32(static_cast<uint32_t>(pg.annotations.size()));
        for (const auto& ann : pg.annotations) {
            w.write_i32(static_cast<int32_t>(ann.kind));
            w.write_wstr(ann.text);
            w.write_wstr(ann.image_path);
            w.write_f32(ann.norm_x);
            w.write_f32(ann.norm_y);
            w.write_f32(ann.norm_w);
            w.write_f32(ann.norm_h);
            w.write_u32(static_cast<uint32_t>(ann.bg_col));
            w.write_u32(static_cast<uint32_t>(ann.border_col));
            w.write_f32(ann.target_nx);
            w.write_f32(ann.target_ny);
        }
    }

    // v2 header/footer, robust LUT & dynamic Smr thresholds
    w.write_wstr(tpl.report_title);
    w.write_wstr(tpl.lab_name);
    w.write_wstr(tpl.operator_name);
    w.write_wstr(tpl.instrument_model);
    w.write_bool(tpl.show_header_logo);
    w.write_i32(static_cast<int32_t>(tpl.footer_style));
    w.write_bool(tpl.auto_robust_lut);
    w.write_f64(tpl.pipe_cfg.vol_smr1_pct);
    w.write_f64(tpl.pipe_cfg.vol_smr2_pct);

    // v3 interactive colorbar LUT state (template + per-page)
    detail::write_colorbar_state(w, tpl.colorbar);
    for (const auto& pg : tpl.pages) {
        detail::write_colorbar_state(w, pg.colorbar);
    }

    // v4 SEMI P47 CD/Trench analysis parameters
    detail::write_cd_params(w, tpl.pipe_cfg.cd_params);

    // v5 Shell CAD deviation parameters & SEM colorization config (template + per-page)
    detail::write_shell_cad_params(w, tpl.pipe_cfg.shell_cad_params);
    detail::write_sem_color_cfg(w, tpl.sem_color_cfg);
    for (const auto& pg : tpl.pages) {
        detail::write_sem_color_cfg(w, pg.sem_color_cfg);
    }

    // v6 AFM Force-Indentation & Fiber Analysis config
    detail::write_afm_force_cfg(w, tpl.pipe_cfg.afm_force_cfg);
    detail::write_fiber_cfg(w, tpl.pipe_cfg.fiber_cfg);

    // v7 Stage 22 Thickness, Force Volume & Tomography Cube config
    detail::write_thickness_cfg(w, tpl.pipe_cfg.thickness_cfg);
    detail::write_force_vol_cfg(w, tpl.pipe_cfg.force_vol_cfg);
    detail::write_tomo_cfg(w, tpl.pipe_cfg.tomo_cfg);

    // v8 Stage 23 Page paper_size, 3D pan/ortho, multi-cutlines & per-frame custom styles/axes
    w.write_u32(static_cast<uint32_t>(tpl.pages.size()));
    for (const auto& pg : tpl.pages) {
        detail::write_page_stage23(w, pg);
    }

    // v10 Stage 30A 2D contour overlay flags
    detail::write_page_frame_bool_tree(
        w, tpl.show_contours_2d, tpl.pages,
        &m11::DocPage::show_contours_2d, &m11::StudyFrameItem::custom_contours_2d);

    // v11 Stage 31C locked reference profile per page
    w.write_u32(static_cast<uint32_t>(tpl.pages.size()));
    for (const auto& pg : tpl.pages) {
        w.write_bool(pg.has_ref_profile);
        w.write_f64(pg.ref_ra_um);
        w.write_f64(pg.ref_mean_z);
        const uint32_t cnt = static_cast<uint32_t>((std::min)(pg.ref_profile_y.size(), static_cast<size_t>(65536)));
        w.write_u32(cnt);
        for (uint32_t i = 0; i < cnt; ++i) {
            w.write_f64(pg.ref_profile_y[static_cast<size_t>(i)]);
        }
    }

    // v12 Stage 32B 2D X-Y marginal profiles
    detail::write_page_frame_bool_tree(
        w, tpl.show_xy_marginals_2d, tpl.pages,
        &m11::DocPage::show_xy_marginals_2d, &m11::StudyFrameItem::custom_xy_marginals_2d);

    // v13 Stage 34B+34C 3D solid cutaway & nanometer Z display unit
    w.write_bool(tpl.cutaway_3d);
    w.write_bool(tpl.display_z_in_nm);

    // v14 Stage 35B interactive 2D ROI quick-stats box
    w.write_bool(tpl.show_2d_roi_stats);
    w.write_f64(tpl.roi_nx0);
    w.write_f64(tpl.roi_ny0);
    w.write_f64(tpl.roi_nx1);
    w.write_f64(tpl.roi_ny1);

    const uint32_t crc = detail::calc_crc32(w.buf.data(), w.buf.size());
    w.write_u32(crc);
    w.write_bytes(detail::kMagicTail, 8);

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    const size_t nw = fwrite(w.buf.data(), 1, w.buf.size(), fp);
    fclose(fp);
    return nw == w.buf.size();
}

inline bool LoadTemplateM11tpl(const std::wstring& path, ReportTemplate& out) {
    try {
    return [&]() -> bool {
    if (path.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 file_sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (file_sz < 24 || file_sz > 128LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    std::vector<uint8_t> raw(static_cast<size_t>(file_sz));
    const size_t nr = fread(raw.data(), 1, raw.size(), fp);
    fclose(fp);
    if (nr != raw.size()) return false;

    if (std::memcmp(raw.data(), detail::kMagicHead, 8) != 0) return false;
    if (std::memcmp(raw.data() + raw.size() - 8, detail::kMagicTail, 8) != 0) return false;

    const size_t payload_end = raw.size() - 12;
    detail::TplReader crc_r{raw.data() + payload_end, 4, 0};
    uint32_t stored_crc = 0;
    if (!crc_r.read_u32(stored_crc)) return false;
    if (stored_crc != detail::calc_crc32(raw.data(), payload_end)) return false;

    detail::TplReader r{raw.data(), payload_end, 8};
    uint32_t ver = 0;
    if (!r.read_u32(ver) || ver < 1u || ver > detail::kFormatVersion) return false;

    ReportTemplate tmp;
    int32_t accent = 0, tol_idx = 0, pw = 210, ph = 297, bgm = 0;
    uint32_t n_ops = 0, n_pages = 0;

    if (!r.read_wstr(tmp.id, 4096) ||
        !r.read_wstr(tmp.title, 4096) ||
        !r.read_wstr(tmp.category, 4096) ||
        !r.read_wstr(tmp.desc, 65536) ||
        !r.read_i32(accent) ||
        !r.read_u32(n_ops) || n_ops > 4096u ||
        !r.avail(static_cast<size_t>(n_ops) * 86ULL)) {
        return false;
    }
    tmp.accent_argb = static_cast<int>(accent);
    tmp.ops.resize(n_ops);
    for (uint32_t i = 0; i < n_ops; ++i) {
        if (!r.read_op(tmp.ops[i], ver)) return false;
    }

    if (!r.read_f64(tmp.pipe_cfg.iso_cutoff_um) ||
        !r.read_f64(tmp.pipe_cfg.cut_x0) ||
        !r.read_f64(tmp.pipe_cfg.cut_y0) ||
        !r.read_f64(tmp.pipe_cfg.cut_x1) ||
        !r.read_f64(tmp.pipe_cfg.cut_y1) ||
        !r.read_f64(tmp.pipe_cfg.step_x1) ||
        !r.read_f64(tmp.pipe_cfg.step_x2) ||
        !r.read_f64(tmp.pipe_cfg.particle_thresh_pct) ||
        !r.read_f64(tmp.pipe_cfg.particle_min_area_um2) ||
        !r.read_bool(tmp.pipe_cfg.pore_mode) ||
        !r.read_bool(tmp.pipe_cfg.cartesian_y_up) ||
        !r.read_bool(tmp.tol_enabled) ||
        !r.read_i32(tol_idx) ||
        !r.read_f64(tmp.tol_min) ||
        !r.read_f64(tmp.tol_max) ||
        !r.read_i32(pw) ||
        !r.read_i32(ph) ||
        !r.read_bool(tmp.landscape) ||
        !r.read_i32(bgm) ||
        !r.read_u32(n_pages) || n_pages > 128u ||
        !r.avail(static_cast<size_t>(n_pages) * 160ULL)) {
        return false;
    }
    tmp.tol_param_idx = (std::clamp)(static_cast<int>(tol_idx), 0, mt::kParamCount - 1);
    tmp.page_w_mm = (std::max)(50, static_cast<int>(pw));
    tmp.page_h_mm = (std::max)(50, static_cast<int>(ph));
    tmp.bg_mode = (std::clamp)(static_cast<int>(bgm), 0, 2);

    tmp.pages.resize(n_pages);
    for (uint32_t pi = 0; pi < n_pages; ++pi) {
        auto& pg = tmp.pages[pi];
        int32_t lmode = 2, svp = 0, smode = 0, afi = 0, cmode = 0;
        uint32_t bgc = 0xFFFFFFu, n_fr = 0, n_ann = 0;
        if (!r.read_wstr(pg.title, 65536) || !r.read_i32(lmode)) return false;
        pg.layout_mode = static_cast<int>(lmode);
        for (int i = 0; i < 4; ++i) {
            if (!r.read_bool(pg.frame_visible[i])) return false;
        }
        if (!r.read_i32(svp) || !r.read_i32(smode) ||
            !r.read_bool(pg.landscape_a4) ||
            !r.read_u32(bgc) ||
            !r.read_i32(afi) ||
            !r.read_bool(pg.show_filepath_banner) ||
            !r.read_f64(pg.cursor_norm_x) || !r.read_f64(pg.cursor_norm_y) ||
            !r.read_bool(pg.prof_zoom_enabled) ||
            !r.read_f64(pg.prof_zoom_x0_um) || !r.read_f64(pg.prof_zoom_x1_um) ||
            !r.read_f64(pg.light_azim_deg) || !r.read_f64(pg.light_elev_deg) ||
            !r.read_bool(pg.show_light_orb) ||
            !r.read_i32(cmode) ||
            !r.read_f64(pg.cal_c1) || !r.read_f64(pg.cal_c2) ||
            !r.read_f64(pg.cal2d_x0) || !r.read_f64(pg.cal2d_y0) ||
            !r.read_f64(pg.cal2d_x1) || !r.read_f64(pg.cal2d_y1) ||
            !r.read_f64(pg.step_a1) || !r.read_f64(pg.step_a2) ||
            !r.read_f64(pg.step_b1) || !r.read_f64(pg.step_b2)) {
            return false;
        }
        for (int i = 0; i < 3; ++i) {
            if (!r.read_f64(pg.arc_x[i])) return false;
        }
        pg.selected_vp = static_cast<int>(svp);
        pg.study_mode = static_cast<int>(smode);
        pg.page_bg_color = static_cast<COLORREF>(bgc);
        pg.active_frame_idx = static_cast<int>(afi);
        pg.caliper_mode = static_cast<int>(cmode);

        if (!r.read_u32(n_fr) || n_fr > 64u || !r.avail(static_cast<size_t>(n_fr) * 34ULL)) return false;
        pg.frames.resize(n_fr);
        for (uint32_t fi = 0; fi < n_fr; ++fi) {
            auto& fr = pg.frames[fi];
            int32_t bnum = 1, knd = 0, ssm = 0;
            if (!r.read_i32(bnum) || !r.read_i32(knd) || !r.read_i32(ssm) ||
                !r.read_f32(fr.nx) || !r.read_f32(fr.ny) ||
                !r.read_f32(fr.nw) || !r.read_f32(fr.nh) ||
                !r.read_bool(fr.visible) || !r.read_bool(fr.selected) ||
                !r.read_wstr(fr.custom_title, 4096)) {
                return false;
            }
            fr.badge_num = static_cast<int>(bnum);
            fr.kind = static_cast<int>(knd);
            fr.study_submode = static_cast<int>(ssm);
        }

        if (!r.read_u32(n_ann) || n_ann > 1024u || !r.avail(static_cast<size_t>(n_ann) * 36ULL)) return false;
        pg.annotations.resize(n_ann);
        for (uint32_t ai = 0; ai < n_ann; ++ai) {
            auto& ann = pg.annotations[ai];
            int32_t knd = 0;
            uint32_t bg = 0, bd = 0;
            if (!r.read_i32(knd) ||
                !r.read_wstr(ann.text, 16384) ||
                !r.read_wstr(ann.image_path, 65536) ||
                !r.read_f32(ann.norm_x) || !r.read_f32(ann.norm_y) ||
                !r.read_f32(ann.norm_w) || !r.read_f32(ann.norm_h) ||
                !r.read_u32(bg) || !r.read_u32(bd)) {
                return false;
            }
            ann.kind = static_cast<int>(knd);
            ann.bg_col = static_cast<COLORREF>(bg);
            ann.border_col = static_cast<COLORREF>(bd);
            if (ver >= 9u) {
                if (!r.read_f32(ann.target_nx) || !r.read_f32(ann.target_ny)) return false;
                if (!std::isfinite(ann.target_nx)) ann.target_nx = -1.0f;
                if (!std::isfinite(ann.target_ny)) ann.target_ny = -1.0f;
            } else {
                ann.target_nx = -1.0f;
                ann.target_ny = -1.0f;
            }
        }
    }

    if (ver >= 2u) {
        int32_t fstyle = 0;
        double smr1 = 10.0, smr2 = 80.0;
        if (!r.read_wstr(tmp.report_title, 65536) ||
            !r.read_wstr(tmp.lab_name, 65536) ||
            !r.read_wstr(tmp.operator_name, 65536) ||
            !r.read_wstr(tmp.instrument_model, 65536) ||
            !r.read_bool(tmp.show_header_logo) ||
            !r.read_i32(fstyle) ||
            !r.read_bool(tmp.auto_robust_lut) ||
            !r.read_f64(smr1) || !r.read_f64(smr2)) {
            return false;
        }
        tmp.footer_style = static_cast<int>(fstyle);
        tmp.pipe_cfg.vol_smr1_pct = std::isfinite(smr1) ? (std::clamp)(smr1, 1.0, 95.0) : 10.0;
        tmp.pipe_cfg.vol_smr2_pct = std::isfinite(smr2) ? (std::clamp)(smr2, tmp.pipe_cfg.vol_smr1_pct + 4.0, 99.0) : 80.0;
    }

    if (ver >= 3u) {
        if (!detail::read_colorbar_state(r, tmp.colorbar)) return false;
        if (!r.avail(static_cast<size_t>(n_pages) * detail::kColorbarRecordBytes)) return false;
        for (uint32_t pi = 0; pi < n_pages; ++pi) {
            if (!detail::read_colorbar_state(r, tmp.pages[pi].colorbar)) return false;
        }
    }

    if (ver >= 4u) {
        if (!detail::read_cd_params(r, tmp.pipe_cfg.cd_params)) return false;
    }

    if (ver >= 5u) {
        if (!detail::read_shell_cad_params(r, tmp.pipe_cfg.shell_cad_params)) return false;
        if (!detail::read_sem_color_cfg(r, tmp.sem_color_cfg)) return false;
        for (uint32_t pi = 0; pi < n_pages; ++pi) {
            if (!detail::read_sem_color_cfg(r, tmp.pages[pi].sem_color_cfg)) return false;
        }
    }

    if (ver >= 6u) {
        if (!detail::read_afm_force_cfg(r, tmp.pipe_cfg.afm_force_cfg)) return false;
        if (!detail::read_fiber_cfg(r, tmp.pipe_cfg.fiber_cfg)) return false;
    }

    if (ver >= 7u) {
        if (!detail::read_thickness_cfg(r, tmp.pipe_cfg.thickness_cfg)) return false;
        if (!detail::read_force_vol_cfg(r, tmp.pipe_cfg.force_vol_cfg)) return false;
        if (!detail::read_tomo_cfg(r, tmp.pipe_cfg.tomo_cfg)) return false;
    }

    if (ver >= 8u) {
        uint32_t npg23 = 0;
        if (!r.read_u32(npg23) || npg23 > 128u) return false;
        for (uint32_t pi = 0; pi < npg23; ++pi) {
            m11::DocPage dummy;
            if (!detail::read_page_stage23(r, (pi < tmp.pages.size()) ? tmp.pages[pi] : dummy)) return false;
        }
    }

    if (ver >= 10u) {
        if (!detail::read_page_frame_bool_tree(
                r, tmp.show_contours_2d, tmp.pages,
                &m11::DocPage::show_contours_2d, &m11::StudyFrameItem::custom_contours_2d)) {
            return false;
        }
    } else {
        detail::reset_page_frame_bool_tree(
            tmp.show_contours_2d, tmp.pages,
            &m11::DocPage::show_contours_2d, &m11::StudyFrameItem::custom_contours_2d);
    }

    if (ver >= 11u) {
        uint32_t npg11 = 0;
        if (!r.read_u32(npg11) || npg11 > 128u || !r.avail(static_cast<size_t>(npg11) * 21ULL)) return false;
        for (uint32_t pi = 0; pi < npg11; ++pi) {
            bool hasRef = false;
            double ra = 0.0, mz = 0.0;
            uint32_t cnt = 0;
            if (!r.read_bool(hasRef) || !r.read_f64(ra) || !r.read_f64(mz) ||
                !r.read_u32(cnt) || cnt > 65536u || !r.avail(static_cast<size_t>(cnt) * 8ULL)) {
                return false;
            }
            m11::DocPage dummy;
            m11::DocPage& targetPg = (pi < tmp.pages.size()) ? tmp.pages[pi] : dummy;
            targetPg.has_ref_profile = hasRef;
            targetPg.ref_ra_um = std::isfinite(ra) ? ra : 0.0;
            targetPg.ref_mean_z = std::isfinite(mz) ? mz : 0.0;
            targetPg.ref_profile_y.resize(cnt);
            for (uint32_t i = 0; i < cnt; ++i) {
                if (!r.read_f64(targetPg.ref_profile_y[static_cast<size_t>(i)])) return false;
            }
        }
    } else {
        for (auto& pg : tmp.pages) {
            pg.has_ref_profile = false;
            pg.ref_ra_um = 0.0;
            pg.ref_mean_z = 0.0;
            pg.ref_profile_y.clear();
        }
    }

    if (ver >= 12u) {
        if (!detail::read_page_frame_bool_tree(
                r, tmp.show_xy_marginals_2d, tmp.pages,
                &m11::DocPage::show_xy_marginals_2d, &m11::StudyFrameItem::custom_xy_marginals_2d)) {
            return false;
        }
    } else {
        detail::reset_page_frame_bool_tree(
            tmp.show_xy_marginals_2d, tmp.pages,
            &m11::DocPage::show_xy_marginals_2d, &m11::StudyFrameItem::custom_xy_marginals_2d);
    }

    if (ver >= 13u) {
        if (!r.avail(2ULL) || !r.read_bool(tmp.cutaway_3d) || !r.read_bool(tmp.display_z_in_nm)) {
            return false;
        }
    } else {
        tmp.cutaway_3d = false;
        tmp.display_z_in_nm = false;
    }

    if (ver >= 14u) {
        if (!r.avail(33ULL) ||
            !r.read_bool(tmp.show_2d_roi_stats) ||
            !r.read_f64(tmp.roi_nx0) ||
            !r.read_f64(tmp.roi_ny0) ||
            !r.read_f64(tmp.roi_nx1) ||
            !r.read_f64(tmp.roi_ny1)) {
            return false;
        }
        auto clamp_roi = [](double v, double defVal) -> double {
            return std::isfinite(v) ? (std::clamp)(v, 0.0, 1.0) : defVal;
        };
        tmp.roi_nx0 = clamp_roi(tmp.roi_nx0, 0.25);
        tmp.roi_ny0 = clamp_roi(tmp.roi_ny0, 0.25);
        tmp.roi_nx1 = clamp_roi(tmp.roi_nx1, 0.75);
        tmp.roi_ny1 = clamp_roi(tmp.roi_ny1, 0.75);
    } else {
        tmp.show_2d_roi_stats = false;
        tmp.roi_nx0 = 0.25;
        tmp.roi_ny0 = 0.25;
        tmp.roi_nx1 = 0.75;
        tmp.roi_ny1 = 0.75;
    }

    if (r.pos != payload_end) return false;
    out = std::move(tmp);
    return true;
    }();
    } catch (...) {
        return false;
    }
}

inline std::vector<ReportTemplate> DiscoverUserTemplates(const std::wstring& dir = L"") {
    std::vector<ReportTemplate> out;
    std::wstring scan_dir = dir.empty() ? ResolveTemplatesDir(false) : dir;
    if (scan_dir.empty()) return out;
    if (scan_dir.back() != L'\\' && scan_dir.back() != L'/') scan_dir += L'\\';
    const std::wstring pattern = scan_dir + L"*.m11tpl";

    WIN32_FIND_DATAW fd{};
    HANDLE hf = FindFirstFileW(pattern.c_str(), &fd);
    if (hf == INVALID_HANDLE_VALUE) return out;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        ReportTemplate tpl;
        if (LoadTemplateM11tpl(scan_dir + fd.cFileName, tpl)) {
            out.push_back(std::move(tpl));
        }
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
    return out;
}

template <typename T, typename = void>
struct has_contours_2d_field : std::false_type {};
template <typename T>
struct has_contours_2d_field<T, std::void_t<decltype(std::declval<const T&>().show_contours_2d)>> : std::true_type {};

template <typename T, typename = void>
struct has_xy_marginals_2d_field : std::false_type {};
template <typename T>
struct has_xy_marginals_2d_field<T, std::void_t<decltype(std::declval<const T&>().show_xy_marginals_2d)>> : std::true_type {};

template <typename T, typename = void>
struct has_stage34_fields : std::false_type {};
template <typename T>
struct has_stage34_fields<T, std::void_t<
    decltype(std::declval<const T&>().cutaway_3d),
    decltype(std::declval<const T&>().display_z_in_nm)
>> : std::true_type {};

template <typename T, typename = void>
struct has_stage35_roi_fields : std::false_type {};
template <typename T>
struct has_stage35_roi_fields<T, std::void_t<
    decltype(std::declval<const T&>().show_2d_roi_stats),
    decltype(std::declval<const T&>().roi_nx0),
    decltype(std::declval<const T&>().roi_ny0),
    decltype(std::declval<const T&>().roi_nx1),
    decltype(std::declval<const T&>().roi_ny1)
>> : std::true_type {};

template <typename ViewStateT>
inline void CaptureTemplateHeaderFromViewState(ReportTemplate& tpl, const ViewStateT& vs) {
    detail::capture_step14_tpl_from_vs(tpl, vs);
    if constexpr (has_contours_2d_field<ViewStateT>::value) {
        tpl.show_contours_2d = vs.show_contours_2d;
    }
    if constexpr (has_xy_marginals_2d_field<ViewStateT>::value) {
        tpl.show_xy_marginals_2d = vs.show_xy_marginals_2d;
    }
    if constexpr (has_stage34_fields<ViewStateT>::value) {
        tpl.cutaway_3d = vs.cutaway_3d;
        tpl.display_z_in_nm = vs.display_z_in_nm;
    }
    if constexpr (has_stage35_roi_fields<ViewStateT>::value) {
        tpl.show_2d_roi_stats = vs.show_2d_roi_stats;
        tpl.roi_nx0 = vs.roi_nx0;
        tpl.roi_ny0 = vs.roi_ny0;
        tpl.roi_nx1 = vs.roi_nx1;
        tpl.roi_ny1 = vs.roi_ny1;
    }
}

inline void ApplyTemplateToViewState(
    const ReportTemplate& tpl,
    std::vector<mt::OpRecord>& io_ops,
    mt::PipelineConfig& io_cfg,
    m11::CanvasViewState& io_vs
) {
    io_ops = tpl.ops;
    io_cfg = tpl.pipe_cfg;
    io_vs.bg_mode = (std::clamp)(tpl.bg_mode, 0, 2);
    io_vs.landscape_a4 = tpl.landscape;

    if (!tpl.pages.empty()) {
        io_vs.pages = tpl.pages;
        io_vs.current_page = 0;
        io_vs.load_page_state(0);
        io_vs.switch_to_page(0);
    } else {
        io_vs.apply_template_layout(2);
        io_vs.show_contours_2d = tpl.show_contours_2d;
        io_vs.show_xy_marginals_2d = tpl.show_xy_marginals_2d;
    }
    io_vs.cutaway_3d = tpl.cutaway_3d;
    io_vs.display_z_in_nm = tpl.display_z_in_nm;
    io_vs.show_2d_roi_stats = tpl.show_2d_roi_stats;
    io_vs.roi_nx0 = tpl.roi_nx0;
    io_vs.roi_ny0 = tpl.roi_ny0;
    io_vs.roi_nx1 = tpl.roi_nx1;
    io_vs.roi_ny1 = tpl.roi_ny1;
    detail::apply_step14_tpl_to_vs(tpl, io_vs);
    io_vs.applied_ops_snapshot = io_ops;
}

} // namespace m11::tpl
