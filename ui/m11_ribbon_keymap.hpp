#pragma once
// Authentic MountainsLab(R) Premium 11.1 Ribbon 2D Keymap, Overlays & Dropdown Menus
// Mapped pixel-accurately from static/ribbons/tab_0.png .. tab_9.png (1534x145)
// and static/ribbons/qat_strip.png (430x45).

#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>
#include <cwchar>
#include <string>
#include <vector>

namespace m11 {

#ifndef M11_CMD_ENUM_DEFINED
#define M11_CMD_ENUM_DEFINED
enum M11Cmd : int {
    // QAT / Backstage / Tab 0: 文档
    CMD_BACKSTAGE_OPEN        = 4001,
    CMD_NEW_DOC_BLANK         = 4002,
    CMD_NEW_DOC_SINGLE        = 4003,
    CMD_NEW_DOC_DUAL          = 4004,
    CMD_NEW_DOC_QUAD          = 4005,
    CMD_OPEN_SAMPLE_FILE      = 4006,
    CMD_SAVE_SUR_FILE         = 4007,
    CMD_UNDO_OP               = 4008,
    CMD_REDO_OP               = 4009,
    CMD_CLIP_CUT              = 4010,
    CMD_CLIP_COPY_IMG         = 4011,
    CMD_CLIP_PASTE            = 4012,
    CMD_SELECT_ALL_FRAMES     = 4013,
    CMD_DELETE_FRAME          = 4014,
    CMD_DUPLICATE_FRAME       = 4015,
    CMD_PAGE_SIZE_DLG         = 4016,
    CMD_PAGE_PORTRAIT         = 4017,
    CMD_PAGE_LANDSCAPE        = 4018,
    CMD_PAGE_SAVE_SETUP       = 4019,
    CMD_DOC_LOCK              = 4020,
    CMD_BG_MODE_MENU          = 4021,
    CMD_PAGE_INSERT           = 4022,
    CMD_PAGE_DELETE           = 4023,
    CMD_EXPORT_PDF_PRINT      = 4024,
    CMD_EXPORT_RTF_TXT        = 4025,
    CMD_EXPORT_PNG_IMG        = 4026,
    CMD_EXPORT_CSV_TABLE      = 4027,
    CMD_APP_EXIT              = 4028,

    // Tab 1: 插图
    CMD_ILLUST_TEXTBOX        = 4100,
    CMD_ILLUST_TEXT           = 4101,
    CMD_ILLUST_NOTE           = 4102,
    CMD_ILLUST_CALLOUT        = 4103,
    CMD_ILLUST_COLOR_BG       = 4104,
    CMD_ILLUST_IMG_FILE       = 4105,
    CMD_ILLUST_SHAPE_RECT     = 4106,
    CMD_ILLUST_SHAPE_CIRCLE   = 4107,
    CMD_ILLUST_SHAPE_ARROW    = 4108,
    CMD_ILLUST_SHAPE_LINE     = 4109,
    CMD_ILLUST_DATE           = 4110,
    CMD_ILLUST_PAGENUM        = 4111,
    CMD_ILLUST_USERINFO       = 4112,
    CMD_ILLUST_LOGO           = 4113,
    CMD_ILLUST_CLEAR_ANNOTS   = 4114,

    // Tab 2: 案例材料
    CMD_STUD_LOAD             = 4150,
    CMD_STUD_MULTICHANNEL     = 4151,
    CMD_STUD_SAVE             = 4152,
    CMD_STUD_DEVICE_INFO      = 4153,
    CMD_STUD_REPLACE          = 4154,
    CMD_STUD_MULTI_REPLACE    = 4155,
    CMD_STUD_RENAME           = 4156,
    CMD_STUD_EDIT_PROPS       = 4157,
    CMD_STUD_DELETE_UNUSED    = 4158,
    CMD_STUD_SYNTH_STEP       = 4159,
    CMD_STUD_SYNTH_WAVE       = 4160,
    CMD_STUD_SYNTH_PILLARS    = 4161,

    // Tab 3: 运算符
    CMD_OP_ROTATE_90          = 4200,
    CMD_OP_FLIP_X             = 4201,
    CMD_OP_FLIP_Y             = 4202,
    CMD_OP_INVERT_Z           = 4203,
    CMD_OP_Z_OFFSET_DLG       = 4204,
    CMD_OP_LEVEL_DLG          = 4205,
    CMD_OP_LEVEL_PLANE_FAST   = 4206,
    CMD_OP_LEVEL_ROW          = 4207,
    CMD_OP_FORM_DLG           = 4208,
    CMD_OP_FORM_POLY2_FAST    = 4209,
    CMD_OP_RESAMPLE           = 4210,
    CMD_OP_FILL_NMP           = 4211,
    CMD_OP_THRESH_DLG         = 4212,
    CMD_OP_OUTLIERS_REMOVE    = 4213,
    CMD_OP_SMOOTH_MEDIAN      = 4214,
    CMD_OP_SMOOTH_GAUSS       = 4215,
    CMD_OP_TIP_DECONV         = 4216,
    CMD_OP_FILTER_DLG         = 4217,
    CMD_OP_ISO_ROUGH_FAST     = 4218,
    CMD_OP_ISO_WAVE_FAST      = 4219,
    CMD_OP_FFT_FILTER         = 4220,
    CMD_OP_MORPH_FILTER       = 4221,
    CMD_OP_MEXICAN_7          = 4222,
    CMD_OP_BANDPASS           = 4223,
    CMD_OP_EXTRACT_PROF_H     = 4224,
    CMD_OP_EXTRACT_PROF_DIAG  = 4225,
    CMD_OP_EXTRACT_AREA       = 4226,
    CMD_OP_STITCH_INFO        = 4227,
    CMD_OP_MATH_DIFF          = 4228,
    CMD_OP_MATH_SQ            = 4229,
    CMD_OP_CLEAR_ALL          = 4230,

    // Tab 4: 案例
    CMD_STUDY_PSEUDO          = 4300,
    CMD_STUDY_3D              = 4301,
    CMD_STUDY_COLOC           = 4302,
    CMD_STUDY_PARAM_TABLE     = 4303,
    CMD_STUDY_DIST_MEAS       = 4304,
    CMD_STUDY_STEP_HEIGHT     = 4305,
    CMD_STUDY_STEP_TIGHT      = 4306,
    CMD_STUDY_STEP_WIDE       = 4307,
    CMD_STUDY_PARTICLES_DLG   = 4308,
    CMD_STUDY_PORES_DLG       = 4309,
    CMD_STUDY_SCALE_SENS      = 4310,
    CMD_STUDY_SLOPE_DIST      = 4311,
    CMD_STUDY_PSD_VIEW        = 4312,
    CMD_STUDY_ISOTROPY        = 4313,
    CMD_STUDY_ABBOTT_VIEW     = 4314,
    CMD_STUDY_VOLUME_PARAMS   = 4315,
    CMD_STUDY_ID_CARD         = 4316,
    CMD_STUDY_OP_SUMMARY      = 4317,

    // Tab 5: 结果
    CMD_RES_ADD_VAR           = 4400,
    CMD_RES_CALC_DLG          = 4401,
    CMD_RES_STATS_SUMMARY     = 4402,
    CMD_RES_HISTOGRAM         = 4403,
    CMD_RES_TOLERANCE_DLG     = 4404,
    CMD_RES_TOLERANCE_TOGGLE  = 4405,
    CMD_RES_FILTER_ALL        = 4406,
    CMD_RES_FILTER_3D         = 4407,
    CMD_RES_FILTER_2D         = 4408,
    CMD_RES_FILTER_SPATIAL    = 4409,
    CMD_RES_EXPORT_CSV        = 4410,
    CMD_RES_EXPORT_TXT        = 4411,

    // Tab 6: 自动化
    CMD_AUTO_SMARTFLOW_MENU        = 4450,
    CMD_AUTO_SF_BASIC              = 4451,
    CMD_AUTO_SF_ROUGHNESS          = 4452,
    CMD_AUTO_SF_PROFILE            = 4453,
    CMD_AUTO_SF_REPAIR             = 4454,
    CMD_AUTO_SF_MEXICAN            = 4455,
    CMD_AUTO_APPLY_TEMPLATE_QUAD   = 4456,
    CMD_AUTO_APPLY_TEMPLATE_SINGLE = 4457,
    CMD_AUTO_OP_SETTINGS           = 4458,

    // Tab 7: 视图
    CMD_VIEW_PAGE_PANEL       = 4500,
    CMD_VIEW_FAV_PANEL        = 4501,
    CMD_VIEW_STATUSBAR        = 4502,
    CMD_VIEW_RIGHT_PANEL      = 4503,
    CMD_VIEW_SNAP_GRID        = 4504,
    CMD_VIEW_SHOW_DOTS        = 4505,
    CMD_VIEW_SHOW_LINES       = 4506,
    CMD_VIEW_MARGINS          = 4507,
    CMD_VIEW_NONPRINT         = 4508,
    CMD_VIEW_ZOOM_DLG         = 4509,
    CMD_VIEW_ZOOM_100         = 4510,
    CMD_VIEW_ZOOM_FIT         = 4511,
    CMD_VIEW_ZOOM_WIDTH       = 4512,
    CMD_VIEW_ZOOM_IN          = 4513,
    CMD_VIEW_ZOOM_OUT         = 4514,
    CMD_VIEW_THEME_TOGGLE     = 4515,

    // Tab 8: 帮助
    CMD_HELP_HOME_WELCOME     = 4550,
    CMD_HELP_5WORDS           = 4551,
    CMD_HELP_TUTORIAL         = 4552,
    CMD_HELP_EXAMPLES_MENU    = 4553,
    CMD_HELP_REF_GUIDE        = 4554,
    CMD_HELP_DIAG_SUPPORT     = 4555,
    CMD_HELP_LICENSE          = 4556,
    CMD_HELP_SELECT_PRODUCT   = 4557,
    CMD_HELP_ABOUT            = 4558,

    // Tab 9: 伪色视图 (Contextual Surface View)
    CMD_CTX_QUICK_PREPROC     = 4600,
    CMD_CTX_QUICK_EXTRACT     = 4601,
    CMD_CTX_FRAME_BORDER      = 4602,
    CMD_CTX_FRAME_FILL        = 4603,
    CMD_CTX_FRAME_TITLE       = 4604,
    CMD_CTX_CURSOR_TOGGLE     = 4605,
    CMD_CTX_PALETTE_MENU      = 4606,
    CMD_CTX_PAL_RAINBOW       = 4607,
    CMD_CTX_PAL_VIRIDIS       = 4608,
    CMD_CTX_PAL_COPPER        = 4609,
    CMD_CTX_PAL_GRAY          = 4610,
    CMD_CTX_PAL_INVERT        = 4611,
    CMD_CTX_COLORBAR_HIST     = 4612,
    CMD_CTX_ENHANCE_Z_UP      = 4613,
    CMD_CTX_ENHANCE_Z_DOWN    = 4614,
    CMD_CTX_AXIS_DLG          = 4615,
    CMD_CTX_WIREFRAME         = 4616,
    CMD_CTX_EXPORT_FRAME_PNG  = 4617,
    CMD_CTX_FULLSCREEN_TOGGLE = 4618,
    CMD_CTX_HIDE_FRAME        = 4619,
    CMD_CTX_PROPS_DLG         = 4620
};
#endif // M11_CMD_ENUM_DEFINED

struct RibbonToggleState {
    bool landscape = true;
    bool doc_locked = false;
    bool show_left_pane = true;
    bool show_right_pane = true;
    bool show_status_bar = true;
    bool show_dots = true;
    bool show_grid_lines = false;
    bool show_margins = true;
    bool fullscreen_frame = false;
    bool cursor_active = true;
    bool colorbar_hist = true;
    bool wireframe = false;
    bool tolerance_on = false;
    bool pal_invert = false;
    int palette_idx = 0;
    int layout_mode = 2; // 0:整个页面, 1:逐页, 2:连续显示
};

// toggle_id mapping:
//   0: none
//   1: 竖向 (!landscape)
//   2: 横向 (landscape)
//   3: 锁定文档 (doc_locked)
//   4: 页面浏览器 checkbox (show_left_pane)
//   5: 收藏夹 checkbox (show_right_pane)
//   6: 状态栏 checkbox (show_status_bar)
//   7: 显示点 toggle (show_dots)
//   8: 显示网格 toggle (show_grid_lines)
//   9: 位置边距 toggle (show_margins)
//  10: 显示仅屏幕显示的框架 toggle (show_right_pane)
//  11: 整个页面 toggle (layout_mode == 0)
//  12: 连续显示 toggle (layout_mode == 2)
//  13: 逐页 toggle (layout_mode == 1)
//  14: 公差限制 toggle (tolerance_on)
//  15: 光标 toggle (cursor_active)
//  16: 反转颜色/案例材料颜色 toggle (pal_invert)
//  17: 颜色标度/直方图 toggle (colorbar_hist)
//  18: 3D 网格/线框 toggle (wireframe)
//  19: 全屏模式 toggle (fullscreen_frame)
struct RibbonHotspot2D {
    int cmd_id = 0;
    const wchar_t* label = L"";
    const wchar_t* tooltip = L"";
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    bool has_dropdown = false;
    int toggle_id = 0;
    RECT rc_client{};
};

inline void build_tab_hotspots_2d(int tab_idx, std::vector<RibbonHotspot2D>& out) {
    out.clear();
    auto push = [&](int cmd, const wchar_t* lbl, const wchar_t* tip,
                    int x0, int y0, int x1, int y1,
                    bool drop = false, int tog = 0) {
        RibbonHotspot2D h;
        h.cmd_id = cmd;
        h.label = lbl;
        h.tooltip = tip;
        h.x0 = x0; h.y0 = y0; h.x1 = x1; h.y1 = y1;
        h.has_dropdown = drop;
        h.toggle_id = tog;
        h.rc_client = {0, 0, 0, 0};
        out.push_back(h);
    };

    switch (tab_idx) {
    case 0: // 文档 (seps: 146, 378, 682, 780, 992, 1186, 1448)
        push(CMD_UNDO_OP,           L"撤销",         L"撤销上一步算子操作 (Ctrl+Z)",      10,  7,  74, 113, true,  0);
        push(CMD_REDO_OP,           L"重复",         L"重做已撤销的操作 (Ctrl+Y)",        76,  7, 142, 113, true,  0);
        push(CMD_CLIP_PASTE,        L"粘贴",         L"从剪贴板粘贴视图或参数 (Ctrl+V)",  152, 7, 214, 113, true,  0);
        push(CMD_CLIP_CUT,          L"剪切",         L"剪切当前选中研究框架 (Ctrl+X)",    218, 7, 294,  41, false, 0);
        push(CMD_CLIP_COPY_IMG,     L"复制",         L"复制当前研究图像与数据 (Ctrl+C)",  218,41, 294,  75, false, 0);
        push(CMD_SELECT_ALL_FRAMES, L"全选",         L"选中当前页面全部研究框架 (Ctrl+A)",218,75, 294, 111, false, 0);
        push(CMD_DELETE_FRAME,      L"删除",         L"删除当前选中的研究框架 (Del)",     296,12, 372,  58, false, 0);
        push(CMD_DUPLICATE_FRAME,   L"复制(副本)",   L"克隆当前选中框架到页面",           296,58, 372, 108, false, 0);
        push(CMD_PAGE_SIZE_DLG,     L"页面大小",     L"配置 A4/A3/Letter 纸张尺寸与边距", 384, 7, 468, 113, false, 0);
        push(CMD_PAGE_PORTRAIT,     L"竖向",         L"切换 A4 纵向页面排版",             468, 7, 532, 113, false, 1);
        push(CMD_PAGE_LANDSCAPE,    L"横向",         L"切换 A4 横向宽幅排版",             532, 7, 594, 113, false, 2);
        push(CMD_PAGE_SAVE_SETUP,   L"保存设置",     L"保存或应用当前页面格式配置",       596, 7, 676, 113, true,  0);
        push(CMD_DOC_LOCK,          L"锁定文档",     L"锁定文档防止误修改形貌参数",       690, 7, 774, 113, false, 3);
        push(CMD_BG_MODE_MENU,      L"背景模式",     L"选择页面纸张/网格背景模式",        788, 7, 870, 113, true,  0);
        push(CMD_BG_MODE_MENU,      L"选择页面背景", L"浏览并设置文档页面背景样式",       872, 7, 986, 113, true,  0);
        push(CMD_PAGE_INSERT,       L"插入页面",     L"插入空白页或预设形貌报告页",       998, 7,1098, 113, true,  0);
        push(CMD_PAGE_DELETE,       L"删除页面",     L"删除当前活动报告页面",             1100,7,1180, 113, true,  0);
        push(CMD_EXPORT_PDF_PRINT,  L"PDF文档",      L"导出或打印当前报告为 PDF 文档",    1194,7,1360,  41, false, 0);
        push(CMD_EXPORT_RTF_TXT,    L"RTF文档",      L"导出计量分析报告为 RTF/TXT",       1194,41,1360, 75, false, 0);
        push(CMD_EXPORT_PNG_IMG,    L"每页面一个图像",L"将每个报告页面导出为高清 PNG",    1194,75,1360,111, false, 0);
        push(CMD_EXPORT_CSV_TABLE,  L"批量导出",     L"批量导出 36 项参数表与样本结果 CSV",1362,7,1442,113, false, 0);
        break;

    case 1: // 插图 (seps: 98, 244, 532, 850, 1156)
        push(CMD_BG_MODE_MENU,        L"背景模式",     L"设置插图页面背景模式",             8,  7,  92, 113, false, 0);
        push(CMD_ILLUST_TEXT,         L"超链接",       L"插入可点击跳转的文本/链接标注",    106,7, 174, 113, false, 0);
        push(CMD_ILLUST_CALLOUT,      L"按钮",         L"插入交互式控制按钮或标注",         176,7, 238, 113, false, 0);
        push(CMD_ILLUST_TEXTBOX,      L"文本框",       L"在页面或视图上添加文本框注释",     250,7, 318, 113, false, 0);
        push(CMD_ILLUST_TEXT,         L"文本",         L"添加无边框纯文本说明",             320,7, 380, 113, false, 0);
        push(CMD_ILLUST_NOTE,         L"屏幕说明",     L"添加黄色便签式屏幕说明",           382,7, 460, 113, false, 0);
        push(CMD_ILLUST_CALLOUT,      L"气泡",         L"添加指向特定特征的气泡标注",       462,7, 526, 113, false, 0);
        push(CMD_ILLUST_COLOR_BG,     L"彩色背景",     L"设置自定义彩色填充背景",           540,7, 622, 113, false, 0);
        push(CMD_ILLUST_IMG_FILE,     L"图像来自文件", L"从本地 PNG/BMP 插入外部图像",      624,7, 738, 113, true,  0);
        push(CMD_ILLUST_SHAPE_CIRCLE, L"椭圆标注",     L"绘制圆形/椭圆测量标注框",          742,7, 774,  41, false, 0);
        push(CMD_ILLUST_SHAPE_LINE,   L"斜线标注",     L"绘制斜向几何辅助线",               774,7, 808,  41, false, 0);
        push(CMD_ILLUST_SHAPE_ARROW,  L"箭头标注",     L"绘制单向特征指示箭头",             808,7, 842,  41, false, 0);
        push(CMD_ILLUST_SHAPE_CIRCLE, L"椭圆弧",       L"绘制高亮椭圆区域标记",             742,41,774,  75, false, 0);
        push(CMD_ILLUST_SHAPE_LINE,   L"水平线",       L"绘制水平参考标尺线",               774,41,808,  75, false, 0);
        push(CMD_ILLUST_SHAPE_ARROW,  L"曲线箭头",     L"绘制折线/曲线指向箭头",            808,41,842,  75, false, 0);
        push(CMD_ILLUST_SHAPE_RECT,   L"矩形标注",     L"绘制矩形选区方框",                 742,75,774, 111, false, 0);
        push(CMD_ILLUST_SHAPE_LINE,   L"垂直线",       L"绘制垂直参考标尺线",               774,75,808, 111, false, 0);
        push(CMD_ILLUST_CLEAR_ANNOTS, L"弧线/清除注释",L"清除或重置当前页面矢量注释",       808,75,842, 111, false, 0);
        push(CMD_ILLUST_DATE,         L"日期",         L"插入当前测量日期戳",               860,7, 924, 113, false, 0);
        push(CMD_ILLUST_PAGENUM,      L"页码",         L"插入报告页码编号",                 926,7, 984, 113, false, 0);
        push(CMD_ILLUST_USERINFO,     L"用户信息",     L"插入操作员与实验室溯源信息",       986,7,1066, 113, false, 0);
        push(CMD_ILLUST_LOGO,         L"公司标志",     L"插入 Digital Surf / 实验室徽标",   1068,7,1148,113, false, 0);
        break;

    case 2: // 案例材料 (seps: 330, 686, 1316, 1468)
        push(CMD_STUD_LOAD,          L"加载案例",         L"打开本地 .sur / .txt / .csv 表面数据", 10,  7, 102, 113, false, 0);
        push(CMD_STUD_MULTICHANNEL,  L"创建多通道立方体", L"组合高度与共定位多通道数据立方体",     104, 7, 242, 113, false, 0);
        push(CMD_STUD_SAVE,          L"保存表面",         L"保存当前处理后的表面为 .sur 文件",     244, 7, 324, 113, false, 0);
        push(CMD_STUD_DEVICE_INFO,   L"选择设备",         L"查看采集设备参数或合成标准样品",     338, 7, 422, 113, true,  0);
        push(CMD_STUD_SYNTH_STEP,    L"测量剖面",         L"生成 5µm 标准台阶校准测量表面",      424, 7, 498, 113, false, 0);
        push(CMD_STUD_SYNTH_WAVE,    L"校准轮廓仪",       L"生成多尺度波纹+NMP校准轮廓样本",       500, 7, 598, 113, false, 0);
        push(CMD_STUD_SYNTH_PILLARS, L"下载剖面",         L"生成周期性微柱阵列校准表面",           600, 7, 680, 113, false, 0);
        push(CMD_STUD_REPLACE,       L"替换",             L"替换当前研究流中的表面数据并重算",     694, 7, 760, 113, false, 0);
        push(CMD_STUD_MULTI_REPLACE, L"多次替换",         L"批量替换文档中多个案例的源数据",       762, 7, 846, 113, false, 0);
        push(CMD_STUD_MULTICHANNEL,  L"替换立方体",       L"替换多通道立方体数据源",               848, 7, 932, 113, false, 0);
        push(CMD_STUD_RENAME,        L"重新命名案例",     L"修改当前案例材料的显示名称",           934, 7,1080,  41, false, 0);
        push(CMD_STUD_RENAME,        L"重命名元素",       L"重命名选中研究节点标题",               934,41,1080,  75, false, 0);
        push(CMD_STUD_EDIT_PROPS,    L"编辑属性",         L"编辑空间步长 dx/dy、单位与采样属性",   934,75,1080, 111, false, 0);
        push(CMD_DELETE_FRAME,       L"删除",             L"删除当前选中的研究视图",               1082,7,1152, 113, false, 0);
        push(CMD_STUD_DELETE_UNUSED, L"删除未使用的案例", L"清理文档中未被引用的案例材料",         1156,7,1310, 113, false, 0);
        push(CMD_STUD_SAVE,          L"导出此案例材料",   L"将当前案例材料另存为模板表面文件",     1324,7,1462, 113, false, 0);
        break;

    case 3: // 运算符 (seps: 134, 286, 540, 874, 1078, 1130, 1246, 1298, 1350, 1402, 1454)
        // 调整位置
        push(CMD_OP_FLIP_X,           L"水平镜像",     L"沿 X 轴水平镜像翻转表面",                 4,  7,  50,  41, false, 0);
        push(CMD_OP_ROTATE_90,        L"旋转90°",      L"逆时针/顺时针旋转表面 90°",               4, 41,  56,  75, true,  0);
        push(CMD_OP_INVERT_Z,         L"Z轴反转",      L"反转 Z 轴高度正负方向 (Z -> -Z)",         4, 75,  50, 111, false, 0);
        push(CMD_OP_Z_OFFSET_DLG,     L"调整 Z 偏移",  L"设置 Z 轴比例因子、偏移量与零点基准",    60,  7, 128, 113, false, 0);
        // 拟合
        push(CMD_OP_LEVEL_DLG,        L"校平",         L"最小二乘平面/多项式校平对话框",          142, 7, 198, 113, true,  0);
        push(CMD_OP_LEVEL_PLANE_FAST, L"平面校平",     L"快速全区域最小二乘平面校平 (LS-Plane)",  202, 7, 242,  41, false, 0);
        push(CMD_OP_FORM_DLG,         L"去除形状",     L"去除二次/高次曲面/球面几何形状",         202,41, 242,  75, false, 0);
        push(CMD_OP_LEVEL_ROW,        L"逐行校平",     L"逐行扫描线基线对齐校平 (Line-by-Line)",  202,75, 242, 111, false, 0);
        push(CMD_OP_FORM_POLY2_FAST,  L"二次形状去除", L"快速去除二阶多项式曲面形状 (Poly2)",     244,10, 280,  58, false, 0);
        push(CMD_OP_FORM_POLY2_FAST,  L"拟合曲面",     L"多项式曲面拟合并扣除宏观曲率",           244,58, 280, 108, false, 0);
        // 纠正
        push(CMD_OP_RESAMPLE,         L"重采样",       L"双线性重采样调整表面网格分辨率",         294, 7, 346,  41, true,  0);
        push(CMD_OP_FILL_NMP,         L"填充 NMP",     L"插值修复表面未测点 (Non-Measured)",      294,41, 346,  75, false, 0);
        push(CMD_OP_THRESH_DLG,       L"阈值裁剪",     L"按百分位/高度范围裁剪异常极值",          294,75, 346, 111, true,  0);
        push(CMD_OP_OUTLIERS_REMOVE,  L"剔除异常点",   L"自动检测并剔除孤立尖峰异常点",           348, 7, 398,  41, false, 0);
        push(CMD_OP_FILL_NMP,         L"修补瑕疵",     L"局部区域插值修补无效数据",               348,41, 398,  75, false, 0);
        push(CMD_OP_SMOOTH_MEDIAN,    L"中值去噪",     L"3×3 中值滤波消除脉冲毛刺",               348,75, 398, 111, true,  0);
        push(CMD_OP_SMOOTH_GAUSS,     L"高斯平滑",     L"3×3 空间高斯低通平滑滤波",               400,10, 436,  58, false, 0);
        push(CMD_OP_FLIP_Y,           L"垂直翻转",     L"沿 Y 轴垂直镜像翻转表面",                400,58, 436, 108, false, 0);
        push(CMD_OP_TIP_DECONV,       L"尖端反褶积",   L"探针针尖形貌反褶积修正",                 438, 7, 534, 113, false, 0);
        // 滤波
        push(CMD_OP_FILTER_DLG,       L"ISO 滤波",     L"配置 ISO 16610-61 高斯滤波器截止波长",   544, 7, 598,  41, false, 0);
        push(CMD_OP_ISO_ROUGH_FAST,   L"ISO 粗糙度",   L"提取高通粗糙度 S-L 表面 (λc)",           544,41, 598,  75, true,  0);
        push(CMD_OP_FFT_FILTER,       L"FFT 滤波",     L"2D 快速傅里叶频域滤波",                  544,75, 598, 111, false, 0);
        push(CMD_OP_ISO_WAVE_FAST,    L"ISO 波纹度",   L"提取低通波纹度 L-F 表面 (λc)",           600, 7, 634,  41, false, 0);
        push(CMD_OP_FFT_FILTER,       L"2D 频谱滤波",  L"二维功率谱带阻/定向纹理过滤",            600,41, 634,  75, false, 0);
        push(CMD_OP_MEXICAN_7,        L"墨西哥帽滤波", L"7×7 墨西哥帽连续小波微结构增强",         600,75, 634, 111, false, 0);
        push(CMD_OP_SMOOTH_GAUSS,     L"高斯卷积",     L"空间域高斯卷积滤波",                     636,10, 678,  58, false, 0);
        push(CMD_OP_SMOOTH_MEDIAN,    L"中值去斑",     L"空间域非线性中值滤波",                   636,58, 678, 108, false, 0);
        push(CMD_OP_MORPH_FILTER,     L"形态滤波",     L"开闭运算与球形结构元形态学滤波",         680, 7, 752, 113, false, 0);
        push(CMD_OP_BANDPASS,         L"带通滤波器组", L"多频带通分离微观结构尺度",               754, 7, 868, 113, false, 0);
        // 提取
        push(CMD_OP_EXTRACT_PROF_H,   L"提取水平剖面", L"沿水平参考线提取 2D 轮廓剖面",           878, 7, 914,  41, false, 0);
        push(CMD_OP_EXTRACT_PROF_DIAG,L"提取自由剖面", L"沿对角或斜线提取 2D 轮廓剖面",           878,41, 914,  75, false, 0);
        push(CMD_OP_EXTRACT_PROF_DIAG,L"提取多剖面",   L"提取水平与对角多重剖面序列",             878,75, 914, 111, false, 0);
        push(CMD_OP_EXTRACT_AREA,     L"提取子区域",   L"裁剪提取中心 ROI 局部矩形表面",          915,10, 949,  56, false, 0);
        push(CMD_OP_ROTATE_90,        L"提取旋转区域", L"旋转并提取指定方向表面区域",             915,56, 949, 108, false, 0);
        push(CMD_OP_EXTRACT_PROF_H,   L"提取局部轮廓", L"一键提取局部轮廓剖面并更新研究视图",     950, 7,1072, 113, false, 0);
        // 转换 / 汇集 / 创建 / 轴 / 比较 / 转换
        push(CMD_OP_RESAMPLE,         L"网格重采样",   L"缩放/重采样表面像素网格",                1082,10,1126, 58, false, 0);
        push(CMD_OP_EXTRACT_AREA,     L"区域裁剪",     L"裁剪感兴趣分析区域",                     1082,58,1126,108, false, 0);
        push(CMD_OP_STITCH_INFO,      L"拼接",         L"多视场形貌拼接与融合说明",               1136, 7,1206,113, false, 0);
        push(CMD_OP_STITCH_INFO,      L"拼接序列",     L"查看当前形貌拼接参数",                   1208, 7,1242, 41, false, 0);
        push(CMD_OP_STITCH_INFO,      L"序列对齐",     L"多帧轮廓自动配准拼接",                   1208,41,1242, 75, false, 0);
        push(CMD_OP_CLEAR_ALL,        L"重置队列",     L"清除算子队列还原原始表面",               1208,75,1242,111, false, 0);
        push(CMD_OP_MATH_DIFF,        L"双层差值",     L"计算两层表面高度差 (A - B)",             1250, 7,1294, 41, false, 0);
        push(CMD_OP_MATH_DIFF,        L"图层运算",     L"叠加表面算术差分运算",                   1250,41,1294, 75, false, 0);
        push(CMD_OP_MATH_SQ,          L"图层增强",     L"非线性高度平方变换",                     1250,75,1294,111, false, 0);
        push(CMD_CTX_AXIS_DLG,        L"调整轴",       L"设置 X/Y/Z 坐标轴比例与刻度",            1302,10,1346, 58, false, 0);
        push(CMD_OP_Z_OFFSET_DLG,     L"Z轴调零",      L"将最低谷或基准面归零",                   1302,58,1346,108, false, 0);
        push(CMD_OP_MATH_DIFF,        L"A - B 差值",   L"计算当前表面与原始表面的残差 A-B",       1354, 7,1398, 41, false, 0);
        push(CMD_OP_MATH_DIFF,        L"A / B 比值",   L"计算表面高度对比度比值",                 1354,41,1398, 75, false, 0);
        push(CMD_OP_MATH_SQ,          L"A * B 互相关", L"计算表面互相关能量分布",                 1354,75,1398,111, false, 0);
        push(CMD_OP_MATH_SQ,          L"f(x,y) 公式",  L"应用高度自定义数学公式变换",             1406, 7,1450, 41, false, 0);
        push(CMD_OP_MATH_SQ,          L"A * A 平方",   L"计算高度场平方能量图",                   1406,41,1450, 75, false, 0);
        push(CMD_OP_CLEAR_ALL,        L"清除全部算子", L"清空全部处理算子并恢复原始数据",         1406,75,1450,111, false, 0);
        break;

    case 4: // 案例 (seps: 238, 320, 486, 994, 1080, 1264, 1514)
        push(CMD_STUDY_PSEUDO,        L"伪色视图",       L"切换到二维伪彩色高度等高视图",         8,  7,  94, 113, false, 0);
        push(CMD_STUDY_3D,            L"3D 视图",        L"切换并聚焦 OpenGL 3D 交互渲染视图",    96, 10, 232,  56, false, 0);
        push(CMD_STUDY_COLOC,         L"共定位",         L"显示高度与反射率/通道共定位分析",      96, 58, 232, 108, false, 0);
        push(CMD_STUDY_PARAM_TABLE,   L"参数表",         L"生成/切换 ISO 25178 & 4287 参数表",   244,  7, 314, 113, true,  0);
        push(CMD_STUDY_DIST_MEAS,     L"手动测量",       L"在 2D 表面上进行距离与高差测量",      326,  7, 408, 113, false, 0);
        push(CMD_STUDY_STEP_HEIGHT,   L"台阶高度",       L"计算并展示标准 ISO 5436-1 台阶高度",  410,  7, 444,  41, false, 0);
        push(CMD_STUDY_STEP_TIGHT,    L"紧致台阶",       L"按窄窗口(紧致基准)评估台阶高度",      410, 41, 444,  75, false, 0);
        push(CMD_STUDY_STEP_WIDE,     L"沟槽深度",       L"测量凹槽/深谷底部高度差",             410, 75, 444, 111, false, 0);
        push(CMD_STUDY_STEP_WIDE,     L"宽窗口台阶",     L"按宽窗口(全平台基准)评估台阶高度",    446, 10, 482,  58, false, 0);
        push(CMD_STUDY_DIST_MEAS,     L"区域几何",       L"测量表面局部几何轮廓面积与角度",      446, 58, 482, 108, false, 0);
        push(CMD_STUDY_PARTICLES_DLG, L"粒子分析",       L"阈值分割凸起微粒并统计面积/高度",     490,  7, 604,  41, false, 0);
        push(CMD_STUDY_PORES_DLG,     L"纤维分析",       L"微结构网络与纤维纹理拓扑统计",        490, 41, 604,  75, false, 0);
        push(CMD_STUDY_PORES_DLG,     L"孔隙网络",       L"检测低谷孔洞分布与连通面积",          490, 75, 604, 111, false, 0);
        push(CMD_RES_HISTOGRAM,       L"特征直方图",     L"绘制颗粒/孔隙等效直径分布直方图",     606, 10, 642,  58, false, 0);
        push(CMD_STUDY_SCALE_SENS,    L"三角网分形",     L"计算表面相对面积与分形维数",          644, 10, 756,  58, false, 0);
        push(CMD_STUDY_SCALE_SENS,    L"标度敏感分析",   L"执行 ASME B46.1 多尺度面积-尺度分析", 606, 58, 756, 108, false, 0);
        push(CMD_STUDY_SLOPE_DIST,    L"轮廓微波形",     L"分析局部微结构斜率波动",              758, 10, 792,  58, false, 0);
        push(CMD_STUDY_PORES_DLG,     L"微结构分割",     L"自动分割表面凸峰与凹谷晶粒",          758, 58, 792, 108, false, 0);
        push(CMD_STUDY_PORES_DLG,     L"晶格",           L"周期性晶格/网格孔洞结构分析",         794,  7, 856, 113, false, 0);
        push(CMD_STUDY_SLOPE_DIST,    L"坡度分布",       L"统计表面局部倾角与坡度极坐标分布",    858, 10, 986,  58, false, 0);
        push(CMD_STUDY_SLOPE_DIST,    L"线边缘粗度",     L"评估光刻/台阶边缘 LER/LWR 粗糙度",    858, 58, 986, 108, false, 0);
        push(CMD_STUDY_ISOTROPY,      L"方向各向同性",   L"计算纹理主方向 Std 与各向同性 Str",   998,  7,1036,  41, false, 0);
        push(CMD_STUDY_PSD_VIEW,      L"2D 功率谱",      L"展示二维 FFT 功率谱密度热图",         998, 41,1036,  75, false, 0);
        push(CMD_STUDY_PSD_VIEW,      L"径向频谱",       L"绘制表面波长空间频率谱",              998, 75,1036, 111, false, 0);
        push(CMD_STUDY_PSD_VIEW,      L"PSD 频谱",       L"切换研究面板至功率谱密度 (PSD) 分析", 1038,10,1074,  58, false, 0);
        push(CMD_STUDY_ISOTROPY,      L"纹理玫瑰图",     L"显示表面方向性玫瑰分布图",            1038,58,1074, 108, false, 0);
        push(CMD_STUDY_ABBOTT_VIEW,   L"Abbott 曲线",    L"切换至 Abbott-Firestone 承载率曲线",  1084, 7,1142,  41, false, 0);
        push(CMD_RES_HISTOGRAM,       L"高度直方图",     L"显示高度分布直方图与正态拟合",        1084,41,1142,  75, false, 0);
        push(CMD_STUDY_ABBOTT_VIEW,   L"功能曲线菜单",   L"选择 Abbott 曲线或体积功能参数视图",  1084,75,1142, 111, true,  0);
        push(CMD_STUDY_VOLUME_PARAMS, L"体积参数",       L"计算 Vmp / Vmc / Vvc / Vvv 功能体积", 1144, 7,1218, 113, false, 0);
        push(CMD_STUDY_VOLUME_PARAMS, L"条纹纹理",       L"分析表面功能区沟壑储油能力",          1220,10,1258,  58, false, 0);
        push(CMD_STUDY_VOLUME_PARAMS, L"凸峰体积",       L"计算材料峰顶磨损体积 Vmp",            1220,58,1258, 108, false, 0);
        push(CMD_STUDY_ID_CARD,       L"身份证",         L"显示样品全面计量身份证与标准对标",    1268, 7,1340, 113, false, 0);
        push(CMD_STUDY_ID_CARD,       L"样品属性卡",     L"查看扫描尺寸/采样率/仪器元数据",      1342, 7,1382,  41, false, 0);
        push(CMD_STUDY_ID_CARD,       L"色标档案",       L"查看样本极值与量化标尺",              1342,41,1382,  75, false, 0);
        push(CMD_STUDY_OP_SUMMARY,    L"算子流程节点",   L"查看当前处理链节点顺序",              1342,75,1382, 111, false, 0);
        push(CMD_STUDY_OP_SUMMARY,    L"当前运算符摘要", L"展示当前表面应用的全部算子历史摘要",  1384, 7,1508, 113, false, 0);
        break;

    case 5: // 结果 (seps: 98, 214, 310, 664, 976, 1224)
        push(CMD_RES_ADD_VAR,          L"添加变量",           L"将 ISO 参数注册为自定义报告变量",   8,  7,  92, 113, false, 0);
        push(CMD_RES_CALC_DLG,         L"结果计算器",         L"对多个 ISO 计量参数进行公式计算", 104,  7, 208, 113, false, 0);
        push(CMD_RES_ADD_VAR,          L"添加别名",           L"为计量参数设置工程别名",          220,  7, 304, 113, false, 0);
        push(CMD_RES_STATS_SUMMARY,    L"统计摘要",           L"汇总 36 项参数均值/极值/标准差",  318,  7, 400, 113, false, 0);
        push(CMD_RES_STATS_SUMMARY,    L"控制图",             L"绘制工艺参数 SPC 统计控制图",     402,  7, 464, 113, false, 0);
        push(CMD_RES_HISTOGRAM,        L"分布图",             L"查看表面高度与特征概率分布图",    466,  7, 528, 113, false, 0);
        push(CMD_RES_HISTOGRAM,        L"柱形图",             L"绘制高度区间直方柱形图",          530,  7, 592, 113, false, 0);
        push(CMD_RES_STATS_SUMMARY,    L"箱型图",             L"查看参数四分位箱型图统计",        594,  7, 658, 113, false, 0);
        push(CMD_RES_TOLERANCE_DLG,    L"'公差限制'管理器",   L"设置参数上下公差限 (Pass/Fail)",  672,  7, 818, 113, false, 0);
        push(CMD_RES_TOLERANCE_TOGGLE, L"公差限制",           L"开启/关闭参数表公差合格红绿灯提示",824,  7, 904, 113, false, 14);
        push(CMD_RES_FILTER_ALL,       L"结果表",             L"过滤参数表 (全部/ISO25178/4287)", 906,  7, 972, 113, true,  0);
        push(CMD_RES_EXPORT_TXT,       L"导出结果",           L"导出全部计算结果为 TXT 计量报告", 984,  7,1066, 113, false, 0);
        push(CMD_RES_EXPORT_CSV,       L"选择要导出的结果",   L"导出选定参数表为 CSV 电子表格",   1068, 7,1218, 113, false, 0);
        break;

    case 6: // 自动化 (seps: 162, 576, 740, 874, 1302, 1430)
        push(CMD_STUD_REPLACE,              L"替换",             L"在自动化流程中替换当前样品",       10,  7,  78, 113, false, 0);
        push(CMD_STUD_MULTI_REPLACE,        L"多次替换",         L"批量代入多组测试样本执行重算",     80,  7, 156, 113, false, 0);
        push(CMD_AUTO_SF_BASIC,             L"保存文档...",      L"运行/保存基础纹理分析 SmartFlow", 170,  7, 264, 113, false, 0);
        push(CMD_AUTO_SF_ROUGHNESS,         L"保存选择...",      L"运行/保存 ISO 粗糙度分离流程",    266,  7, 356, 113, false, 0);
        push(CMD_AUTO_SF_PROFILE,           L"SmartFlow 管理器", L"运行/管理剖面台阶自动化分析流",   358,  7, 454, 113, false, 0);
        push(CMD_AUTO_SMARTFLOW_MENU,       L"应用 SmartFlow",   L"选择并一键执行预设 SmartFlow 宏", 456,  7, 570, 113, true,  0);
        push(CMD_AUTO_SF_REPAIR,            L"替换文档",         L"执行 NMP 修复与中值去噪流程",     584,  7, 734,  41, false, 0);
        push(CMD_AUTO_APPLY_TEMPLATE_QUAD,  L"应用模板",         L"应用 4 视图标准形貌分析模板",     584, 41, 734,  75, false, 0);
        push(CMD_DOC_LOCK,                  L"锁定整个程序",     L"锁定当前工作区防止更改流程",       584, 75, 734, 111, false, 3);
        push(CMD_AUTO_APPLY_TEMPLATE_SINGLE,L"新建统计文档",     L"创建单视图汇总统计分析文档",       748,  7, 868, 113, false, 0);
        push(CMD_AUTO_SF_MEXICAN,           L"框架设置",         L"运行微结构小波流程并同步框架",     878, 10,1012,  58, false, 0);
        push(CMD_AUTO_OP_SETTINGS,          L"运算符设置",       L"配置高斯滤波 λc 与默认算子参数",  878, 58,1012, 108, false, 0);
        push(CMD_AUTO_APPLY_TEMPLATE_QUAD,  L"\"案例\"功能区",   L"套用标准案例多视图分析模板",       1018, 7,1134, 113, false, 0);
        push(CMD_AUTO_OP_SETTINGS,          L"\"运算符\"功能区", L"调整自动化默认算子链参数",       1136,10,1294,  58, false, 0);
        push(CMD_AUTO_SMARTFLOW_MENU,       L"\"自动化\"功能区", L"打开 SmartFlow 自动化流程菜单",  1136,58,1294, 108, false, 0);
        push(CMD_HELP_REF_GUIDE,            L"参考指南",         L"打开自动化宏与 ISO 标准参考指南",1310,10,1424,  58, false, 0);
        push(CMD_HELP_EXAMPLES_MENU,        L"集成",             L"选择内置演示样本与集成对标包",   1310,58,1424, 108, true,  0);
        break;

    case 7: // 视图 (seps: 148, 340, 768, 1226)
        push(CMD_VIEW_PAGE_PANEL,  L"页面浏览器",         L"显示/隐藏左侧页面缩略图导航面板",    8,  7, 142,  41, false, 4);
        push(CMD_VIEW_FAV_PANEL,   L"收藏夹",             L"显示/隐藏右侧收藏夹与参数分析面板",  8, 41, 142,  75, false, 5);
        push(CMD_VIEW_STATUSBAR,   L"状态栏",             L"显示/隐藏底部坐标与引擎状态栏",      8, 75, 142, 111, false, 6);
        push(CMD_VIEW_SNAP_GRID,   L"磁栅",               L"开启/配置视图对齐磁栅吸附模式",    154,  7, 214, 113, true,  0);
        push(CMD_VIEW_SHOW_DOTS,   L"显示点",             L"显示/隐藏 A4 纸张对齐点阵",        218, 17, 310,  55, false, 7);
        push(CMD_VIEW_SHOW_LINES,  L"显示网格",           L"显示/隐藏 A4 纸张辅助网格线",      218, 59, 336,  97, false, 8);
        push(CMD_VIEW_MARGINS,     L"位置边距",           L"显示/调整 A4 纸张安全页边距线",    348,  7, 430, 113, true,  9);
        push(CMD_VIEW_NONPRINT,    L"显示非打印区域",     L"高亮显示页面非打印裁剪边界",      432,  7, 568, 113, false, 0);
        push(CMD_VIEW_RIGHT_PANEL, L"显示仅屏幕显示的框架",L"显示/隐藏右侧工作流与参数面板",   570,  7, 764, 113, false, 10);
        push(CMD_VIEW_ZOOM_DLG,    L"缩放",               L"自定义文档画布与 3D 视图缩放比例", 776,  7, 842, 113, false, 0);
        push(CMD_VIEW_ZOOM_100,    L"100%",               L"恢复 100% 原始比例显示",           844,  7, 904, 113, false, 0);
        push(CMD_VIEW_ZOOM_FIT,    L"整个页面",           L"缩放到整页适应视口大小",          906,  7, 986, 113, false, 11);
        push(CMD_VIEW_ZOOM_WIDTH,  L"页面宽度",           L"按页面宽度适应窗口显示",          988,  7,1072, 113, false, 0);
        push(CMD_VIEW_ZOOM_IN,     L"连续显示",           L"四视图连续同屏排版模式",         1074,  7,1158, 113, false, 12);
        push(CMD_VIEW_ZOOM_OUT,    L"逐页",               L"单视图逐页聚焦放大显示模式",     1160,  7,1222, 113, false, 13);
        break;

    case 8: // 帮助 (seps: 514, 834, 1076, 1172, 1338)
        push(CMD_HELP_HOME_WELCOME,   L"主页",                   L"打开 MountainsLab® 欢迎主页",         10,  7,  76, 113, false, 0);
        push(CMD_HELP_5WORDS,         L"要知道的5个字",          L"快速了解核心 5 个计量概念",           78,  7, 198, 113, false, 0);
        push(CMD_HELP_TUTORIAL,       L"视频教程",               L"查看表面形貌处理工作流教程",         200,  7, 290, 113, false, 0);
        push(CMD_HELP_TUTORIAL,       L"教程",                   L"选择分步交互式功能教程",             292,  7, 342, 113, true,  0);
        push(CMD_HELP_EXAMPLES_MENU,  L"分析示例",               L"加载内置 ISO 标准计量演示样本",      344,  7, 426, 113, true,  0);
        push(CMD_HELP_REF_GUIDE,      L"参考指南",               L"查阅 ISO 25178 / 4287 参数公式指南", 428,  7, 508, 113, false, 0);
        push(CMD_HELP_DIAG_SUPPORT,   L"支持中心",               L"运行 C++ 引擎状态与 19 样本诊断",    522,  7, 602, 113, false, 0);
        push(CMD_HELP_DIAG_SUPPORT,   L"诊断文件",               L"生成并查看自检诊断日志报告",         604,  7, 682, 113, true,  0);
        push(CMD_HELP_DIAG_SUPPORT,   L"支持包",                 L"汇总运行环境与 DLL 加载状态",        684,  7, 750, 113, false, 0);
        push(CMD_VIEW_THEME_TOGGLE,   L"设置向导",               L"切换深色蓝海 / 浅色办公外观主题",    752,  7, 828, 113, false, 0);
        push(CMD_HELP_ABOUT,          L"检查更新",               L"查看当前引擎版本与构建信息",         842,  7, 924, 113, false, 0);
        push(CMD_HELP_LICENSE,        L"许可证",                 L"查看 MountainsLab® 11.1 授权信息",   926,  7, 988, 113, false, 0);
        push(CMD_HELP_ABOUT,          L"更多信息",               L"查看软件版本与核心算法库信息",       990,  7,1070, 113, false, 0);
        push(CMD_HELP_SELECT_PRODUCT, L"选择产品",               L"切换 MountainsLab® Premium 配置模块",1084, 7,1166, 113, false, 0);
        push(CMD_HELP_ABOUT,          L"MountainsLab® Premium",  L"关于 MountainsLab® Premium 11.1",   1180,  7,1332, 113, false, 0);
        break;

    case 9: // 伪色视图 (seps: 196, 406, 488, 734, 906, 1040, 1154, 1344, 1456, 1508)
        push(CMD_CTX_QUICK_PREPROC,     L"快速预处理",   L"一键校平/去噪或选择预处理算子",      10,  7, 110, 113, true,  0);
        push(CMD_CTX_QUICK_EXTRACT,     L"快速提取",     L"快速提取水平/对角剖面或局部区域",   112,  7, 192, 113, true,  0);
        push(CMD_CTX_FRAME_BORDER,      L"框架轮廓",     L"切换研究框架边框样式",              202,  7, 330,  41, true,  0);
        push(CMD_CTX_FRAME_FILL,        L"框架填充",     L"设置研究框架背景填充色",            202, 41, 330,  75, true,  0);
        push(CMD_CTX_FRAME_FILL,        L"图像填充",     L"设置伪彩画布填充拉伸方式",          202, 75, 330, 111, true,  0);
        push(CMD_CTX_FRAME_TITLE,       L"标题",         L"自定义当前研究视图标题栏文字",      334,  7, 402, 113, true,  0);
        push(CMD_CTX_CURSOR_TOGGLE,     L"光标",         L"显示/隐藏 2D 交互式剖面切线光标",   412,  7, 482, 113, true,  15);
        push(CMD_CTX_PAL_INVERT,        L"案例材料颜色", L"反转伪彩色标方向或选择单色",        496,  7, 658,  41, true,  16);
        push(CMD_CTX_PALETTE_MENU,      L"案例的调色板", L"选择 Rainbow/Viridis/Copper/Gray",  496, 41, 658,  75, true,  0);
        push(CMD_CTX_COLORBAR_HIST,     L"颜色标度",     L"显示/隐藏色标旁的高度直方图分布",   496, 75, 658, 111, true,  17);
        push(CMD_CTX_ENHANCE_Z_UP,      L"增强",         L"增大或减弱 Z 轴立体感夸大倍率",     660,  7, 728, 113, true,  0);
        push(CMD_CTX_AXIS_DLG,          L"轴设置",       L"配置 X/Y/Z 坐标轴比例与显示",       742,  7, 804, 113, false, 0);
        push(CMD_CTX_AXIS_DLG,          L"轴",           L"坐标轴与刻度选项菜单",              806,  7, 900,  41, true,  0);
        push(CMD_CTX_WIREFRAME,         L"网格",         L"开关 3D 表面线框/网格线叠加",       806, 41, 900,  75, true,  18);
        push(CMD_CTX_COLORBAR_HIST,     L"标度",         L"切换色标刻度与微米标尺显示",        806, 75, 900, 111, true,  0);
        push(CMD_VIEW_ZOOM_FIT,         L"自动调整内容", L"自动缩放伪彩图适配当前框架大小",    914,  7,1034, 113, false, 0);
        push(CMD_CTX_EXPORT_FRAME_PNG,  L"导出为图像",   L"将当前 2D 伪彩/3D 视图导出为 PNG", 1048,  7,1148, 113, true,  0);
        push(CMD_CTX_FULLSCREEN_TOGGLE, L"全屏模式",     L"切换当前研究视图最大化全屏预览",   1162,  7,1244, 113, false, 19);
        push(CMD_CTX_PROPS_DLG,         L"组织",         L"调整研究框架叠放层级与对齐",       1246,  7,1336,  41, true,  0);
        push(CMD_CTX_HIDE_FRAME,        L"隐藏",         L"隐藏或还原当前选中的视图框架",     1246, 41,1336,  75, false, 0);
        push(CMD_CTX_PROPS_DLG,         L"属性",         L"打开当前视图属性设置对话框",       1246, 75,1336, 111, false, 0);
        push(CMD_PAGE_SAVE_SETUP,       L"保存/应用设置",L"保存或复用当前伪色视图显示方案",   1352,  7,1450, 113, true,  0);
        push(CMD_CTX_ENHANCE_Z_DOWN,    L"同步缩放",     L"减弱 Z 夸大并同步视图比例",        1462, 10,1504,  58, false, 0);
        push(CMD_CTX_PALETTE_MENU,      L"同步色标",     L"循环/同步伪彩调色板方案",          1462, 58,1504, 108, false, 0);
        break;
    }
}

inline void build_qat_hotspots_2d(int qat_draw_w, RECT out_rcs[9], int out_cmds[9], const wchar_t* out_tips[9]) {
    // qat_strip.png is 430x45, drawn into Rect(2, 0, qat_draw_w, 28)
    // Icons in source strip:
    //   [44..77]   Home / Backstage Welcome
    //   [80..112]  New Blank Document
    //   [113..150] Open File / Sample
    //   [151..183] Save Document (.sur)
    //   [184..236] Undo (+ dropdown arrow)
    //   [237..288] Redo (+ dropdown arrow)
    //   [289..322] Print / Export PDF
    //   [323..358] Load Study Material
    //   [359..392] Save Study Surface
    static const int src_xs[9][2] = {
        { 44,  77},
        { 80, 112},
        {113, 150},
        {151, 183},
        {184, 236},
        {237, 288},
        {289, 322},
        {323, 358},
        {359, 392}
    };
    static const int cmds[9] = {
        CMD_BACKSTAGE_OPEN,
        CMD_NEW_DOC_BLANK,
        CMD_OPEN_SAMPLE_FILE,
        CMD_SAVE_SUR_FILE,
        CMD_UNDO_OP,
        CMD_REDO_OP,
        CMD_EXPORT_PDF_PRINT,
        CMD_STUD_LOAD,
        CMD_STUD_SAVE
    };
    static const wchar_t* tips[9] = {
        L"主页 / Backstage",
        L"新建空白文档",
        L"打开文件 / 样本",
        L"保存文档 (.sur)",
        L"撤销上一步算子",
        L"重做算子",
        L"打印 / 导出 PDF",
        L"加载案例材料",
        L"保存表面数据"
    };

    const double sx = static_cast<double>(std::max(1, qat_draw_w)) / 430.0;
    for (int i = 0; i < 9; ++i) {
        int rx0 = 2 + static_cast<int>(std::llround(src_xs[i][0] * sx));
        int rx1 = 2 + static_cast<int>(std::llround(src_xs[i][1] * sx));
        out_rcs[i] = {rx0, 1, std::max(rx0 + 4, rx1), 27};
        out_cmds[i] = cmds[i];
        out_tips[i] = tips[i];
    }
}

inline void update_hotspot_client_rects(std::vector<RibbonHotspot2D>& btns, int drawW, int bodyTop, int bodyH) {
    const double sx = static_cast<double>(std::max(1, drawW)) / 1534.0;
    const double sy = static_cast<double>(std::max(1, bodyH)) / 145.0;
    for (auto& b : btns) {
        int cx0 = static_cast<int>(std::llround(b.x0 * sx));
        int cy0 = bodyTop + static_cast<int>(std::llround(b.y0 * sy));
        int cx1 = static_cast<int>(std::llround(b.x1 * sx));
        int cy1 = bodyTop + static_cast<int>(std::llround(b.y1 * sy));
        if (cx1 <= cx0) cx1 = cx0 + 1;
        if (cy1 <= cy0) cy1 = cy0 + 1;
        b.rc_client = {cx0, cy0, cx1, cy1};
    }
}

namespace detail {

inline bool is_toggle_active(int toggle_id, const RibbonToggleState& st) {
    switch (toggle_id) {
    case 1:  return !st.landscape;
    case 2:  return st.landscape;
    case 3:  return st.doc_locked;
    case 4:  return st.show_left_pane;
    case 5:  return st.show_right_pane;
    case 6:  return st.show_status_bar;
    case 7:  return st.show_dots;
    case 8:  return st.show_grid_lines;
    case 9:  return st.show_margins;
    case 10: return st.show_right_pane;
    case 11: return st.layout_mode == 0;
    case 12: return st.layout_mode == 2;
    case 13: return st.layout_mode == 1;
    case 14: return st.tolerance_on;
    case 15: return st.cursor_active;
    case 16: return st.pal_invert;
    case 17: return st.colorbar_hist;
    case 18: return st.wireframe;
    case 19: return st.fullscreen_frame;
    default: return false;
    }
}

inline void draw_rounded_rect(Gdiplus::Graphics& g, Gdiplus::REAL x, Gdiplus::REAL y,
                              Gdiplus::REAL w, Gdiplus::REAL h, Gdiplus::REAL r,
                              const Gdiplus::Brush* fill, const Gdiplus::Pen* stroke) {
    Gdiplus::GraphicsPath path;
    Gdiplus::REAL d = std::min({r * 2.0f, w, h});
    if (d < 1.0f) d = 1.0f;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
    if (fill) g.FillPath(fill, &path);
    if (stroke) g.DrawPath(stroke, &path);
}

} // namespace detail

inline void paint_ribbon_2d_overlays(Gdiplus::Graphics& g,
                                     const std::vector<RibbonHotspot2D>& btns,
                                     int hover_idx,
                                     int pressed_idx,
                                     const RibbonToggleState& st) {
    Gdiplus::SmoothingMode prev_sm = g.GetSmoothingMode();
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    const int n = static_cast<int>(btns.size());
    for (int i = 0; i < n; ++i) {
        const auto& b = btns[i];
        const Gdiplus::REAL x = static_cast<Gdiplus::REAL>(b.rc_client.left);
        const Gdiplus::REAL y = static_cast<Gdiplus::REAL>(b.rc_client.top);
        const Gdiplus::REAL w = static_cast<Gdiplus::REAL>(std::max(1L, b.rc_client.right - b.rc_client.left));
        const Gdiplus::REAL h = static_cast<Gdiplus::REAL>(std::max(1L, b.rc_client.bottom - b.rc_client.top));

        // 1. Live toggle / checkbox state overlays
        if (b.toggle_id >= 4 && b.toggle_id <= 6) {
            // Tab 7 checkboxes: 页面浏览器 / 收藏夹 / 状态栏 (box at left ~16..37 in 134w)
            const bool checked = detail::is_toggle_active(b.toggle_id, st);
            const Gdiplus::REAL box_sz = std::clamp(h * 0.62f, 11.0f, 18.0f);
            const Gdiplus::REAL bx = x + std::max(3.0f, w * 0.055f);
            const Gdiplus::REAL by = y + (h - box_sz) * 0.5f;
            Gdiplus::SolidBrush box_bg(checked ? Gdiplus::Color(245, 58, 92, 118) : Gdiplus::Color(245, 36, 56, 72));
            Gdiplus::Pen box_bd(checked ? Gdiplus::Color(255, 130, 195, 235) : Gdiplus::Color(220, 110, 132, 148), 1.1f);
            detail::draw_rounded_rect(g, bx, by, box_sz, box_sz, 2.0f, &box_bg, &box_bd);
            if (checked) {
                Gdiplus::Pen chk_pen(Gdiplus::Color(255, 255, 255, 255), 1.8f);
                chk_pen.SetStartCap(Gdiplus::LineCapRound);
                chk_pen.SetEndCap(Gdiplus::LineCapRound);
                chk_pen.SetLineJoin(Gdiplus::LineJoinRound);
                Gdiplus::PointF pts[3] = {
                    {bx + box_sz * 0.22f, by + box_sz * 0.54f},
                    {bx + box_sz * 0.44f, by + box_sz * 0.76f},
                    {bx + box_sz * 0.80f, by + box_sz * 0.26f}
                };
                g.DrawLines(&chk_pen, pts, 3);
            }
        } else if (b.toggle_id > 0) {
            const bool active = detail::is_toggle_active(b.toggle_id, st);
            if (active) {
                Gdiplus::SolidBrush act_fill(Gdiplus::Color(48, 72, 182, 236));
                Gdiplus::Pen act_pen(Gdiplus::Color(195, 108, 212, 252), 1.1f);
                detail::draw_rounded_rect(g, x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, 3.0f, &act_fill, &act_pen);

                // Small active status indicator pip at top-right
                const Gdiplus::REAL pip = std::clamp(std::min(w, h) * 0.16f, 5.0f, 7.0f);
                Gdiplus::SolidBrush pip_br(Gdiplus::Color(240, 80, 232, 175));
                Gdiplus::Pen pip_bd(Gdiplus::Color(240, 10, 44, 66), 1.0f);
                g.FillEllipse(&pip_br, x + w - pip - 3.5f, y + 3.0f, pip, pip);
                g.DrawEllipse(&pip_bd, x + w - pip - 3.5f, y + 3.0f, pip, pip);
            } else if (b.toggle_id == 1 || b.toggle_id == 7 || b.toggle_id == 8 || b.toggle_id == 10 || b.toggle_id == 12) {
                // Dim baked-in highlight on static PNG when state is toggled OFF
                Gdiplus::SolidBrush dim_fill(Gdiplus::Color(115, 9, 44, 70));
                detail::draw_rounded_rect(g, x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, 3.0f, &dim_fill, nullptr);
            }
        }

        // 2. Hover / Pressed highlight
        if (i == pressed_idx) {
            Gdiplus::SolidBrush pr_fill(Gdiplus::Color(115, 34, 128, 192));
            Gdiplus::Pen pr_pen(Gdiplus::Color(240, 155, 225, 255), 1.3f);
            detail::draw_rounded_rect(g, x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, 3.0f, &pr_fill, &pr_pen);
        } else if (i == hover_idx) {
            Gdiplus::SolidBrush hv_fill(Gdiplus::Color(72, 68, 175, 235));
            Gdiplus::Pen hv_pen(Gdiplus::Color(215, 130, 215, 255), 1.15f);
            detail::draw_rounded_rect(g, x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, 3.0f, &hv_fill, &hv_pen);
            if (b.has_dropdown && h >= 44.0f) {
                Gdiplus::Pen split_pen(Gdiplus::Color(120, 160, 225, 255), 1.0f);
                g.DrawLine(&split_pen, x + 4.0f, y + h - 13.0f, x + w - 4.0f, y + h - 13.0f);
            }
        }
    }

    // 3. Floating dark tooltip pill for active hover button
    if (hover_idx >= 0 && hover_idx < n) {
        const auto& hb = btns[hover_idx];
        if (hb.label && hb.label[0]) {
            std::wstring tip_text = hb.label;
            if (hb.tooltip && hb.tooltip[0]) {
                tip_text += L" — ";
                tip_text += hb.tooltip;
            }
            if (hb.has_dropdown) {
                tip_text += L" [▾]";
            }

            Gdiplus::Font f_tip(L"Microsoft YaHei UI", 8.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPoint);
            Gdiplus::RectF meas;
            g.MeasureString(tip_text.c_str(), -1, &f_tip, Gdiplus::PointF(0.0f, 0.0f), &meas);
            const Gdiplus::REAL pill_w = std::min(420.0f, meas.Width + 16.0f);
            const Gdiplus::REAL pill_h = std::max(20.0f, meas.Height + 6.0f);

            Gdiplus::RectF clip;
            g.GetVisibleClipBounds(&clip);
            const Gdiplus::REAL min_x = clip.X + 4.0f;
            const Gdiplus::REAL max_x = std::max(min_x, clip.X + clip.Width - pill_w - 4.0f);
            const Gdiplus::REAL min_y = clip.Y + 2.0f;
            const Gdiplus::REAL max_y = std::max(min_y, clip.Y + clip.Height - pill_h - 3.0f);

            Gdiplus::REAL px = static_cast<Gdiplus::REAL>(hb.rc_client.left);
            Gdiplus::REAL py = static_cast<Gdiplus::REAL>(hb.rc_client.bottom) + 3.0f;
            if (py > max_y) {
                py = static_cast<Gdiplus::REAL>(hb.rc_client.top) - pill_h - 3.0f;
            }
            if (py < min_y) {
                // Tall ribbon button: position neatly near bottom-right of clip or beside button
                py = max_y;
                if (hb.rc_client.right + pill_w + 8.0f <= clip.X + clip.Width) {
                    px = static_cast<Gdiplus::REAL>(hb.rc_client.right) + 6.0f;
                } else if (hb.rc_client.left - pill_w - 8.0f >= clip.X) {
                    px = static_cast<Gdiplus::REAL>(hb.rc_client.left) - pill_w - 6.0f;
                }
            }
            px = std::clamp(px, min_x, max_x);
            py = std::clamp(py, min_y, max_y);

            Gdiplus::SolidBrush shadow_br(Gdiplus::Color(90, 0, 8, 16));
            detail::draw_rounded_rect(g, px + 1.5f, py + 1.5f, pill_w, pill_h, 5.0f, &shadow_br, nullptr);

            Gdiplus::SolidBrush pill_bg(Gdiplus::Color(242, 11, 27, 42));
            Gdiplus::Pen pill_bd(Gdiplus::Color(225, 76, 168, 224), 1.0f);
            detail::draw_rounded_rect(g, px, py, pill_w, pill_h, 5.0f, &pill_bg, &pill_bd);

            Gdiplus::StringFormat sf;
            sf.SetAlignment(Gdiplus::StringAlignmentNear);
            sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            sf.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
            sf.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            Gdiplus::SolidBrush txt_br(Gdiplus::Color(255, 232, 244, 254));
            g.DrawString(tip_text.c_str(), -1, &f_tip,
                         Gdiplus::RectF(px + 8.0f, py, pill_w - 16.0f, pill_h), &sf, &txt_br);
        }
    }

    g.SetSmoothingMode(prev_sm);
}

inline int run_ribbon_dropdown_menu(HWND owner, int cmd_id, POINT screen_pt) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return 0;

    auto add_item = [&](UINT id, const wchar_t* text) {
        AppendMenuW(hMenu, MF_STRING, id, text);
    };
    auto add_sep = [&]() {
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    };

    switch (cmd_id) {
    case CMD_UNDO_OP:
        add_item(CMD_UNDO_OP, L"撤销上一步算子 (&U)\tCtrl+Z");
        add_item(CMD_OP_CLEAR_ALL, L"清除全部算子并重置原始表面");
        break;
    case CMD_REDO_OP:
        add_item(CMD_REDO_OP, L"重做算子 (&R)\tCtrl+Y");
        break;
    case CMD_CLIP_PASTE:
        add_item(CMD_CLIP_PASTE, L"粘贴研究视图 (&P)\tCtrl+V");
        add_item(CMD_DUPLICATE_FRAME, L"创建当前框架副本");
        add_sep();
        add_item(CMD_CLIP_CUT, L"剪切选中框架\tCtrl+X");
        add_item(CMD_CLIP_COPY_IMG, L"复制表面图像\tCtrl+C");
        break;
    case CMD_PAGE_SAVE_SETUP:
        add_item(CMD_PAGE_SAVE_SETUP, L"保存当前页面格式设置");
        add_item(CMD_PAGE_SIZE_DLG, L"页面大小与边距设置...");
        add_sep();
        add_item(CMD_PAGE_PORTRAIT, L"竖向排版 (A4 Portrait)");
        add_item(CMD_PAGE_LANDSCAPE, L"横向排版 (A4 Landscape)");
        break;
    case CMD_BG_MODE_MENU:
        add_item(CMD_BG_MODE_MENU, L"标准白色报告纸张");
        add_item(CMD_VIEW_SHOW_LINES, L"显示页面辅助网格");
        add_item(CMD_ILLUST_COLOR_BG, L"自定义彩色背景...");
        add_sep();
        add_item(CMD_VIEW_THEME_TOGGLE, L"切换深/浅界面主题");
        break;
    case CMD_PAGE_INSERT:
        add_item(CMD_NEW_DOC_QUAD, L"插入 4 视图标准形貌报告页");
        add_item(CMD_NEW_DOC_DUAL, L"插入双视图表面+剖面页");
        add_item(CMD_NEW_DOC_SINGLE, L"插入单视图表面页");
        add_item(CMD_NEW_DOC_BLANK, L"插入空白文档页");
        break;
    case CMD_PAGE_DELETE:
        add_item(CMD_DELETE_FRAME, L"删除当前选中研究框架");
        add_item(CMD_PAGE_DELETE, L"删除当前报告页面");
        break;
    case CMD_ILLUST_IMG_FILE:
        add_item(CMD_ILLUST_IMG_FILE, L"从文件插入图像...");
        add_item(CMD_ILLUST_COLOR_BG, L"设置彩色背景...");
        add_sep();
        add_item(CMD_ILLUST_CLEAR_ANNOTS, L"清除页面所有注释");
        break;
    case CMD_STUD_DEVICE_INFO:
        add_item(CMD_STUD_DEVICE_INFO, L"查看当前设备与校准信息...");
        add_sep();
        add_item(CMD_STUD_SYNTH_STEP, L"合成 5µm 标准台阶测量表面");
        add_item(CMD_STUD_SYNTH_WAVE, L"合成多尺度波纹+NMP校准表面");
        add_item(CMD_STUD_SYNTH_PILLARS, L"合成周期性微柱阵列表面");
        break;
    case CMD_OP_ROTATE_90:
        add_item(CMD_OP_ROTATE_90, L"旋转表面 90°");
        add_item(CMD_OP_FLIP_X, L"水平镜像翻转 (Flip X)");
        add_item(CMD_OP_FLIP_Y, L"垂直镜像翻转 (Flip Y)");
        add_sep();
        add_item(CMD_OP_INVERT_Z, L"Z 轴高度反转 (-Z)");
        break;
    case CMD_OP_LEVEL_DLG:
        add_item(CMD_OP_LEVEL_DLG, L"平面校平参数设置...");
        add_item(CMD_OP_LEVEL_PLANE_FAST, L"快速最小二乘平面校平 (LS-Plane)");
        add_item(CMD_OP_LEVEL_ROW, L"逐行扫描线校平 (Line-by-Line)");
        add_sep();
        add_item(CMD_OP_FORM_DLG, L"去除曲面形状参数设置...");
        add_item(CMD_OP_FORM_POLY2_FAST, L"快速去除二次曲面 (Poly2)");
        break;
    case CMD_OP_RESAMPLE:
        add_item(CMD_OP_RESAMPLE, L"网格重采样...");
        add_item(CMD_OP_FILL_NMP, L"填充未测点 (NMP 插值)");
        add_item(CMD_OP_OUTLIERS_REMOVE, L"剔除孤立尖峰异常点");
        break;
    case CMD_OP_THRESH_DLG:
        add_item(CMD_OP_THRESH_DLG, L"阈值裁剪对话框...");
        add_item(CMD_OP_OUTLIERS_REMOVE, L"自动剔除异常尖峰");
        break;
    case CMD_OP_SMOOTH_MEDIAN:
        add_item(CMD_OP_SMOOTH_MEDIAN, L"3×3 中值滤波去噪");
        add_item(CMD_OP_SMOOTH_GAUSS, L"3×3 空间高斯平滑");
        add_item(CMD_OP_MEXICAN_7, L"7×7 墨西哥帽小波滤波");
        break;
    case CMD_OP_ISO_ROUGH_FAST:
        add_item(CMD_OP_FILTER_DLG, L"ISO 16610 高斯滤波器设置...");
        add_sep();
        add_item(CMD_OP_ISO_ROUGH_FAST, L"快速提取粗糙度 S-L 表面 (λc)");
        add_item(CMD_OP_ISO_WAVE_FAST, L"快速提取波纹度 L-F 表面 (λc)");
        add_item(CMD_OP_FFT_FILTER, L"2D FFT 频域滤波");
        add_item(CMD_OP_MORPH_FILTER, L"形态学开闭滤波");
        add_item(CMD_OP_BANDPASS, L"带通滤波器组");
        break;
    case CMD_STUDY_PARAM_TABLE:
        add_item(CMD_RES_FILTER_ALL, L"显示全部 36 项 ISO 参数");
        add_item(CMD_RES_FILTER_3D, L"仅显示 ISO 25178 3D 表面参数");
        add_item(CMD_RES_FILTER_2D, L"仅显示 ISO 4287 2D 剖面参数");
        add_item(CMD_RES_FILTER_SPATIAL, L"仅显示空间与特征参数");
        break;
    case CMD_STUDY_ABBOTT_VIEW:
        add_item(CMD_STUDY_ABBOTT_VIEW, L"Abbott-Firestone 承载率曲线");
        add_item(CMD_STUDY_VOLUME_PARAMS, L"体积功能参数 (Vmp/Vmc/Vvc/Vvv)");
        add_item(CMD_RES_HISTOGRAM, L"高度概率分布直方图");
        break;
    case CMD_RES_FILTER_ALL:
        add_item(CMD_RES_FILTER_ALL, L"全部 36 项计量参数");
        add_item(CMD_RES_FILTER_3D, L"ISO 25178 区域参数");
        add_item(CMD_RES_FILTER_2D, L"ISO 4287 轮廓参数");
        add_item(CMD_RES_FILTER_SPATIAL, L"空间纹理参数");
        add_sep();
        add_item(CMD_RES_EXPORT_CSV, L"导出参数表为 CSV...");
        add_item(CMD_RES_EXPORT_TXT, L"导出结果为 TXT 报告...");
        break;
    case CMD_AUTO_SMARTFLOW_MENU:
        add_item(CMD_AUTO_SF_BASIC, L"运行 SmartFlow: 基础纹理分析");
        add_item(CMD_AUTO_SF_ROUGHNESS, L"运行 SmartFlow: ISO 粗糙度分离");
        add_item(CMD_AUTO_SF_PROFILE, L"运行 SmartFlow: 剖面台阶分析");
        add_item(CMD_AUTO_SF_REPAIR, L"运行 SmartFlow: NMP 修复与去噪");
        add_item(CMD_AUTO_SF_MEXICAN, L"运行 SmartFlow: 微结构小波增强");
        add_sep();
        add_item(CMD_AUTO_OP_SETTINGS, L"配置算子默认参数...");
        break;
    case CMD_VIEW_SNAP_GRID:
        add_item(CMD_VIEW_SNAP_GRID, L"切换磁栅对齐吸附");
        add_item(CMD_VIEW_SHOW_DOTS, L"显示/隐藏页面点阵");
        add_item(CMD_VIEW_SHOW_LINES, L"显示/隐藏页面网格线");
        add_sep();
        add_item(CMD_VIEW_THEME_TOGGLE, L"切换深色 / 浅色外观");
        break;
    case CMD_VIEW_MARGINS:
        add_item(CMD_VIEW_MARGINS, L"显示/隐藏页面安全边距");
        add_item(CMD_VIEW_NONPRINT, L"显示非打印区域边界");
        add_sep();
        add_item(CMD_VIEW_PAGE_PANEL, L"切换页面浏览器面板");
        add_item(CMD_VIEW_STATUSBAR, L"切换底部状态栏");
        break;
    case CMD_HELP_TUTORIAL:
        add_item(CMD_HELP_TUTORIAL, L"表面计量交互式入门教程");
        add_item(CMD_HELP_5WORDS, L"要知道的 5 个核心概念");
        add_item(CMD_HELP_REF_GUIDE, L"ISO 25178 / 4287 参考指南");
        break;
    case CMD_HELP_EXAMPLES_MENU:
        add_item(CMD_OPEN_SAMPLE_FILE, L"打开本地标准 .sur/.txt 示例...");
        add_sep();
        add_item(CMD_STUD_SYNTH_STEP, L"加载 5µm 台阶标准校准示例");
        add_item(CMD_STUD_SYNTH_WAVE, L"加载正弦波纹+NMP 演示示例");
        add_item(CMD_STUD_SYNTH_PILLARS, L"加载微柱阵列形貌演示示例");
        break;
    case CMD_HELP_DIAG_SUPPORT:
        add_item(CMD_HELP_DIAG_SUPPORT, L"运行 C++ 引擎自检与 19 样本诊断");
        add_item(CMD_HELP_LICENSE, L"查看软件许可证信息");
        add_item(CMD_HELP_SELECT_PRODUCT, L"产品配置选择...");
        add_item(CMD_HELP_ABOUT, L"关于 MountainsLab® Premium 11.1");
        break;
    case CMD_CTX_QUICK_PREPROC:
        add_item(CMD_OP_LEVEL_PLANE_FAST, L"快速平面校平 (LS-Plane)");
        add_item(CMD_OP_FORM_POLY2_FAST, L"去除二次曲面形状 (Poly2)");
        add_item(CMD_OP_FILL_NMP, L"填充未测点 (NMP)");
        add_item(CMD_OP_SMOOTH_MEDIAN, L"3×3 中值滤波去噪");
        break;
    case CMD_CTX_QUICK_EXTRACT:
        add_item(CMD_OP_EXTRACT_PROF_H, L"提取水平居中剖面");
        add_item(CMD_OP_EXTRACT_PROF_DIAG, L"提取对角剖面");
        add_item(CMD_OP_EXTRACT_AREA, L"提取中心局部子区域");
        break;
    case CMD_CTX_FRAME_BORDER:
    case CMD_CTX_FRAME_FILL:
    case CMD_CTX_FRAME_TITLE:
        add_item(CMD_CTX_FRAME_BORDER, L"切换研究框架轮廓边框");
        add_item(CMD_CTX_FRAME_FILL, L"切换研究框架填充背景");
        add_item(CMD_CTX_FRAME_TITLE, L"编辑研究框架标题...");
        add_sep();
        add_item(CMD_CTX_PROPS_DLG, L"视图属性设置...");
        break;
    case CMD_CTX_CURSOR_TOGGLE:
        add_item(CMD_CTX_CURSOR_TOGGLE, L"显示/隐藏交互式剖面光标");
        add_item(CMD_OP_EXTRACT_PROF_H, L"重置光标至水平中心线");
        add_item(CMD_OP_EXTRACT_PROF_DIAG, L"重置光标至对角方向");
        break;
    case CMD_CTX_PALETTE_MENU:
    case CMD_CTX_PAL_INVERT:
    case CMD_CTX_COLORBAR_HIST:
        add_item(CMD_CTX_PAL_RAINBOW, L"Rainbow (Mountains 经典虹彩)");
        add_item(CMD_CTX_PAL_VIRIDIS, L"Viridis (科学感知均匀)");
        add_item(CMD_CTX_PAL_COPPER, L"Copper (暖铜金属色)");
        add_item(CMD_CTX_PAL_GRAY, L"Grayscale (高对比灰度)");
        add_sep();
        add_item(CMD_CTX_PAL_INVERT, L"反转调色板颜色方向");
        add_item(CMD_CTX_COLORBAR_HIST, L"显示/隐藏色标直方图分布");
        break;
    case CMD_CTX_ENHANCE_Z_UP:
        add_item(CMD_CTX_ENHANCE_Z_UP, L"增强 Z 轴立体夸大倍率 (+)");
        add_item(CMD_CTX_ENHANCE_Z_DOWN, L"减弱 Z 轴立体夸大倍率 (-)");
        break;
    case CMD_CTX_AXIS_DLG:
    case CMD_CTX_WIREFRAME:
        add_item(CMD_CTX_AXIS_DLG, L"坐标轴与标度设置...");
        add_item(CMD_CTX_WIREFRAME, L"开关 3D 网格线框叠加");
        add_item(CMD_CTX_COLORBAR_HIST, L"开关颜色标度直方图");
        break;
    case CMD_CTX_EXPORT_FRAME_PNG:
        add_item(CMD_CTX_EXPORT_FRAME_PNG, L"导出当前视图为高分辨率 PNG...");
        add_item(CMD_EXPORT_PDF_PRINT, L"导出整页分析报告为 PDF...");
        add_item(CMD_RES_EXPORT_CSV, L"导出计量参数表为 CSV...");
        break;
    case CMD_CTX_PROPS_DLG:
        add_item(CMD_CTX_PROPS_DLG, L"视图与框架属性设置...");
        add_item(CMD_CTX_FULLSCREEN_TOGGLE, L"切换全屏预览模式");
        add_item(CMD_CTX_HIDE_FRAME, L"隐藏/恢复当前框架");
        break;
    default:
        add_item(static_cast<UINT>(cmd_id), L"执行当前命令");
        break;
    }

    int chosen = static_cast<int>(TrackPopupMenu(
        hMenu,
        TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN,
        screen_pt.x, screen_pt.y, 0, owner, nullptr));
    DestroyMenu(hMenu);
    return chosen;
}

} // namespace m11
