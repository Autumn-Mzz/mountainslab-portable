#pragma once
// Auto-generated from MountainsLab Portable resources:
//   ResourceDarkTheme.dll  (890 RT_GROUP_ICON)
//   ResourceLightTheme.dll (890 RT_GROUP_ICON)
//   MountainsLab Portable          (1367 RT_GROUP_ICON, 722 PNG, 35 RT_SVG)
//   Office2016.dll         (TEXTFILE / OFFICE2016WORDBLUEGRADIENT_INI)

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace m11::res {

// ---------------------------------------------------------------------------
// Authentic MountainsLab 11 DLL & Theme Resource Constants
// ---------------------------------------------------------------------------
inline constexpr const wchar_t* kBinDir               = L"";
inline constexpr const wchar_t* kDllResourceDarkTheme = L"ResourceDarkTheme.dll";
inline constexpr const wchar_t* kDllResourceLightTheme= L"ResourceLightTheme.dll";
inline constexpr const wchar_t* kDllMountains         = L"MountainsLab Portable";
inline constexpr const wchar_t* kDllOffice2016        = L"Office2016.dll";

// Verified Office2016.dll Codejock Skin/INI Resource Type & Names
inline constexpr const wchar_t* kOffice2016IniResType            = L"TEXTFILE";
inline constexpr const wchar_t* kOffice2016WordBlueGradientIni   = L"OFFICE2016WORDBLUEGRADIENT_INI";
inline constexpr const wchar_t* kOffice2016WordDarkGrayIni       = L"OFFICE2016WORDDARKGRAY_INI";
inline constexpr const wchar_t* kOffice2016WordBlackIni          = L"OFFICE2016WORDBLACK_INI";
inline constexpr const wchar_t* kOffice2016WordColorfulIni       = L"OFFICE2016WORDCOLORFUL_INI";
inline constexpr const wchar_t* kOffice2016WordLightGrayIni      = L"OFFICE2016WORDLIGHTGRAY_INI";
inline constexpr const wchar_t* kOffice2016WordWhiteIni          = L"OFFICE2016WORDWHITE_INI";
inline constexpr const wchar_t* kOffice2016XamlStyleResType      = L"STYLE";
inline constexpr const wchar_t* kOffice2016XamlStyleResName      = L"XAML_STYLE";

// Discovered PE Resource Counts
inline constexpr std::size_t kDarkThemeGroupIconCount  = 890;
inline constexpr std::size_t kLightThemeGroupIconCount = 890;
inline constexpr std::size_t kMountainsGroupIconCount  = 1367;
inline constexpr std::size_t kMountainsPngCount        = 722;
inline constexpr std::size_t kMountainsSvgCount        = 35;
inline constexpr std::size_t kOffice2016IniCount       = 30;

// Non-integer string RT_GROUP_ICON names in ResourceDarkTheme.dll / ResourceLightTheme.dll
inline constexpr const wchar_t* kThemeStrIconFirstConfig  = L"ID_LIGHT_FIRST_CONFIG";
inline constexpr const wchar_t* kThemeStrIconSecondConfig = L"ID_LIGHT_SECOND_CONFIG";

// ---------------------------------------------------------------------------
// Authentic Native Resource IDs for Core Ribbon, QAT & Docking Pane Actions
// ---------------------------------------------------------------------------
namespace native_id {
    inline constexpr UINT ID_BACKSTAGE_OPEN              = 43127; // 4001 (主页 / Backstage)
    inline constexpr UINT ID_NEW_DOC_BLANK               = 57600; // 4002 (新建空白文档)
    inline constexpr UINT ID_NEW_DOC_SINGLE              =  9199; // 4003 (单页/单视图文档)
    inline constexpr UINT ID_NEW_DOC_DUAL                = 55228; // 4004 (双视图文档)
    inline constexpr UINT ID_NEW_DOC_QUAD                =  9200; // 4005 (四视图文档)
    inline constexpr UINT ID_OPEN_SAMPLE_FILE            = 57601; // 4006 (打开文件 / 样本)
    inline constexpr UINT ID_SAVE_SUR_FILE               = 57603; // 4007 (保存文档 (.sur))
    inline constexpr UINT ID_UNDO_OP                     = 57643; // 4008 (撤销)
    inline constexpr UINT ID_REDO_OP                     = 57644; // 4009 (重复)
    inline constexpr UINT ID_CLIP_CUT                    = 57635; // 4010 (剪切)
    inline constexpr UINT ID_CLIP_COPY_IMG               = 57634; // 4011 (复制)
    inline constexpr UINT ID_CLIP_PASTE                  = 57637; // 4012 (粘贴)
    inline constexpr UINT ID_SELECT_ALL_FRAMES           = 57642; // 4013 (全选)
    inline constexpr UINT ID_DELETE_FRAME                = 43005; // 4014 (删除框架)
    inline constexpr UINT ID_DUPLICATE_FRAME             = 43003; // 4015 (复制(副本))
    inline constexpr UINT ID_PAGE_SIZE_DLG               = 52239; // 4016 (页面大小)
    inline constexpr UINT ID_PAGE_PORTRAIT               = 52222; // 4017 (竖向)
    inline constexpr UINT ID_PAGE_LANDSCAPE              = 52228; // 4018 (横向)
    inline constexpr UINT ID_PAGE_SAVE_SETUP             = 53105; // 4019 (保存设置)
    inline constexpr UINT ID_DOC_LOCK                    = 50145; // 4020 (锁定文档)
    inline constexpr UINT ID_BG_MODE_MENU                = 52178; // 4021 (背景模式)
    inline constexpr UINT ID_PAGE_INSERT                 = 43125; // 4022 (插入页面)
    inline constexpr UINT ID_PAGE_DELETE                 = 50273; // 4023 (删除页面)
    inline constexpr UINT ID_EXPORT_PDF_PRINT            = 52193; // 4024 (PDF文档 / 打印)
    inline constexpr UINT ID_EXPORT_RTF_TXT              = 52192; // 4025 (RTF文档)
    inline constexpr UINT ID_EXPORT_PNG_IMG              = 52189; // 4026 (每页面一个图像)
    inline constexpr UINT ID_EXPORT_CSV_TABLE            = 53110; // 4027 (批量导出)
    inline constexpr UINT ID_APP_EXIT                    = 57602; // 4028 (关闭 / 退出)
    inline constexpr UINT ID_ILLUST_TEXTBOX              = 33000; // 4100 (文本框)
    inline constexpr UINT ID_ILLUST_TEXT                 = 33045; // 4101 (文本)
    inline constexpr UINT ID_ILLUST_NOTE                 = 33020; // 4102 (屏幕说明)
    inline constexpr UINT ID_ILLUST_CALLOUT              = 33041; // 4103 (气泡)
    inline constexpr UINT ID_ILLUST_COLOR_BG             = 33042; // 4104 (彩色背景)
    inline constexpr UINT ID_ILLUST_IMG_FILE             = 33003; // 4105 (图像来自文件)
    inline constexpr UINT ID_ILLUST_SHAPE_RECT           = 41109; // 4106 (矩形标注)
    inline constexpr UINT ID_ILLUST_SHAPE_CIRCLE         = 42208; // 4107 (椭圆标注)
    inline constexpr UINT ID_ILLUST_SHAPE_ARROW          = 33002; // 4108 (箭头标注)
    inline constexpr UINT ID_ILLUST_SHAPE_LINE           = 33034; // 4109 (线段标注)
    inline constexpr UINT ID_ILLUST_DATE                 = 33006; // 4110 (日期)
    inline constexpr UINT ID_ILLUST_PAGENUM              = 33007; // 4111 (页码)
    inline constexpr UINT ID_ILLUST_USERINFO             = 33015; // 4112 (用户信息)
    inline constexpr UINT ID_ILLUST_LOGO                 = 33021; // 4113 (公司标志)
    inline constexpr UINT ID_ILLUST_CLEAR_ANNOTS         = 41479; // 4114 (清除注释)
    inline constexpr UINT ID_STUD_LOAD                   = 43312; // 4150 (加载案例)
    inline constexpr UINT ID_STUD_MULTICHANNEL           = 22824; // 4151 (创建多通道立方体)
    inline constexpr UINT ID_STUD_SAVE                   = 22801; // 4152 (保存表面)
    inline constexpr UINT ID_STUD_DEVICE_INFO            = 43397; // 4153 (选择设备 / 下载剖面)
    inline constexpr UINT ID_STUD_REPLACE                = 50692; // 4154 (替换)
    inline constexpr UINT ID_STUD_MULTI_REPLACE          = 50697; // 4155 (多次替换)
    inline constexpr UINT ID_STUD_RENAME                 = 33310; // 4156 (重新命名案例)
    inline constexpr UINT ID_STUD_EDIT_PROPS             = 40026; // 4157 (编辑属性)
    inline constexpr UINT ID_STUD_DELETE_UNUSED          = 33312; // 4158 (删除未使用的案例)
    inline constexpr UINT ID_STUD_SYNTH_STEP             = 63128; // 4159 (合成标准台阶样本)
    inline constexpr UINT ID_STUD_SYNTH_WAVE             = 63129; // 4160 (校准轮廓波纹样本)
    inline constexpr UINT ID_STUD_SYNTH_PILLARS          =   402; // 4161 (合成微柱阵列表面)
    inline constexpr UINT ID_OP_ROTATE_90                = 63105; // 4200 (旋转90°)
    inline constexpr UINT ID_OP_FLIP_X                   = 63102; // 4201 (水平镜像)
    inline constexpr UINT ID_OP_FLIP_Y                   = 63204; // 4202 (垂直翻转)
    inline constexpr UINT ID_OP_INVERT_Z                 = 63237; // 4203 (Z轴反转)
    inline constexpr UINT ID_OP_Z_OFFSET_DLG             = 63320; // 4204 (调整 Z 偏移)
    inline constexpr UINT ID_OP_LEVEL_DLG                = 42360; // 4205 (校平设置)
    inline constexpr UINT ID_OP_LEVEL_PLANE_FAST         = 63101; // 4206 (平面校平)
    inline constexpr UINT ID_OP_LEVEL_ROW                = 63123; // 4207 (逐行校平)
    inline constexpr UINT ID_OP_FORM_DLG                 = 63109; // 4208 (去除形状)
    inline constexpr UINT ID_OP_FORM_POLY2_FAST          = 63110; // 4209 (二次形状去除)
    inline constexpr UINT ID_OP_RESAMPLE                 = 63106; // 4210 (重采样)
    inline constexpr UINT ID_OP_FILL_NMP                 = 63130; // 4211 (填充 NMP)
    inline constexpr UINT ID_OP_THRESH_DLG               = 63107; // 4212 (阈值裁剪)
    inline constexpr UINT ID_OP_OUTLIERS_REMOVE          = 63333; // 4213 (剔除异常点)
    inline constexpr UINT ID_OP_SMOOTH_MEDIAN            = 63193; // 4214 (中值去噪)
    inline constexpr UINT ID_OP_SMOOTH_GAUSS             = 63108; // 4215 (高斯平滑 / 空间滤波)
    inline constexpr UINT ID_OP_TIP_DECONV               = 63166; // 4216 (尖端反褶积)
    inline constexpr UINT ID_OP_FILTER_DLG               = 63100; // 4217 (ISO 滤波)
    inline constexpr UINT ID_OP_ISO_ROUGH_FAST           = 41121; // 4218 (ISO 粗糙度)
    inline constexpr UINT ID_OP_ISO_WAVE_FAST            = 42907; // 4219 (ISO 波纹度)
    inline constexpr UINT ID_OP_FFT_FILTER               = 63114; // 4220 (FFT 滤波)
    inline constexpr UINT ID_OP_MORPH_FILTER             = 63148; // 4221 (形态滤波)
    inline constexpr UINT ID_OP_MEXICAN_7                = 63186; // 4222 (墨西哥帽 / 小波滤波)
    inline constexpr UINT ID_OP_BANDPASS                 = 63305; // 4223 (带通滤波器组)
    inline constexpr UINT ID_OP_EXTRACT_PROF_H           =  3906; // 4224 (提取水平剖面)
    inline constexpr UINT ID_OP_EXTRACT_PROF_DIAG        = 63103; // 4225 (提取自由/多剖面)
    inline constexpr UINT ID_OP_EXTRACT_AREA             = 63155; // 4226 (提取子区域)
    inline constexpr UINT ID_OP_STITCH_INFO              = 63124; // 4227 (拼接)
    inline constexpr UINT ID_OP_MATH_DIFF                = 63122; // 4228 (双层差值 (A - B))
    inline constexpr UINT ID_OP_MATH_SQ                  = 63455; // 4229 (数学运算 / 平方)
    inline constexpr UINT ID_OP_CLEAR_ALL                = 41068; // 4230 (清除全部算子)
    inline constexpr UINT ID_STUDY_PSEUDO                = 32930; // 4300 (伪色视图)
    inline constexpr UINT ID_STUDY_3D                    = 32958; // 4301 (3D 视图)
    inline constexpr UINT ID_STUDY_COLOC                 = 32980; // 4302 (共定位)
    inline constexpr UINT ID_STUDY_PARAM_TABLE           = 32970; // 4303 (参数表)
    inline constexpr UINT ID_STUDY_DIST_MEAS             = 32906; // 4304 (手动测量)
    inline constexpr UINT ID_STUDY_STEP_HEIGHT           = 32943; // 4305 (台阶高度)
    inline constexpr UINT ID_STUDY_STEP_TIGHT            = 41217; // 4306 (紧致台阶)
    inline constexpr UINT ID_STUDY_STEP_WIDE             = 41218; // 4307 (宽窗口台阶)
    inline constexpr UINT ID_STUDY_PARTICLES_DLG         = 32802; // 4308 (粒子分析)
    inline constexpr UINT ID_STUDY_PORES_DLG             = 32941; // 4309 (孔隙网络 / 岛屿)
    inline constexpr UINT ID_STUDY_SCALE_SENS            = 32801; // 4310 (标度敏感分析)
    inline constexpr UINT ID_STUDY_SLOPE_DIST            = 32890; // 4311 (坡度分布)
    inline constexpr UINT ID_STUDY_PSD_VIEW              = 32921; // 4312 (PSD 频谱)
    inline constexpr UINT ID_STUDY_ISOTROPY              = 32926; // 4313 (方向各向同性)
    inline constexpr UINT ID_STUDY_ABBOTT_VIEW           = 32916; // 4314 (Abbott 曲线)
    inline constexpr UINT ID_STUDY_VOLUME_PARAMS         = 32964; // 4315 (体积参数)
    inline constexpr UINT ID_STUDY_ID_CARD               = 33012; // 4316 (身份证)
    inline constexpr UINT ID_STUDY_OP_SUMMARY            = 33009; // 4317 (当前运算符摘要)
    inline constexpr UINT ID_RES_ADD_VAR                 = 43801; // 4400 (添加变量)
    inline constexpr UINT ID_RES_CALC_DLG                = 63099; // 4401 (结果计算器)
    inline constexpr UINT ID_RES_STATS_SUMMARY           = 33051; // 4402 (统计摘要)
    inline constexpr UINT ID_RES_HISTOGRAM               = 32904; // 4403 (分布图 / 直方图)
    inline constexpr UINT ID_RES_TOLERANCE_DLG           = 40952; // 4404 ('公差限制'管理器)
    inline constexpr UINT ID_RES_TOLERANCE_TOGGLE        = 41297; // 4405 (公差限制)
    inline constexpr UINT ID_RES_FILTER_ALL              = 33016; // 4406 (结果表 (全部))
    inline constexpr UINT ID_RES_FILTER_3D               = 40049; // 4407 (过滤 ISO 25178 (3D))
    inline constexpr UINT ID_RES_FILTER_2D               = 40173; // 4408 (过滤 ISO 4287 (2D))
    inline constexpr UINT ID_RES_FILTER_SPATIAL          = 42340; // 4409 (过滤空间/功能参数)
    inline constexpr UINT ID_RES_EXPORT_CSV              = 41265; // 4410 (导出结果 CSV)
    inline constexpr UINT ID_RES_EXPORT_TXT              = 42879; // 4411 (导出结果 TXT)
    inline constexpr UINT ID_AUTO_SMARTFLOW_MENU         = 53096; // 4450 (应用 SmartFlow)
    inline constexpr UINT ID_AUTO_SF_BASIC               = 33306; // 4451 (基础纹理 SmartFlow)
    inline constexpr UINT ID_AUTO_SF_ROUGHNESS           = 33309; // 4452 (ISO 粗糙度 SmartFlow)
    inline constexpr UINT ID_AUTO_SF_PROFILE             = 33307; // 4453 (SmartFlow 管理器)
    inline constexpr UINT ID_AUTO_SF_REPAIR              = 33302; // 4454 (修复降噪 SmartFlow)
    inline constexpr UINT ID_AUTO_SF_MEXICAN             = 52248; // 4455 (微结构小波 SmartFlow)
    inline constexpr UINT ID_AUTO_APPLY_TEMPLATE_QUAD    = 50140; // 4456 (应用 4 视图模板)
    inline constexpr UINT ID_AUTO_APPLY_TEMPLATE_SINGLE  = 50795; // 4457 (新建统计文档)
    inline constexpr UINT ID_AUTO_OP_SETTINGS            = 52411; // 4458 (运算符设置)
    inline constexpr UINT ID_VIEW_PAGE_PANEL             = 55227; // 4500 (页面浏览器面板)
    inline constexpr UINT ID_VIEW_FAV_PANEL              = 42865; // 4501 (收藏夹面板)
    inline constexpr UINT ID_VIEW_STATUSBAR              = 50706; // 4502 (状态栏 / 工作区)
    inline constexpr UINT ID_VIEW_RIGHT_PANEL            = 52183; // 4503 (显示仅屏幕显示的框架)
    inline constexpr UINT ID_VIEW_SNAP_GRID              = 52182; // 4504 (磁栅)
    inline constexpr UINT ID_VIEW_SHOW_DOTS              = 52221; // 4505 (显示点)
    inline constexpr UINT ID_VIEW_SHOW_LINES             = 52240; // 4506 (显示网格)
    inline constexpr UINT ID_VIEW_MARGINS                = 53097; // 4507 (位置边距)
    inline constexpr UINT ID_VIEW_NONPRINT               = 53098; // 4508 (显示非打印区域)
    inline constexpr UINT ID_VIEW_ZOOM_DLG               = 42339; // 4509 (缩放)
    inline constexpr UINT ID_VIEW_ZOOM_100               = 55226; // 4510 (100%)
    inline constexpr UINT ID_VIEW_ZOOM_FIT               = 55227; // 4511 (整个页面)
    inline constexpr UINT ID_VIEW_ZOOM_WIDTH             = 55229; // 4512 (页面宽度)
    inline constexpr UINT ID_VIEW_ZOOM_IN                = 55230; // 4513 (连续显示)
    inline constexpr UINT ID_VIEW_ZOOM_OUT               = 55231; // 4514 (逐页)
    inline constexpr UINT ID_VIEW_THEME_TOGGLE           = 42978; // 4515 (主题外观切换)
    inline constexpr UINT ID_HELP_HOME_WELCOME           = 43127; // 4550 (主页)
    inline constexpr UINT ID_HELP_5WORDS                 = 52490; // 4551 (要知道的5个字)
    inline constexpr UINT ID_HELP_TUTORIAL               = 52600; // 4552 (教程)
    inline constexpr UINT ID_HELP_EXAMPLES_MENU          = 52500; // 4553 (分析示例)
    inline constexpr UINT ID_HELP_REF_GUIDE              = 57670; // 4554 (参考指南)
    inline constexpr UINT ID_HELP_DIAG_SUPPORT           = 50378; // 4555 (支持中心 / 诊断)
    inline constexpr UINT ID_HELP_LICENSE                = 22807; // 4556 (许可证)
    inline constexpr UINT ID_HELP_SELECT_PRODUCT         = 50382; // 4557 (选择产品)
    inline constexpr UINT ID_HELP_ABOUT                  = 57664; // 4558 (关于 MountainsLab® Premium)
    inline constexpr UINT ID_CTX_QUICK_PREPROC           = 41209; // 4600 (快速预处理)
    inline constexpr UINT ID_CTX_QUICK_EXTRACT           =  3904; // 4601 (快速提取)
    inline constexpr UINT ID_CTX_FRAME_BORDER            = 41028; // 4602 (框架轮廓)
    inline constexpr UINT ID_CTX_FRAME_FILL              = 41041; // 4603 (框架填充)
    inline constexpr UINT ID_CTX_FRAME_TITLE             = 52243; // 4604 (标题)
    inline constexpr UINT ID_CTX_CURSOR_TOGGLE           = 39811; // 4605 (光标)
    inline constexpr UINT ID_CTX_PALETTE_MENU            = 43116; // 4606 (案例的调色板)
    inline constexpr UINT ID_CTX_PAL_RAINBOW             = 41014; // 4607 (Rainbow 调色板)
    inline constexpr UINT ID_CTX_PAL_VIRIDIS             = 41318; // 4608 (Viridis 调色板)
    inline constexpr UINT ID_CTX_PAL_COPPER              = 41785; // 4609 (Copper 调色板)
    inline constexpr UINT ID_CTX_PAL_GRAY                = 64185; // 4610 (Grayscale 调色板)
    inline constexpr UINT ID_CTX_PAL_INVERT              = 32997; // 4611 (反转颜色)
    inline constexpr UINT ID_CTX_COLORBAR_HIST           = 42926; // 4612 (颜色标度 / 直方图)
    inline constexpr UINT ID_CTX_ENHANCE_Z_UP            = 42925; // 4613 (增强 Z (上))
    inline constexpr UINT ID_CTX_ENHANCE_Z_DOWN          = 63218; // 4614 (增强 Z (下))
    inline constexpr UINT ID_CTX_AXIS_DLG                = 39951; // 4615 (轴设置)
    inline constexpr UINT ID_CTX_WIREFRAME               = 41010; // 4616 (3D 网格 / 线框)
    inline constexpr UINT ID_CTX_EXPORT_FRAME_PNG        = 40950; // 4617 (导出为图像 PNG)
    inline constexpr UINT ID_CTX_FULLSCREEN_TOGGLE       = 40951; // 4618 (全屏模式)
    inline constexpr UINT ID_CTX_HIDE_FRAME              = 42477; // 4619 (隐藏框架)
    inline constexpr UINT ID_CTX_PROPS_DLG               = 55223; // 4620 (属性)
    // Docking pane toggle & auxiliary IDs
    inline constexpr UINT ID_PANE_PAGE_VIEWER_TOGGLE     = 50703; // 页面浏览器
    inline constexpr UINT ID_PANE_FILE_EXPLORER_TOGGLE   = 50700; // 文件浏览器
    inline constexpr UINT ID_PANE_WORKFLOW_FRAME         = 33014; // 工作流程
    inline constexpr UINT ID_PANE_RESULT_MANAGER         = 50712; // 结果管理器
    inline constexpr UINT ID_PAGE_PREV                   =  9195; // Previous Page (Dark)
    inline constexpr UINT ID_PAGE_NEXT                   =  9196; // Next Page (Dark)
    inline constexpr UINT ID_FOLDER_PARENT               = 43761; // Open parent folder
    inline constexpr UINT ID_FOLDER_REFRESH              = 42984; // Refresh
    inline constexpr UINT ID_FOLDER_ADD_FAV              = 42994; // Add to favorites (Dark)
    inline constexpr UINT ID_TREE_EXPAND_ALL             = 52265; // Expand all
    inline constexpr UINT ID_TREE_COLLAPSE_ALL           = 52260; // Collapse all
    inline constexpr UINT ID_SMARTFLOW_SAVE              = 11203; // Save SmartFlow (Dark)
    inline constexpr UINT ID_RESULT_ADD_ALIAS            = 52232; // Add alias (Dark)
} // namespace native_id

struct CmdIconBinding {
    UINT cmd_id;
    UINT native_res_id;
    bool in_dark_theme;
    bool in_mountains_dll;
    const wchar_t* label_zh;
};

// Sorted ascending by cmd_id for O(log N) binary search
inline constexpr CmdIconBinding kCmdIconBindings[] = {
    { 4001u, 43127u, false, true , L"主页 / Backstage" }, // CMD_BACKSTAGE_OPEN
    { 4002u, 57600u, false, true , L"新建空白文档" }, // CMD_NEW_DOC_BLANK
    { 4003u,  9199u, false, true , L"单页/单视图文档" }, // CMD_NEW_DOC_SINGLE
    { 4004u, 55228u, false, true , L"双视图文档" }, // CMD_NEW_DOC_DUAL
    { 4005u,  9200u, false, true , L"四视图文档" }, // CMD_NEW_DOC_QUAD
    { 4006u, 57601u, false, true , L"打开文件 / 样本" }, // CMD_OPEN_SAMPLE_FILE
    { 4007u, 57603u, false, true , L"保存文档 (.sur)" }, // CMD_SAVE_SUR_FILE
    { 4008u, 57643u, true , false, L"撤销" }, // CMD_UNDO_OP
    { 4009u, 57644u, true , false, L"重复" }, // CMD_REDO_OP
    { 4010u, 57635u, false, true , L"剪切" }, // CMD_CLIP_CUT
    { 4011u, 57634u, false, true , L"复制" }, // CMD_CLIP_COPY_IMG
    { 4012u, 57637u, false, true , L"粘贴" }, // CMD_CLIP_PASTE
    { 4013u, 57642u, false, true , L"全选" }, // CMD_SELECT_ALL_FRAMES
    { 4014u, 43005u, false, true , L"删除框架" }, // CMD_DELETE_FRAME
    { 4015u, 43003u, false, true , L"复制(副本)" }, // CMD_DUPLICATE_FRAME
    { 4016u, 52239u, false, true , L"页面大小" }, // CMD_PAGE_SIZE_DLG
    { 4017u, 52222u, false, true , L"竖向" }, // CMD_PAGE_PORTRAIT
    { 4018u, 52228u, false, true , L"横向" }, // CMD_PAGE_LANDSCAPE
    { 4019u, 53105u, false, true , L"保存设置" }, // CMD_PAGE_SAVE_SETUP
    { 4020u, 50145u, false, true , L"锁定文档" }, // CMD_DOC_LOCK
    { 4021u, 52178u, false, true , L"背景模式" }, // CMD_BG_MODE_MENU
    { 4022u, 43125u, false, true , L"插入页面" }, // CMD_PAGE_INSERT
    { 4023u, 50273u, false, true , L"删除页面" }, // CMD_PAGE_DELETE
    { 4024u, 52193u, false, true , L"PDF文档 / 打印" }, // CMD_EXPORT_PDF_PRINT
    { 4025u, 52192u, false, true , L"RTF文档" }, // CMD_EXPORT_RTF_TXT
    { 4026u, 52189u, false, true , L"每页面一个图像" }, // CMD_EXPORT_PNG_IMG
    { 4027u, 53110u, false, true , L"批量导出" }, // CMD_EXPORT_CSV_TABLE
    { 4028u, 57602u, false, true , L"关闭 / 退出" }, // CMD_APP_EXIT
    { 4100u, 33000u, true , false, L"文本框" }, // CMD_ILLUST_TEXTBOX
    { 4101u, 33045u, true , false, L"文本" }, // CMD_ILLUST_TEXT
    { 4102u, 33020u, false, true , L"屏幕说明" }, // CMD_ILLUST_NOTE
    { 4103u, 33041u, false, true , L"气泡" }, // CMD_ILLUST_CALLOUT
    { 4104u, 33042u, false, true , L"彩色背景" }, // CMD_ILLUST_COLOR_BG
    { 4105u, 33003u, false, true , L"图像来自文件" }, // CMD_ILLUST_IMG_FILE
    { 4106u, 41109u, true , false, L"矩形标注" }, // CMD_ILLUST_SHAPE_RECT
    { 4107u, 42208u, true , false, L"椭圆标注" }, // CMD_ILLUST_SHAPE_CIRCLE
    { 4108u, 33002u, true , false, L"箭头标注" }, // CMD_ILLUST_SHAPE_ARROW
    { 4109u, 33034u, true , false, L"线段标注" }, // CMD_ILLUST_SHAPE_LINE
    { 4110u, 33006u, false, true , L"日期" }, // CMD_ILLUST_DATE
    { 4111u, 33007u, false, true , L"页码" }, // CMD_ILLUST_PAGENUM
    { 4112u, 33015u, false, true , L"用户信息" }, // CMD_ILLUST_USERINFO
    { 4113u, 33021u, true , false, L"公司标志" }, // CMD_ILLUST_LOGO
    { 4114u, 41479u, false, true , L"清除注释" }, // CMD_ILLUST_CLEAR_ANNOTS
    { 4150u, 43312u, false, true , L"加载案例" }, // CMD_STUD_LOAD
    { 4151u, 22824u, false, true , L"创建多通道立方体" }, // CMD_STUD_MULTICHANNEL
    { 4152u, 22801u, false, true , L"保存表面" }, // CMD_STUD_SAVE
    { 4153u, 43397u, false, true , L"选择设备 / 下载剖面" }, // CMD_STUD_DEVICE_INFO
    { 4154u, 50692u, false, true , L"替换" }, // CMD_STUD_REPLACE
    { 4155u, 50697u, false, true , L"多次替换" }, // CMD_STUD_MULTI_REPLACE
    { 4156u, 33310u, false, true , L"重新命名案例" }, // CMD_STUD_RENAME
    { 4157u, 40026u, true , false, L"编辑属性" }, // CMD_STUD_EDIT_PROPS
    { 4158u, 33312u, false, true , L"删除未使用的案例" }, // CMD_STUD_DELETE_UNUSED
    { 4159u, 63128u, true , false, L"合成标准台阶样本" }, // CMD_STUD_SYNTH_STEP
    { 4160u, 63129u, true , false, L"校准轮廓波纹样本" }, // CMD_STUD_SYNTH_WAVE
    { 4161u,   402u, false, true , L"合成微柱阵列表面" }, // CMD_STUD_SYNTH_PILLARS
    { 4200u, 63105u, true , false, L"旋转90°" }, // CMD_OP_ROTATE_90
    { 4201u, 63102u, true , false, L"水平镜像" }, // CMD_OP_FLIP_X
    { 4202u, 63204u, true , false, L"垂直翻转" }, // CMD_OP_FLIP_Y
    { 4203u, 63237u, false, true , L"Z轴反转" }, // CMD_OP_INVERT_Z
    { 4204u, 63320u, true , false, L"调整 Z 偏移" }, // CMD_OP_Z_OFFSET_DLG
    { 4205u, 42360u, false, true , L"校平设置" }, // CMD_OP_LEVEL_DLG
    { 4206u, 63101u, false, true , L"平面校平" }, // CMD_OP_LEVEL_PLANE_FAST
    { 4207u, 63123u, true , false, L"逐行校平" }, // CMD_OP_LEVEL_ROW
    { 4208u, 63109u, false, true , L"去除形状" }, // CMD_OP_FORM_DLG
    { 4209u, 63110u, false, true , L"二次形状去除" }, // CMD_OP_FORM_POLY2_FAST
    { 4210u, 63106u, true , false, L"重采样" }, // CMD_OP_RESAMPLE
    { 4211u, 63130u, false, true , L"填充 NMP" }, // CMD_OP_FILL_NMP
    { 4212u, 63107u, true , false, L"阈值裁剪" }, // CMD_OP_THRESH_DLG
    { 4213u, 63333u, true , false, L"剔除异常点" }, // CMD_OP_OUTLIERS_REMOVE
    { 4214u, 63193u, true , false, L"中值去噪" }, // CMD_OP_SMOOTH_MEDIAN
    { 4215u, 63108u, false, true , L"高斯平滑 / 空间滤波" }, // CMD_OP_SMOOTH_GAUSS
    { 4216u, 63166u, true , false, L"尖端反褶积" }, // CMD_OP_TIP_DECONV
    { 4217u, 63100u, true , false, L"ISO 滤波" }, // CMD_OP_FILTER_DLG
    { 4218u, 41121u, true , false, L"ISO 粗糙度" }, // CMD_OP_ISO_ROUGH_FAST
    { 4219u, 42907u, false, true , L"ISO 波纹度" }, // CMD_OP_ISO_WAVE_FAST
    { 4220u, 63114u, true , false, L"FFT 滤波" }, // CMD_OP_FFT_FILTER
    { 4221u, 63148u, true , false, L"形态滤波" }, // CMD_OP_MORPH_FILTER
    { 4222u, 63186u, true , false, L"墨西哥帽 / 小波滤波" }, // CMD_OP_MEXICAN_7
    { 4223u, 63305u, false, true , L"带通滤波器组" }, // CMD_OP_BANDPASS
    { 4224u,  3906u, true , false, L"提取水平剖面" }, // CMD_OP_EXTRACT_PROF_H
    { 4225u, 63103u, true , false, L"提取自由/多剖面" }, // CMD_OP_EXTRACT_PROF_DIAG
    { 4226u, 63155u, true , false, L"提取子区域" }, // CMD_OP_EXTRACT_AREA
    { 4227u, 63124u, false, true , L"拼接" }, // CMD_OP_STITCH_INFO
    { 4228u, 63122u, true , false, L"双层差值 (A - B)" }, // CMD_OP_MATH_DIFF
    { 4229u, 63455u, true , false, L"数学运算 / 平方" }, // CMD_OP_MATH_SQ
    { 4230u, 41068u, false, true , L"清除全部算子" }, // CMD_OP_CLEAR_ALL
    { 4300u, 32930u, false, true , L"伪色视图" }, // CMD_STUDY_PSEUDO
    { 4301u, 32958u, false, true , L"3D 视图" }, // CMD_STUDY_3D
    { 4302u, 32980u, true , false, L"共定位" }, // CMD_STUDY_COLOC
    { 4303u, 32970u, false, true , L"参数表" }, // CMD_STUDY_PARAM_TABLE
    { 4304u, 32906u, false, true , L"手动测量" }, // CMD_STUDY_DIST_MEAS
    { 4305u, 32943u, true , false, L"台阶高度" }, // CMD_STUDY_STEP_HEIGHT
    { 4306u, 41217u, true , false, L"紧致台阶" }, // CMD_STUDY_STEP_TIGHT
    { 4307u, 41218u, true , false, L"宽窗口台阶" }, // CMD_STUDY_STEP_WIDE
    { 4308u, 32802u, false, true , L"粒子分析" }, // CMD_STUDY_PARTICLES_DLG
    { 4309u, 32941u, false, true , L"孔隙网络 / 岛屿" }, // CMD_STUDY_PORES_DLG
    { 4310u, 32801u, false, true , L"标度敏感分析" }, // CMD_STUDY_SCALE_SENS
    { 4311u, 32890u, false, true , L"坡度分布" }, // CMD_STUDY_SLOPE_DIST
    { 4312u, 32921u, true , false, L"PSD 频谱" }, // CMD_STUDY_PSD_VIEW
    { 4313u, 32926u, false, true , L"方向各向同性" }, // CMD_STUDY_ISOTROPY
    { 4314u, 32916u, false, true , L"Abbott 曲线" }, // CMD_STUDY_ABBOTT_VIEW
    { 4315u, 32964u, false, true , L"体积参数" }, // CMD_STUDY_VOLUME_PARAMS
    { 4316u, 33012u, false, true , L"身份证" }, // CMD_STUDY_ID_CARD
    { 4317u, 33009u, false, true , L"当前运算符摘要" }, // CMD_STUDY_OP_SUMMARY
    { 4400u, 43801u, false, true , L"添加变量" }, // CMD_RES_ADD_VAR
    { 4401u, 63099u, false, true , L"结果计算器" }, // CMD_RES_CALC_DLG
    { 4402u, 33051u, true , false, L"统计摘要" }, // CMD_RES_STATS_SUMMARY
    { 4403u, 32904u, false, true , L"分布图 / 直方图" }, // CMD_RES_HISTOGRAM
    { 4404u, 40952u, true , false, L"'公差限制'管理器" }, // CMD_RES_TOLERANCE_DLG
    { 4405u, 41297u, true , false, L"公差限制" }, // CMD_RES_TOLERANCE_TOGGLE
    { 4406u, 33016u, false, true , L"结果表 (全部)" }, // CMD_RES_FILTER_ALL
    { 4407u, 40049u, true , false, L"过滤 ISO 25178 (3D)" }, // CMD_RES_FILTER_3D
    { 4408u, 40173u, false, true , L"过滤 ISO 4287 (2D)" }, // CMD_RES_FILTER_2D
    { 4409u, 42340u, false, true , L"过滤空间/功能参数" }, // CMD_RES_FILTER_SPATIAL
    { 4410u, 41265u, false, true , L"导出结果 CSV" }, // CMD_RES_EXPORT_CSV
    { 4411u, 42879u, false, true , L"导出结果 TXT" }, // CMD_RES_EXPORT_TXT
    { 4450u, 53096u, true , false, L"应用 SmartFlow" }, // CMD_AUTO_SMARTFLOW_MENU
    { 4451u, 33306u, false, true , L"基础纹理 SmartFlow" }, // CMD_AUTO_SF_BASIC
    { 4452u, 33309u, true , false, L"ISO 粗糙度 SmartFlow" }, // CMD_AUTO_SF_ROUGHNESS
    { 4453u, 33307u, false, true , L"SmartFlow 管理器" }, // CMD_AUTO_SF_PROFILE
    { 4454u, 33302u, false, true , L"修复降噪 SmartFlow" }, // CMD_AUTO_SF_REPAIR
    { 4455u, 52248u, false, true , L"微结构小波 SmartFlow" }, // CMD_AUTO_SF_MEXICAN
    { 4456u, 50140u, true , false, L"应用 4 视图模板" }, // CMD_AUTO_APPLY_TEMPLATE_QUAD
    { 4457u, 50795u, false, true , L"新建统计文档" }, // CMD_AUTO_APPLY_TEMPLATE_SINGLE
    { 4458u, 52411u, false, true , L"运算符设置" }, // CMD_AUTO_OP_SETTINGS
    { 4500u, 55227u, false, true , L"页面浏览器面板" }, // CMD_VIEW_PAGE_PANEL
    { 4501u, 42865u, false, true , L"收藏夹面板" }, // CMD_VIEW_FAV_PANEL
    { 4502u, 50706u, false, true , L"状态栏 / 工作区" }, // CMD_VIEW_STATUSBAR
    { 4503u, 52183u, false, true , L"显示仅屏幕显示的框架" }, // CMD_VIEW_RIGHT_PANEL
    { 4504u, 52182u, false, true , L"磁栅" }, // CMD_VIEW_SNAP_GRID
    { 4505u, 52221u, false, true , L"显示点" }, // CMD_VIEW_SHOW_DOTS
    { 4506u, 52240u, false, true , L"显示网格" }, // CMD_VIEW_SHOW_LINES
    { 4507u, 53097u, false, true , L"位置边距" }, // CMD_VIEW_MARGINS
    { 4508u, 53098u, false, true , L"显示非打印区域" }, // CMD_VIEW_NONPRINT
    { 4509u, 42339u, false, true , L"缩放" }, // CMD_VIEW_ZOOM_DLG
    { 4510u, 55226u, false, true , L"100%" }, // CMD_VIEW_ZOOM_100
    { 4511u, 55227u, false, true , L"整个页面" }, // CMD_VIEW_ZOOM_FIT
    { 4512u, 55229u, false, true , L"页面宽度" }, // CMD_VIEW_ZOOM_WIDTH
    { 4513u, 55230u, false, true , L"连续显示" }, // CMD_VIEW_ZOOM_IN
    { 4514u, 55231u, false, true , L"逐页" }, // CMD_VIEW_ZOOM_OUT
    { 4515u, 42978u, false, true , L"主题外观切换" }, // CMD_VIEW_THEME_TOGGLE
    { 4550u, 43127u, false, true , L"主页" }, // CMD_HELP_HOME_WELCOME
    { 4551u, 52490u, false, true , L"要知道的5个字" }, // CMD_HELP_5WORDS
    { 4552u, 52600u, false, true , L"教程" }, // CMD_HELP_TUTORIAL
    { 4553u, 52500u, false, true , L"分析示例" }, // CMD_HELP_EXAMPLES_MENU
    { 4554u, 57670u, false, true , L"参考指南" }, // CMD_HELP_REF_GUIDE
    { 4555u, 50378u, true , false, L"支持中心 / 诊断" }, // CMD_HELP_DIAG_SUPPORT
    { 4556u, 22807u, false, true , L"许可证" }, // CMD_HELP_LICENSE
    { 4557u, 50382u, true , false, L"选择产品" }, // CMD_HELP_SELECT_PRODUCT
    { 4558u, 57664u, false, true , L"关于 MountainsLab® Premium" }, // CMD_HELP_ABOUT
    { 4600u, 41209u, true , false, L"快速预处理" }, // CMD_CTX_QUICK_PREPROC
    { 4601u,  3904u, true , false, L"快速提取" }, // CMD_CTX_QUICK_EXTRACT
    { 4602u, 41028u, true , false, L"框架轮廓" }, // CMD_CTX_FRAME_BORDER
    { 4603u, 41041u, false, true , L"框架填充" }, // CMD_CTX_FRAME_FILL
    { 4604u, 52243u, false, true , L"标题" }, // CMD_CTX_FRAME_TITLE
    { 4605u, 39811u, false, true , L"光标" }, // CMD_CTX_CURSOR_TOGGLE
    { 4606u, 43116u, false, true , L"案例的调色板" }, // CMD_CTX_PALETTE_MENU
    { 4607u, 41014u, false, true , L"Rainbow 调色板" }, // CMD_CTX_PAL_RAINBOW
    { 4608u, 41318u, false, true , L"Viridis 调色板" }, // CMD_CTX_PAL_VIRIDIS
    { 4609u, 41785u, true , false, L"Copper 调色板" }, // CMD_CTX_PAL_COPPER
    { 4610u, 64185u, false, true , L"Grayscale 调色板" }, // CMD_CTX_PAL_GRAY
    { 4611u, 32997u, false, true , L"反转颜色" }, // CMD_CTX_PAL_INVERT
    { 4612u, 42926u, false, true , L"颜色标度 / 直方图" }, // CMD_CTX_COLORBAR_HIST
    { 4613u, 42925u, false, true , L"增强 Z (上)" }, // CMD_CTX_ENHANCE_Z_UP
    { 4614u, 63218u, false, true , L"增强 Z (下)" }, // CMD_CTX_ENHANCE_Z_DOWN
    { 4615u, 39951u, true , false, L"轴设置" }, // CMD_CTX_AXIS_DLG
    { 4616u, 41010u, true , false, L"3D 网格 / 线框" }, // CMD_CTX_WIREFRAME
    { 4617u, 40950u, false, true , L"导出为图像 PNG" }, // CMD_CTX_EXPORT_FRAME_PNG
    { 4618u, 40951u, true , false, L"全屏模式" }, // CMD_CTX_FULLSCREEN_TOGGLE
    { 4619u, 42477u, false, true , L"隐藏框架" }, // CMD_CTX_HIDE_FRAME
    { 4620u, 55223u, false, true , L"属性" }, // CMD_CTX_PROPS_DLG
};

inline constexpr UINT kQatCmdIds[9] = {
    4001u, 4002u, 4006u, 4007u, 4008u, 4009u, 4024u, 4150u, 4152u
};

struct DockingPaneIconSpec {
    UINT pane_id;
    UINT cmd_id;
    UINT primary_icon_id;
    const wchar_t* title_zh;
};

inline constexpr DockingPaneIconSpec kDockingPanes[4] = {
    { 101u, 4500u, 55227u, L"页面浏览器" },
    { 102u, 4006u, 43761u, L"文件浏览器" },
    { 103u, 4503u, 33014u, L"工作流程" },
    { 104u, 4406u, 33016u, L"结果管理器" },
};

struct RibbonTabRange {
    int tab_index;
    UINT cmd_first;
    UINT cmd_last;
    const wchar_t* title_zh;
};

inline constexpr RibbonTabRange kRibbonTabs[10] = {
    { 0, 4001u, 4028u, L"文档" },
    { 1, 4100u, 4114u, L"插图" },
    { 2, 4150u, 4161u, L"案例材料" },
    { 3, 4200u, 4230u, L"运算符" },
    { 4, 4300u, 4317u, L"案例" },
    { 5, 4400u, 4411u, L"结果" },
    { 6, 4450u, 4458u, L"自动化" },
    { 7, 4500u, 4515u, L"视图" },
    { 8, 4550u, 4558u, L"帮助" },
    { 9, 4600u, 4620u, L"伪色视图" },
};

// Sorted integer RT_GROUP_ICON IDs present in ResourceDarkTheme.dll / ResourceLightTheme.dll
inline constexpr UINT kDarkThemeGroupIconIds[888] = {
    35u, 241u, 401u, 404u, 405u, 414u, 420u, 421u, 433u, 453u, 542u, 1404u,
    1474u, 1486u, 1488u, 1644u, 1645u, 1646u, 1647u, 1776u, 1792u, 1902u, 2012u, 2013u,
    2014u, 2088u, 3904u, 3905u, 3906u, 3907u, 7680u, 7689u, 8928u, 9195u, 9196u, 10088u,
    11203u, 32772u, 32773u, 32784u, 32786u, 32791u, 32794u, 32795u, 32805u, 32818u, 32910u, 32911u,
    32913u, 32917u, 32919u, 32920u, 32921u, 32928u, 32943u, 32948u, 32950u, 32954u, 32955u, 32969u,
    32972u, 32973u, 32980u, 32981u, 32982u, 32994u, 33000u, 33002u, 33011u, 33013u, 33014u, 33021u,
    33032u, 33033u, 33034u, 33035u, 33036u, 33040u, 33045u, 33051u, 33052u, 33054u, 33055u, 33309u,
    39786u, 39787u, 39788u, 39796u, 39797u, 39799u, 39800u, 39801u, 39802u, 39803u, 39806u, 39810u,
    39815u, 39816u, 39817u, 39818u, 39819u, 39820u, 39822u, 39823u, 39834u, 39836u, 39840u, 39842u,
    39846u, 39847u, 39866u, 39867u, 39868u, 39869u, 39874u, 39876u, 39877u, 39879u, 39880u, 39887u,
    39894u, 39895u, 39900u, 39901u, 39902u, 39903u, 39905u, 39906u, 39907u, 39909u, 39916u, 39917u,
    39935u, 39947u, 39951u, 39952u, 39953u, 39967u, 39968u, 39977u, 39988u, 39991u, 39999u, 40007u,
    40011u, 40019u, 40026u, 40027u, 40028u, 40042u, 40043u, 40044u, 40045u, 40046u, 40047u, 40048u,
    40049u, 40055u, 40064u, 40065u, 40066u, 40070u, 40082u, 40083u, 40084u, 40085u, 40087u, 40088u,
    40101u, 40159u, 40160u, 40161u, 40184u, 40185u, 40188u, 40924u, 40942u, 40951u, 40952u, 40953u,
    40954u, 40958u, 40961u, 40967u, 40971u, 40990u, 40993u, 41004u, 41005u, 41010u, 41011u, 41012u,
    41017u, 41018u, 41019u, 41020u, 41021u, 41022u, 41023u, 41024u, 41026u, 41028u, 41029u, 41030u,
    41031u, 41032u, 41036u, 41045u, 41046u, 41053u, 41059u, 41060u, 41061u, 41063u, 41064u, 41065u,
    41070u, 41077u, 41080u, 41083u, 41086u, 41088u, 41089u, 41090u, 41091u, 41099u, 41100u, 41101u,
    41106u, 41109u, 41111u, 41112u, 41114u, 41115u, 41116u, 41118u, 41119u, 41120u, 41121u, 41136u,
    41146u, 41147u, 41149u, 41150u, 41152u, 41153u, 41161u, 41162u, 41164u, 41165u, 41166u, 41167u,
    41168u, 41173u, 41174u, 41176u, 41177u, 41178u, 41181u, 41183u, 41200u, 41201u, 41202u, 41204u,
    41205u, 41206u, 41207u, 41208u, 41209u, 41217u, 41218u, 41237u, 41238u, 41242u, 41244u, 41247u,
    41248u, 41249u, 41261u, 41267u, 41268u, 41269u, 41270u, 41271u, 41273u, 41278u, 41286u, 41288u,
    41290u, 41291u, 41292u, 41295u, 41296u, 41297u, 41298u, 41299u, 41301u, 41304u, 41305u, 41311u,
    41312u, 41314u, 41315u, 41316u, 41319u, 41320u, 41323u, 41324u, 41325u, 41327u, 41337u, 41338u,
    41343u, 41344u, 41358u, 41359u, 41360u, 41368u, 41372u, 41374u, 41391u, 41392u, 41403u, 41404u,
    41411u, 41421u, 41423u, 41424u, 41427u, 41431u, 41434u, 41441u, 41450u, 41454u, 41462u, 41463u,
    41464u, 41465u, 41471u, 41473u, 41481u, 41482u, 41483u, 41494u, 41496u, 41497u, 41498u, 41501u,
    41503u, 41504u, 41506u, 41507u, 41508u, 41509u, 41510u, 41512u, 41550u, 41557u, 41559u, 41561u,
    41562u, 41563u, 41564u, 41567u, 41568u, 41569u, 41571u, 41572u, 41579u, 41592u, 41595u, 41611u,
    41612u, 41613u, 41615u, 41625u, 41632u, 41634u, 41651u, 41659u, 41672u, 41774u, 41777u, 41785u,
    41787u, 41794u, 41795u, 41823u, 41828u, 41875u, 41880u, 41882u, 41909u, 41910u, 41927u, 41928u,
    41929u, 41931u, 41932u, 41933u, 41970u, 41971u, 41972u, 41973u, 41974u, 41975u, 41982u, 41996u,
    41998u, 42012u, 42013u, 42042u, 42043u, 42203u, 42204u, 42205u, 42206u, 42207u, 42208u, 42209u,
    42214u, 42216u, 42217u, 42218u, 42219u, 42223u, 42224u, 42228u, 42232u, 42233u, 42238u, 42245u,
    42246u, 42247u, 42248u, 42317u, 42318u, 42319u, 42337u, 42346u, 42353u, 42357u, 42364u, 42365u,
    42366u, 42368u, 42369u, 42370u, 42371u, 42372u, 42373u, 42374u, 42375u, 42385u, 42387u, 42388u,
    42396u, 42399u, 42401u, 42402u, 42404u, 42405u, 42411u, 42413u, 42414u, 42415u, 42416u, 42417u,
    42418u, 42419u, 42420u, 42421u, 42422u, 42423u, 42424u, 42425u, 42428u, 42429u, 42430u, 42431u,
    42432u, 42433u, 42434u, 42435u, 42436u, 42437u, 42439u, 42440u, 42441u, 42443u, 42444u, 42445u,
    42446u, 42447u, 42448u, 42449u, 42450u, 42451u, 42452u, 42456u, 42457u, 42458u, 42459u, 42461u,
    42462u, 42468u, 42474u, 42478u, 42480u, 42481u, 42486u, 42488u, 42489u, 42490u, 42494u, 42495u,
    42496u, 42497u, 42499u, 42502u, 42505u, 42506u, 42509u, 42511u, 42512u, 42513u, 42514u, 42520u,
    42523u, 42526u, 42529u, 42531u, 42532u, 42533u, 42534u, 42535u, 42538u, 42539u, 42540u, 42541u,
    42542u, 42543u, 42544u, 42545u, 42546u, 42547u, 42548u, 42549u, 42551u, 42559u, 42560u, 42561u,
    42562u, 42563u, 42564u, 42565u, 42566u, 42568u, 42569u, 42575u, 42577u, 42578u, 42579u, 42580u,
    42581u, 42582u, 42583u, 42584u, 42585u, 42586u, 42592u, 42600u, 42619u, 42620u, 42621u, 42622u,
    42624u, 42627u, 42628u, 42629u, 42630u, 42633u, 42634u, 42635u, 42636u, 42637u, 42638u, 42640u,
    42642u, 42643u, 42645u, 42646u, 42647u, 42648u, 42649u, 42650u, 42655u, 42781u, 42783u, 42784u,
    42785u, 42786u, 42790u, 42794u, 42800u, 42803u, 42804u, 42807u, 42809u, 42812u, 42813u, 42814u,
    42815u, 42828u, 42829u, 42838u, 42843u, 42844u, 42846u, 42847u, 42849u, 42852u, 42853u, 42854u,
    42858u, 42860u, 42861u, 42867u, 42870u, 42871u, 42872u, 42873u, 42874u, 42875u, 42876u, 42877u,
    42893u, 42894u, 42897u, 42901u, 42902u, 42903u, 42905u, 42916u, 42921u, 42927u, 42939u, 42945u,
    42947u, 42957u, 42960u, 42961u, 42965u, 42966u, 42967u, 42968u, 42969u, 42970u, 42972u, 42973u,
    42976u, 42977u, 42983u, 42990u, 42994u, 43021u, 43030u, 43031u, 43106u, 43288u, 43289u, 43290u,
    43800u, 50140u, 50378u, 50382u, 50564u, 52232u, 52264u, 52406u, 52407u, 52409u, 52412u, 52413u,
    52414u, 53096u, 57643u, 57644u, 63100u, 63102u, 63103u, 63104u, 63105u, 63106u, 63107u, 63112u,
    63114u, 63115u, 63116u, 63117u, 63118u, 63119u, 63122u, 63123u, 63126u, 63127u, 63128u, 63129u,
    63132u, 63134u, 63136u, 63139u, 63140u, 63141u, 63142u, 63145u, 63146u, 63147u, 63148u, 63150u,
    63151u, 63153u, 63155u, 63157u, 63158u, 63162u, 63163u, 63164u, 63165u, 63166u, 63168u, 63170u,
    63171u, 63172u, 63173u, 63174u, 63175u, 63176u, 63177u, 63179u, 63180u, 63181u, 63182u, 63183u,
    63184u, 63185u, 63186u, 63187u, 63189u, 63190u, 63193u, 63195u, 63196u, 63198u, 63201u, 63202u,
    63204u, 63206u, 63208u, 63209u, 63210u, 63211u, 63212u, 63214u, 63215u, 63217u, 63219u, 63220u,
    63222u, 63223u, 63224u, 63225u, 63226u, 63227u, 63228u, 63230u, 63231u, 63232u, 63233u, 63234u,
    63235u, 63236u, 63238u, 63240u, 63241u, 63242u, 63243u, 63244u, 63245u, 63246u, 63247u, 63249u,
    63251u, 63252u, 63254u, 63255u, 63256u, 63257u, 63258u, 63260u, 63261u, 63262u, 63263u, 63264u,
    63266u, 63271u, 63272u, 63273u, 63274u, 63275u, 63276u, 63277u, 63280u, 63281u, 63284u, 63285u,
    63286u, 63287u, 63288u, 63289u, 63290u, 63291u, 63292u, 63293u, 63294u, 63295u, 63296u, 63297u,
    63298u, 63299u, 63300u, 63301u, 63302u, 63303u, 63304u, 63307u, 63308u, 63309u, 63310u, 63311u,
    63312u, 63314u, 63315u, 63316u, 63317u, 63319u, 63320u, 63321u, 63322u, 63323u, 63324u, 63325u,
    63326u, 63328u, 63329u, 63330u, 63331u, 63332u, 63333u, 63334u, 63335u, 63336u, 63338u, 63339u,
    63340u, 63341u, 63342u, 63343u, 63345u, 63446u, 63447u, 63449u, 63450u, 63451u, 63452u, 63453u,
    63454u, 63455u, 63456u, 63457u, 63458u, 63459u, 63460u, 63461u, 63462u, 63463u, 63464u, 63467u
};

// Sorted integer RT_GROUP_ICON IDs present in MountainsLab Portable
inline constexpr UINT kMountainsGroupIconIds[1367] = {
    2u, 3u, 10u, 12u, 23u, 24u, 36u, 78u, 79u, 80u, 81u, 82u,
    101u, 255u, 278u, 279u, 299u, 308u, 347u, 381u, 385u, 386u, 402u, 403u,
    407u, 412u, 413u, 415u, 419u, 422u, 425u, 427u, 428u, 440u, 445u, 452u,
    454u, 489u, 495u, 543u, 561u, 601u, 645u, 646u, 647u, 657u, 703u, 704u,
    708u, 717u, 718u, 719u, 720u, 722u, 723u, 728u, 729u, 730u, 733u, 734u,
    738u, 739u, 740u, 741u, 743u, 744u, 763u, 764u, 765u, 766u, 767u, 768u,
    769u, 781u, 790u, 791u, 840u, 854u, 855u, 866u, 888u, 890u, 903u, 904u,
    910u, 936u, 937u, 940u, 941u, 958u, 959u, 960u, 961u, 962u, 970u, 971u,
    989u, 991u, 1032u, 1033u, 1037u, 1038u, 1191u, 1195u, 1202u, 1203u, 1209u, 1211u,
    1212u, 1276u, 1278u, 1281u, 1282u, 1299u, 1300u, 1308u, 1309u, 1310u, 1311u, 1312u,
    1313u, 1316u, 1317u, 1318u, 1319u, 1320u, 1324u, 1333u, 1393u, 1397u, 1445u, 1446u,
    1448u, 1450u, 1487u, 1499u, 1510u, 1511u, 1512u, 1513u, 1514u, 1515u, 1519u, 1526u,
    1548u, 1549u, 1557u, 1562u, 1563u, 1564u, 1590u, 1591u, 1592u, 1594u, 1595u, 1596u,
    1597u, 1598u, 1599u, 1619u, 1640u, 1643u, 1673u, 1727u, 1736u, 1755u, 1756u, 1757u,
    1758u, 1759u, 1780u, 1781u, 1793u, 1794u, 1795u, 1809u, 1811u, 1812u, 1813u, 1824u,
    1825u, 1826u, 1827u, 1828u, 1829u, 1832u, 1833u, 1834u, 1883u, 1884u, 1924u, 1926u,
    1927u, 1930u, 2016u, 2017u, 2018u, 2024u, 2025u, 2026u, 2028u, 2029u, 2032u, 2033u,
    2034u, 2035u, 2036u, 2037u, 2071u, 2092u, 2117u, 2118u, 2151u, 2155u, 2156u, 2203u,
    2206u, 2220u, 2221u, 2222u, 2223u, 2224u, 2225u, 2226u, 2227u, 2230u, 2233u, 2244u,
    2245u, 2246u, 2249u, 2273u, 2279u, 2280u, 2281u, 2282u, 2283u, 2284u, 2285u, 2286u,
    2287u, 2288u, 2291u, 2485u, 2515u, 2516u, 2517u, 2518u, 2519u, 2520u, 2521u, 2522u,
    2523u, 2532u, 2533u, 2534u, 2535u, 2536u, 2537u, 2538u, 2539u, 2540u, 2541u, 2542u,
    2543u, 2544u, 2545u, 2546u, 2547u, 2548u, 2549u, 2606u, 2607u, 2608u, 2613u, 2614u,
    2615u, 2888u, 2889u, 2890u, 2892u, 2896u, 2897u, 2899u, 2900u, 3900u, 3901u, 3902u,
    3903u, 5527u, 7312u, 7313u, 7314u, 7315u, 7316u, 7318u, 7319u, 7320u, 7372u, 7631u,
    7632u, 7639u, 7676u, 7678u, 7687u, 7704u, 7749u, 7774u, 8405u, 8409u, 8889u, 8898u,
    8899u, 9194u, 9197u, 9198u, 9199u, 9200u, 9201u, 9314u, 9373u, 9374u, 9375u, 9376u,
    9389u, 9405u, 12119u, 12231u, 12232u, 12233u, 12234u, 12235u, 12236u, 12248u, 13431u, 13434u,
    13435u, 13436u, 13437u, 13438u, 13439u, 14095u, 14096u, 14097u, 14098u, 14099u, 14102u, 14103u,
    14109u, 21024u, 21026u, 21027u, 21049u, 21054u, 21055u, 21056u, 21058u, 21059u, 22792u, 22793u,
    22794u, 22795u, 22801u, 22807u, 22815u, 22816u, 22817u, 22824u, 24045u, 24046u, 24047u, 32769u,
    32770u, 32771u, 32774u, 32775u, 32778u, 32783u, 32785u, 32787u, 32788u, 32789u, 32790u, 32792u,
    32793u, 32796u, 32797u, 32798u, 32799u, 32800u, 32801u, 32802u, 32803u, 32804u, 32806u, 32807u,
    32808u, 32810u, 32811u, 32812u, 32813u, 32814u, 32815u, 32816u, 32817u, 32819u, 32888u, 32889u,
    32890u, 32891u, 32892u, 32893u, 32894u, 32895u, 32896u, 32897u, 32899u, 32900u, 32903u, 32904u,
    32905u, 32906u, 32907u, 32908u, 32909u, 32912u, 32914u, 32915u, 32916u, 32918u, 32922u, 32923u,
    32924u, 32925u, 32926u, 32927u, 32929u, 32930u, 32931u, 32932u, 32933u, 32934u, 32935u, 32936u,
    32937u, 32938u, 32939u, 32940u, 32941u, 32942u, 32944u, 32945u, 32946u, 32952u, 32953u, 32956u,
    32958u, 32959u, 32960u, 32961u, 32962u, 32964u, 32965u, 32966u, 32967u, 32968u, 32970u, 32971u,
    32974u, 32975u, 32976u, 32977u, 32978u, 32979u, 32983u, 32984u, 32985u, 32986u, 32987u, 32989u,
    32990u, 32991u, 32992u, 32993u, 32995u, 32996u, 32997u, 33003u, 33004u, 33005u, 33006u, 33007u,
    33009u, 33010u, 33012u, 33015u, 33016u, 33019u, 33020u, 33038u, 33039u, 33041u, 33042u, 33044u,
    33053u, 33302u, 33304u, 33306u, 33307u, 33308u, 33310u, 33311u, 33312u, 34000u, 34004u, 34005u,
    34102u, 34103u, 36002u, 36003u, 39793u, 39794u, 39795u, 39807u, 39811u, 39813u, 39838u, 39839u,
    39841u, 39844u, 39845u, 39873u, 39875u, 39878u, 39888u, 39890u, 39891u, 39892u, 39893u, 39896u,
    39897u, 39898u, 39899u, 39908u, 39921u, 39922u, 39924u, 39925u, 39936u, 39937u, 39938u, 39939u,
    39940u, 39941u, 39950u, 39954u, 39957u, 39958u, 39959u, 39961u, 39983u, 39986u, 39987u, 39992u,
    39993u, 39995u, 39998u, 40000u, 40004u, 40005u, 40006u, 40008u, 40009u, 40010u, 40018u, 40021u,
    40029u, 40030u, 40035u, 40036u, 40040u, 40041u, 40050u, 40062u, 40063u, 40071u, 40072u, 40073u,
    40074u, 40075u, 40076u, 40077u, 40080u, 40081u, 40086u, 40092u, 40093u, 40094u, 40095u, 40096u,
    40098u, 40099u, 40108u, 40109u, 40110u, 40112u, 40114u, 40151u, 40152u, 40154u, 40155u, 40156u,
    40157u, 40158u, 40162u, 40170u, 40171u, 40173u, 40180u, 40181u, 40182u, 40183u, 40186u, 40910u,
    40911u, 40912u, 40919u, 40920u, 40921u, 40930u, 40939u, 40940u, 40941u, 40943u, 40944u, 40948u,
    40950u, 40955u, 40957u, 40962u, 40963u, 40964u, 40965u, 40970u, 40972u, 40973u, 40982u, 40984u,
    40985u, 40986u, 40987u, 40988u, 40989u, 40991u, 40992u, 40995u, 40996u, 40997u, 40998u, 40999u,
    41000u, 41001u, 41002u, 41006u, 41007u, 41008u, 41009u, 41013u, 41014u, 41015u, 41025u, 41027u,
    41033u, 41038u, 41039u, 41040u, 41041u, 41048u, 41049u, 41050u, 41054u, 41056u, 41057u, 41062u,
    41066u, 41067u, 41068u, 41073u, 41074u, 41076u, 41078u, 41079u, 41081u, 41082u, 41084u, 41095u,
    41096u, 41097u, 41098u, 41103u, 41104u, 41105u, 41107u, 41108u, 41110u, 41113u, 41123u, 41124u,
    41126u, 41127u, 41128u, 41129u, 41130u, 41131u, 41132u, 41133u, 41134u, 41137u, 41138u, 41139u,
    41141u, 41142u, 41143u, 41144u, 41145u, 41148u, 41151u, 41156u, 41157u, 41158u, 41159u, 41160u,
    41163u, 41169u, 41171u, 41172u, 41179u, 41180u, 41184u, 41187u, 41194u, 41222u, 41223u, 41224u,
    41225u, 41226u, 41227u, 41228u, 41230u, 41231u, 41232u, 41233u, 41234u, 41235u, 41236u, 41239u,
    41243u, 41245u, 41251u, 41252u, 41254u, 41263u, 41264u, 41265u, 41277u, 41279u, 41284u, 41285u,
    41287u, 41293u, 41294u, 41303u, 41307u, 41313u, 41318u, 41321u, 41322u, 41329u, 41330u, 41331u,
    41332u, 41333u, 41334u, 41336u, 41341u, 41345u, 41346u, 41348u, 41349u, 41350u, 41366u, 41367u,
    41369u, 41379u, 41380u, 41381u, 41393u, 41394u, 41396u, 41426u, 41443u, 41444u, 41452u, 41467u,
    41472u, 41478u, 41479u, 41492u, 41502u, 41511u, 41513u, 41514u, 41515u, 41518u, 41519u, 41525u,
    41530u, 41533u, 41534u, 41535u, 41536u, 41537u, 41538u, 41539u, 41540u, 41541u, 41542u, 41543u,
    41544u, 41549u, 41552u, 41553u, 41565u, 41566u, 41570u, 41573u, 41574u, 41576u, 41578u, 41586u,
    41587u, 41588u, 41590u, 41598u, 41599u, 41600u, 41603u, 41604u, 41605u, 41610u, 41618u, 41619u,
    41620u, 41626u, 41627u, 41629u, 41631u, 41635u, 41652u, 41658u, 41660u, 41662u, 41664u, 41665u,
    41666u, 41667u, 41675u, 41756u, 41757u, 41759u, 41760u, 41761u, 41762u, 41763u, 41764u, 41765u,
    41766u, 41769u, 41770u, 41771u, 41772u, 41773u, 41776u, 41778u, 41779u, 41788u, 41790u, 41796u,
    41797u, 41814u, 41871u, 41872u, 41876u, 41879u, 41900u, 41905u, 41906u, 41930u, 41934u, 41935u,
    41936u, 41937u, 41938u, 41939u, 41940u, 41941u, 41952u, 41956u, 41957u, 41959u, 41960u, 41961u,
    41962u, 41963u, 41964u, 41965u, 41967u, 41977u, 41978u, 41979u, 41981u, 41983u, 41984u, 41991u,
    41992u, 41993u, 41997u, 42000u, 42001u, 42014u, 42015u, 42016u, 42017u, 42018u, 42019u, 42020u,
    42022u, 42024u, 42028u, 42029u, 42045u, 42054u, 42210u, 42212u, 42213u, 42215u, 42221u, 42222u,
    42225u, 42226u, 42227u, 42229u, 42230u, 42231u, 42234u, 42235u, 42304u, 42307u, 42308u, 42309u,
    42310u, 42312u, 42320u, 42323u, 42332u, 42335u, 42338u, 42339u, 42340u, 42341u, 42342u, 42343u,
    42345u, 42350u, 42351u, 42352u, 42354u, 42356u, 42358u, 42360u, 42361u, 42362u, 42363u, 42367u,
    42378u, 42379u, 42380u, 42381u, 42382u, 42383u, 42384u, 42386u, 42389u, 42391u, 42392u, 42393u,
    42394u, 42395u, 42397u, 42398u, 42400u, 42403u, 42406u, 42426u, 42427u, 42442u, 42453u, 42454u,
    42455u, 42469u, 42471u, 42472u, 42473u, 42475u, 42476u, 42477u, 42479u, 42482u, 42483u, 42484u,
    42485u, 42487u, 42492u, 42503u, 42504u, 42507u, 42508u, 42510u, 42516u, 42536u, 42550u, 42552u,
    42553u, 42554u, 42555u, 42556u, 42557u, 42558u, 42587u, 42588u, 42589u, 42590u, 42591u, 42597u,
    42598u, 42599u, 42601u, 42780u, 42782u, 42801u, 42802u, 42805u, 42806u, 42817u, 42818u, 42819u,
    42821u, 42826u, 42831u, 42835u, 42836u, 42837u, 42839u, 42840u, 42841u, 42842u, 42848u, 42850u,
    42855u, 42856u, 42862u, 42863u, 42864u, 42865u, 42879u, 42880u, 42881u, 42883u, 42884u, 42885u,
    42886u, 42887u, 42888u, 42892u, 42898u, 42899u, 42900u, 42904u, 42906u, 42907u, 42909u, 42911u,
    42915u, 42917u, 42918u, 42919u, 42925u, 42926u, 42930u, 42935u, 42936u, 42937u, 42938u, 42944u,
    42959u, 42962u, 42963u, 42964u, 42971u, 42974u, 42978u, 42984u, 42985u, 42987u, 42991u, 42993u,
    43003u, 43005u, 43006u, 43007u, 43008u, 43009u, 43010u, 43011u, 43012u, 43013u, 43014u, 43015u,
    43016u, 43023u, 43027u, 43028u, 43033u, 43109u, 43116u, 43123u, 43124u, 43125u, 43127u, 43130u,
    43131u, 43132u, 43133u, 43284u, 43286u, 43293u, 43303u, 43307u, 43308u, 43309u, 43310u, 43312u,
    43313u, 43320u, 43322u, 43376u, 43379u, 43381u, 43389u, 43397u, 43399u, 43761u, 43795u, 43801u,
    44164u, 44165u, 44166u, 44167u, 44168u, 44169u, 44170u, 44171u, 50145u, 50152u, 50273u, 50376u,
    50380u, 50381u, 50386u, 50692u, 50693u, 50694u, 50697u, 50698u, 50702u, 50706u, 50714u, 50725u,
    50726u, 50728u, 50730u, 50737u, 50738u, 50749u, 50750u, 50751u, 50761u, 50762u, 50763u, 50766u,
    50767u, 50773u, 50774u, 50775u, 50789u, 50790u, 50795u, 50796u, 50797u, 50812u, 50813u, 50814u,
    50815u, 50816u, 51052u, 51053u, 51054u, 51055u, 51056u, 51057u, 52117u, 52178u, 52182u, 52183u,
    52189u, 52192u, 52193u, 52196u, 52207u, 52221u, 52222u, 52223u, 52224u, 52225u, 52228u, 52230u,
    52231u, 52239u, 52240u, 52243u, 52248u, 52258u, 52259u, 52260u, 52263u, 52265u, 52410u, 52411u,
    52415u, 52417u, 52418u, 52490u, 52500u, 52600u, 53097u, 53098u, 53099u, 53100u, 53101u, 53102u,
    53103u, 53104u, 53105u, 53110u, 53111u, 53112u, 55220u, 55223u, 55226u, 55227u, 55228u, 55229u,
    55230u, 55231u, 55269u, 57600u, 57601u, 57602u, 57603u, 57604u, 57606u, 57607u, 57609u, 57634u,
    57635u, 57637u, 57642u, 57664u, 57670u, 63099u, 63101u, 63108u, 63109u, 63110u, 63111u, 63113u,
    63120u, 63121u, 63124u, 63125u, 63130u, 63131u, 63133u, 63135u, 63137u, 63138u, 63143u, 63149u,
    63152u, 63154u, 63156u, 63159u, 63160u, 63169u, 63178u, 63191u, 63192u, 63197u, 63199u, 63203u,
    63205u, 63207u, 63213u, 63216u, 63218u, 63221u, 63229u, 63237u, 63239u, 63248u, 63250u, 63253u,
    63259u, 63265u, 63267u, 63268u, 63269u, 63270u, 63278u, 63282u, 63283u, 63305u, 63306u, 63313u,
    63318u, 63327u, 63337u, 63344u, 63448u, 63465u, 63466u, 63468u, 63469u, 64163u, 64164u, 64165u,
    64166u, 64185u, 64191u, 64192u, 64193u, 64194u, 64195u, 64196u, 64197u, 64198u, 64199u
};

// ---------------------------------------------------------------------------
// Lookup & Win32 Icon Loader Helpers
// ---------------------------------------------------------------------------
inline const CmdIconBinding* FindCmdIconBinding(UINT cmdId) noexcept {
    const auto* first = kCmdIconBindings;
    const auto* last  = kCmdIconBindings + (sizeof(kCmdIconBindings) / sizeof(kCmdIconBindings[0]));
    const auto* it = std::lower_bound(first, last, cmdId,
        [](const CmdIconBinding& entry, UINT val) { return entry.cmd_id < val; });
    if (it != last && it->cmd_id == cmdId) {
        return it;
    }
    return nullptr;
}

inline UINT ResolveM11IconResourceId(UINT cmdId) noexcept {
    if (const CmdIconBinding* binding = FindCmdIconBinding(cmdId)) {
        return binding->native_res_id;
    }
    return cmdId;
}

inline bool IsDarkThemeIconId(UINT nativeResId) noexcept {
    const auto* first = kDarkThemeGroupIconIds;
    const auto* last  = kDarkThemeGroupIconIds + (sizeof(kDarkThemeGroupIconIds) / sizeof(kDarkThemeGroupIconIds[0]));
    return std::binary_search(first, last, nativeResId);
}

inline bool IsMountainsIconId(UINT nativeResId) noexcept {
    const auto* first = kMountainsGroupIconIds;
    const auto* last  = kMountainsGroupIconIds + (sizeof(kMountainsGroupIconIds) / sizeof(kMountainsGroupIconIds[0]));
    return std::binary_search(first, last, nativeResId);
}

// Loads the best-matching icon size cleanly via LoadImageW.
// Accepts either an m11::M11Cmd (4001..4620) or a native PE RT_GROUP_ICON ID.
// Tries hDarkRes first and falls back to hMntDll. Caller owns the returned HICON (DestroyIcon).
inline HICON LoadM11ThemeIcon(HMODULE hDarkRes, HMODULE hMntDll, UINT cmdId, int cx, int cy) noexcept {
    const UINT resId = ResolveM11IconResourceId(cmdId);
    if (resId == 0u || resId > 0xFFFFu) {
        return nullptr;
    }
    const UINT flags = (cx <= 0 || cy <= 0) ? (LR_DEFAULTCOLOR | LR_DEFAULTSIZE) : LR_DEFAULTCOLOR;
    const int reqCx = (cx > 0) ? cx : 0;
    const int reqCy = (cy > 0) ? cy : 0;
    LPCWSTR resName = MAKEINTRESOURCEW(static_cast<WORD>(resId));

    HICON hIcon = nullptr;
    if (hDarkRes != nullptr) {
        hIcon = static_cast<HICON>(::LoadImageW(hDarkRes, resName, IMAGE_ICON, reqCx, reqCy, flags));
    }
    if (hIcon == nullptr && hMntDll != nullptr) {
        hIcon = static_cast<HICON>(::LoadImageW(hMntDll, resName, IMAGE_ICON, reqCx, reqCy, flags));
    }
    return hIcon;
}

} // namespace m11::res
