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
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "m11_gl_mre_renderer.hpp"

namespace m11 {
namespace gif {

struct TrajectoryPoint {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct TrajectorySpec {
    std::wstring name;
    std::wstring path;
    bool is_looping = true;
    std::vector<TrajectoryPoint> points;
};

struct GifExportParams {
    int width = 480;
    int height = 340;
    int frame_count = 36;
    int fps = 15;
    bool loop_forever = true;
    double base_yaw_deg = 35.5;
    double base_pitch_deg = 32.1;
    double base_zoom = 1.0;
};

namespace detail {

constexpr double kPi = 3.14159265358979323846;

inline std::string trim_ascii(const std::string& s) {
    size_t b = 0;
    while (b < s.size() && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
    size_t e = s.size();
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) --e;
    return s.substr(b, e - b);
}

inline std::wstring widen_text(const std::string& s) {
    if (s.empty()) return {};
    int need = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    UINT cp = CP_UTF8;
    if (need <= 0) {
        cp = 1252;
        need = MultiByteToWideChar(cp, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    }
    if (need <= 0) return {};
    std::wstring w(static_cast<size_t>(need), L'\0');
    MultiByteToWideChar(cp, 0, s.c_str(), static_cast<int>(s.size()), &w[0], need);
    return w;
}

inline bool read_file_bytes(const std::wstring& path, std::string& out_bytes, size_t max_bytes = 8u * 1024u * 1024u) {
    out_bytes.clear();
    if (path.empty()) return false;
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER li{};
    if (!GetFileSizeEx(h, &li) || li.QuadPart <= 0 || static_cast<uint64_t>(li.QuadPart) > max_bytes) {
        CloseHandle(h);
        return false;
    }
    const DWORD len = static_cast<DWORD>(li.QuadPart);
    out_bytes.resize(len);
    DWORD rd = 0;
    BOOL ok = ReadFile(h, &out_bytes[0], len, &rd, nullptr);
    CloseHandle(h);
    if (!ok || rd != len) {
        out_bytes.clear();
        return false;
    }
    return true;
}

inline bool extract_tag_value(const std::string& xml, size_t start_pos, size_t end_pos, const char* tag, std::string& out_val, size_t* out_next_pos = nullptr) {
    const std::string open = std::string("<") + tag + ">";
    const std::string close = std::string("</") + tag + ">";
    size_t p0 = xml.find(open, start_pos);
    if (p0 == std::string::npos || p0 >= end_pos) return false;
    p0 += open.size();
    size_t p1 = xml.find(close, p0);
    if (p1 == std::string::npos || p1 > end_pos) return false;
    out_val = trim_ascii(xml.substr(p0, p1 - p0));
    if (out_next_pos) *out_next_pos = p1 + close.size();
    return true;
}

inline double catmull_rom(double p0, double p1, double p2, double p3, double t) {
    const double t2 = t * t;
    const double t3 = t2 * t;
    return 0.5 * (
        (2.0 * p1) +
        (-p0 + p2) * t +
        (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * t2 +
        (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * t3
    );
}

struct HistBin {
    uint64_t sum_r = 0;
    uint64_t sum_g = 0;
    uint64_t sum_b = 0;
    uint32_t count = 0;
    uint8_t r5 = 0, g5 = 0, b5 = 0;
};

struct ColorBox {
    size_t begin = 0;
    size_t end = 0;
    uint8_t rmin = 0, rmax = 0, gmin = 0, gmax = 0, bmin = 0, bmax = 0;
    uint64_t total_px = 0;
    int max_span = 0;
    int split_ch = 0;
};

inline void update_box_bounds(ColorBox& bx, const std::vector<HistBin>& bins) {
    bx.rmin = 31; bx.rmax = 0;
    bx.gmin = 31; bx.gmax = 0;
    bx.bmin = 31; bx.bmax = 0;
    bx.total_px = 0;
    for (size_t i = bx.begin; i < bx.end; ++i) {
        const HistBin& hb = bins[i];
        if (hb.r5 < bx.rmin) bx.rmin = hb.r5;
        if (hb.r5 > bx.rmax) bx.rmax = hb.r5;
        if (hb.g5 < bx.gmin) bx.gmin = hb.g5;
        if (hb.g5 > bx.gmax) bx.gmax = hb.g5;
        if (hb.b5 < bx.bmin) bx.bmin = hb.b5;
        if (hb.b5 > bx.bmax) bx.bmax = hb.b5;
        bx.total_px += hb.count;
    }
    const int sr = static_cast<int>(bx.rmax) - static_cast<int>(bx.rmin);
    const int sg = static_cast<int>(bx.gmax) - static_cast<int>(bx.gmin);
    const int sb = static_cast<int>(bx.bmax) - static_cast<int>(bx.bmin);
    bx.max_span = sr; bx.split_ch = 0;
    if (sg > bx.max_span) { bx.max_span = sg; bx.split_ch = 1; }
    if (sb > bx.max_span) { bx.max_span = sb; bx.split_ch = 2; }
}

inline void quantize_bgra_frame(
    const uint8_t* bgra,
    int width,
    int height,
    std::array<uint8_t, 256 * 3>& out_pal,
    std::vector<uint8_t>& out_indices
) {
    const size_t n_px = static_cast<size_t>(width) * static_cast<size_t>(height);
    out_indices.resize(n_px);

    // Reserve [0]=pure white (255,255,255), [1]=dark ink (22,26,32)
    out_pal.fill(0);
    out_pal[0] = 255; out_pal[1] = 255; out_pal[2] = 255;
    out_pal[3] = 22;  out_pal[4] = 26;  out_pal[5] = 32;

    std::vector<HistBin> grid555(32768);
    for (size_t i = 0; i < n_px; ++i) {
        const uint8_t b = bgra[i * 4 + 0];
        const uint8_t g = bgra[i * 4 + 1];
        const uint8_t r = bgra[i * 4 + 2];
        if (r >= 253 && g >= 253 && b >= 253) continue;
        const uint16_t key = static_cast<uint16_t>(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
        HistBin& hb = grid555[key];
        hb.sum_r += r;
        hb.sum_g += g;
        hb.sum_b += b;
        hb.count += 1;
        hb.r5 = static_cast<uint8_t>(r >> 3);
        hb.g5 = static_cast<uint8_t>(g >> 3);
        hb.b5 = static_cast<uint8_t>(b >> 3);
    }

    std::vector<HistBin> active;
    active.reserve(4096);
    for (const auto& hb : grid555) {
        if (hb.count > 0) active.push_back(hb);
    }

    if (active.empty()) {
        std::fill(out_indices.begin(), out_indices.end(), uint8_t(0));
        return;
    }

    std::vector<ColorBox> boxes;
    boxes.reserve(254);
    ColorBox root{};
    root.begin = 0;
    root.end = active.size();
    update_box_bounds(root, active);
    boxes.push_back(root);

    while (boxes.size() < 254) {
        int best_idx = -1;
        uint64_t best_score = 0;
        for (size_t i = 0; i < boxes.size(); ++i) {
            if ((boxes[i].end - boxes[i].begin) <= 1 || boxes[i].max_span == 0) continue;
            const uint64_t score = static_cast<uint64_t>(boxes[i].max_span) * boxes[i].total_px;
            if (score > best_score) {
                best_score = score;
                best_idx = static_cast<int>(i);
            }
        }
        if (best_idx < 0) break;

        ColorBox bx = boxes[static_cast<size_t>(best_idx)];
        const int ch = bx.split_ch;
        std::sort(active.begin() + static_cast<ptrdiff_t>(bx.begin), active.begin() + static_cast<ptrdiff_t>(bx.end),
            [ch](const HistBin& a, const HistBin& b) {
                const uint8_t va = (ch == 0) ? a.r5 : ((ch == 1) ? a.g5 : a.b5);
                const uint8_t vb = (ch == 0) ? b.r5 : ((ch == 1) ? b.g5 : b.b5);
                return va < vb;
            });

        uint64_t half_px = bx.total_px / 2;
        uint64_t acc = 0;
        size_t mid = bx.begin + 1;
        for (size_t k = bx.begin; k + 1 < bx.end; ++k) {
            acc += active[k].count;
            if (acc >= half_px) {
                mid = k + 1;
                break;
            }
        }

        ColorBox left{}, right{};
        left.begin = bx.begin; left.end = mid;
        right.begin = mid;     right.end = bx.end;
        update_box_bounds(left, active);
        update_box_bounds(right, active);
        boxes[static_cast<size_t>(best_idx)] = left;
        boxes.push_back(right);
    }

    const int pal_count = (std::min)(256, 2 + static_cast<int>(boxes.size()));
    for (size_t b = 0; b < boxes.size() && (2 + b) < 256; ++b) {
        uint64_t sr = 0, sg = 0, sb = 0, cnt = 0;
        for (size_t i = boxes[b].begin; i < boxes[b].end; ++i) {
            sr += active[i].sum_r;
            sg += active[i].sum_g;
            sb += active[i].sum_b;
            cnt += active[i].count;
        }
        if (cnt > 0) {
            out_pal[(2 + b) * 3 + 0] = static_cast<uint8_t>((sr + cnt / 2) / cnt);
            out_pal[(2 + b) * 3 + 1] = static_cast<uint8_t>((sg + cnt / 2) / cnt);
            out_pal[(2 + b) * 3 + 2] = static_cast<uint8_t>((sb + cnt / 2) / cnt);
        }
    }

    std::vector<uint8_t> lut32k(32768, 0);
    for (const auto& hb : active) {
        const int cr = static_cast<int>(hb.r5) * 8 + 4;
        const int cg = static_cast<int>(hb.g5) * 8 + 4;
        const int cb = static_cast<int>(hb.b5) * 8 + 4;
        int best_p = 1;
        int best_d = 0x7FFFFFFF;
        for (int p = 1; p < pal_count; ++p) {
            const int dr = cr - static_cast<int>(out_pal[static_cast<size_t>(p) * 3 + 0]);
            const int dg = cg - static_cast<int>(out_pal[static_cast<size_t>(p) * 3 + 1]);
            const int db = cb - static_cast<int>(out_pal[static_cast<size_t>(p) * 3 + 2]);
            const int d = dr * dr + dg * dg + db * db;
            if (d < best_d) { best_d = d; best_p = p; }
        }
        const uint16_t key = static_cast<uint16_t>((hb.r5 << 10) | (hb.g5 << 5) | hb.b5);
        lut32k[key] = static_cast<uint8_t>(best_p);
    }

    for (size_t i = 0; i < n_px; ++i) {
        const uint8_t b = bgra[i * 4 + 0];
        const uint8_t g = bgra[i * 4 + 1];
        const uint8_t r = bgra[i * 4 + 2];
        if (r >= 253 && g >= 253 && b >= 253) {
            out_indices[i] = 0;
        } else {
            const uint16_t key = static_cast<uint16_t>(((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3));
            out_indices[i] = lut32k[key];
        }
    }
}

inline void lzw_encode_gif(const std::vector<uint8_t>& indices, std::vector<uint8_t>& out) {
    out.push_back(0x08); // LZW Minimum Code Size = 8

    constexpr int kClearCode = 256;
    constexpr int kEoiCode   = 257;
    constexpr int kHashSize  = 8192;
    constexpr int kHashMask  = kHashSize - 1;

    std::array<uint32_t, kHashSize> hash_keys{};
    std::array<int16_t, kHashSize> hash_vals{};
    auto reset_dict = [&]() {
        hash_vals.fill(-1);
    };

    uint8_t sub_blk[255]{};
    int sub_len = 0;
    auto flush_sub = [&]() {
        if (sub_len > 0) {
            out.push_back(static_cast<uint8_t>(sub_len));
            out.insert(out.end(), sub_blk, sub_blk + sub_len);
            sub_len = 0;
        }
    };

    uint32_t bit_buf = 0;
    int bit_cnt = 0;
    auto emit_code = [&](int code, int bits) {
        bit_buf |= (static_cast<uint32_t>(code) << bit_cnt);
        bit_cnt += bits;
        while (bit_cnt >= 8) {
            sub_blk[sub_len++] = static_cast<uint8_t>(bit_buf & 0xFFu);
            if (sub_len == 255) flush_sub();
            bit_buf >>= 8;
            bit_cnt -= 8;
        }
    };

    int next_code = 258;
    int code_bits = 9;
    reset_dict();
    emit_code(kClearCode, code_bits);

    if (!indices.empty()) {
        int cur_code = static_cast<int>(indices[0]);
        for (size_t i = 1; i < indices.size(); ++i) {
            const uint8_t k = indices[i];
            const uint32_t key = (static_cast<uint32_t>(cur_code) << 8) | static_cast<uint32_t>(k);
            int slot = static_cast<int>(((key * 2654435761u) >> 19) & kHashMask);
            int found = -1;
            while (hash_vals[slot] >= 0) {
                if (hash_keys[slot] == key) {
                    found = hash_vals[slot];
                    break;
                }
                slot = (slot + 1) & kHashMask;
            }
            if (found >= 0) {
                cur_code = found;
            } else {
                emit_code(cur_code, code_bits);
                if (next_code < 4096) {
                    hash_keys[slot] = key;
                    hash_vals[slot] = static_cast<int16_t>(next_code);
                    ++next_code;
                    if (next_code > (1 << code_bits) && code_bits < 12) {
                        ++code_bits;
                    }
                } else {
                    emit_code(kClearCode, code_bits);
                    reset_dict();
                    next_code = 258;
                    code_bits = 9;
                }
                cur_code = static_cast<int>(k);
            }
        }
        emit_code(cur_code, code_bits);
    }

    emit_code(kEoiCode, code_bits);
    if (bit_cnt > 0) {
        sub_blk[sub_len++] = static_cast<uint8_t>(bit_buf & 0xFFu);
        if (sub_len == 255) flush_sub();
    }
    flush_sub();
    out.push_back(0x00); // Block terminator
}

} // namespace detail

inline bool ParseTrajectoryTrj(const std::wstring& path, TrajectorySpec& out) {
    out = TrajectorySpec{};
    std::string raw;
    if (!detail::read_file_bytes(path, raw)) return false;

    size_t t0 = raw.find("<trajectory>");
    size_t t1 = raw.find("</trajectory>");
    if (t0 == std::string::npos || t1 == std::string::npos || t1 <= t0) return false;

    std::string lbl;
    if (detail::extract_tag_value(raw, t0, t1, "label", lbl) && !lbl.empty()) {
        out.name = detail::widen_text(lbl);
    } else {
        size_t sl = path.find_last_of(L"\\/");
        std::wstring fname = (sl == std::wstring::npos) ? path : path.substr(sl + 1);
        size_t dot = fname.find_last_of(L'.');
        out.name = (dot == std::wstring::npos) ? fname : fname.substr(0, dot);
    }
    out.path = path;

    size_t p0 = raw.find("<points>", t0);
    size_t p1 = raw.find("</points>", t0);
    if (p0 == std::string::npos || p1 == std::string::npos || p1 <= p0 || p1 > t1) return false;

    size_t cursor = p0;
    while (cursor < p1) {
        size_t pt_open = raw.find("<point>", cursor);
        if (pt_open == std::string::npos || pt_open >= p1) break;
        size_t pt_close = raw.find("</point>", pt_open);
        if (pt_close == std::string::npos || pt_close > p1) break;

        std::string sx, sy, sz;
        if (detail::extract_tag_value(raw, pt_open, pt_close, "coordX", sx) &&
            detail::extract_tag_value(raw, pt_open, pt_close, "coordY", sy) &&
            detail::extract_tag_value(raw, pt_open, pt_close, "coordZ", sz)) {
            const double vx = std::strtod(sx.c_str(), nullptr);
            const double vy = std::strtod(sy.c_str(), nullptr);
            const double vz = std::strtod(sz.c_str(), nullptr);
            if (std::isfinite(vx) && std::isfinite(vy) && std::isfinite(vz)) {
                out.points.push_back({vx, vy, vz});
            }
        }
        cursor = pt_close + 8;
    }

    if (out.points.size() < 2) return false;

    std::string loop_str;
    if (detail::extract_tag_value(raw, p1, t1, "isLooping", loop_str)) {
        out.is_looping = (std::atoi(loop_str.c_str()) != 0);
    }
    if (!out.is_looping && out.points.size() >= 6) {
        const auto& a = out.points.front();
        const auto& b = out.points.back();
        const auto& c = out.points[1];
        const double step0 = std::hypot(c.x - a.x, c.y - a.y);
        const double wrap_d = std::hypot(b.x - a.x, b.y - a.y);
        if (step0 > 1e-4 && wrap_d < step0 * 2.2) {
            out.is_looping = true;
        }
    }
    return true;
}

inline std::wstring ResolveTrajectoriesDir() {
    wchar_t exe_buf[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr, exe_buf, MAX_PATH);
    std::wstring exe_dir;
    if (n > 0 && n < MAX_PATH) {
        std::wstring full(exe_buf, n);
        size_t sl = full.find_last_of(L"\\/");
        if (sl != std::wstring::npos) exe_dir = full.substr(0, sl);
    }

    const std::vector<std::wstring> cands = {
        exe_dir.empty() ? L"" : (exe_dir + L"\\assets\\Trajectories"),
        exe_dir.empty() ? L"" : (exe_dir + L"\\..\\assets\\Trajectories"),
        exe_dir.empty() ? L"" : (exe_dir + L"\\..\\..\\portable_app\\assets\\Trajectories"),
        L"assets\\Trajectories"
    };
    for (const auto& dir : cands) {
        if (dir.empty()) continue;
        DWORD attr = GetFileAttributesW(dir.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
            return dir;
        }
    }
    return {};
}

inline std::vector<TrajectorySpec> LoadBuiltinTrajectories() {
    std::vector<TrajectorySpec> list;
    const std::wstring dir = ResolveTrajectoriesDir();
    if (!dir.empty()) {
        std::wstring pat = dir + L"\\*.trj";
        WIN32_FIND_DATAW fd{};
        HANDLE hf = FindFirstFileW(pat.c_str(), &fd);
        if (hf != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                TrajectorySpec trj;
                if (ParseTrajectoryTrj(dir + L"\\" + fd.cFileName, trj)) {
                    list.push_back(std::move(trj));
                }
            } while (FindNextFileW(hf, &fd));
            FindClose(hf);
        }
    }
    std::sort(list.begin(), list.end(), [](const TrajectorySpec& a, const TrajectorySpec& b) {
        return a.name < b.name;
    });
    if (list.empty()) {
        // Fallback built-in 16-point 360-deg orbit if assets folder is absent
        TrajectorySpec circ;
        circ.name = L"Circle (360°)";
        circ.is_looping = true;
        for (int i = 0; i < 16; ++i) {
            const double th = (2.0 * detail::kPi * i) / 16.0;
            circ.points.push_back({std::cos(th), std::sin(th), 1.0});
        }
        list.push_back(std::move(circ));
    }
    return list;
}

inline void EvaluateTrajectoryPose(
    const TrajectorySpec& trj,
    double t01,
    double base_yaw_deg,
    double base_pitch_deg,
    double base_zoom,
    double& out_yaw_deg,
    double& out_pitch_deg,
    double& out_zoom
) {
    if (trj.points.empty()) {
        out_yaw_deg = base_yaw_deg + t01 * 360.0;
        out_pitch_deg = base_pitch_deg;
        out_zoom = base_zoom;
        return;
    }
    if (trj.points.size() == 1) {
        const auto& p = trj.points[0];
        const double rxy = std::hypot(p.x, p.y);
        const double r3d = std::sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
        out_yaw_deg = (rxy > 0.02) ? (std::atan2(p.y, p.x) * 180.0 / detail::kPi) : base_yaw_deg;
        out_pitch_deg = (std::clamp)(std::atan2(rxy, (std::max)(0.20, p.z)) * 180.0 / detail::kPi * 0.72, 16.0, 74.0);
        out_zoom = (std::clamp)(base_zoom * 1.414 / (std::max)(0.45, r3d), 0.55, 1.95);
        return;
    }

    const int n = static_cast<int>(trj.points.size());
    t01 = (std::clamp)(t01, 0.0, 1.0);
    const double seg_total = trj.is_looping ? static_cast<double>(n) : static_cast<double>(n - 1);
    const double s = t01 * seg_total;
    int i1 = static_cast<int>(std::floor(s));
    if (!trj.is_looping && i1 >= n - 1) i1 = n - 2;
    if (trj.is_looping) i1 = ((i1 % n) + n) % n;
    const double u = (std::clamp)(s - std::floor(s), 0.0, 1.0);

    auto get_pt = [&](int idx) -> TrajectoryPoint {
        if (trj.is_looping) {
            return trj.points[static_cast<size_t>(((idx % n) + n) % n)];
        }
        return trj.points[static_cast<size_t>((std::clamp)(idx, 0, n - 1))];
    };

    const TrajectoryPoint p0 = get_pt(i1 - 1);
    const TrajectoryPoint p1 = get_pt(i1);
    const TrajectoryPoint p2 = get_pt(i1 + 1);
    const TrajectoryPoint p3 = get_pt(i1 + 2);

    const double px = detail::catmull_rom(p0.x, p1.x, p2.x, p3.x, u);
    const double py = detail::catmull_rom(p0.y, p1.y, p2.y, p3.y, u);
    const double pz = detail::catmull_rom(p0.z, p1.z, p2.z, p3.z, u);

    const double rxy = std::hypot(px, py);
    const double r3d = std::sqrt(px * px + py * py + pz * pz);
    out_yaw_deg = (rxy > 0.02) ? (std::atan2(py, px) * 180.0 / detail::kPi) : base_yaw_deg;
    out_pitch_deg = (std::clamp)(std::atan2(rxy, (std::max)(0.20, pz)) * 180.0 / detail::kPi * 0.72, 16.0, 74.0);
    out_zoom = (std::clamp)(base_zoom * 1.414 / (std::max)(0.45, r3d), 0.55, 1.95);
}

inline bool WriteAnimatedGif89a(
    const std::wstring& out_path,
    int width,
    int height,
    int delay_cs,
    bool loop_forever,
    const std::vector<std::vector<uint8_t>>& bgra_frames,
    std::string* out_err = nullptr
) {
    if (out_path.empty() || width <= 0 || height <= 0 || width > 4096 || height > 4096 || bgra_frames.empty()) {
        if (out_err) *out_err = "Invalid GIF89a dimensions or empty frame list";
        return false;
    }
    const size_t expected_bytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
    for (const auto& f : bgra_frames) {
        if (f.size() != expected_bytes) {
            if (out_err) *out_err = "Frame buffer byte size mismatch";
            return false;
        }
    }

    std::vector<uint8_t> out;
    out.reserve(bgra_frames.size() * expected_bytes / 8u + 4096u);

    auto push_u16 = [&](uint16_t v) {
        out.push_back(static_cast<uint8_t>(v & 0xFFu));
        out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
    };

    // 1. GIF89a Header
    const char hdr[6] = {'G', 'I', 'F', '8', '9', 'a'};
    out.insert(out.end(), hdr, hdr + 6);

    // 2. Logical Screen Descriptor (256-entry Global Color Table)
    push_u16(static_cast<uint16_t>(width));
    push_u16(static_cast<uint16_t>(height));
    out.push_back(0xF7); // GCT present=1, res=7, sort=0, size=7 (256 colors)
    out.push_back(0x00); // bg color index 0 (white)
    out.push_back(0x00); // pixel aspect ratio

    // 3. Global Color Table (quantized from frame 0 for clean baseline)
    std::array<uint8_t, 256 * 3> gct{};
    std::vector<uint8_t> idx_buf;
    detail::quantize_bgra_frame(bgra_frames[0].data(), width, height, gct, idx_buf);
    out.insert(out.end(), gct.begin(), gct.end());

    // 4. Netscape 2.0 Looping Extension
    if (loop_forever) {
        const uint8_t ns_ext[19] = {
            0x21, 0xFF, 0x0B,
            'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0',
            0x03, 0x01, 0x00, 0x00, 0x00
        };
        out.insert(out.end(), ns_ext, ns_ext + 19);
    }

    const uint16_t delay_val = static_cast<uint16_t>((std::clamp)(delay_cs, 2, 500));

    // 5. Frames (GCE + Image Descriptor + 256-entry Local Color Table + LZW image stream)
    std::array<uint8_t, 256 * 3> lct{};
    for (size_t fi = 0; fi < bgra_frames.size(); ++fi) {
        if (fi == 0) {
            lct = gct;
        } else {
            detail::quantize_bgra_frame(bgra_frames[fi].data(), width, height, lct, idx_buf);
        }

        // Graphic Control Extension
        out.push_back(0x21);
        out.push_back(0xF9);
        out.push_back(0x04);
        out.push_back(0x04); // disposal = 1 (do not dispose), no transparent index
        push_u16(delay_val);
        out.push_back(0x00);
        out.push_back(0x00);

        // Image Descriptor
        out.push_back(0x2C);
        push_u16(0);
        push_u16(0);
        push_u16(static_cast<uint16_t>(width));
        push_u16(static_cast<uint16_t>(height));
        out.push_back(0x87); // Local Color Table present (256 entries), non-interlaced

        // Local Color Table
        out.insert(out.end(), lct.begin(), lct.end());

        // Table Based Image Data (LZW)
        detail::lzw_encode_gif(idx_buf, out);
    }

    // 6. GIF Trailer
    out.push_back(0x3B);

    HANDLE hf = CreateFileW(out_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) {
        if (out_err) *out_err = "Failed to open output GIF path for writing";
        return false;
    }
    DWORD written = 0;
    BOOL ok = WriteFile(hf, out.data(), static_cast<DWORD>(out.size()), &written, nullptr);
    CloseHandle(hf);
    if (!ok || written != static_cast<DWORD>(out.size())) {
        if (out_err) *out_err = "Failed to write complete GIF89a stream";
        return false;
    }
    return true;
}

inline bool ExportTrajectory3DGif(
    const std::wstring& out_path,
    const m11::gl::Mre3DRenderParams& base_params,
    const TrajectorySpec& trj,
    const GifExportParams& gif_cfg,
    int* out_frames_written = nullptr,
    std::string* out_err = nullptr
) {
    if (out_frames_written) *out_frames_written = 0;
    if (!base_params.z_data || base_params.nx <= 1 || base_params.ny <= 0) {
        if (out_err) *out_err = "Invalid surface grid for 3D GIF export";
        return false;
    }

    const int w = (std::clamp)(gif_cfg.width, 64, 1920);
    const int h = (std::clamp)(gif_cfg.height, 64, 1440);
    const int n_frames = (std::clamp)(gif_cfg.frame_count, 2, 240);
    const int fps = (std::clamp)(gif_cfg.fps, 2, 60);
    const int delay_cs = (std::max)(2, static_cast<int>(std::lround(100.0 / static_cast<double>(fps))));

    bool local_gdi = false;
    ULONG_PTR tok = 0;
    {
        Gdiplus::Bitmap probe(4, 4, PixelFormat32bppARGB);
        if (probe.GetLastStatus() == Gdiplus::GdiplusNotInitialized) {
            Gdiplus::GdiplusStartupInput gsi;
            if (Gdiplus::GdiplusStartup(&tok, &gsi, nullptr) != Gdiplus::Ok) {
                if (out_err) *out_err = "GdiplusStartup failed";
                return false;
            }
            local_gdi = true;
        }
    }

    std::vector<std::vector<uint8_t>> frames;
    frames.reserve(static_cast<size_t>(n_frames));
    const size_t row_bytes = static_cast<size_t>(w) * 4u;

    bool render_ok = true;
    {
        Gdiplus::Bitmap bmp(w, h, PixelFormat32bppARGB);
        Gdiplus::Graphics g(&bmp);
        const Gdiplus::RectF rc(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));

        for (int f = 0; f < n_frames; ++f) {
            const double t01 = trj.is_looping
                ? (static_cast<double>(f) / static_cast<double>(n_frames))
                : (static_cast<double>(f) / static_cast<double>((std::max)(1, n_frames - 1)));
            double yaw_deg = gif_cfg.base_yaw_deg;
            double pitch_deg = gif_cfg.base_pitch_deg;
            double zoom_val = gif_cfg.base_zoom;
            EvaluateTrajectoryPose(trj, t01, gif_cfg.base_yaw_deg, gif_cfg.base_pitch_deg, gif_cfg.base_zoom, yaw_deg, pitch_deg, zoom_val);

            m11::gl::Mre3DRenderParams fp = base_params;
            fp.width = w;
            fp.height = h;
            fp.yaw_rad = yaw_deg * detail::kPi / 180.0;
            fp.pitch_rad = pitch_deg * detail::kPi / 180.0;
            fp.zoom = zoom_val;
            fp.for_export = true;
            fp.show_light_orb = false;

            if (!m11::gl::RenderToGdiPlus(g, rc, fp)) {
                render_ok = false;
                if (out_err) *out_err = "RenderToGdiPlus failed during trajectory export";
                break;
            }

            Gdiplus::BitmapData bd{};
            Gdiplus::Rect lrc(0, 0, w, h);
            if (bmp.LockBits(&lrc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) != Gdiplus::Ok) {
                render_ok = false;
                if (out_err) *out_err = "LockBits failed on rendered GIF frame";
                break;
            }
            std::vector<uint8_t> fbuf(row_bytes * static_cast<size_t>(h));
            for (int y = 0; y < h; ++y) {
                std::memcpy(
                    fbuf.data() + static_cast<size_t>(y) * row_bytes,
                    static_cast<const uint8_t*>(bd.Scan0) + static_cast<size_t>(y) * static_cast<size_t>(bd.Stride),
                    row_bytes
                );
            }
            bmp.UnlockBits(&bd);
            frames.push_back(std::move(fbuf));
        }
    }

    if (local_gdi) Gdiplus::GdiplusShutdown(tok);
    if (!render_ok || frames.empty()) return false;

    if (!WriteAnimatedGif89a(out_path, w, h, delay_cs, gif_cfg.loop_forever, frames, out_err)) {
        return false;
    }
    if (out_frames_written) *out_frames_written = static_cast<int>(frames.size());
    return true;
}

} // namespace gif
} // namespace m11
