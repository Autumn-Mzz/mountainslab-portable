#pragma once
// Auto-generated MountainsLab Premium 11 SmartFlow, Spatial Filter & Sample Catalog
// Encoding: UTF-8

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>

namespace m11::res {

enum class SmartFlowStudiableType : int {
    Surface = 0,
    Profile = 1,
    RGBIntensitySurface = 2,
    ParametricForceCurve = 3,
    ParametricForceVolume = 4,
    SeriesOfParametricForceCurve = 5,
};

struct SmartFlowPreset {
    const wchar_t* id;
    const wchar_t* name;
    const wchar_t* name_zh;
    SmartFlowStudiableType studiable_type;
    const wchar_t* studiable_type_name;
    const wchar_t* tooltip;
    const wchar_t* tooltip_zh;
    const wchar_t* original_icon_file;
    const wchar_t* local_icon_path;
    const wchar_t* dark_icon_path;
    const wchar_t* xml_path;
    const wchar_t* mnt_path;
    bool associated_with_studiable_type;
    bool open_with_operator_dlg;
    bool reset_operator_results;
    bool display_in_toolbar;
};

inline constexpr int kSmartFlowPresetCount = 9;
inline constexpr SmartFlowPreset kSmartFlowPresets[9] = {
    {
        L"single_force_curve_pre-processing", L"Single force curve pre-processing", L"单条力曲线预处理",
        SmartFlowStudiableType::ParametricForceCurve, L"ParametricForceCurve",
        L"SmartFlow including the following analysis steps: Filter noise, normalize the force curve, calibrate the force curve constants.",
        L"执行以下分析步骤的 SmartFlow：噪声滤波、力曲线归一化、力曲线常数标定。",
        L"Single force curve pre-processing.ico", L"", L"",
        L"assets\\smartflow\\Single force curve pre-processing.xml", L"",
        true, false, false, true
    },
    {
        L"force_volume_pre-processing", L"Force volume pre-processing", L"力体积数据预处理",
        SmartFlowStudiableType::ParametricForceVolume, L"ParametricForceVolume",
        L"SmartFlow including the following analysis steps: Filter noise, normalize the force curve, calibrate the force curve constants.",
        L"执行以下分析步骤的 SmartFlow：噪声滤波、力曲线归一化、力曲线常数标定。",
        L"Force volume pre-processing.ico", L"", L"",
        L"assets\\smartflow\\Force volume pre-processing.xml", L"",
        true, false, false, true
    },
    {
        L"roughness_analysis", L"Roughness analysis", L"轮廓粗糙度分析",
        SmartFlowStudiableType::Profile, L"Profile",
        L"SmartFlow including the following analysis steps: Analyze the depths distribution of the profile using an Abbott-Firestone study, on an extracted portion that you can define with the mouse. Display general information about the profile by inserting its identity card.",
        L"在可鼠标框选的局部提取段上通过 Abbott-Firestone 研究分析轮廓深度分布，并插入轮廓身份证显示基本信息。",
        L"Roughness analysis.ico", L"", L"",
        L"assets\\smartflow\\Roughness analysis.xml", L"",
        true, false, false, true
    },
    {
        L"3d_view_and_channel_extraction", L"3D view and channel extraction", L"3D 视图与多通道提取",
        SmartFlowStudiableType::RGBIntensitySurface, L"RGBIntensitySurface",
        L"Macro allowing you to load your surface+image file as a single studiable in the document, as well as in the form of three individual studiables (topography layer, intensity layer and color image).",
        L"将表面+图像文件作为单一研究对象加载到文档中，同时拆分显示地形层、强度层与真彩色图像三个独立研究对象。",
        L"3D view and channel extraction.ico", L"", L"",
        L"assets\\smartflow\\3D view and channel extraction.xml", L"",
        true, false, false, true
    },
    {
        L"series_of_force_curves_pre-processing", L"Series of force curves pre-processing", L"系列力曲线预处理",
        SmartFlowStudiableType::SeriesOfParametricForceCurve, L"SeriesOfParametricForceCurve",
        L"SmartFlow including the following analysis steps: Filter noise, normalize the force curve, calibrate the force curve constants.",
        L"执行以下分析步骤的 SmartFlow：噪声滤波、力曲线归一化、力曲线常数标定。",
        L"Series of force curves pre-processing.ico", L"", L"",
        L"assets\\smartflow\\Series of force curves pre-processing.xml", L"",
        true, false, false, true
    },
    {
        L"basic_texture_analysis", L"Basic texture analysis", L"基础表面纹理分析",
        SmartFlowStudiableType::Surface, L"Surface",
        L"SmartFlow including the following analysis steps: Display the surface, analyze its height distribution using the Abbott-Firestone curve study, display a table containing height and functional parameters, extract a profile (whose position you can modify using the mouse).",
        L"显示表面伪色图，使用 Abbott-Firestone 承载率曲线分析高度分布，生成高度与功能参数表，并提取可交互调整位置的剖面轮廓。",
        L"Basic texture analysis.ico", L"", L"",
        L"assets\\smartflow\\Basic texture analysis.xml", L"",
        true, false, false, true
    },
    {
        L"daimler_lead_twist_analysis", L"Daimler Lead (Twist) analysis", L"戴姆勒导程 (Twist) 纹理方向分析",
        SmartFlowStudiableType::Surface, L"Surface",
        L"Analyze texture orientation in order to evaluate the leak-tightness and the oil consumption of rotating or moving mechanical components, according to a 2009 Mercedes-Benz engineering standard.",
        L"依据 2009 Mercedes-Benz 工程标准分析表面纹理方向，以评估旋转或往复机械零部件的密封性与油耗特性。",
        L"Daimler Lead (Twist) analysis.ico", L"", L"",
        L"assets\\smartflow\\Daimler Lead (Twist) analysis.xml", L"",
        true, false, false, true
    },
    {
        L"profile_extraction_and_analysis", L"Profile extraction and analysis", L"剖面提取与轮廓分析",
        SmartFlowStudiableType::Surface, L"Surface",
        L"SmartFlow including the following analysis steps: Extract a profile (whose position you can modify using the mouse), insert a table containing amplitude, spacing, peak and material ratio parameters, display the waviness and roughness profile and the profile's Abbott-Firestone curve.",
        L"提取可鼠标调整位置的剖面轮廓，生成包含幅度、间距、峰谷及材料比参数的表格，并显示波纹度/粗糙度轮廓与 Abbott-Firestone 曲线。",
        L"Extracted Profile Analysis.ico", L"", L"",
        L"assets\\smartflow\\Profile extraction and analysis.xml", L"",
        true, false, false, true
    },
    {
        L"visualization_of_a_surface", L"Visualization of a surface", L"表面多视图可视化",
        SmartFlowStudiableType::Surface, L"Surface",
        L"SmartFlow including the following analysis steps: Insertion of several different types of studies allowing you to visually represent and analyze your surface, including an interactive 3D view.",
        L"插入多种互补研究视图（含交互式 3D 视图）以全面呈现并分析表面形貌。",
        L"surface macro.ico", L"", L"",
        L"assets\\smartflow\\Visualization of a surface.xml", L"",
        true, false, false, true
    },
};

inline constexpr int kSpatialFilterKernel_0[169] = {
    0, 0, 0, 0, 0, -1, -1, -1, 0, 0, 0, 0, 0,
    0, 0, 0, -1, -1, -2, -2, -2, -1, -1, 0, 0, 0,
    0, 0, -2, -2, -3, -3, -4, -3, -3, -2, -2, 0, 0,
    0, -1, -2, -3, -3, -3, -2, -3, -3, -3, -2, -1, 0,
    0, -1, -3, -3, -1, 4, 6, 4, -1, -3, -3, -1, 0,
    -1, -2, -3, -3, 4, 14, 19, 14, 4, -3, -3, -2, -1,
    -1, -2, -4, -2, 6, 19, 24, 19, 6, -2, -4, -2, -1,
    -1, -2, -3, -3, 4, 14, 19, 14, 4, -3, -3, -2, -1,
    0, -1, -3, -3, -1, 4, 6, 4, -1, -3, -3, -1, 0,
    0, -1, -2, -3, -3, -3, -2, -3, -3, -3, -2, -1, 0,
    0, 0, -2, -2, -3, -3, -4, -3, -3, -2, -2, 0, 0,
    0, 0, 0, -1, -1, -2, -2, -2, -1, -1, 0, 0, 0,
    0, 0, 0, 0, 0, -1, -1, -1, 0, 0, 0, 0, 0,
};

inline constexpr int kSpatialFilterKernel_1[49] = {
    0, 0, -1, -1, -1, 0, 0,
    0, -1, -3, -3, -3, -1, 0,
    -1, -3, 0, 7, 0, -3, -1,
    -1, -3, 7, 24, 7, -3, -1,
    -1, -3, 0, 7, 0, -3, -1,
    0, -1, -3, -3, -3, -1, 0,
    0, 0, -1, -1, -1, 0, 0,
};

struct SpatialFilterPreset {
    const wchar_t* id;
    const wchar_t* name;
    const wchar_t* name_zh;
    int x_size;
    int y_size;
    bool is_system;
    bool is_square;
    double divider;
    const wchar_t* xml_path;
    const int* kernel;
    int kernel_len;
};

inline constexpr int kSpatialFilterPresetCount = 2;
inline constexpr SpatialFilterPreset kSpatialFilterPresets[2] = {
    {
        L"mexican_hat_13x13", L"Mexican hat 13x13", L"墨西哥草帽滤波 13×13",
        13, 13, false, true, 1.0,
        L"assets\\smartflow\\Mexican hat 13x13.xml", kSpatialFilterKernel_0, 169
    },
    {
        L"mexican_hat_7x7", L"Mexican hat 7x7", L"墨西哥草帽滤波 7×7",
        7, 7, true, true, 1.0,
        L"assets\\smartflow\\Mexican hat 7x7.xml", kSpatialFilterKernel_1, 49
    },
};

enum class SampleKind : int {
    SurfaceSur = 0,
    ProfilePro = 1,
    DocumentMnt = 2,
};

enum class SampleSource : int {
    WorkspaceSamples = 0,
    AppDataExamples = 1,
    AppDataTemplates = 2,
    AppDataTutorials = 3,
    SmartFlowTemplates = 4,
    CustomData = 5,
    ProgramDataDigitalSurf = 6,
};

struct SampleFolderSpec {
    SampleSource source;
    const wchar_t* label;
    const wchar_t* label_zh;
    const wchar_t* path_template;
    bool exists_at_probe;
    int sur_count;
    int pro_count;
    int mnt_count;
};

inline constexpr int kSampleFolderCount = 7;
inline constexpr SampleFolderSpec kSampleFolders[7] = {
    { SampleSource::WorkspaceSamples, L"Workspace Samples", L"内置便携样例 (samples)", L"samples", true, 13, 6, 0 },
    { SampleSource::AppDataExamples, L"Example Studiables", L"官方示例研究对象 (Example studiables)", L"", false, 87, 37, 0 },
    { SampleSource::AppDataTemplates, L"Analysis Templates", L"官方分析模板 (Templates)", L"", false, 0, 0, 83 },
    { SampleSource::AppDataTutorials, L"Tutorials", L"官方教程文档 (Tutorials)", L"", false, 0, 0, 8 },
    { SampleSource::SmartFlowTemplates, L"SmartFlow Templates", L"SmartFlow 流程模板", L"assets\\smartflow", true, 0, 0, 9 },
    { SampleSource::CustomData, L"Custom Data", L"安装目录 Custom Data", L"", false, 0, 0, 0 },
    { SampleSource::ProgramDataDigitalSurf, L"Public Samples Data", L"公共案例数据目录", L"", false, 0, 0, 0 },
};

struct SampleCatalogEntry {
    SampleSource source;
    SampleKind kind;
    const wchar_t* filename;
    const wchar_t* rel_path;
    uint64_t size_bytes;
};

inline constexpr int kWorkspaceSampleCount = 19;
inline constexpr SampleCatalogEntry kWorkspaceSamples[19] = {
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"3D Step Height.sur", L"3D Step Height.sur", 262656ULL },
    { SampleSource::WorkspaceSamples, SampleKind::ProfilePro, L"Bearing race.pro", L"Bearing race.pro", 195755ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"CoinHK.sur", L"CoinHK.sur", 262970ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"Collagen fibril topography.sur", L"Collagen fibril topography.sur", 7138ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"Dental Bracket.sur", L"Dental Bracket.sur", 511352ULL },
    { SampleSource::WorkspaceSamples, SampleKind::ProfilePro, L"Fine turning.pro", L"Fine turning.pro", 8525ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"Gold.sur", L"Gold.sur", 474912ULL },
    { SampleSource::WorkspaceSamples, SampleKind::ProfilePro, L"Honing1.pro", L"Honing1.pro", 8578ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"Laser structured steel alloy.sur", L"Laser structured steel alloy.sur", 384108ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"MOEMS component.SUR", L"MOEMS component.SUR", 703756ULL },
    { SampleSource::WorkspaceSamples, SampleKind::ProfilePro, L"Milling.pro", L"Milling.pro", 16551ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"OutliersNMP.sur", L"OutliersNMP.sur", 991610ULL },
    { SampleSource::WorkspaceSamples, SampleKind::ProfilePro, L"Step height standard.pro", L"Step height standard.pro", 23092ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"VLSI.sur", L"VLSI.sur", 131584ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"Wafer back.sur", L"Wafer back.sur", 516640ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"Waffle.sur", L"Waffle.sur", 262729ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"integrated circuit.sur", L"integrated circuit.sur", 131584ULL },
    { SampleSource::WorkspaceSamples, SampleKind::ProfilePro, L"lens-contour.pro", L"lens-contour.pro", 72268ULL },
    { SampleSource::WorkspaceSamples, SampleKind::SurfaceSur, L"nanopillars.sur", L"nanopillars.sur", 836541ULL },
};

inline constexpr int kAppDataExampleCount = 124;
inline constexpr SampleCatalogEntry kAppDataExamples[124] = {
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"3D Step Height.sur", L"3D Step Height.sur", 262656ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"AM-standard-2.sur", L"AM-standard-2.sur", 1708779ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"AM-standard.sur", L"AM-standard.sur", 659029ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Abrasive180.sur", L"Abrasive180.sur", 524800ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Aluminia depositing.sur", L"Aluminia depositing.sur", 2098748ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Automotive part.pro", L"Automotive part.pro", 364689ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Bearing race.pro", L"Bearing race.pro", 195755ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Bioceramic- multi-channel.sur", L"Bioceramic- multi-channel.sur", 634062ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Biological sample.sur", L"Biological sample.sur", 524825ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Bone.sur", L"Bone.sur", 690902ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"CCD radiator.sur", L"CCD radiator.sur", 199117ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"CPI25_07.pro", L"CPI25_07.pro", 370513ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"CoinHK.sur", L"CoinHK.sur", 262970ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Collagen fibril - Series.pro", L"Collagen fibril - Series.pro", 19065ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Collagen fibril Force volume.sur", L"Collagen fibril Force volume.sur", 5544168ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Collagen fibril topography.sur", L"Collagen fibril topography.sur", 7138ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Connector wear-Image.sur", L"Connector wear-Image.sur", 2029693ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Contour standard.pro", L"Contour standard.pro", 56516ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Copper.sur", L"Copper.sur", 453836ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Crankshaft1.pro", L"Crankshaft1.pro", 48916ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Cutting edge.sur", L"Cutting edge.sur", 83307ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Cyl1.sur", L"Cyl1.sur", 792595ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Cyl2.sur", L"Cyl2.sur", 803371ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Cyl3.sur", L"Cyl3.sur", 794757ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Dental Bracket.sur", L"Dental Bracket.sur", 511352ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"EDS-FIB cube small.sur", L"EDS-FIB cube small.sur", 1135526ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"EDS-SEM EDS maps.sur", L"EDS-SEM EDS maps.sur", 7572841ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"EDS-SEM SEM image.sur", L"EDS-SEM SEM image.sur", 792978ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Engraved ring.sur", L"Engraved ring.sur", 920474ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"FRB1_03.pro", L"FRB1_03.pro", 11601ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Fibers.sur", L"Fibers.sur", 2038772ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Fibril MCI.sur", L"Fibril MCI.sur", 2417327ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Fine Standard.pro", L"Fine Standard.pro", 3830ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Fine turning.pro", L"Fine turning.pro", 8525ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Glass laser impact 1.sur", L"Glass laser impact 1.sur", 3870021ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Gold.sur", L"Gold.sur", 474912ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Graphene Abundance maps.sur", L"Graphene Abundance maps.sur", 15049ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Graphene Hyperspectral image.sur", L"Graphene Hyperspectral image.sur", 4211769ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Graphene LM image.sur", L"Graphene LM image.sur", 399713ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Graphene multi-channel profile.pro", L"Graphene multi-channel profile.pro", 6454ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Graphene reference spectra.pro", L"Graphene reference spectra.pro", 15730ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Groove V flanks.sur", L"Groove V flanks.sur", 1262048ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Helix.sur", L"Helix.sur", 8981563ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Hole SPM.sur", L"Hole SPM.sur", 110337ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Hole.sur", L"Hole.sur", 322114ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Honing1.pro", L"Honing1.pro", 8578ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Honing2.pro", L"Honing2.pro", 8274ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Indentation BSD.sur", L"Indentation BSD.sur", 986724ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Ink lines on paper.sur", L"Ink lines on paper.sur", 1815548ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Interior car molded surface.sur", L"Interior car molded surface.sur", 429712ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Jewel.pro", L"Jewel.pro", 344021ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"LCAA_00.pro", L"LCAA_00.pro", 245593ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"LCAC_00.pro", L"LCAC_00.pro", 235693ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Laser impact on glass.sur", L"Laser impact on glass.sur", 553452ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Laser structured steel alloy.sur", L"Laser structured steel alloy.sur", 384108ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Lcaa standard.pro", L"Lcaa standard.pro", 9278ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"LiNbO3 ridge.sur", L"LiNbO3 ridge.sur", 737466ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"MIM surface.sur", L"MIM surface.sur", 189361ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"MOEMS component.SUR", L"MOEMS component.SUR", 703756ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Metal sheet.pro", L"Metal sheet.pro", 2548ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Metallic pipe.sur", L"Metallic pipe.sur", 517500ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Microwave.sur", L"Microwave.sur", 1622577ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Milling.pro", L"Milling.pro", 16551ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Na0.5Bi0.5TiO3-Multilayer.sur", L"Na0.5Bi0.5TiO3-Multilayer.sur", 741786ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Na0.5Bi0.5TiO3.sur", L"Na0.5Bi0.5TiO3.sur", 302681ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Nerve bundle.sur", L"Nerve bundle.sur", 1707001ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Nickel plating-Image.sur", L"Nickel plating-Image.sur", 2034852ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Offset printing.sur", L"Offset printing.sur", 411819ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Optoelectronic component.sur", L"Optoelectronic component.sur", 222014ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"OutliersNMP.sur", L"OutliersNMP.sur", 991610ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"PCB via.sur", L"PCB via.sur", 3115008ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"PGN1_00.pro", L"PGN1_00.pro", 199635ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"PS-PCL.pro", L"PS-PCL.pro", 5744ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Piges.pro", L"Piges.pro", 80669ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Plane Grinding.pro", L"Plane Grinding.pro", 16558ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Plastic series.pro", L"Plastic series.pro", 274397ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Plastic.sur", L"Plastic.sur", 349803ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Polished-240.sur", L"Polished-240.sur", 410144ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Polished-600.sur", L"Polished-600.sur", 413643ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Polystyrene - Series.pro", L"Polystyrene - Series.pro", 26926ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Polystyrene.sur", L"Polystyrene.sur", 1494855ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"RCC18_03.pro", L"RCC18_03.pro", 6931ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Rectified-1.sur", L"Rectified-1.sur", 442369ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Root cells.sur", L"Root cells.sur", 1332556ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Sandpaper 4D.sur", L"Sandpaper 4D.sur", 1313280ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Scratch.pro", L"Scratch.pro", 2750ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Si dangling bond  - Series.pro", L"Si dangling bond  - Series.pro", 12713ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Si dangling bond Topography.sur", L"Si dangling bond Topography.sur", 24419ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Si dangling bond.sur", L"Si dangling bond.sur", 697793ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Skin.sur", L"Skin.sur", 131611ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Smuritropy-2.sur", L"Smuritropy-2.sur", 445399ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Smuritropy-5.sur", L"Smuritropy-5.sur", 447804ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Solar panel.sur", L"Solar panel.sur", 2624000ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Standard 10.pro", L"Standard 10.pro", 89699ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Step height standard.pro", L"Step height standard.pro", 23092ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Stone.sur", L"Stone.sur", 502606ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Strips.sur", L"Strips.sur", 131584ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Substratre.sur", L"Substratre.sur", 1618340ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"TO2_03.pro", L"TO2_03.pro", 10741ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Terraces.sur", L"Terraces.sur", 2100385ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Textile - Series of force curves.pro", L"Textile - Series of force curves.pro", 9596ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Texture.sur", L"Texture.sur", 668703ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"Turning.pro", L"Turning.pro", 16552ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"VLSI.sur", L"VLSI.sur", 131584ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Via.sur", L"Via.sur", 1914307ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Wafer back.sur", L"Wafer back.sur", 516640ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Waffle.sur", L"Waffle.sur", 262729ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Watch mechanism.sur", L"Watch mechanism.sur", 1909248ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"Wrinkle.sur", L"Wrinkle.sur", 126581ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"XPS spectrum of S 2p binding energy.pro", L"XPS spectrum of S 2p binding energy.pro", 1048ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"XY patching1.SUR", L"XY patching1.SUR", 403316ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"XY patching2.SUR", L"XY patching2.SUR", 403575ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"integrated circuit.sur", L"integrated circuit.sur", 131584ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"landscape.sur", L"landscape.sur", 524800ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"lens-contour.pro", L"lens-contour.pro", 72268ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"nanopillars.sur", L"nanopillars.sur", 836541ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"polished-pad-10x.sur", L"polished-pad-10x.sur", 1502234ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"polished.sur", L"polished.sur", 705656ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"pre-drilling hole.sur", L"pre-drilling hole.sur", 201485ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"resonator-contour.pro", L"resonator-contour.pro", 14473ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"rubber.sur", L"rubber.sur", 1049600ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"tuning fork.sur", L"tuning fork.sur", 369340ULL },
    { SampleSource::AppDataExamples, SampleKind::ProfilePro, L"wave-guide-contour.pro", L"wave-guide-contour.pro", 52019ULL },
    { SampleSource::AppDataExamples, SampleKind::SurfaceSur, L"young-skin.sur", L"young-skin.sur", 131584ULL },
};

inline constexpr int kAppDataTemplateCount = 83;
inline constexpr SampleCatalogEntry kAppDataTemplates[83] = {
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"INDEX - Light microscopy.mnt", L"INDEX - Light microscopy.mnt", 503808ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"INDEX - Profilometry.mnt", L"INDEX - Profilometry.mnt", 479232ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"INDEX - Scanning Electron Microscopy (SEM).mnt", L"INDEX - Scanning Electron Microscopy (SEM).mnt", 458752ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"INDEX - Scanning Probe Microscopy (SPM).mnt", L"INDEX - Scanning Probe Microscopy (SPM).mnt", 528384ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"INDEX - Spectral imaging.mnt", L"INDEX - Spectral imaging.mnt", 647168ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"INDEX - Topography.mnt", L"INDEX - Topography.mnt", 540672ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Image - Basic analysis.mnt", L"Image - Basic analysis.mnt", 2306048ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Image - Contour analysis.mnt", L"Image - Contour analysis.mnt", 2539520ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Image - Convert to monochrome image.mnt", L"Image - Convert to monochrome image.mnt", 1978368ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Image - Fiber analysis.mnt", L"Image - Fiber analysis.mnt", 2338816ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Image - Particle analysis - Segmentation by color.mnt", L"Image - Particle analysis - Segmentation by color.mnt", 2617344ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Image - Particle analysis - Thresholding.mnt", L"Image - Particle analysis - Thresholding.mnt", 1142784ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Basic analysis.mnt", L"Profilo - Basic analysis.mnt", 1032192ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Bearing ratio analysis.mnt", L"Profilo - Bearing ratio analysis.mnt", 884736ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Contour analysis - Advanced.mnt", L"Profilo - Contour analysis - Advanced.mnt", 1306624ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Contour analysis.mnt", L"Profilo - Contour analysis.mnt", 1736704ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Functional parameters.mnt", L"Profilo - Functional parameters.mnt", 1335296ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Profile series.mnt", L"Profilo - Profile series.mnt", 1708032ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Roughness and waviness analysis.mnt", L"Profilo - Roughness and waviness analysis.mnt", 1482752ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Step height analysis.mnt", L"Profilo - Step height analysis.mnt", 921600ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Profilo - Volume.mnt", L"Profilo - Volume.mnt", 757760ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Colorization.mnt", L"SEM - Colorization.mnt", 2220032ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Correlative analysis.mnt", L"SEM - Correlative analysis.mnt", 2170880ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Enhance volume visualization.mnt", L"SEM - Enhance volume visualization.mnt", 20246528ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Height analysis.mnt", L"SEM - Height analysis.mnt", 1638400ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Line Edge Roughness.mnt", L"SEM - Line Edge Roughness.mnt", 2375680ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Manual measurements.mnt", L"SEM - Manual measurements.mnt", 655360ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Particle analysis.mnt", L"SEM - Particle analysis.mnt", 745472ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Reconstruction - Four image reconstruction.mnt", L"SEM - Reconstruction - Four image reconstruction.mnt", 1015808ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Segmentation and analysis.mnt", L"SEM - Segmentation and analysis.mnt", 5033984ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Stereoscopic reconstruction from 2 images.mnt", L"SEM - Stereoscopic reconstruction from 2 images.mnt", 1744896ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Surface texture.mnt", L"SEM - Surface texture.mnt", 1216512ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SEM - Volume.mnt", L"SEM - Volume.mnt", 765952ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Analysis of energies.mnt", L"SPM - Analysis of energies.mnt", 5931008ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Basic analysis.mnt", L"SPM - Basic analysis.mnt", 757760ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Correlative analysis.mnt", L"SPM - Correlative analysis.mnt", 2162688ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Critical dimensions.mnt", L"SPM - Critical dimensions.mnt", 802816ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Force curve - Adhesion.mnt", L"SPM - Force curve - Adhesion.mnt", 1441792ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Force curve - Indentation.mnt", L"SPM - Force curve - Indentation.mnt", 1433600ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Force curve - Visualization & pre-processing.mnt", L"SPM - Force curve - Visualization & pre-processing.mnt", 1536000ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Force spectroscopy - Adhesion map.mnt", L"SPM - Force spectroscopy - Adhesion map.mnt", 5754880ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Force spectroscopy - Indentation map.mnt", L"SPM - Force spectroscopy - Indentation map.mnt", 6148096ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Force spectroscopy - Visualization & pre-processing.mnt", L"SPM - Force spectroscopy - Visualization & pre-processing.mnt", 5783552ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - IV Spectroscopy Analysis.mnt", L"SPM - IV Spectroscopy Analysis.mnt", 1593344ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Multi-channel analysis.mnt", L"SPM - Multi-channel analysis.mnt", 3137536ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Particle analysis - Agregation.mnt", L"SPM - Particle analysis - Agregation.mnt", 1306624ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Particle analysis - Edge detection.mnt", L"SPM - Particle analysis - Edge detection.mnt", 897024ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Particle analysis - Threshold detection.mnt", L"SPM - Particle analysis - Threshold detection.mnt", 913408ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Particle analysis - Watershed detection.mnt", L"SPM - Particle analysis - Watershed detection.mnt", 1052672ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Sorting force curves by a parameter.mnt", L"SPM - Sorting force curves by a parameter.mnt", 3260416ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Sorting force curves.mnt", L"SPM - Sorting force curves.mnt", 696320ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Step height.mnt", L"SPM - Step height.mnt", 749568ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Stitching.mnt", L"SPM - Stitching.mnt", 1638400ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Topography parameters.mnt", L"SPM - Topography parameters.mnt", 1269760ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"SPM - Unit cell & lattice.mnt", L"SPM - Unit cell & lattice.mnt", 638976ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Band analysis.mnt", L"Spectral imaging - Band analysis.mnt", 4870144ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Colocalization composition and color mixing.mnt", L"Spectral imaging - Colocalization composition and color mixing.mnt", 3567616ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Colocalization with a SEM 3D reconstruction as background.mnt", L"Spectral imaging - Colocalization with a SEM 3D reconstruction as background.mnt", 8491008ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Colocalization with a microscope image as background.mnt", L"Spectral imaging - Colocalization with a microscope image as background.mnt", 1613824ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Data cube visualization.mnt", L"Spectral imaging - Data cube visualization.mnt", 5095424ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Data extraction.mnt", L"Spectral imaging - Data extraction.mnt", 4988928ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Multi-channel visualization.mnt", L"Spectral imaging - Multi-channel visualization.mnt", 7397376ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Multivariate analysis (MVA) - Extract components.mnt", L"Spectral imaging - Multivariate analysis (MVA) - Extract components.mnt", 4907008ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Multivariate analysis (MVA) - Use reference spectra.mnt", L"Spectral imaging - Multivariate analysis (MVA) - Use reference spectra.mnt", 5033984ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Particle analysis.mnt", L"Spectral imaging - Particle analysis.mnt", 1495040ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Peak fitting.mnt", L"Spectral imaging - Peak fitting.mnt", 6635520ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Spectral data pre-processing.mnt", L"Spectral imaging - Spectral data pre-processing.mnt", 3051520ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Spectral map composition and color mixing.mnt", L"Spectral imaging - Spectral map composition and color mixing.mnt", 1220608ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Spectral imaging - Spectral maps pre-processing.mnt", L"Spectral imaging - Spectral maps pre-processing.mnt", 7168000ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Basic surface topography.mnt", L"Topo - Basic surface topography.mnt", 1880064ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Bearing ratio analysis.mnt", L"Topo - Bearing ratio analysis.mnt", 1683456ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Flatness analysis.mnt", L"Topo - Flatness analysis.mnt", 1617920ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Particle analysis - Bumps.mnt", L"Topo - Particle analysis - Bumps.mnt", 1302528ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Particle analysis - Edges.mnt", L"Topo - Particle analysis - Edges.mnt", 970752ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Particle analysis - Holes.mnt", L"Topo - Particle analysis - Holes.mnt", 1114112ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Periodicity analysis.mnt", L"Topo - Periodicity analysis.mnt", 3809280ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Pre-processing optical data.mnt", L"Topo - Pre-processing optical data.mnt", 1351680ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Roughness and waviness analysis.mnt", L"Topo - Roughness and waviness analysis.mnt", 1941504ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Step height analysis.mnt", L"Topo - Step height analysis.mnt", 872448ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Thickness Analysis.mnt", L"Topo - Thickness Analysis.mnt", 1658880ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Time series.mnt", L"Topo - Time series.mnt", 1863680ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Volume.mnt", L"Topo - Volume.mnt", 847872ULL },
    { SampleSource::AppDataTemplates, SampleKind::DocumentMnt, L"Topo - Wear Analysis.mnt", L"Topo - Wear Analysis.mnt", 1191936ULL },
};

inline constexpr int kAppDataTutorialCount = 8;
inline constexpr SampleCatalogEntry kAppDataTutorials[8] = {
    { SampleSource::AppDataTutorials, SampleKind::DocumentMnt, L"INDEX - Basic concepts.mnt", L"INDEX - Basic concepts.mnt", 352256ULL },
    { SampleSource::AppDataTutorials, SampleKind::DocumentMnt, L"Learn basic concepts -  Applying a Quick Operator (Tutorial).mnt", L"Learn basic concepts -  Applying a Quick Operator (Tutorial).mnt", 393216ULL },
    { SampleSource::AppDataTutorials, SampleKind::DocumentMnt, L"Learn basic concepts -  Commenting your documents.mnt", L"Learn basic concepts -  Commenting your documents.mnt", 995328ULL },
    { SampleSource::AppDataTutorials, SampleKind::DocumentMnt, L"Learn basic concepts -  Loading a studiable.mnt", L"Learn basic concepts -  Loading a studiable.mnt", 765952ULL },
    { SampleSource::AppDataTutorials, SampleKind::DocumentMnt, L"Learn basic concepts - Applying an operator.mnt", L"Learn basic concepts - Applying an operator.mnt", 172032ULL },
    { SampleSource::AppDataTutorials, SampleKind::DocumentMnt, L"Learn basic concepts - Creating a document.mnt", L"Learn basic concepts - Creating a document.mnt", 163840ULL },
    { SampleSource::AppDataTutorials, SampleKind::DocumentMnt, L"Learn basic concepts - Modifying a study.mnt", L"Learn basic concepts - Modifying a study.mnt", 196608ULL },
    { SampleSource::AppDataTutorials, SampleKind::DocumentMnt, L"SEM - Stereoscopic reconstruction - underlying concepts (Tutorial).mnt", L"SEM - Stereoscopic reconstruction - underlying concepts (Tutorial).mnt", 1306624ULL },
};

inline constexpr int kSmartFlowMntTemplateCount = 9;
inline constexpr SampleCatalogEntry kSmartFlowMntTemplates[9] = {
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"Single force curve pre-processing.mnt", L"ParametricForceCurve\\Single force curve pre-processing.mnt", 208896ULL },
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"Force volume pre-processing.mnt", L"ParametricForceVolume\\Force volume pre-processing.mnt", 614400ULL },
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"Roughness analysis.mnt", L"Profile\\Roughness analysis.mnt", 323584ULL },
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"3D view and channel extraction.mnt", L"RGBIntensitySurface\\3D view and channel extraction.mnt", 929792ULL },
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"Series of force curves pre-processing.mnt", L"SeriesOfParametricForceCurve\\Series of force curves pre-processing.mnt", 274432ULL },
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"Basic texture analysis.mnt", L"Surface\\Basic texture analysis.mnt", 1114112ULL },
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"Daimler Lead (Twist) analysis.mnt", L"Surface\\Daimler Lead (Twist) analysis.mnt", 351744ULL },
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"Profile extraction and analysis.mnt", L"Surface\\Profile extraction and analysis.mnt", 917504ULL },
    { SampleSource::SmartFlowTemplates, SampleKind::DocumentMnt, L"Visualization of a surface.mnt", L"Surface\\Visualization of a surface.mnt", 197120ULL },
};

inline std::wstring expand_env_path(const wchar_t* path_with_env) {
    if (!path_with_env || !*path_with_env) return L"";
    DWORD needed = ExpandEnvironmentStringsW(path_with_env, nullptr, 0);
    if (needed == 0) return path_with_env;
    std::wstring out(needed, L'\0');
    DWORD written = ExpandEnvironmentStringsW(path_with_env, &out[0], needed);
    if (written == 0) return path_with_env;
    if (!out.empty() && out.back() == L'\0') out.pop_back();
    return out;
}

inline std::wstring portable_exe_dir_gen() {
    wchar_t buf[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return L"";
    std::wstring p(buf, n);
    size_t pos = p.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"" : p.substr(0, pos);
}

inline std::wstring resolve_sample_folder_path(SampleSource src) {
    for (int i = 0; i < kSampleFolderCount; ++i) {
        if (kSampleFolders[i].source == src) {
            std::wstring tmpl = kSampleFolders[i].path_template ? kSampleFolders[i].path_template : L"";
            if (tmpl.empty()) return L"";
            std::wstring exp = expand_env_path(tmpl.c_str());
            if (exp.size() >= 2 && (exp[1] == L':' || (exp[0] == L'\\' && exp[1] == L'\\'))) {
                return exp;
            }
            const std::wstring exe_dir = portable_exe_dir_gen();
            if (!exe_dir.empty()) {
                std::wstring p1 = exe_dir + L"\\" + exp;
                DWORD a1 = GetFileAttributesW(p1.c_str());
                if (a1 != INVALID_FILE_ATTRIBUTES && (a1 & FILE_ATTRIBUTE_DIRECTORY)) return p1;
                std::wstring p2 = exe_dir + L"\\..\\" + exp;
                DWORD a2 = GetFileAttributesW(p2.c_str());
                if (a2 != INVALID_FILE_ATTRIBUTES && (a2 & FILE_ATTRIBUTE_DIRECTORY)) return p2;
                return p1;
            }
            return exp;
        }
    }
    return L"";
}

inline std::wstring resolve_sample_full_path(const SampleCatalogEntry& entry) {
    std::wstring base = resolve_sample_folder_path(entry.source);
    if (base.empty()) return entry.rel_path ? entry.rel_path : L"";
    if (base.back() != L'\\' && base.back() != L'/') base.push_back(L'\\');
    if (entry.rel_path) base += entry.rel_path;
    return base;
}

inline bool ends_with_ci(const std::wstring& s, const wchar_t* suffix) {
    if (!suffix) return false;
    size_t sl = s.size(), tl = wcslen(suffix);
    if (sl < tl) return false;
    return _wcsicmp(s.c_str() + (sl - tl), suffix) == 0;
}

inline void scan_sample_dir_impl(const std::wstring& dir,
                                 bool include_sur,
                                 bool include_pro,
                                 bool include_mnt,
                                 bool recursive,
                                 std::vector<std::wstring>& out) {
    if (dir.empty()) return;
    std::wstring pattern = dir;
    if (pattern.back() != L'\\' && pattern.back() != L'/') pattern.push_back(L'\\');
    std::wstring base_dir = pattern;
    pattern += L"*";

    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        std::wstring full = base_dir + fd.cFileName;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (recursive) {
                scan_sample_dir_impl(full, include_sur, include_pro, include_mnt, true, out);
            }
        } else {
            if ((include_sur && ends_with_ci(full, L".sur")) ||
                (include_pro && ends_with_ci(full, L".pro")) ||
                (include_mnt && ends_with_ci(full, L".mnt"))) {
                out.push_back(full);
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

inline std::vector<std::wstring> scan_sample_files_in_dir(const std::wstring& root_dir,
                                                          bool include_sur = true,
                                                          bool include_pro = true,
                                                          bool include_mnt = false,
                                                          bool recursive = true) {
    std::vector<std::wstring> out;
    scan_sample_dir_impl(root_dir, include_sur, include_pro, include_mnt, recursive, out);
    return out;
}

inline const SmartFlowPreset* find_smartflow_preset(const wchar_t* name_or_id) {
    if (!name_or_id) return nullptr;
    for (int i = 0; i < kSmartFlowPresetCount; ++i) {
        if (_wcsicmp(kSmartFlowPresets[i].id, name_or_id) == 0 ||
            _wcsicmp(kSmartFlowPresets[i].name, name_or_id) == 0) {
            return &kSmartFlowPresets[i];
        }
    }
    return nullptr;
}

inline const SpatialFilterPreset* find_spatial_filter_preset(const wchar_t* name_or_id) {
    if (!name_or_id) return nullptr;
    for (int i = 0; i < kSpatialFilterPresetCount; ++i) {
        if (_wcsicmp(kSpatialFilterPresets[i].id, name_or_id) == 0 ||
            _wcsicmp(kSpatialFilterPresets[i].name, name_or_id) == 0) {
            return &kSpatialFilterPresets[i];
        }
    }
    return nullptr;
}

} // namespace m11::res

