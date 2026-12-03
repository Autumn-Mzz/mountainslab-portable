#pragma once

// Stage 23 Wave 1 (GAP-02): Thread-safe Chinese / English UI dictionary & INI persistence.
// Standalone header-only module in namespace m11::i18n.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <string>
#include <string_view>

namespace m11::i18n {

enum class UiLang : int {
    ZhCN = 0,
    EnUS = 1
};

namespace detail {

inline std::atomic<int>& LangState() noexcept {
    static std::atomic<int> g_lang{static_cast<int>(UiLang::ZhCN)};
    return g_lang;
}

inline std::wstring ResolveExeDirSafe() {
    wchar_t buf[MAX_PATH]{};
    const DWORD n = ::GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return {};
    std::wstring p(buf, n);
    const size_t slash = p.find_last_of(L"\\/");
    return (slash == std::wstring::npos) ? std::wstring() : p.substr(0, slash);
}

inline std::wstring BuildPrefIniPath(const std::wstring& exeDir) {
    std::wstring dir = exeDir.empty() ? ResolveExeDirSafe() : exeDir;
    if (dir.empty()) return L"portable_ui_prefs.ini";
    if (dir.back() != L'\\' && dir.back() != L'/') dir.push_back(L'\\');
    return dir + L"portable_ui_prefs.ini";
}

inline std::wstring ToLowerAsciiW(std::wstring_view sv) {
    std::wstring out(sv);
    for (wchar_t& ch : out) {
        ch = static_cast<wchar_t>(std::towlower(ch));
    }
    return out;
}

inline std::wstring TrimW(std::wstring_view sv) {
    size_t b = 0;
    while (b < sv.size() && (sv[b] == L' ' || sv[b] == L'\t' || sv[b] == L'\r' || sv[b] == L'\n')) ++b;
    size_t e = sv.size();
    while (e > b && (sv[e - 1] == L' ' || sv[e - 1] == L'\t' || sv[e - 1] == L'\r' || sv[e - 1] == L'\n')) --e;
    return std::wstring(sv.substr(b, e - b));
}

inline std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = ::WideCharToMultiByte(
        CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string out(static_cast<size_t>(n), '\0');
    ::WideCharToMultiByte(
        CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], n, nullptr, nullptr);
    return out;
}

inline std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    const int n = ::MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring out(static_cast<size_t>(n), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &out[0], n);
    return out;
}

inline bool TryWriteIni(const std::wstring& path, bool en) {
    if (path.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    const std::string body = std::string("[UI]\r\nlang=") + (en ? "en-US\r\n" : "zh-CN\r\n");
    const size_t nw = std::fwrite(body.data(), 1, body.size(), fp);
    std::fclose(fp);
    return nw == body.size();
}

} // namespace detail

// ============================================================================
// Runtime Language State & Helpers
// ============================================================================

inline UiLang CurrentLang() noexcept {
    return (detail::LangState().load(std::memory_order_acquire) == static_cast<int>(UiLang::EnUS))
        ? UiLang::EnUS
        : UiLang::ZhCN;
}

inline bool IsEnglish() noexcept {
    return detail::LangState().load(std::memory_order_acquire) == static_cast<int>(UiLang::EnUS);
}

inline void SetEnglish(bool en) noexcept {
    detail::LangState().store(
        en ? static_cast<int>(UiLang::EnUS) : static_cast<int>(UiLang::ZhCN),
        std::memory_order_release);
}

inline void SetLang(UiLang lang) noexcept {
    SetEnglish(lang == UiLang::EnUS);
}

inline bool ToggleLang() noexcept {
    int cur = detail::LangState().load(std::memory_order_relaxed);
    for (;;) {
        const int next = (cur == static_cast<int>(UiLang::EnUS))
            ? static_cast<int>(UiLang::ZhCN)
            : static_cast<int>(UiLang::EnUS);
        if (detail::LangState().compare_exchange_weak(
                cur, next, std::memory_order_acq_rel, std::memory_order_relaxed)) {
            return next == static_cast<int>(UiLang::EnUS);
        }
    }
}

inline const wchar_t* Tr(const wchar_t* zh, const wchar_t* en) noexcept {
    return IsEnglish() ? (en ? en : L"") : (zh ? zh : L"");
}

inline std::wstring TrStr(const std::wstring& zh, const std::wstring& en) {
    return IsEnglish() ? en : zh;
}

// ============================================================================
// INI Persistence (portable_ui_prefs.ini; defaults to ZhCN when absent)
// ============================================================================

inline bool LoadLanguagePref(const std::wstring& exeDir = L"") {
    const std::wstring iniPath = detail::BuildPrefIniPath(exeDir);
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, iniPath.c_str(), L"rb") != 0 || !fp) {
        SetEnglish(false);
        return false;
    }

    std::fseek(fp, 0, SEEK_END);
    const long fsz = std::ftell(fp);
    std::fseek(fp, 0, SEEK_SET);
    if (fsz <= 0 || fsz > 16384) {
        std::fclose(fp);
        SetEnglish(false);
        return false;
    }

    std::string raw(static_cast<size_t>(fsz), '\0');
    const size_t nr = std::fread(&raw[0], 1, static_cast<size_t>(fsz), fp);
    std::fclose(fp);
    raw.resize(nr);

    if (raw.size() >= 3 &&
        static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB &&
        static_cast<unsigned char>(raw[2]) == 0xBF) {
        raw.erase(0, 3);
    }

    const std::wstring text = detail::Utf8ToWide(raw);
    bool parsed = false;
    bool isEn = false;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t eol = text.find(L'\n', pos);
        if (eol == std::wstring::npos) eol = text.size();
        const std::wstring line = detail::TrimW(std::wstring_view(text).substr(pos, eol - pos));
        pos = eol + 1;
        if (line.empty() || line[0] == L'[' || line[0] == L';' || line[0] == L'#') continue;
        const size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;
        const std::wstring key = detail::ToLowerAsciiW(detail::TrimW(std::wstring_view(line).substr(0, eq)));
        const std::wstring val = detail::ToLowerAsciiW(detail::TrimW(std::wstring_view(line).substr(eq + 1)));
        if (key == L"lang" || key == L"ui_lang" || key == L"language") {
            isEn = (val == L"en" || val == L"en-us" || val == L"en_us" || val == L"english" || val == L"1");
            parsed = true;
            break;
        }
    }

    SetEnglish(parsed ? isEn : false);
    return parsed;
}

inline bool SaveLanguagePref(const std::wstring& exeDir = L"") {
    const std::wstring iniPath = detail::BuildPrefIniPath(exeDir);
    return detail::TryWriteIni(iniPath, IsEnglish());
}

// ============================================================================
// Ribbon Categories, Panels & Commands (4000..4635)
// ============================================================================

inline const wchar_t* RibbonCategoryEn(int idx) noexcept {
    switch (idx) {
    case 0: return L"Document";
    case 1: return L"Illustrations";
    case 2: return L"Studiables";
    case 3: return L"Operators";
    case 4: return L"Studies";
    case 5: return L"Results";
    case 6: return L"Automation";
    case 7: return L"View";
    case 8: return L"Help";
    case 9: return L"Surface View"; // Contextual tab
    default: return L"";
    }
}

inline const wchar_t* RibbonPanelEn(std::wstring_view zhPanel) noexcept {
    struct Entry {
        const wchar_t* zh;
        const wchar_t* en;
    };
    static constexpr Entry kPanels[] = {
        // Main button & Tab 0 (Document)
        { L"文件", L"File" },
        { L"新建", L"New" },
        { L"工程存档", L"Project" },
        { L"撤销与剪贴板", L"Undo / Clipboard" },
        { L"剪贴板", L"Clipboard" },
        { L"撤销", L"Undo" },
        { L"页面设置", L"Page Setup" },
        { L"文档保护", L"Protection" },
        { L"页面背景", L"Background" },
        { L"页面", L"Pages" },
        { L"导出与打印", L"Export / Print" },
        // Tab 1 (Illustrations)
        { L"背景", L"Background" },
        { L"文本与注释", L"Text / Notes" },
        { L"图像与几何标注", L"Images / Shapes" },
        { L"页眉与标识", L"Header / Identity" },
        { L"排列与对齐", L"Arrange / Align" },
        // Tab 2 (Studiables)
        { L"加载并保存", L"Load / Save" },
        { L"文档中可用的案例材料", L"Studiables in Document" },
        { L"模板", L"Templates" },
        { L"文件与存储", L"File / Storage" },
        { L"设备与校准样品", L"Device / Calibration" },
        { L"管理与属性", L"Manage / Properties" },
        // Tab 3 (Operators)
        { L"调整位置", L"Position" },
        { L"拟合", L"Fit / Level" },
        { L"纠正", L"Correction" },
        { L"滤波", L"Filtering" },
        { L"提取", L"Extraction" },
        { L"拼接与数学", L"Stitch / Math" },
        // Tab 4 (Studies)
        { L"视图", L"Views" },
        { L"参数表", L"Parameters" },
        { L"距离与台阶", L"Distance / Step" },
        { L"粒子、孔隙与频率", L"Particles / Frequency" },
        { L"功能与体积", L"Function / Volume" },
        { L"摘要与身份证", L"Summary / ID Card" },
        // Tab 5 (Results)
        { L"变量与计算", L"Variables / Calc" },
        { L"统计图表", L"Statistics / Charts" },
        { L"公差限制与过滤", L"Tolerances / Filter" },
        { L"导出", L"Export" },
        // Tab 6 (Automation)
        { L"替换", L"Substitute" },
        { L"SmartFlow", L"SmartFlow" },
        { L"模板与文档", L"Templates / Docs" },
        { L"设置与参考", L"Settings / Ref" },
        // Tab 7 (View)
        { L"显示/隐藏", L"Show / Hide" },
        { L"网格与辅助线", L"Grid / Guides" },
        { L"缩放与显示模式", L"Zoom / Layout" },
        { L"主题外观", L"Theme" },
        { L"界面语言", L"Language" },
        // Tab 8 (Help)
        { L"入门与指南", L"Getting Started" },
        { L"设置与帮助", L"Settings / Help" },
        { L"关于与许可证", L"About / License" },
        { L"诊断与外观", L"Diagnostics / Theme" },
        { L"引擎与版本", L"Engine / Edition" },
        // Contextual Tab (Surface View)
        { L"表面视图", L"Surface View" },
        { L"伪色与3D视图", L"Pseudo-color / 3D View" },
        { L"快速处理", L"Quick Process" },
        { L"框架样式", L"Frame Style" },
        { L"光标与调色板", L"Cursor / Palette" },
        { L"光照与3D轴", L"Lighting / 3D Axes" },
        { L"导出与视图", L"Export / View" },
    };

    const std::wstring trimmed = detail::TrimW(zhPanel);
    for (const auto& e : kPanels) {
        if (trimmed == e.zh) return e.en;
    }
    return nullptr;
}

inline const wchar_t* RibbonCmdEn(std::uint32_t cmdId) noexcept {
    switch (cmdId) {
    // 4000..4035: Document / QAT / Backstage
    case 4000u: return L"File";
    case 4001u: return L"Home / Overview";
    case 4002u: return L"New Blank Doc";
    case 4003u: return L"Single View Doc";
    case 4004u: return L"Dual View Doc";
    case 4005u: return L"Quad View Doc";
    case 4006u: return L"Open File / Sample...";
    case 4007u: return L"Save Surface (.sur)";
    case 4008u: return L"Undo";
    case 4009u: return L"Redo";
    case 4010u: return L"Cut";
    case 4011u: return L"Copy";
    case 4012u: return L"Paste";
    case 4013u: return L"Select All";
    case 4014u: return L"Delete";
    case 4015u: return L"Duplicate";
    case 4016u: return L"Page Size";
    case 4017u: return L"Portrait";
    case 4018u: return L"Landscape";
    case 4019u: return L"Save Setup";
    case 4020u: return L"Lock Document";
    case 4021u: return L"Background Mode";
    case 4022u: return L"Insert Page";
    case 4023u: return L"Delete Page";
    case 4024u: return L"PDF / Print";
    case 4025u: return L"Export RTF / TXT";
    case 4026u: return L"Export Page PNG";
    case 4027u: return L"Batch Export";
    case 4028u: return L"Exit";
    case 4029u: return L"White A4 Paper";
    case 4030u: return L"Light Gray Sheet";
    case 4031u: return L"Dark Canvas";
    case 4032u: return L"Benchmark Report";
    case 4033u: return L"Save Project (.m11)";
    case 4034u: return L"Open Project (.m11)";
    case 4035u: return L"Report Templates...";
    case 4036u: return L"Print...";
    case 4037u: return L"HTML Report";
    case 4038u: return L"Sub-Figures Pack";

    // 4100..4115: Illustrations
    case 4100u: return L"Text Box";
    case 4101u: return L"Text";
    case 4102u: return L"Screen Note";
    case 4103u: return L"Callout";
    case 4104u: return L"Color Fill";
    case 4105u: return L"Image from File";
    case 4106u: return L"Rectangle";
    case 4107u: return L"Ellipse";
    case 4108u: return L"Arrow";
    case 4109u: return L"Line";
    case 4110u: return L"Date";
    case 4111u: return L"Page Number";
    case 4112u: return L"User Info";
    case 4113u: return L"Company Logo";
    case 4114u: return L"Clear Annotations";
    case 4115u: return L"Header / Footer...";

    // 4150..4161: Studiables
    case 4150u: return L"Load Studiable";
    case 4151u: return L"Create Multi-Channel Cube";
    case 4152u: return L"Save Surface";
    case 4153u: return L"Select Device";
    case 4154u: return L"Substitute";
    case 4155u: return L"Multi-Substitute";
    case 4156u: return L"Rename Studiable";
    case 4157u: return L"Edit Properties";
    case 4158u: return L"Delete Unused";
    case 4159u: return L"Step Standard";
    case 4160u: return L"Waviness Sample";
    case 4161u: return L"Micropillar Array";

    // 4200..4235: Operators
    case 4200u: return L"Rotate 90°";
    case 4201u: return L"Flip Horizontal";
    case 4202u: return L"Flip Vertical";
    case 4203u: return L"Invert Z";
    case 4204u: return L"Adjust Z Offset";
    case 4205u: return L"Leveling";
    case 4206u: return L"LS-Plane Level";
    case 4207u: return L"Line-by-Line Level";
    case 4208u: return L"Remove Form";
    case 4209u: return L"Poly2 Form";
    case 4210u: return L"Resample";
    case 4211u: return L"Fill NMP";
    case 4212u: return L"Threshold";
    case 4213u: return L"Remove Outliers";
    case 4214u: return L"Median Denoise";
    case 4215u: return L"Gaussian Smooth";
    case 4216u: return L"Tip Deconvolution";
    case 4217u: return L"ISO Filter";
    case 4218u: return L"ISO Roughness";
    case 4219u: return L"ISO Waviness";
    case 4220u: return L"FFT Filter";
    case 4221u: return L"Morphological Filter";
    case 4222u: return L"Mexican Hat Wavelet";
    case 4223u: return L"Bandpass Bank";
    case 4224u: return L"Extract H-Profile";
    case 4225u: return L"Extract Free Profile";
    case 4226u: return L"Extract Area";
    case 4227u: return L"Stitch Surfaces";
    case 4228u: return L"Subtract (A - B)";
    case 4229u: return L"Math Operation";
    case 4230u: return L"Clear All Ops";
    case 4231u: return L"Edit Mask...";
    case 4232u: return L"Rotate 90° CCW";
    case 4233u: return L"Spatial Kernel...";
    case 4234u: return L"2D FFT Spectrum";
    case 4235u: return L"Custom Kernel...";

    // 4300..4335: Studies
    case 4300u: return L"Pseudo-color View";
    case 4301u: return L"3D View";
    case 4302u: return L"Colocalization";
    case 4303u: return L"Parameters Table";
    case 4304u: return L"Manual Measure";
    case 4305u: return L"Step Height";
    case 4306u: return L"Tight Step";
    case 4307u: return L"Wide Step";
    case 4308u: return L"Particle Analysis";
    case 4309u: return L"Pore Network";
    case 4310u: return L"Scale-Sensitive";
    case 4311u: return L"Slope Distribution";
    case 4312u: return L"PSD Spectrum";
    case 4313u: return L"Isotropy / Std";
    case 4314u: return L"Abbott Curve";
    case 4315u: return L"Volume Params";
    case 4316u: return L"Identity Card";
    case 4317u: return L"Operator Summary";
    case 4318u: return L"Dual Caliper";
    case 4319u: return L"4-Caliper Step";
    case 4320u: return L"3-Point Arc";
    case 4321u: return L"Clear Caliper";
    case 4322u: return L"Autocorrelation (ACF)";
    case 4323u: return L"Waterfall Profiles";
    case 4324u: return L"Lead / Twist";
    case 4325u: return L"ISO 12085 Motif";
    case 4326u: return L"Pin Annotation";
    case 4327u: return L"CD / Trenches";
    case 4328u: return L"Shell CAD Compare";
    case 4329u: return L"SEM 3D Recon";
    case 4330u: return L"SEM Colorize";
    case 4331u: return L"AFM Force Curve";
    case 4332u: return L"Fiber Analysis";
    case 4333u: return L"Thickness Analysis";
    case 4334u: return L"Force Volume";
    case 4335u: return L"Tomography Cube";

    // 4400..4411: Results
    case 4400u: return L"Add Variable";
    case 4401u: return L"Result Calculator";
    case 4402u: return L"Stats Summary";
    case 4403u: return L"Histogram";
    case 4404u: return L"Tolerance Manager";
    case 4405u: return L"Tolerance Check";
    case 4406u: return L"Results Table";
    case 4407u: return L"ISO 25178 (3D)";
    case 4408u: return L"ISO 4287 (2D)";
    case 4409u: return L"Spatial / Volume";
    case 4410u: return L"Export CSV";
    case 4411u: return L"Export TXT";

    // 4450..4459: Automation
    case 4450u: return L"Apply SmartFlow";
    case 4451u: return L"Basic Texture";
    case 4452u: return L"ISO Roughness Flow";
    case 4453u: return L"Profile Step Flow";
    case 4454u: return L"Repair / Denoise";
    case 4455u: return L"Wavelet Microstructure";
    case 4456u: return L"Apply Template";
    case 4457u: return L"New Stats Doc";
    case 4458u: return L"Operator Settings";
    case 4459u: return L"SmartFlow Manager";

    // 4500..4519: View
    case 4500u: return L"Page Viewer";
    case 4501u: return L"Workflow / Favorites";
    case 4502u: return L"Status Bar";
    case 4503u: return L"Result Manager";
    case 4504u: return L"Magnetic Grid";
    case 4505u: return L"Show Dots";
    case 4506u: return L"Show Grid";
    case 4507u: return L"Page Margins";
    case 4508u: return L"Non-Print Area";
    case 4509u: return L"Zoom";
    case 4510u: return L"100%";
    case 4511u: return L"Whole Page";
    case 4512u: return L"Page Width";
    case 4513u: return L"Zoom In";
    case 4514u: return L"Zoom Out";
    case 4515u: return L"Toggle Theme";
    case 4516u: return L"Continuous View";
    case 4517u: return L"Single Page";
    case 4518u: return L"Screen-Only Frames";
    case 4519u: return L"Reset Layout";

    // 4550..4560: Help
    case 4550u: return L"Home";
    case 4551u: return L"5 Key Concepts";
    case 4552u: return L"Tutorials";
    case 4553u: return L"Examples";
    case 4554u: return L"Reference Guide";
    case 4555u: return L"Support Center";
    case 4556u: return L"License";
    case 4557u: return L"Select Product";
    case 4558u: return L"Compute Engine";
    case 4559u: return L"About MountainsLab®";
    case 4560u: return L"中文 / English";

    // 4600..4635: Contextual Surface View & 3D Controls
    case 4600u: return L"Quick Preprocess";
    case 4601u: return L"Quick Extract";
    case 4602u: return L"Frame Border";
    case 4603u: return L"Frame Fill";
    case 4604u: return L"Title";
    case 4605u: return L"Cursor";
    case 4606u: return L"Palette";
    case 4607u: return L"Rainbow";
    case 4608u: return L"Viridis";
    case 4609u: return L"Copper";
    case 4610u: return L"Grayscale";
    case 4611u: return L"Invert Colors";
    case 4612u: return L"Color Scale";
    case 4613u: return L"Enhance Z";
    case 4614u: return L"Reduce Z";
    case 4615u: return L"Axis Settings";
    case 4616u: return L"3D Wireframe";
    case 4617u: return L"Export Image";
    case 4618u: return L"Fullscreen";
    case 4619u: return L"Hide Frame";
    case 4620u: return L"Properties";
    case 4621u: return L"LightOrb";
    case 4622u: return L"Auto Scale LUT";
    case 4623u: return L"Reset 3D View";
    case 4624u: return L"Custom Z Range";
    case 4625u: return L"Pan 3D View";
    case 4626u: return L"3D Shading";
    case 4627u: return L"3D Flythrough GIF";
    case 4628u: return L"Fit Content";
    case 4629u: return L"Ortho Projection";
    case 4630u: return L"AFM Gold";
    case 4631u: return L"Thermal Iron";
    case 4632u: return L"Turbo";
    case 4633u: return L"Cool-Warm";
    case 4634u: return L"Contour Lines";
    case 4635u: return L"3D View Presets";
    case 4636u: return L"Top View (XY)";
    case 4637u: return L"Front View (XZ)";
    case 4638u: return L"Side View (YZ)";
    case 4639u: return L"Reset 3D View";
    case 4640u: return L"Lock Ref Profile";
    case 4641u: return L"X-Y Marginals";
    case 4642u: return L"Align / Distribute";
    case 4643u: return L"Align Top";
    case 4644u: return L"Match Size";
    case 4645u: return L"Distribute Evenly";
    case 4646u: return L"2D Loupe";
    case 4647u: return L"3D Cutaway";
    case 4648u: return L"Nanometer (nm)";
    case 4649u: return L"Live ROI Stats";
    case 4650u: return L"Extract ROI";
    case 4651u: return L"Immersive (F11)";
    case 4652u: return L"Save Custom Palette";
    case 4653u: return L"Load Custom Palette";
    case 4654u: return L"Replace Cube";
    case 4655u: return L"Rename Elements";
    case 4656u: return L"Delete";
    case 4657u: return L"Export Studiable";
    default: return nullptr;
    }
}

// ============================================================================
// Docking Panes & Result Manager Groups
// ============================================================================

inline const wchar_t* DockTitleEn(std::wstring_view zhTitle) noexcept {
    const std::wstring trimmed = detail::TrimW(zhTitle);
    if (trimmed == L"页面浏览器") return L"Page Viewer";
    if (trimmed == L"文件浏览器") return L"File Explorer";
    if (trimmed == L"工作流程") return L"Workflow";
    if (trimmed == L"结果管理器") return L"Result Manager";
    if (trimmed == L"工作区样本库") return L"Workspace Samples";
    if (trimmed == L"标准校准样件") return L"Calibration Standards";
    if (trimmed == L"复制当前参数") return L"Copy Selected Parameter";
    if (trimmed == L"复制全部参数表 (TSV)") return L"Copy Full Table (TSV)";
    if (trimmed == L"已复制参数") return L"Copied parameter";
    if (trimmed == L"已复制全部参数表到剪贴板") return L"Copied full results table to clipboard";
    if (trimmed == L"切换目录...") return L"Folder...";
    if (trimmed == L"默认样本") return L"Default";
    if (trimmed == L"加载此样本") return L"Open Sample";
    if (trimmed == L"切换工作区目录...") return L"Switch Workspace Folder...";
    if (trimmed == L"重置为自带样本库") return L"Reset to Built-in Samples";
    if (trimmed == L"在资源管理器中定位文件") return L"Show in Explorer";
    if (trimmed == L"查看文件信息") return L"File Info...";
    if (trimmed == L"克隆") return L"Clone";
    if (trimmed == L"新增空白页") return L"Add Blank Page";
    if (trimmed == L"克隆此页") return L"Clone Page";
    if (trimmed == L"上移此页") return L"Move Page Up";
    if (trimmed == L"下移此页") return L"Move Page Down";
    if (trimmed == L"删除此页") return L"Delete Page";
    if (trimmed == L"已微调框架位置") return L"Nudged frame position";
    if (trimmed == L"[旁路]") return L"[Bypass]";
    if (trimmed == L"编辑算子参数...") return L"Edit Operator Parameters...";
    if (trimmed == L"启用或旁路此算子") return L"Enable / Bypass Operator";
    if (trimmed == L"启用此算子") return L"Enable Operator";
    if (trimmed == L"旁路此算子") return L"Bypass Operator";
    if (trimmed == L"上移一步 ↑") return L"Move Up ↑";
    if (trimmed == L"下移一步 ↓") return L"Move Down ↓";
    if (trimmed == L"删除此算子") return L"Delete Operator";
    if (trimmed == L"清空全部算子") return L"Clear All Operators";
    if (trimmed == L"保存为 SmartFlow...") return L"Save as SmartFlow...";
    if (trimmed == L"聚焦此视图") return L"Focus Study Frame";
    if (trimmed == L"视图与坐标轴属性...") return L"View & Axis Properties...";
    if (trimmed == L"单框全屏聚焦 [⤢]") return L"Toggle Fullscreen Frame [⤢]";
    if (trimmed == L"克隆此视图") return L"Duplicate Study Frame";
    if (trimmed == L"隐藏或删除视图") return L"Hide / Delete Study Frame";
    if (trimmed == L"AFM Gold (探针金棕)") return L"AFM Gold / Bronze";
    if (trimmed == L"Thermal Iron (热铁红焰)") return L"Thermal Iron / Inferno";
    if (trimmed == L"Turbo (高对比光谱)") return L"Turbo Spectrum";
    if (trimmed == L"Cool-Warm (蓝白红双极)") return L"Cool-Warm Diverging";
    if (trimmed == L"合格") return L"PASS";
    if (trimmed == L"超差") return L"FAIL";
    if (trimmed == L"质检") return L"QC";
    if (trimmed == L"已钉入 2D 测量批注") return L"Pinned 2D ruler callout";
    if (trimmed == L"公差判定") return L"Tolerance";
    if (trimmed == L"批次合格率") return L"Batch Pass Rate";
    if (trimmed == L"加载并保存") return L"Load / Save";
    if (trimmed == L"文档中可用的案例材料") return L"Studiables in Document";
    if (trimmed == L"创建多通道立方体") return L"Create Multi-Channel Cube";
    if (trimmed == L"替换立方体") return L"Replace Cube";
    if (trimmed == L"重命名元素") return L"Rename Elements";
    if (trimmed == L"删除未使用的案例") return L"Delete Unused";
    if (trimmed == L"导出此案例材料") return L"Export Studiable";
    if (trimmed == L"等高线叠加") return L"Contour Lines";
    if (trimmed == L"2D 等高线叠加") return L"2D Contour Overlay";
    if (trimmed == L"HTML 网页报告") return L"HTML Interactive Report";
    if (trimmed == L"导出 HTML 网页报告...") return L"Export Interactive HTML Report...";
    if (trimmed == L"导出多页批处理 PDF 报告册...") return L"Export Batch PDF Book...";
    if (trimmed == L"批处理 SPC 统计汇总证书") return L"Batch SPC Summary Certificate";
    if (trimmed == L"3D 视角预设") return L"3D View Presets";
    if (trimmed == L"标准等轴测 (Isometric)") return L"Isometric View";
    if (trimmed == L"俯视正交 (Top XY)") return L"Top View (XY)";
    if (trimmed == L"正视截面 (Front XZ)") return L"Front View (XZ)";
    if (trimmed == L"侧视截面 (Side YZ)") return L"Side View (YZ)";
    if (trimmed == L"重置 3D 视角与平移") return L"Reset 3D View";
    if (trimmed == L"锁定参考剖面") return L"Lock Ref Profile";
    if (trimmed == L"锁定/清除参考剖面") return L"Lock / Clear Ref Profile";
    if (trimmed == L"清除参考剖面") return L"Clear Ref Profile";
    if (trimmed == L"参考剖面") return L"Ref Profile";
    if (trimmed == L"正交") return L"Ortho";
    if (trimmed == L"· 正交") return L"· Ortho";
    if (trimmed == L"线框") return L"Wire";
    if (trimmed == L"正交双截面") return L"X-Y Marginals";
    if (trimmed == L"2D 正交双截面") return L"2D X-Y Marginal Profiles";
    if (trimmed == L"多框对齐与分布") return L"Align & Distribute";
    if (trimmed == L"左对齐") return L"Align Left";
    if (trimmed == L"顶对齐") return L"Align Top";
    if (trimmed == L"等宽等高") return L"Match Size";
    if (trimmed == L"均匀分布") return L"Distribute Evenly";
    if (trimmed == L"内置样本库") return L"Built-in Samples";
    if (trimmed == L"最近打开") return L"Recent Files";
    if (trimmed == L"暂无最近打开记录") return L"No recent files yet";
    if (trimmed == L"局部放大镜") return L"2D Loupe";
    if (trimmed == L"论文单框组图") return L"Sub-Figures Pack";
    if (trimmed == L"导出论文单框组图...") return L"Export Publication Sub-Figures...";
    if (trimmed == L"按住 Alt 悬停或按钮开关 2D 4× 局部放大镜") return L"Hold Alt or toggle 2D 4x Loupe";
    if (trimmed == L"论文单框组图导出 (PNG + 图注)") return L"Publication Sub-Figures Export (PNG + Captions)";
    if (trimmed == L"图注说明") return L"Figure Caption";
    if (trimmed == L"快捷键说明") return L"Keyboard Shortcuts";
    if (trimmed == L"2D 局部放大镜 (4×)") return L"2D Local Loupe (4x)";
    if (trimmed == L"Alt 悬停放大") return L"Hold Alt to Magnify";
    if (trimmed == L"图注文件 (captions.txt / captions.md)") return L"Caption Files (captions.txt / captions.md)";
    if (trimmed == L"子图") return L"Sub-Figure";
    if (trimmed == L"比例尺") return L"Scale Bar";
    if (trimmed == L"处理流程") return L"Processing Pipeline";
    if (trimmed == L"表面参数摘要") return L"Surface Parameters Summary";
    if (trimmed == L"3D 剖切截面") return L"3D Cutaway";
    if (trimmed == L"· 剖切") return L"· Cutaway";
    if (trimmed == L"纳米单位 (nm)") return L"Nanometer (nm)";
    if (trimmed == L"撤销/重做历史") return L"Undo/Redo History";
    if (trimmed == L"撤销至:") return L"Undo to:";
    if (trimmed == L"重做至:") return L"Redo to:";
    if (trimmed == L"历史 ▾") return L"History ▾";
    if (trimmed == L"微区实时统计框") return L"Live ROI Quick-Stats";
    if (trimmed == L"将当前微区提取为新算子") return L"Extract ROI to Workflow";
    if (trimmed == L"提取微区算子") return L"Extract ROI";
    if (trimmed == L"沉浸大画布 (F11)") return L"Immersive Canvas (F11)";
    if (trimmed == L"保存为自定义色板") return L"Save Custom Palette";
    if (trimmed == L"载入自定义色板") return L"Load Custom Palette";
    if (trimmed == L"微区实时统计") return L"ROI Quick-Stats";
    if (trimmed == L"均值差") return L"Mean ΔZ";
    return nullptr;
}

inline const wchar_t* ResultsGroupEn(std::wstring_view zhGroup) noexcept {
    const std::wstring trimmed = detail::TrimW(zhGroup);
    if (trimmed == L"ISO 25178 三维面粗糙度 [21项]") return L"ISO 25178 3D Areal Parameters [21]";
    if (trimmed == L"ISO 4287 / 13565 二维线粗糙度 [15项]") return L"ISO 4287 / 13565 2D Profile Parameters [15]";
    if (trimmed == L"空间与混合特征参数 [5项]") return L"Spatial & Hybrid Parameters [5]";
    if (trimmed == L"ISO 25178-2 分水岭特征参数 [9项]") return L"ISO 25178-2 Watershed Features [9]";
    if (trimmed.rfind(L"5. 自定义计算变量", 0) == 0) return L"5. Custom Calculated Variables";
    if (trimmed == L"6. SEMI P47 临界尺寸与沟槽 [8项]") return L"6. SEMI P47 CD & Trenches [8]";
    if (trimmed == L"7. Shell CAD 形态偏差 (GD&T) [6项]") return L"7. Shell CAD Form Deviation (GD&T) [6]";
    if (trimmed == L"8. AFM 纳米力学 (SPIP) [7项]") return L"8. AFM Nanomechanics (SPIP) [7]";
    if (trimmed == L"9. 纤维直径与取向 [7项]") return L"9. Fiber Diameter & Orientation [7]";
    if (trimmed == L"10. 双轮廓厚度分析 [6项]") return L"10. Dual-Profile Thickness [6]";
    if (trimmed == L"11. AFM 力阵列映射 [6项]") return L"11. AFM Force Volume Mapping [6]";
    if (trimmed == L"12. 3D 层析成像立方体 [6项]") return L"12. 3D Tomography Cube [6]";
    if (trimmed == L"全部 41") return L"All 41";
    if (trimmed == L"空间特征") return L"Spatial";
    return nullptr;
}

inline const wchar_t* ResultsGroupByCatEn(int cat) noexcept {
    switch (cat) {
    case 0: return L"ISO 25178 3D Areal Parameters [21]";
    case 1: return L"ISO 4287 / 13565 2D Profile Parameters [15]";
    case 2: return L"Spatial & Hybrid Parameters [5]";
    case 3: return L"5. Custom Calculated Variables";
    case 4: return L"6. SEMI P47 CD & Trenches [8]";
    case 5: return L"7. Shell CAD Form Deviation (GD&T) [6]";
    case 6: return L"8. AFM Nanomechanics (SPIP) [7]";
    case 7: return L"9. Fiber Diameter & Orientation [7]";
    case 8: return L"ISO 25178-2 Watershed Features [9]";
    case 9: return L"10. Dual-Profile Thickness [6]";
    case 10: return L"11. AFM Force Volume Mapping [6]";
    case 11: return L"12. 3D Tomography Cube [6]";
    default: return L"Results";
    }
}

// ============================================================================
// Study Frame Titles for all 30 kinds (0..29)
// ============================================================================

inline const wchar_t* StudyFrameTitle(int kind, int submode = 0, bool en = IsEnglish()) noexcept {
    if (!en) {
        switch (kind) {
        case 0: return L"表面的伪色视图";
        case 1: return L"3D 视图 & 身份证";
        case 2: return L"剖面轮廓 · P/W/R & 台阶高度";
        case 3:
            if (submode == 1) return L"FFT 功率谱密度 (PSD)";
            if (submode == 2) return L"颗粒与孔洞分割统计";
            return L"Abbott-Firestone 承载率曲线";
        case 4: return L"FFT 功率谱密度 (PSD)";
        case 5: return (submode == 1) ? L"孔隙网络与阈值分割" : L"颗粒阈值分割与体积统计";
        case 6: return L"表面坡度分布曲线";
        case 7: return L"方向各向同性玫瑰图";
        case 8: return L"标度敏感分形分析";
        case 9: return L"高度概率分布直方图";
        case 10:
            if (submode == 1) return L"ISO 25178 3D 参数表";
            if (submode == 2) return L"ISO 4287 轮廓参数表";
            if (submode == 3) return L"ISO 25178-2 - 主要表面";
            return L"嵌入式 ISO 计量参数表";
        case 11: return L"独立样品计量身份证 (Identity Card)";
        case 12: return L"当前运算符摘要 (Operators Summary)";
        case 13: return L"ISO 25178 体积功能参数图解 (Vmp/Vmc/Vvc/Vvv)";
        case 14: return L"轴: X / Y / Z 坐标信息";
        case 15: return L"多通道 / 高光谱分析 (X, Y, λ)";
        case 16: return L"真彩光学 & 形貌共定位";
        case 17: return L"多样本批次 SPC 控制图与统计汇总";
        case 18: return L"二维自相关函数 ACF (ISO 25178)";
        case 19: return L"多剖面平行扫描瀑布流 (ISO 5436)";
        case 20: return L"导程与纹理扭曲分析 (Lead / Twist)";
        case 21: return L"ISO 12085 沟纹 Motif 分析 (R / W)";
        case 22: return L"SEMI P47 临界尺寸与沟槽分析 (CD / LER / LWR)";
        case 23: return L"Shell CAD 网格形态偏差比对";
        case 24: return L"MountainsSEM® 多相伪彩显微图像";
        case 25: return L"AFM 力-压入曲线与纳米力学 (SPIP)";
        case 26: return L"纤维直径分布与取向玫瑰图";
        case 27: return L"双轮廓厚度与最小/最大间隙分析";
        case 28: return L"AFM 力阵列纳米力学分布 (Force Volume)";
        case 29: return L"三维多通道层析成像立方体 (XY/XZ/YZ)";
        default: return L"分析研究视图";
        }
    }

    switch (kind) {
    case 0: return L"Pseudo-color View";
    case 1: return L"3D View & Identity Card";
    case 2: return L"Extracted Profile · P/W/R & Step Height";
    case 3:
        if (submode == 1) return L"FFT Power Spectral Density (PSD)";
        if (submode == 2) return L"Particles & Pores Segmentation";
        return L"Abbott-Firestone Bearing Ratio Curve";
    case 4: return L"FFT Power Spectral Density (PSD)";
    case 5: return (submode == 1) ? L"Pore Network & Segmentation" : L"Particle Segmentation & Volume";
    case 6: return L"Surface Slope Distribution";
    case 7: return L"Texture Direction & Isotropy Rose";
    case 8: return L"Scale-Sensitive Fractal Analysis";
    case 9: return L"Height Probability Histogram";
    case 10:
        if (submode == 1) return L"ISO 25178 3D Parameters";
        if (submode == 2) return L"ISO 4287 Profile Parameters";
        if (submode == 3) return L"ISO 25178-2 - Primary Surface";
        return L"Embedded ISO Parameters Table";
    case 11: return L"Sample Identity Card";
    case 12: return L"Operators History Summary";
    case 13: return L"ISO 25178 Volume Parameters (Vmp/Vmc/Vvc/Vvv)";
    case 14: return L"Axes: X / Y / Z Coordinate Info";
    case 15: return L"Multichannel / Hyperspectral (X, Y, λ)";
    case 16: return L"True-Color & Topography Colocalization";
    case 17: return L"Multi-Sample Batch SPC Control Chart";
    case 18: return L"2D Autocorrelation Function ACF (ISO 25178)";
    case 19: return L"Multi-Profile Waterfall (ISO 5436)";
    case 20: return L"Lead & Texture Twist Analysis";
    case 21: return L"ISO 12085 Motif Analysis (R / W)";
    case 22: return L"SEMI P47 Critical Dimensions & Trenches (CD / LER / LWR)";
    case 23: return L"Shell CAD Mesh Form Deviation";
    case 24: return L"MountainsSEM® Multi-Phase Colorized Image";
    case 25: return L"AFM Force-Indentation & Nanomechanics (SPIP)";
    case 26: return L"Fiber Diameter & Orientation Rose";
    case 27: return L"Dual-Profile Thickness & Min/Max Gap";
    case 28: return L"AFM Force Volume Nanomechanical Map";
    case 29: return L"3D Multichannel Tomography Cube (XY/XZ/YZ)";
    default: return L"Analysis Study View";
    }
}

// ============================================================================
// Stage 24 (24C): Complete Canvas, Parameter & Workflow Operator English Tables
// ============================================================================

inline const wchar_t* CanvasTextEn(std::wstring_view zhText) noexcept {
    struct Entry {
        const wchar_t* zh;
        const wchar_t* en;
    };
    static constexpr Entry kCanvas[] = {
        { L"文件路径:", L"File Path:" },
        { L"文件路径", L"File Path" },
        { L"已校平", L"Leveled" },
        { L"> 已校平", L"> Leveled" },
        { L"已校平 (LSPL)", L"Leveled (LSPL)" },
        { L"轴: X / Y / Z 坐标信息", L"Axis: X/Y/Z Coordinate Info" },
        { L"轴: X/Y/Z", L"Axis: X/Y/Z" },
        { L"长度", L"Length" },
        { L"点数", L"Points" },
        { L"间距", L"Spacing" },
        { L"最小", L"Min" },
        { L"最大", L"Max" },
        { L"跨度", L"Span" },
        { L"高度", L"Height" },
        { L"光标", L"Cursor" },
        { L"已提取的轮廓", L"Extracted Profile" },
        { L"频率", L"Frequency" },
        { L"概率", L"Probability" },
        { L"密度", L"Density" },
        { L"材料比率", L"Material Ratio" },
        { L"柱状图与 Abbott 曲线", L"Histogram & Abbott Curve" },
        { L"检验员", L"Operator" },
        { L"操作员", L"Operator" },
        { L"实验室", L"Lab" },
        { L"仪器", L"Instrument" },
        { L"已锁定", L"Locked" },
        { L"未锁定", L"Unlocked" },
        { L"只读", L"Read-Only" },
        { L"主要表面", L"Primary Surface" },
        { L"粗糙度", L"Roughness" },
        { L"波纹度", L"Waviness" },
        { L"平均", L"Mean" },
        { L"均值", L"Mean" },
        { L"中位", L"Median" },
        { L"标准差", L"Std" },
        { L"合格", L"PASS" },
        { L"超差", L"FAIL" },
        { L"质检", L"QC" },
        { L"已钉入 2D 测量批注", L"Pinned 2D ruler callout" },
        { L"公差判定", L"Tolerance" },
        { L"批次合格率", L"Batch Pass Rate" },
        { L"倾斜角", L"Slope" },
        { L"方向角", L"Direction" },
        { L"台阶高度", L"Step Height" },
        { L"· 网格", L"· Wire" },
        { L" · 网格", L" · Wire" },
        { L"光", L"Light" },
        { L"颗粒", L"Particles" },
        { L"孔隙", L"Pores" },
        { L"数量", L"Count" },
        { L"覆盖率", L"Coverage" },
        { L"平均面积", L"Mean Area" },
        { L"总体积", L"Total Volume" },
        { L"坡度", L"Slope" },
        { L"平均倾角", L"Mean Angle" },
        { L"最大倾角", L"Max Angle" },
        { L"各向同性", L"Isotropy" },
        { L"主方向", L"Primary Dir" },
        { L"分形维数", L"Fractal Dim" },
        { L"交叉尺度", L"Crossover" },
        { L"直方图", L"Histogram" },
        { L"高斯拟合", L"Gaussian Fit" },
        { L"身份证", L"Identity Card" },
        { L"运算符摘要", L"Operators History" },
        { L"体积参数", L"Volume Params" },
        { L"高光谱", L"Hyperspectral" },
        { L"波长", L"Wavelength" },
        { L"共定位", L"Colocalization" },
        { L"控制图", L"Control Chart" },
        { L"自相关", L"Autocorrelation" },
        { L"瀑布流", L"Waterfall" },
        { L"导程角", L"Lead Angle" },
        { L"节距", L"Pitch" },
        { L"扭曲", L"Twist" },
        { L"临界尺寸", L"Critical Dimension" },
        { L"侧壁角", L"Sidewall Angle" },
        { L"形态偏差", L"Form Deviation" },
        { L"合格率", L"In-Tolerance" },
        { L"多相伪彩", L"Multi-Phase" },
        { L"加速电压", L"Accelerating Voltage" },
        { L"力-压入曲线", L"Force-Indentation" },
        { L"弹性模量", L"Young's Modulus" },
        { L"粘附力", L"Adhesion Force" },
        { L"纤维直径", L"Fiber Diameter" },
        { L"孔隙率", L"Porosity" },
        { L"厚度", L"Thickness" },
        { L"均匀性", L"Uniformity" },
        { L"力阵列", L"Force Volume" },
        { L"层析成像", L"Tomography" },
        { L"体素", L"Voxels" },
        { L"活跃体积", L"Active Volume" },
        { L"剖面:", L"Profile:" },
        { L"承载率:", L"Abbott:" },
        { L"频谱:", L"PSD:" },
        { L"直方图:", L"Histogram:" },
        { L"力曲线:", L"AFM:" },
        { L"Profile:", L"Profile:" },
        { L"Abbott:", L"Abbott:" },
        { L"PSD:", L"PSD:" },
        { L"Histogram:", L"Histogram:" },
        { L"AFM:", L"AFM:" },
        // Stage 28: Workflow operator/view menus & 8-palette names
        { L"[旁路]", L"[Bypass]" },
        { L"编辑算子参数...", L"Edit Operator Parameters..." },
        { L"启用或旁路此算子", L"Enable / Bypass Operator" },
        { L"启用此算子", L"Enable Operator" },
        { L"旁路此算子", L"Bypass Operator" },
        { L"上移一步 ↑", L"Move Up ↑" },
        { L"下移一步 ↓", L"Move Down ↓" },
        { L"删除此算子", L"Delete Operator" },
        { L"清空全部算子", L"Clear All Operators" },
        { L"保存为 SmartFlow...", L"Save as SmartFlow..." },
        { L"聚焦此视图", L"Focus Study Frame" },
        { L"视图与坐标轴属性...", L"View & Axis Properties..." },
        { L"单框全屏聚焦 [⤢]", L"Toggle Fullscreen Frame [⤢]" },
        { L"克隆此视图", L"Duplicate Study Frame" },
        { L"隐藏或删除视图", L"Hide / Delete Study Frame" },
        { L"AFM Gold (探针金棕)", L"AFM Gold / Bronze" },
        { L"Thermal Iron (热铁红焰)", L"Thermal Iron / Inferno" },
        { L"Turbo (高对比光谱)", L"Turbo Spectrum" },
        { L"Cool-Warm (蓝白红双极)", L"Cool-Warm Diverging" },
        // Stage 30: Contours, HTML Interactive Report & Batch PDF Book
        { L"等高线叠加", L"Contour Lines" },
        { L"2D 等高线叠加", L"2D Contour Overlay" },
        { L"HTML 网页报告", L"HTML Interactive Report" },
        { L"导出 HTML 网页报告...", L"Export Interactive HTML Report..." },
        { L"导出多页批处理 PDF 报告册...", L"Export Batch PDF Book..." },
        { L"批处理 SPC 统计汇总证书", L"Batch SPC Summary Certificate" },
        // Stage 31: 3D View Presets & Reference Profile A/B
        { L"3D 视角预设", L"3D View Presets" },
        { L"标准等轴测 (Isometric)", L"Isometric View" },
        { L"俯视正交 (Top XY)", L"Top View (XY)" },
        { L"正视截面 (Front XZ)", L"Front View (XZ)" },
        { L"侧视截面 (Side YZ)", L"Side View (YZ)" },
        { L"重置 3D 视角与平移", L"Reset 3D View" },
        { L"锁定参考剖面", L"Lock Ref Profile" },
        { L"锁定/清除参考剖面", L"Lock / Clear Ref Profile" },
        { L"清除参考剖面", L"Clear Ref Profile" },
        { L"参考剖面", L"Ref Profile" },
        // Stage 32: 3D Short Labels, 2D X-Y Marginals, Align & Distribute, File Center MRU
        { L"正交", L"Ortho" },
        { L"· 正交", L"· Ortho" },
        { L"线框", L"Wire" },
        { L"正交双截面", L"X-Y Marginals" },
        { L"2D 正交双截面", L"2D X-Y Marginal Profiles" },
        { L"多框对齐与分布", L"Align & Distribute" },
        { L"左对齐", L"Align Left" },
        { L"顶对齐", L"Align Top" },
        { L"等宽等高", L"Match Size" },
        { L"均匀分布", L"Distribute Evenly" },
        { L"内置样本库", L"Built-in Samples" },
        { L"最近打开", L"Recent Files" },
        { L"暂无最近打开记录", L"No recent files yet" },
        // Stage 33: 2D 4x Loupe, Publication Sub-Figures Pack & F1 Quick Guide / Caption Helpers
        { L"局部放大镜", L"2D Loupe" },
        { L"论文单框组图", L"Sub-Figures Pack" },
        { L"导出论文单框组图...", L"Export Publication Sub-Figures..." },
        { L"按住 Alt 悬停或按钮开关 2D 4× 局部放大镜", L"Hold Alt or toggle 2D 4x Loupe" },
        { L"论文单框组图导出 (PNG + 图注)", L"Publication Sub-Figures Export (PNG + Captions)" },
        { L"图注说明", L"Figure Caption" },
        { L"快捷键说明", L"Keyboard Shortcuts" },
        { L"2D 局部放大镜 (4×)", L"2D Local Loupe (4x)" },
        { L"Alt 悬停放大", L"Hold Alt to Magnify" },
        { L"图注文件 (captions.txt / captions.md)", L"Caption Files (captions.txt / captions.md)" },
        { L"子图", L"Sub-Figure" },
        { L"比例尺", L"Scale Bar" },
        { L"处理流程", L"Processing Pipeline" },
        { L"表面参数摘要", L"Surface Parameters Summary" },
        // Stage 34: 3D Solid Cutaway, Nanometer Unit & Undo/Redo History
        { L"3D 剖切截面", L"3D Cutaway" },
        { L"· 剖切", L"· Cutaway" },
        { L"纳米单位 (nm)", L"Nanometer (nm)" },
        { L"撤销/重做历史", L"Undo/Redo History" },
        { L"撤销至:", L"Undo to:" },
        { L"重做至:", L"Redo to:" },
        { L"历史 ▾", L"History ▾" },
        // Stage 35: Live 2D ROI Quick-Stats, Immersive F11 & Custom Palette INI
        { L"微区实时统计框", L"Live ROI Quick-Stats" },
        { L"将当前微区提取为新算子", L"Extract ROI to Workflow" },
        { L"提取微区算子", L"Extract ROI" },
        { L"沉浸大画布 (F11)", L"Immersive Canvas (F11)" },
        { L"保存为自定义色板", L"Save Custom Palette" },
        { L"载入自定义色板", L"Load Custom Palette" },
        { L"微区实时统计", L"ROI Quick-Stats" },
        { L"均值差", L"Mean ΔZ" },
    };

    const std::wstring trimmed = detail::TrimW(zhText);
    for (const auto& e : kCanvas) {
        if (trimmed == e.zh) return e.en;
    }
    return nullptr;
}

inline std::wstring CanvasTr(std::wstring_view zhText) {
    if (!IsEnglish()) return std::wstring(zhText);
    const wchar_t* en = CanvasTextEn(zhText);
    return en ? std::wstring(en) : std::wstring(zhText);
}

inline std::wstring FormatLightBadge(int angleDeg, bool en = IsEnglish()) {
    wchar_t buf[32]{};
    if (en) {
        std::swprintf(buf, 32, L"Light %d°", angleDeg);
    } else {
        std::swprintf(buf, 32, L"光 %d°", angleDeg);
    }
    return buf;
}

inline const wchar_t* ChartHoverPrefix(int kind, bool en = IsEnglish()) noexcept {
    switch (kind) {
    case 2:  return en ? L"Profile:"   : L"剖面:";
    case 3:  return en ? L"Abbott:"    : L"承载率:";
    case 4:  return en ? L"PSD:"       : L"频谱:";
    case 9:  return en ? L"Histogram:" : L"直方图:";
    case 25: return en ? L"AFM:"       : L"力曲线:";
    default: return en ? L"Cursor:"    : L"光标:";
    }
}

inline const wchar_t* KindStudyUiEn(int kind, int submode = 0) noexcept {
    return StudyFrameTitle(kind, submode, true);
}

inline const wchar_t* DialogUiEn(std::wstring_view zhText) noexcept {
    struct Entry {
        const wchar_t* zh;
        const wchar_t* en;
    };
    static constexpr Entry kDlg[] = {
        // Common standard buttons & prompts
        { L"确定", L"OK" },
        { L"应用", L"Apply" },
        { L"取消", L"Cancel" },
        { L"关闭", L"Close" },
        { L"浏览...", L"Browse..." },
        { L"导出 CSV...", L"Export CSV..." },
        { L"重置", L"Reset" },
        { L"恢复默认", L"Reset Defaults" },
        { L"是", L"Yes" },
        { L"否", L"No" },
        { L"保存", L"Save" },
        { L"打开", L"Open" },
        { L"新建", L"New" },
        { L"删除", L"Delete" },
        { L"刷新", L"Refresh" },
        { L"预览对比", L"Live Preview" },
        { L"原始表面", L"Original" },
        { L"处理后", L"Processed" },
        { L"选中样本路径:", L"Selected Sample Path:" },
        // Results Manager Context Menu & Clipboard Status
        { L"复制当前参数", L"Copy Selected Parameter" },
        { L"复制全部参数表 (TSV)", L"Copy Full Table (TSV)" },
        { L"已复制参数", L"Copied parameter" },
        { L"已复制全部参数表到剪贴板", L"Copied full results table to clipboard" },
        // ProductConfig UI
        { L"选择产品", L"Choose Product" },
        { L"可选模块", L"Optional Modules" },
        { L"所有模块", L"All Modules" },
        { L"启动时显示该对话框", L"Show this dialog on startup" },
        { L"启动软件", L"Launch" },
        { L"描述", L"Description" },
        { L"轮廓术 (2D)", L"Profilometry (2D)" },
        { L"表面地形 (3D)", L"Surface Topography (3D)" },
        { L"扫描电子显微镜", L"Scanning Electron Microscopy" },
        { L"扫描探针显微镜", L"Scanning Probe Microscopy" },
        { L"光谱", L"Spectroscopy" },
        { L"光学显微镜", L"Optical Microscopy" },
        { L"多仪器", L"Multi-Instrument" },
        { L"Shell CAD Compare (模块)", L"Shell CAD Compare (Module)" },
        { L"Lead Analysis (Twist) (模块)", L"Lead Analysis (Twist) (Module)" },
        { L"Scale-Sensitive Analysis (模块)", L"Scale-Sensitive Analysis (Module)" },
        { L"Critical Dimensions & Trenches (模块)", L"Critical Dimensions / Trenches (Module)" },
        // Stage 27: File Explorer, Page Viewer & Nudge status prompt
        { L"切换目录...", L"Folder..." },
        { L"默认样本", L"Default" },
        { L"加载此样本", L"Open Sample" },
        { L"切换工作区目录...", L"Switch Workspace Folder..." },
        { L"重置为自带样本库", L"Reset to Built-in Samples" },
        { L"在资源管理器中定位文件", L"Show in Explorer" },
        { L"查看文件信息", L"File Info..." },
        { L"克隆", L"Clone" },
        { L"新增空白页", L"Add Blank Page" },
        { L"克隆此页", L"Clone Page" },
        { L"上移此页", L"Move Page Up" },
        { L"下移此页", L"Move Page Down" },
        { L"删除此页", L"Delete Page" },
        { L"已微调框架位置", L"Nudged frame position" },
        // Stage 28: Workflow operator/view menus & 8-palette names
        { L"[旁路]", L"[Bypass]" },
        { L"编辑算子参数...", L"Edit Operator Parameters..." },
        { L"启用或旁路此算子", L"Enable / Bypass Operator" },
        { L"启用此算子", L"Enable Operator" },
        { L"旁路此算子", L"Bypass Operator" },
        { L"上移一步 ↑", L"Move Up ↑" },
        { L"下移一步 ↓", L"Move Down ↓" },
        { L"删除此算子", L"Delete Operator" },
        { L"清空全部算子", L"Clear All Operators" },
        { L"保存为 SmartFlow...", L"Save as SmartFlow..." },
        { L"聚焦此视图", L"Focus Study Frame" },
        { L"视图与坐标轴属性...", L"View & Axis Properties..." },
        { L"单框全屏聚焦 [⤢]", L"Toggle Fullscreen Frame [⤢]" },
        { L"克隆此视图", L"Duplicate Study Frame" },
        { L"隐藏或删除视图", L"Hide / Delete Study Frame" },
        { L"AFM Gold (探针金棕)", L"AFM Gold / Bronze" },
        { L"Thermal Iron (热铁红焰)", L"Thermal Iron / Inferno" },
        { L"Turbo (高对比光谱)", L"Turbo Spectrum" },
        { L"Cool-Warm (蓝白红双极)", L"Cool-Warm Diverging" },
        // Stage 29: 29C/29D QC & 2D ruler callout
        { L"合格", L"PASS" },
        { L"超差", L"FAIL" },
        { L"质检", L"QC" },
        { L"已钉入 2D 测量批注", L"Pinned 2D ruler callout" },
        { L"公差判定", L"Tolerance" },
        { L"批次合格率", L"Batch Pass Rate" },
        // Stage 30: Contours, HTML Interactive Report & Batch PDF Book
        { L"等高线叠加", L"Contour Lines" },
        { L"2D 等高线叠加", L"2D Contour Overlay" },
        { L"HTML 网页报告", L"HTML Interactive Report" },
        { L"导出 HTML 网页报告...", L"Export Interactive HTML Report..." },
        { L"导出多页批处理 PDF 报告册...", L"Export Batch PDF Book..." },
        { L"批处理 SPC 统计汇总证书", L"Batch SPC Summary Certificate" },
        // Stage 31: 3D View Presets & Reference Profile A/B
        { L"3D 视角预设", L"3D View Presets" },
        { L"标准等轴测 (Isometric)", L"Isometric View" },
        { L"俯视正交 (Top XY)", L"Top View (XY)" },
        { L"正视截面 (Front XZ)", L"Front View (XZ)" },
        { L"侧视截面 (Side YZ)", L"Side View (YZ)" },
        { L"重置 3D 视角与平移", L"Reset 3D View" },
        { L"锁定参考剖面", L"Lock Ref Profile" },
        { L"锁定/清除参考剖面", L"Lock / Clear Ref Profile" },
        { L"清除参考剖面", L"Clear Ref Profile" },
        { L"参考剖面", L"Ref Profile" },
        // Stage 32: 3D Short Labels, 2D X-Y Marginals, Align & Distribute, File Center MRU
        { L"正交", L"Ortho" },
        { L"· 正交", L"· Ortho" },
        { L"线框", L"Wire" },
        { L"正交双截面", L"X-Y Marginals" },
        { L"2D 正交双截面", L"2D X-Y Marginal Profiles" },
        { L"多框对齐与分布", L"Align & Distribute" },
        { L"左对齐", L"Align Left" },
        { L"顶对齐", L"Align Top" },
        { L"等宽等高", L"Match Size" },
        { L"均匀分布", L"Distribute Evenly" },
        { L"内置样本库", L"Built-in Samples" },
        { L"最近打开", L"Recent Files" },
        { L"暂无最近打开记录", L"No recent files yet" },
        // Stage 33: 2D 4x Loupe, Publication Sub-Figures Pack & F1 Quick Guide / Caption Helpers
        { L"局部放大镜", L"2D Loupe" },
        { L"论文单框组图", L"Sub-Figures Pack" },
        { L"导出论文单框组图...", L"Export Publication Sub-Figures..." },
        { L"按住 Alt 悬停或按钮开关 2D 4× 局部放大镜", L"Hold Alt or toggle 2D 4x Loupe" },
        { L"论文单框组图导出 (PNG + 图注)", L"Publication Sub-Figures Export (PNG + Captions)" },
        { L"图注说明", L"Figure Caption" },
        { L"快捷键说明", L"Keyboard Shortcuts" },
        { L"2D 局部放大镜 (4×)", L"2D Local Loupe (4x)" },
        { L"Alt 悬停放大", L"Hold Alt to Magnify" },
        { L"图注文件 (captions.txt / captions.md)", L"Caption Files (captions.txt / captions.md)" },
        { L"子图", L"Sub-Figure" },
        { L"比例尺", L"Scale Bar" },
        { L"处理流程", L"Processing Pipeline" },
        { L"表面参数摘要", L"Surface Parameters Summary" },
        // Stage 34: 3D Solid Cutaway, Nanometer Unit & Undo/Redo History
        { L"3D 剖切截面", L"3D Cutaway" },
        { L"· 剖切", L"· Cutaway" },
        { L"纳米单位 (nm)", L"Nanometer (nm)" },
        { L"撤销/重做历史", L"Undo/Redo History" },
        { L"撤销至:", L"Undo to:" },
        { L"重做至:", L"Redo to:" },
        { L"历史 ▾", L"History ▾" },
        // Stage 35: Live 2D ROI Quick-Stats, Immersive F11 & Custom Palette INI
        { L"微区实时统计框", L"Live ROI Quick-Stats" },
        { L"将当前微区提取为新算子", L"Extract ROI to Workflow" },
        { L"提取微区算子", L"Extract ROI" },
        { L"沉浸大画布 (F11)", L"Immersive Canvas (F11)" },
        { L"保存为自定义色板", L"Save Custom Palette" },
        { L"载入自定义色板", L"Load Custom Palette" },
        { L"微区实时统计", L"ROI Quick-Stats" },
        { L"均值差", L"Mean ΔZ" },
        // Backstage & All 49 Modal Dialog Titles
        { L"文件总览 (Backstage)", L"File Overview (Backstage)" },
        { L"文件中心 — MountainsLab® Premium 11 便携专业版", L"File Center — MountainsLab® Premium 11 Portable" },
        { L"欢迎使用 MountainsLab® Premium 11 便携专业版 (VS2022 x64 Release 无锁版)", L"Welcome to MountainsLab® Premium 11 Portable (Lock-Free)" },
        { L"MountainsLab® Premium 11 便携专业版 — 本地引擎与模块状态", L"MountainsLab® Premium 11 Portable — Engine & Module Status" },
        { L"MountainsLab® Premium 11 便携专业版 — 快速入门与全套速查", L"MountainsLab® Premium 11 Portable — Quick Start & Reference" },
        { L"新建分析文档", L"New Analysis Document" },
        { L"最近表面样本", L"Recent Surface Samples" },
        { L"行业报告模板", L"Industry Report Templates" },
        { L"校平设置", L"Leveling Settings" },
        { L"校平（表面）", L"Leveling (Surface)" },
        { L"去除形状", L"Form Removal" },
        { L"去除形状（表面）", L"Form Removal (Surface)" },
        { L"ISO 滤波设置", L"ISO Filter Settings" },
        { L"阈值裁剪", L"Thresholding" },
        { L"阈值处理（表面）", L"Thresholding (Surface)" },
        { L"去除离群点与局部毛刺 (实时对比预览)", L"Remove Outliers & Spikes (Live Preview)" },
        { L"剔除异常点", L"Remove Outliers" },
        { L"调整 Z 偏移", L"Z Scale & Offset" },
        { L"颗粒与孔洞分割分析", L"Particle & Pore Analysis" },
        { L"视图属性", L"View Properties" },
        { L"视图与轴属性", L"View & Axis Properties" },
        { L"X/Y/Z 轴的设置", L"View & Axis Properties" },
        { L"编辑标签", L"Edit Annotation" },
        { L"定义公差限制", L"Tolerance Calculator" },
        { L"公差计算器", L"Tolerance Calculator" },
        { L"单个结果计算器", L"Result Calculator" },
        { L"重新命名当前案例", L"Rename Studiable" },
        { L"案例属性", L"Studiable Properties" },
        { L"缩放", L"Zoom" },
        { L"页面设置", L"Page Setup" },
        { L"页面大小选择", L"Page Setup" },
        { L"重采样", L"Resample" },
        { L"提取区域", L"Extract ROI" },
        { L"提取子区域", L"Extract ROI" },
        { L"尖端反褶积", L"Tip Deconvolution" },
        { L"形态滤波", L"Morphological Filter" },
        { L"表面带通滤波", L"Bandpass Filter" },
        { L"数学运算与表面变换", L"Math Operation & Transform" },
        { L"表面拼接", L"Stitching" },
        { L"多通道高光谱分析", L"Hyperspectral" },
        { L"共定位配准", L"Colocalization" },
        { L"表面差值分析", L"Surface Subtract" },
        { L"多样本批量统计与 SPC 控制图", L"Batch Process & SPC Control Chart" },
        { L"编辑表面缺陷掩膜 (Mask Editor)", L"Mask Editor" },
        { L"多文件拖放批量处理", L"Multi-File Drop Batch Action" },
        { L"行业标准报告模板画廊 & .m11tpl 管理", L"Template Gallery & .m11tpl Manager" },
        { L"定制化报告页眉 / 页脚与实验室标识", L"Report Header Setup" },
        { L"ISO 12085 轮廓图形参数法 (Motif R/W) 分析", L"ISO 12085 Motif Analysis (R/W)" },
        { L"SEMI P47 半导体临界尺寸与沟槽分析 (CD / LER / LWR)", L"CD / Trench (SEMI P47)" },
        { L"Shell CAD 自由曲面网格形态偏差比对 (6-DOF ICP / GD&T)", L"Shell CAD Compare" },
        { L"SEM 四象限背散射光度立体 3D 重建 (MountainsSEM®)", L"SEM 3D Recon" },
        { L"MountainsSEM® 显微图像多相伪彩着色配置", L"SEM Colorize" },
        { L"MountainsSPIP® AFM 力曲线纳米力学压痕分析 (Hertz / DMT / Sneddon)", L"AFM Force Curve" },
        { L"MountainsSPIP® 纤维直径分布与极坐标取向分析", L"Fiber Analysis" },
        { L"薄板 / 涂覆层双轮廓厚度分布分析 (Thickness Study)", L"Thickness Analysis" },
        { L"AFM 力学阵列映射分析 (Force Volume Mapping)", L"Force Volume" },
        { L"多通道 3D 层析成像立方体切片与元素合成 (Tomography Cube)", L"Tomography Cube" },
        { L"SmartFlow 智能批处理流程管理器", L"SmartFlow Manager" },
        { L"全局算子默认参数与渲染首选项", L"Global Operator Preferences" },
        { L"7 大学科计量示例数据浏览器 (Examples Browser)", L"Examples Browser" },
        { L"便携版架构与模块化能力信息", L"Standalone Architecture & Capabilities" },
        { L"空间卷积核滤波 (Spatial Filter & XML Kernel)", L"Spatial Filter" },
        { L"2D FFT 频谱掩膜交互滤波 (Frequency Spectrum Filter)", L"FFT Spectrum Filter" },
        { L"3D 相机轨迹动画与循环 GIF 导出 (.trj)", L"3D Trajectory GIF" },
        { L"双轮廓厚度分析", L"Thickness Analysis" },
        { L"AFM 力阵列分析", L"Force Volume" },
        { L"3D 层析成像立方体", L"Tomography Cube" },
        { L"快速指南", L"Quick Guide" },
        { L"关于 MountainsLab®", L"About MountainsLab®" },
        { L"关于 MountainsLab® Premium 11 便携专业版", L"About MountainsLab® Premium 11 Portable" },
        { L"本地计算引擎状态", L"Compute Engine Diagnostics" },
    };

    const std::wstring trimmed = detail::TrimW(zhText);
    for (const auto& e : kDlg) {
        if (trimmed == e.zh) return e.en;
    }
    return nullptr;
}

inline std::wstring DialogTr(std::wstring_view zhText) {
    if (!IsEnglish()) return std::wstring(zhText);
    const wchar_t* en = DialogUiEn(zhText);
    return en ? std::wstring(en) : std::wstring(zhText);
}

inline const wchar_t* ProductConfigUiEn(std::wstring_view zhText) noexcept {
    return DialogUiEn(zhText);
}

inline std::wstring FormatPageOfPages(int pageNum1Based, int totalPages, bool en = IsEnglish()) {
    wchar_t buf[64]{};
    if (en) {
        std::swprintf(buf, 64, L"Page %d of %d", pageNum1Based, totalPages);
    } else {
        std::swprintf(buf, 64, L"第 %d 页 共 %d 页", pageNum1Based, totalPages);
    }
    return buf;
}

inline const wchar_t* ResultsParamNameEn(std::wstring_view key) noexcept {
    struct Entry {
        const wchar_t* k;
        const wchar_t* en;
    };
    static constexpr Entry kNames[] = {
        // ISO 25178 (21 areal)
        { L"Sa",       L"Arithmetical mean height" },
        { L"Sq",       L"Root mean square height" },
        { L"Sz",       L"Maximum height" },
        { L"Sp",       L"Maximum peak height" },
        { L"Sv",       L"Maximum pit depth" },
        { L"Ssk",      L"Skewness" },
        { L"Sku",      L"Kurtosis" },
        { L"Sdq",      L"Root mean square gradient" },
        { L"Sdr",      L"Developed interfacial area ratio" },
        { L"Sk",       L"Core roughness depth" },
        { L"Spk",      L"Reduced peak height" },
        { L"Svk",      L"Reduced dale depth" },
        { L"Sr1",      L"Upper material ratio" },
        { L"Sr2",      L"Lower material ratio" },
        { L"Smr_c1",   L"Areal material ratio (c=1xSq)" },
        { L"Smc_mr50", L"Inverse areal material ratio (50%)" },
        { L"Sxp",      L"Peak extreme height" },
        { L"Vmp",      L"Peak material volume" },
        { L"Vmc",      L"Core material volume" },
        { L"Vvc",      L"Core void volume" },
        { L"Vvv",      L"Pit void volume" },
        // ISO 4287 / 13565-2 (15 profile)
        { L"Ra",       L"Profile arithmetical mean deviation" },
        { L"Rq",       L"Profile RMS deviation" },
        { L"Rz",       L"Maximum height of profile" },
        { L"Rp",       L"Maximum profile peak height" },
        { L"Rv",       L"Maximum profile valley depth" },
        { L"Rt",       L"Total height of profile" },
        { L"Rsk",      L"Profile skewness" },
        { L"Rku",      L"Profile kurtosis" },
        { L"Rdq",      L"Profile RMS slope" },
        { L"RSm",      L"Mean width of profile elements" },
        { L"Rk",       L"Profile core roughness depth" },
        { L"Rpk",      L"Profile reduced peak height" },
        { L"Rvk",      L"Profile reduced valley depth" },
        { L"Mr1",      L"Upper material ratio limit" },
        { L"Mr2",      L"Lower material ratio limit" },
        // Spatial & Hybrid (5 extra)
        { L"Sal",      L"Auto-correlation length" },
        { L"Str",      L"Texture aspect ratio" },
        { L"Std",      L"Texture direction" },
        { L"Spd_loc",  L"Local peak density" },
        // ISO 25178-2 Watershed Features (9)
        { L"Spd",      L"Density of peaks" },
        { L"Spc",      L"Arithmetic mean peak curvature" },
        { L"S10z",     L"Ten-point height" },
        { L"S5p",      L"Five-point peak height" },
        { L"S5v",      L"Five-point pit height" },
        { L"Sda",      L"Mean dale area" },
        { L"Sha",      L"Mean hill area" },
        { L"Sdv",      L"Mean dale volume" },
        { L"Shv",      L"Mean hill volume" },
        // SEMI P47 CD & Trenches (8)
        { L"Mid_CD",   L"Mid Critical Dimension (50%)" },
        { L"Top_CD",   L"Top Critical Dimension" },
        { L"Bot_CD",   L"Bottom Critical Dimension" },
        { L"Pitch",    L"Grating Pitch" },
        { L"Trench_H", L"Trench / Step Height" },
        { L"SWA_Mean", L"Mean Sidewall Angle" },
        { L"LER_3s",   L"Line Edge Roughness (3sigma)" },
        { L"LWR_3s",   L"Line Width Roughness (3sigma)" },
        // Shell CAD (6)
        { L"In_Tol",   L"In-Tolerance Ratio" },
        { L"CAD_RMS",  L"RMS Form Deviation" },
        { L"CAD_MaxP", L"Max Positive Deviation" },
        { L"CAD_MaxN", L"Max Negative Deviation" },
        { L"CAD_Mean", L"Mean Signed Deviation" },
        { L"CAD_Tol",  L"Tolerance Limit" },
        // AFM Force Curve (7)
        { L"E_Mod",    L"Young's Modulus E" },
        { L"F_Adh",    L"Adhesion Force F_adh" },
        { L"Stiff",    L"Contact Stiffness S" },
        { L"W_Diss",   L"Dissipation Energy W_diss" },
        { L"Z0",       L"Contact Point z0" },
        { L"Delta_Max",L"Max Indentation delta_max" },
        { L"Fit_R2",   L"Goodness of Fit R2" },
        // Fiber Analysis (7)
        { L"Fib_MeanD",  L"Mean Fiber Diameter" },
        { L"Fib_MedD",   L"Median Fiber Diameter" },
        { L"Fib_StdD",   L"Fiber Diameter Std" },
        { L"Fib_Theta0", L"Dominant Orientation theta0" },
        { L"Fib_OrderS", L"Orientation Order Param S" },
        { L"Fib_Len",    L"Total Fiber Length" },
        { L"Fib_Poros",  L"Porosity" },
        // Thickness (6)
        { L"T_Mean",   L"Mean Thickness" },
        { L"T_Min",    L"Minimum Thickness" },
        { L"T_Max",    L"Maximum Thickness" },
        { L"T_Std",    L"Thickness Std Dev" },
        { L"T_Range",  L"Thickness Range" },
        { L"T_Unif",   L"Thickness Uniformity" },
        // Force Volume (6)
        { L"FV_MeanE",    L"Mean Young's Modulus" },
        { L"FV_MedE",     L"Median Young's Modulus" },
        { L"FV_P10E",     L"P10 Young's Modulus" },
        { L"FV_P90E",     L"P90 Young's Modulus" },
        { L"FV_MeanFadh", L"Mean Adhesion Force" },
        { L"FV_SelE",     L"Selected Pixel Modulus" },
        // Tomography (6)
        { L"Tomo_Nx",     L"X Voxel Grid" },
        { L"Tomo_Ny",     L"Y Voxel Grid" },
        { L"Tomo_Nz",     L"Z Slice Count" },
        { L"Tomo_Ch",     L"Channel Count" },
        { L"Tomo_MeanI",  L"Mean Voxel Intensity" },
        { L"Tomo_ActVol", L"Active Volume Fraction" },
    };

    const std::wstring trimmed = detail::TrimW(key);
    for (const auto& e : kNames) {
        if (trimmed == e.k) return e.en;
    }
    return nullptr;
}

inline const wchar_t* ResultsParamDescEn(std::wstring_view symbolOrZh) noexcept {
    if (const wchar_t* direct = ResultsParamNameEn(symbolOrZh)) {
        return direct;
    }
    struct ZhEntry {
        const wchar_t* zh;
        const wchar_t* en;
    };
    static constexpr ZhEntry kZhMap[] = {
        { L"算术平均高度", L"Arithmetical mean height" },
        { L"均方根高度", L"Root mean square height" },
        { L"最大高度", L"Maximum height (Sp + Sv)" },
        { L"最大峰高", L"Maximum peak height" },
        { L"最大谷深", L"Maximum pit depth" },
        { L"偏斜度", L"Skewness" },
        { L"峭度", L"Kurtosis" },
        { L"均方根斜率", L"Root mean square gradient" },
        { L"界面扩展面积比", L"Developed interfacial area ratio" },
        { L"核心粗糙度深度", L"Core roughness depth" },
        { L"约化峰高", L"Reduced peak height" },
        { L"约化谷深", L"Reduced dale depth" },
        { L"上部材料比", L"Material ratio 1 (peaks)" },
        { L"下部材料比", L"Material ratio 2 (valleys)" },
        { L"材料比率(1×Sq)", L"Areal material ratio at c = 1xSq" },
        { L"反承载率高度(50%)", L"Inverse areal material ratio (p=50%)" },
        { L"峰极值高度", L"Peak extreme height (2.5%-50%)" },
        { L"峰材料体积", L"Peak material volume (p=10%)" },
        { L"核心材料体积", L"Core material volume (10%-80%)" },
        { L"核心空隙体积", L"Core void volume (10%-80%)" },
        { L"谷空隙体积", L"Pit void volume (q=80%)" },
        { L"轮廓算术平均偏差", L"Profile arithmetical mean deviation" },
        { L"轮廓均方根偏差", L"Profile RMS deviation" },
        { L"轮廓最大高度", L"Maximum height of profile (5 segs)" },
        { L"轮廓最大峰高", L"Maximum profile peak height" },
        { L"轮廓最大谷深", L"Maximum profile valley depth" },
        { L"轮廓总高度", L"Total height of profile" },
        { L"轮廓偏斜度", L"Profile skewness" },
        { L"轮廓峭度", L"Profile kurtosis" },
        { L"轮廓均方根斜率", L"Profile RMS slope" },
        { L"轮廓单元平均宽度", L"Mean width of profile elements" },
        { L"轮廓核心深度", L"Profile core roughness depth" },
        { L"轮廓约化峰高", L"Profile reduced peak height" },
        { L"轮廓约化谷深", L"Profile reduced valley depth" },
        { L"上部材料比率", L"Upper material ratio limit" },
        { L"下部材料比率", L"Lower material ratio limit" },
        { L"自相关长度", L"Auto-correlation length" },
        { L"纹理长宽比", L"Texture aspect ratio" },
        { L"纹理方向角", L"Texture direction" },
        { L"峰点密度", L"Density of peaks" },
        { L"平均峰曲率", L"Arithmetic mean peak curvature" },
        { L"十点特征高度", L"Ten-point height" },
        { L"五峰高度", L"Five-point peak height" },
        { L"五谷深度", L"Five-point pit height" },
        { L"平均封闭谷面积", L"Mean closed dale area" },
        { L"平均封闭山丘面积", L"Mean closed hill area" },
        { L"平均谷体积", L"Mean dale volume" },
        { L"平均丘体积", L"Mean hill volume" },
    };

    const std::wstring trimmed = detail::TrimW(symbolOrZh);
    for (const auto& e : kZhMap) {
        if (trimmed == e.zh) return e.en;
    }
    return nullptr;
}

inline std::wstring WorkflowOpEn(std::string_view op_id, std::wstring_view fallback_zh) {
    if (!IsEnglish()) return std::wstring(fallback_zh);

    struct OpEntry {
        const char* id;
        const wchar_t* en;
    };
    static constexpr OpEntry kOps[] = {
        { "level_plane",           L"Plane Leveling (LSPL)" },
        { "level_mzpl",            L"Min-Zone Plane Leveling (MZPL)" },
        { "level_3pt",             L"3-Point Leveling" },
        { "level_tlspl",           L"Total Least-Squares Leveling (TLSPL)" },
        { "level_row",             L"Line-by-Line Leveling (LSLI)" },
        { "level_mean",            L"Subtract Mean" },
        { "form_poly2",            L"Poly2 Form Removal" },
        { "form_poly3",            L"Poly3 Form Removal" },
        { "form_sphere",           L"Sphere Form Removal" },
        { "form_cylinder",         L"Cylinder Form Removal" },
        { "form_cone",             L"Cone Form Removal" },
        { "form_asphere",          L"Asphere Form Removal" },
        { "fill_nmp",              L"Fill Non-Measured Points (NMP)" },
        { "threshold",             L"Threshold Clipping" },
        { "outliers_remove",       L"Remove Outliers" },
        { "remove_outliers",       L"Remove Outliers" },
        { "spatial_gaussian",      L"Gaussian Smooth (3x3)" },
        { "spatial_gaussian_3x3",  L"Gaussian Smooth (3x3)" },
        { "spatial_gaussian_5x5",  L"Gaussian Smooth (5x5)" },
        { "spatial_median",        L"Median Filter (3x3)" },
        { "spatial_mexican_hat",   L"Mexican Hat (7x7)" },
        { "spatial_mexican_hat_13",L"Mexican Hat (13x13)" },
        { "spatial_custom_kernel", L"Custom Spatial Kernel" },
        { "fft_spectrum_filter",   L"2D FFT Spectrum Filter" },
        { "iso_gaussian_r",        L"ISO 16610 Gaussian Roughness" },
        { "iso_gaussian_w",        L"ISO 16610 Gaussian Waviness" },
        { "iso_robust_gaussian_r", L"Robust Gaussian Roughness" },
        { "iso_robust_gaussian_w", L"Robust Gaussian Waviness" },
        { "iso_spline_r",          L"Cubic Spline Roughness" },
        { "iso_spline_w",          L"Cubic Spline Waviness" },
        { "fft_lowpass",           L"FFT Low-Pass Filter" },
        { "bandpass",              L"Bandpass Filter Bank" },
        { "bandpass_iso",          L"ISO Bandpass Filter" },
        { "morph_filter",          L"Morphological Filter" },
        { "morph_open",            L"Morphological Opening" },
        { "morph_close",           L"Morphological Closing" },
        { "tip_deconv",            L"Tip Deconvolution" },
        { "invert_z",              L"Invert Z-Axis" },
        { "z_scale_offset",        L"Z Scale / Offset" },
        { "rotate_90",             L"Rotate 90° CW" },
        { "rot90",                 L"Rotate 90° CW" },
        { "rot270",                L"Rotate 90° CCW" },
        { "rotate_ccw90",          L"Rotate 90° CCW" },
        { "flip_x",                L"Flip Horizontal" },
        { "flip_y",                L"Flip Vertical" },
        { "resample_half",         L"Resample Grid (1/2)" },
        { "resample",              L"Resample Grid" },
        { "extract_roi",           L"Extract Sub-Region" },
        { "math_sq",               L"Math (Z²)" },
        { "math_diff",             L"Subtract Layer (A - B)" },
        { "math_transform",        L"Math Transform" },
        { "stitch_surface",        L"Surface Stitching" },
        { "surface_subtract",      L"Surface Subtraction" },
        { "edit_mask",             L"Edit Mask" },
    };

    for (const auto& e : kOps) {
        if (op_id == e.id) {
            // Preserve optional parenthesized numeric parameter suffix like " (80.0 µm)"
            const size_t openParen = fallback_zh.rfind(L" (");
            if (openParen != std::wstring_view::npos && fallback_zh.back() == L')') {
                std::wstring_view suffix = fallback_zh.substr(openParen);
                if (suffix.find(L"µm") != std::wstring_view::npos ||
                    suffix.find(L"px") != std::wstring_view::npos ||
                    suffix.find(L"%") != std::wstring_view::npos ||
                    (suffix.size() >= 4 && std::iswdigit(suffix[2]))) {
                    return std::wstring(e.en) + std::wstring(suffix);
                }
            }
            return std::wstring(e.en);
        }
    }
    return std::wstring(fallback_zh);
}

// ============================================================================
// Stage 29 Wave 1 (29B): Status Bar 100% English Translation Helper
// ============================================================================

namespace detail {

inline bool IsCjkCharW(wchar_t ch) noexcept {
    return (ch >= 0x4E00 && ch <= 0x9FFF) ||
           (ch >= 0x3400 && ch <= 0x4DBF) ||
           (ch >= 0x3000 && ch <= 0x303F) ||
           (ch >= 0xFF00 && ch <= 0xFFEF);
}

inline bool ContainsCjkW(std::wstring_view s) noexcept {
    for (wchar_t ch : s) {
        if (IsCjkCharW(ch)) return true;
    }
    return false;
}

inline std::wstring NormalizePunctW(std::wstring_view s) {
    std::wstring out;
    out.reserve(s.size());
    for (wchar_t ch : s) {
        if (ch == L'：') {
            out.push_back(L':');
        } else if (ch == L'（') {
            out.push_back(L'(');
        } else if (ch == L'）') {
            out.push_back(L')');
        } else if (ch == L'，') {
            out.push_back(L',');
        } else {
            out.push_back(ch);
        }
    }
    return out;
}

inline void ReplaceAllW(std::wstring& s, std::wstring_view from, std::wstring_view to) {
    if (from.empty()) return;
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::wstring::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
}

inline std::wstring CollapseSpacesW(std::wstring_view s) {
    std::wstring out;
    out.reserve(s.size());
    bool prevSpace = false;
    for (wchar_t ch : s) {
        const bool isSp = (ch == L' ' || ch == L'\t');
        if (isSp) {
            if (!out.empty() && !prevSpace) out.push_back(L' ');
            prevSpace = true;
        } else {
            out.push_back(ch);
            prevSpace = false;
        }
    }
    while (!out.empty() && out.back() == L' ') out.pop_back();
    return out;
}

inline std::wstring StripUnmappedCjkSegments(std::wstring_view s) {
    std::wstring out;
    out.reserve(s.size());
    bool prevSpace = false;
    for (wchar_t ch : s) {
        if (IsCjkCharW(ch)) {
            if (!out.empty() && !prevSpace) {
                out.push_back(L' ');
                prevSpace = true;
            }
            continue;
        }
        out.push_back(ch);
        prevSpace = (ch == L' ');
    }
    out = CollapseSpacesW(out);
    while (!out.empty() && (out.back() == L':' || out.back() == L'-' || out.back() == L' ')) {
        out.pop_back();
    }
    return detail::TrimW(out);
}

} // namespace detail

inline std::wstring TranslateStatusTip(const std::wstring& tip) {
    if (!IsEnglish()) return tip;

    const std::wstring trimmed = detail::TrimW(detail::NormalizePunctW(tip));
    if (trimmed.empty()) return {};

    // 1. Exact phrase table (Stage 29B + common status messages)
    struct ExactEntry {
        const wchar_t* zh;
        const wchar_t* en;
    };
    static constexpr ExactEntry kExact[] = {
        { L"就绪", L"Ready" },
        { L"已切换至四视图模板", L"Switched to 4-View layout" },
        { L"已切换至双视图对比模板", L"Switched to 2-View compare layout" },
        { L"已切换至单视图文档模板", L"Switched to Single-View layout" },
        { L"已切换至浅色办公主题", L"Switched to Light theme" },
        { L"已切换至深色专业主题", L"Switched to Dark theme" },
        { L"已微调框架位置", L"Nudged frame position" },
        { L"已开启单图框全画布聚焦 (按 ESC 还原)", L"Fullscreen frame active (Press ESC to restore)" },
        { L"已退出单图框全画布聚焦", L"Exited fullscreen frame" },
        { L"已钉入 2D 测量批注", L"Pinned 2D ruler callout" },
        { L"已复制参数", L"Copied parameter" },
        { L"已复制全部参数表到剪贴板", L"Copied full results table to clipboard" },
        { L"已重置为自带样本库", L"Reset to built-in samples" },
        { L"已开启 2D 等高线叠加", L"2D contour overlay enabled" },
        { L"已关闭 2D 等高线叠加", L"2D contour overlay disabled" },
        { L"已导出 HTML 交互式报告", L"Exported interactive HTML report" },
        { L"已导出批处理多页 PDF 报告册", L"Exported batch multi-page PDF book" },
        { L"已切换 3D 视角预设", L"Switched 3D camera preset" },
        { L"已锁定当前剖面为参考基准 (拖拽切线对比)", L"Locked current profile as A/B reference" },
        { L"已清除参考剖面对比", L"Cleared reference profile overlay" },
        { L"已开启 2D 正交双截面", L"2D X-Y marginals enabled" },
        { L"已关闭 2D 正交双截面", L"2D X-Y marginals disabled" },
        { L"已对齐多个研究框", L"Aligned study frames" },
        { L"已开启 2D 4× 放大镜", L"2D 4x loupe enabled" },
        { L"已关闭 2D 放大镜", L"2D loupe disabled" },
        { L"已导出论文单框组图与图注", L"Exported publication sub-figures & captions" },
        { L"按住 Alt 悬停或按钮开关 2D 4× 局部放大镜", L"Hold Alt or toggle 2D 4x Loupe" },
        { L"已开启 3D 实体剖切截面", L"3D solid cutaway enabled" },
        { L"已关闭 3D 剖切截面", L"3D cutaway disabled" },
        { L"已切换为纳米显示 (nm)", L"Switched height unit to nm" },
        { L"已切换为微米显示 (µm)", L"Switched height unit to µm" },
        { L"已开启 2D 微区实时统计框", L"Enabled 2D live ROI quick-stats" },
        { L"已关闭 2D 微区实时统计框", L"Disabled 2D live ROI quick-stats" },
        { L"已提取微区为工作流算子", L"Extracted ROI as workflow operator" },
        { L"已进入 F11 沉浸大画布模式", L"Entered F11 immersive canvas mode" },
        { L"已退出沉浸模式并恢复侧边栏", L"Exited immersive mode & restored panes" },
        { L"已保存自定义多停靠点色板", L"Saved custom multi-stop palette" },
        { L"已载入自定义多停靠点色板", L"Loaded custom multi-stop palette" },
        { L"尚未保存自定义色板", L"No saved custom palette found" },
    };
    for (const auto& e : kExact) {
        if (trimmed == e.zh) return e.en;
    }

    // Check existing dictionaries for exact hits
    if (const wchar_t* d = DockTitleEn(trimmed)) return d;
    if (const wchar_t* d = DialogUiEn(trimmed)) return d;
    if (const wchar_t* d = CanvasTextEn(trimmed)) return d;

    auto translateTail = [](std::wstring_view rawTail) -> std::wstring {
        std::wstring tail = detail::TrimW(rawTail);
        if (tail.empty()) return {};

        if (const wchar_t* d = DockTitleEn(tail)) return d;
        if (const wchar_t* d = DialogUiEn(tail)) return d;
        if (const wchar_t* d = CanvasTextEn(tail)) return d;

        struct ExactTailEntry {
            const wchar_t* zh;
            const wchar_t* en;
        };
        static constexpr ExactTailEntry kExactTail[] = {
            { L"平面校平 (LSPL)", L"Plane Leveling (LSPL)" },
            { L"最小二乘平面校平 (MZPL)", L"Min-Zone Plane Leveling (MZPL)" },
            { L"逐行校平 (LSLI)", L"Line-by-Line Leveling (LSLI)" },
            { L"四视图模板", L"4-View layout" },
            { L"双视图对比模板", L"2-View compare layout" },
            { L"单视图文档模板", L"Single-View layout" },
            { L"浅色办公主题", L"Light theme" },
            { L"深色专业主题", L"Dark theme" },
            { L"表面形貌视图", L"Surface Topography" },
            { L"3D 视图", L"3D View" },
        };
        for (const auto& e : kExactTail) {
            if (tail == e.zh) return e.en;
        }

        // Preserve optional parenthesized numeric/unit suffix like " (80.0 µm)" while translating prefix
        std::wstring parenSuffix;
        const size_t openParen = tail.rfind(L" (");
        if (openParen != std::wstring::npos && tail.back() == L')') {
            const std::wstring candidate = tail.substr(openParen);
            if (!detail::ContainsCjkW(candidate)) {
                parenSuffix = candidate;
                tail = detail::TrimW(tail.substr(0, openParen));
                if (const wchar_t* d = DockTitleEn(tail)) return std::wstring(d) + parenSuffix;
                if (const wchar_t* d = DialogUiEn(tail)) return std::wstring(d) + parenSuffix;
                if (const wchar_t* d = CanvasTextEn(tail)) return std::wstring(d) + parenSuffix;
            }
        }

        struct TokenEntry {
            const wchar_t* zh;
            const wchar_t* en;
        };
        static constexpr TokenEntry kTokens[] = {
            // Layouts & themes
            { L"四视图模板", L"4-View layout" },
            { L"双视图对比模板", L"2-View compare layout" },
            { L"单视图文档模板", L"Single-View layout" },
            { L"浅色办公主题", L"Light theme" },
            { L"深色专业主题", L"Dark theme" },
            { L"模板", L" layout" },
            { L"主题", L" theme" },
            // Common operators & metrology terms
            { L"平面校平 (LSPL)", L"Plane Leveling (LSPL)" },
            { L"平面校平", L"Plane Leveling (LSPL)" },
            { L"最小二乘平面校平", L"Min-Zone Plane Leveling (MZPL)" },
            { L"三点校平", L"3-Point Leveling" },
            { L"逐行校平", L"Line-by-Line Leveling (LSLI)" },
            { L"均值校平", L"Subtract Mean" },
            { L"多项式去形", L"Polynomial Form Removal" },
            { L"去球面", L"Sphere Form Removal" },
            { L"去柱面", L"Cylinder Form Removal" },
            { L"填补无效点", L"Fill Non-Measured Points (NMP)" },
            { L"ISO 16610 高斯粗糙度", L"ISO 16610 Gaussian Roughness" },
            { L"ISO 16610 高斯波纹度", L"ISO 16610 Gaussian Waviness" },
            { L"高斯粗糙度滤波", L"ISO 16610 Gaussian Roughness" },
            { L"高斯波纹度滤波", L"ISO 16610 Gaussian Waviness" },
            { L"高斯平滑", L"Gaussian Smooth" },
            { L"高斯滤波", L"Gaussian Filter" },
            { L"中值滤波", L"Median Filter" },
            { L"阈值裁剪", L"Threshold Clipping" },
            { L"剔除异常点", L"Remove Outliers" },
            { L"异常点剔除", L"Remove Outliers" },
            { L"形态学开运算", L"Morphological Opening" },
            { L"形态学闭运算", L"Morphological Closing" },
            { L"形态滤波", L"Morphological Filter" },
            { L"带通滤波", L"Bandpass Filter" },
            { L"频谱滤波", L"FFT Spectrum Filter" },
            { L"尖端反褶积", L"Tip Deconvolution" },
            { L"翻转 Z 轴", L"Invert Z-Axis" },
            { L"旋转 90°", L"Rotate 90°" },
            { L"重采样", L"Resample Grid" },
            { L"提取子区域", L"Extract Sub-Region" },
            { L"表面拼接", L"Surface Stitching" },
            { L"表面差值", L"Surface Subtraction" },
            { L"编辑掩膜", L"Edit Mask" },
            // Study / document / clipboard items
            { L"全部参数表到剪贴板", L"full results table to clipboard" },
            { L"到剪贴板", L"to clipboard" },
            { L"参数表", L"results table" },
            { L"全部算子", L"all operators" },
            { L"空白页", L"blank page" },
            { L"分析文档", L"analysis document" },
            { L"样本路径", L"sample path" },
            { L"自带样本库", L"built-in samples" },
            { L"2D 测量批注", L"2D ruler callout" },
            { L"测量批注", L"ruler callout" },
            { L"表面形貌视图", L"Surface Topography" },
            { L"3D 视图", L"3D View" },
            { L"轮廓剖面", L"Profile Study" },
            { L"承载率曲线", L"Abbott-Firestone Curve" },
            { L"参数表", L"Parameters Table" },
            { L"合格率", L"In-Tolerance" },
            { L"合格", L"PASS" },
            { L"超差", L"FAIL" },
            { L"质检", L"QC" },
            { L"文档", L"document" },
            { L"页面", L"page" },
            { L"算子", L"operator" },
            { L"视图", L"study frame" },
            { L"批注", L"callout" },
            { L"参数", L"parameter" },
            { L"样本", L"sample" },
            { L"第 ", L"Page " },
            { L"第", L"Page " },
            { L" 页", L"" },
            { L"页", L"" },
        };

        std::wstring work = tail;
        for (const auto& t : kTokens) {
            detail::ReplaceAllW(work, t.zh, t.en);
        }
        work = detail::CollapseSpacesW(work);
        if (detail::ContainsCjkW(work)) {
            work = detail::StripUnmappedCjkSegments(work);
        }
        return work + parenSuffix;
    };

    // 2. Preserve filesystem path verbatim for workspace folder & export path tips
    if (trimmed.rfind(L"工作区样本目录:", 0) == 0) {
        std::wstring path = detail::TrimW(trimmed.substr(std::wcslen(L"工作区样本目录:")));
        return path.empty() ? std::wstring(L"Workspace folder") : (L"Workspace folder: " + path);
    }
    if (trimmed.rfind(L"已导出 HTML 交互式报告:", 0) == 0) {
        std::wstring path = detail::TrimW(trimmed.substr(std::wcslen(L"已导出 HTML 交互式报告:")));
        return path.empty() ? std::wstring(L"Exported interactive HTML report") : (L"Exported interactive HTML report: " + path);
    }
    if (trimmed.rfind(L"已导出批处理多页 PDF 报告册:", 0) == 0) {
        std::wstring path = detail::TrimW(trimmed.substr(std::wcslen(L"已导出批处理多页 PDF 报告册:")));
        return path.empty() ? std::wstring(L"Exported batch multi-page PDF book") : (L"Exported batch multi-page PDF book: " + path);
    }
    if (trimmed.rfind(L"已导出论文单框组图与图注:", 0) == 0) {
        std::wstring path = detail::TrimW(trimmed.substr(std::wcslen(L"已导出论文单框组图与图注:")));
        return path.empty()
            ? std::wstring(L"Exported publication sub-figures & captions")
            : (L"Exported publication sub-figures & captions: " + path);
    }
    if (trimmed.rfind(L"已保存自定义多停靠点色板:", 0) == 0) {
        std::wstring path = detail::TrimW(trimmed.substr(std::wcslen(L"已保存自定义多停靠点色板:")));
        return path.empty()
            ? std::wstring(L"Saved custom multi-stop palette")
            : (L"Saved custom multi-stop palette: " + path);
    }
    if (trimmed.rfind(L"已载入自定义多停靠点色板:", 0) == 0) {
        std::wstring path = detail::TrimW(trimmed.substr(std::wcslen(L"已载入自定义多停靠点色板:")));
        return path.empty()
            ? std::wstring(L"Loaded custom multi-stop palette")
            : (L"Loaded custom multi-stop palette: " + path);
    }

    // 3. Special "已克隆生成第 N 页" handling
    if (trimmed.rfind(L"已克隆生成第", 0) == 0) {
        std::wstring rest = detail::TrimW(trimmed.substr(std::wcslen(L"已克隆生成第")));
        std::wstring num;
        size_t i = 0;
        while (i < rest.size() && rest[i] >= L'0' && rest[i] <= L'9') {
            num.push_back(rest[i]);
            ++i;
        }
        if (num.empty()) return L"Cloned page";
        return L"Cloned page " + num;
    }

    // 3b. Special "已撤销 %d 步" / "已重做 %d 步" workflow history jump handling
    for (int isRedo = 0; isRedo < 2; ++isRedo) {
        const wchar_t* verbZh = isRedo ? L"已重做" : L"已撤销";
        const wchar_t* verbEn = isRedo ? L"Redid " : L"Undid ";
        const size_t vLen = std::wcslen(verbZh);
        if (trimmed.rfind(verbZh, 0) == 0) {
            std::wstring rest = detail::TrimW(trimmed.substr(vLen));
            size_t i = 0;
            std::wstring num;
            while (i < rest.size() && rest[i] >= L'0' && rest[i] <= L'9') {
                num.push_back(rest[i]);
                ++i;
            }
            if (!num.empty()) {
                std::wstring afterNum = detail::TrimW(rest.substr(i));
                if (afterNum.rfind(L"步", 0) == 0) {
                    std::wstring out = std::wstring(verbEn) + num + L" steps";
                    std::wstring tail = detail::TrimW(afterNum.substr(std::wcslen(L"步")));
                    if (!tail.empty()) {
                        const bool hasColon = (tail[0] == L':');
                        std::wstring trTail = translateTail(hasColon ? tail.substr(1) : std::wstring_view(tail));
                        if (!trTail.empty()) {
                            out += hasColon ? (L": " + trTail) : (L" " + trTail);
                        }
                    }
                    return out;
                }
            }
        }
    }

    // 4. Special "已钉入 2D 测量批注..." with optional suffix
    if (trimmed.rfind(L"已钉入 2D 测量批注", 0) == 0) {
        std::wstring rest = detail::TrimW(trimmed.substr(std::wcslen(L"已钉入 2D 测量批注")));
        if (rest.empty()) return L"Pinned 2D ruler callout";
        if (rest[0] == L':' || rest[0] == L'(') {
            std::wstring translatedRest = detail::ContainsCjkW(rest) ? translateTail(rest) : rest;
            return translatedRest.empty()
                ? std::wstring(L"Pinned 2D ruler callout")
                : (std::wstring(L"Pinned 2D ruler callout ") + translatedRest);
        }
        return L"Pinned 2D ruler callout";
    }

    // 5. Ordered prefix rules (longest prefixes first)
    struct PrefixEntry {
        const wchar_t* zhPrefix;
        const wchar_t* enPrefix;
        bool colonSeparated;
    };
    static constexpr PrefixEntry kPrefixes[] = {
        { L"已切换 3D 视角预设:", L"Switched 3D camera preset: ", true },
        { L"已对齐多个研究框:", L"Aligned study frames: ", true },
        { L"已提取微区为工作流算子:", L"Extracted ROI as workflow operator: ", true },
        { L"撤销至:", L"Undo to: ", true },
        { L"重做至:", L"Redo to: ", true },
        { L"已应用算子:", L"Applied operator: ", true },
        { L"已旁路算子:", L"Bypassed operator: ", true },
        { L"已启用算子:", L"Enabled operator: ", true },
        { L"当前分析视图:", L"Active study: ", true },
        { L"已切换至", L"Switched to ", false },
        { L"已复制", L"Copied ", false },
        { L"已新建", L"Created new ", false },
        { L"已清空", L"Cleared ", false },
        { L"已重置为", L"Reset to ", false },
        { L"已重置", L"Reset ", false },
        { L"已切换", L"Switched ", false },
        { L"已删除", L"Deleted ", false },
        { L"已上移", L"Moved up ", false },
        { L"已下移", L"Moved down ", false },
        { L"已克隆", L"Cloned ", false },
        { L"已添加", L"Added ", false },
        { L"已保存", L"Saved ", false },
        { L"已导出", L"Exported ", false },
        { L"已加载", L"Loaded ", false },
        { L"已打开", L"Opened ", false },
        { L"已关闭", L"Closed ", false },
        { L"已隐藏", L"Hidden ", false },
        { L"已显示", L"Shown ", false },
        { L"已更新", L"Updated ", false },
        { L"已重命名", L"Renamed ", false },
        { L"已聚焦", L"Focused ", false },
        { L"已开启", L"Enabled ", false },
        { L"已缩放", L"Zoomed ", false },
        { L"已撤销", L"Undid ", false },
        { L"已重做", L"Redid ", false },
        { L"已完成", L"Completed ", false },
        { L"已退出", L"Exited ", false },
    };

    for (const auto& p : kPrefixes) {
        const size_t pLen = std::wcslen(p.zhPrefix);
        if (trimmed.rfind(p.zhPrefix, 0) == 0) {
            std::wstring rawTail = detail::TrimW(trimmed.substr(pLen));
            if (rawTail.empty()) {
                std::wstring base(p.enPrefix);
                while (!base.empty() && (base.back() == L' ' || base.back() == L':')) base.pop_back();
                return base;
            }
            std::wstring enTail = translateTail(rawTail);
            if (enTail.empty()) {
                std::wstring base(p.enPrefix);
                while (!base.empty() && (base.back() == L' ' || base.back() == L':')) base.pop_back();
                return base;
            }
            if (!p.colonSeparated && enTail[0] == L':') {
                return detail::TrimW(std::wstring(p.enPrefix)) + enTail;
            }
            return std::wstring(p.enPrefix) + enTail;
        }
    }

    // 6. General fallback: translate any known tokens and ensure zero Chinese leakage
    std::wstring general = translateTail(trimmed);
    if (!general.empty() && !detail::ContainsCjkW(general)) {
        return general;
    }
    return L"Ready";
}

} // namespace m11::i18n
