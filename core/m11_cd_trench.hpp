#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace m11::cdtrench {

struct CdTrenchParams {
    int orientation = 0; // 0=Auto, 1=Vertical(X-scan), 2=Horizontal(Y-scan)
    int polarity = 0;    // 0=Auto, 1=Ridge, 2=Trench
    double thr_bot_pct = 20.0;
    double thr_mid_pct = 50.0;
    double thr_top_pct = 80.0;
};

struct CdScanlineSample {
    double pos_ortho_um = 0.0;
    double x_left_um = 0.0;
    double x_right_um = 0.0;
    double cd_top_um = 0.0;
    double cd_mid_um = 0.0;
    double cd_bot_um = 0.0;
    double depth_um = 0.0;
};

struct CdTrenchStudy {
    bool valid = false;
    int resolved_orientation = 1; // 1=Vertical(X-scan), 2=Horizontal(Y-scan)
    int resolved_polarity = 1;    // 1=Ridge, 2=Trench
    double thr_bot_pct = 20.0;
    double thr_mid_pct = 50.0;
    double thr_top_pct = 80.0;
    int feature_count = 0;
    int valid_scanlines = 0;

    double top_cd_um = 0.0;
    double mid_cd_um = 0.0;
    double bot_cd_um = 0.0;
    double cd_3sigma_um = 0.0;
    double pitch_um = 0.0;
    double depth_um = 0.0;
    double swa_left_deg = 90.0;
    double swa_right_deg = 90.0;
    double ler_left_3s_nm = 0.0;
    double ler_right_3s_nm = 0.0;
    double lwr_3s_nm = 0.0;
    double corr_len_xi_um = 0.0;
    double rough_exp_alpha = 0.5;

    std::vector<double> avg_prof_x_um;
    std::vector<double> avg_prof_z_um;
    double z_base_um = 0.0;
    double z_plat_um = 0.0;
    double avg_xl_20 = 0.0, avg_xl_50 = 0.0, avg_xl_80 = 0.0;
    double avg_xr_20 = 0.0, avg_xr_50 = 0.0, avg_xr_80 = 0.0;

    std::vector<CdScanlineSample> scanlines;
    std::vector<double> all_left_contours_um;
    std::vector<double> all_right_contours_um;
};

namespace detail {

inline constexpr double kPi = 3.14159265358979323846;

inline void fft_1d(std::vector<std::complex<double>>& a) {
    const size_t n = a.size();
    if (n <= 1) return;
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = -2.0 * kPi / static_cast<double>(len);
        const std::complex<double> wlen(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);
            for (size_t j = 0; j < len / 2; ++j) {
                const auto u = a[i + j];
                const auto v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
}

inline double quantile_sorted(const std::vector<double>& s, double q) {
    if (s.empty()) return 0.0;
    if (s.size() == 1 || q <= 0.0) return s.front();
    if (q >= 1.0) return s.back();
    const double pos = q * static_cast<double>(s.size() - 1);
    const size_t i0 = static_cast<size_t>(std::floor(pos));
    const size_t i1 = (std::min)(s.size() - 1, i0 + 1);
    const double f = pos - static_cast<double>(i0);
    return s[i0] * (1.0 - f) + s[i1] * f;
}

inline std::vector<double> ols_detrend_residuals(
    const std::vector<double>& y,
    const std::vector<double>& x,
    double& out_std
) {
    const size_t n = x.size();
    std::vector<double> res(n, 0.0);
    out_std = 0.0;
    if (n < 2 || y.size() != n) return res;

    double my = 0.0, mx = 0.0;
    for (size_t i = 0; i < n; ++i) {
        my += y[i];
        mx += x[i];
    }
    my /= static_cast<double>(n);
    mx /= static_cast<double>(n);

    double syy = 0.0, syx = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double dy = y[i] - my;
        const double dx = x[i] - mx;
        syy += dy * dy;
        syx += dy * dx;
    }
    const double slope = (syy > 1e-18) ? (syx / syy) : 0.0;
    const double intercept = mx - slope * my;

    double sum_r2 = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double r = x[i] - (intercept + slope * y[i]);
        res[i] = r;
        sum_r2 += r * r;
    }
    const double denom = (n > 2) ? static_cast<double>(n - 2) : static_cast<double>(n - 1);
    out_std = std::sqrt((std::max)(0.0, sum_r2 / denom));
    return res;
}

inline double compute_acf_corr_len(const std::vector<double>& r, double ds_ortho) {
    const size_t n = r.size();
    if (n < 4 || ds_ortho <= 0.0) return 0.0;
    double r0 = 0.0;
    for (double v : r) r0 += v * v;
    if (r0 <= 1e-24) return 0.0;

    const double inv_e = 1.0 / std::exp(1.0);
    double prev_acf = 1.0;
    const size_t max_lag = n / 2;
    for (size_t lag = 1; lag <= max_lag; ++lag) {
        double acc = 0.0;
        for (size_t i = 0; i + lag < n; ++i) {
            acc += r[i] * r[i + lag];
        }
        const double acf = acc / r0;
        if (acf <= inv_e) {
            const double denom = prev_acf - acf;
            const double frac = (denom > 1e-12) ? (std::clamp)((prev_acf - inv_e) / denom, 0.0, 1.0) : 0.0;
            return (static_cast<double>(lag - 1) + frac) * ds_ortho;
        }
        prev_acf = acf;
    }
    return static_cast<double>(max_lag) * ds_ortho;
}

inline double compute_psd_alpha(
    const std::vector<double>& r_left,
    const std::vector<double>& r_right,
    double ds_ortho
) {
    const size_t n = r_left.size();
    if (n < 8 || ds_ortho <= 0.0) return 0.5;
    size_t nfft = 1;
    while (nfft < n) nfft <<= 1;

    auto calc_psd = [&](const std::vector<double>& r, std::vector<double>& p) {
        std::vector<std::complex<double>> buf(nfft, std::complex<double>(0.0, 0.0));
        const double denom = static_cast<double>((std::max<size_t>)(1, n - 1));
        for (size_t i = 0; i < n; ++i) {
            const double hann = 0.5 * (1.0 - std::cos(2.0 * kPi * static_cast<double>(i) / denom));
            buf[i] = std::complex<double>(r[i] * hann, 0.0);
        }
        fft_1d(buf);
        const size_t half = nfft / 2;
        p.resize(half + 1, 0.0);
        for (size_t k = 0; k <= half; ++k) {
            p[k] = std::norm(buf[k]);
        }
    };

    std::vector<double> p_l, p_r;
    calc_psd(r_left, p_l);
    const bool has_r = (r_right.size() == n);
    if (has_r) calc_psd(r_right, p_r);

    const size_t half = nfft / 2;
    const size_t k_lo = (std::min)(half, static_cast<size_t>(2));
    const size_t k_hi = half;
    if (k_hi <= k_lo + 2) return 0.5;

    std::vector<double> lx, ly;
    lx.reserve(k_hi - k_lo + 1);
    ly.reserve(k_hi - k_lo + 1);
    for (size_t k = k_lo; k <= k_hi; ++k) {
        const double p = has_r ? (0.5 * (p_l[k] + p_r[k])) : p_l[k];
        if (p > 1e-24 && std::isfinite(p)) {
            const double freq = static_cast<double>(k) / (static_cast<double>(nfft) * ds_ortho);
            lx.push_back(std::log10(freq));
            ly.push_back(std::log10(p));
        }
    }
    if (lx.size() < 3) return 0.5;

    double mx = 0.0, my = 0.0;
    for (size_t i = 0; i < lx.size(); ++i) {
        mx += lx[i];
        my += ly[i];
    }
    mx /= static_cast<double>(lx.size());
    my /= static_cast<double>(lx.size());
    double sxx = 0.0, sxy = 0.0;
    for (size_t i = 0; i < lx.size(); ++i) {
        const double dx = lx[i] - mx;
        sxx += dx * dx;
        sxy += dx * (ly[i] - my);
    }
    if (sxx <= 1e-18) return 0.5;
    const double neg_slope = -(sxy / sxx);
    if (!std::isfinite(neg_slope)) return 0.5;
    // 1D LER PSD scales as f^-(1 + 2*alpha)
    return (std::clamp)(0.5 * (neg_slope - 1.0), 0.0, 1.0);
}

struct CrossingInterval {
    double xl = 0.0;
    double xr = 0.0;
    int idx_l = 0;
    int idx_r = 0;
};

inline bool interp_crossing(
    const double* prof,
    int i0,
    int i1,
    double thr,
    double ds_scan,
    double& out_x
) {
    const double z0 = prof[i0];
    const double z1 = prof[i1];
    if (!std::isfinite(z0) || !std::isfinite(z1)) return false;
    const double dz = z1 - z0;
    double frac = 0.5;
    if (std::abs(dz) > 1e-15) {
        frac = (std::clamp)((thr - z0) / dz, 0.0, 1.0);
    }
    const double idx = static_cast<double>(i0) + frac * static_cast<double>(i1 - i0);
    out_x = idx * ds_scan;
    return true;
}

inline std::vector<CrossingInterval> extract_intervals_at_threshold(
    const double* prof,
    int ns,
    double thr,
    bool is_ridge,
    double ds_scan
) {
    std::vector<CrossingInterval> out;
    if (ns < 3) return out;
    auto inside = [&](double v) -> bool {
        return std::isfinite(v) && (is_ridge ? (v >= thr) : (v <= thr));
    };

    bool active = false;
    double cur_xl = 0.0;
    int cur_il = 0;
    for (int i = 1; i < ns; ++i) {
        if (!std::isfinite(prof[i - 1]) || !std::isfinite(prof[i])) {
            active = false;
            continue;
        }
        const bool p_in = inside(prof[i - 1]);
        const bool c_in = inside(prof[i]);
        if (!p_in && c_in) {
            if (interp_crossing(prof, i - 1, i, thr, ds_scan, cur_xl)) {
                cur_il = i;
                active = true;
            }
        } else if (active && p_in && !c_in) {
            double xr = 0.0;
            if (interp_crossing(prof, i - 1, i, thr, ds_scan, xr)) {
                if (xr > cur_xl) {
                    out.push_back({cur_xl, xr, cur_il, i});
                }
            }
            active = false;
        }
    }
    return out;
}

inline bool find_nearest_sidewall_crossing(
    const double* prof,
    int ns,
    int center_idx,
    int max_step,
    double thr,
    bool is_ridge,
    bool expect_rising,
    double ds_scan,
    double& out_x
) {
    const int lo = (std::max)(1, center_idx - max_step);
    const int hi = (std::min)(ns - 1, center_idx + max_step);
    auto crosses = [&](int i) -> bool {
        const double z0 = prof[i - 1];
        const double z1 = prof[i];
        if (!std::isfinite(z0) || !std::isfinite(z1)) return false;
        if (expect_rising) {
            return is_ridge ? (z0 < thr && z1 >= thr) : (z0 > thr && z1 <= thr);
        }
        return is_ridge ? (z0 >= thr && z1 < thr) : (z0 <= thr && z1 > thr);
    };

    int best_i = -1;
    int best_dist = max_step + 1;
    for (int i = lo; i <= hi; ++i) {
        if (crosses(i)) {
            const int d = std::abs(i - center_idx);
            if (d < best_dist) {
                best_dist = d;
                best_i = i;
            }
        }
    }
    if (best_i < 1) return false;
    return interp_crossing(prof, best_i - 1, best_i, thr, ds_scan, out_x);
}

inline void fill_small_gaps(std::vector<double>& prof) {
    const int n = static_cast<int>(prof.size());
    int last_fin = -1;
    for (int i = 0; i < n; ++i) {
        if (std::isfinite(prof[static_cast<size_t>(i)])) {
            if (last_fin >= 0 && last_fin + 1 < i) {
                const double z0 = prof[static_cast<size_t>(last_fin)];
                const double z1 = prof[static_cast<size_t>(i)];
                const double gap = static_cast<double>(i - last_fin);
                for (int k = last_fin + 1; k < i; ++k) {
                    const double f = static_cast<double>(k - last_fin) / gap;
                    prof[static_cast<size_t>(k)] = z0 * (1.0 - f) + z1 * f;
                }
            } else if (last_fin < 0 && i > 0) {
                for (int k = 0; k < i; ++k) prof[static_cast<size_t>(k)] = prof[static_cast<size_t>(i)];
            }
            last_fin = i;
        }
    }
    if (last_fin >= 0 && last_fin + 1 < n) {
        for (int k = last_fin + 1; k < n; ++k) prof[static_cast<size_t>(k)] = prof[static_cast<size_t>(last_fin)];
    }
}

} // namespace detail

inline CdTrenchStudy ComputeCdTrenchStudy(
    const double* z,
    int nx,
    int ny,
    double dx_um,
    double dy_um,
    const CdTrenchParams& params = CdTrenchParams{}
) {
    CdTrenchStudy st;
    if (!z || nx < 4 || ny < 1) return st;

    const double dx_s = (std::isfinite(dx_um) && dx_um > 0.0) ? dx_um : 1.0;
    const double dy_s = (std::isfinite(dy_um) && dy_um > 0.0) ? dy_um : dx_s;

    st.thr_bot_pct = (std::clamp)(std::isfinite(params.thr_bot_pct) ? params.thr_bot_pct : 20.0, 2.0, 45.0);
    st.thr_mid_pct = (std::clamp)(std::isfinite(params.thr_mid_pct) ? params.thr_mid_pct : 50.0, st.thr_bot_pct + 2.0, 90.0);
    st.thr_top_pct = (std::clamp)(std::isfinite(params.thr_top_pct) ? params.thr_top_pct : 80.0, st.thr_mid_pct + 2.0, 98.0);

    // 1. Resolve scan orientation (1=Vertical lines / X-scan, 2=Horizontal lines / Y-scan)
    if (ny == 1) {
        st.resolved_orientation = 1;
    } else if (params.orientation == 1 || params.orientation == 2) {
        st.resolved_orientation = params.orientation;
    } else {
        const int sx_step = (std::max)(1, nx / 128);
        const int sy_step = (std::max)(1, ny / 128);
        double gx2 = 0.0, gy2 = 0.0;
        int gx_cnt = 0, gy_cnt = 0;
        for (int y = 0; y < ny; y += sy_step) {
            const double* row = z + static_cast<size_t>(y) * static_cast<size_t>(nx);
            for (int x = 1; x < nx; x += sx_step) {
                const double a = row[x - 1], b = row[x];
                if (std::isfinite(a) && std::isfinite(b)) {
                    const double d = (b - a) / dx_s;
                    gx2 += d * d;
                    ++gx_cnt;
                }
            }
        }
        for (int y = 1; y < ny; y += sy_step) {
            const double* r0 = z + static_cast<size_t>(y - 1) * static_cast<size_t>(nx);
            const double* r1 = z + static_cast<size_t>(y) * static_cast<size_t>(nx);
            for (int x = 0; x < nx; x += sx_step) {
                const double a = r0[x], b = r1[x];
                if (std::isfinite(a) && std::isfinite(b)) {
                    const double d = (b - a) / dy_s;
                    gy2 += d * d;
                    ++gy_cnt;
                }
            }
        }
        const double rms_x = (gx_cnt > 0) ? (gx2 / static_cast<double>(gx_cnt)) : 0.0;
        const double rms_y = (gy_cnt > 0) ? (gy2 / static_cast<double>(gy_cnt)) : 0.0;
        st.resolved_orientation = (rms_x >= rms_y) ? 1 : 2;
    }

    const int ns = (st.resolved_orientation == 1) ? nx : ny;
    const int no = (st.resolved_orientation == 1) ? ny : nx;
    const double ds_scan = (st.resolved_orientation == 1) ? dx_s : dy_s;
    const double ds_ortho = (st.resolved_orientation == 1) ? dy_s : dx_s;
    if (ns < 4) return st;

    // 2. Select <= 256 equispaced orthogonal scanlines so 1024x1024 completes in < 10 ms
    const int n_lines = (no <= 1) ? 1 : (std::min)(no, 256);
    std::vector<int> ortho_idx(static_cast<size_t>(n_lines), 0);
    if (n_lines > 1) {
        for (int k = 0; k < n_lines; ++k) {
            ortho_idx[static_cast<size_t>(k)] = static_cast<int>(
                std::llround(static_cast<double>(k) * static_cast<double>(no - 1) / static_cast<double>(n_lines - 1)));
        }
    }

    // 3. Build average cross-section profile & sample height distribution
    st.avg_prof_x_um.resize(static_cast<size_t>(ns));
    st.avg_prof_z_um.assign(static_cast<size_t>(ns), 0.0);
    std::vector<int> avg_cnt(static_cast<size_t>(ns), 0);
    std::vector<double> sample_z;
    sample_z.reserve(65536);

    const int s_step_dist = (std::max)(1, (n_lines * ns) / 65536);
    int dist_counter = 0;
    double sum_z = 0.0;
    int total_fin = 0;

    for (int k = 0; k < n_lines; ++k) {
        const int oi = ortho_idx[static_cast<size_t>(k)];
        if (st.resolved_orientation == 1) {
            const double* row = z + static_cast<size_t>(oi) * static_cast<size_t>(nx);
            for (int s = 0; s < ns; ++s) {
                const double v = row[s];
                if (std::isfinite(v)) {
                    st.avg_prof_z_um[static_cast<size_t>(s)] += v;
                    ++avg_cnt[static_cast<size_t>(s)];
                    sum_z += v;
                    ++total_fin;
                    if ((dist_counter++ % s_step_dist) == 0 && sample_z.size() < 65536) {
                        sample_z.push_back(v);
                    }
                }
            }
        } else {
            for (int s = 0; s < ns; ++s) {
                const double v = z[static_cast<size_t>(s) * static_cast<size_t>(nx) + static_cast<size_t>(oi)];
                if (std::isfinite(v)) {
                    st.avg_prof_z_um[static_cast<size_t>(s)] += v;
                    ++avg_cnt[static_cast<size_t>(s)];
                    sum_z += v;
                    ++total_fin;
                    if ((dist_counter++ % s_step_dist) == 0 && sample_z.size() < 65536) {
                        sample_z.push_back(v);
                    }
                }
            }
        }
    }

    int avg_fin_cnt = 0;
    for (int s = 0; s < ns; ++s) {
        st.avg_prof_x_um[static_cast<size_t>(s)] = static_cast<double>(s) * ds_scan;
        if (avg_cnt[static_cast<size_t>(s)] > 0) {
            st.avg_prof_z_um[static_cast<size_t>(s)] /= static_cast<double>(avg_cnt[static_cast<size_t>(s)]);
            ++avg_fin_cnt;
        } else {
            st.avg_prof_z_um[static_cast<size_t>(s)] = std::numeric_limits<double>::quiet_NaN();
        }
    }
    if (avg_fin_cnt < 4 || sample_z.size() < 4 || total_fin < 4) return st;
    detail::fill_small_gaps(st.avg_prof_z_um);

    std::sort(sample_z.begin(), sample_z.end());
    const double p05 = detail::quantile_sorted(sample_z, 0.05);
    const double p50 = detail::quantile_sorted(sample_z, 0.50);
    const double p95 = detail::quantile_sorted(sample_z, 0.95);
    const double span_90 = p95 - p05;
    if (!std::isfinite(span_90) || span_90 <= 1e-12) return st;

    const double mean_z = sum_z / static_cast<double>(total_fin);
    const double mid0 = 0.5 * (p05 + p95);
    std::vector<double> low_pts, high_pts;
    low_pts.reserve(sample_z.size());
    high_pts.reserve(sample_z.size());
    for (double v : sample_z) {
        if (v <= mid0 - 0.10 * span_90) low_pts.push_back(v);
        else if (v >= mid0 + 0.10 * span_90) high_pts.push_back(v);
    }
    const double z_low = !low_pts.empty() ? detail::quantile_sorted(low_pts, 0.50) : p05;
    const double z_high = !high_pts.empty() ? detail::quantile_sorted(high_pts, 0.50) : p95;
    const double depth_est = z_high - z_low;
    if (!std::isfinite(depth_est) || depth_est <= 1e-12) return st;

    // 4. Resolve polarity (1=Ridge, 2=Trench)
    if (params.polarity == 1 || params.polarity == 2) {
        st.resolved_polarity = params.polarity;
    } else {
        const double hi_exc = p95 - p50;
        const double lo_exc = p50 - p05;
        if (std::abs(hi_exc - lo_exc) > 0.08 * span_90) {
            st.resolved_polarity = (hi_exc >= lo_exc) ? 1 : 2;
        } else {
            st.resolved_polarity = (mean_z >= p50) ? 1 : 2;
        }
    }
    const bool is_ridge = (st.resolved_polarity == 1);
    st.z_base_um = is_ridge ? z_low : z_high;
    st.z_plat_um = is_ridge ? z_high : z_low;
    st.depth_um = depth_est;

    const double thr_bot = z_low + (st.thr_bot_pct / 100.0) * depth_est;
    const double thr_mid = z_low + (st.thr_mid_pct / 100.0) * depth_est;
    const double thr_top = z_low + (st.thr_top_pct / 100.0) * depth_est;

    // 5. Extract candidate closed features on average profile; fallback to representative scanline for 2D pillars/pads
    auto avg_iv = detail::extract_intervals_at_threshold(st.avg_prof_z_um.data(), ns, thr_mid, is_ridge, ds_scan);
    if (avg_iv.empty() && params.polarity == 0) {
        const auto opp_iv = detail::extract_intervals_at_threshold(st.avg_prof_z_um.data(), ns, thr_mid, !is_ridge, ds_scan);
        if (!opp_iv.empty()) {
            st.resolved_polarity = is_ridge ? 2 : 1;
            avg_iv = opp_iv;
            st.z_base_um = !is_ridge ? z_low : z_high;
            st.z_plat_um = !is_ridge ? z_high : z_low;
        }
    }

    int ref_line_k = -1;
    std::vector<int> ref_scan_indices;
    if (avg_iv.empty() && n_lines >= 2) {
        std::vector<double> tmp_row(static_cast<size_t>(ns));
        auto search_ref_scanline = [&](bool pol_ridge, int& out_best_k,
                                       std::vector<detail::CrossingInterval>& out_ivs) {
            out_best_k = -1;
            out_ivs.clear();
            double best_score = -1.0;
            const int probe_cnt = (std::min)(n_lines, 64);
            for (int pk = 0; pk < probe_cnt; ++pk) {
                const int k = (probe_cnt > 1)
                    ? static_cast<int>(std::llround(static_cast<double>(pk) * (n_lines - 1) / static_cast<double>(probe_cnt - 1)))
                    : 0;
                const int oi = ortho_idx[static_cast<size_t>(k)];
                if (st.resolved_orientation == 1) {
                    const double* src = z + static_cast<size_t>(oi) * static_cast<size_t>(nx);
                    std::copy(src, src + ns, tmp_row.begin());
                } else {
                    for (int s = 0; s < ns; ++s) {
                        tmp_row[static_cast<size_t>(s)] = z[static_cast<size_t>(s) * static_cast<size_t>(nx) + static_cast<size_t>(oi)];
                    }
                }
                detail::fill_small_gaps(tmp_row);
                auto ivs = detail::extract_intervals_at_threshold(tmp_row.data(), ns, thr_mid, pol_ridge, ds_scan);
                if (ivs.empty()) continue;

                double max_w = 0.0;
                double max_exc = 0.0;
                for (const auto& iv : ivs) {
                    max_w = (std::max)(max_w, iv.xr - iv.xl);
                    for (int s = iv.idx_l; s <= iv.idx_r && s < ns; ++s) {
                        const double zv = tmp_row[static_cast<size_t>(s)];
                        if (std::isfinite(zv)) {
                            const double exc = pol_ridge ? (zv - thr_mid) : (thr_mid - zv);
                            if (exc > max_exc) max_exc = exc;
                        }
                    }
                }
                if (max_w < 2.0 * ds_scan || max_exc < 0.05 * depth_est) continue;
                const double center_bias = 1.0 - 0.35 * std::abs(static_cast<double>(k) / (std::max)(1, n_lines - 1) - 0.5);
                const double score = (max_exc / depth_est) * (1.0 + 0.15 * static_cast<double>((std::min<size_t>)(ivs.size(), 8))) * center_bias;
                if (score > best_score) {
                    best_score = score;
                    out_best_k = k;
                    out_ivs = std::move(ivs);
                }
            }
        };

        int cand_k = -1;
        std::vector<detail::CrossingInterval> cand_ivs;
        search_ref_scanline(st.resolved_polarity == 1, cand_k, cand_ivs);
        if (cand_ivs.empty() && params.polarity == 0) {
            int opp_k = -1;
            std::vector<detail::CrossingInterval> opp_ivs;
            search_ref_scanline(st.resolved_polarity != 1, opp_k, opp_ivs);
            if (!opp_ivs.empty()) {
                st.resolved_polarity = (st.resolved_polarity == 1) ? 2 : 1;
                const bool new_ridge = (st.resolved_polarity == 1);
                st.z_base_um = new_ridge ? z_low : z_high;
                st.z_plat_um = new_ridge ? z_high : z_low;
                cand_k = opp_k;
                cand_ivs = std::move(opp_ivs);
            }
        }
        if (!cand_ivs.empty()) {
            ref_line_k = cand_k;
            avg_iv = std::move(cand_ivs);
        }
    }

    const bool eff_ridge = (st.resolved_polarity == 1);

    // Handle single-step surface (e.g. 3D Step Height.sur with 1 open step and no closed ridge/trench)
    if (avg_iv.empty()) {
        std::vector<double> line_pos, edge_x20, edge_x50, edge_x80;
        line_pos.reserve(static_cast<size_t>(n_lines));
        edge_x20.reserve(static_cast<size_t>(n_lines));
        edge_x50.reserve(static_cast<size_t>(n_lines));
        edge_x80.reserve(static_cast<size_t>(n_lines));
        std::vector<double> row_buf(static_cast<size_t>(ns));

        const int half_search = (std::max)(4, ns / 4);
        int dom_edge_idx = -1;
        bool edge_rising = true;
        for (int i = 1; i < ns; ++i) {
            const double a = st.avg_prof_z_um[static_cast<size_t>(i - 1)];
            const double b = st.avg_prof_z_um[static_cast<size_t>(i)];
            if ((a < thr_mid && b >= thr_mid) || (a > thr_mid && b <= thr_mid)) {
                dom_edge_idx = i;
                edge_rising = (b >= a);
                break;
            }
        }
        if (dom_edge_idx < 1) return st;

        for (int k = 0; k < n_lines; ++k) {
            const int oi = ortho_idx[static_cast<size_t>(k)];
            if (st.resolved_orientation == 1) {
                const double* src = z + static_cast<size_t>(oi) * static_cast<size_t>(nx);
                std::copy(src, src + ns, row_buf.begin());
            } else {
                for (int s = 0; s < ns; ++s) {
                    row_buf[static_cast<size_t>(s)] = z[static_cast<size_t>(s) * static_cast<size_t>(nx) + static_cast<size_t>(oi)];
                }
            }
            detail::fill_small_gaps(row_buf);

            double x50 = 0.0, x20 = 0.0, x80 = 0.0;
            const bool dir_flag = eff_ridge ? edge_rising : !edge_rising;
            if (!detail::find_nearest_sidewall_crossing(row_buf.data(), ns, dom_edge_idx, half_search, thr_mid, eff_ridge, dir_flag, ds_scan, x50)) {
                continue;
            }
            const int c50 = (std::clamp)(static_cast<int>(std::llround(x50 / ds_scan)), 1, ns - 1);
            if (!detail::find_nearest_sidewall_crossing(row_buf.data(), ns, c50, half_search, thr_bot, eff_ridge, dir_flag, ds_scan, x20)) {
                x20 = x50;
            }
            if (!detail::find_nearest_sidewall_crossing(row_buf.data(), ns, c50, half_search, thr_top, eff_ridge, dir_flag, ds_scan, x80)) {
                x80 = x50;
            }
            const double p_ortho = static_cast<double>(oi) * ds_ortho;
            line_pos.push_back(p_ortho);
            edge_x20.push_back(x20);
            edge_x50.push_back(x50);
            edge_x80.push_back(x80);

            CdScanlineSample smp;
            smp.pos_ortho_um = p_ortho;
            smp.x_left_um = x50;
            smp.x_right_um = static_cast<double>(ns - 1) * ds_scan;
            smp.cd_top_um = (std::max)(0.0, smp.x_right_um - x80);
            smp.cd_mid_um = (std::max)(0.0, smp.x_right_um - x50);
            smp.cd_bot_um = (std::max)(0.0, smp.x_right_um - x20);
            smp.depth_um = depth_est;
            st.scanlines.push_back(smp);
            st.all_left_contours_um.push_back(x50);
            st.all_right_contours_um.push_back(smp.x_right_um);
        }

        st.valid_scanlines = static_cast<int>(st.scanlines.size());
        if (st.valid_scanlines < 1) return st;
        st.feature_count = 1;
        double s20 = 0.0, s50 = 0.0, s80 = 0.0, scd_t = 0.0, scd_m = 0.0, scd_b = 0.0;
        for (size_t i = 0; i < st.scanlines.size(); ++i) {
            s20 += edge_x20[i];
            s50 += edge_x50[i];
            s80 += edge_x80[i];
            scd_t += st.scanlines[i].cd_top_um;
            scd_m += st.scanlines[i].cd_mid_um;
            scd_b += st.scanlines[i].cd_bot_um;
        }
        const double inv_m = 1.0 / static_cast<double>(st.valid_scanlines);
        st.avg_xl_20 = s20 * inv_m;
        st.avg_xl_50 = s50 * inv_m;
        st.avg_xl_80 = s80 * inv_m;
        st.avg_xr_20 = st.avg_xr_50 = st.avg_xr_80 = static_cast<double>(ns - 1) * ds_scan;
        st.top_cd_um = scd_t * inv_m;
        st.mid_cd_um = scd_m * inv_m;
        st.bot_cd_um = scd_b * inv_m;
        const double dz_swa = ((st.thr_top_pct - st.thr_bot_pct) / 100.0) * st.depth_um;
        st.swa_left_deg = std::atan2(dz_swa, (std::max)(std::abs(st.avg_xl_80 - st.avg_xl_20), 1e-12)) * 180.0 / detail::kPi;
        st.swa_right_deg = 90.0;

        double std_l = 0.0;
        const auto res_l = detail::ols_detrend_residuals(line_pos, edge_x50, std_l);
        st.ler_left_3s_nm = 3.0 * 1000.0 * std_l;
        st.ler_right_3s_nm = 0.0;
        st.lwr_3s_nm = st.ler_left_3s_nm;
        st.cd_3sigma_um = st.ler_left_3s_nm * 1e-3;
        if (st.valid_scanlines >= 4) {
            const double dy_eff = (line_pos.back() - line_pos.front()) / static_cast<double>(st.valid_scanlines - 1);
            st.corr_len_xi_um = detail::compute_acf_corr_len(res_l, dy_eff);
            st.rough_exp_alpha = detail::compute_psd_alpha(res_l, {}, dy_eff);
        }
        st.valid = true;
        return st;
    }

    // 6. Select dominant/central closed feature and compute pitch
    st.feature_count = static_cast<int>(avg_iv.size());
    double max_w = 0.0;
    for (const auto& iv : avg_iv) max_w = (std::max)(max_w, iv.xr - iv.xl);
    const double prof_center_x = 0.5 * static_cast<double>(ns - 1) * ds_scan;
    size_t dom_idx = 0;
    double best_dist = std::numeric_limits<double>::infinity();
    for (size_t i = 0; i < avg_iv.size(); ++i) {
        const double w = avg_iv[i].xr - avg_iv[i].xl;
        if (w < 0.25 * max_w) continue;
        const double mid = 0.5 * (avg_iv[i].xl + avg_iv[i].xr);
        const double d = std::abs(mid - prof_center_x);
        if (d < best_dist) {
            best_dist = d;
            dom_idx = i;
        }
    }
    const auto& dom_iv = avg_iv[dom_idx];
    const double target_mid_x = 0.5 * (dom_iv.xl + dom_iv.xr);

    if (avg_iv.size() >= 2) {
        std::vector<double> pitches;
        pitches.reserve(avg_iv.size() - 1);
        for (size_t i = 1; i < avg_iv.size(); ++i) {
            const double c0 = 0.5 * (avg_iv[i - 1].xl + avg_iv[i - 1].xr);
            const double c1 = 0.5 * (avg_iv[i].xl + avg_iv[i].xr);
            if (c1 > c0) pitches.push_back(c1 - c0);
        }
        if (!pitches.empty()) {
            std::sort(pitches.begin(), pitches.end());
            st.pitch_um = detail::quantile_sorted(pitches, 0.50);
        }
    }

    const double match_tol_x = (st.pitch_um > 0.0)
        ? (0.48 * st.pitch_um)
        : (std::max)(max_w * 1.5, 0.35 * static_cast<double>(ns) * ds_scan);
    const int sidewall_step = (std::max)(4, static_cast<int>(std::ceil(0.6 * (dom_iv.xr - dom_iv.xl) / ds_scan)) + 4);

    // 7. Track dominant feature across selected scanlines
    std::vector<double> row_buf(static_cast<size_t>(ns));
    std::vector<double> line_pos, xL20_vec, xL50_vec, xL80_vec, xR20_vec, xR50_vec, xR80_vec;
    std::vector<int> matched_ks;
    line_pos.reserve(static_cast<size_t>(n_lines));
    xL20_vec.reserve(static_cast<size_t>(n_lines));
    xL50_vec.reserve(static_cast<size_t>(n_lines));
    xL80_vec.reserve(static_cast<size_t>(n_lines));
    xR20_vec.reserve(static_cast<size_t>(n_lines));
    xR50_vec.reserve(static_cast<size_t>(n_lines));
    xR80_vec.reserve(static_cast<size_t>(n_lines));
    matched_ks.reserve(static_cast<size_t>(n_lines));

    std::vector<double> ref_avg_acc;
    std::vector<int> ref_avg_cnt;
    if (ref_line_k >= 0) {
        ref_avg_acc.assign(static_cast<size_t>(ns), 0.0);
        ref_avg_cnt.assign(static_cast<size_t>(ns), 0);
    }

    // When using a reference scanline (localized 2D features like nanopillars/pads), track contiguously outward from ref_line_k
    auto process_scanline = [&](int k) -> bool {
        const int oi = ortho_idx[static_cast<size_t>(k)];
        if (st.resolved_orientation == 1) {
            const double* src = z + static_cast<size_t>(oi) * static_cast<size_t>(nx);
            std::copy(src, src + ns, row_buf.begin());
        } else {
            for (int s = 0; s < ns; ++s) {
                row_buf[static_cast<size_t>(s)] = z[static_cast<size_t>(s) * static_cast<size_t>(nx) + static_cast<size_t>(oi)];
            }
        }
        detail::fill_small_gaps(row_buf);

        const auto ivs = detail::extract_intervals_at_threshold(row_buf.data(), ns, thr_mid, eff_ridge, ds_scan);
        if (ivs.empty()) return false;

        const detail::CrossingInterval* chosen = nullptr;
        double d_best = std::numeric_limits<double>::infinity();
        for (const auto& iv : ivs) {
            const double mid = 0.5 * (iv.xl + iv.xr);
            const double d = std::abs(mid - target_mid_x);
            if (d <= match_tol_x && d < d_best) {
                d_best = d;
                chosen = &iv;
            }
        }
        if (!chosen) return false;

        const double xl50 = chosen->xl;
        const double xr50 = chosen->xr;
        double xl20 = xl50, xl80 = xl50, xr20 = xr50, xr80 = xr50;
        detail::find_nearest_sidewall_crossing(row_buf.data(), ns, chosen->idx_l, sidewall_step, thr_bot, eff_ridge, true, ds_scan, xl20);
        detail::find_nearest_sidewall_crossing(row_buf.data(), ns, chosen->idx_l, sidewall_step, thr_top, eff_ridge, true, ds_scan, xl80);
        detail::find_nearest_sidewall_crossing(row_buf.data(), ns, chosen->idx_r, sidewall_step, thr_bot, eff_ridge, false, ds_scan, xr20);
        detail::find_nearest_sidewall_crossing(row_buf.data(), ns, chosen->idx_r, sidewall_step, thr_top, eff_ridge, false, ds_scan, xr80);

        double local_ext = row_buf[static_cast<size_t>(chosen->idx_l)];
        for (int s = chosen->idx_l; s <= chosen->idx_r && s < ns; ++s) {
            const double zv = row_buf[static_cast<size_t>(s)];
            if (!std::isfinite(zv)) continue;
            if (eff_ridge ? (zv > local_ext) : (zv < local_ext)) local_ext = zv;
        }
        const double local_depth = eff_ridge
            ? (std::max)(0.0, local_ext - st.z_base_um)
            : (std::max)(0.0, st.z_base_um - local_ext);

        CdScanlineSample smp;
        smp.pos_ortho_um = static_cast<double>(oi) * ds_ortho;
        smp.x_left_um = xl50;
        smp.x_right_um = xr50;
        smp.cd_top_um = (std::max)(0.0, xr80 - xl80);
        smp.cd_mid_um = (std::max)(0.0, xr50 - xl50);
        smp.cd_bot_um = (std::max)(0.0, xr20 - xl20);
        smp.depth_um = (local_depth > 1e-12) ? local_depth : depth_est;

        st.scanlines.push_back(smp);
        st.all_left_contours_um.push_back(xl50);
        st.all_right_contours_um.push_back(xr50);
        line_pos.push_back(smp.pos_ortho_um);
        xL20_vec.push_back(xl20);
        xL50_vec.push_back(xl50);
        xL80_vec.push_back(xl80);
        xR20_vec.push_back(xr20);
        xR50_vec.push_back(xr50);
        xR80_vec.push_back(xr80);
        matched_ks.push_back(k);
        if (ref_line_k >= 0) {
            for (int s = 0; s < ns; ++s) {
                const double zv = row_buf[static_cast<size_t>(s)];
                if (std::isfinite(zv)) {
                    ref_avg_acc[static_cast<size_t>(s)] += zv;
                    ++ref_avg_cnt[static_cast<size_t>(s)];
                }
            }
        }
        return true;
    };

    if (ref_line_k < 0) {
        for (int k = 0; k < n_lines; ++k) {
            (void)process_scanline(k);
        }
    } else {
        int k_lo = ref_line_k;
        while (k_lo > 0 && process_scanline(k_lo - 1)) {
            --k_lo;
        }
        // Reverse prefix [0..size) so scanlines remain ordered monotonically by pos_ortho_um
        std::reverse(st.scanlines.begin(), st.scanlines.end());
        std::reverse(st.all_left_contours_um.begin(), st.all_left_contours_um.end());
        std::reverse(st.all_right_contours_um.begin(), st.all_right_contours_um.end());
        std::reverse(line_pos.begin(), line_pos.end());
        std::reverse(xL20_vec.begin(), xL20_vec.end());
        std::reverse(xL50_vec.begin(), xL50_vec.end());
        std::reverse(xL80_vec.begin(), xL80_vec.end());
        std::reverse(xR20_vec.begin(), xR20_vec.end());
        std::reverse(xR50_vec.begin(), xR50_vec.end());
        std::reverse(xR80_vec.begin(), xR80_vec.end());
        (void)process_scanline(ref_line_k);
        int k_hi = ref_line_k;
        while (k_hi + 1 < n_lines && process_scanline(k_hi + 1)) {
            ++k_hi;
        }
        for (int s = 0; s < ns; ++s) {
            if (ref_avg_cnt[static_cast<size_t>(s)] > 0) {
                st.avg_prof_z_um[static_cast<size_t>(s)] =
                    ref_avg_acc[static_cast<size_t>(s)] / static_cast<double>(ref_avg_cnt[static_cast<size_t>(s)]);
            }
        }
    }

    st.valid_scanlines = static_cast<int>(st.scanlines.size());
    if (st.valid_scanlines == 0) return st;

    // 8. Aggregate CD, SWA, SEMI P47 3-sigma LER/LWR, correlation length xi, roughness alpha
    double sum_top = 0.0, sum_mid = 0.0, sum_bot = 0.0, sum_dep = 0.0;
    double sxL20 = 0.0, sxL50 = 0.0, sxL80 = 0.0, sxR20 = 0.0, sxR50 = 0.0, sxR80 = 0.0;
    for (size_t i = 0; i < st.scanlines.size(); ++i) {
        sum_top += st.scanlines[i].cd_top_um;
        sum_mid += st.scanlines[i].cd_mid_um;
        sum_bot += st.scanlines[i].cd_bot_um;
        sum_dep += st.scanlines[i].depth_um;
        sxL20 += xL20_vec[i]; sxL50 += xL50_vec[i]; sxL80 += xL80_vec[i];
        sxR20 += xR20_vec[i]; sxR50 += xR50_vec[i]; sxR80 += xR80_vec[i];
    }
    const double inv_n = 1.0 / static_cast<double>(st.valid_scanlines);
    st.top_cd_um = sum_top * inv_n;
    st.mid_cd_um = sum_mid * inv_n;
    st.bot_cd_um = sum_bot * inv_n;
    st.depth_um = sum_dep * inv_n;
    st.avg_xl_20 = sxL20 * inv_n; st.avg_xl_50 = sxL50 * inv_n; st.avg_xl_80 = sxL80 * inv_n;
    st.avg_xr_20 = sxR20 * inv_n; st.avg_xr_50 = sxR50 * inv_n; st.avg_xr_80 = sxR80 * inv_n;

    if (st.valid_scanlines >= 2) {
        double var_cd = 0.0;
        for (const auto& smp : st.scanlines) {
            const double d = smp.cd_mid_um - st.mid_cd_um;
            var_cd += d * d;
        }
        st.cd_3sigma_um = 3.0 * std::sqrt(var_cd / static_cast<double>(st.valid_scanlines - 1));
    }

    const double dz_swa = ((st.thr_top_pct - st.thr_bot_pct) / 100.0) * st.depth_um;
    st.swa_left_deg = std::atan2(dz_swa, (std::max)(std::abs(st.avg_xl_80 - st.avg_xl_20), 1e-12)) * 180.0 / detail::kPi;
    st.swa_right_deg = std::atan2(dz_swa, (std::max)(std::abs(st.avg_xr_80 - st.avg_xr_20), 1e-12)) * 180.0 / detail::kPi;

    if (st.valid_scanlines >= 3) {
        double std_l = 0.0, std_r = 0.0, std_w = 0.0;
        std::vector<double> widths(st.scanlines.size());
        for (size_t i = 0; i < st.scanlines.size(); ++i) widths[i] = st.scanlines[i].cd_mid_um;

        const auto res_l = detail::ols_detrend_residuals(line_pos, xL50_vec, std_l);
        const auto res_r = detail::ols_detrend_residuals(line_pos, xR50_vec, std_r);
        (void)detail::ols_detrend_residuals(line_pos, widths, std_w);

        st.ler_left_3s_nm = 3.0 * 1000.0 * std_l;
        st.ler_right_3s_nm = 3.0 * 1000.0 * std_r;
        st.lwr_3s_nm = 3.0 * 1000.0 * std_w;

        if (st.valid_scanlines >= 4 && line_pos.back() > line_pos.front()) {
            const double dy_eff = (line_pos.back() - line_pos.front()) / static_cast<double>(st.valid_scanlines - 1);
            const double xi_l = detail::compute_acf_corr_len(res_l, dy_eff);
            const double xi_r = detail::compute_acf_corr_len(res_r, dy_eff);
            st.corr_len_xi_um = (xi_l > 0.0 && xi_r > 0.0) ? (0.5 * (xi_l + xi_r)) : (std::max)(xi_l, xi_r);
            st.rough_exp_alpha = detail::compute_psd_alpha(res_l, res_r, dy_eff);
        }
    }

    st.valid = true;
    return st;
}

inline bool ExportCdTrenchCsv(const std::wstring& path, const CdTrenchStudy& st) {
    if (path.empty() || !st.valid) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;

    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "metric,value,unit\r\n";
    oss << "orientation," << (st.resolved_orientation == 1 ? "Vertical(X-scan)" : "Horizontal(Y-scan)") << ",mode\r\n";
    oss << "polarity," << (st.resolved_polarity == 1 ? "Ridge" : "Trench") << ",mode\r\n";
    oss << "feature_count," << st.feature_count << ",count\r\n";
    oss << "valid_scanlines," << st.valid_scanlines << ",count\r\n";
    oss << "top_cd," << st.top_cd_um << ",um\r\n";
    oss << "mid_cd," << st.mid_cd_um << ",um\r\n";
    oss << "bot_cd," << st.bot_cd_um << ",um\r\n";
    oss << "cd_3sigma," << st.cd_3sigma_um << ",um\r\n";
    oss << "pitch," << st.pitch_um << ",um\r\n";
    oss << "depth," << st.depth_um << ",um\r\n";
    oss << "swa_left," << st.swa_left_deg << ",deg\r\n";
    oss << "swa_right," << st.swa_right_deg << ",deg\r\n";
    oss << "ler_left_3sigma," << st.ler_left_3s_nm << ",nm\r\n";
    oss << "ler_right_3sigma," << st.ler_right_3s_nm << ",nm\r\n";
    oss << "lwr_3sigma," << st.lwr_3s_nm << ",nm\r\n";
    oss << "corr_len_xi," << st.corr_len_xi_um << ",um\r\n";
    oss << "rough_exp_alpha," << st.rough_exp_alpha << ",1\r\n\r\n";

    oss << "pos_ortho_um,x_left_um,x_right_um,cd_top_um,cd_mid_um,cd_bot_um,depth_um\r\n";
    for (const auto& s : st.scanlines) {
        oss << s.pos_ortho_um << ","
            << s.x_left_um << ","
            << s.x_right_um << ","
            << s.cd_top_um << ","
            << s.cd_mid_um << ","
            << s.cd_bot_um << ","
            << s.depth_um << "\r\n";
    }

    const std::string body = oss.str();
    const size_t nw = fwrite(body.data(), 1, body.size(), fp);
    fclose(fp);
    return nw == body.size();
}

} // namespace m11::cdtrench
