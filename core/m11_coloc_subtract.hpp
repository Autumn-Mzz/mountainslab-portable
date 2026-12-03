#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WINDOWS_
#include <windows.h>
#endif
#include <objidl.h>
#ifdef hyper
#undef hyper
#endif
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "m11_compute_engine.hpp"
#include "m11_stitching_engine.hpp"

namespace m11::coloc {

struct ColocLayerData {
    bool active = false;
    bool wipe_mode = true;
    double wipe_x = 0.50;
    double alpha = 0.55;
    double shift_x_px = 0.0;
    double shift_y_px = 0.0;
    double rot_deg = 0.0;
    double scale = 1.0;
    int w = 0;
    int h = 0;
    std::vector<uint8_t> rgb; // w * h * 3
    double pearson_r = 0.0;
    std::wstring source_name;
};

struct SurfaceDiffResult {
    bool ok = false;
    mt::StudiableGrid aligned_b;
    mt::StudiableGrid diff_grid;
    double shift_x_px = 0.0;
    double shift_y_px = 0.0;
    double z_bias_um = 0.0;
    double wear_vol_um3 = 0.0;
    double deposit_vol_um3 = 0.0;
    double max_abs_um = 0.0;
    double rms_um = 0.0;
};

namespace detail {

inline void ensure_gdiplus_started() {
    static struct GdiplusGuard {
        ULONG_PTR token = 0;
        bool ok = false;
        GdiplusGuard() {
            Gdiplus::GdiplusStartupInput si;
            ok = (Gdiplus::GdiplusStartup(&token, &si, nullptr) == Gdiplus::Ok);
        }
        ~GdiplusGuard() {
            if (ok && token != 0) Gdiplus::GdiplusShutdown(token);
        }
    } s_guard;
    (void)s_guard;
}

inline bool get_encoder_clsid(const wchar_t* mime, CLSID& out_clsid) {
    UINT num = 0, sz = 0;
    Gdiplus::GetImageEncodersSize(&num, &sz);
    if (sz == 0) return false;
    std::vector<uint8_t> buf(sz);
    auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    if (Gdiplus::GetImageEncoders(num, sz, info) != Gdiplus::Ok) return false;
    for (UINT i = 0; i < num; ++i) {
        if (info[i].MimeType && std::wcscmp(info[i].MimeType, mime) == 0) {
            out_clsid = info[i].Clsid;
            return true;
        }
    }
    return false;
}

inline void rainbow_lut(double t, uint8_t& r, uint8_t& g, uint8_t& b) {
    static constexpr double stops[8][3] = {
        {0.00, 0.00, 0.05},
        {0.00, 0.16, 0.72},
        {0.00, 0.68, 0.90},
        {0.05, 0.78, 0.25},
        {0.96, 0.88, 0.08},
        {0.94, 0.24, 0.08},
        {0.92, 0.45, 0.78},
        {0.98, 0.98, 0.98}
    };
    const double u = (std::clamp)(t, 0.0, 1.0) * 7.0;
    const int i0 = (std::clamp)(static_cast<int>(std::floor(u)), 0, 6);
    const double f = u - i0;
    r = static_cast<uint8_t>(std::llround((stops[i0][0] * (1.0 - f) + stops[i0 + 1][0] * f) * 255.0));
    g = static_cast<uint8_t>(std::llround((stops[i0][1] * (1.0 - f) + stops[i0 + 1][1] * f) * 255.0));
    b = static_cast<uint8_t>(std::llround((stops[i0][2] * (1.0 - f) + stops[i0 + 1][2] * f) * 255.0));
}

inline double sample_luma_bilinear(const std::vector<uint8_t>& rgb, int w, int h, double fx, double fy) {
    const int x0 = (std::clamp)(static_cast<int>(std::floor(fx)), 0, w - 1);
    const int y0 = (std::clamp)(static_cast<int>(std::floor(fy)), 0, h - 1);
    const int x1 = (std::min)(w - 1, x0 + 1);
    const int y1 = (std::min)(h - 1, y0 + 1);
    const double tx = fx - x0;
    const double ty = fy - y0;
    auto lum = [&](int x, int y) -> double {
        const size_t i = (static_cast<size_t>(y) * w + x) * 3ULL;
        return 0.299 * rgb[i] + 0.587 * rgb[i + 1] + 0.114 * rgb[i + 2];
    };
    const double v00 = lum(x0, y0), v10 = lum(x1, y0);
    const double v01 = lum(x0, y1), v11 = lum(x1, y1);
    return (1.0 - ty) * ((1.0 - tx) * v00 + tx * v10) + ty * ((1.0 - tx) * v01 + tx * v11);
}

} // namespace detail

inline bool LoadColocRgbFromImageFile(const std::wstring& path, ColocLayerData& out) {
    if (path.empty()) return false;
    detail::ensure_gdiplus_started();
    Gdiplus::Bitmap bmp(path.c_str());
    if (bmp.GetLastStatus() != Gdiplus::Ok) return false;
    const UINT uw = bmp.GetWidth();
    const UINT uh = bmp.GetHeight();
    if (uw < 2 || uh < 2 || uw > 8192 || uh > 8192) return false;

    Gdiplus::BitmapData bd{};
    Gdiplus::Rect rc(0, 0, static_cast<INT>(uw), static_cast<INT>(uh));
    if (bmp.LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat24bppRGB, &bd) != Gdiplus::Ok) {
        return false;
    }

    out.w = static_cast<int>(uw);
    out.h = static_cast<int>(uh);
    out.rgb.resize(static_cast<size_t>(uw) * uh * 3ULL);
    const uint8_t* src_base = static_cast<const uint8_t*>(bd.Scan0);
    for (UINT y = 0; y < uh; ++y) {
        const uint8_t* row = (bd.Stride >= 0)
            ? (src_base + static_cast<size_t>(y) * static_cast<size_t>(bd.Stride))
            : (src_base + static_cast<size_t>(uh - 1 - y) * static_cast<size_t>(-bd.Stride));
        for (UINT x = 0; x < uw; ++x) {
            const size_t dst_i = (static_cast<size_t>(y) * uw + x) * 3ULL;
            out.rgb[dst_i + 0] = row[x * 3u + 2u];
            out.rgb[dst_i + 1] = row[x * 3u + 1u];
            out.rgb[dst_i + 2] = row[x * 3u + 0u];
        }
    }
    bmp.UnlockBits(&bd);
    out.active = true;
    out.source_name = mt::filename_of(path);
    return true;
}

inline bool LoadColocFromSurfaceFile(const std::wstring& path, ColocLayerData& out) {
    mt::CppRefDll dummy;
    mt::StudiableGrid g;
    if (!mt::load_file_native(path, dummy, g) || g.nx < 2 || g.ny < 2) return false;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : g.z_um) {
        if (std::isfinite(v)) {
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
    const double span = (std::max)(zmax - zmin, 1e-9);
    out.w = g.nx;
    out.h = g.ny;
    out.rgb.resize(static_cast<size_t>(g.nx) * g.ny * 3ULL);
    for (size_t i = 0; i < g.z_um.size(); ++i) {
        const double v = g.z_um[i];
        const double t = std::isfinite(v) ? ((v - zmin) / span) : 0.0;
        detail::rainbow_lut(t, out.rgb[i * 3ULL + 0], out.rgb[i * 3ULL + 1], out.rgb[i * 3ULL + 2]);
    }
    out.active = true;
    out.source_name = mt::filename_of(path);
    return true;
}

inline void SampleAlignedColocRgb(
    const ColocLayerData& layer,
    double u, double v,
    uint8_t& r, uint8_t& g, uint8_t& b
) {
    r = g = b = 0;
    if (layer.w < 2 || layer.h < 2 || layer.rgb.size() < static_cast<size_t>(layer.w) * layer.h * 3ULL) return;
    const double sc = (std::clamp)(layer.scale, 0.1, 10.0);
    const double rad = layer.rot_deg * (mt::kPi / 180.0);
    const double ca = std::cos(rad), sa = std::sin(rad);
    const double cx = 0.5 * (layer.w - 1);
    const double cy = 0.5 * (layer.h - 1);
    const double du = (u - 0.5) * (layer.w - 1);
    const double dv = (v - 0.5) * (layer.h - 1);
    const double fx = (std::clamp)(cx + (ca * du + sa * dv) / sc + layer.shift_x_px, 0.0, static_cast<double>(layer.w - 1));
    const double fy = (std::clamp)(cy + (-sa * du + ca * dv) / sc + layer.shift_y_px, 0.0, static_cast<double>(layer.h - 1));

    const int x0 = (std::clamp)(static_cast<int>(std::floor(fx)), 0, layer.w - 1);
    const int y0 = (std::clamp)(static_cast<int>(std::floor(fy)), 0, layer.h - 1);
    const int x1 = (std::min)(layer.w - 1, x0 + 1);
    const int y1 = (std::min)(layer.h - 1, y0 + 1);
    const double tx = fx - x0, ty = fy - y0;
    const size_t i00 = (static_cast<size_t>(y0) * layer.w + x0) * 3ULL;
    const size_t i10 = (static_cast<size_t>(y0) * layer.w + x1) * 3ULL;
    const size_t i01 = (static_cast<size_t>(y1) * layer.w + x0) * 3ULL;
    const size_t i11 = (static_cast<size_t>(y1) * layer.w + x1) * 3ULL;

    auto lerp_ch = [&](int c) -> uint8_t {
        const double val = (1.0 - ty) * ((1.0 - tx) * layer.rgb[i00 + c] + tx * layer.rgb[i10 + c])
                         + ty * ((1.0 - tx) * layer.rgb[i01 + c] + tx * layer.rgb[i11 + c]);
        return static_cast<uint8_t>((std::clamp)(static_cast<int>(std::llround(val)), 0, 255));
    };
    r = lerp_ch(0);
    g = lerp_ch(1);
    b = lerp_ch(2);
}

inline bool AutoRegisterColocEdgeNCC(const mt::StudiableGrid& topo, ColocLayerData& layer) {
    if (topo.empty() || topo.ny <= 1 || layer.w < 4 || layer.h < 4 || layer.rgb.empty()) return false;

    const int nw = (std::min)(128, (std::min)(topo.nx, layer.w));
    const int nh = (std::min)(128, (std::min)(topo.ny, layer.h));
    std::vector<double> t_grad(static_cast<size_t>(nw) * nh, 0.0);
    std::vector<double> c_grad(static_cast<size_t>(nw) * nh, 0.0);
    std::vector<double> t_h(static_cast<size_t>(nw) * nh, 0.0);
    std::vector<double> c_l(static_cast<size_t>(nw) * nh, 0.0);

    for (int y = 0; y < nh; ++y) {
        const double v = static_cast<double>(y) / (std::max)(1, nh - 1);
        const double fy_t = v * (topo.ny - 1);
        const double fy_c = v * (layer.h - 1);
        for (int x = 0; x < nw; ++x) {
            const double u = static_cast<double>(x) / (std::max)(1, nw - 1);
            const double fx_t = u * (topo.nx - 1);
            const double fx_c = u * (layer.w - 1);
            const double z = mt::sample_bilinear(topo.z_um, topo.nx, topo.ny, fx_t, fy_t);
            t_h[static_cast<size_t>(y) * nw + x] = std::isfinite(z) ? z : 0.0;
            c_l[static_cast<size_t>(y) * nw + x] = detail::sample_luma_bilinear(layer.rgb, layer.w, layer.h, fx_c, fy_c);
        }
    }

    double mtg = 0.0, mcg = 0.0;
    for (int y = 1; y < nh - 1; ++y) {
        for (int x = 1; x < nw - 1; ++x) {
            const size_t i = static_cast<size_t>(y) * nw + x;
            const double gxt = t_h[i + 1] - t_h[i - 1];
            const double gyt = t_h[i + nw] - t_h[i - nw];
            const double gxc = c_l[i + 1] - c_l[i - 1];
            const double gyc = c_l[i + nw] - c_l[i - nw];
            t_grad[i] = std::hypot(gxt, gyt);
            c_grad[i] = std::hypot(gxc, gyc);
            mtg += t_grad[i];
            mcg += c_grad[i];
        }
    }
    const double inv_n = 1.0 / static_cast<double>((std::max)(1, nw * nh));
    mtg *= inv_n;
    mcg *= inv_n;

    size_t px = 1, py = 1;
    while (px < static_cast<size_t>(nw)) px <<= 1;
    while (py < static_cast<size_t>(nh)) py <<= 1;

    std::vector<std::complex<double>> ft(px * py, std::complex<double>(0.0, 0.0));
    std::vector<std::complex<double>> fc(px * py, std::complex<double>(0.0, 0.0));
    for (int y = 0; y < nh; ++y) {
        for (int x = 0; x < nw; ++x) {
            const size_t i = static_cast<size_t>(y) * nw + x;
            ft[static_cast<size_t>(y) * px + x] = std::complex<double>(t_grad[i] - mtg, 0.0);
            fc[static_cast<size_t>(y) * px + x] = std::complex<double>(c_grad[i] - mcg, 0.0);
        }
    }
    m11::stitch::detail::fft_2d_complex(ft, px, py, false);
    m11::stitch::detail::fft_2d_complex(fc, px, py, false);

    // Cross-correlation: fc * conj(ft) peaks at +shift where c(x + shift) ~= t(x)
    std::vector<std::complex<double>> corr(px * py);
    for (size_t i = 0; i < px * py; ++i) {
        const std::complex<double> p = fc[i] * std::conj(ft[i]);
        const double mag = std::abs(p);
        corr[i] = (mag > 1e-12) ? (p / mag) : std::complex<double>(0.0, 0.0);
    }
    m11::stitch::detail::fft_2d_complex(corr, px, py, true);

    const int max_s = (std::max)(4, (std::min)(nw, nh) / 3);
    size_t bx = 0, by = 0;
    double bv = -1e30;
    for (size_t ky = 0; ky < py; ++ky) {
        const int sy = (ky <= py / 2) ? static_cast<int>(ky) : static_cast<int>(ky) - static_cast<int>(py);
        if (std::abs(sy) > max_s) continue;
        for (size_t kx = 0; kx < px; ++kx) {
            const int sx = (kx <= px / 2) ? static_cast<int>(kx) : static_cast<int>(kx) - static_cast<int>(px);
            if (std::abs(sx) > max_s) continue;
            if (corr[ky * px + kx].real() > bv) {
                bv = corr[ky * px + kx].real();
                bx = kx;
                by = ky;
            }
        }
    }

    auto at = [&](int dx_i, int dy_i) -> double {
        const size_t kx = (bx + static_cast<size_t>(dx_i) + px) % px;
        const size_t ky = (by + static_cast<size_t>(dy_i) + py) % py;
        return corr[ky * px + kx].real();
    };
    const double vc = at(0, 0);
    const double vxm = at(-1, 0), vxp = at(1, 0);
    const double vym = at(0, -1), vyp = at(0, 1);
    double sub_x = 0.0, sub_y = 0.0;
    if (vc > 0.0) {
        if (vxp >= vxm && vxp > 0.0) sub_x = (std::clamp)(vxp / (vc + vxp), -0.5, 0.5);
        else if (vxm > vxp && vxm > 0.0) sub_x = -(std::clamp)(vxm / (vc + vxm), -0.5, 0.5);
        if (vyp >= vym && vyp > 0.0) sub_y = (std::clamp)(vyp / (vc + vyp), -0.5, 0.5);
        else if (vym > vyp && vym > 0.0) sub_y = -(std::clamp)(vym / (vc + vym), -0.5, 0.5);
    }

    const double dsx = (bx <= px / 2) ? static_cast<double>(bx) : (static_cast<double>(bx) - static_cast<double>(px));
    const double dsy = (by <= py / 2) ? static_cast<double>(by) : (static_cast<double>(by) - static_cast<double>(py));
    layer.shift_x_px = (dsx + sub_x) * (static_cast<double>(layer.w - 1) / (std::max)(1, nw - 1));
    layer.shift_y_px = (dsy + sub_y) * (static_cast<double>(layer.h - 1) / (std::max)(1, nh - 1));

    // Compute Pearson r between aligned RGB luminance and topography height
    std::vector<double> zs, ls;
    zs.reserve(static_cast<size_t>(nw) * nh);
    ls.reserve(static_cast<size_t>(nw) * nh);
    double mz = 0.0, ml = 0.0;
    for (int y = 0; y < nh; ++y) {
        const double v = static_cast<double>(y) / (std::max)(1, nh - 1);
        const double fy_t = v * (topo.ny - 1);
        for (int x = 0; x < nw; ++x) {
            const double u = static_cast<double>(x) / (std::max)(1, nw - 1);
            const double fx_t = u * (topo.nx - 1);
            const double z = mt::sample_bilinear(topo.z_um, topo.nx, topo.ny, fx_t, fy_t);
            if (!std::isfinite(z)) continue;
            uint8_t r = 0, g = 0, b = 0;
            SampleAlignedColocRgb(layer, u, v, r, g, b);
            const double lum = 0.299 * r + 0.587 * g + 0.114 * b;
            zs.push_back(z);
            ls.push_back(lum);
            mz += z;
            ml += lum;
        }
    }
    if (zs.size() >= 16) {
        mz /= static_cast<double>(zs.size());
        ml /= static_cast<double>(ls.size());
        double sxx = 0.0, syy = 0.0, sxy = 0.0;
        for (size_t i = 0; i < zs.size(); ++i) {
            const double dz = zs[i] - mz;
            const double dl = ls[i] - ml;
            sxx += dz * dz;
            syy += dl * dl;
            sxy += dz * dl;
        }
        const double den = std::sqrt(sxx * syy);
        layer.pearson_r = (den > 1e-12) ? (std::clamp)(sxy / den, -1.0, 1.0) : 0.0;
    } else {
        layer.pearson_r = 0.0;
    }
    return true;
}

inline bool GenerateOpticalColocSamplePng(const mt::StudiableGrid& topo, const std::wstring& outPngPath) {
    if (topo.empty() || outPngPath.empty()) return false;
    detail::ensure_gdiplus_started();
    CLSID png_clsid{};
    if (!detail::get_encoder_clsid(L"image/png", png_clsid)) return false;

    const int w = 256, h = 256;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : topo.z_um) {
        if (std::isfinite(v)) {
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
    const double span = (std::max)(zmax - zmin, 1e-9);

    Gdiplus::Bitmap bmp(w, h, PixelFormat24bppRGB);
    Gdiplus::BitmapData bd{};
    Gdiplus::Rect rc(0, 0, w, h);
    if (bmp.LockBits(&rc, Gdiplus::ImageLockModeWrite, PixelFormat24bppRGB, &bd) != Gdiplus::Ok) {
        return false;
    }

    uint8_t* dst_base = static_cast<uint8_t*>(bd.Scan0);
    // Lateral offset (+3, -2) px so AutoRegisterColocEdgeNCC recovers ~(+3, -2)
    for (int y = 0; y < h; ++y) {
        uint8_t* row = dst_base + static_cast<size_t>(y) * static_cast<size_t>(bd.Stride);
        const double fy = (static_cast<double>(y + 2) / (h - 1)) * (topo.ny - 1);
        for (int x = 0; x < w; ++x) {
            const double fx = (static_cast<double>(x - 3) / (w - 1)) * (topo.nx - 1);
            const double z = mt::sample_bilinear(
                topo.z_um, topo.nx, topo.ny,
                (std::clamp)(fx, 0.0, static_cast<double>(topo.nx - 1)),
                (std::clamp)(fy, 0.0, static_cast<double>(topo.ny - 1))
            );
            const double t = std::isfinite(z) ? (std::clamp)((z - zmin) / span, 0.0, 1.0) : 0.0;
            // Realistic golden-oxide plateau vs deep-blue etched groove optical contrast
            const double grain = 0.94 + 0.06 * std::sin(x * 0.45 + y * 0.25);
            const double rr = (28.0 + 212.0 * std::pow(t, 1.25)) * grain;
            const double gg = (48.0 + 165.0 * std::pow(t, 1.15)) * grain;
            const double bb = (145.0 - 75.0 * t) * grain;
            row[x * 3 + 2] = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::llround(rr)), 0, 255));
            row[x * 3 + 1] = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::llround(gg)), 0, 255));
            row[x * 3 + 0] = static_cast<uint8_t>((std::clamp)(static_cast<int>(std::llround(bb)), 0, 255));
        }
    }
    bmp.UnlockBits(&bd);
    return bmp.Save(outPngPath.c_str(), &png_clsid, nullptr) == Gdiplus::Ok;
}

inline SurfaceDiffResult ComputeSurfaceSubtraction(
    const mt::StudiableGrid& surfA,
    const mt::StudiableGrid& surfB,
    bool autoAlignXY,
    bool levelBias
) {
    SurfaceDiffResult res;
    if (surfA.empty() || surfB.empty() || surfA.nx < 4 || surfA.ny < 2 || surfB.nx < 4 || surfB.ny < 2) {
        return res;
    }

    double sx_px = 0.0, sy_px = 0.0;
    if (autoAlignXY) {
        const int pw = (std::min)(surfA.nx, surfB.nx);
        const int ph = (std::min)(surfA.ny, surfB.ny);
        double ncc = 0.0;
        m11::stitch::detail::phase_correlate_strips(surfA, 0, 0, surfB, 0, 0, pw, ph, sx_px, sy_px, ncc);
    }
    res.shift_x_px = sx_px;
    res.shift_y_px = sy_px;

    // Resample surfB aligned onto surfA's grid: B_aligned(x, y) = B(x - sx_px, y - sy_px)
    res.aligned_b = surfA;
    res.aligned_b.name = surfB.name.empty() ? L"Aligned_B" : (surfB.name + L" (Aligned)");
    res.aligned_b.z_um.assign(static_cast<size_t>(surfA.nx) * surfA.ny, std::numeric_limits<double>::quiet_NaN());

    std::vector<double> deltas;
    deltas.reserve(static_cast<size_t>(surfA.nx) * surfA.ny);
    const double scale_x = static_cast<double>(surfB.nx - 1) / (std::max)(1, surfA.nx - 1);
    const double scale_y = static_cast<double>(surfB.ny - 1) / (std::max)(1, surfA.ny - 1);

    for (int y = 0; y < surfA.ny; ++y) {
        const double by = (static_cast<double>(y) - sy_px) * scale_y;
        for (int x = 0; x < surfA.nx; ++x) {
            const double bx = (static_cast<double>(x) - sx_px) * scale_x;
            const size_t idx = static_cast<size_t>(y) * surfA.nx + x;
            const double za = surfA.z_um[idx];
            if (!std::isfinite(za) || bx < 0.0 || bx > static_cast<double>(surfB.nx - 1) ||
                by < 0.0 || by > static_cast<double>(surfB.ny - 1)) {
                continue;
            }
            const double zb = mt::sample_bilinear(surfB.z_um, surfB.nx, surfB.ny, bx, by);
            if (!std::isfinite(zb)) continue;
            res.aligned_b.z_um[idx] = zb;
            deltas.push_back(za - zb);
        }
    }

    if (deltas.empty()) return res;

    // Use median delta as robust Z bias so localized wear craters don't skew bias
    if (levelBias) {
        std::nth_element(deltas.begin(), deltas.begin() + static_cast<ptrdiff_t>(deltas.size() / 2), deltas.end());
        res.z_bias_um = deltas[deltas.size() / 2];
    } else {
        res.z_bias_um = 0.0;
    }

    res.diff_grid = surfA;
    res.diff_grid.name = L"\u0394Z (A - B)";
    res.diff_grid.z_um.assign(static_cast<size_t>(surfA.nx) * surfA.ny, std::numeric_limits<double>::quiet_NaN());

    const double cell_area = (std::max)(surfA.dx_um, 1e-9) * (std::max)(surfA.dy_um, 1e-9);
    double sum_sq = 0.0;
    size_t valid_n = 0;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();

    for (size_t i = 0; i < res.diff_grid.z_um.size(); ++i) {
        const double za = surfA.z_um[i];
        const double zb = res.aligned_b.z_um[i];
        if (!std::isfinite(za) || !std::isfinite(zb)) continue;
        const double dz = za - (zb + res.z_bias_um);
        res.diff_grid.z_um[i] = dz;
        if (dz > 0.0) res.wear_vol_um3 += dz * cell_area;
        else res.deposit_vol_um3 += (-dz) * cell_area;
        const double adz = std::abs(dz);
        if (adz > res.max_abs_um) res.max_abs_um = adz;
        sum_sq += dz * dz;
        ++valid_n;
        if (dz < zmin) zmin = dz;
        if (dz > zmax) zmax = dz;
    }
    res.rms_um = (valid_n > 0) ? std::sqrt(sum_sq / static_cast<double>(valid_n)) : 0.0;
    if (std::isfinite(zmin)) {
        res.diff_grid.raw_z_min_um = zmin;
        res.diff_grid.raw_z_max_um = zmax;
        res.diff_grid.raw_z_span_um = zmax - zmin;
        res.diff_grid.has_raw_z_bounds = true;
    }
    res.ok = (valid_n > 0);
    return res;
}

inline bool GenerateWearSampleSur(const mt::StudiableGrid& baseSurf, const std::wstring& outSurPath) {
    if (baseSurf.empty() || baseSurf.nx < 16 || baseSurf.ny < 16 || outSurPath.empty()) return false;
    mt::StudiableGrid wear = baseSurf;
    wear.name = L"StepHeight_AfterWear";
    const double cx = 0.56 * (wear.nx - 1);
    const double cy = 0.44 * (wear.ny - 1);
    const double sig_x = (std::max)(6.0, 0.09 * wear.nx);
    const double sig_y = (std::max)(6.0, 0.11 * wear.ny);

    // Shift by (+4.0, -3.0) px relative to baseSurf, add +1.5 um Z bias & 12 um wear crater
    for (int y = 0; y < wear.ny; ++y) {
        const double sy = (std::clamp)(static_cast<double>(y) + 3.0, 0.0, static_cast<double>(baseSurf.ny - 1));
        for (int x = 0; x < wear.nx; ++x) {
            const double sx = (std::clamp)(static_cast<double>(x) - 4.0, 0.0, static_cast<double>(baseSurf.nx - 1));
            const double zb = mt::sample_bilinear(baseSurf.z_um, baseSurf.nx, baseSurf.ny, sx, sy);
            const size_t idx = static_cast<size_t>(y) * wear.nx + x;
            if (!std::isfinite(zb)) {
                wear.z_um[idx] = zb;
                continue;
            }
            const double dx_c = (static_cast<double>(x) - cx) / sig_x;
            const double dy_c = (static_cast<double>(y) - cy) / sig_y;
            const double r2 = dx_c * dx_c + dy_c * dy_c;
            const double crater = 12.0 * std::exp(-0.5 * r2);
            wear.z_um[idx] = zb + 1.5 - crater;
        }
    }
    return mt::save_sur_native(outSurPath, wear);
}

} // namespace m11::coloc
