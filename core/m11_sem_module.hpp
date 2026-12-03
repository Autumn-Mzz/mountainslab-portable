#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WINDOWS_
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace m11 {
namespace sem {

namespace detail {

constexpr double kPi = 3.14159265358979323846;

struct Cpx {
    double re = 0.0;
    double im = 0.0;
};

inline bool is_pow2(int n) {
    return n > 0 && (n & (n - 1)) == 0;
}

inline int next_pow2(int n) {
    int p = 1;
    while (p < n) p <<= 1;
    return p;
}

struct FftPlan1D {
    int n = 0;
    int m = 0;
    bool pow2 = false;
    std::vector<int> bitrev;
    std::vector<Cpx> tw_fwd;
    std::vector<Cpx> tw_inv;
    std::vector<Cpx> chirp;
    std::vector<Cpx> b_fft;
    std::vector<int> bl_bitrev;
    std::vector<Cpx> bl_tw_fwd;
    std::vector<Cpx> bl_tw_inv;

    static void build_radix2_tables(int len, std::vector<int>& rev, std::vector<Cpx>& tf, std::vector<Cpx>& ti) {
        rev.resize(static_cast<size_t>(len));
        int log2n = 0;
        while ((1 << log2n) < len) ++log2n;
        for (int i = 0; i < len; ++i) {
            int r = 0;
            for (int b = 0; b < log2n; ++b) {
                if ((i >> b) & 1) r |= (1 << (log2n - 1 - b));
            }
            rev[static_cast<size_t>(i)] = r;
        }
        tf.resize(static_cast<size_t>(len));
        ti.resize(static_cast<size_t>(len));
        for (int h = 1; h < len; h <<= 1) {
            const double ang_step = kPi / static_cast<double>(h);
            for (int j = 0; j < h; ++j) {
                const double a = static_cast<double>(j) * ang_step;
                const double c = std::cos(a), s = std::sin(a);
                tf[static_cast<size_t>(h + j)] = {c, -s};
                ti[static_cast<size_t>(h + j)] = {c,  s};
            }
        }
    }

    static void exec_radix2_with_tables(
        Cpx* a,
        int len,
        const std::vector<int>& rev,
        const std::vector<Cpx>& tw,
        bool inverse
    ) {
        if (len <= 1) return;
        for (int i = 0; i < len; ++i) {
            const int j = rev[static_cast<size_t>(i)];
            if (i < j) std::swap(a[i], a[j]);
        }
        for (int half = 1; half < len; half <<= 1) {
            const int step = half << 1;
            const Cpx* wptr = tw.data() + half;
            for (int i = 0; i < len; i += step) {
                for (int j = 0; j < half; ++j) {
                    const Cpx u = a[i + j];
                    const Cpx t = a[i + j + half];
                    const Cpx w = wptr[j];
                    const double vr = t.re * w.re - t.im * w.im;
                    const double vi = t.re * w.im + t.im * w.re;
                    a[i + j]        = {u.re + vr, u.im + vi};
                    a[i + j + half] = {u.re - vr, u.im - vi};
                }
            }
        }
        if (inverse) {
            const double inv_n = 1.0 / static_cast<double>(len);
            for (int i = 0; i < len; ++i) {
                a[i].re *= inv_n;
                a[i].im *= inv_n;
            }
        }
    }

    void init(int len) {
        n = len;
        pow2 = is_pow2(len);
        if (len <= 1) return;
        if (pow2) {
            build_radix2_tables(len, bitrev, tw_fwd, tw_inv);
            return;
        }
        m = next_pow2(2 * len - 1);
        build_radix2_tables(m, bl_bitrev, bl_tw_fwd, bl_tw_inv);
        chirp.resize(static_cast<size_t>(len));
        b_fft.assign(static_cast<size_t>(m), Cpx{0.0, 0.0});
        for (int k = 0; k < len; ++k) {
            const double ang = kPi * static_cast<double>(k) * static_cast<double>(k) / static_cast<double>(len);
            const double c = std::cos(ang), s = std::sin(ang);
            chirp[static_cast<size_t>(k)] = {c, -s};
            b_fft[static_cast<size_t>(k)] = {c, s};
            if (k > 0) b_fft[static_cast<size_t>(m - k)] = {c, s};
        }
        exec_radix2_with_tables(b_fft.data(), m, bl_bitrev, bl_tw_fwd, false);
    }

    void exec(Cpx* x, std::vector<Cpx>& scratch, bool inverse) const {
        if (n <= 1) return;
        if (pow2) {
            exec_radix2_with_tables(x, n, bitrev, inverse ? tw_inv : tw_fwd, inverse);
            return;
        }
        scratch.assign(static_cast<size_t>(m), Cpx{0.0, 0.0});
        for (int k = 0; k < n; ++k) {
            const double xr = x[k].re;
            const double xi = inverse ? -x[k].im : x[k].im;
            const Cpx ch = chirp[static_cast<size_t>(k)];
            scratch[static_cast<size_t>(k)] = {xr * ch.re - xi * ch.im, xr * ch.im + xi * ch.re};
        }
        exec_radix2_with_tables(scratch.data(), m, bl_bitrev, bl_tw_fwd, false);
        for (int k = 0; k < m; ++k) {
            const Cpx a = scratch[static_cast<size_t>(k)];
            const Cpx b = b_fft[static_cast<size_t>(k)];
            scratch[static_cast<size_t>(k)] = {a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re};
        }
        exec_radix2_with_tables(scratch.data(), m, bl_bitrev, bl_tw_inv, true);
        const double scale = inverse ? (1.0 / static_cast<double>(n)) : 1.0;
        for (int k = 0; k < n; ++k) {
            const Cpx a = scratch[static_cast<size_t>(k)];
            const Cpx ch = chirp[static_cast<size_t>(k)];
            const double rr = a.re * ch.re - a.im * ch.im;
            const double ri = a.re * ch.im + a.im * ch.re;
            x[k] = inverse ? Cpx{rr * scale, -ri * scale} : Cpx{rr, ri};
        }
    }
};

inline void fft2d_inplace(
    std::vector<Cpx>& buf,
    int nx,
    int ny,
    const FftPlan1D& plan_x,
    const FftPlan1D& plan_y,
    bool inverse
) {
    std::vector<Cpx> scratch;
    for (int y = 0; y < ny; ++y) {
        plan_x.exec(buf.data() + static_cast<size_t>(y) * nx, scratch, inverse);
    }

    std::vector<Cpx> col(static_cast<size_t>(ny));
    for (int x = 0; x < nx; ++x) {
        for (int y = 0; y < ny; ++y) col[static_cast<size_t>(y)] = buf[static_cast<size_t>(y) * nx + x];
        plan_y.exec(col.data(), scratch, inverse);
        for (int y = 0; y < ny; ++y) buf[static_cast<size_t>(y) * nx + x] = col[static_cast<size_t>(y)];
    }
}

inline bool load_grayscale_gdiplus(
    const std::wstring& path,
    int& out_w,
    int& out_h,
    std::vector<double>& out_norm01
) {
    out_w = 0;
    out_h = 0;
    out_norm01.clear();
    if (path.empty()) return false;

    bool local_gdi = false;
    ULONG_PTR local_tok = 0;
    Gdiplus::Bitmap* bmp = new Gdiplus::Bitmap(path.c_str());
    if (bmp->GetLastStatus() == Gdiplus::GdiplusNotInitialized) {
        delete bmp;
        Gdiplus::GdiplusStartupInput gsi;
        if (Gdiplus::GdiplusStartup(&local_tok, &gsi, nullptr) != Gdiplus::Ok) return false;
        local_gdi = true;
        bmp = new Gdiplus::Bitmap(path.c_str());
    }

    bool ok = false;
    if (bmp && bmp->GetLastStatus() == Gdiplus::Ok) {
        const int w = static_cast<int>(bmp->GetWidth());
        const int h = static_cast<int>(bmp->GetHeight());
        if (w >= 4 && h >= 4 && w <= 4096 && h <= 4096) {
            Gdiplus::BitmapData bd{};
            Gdiplus::Rect rc(0, 0, w, h);
            if (bmp->LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                out_w = w;
                out_h = h;
                out_norm01.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
                for (int y = 0; y < h; ++y) {
                    const uint8_t* row = static_cast<const uint8_t*>(bd.Scan0) +
                                         static_cast<size_t>(y) * static_cast<size_t>(bd.Stride);
                    for (int x = 0; x < w; ++x) {
                        const double b = static_cast<double>(row[x * 4 + 0]);
                        const double g = static_cast<double>(row[x * 4 + 1]);
                        const double r = static_cast<double>(row[x * 4 + 2]);
                        out_norm01[static_cast<size_t>(y) * w + x] =
                            (0.299 * r + 0.587 * g + 0.114 * b) / 255.0;
                    }
                }
                bmp->UnlockBits(&bd);
                ok = true;
            }
        }
    }
    delete bmp;
    if (local_gdi) Gdiplus::GdiplusShutdown(local_tok);
    return ok;
}

inline int get_png_encoder_clsid(CLSID* pClsid) {
    UINT num = 0, size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return -1;
    std::vector<uint8_t> buf(size);
    auto* pInfo = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    Gdiplus::GetImageEncoders(num, size, pInfo);
    for (UINT j = 0; j < num; ++j) {
        if (wcscmp(pInfo[j].MimeType, L"image/png") == 0) {
            *pClsid = pInfo[j].Clsid;
            return static_cast<int>(j);
        }
    }
    return -1;
}

inline void rgb_to_hsl(uint8_t r8, uint8_t g8, uint8_t b8, double& out_h_deg, double& out_s, double& out_l) {
    const double r = r8 / 255.0, g = g8 / 255.0, b = b8 / 255.0;
    const double cmax = (std::max)(r, (std::max)(g, b));
    const double cmin = (std::min)(r, (std::min)(g, b));
    const double d = cmax - cmin;
    out_l = 0.5 * (cmax + cmin);
    if (d < 1e-9) {
        out_h_deg = 0.0;
        out_s = 0.0;
        return;
    }
    out_s = (out_l > 0.5) ? (d / (2.0 - cmax - cmin)) : (d / (cmax + cmin));
    if (cmax == r) out_h_deg = 60.0 * std::fmod(((g - b) / d) + 6.0, 6.0);
    else if (cmax == g) out_h_deg = 60.0 * (((b - r) / d) + 2.0);
    else out_h_deg = 60.0 * (((r - g) / d) + 4.0);
}

inline void hsl_to_rgb(double h_deg, double s, double l, uint8_t& out_r, uint8_t& out_g, uint8_t& out_b) {
    s = (std::clamp)(s, 0.0, 1.0);
    l = (std::clamp)(l, 0.0, 1.0);
    if (s <= 1e-6) {
        const uint8_t v = static_cast<uint8_t>(std::lround(l * 255.0));
        out_r = out_g = out_b = v;
        return;
    }
    const double h = std::fmod(std::fmod(h_deg, 360.0) + 360.0, 360.0) / 360.0;
    const double q = (l < 0.5) ? (l * (1.0 + s)) : (l + s - l * s);
    const double p = 2.0 * l - q;
    auto hue2rgb = [&](double t) -> double {
        if (t < 0.0) t += 1.0;
        if (t > 1.0) t -= 1.0;
        if (t < 1.0 / 6.0) return p + (q - p) * 6.0 * t;
        if (t < 0.5) return q;
        if (t < 2.0 / 3.0) return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
        return p;
    };
    out_r = static_cast<uint8_t>(std::lround((std::clamp)(hue2rgb(h + 1.0 / 3.0), 0.0, 1.0) * 255.0));
    out_g = static_cast<uint8_t>(std::lround((std::clamp)(hue2rgb(h), 0.0, 1.0) * 255.0));
    out_b = static_cast<uint8_t>(std::lround((std::clamp)(hue2rgb(h - 1.0 / 3.0), 0.0, 1.0) * 255.0));
}

} // namespace detail

struct Sem3DReconParams {
    std::wstring north_path;
    std::wstring south_path;
    std::wstring east_path;
    std::wstring west_path;
    double pixel_size_um = 0.25;
    double takeoff_angle_deg = 35.0;
    double z_scale = 1.0;
};

struct Sem3DReconResult {
    bool valid = false;
    int nx = 0;
    int ny = 0;
    double dx_um = 0.25;
    double dy_um = 0.25;
    std::vector<double> z_um;
    std::vector<uint8_t> albedo_u8;
    double sa_um = 0.0;
    double sq_um = 0.0;
    double sz_um = 0.0;
    double elapsed_ms = 0.0;
    std::wstring error_msg;
};

inline Sem3DReconResult ReconstructSemQuadBse3D(const Sem3DReconParams& params) {
    Sem3DReconResult res{};
    const auto t_start = std::chrono::steady_clock::now();

    int wn = 0, hn = 0, ws = 0, hs = 0, we = 0, he = 0, ww = 0, hw = 0;
    std::vector<double> in_n, in_s, in_e, in_w;
    if (!detail::load_grayscale_gdiplus(params.north_path, wn, hn, in_n) ||
        !detail::load_grayscale_gdiplus(params.south_path, ws, hs, in_s) ||
        !detail::load_grayscale_gdiplus(params.east_path,  we, he, in_e) ||
        !detail::load_grayscale_gdiplus(params.west_path,  ww, hw, in_w)) {
        res.error_msg = L"无法加载全部 4 张象限 BSE 图像，请检查路径与格式。";
        return res;
    }

    if (wn != ws || wn != we || wn != ww || hn != hs || hn != he || hn != hw) {
        res.error_msg = L"4 张象限 BSE 图像尺寸不一致，无法进行光度立体配准重建。";
        return res;
    }

    const int nx = wn;
    const int ny = hn;
    const size_t total = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    const double px_um = (std::max)(1e-6, params.pixel_size_um);
    const double alpha_rad = (std::clamp)(params.takeoff_angle_deg, 5.0, 82.0) * detail::kPi / 180.0;
    const double tan_alpha = std::tan(alpha_rad);
    const double z_scale = (std::clamp)(params.z_scale, 0.05, 20.0);

    // Pack real p_pad (re) and q_pad (im) into ONE 2*nx x 2*ny mirror-padded complex field
    const int nx2 = nx * 2;
    const int ny2 = ny * 2;
    std::vector<detail::Cpx> pq_pad(static_cast<size_t>(nx2) * ny2);
    res.albedo_u8.resize(total);

    for (int y = 0; y < ny; ++y) {
        const int y_m = ny2 - 1 - y;
        for (int x = 0; x < nx; ++x) {
            const int x_m = nx2 - 1 - x;
            const size_t idx = static_cast<size_t>(y) * nx + x;
            const double ie = in_e[idx];
            const double iw = in_w[idx];
            const double in_val = in_n[idx];
            const double is_val = in_s[idx];

            const double denom_x = (std::max)(1e-3, ie + iw);
            const double denom_y = (std::max)(1e-3, in_val + is_val);
            const double p = (std::clamp)(-((ie - iw) / denom_x) * tan_alpha, -4.0, 4.0);
            const double q = (std::clamp)(((in_val - is_val) / denom_y) * tan_alpha, -4.0, 4.0);

            // p odd in x / even in y; q even in x / odd in y
            pq_pad[static_cast<size_t>(y)   * nx2 + x]   = { p,  q};
            pq_pad[static_cast<size_t>(y)   * nx2 + x_m] = {-p,  q};
            pq_pad[static_cast<size_t>(y_m) * nx2 + x]   = { p, -q};
            pq_pad[static_cast<size_t>(y_m) * nx2 + x_m] = {-p, -q};

            const double n_norm = std::sqrt(1.0 + p * p + q * q);
            const double alb = 0.25 * (ie + iw + in_val + is_val) * n_norm * 255.0;
            res.albedo_u8[idx] = static_cast<uint8_t>(std::lround((std::clamp)(alb, 0.0, 255.0)));
        }
    }

    detail::FftPlan1D plan_x, plan_y;
    plan_x.init(nx2);
    plan_y.init(ny2);
    detail::fft2d_inplace(pq_pad, nx2, ny2, plan_x, plan_y, false);

    // Unpack F(p) and F(q) via Hermitian symmetry and solve 2D Frankot-Chellappa Poisson integration
    std::vector<detail::Cpx> z_hat(static_cast<size_t>(nx2) * ny2, detail::Cpx{0.0, 0.0});
    const double wx_base = 2.0 * detail::kPi / (static_cast<double>(nx2) * px_um);
    const double wy_base = 2.0 * detail::kPi / (static_cast<double>(ny2) * px_um);

    for (int ky = 0; ky < ny2; ++ky) {
        const int ky_neg = (ky == 0) ? 0 : (ny2 - ky);
        const int sy = (ky <= ny) ? ky : (ky - ny2);
        const double v = (ky == ny) ? 0.0 : static_cast<double>(sy) * wy_base;
        for (int kx = 0; kx < nx2; ++kx) {
            if (kx == 0 && ky == 0) continue;
            const int kx_neg = (kx == 0) ? 0 : (nx2 - kx);
            const int sx = (kx <= nx) ? kx : (kx - nx2);
            const double u = (kx == nx) ? 0.0 : static_cast<double>(sx) * wx_base;
            const double denom = u * u + v * v;
            if (denom <= 1e-18) continue;

            const detail::Cpx c = pq_pad[static_cast<size_t>(ky) * nx2 + kx];
            const detail::Cpx d = pq_pad[static_cast<size_t>(ky_neg) * nx2 + kx_neg]; // conjugate target at (-kx,-ky)

            // F(p) = 0.5 * (c + conj(d)); F(q) = 0.5/i * (c - conj(d))
            const double fp_re = 0.5 * (c.re + d.re);
            const double fp_im = 0.5 * (c.im - d.im);
            const double fq_re = 0.5 * (c.im + d.im);
            const double fq_im = 0.5 * (-c.re + d.re);

            // Z_hat = (-i * u * F(p) - i * v * F(q)) / (u^2 + v^2)
            z_hat[static_cast<size_t>(ky) * nx2 + kx] = {
                (u * fp_im + v * fq_im) / denom,
                (-u * fp_re - v * fq_re) / denom
            };
        }
    }

    detail::fft2d_inplace(z_hat, nx2, ny2, plan_x, plan_y, true);

    res.nx = nx;
    res.ny = ny;
    res.dx_um = px_um;
    res.dy_um = px_um;
    res.z_um.resize(total);

    double zmin = 1e30, zmax = -1e30, zsum = 0.0;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const double zv = z_hat[static_cast<size_t>(y) * nx2 + x].re * z_scale;
            res.z_um[static_cast<size_t>(y) * nx + x] = zv;
            if (zv < zmin) zmin = zv;
            if (zv > zmax) zmax = zv;
            zsum += zv;
        }
    }

    const double zmean = zsum / static_cast<double>(total);
    double sa_acc = 0.0, sq_acc = 0.0;
    for (size_t i = 0; i < total; ++i) {
        const double dv = res.z_um[i] - zmean;
        sa_acc += std::abs(dv);
        sq_acc += dv * dv;
        res.z_um[i] -= zmin;
    }

    res.sa_um = sa_acc / static_cast<double>(total);
    res.sq_um = std::sqrt(sq_acc / static_cast<double>(total));
    res.sz_um = zmax - zmin;
    res.valid = true;

    const auto t_end = std::chrono::steady_clock::now();
    res.elapsed_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
    return res;
}

struct SemColorizeConfig {
    int num_phases = 3;
    int preset_idx = 0;
    COLORREF phase_colors[5] = {
        RGB(42, 118, 214),   // Phase 0: Void / Oxide / Deep pit (Cobalt Blue)
        RGB(64, 178, 128),   // Phase 1: Matrix (Teal-Emerald)
        RGB(238, 174, 46),   // Phase 2: Carbide / Precipitate (Amber Gold)
        RGB(214, 72, 88),    // Phase 3: High-Z Inclusion (Crimson)
        RGB(156, 98, 216)    // Phase 4: Edge/Ridge (Violet)
    };
    std::wstring phase_names[5] = {
        L"微孔/低原子序数区",
        L"合金基体相 (Matrix)",
        L"碳化物析出相 (Carbide)",
        L"夹杂物/高脊区",
        L"边界过渡相"
    };
    double saturation = 0.68;
    double split_curtain = 0.32;
    double hv_kv = 15.0;
    double wd_mm = 8.4;

    void apply_preset(int idx) {
        preset_idx = idx;
        if (idx == 1) {
            phase_colors[0] = RGB(74, 88, 168);
            phase_colors[1] = RGB(72, 186, 152);
            phase_colors[2] = RGB(242, 124, 156);
            phase_colors[3] = RGB(244, 198, 72);
            phase_colors[4] = RGB(142, 206, 240);
            phase_names[0] = L"基底/暗区";
            phase_names[1] = L"纤维网络相";
            phase_names[2] = L"颗粒/囊泡相";
            phase_names[3] = L"高亮晶体相";
            phase_names[4] = L"膜层界面";
        } else if (idx == 2) {
            phase_colors[0] = RGB(52, 92, 156);
            phase_colors[1] = RGB(96, 182, 216);
            phase_colors[2] = RGB(244, 184, 52);
            phase_colors[3] = RGB(224, 78, 64);
            phase_colors[4] = RGB(144, 210, 104);
            phase_names[0] = L"硅基底 / 沟槽底";
            phase_names[1] = L"介质/氧化层";
            phase_names[2] = L"金属互连/焊盘";
            phase_names[3] = L"阻挡层/缺陷";
            phase_names[4] = L"钝化保护层";
        } else {
            phase_colors[0] = RGB(42, 118, 214);
            phase_colors[1] = RGB(64, 178, 128);
            phase_colors[2] = RGB(238, 174, 46);
            phase_colors[3] = RGB(214, 72, 88);
            phase_colors[4] = RGB(156, 98, 216);
            phase_names[0] = L"微孔/低原子序数区";
            phase_names[1] = L"合金基体相 (Matrix)";
            phase_names[2] = L"碳化物析出相 (Carbide)";
            phase_names[3] = L"夹杂物/高脊区";
            phase_names[4] = L"边界过渡相";
        }
    }
};

struct SemColorizeResult {
    bool valid = false;
    int nx = 0;
    int ny = 0;
    int num_phases = 0;
    std::vector<uint32_t> argb_pixels;
    std::vector<uint8_t> phase_labels;
    double phase_area_pct[5]{};
    double phase_mean_z_um[5]{};
    double luminance_corr = 0.0;
    std::wstring error_msg;
};

inline SemColorizeResult ComputeSemColorization(
    const uint8_t* albedo_u8,
    const double* z_um,
    int nx,
    int ny,
    const SemColorizeConfig& cfg
) {
    SemColorizeResult res{};
    if (nx < 4 || ny < 4 || (!albedo_u8 && !z_um)) {
        res.error_msg = L"输入 SEM 灰度或高度场为空，无法进行相分割上色。";
        return res;
    }

    const int K = (std::clamp)(cfg.num_phases, 2, 5);
    const size_t total = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    res.nx = nx;
    res.ny = ny;
    res.num_phases = K;

    std::vector<double> lum(total, 0.5);
    double zmin = 1e30, zmax = -1e30;
    if (z_um) {
        for (size_t i = 0; i < total; ++i) {
            if (std::isfinite(z_um[i])) {
                if (z_um[i] < zmin) zmin = z_um[i];
                if (z_um[i] > zmax) zmax = z_um[i];
            }
        }
    }
    const double zspan = (zmax > zmin + 1e-12) ? (zmax - zmin) : 1.0;

    for (size_t i = 0; i < total; ++i) {
        double v = 0.5;
        if (albedo_u8) {
            v = static_cast<double>(albedo_u8[i]) / 255.0;
        } else if (z_um && std::isfinite(z_um[i])) {
            v = (z_um[i] - zmin) / zspan;
        }
        lum[i] = (std::clamp)(v, 0.0, 1.0);
    }

    // Quantile-seeded 1D K-means on stride-sampled pixels
    const size_t stride = (total > 16384u) ? (total / 16384u) : 1u;
    std::vector<double> samples;
    samples.reserve(total / stride + 1u);
    for (size_t i = 0; i < total; i += stride) samples.push_back(lum[i]);
    std::sort(samples.begin(), samples.end());

    double centroids[5]{};
    for (int k = 0; k < K; ++k) {
        const double q = (static_cast<double>(k) + 0.5) / static_cast<double>(K);
        const size_t si = (std::min)(samples.size() - 1u, static_cast<size_t>(q * static_cast<double>(samples.size() - 1u)));
        centroids[k] = samples[si];
    }

    for (int it = 0; it < 16; ++it) {
        double sum_c[5]{};
        size_t cnt_c[5]{};
        for (double v : samples) {
            int best_k = 0;
            double best_d = std::abs(v - centroids[0]);
            for (int k = 1; k < K; ++k) {
                const double d = std::abs(v - centroids[k]);
                if (d < best_d) { best_d = d; best_k = k; }
            }
            sum_c[best_k] += v;
            ++cnt_c[best_k];
        }
        for (int k = 0; k < K; ++k) {
            if (cnt_c[k] > 0) centroids[k] = sum_c[k] / static_cast<double>(cnt_c[k]);
        }
    }
    std::sort(centroids, centroids + K);

    std::vector<uint8_t> raw_lbl(total, 0);
    for (size_t i = 0; i < total; ++i) {
        const double v = lum[i];
        int best_k = 0;
        double best_d = std::abs(v - centroids[0]);
        for (int k = 1; k < K; ++k) {
            const double d = std::abs(v - centroids[k]);
            if (d < best_d) { best_d = d; best_k = k; }
        }
        raw_lbl[i] = static_cast<uint8_t>(best_k);
    }

    // 3x3 majority smoothing pass
    res.phase_labels.resize(total);
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            int hist[5]{};
            for (int dy = -1; dy <= 1; ++dy) {
                const int yy = (std::clamp)(y + dy, 0, ny - 1);
                for (int dx = -1; dx <= 1; ++dx) {
                    const int xx = (std::clamp)(x + dx, 0, nx - 1);
                    ++hist[raw_lbl[static_cast<size_t>(yy) * nx + xx]];
                }
            }
            int best_k = raw_lbl[static_cast<size_t>(y) * nx + x];
            int best_cnt = -1;
            for (int k = 0; k < K; ++k) {
                if (hist[k] > best_cnt) { best_cnt = hist[k]; best_k = k; }
            }
            res.phase_labels[static_cast<size_t>(y) * nx + x] = static_cast<uint8_t>(best_k);
        }
    }

    double phase_hue[5]{};
    double phase_sat_base[5]{};
    for (int k = 0; k < K; ++k) {
        const COLORREF c = cfg.phase_colors[k];
        double dummy_l = 0.5;
        detail::rgb_to_hsl(GetRValue(c), GetGValue(c), GetBValue(c), phase_hue[k], phase_sat_base[k], dummy_l);
    }

    const double sat = (std::clamp)(cfg.saturation, 0.0, 1.0);
    const double split = (std::clamp)(cfg.split_curtain, 0.0, 1.0);

    size_t area_cnt[5]{};
    double z_sum[5]{};
    size_t z_cnt[5]{};
    res.argb_pixels.resize(total);

    double sum_x = 0.0, sum_y = 0.0, sum_xx = 0.0, sum_yy = 0.0, sum_xy = 0.0;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const size_t idx = static_cast<size_t>(y) * nx + x;
            const int lbl = (std::min)(K - 1, static_cast<int>(res.phase_labels[idx]));
            ++area_cnt[lbl];
            if (z_um && std::isfinite(z_um[idx])) {
                z_sum[lbl] += z_um[idx];
                ++z_cnt[lbl];
            }

            const double l_val = lum[idx];
            const double u_frac = static_cast<double>(x) / static_cast<double>((std::max)(1, nx - 1));
            uint8_t r = 0, g = 0, b = 0;
            if (u_frac < split) {
                const uint8_t gv = static_cast<uint8_t>(std::lround(l_val * 255.0));
                r = g = b = gv;
            } else {
                const double s_eff = sat * (0.65 + 0.35 * phase_sat_base[lbl]);
                detail::hsl_to_rgb(phase_hue[lbl], s_eff, l_val, r, g, b);
            }
            res.argb_pixels[idx] =
                0xFF000000u |
                (static_cast<uint32_t>(r) << 16) |
                (static_cast<uint32_t>(g) << 8) |
                static_cast<uint32_t>(b);

            const double y_out = (0.299 * r + 0.587 * g + 0.114 * b) / 255.0;
            sum_x += l_val;
            sum_y += y_out;
            sum_xx += l_val * l_val;
            sum_yy += y_out * y_out;
            sum_xy += l_val * y_out;
        }
    }

    for (int k = 0; k < K; ++k) {
        res.phase_area_pct[k] = 100.0 * static_cast<double>(area_cnt[k]) / static_cast<double>(total);
        res.phase_mean_z_um[k] = (z_cnt[k] > 0) ? (z_sum[k] / static_cast<double>(z_cnt[k])) : 0.0;
    }

    const double n_d = static_cast<double>(total);
    const double var_x = sum_xx - (sum_x * sum_x) / n_d;
    const double var_y = sum_yy - (sum_y * sum_y) / n_d;
    const double cov_xy = sum_xy - (sum_x * sum_y) / n_d;
    res.luminance_corr = (var_x > 1e-12 && var_y > 1e-12)
        ? (cov_xy / std::sqrt(var_x * var_y))
        : 1.0;
    res.valid = true;
    return res;
}

inline SemColorizeResult ComputeSemColorization(const Sem3DReconResult& recon, const SemColorizeConfig& cfg) {
    return ComputeSemColorization(
        recon.albedo_u8.empty() ? nullptr : recon.albedo_u8.data(),
        recon.z_um.empty() ? nullptr : recon.z_um.data(),
        recon.nx,
        recon.ny,
        cfg
    );
}

inline bool GenerateDemoQuadBseImages(
    const std::wstring& out_dir,
    double& out_gt_sz_um,
    double& out_gt_sa_um
) {
    out_gt_sz_um = 0.0;
    out_gt_sa_um = 0.0;
    if (out_dir.empty()) return false;
    CreateDirectoryW(out_dir.c_str(), nullptr);

    constexpr int N = 256;
    constexpr double kPxUm = 0.25;
    constexpr double kAlphaDeg = 35.0;
    const size_t total = static_cast<size_t>(N) * N;

    std::vector<double> z_gt(total, 0.0);
    std::vector<double> alb_gt(total, 130.0);

    struct CarbideGrain { double cx, cy, rx, ry, ang, h, alb; };
    const CarbideGrain grains[6] = {
        { 58.0,  64.0, 26.0, 18.0,  0.42, 1.95, 206.0},
        {176.0,  58.0, 29.0, 20.0, -0.30, 2.15, 214.0},
        {128.0, 132.0, 32.0, 22.0,  0.18, 2.05, 208.0},
        { 64.0, 198.0, 25.0, 18.0, -0.55, 1.85, 202.0},
        {194.0, 182.0, 28.0, 20.0,  0.65, 2.20, 218.0},
        {120.0, 216.0, 22.0, 15.0,  0.10, 1.70, 198.0}
    };
    struct MicroCrater { double cx, cy, r, depth; };
    const MicroCrater craters[5] = {
        {114.0,  62.0, 19.0, 1.55},
        {208.0, 114.0, 18.0, 1.45},
        { 48.0, 132.0, 20.0, 1.65},
        {150.0, 186.0, 17.0, 1.40},
        {214.0, 222.0, 16.0, 1.35}
    };

    double zmin = 1e30, zmax = -1e30, zsum = 0.0;
    for (int y = 0; y < N; ++y) {
        const double yn = static_cast<double>(y) / (N - 1);
        for (int x = 0; x < N; ++x) {
            const double xn = static_cast<double>(x) / (N - 1);
            const size_t idx = static_cast<size_t>(y) * N + x;

            // Multi-scale alloy matrix + slip-band ridges + sub-micron grain bands
            double z = 0.34 * std::sin(xn * 2.0 * detail::kPi * 1.5) * std::cos(yn * 2.0 * detail::kPi * 1.2)
                     + 0.24 * std::sin((xn * 0.85 + yn * 0.52) * 2.0 * detail::kPi * 5.0)
                     + 0.09 * std::cos((xn * 0.30 - yn * 0.95) * 2.0 * detail::kPi * 10.0)
                     + 0.05 * std::sin((xn * 1.40 - yn * 0.70) * 2.0 * detail::kPi * 16.0);
            double a = 132.0 + 10.0 * std::sin((xn * 1.2 + yn * 0.8) * 16.0)
                             +  5.0 * std::cos((xn * 0.6 - yn * 1.5) * 24.0);

            // Faceted superellipse carbide plateaus (smooth bevel prevents BSE shadow clipping)
            for (const auto& gr : grains) {
                const double dx = static_cast<double>(x) - gr.cx;
                const double dy = static_cast<double>(y) - gr.cy;
                const double ca = std::cos(gr.ang), sa = std::sin(gr.ang);
                const double xr = ( dx * ca + dy * sa) / gr.rx;
                const double yr = (-dx * sa + dy * ca) / gr.ry;
                const double d3 = std::pow(std::pow(std::abs(xr), 3.0) + std::pow(std::abs(yr), 3.0), 1.0 / 3.0);
                const double w = 0.5 * (1.0 - std::tanh((d3 - 0.88) * 3.0));
                z += gr.h * w;
                a = a * (1.0 - w) + gr.alb * w;
            }

            // Smooth spherical micro-craters / low-Z oxide pits
            for (const auto& cr : craters) {
                const double dx = static_cast<double>(x) - cr.cx;
                const double dy = static_cast<double>(y) - cr.cy;
                const double r2 = (dx * dx + dy * dy) / (cr.r * cr.r);
                const double w = std::exp(-r2 * 1.35);
                z -= cr.depth * w;
                a = a * (1.0 - 0.60 * w) + 68.0 * (0.60 * w);
            }

            z_gt[idx] = z;
            alb_gt[idx] = (std::clamp)(a, 50.0, 235.0);
            if (z < zmin) zmin = z;
            if (z > zmax) zmax = z;
            zsum += z;
        }
    }

    const double zmean = zsum / static_cast<double>(total);
    double sa_acc = 0.0;
    for (double v : z_gt) sa_acc += std::abs(v - zmean);
    out_gt_sz_um = zmax - zmin;
    out_gt_sa_um = sa_acc / static_cast<double>(total);

    const double cot_alpha = 1.0 / std::tan(kAlphaDeg * detail::kPi / 180.0);

    bool local_gdi = false;
    ULONG_PTR tok = 0;
    CLSID pngClsid{};
    if (detail::get_png_encoder_clsid(&pngClsid) < 0) {
        Gdiplus::GdiplusStartupInput gsi;
        if (Gdiplus::GdiplusStartup(&tok, &gsi, nullptr) != Gdiplus::Ok) return false;
        local_gdi = true;
        if (detail::get_png_encoder_clsid(&pngClsid) < 0) {
            Gdiplus::GdiplusShutdown(tok);
            return false;
        }
    }

    std::array<Gdiplus::Bitmap*, 4> bmps{
        new Gdiplus::Bitmap(N, N, PixelFormat32bppARGB),
        new Gdiplus::Bitmap(N, N, PixelFormat32bppARGB),
        new Gdiplus::Bitmap(N, N, PixelFormat32bppARGB),
        new Gdiplus::Bitmap(N, N, PixelFormat32bppARGB)
    };
    const wchar_t* names[4] = {L"BSE_North.png", L"BSE_South.png", L"BSE_East.png", L"BSE_West.png"};

    std::array<Gdiplus::BitmapData, 4> bds{};
    Gdiplus::Rect rc(0, 0, N, N);
    bool locked = true;
    for (int i = 0; i < 4; ++i) {
        if (bmps[i]->LockBits(&rc, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bds[i]) != Gdiplus::Ok) {
            locked = false;
            for (int j = 0; j < i; ++j) bmps[j]->UnlockBits(&bds[j]);
            break;
        }
    }
    if (!locked) {
        for (int i = 0; i < 4; ++i) delete bmps[i];
        if (local_gdi) Gdiplus::GdiplusShutdown(tok);
        return false;
    }

    auto z_at = [&](int x, int y) -> double {
        x = (std::clamp)(x, 0, N - 1);
        y = (std::clamp)(y, 0, N - 1);
        return z_gt[static_cast<size_t>(y) * N + x];
    };

    for (int y = 0; y < N; ++y) {
        for (int x = 0; x < N; ++x) {
            const double dx_span = (x == 0 || x == N - 1) ? kPxUm : (2.0 * kPxUm);
            const double dy_span = (y == 0 || y == N - 1) ? kPxUm : (2.0 * kPxUm);
            const double p = (z_at(x + 1, y) - z_at(x - 1, y)) / dx_span;
            const double q = (z_at(x, y + 1) - z_at(x, y - 1)) / dy_span;
            const double inv_n = 1.0 / std::sqrt(1.0 + p * p + q * q);
            const double a = alb_gt[static_cast<size_t>(y) * N + x];

            uint32_t hsh = static_cast<uint32_t>(y * 73856093 ^ x * 19349663);
            hsh = (hsh ^ (hsh >> 13)) * 1274126177u;
            const double noise = (static_cast<int>(hsh & 3u) - 1.5);

            const double vals[4] = {
                a * (std::max)(0.05, (1.0 + q * cot_alpha) * inv_n) + noise, // North
                a * (std::max)(0.05, (1.0 - q * cot_alpha) * inv_n) - noise, // South
                a * (std::max)(0.05, (1.0 - p * cot_alpha) * inv_n) + noise, // East
                a * (std::max)(0.05, (1.0 + p * cot_alpha) * inv_n) - noise  // West
            };

            for (int k = 0; k < 4; ++k) {
                uint8_t* row = static_cast<uint8_t*>(bds[k].Scan0) +
                               static_cast<size_t>(y) * static_cast<size_t>(bds[k].Stride);
                const uint8_t gv = static_cast<uint8_t>(std::lround((std::clamp)(vals[k], 0.0, 255.0)));
                row[x * 4 + 0] = gv;
                row[x * 4 + 1] = gv;
                row[x * 4 + 2] = gv;
                row[x * 4 + 3] = 255;
            }
        }
    }

    bool all_saved = true;
    for (int k = 0; k < 4; ++k) {
        bmps[k]->UnlockBits(&bds[k]);
        std::wstring full = out_dir;
        if (full.back() != L'\\' && full.back() != L'/') full.push_back(L'\\');
        full += names[k];
        all_saved &= (bmps[k]->Save(full.c_str(), &pngClsid, nullptr) == Gdiplus::Ok);
        delete bmps[k];
    }

    if (local_gdi) Gdiplus::GdiplusShutdown(tok);
    return all_saved;
}

} // namespace sem
} // namespace m11
