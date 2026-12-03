#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cwctype>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "m11_compute_engine.hpp"

namespace m11::stitch {

struct StitchTileInput {
    std::wstring name;
    mt::StudiableGrid grid;
};

struct StitchConfig {
    int rows = 2;
    int cols = 2;
    bool serpentine = false;
    double est_overlap_pct = 25.0;
    bool enable_fft_align = true;
    bool enable_z_adjust = true;
    bool enable_feather = true;
};

struct StitchPlacedTile {
    int row = 0;
    int col = 0;
    double offset_x_px = 0.0;
    double offset_y_px = 0.0;
    double offset_z_um = 0.0;
    double slope_x = 0.0;
    double slope_y = 0.0;
    double pair_ncc = 0.0;
};

struct StitchResult {
    bool ok = false;
    mt::StudiableGrid stitched;
    std::vector<StitchPlacedTile> placed;
    double seam_rms_um = 0.0;
    double max_reg_err_px = 0.0;
    std::wstring summary;
};

namespace detail {

inline bool solve_linear_sys(std::vector<double>& A, std::vector<double>& b, int n, std::vector<double>& x) {
    if (n <= 0) return false;
    x.assign(static_cast<size_t>(n), 0.0);
    for (int col = 0; col < n; ++col) {
        int piv = col;
        double max_v = std::abs(A[static_cast<size_t>(col) * n + col]);
        for (int r = col + 1; r < n; ++r) {
            const double v = std::abs(A[static_cast<size_t>(r) * n + col]);
            if (v > max_v) {
                max_v = v;
                piv = r;
            }
        }
        if (max_v < 1e-14) return false;
        if (piv != col) {
            for (int c = col; c < n; ++c) {
                std::swap(A[static_cast<size_t>(col) * n + c], A[static_cast<size_t>(piv) * n + c]);
            }
            std::swap(b[static_cast<size_t>(col)], b[static_cast<size_t>(piv)]);
        }
        const double diag = A[static_cast<size_t>(col) * n + col];
        for (int r = col + 1; r < n; ++r) {
            const double f = A[static_cast<size_t>(r) * n + col] / diag;
            if (f == 0.0) continue;
            for (int c = col; c < n; ++c) {
                A[static_cast<size_t>(r) * n + c] -= f * A[static_cast<size_t>(col) * n + c];
            }
            b[static_cast<size_t>(r)] -= f * b[static_cast<size_t>(col)];
        }
    }
    for (int r = n - 1; r >= 0; --r) {
        double s = b[static_cast<size_t>(r)];
        for (int c = r + 1; c < n; ++c) {
            s -= A[static_cast<size_t>(r) * n + c] * x[static_cast<size_t>(c)];
        }
        x[static_cast<size_t>(r)] = s / A[static_cast<size_t>(r) * n + r];
    }
    return true;
}

inline void fft_2d_complex(std::vector<std::complex<double>>& grid, size_t px, size_t py, bool inverse) {
    std::vector<std::complex<double>> row_buf(px);
    for (size_t y = 0; y < py; ++y) {
        std::copy(grid.begin() + static_cast<ptrdiff_t>(y * px),
                  grid.begin() + static_cast<ptrdiff_t>((y + 1) * px), row_buf.begin());
        mt::fft_radix2(row_buf, inverse);
        std::copy(row_buf.begin(), row_buf.end(), grid.begin() + static_cast<ptrdiff_t>(y * px));
    }
    std::vector<std::complex<double>> col_buf(py);
    for (size_t x = 0; x < px; ++x) {
        for (size_t y = 0; y < py; ++y) col_buf[y] = grid[y * px + x];
        mt::fft_radix2(col_buf, inverse);
        for (size_t y = 0; y < py; ++y) grid[y * px + x] = col_buf[y];
    }
}

inline void subtract_patch_plane(std::vector<double>& patch, int pw, int ph) {
    double Sxx = 0, Sxy = 0, Sx = 0, Syy = 0, Sy = 0, S1 = 0;
    double Sxz = 0, Syz = 0, Sz = 0;
    for (int y = 0; y < ph; ++y) {
        for (int x = 0; x < pw; ++x) {
            const double v = patch[static_cast<size_t>(y) * pw + x];
            if (!std::isfinite(v)) continue;
            const double fx = static_cast<double>(x);
            const double fy = static_cast<double>(y);
            Sxx += fx * fx; Sxy += fx * fy; Sx += fx;
            Syy += fy * fy; Sy += fy; S1 += 1.0;
            Sxz += fx * v; Syz += fy * v; Sz += v;
        }
    }
    if (S1 < 4.0) return;
    std::vector<double> M = {
        Sxx, Sxy, Sx,
        Sxy, Syy, Sy,
        Sx,  Sy,  S1
    };
    std::vector<double> rhs = {Sxz, Syz, Sz};
    std::vector<double> c;
    if (!solve_linear_sys(M, rhs, 3, c)) {
        const double mean = Sz / S1;
        for (double& v : patch) v = std::isfinite(v) ? (v - mean) : 0.0;
        return;
    }
    for (int y = 0; y < ph; ++y) {
        for (int x = 0; x < pw; ++x) {
            double& v = patch[static_cast<size_t>(y) * pw + x];
            v = std::isfinite(v) ? (v - (c[0] * x + c[1] * y + c[2])) : 0.0;
        }
    }
}

inline void phase_correlate_strips(
    const mt::StudiableGrid& A, int ax0, int ay0,
    const mt::StudiableGrid& B, int bx0, int by0,
    int pw, int ph,
    double& out_ddx, double& out_ddy, double& out_ncc
) {
    out_ddx = 0.0;
    out_ddy = 0.0;
    out_ncc = 0.0;
    if (pw < 8 || ph < 8) return;

    std::vector<double> pa(static_cast<size_t>(pw) * ph, 0.0);
    std::vector<double> pb(static_cast<size_t>(pw) * ph, 0.0);
    for (int y = 0; y < ph; ++y) {
        for (int x = 0; x < pw; ++x) {
            const int ax = (std::clamp)(ax0 + x, 0, A.nx - 1);
            const int ay = (std::clamp)(ay0 + y, 0, A.ny - 1);
            const int bx = (std::clamp)(bx0 + x, 0, B.nx - 1);
            const int by = (std::clamp)(by0 + y, 0, B.ny - 1);
            pa[static_cast<size_t>(y) * pw + x] = A.z_um[static_cast<size_t>(ay) * A.nx + ax];
            pb[static_cast<size_t>(y) * pw + x] = B.z_um[static_cast<size_t>(by) * B.nx + bx];
        }
    }
    subtract_patch_plane(pa, pw, ph);
    subtract_patch_plane(pb, pw, ph);

    std::vector<double> hx(static_cast<size_t>(pw)), hy(static_cast<size_t>(ph));
    for (int x = 0; x < pw; ++x) hx[static_cast<size_t>(x)] = 0.5 * (1.0 - std::cos(2.0 * mt::kPi * x / (std::max)(1, pw - 1)));
    for (int y = 0; y < ph; ++y) hy[static_cast<size_t>(y)] = 0.5 * (1.0 - std::cos(2.0 * mt::kPi * y / (std::max)(1, ph - 1)));

    size_t px = 1, py = 1;
    while (px < static_cast<size_t>(pw * 2)) px <<= 1;
    while (py < static_cast<size_t>(ph * 2)) py <<= 1;
    px = (std::min<size_t>)(px, 256);
    py = (std::min<size_t>)(py, 256);

    std::vector<std::complex<double>> fa(px * py, std::complex<double>(0.0, 0.0));
    std::vector<std::complex<double>> fb(px * py, std::complex<double>(0.0, 0.0));
    for (int y = 0; y < ph; ++y) {
        const size_t ty = static_cast<size_t>(y) % py;
        for (int x = 0; x < pw; ++x) {
            const size_t tx = static_cast<size_t>(x) % px;
            const double w = hx[static_cast<size_t>(x)] * hy[static_cast<size_t>(y)];
            fa[ty * px + tx] += std::complex<double>(pa[static_cast<size_t>(y) * pw + x] * w, 0.0);
            fb[ty * px + tx] += std::complex<double>(pb[static_cast<size_t>(y) * pw + x] * w, 0.0);
        }
    }

    fft_2d_complex(fa, px, py, false);
    fft_2d_complex(fb, px, py, false);

    // Regularized FFT cross-power spectrum (suppresses high-freq quantization noise)
    std::vector<std::complex<double>> cps(px * py);
    double max_mag = 0.0;
    for (size_t i = 0; i < px * py; ++i) {
        cps[i] = fa[i] * std::conj(fb[i]);
        const double m = std::abs(cps[i]);
        if (m > max_mag) max_mag = m;
    }
    const double reg = max_mag * 0.02 + 1e-12;
    for (size_t i = 0; i < px * py; ++i) {
        const double m = std::abs(cps[i]);
        cps[i] = cps[i] / (m + reg);
    }
    fft_2d_complex(cps, px, py, true);

    const int max_sx = (std::max)(8, (std::min)(pw / 2, 28));
    const int max_sy = (std::max)(8, (std::min)(ph / 2, 28));
    size_t best_x = 0, best_y = 0;
    double best_val = -1e30;
    for (size_t ky = 0; ky < py; ++ky) {
        const int sy = (ky <= py / 2) ? static_cast<int>(ky) : static_cast<int>(ky) - static_cast<int>(py);
        if (std::abs(sy) > max_sy) continue;
        for (size_t kx = 0; kx < px; ++kx) {
            const int sx = (kx <= px / 2) ? static_cast<int>(kx) : static_cast<int>(kx) - static_cast<int>(px);
            if (std::abs(sx) > max_sx) continue;
            const double v = cps[ky * px + kx].real();
            if (v > best_val) {
                best_val = v;
                best_x = kx;
                best_y = ky;
            }
        }
    }

    const int init_ix = (best_x <= px / 2) ? static_cast<int>(best_x) : (static_cast<int>(best_x) - static_cast<int>(px));
    const int init_iy = (best_y <= py / 2) ? static_cast<int>(best_y) : (static_cast<int>(best_y) - static_cast<int>(py));

    // Helper: compute plane-leveled NCC on true overlap of A and B at shift (sx, sy)
    auto eval_overlap_ncc = [&](double sx, double sy) -> double {
        const int x_start = (std::max)(0, static_cast<int>(std::ceil(static_cast<double>(ax0) - sx)) - ax0);
        const int y_start = (std::max)(0, static_cast<int>(std::ceil(static_cast<double>(ay0) - sy)) - ay0);
        const int x_end = (std::min)(A.nx - 1 - ax0, static_cast<int>(std::floor(static_cast<double>(B.nx - 1 - bx0) + sx)));
        const int y_end = (std::min)(A.ny - 1 - ay0, static_cast<int>(std::floor(static_cast<double>(B.ny - 1 - by0) + sy)));
        if (x_end - x_start < 8 || y_end - y_start < 8) return -1.0;

        // Sample up to 64x64 grid across the true overlap
        const int step_x = (std::max)(1, (x_end - x_start + 1) / 48);
        const int step_y = (std::max)(1, (y_end - y_start + 1) / 48);
        std::vector<double> va, vb;
        std::vector<double> cxs, cys;
        for (int dy = y_start; dy <= y_end; dy += step_y) {
            const double by = static_cast<double>(by0 + dy) - sy;
            const int ay = ay0 + dy;
            if (ay < 0 || ay >= A.ny || by < 0.0 || by > static_cast<double>(B.ny - 1)) continue;
            for (int dx = x_start; dx <= x_end; dx += step_x) {
                const double bx = static_cast<double>(bx0 + dx) - sx;
                const int ax = ax0 + dx;
                if (ax < 0 || ax >= A.nx || bx < 0.0 || bx > static_cast<double>(B.nx - 1)) continue;
                const double za = A.z_um[static_cast<size_t>(ay) * A.nx + ax];
                const double zb = mt::sample_bilinear(B.z_um, B.nx, B.ny, bx, by);
                if (std::isfinite(za) && std::isfinite(zb)) {
                    va.push_back(za);
                    vb.push_back(zb);
                    cxs.push_back(static_cast<double>(dx));
                    cys.push_back(static_cast<double>(dy));
                }
            }
        }
        if (va.size() < 24) return -1.0;

        // Level each patch independently (removes Z offset and linear tile tilt)
        auto level_vec = [&](std::vector<double>& v) {
            double Sxx = 0, Sxy = 0, Sx = 0, Syy = 0, Sy = 0, S1 = 0, Sxz = 0, Syz = 0, Sz = 0;
            for (size_t i = 0; i < v.size(); ++i) {
                const double x = cxs[i], y = cys[i], z = v[i];
                Sxx += x * x; Sxy += x * y; Sx += x;
                Syy += y * y; Sy += y; S1 += 1.0;
                Sxz += x * z; Syz += y * z; Sz += z;
            }
            std::vector<double> M = {Sxx, Sxy, Sx, Sxy, Syy, Sy, Sx, Sy, S1};
            std::vector<double> rhs = {Sxz, Syz, Sz}, c;
            if (solve_linear_sys(M, rhs, 3, c)) {
                for (size_t i = 0; i < v.size(); ++i) v[i] -= (c[0] * cxs[i] + c[1] * cys[i] + c[2]);
            }
        };
        level_vec(va);
        level_vec(vb);

        double s_aa = 0.0, s_bb = 0.0, s_ab = 0.0;
        for (size_t i = 0; i < va.size(); ++i) {
            s_aa += va[i] * va[i];
            s_bb += vb[i] * vb[i];
            s_ab += va[i] * vb[i];
        }
        const double denom = std::sqrt(s_aa * s_bb);
        return (denom > 1e-12) ? (std::clamp)(s_ab / denom, -1.0, 1.0) : -1.0;
    };

    // Local NCC refinement around FFT peak (plus check (0,0) in case FFT wrapped)
    int best_ix = init_ix, best_iy = init_iy;
    double best_ncc = -2.0;
    for (int dy = -3; dy <= 3; ++dy) {
        for (int dx = -3; dx <= 3; ++dx) {
            const double c = eval_overlap_ncc(init_ix + dx, init_iy + dy);
            if (c > best_ncc) {
                best_ncc = c;
                best_ix = init_ix + dx;
                best_iy = init_iy + dy;
            }
        }
    }
    if (best_ncc < 0.85) {
        // Fallback coarse sweep in [-10..10] if strip tilt/wrap misled FFT peak
        for (int sy = -10; sy <= 10; ++sy) {
            for (int sx = -10; sx <= 10; ++sx) {
                const double c = eval_overlap_ncc(sx, sy);
                if (c > best_ncc) {
                    best_ncc = c;
                    best_ix = sx;
                    best_iy = sy;
                }
            }
        }
    }

    // Sub-pixel 2D parabolic refinement on plane-leveled NCC
    const double c0 = eval_overlap_ncc(best_ix, best_iy);
    const double cxm = eval_overlap_ncc(best_ix - 1, best_iy);
    const double cxp = eval_overlap_ncc(best_ix + 1, best_iy);
    const double cym = eval_overlap_ncc(best_ix, best_iy - 1);
    const double cyp = eval_overlap_ncc(best_ix, best_iy + 1);
    double sub_x = 0.0, sub_y = 0.0;
    const double den_x = cxm - 2.0 * c0 + cxp;
    if (den_x < -1e-9) sub_x = (std::clamp)(0.5 * (cxm - cxp) / den_x, -0.5, 0.5);
    const double den_y = cym - 2.0 * c0 + cyp;
    if (den_y < -1e-9) sub_y = (std::clamp)(0.5 * (cym - cyp) / den_y, -0.5, 0.5);

    out_ddx = static_cast<double>(best_ix) + sub_x;
    out_ddy = static_cast<double>(best_iy) + sub_y;
    out_ncc = eval_overlap_ncc(out_ddx, out_ddy);
    if (out_ncc < 0.0) out_ncc = (std::max)(0.0, c0);
}

struct TilePairObs {
    int u = 0;
    int v = 0;
    double dx_px = 0.0;
    double dy_px = 0.0;
    double weight = 1.0;
    double ncc = 0.0;
};

} // namespace detail

inline StitchResult RunStitching(const std::vector<StitchTileInput>& tiles, const StitchConfig& cfg) {
    StitchResult res;
    const int rows = (std::max)(1, cfg.rows);
    const int cols = (std::max)(1, cfg.cols);
    const int n_tiles = rows * cols;
    if (static_cast<int>(tiles.size()) < n_tiles || tiles.empty()) {
        res.summary = L"瓦片数量不足，无法拼接";
        return res;
    }
    for (int i = 0; i < n_tiles; ++i) {
        if (tiles[static_cast<size_t>(i)].grid.empty()) {
            res.summary = L"存在空瓦片数据";
            return res;
        }
    }

    // Map (row, col) -> index in tiles (accounting for optional serpentine order)
    auto tile_index_at = [&](int r, int c) -> int {
        const int eff_c = (cfg.serpentine && (r % 2 == 1)) ? (cols - 1 - c) : c;
        return r * cols + eff_c;
    };

    const int tile_w = tiles[0].grid.nx;
    const int tile_h = tiles[0].grid.ny;
    const double dx_um = tiles[0].grid.dx_um;
    const double dy_um = tiles[0].grid.dy_um;
    const double ov_frac = (std::clamp)(cfg.est_overlap_pct, 5.0, 75.0) / 100.0;
    const double nom_step_x = static_cast<double>(tile_w) * (1.0 - ov_frac);
    const double nom_step_y = static_cast<double>(tile_h) * (1.0 - ov_frac);

    // Pairwise FFT alignment
    std::vector<detail::TilePairObs> obs;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const int u = tile_index_at(r, c);
            const auto& gA = tiles[static_cast<size_t>(u)].grid;
            if (c + 1 < cols) {
                const int v = tile_index_at(r, c + 1);
                const auto& gB = tiles[static_cast<size_t>(v)].grid;
                double ddx = 0.0, ddy = 0.0, ncc = 1.0;
                if (cfg.enable_fft_align) {
                    const int ax0 = (std::clamp)(static_cast<int>(std::llround(nom_step_x)), 0, gA.nx - 8);
                    const int pw = (std::min)(gA.nx - ax0, gB.nx);
                    const int ph = (std::min)(gA.ny, gB.ny);
                    detail::phase_correlate_strips(gA, ax0, 0, gB, 0, 0, pw, ph, ddx, ddy, ncc);
                }
                obs.push_back({u, v, nom_step_x + ddx, ddy, (std::max)(0.1, ncc), ncc});
            }
            if (r + 1 < rows) {
                const int v = tile_index_at(r + 1, c);
                const auto& gB = tiles[static_cast<size_t>(v)].grid;
                double ddx = 0.0, ddy = 0.0, ncc = 1.0;
                if (cfg.enable_fft_align) {
                    const int ay0 = (std::clamp)(static_cast<int>(std::llround(nom_step_y)), 0, gA.ny - 8);
                    const int pw = (std::min)(gA.nx, gB.nx);
                    const int ph = (std::min)(gA.ny - ay0, gB.ny);
                    detail::phase_correlate_strips(gA, 0, ay0, gB, 0, 0, pw, ph, ddx, ddy, ncc);
                }
                obs.push_back({u, v, ddx, nom_step_y + ddy, (std::max)(0.1, ncc), ncc});
            }
        }
    }

    // Global least-squares closure adjustment for tile (x_k, y_k) with tile 0 anchored
    std::vector<double> pos_x(static_cast<size_t>(n_tiles), 0.0);
    std::vector<double> pos_y(static_cast<size_t>(n_tiles), 0.0);
    if (n_tiles > 1 && !obs.empty()) {
        const int m = n_tiles - 1;
        std::vector<double> Ax(static_cast<size_t>(m) * m, 0.0), bx(static_cast<size_t>(m), 0.0);
        std::vector<double> Ay(static_cast<size_t>(m) * m, 0.0), by(static_cast<size_t>(m), 0.0);
        for (const auto& o : obs) {
            const double w = o.weight;
            if (o.u > 0) {
                const int iu = o.u - 1;
                Ax[static_cast<size_t>(iu) * m + iu] += w;
                Ay[static_cast<size_t>(iu) * m + iu] += w;
                bx[static_cast<size_t>(iu)] -= w * o.dx_px;
                by[static_cast<size_t>(iu)] -= w * o.dy_px;
            }
            if (o.v > 0) {
                const int iv = o.v - 1;
                Ax[static_cast<size_t>(iv) * m + iv] += w;
                Ay[static_cast<size_t>(iv) * m + iv] += w;
                bx[static_cast<size_t>(iv)] += w * o.dx_px;
                by[static_cast<size_t>(iv)] += w * o.dy_px;
            }
            if (o.u > 0 && o.v > 0) {
                const int iu = o.u - 1;
                const int iv = o.v - 1;
                Ax[static_cast<size_t>(iu) * m + iv] -= w;
                Ax[static_cast<size_t>(iv) * m + iu] -= w;
                Ay[static_cast<size_t>(iu) * m + iv] -= w;
                Ay[static_cast<size_t>(iv) * m + iu] -= w;
            }
        }
        std::vector<double> sol_x, sol_y;
        if (detail::solve_linear_sys(Ax, bx, m, sol_x) && detail::solve_linear_sys(Ay, by, m, sol_y)) {
            for (int i = 1; i < n_tiles; ++i) {
                pos_x[static_cast<size_t>(i)] = sol_x[static_cast<size_t>(i - 1)];
                pos_y[static_cast<size_t>(i)] = sol_y[static_cast<size_t>(i - 1)];
            }
        }
    }

    double max_err = 0.0;
    for (const auto& o : obs) {
        const double ex = (pos_x[static_cast<size_t>(o.v)] - pos_x[static_cast<size_t>(o.u)]) - o.dx_px;
        const double ey = (pos_y[static_cast<size_t>(o.v)] - pos_y[static_cast<size_t>(o.u)]) - o.dy_px;
        max_err = (std::max)(max_err, std::hypot(ex, ey));
    }
    res.max_reg_err_px = max_err;

    // Global Z offset + planar tilt adjustment over overlaps
    std::vector<double> off_z(static_cast<size_t>(n_tiles), 0.0);
    std::vector<double> sl_x(static_cast<size_t>(n_tiles), 0.0);
    std::vector<double> sl_y(static_cast<size_t>(n_tiles), 0.0);
    if (cfg.enable_z_adjust && n_tiles > 1) {
        const int dim = 3 * n_tiles;
        std::vector<double> H(static_cast<size_t>(dim) * dim, 0.0);
        std::vector<double> rhs(static_cast<size_t>(dim), 0.0);
        // Gauge anchor on tile 0 (dz_0 = 0) + light slope regularization
        H[0] += 100.0;
        for (int k = 0; k < n_tiles; ++k) {
            H[static_cast<size_t>(3 * k + 1) * dim + (3 * k + 1)] += 1e-2;
            H[static_cast<size_t>(3 * k + 2) * dim + (3 * k + 2)] += 1e-2;
            if (k > 0) H[static_cast<size_t>(3 * k) * dim + (3 * k)] += 1e-6;
        }
        for (const auto& o : obs) {
            const auto& gA = tiles[static_cast<size_t>(o.u)].grid;
            const auto& gB = tiles[static_cast<size_t>(o.v)].grid;
            const double xA0 = pos_x[static_cast<size_t>(o.u)], yA0 = pos_y[static_cast<size_t>(o.u)];
            const double xB0 = pos_x[static_cast<size_t>(o.v)], yB0 = pos_y[static_cast<size_t>(o.v)];
            const int ox0 = static_cast<int>(std::ceil((std::max)(xA0, xB0)));
            const int oy0 = static_cast<int>(std::ceil((std::max)(yA0, yB0)));
            const int ox1 = static_cast<int>(std::floor((std::min)(xA0 + gA.nx - 1, xB0 + gB.nx - 1)));
            const int oy1 = static_cast<int>(std::floor((std::min)(yA0 + gA.ny - 1, yB0 + gB.ny - 1)));
            const int stride_x = (std::max)(1, (ox1 - ox0 + 1) / 32);
            const int stride_y = (std::max)(1, (oy1 - oy0 + 1) / 32);
            const double half_wa = (std::max)(1.0, 0.5 * (gA.nx - 1));
            const double half_ha = (std::max)(1.0, 0.5 * (gA.ny - 1));
            const double half_wb = (std::max)(1.0, 0.5 * (gB.nx - 1));
            const double half_hb = (std::max)(1.0, 0.5 * (gB.ny - 1));

            for (int gy = oy0; gy <= oy1; gy += stride_y) {
                const double ay = gy - yA0, by = gy - yB0;
                const double uy = ay / half_ha - 1.0;
                const double vy = by / half_hb - 1.0;
                for (int gx = ox0; gx <= ox1; gx += stride_x) {
                    const double ax = gx - xA0, bx = gx - xB0;
                    const double za = mt::sample_bilinear(gA.z_um, gA.nx, gA.ny, ax, ay);
                    const double zb = mt::sample_bilinear(gB.z_um, gB.nx, gB.ny, bx, by);
                    if (!std::isfinite(za) || !std::isfinite(zb)) continue;
                    const double ux = ax / half_wa - 1.0;
                    const double vx = bx / half_wb - 1.0;
                    const int idx6[6] = {3 * o.u, 3 * o.u + 1, 3 * o.u + 2, 3 * o.v, 3 * o.v + 1, 3 * o.v + 2};
                    const double coef[6] = {1.0, ux, uy, -1.0, -vx, -vy};
                    const double diff = zb - za;
                    for (int a = 0; a < 6; ++a) {
                        for (int b = 0; b < 6; ++b) {
                            H[static_cast<size_t>(idx6[a]) * dim + idx6[b]] += coef[a] * coef[b];
                        }
                        rhs[static_cast<size_t>(idx6[a])] += coef[a] * diff;
                    }
                }
            }
        }
        std::vector<double> sol_z;
        if (detail::solve_linear_sys(H, rhs, dim, sol_z)) {
            for (int k = 0; k < n_tiles; ++k) {
                off_z[static_cast<size_t>(k)] = sol_z[static_cast<size_t>(3 * k)];
                sl_x[static_cast<size_t>(k)] = sol_z[static_cast<size_t>(3 * k + 1)];
                sl_y[static_cast<size_t>(k)] = sol_z[static_cast<size_t>(3 * k + 2)];
            }
        }
    }

    // Shift origin to (0, 0)
    double min_x = 1e30, min_y = 1e30, max_x = -1e30, max_y = -1e30;
    for (int k = 0; k < n_tiles; ++k) {
        min_x = (std::min)(min_x, pos_x[static_cast<size_t>(k)]);
        min_y = (std::min)(min_y, pos_y[static_cast<size_t>(k)]);
        max_x = (std::max)(max_x, pos_x[static_cast<size_t>(k)] + tiles[static_cast<size_t>(k)].grid.nx);
        max_y = (std::max)(max_y, pos_y[static_cast<size_t>(k)] + tiles[static_cast<size_t>(k)].grid.ny);
    }
    for (int k = 0; k < n_tiles; ++k) {
        pos_x[static_cast<size_t>(k)] -= min_x;
        pos_y[static_cast<size_t>(k)] -= min_y;
    }

    const int out_nx = (std::clamp)(static_cast<int>(std::ceil(max_x - min_x)), 8, 4096);
    const int out_ny = (std::clamp)(static_cast<int>(std::ceil(max_y - min_y)), 8, 4096);
    const size_t total = static_cast<size_t>(out_nx) * out_ny;
    std::vector<double> acc_z(total, 0.0);
    std::vector<double> acc_w(total, 0.0);
    std::vector<double> min_tile_z(total, std::numeric_limits<double>::infinity());
    std::vector<double> max_tile_z(total, -std::numeric_limits<double>::infinity());
    std::vector<int> cover_cnt(total, 0);

    const double feather_px = (std::max)(4.0, 0.5 * ov_frac * (std::min)(tile_w, tile_h));

    for (int k = 0; k < n_tiles; ++k) {
        const auto& g = tiles[static_cast<size_t>(k)].grid;
        const double x0 = pos_x[static_cast<size_t>(k)];
        const double y0 = pos_y[static_cast<size_t>(k)];
        const int gx0 = (std::max)(0, static_cast<int>(std::floor(x0)));
        const int gy0 = (std::max)(0, static_cast<int>(std::floor(y0)));
        const int gx1 = (std::min)(out_nx - 1, static_cast<int>(std::ceil(x0 + g.nx - 1)));
        const int gy1 = (std::min)(out_ny - 1, static_cast<int>(std::ceil(y0 + g.ny - 1)));
        const double half_w = (std::max)(1.0, 0.5 * (g.nx - 1));
        const double half_h = (std::max)(1.0, 0.5 * (g.ny - 1));

        for (int gy = gy0; gy <= gy1; ++gy) {
            const double ly = static_cast<double>(gy) - y0;
            if (ly < 0.0 || ly > static_cast<double>(g.ny - 1)) continue;
            const double edge_y = (std::min)(ly, static_cast<double>(g.ny - 1) - ly);
            const double wy = cfg.enable_feather
                ? (0.5 * (1.0 - std::cos(mt::kPi * (std::clamp)((edge_y + 0.5) / feather_px, 0.02, 1.0))))
                : 1.0;
            const double uy = ly / half_h - 1.0;
            for (int gx = gx0; gx <= gx1; ++gx) {
                const double lx = static_cast<double>(gx) - x0;
                if (lx < 0.0 || lx > static_cast<double>(g.nx - 1)) continue;
                const double z = mt::sample_bilinear(g.z_um, g.nx, g.ny, lx, ly);
                if (!std::isfinite(z)) continue;
                const double edge_x = (std::min)(lx, static_cast<double>(g.nx - 1) - lx);
                const double wx = cfg.enable_feather
                    ? (0.5 * (1.0 - std::cos(mt::kPi * (std::clamp)((edge_x + 0.5) / feather_px, 0.02, 1.0))))
                    : 1.0;
                const double w = (std::max)(1e-4, wx * wy);
                const double ux = lx / half_w - 1.0;
                const double z_corr = z + off_z[static_cast<size_t>(k)]
                                    + sl_x[static_cast<size_t>(k)] * ux
                                    + sl_y[static_cast<size_t>(k)] * uy;
                const size_t idx = static_cast<size_t>(gy) * out_nx + gx;
                acc_z[idx] += w * z_corr;
                acc_w[idx] += w;
                if (z_corr < min_tile_z[idx]) min_tile_z[idx] = z_corr;
                if (z_corr > max_tile_z[idx]) max_tile_z[idx] = z_corr;
                ++cover_cnt[idx];
            }
        }
    }

    res.stitched.name = L"Stitched_Surface";
    res.stitched.format_magic = L"DIGITAL SURF";
    res.stitched.type_label = L"Surface (3D)";
    res.stitched.studiable_type = 2;
    res.stitched.nx = out_nx;
    res.stitched.ny = out_ny;
    res.stitched.dx_um = dx_um;
    res.stitched.dy_um = dy_um;
    res.stitched.z_um.resize(total);
    res.stitched.binary_header_verified = true;

    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    double seam_sq = 0.0;
    size_t seam_n = 0;
    for (size_t i = 0; i < total; ++i) {
        if (acc_w[i] > 0.0) {
            const double v = acc_z[i] / acc_w[i];
            res.stitched.z_um[i] = v;
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
            if (cover_cnt[i] >= 2) {
                const double d = max_tile_z[i] - min_tile_z[i];
                seam_sq += d * d;
                ++seam_n;
            }
        } else {
            res.stitched.z_um[i] = std::numeric_limits<double>::quiet_NaN();
            ++res.stitched.nmp_initial;
        }
    }
    if (std::isfinite(zmin)) {
        res.stitched.raw_z_min_um = zmin;
        res.stitched.raw_z_max_um = zmax;
        res.stitched.raw_z_span_um = zmax - zmin;
        res.stitched.has_raw_z_bounds = true;
    }
    res.seam_rms_um = (seam_n > 0) ? std::sqrt(seam_sq / static_cast<double>(seam_n)) : 0.0;

    res.placed.resize(static_cast<size_t>(n_tiles));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const int k = tile_index_at(r, c);
            double ncc_sum = 0.0;
            int ncc_cnt = 0;
            for (const auto& o : obs) {
                if (o.u == k || o.v == k) { ncc_sum += o.ncc; ++ncc_cnt; }
            }
            res.placed[static_cast<size_t>(k)] = {
                r, c,
                pos_x[static_cast<size_t>(k)], pos_y[static_cast<size_t>(k)],
                off_z[static_cast<size_t>(k)], sl_x[static_cast<size_t>(k)], sl_y[static_cast<size_t>(k)],
                (ncc_cnt > 0) ? (ncc_sum / ncc_cnt) : 1.0
            };
        }
    }

    res.ok = true;
    wchar_t sbuf[256]{};
    std::swprintf(sbuf, 256, L"拼接完成 %dx%d px | 闭合误差 %.3f px | 接缝 RMS %.4f µm",
                  out_nx, out_ny, res.max_reg_err_px, res.seam_rms_um);
    res.summary = sbuf;
    return res;
}

inline bool LoadTilesFromFolder(const std::wstring& dir, std::vector<StitchTileInput>& outTiles) {
    outTiles.clear();
    if (dir.empty()) return false;
    std::wstring base = dir;
    if (base.back() != L'\\' && base.back() != L'/') base.push_back(L'\\');
    std::wstring pat = base + L"*.sur";
    WIN32_FIND_DATAW fd{};
    HANDLE hf = FindFirstFileW(pat.c_str(), &fd);
    if (hf == INVALID_HANDLE_VALUE) return false;
    std::vector<std::wstring> names;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        names.emplace_back(fd.cFileName);
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
    std::sort(names.begin(), names.end());

    mt::CppRefDll dummy;
    for (const auto& fn : names) {
        mt::StudiableGrid g;
        if (mt::load_file_native(base + fn, dummy, g)) {
            outTiles.push_back({fn, std::move(g)});
        }
    }
    return !outTiles.empty();
}

inline bool GenerateStandardStitchingDemoTiles(const std::wstring& dirPath) {
    if (dirPath.empty()) return false;
    CreateDirectoryW(dirPath.c_str(), nullptr);
    std::wstring base = dirPath;
    if (base.back() != L'\\' && base.back() != L'/') base.push_back(L'\\');

    // Realistic grooved + stepped + micro-textured master surface (256x256, dx=dy=2.0 um)
    const int master_w = 256, master_h = 256;
    const double dx = 2.0, dy = 2.0;
    auto eval_master = [&](double x_px, double y_px) -> double {
        const double x_um = x_px * dx;
        const double y_um = y_px * dy;
        const double step = -7.0 * (std::tanh((x_um - 170.0) / 3.5) - std::tanh((x_um - 330.0) / 3.5));
        const double wave = 2.2 * std::sin(2.0 * mt::kPi * x_um / 64.0) * std::cos(2.0 * mt::kPi * y_um / 72.0)
                          + 0.9 * std::sin(2.0 * mt::kPi * (0.7 * x_um + 0.7 * y_um) / 26.0)
                          + 0.45 * std::cos(2.0 * mt::kPi * (0.6 * x_um - 0.8 * y_um) / 14.5);
        const double pillar = 3.6 * std::exp(-((x_um - 380.0) * (x_um - 380.0) + (y_um - 140.0) * (y_um - 140.0)) / (2.0 * 320.0))
                            + 4.2 * std::exp(-((x_um - 120.0) * (x_um - 120.0) + (y_um - 360.0) * (y_um - 360.0)) / (2.0 * 380.0));
        return step + wave + pillar;
    };

    const int tw = 128, th = 128;
    // Nominal step with 25% overlap = 96.0 px. Plant non-integer shifts & Z offset/tilt!
    struct TileSpec {
        const wchar_t* fname;
        double x0_px, y0_px;
        double z_off, sx, sy;
    };
    const TileSpec specs[4] = {
        {L"tile_00.sur",  12.0,          12.0,           0.0,  0.0,    0.0},
        {L"tile_01.sur",  12.0 + 100.35, 12.0 - 2.65,   +3.2, +0.015, -0.008},
        {L"tile_10.sur",  12.0 - 1.85,  12.0 + 99.40,  -2.1, -0.010, +0.015},
        {L"tile_11.sur",  12.0 + 98.50, 12.0 + 96.75,  +1.4, +0.012, +0.010},
    };

    for (const auto& sp : specs) {
        mt::StudiableGrid g;
        g.name = sp.fname;
        g.nx = tw;
        g.ny = th;
        g.dx_um = dx;
        g.dy_um = dy;
        g.studiable_type = 2;
        g.type_label = L"Surface (3D)";
        g.z_um.resize(static_cast<size_t>(tw) * th);
        const double hw = 0.5 * (tw - 1), hh = 0.5 * (th - 1);
        for (int y = 0; y < th; ++y) {
            const double uy = y / hh - 1.0;
            for (int x = 0; x < tw; ++x) {
                const double ux = x / hw - 1.0;
                const double mx = (std::clamp)(sp.x0_px + x, 0.0, static_cast<double>(master_w - 1));
                const double my = (std::clamp)(sp.y0_px + y, 0.0, static_cast<double>(master_h - 1));
                g.z_um[static_cast<size_t>(y) * tw + x] =
                    eval_master(mx, my) + sp.z_off + sp.sx * ux + sp.sy * uy;
            }
        }
        if (!mt::save_sur_native(base + sp.fname, g)) return false;
    }
    return true;
}

inline bool VerifyStitchingSelfTest(const std::wstring& demoDir, StitchResult* outRes = nullptr) {
    std::vector<StitchTileInput> tiles;
    if (!LoadTilesFromFolder(demoDir, tiles) || tiles.size() < 4) return false;
    StitchConfig cfg;
    cfg.rows = 2;
    cfg.cols = 2;
    cfg.est_overlap_pct = 25.0;
    cfg.enable_fft_align = true;
    cfg.enable_z_adjust = true;
    cfg.enable_feather = true;

    StitchResult sr = RunStitching(tiles, cfg);
    if (outRes) *outRes = sr;
    if (!sr.ok || sr.placed.size() != 4) return false;

    // Ground truth relative to tile_00: (0,0), (100.35, -2.65), (-1.85, 99.40), (98.50, 96.75)
    const double exp_x[4] = {0.0, 100.35, -1.85, 98.50};
    const double exp_y[4] = {0.0, -2.65, 99.40, 96.75};
    double max_pos_err = 0.0;
    for (int i = 0; i < 4; ++i) {
        const double dx_e = (sr.placed[static_cast<size_t>(i)].offset_x_px - sr.placed[0].offset_x_px) - exp_x[i];
        const double dy_e = (sr.placed[static_cast<size_t>(i)].offset_y_px - sr.placed[0].offset_y_px) - exp_y[i];
        max_pos_err = (std::max)(max_pos_err, std::hypot(dx_e, dy_e));
    }
    return sr.max_reg_err_px < 0.5 && max_pos_err < 0.5 && sr.seam_rms_um < 0.25;
}

} // namespace m11::stitch
