#pragma once

// Stage 19 Wave 1: Product-level configuration catalog, INI persistence, and GDI+ renderer.
// Standalone header-only module in namespace m11::product (zero legacy runtime/vendor strings).

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

#include "m11_portable_native_helpers.hpp"
#include "m11_i18n_lang.hpp"

namespace m11::product {

struct ProductInfo {
    int id;
    int row;
    int subrow;
    int col;
    const wchar_t* brand;
    const wchar_t* edition;
    const wchar_t* full_name;
    const wchar_t* description;
    bool muted_tile;
};

struct ProductRowInfo {
    int row;
    const wchar_t* label;
    int subrow_count;
};

struct OptionalModuleInfo {
    int id;
    const wchar_t* title;
    const wchar_t* description;
    const wchar_t* ini_key;
};

struct ProductConfigState {
    int selected_product_idx = 23; // Default: MountainsLab® Premium
    bool mod_shell_cad = true;
    bool mod_lead_twist = true;
    bool mod_scale_sens = true;
    bool mod_cd_trench = true;
    bool show_on_startup = false;

    bool* module_ptr(int idx) noexcept {
        switch (idx) {
        case 0: return &mod_shell_cad;
        case 1: return &mod_lead_twist;
        case 2: return &mod_scale_sens;
        case 3: return &mod_cd_trench;
        default: return nullptr;
        }
    }

    const bool* module_ptr(int idx) const noexcept {
        switch (idx) {
        case 0: return &mod_shell_cad;
        case 1: return &mod_lead_twist;
        case 2: return &mod_scale_sens;
        case 3: return &mod_cd_trench;
        default: return nullptr;
        }
    }

    bool all_modules_enabled() const noexcept {
        return mod_shell_cad && mod_lead_twist && mod_scale_sens && mod_cd_trench;
    }

    void set_all_modules(bool v) noexcept {
        mod_shell_cad = v;
        mod_lead_twist = v;
        mod_scale_sens = v;
        mod_cd_trench = v;
    }
};

struct ProductConfigLayout {
    RECT tile_rects[24]{};
    RECT mod_rects[4]{};
    RECT chk_all_mods_rc{};
    RECT chk_startup_rc{};
    RECT btn_launch_rc{};
};

inline constexpr int kProductCount = 24;
inline constexpr int kRowCount = 7;
inline constexpr int kModuleCount = 4;

// Hover identifiers for interactive UI feedback
enum class HoverTargetKind : int {
    None = 0,
    ProductTile = 1,
    Module = 2,
    AllModules = 3,
    ShowOnStartup = 4,
    LaunchButton = 5
};

struct ProductConfigHover {
    HoverTargetKind kind = HoverTargetKind::None;
    int index = -1; // 0..23 for ProductTile, 0..3 for Module
};

inline constexpr std::array<ProductRowInfo, kRowCount> kProductRows = {{
    { 0, L"轮廓术 (2D)", 1 },
    { 1, L"表面地形 (3D)", 1 },
    { 2, L"扫描电子显微镜", 1 },
    { 3, L"扫描探针显微镜", 2 },
    { 4, L"光谱", 1 },
    { 5, L"光学显微镜", 1 },
    { 6, L"多仪器", 1 }
}};

inline constexpr std::array<ProductInfo, kProductCount> kProductCatalog = {{
    // Row 0: 轮廓术 (2D)
    {
        0, 0, 0, 0,
        L"MountainsMap\u00AE", L"Profile",
        L"MountainsMap\u00AE Profile",
        L"专用于 2D 表面轮廓仪、圆度仪与台阶仪的轮廓分析软件。\n包含 ISO 21920 / ISO 4287 / ISO 13565 粗糙度、波纹度及原始轮廓滤波与公差评估功能。",
        false
    },
    // Row 1: 表面地形 (3D)
    {
        1, 1, 0, 0,
        L"MountainsMap\u00AE", L"Topography",
        L"MountainsMap\u00AE Topography",
        L"面向光学干涉仪、共聚焦及白光形貌仪的 3D 表面形貌可视化与基础计量工具。\n支持调平、去形、ISO 25178 面参数计算及彩色等高线渲染。",
        false
    },
    {
        2, 1, 0, 1,
        L"MountainsMap\u00AE", L"Imaging Topography",
        L"MountainsMap\u00AE Imaging Topography",
        L"结合高分辨率表面地形与真彩显微图像映射的 3D 测量与可视化版本。\n支持共定位图像叠加、多图层同步观测及多剖面交互对比分析。",
        false
    },
    {
        3, 1, 0, 2,
        L"MountainsMap\u00AE", L"Expert",
        L"MountainsMap\u00AE Expert",
        L"进阶型 3D 表面计量与微观几何研究平台，适合实验室与质控工程团队。\n提供全套空间/功能/混合面参数、颗粒与孔洞分割、FFT 频谱及微地形演进分析。",
        false
    },
    {
        4, 1, 0, 3,
        L"MountainsMap\u00AE", L"Premium",
        L"MountainsMap\u00AE Premium",
        L"旗舰级 3D 表面地形分析完整套件，涵盖高级滤波、磨损与体积计量及多表面配准。\n支持轮廓和图像高级模块、自动化批处理模板及自由曲面分析。",
        false
    },
    // Row 2: 扫描电子显微镜
    {
        5, 2, 0, 0,
        L"MountainsSEM\u00AE", L"Color",
        L"MountainsSEM\u00AE Color",
        L"为扫描电子显微镜灰度图像赋予高对比度伪彩着色的专用增强工具。\n支持快速语义分层着色、多探测器信号融合及发表级显微图像导出。",
        false
    },
    {
        6, 2, 0, 1,
        L"MountainsSEM\u00AE", L"Image Analysis",
        L"MountainsSEM\u00AE Image Analysis",
        L"面向电镜微纳结构图像分析与统计计量的软件方案。\n支持颗粒/孔隙自动分割、粒径分布、纤维取向及二维纹理定量测量。",
        false
    },
    {
        7, 2, 0, 2,
        L"MountainsSEM\u00AE", L"Expert",
        L"MountainsSEM\u00AE Expert",
        L"集立体摄影测量三维重建、真彩着色与图像定量计量于一体的电镜分析平台。\n可从多角度或四象限背散射图像重建三维表面形貌并输出 ISO 面参数。",
        false
    },
    {
        8, 2, 0, 3,
        L"MountainsSEM\u00AE", L"Premium",
        L"MountainsSEM\u00AE Premium",
        L"全功能扫描电子显微镜数据融合分析套件，集成三维重建、EDS/光谱相关与粒子测量。\n满足材料科学、失效分析及半导体表征的深层定量研究需求。",
        false
    },
    // Row 3 subrow 0: 扫描探针显微镜 (Starter is muted/lighter teal matching layout)
    {
        9, 3, 0, 0,
        L"MountainsSPIP\u00AE", L"Starter",
        L"MountainsSPIP\u00AE Starter",
        L"面向原子力显微镜与扫描隧道显微镜的轻量级纳米形貌查看与校平工具。\n具备逐行校平、阶梯高度测量、噪声滤除与快速二维剖面提取功能。",
        true
    },
    {
        10, 3, 0, 1,
        L"MountainsSPIP\u00AE", L"Expert",
        L"MountainsSPIP\u00AE Expert",
        L"专为 AFM/STM 科研人员打造的高阶纳米表面计量与颗粒/晶格分析环境。\n包含漂移修正、探针去卷积、力曲线批处理及纳米结构自动识别。",
        false
    },
    {
        11, 3, 0, 2,
        L"MountainsSPIP\u00AE", L"Academic",
        L"MountainsSPIP\u00AE Academic",
        L"面向高校与研究机构的全面扫描探针显微镜教学与科研版本。\n集成了纳米形貌三维渲染、力阵列分析与论文级矢量图件导出功能。",
        false
    },
    {
        12, 3, 0, 3,
        L"MountainsSPIP\u00AE", L"Premium",
        L"MountainsSPIP\u00AE Premium",
        L"全面扫描探针显微镜计量与多通道关联平台。\n支持高速力曲线阵列、导电/磁力通道同步分析及多维纳米光谱立方体处理。",
        false
    },
    // Row 3 subrow 1: 扫描探针显微镜 Nanospectral
    {
        13, 3, 1, 0,
        L"MountainsSPIP\u00AE", L"Nanospectral Starter",
        L"MountainsSPIP\u00AE Nanospectral Starter",
        L"纳米级光谱扫描探针 (AFM-IR / TERS) 基础数据处理方案。\n提供表面形貌与单点/阵列红外及拉曼光谱的共定位对齐与基础图谱绘制。",
        false
    },
    {
        14, 3, 1, 1,
        L"MountainsSPIP\u00AE", L"Nanospectral Expert",
        L"MountainsSPIP\u00AE Nanospectral Expert",
        L"纳米光谱高维立方体深入分析环境，支持基线校正、峰值拟合与多元化学成分成像。\n可同步解析高分辨纳米形貌与分子振动光谱分布关联。",
        false
    },
    // Row 4: 光谱
    {
        15, 4, 0, 0,
        L"MountainsSpectral\u00AE", L"Analyze",
        L"MountainsSpectral\u00AE Analyze",
        L"聚焦拉曼、红外与荧光高光谱成像数据的快速查看与单谱交互分析工具。\n支持光谱切片浏览、波数范围积分、宇宙射线尖峰去除及基线校正。",
        false
    },
    {
        16, 4, 0, 1,
        L"MountainsSpectral\u00AE", L"Correlate",
        L"MountainsSpectral\u00AE Correlate",
        L"将三维表面形貌测量与共焦拉曼/光学光谱分布进行亚微米级配准关联的平台。\n支持形貌-化学成分复合着色映射及截面多通道同步对比。",
        false
    },
    {
        17, 4, 0, 2,
        L"MountainsSpectral\u00AE", L"Expert",
        L"MountainsSpectral\u00AE Expert",
        L"高级高光谱与多通道图像化学计量学分析工作站。\n提供主成分分析 (PCA)、非负矩阵分解 (NMF)、聚类分割与特征谱库匹配。",
        false
    },
    {
        18, 4, 0, 3,
        L"MountainsSpectral\u00AE", L"Premium",
        L"MountainsSpectral\u00AE Premium",
        L"集成多维光谱立方体解析、表面地形配准与多仪器关联的一体化旗舰光谱套件。\n适用于生物制药、半导体材料与新能源电极成分时空分布深度表征。",
        false
    },
    // Row 5: 光学显微镜
    {
        19, 5, 0, 0,
        L"MountainsImage\u00AE", L"Starter",
        L"MountainsImage\u00AE Starter",
        L"面向金相、体视及光学显微镜的数字图像增强、标尺标定与基础测量软件。\n可实现快速距离/角度标注、景深扩展查看及清晰报告生成。",
        false
    },
    {
        20, 5, 0, 1,
        L"MountainsImage\u00AE", L"Expert",
        L"MountainsImage\u00AE Expert",
        L"进阶显微图像计量与粒子统计分析平台。\n提供自动阈值分割、金相晶粒度/孔隙率评估、粒子形态统计及颜色通道拆分。",
        false
    },
    {
        21, 5, 0, 2,
        L"MountainsImage\u00AE", L"Premium",
        L"MountainsImage\u00AE Premium",
        L"全功能光学显微图像融合与定量测量套件。\n集成了图像拼接、纤维取向分析、粒子计数分级以及可复用的自动化检测工作流。",
        false
    },
    // Row 6: 多仪器
    {
        22, 6, 0, 0,
        L"MountainsLab\u00AE", L"Expert",
        L"MountainsLab\u00AE Expert",
        L"跨设备多模态表面测量数据分析平台，支持轮廓仪、3D 形貌仪与电镜数据统一处理。\n提供多仪器数据配准融合、通用统计报表及定制分析模板流水线。",
        false
    },
    {
        23, 6, 0, 1,
        L"MountainsLab\u00AE", L"Premium",
        L"MountainsLab\u00AE Premium",
        L"超全面的表面分析套件，任何类型或品牌的表面测量仪器的数据汇合点。\n增加了力度曲线和力阵列分析、高级轮廓分析、厚度分析、磨损/沉积物分析、光谱数据处理、多通道层析成像立方体分析、外壳（自由曲面）分析以及图像和地形的纤维分析。",
        false
    }
}};

inline constexpr std::array<OptionalModuleInfo, kModuleCount> kOptionalModules = {{
    {
        0,
        L"Shell CAD Compare (模块)",
        L"将测得的 Shell 数据 (实际形态) 与 CAD 模型 (标称形态) 或生成的网孔进行比较。",
        L"mod_shell_cad"
    },
    {
        1,
        L"Lead Analysis (Twist) (模块)",
        L"汽车行业第二代导程分析 (twist)。",
        L"mod_lead_twist"
    },
    {
        2,
        L"Scale-Sensitive Analysis (模块)",
        L"用于分析表面几何性质及其标度导数的多标度方法 (之前在 Sfrax 软件中)。",
        L"mod_scale_sens"
    },
    {
        3,
        L"Critical Dimensions & Trenches (模块)",
        L"计算临界尺寸并表征半导体制造过程中的线边缘粗糙度/线宽粗糙度。",
        L"mod_cd_trench"
    }
}};

inline const ProductInfo& GetProductInfo(int idx) noexcept {
    int safe = (idx >= 0 && idx < kProductCount) ? idx : 23;
    return kProductCatalog[static_cast<size_t>(safe)];
}

inline const wchar_t* LocalizedRowLabel(int row, bool en) noexcept {
    if (!en && row >= 0 && row < kRowCount) {
        return kProductRows[static_cast<size_t>(row)].label;
    }
    static constexpr const wchar_t* kRowEn[kRowCount] = {
        L"Profilometry (2D)",
        L"Surface Topography (3D)",
        L"Scanning Electron\nMicroscopy",
        L"Scanning Probe\nMicroscopy",
        L"Spectroscopy",
        L"Optical Microscopy",
        L"Multi-Instrument"
    };
    return (row >= 0 && row < kRowCount) ? kRowEn[row] : L"";
}

inline const wchar_t* LocalizedModuleTitle(int m, bool en) noexcept {
    if (!en && m >= 0 && m < kModuleCount) {
        return kOptionalModules[static_cast<size_t>(m)].title;
    }
    static constexpr const wchar_t* kModTitleEn[kModuleCount] = {
        L"Shell CAD Compare (Module)",
        L"Lead Analysis (Twist) (Module)",
        L"Scale-Sensitive Analysis (Module)",
        L"Critical Dimensions & Trenches (Module)"
    };
    return (m >= 0 && m < kModuleCount) ? kModTitleEn[m] : L"";
}

inline const wchar_t* LocalizedModuleDesc(int m, bool en) noexcept {
    if (!en && m >= 0 && m < kModuleCount) {
        return kOptionalModules[static_cast<size_t>(m)].description;
    }
    static constexpr const wchar_t* kModDescEn[kModuleCount] = {
        L"Compares measured Shell surface data against nominal CAD geometry (.stl/.obj/.ply) or analytic meshes.",
        L"Second-generation shaft/seal lead angle and twist harmonic metrology.",
        L"Multiscale length/area geometric complexity and crossover analysis.",
        L"Critical dimension (CD) trench depth, sidewall slope, and LER/LWR metrology."
    };
    return (m >= 0 && m < kModuleCount) ? kModDescEn[m] : L"";
}

inline const wchar_t* LocalizedProductDesc(int idx, bool en) noexcept {
    const int safe = (idx >= 0 && idx < kProductCount) ? idx : 23;
    if (!en) {
        return kProductCatalog[static_cast<size_t>(safe)].description;
    }
    static constexpr const wchar_t* kProdDescEn[kProductCount] = {
        L"Dedicated 2D profile metrology for stylus profilometers, roundness, and step-height instruments.\nIncludes ISO 21920 / ISO 4287 / ISO 13565 roughness, waviness, primary filtering, and tolerances.",
        L"3D surface visualization and core metrology for white-light interferometers and confocal microscopes.\nSupports leveling, form removal, ISO 25178 areal parameters, and pseudocolor contour maps.",
        L"Combines high-resolution 3D surface topography with true-color optical image colocalization.\nSupports multi-layer synchronized views and cross-sectional comparison studies.",
        L"Advanced 3D surface metrology and micro-geometry research workstation for R&D and QC teams.\nProvides full spatial/functional/hybrid parameters, particle segmentation, FFT spectrum, and evolution tools.",
        L"Flagship 3D surface analysis suite covering advanced filtering, wear/volume metrology, and registration.\nIncludes contour & imaging modules, batch automation templates, and freeform analysis.",
        L"Specialized pseudo-colorization enhancement suite for grayscale SEM micrographs.\nSupports semantic layer coloring, multi-detector signal blending, and publication-grade export.",
        L"Quantitative SEM image metrology for micro/nano-structures.\nSupports automatic particle/pore segmentation, equivalent diameter statistics, fiber orientation, and 2D texture.",
        L"Unified SEM stereo photogrammetry 3D reconstruction, colorization, and quantitative metrology.\nReconstructs 3D topography from 4-quadrant BSE images with full ISO areal parameters.",
        L"Complete SEM multi-modal fusion suite integrating 3D reconstruction, EDS tomography, and particle analysis.\nBuilt for materials science, failure analysis, and semiconductor characterization.",
        L"Lightweight nanoscale viewer and leveling tool for AFM and STM data.\nProvides line-by-line leveling, step-height measurement, noise filtering, and rapid 2D profiles.",
        L"Advanced nanoscale surface metrology and particle/lattice analysis environment for AFM/STM researchers.\nIncludes drift correction, tip deconvolution, batch force curves, and nanostructure detection.",
        L"Comprehensive SPM edition tailored for university teaching and academic research laboratories.\nIntegrates 3D rendering, force-volume mapping, and publication-ready vector figure export.",
        L"Full-featured SPM metrology and multi-channel correlation platform.\nSupports high-speed force-volume cubes, electrical/magnetic channels, and nanoscale spectral cubes.",
        L"Essential processing suite for AFM-IR and TERS nanospectroscopy.\nProvides topography-spectrum colocalization alignment and point/array spectral plotting.",
        L"Deep hyperspectral cube environment with baseline correction, peak fitting, and multivariate chemical imaging.\nCorrelates high-resolution nanomorphology with molecular vibrational distributions.",
        L"Rapid viewer and interactive single-spectrum analyzer for Raman, IR, and fluorescence cubes.\nSupports band slicing, wavenumber integration, cosmic-ray spike removal, and baseline correction.",
        L"Sub-micron colocalization platform linking 3D surface topography with confocal Raman/optical spectroscopy.\nSupports composite chemical-topography colorization and synchronized cross-sections.",
        L"Advanced hyperspectral chemometrics workstation.\nProvides PCA, NMF, cluster segmentation, and spectral library matching.",
        L"Flagship spectroscopy suite unifying multidimensional cubes, 3D topography registration, and multi-instrument workflows.\nIdeal for pharma, semiconductors, and battery electrode characterization.",
        L"Digital optical, metallographic, and stereomicroscope enhancement, scale calibration, and basic metrology.\nOffers distance/angle annotations, extended depth-of-field viewing, and crisp reports.",
        L"Advanced optical microscopy metrology and particle statistics platform.\nProvides threshold segmentation, grain/porosity evaluation, morphology metrics, and channel splitting.",
        L"Complete optical image fusion and quantitative measurement suite.\nIntegrates stitching, fiber orientation, particle classification, and reusable automated workflows.",
        L"Cross-instrument multi-modal surface analysis platform unifying profilometers, 3D microscopes, and SEMs.\nSupports multi-sensor registration, unified statistical tables, and custom template pipelines.",
        L"Complete multi-instrument surface metrology hub uniting all profilometer, microscope, SPM, SEM, and spectroscopy tools.\nIncludes force curves, force volume, thickness, wear/deposition, tomography cubes, shell CAD, and fiber analysis."
    };
    return kProdDescEn[safe];
}

namespace detail {

inline void EnsureGdiplusStarted() noexcept {
    static ULONG_PTR s_token = 0;
    static bool s_started = false;
    if (!s_started) {
        Gdiplus::GdiplusStartupInput input;
        if (Gdiplus::GdiplusStartup(&s_token, &input, nullptr) == Gdiplus::Ok) {
            s_started = true;
        }
    }
}

inline bool EnsureDirectoryRecursiveW(const std::wstring& dir) {
    if (dir.empty()) return false;
    std::wstring acc;
    acc.reserve(dir.size());
    for (size_t i = 0; i < dir.size(); ++i) {
        wchar_t ch = dir[i];
        acc.push_back(ch);
        if ((ch == L'\\' || ch == L'/') && acc.size() > 3) {
            ::CreateDirectoryW(acc.c_str(), nullptr);
        }
    }
    ::CreateDirectoryW(acc.c_str(), nullptr);
    DWORD attr = ::GetFileAttributesW(acc.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & FILE_ATTRIBUTE_DIRECTORY) != 0);
}

inline std::wstring GetAppDataConfigPath() {
    wchar_t buf[MAX_PATH]{};
    DWORD len = ::GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return std::wstring();
    }
    std::wstring dir = std::wstring(buf) + L"\\MountainsLab11_Portable";
    EnsureDirectoryRecursiveW(dir);
    return dir + L"\\portable_product_config.ini";
}

inline std::wstring GetExeDirConfigPath() {
    std::wstring dir = m11::portable::ResolveExeDir();
    if (dir.empty()) return std::wstring();
    return dir + L"\\portable_product_config.ini";
}

inline std::wstring ResolveLoadIniPath(const wchar_t* override_path) {
    if (override_path && override_path[0]) {
        return std::wstring(override_path);
    }
    std::wstring exe_ini = GetExeDirConfigPath();
    if (!exe_ini.empty() && m11::portable::FileExistsW(exe_ini)) {
        return exe_ini;
    }
    std::wstring app_ini = GetAppDataConfigPath();
    if (!app_ini.empty() && m11::portable::FileExistsW(app_ini)) {
        return app_ini;
    }
    return !exe_ini.empty() ? exe_ini : app_ini;
}

inline std::wstring TrimW(const std::wstring& s) {
    size_t b = 0;
    while (b < s.size() && (s[b] == L' ' || s[b] == L'\t' || s[b] == L'\r' || s[b] == L'\n')) {
        ++b;
    }
    size_t e = s.size();
    while (e > b && (s[e - 1] == L' ' || s[e - 1] == L'\t' || s[e - 1] == L'\r' || s[e - 1] == L'\n')) {
        --e;
    }
    return s.substr(b, e - b);
}

inline bool ParseBoolW(const std::wstring& val, bool fallback) noexcept {
    std::wstring t = TrimW(val);
    if (t == L"1" || t == L"true" || t == L"TRUE" || t == L"yes" || t == L"YES") return true;
    if (t == L"0" || t == L"false" || t == L"FALSE" || t == L"no" || t == L"NO") return false;
    return fallback;
}

inline int ParseIntSafeW(const std::wstring& val, int fallback) noexcept {
    std::wstring t = TrimW(val);
    if (t.empty()) return fallback;
    wchar_t* endp = nullptr;
    long parsed = std::wcstol(t.c_str(), &endp, 10);
    if (endp == t.c_str()) return fallback;
    return static_cast<int>(parsed);
}

inline std::string WideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return std::string();
    int bytes = ::WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
    if (bytes <= 0) return std::string();
    std::string out(static_cast<size_t>(bytes), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), static_cast<int>(ws.size()), out.data(), bytes, nullptr, nullptr);
    return out;
}

inline std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return std::wstring();
    int chars = ::MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0);
    if (chars <= 0) return std::wstring();
    std::wstring out(static_cast<size_t>(chars), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), out.data(), chars);
    return out;
}

inline bool TryWriteIniFile(const std::wstring& path, const ProductConfigState& cfg) {
    if (path.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) {
        return false;
    }
    const ProductInfo& p = GetProductInfo(cfg.selected_product_idx);
    std::wstring content = L"[ProductConfig]\r\n";
    content += L"selected_product_idx=" + std::to_wstring(p.id) + L"\r\n";
    content += L"selected_product_name=" + std::wstring(p.full_name) + L"\r\n";
    content += L"mod_shell_cad=" + std::wstring(cfg.mod_shell_cad ? L"1" : L"0") + L"\r\n";
    content += L"mod_lead_twist=" + std::wstring(cfg.mod_lead_twist ? L"1" : L"0") + L"\r\n";
    content += L"mod_scale_sens=" + std::wstring(cfg.mod_scale_sens ? L"1" : L"0") + L"\r\n";
    content += L"mod_cd_trench=" + std::wstring(cfg.mod_cd_trench ? L"1" : L"0") + L"\r\n";
    content += L"show_on_startup=" + std::wstring(cfg.show_on_startup ? L"1" : L"0") + L"\r\n";

    std::string utf8 = WideToUtf8(content);
    bool ok = !utf8.empty() && std::fwrite(utf8.data(), 1, utf8.size(), fp) == utf8.size();
    std::fclose(fp);
    return ok;
}

inline void DrawInstrumentIcon(Gdiplus::Graphics& g, int row, Gdiplus::REAL cx, Gdiplus::REAL cy, Gdiplus::REAL size, double dpi, bool dark_theme = false) {
    const Gdiplus::Color stroke_col = dark_theme ? Gdiplus::Color(255, 56, 189, 248)
                                                 : Gdiplus::Color(255, 27, 107, 136); // #1B6B88 / #38BDF8
    const Gdiplus::Color fill_tint(40, 27, 107, 136);
    Gdiplus::Pen pen(stroke_col, static_cast<Gdiplus::REAL>(std::max(1.1, 1.35 * dpi)));
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
    Gdiplus::SolidBrush tint(fill_tint);

    const Gdiplus::REAL s = size * 0.5f;
    auto P = [&](float ux, float uy) -> Gdiplus::PointF {
        return Gdiplus::PointF(cx + ux * s, cy + uy * s);
    };

    switch (row) {
    case 0: {
        // 轮廓术 (2D): cantilever stylus scanning stepped profile
        Gdiplus::PointF profile[] = {
            P(-0.92f, 0.52f), P(-0.52f, 0.52f), P(-0.52f, 0.25f),
            P(0.05f, 0.25f), P(0.05f, 0.55f), P(0.45f, 0.55f),
            P(0.45f, 0.35f), P(0.92f, 0.35f)
        };
        g.DrawLines(&pen, profile, 8);
        Gdiplus::PointF arm[] = {
            P(-0.88f, -0.58f), P(0.18f, -0.25f), P(0.28f, -0.05f),
            P(0.02f, 0.23f), P(-0.14f, -0.18f), P(-0.88f, -0.35f)
        };
        g.FillPolygon(&tint, arm, 6);
        g.DrawPolygon(&pen, arm, 6);
        break;
    }
    case 1: {
        // 表面地形 (3D): wireframe probe cone hovering over 3D diamond grid
        Gdiplus::PointF base[] = {
            P(0.0f, 0.08f), P(0.92f, 0.42f), P(0.0f, 0.78f), P(-0.92f, 0.42f)
        };
        g.FillPolygon(&tint, base, 4);
        g.DrawPolygon(&pen, base, 4);
        for (int i = 1; i <= 3; ++i) {
            float t = static_cast<float>(i) / 4.0f;
            g.DrawLine(&pen,
                P(-0.92f + t * 0.92f, 0.42f - t * 0.34f),
                P(0.0f + t * 0.92f, 0.78f - t * 0.36f));
            g.DrawLine(&pen,
                P(-0.92f + t * 0.92f, 0.42f + t * 0.36f),
                P(0.0f + t * 0.92f, 0.08f + t * 0.34f));
        }
        g.DrawEllipse(&pen, cx - 0.34f * s, cy - 0.85f * s, 0.68f * s, 0.24f * s);
        g.DrawLine(&pen, P(-0.34f, -0.73f), P(0.0f, 0.38f));
        g.DrawLine(&pen, P(0.34f, -0.73f), P(0.0f, 0.38f));
        g.DrawLine(&pen, P(0.0f, -0.61f), P(0.0f, 0.38f));
        break;
    }
    case 2: {
        // 扫描电子显微镜: SEM cylindrical column + electron beam cone on wafer
        Gdiplus::PointF stage[] = {
            P(-0.88f, 0.58f), P(0.0f, 0.26f), P(0.88f, 0.58f), P(0.0f, 0.88f)
        };
        g.FillPolygon(&tint, stage, 4);
        g.DrawPolygon(&pen, stage, 4);
        g.DrawEllipse(&pen, cx - 0.30f * s, cy - 0.88f * s, 0.60f * s, 0.22f * s);
        g.DrawLine(&pen, P(-0.30f, -0.77f), P(-0.30f, -0.18f));
        g.DrawLine(&pen, P(0.30f, -0.77f), P(0.30f, -0.18f));
        g.DrawArc(&pen, cx - 0.30f * s, cy - 0.29f * s, 0.60f * s, 0.22f * s, 0.0f, 180.0f);
        g.DrawLine(&pen, P(-0.18f, -0.10f), P(-0.38f, 0.56f));
        g.DrawLine(&pen, P(0.18f, -0.10f), P(0.38f, 0.56f));
        g.DrawLine(&pen, P(0.0f, -0.07f), P(0.0f, 0.58f));
        break;
    }
    case 3: {
        // 扫描探针显微镜: tilted AFM cantilever & probe pyramid over nanostructure grid
        Gdiplus::PointF base[] = {
            P(-0.92f, 0.55f), P(0.0f, 0.22f), P(0.92f, 0.55f), P(0.0f, 0.88f)
        };
        g.FillPolygon(&tint, base, 4);
        g.DrawPolygon(&pen, base, 4);
        g.DrawLine(&pen, P(-0.46f, 0.38f), P(0.46f, 0.72f));
        g.DrawLine(&pen, P(0.46f, 0.38f), P(-0.46f, 0.72f));
        Gdiplus::PointF chip[] = {
            P(-0.78f, -0.62f), P(0.18f, -0.82f), P(0.75f, -0.42f), P(-0.22f, -0.22f)
        };
        g.FillPolygon(&tint, chip, 4);
        g.DrawPolygon(&pen, chip, 4);
        Gdiplus::PointF tip[] = { P(-0.18f, -0.22f), P(0.24f, -0.30f), P(0.0f, 0.44f) };
        g.DrawPolygon(&pen, tip, 3);
        break;
    }
    case 4: {
        // 光谱: tilted optical spectrometer tube projecting beam onto sample surface
        Gdiplus::PointF base[] = {
            P(-0.85f, 0.52f), P(0.05f, 0.22f), P(0.92f, 0.52f), P(0.02f, 0.84f)
        };
        g.FillPolygon(&tint, base, 4);
        g.DrawPolygon(&pen, base, 4);
        Gdiplus::PointF tube[] = {
            P(-0.80f, -0.65f), P(-0.42f, -0.82f), P(0.06f, -0.28f), P(-0.32f, -0.10f)
        };
        g.FillPolygon(&tint, tube, 4);
        g.DrawPolygon(&pen, tube, 4);
        g.DrawLine(&pen, P(-0.24f, -0.14f), P(0.04f, 0.52f));
        g.DrawLine(&pen, P(0.0f, -0.25f), P(0.22f, 0.48f));
        g.DrawEllipse(&pen, cx - 0.08f * s, cy + 0.42f * s, 0.36f * s, 0.16f * s);
        break;
    }
    case 5: {
        // 光学显微镜: objective lens + optical ray cone + stage
        Gdiplus::PointF stage[] = {
            P(-0.88f, 0.58f), P(0.0f, 0.28f), P(0.88f, 0.58f), P(0.0f, 0.88f)
        };
        g.FillPolygon(&tint, stage, 4);
        g.DrawPolygon(&pen, stage, 4);
        g.DrawEllipse(&pen, cx - 0.34f * s, cy - 0.78f * s, 0.68f * s, 0.22f * s);
        g.DrawLine(&pen, P(-0.34f, -0.67f), P(-0.24f, -0.22f));
        g.DrawLine(&pen, P(0.34f, -0.67f), P(0.24f, -0.22f));
        g.DrawEllipse(&pen, cx - 0.24f * s, cy - 0.31f * s, 0.48f * s, 0.18f * s);
        g.DrawLine(&pen, P(-0.18f, -0.15f), P(0.0f, 0.54f));
        g.DrawLine(&pen, P(0.18f, -0.15f), P(0.0f, 0.54f));
        g.DrawLine(&pen, P(0.0f, -0.13f), P(0.0f, 0.54f));
        break;
    }
    case 6:
    default: {
        // 多仪器: interconnected multi-node instrument hub network
        const Gdiplus::PointF nodes[] = {
            P(-0.04f, 0.02f), P(-0.62f, -0.58f), P(0.58f, -0.52f),
            P(-0.74f, 0.48f), P(0.68f, 0.48f), P(0.04f, 0.74f)
        };
        const int edges[][2] = {
            {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {1, 2}, {3, 5}, {4, 5}
        };
        for (const auto& e : edges) {
            g.DrawLine(&pen, nodes[e[0]], nodes[e[1]]);
        }
        Gdiplus::SolidBrush node_fill(Gdiplus::Color(255, 214, 214, 214));
        for (int i = 0; i < 6; ++i) {
            Gdiplus::REAL r = (i == 0 ? 0.20f : 0.14f) * s;
            g.FillEllipse(&node_fill, nodes[i].X - r, nodes[i].Y - r, r * 2.0f, r * 2.0f);
            g.DrawEllipse(&pen, nodes[i].X - r, nodes[i].Y - r, r * 2.0f, r * 2.0f);
        }
        break;
    }
    }
}

inline void DrawCustomCheckbox(Gdiplus::Graphics& g,
                               const Gdiplus::RectF& box,
                               bool checked,
                               bool hovered,
                               double dpi,
                               bool dark_theme = false) {
    const Gdiplus::REAL radius = static_cast<Gdiplus::REAL>(std::max(1.0, 1.5 * dpi));
    Gdiplus::GraphicsPath path;
    const Gdiplus::REAL d = radius * 2.0f;
    path.AddArc(box.X, box.Y, d, d, 180.0f, 90.0f);
    path.AddArc(box.X + box.Width - d, box.Y, d, d, 270.0f, 90.0f);
    path.AddArc(box.X + box.Width - d, box.Y + box.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(box.X, box.Y + box.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();

    if (checked) {
        Gdiplus::SolidBrush fill(hovered ? Gdiplus::Color(255, 34, 139, 230)
                                        : Gdiplus::Color(255, 26, 122, 212)); // #1A7AD4
        g.FillPath(&fill, &path);
        Gdiplus::Pen check_pen(Gdiplus::Color(255, 255, 255, 255),
                               static_cast<Gdiplus::REAL>(std::max(1.5, 1.85 * dpi)));
        check_pen.SetStartCap(Gdiplus::LineCapRound);
        check_pen.SetEndCap(Gdiplus::LineCapRound);
        check_pen.SetLineJoin(Gdiplus::LineJoinRound);
        Gdiplus::PointF pts[3] = {
            Gdiplus::PointF(box.X + box.Width * 0.22f, box.Y + box.Height * 0.52f),
            Gdiplus::PointF(box.X + box.Width * 0.43f, box.Y + box.Height * 0.74f),
            Gdiplus::PointF(box.X + box.Width * 0.80f, box.Y + box.Height * 0.28f)
        };
        g.DrawLines(&check_pen, pts, 3);
    } else {
        Gdiplus::Color fill_col = dark_theme
            ? (hovered ? Gdiplus::Color(255, 30, 41, 59) : Gdiplus::Color(255, 17, 24, 36))
            : (hovered ? Gdiplus::Color(255, 255, 255, 255) : Gdiplus::Color(255, 245, 245, 245));
        Gdiplus::Color brd_col = dark_theme
            ? (hovered ? Gdiplus::Color(255, 56, 189, 248) : Gdiplus::Color(255, 100, 116, 139))
            : (hovered ? Gdiplus::Color(255, 45, 110, 180) : Gdiplus::Color(255, 120, 120, 120));
        Gdiplus::SolidBrush fill(fill_col);
        g.FillPath(&fill, &path);
        Gdiplus::Pen border(brd_col, static_cast<Gdiplus::REAL>(std::max(1.0, 1.0 * dpi)));
        g.DrawPath(&border, &path);
    }
}

inline RECT ToRect(Gdiplus::REAL x, Gdiplus::REAL y, Gdiplus::REAL w, Gdiplus::REAL h) noexcept {
    RECT rc{};
    rc.left = static_cast<LONG>(std::lround(x));
    rc.top = static_cast<LONG>(std::lround(y));
    rc.right = static_cast<LONG>(std::lround(x + w));
    rc.bottom = static_cast<LONG>(std::lround(y + h));
    return rc;
}

} // namespace detail

inline bool LoadProductConfigIni(ProductConfigState& outCfg, const wchar_t* override_path = nullptr) {
    ProductConfigState loaded;
    std::wstring path = detail::ResolveLoadIniPath(override_path);
    if (path.empty()) {
        outCfg = loaded;
        return false;
    }

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) {
        outCfg = loaded;
        return false;
    }
    std::fseek(fp, 0, SEEK_END);
    long fsz = std::ftell(fp);
    std::fseek(fp, 0, SEEK_SET);
    if (fsz <= 0 || fsz > 1024 * 64) {
        std::fclose(fp);
        outCfg = loaded;
        return false;
    }
    std::string raw(static_cast<size_t>(fsz), '\0');
    size_t nread = std::fread(raw.data(), 1, static_cast<size_t>(fsz), fp);
    std::fclose(fp);
    raw.resize(nread);

    // Strip optional UTF-8 BOM
    if (raw.size() >= 3 &&
        static_cast<unsigned char>(raw[0]) == 0xEF &&
        static_cast<unsigned char>(raw[1]) == 0xBB &&
        static_cast<unsigned char>(raw[2]) == 0xBF) {
        raw.erase(0, 3);
    }

    std::wstring text = detail::Utf8ToWide(raw);
    size_t pos = 0;
    while (pos < text.size()) {
        size_t eol = text.find(L'\n', pos);
        if (eol == std::wstring::npos) eol = text.size();
        std::wstring line = detail::TrimW(text.substr(pos, eol - pos));
        pos = eol + 1;

        if (line.empty() || line[0] == L'[' || line[0] == L';' || line[0] == L'#') {
            continue;
        }
        size_t eq = line.find(L'=');
        if (eq == std::wstring::npos) continue;
        std::wstring key = detail::TrimW(line.substr(0, eq));
        std::wstring val = detail::TrimW(line.substr(eq + 1));

        if (key == L"selected_product_idx") {
            int idx = detail::ParseIntSafeW(val, loaded.selected_product_idx);
            if (idx >= 0 && idx < kProductCount) {
                loaded.selected_product_idx = idx;
            }
        } else if (key == L"mod_shell_cad") {
            loaded.mod_shell_cad = detail::ParseBoolW(val, loaded.mod_shell_cad);
        } else if (key == L"mod_lead_twist") {
            loaded.mod_lead_twist = detail::ParseBoolW(val, loaded.mod_lead_twist);
        } else if (key == L"mod_scale_sens") {
            loaded.mod_scale_sens = detail::ParseBoolW(val, loaded.mod_scale_sens);
        } else if (key == L"mod_cd_trench") {
            loaded.mod_cd_trench = detail::ParseBoolW(val, loaded.mod_cd_trench);
        } else if (key == L"show_on_startup") {
            loaded.show_on_startup = detail::ParseBoolW(val, loaded.show_on_startup);
        }
    }

    outCfg = loaded;
    return true;
}

inline bool SaveProductConfigIni(const ProductConfigState& cfg, const wchar_t* override_path = nullptr) {
    if (override_path && override_path[0]) {
        return detail::TryWriteIniFile(std::wstring(override_path), cfg);
    }
    std::wstring exe_ini = detail::GetExeDirConfigPath();
    if (!exe_ini.empty() && detail::TryWriteIniFile(exe_ini, cfg)) {
        return true;
    }
    std::wstring app_ini = detail::GetAppDataConfigPath();
    if (!app_ini.empty() && detail::TryWriteIniFile(app_ini, cfg)) {
        return true;
    }
    return false;
}

namespace detail {
inline std::wstring ResolveDirOrIniFile(const std::wstring& dirOrIni) {
    if (dirOrIni.empty()) return std::wstring();
    if (dirOrIni.size() >= 4) {
        const std::wstring tail = dirOrIni.substr(dirOrIni.size() - 4);
        if (tail == L".ini" || tail == L".INI") {
            return dirOrIni;
        }
    }
    std::wstring p = dirOrIni;
    if (p.back() != L'\\' && p.back() != L'/') p.push_back(L'\\');
    p += L"portable_product_config.ini";
    return p;
}
} // namespace detail

inline bool LoadProductConfigIni(const std::wstring& exeDirOrIni, ProductConfigState& outCfg) {
    if (exeDirOrIni.empty()) {
        return LoadProductConfigIni(outCfg, nullptr);
    }
    std::wstring candidate = detail::ResolveDirOrIniFile(exeDirOrIni);
    if (!candidate.empty() && m11::portable::FileExistsW(candidate)) {
        return LoadProductConfigIni(outCfg, candidate.c_str());
    }
    return LoadProductConfigIni(outCfg, nullptr);
}

inline bool SaveProductConfigIni(const std::wstring& exeDirOrIni, const ProductConfigState& cfg) {
    std::wstring candidate = detail::ResolveDirOrIniFile(exeDirOrIni);
    if (!candidate.empty() && detail::TryWriteIniFile(candidate, cfg)) {
        return true;
    }
    return SaveProductConfigIni(cfg, nullptr);
}

inline ProductConfigLayout RenderProductConfigToGraphics(Gdiplus::Graphics& g,
                                                         int cw,
                                                         int ch,
                                                         const ProductConfigState& cfg,
                                                         double dpi = 1.0,
                                                         const ProductConfigHover& hover = {},
                                                         bool dark_theme = false) {
    ProductConfigLayout layout{};
    if (cw <= 0 || ch <= 0) return layout;

    const Gdiplus::REAL W = static_cast<Gdiplus::REAL>(cw);
    const Gdiplus::REAL H = static_cast<Gdiplus::REAL>(ch);
    const Gdiplus::REAL sc = static_cast<Gdiplus::REAL>(std::max(0.75, dpi));
    const Gdiplus::REAL fitScale = (std::min)(W / 1080.0f, H / 720.0f);
    const Gdiplus::REAL s = (std::min)(sc, (std::max)(0.62f, fitScale));

    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

    const Gdiplus::REAL sidebar_w = std::clamp(W * 0.285f, 220.0f * s, 360.0f * s);
    const Gdiplus::REAL split_x = W - sidebar_w;
    const Gdiplus::REAL footer_h = std::clamp(H * 0.195f, 112.0f * s, 168.0f * s);
    const Gdiplus::REAL footer_y = H - footer_h;

    // 1. Backgrounds (Light reference palette or Stage 24 Dark Slate theme)
    Gdiplus::SolidBrush main_bg(dark_theme ? Gdiplus::Color(255, 27, 36, 48)
                                           : Gdiplus::Color(255, 214, 214, 214));
    Gdiplus::SolidBrush side_bg(dark_theme ? Gdiplus::Color(255, 21, 29, 40)
                                           : Gdiplus::Color(255, 189, 189, 189));
    Gdiplus::SolidBrush foot_bg(dark_theme ? Gdiplus::Color(255, 34, 45, 58)
                                           : Gdiplus::Color(255, 226, 226, 226));

    g.FillRectangle(&main_bg, 0.0f, 0.0f, split_x, H);
    g.FillRectangle(&side_bg, split_x, 0.0f, sidebar_w, footer_y);
    g.FillRectangle(&foot_bg, split_x, footer_y, sidebar_w, footer_h);

    // Crisp section divider lines
    Gdiplus::Pen sep_pen(dark_theme ? Gdiplus::Color(255, 51, 65, 85) : Gdiplus::Color(255, 165, 165, 165),
                         static_cast<Gdiplus::REAL>(std::max(1.0f, 1.0f * s)));
    g.DrawLine(&sep_pen, split_x, 0.0f, split_x, H);
    g.DrawLine(&sep_pen, 16.0f * s, footer_y, W, footer_y);

    // Proportional Typography scaled by s = min(sc, max(0.62, fitScale))
    Gdiplus::FontFamily ff(L"Microsoft YaHei UI");
    Gdiplus::Font hdr_font(&ff, 14.5f * s, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font cat_font(&ff, 11.4f * s, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font tile_brand_font(&ff, 9.6f * s, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font tile_ed_font(&ff, 10.6f * s, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font desc_title_font(&ff, 12.0f * s, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font desc_body_font(&ff, 11.2f * s, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font mod_title_font(&ff, 11.5f * s, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font mod_desc_font(&ff, 10.2f * s, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font chk_font(&ff, 11.0f * s, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    Gdiplus::Font btn_font(&ff, 12.8f * s, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

    Gdiplus::SolidBrush text_dark(dark_theme ? Gdiplus::Color(255, 230, 238, 248)
                                             : Gdiplus::Color(255, 24, 28, 32));
    Gdiplus::SolidBrush text_tile(Gdiplus::Color(255, 16, 26, 33));
    Gdiplus::SolidBrush text_btn(Gdiplus::Color(255, 16, 26, 33));
    Gdiplus::SolidBrush text_muted(dark_theme ? Gdiplus::Color(255, 159, 176, 199)
                                              : Gdiplus::Color(255, 48, 52, 58));

    Gdiplus::StringFormat sf_left;
    sf_left.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_left.SetLineAlignment(Gdiplus::StringAlignmentNear);
    sf_left.SetTrimming(Gdiplus::StringTrimmingEllipsisWord);

    Gdiplus::StringFormat sf_vcenter_left;
    sf_vcenter_left.SetAlignment(Gdiplus::StringAlignmentNear);
    sf_vcenter_left.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_vcenter_left.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);

    Gdiplus::StringFormat sf_center;
    sf_center.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf_center.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    sf_center.SetTrimming(Gdiplus::StringTrimmingNone);

    // 2. Left Main Section: Header + 7 Instrument Rows + 24 Product Tiles
    const bool en_ui = m11::i18n::IsEnglish();
    const Gdiplus::REAL pad_l = 16.0f * s;
    const Gdiplus::REAL pad_r = 14.0f * s;
    g.DrawString(en_ui ? L"Choose Product" : L"选择产品", -1, &hdr_font, Gdiplus::PointF(pad_l, 12.0f * s), &sf_left, &text_dark);

    const Gdiplus::REAL grid_top = 42.0f * s;
    const Gdiplus::REAL grid_bot = footer_y - 10.0f * s;
    const Gdiplus::REAL avail_grid_h = std::max(120.0f * s, grid_bot - grid_top);

    // Total 8 tile sub-rows across 7 instrument rows (Row 3 has 2 sub-rows)
    const Gdiplus::REAL row_gap = std::clamp(avail_grid_h * 0.017f, 5.0f * s, 11.0f * s);
    const Gdiplus::REAL subrow_gap = 5.0f * s;
    const Gdiplus::REAL unit_h = (avail_grid_h - 6.0f * row_gap - subrow_gap) / 8.0f;
    const Gdiplus::REAL tile_h = std::clamp(unit_h, 34.0f * s, 56.0f * s);

    const Gdiplus::REAL icon_x = pad_l + 20.0f * s;
    const Gdiplus::REAL icon_sz = std::clamp(tile_h * 0.84f, 28.0f * s, 46.0f * s);
    const Gdiplus::REAL cat_x = pad_l + 46.0f * s;
    const Gdiplus::REAL cat_w = std::clamp((split_x - pad_l) * 0.145f, 88.0f * s, 118.0f * s);
    const Gdiplus::REAL tiles_x = cat_x + cat_w + 4.0f * s;
    const Gdiplus::REAL tile_gap_x = 8.0f * s;
    const Gdiplus::REAL tiles_avail_w = std::max(200.0f * s, split_x - pad_r - tiles_x);
    const Gdiplus::REAL tile_w = (tiles_avail_w - 3.0f * tile_gap_x) / 4.0f;

    Gdiplus::REAL cur_y = grid_top;
    for (int r = 0; r < kRowCount; ++r) {
        const ProductRowInfo& rowInfo = kProductRows[static_cast<size_t>(r)];
        const Gdiplus::REAL block_h = rowInfo.subrow_count == 2
                                          ? (2.0f * tile_h + subrow_gap)
                                          : tile_h;

        // Draw crisp teal/cyan isometric vector icon & category label centered vertically on this row block
        detail::DrawInstrumentIcon(g, r, icon_x, cur_y + block_h * 0.5f, icon_sz, s, dark_theme);
        Gdiplus::RectF cat_rc(cat_x, cur_y, cat_w, block_h);
        g.DrawString(LocalizedRowLabel(r, en_ui), -1, &cat_font, cat_rc, &sf_vcenter_left, &text_dark);

        // Draw tiles belonging to this row
        for (int i = 0; i < kProductCount; ++i) {
            const ProductInfo& p = kProductCatalog[static_cast<size_t>(i)];
            if (p.row != r) continue;

            const Gdiplus::REAL tx = tiles_x + static_cast<Gdiplus::REAL>(p.col) * (tile_w + tile_gap_x);
            const Gdiplus::REAL ty = cur_y + static_cast<Gdiplus::REAL>(p.subrow) * (tile_h + subrow_gap);
            layout.tile_rects[i] = detail::ToRect(tx, ty, tile_w, tile_h);

            const bool selected = (cfg.selected_product_idx == i);
            const bool is_hovered = (hover.kind == HoverTargetKind::ProductTile && hover.index == i);

            Gdiplus::Color fill_col;
            if (selected) {
                fill_col = is_hovered ? Gdiplus::Color(255, 255, 215, 45)
                                      : Gdiplus::Color(255, 255, 202, 8);   // #FFCA08
            } else if (p.muted_tile) {
                fill_col = is_hovered ? Gdiplus::Color(255, 108, 184, 204)
                                      : Gdiplus::Color(255, 87, 168, 189);  // #57A8BD
            } else {
                fill_col = is_hovered ? Gdiplus::Color(255, 45, 168, 201)
                                      : Gdiplus::Color(255, 32, 148, 179);  // #2094B3
            }

            Gdiplus::SolidBrush tile_brush(fill_col);
            g.FillRectangle(&tile_brush, tx, ty, tile_w, tile_h);

            if (is_hovered && !selected) {
                Gdiplus::Pen hov_pen(Gdiplus::Color(160, 230, 245, 255), static_cast<Gdiplus::REAL>(std::max(1.0f, 1.2f * s)));
                g.DrawRectangle(&hov_pen, tx + 0.5f, ty + 0.5f, tile_w - 1.0f, tile_h - 1.0f);
            }

            // Centered wrapped text inside tile so MountainsSpectral® / 3-line editions never clip or overlap
            const Gdiplus::REAL inner_pad = 3.0f * s;
            const Gdiplus::REAL brand_h = tile_h * 0.44f;
            Gdiplus::RectF brand_rc(tx + inner_pad, ty + 2.0f * s, tile_w - 2.0f * inner_pad, brand_h);
            Gdiplus::RectF ed_rc(tx + inner_pad, ty + brand_h, tile_w - 2.0f * inner_pad, tile_h - brand_h - 2.0f * s);
            g.DrawString(p.brand, -1, &tile_brand_font, brand_rc, &sf_center, &text_tile);
            g.DrawString(p.edition, -1, &tile_ed_font, ed_rc, &sf_center, &text_tile);
        }

        cur_y += block_h + row_gap;
    }

    // 3. Bottom-Left Description Block ("描述" / "Description")
    const ProductInfo& activeProd = GetProductInfo(cfg.selected_product_idx);
    const Gdiplus::REAL desc_top = footer_y + 10.0f * s;
    g.DrawString(en_ui ? L"Description" : L"描述", -1, &hdr_font, Gdiplus::PointF(pad_l, desc_top), &sf_left, &text_dark);

    const Gdiplus::REAL desc_content_y = desc_top + 24.0f * s;
    const Gdiplus::REAL desc_name_w = std::clamp((split_x - pad_l) * 0.24f, 125.0f * s, 190.0f * s);
    Gdiplus::RectF active_name_rc(pad_l, desc_content_y, desc_name_w, footer_h - 32.0f * s);
    g.DrawString(activeProd.full_name, -1, &desc_title_font, active_name_rc, &sf_left, &text_dark);

    const Gdiplus::REAL desc_body_x = pad_l + desc_name_w + 10.0f * s;
    Gdiplus::RectF active_desc_rc(desc_body_x, desc_content_y, split_x - pad_r - desc_body_x, footer_h - 30.0f * s);
    g.DrawString(LocalizedProductDesc(cfg.selected_product_idx, en_ui), -1, &desc_body_font, active_desc_rc, &sf_left, &text_dark);

    // 4. Right Top Sidebar: "可选模块" / "Optional Modules"
    const Gdiplus::REAL side_pad_l = split_x + 14.0f * s;
    const Gdiplus::REAL side_pad_r = 14.0f * s;
    const Gdiplus::REAL side_inner_w = sidebar_w - 28.0f * s;
    g.DrawString(en_ui ? L"Optional Modules" : L"可选模块", -1, &hdr_font, Gdiplus::PointF(side_pad_l, 12.0f * s), &sf_left, &text_dark);

    const Gdiplus::REAL chk_sz = 13.5f * s;
    const Gdiplus::REAL mod_text_x = side_pad_l + chk_sz + 8.0f * s;
    const Gdiplus::REAL mod_text_w = std::max(80.0f * s, W - side_pad_r - mod_text_x);
    Gdiplus::REAL mod_y = 46.0f * s;
    const Gdiplus::REAL mod_step = std::max(58.0f * s, (footer_y - mod_y - 8.0f * s) / 4.0f);

    for (int m = 0; m < kModuleCount; ++m) {
        const bool* pVal = cfg.module_ptr(m);
        const bool checked = pVal ? *pVal : false;
        const bool hovered = (hover.kind == HoverTargetKind::Module && hover.index == m);

        layout.mod_rects[m] = detail::ToRect(side_pad_l - 4.0f * s, mod_y - 3.0f * s,
                                             side_inner_w + 8.0f * s, mod_step - 6.0f * s);

        Gdiplus::RectF box(side_pad_l, mod_y + 1.5f * s, chk_sz, chk_sz);
        detail::DrawCustomCheckbox(g, box, checked, hovered, s, dark_theme);

        Gdiplus::RectF title_rc(mod_text_x, mod_y, mod_text_w, 18.0f * s);
        g.DrawString(LocalizedModuleTitle(m, en_ui), -1, &mod_title_font, title_rc, &sf_left, &text_dark);

        Gdiplus::RectF desc_rc(mod_text_x, mod_y + 18.0f * s, mod_text_w, std::max(28.0f * s, mod_step - 21.0f * s));
        g.DrawString(LocalizedModuleDesc(m, en_ui), -1, &mod_desc_font, desc_rc, &sf_left, &text_muted);

        mod_y += mod_step;
    }

    // 5. Right Bottom Footer: [All Modules], [Show this dialog on startup], and wide gold [Launch]
    const Gdiplus::REAL chk_row_h = 19.0f * s;
    const Gdiplus::REAL chk_gap = 4.0f * s;
    const Gdiplus::REAL btn_h = std::clamp(38.0f * s, 30.0f * s, 46.0f * s);
    const Gdiplus::REAL btn_y = H - 10.0f * s - btn_h;
    const Gdiplus::REAL foot_avail = btn_y - footer_y;
    const Gdiplus::REAL chk_top_pad = std::max(8.0f * s, (foot_avail - (chk_row_h * 2.0f + chk_gap + 10.0f * s)) * 0.45f);
    Gdiplus::REAL foot_cur_y = footer_y + chk_top_pad;

    // [所有模块] / [All Modules]
    {
        const bool hovered = (hover.kind == HoverTargetKind::AllModules);
        Gdiplus::RectF box(side_pad_l, foot_cur_y + (chk_row_h - chk_sz) * 0.5f, chk_sz, chk_sz);
        detail::DrawCustomCheckbox(g, box, cfg.all_modules_enabled(), hovered, s, dark_theme);
        Gdiplus::RectF lbl_rc(side_pad_l + chk_sz + 8.0f * s, foot_cur_y, side_inner_w - chk_sz, chk_row_h);
        g.DrawString(en_ui ? L"All Modules" : L"所有模块", -1, &chk_font, lbl_rc, &sf_vcenter_left, &text_dark);
        layout.chk_all_mods_rc = detail::ToRect(side_pad_l - 2.0f * s, foot_cur_y - 1.0f * s, side_inner_w, chk_row_h + 2.0f * s);
    }

    foot_cur_y += chk_row_h + chk_gap;

    // [启动时显示该对话框] / [Show this dialog on startup]
    {
        const bool hovered = (hover.kind == HoverTargetKind::ShowOnStartup);
        Gdiplus::RectF box(side_pad_l, foot_cur_y + (chk_row_h - chk_sz) * 0.5f, chk_sz, chk_sz);
        detail::DrawCustomCheckbox(g, box, cfg.show_on_startup, hovered, s, dark_theme);
        Gdiplus::RectF lbl_rc(side_pad_l + chk_sz + 8.0f * s, foot_cur_y, side_inner_w - chk_sz, chk_row_h);
        g.DrawString(en_ui ? L"Show this dialog on startup" : L"启动时显示该对话框", -1, &chk_font, lbl_rc, &sf_vcenter_left, &text_dark);
        layout.chk_startup_rc = detail::ToRect(side_pad_l - 2.0f * s, foot_cur_y - 1.0f * s, side_inner_w, chk_row_h + 2.0f * s);
    }

    // Wide gold [启动软件] / [Launch] button
    const Gdiplus::RectF btn_rc(side_pad_l, btn_y, side_inner_w, btn_h);
    layout.btn_launch_rc = detail::ToRect(btn_rc.X, btn_rc.Y, btn_rc.Width, btn_rc.Height);

    const bool btn_hov = (hover.kind == HoverTargetKind::LaunchButton);
    Gdiplus::SolidBrush btn_brush(btn_hov ? Gdiplus::Color(255, 255, 214, 48)
                                          : Gdiplus::Color(255, 255, 202, 8)); // #FFCA08
    g.FillRectangle(&btn_brush, btn_rc);
    if (btn_hov) {
        Gdiplus::Pen btn_border(Gdiplus::Color(150, 140, 105, 0), static_cast<Gdiplus::REAL>(std::max(1.0f, 1.0f * s)));
        g.DrawRectangle(&btn_border, btn_rc.X + 0.5f, btn_rc.Y + 0.5f, btn_rc.Width - 1.0f, btn_rc.Height - 1.0f);
    }
    g.DrawString(en_ui ? L"Launch" : L"启动软件", -1, &btn_font, btn_rc, &sf_center, &text_btn);

    return layout;
}

inline ProductConfigHover HitTestProductConfigLayout(const ProductConfigLayout& layout, int mx, int my) noexcept {
    POINT pt{ mx, my };
    for (int i = 0; i < kProductCount; ++i) {
        if (::PtInRect(&layout.tile_rects[i], pt)) {
            return { HoverTargetKind::ProductTile, i };
        }
    }
    for (int m = 0; m < kModuleCount; ++m) {
        if (::PtInRect(&layout.mod_rects[m], pt)) {
            return { HoverTargetKind::Module, m };
        }
    }
    if (::PtInRect(&layout.chk_all_mods_rc, pt)) {
        return { HoverTargetKind::AllModules, 0 };
    }
    if (::PtInRect(&layout.chk_startup_rc, pt)) {
        return { HoverTargetKind::ShowOnStartup, 0 };
    }
    if (::PtInRect(&layout.btn_launch_rc, pt)) {
        return { HoverTargetKind::LaunchButton, 0 };
    }
    return { HoverTargetKind::None, -1 };
}

inline bool RenderProductConfigToDC(HDC hdc,
                                    int cw,
                                    int ch,
                                    const ProductConfigState& cfg,
                                    ProductConfigLayout& outLayout,
                                    double dpi = 1.0,
                                    const ProductConfigHover& hover = {},
                                    bool dark_theme = false) {
    if (!hdc || cw <= 0 || ch <= 0) return false;
    detail::EnsureGdiplusStarted();
    Gdiplus::Graphics g(hdc);
    outLayout = RenderProductConfigToGraphics(g, cw, ch, cfg, dpi, hover, dark_theme);
    return true;
}

inline void RenderProductConfigPanel(Gdiplus::Graphics& g,
                                     int cw,
                                     int ch,
                                     const ProductConfigState& cfg,
                                     ProductConfigLayout& outLayout,
                                     double dpi = 1.0,
                                     const ProductConfigHover& hover = {},
                                     bool dark_theme = false) {
    outLayout = RenderProductConfigToGraphics(g, cw, ch, cfg, dpi, hover, dark_theme);
}

inline bool RenderProductConfigPanel(HDC hdc,
                                     int cw,
                                     int ch,
                                     const ProductConfigState& cfg,
                                     ProductConfigLayout& outLayout,
                                     double dpi = 1.0,
                                     const ProductConfigHover& hover = {},
                                     bool dark_theme = false) {
    return RenderProductConfigToDC(hdc, cw, ch, cfg, outLayout, dpi, hover, dark_theme);
}

inline void RenderProductConfigPanel(Gdiplus::Graphics& g,
                                     int cw,
                                     int ch,
                                     const ProductConfigState& cfg,
                                     double dpi = 1.0,
                                     bool dark_theme = false) {
    ProductConfigLayout tmp{};
    (void)RenderProductConfigToGraphics(g, cw, ch, cfg, dpi, {}, dark_theme);
}

inline bool RenderProductConfigPanel(HDC hdc,
                                     int cw,
                                     int ch,
                                     const ProductConfigState& cfg,
                                     double dpi = 1.0,
                                     bool dark_theme = false) {
    ProductConfigLayout tmp{};
    return RenderProductConfigToDC(hdc, cw, ch, cfg, tmp, dpi, {}, dark_theme);
}

// ============================================================================
// Stage 22D: True 24-Product Persona & Optional Module Command Gating
// ============================================================================

namespace detail {

inline bool IsCoreAlwaysAllowedCmd(unsigned int cmdId) noexcept {
    // File/Doc/Page/Edit/Illust/Studiable (4001..4199) except Multichannel (4151)
    if (cmdId >= 4001u && cmdId <= 4199u) {
        return cmdId != 4151u;
    }
    // Results / SmartFlow / View / Help / Context Visuals / Recent (4400..4999)
    if (cmdId >= 4400u && cmdId <= 4999u) {
        return true;
    }
    return false;
}

inline int OptionalModuleIndexForCmd(unsigned int cmdId) noexcept {
    switch (cmdId) {
    case 4328u: return 0; // CMD_STUDY_SHELL_CAD
    case 4324u: return 1; // CMD_STUDY_LEAD_TWIST
    case 4310u: return 2; // CMD_STUDY_SCALE_SENS
    case 4327u: return 3; // CMD_STUDY_CD_TRENCH
    default: return -1;
    }
}

} // namespace detail

inline bool IsCommandAllowedByProductPersona(unsigned int cmdId, const ProductConfigState& cfg) noexcept {
    // 1. Optional module gating (always checked regardless of selected product)
    const int modIdx = detail::OptionalModuleIndexForCmd(cmdId);
    if (modIdx >= 0) {
        const bool* modPtr = cfg.module_ptr(modIdx);
        if (modPtr && !*modPtr) {
            return false;
        }
    }

    const int idx = (cfg.selected_product_idx >= 0 && cfg.selected_product_idx < kProductCount)
        ? cfg.selected_product_idx
        : 23;

    // 2. Fast path: MountainsLab(R) Premium unlocks 100% of commands (subject to optional modules above)
    if (idx == 23) {
        return true;
    }

    // 3. Core document/page/view/help/context-visual commands are never blocked
    if (detail::IsCoreAlwaysAllowedCmd(cmdId)) {
        return true;
    }

    // 4. Per-instrument-family and tier gating (idx = 0..22)
    // 4A. MountainsMap(R) Profile (idx == 0): 2D profile only
    if (idx == 0) {
        switch (cmdId) {
        case 4151u: // Multichannel
        case 4200u: // Rotate 90
        case 4216u: // Tip Deconvolution
        case 4226u: // Extract Area
        case 4227u: // Stitching
        case 4301u: // 3D View
        case 4302u: // Colocalization
        case 4308u: // Particles
        case 4309u: // Pores
        case 4310u: // Scale-Sensitive Analysis
        case 4311u: // Slope Distribution
        case 4313u: // Isotropy
        case 4315u: // Volume Parameters
        case 4322u: // ACF
        case 4323u: // Waterfall
        case 4324u: // Lead / Twist
        case 4327u: // CD & Trenches
        case 4328u: // Shell CAD Compare
        case 4329u: // SEM 3D Reconstruction
        case 4330u: // SEM Colorize
        case 4331u: // AFM Force Curve
        case 4332u: // Fiber Analysis
        case 4334u: // Force Volume
        case 4335u: // Tomography
            return false;
        default:
            return true;
        }
    }

    // 4B. MountainsMap(R) Topography / Imaging / Expert / Premium (idx = 1..4)
    if (idx >= 1 && idx <= 4) {
        switch (cmdId) {
        case 4329u: // SEM 3D
        case 4330u: // SEM Colorize
        case 4331u: // AFM Force Curve
        case 4334u: // Force Volume
        case 4335u: // Tomography
            return false;
        case 4302u: // Colocalization
            return idx >= 2;
        case 4308u: // Particles
        case 4309u: // Pores
        case 4323u: // Waterfall
        case 4325u: // Motif
        case 4332u: // Fiber Analysis
            return idx >= 3;
        case 4333u: // Thickness
        case 4151u: // Multichannel
            return idx >= 4;
        default:
            return true;
        }
    }

    // 4C. MountainsSEM(R) Color / Image Analysis / Expert / Premium (idx = 5..8)
    if (idx >= 5 && idx <= 8) {
        switch (cmdId) {
        case 4330u: // SEM Colorize
            return true;
        case 4308u: // Particles
        case 4309u: // Pores
        case 4332u: // Fiber Analysis
            return idx >= 6;
        case 4329u: // SEM 3D Reconstruction
        case 4301u: // 3D View
            return idx >= 7;
        case 4335u: // Tomography
        case 4302u: // Colocalization
        case 4310u: // Scale-Sensitive Analysis
            return idx >= 8;
        case 4331u: // AFM Force Curve
        case 4334u: // Force Volume
        case 4324u: // Lead / Twist
        case 4333u: // Thickness
        case 4151u: // Multichannel
            return false;
        default:
            return true;
        }
    }

    // 4D. MountainsSPIP(R) Starter/Expert/Academic/Premium + Nanospectral (idx = 9..14)
    if (idx >= 9 && idx <= 14) {
        switch (cmdId) {
        case 4216u: // Tip Deconvolution
            return true;
        case 4331u: // AFM Force Curve
        case 4332u: // Fiber Analysis
            return idx >= 10;
        case 4334u: // Force Volume
            return idx >= 11;
        case 4151u: // Multichannel
        case 4302u: // Colocalization
            return idx >= 12;
        case 4335u: // Nanospectral Cube / Tomography
            return idx == 14;
        case 4329u: // SEM 3D
        case 4330u: // SEM Colorize
        case 4324u: // Lead / Twist
        case 4333u: // Thickness
            return false;
        default:
            return true;
        }
    }

    // 4E. MountainsSpectral(R) Analyze / Correlate / Expert / Premium (idx = 15..18)
    if (idx >= 15 && idx <= 18) {
        switch (cmdId) {
        case 4151u: // Multichannel
            return true;
        case 4302u: // Colocalization
            return idx >= 16;
        case 4335u: // Tomography / Spectral Cube
            return idx >= 17;
        case 4329u: // SEM 3D
        case 4331u: // AFM Force Curve
        case 4334u: // Force Volume
        case 4324u: // Lead / Twist
        case 4333u: // Thickness
            return false;
        default:
            return true;
        }
    }

    // 4F. MountainsImage(R) Starter / Expert / Premium (idx = 19..21)
    if (idx >= 19 && idx <= 21) {
        switch (cmdId) {
        case 4330u: // Colorize
            return true;
        case 4308u: // Particles
        case 4309u: // Pores
            return idx >= 20;
        case 4332u: // Fiber Analysis
        case 4227u: // Stitching
            return idx >= 21;
        case 4329u: // SEM 3D
        case 4331u: // AFM Force Curve
        case 4334u: // Force Volume
        case 4335u: // Tomography
        case 4328u: // Shell CAD Compare
        case 4324u: // Lead / Twist
        case 4333u: // Thickness
        case 4151u: // Multichannel
            return false;
        default:
            return true;
        }
    }

    // 4G. MountainsLab(R) Expert (idx == 22): multi-instrument core enabled; reserves 4333..4335 for Premium
    switch (cmdId) {
    case 4333u: // Thickness
    case 4334u: // Force Volume
    case 4335u: // Tomography
        return false;
    default:
        return true;
    }
}

inline std::wstring GetPersonaBlockedReason(unsigned int cmdId, const ProductConfigState& cfg) {
    if (IsCommandAllowedByProductPersona(cmdId, cfg)) {
        return std::wstring();
    }

    const int modIdx = detail::OptionalModuleIndexForCmd(cmdId);
    if (modIdx >= 0) {
        const bool* modPtr = cfg.module_ptr(modIdx);
        if (modPtr && !*modPtr) {
            const OptionalModuleInfo& mi = kOptionalModules[static_cast<size_t>(modIdx)];
            return std::wstring(L"该功能需启用可选模块「") + mi.title +
                   L"」（可在“帮助 -> 选择产品”中勾选启用）";
        }
    }

    const ProductInfo& prod = GetProductInfo(cfg.selected_product_idx);
    if (cmdId == 4333u || cmdId == 4334u || cmdId == 4335u) {
        return std::wstring(L"当前产品版本 (") + prod.full_name +
               L") 未包含该高级研究模块，请切换至支持该仪器族的高阶版本或 MountainsLab\u00AE Premium";
    }
    return std::wstring(L"当前产品版本 (") + prod.full_name +
           L") 未解锁该分析功能，请在“帮助 -> 选择产品”中切换产品配置";
}

} // namespace m11::product
