#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace m11::motif {

struct RoughnessMotif {
    double x_start_um = 0.0;
    double x_end_um = 0.0;
    double z_p1_um = 0.0;
    double z_v_um = 0.0;
    double z_p2_um = 0.0;
    double depth_um = 0.0; // H_j
    double ar_um = 0.0;    // AR_j = x_end - x_start
};

struct WavinessMotif {
    double x_start_um = 0.0;
    double x_end_um = 0.0;
    double z_p1_um = 0.0;
    double z_v_um = 0.0;
    double z_p2_um = 0.0;
    double depth_um = 0.0; // W_k
    double aw_um = 0.0;    // AW_k
};

struct MotifStudy {
    bool valid = false;
    double a_limit_um = 500.0;   // Roughness spacing limit A
    double b_limit_um = 2500.0;  // Waviness spacing limit B
    std::vector<double> x_um;
    std::vector<double> z_um;
    std::vector<RoughnessMotif> r_motifs;
    std::vector<WavinessMotif> w_motifs;
    std::vector<std::pair<double, double>> waviness_envelope; // (x_um, z_um) upper envelope
    double r_um = 0.0;    // Mean roughness motif depth R
    double rx_um = 0.0;   // Max roughness motif depth Rx
    double ar_um = 0.0;   // Mean roughness motif spacing AR
    double w_um = 0.0;    // Mean waviness motif depth W
    double wx_um = 0.0;   // Max waviness motif depth Wx
    double aw_um = 0.0;   // Mean waviness motif spacing AW
};

namespace detail {

struct RawMotifCell {
    double x_p1 = 0.0, z_p1 = 0.0;
    double x_v = 0.0, z_v = 0.0;
    double x_p2 = 0.0, z_p2 = 0.0;
};

struct ExtremumPt {
    double x = 0.0;
    double z = 0.0;
    bool is_peak = false;
};

inline std::vector<ExtremumPt> extract_alternating_extrema(
    const std::vector<double>& xs,
    const std::vector<double>& zs
) {
    std::vector<ExtremumPt> raw;
    const size_t n = xs.size();
    if (n < 3) return raw;

    int dir = 0; // +1 rising, -1 falling
    size_t plat_start = 0;
    for (size_t i = 1; i < n; ++i) {
        const double dz = zs[i] - zs[i - 1];
        if (std::abs(dz) <= 1e-15) continue;
        const int new_dir = (dz > 0.0) ? 1 : -1;
        if (dir == 0) {
            // Beginning of profile: mark endpoint as opposite extremum of the first slope
            raw.push_back({xs[0], zs[0], new_dir < 0});
            dir = new_dir;
            plat_start = i;
        } else if (new_dir != dir) {
            // Reversal around [plat_start .. i-1]
            const size_t mid = (plat_start + (i - 1)) / 2;
            raw.push_back({xs[mid], zs[mid], dir > 0});
            dir = new_dir;
            plat_start = i;
        } else {
            plat_start = i;
        }
    }
    if (dir != 0) {
        raw.push_back({xs.back(), zs.back(), dir > 0});
    }

    // Ensure strict peak-valley alternation and start/end on peaks for complete motifs
    if (raw.size() >= 2 && !raw.front().is_peak) {
        raw.erase(raw.begin());
    }
    if (raw.size() >= 2 && !raw.back().is_peak) {
        raw.pop_back();
    }
    return raw;
}

inline std::vector<RawMotifCell> run_iso12085_merge_stage(
    const std::vector<double>& xs,
    const std::vector<double>& zs,
    double spacing_limit_um,
    double global_span_um
) {
    std::vector<RawMotifCell> cells;
    if (xs.size() < 3 || zs.size() != xs.size()) return cells;

    const auto ext = extract_alternating_extrema(xs, zs);
    if (ext.size() < 3) return cells;

    for (size_t i = 0; i + 2 < ext.size(); i += 2) {
        if (!ext[i].is_peak || ext[i + 1].is_peak || !ext[i + 2].is_peak) continue;
        cells.push_back({
            ext[i].x, ext[i].z,
            ext[i + 1].x, ext[i + 1].z,
            ext[i + 2].x, ext[i + 2].z
        });
    }
    if (cells.empty()) return cells;

    const double noise_thr = 0.05 * (std::max)(global_span_um, 1e-12);

    // Iterative ISO 12085 motif combination loop
    bool changed = true;
    int guard_iters = 0;
    while (changed && cells.size() >= 2 && guard_iters++ < 4096) {
        changed = false;
        size_t best_idx = cells.size();
        double best_score = std::numeric_limits<double>::infinity();

        for (size_t i = 0; i + 1 < cells.size(); ++i) {
            const auto& L = cells[i];
            const auto& R = cells[i + 1];
            const double merged_w = R.x_p2 - L.x_p1;
            if (merged_w > spacing_limit_um + 1e-9) continue;

            const double z_mid_p = 0.5 * (L.z_p2 + R.z_p1);
            const double h_l = z_mid_p - L.z_v;
            const double h_r = z_mid_p - R.z_v;
            const double min_sub_h = (std::min)(h_l, h_r);

            // Condition A: tiny local bump / noise peak < 5% of global range
            const bool tiny_noise_peak = (min_sub_h < noise_thr);

            // Condition B: ISO 12085 envelope + depth monotonicity criteria
            // Shared middle peak P2 must lie strictly below both outer peaks, and
            // the smaller sub-depth must be <= 60% of the merged motif depth.
            const double min_outer_p = (std::min)(L.z_p1, R.z_p2);
            const double v_min = (std::min)(L.z_v, R.z_v);
            const double merged_depth = 0.5 * (L.z_p1 + R.z_p2) - v_min;
            const bool below_outer = (z_mid_p < min_outer_p - 1e-9);
            const bool iso_depth_cond = below_outer && (merged_depth > 1e-12) &&
                                        (min_sub_h <= 0.60 * merged_depth);

            if (tiny_noise_peak || iso_depth_cond) {
                if (min_sub_h < best_score) {
                    best_score = min_sub_h;
                    best_idx = i;
                }
            }
        }

        if (best_idx + 1 < cells.size()) {
            auto& L = cells[best_idx];
            const auto& R = cells[best_idx + 1];
            if (R.z_v < L.z_v) {
                L.z_v = R.z_v;
                L.x_v = R.x_v;
            }
            L.x_p2 = R.x_p2;
            L.z_p2 = R.z_p2;
            cells.erase(cells.begin() + static_cast<ptrdiff_t>(best_idx + 1));
            changed = true;
        }
    }

    return cells;
}

} // namespace detail

inline MotifStudy ComputeIso12085Motif(
    const std::vector<double>& x_um,
    const std::vector<double>& z_um,
    double a_limit_um = 500.0,
    double b_limit_um = 2500.0
) {
    MotifStudy st;
    const double a_lim = (std::isfinite(a_limit_um) && a_limit_um > 1e-6) ? a_limit_um : 500.0;
    const double b_lim = (std::isfinite(b_limit_um) && b_limit_um > 1e-6)
        ? (std::max)(a_lim * 1.5, b_limit_um)
        : (std::max)(a_lim * 1.5, 2500.0);
    st.a_limit_um = a_lim;
    st.b_limit_um = b_lim;

    const size_t n_in = (std::min)(x_um.size(), z_um.size());
    if (n_in < 4) return st;

    st.x_um.reserve(n_in);
    st.z_um.reserve(n_in);
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (size_t i = 0; i < n_in; ++i) {
        if (std::isfinite(x_um[i]) && std::isfinite(z_um[i])) {
            st.x_um.push_back(x_um[i]);
            st.z_um.push_back(z_um[i]);
            if (z_um[i] < zmin) zmin = z_um[i];
            if (z_um[i] > zmax) zmax = z_um[i];
        }
    }
    if (st.x_um.size() < 4 || !std::isfinite(zmin) || !std::isfinite(zmax)) {
        st.x_um.clear();
        st.z_um.clear();
        return st;
    }

    const double span = (std::max)(0.0, zmax - zmin);
    if (span < 1e-12) {
        st.valid = true;
        st.waviness_envelope.emplace_back(st.x_um.front(), st.z_um.front());
        st.waviness_envelope.emplace_back(st.x_um.back(), st.z_um.back());
        return st;
    }

    // Stage 1: Roughness Motifs with spacing limit A
    const auto r_cells = detail::run_iso12085_merge_stage(st.x_um, st.z_um, a_lim, span);
    if (!r_cells.empty()) {
        st.r_motifs.reserve(r_cells.size());
        double r_sum = 0.0, rx = 0.0, ar_sum = 0.0;
        for (const auto& c : r_cells) {
            RoughnessMotif rm;
            rm.x_start_um = c.x_p1;
            rm.x_end_um = c.x_p2;
            rm.z_p1_um = c.z_p1;
            rm.z_v_um = c.z_v;
            rm.z_p2_um = c.z_p2;
            rm.depth_um = (std::max)(0.0, 0.5 * (c.z_p1 + c.z_p2) - c.z_v);
            rm.ar_um = (std::max)(0.0, c.x_p2 - c.x_p1);
            r_sum += rm.depth_um;
            if (rm.depth_um > rx) rx = rm.depth_um;
            ar_sum += rm.ar_um;
            st.r_motifs.push_back(rm);
        }
        const double cnt = static_cast<double>(st.r_motifs.size());
        st.r_um = r_sum / cnt;
        st.rx_um = rx;
        st.ar_um = ar_sum / cnt;
    }

    // Stage 2: Build upper envelope nodes from Stage 1 roughness peaks, then merge with limit B
    std::vector<double> env_x, env_z;
    if (!r_cells.empty()) {
        env_x.reserve(r_cells.size() + 1);
        env_z.reserve(r_cells.size() + 1);
        env_x.push_back(r_cells.front().x_p1);
        env_z.push_back(r_cells.front().z_p1);
        for (const auto& c : r_cells) {
            if (c.x_p2 > env_x.back() + 1e-12) {
                env_x.push_back(c.x_p2);
                env_z.push_back(c.z_p2);
            }
        }
    }

    if (env_x.size() >= 3) {
        double e_min = env_z.front(), e_max = env_z.front();
        for (double vz : env_z) {
            if (vz < e_min) e_min = vz;
            if (vz > e_max) e_max = vz;
        }
        const double e_span = (std::max)(0.0, e_max - e_min);
        const auto w_cells = (e_span > 1e-12)
            ? detail::run_iso12085_merge_stage(env_x, env_z, b_lim, e_span)
            : std::vector<detail::RawMotifCell>{};

        if (!w_cells.empty()) {
            st.w_motifs.reserve(w_cells.size());
            double w_sum = 0.0, wx = 0.0, aw_sum = 0.0;
            for (const auto& c : w_cells) {
                WavinessMotif wm;
                wm.x_start_um = c.x_p1;
                wm.x_end_um = c.x_p2;
                wm.z_p1_um = c.z_p1;
                wm.z_v_um = c.z_v;
                wm.z_p2_um = c.z_p2;
                wm.depth_um = (std::max)(0.0, 0.5 * (c.z_p1 + c.z_p2) - c.z_v);
                wm.aw_um = (std::max)(0.0, c.x_p2 - c.x_p1);
                w_sum += wm.depth_um;
                if (wm.depth_um > wx) wx = wm.depth_um;
                aw_sum += wm.aw_um;
                st.w_motifs.push_back(wm);
            }
            const double wcnt = static_cast<double>(st.w_motifs.size());
            st.w_um = w_sum / wcnt;
            st.wx_um = wx;
            st.aw_um = aw_sum / wcnt;

            st.waviness_envelope.reserve(w_cells.size() + 1);
            st.waviness_envelope.emplace_back(w_cells.front().x_p1, w_cells.front().z_p1);
            for (const auto& c : w_cells) {
                st.waviness_envelope.emplace_back(c.x_p2, c.z_p2);
            }
        } else {
            st.waviness_envelope.reserve(env_x.size());
            for (size_t i = 0; i < env_x.size(); ++i) {
                st.waviness_envelope.emplace_back(env_x[i], env_z[i]);
            }
        }
    } else if (!env_x.empty()) {
        for (size_t i = 0; i < env_x.size(); ++i) {
            st.waviness_envelope.emplace_back(env_x[i], env_z[i]);
        }
    } else {
        st.waviness_envelope.emplace_back(st.x_um.front(), st.z_um.front());
        st.waviness_envelope.emplace_back(st.x_um.back(), st.z_um.back());
    }

    st.valid = true;
    return st;
}

} // namespace m11::motif
