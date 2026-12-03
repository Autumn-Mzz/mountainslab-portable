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
#include <gl/gl.h>

#ifndef GL_BGRA_EXT
#define GL_BGRA_EXT 0x80E1
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <limits>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "m11_colorbar_lut.hpp"
#include "m11_i18n_lang.hpp"

namespace m11 {

namespace font_pool {

enum class FamilyId : int { YaHei = 0, Consolas = 1, SegoeUI = 2, SansFallback = 3 };

namespace detail {

inline const wchar_t* family_name(FamilyId fam) {
    switch (fam) {
    case FamilyId::YaHei:        return L"Microsoft YaHei UI";
    case FamilyId::Consolas:     return L"Consolas";
    case FamilyId::SegoeUI:      return L"Segoe UI";
    case FamilyId::SansFallback: return L"Arial";
    default:                     return L"Microsoft YaHei UI";
    }
}

struct FontPoolStorage {
    std::mutex mu;
    std::unordered_map<uint64_t, std::unique_ptr<Gdiplus::Font>> fonts;

    ~FontPoolStorage() {
        // Explicit ClearFontCache() should run before GdiplusShutdown; avoid invalid GDI+ handle calls at CRT teardown.
        for (auto& kv : fonts) {
            kv.second.release();
        }
        fonts.clear();
    }
};

inline FontPoolStorage& storage() {
    static FontPoolStorage inst;
    return inst;
}

} // namespace detail

inline const Gdiplus::Font& GetCachedFont(FamilyId fam, float pt_size, int style = Gdiplus::FontStyleRegular) {
    const float clamped_pt = (std::clamp)(pt_size, 4.0f, 128.0f);
    const int32_t pt_dec = static_cast<int32_t>(std::lround(clamped_pt * 10.0f));
    const uint64_t key =
        (static_cast<uint64_t>(static_cast<int>(fam) & 0xF) << 40) |
        (static_cast<uint64_t>(static_cast<uint16_t>(style)) << 24) |
        static_cast<uint32_t>(pt_dec);

    auto& st = detail::storage();
    std::lock_guard<std::mutex> lk(st.mu);
    auto it = st.fonts.find(key);
    if (it != st.fonts.end() && it->second && it->second->GetLastStatus() == Gdiplus::Ok) {
        return *it->second;
    }

    const Gdiplus::REAL px_sz = (static_cast<Gdiplus::REAL>(pt_dec) * 0.1f) * (96.0f / 72.0f);
    auto f = std::make_unique<Gdiplus::Font>(detail::family_name(fam), px_sz, style, Gdiplus::UnitPixel);
    if (f->GetLastStatus() != Gdiplus::Ok) {
        f = std::make_unique<Gdiplus::Font>(L"Arial", px_sz, style, Gdiplus::UnitPixel);
        if (f->GetLastStatus() != Gdiplus::Ok) {
            f = std::make_unique<Gdiplus::Font>(Gdiplus::FontFamily::GenericSansSerif(), px_sz, style, Gdiplus::UnitPixel);
        }
    }
    const Gdiplus::Font& ref = *f;
    st.fonts[key] = std::move(f);
    return ref;
}

inline void ClearFontCache() {
    auto& st = detail::storage();
    std::lock_guard<std::mutex> lk(st.mu);
    st.fonts.clear();
}

} // namespace font_pool

namespace gl {

// ============================================================================
// 1. Self-Contained RFC-1951 Inflate, ZIP Reader, Material & HDR Loader
// ============================================================================

namespace detail {

constexpr double kPi = 3.14159265358979323846;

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
        if (nbits == 0) {
            out = 0;
            return true;
        }
        if (!ensure(nbits)) return false;
        out = bit_buf & ((1u << nbits) - 1u);
        bit_buf >>= nbits;
        bit_cnt -= nbits;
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

struct HuffTree {
    static constexpr int kMaxBits = 15;
    std::array<int, kMaxBits + 1> count{};
    std::array<int, kMaxBits + 1> offsets{};
    std::vector<int> symbols;
    int max_len = 0;

    bool build(const int* lengths, int num_syms) {
        count.fill(0);
        max_len = 0;
        for (int i = 0; i < num_syms; ++i) {
            int l = lengths[i];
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
            int l = lengths[sym];
            if (l != 0) {
                symbols[static_cast<size_t>(next_pos[l]++)] = sym;
            }
        }
        return true;
    }

    bool decode(BitReader& br, int& out_sym) const {
        if (max_len == 0) return false;
        int code = 0;
        int first = 0;
        int index = 0;
        for (int len = 1; len <= max_len; ++len) {
            uint32_t bit = 0;
            if (!br.read_bits(1, bit)) return false;
            code |= static_cast<int>(bit);
            int c = count[len];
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

inline bool inflate_raw(const uint8_t* src, size_t src_len, size_t expected_size, std::vector<uint8_t>& out) {
    out.clear();
    if (expected_size > 0 && expected_size < (256u * 1024u * 1024u)) {
        out.reserve(expected_size);
    }

    BitReader br{src, src_len, 0, 0, 0};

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
            uint16_t len = read_u16_le(hdr);
            uint16_t nlen = read_u16_le(hdr + 2);
            if (static_cast<uint16_t>(len ^ 0xFFFFu) != nlen) return false;
            size_t old_sz = out.size();
            out.resize(old_sz + len);
            if (!br.read_aligned_bytes(out.data() + old_sz, len)) return false;
            continue;
        }

        HuffTree lit_tree;
        HuffTree dist_tree;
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
            uint32_t hlit_raw = 0, hdist_raw = 0, hclen_raw = 0;
            if (!br.read_bits(5, hlit_raw) || !br.read_bits(5, hdist_raw) || !br.read_bits(4, hclen_raw)) {
                return false;
            }
            int hlit = static_cast<int>(hlit_raw) + 257;
            int hdist = static_cast<int>(hdist_raw) + 1;
            int hclen = static_cast<int>(hclen_raw) + 4;
            if (hlit > 286 || hdist > 30) return false;

            int cl_lens[19]{};
            for (int i = 0; i < hclen; ++i) {
                uint32_t v = 0;
                if (!br.read_bits(3, v)) return false;
                cl_lens[kClOrder[i]] = static_cast<int>(v);
            }
            HuffTree cl_tree;
            if (!cl_tree.build(cl_lens, 19)) return false;

            std::vector<int> all_lens(static_cast<size_t>(hlit + hdist), 0);
            int idx = 0;
            while (idx < hlit + hdist) {
                int sym = 0;
                if (!cl_tree.decode(br, sym)) return false;
                if (sym < 16) {
                    all_lens[static_cast<size_t>(idx++)] = sym;
                } else {
                    int rep = 0;
                    int val = 0;
                    uint32_t extra = 0;
                    if (sym == 16) {
                        if (idx == 0 || !br.read_bits(2, extra)) return false;
                        val = all_lens[static_cast<size_t>(idx - 1)];
                        rep = 3 + static_cast<int>(extra);
                    } else if (sym == 17) {
                        if (!br.read_bits(3, extra)) return false;
                        val = 0;
                        rep = 3 + static_cast<int>(extra);
                    } else {
                        if (!br.read_bits(7, extra)) return false;
                        val = 0;
                        rep = 11 + static_cast<int>(extra);
                    }
                    if (idx + rep > hlit + hdist) return false;
                    for (int k = 0; k < rep; ++k) all_lens[static_cast<size_t>(idx++)] = val;
                }
            }
            if (all_lens[256] == 0) return false;
            if (!lit_tree.build(all_lens.data(), hlit)) return false;
            if (!dist_tree.build(all_lens.data() + hlit, hdist)) return false;
        }

        for (;;) {
            int sym = 0;
            if (!lit_tree.decode(br, sym)) return false;
            if (sym < 256) {
                out.push_back(static_cast<uint8_t>(sym));
            } else if (sym == 256) {
                break;
            } else {
                int lidx = sym - 257;
                if (lidx < 0 || lidx >= 29) return false;
                uint32_t lextra = 0;
                if (!br.read_bits(kLenExtra[lidx], lextra)) return false;
                int length = kLenBase[lidx] + static_cast<int>(lextra);

                int dsym = 0;
                if (!dist_tree.decode(br, dsym) || dsym < 0 || dsym >= 30) return false;
                uint32_t dextra = 0;
                if (!br.read_bits(kDistExtra[dsym], dextra)) return false;
                int dist = kDistBase[dsym] + static_cast<int>(dextra);
                if (dist <= 0 || static_cast<size_t>(dist) > out.size()) return false;

                size_t copy_pos = out.size() - static_cast<size_t>(dist);
                for (int k = 0; k < length; ++k) {
                    out.push_back(out[copy_pos + static_cast<size_t>(k)]);
                }
            }
        }
    } while (bfinal == 0);

    return true;
}

inline std::string normalize_slash(std::string s) {
    for (char& ch : s) {
        if (ch == '\\') ch = '/';
    }
    return s;
}

inline std::string trim_copy(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

inline bool parse_json_array_floats(const std::string& json, const std::string& key, float* dst, int max_n) {
    size_t pos = json.find("\"" + key + "\"");
    if (pos == std::string::npos) return false;
    size_t br_open = json.find('[', pos);
    size_t br_close = (br_open != std::string::npos) ? json.find(']', br_open) : std::string::npos;
    if (br_open == std::string::npos || br_close == std::string::npos) return false;
    std::string inner = json.substr(br_open + 1, br_close - br_open - 1);
    for (char& c : inner) {
        if (c == ',') c = ' ';
    }
    std::istringstream iss(inner);
    int idx = 0;
    float val = 0.0f;
    while (idx < max_n && (iss >> val)) {
        dst[idx++] = val;
    }
    return idx == max_n;
}

inline bool parse_json_float_default(const std::string& json, const std::string& key, float& out) {
    size_t pos = json.find("\"" + key + "\"");
    if (pos == std::string::npos) return false;
    size_t def_pos = json.find("\"default\"", pos);
    if (def_pos == std::string::npos) return false;
    size_t colon = json.find(':', def_pos);
    if (colon == std::string::npos) return false;
    std::istringstream iss(json.substr(colon + 1));
    float val = 0.0f;
    if (iss >> val) {
        out = val;
        return true;
    }
    return false;
}

} // namespace detail

struct PhongMaterialParams {
    float ambient[4] = {0.25f, 0.25f, 0.25f, 1.0f};
    float diffuse[4] = {0.60f, 0.60f, 0.60f, 1.0f};
    float specular[3] = {0.50f, 0.50f, 0.50f};
    float shininess = 80.0f;
};

struct HdrImage {
    int width = 0;
    int height = 0;
    std::vector<float> rgb; // 3 floats per pixel
    float avg_rgb[3] = {1.0f, 1.0f, 1.0f};
};

inline std::wstring ResolveDefaultMreMediaPath() {
    wchar_t buf[MAX_PATH]{};
    DWORD n = ::GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        std::wstring exePath(buf, n);
        size_t pos = exePath.find_last_of(L"\\/");
        if (pos != std::wstring::npos) {
            std::wstring dir = exePath.substr(0, pos);
            auto exists = [](const std::wstring& p) {
                DWORD a = ::GetFileAttributesW(p.c_str());
                return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) == 0;
            };
            std::wstring p1 = dir + L"\\assets\\MRE.media";
            if (exists(p1)) return p1;
            std::wstring p2 = dir + L"\\..\\assets\\MRE.media";
            if (exists(p2)) return p2;
            if (exists(L"assets\\MRE.media")) return L"assets\\MRE.media";
            return p1;
        }
    }
    return L"assets\\MRE.media";
}

class MreMediaArchive {
public:
    struct EntryInfo {
        std::string name;
        uint16_t method = 0;
        uint32_t comp_size = 0;
        uint32_t uncomp_size = 0;
        uint32_t local_header_offset = 0;
    };

    bool load(const std::wstring& path = L"") {
        const std::wstring resolved_path = path.empty() ? ResolveDefaultMreMediaPath() : path;
        loaded_ = false;
        archive_bytes_.clear();
        entries_.clear();
        index_map_.clear();
        last_error_.clear();

        FILE* fp = nullptr;
        if (_wfopen_s(&fp, resolved_path.c_str(), L"rb") != 0 || !fp) {
            last_error_ = "Failed to open MRE.media";
            return false;
        }
        _fseeki64(fp, 0, SEEK_END);
        __int64 fsz = _ftelli64(fp);
        _fseeki64(fp, 0, SEEK_SET);
        if (fsz <= 22 || fsz > 512LL * 1024LL * 1024LL) {
            fclose(fp);
            last_error_ = "Invalid MRE.media size";
            return false;
        }
        archive_bytes_.resize(static_cast<size_t>(fsz));
        size_t nr = fread(archive_bytes_.data(), 1, archive_bytes_.size(), fp);
        fclose(fp);
        if (nr != archive_bytes_.size()) {
            last_error_ = "Short read on MRE.media";
            return false;
        }

        // Locate End of Central Directory (0x06054b50)
        size_t min_off = (archive_bytes_.size() > 65557) ? (archive_bytes_.size() - 65557) : 0;
        size_t eocd = std::string::npos;
        for (size_t pos = archive_bytes_.size() - 22;; --pos) {
            if (detail::read_u32_le(archive_bytes_.data() + pos) == 0x06054b50u) {
                eocd = pos;
                break;
            }
            if (pos == min_off) break;
        }
        if (eocd == std::string::npos) {
            last_error_ = "ZIP EOCD signature not found";
            return false;
        }

        uint16_t total_entries = detail::read_u16_le(archive_bytes_.data() + eocd + 10);
        uint32_t cd_size = detail::read_u32_le(archive_bytes_.data() + eocd + 12);
        uint32_t cd_off = detail::read_u32_le(archive_bytes_.data() + eocd + 16);
        if (static_cast<size_t>(cd_off) + static_cast<size_t>(cd_size) > archive_bytes_.size()) {
            last_error_ = "ZIP Central Directory out of bounds";
            return false;
        }

        size_t cur = cd_off;
        for (uint16_t i = 0; i < total_entries; ++i) {
            if (cur + 46 > archive_bytes_.size()) break;
            if (detail::read_u32_le(archive_bytes_.data() + cur) != 0x02014b50u) {
                last_error_ = "ZIP CD entry signature mismatch";
                return false;
            }
            uint16_t method = detail::read_u16_le(archive_bytes_.data() + cur + 10);
            uint32_t comp_sz = detail::read_u32_le(archive_bytes_.data() + cur + 20);
            uint32_t uncomp_sz = detail::read_u32_le(archive_bytes_.data() + cur + 24);
            uint16_t name_len = detail::read_u16_le(archive_bytes_.data() + cur + 28);
            uint16_t extra_len = detail::read_u16_le(archive_bytes_.data() + cur + 30);
            uint16_t comm_len = detail::read_u16_le(archive_bytes_.data() + cur + 32);
            uint32_t lfh_off = detail::read_u32_le(archive_bytes_.data() + cur + 42);
            if (cur + 46 + name_len > archive_bytes_.size()) break;

            std::string name(reinterpret_cast<const char*>(archive_bytes_.data() + cur + 46), name_len);
            name = detail::normalize_slash(name);

            EntryInfo info{};
            info.name = name;
            info.method = method;
            info.comp_size = comp_sz;
            info.uncomp_size = uncomp_sz;
            info.local_header_offset = lfh_off;
            index_map_[name] = entries_.size();
            entries_.push_back(std::move(info));

            cur += 46 + static_cast<size_t>(name_len) + extra_len + comm_len;
        }

        loaded_ = !entries_.empty();
        if (!loaded_) last_error_ = "No entries parsed from MRE.media";
        return loaded_;
    }

    bool is_loaded() const { return loaded_; }
    size_t asset_count() const { return entries_.size(); }
    const std::string& last_error() const { return last_error_; }

    bool has_entry(const std::string& name) const {
        return index_map_.find(detail::normalize_slash(name)) != index_map_.end();
    }

    bool read_entry(const std::string& name, std::vector<uint8_t>& out) const {
        out.clear();
        auto it = index_map_.find(detail::normalize_slash(name));
        if (it == index_map_.end()) return false;
        const EntryInfo& e = entries_[it->second];
        size_t lfh = e.local_header_offset;
        if (lfh + 30 > archive_bytes_.size()) return false;
        if (detail::read_u32_le(archive_bytes_.data() + lfh) != 0x04034b50u) return false;
        uint16_t fname_len = detail::read_u16_le(archive_bytes_.data() + lfh + 26);
        uint16_t extra_len = detail::read_u16_le(archive_bytes_.data() + lfh + 28);
        size_t payload_off = lfh + 30 + static_cast<size_t>(fname_len) + extra_len;
        if (payload_off + e.comp_size > archive_bytes_.size()) return false;

        if (e.method == 0) {
            out.assign(
                archive_bytes_.begin() + static_cast<ptrdiff_t>(payload_off),
                archive_bytes_.begin() + static_cast<ptrdiff_t>(payload_off + e.uncomp_size)
            );
            return true;
        }
        if (e.method == 8) {
            return detail::inflate_raw(archive_bytes_.data() + payload_off, e.comp_size, e.uncomp_size, out);
        }
        return false;
    }

    bool read_text(const std::string& name, std::string& out) const {
        std::vector<uint8_t> bytes;
        if (!read_entry(name, bytes)) return false;
        out.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        return true;
    }

    bool resolve_shader(const std::string& entry_name, std::string& out_source, bool prepend_version330 = true) const {
        std::unordered_set<std::string> visited;
        std::string resolved;
        if (!resolve_shader_recursive(detail::normalize_slash(entry_name), visited, resolved)) {
            return false;
        }
        if (prepend_version330) {
            out_source = "#version 330 core\n" + resolved;
        } else {
            out_source = resolved;
        }
        return true;
    }

    PhongMaterialParams load_phong_material() const {
        PhongMaterialParams mat{};
        std::string json;
        if (!read_text("Materials/Phong.material", json)) return mat;
        size_t p = json.find("\"PhongMat\"");
        std::string slice = (p != std::string::npos) ? json.substr(p) : json;
        size_t amb = slice.find("\"material.ambient\"");
        if (amb != std::string::npos) {
            detail::parse_json_array_floats(slice.substr(amb, 220), "default", mat.ambient, 4);
        }
        size_t dif = slice.find("\"material.diffuse\"");
        if (dif != std::string::npos) {
            detail::parse_json_array_floats(slice.substr(dif, 220), "default", mat.diffuse, 4);
        }
        size_t spc = slice.find("\"material.specular\"");
        if (spc != std::string::npos) {
            detail::parse_json_array_floats(slice.substr(spc, 220), "default", mat.specular, 3);
        }
        size_t shi = slice.find("\"material.shininess\"");
        if (shi != std::string::npos) {
            detail::parse_json_float_default(slice.substr(shi, 180), "material.shininess", mat.shininess);
        }
        return mat;
    }

    bool decode_hdr(const std::string& entry_name, HdrImage& out_img) const {
        out_img = HdrImage{};
        std::vector<uint8_t> raw;
        if (!read_entry(entry_name, raw) || raw.size() < 16) return false;

        // Parse Radiance header until empty line
        size_t pos = 0;
        auto next_line = [&](std::string& line) -> bool {
            if (pos >= raw.size()) return false;
            size_t end = pos;
            while (end < raw.size() && raw[end] != '\n') ++end;
            line.assign(reinterpret_cast<const char*>(raw.data() + pos), end - pos);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            pos = (end < raw.size()) ? (end + 1) : raw.size();
            return true;
        };

        std::string line;
        if (!next_line(line) || (line.rfind("#?RADIANCE", 0) != 0 && line.rfind("#?RGBE", 0) != 0)) {
            return false;
        }
        while (next_line(line)) {
            if (line.empty()) break;
        }
        if (!next_line(line)) return false;

        int w = 0, h = 0;
        char ysign = '-', xsign = '+';
        if (sscanf_s(line.c_str(), " %cY %d %cX %d", &ysign, 1u, &h, &xsign, 1u, &w) != 4 || w <= 0 || h <= 0) {
            return false;
        }
        if (w > 8192 || h > 8192) return false;

        out_img.width = w;
        out_img.height = h;
        out_img.rgb.assign(static_cast<size_t>(w) * static_cast<size_t>(h) * 3u, 0.0f);

        std::vector<uint8_t> scan(static_cast<size_t>(w) * 4u, 0);
        double sum_r = 0.0, sum_g = 0.0, sum_b = 0.0;
        for (int y = 0; y < h; ++y) {
            if (pos + 4 > raw.size()) return false;
            if (raw[pos] == 2 && raw[pos + 1] == 2 &&
                ((static_cast<int>(raw[pos + 2]) << 8) | raw[pos + 3]) == w) {
                pos += 4;
                for (int ch = 0; ch < 4; ++ch) {
                    int x = 0;
                    while (x < w) {
                        if (pos >= raw.size()) return false;
                        uint8_t code = raw[pos++];
                        if (code > 128) {
                            int count = static_cast<int>(code) - 128;
                            if (pos >= raw.size() || x + count > w) return false;
                            uint8_t val = raw[pos++];
                            for (int k = 0; k < count; ++k) {
                                scan[static_cast<size_t>(ch) * w + x + k] = val;
                            }
                            x += count;
                        } else {
                            int count = static_cast<int>(code);
                            if (count == 0 || pos + count > raw.size() || x + count > w) return false;
                            for (int k = 0; k < count; ++k) {
                                scan[static_cast<size_t>(ch) * w + x + k] = raw[pos++];
                            }
                            x += count;
                        }
                    }
                }
            } else {
                for (int x = 0; x < w; ++x) {
                    if (pos + 4 > raw.size()) return false;
                    scan[static_cast<size_t>(0) * w + x] = raw[pos++];
                    scan[static_cast<size_t>(1) * w + x] = raw[pos++];
                    scan[static_cast<size_t>(2) * w + x] = raw[pos++];
                    scan[static_cast<size_t>(3) * w + x] = raw[pos++];
                }
            }

            for (int x = 0; x < w; ++x) {
                uint8_t r8 = scan[static_cast<size_t>(0) * w + x];
                uint8_t g8 = scan[static_cast<size_t>(1) * w + x];
                uint8_t b8 = scan[static_cast<size_t>(2) * w + x];
                uint8_t e8 = scan[static_cast<size_t>(3) * w + x];
                float rf = 0.0f, gf = 0.0f, bf = 0.0f;
                if (e8 > 0) {
                    float f = std::ldexp(1.0f, static_cast<int>(e8) - (128 + 8));
                    rf = (static_cast<float>(r8) + 0.5f) * f;
                    gf = (static_cast<float>(g8) + 0.5f) * f;
                    bf = (static_cast<float>(b8) + 0.5f) * f;
                }
                size_t dst = (static_cast<size_t>(y) * w + x) * 3u;
                out_img.rgb[dst + 0] = rf;
                out_img.rgb[dst + 1] = gf;
                out_img.rgb[dst + 2] = bf;
                sum_r += rf;
                sum_g += gf;
                sum_b += bf;
            }
        }
        double inv_n = 1.0 / (std::max)(1, w * h);
        out_img.avg_rgb[0] = static_cast<float>(sum_r * inv_n);
        out_img.avg_rgb[1] = static_cast<float>(sum_g * inv_n);
        out_img.avg_rgb[2] = static_cast<float>(sum_b * inv_n);
        return true;
    }

private:
    bool resolve_shader_recursive(
        const std::string& entry_name,
        std::unordered_set<std::string>& visited,
        std::string& out_text
    ) const {
        std::string key = entry_name;
        if (!has_entry(key) && key.rfind("Shaders/", 0) != 0) {
            key = "Shaders/" + key;
        }
        if (!has_entry(key)) return false;
        if (!visited.insert(key).second) return true; // avoid duplicate include

        std::string raw;
        if (!read_text(key, raw)) return false;

        std::istringstream iss(raw);
        std::string line;
        while (std::getline(iss, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::string trimmed = detail::trim_copy(line);
            if (trimmed.rfind("#version", 0) == 0) continue;
            if (trimmed.rfind("#include", 0) == 0) {
                std::string inc = detail::trim_copy(trimmed.substr(8));
                if (inc.size() >= 2 && ((inc.front() == '"' && inc.back() == '"') || (inc.front() == '<' && inc.back() == '>'))) {
                    inc = inc.substr(1, inc.size() - 2);
                }
                inc = detail::normalize_slash(inc);
                std::string inc_key = inc;
                if (!has_entry(inc_key)) {
                    inc_key = "Shaders/" + inc;
                }
                std::string sub;
                if (!resolve_shader_recursive(inc_key, visited, sub)) {
                    return false;
                }
                out_text += sub;
                if (!out_text.empty() && out_text.back() != '\n') out_text.push_back('\n');
            } else {
                out_text += line;
                out_text.push_back('\n');
            }
        }
        return true;
    }

    bool loaded_ = false;
    std::vector<uint8_t> archive_bytes_;
    std::vector<EntryInfo> entries_;
    std::unordered_map<std::string, size_t> index_map_;
    std::string last_error_;
};

// ============================================================================
// 2. Render Parameters & Colormap LUT
// ============================================================================

struct Mre3DRenderParams {
    int width = 640;
    int height = 420;
    const double* z_data = nullptr;
    int nx = 0;
    int ny = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    double z_amp = 1.4;
    int palette_idx = 0;
    bool pal_invert = false;
    bool wireframe = false;
    double yaw_rad = 0.62;
    double pitch_rad = 0.56;
    double zoom = 1.0;
    bool show_cut_curtain = true;
    double cut_x0 = 0.09, cut_y0 = 0.54, cut_x1 = 0.96, cut_y1 = 0.62;
    bool benchmark_style = true;
    bool draw_colorbar = true;
    double light_azim_deg = 38.0;
    double light_elev_deg = 42.0;
    bool show_light_orb = true;
    bool draw_outer_axes = true;
    const uint8_t* coloc_rgb = nullptr;
    int coloc_w = 0;
    int coloc_h = 0;
    double coloc_alpha = 0.0;
    double coloc_shift_x_px = 0.0;
    double coloc_shift_y_px = 0.0;
    double coloc_rot_deg = 0.0;
    double coloc_scale = 1.0;
    bool auto_robust_lut = false;
    const uint32_t* custom_lut256 = nullptr;
    const m11::lut::InteractiveColorbarState* colorbar_state = nullptr;
    int hovered_cb_handle = -1;
    bool show_colorbar_hist = true;
    bool for_export = false;
    double pan_x = 0.0;
    double pan_y = 0.0;
    bool ortho_proj = false;
    bool use_custom_z_range = false;
    double custom_z_min_um = 0.0;
    double custom_z_max_um = 0.0;
    int axis_tick_target = 0;
    bool cutaway_3d = false;
    double cutaway_y_norm = 0.5;
    bool display_z_in_nm = false;
    bool interactive_drag = false;
};

namespace detail {

inline int resolve_cutaway_mode(const Mre3DRenderParams& p) {
    const double az = p.benchmark_style ? (p.yaw_rad + 0.79) : p.yaw_rad;
    const double cam_dx = std::sin(az);
    const double cam_dy = -std::cos(az);
    if (std::abs(cam_dx) > std::abs(cam_dy)) {
        return (cam_dx >= 0.0) ? 1 : 3; // 1: +X front (clip wx > cut), 3: -X front (clip wx < cut)
    }
    return (cam_dy <= 0.0) ? 0 : 2;     // 0: -Y front (clip wy < cut), 2: +Y front (clip wy > cut)
}

inline void compute_cutaway_bounds(
    float hx, float hy, bool cutaway_3d, int cut_mode, float cut_pos,
    float& out_x0, float& out_x1, float& out_y0, float& out_y1
) {
    out_x0 = -hx; out_x1 = hx;
    out_y0 = -hy; out_y1 = hy;
    if (!cutaway_3d) return;
    switch (cut_mode) {
    case 0: out_y0 = cut_pos; break;
    case 1: out_x1 = cut_pos; break;
    case 2: out_y1 = cut_pos; break;
    case 3: out_x0 = cut_pos; break;
    default: break;
    }
}

inline double map_geom_norm(double raw, double disp_min, double disp_span, bool robust, bool is_flat) {
    if (is_flat || disp_span <= 1e-12) return 0.5;
    const double t = (raw - disp_min) / disp_span;
    if (!robust) return t;
    if (t <= 0.0) return 0.0;
    if (t <= 1.0) return t;
    return 1.0 + 0.05 * std::tanh(t - 1.0);
}

struct NormalizedGridView {
    Mre3DRenderParams eff{};
    std::vector<double> extruded_z;

    explicit NormalizedGridView(const Mre3DRenderParams& in) : eff(in) {
        if (in.z_data != nullptr && in.nx >= 2 && in.ny == 1) {
            constexpr int kRibbonRows = 24;
            const double dx_safe = (std::max)(in.dx_um, 1e-6);
            const double lx = static_cast<double>(in.nx - 1) * dx_safe;
            const double dy_eff = (std::max)(dx_safe, lx * 0.22 / static_cast<double>(kRibbonRows - 1));
            extruded_z.resize(static_cast<size_t>(kRibbonRows) * static_cast<size_t>(in.nx));
            for (int r = 0; r < kRibbonRows; ++r) {
                std::memcpy(
                    extruded_z.data() + static_cast<size_t>(r) * static_cast<size_t>(in.nx),
                    in.z_data,
                    static_cast<size_t>(in.nx) * sizeof(double)
                );
            }
            eff.z_data = extruded_z.data();
            eff.ny = kRibbonRows;
            eff.dy_um = dy_eff;
            if (in.benchmark_style) {
                eff.yaw_rad = in.yaw_rad - 0.5 * kPi;
            }
            eff.zoom = in.zoom * 1.28;
        } else if (in.z_data != nullptr && in.nx >= 2 && in.ny > 1) {
            const size_t raw_pts = static_cast<size_t>(in.nx) * static_cast<size_t>(in.ny);
            const bool drag_downsample = in.interactive_drag && (raw_pts > 160000u);
            const int cap_dim = drag_downsample ? 200 : 512;
            if (drag_downsample || in.nx > cap_dim || in.ny > cap_dim) {
                const int wn = (std::min)(in.nx, cap_dim);
                const int hn = (std::min)(in.ny, cap_dim);
                const double dx_safe = (std::max)(in.dx_um, 1e-6);
                const double dy_safe = (std::max)(in.dy_um, 1e-6);
                extruded_z.resize(static_cast<size_t>(wn) * static_cast<size_t>(hn));
                const double sx_step = static_cast<double>(in.nx - 1) / static_cast<double>(wn - 1);
                const double sy_step = static_cast<double>(in.ny - 1) / static_cast<double>(hn - 1);
                if (drag_downsample) {
                    // Fast strided nearest-point sampling during interactive drag; full resolution rebuilds on release
                    for (int iy = 0; iy < hn; ++iy) {
                        const int src_y = (std::min)(in.ny - 1, static_cast<int>(std::lround(static_cast<double>(iy) * sy_step)));
                        const double* src_row = in.z_data + static_cast<size_t>(src_y) * static_cast<size_t>(in.nx);
                        double* dst_row = extruded_z.data() + static_cast<size_t>(iy) * static_cast<size_t>(wn);
                        for (int ix = 0; ix < wn; ++ix) {
                            const int src_x = (std::min)(in.nx - 1, static_cast<int>(std::lround(static_cast<double>(ix) * sx_step)));
                            dst_row[ix] = src_row[src_x];
                        }
                    }
                } else {
                    for (int iy = 0; iy < hn; ++iy) {
                        const double fy = static_cast<double>(iy) * sy_step;
                        const int y0 = (std::min)(in.ny - 1, static_cast<int>(std::floor(fy)));
                        const int y1 = (std::min)(in.ny - 1, y0 + 1);
                        const double ty = fy - y0;
                        for (int ix = 0; ix < wn; ++ix) {
                            const double fx = static_cast<double>(ix) * sx_step;
                            const int x0 = (std::min)(in.nx - 1, static_cast<int>(std::floor(fx)));
                            const int x1 = (std::min)(in.nx - 1, x0 + 1);
                            const double tx = fx - x0;
                            const double w[4] = {(1.0 - tx) * (1.0 - ty), tx * (1.0 - ty), (1.0 - tx) * ty, tx * ty};
                            const double v[4] = {
                                in.z_data[static_cast<size_t>(y0) * in.nx + x0],
                                in.z_data[static_cast<size_t>(y0) * in.nx + x1],
                                in.z_data[static_cast<size_t>(y1) * in.nx + x0],
                                in.z_data[static_cast<size_t>(y1) * in.nx + x1]
                            };
                            double acc = 0.0, wsum = 0.0;
                            for (int k = 0; k < 4; ++k) {
                                if (std::isfinite(v[k])) { acc += w[k] * v[k]; wsum += w[k]; }
                            }
                            extruded_z[static_cast<size_t>(iy) * wn + ix] =
                                (wsum > 1e-9) ? (acc / wsum) : std::numeric_limits<double>::quiet_NaN();
                        }
                    }
                }
                eff.z_data = extruded_z.data();
                eff.nx = wn;
                eff.ny = hn;
                eff.dx_um = static_cast<double>(in.nx - 1) * dx_safe / static_cast<double>(wn - 1);
                eff.dy_um = static_cast<double>(in.ny - 1) * dy_safe / static_cast<double>(hn - 1);
            }
        }
    }
};

inline void eval_lut_rgb(double t, int pal, bool invert, uint8_t& r, uint8_t& g, uint8_t& b) {
    t = (std::clamp)(t, 0.0, 1.0);
    if (invert) t = 1.0 - t;
    m11::lut::eval_palette_lut_01(pal, t, r, g, b);
}

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

inline Vec3 v3_sub(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 v3_add(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 v3_mul(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float v3_dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 v3_cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline Vec3 v3_norm(Vec3 a) {
    float len = std::sqrt(v3_dot(a, a));
    if (len < 1e-8f) return {0.0f, 0.0f, 1.0f};
    return {a.x / len, a.y / len, a.z / len};
}

struct Mat4 {
    float m[16]{}; // column-major
    static Mat4 identity() {
        Mat4 r{};
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }
    static Mat4 mul(const Mat4& a, const Mat4& b) {
        Mat4 r{};
        for (int c = 0; c < 4; ++c) {
            for (int row = 0; row < 4; ++row) {
                float s = 0.0f;
                for (int k = 0; k < 4; ++k) s += a.m[k * 4 + row] * b.m[c * 4 + k];
                r.m[c * 4 + row] = s;
            }
        }
        return r;
    }
    static Mat4 perspective(float fov_y_rad, float aspect, float zn, float zf) {
        float f = 1.0f / std::tan(fov_y_rad * 0.5f);
        Mat4 r{};
        r.m[0] = f / (std::max)(aspect, 1e-4f);
        r.m[5] = f;
        r.m[10] = (zf + zn) / (zn - zf);
        r.m[11] = -1.0f;
        r.m[14] = (2.0f * zf * zn) / (zn - zf);
        return r;
    }
    static Mat4 ortho(float l, float r_b, float b, float t, float zn, float zf) {
        Mat4 r = identity();
        const float dx = (std::max)(1e-5f, r_b - l);
        const float dy = (std::max)(1e-5f, t - b);
        const float dz = (std::max)(1e-5f, zf - zn);
        r.m[0]  = 2.0f / dx;
        r.m[5]  = 2.0f / dy;
        r.m[10] = -2.0f / dz;
        r.m[12] = -(r_b + l) / dx;
        r.m[13] = -(t + b) / dy;
        r.m[14] = -(zf + zn) / dz;
        return r;
    }
    static Mat4 look_at(Vec3 eye, Vec3 center, Vec3 up) {
        Vec3 f = v3_norm(v3_sub(center, eye));
        Vec3 s = v3_norm(v3_cross(f, up));
        Vec3 u = v3_cross(s, f);
        Mat4 r = identity();
        r.m[0] = s.x;  r.m[4] = s.y;  r.m[8]  = s.z;
        r.m[1] = u.x;  r.m[5] = u.y;  r.m[9]  = u.z;
        r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
        r.m[12] = -v3_dot(s, eye);
        r.m[13] = -v3_dot(u, eye);
        r.m[14] =  v3_dot(f, eye);
        return r;
    }
    static Mat4 translate(Vec3 t) {
        Mat4 r = identity();
        r.m[12] = t.x;
        r.m[13] = t.y;
        r.m[14] = t.z;
        return r;
    }
    bool project(Vec3 p, float vp_x, float vp_y, float vp_w, float vp_h, float& sx, float& sy) const {
        float cx = m[0] * p.x + m[4] * p.y + m[8]  * p.z + m[12];
        float cy = m[1] * p.x + m[5] * p.y + m[9]  * p.z + m[13];
        float cw = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
        if (std::abs(cw) < 1e-6f) return false;
        float ndc_x = cx / cw;
        float ndc_y = cy / cw;
        sx = vp_x + (ndc_x * 0.5f + 0.5f) * vp_w;
        sy = vp_y + (0.5f - ndc_y * 0.5f) * vp_h;
        return true;
    }
};

// ============================================================================
// 3. Minimal OpenGL 3.3+ Function Loader (Only opengl32.lib Required)
// ============================================================================

#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER                   0x8892
#define GL_ELEMENT_ARRAY_BUFFER           0x8893
#define GL_UNIFORM_BUFFER                 0x8A11
#define GL_STATIC_DRAW                    0x88E4
#define GL_DYNAMIC_DRAW                   0x88E8
#define GL_FRAGMENT_SHADER                0x8B30
#define GL_VERTEX_SHADER                  0x8B31
#define GL_COMPILE_STATUS                 0x8B81
#define GL_LINK_STATUS                    0x8B82
#define GL_INFO_LOG_LENGTH                0x8B84
#define GL_FRAMEBUFFER                    0x8D40
#define GL_READ_FRAMEBUFFER               0x8CA8
#define GL_DRAW_FRAMEBUFFER               0x8CA9
#define GL_RENDERBUFFER                   0x8D41
#define GL_COLOR_ATTACHMENT0              0x8CE0
#define GL_COLOR_ATTACHMENT1              0x8CE1
#define GL_DEPTH_STENCIL_ATTACHMENT       0x821A
#define GL_DEPTH24_STENCIL8               0x88F0
#define GL_RGBA32UI                       0x8D70
#define GL_RGBA8                          0x8058
#define GL_FRAMEBUFFER_COMPLETE           0x8CD5
#define GL_MAX_SAMPLES                    0x8D57
#define GL_MULTISAMPLE                    0x809D
#define GL_TEXTURE0                       0x84C0
#define GL_CLAMP_TO_EDGE                  0x812F
#define GL_UNIFORM_BLOCK_DATA_SIZE        0x8A40
#define GL_UNIFORM_OFFSET                 0x8A3B
#define GL_INVALID_INDEX                  0xFFFFFFFFu
#endif

#ifndef WGL_CONTEXT_MAJOR_VERSION_ARB
#define WGL_CONTEXT_MAJOR_VERSION_ARB     0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB     0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB      0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB  0x00000001
#define WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB 0x00000002
#endif

using GLsizeiptr_t = ptrdiff_t;
using GLintptr_t = ptrdiff_t;
using GLchar_t = char;

struct GlProcs {
    HGLRC (WINAPI *wglCreateContextAttribsARB)(HDC, HGLRC, const int*) = nullptr;

    GLuint (APIENTRY *glCreateShader)(GLenum) = nullptr;
    void   (APIENTRY *glShaderSource)(GLuint, GLsizei, const GLchar_t* const*, const GLint*) = nullptr;
    void   (APIENTRY *glCompileShader)(GLuint) = nullptr;
    void   (APIENTRY *glGetShaderiv)(GLuint, GLenum, GLint*) = nullptr;
    void   (APIENTRY *glGetShaderInfoLog)(GLuint, GLsizei, GLsizei*, GLchar_t*) = nullptr;
    GLuint (APIENTRY *glCreateProgram)() = nullptr;
    void   (APIENTRY *glAttachShader)(GLuint, GLuint) = nullptr;
    void   (APIENTRY *glBindFragDataLocation)(GLuint, GLuint, const GLchar_t*) = nullptr;
    void   (APIENTRY *glLinkProgram)(GLuint) = nullptr;
    void   (APIENTRY *glGetProgramiv)(GLuint, GLenum, GLint*) = nullptr;
    void   (APIENTRY *glGetProgramInfoLog)(GLuint, GLsizei, GLsizei*, GLchar_t*) = nullptr;
    void   (APIENTRY *glDeleteShader)(GLuint) = nullptr;
    void   (APIENTRY *glDeleteProgram)(GLuint) = nullptr;
    void   (APIENTRY *glUseProgram)(GLuint) = nullptr;

    GLint  (APIENTRY *glGetUniformLocation)(GLuint, const GLchar_t*) = nullptr;
    void   (APIENTRY *glUniform1i)(GLint, GLint) = nullptr;
    void   (APIENTRY *glUniform1f)(GLint, GLfloat) = nullptr;
    void   (APIENTRY *glUniform2fv)(GLint, GLsizei, const GLfloat*) = nullptr;
    void   (APIENTRY *glUniform3fv)(GLint, GLsizei, const GLfloat*) = nullptr;
    void   (APIENTRY *glUniform4fv)(GLint, GLsizei, const GLfloat*) = nullptr;
    void   (APIENTRY *glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*) = nullptr;

    GLuint (APIENTRY *glGetUniformBlockIndex)(GLuint, const GLchar_t*) = nullptr;
    void   (APIENTRY *glUniformBlockBinding)(GLuint, GLuint, GLuint) = nullptr;
    void   (APIENTRY *glGetActiveUniformBlockiv)(GLuint, GLuint, GLenum, GLint*) = nullptr;
    void   (APIENTRY *glGetUniformIndices)(GLuint, GLsizei, const GLchar_t* const*, GLuint*) = nullptr;
    void   (APIENTRY *glGetActiveUniformsiv)(GLuint, GLsizei, const GLuint*, GLenum, GLint*) = nullptr;
    void   (APIENTRY *glBindBufferBase)(GLenum, GLuint, GLuint) = nullptr;

    void   (APIENTRY *glGenVertexArrays)(GLsizei, GLuint*) = nullptr;
    void   (APIENTRY *glBindVertexArray)(GLuint) = nullptr;
    void   (APIENTRY *glDeleteVertexArrays)(GLsizei, const GLuint*) = nullptr;
    void   (APIENTRY *glGenBuffers)(GLsizei, GLuint*) = nullptr;
    void   (APIENTRY *glBindBuffer)(GLenum, GLuint) = nullptr;
    void   (APIENTRY *glBufferData)(GLenum, GLsizeiptr_t, const void*, GLenum) = nullptr;
    void   (APIENTRY *glBufferSubData)(GLenum, GLintptr_t, GLsizeiptr_t, const void*) = nullptr;
    void   (APIENTRY *glDeleteBuffers)(GLsizei, const GLuint*) = nullptr;
    void   (APIENTRY *glEnableVertexAttribArray)(GLuint) = nullptr;
    void   (APIENTRY *glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) = nullptr;

    void   (APIENTRY *glGenFramebuffers)(GLsizei, GLuint*) = nullptr;
    void   (APIENTRY *glBindFramebuffer)(GLenum, GLuint) = nullptr;
    void   (APIENTRY *glDeleteFramebuffers)(GLsizei, const GLuint*) = nullptr;
    void   (APIENTRY *glFramebufferRenderbuffer)(GLenum, GLenum, GLenum, GLuint) = nullptr;
    GLenum (APIENTRY *glCheckFramebufferStatus)(GLenum) = nullptr;
    void   (APIENTRY *glGenRenderbuffers)(GLsizei, GLuint*) = nullptr;
    void   (APIENTRY *glBindRenderbuffer)(GLenum, GLuint) = nullptr;
    void   (APIENTRY *glDeleteRenderbuffers)(GLsizei, const GLuint*) = nullptr;
    void   (APIENTRY *glRenderbufferStorage)(GLenum, GLenum, GLsizei, GLsizei) = nullptr;
    void   (APIENTRY *glRenderbufferStorageMultisample)(GLenum, GLsizei, GLenum, GLsizei, GLsizei) = nullptr;
    void   (APIENTRY *glBlitFramebuffer)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum) = nullptr;
    void   (APIENTRY *glDrawBuffers)(GLsizei, const GLenum*) = nullptr;
    void   (APIENTRY *glActiveTexture)(GLenum) = nullptr;

    static void* get_proc(const char* name) {
        void* p = reinterpret_cast<void*>(wglGetProcAddress(name));
        if (p == nullptr || p == reinterpret_cast<void*>(1) || p == reinterpret_cast<void*>(2) ||
            p == reinterpret_cast<void*>(3) || p == reinterpret_cast<void*>(-1)) {
            HMODULE mod = GetModuleHandleW(L"opengl32.dll");
            if (mod) p = reinterpret_cast<void*>(GetProcAddress(mod, name));
            else p = nullptr;
        }
        return p;
    }

    template <typename Fn>
    static bool bind(Fn& dst, const char* name) {
        dst = reinterpret_cast<Fn>(get_proc(name));
        return dst != nullptr;
    }

    bool load_all() {
        bind(wglCreateContextAttribsARB, "wglCreateContextAttribsARB");
        bool ok = true;
        ok &= bind(glCreateShader, "glCreateShader");
        ok &= bind(glShaderSource, "glShaderSource");
        ok &= bind(glCompileShader, "glCompileShader");
        ok &= bind(glGetShaderiv, "glGetShaderiv");
        ok &= bind(glGetShaderInfoLog, "glGetShaderInfoLog");
        ok &= bind(glCreateProgram, "glCreateProgram");
        ok &= bind(glAttachShader, "glAttachShader");
        ok &= bind(glBindFragDataLocation, "glBindFragDataLocation");
        ok &= bind(glLinkProgram, "glLinkProgram");
        ok &= bind(glGetProgramiv, "glGetProgramiv");
        ok &= bind(glGetProgramInfoLog, "glGetProgramInfoLog");
        ok &= bind(glDeleteShader, "glDeleteShader");
        ok &= bind(glDeleteProgram, "glDeleteProgram");
        ok &= bind(glUseProgram, "glUseProgram");
        ok &= bind(glGetUniformLocation, "glGetUniformLocation");
        ok &= bind(glUniform1i, "glUniform1i");
        ok &= bind(glUniform1f, "glUniform1f");
        ok &= bind(glUniform2fv, "glUniform2fv");
        ok &= bind(glUniform3fv, "glUniform3fv");
        ok &= bind(glUniform4fv, "glUniform4fv");
        ok &= bind(glUniformMatrix4fv, "glUniformMatrix4fv");
        ok &= bind(glGetUniformBlockIndex, "glGetUniformBlockIndex");
        ok &= bind(glUniformBlockBinding, "glUniformBlockBinding");
        ok &= bind(glGetActiveUniformBlockiv, "glGetActiveUniformBlockiv");
        ok &= bind(glGetUniformIndices, "glGetUniformIndices");
        ok &= bind(glGetActiveUniformsiv, "glGetActiveUniformsiv");
        ok &= bind(glBindBufferBase, "glBindBufferBase");
        ok &= bind(glGenVertexArrays, "glGenVertexArrays");
        ok &= bind(glBindVertexArray, "glBindVertexArray");
        ok &= bind(glDeleteVertexArrays, "glDeleteVertexArrays");
        ok &= bind(glGenBuffers, "glGenBuffers");
        ok &= bind(glBindBuffer, "glBindBuffer");
        ok &= bind(glBufferData, "glBufferData");
        ok &= bind(glBufferSubData, "glBufferSubData");
        ok &= bind(glDeleteBuffers, "glDeleteBuffers");
        ok &= bind(glEnableVertexAttribArray, "glEnableVertexAttribArray");
        ok &= bind(glVertexAttribPointer, "glVertexAttribPointer");
        ok &= bind(glGenFramebuffers, "glGenFramebuffers");
        ok &= bind(glBindFramebuffer, "glBindFramebuffer");
        ok &= bind(glDeleteFramebuffers, "glDeleteFramebuffers");
        ok &= bind(glFramebufferRenderbuffer, "glFramebufferRenderbuffer");
        ok &= bind(glCheckFramebufferStatus, "glCheckFramebufferStatus");
        ok &= bind(glGenRenderbuffers, "glGenRenderbuffers");
        ok &= bind(glBindRenderbuffer, "glBindRenderbuffer");
        ok &= bind(glDeleteRenderbuffers, "glDeleteRenderbuffers");
        ok &= bind(glRenderbufferStorage, "glRenderbufferStorage");
        bind(glRenderbufferStorageMultisample, "glRenderbufferStorageMultisample");
        bind(glBlitFramebuffer, "glBlitFramebuffer");
        ok &= bind(glDrawBuffers, "glDrawBuffers");
        ok &= bind(glActiveTexture, "glActiveTexture");
        return ok;
    }
};

struct MeshVertex {
    float px, py, pz;
    float nx, ny, nz;
    float r, g, b;
    float u, v;
};

struct LightUboLayout {
    GLint block_size = 800;
    struct Offsets {
        GLint type = 0;
        GLint position = 16;
        GLint color = 32;
        GLint direction = 48;
        GLint constant = 60;
        GLint linear = 64;
        GLint quadratic = 68;
        GLint intensity = 72;
    } item[10];
};

} // namespace detail

// ============================================================================
// 4. Offscreen Hardware OpenGL 3.3 Renderer Singleton
// ============================================================================

class MreGlRenderer {
public:
    static MreGlRenderer& instance() {
        static MreGlRenderer s_inst;
        return s_inst;
    }

    struct Diagnostics {
        bool archive_ok = false;
        size_t asset_count = 0;
        bool context_ok = false;
        bool shader_compile_ok = false;
        int msaa_samples = 0;
        std::string gl_vendor;
        std::string gl_renderer;
        std::string gl_version;
        std::string last_error;
        std::string hdr_info;
    };

    bool ensure_initialized() {
        std::lock_guard<std::mutex> lk(mu_);
        return init_locked();
    }

    Diagnostics diagnostics() {
        std::lock_guard<std::mutex> lk(mu_);
        init_locked();
        return diag_;
    }

    bool render_rgba(
        const Mre3DRenderParams& params,
        int vp_w,
        int vp_h,
        std::vector<uint8_t>& out_rgba_top_down,
        detail::Mat4& out_mvp,
        detail::Vec3& out_half_extents,
        float& out_z_top_box,
        float& out_z_base_bottom,
        double& out_z_min,
        double& out_z_span
    ) {
        std::lock_guard<std::mutex> lk(mu_);
        if (!init_locked() || !diag_.shader_compile_ok) return false;
        if (!params.z_data || params.nx <= 1 || params.ny <= 0 || vp_w < 8 || vp_h < 8) return false;

        detail::NormalizedGridView norm(params);

        HDC prev_dc = wglGetCurrentDC();
        HGLRC prev_rc = wglGetCurrentContext();
        if (!wglMakeCurrent(hdc_, hglrc_)) {
            diag_.last_error = "wglMakeCurrent failed";
            return false;
        }

        bool ok = render_rgba_locked(
            norm.eff, vp_w, vp_h, out_rgba_top_down, out_mvp,
            out_half_extents, out_z_top_box, out_z_base_bottom, out_z_min, out_z_span
        );

        if (prev_dc && prev_rc) wglMakeCurrent(prev_dc, prev_rc);
        else wglMakeCurrent(nullptr, nullptr);
        return ok;
    }

    void shutdown() {
        std::lock_guard<std::mutex> lk(mu_);
        if (hdc_ && hglrc_) {
            wglMakeCurrent(hdc_, hglrc_);
            release_gl_resources_locked();
            wglMakeCurrent(nullptr, nullptr);
        }
        if (hglrc_) {
            wglDeleteContext(hglrc_);
            hglrc_ = nullptr;
        }
        if (hwnd_ && hdc_) {
            ReleaseDC(hwnd_, hdc_);
            hdc_ = nullptr;
        }
        if (hwnd_) {
            DestroyWindow(hwnd_);
            hwnd_ = nullptr;
        }
        init_attempted_ = false;
        diag_.context_ok = false;
        diag_.shader_compile_ok = false;
    }

private:
    MreGlRenderer() = default;
    ~MreGlRenderer() { shutdown(); }
    MreGlRenderer(const MreGlRenderer&) = delete;
    MreGlRenderer& operator=(const MreGlRenderer&) = delete;

    static LRESULT CALLBACK dummy_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    bool init_locked() {
        if (diag_.context_ok && diag_.shader_compile_ok) return true;
        if (init_attempted_) return diag_.context_ok && diag_.shader_compile_ok;
        init_attempted_ = true;

        // 1. Load MRE.media archive from <exe_dir>\assets\MRE.media (with embedded shader fallback)
        diag_.archive_ok = archive_.load();
        diag_.asset_count = archive_.asset_count();
        if (diag_.archive_ok) {
            mat_phong_ = archive_.load_phong_material();
        } else {
            mat_phong_.ambient[0] = mat_phong_.ambient[1] = mat_phong_.ambient[2] = 0.25f; mat_phong_.ambient[3] = 1.0f;
            mat_phong_.diffuse[0] = mat_phong_.diffuse[1] = mat_phong_.diffuse[2] = 0.60f; mat_phong_.diffuse[3] = 1.0f;
            mat_phong_.specular[0] = mat_phong_.specular[1] = mat_phong_.specular[2] = 0.50f;
            mat_phong_.shininess = 80.0f;
        }
        if (archive_.decode_hdr("Cubemap/px.hdr", hdr_env_)) {
            char buf[96]{};
            std::snprintf(buf, sizeof(buf), "px.hdr(%dx%d avg=%.2f,%.2f,%.2f)",
                hdr_env_.width, hdr_env_.height,
                hdr_env_.avg_rgb[0], hdr_env_.avg_rgb[1], hdr_env_.avg_rgb[2]);
            diag_.hdr_info = buf;
        }

        // 2. Create hidden CS_OWNDC dummy HWND
        HINSTANCE hInst = GetModuleHandleW(nullptr);
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_OWNDC;
        wc.lpfnWndProc = dummy_wnd_proc;
        wc.hInstance = hInst;
        wc.lpszClassName = L"M11_MRE_GL_OFFSCREEN_WND";
        RegisterClassExW(&wc);

        hwnd_ = CreateWindowExW(
            0, wc.lpszClassName, L"M11_MRE_GL", WS_POPUP,
            0, 0, 16, 16, nullptr, nullptr, hInst, nullptr
        );
        if (!hwnd_) {
            diag_.last_error = "CreateWindowExW failed for hidden GL window";
            return false;
        }
        hdc_ = GetDC(hwnd_);
        if (!hdc_) {
            diag_.last_error = "GetDC failed";
            return false;
        }

        PIXELFORMATDESCRIPTOR pfd{};
        pfd.nSize = sizeof(pfd);
        pfd.nVersion = 1;
        pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfd.iPixelType = PFD_TYPE_RGBA;
        pfd.cColorBits = 32;
        pfd.cDepthBits = 24;
        pfd.cStencilBits = 8;
        pfd.iLayerType = PFD_MAIN_PLANE;

        int pf = ChoosePixelFormat(hdc_, &pfd);
        if (pf == 0 || !SetPixelFormat(hdc_, pf, &pfd)) {
            diag_.last_error = "ChoosePixelFormat/SetPixelFormat failed";
            return false;
        }

        HGLRC boot_rc = wglCreateContext(hdc_);
        if (!boot_rc) {
            diag_.last_error = "Bootstrap wglCreateContext failed";
            return false;
        }
        wglMakeCurrent(hdc_, boot_rc);

        auto create_attribs = reinterpret_cast<HGLRC (WINAPI*)(HDC, HGLRC, const int*)>(
            wglGetProcAddress("wglCreateContextAttribsARB")
        );
        if (create_attribs) {
            const int attribs_core[] = {
                WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
                WGL_CONTEXT_MINOR_VERSION_ARB, 3,
                WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
                0
            };
            hglrc_ = create_attribs(hdc_, nullptr, attribs_core);
            if (!hglrc_) {
                const int attribs_compat[] = {
                    WGL_CONTEXT_MAJOR_VERSION_ARB, 3,
                    WGL_CONTEXT_MINOR_VERSION_ARB, 3,
                    WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
                    0
                };
                hglrc_ = create_attribs(hdc_, nullptr, attribs_compat);
            }
        }
        if (hglrc_) {
            wglMakeCurrent(nullptr, nullptr);
            wglDeleteContext(boot_rc);
            wglMakeCurrent(hdc_, hglrc_);
        } else {
            hglrc_ = boot_rc;
        }

        if (!gl_.load_all()) {
            diag_.last_error = "Failed to bind required OpenGL 3.3 procedures";
            wglMakeCurrent(nullptr, nullptr);
            return false;
        }

        auto safe_gl_str = [](GLenum e) -> std::string {
            const GLubyte* s = glGetString(e);
            return s ? reinterpret_cast<const char*>(s) : "";
        };
        diag_.gl_vendor = safe_gl_str(GL_VENDOR);
        diag_.gl_renderer = safe_gl_str(GL_RENDERER);
        diag_.gl_version = safe_gl_str(GL_VERSION);
        diag_.context_ok = true;

        // 3. Compile MRE.media shaders verbatim (#version 330 core prepended)
        if (!compile_mre_shaders_locked()) {
            wglMakeCurrent(nullptr, nullptr);
            return false;
        }

        // 4. Create static GPU resources (Lights UBO, dummy shadow tex, sphere/box VAOs)
        init_gpu_objects_locked();

        wglMakeCurrent(nullptr, nullptr);
        return diag_.shader_compile_ok;
    }

    bool compile_shader_stage(GLenum stage, const std::string& src, GLuint& out_shader, std::string& out_err) {
        out_shader = gl_.glCreateShader(stage);
        const char* ptr = src.c_str();
        GLint len = static_cast<GLint>(src.size());
        gl_.glShaderSource(out_shader, 1, &ptr, &len);
        gl_.glCompileShader(out_shader);
        GLint ok = 0;
        gl_.glGetShaderiv(out_shader, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            GLint log_len = 0;
            gl_.glGetShaderiv(out_shader, GL_INFO_LOG_LENGTH, &log_len);
            std::string log(static_cast<size_t>((std::max)(1, log_len)), '\0');
            gl_.glGetShaderInfoLog(out_shader, log_len, nullptr, &log[0]);
            out_err = log;
            gl_.glDeleteShader(out_shader);
            out_shader = 0;
            return false;
        }
        return true;
    }

    static bool get_embedded_shader_fallback(const std::string& entry, std::string& out_src) {
        if (entry == "Shaders/Phong.vert") {
            out_src = R"GLSL(#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 4) in vec3 aColor;
uniform mat4 model_matrix;
uniform mat4 lightSpaceMatrix;
struct Camera {
    mat4 view_matrix;
    mat4 projection_matrix;
    mat4 viewport_matrix;
    vec2 viewport_dimensions;
    vec3 camera_position;
};
uniform Camera camera;
out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vColor;
void main() {
    vec4 wp = model_matrix * vec4(aPos, 1.0);
    vWorldPos = wp.xyz;
    vNormal = normalize(mat3(transpose(inverse(model_matrix))) * aNormal);
    vColor = aColor;
    gl_Position = camera.projection_matrix * camera.view_matrix * wp;
}
)GLSL";
            return true;
        }
        if (entry == "Shaders/Phong.frag") {
            out_src = R"GLSL(#version 330 core
in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vColor;
struct Camera {
    mat4 view_matrix;
    mat4 projection_matrix;
    mat4 viewport_matrix;
    vec2 viewport_dimensions;
    vec3 camera_position;
};
uniform Camera camera;
struct Material {
    vec4 ambient;
    vec4 diffuse;
    vec3 specular;
    float shininess;
    int receiveShadows;
    int useVertexColors;
    int useLighting;
};
uniform Material material;
struct Light {
    int type;
    vec3 position;
    vec3 color;
    vec3 direction;
    float constant;
    float linear;
    float quadratic;
    float intensity;
};
layout(std140) uniform Lights {
    Light lights[10];
};
layout(location = 0) out vec4 Color;
void main() {
    vec3 baseCol = (material.useVertexColors != 0) ? vColor : material.diffuse.rgb;
    if (material.useLighting == 0) {
        Color = vec4(baseCol, 1.0);
        return;
    }
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(camera.camera_position - vWorldPos);
    vec3 total = material.ambient.rgb * baseCol;
    for (int i = 0; i < 10; ++i) {
        if (lights[i].type == 0) break;
        if (lights[i].intensity <= 0.0001) continue;
        vec3 L = (lights[i].type == 2)
            ? normalize(-lights[i].direction)
            : normalize(lights[i].position - vWorldPos);
        float diff = max(dot(N, L), 0.0);
        vec3 R = reflect(-L, N);
        float spec = pow(max(dot(V, R), 0.0), max(material.shininess, 1.0));
        vec3 lc = lights[i].color * lights[i].intensity;
        total += lc * (diff * material.diffuse.rgb * baseCol + spec * material.specular);
    }
    Color = vec4(clamp(total, 0.0, 1.0), 1.0);
}
)GLSL";
            return true;
        }
        if (entry == "Shaders/SolidColor.vert") {
            out_src = R"GLSL(#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 4) in vec3 aColor;
uniform mat4 model_matrix;
struct Camera {
    mat4 view_matrix;
    mat4 projection_matrix;
    mat4 viewport_matrix;
    vec2 viewport_dimensions;
    vec3 camera_position;
};
uniform Camera camera;
out vec3 vColor;
void main() {
    vColor = aColor;
    gl_Position = camera.projection_matrix * camera.view_matrix * model_matrix * vec4(aPos, 1.0);
}
)GLSL";
            return true;
        }
        if (entry == "Shaders/SolidColor.frag") {
            out_src = R"GLSL(#version 330 core
in vec3 vColor;
struct Material {
    vec4 color;
    int useVertexColors;
};
uniform Material material;
layout(location = 0) out vec4 color;
void main() {
    color = (material.useVertexColors != 0) ? vec4(vColor, material.color.a) : material.color;
}
)GLSL";
            return true;
        }
        return false;
    }

    bool link_mre_program(
        const std::string& vs_entry,
        const std::string& fs_entry,
        const char* frag_out0_name,
        GLuint& out_prog,
        std::string& out_err
    ) {
        std::string vs_src, fs_src;
        const bool from_archive = diag_.archive_ok &&
            archive_.resolve_shader(vs_entry, vs_src, true) &&
            archive_.resolve_shader(fs_entry, fs_src, true);
        if (!from_archive) {
            if (!get_embedded_shader_fallback(vs_entry, vs_src) ||
                !get_embedded_shader_fallback(fs_entry, fs_src)) {
                out_err = "Failed to resolve MRE.media or fallback shader: " + vs_entry + " / " + fs_entry;
                return false;
            }
        }
        GLuint vs = 0, fs = 0;
        if (!compile_shader_stage(GL_VERTEX_SHADER, vs_src, vs, out_err)) {
            out_err = vs_entry + " compile error: " + out_err;
            return false;
        }
        if (!compile_shader_stage(GL_FRAGMENT_SHADER, fs_src, fs, out_err)) {
            gl_.glDeleteShader(vs);
            out_err = fs_entry + " compile error: " + out_err;
            return false;
        }
        out_prog = gl_.glCreateProgram();
        gl_.glAttachShader(out_prog, vs);
        gl_.glAttachShader(out_prog, fs);
        gl_.glBindFragDataLocation(out_prog, 0, frag_out0_name);
        gl_.glLinkProgram(out_prog);
        gl_.glDeleteShader(vs);
        gl_.glDeleteShader(fs);

        GLint ok = 0;
        gl_.glGetProgramiv(out_prog, GL_LINK_STATUS, &ok);
        if (!ok) {
            GLint log_len = 0;
            gl_.glGetProgramiv(out_prog, GL_INFO_LOG_LENGTH, &log_len);
            std::string log(static_cast<size_t>((std::max)(1, log_len)), '\0');
            gl_.glGetProgramInfoLog(out_prog, log_len, nullptr, &log[0]);
            out_err = vs_entry + "+" + fs_entry + " link error: " + log;
            gl_.glDeleteProgram(out_prog);
            out_prog = 0;
            return false;
        }
        return true;
    }

    bool compile_mre_shaders_locked() {
        std::string err;
        if (!link_mre_program("Shaders/Phong.vert", "Shaders/Phong.frag", "Color", prog_phong_, err)) {
            diag_.last_error = err;
            diag_.shader_compile_ok = false;
            return false;
        }
        if (!link_mre_program("Shaders/SolidColor.vert", "Shaders/SolidColor.frag", "color", prog_solid_, err)) {
            diag_.last_error = err;
            diag_.shader_compile_ok = false;
            return false;
        }

        // Introspect Lights std140 UBO layout directly from compiled Phong.uber
        lights_block_idx_ = gl_.glGetUniformBlockIndex(prog_phong_, "Lights");
        if (lights_block_idx_ != GL_INVALID_INDEX) {
            gl_.glUniformBlockBinding(prog_phong_, lights_block_idx_, 0);
            GLint bsz = 0;
            gl_.glGetActiveUniformBlockiv(prog_phong_, lights_block_idx_, GL_UNIFORM_BLOCK_DATA_SIZE, &bsz);
            if (bsz > 0) lights_layout_.block_size = bsz;
            for (int i = 0; i < 10; ++i) {
                std::string pfx = "lights[" + std::to_string(i) + "].";
                std::string n0 = pfx + "type";
                std::string n1 = pfx + "position";
                std::string n2 = pfx + "color";
                std::string n3 = pfx + "direction";
                std::string n4 = pfx + "constant";
                std::string n5 = pfx + "linear";
                std::string n6 = pfx + "quadratic";
                std::string n7 = pfx + "intensity";
                const char* names[8] = {n0.c_str(), n1.c_str(), n2.c_str(), n3.c_str(), n4.c_str(), n5.c_str(), n6.c_str(), n7.c_str()};
                GLuint indices[8]{};
                GLint offs[8]{};
                gl_.glGetUniformIndices(prog_phong_, 8, names, indices);
                for (int k = 0; k < 8; ++k) {
                    offs[k] = -1;
                    if (indices[k] != GL_INVALID_INDEX) {
                        gl_.glGetActiveUniformsiv(prog_phong_, 1, &indices[k], GL_UNIFORM_OFFSET, &offs[k]);
                    }
                }
                if (offs[0] >= 0) lights_layout_.item[i].type = offs[0];
                if (offs[1] >= 0) lights_layout_.item[i].position = offs[1];
                if (offs[2] >= 0) lights_layout_.item[i].color = offs[2];
                if (offs[3] >= 0) lights_layout_.item[i].direction = offs[3];
                if (offs[4] >= 0) lights_layout_.item[i].constant = offs[4];
                if (offs[5] >= 0) lights_layout_.item[i].linear = offs[5];
                if (offs[6] >= 0) lights_layout_.item[i].quadratic = offs[6];
                if (offs[7] >= 0) lights_layout_.item[i].intensity = offs[7];
            }
        }

        cache_phong_uniforms();
        cache_solid_uniforms();
        diag_.shader_compile_ok = true;
        return true;
    }

    void cache_phong_uniforms() {
        auto u = [&](const char* n) { return gl_.glGetUniformLocation(prog_phong_, n); };
        u_phong_.model = u("model_matrix");
        u_phong_.light_space = u("lightSpaceMatrix");
        u_phong_.view = u("camera.view_matrix");
        u_phong_.proj = u("camera.projection_matrix");
        u_phong_.viewport = u("camera.viewport_matrix");
        u_phong_.vp_dims = u("camera.viewport_dimensions");
        u_phong_.cam_pos = u("camera.camera_position");
        u_phong_.ambient = u("material.ambient");
        u_phong_.diffuse = u("material.diffuse");
        u_phong_.specular = u("material.specular");
        u_phong_.shininess = u("material.shininess");
        u_phong_.receive_shadows = u("material.receiveShadows");
        u_phong_.use_vtx_colors = u("material.useVertexColors");
        u_phong_.use_lighting = u("material.useLighting");
        u_phong_.use_front_cull = u("useFrontCulling");
        u_phong_.shadow_map = u("shadowMap");
        u_phong_.entity_idx = u("entityIndex");
        u_phong_.entity_ver = u("entityVersion");
        u_phong_.entity_pri = u("entityPriority");
    }

    void cache_solid_uniforms() {
        auto u = [&](const char* n) { return gl_.glGetUniformLocation(prog_solid_, n); };
        u_solid_.model = u("model_matrix");
        u_solid_.view = u("camera.view_matrix");
        u_solid_.proj = u("camera.projection_matrix");
        u_solid_.viewport = u("camera.viewport_matrix");
        u_solid_.vp_dims = u("camera.viewport_dimensions");
        u_solid_.cam_pos = u("camera.camera_position");
        u_solid_.color = u("material.color");
        u_solid_.use_vtx_colors = u("material.useVertexColors");
        u_solid_.entity_idx = u("entityIndex");
        u_solid_.entity_ver = u("entityVersion");
        u_solid_.entity_pri = u("entityPriority");
    }

    void init_gpu_objects_locked() {
        gl_.glGenBuffers(1, &ubo_lights_);
        gl_.glBindBuffer(GL_UNIFORM_BUFFER, ubo_lights_);
        gl_.glBufferData(GL_UNIFORM_BUFFER, lights_layout_.block_size, nullptr, GL_DYNAMIC_DRAW);
        gl_.glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo_lights_);

        // 1x1 white dummy shadow map texture
        glGenTextures(1, &dummy_shadow_tex_);
        glBindTexture(GL_TEXTURE_2D, dummy_shadow_tex_);
        const uint8_t white_px[4] = {255, 255, 255, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white_px);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        // Dynamic VAOs/VBOs
        auto setup_vao = [&](GLuint& vao, GLuint& vbo, GLuint& ebo, bool with_ebo) {
            gl_.glGenVertexArrays(1, &vao);
            gl_.glBindVertexArray(vao);
            gl_.glGenBuffers(1, &vbo);
            gl_.glBindBuffer(GL_ARRAY_BUFFER, vbo);
            if (with_ebo) {
                gl_.glGenBuffers(1, &ebo);
                gl_.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
            }
            const GLsizei stride = sizeof(detail::MeshVertex);
            gl_.glEnableVertexAttribArray(0);
            gl_.glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offsetof(detail::MeshVertex, px)));
            gl_.glEnableVertexAttribArray(1);
            gl_.glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offsetof(detail::MeshVertex, nx)));
            gl_.glEnableVertexAttribArray(4);
            gl_.glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offsetof(detail::MeshVertex, r)));
            gl_.glEnableVertexAttribArray(5);
            gl_.glVertexAttribPointer(5, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offsetof(detail::MeshVertex, u)));
            gl_.glEnableVertexAttribArray(6);
            gl_.glVertexAttribPointer(6, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<const void*>(offsetof(detail::MeshVertex, u)));
            gl_.glBindVertexArray(0);
        };
        setup_vao(surf_vao_, surf_vbo_, surf_ebo_, true);
        setup_vao(skirt_vao_, skirt_vbo_, skirt_ebo_, true);
        setup_vao(box_vao_, box_vbo_, box_ebo_, false);
        setup_vao(lines_vao_, lines_vbo_, lines_ebo_, false);
        setup_vao(curtain_vao_, curtain_vbo_, curtain_ebo_, false);
        setup_vao(pin_vao_, pin_vbo_, pin_ebo_, true);
        setup_vao(cutwall_vao_, cutwall_vbo_, cutwall_ebo_, true);
        setup_vao(cutedge_vao_, cutedge_vbo_, cutedge_ebo_, false);
        build_unit_pin_geometry_locked();
    }

    void build_unit_pin_geometry_locked() {
        // Unit pin in local space: vertical stem [0..1] + sphere centered at z=1.0
        std::vector<detail::MeshVertex> verts;
        std::vector<uint32_t> idx;

        const int segs = 18;
        const float stem_r = 0.0085f;
        const float stem_h = 0.068f;
        const float sph_r = 0.021f;

        // Stem cylinder
        uint32_t base = 0;
        for (int i = 0; i <= segs; ++i) {
            float a = static_cast<float>(2.0 * detail::kPi * i / segs);
            float ca = std::cos(a), sa = std::sin(a);
            verts.push_back({stem_r * ca, stem_r * sa, 0.0f, ca, sa, 0.0f, 0.92f, 0.93f, 0.95f, 0.0f, 0.0f});
            verts.push_back({stem_r * ca, stem_r * sa, stem_h, ca, sa, 0.0f, 0.95f, 0.96f, 0.98f, 0.0f, 1.0f});
        }
        for (int i = 0; i < segs; ++i) {
            uint32_t i0 = base + static_cast<uint32_t>(i * 2);
            idx.push_back(i0); idx.push_back(i0 + 2); idx.push_back(i0 + 1);
            idx.push_back(i0 + 1); idx.push_back(i0 + 2); idx.push_back(i0 + 3);
        }

        // Sphere head at z = stem_h + sph_r * 0.75f
        const float cz = stem_h + sph_r * 0.75f;
        const int stacks = 12, slices = 18;
        uint32_t sbase = static_cast<uint32_t>(verts.size());
        for (int iy = 0; iy <= stacks; ++iy) {
            float phi = static_cast<float>(detail::kPi * iy / stacks);
            float sp = std::sin(phi), cp = std::cos(phi);
            for (int ix = 0; ix <= slices; ++ix) {
                float th = static_cast<float>(2.0 * detail::kPi * ix / slices);
                float nx = sp * std::cos(th);
                float ny = sp * std::sin(th);
                float nz = cp;
                verts.push_back({
                    sph_r * nx, sph_r * ny, cz + sph_r * nz,
                    nx, ny, nz,
                    1.0f, 1.0f, 1.0f, 0.0f, 0.0f
                });
            }
        }
        for (int iy = 0; iy < stacks; ++iy) {
            for (int ix = 0; ix < slices; ++ix) {
                uint32_t a = sbase + static_cast<uint32_t>(iy * (slices + 1) + ix);
                uint32_t b = a + 1;
                uint32_t c = a + static_cast<uint32_t>(slices + 1);
                uint32_t d = c + 1;
                idx.push_back(a); idx.push_back(c); idx.push_back(b);
                idx.push_back(b); idx.push_back(c); idx.push_back(d);
            }
        }

        pin_index_count_ = static_cast<GLsizei>(idx.size());
        gl_.glBindVertexArray(pin_vao_);
        gl_.glBindBuffer(GL_ARRAY_BUFFER, pin_vbo_);
        gl_.glBufferData(GL_ARRAY_BUFFER, static_cast<detail::GLsizeiptr_t>(verts.size() * sizeof(detail::MeshVertex)), verts.data(), GL_STATIC_DRAW);
        gl_.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pin_ebo_);
        gl_.glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<detail::GLsizeiptr_t>(idx.size() * sizeof(uint32_t)), idx.data(), GL_STATIC_DRAW);
        gl_.glBindVertexArray(0);
    }

    bool ensure_fbo_locked(int w, int h) {
        if (fbo_w_ == w && fbo_h_ == h && msaa_fbo_ != 0 && resolve_fbo_ != 0) return true;
        release_fbo_locked();

        GLint max_samples = 0;
        glGetIntegerv(GL_MAX_SAMPLES, &max_samples);
        int want_samples = (gl_.glRenderbufferStorageMultisample && gl_.glBlitFramebuffer && max_samples >= 4) ? 4 : 0;
        diag_.msaa_samples = want_samples;

        gl_.glGenFramebuffers(1, &msaa_fbo_);
        gl_.glBindFramebuffer(GL_FRAMEBUFFER, msaa_fbo_);

        gl_.glGenRenderbuffers(1, &msaa_color_rbo_);
        gl_.glBindRenderbuffer(GL_RENDERBUFFER, msaa_color_rbo_);
        if (want_samples > 0) {
            gl_.glRenderbufferStorageMultisample(GL_RENDERBUFFER, want_samples, GL_RGBA8, w, h);
        } else {
            gl_.glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
        }
        gl_.glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msaa_color_rbo_);

        gl_.glGenRenderbuffers(1, &msaa_pick_rbo_);
        gl_.glBindRenderbuffer(GL_RENDERBUFFER, msaa_pick_rbo_);
        if (want_samples > 0) {
            gl_.glRenderbufferStorageMultisample(GL_RENDERBUFFER, want_samples, GL_RGBA32UI, w, h);
        } else {
            gl_.glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA32UI, w, h);
        }
        gl_.glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_RENDERBUFFER, msaa_pick_rbo_);

        gl_.glGenRenderbuffers(1, &msaa_depth_rbo_);
        gl_.glBindRenderbuffer(GL_RENDERBUFFER, msaa_depth_rbo_);
        if (want_samples > 0) {
            gl_.glRenderbufferStorageMultisample(GL_RENDERBUFFER, want_samples, GL_DEPTH24_STENCIL8, w, h);
        } else {
            gl_.glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h);
        }
        gl_.glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, msaa_depth_rbo_);

        const GLenum draw_bufs[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
        gl_.glDrawBuffers(2, draw_bufs);

        GLenum st1 = gl_.glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (st1 != GL_FRAMEBUFFER_COMPLETE && want_samples > 0) {
            // Fallback to single-sample FBO cleanly
            want_samples = 0;
            diag_.msaa_samples = 0;
            gl_.glBindRenderbuffer(GL_RENDERBUFFER, msaa_color_rbo_);
            gl_.glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
            gl_.glBindRenderbuffer(GL_RENDERBUFFER, msaa_pick_rbo_);
            gl_.glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA32UI, w, h);
            gl_.glBindRenderbuffer(GL_RENDERBUFFER, msaa_depth_rbo_);
            gl_.glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h);
            st1 = gl_.glCheckFramebufferStatus(GL_FRAMEBUFFER);
        }
        if (st1 != GL_FRAMEBUFFER_COMPLETE) {
            diag_.last_error = "MSAA FBO incomplete";
            release_fbo_locked();
            return false;
        }

        // Resolved single-sample FBO for glReadPixels
        gl_.glGenFramebuffers(1, &resolve_fbo_);
        gl_.glBindFramebuffer(GL_FRAMEBUFFER, resolve_fbo_);
        gl_.glGenRenderbuffers(1, &resolve_color_rbo_);
        gl_.glBindRenderbuffer(GL_RENDERBUFFER, resolve_color_rbo_);
        gl_.glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
        gl_.glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, resolve_color_rbo_);
        const GLenum res_bufs[1] = {GL_COLOR_ATTACHMENT0};
        gl_.glDrawBuffers(1, res_bufs);

        if (gl_.glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            diag_.last_error = "Resolve FBO incomplete";
            release_fbo_locked();
            return false;
        }

        gl_.glBindFramebuffer(GL_FRAMEBUFFER, 0);
        fbo_w_ = w;
        fbo_h_ = h;
        return true;
    }

    void release_fbo_locked() {
        if (msaa_fbo_) gl_.glDeleteFramebuffers(1, &msaa_fbo_);
        if (resolve_fbo_) gl_.glDeleteFramebuffers(1, &resolve_fbo_);
        if (msaa_color_rbo_) gl_.glDeleteRenderbuffers(1, &msaa_color_rbo_);
        if (msaa_pick_rbo_) gl_.glDeleteRenderbuffers(1, &msaa_pick_rbo_);
        if (msaa_depth_rbo_) gl_.glDeleteRenderbuffers(1, &msaa_depth_rbo_);
        if (resolve_color_rbo_) gl_.glDeleteRenderbuffers(1, &resolve_color_rbo_);
        msaa_fbo_ = resolve_fbo_ = 0;
        msaa_color_rbo_ = msaa_pick_rbo_ = msaa_depth_rbo_ = resolve_color_rbo_ = 0;
        fbo_w_ = fbo_h_ = 0;
    }

    void release_gl_resources_locked() {
        release_fbo_locked();
        auto del_buf = [&](GLuint& b) { if (b) { gl_.glDeleteBuffers(1, &b); b = 0; } };
        auto del_vao = [&](GLuint& v) { if (v) { gl_.glDeleteVertexArrays(1, &v); v = 0; } };
        del_vao(surf_vao_); del_buf(surf_vbo_); del_buf(surf_ebo_);
        del_vao(skirt_vao_); del_buf(skirt_vbo_); del_buf(skirt_ebo_);
        del_vao(box_vao_); del_buf(box_vbo_);
        del_vao(lines_vao_); del_buf(lines_vbo_);
        del_vao(curtain_vao_); del_buf(curtain_vbo_);
        del_vao(pin_vao_); del_buf(pin_vbo_); del_buf(pin_ebo_);
        del_vao(cutwall_vao_); del_buf(cutwall_vbo_); del_buf(cutwall_ebo_);
        del_vao(cutedge_vao_); del_buf(cutedge_vbo_);
        del_buf(ubo_lights_);
        if (dummy_shadow_tex_) { glDeleteTextures(1, &dummy_shadow_tex_); dummy_shadow_tex_ = 0; }
        if (prog_phong_) { gl_.glDeleteProgram(prog_phong_); prog_phong_ = 0; }
        if (prog_solid_) { gl_.glDeleteProgram(prog_solid_); prog_solid_ = 0; }
    }

    uint64_t compute_mesh_hash(const Mre3DRenderParams& p) const {
        uint64_t h = 14695981039346656037ull;
        auto mix_u64 = [&](uint64_t v) {
            h ^= v;
            h *= 1099511628211ull;
        };
        mix_u64(static_cast<uint64_t>(p.nx));
        mix_u64(static_cast<uint64_t>(p.ny));
        mix_u64(static_cast<uint64_t>(p.palette_idx));
        mix_u64(static_cast<uint64_t>(p.pal_invert ? 1 : 0));
        mix_u64(static_cast<uint64_t>(p.auto_robust_lut ? 1 : 0));
        mix_u64(static_cast<uint64_t>(p.use_custom_z_range ? 1 : 0));
        if (p.use_custom_z_range) {
            uint64_t czmin_b = 0, czmax_b = 0;
            std::memcpy(&czmin_b, &p.custom_z_min_um, sizeof(czmin_b));
            std::memcpy(&czmax_b, &p.custom_z_max_um, sizeof(czmax_b));
            mix_u64(czmin_b); mix_u64(czmax_b);
        }
        mix_u64(p.cutaway_3d ? 1ull : 0ull);
        if (p.cutaway_3d) {
            const double y_sl = (std::clamp)(p.cutaway_y_norm, 0.12, 0.88);
            uint64_t y_sl_b = 0;
            std::memcpy(&y_sl_b, &y_sl, sizeof(y_sl_b));
            mix_u64(y_sl_b);
            mix_u64(static_cast<uint64_t>(detail::resolve_cutaway_mode(p)));
        }
        mix_u64(p.custom_lut256 ? 1ull : 0ull);
        if (p.custom_lut256) {
            for (int i = 0; i < 256; ++i) {
                mix_u64(static_cast<uint64_t>(p.custom_lut256[i]));
            }
        }
        uint64_t dx_bits = 0, dy_bits = 0, za_bits = 0;
        std::memcpy(&dx_bits, &p.dx_um, sizeof(dx_bits));
        std::memcpy(&dy_bits, &p.dy_um, sizeof(dy_bits));
        std::memcpy(&za_bits, &p.z_amp, sizeof(za_bits));
        mix_u64(dx_bits); mix_u64(dy_bits); mix_u64(za_bits);

        const size_t n = static_cast<size_t>(p.nx) * static_cast<size_t>(p.ny);
        const size_t step = (std::max)(size_t(1), n / 257);
        for (size_t i = 0; i < n; i += step) {
            uint64_t zb = 0;
            std::memcpy(&zb, &p.z_data[i], sizeof(zb));
            mix_u64(zb);
        }
        if (n > 0) {
            uint64_t zb = 0;
            std::memcpy(&zb, &p.z_data[n - 1], sizeof(zb));
            mix_u64(zb);
        }

        const bool has_coloc = (p.coloc_rgb != nullptr && p.coloc_w > 1 && p.coloc_h > 1 && p.coloc_alpha > 1e-4);
        mix_u64(has_coloc ? 1ull : 0ull);
        if (has_coloc) {
            auto mix_dbl = [&](double d) {
                uint64_t bits = 0;
                std::memcpy(&bits, &d, sizeof(bits));
                mix_u64(bits);
            };
            mix_u64(static_cast<uint64_t>(p.coloc_w));
            mix_u64(static_cast<uint64_t>(p.coloc_h));
            mix_dbl(p.coloc_alpha);
            mix_dbl(p.coloc_shift_x_px);
            mix_dbl(p.coloc_shift_y_px);
            mix_dbl(p.coloc_rot_deg);
            mix_dbl(p.coloc_scale);
            const size_t cbytes = static_cast<size_t>(p.coloc_w) * static_cast<size_t>(p.coloc_h) * 3u;
            const size_t cstep = (std::max)(size_t(1), cbytes / 251);
            for (size_t i = 0; i < cbytes; i += cstep) {
                mix_u64(static_cast<uint64_t>(p.coloc_rgb[i]));
            }
            if (cbytes > 0) mix_u64(static_cast<uint64_t>(p.coloc_rgb[cbytes - 1]));
        }
        return h;
    }

    void rebuild_surface_cache_locked(const Mre3DRenderParams& p) {
        const int nx = p.nx;
        const int ny = p.ny;
        const size_t total = static_cast<size_t>(nx) * static_cast<size_t>(ny);

        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        size_t valid_count = 0;
        std::vector<double> valid_vals;
        if (p.auto_robust_lut) valid_vals.reserve(total);
        for (size_t i = 0; i < total; ++i) {
            double v = p.z_data[i];
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
                if (p.auto_robust_lut) valid_vals.push_back(v);
                ++valid_count;
            }
        }
        const bool all_nan = (valid_count == 0);
        if (all_nan) { zmin = 0.0; zmax = 0.0; }
        const bool has_nmp = (!all_nan && valid_count < total);
        cached_has_nmp_ = has_nmp;

        const bool use_custom_zr =
            p.use_custom_z_range &&
            std::isfinite(p.custom_z_min_um) &&
            std::isfinite(p.custom_z_max_um) &&
            ((p.custom_z_max_um - p.custom_z_min_um) > 1e-12);
        const bool clamp_geom_z = p.auto_robust_lut || use_custom_zr;

        double disp_min = zmin;
        double disp_max = zmax;
        if (use_custom_zr) {
            disp_min = p.custom_z_min_um;
            disp_max = p.custom_z_max_um;
        } else if (p.auto_robust_lut && !all_nan && valid_vals.size() >= 16) {
            const size_t n_v = valid_vals.size();
            size_t idx01 = static_cast<size_t>(std::floor(0.01 * static_cast<double>(n_v - 1)));
            size_t idx99 = static_cast<size_t>(std::ceil(0.99 * static_cast<double>(n_v - 1)));
            if (idx99 <= idx01) { idx01 = 0; idx99 = n_v - 1; }
            std::nth_element(valid_vals.begin(), valid_vals.begin() + static_cast<ptrdiff_t>(idx01), valid_vals.end());
            const double p01 = valid_vals[idx01];
            std::nth_element(
                valid_vals.begin() + static_cast<ptrdiff_t>(idx01 + 1),
                valid_vals.begin() + static_cast<ptrdiff_t>(idx99),
                valid_vals.end()
            );
            const double p99 = valid_vals[idx99];
            if ((p99 - p01) >= 1e-12) {
                disp_min = p01;
                disp_max = p99;
            }
        }

        const bool is_flat = all_nan || ((disp_max - disp_min) < 1e-12);
        const double span = is_flat ? 1.0 : (disp_max - disp_min);
        cached_is_flat_ = is_flat;
        cached_zmin_ = disp_min;
        cached_zspan_ = is_flat ? 0.0 : (disp_max - disp_min);

        const double lx = (std::max)(1e-6, static_cast<double>(nx - 1) * (std::max)(1e-6, p.dx_um));
        const double ly = (std::max)(1e-6, static_cast<double>(ny - 1) * (std::max)(1e-6, p.dy_um));
        const double lmax = (std::max)(lx, ly);
        const float hx = static_cast<float>(lx / lmax);
        const float hy = static_cast<float>(ly / lmax);
        const float hz = is_flat
            ? static_cast<float>(0.08 * 2.0 * (std::max)(hx, hy))
            : static_cast<float>(0.235 * (std::clamp)(p.z_amp, 0.1, 8.0));
        cached_half_extents_ = {hx, hy, hz};
        cached_z_top_box_ = hz * 1.06f;
        cached_z_base_bottom_ = has_nmp ? 0.0f : -0.105f;

        const float cell_x = (2.0f * hx) / static_cast<float>((std::max)(1, nx - 1));
        const float cell_y = (2.0f * hy) / static_cast<float>((std::max)(1, ny - 1));

        const bool use_cutaway = p.cutaway_3d && (nx >= 2) && (ny >= 2);
        const int cut_mode = use_cutaway ? detail::resolve_cutaway_mode(p) : 0; // 0:-Y, 1:+X, 2:+Y, 3:-X
        const bool cut_along_x = (cut_mode == 1 || cut_mode == 3);
        const bool keep_low_idx = (cut_mode == 0 || cut_mode == 1);
        const double y_slice = use_cutaway ? (std::clamp)(p.cutaway_y_norm, 0.12, 0.88) : 1.0;
        const double p_norm = keep_low_idx ? y_slice : (1.0 - y_slice);
        const int n_cut_axis = cut_along_x ? nx : ny;
        const int n_orth_axis = cut_along_x ? ny : nx;

        float cut_pos = -hy;
        if (use_cutaway) {
            if (cut_along_x) {
                cut_pos = static_cast<float>(-hx + 2.0 * hx * p_norm);
            } else {
                cut_pos = static_cast<float>(hy - 2.0 * hy * p_norm);
            }
        }
        cached_cutaway_3d_ = use_cutaway;
        cached_cutaway_mode_ = cut_mode;
        cached_cut_pos_ = cut_pos;

        const double f_cut = p_norm * static_cast<double>(n_cut_axis - 1);
        int k_keep = 0;
        int k_adj = 0;
        double frac_cut = 0.0;
        if (use_cutaway) {
            if (keep_low_idx) {
                k_keep = (std::min)(n_cut_axis - 2, (std::max)(0, static_cast<int>(std::floor(f_cut))));
                k_adj = k_keep + 1;
                frac_cut = (std::clamp)(f_cut - static_cast<double>(k_keep), 0.0, 1.0);
            } else {
                k_keep = (std::max)(1, (std::min)(n_cut_axis - 1, static_cast<int>(std::ceil(f_cut))));
                k_adj = k_keep - 1;
                frac_cut = (std::clamp)(static_cast<double>(k_keep) - f_cut, 0.0, 1.0);
            }
        }
        const bool need_interp_line = use_cutaway && (frac_cut > 1e-5);

        std::vector<detail::MeshVertex> verts(total);
        std::vector<uint8_t> valid(total, 1);

        auto z_at = [&](int ix, int iy, float fallback_wz) -> float {
            ix = (std::clamp)(ix, 0, nx - 1);
            iy = (std::clamp)(iy, 0, ny - 1);
            double raw = p.z_data[static_cast<size_t>(iy) * nx + ix];
            if (!std::isfinite(raw)) return fallback_wz;
            return static_cast<float>(detail::map_geom_norm(raw, disp_min, span, clamp_geom_z, is_flat) * hz);
        };

        const bool use_coloc = (p.coloc_rgb != nullptr && p.coloc_w > 1 && p.coloc_h > 1 && p.coloc_alpha > 1e-4);
        const double coloc_a = (std::clamp)(p.coloc_alpha, 0.0, 1.0);
        const double coloc_inv_s = 1.0 / (std::max)(0.05, p.coloc_scale);
        const double coloc_th = -p.coloc_rot_deg * detail::kPi / 180.0;
        const double coloc_ct = std::cos(coloc_th);
        const double coloc_st = std::sin(coloc_th);

        auto eval_lut_color = [&](double zn, float& out_r, float& out_g, float& out_b) {
            uint8_t cr = 0, cg = 0, cb = 0;
            if (p.custom_lut256 != nullptr) {
                m11::lut::SampleLut256(p.custom_lut256, zn, cr, cg, cb);
            } else {
                detail::eval_lut_rgb(zn, p.palette_idx, p.pal_invert, cr, cg, cb);
            }
            out_r = cr / 255.0f;
            out_g = cg / 255.0f;
            out_b = cb / 255.0f;
        };

        auto apply_coloc_color = [&](double u_norm, double v_norm, float& fr, float& fg, float& fb) {
            if (!use_coloc) return;
            double du = (u_norm - 0.5) * static_cast<double>(p.coloc_w - 1) - p.coloc_shift_x_px;
            double dv = (v_norm - 0.5) * static_cast<double>(p.coloc_h - 1) - p.coloc_shift_y_px;
            double sx = (du * coloc_ct - dv * coloc_st) * coloc_inv_s + 0.5 * static_cast<double>(p.coloc_w - 1);
            double sy = (du * coloc_st + dv * coloc_ct) * coloc_inv_s + 0.5 * static_cast<double>(p.coloc_h - 1);
            if (sx >= 0.0 && sx <= static_cast<double>(p.coloc_w - 1) &&
                sy >= 0.0 && sy <= static_cast<double>(p.coloc_h - 1)) {
                int x0 = (std::min)(p.coloc_w - 1, static_cast<int>(std::floor(sx)));
                int y0 = (std::min)(p.coloc_h - 1, static_cast<int>(std::floor(sy)));
                int x1 = (std::min)(p.coloc_w - 1, x0 + 1);
                int y1 = (std::min)(p.coloc_h - 1, y0 + 1);
                double fx = sx - x0, fy = sy - y0;
                auto sample_ch = [&](int c) -> double {
                    double v00 = p.coloc_rgb[(static_cast<size_t>(y0) * p.coloc_w + x0) * 3u + c] / 255.0;
                    double v10 = p.coloc_rgb[(static_cast<size_t>(y0) * p.coloc_w + x1) * 3u + c] / 255.0;
                    double v01 = p.coloc_rgb[(static_cast<size_t>(y1) * p.coloc_w + x0) * 3u + c] / 255.0;
                    double v11 = p.coloc_rgb[(static_cast<size_t>(y1) * p.coloc_w + x1) * 3u + c] / 255.0;
                    return (v00 * (1.0 - fx) + v10 * fx) * (1.0 - fy) + (v01 * (1.0 - fx) + v11 * fx) * fy;
                };
                fr = static_cast<float>(fr * (1.0 - coloc_a) + sample_ch(0) * coloc_a);
                fg = static_cast<float>(fg * (1.0 - coloc_a) + sample_ch(1) * coloc_a);
                fb = static_cast<float>(fb * (1.0 - coloc_a) + sample_ch(2) * coloc_a);
            }
        };

        for (int iy = 0; iy < ny; ++iy) {
            float v_norm = static_cast<float>(iy) / static_cast<float>((std::max)(1, ny - 1));
            float wy = hy - 2.0f * hy * v_norm; // iy=0 is back (+hy), iy=ny-1 is front (-hy)
            for (int ix = 0; ix < nx; ++ix) {
                size_t idx = static_cast<size_t>(iy) * nx + ix;
                float u_norm = static_cast<float>(ix) / static_cast<float>((std::max)(1, nx - 1));
                float wx = -hx + 2.0f * hx * u_norm;
                double raw = p.z_data[idx];
                if (!std::isfinite(raw)) valid[idx] = 0;
                double zn = std::isfinite(raw) ? (is_flat ? 0.5 : (std::clamp)((raw - disp_min) / span, 0.0, 1.0)) : 0.5;
                double gn = std::isfinite(raw) ? detail::map_geom_norm(raw, disp_min, span, clamp_geom_z, is_flat) : 0.5;
                float wz = static_cast<float>(gn * hz);

                // Smooth central-difference surface normal in world space (falling back to wz across NaN neighbors)
                float zl = z_at(ix - 1, iy, wz);
                float zr = z_at(ix + 1, iy, wz);
                float zd = z_at(ix, iy + 1, wz); // -y direction
                float zu = z_at(ix, iy - 1, wz); // +y direction
                float dx_span = (ix == 0 || ix == nx - 1) ? cell_x : (2.0f * cell_x);
                float dy_span = (iy == 0 || iy == ny - 1) ? cell_y : (2.0f * cell_y);
                float dzdx = (zr - zl) / (std::max)(dx_span, 1e-6f);
                float dzdy = (zu - zd) / (std::max)(dy_span, 1e-6f);
                detail::Vec3 nrm = detail::v3_norm({-dzdx, -dzdy, 1.0f});

                float fr = 0.0f, fg = 0.0f, fb = 0.0f;
                eval_lut_color(zn, fr, fg, fb);
                apply_coloc_color(u_norm, v_norm, fr, fg, fb);

                verts[idx] = {
                    wx, wy, wz,
                    nrm.x, nrm.y, nrm.z,
                    fr, fg, fb,
                    u_norm, v_norm
                };
            }
        }

        // Exact interpolated cutaway frontier line along cut_pos (front side facing camera is clipped away)
        std::vector<uint32_t> cut_vert_ids;
        std::vector<uint8_t> cut_valid;
        if (use_cutaway) {
            cut_vert_ids.resize(static_cast<size_t>(n_orth_axis));
            cut_valid.resize(static_cast<size_t>(n_orth_axis), 0);
            if (need_interp_line) {
                const size_t cut_base = verts.size();
                verts.resize(cut_base + static_cast<size_t>(n_orth_axis));
                const float f_t = static_cast<float>(frac_cut);
                for (int m = 0; m < n_orth_axis; ++m) {
                    const int ix0 = cut_along_x ? k_keep : m;
                    const int iy0 = cut_along_x ? m : k_keep;
                    const int ix1 = cut_along_x ? k_adj : m;
                    const int iy1 = cut_along_x ? m : k_adj;
                    const size_t i0 = static_cast<size_t>(iy0) * nx + ix0;
                    const size_t i1 = static_cast<size_t>(iy1) * nx + ix1;
                    const auto& a = verts[i0];
                    const auto& b = verts[i1];
                    cut_valid[static_cast<size_t>(m)] = (valid[i0] != 0 && valid[i1] != 0) ? 1 : 0;

                    double r0 = p.z_data[i0], r1 = p.z_data[i1];
                    double r_mix = (std::isfinite(r0) && std::isfinite(r1)) ? (r0 + (r1 - r0) * frac_cut) : (std::isfinite(r0) ? r0 : r1);
                    double zn_c = std::isfinite(r_mix) ? (is_flat ? 0.5 : (std::clamp)((r_mix - disp_min) / span, 0.0, 1.0)) : 0.5;
                    double u_c = cut_along_x ? p_norm : a.u;
                    double v_c = cut_along_x ? a.v : p_norm;
                    float fr = 0.0f, fg = 0.0f, fb = 0.0f;
                    eval_lut_color(zn_c, fr, fg, fb);
                    apply_coloc_color(u_c, v_c, fr, fg, fb);

                    detail::Vec3 n_mix = detail::v3_norm({
                        a.nx + (b.nx - a.nx) * f_t,
                        a.ny + (b.ny - a.ny) * f_t,
                        a.nz + (b.nz - a.nz) * f_t
                    });
                    verts[cut_base + static_cast<size_t>(m)] = {
                        cut_along_x ? cut_pos : a.px,
                        cut_along_x ? a.py : cut_pos,
                        a.pz + (b.pz - a.pz) * f_t,
                        n_mix.x, n_mix.y, n_mix.z,
                        fr, fg, fb,
                        static_cast<float>(u_c), static_cast<float>(v_c)
                    };
                    cut_vert_ids[static_cast<size_t>(m)] = static_cast<uint32_t>(cut_base + static_cast<size_t>(m));
                }
            } else {
                for (int m = 0; m < n_orth_axis; ++m) {
                    const int ix = cut_along_x ? k_keep : m;
                    const int iy = cut_along_x ? m : k_keep;
                    const size_t idx = static_cast<size_t>(iy) * nx + ix;
                    cut_vert_ids[static_cast<size_t>(m)] = static_cast<uint32_t>(idx);
                    cut_valid[static_cast<size_t>(m)] = valid[idx];
                }
            }
        }

        auto emit_quad_tris = [](
            std::vector<uint32_t>& out_idx,
            uint32_t i00, uint32_t i10, uint32_t i01, uint32_t i11,
            uint8_t v00, uint8_t v10, uint8_t v01, uint8_t v11
        ) {
            int vcnt = v00 + v10 + v01 + v11;
            if (vcnt == 4) {
                out_idx.push_back(i00); out_idx.push_back(i01); out_idx.push_back(i10);
                out_idx.push_back(i10); out_idx.push_back(i01); out_idx.push_back(i11);
            } else if (vcnt == 3) {
                if (!v00) { out_idx.push_back(i10); out_idx.push_back(i01); out_idx.push_back(i11); }
                else if (!v11) { out_idx.push_back(i00); out_idx.push_back(i01); out_idx.push_back(i10); }
                else if (!v10) { out_idx.push_back(i00); out_idx.push_back(i01); out_idx.push_back(i11); }
                else { out_idx.push_back(i00); out_idx.push_back(i11); out_idx.push_back(i10); }
            }
        };

        std::vector<uint32_t> indices;
        indices.reserve(static_cast<size_t>(nx - 1) * static_cast<size_t>(ny - 1) * 6u);
        const int iy_lo = (use_cutaway && !cut_along_x && !keep_low_idx) ? k_keep : 0;
        const int iy_hi = (use_cutaway && !cut_along_x &&  keep_low_idx) ? k_keep : (ny - 1);
        const int ix_lo = (use_cutaway &&  cut_along_x && !keep_low_idx) ? k_keep : 0;
        const int ix_hi = (use_cutaway &&  cut_along_x &&  keep_low_idx) ? k_keep : (nx - 1);

        for (int iy = iy_lo; iy < iy_hi; ++iy) {
            for (int ix = ix_lo; ix < ix_hi; ++ix) {
                uint32_t i00 = static_cast<uint32_t>(iy * nx + ix);
                uint32_t i10 = i00 + 1;
                uint32_t i01 = i00 + static_cast<uint32_t>(nx);
                uint32_t i11 = i01 + 1;
                emit_quad_tris(indices, i00, i10, i01, i11, valid[i00], valid[i10], valid[i01], valid[i11]);
            }
        }
        if (need_interp_line) {
            if (!cut_along_x) {
                for (int ix = 0; ix < nx - 1; ++ix) {
                    uint32_t k0 = static_cast<uint32_t>(k_keep * nx + ix);
                    uint32_t k1 = k0 + 1;
                    uint32_t c0 = cut_vert_ids[static_cast<size_t>(ix)];
                    uint32_t c1 = cut_vert_ids[static_cast<size_t>(ix + 1)];
                    if (keep_low_idx) {
                        emit_quad_tris(indices, k0, k1, c0, c1, valid[k0], valid[k1], cut_valid[ix], cut_valid[ix + 1]);
                    } else {
                        emit_quad_tris(indices, c0, c1, k0, k1, cut_valid[ix], cut_valid[ix + 1], valid[k0], valid[k1]);
                    }
                }
            } else {
                for (int iy = 0; iy < ny - 1; ++iy) {
                    uint32_t k0 = static_cast<uint32_t>(iy * nx + k_keep);
                    uint32_t k1 = k0 + static_cast<uint32_t>(nx);
                    uint32_t c0 = cut_vert_ids[static_cast<size_t>(iy)];
                    uint32_t c1 = cut_vert_ids[static_cast<size_t>(iy + 1)];
                    if (keep_low_idx) {
                        emit_quad_tris(indices, k0, c0, k1, c1, valid[k0], cut_valid[iy], valid[k1], cut_valid[iy + 1]);
                    } else {
                        emit_quad_tris(indices, c0, k0, c1, k1, cut_valid[iy], valid[k0], cut_valid[iy + 1], valid[k1]);
                    }
                }
            }
        }
        surf_index_count_ = static_cast<GLsizei>(indices.size());

        gl_.glBindVertexArray(surf_vao_);
        gl_.glBindBuffer(GL_ARRAY_BUFFER, surf_vbo_);
        gl_.glBufferData(GL_ARRAY_BUFFER, static_cast<detail::GLsizeiptr_t>(verts.size() * sizeof(detail::MeshVertex)), verts.data(), GL_STATIC_DRAW);
        gl_.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, surf_ebo_);
        gl_.glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<detail::GLsizeiptr_t>(indices.size() * sizeof(uint32_t)),
            indices.empty() ? nullptr : indices.data(),
            GL_STATIC_DRAW
        );
        gl_.glBindVertexArray(0);

        // Vertical perimeter skirts connecting kept valid surface border down to z = 0
        std::vector<detail::MeshVertex> sk_verts;
        std::vector<uint32_t> sk_idx;
        if (has_nmp) {
            struct HalfEdgeRec {
                uint64_t key;
                uint32_t u;
                uint32_t v;
            };
            std::vector<HalfEdgeRec> half_edges;
            half_edges.reserve(indices.size());
            for (size_t ti = 0; ti + 2 < indices.size(); ti += 3) {
                const uint32_t tri[3] = {indices[ti], indices[ti + 1], indices[ti + 2]};
                for (int e = 0; e < 3; ++e) {
                    const uint32_t u = tri[e];
                    const uint32_t v = tri[(e + 1) % 3];
                    const uint32_t lo = (u < v) ? u : v;
                    const uint32_t hi = (u < v) ? v : u;
                    const uint64_t k = (static_cast<uint64_t>(lo) << 32) | static_cast<uint64_t>(hi);
                    half_edges.push_back({k, u, v});
                }
            }
            std::sort(half_edges.begin(), half_edges.end(), [](const HalfEdgeRec& a, const HalfEdgeRec& b) {
                return a.key < b.key;
            });

            const size_t nh = half_edges.size();
            sk_verts.reserve(static_cast<size_t>((nx + ny) * 8));
            sk_idx.reserve(static_cast<size_t>((nx + ny) * 12));
            for (size_t i = 0; i < nh; ) {
                size_t j = i + 1;
                while (j < nh && half_edges[j].key == half_edges[i].key) ++j;
                if (j - i == 1u) {
                    const uint32_t u = half_edges[i].u;
                    const uint32_t v = half_edges[i].v;
                    const auto& vu = verts[u];
                    const auto& vv = verts[v];
                    // Omit edges strictly on the active cutaway wall (rendered separately by cutwall)
                    bool on_cut_wall = false;
                    if (use_cutaway) {
                        if (cut_along_x) {
                            on_cut_wall = (std::abs(vu.px - cut_pos) < 1e-4f && std::abs(vv.px - cut_pos) < 1e-4f);
                        } else {
                            on_cut_wall = (std::abs(vu.py - cut_pos) < 1e-4f && std::abs(vv.py - cut_pos) < 1e-4f);
                        }
                    }
                    if (!on_cut_wall) {
                        const float dx_e = vv.px - vu.px;
                        const float dy_e = vv.py - vu.py;
                        const detail::Vec3 out_n = detail::v3_norm({dy_e, -dx_e, 0.0f});
                        const uint32_t base = static_cast<uint32_t>(sk_verts.size());

                        detail::MeshVertex tu = vu;
                        tu.nx = out_n.x; tu.ny = out_n.y; tu.nz = out_n.z;
                        tu.r = 0.28f * vu.r + 0.72f * 0.84f;
                        tu.g = 0.28f * vu.g + 0.72f * 0.85f;
                        tu.b = 0.28f * vu.b + 0.72f * 0.87f;

                        detail::MeshVertex tv = vv;
                        tv.nx = out_n.x; tv.ny = out_n.y; tv.nz = out_n.z;
                        tv.r = 0.28f * vv.r + 0.72f * 0.84f;
                        tv.g = 0.28f * vv.g + 0.72f * 0.85f;
                        tv.b = 0.28f * vv.b + 0.72f * 0.87f;

                        detail::MeshVertex bu = tu;
                        bu.pz = 0.0f;
                        bu.r = 0.82f; bu.g = 0.83f; bu.b = 0.85f;

                        detail::MeshVertex bv = tv;
                        bv.pz = 0.0f;
                        bv.r = 0.82f; bv.g = 0.83f; bv.b = 0.85f;

                        sk_verts.push_back(tu);
                        sk_verts.push_back(bu);
                        sk_verts.push_back(tv);
                        sk_verts.push_back(bv);

                        sk_idx.push_back(base + 0); sk_idx.push_back(base + 1); sk_idx.push_back(base + 2);
                        sk_idx.push_back(base + 1); sk_idx.push_back(base + 3); sk_idx.push_back(base + 2);
                    }
                }
                i = j;
            }
        } else {
            auto add_skirt_edge = [&](const std::vector<size_t>& edge_indices, const std::vector<uint8_t>& edge_ok, detail::Vec3 out_n) {
                if (edge_indices.size() < 2) return;
                uint32_t base = static_cast<uint32_t>(sk_verts.size());
                for (size_t k = 0; k < edge_indices.size(); ++k) {
                    const auto& sv = verts[edge_indices[k]];
                    detail::MeshVertex top_v = sv;
                    top_v.nx = out_n.x; top_v.ny = out_n.y; top_v.nz = out_n.z;
                    detail::MeshVertex bot_v = top_v;
                    bot_v.pz = 0.0f;
                    bot_v.r *= 0.85f; bot_v.g *= 0.85f; bot_v.b *= 0.85f;
                    sk_verts.push_back(top_v);
                    sk_verts.push_back(bot_v);
                }
                for (size_t k = 0; k + 1 < edge_indices.size(); ++k) {
                    if (!edge_ok[k] || !edge_ok[k + 1]) continue;
                    uint32_t a = base + static_cast<uint32_t>(k * 2);
                    sk_idx.push_back(a); sk_idx.push_back(a + 1); sk_idx.push_back(a + 2);
                    sk_idx.push_back(a + 1); sk_idx.push_back(a + 3); sk_idx.push_back(a + 2);
                }
            };
            std::vector<size_t> edge;
            std::vector<uint8_t> edge_ok;
            auto push_grid_pt = [&](int ix, int iy) {
                size_t id = static_cast<size_t>(iy) * nx + ix;
                edge.push_back(id);
                edge_ok.push_back(valid[id]);
            };
            auto push_cut_pt = [&](int m) {
                edge.push_back(static_cast<size_t>(cut_vert_ids[static_cast<size_t>(m)]));
                edge_ok.push_back(cut_valid[static_cast<size_t>(m)]);
            };
            // Front edge (iy = ny-1), omitted when cut_mode == 0
            if (!use_cutaway || cut_mode != 0) {
                edge.clear(); edge_ok.clear();
                if (need_interp_line && cut_mode == 3) push_cut_pt(ny - 1);
                for (int ix = ix_lo; ix <= ix_hi; ++ix) push_grid_pt(ix, ny - 1);
                if (need_interp_line && cut_mode == 1) push_cut_pt(ny - 1);
                add_skirt_edge(edge, edge_ok, {0.0f, -1.0f, 0.0f});
            }
            // Back edge (iy = 0), omitted when cut_mode == 2
            if (!use_cutaway || cut_mode != 2) {
                edge.clear(); edge_ok.clear();
                if (need_interp_line && cut_mode == 1) push_cut_pt(0);
                for (int ix = ix_hi; ix >= ix_lo; --ix) push_grid_pt(ix, 0);
                if (need_interp_line && cut_mode == 3) push_cut_pt(0);
                add_skirt_edge(edge, edge_ok, {0.0f, 1.0f, 0.0f});
            }
            // Left edge (ix = 0), omitted when cut_mode == 3
            if (!use_cutaway || cut_mode != 3) {
                edge.clear(); edge_ok.clear();
                if (need_interp_line && cut_mode == 2) push_cut_pt(0);
                for (int iy = iy_lo; iy <= iy_hi; ++iy) push_grid_pt(0, iy);
                if (need_interp_line && cut_mode == 0) push_cut_pt(0);
                add_skirt_edge(edge, edge_ok, {-1.0f, 0.0f, 0.0f});
            }
            // Right edge (ix = nx-1), omitted when cut_mode == 1
            if (!use_cutaway || cut_mode != 1) {
                edge.clear(); edge_ok.clear();
                if (need_interp_line && cut_mode == 0) push_cut_pt(nx - 1);
                for (int iy = iy_hi; iy >= iy_lo; --iy) push_grid_pt(nx - 1, iy);
                if (need_interp_line && cut_mode == 2) push_cut_pt(nx - 1);
                add_skirt_edge(edge, edge_ok, {1.0f, 0.0f, 0.0f});
            }
        }
        skirt_index_count_ = static_cast<GLsizei>(sk_idx.size());
        gl_.glBindVertexArray(skirt_vao_);
        gl_.glBindBuffer(GL_ARRAY_BUFFER, skirt_vbo_);
        gl_.glBufferData(
            GL_ARRAY_BUFFER,
            static_cast<detail::GLsizeiptr_t>(sk_verts.size() * sizeof(detail::MeshVertex)),
            sk_verts.empty() ? nullptr : sk_verts.data(),
            GL_STATIC_DRAW
        );
        gl_.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, skirt_ebo_);
        gl_.glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            static_cast<detail::GLsizeiptr_t>(sk_idx.size() * sizeof(uint32_t)),
            sk_idx.empty() ? nullptr : sk_idx.data(),
            GL_STATIC_DRAW
        );
        gl_.glBindVertexArray(0);

        // Solid vertical cross-sectional cut wall (z_base -> z_top) + crisp cyan/white edge outline
        const float zb = cached_z_base_bottom_;
        if (use_cutaway) {
            constexpr int kTerrainLayers = 14;
            constexpr int kStrideRows = 2 + kTerrainLayers;
            const detail::Vec3 cut_normals[4] = {
                { 0.0f, -1.0f, 0.0f}, // 0: -Y front
                { 1.0f,  0.0f, 0.0f}, // 1: +X front
                { 0.0f,  1.0f, 0.0f}, // 2: +Y front
                {-1.0f,  0.0f, 0.0f}  // 3: -X front
            };
            const detail::Vec3 cn = cut_normals[cut_mode];
            std::vector<detail::MeshVertex> cw_verts;
            std::vector<uint32_t> cw_idx;
            std::vector<detail::MeshVertex> ce_verts;
            cw_verts.reserve(static_cast<size_t>(n_orth_axis) * static_cast<size_t>(kStrideRows));
            cw_idx.reserve(static_cast<size_t>(n_orth_axis - 1) * static_cast<size_t>(kStrideRows - 1) * 6u);
            ce_verts.reserve(static_cast<size_t>(n_orth_axis - 1) * 2u);

            for (int m = 0; m < n_orth_axis; ++m) {
                const auto& tv = verts[cut_vert_ids[static_cast<size_t>(m)]];
                const float z_top = (std::max)(0.0f, tv.pz);
                const float uv_along = cut_along_x ? tv.v : tv.u;
                cw_verts.push_back({tv.px, tv.py, zb,   cn.x, cn.y, cn.z, 0.56f, 0.60f, 0.66f, uv_along, 0.0f});
                cw_verts.push_back({tv.px, tv.py, 0.0f, cn.x, cn.y, cn.z, 0.65f, 0.69f, 0.75f, uv_along, 0.1f});

                for (int ly_i = 0; ly_i < kTerrainLayers; ++ly_i) {
                    const float frac = static_cast<float>(ly_i) / static_cast<float>(kTerrainLayers - 1);
                    const float z_cur = z_top * frac;
                    const double zn_cur = (hz > 1e-6f) ? (std::clamp)(static_cast<double>(z_cur / hz), 0.0, 1.0) : 0.5;
                    float cr = 0.0f, cg = 0.0f, cb = 0.0f;
                    eval_lut_color(zn_cur, cr, cg, cb);
                    const float micro_tex = 0.87f + 0.05f * std::sin(static_cast<float>(ly_i) * 1.45f) + 0.04f * frac;
                    cw_verts.push_back({
                        tv.px, tv.py, z_cur,
                        cn.x, cn.y, cn.z,
                        (std::clamp)(cr * micro_tex, 0.0f, 1.0f),
                        (std::clamp)(cg * micro_tex, 0.0f, 1.0f),
                        (std::clamp)(cb * micro_tex, 0.0f, 1.0f),
                        uv_along, frac
                    });
                }
            }
            for (int m = 0; m < n_orth_axis - 1; ++m) {
                if (!cut_valid[static_cast<size_t>(m)] || !cut_valid[static_cast<size_t>(m + 1)]) continue;
                const uint32_t col0 = static_cast<uint32_t>(m) * kStrideRows;
                const uint32_t col1 = static_cast<uint32_t>(m + 1) * kStrideRows;
                for (int r = 0; r < kStrideRows - 1; ++r) {
                    uint32_t a = col0 + static_cast<uint32_t>(r);
                    uint32_t b = col1 + static_cast<uint32_t>(r);
                    uint32_t c = col0 + static_cast<uint32_t>(r + 1);
                    uint32_t d = col1 + static_cast<uint32_t>(r + 1);
                    cw_idx.push_back(a); cw_idx.push_back(b); cw_idx.push_back(d);
                    cw_idx.push_back(a); cw_idx.push_back(d); cw_idx.push_back(c);
                }
                const auto& e0 = verts[cut_vert_ids[static_cast<size_t>(m)]];
                const auto& e1 = verts[cut_vert_ids[static_cast<size_t>(m + 1)]];
                ce_verts.push_back({e0.px + cn.x * 0.0022f, e0.py + cn.y * 0.0022f, e0.pz + 0.0032f, cn.x, cn.y, cn.z, 0.22f, 0.74f, 0.97f, e0.u, 1.0f});
                ce_verts.push_back({e1.px + cn.x * 0.0022f, e1.py + cn.y * 0.0022f, e1.pz + 0.0032f, cn.x, cn.y, cn.z, 0.22f, 0.74f, 0.97f, e1.u, 1.0f});
            }

            cutwall_index_count_ = static_cast<GLsizei>(cw_idx.size());
            gl_.glBindVertexArray(cutwall_vao_);
            gl_.glBindBuffer(GL_ARRAY_BUFFER, cutwall_vbo_);
            gl_.glBufferData(
                GL_ARRAY_BUFFER,
                static_cast<detail::GLsizeiptr_t>(cw_verts.size() * sizeof(detail::MeshVertex)),
                cw_verts.empty() ? nullptr : cw_verts.data(),
                GL_STATIC_DRAW
            );
            gl_.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cutwall_ebo_);
            gl_.glBufferData(
                GL_ELEMENT_ARRAY_BUFFER,
                static_cast<detail::GLsizeiptr_t>(cw_idx.size() * sizeof(uint32_t)),
                cw_idx.empty() ? nullptr : cw_idx.data(),
                GL_STATIC_DRAW
            );

            cutedge_vertex_count_ = static_cast<GLsizei>(ce_verts.size());
            gl_.glBindVertexArray(cutedge_vao_);
            gl_.glBindBuffer(GL_ARRAY_BUFFER, cutedge_vbo_);
            gl_.glBufferData(
                GL_ARRAY_BUFFER,
                static_cast<detail::GLsizeiptr_t>(ce_verts.size() * sizeof(detail::MeshVertex)),
                ce_verts.empty() ? nullptr : ce_verts.data(),
                GL_STATIC_DRAW
            );
            gl_.glBindVertexArray(0);
        } else {
            cutwall_index_count_ = 0;
            cutedge_vertex_count_ = 0;
        }

        // Light-grey solid 3D base box [bx0, bx1] x [by0, by1] x [z_bot, 0] (omitted when has_nmp == true)
        float bx0 = -hx, bx1 = hx, by0 = -hy, by1 = hy;
        detail::compute_cutaway_bounds(hx, hy, use_cutaway, cut_mode, cut_pos, bx0, bx1, by0, by1);
        if (has_nmp) {
            box_vertex_count_ = 0;
        } else {
            std::vector<detail::MeshVertex> box_v;
            auto push_quad = [&](detail::Vec3 p0, detail::Vec3 p1, detail::Vec3 p2, detail::Vec3 p3, detail::Vec3 n) {
                detail::MeshVertex v0{p0.x, p0.y, p0.z, n.x, n.y, n.z, 0.85f, 0.86f, 0.88f, 0, 0};
                detail::MeshVertex v1{p1.x, p1.y, p1.z, n.x, n.y, n.z, 0.85f, 0.86f, 0.88f, 1, 0};
                detail::MeshVertex v2{p2.x, p2.y, p2.z, n.x, n.y, n.z, 0.85f, 0.86f, 0.88f, 1, 1};
                detail::MeshVertex v3{p3.x, p3.y, p3.z, n.x, n.y, n.z, 0.85f, 0.86f, 0.88f, 0, 1};
                box_v.push_back(v0); box_v.push_back(v1); box_v.push_back(v2);
                box_v.push_back(v0); box_v.push_back(v2); box_v.push_back(v3);
            };
            const float z_slab_top = -0.004f;
            push_quad({bx0, by0, z_slab_top}, {bx1, by0, z_slab_top}, {bx1, by1, z_slab_top}, {bx0, by1, z_slab_top}, {0, 0, 1});
            push_quad({bx0, by1, zb}, {bx1, by1, zb}, {bx1, by0, zb}, {bx0, by0, zb}, {0, 0, -1});
            if (!use_cutaway || cut_mode != 0) {
                push_quad({bx0, by0, zb}, {bx1, by0, zb}, {bx1, by0, 0}, {bx0, by0, 0}, {0, -1, 0}); // front
            }
            if (!use_cutaway || cut_mode != 2) {
                push_quad({bx1, by1, zb}, {bx0, by1, zb}, {bx0, by1, 0}, {bx1, by1, 0}, {0, 1, 0});  // back
            }
            if (!use_cutaway || cut_mode != 3) {
                push_quad({bx0, by1, zb}, {bx0, by0, zb}, {bx0, by0, 0}, {bx0, by1, 0}, {-1, 0, 0}); // left
            }
            if (!use_cutaway || cut_mode != 1) {
                push_quad({bx1, by0, zb}, {bx1, by1, zb}, {bx1, by1, 0}, {bx1, by0, 0}, {1, 0, 0});  // right
            }
            box_vertex_count_ = static_cast<GLsizei>(box_v.size());
            gl_.glBindVertexArray(box_vao_);
            gl_.glBindBuffer(GL_ARRAY_BUFFER, box_vbo_);
            gl_.glBufferData(GL_ARRAY_BUFFER, static_cast<detail::GLsizeiptr_t>(box_v.size() * sizeof(detail::MeshVertex)), box_v.data(), GL_STATIC_DRAW);
            gl_.glBindVertexArray(0);
        }

        // Bounding box lines are built dynamically per-view in render_rgba_locked so back-wall grids never occlude front
        cached_hash_ = compute_mesh_hash(p);
    }

    void update_dynamic_box_lines_locked(const detail::Vec3& cam_pos) {
        const float hx = cached_half_extents_.x;
        const float hy = cached_half_extents_.y;
        float bx0 = -hx, bx1 = hx, by0 = -hy, by1 = hy;
        detail::compute_cutaway_bounds(hx, hy, cached_cutaway_3d_, cached_cutaway_mode_, cached_cut_pos_, bx0, bx1, by0, by1);
        const float zt = cached_z_top_box_;
        const float zb = cached_z_base_bottom_;
        const float bx = (cam_pos.x >= 0.0f) ? bx0 : bx1;
        const float bx_opp = (bx == bx0) ? bx1 : bx0;
        const float by = (cam_pos.y >= 0.0f) ? by0 : by1;
        const float by_opp = (by == by0) ? by1 : by0;

        std::vector<detail::MeshVertex> lverts;
        auto add_line = [&](detail::Vec3 a, detail::Vec3 b, float cr, float cg, float cb) {
            lverts.push_back({a.x, a.y, a.z, 0, 0, 1, cr, cg, cb, 0, 0});
            lverts.push_back({b.x, b.y, b.z, 0, 0, 1, cr, cg, cb, 0, 0});
        };

        // Subtle light-grey grid lines strictly on the two back walls facing cam_pos
        for (int k = 1; k <= 3; ++k) {
            float gz = zt * static_cast<float>(k) / 4.0f;
            add_line({bx0, by, gz}, {bx1, by, gz}, 0.80f, 0.82f, 0.85f);
            add_line({bx, by0, gz}, {bx, by1, gz}, 0.80f, 0.82f, 0.85f);
        }
        for (int k = 1; k <= 3; ++k) {
            float gx = bx0 + (bx1 - bx0) * static_cast<float>(k) / 4.0f;
            float gy = by0 + (by1 - by0) * static_cast<float>(k) / 4.0f;
            add_line({gx, by, 0.0f}, {gx, by, zt}, 0.84f, 0.85f, 0.88f);
            add_line({bx, gy, 0.0f}, {bx, gy, zt}, 0.84f, 0.85f, 0.88f);
        }

        // Crisp bounding frame edges (z=0 floor + optional negative-Z slab + back-wall vertical posts & rim)
        const float er = 0.26f, eg = 0.28f, eb = 0.32f;
        if (!cached_has_nmp_) {
            add_line({bx0, by0, zb}, {bx1, by0, zb}, er, eg, eb);
            add_line({bx1, by0, zb}, {bx1, by1, zb}, er, eg, eb);
            add_line({bx0, by1, zb}, {bx0, by0, zb}, er, eg, eb);
            add_line({bx0, by1, zb}, {bx1, by1, zb}, er, eg, eb);
            add_line({bx0, by0, zb}, {bx0, by0, 0}, er, eg, eb);
            add_line({bx1, by0, zb}, {bx1, by0, 0}, er, eg, eb);
            add_line({bx1, by1, zb}, {bx1, by1, 0}, er, eg, eb);
            add_line({bx0, by1, zb}, {bx0, by1, 0}, er, eg, eb);
        }
        add_line({bx0, by0, 0}, {bx1, by0, 0}, er, eg, eb);
        add_line({bx1, by0, 0}, {bx1, by1, 0}, er, eg, eb);
        add_line({bx0, by1, 0}, {bx0, by0, 0}, er, eg, eb);
        add_line({bx0, by1, 0}, {bx1, by1, 0}, er, eg, eb);
        // Back-wall vertical posts and upper rim
        add_line({bx, by, 0}, {bx, by, zt}, er, eg, eb);
        add_line({bx, by_opp, 0}, {bx, by_opp, zt}, er, eg, eb);
        add_line({bx_opp, by, 0}, {bx_opp, by, zt}, er, eg, eb);
        add_line({bx, by, zt}, {bx_opp, by, zt}, er, eg, eb);
        add_line({bx, by, zt}, {bx, by_opp, zt}, er, eg, eb);

        lines_vertex_count_ = static_cast<GLsizei>(lverts.size());
        gl_.glBindVertexArray(lines_vao_);
        gl_.glBindBuffer(GL_ARRAY_BUFFER, lines_vbo_);
        gl_.glBufferData(GL_ARRAY_BUFFER, static_cast<detail::GLsizeiptr_t>(lverts.size() * sizeof(detail::MeshVertex)), lverts.data(), GL_DYNAMIC_DRAW);
        gl_.glBindVertexArray(0);
    }

    static double sample_bilinear_norm(const Mre3DRenderParams& p, double u, double v, double zmin, double zspan, bool is_flat) {
        if (is_flat || zspan <= 1e-12) return 0.5;
        u = (std::clamp)(u, 0.0, 1.0);
        v = (std::clamp)(v, 0.0, 1.0);
        double fx = u * (p.nx - 1);
        double fy = v * (p.ny - 1);
        int x0 = (std::min)(p.nx - 1, static_cast<int>(std::floor(fx)));
        int y0 = (std::min)(p.ny - 1, static_cast<int>(std::floor(fy)));
        int x1 = (std::min)(p.nx - 1, x0 + 1);
        int y1 = (std::min)(p.ny - 1, y0 + 1);
        double tx = fx - x0;
        double ty = fy - y0;
        const double weights[4] = {(1.0 - tx) * (1.0 - ty), tx * (1.0 - ty), (1.0 - tx) * ty, tx * ty};
        const double vals[4] = {
            p.z_data[static_cast<size_t>(y0) * p.nx + x0],
            p.z_data[static_cast<size_t>(y0) * p.nx + x1],
            p.z_data[static_cast<size_t>(y1) * p.nx + x0],
            p.z_data[static_cast<size_t>(y1) * p.nx + x1]
        };
        double acc = 0.0, wsum = 0.0;
        const bool clamp_geom = p.auto_robust_lut || (p.use_custom_z_range && std::isfinite(p.custom_z_min_um) && std::isfinite(p.custom_z_max_um) && (p.custom_z_max_um - p.custom_z_min_um) > 1e-12);
        for (int i = 0; i < 4; ++i) {
            if (std::isfinite(vals[i])) {
                acc += weights[i] * detail::map_geom_norm(vals[i], zmin, zspan, clamp_geom, is_flat);
                wsum += weights[i];
            }
        }
        return (wsum > 1e-9) ? (acc / wsum) : 0.5;
    }

    void upload_lights_ubo_locked(const detail::Vec3& /*cam_pos*/, const Mre3DRenderParams& params) {
        std::vector<uint8_t> buf(static_cast<size_t>(lights_layout_.block_size), 0);
        auto write_light = [&](int idx, int type, detail::Vec3 pos, detail::Vec3 col, detail::Vec3 dir,
                               float kc, float kl, float kq, float intensity) {
            const auto& o = lights_layout_.item[idx];
            auto put = [&](GLint off, const void* data, size_t sz) {
                if (off >= 0 && static_cast<size_t>(off) + sz <= buf.size()) {
                    std::memcpy(buf.data() + off, data, sz);
                }
            };
            put(o.type, &type, sizeof(int));
            float p3[3] = {pos.x, pos.y, pos.z};
            float c3[3] = {col.x, col.y, col.z};
            float d3[3] = {dir.x, dir.y, dir.z};
            put(o.position, p3, 12);
            put(o.color, c3, 12);
            put(o.direction, d3, 12);
            put(o.constant, &kc, 4);
            put(o.linear, &kl, 4);
            put(o.quadratic, &kq, 4);
            put(o.intensity, &intensity, 4);
        };

        // Spherical LightOrb coordinates (azim 0..360 deg, elev clamped 10..85 deg)
        const double az_rad = params.light_azim_deg * detail::kPi / 180.0;
        const double el_rad = (std::clamp)(params.light_elev_deg, 10.0, 85.0) * detail::kPi / 180.0;
        const float ce = static_cast<float>(std::cos(el_rad));
        const float se = static_cast<float>(std::sin(el_rad));
        const detail::Vec3 L_to_light = detail::v3_norm({
            ce * static_cast<float>(std::sin(az_rad)),
            -ce * static_cast<float>(std::cos(az_rad)),
            se
        });

        // Light 0: Interactive directional key light
        detail::Vec3 key_dir = detail::v3_norm(detail::v3_mul(L_to_light, -1.0f));
        write_light(0, 2, {0, 0, 0}, {1.0f, 0.98f, 0.95f}, key_dir, 1.0f, 0.0f, 0.0f, 0.34f);

        // Light 1: Interactive specular point light sweeping highlights across grooves
        detail::Vec3 spec_pos = detail::v3_mul(L_to_light, 3.2f);
        write_light(1, 1, spec_pos, {1.0f, 1.0f, 1.0f}, {0, 0, -1}, 1.0f, 0.0f, 0.0f, 0.62f);

        // Light 2: Subtle cool opposite fill light
        detail::Vec3 fill_pos = detail::v3_mul(detail::v3_norm({-L_to_light.x, -L_to_light.y, 0.55f}), 2.8f);
        write_light(2, 1, fill_pos, {0.88f, 0.93f, 1.0f}, {0, 0, -1}, 1.0f, 0.0f, 0.0f, 0.12f);

        // Terminator Light 3 (type = 0 stops Phong.uber loop)
        write_light(3, 0, {0, 0, 0}, {0, 0, 0}, {0, 0, -1}, 1, 0, 0, 0);

        gl_.glBindBuffer(GL_UNIFORM_BUFFER, ubo_lights_);
        gl_.glBufferSubData(GL_UNIFORM_BUFFER, 0, static_cast<detail::GLsizeiptr_t>(buf.size()), buf.data());
    }

    void bind_camera_uniforms_phong(const detail::Mat4& view, const detail::Mat4& proj, const detail::Vec3& cam, int w, int h) {
        const detail::Mat4 id = detail::Mat4::identity();
        gl_.glUniformMatrix4fv(u_phong_.view, 1, GL_FALSE, view.m);
        gl_.glUniformMatrix4fv(u_phong_.proj, 1, GL_FALSE, proj.m);
        if (u_phong_.viewport >= 0) gl_.glUniformMatrix4fv(u_phong_.viewport, 1, GL_FALSE, id.m);
        if (u_phong_.vp_dims >= 0) {
            float dims[2] = {static_cast<float>(w), static_cast<float>(h)};
            gl_.glUniform2fv(u_phong_.vp_dims, 1, dims);
        }
        gl_.glUniform3fv(u_phong_.cam_pos, 1, &cam.x);
        if (u_phong_.light_space >= 0) gl_.glUniformMatrix4fv(u_phong_.light_space, 1, GL_FALSE, id.m);
        if (u_phong_.shadow_map >= 0) gl_.glUniform1i(u_phong_.shadow_map, 0);
        if (u_phong_.use_front_cull >= 0) gl_.glUniform1i(u_phong_.use_front_cull, 0);
        if (u_phong_.entity_idx >= 0) gl_.glUniform1i(u_phong_.entity_idx, 1);
        if (u_phong_.entity_ver >= 0) gl_.glUniform1i(u_phong_.entity_ver, 1);
        if (u_phong_.entity_pri >= 0) gl_.glUniform1i(u_phong_.entity_pri, 1);
    }

    void bind_camera_uniforms_solid(const detail::Mat4& view, const detail::Mat4& proj, const detail::Vec3& cam, int w, int h) {
        const detail::Mat4 id = detail::Mat4::identity();
        gl_.glUniformMatrix4fv(u_solid_.view, 1, GL_FALSE, view.m);
        gl_.glUniformMatrix4fv(u_solid_.proj, 1, GL_FALSE, proj.m);
        if (u_solid_.viewport >= 0) gl_.glUniformMatrix4fv(u_solid_.viewport, 1, GL_FALSE, id.m);
        if (u_solid_.vp_dims >= 0) {
            float dims[2] = {static_cast<float>(w), static_cast<float>(h)};
            gl_.glUniform2fv(u_solid_.vp_dims, 1, dims);
        }
        if (u_solid_.cam_pos >= 0) gl_.glUniform3fv(u_solid_.cam_pos, 1, &cam.x);
        if (u_solid_.entity_idx >= 0) gl_.glUniform1i(u_solid_.entity_idx, 2);
        if (u_solid_.entity_ver >= 0) gl_.glUniform1i(u_solid_.entity_ver, 1);
        if (u_solid_.entity_pri >= 0) gl_.glUniform1i(u_solid_.entity_pri, 1);
    }

    bool render_rgba_locked(
        const Mre3DRenderParams& params,
        int vp_w,
        int vp_h,
        std::vector<uint8_t>& out_rgba_top_down,
        detail::Mat4& out_mvp,
        detail::Vec3& out_half_extents,
        float& out_z_top_box,
        float& out_z_base_bottom,
        double& out_z_min,
        double& out_z_span
    ) {
        if (!ensure_fbo_locked(vp_w, vp_h)) return false;

        uint64_t h = compute_mesh_hash(params);
        if (h != cached_hash_) {
            rebuild_surface_cache_locked(params);
        }

        out_half_extents = cached_half_extents_;
        out_z_top_box = cached_z_top_box_;
        out_z_base_bottom = cached_z_base_bottom_;
        out_z_min = cached_zmin_;
        out_z_span = cached_zspan_;

        const float hx = cached_half_extents_.x;
        const float hy = cached_half_extents_.y;
        const float hz = cached_half_extents_.z;

        // Camera orbit: benchmark_style rotates +90 deg (yaw+0.79) so groove runs front-to-back vertically
        const double az = params.benchmark_style ? (params.yaw_rad + 0.79) : params.yaw_rad;
        const double el = params.benchmark_style
            ? (std::clamp)(params.pitch_rad - 0.06, 0.10, 1.45)
            : (std::clamp)(params.pitch_rad, 0.08, 1.48);
        const double zoom = (std::clamp)(params.zoom, 0.35, 3.5);
        const float dist = static_cast<float>((params.benchmark_style ? 4.52 : 4.50) / zoom);
        const float sin_el = static_cast<float>(std::sin(el));
        const float cos_el = static_cast<float>(std::cos(el));
        const float sin_az = static_cast<float>(std::sin(az));
        const float cos_az = static_cast<float>(std::cos(az));

        detail::Vec3 target = {0.0f, 0.0f, hz * (params.benchmark_style ? 0.12f : 0.14f)};
        detail::Vec3 cam_pos = {
            target.x + dist * sin_el * sin_az,
            target.y - dist * sin_el * cos_az,
            target.z + dist * cos_el
        };
        if (std::abs(params.pan_x) > 1e-6 || std::abs(params.pan_y) > 1e-6) {
            const detail::Vec3 fwd = detail::v3_norm(detail::v3_sub(target, cam_pos));
            const detail::Vec3 cam_right = detail::v3_norm(detail::v3_cross(fwd, {0.0f, 0.0f, 1.0f}));
            const detail::Vec3 cam_up = detail::v3_cross(cam_right, fwd);
            const float pan_scale = static_cast<float>(1.6 / zoom);
            const float px_off = static_cast<float>(-params.pan_x) * pan_scale;
            const float py_off = static_cast<float>( params.pan_y) * pan_scale;
            const detail::Vec3 shift = detail::v3_add(detail::v3_mul(cam_right, px_off), detail::v3_mul(cam_up, py_off));
            target  = detail::v3_add(target, shift);
            cam_pos = detail::v3_add(cam_pos, shift);
        }

        detail::Mat4 model = detail::Mat4::identity();
        detail::Mat4 view = detail::Mat4::look_at(cam_pos, target, {0.0f, 0.0f, 1.0f});
        float aspect = static_cast<float>(vp_w) / static_cast<float>((std::max)(1, vp_h));
        const float half_h = dist * static_cast<float>(std::tan(18.0 * detail::kPi / 180.0));
        const float half_w = half_h * (std::max)(aspect, 1e-4f);
        detail::Mat4 proj = params.ortho_proj
            ? detail::Mat4::ortho(-half_w, half_w, -half_h, half_h, 0.1f, 30.0f)
            : detail::Mat4::perspective(static_cast<float>(36.0 * detail::kPi / 180.0), aspect, 0.1f, 30.0f);
        out_mvp = detail::Mat4::mul(proj, detail::Mat4::mul(view, model));

        update_dynamic_box_lines_locked(cam_pos);
        upload_lights_ubo_locked(cam_pos, params);

        gl_.glBindFramebuffer(GL_FRAMEBUFFER, msaa_fbo_);
        glViewport(0, 0, vp_w, vp_h);
        if (diag_.msaa_samples > 0) glEnable(GL_MULTISAMPLE);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glDisable(GL_CULL_FACE);

        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClearDepth(1.0);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // Preserve cleared alpha=1.0f across all geometry and blended passes for zero-loop BGRA memcpy readback
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);

        gl_.glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, dummy_shadow_tex_);

        // --- Pass 1: Phong solid base box ---
        gl_.glUseProgram(prog_phong_);
        bind_camera_uniforms_phong(view, proj, cam_pos, vp_w, vp_h);
        gl_.glUniformMatrix4fv(u_phong_.model, 1, GL_FALSE, model.m);
        gl_.glUniform1i(u_phong_.receive_shadows, 0);
        gl_.glUniform1i(u_phong_.use_lighting, 1);

        {
            const float box_amb[4] = {0.48f, 0.50f, 0.54f, 1.0f};
            const float box_dif[4] = {0.56f, 0.58f, 0.62f, 1.0f};
            const float box_spc[3] = {0.02f, 0.02f, 0.02f};
            gl_.glUniform4fv(u_phong_.ambient, 1, box_amb);
            gl_.glUniform4fv(u_phong_.diffuse, 1, box_dif);
            gl_.glUniform3fv(u_phong_.specular, 1, box_spc);
            gl_.glUniform1f(u_phong_.shininess, 4.0f);
            gl_.glUniform1i(u_phong_.use_vtx_colors, 0);

            gl_.glBindVertexArray(box_vao_);
            glDrawArrays(GL_TRIANGLES, 0, box_vertex_count_);
        }

        // --- Pass 2: Full nx*ny Surface Mesh + Vertical Perimeter Skirts using MRE Phong.uber ---
        const float surf_spc[3] = {
            params.benchmark_style ? 0.78f : mat_phong_.specular[0],
            params.benchmark_style ? 0.78f : mat_phong_.specular[1],
            params.benchmark_style ? 0.78f : mat_phong_.specular[2]
        };
        const float surf_shi = params.benchmark_style ? 115.0f : mat_phong_.shininess;
        gl_.glUniform4fv(u_phong_.ambient, 1, mat_phong_.ambient);
        gl_.glUniform4fv(u_phong_.diffuse, 1, mat_phong_.diffuse);
        gl_.glUniform3fv(u_phong_.specular, 1, surf_spc);
        gl_.glUniform1f(u_phong_.shininess, surf_shi);
        gl_.glUniform1i(u_phong_.use_vtx_colors, 1);

        if (params.wireframe) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        }
        if (surf_index_count_ > 0) {
            gl_.glBindVertexArray(surf_vao_);
            glDrawElements(GL_TRIANGLES, surf_index_count_, GL_UNSIGNED_INT, nullptr);
        }
        if (params.wireframe) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        if (!params.wireframe && skirt_index_count_ > 0) {
            gl_.glBindVertexArray(skirt_vao_);
            glDrawElements(GL_TRIANGLES, skirt_index_count_, GL_UNSIGNED_INT, nullptr);
        }

        if (cached_cutaway_3d_ && cutwall_index_count_ > 0) {
            const float cw_amb[4] = {0.70f, 0.72f, 0.76f, 1.0f};
            const float cw_dif[4] = {0.94f, 0.94f, 0.96f, 1.0f};
            const float cw_spc[3] = {0.14f, 0.14f, 0.14f};
            gl_.glUniform4fv(u_phong_.ambient, 1, cw_amb);
            gl_.glUniform4fv(u_phong_.diffuse, 1, cw_dif);
            gl_.glUniform3fv(u_phong_.specular, 1, cw_spc);
            gl_.glUniform1f(u_phong_.shininess, 18.0f);
            gl_.glUniform1i(u_phong_.use_vtx_colors, 1);
            if (params.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            gl_.glBindVertexArray(cutwall_vao_);
            glDrawElements(GL_TRIANGLES, cutwall_index_count_, GL_UNSIGNED_INT, nullptr);
            if (params.wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        // --- Pass 3: Bounding Box Edges & Subtle Back-Wall Grid via MRE SolidColor ---
        gl_.glUseProgram(prog_solid_);
        bind_camera_uniforms_solid(view, proj, cam_pos, vp_w, vp_h);
        gl_.glUniformMatrix4fv(u_solid_.model, 1, GL_FALSE, model.m);
        gl_.glUniform1i(u_solid_.use_vtx_colors, 1);
        glLineWidth(1.0f);
        gl_.glBindVertexArray(lines_vao_);
        glDrawArrays(GL_LINES, 0, lines_vertex_count_);

        if (cached_cutaway_3d_ && cutedge_vertex_count_ > 0) {
            gl_.glUniform1i(u_solid_.use_vtx_colors, 0);
            const float cyan_rgba[4] = {0.22f, 0.74f, 0.97f, 0.98f};
            gl_.glUniform4fv(u_solid_.color, 1, cyan_rgba);
            glLineWidth(2.8f);
            gl_.glBindVertexArray(cutedge_vao_);
            glDrawArrays(GL_LINES, 0, cutedge_vertex_count_);

            const float white_rgba[4] = {1.0f, 1.0f, 1.0f, 0.98f};
            gl_.glUniform4fv(u_solid_.color, 1, white_rgba);
            glLineWidth(1.2f);
            glDrawArrays(GL_LINES, 0, cutedge_vertex_count_);
            glLineWidth(1.0f);
        }

        // --- Pass 4: Translucent Profile-Cut Curtain + Crisp White Intersection + 3D Pin ---
        if (params.show_cut_curtain && !cached_cutaway_3d_) {
            constexpr int kCutSteps = 192;
            const float z_curtain_top = hz * 1.12f;
            std::vector<detail::MeshVertex> c_tris;
            std::vector<detail::MeshVertex> c_line;
            c_tris.reserve(static_cast<size_t>(kCutSteps) * 6u);
            c_line.reserve(static_cast<size_t>(kCutSteps + 1));

            auto eval_cut_pt = [&](double t, float& out_x, float& out_y, float& out_z) {
                double u = (std::clamp)(params.cut_x0 + (params.cut_x1 - params.cut_x0) * t, 0.0, 1.0);
                double v_param = (std::clamp)(params.cut_y0 + (params.cut_y1 - params.cut_y0) * t, 0.0, 1.0);
                double grid_v = params.benchmark_style ? (1.0 - v_param) : v_param;
                double zn = sample_bilinear_norm(params, u, grid_v, cached_zmin_, cached_zspan_, cached_is_flat_);
                out_x = static_cast<float>(-hx + 2.0 * hx * u);
                out_y = static_cast<float>(hy - 2.0 * hy * grid_v);
                out_z = static_cast<float>(zn * hz);
            };

            float px_prev = 0, py_prev = 0, pz_prev = 0;
            for (int i = 0; i <= kCutSteps; ++i) {
                double t = static_cast<double>(i) / kCutSteps;
                float px = 0, py = 0, pz = 0;
                eval_cut_pt(t, px, py, pz);
                c_line.push_back({px, py, pz + 0.0025f, 0, 0, 1, 1, 1, 1, 0, 0});
                if (i > 0) {
                    detail::MeshVertex b0{px_prev, py_prev, pz_prev, 0, 0, 1, 1, 1, 1, 0, 0};
                    detail::MeshVertex b1{px, py, pz, 0, 0, 1, 1, 1, 1, 0, 0};
                    detail::MeshVertex t1{px, py, z_curtain_top, 0, 0, 1, 1, 1, 1, 0, 0};
                    detail::MeshVertex t0{px_prev, py_prev, z_curtain_top, 0, 0, 1, 1, 1, 1, 0, 0};
                    c_tris.push_back(b0); c_tris.push_back(b1); c_tris.push_back(t1);
                    c_tris.push_back(b0); c_tris.push_back(t1); c_tris.push_back(t0);
                }
                px_prev = px; py_prev = py; pz_prev = pz;
            }

            // Translucent curtain ribbon
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);

            const float curtain_rgba[4] = {1.0f, 1.0f, 1.0f, 0.36f};
            gl_.glUniform4fv(u_solid_.color, 1, curtain_rgba);
            gl_.glUniform1i(u_solid_.use_vtx_colors, 0);
            gl_.glBindVertexArray(curtain_vao_);
            gl_.glBindBuffer(GL_ARRAY_BUFFER, curtain_vbo_);
            gl_.glBufferData(GL_ARRAY_BUFFER, static_cast<detail::GLsizeiptr_t>(c_tris.size() * sizeof(detail::MeshVertex)), c_tris.data(), GL_DYNAMIC_DRAW);
            glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(c_tris.size()));

            // Crisp white intersection curve along surface
            const float edge_rgba[4] = {1.0f, 1.0f, 1.0f, 0.96f};
            gl_.glUniform4fv(u_solid_.color, 1, edge_rgba);
            gl_.glBufferData(GL_ARRAY_BUFFER, static_cast<detail::GLsizeiptr_t>(c_line.size() * sizeof(detail::MeshVertex)), c_line.data(), GL_DYNAMIC_DRAW);
            glDrawArrays(GL_LINE_STRIP, 0, static_cast<GLsizei>(c_line.size()));

            // Subtle upper curtain rim
            std::vector<detail::MeshVertex> top_rim(2);
            top_rim[0] = c_line.front(); top_rim[0].pz = z_curtain_top;
            top_rim[1] = c_line.back();  top_rim[1].pz = z_curtain_top;
            const float top_rgba[4] = {1.0f, 1.0f, 1.0f, 0.55f};
            gl_.glUniform4fv(u_solid_.color, 1, top_rgba);
            gl_.glBufferData(GL_ARRAY_BUFFER, static_cast<detail::GLsizeiptr_t>(top_rim.size() * sizeof(detail::MeshVertex)), top_rim.data(), GL_DYNAMIC_DRAW);
            glDrawArrays(GL_LINES, 0, 2);

            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);

            // 3D lit white pin (sphere + vertical stem) at (cut_x0, cut_y0, h)
            float pin_x = 0, pin_y = 0, pin_z = 0;
            eval_cut_pt(0.0, pin_x, pin_y, pin_z);
            detail::Mat4 pin_model = detail::Mat4::translate({pin_x, pin_y, pin_z});

            gl_.glUseProgram(prog_phong_);
            bind_camera_uniforms_phong(view, proj, cam_pos, vp_w, vp_h);
            gl_.glUniformMatrix4fv(u_phong_.model, 1, GL_FALSE, pin_model.m);
            const float pin_amb[4] = {0.72f, 0.74f, 0.78f, 1.0f};
            const float pin_dif[4] = {0.95f, 0.96f, 0.98f, 1.0f};
            const float pin_spc[3] = {0.75f, 0.75f, 0.75f};
            gl_.glUniform4fv(u_phong_.ambient, 1, pin_amb);
            gl_.glUniform4fv(u_phong_.diffuse, 1, pin_dif);
            gl_.glUniform3fv(u_phong_.specular, 1, pin_spc);
            gl_.glUniform1f(u_phong_.shininess, 64.0f);
            gl_.glUniform1i(u_phong_.use_vtx_colors, 0);
            gl_.glUniform1i(u_phong_.use_lighting, 1);

            gl_.glBindVertexArray(pin_vao_);
            glDrawElements(GL_TRIANGLES, pin_index_count_, GL_UNSIGNED_INT, nullptr);
        }

        gl_.glBindVertexArray(0);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        // Resolve MSAA FBO into single-sample resolve FBO
        if (gl_.glBlitFramebuffer) {
            gl_.glBindFramebuffer(GL_READ_FRAMEBUFFER, msaa_fbo_);
            gl_.glBindFramebuffer(GL_DRAW_FRAMEBUFFER, resolve_fbo_);
            glReadBuffer(GL_COLOR_ATTACHMENT0);
            glDrawBuffer(GL_COLOR_ATTACHMENT0);
            gl_.glBlitFramebuffer(0, 0, vp_w, vp_h, 0, 0, vp_w, vp_h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        }

        gl_.glBindFramebuffer(GL_READ_FRAMEBUFFER, (gl_.glBlitFramebuffer ? resolve_fbo_ : msaa_fbo_));
        glReadBuffer(GL_COLOR_ATTACHMENT0);

        const size_t row_bytes = static_cast<size_t>(vp_w) * 4u;
        const size_t total_bytes = row_bytes * static_cast<size_t>(vp_h);
        if (raw_gl_buf_.size() < total_bytes) {
            raw_gl_buf_.resize(total_bytes);
        }
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, vp_w, vp_h, GL_BGRA_EXT, GL_UNSIGNED_BYTE, raw_gl_buf_.data());
        gl_.glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // Fast row-wise vertical flip via memcpy (BGRA layout matches GDI+ PixelFormat32bppARGB directly)
        out_rgba_top_down.resize(total_bytes);
        const bool alpha_ok = (total_bytes < 4u) || (raw_gl_buf_[3] == 255);
        for (int y = 0; y < vp_h; ++y) {
            const uint8_t* src_row = raw_gl_buf_.data() + static_cast<size_t>(vp_h - 1 - y) * row_bytes;
            uint8_t* dst_row = out_rgba_top_down.data() + static_cast<size_t>(y) * row_bytes;
            std::memcpy(dst_row, src_row, row_bytes);
            if (!alpha_ok) {
                for (int x = 0; x < vp_w; ++x) dst_row[static_cast<size_t>(x) * 4u + 3u] = 255;
            }
        }
        return true;
    }

    std::mutex mu_;
    bool init_attempted_ = false;
    Diagnostics diag_{};
    MreMediaArchive archive_;
    PhongMaterialParams mat_phong_{};
    HdrImage hdr_env_{};
    std::vector<uint8_t> raw_gl_buf_;

    HWND hwnd_ = nullptr;
    HDC hdc_ = nullptr;
    HGLRC hglrc_ = nullptr;
    detail::GlProcs gl_{};

    GLuint prog_phong_ = 0;
    GLuint prog_solid_ = 0;
    GLuint lights_block_idx_ = GL_INVALID_INDEX;
    detail::LightUboLayout lights_layout_{};
    GLuint ubo_lights_ = 0;
    GLuint dummy_shadow_tex_ = 0;

    struct {
        GLint model = -1, light_space = -1, view = -1, proj = -1, viewport = -1, vp_dims = -1, cam_pos = -1;
        GLint ambient = -1, diffuse = -1, specular = -1, shininess = -1;
        GLint receive_shadows = -1, use_vtx_colors = -1, use_lighting = -1, use_front_cull = -1;
        GLint shadow_map = -1, entity_idx = -1, entity_ver = -1, entity_pri = -1;
    } u_phong_;

    struct {
        GLint model = -1, view = -1, proj = -1, viewport = -1, vp_dims = -1, cam_pos = -1;
        GLint color = -1, use_vtx_colors = -1, entity_idx = -1, entity_ver = -1, entity_pri = -1;
    } u_solid_;

    GLuint msaa_fbo_ = 0, resolve_fbo_ = 0;
    GLuint msaa_color_rbo_ = 0, msaa_pick_rbo_ = 0, msaa_depth_rbo_ = 0, resolve_color_rbo_ = 0;
    int fbo_w_ = 0, fbo_h_ = 0;

    GLuint surf_vao_ = 0, surf_vbo_ = 0, surf_ebo_ = 0;
    GLsizei surf_index_count_ = 0;
    GLuint skirt_vao_ = 0, skirt_vbo_ = 0, skirt_ebo_ = 0;
    GLsizei skirt_index_count_ = 0;
    GLuint box_vao_ = 0, box_vbo_ = 0, box_ebo_ = 0;
    GLsizei box_vertex_count_ = 0;
    GLuint lines_vao_ = 0, lines_vbo_ = 0, lines_ebo_ = 0;
    GLsizei lines_vertex_count_ = 0;
    GLuint curtain_vao_ = 0, curtain_vbo_ = 0, curtain_ebo_ = 0;
    GLuint pin_vao_ = 0, pin_vbo_ = 0, pin_ebo_ = 0;
    GLsizei pin_index_count_ = 0;
    GLuint cutwall_vao_ = 0, cutwall_vbo_ = 0, cutwall_ebo_ = 0;
    GLsizei cutwall_index_count_ = 0;
    GLuint cutedge_vao_ = 0, cutedge_vbo_ = 0, cutedge_ebo_ = 0;
    GLsizei cutedge_vertex_count_ = 0;

    uint64_t cached_hash_ = 0;
    detail::Vec3 cached_half_extents_{1.0f, 1.0f, 0.3f};
    float cached_z_top_box_ = 0.32f;
    float cached_z_base_bottom_ = -0.105f;
    double cached_zmin_ = 0.0;
    double cached_zspan_ = 1.0;
    bool cached_is_flat_ = false;
    bool cached_cutaway_3d_ = false;
    int cached_cutaway_mode_ = 0; // 0:-Y, 1:+X, 2:+Y, 3:-X
    float cached_cut_pos_ = 0.0f;
    bool cached_has_nmp_ = false;
};

// ============================================================================
// 5. GDI+ Integration, Outer-Edge Graduations, Colorbar & Headless Self-Test
// ============================================================================

namespace detail {

inline double nice_step(double range, int target_ticks) {
    if (range <= 0.0) return 1.0;
    double raw = range / (std::max)(1, target_ticks);
    double mag = std::pow(10.0, std::floor(std::log10(raw)));
    double norm = raw / mag;
    double nice = 1.0;
    if (norm >= 7.5) nice = 10.0;
    else if (norm >= 3.5) nice = 5.0;
    else if (norm >= 1.5) nice = 2.0;
    return nice * mag;
}

inline std::wstring fmt_tick_num(double v, double step) {
    if (!std::isfinite(v)) return L"0";
    const double s = std::abs(step);
    if (std::abs(v) <= (std::max)(1e-12, s * 1e-6)) return L"0";
    wchar_t buf[48]{};
    if (std::abs(v) >= 1e6) {
        std::swprintf(buf, 48, L"%.2e", v);
    } else if (s >= 1.0 && std::abs(v - std::round(v)) < 1e-6) {
        std::swprintf(buf, 48, L"%lld", static_cast<long long>(std::llround(v)));
    } else if (s >= 0.1) {
        std::swprintf(buf, 48, L"%.1f", v);
    } else if (s >= 0.01) {
        std::swprintf(buf, 48, L"%.2f", v);
    } else {
        std::swprintf(buf, 48, L"%.3f", v);
    }
    return buf;
}

struct DrawnLbl {
    float cx = 0.0f;
    float cy = 0.0f;
    float hw = 0.0f;
    bool is_zero = false;
};

inline void draw_axis_graduations(
    Gdiplus::Graphics& g,
    const detail::Mat4& mvp,
    float vp_x, float vp_y, float vp_w, float vp_h,
    detail::Vec3 p0, detail::Vec3 p1,
    detail::Vec3 center_ref,
    double phys_len_um,
    bool draw_unit_label,
    bool is_1d_x_axis = false,
    bool avoid_light_orb = false,
    const uint8_t* bgra_pixels = nullptr,
    int pix_w = 0,
    int pix_h = 0,
    std::vector<DrawnLbl>* shared_drawn_ptr = nullptr,
    int axis_tick_target = 0,
    bool skip_terrain_scan = false,
    const wchar_t* unit_override = nullptr,
    bool unit_at_mid = false
) {
    if (!std::isfinite(phys_len_um) || phys_len_um <= 0.0) return;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0, cx = 0, cy = 0;
    if (!mvp.project(p0, vp_x, vp_y, vp_w, vp_h, x0, y0)) return;
    if (!mvp.project(p1, vp_x, vp_y, vp_w, vp_h, x1, y1)) return;
    if (!mvp.project(center_ref, vp_x, vp_y, vp_w, vp_h, cx, cy)) return;

    float ex = x1 - x0, ey = y1 - y0;
    float elen = std::hypot(ex, ey);
    if (elen < 12.0f) return;

    // Outward 2D normal pointing away from projected surface center
    float nx = -ey / elen, ny = ex / elen;
    float mid_x = 0.5f * (x0 + x1), mid_y = 0.5f * (y0 + y1);
    if (nx * (mid_x - cx) + ny * (mid_y - cy) < 0.0f) {
        nx = -nx;
        ny = -ny;
    }
    if (is_1d_x_axis && ny < 0.0f) {
        nx = -nx;
        ny = -ny;
    }

    const bool auto_mm = (unit_override == nullptr) && (phys_len_um >= 2000.0);
    const double disp_len = auto_mm ? (phys_len_um * 0.001) : phys_len_um;
    const wchar_t* unit_txt = unit_override ? unit_override : (auto_mm ? L"mm" : L"µm");

    Gdiplus::Pen p_axis(Gdiplus::Color(255, 40, 44, 52), 1.0f);
    Gdiplus::SolidBrush br_txt(Gdiplus::Color(255, 22, 26, 32));
    const Gdiplus::Font& f_lbl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::SegoeUI, 8.5f, Gdiplus::FontStyleRegular);
    Gdiplus::StringFormat sf_c;
    sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);

    const int max_ticks = (axis_tick_target > 0) ? (std::clamp)(axis_tick_target, 2, 8) : 4;
    double step = nice_step(disp_len, (axis_tick_target > 0) ? (max_ticks - 1) : 3);
    if (axis_tick_target <= 0 && !is_1d_x_axis && disp_len > 350.0 && disp_len < 700.0) step = 200.0;
    auto next_nice_step = [](double s) -> double {
        if (s <= 0.0 || !std::isfinite(s)) return 1.0;
        const double mag = std::pow(10.0, std::floor(std::log10(s * 1.0001)));
        const double norm = s / mag;
        if (norm < 1.5) return 2.0 * mag;
        if (norm < 3.5) return 5.0 * mag;
        return 10.0 * mag;
    };
    for (int iter = 0; iter < 8; ++iter) {
        const int tick_cnt = static_cast<int>(std::floor((disp_len + step * 0.02) / (std::max)(step, 1e-12))) + 1;
        if (tick_cnt <= max_ticks) break;
        step = next_nice_step(step);
    }
    if (!std::isfinite(step) || step <= 1e-12) step = (std::max)(1e-9, disp_len);
    const double minor = (std::max)(disp_len / 200.0, step * 0.25);

    auto is_terrain_px = [&](int px, int py) -> bool {
        if (!bgra_pixels || px < 0 || px >= pix_w || py < 0 || py >= pix_h) return false;
        const size_t off = (static_cast<size_t>(py) * static_cast<size_t>(pix_w) + static_cast<size_t>(px)) * 4u;
        return (bgra_pixels[off + 2] < 250 || bgra_pixels[off + 1] < 250 || bgra_pixels[off + 0] < 250);
    };
    auto tick_hits_terrain = [&](float tx0, float ty0, float tlen) -> bool {
        if (!bgra_pixels || pix_w <= 0 || pix_h <= 0) return false;
        for (int s = 0; s <= 6; ++s) {
            const float frac = static_cast<float>(s) / 6.0f;
            const float pxf = (tx0 + nx * tlen * frac) - vp_x;
            const float pyf = (ty0 + ny * tlen * frac) - vp_y;
            const int x_lo = (std::max)(0, static_cast<int>(std::floor(pxf - 0.75f)));
            const int x_hi = (std::min)(pix_w - 1, static_cast<int>(std::ceil(pxf + 0.75f)));
            const int y_lo = (std::max)(0, static_cast<int>(std::floor(pyf - 0.75f)));
            const int y_hi = (std::min)(pix_h - 1, static_cast<int>(std::ceil(pyf + 0.75f)));
            for (int py = y_lo; py <= y_hi; ++py) {
                for (int px = x_lo; px <= x_hi; ++px) {
                    if (is_terrain_px(px, py)) return true;
                }
            }
        }
        return false;
    };
    auto rect_hits_terrain = [&](float cx_p, float cy_p, float hw_p, float hh_p) -> bool {
        if (!bgra_pixels || pix_w <= 0 || pix_h <= 0) return false;
        const int x_lo = (std::max)(0, static_cast<int>(std::floor(cx_p - hw_p - vp_x)));
        const int x_hi = (std::min)(pix_w - 1, static_cast<int>(std::ceil(cx_p + hw_p - vp_x)));
        const int y_lo = (std::max)(0, static_cast<int>(std::floor(cy_p - hh_p - vp_y)));
        const int y_hi = (std::min)(pix_h - 1, static_cast<int>(std::ceil(cy_p + hh_p - vp_y)));
        for (int py = y_lo; py <= y_hi; ++py) {
            for (int px = x_lo; px <= x_hi; ++px) {
                if (is_terrain_px(px, py)) return true;
            }
        }
        return false;
    };

    // Minor & major ticks (stepping outward 1.5px if overlapping non-white 3D terrain)
    int minor_guard = 0;
    for (double v = 0.0; v <= disp_len + minor * 0.1 && minor_guard < 205; v += minor, ++minor_guard) {
        float t = static_cast<float>((std::min)(1.0, v / disp_len));
        detail::Vec3 pw = detail::v3_add(p0, detail::v3_mul(detail::v3_sub(p1, p0), t));
        float sx = 0, sy = 0;
        if (!mvp.project(pw, vp_x, vp_y, vp_w, vp_h, sx, sy)) continue;
        bool is_major = std::abs(std::fmod(v + step * 0.001, step)) < step * 0.02;
        float tlen = is_major ? 6.0f : 3.0f;
        float tsx = sx, tsy = sy;
        if (!skip_terrain_scan) {
            for (int st = 0; st < 40; ++st) {
                if (!tick_hits_terrain(tsx, tsy, tlen)) break;
                tsx += nx * 1.5f;
                tsy += ny * 1.5f;
                if (tsx < vp_x + 1.0f || tsx > vp_x + vp_w - 1.0f || tsy < vp_y + 1.0f || tsy > vp_y + vp_h - 1.0f) break;
            }
        }
        g.DrawLine(&p_axis, tsx, tsy, tsx + nx * tlen, tsy + ny * tlen);
    }

    // Major tick labels (clamped within safe viewport & LightOrb-free bounds, 0px terrain overlap)
    const float orb_pad = (is_1d_x_axis && avoid_light_orb) ? 12.0f : 0.0f;
    const double safe_left = static_cast<double>(vp_x + 16.0f);
    const double safe_right = static_cast<double>(vp_x + vp_w - (avoid_light_orb ? (72.0f + orb_pad) : 16.0f));
    const double min_x = (std::min)(safe_left, safe_right);
    const double max_x = (std::max)(safe_left, safe_right);
    const double min_y = static_cast<double>(vp_y + 10.0f);
    const double max_y = static_cast<double>(vp_y + vp_h - 10.0f);

    const Gdiplus::RectF orb_guard_rc(
        vp_x + vp_w - (68.0f + orb_pad), vp_y + vp_h - 64.0f, 68.0f + orb_pad, 64.0f
    );
    const Gdiplus::RectF top_right_orb_guard(
        vp_x + vp_w - 68.0f, vp_y, 68.0f, 28.0f
    );

    std::vector<DrawnLbl> local_drawn;
    std::vector<DrawnLbl>& drawn = shared_drawn_ptr ? *shared_drawn_ptr : local_drawn;
    auto overlaps_any = [&](float cx_p, float cy_p, float hw_p) -> bool {
        if (avoid_light_orb) {
            Gdiplus::RectF lrc(cx_p - hw_p, cy_p - 8.5f, hw_p * 2.0f, 17.0f);
            if (lrc.IntersectsWith(orb_guard_rc) || lrc.IntersectsWith(top_right_orb_guard)) return true;
        }
        for (const auto& d : drawn) {
            const float dx = cx_p - d.cx;
            const float dy = cy_p - d.cy;
            if (std::abs(dx) < (hw_p + d.hw + 8.0f) && std::abs(dy) < 18.0f) return true;
            if ((dx * dx + dy * dy) < (24.0f * 24.0f)) return true;
        }
        return false;
    };

    const float tick_off_x = is_1d_x_axis ? 36.0f : 23.0f;
    const float tick_off_y = is_1d_x_axis ? 36.0f : 22.0f;
    int major_guard = 0;
    for (double v = 0.0; v <= disp_len + step * 0.02 && major_guard < 32; v += step, ++major_guard) {
        float t = static_cast<float>((std::min)(1.0, v / disp_len));
        detail::Vec3 pw = detail::v3_add(p0, detail::v3_mul(detail::v3_sub(p1, p0), t));
        float sx = 0, sy = 0;
        if (!mvp.project(pw, vp_x, vp_y, vp_w, vp_h, sx, sy)) continue;
        std::wstring txt = fmt_tick_num(v, step);
        const bool is_zero_lbl = (txt == L"0");
        Gdiplus::RectF meas{};
        g.MeasureString(txt.c_str(), -1, &f_lbl, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &meas);
        float hw = (std::max)(11.0f, meas.Width * 0.5f + 2.0f);
        double lx_lo = (std::max)(min_x, static_cast<double>(vp_x + hw + 3.0f));
        double lx_hi = (std::min)(max_x, static_cast<double>(vp_x + vp_w - hw - (avoid_light_orb ? (68.0f + orb_pad) : 3.0f)));
        if (lx_lo > lx_hi) { lx_lo = min_x; lx_hi = max_x; }
        auto clamp_pos = [&](double rx, double ry, float& ox, float& oy) {
            ox = static_cast<float>((std::clamp)(rx, lx_lo, lx_hi));
            oy = static_cast<float>((std::clamp)(ry, min_y, max_y));
        };

        float flx = 0.0f, fly = 0.0f;
        clamp_pos(sx + nx * tick_off_x, sy + ny * tick_off_y, flx, fly);

        // Deduplicate shared "0" near the joint corner
        if (is_zero_lbl) {
            bool dup_zero = false;
            for (const auto& d : drawn) {
                if (d.is_zero && std::abs(flx - d.cx) < (hw + d.hw + 16.0f) && std::abs(fly - d.cy) < 28.0f) {
                    dup_zero = true;
                    break;
                }
            }
            if (dup_zero) continue;
        }

        // Stagger by +14px along outward normal if colliding with existing label
        if (overlaps_any(flx, fly, hw)) {
            for (int sg = 1; sg <= 2; ++sg) {
                float cand_x = 0.0f, cand_y = 0.0f;
                clamp_pos(
                    static_cast<double>(flx) + nx * 14.0f * sg,
                    static_cast<double>(fly) + ny * 14.0f * sg,
                    cand_x, cand_y
                );
                if (!overlaps_any(cand_x, cand_y, hw)) {
                    flx = cand_x;
                    fly = cand_y;
                    break;
                }
            }
        }

        if (!skip_terrain_scan) {
            // Step outward 1.75px along (nx, ny) until 0 non-white terrain pixels overlap label bbox
            for (int st = 0; st < 48; ++st) {
                if (!rect_hits_terrain(flx, fly, hw + 2.0f, 9.5f) && !overlaps_any(flx, fly, hw)) break;
                float cand_x = 0.0f, cand_y = 0.0f;
                clamp_pos(static_cast<double>(flx) + nx * 1.75f, static_cast<double>(fly) + ny * 1.75f, cand_x, cand_y);
                if (std::abs(cand_x - flx) < 0.05f && std::abs(cand_y - fly) < 0.05f) break;
                flx = cand_x;
                fly = cand_y;
            }
        }
        if (overlaps_any(flx, fly, hw) || (!skip_terrain_scan && rect_hits_terrain(flx, fly, hw + 2.0f, 9.5f))) continue;
        drawn.push_back({flx, fly, hw, is_zero_lbl});
        g.DrawString(txt.c_str(), -1, &f_lbl, Gdiplus::RectF(flx - hw - 4.0f, fly - 10.0f, (hw + 4.0f) * 2.0f, 20.0f), &sf_c, &br_txt);
    }

    if (draw_unit_label) {
        const float cand_ts[4] = {
            unit_at_mid ? 0.50f : (is_1d_x_axis ? 0.13f : 0.30f),
            unit_at_mid ? 0.34f : (is_1d_x_axis ? 0.28f : 0.38f),
            unit_at_mid ? 0.66f : (is_1d_x_axis ? 0.38f : 0.46f),
            0.25f
        };
        Gdiplus::RectF umeas{};
        g.MeasureString(unit_txt, -1, &f_lbl, Gdiplus::PointF(0.0f, 0.0f), &sf_c, &umeas);
        const float hw = (std::max)(11.0f, umeas.Width * 0.5f + 2.0f);
        double lx_lo = (std::max)(min_x, static_cast<double>(vp_x + hw + 3.0f));
        double lx_hi = (std::min)(max_x, static_cast<double>(vp_x + vp_w - hw - (avoid_light_orb ? (68.0f + orb_pad) : 3.0f)));
        if (lx_lo > lx_hi) { lx_lo = min_x; lx_hi = max_x; }
        const float ux_off = is_1d_x_axis ? 36.0f : (unit_at_mid ? (tick_off_x + 17.0f) : 44.0f);
        const float uy_off = is_1d_x_axis ? 36.0f : (unit_at_mid ? (tick_off_y + 15.0f) : 42.0f);

        for (int ci = 0; ci < 4; ++ci) {
            detail::Vec3 pw = detail::v3_add(p0, detail::v3_mul(detail::v3_sub(p1, p0), cand_ts[ci]));
            float sx = 0, sy = 0;
            if (!mvp.project(pw, vp_x, vp_y, vp_w, vp_h, sx, sy)) continue;
            float flx = static_cast<float>((std::clamp)(static_cast<double>(sx + nx * ux_off), lx_lo, lx_hi));
            float fly = static_cast<float>((std::clamp)(static_cast<double>(sy + ny * uy_off), min_y, max_y));
            if (overlaps_any(flx, fly, hw) && is_1d_x_axis) {
                flx = static_cast<float>((std::clamp)(static_cast<double>(sx + nx * 50.0f), lx_lo, lx_hi));
                fly = static_cast<float>((std::clamp)(static_cast<double>(sy + ny * 48.0f), min_y, max_y));
            }
            if (!skip_terrain_scan) {
                for (int st = 0; st < 48; ++st) {
                    if (!rect_hits_terrain(flx, fly, hw + 2.0f, 9.5f) && !overlaps_any(flx, fly, hw)) break;
                    float cx2 = static_cast<float>((std::clamp)(static_cast<double>(flx) + nx * 1.75f, lx_lo, lx_hi));
                    float cy2 = static_cast<float>((std::clamp)(static_cast<double>(fly) + ny * 1.75f, min_y, max_y));
                    if (std::abs(cx2 - flx) < 0.05f && std::abs(cy2 - fly) < 0.05f) break;
                    flx = cx2;
                    fly = cy2;
                }
            }
            if (!overlaps_any(flx, fly, hw) && (skip_terrain_scan || !rect_hits_terrain(flx, fly, hw + 2.0f, 9.5f))) {
                drawn.push_back({flx, fly, hw, false});
                g.DrawString(unit_txt, -1, &f_lbl, Gdiplus::RectF(flx - hw - 4.0f, fly - 10.0f, (hw + 4.0f) * 2.0f, 20.0f), &sf_c, &br_txt);
                break;
            }
        }
    }
}

inline void draw_light_orb_widget(
    Gdiplus::Graphics& g,
    const Gdiplus::RectF& gl_rc,
    double light_azim_deg,
    double light_elev_deg,
    Gdiplus::RectF* out_light_orb_rc
) {
    const float R = 17.0f;
    const float raw_ox = gl_rc.GetRight() - R - 16.0f;
    const float ox = (std::clamp)(raw_ox, gl_rc.X + 34.0f, gl_rc.GetRight() - 34.0f);
    const float oy = gl_rc.GetBottom() - R - 24.0f;

    if (out_light_orb_rc) {
        *out_light_orb_rc = Gdiplus::RectF(ox - 32.0f, oy - R - 6.0f, 64.0f, R * 2.0f + 24.0f);
    }

    // Subtle soft shadow
    Gdiplus::SolidBrush br_sh(Gdiplus::Color(48, 8, 22, 34));
    g.FillEllipse(&br_sh, ox - R + 2.0f, oy - R + 2.5f, R * 2.0f, R * 2.0f);

    // 3D radial steel/cyan sphere fill
    Gdiplus::GraphicsPath gp;
    gp.AddEllipse(ox - R, oy - R, R * 2.0f, R * 2.0f);
    Gdiplus::PathGradientBrush pgb(&gp);

    double az_rad = light_azim_deg * detail::kPi / 180.0;
    double el_rad = (std::clamp)(light_elev_deg, 10.0, 85.0) * detail::kPi / 180.0;
    float dx_s = static_cast<float>(std::sin(az_rad) * std::cos(el_rad));
    float dy_s = static_cast<float>(-std::sin(el_rad) * 0.72 - std::cos(az_rad) * std::cos(el_rad) * 0.28);
    float spot_x = ox + dx_s * R * 0.62f;
    float spot_y = oy + dy_s * R * 0.62f;

    pgb.SetCenterPoint(Gdiplus::PointF(spot_x, spot_y));
    pgb.SetCenterColor(Gdiplus::Color(245, 92, 198, 232));
    Gdiplus::Color surround_col(245, 16, 44, 64);
    int scount = 1;
    pgb.SetSurroundColors(&surround_col, &scount);
    g.FillPath(&pgb, &gp);

    // Latitude / longitude wireframe arcs
    Gdiplus::Pen p_grid(Gdiplus::Color(95, 175, 220, 240), 0.85f);
    g.DrawEllipse(&p_grid, ox - R, oy - R * 0.42f, R * 2.0f, R * 0.84f);
    g.DrawEllipse(&p_grid, ox - R * 0.42f, oy - R, R * 0.84f, R * 2.0f);

    // Crisp glowing outer rim
    Gdiplus::Pen p_rim(Gdiplus::Color(225, 62, 175, 215), 1.25f);
    g.DrawEllipse(&p_rim, ox - R, oy - R, R * 2.0f, R * 2.0f);

    // Directional vector arrow + bright specular spot
    float tip_x = ox + dx_s * R * 0.86f;
    float tip_y = oy + dy_s * R * 0.86f;
    Gdiplus::Pen p_dir(Gdiplus::Color(235, 255, 236, 155), 1.4f);
    g.DrawLine(&p_dir, ox, oy, tip_x, tip_y);

    Gdiplus::SolidBrush br_spot(Gdiplus::Color(255, 255, 250, 210));
    g.FillEllipse(&br_spot, spot_x - 3.2f, spot_y - 3.2f, 6.4f, 6.4f);
    Gdiplus::SolidBrush br_ctr(Gdiplus::Color(220, 210, 240, 255));
    g.FillEllipse(&br_ctr, ox - 1.6f, oy - 1.6f, 3.2f, 3.2f);

    // Compact angle badge below orb rim
    int az_i = static_cast<int>(std::llround(std::fmod(std::fmod(light_azim_deg, 360.0) + 360.0, 360.0)));
    wchar_t badge[32]{};
    std::swprintf(badge, 32, m11::i18n::IsEnglish() ? L"Light %d°" : L"光 %d°", az_i);
    const Gdiplus::Font& f_badge = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, 6.8f, Gdiplus::FontStyleBold);
    Gdiplus::SolidBrush br_badge_bg(Gdiplus::Color(205, 13, 36, 54));
    Gdiplus::SolidBrush br_badge_fg(Gdiplus::Color(255, 224, 244, 255));
    Gdiplus::RectF brc(ox - 32.0f, oy + R + 2.0f, 64.0f, 13.5f);
    g.FillRectangle(&br_badge_bg, brc);
    Gdiplus::StringFormat sf_c;
    sf_c.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_c.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
    g.DrawString(badge, -1, &f_badge, brc, &sf_c, &br_badge_fg);
}

inline void draw_right_colorbar(
    Gdiplus::Graphics& g,
    const Gdiplus::RectF& rc,
    double z_min_um,
    double z_span_um,
    const Mre3DRenderParams& ep,
    Gdiplus::RectF* out_bar_rc
) {
    if (out_bar_rc) *out_bar_rc = Gdiplus::RectF(0.0f, 0.0f, 0.0f, 0.0f);
    if (rc.Width < 36.0f || rc.Height < 60.0f) return;

    const float bar_w = 14.0f;
    const float bar_x = rc.X + 14.0f;
    const float bar_y = rc.Y + 24.0f;
    const float bar_h = (std::max)(36.0f, rc.Height - 40.0f);
    if (out_bar_rc) *out_bar_rc = Gdiplus::RectF(bar_x, bar_y, bar_w, bar_h);

    m11::lut::InteractiveColorbarState cb_local;
    if (ep.colorbar_state) {
        cb_local = *ep.colorbar_state;
    } else {
        cb_local.reset_for_palette(ep.palette_idx);
    }
    cb_local.ensure_synced_palette(ep.palette_idx);

    std::array<uint32_t, 256> lut256{};
    if (ep.custom_lut256 != nullptr) {
        std::memcpy(lut256.data(), ep.custom_lut256, 256u * sizeof(uint32_t));
    } else {
        m11::lut::BuildLut256(cb_local, ep.palette_idx, ep.pal_invert, lut256);
    }

    const bool custom_zr =
        ep.use_custom_z_range &&
        std::isfinite(ep.custom_z_min_um) &&
        std::isfinite(ep.custom_z_max_um) &&
        ((ep.custom_z_max_um - ep.custom_z_min_um) > 1e-12);
    const double unit_scale = ep.display_z_in_nm ? 1000.0 : 1.0;
    const double label_base = (ep.auto_robust_lut || custom_zr) ? z_min_um : 0.0;
    const double* hist_z_ptr = ep.z_data;
    size_t hist_z_cnt = static_cast<size_t>(ep.nx) * static_cast<size_t>(ep.ny);
    std::vector<double> nm_hist_buf;
    if (ep.display_z_in_nm && ep.show_colorbar_hist && ep.z_data != nullptr && hist_z_cnt >= 4u) {
        const size_t stride = (hist_z_cnt > 16384u) ? (hist_z_cnt / 16384u) : 1u;
        nm_hist_buf.reserve((std::min)(hist_z_cnt, size_t(16385)));
        for (size_t i = 0; i < hist_z_cnt; i += stride) {
            const double v = ep.z_data[i];
            nm_hist_buf.push_back(std::isfinite(v) ? (v * 1000.0) : v);
        }
        hist_z_ptr = nm_hist_buf.data();
        hist_z_cnt = nm_hist_buf.size();
    }
    m11::lut::DrawInteractiveColorbar(
        g, bar_x, bar_y, bar_w, bar_h, rc.GetRight(),
        z_min_um * unit_scale, z_span_um * unit_scale, label_base * unit_scale,
        ep.palette_idx, ep.pal_invert, ep.auto_robust_lut,
        cb_local, lut256,
        hist_z_ptr, hist_z_cnt,
        ep.show_colorbar_hist, ep.hovered_cb_handle
    );
    if (ep.display_z_in_nm) {
        const float right_span_w = (std::max)(24.0f, rc.GetRight() - (bar_x + bar_w) - 2.0f);
        Gdiplus::RectF unit_rc(bar_x + bar_w + 3.0f, bar_y - 22.0f, right_span_w + 1.0f, 18.0f);
        Gdiplus::SolidBrush br_white(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&br_white, unit_rc);
        const Gdiplus::Font& f_lbl = m11::font_pool::GetCachedFont(m11::font_pool::FamilyId::YaHei, 8.5f, Gdiplus::FontStyleRegular);
        Gdiplus::SolidBrush br_ink(Gdiplus::Color(255, 22, 26, 32));
        Gdiplus::StringFormat sf_l;
        sf_l.SetAlignment(Gdiplus::StringAlignmentNear);
        sf_l.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        g.DrawString(L"nm", -1, &f_lbl, Gdiplus::RectF(bar_x + bar_w + 4.0f, bar_y - 21.0f, right_span_w, 16.0f), &sf_l, &br_ink);
    }
}

} // namespace detail

inline bool RenderToGdiPlus(
    Gdiplus::Graphics& g,
    const Gdiplus::RectF& targetRc,
    const Mre3DRenderParams& params,
    Gdiplus::RectF* out_light_orb_rc = nullptr,
    Gdiplus::RectF* out_colorbar_bar_rc = nullptr
) {
    if (out_light_orb_rc) *out_light_orb_rc = Gdiplus::RectF(0.0f, 0.0f, 0.0f, 0.0f);
    if (out_colorbar_bar_rc) *out_colorbar_bar_rc = Gdiplus::RectF(0.0f, 0.0f, 0.0f, 0.0f);
    if (targetRc.Width < 16.0f || targetRc.Height < 16.0f) return false;
    if (!params.z_data || params.nx <= 1 || params.ny <= 0) return false;

    detail::NormalizedGridView norm(params);
    Mre3DRenderParams& ep = norm.eff;
    std::array<uint32_t, 256> auto_lut{};
    if (ep.custom_lut256 == nullptr && ep.colorbar_state != nullptr && ep.colorbar_state->custom_active) {
        m11::lut::BuildLut256(*ep.colorbar_state, ep.palette_idx, ep.pal_invert, auto_lut);
        ep.custom_lut256 = auto_lut.data();
    }

    const Gdiplus::GraphicsState gstate = g.Save();
    g.SetClip(targetRc);

    Gdiplus::SolidBrush br_bg(Gdiplus::Color(255, 255, 255, 255));
    g.FillRectangle(&br_bg, targetRc);

    const bool show_cb = ep.draw_colorbar && (targetRc.Width >= 220.0f) && (targetRc.Height >= 110.0f);
    const float cb_w = show_cb ? 78.0f : 0.0f;
    const float gl_w_f = (std::max)(16.0f, targetRc.Width - cb_w);
    const float gl_h_f = (std::max)(16.0f, targetRc.Height);
    const int gl_w = (std::clamp)(static_cast<int>(std::lround(gl_w_f)), 16, 4096);
    const int gl_h = (std::clamp)(static_cast<int>(std::lround(gl_h_f)), 16, 4096);

    thread_local std::vector<uint8_t> pixels;
    detail::Mat4 mvp{};
    detail::Vec3 half_ext{};
    float z_top_box = 0.3f, z_base_bot = -0.1f;
    double z_min = 0.0, z_span = 1.0;

    if (!MreGlRenderer::instance().render_rgba(
            ep, gl_w, gl_h, pixels, mvp,
            half_ext, z_top_box, z_base_bot, z_min, z_span)) {
        g.Restore(gstate);
        return false;
    }

    Gdiplus::Bitmap bmp(gl_w, gl_h, PixelFormat32bppARGB);
    Gdiplus::BitmapData bd{};
    Gdiplus::Rect lock_rc(0, 0, gl_w, gl_h);
    if (bmp.LockBits(&lock_rc, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
        const size_t row_bytes = static_cast<size_t>(gl_w) * 4u;
        for (int y = 0; y < gl_h; ++y) {
            std::memcpy(
                static_cast<uint8_t*>(bd.Scan0) + static_cast<size_t>(y) * static_cast<size_t>(bd.Stride),
                pixels.data() + static_cast<size_t>(y) * row_bytes,
                row_bytes
            );
        }
        bmp.UnlockBits(&bd);
    }

    g.SetInterpolationMode(Gdiplus::InterpolationModeBilinear);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    g.DrawImage(&bmp, targetRc.X, targetRc.Y, gl_w_f, gl_h_f);

    // Overlay crisp outer-edge perspective graduations via exact MVP projection
    // Works for ALL 3D views & ALL 0..360 deg rotations when draw_outer_axes is true
    const bool orb_on = ep.show_light_orb && !ep.for_export && gl_w >= 140 && gl_h >= 110;
    if (ep.draw_outer_axes && gl_w >= 120 && gl_h >= 100) {
        const double lx = (std::max)(1e-6, static_cast<double>(ep.nx - 1) * (std::max)(1e-6, ep.dx_um));
        const double ly = (std::max)(1e-6, static_cast<double>(ep.ny - 1) * (std::max)(1e-6, ep.dy_um));
        const float z_mid = 0.5f * (z_top_box + z_base_bot);
        const detail::Vec3 center_ref{0.0f, 0.0f, z_mid};
        const bool is_1d_profile = (params.ny <= 1);
        std::vector<detail::DrawnLbl> shared_drawn;

        if (is_1d_profile) {
            const detail::Vec3 bot_corners[4] = {
                {-half_ext.x, -half_ext.y, z_base_bot}, // 0: X=0,  Y=0 (front)
                { half_ext.x, -half_ext.y, z_base_bot}, // 1: X=Lx, Y=0 (front)
                { half_ext.x,  half_ext.y, z_base_bot}, // 2: X=Lx, Y=Ly (back)
                {-half_ext.x,  half_ext.y, z_base_bot}  // 3: X=0,  Y=Ly (back)
            };
            float bsx[4]{}, bsy[4]{};
            bool b_ok = true;
            for (int i = 0; i < 4; ++i) {
                b_ok &= mvp.project(bot_corners[i], targetRc.X, targetRc.Y, gl_w_f, gl_h_f, bsx[i], bsy[i]);
            }
            if (b_ok) {
                const float mid_sy_front = 0.5f * (bsy[0] + bsy[1]);
                const float mid_sy_back  = 0.5f * (bsy[3] + bsy[2]);
                const detail::Vec3 p0 = (mid_sy_front >= mid_sy_back) ? bot_corners[0] : bot_corners[3];
                const detail::Vec3 p1 = (mid_sy_front >= mid_sy_back) ? bot_corners[1] : bot_corners[2];
                detail::draw_axis_graduations(
                    g, mvp, targetRc.X, targetRc.Y, gl_w_f, gl_h_f,
                    p0, p1, center_ref, lx,
                    true, true, orb_on,
                    ep.interactive_drag ? nullptr : pixels.data(), gl_w, gl_h, &shared_drawn, ep.axis_tick_target,
                    ep.interactive_drag
                );
            }
        } else {
            const int cut_mode = ep.cutaway_3d ? detail::resolve_cutaway_mode(ep) : 0;
            const bool cut_along_x = (cut_mode == 1 || cut_mode == 3);
            const bool keep_low = (cut_mode == 0 || cut_mode == 1);
            const double y_sl = ep.cutaway_3d ? (std::clamp)(ep.cutaway_y_norm, 0.12, 0.88) : 1.0;
            const double p_norm = keep_low ? y_sl : (1.0 - y_sl);
            float cut_pos = -half_ext.y;
            if (ep.cutaway_3d) {
                cut_pos = cut_along_x
                    ? static_cast<float>(-half_ext.x + 2.0 * half_ext.x * p_norm)
                    : static_cast<float>(half_ext.y - 2.0 * half_ext.y * p_norm);
            }
            float bx0 = -half_ext.x, bx1 = half_ext.x, by0 = -half_ext.y, by1 = half_ext.y;
            detail::compute_cutaway_bounds(half_ext.x, half_ext.y, ep.cutaway_3d, cut_mode, cut_pos, bx0, bx1, by0, by1);
            const double lx_eff = lx * static_cast<double>(bx1 - bx0) / (2.0 * half_ext.x);
            const double ly_eff = ly * static_cast<double>(by1 - by0) / (2.0 * half_ext.y);
            const float cx_arr[4] = {bx0, bx1, bx1, bx0};
            const float cy_arr[4] = {by0, by0, by1, by1};
            float sx[4]{}, sy[4]{};
            bool proj_ok = true;
            for (int i = 0; i < 4; ++i) {
                proj_ok &= mvp.project({cx_arr[i], cy_arr[i], z_base_bot}, targetRc.X, targetRc.Y, gl_w_f, gl_h_f, sx[i], sy[i]);
            }
            if (proj_ok) {
                // 1) Frontmost bottom corner (max screen Y) -> two front bottom XY axes
                int fc = 0;
                for (int i = 1; i < 4; ++i) {
                    if (sy[i] > sy[fc]) fc = i;
                }
                const int adj_a = (fc + 1) & 3;
                const int adj_b = (fc + 3) & 3;
                auto emit_bottom_xy_edge = [&](int idxA, int idxB) {
                    detail::Vec3 pA{cx_arr[idxA], cy_arr[idxA], z_base_bot};
                    detail::Vec3 pB{cx_arr[idxB], cy_arr[idxB], z_base_bot};
                    bool is_x = std::abs(pB.x - pA.x) > std::abs(pB.y - pA.y);
                    double len = is_x ? lx_eff : ly_eff;
                    detail::Vec3 p0 = pA, p1 = pB;
                    if (is_x && pA.x > pB.x) std::swap(p0, p1);
                    if (!is_x && pA.y > pB.y) std::swap(p0, p1);
                    detail::draw_axis_graduations(
                        g, mvp, targetRc.X, targetRc.Y, gl_w_f, gl_h_f,
                        p0, p1, center_ref, len,
                        true, false, orb_on,
                        ep.interactive_drag ? nullptr : pixels.data(), gl_w, gl_h, &shared_drawn, ep.axis_tick_target,
                        ep.interactive_drag, nullptr, true
                    );
                };
                emit_bottom_xy_edge(fc, adj_a);
                emit_bottom_xy_edge(fc, adj_b);

                // 2) Leftmost bottom corner (min screen X) -> vertical Z axis post [0 .. half_ext.z]
                if (z_span > 1e-12 && half_ext.z > 1e-5f) {
                    int lc = 0;
                    for (int i = 1; i < 4; ++i) {
                        if (sx[i] < sx[lc]) lc = i;
                    }
                    const double z_disp_len = ep.display_z_in_nm ? (z_span * 1000.0) : z_span;
                    const wchar_t* z_unit = ep.display_z_in_nm ? L"nm" : L"µm";
                    const detail::Vec3 pz0{cx_arr[lc], cy_arr[lc], 0.0f};
                    const detail::Vec3 pz1{cx_arr[lc], cy_arr[lc], half_ext.z};
                    detail::draw_axis_graduations(
                        g, mvp, targetRc.X, targetRc.Y, gl_w_f, gl_h_f,
                        pz0, pz1, center_ref, z_disp_len,
                        true, false, false,
                        ep.interactive_drag ? nullptr : pixels.data(), gl_w, gl_h, &shared_drawn,
                        (ep.axis_tick_target > 0) ? ep.axis_tick_target : 3,
                        ep.interactive_drag, z_unit, true
                    );
                }
            }
        }
    }

    // Interactive LightOrb widget in bottom-right of GL plot area (omitted when for_export == true)
    if (orb_on) {
        Gdiplus::RectF gl_rc(targetRc.X, targetRc.Y, gl_w_f, gl_h_f);
        detail::draw_light_orb_widget(g, gl_rc, params.light_azim_deg, params.light_elev_deg, out_light_orb_rc);
    }

    // Right-side 1:1 interactive LUT colorbar (with 7 stops, clip triangles, midpoint diamond & height histogram)
    if (show_cb) {
        Gdiplus::RectF cb_rc(targetRc.X + gl_w_f, targetRc.Y + 6.0f, cb_w - 2.0f, targetRc.Height - 12.0f);
        detail::draw_right_colorbar(g, cb_rc, z_min, z_span, ep, out_colorbar_bar_rc);
    }

    g.Restore(gstate);
    return true;
}

inline bool VerifyLightOrbShadingDelta(
    const double* z,
    int nx,
    int ny,
    double dx,
    double dy,
    double& outMeanPixelDiff
) {
    outMeanPixelDiff = 0.0;
    if (!z || nx <= 1 || ny <= 0) return false;
    constexpr int kW = 400;
    constexpr int kH = 300;

    Mre3DRenderParams p1{};
    p1.width = kW; p1.height = kH;
    p1.z_data = z; p1.nx = nx; p1.ny = ny; p1.dx_um = dx; p1.dy_um = dy;
    p1.light_azim_deg = 25.0;
    p1.light_elev_deg = 28.0;
    p1.show_light_orb = false;

    Mre3DRenderParams p2 = p1;
    p2.light_azim_deg = 205.0;
    p2.light_elev_deg = 55.0;

    std::vector<uint8_t> buf1, buf2;
    detail::Mat4 mvp{};
    detail::Vec3 he{};
    float zt = 0.0f, zb = 0.0f;
    double zm = 0.0, zs = 1.0;

    if (!MreGlRenderer::instance().render_rgba(p1, kW, kH, buf1, mvp, he, zt, zb, zm, zs)) return false;
    if (!MreGlRenderer::instance().render_rgba(p2, kW, kH, buf2, mvp, he, zt, zb, zm, zs)) return false;
    if (buf1.size() != buf2.size() || buf1.empty()) return false;

    double sum_diff = 0.0;
    const size_t px_count = static_cast<size_t>(kW) * static_cast<size_t>(kH);
    for (size_t i = 0; i < px_count; ++i) {
        double d0 = std::abs(static_cast<int>(buf1[i * 4 + 0]) - static_cast<int>(buf2[i * 4 + 0]));
        double d1 = std::abs(static_cast<int>(buf1[i * 4 + 1]) - static_cast<int>(buf2[i * 4 + 1]));
        double d2 = std::abs(static_cast<int>(buf1[i * 4 + 2]) - static_cast<int>(buf2[i * 4 + 2]));
        sum_diff += (d0 + d1 + d2) / 3.0;
    }
    outMeanPixelDiff = sum_diff / static_cast<double>(px_count);
    return outMeanPixelDiff > 3.0;
}

inline bool VerifyColoc3DTextureDelta(
    const double* z,
    int nx,
    int ny,
    double dx,
    double dy,
    const uint8_t* rgb,
    int rw,
    int rh,
    double& outMeanDiff
) {
    outMeanDiff = 0.0;
    if (!z || nx <= 1 || ny <= 0 || !rgb || rw <= 1 || rh <= 1) return false;
    constexpr int kW = 400;
    constexpr int kH = 300;

    Mre3DRenderParams p1{};
    p1.width = kW; p1.height = kH;
    p1.z_data = z; p1.nx = nx; p1.ny = ny; p1.dx_um = dx; p1.dy_um = dy;
    p1.show_light_orb = false;

    Mre3DRenderParams p2 = p1;
    p2.coloc_rgb = rgb;
    p2.coloc_w = rw;
    p2.coloc_h = rh;
    p2.coloc_alpha = 0.75;

    std::vector<uint8_t> buf1, buf2;
    detail::Mat4 mvp{};
    detail::Vec3 he{};
    float zt = 0.0f, zb = 0.0f;
    double zm = 0.0, zs = 1.0;

    if (!MreGlRenderer::instance().render_rgba(p1, kW, kH, buf1, mvp, he, zt, zb, zm, zs)) return false;
    if (!MreGlRenderer::instance().render_rgba(p2, kW, kH, buf2, mvp, he, zt, zb, zm, zs)) return false;
    if (buf1.size() != buf2.size() || buf1.empty()) return false;

    double sum_diff = 0.0;
    const size_t px_count = static_cast<size_t>(kW) * static_cast<size_t>(kH);
    for (size_t i = 0; i < px_count; ++i) {
        double d0 = std::abs(static_cast<int>(buf1[i * 4 + 0]) - static_cast<int>(buf2[i * 4 + 0]));
        double d1 = std::abs(static_cast<int>(buf1[i * 4 + 1]) - static_cast<int>(buf2[i * 4 + 1]));
        double d2 = std::abs(static_cast<int>(buf1[i * 4 + 2]) - static_cast<int>(buf2[i * 4 + 2]));
        sum_diff += (d0 + d1 + d2) / 3.0;
    }
    outMeanDiff = sum_diff / static_cast<double>(px_count);
    return outMeanDiff > 3.0;
}

inline std::string GetGlDiagnosticsSummary() {
    auto d = MreGlRenderer::instance().diagnostics();
    std::ostringstream oss;
    oss << "MRE.media=" << (d.archive_ok ? "OK" : "FAIL")
        << " (assets=" << d.asset_count << ")"
        << ", GL_Context=" << (d.context_ok ? "OK" : "FAIL")
        << ", Phong.uber=" << (d.shader_compile_ok ? "OK" : "FAIL")
        << ", MSAA=" << d.msaa_samples << "x"
        << ", Vendor=\"" << d.gl_vendor << "\""
        << ", Renderer=\"" << d.gl_renderer << "\""
        << ", Version=\"" << d.gl_version << "\"";
    if (!d.hdr_info.empty()) oss << ", HDR=" << d.hdr_info;
    if (!d.last_error.empty()) oss << ", Error=\"" << d.last_error << "\"";
    return oss.str();
}

inline bool RunHeadlessSelfTest(const double* z, int nx, int ny, double dx, double dy, std::string& outLog) {
    outLog.clear();
    if (!z || nx <= 1 || ny <= 0) {
        outLog = "Invalid input grid for RunHeadlessSelfTest";
        return false;
    }

    Gdiplus::GdiplusStartupInput gsi{};
    ULONG_PTR gdi_tok = 0;
    if (Gdiplus::GdiplusStartup(&gdi_tok, &gsi, nullptr) != Gdiplus::Ok) {
        outLog = "GdiplusStartup failed";
        return false;
    }

    bool ok = false;
    {
        constexpr int kW = 800;
        constexpr int kH = 500;
        Gdiplus::Bitmap canvas(kW, kH, PixelFormat32bppARGB);
        Gdiplus::Graphics g(&canvas);

        Mre3DRenderParams params{};
        params.width = kW;
        params.height = kH;
        params.z_data = z;
        params.nx = nx;
        params.ny = ny;
        params.dx_um = dx;
        params.dy_um = dy;

        bool rendered = RenderToGdiPlus(g, Gdiplus::RectF(0.0f, 0.0f, static_cast<float>(kW), static_cast<float>(kH)), params);
        std::string diag = GetGlDiagnosticsSummary();

        double coverage_pct = 0.0;
        double edge_energy = 0.0;
        if (rendered) {
            Gdiplus::BitmapData bd{};
            Gdiplus::Rect r(0, 0, kW, kH);
            if (canvas.LockBits(&r, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                size_t non_white = 0;
                double grad_sum = 0.0;
                const int stride = bd.Stride;
                const uint8_t* base = static_cast<const uint8_t*>(bd.Scan0);
                for (int y = 0; y < kH - 1; ++y) {
                    const uint8_t* row = base + static_cast<size_t>(y) * stride;
                    const uint8_t* row_dn = base + static_cast<size_t>(y + 1) * stride;
                    for (int x = 0; x < kW - 1; ++x) {
                        uint8_t b0 = row[x * 4 + 0], g0 = row[x * 4 + 1], r0 = row[x * 4 + 2];
                        if (r0 < 245 || g0 < 245 || b0 < 245) ++non_white;
                        int lum0 = (r0 + g0 + b0) / 3;
                        int lum_r = (row[(x + 1) * 4 + 2] + row[(x + 1) * 4 + 1] + row[(x + 1) * 4 + 0]) / 3;
                        int lum_d = (row_dn[x * 4 + 2] + row_dn[x * 4 + 1] + row_dn[x * 4 + 0]) / 3;
                        grad_sum += std::abs(lum_r - lum0) + std::abs(lum_d - lum0);
                    }
                }
                canvas.UnlockBits(&bd);
                const size_t total = static_cast<size_t>(kW - 1) * static_cast<size_t>(kH - 1);
                coverage_pct = 100.0 * static_cast<double>(non_white) / static_cast<double>(total);
                edge_energy = grad_sum / static_cast<double>(total);
            }
        }

        auto d = MreGlRenderer::instance().diagnostics();
        ok = rendered && d.archive_ok && d.shader_compile_ok && (coverage_pct > 15.0) && (edge_energy > 1.5);

        std::ostringstream oss;
        oss << "[MreGlSelfTest] " << (ok ? "PASS" : "FAIL")
            << " | " << diag
            << " | grid=" << nx << "x" << ny
            << " | coverage=" << coverage_pct << "%"
            << " | edge_energy=" << edge_energy;
        outLog = oss.str();
    }

    Gdiplus::GdiplusShutdown(gdi_tok);
    return ok;
}

} // namespace gl
} // namespace m11
