#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace m11::spip {

// ============================================================================
// 21A: AFM Force-Indentation Curve Analysis (Hertz / DMT / Sneddon)
// ============================================================================

struct ForceCurveConfig {
    int model_type = 1; // 0=Hertz Sphere, 1=DMT Sphere, 2=Sneddon Cone
    double spring_k_n_per_m = 2.0;
    double tip_radius_nm = 20.0;
    double cone_half_angle_deg = 18.0;
    double poisson_nu = 0.35;
    double sensitivity_nm_per_v = 55.0;
    double fit_min_pct = 10.0;
    double fit_max_pct = 85.0;
    int curve_index = 0;
    std::wstring source_path;
};

struct ForceCurveData {
    bool valid = false;
    bool z_is_separation = true;
    std::vector<double> app_z_nm;
    std::vector<double> app_f_nn;
    std::vector<double> ret_z_nm;
    std::vector<double> ret_f_nn;
    int curve_count = 1;
    int active_curve_idx = 0;
    double ref_dmt_modulus_mpa = 0.0;
    double ref_dissipation_ev = 0.0;
    std::wstring source_label;
};

struct ForceCurveResult {
    bool valid = false;
    std::vector<double> app_z_nm;
    std::vector<double> app_f_corr_nn;
    std::vector<double> ret_z_nm;
    std::vector<double> ret_f_corr_nn;
    std::vector<double> indent_nm;
    std::vector<double> indent_f_nn;
    std::vector<double> fit_f_nn;
    double contact_z0_nm = 0.0;
    double max_indent_nm = 0.0;
    double max_force_nn = 0.0;
    double adhesion_force_nn = 0.0;
    double snap_in_nn = 0.0;
    double dissipation_aj = 0.0;
    double stiffness_n_per_m = 0.0;
    double youngs_modulus_mpa = 0.0;
    double r_squared = 0.0;
    int curve_count = 1;
    int active_curve_idx = 0;
    int model_type = 1;
    std::wstring source_label;
};

// ============================================================================
// 21B: Fiber Diameter, Orientation & Morphology Analysis
// ============================================================================

struct FiberAnalysisConfig {
    bool auto_otsu = true;
    double threshold_pct = 55.0;
    double smooth_sigma = 1.0;
    bool invert_dark_fibers = false;
    int min_branch_px = 4;
    int hist_bins = 16;
};

struct FiberSkelPoint {
    int x = 0;
    int y = 0;
    double diam_um = 0.0;
    double angle_deg = 0.0;
};

struct FiberAnalysisResult {
    bool valid = false;
    int nx = 0;
    int ny = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    std::vector<uint8_t> fiber_mask;
    std::vector<float> bg_gray_norm;
    std::vector<float> edt_um;
    std::vector<uint8_t> skeleton_mask;
    std::vector<FiberSkelPoint> skeleton_pts;
    std::vector<std::pair<int, int>> junction_pts;
    double mean_diam_um = 0.0;
    double median_diam_um = 0.0;
    double std_diam_um = 0.0;
    double min_diam_um = 0.0;
    double max_diam_um = 0.0;
    double dominant_angle_deg = 0.0;
    double order_param_S = 0.0;
    double total_length_um = 0.0;
    double porosity_pct = 0.0;
    int junction_count = 0;
    std::vector<double> hist_centers_um;
    std::vector<double> hist_counts;
    std::vector<double> hist_fit;
    std::array<double, 18> rose_sectors_18{};
};

namespace detail {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr size_t kMaxInflateBytes = 134217728ULL;

inline std::string ascii_lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

inline std::string trim_ascii(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

inline uint16_t read_u16_le(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

inline uint32_t read_u32_le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

struct BitReader {
    const uint8_t* data = nullptr;
    size_t size = 0;
    size_t byte_pos = 0;
    uint32_t bit_buf = 0;
    int bit_cnt = 0;

    bool ensure(int nbits) {
        while (bit_cnt < nbits) {
            if (byte_pos >= size) return false;
            bit_buf |= static_cast<uint32_t>(data[byte_pos++]) << bit_cnt;
            bit_cnt += 8;
        }
        return true;
    }

    bool read_bits(int nbits, uint32_t& out) {
        if (nbits == 0) { out = 0; return true; }
        if (!ensure(nbits)) return false;
        out = bit_buf & ((1u << nbits) - 1u);
        bit_buf >>= nbits;
        bit_cnt -= nbits;
        return true;
    }

    bool read_aligned_bytes(uint8_t* dst, size_t n) {
        const int drop = bit_cnt & 7;
        if (drop > 0) {
            bit_buf >>= drop;
            bit_cnt -= drop;
        }
        size_t pos = 0;
        while (pos < n && bit_cnt >= 8) {
            dst[pos++] = static_cast<uint8_t>(bit_buf & 0xFFu);
            bit_buf >>= 8;
            bit_cnt -= 8;
        }
        const size_t rem = n - pos;
        if (byte_pos + rem > size) return false;
        if (rem > 0) {
            std::memcpy(dst + pos, data + byte_pos, rem);
            byte_pos += rem;
        }
        return true;
    }
};

struct HuffTree {
    int count[16]{};
    int symbols[288]{};
    int max_len = 0;

    bool build(const int* lengths, int num_syms) {
        std::memset(count, 0, sizeof(count));
        max_len = 0;
        for (int i = 0; i < num_syms; ++i) {
            const int l = lengths[i];
            if (l < 0 || l > 15) return false;
            ++count[l];
            if (l > max_len) max_len = l;
        }
        count[0] = 0;
        int offs[16]{};
        int left = 1;
        for (int b = 1; b <= 15; ++b) {
            left <<= 1;
            left -= count[b];
            if (left < 0) return false;
        }
        int code = 0;
        for (int b = 1; b <= 15; ++b) {
            code = (code + count[b - 1]);
            offs[b] = code;
        }
        for (int s = 0; s < num_syms; ++s) {
            const int l = lengths[s];
            if (l != 0) symbols[offs[l]++] = s;
        }
        return true;
    }

    bool decode(BitReader& br, int& sym) const {
        if (max_len == 0) return false;
        int code = 0, first = 0, index = 0;
        for (int len = 1; len <= max_len; ++len) {
            uint32_t bit = 0;
            if (!br.read_bits(1, bit)) return false;
            code |= static_cast<int>(bit);
            const int c = count[len];
            if (code - c < first) {
                sym = symbols[index + (code - first)];
                return true;
            }
            index += c;
            first = (first + c) << 1;
            code <<= 1;
        }
        return false;
    }
};

inline bool inflate_raw(const uint8_t* src, size_t src_len, size_t expected_sz, std::vector<uint8_t>& out) {
    out.clear();
    if (!src && src_len > 0) return false;
    if (expected_sz > kMaxInflateBytes) return false;
    if (expected_sz > 0) out.reserve((std::min)(expected_sz, kMaxInflateBytes));

    BitReader br{src, src_len, 0, 0, 0};
    static constexpr int kLenBase[29] = {
        3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,
        35,43,51,59,67,83,99,115,131,163,195,227,258
    };
    static constexpr int kLenExtra[29] = {
        0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0
    };
    static constexpr int kDistBase[30] = {
        1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,
        257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577
    };
    static constexpr int kDistExtra[30] = {
        0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13
    };
    static constexpr int kClOrd[19] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};

    uint32_t bfinal = 0;
    do {
        uint32_t btype = 0;
        if (!br.read_bits(1, bfinal) || !br.read_bits(2, btype) || btype == 3) return false;
        if (btype == 0) {
            uint8_t hdr[4]{};
            if (!br.read_aligned_bytes(hdr, 4)) return false;
            const uint16_t len = read_u16_le(hdr);
            const uint16_t nlen = read_u16_le(hdr + 2);
            if (static_cast<uint16_t>(len ^ 0xFFFFu) != nlen) return false;
            if (static_cast<size_t>(len) > kMaxInflateBytes - out.size()) return false;
            const size_t old_sz = out.size();
            out.resize(old_sz + len);
            if (!br.read_aligned_bytes(out.data() + old_sz, len)) return false;
            continue;
        }
        HuffTree lit_t, dist_t;
        if (btype == 1) {
            int ll[288]{}, dl[32]{};
            for (int i = 0; i <= 143; ++i) ll[i] = 8;
            for (int i = 144; i <= 255; ++i) ll[i] = 9;
            for (int i = 256; i <= 279; ++i) ll[i] = 7;
            for (int i = 280; i <= 287; ++i) ll[i] = 8;
            for (int i = 0; i < 32; ++i) dl[i] = 5;
            if (!lit_t.build(ll, 288) || !dist_t.build(dl, 32)) return false;
        } else {
            uint32_t hlit_r = 0, hdist_r = 0, hclen_r = 0;
            if (!br.read_bits(5, hlit_r) || !br.read_bits(5, hdist_r) || !br.read_bits(4, hclen_r)) return false;
            const int hlit = static_cast<int>(hlit_r) + 257;
            const int hdist = static_cast<int>(hdist_r) + 1;
            const int hclen = static_cast<int>(hclen_r) + 4;
            if (hlit > 286 || hdist > 30) return false;
            int cl_lens[19]{};
            for (int i = 0; i < hclen; ++i) {
                uint32_t v = 0;
                if (!br.read_bits(3, v)) return false;
                cl_lens[kClOrd[i]] = static_cast<int>(v);
            }
            HuffTree cl_t;
            if (!cl_t.build(cl_lens, 19)) return false;
            std::vector<int> all_lens(static_cast<size_t>(hlit + hdist), 0);
            int idx = 0;
            while (idx < hlit + hdist) {
                int sym = 0;
                if (!cl_t.decode(br, sym)) return false;
                if (sym < 16) {
                    all_lens[static_cast<size_t>(idx++)] = sym;
                } else {
                    int rep = 0, val = 0;
                    uint32_t ex = 0;
                    if (sym == 16) {
                        if (idx == 0 || !br.read_bits(2, ex)) return false;
                        val = all_lens[static_cast<size_t>(idx - 1)];
                        rep = 3 + static_cast<int>(ex);
                    } else if (sym == 17) {
                        if (!br.read_bits(3, ex)) return false;
                        rep = 3 + static_cast<int>(ex);
                    } else {
                        if (!br.read_bits(7, ex)) return false;
                        rep = 11 + static_cast<int>(ex);
                    }
                    if (idx + rep > hlit + hdist) return false;
                    for (int k = 0; k < rep; ++k) all_lens[static_cast<size_t>(idx++)] = val;
                }
            }
            if (all_lens[256] == 0 || !lit_t.build(all_lens.data(), hlit) || !dist_t.build(all_lens.data() + hlit, hdist)) {
                return false;
            }
        }
        for (;;) {
            int sym = 0;
            if (!lit_t.decode(br, sym)) return false;
            if (sym < 256) {
                if (out.size() >= kMaxInflateBytes) return false;
                out.push_back(static_cast<uint8_t>(sym));
            } else if (sym == 256) {
                break;
            } else {
                const int li = sym - 257;
                if (li < 0 || li >= 29) return false;
                uint32_t lex = 0;
                if (!br.read_bits(kLenExtra[li], lex)) return false;
                const int length = kLenBase[li] + static_cast<int>(lex);
                int dsym = 0;
                if (!dist_t.decode(br, dsym) || dsym < 0 || dsym >= 30) return false;
                uint32_t dex = 0;
                if (!br.read_bits(kDistExtra[dsym], dex)) return false;
                const int dist = kDistBase[dsym] + static_cast<int>(dex);
                if (dist <= 0 || static_cast<size_t>(dist) > out.size()) return false;
                if (length <= 0 || static_cast<size_t>(length) > kMaxInflateBytes - out.size()) return false;
                const size_t cpos = out.size() - static_cast<size_t>(dist);
                for (int k = 0; k < length; ++k) {
                    if (out.size() >= kMaxInflateBytes) return false;
                    out.push_back(out[cpos + static_cast<size_t>(k)]);
                }
            }
        }
    } while (bfinal == 0);
    return true;
}

inline bool inflate_zlib_stream(const uint8_t* src, size_t len, size_t expected_sz, std::vector<uint8_t>& out) {
    if (!src || len < 6) return false;
    const uint8_t cmf = src[0], flg = src[1];
    if ((cmf & 0x0Fu) != 8u || (((static_cast<uint16_t>(cmf) << 8) | flg) % 31u) != 0u) return false;
    const size_t skip = (flg & 0x20u) ? 6ULL : 2ULL;
    if (len <= skip) return false;
    return inflate_raw(src + skip, len - skip, expected_sz, out);
}

inline bool read_file_bytes(const std::wstring& path, std::vector<uint8_t>& out) {
    out.clear();
    if (path.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (sz <= 0 || sz > 256LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    out.resize(static_cast<size_t>(sz));
    const size_t nr = fread(out.data(), 1, out.size(), fp);
    fclose(fp);
    out.resize(nr);
    return !out.empty();
}

inline double quantile_copy(std::vector<double> vals, double q) {
    if (vals.empty()) return 0.0;
    std::sort(vals.begin(), vals.end());
    const double pos = (std::clamp)(q, 0.0, 1.0) * static_cast<double>(vals.size() - 1);
    const size_t i0 = static_cast<size_t>(std::floor(pos));
    const size_t i1 = (std::min)(vals.size() - 1, i0 + 1);
    const double f = pos - static_cast<double>(i0);
    return vals[i0] * (1.0 - f) + vals[i1] * f;
}

inline double eval_dmt_force(double delta, double c_dmt, double f_adh) {
    return (delta > 0.0) ? (c_dmt * std::pow(delta, 1.5) - f_adh) : -f_adh;
}

inline double solve_dmt_indentation(double z_drive, double c_dmt, double f_adh, double k) {
    if (z_drive <= -f_adh / (std::max)(k, 1e-6)) return 0.0;
    double lo = 0.0;
    double hi = (std::max)(1.0, z_drive + f_adh / (std::max)(k, 1e-6) + 1.0);
    while (lo + eval_dmt_force(lo, c_dmt, f_adh) / k < z_drive && hi < 1e5) hi *= 2.0;
    for (int it = 0; it < 48; ++it) {
        const double mid = 0.5 * (lo + hi);
        const double f = mid + eval_dmt_force(mid, c_dmt, f_adh) / k - z_drive;
        if (f > 0.0) hi = mid;
        else lo = mid;
    }
    return 0.5 * (lo + hi);
}

inline void synthesize_dmt_curves(
    double e_mpa,
    double tip_r_nm,
    double nu,
    double spring_k,
    double f_adh_nn,
    double max_indent_target_nm,
    ForceCurveData& out
) {
    const double e_star = (e_mpa * 1e-3) / (std::max)(1.0 - nu * nu, 1e-3); // nN/nm^2
    const double c_dmt = (4.0 / 3.0) * e_star * std::sqrt((std::max)(tip_r_nm, 1.0));
    const double min_target_f = (std::max)(2.0 * f_adh_nn, 25.0);
    const double min_req_indent = std::pow((min_target_f + f_adh_nn) / (std::max)(c_dmt, 1e-9), 2.0 / 3.0);
    const double eff_indent = (std::max)(max_indent_target_nm, min_req_indent);
    const double z0 = 120.0;
    const double max_f = eval_dmt_force(eff_indent, c_dmt, f_adh_nn);
    const double z_min = z0 - eff_indent - (std::max)(0.0, max_f) / (std::max)(spring_k, 0.01);
    const double z_max = 260.0;
    constexpr int N = 256;

    out.valid = true;
    out.z_is_separation = false;
    out.app_z_nm.resize(N);
    out.app_f_nn.resize(N);
    out.ret_z_nm.resize(N);
    out.ret_f_nn.resize(N);

    for (int i = 0; i < N; ++i) {
        const double z = z_max - (z_max - z_min) * static_cast<double>(i) / static_cast<double>(N - 1);
        out.app_z_nm[static_cast<size_t>(i)] = z;
        double f = 0.0;
        if (z <= z0) {
            const double d = solve_dmt_indentation(z0 - z, c_dmt, f_adh_nn, spring_k);
            f = eval_dmt_force(d, c_dmt, f_adh_nn);
        } else if (z <= z0 + 2.0) {
            f = -0.35 * f_adh_nn * (1.0 - (z - z0) / 2.0);
        }
        out.app_f_nn[static_cast<size_t>(i)] = f;
    }

    const double z_pull_off = z0 + f_adh_nn / (std::max)(spring_k, 0.01);
    for (int i = 0; i < N; ++i) {
        const double z = z_min + (z_max - z_min) * static_cast<double>(i) / static_cast<double>(N - 1);
        out.ret_z_nm[static_cast<size_t>(i)] = z;
        double f = 0.0;
        if (z <= z0) {
            const double d = solve_dmt_indentation(z0 - z, c_dmt, f_adh_nn, spring_k);
            f = eval_dmt_force(d, c_dmt, f_adh_nn);
        } else if (z <= z_pull_off) {
            f = -spring_k * (z - z0);
        }
        out.ret_f_nn[static_cast<size_t>(i)] = f;
    }
}

} // namespace detail

inline bool LoadForceCurveFile(
    const std::wstring& filepath,
    const ForceCurveConfig& cfg,
    ForceCurveData& outData
) {
    try {
        outData = ForceCurveData{};
        std::vector<uint8_t> bytes;
        if (!detail::read_file_bytes(filepath, bytes)) return false;

        std::wstring ext;
        const size_t dot = filepath.find_last_of(L'.');
        if (dot != std::wstring::npos) {
            ext = filepath.substr(dot);
            for (wchar_t& c : ext) c = static_cast<wchar_t>(std::towlower(c));
        }
        const size_t sl = filepath.find_last_of(L"\\/");
        const std::wstring fname = (sl == std::wstring::npos) ? filepath : filepath.substr(sl + 1);

        if (ext == L".csv" || ext == L".txt") {
            std::string txt(reinterpret_cast<const char*>(bytes.data()), bytes.size());
            if (txt.size() >= 3 && static_cast<unsigned char>(txt[0]) == 0xEF &&
                static_cast<unsigned char>(txt[1]) == 0xBB && static_cast<unsigned char>(txt[2]) == 0xBF) {
                txt.erase(0, 3);
            }
            std::istringstream iss(txt);
            std::string line;
            while (std::getline(iss, line)) {
                const std::string t = detail::trim_ascii(line);
                if (t.empty() || t[0] == '#') continue;
                std::vector<std::string> cols;
                std::string cur;
                for (char ch : t) {
                    if (ch == ',' || ch == ';' || ch == '\t') {
                        cols.push_back(detail::trim_ascii(cur));
                        cur.clear();
                    } else {
                        cur.push_back(ch);
                    }
                }
                cols.push_back(detail::trim_ascii(cur));
                if (cols.size() >= 4) {
                    const std::string ph = detail::ascii_lower(cols[0]);
                    if (ph == "phase") continue;
                    char* e1 = nullptr; char* e2 = nullptr;
                    const double zv = std::strtod(cols[1].c_str(), &e1);
                    const double fv = std::strtod(cols[3].c_str(), &e2);
                    if (e1 == cols[1].c_str() || e2 == cols[3].c_str() || !std::isfinite(zv) || !std::isfinite(fv)) continue;
                    if (ph.find("ret") != std::string::npos) {
                        outData.ret_z_nm.push_back(zv);
                        outData.ret_f_nn.push_back(fv);
                    } else {
                        outData.app_z_nm.push_back(zv);
                        outData.app_f_nn.push_back(fv);
                    }
                } else if (cols.size() >= 2) {
                    char* e1 = nullptr; char* e2 = nullptr;
                    const double zv = std::strtod(cols[0].c_str(), &e1);
                    const double fv = std::strtod(cols[1].c_str(), &e2);
                    if (e1 == cols[0].c_str() || e2 == cols[1].c_str() || !std::isfinite(zv) || !std::isfinite(fv)) continue;
                    outData.app_z_nm.push_back(zv);
                    outData.app_f_nn.push_back(fv);
                }
            }
            if (outData.app_z_nm.size() < 4) return false;
            outData.z_is_separation = false;
            outData.curve_count = 1;
            outData.active_curve_idx = 0;
            outData.source_label = fname;
            outData.valid = true;
            return true;
        }

        if (bytes.size() < 512) return false;
        const uint16_t stype = detail::read_u16_le(bytes.data() + 18);

        // .pro force-curve series (stype 14 / 15 / 35 / 36)
        if (stype == 36 || stype == 35 || stype == 14 || stype == 15) {
            if (bytes.size() < 524) return false;
            int32_t nsig = 0, nmeas = 0, nph = 0;
            std::memcpy(&nsig, bytes.data() + 512, 4);
            std::memcpy(&nmeas, bytes.data() + 516, 4);
            std::memcpy(&nph, bytes.data() + 520, 4);
            (void)nph;
            if (nsig < 2 || nsig > 16 || nmeas < 1 || nmeas > 4096) return false;

            std::vector<uint8_t> dec;
            bool ok_dec = false;
            for (size_t off = 512; off + 14 < bytes.size(); ++off) {
                const uint8_t cmf = bytes[off + 8];
                const uint8_t flg = bytes[off + 9];
                if ((cmf & 0x0Fu) == 8u && (((static_cast<uint16_t>(cmf) << 8) | flg) % 31u) == 0u) {
                    const uint32_t usz = detail::read_u32_le(bytes.data() + off);
                    const uint32_t csz = detail::read_u32_le(bytes.data() + off + 4);
                    if (usz >= 64u && usz <= detail::kMaxInflateBytes && (usz % 8u) == 0u &&
                        csz >= 6u && off + 8ULL + csz <= bytes.size()) {
                        if (detail::inflate_zlib_stream(bytes.data() + off + 8, csz, usz, dec) && dec.size() == usz) {
                            ok_dec = true;
                            break;
                        }
                    }
                }
            }
            if (!ok_dec) return false;

            const size_t total_dbl = dec.size() / 8ULL;
            const size_t pts_per_sig = total_dbl / static_cast<size_t>(nsig);
            const size_t pts_per_meas = pts_per_sig / static_cast<size_t>(nmeas);
            if (pts_per_meas < 8) return false;

            const int cidx = (std::clamp)(cfg.curve_index, 0, nmeas - 1);
            const double* sig0 = reinterpret_cast<const double*>(dec.data()) + static_cast<size_t>(cidx) * pts_per_meas;
            const double* sig1 = reinterpret_cast<const double*>(dec.data()) + pts_per_sig + static_cast<size_t>(cidx) * pts_per_meas;

            double dmin = sig0[0], dmax = sig0[0];
            size_t turn_idx = 0;
            for (size_t i = 0; i < pts_per_meas; ++i) {
                if (sig0[i] < dmin) { dmin = sig0[i]; turn_idx = i; }
                if (sig0[i] > dmax) dmax = sig0[i];
            }
            const double z_scale_nm = (dmax - dmin < 10.0) ? 1e6 : 1.0;

            const size_t far_cnt = (std::max<size_t>)(3, (turn_idx * 35ULL) / 100ULL);
            double v_far = 0.0;
            for (size_t i = 0; i < far_cnt && i < pts_per_meas; ++i) v_far += sig1[i];
            v_far /= static_cast<double>(far_cnt);

            double max_pos = 0.0, max_neg = 0.0;
            for (size_t i = 0; i < pts_per_meas; ++i) {
                const double dv = sig1[i] - v_far;
                if (dv > max_pos) max_pos = dv;
                if (-dv > max_neg) max_neg = -dv;
            }
            const double pol_sign = (max_neg > 1.5 * max_pos && max_pos < 0.02) ? -1.0 : 1.0;
            const double volt_to_nn = cfg.sensitivity_nm_per_v * cfg.spring_k_n_per_m;

            if (turn_idx < 3 || turn_idx + 3 >= pts_per_meas) turn_idx = pts_per_meas / 2;
            outData.app_z_nm.reserve(turn_idx + 1);
            outData.app_f_nn.reserve(turn_idx + 1);
            for (size_t i = 0; i <= turn_idx; ++i) {
                outData.app_z_nm.push_back((sig0[i] - dmin) * z_scale_nm);
                outData.app_f_nn.push_back(pol_sign * (sig1[i] - v_far) * volt_to_nn);
            }
            outData.ret_z_nm.reserve(pts_per_meas - turn_idx);
            outData.ret_f_nn.reserve(pts_per_meas - turn_idx);
            for (size_t i = turn_idx; i < pts_per_meas; ++i) {
                outData.ret_z_nm.push_back((sig0[i] - dmin) * z_scale_nm);
                outData.ret_f_nn.push_back(pol_sign * (sig1[i] - v_far) * volt_to_nn);
            }
            outData.z_is_separation = true;
            outData.curve_count = nmeas;
            outData.active_curve_idx = cidx;
            outData.source_label = fname;
            outData.valid = true;
            return true;
        }

        // Multi-object .pro QNM (PS-PCL.pro, stype == 7 / DSCOMPRESSED concatenated objects)
        if (stype == 7) {
            std::vector<double> dmt_mpa_vals, diss_ev_vals, indent_nm_vals;
            size_t pos = 0;
            while (pos + 512 <= bytes.size()) {
                const char* m = reinterpret_cast<const char*>(bytes.data() + pos);
                if (std::memcmp(m, "DIGITAL SURF", 12) != 0 && std::memcmp(m, "DSCOMPRESSED", 12) != 0) break;
                char name_raw[31]{};
                std::memcpy(name_raw, bytes.data() + pos + 20, 30);
                const std::string obj_name = detail::ascii_lower(detail::trim_ascii(name_raw));
                int16_t bits = 16;
                int32_t nx_o = 0, ny_o = 0;
                float dz_f = 1.0f;
                uint16_t csz_hdr = 0, psz_hdr = 0;
                std::memcpy(&bits, bytes.data() + pos + 98, 2);
                std::memcpy(&nx_o, bytes.data() + pos + 108, 4);
                std::memcpy(&ny_o, bytes.data() + pos + 112, 4);
                std::memcpy(&dz_f, bytes.data() + pos + 128, 4);
                std::memcpy(&csz_hdr, bytes.data() + pos + 334, 2);
                std::memcpy(&psz_hdr, bytes.data() + pos + 336, 2);
                char dz_unit[17]{};
                std::memcpy(dz_unit, bytes.data() + pos + 212, 16);
                const std::string u_low = detail::ascii_lower(detail::trim_ascii(dz_unit));
                const size_t pay_off = pos + 512ULL + csz_hdr + psz_hdr;
                if (pay_off + 14 > bytes.size() || nx_o <= 0 || ny_o <= 0) break;

                size_t next_pos = bytes.size();
                for (size_t s = pay_off + 12; s + 12 <= bytes.size(); ++s) {
                    if (std::memcmp(bytes.data() + s, "DIGITAL SURF", 12) == 0 ||
                        std::memcmp(bytes.data() + s, "DSCOMPRESSED", 12) == 0) {
                        next_pos = s;
                        break;
                    }
                }
                const uint32_t usz = detail::read_u32_le(bytes.data() + pay_off + 4);
                const uint32_t csz = detail::read_u32_le(bytes.data() + pay_off + 8);
                if (pay_off + 12ULL + csz <= bytes.size() && usz <= detail::kMaxInflateBytes) {
                    std::vector<uint8_t> dec;
                    if (detail::inflate_zlib_stream(bytes.data() + pay_off + 12, csz, usz, dec)) {
                        const size_t cnt = static_cast<size_t>(nx_o) * static_cast<size_t>(ny_o);
                        const size_t bpp = (bits == 16) ? 2ULL : 4ULL;
                        if (dec.size() >= cnt * bpp) {
                            std::vector<double> vals;
                            vals.reserve(cnt);
                            for (size_t i = 0; i < cnt; ++i) {
                                double v = 0.0;
                                if (bits == 16) {
                                    int16_t v16 = 0;
                                    std::memcpy(&v16, dec.data() + i * 2ULL, 2);
                                    if (v16 == -32768) continue;
                                    v = static_cast<double>(v16) * static_cast<double>(dz_f);
                                } else {
                                    int32_t v32 = 0;
                                    std::memcpy(&v32, dec.data() + i * 4ULL, 4);
                                    if (v32 == (-2147483647 - 1)) continue;
                                    v = static_cast<double>(v32) * static_cast<double>(dz_f);
                                }
                                if (std::isfinite(v)) vals.push_back(v);
                            }
                            if (obj_name.find("dmt") != std::string::npos || obj_name.find("modulus") != std::string::npos) {
                                const double to_mpa = (u_low == "pa") ? 1e-6 : ((u_low == "kpa") ? 1e-3 : 1.0);
                                for (double& v : vals) v *= to_mpa;
                                dmt_mpa_vals = std::move(vals);
                            } else if (obj_name.find("dissip") != std::string::npos) {
                                diss_ev_vals = std::move(vals);
                            } else if (obj_name.find("indent") != std::string::npos) {
                                const double to_nm = (u_low == "mm") ? 1e6 : ((u_low == "m") ? 1e9 : 1.0);
                                for (double& v : vals) v *= to_nm;
                                indent_nm_vals = std::move(vals);
                            }
                        }
                    }
                }
                pos = next_pos;
            }
            if (dmt_mpa_vals.empty()) return false;
            const double med_e = (std::max)(1.0, detail::quantile_copy(dmt_mpa_vals, 0.5));
            const double med_ind = indent_nm_vals.empty() ? 8.0 : (std::clamp)(detail::quantile_copy(indent_nm_vals, 0.5), 1.5, 40.0);
            const double med_diss = diss_ev_vals.empty() ? 0.0 : (std::max)(0.0, detail::quantile_copy(diss_ev_vals, 0.5));

            detail::synthesize_dmt_curves(med_e, cfg.tip_radius_nm, cfg.poisson_nu,
                                          cfg.spring_k_n_per_m, 12.0, med_ind, outData);
            outData.ref_dmt_modulus_mpa = med_e;
            outData.ref_dissipation_ev = med_diss;
            outData.source_label = L"PS-PCL.pro (QNM)";
            return true;
        }

        return false;
    } catch (...) {
        outData = ForceCurveData{};
        return false;
    }
}

inline void BuildDefaultForceCurve(
    const std::wstring& samplesDir,
    const ForceCurveConfig& cfg,
    ForceCurveData& outData
) {
    if (!cfg.source_path.empty() && LoadForceCurveFile(cfg.source_path, cfg, outData)) return;
    if (!samplesDir.empty()) {
        std::wstring base = samplesDir;
        if (base.back() != L'\\' && base.back() != L'/') base.push_back(L'\\');
        if (LoadForceCurveFile(base + L"Polymer_AFM_ForceCurve.csv", cfg, outData)) return;
        if (LoadForceCurveFile(base + L"Textile - Series of force curves.pro", cfg, outData)) return;
    }
    detail::synthesize_dmt_curves(1800.0, cfg.tip_radius_nm, cfg.poisson_nu,
                                  cfg.spring_k_n_per_m, 14.5, 10.0, outData);
    outData.source_label = L"Calibrated DMT Polymer Reference";
}

inline ForceCurveResult AnalyzeForceCurve(
    const ForceCurveData& data,
    const ForceCurveConfig& cfg = ForceCurveConfig{}
) {
    ForceCurveResult res;
    if (!data.valid || data.app_z_nm.size() < 6 || data.app_z_nm.size() != data.app_f_nn.size()) {
        return res;
    }

    const size_t n_app = data.app_z_nm.size();
    res.app_z_nm = data.app_z_nm;
    res.app_f_corr_nn.resize(n_app, 0.0);
    res.ret_z_nm = data.ret_z_nm;
    res.ret_f_corr_nn.resize(data.ret_f_nn.size(), 0.0);
    res.curve_count = data.curve_count;
    res.active_curve_idx = data.active_curve_idx;
    res.model_type = (std::clamp)(cfg.model_type, 0, 2);
    res.source_label = data.source_label;

    // 1. Fit linear baseline on outer 35% of Approach (highest Z region)
    std::vector<size_t> order(n_app);
    for (size_t i = 0; i < n_app; ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
        return data.app_z_nm[a] > data.app_z_nm[b];
    });
    const size_t base_cnt = (std::max<size_t>)(4, (n_app * 35ULL) / 100ULL);
    double mx = 0.0, my = 0.0;
    for (size_t k = 0; k < base_cnt; ++k) {
        mx += data.app_z_nm[order[k]];
        my += data.app_f_nn[order[k]];
    }
    mx /= static_cast<double>(base_cnt);
    my /= static_cast<double>(base_cnt);
    double sxx = 0.0, sxy = 0.0;
    for (size_t k = 0; k < base_cnt; ++k) {
        const double dx = data.app_z_nm[order[k]] - mx;
        sxx += dx * dx;
        sxy += dx * (data.app_f_nn[order[k]] - my);
    }
    const double b_slope = (sxx > 1e-18) ? (sxy / sxx) : 0.0;
    const double b_int = my - b_slope * mx;

    double base_var = 0.0;
    for (size_t k = 0; k < base_cnt; ++k) {
        const double r = data.app_f_nn[order[k]] - (b_int + b_slope * data.app_z_nm[order[k]]);
        base_var += r * r;
    }
    const double base_std = std::sqrt(base_var / static_cast<double>((std::max<size_t>)(1, base_cnt - 1)));

    double f_max = -std::numeric_limits<double>::infinity();
    size_t idx_fmax = 0;
    for (size_t i = 0; i < n_app; ++i) {
        res.app_f_corr_nn[i] = data.app_f_nn[i] - (b_int + b_slope * data.app_z_nm[i]);
        if (res.app_f_corr_nn[i] > f_max) {
            f_max = res.app_f_corr_nn[i];
            idx_fmax = i;
        }
    }
    double ret_min_f = 0.0;
    for (size_t i = 0; i < data.ret_f_nn.size() && i < data.ret_z_nm.size(); ++i) {
        res.ret_f_corr_nn[i] = data.ret_f_nn[i] - (b_int + b_slope * data.ret_z_nm[i]);
        if (res.ret_f_corr_nn[i] < ret_min_f) ret_min_f = res.ret_f_corr_nn[i];
    }
    res.max_force_nn = (std::max)(0.0, f_max);
    res.adhesion_force_nn = (std::max)(0.0, -ret_min_f);

    // 2. Locate contact point z0 where corrected approach force crosses noise threshold toward F_max
    const double f_thr = (std::max)(3.5 * base_std, 0.02 * (std::max)(f_max, 1e-6));
    size_t contact_pos = 0;
    bool found_c = false;
    for (size_t k = base_cnt; k < n_app; ++k) {
        const size_t i = order[k];
        if (res.app_f_corr_nn[i] > f_thr) {
            // Check that subsequent points stay mostly positive
            size_t pos_ahead = 0, chk = 0;
            for (size_t m = k; m < (std::min)(n_app, k + 5); ++m) {
                ++chk;
                if (res.app_f_corr_nn[order[m]] > 0.0) ++pos_ahead;
            }
            if (pos_ahead * 2 >= chk) {
                contact_pos = i;
                found_c = true;
                break;
            }
        }
    }
    if (!found_c) contact_pos = idx_fmax;
    res.contact_z0_nm = data.app_z_nm[contact_pos];

    double app_min_near = 0.0;
    for (size_t i = 0; i < n_app; ++i) {
        if (data.app_z_nm[i] >= res.contact_z0_nm - 5.0 && data.app_z_nm[i] <= res.contact_z0_nm + 15.0) {
            if (res.app_f_corr_nn[i] < app_min_near) app_min_near = res.app_f_corr_nn[i];
        }
    }
    res.snap_in_nn = (std::max)(0.0, -app_min_near);

    // 3. Dissipation hysteresis energy |int F_app dz - int F_ret dz| (1 nN * 1 nm = 1 aJ)
    auto trapz = [](const std::vector<double>& x, const std::vector<double>& y) -> double {
        double area = 0.0;
        const size_t m = (std::min)(x.size(), y.size());
        for (size_t i = 1; i < m; ++i) {
            area += 0.5 * (y[i - 1] + y[i]) * (x[i] - x[i - 1]);
        }
        return area;
    };
    if (data.ret_z_nm.size() >= 4 && res.ret_f_corr_nn.size() == data.ret_z_nm.size()) {
        const double w_app = trapz(res.app_z_nm, res.app_f_corr_nn);
        const double w_ret = trapz(res.ret_z_nm, res.ret_f_corr_nn);
        res.dissipation_aj = std::abs(w_app + w_ret);
    }

    // 4. Compute tip-sample separation z_sep and locate contact point z0
    const double k_spr = (std::max)(cfg.spring_k_n_per_m, 1e-4);
    std::vector<double> z_sep(n_app, 0.0);
    for (size_t i = 0; i < n_app; ++i) {
        z_sep[i] = data.z_is_separation ? data.app_z_nm[i]
                                        : (data.app_z_nm[i] + res.app_f_corr_nn[i] / k_spr);
    }

    const double f_adh = (res.model_type == 1) ? res.adhesion_force_nn : 0.0;
    const double pow_exp = (res.model_type == 2) ? 2.0 : 1.5;
    const double f_lo = ((std::clamp)(cfg.fit_min_pct, 0.0, 90.0) / 100.0) * (std::max)(res.max_force_nn, 0.0);
    const double f_hi = ((std::clamp)(cfg.fit_max_pct, cfg.fit_min_pct + 5.0, 100.0) / 100.0) * (std::max)(res.max_force_nn, 0.0);

    // Refine z0 using 2-parameter linearization: (F + f_adh)^(1/p) = a + b * (-z_sep) = b * (z0_eff - z_sep)
    double z0_eff = z_sep[contact_pos];
    if (res.max_force_nn > 1e-9) {
        std::vector<double> lin_neg_z, lin_w;
        for (size_t k = 0; k < n_app; ++k) {
            const size_t i = order[k];
            const double f = res.app_f_corr_nn[i];
            if (z_sep[i] <= z_sep[contact_pos] + 35.0 && f >= f_lo && f <= f_hi && (f + f_adh) > 1e-9) {
                lin_neg_z.push_back(-z_sep[i]);
                lin_w.push_back(std::pow(f + f_adh, 1.0 / pow_exp));
            }
        }
        if (lin_neg_z.size() >= 4) {
            double mx_z = 0.0, mw = 0.0;
            for (size_t i = 0; i < lin_neg_z.size(); ++i) {
                mx_z += lin_neg_z[i];
                mw += lin_w[i];
            }
            mx_z /= static_cast<double>(lin_neg_z.size());
            mw /= static_cast<double>(lin_w.size());
            double sxx_z = 0.0, sxw = 0.0;
            for (size_t i = 0; i < lin_neg_z.size(); ++i) {
                const double dz_l = lin_neg_z[i] - mx_z;
                sxx_z += dz_l * dz_l;
                sxw += dz_l * (lin_w[i] - mw);
            }
            if (sxx_z > 1e-12) {
                const double b_lin = sxw / sxx_z;
                const double a_lin = mw - b_lin * mx_z;
                if (b_lin > 1e-6) {
                    const double z0_cand = a_lin / b_lin;
                    double min_sep = z_sep[0];
                    for (double zs : z_sep) if (zs < min_sep) min_sep = zs;
                    if (std::isfinite(z0_cand) && z0_cand > min_sep + 0.1 &&
                        std::abs(z0_cand - z_sep[contact_pos]) <= 40.0) {
                        z0_eff = z0_cand;
                    }
                }
            }
        }
    }
    res.contact_z0_nm = z0_eff;

    std::vector<std::pair<double, double>> contact_pts;
    contact_pts.reserve(n_app);
    for (size_t i = 0; i < n_app; ++i) {
        const double delta = z0_eff - z_sep[i];
        const double f = res.app_f_corr_nn[i];
        if (delta > 0.0 && (f > 0.0 || (res.model_type == 1 && (f + f_adh) > 0.0 && z_sep[i] <= z0_eff))) {
            contact_pts.push_back({delta, f});
        }
    }
    if (contact_pts.size() < 4 && !data.z_is_separation) {
        contact_pts.clear();
        for (size_t i = 0; i < n_app; ++i) {
            const double dz = res.contact_z0_nm - data.app_z_nm[i];
            const double f = res.app_f_corr_nn[i];
            if (dz > 0.0 && f > 0.0) contact_pts.push_back({dz, f});
        }
    }
    std::sort(contact_pts.begin(), contact_pts.end(), [](const auto& a, const auto& b) {
        return a.first < b.first;
    });

    res.indent_nm.resize(contact_pts.size());
    res.indent_f_nn.resize(contact_pts.size());
    for (size_t i = 0; i < contact_pts.size(); ++i) {
        res.indent_nm[i] = contact_pts[i].first;
        res.indent_f_nn[i] = contact_pts[i].second;
    }
    if (!res.indent_nm.empty()) res.max_indent_nm = res.indent_nm.back();

    // 5. Fit contact mechanics model over [fit_min_pct% .. fit_max_pct%] of F_max
    if (contact_pts.size() >= 3 && res.max_force_nn > 1e-9) {
        std::vector<double> xs, ys;
        for (const auto& pt : contact_pts) {
            if (pt.second >= f_lo && pt.second <= f_hi && (pt.second + f_adh) > 0.0) {
                xs.push_back(std::pow(pt.first, pow_exp));
                ys.push_back(pt.second + f_adh);
            }
        }
        if (xs.size() < 3) {
            xs.clear(); ys.clear();
            for (const auto& pt : contact_pts) {
                if ((pt.second + f_adh) > 0.0) {
                    xs.push_back(std::pow(pt.first, pow_exp));
                    ys.push_back(pt.second + f_adh);
                }
            }
        }

        double slope_model = 0.0;
        double sum_xy = 0.0, sum_xx = 0.0;
        for (size_t i = 0; i < xs.size(); ++i) {
            sum_xy += xs[i] * ys[i];
            sum_xx += xs[i] * xs[i];
        }
        if (sum_xx > 1e-18) slope_model = (std::max)(0.0, sum_xy / sum_xx);

        const double nu = (std::clamp)(cfg.poisson_nu, 0.0, 0.499);
        double geom = 1.0;
        if (res.model_type == 2) {
            const double rad = (std::clamp)(cfg.cone_half_angle_deg, 1.0, 85.0) * detail::kPi / 180.0;
            geom = (2.0 / detail::kPi) * std::tan(rad);
        } else {
            geom = (4.0 / 3.0) * std::sqrt((std::max)(cfg.tip_radius_nm, 0.5));
        }
        const double e_star = slope_model / (std::max)(geom, 1e-12); // nN/nm^2 = GPa
        res.youngs_modulus_mpa = e_star * (1.0 - nu * nu) * 1000.0;

        // Evaluate fit curve & R^2
        res.fit_f_nn.resize(contact_pts.size());
        double my_fit = 0.0;
        for (double y : ys) my_fit += y;
        if (!ys.empty()) my_fit /= static_cast<double>(ys.size());
        double ss_tot = 0.0, ss_res = 0.0;
        for (size_t i = 0; i < xs.size(); ++i) {
            const double y_hat = slope_model * xs[i];
            ss_tot += (ys[i] - my_fit) * (ys[i] - my_fit);
            ss_res += (ys[i] - y_hat) * (ys[i] - y_hat);
        }
        res.r_squared = (ss_tot > 1e-18) ? (std::clamp)(1.0 - ss_res / ss_tot, -1.0, 1.0) : 0.0;
        for (size_t i = 0; i < contact_pts.size(); ++i) {
            res.fit_f_nn[i] = slope_model * std::pow(contact_pts[i].first, pow_exp) - f_adh;
        }

        // Unloading / top-regime stiffness dF/ddelta over [65%..95%] F_max
        double sx_k = 0.0, sy_k = 0.0;
        size_t cnt_k = 0;
        for (const auto& pt : contact_pts) {
            if (pt.second >= 0.65 * res.max_force_nn && pt.second <= 0.95 * res.max_force_nn) {
                sx_k += pt.first;
                sy_k += pt.second;
                ++cnt_k;
            }
        }
        if (cnt_k >= 2) {
            sx_k /= static_cast<double>(cnt_k);
            sy_k /= static_cast<double>(cnt_k);
            double sxx_k = 0.0, sxy_k = 0.0;
            for (const auto& pt : contact_pts) {
                if (pt.second >= 0.65 * res.max_force_nn && pt.second <= 0.95 * res.max_force_nn) {
                    const double dx = pt.first - sx_k;
                    sxx_k += dx * dx;
                    sxy_k += dx * (pt.second - sy_k);
                }
            }
            if (sxx_k > 1e-18) res.stiffness_n_per_m = (std::max)(0.0, sxy_k / sxx_k);
        }
    }

    if (data.ref_dmt_modulus_mpa > 0.0 && res.youngs_modulus_mpa <= 0.0) {
        res.youngs_modulus_mpa = data.ref_dmt_modulus_mpa;
    }
    res.valid = true;
    return res;
}

inline bool ExportForceCurveCsv(
    const std::wstring& filepath,
    const ForceCurveData& data,
    const ForceCurveResult& res,
    const ForceCurveConfig& cfg
) {
    if (filepath.empty() || !res.valid) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "metric,value,unit\r\n";
    oss << "model," << (cfg.model_type == 0 ? "Hertz" : (cfg.model_type == 2 ? "Sneddon" : "DMT")) << ",type\r\n";
    oss << "youngs_modulus," << res.youngs_modulus_mpa << ",MPa\r\n";
    oss << "adhesion_force," << res.adhesion_force_nn << ",nN\r\n";
    oss << "snap_in," << res.snap_in_nn << ",nN\r\n";
    oss << "dissipation," << res.dissipation_aj << ",aJ\r\n";
    oss << "stiffness," << res.stiffness_n_per_m << ",N/m\r\n";
    oss << "max_indent," << res.max_indent_nm << ",nm\r\n";
    oss << "r_squared," << res.r_squared << ",1\r\n\r\n";
    oss << "Phase,Z_nm,Force_corr_nN\r\n";
    for (size_t i = 0; i < res.app_z_nm.size() && i < res.app_f_corr_nn.size(); ++i) {
        oss << "Approach," << res.app_z_nm[i] << "," << res.app_f_corr_nn[i] << "\r\n";
    }
    for (size_t i = 0; i < data.ret_z_nm.size() && i < res.ret_f_corr_nn.size(); ++i) {
        oss << "Retract," << data.ret_z_nm[i] << "," << res.ret_f_corr_nn[i] << "\r\n";
    }
    const std::string body = oss.str();
    const size_t nw = fwrite(body.data(), 1, body.size(), fp);
    fclose(fp);
    return nw == body.size();
}

// ============================================================================
// 21B: Fiber Analysis Implementation
// ============================================================================

namespace detail {

// 1D Felzenszwalb-Huttenlocher exact squared Euclidean distance transform
inline void edt_1d(
    const double* f,
    double* d,
    int n,
    std::vector<int>& v,
    std::vector<double>& z
) {
    v[0] = 0;
    z[0] = -1e30;
    z[1] = 1e30;
    int k = 0;
    for (int q = 1; q < n; ++q) {
        double s = 0.0;
        for (;;) {
            const int r = v[static_cast<size_t>(k)];
            s = ((f[q] + static_cast<double>(q * q)) - (f[r] + static_cast<double>(r * r))) /
                static_cast<double>(2 * (q - r));
            if (s <= z[static_cast<size_t>(k)]) {
                --k;
                if (k < 0) { k = 0; break; }
            } else {
                break;
            }
        }
        ++k;
        v[static_cast<size_t>(k)] = q;
        z[static_cast<size_t>(k)] = s;
        z[static_cast<size_t>(k + 1)] = 1e30;
    }
    k = 0;
    for (int q = 0; q < n; ++q) {
        while (z[static_cast<size_t>(k + 1)] < static_cast<double>(q)) ++k;
        const int r = v[static_cast<size_t>(k)];
        const double dq = static_cast<double>(q - r);
        d[q] = dq * dq + f[r];
    }
}

inline void compute_2d_edt(
    const std::vector<uint8_t>& fg_mask,
    int nx,
    int ny,
    double avg_px_um,
    std::vector<float>& out_edt_um
) {
    const size_t total = static_cast<size_t>(nx) * ny;
    out_edt_um.assign(total, 0.0f);
    // Pad by 1px border of 0 (background) so regions touching image edges remain bounded
    const int wp = nx + 2;
    const int hp = ny + 2;
    std::vector<double> dt(static_cast<size_t>(wp) * hp, 0.0);
    constexpr double kInf = 1e20;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            if (fg_mask[static_cast<size_t>(y) * nx + x]) {
                dt[static_cast<size_t>(y + 1) * wp + (x + 1)] = kInf;
            }
        }
    }

    const int max_n = (std::max)(wp, hp);
    std::vector<double> f(static_cast<size_t>(max_n)), d(static_cast<size_t>(max_n)), z(static_cast<size_t>(max_n + 2));
    std::vector<int> v(static_cast<size_t>(max_n + 1));

    for (int x = 0; x < wp; ++x) {
        for (int y = 0; y < hp; ++y) f[static_cast<size_t>(y)] = dt[static_cast<size_t>(y) * wp + x];
        edt_1d(f.data(), d.data(), hp, v, z);
        for (int y = 0; y < hp; ++y) dt[static_cast<size_t>(y) * wp + x] = d[static_cast<size_t>(y)];
    }
    for (int y = 0; y < hp; ++y) {
        for (int x = 0; x < wp; ++x) f[static_cast<size_t>(x)] = dt[static_cast<size_t>(y) * wp + x];
        edt_1d(f.data(), d.data(), wp, v, z);
        if (y >= 1 && y <= ny) {
            for (int x = 1; x <= nx; ++x) {
                const size_t idx = static_cast<size_t>(y - 1) * nx + (x - 1);
                out_edt_um[idx] = fg_mask[idx]
                    ? static_cast<float>(std::sqrt((std::max)(0.0, d[static_cast<size_t>(x)])) * avg_px_um)
                    : 0.0f;
            }
        }
    }
}

inline void separable_gaussian(std::vector<double>& img, int nx, int ny, double sigma) {
    if (sigma <= 0.1 || nx < 3 || ny < 3) return;
    const int rad = (std::clamp)(static_cast<int>(std::ceil(2.5 * sigma)), 1, 8);
    std::vector<double> kern(static_cast<size_t>(2 * rad + 1));
    double ksum = 0.0;
    const double inv2s2 = 1.0 / (2.0 * sigma * sigma);
    for (int k = -rad; k <= rad; ++k) {
        const double w = std::exp(-static_cast<double>(k * k) * inv2s2);
        kern[static_cast<size_t>(k + rad)] = w;
        ksum += w;
    }
    for (double& w : kern) w /= ksum;

    std::vector<double> tmp(img.size());
    for (int y = 0; y < ny; ++y) {
        const double* r_in = img.data() + static_cast<size_t>(y) * nx;
        double* r_out = tmp.data() + static_cast<size_t>(y) * nx;
        for (int x = 0; x < nx; ++x) {
            double acc = 0.0;
            for (int k = -rad; k <= rad; ++k) {
                const int xx = (std::clamp)(x + k, 0, nx - 1);
                acc += kern[static_cast<size_t>(k + rad)] * r_in[xx];
            }
            r_out[x] = acc;
        }
    }
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            double acc = 0.0;
            for (int k = -rad; k <= rad; ++k) {
                const int yy = (std::clamp)(y + k, 0, ny - 1);
                acc += kern[static_cast<size_t>(k + rad)] * tmp[static_cast<size_t>(yy) * nx + x];
            }
            img[static_cast<size_t>(y) * nx + x] = acc;
        }
    }
}

inline void zhang_suen_thinning(std::vector<uint8_t>& skel, int nx, int ny) {
    std::vector<uint8_t> del(skel.size(), 0);
    auto nb8 = [&](int x, int y, uint8_t p[8]) {
        p[0] = skel[static_cast<size_t>(y - 1) * nx + x];
        p[1] = skel[static_cast<size_t>(y - 1) * nx + (x + 1)];
        p[2] = skel[static_cast<size_t>(y) * nx + (x + 1)];
        p[3] = skel[static_cast<size_t>(y + 1) * nx + (x + 1)];
        p[4] = skel[static_cast<size_t>(y + 1) * nx + x];
        p[5] = skel[static_cast<size_t>(y + 1) * nx + (x - 1)];
        p[6] = skel[static_cast<size_t>(y) * nx + (x - 1)];
        p[7] = skel[static_cast<size_t>(y - 1) * nx + (x - 1)];
    };
    for (int iter = 0; iter < 120; ++iter) {
        bool changed = false;
        for (int step = 0; step < 2; ++step) {
            std::fill(del.begin(), del.end(), 0);
            for (int y = 1; y < ny - 1; ++y) {
                for (int x = 1; x < nx - 1; ++x) {
                    const size_t idx = static_cast<size_t>(y) * nx + x;
                    if (!skel[idx]) continue;
                    uint8_t p[8]{};
                    nb8(x, y, p);
                    int b = 0, a = 0;
                    for (int k = 0; k < 8; ++k) {
                        b += p[k];
                        if (p[k] == 0 && p[(k + 1) & 7] == 1) ++a;
                    }
                    if (b < 2 || b > 6 || a != 1) continue;
                    const bool c1 = (step == 0) ? ((p[0] * p[2] * p[4]) == 0) : ((p[0] * p[2] * p[6]) == 0);
                    const bool c2 = (step == 0) ? ((p[2] * p[4] * p[6]) == 0) : ((p[0] * p[4] * p[6]) == 0);
                    if (c1 && c2) { del[idx] = 1; changed = true; }
                }
            }
            for (size_t i = 0; i < skel.size(); ++i) if (del[i]) skel[i] = 0;
        }
        if (!changed) break;
    }
}

} // namespace detail

inline FiberAnalysisResult AnalyzeFibers(
    const double* z_um,
    int nx,
    int ny,
    double dx_um,
    double dy_um,
    const FiberAnalysisConfig& cfg = FiberAnalysisConfig{}
) {
    FiberAnalysisResult res;
    if (!z_um || nx < 12 || ny < 12) return res;

    const double dx_s = (std::isfinite(dx_um) && dx_um > 0.0) ? dx_um : 1.0;
    const double dy_s = (std::isfinite(dy_um) && dy_um > 0.0) ? dy_um : dx_s;

    // 1. Downsample to <= 320 max dim for < 35 ms execution on 1024x1024
    const int max_d = (std::max)(nx, ny);
    const double scale = (max_d > 320) ? (320.0 / static_cast<double>(max_d)) : 1.0;
    const int wn = (std::max)(12, static_cast<int>(std::llround(nx * scale)));
    const int hn = (std::max)(12, static_cast<int>(std::llround(ny * scale)));
    const double wx_um = (nx > 1) ? (dx_s * static_cast<double>(nx - 1) / static_cast<double>(wn - 1)) : dx_s;
    const double wy_um = (ny > 1) ? (dy_s * static_cast<double>(ny - 1) / static_cast<double>(hn - 1)) : dy_s;

    std::vector<double> fin_samp;
    fin_samp.reserve(static_cast<size_t>(wn) * hn);
    std::vector<double> gray(static_cast<size_t>(wn) * hn, 0.0);
    for (int y = 0; y < hn; ++y) {
        const int sy = (hn > 1) ? static_cast<int>(std::llround(static_cast<double>(y) * (ny - 1) / (hn - 1))) : 0;
        for (int x = 0; x < wn; ++x) {
            const int sx = (wn > 1) ? static_cast<int>(std::llround(static_cast<double>(x) * (nx - 1) / (wn - 1))) : 0;
            const double v = z_um[static_cast<size_t>(sy) * nx + sx];
            gray[static_cast<size_t>(y) * wn + x] = v;
            if (std::isfinite(v)) fin_samp.push_back(v);
        }
    }
    if (fin_samp.size() < 16) return res;
    std::sort(fin_samp.begin(), fin_samp.end());
    const double med_v = fin_samp[fin_samp.size() / 2];
    const double z_lo = fin_samp[fin_samp.size() / 100];
    const double z_hi = fin_samp[(fin_samp.size() * 99ULL) / 100ULL];
    const double z_span = (std::max)(z_hi - z_lo, 1e-12);

    res.nx = wn;
    res.ny = hn;
    res.dx_um = wx_um;
    res.dy_um = wy_um;
    res.bg_gray_norm.resize(gray.size());
    for (size_t i = 0; i < gray.size(); ++i) {
        if (!std::isfinite(gray[i])) gray[i] = med_v;
        res.bg_gray_norm[i] = static_cast<float>((std::clamp)((gray[i] - z_lo) / z_span, 0.0, 1.0));
        if (cfg.invert_dark_fibers) gray[i] = -gray[i];
    }

    // 2. Smooth + Otsu / percentile threshold + 3x3 morphological open/close
    detail::separable_gaussian(gray, wn, hn, cfg.smooth_sigma);
    double gmin = gray[0], gmax = gray[0];
    for (double v : gray) {
        if (v < gmin) gmin = v;
        if (v > gmax) gmax = v;
    }
    const double gspan = gmax - gmin;
    if (gspan <= 1e-12) return res;

    double thr = gmin + ((std::clamp)(cfg.threshold_pct, 5.0, 95.0) / 100.0) * gspan;
    if (cfg.auto_otsu) {
        int hist[256]{};
        for (double v : gray) {
            const int b = (std::clamp)(static_cast<int>(((v - gmin) / gspan) * 255.0), 0, 255);
            ++hist[b];
        }
        const double total_p = static_cast<double>(gray.size());
        double sum_all = 0.0;
        for (int b = 0; b < 256; ++b) sum_all += static_cast<double>(b) * hist[b];
        double sum_b = 0.0, w_b = 0.0, best_var = -1.0;
        int best_b = 128;
        for (int b = 0; b < 256; ++b) {
            w_b += hist[b];
            if (w_b <= 0.0) continue;
            const double w_f = total_p - w_b;
            if (w_f <= 0.0) break;
            sum_b += static_cast<double>(b) * hist[b];
            const double m_b = sum_b / w_b;
            const double m_f = (sum_all - sum_b) / w_f;
            const double vb = w_b * w_f * (m_b - m_f) * (m_b - m_f);
            if (vb > best_var) { best_var = vb; best_b = b; }
        }
        thr = gmin + (static_cast<double>(best_b) / 255.0) * gspan;
    }

    std::vector<uint8_t> mask(gray.size(), 0);
    size_t fg_init = 0;
    for (size_t i = 0; i < gray.size(); ++i) {
        if (gray[i] >= thr) {
            mask[i] = 1;
            ++fg_init;
        }
    }

    // If initial Otsu foreground covers >65% of image (e.g. flat plateau step), switch to 9x9 local top-hat ridge segmentation
    if (fg_init * 100ULL > gray.size() * 65ULL) {
        std::vector<double> box9(gray.size(), 0.0);
        for (int y = 0; y < hn; ++y) {
            for (int x = 0; x < wn; ++x) {
                double s = 0.0;
                int c = 0;
                for (int dy = -4; dy <= 4; ++dy) {
                    const int yy = (std::clamp)(y + dy, 0, hn - 1);
                    for (int dx = -4; dx <= 4; ++dx) {
                        const int xx = (std::clamp)(x + dx, 0, wn - 1);
                        s += gray[static_cast<size_t>(yy) * wn + xx];
                        ++c;
                    }
                }
                box9[static_cast<size_t>(y) * wn + x] = s / static_cast<double>(c);
            }
        }
        std::vector<double> top_hat(gray.size(), 0.0);
        double th_mean = 0.0;
        for (size_t i = 0; i < gray.size(); ++i) {
            top_hat[i] = gray[i] - box9[i];
            th_mean += top_hat[i];
        }
        th_mean /= static_cast<double>(gray.size());
        double th_var = 0.0;
        for (double v : top_hat) th_var += (v - th_mean) * (v - th_mean);
        const double th_std = std::sqrt(th_var / static_cast<double>(gray.size()));
        const double local_thr = (std::max)(th_mean + 0.85 * th_std, 0.04 * gspan);
        for (size_t i = 0; i < gray.size(); ++i) {
            mask[i] = (top_hat[i] > local_thr) ? 1 : 0;
        }
    }

    auto morph3x3 = [&](bool dilate) {
        std::vector<uint8_t> tmp(mask.size(), 0);
        for (int y = 0; y < hn; ++y) {
            for (int x = 0; x < wn; ++x) {
                uint8_t val = dilate ? 0 : 1;
                for (int dy = -1; dy <= 1; ++dy) {
                    const int yy = (std::clamp)(y + dy, 0, hn - 1);
                    for (int dx = -1; dx <= 1; ++dx) {
                        const int xx = (std::clamp)(x + dx, 0, wn - 1);
                        const uint8_t m = mask[static_cast<size_t>(yy) * wn + xx];
                        if (dilate) val |= m;
                        else val &= m;
                    }
                }
                tmp[static_cast<size_t>(y) * wn + x] = val;
            }
        }
        mask.swap(tmp);
    };
    morph3x3(true); morph3x3(false); // closing
    morph3x3(false); morph3x3(true); // opening

    size_t fg_cnt = 0;
    for (uint8_t m : mask) fg_cnt += m;
    res.fiber_mask = mask;
    res.porosity_pct = 100.0 * static_cast<double>(mask.size() - fg_cnt) / static_cast<double>(mask.size());
    if (fg_cnt < 8) return res;

    // 3. Exact 2D EDT + Zhang-Suen thinning + spur prune + junctions
    const double avg_px = 0.5 * (wx_um + wy_um);
    detail::compute_2d_edt(mask, wn, hn, avg_px, res.edt_um);

    res.skeleton_mask = mask;
    detail::zhang_suen_thinning(res.skeleton_mask, wn, hn);

    const int spur_iters = (std::clamp)(cfg.min_branch_px, 0, 16);
    for (int it = 0; it < spur_iters; ++it) {
        std::vector<size_t> tips;
        for (int y = 1; y < hn - 1; ++y) {
            for (int x = 1; x < wn - 1; ++x) {
                const size_t idx = static_cast<size_t>(y) * wn + x;
                if (!res.skeleton_mask[idx]) continue;
                int nb = 0;
                for (int dy = -1; dy <= 1; ++dy) {
                    for (int dx = -1; dx <= 1; ++dx) {
                        if (dx != 0 || dy != 0) nb += res.skeleton_mask[static_cast<size_t>(y + dy) * wn + (x + dx)];
                    }
                }
                if (nb <= 1) tips.push_back(idx);
            }
        }
        if (tips.empty()) break;
        for (size_t idx : tips) res.skeleton_mask[idx] = 0;
    }

    // 4. Structure tensor orientation on smoothed intensity field
    std::vector<double> jxx(gray.size(), 0.0), jxy(gray.size(), 0.0), jyy(gray.size(), 0.0);
    for (int y = 1; y < hn - 1; ++y) {
        for (int x = 1; x < wn - 1; ++x) {
            const double gx = 0.5 * (gray[static_cast<size_t>(y) * wn + (x + 1)] - gray[static_cast<size_t>(y) * wn + (x - 1)]) / wx_um;
            const double gy = 0.5 * (gray[static_cast<size_t>(y + 1) * wn + x] - gray[static_cast<size_t>(y - 1) * wn + x]) / wy_um;
            const size_t idx = static_cast<size_t>(y) * wn + x;
            jxx[idx] = gx * gx;
            jxy[idx] = gx * gy;
            jyy[idx] = gy * gy;
        }
    }
    detail::separable_gaussian(jxx, wn, hn, 2.0);
    detail::separable_gaussian(jxy, wn, hn, 2.0);
    detail::separable_gaussian(jyy, wn, hn, 2.0);

    // 5. Collect skeleton metrics, junctions, nematic order S, diameter histogram & 18-sector rose
    std::vector<double> diams;
    double sum_cos2 = 0.0, sum_sin2 = 0.0, len_um = 0.0;
    res.rose_sectors_18.fill(0.0);

    for (int y = 1; y < hn - 1; ++y) {
        for (int x = 1; x < wn - 1; ++x) {
            const size_t idx = static_cast<size_t>(y) * wn + x;
            if (!res.skeleton_mask[idx]) continue;

            uint8_t p[8]{};
            p[0] = res.skeleton_mask[static_cast<size_t>(y - 1) * wn + x];
            p[1] = res.skeleton_mask[static_cast<size_t>(y - 1) * wn + (x + 1)];
            p[2] = res.skeleton_mask[static_cast<size_t>(y) * wn + (x + 1)];
            p[3] = res.skeleton_mask[static_cast<size_t>(y + 1) * wn + (x + 1)];
            p[4] = res.skeleton_mask[static_cast<size_t>(y + 1) * wn + x];
            p[5] = res.skeleton_mask[static_cast<size_t>(y + 1) * wn + (x - 1)];
            p[6] = res.skeleton_mask[static_cast<size_t>(y) * wn + (x - 1)];
            p[7] = res.skeleton_mask[static_cast<size_t>(y - 1) * wn + (x - 1)];
            int trans = 0, nb_cnt = 0;
            for (int k = 0; k < 8; ++k) {
                nb_cnt += p[k];
                if (p[k] == 0 && p[(k + 1) & 7] == 1) ++trans;
            }
            if (trans >= 3 || nb_cnt >= 3) {
                res.junction_pts.push_back({x, y});
            }

            const double diam = 2.0 * static_cast<double>(res.edt_um[idx]);
            // Fiber axis is perpendicular to dominant gradient direction
            double ang_rad = 0.5 * std::atan2(2.0 * jxy[idx], jxx[idx] - jyy[idx]) + 0.5 * detail::kPi;
            double ang_deg = std::fmod(ang_rad * 180.0 / detail::kPi, 180.0);
            if (ang_deg < 0.0) ang_deg += 180.0;

            res.skeleton_pts.push_back({x, y, diam, ang_deg});
            const bool inside_margin = (wn <= 6 || hn <= 6) || (x >= 2 && x < wn - 2 && y >= 2 && y < hn - 2);
            if (inside_margin && diam > 0.0) diams.push_back(diam);

            const double two_th = 2.0 * (ang_deg * detail::kPi / 180.0);
            sum_cos2 += std::cos(two_th);
            sum_sin2 += std::sin(two_th);
            const int sec = (std::clamp)(static_cast<int>(std::floor(ang_deg / 10.0)), 0, 17);
            res.rose_sectors_18[static_cast<size_t>(sec)] += 1.0;

            // Count half-step arc lengths to 8-neighbors
            for (int k = 0; k < 8; ++k) {
                if (p[k]) {
                    const double step_l = (k % 2 == 0)
                        ? ((k == 0 || k == 4) ? wy_um : wx_um)
                        : std::hypot(wx_um, wy_um);
                    len_um += 0.5 * step_l;
                }
            }
        }
    }

    if (res.skeleton_pts.empty() || diams.empty()) return res;

    res.junction_count = static_cast<int>(res.junction_pts.size());
    res.total_length_um = len_um;

    const double inv_n = 1.0 / static_cast<double>(res.skeleton_pts.size());
    const double cm = sum_cos2 * inv_n, sm = sum_sin2 * inv_n;
    res.order_param_S = (std::clamp)(std::hypot(cm, sm), 0.0, 1.0);
    double dom_deg = std::fmod(0.5 * std::atan2(sm, cm) * 180.0 / detail::kPi, 180.0);
    if (dom_deg < 0.0) dom_deg += 180.0;
    res.dominant_angle_deg = dom_deg;
    for (double& s : res.rose_sectors_18) s *= 100.0 * inv_n;

    std::sort(diams.begin(), diams.end());
    double sum_d = 0.0;
    for (double d : diams) sum_d += d;
    res.mean_diam_um = sum_d / static_cast<double>(diams.size());
    res.median_diam_um = diams[diams.size() / 2];
    res.min_diam_um = diams.front();
    res.max_diam_um = diams.back();
    double var_d = 0.0;
    for (double d : diams) var_d += (d - res.mean_diam_um) * (d - res.mean_diam_um);
    res.std_diam_um = std::sqrt(var_d / static_cast<double>((std::max<size_t>)(1, diams.size() - 1)));

    const int nbins = (std::clamp)(cfg.hist_bins, 4, 64);
    const double dlo = res.min_diam_um;
    const double dhi = (res.max_diam_um - dlo > 1e-9) ? res.max_diam_um : (dlo + avg_px);
    const double bw = (dhi - dlo) / static_cast<double>(nbins);
    res.hist_centers_um.resize(static_cast<size_t>(nbins));
    res.hist_counts.assign(static_cast<size_t>(nbins), 0.0);
    res.hist_fit.assign(static_cast<size_t>(nbins), 0.0);
    for (int b = 0; b < nbins; ++b) {
        res.hist_centers_um[static_cast<size_t>(b)] = dlo + (static_cast<double>(b) + 0.5) * bw;
    }
    for (double d : diams) {
        const int b = (std::clamp)(static_cast<int>(std::floor((d - dlo) / bw)), 0, nbins - 1);
        res.hist_counts[static_cast<size_t>(b)] += 1.0;
    }
    const double sig = (std::max)(res.std_diam_um, bw * 0.5);
    const double g_scale = static_cast<double>(diams.size()) * bw / (sig * std::sqrt(2.0 * detail::kPi));
    for (int b = 0; b < nbins; ++b) {
        const double dz = (res.hist_centers_um[static_cast<size_t>(b)] - res.mean_diam_um) / sig;
        res.hist_fit[static_cast<size_t>(b)] = g_scale * std::exp(-0.5 * dz * dz);
    }

    res.valid = true;
    return res;
}

inline bool ExportFiberSummaryCsv(
    const std::wstring& filepath,
    const FiberAnalysisResult& res
) {
    if (filepath.empty() || !res.valid) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "metric,value,unit\r\n";
    oss << "mean_diam," << res.mean_diam_um << ",um\r\n";
    oss << "median_diam," << res.median_diam_um << ",um\r\n";
    oss << "std_diam," << res.std_diam_um << ",um\r\n";
    oss << "min_diam," << res.min_diam_um << ",um\r\n";
    oss << "max_diam," << res.max_diam_um << ",um\r\n";
    oss << "dominant_angle," << res.dominant_angle_deg << ",deg\r\n";
    oss << "order_param_S," << res.order_param_S << ",1\r\n";
    oss << "total_length," << res.total_length_um << ",um\r\n";
    oss << "porosity," << res.porosity_pct << ",%\r\n";
    oss << "junction_count," << res.junction_count << ",count\r\n\r\n";
    oss << "bin_center_um,count,gaussian_fit\r\n";
    for (size_t i = 0; i < res.hist_centers_um.size(); ++i) {
        oss << res.hist_centers_um[i] << "," << res.hist_counts[i] << "," << res.hist_fit[i] << "\r\n";
    }
    const std::string body = oss.str();
    const size_t nw = fwrite(body.data(), 1, body.size(), fp);
    fclose(fp);
    return nw == body.size();
}

} // namespace m11::spip
