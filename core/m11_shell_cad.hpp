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
#include <unordered_map>
#include <vector>

namespace m11::shellcad {

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct TriIdx {
    uint32_t v0 = 0;
    uint32_t v1 = 0;
    uint32_t v2 = 0;
};

struct TriMesh3D {
    std::vector<Vec3> verts;
    std::vector<TriIdx> tris;
    Vec3 bbox_min{};
    Vec3 bbox_max{};
    bool valid = false;
    std::wstring format_label;

    void recompute_bounds() {
        if (verts.empty() || tris.empty()) {
            bbox_min = Vec3{};
            bbox_max = Vec3{};
            valid = false;
            return;
        }
        Vec3 lo{std::numeric_limits<double>::infinity(),
                std::numeric_limits<double>::infinity(),
                std::numeric_limits<double>::infinity()};
        Vec3 hi{-std::numeric_limits<double>::infinity(),
                -std::numeric_limits<double>::infinity(),
                -std::numeric_limits<double>::infinity()};
        for (const auto& v : verts) {
            if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) continue;
            if (v.x < lo.x) lo.x = v.x;
            if (v.y < lo.y) lo.y = v.y;
            if (v.z < lo.z) lo.z = v.z;
            if (v.x > hi.x) hi.x = v.x;
            if (v.y > hi.y) hi.y = v.y;
            if (v.z > hi.z) hi.z = v.z;
        }
        if (!std::isfinite(lo.x)) {
            valid = false;
            return;
        }
        bbox_min = lo;
        bbox_max = hi;
        valid = true;
    }
};

struct ShellCadParams {
    int nominal_mode = 0; // 0=Plane(or External if nominal_path non-empty), 1=Cylinder, 2=Sphere, 3=Asphere, 4=ExternalMesh
    std::wstring nominal_path;
    bool enable_icp = true;
    double tol_um = 5.0;
};

struct ShellCadStudy {
    bool valid = false;
    int nominal_mode = 0;
    std::wstring nominal_label;
    bool icp_applied = false;
    double icp_rot_deg[3]{};
    double icp_trans_um[3]{};
    double rms_before_icp_um = 0.0;
    double rms_dev_um = 0.0;
    double mean_dev_um = 0.0;
    double max_pos_dev_um = 0.0;
    double max_neg_dev_um = 0.0;
    double tol_um = 5.0;
    double in_tol_pct = 0.0;
    double over_tol_pct = 0.0;
    double under_tol_pct = 0.0;
    std::vector<double> hist_centers_um;
    std::vector<double> hist_pct;
    std::vector<Vec3> disp_verts;
    std::vector<TriIdx> disp_tris;
    std::vector<double> disp_dev_um;
};

namespace detail {

inline constexpr double kPi = 3.14159265358979323846;
inline constexpr uint32_t kMaxMeshVerts = 2000000u;
inline constexpr uint32_t kMaxMeshTris = 4000000u;

inline Vec3 v_add(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 v_sub(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 v_mul(const Vec3& a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double v_dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 v_cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double v_len2(const Vec3& a) { return v_dot(a, a); }
inline Vec3 v_norm(const Vec3& a) {
    const double l = std::sqrt(v_len2(a));
    return (l > 1e-18) ? Vec3{a.x / l, a.y / l, a.z / l} : Vec3{0.0, 0.0, 1.0};
}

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

inline uint32_t read_u32_le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

inline void write_u32_le(uint8_t* p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFFu);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFFu);
    p[2] = static_cast<uint8_t>((v >> 16) & 0xFFu);
    p[3] = static_cast<uint8_t>((v >> 24) & 0xFFu);
}

struct VertKey {
    int64_t qx = 0, qy = 0, qz = 0;
    bool operator==(const VertKey& o) const {
        return qx == o.qx && qy == o.qy && qz == o.qz;
    }
};

struct VertKeyHash {
    size_t operator()(const VertKey& k) const {
        uint64_t h = 14695981039346656037ULL;
        auto mix = [&](int64_t v) {
            h ^= static_cast<uint64_t>(v);
            h *= 1099511628211ULL;
        };
        mix(k.qx); mix(k.qy); mix(k.qz);
        return static_cast<size_t>(h);
    }
};

inline uint32_t add_dedup_vertex(
    std::vector<Vec3>& verts,
    std::unordered_map<VertKey, uint32_t, VertKeyHash>& map,
    const Vec3& p
) {
    const VertKey k{
        static_cast<int64_t>(std::llround(p.x * 1e5)),
        static_cast<int64_t>(std::llround(p.y * 1e5)),
        static_cast<int64_t>(std::llround(p.z * 1e5))
    };
    auto it = map.find(k);
    if (it != map.end()) return it->second;
    const uint32_t idx = static_cast<uint32_t>(verts.size());
    verts.push_back(p);
    map.emplace(k, idx);
    return idx;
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

inline bool load_stl_bytes(const std::vector<uint8_t>& bytes, TriMesh3D& out) {
    if (bytes.size() < 20) return false;

    bool is_binary = false;
    if (bytes.size() >= 84) {
        const uint32_t tri_cnt = read_u32_le(bytes.data() + 80);
        const uint64_t expect_sz = 84ULL + static_cast<uint64_t>(tri_cnt) * 50ULL;
        if (tri_cnt >= 1 && tri_cnt <= kMaxMeshTris && expect_sz == bytes.size()) {
            const size_t probe_len = (std::min<size_t>)(bytes.size(), 512);
            std::string head(reinterpret_cast<const char*>(bytes.data()), probe_len);
            const std::string low = ascii_lower(head);
            if (low.find("facet normal") == std::string::npos) {
                is_binary = true;
            }
        }
    }

    if (is_binary) {
        const uint32_t tri_cnt = read_u32_le(bytes.data() + 80);
        if (tri_cnt == 0 || tri_cnt > kMaxMeshTris) return false;
        const uint64_t expect_sz = 84ULL + static_cast<uint64_t>(tri_cnt) * 50ULL;
        if (bytes.size() < expect_sz) return false;

        out.tris.reserve(tri_cnt);
        out.verts.reserve((std::min<size_t>)(static_cast<size_t>(tri_cnt) + 2, 262144));
        std::unordered_map<VertKey, uint32_t, VertKeyHash> vmap;
        vmap.reserve((std::min<size_t>)(static_cast<size_t>(tri_cnt), 262144));

        for (uint32_t t = 0; t < tri_cnt; ++t) {
            const uint8_t* rec = bytes.data() + 84ULL + static_cast<size_t>(t) * 50ULL;
            uint32_t idx[3]{};
            bool tri_ok = true;
            for (int k = 0; k < 3; ++k) {
                float f[3]{};
                std::memcpy(f, rec + 12ULL + static_cast<size_t>(k) * 12ULL, 12);
                if (!std::isfinite(f[0]) || !std::isfinite(f[1]) || !std::isfinite(f[2])) {
                    tri_ok = false;
                    break;
                }
                if (out.verts.size() >= kMaxMeshVerts) return false;
                idx[k] = add_dedup_vertex(out.verts, vmap, Vec3{f[0], f[1], f[2]});
            }
            if (tri_ok && idx[0] != idx[1] && idx[1] != idx[2] && idx[0] != idx[2]) {
                out.tris.push_back({idx[0], idx[1], idx[2]});
            }
        }
        out.format_label = L"Binary STL";
        out.recompute_bounds();
        return out.valid;
    }

    // ASCII STL
    std::string text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3);
    }
    for (unsigned char c : text) {
        if (c == 0) return false;
    }
    std::istringstream iss(text);
    std::string tok;
    std::unordered_map<VertKey, uint32_t, VertKeyHash> vmap;
    uint32_t tri_idx[3]{};
    int v_in_tri = 0;
    while (iss >> tok) {
        const std::string low = ascii_lower(tok);
        if (low == "vertex") {
            double x = 0.0, y = 0.0, z = 0.0;
            if (!(iss >> x >> y >> z)) return false;
            if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) continue;
            if (out.verts.size() >= kMaxMeshVerts) return false;
            tri_idx[v_in_tri++] = add_dedup_vertex(out.verts, vmap, Vec3{x, y, z});
            if (v_in_tri == 3) {
                if (out.tris.size() >= kMaxMeshTris) return false;
                if (tri_idx[0] != tri_idx[1] && tri_idx[1] != tri_idx[2] && tri_idx[0] != tri_idx[2]) {
                    out.tris.push_back({tri_idx[0], tri_idx[1], tri_idx[2]});
                }
                v_in_tri = 0;
            }
        } else if (low == "endloop") {
            v_in_tri = 0;
        }
    }
    out.format_label = L"ASCII STL";
    out.recompute_bounds();
    return out.valid;
}

inline bool load_obj_bytes(const std::vector<uint8_t>& bytes, TriMesh3D& out) {
    std::string text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3);
    }
    for (unsigned char c : text) {
        if (c == 0) return false;
    }
    std::istringstream iss(text);
    std::string line;
    while (std::getline(iss, line)) {
        const std::string t = trim_ascii(line);
        if (t.empty() || t[0] == '#') continue;
        std::istringstream ls(t);
        std::string tag;
        ls >> tag;
        if (tag == "v") {
            double x = 0.0, y = 0.0, z = 0.0;
            if (!(ls >> x >> y >> z)) continue;
            if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) continue;
            if (out.verts.size() >= kMaxMeshVerts) return false;
            out.verts.push_back({x, y, z});
        } else if (tag == "f") {
            std::vector<uint32_t> fidx;
            std::string vert_tok;
            while (ls >> vert_tok) {
                const size_t slash = vert_tok.find('/');
                const std::string num_s = (slash == std::string::npos) ? vert_tok : vert_tok.substr(0, slash);
                char* endp = nullptr;
                const long long raw_i = std::strtoll(num_s.c_str(), &endp, 10);
                if (endp == num_s.c_str() || *endp != '\0' || raw_i == 0) continue;
                int64_t idx = (raw_i > 0) ? (raw_i - 1) : (static_cast<int64_t>(out.verts.size()) + raw_i);
                if (idx < 0 || idx >= static_cast<int64_t>(out.verts.size())) continue;
                fidx.push_back(static_cast<uint32_t>(idx));
            }
            if (fidx.size() >= 3) {
                for (size_t k = 1; k + 1 < fidx.size(); ++k) {
                    if (out.tris.size() >= kMaxMeshTris) return false;
                    out.tris.push_back({fidx[0], fidx[k], fidx[k + 1]});
                }
            }
        }
    }
    out.format_label = L"Wavefront OBJ";
    out.recompute_bounds();
    return out.valid;
}

inline bool load_ply_bytes(const std::vector<uint8_t>& bytes, TriMesh3D& out) {
    if (bytes.size() < 24) return false;
    std::string raw(reinterpret_cast<const char*>(bytes.data()), (std::min<size_t>)(bytes.size(), 8192));
    if (ascii_lower(raw.substr(0, 3)) != "ply") return false;

    size_t hdr_end = std::string::npos;
    size_t body_off = 0;
    const size_t scan_lim = (std::min<size_t>)(bytes.size(), 32768);
    std::string hdr_scan(reinterpret_cast<const char*>(bytes.data()), scan_lim);
    const size_t eh_pos = hdr_scan.find("end_header");
    if (eh_pos == std::string::npos) return false;
    size_t nl = hdr_scan.find('\n', eh_pos);
    if (nl == std::string::npos) return false;
    hdr_end = eh_pos;
    body_off = nl + 1ULL;

    bool is_ascii = false;
    bool is_bin_le = false;
    uint32_t v_count = 0, f_count = 0;
    enum PropType { PT_NONE, PT_F32, PT_F64, PT_I32, PT_U32, PT_U8, PT_I8, PT_U16, PT_I16 };
    auto parse_ptype = [](const std::string& s) -> PropType {
        const std::string l = ascii_lower(s);
        if (l == "float" || l == "float32") return PT_F32;
        if (l == "double" || l == "float64") return PT_F64;
        if (l == "int" || l == "int32") return PT_I32;
        if (l == "uint" || l == "uint32") return PT_U32;
        if (l == "uchar" || l == "uint8") return PT_U8;
        if (l == "char" || l == "int8") return PT_I8;
        if (l == "ushort" || l == "uint16") return PT_U16;
        if (l == "short" || l == "int16") return PT_I16;
        return PT_NONE;
    };
    auto ptype_size = [](PropType pt) -> size_t {
        switch (pt) {
        case PT_F32: case PT_I32: case PT_U32: return 4ULL;
        case PT_F64: return 8ULL;
        case PT_U16: case PT_I16: return 2ULL;
        case PT_U8:  case PT_I8:  return 1ULL;
        default: return 0ULL;
        }
    };

    struct VProp { std::string name; PropType type; };
    std::vector<VProp> vprops;
    int px_idx = -1, py_idx = -1, pz_idx = -1;
    PropType face_cnt_t = PT_U8, face_idx_t = PT_I32;
    int cur_elem = 0; // 1=vertex, 2=face, 3=other

    std::istringstream hiss(hdr_scan.substr(0, hdr_end));
    std::string line;
    while (std::getline(hiss, line)) {
        const std::string t = trim_ascii(line);
        if (t.empty()) continue;
        std::istringstream ls(t);
        std::string k;
        ls >> k;
        k = ascii_lower(k);
        if (k == "format") {
            std::string fmt;
            ls >> fmt;
            fmt = ascii_lower(fmt);
            if (fmt == "ascii") is_ascii = true;
            else if (fmt == "binary_little_endian") is_bin_le = true;
            else return false;
        } else if (k == "element") {
            std::string ename;
            uint64_t cnt = 0;
            ls >> ename >> cnt;
            ename = ascii_lower(ename);
            if (ename == "vertex") {
                if (cnt == 0 || cnt > kMaxMeshVerts) return false;
                v_count = static_cast<uint32_t>(cnt);
                cur_elem = 1;
            } else if (ename == "face") {
                if (cnt > kMaxMeshTris) return false;
                f_count = static_cast<uint32_t>(cnt);
                cur_elem = 2;
            } else {
                cur_elem = 3;
            }
        } else if (k == "property") {
            if (cur_elem == 1) {
                std::string ts, pname;
                ls >> ts >> pname;
                const PropType pt = parse_ptype(ts);
                if (pt == PT_NONE) return false;
                pname = ascii_lower(pname);
                if (pname == "x") px_idx = static_cast<int>(vprops.size());
                else if (pname == "y") py_idx = static_cast<int>(vprops.size());
                else if (pname == "z") pz_idx = static_cast<int>(vprops.size());
                vprops.push_back({pname, pt});
            } else if (cur_elem == 2) {
                std::string tok1, tok2, tok3;
                ls >> tok1 >> tok2 >> tok3;
                if (ascii_lower(tok1) == "list") {
                    face_cnt_t = parse_ptype(tok2);
                    face_idx_t = parse_ptype(tok3);
                    if (face_cnt_t == PT_NONE || face_idx_t == PT_NONE) return false;
                }
            }
        }
    }
    if ((!is_ascii && !is_bin_le) || v_count == 0 || f_count == 0 || px_idx < 0 || py_idx < 0 || pz_idx < 0) {
        return false;
    }

    if (is_ascii) {
        std::string body(reinterpret_cast<const char*>(bytes.data() + body_off), bytes.size() - body_off);
        std::istringstream biss(body);
        out.verts.reserve(v_count);
        for (uint32_t i = 0; i < v_count; ++i) {
            if (!std::getline(biss, line)) return false;
            std::istringstream ls(line);
            double coords[3]{};
            for (int p = 0; p < static_cast<int>(vprops.size()); ++p) {
                double val = 0.0;
                if (!(ls >> val)) return false;
                if (p == px_idx) coords[0] = val;
                else if (p == py_idx) coords[1] = val;
                else if (p == pz_idx) coords[2] = val;
            }
            out.verts.push_back({coords[0], coords[1], coords[2]});
        }
        out.tris.reserve(f_count);
        for (uint32_t i = 0; i < f_count; ++i) {
            if (!std::getline(biss, line)) break;
            std::istringstream ls(line);
            int cnt = 0;
            if (!(ls >> cnt) || cnt < 3 || cnt > 1024) continue;
            std::vector<uint32_t> fidx(static_cast<size_t>(cnt));
            bool ok = true;
            for (int k = 0; k < cnt; ++k) {
                long long vi = -1;
                if (!(ls >> vi) || vi < 0 || vi >= static_cast<long long>(out.verts.size())) {
                    ok = false;
                    break;
                }
                fidx[static_cast<size_t>(k)] = static_cast<uint32_t>(vi);
            }
            if (!ok) continue;
            for (int k = 1; k + 1 < cnt; ++k) {
                if (out.tris.size() >= kMaxMeshTris) return false;
                out.tris.push_back({fidx[0], fidx[static_cast<size_t>(k)], fidx[static_cast<size_t>(k + 1)]});
            }
        }
        out.format_label = L"ASCII PLY";
        out.recompute_bounds();
        return out.valid;
    }

    // Binary Little-Endian PLY
    size_t v_stride = 0;
    for (const auto& vp : vprops) v_stride += ptype_size(vp.type);
    const size_t cnt_sz = ptype_size(face_cnt_t);
    const size_t idx_sz = ptype_size(face_idx_t);
    if (v_stride == 0 || cnt_sz == 0 || idx_sz == 0) return false;
    const uint64_t min_vbytes = static_cast<uint64_t>(v_count) * v_stride;
    const uint64_t min_fbytes = static_cast<uint64_t>(f_count) * (cnt_sz + 3ULL * idx_sz);
    if (bytes.size() - body_off < min_vbytes + min_fbytes) return false;

    auto read_val_as_double = [](const uint8_t* p, PropType pt) -> double {
        switch (pt) {
        case PT_F32: { float v = 0; std::memcpy(&v, p, 4); return v; }
        case PT_F64: { double v = 0; std::memcpy(&v, p, 8); return v; }
        case PT_I32: { int32_t v = 0; std::memcpy(&v, p, 4); return static_cast<double>(v); }
        case PT_U32: { return static_cast<double>(read_u32_le(p)); }
        case PT_U8:  return static_cast<double>(p[0]);
        case PT_I8:  return static_cast<double>(static_cast<int8_t>(p[0]));
        case PT_U16: { uint16_t v = static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8); return v; }
        case PT_I16: { int16_t v = 0; std::memcpy(&v, p, 2); return v; }
        default: return 0.0;
        }
    };
    auto read_uint_val = [](const uint8_t* p, PropType pt) -> uint64_t {
        switch (pt) {
        case PT_U8:  return p[0];
        case PT_I8:  return static_cast<uint64_t>(std::max<int>(0, static_cast<int8_t>(p[0])));
        case PT_U16: return static_cast<uint64_t>(p[0]) | (static_cast<uint64_t>(p[1]) << 8);
        case PT_I16: { int16_t v = 0; std::memcpy(&v, p, 2); return (v >= 0) ? static_cast<uint64_t>(v) : 0ULL; }
        case PT_U32: return read_u32_le(p);
        case PT_I32: { int32_t v = 0; std::memcpy(&v, p, 4); return (v >= 0) ? static_cast<uint64_t>(v) : 0ULL; }
        default: return 0ULL;
        }
    };

    size_t pos = body_off;
    out.verts.reserve(v_count);
    for (uint32_t i = 0; i < v_count; ++i) {
        if (pos + v_stride > bytes.size()) return false;
        double coords[3]{};
        size_t off = pos;
        for (int p = 0; p < static_cast<int>(vprops.size()); ++p) {
            const double val = read_val_as_double(bytes.data() + off, vprops[static_cast<size_t>(p)].type);
            if (p == px_idx) coords[0] = val;
            else if (p == py_idx) coords[1] = val;
            else if (p == pz_idx) coords[2] = val;
            off += ptype_size(vprops[static_cast<size_t>(p)].type);
        }
        out.verts.push_back({coords[0], coords[1], coords[2]});
        pos += v_stride;
    }

    out.tris.reserve(f_count);
    for (uint32_t i = 0; i < f_count; ++i) {
        if (pos + cnt_sz > bytes.size()) return false;
        const uint64_t cnt = read_uint_val(bytes.data() + pos, face_cnt_t);
        pos += cnt_sz;
        if (cnt < 3 || cnt > 1024 || pos + cnt * idx_sz > bytes.size()) return false;
        std::vector<uint32_t> fidx(static_cast<size_t>(cnt));
        bool ok = true;
        for (uint64_t k = 0; k < cnt; ++k) {
            const uint64_t vi = read_uint_val(bytes.data() + pos, face_idx_t);
            pos += idx_sz;
            if (vi >= out.verts.size()) ok = false;
            else fidx[static_cast<size_t>(k)] = static_cast<uint32_t>(vi);
        }
        if (!ok) continue;
        for (uint64_t k = 1; k + 1 < cnt; ++k) {
            if (out.tris.size() >= kMaxMeshTris) return false;
            out.tris.push_back({fidx[0], fidx[static_cast<size_t>(k)], fidx[static_cast<size_t>(k + 1)]});
        }
    }
    out.format_label = L"Binary PLY";
    out.recompute_bounds();
    return out.valid;
}

inline Vec3 closest_point_on_triangle(
    const Vec3& p,
    const Vec3& a,
    const Vec3& b,
    const Vec3& c
) {
    const Vec3 ab = v_sub(b, a);
    const Vec3 ac = v_sub(c, a);
    const Vec3 ap = v_sub(p, a);
    const double d1 = v_dot(ab, ap);
    const double d2 = v_dot(ac, ap);
    if (d1 <= 0.0 && d2 <= 0.0) return a;

    const Vec3 bp = v_sub(p, b);
    const double d3 = v_dot(ab, bp);
    const double d4 = v_dot(ac, bp);
    if (d3 >= 0.0 && d4 <= d3) return b;

    const double vc = d1 * d4 - d3 * d2;
    if (vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0) {
        const double v = d1 / (d1 - d3);
        return v_add(a, v_mul(ab, v));
    }

    const Vec3 cp = v_sub(p, c);
    const double d5 = v_dot(ab, cp);
    const double d6 = v_dot(ac, cp);
    if (d6 >= 0.0 && d5 <= d6) return c;

    const double vb = d5 * d2 - d1 * d6;
    if (vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0) {
        const double w = d2 / (d2 - d6);
        return v_add(a, v_mul(ac, w));
    }

    const double va = d3 * d6 - d5 * d4;
    if (va <= 0.0 && (d4 - d3) >= 0.0 && (d5 - d6) >= 0.0) {
        const double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        return v_add(b, v_mul(v_sub(c, b), w));
    }

    const double denom = 1.0 / (va + vb + vc);
    const double v = vb * denom;
    const double w = vc * denom;
    return v_add(a, v_add(v_mul(ab, v), v_mul(ac, w)));
}

class SpatialTriGrid {
public:
    static constexpr int kBins = 32;
    const TriMesh3D* mesh = nullptr;
    std::vector<Vec3> tri_normals;
    std::vector<Vec3> vert_normals;
    std::vector<uint32_t> cell_offsets;
    std::vector<uint32_t> cell_tris;
    double min_x = 0.0, min_y = 0.0, cell_x = 1.0, cell_y = 1.0;

    void build(const TriMesh3D& m) {
        mesh = &m;
        constexpr size_t kTotalCells = static_cast<size_t>(kBins) * kBins;
        tri_normals.resize(m.tris.size());
        vert_normals.assign(m.verts.size(), Vec3{0.0, 0.0, 0.0});

        min_x = m.bbox_min.x;
        min_y = m.bbox_min.y;
        const double span_x = (std::max)(m.bbox_max.x - m.bbox_min.x, 1e-6);
        const double span_y = (std::max)(m.bbox_max.y - m.bbox_min.y, 1e-6);
        cell_x = span_x / static_cast<double>(kBins);
        cell_y = span_y / static_cast<double>(kBins);

        std::vector<uint32_t> counts(kTotalCells, 0);
        struct TriBox { int ix0, ix1, iy0, iy1; };
        std::vector<TriBox> boxes(m.tris.size());

        double sum_nz = 0.0;
        for (size_t ti = 0; ti < m.tris.size(); ++ti) {
            const auto& t = m.tris[ti];
            const Vec3& a = m.verts[t.v0];
            const Vec3& b = m.verts[t.v1];
            const Vec3& c = m.verts[t.v2];
            Vec3 n = v_norm(v_cross(v_sub(b, a), v_sub(c, a)));
            tri_normals[ti] = n;
            sum_nz += n.z;
            vert_normals[t.v0] = v_add(vert_normals[t.v0], n);
            vert_normals[t.v1] = v_add(vert_normals[t.v1], n);
            vert_normals[t.v2] = v_add(vert_normals[t.v2], n);

            const double tmin_x = (std::min)({a.x, b.x, c.x});
            const double tmax_x = (std::max)({a.x, b.x, c.x});
            const double tmin_y = (std::min)({a.y, b.y, c.y});
            const double tmax_y = (std::max)({a.y, b.y, c.y});
            const int ix0 = (std::clamp)(static_cast<int>(std::floor((tmin_x - min_x) / cell_x)), 0, kBins - 1);
            const int ix1 = (std::clamp)(static_cast<int>(std::floor((tmax_x - min_x) / cell_x)), 0, kBins - 1);
            const int iy0 = (std::clamp)(static_cast<int>(std::floor((tmin_y - min_y) / cell_y)), 0, kBins - 1);
            const int iy1 = (std::clamp)(static_cast<int>(std::floor((tmax_y - min_y) / cell_y)), 0, kBins - 1);
            boxes[ti] = {ix0, ix1, iy0, iy1};
            for (int iy = iy0; iy <= iy1; ++iy) {
                for (int ix = ix0; ix <= ix1; ++ix) {
                    ++counts[static_cast<size_t>(iy) * kBins + static_cast<size_t>(ix)];
                }
            }
        }
        const bool flip = (sum_nz < 0.0);
        if (flip) {
            for (auto& n : tri_normals) n = v_mul(n, -1.0);
            for (auto& vn : vert_normals) vn = v_mul(vn, -1.0);
        }
        for (auto& vn : vert_normals) vn = v_norm(vn);

        cell_offsets.assign(kTotalCells + 1ULL, 0);
        for (size_t c = 0; c < kTotalCells; ++c) {
            cell_offsets[c + 1ULL] = cell_offsets[c] + counts[c];
        }
        cell_tris.resize(cell_offsets[kTotalCells]);
        std::vector<uint32_t> write_pos = cell_offsets;
        for (size_t ti = 0; ti < m.tris.size(); ++ti) {
            const auto& bx = boxes[ti];
            for (int iy = bx.iy0; iy <= bx.iy1; ++iy) {
                for (int ix = bx.ix0; ix <= bx.ix1; ++ix) {
                    const size_t c = static_cast<size_t>(iy) * kBins + static_cast<size_t>(ix);
                    cell_tris[write_pos[c]++] = static_cast<uint32_t>(ti);
                }
            }
        }
    }

    double signed_closest(const Vec3& p, Vec3& out_q, Vec3& out_n) const {
        if (!mesh || mesh->tris.empty()) {
            out_q = p;
            out_n = Vec3{0.0, 0.0, 1.0};
            return 0.0;
        }
        const int cx = (std::clamp)(static_cast<int>(std::floor((p.x - min_x) / cell_x)), 0, kBins - 1);
        const int cy = (std::clamp)(static_cast<int>(std::floor((p.y - min_y) / cell_y)), 0, kBins - 1);

        double best_d2 = std::numeric_limits<double>::infinity();
        uint32_t best_ti = 0;
        Vec3 best_q = mesh->verts[0];
        bool found = false;

        auto eval_bin = [&](int bx, int by) {
            const size_t c = static_cast<size_t>(by) * kBins + static_cast<size_t>(bx);
            const uint32_t beg = cell_offsets[c];
            const uint32_t end = cell_offsets[c + 1ULL];
            for (uint32_t pos = beg; pos < end; ++pos) {
                const uint32_t ti = cell_tris[pos];
                const auto& t = mesh->tris[ti];
                const Vec3 q = closest_point_on_triangle(p, mesh->verts[t.v0], mesh->verts[t.v1], mesh->verts[t.v2]);
                const double d2 = v_len2(v_sub(p, q));
                if (d2 < best_d2) {
                    best_d2 = d2;
                    best_ti = ti;
                    best_q = q;
                    found = true;
                }
            }
        };

        for (int r = 0; r < kBins; ++r) {
            const int x0 = (std::max)(0, cx - r), x1 = (std::min)(kBins - 1, cx + r);
            const int y0 = (std::max)(0, cy - r), y1 = (std::min)(kBins - 1, cy + r);
            if (r == 0) {
                eval_bin(cx, cy);
            } else {
                for (int x = x0; x <= x1; ++x) {
                    eval_bin(x, y0);
                    if (y1 != y0) eval_bin(x, y1);
                }
                for (int y = y0 + 1; y < y1; ++y) {
                    eval_bin(x0, y);
                    if (x1 != x0) eval_bin(x1, y);
                }
            }
            if (found) {
                const double dx_l = (cx - r > 0) ? (p.x - (min_x + static_cast<double>(cx - r) * cell_x)) : 1e30;
                const double dx_r = (cx + r + 1 < kBins) ? ((min_x + static_cast<double>(cx + r + 1) * cell_x) - p.x) : 1e30;
                const double dy_b = (cy - r > 0) ? (p.y - (min_y + static_cast<double>(cy - r) * cell_y)) : 1e30;
                const double dy_t = (cy + r + 1 < kBins) ? ((min_y + static_cast<double>(cy + r + 1) * cell_y) - p.y) : 1e30;
                const double min_out = (std::max)(0.0, (std::min)({dx_l, dx_r, dy_b, dy_t}));
                if (best_d2 <= min_out * min_out) break;
                if (r >= 2 && min_out > 0.0) {
                    // Check if even next ring is already larger than sqrt(best_d2)
                    if (r >= 4) break;
                }
            }
        }
        if (!found) {
            for (size_t ti = 0; ti < mesh->tris.size(); ++ti) {
                const auto& t = mesh->tris[ti];
                const Vec3 q = closest_point_on_triangle(p, mesh->verts[t.v0], mesh->verts[t.v1], mesh->verts[t.v2]);
                const double d2 = v_len2(v_sub(p, q));
                if (d2 < best_d2) {
                    best_d2 = d2;
                    best_ti = static_cast<uint32_t>(ti);
                    best_q = q;
                    found = true;
                }
            }
        }

        const auto& bt = mesh->tris[best_ti];
        const Vec3 n_avg = v_norm(v_add(vert_normals[bt.v0], v_add(vert_normals[bt.v1], vert_normals[bt.v2])));
        out_q = best_q;
        out_n = n_avg;
        const Vec3 diff = v_sub(p, best_q);
        const double dist = std::sqrt((std::max)(0.0, best_d2));
        return (v_dot(diff, n_avg) >= 0.0) ? dist : -dist;
    }
};

struct Mat3 {
    double m[3][3]{{1,0,0},{0,1,0},{0,0,1}};
};

inline Mat3 mat3_mul(const Mat3& a, const Mat3& b) {
    Mat3 r{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
        }
    }
    return r;
}

inline Vec3 mat3_vec(const Mat3& a, const Vec3& v) {
    return {
        a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z,
        a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z,
        a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z
    };
}

// Horn (1987) 4x4 symmetric quaternion eigensolver -> guaranteed det(R) == +1
inline Mat3 horn_rotation_3x3(const double H[3][3]) {
    const double Sxx = H[0][0], Sxy = H[0][1], Sxz = H[0][2];
    const double Syx = H[1][0], Syy = H[1][1], Syz = H[1][2];
    const double Szx = H[2][0], Szy = H[2][1], Szz = H[2][2];

    double N[4][4] = {
        { Sxx + Syy + Szz,  Syz - Szy,        Szx - Sxz,        Sxy - Syx },
        { Syz - Szy,        Sxx - Syy - Szz,  Sxy + Syx,        Szx + Sxz },
        { Szx - Sxz,        Sxy + Syx,       -Sxx + Syy - Szz,  Syz + Szy },
        { Sxy - Syx,        Szx + Sxz,        Syz + Szy,       -Sxx - Syy + Szz }
    };
    double V[4][4] = {
        {1,0,0,0}, {0,1,0,0}, {0,0,1,0}, {0,0,0,1}
    };

    for (int sweep = 0; sweep < 25; ++sweep) {
        int p = 0, q = 1;
        double mx = 0.0;
        for (int i = 0; i < 4; ++i) {
            for (int j = i + 1; j < 4; ++j) {
                if (std::abs(N[i][j]) > mx) {
                    mx = std::abs(N[i][j]);
                    p = i;
                    q = j;
                }
            }
        }
        if (mx < 1e-14) break;
        const double app = N[p][p], aqq = N[q][q], apq = N[p][q];
        const double tau = (aqq - app) / (2.0 * apq);
        const double t = (tau >= 0.0)
            ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
            : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
        const double c = 1.0 / std::sqrt(1.0 + t * t);
        const double s = t * c;

        N[p][p] = app - t * apq;
        N[q][q] = aqq + t * apq;
        N[p][q] = N[q][p] = 0.0;
        for (int r = 0; r < 4; ++r) {
            if (r == p || r == q) continue;
            const double nrp = c * N[r][p] - s * N[r][q];
            const double nrq = s * N[r][p] + c * N[r][q];
            N[r][p] = N[p][r] = nrp;
            N[r][q] = N[q][r] = nrq;
        }
        for (int r = 0; r < 4; ++r) {
            const double vrp = c * V[r][p] - s * V[r][q];
            const double vrq = s * V[r][p] + c * V[r][q];
            V[r][p] = vrp;
            V[r][q] = vrq;
        }
    }

    int best = 0;
    for (int i = 1; i < 4; ++i) {
        if (N[i][i] > N[best][best]) best = i;
    }
    const double qw = V[0][best], qx = V[1][best], qy = V[2][best], qz = V[3][best];
    Mat3 R{};
    R.m[0][0] = qw * qw + qx * qx - qy * qy - qz * qz;
    R.m[0][1] = 2.0 * (qx * qy - qw * qz);
    R.m[0][2] = 2.0 * (qx * qz + qw * qy);
    R.m[1][0] = 2.0 * (qx * qy + qw * qz);
    R.m[1][1] = qw * qw - qx * qx + qy * qy - qz * qz;
    R.m[1][2] = 2.0 * (qy * qz - qw * qx);
    R.m[2][0] = 2.0 * (qx * qz - qw * qy);
    R.m[2][1] = 2.0 * (qy * qz + qw * qx);
    R.m[2][2] = qw * qw - qx * qx - qy * qy + qz * qz;
    return R;
}

inline void build_analytic_nominal_mesh(
    const TriMesh3D& meas,
    int mode,
    TriMesh3D& out_nom,
    std::wstring& out_label
) {
    // Fit analytic primitive (0=Plane, 1=Cylinder, 2=Sphere, 3=Asphere) over meas vertices
    const size_t n = meas.verts.size();
    std::vector<Vec3> pts;
    const size_t step = (std::max<size_t>)(1, n / 1024);
    pts.reserve(1024);
    for (size_t i = 0; i < n; i += step) pts.push_back(meas.verts[i]);

    // Fit OLS plane z = a*x + b*y + c
    double sx = 0, sy = 0, sz = 0, sxx = 0, syy = 0, sxy = 0, sxz = 0, syz = 0;
    for (const auto& p : pts) {
        sx += p.x; sy += p.y; sz += p.z;
        sxx += p.x * p.x; syy += p.y * p.y; sxy += p.x * p.y;
        sxz += p.x * p.z; syz += p.y * p.z;
    }
    const double fn = static_cast<double>((std::max<size_t>)(1, pts.size()));
    const double mx = sx / fn, my = sy / fn, mz = sz / fn;
    const double cxx = sxx - fn * mx * mx, cyy = syy - fn * my * my, cxy = sxy - fn * mx * my;
    const double cxz = sxz - fn * mx * mz, cyz = syz - fn * my * mz;
    const double det = cxx * cyy - cxy * cxy;
    double pa = 0.0, pb = 0.0, pc = mz;
    if (std::abs(det) > 1e-18) {
        pa = (cxz * cyy - cyz * cxy) / det;
        pb = (cxx * cyz - cxy * cxz) / det;
        pc = mz - pa * mx - pb * my;
    }

    const double span_x = (std::max)(meas.bbox_max.x - meas.bbox_min.x, 1e-3);
    const double span_y = (std::max)(meas.bbox_max.y - meas.bbox_min.y, 1e-3);
    const double pad_x = 0.05 * span_x, pad_y = 0.05 * span_y;
    const double x0 = meas.bbox_min.x - pad_x, x1 = meas.bbox_max.x + pad_x;
    const double y0 = meas.bbox_min.y - pad_y, y1 = meas.bbox_max.y + pad_y;

    double k_x = 0.0, k_y = 0.0, k_q = 0.0;
    if (mode == 1) { // Cylinder along Y (quadratic fit along X)
        out_label = L"解析柱面 (Cylinder)";
        double num = 0.0, den = 0.0;
        for (const auto& p : pts) {
            const double dx = p.x - mx;
            const double dz = p.z - (pa * p.x + pb * p.y + pc);
            num += dx * dx * dz;
            den += dx * dx * dx * dx;
        }
        k_x = (den > 1e-18) ? (num / den) : 0.0;
    } else if (mode == 2) { // Sphere
        out_label = L"解析球面 (Sphere)";
        double num = 0.0, den = 0.0;
        for (const auto& p : pts) {
            const double r2 = (p.x - mx) * (p.x - mx) + (p.y - my) * (p.y - my);
            const double dz = p.z - (pa * p.x + pb * p.y + pc);
            num += r2 * dz;
            den += r2 * r2;
        }
        k_x = k_y = (den > 1e-18) ? (num / den) : 0.0;
    } else if (mode == 3) { // Asphere (r^2 + r^4)
        out_label = L"解析非球面 (Asphere)";
        double s22 = 0.0, s24 = 0.0, s44 = 0.0, sz2 = 0.0, sz4 = 0.0;
        for (const auto& p : pts) {
            const double r2 = (p.x - mx) * (p.x - mx) + (p.y - my) * (p.y - my);
            const double r4 = r2 * r2;
            const double dz = p.z - (pa * p.x + pb * p.y + pc);
            s22 += r4; s24 += r2 * r4; s44 += r4 * r4;
            sz2 += r2 * dz; sz4 += r4 * dz;
        }
        const double d = s22 * s44 - s24 * s24;
        if (std::abs(d) > 1e-24) {
            k_x = k_y = (sz2 * s44 - sz4 * s24) / d;
            k_q = (s22 * sz4 - s24 * sz2) / d;
        }
    } else {
        out_label = L"拟合基准平面 (Plane)";
    }

    constexpr int kG = 48;
    out_nom.verts.clear();
    out_nom.tris.clear();
    out_nom.verts.reserve(static_cast<size_t>(kG) * kG);
    out_nom.tris.reserve(static_cast<size_t>(kG - 1) * (kG - 1) * 2);
    for (int iy = 0; iy < kG; ++iy) {
        const double py = y0 + (y1 - y0) * static_cast<double>(iy) / static_cast<double>(kG - 1);
        for (int ix = 0; ix < kG; ++ix) {
            const double px = x0 + (x1 - x0) * static_cast<double>(ix) / static_cast<double>(kG - 1);
            const double dx = px - mx, dy = py - my;
            const double r2 = dx * dx + dy * dy;
            const double pz = pa * px + pb * py + pc + k_x * dx * dx + k_y * dy * dy + k_q * r2 * r2;
            out_nom.verts.push_back({px, py, pz});
        }
    }
    for (int iy = 0; iy < kG - 1; ++iy) {
        for (int ix = 0; ix < kG - 1; ++ix) {
            const uint32_t i00 = static_cast<uint32_t>(iy * kG + ix);
            const uint32_t i01 = i00 + 1;
            const uint32_t i10 = i00 + static_cast<uint32_t>(kG);
            const uint32_t i11 = i10 + 1;
            out_nom.tris.push_back({i00, i01, i11});
            out_nom.tris.push_back({i00, i11, i10});
        }
    }
    out_nom.format_label = out_label;
    out_nom.recompute_bounds();
}

} // namespace detail

inline bool LoadMesh3D(const std::wstring& path, TriMesh3D& out) {
    try {
        out = TriMesh3D{};
        std::vector<uint8_t> bytes;
        if (!detail::read_file_bytes(path, bytes)) return false;

        std::wstring ext;
        const size_t dot = path.find_last_of(L'.');
        if (dot != std::wstring::npos) {
            ext = path.substr(dot);
            for (wchar_t& c : ext) c = static_cast<wchar_t>(std::towlower(c));
        }

        TriMesh3D tmp;
        bool ok = false;
        if (ext == L".stl") ok = detail::load_stl_bytes(bytes, tmp);
        else if (ext == L".obj") ok = detail::load_obj_bytes(bytes, tmp);
        else if (ext == L".ply") ok = detail::load_ply_bytes(bytes, tmp);
        else {
            if (bytes.size() >= 3 && bytes[0] == 'p' && bytes[1] == 'l' && bytes[2] == 'y') {
                ok = detail::load_ply_bytes(bytes, tmp);
            } else {
                ok = detail::load_stl_bytes(bytes, tmp);
            }
        }
        if (!ok || !tmp.valid) return false;
        out = std::move(tmp);
        return true;
    } catch (...) {
        out = TriMesh3D{};
        return false;
    }
}

inline bool SaveStlBinary(const std::wstring& path, const TriMesh3D& mesh) {
    if (path.empty() || !mesh.valid || mesh.tris.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;

    uint8_t hdr[84]{};
    const char tag[] = "MountainsLab Portable Binary STL";
    std::memcpy(hdr, tag, sizeof(tag) - 1);
    detail::write_u32_le(hdr + 80, static_cast<uint32_t>(mesh.tris.size()));
    bool ok = (fwrite(hdr, 1, 84, fp) == 84);

    uint8_t rec[50]{};
    for (size_t i = 0; i < mesh.tris.size() && ok; ++i) {
        const auto& t = mesh.tris[i];
        if (t.v0 >= mesh.verts.size() || t.v1 >= mesh.verts.size() || t.v2 >= mesh.verts.size()) {
            ok = false;
            break;
        }
        const Vec3& a = mesh.verts[t.v0];
        const Vec3& b = mesh.verts[t.v1];
        const Vec3& c = mesh.verts[t.v2];
        const Vec3 n = detail::v_norm(detail::v_cross(detail::v_sub(b, a), detail::v_sub(c, a)));
        const float vals[12] = {
            static_cast<float>(n.x), static_cast<float>(n.y), static_cast<float>(n.z),
            static_cast<float>(a.x), static_cast<float>(a.y), static_cast<float>(a.z),
            static_cast<float>(b.x), static_cast<float>(b.y), static_cast<float>(b.z),
            static_cast<float>(c.x), static_cast<float>(c.y), static_cast<float>(c.z)
        };
        std::memcpy(rec, vals, 48);
        rec[48] = 0; rec[49] = 0;
        ok = (fwrite(rec, 1, 50, fp) == 50);
    }
    fclose(fp);
    return ok;
}

inline bool SaveStlAscii(const std::wstring& path, const TriMesh3D& mesh) {
    if (path.empty() || !mesh.valid || mesh.tris.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "solid MountainsLab_Mesh\n";
    for (const auto& t : mesh.tris) {
        if (t.v0 >= mesh.verts.size() || t.v1 >= mesh.verts.size() || t.v2 >= mesh.verts.size()) continue;
        const Vec3& a = mesh.verts[t.v0];
        const Vec3& b = mesh.verts[t.v1];
        const Vec3& c = mesh.verts[t.v2];
        const Vec3 n = detail::v_norm(detail::v_cross(detail::v_sub(b, a), detail::v_sub(c, a)));
        oss << "  facet normal " << n.x << " " << n.y << " " << n.z << "\n"
            << "    outer loop\n"
            << "      vertex " << a.x << " " << a.y << " " << a.z << "\n"
            << "      vertex " << b.x << " " << b.y << " " << b.z << "\n"
            << "      vertex " << c.x << " " << c.y << " " << c.z << "\n"
            << "    endloop\n"
            << "  endfacet\n";
    }
    oss << "endsolid MountainsLab_Mesh\n";
    const std::string body = oss.str();
    const size_t nw = fwrite(body.data(), 1, body.size(), fp);
    fclose(fp);
    return nw == body.size();
}

inline bool SaveObj(const std::wstring& path, const TriMesh3D& mesh) {
    if (path.empty() || !mesh.valid || mesh.tris.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "# MountainsLab Portable OBJ\n";
    for (const auto& v : mesh.verts) {
        oss << "v " << v.x << " " << v.y << " " << v.z << "\n";
    }
    for (const auto& t : mesh.tris) {
        oss << "f " << (t.v0 + 1) << " " << (t.v1 + 1) << " " << (t.v2 + 1) << "\n";
    }
    const std::string body = oss.str();
    const size_t nw = fwrite(body.data(), 1, body.size(), fp);
    fclose(fp);
    return nw == body.size();
}

inline bool SavePly(const std::wstring& path, const TriMesh3D& mesh, bool binary_le = false) {
    if (path.empty() || !mesh.valid || mesh.tris.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream hdr;
    hdr << "ply\n"
        << "format " << (binary_le ? "binary_little_endian 1.0" : "ascii 1.0") << "\n"
        << "element vertex " << mesh.verts.size() << "\n"
        << "property float x\nproperty float y\nproperty float z\n"
        << "element face " << mesh.tris.size() << "\n"
        << "property list uchar int vertex_indices\n"
        << "end_header\n";
    const std::string hstr = hdr.str();
    bool ok = (fwrite(hstr.data(), 1, hstr.size(), fp) == hstr.size());
    if (!binary_le) {
        std::ostringstream oss;
        for (const auto& v : mesh.verts) {
            oss << v.x << " " << v.y << " " << v.z << "\n";
        }
        for (const auto& t : mesh.tris) {
            oss << "3 " << t.v0 << " " << t.v1 << " " << t.v2 << "\n";
        }
        const std::string bstr = oss.str();
        ok = ok && (fwrite(bstr.data(), 1, bstr.size(), fp) == bstr.size());
    } else {
        for (const auto& v : mesh.verts) {
            if (!ok) break;
            const float xyz[3] = {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
            ok = (fwrite(xyz, 4, 3, fp) == 3);
        }
        for (const auto& t : mesh.tris) {
            if (!ok) break;
            uint8_t cnt = 3;
            uint8_t idx_bytes[12]{};
            detail::write_u32_le(idx_bytes, t.v0);
            detail::write_u32_le(idx_bytes + 4, t.v1);
            detail::write_u32_le(idx_bytes + 8, t.v2);
            ok = (fwrite(&cnt, 1, 1, fp) == 1) && (fwrite(idx_bytes, 1, 12, fp) == 12);
        }
    }
    fclose(fp);
    return ok;
}

inline bool GridToTriMesh(
    const double* z_um,
    int nx,
    int ny,
    double dx_um,
    double dy_um,
    TriMesh3D& out,
    int max_dim = 88
) {
    out = TriMesh3D{};
    if (!z_um || nx < 2 || ny < 2) return false;
    const double dx_s = (std::isfinite(dx_um) && dx_um > 0.0) ? dx_um : 1.0;
    const double dy_s = (std::isfinite(dy_um) && dy_um > 0.0) ? dy_um : dx_s;
    const int wn = (std::min)(nx, (std::max)(2, max_dim));
    const int hn = (std::min)(ny, (std::max)(2, max_dim));

    std::vector<int> grid_vidx(static_cast<size_t>(wn) * hn, -1);
    out.verts.reserve(static_cast<size_t>(wn) * hn);
    for (int y = 0; y < hn; ++y) {
        const int sy = (hn > 1)
            ? static_cast<int>(std::llround(static_cast<double>(y) * (ny - 1) / static_cast<double>(hn - 1)))
            : 0;
        const double py = static_cast<double>(sy) * dy_s;
        for (int x = 0; x < wn; ++x) {
            const int sx = (wn > 1)
                ? static_cast<int>(std::llround(static_cast<double>(x) * (nx - 1) / static_cast<double>(wn - 1)))
                : 0;
            const double zv = z_um[static_cast<size_t>(sy) * static_cast<size_t>(nx) + static_cast<size_t>(sx)];
            if (!std::isfinite(zv)) continue;
            const int vid = static_cast<int>(out.verts.size());
            grid_vidx[static_cast<size_t>(y) * wn + x] = vid;
            out.verts.push_back({static_cast<double>(sx) * dx_s, py, zv});
        }
    }
    out.tris.reserve(static_cast<size_t>(wn - 1) * (hn - 1) * 2);
    for (int y = 0; y < hn - 1; ++y) {
        for (int x = 0; x < wn - 1; ++x) {
            const int v00 = grid_vidx[static_cast<size_t>(y) * wn + x];
            const int v01 = grid_vidx[static_cast<size_t>(y) * wn + (x + 1)];
            const int v10 = grid_vidx[static_cast<size_t>(y + 1) * wn + x];
            const int v11 = grid_vidx[static_cast<size_t>(y + 1) * wn + (x + 1)];
            if (v00 >= 0 && v01 >= 0 && v11 >= 0) {
                out.tris.push_back({static_cast<uint32_t>(v00), static_cast<uint32_t>(v01), static_cast<uint32_t>(v11)});
            }
            if (v00 >= 0 && v11 >= 0 && v10 >= 0) {
                out.tris.push_back({static_cast<uint32_t>(v00), static_cast<uint32_t>(v11), static_cast<uint32_t>(v10)});
            }
        }
    }
    out.format_label = L"Grid Mesh";
    out.recompute_bounds();
    return out.valid;
}

inline bool RasterizeMeshToGrid(
    const TriMesh3D& mesh,
    int nx,
    int ny,
    double& out_dx_um,
    double& out_dy_um,
    std::vector<double>& out_z_um
) {
    out_z_um.clear();
    if (!mesh.valid || mesh.verts.empty() || mesh.tris.empty() || nx < 2 || ny < 2) return false;
    const double span_x = (std::max)(mesh.bbox_max.x - mesh.bbox_min.x, 1e-6);
    const double span_y = (std::max)(mesh.bbox_max.y - mesh.bbox_min.y, 1e-6);
    out_dx_um = span_x / static_cast<double>(nx - 1);
    out_dy_um = span_y / static_cast<double>(ny - 1);
    out_z_um.assign(static_cast<size_t>(nx) * ny, std::numeric_limits<double>::quiet_NaN());

    for (const auto& t : mesh.tris) {
        if (t.v0 >= mesh.verts.size() || t.v1 >= mesh.verts.size() || t.v2 >= mesh.verts.size()) continue;
        const Vec3& a = mesh.verts[t.v0];
        const Vec3& b = mesh.verts[t.v1];
        const Vec3& c = mesh.verts[t.v2];

        const double denom = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
        if (std::abs(denom) <= 1e-18) continue;

        const double tmin_x = (std::min)({a.x, b.x, c.x});
        const double tmax_x = (std::max)({a.x, b.x, c.x});
        const double tmin_y = (std::min)({a.y, b.y, c.y});
        const double tmax_y = (std::max)({a.y, b.y, c.y});
        const int ix0 = (std::clamp)(static_cast<int>(std::floor((tmin_x - mesh.bbox_min.x) / out_dx_um)), 0, nx - 1);
        const int ix1 = (std::clamp)(static_cast<int>(std::ceil((tmax_x - mesh.bbox_min.x) / out_dx_um)), 0, nx - 1);
        const int iy0 = (std::clamp)(static_cast<int>(std::floor((tmin_y - mesh.bbox_min.y) / out_dy_um)), 0, ny - 1);
        const int iy1 = (std::clamp)(static_cast<int>(std::ceil((tmax_y - mesh.bbox_min.y) / out_dy_um)), 0, ny - 1);

        const double inv_den = 1.0 / denom;
        for (int iy = iy0; iy <= iy1; ++iy) {
            const double py = mesh.bbox_min.y + static_cast<double>(iy) * out_dy_um;
            for (int ix = ix0; ix <= ix1; ++ix) {
                const double px = mesh.bbox_min.x + static_cast<double>(ix) * out_dx_um;
                const double w0 = ((b.y - c.y) * (px - c.x) + (c.x - b.x) * (py - c.y)) * inv_den;
                const double w1 = ((c.y - a.y) * (px - c.x) + (a.x - c.x) * (py - c.y)) * inv_den;
                const double w2 = 1.0 - w0 - w1;
                if (w0 >= -1e-6 && w1 >= -1e-6 && w2 >= -1e-6) {
                    const double zp = w0 * a.z + w1 * b.z + w2 * c.z;
                    double& dst = out_z_um[static_cast<size_t>(iy) * nx + ix];
                    if (!std::isfinite(dst) || zp > dst) dst = zp;
                }
            }
        }
    }
    for (double v : out_z_um) {
        if (std::isfinite(v)) return true;
    }
    out_z_um.clear();
    return false;
}

inline ShellCadStudy ComputeShellCadCompare(
    const TriMesh3D& meas_mesh,
    const ShellCadParams& params = ShellCadParams{}
) {
    ShellCadStudy st;
    if (!meas_mesh.valid || meas_mesh.verts.empty() || meas_mesh.tris.empty()) return st;

    st.tol_um = (std::isfinite(params.tol_um) && params.tol_um > 0.0) ? params.tol_um : 5.0;
    const bool use_ext = (!params.nominal_path.empty() &&
                          (params.nominal_mode == 0 || params.nominal_mode >= 4));
    st.nominal_mode = use_ext ? 4 : (std::clamp)(params.nominal_mode, 0, 3);

    TriMesh3D nom_mesh;
    if (use_ext) {
        if (!LoadMesh3D(params.nominal_path, nom_mesh)) return st;
        const size_t sl = params.nominal_path.find_last_of(L"\\/");
        st.nominal_label = (sl == std::wstring::npos) ? params.nominal_path : params.nominal_path.substr(sl + 1);
    } else {
        detail::build_analytic_nominal_mesh(meas_mesh, st.nominal_mode, nom_mesh, st.nominal_label);
    }

    detail::SpatialTriGrid nom_grid;
    nom_grid.build(nom_mesh);

    // Sample up to 384 query vertices for fast 6-DOF ICP
    std::vector<Vec3> icp_pts;
    const size_t icp_step = (std::max<size_t>)(1, meas_mesh.verts.size() / 384);
    icp_pts.reserve(400);
    for (size_t i = 0; i < meas_mesh.verts.size(); i += icp_step) {
        icp_pts.push_back(meas_mesh.verts[i]);
    }

    auto calc_rms = [&](const detail::Mat3& R, const Vec3& t) -> double {
        double s2 = 0.0;
        Vec3 q{}, n{};
        for (const auto& p0 : icp_pts) {
            const Vec3 p = detail::v_add(detail::mat3_vec(R, p0), t);
            const double d = nom_grid.signed_closest(p, q, n);
            s2 += d * d;
        }
        return std::sqrt(s2 / static_cast<double>((std::max<size_t>)(1, icp_pts.size())));
    };

    detail::Mat3 R{};
    Vec3 t{0.0, 0.0, 0.0};
    st.rms_before_icp_um = calc_rms(R, t);

    if (params.enable_icp && icp_pts.size() >= 6) {
        detail::Mat3 best_R = R;
        Vec3 best_t = t;
        double best_rms = st.rms_before_icp_um;

        struct Corresp { Vec3 p; Vec3 q; double d2; };
        std::vector<Corresp> corr(icp_pts.size());
        std::vector<size_t> order(icp_pts.size());
        for (int iter = 0; iter < 18; ++iter) {
            Vec3 q{}, n{};
            for (size_t i = 0; i < icp_pts.size(); ++i) {
                const Vec3 p = detail::v_add(detail::mat3_vec(R, icp_pts[i]), t);
                (void)nom_grid.signed_closest(p, q, n);
                corr[i] = {p, q, detail::v_len2(detail::v_sub(p, q))};
                order[i] = i;
            }
            const size_t keep = (std::max<size_t>)(6, (icp_pts.size() * 85ULL) / 100ULL);
            std::nth_element(order.begin(), order.begin() + static_cast<ptrdiff_t>(keep - 1), order.end(),
                             [&](size_t a, size_t b) { return corr[a].d2 < corr[b].d2; });

            Vec3 pbar{0, 0, 0}, qbar{0, 0, 0};
            for (size_t k = 0; k < keep; ++k) {
                const auto& c = corr[order[k]];
                pbar = detail::v_add(pbar, c.p);
                qbar = detail::v_add(qbar, c.q);
            }
            const double inv_k = 1.0 / static_cast<double>(keep);
            pbar = detail::v_mul(pbar, inv_k);
            qbar = detail::v_mul(qbar, inv_k);

            double H[3][3]{};
            for (size_t k = 0; k < keep; ++k) {
                const Vec3 dp = detail::v_sub(corr[order[k]].p, pbar);
                const Vec3 dq = detail::v_sub(corr[order[k]].q, qbar);
                H[0][0] += dp.x * dq.x; H[0][1] += dp.x * dq.y; H[0][2] += dp.x * dq.z;
                H[1][0] += dp.y * dq.x; H[1][1] += dp.y * dq.y; H[1][2] += dp.y * dq.z;
                H[2][0] += dp.z * dq.x; H[2][1] += dp.z * dq.y; H[2][2] += dp.z * dq.z;
            }
            const detail::Mat3 dR = detail::horn_rotation_3x3(H);
            const Vec3 dt = detail::v_sub(qbar, detail::mat3_vec(dR, pbar));
            const detail::Mat3 R_cand = detail::mat3_mul(dR, R);
            const Vec3 t_cand = detail::v_add(detail::mat3_vec(dR, t), dt);
            const double cur_rms = calc_rms(R_cand, t_cand);

            if (cur_rms < best_rms) {
                best_R = R = R_cand;
                best_t = t = t_cand;
                best_rms = cur_rms;
                st.icp_applied = true;
            } else {
                R = best_R;
                t = best_t;
                if (cur_rms > best_rms * 1.002 || iter >= 2) break;
            }

            const double rot_trace = dR.m[0][0] + dR.m[1][1] + dR.m[2][2];
            const double ang_rad = std::acos((std::clamp)(0.5 * (rot_trace - 1.0), -1.0, 1.0));
            const double dt_len = std::sqrt(detail::v_len2(dt));
            if (ang_rad < 1e-4 && dt_len < 1e-4) break;
        }
        R = best_R;
        t = best_t;
    }

    // Extract Euler ZYX angles in degrees and translation
    const double sy = std::hypot(R.m[0][0], R.m[1][0]);
    double rx = 0.0, ry = 0.0, rz = 0.0;
    if (sy > 1e-6) {
        rx = std::atan2(R.m[2][1], R.m[2][2]);
        ry = std::atan2(-R.m[2][0], sy);
        rz = std::atan2(R.m[1][0], R.m[0][0]);
    } else {
        rx = std::atan2(-R.m[1][2], R.m[1][1]);
        ry = std::atan2(-R.m[2][0], sy);
        rz = 0.0;
    }
    st.icp_rot_deg[0] = rx * 180.0 / detail::kPi;
    st.icp_rot_deg[1] = ry * 180.0 / detail::kPi;
    st.icp_rot_deg[2] = rz * 180.0 / detail::kPi;
    st.icp_trans_um[0] = t.x;
    st.icp_trans_um[1] = t.y;
    st.icp_trans_um[2] = t.z;

    // Build <= 16,000-tri preview mesh
    if (meas_mesh.tris.size() <= 16000) {
        st.disp_verts.resize(meas_mesh.verts.size());
        for (size_t i = 0; i < meas_mesh.verts.size(); ++i) {
            st.disp_verts[i] = detail::v_add(detail::mat3_vec(R, meas_mesh.verts[i]), t);
        }
        st.disp_tris = meas_mesh.tris;
    } else {
        const size_t stride = (meas_mesh.tris.size() + 15999ULL) / 16000ULL;
        std::vector<int> v_remap(meas_mesh.verts.size(), -1);
        st.disp_tris.reserve(16000);
        for (size_t ti = 0; ti < meas_mesh.tris.size(); ti += stride) {
            const auto& tri = meas_mesh.tris[ti];
            uint32_t nv[3]{};
            const uint32_t ov[3] = {tri.v0, tri.v1, tri.v2};
            for (int k = 0; k < 3; ++k) {
                int& rm = v_remap[ov[k]];
                if (rm < 0) {
                    rm = static_cast<int>(st.disp_verts.size());
                    st.disp_verts.push_back(detail::v_add(detail::mat3_vec(R, meas_mesh.verts[ov[k]]), t));
                }
                nv[k] = static_cast<uint32_t>(rm);
            }
            st.disp_tris.push_back({nv[0], nv[1], nv[2]});
        }
    }

    // Evaluate signed normal deviation across disp_verts
    const size_t nv = st.disp_verts.size();
    st.disp_dev_um.resize(nv, 0.0);
    double sum_d = 0.0, sum_d2 = 0.0;
    double max_pos = 0.0, max_neg = 0.0;
    size_t in_cnt = 0, over_cnt = 0, under_cnt = 0;
    Vec3 q{}, n{};
    for (size_t i = 0; i < nv; ++i) {
        const double d = nom_grid.signed_closest(st.disp_verts[i], q, n);
        st.disp_dev_um[i] = d;
        sum_d += d;
        sum_d2 += d * d;
        if (d > max_pos) max_pos = d;
        if (d < max_neg) max_neg = d;
        if (d > st.tol_um) ++over_cnt;
        else if (d < -st.tol_um) ++under_cnt;
        else ++in_cnt;
    }

    const double inv_nv = 1.0 / static_cast<double>((std::max<size_t>)(1, nv));
    st.mean_dev_um = sum_d * inv_nv;
    st.rms_dev_um = std::sqrt(sum_d2 * inv_nv);
    st.max_pos_dev_um = max_pos;
    st.max_neg_dev_um = max_neg;
    st.in_tol_pct = 100.0 * static_cast<double>(in_cnt) * inv_nv;
    st.over_tol_pct = 100.0 * static_cast<double>(over_cnt) * inv_nv;
    st.under_tol_pct = 100.0 * static_cast<double>(under_cnt) * inv_nv;

    constexpr int kHistBins = 40;
    const double span_lim = (std::max)({st.tol_um * 2.0, std::abs(max_pos), std::abs(max_neg), 1e-3});
    const double hlo = -span_lim, hhi = span_lim;
    const double bw = (hhi - hlo) / static_cast<double>(kHistBins);
    st.hist_centers_um.resize(kHistBins);
    st.hist_pct.assign(kHistBins, 0.0);
    for (int b = 0; b < kHistBins; ++b) {
        st.hist_centers_um[static_cast<size_t>(b)] = hlo + (static_cast<double>(b) + 0.5) * bw;
    }
    for (double d : st.disp_dev_um) {
        const int b = (std::clamp)(static_cast<int>(std::floor((d - hlo) / bw)), 0, kHistBins - 1);
        st.hist_pct[static_cast<size_t>(b)] += 100.0 * inv_nv;
    }

    st.valid = true;
    return st;
}

inline ShellCadStudy ComputeShellCadCompare(
    const double* z_um,
    int nx,
    int ny,
    double dx_um,
    double dy_um,
    const ShellCadParams& params = ShellCadParams{}
) {
    TriMesh3D meas;
    if (!GridToTriMesh(z_um, nx, ny, dx_um, dy_um, meas, 72)) {
        return ShellCadStudy{};
    }
    return ComputeShellCadCompare(meas, params);
}

inline bool ExportShellCadCsv(const std::wstring& path, const ShellCadStudy& st) {
    if (path.empty() || !st.valid) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "metric,value,unit\r\n";
    oss << "nominal_mode," << st.nominal_mode << ",mode\r\n";
    oss << "icp_applied," << (st.icp_applied ? 1 : 0) << ",flag\r\n";
    oss << "icp_rot_x," << st.icp_rot_deg[0] << ",deg\r\n";
    oss << "icp_rot_y," << st.icp_rot_deg[1] << ",deg\r\n";
    oss << "icp_rot_z," << st.icp_rot_deg[2] << ",deg\r\n";
    oss << "icp_trans_x," << st.icp_trans_um[0] << ",um\r\n";
    oss << "icp_trans_y," << st.icp_trans_um[1] << ",um\r\n";
    oss << "icp_trans_z," << st.icp_trans_um[2] << ",um\r\n";
    oss << "rms_before_icp," << st.rms_before_icp_um << ",um\r\n";
    oss << "rms_dev," << st.rms_dev_um << ",um\r\n";
    oss << "mean_dev," << st.mean_dev_um << ",um\r\n";
    oss << "max_pos_dev," << st.max_pos_dev_um << ",um\r\n";
    oss << "max_neg_dev," << st.max_neg_dev_um << ",um\r\n";
    oss << "tol," << st.tol_um << ",um\r\n";
    oss << "in_tol_pct," << st.in_tol_pct << ",%\r\n";
    oss << "over_tol_pct," << st.over_tol_pct << ",%\r\n";
    oss << "under_tol_pct," << st.under_tol_pct << ",%\r\n\r\n";
    oss << "bin_center_um,pct\r\n";
    for (size_t i = 0; i < st.hist_centers_um.size() && i < st.hist_pct.size(); ++i) {
        oss << st.hist_centers_um[i] << "," << st.hist_pct[i] << "\r\n";
    }
    const std::string body = oss.str();
    const size_t nw = fwrite(body.data(), 1, body.size(), fp);
    fclose(fp);
    return nw == body.size();
}

} // namespace m11::shellcad
