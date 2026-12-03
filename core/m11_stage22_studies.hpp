#pragma once

#include <windows.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <limits>
#include <mutex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "m11_spip_fiber.hpp"

namespace m11::stage22 {

// ============================================================================
// 22A: Dual-Profile Thickness Analysis
// ============================================================================

struct ThicknessConfig {
    int source_mode = 0; // 0=Auto, 1=External Lower Profile File, 2=2D Upper vs Lower Y-Band
    double nominal_thickness_um = 500.0;
    double envelope_window_um = 250.0;
    double band_y_upper = 0.25;
    double band_y_lower = 0.75;
    std::wstring lower_profile_path;
};

struct ThicknessStudy {
    bool valid = false;
    std::vector<double> x_um;
    std::vector<double> z_upper_um;
    std::vector<double> z_lower_um;
    std::vector<double> thickness_um;
    double mean_t_um = 0.0;
    double min_t_um = 0.0;
    double max_t_um = 0.0;
    double std_t_um = 0.0;
    double range_t_um = 0.0;
    double uniformity_pct = 0.0;
    double x_at_min_um = 0.0;
    double x_at_max_um = 0.0;
    int idx_min = 0;
    int idx_max = 0;
    std::wstring source_desc;
};

// ============================================================================
// 22B: AFM Force Volume Mapping (70x70x256+)
// ============================================================================

struct ForceVolumeConfig {
    std::wstring source_path;
    int model_type = 1; // 0=Hertz, 1=DMT
    double spring_k_n_per_m = 2.0;
    double tip_radius_nm = 20.0;
    double poisson_nu = 0.35;
    double sensitivity_nm_per_v = 55.0;
    int sel_ix = 35;
    int sel_iy = 35;
};

struct ForceVolumeStudy {
    bool valid = false;
    int nx = 0;
    int ny = 0;
    int pts_per_curve = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    std::vector<double> modulus_mpa;
    std::vector<double> adhesion_nn;
    std::vector<double> topo_nm;
    double mean_modulus_mpa = 0.0;
    double median_modulus_mpa = 0.0;
    double p10_modulus_mpa = 0.0;
    double p90_modulus_mpa = 0.0;
    double mean_adhesion_nn = 0.0;
    double max_adhesion_nn = 0.0;
    int sel_ix = 0;
    int sel_iy = 0;
    double sel_modulus_mpa = 0.0;
    double sel_adhesion_nn = 0.0;
    m11::spip::ForceCurveResult sel_curve_res;
    std::wstring source_label;
};

// ============================================================================
// 22C: 3D Multichannel Tomography Cube
// ============================================================================

struct TomographyConfig {
    std::wstring source_path;
    int active_channel = 0;
    int slice_x = -1;
    int slice_y = -1;
    int slice_z = -1;
    double iso_thresh_pct = 35.0;
    bool mip_composite = true;
};

struct TomographyChannelInfo {
    std::wstring name;
    std::wstring short_name;
    uint8_t r = 153;
    uint8_t g = 204;
    uint8_t b = 255;
};

struct TomographyStudy {
    bool valid = false;
    int nx = 0;
    int ny = 0;
    int nz = 0;
    int active_channel = 0;
    int slice_x = 0;
    int slice_y = 0;
    int slice_z = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    double dz_um = 1.0;
    std::vector<TomographyChannelInfo> channels;
    std::vector<float> slice_xy;
    std::vector<float> slice_xz;
    std::vector<float> slice_yz;
    std::vector<uint32_t> slice_xy_argb;
    std::vector<uint32_t> slice_xz_argb;
    std::vector<uint32_t> slice_yz_argb;
    std::vector<uint32_t> mip_argb;
    int mip_w = 0;
    int mip_h = 0;
    double val_min = 0.0;
    double val_max = 0.0;
    double mean_intensity = 0.0;
    double active_vol_pct = 0.0;
    uint64_t voxel_count = 0;
    std::wstring source_label;
};

namespace detail {

inline constexpr size_t kMaxInflateBytes = 134217728ULL;

inline uint16_t rd_u16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

inline uint32_t rd_u32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

inline int32_t rd_i32(const uint8_t* p) {
    int32_t v = 0;
    std::memcpy(&v, p, 4);
    return v;
}

inline float rd_f32(const uint8_t* p) {
    float v = 0.0f;
    std::memcpy(&v, p, 4);
    return v;
}

inline std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) {
        std::wstring out;
        out.reserve(s.size());
        for (unsigned char c : s) out.push_back(static_cast<wchar_t>(c));
        return out;
    }
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n);
    return w;
}

inline std::string ascii_lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

inline double unit_to_um_factor(const char* unit_str) {
    if (!unit_str) return 1.0;
    std::string u(unit_str);
    while (!u.empty() && (u.back() == ' ' || u.back() == '\0')) u.pop_back();
    if (u == "m") return 1e6;
    if (u == "cm") return 1e4;
    if (u == "mm") return 1e3;
    if (u == "um" || u == "\xb5m" || u == "\xc2\xb5m" || u == "\xce\xbcm") return 1.0;
    if (u == "nm") return 1e-3;
    if (u == "pm") return 1e-6;
    if (u == "A" || u == "\xc5" || u == "angstrom") return 1e-4;
    if (u == "in" || u == "inch") return 25400.0;
    return 1.0;
}

inline bool read_file_bytes(const std::wstring& path, std::vector<uint8_t>& out, uint64_t* out_size = nullptr) {
    out.clear();
    if (path.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (sz <= 0 || sz > 512LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    out.resize(static_cast<size_t>(sz));
    const size_t nr = fread(out.data(), 1, out.size(), fp);
    fclose(fp);
    if (nr != out.size()) {
        out.clear();
        return false;
    }
    if (out_size) *out_size = static_cast<uint64_t>(sz);
    return true;
}

inline bool file_exists_w(const std::wstring& path) {
    if (path.empty()) return false;
    const DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

inline std::wstring resolve_sample_file(const std::wstring& dir_hint, const wchar_t* filename) {
    if (!filename || !*filename) return L"";
    auto try_join = [&](const std::wstring& d) -> std::wstring {
        if (d.empty()) return L"";
        std::wstring p = d;
        if (p.back() != L'\\' && p.back() != L'/') p.push_back(L'\\');
        p += filename;
        return file_exists_w(p) ? p : L"";
    };
    std::wstring hit = try_join(dir_hint);
    if (!hit.empty()) return hit;
    if (!dir_hint.empty()) {
        std::wstring d = dir_hint;
        while (!d.empty() && (d.back() == L'\\' || d.back() == L'/')) d.pop_back();
        const size_t sl = d.find_last_of(L"\\/");
        if (sl != std::wstring::npos) {
            const std::wstring parent = d.substr(0, sl);
            hit = try_join(parent + L"\\portable_app\\samples");
            if (!hit.empty()) return hit;
            hit = try_join(parent + L"\\samples");
            if (!hit.empty()) return hit;
        }
    }
    wchar_t exe_buf[MAX_PATH]{};
    const DWORD n = GetModuleFileNameW(nullptr, exe_buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        std::wstring exe_dir(exe_buf, n);
        const size_t sl = exe_dir.find_last_of(L"\\/");
        if (sl != std::wstring::npos) {
            exe_dir = exe_dir.substr(0, sl);
            hit = try_join(exe_dir + L"\\samples");
            if (!hit.empty()) return hit;
            const size_t sl2 = exe_dir.find_last_of(L"\\/");
            if (sl2 != std::wstring::npos) {
                const std::wstring up1 = exe_dir.substr(0, sl2);
                hit = try_join(up1 + L"\\portable_app\\samples");
                if (!hit.empty()) return hit;
                hit = try_join(up1 + L"\\samples");
                if (!hit.empty()) return hit;
            }
        }
    }
    return L"";
}

// Fast 9-bit lookup Huffman inflate (RFC 1950 / 1951)
struct FastBitReader {
    const uint8_t* data = nullptr;
    size_t size = 0;
    size_t byte_pos = 0;
    uint64_t bit_buf = 0;
    int bit_cnt = 0;

    void fill(int need) {
        while (bit_cnt < need && byte_pos < size) {
            bit_buf |= static_cast<uint64_t>(data[byte_pos++]) << bit_cnt;
            bit_cnt += 8;
        }
    }

    bool read_bits(int n, uint32_t& out) {
        if (n == 0) {
            out = 0;
            return true;
        }
        fill(n);
        if (bit_cnt < n) return false;
        out = static_cast<uint32_t>(bit_buf & ((1ULL << n) - 1ULL));
        bit_buf >>= n;
        bit_cnt -= n;
        return true;
    }

    void align_byte() {
        int drop = bit_cnt & 7;
        bit_buf >>= drop;
        bit_cnt -= drop;
    }

    bool read_aligned_bytes(uint8_t* dst, size_t n) {
        align_byte();
        while (n > 0 && bit_cnt >= 8) {
            *dst++ = static_cast<uint8_t>(bit_buf & 0xFFu);
            bit_buf >>= 8;
            bit_cnt -= 8;
            --n;
        }
        if (byte_pos + n > size) return false;
        if (n > 0) {
            std::memcpy(dst, data + byte_pos, n);
            byte_pos += n;
        }
        return true;
    }
};

struct FastHuffTree {
    static constexpr int kMaxBits = 15;
    static constexpr int kLutBits = 9;
    static constexpr int kLutSize = 1 << kLutBits;

    std::array<int, kMaxBits + 1> count{};
    std::array<int, kMaxBits + 1> offsets{};
    std::vector<int> symbols;
    std::array<int32_t, kLutSize> lut{};
    int max_len = 0;

    bool build(const int* lengths, int num_syms) {
        count.fill(0);
        lut.fill(0);
        max_len = 0;
        for (int i = 0; i < num_syms; ++i) {
            const int l = lengths[i];
            if (l < 0 || l > kMaxBits) return false;
            if (l > 0) {
                ++count[l];
                if (l > max_len) max_len = l;
            }
        }
        if (max_len == 0) {
            symbols.clear();
            return true;
        }
        int left = 1;
        for (int len = 1; len <= kMaxBits; ++len) {
            left <<= 1;
            left -= count[len];
            if (left < 0) return false;
        }
        offsets[0] = 0;
        offsets[1] = 0;
        for (int len = 1; len < kMaxBits; ++len) {
            offsets[len + 1] = offsets[len] + count[len];
        }
        symbols.assign(static_cast<size_t>(offsets[kMaxBits] + count[kMaxBits]), 0);
        std::array<int, kMaxBits + 1> next_pos = offsets;
        for (int sym = 0; sym < num_syms; ++sym) {
            const int l = lengths[sym];
            if (l != 0) {
                symbols[static_cast<size_t>(next_pos[l]++)] = sym;
            }
        }

        // Populate 9-bit reversed-bit fast lookup table
        int code = 0;
        for (int len = 1; len <= kLutBits; ++len) {
            const int cnt = count[len];
            const int base_off = offsets[len];
            for (int i = 0; i < cnt; ++i) {
                const int c = code + i;
                int rev = 0;
                for (int b = 0; b < len; ++b) {
                    if ((c >> (len - 1 - b)) & 1) rev |= (1 << b);
                }
                const int32_t entry = (len << 16) | (symbols[static_cast<size_t>(base_off + i)] & 0xFFFF);
                const int step = 1 << len;
                for (int idx = rev; idx < kLutSize; idx += step) {
                    lut[static_cast<size_t>(idx)] = entry;
                }
            }
            code = (code + cnt) << 1;
        }
        return true;
    }

    inline bool decode(FastBitReader& br, int& out_sym) const {
        if (max_len == 0) return false;
        br.fill(kLutBits);
        if (br.bit_cnt >= 1) {
            const int32_t e = lut[static_cast<size_t>(br.bit_buf & (kLutSize - 1))];
            const int len = e >> 16;
            if (len > 0 && br.bit_cnt >= len) {
                br.bit_buf >>= len;
                br.bit_cnt -= len;
                out_sym = e & 0xFFFF;
                return true;
            }
        }
        int code = 0;
        int first = 0;
        int index = 0;
        for (int len = 1; len <= max_len; ++len) {
            uint32_t bit = 0;
            if (!br.read_bits(1, bit)) return false;
            code |= static_cast<int>(bit);
            const int c = count[len];
            if (code - c < first) {
                out_sym = symbols[static_cast<size_t>(index + (code - first))];
                return true;
            }
            index += c;
            first += c;
            first <<= 1;
            code <<= 1;
        }
        return false;
    }
};

inline bool inflate_raw_fast(const uint8_t* src, size_t src_len, size_t expected_size, std::vector<uint8_t>& out) {
    out.clear();
    if (!src && src_len > 0) return false;
    if (expected_size > kMaxInflateBytes) return false;
    if (expected_size > 0) out.reserve((std::min)(expected_size, kMaxInflateBytes));

    FastBitReader br{src, src_len, 0, 0, 0};

    static constexpr int kLenBase[29] = {
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
        35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258
    };
    static constexpr int kLenExtra[29] = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0
    };
    static constexpr int kDistBase[30] = {
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
        257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577
    };
    static constexpr int kDistExtra[30] = {
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6,
        7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13
    };
    static constexpr int kClOrder[19] = {
        16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
    };

    uint32_t bfinal = 0;
    do {
        uint32_t btype = 0;
        if (!br.read_bits(1, bfinal) || !br.read_bits(2, btype)) return false;
        if (btype == 3) return false;

        if (btype == 0) {
            uint8_t hdr[4]{};
            if (!br.read_aligned_bytes(hdr, 4)) return false;
            const uint16_t len = rd_u16(hdr);
            const uint16_t nlen = rd_u16(hdr + 2);
            if (static_cast<uint16_t>(len ^ 0xFFFFu) != nlen) return false;
            if (static_cast<size_t>(len) > kMaxInflateBytes - out.size()) return false;
            const size_t old_sz = out.size();
            out.resize(old_sz + len);
            if (!br.read_aligned_bytes(out.data() + old_sz, len)) return false;
            continue;
        }

        FastHuffTree lit_tree;
        FastHuffTree dist_tree;
        if (btype == 1) {
            int lit_lens[288]{};
            for (int i = 0; i <= 143; ++i) lit_lens[i] = 8;
            for (int i = 144; i <= 255; ++i) lit_lens[i] = 9;
            for (int i = 256; i <= 279; ++i) lit_lens[i] = 7;
            for (int i = 280; i <= 287; ++i) lit_lens[i] = 8;
            int dist_lens[32]{};
            for (int i = 0; i < 32; ++i) dist_lens[i] = 5;
            if (!lit_tree.build(lit_lens, 288) || !dist_tree.build(dist_lens, 32)) return false;
        } else {
            uint32_t hlit_v = 0, hdist_v = 0, hclen_v = 0;
            if (!br.read_bits(5, hlit_v) || !br.read_bits(5, hdist_v) || !br.read_bits(4, hclen_v)) return false;
            const int hlit = static_cast<int>(hlit_v) + 257;
            const int hdist = static_cast<int>(hdist_v) + 1;
            const int hclen = static_cast<int>(hclen_v) + 4;
            if (hlit > 286 || hdist > 30) return false;
            int cl_lens[19]{};
            for (int i = 0; i < hclen; ++i) {
                uint32_t v = 0;
                if (!br.read_bits(3, v)) return false;
                cl_lens[kClOrder[i]] = static_cast<int>(v);
            }
            FastHuffTree cl_tree;
            if (!cl_tree.build(cl_lens, 19)) return false;
            std::vector<int> lens(static_cast<size_t>(hlit + hdist), 0);
            int idx = 0;
            while (idx < hlit + hdist) {
                int sym = 0;
                if (!cl_tree.decode(br, sym)) return false;
                if (sym < 16) {
                    lens[static_cast<size_t>(idx++)] = sym;
                } else {
                    int rep = 0;
                    int val = 0;
                    uint32_t extra = 0;
                    if (sym == 16) {
                        if (idx == 0 || !br.read_bits(2, extra)) return false;
                        val = lens[static_cast<size_t>(idx - 1)];
                        rep = 3 + static_cast<int>(extra);
                    } else if (sym == 17) {
                        if (!br.read_bits(3, extra)) return false;
                        rep = 3 + static_cast<int>(extra);
                    } else if (sym == 18) {
                        if (!br.read_bits(7, extra)) return false;
                        rep = 11 + static_cast<int>(extra);
                    } else {
                        return false;
                    }
                    if (idx + rep > hlit + hdist) return false;
                    while (rep-- > 0) lens[static_cast<size_t>(idx++)] = val;
                }
            }
            if (lens[256] == 0) return false;
            if (!lit_tree.build(lens.data(), hlit) || !dist_tree.build(lens.data() + hlit, hdist)) return false;
        }

        for (;;) {
            int sym = 0;
            if (!lit_tree.decode(br, sym)) return false;
            if (sym < 256) {
                if (out.size() >= kMaxInflateBytes) return false;
                out.push_back(static_cast<uint8_t>(sym));
            } else if (sym == 256) {
                break;
            } else {
                const int lidx = sym - 257;
                if (lidx < 0 || lidx >= 29) return false;
                uint32_t lextra = 0;
                if (!br.read_bits(kLenExtra[lidx], lextra)) return false;
                const size_t length = static_cast<size_t>(kLenBase[lidx] + static_cast<int>(lextra));
                int dsym = 0;
                if (!dist_tree.decode(br, dsym)) return false;
                if (dsym < 0 || dsym >= 30) return false;
                uint32_t dextra = 0;
                if (!br.read_bits(kDistExtra[dsym], dextra)) return false;
                const size_t dist = static_cast<size_t>(kDistBase[dsym] + static_cast<int>(dextra));
                if (dist == 0 || dist > out.size()) return false;
                if (length > kMaxInflateBytes - out.size()) return false;
                const size_t old_sz = out.size();
                out.resize(old_sz + length);
                for (size_t k = 0; k < length; ++k) {
                    out[old_sz + k] = out[old_sz + k - dist];
                }
            }
        }
    } while (bfinal == 0);

    return true;
}

inline bool inflate_zlib_fast(const uint8_t* src, size_t src_len, size_t expected_size, std::vector<uint8_t>& out) {
    if (!src || src_len < 6) return false;
    const uint8_t cmf = src[0];
    const uint8_t flg = src[1];
    if ((cmf & 0x0Fu) != 8u || (cmf >> 4) > 7u) return false;
    if (((static_cast<uint16_t>(cmf) << 8) | flg) % 31u != 0u) return false;
    const size_t skip = (flg & 0x20u) ? 6ULL : 2ULL;
    if (src_len <= skip + 4ULL) return false;
    return inflate_raw_fast(src + skip, src_len - skip - 4ULL, expected_size, out);
}

inline double quantile_sorted(const std::vector<double>& s, double q) {
    if (s.empty()) return 0.0;
    const double pos = (std::clamp)(q, 0.0, 1.0) * static_cast<double>(s.size() - 1);
    const size_t i0 = static_cast<size_t>(std::floor(pos));
    const size_t i1 = (std::min)(s.size() - 1, i0 + 1);
    const double f = pos - static_cast<double>(i0);
    return s[i0] * (1.0 - f) + s[i1] * f;
}

struct XZPoint {
    double x = 0.0;
    double z = 0.0;
};

inline double eval_piecewise_linear(const std::vector<XZPoint>& pts, double x) {
    if (pts.empty()) return 0.0;
    if (x <= pts.front().x) return pts.front().z;
    if (x >= pts.back().x) return pts.back().z;
    auto it = std::lower_bound(pts.begin(), pts.end(), x, [](const XZPoint& p, double v) {
        return p.x < v;
    });
    if (it == pts.begin()) return pts.front().z;
    if (it == pts.end()) return pts.back().z;
    const auto& p1 = *it;
    const auto& p0 = *(it - 1);
    const double dx = p1.x - p0.x;
    if (dx <= 1e-12) return p0.z;
    const double t = (x - p0.x) / dx;
    return p0.z + t * (p1.z - p0.z);
}

inline bool load_contour_upper_lower(
    const std::wstring& filepath,
    std::vector<XZPoint>& out_upper,
    std::vector<XZPoint>& out_lower
) {
    out_upper.clear();
    out_lower.clear();
    std::vector<uint8_t> bytes;
    if (!read_file_bytes(filepath, bytes) || bytes.size() < 512) return false;
    const uint16_t stype = rd_u16(bytes.data() + 18);
    if (stype != 17) return false;
    const int32_t nx_hdr = rd_i32(bytes.data() + 108);
    const uint16_t csz_h = rd_u16(bytes.data() + 334);
    const uint16_t psz_h = rd_u16(bytes.data() + 336);
    const size_t payload_off = 512ULL + static_cast<size_t>(csz_h) + static_cast<size_t>(psz_h);
    if (payload_off + 14ULL > bytes.size()) return false;

    char dx_u[17]{}, dz_u[17]{};
    std::memcpy(dx_u, bytes.data() + 180, 16);
    std::memcpy(dz_u, bytes.data() + 212, 16);
    auto is_blank_u = [](const char* u) -> bool {
        for (int i = 0; i < 16 && u[i] != '\0'; ++i) {
            if (u[i] != ' ') return false;
        }
        return true;
    };
    const double x_scale = unit_to_um_factor(dx_u);
    const double z_scale = is_blank_u(dz_u) ? x_scale : unit_to_um_factor(dz_u);

    std::vector<uint8_t> dec;
    size_t zlib_off = 0;
    bool ok_z = false;
    const size_t scan_end = (std::min)(bytes.size() - 14ULL, payload_off + 512ULL);
    for (size_t off = payload_off; off <= scan_end; ++off) {
        const uint8_t cmf = bytes[off + 8ULL];
        const uint8_t flg = bytes[off + 9ULL];
        if ((cmf & 0x0Fu) != 8u || (((static_cast<uint16_t>(cmf) << 8) | flg) % 31u) != 0u) continue;
        const uint32_t usz = rd_u32(bytes.data() + off);
        const uint32_t csz = rd_u32(bytes.data() + off + 4ULL);
        if (usz < 32u || usz > 64u * 1024u * 1024u || (usz % 16u) != 0u) continue;
        if (csz < 6u || off + 8ULL + csz > bytes.size()) continue;
        if (inflate_zlib_fast(bytes.data() + off + 8ULL, csz, usz, dec) && dec.size() >= 32ULL && (dec.size() % 16ULL) == 0ULL) {
            zlib_off = off;
            ok_z = true;
            break;
        }
    }
    if (!ok_z) return false;

    const size_t raw_cnt = dec.size() / 16ULL;
    std::vector<XZPoint> raw(raw_cnt);
    double gxmin = 1e30, gxmax = -1e30;
    for (size_t i = 0; i < raw_cnt; ++i) {
        double px = 0.0, pz = 0.0;
        std::memcpy(&px, dec.data() + i * 16ULL, 8);
        std::memcpy(&pz, dec.data() + i * 16ULL + 8ULL, 8);
        px *= x_scale;
        pz *= z_scale;
        raw[i] = {px, pz};
        if (std::isfinite(px) && std::isfinite(pz)) {
            if (px < gxmin) gxmin = px;
            if (px > gxmax) gxmax = px;
        }
    }
    const double total_x_span = gxmax - gxmin;
    if (!std::isfinite(total_x_span) || total_x_span <= 1e-9) return false;

    std::vector<std::vector<XZPoint>> chains;
    if (nx_hdr >= 1 && nx_hdr <= 128 && zlib_off >= payload_off + static_cast<size_t>(nx_hdr) * 8ULL) {
        const size_t tbytes = static_cast<size_t>(nx_hdr) * 8ULL;
        const size_t cand[2] = {
            (zlib_off >= payload_off + tbytes + 4ULL) ? (zlib_off - tbytes - 4ULL) : 0ULL,
            zlib_off - tbytes
        };
        for (size_t toff : cand) {
            if (toff < payload_off || toff + tbytes > zlib_off) continue;
            uint64_t sum_c = 0;
            bool ok_s = true;
            std::vector<std::pair<size_t, size_t>> secs;
            for (int s = 0; s < nx_hdr; ++s) {
                const int32_t st = rd_i32(bytes.data() + toff + static_cast<size_t>(s) * 8ULL);
                const int32_t cnt = rd_i32(bytes.data() + toff + static_cast<size_t>(s) * 8ULL + 4ULL);
                if (st < 0 || cnt < 2 || static_cast<uint64_t>(st) + static_cast<uint64_t>(cnt) > raw_cnt) {
                    ok_s = false;
                    break;
                }
                secs.push_back({static_cast<size_t>(st), static_cast<size_t>(cnt)});
                sum_c += static_cast<uint64_t>(cnt);
            }
            if (ok_s && sum_c == raw_cnt) {
                for (const auto& sc : secs) {
                    std::vector<XZPoint> seg;
                    seg.reserve(sc.second);
                    for (size_t k = 0; k < sc.second; ++k) {
                        const auto& p = raw[sc.first + k];
                        if (std::isfinite(p.x) && std::isfinite(p.z)) seg.push_back(p);
                    }
                    if (seg.size() >= 2) chains.push_back(std::move(seg));
                }
                break;
            }
        }
    }
    if (chains.empty()) {
        std::vector<XZPoint> seg;
        for (const auto& p : raw) {
            if (std::isfinite(p.x) && std::isfinite(p.z)) seg.push_back(p);
        }
        if (seg.size() >= 2) chains.push_back(std::move(seg));
    }

    struct MonoChain {
        int id = 0;
        std::vector<XZPoint> pts;
        double xmin = 0.0, xmax = 0.0, mean_z = 0.0;
    };
    std::vector<MonoChain> mono;
    int next_id = 0;
    for (const auto& seg : chains) {
        if (seg.size() < 2) continue;
        size_t s0 = 0;
        int prev_dir = 0;
        auto emit = [&](size_t a, size_t b) {
            if (b <= a + 1) return;
            MonoChain mc;
            mc.id = next_id++;
            mc.pts.assign(seg.begin() + static_cast<ptrdiff_t>(a), seg.begin() + static_cast<ptrdiff_t>(b));
            if (mc.pts.front().x > mc.pts.back().x) std::reverse(mc.pts.begin(), mc.pts.end());
            std::stable_sort(mc.pts.begin(), mc.pts.end(), [](const XZPoint& p, const XZPoint& q) {
                return p.x < q.x;
            });
            mc.xmin = mc.pts.front().x;
            mc.xmax = mc.pts.back().x;
            double zs = 0.0;
            for (const auto& p : mc.pts) zs += p.z;
            mc.mean_z = zs / static_cast<double>(mc.pts.size());
            if ((mc.xmax - mc.xmin) >= 0.05 * total_x_span) mono.push_back(std::move(mc));
        };
        for (size_t k = 1; k < seg.size(); ++k) {
            const double dxk = seg[k].x - seg[k - 1].x;
            const int d = (dxk > 1e-9) ? 1 : ((dxk < -1e-9) ? -1 : 0);
            if (d != 0) {
                if (prev_dir != 0 && d != prev_dir && (k - s0) >= 4) {
                    emit(s0, k);
                    s0 = k - 1;
                }
                prev_dir = d;
            }
        }
        emit(s0, seg.size());
    }
    if (mono.size() < 2) return false;

    std::vector<uint8_t> used(mono.size(), 0);
    auto collect_chains = [&](bool highest_first, std::vector<XZPoint>& out_pts) {
        std::vector<size_t> order(mono.size());
        for (size_t i = 0; i < mono.size(); ++i) order[i] = i;
        std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
            return highest_first ? (mono[a].mean_z > mono[b].mean_z) : (mono[a].mean_z < mono[b].mean_z);
        });
        std::vector<const MonoChain*> kept;
        for (size_t idx : order) {
            if (used[idx]) continue;
            const auto& mc = mono[idx];
            const double w = mc.xmax - mc.xmin;
            bool overlaps = false;
            for (const auto* kc : kept) {
                const double ov = (std::min)(mc.xmax, kc->xmax) - (std::max)(mc.xmin, kc->xmin);
                if (ov > 0.25 * w) {
                    overlaps = true;
                    break;
                }
            }
            if (!overlaps) {
                kept.push_back(&mc);
                used[idx] = 1;
            }
        }
        std::sort(kept.begin(), kept.end(), [](const MonoChain* a, const MonoChain* b) {
            return a->xmin < b->xmin;
        });
        for (const auto* kc : kept) {
            for (const auto& pt : kc->pts) {
                if (out_pts.empty() || pt.x >= out_pts.back().x) out_pts.push_back(pt);
            }
        }
    };

    collect_chains(true, out_upper);
    collect_chains(false, out_lower);
    return out_upper.size() >= 8 && out_lower.size() >= 8;
}

inline bool load_external_1d_profile(const std::wstring& filepath, std::vector<XZPoint>& out_pts) {
    out_pts.clear();
    std::vector<uint8_t> bytes;
    if (!read_file_bytes(filepath, bytes) || bytes.size() < 8) return false;
    if (bytes.size() >= 512 &&
        (std::memcmp(bytes.data(), "DIGITAL SURF", 12) == 0 ||
         std::memcmp(bytes.data(), "DSCOMPRESSED", 12) == 0)) {
        const uint16_t stype = rd_u16(bytes.data() + 18);
        if (stype == 17) {
            std::vector<XZPoint> lo;
            return load_contour_upper_lower(filepath, out_pts, lo);
        }
        const int16_t bits = static_cast<int16_t>(rd_u16(bytes.data() + 98));
        const int32_t nx = rd_i32(bytes.data() + 108);
        const int32_t ny = rd_i32(bytes.data() + 112);
        const float dx_raw = rd_f32(bytes.data() + 120);
        const float dz_raw = rd_f32(bytes.data() + 128);
        const uint16_t csz = rd_u16(bytes.data() + 334);
        const uint16_t psz = rd_u16(bytes.data() + 336);
        char dx_u[17]{}, dz_u[17]{};
        std::memcpy(dx_u, bytes.data() + 180, 16);
        std::memcpy(dz_u, bytes.data() + 212, 16);
        const double dx_um = static_cast<double>(dx_raw) * unit_to_um_factor(dx_u);
        const double dz_um = static_cast<double>(dz_raw) * unit_to_um_factor(dz_u);
        const size_t pay = 512ULL + static_cast<size_t>(csz) + static_cast<size_t>(psz);
        if (nx >= 2 && ny >= 1 && pay < bytes.size()) {
            const uint8_t* raw = bytes.data() + pay;
            size_t avail = bytes.size() - pay;
            std::vector<uint8_t> dec;
            if (std::memcmp(bytes.data(), "DSCOMPRESSED", 12) == 0 && avail >= 14) {
                const uint32_t usz = rd_u32(raw + 4);
                const uint32_t csz_z = rd_u32(raw + 8);
                if (12ULL + csz_z <= avail && inflate_zlib_fast(raw + 12, csz_z, usz, dec)) {
                    raw = dec.data();
                    avail = dec.size();
                }
            }
            const size_t bpp = (bits == 32) ? 4ULL : 2ULL;
            const size_t row_off = static_cast<size_t>(ny / 2) * static_cast<size_t>(nx) * bpp;
            if (row_off + static_cast<size_t>(nx) * bpp <= avail) {
                out_pts.reserve(static_cast<size_t>(nx));
                for (int x = 0; x < nx; ++x) {
                    double zv = 0.0;
                    if (bits == 32) {
                        const int32_t v = rd_i32(raw + row_off + static_cast<size_t>(x) * 4ULL);
                        if (v == (-2147483647 - 1)) continue;
                        zv = static_cast<double>(v) * dz_um;
                    } else {
                        int16_t v = 0;
                        std::memcpy(&v, raw + row_off + static_cast<size_t>(x) * 2ULL, 2);
                        if (v == -32768) continue;
                        zv = static_cast<double>(v) * dz_um;
                    }
                    out_pts.push_back({static_cast<double>(x) * dx_um, zv});
                }
                return out_pts.size() >= 4;
            }
        }
        return false;
    }

    // ASCII 1D (x, z) or single-column z
    std::string txt(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    std::istringstream iss(txt);
    std::string line;
    double idx_x = 0.0;
    while (std::getline(iss, line)) {
        if (line.empty() || line[0] == '#') continue;
        for (char& c : line) {
            if (c == ',' || c == ';' || c == '\t') c = ' ';
        }
        std::istringstream ls(line);
        double a = 0.0, b = 0.0;
        if (!(ls >> a)) continue;
        if (ls >> b) {
            out_pts.push_back({a, b});
        } else {
            out_pts.push_back({idx_x, a});
            idx_x += 1.0;
        }
    }
    return out_pts.size() >= 4;
}

inline std::vector<double> smooth_gaussian_1d(const std::vector<double>& v, double sigma_pts) {
    if (v.size() < 4 || sigma_pts < 0.5) return v;
    const int rad = (std::clamp)(static_cast<int>(std::ceil(3.0 * sigma_pts)), 1, 128);
    std::vector<double> ker(static_cast<size_t>(2 * rad + 1));
    double wsum = 0.0;
    const double inv2s2 = 1.0 / (2.0 * sigma_pts * sigma_pts);
    for (int k = -rad; k <= rad; ++k) {
        const double w = std::exp(-static_cast<double>(k * k) * inv2s2);
        ker[static_cast<size_t>(k + rad)] = w;
        wsum += w;
    }
    for (double& w : ker) w /= wsum;

    const int n = static_cast<int>(v.size());
    std::vector<double> out(v.size(), 0.0);
    for (int i = 0; i < n; ++i) {
        double acc = 0.0;
        for (int k = -rad; k <= rad; ++k) {
            const int j = (std::clamp)(i + k, 0, n - 1);
            acc += ker[static_cast<size_t>(k + rad)] * v[static_cast<size_t>(j)];
        }
        out[static_cast<size_t>(i)] = acc;
    }
    return out;
}

// ============================================================================
// Force Volume Cached Loader
// ============================================================================

struct CachedForceVolume {
    std::wstring path;
    uint64_t file_size = 0;
    int nx = 0;
    int ny = 0;
    int pts_per_curve = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    std::vector<double> sig0_nm;
    std::vector<double> sig1_v;
    std::wstring label;
};

inline std::mutex& fv_cache_mutex() {
    static std::mutex m;
    return m;
}

inline CachedForceVolume& fv_cache_entry() {
    static CachedForceVolume c;
    return c;
}

inline bool load_force_volume_cached(const std::wstring& filepath, CachedForceVolume& out) {
    std::vector<uint8_t> bytes;
    uint64_t fsz = 0;
    {
        std::lock_guard<std::mutex> lk(fv_cache_mutex());
        const auto& c = fv_cache_entry();
        if (!c.path.empty() && c.path == filepath && !c.sig0_nm.empty()) {
            WIN32_FILE_ATTRIBUTE_DATA fad{};
            if (GetFileAttributesExW(filepath.c_str(), GetFileExInfoStandard, &fad)) {
                const uint64_t disk_sz = (static_cast<uint64_t>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
                if (disk_sz == c.file_size) {
                    out = c;
                    return true;
                }
            }
        }
    }

    if (!read_file_bytes(filepath, bytes, &fsz) || bytes.size() < 530) return false;
    const uint16_t stype = rd_u16(bytes.data() + 18);
    if (stype != 26 && stype != 37 && stype != 36) return false;
    const int32_t nx = rd_i32(bytes.data() + 108);
    const int32_t ny = rd_i32(bytes.data() + 112);
    if (nx < 2 || ny < 2 || nx > 1024 || ny > 1024) return false;
    const float dx_raw = rd_f32(bytes.data() + 120);
    const float dy_raw = rd_f32(bytes.data() + 124);
    char dx_u[17]{}, dy_u[17]{};
    std::memcpy(dx_u, bytes.data() + 180, 16);
    std::memcpy(dy_u, bytes.data() + 196, 16);
    const double dx_um = (dx_raw > 0.0f) ? static_cast<double>(dx_raw) * unit_to_um_factor(dx_u) : 1.0;
    const double dy_um = (dy_raw > 0.0f) ? static_cast<double>(dy_raw) * unit_to_um_factor(dy_u) : 1.0;

    const int32_t nsig = (std::clamp)(rd_i32(bytes.data() + 512), 1, 8);
    const int32_t nmeas = rd_i32(bytes.data() + 516);
    const int npix = nx * ny;
    const size_t min_expected_bytes = static_cast<size_t>(nsig) * static_cast<size_t>(npix) * 64ULL * 8ULL;

    std::vector<uint8_t> dec;
    bool inflated = false;
    for (size_t off = 520ULL; off + 14ULL <= bytes.size(); ++off) {
        const uint8_t cmf = bytes[off + 8ULL];
        const uint8_t flg = bytes[off + 9ULL];
        if ((cmf & 0x0Fu) != 8u || (cmf >> 4) > 7u) continue;
        if (((static_cast<uint16_t>(cmf) << 8) | flg) % 31u != 0u) continue;
        const uint32_t usz = rd_u32(bytes.data() + off);
        const uint32_t csz = rd_u32(bytes.data() + off + 4ULL);
        if (usz < min_expected_bytes || usz > kMaxInflateBytes || (usz % 8u) != 0u) continue;
        if (csz < 8u || off + 8ULL + csz > bytes.size()) continue;
        if (inflate_zlib_fast(bytes.data() + off + 8ULL, csz, usz, dec) && dec.size() == usz) {
            inflated = true;
            break;
        }
    }
    if (!inflated) return false;

    const size_t total_dbl = dec.size() / 8ULL;
    const size_t sig_dbl = total_dbl / static_cast<size_t>(nsig);
    const int actual_meas = (nmeas == npix) ? npix : npix;
    const int pts = static_cast<int>(sig_dbl / static_cast<size_t>(actual_meas));
    if (pts < 16 || static_cast<size_t>(pts) * static_cast<size_t>(actual_meas) * 2ULL > total_dbl) return false;

    std::vector<double> sig0_raw(sig_dbl);
    std::vector<double> sig1_raw(sig_dbl);
    std::memcpy(sig0_raw.data(), dec.data(), sig_dbl * sizeof(double));
    std::memcpy(sig1_raw.data(), dec.data() + sig_dbl * sizeof(double), sig_dbl * sizeof(double));

    double s0_abs_max = 0.0;
    for (size_t i = 0; i < (std::min<size_t>)(sig_dbl, 1024ULL); ++i) {
        s0_abs_max = (std::max)(s0_abs_max, std::abs(sig0_raw[i]));
    }
    const double d_scale = (s0_abs_max > 0.0 && s0_abs_max < 0.05) ? 1e6 : 1.0; // mm -> nm
    for (double& v : sig0_raw) v *= d_scale;

    CachedForceVolume res;
    res.path = filepath;
    res.file_size = fsz;
    res.nx = nx;
    res.ny = ny;
    res.pts_per_curve = pts;
    res.dx_um = dx_um;
    res.dy_um = dy_um;
    res.sig0_nm = std::move(sig0_raw);
    res.sig1_v = std::move(sig1_raw);

    const size_t sl = filepath.find_last_of(L"\\/");
    res.label = (sl == std::wstring::npos) ? filepath : filepath.substr(sl + 1);

    {
        std::lock_guard<std::mutex> lk(fv_cache_mutex());
        fv_cache_entry() = res;
    }
    out = std::move(res);
    return true;
}

// ============================================================================
// Tomography Cube Cached Loader
// ============================================================================

struct CachedTomographyCube {
    std::wstring path;
    uint64_t file_size = 0;
    int nx = 0;
    int ny = 0;
    int nz = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    double dz_um = 1.0;
    std::vector<TomographyChannelInfo> channels;
    std::vector<std::vector<uint16_t>> voxels; // per channel: nz * ny * nx
    std::wstring label;
};

inline std::mutex& tomo_cache_mutex() {
    static std::mutex m;
    return m;
}

inline CachedTomographyCube& tomo_cache_entry() {
    static CachedTomographyCube c;
    return c;
}

inline bool parse_hex_rgb(const std::string& s, uint8_t& r, uint8_t& g, uint8_t& b) {
    size_t h = s.find('#');
    if (h == std::string::npos || h + 7 > s.size()) return false;
    auto hex_byte = [&](size_t off) -> int {
        int val = 0;
        for (int k = 0; k < 2; ++k) {
            char c = s[off + k];
            val <<= 4;
            if (c >= '0' && c <= '9') val |= (c - '0');
            else if (c >= 'a' && c <= 'f') val |= (10 + c - 'a');
            else if (c >= 'A' && c <= 'F') val |= (10 + c - 'A');
            else return -1;
        }
        return val;
    };
    const int rv = hex_byte(h + 1), gv = hex_byte(h + 3), bv = hex_byte(h + 5);
    if (rv < 0 || gv < 0 || bv < 0) return false;
    r = static_cast<uint8_t>(rv);
    g = static_cast<uint8_t>(gv);
    b = static_cast<uint8_t>(bv);
    return true;
}

inline std::string extract_tag_value(const std::string& cmt, const char* tag) {
    const size_t p = cmt.find(tag);
    if (p == std::string::npos) return "";
    const size_t v0 = p + std::strlen(tag);
    size_t v1 = cmt.find('|', v0);
    if (v1 == std::string::npos) v1 = cmt.find("@@", v0);
    if (v1 == std::string::npos) return "";
    return cmt.substr(v0, v1 - v0);
}

inline bool load_tomography_cube_cached(const std::wstring& filepath, CachedTomographyCube& out) {
    {
        std::lock_guard<std::mutex> lk(tomo_cache_mutex());
        const auto& c = tomo_cache_entry();
        if (!c.path.empty() && c.path == filepath && !c.voxels.empty()) {
            WIN32_FILE_ATTRIBUTE_DATA fad{};
            if (GetFileAttributesExW(filepath.c_str(), GetFileExInfoStandard, &fad)) {
                const uint64_t disk_sz = (static_cast<uint64_t>(fad.nFileSizeHigh) << 32) | fad.nFileSizeLow;
                if (disk_sz == c.file_size) {
                    out = c;
                    return true;
                }
            }
        }
    }

    std::vector<uint8_t> bytes;
    uint64_t fsz = 0;
    if (!read_file_bytes(filepath, bytes, &fsz) || bytes.size() < 528) return false;

    CachedTomographyCube cube;
    cube.path = filepath;
    cube.file_size = fsz;
    const size_t sl = filepath.find_last_of(L"\\/");
    cube.label = (sl == std::wstring::npos) ? filepath : filepath.substr(sl + 1);

    size_t pos = 0;
    while (pos + 512ULL <= bytes.size()) {
        const uint8_t* h = bytes.data() + pos;
        if (std::memcmp(h, "DSCOMPRESSED", 12) != 0 && std::memcmp(h, "DIGITAL SURF", 12) != 0) break;
        const uint16_t stype = rd_u16(h + 18);
        const int16_t bits = static_cast<int16_t>(rd_u16(h + 98));
        const int32_t nx = rd_i32(h + 108);
        const int32_t ny = rd_i32(h + 112);
        const float dx_raw = rd_f32(h + 120);
        const float dy_raw = rd_f32(h + 124);
        const float dz_raw = rd_f32(h + 128);
        const uint16_t csz_h = rd_u16(h + 334);
        const uint16_t psz_h = rd_u16(h + 336);
        char dx_u[17]{}, dy_u[17]{};
        std::memcpy(dx_u, h + 180, 16);
        std::memcpy(dy_u, h + 196, 16);
        if (stype != 40 || nx < 2 || ny < 2 || nx > 1024 || ny > 1024) break;

        if (cube.channels.empty()) {
            cube.nx = nx;
            cube.ny = ny;
            cube.dx_um = (dx_raw > 0.0f) ? static_cast<double>(dx_raw) * unit_to_um_factor(dx_u) : 1.0;
            cube.dy_um = (dy_raw > 0.0f) ? static_cast<double>(dy_raw) * unit_to_um_factor(dy_u) : 1.0;
            cube.dz_um = (dz_raw > 0.0f) ? static_cast<double>(dz_raw) * unit_to_um_factor(dx_u) : cube.dx_um;
        }

        const size_t pay_off = pos + 512ULL + static_cast<size_t>(csz_h) + static_cast<size_t>(psz_h);
        if (pay_off + 12ULL > bytes.size()) break;
        std::string cmt;
        if (csz_h > 0 && pos + 512ULL + csz_h <= bytes.size()) {
            cmt.assign(reinterpret_cast<const char*>(h + 512ULL), csz_h);
        }

        TomographyChannelInfo cinfo;
        std::string cname = extract_tag_value(cmt, "@@CHANNELNAME|");
        std::string sname = extract_tag_value(cmt, "@@CHANNELSHORTNAME|");
        if (cname.empty()) cname = "Channel " + std::to_string(cube.channels.size() + 1);
        if (sname.empty()) sname = cname.substr(0, (std::min<size_t>)(4, cname.size()));
        cinfo.name = utf8_to_wide(cname);
        cinfo.short_name = utf8_to_wide(sname);
        const std::string col_str = extract_tag_value(cmt, "@@STUDIABLECOLOR|");
        if (!parse_hex_rgb(col_str, cinfo.r, cinfo.g, cinfo.b)) {
            static constexpr uint8_t kFallback[4][3] = {
                {153, 204, 255}, {153, 204, 0}, {255, 102, 0}, {255, 0, 255}
            };
            const size_t ci = cube.channels.size() % 4;
            cinfo.r = kFallback[ci][0];
            cinfo.g = kFallback[ci][1];
            cinfo.b = kFallback[ci][2];
        }

        std::vector<uint8_t> dec;
        size_t next_pos = bytes.size();
        if (std::memcmp(h, "DSCOMPRESSED", 12) == 0) {
            const uint32_t usz = rd_u32(bytes.data() + pay_off + 4ULL);
            const uint32_t csz_z = rd_u32(bytes.data() + pay_off + 8ULL);
            if (pay_off + 12ULL + csz_z > bytes.size() || !inflate_zlib_fast(bytes.data() + pay_off + 12ULL, csz_z, usz, dec)) {
                break;
            }
            next_pos = pay_off + 12ULL + csz_z;
        } else {
            break;
        }

        const size_t bpp = (bits == 32) ? 4ULL : 2ULL;
        const size_t slice_bytes = static_cast<size_t>(nx) * static_cast<size_t>(ny) * bpp;
        if (slice_bytes == 0 || dec.size() < slice_bytes) break;
        const int nz = static_cast<int>(dec.size() / slice_bytes);
        if (nz < 1) break;
        if (cube.nz == 0) cube.nz = nz;
        const size_t total_vox = static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(cube.nz);
        std::vector<uint16_t> ch_vox(total_vox, 0);
        if (bpp == 2) {
            std::memcpy(ch_vox.data(), dec.data(), (std::min)(dec.size(), total_vox * 2ULL));
        } else {
            for (size_t i = 0; i < total_vox && (i * 4ULL + 4ULL) <= dec.size(); ++i) {
                const int32_t v = rd_i32(dec.data() + i * 4ULL);
                ch_vox[i] = static_cast<uint16_t>((std::clamp)(v, 0, 65535));
            }
        }
        cube.channels.push_back(std::move(cinfo));
        cube.voxels.push_back(std::move(ch_vox));
        pos = next_pos;
    }

    if (cube.channels.empty() || cube.nx < 2 || cube.ny < 2 || cube.nz < 1) return false;
    {
        std::lock_guard<std::mutex> lk(tomo_cache_mutex());
        tomo_cache_entry() = cube;
    }
    out = std::move(cube);
    return true;
}

inline uint32_t pack_argb(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(b);
}

inline void colorize_slice(
    const std::vector<float>& vals,
    float v_scale,
    uint8_t cr, uint8_t cg, uint8_t cb,
    std::vector<uint32_t>& out_argb
) {
    out_argb.resize(vals.size());
    const float inv = (v_scale > 1e-6f) ? (1.0f / v_scale) : 1.0f;
    for (size_t i = 0; i < vals.size(); ++i) {
        const float t = (std::clamp)(vals[i] * inv, 0.0f, 1.0f);
        const float g = std::pow(t, 0.85f);
        const uint8_t r = static_cast<uint8_t>((std::clamp)(std::lround(12.0f + g * cr), 0L, 255L));
        const uint8_t gr = static_cast<uint8_t>((std::clamp)(std::lround(14.0f + g * cg), 0L, 255L));
        const uint8_t bl = static_cast<uint8_t>((std::clamp)(std::lround(18.0f + g * cb), 0L, 255L));
        out_argb[i] = pack_argb(255u, r, gr, bl);
    }
}

} // namespace detail

// ============================================================================
// 22A Implementation
// ============================================================================

inline ThicknessStudy ComputeThicknessStudy(
    const double* z_um,
    int nx,
    int ny,
    double dx_um,
    double dy_um,
    int studiable_type,
    const std::wstring& filepath,
    const ThicknessConfig& cfg = ThicknessConfig{}
) {
    ThicknessStudy st;
    if (!z_um || nx < 4 || ny < 1) return st;

    const double nom_t = (std::max)(cfg.nominal_thickness_um, 1.0);
    const double dx = (dx_um > 1e-12) ? dx_um : 1.0;

    auto finalize_stats = [&](ThicknessStudy& out) {
        const size_t n = out.thickness_um.size();
        if (n < 4) return;
        double sum = 0.0;
        out.min_t_um = std::numeric_limits<double>::infinity();
        out.max_t_um = -std::numeric_limits<double>::infinity();
        for (size_t i = 0; i < n; ++i) {
            const double t = out.thickness_um[i];
            sum += t;
            if (t < out.min_t_um) {
                out.min_t_um = t;
                out.idx_min = static_cast<int>(i);
                out.x_at_min_um = out.x_um[i];
            }
            if (t > out.max_t_um) {
                out.max_t_um = t;
                out.idx_max = static_cast<int>(i);
                out.x_at_max_um = out.x_um[i];
            }
        }
        out.mean_t_um = sum / static_cast<double>(n);
        double var = 0.0;
        for (double t : out.thickness_um) {
            const double d = t - out.mean_t_um;
            var += d * d;
        }
        out.std_t_um = std::sqrt(var / static_cast<double>(n));
        out.range_t_um = out.max_t_um - out.min_t_um;
        out.uniformity_pct = (out.mean_t_um > 1e-9)
            ? (std::clamp)(100.0 * (1.0 - out.std_t_um / out.mean_t_um), 0.0, 100.0)
            : 0.0;
        out.valid = true;
    };

    // Case 1: External lower profile file
    if (cfg.source_mode == 1 && !cfg.lower_profile_path.empty()) {
        std::vector<detail::XZPoint> ext_lo;
        if (detail::load_external_1d_profile(cfg.lower_profile_path, ext_lo)) {
            const int mid_y = ny / 2;
            const double x0_ext = ext_lo.front().x;
            const double span_ext = (std::max)(ext_lo.back().x - x0_ext, 1e-6);
            const double span_up = (std::max)(static_cast<double>(nx - 1) * dx, 1e-6);
            st.x_um.resize(static_cast<size_t>(nx));
            st.z_upper_um.resize(static_cast<size_t>(nx));
            st.z_lower_um.resize(static_cast<size_t>(nx));
            st.thickness_um.resize(static_cast<size_t>(nx));
            double sum_u = 0.0, sum_l = 0.0;
            size_t cnt_f = 0;
            for (int x = 0; x < nx; ++x) {
                const double xu = static_cast<double>(x) * dx;
                const double u_frac = xu / span_up;
                const double zu = z_um[static_cast<size_t>(mid_y) * nx + x];
                const double zl = detail::eval_piecewise_linear(ext_lo, x0_ext + u_frac * span_ext);
                st.x_um[static_cast<size_t>(x)] = xu;
                st.z_upper_um[static_cast<size_t>(x)] = std::isfinite(zu) ? zu : 0.0;
                st.z_lower_um[static_cast<size_t>(x)] = zl;
                if (std::isfinite(zu)) {
                    sum_u += zu;
                    sum_l += zl;
                    ++cnt_f;
                }
            }
            const double mean_gap = (cnt_f > 0) ? ((sum_u - sum_l) / static_cast<double>(cnt_f)) : 0.0;
            double min_gap = std::numeric_limits<double>::infinity();
            for (int x = 0; x < nx; ++x) {
                min_gap = (std::min)(min_gap, st.z_upper_um[static_cast<size_t>(x)] - st.z_lower_um[static_cast<size_t>(x)]);
            }
            if (min_gap <= 1e-6 || mean_gap < 0.05 * nom_t) {
                const double shift = nom_t - mean_gap;
                for (double& zl : st.z_lower_um) zl -= shift;
            }
            for (int x = 0; x < nx; ++x) {
                st.thickness_um[static_cast<size_t>(x)] = (std::max)(0.0, st.z_upper_um[static_cast<size_t>(x)] - st.z_lower_um[static_cast<size_t>(x)]);
            }
            st.source_desc = L"External Lower Profile";
            finalize_stats(st);
            return st;
        }
    }

    // Case 2: Multi-section contour (stype == 17, e.g. lens-contour.pro)
    if (studiable_type == 17 && cfg.source_mode == 0 && !filepath.empty()) {
        std::vector<detail::XZPoint> up, lo;
        if (detail::load_contour_upper_lower(filepath, up, lo)) {
            const double x_start = (std::max)(up.front().x, lo.front().x);
            const double x_end = (std::min)(up.back().x, lo.back().x);
            const bool has_overlap = (x_end - x_start) > 20.0;
            const double xa = has_overlap ? x_start : up.front().x;
            const double xb = has_overlap ? x_end : up.back().x;
            const double lo_x0 = lo.front().x;
            const double lo_span = (std::max)(lo.back().x - lo_x0, 1e-6);
            const double up_span = (std::max)(xb - xa, 1e-6);

            const int N = (std::clamp)(nx, 128, 2048);
            st.x_um.resize(static_cast<size_t>(N));
            st.z_upper_um.resize(static_cast<size_t>(N));
            st.z_lower_um.resize(static_cast<size_t>(N));
            st.thickness_um.resize(static_cast<size_t>(N));

            double min_diff = std::numeric_limits<double>::infinity();
            double sum_diff = 0.0;
            for (int i = 0; i < N; ++i) {
                const double f = static_cast<double>(i) / static_cast<double>(N - 1);
                const double xv = xa + f * up_span;
                const double x_lo = has_overlap ? xv : (lo_x0 + f * lo_span);
                const double zu = detail::eval_piecewise_linear(up, xv);
                const double zl = detail::eval_piecewise_linear(lo, x_lo);
                st.x_um[static_cast<size_t>(i)] = xv;
                st.z_upper_um[static_cast<size_t>(i)] = zu;
                st.z_lower_um[static_cast<size_t>(i)] = zl;
                const double d = zu - zl;
                if (d < min_diff) min_diff = d;
                sum_diff += d;
            }
            const double mean_diff = sum_diff / static_cast<double>(N);
            if (min_diff <= 1.0) {
                const double shift = (mean_diff > 10.0) ? (15.0 - min_diff) : (nom_t - mean_diff);
                for (double& zl : st.z_lower_um) zl -= shift;
            }
            for (int i = 0; i < N; ++i) {
                st.thickness_um[static_cast<size_t>(i)] = (std::max)(0.0, st.z_upper_um[static_cast<size_t>(i)] - st.z_lower_um[static_cast<size_t>(i)]);
            }
            st.source_desc = L"Multi-Section Optical Contour (Upper vs Lower)";
            finalize_stats(st);
            return st;
        }
    }

    // Case 3: 2D surface cross-sections (ny > 1) -> genuine physical |Z_upper - Z_lower| without nominal shift
    if (ny > 1 && (cfg.source_mode == 2 || cfg.source_mode == 0)) {
        const int y_u = (std::clamp)(static_cast<int>(std::llround(cfg.band_y_upper * (ny - 1))), 0, ny - 1);
        int y_l = (std::clamp)(static_cast<int>(std::llround(cfg.band_y_lower * (ny - 1))), 0, ny - 1);
        if (y_l == y_u && ny >= 2) y_l = (y_u + ny / 2) % ny;

        st.x_um.resize(static_cast<size_t>(nx));
        st.z_upper_um.resize(static_cast<size_t>(nx));
        st.z_lower_um.resize(static_cast<size_t>(nx));
        st.thickness_um.resize(static_cast<size_t>(nx));

        for (int x = 0; x < nx; ++x) {
            const double zu = z_um[static_cast<size_t>(y_u) * nx + x];
            const double zl = z_um[static_cast<size_t>(y_l) * nx + x];
            st.x_um[static_cast<size_t>(x)] = static_cast<double>(x) * dx;
            st.z_upper_um[static_cast<size_t>(x)] = std::isfinite(zu) ? zu : 0.0;
            st.z_lower_um[static_cast<size_t>(x)] = std::isfinite(zl) ? zl : 0.0;
            st.thickness_um[static_cast<size_t>(x)] = std::abs(st.z_upper_um[static_cast<size_t>(x)] - st.z_lower_um[static_cast<size_t>(x)]);
        }
        st.source_desc = L"2D Surface Upper vs Lower Y-Band";
        finalize_stats(st);
        return st;
    }

    // Case 4: Single 1D profile (e.g. Metal sheet.pro) -> nominal thickness + smooth lower envelope reference
    std::vector<double> prof(static_cast<size_t>(nx), 0.0);
    double sum_z = 0.0;
    size_t cnt_z = 0;
    for (int x = 0; x < nx; ++x) {
        if (std::isfinite(z_um[x])) {
            prof[static_cast<size_t>(x)] = z_um[x];
            sum_z += z_um[x];
            ++cnt_z;
        }
    }
    const double mean_z = (cnt_z > 0) ? (sum_z / static_cast<double>(cnt_z)) : 0.0;
    for (double& v : prof) v -= mean_z;

    const double env_pts = (std::clamp)(cfg.envelope_window_um / dx, 3.0, static_cast<double>(nx) * 0.4);
    const std::vector<double> env_ref = detail::smooth_gaussian_1d(prof, env_pts * 0.5);

    st.x_um.resize(static_cast<size_t>(nx));
    st.z_upper_um.resize(static_cast<size_t>(nx));
    st.z_lower_um.resize(static_cast<size_t>(nx));
    st.thickness_um.resize(static_cast<size_t>(nx));
    for (int x = 0; x < nx; ++x) {
        const size_t i = static_cast<size_t>(x);
        st.x_um[i] = static_cast<double>(x) * dx;
        st.z_upper_um[i] = 0.5 * nom_t + prof[i];
        st.z_lower_um[i] = -0.5 * nom_t + 0.5 * env_ref[i];
        st.thickness_um[i] = (std::max)(1.0, st.z_upper_um[i] - st.z_lower_um[i]);
    }
    st.source_desc = L"Nominal Sheet Thickness + Smooth Lower Reference";
    finalize_stats(st);
    return st;
}

inline bool ExportThicknessCsv(const std::wstring& filepath, const ThicknessStudy& st) {
    if (filepath.empty() || !st.valid) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "metric,value,unit\r\n";
    oss << "mean_thickness," << st.mean_t_um << ",um\r\n";
    oss << "min_thickness," << st.min_t_um << ",um\r\n";
    oss << "max_thickness," << st.max_t_um << ",um\r\n";
    oss << "std_thickness," << st.std_t_um << ",um\r\n";
    oss << "range_thickness," << st.range_t_um << ",um\r\n";
    oss << "uniformity," << st.uniformity_pct << ",%\r\n";
    oss << "x_at_min," << st.x_at_min_um << ",um\r\n";
    oss << "x_at_max," << st.x_at_max_um << ",um\r\n\r\n";
    oss << "X_um,Z_upper_um,Z_lower_um,Thickness_um\r\n";
    for (size_t i = 0; i < st.x_um.size(); ++i) {
        oss << st.x_um[i] << "," << st.z_upper_um[i] << "," << st.z_lower_um[i] << "," << st.thickness_um[i] << "\r\n";
    }
    const std::string s = oss.str();
    const size_t nw = fwrite(s.data(), 1, s.size(), fp);
    fclose(fp);
    return nw == s.size();
}

// ============================================================================
// 22B Implementation
// ============================================================================

inline ForceVolumeStudy LoadAndAnalyzeForceVolume(
    const std::wstring& samplesDir,
    const ForceVolumeConfig& cfg = ForceVolumeConfig{}
) {
    ForceVolumeStudy out;
    std::wstring path = cfg.source_path;
    if (path.empty() || !detail::file_exists_w(path)) {
        path = detail::resolve_sample_file(samplesDir, L"Collagen fibril Force volume.sur");
    }

    const int model = (std::clamp)(cfg.model_type, 0, 1);
    const double k_spr = (std::max)(cfg.spring_k_n_per_m, 1e-4);
    const double sens = (std::max)(cfg.sensitivity_nm_per_v, 1e-3);
    const double tip_r = (std::max)(cfg.tip_radius_nm, 0.5);
    const double nu = (std::clamp)(cfg.poisson_nu, 0.0, 0.499);
    const double geom = (4.0 / 3.0) * std::sqrt(tip_r);

    detail::CachedForceVolume fv;
    if (!path.empty() && detail::load_force_volume_cached(path, fv)) {
        const int nx = fv.nx;
        const int ny = fv.ny;
        const int npix = nx * ny;
        const int pts = fv.pts_per_curve;

        out.nx = nx;
        out.ny = ny;
        out.pts_per_curve = pts;
        out.dx_um = fv.dx_um;
        out.dy_um = fv.dy_um;
        out.source_label = fv.label;
        out.modulus_mpa.assign(static_cast<size_t>(npix), 0.0);
        out.adhesion_nn.assign(static_cast<size_t>(npix), 0.0);
        out.topo_nm.assign(static_cast<size_t>(npix), 0.0);

        std::vector<double> f_corr(static_cast<size_t>(pts), 0.0);
        std::vector<double> valid_mods;
        valid_mods.reserve(static_cast<size_t>(npix));
        double sum_adh = 0.0, max_adh = 0.0;

        for (int p = 0; p < npix; ++p) {
            const double* d_ptr = fv.sig0_nm.data() + static_cast<size_t>(p) * static_cast<size_t>(pts);
            const double* v_ptr = fv.sig1_v.data() + static_cast<size_t>(p) * static_cast<size_t>(pts);

            int turn = 0;
            double d_min = d_ptr[0];
            for (int i = 1; i < pts; ++i) {
                if (d_ptr[i] < d_min) {
                    d_min = d_ptr[i];
                    turn = i;
                }
            }
            if (turn < 6 || turn >= pts - 4) turn = pts / 2;

            const int base_n = (std::min)(35, (std::max)(6, turn / 4));
            double v_base = 0.0;
            for (int i = 0; i < base_n; ++i) v_base += v_ptr[i];
            v_base /= static_cast<double>(base_n);

            const double scale_nn = sens * k_spr;
            double max_f = 0.0;
            for (int i = 0; i <= turn; ++i) {
                const double fn = (v_ptr[i] - v_base) * scale_nn;
                f_corr[static_cast<size_t>(i)] = fn;
                if (fn > max_f) max_f = fn;
            }
            double min_ret_f = 0.0;
            for (int i = turn; i < pts; ++i) {
                const double fn = (v_ptr[i] - v_base) * scale_nn;
                f_corr[static_cast<size_t>(i)] = fn;
                if (fn < min_ret_f) min_ret_f = fn;
            }
            const double adh = (std::max)(0.0, -min_ret_f);
            out.adhesion_nn[static_cast<size_t>(p)] = adh;
            sum_adh += adh;
            if (adh > max_adh) max_adh = adh;

            int i_c = turn;
            const double f_thr = 0.05 * (std::max)(max_f, 1e-6);
            for (int i = base_n; i <= turn; ++i) {
                if (f_corr[static_cast<size_t>(i)] > f_thr) {
                    int pos_cnt = 0;
                    const int chk_end = (std::min)(turn + 1, i + 4);
                    for (int k = i; k < chk_end; ++k) {
                        if (f_corr[static_cast<size_t>(k)] > 0.0) ++pos_cnt;
                    }
                    if (pos_cnt >= 2) {
                        i_c = i;
                        break;
                    }
                }
            }
            const double z0 = d_ptr[i_c];
            out.topo_nm[static_cast<size_t>(p)] = z0;

            double e_mpa = 0.0;
            if (max_f > 1e-6) {
                const double f_lo = 0.15 * max_f;
                const double f_hi = 0.85 * max_f;
                const double f_adh_term = (model == 1) ? adh : 0.0;
                double sxx = 0.0, sxy = 0.0;
                int fit_n = 0;
                for (int i = i_c; i <= turn; ++i) {
                    const double fv_i = f_corr[static_cast<size_t>(i)];
                    const double delta = z0 - d_ptr[i];
                    if (delta > 0.05 && fv_i >= f_lo && fv_i <= f_hi) {
                        const double x = delta * std::sqrt(delta);
                        const double y = fv_i + f_adh_term;
                        sxx += x * x;
                        sxy += x * y;
                        ++fit_n;
                    }
                }
                if (fit_n < 2) {
                    sxx = 0.0;
                    sxy = 0.0;
                    for (int i = i_c; i <= turn; ++i) {
                        const double fv_i = f_corr[static_cast<size_t>(i)];
                        const double delta = z0 - d_ptr[i];
                        if (delta > 0.05 && fv_i > 0.0) {
                            const double x = delta * std::sqrt(delta);
                            sxx += x * x;
                            sxy += x * (fv_i + f_adh_term);
                        }
                    }
                }
                if (sxx > 1e-18) {
                    const double slope = (std::max)(0.0, sxy / sxx);
                    const double e_star = slope / geom; // GPa
                    e_mpa = (std::clamp)(e_star * (1.0 - nu * nu) * 1000.0, 0.1, 200000.0);
                }
            }
            out.modulus_mpa[static_cast<size_t>(p)] = e_mpa;
            if (e_mpa > 0.0) valid_mods.push_back(e_mpa);
        }

        if (!valid_mods.empty()) {
            double sm = 0.0;
            for (double v : valid_mods) sm += v;
            out.mean_modulus_mpa = sm / static_cast<double>(valid_mods.size());
            std::sort(valid_mods.begin(), valid_mods.end());
            out.median_modulus_mpa = detail::quantile_sorted(valid_mods, 0.5);
            out.p10_modulus_mpa = detail::quantile_sorted(valid_mods, 0.10);
            out.p90_modulus_mpa = detail::quantile_sorted(valid_mods, 0.90);
        }
        out.mean_adhesion_nn = sum_adh / static_cast<double>(npix);
        out.max_adhesion_nn = max_adh;

        out.sel_ix = (std::clamp)(cfg.sel_ix, 0, nx - 1);
        out.sel_iy = (std::clamp)(cfg.sel_iy, 0, ny - 1);
        const int sel_p = out.sel_iy * nx + out.sel_ix;
        out.sel_modulus_mpa = out.modulus_mpa[static_cast<size_t>(sel_p)];
        out.sel_adhesion_nn = out.adhesion_nn[static_cast<size_t>(sel_p)];

        // Extract selected pixel full curve for AnalyzeForceCurve
        const double* sd = fv.sig0_nm.data() + static_cast<size_t>(sel_p) * static_cast<size_t>(pts);
        const double* sv = fv.sig1_v.data() + static_cast<size_t>(sel_p) * static_cast<size_t>(pts);
        int turn = 0;
        double dmin = sd[0];
        for (int i = 1; i < pts; ++i) {
            if (sd[i] < dmin) { dmin = sd[i]; turn = i; }
        }
        if (turn < 4 || turn >= pts - 2) turn = pts / 2;

        m11::spip::ForceCurveData fc_data;
        fc_data.valid = true;
        fc_data.z_is_separation = true;
        fc_data.curve_count = npix;
        fc_data.active_curve_idx = sel_p;
        fc_data.source_label = fv.label;
        const double scale_nn = sens * k_spr;
        for (int i = 0; i <= turn; ++i) {
            fc_data.app_z_nm.push_back(sd[i]);
            fc_data.app_f_nn.push_back(sv[i] * scale_nn);
        }
        for (int i = turn; i < pts; ++i) {
            fc_data.ret_z_nm.push_back(sd[i]);
            fc_data.ret_f_nn.push_back(sv[i] * scale_nn);
        }
        m11::spip::ForceCurveConfig fc_cfg;
        fc_cfg.model_type = model;
        fc_cfg.spring_k_n_per_m = k_spr;
        fc_cfg.tip_radius_nm = tip_r;
        fc_cfg.poisson_nu = nu;
        fc_cfg.sensitivity_nm_per_v = sens;
        out.sel_curve_res = m11::spip::AnalyzeForceCurve(fc_data, fc_cfg);
        out.valid = !valid_mods.empty();
        return out;
    }

    // Calibrated 32x32 synthetic Force Volume fallback when no sample file is present
    constexpr int kN = 32;
    out.nx = kN;
    out.ny = kN;
    out.pts_per_curve = 256;
    out.dx_um = 0.02;
    out.dy_um = 0.02;
    out.source_label = L"Synthetic Fibril Force Volume (32x32)";
    out.modulus_mpa.resize(kN * kN);
    out.adhesion_nn.resize(kN * kN);
    out.topo_nm.resize(kN * kN);

    std::vector<double> mods;
    mods.reserve(kN * kN);
    double sum_a = 0.0, max_a = 0.0;
    for (int y = 0; y < kN; ++y) {
        for (int x = 0; x < kN; ++x) {
            const double u = (static_cast<double>(x) - 15.5) * 0.02;
            const double v = (static_cast<double>(y) - 15.5) * 0.02;
            const double d_fib = std::abs(0.85 * u - 0.52 * v);
            const double mask = std::exp(-(d_fib * d_fib) / (2.0 * 0.055 * 0.055));
            const double e = 120.0 + 1680.0 * mask;
            const double a = 8.5 + 6.0 * (1.0 - mask);
            const double h = 15.0 + 48.0 * mask;
            const size_t idx = static_cast<size_t>(y) * kN + x;
            out.modulus_mpa[idx] = e;
            out.adhesion_nn[idx] = a;
            out.topo_nm[idx] = h;
            mods.push_back(e);
            sum_a += a;
            if (a > max_a) max_a = a;
        }
    }
    double sm = 0.0;
    for (double v : mods) sm += v;
    out.mean_modulus_mpa = sm / static_cast<double>(mods.size());
    std::sort(mods.begin(), mods.end());
    out.median_modulus_mpa = detail::quantile_sorted(mods, 0.5);
    out.p10_modulus_mpa = detail::quantile_sorted(mods, 0.10);
    out.p90_modulus_mpa = detail::quantile_sorted(mods, 0.90);
    out.mean_adhesion_nn = sum_a / static_cast<double>(kN * kN);
    out.max_adhesion_nn = max_a;
    out.sel_ix = (std::clamp)(cfg.sel_ix, 0, kN - 1);
    out.sel_iy = (std::clamp)(cfg.sel_iy, 0, kN - 1);
    const size_t si = static_cast<size_t>(out.sel_iy) * kN + out.sel_ix;
    out.sel_modulus_mpa = out.modulus_mpa[si];
    out.sel_adhesion_nn = out.adhesion_nn[si];

    m11::spip::ForceCurveData syn_fc;
    m11::spip::detail::synthesize_dmt_curves(out.sel_modulus_mpa, tip_r, nu, k_spr, out.sel_adhesion_nn, 8.0, syn_fc);
    m11::spip::ForceCurveConfig fc_cfg;
    fc_cfg.model_type = model;
    fc_cfg.spring_k_n_per_m = k_spr;
    fc_cfg.tip_radius_nm = tip_r;
    fc_cfg.poisson_nu = nu;
    out.sel_curve_res = m11::spip::AnalyzeForceCurve(syn_fc, fc_cfg);
    out.valid = true;
    return out;
}

inline bool ExportForceVolumeCsv(const std::wstring& filepath, const ForceVolumeStudy& fv) {
    if (filepath.empty() || !fv.valid) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "ix,iy,x_um,y_um,Modulus_MPa,Adhesion_nN,Topo_nm\r\n";
    for (int y = 0; y < fv.ny; ++y) {
        for (int x = 0; x < fv.nx; ++x) {
            const size_t i = static_cast<size_t>(y) * fv.nx + x;
            oss << x << "," << y << "," << (x * fv.dx_um) << "," << (y * fv.dy_um) << ","
                << fv.modulus_mpa[i] << "," << fv.adhesion_nn[i] << "," << fv.topo_nm[i] << "\r\n";
        }
    }
    const std::string s = oss.str();
    const size_t nw = fwrite(s.data(), 1, s.size(), fp);
    fclose(fp);
    return nw == s.size();
}

// ============================================================================
// 22C Implementation
// ============================================================================

inline TomographyStudy LoadAndSliceTomographyCube(
    const std::wstring& samplesDir,
    const TomographyConfig& cfg = TomographyConfig{}
) {
    TomographyStudy out;
    std::wstring path = cfg.source_path;
    if (path.empty() || !detail::file_exists_w(path)) {
        path = detail::resolve_sample_file(samplesDir, L"EDS-FIB cube small.sur");
    }

    detail::CachedTomographyCube cube;
    if (path.empty() || !detail::load_tomography_cube_cached(path, cube)) {
        // Synthetic 48x48x16 2-channel 3D cube fallback for GrandSweep
        cube.nx = 48;
        cube.ny = 48;
        cube.nz = 16;
        cube.dx_um = 0.25;
        cube.dy_um = 0.25;
        cube.dz_um = 0.5;
        cube.label = L"Synthetic 3D Tomography Cube (48x48x16)";
        cube.channels = {
            {L"Phase_A", L"A", 120, 210, 255},
            {L"Phase_B", L"B", 255, 130, 60}
        };
        const size_t nvox = static_cast<size_t>(cube.nx) * cube.ny * cube.nz;
        cube.voxels.assign(2, std::vector<uint16_t>(nvox, 0));
        for (int z = 0; z < cube.nz; ++z) {
            for (int y = 0; y < cube.ny; ++y) {
                for (int x = 0; x < cube.nx; ++x) {
                    const double dx0 = (x - 24.0) / 14.0;
                    const double dy0 = (y - 24.0) / 14.0;
                    const double dz0 = (z - 8.0) / 5.0;
                    const double r2 = dx0 * dx0 + dy0 * dy0 + dz0 * dz0;
                    const size_t idx = (static_cast<size_t>(z) * cube.ny + y) * cube.nx + x;
                    cube.voxels[0][idx] = static_cast<uint16_t>((std::clamp)(30.0 + 200.0 * std::exp(-0.8 * r2), 0.0, 255.0));
                    cube.voxels[1][idx] = static_cast<uint16_t>((std::clamp)(220.0 * std::exp(-2.2 * ((x - 16.0)*(x - 16.0)/100.0 + (z - 5.0)*(z - 5.0)/20.0)), 0.0, 255.0));
                }
            }
        }
    }

    const int nch = static_cast<int>(cube.channels.size());
    const int ch = (std::clamp)(cfg.active_channel, 0, nch - 1);
    const int nx = cube.nx, ny = cube.ny, nz = cube.nz;
    const int sx = (cfg.slice_x >= 0) ? (std::clamp)(cfg.slice_x, 0, nx - 1) : (nx / 2);
    const int sy = (cfg.slice_y >= 0) ? (std::clamp)(cfg.slice_y, 0, ny - 1) : (ny / 2);
    const int sz = (cfg.slice_z >= 0) ? (std::clamp)(cfg.slice_z, 0, nz - 1) : (nz / 2);

    out.nx = nx;
    out.ny = ny;
    out.nz = nz;
    out.active_channel = ch;
    out.slice_x = sx;
    out.slice_y = sy;
    out.slice_z = sz;
    out.dx_um = cube.dx_um;
    out.dy_um = cube.dy_um;
    out.dz_um = cube.dz_um;
    out.channels = cube.channels;
    out.source_label = cube.label;
    out.voxel_count = static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny) * static_cast<uint64_t>(nz);

    const auto& act_vox = cube.voxels[static_cast<size_t>(ch)];
    uint16_t vmn = 65535, vmx = 0;
    double vsum = 0.0;
    for (uint16_t v : act_vox) {
        if (v < vmn) vmn = v;
        if (v > vmx) vmx = v;
        vsum += static_cast<double>(v);
    }
    out.val_min = static_cast<double>(vmn);
    out.val_max = static_cast<double>(vmx);
    out.mean_intensity = vsum / static_cast<double>((std::max<uint64_t>)(1ULL, out.voxel_count));
    const double iso_thr = out.val_min + ((std::clamp)(cfg.iso_thresh_pct, 1.0, 99.0) / 100.0) * (std::max)(1.0, out.val_max - out.val_min);
    uint64_t above_cnt = 0;
    for (uint16_t v : act_vox) {
        if (static_cast<double>(v) >= iso_thr) ++above_cnt;
    }
    out.active_vol_pct = 100.0 * static_cast<double>(above_cnt) / static_cast<double>((std::max<uint64_t>)(1ULL, out.voxel_count));

    // Per-channel max for normalized composite blending
    std::vector<float> ch_max(static_cast<size_t>(nch), 1.0f);
    for (int c = 0; c < nch; ++c) {
        uint16_t m = 1;
        for (uint16_t v : cube.voxels[static_cast<size_t>(c)]) if (v > m) m = v;
        ch_max[static_cast<size_t>(c)] = static_cast<float>(m);
    }

    auto vox_at = [&](int c, int x, int y, int z) -> uint16_t {
        return cube.voxels[static_cast<size_t>(c)][(static_cast<size_t>(z) * ny + y) * nx + x];
    };

    out.slice_xy.resize(static_cast<size_t>(nx) * ny);
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            out.slice_xy[static_cast<size_t>(y) * nx + x] = static_cast<float>(vox_at(ch, x, y, sz));
        }
    }
    out.slice_xz.resize(static_cast<size_t>(nx) * nz);
    for (int z = 0; z < nz; ++z) {
        for (int x = 0; x < nx; ++x) {
            out.slice_xz[static_cast<size_t>(z) * nx + x] = static_cast<float>(vox_at(ch, x, sy, z));
        }
    }
    out.slice_yz.resize(static_cast<size_t>(ny) * nz);
    for (int z = 0; z < nz; ++z) {
        for (int y = 0; y < ny; ++y) {
            out.slice_yz[static_cast<size_t>(z) * ny + y] = static_cast<float>(vox_at(ch, sx, y, z));
        }
    }

    if (cfg.mip_composite && nch > 1) {
        auto blend_slice = [&](int w, int h, int plane_mode, std::vector<uint32_t>& argb) {
            argb.resize(static_cast<size_t>(w) * h);
            for (int r = 0; r < h; ++r) {
                for (int c_px = 0; c_px < w; ++c_px) {
                    float acc_r = 12.0f, acc_g = 14.0f, acc_b = 18.0f;
                    for (int c = 0; c < nch; ++c) {
                        uint16_t raw = 0;
                        if (plane_mode == 0) raw = vox_at(c, c_px, r, sz);
                        else if (plane_mode == 1) raw = vox_at(c, c_px, sy, r);
                        else raw = vox_at(c, sx, c_px, r);
                        const float t = (std::clamp)(static_cast<float>(raw) / ch_max[static_cast<size_t>(c)], 0.0f, 1.0f);
                        const float w_c = t * t * 0.78f;
                        acc_r += w_c * cube.channels[static_cast<size_t>(c)].r;
                        acc_g += w_c * cube.channels[static_cast<size_t>(c)].g;
                        acc_b += w_c * cube.channels[static_cast<size_t>(c)].b;
                    }
                    argb[static_cast<size_t>(r) * w + c_px] = detail::pack_argb(
                        255u,
                        static_cast<uint8_t>((std::clamp)(std::lround(acc_r), 0L, 255L)),
                        static_cast<uint8_t>((std::clamp)(std::lround(acc_g), 0L, 255L)),
                        static_cast<uint8_t>((std::clamp)(std::lround(acc_b), 0L, 255L)));
                }
            }
        };
        blend_slice(nx, ny, 0, out.slice_xy_argb);
        blend_slice(nx, nz, 1, out.slice_xz_argb);
        blend_slice(ny, nz, 2, out.slice_yz_argb);
    } else {
        const auto& ci = cube.channels[static_cast<size_t>(ch)];
        const float sc = ch_max[static_cast<size_t>(ch)];
        detail::colorize_slice(out.slice_xy, sc, ci.r, ci.g, ci.b, out.slice_xy_argb);
        detail::colorize_slice(out.slice_xz, sc, ci.r, ci.g, ci.b, out.slice_xz_argb);
        detail::colorize_slice(out.slice_yz, sc, ci.r, ci.g, ci.b, out.slice_yz_argb);
    }

    // 3D Isometric Ray-Marched MIP (160x140)
    out.mip_w = 160;
    out.mip_h = 140;
    out.mip_argb.assign(static_cast<size_t>(out.mip_w) * out.mip_h, detail::pack_argb(255u, 15u, 18u, 26u));
    const double thr_norm = (std::clamp)(cfg.iso_thresh_pct, 1.0, 99.0) / 100.0;
    const auto& ci_act = cube.channels[static_cast<size_t>(ch)];
    const float sc_act = ch_max[static_cast<size_t>(ch)];

    for (int py = 0; py < out.mip_h; ++py) {
        for (int px = 0; px < out.mip_w; ++px) {
            // Isometric projection inverse ray over depth steps u in [-1, 1]
            const double sx_n = (static_cast<double>(px) / (out.mip_w - 1) - 0.5) * 2.2;
            const double sy_n = (0.5 - static_cast<double>(py) / (out.mip_h - 1)) * 2.2;

            float max_t = 0.0f;
            float best_r = 15.0f, best_g = 18.0f, best_b = 26.0f;
            bool hit = false;
            constexpr int kSteps = 28;
            for (int s = 0; s < kSteps; ++s) {
                // Depth along view vector (1, 1, 0.85)
                const double t_ray = -1.2 + 2.4 * static_cast<double>(s) / (kSteps - 1);
                const double vx = 0.5 + 0.42 * (sx_n + t_ray * 0.55 - sy_n * 0.45);
                const double vy = 0.5 + 0.42 * (-sx_n + t_ray * 0.55 - sy_n * 0.45);
                const double vz = 0.5 + 0.55 * (sy_n + t_ray * 0.5);
                if (vx < 0.0 || vx >= 1.0 || vy < 0.0 || vy >= 1.0 || vz < 0.0 || vz >= 1.0) continue;

                const int ix = (std::clamp)(static_cast<int>(vx * nx), 0, nx - 1);
                const int iy = (std::clamp)(static_cast<int>(vy * ny), 0, ny - 1);
                const int iz = (std::clamp)(static_cast<int>(vz * nz), 0, nz - 1);
                const float tn = static_cast<float>(vox_at(ch, ix, iy, iz)) / sc_act;
                if (tn >= static_cast<float>(thr_norm) * 0.45f && tn > max_t) {
                    max_t = tn;
                    hit = true;
                    const float shade = 0.45f + 0.55f * (1.0f - static_cast<float>(s) / kSteps);
                    if (cfg.mip_composite && nch > 1) {
                        float ar = 0.0f, ag = 0.0f, ab = 0.0f;
                        for (int c = 0; c < nch; ++c) {
                            const float tc = static_cast<float>(vox_at(c, ix, iy, iz)) / ch_max[static_cast<size_t>(c)];
                            ar += tc * cube.channels[static_cast<size_t>(c)].r;
                            ag += tc * cube.channels[static_cast<size_t>(c)].g;
                            ab += tc * cube.channels[static_cast<size_t>(c)].b;
                        }
                        best_r = shade * ar * 0.65f;
                        best_g = shade * ag * 0.65f;
                        best_b = shade * ab * 0.65f;
                    } else {
                        best_r = shade * tn * ci_act.r;
                        best_g = shade * tn * ci_act.g;
                        best_b = shade * tn * ci_act.b;
                    }
                }
            }
            if (hit) {
                out.mip_argb[static_cast<size_t>(py) * out.mip_w + px] = detail::pack_argb(
                    255u,
                    static_cast<uint8_t>((std::clamp)(std::lround(best_r), 0L, 255L)),
                    static_cast<uint8_t>((std::clamp)(std::lround(best_g), 0L, 255L)),
                    static_cast<uint8_t>((std::clamp)(std::lround(best_b), 0L, 255L)));
            }
        }
    }

    out.valid = true;
    return out;
}

inline bool ExportTomographyCsv(const std::wstring& filepath, const TomographyStudy& tomo) {
    if (filepath.empty() || !tomo.valid) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "metric,value,unit\r\n";
    oss << "nx," << tomo.nx << ",px\r\n";
    oss << "ny," << tomo.ny << ",px\r\n";
    oss << "nz," << tomo.nz << ",slices\r\n";
    oss << "channels," << tomo.channels.size() << ",count\r\n";
    oss << "active_channel," << tomo.active_channel << ",index\r\n";
    oss << "slice_x," << tomo.slice_x << ",index\r\n";
    oss << "slice_y," << tomo.slice_y << ",index\r\n";
    oss << "slice_z," << tomo.slice_z << ",index\r\n";
    oss << "val_min," << tomo.val_min << ",counts\r\n";
    oss << "val_max," << tomo.val_max << ",counts\r\n";
    oss << "mean_intensity," << tomo.mean_intensity << ",counts\r\n";
    oss << "active_volume," << tomo.active_vol_pct << ",%\r\n\r\n";
    oss << "SliceXY_y,SliceXY_x,Intensity\r\n";
    const int step_y = (std::max)(1, tomo.ny / 32);
    const int step_x = (std::max)(1, tomo.nx / 32);
    for (int y = 0; y < tomo.ny; y += step_y) {
        for (int x = 0; x < tomo.nx; x += step_x) {
            oss << y << "," << x << "," << tomo.slice_xy[static_cast<size_t>(y) * tomo.nx + x] << "\r\n";
        }
    }
    const std::string s = oss.str();
    const size_t nw = fwrite(s.data(), 1, s.size(), fp);
    fclose(fp);
    return nw == s.size();
}

inline size_t PurgeStage22Caches() {
    size_t freed = 0;
    {
        std::lock_guard<std::mutex> lk(detail::fv_cache_mutex());
        auto& fv = detail::fv_cache_entry();
        freed += fv.sig0_nm.capacity() * sizeof(double) +
                 fv.sig1_v.capacity() * sizeof(double);
        if (!fv.path.empty()) freed += fv.path.capacity() * sizeof(wchar_t);
        if (!fv.label.empty()) freed += fv.label.capacity() * sizeof(wchar_t);
        fv = detail::CachedForceVolume{};
        fv.sig0_nm.shrink_to_fit();
        fv.sig1_v.shrink_to_fit();
        fv.path.shrink_to_fit();
        fv.label.shrink_to_fit();
    }
    {
        std::lock_guard<std::mutex> lk(detail::tomo_cache_mutex());
        auto& tc = detail::tomo_cache_entry();
        for (const auto& v : tc.voxels) freed += v.capacity() * sizeof(uint16_t);
        if (!tc.path.empty()) freed += tc.path.capacity() * sizeof(wchar_t);
        if (!tc.label.empty()) freed += tc.label.capacity() * sizeof(wchar_t);
        freed += tc.channels.capacity() * sizeof(TomographyChannelInfo);
        tc = detail::CachedTomographyCube{};
        tc.voxels.shrink_to_fit();
        tc.channels.shrink_to_fit();
        tc.path.shrink_to_fit();
        tc.label.shrink_to_fit();
    }
    return freed;
}

} // namespace m11::stage22
