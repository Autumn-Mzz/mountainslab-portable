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
#include <shlobj.h>
#pragma comment(lib, "shell32.lib")

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

namespace m11 {
namespace font_pool {
enum class FamilyId : int;
inline const Gdiplus::Font& GetCachedFont(FamilyId fam, float pt_size, int style);
} // namespace font_pool
} // namespace m11

namespace m11 {
namespace lut {

struct ColorStopNode {
    double pos = 0.5;
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
};

enum ColorbarHandle : int {
    kHandleNone     = -1,
    kHandleStop0    = 0,
    kHandleStop1    = 1,
    kHandleStop2    = 2,
    kHandleStop3    = 3,
    kHandleStop4    = 4,
    kHandleStop5    = 5,
    kHandleStop6    = 6,
    kHandleMidpoint = 7,
    kHandleClipHi   = 8,
    kHandleClipLo   = 9
};

inline constexpr int kPaletteCount = 8;

inline const wchar_t* GetPaletteName(int pal, bool english = false) {
    switch (pal) {
        case 1: return english ? L"Viridis"            : L"Viridis (等感知)";
        case 2: return english ? L"Copper"             : L"Copper (金属古铜)";
        case 3: return english ? L"Grayscale"          : L"Grayscale (标准灰度)";
        case 4: return english ? L"AFM Gold / Bronze"  : L"AFM Gold (探针金棕)";
        case 5: return english ? L"Thermal Iron / Inferno" : L"Thermal Iron (热铁红焰)";
        case 6: return english ? L"Turbo Spectrum"     : L"Turbo (高对比光谱)";
        case 7: return english ? L"Cool-Warm Diverging" : L"Cool-Warm (蓝白红双极)";
        case 0:
        default: return english ? L"Rainbow"           : L"Rainbow (经典彩虹)";
    }
}

namespace detail {

constexpr double kPi = 3.14159265358979323846;

template <size_t N>
inline void eval_knot_ramp(const double (&kt)[N], const uint8_t (&kc)[N][3], double t, uint8_t& r, uint8_t& g, uint8_t& b) {
    t = (std::clamp)(t, 0.0, 1.0);
    for (size_t i = 0; i + 1 < N; ++i) {
        if (t <= kt[i + 1] || i + 2 == N) {
            const double u = (t - kt[i]) / (std::max)(1e-9, kt[i + 1] - kt[i]);
            r = static_cast<uint8_t>(std::lround(kc[i][0] + (kc[i + 1][0] - kc[i][0]) * u));
            g = static_cast<uint8_t>(std::lround(kc[i][1] + (kc[i + 1][1] - kc[i][1]) * u));
            b = static_cast<uint8_t>(std::lround(kc[i][2] + (kc[i + 1][2] - kc[i][2]) * u));
            return;
        }
    }
    r = kc[N - 1][0]; g = kc[N - 1][1]; b = kc[N - 1][2];
}

} // namespace detail

inline void eval_palette_lut_01(int pal, double t, uint8_t& r, uint8_t& g, uint8_t& b) {
    t = (std::clamp)(t, 0.0, 1.0);
    if (pal == 3) {
        const uint8_t v = static_cast<uint8_t>(std::lround(t * 255.0));
        r = g = b = v;
        return;
    }
    if (pal == 2) {
        r = static_cast<uint8_t>(std::lround((std::min)(255.0, t * 320.0)));
        g = static_cast<uint8_t>(std::lround(t * 195.0));
        b = static_cast<uint8_t>(std::lround(t * 125.0));
        return;
    }
    if (pal == 1) {
        r = static_cast<uint8_t>(std::lround(255.0 * (std::clamp)(1.4 * t - 0.35, 0.0, 1.0)));
        g = static_cast<uint8_t>(std::lround(255.0 * std::sin(t * detail::kPi * 0.85)));
        b = static_cast<uint8_t>(std::lround(255.0 * (0.35 + 0.55 * std::sin((1.0 - t) * detail::kPi))));
        return;
    }
    if (pal == 4) {
        // AFM Gold / Bronze: dark espresso -> warm bronze -> bright gold -> cream white
        static constexpr double kT4[7] = {0.0, 0.18, 0.38, 0.58, 0.78, 0.90, 1.0};
        static constexpr uint8_t kC4[7][3] = {
            { 18,   8,   2},
            { 74,  34,   8},
            {148,  76,  14},
            {212, 134,  24},
            {248, 196,  68},
            {255, 234, 152},
            {255, 252, 232}
        };
        detail::eval_knot_ramp(kT4, kC4, t, r, g, b);
        return;
    }
    if (pal == 5) {
        // Thermal Iron / Inferno: black -> deep purple -> crimson -> orange -> bright yellow-white
        static constexpr double kT5[7] = {0.0, 0.18, 0.36, 0.54, 0.72, 0.88, 1.0};
        static constexpr uint8_t kC5[7][3] = {
            {  0,   0,   4},
            { 56,  12,  92},
            {148,  24,  96},
            {212,  54,  52},
            {246, 126,  18},
            {252, 206,  68},
            {255, 252, 214}
        };
        detail::eval_knot_ramp(kT5, kC5, t, r, g, b);
        return;
    }
    if (pal == 6) {
        // Turbo Spectrum: deep indigo -> azure -> emerald -> amber -> brick red
        static constexpr double kT6[7] = {0.0, 0.18, 0.36, 0.52, 0.68, 0.84, 1.0};
        static constexpr uint8_t kC6[7][3] = {
            { 48,  18,  59},
            { 46,  98, 224},
            { 28, 182, 226},
            { 46, 218, 122},
            {224, 208,  44},
            {244, 118,  28},
            {178,  28,  20}
        };
        detail::eval_knot_ramp(kT6, kC6, t, r, g, b);
        return;
    }
    if (pal == 7) {
        // Cool-Warm Diverging: cobalt blue -> crisp white midpoint -> carmine red
        static constexpr double kT7[5] = {0.0, 0.25, 0.50, 0.75, 1.0};
        static constexpr uint8_t kC7[5][3] = {
            { 26,  66, 182},
            {112, 162, 238},
            {246, 247, 250},
            {236, 128, 108},
            {180,  24,  42}
        };
        detail::eval_knot_ramp(kT7, kC7, t, r, g, b);
        return;
    }
    // Canonical 9-knot rainbow (pal == 0)
    static constexpr double kT0[9] = {0.0, 0.11, 0.29, 0.38, 0.48, 0.58, 0.76, 0.86, 1.0};
    static constexpr uint8_t kC0[9][3] = {
        {  0,   0,   0},
        {  0,  24, 255},
        {  0, 232, 255},
        {  0, 228,  96},
        {186, 252,   0},
        {255, 240,   0},
        {255,  54,   0},
        {255, 182, 188},
        {255, 255, 255}
    };
    detail::eval_knot_ramp(kT0, kC0, t, r, g, b);
}

namespace detail {

inline void eval_canonical_palette(int pal, double t, uint8_t& r, uint8_t& g, uint8_t& b) {
    eval_palette_lut_01(pal, t, r, g, b);
}

inline double nice_step_lut(double range, int target_ticks) {
    if (!std::isfinite(range) || range <= 0.0) return 1.0;
    const double raw = range / static_cast<double>((std::max)(1, target_ticks));
    const double mag = std::pow(10.0, std::floor(std::log10(raw)));
    const double norm = raw / mag;
    double nice = 1.0;
    if (norm >= 7.5) nice = 10.0;
    else if (norm >= 3.5) nice = 5.0;
    else if (norm >= 1.5) nice = 2.0;
    return nice * mag;
}

inline std::wstring fmt_tick_lut(double v, double step) {
    if (!std::isfinite(v)) return L"0";
    const double av = std::abs(v);
    if (av < 1e-9 || (step > 0.0 && av < step * 1e-6)) return L"0";
    wchar_t buf[48]{};
    if (av >= 1e6) {
        std::swprintf(buf, 48, L"%.2e", v);
    } else if (step >= 1.0 && std::abs(v - std::round(v)) < 1e-6) {
        std::swprintf(buf, 48, L"%lld", static_cast<long long>(std::llround(v)));
    } else if (step >= 0.1) {
        std::swprintf(buf, 48, L"%.1f", v);
    } else if (step >= 0.01) {
        std::swprintf(buf, 48, L"%.2f", v);
    } else {
        std::swprintf(buf, 48, L"%.3f", v);
    }
    return buf;
}

} // namespace detail

struct InteractiveColorbarState {
    double clip_lo = 0.0;
    double clip_hi = 1.0;
    double midpoint = 0.50;
    bool custom_active = false;
    int synced_palette_idx = 0;
    uint8_t end_lo_rgb[3] = {0, 0, 0};
    uint8_t end_hi_rgb[3] = {255, 255, 255};
    std::array<ColorStopNode, 7> stops{};

    InteractiveColorbarState() { reset_for_palette(0); }

    void reset_for_palette(int pal) {
        const int eff_pal = (pal >= 0 && pal < kPaletteCount) ? pal : 0;
        clip_lo = 0.0;
        clip_hi = 1.0;
        midpoint = 0.50;
        custom_active = false;
        synced_palette_idx = eff_pal;

        if (eff_pal == 0) {
            end_lo_rgb[0] = 0;   end_lo_rgb[1] = 0;   end_lo_rgb[2] = 0;
            end_hi_rgb[0] = 255; end_hi_rgb[1] = 255; end_hi_rgb[2] = 255;
            stops = {{
                {0.11,   0,  24, 255},
                {0.29,   0, 232, 255},
                {0.38,   0, 228,  96},
                {0.48, 186, 252,   0},
                {0.58, 255, 240,   0},
                {0.76, 255,  54,   0},
                {0.86, 255, 182, 188}
            }};
            return;
        }

        static constexpr double kPosClassic[7] = {0.11, 0.29, 0.38, 0.48, 0.58, 0.76, 0.86};
        static constexpr double kPosExtended[7] = {0.14, 0.28, 0.42, 0.50, 0.62, 0.76, 0.88};
        const double* pos_arr = (eff_pal >= 4) ? kPosExtended : kPosClassic;
        eval_palette_lut_01(eff_pal, 0.0, end_lo_rgb[0], end_lo_rgb[1], end_lo_rgb[2]);
        eval_palette_lut_01(eff_pal, 1.0, end_hi_rgb[0], end_hi_rgb[1], end_hi_rgb[2]);
        for (int k = 0; k < 7; ++k) {
            uint8_t r = 0, g = 0, b = 0;
            eval_palette_lut_01(eff_pal, pos_arr[k], r, g, b);
            stops[static_cast<size_t>(k)] = {pos_arr[k], r, g, b};
        }
    }

    void ensure_synced_palette(int pal) {
        const int eff_pal = (pal >= 0 && pal < kPaletteCount) ? pal : 0;
        if (!custom_active && synced_palette_idx != eff_pal) {
            reset_for_palette(eff_pal);
        }
    }
};

inline void BuildLut256(
    const InteractiveColorbarState& st_in,
    int palette_idx,
    bool pal_invert,
    std::array<uint32_t, 256>& out_argb
) {
    InteractiveColorbarState cb = st_in;
    cb.ensure_synced_palette(palette_idx);

    const double lo = (std::clamp)(cb.clip_lo, 0.0, 0.96);
    const double hi = (std::clamp)(cb.clip_hi, lo + 0.04, 1.0);
    const double mid = (std::clamp)(cb.midpoint, 0.05, 0.95);
    const double gamma = std::log(0.5) / std::log(mid);

    double kp[9]{};
    uint8_t kc[9][3]{};
    kp[0] = 0.0;
    kc[0][0] = cb.end_lo_rgb[0]; kc[0][1] = cb.end_lo_rgb[1]; kc[0][2] = cb.end_lo_rgb[2];
    for (int k = 0; k < 7; ++k) {
        const double p = (std::clamp)(cb.stops[static_cast<size_t>(k)].pos, 0.005, 0.995);
        kp[k + 1] = (std::min)(0.995, (std::max)(kp[k] + 1e-4, p));
        kc[k + 1][0] = cb.stops[static_cast<size_t>(k)].r;
        kc[k + 1][1] = cb.stops[static_cast<size_t>(k)].g;
        kc[k + 1][2] = cb.stops[static_cast<size_t>(k)].b;
    }
    kp[8] = 1.0;
    kc[8][0] = cb.end_hi_rgb[0]; kc[8][1] = cb.end_hi_rgb[1]; kc[8][2] = cb.end_hi_rgb[2];

    for (int i = 0; i < 256; ++i) {
        const double h = static_cast<double>(i) / 255.0;
        const double u = (h <= lo) ? 0.0 : (h >= hi ? 1.0 : (h - lo) / (hi - lo));
        double t_p = (u <= 0.0) ? 0.0 : (u >= 1.0 ? 1.0 : std::pow(u, gamma));
        if (pal_invert) t_p = 1.0 - t_p;

        uint8_t r = kc[8][0], g = kc[8][1], b = kc[8][2];
        if (!cb.custom_active) {
            eval_palette_lut_01(cb.synced_palette_idx, t_p, r, g, b);
        } else {
            for (int k = 0; k < 8; ++k) {
                if (t_p <= kp[k + 1] || k == 7) {
                    const double span_k = (std::max)(1e-9, kp[k + 1] - kp[k]);
                    const double frac = (std::clamp)((t_p - kp[k]) / span_k, 0.0, 1.0);
                    r = static_cast<uint8_t>(std::lround(kc[k][0] + (kc[k + 1][0] - kc[k][0]) * frac));
                    g = static_cast<uint8_t>(std::lround(kc[k][1] + (kc[k + 1][1] - kc[k][1]) * frac));
                    b = static_cast<uint8_t>(std::lround(kc[k][2] + (kc[k + 1][2] - kc[k][2]) * frac));
                    break;
                }
            }
        }
        out_argb[static_cast<size_t>(i)] =
            0xFF000000u |
            (static_cast<uint32_t>(r) << 16) |
            (static_cast<uint32_t>(g) << 8) |
            static_cast<uint32_t>(b);
    }
}

inline void SampleLut256(const uint32_t* lut, double norm_t, uint8_t& r, uint8_t& g, uint8_t& b) {
    if (!lut) {
        uint8_t v = static_cast<uint8_t>(std::lround((std::clamp)(norm_t, 0.0, 1.0) * 255.0));
        r = g = b = v;
        return;
    }
    const double t = (std::clamp)(norm_t, 0.0, 1.0) * 255.0;
    const int i0 = (std::min)(255, static_cast<int>(std::floor(t)));
    const int i1 = (std::min)(255, i0 + 1);
    const double f = t - static_cast<double>(i0);
    const uint32_t c0 = lut[i0];
    const uint32_t c1 = lut[i1];
    const double r0 = static_cast<double>((c0 >> 16) & 0xFFu);
    const double g0 = static_cast<double>((c0 >> 8) & 0xFFu);
    const double b0 = static_cast<double>(c0 & 0xFFu);
    const double r1 = static_cast<double>((c1 >> 16) & 0xFFu);
    const double g1 = static_cast<double>((c1 >> 8) & 0xFFu);
    const double b1 = static_cast<double>(c1 & 0xFFu);
    r = static_cast<uint8_t>(std::lround(r0 + (r1 - r0) * f));
    g = static_cast<uint8_t>(std::lround(g0 + (g1 - g0) * f));
    b = static_cast<uint8_t>(std::lround(b0 + (b1 - b0) * f));
}

inline void SampleLut256(const std::array<uint32_t, 256>& lut, double norm_t, uint8_t& r, uint8_t& g, uint8_t& b) {
    SampleLut256(lut.data(), norm_t, r, g, b);
}

inline void ComputeHandlePositions(
    const RECT& barRc,
    const InteractiveColorbarState& cb_in,
    int palette_idx,
    float& out_y_lo,
    float& out_y_hi,
    float& out_y_mid,
    float out_y_stops[7]
) {
    InteractiveColorbarState cb = cb_in;
    cb.ensure_synced_palette(palette_idx);

    const double lo = (std::clamp)(cb.clip_lo, 0.0, 0.96);
    const double hi = (std::clamp)(cb.clip_hi, lo + 0.04, 1.0);
    const double mid = (std::clamp)(cb.midpoint, 0.05, 0.95);
    const double gamma = std::log(0.5) / std::log(mid);

    const float top = static_cast<float>(barRc.top);
    const float bh = static_cast<float>((std::max)(1L, barRc.bottom - barRc.top));

    out_y_lo = top + (1.0f - static_cast<float>(lo)) * bh;
    out_y_hi = top + (1.0f - static_cast<float>(hi)) * bh;
    const double h_mid = lo + mid * (hi - lo);
    out_y_mid = top + (1.0f - static_cast<float>(h_mid)) * bh;

    for (int k = 0; k < 7; ++k) {
        const double u_vis = std::pow((std::clamp)(cb.stops[static_cast<size_t>(k)].pos, 0.01, 0.99), 1.0 / gamma);
        const double h_k = lo + u_vis * (hi - lo);
        out_y_stops[k] = top + (1.0f - static_cast<float>(h_k)) * bh;
    }
}

inline ColorbarHandle HitTestColorbar(
    const RECT& barRc,
    POINT pt,
    const InteractiveColorbarState& cb_in,
    int palette_idx,
    bool* out_inside_zone = nullptr
) {
    const bool inside =
        (pt.x >= barRc.left - 14 && pt.x <= barRc.right + 56 &&
         pt.y >= barRc.top - 16 && pt.y <= barRc.bottom + 14);
    if (out_inside_zone) *out_inside_zone = inside;
    if (!inside) return kHandleNone;

    float y_lo = 0.0f, y_hi = 0.0f, y_mid = 0.0f, y_stops[7]{};
    ComputeHandlePositions(barRc, cb_in, palette_idx, y_lo, y_hi, y_mid, y_stops);

    const float py = static_cast<float>(pt.y);
    // Right-side midpoint diamond
    if (pt.x >= barRc.right - 2 && pt.x <= barRc.right + 12) {
        if (std::abs(py - y_mid) <= 6.5f) return kHandleMidpoint;
    }
    // Left-side clamp & stop triangles
    if (pt.x >= barRc.left - 14 && pt.x <= barRc.left + 3) {
        ColorbarHandle best = kHandleNone;
        float best_d = 6.51f;
        auto try_cand = [&](ColorbarHandle hnd, float hy) {
            float d = std::abs(py - hy);
            if (d < best_d) { best_d = d; best = hnd; }
        };
        try_cand(kHandleClipHi, y_hi - 2.0f);
        try_cand(kHandleClipLo, y_lo + 2.0f);
        for (int k = 0; k < 7; ++k) {
            try_cand(static_cast<ColorbarHandle>(kHandleStop0 + k), y_stops[k]);
        }
        if (best != kHandleNone) return best;
        if (std::abs(py - y_hi) <= 6.5f) return kHandleClipHi;
        if (std::abs(py - y_lo) <= 6.5f) return kHandleClipLo;
    }
    return kHandleNone;
}

inline void ApplyHandleDrag(
    InteractiveColorbarState& cb,
    int palette_idx,
    int handleId,
    const RECT& barRc,
    int mouseY
) {
    cb.ensure_synced_palette(palette_idx);
    const float top = static_cast<float>(barRc.top);
    const float bh = static_cast<float>((std::max)(1L, barRc.bottom - barRc.top));
    const double h_norm = (std::clamp)(1.0 - static_cast<double>(mouseY - top) / static_cast<double>(bh), 0.0, 1.0);

    if (handleId == kHandleClipHi) {
        cb.clip_hi = (std::clamp)(h_norm, cb.clip_lo + 0.04, 1.0);
        cb.custom_active = true;
    } else if (handleId == kHandleClipLo) {
        cb.clip_lo = (std::clamp)(h_norm, 0.0, cb.clip_hi - 0.04);
        cb.custom_active = true;
    } else if (handleId == kHandleMidpoint) {
        const double lo = (std::clamp)(cb.clip_lo, 0.0, 0.96);
        const double hi = (std::clamp)(cb.clip_hi, lo + 0.04, 1.0);
        cb.midpoint = (std::clamp)((h_norm - lo) / (hi - lo), 0.05, 0.95);
        cb.custom_active = true;
    } else if (handleId >= kHandleStop0 && handleId <= kHandleStop6) {
        const int k = handleId - kHandleStop0;
        const double lo = (std::clamp)(cb.clip_lo, 0.0, 0.96);
        const double hi = (std::clamp)(cb.clip_hi, lo + 0.04, 1.0);
        const double mid = (std::clamp)(cb.midpoint, 0.05, 0.95);
        const double gamma = std::log(0.5) / std::log(mid);
        const double u = (std::clamp)((h_norm - lo) / (hi - lo), 0.01, 0.99);
        const double pos_raw = std::pow(u, gamma);
        const double min_p = (k == 0) ? 0.01 : (cb.stops[static_cast<size_t>(k - 1)].pos + 0.015);
        const double max_p = (k == 6) ? 0.99 : (cb.stops[static_cast<size_t>(k + 1)].pos - 0.015);
        cb.stops[static_cast<size_t>(k)].pos =
            (std::clamp)(pos_raw, (std::min)(min_p, max_p), (std::max)(min_p, max_p));
        cb.custom_active = true;
    }
}

inline void DrawInteractiveColorbar(
    Gdiplus::Graphics& g,
    float barX, float barY, float barW, float barH, float maxRightX,
    double disp_zmin, double disp_span, double label_offset_base_um,
    int palette_idx, bool pal_invert, bool auto_robust_lut,
    const InteractiveColorbarState& cb_state,
    const std::array<uint32_t, 256>& lut256,
    const double* z_data, size_t z_count,
    bool show_hist, int hovered_handle,
    bool show_handles = true, bool has_nmp_nan = false
) {
    if (barW < 4.0f || barH < 24.0f) return;

    const Gdiplus::GraphicsState gs = g.Save();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

    // 1) Gradient strip row-by-row from lut256 + crisp 1px dark border
    const int ipx = static_cast<int>(std::ceil(barH));
    Gdiplus::Pen pen_grad(Gdiplus::Color(255, 0, 0, 0), 1.0f);
    for (int py = 0; py < ipx; ++py) {
        const double t = 1.0 - static_cast<double>(py) / static_cast<double>((std::max)(1, ipx - 1));
        uint8_t cr = 0, cg = 0, cb = 0;
        SampleLut256(lut256, t, cr, cg, cb);
        pen_grad.SetColor(Gdiplus::Color(255, cr, cg, cb));
        g.DrawLine(&pen_grad, barX, barY + static_cast<float>(py), barX + barW, barY + static_cast<float>(py));
    }
    Gdiplus::Pen p_border(Gdiplus::Color(255, 28, 32, 38), 1.0f);
    g.DrawRectangle(&p_border, barX, barY, barW, barH);

    // 2) Unit label "µm" cleanly above top-right of colorbar (SegoeUI -> zero slashed zero)
    const Gdiplus::Font& f_lbl = m11::font_pool::GetCachedFont(static_cast<m11::font_pool::FamilyId>(2), 8.0f, Gdiplus::FontStyleRegular);
    Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 22, 26, 32));
    Gdiplus::StringFormat sf_l;
    sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_l.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
    const float right_span_w = (std::max)(24.0f, maxRightX - (barX + barW) - 2.0f);
    g.DrawString(
        L"µm", -1, &f_lbl,
        Gdiplus::RectF(barX + barW + 4.0f, barY - 23.0f, right_span_w, 20.0f),
        &sf_l, &br_ink
    );

    const bool has_span = std::isfinite(disp_span) && disp_span > 1e-12;

    // 3) Smooth light-gray height distribution silhouette behind right ticks
    if (show_hist && has_span && z_data != nullptr && z_count >= 4) {
        constexpr int kBins = 64;
        double bins[kBins]{};
        const size_t stride = (z_count > 65536u) ? (z_count / 65536u) : 1u;
        for (size_t i = 0; i < z_count; i += stride) {
            const double v = z_data[i];
            if (!std::isfinite(v)) continue;
            const double hn = (std::clamp)((v - disp_zmin) / disp_span, 0.0, 1.0);
            const int b = (std::min)(kBins - 1, static_cast<int>(std::floor(hn * static_cast<double>(kBins))));
            bins[b] += 1.0;
        }
        double smooth[kBins]{};
        for (int pass = 0; pass < 2; ++pass) {
            const double* src = (pass == 0) ? bins : smooth;
            double tmp[kBins]{};
            for (int b = 0; b < kBins; ++b) {
                const double bl = src[(b > 0) ? (b - 1) : 0];
                const double bc = src[b];
                const double br = src[(b + 1 < kBins) ? (b + 1) : (kBins - 1)];
                tmp[b] = 0.25 * bl + 0.50 * bc + 0.25 * br;
            }
            for (int b = 0; b < kBins; ++b) smooth[b] = tmp[b];
        }
        double max_b = 0.0;
        for (int b = 0; b < kBins; ++b) max_b = (std::max)(max_b, smooth[b]);
        if (max_b > 0.0) {
            const float hist_w = (std::max)(10.0f, right_span_w * 0.90f);
            std::vector<Gdiplus::PointF> poly;
            poly.reserve(kBins + 2);
            poly.emplace_back(barX + barW, barY + barH);
            for (int b = 0; b < kBins; ++b) {
                const float frac_y = (static_cast<float>(b) + 0.5f) / static_cast<float>(kBins);
                const float hy = barY + (1.0f - frac_y) * barH;
                const float hx = barX + barW + static_cast<float>(smooth[b] / max_b) * hist_w;
                poly.emplace_back(hx, hy);
            }
            poly.emplace_back(barX + barW, barY);
            Gdiplus::SolidBrush br_hist(Gdiplus::Color(150, 175, 180, 188));
            Gdiplus::Pen p_hist(Gdiplus::Color(180, 138, 144, 152), 0.8f);
            g.FillPolygon(&br_hist, poly.data(), static_cast<INT>(poly.size()));
            if (poly.size() >= 3) {
                g.DrawLines(&p_hist, poly.data() + 1, static_cast<INT>(poly.size() - 2));
            }
        }
    }

    // Compute interactive handle pixel Y positions
    RECT barRc{
        static_cast<LONG>(std::lround(barX)),
        static_cast<LONG>(std::lround(barY)),
        static_cast<LONG>(std::lround(barX + barW)),
        static_cast<LONG>(std::lround(barY + barH))
    };
    float y_lo = barY + barH, y_hi = barY, y_mid = barY + 0.5f * barH, y_stops[7]{};
    ComputeHandlePositions(barRc, cb_state, palette_idx, y_lo, y_hi, y_mid, y_stops);

    // 4) Right-edge nice major ticks (5 subdivisions -> 4 minor ticks per major interval) & labels
    if (!has_span) {
        const float ty = barY + 0.5f * barH;
        g.DrawLine(&p_border, barX + barW, ty, barX + barW + 5.5f, ty);
        const double fv = std::isfinite(disp_zmin) ? disp_zmin : 0.0;
        const std::wstring lbl = detail::fmt_tick_lut(fv, 0.1);
        g.DrawString(lbl.c_str(), -1, &f_lbl, Gdiplus::RectF(barX + barW + 7.5f, ty - 10.0f, right_span_w - 6.0f, 20.0f), &sf_l, &br_ink);
    } else {
        const double lo_lbl = std::isfinite(label_offset_base_um) ? label_offset_base_um : 0.0;
        const double hi_lbl = lo_lbl + disp_span;
        const double major_step = detail::nice_step_lut(disp_span, 5);
        const double minor_step = major_step * 0.2;
        const double m_start = std::ceil((lo_lbl - minor_step * 1e-6) / minor_step) * minor_step;
        const int max_iter = static_cast<int>(std::ceil(disp_span / (std::max)(1e-12, minor_step))) + 4;
        int major_drawn = 0;

        for (int idx = 0; idx <= max_iter; ++idx) {
            const double mv = m_start + static_cast<double>(idx) * minor_step;
            if (mv > hi_lbl + minor_step * 0.05) break;
            if (mv < lo_lbl - minor_step * 0.05) continue;
            const double t = (std::clamp)((mv - lo_lbl) / disp_span, 0.0, 1.0);
            const float ty = barY + (1.0f - static_cast<float>(t)) * barH;
            const double maj_rem = std::abs(mv - std::round(mv / major_step) * major_step);
            const bool is_major = (maj_rem <= major_step * 0.015);
            const float tick_len = is_major ? 5.5f : 2.8f;
            g.DrawLine(&p_border, barX + barW, ty, barX + barW + tick_len, ty);
            if (is_major) {
                const double clean_val = (std::abs(mv) < major_step * 1e-6) ? 0.0 : mv;
                const std::wstring lbl = detail::fmt_tick_lut(clean_val, major_step);
                const float x_nudge = (show_handles && std::abs(ty - y_mid) < 10.0f) ? 3.0f : 0.0f;
                const float lx = barX + barW + 7.5f + x_nudge;
                const float lw = (std::max)(16.0f, maxRightX - lx - 1.0f);
                g.DrawString(lbl.c_str(), -1, &f_lbl, Gdiplus::RectF(lx, ty - 10.0f, lw, 20.0f), &sf_l, &br_ink);
                ++major_drawn;
            }
        }
        if (major_drawn == 0) {
            const float tys[2] = {barY + barH, barY};
            const double vals[2] = {lo_lbl, hi_lbl};
            for (int i = 0; i < 2; ++i) {
                g.DrawLine(&p_border, barX + barW, tys[i], barX + barW + 5.5f, tys[i]);
                const std::wstring lbl = detail::fmt_tick_lut(vals[i], major_step);
                const float x_nudge = (show_handles && std::abs(tys[i] - y_mid) < 10.0f) ? 3.0f : 0.0f;
                g.DrawString(lbl.c_str(), -1, &f_lbl, Gdiplus::RectF(barX + barW + 7.5f + x_nudge, tys[i] - 10.0f, right_span_w - 6.0f, 20.0f), &sf_l, &br_ink);
            }
        }
    }

    if (auto_robust_lut) {
        const Gdiplus::Font& f_tag = m11::font_pool::GetCachedFont(static_cast<m11::font_pool::FamilyId>(0), 6.5f, Gdiplus::FontStyleBold);
        Gdiplus::SolidBrush br_tag(Gdiplus::Color(255, 42, 92, 148));
        Gdiplus::StringFormat sf_c;
        sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        g.DrawString(L"P1~99%", -1, &f_tag, Gdiplus::RectF(barX - 10.0f, barY + barH + 1.0f, barW + 38.0f, 20.0f), &sf_c, &br_tag);
    }

    if (has_nmp_nan) {
        const float nm_y = barY + barH + (auto_robust_lut ? 18.0f : 5.0f);
        const float sq = (std::min)(barW, 10.0f);
        const float sq_x = barX + (barW - sq) * 0.5f;
        Gdiplus::SolidBrush br_nmp(Gdiplus::Color(255, 255, 249, 166)); // #FFF9A6
        g.FillRectangle(&br_nmp, sq_x, nm_y, sq, sq);
        g.DrawRectangle(&p_border, sq_x, nm_y, sq, sq);
        const Gdiplus::Font& f_nm = m11::font_pool::GetCachedFont(static_cast<m11::font_pool::FamilyId>(2), 7.2f, Gdiplus::FontStyleRegular);
        g.DrawString(L"NM", -1, &f_nm, Gdiplus::RectF(barX + barW + 4.5f, nm_y - 5.0f, right_span_w, 20.0f), &sf_l, &br_ink);
    }

    if (show_handles) {
        // 5) Horizontal 1.2f black midline across colorbar + solid black diamond ◆ on right edge
        Gdiplus::Pen p_mid(Gdiplus::Color(255, 16, 18, 22), 1.2f);
        g.DrawLine(&p_mid, barX, y_mid, barX + barW, y_mid);
        {
            const bool hov = (hovered_handle == kHandleMidpoint);
            const float dx_tip = hov ? 9.5f : 8.5f;
            const float dy_rad = hov ? 6.2f : 5.2f;
            const Gdiplus::PointF dpts[4] = {
                {barX + barW + 0.5f, y_mid},
                {barX + barW + 0.5f + dx_tip * 0.5f, y_mid - dy_rad},
                {barX + barW + 0.5f + dx_tip, y_mid},
                {barX + barW + 0.5f + dx_tip * 0.5f, y_mid + dy_rad}
            };
            if (hov) {
                Gdiplus::Pen p_ring(Gdiplus::Color(210, 32, 130, 220), 1.4f);
                g.DrawPolygon(&p_ring, dpts, 4);
            }
            Gdiplus::SolidBrush br_blk(Gdiplus::Color(255, 16, 18, 22));
            g.FillPolygon(&br_blk, dpts, 4);
        }

        // 6) Left top ▽ (white fill + black 1px border + horizontal line) & bottom ▲ (black fill + horizontal line)
        Gdiplus::Pen p_handle(Gdiplus::Color(255, 18, 20, 24), 1.0f);
        {
            const bool hov_hi = (hovered_handle == kHandleClipHi);
            const float hs = hov_hi ? 4.8f : 3.8f;
            const float hhh = hov_hi ? 6.2f : 5.0f;
            g.DrawLine(&p_handle, barX - 9.0f, y_hi, barX, y_hi);
            const Gdiplus::PointF tri_hi[3] = {
                {barX - 4.5f, y_hi},
                {barX - 4.5f - hs, y_hi - hhh},
                {barX - 4.5f + hs, y_hi - hhh}
            };
            Gdiplus::SolidBrush br_w(Gdiplus::Color(255, 255, 255, 255));
            g.FillPolygon(&br_w, tri_hi, 3);
            Gdiplus::Pen p_hi(hov_hi ? Gdiplus::Color(255, 32, 130, 220) : Gdiplus::Color(255, 18, 20, 24), hov_hi ? 1.4f : 1.0f);
            g.DrawPolygon(&p_hi, tri_hi, 3);
        }
        {
            const bool hov_lo = (hovered_handle == kHandleClipLo);
            const float hs = hov_lo ? 4.8f : 3.8f;
            const float hhh = hov_lo ? 6.2f : 5.0f;
            g.DrawLine(&p_handle, barX - 9.0f, y_lo, barX, y_lo);
            const Gdiplus::PointF tri_lo[3] = {
                {barX - 4.5f, y_lo},
                {barX - 4.5f - hs, y_lo + hhh},
                {barX - 4.5f + hs, y_lo + hhh}
            };
            Gdiplus::SolidBrush br_b(Gdiplus::Color(255, 18, 20, 24));
            g.FillPolygon(&br_b, tri_lo, 3);
            if (hov_lo) {
                Gdiplus::Pen p_ring(Gdiplus::Color(255, 32, 130, 220), 1.3f);
                g.DrawPolygon(&p_ring, tri_lo, 3);
            }
        }

        // 7) Left 7 colored right-pointing triangles ▷
        InteractiveColorbarState cb_sync = cb_state;
        cb_sync.ensure_synced_palette(palette_idx);
        for (int k = 0; k < 7; ++k) {
            const bool hov = (hovered_handle == (kHandleStop0 + k));
            const float tip_x = barX - 0.5f;
            const float base_x = barX - (hov ? 9.3f : 7.8f);
            const float half_h = hov ? 6.7f : 5.2f;
            const float yk = y_stops[k];
            const Gdiplus::PointF tri[3] = {
                {tip_x, yk},
                {base_x, yk - half_h},
                {base_x, yk + half_h}
            };
            uint8_t sr = cb_sync.stops[static_cast<size_t>(k)].r;
            uint8_t sg = cb_sync.stops[static_cast<size_t>(k)].g;
            uint8_t sb = cb_sync.stops[static_cast<size_t>(k)].b;
            if (pal_invert) {
                const float h_frac = 1.0f - (yk - barY) / (std::max)(1.0f, barH);
                SampleLut256(lut256, static_cast<double>(h_frac), sr, sg, sb);
            }
            Gdiplus::SolidBrush br_s(Gdiplus::Color(255, sr, sg, sb));
            g.FillPolygon(&br_s, tri, 3);
            Gdiplus::Pen p_s(hov ? Gdiplus::Color(255, 32, 130, 220) : Gdiplus::Color(255, 18, 20, 24), hov ? 1.4f : 1.0f);
            g.DrawPolygon(&p_s, tri, 3);
        }
    }

    g.Restore(gs);
}

namespace detail {

inline void ensure_parent_dirs_lut(const std::wstring& filePath) {
    const size_t sep = filePath.find_last_of(L"\\/");
    if (sep == std::wstring::npos || sep == 0) return;
    const std::wstring dir = filePath.substr(0, sep);
    for (size_t i = 0; i < dir.size(); ++i) {
        if (dir[i] == L'\\' || dir[i] == L'/') {
            if (i == 0) continue;
            if (i == 2 && dir[1] == L':') continue;
            if (i > 1 && dir[0] == L'\\' && dir[1] == L'\\' && dir.find(L'\\', 2) == i) continue;
            const std::wstring sub = dir.substr(0, i);
            ::CreateDirectoryW(sub.c_str(), nullptr);
        }
    }
    ::CreateDirectoryW(dir.c_str(), nullptr);
}

inline std::string trim_ini_ascii(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

inline bool parse_ini_double(const std::string& v, double& out) {
    if (v.empty()) return false;
    char* endp = nullptr;
    const double d = std::strtod(v.c_str(), &endp);
    if (endp == v.c_str() || !std::isfinite(d)) return false;
    out = d;
    return true;
}

inline bool parse_ini_long(const std::string& v, long& out) {
    if (v.empty()) return false;
    char* endp = nullptr;
    const long val = std::strtol(v.c_str(), &endp, 10);
    if (endp == v.c_str()) return false;
    out = val;
    return true;
}

} // namespace detail

inline std::wstring GetDefaultCustomPaletteIniPath() {
    std::wstring base;
    wchar_t buf[MAX_PATH * 4]{};
    const DWORD cap = static_cast<DWORD>(sizeof(buf) / sizeof(buf[0]));
    const DWORD env_len = ::GetEnvironmentVariableW(L"LOCALAPPDATA", buf, cap);
    if (env_len > 0 && env_len < cap) {
        base.assign(buf, env_len);
    } else {
        wchar_t sh_buf[MAX_PATH]{};
        if (SUCCEEDED(::SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, sh_buf)) &&
            sh_buf[0] != L'\0') {
            base = sh_buf;
        } else {
            const DWORD tmp_len = ::GetTempPathW(cap, buf);
            if (tmp_len > 0 && tmp_len < cap) {
                base.assign(buf, tmp_len);
            }
        }
    }
    while (!base.empty() && (base.back() == L'\\' || base.back() == L'/')) {
        base.pop_back();
    }
    if (base.empty()) return L"";
    return base + L"\\MountainsLab11_Portable\\custom_palette.ini";
}

inline bool CustomPaletteIniExists(const std::wstring& iniPath) {
    if (iniPath.empty()) return false;
    const DWORD attr = ::GetFileAttributesW(iniPath.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

inline bool SaveCustomPaletteIni(
    const std::wstring& iniPath,
    const InteractiveColorbarState& cb,
    int paletteIdx,
    bool palInvert
) {
    if (iniPath.empty()) return false;
    detail::ensure_parent_dirs_lut(iniPath);

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, iniPath.c_str(), L"wb") != 0 || !fp) return false;

    const int eff_pal = (paletteIdx >= 0 && paletteIdx < kPaletteCount) ? paletteIdx : 0;
    const double eff_lo = (std::clamp)(cb.clip_lo, 0.0, 0.96);
    const double eff_hi = (std::clamp)(cb.clip_hi, eff_lo + 0.04, 1.0);
    const double eff_mid = (std::clamp)(cb.midpoint, 0.05, 0.95);

    std::string text;
    text.reserve(1024);
    char line[160]{};
    text += "[CustomPalette]\r\n";
    std::snprintf(line, sizeof(line), "version=1\r\n"); text += line;
    std::snprintf(line, sizeof(line), "palette_idx=%d\r\n", eff_pal); text += line;
    std::snprintf(line, sizeof(line), "pal_invert=%d\r\n", palInvert ? 1 : 0); text += line;
    std::snprintf(line, sizeof(line), "clip_lo=%.12g\r\n", eff_lo); text += line;
    std::snprintf(line, sizeof(line), "clip_hi=%.12g\r\n", eff_hi); text += line;
    std::snprintf(line, sizeof(line), "midpoint=%.12g\r\n", eff_mid); text += line;
    std::snprintf(line, sizeof(line), "custom_active=%d\r\n", cb.custom_active ? 1 : 0); text += line;
    std::snprintf(line, sizeof(line), "end_lo_r=%u\r\n", static_cast<unsigned>(cb.end_lo_rgb[0])); text += line;
    std::snprintf(line, sizeof(line), "end_lo_g=%u\r\n", static_cast<unsigned>(cb.end_lo_rgb[1])); text += line;
    std::snprintf(line, sizeof(line), "end_lo_b=%u\r\n", static_cast<unsigned>(cb.end_lo_rgb[2])); text += line;
    std::snprintf(line, sizeof(line), "end_hi_r=%u\r\n", static_cast<unsigned>(cb.end_hi_rgb[0])); text += line;
    std::snprintf(line, sizeof(line), "end_hi_g=%u\r\n", static_cast<unsigned>(cb.end_hi_rgb[1])); text += line;
    std::snprintf(line, sizeof(line), "end_hi_b=%u\r\n", static_cast<unsigned>(cb.end_hi_rgb[2])); text += line;

    for (int k = 0; k < 7; ++k) {
        const auto& st = cb.stops[static_cast<size_t>(k)];
        const double pos = (std::clamp)(st.pos, 0.0, 1.0);
        std::snprintf(line, sizeof(line), "stop%d_pos=%.12g\r\n", k, pos); text += line;
        std::snprintf(line, sizeof(line), "stop%d_r=%u\r\n", k, static_cast<unsigned>(st.r)); text += line;
        std::snprintf(line, sizeof(line), "stop%d_g=%u\r\n", k, static_cast<unsigned>(st.g)); text += line;
        std::snprintf(line, sizeof(line), "stop%d_b=%u\r\n", k, static_cast<unsigned>(st.b)); text += line;
    }

    const size_t nw = std::fwrite(text.data(), 1, text.size(), fp);
    std::fclose(fp);
    return nw == text.size();
}

inline bool LoadCustomPaletteIni(
    const std::wstring& iniPath,
    InteractiveColorbarState& outCb,
    int* outPaletteIdx = nullptr,
    bool* outPalInvert = nullptr
) {
    if (!CustomPaletteIniExists(iniPath)) return false;

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, iniPath.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 fsz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (fsz <= 0 || fsz > 1024LL * 1024LL) {
        std::fclose(fp);
        return false;
    }
    std::string raw(static_cast<size_t>(fsz), '\0');
    const size_t nr = std::fread(&raw[0], 1, raw.size(), fp);
    std::fclose(fp);
    if (nr != raw.size()) return false;

    if (raw.size() >= 3 &&
        static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB &&
        static_cast<unsigned char>(raw[2]) == 0xBF) {
        raw.erase(0, 3);
    }

    InteractiveColorbarState cb;
    int pal_idx = 0;
    bool pal_inv = false;
    bool in_section = false;
    bool saw_section = false;
    int valid_fields = 0;
    long version = 1;

    size_t pos = 0;
    while (pos <= raw.size()) {
        const size_t nl = raw.find('\n', pos);
        const std::string line_raw = (nl == std::string::npos)
            ? raw.substr(pos)
            : raw.substr(pos, nl - pos);
        pos = (nl == std::string::npos) ? (raw.size() + 1) : (nl + 1);

        const std::string line = detail::trim_ini_ascii(line_raw);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line.front() == '[' && line.back() == ']') {
            std::string sec = line.substr(1, line.size() - 2);
            for (char& ch : sec) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            in_section = (sec == "custompalette");
            if (in_section) saw_section = true;
            continue;
        }
        if (!in_section) continue;

        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = detail::trim_ini_ascii(line.substr(0, eq));
        for (char& ch : key) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        const std::string val = detail::trim_ini_ascii(line.substr(eq + 1));

        long lv = 0;
        double dv = 0.0;
        if (key == "version" && detail::parse_ini_long(val, lv)) {
            version = lv;
            ++valid_fields;
        } else if (key == "palette_idx" && detail::parse_ini_long(val, lv)) {
            pal_idx = static_cast<int>((std::clamp)(lv, 0L, static_cast<long>(kPaletteCount - 1)));
            ++valid_fields;
        } else if (key == "pal_invert" && detail::parse_ini_long(val, lv)) {
            pal_inv = (lv != 0);
            ++valid_fields;
        } else if (key == "clip_lo" && detail::parse_ini_double(val, dv)) {
            cb.clip_lo = (std::clamp)(dv, 0.0, 0.96);
            ++valid_fields;
        } else if (key == "clip_hi" && detail::parse_ini_double(val, dv)) {
            cb.clip_hi = (std::clamp)(dv, 0.04, 1.0);
            ++valid_fields;
        } else if (key == "midpoint" && detail::parse_ini_double(val, dv)) {
            cb.midpoint = (std::clamp)(dv, 0.05, 0.95);
            ++valid_fields;
        } else if (key == "custom_active" && detail::parse_ini_long(val, lv)) {
            cb.custom_active = (lv != 0);
            ++valid_fields;
        } else if (key == "end_lo_r" && detail::parse_ini_long(val, lv)) {
            cb.end_lo_rgb[0] = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
            ++valid_fields;
        } else if (key == "end_lo_g" && detail::parse_ini_long(val, lv)) {
            cb.end_lo_rgb[1] = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
            ++valid_fields;
        } else if (key == "end_lo_b" && detail::parse_ini_long(val, lv)) {
            cb.end_lo_rgb[2] = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
            ++valid_fields;
        } else if (key == "end_hi_r" && detail::parse_ini_long(val, lv)) {
            cb.end_hi_rgb[0] = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
            ++valid_fields;
        } else if (key == "end_hi_g" && detail::parse_ini_long(val, lv)) {
            cb.end_hi_rgb[1] = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
            ++valid_fields;
        } else if (key == "end_hi_b" && detail::parse_ini_long(val, lv)) {
            cb.end_hi_rgb[2] = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
            ++valid_fields;
        } else if (key.size() >= 6 && key.compare(0, 4, "stop") == 0 &&
                   key[4] >= '0' && key[4] <= '6' && key[5] == '_') {
            const size_t k = static_cast<size_t>(key[4] - '0');
            const std::string sub = key.substr(6);
            if (sub == "pos" && detail::parse_ini_double(val, dv)) {
                cb.stops[k].pos = (std::clamp)(dv, 0.0, 1.0);
                ++valid_fields;
            } else if (sub == "r" && detail::parse_ini_long(val, lv)) {
                cb.stops[k].r = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
                ++valid_fields;
            } else if (sub == "g" && detail::parse_ini_long(val, lv)) {
                cb.stops[k].g = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
                ++valid_fields;
            } else if (sub == "b" && detail::parse_ini_long(val, lv)) {
                cb.stops[k].b = static_cast<uint8_t>((std::clamp)(lv, 0L, 255L));
                ++valid_fields;
            }
        }
    }

    if (!saw_section || version < 1 || valid_fields < 3) return false;

    if (cb.clip_hi < cb.clip_lo + 0.04) {
        cb.clip_hi = (std::min)(1.0, cb.clip_lo + 0.04);
        if (cb.clip_hi < cb.clip_lo + 0.04) {
            cb.clip_lo = (std::max)(0.0, cb.clip_hi - 0.04);
        }
    }
    cb.synced_palette_idx = pal_idx;
    cb.custom_active = true;

    outCb = cb;
    if (outPaletteIdx) *outPaletteIdx = pal_idx;
    if (outPalInvert) *outPalInvert = pal_inv;
    return true;
}

} // namespace lut
} // namespace m11
