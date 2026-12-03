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

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "m11_compute_engine.hpp"

namespace m11::hyper {

struct HyperspectralCube {
    int nx = 0;
    int ny = 0;
    int nl = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    std::vector<double> lambda_axis;
    std::wstring axis_unit = L"cm\u207b\u00b9";
    std::wstring name = L"Si_PMMA_Raman";
    std::vector<float> data; // [y * nx * nl + x * nl + l]
    double cursor_x = 0.35;
    double cursor_y = 0.50;
    int band_lo = 10;
    int band_hi = 18;
    bool rgb_composite = true;
    int rgb_bands[3] = {14, 24, 52};

    bool empty() const {
        return nx <= 0 || ny <= 0 || nl <= 0 ||
               data.size() < static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(nl);
    }
};

namespace detail {

inline constexpr char kCubeMagic[8] = {'M', '1', '1', 'C', 'U', 'B', 'E', '1'};

inline void write_u32(std::vector<uint8_t>& buf, uint32_t v) {
    buf.push_back(static_cast<uint8_t>(v & 0xFFu));
    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
    buf.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
    buf.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
}

inline void write_i32(std::vector<uint8_t>& buf, int32_t v) {
    uint32_t u = 0;
    std::memcpy(&u, &v, 4);
    write_u32(buf, u);
}

inline void write_f32(std::vector<uint8_t>& buf, float v) {
    uint32_t u = 0;
    std::memcpy(&u, &v, 4);
    write_u32(buf, u);
}

inline void write_f64(std::vector<uint8_t>& buf, double v) {
    uint64_t u = 0;
    std::memcpy(&u, &v, 8);
    for (int i = 0; i < 8; ++i) buf.push_back(static_cast<uint8_t>((u >> (i * 8)) & 0xFFu));
}

inline void write_wstr(std::vector<uint8_t>& buf, const std::wstring& ws) {
    const std::string s = mt::wide_to_utf8(ws);
    write_u32(buf, static_cast<uint32_t>(s.size()));
    if (!s.empty()) {
        const size_t old = buf.size();
        buf.resize(old + s.size());
        std::memcpy(buf.data() + old, s.data(), s.size());
    }
}

inline bool read_u32(const uint8_t* p, size_t sz, size_t& pos, uint32_t& v) {
    if (pos + 4 > sz) return false;
    v = static_cast<uint32_t>(p[pos]) |
        (static_cast<uint32_t>(p[pos + 1]) << 8) |
        (static_cast<uint32_t>(p[pos + 2]) << 16) |
        (static_cast<uint32_t>(p[pos + 3]) << 24);
    pos += 4;
    return true;
}

inline bool read_i32(const uint8_t* p, size_t sz, size_t& pos, int32_t& v) {
    uint32_t u = 0;
    if (!read_u32(p, sz, pos, u)) return false;
    std::memcpy(&v, &u, 4);
    return true;
}

inline bool read_f32(const uint8_t* p, size_t sz, size_t& pos, float& v) {
    uint32_t u = 0;
    if (!read_u32(p, sz, pos, u)) return false;
    std::memcpy(&v, &u, 4);
    return true;
}

inline bool read_f64(const uint8_t* p, size_t sz, size_t& pos, double& v) {
    if (pos + 8 > sz) return false;
    uint64_t u = 0;
    for (int i = 0; i < 8; ++i) u |= (static_cast<uint64_t>(p[pos + static_cast<size_t>(i)]) << (i * 8));
    pos += 8;
    std::memcpy(&v, &u, 8);
    return true;
}

inline bool read_wstr(const uint8_t* p, size_t sz, size_t& pos, std::wstring& ws) {
    uint32_t n = 0;
    if (!read_u32(p, sz, pos, n) || n > 65536u || pos + n > sz) return false;
    std::string s(reinterpret_cast<const char*>(p + pos), n);
    pos += n;
    ws = mt::utf8_to_wide(s);
    return true;
}

inline double lorentz_gauss(double x, double x0, double fwhm) {
    const double g = (x - x0) / (std::max)(fwhm * 0.5, 1e-6);
    return 0.65 / (1.0 + g * g) + 0.35 * std::exp(-0.5 * g * g);
}

} // namespace detail

inline HyperspectralCube CreateSiPmmaRamanCube() {
    HyperspectralCube cube;
    cube.nx = 64;
    cube.ny = 64;
    cube.nl = 64;
    cube.dx_um = 2.0;
    cube.dy_um = 2.0;
    cube.axis_unit = L"cm\u207b\u00b9";
    cube.name = L"Si_PMMA_Raman";
    cube.cursor_x = 0.48;
    cube.cursor_y = 0.50;
    cube.band_lo = 7;
    cube.band_hi = 11;
    cube.rgb_composite = true;
    cube.rgb_bands[0] = 9;   // ~520 cm^-1 (Si)
    cube.rgb_bands[1] = 20;  // ~813 cm^-1 (PMMA C-O-C)
    cube.rgb_bands[2] = 56;  // ~1730 cm^-1 (PMMA C=O)

    cube.lambda_axis.resize(64);
    for (int l = 0; l < 64; ++l) {
        cube.lambda_axis[static_cast<size_t>(l)] = 300.0 + static_cast<double>(l) * (1600.0 / 63.0);
    }

    cube.data.resize(static_cast<size_t>(64) * 64 * 64);
    for (int y = 0; y < 64; ++y) {
        const double v = static_cast<double>(y) / 63.0;
        for (int x = 0; x < 64; ++x) {
            const double u = static_cast<double>(x) / 63.0;
            // Trench / exposed Si region (0.30 < u < 0.65) + subtle sinusoidal boundary
            const double edge_mod = 0.03 * std::sin(2.0 * mt::kPi * v * 2.0);
            const bool in_si_trench = (u > (0.30 + edge_mod) && u < (0.65 + edge_mod));
            const double si_weight = in_si_trench ? 1.0 : 0.08;
            const double pmma_weight = in_si_trench ? 0.05 : 1.0;

            // Spatial micro-feature intensity modulation (PMMA grating stripes)
            const double micro = 0.85 + 0.15 * std::cos(2.0 * mt::kPi * v * 4.0);
            const size_t base = (static_cast<size_t>(y) * 64 + x) * 64;
            for (int l = 0; l < 64; ++l) {
                const double wn = cube.lambda_axis[static_cast<size_t>(l)];
                const double baseline = 45.0 + 0.015 * (wn - 300.0);
                const double p_si = 980.0 * si_weight * detail::lorentz_gauss(wn, 520.0, 26.0);
                const double p_pmma_813 = 460.0 * pmma_weight * micro * detail::lorentz_gauss(wn, 813.0, 34.0);
                const double p_pmma_1450 = 580.0 * pmma_weight * micro * detail::lorentz_gauss(wn, 1450.0, 42.0);
                const double p_pmma_1730 = 920.0 * pmma_weight * micro * detail::lorentz_gauss(wn, 1730.0, 32.0);
                cube.data[base + static_cast<size_t>(l)] = static_cast<float>(
                    baseline + p_si + p_pmma_813 + p_pmma_1450 + p_pmma_1730
                );
            }
        }
    }
    return cube;
}

inline HyperspectralCube CreateCubeFromSurface(const mt::StudiableGrid& g) {
    if (g.empty()) return CreateSiPmmaRamanCube();
    HyperspectralCube cube;
    cube.nx = (std::clamp)(g.nx, 8, 96);
    cube.ny = (g.ny <= 1) ? 8 : (std::clamp)(g.ny, 8, 96);
    cube.nl = 32;
    cube.dx_um = g.dx_um * (static_cast<double>(g.nx) / cube.nx);
    cube.dy_um = (g.ny <= 1) ? cube.dx_um : (g.dy_um * (static_cast<double>(g.ny) / cube.ny));
    cube.axis_unit = L"nm";
    cube.name = g.name.empty() ? L"Surface_Spectral_Cube" : (g.name + L" (Spectral)");
    cube.band_lo = 8;
    cube.band_hi = 16;
    cube.rgb_bands[0] = 6;
    cube.rgb_bands[1] = 15;
    cube.rgb_bands[2] = 25;

    cube.lambda_axis.resize(32);
    for (int l = 0; l < 32; ++l) {
        cube.lambda_axis[static_cast<size_t>(l)] = 420.0 + static_cast<double>(l) * (280.0 / 31.0);
    }

    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : g.z_um) {
        if (std::isfinite(v)) {
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }
    const double zspan = (std::max)(zmax - zmin, 1e-9);

    cube.data.resize(static_cast<size_t>(cube.nx) * cube.ny * 32);
    for (int y = 0; y < cube.ny; ++y) {
        const double fy = (g.ny > 1) ? (static_cast<double>(y) * (g.ny - 1) / (cube.ny - 1)) : 0.0;
        for (int x = 0; x < cube.nx; ++x) {
            const double fx = static_cast<double>(x) * (g.nx - 1) / (std::max)(1, cube.nx - 1);
            const double zv = mt::sample_bilinear(g.z_um, g.nx, g.ny, fx, fy);
            const double t = std::isfinite(zv) ? (std::clamp)((zv - zmin) / zspan, 0.0, 1.0) : 0.0;
            const double center_wl = 460.0 + t * 200.0;
            const size_t base = (static_cast<size_t>(y) * cube.nx + x) * 32;
            for (int l = 0; l < 32; ++l) {
                const double wl = cube.lambda_axis[static_cast<size_t>(l)];
                const double val = 40.0 + 900.0 * detail::lorentz_gauss(wl, center_wl, 65.0)
                                 + 220.0 * (1.0 - t) * detail::lorentz_gauss(wl, 480.0, 40.0);
                cube.data[base + static_cast<size_t>(l)] = static_cast<float>(val);
            }
        }
    }
    return cube;
}

inline bool SaveHyperspectralCube(const std::wstring& path, const HyperspectralCube& cube) {
    if (path.empty() || cube.empty()) return false;
    std::vector<uint8_t> buf;
    buf.reserve(256 + cube.data.size() * 4ULL);
    buf.insert(buf.end(), detail::kCubeMagic, detail::kCubeMagic + 8);
    detail::write_u32(buf, 1u); // version
    detail::write_i32(buf, cube.nx);
    detail::write_i32(buf, cube.ny);
    detail::write_i32(buf, cube.nl);
    detail::write_f64(buf, cube.dx_um);
    detail::write_f64(buf, cube.dy_um);
    detail::write_wstr(buf, cube.axis_unit);
    detail::write_wstr(buf, cube.name);
    detail::write_f64(buf, cube.cursor_x);
    detail::write_f64(buf, cube.cursor_y);
    detail::write_i32(buf, cube.band_lo);
    detail::write_i32(buf, cube.band_hi);
    buf.push_back(cube.rgb_composite ? 1u : 0u);
    for (int k = 0; k < 3; ++k) detail::write_i32(buf, cube.rgb_bands[k]);
    for (int l = 0; l < cube.nl; ++l) {
        const double lam = (l < static_cast<int>(cube.lambda_axis.size()))
            ? cube.lambda_axis[static_cast<size_t>(l)]
            : static_cast<double>(l);
        detail::write_f64(buf, lam);
    }
    const size_t total = static_cast<size_t>(cube.nx) * cube.ny * cube.nl;
    for (size_t i = 0; i < total; ++i) detail::write_f32(buf, cube.data[i]);

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    const size_t nw = fwrite(buf.data(), 1, buf.size(), fp);
    fclose(fp);
    return nw == buf.size();
}

inline bool LoadHyperspectralCube(const std::wstring& path, HyperspectralCube& outCube) {
    try {
    if (path.empty()) return false;
    std::wstring low = path;
    for (wchar_t& c : low) c = static_cast<wchar_t>(std::towlower(c));

    // Optional CSV fallback: rows of x, y, v0, v1, ... OR matrix of spectra
    if (low.size() >= 4 && low.compare(low.size() - 4, 4, L".csv") == 0) {
        FILE* fp = nullptr;
        if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return false;
        _fseeki64(fp, 0, SEEK_END);
        const __int64 fsz = _ftelli64(fp);
        _fseeki64(fp, 0, SEEK_SET);
        if (fsz <= 0 || fsz > 64LL * 1024LL * 1024LL) { fclose(fp); return false; }
        std::string raw_txt(static_cast<size_t>(fsz), '\0');
        const size_t nr_csv = fread(&raw_txt[0], 1, raw_txt.size(), fp);
        fclose(fp);
        if (nr_csv != raw_txt.size()) return false;

        std::string txt;
        const auto* u = reinterpret_cast<const uint8_t*>(raw_txt.data());
        if (raw_txt.size() >= 3 && u[0] == 0xEFu && u[1] == 0xBBu && u[2] == 0xBFu) {
            if (raw_txt.find('\0', 3) != std::string::npos) return false;
            txt = raw_txt.substr(3);
        } else if (raw_txt.size() >= 2 && ((u[0] == 0xFFu && u[1] == 0xFEu) || (u[0] == 0xFEu && u[1] == 0xFFu))) {
            const bool be = (u[0] == 0xFEu && u[1] == 0xFFu);
            const size_t n16 = (raw_txt.size() - 2) / 2;
            std::wstring ws;
            ws.reserve(n16);
            for (size_t i = 0; i < n16; ++i) {
                const uint8_t b0 = u[2 + i * 2];
                const uint8_t b1 = u[2 + i * 2 + 1];
                const wchar_t ch = static_cast<wchar_t>(be ? ((static_cast<uint16_t>(b0) << 8) | b1) : (b0 | (static_cast<uint16_t>(b1) << 8)));
                if (ch != L'\0') ws.push_back(ch);
            }
            txt = mt::wide_to_utf8(ws);
        } else {
            if (raw_txt.find('\0') != std::string::npos) return false;
            txt = std::move(raw_txt);
        }

        std::istringstream iss(txt);
        std::string line;
        std::vector<std::vector<double>> rows;
        while (std::getline(iss, line)) {
            if (line.empty() || line[0] == '#') continue;
            for (char& ch : line) if (ch == ',' || ch == ';' || ch == '\t') ch = ' ';
            std::istringstream ls(line);
            std::vector<double> r;
            double v = 0.0;
            while (ls >> v) r.push_back(v);
            if (!r.empty()) rows.push_back(std::move(r));
        }
        if (rows.size() < 4 || rows[0].size() < 4 || rows[0].size() > 4096u) return false;
        const int nl = static_cast<int>(rows[0].size());
        const int side = (std::max)(1, static_cast<int>(std::floor(std::sqrt(static_cast<double>(rows.size())))));
        HyperspectralCube tmp;
        tmp.nx = side;
        tmp.ny = static_cast<int>(rows.size()) / side;
        tmp.nl = nl;
        if (tmp.nx <= 0 || tmp.ny <= 0 || tmp.nx > 2048 || tmp.ny > 2048 || tmp.nl <= 0 || tmp.nl > 4096) {
            return false;
        }
        const uint64_t total_csv = static_cast<uint64_t>(tmp.nx) * static_cast<uint64_t>(tmp.ny) * static_cast<uint64_t>(nl);
        if (total_csv == 0 || total_csv > 67108864ULL) return false;
        tmp.lambda_axis.resize(static_cast<size_t>(nl));
        for (int l = 0; l < nl; ++l) tmp.lambda_axis[static_cast<size_t>(l)] = 300.0 + l * 25.0;
        tmp.data.resize(static_cast<size_t>(total_csv));
        for (int i = 0; i < tmp.nx * tmp.ny; ++i) {
            for (int l = 0; l < nl; ++l) {
                tmp.data[static_cast<size_t>(i) * nl + l] =
                    (l < static_cast<int>(rows[static_cast<size_t>(i)].size()))
                    ? static_cast<float>(rows[static_cast<size_t>(i)][static_cast<size_t>(l)])
                    : 0.0f;
            }
        }
        outCube = std::move(tmp);
        return true;
    }

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 fsz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (fsz < 32 || fsz > 256LL * 1024LL * 1024LL) { fclose(fp); return false; }
    std::vector<uint8_t> raw(static_cast<size_t>(fsz));
    const size_t nr = fread(raw.data(), 1, raw.size(), fp);
    fclose(fp);
    if (nr != raw.size() || std::memcmp(raw.data(), detail::kCubeMagic, 8) != 0) return false;

    size_t pos = 8;
    uint32_t ver = 0;
    int32_t nx = 0, ny = 0, nl = 0;
    HyperspectralCube tmp;
    if (!detail::read_u32(raw.data(), raw.size(), pos, ver) || ver != 1u ||
        !detail::read_i32(raw.data(), raw.size(), pos, nx) ||
        !detail::read_i32(raw.data(), raw.size(), pos, ny) ||
        !detail::read_i32(raw.data(), raw.size(), pos, nl) ||
        nx <= 0 || ny <= 0 || nl <= 0 || nx > 2048 || ny > 2048 || nl > 4096) {
        return false;
    }
    const uint64_t total64 = static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny) * static_cast<uint64_t>(nl);
    const uint64_t data_bytes = total64 * 4ULL;
    const uint64_t lam_bytes = static_cast<uint64_t>(nl) * 8ULL;
    if (total64 == 0 || pos > raw.size() || static_cast<uint64_t>(raw.size() - pos) < lam_bytes + data_bytes) {
        return false;
    }

    tmp.nx = nx; tmp.ny = ny; tmp.nl = nl;
    if (!detail::read_f64(raw.data(), raw.size(), pos, tmp.dx_um) ||
        !detail::read_f64(raw.data(), raw.size(), pos, tmp.dy_um) ||
        !detail::read_wstr(raw.data(), raw.size(), pos, tmp.axis_unit) ||
        !detail::read_wstr(raw.data(), raw.size(), pos, tmp.name) ||
        !detail::read_f64(raw.data(), raw.size(), pos, tmp.cursor_x) ||
        !detail::read_f64(raw.data(), raw.size(), pos, tmp.cursor_y) ||
        !detail::read_i32(raw.data(), raw.size(), pos, tmp.band_lo) ||
        !detail::read_i32(raw.data(), raw.size(), pos, tmp.band_hi) ||
        pos >= raw.size()) {
        return false;
    }
    tmp.rgb_composite = (raw[pos++] != 0);
    for (int k = 0; k < 3; ++k) {
        if (!detail::read_i32(raw.data(), raw.size(), pos, tmp.rgb_bands[k])) return false;
    }
    if (pos > raw.size() || static_cast<uint64_t>(raw.size() - pos) < lam_bytes + data_bytes) return false;
    tmp.lambda_axis.resize(static_cast<size_t>(nl));
    for (int l = 0; l < nl; ++l) {
        if (!detail::read_f64(raw.data(), raw.size(), pos, tmp.lambda_axis[static_cast<size_t>(l)])) return false;
    }
    if (pos > raw.size() || static_cast<uint64_t>(raw.size() - pos) < data_bytes) return false;
    const size_t total = static_cast<size_t>(total64);
    tmp.data.resize(total);
    for (size_t i = 0; i < total; ++i) {
        if (!detail::read_f32(raw.data(), raw.size(), pos, tmp.data[i])) return false;
    }
    outCube = std::move(tmp);
    return true;
    } catch (...) {
        return false;
    }
}

inline bool ExtractSpectrumAt(
    const HyperspectralCube& cube,
    double normX, double normY,
    std::vector<double>& outSpec,
    double& outPeakLambda,
    double& outPeakVal
) {
    outSpec.clear();
    outPeakLambda = 0.0;
    outPeakVal = 0.0;
    if (cube.empty()) return false;
    const int ix = (std::clamp)(static_cast<int>(std::llround(normX * (cube.nx - 1))), 0, cube.nx - 1);
    const int iy = (std::clamp)(static_cast<int>(std::llround(normY * (cube.ny - 1))), 0, cube.ny - 1);
    const size_t base = (static_cast<size_t>(iy) * cube.nx + ix) * cube.nl;
    outSpec.resize(static_cast<size_t>(cube.nl));
    int best_l = 0;
    double best_v = -std::numeric_limits<double>::infinity();
    for (int l = 0; l < cube.nl; ++l) {
        const double v = static_cast<double>(cube.data[base + static_cast<size_t>(l)]);
        outSpec[static_cast<size_t>(l)] = v;
        if (std::isfinite(v) && v > best_v) {
            best_v = v;
            best_l = l;
        }
    }
    outPeakVal = std::isfinite(best_v) ? best_v : 0.0;
    outPeakLambda = (best_l < static_cast<int>(cube.lambda_axis.size()))
        ? cube.lambda_axis[static_cast<size_t>(best_l)]
        : static_cast<double>(best_l);
    return true;
}

inline mt::StudiableGrid BuildBandMapGrid(const HyperspectralCube& cube, int bLo, int bHi) {
    mt::StudiableGrid g;
    if (cube.empty()) return g;
    const int lo = (std::clamp)(bLo, 0, cube.nl - 1);
    const int hi = (std::clamp)((std::max)(bLo, bHi), lo, cube.nl - 1);
    g.name = cube.name + L" (Band Map)";
    g.format_magic = L"M11CUBE1";
    g.type_label = L"Surface (3D)";
    g.studiable_type = 2;
    g.nx = cube.nx;
    g.ny = cube.ny;
    g.dx_um = cube.dx_um;
    g.dy_um = cube.dy_um;
    g.binary_header_verified = true;
    g.z_um.resize(static_cast<size_t>(cube.nx) * cube.ny);

    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    const double cnt = static_cast<double>(hi - lo + 1);
    for (int y = 0; y < cube.ny; ++y) {
        for (int x = 0; x < cube.nx; ++x) {
            const size_t base = (static_cast<size_t>(y) * cube.nx + x) * cube.nl;
            double sum = 0.0;
            for (int l = lo; l <= hi; ++l) sum += static_cast<double>(cube.data[base + static_cast<size_t>(l)]);
            const double mean_v = sum / cnt;
            g.z_um[static_cast<size_t>(y) * cube.nx + x] = mean_v;
            if (mean_v < zmin) zmin = mean_v;
            if (mean_v > zmax) zmax = mean_v;
        }
    }
    if (std::isfinite(zmin)) {
        g.raw_z_min_um = zmin;
        g.raw_z_max_um = zmax;
        g.raw_z_span_um = zmax - zmin;
        g.has_raw_z_bounds = true;
    }
    return g;
}

inline bool BuildRgbChemicalImage(
    const HyperspectralCube& cube,
    std::vector<uint8_t>& outRgb,
    int& outW,
    int& outH
) {
    outRgb.clear();
    outW = 0;
    outH = 0;
    if (cube.empty()) return false;
    outW = cube.nx;
    outH = cube.ny;
    const size_t n_px = static_cast<size_t>(outW) * outH;
    outRgb.resize(n_px * 3ULL, 0);

    int bands[3] = {
        (std::clamp)(cube.rgb_bands[0], 0, cube.nl - 1),
        (std::clamp)(cube.rgb_bands[1], 0, cube.nl - 1),
        (std::clamp)(cube.rgb_bands[2], 0, cube.nl - 1)
    };
    double cmin[3] = {1e30, 1e30, 1e30};
    double cmax[3] = {-1e30, -1e30, -1e30};
    for (size_t p = 0; p < n_px; ++p) {
        const size_t base = p * cube.nl;
        for (int c = 0; c < 3; ++c) {
            const double v = static_cast<double>(cube.data[base + static_cast<size_t>(bands[c])]);
            if (v < cmin[c]) cmin[c] = v;
            if (v > cmax[c]) cmax[c] = v;
        }
    }
    for (size_t p = 0; p < n_px; ++p) {
        const size_t base = p * cube.nl;
        for (int c = 0; c < 3; ++c) {
            const double span = (std::max)(cmax[c] - cmin[c], 1e-6);
            const double t = (std::clamp)((static_cast<double>(cube.data[base + static_cast<size_t>(bands[c])]) - cmin[c]) / span, 0.0, 1.0);
            outRgb[p * 3ULL + c] = static_cast<uint8_t>(std::llround(t * 255.0));
        }
    }
    return true;
}

} // namespace m11::hyper
