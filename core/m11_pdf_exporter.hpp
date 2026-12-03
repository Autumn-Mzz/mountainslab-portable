#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WINDOWS_
#include <windows.h>
#endif
#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <memory>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "m11_batch_stats.hpp"
#include "m11_canvas_renderer.hpp"
#include "m11_i18n_lang.hpp"
#include "m11_project_io.hpp"

namespace m11::pdf {

namespace detail {

struct GdiplusSessionGuard {
    ULONG_PTR token = 0;
    bool started = false;

    bool ensure() {
        if (started) return true;
        Gdiplus::GdiplusStartupInput si;
        if (Gdiplus::GdiplusStartup(&token, &si, nullptr) == Gdiplus::Ok) {
            started = true;
            return true;
        }
        return false;
    }

    ~GdiplusSessionGuard() {
        if (started && token != 0) {
            Gdiplus::GdiplusShutdown(token);
        }
    }
};

inline bool get_encoder_clsid(const wchar_t* mimeType, CLSID* outClsid) {
    if (!mimeType || !outClsid) return false;
    UINT num = 0, size = 0;
    if (Gdiplus::GetImageEncodersSize(&num, &size) != Gdiplus::Ok || size == 0) {
        return false;
    }
    std::vector<BYTE> buf(size);
    auto* encoders = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
    if (Gdiplus::GetImageEncoders(num, size, encoders) != Gdiplus::Ok) {
        return false;
    }
    for (UINT i = 0; i < num; ++i) {
        if (encoders[i].MimeType && std::wcscmp(encoders[i].MimeType, mimeType) == 0) {
            *outClsid = encoders[i].Clsid;
            return true;
        }
    }
    return false;
}

template <typename T, typename = void>
struct has_paper_size : std::false_type {};
template <typename T>
struct has_paper_size<T, std::void_t<decltype(std::declval<const T&>().paper_size)>> : std::true_type {};

template <typename T, typename = void>
struct has_for_export : std::false_type {};
template <typename T>
struct has_for_export<T, std::void_t<decltype(std::declval<T&>().for_export)>> : std::true_type {};

template <typename T, typename = void>
struct has_tol_fields : std::false_type {};
template <typename T>
struct has_tol_fields<T, std::void_t<
    decltype(std::declval<const T&>().tol_enabled),
    decltype(std::declval<const T&>().tol_param_idx),
    decltype(std::declval<const T&>().tol_min),
    decltype(std::declval<const T&>().tol_max)
>> : std::true_type {};

template <typename T, typename = void>
struct has_loupe_fields : std::false_type {};
template <typename T>
struct has_loupe_fields<T, std::void_t<
    decltype(std::declval<T&>().show_2d_loupe),
    decltype(std::declval<T&>().runtime_alt_loupe)
>> : std::true_type {};

template <typename T, typename = void>
struct has_display_z_in_nm : std::false_type {};
template <typename T>
struct has_display_z_in_nm<T, std::void_t<decltype(std::declval<const T&>().display_z_in_nm)>> : std::true_type {};

template <typename ViewStateT>
inline bool get_view_display_z_in_nm(const ViewStateT& st) {
    if constexpr (has_display_z_in_nm<ViewStateT>::value) {
        return st.display_z_in_nm;
    } else {
        (void)st;
        return false;
    }
}

/// Canonical 21 linear-Z roughness height parameters scaled by 1000x in nanometer display mode.
inline bool is_linear_z_param_symbol(const std::wstring& sym) {
    static constexpr const wchar_t* kLinearZSyms[] = {
        L"Sa", L"Sq", L"Sz", L"Sp", L"Sv",
        L"Sk", L"Spk", L"Svk", L"Smc", L"Smc_mr50", L"Sxp",
        L"S10z", L"S5p", L"S5v",
        L"Ra", L"Rq", L"Rz", L"Rp", L"Rv",
        L"Rk", L"Rpk", L"Rvk"
    };
    for (const wchar_t* s : kLinearZSyms) {
        if (sym == s) return true;
    }
    return false;
}

inline std::vector<m11::ExportParamRow> build_export_rows_scaled(
    const mt::MetrologyResults& results,
    bool tolEnabled,
    int tolParamIdx,
    double tolMin,
    double tolMax,
    bool displayZInNm
) {
    auto rows = m11::build_export_rows(results, tolEnabled, tolParamIdx, tolMin, tolMax);
    if (!displayZInNm) return rows;
    const size_t n = (std::min)(rows.size(), static_cast<size_t>(mt::kParamCount));
    for (size_t i = 0; i < n; ++i) {
        if (m11::detail::is_linear_z_param_idx(static_cast<int>(i)) ||
            is_linear_z_param_symbol(rows[i].symbol)) {
            rows[i].val_str = m11::fmt_num(results.all41[i] * 1000.0);
            rows[i].unit = L"nm";
        }
    }
    return rows;
}

inline void append_watershed_and_motif_rows(
    std::vector<m11::ExportParamRow>& rows,
    const mt::MetrologyResults& results,
    bool displayZInNm,
    int motifCategory = 4
) {
    struct ExtraRowDef {
        const wchar_t* sym;
        const wchar_t* name;
        double val;
        const wchar_t* unit;
    };
    auto append_list = [&](const ExtraRowDef* items, size_t count, const wchar_t* stdTag, int cat) {
        for (size_t i = 0; i < count; ++i) {
            const auto& it = items[i];
            const bool scaleNm = displayZInNm && is_linear_z_param_symbol(it.sym);
            m11::ExportParamRow r;
            r.symbol = it.sym;
            r.name_zh = it.name;
            r.val_str = m11::fmt_num(scaleNm ? (it.val * 1000.0) : it.val);
            r.unit = scaleNm ? L"nm" : it.unit;
            r.std_tag = stdTag;
            r.category = cat;
            rows.push_back(std::move(r));
        }
    };
    if (results.watershed_study.valid) {
        rows.erase(
            std::remove_if(rows.begin(), rows.end(), [](const m11::ExportParamRow& r) {
                return r.symbol == L"Spd";
            }),
            rows.end()
        );
        const auto& ws = results.watershed_study;
        const ExtraRowDef wsRows[9] = {
            {L"Spd",  L"峰点密度 (Peak Density)",           ws.spd * 1e6, L"1/mm²"},
            {L"Spc",  L"平均峰曲率 (Mean Peak Curvature)",  ws.spc,       L"1/µm"},
            {L"S10z", L"十点特征高度 (10-pt Feature Height)", ws.s10z,      L"µm"},
            {L"S5p",  L"五峰高度 (5-Peak Height)",           ws.s5p,       L"µm"},
            {L"S5v",  L"五谷深度 (5-Valley Depth)",          ws.s5v,       L"µm"},
            {L"Sda",  L"平均封闭谷面积 (Mean Dale Area)",     ws.sda,       L"µm²"},
            {L"Sha",  L"平均封闭山丘面积 (Mean Hill Area)",   ws.sha,       L"µm²"},
            {L"Sdv",  L"平均谷体积 (Mean Dale Volume)",      ws.sdv,       L"µm³"},
            {L"Shv",  L"平均丘体积 (Mean Hill Volume)",      ws.shv,       L"µm³"},
        };
        append_list(wsRows, 9, L"ISO 25178-2", 0);
    }
    if (results.motif_study.valid) {
        const auto& ms = results.motif_study;
        const ExtraRowDef mRows[6] = {
            {L"R",  L"轮廓粗糙度平均深度", ms.r_um,  L"\u00B5m"},
            {L"Rx", L"轮廓粗糙度最大深度", ms.rx_um, L"\u00B5m"},
            {L"AR", L"轮廓粗糙度平均间距", ms.ar_um, L"\u00B5m"},
            {L"W",  L"轮廓波纹度平均深度", ms.w_um,  L"\u00B5m"},
            {L"Wx", L"轮廓波纹度最大深度", ms.wx_um, L"\u00B5m"},
            {L"AW", L"轮廓波纹度平均间距", ms.aw_um, L"\u00B5m"},
        };
        append_list(mRows, 6, L"ISO 12085", motifCategory);
    }
}

template <typename ViewStateT>
inline int get_view_paper_size(const ViewStateT& st) {
    if constexpr (has_paper_size<ViewStateT>::value) {
        return st.paper_size;
    } else {
        (void)st;
        return 0;
    }
}

template <typename ViewStateT>
inline void set_view_for_export(ViewStateT& st, bool val) {
    if constexpr (has_for_export<ViewStateT>::value) {
        st.for_export = val;
    } else {
        (void)st;
        (void)val;
    }
}

template <typename ViewStateT>
inline void sync_view_tolerance(
    const ViewStateT& st,
    bool& ioEnabled,
    int& ioParamIdx,
    double& ioMin,
    double& ioMax
) {
    if constexpr (has_tol_fields<ViewStateT>::value) {
        if (!ioEnabled && st.tol_enabled) {
            ioEnabled = st.tol_enabled;
            ioParamIdx = st.tol_param_idx;
            ioMin = st.tol_min;
            ioMax = st.tol_max;
        }
    } else {
        (void)st;
        (void)ioEnabled;
        (void)ioParamIdx;
        (void)ioMin;
        (void)ioMax;
    }
}

template <typename ViewStateT>
inline void assign_view_tolerance(
    ViewStateT& st,
    bool enabled,
    int paramIdx,
    double tolMin,
    double tolMax
) {
    if constexpr (has_tol_fields<ViewStateT>::value) {
        st.tol_enabled = enabled;
        st.tol_param_idx = paramIdx;
        st.tol_min = tolMin;
        st.tol_max = tolMax;
    } else {
        (void)st;
        (void)enabled;
        (void)paramIdx;
        (void)tolMin;
        (void)tolMax;
    }
}

struct QcSummary {
    bool active = false;
    bool pass = true;
    std::wstring symbol;
    std::wstring valueText;
    std::wstring unit;
    std::wstring rangeText;
    std::wstring statusWide;
    std::string statusAscii;
};

inline QcSummary build_qc_summary(
    const mt::MetrologyResults& results,
    bool tolEnabled,
    int tolParamIdx,
    double tolMin,
    double tolMax,
    bool isEn,
    bool displayZInNm = false
) {
    QcSummary q;
    if (!tolEnabled) return q;
    const int idx = (std::clamp)(tolParamIdx, 0, mt::kParamCount - 1);
    const auto& meta = mt::get_param_meta(idx, nullptr);
    const bool scaleNm = displayZInNm && m11::detail::is_linear_z_param_idx(idx);
    const double mult = scaleNm ? 1000.0 : 1.0;
    const double val = results.all41[idx];
    q.active = true;
    q.pass = std::isfinite(val) && (val >= tolMin && val <= tolMax);
    q.symbol = meta.symbol;
    q.valueText = m11::fmt_num(val * mult);
    q.unit = scaleNm ? L"nm" : meta.unit;
    q.rangeText = L"[" + m11::fmt_num(tolMin * mult) + L".." + m11::fmt_num(tolMax * mult) + L"]";
    const std::wstring tag = q.pass
        ? (isEn ? L"QC: PASS" : L"QC: PASS (\u5408\u683C)")
        : (isEn ? L"QC: FAIL" : L"QC: FAIL (\u8D85\u5DEE)");
    q.statusWide = tag + L"  |  " + q.symbol + L" = " + q.valueText +
                   (q.unit.empty() ? L"" : (L" " + q.unit)) + L"  " + q.rangeText;
    q.statusAscii = std::string(q.pass ? "QC: PASS " : "QC: FAIL ") +
                    mt::wide_to_utf8(q.symbol) + "=" + mt::wide_to_utf8(q.valueText) +
                    " " + mt::wide_to_utf8(q.rangeText);
    return q;
}

struct PaperDimensions {
    int baseW = 742;
    int baseH = 1050;
    double ptW = 595.28;
    double ptH = 841.89;
};

inline PaperDimensions get_paper_dimensions(int paperSize, bool landscape) {
    PaperDimensions d{};
    switch (paperSize) {
    case 1: // A3 (842 x 1191 pt)
        d.baseW = 1050;
        d.baseH = 1485;
        d.ptW = 841.89;
        d.ptH = 1190.55;
        break;
    case 2: // Letter (612 x 792 pt)
        d.baseW = 763;
        d.baseH = 988;
        d.ptW = 612.00;
        d.ptH = 792.00;
        break;
    case 3: // 16:9 widescreen (842 x 474 pt when landscape)
        d.baseW = 591;
        d.baseH = 1050;
        d.ptW = 474.00;
        d.ptH = 842.00;
        break;
    case 0: // A4 (595.28 x 841.89 pt)
    default:
        d.baseW = 742;
        d.baseH = 1050;
        d.ptW = 595.28;
        d.ptH = 841.89;
        break;
    }
    if (landscape) {
        std::swap(d.baseW, d.baseH);
        std::swap(d.ptW, d.ptH);
    }
    return d;
}

template <typename ViewStateT>
inline void prepare_clean_export_state(
    ViewStateT& copy,
    int pageIdx,
    double pageZoom = 1.0,
    bool showDots = true
) {
    copy.save_current_page_state();
    const int pageCount = (std::max)(1, static_cast<int>(copy.pages.size()));
    const int targetIdx = (std::clamp)(pageIdx, 0, pageCount - 1);
    copy.switch_to_page(targetIdx);

    copy.show_margins = false;
    copy.show_nonprint = false;
    copy.show_dots = showDots;
    copy.continuous_pages = false;
    copy.screen_frames_only = false;
    copy.page_zoom = pageZoom;
    copy.scroll_x = 0.0;
    copy.scroll_y = 0.0;
    copy.show_light_orb = false;
    copy.doc_locked = false;
    copy.selected_vp = -1;
    copy.runtime_export_active = true;
    set_view_for_export(copy, true);
    if constexpr (has_loupe_fields<ViewStateT>::value) {
        copy.show_2d_loupe = false;
        copy.runtime_alt_loupe = false;
    }
    for (auto& f : copy.frames) {
        f.selected = false;
    }
    copy.hovered_frame_idx = -1;
    copy.hovered_quick_max_frame_idx = -1;
    copy.selected_annot_idx = -1;
    copy.snap_guides_v.clear();
    copy.snap_guides_h.clear();
    if (!copy.fullscreen_frame) {
        copy.active_frame_idx = -1;
    }
}

inline std::unique_ptr<Gdiplus::Bitmap> render_page_to_bitmap(
    const m11::CanvasViewState& docState,
    int pageIdx,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& results,
    double scale,
    bool* outLandscape = nullptr,
    double* outPtW = nullptr,
    double* outPtH = nullptr
) {
    const double z = (std::clamp)(scale, 0.25, 4.0);
    m11::CanvasViewState copy = docState;
    prepare_clean_export_state(copy, pageIdx, z, docState.show_dots);

    const int paperSize = get_view_paper_size(copy);
    const PaperDimensions pd = get_paper_dimensions(paperSize, copy.landscape_a4);
    const int pxW = (std::max)(64, static_cast<int>(std::lround(static_cast<double>(pd.baseW) * z)));
    const int pxH = (std::max)(64, static_cast<int>(std::lround(static_cast<double>(pd.baseH) * z)));
    if (outLandscape) *outLandscape = copy.landscape_a4;
    if (outPtW) *outPtW = pd.ptW;
    if (outPtH) *outPtH = pd.ptH;

    const m11::A4SheetMetrics mChk = m11::compute_a4_metrics(pxW, pxH, copy, false, true);
    const int renderW = (mChk.sheet_w > 0) ? mChk.sheet_w : pxW;
    const int renderH = (mChk.sheet_h > 0) ? mChk.sheet_h : pxH;

    auto bmp = std::make_unique<Gdiplus::Bitmap>(pxW, pxH, PixelFormat32bppARGB);
    if (bmp->GetLastStatus() != Gdiplus::Ok) return nullptr;
    {
        Gdiplus::Graphics g(bmp.get());
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetCompositingQuality(Gdiplus::CompositingQualityHighQuality);
        if (renderW != pxW || renderH != pxH) {
            g.ScaleTransform(
                static_cast<Gdiplus::REAL>(pxW) / static_cast<Gdiplus::REAL>(renderW),
                static_cast<Gdiplus::REAL>(pxH) / static_cast<Gdiplus::REAL>(renderH)
            );
        }
        m11::render_a4_document_composite(g, renderW, renderH, copy, grid, results, false, true);
    }
    return bmp;
}

inline bool encode_bitmap_to_bytes(
    Gdiplus::Bitmap& bmp,
    const wchar_t* mimeType,
    const Gdiplus::EncoderParameters* ep,
    std::vector<uint8_t>& outBytes
) {
    outBytes.clear();
    if (!mimeType || bmp.GetLastStatus() != Gdiplus::Ok) return false;

    CLSID clsid{};
    if (!get_encoder_clsid(mimeType, &clsid)) return false;

    IStream* pStream = nullptr;
    if (FAILED(::CreateStreamOnHGlobal(nullptr, TRUE, &pStream)) || !pStream) {
        return false;
    }

    const Gdiplus::Status st = bmp.Save(pStream, &clsid, ep);
    bool ok = false;
    if (st == Gdiplus::Ok) {
        LARGE_INTEGER zero{};
        ULARGE_INTEGER endPos{};
        if (SUCCEEDED(pStream->Seek(zero, STREAM_SEEK_END, &endPos)) &&
            endPos.QuadPart > 0 &&
            endPos.QuadPart <= 512ULL * 1024ULL * 1024ULL) {
            const ULONG byteCount = static_cast<ULONG>(endPos.QuadPart);
            if (SUCCEEDED(pStream->Seek(zero, STREAM_SEEK_SET, nullptr))) {
                outBytes.resize(byteCount);
                ULONG readBytes = 0;
                if (SUCCEEDED(pStream->Read(outBytes.data(), byteCount, &readBytes)) && readBytes == byteCount) {
                    ok = true;
                }
            }
        }
    }
    pStream->Release();
    if (!ok) outBytes.clear();
    return ok;
}

inline bool encode_bitmap_to_jpeg(
    Gdiplus::Bitmap& bmp,
    ULONG quality,
    std::vector<uint8_t>& outJpeg
) {
    Gdiplus::EncoderParameters ep{};
    ep.Count = 1;
    ep.Parameter[0].Guid = Gdiplus::EncoderQuality;
    ep.Parameter[0].Type = Gdiplus::EncoderParameterValueTypeLong;
    ep.Parameter[0].NumberOfValues = 1;
    ep.Parameter[0].Value = &quality;
    if (!encode_bitmap_to_bytes(bmp, L"image/jpeg", &ep, outJpeg)) return false;
    if (outJpeg.size() < 4 || outJpeg[0] != 0xFF || outJpeg[1] != 0xD8) {
        outJpeg.clear();
        return false;
    }
    return true;
}

inline bool encode_bitmap_to_png(
    Gdiplus::Bitmap& bmp,
    std::vector<uint8_t>& outPng
) {
    if (!encode_bitmap_to_bytes(bmp, L"image/png", nullptr, outPng)) return false;
    if (outPng.size() < 8 || outPng[0] != 0x89 || outPng[1] != 0x50 || outPng[2] != 0x4E || outPng[3] != 0x47) {
        outPng.clear();
        return false;
    }
    return true;
}

inline std::string pdf_escape_literal(const std::string& text) {
    std::string out;
    out.reserve(text.size() + 8);
    for (char ch : text) {
        if (ch == '\\' || ch == '(' || ch == ')') {
            out.push_back('\\');
        }
        out.push_back(ch);
    }
    return out;
}

inline std::string pdf_encode_text_string(const std::wstring& ws) {
    bool pureAscii = true;
    for (wchar_t ch : ws) {
        if (ch < 0x20 || ch > 0x7E) {
            pureAscii = false;
            break;
        }
    }
    if (pureAscii) {
        std::string ascii;
        ascii.reserve(ws.size());
        for (wchar_t ch : ws) {
            ascii.push_back(static_cast<char>(ch));
        }
        return "(" + pdf_escape_literal(ascii) + ")";
    }

    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(6 + ws.size() * 4);
    out.append("<FEFF");
    for (wchar_t ch : ws) {
        const uint16_t u = static_cast<uint16_t>(ch);
        out.push_back(kHex[(u >> 12) & 0x0F]);
        out.push_back(kHex[(u >> 8) & 0x0F]);
        out.push_back(kHex[(u >> 4) & 0x0F]);
        out.push_back(kHex[u & 0x0F]);
    }
    out.push_back('>');
    return out;
}

struct PdfRenderedPage {
    int widthPx = 0;
    int heightPx = 0;
    bool landscape = false;
    double ptW = 595.28;
    double ptH = 841.89;
    std::vector<uint8_t> jpeg;
};

inline bool write_pdf14_binary(
    const std::wstring& pdfPath,
    const std::vector<PdfRenderedPage>& pages,
    size_t& outTotalBytes,
    const std::wstring& extraSubjectSuffix = L""
) {
    outTotalBytes = 0;
    if (pdfPath.empty() || pages.empty()) return false;

    std::string pdf;
    size_t estBytes = 4096;
    for (const auto& pg : pages) {
        estBytes += pg.jpeg.size() + 512;
    }
    pdf.reserve(estBytes);

    // PDF 1.4 binary header with 4 high-bit bytes comment
    pdf.append("%PDF-1.4\n%\xE2\xE3\xCF\xD3\n");

    const int pageCount = static_cast<int>(pages.size());
    const int totalObjs = 4 + pageCount * 3;
    std::vector<size_t> objOffsets(static_cast<size_t>(totalObjs) + 1, 0);

    auto begin_obj = [&](int objId) {
        objOffsets[static_cast<size_t>(objId)] = pdf.size();
        pdf.append(std::to_string(objId));
        pdf.append(" 0 obj\n");
    };
    auto end_obj = [&]() {
        pdf.append("endobj\n");
    };

    // 1: Catalog
    begin_obj(1);
    pdf.append("<< /Type /Catalog /Pages 2 0 R >>\n");
    end_obj();

    // 2: Pages
    begin_obj(2);
    pdf.append("<< /Type /Pages /Kids [");
    for (int p = 0; p < pageCount; ++p) {
        if (p > 0) pdf.push_back(' ');
        pdf.append(std::to_string(5 + p * 3));
        pdf.append(" 0 R");
    }
    pdf.append("] /Count ");
    pdf.append(std::to_string(pageCount));
    pdf.append(" >>\n");
    end_obj();

    // 3: Standard Type1 Font (Helvetica)
    begin_obj(3);
    pdf.append("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>\n");
    end_obj();

    // 4: Info Dictionary (bilingual metadata via m11::i18n::IsEnglish)
    const bool isEn = m11::i18n::IsEnglish();
    const std::wstring pdfTitle = isEn
        ? L"Surface Topography Analysis Report"
        : L"MountainsLab Premium 11 表面形貌测量分析报告";
    const std::wstring pdfSubjectBase = isEn
        ? L"ISO 25178 / ISO 4287 Surface Metrology Report"
        : L"ISO 25178 / ISO 4287 表面形貌与粗糙度计量报告";
    const std::wstring pdfSubject = extraSubjectSuffix.empty()
        ? pdfSubjectBase
        : (pdfSubjectBase + L" | " + extraSubjectSuffix);
    const std::wstring pdfCreator = isEn
        ? L"MountainsLab Premium 11 Portable"
        : L"MountainsLab Premium 11";

    SYSTEMTIME lt{};
    ::GetLocalTime(&lt);
    char dateBuf[32]{};
    std::snprintf(dateBuf, sizeof(dateBuf), "D:%04u%02u%02u%02u%02u%02u",
                  lt.wYear, lt.wMonth, lt.wDay, lt.wHour, lt.wMinute, lt.wSecond);
    begin_obj(4);
    pdf.append("<< /Title ");
    pdf.append(pdf_encode_text_string(pdfTitle));
    pdf.append(" /Subject ");
    pdf.append(pdf_encode_text_string(pdfSubject));
    pdf.append(" /Creator ");
    pdf.append(pdf_encode_text_string(pdfCreator));
    pdf.append(" /Producer (MountainsLab m11_pdf_exporter) /CreationDate (");
    pdf.append(dateBuf);
    pdf.append(") >>\n");
    end_obj();

    // Per-page objects: Page (5+3p), Content Stream (6+3p), Image XObject (7+3p)
    for (int p = 0; p < pageCount; ++p) {
        const auto& pg = pages[static_cast<size_t>(p)];
        const int pageObjId = 5 + p * 3;
        const int contObjId = 6 + p * 3;
        const int imgObjId  = 7 + p * 3;

        char mediaBoxW[32]{};
        char mediaBoxH[32]{};
        std::snprintf(mediaBoxW, sizeof(mediaBoxW), "%.2f", pg.ptW);
        std::snprintf(mediaBoxH, sizeof(mediaBoxH), "%.2f", pg.ptH);

        begin_obj(pageObjId);
        pdf.append("<< /Type /Page /Parent 2 0 R /MediaBox [0 0 ");
        pdf.append(mediaBoxW);
        pdf.push_back(' ');
        pdf.append(mediaBoxH);
        pdf.append("] /Resources << /XObject << /Im0 ");
        pdf.append(std::to_string(imgObjId));
        pdf.append(" 0 R >> /Font << /F1 3 0 R >> >> /Contents ");
        pdf.append(std::to_string(contObjId));
        pdf.append(" 0 R >>\n");
        end_obj();

        char footerText[128]{};
        if (isEn) {
            std::snprintf(footerText, sizeof(footerText),
                          "Surface Topography Analysis Report  |  Page %d of %d",
                          p + 1, pageCount);
        } else {
            std::snprintf(footerText, sizeof(footerText),
                          "MountainsLab Premium 11 Metrology Report  |  Page %d / %d",
                          p + 1, pageCount);
        }
        std::ostringstream content;
        content << "q\n"
                << mediaBoxW << " 0 0 " << mediaBoxH << " 0 0 cm\n"
                << "/Im0 Do\n"
                << "Q\n"
                << "BT\n"
                << "/F1 7 Tf\n"
                << "0.42 0.48 0.54 rg\n"
                << "16 6 Td\n"
                << "(" << pdf_escape_literal(footerText) << ") Tj\n"
                << "ET\n";
        const std::string contentStr = content.str();

        begin_obj(contObjId);
        pdf.append("<< /Length ");
        pdf.append(std::to_string(contentStr.size()));
        pdf.append(" >>\nstream\n");
        pdf.append(contentStr);
        pdf.append("\nendstream\n");
        end_obj();

        begin_obj(imgObjId);
        pdf.append("<< /Type /XObject /Subtype /Image /Width ");
        pdf.append(std::to_string(pg.widthPx));
        pdf.append(" /Height ");
        pdf.append(std::to_string(pg.heightPx));
        pdf.append(" /ColorSpace /DeviceRGB /BitsPerComponent 8 /Filter /DCTDecode /Length ");
        pdf.append(std::to_string(pg.jpeg.size()));
        pdf.append(" >>\nstream\n");
        pdf.append(reinterpret_cast<const char*>(pg.jpeg.data()), pg.jpeg.size());
        pdf.append("\nendstream\n");
        end_obj();
    }

    // Cross-reference table (each entry strictly 20 bytes in binary mode)
    const size_t xrefOffset = pdf.size();
    pdf.append("xref\n0 ");
    pdf.append(std::to_string(totalObjs + 1));
    pdf.append("\n0000000000 65535 f \n");
    for (int id = 1; id <= totalObjs; ++id) {
        char entry[32]{};
        std::snprintf(entry, sizeof(entry), "%010llu 00000 n \n",
                      static_cast<unsigned long long>(objOffsets[static_cast<size_t>(id)]));
        pdf.append(entry, 20);
    }

    pdf.append("trailer\n<< /Size ");
    pdf.append(std::to_string(totalObjs + 1));
    pdf.append(" /Root 1 0 R /Info 4 0 R >>\nstartxref\n");
    pdf.append(std::to_string(static_cast<unsigned long long>(xrefOffset)));
    pdf.append("\n%%EOF\n");

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, pdfPath.c_str(), L"wb") != 0 || !fp) {
        return false;
    }
    const size_t written = std::fwrite(pdf.data(), 1, pdf.size(), fp);
    const int closed = std::fclose(fp);
    if (written != pdf.size() || closed != 0) {
        return false;
    }

    outTotalBytes = pdf.size();
    return true;
}

} // namespace detail

/// Renders a single A4 document page cleanly at high resolution (no selection borders,
/// page margins, or desktop background) and writes it as a PNG file.
inline bool ExportPagePngHighRes(
    const std::wstring& pngPath,
    const m11::CanvasViewState& docState,
    int pageIdx,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& results,
    double scale = 2.2
) {
    if (pngPath.empty()) return false;

    detail::GdiplusSessionGuard gdip;
    if (!gdip.ensure()) return false;

    auto bmp = detail::render_page_to_bitmap(docState, pageIdx, grid, results, scale, nullptr);
    if (!bmp) return false;

    CLSID pngClsid{};
    if (!detail::get_encoder_clsid(L"image/png", &pngClsid)) return false;
    if (bmp->Save(pngPath.c_str(), &pngClsid, nullptr) != Gdiplus::Ok) return false;

    return ::GetFileAttributesW(pngPath.c_str()) != INVALID_FILE_ATTRIBUTES;
}

/// Renders every page in docState at high DPI, encodes each page as quality-95 JPEG,
/// and writes a standards-compliant multi-page %PDF-1.4 binary document.
inline bool ExportDocumentPdf(
    const std::wstring& pdfPath,
    const m11::CanvasViewState& docState,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& results,
    int renderDpi = 200,
    std::string* outDiag = nullptr
) {
    if (outDiag) outDiag->clear();
    if (pdfPath.empty()) {
        if (outDiag) *outDiag = "ExportDocumentPdf failed: empty pdfPath";
        return false;
    }

    detail::GdiplusSessionGuard gdip;
    if (!gdip.ensure()) {
        if (outDiag) *outDiag = "ExportDocumentPdf failed: GDI+ initialization failed";
        return false;
    }

    const int safeDpi = (std::clamp)(renderDpi, 72, 384);
    const double scale = static_cast<double>(safeDpi) / 96.0;
    const int pageCount = (std::max)(1, static_cast<int>(docState.pages.size()));

    std::vector<detail::PdfRenderedPage> rendered;
    rendered.reserve(static_cast<size_t>(pageCount));

    for (int p = 0; p < pageCount; ++p) {
        bool isLandscape = docState.landscape_a4;
        double ptW = 595.28, ptH = 841.89;
        auto bmp = detail::render_page_to_bitmap(docState, p, grid, results, scale, &isLandscape, &ptW, &ptH);
        if (!bmp) {
            if (outDiag) {
                *outDiag = "ExportDocumentPdf failed: render_page_to_bitmap failed on page " + std::to_string(p + 1);
            }
            return false;
        }

        detail::PdfRenderedPage rp;
        rp.widthPx = static_cast<int>(bmp->GetWidth());
        rp.heightPx = static_cast<int>(bmp->GetHeight());
        rp.landscape = isLandscape;
        rp.ptW = ptW;
        rp.ptH = ptH;
        if (!detail::encode_bitmap_to_jpeg(*bmp, 95, rp.jpeg)) {
            if (outDiag) {
                *outDiag = "ExportDocumentPdf failed: JPEG encoding failed on page " + std::to_string(p + 1);
            }
            return false;
        }
        rendered.push_back(std::move(rp));
    }

    bool tolEnabled = false;
    int tolParamIdx = -1;
    double tolMin = 0.0, tolMax = 0.0;
    detail::sync_view_tolerance(docState, tolEnabled, tolParamIdx, tolMin, tolMax);
    const detail::QcSummary qc = detail::build_qc_summary(
        results, tolEnabled, tolParamIdx, tolMin, tolMax,
        m11::i18n::IsEnglish(), detail::get_view_display_z_in_nm(docState));

    size_t totalBytes = 0;
    if (!detail::write_pdf14_binary(pdfPath, rendered, totalBytes, qc.active ? qc.statusWide : L"")) {
        if (outDiag) {
            *outDiag = "ExportDocumentPdf failed: unable to write PDF file";
        }
        return false;
    }

    if (outDiag) {
        std::ostringstream oss;
        if (m11::i18n::IsEnglish()) {
            oss << "Surface Topography Analysis Report (PDF-1.4): pages=" << pageCount
                << " (Page 1 of " << pageCount << ")"
                << ", total_bytes=" << totalBytes
                << ", dpi=" << safeDpi;
        } else {
            oss << "PDF-1.4 exported: pages=" << pageCount
                << ", total_bytes=" << totalBytes
                << ", dpi=" << safeDpi;
        }
        if (qc.active) {
            oss << ", " << qc.statusAscii;
        }
        oss << ", jpeg_bytes=[";
        for (size_t i = 0; i < rendered.size(); ++i) {
            if (i > 0) oss << ", ";
            oss << "p" << (i + 1) << ":" << rendered[i].jpeg.size()
                << "(" << rendered[i].widthPx << "x" << rendered[i].heightPx << ")";
        }
        oss << "]";
        *outDiag = oss.str();
    }

    return ::GetFileAttributesW(pdfPath.c_str()) != INVALID_FILE_ATTRIBUTES;
}

namespace detail {

inline bool is_dir_exists_w(const std::wstring& dirPath) {
    if (dirPath.empty()) return false;
    const DWORD attr = ::GetFileAttributesW(dirPath.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

inline std::wstring join_path_w(const std::wstring& dirPath, const std::wstring& child) {
    if (dirPath.empty()) return child;
    if (child.empty()) return dirPath;
    std::wstring out = dirPath;
    while (!out.empty() && (out.back() == L'\\' || out.back() == L'/')) {
        out.pop_back();
    }
    size_t pos = 0;
    while (pos < child.size() && (child[pos] == L'\\' || child[pos] == L'/')) {
        ++pos;
    }
    out.push_back(L'\\');
    out.append(child.substr(pos));
    return out;
}

inline bool create_directories_recursive(const std::wstring& rawPath) {
    if (rawPath.empty()) return false;
    std::wstring path = rawPath;
    for (auto& ch : path) {
        if (ch == L'/') ch = L'\\';
    }
    while (path.size() > 3 && path.back() == L'\\') {
        path.pop_back();
    }
    if (is_dir_exists_w(path)) return true;

    size_t start = 0;
    if (path.size() >= 2 && path[1] == L':') {
        start = 3; // skip drive prefix
    } else if (path.size() >= 2 && path[0] == L'\\' && path[1] == L'\\') {
        // UNC path: skip "\\server\share\"
        size_t s1 = path.find(L'\\', 2);
        size_t s2 = (s1 != std::wstring::npos) ? path.find(L'\\', s1 + 1) : std::wstring::npos;
        start = (s2 != std::wstring::npos) ? (s2 + 1) : path.size();
    }

    for (size_t i = start; i <= path.size(); ++i) {
        if (i == path.size() || path[i] == L'\\') {
            const std::wstring sub = path.substr(0, i);
            if (!sub.empty() && !is_dir_exists_w(sub)) {
                if (!::CreateDirectoryW(sub.c_str(), nullptr)) {
                    if (::GetLastError() != ERROR_ALREADY_EXISTS || !is_dir_exists_w(sub)) {
                        return false;
                    }
                }
            }
        }
    }
    return is_dir_exists_w(path);
}

inline std::wstring sanitize_bundle_token(const std::wstring& rawName) {
    std::wstring base = rawName;
    const size_t slashPos = base.find_last_of(L"\\/");
    if (slashPos != std::wstring::npos) {
        base = base.substr(slashPos + 1);
    }
    const size_t dotPos = base.find_last_of(L'.');
    if (dotPos != std::wstring::npos && dotPos > 0) {
        std::wstring ext = base.substr(dotPos);
        for (auto& c : ext) {
            if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
        }
        if (ext == L".sur" || ext == L".pro" || ext == L".m11" || ext == L".txt" || ext == L".csv") {
            base = base.substr(0, dotPos);
        }
    }

    std::wstring clean;
    clean.reserve(base.size());
    bool prevUnderscore = false;
    for (wchar_t ch : base) {
        const bool bad = (ch < 32) || ch == L'<' || ch == L'>' || ch == L':' ||
                         ch == L'"' || ch == L'/' || ch == L'\\' || ch == L'|' ||
                         ch == L'?' || ch == L'*' || ch == L' ' || ch == L'\t';
        if (bad) {
            if (!prevUnderscore && !clean.empty()) {
                clean.push_back(L'_');
                prevUnderscore = true;
            }
        } else {
            clean.push_back(ch);
            prevUnderscore = (ch == L'_');
        }
    }
    while (!clean.empty() && (clean.back() == L'_' || clean.back() == L'.')) {
        clean.pop_back();
    }
    if (clean.size() > 48) {
        clean.resize(48);
        while (!clean.empty() && clean.back() == L'_') clean.pop_back();
    }
    return clean.empty() ? L"Surface" : clean;
}

inline bool export_single_frame_png(
    const std::wstring& outPath,
    const m11::CanvasViewState& cleanPageState,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& results,
    const m11::StudyFrameItem& frameItem,
    int fixedLogW = 0,
    int fixedLogH = 0,
    double fixedScale = 2.4
) {
    if (outPath.empty()) return false;
    int logW = fixedLogW;
    int logH = fixedLogH;
    if (logW <= 0 || logH <= 0) {
        const double sheetBaseW = cleanPageState.landscape_a4 ? 1050.0 : 742.0;
        const double sheetBaseH = cleanPageState.landscape_a4 ? 742.0 : 1050.0;
        double rawLogW = (std::max)(120.0, static_cast<double>(frameItem.nw) * sheetBaseW);
        double rawLogH = (std::max)(90.0, static_cast<double>(frameItem.nh) * sheetBaseH);
        const double minScale = (std::max)(1.0, (std::max)(480.0 / rawLogW, 340.0 / rawLogH));
        logW = (std::clamp)(static_cast<int>(std::lround(rawLogW * minScale)), 480, 1100);
        logH = (std::clamp)(static_cast<int>(std::lround(rawLogH * minScale)), 340, 840);
    }
    const double renderScale = (std::clamp)(fixedScale, 1.0, 4.0);
    const int pxW = (std::max)(64, static_cast<int>(std::lround(static_cast<double>(logW) * renderScale)));
    const int pxH = (std::max)(64, static_cast<int>(std::lround(static_cast<double>(logH) * renderScale)));

    Gdiplus::Bitmap bmp(pxW, pxH, PixelFormat32bppARGB);
    if (bmp.GetLastStatus() != Gdiplus::Ok) return false;
    {
        Gdiplus::Graphics g(&bmp);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        g.SetCompositingQuality(Gdiplus::CompositingQualityHighQuality);

        Gdiplus::SolidBrush wh(Gdiplus::Color(255, 255, 255, 255));
        g.FillRectangle(&wh, 0, 0, pxW, pxH);
        g.ScaleTransform(static_cast<Gdiplus::REAL>(renderScale), static_cast<Gdiplus::REAL>(renderScale));

        const wchar_t* titleOvr = frameItem.custom_title.empty() ? nullptr : frameItem.custom_title.c_str();
        m11::detail::dispatch_study_frame(g, logW, logH, cleanPageState, grid, results, frameItem, -1, titleOvr);
    }
    return m11::save_gdiplus_bitmap_png(bmp, outPath);
}

inline bool write_bundle_params_csv(
    const std::wstring& csvPath,
    const m11::CanvasViewState& docState,
    const mt::MetrologyResults& results,
    bool tolEnabled,
    int tolParamIdx,
    double tolMin,
    double tolMax,
    const std::vector<mt::CustomUserVar>& userVars
) {
    auto rows = build_export_rows_scaled(
        results, tolEnabled, tolParamIdx, tolMin, tolMax,
        get_view_display_z_in_nm(docState));

    auto cat_label = [](int c) -> const wchar_t* {
        if (c == 0) return L"ISO 25178";
        if (c == 1) return L"ISO 4287";
        if (c == 2) return L"空间/功能";
        if (c == 3) return L"自定义公式";
        if (c == 4) return L"轮廓图形参数";
        if (c == 5) return L"批次统计";
        return L"其他";
    };
    auto tol_label = [](int t) -> const wchar_t* {
        if (t > 0) return L"合格";
        if (t < 0) return L"超差";
        return L"-";
    };

    for (const auto& uv : userVars) {
        m11::ExportParamRow r;
        r.symbol = uv.name;
        r.name_zh = uv.expr.empty() ? L"自定义变量" : uv.expr;
        r.val_str = m11::fmt_num(uv.value);
        r.unit = uv.unit;
        r.std_tag = L"Custom";
        r.category = 3;
        r.tol_state = 0;
        rows.push_back(std::move(r));
    }

    if (results.motif_study.valid) {
        const auto& ms = results.motif_study;
        struct MotifEntry {
            const wchar_t* sym;
            const wchar_t* name;
            double val;
        };
        const MotifEntry items[6] = {
            {L"R",  L"轮廓粗糙度平均深度", ms.r_um},
            {L"Rx", L"轮廓粗糙度最大深度", ms.rx_um},
            {L"AR", L"轮廓粗糙度平均间距", ms.ar_um},
            {L"W",  L"轮廓波纹度平均深度", ms.w_um},
            {L"Wx", L"轮廓波纹度最大深度", ms.wx_um},
            {L"AW", L"轮廓波纹度平均间距", ms.aw_um},
        };
        for (const auto& it : items) {
            m11::ExportParamRow r;
            r.symbol = it.sym;
            r.name_zh = it.name;
            r.val_str = m11::fmt_num(it.val);
            r.unit = L"µm";
            r.std_tag = L"ISO 12085";
            r.category = 4;
            r.tol_state = 0;
            rows.push_back(std::move(r));
        }
    }

    if (docState.batch_spc.active) {
        const auto& spc = docState.batch_spc;
        auto push_spc = [&](const wchar_t* sym, const wchar_t* name, const std::wstring& val, const wchar_t* unit) {
            m11::ExportParamRow r;
            r.symbol = sym;
            r.name_zh = name;
            r.val_str = val;
            r.unit = unit;
            r.std_tag = L"SPC";
            r.category = 5;
            r.tol_state = 0;
            rows.push_back(std::move(r));
        };
        push_spc(L"SPC_Param", L"批次监控参数", spc.param_name, spc.param_unit.c_str());
        push_spc(L"SPC_N", L"批次样本数", std::to_wstring(spc.rows.size()), L"个");
        push_spc(L"SPC_Mean", L"批次均值", m11::fmt_num(spc.mean), spc.param_unit.c_str());
        push_spc(L"SPC_StdDev", L"批次标准差", m11::fmt_num(spc.stddev), spc.param_unit.c_str());
        push_spc(L"SPC_Min", L"批次最小值", m11::fmt_num(spc.min_val), spc.param_unit.c_str());
        push_spc(L"SPC_Max", L"批次最大值", m11::fmt_num(spc.max_val), spc.param_unit.c_str());
        push_spc(L"SPC_Range", L"批次极差", m11::fmt_num(spc.range_val), spc.param_unit.c_str());
        push_spc(L"SPC_PassRate", L"批次合格率", m11::fmt_num(spc.pass_rate_pct), L"%");
        if (spc.has_tol) {
            push_spc(L"SPC_LCL", L"公差下限 LCL", m11::fmt_num(spc.lcl), spc.param_unit.c_str());
            push_spc(L"SPC_UCL", L"公差上限 UCL", m11::fmt_num(spc.ucl), spc.param_unit.c_str());
            push_spc(L"SPC_Cp", L"过程能力 Cp", m11::fmt_num(spc.cp), L"-");
            push_spc(L"SPC_Cpk", L"过程能力指数 Cpk", m11::fmt_num(spc.cpk), L"-");
        }
    }

    std::wstring out = L"符号,名称,数值,单位,标准,分类,公差状态\r\n";
    for (const auto& r : rows) {
        out += m11::detail::csv_escape_field(r.symbol) + L",";
        out += m11::detail::csv_escape_field(r.name_zh) + L",";
        out += m11::detail::csv_escape_field(r.val_str) + L",";
        out += m11::detail::csv_escape_field(r.unit) + L",";
        out += m11::detail::csv_escape_field(r.std_tag) + L",";
        out += m11::detail::csv_escape_field(cat_label(r.category)) + L",";
        out += m11::detail::csv_escape_field(tol_label(r.tol_state)) + L"\r\n";
    }
    return !m11::detail::to_utf8_and_write_bom(csvPath, out).empty();
}

inline bool write_bundle_profile_1024_csv(
    const std::wstring& csvPath,
    const mt::StudiableGrid& curGrid,
    const mt::MetrologyResults& results
) {
    constexpr int kTargetPts = 1024;
    std::vector<double> sx, sp, sw, sr;

    const auto& ps = results.prof_study;
    if (ps.x_um.size() >= 2 && ps.primary.size() >= 2) {
        const size_t n = (std::min)(ps.x_um.size(), ps.primary.size());
        sx.assign(ps.x_um.begin(), ps.x_um.begin() + static_cast<std::ptrdiff_t>(n));
        sp.assign(ps.primary.begin(), ps.primary.begin() + static_cast<std::ptrdiff_t>(n));
        sw.resize(n, 0.0);
        sr.resize(n, 0.0);
        for (size_t i = 0; i < n; ++i) {
            if (i < ps.waviness.size() && std::isfinite(ps.waviness[i])) sw[i] = ps.waviness[i];
            if (i < ps.roughness.size() && std::isfinite(ps.roughness[i])) {
                sr[i] = ps.roughness[i];
            } else {
                sr[i] = sp[i] - sw[i];
            }
        }
    } else if (!curGrid.empty()) {
        const int nx = (std::max)(1, curGrid.nx);
        const int ny = (std::max)(1, curGrid.ny);
        const int iy = ny / 2;
        const double dx = (std::isfinite(curGrid.dx_um) && curGrid.dx_um > 0.0) ? curGrid.dx_um : 1.0;
        sx.resize(static_cast<size_t>(nx));
        sp.resize(static_cast<size_t>(nx));
        sw.assign(static_cast<size_t>(nx), 0.0);
        sr.resize(static_cast<size_t>(nx));
        for (int ix = 0; ix < nx; ++ix) {
            const size_t gidx = static_cast<size_t>(iy) * static_cast<size_t>(nx) + static_cast<size_t>(ix);
            double zv = (gidx < curGrid.z_um.size() && std::isfinite(curGrid.z_um[gidx])) ? curGrid.z_um[gidx] : 0.0;
            sx[static_cast<size_t>(ix)] = static_cast<double>(ix) * dx;
            sp[static_cast<size_t>(ix)] = zv;
            sr[static_cast<size_t>(ix)] = zv;
        }
        if (nx == 1) {
            sx.push_back(dx);
            sp.push_back(sp[0]);
            sw.push_back(0.0);
            sr.push_back(sr[0]);
        }
    } else {
        sx = {0.0, 1.0};
        sp = {0.0, 0.0};
        sw = {0.0, 0.0};
        sr = {0.0, 0.0};
    }

    const size_t srcN = sx.size();
    const double xStart = std::isfinite(sx.front()) ? sx.front() : 0.0;
    const double xEnd = std::isfinite(sx.back()) ? sx.back() : (xStart + 1.0);
    const bool monotonicAsc = (xEnd > xStart + 1e-12);

    std::wstring out = L"index,X_um,Primary_Z_um,Waviness_W_um,Roughness_R_um\r\n";
    out.reserve(static_cast<size_t>(kTargetPts) * 64 + 128);

    size_t cursor = 0;
    for (int i = 0; i < kTargetPts; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(kTargetPts - 1);
        double xVal = xStart + t * (xEnd - xStart);
        size_t i0 = 0, i1 = 0;
        double frac = 0.0;
        if (monotonicAsc) {
            while (cursor + 2 < srcN && sx[cursor + 1] < xVal) {
                ++cursor;
            }
            i0 = cursor;
            i1 = (std::min)(i0 + 1, srcN - 1);
            const double dxSeg = sx[i1] - sx[i0];
            frac = (dxSeg > 1e-15) ? (std::clamp)((xVal - sx[i0]) / dxSeg, 0.0, 1.0) : 0.0;
        } else {
            const double fpos = t * static_cast<double>(srcN - 1);
            i0 = static_cast<size_t>(std::floor(fpos));
            i1 = (std::min)(i0 + 1, srcN - 1);
            frac = fpos - static_cast<double>(i0);
            xVal = sx[i0] + frac * (sx[i1] - sx[i0]);
        }

        auto lerp_safe = [&](const std::vector<double>& arr) -> double {
            const double v0 = std::isfinite(arr[i0]) ? arr[i0] : 0.0;
            const double v1 = std::isfinite(arr[i1]) ? arr[i1] : v0;
            return v0 + frac * (v1 - v0);
        };

        wchar_t line[160]{};
        std::swprintf(line, 160, L"%d,%.6f,%.6f,%.6f,%.6f\r\n",
                      i, xVal, lerp_safe(sp), lerp_safe(sw), lerp_safe(sr));
        out += line;
    }

    return !m11::detail::to_utf8_and_write_bom(csvPath, out).empty();
}

} // namespace detail

struct DeliveryBundleSummary {
    bool ok = false;
    std::wstring bundle_dir;
    std::wstring pdf_path;          // 01_Full_Report.pdf
    int page_png_count = 0;         // 02_Page_01.png ..
    int frame_png_count = 0;        // 03_Frames\Page01_Frame01_*.png
    std::wstring params_csv_path;   // 04_ISO_Parameters.csv
    std::wstring profile_csv_path;  // 05_Extracted_Profile_XZ.csv (1024 pts)
    std::wstring sur_path;          // 06_Processed_Surface.sur
    std::wstring m11_path;          // 07_Project.m11
    std::string detail;
};

inline DeliveryBundleSummary ExportFullDeliveryBundle(
    const std::wstring& targetParentDir,
    const m11::CanvasViewState& docState,
    const mt::StudiableGrid& baseGrid,
    const mt::StudiableGrid& curGrid,
    const mt::MetrologyResults& results,
    const std::vector<mt::OpRecord>& ops,
    const mt::PipelineConfig& pipeCfg,
    bool tolEnabled,
    int tolParamIdx,
    double tolMin,
    double tolMax,
    const std::vector<mt::CustomUserVar>& userVars,
    const std::wstring& explicitBundleFolderName = L""
) {
    DeliveryBundleSummary sum;
    if (targetParentDir.empty()) {
        sum.detail = "ExportFullDeliveryBundle failed: empty targetParentDir";
        return sum;
    }

    detail::GdiplusSessionGuard gdip;
    if (!gdip.ensure()) {
        sum.detail = "ExportFullDeliveryBundle failed: GDI+ initialization failed";
        return sum;
    }

    std::wstring folderName = explicitBundleFolderName;
    while (!folderName.empty() && (folderName.front() == L'\\' || folderName.front() == L'/')) {
        folderName.erase(folderName.begin());
    }
    while (!folderName.empty() && (folderName.back() == L'\\' || folderName.back() == L'/')) {
        folderName.pop_back();
    }
    if (folderName.empty()) {
        SYSTEMTIME lt{};
        ::GetLocalTime(&lt);
        const std::wstring sampleRaw = !curGrid.name.empty() ? curGrid.name : baseGrid.name;
        const std::wstring sampleClean = detail::sanitize_bundle_token(sampleRaw);
        wchar_t tsBuf[32]{};
        std::swprintf(tsBuf, 32, L"%04u%02u%02u_%02u%02u%02u",
                      lt.wYear, lt.wMonth, lt.wDay, lt.wHour, lt.wMinute, lt.wSecond);
        folderName = L"Report_" + sampleClean + L"_" + tsBuf;
    }

    sum.bundle_dir = detail::join_path_w(targetParentDir, folderName);
    const std::wstring framesDir = detail::join_path_w(sum.bundle_dir, L"03_Frames");
    if (!detail::create_directories_recursive(sum.bundle_dir) ||
        !detail::create_directories_recursive(framesDir)) {
        sum.detail = "ExportFullDeliveryBundle failed: unable to create output directories";
        return sum;
    }

    m11::CanvasViewState bundleState = docState;
    detail::assign_view_tolerance(bundleState, tolEnabled, tolParamIdx, tolMin, tolMax);

    std::vector<std::string> errors;

    // 1. 01_Full_Report.pdf (200 DPI multi-page %PDF-1.4)
    sum.pdf_path = detail::join_path_w(sum.bundle_dir, L"01_Full_Report.pdf");
    std::string pdfDiag;
    if (!ExportDocumentPdf(sum.pdf_path, bundleState, curGrid, results, 200, &pdfDiag)) {
        errors.push_back("01_Full_Report.pdf: " + (pdfDiag.empty() ? "failed" : pdfDiag));
    }

    // 2. 02_Page_XX.png (300 DPI full-page PNGs)
    const int pageCount = (std::max)(1, static_cast<int>(bundleState.pages.size()));
    constexpr double kPageScale300Dpi = 300.0 / 96.0;
    for (int p = 0; p < pageCount; ++p) {
        wchar_t nameBuf[64]{};
        std::swprintf(nameBuf, 64, L"02_Page_%02d.png", p + 1);
        const std::wstring pagePngPath = detail::join_path_w(sum.bundle_dir, nameBuf);
        if (ExportPagePngHighRes(pagePngPath, bundleState, p, curGrid, results, kPageScale300Dpi)) {
            ++sum.page_png_count;
        } else {
            errors.push_back("02_Page_" + std::to_string(p + 1) + ".png failed");
        }
    }

    // 3. 03_Frames\PageXX_FrameYY_kindK.png (clean standalone frame renders)
    m11::CanvasViewState frameCopy = bundleState;
    frameCopy.save_current_page_state();
    const int copyPages = (std::max)(1, static_cast<int>(frameCopy.pages.size()));
    for (int p = 0; p < copyPages; ++p) {
        detail::prepare_clean_export_state(frameCopy, p, 1.0, bundleState.show_dots);

        int frameOrdinal = 0;
        for (size_t fi = 0; fi < frameCopy.frames.size(); ++fi) {
            const auto& fr = frameCopy.frames[fi];
            if (!fr.visible) continue;
            ++frameOrdinal;
            wchar_t fName[96]{};
            std::swprintf(fName, 96, L"Page%02d_Frame%02d_kind%d.png", p + 1, frameOrdinal, fr.kind);
            const std::wstring fPath = detail::join_path_w(framesDir, fName);
            if (detail::export_single_frame_png(fPath, frameCopy, curGrid, results, fr)) {
                ++sum.frame_png_count;
            } else {
                errors.push_back(mt::wide_to_utf8(fName) + " failed");
            }
        }
    }

    // 4. 04_ISO_Parameters.csv (UTF-8 BOM)
    sum.params_csv_path = detail::join_path_w(sum.bundle_dir, L"04_ISO_Parameters.csv");
    if (!detail::write_bundle_params_csv(
            sum.params_csv_path, docState, results, tolEnabled, tolParamIdx, tolMin, tolMax, userVars)) {
        errors.push_back("04_ISO_Parameters.csv failed");
    }

    // 5. 05_Extracted_Profile_XZ.csv (1024 equidistant points, UTF-8 BOM)
    sum.profile_csv_path = detail::join_path_w(sum.bundle_dir, L"05_Extracted_Profile_XZ.csv");
    if (!detail::write_bundle_profile_1024_csv(sum.profile_csv_path, curGrid, results)) {
        errors.push_back("05_Extracted_Profile_XZ.csv failed");
    }

    // 6. 06_Processed_Surface.sur
    sum.sur_path = detail::join_path_w(sum.bundle_dir, L"06_Processed_Surface.sur");
    if (!mt::save_sur_native(sum.sur_path, curGrid)) {
        errors.push_back("06_Processed_Surface.sur failed");
    }

    // 7. 07_Project.m11
    sum.m11_path = detail::join_path_w(sum.bundle_dir, L"07_Project.m11");
    {
        m11::project::PortableProjectData proj;
        proj.base_grid = baseGrid;
        proj.ops = ops;
        proj.user_vars = userVars;
        proj.pipe_cfg = pipeCfg;
        proj.tol_enabled = tolEnabled;
        proj.tol_param_idx = tolParamIdx;
        proj.tol_min = tolMin;
        proj.tol_max = tolMax;
        proj.view_state = docState;
        proj.view_state.save_current_page_state();
        if (!m11::project::SaveProjectM11(sum.m11_path, proj)) {
            errors.push_back("07_Project.m11 failed");
        }
    }

    sum.ok = errors.empty();
    std::ostringstream oss;
    oss << (sum.ok ? "Bundle exported OK" : "Bundle exported with errors")
        << " | pages=" << sum.page_png_count
        << ", frames=" << sum.frame_png_count;
    if (!pdfDiag.empty()) {
        oss << " | " << pdfDiag;
    }
    if (!errors.empty()) {
        oss << " | errors=[";
        for (size_t i = 0; i < errors.size(); ++i) {
            if (i > 0) oss << "; ";
            oss << errors[i];
        }
        oss << "]";
    }
    sum.detail = oss.str();
    return sum;
}

namespace detail {

inline std::string rtf_escape_wide(const std::wstring& text) {
    std::string out;
    out.reserve(text.size() * 2 + 16);
    for (wchar_t ch : text) {
        if (ch == L'\r') continue;
        if (ch == L'\n') {
            out.append("\\par ");
        } else if (ch == L'\t') {
            out.append("\\tab ");
        } else if (ch == L'\\' || ch == L'{' || ch == L'}') {
            out.push_back('\\');
            out.push_back(static_cast<char>(ch));
        } else if (ch >= 0x20 && ch <= 0x7E) {
            out.push_back(static_cast<char>(ch));
        } else {
            const int signedVal = static_cast<int>(static_cast<int16_t>(ch));
            char ubuf[24]{};
            std::snprintf(ubuf, sizeof(ubuf), "\\u%d?", signedVal);
            out.append(ubuf);
        }
    }
    return out;
}

inline void append_hex_wrapped(std::string& dst, const std::vector<uint8_t>& bytes) {
    static constexpr char kHex[] = "0123456789abcdef";
    dst.reserve(dst.size() + bytes.size() * 2 + (bytes.size() / 64) + 16);
    for (size_t i = 0; i < bytes.size(); ++i) {
        const uint8_t b = bytes[i];
        dst.push_back(kHex[(b >> 4) & 0x0F]);
        dst.push_back(kHex[b & 0x0F]);
        if (((i + 1) & 63u) == 0u) {
            dst.push_back('\n');
        }
    }
    if (!bytes.empty() && (bytes.size() & 63u) != 0u) {
        dst.push_back('\n');
    }
}

} // namespace detail

/// Exports a standards-compliant Rich Text Format (.rtf) document with UTF-16 \uN?
/// metrology report metadata, embedded \pict\pngblip page snapshots (for_export=true),
/// and a formatted \trowd ISO parameter table.
inline bool export_document_rtf(
    const std::wstring& outPath,
    const m11::CanvasViewState& docState,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& results,
    const std::vector<mt::OpRecord>& ops = {},
    bool tolEnabled = false,
    int tolParamIdx = -1,
    double tolMin = 0.0,
    double tolMax = 0.0,
    int renderDpi = 150
) {
    if (outPath.empty()) return false;

    detail::GdiplusSessionGuard gdip;
    if (!gdip.ensure()) return false;

    const int safeDpi = (std::clamp)(renderDpi, 72, 300);
    const double scale = static_cast<double>(safeDpi) / 96.0;
    const int pageCount = (std::max)(1, static_cast<int>(docState.pages.size()));

    detail::sync_view_tolerance(docState, tolEnabled, tolParamIdx, tolMin, tolMax);
    const bool isEn = m11::i18n::IsEnglish();
    const bool zInNm = detail::get_view_display_z_in_nm(docState);
    const detail::QcSummary qc = detail::build_qc_summary(
        results, tolEnabled, tolParamIdx, tolMin, tolMax, isEn, zInNm);

    const detail::PaperDimensions firstPd = detail::get_paper_dimensions(
        detail::get_view_paper_size(docState), docState.landscape_a4);
    const int docTwipsW = (std::max)(4000, static_cast<int>(std::lround(firstPd.ptW * 20.0)));
    const int docTwipsH = (std::max)(4000, static_cast<int>(std::lround(firstPd.ptH * 20.0)));
    const int marginTwips = 720;
    const int maxPicTwipsW = (std::max)(3000, docTwipsW - 2 * marginTwips);

    std::string rtf;
    rtf.reserve(256 * 1024);
    rtf.append("{\\rtf1\\ansi\\ansicpg1252\\uc1\\deff0\n");
    rtf.append("{\\fonttbl{\\f0\\fswiss\\fcharset0 Arial;}{\\f1\\fnil\\fcharset134 Microsoft YaHei;}{\\f2\\fmodern\\fcharset0 Consolas;}}\n");
    rtf.append("{\\colortbl;\\red11\\green47\\blue76;\\red24\\green92\\blue116;\\red50\\green62\\blue74;\\red220\\green232\\blue242;\\red22\\green163\\blue74;\\red220\\green38\\blue38;\\red232\\green245\\blue233;\\red255\\green235\\blue238;}\n");
    {
        char pgHdr[160]{};
        std::snprintf(pgHdr, sizeof(pgHdr),
                      "\\paperw%d\\paperh%d%s\\margl%d\\margr%d\\margt%d\\margb%d\n",
                      docTwipsW, docTwipsH, docState.landscape_a4 ? "\\landscape" : "",
                      marginTwips, marginTwips, marginTwips, marginTwips);
        rtf.append(pgHdr);
    }

    // Report Title & Metadata Header (bilingual via m11::i18n::IsEnglish)
    std::wstring titleStr = docState.report_title;
    if (titleStr.empty()) {
        titleStr = isEn ? L"Surface Topography Analysis Report" : L"表面形貌测量分析报告";
    } else if (isEn && titleStr == L"表面形貌测量分析报告") {
        titleStr = L"Surface Topography Analysis Report";
    }
    const std::wstring sampleStr = !grid.name.empty() ? grid.name : std::wstring(L"Surface");
    rtf.append("\\pard\\sa80\\f1\\fs32\\b\\cf1 ");
    rtf.append(detail::rtf_escape_wide(titleStr));
    rtf.append("\\b0\\par\n");

    wchar_t metaBuf[512]{};
    std::swprintf(
        metaBuf, 512,
        isEn ? L"Sample: %ls  |  Grid: %d x %d pts  |  Pitch: %.4f x %.4f µm  |  Lab: %ls  |  Operator: %ls"
             : L"样本: %ls  |  网格: %d x %d 点  |  间距: %.4f x %.4f µm  |  实验室: %ls  |  操作员: %ls",
        sampleStr.c_str(), grid.nx, grid.ny, grid.dx_um, grid.dy_um,
        docState.lab_name.c_str(), docState.operator_name.c_str()
    );
    rtf.append("\\pard\\sa120\\f1\\fs18\\cf3 ");
    rtf.append(detail::rtf_escape_wide(metaBuf));
    rtf.append("\\par\n");

    const std::vector<mt::OpRecord>& opList = !ops.empty() ? ops : docState.applied_ops_snapshot;
    if (!opList.empty()) {
        std::wstring opChain = isEn ? L"Operators: " : L"处理算子: ";
        for (size_t i = 0; i < opList.size(); ++i) {
            if (i > 0) opChain += L" > ";
            if (isEn) {
                opChain += m11::i18n::WorkflowOpEn(opList[i].op_id, opList[i].label);
            } else {
                opChain += opList[i].label.empty() ? mt::utf8_to_wide(opList[i].op_id) : opList[i].label;
            }
        }
        rtf.append("\\pard\\sa120\\f1\\fs18\\cf2 ");
        rtf.append(detail::rtf_escape_wide(opChain));
        rtf.append("\\par\n");
    }

    if (qc.active) {
        rtf.append("\\pard\\sa120\\f1\\fs20\\b");
        rtf.append(qc.pass ? "\\cf5 " : "\\cf6 ");
        rtf.append(detail::rtf_escape_wide(qc.statusWide));
        rtf.append("\\b0\\par\n");
    }

    // Embedded Page PNGs (pure_sheet_export=true, for_export=true)
    for (int p = 0; p < pageCount; ++p) {
        bool isLand = docState.landscape_a4;
        double ptW = 595.28, ptH = 841.89;
        auto bmp = detail::render_page_to_bitmap(docState, p, grid, results, scale, &isLand, &ptW, &ptH);
        if (!bmp) return false;

        std::vector<uint8_t> pngBytes;
        if (!detail::encode_bitmap_to_png(*bmp, pngBytes)) return false;

        const int pxW = static_cast<int>(bmp->GetWidth());
        const int pxH = static_cast<int>(bmp->GetHeight());
        double goalW = ptW * 20.0;
        double goalH = ptH * 20.0;
        if (goalW > static_cast<double>(maxPicTwipsW)) {
            const double ratio = static_cast<double>(maxPicTwipsW) / goalW;
            goalW *= ratio;
            goalH *= ratio;
        }
        const int goalTwipsW = (std::max)(1000, static_cast<int>(std::lround(goalW)));
        const int goalTwipsH = (std::max)(800, static_cast<int>(std::lround(goalH)));

        wchar_t pgCap[64]{};
        std::swprintf(pgCap, 64, isEn ? L"Page %d of %d" : L"第 %d 页 / 共 %d 页", p + 1, pageCount);
        rtf.append("\\pard\\sa40\\f1\\fs18\\b\\cf2 ");
        rtf.append(detail::rtf_escape_wide(pgCap));
        rtf.append("\\b0\\par\n");

        char picHdr[192]{};
        std::snprintf(picHdr, sizeof(picHdr),
                      "\\pard\\qc\\sa140{\\pict\\pngblip\\picw%d\\pich%d\\picwgoal%d\\pichgoal%d\n",
                      pxW, pxH, goalTwipsW, goalTwipsH);
        rtf.append(picHdr);
        detail::append_hex_wrapped(rtf, pngBytes);
        rtf.append("}\\par\n");
    }

    // Formatted \trowd ISO Metrology Parameter Table
    auto rows = detail::build_export_rows_scaled(
        results, tolEnabled, tolParamIdx, tolMin, tolMax, zInNm);
    detail::append_watershed_and_motif_rows(rows, results, zInNm, 4);

    rtf.append("\\pard\\sb120\\sa80\\f1\\fs24\\b\\cf1 ");
    rtf.append(detail::rtf_escape_wide(isEn ? L"ISO Metrology Parameters" : L"ISO 计量参数总表"));
    rtf.append("\\b0\\par\n");

    const int tableMaxW = (std::min)(maxPicTwipsW, 9600);
    const int c1 = tableMaxW * 13 / 100;
    const int c2 = tableMaxW * 45 / 100;
    const int c3 = tableMaxW * 62 / 100;
    const int c4 = tableMaxW * 72 / 100;
    const int c5 = tableMaxW * 88 / 100;
    const int c6 = tableMaxW;

    auto emit_row_def = [&](bool isHeader, int tolState = 0) {
        const int cols[6] = {c1, c2, c3, c4, c5, c6};
        rtf.append("\\trowd\\trgaph60\\trleft0\n");
        for (int ci = 0; ci < 6; ++ci) {
            if (isHeader) {
                rtf.append("\\clcbpat4");
            } else if (tolState > 0) {
                rtf.append("\\clcbpat7");
            } else if (tolState < 0) {
                rtf.append("\\clcbpat8");
            }
            char cbuf[160]{};
            std::snprintf(cbuf, sizeof(cbuf),
                          "\\clbrdrt\\brdrs\\brdrw10\\clbrdrl\\brdrs\\brdrw10"
                          "\\clbrdrb\\brdrs\\brdrw10\\clbrdrr\\brdrs\\brdrw10\\cellx%d",
                          cols[ci]);
            rtf.append(cbuf);
        }
        rtf.push_back('\n');
    };

    emit_row_def(true);
    rtf.append("\\pard\\intbl\\f1\\fs17\\b\\cf1 ");
    rtf.append(detail::rtf_escape_wide(isEn ? L"Symbol" : L"符号")); rtf.append("\\cell ");
    rtf.append(detail::rtf_escape_wide(isEn ? L"Description" : L"参数说明")); rtf.append("\\cell ");
    rtf.append(detail::rtf_escape_wide(isEn ? L"Value" : L"数值")); rtf.append("\\cell ");
    rtf.append(detail::rtf_escape_wide(isEn ? L"Unit" : L"单位")); rtf.append("\\cell ");
    rtf.append(detail::rtf_escape_wide(isEn ? L"Standard" : L"标准")); rtf.append("\\cell ");
    rtf.append(detail::rtf_escape_wide(isEn ? L"Tol" : L"公差")); rtf.append("\\cell\\b0\\row\n");

    for (const auto& r : rows) {
        std::wstring tolStr = L"-";
        if (r.tol_state > 0) {
            tolStr = (isEn ? L"PASS " : L"合格 ") + qc.rangeText;
        } else if (r.tol_state < 0) {
            tolStr = (isEn ? L"FAIL " : L"超差 ") + qc.rangeText;
        }
        const char* tolColor = (r.tol_state > 0) ? "\\cf5" : ((r.tol_state < 0) ? "\\cf6" : "\\cf3");
        std::wstring desc = r.name_zh;
        if (isEn) {
            const wchar_t* enDesc = m11::i18n::ResultsParamNameEn(r.symbol);
            if (enDesc && enDesc[0] != L'\0') desc = enDesc;
        }
        emit_row_def(false, r.tol_state);
        rtf.append("\\pard\\intbl\\f2\\fs16\\b\\cf1 ");
        rtf.append(detail::rtf_escape_wide(r.symbol)); rtf.append("\\b0\\cell\\f1\\cf3 ");
        rtf.append(detail::rtf_escape_wide(desc)); rtf.append("\\cell\\qr\\f2 ");
        rtf.append(detail::rtf_escape_wide(r.val_str)); rtf.append("\\cell\\ql\\f1 ");
        rtf.append(detail::rtf_escape_wide(r.unit)); rtf.append("\\cell ");
        rtf.append(detail::rtf_escape_wide(r.std_tag)); rtf.append("\\cell\\qc");
        rtf.append(tolColor); rtf.push_back(' ');
        rtf.append(detail::rtf_escape_wide(tolStr)); rtf.append("\\cell\\row\n");
    }

    rtf.append("\\pard\\par}\n");

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, outPath.c_str(), L"wb") != 0 || !fp) {
        return false;
    }
    const size_t nw = std::fwrite(rtf.data(), 1, rtf.size(), fp);
    const int closed = std::fclose(fp);
    return nw == rtf.size() && closed == 0 &&
           ::GetFileAttributesW(outPath.c_str()) != INVALID_FILE_ATTRIBUTES;
}

/// Renders all pages of docState to a Win32 printer HDC via StartDocW / StartPage / StretchDIBits
/// using pure_sheet_export=true and for_export=true.
inline bool print_document_to_hdc(
    HDC hPrnDC,
    const m11::CanvasViewState& st,
    const mt::StudiableGrid& grid,
    const mt::MetrologyResults& res
) {
    if (!hPrnDC) return false;

    detail::GdiplusSessionGuard gdip;
    if (!gdip.ensure()) return false;

    const int physW = ::GetDeviceCaps(hPrnDC, HORZRES);
    const int physH = ::GetDeviceCaps(hPrnDC, VERTRES);
    if (physW <= 0 || physH <= 0) return false;

    const int dpiX = ::GetDeviceCaps(hPrnDC, LOGPIXELSX);
    const int dpiY = ::GetDeviceCaps(hPrnDC, LOGPIXELSY);
    const int targetDpi = (std::clamp)((std::max)(dpiX, dpiY), 150, 300);
    const double scale = static_cast<double>(targetDpi) / 96.0;

    DOCINFOW di{};
    di.cbSize = sizeof(di);
    di.lpszDocName = st.report_title.empty() ? L"MountainsLab Premium 11 Report" : st.report_title.c_str();
    if (::StartDocW(hPrnDC, &di) <= 0) {
        return false;
    }

    const int pageCount = (std::max)(1, static_cast<int>(st.pages.size()));
    for (int p = 0; p < pageCount; ++p) {
        if (::StartPage(hPrnDC) <= 0) {
            ::AbortDoc(hPrnDC);
            return false;
        }

        auto bmp = detail::render_page_to_bitmap(st, p, grid, res, scale, nullptr, nullptr, nullptr);
        if (!bmp) {
            ::AbortDoc(hPrnDC);
            return false;
        }

        const int bmpW = static_cast<int>(bmp->GetWidth());
        const int bmpH = static_cast<int>(bmp->GetHeight());
        Gdiplus::BitmapData bd{};
        Gdiplus::Rect lockRc(0, 0, bmpW, bmpH);
        if (bmp->LockBits(&lockRc, Gdiplus::ImageLockModeRead, PixelFormat24bppRGB, &bd) != Gdiplus::Ok) {
            ::AbortDoc(hPrnDC);
            return false;
        }

        const uint32_t dstStride = ((static_cast<uint32_t>(bmpW) * 3u + 3u) & ~3u);
        std::vector<uint8_t> dibPixels(static_cast<size_t>(dstStride) * static_cast<size_t>(bmpH), 0);
        const uint8_t* srcBase = static_cast<const uint8_t*>(bd.Scan0);
        for (int y = 0; y < bmpH; ++y) {
            const uint8_t* srcRow = srcBase + static_cast<ptrdiff_t>(bmpH - 1 - y) * bd.Stride;
            uint8_t* dstRow = dibPixels.data() + static_cast<size_t>(y) * dstStride;
            std::memcpy(dstRow, srcRow, static_cast<size_t>(bmpW) * 3u);
        }
        bmp->UnlockBits(&bd);

        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = bmpW;
        bmi.bmiHeader.biHeight = bmpH; // positive: bottom-up DIB for maximum printer driver compatibility
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 24;
        bmi.bmiHeader.biCompression = BI_RGB;
        bmi.bmiHeader.biSizeImage = dstStride * static_cast<uint32_t>(bmpH);

        const double srcAspect = static_cast<double>(bmpW) / static_cast<double>((std::max)(1, bmpH));
        const double dstAspect = static_cast<double>(physW) / static_cast<double>((std::max)(1, physH));
        int dstW = physW;
        int dstH = physH;
        if (srcAspect > dstAspect) {
            dstH = (std::max)(1, static_cast<int>(std::lround(static_cast<double>(physW) / srcAspect)));
        } else {
            dstW = (std::max)(1, static_cast<int>(std::lround(static_cast<double>(physH) * srcAspect)));
        }
        const int dstX = (physW - dstW) / 2;
        const int dstY = (physH - dstH) / 2;

        ::SetStretchBltMode(hPrnDC, HALFTONE);
        ::SetBrushOrgEx(hPrnDC, 0, 0, nullptr);
        ::StretchDIBits(
            hPrnDC,
            dstX, dstY, dstW, dstH,
            0, 0, bmpW, bmpH,
            dibPixels.data(), &bmi, DIB_RGB_COLORS, SRCCOPY
        );

        if (::EndPage(hPrnDC) <= 0) {
            ::AbortDoc(hPrnDC);
            return false;
        }
    }

    return ::EndDoc(hPrnDC) > 0;
}

namespace detail {

inline std::string base64_encode(const std::vector<uint8_t>& bytes) {
    static constexpr char kTbl[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((bytes.size() + 2u) / 3u) * 4u);
    const size_t n = bytes.size();
    for (size_t i = 0; i < n; i += 3u) {
        const uint32_t b0 = bytes[i];
        const uint32_t b1 = (i + 1u < n) ? bytes[i + 1u] : 0u;
        const uint32_t b2 = (i + 2u < n) ? bytes[i + 2u] : 0u;
        const uint32_t triple = (b0 << 16) | (b1 << 8) | b2;
        out.push_back(kTbl[(triple >> 18) & 0x3Fu]);
        out.push_back(kTbl[(triple >> 12) & 0x3Fu]);
        out.push_back((i + 1u < n) ? kTbl[(triple >> 6) & 0x3Fu] : '=');
        out.push_back((i + 2u < n) ? kTbl[triple & 0x3Fu] : '=');
    }
    return out;
}

inline std::string html_escape_utf8(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16u);
    for (char c : s) {
        switch (c) {
        case '&':  out.append("&amp;"); break;
        case '<':  out.append("&lt;"); break;
        case '>':  out.append("&gt;"); break;
        case '"':  out.append("&quot;"); break;
        case '\'': out.append("&#39;"); break;
        default:   out.push_back(c); break;
        }
    }
    return out;
}

inline std::string json_escape_utf8(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16u);
    for (unsigned char uc : s) {
        switch (uc) {
        case '\\': out.append("\\\\"); break;
        case '"':  out.append("\\\""); break;
        case '\n': out.append("\\n"); break;
        case '\r': out.append("\\r"); break;
        case '\t': out.append("\\t"); break;
        case '<':  out.append("\\u003c"); break;
        case '>':  out.append("\\u003e"); break;
        case '&':  out.append("\\u0026"); break;
        default:
            if (uc < 0x20u) {
                char buf[8]{};
                std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned>(uc));
                out.append(buf);
            } else {
                out.push_back(static_cast<char>(uc));
            }
            break;
        }
    }
    return out;
}

inline std::string format_pipeline_summary_utf8(
    const std::vector<mt::OpRecord>& ops,
    bool isEn
) {
    if (ops.empty()) {
        return isEn ? "Raw Surface (No Operators)" : mt::wide_to_utf8(L"原始表面 (无算子)");
    }
    std::string out;
    for (size_t i = 0; i < ops.size(); ++i) {
        if (i > 0) out.append(" -> ");
        if (!ops[i].enabled) {
            out.append(isEn ? "[Bypass] " : mt::wide_to_utf8(L"[旁路] "));
        }
        std::string lbl = mt::wide_to_utf8(ops[i].label);
        if (lbl.empty()) lbl = ops[i].op_id;
        out.append(lbl);
    }
    return out;
}

} // namespace detail

/// Exports N clean A4 4-view + QC sample pages plus an (N+1)-th Batch SPC Summary Certificate page
/// (using m11::batch::RunBatchSpcEvaluation and kind==17) into a single (N+1)-page %PDF-1.4 book.
inline bool ExportBatchPdfBook(
    const std::wstring& pdfPath,
    const std::vector<std::wstring>& samplePaths,
    const std::vector<mt::OpRecord>& ops,
    const mt::PipelineConfig& pipeCfg,
    const m11::CanvasViewState& baseViewState,
    mt::CppRefDll& cppDll,
    std::wstring* outStatus = nullptr,
    int* outPageCount = nullptr
) {
    if (outPageCount) *outPageCount = 0;
    const bool isEn = m11::i18n::IsEnglish();
    if (pdfPath.empty() || samplePaths.empty()) {
        if (outStatus) {
            *outStatus = isEn
                ? L"Batch PDF export failed: empty destination path or sample list."
                : L"\x6279\x5904\x7406 PDF \x5BFC\x51FA\x5931\x8D25\xFF1A\x76EE\x6807\x8DEF\x5F84\x6216\x6837\x672C\x5217\x8868\x4E3A\x7A7A\x3002";
        }
        return false;
    }

    detail::GdiplusSessionGuard gdip;
    if (!gdip.ensure()) {
        if (outStatus) {
            *outStatus = isEn
                ? L"Batch PDF export failed: GDI+ initialization failed."
                : L"\x6279\x5904\x7406 PDF \x5BFC\x51FA\x5931\x8D25\xFF1A" L"GDI+ \x521D\x59CB\x5316\x5931\x8D25\x3002";
        }
        return false;
    }

    bool tolEnabled = false;
    int tolParamIdx = 0;
    double tolMin = 0.0, tolMax = 0.0;
    detail::sync_view_tolerance(baseViewState, tolEnabled, tolParamIdx, tolMin, tolMax);
    const int spcParamIdx = tolEnabled ? (std::clamp)(tolParamIdx, 0, mt::kParamCount - 1) : 0;
    const bool useCustomTol = tolEnabled && std::isfinite(tolMin) && std::isfinite(tolMax) && (tolMax > tolMin);

    const m11::batch::BatchSpcSummary spc = m11::batch::RunBatchSpcEvaluation(
        samplePaths, cppDll, ops, pipeCfg, spcParamIdx, useCustomTol, tolMin, tolMax);

    constexpr double kBatchPdfScale = 150.0 / 96.0;
    std::vector<detail::PdfRenderedPage> rendered;
    rendered.reserve(samplePaths.size() + 1u);

    mt::StudiableGrid lastValidGrid;
    mt::MetrologyResults lastValidRes;
    bool hasValidSample = false;

    for (size_t i = 0; i < samplePaths.size(); ++i) {
        const std::wstring& sPath = samplePaths[i];
        mt::StudiableGrid rawGrid;
        if (sPath.empty() || !mt::load_file_native(sPath, cppDll, rawGrid) || rawGrid.empty()) {
            continue;
        }

        mt::PipelineConfig cfg = pipeCfg;
        if (!std::isfinite(cfg.iso_cutoff_um) || cfg.iso_cutoff_um <= 0.0) {
            const double spanX = (std::max)(static_cast<double>(rawGrid.nx) * (std::max)(rawGrid.dx_um, 1e-6), 1.0);
            cfg.iso_cutoff_um = (std::max)(rawGrid.dx_um * 16.0, spanX / 5.0);
        }

        std::vector<mt::OpRecord> opsCopy = ops;
        mt::StudiableGrid curGrid;
        mt::MetrologyResults res;
        mt::execute_pipeline(rawGrid, opsCopy, cppDll, cfg, curGrid, res);
        if (curGrid.empty()) continue;

        m11::CanvasViewState pageState = baseViewState;
        pageState.pages.clear();
        pageState.current_page = 0;
        pageState.layout_mode = 2;
        pageState.bg_mode = 0;
        pageState.page_bg_color = RGB(255, 255, 255);
        pageState.show_filepath_banner = true;
        pageState.applied_ops_snapshot = ops;
        pageState.frames = m11::detail::make_layout_frames(2, pageState.landscape_a4, pageState.study_mode, 0);
        if (pageState.frames.size() >= 4u) {
            pageState.frames[3].kind = 10; // ISO parameters & QC PASS/FAIL table
            pageState.frames[3].custom_title = m11::i18n::Tr(
                L"\x8D28\x68C0\x4E0E ISO \x53C2\x6570\x8868", L"QC & ISO Parameters");
        }
        std::wstring sName = curGrid.name.empty() ? mt::filename_of(sPath) : curGrid.name;
        if (sName.empty()) sName = sPath;
        wchar_t titleBuf[256]{};
        std::swprintf(titleBuf, 256, L"[%zu/%zu] %ls", i + 1u, samplePaths.size(), sName.c_str());
        pageState.report_title = titleBuf;

        detail::PdfRenderedPage rp;
        auto bmp = detail::render_page_to_bitmap(
            pageState, 0, curGrid, res, kBatchPdfScale, &rp.landscape, &rp.ptW, &rp.ptH);
        if (!bmp) continue;
        rp.widthPx = static_cast<int>(bmp->GetWidth());
        rp.heightPx = static_cast<int>(bmp->GetHeight());
        if (!detail::encode_bitmap_to_jpeg(*bmp, 92, rp.jpeg)) continue;

        rendered.push_back(std::move(rp));
        lastValidGrid = std::move(curGrid);
        lastValidRes = std::move(res);
        hasValidSample = true;
    }

    if (!hasValidSample || rendered.empty()) {
        if (outStatus) {
            *outStatus = isEn
                ? L"Batch PDF export failed: no valid sample could be loaded or rendered."
                : L"\x6279\x5904\x7406 PDF \x5BFC\x51FA\x5931\x8D25\xFF1A\x65E0\x6CD5\x52A0\x8F7D\x6216\x6E32\x67D3\x4EFB\x4F55\x6709\x6548\x6837\x672C\x3002";
        }
        return false;
    }

    // Append (N+1)-th Page: Batch SPC Summary Certificate (kind == 17)
    {
        m11::CanvasViewState spcState = baseViewState;
        spcState.pages.clear();
        spcState.current_page = 0;
        spcState.layout_mode = 0;
        spcState.bg_mode = 0;
        spcState.page_bg_color = RGB(255, 255, 255);
        spcState.show_filepath_banner = true;
        spcState.batch_spc = spc;
        spcState.applied_ops_snapshot = ops;
        spcState.report_title = m11::i18n::Tr(
            L"\x6279\x5904\x7406 SPC \x7EDF\x8BA1\x6C47\x603B\x8BC1\x4E66",
            L"Batch SPC Summary Certificate");
        spcState.frames = m11::detail::make_layout_frames(0, spcState.landscape_a4, 0, 0);
        if (!spcState.frames.empty()) {
            spcState.frames[0].kind = 17;
            spcState.frames[0].visible = true;
            spcState.frames[0].custom_title = spcState.report_title;
        }

        detail::PdfRenderedPage spcPage;
        auto spcBmp = detail::render_page_to_bitmap(
            spcState, 0, lastValidGrid, lastValidRes, kBatchPdfScale,
            &spcPage.landscape, &spcPage.ptW, &spcPage.ptH);
        if (!spcBmp) {
            if (outStatus) {
                *outStatus = isEn
                    ? L"Batch PDF export failed: unable to render Batch SPC summary certificate page."
                    : L"\x6279\x5904\x7406 PDF \x5BFC\x51FA\x5931\x8D25\xFF1A\x65E0\x6CD5\x6E32\x67D3\x6279\x5904\x7406 SPC \x6C47\x603B\x8BC1\x4E66\x9875\x3002";
            }
            return false;
        }
        spcPage.widthPx = static_cast<int>(spcBmp->GetWidth());
        spcPage.heightPx = static_cast<int>(spcBmp->GetHeight());
        if (!detail::encode_bitmap_to_jpeg(*spcBmp, 92, spcPage.jpeg)) {
            if (outStatus) {
                *outStatus = isEn
                    ? L"Batch PDF export failed: JPEG encoding failed on SPC certificate page."
                    : L"\x6279\x5904\x7406 PDF \x5BFC\x51FA\x5931\x8D25\xFF1A" L"SPC \x6C47\x603B\x9875 JPEG \x7F16\x7801\x5931\x8D25\x3002";
            }
            return false;
        }
        rendered.push_back(std::move(spcPage));
    }

    wchar_t subjBuf[192]{};
    const int sampleRendered = static_cast<int>(rendered.size()) - 1;
    std::swprintf(
        subjBuf, 192,
        isEn ? L"Batch SPC Book (%d samples + 1 certificate) | Pass=%.1f%% | Cpk=%.3f"
             : L"\x6279\x5904\x7406 SPC \x62A5\x544A\x518C (%d \x6837\x672C + 1 \x6C47\x603B\x8BC1\x4E66) | \x5408\x683C\x7387=%.1f%% | Cpk=%.3f",
        sampleRendered, spc.pass_rate_pct, spc.cpk);

    size_t totalBytes = 0;
    if (!detail::write_pdf14_binary(pdfPath, rendered, totalBytes, subjBuf) ||
        ::GetFileAttributesW(pdfPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        if (outStatus) {
            *outStatus = isEn
                ? L"Batch PDF export failed: unable to write PDF file."
                : L"\x6279\x5904\x7406 PDF \x5BFC\x51FA\x5931\x8D25\xFF1A\x65E0\x6CD5\x5199\x5165 PDF \x6587\x4EF6\x3002";
        }
        return false;
    }

    const int totalPages = static_cast<int>(rendered.size());
    if (outPageCount) *outPageCount = totalPages;
    if (outStatus) {
        wchar_t stBuf[320]{};
        std::swprintf(
            stBuf, 320,
            isEn ? L"Exported batch multi-page PDF book (%d pages: %d samples + 1 SPC certificate, Pass=%.1f%%, %.1f KB)"
                 : L"\x5DF2\x5BFC\x51FA\x6279\x5904\x7406\x591A\x9875 PDF \x62A5\x544A\x518C (%d \x9875: %d \x6837\x672C + 1 SPC \x6C47\x603B\x8BC1\x4E66, \x5408\x683C\x7387=%.1f%%, %.1f KB)",
            totalPages, sampleRendered, spc.pass_rate_pct, static_cast<double>(totalBytes) / 1024.0);
        *outStatus = stBuf;
    }
    return true;
}

/// Exports a single 100% offline self-contained UTF-8 HTML5 interactive metrology report:
/// - Zero external links (no http:// or https://)
/// - Bilingual UI synchronized with m11::i18n::IsEnglish()
/// - Lab header card + QC badge + embedded Base64 A4 PNG (for_export=true)
/// - Interactive HTML5 <canvas> 3D surface viewer (<=96x96 zero-based height + 256x3 LUT)
/// - Searchable / category-filterable ISO parameters table + one-click Blob CSV download
inline bool ExportInteractiveHtmlReport(
    const std::wstring& htmlPath,
    const m11::CanvasViewState& vs,
    const mt::StudiableGrid& curGrid,
    const mt::MetrologyResults& res,
    std::wstring* outDiag = nullptr
) {
    const bool isEn = m11::i18n::IsEnglish();
    if (htmlPath.empty() || curGrid.empty()) {
        if (outDiag) {
            *outDiag = isEn
                ? L"HTML report export failed: empty path or surface grid."
                : L"HTML \x62A5\x544A\x5BFC\x51FA\x5931\x8D25\xFF1A\x8DEF\x5F84\x6216\x8868\x9762\x6570\x636E\x4E3A\x7A7A\x3002";
        }
        return false;
    }

    detail::GdiplusSessionGuard gdip;
    if (!gdip.ensure()) {
        if (outDiag) {
            *outDiag = isEn
                ? L"HTML report export failed: GDI+ initialization failed."
                : L"HTML \x62A5\x544A\x5BFC\x51FA\x5931\x8D25\xFF1A" L"GDI+ \x521D\x59CB\x5316\x5931\x8D25\x3002";
        }
        return false;
    }

    // 1. Render active report page as high-res clean PNG (for_export=true) -> Base64
    const int pageCount = (std::max)(1, static_cast<int>(vs.pages.size()));
    const int activePage = (std::clamp)(vs.current_page, 0, pageCount - 1);
    auto bmp = detail::render_page_to_bitmap(vs, activePage, curGrid, res, 150.0 / 96.0, nullptr, nullptr, nullptr);
    std::vector<uint8_t> pngBytes;
    if (!bmp || !detail::encode_bitmap_to_png(*bmp, pngBytes) || pngBytes.empty()) {
        if (outDiag) {
            *outDiag = isEn
                ? L"HTML report export failed: unable to encode report sheet PNG."
                : L"HTML \x62A5\x544A\x5BFC\x51FA\x5931\x8D25\xFF1A\x65E0\x6CD5\x7F16\x7801 A4 \x62A5\x544A\x56FE\x50CF\x3002";
        }
        return false;
    }
    const std::string pngBase64 = detail::base64_encode(pngBytes);

    // 2. Tolerance / QC summary + ISO parameter rows
    bool tolEnabled = false;
    int tolParamIdx = -1;
    double tolMin = 0.0, tolMax = 0.0;
    detail::sync_view_tolerance(vs, tolEnabled, tolParamIdx, tolMin, tolMax);
    const bool zInNm = detail::get_view_display_z_in_nm(vs);
    const detail::QcSummary qc = detail::build_qc_summary(
        res, tolEnabled, tolParamIdx, tolMin, tolMax, isEn, zInNm);

    std::vector<m11::ExportParamRow> rows = detail::build_export_rows_scaled(
        res, tolEnabled, tolParamIdx, tolMin, tolMax, zInNm);
    detail::append_watershed_and_motif_rows(rows, res, zInNm, 2);

    auto tr8 = [&](const wchar_t* zh, const char* en) -> std::string {
        return isEn ? std::string(en) : mt::wide_to_utf8(zh);
    };

    // 3. Downsample grid <= 96x96 with relative zero-based heights + active 256x3 LUT JSON
    const int gw = (std::clamp)(curGrid.nx, 2, 96);
    const int gh = (std::clamp)(curGrid.ny, 2, 96);
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double zv : curGrid.z_um) {
        if (std::isfinite(zv)) {
            if (zv < zmin) zmin = zv;
            if (zv > zmax) zmax = zv;
        }
    }
    if (!std::isfinite(zmin) || !std::isfinite(zmax)) {
        zmin = 0.0;
        zmax = 1.0;
    }
    const double zspan = (std::max)(zmax - zmin, 1e-9);
    const double physW = static_cast<double>(curGrid.nx) * (std::max)(curGrid.dx_um, 1e-6);
    const double physH = static_cast<double>(curGrid.ny) * (std::max)(curGrid.dy_um, 1e-6);

    const double dispZMin = (std::abs(zmin) > 100.0 * zspan) ? 0.0 : zmin;
    std::ostringstream jsonSurf;
    jsonSurf << "{\"gw\":" << gw << ",\"gh\":" << gh
             << ",\"pw\":" << physW << ",\"ph\":" << physH
             << ",\"zmin\":" << dispZMin << ",\"zspan\":" << zspan
             << ",\"nm\":" << (zInNm ? 1 : 0) << ",\"z\":[";
    for (int gy = 0; gy < gh; ++gy) {
        const int sy = (gh > 1 && curGrid.ny > 1)
            ? static_cast<int>(std::llround(static_cast<double>(gy) * (curGrid.ny - 1) / static_cast<double>(gh - 1)))
            : 0;
        for (int gx = 0; gx < gw; ++gx) {
            if (gy > 0 || gx > 0) jsonSurf << ',';
            const int sx = (gw > 1 && curGrid.nx > 1)
                ? static_cast<int>(std::llround(static_cast<double>(gx) * (curGrid.nx - 1) / static_cast<double>(gw - 1)))
                : 0;
            const double v = curGrid.z_um[static_cast<size_t>(sy) * static_cast<size_t>(curGrid.nx) + static_cast<size_t>(sx)];
            if (std::isfinite(v)) {
                char numBuf[32]{};
                std::snprintf(numBuf, sizeof(numBuf), "%.5g", v - zmin);
                jsonSurf << numBuf;
            } else {
                jsonSurf << "null";
            }
        }
    }
    jsonSurf << "],\"lut\":[";
    for (int i = 0; i < 256; ++i) {
        if (i > 0) jsonSurf << ',';
        double u = static_cast<double>(i) / 255.0;
        if (vs.pal_invert) u = 1.0 - u;
        uint8_t r = 0, g = 0, b = 0;
        m11::lut::eval_palette_lut_01(vs.palette_idx, u, r, g, b);
        jsonSurf << '[' << static_cast<int>(r) << ',' << static_cast<int>(g) << ',' << static_cast<int>(b) << ']';
    }
    jsonSurf << "]}";

    std::ostringstream jsonParams;
    jsonParams << '[';
    for (size_t i = 0; i < rows.size(); ++i) {
        if (i > 0) jsonParams << ',';
        const auto& r = rows[i];
        std::wstring desc = r.name_zh;
        if (isEn) {
            const wchar_t* enDesc = m11::i18n::ResultsParamNameEn(r.symbol);
            if (enDesc && enDesc[0] != L'\0') desc = enDesc;
        }
        std::string qcTxt = "-";
        if (r.tol_state > 0) qcTxt = tr8(L"合格 ", "PASS ") + mt::wide_to_utf8(qc.rangeText);
        else if (r.tol_state < 0) qcTxt = tr8(L"超差 ", "FAIL ") + mt::wide_to_utf8(qc.rangeText);
        jsonParams << "{\"sym\":\"" << detail::json_escape_utf8(mt::wide_to_utf8(r.symbol))
                   << "\",\"desc\":\"" << detail::json_escape_utf8(mt::wide_to_utf8(desc))
                   << "\",\"val\":\"" << detail::json_escape_utf8(mt::wide_to_utf8(r.val_str))
                   << "\",\"unit\":\"" << detail::json_escape_utf8(mt::wide_to_utf8(r.unit))
                   << "\",\"std\":\"" << detail::json_escape_utf8(mt::wide_to_utf8(r.std_tag))
                   << "\",\"cat\":" << r.category
                   << ",\"tol\":" << r.tol_state
                   << ",\"qc\":\"" << detail::json_escape_utf8(qcTxt) << "\"}";
    }
    jsonParams << ']';

    // 4. Header metadata strings
    SYSTEMTIME lt{};
    ::GetLocalTime(&lt);
    char dateStr[32]{};
    std::snprintf(dateStr, sizeof(dateStr), "%04u-%02u-%02u %02u:%02u:%02u",
                  lt.wYear, lt.wMonth, lt.wDay, lt.wHour, lt.wMinute, lt.wSecond);

    const std::string titleUtf8 = mt::wide_to_utf8(
        vs.report_title.empty()
            ? (isEn ? L"Surface Topography Interactive Report" : L"表面形貌测量交互式报告")
            : vs.report_title);
    const std::string sampleUtf8 = mt::wide_to_utf8(curGrid.name.empty() ? L"Surface" : curGrid.name);
    const std::string opUtf8 = mt::wide_to_utf8(vs.operator_name.empty() ? L"-" : vs.operator_name);
    const std::string labUtf8 = mt::wide_to_utf8(vs.lab_name.empty() ? L"-" : vs.lab_name);
    const std::string instUtf8 = mt::wide_to_utf8(vs.instrument_model.empty() ? L"-" : vs.instrument_model);
    const std::string pipeUtf8 = detail::format_pipeline_summary_utf8(vs.applied_ops_snapshot, isEn);

    char dimBuf[128]{};
    std::snprintf(dimBuf, sizeof(dimBuf), "%d x %d px (%.2f x %.2f \xC2\xB5m)", curGrid.nx, curGrid.ny, physW, physH);
    const std::string zRangeUtf8 = mt::wide_to_utf8(
        m11::fmt_num(zspan * (zInNm ? 1000.0 : 1.0)) + (zInNm ? L" nm" : L" \u00B5m"));

    // 5. Assemble single offline UTF-8 HTML document (ZERO external links!)
    std::ostringstream html;
    html << "<!DOCTYPE html>\n<html lang=\"" << (isEn ? "en" : "zh-CN") << "\">\n<head>\n"
         << "<meta charset=\"utf-8\">\n"
         << "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n"
         << "<title>" << detail::html_escape_utf8(titleUtf8) << " - " << detail::html_escape_utf8(sampleUtf8) << "</title>\n"
         << "<style>\n"
         << ":root{--pb:#0b335c;--pb2:#0e6377;--bg:#f1f5f9;--card:#ffffff;--ink:#1e293b;--muted:#64748b;--bd:#cbd5e1;--ok:#16a34a;--fail:#dc2626;}\n"
         << "*{box-sizing:border-box;}body{margin:0;background:var(--bg);color:var(--ink);font:14px/1.5 system-ui,-apple-system,'Segoe UI','Microsoft YaHei UI',sans-serif;}\n"
         << ".wrap{max-width:1280px;margin:0 auto;padding:20px;}\n"
         << ".hdr{background:linear-gradient(135deg,var(--pb),var(--pb2));color:#fff;border-radius:12px;padding:20px 24px;box-shadow:0 6px 20px rgba(11,51,92,.18);margin-bottom:18px;}\n"
         << ".hdr-top{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:12px;border-bottom:1px solid rgba(255,255,255,.2);padding-bottom:12px;margin-bottom:12px;}\n"
         << ".hdr h1{margin:0;font-size:20px;font-weight:700;letter-spacing:.2px;}.sub{opacity:.86;font-size:12px;margin-top:2px;}\n"
         << ".qc{display:inline-flex;align-items:center;gap:6px;padding:5px 12px;border-radius:999px;font-weight:700;font-size:12px;background:#fff;color:var(--pb);}\n"
         << ".qc.pass{background:#dcfce7;color:#14532d;border:1px solid #86efac;}.qc.fail{background:#fee2e2;color:#7f1d1d;border:1px solid #fca5a5;}\n"
         << ".meta{display:grid;grid-template-columns:repeat(auto-fit,minmax(210px,1fr));gap:10px;font-size:12.5px;}\n"
         << ".meta-item{background:rgba(255,255,255,.1);border-radius:8px;padding:8px 10px;}.meta-k{opacity:.76;font-size:11px;display:block;}\n"
         << ".grid2{display:grid;grid-template-columns:1.15fr 1fr;gap:18px;margin-bottom:18px;}\n"
         << "@media(max-width:980px){.grid2{grid-template-columns:1fr;}}\n"
         << ".card{background:var(--card);border:1px solid var(--bd);border-radius:12px;padding:16px;box-shadow:0 2px 8px rgba(15,23,42,.05);}\n"
         << ".card h2{margin:0 0 12px;font-size:15px;color:var(--pb);display:flex;align-items:center;justify-content:space-between;gap:8px;}\n"
         << ".sheet{width:100%;height:auto;border:1px solid var(--bd);border-radius:8px;background:#fff;display:block;}\n"
         << "#cv3d{width:100%;height:430px;display:block;border-radius:8px;background:radial-gradient(circle at 30% 20%,#1e3a5f,#0b1726);cursor:grab;touch-action:none;}\n"
         << "#cv3d:active{cursor:grabbing;}\n"
         << ".ctrl{display:flex;flex-wrap:wrap;align-items:center;gap:10px;margin-top:10px;font-size:12px;color:var(--muted);}\n"
         << ".btn{border:1px solid var(--bd);background:#fff;color:var(--ink);border-radius:7px;padding:5px 11px;font-size:12px;cursor:pointer;font-weight:600;}\n"
         << ".btn:hover{background:#f8fafc;border-color:#94a3b8;}.btn.pri{background:var(--pb2);color:#fff;border-color:var(--pb2);}.btn.pri:hover{background:var(--pb);}\n"
         << ".btn.act{background:var(--pb);color:#fff;border-color:var(--pb);}\n"
         << ".toolbar{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:10px;margin-bottom:10px;}\n"
         << ".tabs{display:flex;flex-wrap:wrap;gap:6px;}.search{padding:6px 10px;border:1px solid var(--bd);border-radius:7px;min-width:220px;font-size:13px;}\n"
         << "table{width:100%;border-collapse:collapse;font-size:12.5px;}th,td{padding:7px 9px;border-bottom:1px solid #e2e8f0;text-align:left;}\n"
         << "th{background:#f8fafc;color:var(--pb);font-weight:700;position:sticky;top:0;}tr.pass{background:#f0fdf4;}tr.fail{background:#fef2f2;}\n"
         << ".num{text-align:right;font-family:Consolas,monospace;}.badge{display:inline-block;padding:2px 7px;border-radius:999px;font-size:11px;font-weight:700;}\n"
         << ".b-ok{background:#16a34a;color:#fff;}.b-fail{background:#dc2626;color:#fff;}.tbl-wrap{max-height:460px;overflow:auto;border:1px solid var(--bd);border-radius:8px;}\n"
         << "</style>\n</head>\n<body>\n<div class=\"wrap\">\n";

    // Header Card
    html << "<div class=\"hdr\"><div class=\"hdr-top\"><div><h1>" << detail::html_escape_utf8(titleUtf8)
         << "</h1><div class=\"sub\">MountainsLab Premium 11 &middot; " << dateStr << "</div></div>";
    if (qc.active) {
        html << "<div class=\"qc " << (qc.pass ? "pass" : "fail") << "\">"
             << detail::html_escape_utf8(mt::wide_to_utf8(qc.statusWide)) << "</div>";
    } else {
        html << "<div class=\"qc\">" << tr8(L"ISO 25178 / 4287 计量报告", "ISO 25178 / 4287 Metrology") << "</div>";
    }
    html << "</div><div class=\"meta\">"
         << "<div class=\"meta-item\"><span class=\"meta-k\">" << tr8(L"样本名称", "Sample") << "</span>" << detail::html_escape_utf8(sampleUtf8) << "</div>"
         << "<div class=\"meta-item\"><span class=\"meta-k\">" << tr8(L"横向网格与视场", "Lateral Grid & Area") << "</span>" << detail::html_escape_utf8(dimBuf) << "</div>"
         << "<div class=\"meta-item\"><span class=\"meta-k\">" << tr8(L"高度极差 (Z 单位)", "Height Span (Z Unit)") << "</span>" << detail::html_escape_utf8(zRangeUtf8) << "</div>"
         << "<div class=\"meta-item\"><span class=\"meta-k\">" << tr8(L"操作员 / 实验室", "Operator / Lab") << "</span>" << detail::html_escape_utf8(opUtf8) << " / " << detail::html_escape_utf8(labUtf8) << "</div>"
         << "<div class=\"meta-item\"><span class=\"meta-k\">" << tr8(L"仪器型号", "Instrument") << "</span>" << detail::html_escape_utf8(instUtf8) << "</div>"
         << "<div class=\"meta-item\" style=\"grid-column:1/-1\"><span class=\"meta-k\">" << tr8(L"算子流水线", "Processing Pipeline") << "</span>" << detail::html_escape_utf8(pipeUtf8) << "</div>"
         << "</div></div>\n";

    // Two-column Visuals: Base64 A4 Report PNG + Interactive 3D Canvas
    html << "<div class=\"grid2\">\n"
         << "<div class=\"card\"><h2><span>" << tr8(L"A4 报告页快照", "Report Sheet Snapshot (A4)") << "</span>"
         << "<span style=\"font-size:12px;color:var(--muted)\">" << tr8(L"第 ", "Page ") << (activePage + 1) << " / " << pageCount << "</span></h2>"
         << "<img class=\"sheet\" alt=\"Report Sheet\" src=\"data:image/png;base64," << pngBase64 << "\"></div>\n"
         << "<div class=\"card\"><h2><span>" << tr8(L"交互式 3D 表面浏览器", "Interactive 3D Surface Viewer") << "</span>"
         << "<span style=\"font-size:11.5px;color:var(--muted)\">" << gw << "x" << gh << "</span></h2>"
         << "<canvas id=\"cv3d\"></canvas>"
         << "<div class=\"ctrl\">"
         << "<label><input type=\"checkbox\" id=\"chkWire\"> " << tr8(L"网格线框", "Wireframe") << "</label>"
         << "<label>" << tr8(L"Z 缩放", "Z Scale") << " <input type=\"range\" id=\"rngZ\" min=\"0.2\" max=\"3.0\" step=\"0.1\" value=\"1.0\"></label>"
         << "<button class=\"btn\" id=\"btnReset\" type=\"button\">" << tr8(L"重置视角", "Reset View") << "</button>"
         << "<span>" << tr8(L"左键拖拽旋转，滚轮缩放", "Drag to rotate, scroll to zoom") << "</span>"
         << "</div></div>\n</div>\n";

    // ISO Parameters Table Card
    html << "<div class=\"card\"><h2><span>" << tr8(L"ISO 计量参数表", "ISO Metrology Parameters") << "</span>"
         << "<button class=\"btn pri\" id=\"btnCsv\" type=\"button\">" << tr8(L"下载 CSV", "Download CSV") << "</button></h2>"
         << "<div class=\"toolbar\"><div class=\"tabs\" id=\"catTabs\">"
         << "<button class=\"btn act\" data-cat=\"-1\" type=\"button\">" << tr8(L"全部", "All") << "</button>"
         << "<button class=\"btn\" data-cat=\"0\" type=\"button\">ISO 25178</button>"
         << "<button class=\"btn\" data-cat=\"1\" type=\"button\">ISO 4287</button>"
         << "<button class=\"btn\" data-cat=\"2\" type=\"button\">" << tr8(L"空间 / 功能 / 图形", "Spatial & Motif") << "</button>"
         << "</div><input class=\"search\" id=\"txtSearch\" type=\"search\" placeholder=\""
         << tr8(L"搜索符号、名称、标准...", "Filter symbol, name, standard...") << "\"></div>"
         << "<div class=\"tbl-wrap\"><table><thead><tr><th>" << tr8(L"符号", "Symbol") << "</th><th>"
         << tr8(L"参数说明", "Description") << "</th><th class=\"num\">"
         << tr8(L"测量值", "Value") << "</th><th>"
         << tr8(L"单位", "Unit") << "</th><th>"
         << tr8(L"标准", "Standard") << "</th><th>"
         << tr8(L"公差判定", "QC Status") << "</th></tr></thead>"
         << "<tbody id=\"paramBody\"></tbody></table></div></div>\n</div>\n";

    // Pure Offline Inline JS (3D <canvas> painter's surface + table search/filter/CSV Blob)
    html << "<script>\n"
         << "const SURF=" << jsonSurf.str() << ";\n"
         << "const PARAMS=" << jsonParams.str() << ";\n"
         << "const SAMPLE_NAME=\"" << detail::json_escape_utf8(sampleUtf8) << "\";\n"
         << "(function(){\n"
         << "const cv=document.getElementById('cv3d'),ctx=cv.getContext('2d');\n"
         << "let yaw=0.68,pitch=0.52,zoom=1.0,zScale=1.0,wire=false,drag=false,lx=0,ly=0,hoverPt=null;\n"
         << "let lastPx=null,lastPy=null,lastOk=null;\n"
         << "function resize(){const r=cv.getBoundingClientRect(),d=window.devicePixelRatio||1;cv.width=Math.max(300,Math.floor(r.width*d));cv.height=Math.max(240,Math.floor(r.height*d));draw();}\n"
         << "function lutCol(t,shade){const idx=Math.max(0,Math.min(255,Math.round(t*255))),c=SURF.lut[idx];return 'rgb('+Math.round(c[0]*shade)+','+Math.round(c[1]*shade)+','+Math.round(c[2]*shade)+')';}\n"
         << "function draw(){\n"
         << "const W=cv.width,H=cv.height;ctx.clearRect(0,0,W,H);\n"
         << "const gw=SURF.gw,gh=SURF.gh,zs=SURF.z,cy=Math.cos(yaw),sy=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch);\n"
         << "const aspect=SURF.ph/Math.max(SURF.pw,1e-6),sx=1.0,sySpan=Math.max(0.35,Math.min(1.8,aspect)),sz=0.45*zScale;\n"
         << "const sc=Math.min(W,H)*0.42*zoom,cx=W*0.5,cyScr=H*0.54;\n"
         << "const px=new Float32Array(gw*gh),py=new Float32Array(gw*gh),pz=new Float32Array(gw*gh),tn=new Float32Array(gw*gh),ok=new Uint8Array(gw*gh);\n"
         << "for(let y=0;y<gh;y++){const ny=(y/(gh-1)-0.5)*sySpan;for(let x=0;x<gw;x++){const idx=y*gw+x,v=zs[idx];if(v===null){ok[idx]=0;continue;}ok[idx]=1;\n"
         << "const nx=(x/(gw-1)-0.5)*sx,t=v/SURF.zspan;tn[idx]=t;const nz=(t-0.5)*sz;\n"
         << "const rx=nx*cy-ny*sy,ry=nx*sy+ny*cy,rz=nz;\n"
         << "const ry2=ry*cp-rz*sp,rz2=ry*sp+rz*cp;\n"
         << "const persp=2.8/(2.8-ry2*0.45);\n"
         << "px[idx]=cx+rx*sc*persp;py[idx]=cyScr-rz2*sc*persp;pz[idx]=ry2;}}\n"
         << "lastPx=px;lastPy=py;lastOk=ok;\n"
         << "const quads=[];\n"
         << "for(let y=0;y<gh-1;y++){for(let x=0;x<gw-1;x++){const i0=y*gw+x,i1=i0+1,i2=i0+gw+1,i3=i0+gw;\n"
         << "if(!ok[i0]||!ok[i1]||!ok[i2]||!ok[i3])continue;\n"
         << "const dzx=(tn[i1]-tn[i0])*1.8,dzy=(tn[i3]-tn[i0])*1.8;\n"
         << "const shade=Math.max(0.45,Math.min(1.08,0.82+(0.35*dzx-0.30*dzy)));\n"
         << "quads.push({d:(pz[i0]+pz[i1]+pz[i2]+pz[i3])*0.25,i0,i1,i2,i3,t:(tn[i0]+tn[i1]+tn[i2]+tn[i3])*0.25,s:shade});}}\n"
         << "quads.sort((a,b)=>a.d-b.d);\n"
         << "ctx.lineWidth=0.7;ctx.strokeStyle=wire?'rgba(15,23,42,0.45)':'rgba(255,255,255,0.06)';\n"
         << "for(const q of quads){ctx.beginPath();ctx.moveTo(px[q.i0],py[q.i0]);ctx.lineTo(px[q.i1],py[q.i1]);ctx.lineTo(px[q.i2],py[q.i2]);ctx.lineTo(px[q.i3],py[q.i3]);ctx.closePath();ctx.fillStyle=lutCol(q.t,q.s);ctx.fill();if(wire)ctx.stroke();}\n"
         << "const lx0=W-28,ly0=22,lh=H-44;for(let k=0;k<lh;k++){const t=1-k/Math.max(1,lh-1);ctx.fillStyle=lutCol(t,1.0);ctx.fillRect(lx0,ly0+k,12,2);}\n"
         << "ctx.fillStyle='#cbd5e1';ctx.font='11px Consolas,monospace';ctx.textAlign='right';\n"
         << "ctx.fillText(SURF.nm?((SURF.zmin+SURF.zspan)*1000).toFixed(1)+' nm':(SURF.zmin+SURF.zspan).toFixed(2)+' \\u00B5m',lx0-5,ly0+9);"
         << "ctx.fillText(SURF.nm?(SURF.zmin*1000).toFixed(1)+' nm':SURF.zmin.toFixed(2)+' \\u00B5m',lx0-5,ly0+lh);\n"
         << "if(hoverPt){const hsx=px[hoverPt.idx],hsy=py[hoverPt.idx];\n"
         << "if(ok[hoverPt.idx]){ctx.strokeStyle='#38bdf8';ctx.lineWidth=1.8;ctx.beginPath();ctx.arc(hsx,hsy,5,0,Math.PI*2);ctx.stroke();\n"
         << "ctx.strokeStyle='#ffffff';ctx.lineWidth=1.0;ctx.beginPath();ctx.moveTo(hsx-8,hsy);ctx.lineTo(hsx+8,hsy);ctx.moveTo(hsx,hsy-8);ctx.lineTo(hsx,hsy+8);ctx.stroke();}\n"
         << "const zTxt=SURF.nm?('Z='+(hoverPt.z*1000).toFixed(1)+' nm'):('Z='+hoverPt.z.toFixed(3)+' \\u00B5m');\n"
         << "const probeTxt='X='+hoverPt.x.toFixed(2)+' \\u00B5m  |  Y='+hoverPt.y.toFixed(2)+' \\u00B5m  |  '+zTxt;\n"
         << "ctx.font='12px Consolas,monospace';const tw=ctx.measureText(probeTxt).width+18;\n"
         << "ctx.fillStyle='rgba(15,23,42,0.86)';ctx.strokeStyle='rgba(56,189,248,0.65)';ctx.lineWidth=1.0;\n"
         << "ctx.beginPath();if(ctx.roundRect)ctx.roundRect(12,12,tw,26,6);else ctx.rect(12,12,tw,26);ctx.fill();ctx.stroke();\n"
         << "ctx.fillStyle='#f8fafc';ctx.textAlign='left';ctx.fillText(probeTxt,21,29);}}\n"
         << "cv.addEventListener('mousedown',e=>{drag=true;hoverPt=null;lx=e.clientX;ly=e.clientY;});\n"
         << "window.addEventListener('mouseup',()=>{drag=false;});\n"
         << "cv.addEventListener('mouseleave',()=>{if(hoverPt){hoverPt=null;draw();}});\n"
         << "cv.addEventListener('mousemove',e=>{if(drag)return;if(!lastPx||!lastOk)return;\n"
         << "const r=cv.getBoundingClientRect(),d=cv.width/Math.max(1,r.width),mx=(e.clientX-r.left)*d,my=(e.clientY-r.top)*d;\n"
         << "const gw=SURF.gw,gh=SURF.gh,maxD2=Math.pow(28*d,2);let best=-1,bestD2=maxD2;\n"
         << "for(let i=0;i<gw*gh;i++){if(!lastOk[i])continue;const dx=lastPx[i]-mx,dy=lastPy[i]-my,d2=dx*dx+dy*dy;if(d2<bestD2){bestD2=d2;best=i;}}\n"
         << "if(best>=0){const gx=best%gw,gy=Math.floor(best/gw);hoverPt={idx:best,x:(gw>1?gx/(gw-1):0)*SURF.pw,y:(gh>1?gy/(gh-1):0)*SURF.ph,z:SURF.zmin+SURF.z[best]};draw();}else if(hoverPt){hoverPt=null;draw();}});\n"
         << "window.addEventListener('mousemove',e=>{if(!drag)return;yaw+=(e.clientX-lx)*0.008;pitch=Math.max(-1.45,Math.min(1.45,pitch+(e.clientY-ly)*0.008));lx=e.clientX;ly=e.clientY;draw();});\n"
         << "cv.addEventListener('wheel',e=>{e.preventDefault();zoom=Math.max(0.45,Math.min(3.2,zoom*(e.deltaY<0?1.1:0.9)));draw();},{passive:false});\n"
         << "document.getElementById('chkWire').addEventListener('change',e=>{wire=e.target.checked;draw();});\n"
         << "document.getElementById('rngZ').addEventListener('input',e=>{zScale=parseFloat(e.target.value)||1.0;draw();});\n"
         << "document.getElementById('btnReset').addEventListener('click',()=>{yaw=0.68;pitch=0.52;zoom=1.0;zScale=1.0;wire=false;document.getElementById('chkWire').checked=false;document.getElementById('rngZ').value='1.0';draw();});\n"
         << "window.addEventListener('resize',resize);setTimeout(resize,20);\n"
         << "let curCat=-1;const body=document.getElementById('paramBody'),srch=document.getElementById('txtSearch');\n"
         << "function esc(s){return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');}\n"
         << "function filtered(){const q=(srch.value||'').trim().toLowerCase();return PARAMS.filter(p=>(curCat<0||p.cat===curCat)&&(!q||(p.sym+' '+p.desc+' '+p.std).toLowerCase().includes(q)));}\n"
         << "function renderTbl(){const rows=filtered();body.innerHTML=rows.map(p=>{const cls=p.tol>0?'pass':(p.tol<0?'fail':'');\n"
         << "const qch=p.tol>0?'<span class=\"badge b-ok\">'+esc(p.qc)+'</span>':(p.tol<0?'<span class=\"badge b-fail\">'+esc(p.qc)+'</span>':esc(p.qc));\n"
         << "return '<tr class=\"'+cls+'\"><td><b>'+esc(p.sym)+'</b></td><td>'+esc(p.desc)+'</td><td class=\"num\">'+esc(p.val)+'</td><td>'+esc(p.unit)+'</td><td>'+esc(p.std)+'</td><td>'+qch+'</td></tr>';}).join('');}\n"
         << "document.getElementById('catTabs').addEventListener('click',e=>{const b=e.target.closest('button[data-cat]');if(!b)return;curCat=parseInt(b.dataset.cat,10);document.querySelectorAll('#catTabs .btn').forEach(x=>x.classList.toggle('act',x===b));renderTbl();});\n"
         << "srch.addEventListener('input',renderTbl);\n"
         << "document.getElementById('btnCsv').addEventListener('click',()=>{const rows=filtered();const csv=['Symbol,Description,Value,Unit,Standard,QC Status'].concat(rows.map(p=>[p.sym,p.desc,p.val,p.unit,p.std,p.qc].map(v=>'\"'+String(v).replace(/\"/g,'\"\"')+'\"').join(','))).join('\\r\\n');\n"
         << "const blob=new Blob(['\\uFEFF'+csv],{type:'text/csv;charset=utf-8;'});const url=URL.createObjectURL(blob);const a=document.createElement('a');a.href=url;a.download=(SAMPLE_NAME||'metrology')+'_params.csv';document.body.appendChild(a);a.click();document.body.removeChild(a);setTimeout(()=>URL.revokeObjectURL(url),1000);});\n"
         << "renderTbl();\n"
         << "})();\n</script>\n</body>\n</html>\n";

    const std::string outStr = html.str();
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, htmlPath.c_str(), L"wb") != 0 || !fp) {
        if (outDiag) {
            *outDiag = isEn
                ? L"HTML report export failed: unable to open output file."
                : L"HTML \x62A5\x544A\x5BFC\x51FA\x5931\x8D25\xFF1A\x65E0\x6CD5\x521B\x5EFA\x8F93\x51FA\x6587\x4EF6\x3002";
        }
        return false;
    }
    const size_t nw = std::fwrite(outStr.data(), 1, outStr.size(), fp);
    const int closed = std::fclose(fp);
    const bool ok = (nw == outStr.size() && closed == 0 &&
                     ::GetFileAttributesW(htmlPath.c_str()) != INVALID_FILE_ATTRIBUTES);
    if (ok && outDiag) {
        wchar_t msgBuf[256]{};
        std::swprintf(
            msgBuf, 256,
            isEn ? L"Exported interactive HTML report (%.1f KB, 3D %dx%d, %zu params)"
                 : L"\x5DF2\x5BFC\x51FA HTML \x4EA4\x4E92\x5F0F\x62A5\x544A (%.1f KB, 3D %dx%d, %zu \x9879\x53C2\x6570)",
            static_cast<double>(outStr.size()) / 1024.0, gw, gh, rows.size());
        *outDiag = msgBuf;
    }
    return ok;
}

namespace detail {

inline std::wstring subfigure_kind_slug(int kind, int submode) {
    switch (kind) {
    case 0: return L"PseudoColor";
    case 1: return L"3DView";
    case 2: return L"Profile";
    case 3:
        if (submode == 1) return L"PSD";
        if (submode == 2) return L"Particles";
        return L"AbbottCurve";
    case 4: return L"PSD";
    case 5: return (submode == 1) ? L"Pores" : L"Particles";
    case 6: return L"Slope";
    case 7: return L"IsotropyRose";
    case 8: return L"ScaleSensitive";
    case 9: return L"HeightHistogram";
    case 10: return L"ISOParameters";
    case 11: return L"IdentityCard";
    case 12: return L"OperatorsSummary";
    case 13: return L"VolumeFunctional";
    case 14: return L"AxisInfo";
    case 15: return L"Hyperspectral";
    case 16: return L"Colocalization";
    case 17: return L"BatchSPC";
    case 18: return L"ACF2D";
    case 19: return L"Waterfall";
    case 20: return L"LeadTwist";
    case 21: return L"MotifISO12085";
    case 22: return L"CDTrench";
    case 23: return L"ShellCAD";
    case 24: return L"SEMColorize";
    case 25: return L"ForceCurve";
    case 26: return L"FiberAnalysis";
    case 27: return L"Thickness";
    case 28: return L"ForceVolume";
    case 29: return L"Tomography";
    default: return L"StudyKind" + std::to_wstring(kind);
    }
}

inline std::wstring subfigure_letter_tag(int idx) {
    if (idx < 26) {
        return std::wstring(1, static_cast<wchar_t>(L'a' + idx));
    }
    const int q = (idx / 26) - 1;
    const int r = idx % 26;
    std::wstring out;
    out.push_back(static_cast<wchar_t>(L'a' + (q % 26)));
    out.push_back(static_cast<wchar_t>(L'a' + r));
    return out;
}

} // namespace detail

/// Exports every visible StudyFrameItem across all pages as 1600x1200 clean publication sub-figures
/// (Fig_a_Page1_Frame1_PseudoColor.png, Fig_b_..., for_export=true, zero view-only overlays like 2D loupe)
/// alongside a UTF-8 BOM Figure_Captions_and_Methods.txt with bilingual captions, pipeline methods, and ISO params.
inline bool ExportPublicationSubFiguresToDir(
    const std::wstring& dir,
    const m11::CanvasViewState& vs,
    const mt::StudiableGrid& curGrid,
    const mt::MetrologyResults& res,
    const std::vector<mt::OpRecord>& ops,
    std::wstring* outSummary = nullptr,
    int* outCount = nullptr
) {
    if (outCount) *outCount = 0;
    const bool isEn = m11::i18n::IsEnglish();
    if (dir.empty()) {
        if (outSummary) {
            *outSummary = isEn
                ? L"Publication sub-figures export failed: empty destination directory."
                : L"论文单框组图导出失败：目标目录为空。";
        }
        return false;
    }
    if (!detail::create_directories_recursive(dir)) {
        if (outSummary) {
            *outSummary = isEn
                ? L"Publication sub-figures export failed: unable to create destination directory."
                : L"论文单框组图导出失败：无法创建目标目录。";
        }
        return false;
    }

    detail::GdiplusSessionGuard gdip;
    if (!gdip.ensure()) {
        if (outSummary) {
            *outSummary = isEn
                ? L"Publication sub-figures export failed: GDI+ initialization failed."
                : L"论文单框组图导出失败：GDI+ 初始化失败。";
        }
        return false;
    }

    m11::CanvasViewState cleanState = vs;
    cleanState.save_current_page_state();
    const int pageCount = (std::max)(1, static_cast<int>(cleanState.pages.size()));

    struct ExportedFigEntry {
        std::wstring letter;
        std::wstring filename;
        int pageNum = 1;
        int frameNum = 1;
        std::wstring titleEn;
        std::wstring titleZh;
    };
    std::vector<ExportedFigEntry> exported;

    int figIndex = 0;
    for (int p = 0; p < pageCount; ++p) {
        detail::prepare_clean_export_state(cleanState, p, 1.0, vs.show_dots);
        int frameOrdinal = 0;
        for (size_t fi = 0; fi < cleanState.frames.size(); ++fi) {
            const auto& fr = cleanState.frames[fi];
            if (!fr.visible) continue;
            ++frameOrdinal;
            const std::wstring letter = detail::subfigure_letter_tag(figIndex);
            const std::wstring slug = detail::subfigure_kind_slug(fr.kind, fr.study_submode);
            wchar_t fnameBuf[160]{};
            std::swprintf(
                fnameBuf, 160,
                L"Fig_%ls_Page%d_Frame%d_%ls.png",
                letter.c_str(), p + 1, frameOrdinal, slug.c_str());
            const std::wstring outPng = detail::join_path_w(dir, fnameBuf);
            // 800x600 logical @ 2.0x render scale -> exact 1600x1200 px 4:3 publication figure
            if (detail::export_single_frame_png(outPng, cleanState, curGrid, res, fr, 800, 600, 2.0)) {
                ExportedFigEntry item;
                item.letter = letter;
                item.filename = fnameBuf;
                item.pageNum = p + 1;
                item.frameNum = frameOrdinal;
                item.titleEn = fr.custom_title.empty()
                    ? m11::i18n::StudyFrameTitle(fr.kind, fr.study_submode, true)
                    : fr.custom_title;
                item.titleZh = fr.custom_title.empty()
                    ? m11::i18n::StudyFrameTitle(fr.kind, fr.study_submode, false)
                    : fr.custom_title;
                exported.push_back(std::move(item));
                ++figIndex;
            }
        }
    }

    if (exported.empty()) {
        if (outSummary) {
            *outSummary = isEn
                ? L"Publication sub-figures export failed: no visible study frames rendered."
                : L"论文单框组图导出失败：未渲染任何可见研究框。";
        }
        return false;
    }

    // Build UTF-8 BOM Figure_Captions_and_Methods.txt
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double zv : curGrid.z_um) {
        if (std::isfinite(zv)) {
            if (zv < zmin) zmin = zv;
            if (zv > zmax) zmax = zv;
        }
    }
    if (!std::isfinite(zmin) || !std::isfinite(zmax)) {
        zmin = 0.0;
        zmax = 0.0;
    }
    const double physW = static_cast<double>(curGrid.nx) * (std::max)(curGrid.dx_um, 1e-6);
    const double physH = static_cast<double>(curGrid.ny) * (std::max)(curGrid.dy_um, 1e-6);

    bool tolEnabled = false;
    int tolParamIdx = -1;
    double tolMin = 0.0, tolMax = 0.0;
    detail::sync_view_tolerance(vs, tolEnabled, tolParamIdx, tolMin, tolMax);
    const bool zInNm = detail::get_view_display_z_in_nm(vs);
    const detail::QcSummary qc = detail::build_qc_summary(
        res, tolEnabled, tolParamIdx, tolMin, tolMax, isEn, zInNm);
    const double zSpanMult = zInNm ? 1000.0 : 1.0;
    const wchar_t* zSpanUnit = zInNm ? L"nm" : L"\u00B5m";

    SYSTEMTIME lt{};
    ::GetLocalTime(&lt);
    wchar_t dateBuf[32]{};
    std::swprintf(dateBuf, 32, L"%04u-%02u-%02u %02u:%02u:%02u",
                  lt.wYear, lt.wMonth, lt.wDay, lt.wHour, lt.wMinute, lt.wSecond);

    const std::wstring sampleName = curGrid.name.empty() ? L"Surface" : curGrid.name;
    std::wostringstream doc;
    doc << L"================================================================================\r\n"
        << L"MountainsLab Portable — Publication Sub-Figures & Methods\r\n"
        << L"论文单框组图图注、实验方法与核心计量参数摘要\r\n"
        << L"================================================================================\r\n\r\n"
        << L"[1. Sample & Acquisition Metadata / 样本与仪器元数据]\r\n"
        << L"  Sample / 样本名称       : " << sampleName << L"\r\n"
        << L"  Grid Size / 网格尺寸    : " << curGrid.nx << L" x " << curGrid.ny << L" px\r\n"
        << L"  Scan Area / 扫描视场    : " << m11::fmt_num(physW) << L" x " << m11::fmt_num(physH) << L" \u00B5m"
        << L" (dx=" << m11::fmt_num(curGrid.dx_um) << L" \u00B5m, dy=" << m11::fmt_num(curGrid.dy_um) << L" \u00B5m)\r\n"
        << L"  Height Span / 高度极差  : " << m11::fmt_num((zmax - zmin) * zSpanMult) << L" " << zSpanUnit
        << L" ([" << m11::fmt_num(zmin * zSpanMult) << L" .. " << m11::fmt_num(zmax * zSpanMult) << L"] " << zSpanUnit << L")\r\n"
        << L"  Operator / 操作员       : " << (vs.operator_name.empty() ? L"-" : vs.operator_name) << L"\r\n"
        << L"  Laboratory / 实验室     : " << (vs.lab_name.empty() ? L"-" : vs.lab_name) << L"\r\n"
        << L"  Instrument / 仪器型号   : " << (vs.instrument_model.empty() ? L"-" : vs.instrument_model) << L"\r\n"
        << L"  Export Time / 导出时间  : " << dateBuf << L"\r\n";
    if (qc.active) {
        doc << L"  QC Tolerance / 公差判定 : " << qc.statusWide << L"\r\n";
    }

    doc << L"\r\n[2. Processing Pipeline & Methods / 有效算子链与实验方法]\r\n";
    std::wstring activeChainEn, activeChainZh;
    int activeOpsCount = 0;
    if (ops.empty()) {
        doc << L"  - Raw surface evaluated directly without pre-processing operators.\r\n"
            << L"  - 直接对原始测量表面进行计量分析，未施加前置算子。\r\n";
    } else {
        for (size_t i = 0; i < ops.size(); ++i) {
            const auto& op = ops[i];
            std::wstring lbl = op.label.empty() ? mt::utf8_to_wide(op.op_id) : op.label;
            doc << L"  " << (i + 1) << L". " << (op.enabled ? L"[Active / 生效] " : L"[Bypass / 已旁路跳过] ")
                << lbl;
            if (op.cutoff_um > 0.0) {
                doc << L" (cutoff=" << m11::fmt_num(op.cutoff_um) << L" \u00B5m)";
            }
            doc << L"\r\n";
            if (op.enabled) {
                if (activeOpsCount > 0) {
                    activeChainEn += L" -> ";
                    activeChainZh += L" -> ";
                }
                activeChainEn += lbl;
                activeChainZh += lbl;
                ++activeOpsCount;
            }
        }
        doc << L"  Methods (EN): Surface topography (" << curGrid.nx << L"x" << curGrid.ny
            << L", " << m11::fmt_num(physW) << L"x" << m11::fmt_num(physH) << L" um) was processed via: "
            << (activeOpsCount > 0 ? activeChainEn : L"Raw surface (all operators bypassed)") << L".\r\n";
        doc << L"  实验方法 (ZH): 表面形貌数据（" << curGrid.nx << L"x" << curGrid.ny
            << L" 像素，视场 " << m11::fmt_num(physW) << L"x" << m11::fmt_num(physH) << L" \u00B5m）经有效算子链处理："
            << (activeOpsCount > 0 ? activeChainZh : L"原始表面（其余算子均已旁路）") << L"。\r\n";
    }

    doc << L"\r\n[3. Bilingual Figure Captions (1600x1200 px, 300-DPI Ready) / 双语期刊图注]\r\n";
    doc << L"  Figure X (EN): Multi-panel surface metrology characterization of " << sampleName << L": ";
    for (size_t i = 0; i < exported.size(); ++i) {
        if (i > 0) doc << L"; ";
        doc << L"(" << exported[i].letter << L") " << exported[i].titleEn;
    }
    doc << L".\r\n";
    doc << L"  图 X (ZH): " << sampleName << L" 表面形貌多维度计量分析组图：";
    for (size_t i = 0; i < exported.size(); ++i) {
        if (i > 0) doc << L"；";
        doc << L"(" << exported[i].letter << L") " << exported[i].titleZh;
    }
    doc << L"。\r\n\r\n  Sub-figure files / 单框文件清单:\r\n";
    for (const auto& ef : exported) {
        doc << L"  - (" << ef.letter << L") " << ef.filename
            << L"  [Page " << ef.pageNum << L", Frame " << ef.frameNum << L", 1600x1200 px]  "
            << ef.titleEn << L" / " << ef.titleZh << L"\r\n";
    }

    doc << L"\r\n[4. Key ISO 25178 / ISO 4287 Metrology Parameters / 关键计量参数]\r\n";
    auto rows = detail::build_export_rows_scaled(res, tolEnabled, tolParamIdx, tolMin, tolMax, zInNm);
    detail::append_watershed_and_motif_rows(rows, res, zInNm, 4);
    const wchar_t* keySyms[] = {
        L"Sa", L"Sq", L"Sz", L"Sp", L"Sv", L"Ssk", L"Sku", L"Sdq", L"Sdr",
        L"Sk", L"Spk", L"Svk", L"Smc_mr50", L"Sxp",
        L"S10z", L"S5p", L"S5v",
        L"Sal", L"Str", L"Std", L"Spd", L"Spc",
        L"Ra", L"Rq", L"Rz", L"Rp", L"Rv", L"Rt", L"Rsk", L"Rku",
        L"Rk", L"Rpk", L"Rvk"
    };
    for (const wchar_t* sym : keySyms) {
        for (const auto& r : rows) {
            if (r.symbol == sym) {
                doc << L"  " << r.symbol << L" (" << r.std_tag << L"): " << r.val_str
                    << (r.unit.empty() || r.unit == L"-" ? L"" : (L" " + r.unit));
                if (r.tol_state > 0) doc << L"  [PASS]";
                else if (r.tol_state < 0) doc << L"  [FAIL]";
                doc << L"\r\n";
                break;
            }
        }
    }

    const std::wstring captionPath = detail::join_path_w(dir, L"Figure_Captions_and_Methods.txt");
    if (m11::detail::to_utf8_and_write_bom(captionPath, doc.str()).empty() ||
        ::GetFileAttributesW(captionPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        if (outSummary) {
            *outSummary = isEn
                ? L"Publication sub-figures export failed: unable to write Figure_Captions_and_Methods.txt."
                : L"论文单框组图导出失败：无法写入图注与方法说明文件。";
        }
        return false;
    }

    const int count = static_cast<int>(exported.size());
    if (outCount) *outCount = count;
    if (outSummary) {
        wchar_t msg[320]{};
        std::swprintf(
            msg, 320,
            isEn ? L"Exported %d publication sub-figures (1600x1200 PNG) + Figure_Captions_and_Methods.txt to %ls"
                 : L"已导出 %d 张论文单框组图 (1600x1200 PNG) 及图注说明至 %ls",
            count, dir.c_str());
        *outSummary = msg;
    }
    return true;
}

} // namespace m11::pdf
