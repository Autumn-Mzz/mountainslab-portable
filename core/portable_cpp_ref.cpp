#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _USE_MATH_DEFINES
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <complex>
#include <vector>

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kAlphaIso16610 = 0.46971863934982566; // sqrt(ln(2) / pi)

inline double unit_to_um_factor(const char* raw_unit) {
    if (!raw_unit) return 1.0;
    std::string u(raw_unit);
    while (!u.empty() && (u.back() == ' ' || u.back() == '\0')) u.pop_back();
    if (u == "m") return 1e6;
    if (u == "cm") return 1e4;
    if (u == "mm") return 1e3;
    if (u == "um" || u == "\xb5m" || u == "\xc2\xb5m" || u == "\xce\xbcm") return 1.0;
    if (u == "nm") return 1e-3;
    if (u == "pm") return 1e-6;
    if (u == "A" || u == "\xc5") return 1e-4;
    if (u == "in" || u == "inch") return 25400.0;
    return 1.0;
}

// Gaussian elimination with partial pivoting for n x n linear system A * x = b
bool solve_linear_system(std::vector<double>& A, std::vector<double>& b, int n, std::vector<double>& x) {
    x.assign(n, 0.0);
    for (int col = 0; col < n; ++col) {
        int piv = col;
        double max_val = std::abs(A[col * n + col]);
        for (int r = col + 1; r < n; ++r) {
            double v = std::abs(A[r * n + col]);
            if (v > max_val) {
                max_val = v;
                piv = r;
            }
        }
        if (max_val < 1e-18) return false;
        if (piv != col) {
            for (int c = col; c < n; ++c) std::swap(A[col * n + c], A[piv * n + c]);
            std::swap(b[col], b[piv]);
        }
        double diag = A[col * n + col];
        for (int r = col + 1; r < n; ++r) {
            double factor = A[r * n + col] / diag;
            if (factor == 0.0) continue;
            for (int c = col; c < n; ++c) {
                A[r * n + c] -= factor * A[col * n + c];
            }
            b[r] -= factor * b[col];
        }
    }
    for (int r = n - 1; r >= 0; --r) {
        double sum = b[r];
        for (int c = r + 1; c < n; ++c) sum -= A[r * n + c] * x[c];
        x[r] = sum / A[r * n + r];
    }
    return true;
}

inline int reflect_index(int i, int n) {
    if (n <= 1) return 0;
    while (i < 0 || i >= n) {
        if (i < 0) i = -i;
        if (i >= n) i = 2 * n - 2 - i;
    }
    return i;
}

void gaussian_blur_1d_rows(const double* src, double* dst, int nx, int ny, double sigma_px) {
    if (nx <= 0 || ny <= 0 || !src || !dst) return;
    if (!std::isfinite(sigma_px) || sigma_px <= 1e-6 || nx <= 1) {
        std::copy(src, src + static_cast<size_t>(nx) * ny, dst);
        return;
    }
    int radius = std::min(std::max(1, static_cast<int>(std::ceil(3.5 * sigma_px))), std::max(1, nx * 2));
    std::vector<double> kernel(2 * radius + 1);
    double ksum = 0.0;
    double inv2s2 = 1.0 / (2.0 * sigma_px * sigma_px);
    for (int k = -radius; k <= radius; ++k) {
        double w = std::exp(-(k * k) * inv2s2);
        kernel[k + radius] = w;
        ksum += w;
    }
    if (ksum <= 0.0) ksum = 1.0;
    for (double& w : kernel) w /= ksum;

    for (int y = 0; y < ny; ++y) {
        const double* row_in = src + y * nx;
        double* row_out = dst + y * nx;
        for (int x = 0; x < nx; ++x) {
            double acc = 0.0;
            double wacc = 0.0;
            for (int k = -radius; k <= radius; ++k) {
                int idx = reflect_index(x + k, nx);
                double val = row_in[idx];
                if (std::isfinite(val)) {
                    double w = kernel[k + radius];
                    acc += w * val;
                    wacc += w;
                }
            }
            row_out[x] = (wacc > 0.0) ? (acc / wacc) : std::numeric_limits<double>::quiet_NaN();
        }
    }
}

void gaussian_blur_1d_cols(const double* src, double* dst, int nx, int ny, double sigma_px) {
    if (nx <= 0 || ny <= 0 || !src || !dst) return;
    if (!std::isfinite(sigma_px) || sigma_px <= 1e-6 || ny <= 1) {
        std::copy(src, src + static_cast<size_t>(nx) * ny, dst);
        return;
    }
    int radius = std::min(std::max(1, static_cast<int>(std::ceil(3.5 * sigma_px))), std::max(1, ny * 2));
    std::vector<double> kernel(2 * radius + 1);
    double ksum = 0.0;
    double inv2s2 = 1.0 / (2.0 * sigma_px * sigma_px);
    for (int k = -radius; k <= radius; ++k) {
        double w = std::exp(-(k * k) * inv2s2);
        kernel[k + radius] = w;
        ksum += w;
    }
    if (ksum <= 0.0) ksum = 1.0;
    for (double& w : kernel) w /= ksum;

    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            double acc = 0.0;
            double wacc = 0.0;
            for (int k = -radius; k <= radius; ++k) {
                int idy = reflect_index(y + k, ny);
                double val = src[idy * nx + x];
                if (std::isfinite(val)) {
                    double w = kernel[k + radius];
                    acc += w * val;
                    wacc += w;
                }
            }
            dst[y * nx + x] = (wacc > 0.0) ? (acc / wacc) : std::numeric_limits<double>::quiet_NaN();
        }
    }
}

// Exact CAbbottCurve quantile lookup (0x181f6a370) on descending sorted array
double abbott_height_at_mr(const std::vector<double>& sorted_desc, double mr) {
    size_t n = sorted_desc.size();
    if (n == 0) return 0.0;
    if (n == 1 || mr <= 0.0) return sorted_desc[0];
    if (mr >= 1.0) return sorted_desc[n - 1];
    double u = static_cast<double>(n - 1) * mr;
    size_t k = static_cast<size_t>(std::floor(u));
    if (k >= n - 1) return sorted_desc[n - 1];
    // Plateau check from 0x181f6a370
    if (sorted_desc[k + 1] == sorted_desc[k]) return sorted_desc[k];
    return sorted_desc[k] - (sorted_desc[k] - sorted_desc[k + 1]) * (u - static_cast<double>(k));
}

// Exact CAbbottCurve inverse lookup (0x181f6a570): find material ratio in [0, 1] at height h
double abbott_mr_at_height(const std::vector<double>& sorted_desc, double h) {
    size_t n = sorted_desc.size();
    if (n <= 1) return 0.0;
    if (h >= sorted_desc[0]) return 0.0;
    if (h <= sorted_desc[n - 1]) return 1.0;
    // First index where sorted_desc[idx] <= h
    auto it = std::lower_bound(sorted_desc.begin(), sorted_desc.end(), h, std::greater<double>());
    size_t k = static_cast<size_t>(it - sorted_desc.begin());
    if (k == 0) return 0.0;
    if (k >= n) return 1.0;
    double hi = sorted_desc[k - 1];
    double lo = sorted_desc[k];
    double frac = (hi > lo) ? ((hi - h) / (hi - lo)) : 0.0;
    return std::clamp((static_cast<double>(k - 1) + frac) / static_cast<double>(n - 1), 0.0, 1.0);
}

// Exact Calc40pAsymptote (0x1845d9ff0, 0x181f69550, 0x181f690a0) on all-N sorted descending heights
void compute_rk_family(const std::vector<double>& sorted_desc,
                       double& out_k, double& out_pk, double& out_vk,
                       double& out_mr1, double& out_mr2,
                       double* out_h_top = nullptr, double* out_h_bot = nullptr) {
    size_t n = sorted_desc.size();
    if (n < 10) {
        out_k = out_pk = out_vk = out_mr1 = out_mr2 = 0.0;
        if (out_h_top) *out_h_top = 0.0;
        if (out_h_bot) *out_h_bot = 0.0;
        return;
    }
    // w = floor(4 * (n - 1) / 10)  (exact integer division from 0x1845da074)
    size_t w = (4 * (n - 1)) / 10;
    if (w < 1 || w >= n) {
        out_k = out_pk = out_vk = out_mr1 = out_mr2 = 0.0;
        if (out_h_top) *out_h_top = 0.0;
        if (out_h_bot) *out_h_bot = 0.0;
        return;
    }

    // Sliding window step 1 to minimize secant drop z_desc[i0] - z_desc[i0 + w]
    size_t best_i0 = 0;
    double min_drop = std::numeric_limits<double>::infinity();
    size_t max_i0 = (n - 1 > w) ? (n - 1 - w) : 0;
    for (size_t i0 = 0; i0 < max_i0; ++i0) {
        double drop = sorted_desc[i0] - sorted_desc[i0 + w];
        if (drop < min_drop) {
            min_drop = drop;
            best_i0 = i0;
        }
    }

    // OLS linear regression on the winning 40% window [best_i0 .. best_i0 + w]
    double m = static_cast<double>(w + 1);
    double inv_nm1 = 1.0 / static_cast<double>(n - 1);
    double sum_x = 0.0, sum_y = 0.0;
    for (size_t i = best_i0; i <= best_i0 + w; ++i) {
        sum_x += static_cast<double>(i) * inv_nm1;
        sum_y += sorted_desc[i];
    }
    double x_mean = sum_x / m;
    double y_mean = sum_y / m;
    double sxx = 0.0, sxy = 0.0;
    for (size_t i = best_i0; i <= best_i0 + w; ++i) {
        double dx_i = static_cast<double>(i) * inv_nm1 - x_mean;
        double dy_i = sorted_desc[i] - y_mean;
        sxx += dx_i * dx_i;
        sxy += dx_i * dy_i;
    }
    double b = (sxx > 1e-18) ? (sxy / sxx) : 0.0; // <= 0
    double a = y_mean - b * x_mean;

    double h_top = a;        // equivalent line at mr = 0
    double h_bot = a + b;    // equivalent line at mr = 1
    out_k = std::max(0.0, h_top - h_bot);
    if (out_h_top) *out_h_top = h_top;
    if (out_h_bot) *out_h_bot = h_bot;

    double h_clip_top = std::min(sorted_desc.front(), h_top);
    double h_clip_bot = std::max(sorted_desc.back(), h_bot);
    double sr1 = abbott_mr_at_height(sorted_desc, h_clip_top);
    double sr2 = abbott_mr_at_height(sorted_desc, h_clip_bot);
    if (sr2 < sr1) std::swap(sr1, sr2);
    out_mr1 = 100.0 * sr1;
    out_mr2 = 100.0 * sr2;

    // Exact peak area (0x181f69550): k1 = floor((n - 1) * sr1 + 0.5)
    size_t k1 = static_cast<size_t>(std::floor(static_cast<double>(n - 1) * sr1 + 0.5));
    k1 = std::min(k1, n - 1);
    double sa1 = 0.0;
    for (size_t i = 0; i <= k1; ++i) {
        if (sorted_desc[i] > h_clip_top) sa1 += (sorted_desc[i] - h_clip_top);
    }
    sa1 /= static_cast<double>(n);
    out_pk = (sr1 > 1e-12) ? (2.0 * sa1 / sr1) : 0.0;

    // Exact valley area (0x181f690a0): k2 = floor((n - 1) * sr2 + 0.5)
    size_t k2 = static_cast<size_t>(std::floor(static_cast<double>(n - 1) * sr2 + 0.5));
    k2 = std::min(k2, n - 1);
    double sa2 = 0.0;
    for (size_t i = k2; i < n; ++i) {
        if (h_clip_bot > sorted_desc[i]) sa2 += (h_clip_bot - sorted_desc[i]);
    }
    sa2 /= static_cast<double>(n);
    out_vk = ((1.0 - sr2) > 1e-12) ? (2.0 * sa2 / (1.0 - sr2)) : 0.0;
}

void compute_profile_params(const std::vector<double>& prof_in, double dx, double* out15) {
    // out15: [Ra, Rq, Rz, Rp, Rv, Rt, Rsk, Rku, Rdq, RSm, Rk, Rpk, Rvk, Mr1, Mr2]
    std::vector<double> valid;
    valid.reserve(prof_in.size());
    for (double v : prof_in) {
        if (std::isfinite(v)) valid.push_back(v);
    }
    if (valid.empty()) {
        std::fill(out15, out15 + 15, 0.0);
        return;
    }
    double mean = 0.0;
    for (double v : valid) mean += v;
    mean /= static_cast<double>(valid.size());

    double sum_abs = 0.0, sum_sq = 0.0, sum_3 = 0.0, sum_4 = 0.0;
    double max_v = -std::numeric_limits<double>::infinity();
    double min_v = std::numeric_limits<double>::infinity();
    std::vector<double> centered(valid.size());
    for (size_t i = 0; i < valid.size(); ++i) {
        double z = valid[i] - mean;
        centered[i] = z;
        sum_abs += std::abs(z);
        double z2 = z * z;
        sum_sq += z2;
        sum_3 += z2 * z;
        sum_4 += z2 * z2;
        if (z > max_v) max_v = z;
        if (z < min_v) min_v = z;
    }
    double n = static_cast<double>(valid.size());
    double ra = sum_abs / n;
    double rq = std::sqrt(sum_sq / n);
    double rp = max_v;
    double rv = -min_v;
    double rt = rp + rv;
    double rsk = (rq > 1e-15) ? ((sum_3 / n) / (rq * rq * rq)) : 0.0;
    double rku = (rq > 1e-15) ? ((sum_4 / n) / (rq * rq * rq * rq)) : 0.0;

    // 5-sampling-length Rz (ISO 4287)
    int n_segs = 5;
    size_t seg_len = centered.size() / n_segs;
    double rz = rt;
    if (seg_len >= 2) {
        double sum_rz = 0.0;
        for (int s = 0; s < n_segs; ++s) {
            size_t a = s * seg_len;
            size_t b = (s == n_segs - 1) ? centered.size() : (s + 1) * seg_len;
            double smax = -std::numeric_limits<double>::infinity();
            double smin = std::numeric_limits<double>::infinity();
            for (size_t k = a; k < b; ++k) {
                if (centered[k] > smax) smax = centered[k];
                if (centered[k] < smin) smin = centered[k];
            }
            sum_rz += (smax - smin);
        }
        rz = sum_rz / n_segs;
    }

    // Rdq (RMS slope) using central/forward differences
    double sum_dq2 = 0.0;
    size_t dq_cnt = 0;
    for (size_t i = 0; i + 1 < prof_in.size(); ++i) {
        if (std::isfinite(prof_in[i]) && std::isfinite(prof_in[i + 1])) {
            double dzdx = (prof_in[i + 1] - prof_in[i]) / std::max(dx, 1e-12);
            sum_dq2 += dzdx * dzdx;
            ++dq_cnt;
        }
    }
    double rdq = (dq_cnt > 0) ? std::sqrt(sum_dq2 / static_cast<double>(dq_cnt)) : 0.0;

    // RSm (mean width of profile elements with 10% Rz height & 1% length discrimination)
    std::vector<double> crossings;
    for (size_t i = 0; i + 1 < centered.size(); ++i) {
        if (centered[i] <= 0.0 && centered[i + 1] > 0.0) {
            double frac = -centered[i] / std::max(centered[i + 1] - centered[i], 1e-18);
            crossings.push_back((static_cast<double>(i) + frac) * dx);
        }
    }
    double rsm = 0.0;
    if (crossings.size() >= 2) {
        rsm = (crossings.back() - crossings.front()) / static_cast<double>(crossings.size() - 1);
    }

    std::vector<double> sorted_desc = centered;
    std::sort(sorted_desc.begin(), sorted_desc.end(), std::greater<double>());
    double rk = 0, rpk = 0, rvk = 0, mr1 = 0, mr2 = 0;
    compute_rk_family(sorted_desc, rk, rpk, rvk, mr1, mr2);

    out15[0] = ra;
    out15[1] = rq;
    out15[2] = rz;
    out15[3] = rp;
    out15[4] = rv;
    out15[5] = rt;
    out15[6] = rsk;
    out15[7] = rku;
    out15[8] = rdq;
    out15[9] = rsm;
    out15[10] = rk;
    out15[11] = rpk;
    out15[12] = rvk;
    out15[13] = mr1;
    out15[14] = mr2;
    for (int i = 0; i < 15; ++i) {
        if (!std::isfinite(out15[i])) out15[i] = 0.0;
    }
}

} // namespace

extern "C" {

__declspec(dllexport) int cpp_portable_version() {
    return 1110;
}

__declspec(dllexport) int cpp_op_level_lsq_plane(
    const double* z_in, double* z_out, int nx, int ny, double dx, double dy, double* out_coeffs3
) {
    if (nx <= 0 || ny <= 0 || !z_in || !z_out) return 0;
    const double dx_s = std::max(dx, 1e-12);
    const double dy_s = std::max(dy, 1e-12);
    // CLevellingOperator: fit z = a*x + b*y + c
    double Sxx = 0, Sxy = 0, Sx = 0, Syy = 0, Sy = 0, S1 = 0;
    double Sxz = 0, Syz = 0, Sz = 0;
    for (int y = 0; y < ny; ++y) {
        double py = y * dy_s;
        for (int x = 0; x < nx; ++x) {
            double z = z_in[y * nx + x];
            if (!std::isfinite(z)) continue;
            double px = x * dx_s;
            Sxx += px * px;
            Sxy += px * py;
            Sx += px;
            Syy += py * py;
            Sy += py;
            S1 += 1.0;
            Sxz += px * z;
            Syz += py * z;
            Sz += z;
        }
    }
    if (S1 < 2.0) {
        std::copy(z_in, z_in + static_cast<size_t>(nx) * ny, z_out);
        return 0;
    }

    std::vector<double> coeffs(3, 0.0);
    if (ny <= 1 || S1 < 3.0) {
        // 1D profile line leveling: fit z = a*x + c
        double det = Sxx * S1 - Sx * Sx;
        if (std::abs(det) > 1e-18) {
            coeffs[0] = (Sxz * S1 - Sz * Sx) / det;
            coeffs[2] = (Sxx * Sz - Sx * Sxz) / det;
        } else {
            coeffs[2] = Sz / S1;
        }
    } else {
        std::vector<double> A = {
            Sxx, Sxy, Sx,
            Sxy, Syy, Sy,
            Sx,  Sy,  S1
        };
        std::vector<double> b = {Sxz, Syz, Sz};
        if (!solve_linear_system(A, b, 3, coeffs)) {
            coeffs[0] = 0.0;
            coeffs[1] = 0.0;
            coeffs[2] = Sz / S1;
        }
    }
    if (!std::isfinite(coeffs[0]) || !std::isfinite(coeffs[1]) || !std::isfinite(coeffs[2])) {
        std::copy(z_in, z_in + static_cast<size_t>(nx) * ny, z_out);
        return 0;
    }

    if (out_coeffs3) {
        out_coeffs3[0] = coeffs[0];
        out_coeffs3[1] = coeffs[1];
        out_coeffs3[2] = coeffs[2];
    }
    for (int y = 0; y < ny; ++y) {
        double py = y * dy_s;
        for (int x = 0; x < nx; ++x) {
            double z = z_in[y * nx + x];
            if (!std::isfinite(z)) {
                z_out[y * nx + x] = z;
            } else {
                double px = x * dx_s;
                z_out[y * nx + x] = z - (coeffs[0] * px + coeffs[1] * py + coeffs[2]);
            }
        }
    }
    return 1;
}

__declspec(dllexport) int cpp_op_form_removal_poly2(
    const double* z_in, double* z_out, int nx, int ny, double dx, double dy
) {
    if (nx <= 0 || ny <= 0 || !z_in || !z_out) return 0;
    const double dx_s = std::max(dx, 1e-12);
    const double dy_s = std::max(dy, 1e-12);
    // CFormRemovalOperator: fit 2nd-order polynomial surface
    // Normalize coordinates to [-1, 1] for numerical stability
    double span_x = std::max((nx - 1) * dx_s, 1e-12);
    double span_y = std::max((ny - 1) * dy_s, 1e-12);
    int deg_dim = (ny <= 1) ? 3 : 6;
    std::vector<double> A(deg_dim * deg_dim, 0.0);
    std::vector<double> b(deg_dim, 0.0);
    double basis[6];
    int valid_cnt = 0;

    for (int y = 0; y < ny; ++y) {
        double yn = (ny <= 1) ? 0.0 : (2.0 * (y * dy_s) / span_y - 1.0);
        for (int x = 0; x < nx; ++x) {
            double z = z_in[y * nx + x];
            if (!std::isfinite(z)) continue;
            ++valid_cnt;
            double xn = (nx <= 1) ? 0.0 : (2.0 * (x * dx_s) / span_x - 1.0);
            if (ny <= 1) {
                basis[0] = 1.0;
                basis[1] = xn;
                basis[2] = xn * xn;
            } else {
                basis[0] = 1.0;
                basis[1] = xn;
                basis[2] = yn;
                basis[3] = xn * xn;
                basis[4] = xn * yn;
                basis[5] = yn * yn;
            }
            for (int r = 0; r < deg_dim; ++r) {
                b[r] += basis[r] * z;
                for (int c = 0; c < deg_dim; ++c) {
                    A[r * deg_dim + c] += basis[r] * basis[c];
                }
            }
        }
    }
    if (valid_cnt < deg_dim) {
        std::copy(z_in, z_in + static_cast<size_t>(nx) * ny, z_out);
        return 0;
    }
    std::vector<double> coeffs;
    if (!solve_linear_system(A, b, deg_dim, coeffs)) {
        std::copy(z_in, z_in + static_cast<size_t>(nx) * ny, z_out);
        return 0;
    }
    for (double cv : coeffs) {
        if (!std::isfinite(cv)) {
            std::copy(z_in, z_in + static_cast<size_t>(nx) * ny, z_out);
            return 0;
        }
    }
    for (int y = 0; y < ny; ++y) {
        double yn = (ny <= 1) ? 0.0 : (2.0 * (y * dy_s) / span_y - 1.0);
        for (int x = 0; x < nx; ++x) {
            double z = z_in[y * nx + x];
            if (!std::isfinite(z)) {
                z_out[y * nx + x] = z;
                continue;
            }
            double xn = (nx <= 1) ? 0.0 : (2.0 * (x * dx_s) / span_x - 1.0);
            double fit = (ny <= 1)
                ? (coeffs[0] + coeffs[1] * xn + coeffs[2] * xn * xn)
                : (coeffs[0] + coeffs[1] * xn + coeffs[2] * yn +
                   coeffs[3] * xn * xn + coeffs[4] * xn * yn + coeffs[5] * yn * yn);
            z_out[y * nx + x] = z - fit;
        }
    }
    return 1;
}

__declspec(dllexport) int cpp_op_fill_nmp(const double* z_in, double* z_out, int nx, int ny) {
    if (nx <= 0 || ny <= 0 || !z_in || !z_out) return 0;
    // CFillNMPOperator: iterative harmonic / neighbor average fill
    int total = nx * ny;
    std::vector<double> cur(z_in, z_in + total);
    std::vector<uint8_t> is_nmp(total, 0);
    int nmp_count = 0;
    double mean = 0.0;
    int valid_cnt = 0;
    for (int i = 0; i < total; ++i) {
        if (!std::isfinite(cur[i])) {
            is_nmp[i] = 1;
            ++nmp_count;
        } else {
            mean += cur[i];
            ++valid_cnt;
        }
    }
    if (nmp_count == 0 || valid_cnt == 0) {
        std::copy(cur.begin(), cur.end(), z_out);
        return 1;
    }
    mean /= static_cast<double>(valid_cnt);

    // First pass: iterative inward frontier fill
    std::vector<uint8_t> filled(total, 0);
    for (int i = 0; i < total; ++i) filled[i] = is_nmp[i] ? 0 : 1;

    int remaining = nmp_count;
    std::vector<double> next = cur;
    for (int iter = 0; iter < std::max(nx, ny) + 8 && remaining > 0; ++iter) {
        int changed = 0;
        std::vector<uint8_t> next_filled = filled;
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                int idx = y * nx + x;
                if (filled[idx]) continue;
                double wsum = 0.0, vsum = 0.0;
                for (int dy_i = -1; dy_i <= 1; ++dy_i) {
                    for (int dx_i = -1; dx_i <= 1; ++dx_i) {
                        if (dx_i == 0 && dy_i == 0) continue;
                        int xx = x + dx_i, yy = y + dy_i;
                        if (xx >= 0 && xx < nx && yy >= 0 && yy < ny) {
                            int nidx = yy * nx + xx;
                            if (filled[nidx]) {
                                double w = (dx_i == 0 || dy_i == 0) ? 1.0 : 0.7071067811865475;
                                vsum += w * cur[nidx];
                                wsum += w;
                            }
                        }
                    }
                }
                if (wsum > 0.0) {
                    next[idx] = vsum / wsum;
                    next_filled[idx] = 1;
                    ++changed;
                    --remaining;
                }
            }
        }
        cur = next;
        filled = next_filled;
        if (changed == 0) break;
    }
    for (int i = 0; i < total; ++i) {
        if (!filled[i]) cur[i] = mean;
    }
    // Harmonic smoothing on filled NMP cells (10 symmetric Jacobi passes)
    for (int pass = 0; pass < 10; ++pass) {
        std::vector<double> smoothed = cur;
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                int idx = y * nx + x;
                if (!is_nmp[idx]) continue;
                double wsum = 0.0, vsum = 0.0;
                for (int dy_i = -1; dy_i <= 1; ++dy_i) {
                    for (int dx_i = -1; dx_i <= 1; ++dx_i) {
                        if (dx_i == 0 && dy_i == 0) continue;
                        int xx = x + dx_i, yy = y + dy_i;
                        if (xx >= 0 && xx < nx && yy >= 0 && yy < ny) {
                            double w = (dx_i == 0 || dy_i == 0) ? 1.0 : 0.7071067811865475;
                            vsum += w * cur[yy * nx + xx];
                            wsum += w;
                        }
                    }
                }
                if (wsum > 0.0) smoothed[idx] = vsum / wsum;
            }
        }
        cur.swap(smoothed);
    }
    std::copy(cur.begin(), cur.end(), z_out);
    return 1;
}

__declspec(dllexport) int cpp_op_threshold(
    const double* z_in, double* z_out, int nx, int ny, double low_pct, double high_pct, int clip_instead_of_nmp
) {
    int total = nx * ny;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (int i = 0; i < total; ++i) {
        if (std::isfinite(z_in[i])) {
            if (z_in[i] < zmin) zmin = z_in[i];
            if (z_in[i] > zmax) zmax = z_in[i];
        }
    }
    if (!std::isfinite(zmin)) {
        std::copy(z_in, z_in + total, z_out);
        return 0;
    }
    double span = zmax - zmin;
    double lo = zmin + (low_pct / 100.0) * span;
    double hi = zmin + (high_pct / 100.0) * span;
    for (int i = 0; i < total; ++i) {
        double v = z_in[i];
        if (!std::isfinite(v)) {
            z_out[i] = v;
        } else if (v < lo) {
            z_out[i] = clip_instead_of_nmp ? lo : std::numeric_limits<double>::quiet_NaN();
        } else if (v > hi) {
            z_out[i] = clip_instead_of_nmp ? hi : std::numeric_limits<double>::quiet_NaN();
        } else {
            z_out[i] = v;
        }
    }
    return 1;
}

__declspec(dllexport) int cpp_op_spatial_filter(
    const double* z_in, double* z_out, int nx, int ny, int filter_type, int radius
) {
    if (nx <= 0 || ny <= 0 || !z_in || !z_out) return 0;
    // filter_type: 0=Gaussian, 1=Median, 2=Mexican Hat 7x7 (from Mountains Spatial Filter XML)
    int total = nx * ny;
    if (filter_type == 0) {
        double sigma = std::max(0.6, static_cast<double>(radius) * 0.85);
        std::vector<double> tmp(total);
        gaussian_blur_1d_rows(z_in, tmp.data(), nx, ny, sigma);
        gaussian_blur_1d_cols(tmp.data(), z_out, nx, ny, sigma);
        return 1;
    }
    if (filter_type == 1) {
        int r = std::max(1, std::min(radius, 5));
        int ry = (ny <= 1) ? 0 : r;
        std::vector<double> win;
        win.reserve((2 * r + 1) * (2 * ry + 1));
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                if (!std::isfinite(z_in[y * nx + x])) {
                    z_out[y * nx + x] = z_in[y * nx + x];
                    continue;
                }
                win.clear();
                for (int dy_i = -ry; dy_i <= ry; ++dy_i) {
                    int yy = reflect_index(y + dy_i, ny);
                    for (int dx_i = -r; dx_i <= r; ++dx_i) {
                        int xx = reflect_index(x + dx_i, nx);
                        double v = z_in[yy * nx + xx];
                        if (std::isfinite(v)) win.push_back(v);
                    }
                }
                if (win.empty()) {
                    z_out[y * nx + x] = z_in[y * nx + x];
                } else {
                    size_t mid = win.size() / 2;
                    std::nth_element(win.begin(), win.begin() + mid, win.end());
                    if (win.size() % 2 == 1) {
                        z_out[y * nx + x] = win[mid];
                    } else {
                        double hi = win[mid];
                        double lo = *std::max_element(win.begin(), win.begin() + mid);
                        z_out[y * nx + x] = 0.5 * (lo + hi);
                    }
                }
            }
        }
        return 1;
    }
    if (filter_type == 2) {
        // Official Mexican hat 7x7 kernel from Mountains {app}\Spatial Filter\Mexican hat 7x7.xml
        static const double kMex7x7[7][7] = {
            { 0,  0, -1, -1, -1,  0,  0},
            { 0, -1, -3, -3, -3, -1,  0},
            {-1, -3,  0,  7,  0, -3, -1},
            {-1, -3,  7, 24,  7, -3, -1},
            {-1, -3,  0,  7,  0, -3, -1},
            { 0, -1, -3, -3, -3, -1,  0},
            { 0,  0, -1, -1, -1,  0,  0}
        };
        if (ny <= 1) {
            static const double kMex1D[7] = {-1, -3, 7, 24, 7, -3, -1};
            for (int x = 0; x < nx; ++x) {
                if (!std::isfinite(z_in[x])) {
                    z_out[x] = z_in[x];
                    continue;
                }
                double acc = 0.0;
                for (int k = -3; k <= 3; ++k) {
                    double v = z_in[reflect_index(x + k, nx)];
                    acc += kMex1D[k + 3] * (std::isfinite(v) ? v : z_in[x]);
                }
                z_out[x] = acc / 28.0;
            }
            return 1;
        }
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                double c = z_in[y * nx + x];
                if (!std::isfinite(c)) {
                    z_out[y * nx + x] = c;
                    continue;
                }
                double acc = 0.0;
                for (int dy_i = -3; dy_i <= 3; ++dy_i) {
                    int yy = reflect_index(y + dy_i, ny);
                    for (int dx_i = -3; dx_i <= 3; ++dx_i) {
                        int xx = reflect_index(x + dx_i, nx);
                        double v = z_in[yy * nx + xx];
                        acc += kMex7x7[dy_i + 3][dx_i + 3] * (std::isfinite(v) ? v : c);
                    }
                }
                z_out[y * nx + x] = acc / 28.0;
            }
        }
        return 1;
    }
    std::copy(z_in, z_in + total, z_out);
    return 0;
}

__declspec(dllexport) int cpp_op_iso16610_gaussian(
    const double* z_in, double* waviness_out, double* roughness_out,
    int nx, int ny, double dx, double dy, double cutoff_um
) {
    if (nx <= 0 || ny <= 0 || !z_in || !waviness_out || !roughness_out) return 0;
    if (!std::isfinite(cutoff_um) || cutoff_um <= 0.0) cutoff_um = 80.0;
    // ISO 16610-21 (1D) / ISO 16610-61 (2D) Gaussian areal filter:
    // s(x) = (1 / (alpha * lc)) * exp(-pi * (x / (alpha * lc))^2)
    // Equivalent Gaussian std dev sigma_um = alpha * lc / sqrt(2 * pi)
    double sigma_um = (kAlphaIso16610 * cutoff_um) / std::sqrt(2.0 * kPi);
    double sigma_px_x = sigma_um / std::max(dx, 1e-12);
    double sigma_px_y = (ny <= 1) ? 0.0 : (sigma_um / std::max(dy, 1e-12));

    const size_t total = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    if (total > 262144ULL && (sigma_px_x >= 6.0 || sigma_px_y >= 6.0)) {
        const int ds_x = (nx > 1 && sigma_px_x >= 6.0)
            ? std::clamp(static_cast<int>(std::floor(sigma_px_x / 3.5)), 1, 8)
            : 1;
        const int ds_y = (ny > 1 && sigma_px_y >= 6.0)
            ? std::clamp(static_cast<int>(std::floor(sigma_px_y / 3.5)), 1, 8)
            : 1;
        if (ds_x > 1 || ds_y > 1) {
            const int wn = (nx + ds_x - 1) / ds_x;
            const int hn = (ny + ds_y - 1) / ds_y;
            const size_t w_total = static_cast<size_t>(wn) * static_cast<size_t>(hn);
            std::vector<double> ds_in(w_total, std::numeric_limits<double>::quiet_NaN());
            for (int by = 0; by < hn; ++by) {
                const int y0 = by * ds_y;
                const int y1 = std::min(ny, y0 + ds_y);
                for (int bx = 0; bx < wn; ++bx) {
                    const int x0 = bx * ds_x;
                    const int x1 = std::min(nx, x0 + ds_x);
                    double acc = 0.0;
                    int cnt = 0;
                    for (int y = y0; y < y1; ++y) {
                        const double* row = z_in + static_cast<size_t>(y) * nx;
                        for (int x = x0; x < x1; ++x) {
                            const double v = row[x];
                            if (std::isfinite(v)) {
                                acc += v;
                                ++cnt;
                            }
                        }
                    }
                    if (cnt > 0) {
                        ds_in[static_cast<size_t>(by) * wn + bx] = acc / static_cast<double>(cnt);
                    }
                }
            }

            std::vector<double> ds_tmp(w_total);
            std::vector<double> ds_wav(w_total);
            gaussian_blur_1d_rows(ds_in.data(), ds_tmp.data(), wn, hn, sigma_px_x / static_cast<double>(ds_x));
            gaussian_blur_1d_cols(ds_tmp.data(), ds_wav.data(), wn, hn, sigma_px_y / static_cast<double>(ds_y));

            std::vector<int> ix0(static_cast<size_t>(nx)), ix1(static_cast<size_t>(nx));
            std::vector<double> tx(static_cast<size_t>(nx));
            const double off_x = 0.5 * static_cast<double>(ds_x - 1);
            for (int x = 0; x < nx; ++x) {
                const double fx = std::clamp((static_cast<double>(x) - off_x) / static_cast<double>(ds_x),
                                             0.0, static_cast<double>(std::max(0, wn - 1)));
                const int i0 = std::min(std::max(0, wn - 1), static_cast<int>(std::floor(fx)));
                const int i1 = std::min(std::max(0, wn - 1), i0 + 1);
                ix0[static_cast<size_t>(x)] = i0;
                ix1[static_cast<size_t>(x)] = i1;
                tx[static_cast<size_t>(x)] = fx - static_cast<double>(i0);
            }
            const double off_y = 0.5 * static_cast<double>(ds_y - 1);
            for (int y = 0; y < ny; ++y) {
                const double fy = std::clamp((static_cast<double>(y) - off_y) / static_cast<double>(ds_y),
                                             0.0, static_cast<double>(std::max(0, hn - 1)));
                const int j0 = std::min(std::max(0, hn - 1), static_cast<int>(std::floor(fy)));
                const int j1 = std::min(std::max(0, hn - 1), j0 + 1);
                const double ty = fy - static_cast<double>(j0);
                const double* r0 = ds_wav.data() + static_cast<size_t>(j0) * wn;
                const double* r1 = ds_wav.data() + static_cast<size_t>(j1) * wn;
                double* w_row = waviness_out + static_cast<size_t>(y) * nx;
                for (int x = 0; x < nx; ++x) {
                    const int i0 = ix0[static_cast<size_t>(x)];
                    const int i1 = ix1[static_cast<size_t>(x)];
                    const double f = tx[static_cast<size_t>(x)];
                    const double v00 = r0[i0];
                    const double v01 = r0[i1];
                    const double v10 = r1[i0];
                    const double v11 = r1[i1];
                    if (std::isfinite(v00) && std::isfinite(v01) && std::isfinite(v10) && std::isfinite(v11)) {
                        w_row[x] = (1.0 - ty) * ((1.0 - f) * v00 + f * v01)
                                 + ty * ((1.0 - f) * v10 + f * v11);
                    } else {
                        const double w00 = (1.0 - f) * (1.0 - ty);
                        const double w01 = f * (1.0 - ty);
                        const double w10 = (1.0 - f) * ty;
                        const double w11 = f * ty;
                        double acc = 0.0, wacc = 0.0;
                        if (std::isfinite(v00)) { acc += w00 * v00; wacc += w00; }
                        if (std::isfinite(v01)) { acc += w01 * v01; wacc += w01; }
                        if (std::isfinite(v10)) { acc += w10 * v10; wacc += w10; }
                        if (std::isfinite(v11)) { acc += w11 * v11; wacc += w11; }
                        w_row[x] = (wacc > 0.0) ? (acc / wacc) : std::numeric_limits<double>::quiet_NaN();
                    }
                }
            }
            for (size_t i = 0; i < total; ++i) {
                if (std::isfinite(z_in[i]) && std::isfinite(waviness_out[i])) {
                    roughness_out[i] = z_in[i] - waviness_out[i];
                } else {
                    roughness_out[i] = std::numeric_limits<double>::quiet_NaN();
                }
            }
            return 1;
        }
    }

    std::vector<double> tmp(total);
    gaussian_blur_1d_rows(z_in, tmp.data(), nx, ny, sigma_px_x);
    gaussian_blur_1d_cols(tmp.data(), waviness_out, nx, ny, sigma_px_y);

    for (size_t i = 0; i < total; ++i) {
        if (std::isfinite(z_in[i]) && std::isfinite(waviness_out[i])) {
            roughness_out[i] = z_in[i] - waviness_out[i];
        } else {
            roughness_out[i] = std::numeric_limits<double>::quiet_NaN();
        }
    }
    return 1;
}

__declspec(dllexport) int cpp_calc_iso25178_and_4287(
    const double* z_in, int nx, int ny, double dx, double dy, double* out_params36
) {
    // out_params36 layout:
    //  [0..20]  21 ISO 25178 3D params:
    //           Sa, Sq, Sz, Sp, Sv, Ssk, Sku, Sdq, Sdr,
    //           Sk, Spk, Svk, Sr1, Sr2, Smr_c1, Smc_mr50, Sxp,
    //           Vmp, Vmc, Vvc, Vvv
    //  [21..35] 15 ISO 4287/21920 2D profile params (on middle row if 3D):
    //           Ra, Rq, Rz, Rp, Rv, Rt, Rsk, Rku, Rdq, RSm, Rk, Rpk, Rvk, Mr1, Mr2
    if (!out_params36) return 0;
    std::fill(out_params36, out_params36 + 36, 0.0);
    if (nx <= 0 || ny <= 0 || !z_in) return 0;
    int total = nx * ny;
    std::vector<double> valid;
    valid.reserve(total);
    for (int i = 0; i < total; ++i) {
        if (std::isfinite(z_in[i])) valid.push_back(z_in[i]);
    }
    if (valid.empty()) return 0;

    double mean = 0.0;
    for (double v : valid) mean += v;
    mean /= static_cast<double>(valid.size());

    double sum_abs = 0.0, sum_sq = 0.0, sum_3 = 0.0, sum_4 = 0.0;
    double max_v = -std::numeric_limits<double>::infinity();
    double min_v = std::numeric_limits<double>::infinity();
    std::vector<double> centered(valid.size());
    for (size_t i = 0; i < valid.size(); ++i) {
        double z = valid[i] - mean;
        centered[i] = z;
        sum_abs += std::abs(z);
        double z2 = z * z;
        sum_sq += z2;
        sum_3 += z2 * z;
        sum_4 += z2 * z2;
        if (z > max_v) max_v = z;
        if (z < min_v) min_v = z;
    }
    double n = static_cast<double>(valid.size());
    double sa = sum_abs / n;
    double sq = std::sqrt(sum_sq / n);
    double sp = max_v;
    double sv = -min_v;
    double sz = sp + sv;
    double ssk = (sq > 1e-15) ? ((sum_3 / n) / (sq * sq * sq)) : 0.0;
    double sku = (sq > 1e-15) ? ((sum_4 / n) / (sq * sq * sq * sq)) : 0.0;

    // Sdq (0x18453bc00: 2-pt backward diff) & Sdr (0x18453d7a0 / 0x18453e0f0: 4-corner normal cross avg)
    double sdq = 0.0, sdr = 0.0;
    double dx_s = std::max(dx, 1e-12);
    double dy_s = std::max(dy, 1e-12);
    if (ny > 1 && nx > 1) {
        double sum_sdq2 = 0.0;
        int sdq_cnt = 0;
        for (int y = 1; y < ny; ++y) {
            for (int x = 1; x < nx; ++x) {
                double zc = z_in[y * nx + x];
                double zx = z_in[y * nx + (x - 1)];
                double zy = z_in[(y - 1) * nx + x];
                if (std::isfinite(zc) && std::isfinite(zx) && std::isfinite(zy)) {
                    double gx = (zc - zx) / dx_s;
                    double gy = (zc - zy) / dy_s;
                    sum_sdq2 += gx * gx + gy * gy;
                    ++sdq_cnt;
                }
            }
        }
        sdq = (sdq_cnt > 0) ? std::sqrt(sum_sdq2 / static_cast<double>(sdq_cnt)) : 0.0;

        double sum_area = 0.0;
        int sdr_cnt = 0;
        double dxdy = dx_s * dy_s;
        double dxdy2 = dxdy * dxdy;
        for (int y = 0; y < ny - 1; ++y) {
            for (int x = 0; x < nx - 1; ++x) {
                double z00 = z_in[y * nx + x];
                double z01 = z_in[y * nx + (x + 1)];
                double z10 = z_in[(y + 1) * nx + x];
                double z11 = z_in[(y + 1) * nx + (x + 1)];
                if (std::isfinite(z00) && std::isfinite(z01) && std::isfinite(z10) && std::isfinite(z11)) {
                    double dzx0 = (z01 - z00) * dy_s;
                    double dzx1 = (z11 - z10) * dy_s;
                    double dzy0 = (z10 - z00) * dx_s;
                    double dzy1 = (z11 - z01) * dx_s;
                    double n00 = std::sqrt(dxdy2 + dzx0 * dzx0 + dzy0 * dzy0);
                    double n10 = std::sqrt(dxdy2 + dzx1 * dzx1 + dzy0 * dzy0);
                    double n01 = std::sqrt(dxdy2 + dzx0 * dzx0 + dzy1 * dzy1);
                    double n11 = std::sqrt(dxdy2 + dzx1 * dzx1 + dzy1 * dzy1);
                    sum_area += 0.25 * (n00 + n10 + n01 + n11);
                    ++sdr_cnt;
                }
            }
        }
        double a_proj = static_cast<double>(sdr_cnt) * dxdy;
        sdr = (a_proj > 0.0) ? (100.0 * (sum_area - a_proj) / a_proj) : 0.0;
    } else {
        double sum_sdq2 = 0.0;
        double sum_area = 0.0;
        int grad_cnt = 0;
        for (int x = 1; x < nx; ++x) {
            double z0 = z_in[x - 1], z1 = z_in[x];
            if (std::isfinite(z0) && std::isfinite(z1)) {
                double dzdx = (z1 - z0) / dx_s;
                double g2 = dzdx * dzdx;
                sum_sdq2 += g2;
                sum_area += (std::sqrt(1.0 + g2) - 1.0);
                ++grad_cnt;
            }
        }
        sdq = (grad_cnt > 0) ? std::sqrt(sum_sdq2 / static_cast<double>(grad_cnt)) : 0.0;
        sdr = (grad_cnt > 0) ? (100.0 * sum_area / static_cast<double>(grad_cnt)) : 0.0;
    }

    // Functional & Stratified Functional parameters from exact all-N CAbbottCurve (0x181f6a0b0)
    std::vector<double> sorted_desc = centered;
    std::sort(sorted_desc.begin(), sorted_desc.end(), std::greater<double>());
    double sk = 0, spk = 0, svk = 0, sr1 = 0, sr2 = 0;
    compute_rk_family(sorted_desc, sk, spk, svk, sr1, sr2);

    double smc_mr50 = abbott_height_at_mr(sorted_desc, 0.50);
    double smr_c1 = 100.0 * abbott_mr_at_height(sorted_desc, sq);
    double sxp = abbott_height_at_mr(sorted_desc, 0.025) - smc_mr50;

    // ISO 25178 Volume Parameters:
    // k = floor((N - 1) * mr), discrete point sums divided by N
    size_t n_sz = sorted_desc.size();
    auto calc_vm = [&](double mr) -> double {
        size_t k = static_cast<size_t>(std::floor(static_cast<double>(n_sz - 1) * mr));
        k = std::min(k, n_sz - 1);
        double hk = sorted_desc[k];
        double acc = 0.0;
        for (size_t i = 0; i <= k; ++i) acc += (sorted_desc[i] - hk);
        return acc / static_cast<double>(n_sz);
    };
    auto calc_vv = [&](double mr) -> double {
        size_t k = static_cast<size_t>(std::floor(static_cast<double>(n_sz - 1) * mr));
        k = std::min(k, n_sz - 1);
        double hk = sorted_desc[k];
        double acc = 0.0;
        for (size_t i = k; i < n_sz; ++i) acc += (hk - sorted_desc[i]);
        return acc / static_cast<double>(n_sz);
    };
    double vmp = calc_vm(0.10);
    double vmc = calc_vm(0.80) - vmp;
    double vvv = calc_vv(0.80);
    double vvc = calc_vv(0.10) - vvv;

    out_params36[0] = sa;
    out_params36[1] = sq;
    out_params36[2] = sz;
    out_params36[3] = sp;
    out_params36[4] = sv;
    out_params36[5] = ssk;
    out_params36[6] = sku;
    out_params36[7] = sdq;
    out_params36[8] = sdr;
    out_params36[9] = sk;
    out_params36[10] = spk;
    out_params36[11] = svk;
    out_params36[12] = sr1;
    out_params36[13] = sr2;
    out_params36[14] = smr_c1;
    out_params36[15] = smc_mr50;
    out_params36[16] = sxp;
    out_params36[17] = vmp;
    out_params36[18] = vmc;
    out_params36[19] = vvc;
    out_params36[20] = vvv;

    int mid_y = ny / 2;
    auto count_finite_row = [&](int r) -> int {
        int c = 0;
        const double* row = z_in + static_cast<size_t>(r) * nx;
        for (int x = 0; x < nx; ++x) if (std::isfinite(row[x])) ++c;
        return c;
    };
    if (ny > 1 && count_finite_row(mid_y) < 2) {
        int best_r = mid_y;
        int best_c = count_finite_row(mid_y);
        for (int r = 0; r < ny; ++r) {
            const int c = count_finite_row(r);
            if (c > best_c) { best_c = c; best_r = r; }
        }
        mid_y = best_r;
    }
    std::vector<double> mid_prof(z_in + mid_y * nx, z_in + (mid_y + 1) * nx);
    compute_profile_params(mid_prof, dx_s, out_params36 + 21);
    for (int i = 0; i < 36; ++i) {
        if (!std::isfinite(out_params36[i])) out_params36[i] = 0.0;
    }
    return 1;
}

static void fft_1d_c(std::vector<std::complex<double>>& a, bool inverse) {
    size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        double ang = (inverse ? 2.0 : -2.0) * kPi / static_cast<double>(len);
        std::complex<double> wlen(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);
            for (size_t j = 0; j < len / 2; ++j) {
                auto u = a[i + j];
                auto v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
    if (inverse) {
        double inv_n = 1.0 / static_cast<double>(n);
        for (auto& c : a) c *= inv_n;
    }
}

__declspec(dllexport) int cpp_calc_iso25178_extra5(
    const double* z_in, int nx, int ny, double dx, double dy, double* out5
) {
    // out5: [Sal, Str, Std, Spd, Spc]
    std::fill(out5, out5 + 5, 0.0);
    if (nx < 4 || ny < 4 || !z_in) return 0;

    int total = nx * ny;
    double mean = 0.0, zmin = 1e30, zmax = -1e30;
    int vc = 0;
    for (int i = 0; i < total; ++i) {
        if (std::isfinite(z_in[i])) {
            mean += z_in[i];
            if (z_in[i] < zmin) zmin = z_in[i];
            if (z_in[i] > zmax) zmax = z_in[i];
            ++vc;
        }
    }
    if (vc < 4) return 0;
    mean /= static_cast<double>(vc);
    double sz = zmax - zmin;
    double dx_s = std::max(dx, 1e-12), dy_s = std::max(dy, 1e-12);

    // 1. Spd & Spc (0x184539890): interior local maxima with 5% Sz height guard
    double prom_thr = 0.05 * sz;
    std::vector<int> px_idx, py_idx;
    for (int y = 1; y < ny - 1; ++y) {
        for (int x = 1; x < nx - 1; ++x) {
            double c = z_in[y * nx + x];
            if (!std::isfinite(c) || (c - mean) < prom_thr * 0.1) continue;
            bool is_pk = true;
            for (int dyi = -1; dyi <= 1 && is_pk; ++dyi) {
                for (int dxi = -1; dxi <= 1; ++dxi) {
                    if (dxi == 0 && dyi == 0) continue;
                    double nb = z_in[(y + dyi) * nx + (x + dxi)];
                    if (!std::isfinite(nb) || nb >= c) { is_pk = false; break; }
                }
            }
            if (is_pk) { px_idx.push_back(x); py_idx.push_back(y); }
        }
    }
    double area_proj = static_cast<double>(nx - 1) * dx_s * static_cast<double>(ny - 1) * dy_s;
    double spd = (!px_idx.empty() && area_proj > 0.0) ? (static_cast<double>(px_idx.size()) / area_proj) : 0.0;
    double spc_sum = 0.0;
    if (!px_idx.empty()) {
        double inv_dx2 = 1.0 / (dx_s * dx_s), inv_dy2 = 1.0 / (dy_s * dy_s);
        for (size_t k = 0; k < px_idx.size(); ++k) {
            int x = px_idx[k], y = py_idx[k];
            double zc = z_in[y * nx + x];
            double d2x = (z_in[y * nx + x - 1] + z_in[y * nx + x + 1] - 2.0 * zc) * inv_dx2;
            double d2y = (z_in[(y - 1) * nx + x] + z_in[(y + 1) * nx + x] - 2.0 * zc) * inv_dy2;
            spc_sum += -0.5 * (d2x + d2y);
        }
    }
    double spc = !px_idx.empty() ? (spc_sum / static_cast<double>(px_idx.size())) : 0.0;

    // 2. Spatial Sal, Str, Std via 2D ACF (0x184540fd0 & 0x184541640)
    const bool ds_acf = (static_cast<size_t>(nx) * static_cast<size_t>(ny) > 262144ULL && nx > 256 && ny > 256);
    const int acf_nx = ds_acf ? 256 : nx;
    const int acf_ny = ds_acf ? 256 : ny;
    const double acf_dx = ds_acf
        ? (static_cast<double>(nx - 1) * dx_s / static_cast<double>(acf_nx - 1))
        : dx_s;
    const double acf_dy = ds_acf
        ? (static_cast<double>(ny - 1) * dy_s / static_cast<double>(acf_ny - 1))
        : dy_s;

    size_t px = 1, py = 1;
    while (px < static_cast<size_t>(acf_nx * 2)) px <<= 1;
    while (py < static_cast<size_t>(acf_ny * 2)) py <<= 1;
    std::vector<std::complex<double>> grid(px * py, std::complex<double>(0.0, 0.0));
    if (ds_acf) {
        double ds_mean = 0.0;
        int ds_vc = 0;
        std::vector<double> ds_buf(static_cast<size_t>(acf_nx) * acf_ny, std::numeric_limits<double>::quiet_NaN());
        for (int y = 0; y < acf_ny; ++y) {
            const int sy = static_cast<int>(std::llround(static_cast<double>(y) * (ny - 1) / static_cast<double>(acf_ny - 1)));
            for (int x = 0; x < acf_nx; ++x) {
                const int sx = static_cast<int>(std::llround(static_cast<double>(x) * (nx - 1) / static_cast<double>(acf_nx - 1)));
                const double v = z_in[static_cast<size_t>(sy) * nx + sx];
                ds_buf[static_cast<size_t>(y) * acf_nx + x] = v;
                if (std::isfinite(v)) {
                    ds_mean += v;
                    ++ds_vc;
                }
            }
        }
        const double use_mean = (ds_vc > 0) ? (ds_mean / static_cast<double>(ds_vc)) : mean;
        for (int y = 0; y < acf_ny; ++y) {
            for (int x = 0; x < acf_nx; ++x) {
                const double v = ds_buf[static_cast<size_t>(y) * acf_nx + x];
                grid[static_cast<size_t>(y) * px + x] = std::complex<double>(std::isfinite(v) ? (v - use_mean) : 0.0, 0.0);
            }
        }
    } else {
        for (int y = 0; y < acf_ny; ++y) {
            for (int x = 0; x < acf_nx; ++x) {
                double v = z_in[static_cast<size_t>(y) * nx + x];
                grid[static_cast<size_t>(y) * px + x] = std::complex<double>(std::isfinite(v) ? (v - mean) : 0.0, 0.0);
            }
        }
    }
    std::vector<std::complex<double>> row_buf(px);
    for (size_t y = 0; y < py; ++y) {
        std::copy(grid.begin() + y * px, grid.begin() + (y + 1) * px, row_buf.begin());
        fft_1d_c(row_buf, false);
        std::copy(row_buf.begin(), row_buf.end(), grid.begin() + y * px);
    }
    std::vector<std::complex<double>> col_buf(py);
    for (size_t x = 0; x < px; ++x) {
        for (size_t y = 0; y < py; ++y) col_buf[y] = grid[y * px + x];
        fft_1d_c(col_buf, false);
        for (size_t y = 0; y < py; ++y) grid[y * px + x] = std::complex<double>(std::norm(col_buf[y]), 0.0);
    }
    // Angular PSD Std (peaks away from DC)
    double ang_bins[180] = {0.0};
    for (size_t ky = 0; ky < py; ++ky) {
        double fy = (ky <= py / 2 ? static_cast<double>(ky) : static_cast<double>(ky) - static_cast<double>(py)) / (py * acf_dy);
        for (size_t kx = 0; kx < px; ++kx) {
            double fx = (kx <= px / 2 ? static_cast<double>(kx) : static_cast<double>(kx) - static_cast<double>(px)) / (px * acf_dx);
            if (fx == 0.0 && fy == 0.0) continue;
            double p = grid[ky * px + kx].real();
            double ang = std::atan2(fx, -fy) * 180.0 / kPi; // orthogonal texture direction
            int bin = (static_cast<int>(std::llround(ang)) % 180 + 180) % 180;
            ang_bins[bin] += p;
        }
    }
    int best_deg = 0;
    for (int d = 1; d < 180; ++d) if (ang_bins[d] > ang_bins[best_deg]) best_deg = d;
    double std_deg = static_cast<double>(best_deg);

    // Inverse 2D FFT for ACF
    for (size_t x = 0; x < px; ++x) {
        for (size_t y = 0; y < py; ++y) col_buf[y] = grid[y * px + x];
        fft_1d_c(col_buf, true);
        for (size_t y = 0; y < py; ++y) grid[y * px + x] = col_buf[y];
    }
    for (size_t y = 0; y < py; ++y) {
        std::copy(grid.begin() + y * px, grid.begin() + (y + 1) * px, row_buf.begin());
        fft_1d_c(row_buf, true);
        std::copy(row_buf.begin(), row_buf.end(), grid.begin() + y * px);
    }
    double r00 = grid[0].real();
    if (r00 <= 1e-18) r00 = 1.0;
    auto acf_sample = [&](double fx, double fy) -> double {
        double ix = fx / acf_dx, iy = fy / acf_dy;
        int x0 = static_cast<int>(std::floor(ix)), y0 = static_cast<int>(std::floor(iy));
        double tx = ix - x0, ty = iy - y0;
        auto at = [&](int rx, int ry) -> double {
            int wx = ((rx % static_cast<int>(px)) + static_cast<int>(px)) % static_cast<int>(px);
            int wy = ((ry % static_cast<int>(py)) + static_cast<int>(py)) % static_cast<int>(py);
            return grid[static_cast<size_t>(wy) * px + wx].real() / r00;
        };
        return (1.0 - ty) * ((1.0 - tx) * at(x0, y0) + tx * at(x0 + 1, y0))
             + ty * ((1.0 - tx) * at(x0, y0 + 1) + tx * at(x0 + 1, y0 + 1));
    };

    double dr = std::min(acf_dx, acf_dy);
    double max_r = 0.5 * std::hypot(acf_nx * acf_dx, acf_ny * acf_dy);
    double r_min = max_r, r_max = 0.0;
    // 0x184540fd0 exact 0.1 deg sweep across 180 deg symmetry
    for (int a10 = 0; a10 < 1800; ++a10) {
        double th = (a10 * 0.1) * kPi / 180.0;
        double ct = std::cos(th), st = std::sin(th);
        double prev_r = 0.0, prev_v = 1.0, r_cross = max_r;
        for (double r = dr; r <= max_r; r += dr) {
            double v = acf_sample(r * ct, r * st);
            if (v <= 0.2) {
                double denom = (prev_v - v);
                double f = (denom > 1e-12) ? ((prev_v - 0.2) / denom) : 0.0;
                r_cross = prev_r + std::clamp(f, 0.0, 1.0) * dr;
                break;
            }
            prev_r = r;
            prev_v = v;
        }
        if (r_cross < r_min) r_min = r_cross;
        if (r_cross > r_max) r_max = r_cross;
    }
    double sal = r_min;
    double str = (r_max > 1e-12) ? std::clamp(r_min / r_max, 0.0, 1.0) : 0.0;

    out5[0] = std::isfinite(sal) ? sal : 0.0;
    out5[1] = std::isfinite(str) ? str : 0.0;
    out5[2] = std::isfinite(std_deg) ? std_deg : 0.0;
    out5[3] = std::isfinite(spd) ? spd : 0.0;
    out5[4] = std::isfinite(spc) ? spc : 0.0;
    return 1;
}

} // extern "C"
