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
#include <ole2.h>
#include <gdiplus.h>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "gdiplus.lib")

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace m11::extfmt {

struct ExternalSurfaceData {
    bool valid = false;
    int nx = 0;
    int ny = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    std::vector<double> z_um;
    std::wstring name;
    std::wstring format_magic;
    std::wstring type_label;
};

namespace detail {

inline constexpr double kPi = 3.14159265358979323846;

inline uint16_t rd_u16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

inline int16_t rd_i16(const uint8_t* p) {
    int16_t v = 0;
    std::memcpy(&v, p, 2);
    return v;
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

inline double rd_f64(const uint8_t* p) {
    double v = 0.0;
    std::memcpy(&v, p, 8);
    return v;
}

inline void wr_u16(uint8_t* p, uint16_t v) { std::memcpy(p, &v, 2); }
inline void wr_i16(uint8_t* p, int16_t v) { std::memcpy(p, &v, 2); }
inline void wr_u32(uint8_t* p, uint32_t v) { std::memcpy(p, &v, 4); }
inline void wr_i32(uint8_t* p, int32_t v) { std::memcpy(p, &v, 4); }
inline void wr_f32(uint8_t* p, float v) { std::memcpy(p, &v, 4); }
inline void wr_f64(uint8_t* p, double v) { std::memcpy(p, &v, 8); }

inline std::string ascii_lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

inline std::string trim_ascii(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n' || s[a] == '\0')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n' || s[b - 1] == '\0')) --b;
    return s.substr(a, b - a);
}

inline std::wstring utf8_or_1252_to_wide(const char* raw, size_t maxLen) {
    if (!raw || maxLen == 0) return L"";
    size_t n = 0;
    while (n < maxLen && raw[n] != '\0') ++n;
    while (n > 0 && (raw[n - 1] == ' ' || raw[n - 1] == '\r' || raw[n - 1] == '\n')) --n;
    if (n == 0) return L"";
    int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw, static_cast<int>(n), nullptr, 0);
    UINT cp = CP_UTF8;
    if (wlen <= 0) {
        cp = 1252;
        wlen = MultiByteToWideChar(1252, 0, raw, static_cast<int>(n), nullptr, 0);
    }
    if (wlen <= 0) return L"";
    std::wstring out(static_cast<size_t>(wlen), L'\0');
    MultiByteToWideChar(cp, (cp == CP_UTF8) ? MB_ERR_INVALID_CHARS : 0, raw, static_cast<int>(n), &out[0], wlen);
    return out;
}

inline std::wstring filename_base(const std::wstring& path) {
    const size_t sl = path.find_last_of(L"\\/");
    return (sl == std::wstring::npos) ? path : path.substr(sl + 1);
}

inline bool read_all_bytes(const std::wstring& path, std::vector<uint8_t>& out) {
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
    return true;
}

inline bool write_all_bytes(const std::wstring& path, const std::vector<uint8_t>& data) {
    if (path.empty() || data.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    const size_t nw = fwrite(data.data(), 1, data.size(), fp);
    fclose(fp);
    return nw == data.size();
}

} // namespace detail

// ============================================================================
// 1. .mnt Container Scanner (Locates embedded 512-byte SUR/PRO primary object)
// ============================================================================

inline bool FindEmbeddedSurInMnt(
    const uint8_t* data,
    size_t len,
    size_t& out_offset,
    size_t& out_len
) {
    out_offset = 0;
    out_len = 0;
    if (!data || len < 512ULL) return false;

    size_t best_off = 0;
    uint64_t best_score = 0;
    bool found = false;

    for (size_t off = 0; off + 512ULL <= len; ++off) {
        const uint8_t* h = data + off;
        const bool is_ds = (std::memcmp(h, "DIGITAL SURF", 12) == 0);
        const bool is_comp = (std::memcmp(h, "DSCOMPRESSED", 12) == 0);
        if (!is_ds && !is_comp) continue;

        const uint16_t fmt = detail::rd_u16(h + 12);
        const int16_t bits = static_cast<int16_t>(detail::rd_u16(h + 98));
        const int32_t nx = detail::rd_i32(h + 108);
        const int32_t ny = detail::rd_i32(h + 112);
        const float dx = detail::rd_f32(h + 120);
        const float dy = detail::rd_f32(h + 124);
        const float dz = detail::rd_f32(h + 128);
        const uint16_t csz = detail::rd_u16(h + 334);
        const uint16_t psz = detail::rd_u16(h + 336);

        if (fmt > 256u) continue;
        if (bits != 16 && bits != 32) continue;
        if (nx < 2 || ny < 1 || nx > 8192 || ny > 8192) continue;
        if (ny == 1 && nx > 1048576) continue;
        if (!std::isfinite(dx) || dx <= 0.0f || !std::isfinite(dy) || dy < 0.0f || !std::isfinite(dz) || dz == 0.0f) continue;
        const size_t pay = 512ULL + static_cast<size_t>(csz) + static_cast<size_t>(psz);
        if (off + pay >= len) continue;
        if (is_ds) {
            const uint64_t expected_raw = static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny) * (bits == 32 ? 4ULL : 2ULL);
            if (off + pay + expected_raw > len) continue;
        }
        const uint64_t score = static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny) * ((ny > 1) ? 4ULL : 1ULL);
        if (!found || score > best_score) {
            found = true;
            best_score = score;
            best_off = off;
        }
        off += 511ULL;
    }

    if (!found) return false;
    out_offset = best_off;
    out_len = len - best_off;
    return true;
}

inline void build_synthetic_sur_bytes(int nx, int ny, std::vector<uint8_t>& out_sur) {
    const size_t sur_hdr_sz = 512ULL;
    const size_t npts = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    out_sur.assign(sur_hdr_sz + npts * 2ULL, 0);

    uint8_t* h = out_sur.data();
    std::memcpy(h, "DIGITAL SURF", 12);
    detail::wr_u16(h + 12, 0); // fmt
    detail::wr_u16(h + 14, 1); // nobj
    detail::wr_u16(h + 16, 1); // ver
    detail::wr_u16(h + 18, 2); // stype=2 (surface)
    const char* sname = "* MNT Grating Container *     ";
    std::memcpy(h + 20, sname, 30);
    detail::wr_i16(h + 98, 16);
    detail::wr_i32(h + 100, -10000);
    detail::wr_i32(h + 104, 10000);
    detail::wr_i32(h + 108, nx);
    detail::wr_i32(h + 112, ny);
    detail::wr_i32(h + 116, nx * ny);
    detail::wr_f32(h + 120, 0.002f); // 2 um in mm
    detail::wr_f32(h + 124, 0.002f);
    detail::wr_f32(h + 128, 0.0000005f); // 0.5 nm in mm
    std::memcpy(h + 180, "mm              ", 16);
    std::memcpy(h + 196, "mm              ", 16);
    std::memcpy(h + 212, "mm              ", 16);

    uint8_t* pix = h + sur_hdr_sz;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const double z_um = 2.2 * std::sin(2.0 * detail::kPi * x / 16.0) + ((y > ny / 2) ? 1.5 : 0.0);
            const int16_t raw = static_cast<int16_t>((std::clamp)(std::llround(z_um / 0.0005), -32000LL, 32000LL));
            detail::wr_i16(pix + (static_cast<size_t>(y) * nx + x) * 2ULL, raw);
        }
    }
}

struct MntContainerPayload {
    bool valid = false;
    bool has_embedded_sur = false;
    bool from_ole_storage = false;
    std::vector<uint8_t> embedded_sur_bytes;
    std::vector<double> preview_z_um;
    int preview_nx = 0;
    int preview_ny = 0;
    std::wstring xml_doc_name;
};

namespace detail {

struct ScopedComInit {
    bool need_uninit = false;
    ScopedComInit() {
        const HRESULT hr = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        need_uninit = (hr == S_OK || hr == S_FALSE);
    }
    ~ScopedComInit() {
        if (need_uninit) ::CoUninitialize();
    }
    ScopedComInit(const ScopedComInit&) = delete;
    ScopedComInit& operator=(const ScopedComInit&) = delete;
};

inline bool read_ole_stream_all(IStream* pStream, std::vector<uint8_t>& out) {
    out.clear();
    if (!pStream) return false;
    LARGE_INTEGER zero{};
    pStream->Seek(zero, STREAM_SEEK_SET, nullptr);
    constexpr size_t kMaxBytes = 256ULL * 1024ULL * 1024ULL;
    uint8_t chunk[16384];
    for (;;) {
        ULONG cb = 0;
        const HRESULT hr = pStream->Read(chunk, sizeof(chunk), &cb);
        if (cb > 0) {
            if (out.size() + cb > kMaxBytes) {
                out.clear();
                return false;
            }
            out.insert(out.end(), chunk, chunk + cb);
        }
        if (FAILED(hr) || cb == 0) break;
    }
    return !out.empty();
}

inline std::wstring extract_xml_tag_value(const std::string& xml, const char* tag) {
    if (!tag || !*tag) return L"";
    const std::string open = std::string("<") + tag + ">";
    const std::string close = std::string("</") + tag + ">";
    const size_t p0 = xml.find(open);
    if (p0 == std::string::npos) return L"";
    const size_t v0 = p0 + open.size();
    const size_t p1 = xml.find(close, v0);
    if (p1 == std::string::npos || p1 <= v0) return L"";
    const std::string val = trim_ascii(xml.substr(v0, p1 - v0));
    if (val.empty()) return L"";
    return utf8_or_1252_to_wide(val.data(), val.size());
}

inline bool decode_image_bytes_to_luminance(
    const uint8_t* bytes,
    size_t len,
    int& out_w,
    int& out_h,
    std::vector<double>& out_z_um
) {
    out_w = 0;
    out_h = 0;
    out_z_um.clear();
    if (!bytes || len < 16) return false;

    HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, len);
    if (!hMem) return false;
    void* pMem = ::GlobalLock(hMem);
    if (!pMem) {
        ::GlobalFree(hMem);
        return false;
    }
    std::memcpy(pMem, bytes, len);
    ::GlobalUnlock(hMem);

    IStream* pStream = nullptr;
    if (FAILED(::CreateStreamOnHGlobal(hMem, TRUE, &pStream)) || !pStream) {
        ::GlobalFree(hMem);
        return false;
    }

    bool local_gdi = false;
    ULONG_PTR gdi_tok = 0;
    bool ok = false;
    {
        std::unique_ptr<Gdiplus::Bitmap> bmp(Gdiplus::Bitmap::FromStream(pStream, FALSE));
        if (!bmp || bmp->GetLastStatus() == Gdiplus::GdiplusNotInitialized) {
            bmp.reset();
            Gdiplus::GdiplusStartupInput gsi;
            if (Gdiplus::GdiplusStartup(&gdi_tok, &gsi, nullptr) == Gdiplus::Ok) {
                local_gdi = true;
                LARGE_INTEGER zero{};
                pStream->Seek(zero, STREAM_SEEK_SET, nullptr);
                bmp.reset(Gdiplus::Bitmap::FromStream(pStream, FALSE));
            }
        }
        if (bmp && bmp->GetLastStatus() == Gdiplus::Ok) {
            const UINT w = bmp->GetWidth();
            const UINT h = bmp->GetHeight();
            if (w >= 2 && h >= 2 && w <= 8192 && h <= 8192) {
                Gdiplus::BitmapData bd{};
                Gdiplus::Rect rc(0, 0, static_cast<INT>(w), static_cast<INT>(h));
                if (bmp->LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                    out_w = static_cast<int>(w);
                    out_h = static_cast<int>(h);
                    out_z_um.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
                    const uint8_t* base = static_cast<const uint8_t*>(bd.Scan0);
                    for (UINT y = 0; y < h; ++y) {
                        const uint8_t* row = base + static_cast<ptrdiff_t>(y) * bd.Stride;
                        for (UINT x = 0; x < w; ++x) {
                            const uint8_t b = row[x * 4 + 0];
                            const uint8_t g = row[x * 4 + 1];
                            const uint8_t r = row[x * 4 + 2];
                            const double lum = 0.299 * r + 0.587 * g + 0.114 * b;
                            out_z_um[static_cast<size_t>(y) * w + x] = lum * (10.0 / 255.0);
                        }
                    }
                    bmp->UnlockBits(&bd);
                    ok = true;
                }
            }
        }
    }
    if (local_gdi) Gdiplus::GdiplusShutdown(gdi_tok);
    pStream->Release();
    return ok;
}

inline bool encode_synthetic_preview_png(int w, int h, std::vector<uint8_t>& out_png) {
    out_png.clear();
    if (w < 2 || h < 2 || w > 4096 || h > 4096) return false;

    bool local_gdi = false;
    ULONG_PTR gdi_tok = 0;
    bool ok = false;
    {
        std::unique_ptr<Gdiplus::Bitmap> bmp(new Gdiplus::Bitmap(w, h, PixelFormat32bppARGB));
        if (!bmp || bmp->GetLastStatus() == Gdiplus::GdiplusNotInitialized) {
            bmp.reset();
            Gdiplus::GdiplusStartupInput gsi;
            if (Gdiplus::GdiplusStartup(&gdi_tok, &gsi, nullptr) == Gdiplus::Ok) {
                local_gdi = true;
                bmp.reset(new Gdiplus::Bitmap(w, h, PixelFormat32bppARGB));
            }
        }
        if (bmp && bmp->GetLastStatus() == Gdiplus::Ok) {
            Gdiplus::BitmapData bd{};
            Gdiplus::Rect rc(0, 0, w, h);
            if (bmp->LockBits(&rc, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                uint8_t* base = static_cast<uint8_t*>(bd.Scan0);
                for (int y = 0; y < h; ++y) {
                    uint8_t* row = base + static_cast<ptrdiff_t>(y) * bd.Stride;
                    for (int x = 0; x < w; ++x) {
                        const double wave = 0.5 + 0.35 * std::sin(2.0 * kPi * x / 16.0) +
                                            0.15 * std::cos(2.0 * kPi * y / 12.0);
                        const uint8_t v = static_cast<uint8_t>((std::clamp)(std::llround(wave * 255.0), 0LL, 255LL));
                        row[x * 4 + 0] = v;
                        row[x * 4 + 1] = v;
                        row[x * 4 + 2] = v;
                        row[x * 4 + 3] = 255;
                    }
                }
                bmp->UnlockBits(&bd);

                UINT num = 0, sz = 0;
                Gdiplus::GetImageEncodersSize(&num, &sz);
                if (sz > 0) {
                    std::vector<uint8_t> encBuf(sz);
                    auto* codecs = reinterpret_cast<Gdiplus::ImageCodecInfo*>(encBuf.data());
                    if (Gdiplus::GetImageEncoders(num, sz, codecs) == Gdiplus::Ok) {
                        CLSID pngClsid{};
                        bool found_png = false;
                        for (UINT i = 0; i < num; ++i) {
                            if (codecs[i].MimeType && std::wcscmp(codecs[i].MimeType, L"image/png") == 0) {
                                pngClsid = codecs[i].Clsid;
                                found_png = true;
                                break;
                            }
                        }
                        if (found_png) {
                            IStream* pStream = nullptr;
                            if (SUCCEEDED(::CreateStreamOnHGlobal(nullptr, TRUE, &pStream)) && pStream) {
                                if (bmp->Save(pStream, &pngClsid, nullptr) == Gdiplus::Ok) {
                                    ok = read_ole_stream_all(pStream, out_png);
                                }
                                pStream->Release();
                            }
                        }
                    }
                }
            }
        }
    }
    if (local_gdi) Gdiplus::GdiplusShutdown(gdi_tok);
    return ok;
}

inline std::wstring wide_lower(std::wstring s) {
    for (wchar_t& ch : s) ch = static_cast<wchar_t>(std::towlower(ch));
    return s;
}

inline bool is_image_magic(const std::vector<uint8_t>& b) {
    if (b.size() >= 8 && b[0] == 0x89 && b[1] == 'P' && b[2] == 'N' && b[3] == 'G' &&
        b[4] == 0x0D && b[5] == 0x0A && b[6] == 0x1A && b[7] == 0x0A) {
        return true;
    }
    if (b.size() >= 4 && b[0] == 'B' && b[1] == 'M') return true;
    if (b.size() >= 4 && b[0] == 0xFF && b[1] == 0xD8 && b[2] == 0xFF) return true;
    return false;
}

} // namespace detail

inline bool FindEmbeddedSurInMnt(
    const uint8_t* data,
    size_t len,
    size_t& out_offset,
    size_t& out_len
);

namespace detail {

inline void enum_ole_storage_recursive(
    IStorage* pStg,
    const std::wstring& path_prefix,
    int depth,
    std::vector<uint8_t>& best_sur_bytes,
    uint64_t& best_sur_rank,
    std::vector<uint8_t>& best_preview_bytes,
    int& best_preview_prio,
    std::wstring& xml_doc_name
) {
    if (!pStg || depth > 12) return;
    IEnumSTATSTG* pEnum = nullptr;
    if (FAILED(pStg->EnumElements(0, nullptr, 0, &pEnum)) || !pEnum) return;

    STATSTG st{};
    ULONG fetched = 0;
    while (pEnum->Next(1, &st, &fetched) == S_OK && fetched == 1) {
        const std::wstring item_name = st.pwcsName ? std::wstring(st.pwcsName) : L"";
        if (st.pwcsName) {
            ::CoTaskMemFree(st.pwcsName);
            st.pwcsName = nullptr;
        }
        if (item_name.empty()) continue;

        const std::wstring full_path = path_prefix.empty() ? item_name : (path_prefix + L"/" + item_name);
        const std::wstring path_low = wide_lower(full_path);
        const std::wstring name_low = wide_lower(item_name);

        if (st.type == STGTY_STORAGE) {
            IStorage* pSub = nullptr;
            if (SUCCEEDED(pStg->OpenStorage(item_name.c_str(), nullptr, STGM_READ | STGM_SHARE_EXCLUSIVE, nullptr, 0, &pSub)) && pSub) {
                enum_ole_storage_recursive(pSub, full_path, depth + 1,
                                           best_sur_bytes, best_sur_rank,
                                           best_preview_bytes, best_preview_prio,
                                           xml_doc_name);
                pSub->Release();
            }
        } else if (st.type == STGTY_STREAM) {
            IStream* pStream = nullptr;
            if (SUCCEEDED(pStg->OpenStream(item_name.c_str(), nullptr, STGM_READ | STGM_SHARE_EXCLUSIVE, 0, &pStream)) && pStream) {
                std::vector<uint8_t> sbytes;
                if (read_ole_stream_all(pStream, sbytes)) {
                    if (name_low == L"xmlheader" && xml_doc_name.empty()) {
                        const std::string xml(reinterpret_cast<const char*>(sbytes.data()),
                                              (std::min<size_t>)(sbytes.size(), 131072ULL));
                        std::wstring nm = extract_xml_tag_value(xml, "Name");
                        if (nm.empty()) nm = extract_xml_tag_value(xml, "Title");
                        if (!nm.empty()) xml_doc_name = nm;
                    }

                    size_t emb_off = 0, emb_len = 0;
                    if (FindEmbeddedSurInMnt(sbytes.data(), sbytes.size(), emb_off, emb_len)) {
                        const uint64_t scoped_bonus = (path_low.find(L"scopedcontents") != std::wstring::npos) ? (1ULL << 48) : 0ULL;
                        const uint64_t rank = scoped_bonus + static_cast<uint64_t>(emb_len);
                        if (best_sur_bytes.empty() || rank > best_sur_rank) {
                            best_sur_rank = rank;
                            best_sur_bytes.assign(sbytes.begin() + static_cast<ptrdiff_t>(emb_off),
                                                  sbytes.begin() + static_cast<ptrdiff_t>(emb_off + emb_len));
                        }
                    }

                    if (is_image_magic(sbytes)) {
                        int prio = 1;
                        if (name_low == L"imagepreview") prio = 3;
                        else if (name_low.find(L"preview") != std::wstring::npos) prio = 2;
                        if (prio > best_preview_prio ||
                            (prio == best_preview_prio && sbytes.size() > best_preview_bytes.size())) {
                            best_preview_prio = prio;
                            best_preview_bytes = std::move(sbytes);
                        }
                    }
                }
                pStream->Release();
            }
        }
    }
    pEnum->Release();
}

} // namespace detail

inline bool LoadMntContainer(const std::wstring& filepath, MntContainerPayload& out) {
    out = MntContainerPayload{};
    if (filepath.empty()) return false;

    detail::ScopedComInit com_guard;
    if (::StgIsStorageFile(filepath.c_str()) == S_OK) {
        IStorage* pRoot = nullptr;
        const HRESULT hr = ::StgOpenStorage(
            filepath.c_str(), nullptr, STGM_READ | STGM_SHARE_DENY_WRITE, nullptr, 0, &pRoot);
        if (SUCCEEDED(hr) && pRoot) {
            std::vector<uint8_t> best_sur;
            uint64_t best_sur_rank = 0;
            std::vector<uint8_t> best_preview;
            int best_preview_prio = 0;
            std::wstring xml_name;
            detail::enum_ole_storage_recursive(
                pRoot, L"", 0, best_sur, best_sur_rank, best_preview, best_preview_prio, xml_name);
            pRoot->Release();

            out.xml_doc_name = xml_name;
            if (!best_sur.empty()) {
                out.valid = true;
                out.has_embedded_sur = true;
                out.from_ole_storage = true;
                out.embedded_sur_bytes = std::move(best_sur);
                return true;
            }
            if (!best_preview.empty() &&
                detail::decode_image_bytes_to_luminance(
                    best_preview.data(), best_preview.size(), out.preview_nx, out.preview_ny, out.preview_z_um)) {
                out.valid = true;
                out.has_embedded_sur = false;
                out.from_ole_storage = true;
                return true;
            }
        }
    }

    // Fallback for non-OLE / raw-embedded synthetic .mnt containers
    std::vector<uint8_t> mbytes;
    if (!detail::read_all_bytes(filepath, mbytes)) return false;
    size_t emb_off = 0, emb_len = 0;
    if (!FindEmbeddedSurInMnt(mbytes.data(), mbytes.size(), emb_off, emb_len)) return false;
    out.valid = true;
    out.has_embedded_sur = true;
    out.from_ole_storage = false;
    out.embedded_sur_bytes.assign(mbytes.begin() + static_cast<ptrdiff_t>(emb_off),
                                  mbytes.begin() + static_cast<ptrdiff_t>(emb_off + emb_len));
    return true;
}

inline bool WriteSyntheticOleMnt(
    const std::wstring& filepath,
    int width = 64,
    int height = 64,
    bool embed_sur = false
) {
    if (filepath.empty() || width < 4 || height < 4) return false;
    std::vector<uint8_t> png_bytes;
    if (!detail::encode_synthetic_preview_png(width, height, png_bytes)) return false;

    detail::ScopedComInit com_guard;
    IStorage* pRoot = nullptr;
    if (FAILED(::StgCreateDocfile(
            filepath.c_str(), STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, &pRoot)) || !pRoot) {
        return false;
    }

    auto write_stream = [](IStorage* stg, const wchar_t* name, const uint8_t* data, size_t len) -> bool {
        IStream* pStream = nullptr;
        if (FAILED(stg->CreateStream(name, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &pStream)) || !pStream) {
            return false;
        }
        ULONG written = 0;
        const HRESULT hr = (len > 0) ? pStream->Write(data, static_cast<ULONG>(len), &written) : S_OK;
        pStream->Release();
        return SUCCEEDED(hr) && written == len;
    };

    char xml_buf[256];
    std::snprintf(xml_buf, sizeof(xml_buf),
                  "<?xml version=\"1.0\" encoding=\"utf-8\"?><MountainsDocument>"
                  "<Name>Synthetic OLE MNT</Name><Width>%d</Width><Height>%d</Height></MountainsDocument>",
                  width, height);
    bool ok = write_stream(pRoot, L"XmlHeader",
                           reinterpret_cast<const uint8_t*>(xml_buf), std::strlen(xml_buf));
    ok = ok && write_stream(pRoot, L"ImagePreview", png_bytes.data(), png_bytes.size());

    IStorage* pScopedContents = nullptr;
    if (SUCCEEDED(pRoot->CreateStorage(L"ScopedContents", STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &pScopedContents)) && pScopedContents) {
        if (embed_sur) {
            std::vector<uint8_t> sur_bytes;
            build_synthetic_sur_bytes(width, height, sur_bytes);
            ok = ok && write_stream(pScopedContents, L"Stud0001.sur", sur_bytes.data(), sur_bytes.size());
        }
        pScopedContents->Commit(STGC_DEFAULT);
        pScopedContents->Release();
    }

    IStorage* pScopedResults = nullptr;
    if (SUCCEEDED(pRoot->CreateStorage(L"ScopedResults", STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, 0, &pScopedResults)) && pScopedResults) {
        pScopedResults->Commit(STGC_DEFAULT);
        pScopedResults->Release();
    }

    if (ok) ok = SUCCEEDED(pRoot->Commit(STGC_DEFAULT));
    pRoot->Release();
    return ok;
}

inline bool WriteSyntheticMntContainer(const std::wstring& filepath, int nx = 64, int ny = 64) {
    if (filepath.empty() || nx < 8 || ny < 8) return false;
    const size_t hdr_pad = 512ULL;
    std::vector<uint8_t> sur_bytes;
    build_synthetic_sur_bytes(nx, ny, sur_bytes);
    std::vector<uint8_t> buf(hdr_pad + sur_bytes.size(), 0);

    // Container preamble (OLE-like wrapper bytes)
    static constexpr uint8_t kOle[8] = {0xD0, 0xCF, 0x11, 0xE0, 0xA1, 0xB1, 0x1A, 0xE1};
    std::memcpy(buf.data(), kOle, 8);
    const char* tag = "MNT_CONTAINER_STREAM_V1";
    std::memcpy(buf.data() + 16, tag, std::strlen(tag));
    std::memcpy(buf.data() + hdr_pad, sur_bytes.data(), sur_bytes.size());
    return detail::write_all_bytes(filepath, buf);
}

// ============================================================================
// 2. Bruker NanoScope .spm Reader & Synthetic Writer
// ============================================================================

inline bool LoadBrukerSpm(const std::wstring& filepath, ExternalSurfaceData& out) {
    out = ExternalSurfaceData{};
    std::vector<uint8_t> bytes;
    if (!detail::read_all_bytes(filepath, bytes) || bytes.size() < 256) return false;

    const std::string text(reinterpret_cast<const char*>(bytes.data()), (std::min<size_t>)(bytes.size(), 262144ULL));
    if (text.find("Ciao image list") == std::string::npos &&
        text.find("File list") == std::string::npos) {
        return false;
    }

    size_t scan_pos = text.find("\\*Ciao image list");
    if (scan_pos == std::string::npos) scan_pos = text.find("\\*Image list");
    if (scan_pos == std::string::npos) scan_pos = 0;

    size_t block_end = text.find("\\*", scan_pos + 10);
    const std::string block = (block_end != std::string::npos) ? text.substr(scan_pos, block_end - scan_pos) : text.substr(scan_pos);

    int nx = 0, ny = 0, bpp = 2;
    size_t data_off = 0, data_len = 0;
    double scan_x_um = 10.0, scan_y_um = 10.0;
    double z_scale_um = 0.0;

    auto parse_unit_to_um = [](const std::string& u) -> double {
        const std::string lu = detail::ascii_lower(detail::trim_ascii(u));
        if (lu == "nm") return 1e-3;
        if (lu == "mm") return 1e3;
        if (lu == "m") return 1e6;
        return 1.0; // um / default
    };

    size_t line_start = 0;
    while (line_start < block.size()) {
        size_t line_end = block.find('\n', line_start);
        if (line_end == std::string::npos) line_end = block.size();
        const std::string line = detail::trim_ascii(block.substr(line_start, line_end - line_start));
        line_start = line_end + 1;
        if (line.empty() || line[0] != '\\') continue;

        const size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        const std::string key = detail::ascii_lower(detail::trim_ascii(line.substr(1, colon - 1)));
        const std::string val = detail::trim_ascii(line.substr(colon + 1));

        if (key == "data offset") {
            data_off = static_cast<size_t>(std::strtoull(val.c_str(), nullptr, 10));
        } else if (key == "data length") {
            data_len = static_cast<size_t>(std::strtoull(val.c_str(), nullptr, 10));
        } else if (key == "bytes/pixel") {
            bpp = static_cast<int>(std::strtol(val.c_str(), nullptr, 10));
        } else if (key == "samps/line") {
            nx = static_cast<int>(std::strtol(val.c_str(), nullptr, 10));
        } else if (key == "number of lines") {
            ny = static_cast<int>(std::strtol(val.c_str(), nullptr, 10));
        } else if (key == "scan size") {
            std::istringstream ls(val);
            double sx = 0.0, sy = 0.0;
            std::string ustr;
            if ((ls >> sx >> sy) && sx > 0.0) {
                ls >> ustr;
                const double uf = parse_unit_to_um(ustr);
                scan_x_um = sx * uf;
                scan_y_um = (sy > 0.0 ? sy : sx) * uf;
            }
        } else if (key.find("z scale") != std::string::npos) {
            // Supports both "\Z scale: 0.0005 um/LSB" and "\@2:Z scale: V [Sens. Zsens] (0.005 V/LSB) 10 V"
            const size_t lp = val.find('(');
            const size_t rp = val.find(')');
            if (lp != std::string::npos && rp != std::string::npos && rp > lp + 1) {
                std::istringstream ls(val.substr(lp + 1, rp - lp - 1));
                double coef = 0.0;
                std::string ustr;
                if ((ls >> coef) && std::abs(coef) > 0.0) {
                    ls >> ustr;
                    const std::string lu = detail::ascii_lower(ustr);
                    if (lu.find("nm") != std::string::npos) z_scale_um = coef * 1e-3;
                    else if (lu.find("um") != std::string::npos) z_scale_um = coef;
                }
            }
            if (z_scale_um <= 0.0) {
                std::istringstream ls(val);
                double sc = 0.0;
                std::string ustr;
                if ((ls >> sc) && std::abs(sc) > 0.0) {
                    ls >> ustr;
                    const std::string lu = detail::ascii_lower(ustr);
                    if (lu.find("nm") != std::string::npos) z_scale_um = sc * 1e-3;
                    else z_scale_um = sc;
                }
            }
        }
    }

    if (nx < 2 || ny < 1 || nx > 8192 || ny > 8192) return false;
    if (bpp != 2 && bpp != 4) bpp = 2;
    const size_t expected_bytes = static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(bpp);
    if (data_off == 0 || data_off + expected_bytes > bytes.size()) return false;
    if (data_len > 0 && data_len < expected_bytes) return false;
    if (z_scale_um <= 0.0) z_scale_um = 1e-3;

    out.nx = nx;
    out.ny = ny;
    out.dx_um = scan_x_um / static_cast<double>(nx);
    out.dy_um = scan_y_um / static_cast<double>((std::max)(1, ny));
    out.z_um.resize(static_cast<size_t>(nx) * static_cast<size_t>(ny));
    const uint8_t* p = bytes.data() + data_off;
    for (size_t i = 0; i < out.z_um.size(); ++i) {
        if (bpp == 4) {
            out.z_um[i] = static_cast<double>(detail::rd_i32(p + i * 4ULL)) * z_scale_um;
        } else {
            out.z_um[i] = static_cast<double>(detail::rd_i16(p + i * 2ULL)) * z_scale_um;
        }
    }
    out.name = detail::filename_base(filepath);
    out.format_magic = L"BRUKER SPM";
    out.type_label = L"SPM Surface (3D)";
    out.valid = true;
    return true;
}

inline bool WriteSyntheticBrukerSpm(const std::wstring& filepath, int nx = 96, int ny = 96) {
    if (filepath.empty() || nx < 8 || ny < 8) return false;
    const size_t data_off = 1024ULL;
    const size_t data_len = static_cast<size_t>(nx) * static_cast<size_t>(ny) * 2ULL;
    std::string hdr;
    hdr.reserve(1024);
    hdr += "\\*File list\r\n";
    hdr += "\\Version: 0x05120000\r\n";
    hdr += "\\*Ciao image list\r\n";
    hdr += "\\Data offset: " + std::to_string(data_off) + "\r\n";
    hdr += "\\Data length: " + std::to_string(data_len) + "\r\n";
    hdr += "\\Bytes/pixel: 2\r\n";
    hdr += "\\Samps/line: " + std::to_string(nx) + "\r\n";
    hdr += "\\Number of lines: " + std::to_string(ny) + "\r\n";
    hdr += "\\Scan size: 12 12 um\r\n";
    hdr += "\\Z scale: 0.0005 um/LSB\r\n";
    hdr += "\\*File list end\r\n\x1A";
    if (hdr.size() >= data_off) return false;

    std::vector<uint8_t> buf(data_off + data_len, ' ');
    std::memcpy(buf.data(), hdr.data(), hdr.size());
    uint8_t* p = buf.data() + data_off;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const double z_um = 0.85 * std::sin(2.0 * detail::kPi * x / 24.0) +
                                0.35 * std::cos(2.0 * detail::kPi * y / 32.0);
            const int16_t raw = static_cast<int16_t>((std::clamp)(std::llround(z_um / 0.0005), -32000LL, 32000LL));
            detail::wr_i16(p + (static_cast<size_t>(y) * nx + x) * 2ULL, raw);
        }
    }
    return detail::write_all_bytes(filepath, buf);
}

// ============================================================================
// 3. Keyence .vk4 Reader & Synthetic Writer
// ============================================================================

inline bool LoadKeyenceVk4(const std::wstring& filepath, ExternalSurfaceData& out) {
    out = ExternalSurfaceData{};
    std::vector<uint8_t> bytes;
    if (!detail::read_all_bytes(filepath, bytes) || bytes.size() < 96) return false;
    if (std::memcmp(bytes.data(), "VK4_", 4) != 0) return false;

    const uint32_t meas_off = detail::rd_u32(bytes.data() + 12);
    uint32_t height_off = detail::rd_u32(bytes.data() + 36);
    if (height_off == 0 || height_off + 28ULL > bytes.size()) {
        height_off = detail::rd_u32(bytes.data() + 32);
    }
    if (height_off == 0 || height_off + 28ULL > bytes.size()) return false;

    const uint32_t w = detail::rd_u32(bytes.data() + height_off + 0);
    const uint32_t h = detail::rd_u32(bytes.data() + height_off + 4);
    const uint32_t bit_depth = detail::rd_u32(bytes.data() + height_off + 8);
    const uint32_t data_bytes = detail::rd_u32(bytes.data() + height_off + 16);
    const uint32_t pal_sz = detail::rd_u32(bytes.data() + height_off + 20);
    if (w < 2 || h < 2 || w > 8192 || h > 8192) return false;
    if (bit_depth != 16 && bit_depth != 32) return false;

    const size_t pix_off = static_cast<size_t>(height_off) + 28ULL + static_cast<size_t>(pal_sz);
    const size_t bpp = (bit_depth == 32) ? 4ULL : 2ULL;
    const size_t need = static_cast<size_t>(w) * static_cast<size_t>(h) * bpp;
    if (pix_off + need > bytes.size()) return false;
    if (data_bytes > 0 && data_bytes < need) return false;

    double dx_um = 1.0, dy_um = 1.0, dz_um = 0.001;
    if (meas_off > 0 && meas_off + 48ULL <= bytes.size()) {
        const uint32_t x_pm = detail::rd_u32(bytes.data() + meas_off + 28);
        const uint32_t y_pm = detail::rd_u32(bytes.data() + meas_off + 32);
        const uint32_t z_pm = detail::rd_u32(bytes.data() + meas_off + 36);
        if (x_pm > 0 && x_pm < 1000000000u) dx_um = static_cast<double>(x_pm) * 1e-6;
        if (y_pm > 0 && y_pm < 1000000000u) dy_um = static_cast<double>(y_pm) * 1e-6;
        if (z_pm > 0 && z_pm < 1000000000u) dz_um = static_cast<double>(z_pm) * 1e-6;
    }

    out.nx = static_cast<int>(w);
    out.ny = static_cast<int>(h);
    out.dx_um = dx_um;
    out.dy_um = dy_um;
    out.z_um.resize(static_cast<size_t>(w) * static_cast<size_t>(h));
    const uint8_t* p = bytes.data() + pix_off;
    for (size_t i = 0; i < out.z_um.size(); ++i) {
        if (bpp == 4) {
            out.z_um[i] = static_cast<double>(detail::rd_i32(p + i * 4ULL)) * dz_um;
        } else {
            out.z_um[i] = static_cast<double>(detail::rd_u16(p + i * 2ULL)) * dz_um;
        }
    }
    out.name = detail::filename_base(filepath);
    out.format_magic = L"VK4";
    out.type_label = L"Laser Confocal (VK4)";
    out.valid = true;
    return true;
}

inline bool WriteSyntheticKeyenceVk4(const std::wstring& filepath, int nx = 96, int ny = 96) {
    if (filepath.empty() || nx < 8 || ny < 8) return false;
    const uint32_t meas_off = 64u;
    const uint32_t meas_sz = 64u;
    const uint32_t height_off = meas_off + meas_sz;
    const size_t pix_off = static_cast<size_t>(height_off) + 28ULL;
    const size_t data_bytes = static_cast<size_t>(nx) * static_cast<size_t>(ny) * 4ULL;

    std::vector<uint8_t> buf(pix_off + data_bytes, 0);
    std::memcpy(buf.data(), "VK4_00000000", 12);
    detail::wr_u32(buf.data() + 12, meas_off);
    detail::wr_u32(buf.data() + 36, height_off);

    // Measurement conditions: dx=1.0 um (1,000,000 pm), dy=1.0 um, dz=1.0 nm (1,000 pm)
    detail::wr_u32(buf.data() + meas_off, meas_sz);
    detail::wr_u32(buf.data() + meas_off + 28, 1000000u);
    detail::wr_u32(buf.data() + meas_off + 32, 1000000u);
    detail::wr_u32(buf.data() + meas_off + 36, 1000u);

    // Height block header
    detail::wr_u32(buf.data() + height_off + 0, static_cast<uint32_t>(nx));
    detail::wr_u32(buf.data() + height_off + 4, static_cast<uint32_t>(ny));
    detail::wr_u32(buf.data() + height_off + 8, 32u);
    detail::wr_u32(buf.data() + height_off + 12, 0u);
    detail::wr_u32(buf.data() + height_off + 16, static_cast<uint32_t>(data_bytes));
    detail::wr_u32(buf.data() + height_off + 20, 0u);

    uint8_t* p = buf.data() + pix_off;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const bool plateau = (x >= nx / 3 && x <= (2 * nx) / 3);
            const double z_um = (plateau ? 2.5 : 0.0) + 0.05 * std::sin(2.0 * detail::kPi * y / 16.0);
            detail::wr_i32(p + (static_cast<size_t>(y) * nx + x) * 4ULL, static_cast<int32_t>(std::llround(z_um / 0.001)));
        }
    }
    return detail::write_all_bytes(filepath, buf);
}

// ============================================================================
// 4. Wyko .opd Reader & Synthetic Writer
// ============================================================================

inline bool LoadWykoOpd(const std::wstring& filepath, ExternalSurfaceData& out) {
    out = ExternalSurfaceData{};
    std::vector<uint8_t> bytes;
    if (!detail::read_all_bytes(filepath, bytes) || bytes.size() < 50) return false;
    if (bytes[0] > 2u || bytes[1] != 0u) return false;

    // Entry 0 at byte 2: "Directory" (24 bytes: 16B name, 2B type, 4B len, 2B attr)
    char dir_name[17]{};
    std::memcpy(dir_name, bytes.data() + 2, 16);
    if (detail::ascii_lower(detail::trim_ascii(dir_name)) != "directory") return false;
    const uint32_t dir_len = detail::rd_u32(bytes.data() + 2 + 18);
    if (dir_len < 48u || 2ULL + dir_len > bytes.size()) return false;

    const int n_entries = static_cast<int>(dir_len / 24u);
    size_t cur_data_off = 2ULL + static_cast<size_t>(dir_len);
    double wavelength_nm = 632.8;
    double mult = 1.0;
    double px_size_mm = 0.002;
    size_t raw_off = 0, raw_len = 0;

    for (int e = 1; e < n_entries; ++e) {
        const uint8_t* ent = bytes.data() + 2ULL + static_cast<size_t>(e) * 24ULL;
        char nm_buf[17]{};
        std::memcpy(nm_buf, ent, 16);
        const std::string nm = detail::ascii_lower(detail::trim_ascii(nm_buf));
        const int16_t etype = detail::rd_i16(ent + 16);
        const uint32_t elen = detail::rd_u32(ent + 18);
        if (elen == 0u || cur_data_off + elen > bytes.size()) break;

        if (nm == "wavelength" && elen >= 4u) {
            wavelength_nm = (etype == 6 || elen >= 8u) ? detail::rd_f64(bytes.data() + cur_data_off)
                                                       : static_cast<double>(detail::rd_f32(bytes.data() + cur_data_off));
        } else if (nm == "mult" && elen >= 2u) {
            if (elen >= 4u) mult = static_cast<double>(detail::rd_f32(bytes.data() + cur_data_off));
            else mult = static_cast<double>(detail::rd_u16(bytes.data() + cur_data_off));
        } else if (nm == "pixel_size" && elen >= 4u) {
            px_size_mm = (etype == 6 || elen >= 8u) ? detail::rd_f64(bytes.data() + cur_data_off)
                                                    : static_cast<double>(detail::rd_f32(bytes.data() + cur_data_off));
        } else if (nm == "raw_data" || nm == "opd_data") {
            raw_off = cur_data_off;
            raw_len = elen;
        }
        cur_data_off += elen;
    }

    if (raw_off == 0 || raw_len < 10ULL) return false;
    const uint16_t nx = detail::rd_u16(bytes.data() + raw_off);
    const uint16_t ny = detail::rd_u16(bytes.data() + raw_off + 2);
    const uint16_t bpp = detail::rd_u16(bytes.data() + raw_off + 4);
    if (nx < 2 || ny < 2 || (bpp != 2 && bpp != 4)) return false;
    const size_t need = 6ULL + static_cast<size_t>(nx) * static_cast<size_t>(ny) * static_cast<size_t>(bpp);
    if (raw_len < need) return false;

    const double wave_um = (wavelength_nm > 10.0) ? (wavelength_nm * 1e-3) : (wavelength_nm > 0.0 ? wavelength_nm : 0.6328);
    const double z_scale = wave_um / (std::max)(mult, 1e-6);

    out.nx = nx;
    out.ny = ny;
    out.dx_um = (px_size_mm > 0.0) ? (px_size_mm * 1000.0) : 2.0;
    out.dy_um = out.dx_um;
    out.z_um.resize(static_cast<size_t>(nx) * static_cast<size_t>(ny));
    const uint8_t* p = bytes.data() + raw_off + 6ULL;
    for (size_t i = 0; i < out.z_um.size(); ++i) {
        if (bpp == 4) {
            const float fv = detail::rd_f32(p + i * 4ULL);
            out.z_um[i] = (!std::isfinite(fv) || std::abs(fv) > 1e20f)
                ? std::numeric_limits<double>::quiet_NaN()
                : static_cast<double>(fv) * z_scale;
        } else {
            const int16_t iv = detail::rd_i16(p + i * 2ULL);
            out.z_um[i] = (iv == 32767 || iv == -32768)
                ? std::numeric_limits<double>::quiet_NaN()
                : static_cast<double>(iv) * z_scale;
        }
    }
    out.name = detail::filename_base(filepath);
    out.format_magic = L"WYKO OPD";
    out.type_label = L"Interferometer (OPD)";
    out.valid = true;
    return true;
}

inline bool WriteSyntheticWykoOpd(const std::wstring& filepath, int nx = 96, int ny = 96) {
    if (filepath.empty() || nx < 8 || ny < 8) return false;
    const uint32_t dir_entries = 5u; // Directory, Wavelength, Pixel_size, Mult, RAW_DATA
    const uint32_t dir_len = dir_entries * 24u;
    const size_t raw_len = 6ULL + static_cast<size_t>(nx) * static_cast<size_t>(ny) * 4ULL;
    const size_t total = 2ULL + dir_len + 4ULL + 4ULL + 4ULL + raw_len;
    std::vector<uint8_t> buf(total, 0);
    buf[0] = 0x01; buf[1] = 0x00;

    auto write_ent = [&](int idx, const char* name, int16_t type, uint32_t len) {
        uint8_t* e = buf.data() + 2ULL + static_cast<size_t>(idx) * 24ULL;
        std::memset(e, ' ', 16);
        std::memcpy(e, name, (std::min<size_t>)(16, std::strlen(name)));
        detail::wr_i16(e + 16, type);
        detail::wr_u32(e + 18, len);
    };
    write_ent(0, "Directory", 3, dir_len);
    write_ent(1, "Wavelength", 7, 4u);
    write_ent(2, "Pixel_size", 7, 4u);
    write_ent(3, "Mult", 7, 4u);
    write_ent(4, "RAW_DATA", 1, static_cast<uint32_t>(raw_len));

    size_t off = 2ULL + dir_len;
    detail::wr_f32(buf.data() + off, 632.8f); off += 4ULL;
    detail::wr_f32(buf.data() + off, 0.002f); off += 4ULL; // 2 um/px
    detail::wr_f32(buf.data() + off, 1.0f);   off += 4ULL;
    detail::wr_u16(buf.data() + off, static_cast<uint16_t>(nx));
    detail::wr_u16(buf.data() + off + 2, static_cast<uint16_t>(ny));
    detail::wr_u16(buf.data() + off + 4, 4u);
    uint8_t* p = buf.data() + off + 6ULL;
    const double cx = 0.5 * (nx - 1), cy = 0.5 * (ny - 1);
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const double r2 = ((x - cx) * (x - cx) + (y - cy) * (y - cy)) * 4.0;
            const double z_um = 4.0 - r2 / (2.0 * 2500.0);
            const float waves = static_cast<float>(z_um / 0.6328);
            detail::wr_f32(p + (static_cast<size_t>(y) * nx + x) * 4ULL, waves);
        }
    }
    return detail::write_all_bytes(filepath, buf);
}

// ============================================================================
// 5. Wyko Vision64 .opdx Reader & Synthetic Writer
// ============================================================================

inline bool LoadWykoOpdx(const std::wstring& filepath, ExternalSurfaceData& out) {
    out = ExternalSurfaceData{};
    std::vector<uint8_t> bytes;
    if (!detail::read_all_bytes(filepath, bytes) || bytes.size() < 48) return false;
    if (std::memcmp(bytes.data(), "VCA DATA", 8) != 0) return false;

    // Support both structured VCA DATA header block and typed Vision64 tags
    size_t pos = 12ULL;
    int nx = 0, ny = 0;
    double dx_um = 1.0, dy_um = 1.0, z_scale = 1.0;
    size_t raw_off = 0;
    bool is_f64 = false;

    if (bytes.size() >= 48 && detail::rd_u32(bytes.data() + 8) == 1u) {
        const int32_t w = detail::rd_i32(bytes.data() + 12);
        const int32_t h = detail::rd_i32(bytes.data() + 16);
        const double dx_v = detail::rd_f64(bytes.data() + 20);
        const double dy_v = detail::rd_f64(bytes.data() + 28);
        const double zs_v = detail::rd_f64(bytes.data() + 36);
        const uint32_t fmt_v = detail::rd_u32(bytes.data() + 44);
        if (w >= 2 && h >= 2 && w <= 8192 && h <= 8192 && (fmt_v == 4u || fmt_v == 8u)) {
            const size_t need = 48ULL + static_cast<size_t>(w) * static_cast<size_t>(h) * fmt_v;
            if (need <= bytes.size()) {
                nx = w;
                ny = h;
                dx_um = (dx_v > 0.0) ? dx_v : 1.0;
                dy_um = (dy_v > 0.0) ? dy_v : dx_um;
                z_scale = (zs_v > 0.0) ? zs_v : 1.0;
                raw_off = 48ULL;
                is_f64 = (fmt_v == 8u);
            }
        }
    }

    // Fallback scan for Vision64 Matrix block if structured V1 header wasn't matched
    if (nx == 0) {
        while (pos + 6ULL < bytes.size()) {
            const uint16_t nlen = detail::rd_u16(bytes.data() + pos);
            pos += 2ULL;
            if (nlen == 0 || nlen > 128 || pos + nlen + 1ULL > bytes.size()) break;
            const std::string tname = detail::ascii_lower(std::string(reinterpret_cast<const char*>(bytes.data() + pos), nlen));
            pos += nlen;
            const uint8_t dtype = bytes[pos++];
            if (dtype == 0x05 && pos + 8ULL <= bytes.size()) { // double
                const double dv = detail::rd_f64(bytes.data() + pos);
                if (tname.find("pixelwidth") != std::string::npos && dv > 0.0) dx_um = dv * 1000.0;
                if (tname.find("pixelheight") != std::string::npos && dv > 0.0) dy_um = dv * 1000.0;
                pos += 8ULL;
            } else if (dtype == 0x06 && pos + 16ULL <= bytes.size()) { // matrix (nx, ny, float32)
                const int32_t w = detail::rd_i32(bytes.data() + pos);
                const int32_t h = detail::rd_i32(bytes.data() + pos + 4);
                const size_t need = static_cast<size_t>(w) * static_cast<size_t>(h) * 4ULL;
                if (w >= 2 && h >= 2 && pos + 8ULL + need <= bytes.size()) {
                    nx = w; ny = h; raw_off = pos + 8ULL; is_f64 = false;
                    break;
                }
                break;
            } else {
                break;
            }
        }
    }

    if (nx < 2 || ny < 2 || raw_off == 0) return false;
    out.nx = nx;
    out.ny = ny;
    out.dx_um = dx_um;
    out.dy_um = dy_um;
    out.z_um.resize(static_cast<size_t>(nx) * static_cast<size_t>(ny));
    const uint8_t* p = bytes.data() + raw_off;
    for (size_t i = 0; i < out.z_um.size(); ++i) {
        if (is_f64) {
            const double v = detail::rd_f64(p + i * 8ULL);
            out.z_um[i] = (!std::isfinite(v) || std::abs(v) > 1e20) ? std::numeric_limits<double>::quiet_NaN() : v * z_scale;
        } else {
            const float v = detail::rd_f32(p + i * 4ULL);
            out.z_um[i] = (!std::isfinite(v) || std::abs(v) > 1e20f) ? std::numeric_limits<double>::quiet_NaN() : static_cast<double>(v) * z_scale;
        }
    }
    out.name = detail::filename_base(filepath);
    out.format_magic = L"VCA DATA (OPDX)";
    out.type_label = L"Vision64 Surface (OPDX)";
    out.valid = true;
    return true;
}

inline bool WriteSyntheticWykoOpdx(const std::wstring& filepath, int nx = 96, int ny = 96) {
    if (filepath.empty() || nx < 8 || ny < 8) return false;
    const size_t pix_bytes = static_cast<size_t>(nx) * static_cast<size_t>(ny) * 4ULL;
    std::vector<uint8_t> buf(48ULL + pix_bytes, 0);
    std::memcpy(buf.data(), "VCA DATA", 8);
    detail::wr_u32(buf.data() + 8, 1u);
    detail::wr_i32(buf.data() + 12, nx);
    detail::wr_i32(buf.data() + 16, ny);
    detail::wr_f64(buf.data() + 20, 1.5); // dx = 1.5 um
    detail::wr_f64(buf.data() + 28, 1.5); // dy = 1.5 um
    detail::wr_f64(buf.data() + 36, 1.0); // z_scale = 1.0 um
    detail::wr_u32(buf.data() + 44, 4u);  // float32

    uint8_t* p = buf.data() + 48ULL;
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const double step = (y >= ny / 2) ? 3.2 : 0.0;
            const double rip = 0.12 * std::sin(2.0 * detail::kPi * x / 12.0);
            detail::wr_f32(p + (static_cast<size_t>(y) * nx + x) * 4ULL, static_cast<float>(step + rip));
        }
    }
    return detail::write_all_bytes(filepath, buf);
}

inline bool LoadExternalInstrumentFile(const std::wstring& filepath, ExternalSurfaceData& out) {
    std::wstring ext;
    const size_t dot = filepath.find_last_of(L'.');
    if (dot != std::wstring::npos) {
        ext = filepath.substr(dot);
        for (wchar_t& c : ext) c = static_cast<wchar_t>(std::towlower(c));
    }
    if (ext == L".spm") return LoadBrukerSpm(filepath, out);
    if (ext == L".vk4") return LoadKeyenceVk4(filepath, out);
    if (ext == L".opd") return LoadWykoOpd(filepath, out);
    if (ext == L".opdx") return LoadWykoOpdx(filepath, out);
    return false;
}

inline bool GenerateStage23SampleFixtures(const std::wstring& samplesDir) {
    if (samplesDir.empty()) return false;
    std::wstring base = samplesDir;
    if (base.back() != L'\\' && base.back() != L'/') base.push_back(L'\\');
    bool ok = true;
    ok = ok && WriteSyntheticBrukerSpm(base + L"NanoScope_Grating.spm", 96, 96);
    ok = ok && WriteSyntheticKeyenceVk4(base + L"LaserConfocal_Step.vk4", 96, 96);
    ok = ok && WriteSyntheticWykoOpd(base + L"Interferometer_Lens.opd", 96, 96);
    ok = ok && WriteSyntheticWykoOpdx(base + L"Vision64_Step.opdx", 96, 96);
    return ok;
}

} // namespace m11::extfmt
