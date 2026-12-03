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

namespace m11::project {

struct PortableProjectData {
    mt::StudiableGrid base_grid;
    std::vector<mt::OpRecord> ops;
    std::vector<mt::OpRecord> redo_ops;
    std::vector<mt::CustomUserVar> user_vars;
    mt::PipelineConfig pipe_cfg;
    bool tol_enabled = false;
    int tol_param_idx = 0;
    double tol_min = 0.0;
    double tol_max = 0.0;
    m11::CanvasViewState view_state;
};

namespace detail {

inline constexpr char kMagicHead[8] = {'M', '1', '1', 'P', 'R', 'O', 'J', '1'};
inline constexpr char kMagicTail[8] = {'M', '1', '1', 'E', 'N', 'D', '0', '1'};
inline constexpr uint32_t kFormatVersion = 19u;

inline uint32_t calc_crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint32_t>(data[i]);
        for (int b = 0; b < 8; ++b) {
            const uint32_t mask = static_cast<uint32_t>(-static_cast<int32_t>(crc & 1u));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

class BinWriter {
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
        uint8_t b[4] = {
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
        // v2 aux grid fields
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

    void write_user_var(const mt::CustomUserVar& uv) {
        write_wstr(uv.name);
        write_wstr(uv.expr);
        write_wstr(uv.unit);
        write_f64(uv.value);
    }
};

class BinReader {
public:
    const uint8_t* data = nullptr;
    size_t size = 0;
    size_t pos = 0;

    bool avail(size_t n) const {
        return pos <= size && n <= (size - pos);
    }

    bool read_bytes(void* dst, size_t n) {
        if (!avail(n)) return false;
        if (n > 0) std::memcpy(dst, data + pos, n);
        pos += n;
        return true;
    }

    bool read_u8(uint8_t& v) {
        if (!avail(1)) return false;
        v = data[pos++];
        return true;
    }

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

    static bool is_valid_grid_dims(int32_t nx, int32_t ny, uint64_t cnt) {
        if (nx == 0 && ny == 0 && cnt == 0) return true;
        if (nx < 1 || ny < 1) return false;
        if (ny == 1) {
            return nx <= 1048576 && cnt == static_cast<uint64_t>(nx);
        }
        return nx <= 8192 && ny <= 8192 &&
               cnt == static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny);
    }

    bool read_op(mt::OpRecord& op, uint32_t ver) {
        if (!read_str(op.op_id, 4096) ||
            !read_wstr(op.label, 65536) ||
            !read_f64(op.cutoff_um) ||
            !read_bool(op.waviness_band) ||
            !read_f64(op.cpp_ms) ||
            !read_f64(op.p1) ||
            !read_f64(op.p2) ||
            !read_f64(op.p3) ||
            !read_bool(op.flag1)) {
            return false;
        }
        if (ver >= 2u) {
            int32_t anx = 0, any = 0;
            uint64_t az_cnt = 0;
            if (!read_i32(anx) ||
                !read_i32(any) ||
                !read_f64(op.aux_dx_um) ||
                !read_f64(op.aux_dy_um) ||
                !read_wstr(op.aux_name, 65536) ||
                !read_u64(az_cnt)) {
                return false;
            }
            if (!is_valid_grid_dims(anx, any, az_cnt)) return false;
            if (az_cnt > 67108864ULL || !avail(static_cast<size_t>(az_cnt) * 8ULL)) return false;
            op.aux_nx = anx;
            op.aux_ny = any;
            op.aux_z_um.resize(static_cast<size_t>(az_cnt));
            for (uint64_t i = 0; i < az_cnt; ++i) {
                if (!read_f64(op.aux_z_um[static_cast<size_t>(i)])) return false;
            }
        }
        if (ver >= 13u) {
            if (!read_f64(op.aux_p1)) return false;
        } else {
            op.aux_p1 = 0.0;
        }
        if (ver >= 14u) {
            if (!read_bool(op.enabled)) return false;
        } else {
            op.enabled = true;
        }
        return true;
    }

    bool read_user_var(mt::CustomUserVar& uv) {
        return read_wstr(uv.name, 4096) &&
               read_wstr(uv.expr, 65536) &&
               read_wstr(uv.unit, 4096) &&
               read_f64(uv.value);
    }
};

template <typename T, typename = void>
struct has_step14_vs_fields : std::false_type {};

template <typename T>
struct has_step14_vs_fields<T, std::void_t<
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
inline void write_step14_vs_fields(BinWriter& w, const ViewStateT& vs) {
    if constexpr (has_step14_vs_fields<ViewStateT>::value) {
        w.write_bool(vs.auto_robust_lut);
        w.write_f64(vs.vol_smr1_pct);
        w.write_f64(vs.vol_smr2_pct);
        w.write_wstr(vs.report_title);
        w.write_wstr(vs.lab_name);
        w.write_wstr(vs.operator_name);
        w.write_wstr(vs.instrument_model);
        w.write_bool(vs.show_header_logo);
        w.write_i32(static_cast<int32_t>(vs.footer_style));
    } else {
        w.write_bool(false);
        w.write_f64(10.0);
        w.write_f64(80.0);
        w.write_wstr(L"\x8868\x9762\x5f62\x8c8c\x6d4b\x91cf\x5206\x6790\x62a5\x544a");
        w.write_wstr(L"");
        w.write_wstr(L"");
        w.write_wstr(L"");
        w.write_bool(true);
        w.write_i32(0);
    }
}

template <typename ViewStateT>
inline bool read_step14_vs_fields(BinReader& r, ViewStateT& vs) {
    bool robust = false, show_logo = true;
    double smr1 = 10.0, smr2 = 80.0;
    std::wstring rtitle, lab, oper, inst;
    int32_t fstyle = 0;
    if (!r.read_bool(robust) ||
        !r.read_f64(smr1) || !r.read_f64(smr2) ||
        !r.read_wstr(rtitle, 65536) ||
        !r.read_wstr(lab, 65536) ||
        !r.read_wstr(oper, 65536) ||
        !r.read_wstr(inst, 65536) ||
        !r.read_bool(show_logo) ||
        !r.read_i32(fstyle)) {
        return false;
    }
    if constexpr (has_step14_vs_fields<ViewStateT>::value) {
        vs.auto_robust_lut = robust;
        vs.vol_smr1_pct = std::isfinite(smr1) ? (std::clamp)(smr1, 1.0, 95.0) : 10.0;
        vs.vol_smr2_pct = std::isfinite(smr2) ? (std::clamp)(smr2, vs.vol_smr1_pct + 4.0, 99.0) : 80.0;
        vs.report_title = std::move(rtitle);
        vs.lab_name = std::move(lab);
        vs.operator_name = std::move(oper);
        vs.instrument_model = std::move(inst);
        vs.show_header_logo = show_logo;
        vs.footer_style = static_cast<int>(fstyle);
    }
    return true;
}

inline constexpr size_t kColorbarRecordBytes = 112ULL;

inline void write_colorbar_state(BinWriter& w, const m11::lut::InteractiveColorbarState& cb) {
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

inline bool read_colorbar_state(BinReader& r, m11::lut::InteractiveColorbarState& cb) {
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

inline void write_cd_params(BinWriter& w, const m11::cdtrench::CdTrenchParams& cd) {
    w.write_i32(static_cast<int32_t>(cd.orientation));
    w.write_i32(static_cast<int32_t>(cd.polarity));
    w.write_f64(cd.thr_bot_pct);
    w.write_f64(cd.thr_mid_pct);
    w.write_f64(cd.thr_top_pct);
    w.write_u64(0ULL);
}

inline bool read_cd_params(BinReader& r, m11::cdtrench::CdTrenchParams& cd) {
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

inline void write_shell_cad_params(BinWriter& w, const m11::shellcad::ShellCadParams& sc) {
    w.write_i32(static_cast<int32_t>(sc.nominal_mode));
    w.write_wstr(sc.nominal_path);
    w.write_bool(sc.enable_icp);
    w.write_f64(sc.tol_um);
}

inline bool read_shell_cad_params(BinReader& r, m11::shellcad::ShellCadParams& sc) {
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

inline void write_sem_color_cfg(BinWriter& w, const m11::sem::SemColorizeConfig& cfg) {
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

inline bool read_sem_color_cfg(BinReader& r, m11::sem::SemColorizeConfig& cfg) {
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

inline void write_afm_force_cfg(BinWriter& w, const m11::spip::ForceCurveConfig& fc) {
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

inline bool read_afm_force_cfg(BinReader& r, m11::spip::ForceCurveConfig& fc) {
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

inline void write_fiber_cfg(BinWriter& w, const m11::spip::FiberAnalysisConfig& fb) {
    w.write_bool(fb.auto_otsu);
    w.write_f64(fb.threshold_pct);
    w.write_f64(fb.smooth_sigma);
    w.write_bool(fb.invert_dark_fibers);
    w.write_i32(static_cast<int32_t>(fb.min_branch_px));
    w.write_i32(static_cast<int32_t>(fb.hist_bins));
}

inline bool read_fiber_cfg(BinReader& r, m11::spip::FiberAnalysisConfig& fb) {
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

inline void write_thickness_cfg(BinWriter& w, const m11::stage22::ThicknessConfig& tc) {
    w.write_i32(static_cast<int32_t>(tc.source_mode));
    w.write_f64(tc.nominal_thickness_um);
    w.write_f64(tc.envelope_window_um);
    w.write_f64(tc.band_y_upper);
    w.write_f64(tc.band_y_lower);
    w.write_wstr(tc.lower_profile_path);
}

inline bool read_thickness_cfg(BinReader& r, m11::stage22::ThicknessConfig& tc) {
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

inline void write_force_vol_cfg(BinWriter& w, const m11::stage22::ForceVolumeConfig& fv) {
    w.write_wstr(fv.source_path);
    w.write_i32(static_cast<int32_t>(fv.model_type));
    w.write_f64(fv.spring_k_n_per_m);
    w.write_f64(fv.tip_radius_nm);
    w.write_f64(fv.poisson_nu);
    w.write_f64(fv.sensitivity_nm_per_v);
    w.write_i32(static_cast<int32_t>(fv.sel_ix));
    w.write_i32(static_cast<int32_t>(fv.sel_iy));
}

inline bool read_force_vol_cfg(BinReader& r, m11::stage22::ForceVolumeConfig& fv) {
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

inline void write_tomo_cfg(BinWriter& w, const m11::stage22::TomographyConfig& tc) {
    w.write_wstr(tc.source_path);
    w.write_i32(static_cast<int32_t>(tc.active_channel));
    w.write_i32(static_cast<int32_t>(tc.slice_x));
    w.write_i32(static_cast<int32_t>(tc.slice_y));
    w.write_i32(static_cast<int32_t>(tc.slice_z));
    w.write_f64(tc.iso_thresh_pct);
    w.write_bool(tc.mip_composite);
}

inline bool read_tomo_cfg(BinReader& r, m11::stage22::TomographyConfig& tc) {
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

inline void write_frame_stage23(BinWriter& w, const m11::StudyFrameItem& fr) {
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

inline bool read_frame_stage23(BinReader& r, m11::StudyFrameItem& fr) {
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

inline void write_cutlines_stage23(BinWriter& w, const std::vector<std::array<double, 4>>& cls) {
    const uint32_t n = static_cast<uint32_t>((std::min)(cls.size(), static_cast<size_t>(256)));
    w.write_u32(n);
    for (uint32_t i = 0; i < n; ++i) {
        for (int k = 0; k < 4; ++k) w.write_f64(cls[i][static_cast<size_t>(k)]);
    }
}

inline bool read_cutlines_stage23(BinReader& r, std::vector<std::array<double, 4>>& cls) {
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

inline void write_page_stage23(BinWriter& w, const m11::DocPage& pg) {
    w.write_i32(static_cast<int32_t>(pg.paper_size));
    w.write_f64(pg.pan_3d_x);
    w.write_f64(pg.pan_3d_y);
    w.write_bool(pg.ortho_3d);
    write_cutlines_stage23(w, pg.extra_cutlines);
    w.write_u32(static_cast<uint32_t>(pg.frames.size()));
    for (const auto& fr : pg.frames) write_frame_stage23(w, fr);
}

inline bool read_page_stage23(BinReader& r, m11::DocPage& pg) {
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

template <typename RefHolderT>
inline void write_ref_profile_v16(BinWriter& w, const RefHolderT& holder) {
    w.write_bool(holder.has_ref_profile);
    w.write_f64(holder.ref_ra_um);
    w.write_f64(holder.ref_mean_z);
    const uint32_t cnt = static_cast<uint32_t>((std::min)(holder.ref_profile_y.size(), static_cast<size_t>(65536)));
    w.write_u32(cnt);
    for (uint32_t i = 0; i < cnt; ++i) {
        w.write_f64(holder.ref_profile_y[static_cast<size_t>(i)]);
    }
}

template <typename RefHolderT>
inline bool read_ref_profile_v16(BinReader& r, RefHolderT& holder) {
    if (!r.avail(21ULL)) return false;
    bool hasRef = false;
    double ra = 0.0, mz = 0.0;
    uint32_t cnt = 0;
    if (!r.read_bool(hasRef) || !r.read_f64(ra) || !r.read_f64(mz) ||
        !r.read_u32(cnt) || cnt > 65536u || !r.avail(static_cast<size_t>(cnt) * 8ULL)) {
        return false;
    }
    holder.has_ref_profile = hasRef;
    holder.ref_ra_um = std::isfinite(ra) ? ra : 0.0;
    holder.ref_mean_z = std::isfinite(mz) ? mz : 0.0;
    holder.ref_profile_y.resize(cnt);
    for (uint32_t i = 0; i < cnt; ++i) {
        if (!r.read_f64(holder.ref_profile_y[static_cast<size_t>(i)])) return false;
    }
    return true;
}

inline void write_page_frame_bool_tree(
    BinWriter& w,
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
    BinReader& r,
    bool& rootVal,
    std::vector<m11::DocPage>& pages,
    bool m11::DocPage::* pgField,
    bool m11::StudyFrameItem::* frField
) {
    if (!r.avail(5ULL)) return false;
    if (!r.read_bool(rootVal)) return false;
    uint32_t npg = 0;
    if (!r.read_u32(npg) || npg > 1024u || !r.avail(static_cast<size_t>(npg) * 5ULL)) return false;
    for (uint32_t p = 0; p < npg; ++p) {
        bool pgVal = false;
        uint32_t nfr = 0;
        if (!r.read_bool(pgVal) || !r.read_u32(nfr) || nfr > 256u || !r.avail(static_cast<size_t>(nfr))) {
            return false;
        }
        if (p < pages.size()) pages[p].*pgField = pgVal;
        for (uint32_t fi = 0; fi < nfr; ++fi) {
            bool frVal = false;
            if (!r.read_bool(frVal)) return false;
            if (p < pages.size() && fi < pages[p].frames.size()) {
                pages[p].frames[fi].*frField = frVal;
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

} // namespace detail

inline bool SaveProjectM11(const std::wstring& path, const PortableProjectData& in) {
    if (path.empty()) return false;

    m11::CanvasViewState vs = in.view_state;
    vs.save_current_page_state();

    detail::BinWriter w;
    w.write_bytes(detail::kMagicHead, 8);
    w.write_u32(detail::kFormatVersion);

    // 1. base_grid (lossless IEEE-754 doubles incl. NaN)
    w.write_wstr(in.base_grid.name);
    w.write_wstr(in.base_grid.filepath);
    w.write_wstr(in.base_grid.synth_id);
    w.write_wstr(in.base_grid.format_magic);
    w.write_wstr(in.base_grid.type_label);
    w.write_i32(static_cast<int32_t>(in.base_grid.studiable_type));
    w.write_i32(static_cast<int32_t>(in.base_grid.nx));
    w.write_i32(static_cast<int32_t>(in.base_grid.ny));
    w.write_f64(in.base_grid.dx_um);
    w.write_f64(in.base_grid.dy_um);
    w.write_i32(static_cast<int32_t>(in.base_grid.nmp_initial));
    w.write_bool(in.base_grid.binary_header_verified);
    w.write_f64(in.base_grid.load_ms);
    w.write_bool(in.base_grid.has_raw_z_bounds);
    w.write_f64(in.base_grid.raw_z_min_um);
    w.write_f64(in.base_grid.raw_z_max_um);
    w.write_f64(in.base_grid.raw_z_span_um);
    w.write_u64(static_cast<uint64_t>(in.base_grid.z_um.size()));
    for (double v : in.base_grid.z_um) {
        w.write_f64(v);
    }

    // 2. ops & redo_ops
    w.write_u32(static_cast<uint32_t>(in.ops.size()));
    for (const auto& op : in.ops) w.write_op(op);
    w.write_u32(static_cast<uint32_t>(in.redo_ops.size()));
    for (const auto& op : in.redo_ops) w.write_op(op);

    // 3. user_vars
    w.write_u32(static_cast<uint32_t>(in.user_vars.size()));
    for (const auto& uv : in.user_vars) w.write_user_var(uv);

    // 4. pipe_cfg
    w.write_f64(in.pipe_cfg.iso_cutoff_um);
    w.write_f64(in.pipe_cfg.cut_x0);
    w.write_f64(in.pipe_cfg.cut_y0);
    w.write_f64(in.pipe_cfg.cut_x1);
    w.write_f64(in.pipe_cfg.cut_y1);
    w.write_f64(in.pipe_cfg.step_x1);
    w.write_f64(in.pipe_cfg.step_x2);
    w.write_f64(in.pipe_cfg.particle_thresh_pct);
    w.write_bool(in.pipe_cfg.pore_mode);
    w.write_bool(in.pipe_cfg.cartesian_y_up);

    // 5. tolerance
    w.write_bool(in.tol_enabled);
    w.write_i32(static_cast<int32_t>(in.tol_param_idx));
    w.write_f64(in.tol_min);
    w.write_f64(in.tol_max);

    // 6. view_state global flags + active/current parameters
    w.write_bool(vs.dark_theme);
    w.write_i32(static_cast<int32_t>(vs.selected_vp));
    w.write_i32(static_cast<int32_t>(vs.palette_idx));
    w.write_bool(vs.pal_invert);
    w.write_i32(static_cast<int32_t>(vs.study_mode));
    w.write_i32(static_cast<int32_t>(vs.layout_mode));
    for (int i = 0; i < 4; ++i) w.write_bool(vs.frame_visible[i]);
    w.write_bool(vs.fullscreen_frame);
    w.write_bool(vs.frame_border);
    w.write_bool(vs.frame_fill);
    w.write_bool(vs.frame_title);
    w.write_bool(vs.cursor_active);
    w.write_bool(vs.colorbar_hist);
    w.write_bool(vs.show_dots);
    w.write_bool(vs.show_grid_lines);
    w.write_bool(vs.snap_grid);
    w.write_bool(vs.show_margins);
    w.write_bool(vs.show_nonprint);
    w.write_bool(vs.doc_locked);
    w.write_bool(vs.landscape_a4);
    w.write_f64(vs.page_zoom);
    w.write_i32(static_cast<int32_t>(vs.bg_mode));
    w.write_bool(vs.continuous_pages);
    w.write_f64(vs.scroll_x);
    w.write_f64(vs.scroll_y);
    w.write_u32(static_cast<uint32_t>(vs.page_bg_color));
    w.write_wstr(vs.user_info_text);
    w.write_i32(static_cast<int32_t>(vs.active_frame_idx));
    w.write_i32(static_cast<int32_t>(vs.selected_annot_idx));
    w.write_bool(vs.show_filepath_banner);
    w.write_f64(vs.cursor_norm_x);
    w.write_f64(vs.cursor_norm_y);
    w.write_bool(vs.prof_zoom_enabled);
    w.write_f64(vs.prof_zoom_x0_um);
    w.write_f64(vs.prof_zoom_x1_um);
    w.write_f64(vs.light_azim_deg);
    w.write_f64(vs.light_elev_deg);
    w.write_bool(vs.show_light_orb);
    w.write_i32(static_cast<int32_t>(vs.caliper_mode));
    w.write_f64(vs.cal_c1);
    w.write_f64(vs.cal_c2);
    w.write_f64(vs.cal2d_x0);
    w.write_f64(vs.cal2d_y0);
    w.write_f64(vs.cal2d_x1);
    w.write_f64(vs.cal2d_y1);
    w.write_f64(vs.step_a1);
    w.write_f64(vs.step_a2);
    w.write_f64(vs.step_b1);
    w.write_f64(vs.step_b2);
    for (int k = 0; k < 3; ++k) w.write_f64(vs.arc_x[k]);
    w.write_wstr(vs.doc_note);
    for (int i = 0; i < 4; ++i) w.write_wstr(vs.vp_titles[i]);
    w.write_f64(vs.z_amp);
    w.write_bool(vs.wireframe);
    w.write_f64(vs.rot_yaw);
    w.write_f64(vs.rot_pitch);
    w.write_f64(vs.zoom_3d);
    w.write_f64(vs.cut_x0);
    w.write_f64(vs.cut_y0);
    w.write_f64(vs.cut_x1);
    w.write_f64(vs.cut_y1);
    w.write_f64(vs.step_x1);
    w.write_f64(vs.step_x2);
    w.write_bool(vs.band_p);
    w.write_bool(vs.band_w);
    w.write_bool(vs.band_r);
    w.write_i32(static_cast<int32_t>(vs.current_page));

    w.write_u32(static_cast<uint32_t>(vs.applied_ops_snapshot.size()));
    for (const auto& op : vs.applied_ops_snapshot) w.write_op(op);
    w.write_u32(static_cast<uint32_t>(vs.custom_vars_snapshot.size()));
    for (const auto& uv : vs.custom_vars_snapshot) w.write_user_var(uv);

    // 7. All DocPages + StudyFrameItems + DocAnnotations
    w.write_u32(static_cast<uint32_t>(vs.pages.size()));
    for (const auto& pg : vs.pages) {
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
        for (int k = 0; k < 3; ++k) w.write_f64(pg.arc_x[k]);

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

    // 7. v2 multimodal state (hyperspectral cube, colocalization layer & 3D overlay toggle)
    {
        const auto& hc = in.view_state.hyper_cube;
        w.write_i32(static_cast<int32_t>(hc.nx));
        w.write_i32(static_cast<int32_t>(hc.ny));
        w.write_i32(static_cast<int32_t>(hc.nl));
        w.write_f64(hc.dx_um);
        w.write_f64(hc.dy_um);
        w.write_u32(static_cast<uint32_t>(hc.lambda_axis.size()));
        for (double lam : hc.lambda_axis) {
            w.write_f64(lam);
        }
        w.write_wstr(hc.axis_unit);
        w.write_wstr(hc.name);
        w.write_u64(static_cast<uint64_t>(hc.data.size()));
        for (float fv : hc.data) {
            w.write_f32(fv);
        }
        w.write_f64(hc.cursor_x);
        w.write_f64(hc.cursor_y);
        w.write_i32(static_cast<int32_t>(hc.band_lo));
        w.write_i32(static_cast<int32_t>(hc.band_hi));
        w.write_bool(hc.rgb_composite);
        w.write_i32(static_cast<int32_t>(hc.rgb_bands[0]));
        w.write_i32(static_cast<int32_t>(hc.rgb_bands[1]));
        w.write_i32(static_cast<int32_t>(hc.rgb_bands[2]));

        const auto& cl = in.view_state.coloc_layer;
        w.write_bool(cl.active);
        w.write_bool(cl.wipe_mode);
        w.write_f64(cl.wipe_x);
        w.write_f64(cl.alpha);
        w.write_f64(cl.shift_x_px);
        w.write_f64(cl.shift_y_px);
        w.write_f64(cl.rot_deg);
        w.write_f64(cl.scale);
        w.write_i32(static_cast<int32_t>(cl.w));
        w.write_i32(static_cast<int32_t>(cl.h));
        w.write_u64(static_cast<uint64_t>(cl.rgb.size()));
        if (!cl.rgb.empty()) {
            w.write_bytes(cl.rgb.data(), cl.rgb.size());
        }
        w.write_f64(cl.pearson_r);
        w.write_wstr(cl.source_name);

        w.write_bool(in.view_state.coloc_overlay_3d);
    }

    // 8. v3 batch SPC summary
    {
        const auto& spc = in.view_state.batch_spc;
        w.write_bool(spc.active);
        w.write_i32(static_cast<int32_t>(spc.param_idx));
        w.write_wstr(spc.param_name);
        w.write_wstr(spc.param_unit);
        w.write_bool(spc.has_tol);
        w.write_f64(spc.lcl);
        w.write_f64(spc.ucl);
        w.write_f64(spc.mean);
        w.write_f64(spc.stddev);
        w.write_f64(spc.min_val);
        w.write_f64(spc.max_val);
        w.write_f64(spc.range_val);
        w.write_f64(spc.pass_rate_pct);
        w.write_f64(spc.cp);
        w.write_f64(spc.cpk);
        w.write_u32(static_cast<uint32_t>(spc.rows.size()));
        for (const auto& row : spc.rows) {
            w.write_wstr(row.name);
            w.write_wstr(row.path);
            w.write_bool(row.ok);
            w.write_f64(row.param_val);
            w.write_f64(row.sa);
            w.write_f64(row.sq);
            w.write_f64(row.sz);
            w.write_bool(row.pass);
        }
    }

    // 9. v4 particle filter threshold
    w.write_f64(in.pipe_cfg.particle_min_area_um2);

    // 10. v5 mask & waterfall extension header
    {
        uint32_t mask_op_count = 0;
        for (const auto& op : in.ops) {
            if (op.op_id == "edit_mask") ++mask_op_count;
        }
        uint32_t wf_cnt = 0;
        if (vs.pages.empty()) {
            for (const auto& fr : vs.frames) {
                if (fr.kind == 19) ++wf_cnt;
            }
        } else {
            for (const auto& pg : vs.pages) {
                for (const auto& fr : pg.frames) {
                    if (fr.kind == 19) ++wf_cnt;
                }
            }
        }
        const bool has_edit_mask = (mask_op_count > 0);
        const uint32_t ext_flags = (has_edit_mask ? 1u : 0u) | (wf_cnt > 0 ? 2u : 0u);
        w.write_bool(has_edit_mask);
        w.write_u32(mask_op_count);
        w.write_u32(ext_flags);
    }

    // 11. v6 dynamic Smr volume thresholds, robust LUT & report header/footer metadata
    {
        w.write_f64(in.pipe_cfg.vol_smr1_pct);
        w.write_f64(in.pipe_cfg.vol_smr2_pct);
        detail::write_step14_vs_fields(w, vs);
    }

    // 12. v7 ISO 12085 Motif A/B limits
    {
        w.write_f64(in.pipe_cfg.motif_a_um);
        w.write_f64(in.pipe_cfg.motif_b_um);
    }

    // 13. v8 interactive colorbar LUT state (global + per-page)
    {
        detail::write_colorbar_state(w, vs.colorbar);
        for (const auto& pg : vs.pages) {
            detail::write_colorbar_state(w, pg.colorbar);
        }
    }

    // 14. v9 SEMI P47 CD/Trench analysis parameters
    detail::write_cd_params(w, in.pipe_cfg.cd_params);

    // 15. v10 Shell CAD deviation parameters & SEM colorization config (global + per-page)
    {
        detail::write_shell_cad_params(w, in.pipe_cfg.shell_cad_params);
        detail::write_sem_color_cfg(w, vs.sem_color_cfg);
        for (const auto& pg : vs.pages) {
            detail::write_sem_color_cfg(w, pg.sem_color_cfg);
        }
    }

    // 16. v11 AFM Force-Indentation & Fiber Analysis config
    {
        detail::write_afm_force_cfg(w, in.pipe_cfg.afm_force_cfg);
        detail::write_fiber_cfg(w, in.pipe_cfg.fiber_cfg);
    }

    // 17. v12 Stage 22 Thickness, Force Volume & Tomography Cube config
    {
        detail::write_thickness_cfg(w, in.pipe_cfg.thickness_cfg);
        detail::write_force_vol_cfg(w, in.pipe_cfg.force_vol_cfg);
        detail::write_tomo_cfg(w, in.pipe_cfg.tomo_cfg);
    }

    // 18. v13 Stage 23 Paper size, screen_frames_only, 3D pan/ortho, multi-cutlines & per-frame styles/axes
    {
        w.write_i32(static_cast<int32_t>(vs.paper_size));
        w.write_bool(vs.screen_frames_only);
        w.write_f64(vs.pan_3d_x);
        w.write_f64(vs.pan_3d_y);
        w.write_bool(vs.ortho_3d);
        detail::write_cutlines_stage23(w, vs.extra_cutlines);
        w.write_u32(static_cast<uint32_t>(vs.pages.size()));
        for (const auto& pg : vs.pages) {
            detail::write_page_stage23(w, pg);
        }
    }

    // 19. v15 Stage 30A 2D contour overlay flags (global, per-page & per-frame)
    detail::write_page_frame_bool_tree(
        w, vs.show_contours_2d, vs.pages,
        &m11::DocPage::show_contours_2d, &m11::StudyFrameItem::custom_contours_2d);

    // 20. v16 Stage 31C locked reference profile (global & per-page)
    {
        detail::write_ref_profile_v16(w, vs);
        w.write_u32(static_cast<uint32_t>(vs.pages.size()));
        for (const auto& pg : vs.pages) {
            detail::write_ref_profile_v16(w, pg);
        }
    }

    // 21. v17 Stage 32B 2D X-Y marginal profiles (global, per-page & per-frame)
    detail::write_page_frame_bool_tree(
        w, vs.show_xy_marginals_2d, vs.pages,
        &m11::DocPage::show_xy_marginals_2d, &m11::StudyFrameItem::custom_xy_marginals_2d);

    // 22. v18 Stage 34B+34C 3D solid cutaway & nanometer Z display unit
    {
        w.write_bool(vs.cutaway_3d);
        w.write_bool(vs.display_z_in_nm);
    }

    // 23. v19 Stage 35B interactive 2D ROI quick-stats box
    {
        w.write_bool(vs.show_2d_roi_stats);
        w.write_f64(vs.roi_nx0);
        w.write_f64(vs.roi_ny0);
        w.write_f64(vs.roi_nx1);
        w.write_f64(vs.roi_ny1);
    }

    const uint32_t crc = detail::calc_crc32(w.buf.data(), w.buf.size());
    w.write_u32(crc);
    w.write_bytes(detail::kMagicTail, 8);

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    const size_t nw = fwrite(w.buf.data(), 1, w.buf.size(), fp);
    fclose(fp);
    return nw == w.buf.size();
}

inline bool LoadProjectM11(const std::wstring& path, PortableProjectData& out) {
    try {
    return [&]() -> bool {
    if (path.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 file_sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (file_sz < 24 || file_sz > 512LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    std::vector<uint8_t> raw(static_cast<size_t>(file_sz));
    const size_t nr = fread(raw.data(), 1, raw.size(), fp);
    fclose(fp);
    if (nr != raw.size()) return false;

    if (std::memcmp(raw.data(), detail::kMagicHead, 8) != 0) return false;
    if (std::memcmp(raw.data() + raw.size() - 8, detail::kMagicTail, 8) != 0) return false;

    const size_t payload_end = raw.size() - 12; // exclude 4-byte CRC32 + 8-byte tail marker
    detail::BinReader crc_reader{raw.data() + payload_end, 4, 0};
    uint32_t stored_crc = 0;
    if (!crc_reader.read_u32(stored_crc)) return false;
    const uint32_t actual_crc = detail::calc_crc32(raw.data(), payload_end);
    if (stored_crc != actual_crc) return false;

    detail::BinReader r{raw.data(), payload_end, 8};
    uint32_t ver = 0;
    if (!r.read_u32(ver) || ver < 1u || ver > detail::kFormatVersion) return false;
    const size_t min_op_bytes = (ver >= 2u) ? 86ULL : 50ULL;

    PortableProjectData tmp;

    // 1. base_grid
    int32_t stype = 2, nx = 0, ny = 0, nmp_init = 0;
    uint64_t z_cnt = 0;
    if (!r.read_wstr(tmp.base_grid.name, 65536) ||
        !r.read_wstr(tmp.base_grid.filepath, 65536) ||
        !r.read_wstr(tmp.base_grid.synth_id, 65536) ||
        !r.read_wstr(tmp.base_grid.format_magic, 4096) ||
        !r.read_wstr(tmp.base_grid.type_label, 4096) ||
        !r.read_i32(stype) ||
        !r.read_i32(nx) ||
        !r.read_i32(ny) ||
        !r.read_f64(tmp.base_grid.dx_um) ||
        !r.read_f64(tmp.base_grid.dy_um) ||
        !r.read_i32(nmp_init) ||
        !r.read_bool(tmp.base_grid.binary_header_verified) ||
        !r.read_f64(tmp.base_grid.load_ms) ||
        !r.read_bool(tmp.base_grid.has_raw_z_bounds) ||
        !r.read_f64(tmp.base_grid.raw_z_min_um) ||
        !r.read_f64(tmp.base_grid.raw_z_max_um) ||
        !r.read_f64(tmp.base_grid.raw_z_span_um) ||
        !r.read_u64(z_cnt)) {
        return false;
    }
    if (!detail::BinReader::is_valid_grid_dims(nx, ny, z_cnt)) return false;
    if (z_cnt > 67108864ULL || !r.avail(static_cast<size_t>(z_cnt) * 8ULL)) return false;

    tmp.base_grid.studiable_type = stype;
    tmp.base_grid.nx = nx;
    tmp.base_grid.ny = ny;
    tmp.base_grid.nmp_initial = nmp_init;
    tmp.base_grid.z_um.resize(static_cast<size_t>(z_cnt));
    for (uint64_t i = 0; i < z_cnt; ++i) {
        if (!r.read_f64(tmp.base_grid.z_um[static_cast<size_t>(i)])) return false;
    }

    // 2. ops & redo_ops
    uint32_t n_ops = 0, n_redo = 0;
    if (!r.read_u32(n_ops) || n_ops > 4096u || !r.avail(static_cast<size_t>(n_ops) * min_op_bytes)) return false;
    tmp.ops.resize(n_ops);
    for (uint32_t i = 0; i < n_ops; ++i) {
        if (!r.read_op(tmp.ops[i], ver)) return false;
    }
    if (!r.read_u32(n_redo) || n_redo > 4096u || !r.avail(static_cast<size_t>(n_redo) * min_op_bytes)) return false;
    tmp.redo_ops.resize(n_redo);
    for (uint32_t i = 0; i < n_redo; ++i) {
        if (!r.read_op(tmp.redo_ops[i], ver)) return false;
    }

    // 3. user_vars
    uint32_t n_uvars = 0;
    if (!r.read_u32(n_uvars) || n_uvars > 4096u || !r.avail(static_cast<size_t>(n_uvars) * 20ULL)) return false;
    tmp.user_vars.resize(n_uvars);
    for (uint32_t i = 0; i < n_uvars; ++i) {
        if (!r.read_user_var(tmp.user_vars[i])) return false;
    }

    // 4. pipe_cfg
    if (!r.read_f64(tmp.pipe_cfg.iso_cutoff_um) ||
        !r.read_f64(tmp.pipe_cfg.cut_x0) ||
        !r.read_f64(tmp.pipe_cfg.cut_y0) ||
        !r.read_f64(tmp.pipe_cfg.cut_x1) ||
        !r.read_f64(tmp.pipe_cfg.cut_y1) ||
        !r.read_f64(tmp.pipe_cfg.step_x1) ||
        !r.read_f64(tmp.pipe_cfg.step_x2) ||
        !r.read_f64(tmp.pipe_cfg.particle_thresh_pct) ||
        !r.read_bool(tmp.pipe_cfg.pore_mode) ||
        !r.read_bool(tmp.pipe_cfg.cartesian_y_up)) {
        return false;
    }

    // 5. tolerance
    int32_t tol_idx = 0;
    if (!r.read_bool(tmp.tol_enabled) ||
        !r.read_i32(tol_idx) ||
        !r.read_f64(tmp.tol_min) ||
        !r.read_f64(tmp.tol_max)) {
        return false;
    }
    tmp.tol_param_idx = tol_idx;

    // 6. view_state global flags
    auto& vs = tmp.view_state;
    int32_t sel_vp = 0, pal_idx = 0, study_m = 0, lay_m = 2, bg_m = 0;
    int32_t act_fr = 0, sel_ann = -1, cal_m = 0, saved_cur_page = 0;
    uint32_t pg_bg_u = 0;
    if (!r.read_bool(vs.dark_theme) ||
        !r.read_i32(sel_vp) ||
        !r.read_i32(pal_idx) ||
        !r.read_bool(vs.pal_invert) ||
        !r.read_i32(study_m) ||
        !r.read_i32(lay_m)) {
        return false;
    }
    vs.selected_vp = sel_vp;
    vs.palette_idx = (std::clamp)(static_cast<int>(pal_idx), 0, m11::lut::kPaletteCount - 1);
    vs.study_mode = study_m;
    vs.layout_mode = lay_m;

    for (int i = 0; i < 4; ++i) {
        if (!r.read_bool(vs.frame_visible[i])) return false;
    }
    if (!r.read_bool(vs.fullscreen_frame) ||
        !r.read_bool(vs.frame_border) ||
        !r.read_bool(vs.frame_fill) ||
        !r.read_bool(vs.frame_title) ||
        !r.read_bool(vs.cursor_active) ||
        !r.read_bool(vs.colorbar_hist) ||
        !r.read_bool(vs.show_dots) ||
        !r.read_bool(vs.show_grid_lines) ||
        !r.read_bool(vs.snap_grid) ||
        !r.read_bool(vs.show_margins) ||
        !r.read_bool(vs.show_nonprint) ||
        !r.read_bool(vs.doc_locked) ||
        !r.read_bool(vs.landscape_a4) ||
        !r.read_f64(vs.page_zoom) ||
        !r.read_i32(bg_m) ||
        !r.read_bool(vs.continuous_pages) ||
        !r.read_f64(vs.scroll_x) ||
        !r.read_f64(vs.scroll_y) ||
        !r.read_u32(pg_bg_u) ||
        !r.read_wstr(vs.user_info_text, 65536) ||
        !r.read_i32(act_fr) ||
        !r.read_i32(sel_ann) ||
        !r.read_bool(vs.show_filepath_banner) ||
        !r.read_f64(vs.cursor_norm_x) ||
        !r.read_f64(vs.cursor_norm_y) ||
        !r.read_bool(vs.prof_zoom_enabled) ||
        !r.read_f64(vs.prof_zoom_x0_um) ||
        !r.read_f64(vs.prof_zoom_x1_um) ||
        !r.read_f64(vs.light_azim_deg) ||
        !r.read_f64(vs.light_elev_deg) ||
        !r.read_bool(vs.show_light_orb) ||
        !r.read_i32(cal_m) ||
        !r.read_f64(vs.cal_c1) ||
        !r.read_f64(vs.cal_c2) ||
        !r.read_f64(vs.cal2d_x0) ||
        !r.read_f64(vs.cal2d_y0) ||
        !r.read_f64(vs.cal2d_x1) ||
        !r.read_f64(vs.cal2d_y1) ||
        !r.read_f64(vs.step_a1) ||
        !r.read_f64(vs.step_a2) ||
        !r.read_f64(vs.step_b1) ||
        !r.read_f64(vs.step_b2)) {
        return false;
    }
    vs.bg_mode = bg_m;
    vs.page_bg_color = static_cast<COLORREF>(pg_bg_u);
    vs.active_frame_idx = act_fr;
    vs.selected_annot_idx = sel_ann;
    vs.caliper_mode = cal_m;

    for (int k = 0; k < 3; ++k) {
        if (!r.read_f64(vs.arc_x[k])) return false;
    }
    if (!r.read_wstr(vs.doc_note, 65536)) return false;
    for (int i = 0; i < 4; ++i) {
        if (!r.read_wstr(vs.vp_titles[i], 65536)) return false;
    }
    if (!r.read_f64(vs.z_amp) ||
        !r.read_bool(vs.wireframe) ||
        !r.read_f64(vs.rot_yaw) ||
        !r.read_f64(vs.rot_pitch) ||
        !r.read_f64(vs.zoom_3d) ||
        !r.read_f64(vs.cut_x0) ||
        !r.read_f64(vs.cut_y0) ||
        !r.read_f64(vs.cut_x1) ||
        !r.read_f64(vs.cut_y1) ||
        !r.read_f64(vs.step_x1) ||
        !r.read_f64(vs.step_x2) ||
        !r.read_bool(vs.band_p) ||
        !r.read_bool(vs.band_w) ||
        !r.read_bool(vs.band_r) ||
        !r.read_i32(saved_cur_page)) {
        return false;
    }

    uint32_t n_app_ops = 0, n_cvar_snap = 0;
    if (!r.read_u32(n_app_ops) || n_app_ops > 4096u || !r.avail(static_cast<size_t>(n_app_ops) * min_op_bytes)) return false;
    vs.applied_ops_snapshot.resize(n_app_ops);
    for (uint32_t i = 0; i < n_app_ops; ++i) {
        if (!r.read_op(vs.applied_ops_snapshot[i], ver)) return false;
    }
    if (!r.read_u32(n_cvar_snap) || n_cvar_snap > 4096u || !r.avail(static_cast<size_t>(n_cvar_snap) * 20ULL)) return false;
    vs.custom_vars_snapshot.resize(n_cvar_snap);
    for (uint32_t i = 0; i < n_cvar_snap; ++i) {
        if (!r.read_user_var(vs.custom_vars_snapshot[i])) return false;
    }

    // 7. All DocPages
    uint32_t n_pages = 0;
    if (!r.read_u32(n_pages) || n_pages == 0 || n_pages > 1024u || !r.avail(static_cast<size_t>(n_pages) * 160ULL)) return false;
    vs.pages.resize(n_pages);
    for (uint32_t p = 0; p < n_pages; ++p) {
        auto& pg = vs.pages[p];
        int32_t p_lay = 2, p_vp = 0, p_sm = 0, p_act = 0, p_cal = 0;
        uint32_t p_bg = 0;
        if (!r.read_wstr(pg.title, 65536) || !r.read_i32(p_lay)) return false;
        pg.layout_mode = p_lay;
        for (int i = 0; i < 4; ++i) {
            if (!r.read_bool(pg.frame_visible[i])) return false;
        }
        if (!r.read_i32(p_vp) ||
            !r.read_i32(p_sm) ||
            !r.read_bool(pg.landscape_a4) ||
            !r.read_u32(p_bg) ||
            !r.read_i32(p_act) ||
            !r.read_bool(pg.show_filepath_banner) ||
            !r.read_f64(pg.cursor_norm_x) ||
            !r.read_f64(pg.cursor_norm_y) ||
            !r.read_bool(pg.prof_zoom_enabled) ||
            !r.read_f64(pg.prof_zoom_x0_um) ||
            !r.read_f64(pg.prof_zoom_x1_um) ||
            !r.read_f64(pg.light_azim_deg) ||
            !r.read_f64(pg.light_elev_deg) ||
            !r.read_bool(pg.show_light_orb) ||
            !r.read_i32(p_cal) ||
            !r.read_f64(pg.cal_c1) ||
            !r.read_f64(pg.cal_c2) ||
            !r.read_f64(pg.cal2d_x0) ||
            !r.read_f64(pg.cal2d_y0) ||
            !r.read_f64(pg.cal2d_x1) ||
            !r.read_f64(pg.cal2d_y1) ||
            !r.read_f64(pg.step_a1) ||
            !r.read_f64(pg.step_a2) ||
            !r.read_f64(pg.step_b1) ||
            !r.read_f64(pg.step_b2)) {
            return false;
        }
        pg.selected_vp = p_vp;
        pg.study_mode = p_sm;
        pg.page_bg_color = static_cast<COLORREF>(p_bg);
        pg.active_frame_idx = p_act;
        pg.caliper_mode = p_cal;

        for (int k = 0; k < 3; ++k) {
            if (!r.read_f64(pg.arc_x[k])) return false;
        }

        uint32_t n_frames = 0;
        if (!r.read_u32(n_frames) || n_frames > 256u || !r.avail(static_cast<size_t>(n_frames) * 34ULL)) return false;
        pg.frames.resize(n_frames);
        for (uint32_t fi = 0; fi < n_frames; ++fi) {
            auto& fr = pg.frames[fi];
            int32_t bnum = 1, kind = 0, sub = 0;
            if (!r.read_i32(bnum) ||
                !r.read_i32(kind) ||
                !r.read_i32(sub) ||
                !r.read_f32(fr.nx) ||
                !r.read_f32(fr.ny) ||
                !r.read_f32(fr.nw) ||
                !r.read_f32(fr.nh) ||
                !r.read_bool(fr.visible) ||
                !r.read_bool(fr.selected) ||
                !r.read_wstr(fr.custom_title, 65536)) {
                return false;
            }
            fr.badge_num = bnum;
            fr.kind = kind;
            fr.study_submode = sub;
        }

        uint32_t n_anns = 0;
        if (!r.read_u32(n_anns) || n_anns > 4096u || !r.avail(static_cast<size_t>(n_anns) * 36ULL)) return false;
        pg.annotations.resize(n_anns);
        for (uint32_t ai = 0; ai < n_anns; ++ai) {
            auto& ann = pg.annotations[ai];
            int32_t akind = 0;
            uint32_t abg = 0, abdr = 0;
            if (!r.read_i32(akind) ||
                !r.read_wstr(ann.text, 65536) ||
                !r.read_wstr(ann.image_path, 65536) ||
                !r.read_f32(ann.norm_x) ||
                !r.read_f32(ann.norm_y) ||
                !r.read_f32(ann.norm_w) ||
                !r.read_f32(ann.norm_h) ||
                !r.read_u32(abg) ||
                !r.read_u32(abdr)) {
                return false;
            }
            ann.kind = akind;
            ann.bg_col = static_cast<COLORREF>(abg);
            ann.border_col = static_cast<COLORREF>(abdr);
            if (ver >= 14u) {
                if (!r.read_f32(ann.target_nx) || !r.read_f32(ann.target_ny)) return false;
                if (!std::isfinite(ann.target_nx)) ann.target_nx = -1.0f;
                if (!std::isfinite(ann.target_ny)) ann.target_ny = -1.0f;
            } else {
                ann.target_nx = -1.0f;
                ann.target_ny = -1.0f;
            }
        }
    }

    // 7. v2 multimodal state
    if (ver >= 2u) {
        auto& hc = vs.hyper_cube;
        int32_t hc_nx = 0, hc_ny = 0, hc_nl = 0;
        int32_t band_lo = 0, band_hi = 0;
        int32_t rgb0 = 0, rgb1 = 0, rgb2 = 0;
        uint32_t lam_cnt = 0;
        uint64_t data_cnt = 0;
        if (!r.read_i32(hc_nx) || !r.read_i32(hc_ny) || !r.read_i32(hc_nl) ||
            hc_nx < 0 || hc_ny < 0 || hc_nl < 0 ||
            hc_nx > 2048 || hc_ny > 2048 || hc_nl > 4096 ||
            !r.read_f64(hc.dx_um) || !r.read_f64(hc.dy_um) ||
            !r.read_u32(lam_cnt) || lam_cnt > 4096u ||
            !r.avail(static_cast<size_t>(lam_cnt) * 8u)) {
            return false;
        }
        const bool hc_empty = (hc_nx == 0 && hc_ny == 0 && hc_nl == 0 && lam_cnt == 0);
        const bool hc_valid = (hc_nx >= 1 && hc_ny >= 1 && hc_nl >= 1);
        if (!hc_empty && !hc_valid) return false;
        hc.nx = static_cast<int>(hc_nx);
        hc.ny = static_cast<int>(hc_ny);
        hc.nl = static_cast<int>(hc_nl);
        hc.lambda_axis.resize(lam_cnt);
        for (uint32_t i = 0; i < lam_cnt; ++i) {
            if (!r.read_f64(hc.lambda_axis[i])) return false;
        }
        if (!r.read_wstr(hc.axis_unit, 4096) ||
            !r.read_wstr(hc.name, 65536) ||
            !r.read_u64(data_cnt) || data_cnt > 67108864ULL ||
            !r.avail(static_cast<size_t>(data_cnt) * 4u)) {
            return false;
        }
        if (hc_empty) {
            if (data_cnt != 0) return false;
        } else if (data_cnt != 0 &&
            data_cnt != static_cast<uint64_t>(hc_nx) * static_cast<uint64_t>(hc_ny) * static_cast<uint64_t>(hc_nl)) {
            return false;
        }
        hc.data.resize(static_cast<size_t>(data_cnt));
        for (uint64_t i = 0; i < data_cnt; ++i) {
            if (!r.read_f32(hc.data[static_cast<size_t>(i)])) return false;
        }
        if (!r.read_f64(hc.cursor_x) || !r.read_f64(hc.cursor_y) ||
            !r.read_i32(band_lo) || !r.read_i32(band_hi) ||
            !r.read_bool(hc.rgb_composite) ||
            !r.read_i32(rgb0) || !r.read_i32(rgb1) || !r.read_i32(rgb2)) {
            return false;
        }
        hc.band_lo = static_cast<int>(band_lo);
        hc.band_hi = static_cast<int>(band_hi);
        hc.rgb_bands[0] = static_cast<int>(rgb0);
        hc.rgb_bands[1] = static_cast<int>(rgb1);
        hc.rgb_bands[2] = static_cast<int>(rgb2);

        auto& cl = vs.coloc_layer;
        int32_t cl_w = 0, cl_h = 0;
        uint64_t rgb_cnt = 0;
        if (!r.read_bool(cl.active) || !r.read_bool(cl.wipe_mode) ||
            !r.read_f64(cl.wipe_x) || !r.read_f64(cl.alpha) ||
            !r.read_f64(cl.shift_x_px) || !r.read_f64(cl.shift_y_px) ||
            !r.read_f64(cl.rot_deg) || !r.read_f64(cl.scale) ||
            !r.read_i32(cl_w) || !r.read_i32(cl_h) ||
            cl_w < 0 || cl_h < 0 || cl_w > 8192 || cl_h > 8192 ||
            !r.read_u64(rgb_cnt) || rgb_cnt > 201326592ULL ||
            !r.avail(static_cast<size_t>(rgb_cnt))) {
            return false;
        }
        const bool cl_empty = (cl_w == 0 && cl_h == 0 && rgb_cnt == 0);
        const bool cl_valid = (cl_w >= 1 && cl_h >= 1 &&
            (rgb_cnt == 0 || rgb_cnt == static_cast<uint64_t>(cl_w) * static_cast<uint64_t>(cl_h) * 3ULL));
        if (!cl_empty && !cl_valid) return false;
        cl.w = static_cast<int>(cl_w);
        cl.h = static_cast<int>(cl_h);
        cl.rgb.resize(static_cast<size_t>(rgb_cnt));
        if (rgb_cnt > 0) {
            if (!r.read_bytes(cl.rgb.data(), static_cast<size_t>(rgb_cnt))) return false;
        }
        if (!r.read_f64(cl.pearson_r) ||
            !r.read_wstr(cl.source_name, 65536) ||
            !r.read_bool(vs.coloc_overlay_3d)) {
            return false;
        }
    }

    // 8. v3 batch SPC summary
    if (ver >= 3u) {
        auto& spc = vs.batch_spc;
        int32_t pidx = 0;
        uint32_t row_cnt = 0;
        if (!r.read_bool(spc.active) ||
            !r.read_i32(pidx) ||
            !r.read_wstr(spc.param_name, 4096) ||
            !r.read_wstr(spc.param_unit, 1024) ||
            !r.read_bool(spc.has_tol) ||
            !r.read_f64(spc.lcl) || !r.read_f64(spc.ucl) ||
            !r.read_f64(spc.mean) || !r.read_f64(spc.stddev) ||
            !r.read_f64(spc.min_val) || !r.read_f64(spc.max_val) ||
            !r.read_f64(spc.range_val) || !r.read_f64(spc.pass_rate_pct) ||
            !r.read_f64(spc.cp) || !r.read_f64(spc.cpk) ||
            !r.read_u32(row_cnt) || row_cnt > 65536u ||
            !r.avail(static_cast<size_t>(row_cnt) * 42ULL)) {
            return false;
        }
        spc.param_idx = (std::clamp)(static_cast<int>(pidx), 0, mt::kParamCount - 1);
        spc.rows.resize(row_cnt);
        for (uint32_t i = 0; i < row_cnt; ++i) {
            auto& row = spc.rows[i];
            if (!r.read_wstr(row.name, 65536) ||
                !r.read_wstr(row.path, 65536) ||
                !r.read_bool(row.ok) ||
                !r.read_f64(row.param_val) ||
                !r.read_f64(row.sa) ||
                !r.read_f64(row.sq) ||
                !r.read_f64(row.sz) ||
                !r.read_bool(row.pass)) {
                return false;
            }
        }
    }

    // 9. v4 particle filter threshold
    if (ver >= 4u) {
        if (!r.read_f64(tmp.pipe_cfg.particle_min_area_um2)) return false;
        if (!std::isfinite(tmp.pipe_cfg.particle_min_area_um2) || tmp.pipe_cfg.particle_min_area_um2 < 0.0) {
            tmp.pipe_cfg.particle_min_area_um2 = 0.0;
        }
    }

    // 10. v5 mask & waterfall extension header
    if (ver >= 5u) {
        bool has_edit_mask = false;
        uint32_t mask_op_count = 0;
        uint32_t ext_flags = 0;
        if (!r.read_bool(has_edit_mask) ||
            !r.read_u32(mask_op_count) ||
            !r.read_u32(ext_flags)) {
            return false;
        }
        uint32_t actual_mask_ops = 0;
        for (const auto& op : tmp.ops) {
            if (op.op_id == "edit_mask") ++actual_mask_ops;
        }
        if (mask_op_count != actual_mask_ops || has_edit_mask != (actual_mask_ops > 0)) {
            return false;
        }
    }

    // 11. v6 dynamic Smr volume thresholds, robust LUT & report header/footer metadata
    if (ver >= 6u) {
        double smr1 = 10.0, smr2 = 80.0;
        if (!r.read_f64(smr1) || !r.read_f64(smr2)) return false;
        tmp.pipe_cfg.vol_smr1_pct = std::isfinite(smr1) ? (std::clamp)(smr1, 1.0, 95.0) : 10.0;
        tmp.pipe_cfg.vol_smr2_pct = std::isfinite(smr2) ? (std::clamp)(smr2, tmp.pipe_cfg.vol_smr1_pct + 4.0, 99.0) : 80.0;
        if (!detail::read_step14_vs_fields(r, vs)) return false;
    }

    // 12. v7 ISO 12085 Motif A/B limits
    if (ver >= 7u) {
        double ma = 500.0, mb = 2500.0;
        if (!r.read_f64(ma) || !r.read_f64(mb)) return false;
        tmp.pipe_cfg.motif_a_um = (std::isfinite(ma) && ma > 0.0) ? ma : 500.0;
        tmp.pipe_cfg.motif_b_um = (std::isfinite(mb) && mb > 0.0) ? mb : 2500.0;
    }

    // 13. v8 interactive colorbar LUT state (or reset to synced palette for <= v7)
    if (ver >= 8u) {
        if (!detail::read_colorbar_state(r, vs.colorbar)) return false;
        if (!r.avail(static_cast<size_t>(vs.pages.size()) * detail::kColorbarRecordBytes)) return false;
        for (auto& pg : vs.pages) {
            if (!detail::read_colorbar_state(r, pg.colorbar)) return false;
        }
    } else {
        vs.colorbar.reset_for_palette(vs.palette_idx);
        for (auto& pg : vs.pages) {
            pg.colorbar.reset_for_palette(vs.palette_idx);
        }
    }

    // 14. v9 SEMI P47 CD/Trench analysis parameters
    if (ver >= 9u) {
        if (!detail::read_cd_params(r, tmp.pipe_cfg.cd_params)) return false;
    }

    // 15. v10 Shell CAD deviation parameters & SEM colorization config
    if (ver >= 10u) {
        if (!detail::read_shell_cad_params(r, tmp.pipe_cfg.shell_cad_params)) return false;
        if (!detail::read_sem_color_cfg(r, vs.sem_color_cfg)) return false;
        for (auto& pg : vs.pages) {
            if (!detail::read_sem_color_cfg(r, pg.sem_color_cfg)) return false;
        }
    }

    // 16. v11 AFM Force-Indentation & Fiber Analysis config
    if (ver >= 11u) {
        if (!detail::read_afm_force_cfg(r, tmp.pipe_cfg.afm_force_cfg)) return false;
        if (!detail::read_fiber_cfg(r, tmp.pipe_cfg.fiber_cfg)) return false;
    }

    // 17. v12 Stage 22 Thickness, Force Volume & Tomography Cube config
    if (ver >= 12u) {
        if (!detail::read_thickness_cfg(r, tmp.pipe_cfg.thickness_cfg)) return false;
        if (!detail::read_force_vol_cfg(r, tmp.pipe_cfg.force_vol_cfg)) return false;
        if (!detail::read_tomo_cfg(r, tmp.pipe_cfg.tomo_cfg)) return false;
    }

    // 18. v13 Stage 23 Paper size, screen_frames_only, 3D pan/ortho, multi-cutlines & per-frame styles/axes
    if (ver >= 13u) {
        if (!r.avail(25ULL)) return false;
        int32_t g_psz = 0;
        if (!r.read_i32(g_psz) ||
            !r.read_bool(vs.screen_frames_only) ||
            !r.read_f64(vs.pan_3d_x) ||
            !r.read_f64(vs.pan_3d_y) ||
            !r.read_bool(vs.ortho_3d) ||
            !detail::read_cutlines_stage23(r, vs.extra_cutlines)) {
            return false;
        }
        vs.paper_size = (std::clamp)(static_cast<int>(g_psz), 0, 3);
        if (!std::isfinite(vs.pan_3d_x)) vs.pan_3d_x = 0.0;
        if (!std::isfinite(vs.pan_3d_y)) vs.pan_3d_y = 0.0;
        uint32_t npg23 = 0;
        if (!r.read_u32(npg23) || npg23 > 1024u) return false;
        for (uint32_t p = 0; p < npg23; ++p) {
            m11::DocPage dummy;
            if (!detail::read_page_stage23(r, (p < vs.pages.size()) ? vs.pages[p] : dummy)) return false;
        }
    }

    // 19. v15 Stage 30A 2D contour overlay flags
    if (ver >= 15u) {
        if (!detail::read_page_frame_bool_tree(
                r, vs.show_contours_2d, vs.pages,
                &m11::DocPage::show_contours_2d, &m11::StudyFrameItem::custom_contours_2d)) {
            return false;
        }
    } else {
        detail::reset_page_frame_bool_tree(
            vs.show_contours_2d, vs.pages,
            &m11::DocPage::show_contours_2d, &m11::StudyFrameItem::custom_contours_2d);
    }

    // 20. v16 Stage 31C locked reference profile (global & per-page)
    if (ver >= 16u) {
        if (!detail::read_ref_profile_v16(r, vs)) return false;
        uint32_t npg16 = 0;
        if (!r.read_u32(npg16) || npg16 > 1024u || !r.avail(static_cast<size_t>(npg16) * 21ULL)) return false;
        for (uint32_t p = 0; p < npg16; ++p) {
            m11::DocPage dummy;
            if (!detail::read_ref_profile_v16(r, (p < vs.pages.size()) ? vs.pages[p] : dummy)) return false;
        }
    } else {
        vs.has_ref_profile = false;
        vs.ref_ra_um = 0.0;
        vs.ref_mean_z = 0.0;
        vs.ref_profile_y.clear();
        for (auto& pg : vs.pages) {
            pg.has_ref_profile = false;
            pg.ref_ra_um = 0.0;
            pg.ref_mean_z = 0.0;
            pg.ref_profile_y.clear();
        }
    }

    // 21. v17 Stage 32B 2D X-Y marginal profiles
    if (ver >= 17u) {
        if (!detail::read_page_frame_bool_tree(
                r, vs.show_xy_marginals_2d, vs.pages,
                &m11::DocPage::show_xy_marginals_2d, &m11::StudyFrameItem::custom_xy_marginals_2d)) {
            return false;
        }
    } else {
        detail::reset_page_frame_bool_tree(
            vs.show_xy_marginals_2d, vs.pages,
            &m11::DocPage::show_xy_marginals_2d, &m11::StudyFrameItem::custom_xy_marginals_2d);
    }

    // 22. v18 Stage 34B+34C 3D solid cutaway & nanometer Z display unit
    if (ver >= 18u) {
        if (!r.avail(2ULL) || !r.read_bool(vs.cutaway_3d) || !r.read_bool(vs.display_z_in_nm)) {
            return false;
        }
    } else {
        vs.cutaway_3d = false;
        vs.display_z_in_nm = false;
    }

    // 23. v19 Stage 35B interactive 2D ROI quick-stats box
    if (ver >= 19u) {
        if (!r.avail(33ULL) ||
            !r.read_bool(vs.show_2d_roi_stats) ||
            !r.read_f64(vs.roi_nx0) ||
            !r.read_f64(vs.roi_ny0) ||
            !r.read_f64(vs.roi_nx1) ||
            !r.read_f64(vs.roi_ny1)) {
            return false;
        }
        auto clamp_roi = [](double v, double defVal) -> double {
            return std::isfinite(v) ? (std::clamp)(v, 0.0, 1.0) : defVal;
        };
        vs.roi_nx0 = clamp_roi(vs.roi_nx0, 0.25);
        vs.roi_ny0 = clamp_roi(vs.roi_ny0, 0.25);
        vs.roi_nx1 = clamp_roi(vs.roi_nx1, 0.75);
        vs.roi_ny1 = clamp_roi(vs.roi_ny1, 0.75);
    } else {
        vs.show_2d_roi_stats = false;
        vs.roi_nx0 = 0.25;
        vs.roi_ny0 = 0.25;
        vs.roi_nx1 = 0.75;
        vs.roi_ny1 = 0.75;
    }

    if (r.pos != payload_end) return false;

    const int target_page = (std::clamp)(static_cast<int>(saved_cur_page), 0, static_cast<int>(vs.pages.size()) - 1);
    vs.load_page_state(target_page);
    vs.switch_to_page(target_page);

    out = std::move(tmp);
    return true;
    }();
    } catch (...) {
        out = PortableProjectData{};
        return false;
    }
}

} // namespace m11::project
