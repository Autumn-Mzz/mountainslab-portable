#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif
#ifndef _WINDOWS_
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <complex>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <limits>
#include <mutex>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "m11_motif_iso12085.hpp"
#include "m11_cd_trench.hpp"
#include "m11_shell_cad.hpp"
#include "m11_spip_fiber.hpp"
#include "m11_stage22_studies.hpp"
#include "m11_external_formats.hpp"

namespace mt {

constexpr double kPi = 3.14159265358979323846;
constexpr int kParamCount = 41;

struct ParamMeta {
    const wchar_t* symbol;
    const wchar_t* standard;
    const wchar_t* unit;
    const wchar_t* desc;
};

inline const ParamMeta kParamMeta[36] = {
    {L"Sa",       L"ISO 25178",   L"µm",       L"Arithmetical mean height"},
    {L"Sq",       L"ISO 25178",   L"µm",       L"Root mean square height"},
    {L"Sz",       L"ISO 25178",   L"µm",       L"Maximum height (Sp + Sv)"},
    {L"Sp",       L"ISO 25178",   L"µm",       L"Maximum peak height"},
    {L"Sv",       L"ISO 25178",   L"µm",       L"Maximum pit depth"},
    {L"Ssk",      L"ISO 25178",   L"-",        L"Skewness"},
    {L"Sku",      L"ISO 25178",   L"-",        L"Kurtosis"},
    {L"Sdq",      L"ISO 25178",   L"-",        L"Root mean square gradient"},
    {L"Sdr",      L"ISO 25178",   L"%",        L"Developed interfacial area ratio"},
    {L"Sk",       L"ISO 25178",   L"µm",       L"Core roughness depth"},
    {L"Spk",      L"ISO 25178",   L"µm",       L"Reduced peak height"},
    {L"Svk",      L"ISO 25178",   L"µm",       L"Reduced dale depth"},
    {L"Sr1",      L"ISO 25178",   L"%",        L"Material ratio 1 (peaks)"},
    {L"Sr2",      L"ISO 25178",   L"%",        L"Material ratio 2 (valleys)"},
    {L"Smr_c1",   L"ISO 25178",   L"%",        L"Areal material ratio at c = 1×Sq"},
    {L"Smc_mr50", L"ISO 25178",   L"µm",       L"Inverse areal material ratio (p=50%)"},
    {L"Sxp",      L"ISO 25178",   L"µm",       L"Peak extreme height (2.5%-50%)"},
    {L"Vmp",      L"ISO 25178",   L"µm³/µm²",  L"Peak material volume (p=10%)"},
    {L"Vmc",      L"ISO 25178",   L"µm³/µm²",  L"Core material volume (10%-80%)"},
    {L"Vvc",      L"ISO 25178",   L"µm³/µm²",  L"Core void volume (10%-80%)"},
    {L"Vvv",      L"ISO 25178",   L"µm³/µm²",  L"Pit void volume (q=80%)"},
    {L"Ra",       L"ISO 4287",    L"µm",       L"Profile arithmetical mean deviation"},
    {L"Rq",       L"ISO 4287",    L"µm",       L"Profile RMS deviation"},
    {L"Rz",       L"ISO 4287",    L"µm",       L"Maximum height of profile (5 segs)"},
    {L"Rp",       L"ISO 4287",    L"µm",       L"Maximum profile peak height"},
    {L"Rv",       L"ISO 4287",    L"µm",       L"Maximum profile valley depth"},
    {L"Rt",       L"ISO 4287",    L"µm",       L"Total height of profile"},
    {L"Rsk",      L"ISO 4287",    L"-",        L"Profile skewness"},
    {L"Rku",      L"ISO 4287",    L"-",        L"Profile kurtosis"},
    {L"Rdq",      L"ISO 4287",    L"-",        L"Profile RMS slope"},
    {L"RSm",      L"ISO 4287",    L"µm",       L"Mean width of profile elements"},
    {L"Rk",       L"ISO 13565-2", L"µm",       L"Core roughness depth"},
    {L"Rpk",      L"ISO 13565-2", L"µm",       L"Reduced peak height"},
    {L"Rvk",      L"ISO 13565-2", L"µm",       L"Reduced valley depth"},
    {L"Mr1",      L"ISO 13565-2", L"%",        L"Upper material ratio limit"},
    {L"Mr2",      L"ISO 13565-2", L"%",        L"Lower material ratio limit"},
};

inline const ParamMeta kExtraParamMeta[5] = {
    {L"Sal", L"ISO 25178", L"µm",    L"Auto-correlation length"},
    {L"Str", L"ISO 25178", L"-",     L"Texture aspect ratio"},
    {L"Std", L"ISO 25178", L"°",     L"Texture direction"},
    {L"Spd", L"ISO 25178", L"1/µm²", L"Density of peaks"},
    {L"Spc", L"ISO 25178", L"1/µm",  L"Arithmetic mean peak curvature"},
};

inline const wchar_t* const kParamZhNames[36] = {
    L"算术平均高度", L"均方根高度", L"最大高度", L"最大峰高", L"最大谷深",
    L"偏斜度", L"峭度", L"均方根斜率", L"界面扩展面积比",
    L"核心粗糙度深度", L"约化峰高", L"约化谷深", L"上部材料比", L"下部材料比",
    L"材料比率(1×Sq)", L"反承载率高度(50%)", L"峰极值高度",
    L"峰材料体积", L"核心材料体积", L"核心空隙体积", L"谷空隙体积",
    L"轮廓算术平均偏差", L"轮廓均方根偏差", L"轮廓最大高度", L"轮廓最大峰高", L"轮廓最大谷深",
    L"轮廓总高度", L"轮廓偏斜度", L"轮廓峭度", L"轮廓均方根斜率", L"轮廓单元平均宽度",
    L"轮廓核心深度", L"轮廓约化峰高", L"轮廓约化谷深", L"上部材料比率", L"下部材料比率"
};

inline const wchar_t* const kExtraZhNames[5] = {
    L"自相关长度", L"纹理长宽比", L"纹理方向角", L"峰点密度", L"平均峰曲率"
};

inline const ParamMeta& get_param_meta(int idx41, const wchar_t** out_zh = nullptr) {
    if (idx41 >= 36 && idx41 < 41) {
        int k = idx41 - 36;
        if (out_zh) *out_zh = kExtraZhNames[k];
        return kExtraParamMeta[k];
    }
    int safe_i = (std::clamp)(idx41, 0, 35);
    if (out_zh) *out_zh = kParamZhNames[safe_i];
    return kParamMeta[safe_i];
}

struct StudiableGrid {
    std::wstring name;
    std::wstring filepath;
    std::wstring synth_id;
    std::wstring format_magic = L"DIGITAL SURF";
    std::wstring type_label = L"Surface (3D)";
    int studiable_type = 2;
    int nx = 0;
    int ny = 0;
    double dx_um = 1.0;
    double dy_um = 1.0;
    std::vector<double> z_um; // size nx*ny, NaN for NMP
    int nmp_initial = 0;
    bool binary_header_verified = false;
    double load_ms = 0.0;
    bool has_raw_z_bounds = false;
    double raw_z_min_um = 0.0;
    double raw_z_max_um = 0.0;
    double raw_z_span_um = 0.0;

    bool is_profile() const {
        return ((nx <= 1 || ny <= 1) && (nx * ny > 0)) || studiable_type == 1 || studiable_type == 17;
    }
    bool empty() const { return nx <= 0 || ny <= 0 || z_um.empty(); }
};

struct OpRecord {
    std::string op_id;
    std::wstring label;
    double cutoff_um = 0.0;
    bool waviness_band = false;
    double cpp_ms = 0.0;
    double p1 = 0.0;
    double p2 = 0.0;
    double p3 = 0.0;
    bool flag1 = false;
    int aux_nx = 0;
    int aux_ny = 0;
    double aux_dx_um = 1.0;
    double aux_dy_um = 1.0;
    double aux_p1 = 0.0;
    bool enabled = true;
    std::wstring aux_name;
    std::vector<double> aux_z_um;
};

struct ProfileStudy {
    std::vector<double> x_um;
    std::vector<double> primary;
    std::vector<double> waviness;
    std::vector<double> roughness;
    double length_um = 0.0;
    double x1_um = 0.0;
    double x2_um = 0.0;
    double left_mean_um = 0.0;
    double center_mean_um = 0.0;
    double right_mean_um = 0.0;
    double step_height_um = 0.0;
    double cut_ra = 0.0;
    double cut_rz = 0.0;
};

struct AbbottStudy {
    std::vector<double> mr_pct;     // 201 pts [0..100]
    std::vector<double> heights_um; // 201 pts
    std::vector<int> hist_counts;
    std::vector<double> hist_centers;
    double h_top = 0.0, h_bot = 0.0;
    double sk = 0.0, spk = 0.0, svk = 0.0, mr1 = 0.0, mr2 = 0.0;
};

struct PsdStudy {
    std::vector<double> freq_inv_um;
    std::vector<double> psd_db;
    double dominant_wl_um = 0.0;
    double dominant_freq = 0.0;
};

struct ParticleGrain {
    int id = 0;
    double cx_um = 0.0;
    double cy_um = 0.0;
    double area_um2 = 0.0;
    double eq_diam_um = 0.0;
    double peak_h_um = 0.0;
    double vol_um3 = 0.0;
};

struct ParticleStudy {
    bool pore_mode = false;
    double threshold_pct = 68.0;
    double threshold_um = 0.0;
    int count = 0;
    double coverage_pct = 0.0;
    double mean_area_um2 = 0.0;
    double mean_height_um = 0.0;
    double total_volume_um3 = 0.0;
    int mask_nx = 0, mask_ny = 0;
    std::vector<uint8_t> mask_ds;
    std::vector<ParticleGrain> grains;
    std::vector<int> label_map; // mask_nx * mask_ny, 0=bg, 1..N=grain id
    double mean_eq_diam_um = 0.0;
    double min_area_filter_um2 = 0.0;
    std::vector<double> diam_hist_centers;
    std::vector<int> diam_hist_counts;
};

struct Acf2DStudy {
    bool valid = false;
    int nx = 0;
    int ny = 0;
    double max_lag_x_um = 0.0;
    double max_lag_y_um = 0.0;
    std::vector<float> r_map;
    double sal_um = 0.0;
    double max_decay_um = 0.0;
    double str_val = 0.0;
    double std_deg = 0.0;
    double sal_angle_deg = 0.0;
    std::vector<std::pair<float, float>> contour_02_um;
};

struct MaskPreviewStats {
    double before_valid_pct = 100.0;
    double after_valid_pct = 100.0;
    double before_sa = 0.0, before_sq = 0.0, before_sz = 0.0;
    double after_sa = 0.0, after_sq = 0.0, after_sz = 0.0;
    int total_pts = 0;
    int masked_pts = 0;
};

struct WaterfallProfileItem {
    double y_frac = 0.5;
    double y_um = 0.0;
    std::vector<double> x_um;
    std::vector<double> z_um;
    double ra_um = 0.0;
    double step_h_um = 0.0;
};

struct WaterfallStudy {
    bool valid = false;
    std::vector<WaterfallProfileItem> profiles;
    double ra_mean = 0.0;
    double ra_std = 0.0;
    double step_h_mean = 0.0;
    double step_h_std = 0.0;
    double step_h_range = 0.0;
    double uniformity_pct = 100.0;
};

struct LeadTwistStudy {
    bool valid = false;
    bool lead32_active = false;
    double twist_angle_deg = 0.0;
    double dr_um = 0.0;
    double dt_um = 0.0;
    double threads_per_rev = 0.0;
    double anisotropy_ratio = 0.0;
    std::vector<int> harmonic_orders;
    std::vector<double> harmonic_energy_pct;
};

struct CustomUserVar {
    std::wstring name;
    std::wstring expr;
    std::wstring unit;
    double value = 0.0;
};

struct SlopeStudy {
    std::vector<double> angle_centers_deg; // 60 bins [0..90 deg]
    std::vector<double> density_pct;       // sum = 100.0
    std::vector<double> cdf_pct;           // [0..100.0]
    double mean_angle_deg = 0.0;
    double max_angle_deg = 0.0;
    double rms_slope_sdq = 0.0;
};

struct IsotropyStudy {
    std::vector<double> sector_angles_deg; // 72 sectors [0, 5, ..., 355]
    std::vector<double> norm_power;        // 72 values in [0..1], 180-deg symmetric 2D FFT angular power integration
    double std_deg = 0.0;                  // primary texture angle [0..180]
    double secondary_deg = 0.0;
    double str_val = 0.0;                  // isotropy ratio [0..1]
    double sal_um = 0.0;
};

struct ScaleSensStudy {
    std::vector<double> scale_um;          // ~10-12 scales from dx up to span/4
    std::vector<double> rel_area;          // A(s)/A0 >= 1.0 via multi-scale patch triangulation
    std::vector<double> log10_scale;
    std::vector<double> log10_excess_area; // log10(max(rel_area - 1.0, 1e-9))
    double reg_slope = 0.0;                // OLS slope of log10(rel_area) vs log10(scale) (<= 0)
    double reg_intercept = 0.0;
    double fractal_dim_ds = 2.0;           // Ds in [2.0, 3.0]
    double r_squared = 0.0;
    double src_crossover_um = 0.0;
    double smfc = 0.0;
};

struct HeightHistStudy {
    std::vector<double> bin_centers_um;    // 64 bins
    std::vector<double> prob_pct;          // sum = 100.0
    std::vector<double> gauss_fit_pct;     // 64-pt normal bell reference matching bin width
    double mean_um = 0.0;
    double std_sq_um = 0.0;
    double min_um = 0.0;
    double max_um = 0.0;
    double ssk = 0.0;
    double sku = 0.0;
};

struct AnalyticalFormFit {
    bool valid = false;
    int mode = 0; // 4=Sphere, 5=Cylinder, 6=Cone, 7=Asphere
    double radius_um = 0.0;
    double angle_deg = 0.0;
    double half_angle_deg = 0.0;
    double conic_k = 0.0;
    double a4_coeff = 0.0;
    double sz_before = 0.0;
    double sz_after = 0.0;
};

struct WatershedFeatureStudy {
    bool valid = false;
    int hill_count = 0;
    int dale_count = 0;
    double spd = 0.0;
    double spd_per_mm2 = 0.0;
    double spc = 0.0;
    double s10z = 0.0;
    double s5p = 0.0;
    double s5v = 0.0;
    double sda = 0.0;
    double sha = 0.0;
    double sdv = 0.0;
    double shv = 0.0;
};

struct PipelineConfig {
    double iso_cutoff_um = 80.0;
    double cut_x0 = 0.0;
    double cut_y0 = 0.5;
    double cut_x1 = 1.0;
    double cut_y1 = 0.5;
    double step_x1 = 0.35;
    double step_x2 = 0.65;
    double particle_thresh_pct = 68.0;
    double particle_min_area_um2 = 0.0;
    double vol_smr1_pct = 10.0;
    double vol_smr2_pct = 80.0;
    double motif_a_um = 500.0;
    double motif_b_um = 2500.0;
    m11::cdtrench::CdTrenchParams cd_params{};
    m11::shellcad::ShellCadParams shell_cad_params{};
    m11::spip::ForceCurveConfig afm_force_cfg{};
    m11::spip::FiberAnalysisConfig fiber_cfg{};
    m11::stage22::ThicknessConfig thickness_cfg{};
    m11::stage22::ForceVolumeConfig force_vol_cfg{};
    m11::stage22::TomographyConfig tomo_cfg{};
    bool pore_mode = false;
    bool cartesian_y_up = false;
};

struct MetrologyResults {
    double params36[36]{};
    double extra5[5]{};   // [Sal, Str, Std, Spd, Spc]
    double all41[41]{};   // Unified 41-parameter vector
    bool has_params = false;
    double param_ms = 0.0;

    std::vector<double> waviness_grid;
    std::vector<double> roughness_grid;

    ProfileStudy prof_study;
    AbbottStudy abbott_study;
    PsdStudy psd_study;
    ParticleStudy part_study;
    SlopeStudy slope_study;
    IsotropyStudy isotropy_study;
    ScaleSensStudy scale_study;
    HeightHistStudy height_hist_study;
    Acf2DStudy acf_study;
    WaterfallStudy waterfall_study;
    LeadTwistStudy lead_twist_study;
    m11::motif::MotifStudy motif_study;
    m11::cdtrench::CdTrenchStudy cd_trench_study;
    m11::shellcad::ShellCadStudy shell_cad_study;
    m11::spip::ForceCurveResult afm_force_study;
    m11::spip::FiberAnalysisResult fiber_study;
    m11::stage22::ThicknessStudy thickness_study;
    m11::stage22::ForceVolumeStudy force_vol_study;
    m11::stage22::TomographyStudy tomo_study;
    WatershedFeatureStudy watershed_study;
};

namespace detail {

inline std::atomic<bool>& parallel_for_rows_enabled_flag() {
    static std::atomic<bool> flag{true};
    return flag;
}

class ParallelRowPool {
public:
    using RowThunk = void (*)(void*, int, int);

    static ParallelRowPool& instance() {
        static ParallelRowPool pool;
        return pool;
    }

    template <typename Fn>
    void run(int row_begin, int row_end, Fn&& fn) {
        const int nrows = row_end - row_begin;
        if (nthreads_ <= 1u || nrows < 2 || in_worker_flag()) {
            fn(row_begin, row_end);
            return;
        }
        std::lock_guard<std::mutex> submit_lock(submit_mtx_);
        const unsigned parts = (std::min)(nthreads_, static_cast<unsigned>(nrows));
        const int base_chunk = nrows / static_cast<int>(parts);
        const int rem = nrows % static_cast<int>(parts);

        auto* fn_ptr = std::addressof(fn);
        using FnT = typename std::remove_reference<Fn>::type;
        RowThunk thunk = +[](void* p, int a, int b) { (*static_cast<FnT*>(p))(a, b); };

        int cur = row_begin;
        int worker_tasks = 0;
        {
            std::lock_guard<std::mutex> qlk(q_mtx_);
            cur_thunk_ = thunk;
            cur_ctx_ = fn_ptr;
            pending_workers_ = static_cast<int>(parts) - 1;
            const uint64_t next_epoch = gen_ + 1ULL;
            for (unsigned t = 0; t + 1u < parts; ++t) {
                const int take = base_chunk + (static_cast<int>(t) < rem ? 1 : 0);
                ranges_[t][0] = cur;
                ranges_[t][1] = cur + take;
                cur += take;
                task_epoch_[t] = next_epoch;
                ++worker_tasks;
            }
            gen_ = next_epoch;
        }
        cv_.notify_all();

        fn(cur, row_end);

        if (worker_tasks > 0) {
            std::unique_lock<std::mutex> qlk(q_mtx_);
            done_cv_.wait(qlk, [&]() { return pending_workers_ == 0; });
            cur_thunk_ = nullptr;
            cur_ctx_ = nullptr;
        }
    }

private:
    static bool& in_worker_flag() {
        static thread_local bool flag = false;
        return flag;
    }

    ParallelRowPool() {
        const unsigned hw = std::thread::hardware_concurrency();
        nthreads_ = (std::min)(12u, (std::max)(1u, hw));
        if (nthreads_ <= 1u) return;
        const unsigned nw = nthreads_ - 1u;
        task_epoch_.assign(nw, 0ULL);
        ranges_.resize(nw);
        workers_.reserve(nw);
        for (unsigned w = 0; w < nw; ++w) {
            workers_.emplace_back([this, w]() {
                in_worker_flag() = true;
                uint64_t seen = 0ULL;
                for (;;) {
                    int r0 = 0, r1 = 0;
                    RowThunk thunk = nullptr;
                    void* ctx = nullptr;
                    {
                        std::unique_lock<std::mutex> lk(q_mtx_);
                        cv_.wait(lk, [&]() { return stop_ || task_epoch_[w] > seen; });
                        if (stop_) break;
                        seen = task_epoch_[w];
                        r0 = ranges_[w][0];
                        r1 = ranges_[w][1];
                        thunk = cur_thunk_;
                        ctx = cur_ctx_;
                    }
                    if (thunk) thunk(ctx, r0, r1);
                    {
                        std::lock_guard<std::mutex> lk(q_mtx_);
                        if (--pending_workers_ == 0) done_cv_.notify_one();
                    }
                }
            });
        }
    }

    ~ParallelRowPool() {
        {
            std::lock_guard<std::mutex> lk(q_mtx_);
            stop_ = true;
        }
        cv_.notify_all();
        for (auto& t : workers_) {
            if (t.joinable()) t.join();
        }
    }

    unsigned nthreads_ = 1u;
    std::mutex submit_mtx_;
    std::mutex q_mtx_;
    std::condition_variable cv_;
    std::condition_variable done_cv_;
    std::vector<std::thread> workers_;
    std::vector<uint64_t> task_epoch_;
    std::vector<std::array<int, 2>> ranges_;
    RowThunk cur_thunk_ = nullptr;
    void* cur_ctx_ = nullptr;
    uint64_t gen_ = 0ULL;
    int pending_workers_ = 0;
    bool stop_ = false;
};

template <typename Fn>
inline void parallel_for_rows(int row_begin, int row_end, int cols, Fn&& fn) {
    const int nrows = row_end - row_begin;
    if (nrows <= 0 || cols <= 0) return;
    const size_t total = static_cast<size_t>(nrows) * static_cast<size_t>(cols);
    if (parallel_for_rows_enabled_flag().load(std::memory_order_relaxed) &&
        total >= 65536ULL && nrows >= 32) {
        ParallelRowPool::instance().run(row_begin, row_end, std::forward<Fn>(fn));
        return;
    }
    fn(row_begin, row_end);
}

inline bool file_exists_w(const std::wstring& path) {
    if (path.empty()) return false;
    const DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

inline double unit_to_um_factor(const char* unit_str) {
    if (!unit_str) return 1.0;
    std::string u(unit_str);
    while (!u.empty() && (u.back() == ' ' || u.back() == '\0')) u.pop_back();
    if (u == "m") return 1e6;
    if (u == "cm") return 1e4;
    if (u == "mm") return 1e3;
    if (u == "um" || u == "\xb5m" || u == "\xc2\xb5m" || u == "\xce\xbcm") return 1.0;
    if (u == "nm") return 1e-3;
    if (u == "pm") return 1e-6;
    if (u == "A" || u == "\xc5" || u == "angstrom") return 1e-4;
    if (u == "in" || u == "inch") return 25400.0;
    return 1.0;
}

inline uint16_t read_u16_le(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

inline uint32_t read_u32_le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

struct SurBitReader {
    const uint8_t* data = nullptr;
    size_t size = 0;
    size_t byte_pos = 0;
    uint32_t bit_buf = 0;
    int bit_cnt = 0;

    inline void fill(int nbits) {
        while (bit_cnt < nbits && byte_pos < size) {
            bit_buf |= static_cast<uint32_t>(data[byte_pos++]) << bit_cnt;
            bit_cnt += 8;
        }
    }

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

struct SurHuffTree {
    static constexpr int kMaxBits = 15;
    static constexpr int kLutBits = 9;
    static constexpr int kLutSize = 1 << kLutBits;
    std::array<int, kMaxBits + 1> count{};
    std::array<int, kMaxBits + 1> offsets{};
    std::vector<int> symbols;
    std::array<int32_t, kLutSize> lut{};
    int max_len = 0;

    bool build(const int* lengths, int num_syms) {
        count.fill(0);
        lut.fill(0);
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
        int code = 0;
        for (int len = 1; len <= kLutBits; ++len) {
            const int cnt = count[len];
            const int base_off = offsets[len];
            for (int i = 0; i < cnt; ++i) {
                const int c = code + i;
                int rev = 0;
                for (int b = 0; b < len; ++b) {
                    if ((c >> (len - 1 - b)) & 1) rev |= (1 << b);
                }
                const int32_t entry = (len << 16) | (symbols[static_cast<size_t>(base_off + i)] & 0xFFFF);
                const int step = 1 << len;
                for (int idx = rev; idx < kLutSize; idx += step) {
                    lut[static_cast<size_t>(idx)] = entry;
                }
            }
            code = (code + cnt) << 1;
        }
        return true;
    }

    inline bool decode(SurBitReader& br, int& out_sym) const {
        if (max_len == 0) return false;
        br.fill(kLutBits);
        if (br.bit_cnt >= 1) {
            const int32_t e = lut[static_cast<size_t>(br.bit_buf & (kLutSize - 1))];
            const int len = e >> 16;
            if (len > 0 && br.bit_cnt >= len) {
                br.bit_buf >>= len;
                br.bit_cnt -= len;
                out_sym = e & 0xFFFF;
                return true;
            }
        }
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

inline constexpr int kMaxGridDim = 8192;
inline constexpr int kMax1DProfileLen = 1048576;
inline constexpr uint64_t kMaxGridPoints = 16777216ULL;
inline constexpr size_t kMaxInflateBytes = 134217728ULL; // 128 MB

inline bool validate_grid_dims_i64(int64_t nx, int64_t ny) {
    if (nx < 1 || ny < 1) return false;
    if (ny == 1) return nx <= kMax1DProfileLen;
    if (nx > kMaxGridDim || ny > kMaxGridDim) return false;
    return static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny) <= kMaxGridPoints;
}

inline bool validate_grid_dims(int nx, int ny) {
    return validate_grid_dims_i64(static_cast<int64_t>(nx), static_cast<int64_t>(ny));
}

inline bool parse_strict_i64(const std::string& s, int64_t& out_v) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    if (a >= b) return false;
    const std::string t = s.substr(a, b - a);
    if (t.size() > 18) return false;
    char* endp = nullptr;
    const long long v = std::strtoll(t.c_str(), &endp, 10);
    if (endp == t.c_str() || *endp != '\0') return false;
    out_v = static_cast<int64_t>(v);
    return true;
}

inline bool inflate_raw(const uint8_t* src, size_t src_len, size_t expected_size, std::vector<uint8_t>& out) {
    out.clear();
    if (!src && src_len > 0) return false;
    if (expected_size > kMaxInflateBytes) return false;
    if (expected_size > 0) {
        out.reserve((std::min)(expected_size, kMaxInflateBytes));
    }

    SurBitReader br{src, src_len, 0, 0, 0};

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
            if (static_cast<size_t>(len) > kMaxInflateBytes - out.size()) return false;
            size_t old_sz = out.size();
            out.resize(old_sz + len);
            if (!br.read_aligned_bytes(out.data() + old_sz, len)) return false;
            continue;
        }

        SurHuffTree lit_tree;
        SurHuffTree dist_tree;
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
            SurHuffTree cl_tree;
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
                if (out.size() >= kMaxInflateBytes) return false;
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
                if (length <= 0 || static_cast<size_t>(length) > kMaxInflateBytes - out.size()) return false;

                size_t copy_pos = out.size() - static_cast<size_t>(dist);
                for (int k = 0; k < length; ++k) {
                    if (out.size() >= kMaxInflateBytes) return false;
                    out.push_back(out[copy_pos + static_cast<size_t>(k)]);
                }
            }
        }
    } while (bfinal == 0);

    return true;
}

inline std::wstring resolve_exe_dir() {
    wchar_t buf[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return L"";
    std::wstring p(buf, n);
    size_t pos = p.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? L"" : p.substr(0, pos);
}

} // namespace detail

class CppRefDll {
public:
    typedef int (*PFN_level)(const double*, double*, int, int, double, double, double*);
    typedef int (*PFN_poly2)(const double*, double*, int, int, double, double);
    typedef int (*PFN_fill_nmp)(const double*, double*, int, int);
    typedef int (*PFN_thresh)(const double*, double*, int, int, double, double, int);
    typedef int (*PFN_spatial)(const double*, double*, int, int, int, int);
    typedef int (*PFN_iso)(const double*, double*, double*, int, int, double, double, double);
    typedef int (*PFN_params)(const double*, int, int, double, double, double*);
    typedef int (*PFN_extra5)(const double*, int, int, double, double, double*);

    HMODULE hDll = nullptr;
    PFN_level fn_level = nullptr;
    PFN_poly2 fn_poly2 = nullptr;
    PFN_fill_nmp fn_fill_nmp = nullptr;
    PFN_thresh fn_thresh = nullptr;
    PFN_spatial fn_spatial = nullptr;
    PFN_iso fn_iso = nullptr;
    PFN_params fn_params = nullptr;
    PFN_extra5 fn_extra5 = nullptr;

    std::wstring dll_path;

    bool init(const std::wstring& exe_dir = L"") {
        shutdown();

        const std::wstring base_dir = exe_dir.empty() ? detail::resolve_exe_dir() : exe_dir;
        std::vector<std::wstring> cpp_candidates;
        if (!base_dir.empty()) {
            cpp_candidates.push_back(base_dir + L"\\mountains_cpp_ref.dll");
            cpp_candidates.push_back(base_dir + L"\\assets\\mountains_cpp_ref.dll");
            cpp_candidates.push_back(base_dir + L"\\..\\mountains_cpp_ref.dll");
        }
        cpp_candidates.push_back(L"mountains_cpp_ref.dll");

        for (const auto& cand : cpp_candidates) {
            HMODULE mod = LoadLibraryExW(cand.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
            if (!mod) mod = LoadLibraryW(cand.c_str());
            if (mod) {
                hDll = mod;
                dll_path = cand;
                break;
            }
        }
        if (!hDll) return false;

        fn_level = reinterpret_cast<PFN_level>(GetProcAddress(hDll, "cpp_op_level_lsq_plane"));
        fn_poly2 = reinterpret_cast<PFN_poly2>(GetProcAddress(hDll, "cpp_op_form_removal_poly2"));
        fn_fill_nmp = reinterpret_cast<PFN_fill_nmp>(GetProcAddress(hDll, "cpp_op_fill_nmp"));
        fn_thresh = reinterpret_cast<PFN_thresh>(GetProcAddress(hDll, "cpp_op_threshold"));
        fn_spatial = reinterpret_cast<PFN_spatial>(GetProcAddress(hDll, "cpp_op_spatial_filter"));
        fn_iso = reinterpret_cast<PFN_iso>(GetProcAddress(hDll, "cpp_op_iso16610_gaussian"));
        fn_params = reinterpret_cast<PFN_params>(GetProcAddress(hDll, "cpp_calc_iso25178_and_4287"));
        fn_extra5 = reinterpret_cast<PFN_extra5>(GetProcAddress(hDll, "cpp_calc_iso25178_extra5"));
        return fn_level && fn_poly2 && fn_fill_nmp && fn_thresh && fn_spatial && fn_iso && fn_params;
    }

    void shutdown() {
        if (hDll) {
            FreeLibrary(hDll);
            hDll = nullptr;
        }
        fn_level = nullptr;
        fn_poly2 = nullptr;
        fn_fill_nmp = nullptr;
        fn_thresh = nullptr;
        fn_spatial = nullptr;
        fn_iso = nullptr;
        fn_params = nullptr;
        fn_extra5 = nullptr;
    }

    bool ready() const { return hDll != nullptr && fn_params != nullptr; }
};

inline std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) {
        n = MultiByteToWideChar(CP_ACP, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
        if (n <= 0) return L"";
        std::wstring out(static_cast<size_t>(n), L'\0');
        MultiByteToWideChar(CP_ACP, 0, s.c_str(), static_cast<int>(s.size()), &out[0], n);
        return out;
    }
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &out[0], n);
    return out;
}

inline std::string wide_to_utf8(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return "";
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), &out[0], n, nullptr, nullptr);
    return out;
}

inline std::wstring filename_of(const std::wstring& p) {
    size_t pos = p.find_last_of(L"\\/");
    return (pos == std::wstring::npos) ? p : p.substr(pos + 1);
}

namespace detail {

inline uint32_t zip_crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint32_t>(data[i]);
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
        }
    }
    return ~crc;
}

inline std::string ascii_lower(std::string s) {
    for (char& ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

inline std::string trim_ascii(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return s.substr(a, b - a);
}

inline bool parse_ascii_number_token(const std::string& tok, double& out_val) {
    if (tok.empty()) return false;
    const std::string low = ascii_lower(tok);
    if (low == "nan" || low == "na" || low == "n/a" || low == "nmp" || low == "bad" || low == "*" ||
        low == "inf" || low == "+inf" || low == "-inf" ||
        low == "infinity" || low == "+infinity" || low == "-infinity") {
        out_val = std::numeric_limits<double>::quiet_NaN();
        return true;
    }
    char* endp = nullptr;
    const double v = std::strtod(tok.c_str(), &endp);
    if (endp == tok.c_str() || *endp != '\0') return false;
    out_val = std::isfinite(v) ? v : std::numeric_limits<double>::quiet_NaN();
    return true;
}

inline bool decode_text_buffer_strict(const std::string& raw, std::string& out_utf8) {
    out_utf8.clear();
    if (raw.empty()) return false;

    auto is_bad_ctrl = [](unsigned int ch) -> bool {
        return ch == 0u || (ch < 0x20u && ch != '\t' && ch != '\r' && ch != '\n') || ch == 0x7Fu;
    };

    const unsigned char b0 = static_cast<unsigned char>(raw[0]);
    const unsigned char b1 = (raw.size() >= 2) ? static_cast<unsigned char>(raw[1]) : 0u;
    if (raw.size() >= 2 && ((b0 == 0xFFu && b1 == 0xFEu) || (b0 == 0xFEu && b1 == 0xFFu))) {
        const bool le = (b0 == 0xFFu);
        const size_t payload_bytes = raw.size() - 2ULL;
        if (payload_bytes < 2ULL || (payload_bytes % 2ULL) != 0ULL) return false;
        const size_t wlen = payload_bytes / 2ULL;
        std::wstring ws;
        ws.resize(wlen);
        for (size_t i = 0; i < wlen; ++i) {
            const unsigned char lo = static_cast<unsigned char>(raw[2ULL + i * 2ULL]);
            const unsigned char hi = static_cast<unsigned char>(raw[2ULL + i * 2ULL + 1ULL]);
            const uint16_t u16 = le
                ? (static_cast<uint16_t>(lo) | (static_cast<uint16_t>(hi) << 8))
                : ((static_cast<uint16_t>(lo) << 8) | static_cast<uint16_t>(hi));
            if (is_bad_ctrl(u16)) return false;
            ws[i] = static_cast<wchar_t>(u16);
        }
        out_utf8 = wide_to_utf8(ws);
    } else if (raw.size() >= 3 && b0 == 0xEFu && b1 == 0xBBu &&
               static_cast<unsigned char>(raw[2]) == 0xBFu) {
        out_utf8.assign(raw, 3ULL, std::string::npos);
    } else {
        out_utf8 = raw;
    }

    if (out_utf8.empty()) return false;
    for (unsigned char c : out_utf8) {
        if (is_bad_ctrl(c)) return false;
    }
    return true;
}

inline std::string extract_xml_tag(const std::string& xml, const std::string& tag_name) {
    const std::string low_xml = ascii_lower(xml);
    const std::string low_tag = ascii_lower(tag_name);
    size_t pos = 0;
    while (pos < low_xml.size()) {
        const size_t lt = low_xml.find('<', pos);
        if (lt == std::string::npos) break;
        if (lt + 1 < low_xml.size() && (low_xml[lt + 1] == '/' || low_xml[lt + 1] == '?' || low_xml[lt + 1] == '!')) {
            pos = lt + 1;
            continue;
        }
        const size_t gt = low_xml.find('>', lt + 1);
        if (gt == std::string::npos) break;
        std::string head = trim_ascii(low_xml.substr(lt + 1, gt - (lt + 1)));
        const bool self_closing = !head.empty() && head.back() == '/';
        const size_t sp = head.find_first_of(" \t\r\n/");
        std::string full_name = (sp == std::string::npos) ? head : head.substr(0, sp);
        const size_t colon = full_name.rfind(':');
        std::string local_name = (colon == std::string::npos) ? full_name : full_name.substr(colon + 1);
        if (local_name == low_tag) {
            if (self_closing) return "";
            size_t search_pos = gt + 1;
            while (search_pos < low_xml.size()) {
                const size_t clt = low_xml.find("</", search_pos);
                if (clt == std::string::npos) break;
                const size_t cgt = low_xml.find('>', clt + 2);
                if (cgt == std::string::npos) break;
                std::string cfull = trim_ascii(low_xml.substr(clt + 2, cgt - (clt + 2)));
                const size_t ccolon = cfull.rfind(':');
                std::string clocal = (ccolon == std::string::npos) ? cfull : cfull.substr(ccolon + 1);
                if (clocal == low_tag) {
                    return xml.substr(gt + 1, clt - (gt + 1));
                }
                search_pos = cgt + 1;
            }
        }
        pos = gt + 1;
    }
    return "";
}

} // namespace detail

namespace detail {

inline bool load_ascii_file_impl(const std::wstring& filepath, StudiableGrid& out) {
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (sz <= 0 || sz > 256LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    std::string raw_bytes(static_cast<size_t>(sz), '\0');
    const size_t nr = fread(&raw_bytes[0], 1, raw_bytes.size(), fp);
    fclose(fp);
    raw_bytes.resize(nr);

    std::string content;
    if (!decode_text_buffer_strict(raw_bytes, content)) return false;

    std::istringstream iss(content);
    std::vector<std::vector<double>> rows;
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string t = trim_ascii(line);
        if (t.empty() || t[0] == '#' || t[0] == '%' || t[0] == '/') continue;

        const bool has_explicit_sep =
            (line.find(',') != std::string::npos ||
             line.find(';') != std::string::npos ||
             line.find('\t') != std::string::npos);

        std::vector<double> r;
        bool row_valid = true;
        if (!has_explicit_sep) {
            std::istringstream ls(line);
            std::string tok;
            while (ls >> tok) {
                double v = 0.0;
                if (!parse_ascii_number_token(tok, v)) {
                    row_valid = false;
                    break;
                }
                r.push_back(v);
            }
        } else {
            size_t start = 0;
            while (start <= line.size()) {
                size_t end = start;
                while (end < line.size() && line[end] != ',' && line[end] != ';' && line[end] != '\t') {
                    ++end;
                }
                const std::string cell = trim_ascii(line.substr(start, end - start));
                if (cell.empty()) {
                    r.push_back(std::numeric_limits<double>::quiet_NaN());
                } else if (cell.find(' ') == std::string::npos) {
                    double v = 0.0;
                    if (!parse_ascii_number_token(cell, v)) {
                        row_valid = false;
                        break;
                    }
                    r.push_back(v);
                } else {
                    std::istringstream cs(cell);
                    std::string tok;
                    while (cs >> tok) {
                        double v = 0.0;
                        if (!parse_ascii_number_token(tok, v)) {
                            row_valid = false;
                            break;
                        }
                        r.push_back(v);
                    }
                    if (!row_valid) break;
                }
                if (end == line.size()) break;
                start = end + 1ULL;
            }
        }
        if (row_valid && !r.empty()) rows.push_back(std::move(r));
    }
    if (rows.empty()) return false;

    out.filepath = filepath;
    out.name = filename_of(filepath);
    out.synth_id.clear();
    out.format_magic = L"ASCII CSV/XYZ";
    out.binary_header_verified = false;
    out.has_raw_z_bounds = false;
    out.raw_z_min_um = 0.0;
    out.raw_z_max_um = 0.0;
    out.raw_z_span_um = 0.0;

    bool all_3col = (rows.size() >= 4);
    if (all_3col) {
        for (const auto& r : rows) {
            if (r.size() != 3) { all_3col = false; break; }
        }
    }

    if (all_3col) {
        std::vector<double> raw_x, raw_y;
        raw_x.reserve(rows.size());
        raw_y.reserve(rows.size());
        for (const auto& r : rows) {
            if (std::isfinite(r[0]) && std::isfinite(r[1])) {
                raw_x.push_back(r[0]);
                raw_y.push_back(r[1]);
            }
        }
        auto cluster_axis = [](std::vector<double>& vals) {
            if (vals.empty()) return;
            std::sort(vals.begin(), vals.end());
            const double span = vals.back() - vals.front();
            const double tol = (std::max)(1e-9, span * 1e-6);
            std::vector<double> uniq;
            uniq.push_back(vals[0]);
            for (size_t i = 1; i < vals.size(); ++i) {
                if (vals[i] - uniq.back() > tol) uniq.push_back(vals[i]);
            }
            vals.swap(uniq);
        };
        cluster_axis(raw_x);
        cluster_axis(raw_y);

        if (raw_x.size() >= 2 && raw_y.size() >= 2 &&
            validate_grid_dims_i64(static_cast<int64_t>(raw_x.size()), static_cast<int64_t>(raw_y.size())) &&
            rows.size() >= (raw_x.size() * raw_y.size()) / 2) {
            const int nx = static_cast<int>(raw_x.size());
            const int ny = static_cast<int>(raw_y.size());
            out.nx = nx;
            out.ny = ny;
            out.dx_um = (std::max)((raw_x.back() - raw_x.front()) / static_cast<double>(nx - 1), 1e-9);
            out.dy_um = (std::max)((raw_y.back() - raw_y.front()) / static_cast<double>(ny - 1), 1e-9);
            out.studiable_type = 2;
            out.type_label = L"Surface (3D)";
            out.format_magic = L"XYZ Point Grid";
            out.z_um.assign(static_cast<size_t>(nx) * ny, std::numeric_limits<double>::quiet_NaN());

            auto find_nearest = [](const std::vector<double>& axis, double v) -> int {
                auto it = std::lower_bound(axis.begin(), axis.end(), v);
                if (it == axis.begin()) return 0;
                if (it == axis.end()) return static_cast<int>(axis.size()) - 1;
                const size_t idx = static_cast<size_t>(it - axis.begin());
                return (std::abs(axis[idx] - v) < std::abs(v - axis[idx - 1]))
                    ? static_cast<int>(idx)
                    : static_cast<int>(idx - 1);
            };
            for (const auto& r : rows) {
                if (!std::isfinite(r[0]) || !std::isfinite(r[1])) continue;
                const int ix = find_nearest(raw_x, r[0]);
                const int iy = find_nearest(raw_y, r[1]);
                out.z_um[static_cast<size_t>(iy) * nx + ix] = r[2];
            }
            out.nmp_initial = 0;
            int finite_cnt = 0;
            double zmin = std::numeric_limits<double>::infinity();
            double zmax = -std::numeric_limits<double>::infinity();
            for (double v : out.z_um) {
                if (!std::isfinite(v)) ++out.nmp_initial;
                else {
                    ++finite_cnt;
                    if (v < zmin) zmin = v;
                    if (v > zmax) zmax = v;
                }
            }
            if (finite_cnt < 2) return false;
            if (std::isfinite(zmin)) {
                out.raw_z_min_um = zmin;
                out.raw_z_max_um = zmax;
                out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
                out.has_raw_z_bounds = true;
            }
            return true;
        }
        if (raw_x.size() >= 2 && raw_y.size() == 1 &&
            validate_grid_dims_i64(static_cast<int64_t>(rows.size()), 1)) {
            out.nx = static_cast<int>(rows.size());
            out.ny = 1;
            out.studiable_type = 1;
            out.type_label = L"Profile (2D)";
            out.format_magic = L"XYZ Profile";
            out.dx_um = (std::max)((raw_x.back() - raw_x.front()) / static_cast<double>(out.nx - 1), 1e-9);
            out.dy_um = 1.0;
            out.z_um.resize(static_cast<size_t>(out.nx));
            for (int i = 0; i < out.nx; ++i) out.z_um[static_cast<size_t>(i)] = rows[static_cast<size_t>(i)][2];
            out.nmp_initial = 0;
            int finite_cnt = 0;
            double zmin = std::numeric_limits<double>::infinity();
            double zmax = -std::numeric_limits<double>::infinity();
            for (double v : out.z_um) {
                if (!std::isfinite(v)) ++out.nmp_initial;
                else {
                    ++finite_cnt;
                    if (v < zmin) zmin = v;
                    if (v > zmax) zmax = v;
                }
            }
            if (finite_cnt < 2) return false;
            if (std::isfinite(zmin)) {
                out.raw_z_min_um = zmin;
                out.raw_z_max_um = zmax;
                out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
                out.has_raw_z_bounds = true;
            }
            return true;
        }
    }

    bool all_2col = (rows.size() > 4);
    if (all_2col) {
        for (const auto& r : rows) {
            if (r.size() != 2) { all_2col = false; break; }
        }
    }
    bool all_1col = (!all_2col && rows.size() >= 2);
    if (all_1col) {
        for (const auto& r : rows) {
            if (r.size() != 1) { all_1col = false; break; }
        }
    }

    if (all_2col) {
        if (!validate_grid_dims_i64(static_cast<int64_t>(rows.size()), 1)) return false;
        out.nx = static_cast<int>(rows.size());
        out.ny = 1;
        out.studiable_type = 1;
        out.type_label = L"Profile (2D)";
        out.dx_um = std::abs(rows[1][0] - rows[0][0]);
        if (!std::isfinite(out.dx_um) || out.dx_um <= 0.0) out.dx_um = 1.0;
        out.dy_um = 1.0;
        out.z_um.resize(static_cast<size_t>(out.nx));
        for (int i = 0; i < out.nx; ++i) out.z_um[static_cast<size_t>(i)] = rows[static_cast<size_t>(i)][1];
    } else if (all_1col) {
        if (!validate_grid_dims_i64(static_cast<int64_t>(rows.size()), 1)) return false;
        out.nx = static_cast<int>(rows.size());
        out.ny = 1;
        out.studiable_type = 1;
        out.type_label = L"Profile (2D)";
        out.dx_um = 1.0;
        out.dy_um = 1.0;
        out.z_um.resize(static_cast<size_t>(out.nx));
        for (int i = 0; i < out.nx; ++i) out.z_um[static_cast<size_t>(i)] = rows[static_cast<size_t>(i)][0];
    } else {
        size_t max_cols = 0;
        for (const auto& r : rows) max_cols = (std::max)(max_cols, r.size());
        if (!validate_grid_dims_i64(static_cast<int64_t>(max_cols), static_cast<int64_t>(rows.size()))) {
            return false;
        }
        out.ny = static_cast<int>(rows.size());
        out.nx = static_cast<int>(max_cols);
        out.studiable_type = (out.ny == 1) ? 1 : 2;
        out.type_label = (out.ny == 1) ? L"Profile (2D)" : L"Surface (3D)";
        out.dx_um = 1.0;
        out.dy_um = 1.0;
        out.z_um.assign(static_cast<size_t>(out.nx) * out.ny, std::numeric_limits<double>::quiet_NaN());
        for (int y = 0; y < out.ny; ++y) {
            const int row_cols = (std::min)(out.nx, static_cast<int>(rows[static_cast<size_t>(y)].size()));
            for (int x = 0; x < row_cols; ++x) {
                out.z_um[static_cast<size_t>(y) * out.nx + x] = rows[static_cast<size_t>(y)][static_cast<size_t>(x)];
            }
        }
    }
    out.nmp_initial = 0;
    int finite_cnt = 0;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : out.z_um) {
        if (!std::isfinite(v)) ++out.nmp_initial;
        else {
            ++finite_cnt;
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (finite_cnt < 2) return false;
    if (std::isfinite(zmin)) {
        out.raw_z_min_um = zmin;
        out.raw_z_max_um = zmax;
        out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
        out.has_raw_z_bounds = true;
    }
    return true;
}

} // namespace detail

inline bool load_ascii_file(const std::wstring& filepath, StudiableGrid& out) {
    try {
        StudiableGrid tmp;
        if (!detail::load_ascii_file_impl(filepath, tmp)) {
            out = StudiableGrid{};
            return false;
        }
        out = std::move(tmp);
        return true;
    } catch (...) {
        out = StudiableGrid{};
        return false;
    }
}

inline bool save_xyz_native(const std::wstring& filepath, const StudiableGrid& g) {
    if (g.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;

    const double dx = (std::max)(g.dx_um, 1e-9);
    const double dy = (std::max)(g.dy_um, 1e-9);
    char line[160]{};
    bool ok = true;
    if (g.ny <= 1) {
        for (int x = 0; x < g.nx; ++x) {
            const double px = static_cast<double>(x) * dx;
            const double zv = g.z_um[static_cast<size_t>(x)];
            const int n = std::isfinite(zv)
                ? std::snprintf(line, sizeof(line), "%.9g\t%.9g\n", px, zv)
                : std::snprintf(line, sizeof(line), "%.9g\tNaN\n", px);
            if (n <= 0 || fwrite(line, 1, static_cast<size_t>(n), fp) != static_cast<size_t>(n)) {
                ok = false;
                break;
            }
        }
    } else {
        for (int y = 0; y < g.ny && ok; ++y) {
            const double py = static_cast<double>(y) * dy;
            for (int x = 0; x < g.nx; ++x) {
                const double px = static_cast<double>(x) * dx;
                const double zv = g.z_um[static_cast<size_t>(y) * g.nx + x];
                const int n = std::isfinite(zv)
                    ? std::snprintf(line, sizeof(line), "%.9g\t%.9g\t%.9g\n", px, py, zv)
                    : std::snprintf(line, sizeof(line), "%.9g\t%.9g\tNaN\n", px, py);
                if (n <= 0 || fwrite(line, 1, static_cast<size_t>(n), fp) != static_cast<size_t>(n)) {
                    ok = false;
                    break;
                }
            }
        }
    }
    fclose(fp);
    return ok;
}

namespace detail {

inline bool load_sdf_native_impl(const std::wstring& filepath, StudiableGrid& out) {
    auto t0 = std::chrono::high_resolution_clock::now();
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (sz <= 16 || sz > 256LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    std::string raw_bytes(static_cast<size_t>(sz), '\0');
    const size_t nr = fread(&raw_bytes[0], 1, raw_bytes.size(), fp);
    fclose(fp);
    raw_bytes.resize(nr);

    std::string content;
    if (!decode_text_buffer_strict(raw_bytes, content)) return false;

    std::istringstream iss(content);
    std::string line;
    int64_t nx64 = 0, ny64 = 0;
    double xscale = 1e-6, yscale = 1e-6, zscale = 1e-6;
    double x_factor_um = 1e6, y_factor_um = 1e6, z_factor_um = 1e6;
    bool found_star = false;
    std::string magic_line = "aBCR-1.0";
    bool first_line = true;

    while (std::getline(iss, line)) {
        const std::string t = trim_ascii(line);
        if (t.empty()) continue;
        if (first_line) {
            first_line = false;
            if (t.find('=') == std::string::npos) {
                magic_line = t;
                continue;
            }
        }
        if (t == "*") {
            found_star = true;
            break;
        }
        const size_t eq = t.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = ascii_lower(trim_ascii(t.substr(0, eq)));
        const std::string val = trim_ascii(t.substr(eq + 1));
        if (key == "numpoints") {
            if (!parse_strict_i64(val, nx64)) return false;
        } else if (key == "numprofiles") {
            if (!parse_strict_i64(val, ny64)) return false;
        } else if (key == "xscale") {
            xscale = std::strtod(val.c_str(), nullptr);
        } else if (key == "yscale") {
            yscale = std::strtod(val.c_str(), nullptr);
        } else if (key == "zscale") {
            zscale = std::strtod(val.c_str(), nullptr);
        } else if (key == "xunit") {
            x_factor_um = unit_to_um_factor(val.c_str());
        } else if (key == "yunit") {
            y_factor_um = unit_to_um_factor(val.c_str());
        } else if (key == "zunit") {
            z_factor_um = unit_to_um_factor(val.c_str());
        }
    }

    if (!found_star || !validate_grid_dims_i64(nx64, ny64)) {
        return false;
    }
    const int nx = static_cast<int>(nx64);
    const int ny = static_cast<int>(ny64);

    const size_t total = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    std::vector<double> z_um;
    z_um.reserve(total);
    std::string tok;
    while (z_um.size() < total && (iss >> tok)) {
        if (tok == "*") {
            if (z_um.size() >= total) break;
            std::string peek_tok;
            if (!(iss >> peek_tok)) break;
            z_um.push_back(std::numeric_limits<double>::quiet_NaN());
            double pv = 0.0;
            if (!parse_ascii_number_token(peek_tok, pv)) return false;
            if (std::isfinite(pv)) pv = pv * zscale * z_factor_um;
            if (z_um.size() < total) z_um.push_back(pv);
            continue;
        }
        double v = 0.0;
        if (!parse_ascii_number_token(tok, v)) return false;
        if (std::isfinite(v)) v = v * zscale * z_factor_um;
        z_um.push_back(v);
    }
    if (z_um.size() < total) return false;

    out.name = filename_of(filepath);
    out.filepath = filepath;
    out.synth_id.clear();
    out.format_magic = utf8_to_wide(magic_line);
    out.studiable_type = (ny <= 1) ? 1 : 2;
    out.type_label = (ny <= 1) ? L"Profile (2D)" : L"Surface (3D)";
    out.nx = nx;
    out.ny = ny;
    out.dx_um = (xscale > 0.0 && std::isfinite(xscale)) ? (xscale * x_factor_um) : 1.0;
    out.dy_um = (yscale > 0.0 && std::isfinite(yscale)) ? (yscale * y_factor_um) : out.dx_um;
    out.z_um = std::move(z_um);
    out.binary_header_verified = true;
    out.nmp_initial = 0;
    out.has_raw_z_bounds = false;
    int finite_cnt = 0;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : out.z_um) {
        if (!std::isfinite(v)) ++out.nmp_initial;
        else {
            ++finite_cnt;
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (finite_cnt < 2) return false;
    if (std::isfinite(zmin)) {
        out.raw_z_min_um = zmin;
        out.raw_z_max_um = zmax;
        out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
        out.has_raw_z_bounds = true;
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return true;
}

} // namespace detail

inline bool load_sdf_native(const std::wstring& filepath, StudiableGrid& out) {
    try {
        StudiableGrid tmp;
        if (!detail::load_sdf_native_impl(filepath, tmp)) {
            out = StudiableGrid{};
            return false;
        }
        out = std::move(tmp);
        return true;
    } catch (...) {
        out = StudiableGrid{};
        return false;
    }
}

inline bool save_sdf_native(const std::wstring& filepath, const StudiableGrid& g) {
    if (g.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;

    const double dx_m = (std::max)(g.dx_um, 1e-9) * 1e-6;
    const double dy_m = (std::max)(g.dy_um, 1e-9) * 1e-6;
    std::ostringstream oss;
    oss << "aBCR-1.0\r\n"
        << "ManufacID   = MountainsLab\r\n"
        << "CreateDate  = 010120260000\r\n"
        << "ModDate     = 010120260000\r\n"
        << "NumPoints   = " << g.nx << "\r\n"
        << "NumProfiles = " << g.ny << "\r\n"
        << "XScale      = " << dx_m << "\r\n"
        << "YScale      = " << dy_m << "\r\n"
        << "ZScale      = 1.0e-06\r\n"
        << "ZResolution = 0\r\n"
        << "Compression = 0\r\n"
        << "DataType    = 7\r\n"
        << "*\r\n";

    const std::string hdr = oss.str();
    bool ok = (fwrite(hdr.data(), 1, hdr.size(), fp) == hdr.size());
    char buf[48]{};
    for (int y = 0; y < g.ny && ok; ++y) {
        for (int x = 0; x < g.nx; ++x) {
            const double v = g.z_um[static_cast<size_t>(y) * g.nx + x];
            const int n = std::isfinite(v)
                ? std::snprintf(buf, sizeof(buf), "%.10g%c", v, (x + 1 == g.nx) ? '\n' : ' ')
                : std::snprintf(buf, sizeof(buf), "BAD%c", (x + 1 == g.nx) ? '\n' : ' ');
            if (n <= 0 || fwrite(buf, 1, static_cast<size_t>(n), fp) != static_cast<size_t>(n)) {
                ok = false;
                break;
            }
        }
    }
    if (ok) {
        const char tail[] = "*\r\n";
        ok = (fwrite(tail, 1, sizeof(tail) - 1, fp) == sizeof(tail) - 1);
    }
    fclose(fp);
    return ok;
}

namespace detail {

inline bool load_x3p_native_impl(const std::wstring& filepath, StudiableGrid& out) {
    auto t0 = std::chrono::high_resolution_clock::now();
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 file_sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (file_sz < 64 || file_sz > 256LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    std::vector<uint8_t> zip(static_cast<size_t>(file_sz));
    const size_t nr = fread(zip.data(), 1, zip.size(), fp);
    fclose(fp);
    zip.resize(nr);
    if (zip.size() < 64) return false;

    struct ZipEntry {
        std::string name;
        uint16_t method = 0;
        uint32_t comp_sz = 0;
        uint32_t uncomp_sz = 0;
        uint32_t lfh_off = 0;
    };
    std::vector<ZipEntry> entries;

    // Locate End of Central Directory (0x06054b50)
    size_t eocd_off = std::string::npos;
    const size_t min_off = (zip.size() > 65557ULL) ? (zip.size() - 65557ULL) : 0ULL;
    for (size_t p = zip.size() - 22ULL; ; --p) {
        if (read_u32_le(zip.data() + p) == 0x06054b50u) {
            eocd_off = p;
            break;
        }
        if (p == min_off) break;
    }

    if (eocd_off != std::string::npos) {
        const uint16_t total_entries = read_u16_le(zip.data() + eocd_off + 10);
        const uint32_t cd_sz = read_u32_le(zip.data() + eocd_off + 12);
        const uint32_t cd_off = read_u32_le(zip.data() + eocd_off + 16);
        if (static_cast<size_t>(cd_off) + static_cast<size_t>(cd_sz) <= zip.size()) {
            size_t p = cd_off;
            for (uint16_t i = 0; i < total_entries && p + 46ULL <= zip.size(); ++i) {
                if (read_u32_le(zip.data() + p) != 0x02014b50u) break;
                ZipEntry e;
                e.method = read_u16_le(zip.data() + p + 10);
                e.comp_sz = read_u32_le(zip.data() + p + 20);
                e.uncomp_sz = read_u32_le(zip.data() + p + 24);
                const uint16_t fn_len = read_u16_le(zip.data() + p + 28);
                const uint16_t ex_len = read_u16_le(zip.data() + p + 30);
                const uint16_t cm_len = read_u16_le(zip.data() + p + 32);
                e.lfh_off = read_u32_le(zip.data() + p + 42);
                if (p + 46ULL + fn_len > zip.size()) break;
                e.name.assign(reinterpret_cast<const char*>(zip.data() + p + 46ULL), fn_len);
                entries.push_back(std::move(e));
                p += 46ULL + fn_len + ex_len + cm_len;
            }
        }
    }

    auto extract_entry = [&](const ZipEntry& e, std::vector<uint8_t>& out_bytes) -> bool {
        out_bytes.clear();
        if (static_cast<size_t>(e.lfh_off) + 30ULL > zip.size()) return false;
        const uint8_t* lfh = zip.data() + e.lfh_off;
        if (read_u32_le(lfh) != 0x04034b50u) return false;
        const uint16_t fn_len = read_u16_le(lfh + 26);
        const uint16_t ex_len = read_u16_le(lfh + 28);
        const size_t data_off = static_cast<size_t>(e.lfh_off) + 30ULL + fn_len + ex_len;
        if (data_off + static_cast<size_t>(e.comp_sz) > zip.size()) return false;
        if (e.uncomp_sz > kMaxInflateBytes) return false;
        if (e.method == 0) {
            if (static_cast<size_t>(e.comp_sz) > kMaxInflateBytes) return false;
            out_bytes.assign(zip.begin() + static_cast<ptrdiff_t>(data_off),
                             zip.begin() + static_cast<ptrdiff_t>(data_off + e.comp_sz));
            return true;
        }
        if (e.method == 8) {
            return inflate_raw(zip.data() + data_off, e.comp_sz, e.uncomp_sz, out_bytes);
        }
        return false;
    };

    auto norm_zip_name = [](std::string s) {
        for (char& c : s) {
            if (c == '\\') c = '/';
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        while (!s.empty() && s.front() == '/') s.erase(0, 1);
        return s;
    };

    const ZipEntry* xml_entry = nullptr;
    for (const auto& e : entries) {
        const std::string nm = norm_zip_name(e.name);
        if (nm == "main.xml" || (nm.size() > 9 && nm.compare(nm.size() - 9, 9, "/main.xml") == 0)) {
            xml_entry = &e;
            break;
        }
    }
    if (!xml_entry) return false;

    std::vector<uint8_t> xml_bytes;
    if (!extract_entry(*xml_entry, xml_bytes) || xml_bytes.empty()) return false;
    std::string xml(reinterpret_cast<const char*>(xml_bytes.data()), xml_bytes.size());

    const std::string mat_blk = extract_xml_tag(xml, "MatrixDimension");
    const std::string sx_str = trim_ascii(extract_xml_tag(mat_blk.empty() ? xml : mat_blk, "SizeX"));
    const std::string sy_str = trim_ascii(extract_xml_tag(mat_blk.empty() ? xml : mat_blk, "SizeY"));
    int64_t nx64 = 0, ny64 = 0;
    if (!parse_strict_i64(sx_str, nx64) || !parse_strict_i64(sy_str, ny64) ||
        !validate_grid_dims_i64(nx64, ny64)) {
        return false;
    }
    const int nx = static_cast<int>(nx64);
    const int ny = static_cast<int>(ny64);

    auto parse_axis_inc = [&](const std::string& axis_tag, double def_inc) {
        const std::string blk = extract_xml_tag(xml, axis_tag);
        if (blk.empty()) return def_inc;
        const std::string inc_s = trim_ascii(extract_xml_tag(blk, "Increment"));
        if (inc_s.empty()) return def_inc;
        const double v = std::strtod(inc_s.c_str(), nullptr);
        return (std::isfinite(v) && v > 0.0) ? v : def_inc;
    };

    const double dx_m = parse_axis_inc("CX", 1e-6);
    const double dy_m = parse_axis_inc("CY", dx_m);
    const double cz_inc = parse_axis_inc("CZ", 1.0);
    const std::string cz_blk = extract_xml_tag(xml, "CZ");
    std::string dtype_s = ascii_lower(trim_ascii(extract_xml_tag(cz_blk.empty() ? xml : cz_blk, "DataType")));
    const char dtype = dtype_s.empty() ? 'd' : dtype_s[0];

    std::string bin_rel = norm_zip_name(trim_ascii(extract_xml_tag(xml, "BinaryDataPoint")));
    if (bin_rel.empty()) bin_rel = "bindata/data.bin";

    const ZipEntry* bin_entry = nullptr;
    for (const auto& e : entries) {
        if (norm_zip_name(e.name) == bin_rel) { bin_entry = &e; break; }
    }
    if (!bin_entry) {
        for (const auto& e : entries) {
            const std::string nm = norm_zip_name(e.name);
            if (nm.size() >= 4 && nm.compare(nm.size() - 4, 4, ".bin") == 0) {
                bin_entry = &e;
                break;
            }
        }
    }
    if (!bin_entry) return false;

    const uint64_t total_u64 = static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny);
    const uint64_t elem_sz_u64 = (dtype == 'i') ? 2ULL : ((dtype == 'l' || dtype == 'f') ? 4ULL : 8ULL);
    if (total_u64 * elem_sz_u64 > kMaxInflateBytes) return false;

    std::vector<uint8_t> bin_bytes;
    if (!extract_entry(*bin_entry, bin_bytes)) return false;

    const size_t total = static_cast<size_t>(total_u64);
    const size_t elem_sz = static_cast<size_t>(elem_sz_u64);
    if (bin_bytes.size() < total * elem_sz) return false;

    std::vector<double> z_um(total);
    int nmp_cnt = 0;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    const double z_scale_um = cz_inc * 1e6;

    for (size_t i = 0; i < total; ++i) {
        double v_um = std::numeric_limits<double>::quiet_NaN();
        const uint8_t* ptr = bin_bytes.data() + i * elem_sz;
        if (dtype == 'i') {
            int16_t v16 = 0;
            std::memcpy(&v16, ptr, 2);
            if (v16 != -32768) v_um = static_cast<double>(v16) * z_scale_um;
        } else if (dtype == 'l') {
            int32_t v32 = 0;
            std::memcpy(&v32, ptr, 4);
            if (v32 != (-2147483647 - 1)) v_um = static_cast<double>(v32) * z_scale_um;
        } else if (dtype == 'f') {
            float vf = 0.0f;
            std::memcpy(&vf, ptr, 4);
            if (std::isfinite(vf)) v_um = static_cast<double>(vf) * z_scale_um;
        } else {
            double vd = 0.0;
            std::memcpy(&vd, ptr, 8);
            if (std::isfinite(vd)) v_um = vd * z_scale_um;
        }
        z_um[i] = v_um;
        if (!std::isfinite(v_um)) {
            ++nmp_cnt;
        } else {
            if (v_um < zmin) zmin = v_um;
            if (v_um > zmax) zmax = v_um;
        }
    }

    out.name = filename_of(filepath);
    out.filepath = filepath;
    out.synth_id.clear();
    out.format_magic = L"ISO 5436-2 X3P";
    out.studiable_type = (ny <= 1) ? 1 : 2;
    out.type_label = (ny <= 1) ? L"Profile (2D)" : L"Surface (3D)";
    out.nx = nx;
    out.ny = ny;
    out.dx_um = dx_m * 1e6;
    out.dy_um = dy_m * 1e6;
    out.z_um = std::move(z_um);
    out.nmp_initial = nmp_cnt;
    out.binary_header_verified = true;
    out.has_raw_z_bounds = false;
    if (std::isfinite(zmin)) {
        out.raw_z_min_um = zmin;
        out.raw_z_max_um = zmax;
        out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
        out.has_raw_z_bounds = true;
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return true;
}

} // namespace detail

inline bool load_x3p_native(const std::wstring& filepath, StudiableGrid& out) {
    try {
        StudiableGrid tmp;
        if (!detail::load_x3p_native_impl(filepath, tmp)) {
            out = StudiableGrid{};
            return false;
        }
        out = std::move(tmp);
        return true;
    } catch (...) {
        out = StudiableGrid{};
        return false;
    }
}

inline bool save_x3p_native(const std::wstring& filepath, const StudiableGrid& g) {
    if (g.empty()) return false;

    const double dx_m = (std::max)(g.dx_um, 1e-9) * 1e-6;
    const double dy_m = (std::max)(g.dy_um, 1e-9) * 1e-6;
    std::ostringstream xml_oss;
    xml_oss << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            << "<p:ISO5436_2 xmlns:p=\"http://www.opengps.eu/2007/ISO5436_2\">\n"
            << "  <Record1>\n"
            << "    <Revision>ISO5436 - 2000</Revision>\n"
            << "    <FeatureType>" << ((g.ny <= 1) ? "PRF" : "SUR") << "</FeatureType>\n"
            << "    <Axes>\n"
            << "      <CX><AxisType>I</AxisType><DataType>D</DataType><Increment>" << dx_m << "</Increment></CX>\n"
            << "      <CY><AxisType>I</AxisType><DataType>D</DataType><Increment>" << dy_m << "</Increment></CY>\n"
            << "      <CZ><AxisType>A</AxisType><DataType>D</DataType><Increment>1.0</Increment></CZ>\n"
            << "    </Axes>\n"
            << "  </Record1>\n"
            << "  <Record2>\n"
            << "    <Date>2026-01-01T00:00:00Z</Date>\n"
            << "    <Creator>MountainsLab Portable</Creator>\n"
            << "    <Instrument><Manufacturer>MountainsLab</Manufacturer><Model>C++ Native</Model><Serial>0</Serial><Version>11</Version></Instrument>\n"
            << "  </Record2>\n"
            << "  <Record3>\n"
            << "    <MatrixDimension><SizeX>" << g.nx << "</SizeX><SizeY>" << g.ny << "</SizeY><SizeZ>1</SizeZ></MatrixDimension>\n"
            << "    <DataLink><BinaryDataPoint>bindata/data.bin</BinaryDataPoint></DataLink>\n"
            << "  </Record3>\n"
            << "</p:ISO5436_2>\n";

    const std::string xml_str = xml_oss.str();
    std::vector<uint8_t> xml_bytes(xml_str.begin(), xml_str.end());
    std::vector<uint8_t> bin_bytes(g.z_um.size() * 8ULL);
    for (size_t i = 0; i < g.z_um.size(); ++i) {
        const double zm = std::isfinite(g.z_um[i]) ? (g.z_um[i] * 1e-6) : std::numeric_limits<double>::quiet_NaN();
        std::memcpy(bin_bytes.data() + i * 8ULL, &zm, 8);
    }

    std::vector<uint8_t> zip;
    auto push_u16 = [&](uint16_t v) {
        zip.push_back(static_cast<uint8_t>(v & 0xFFu));
        zip.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
    };
    auto push_u32 = [&](uint32_t v) {
        zip.push_back(static_cast<uint8_t>(v & 0xFFu));
        zip.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
        zip.push_back(static_cast<uint8_t>((v >> 16) & 0xFFu));
        zip.push_back(static_cast<uint8_t>((v >> 24) & 0xFFu));
    };

    struct CentralRec {
        std::string name;
        uint32_t crc = 0;
        uint32_t sz = 0;
        uint32_t off = 0;
    };
    std::vector<CentralRec> cd_recs;

    auto write_local = [&](const std::string& name, const std::vector<uint8_t>& data) {
        CentralRec cr;
        cr.name = name;
        cr.crc = detail::zip_crc32(data.data(), data.size());
        cr.sz = static_cast<uint32_t>(data.size());
        cr.off = static_cast<uint32_t>(zip.size());
        cd_recs.push_back(cr);

        push_u32(0x04034b50u);
        push_u16(20u);
        push_u16(0u);
        push_u16(0u); // Store
        push_u16(0u);
        push_u16(0u);
        push_u32(cr.crc);
        push_u32(cr.sz);
        push_u32(cr.sz);
        push_u16(static_cast<uint16_t>(name.size()));
        push_u16(0u);
        zip.insert(zip.end(), name.begin(), name.end());
        zip.insert(zip.end(), data.begin(), data.end());
    };

    write_local("main.xml", xml_bytes);
    write_local("bindata/data.bin", bin_bytes);

    const uint32_t cd_off = static_cast<uint32_t>(zip.size());
    for (const auto& cr : cd_recs) {
        push_u32(0x02014b50u);
        push_u16(20u);
        push_u16(20u);
        push_u16(0u);
        push_u16(0u);
        push_u16(0u);
        push_u16(0u);
        push_u32(cr.crc);
        push_u32(cr.sz);
        push_u32(cr.sz);
        push_u16(static_cast<uint16_t>(cr.name.size()));
        push_u16(0u);
        push_u16(0u);
        push_u16(0u);
        push_u16(0u);
        push_u32(0u);
        push_u32(cr.off);
        zip.insert(zip.end(), cr.name.begin(), cr.name.end());
    }
    const uint32_t cd_sz = static_cast<uint32_t>(zip.size()) - cd_off;

    push_u32(0x06054b50u);
    push_u16(0u);
    push_u16(0u);
    push_u16(static_cast<uint16_t>(cd_recs.size()));
    push_u16(static_cast<uint16_t>(cd_recs.size()));
    push_u32(cd_sz);
    push_u32(cd_off);
    push_u16(0u);

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;
    const size_t nw = fwrite(zip.data(), 1, zip.size(), fp);
    fclose(fp);
    return nw == zip.size();
}

namespace detail {

inline bool load_nid_native_impl(const std::wstring& filepath, StudiableGrid& out) {
    auto t0 = std::chrono::high_resolution_clock::now();
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 file_sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (file_sz < 16 || file_sz > 256LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    std::vector<uint8_t> bytes(static_cast<size_t>(file_sz));
    const size_t nr = fread(bytes.data(), 1, bytes.size(), fp);
    fclose(fp);
    bytes.resize(nr);
    if (bytes.size() < 16) return false;

    size_t marker_pos = std::string::npos;
    for (size_t i = 0; i + 1 < bytes.size(); ++i) {
        if (bytes[i] == static_cast<uint8_t>('#') && bytes[i + 1] == static_cast<uint8_t>('!')) {
            if (i == 0 || bytes[i - 1] == static_cast<uint8_t>('\n') || bytes[i - 1] == static_cast<uint8_t>('\r')) {
                marker_pos = i;
                break;
            }
        }
    }
    if (marker_pos == std::string::npos || marker_pos < 8) return false;
    const size_t bin_off = marker_pos + 2ULL;

    std::string raw_hdr(reinterpret_cast<const char*>(bytes.data()), marker_pos);
    std::string hdr_utf8;
    if (!decode_text_buffer_strict(raw_hdr, hdr_utf8)) return false;

    struct NidFrameMeta {
        std::string section;
        int64_t nx = 0;
        int64_t ny = 1;
        bool has_points = false;
        bool has_lines = false;
        int save_bits = 16;
        bool is_unsigned = false;
        bool is_float = false;
        bool bottom_to_top = false;
        double dim0_range = 0.0;
        double dim1_range = 0.0;
        double dim2_range = 0.0;
        double dim2_min = 0.0;
        bool has_dim2_range = false;
        double x_unit_um = 1e6;
        double y_unit_um = 1e6;
        double z_unit_um = 1e6;
        std::string dim2_name;
    };

    std::vector<NidFrameMeta> frames;
    NidFrameMeta cur;
    bool in_section = false;
    auto flush_section = [&]() {
        if (in_section && cur.has_points) {
            frames.push_back(cur);
        }
    };

    std::istringstream iss(hdr_utf8);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string t = trim_ascii(line);
        if (t.empty() || t[0] == ';' || t[0] == '#') continue;
        if (t.front() == '[' && t.back() == ']' && t.size() >= 3) {
            flush_section();
            cur = NidFrameMeta{};
            cur.section = t.substr(1, t.size() - 2);
            in_section = true;
            continue;
        }
        const size_t eq = t.find('=');
        if (eq == std::string::npos) continue;
        if (!in_section) in_section = true;
        const std::string key = ascii_lower(trim_ascii(t.substr(0, eq)));
        const std::string val = trim_ascii(t.substr(eq + 1));
        const std::string low_val = ascii_lower(val);

        if (key == "points" || key == "dim0points" || key == "numpoints") {
            if (!parse_strict_i64(val, cur.nx)) return false;
            cur.has_points = true;
        } else if (key == "lines" || key == "dim1lines" || key == "numprofiles") {
            if (!parse_strict_i64(val, cur.ny)) return false;
            cur.has_lines = true;
        } else if (key == "savebits") {
            int64_t b = 0;
            if (!parse_strict_i64(val, b)) return false;
            cur.save_bits = static_cast<int>(b);
        } else if (key == "savesign") {
            if (low_val == "unsigned") cur.is_unsigned = true;
            else if (low_val == "float") cur.is_float = true;
        } else if (key == "savemode") {
            if (low_val == "float" || low_val == "real") cur.is_float = true;
        } else if (key == "saveorder") {
            if (low_val == "bottomtotop") cur.bottom_to_top = true;
        } else if (key == "dim0range") {
            const double v = std::strtod(val.c_str(), nullptr);
            if (std::isfinite(v) && v > 0.0) cur.dim0_range = v;
        } else if (key == "dim1range") {
            const double v = std::strtod(val.c_str(), nullptr);
            if (std::isfinite(v) && v > 0.0) cur.dim1_range = v;
        } else if (key == "dim2range") {
            const double v = std::strtod(val.c_str(), nullptr);
            if (std::isfinite(v) && v > 0.0) {
                cur.dim2_range = v;
                cur.has_dim2_range = true;
            }
        } else if (key == "dim2min") {
            const double v = std::strtod(val.c_str(), nullptr);
            if (std::isfinite(v)) cur.dim2_min = v;
        } else if (key == "dim0unit") {
            cur.x_unit_um = unit_to_um_factor(val.c_str());
        } else if (key == "dim1unit") {
            cur.y_unit_um = unit_to_um_factor(val.c_str());
        } else if (key == "dim2unit") {
            cur.z_unit_um = unit_to_um_factor(val.c_str());
        } else if (key == "dim2name") {
            cur.dim2_name = low_val;
        }
    }
    flush_section();

    if (frames.empty()) return false;

    size_t chosen_idx = 0;
    bool found_topo = false;
    for (size_t i = 0; i < frames.size(); ++i) {
        const std::string& nm = frames[i].dim2_name;
        if (nm.find("z") != std::string::npos ||
            nm.find("topo") != std::string::npos ||
            nm.find("height") != std::string::npos) {
            chosen_idx = i;
            found_topo = true;
            break;
        }
    }
    (void)found_topo;

    uint64_t frame_byte_off = 0;
    for (size_t i = 0; i < chosen_idx; ++i) {
        const auto& fm = frames[i];
        if (!validate_grid_dims_i64(fm.nx, fm.ny)) return false;
        if (fm.save_bits != 16 && fm.save_bits != 32) return false;
        const uint64_t fbytes = static_cast<uint64_t>(fm.nx) * static_cast<uint64_t>(fm.ny) *
                                static_cast<uint64_t>(fm.save_bits / 8);
        if (fbytes > kMaxInflateBytes || frame_byte_off > kMaxInflateBytes * 4ULL) return false;
        frame_byte_off += fbytes;
    }

    const NidFrameMeta& f = frames[chosen_idx];
    if (!validate_grid_dims_i64(f.nx, f.ny)) return false;
    if (f.save_bits != 16 && f.save_bits != 32) return false;
    if (f.is_float && f.save_bits != 32) return false;

    const int nx = static_cast<int>(f.nx);
    const int ny = static_cast<int>(f.ny);
    const size_t pt_bytes = (f.save_bits == 16) ? 2ULL : 4ULL;
    const uint64_t total_u64 = static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny);
    const uint64_t payload_bytes_u64 = total_u64 * static_cast<uint64_t>(pt_bytes);
    if (payload_bytes_u64 > kMaxInflateBytes) return false;
    if (bin_off + frame_byte_off > bytes.size()) return false;
    if (bytes.size() - (bin_off + frame_byte_off) < payload_bytes_u64) return false;

    const uint8_t* raw_ptr = bytes.data() + bin_off + static_cast<size_t>(frame_byte_off);
    const size_t total = static_cast<size_t>(total_u64);
    std::vector<double> z_um(total);
    int nmp_cnt = 0;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();

    for (int y = 0; y < ny; ++y) {
        const int dst_y = f.bottom_to_top ? (ny - 1 - y) : y;
        for (int x = 0; x < nx; ++x) {
            const size_t src_i = static_cast<size_t>(y) * nx + x;
            const size_t dst_i = static_cast<size_t>(dst_y) * nx + x;
            const uint8_t* p = raw_ptr + src_i * pt_bytes;
            double zv = std::numeric_limits<double>::quiet_NaN();
            if (f.is_float) {
                float vf = 0.0f;
                std::memcpy(&vf, p, 4);
                if (std::isfinite(vf)) zv = static_cast<double>(vf) * f.z_unit_um;
            } else if (f.save_bits == 16) {
                if (f.is_unsigned) {
                    uint16_t u16 = 0;
                    std::memcpy(&u16, p, 2);
                    const double phys = f.has_dim2_range
                        ? (f.dim2_min + (static_cast<double>(u16) / 65535.0) * f.dim2_range)
                        : static_cast<double>(u16);
                    zv = phys * f.z_unit_um;
                } else {
                    int16_t v16 = 0;
                    std::memcpy(&v16, p, 2);
                    if (v16 != -32768) {
                        const double phys = f.has_dim2_range
                            ? (f.dim2_min + ((static_cast<double>(v16) + 32768.0) / 65536.0) * f.dim2_range)
                            : static_cast<double>(v16);
                        zv = phys * f.z_unit_um;
                    }
                }
            } else {
                if (f.is_unsigned) {
                    uint32_t u32 = 0;
                    std::memcpy(&u32, p, 4);
                    const double phys = f.has_dim2_range
                        ? (f.dim2_min + (static_cast<double>(u32) / 4294967295.0) * f.dim2_range)
                        : static_cast<double>(u32);
                    zv = phys * f.z_unit_um;
                } else {
                    int32_t v32 = 0;
                    std::memcpy(&v32, p, 4);
                    if (v32 != (-2147483647 - 1)) {
                        const double phys = f.has_dim2_range
                            ? (f.dim2_min + ((static_cast<double>(v32) + 2147483648.0) / 4294967296.0) * f.dim2_range)
                            : static_cast<double>(v32);
                        zv = phys * f.z_unit_um;
                    }
                }
            }
            z_um[dst_i] = zv;
            if (!std::isfinite(zv)) {
                ++nmp_cnt;
            } else {
                if (zv < zmin) zmin = zv;
                if (zv > zmax) zmax = zv;
            }
        }
    }

    const double dx_um = (f.dim0_range > 0.0)
        ? ((nx > 1) ? ((f.dim0_range * f.x_unit_um) / static_cast<double>(nx - 1))
                    : (f.dim0_range * f.x_unit_um))
        : 1.0;
    const double dy_um = (f.dim1_range > 0.0)
        ? ((ny > 1) ? ((f.dim1_range * f.y_unit_um) / static_cast<double>(ny - 1))
                    : (f.dim1_range * f.y_unit_um))
        : dx_um;

    out.name = filename_of(filepath);
    out.filepath = filepath;
    out.synth_id.clear();
    out.format_magic = L"Nanosurf NID";
    out.studiable_type = (ny <= 1) ? 1 : 2;
    out.type_label = (ny <= 1) ? L"Profile (2D)" : L"Surface (3D)";
    out.nx = nx;
    out.ny = ny;
    out.dx_um = (std::isfinite(dx_um) && dx_um > 0.0) ? dx_um : 1.0;
    out.dy_um = (std::isfinite(dy_um) && dy_um > 0.0) ? dy_um : out.dx_um;
    out.z_um = std::move(z_um);
    out.nmp_initial = nmp_cnt;
    out.binary_header_verified = true;
    out.has_raw_z_bounds = false;
    if (std::isfinite(zmin)) {
        out.raw_z_min_um = zmin;
        out.raw_z_max_um = zmax;
        out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
        out.has_raw_z_bounds = true;
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return true;
}

} // namespace detail

inline bool load_nid_native(const std::wstring& filepath, StudiableGrid& out) {
    try {
        StudiableGrid tmp;
        if (!detail::load_nid_native_impl(filepath, tmp)) {
            out = StudiableGrid{};
            return false;
        }
        out = std::move(tmp);
        return true;
    } catch (...) {
        out = StudiableGrid{};
        return false;
    }
}

namespace detail {

inline bool force_curve_to_grid(
    const std::wstring& filepath,
    const std::wstring& name,
    const std::wstring& magic,
    int stype,
    bool binary_verified,
    std::chrono::high_resolution_clock::time_point t0,
    StudiableGrid& out
) {
    m11::spip::ForceCurveData fc;
    if (!m11::spip::LoadForceCurveFile(filepath, m11::spip::ForceCurveConfig{}, fc) || fc.app_z_nm.size() < 4) {
        return false;
    }
    const int out_nx = static_cast<int>(fc.app_z_nm.size());
    if (!validate_grid_dims(out_nx, 1)) return false;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    double xmin_nm = fc.app_z_nm.front(), xmax_nm = fc.app_z_nm.front();
    for (double xz : fc.app_z_nm) {
        if (xz < xmin_nm) xmin_nm = xz;
        if (xz > xmax_nm) xmax_nm = xz;
    }
    for (double fv : fc.app_f_nn) {
        if (std::isfinite(fv)) {
            if (fv < zmin) zmin = fv;
            if (fv > zmax) zmax = fv;
        }
    }
    out = StudiableGrid{};
    out.name = name;
    out.filepath = filepath;
    out.format_magic = magic;
    out.studiable_type = stype;
    out.type_label = L"Force Curve (1D)";
    out.nx = out_nx;
    out.ny = 1;
    const double span_um = (std::max)(1e-3, (xmax_nm - xmin_nm) * 1e-3);
    out.dx_um = span_um / static_cast<double>((std::max)(1, out_nx - 1));
    out.dy_um = out.dx_um;
    out.z_um = std::move(fc.app_f_nn);
    out.nmp_initial = 0;
    out.binary_header_verified = binary_verified;
    if (std::isfinite(zmin)) {
        out.raw_z_min_um = zmin;
        out.raw_z_max_um = zmax;
        out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
        out.has_raw_z_bounds = true;
    }
    auto t1 = std::chrono::high_resolution_clock::now();
    out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return true;
}

inline std::wstring decode_sur_text_field(const char* raw, size_t maxLen) {
    if (!raw || maxLen == 0) return L"";
    size_t n = 0;
    while (n < maxLen && raw[n] != '\0') ++n;
    while (n > 0 && (raw[n - 1] == ' ' || raw[n - 1] == '\r' || raw[n - 1] == '\n')) --n;
    if (n == 0) return L"";

    std::wstring w;
    int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw, static_cast<int>(n), nullptr, 0);
    if (wlen > 0) {
        w.resize(static_cast<size_t>(wlen));
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, raw, static_cast<int>(n), &w[0], wlen);
    } else {
        // Vintage DOS-era .sur headers encode French/European accents in OEM CP850
        // (e.g. 0x82='é', 0x8A='è', 0x85='à', 0x87='ç', 0x93='ô', 0x81='ü', 0x90='É').
        bool has_cp850_accent = false;
        bool has_cp1252_hi_latin = false;
        for (size_t i = 0; i < n; ++i) {
            const unsigned char b = static_cast<unsigned char>(raw[i]);
            if (b >= 0xC0u || b == 0xB0u || b == 0xB5u) {
                has_cp1252_hi_latin = true;
            } else if ((b >= 0x80u && b <= 0x95u) || (b >= 0x98u && b <= 0xA5u)) {
                has_cp850_accent = true;
            } else if (b == 0x96u || b == 0x97u) {
                const bool prev_alpha = (i > 0) && std::isalpha(static_cast<unsigned char>(raw[i - 1]));
                const bool next_alpha = (i + 1 < n) && std::isalpha(static_cast<unsigned char>(raw[i + 1]));
                if (prev_alpha || next_alpha) has_cp850_accent = true;
            }
        }
        if (has_cp850_accent && !has_cp1252_hi_latin) {
            static constexpr wchar_t kCp850Accents[38] = {
                L'\u00C7', L'\u00FC', L'\u00E9', L'\u00E2', L'\u00E4', L'\u00E0', L'\u00E5', L'\u00E7', // 80..87
                L'\u00EA', L'\u00EB', L'\u00E8', L'\u00EF', L'\u00EE', L'\u00EC', L'\u00C4', L'\u00C5', // 88..8F
                L'\u00C9', L'\u00E6', L'\u00C6', L'\u00F4', L'\u00F6', L'\u00F2', L'\u00FB', L'\u00F9', // 90..97
                L'\u00FF', L'\u00D6', L'\u00DC', L'\u00F8', L'\u00A3', L'\u00D8', L'\u00D7', L'\u0192', // 98..9F
                L'\u00E1', L'\u00ED', L'\u00F3', L'\u00FA', L'\u00F1', L'\u00D1'                          // A0..A5
            };
            wlen = MultiByteToWideChar(850, 0, raw, static_cast<int>(n), nullptr, 0);
            if (wlen > 0) {
                w.resize(static_cast<size_t>(wlen));
                MultiByteToWideChar(850, 0, raw, static_cast<int>(n), &w[0], wlen);
            } else {
                w.reserve(n);
                for (size_t i = 0; i < n; ++i) {
                    const unsigned char b = static_cast<unsigned char>(raw[i]);
                    if (b < 0x80u) w.push_back(static_cast<wchar_t>(b));
                    else if (b <= 0xA5u) w.push_back(kCp850Accents[b - 0x80u]);
                    else w.push_back(static_cast<wchar_t>(b));
                }
            }
        } else {
            wlen = MultiByteToWideChar(1252, 0, raw, static_cast<int>(n), nullptr, 0);
            if (wlen > 0) {
                w.resize(static_cast<size_t>(wlen));
                MultiByteToWideChar(1252, 0, raw, static_cast<int>(n), &w[0], wlen);
            } else {
                w.reserve(n);
                for (size_t i = 0; i < n; ++i) w.push_back(static_cast<unsigned char>(raw[i]));
            }
        }
    }

    auto is_trim = [](wchar_t ch) -> bool {
        return ch == L'*' || ch == L' ' || ch == L'\t' || ch == L'\r' || ch == L'\n';
    };
    size_t a = 0;
    while (a < w.size() && is_trim(w[a])) ++a;
    size_t b = w.size();
    while (b > a && is_trim(w[b - 1])) --b;
    return w.substr(a, b - a);
}

inline bool load_sur_or_pro_from_memory(
    const uint8_t* raw_data,
    size_t raw_size,
    const std::wstring& filepath,
    StudiableGrid& out
) {
    auto t0 = std::chrono::high_resolution_clock::now();
    out.has_raw_z_bounds = false;
    out.raw_z_min_um = 0.0;
    out.raw_z_max_um = 0.0;
    out.raw_z_span_um = 0.0;
    out.binary_header_verified = false;
    std::wstring fn = filename_of(filepath);

    if (!raw_data || raw_size < 512ULL || raw_size > 512ULL * 1024ULL * 1024ULL) return false;

    const uint8_t* hdr = raw_data;
    char magic_raw[13] = {0};
    std::memcpy(magic_raw, hdr, 12);
    std::string magic_s(magic_raw);
    while (!magic_s.empty() && (magic_s.back() == ' ' || magic_s.back() == '\0')) magic_s.pop_back();

    std::wstring decoded_name = decode_sur_text_field(reinterpret_cast<const char*>(hdr + 20), 30);
    if (decoded_name.empty()) {
        size_t dot = fn.find_last_of(L'.');
        decoded_name = (dot == std::wstring::npos) ? fn : fn.substr(0, dot);
    }

    uint16_t stype_hdr = 2;
    int16_t spec_points = 0, bits = 16, inverted = 0;
    int32_t zmin_raw = 0, zmax_raw = 0, nx_hdr = 0, ny_hdr = 0;
    float dx_raw = 1.0f, dy_raw = 1.0f, dz_raw = 1.0f, z_off_raw = 0.0f;
    uint16_t comment_sz = 0, private_sz = 0;

    std::memcpy(&stype_hdr, hdr + 18, 2);
    std::memcpy(&spec_points, hdr + 86, 2);
    std::memcpy(&bits, hdr + 98, 2);
    std::memcpy(&zmin_raw, hdr + 100, 4);
    std::memcpy(&zmax_raw, hdr + 104, 4);
    std::memcpy(&nx_hdr, hdr + 108, 4);
    std::memcpy(&ny_hdr, hdr + 112, 4);
    std::memcpy(&dx_raw, hdr + 120, 4);
    std::memcpy(&dy_raw, hdr + 124, 4);
    std::memcpy(&dz_raw, hdr + 128, 4);
    std::memcpy(&inverted, hdr + 290, 2);
    std::memcpy(&comment_sz, hdr + 334, 2);
    std::memcpy(&private_sz, hdr + 336, 2);
    std::memcpy(&z_off_raw, hdr + 474, 4);

    char dx_unit[17] = {0}, dy_unit[17] = {0}, dz_unit[17] = {0};
    std::memcpy(dx_unit, hdr + 180, 16);
    std::memcpy(dy_unit, hdr + 196, 16);
    std::memcpy(dz_unit, hdr + 212, 16);

    const size_t payload_off = 512ULL + static_cast<size_t>(comment_sz) + static_cast<size_t>(private_sz);
    if (payload_off > raw_size) return false;
    if (comment_sz > 0 && 512ULL + static_cast<size_t>(comment_sz) <= raw_size) {
        (void)decode_sur_text_field(reinterpret_cast<const char*>(hdr + 512), comment_sz);
    }

    auto is_blank_unit = [](const char* u) -> bool {
        for (int i = 0; i < 16 && u[i] != '\0'; ++i) {
            if (u[i] != ' ') return false;
        }
        return true;
    };

    if (stype_hdr == 14 || stype_hdr == 15 || stype_hdr == 35 || stype_hdr == 36) {
        return force_curve_to_grid(
            filepath, decoded_name, utf8_to_wide(magic_s),
            static_cast<int>(stype_hdr), true, t0, out
        );
    }

    if (stype_hdr == 26 || stype_hdr == 37) {
        m11::stage22::ForceVolumeConfig fv_cfg;
        fv_cfg.source_path = filepath;
        auto fv = m11::stage22::LoadAndAnalyzeForceVolume(L"", fv_cfg);
        if (!fv.valid || !validate_grid_dims(fv.nx, fv.ny)) return false;
        out = StudiableGrid{};
        out.name = decoded_name;
        out.filepath = filepath;
        out.format_magic = utf8_to_wide(magic_s);
        out.studiable_type = static_cast<int>(stype_hdr);
        out.type_label = L"Force Volume (SPM)";
        out.nx = fv.nx;
        out.ny = fv.ny;
        out.dx_um = fv.dx_um;
        out.dy_um = fv.dy_um;
        out.z_um.resize(fv.topo_nm.size());
        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (size_t i = 0; i < fv.topo_nm.size(); ++i) {
            const double v = fv.topo_nm[i] * 1e-3;
            out.z_um[i] = v;
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
            }
        }
        out.binary_header_verified = true;
        if (std::isfinite(zmin)) {
            out.raw_z_min_um = zmin;
            out.raw_z_max_um = zmax;
            out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
            out.has_raw_z_bounds = true;
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        return true;
    }

    if (stype_hdr == 40) {
        m11::stage22::TomographyConfig tc_cfg;
        tc_cfg.source_path = filepath;
        auto tomo = m11::stage22::LoadAndSliceTomographyCube(L"", tc_cfg);
        if (!tomo.valid || !validate_grid_dims(tomo.nx, tomo.ny)) return false;
        out = StudiableGrid{};
        out.name = decoded_name;
        out.filepath = filepath;
        out.format_magic = utf8_to_wide(magic_s);
        out.studiable_type = 40;
        out.type_label = L"Tomography Volume (3D)";
        out.nx = tomo.nx;
        out.ny = tomo.ny;
        out.dx_um = tomo.dx_um;
        out.dy_um = tomo.dy_um;
        out.z_um.resize(tomo.slice_xy.size());
        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (size_t i = 0; i < tomo.slice_xy.size(); ++i) {
            const double v = static_cast<double>(tomo.slice_xy[i]);
            out.z_um[i] = v;
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
            }
        }
        out.binary_header_verified = true;
        if (std::isfinite(zmin)) {
            out.raw_z_min_um = zmin;
            out.raw_z_max_um = zmax;
            out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
            out.has_raw_z_bounds = true;
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        return true;
    }

    if (stype_hdr == 17) {
        std::vector<uint8_t> c_decomp;
        bool inflated = false;
        size_t found_zlib_hdr_off = 0;
        if (raw_size >= payload_off + 14ULL) {
            const size_t scan_end = (std::min)(raw_size - 14ULL, payload_off + 512ULL);
            for (size_t off = payload_off; off <= scan_end; ++off) {
                const uint8_t cmf = raw_data[off + 8ULL];
                const uint8_t flg = raw_data[off + 9ULL];
                if ((cmf & 0x0Fu) != 8u || (((static_cast<uint16_t>(cmf) << 8) | flg) % 31u) != 0u) {
                    continue;
                }
                const uint32_t uncomp_sz = read_u32_le(raw_data + off);
                const uint32_t comp_sz = read_u32_le(raw_data + off + 4ULL);
                if (uncomp_sz < 32u || uncomp_sz > 64u * 1024u * 1024u || (uncomp_sz % 16u) != 0u) continue;
                if (comp_sz < 6u || off + 8ULL + static_cast<size_t>(comp_sz) > raw_size) continue;
                const size_t hdr_skip = (flg & 0x20u) ? 6ULL : 2ULL;
                if (comp_sz <= hdr_skip) continue;
                if (inflate_raw(raw_data + off + 8ULL + hdr_skip,
                                static_cast<size_t>(comp_sz) - hdr_skip,
                                static_cast<size_t>(uncomp_sz), c_decomp) &&
                    c_decomp.size() >= 32ULL && (c_decomp.size() % 16ULL) == 0ULL) {
                    inflated = true;
                    found_zlib_hdr_off = off;
                    break;
                }
            }
        }
        if (!inflated) return false;

        struct XZPt { double x; double z; };
        const size_t raw_cnt = c_decomp.size() / 16ULL;
        std::vector<XZPt> raw_pts(raw_cnt);
        double glob_xmin = std::numeric_limits<double>::infinity();
        double glob_xmax = -std::numeric_limits<double>::infinity();
        double glob_zmin = std::numeric_limits<double>::infinity();
        double glob_zmax = -std::numeric_limits<double>::infinity();
        size_t fin_cnt = 0;
        for (size_t i = 0; i < raw_cnt; ++i) {
            double px = 0.0, pz = 0.0;
            std::memcpy(&px, c_decomp.data() + i * 16ULL, 8);
            std::memcpy(&pz, c_decomp.data() + i * 16ULL + 8ULL, 8);
            raw_pts[i] = {px, pz};
            if (std::isfinite(px) && std::isfinite(pz)) {
                ++fin_cnt;
                if (px < glob_xmin) glob_xmin = px;
                if (px > glob_xmax) glob_xmax = px;
                if (pz < glob_zmin) glob_zmin = pz;
                if (pz > glob_zmax) glob_zmax = pz;
            }
        }
        if (fin_cnt < 2) return false;
        const double total_x_span = glob_xmax - glob_xmin;
        const double total_z_span = (std::max)(glob_zmax - glob_zmin, 1e-12);
        if (!std::isfinite(total_x_span) || total_x_span <= 1e-12) return false;

        // Try reading explicit section descriptor table (start, count) right before zlib block
        std::vector<std::vector<XZPt>> chains;
        bool parsed_sections = false;
        if (nx_hdr >= 1 && nx_hdr <= 128 && found_zlib_hdr_off >= payload_off + static_cast<size_t>(nx_hdr) * 8ULL) {
            const size_t table_bytes = static_cast<size_t>(nx_hdr) * 8ULL;
            const size_t cand_offs[2] = {
                (found_zlib_hdr_off >= payload_off + table_bytes + 4ULL) ? (found_zlib_hdr_off - table_bytes - 4ULL) : 0ULL,
                found_zlib_hdr_off - table_bytes
            };
            for (size_t toff : cand_offs) {
                if (toff < payload_off || toff + table_bytes > found_zlib_hdr_off) continue;
                uint64_t sum_c = 0;
                bool ok_sec = true;
                std::vector<std::pair<size_t, size_t>> secs;
                secs.reserve(static_cast<size_t>(nx_hdr));
                for (int s = 0; s < nx_hdr; ++s) {
                    int32_t st_i = 0, cnt_i = 0;
                    std::memcpy(&st_i, raw_data + toff + static_cast<size_t>(s) * 8ULL, 4);
                    std::memcpy(&cnt_i, raw_data + toff + static_cast<size_t>(s) * 8ULL + 4ULL, 4);
                    if (st_i < 0 || cnt_i < 2 || static_cast<uint64_t>(st_i) + static_cast<uint64_t>(cnt_i) > raw_cnt) {
                        ok_sec = false;
                        break;
                    }
                    secs.push_back({static_cast<size_t>(st_i), static_cast<size_t>(cnt_i)});
                    sum_c += static_cast<uint64_t>(cnt_i);
                }
                if (ok_sec && sum_c == raw_cnt) {
                    for (const auto& sc : secs) {
                        std::vector<XZPt> seg;
                        seg.reserve(sc.second);
                        for (size_t k = 0; k < sc.second; ++k) {
                            const auto& pt = raw_pts[sc.first + k];
                            if (std::isfinite(pt.x) && std::isfinite(pt.z)) seg.push_back(pt);
                        }
                        if (seg.size() >= 2) chains.push_back(std::move(seg));
                    }
                    parsed_sections = !chains.empty();
                    break;
                }
            }
        }

        if (!parsed_sections) {
            std::vector<XZPt> cur_seg;
            for (size_t i = 0; i < raw_cnt; ++i) {
                const auto& pt = raw_pts[i];
                if (!std::isfinite(pt.x) || !std::isfinite(pt.z)) continue;
                if (!cur_seg.empty()) {
                    const double dx_step = std::abs(pt.x - cur_seg.back().x);
                    const double dz_step = std::abs(pt.z - cur_seg.back().z);
                    if (dx_step > total_x_span * 0.03 || dz_step > total_z_span * 0.15) {
                        if (cur_seg.size() >= 2) chains.push_back(std::move(cur_seg));
                        cur_seg.clear();
                    }
                }
                cur_seg.push_back(pt);
            }
            if (cur_seg.size() >= 2) chains.push_back(std::move(cur_seg));
        }

        // Split any U-turn inside a chain and orient each chain left-to-right (x ascending)
        struct MonoChain {
            std::vector<XZPt> pts;
            double xmin = 0.0, xmax = 0.0, mean_z = 0.0;
        };
        std::vector<MonoChain> mono;
        for (auto& seg : chains) {
            if (seg.size() < 2) continue;
            size_t seg_start = 0;
            int prev_dir = 0;
            auto emit_sub = [&](size_t a, size_t b) {
                if (b <= a + 1) return;
                MonoChain mc;
                mc.pts.assign(seg.begin() + static_cast<ptrdiff_t>(a), seg.begin() + static_cast<ptrdiff_t>(b));
                if (mc.pts.front().x > mc.pts.back().x) {
                    std::reverse(mc.pts.begin(), mc.pts.end());
                }
                std::stable_sort(mc.pts.begin(), mc.pts.end(), [](const XZPt& p, const XZPt& q) {
                    return p.x < q.x;
                });
                mc.xmin = mc.pts.front().x;
                mc.xmax = mc.pts.back().x;
                double zmin_c = mc.pts[0].z, zmax_c = mc.pts[0].z, zsum_c = 0.0;
                for (const auto& p : mc.pts) {
                    zsum_c += p.z;
                    if (p.z < zmin_c) zmin_c = p.z;
                    if (p.z > zmax_c) zmax_c = p.z;
                }
                mc.mean_z = zsum_c / static_cast<double>(mc.pts.size());
                const double xcov = mc.xmax - mc.xmin;
                const double zrng = zmax_c - zmin_c;
                if (xcov >= 0.05 * total_x_span || zrng <= 3.0 * (std::max)(xcov, 1e-12)) {
                    if (xcov > 1e-12) mono.push_back(std::move(mc));
                }
            };
            for (size_t k = 1; k < seg.size(); ++k) {
                const double dx_k = seg[k].x - seg[k - 1].x;
                const int d = (dx_k > 1e-12) ? 1 : ((dx_k < -1e-12) ? -1 : 0);
                if (d != 0) {
                    if (prev_dir != 0 && d != prev_dir && (k - seg_start) >= 4) {
                        emit_sub(seg_start, k);
                        seg_start = k - 1;
                    }
                    prev_dir = d;
                }
            }
            emit_sub(seg_start, seg.size());
        }

        std::vector<XZPt> pts;
        if (!mono.empty()) {
            // Greedily select top-surface non-overlapping chains (highest mean_z first)
            std::sort(mono.begin(), mono.end(), [](const MonoChain& a, const MonoChain& b) {
                return a.mean_z > b.mean_z;
            });
            std::vector<MonoChain> kept;
            for (const auto& mc : mono) {
                const double w = mc.xmax - mc.xmin;
                bool overlaps = false;
                for (const auto& kc : kept) {
                    const double ov = (std::min)(mc.xmax, kc.xmax) - (std::max)(mc.xmin, kc.xmin);
                    if (ov > 0.25 * w) {
                        overlaps = true;
                        break;
                    }
                }
                if (!overlaps) kept.push_back(mc);
            }
            std::sort(kept.begin(), kept.end(), [](const MonoChain& a, const MonoChain& b) {
                return a.xmin < b.xmin;
            });
            for (const auto& kc : kept) {
                for (const auto& pt : kc.pts) {
                    if (pts.empty() || pt.x >= pts.back().x) {
                        pts.push_back(pt);
                    }
                }
            }
        }
        if (pts.size() < 2) {
            pts.clear();
            for (const auto& pt : raw_pts) {
                if (std::isfinite(pt.x) && std::isfinite(pt.z)) pts.push_back(pt);
            }
            std::stable_sort(pts.begin(), pts.end(), [](const XZPt& a, const XZPt& b) {
                return a.x < b.x;
            });
        }

        const double x_min = pts.front().x;
        const double x_max = pts.back().x;
        const double x_span = x_max - x_min;
        if (!std::isfinite(x_span) || x_span <= 1e-12) return false;

        double fx_u = unit_to_um_factor(dx_unit);
        double fz_u = unit_to_um_factor(dz_unit);
        if (is_blank_unit(dx_unit) && x_span < 50.0) fx_u = 1000.0;
        if (is_blank_unit(dz_unit) && x_span < 50.0) fz_u = 1000.0;

        const int out_nx = (std::clamp)(static_cast<int>(pts.size()), 256, 2048);
        if (!validate_grid_dims(out_nx, 1)) return false;
        const double out_dx = (std::max)((x_span * fx_u) / static_cast<double>(out_nx - 1), 1e-9);
        std::vector<double> buf(static_cast<size_t>(out_nx));
        size_t j = 0;
        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (int i = 0; i < out_nx; ++i) {
            const double tx = x_min + (static_cast<double>(i) / static_cast<double>(out_nx - 1)) * x_span;
            while (j + 1 < pts.size() && pts[j + 1].x < tx) ++j;
            double zv = pts[j].z;
            if (j + 1 < pts.size()) {
                const double dx_seg = pts[j + 1].x - pts[j].x;
                if (dx_seg > 1e-15) {
                    const double t = (std::clamp)((tx - pts[j].x) / dx_seg, 0.0, 1.0);
                    zv = pts[j].z * (1.0 - t) + pts[j + 1].z * t;
                }
            }
            zv *= fz_u;
            if (!std::isfinite(zv)) zv = 0.0;
            buf[static_cast<size_t>(i)] = zv;
            if (zv < zmin) zmin = zv;
            if (zv > zmax) zmax = zv;
        }

        out.name = decoded_name;
        out.filepath = filepath;
        out.synth_id.clear();
        out.format_magic = utf8_to_wide(magic_s);
        out.studiable_type = 17;
        out.type_label = L"Parametric Contour (1D)";
        out.nx = out_nx;
        out.ny = 1;
        out.dx_um = out_dx;
        out.dy_um = out_dx;
        out.z_um = std::move(buf);
        out.nmp_initial = 0;
        out.binary_header_verified = true;
        if (std::isfinite(zmin)) {
            out.raw_z_min_um = zmin;
            out.raw_z_max_um = zmax;
            out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
            out.has_raw_z_bounds = true;
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        return true;
    }

    if (!validate_grid_dims(nx_hdr, ny_hdr) || (bits != 16 && bits != 32)) return false;

    const uint64_t total_pts_u64 = static_cast<uint64_t>(nx_hdr) * static_cast<uint64_t>(ny_hdr);
    const uint64_t pt_bytes_u64 = (bits == 16) ? 2ULL : 4ULL;
    const uint64_t expected_bytes_u64 = total_pts_u64 * pt_bytes_u64;
    if (expected_bytes_u64 == 0ULL || expected_bytes_u64 > kMaxInflateBytes) return false;

    const size_t total_pts = static_cast<size_t>(total_pts_u64);
    const size_t expected_bytes = static_cast<size_t>(expected_bytes_u64);

    const uint8_t* raw_ptr = nullptr;
    std::vector<uint8_t> decomp_buf;
    if (magic_s == "DSCOMPRESSED") {
        if (payload_off + 14ULL > raw_size) return false;
        const uint32_t uncomp_sz = read_u32_le(raw_data + payload_off + 4);
        const uint32_t comp_sz = read_u32_le(raw_data + payload_off + 8);
        if (uncomp_sz > kMaxInflateBytes) return false;
        const size_t z_off = payload_off + 12ULL;
        const size_t avail = raw_size - z_off;
        const size_t stream_len = (comp_sz > 0 && comp_sz <= avail) ? static_cast<size_t>(comp_sz) : avail;
        if (stream_len < 6) return false;
        const uint8_t cmf = raw_data[z_off];
        const uint8_t flg = raw_data[z_off + 1];
        if ((cmf & 0x0Fu) != 8u || (((static_cast<uint16_t>(cmf) << 8) | flg) % 31u) != 0u) return false;
        const size_t hdr_skip = (flg & 0x20u) ? 6ULL : 2ULL;
        if (stream_len <= hdr_skip) return false;
        if (!inflate_raw(raw_data + z_off + hdr_skip, stream_len - hdr_skip,
                         uncomp_sz > 0 ? static_cast<size_t>(uncomp_sz) : expected_bytes,
                         decomp_buf)) {
            return false;
        }
        if (decomp_buf.size() < expected_bytes) return false;
        raw_ptr = decomp_buf.data();
    } else {
        if (raw_size - payload_off < expected_bytes) return false;
        raw_ptr = raw_data + payload_off;
    }

    const double fx = unit_to_um_factor(dx_unit);
    const double fy = unit_to_um_factor(dy_unit);
    const double fz = unit_to_um_factor(dz_unit);
    const double dx = (dx_raw > 0.0f && std::isfinite(dx_raw)) ? static_cast<double>(dx_raw) * fx : 1.0;
    const double dy = (dy_raw > 0.0f && std::isfinite(dy_raw)) ? static_cast<double>(dy_raw) * fy : dx;
    const double dz_um = (dz_raw != 0.0f && std::isfinite(dz_raw)) ? static_cast<double>(dz_raw) * fz : 1.0;
    const double z_off_um = std::isfinite(z_off_raw) ? (static_cast<double>(z_off_raw) * fz) : 0.0;
    const int64_t sentinel = (bits == 16) ? -32768LL : -2147483648LL;

    std::vector<double> buf(total_pts);
    int nmp_cnt = 0;
    for (size_t i = 0; i < total_pts; ++i) {
        int64_t val = 0;
        if (bits == 16) {
            int16_t v16 = 0;
            std::memcpy(&v16, raw_ptr + i * 2ULL, 2);
            val = static_cast<int64_t>(v16);
        } else {
            int32_t v32 = 0;
            std::memcpy(&v32, raw_ptr + i * 4ULL, 4);
            val = static_cast<int64_t>(v32);
        }
        if ((spec_points == 1 && val < zmin_raw) || val <= sentinel + 1) {
            buf[i] = std::numeric_limits<double>::quiet_NaN();
            ++nmp_cnt;
        } else {
            double zv = static_cast<double>(val) * dz_um + z_off_um;
            if (inverted) zv = -zv;
            buf[i] = zv;
        }
    }

    if (zmax_raw >= zmin_raw && dz_raw != 0.0f && std::isfinite(dz_raw) && (zmax_raw != 0 || zmin_raw != 0)) {
        double zlo = static_cast<double>(zmin_raw) * dz_um + z_off_um;
        double zhi = static_cast<double>(zmax_raw) * dz_um + z_off_um;
        if (inverted) {
            const double inv_lo = -zhi;
            const double inv_hi = -zlo;
            zlo = inv_lo;
            zhi = inv_hi;
        }
        out.raw_z_min_um = zlo;
        out.raw_z_max_um = zhi;
        out.raw_z_span_um = (std::max)(0.0, zhi - zlo);
        out.has_raw_z_bounds = true;
    }

    out.name = decoded_name;
    out.filepath = filepath;
    out.synth_id.clear();
    out.format_magic = utf8_to_wide(magic_s);
    out.studiable_type = (ny_hdr <= 1) ? 1 : static_cast<int>(stype_hdr);
    out.type_label = (ny_hdr <= 1) ? L"Profile (2D)" : L"Surface (3D)";
    out.nx = nx_hdr;
    out.ny = ny_hdr;
    out.dx_um = dx;
    out.dy_um = dy;
    out.z_um = std::move(buf);
    out.nmp_initial = nmp_cnt;
    out.binary_header_verified = true;
    auto t1 = std::chrono::high_resolution_clock::now();
    out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return true;
}

inline bool load_sur_or_pro_native_impl(const std::wstring& filepath, StudiableGrid& out) {
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"rb") != 0 || !fp) return false;
    _fseeki64(fp, 0, SEEK_END);
    const __int64 file_sz = _ftelli64(fp);
    _fseeki64(fp, 0, SEEK_SET);
    if (file_sz < 512 || file_sz > 512LL * 1024LL * 1024LL) {
        fclose(fp);
        return false;
    }
    std::vector<uint8_t> bytes(static_cast<size_t>(file_sz));
    const size_t nr = fread(bytes.data(), 1, bytes.size(), fp);
    fclose(fp);
    if (nr < 512) return false;
    return load_sur_or_pro_from_memory(bytes.data(), bytes.size(), filepath, out);
}

} // namespace detail

inline std::wstring decode_sur_text_field(const char* raw, size_t maxLen) {
    return detail::decode_sur_text_field(raw, maxLen);
}

inline bool load_sur_or_pro_from_memory(
    const uint8_t* raw_data,
    size_t raw_size,
    const std::wstring& filepath,
    StudiableGrid& out
) {
    return detail::load_sur_or_pro_from_memory(raw_data, raw_size, filepath, out);
}

inline size_t purge_engine_caches() {
    return m11::stage22::PurgeStage22Caches();
}

inline bool load_file_native(const std::wstring& filepath, CppRefDll& /*cpp*/, StudiableGrid& out) {
    try {
        auto t0 = std::chrono::high_resolution_clock::now();
        std::wstring fn = filename_of(filepath);
        std::wstring ext;
        size_t dot = fn.find_last_of(L'.');
        if (dot != std::wstring::npos) {
            ext = fn.substr(dot);
            for (wchar_t& c : ext) c = static_cast<wchar_t>(std::towlower(c));
        }

        if (ext == L".csv" || ext == L".xyz" || ext == L".txt") {
            bool ok = load_ascii_file(filepath, out);
            if (!ok && (ext == L".csv" || ext == L".txt")) {
                ok = detail::force_curve_to_grid(filepath, fn, L"ASCII", 1, false, t0, out);
            }
            auto t1 = std::chrono::high_resolution_clock::now();
            if (ok) out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            return ok;
        }
        if (ext == L".sdf") {
            return load_sdf_native(filepath, out);
        }
        if (ext == L".x3p") {
            return load_x3p_native(filepath, out);
        }
        if (ext == L".nid") {
            return load_nid_native(filepath, out);
        }
        auto finalize_loaded_grid = [&](const std::wstring& name,
                                        const std::wstring& magic,
                                        const std::wstring& label,
                                        int nx_v, int ny_v,
                                        double dx_v, double dy_v,
                                        std::vector<double>&& z_v) -> bool {
            if (!detail::validate_grid_dims(nx_v, ny_v) ||
                z_v.size() < static_cast<size_t>(nx_v) * static_cast<size_t>(ny_v)) {
                out = StudiableGrid{};
                return false;
            }
            out = StudiableGrid{};
            out.name = name;
            out.filepath = filepath;
            out.format_magic = magic;
            out.studiable_type = (ny_v <= 1) ? 1 : 2;
            out.type_label = label;
            out.nx = nx_v;
            out.ny = ny_v;
            out.dx_um = dx_v;
            out.dy_um = dy_v;
            out.z_um = std::move(z_v);
            out.binary_header_verified = true;
            double zmin = std::numeric_limits<double>::infinity();
            double zmax = -std::numeric_limits<double>::infinity();
            for (double v : out.z_um) {
                if (!std::isfinite(v)) ++out.nmp_initial;
                else {
                    if (v < zmin) zmin = v;
                    if (v > zmax) zmax = v;
                }
            }
            if (std::isfinite(zmin)) {
                out.raw_z_min_um = zmin;
                out.raw_z_max_um = zmax;
                out.raw_z_span_um = (std::max)(0.0, zmax - zmin);
                out.has_raw_z_bounds = true;
            }
            auto t1 = std::chrono::high_resolution_clock::now();
            out.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            return true;
        };
        if (ext == L".mnt") {
            m11::extfmt::MntContainerPayload mnt;
            if (!m11::extfmt::LoadMntContainer(filepath, mnt) || !mnt.valid) {
                out = StudiableGrid{};
                return false;
            }
            if (mnt.has_embedded_sur) {
                StudiableGrid tmp;
                if (load_sur_or_pro_from_memory(mnt.embedded_sur_bytes.data(), mnt.embedded_sur_bytes.size(), filepath, tmp)) {
                    out = std::move(tmp);
                    return true;
                }
            }
            if (!mnt.preview_z_um.empty()) {
                const size_t dot = fn.find_last_of(L'.');
                const std::wstring stem = (dot == std::wstring::npos || dot == 0) ? fn : fn.substr(0, dot);
                return finalize_loaded_grid(
                    stem, L"MNT_OLE_PREVIEW", L"OLE Container Preview",
                    mnt.preview_nx, mnt.preview_ny, 1.0, 1.0, std::move(mnt.preview_z_um));
            }
            out = StudiableGrid{};
            return false;
        }
        if (ext == L".spm" || ext == L".vk4" || ext == L".opd" || ext == L".opdx") {
            m11::extfmt::ExternalSurfaceData ed;
            if (!m11::extfmt::LoadExternalInstrumentFile(filepath, ed) || !ed.valid) {
                out = StudiableGrid{};
                return false;
            }
            return finalize_loaded_grid(
                ed.name, ed.format_magic, ed.type_label,
                ed.nx, ed.ny, ed.dx_um, ed.dy_um, std::move(ed.z_um));
        }
        if (ext == L".stl" || ext == L".obj" || ext == L".ply") {
            m11::shellcad::TriMesh3D mesh;
            if (!m11::shellcad::LoadMesh3D(filepath, mesh)) {
                out = StudiableGrid{};
                return false;
            }
            StudiableGrid tmp;
            if (!m11::shellcad::RasterizeMeshToGrid(mesh, 256, 256, tmp.dx_um, tmp.dy_um, tmp.z_um)) {
                out = StudiableGrid{};
                return false;
            }
            tmp.name = fn;
            tmp.filepath = filepath;
            tmp.format_magic = mesh.format_label;
            tmp.studiable_type = 2;
            tmp.type_label = L"CAD Shell (3D)";
            tmp.nx = 256;
            tmp.ny = 256;
            tmp.binary_header_verified = true;
            tmp.nmp_initial = 0;
            double zmin = std::numeric_limits<double>::infinity();
            double zmax = -std::numeric_limits<double>::infinity();
            for (double v : tmp.z_um) {
                if (!std::isfinite(v)) ++tmp.nmp_initial;
                else {
                    if (v < zmin) zmin = v;
                    if (v > zmax) zmax = v;
                }
            }
            if (std::isfinite(zmin)) {
                tmp.raw_z_min_um = zmin;
                tmp.raw_z_max_um = zmax;
                tmp.raw_z_span_um = (std::max)(0.0, zmax - zmin);
                tmp.has_raw_z_bounds = true;
            }
            auto t1 = std::chrono::high_resolution_clock::now();
            tmp.load_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
            out = std::move(tmp);
            return true;
        }

        StudiableGrid tmp;
        if (!detail::load_sur_or_pro_native_impl(filepath, tmp)) {
            out = StudiableGrid{};
            return false;
        }
        out = std::move(tmp);
        return true;
    } catch (...) {
        out = StudiableGrid{};
        return false;
    }
}

inline bool save_sur_native(const std::wstring& filepath, const StudiableGrid& g) {
    if (g.empty()) return false;
    uint8_t hdr[512];
    std::memset(hdr, 0, sizeof(hdr));
    std::memcpy(hdr, "DIGITAL SURF", 12);
    uint16_t fmt = 0, nobj = 1, ver = 1, stype = (g.ny <= 1) ? 1 : 2;
    std::memcpy(hdr + 12, &fmt, 2);
    std::memcpy(hdr + 14, &nobj, 2);
    std::memcpy(hdr + 16, &ver, 2);
    std::memcpy(hdr + 18, &stype, 2);

    std::string nm = "* " + wide_to_utf8(g.name).substr(0, 24) + " *";
    std::memset(hdr + 20, ' ', 30);
    std::memcpy(hdr + 20, nm.data(), (std::min<size_t>)(nm.size(), 30));
    std::memset(hdr + 50, ' ', 30);
    const char* op = "Mountains11 C++ Native";
    std::memcpy(hdr + 50, op, std::strlen(op));

    int has_nmp = 0;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : g.z_um) {
        if (!std::isfinite(v)) has_nmp = 1;
        else {
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (!std::isfinite(zmin)) { zmin = 0.0; zmax = 1.0; }

    int16_t bsize = 1, acq = 0, track = 0, spec = static_cast<int16_t>(has_nmp), abs_f = 0;
    std::memcpy(hdr + 80, &bsize, 2);
    std::memcpy(hdr + 82, &acq, 2);
    std::memcpy(hdr + 84, &track, 2);
    std::memcpy(hdr + 86, &spec, 2);
    std::memcpy(hdr + 88, &abs_f, 2);
    int16_t bits = 32;
    std::memcpy(hdr + 98, &bits, 2);

    double span = zmax - zmin;
    double dz_mm = (span <= 1e-12) ? 1e-6 : (span * 1e-3) / 2000000.0;
    double zoff_mm = zmin * 1e-3;
    int32_t zmin_i = 0;
    int32_t zmax_i = (span > 1e-12) ? static_cast<int32_t>(std::llround((zmax * 1e-3 - zoff_mm) / dz_mm)) : 0;
    int32_t nx = g.nx, ny = g.ny;
    uint32_t npts = static_cast<uint32_t>(nx * ny);
    std::memcpy(hdr + 100, &zmin_i, 4);
    std::memcpy(hdr + 104, &zmax_i, 4);
    std::memcpy(hdr + 108, &nx, 4);
    std::memcpy(hdr + 112, &ny, 4);
    std::memcpy(hdr + 116, &npts, 4);

    float dx_mm = static_cast<float>(g.dx_um * 1e-3);
    float dy_mm = static_cast<float>(g.dy_um * 1e-3);
    float dz_f = static_cast<float>(dz_mm);
    std::memcpy(hdr + 120, &dx_mm, 4);
    std::memcpy(hdr + 124, &dy_mm, 4);
    std::memcpy(hdr + 128, &dz_f, 4);

    std::memset(hdr + 132, ' ', 144);
    hdr[132] = 'X'; hdr[148] = 'Y'; hdr[164] = 'Z';
    for (int off : {180, 196, 212, 228, 244, 260}) { hdr[off] = 'm'; hdr[off + 1] = 'm'; }
    float one = 1.0f;
    std::memcpy(hdr + 276, &one, 4);
    std::memcpy(hdr + 280, &one, 4);
    std::memcpy(hdr + 284, &one, 4);
    float zoff_f = static_cast<float>(zoff_mm);
    std::memcpy(hdr + 474, &zoff_f, 4);

    std::vector<int32_t> pts(g.z_um.size());
    for (size_t i = 0; i < g.z_um.size(); ++i) {
        if (!std::isfinite(g.z_um[i])) pts[i] = -2;
        else pts[i] = static_cast<int32_t>(std::llround(((g.z_um[i] * 1e-3) - zoff_mm) / dz_mm));
    }

    FILE* fp = nullptr;
    if (_wfopen_s(&fp, filepath.c_str(), L"wb") != 0 || !fp) return false;
    size_t w1 = fwrite(hdr, 1, 512, fp);
    size_t w2 = fwrite(pts.data(), sizeof(int32_t), pts.size(), fp);
    fclose(fp);
    return w1 == 512 && w2 == pts.size();
}

inline StudiableGrid generate_synthetic(int kind) {
    StudiableGrid g;
    g.nx = 256;
    g.ny = 256;
    g.dx_um = 2.0;
    g.dy_um = 2.0;
    g.studiable_type = 2;
    g.type_label = L"Surface (3D)";
    g.format_magic = L"SYNTHETIC C++";
    g.z_um.resize(256 * 256);
    std::mt19937 rng(42);
    std::normal_distribution<double> noise_step(0.0, 0.08);
    std::normal_distribution<double> noise_wave(0.0, 0.06);
    std::normal_distribution<double> noise_pil(0.0, 0.04);

    if (kind == 0) {
        g.name = L"Calibration_Step_5um";
        g.synth_id = L"synth:step_grating";
        for (int y = 0; y < 256; ++y) {
            double py = y * 2.0;
            for (int x = 0; x < 256; ++x) {
                double px = x * 2.0;
                double base = (px >= 170.0 && px <= 340.0) ? -5.0 : 0.0;
                g.z_um[static_cast<size_t>(y) * 256 + x] = base + 0.004 * px - 0.002 * py + noise_step(rng);
            }
        }
    } else if (kind == 1) {
        g.name = L"Calibration_Waviness_Roughness";
        g.synth_id = L"synth:waviness_roughness";
        for (int y = 0; y < 256; ++y) {
            double py = y * 2.0;
            for (int x = 0; x < 256; ++x) {
                double px = x * 2.0;
                g.z_um[static_cast<size_t>(y) * 256 + x] =
                    1.8 * std::sin(2.0 * kPi * px / 140.0) * std::cos(2.0 * kPi * py / 160.0)
                    + 0.45 * std::sin(2.0 * kPi * px / 18.0 + 0.3 * std::sin(py / 25.0))
                    + 0.006 * (px - 256.0) - 0.003 * (py - 256.0) + noise_wave(rng);
            }
        }
        for (int y = 40; y < 46; ++y) {
            for (int x = 80; x < 87; ++x) {
                g.z_um[static_cast<size_t>(y) * 256 + x] = std::numeric_limits<double>::quiet_NaN();
                ++g.nmp_initial;
            }
        }
    } else {
        g.name = L"Calibration_MicroPillars";
        g.synth_id = L"synth:pillars";
        std::fill(g.z_um.begin(), g.z_um.end(), 0.0);
        for (int y = 0; y < 256; ++y) {
            double py = y * 2.0;
            for (int x = 0; x < 256; ++x) {
                double px = x * 2.0;
                double v = 0.0;
                for (int cy = 32; cy < 480; cy += 64) {
                    for (int cx = 32; cx < 480; cx += 64) {
                        double r2 = (px - cx) * (px - cx) + (py - cy) * (py - cy);
                        v += 2.4 * std::exp(-r2 / (2.0 * 121.0));
                    }
                }
                g.z_um[static_cast<size_t>(y) * 256 + x] = v + noise_pil(rng);
            }
        }
    }
    g.binary_header_verified = true;
    return g;
}

inline double sample_bilinear(const std::vector<double>& z, int nx, int ny, double fx, double fy) {
    int x0 = (std::clamp)(static_cast<int>(std::floor(fx)), 0, nx - 1);
    int y0 = (std::clamp)(static_cast<int>(std::floor(fy)), 0, ny - 1);
    int x1 = (std::min)(nx - 1, x0 + 1);
    int y1 = (std::min)(ny - 1, y0 + 1);
    double tx = fx - x0;
    double ty = fy - y0;
    double z00 = z[static_cast<size_t>(y0) * nx + x0], z10 = z[static_cast<size_t>(y0) * nx + x1];
    double z01 = z[static_cast<size_t>(y1) * nx + x0], z11 = z[static_cast<size_t>(y1) * nx + x1];
    if (!std::isfinite(z00) || !std::isfinite(z10) || !std::isfinite(z01) || !std::isfinite(z11)) {
        int rx = (std::clamp)(static_cast<int>(std::llround(fx)), 0, nx - 1);
        int ry = (std::clamp)(static_cast<int>(std::llround(fy)), 0, ny - 1);
        return z[static_cast<size_t>(ry) * nx + rx];
    }
    return (1.0 - ty) * ((1.0 - tx) * z00 + tx * z10) + ty * ((1.0 - tx) * z01 + tx * z11);
}

inline ProfileStudy extract_profile_and_step(
    const std::vector<double>& z_primary,
    const std::vector<double>& z_wav,
    const std::vector<double>& z_rough,
    int nx, int ny, double dx, double dy,
    double x0_f, double y0_f, double x1_f, double y1_f,
    double step_x1_f, double step_x2_f,
    bool cartesian_y_up = false
) {
    ProfileStudy ps;
    if (nx <= 0 || ny <= 0 || z_primary.empty()) return ps;

    int num_samples = 0;
    double phys_len = 0.0;
    if (ny <= 1 || nx <= 1) {
        const bool vertical_1d = (nx <= 1 && ny > 1);
        num_samples = vertical_1d ? ny : nx;
        const double step_um = vertical_1d ? dy : dx;
        phys_len = (std::max)(1, num_samples - 1) * step_um;
        ps.x_um.resize(static_cast<size_t>(num_samples));
        ps.primary = z_primary;
        ps.waviness = z_wav.size() == z_primary.size() ? z_wav : z_primary;
        ps.roughness = z_rough.size() == z_primary.size() ? z_rough : z_primary;
        for (int i = 0; i < num_samples; ++i) ps.x_um[static_cast<size_t>(i)] = i * step_um;
    } else {
        const double y0_norm = (std::clamp)(y0_f, 0.0, 1.0);
        const double y1_norm = (std::clamp)(y1_f, 0.0, 1.0);
        double p0x = (std::clamp)(x0_f, 0.0, 1.0) * (nx - 1);
        double p0y = (cartesian_y_up ? (1.0 - y0_norm) : y0_norm) * (ny - 1);
        double p1x = (std::clamp)(x1_f, 0.0, 1.0) * (nx - 1);
        double p1y = (cartesian_y_up ? (1.0 - y1_norm) : y1_norm) * (ny - 1);
        phys_len = std::hypot((p1x - p0x) * dx, (p1y - p0y) * dy);
        num_samples = (std::max)(1024, static_cast<int>(std::llround(std::hypot(p1x - p0x, p1y - p0y))) + 1);
        ps.x_um.resize(static_cast<size_t>(num_samples));
        ps.primary.resize(static_cast<size_t>(num_samples));
        ps.waviness.resize(static_cast<size_t>(num_samples));
        ps.roughness.resize(static_cast<size_t>(num_samples));
        const bool has_wav = z_wav.size() == z_primary.size();
        const bool has_rgh = z_rough.size() == z_primary.size();
        for (int i = 0; i < num_samples; ++i) {
            double t = static_cast<double>(i) / (std::max)(1, num_samples - 1);
            double fx = p0x + t * (p1x - p0x);
            double fy = p0y + t * (p1y - p0y);
            ps.x_um[static_cast<size_t>(i)] = t * phys_len;
            ps.primary[static_cast<size_t>(i)] = sample_bilinear(z_primary, nx, ny, fx, fy);
            ps.waviness[static_cast<size_t>(i)] = has_wav ? sample_bilinear(z_wav, nx, ny, fx, fy) : ps.primary[static_cast<size_t>(i)];
            ps.roughness[static_cast<size_t>(i)] = has_rgh ? sample_bilinear(z_rough, nx, ny, fx, fy) : 0.0;
        }
    }
    ps.length_um = phys_len;

    int n = static_cast<int>(ps.x_um.size());
    if (n >= 10) {
        int i1 = (std::clamp)(static_cast<int>(std::llround(step_x1_f * (n - 1))), 2, n - 4);
        int i2 = (std::clamp)(static_cast<int>(std::llround(step_x2_f * (n - 1))), i1 + 2, n - 2);
        ps.x1_um = ps.x_um[static_cast<size_t>(i1)];
        ps.x2_um = ps.x_um[static_cast<size_t>(i2)];
        auto seg_mean = [&](int a, int b) {
            double s = 0.0;
            int c = 0;
            for (int i = a; i < b; ++i) {
                if (std::isfinite(ps.primary[static_cast<size_t>(i)])) {
                    s += ps.primary[static_cast<size_t>(i)];
                    ++c;
                }
            }
            return (c > 0) ? (s / c) : 0.0;
        };
        ps.left_mean_um = seg_mean(0, i1);
        ps.center_mean_um = seg_mean(i1, i2);
        ps.right_mean_um = seg_mean(i2, n);
        double ref = 0.5 * (ps.left_mean_um + ps.right_mean_um);
        ps.step_height_um = std::abs(ps.center_mean_um - ref);
    }

    std::vector<double> v;
    for (double val : ps.primary) if (std::isfinite(val)) v.push_back(val);
    if (!v.empty()) {
        double mean = 0.0;
        for (double val : v) mean += val;
        mean /= static_cast<double>(v.size());
        double sa = 0.0;
        for (double& val : v) { val -= mean; sa += std::abs(val); }
        ps.cut_ra = sa / static_cast<double>(v.size());
        size_t slen = v.size() / 5;
        if (slen >= 2) {
            double srz = 0.0;
            for (int s = 0; s < 5; ++s) {
                size_t a = static_cast<size_t>(s) * slen;
                size_t b = (s == 4) ? v.size() : static_cast<size_t>(s + 1) * slen;
                auto mm = std::minmax_element(v.begin() + static_cast<ptrdiff_t>(a),
                                              v.begin() + static_cast<ptrdiff_t>(b));
                srz += (*mm.second - *mm.first);
            }
            ps.cut_rz = srz / 5.0;
        } else {
            auto mm = std::minmax_element(v.begin(), v.end());
            ps.cut_rz = *mm.second - *mm.first;
        }
    }
    return ps;
}

inline void recompute_profile_study_only(
    const StudiableGrid& cur,
    const std::vector<double>& wavGrid,
    const std::vector<double>& roughGrid,
    const PipelineConfig& cfg,
    ProfileStudy& outProf
) {
    if (cur.empty()) {
        outProf = ProfileStudy{};
        return;
    }
    outProf = extract_profile_and_step(
        cur.z_um, wavGrid, roughGrid,
        cur.nx, cur.ny, cur.dx_um, cur.dy_um,
        cfg.cut_x0, cfg.cut_y0, cfg.cut_x1, cfg.cut_y1,
        cfg.step_x1, cfg.step_x2, cfg.cartesian_y_up
    );
}

inline double sample_surface_bilinear_zero_based_um(
    const StudiableGrid& grid,
    double norm_x,
    double norm_y,
    double* outPhysXUm = nullptr,
    double* outPhysYUm = nullptr,
    bool cartesian_y_up = true
) {
    if (grid.empty()) {
        if (outPhysXUm) *outPhysXUm = 0.0;
        if (outPhysYUm) *outPhysYUm = 0.0;
        return 0.0;
    }
    const double ux = (std::clamp)(norm_x, 0.0, 1.0);
    const double uy = (std::clamp)(norm_y, 0.0, 1.0);
    const double fx = ux * static_cast<double>((std::max)(0, grid.nx - 1));
    const double fy = (grid.ny > 1)
        ? ((cartesian_y_up ? (1.0 - uy) : uy) * static_cast<double>(grid.ny - 1))
        : 0.0;
    if (outPhysXUm) *outPhysXUm = ux * static_cast<double>((std::max)(0, grid.nx - 1)) * (std::max)(grid.dx_um, 1e-12);
    if (outPhysYUm) *outPhysYUm = (grid.ny > 1)
        ? (uy * static_cast<double>(grid.ny - 1) * (std::max)(grid.dy_um, 1e-12))
        : 0.0;

    double z_min = std::numeric_limits<double>::infinity();
    for (double v : grid.z_um) {
        if (std::isfinite(v) && v < z_min) z_min = v;
    }
    if (!std::isfinite(z_min)) return 0.0;

    const double z_val = sample_bilinear(grid.z_um, grid.nx, grid.ny, fx, fy);
    if (!std::isfinite(z_val)) return std::numeric_limits<double>::quiet_NaN();
    return z_val - z_min;
}

inline AbbottStudy calc_abbott_curve(const std::vector<double>& z) {
    AbbottStudy ab;
    const size_t stride = (z.size() > 262144ULL) ? ((z.size() + 262143ULL) / 262144ULL) : 1ULL;
    std::vector<double> valid;
    valid.reserve((z.size() + stride - 1ULL) / stride);
    for (size_t i = 0; i < z.size(); i += stride) {
        if (std::isfinite(z[i])) valid.push_back(z[i]);
    }
    if (valid.size() < 10) return ab;

    double mean = 0.0;
    for (double v : valid) mean += v;
    mean /= static_cast<double>(valid.size());
    for (double& v : valid) v -= mean;
    std::sort(valid.begin(), valid.end(), std::greater<double>());
    size_t n = valid.size();

    constexpr int M = 201;
    ab.mr_pct.resize(M);
    ab.heights_um.resize(M);
    for (int i = 0; i < M; ++i) {
        ab.mr_pct[static_cast<size_t>(i)] = i * (100.0 / (M - 1));
        double pos = (static_cast<double>(i) / (M - 1)) * (n - 1);
        size_t i0 = static_cast<size_t>(std::floor(pos));
        size_t i1 = (std::min)(n - 1, i0 + 1);
        double f = pos - static_cast<double>(i0);
        ab.heights_um[static_cast<size_t>(i)] = valid[i0] * (1.0 - f) + valid[i1] * f;
    }

    constexpr int bins = 32;
    double hmax = valid.front(), hmin = valid.back();
    double hspan = (std::max)(hmax - hmin, 1e-12);
    ab.hist_counts.assign(bins, 0);
    ab.hist_centers.resize(bins);
    for (int b = 0; b < bins; ++b) {
        ab.hist_centers[static_cast<size_t>(b)] = hmin + (b + 0.5) * hspan / bins;
    }
    for (double v : valid) {
        int b = (std::clamp)(static_cast<int>(((v - hmin) / hspan) * bins), 0, bins - 1);
        ++ab.hist_counts[static_cast<size_t>(b)];
    }

    // 40% secant minimum-slope line (ISO 25178-2 / ISO 13565-2)
    size_t w = (4 * (n - 1)) / 10;
    if (w >= 1 && n - 1 > w) {
        size_t best_i0 = 0;
        double min_drop = std::numeric_limits<double>::infinity();
        size_t max_i0 = n - 1 - w;
        for (size_t i0 = 0; i0 < max_i0; ++i0) {
            double drop = valid[i0] - valid[i0 + w];
            if (drop < min_drop) { min_drop = drop; best_i0 = i0; }
        }
        double m = static_cast<double>(w + 1);
        double inv_nm1 = 1.0 / static_cast<double>(n - 1);
        double sx = 0.0, sy = 0.0;
        for (size_t i = best_i0; i <= best_i0 + w; ++i) {
            sx += static_cast<double>(i) * inv_nm1;
            sy += valid[i];
        }
        double xm = sx / m, ym = sy / m;
        double sxx = 0.0, sxy = 0.0;
        for (size_t i = best_i0; i <= best_i0 + w; ++i) {
            double dx_i = static_cast<double>(i) * inv_nm1 - xm;
            double dy_i = valid[i] - ym;
            sxx += dx_i * dx_i;
            sxy += dx_i * dy_i;
        }
        double b = (sxx > 1e-18) ? (sxy / sxx) : 0.0;
        double a = ym - b * xm;
        ab.h_top = a;
        ab.h_bot = a + b;
        ab.sk = (std::max)(0.0, ab.h_top - ab.h_bot);

        double h_clip_top = (std::min)(valid.front(), ab.h_top);
        double h_clip_bot = (std::max)(valid.back(), ab.h_bot);
        auto mr_at_h = [&](double h) -> double {
            if (h >= valid.front()) return 0.0;
            if (h <= valid.back()) return 1.0;
            auto it = std::lower_bound(valid.begin(), valid.end(), h, std::greater<double>());
            size_t k = static_cast<size_t>(it - valid.begin());
            if (k == 0) return 0.0;
            if (k >= n) return 1.0;
            double hi = valid[k - 1], lo = valid[k];
            double frac = (hi > lo) ? ((hi - h) / (hi - lo)) : 0.0;
            return (std::clamp)((static_cast<double>(k - 1) + frac) * inv_nm1, 0.0, 1.0);
        };
        double sr1 = mr_at_h(h_clip_top);
        double sr2 = mr_at_h(h_clip_bot);
        if (sr2 < sr1) std::swap(sr1, sr2);
        ab.mr1 = 100.0 * sr1;
        ab.mr2 = 100.0 * sr2;

        size_t k1 = (std::min)(n - 1, static_cast<size_t>(std::floor(static_cast<double>(n - 1) * sr1 + 0.5)));
        double sa1 = 0.0;
        for (size_t i = 0; i <= k1; ++i) if (valid[i] > h_clip_top) sa1 += (valid[i] - h_clip_top);
        sa1 /= static_cast<double>(n);
        ab.spk = (sr1 > 1e-12) ? (2.0 * sa1 / sr1) : 0.0;

        size_t k2 = (std::min)(n - 1, static_cast<size_t>(std::floor(static_cast<double>(n - 1) * sr2 + 0.5)));
        double sa2 = 0.0;
        for (size_t i = k2; i < n; ++i) if (h_clip_bot > valid[i]) sa2 += (h_clip_bot - valid[i]);
        sa2 /= static_cast<double>(n);
        ab.svk = ((1.0 - sr2) > 1e-12) ? (2.0 * sa2 / (1.0 - sr2)) : 0.0;
    }
    return ab;
}

inline bool calc_robust_percentile_bounds(
    const std::vector<double>& z,
    double lo_pct,
    double hi_pct,
    double& out_lo,
    double& out_hi
) {
    out_lo = 0.0;
    out_hi = 0.0;
    std::vector<double> valid;
    valid.reserve(z.size());
    for (double v : z) {
        if (std::isfinite(v)) valid.push_back(v);
    }
    if (valid.empty()) return false;
    std::sort(valid.begin(), valid.end());
    if (valid.size() < 10) {
        out_lo = valid.front();
        out_hi = valid.back();
        return true;
    }

    double p0 = (std::clamp)(lo_pct, 0.0, 100.0);
    double p1 = (std::clamp)(hi_pct, 0.0, 100.0);
    if (p1 < p0) std::swap(p0, p1);
    auto quantile = [&](double pct) -> double {
        const double pos = (pct / 100.0) * static_cast<double>(valid.size() - 1);
        const size_t i0 = static_cast<size_t>(std::floor(pos));
        const size_t i1 = (std::min)(valid.size() - 1, i0 + 1);
        const double f = pos - static_cast<double>(i0);
        return valid[i0] * (1.0 - f) + valid[i1] * f;
    };
    out_lo = quantile(p0);
    out_hi = quantile(p1);
    if (!std::isfinite(out_lo) || !std::isfinite(out_hi) || (out_hi - out_lo) < 1e-12) {
        out_lo = valid.front();
        out_hi = valid.back();
    }
    return true;
}

inline bool calc_volume_by_smr(
    const AbbottStudy& ab,
    double smr1_pct,
    double smr2_pct,
    double& out_vmp,
    double& out_vmc,
    double& out_vvc,
    double& out_vvv
) {
    out_vmp = 0.0;
    out_vmc = 0.0;
    out_vvc = 0.0;
    out_vvv = 0.0;
    const size_t m = ab.mr_pct.size();
    if (m < 2 || ab.heights_um.size() != m) return false;

    const double p = (std::clamp)(smr1_pct, 1.0, 95.0);
    const double q = (std::clamp)(smr2_pct, p + 4.0, 99.0);

    auto h_at_mr = [&](double mr) -> double {
        if (mr <= ab.mr_pct.front()) return ab.heights_um.front();
        if (mr >= ab.mr_pct.back()) return ab.heights_um.back();
        auto it = std::lower_bound(ab.mr_pct.begin(), ab.mr_pct.end(), mr);
        const size_t idx = static_cast<size_t>(it - ab.mr_pct.begin());
        if (idx == 0) return ab.heights_um[0];
        const double x0 = ab.mr_pct[idx - 1], x1 = ab.mr_pct[idx];
        const double y0 = ab.heights_um[idx - 1], y1 = ab.heights_um[idx];
        const double den = x1 - x0;
        const double f = (den > 1e-12) ? ((mr - x0) / den) : 0.0;
        return y0 + (std::clamp)(f, 0.0, 1.0) * (y1 - y0);
    };

    const double h1 = h_at_mr(p);
    const double h2 = h_at_mr(q);
    if (!std::isfinite(h1) || !std::isfinite(h2)) return false;

    auto integrate_excess = [&](double a, double b, double h_ref, bool above) -> double {
        if (b <= a) return 0.0;
        double area = 0.0;
        double prev_mr = a;
        double prev_val = above ? (std::max)(0.0, h_at_mr(a) - h_ref)
                                : (std::max)(0.0, h_ref - h_at_mr(a));
        for (size_t k = 0; k < m; ++k) {
            const double mr = ab.mr_pct[k];
            if (mr <= a) continue;
            if (mr >= b) break;
            const double val = above ? (std::max)(0.0, ab.heights_um[k] - h_ref)
                                     : (std::max)(0.0, h_ref - ab.heights_um[k]);
            area += 0.5 * (prev_val + val) * (mr - prev_mr);
            prev_mr = mr;
            prev_val = val;
        }
        const double end_val = above ? (std::max)(0.0, h_at_mr(b) - h_ref)
                                     : (std::max)(0.0, h_ref - h_at_mr(b));
        area += 0.5 * (prev_val + end_val) * (b - prev_mr);
        return std::isfinite(area) ? (area / 100.0) : 0.0;
    };

    out_vmp = integrate_excess(0.0, p, h1, true);
    out_vmc = integrate_excess(p, q, h2, true);
    out_vvc = integrate_excess(p, q, h1, false);
    out_vvv = integrate_excess(q, 100.0, h2, false);
    return true;
}

inline void fft_radix2(std::vector<std::complex<double>>& a, bool inverse = false) {
    size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        double ang = (inverse ? 2.0 : -2.0) * kPi / static_cast<double>(len);
        std::complex<double> wlen(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);
            for (size_t j = 0; j < len / 2; ++j) {
                auto u = a[i + j];
                auto v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
    if (inverse && n > 0) {
        double inv_n = 1.0 / static_cast<double>(n);
        for (auto& c : a) c *= inv_n;
    }
}

namespace detail {

inline void fft_2d_inplace(
    std::vector<std::complex<double>>& grid,
    size_t px,
    size_t py,
    bool inverse
) {
    if (px == 0 || py == 0 || grid.size() < px * py) return;
    auto run_cols = [&]() {
        if (py <= 1) return;
        parallel_for_rows(0, static_cast<int>(px), static_cast<int>(py), [&](int x0, int x1) {
            std::vector<std::complex<double>> col_buf(py);
            for (int x = x0; x < x1; ++x) {
                const size_t ux = static_cast<size_t>(x);
                for (size_t y = 0; y < py; ++y) col_buf[y] = grid[y * px + ux];
                fft_radix2(col_buf, inverse);
                for (size_t y = 0; y < py; ++y) grid[y * px + ux] = col_buf[y];
            }
        });
    };
    auto run_rows = [&]() {
        parallel_for_rows(0, static_cast<int>(py), static_cast<int>(px), [&](int y0, int y1) {
            std::vector<std::complex<double>> row_buf(px);
            for (int y = y0; y < y1; ++y) {
                const size_t uy = static_cast<size_t>(y);
                std::copy(grid.begin() + static_cast<ptrdiff_t>(uy * px),
                          grid.begin() + static_cast<ptrdiff_t>((uy + 1) * px), row_buf.begin());
                fft_radix2(row_buf, inverse);
                std::copy(row_buf.begin(), row_buf.end(), grid.begin() + static_cast<ptrdiff_t>(uy * px));
            }
        });
    };
    if (!inverse) {
        run_rows();
        run_cols();
    } else {
        run_cols();
        run_rows();
    }
}

} // namespace detail

inline PsdStudy calc_psd_fft(const std::vector<double>& z, int nx, int ny, double dx) {
    PsdStudy psd;
    if (nx < 8 || ny <= 0 || z.empty()) return psd;

    double mean = 0.0;
    int vc = 0;
    for (double v : z) if (std::isfinite(v)) { mean += v; ++vc; }
    if (vc == 0) return psd;
    mean /= static_cast<double>(vc);

    size_t nfft = 1;
    while (nfft < static_cast<size_t>(nx)) nfft <<= 1;
    std::vector<double> hann(static_cast<size_t>(nx));
    for (int x = 0; x < nx; ++x) {
        hann[static_cast<size_t>(x)] = 0.5 * (1.0 - std::cos(2.0 * kPi * x / (std::max)(1, nx - 1)));
    }

    size_t half = nfft / 2;
    std::vector<double> power_acc(half + 1, 0.0);
    std::vector<std::complex<double>> buf(nfft);
    int row_stride = (ny > 160) ? (ny / 80) : 1;
    int used_rows = 0;
    for (int y = 0; y < ny; y += row_stride) {
        std::fill(buf.begin(), buf.end(), std::complex<double>(0.0, 0.0));
        for (int x = 0; x < nx; ++x) {
            double v = z[static_cast<size_t>(y) * nx + x];
            buf[static_cast<size_t>(x)] = std::complex<double>(
                (std::isfinite(v) ? (v - mean) : 0.0) * hann[static_cast<size_t>(x)], 0.0);
        }
        fft_radix2(buf);
        for (size_t k = 0; k <= half; ++k) {
            power_acc[k] += std::norm(buf[k]) / static_cast<double>(nfft);
        }
        ++used_rows;
    }

    double best_p = -1.0;
    size_t best_k = 1;
    size_t step = (std::max<size_t>)(1, half / 160);
    for (size_t k = 1; k <= half; k += step) {
        double p = power_acc[k] / (std::max)(1, used_rows);
        double freq = static_cast<double>(k) / (static_cast<double>(nfft) * (std::max)(dx, 1e-12));
        psd.freq_inv_um.push_back(freq);
        psd.psd_db.push_back(10.0 * std::log10((std::max)(p, 1e-18)));
        if (p > best_p) { best_p = p; best_k = k; }
    }
    psd.dominant_freq = static_cast<double>(best_k) / (static_cast<double>(nfft) * (std::max)(dx, 1e-12));
    psd.dominant_wl_um = (psd.dominant_freq > 1e-12) ? (1.0 / psd.dominant_freq) : 0.0;
    return psd;
}

inline ParticleStudy calc_particles(const std::vector<double>& z, int nx, int ny, double dx, double dy,
                                    double thresh_pct, bool pore_mode, double min_area_um2 = 0.0) {
    ParticleStudy ps;
    ps.threshold_pct = thresh_pct;
    ps.pore_mode = pore_mode;
    ps.min_area_filter_um2 = (std::max)(0.0, min_area_um2);
    if (ny <= 1 || nx <= 1 || z.size() < static_cast<size_t>(nx) * static_cast<size_t>(ny)) return ps;

    if (static_cast<uint64_t>(nx) * static_cast<uint64_t>(ny) > 262144ULL && nx > 256 && ny > 256) {
        constexpr int kDsN = 256;
        std::vector<double> ds_z(static_cast<size_t>(kDsN) * kDsN);
        for (int y = 0; y < kDsN; ++y) {
            const int sy_idx = static_cast<int>(std::llround(
                static_cast<double>(y) * (ny - 1) / static_cast<double>(kDsN - 1)));
            const size_t row_off = static_cast<size_t>(sy_idx) * static_cast<size_t>(nx);
            for (int x = 0; x < kDsN; ++x) {
                const int sx_idx = static_cast<int>(std::llround(
                    static_cast<double>(x) * (nx - 1) / static_cast<double>(kDsN - 1)));
                ds_z[static_cast<size_t>(y) * kDsN + x] = z[row_off + static_cast<size_t>(sx_idx)];
            }
        }
        const double dx_ds = (std::max)(dx, 1e-9) * (static_cast<double>(nx - 1) / static_cast<double>(kDsN - 1));
        const double dy_ds = (std::max)(dy, 1e-9) * (static_cast<double>(ny - 1) / static_cast<double>(kDsN - 1));
        return calc_particles(ds_z, kDsN, kDsN, dx_ds, dy_ds, thresh_pct, pore_mode, min_area_um2);
    }

    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    int valid_cnt = 0;
    for (double v : z) {
        if (std::isfinite(v)) {
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
            ++valid_cnt;
        }
    }
    if (valid_cnt == 0) return ps;
    const double span = zmax - zmin;
    const double tz = zmin + (thresh_pct / 100.0) * span;
    ps.threshold_um = tz;

    const size_t total = static_cast<size_t>(nx) * ny;
    std::vector<uint8_t> bin(total, 0);
    int hit_cnt = 0;
    for (size_t i = 0; i < total; ++i) {
        const double v = z[i];
        if (std::isfinite(v) && (pore_mode ? (v <= tz) : (v >= tz))) {
            bin[i] = 1;
            ++hit_cnt;
        }
    }
    ps.coverage_pct = 100.0 * static_cast<double>(hit_cnt) / static_cast<double>(valid_cnt);

    const int sy = (std::max)(1, ny / 128);
    const int sx = (std::max)(1, nx / 128);
    ps.mask_ny = (ny + sy - 1) / sy;
    ps.mask_nx = (nx + sx - 1) / sx;
    ps.mask_ds.assign(static_cast<size_t>(ps.mask_nx) * ps.mask_ny, 0);
    ps.label_map.assign(static_cast<size_t>(ps.mask_nx) * ps.mask_ny, 0);
    for (int y = 0; y < ps.mask_ny; ++y) {
        for (int x = 0; x < ps.mask_nx; ++x) {
            ps.mask_ds[static_cast<size_t>(y) * ps.mask_nx + x] =
                bin[static_cast<size_t>(y * sy) * nx + (x * sx)];
        }
    }

    if (hit_cnt == 0 || span < 1e-12) {
        return ps;
    }

    // Foreground height field & 2-pass foreground-only 3x3 Gaussian smoothing for noise suppression
    std::vector<double> hs(total, 0.0);
    for (size_t i = 0; i < total; ++i) {
        if (bin[i]) hs[i] = std::abs(z[i] - tz);
    }
    std::vector<double> hs_tmp(total, 0.0);
    for (int pass = 0; pass < 2; ++pass) {
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!bin[idx]) continue;
                double wsum = 0.0, vsum = 0.0;
                for (int dyi = -1; dyi <= 1; ++dyi) {
                    const int yy = y + dyi;
                    if (yy < 0 || yy >= ny) continue;
                    for (int dxi = -1; dxi <= 1; ++dxi) {
                        const int xx = x + dxi;
                        if (xx < 0 || xx >= nx) continue;
                        const size_t nb = static_cast<size_t>(yy) * nx + xx;
                        if (!bin[nb]) continue;
                        const double w = (dxi == 0 && dyi == 0) ? 4.0 : ((dxi == 0 || dyi == 0) ? 2.0 : 1.0);
                        vsum += w * hs[nb];
                        wsum += w;
                    }
                }
                hs_tmp[idx] = (wsum > 0.0) ? (vsum / wsum) : hs[idx];
            }
        }
        hs.swap(hs_tmp);
    }

    // 1. Regional maxima extraction with plateau merging (avoids splitting flat-top micro-pillars)
    const double eps_plat = 1e-11 * (std::max)(span, 1e-9);
    std::vector<uint8_t> reg_vis(total, 0);
    std::vector<int> labels(total, 0);
    std::vector<double> seed_peak_h(1, 0.0); // 1-based
    std::priority_queue<std::pair<double, int>> pq;
    std::queue<int> bfs_q;
    std::vector<int> plat;
    int num_seeds = 0;

    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const int start = y * nx + x;
            if (!bin[static_cast<size_t>(start)] || reg_vis[static_cast<size_t>(start)]) continue;
            plat.clear();
            reg_vis[static_cast<size_t>(start)] = 1;
            bfs_q.push(start);
            bool has_higher = false;
            double plat_h = hs[static_cast<size_t>(start)];

            while (!bfs_q.empty()) {
                const int cur = bfs_q.front();
                bfs_q.pop();
                plat.push_back(cur);
                const int cy = cur / nx, cx = cur % nx;
                const double ch = hs[static_cast<size_t>(cur)];
                for (int dyi = -1; dyi <= 1; ++dyi) {
                    const int yy = cy + dyi;
                    if (yy < 0 || yy >= ny) continue;
                    for (int dxi = -1; dxi <= 1; ++dxi) {
                        if (dxi == 0 && dyi == 0) continue;
                        const int xx = cx + dxi;
                        if (xx < 0 || xx >= nx) continue;
                        const int nb = yy * nx + xx;
                        if (!bin[static_cast<size_t>(nb)]) continue;
                        const double nh = hs[static_cast<size_t>(nb)];
                        if (nh > ch + eps_plat) {
                            has_higher = true;
                        } else if (!reg_vis[static_cast<size_t>(nb)] && std::abs(nh - ch) <= eps_plat) {
                            reg_vis[static_cast<size_t>(nb)] = 1;
                            bfs_q.push(nb);
                        }
                    }
                }
            }

            if (!has_higher) {
                ++num_seeds;
                seed_peak_h.push_back(plat_h);
                for (int p : plat) {
                    labels[static_cast<size_t>(p)] = num_seeds;
                    pq.push({hs[static_cast<size_t>(p)], p});
                }
            }
        }
    }

    // 2. Marker-controlled steepest-ascent / Priority-Flood watershed inside foreground mask
    while (!pq.empty()) {
        const auto top = pq.top();
        pq.pop();
        const int cur = top.second;
        const int lbl = labels[static_cast<size_t>(cur)];
        const int cy = cur / nx, cx = cur % nx;
        for (int dyi = -1; dyi <= 1; ++dyi) {
            const int yy = cy + dyi;
            if (yy < 0 || yy >= ny) continue;
            for (int dxi = -1; dxi <= 1; ++dxi) {
                if (dxi == 0 && dyi == 0) continue;
                const int xx = cx + dxi;
                if (xx < 0 || xx >= nx) continue;
                const int nb = yy * nx + xx;
                if (bin[static_cast<size_t>(nb)] && labels[static_cast<size_t>(nb)] == 0) {
                    labels[static_cast<size_t>(nb)] = lbl;
                    pq.push({hs[static_cast<size_t>(nb)], nb});
                }
            }
        }
    }

    // Fallback for any foreground island missed by plateau tolerances
    for (int i = 0; i < static_cast<int>(total); ++i) {
        if (!bin[static_cast<size_t>(i)] || labels[static_cast<size_t>(i)] != 0) continue;
        ++num_seeds;
        double best_h = hs[static_cast<size_t>(i)];
        labels[static_cast<size_t>(i)] = num_seeds;
        bfs_q.push(i);
        while (!bfs_q.empty()) {
            const int cur = bfs_q.front();
            bfs_q.pop();
            if (hs[static_cast<size_t>(cur)] > best_h) best_h = hs[static_cast<size_t>(cur)];
            const int cy = cur / nx, cx = cur % nx;
            for (int dyi = -1; dyi <= 1; ++dyi) {
                const int yy = cy + dyi;
                if (yy < 0 || yy >= ny) continue;
                for (int dxi = -1; dxi <= 1; ++dxi) {
                    if (dxi == 0 && dyi == 0) continue;
                    const int xx = cx + dxi;
                    if (xx < 0 || xx >= nx) continue;
                    const int nb = yy * nx + xx;
                    if (bin[static_cast<size_t>(nb)] && labels[static_cast<size_t>(nb)] == 0) {
                        labels[static_cast<size_t>(nb)] = num_seeds;
                        bfs_q.push(nb);
                    }
                }
            }
        }
        seed_peak_h.push_back(best_h);
    }

    // 3. H-maxima / saddle persistence merge (merges tiny residual noise bumps < 3% span)
    if (num_seeds > 1) {
        std::vector<int> parent(static_cast<size_t>(num_seeds) + 1);
        for (int i = 0; i <= num_seeds; ++i) parent[static_cast<size_t>(i)] = i;
        auto find_root = [&](int u) {
            while (parent[static_cast<size_t>(u)] != u) {
                parent[static_cast<size_t>(u)] = parent[static_cast<size_t>(parent[static_cast<size_t>(u)])];
                u = parent[static_cast<size_t>(u)];
            }
            return u;
        };

        struct SaddleEdge {
            uint64_t key;
            double saddle_h;
        };
        std::vector<SaddleEdge> edges;
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                const int idx = y * nx + x;
                const int la = labels[static_cast<size_t>(idx)];
                if (la <= 0) continue;
                const double ha = hs[static_cast<size_t>(idx)];
                const int nbs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {-1, 1}};
                for (const auto& d : nbs) {
                    const int xx = x + d[0], yy = y + d[1];
                    if (xx < 0 || xx >= nx || yy < 0 || yy >= ny) continue;
                    const int lb = labels[static_cast<size_t>(yy) * nx + xx];
                    if (lb > 0 && lb != la) {
                        const int a = (std::min)(la, lb), b = (std::max)(la, lb);
                        const uint64_t k = (static_cast<uint64_t>(a) << 32) | static_cast<uint32_t>(b);
                        const double sh = (std::min)(ha, hs[static_cast<size_t>(yy) * nx + xx]);
                        edges.push_back({k, sh});
                    }
                }
            }
        }
        if (!edges.empty()) {
            std::sort(edges.begin(), edges.end(), [](const SaddleEdge& p, const SaddleEdge& q) {
                if (p.key != q.key) return p.key < q.key;
                return p.saddle_h > q.saddle_h;
            });
            std::vector<SaddleEdge> uniq;
            uniq.reserve(edges.size());
            for (const auto& e : edges) {
                if (uniq.empty() || uniq.back().key != e.key) uniq.push_back(e);
            }
            std::sort(uniq.begin(), uniq.end(), [](const SaddleEdge& p, const SaddleEdge& q) {
                return p.saddle_h > q.saddle_h;
            });
            const double min_prom = 0.03 * span;
            for (const auto& e : uniq) {
                const int ra = find_root(static_cast<int>(e.key >> 32));
                const int rb = find_root(static_cast<int>(e.key & 0xFFFFFFFFu));
                if (ra == rb) continue;
                const double prom = (std::min)(seed_peak_h[static_cast<size_t>(ra)],
                                               seed_peak_h[static_cast<size_t>(rb)]) - e.saddle_h;
                if (prom < min_prom) {
                    if (seed_peak_h[static_cast<size_t>(ra)] >= seed_peak_h[static_cast<size_t>(rb)]) {
                        parent[static_cast<size_t>(rb)] = ra;
                    } else {
                        parent[static_cast<size_t>(ra)] = rb;
                    }
                }
            }
            for (size_t i = 0; i < total; ++i) {
                if (labels[i] > 0) labels[i] = find_root(labels[i]);
            }
        }
    }

    // 4. Accumulate grain metrics, filter by min_area_um2 & >=3 px, renumber 1..N
    struct RawAcc {
        int px_cnt = 0;
        double sum_x = 0.0;
        double sum_y = 0.0;
        double peak_h = 0.0;
        double vol = 0.0;
    };
    const double dx_s = (std::max)(dx, 1e-9);
    const double dy_s = (std::max)(dy, 1e-9);
    const double cell_area = dx_s * dy_s;
    std::vector<RawAcc> acc(static_cast<size_t>(num_seeds) + 1);
    for (int y = 0; y < ny; ++y) {
        const double py = y * dy_s;
        for (int x = 0; x < nx; ++x) {
            const size_t idx = static_cast<size_t>(y) * nx + x;
            const int lbl = labels[idx];
            if (lbl <= 0 || lbl > num_seeds) continue;
            auto& g = acc[static_cast<size_t>(lbl)];
            ++g.px_cnt;
            g.sum_x += x * dx_s;
            g.sum_y += py;
            const double dh = std::abs(z[idx] - tz);
            if (dh > g.peak_h) g.peak_h = dh;
            g.vol += dh * cell_area;
        }
    }

    struct TempGrain {
        int old_lbl;
        ParticleGrain grain;
    };
    std::vector<TempGrain> kept;
    for (int lbl = 1; lbl <= num_seeds; ++lbl) {
        const auto& g = acc[static_cast<size_t>(lbl)];
        if (g.px_cnt < 3) continue;
        const double area = static_cast<double>(g.px_cnt) * cell_area;
        if (ps.min_area_filter_um2 > 0.0 && area < ps.min_area_filter_um2) continue;
        ParticleGrain pg;
        pg.cx_um = g.sum_x / static_cast<double>(g.px_cnt);
        pg.cy_um = g.sum_y / static_cast<double>(g.px_cnt);
        pg.area_um2 = area;
        pg.eq_diam_um = 2.0 * std::sqrt(area / kPi);
        pg.peak_h_um = g.peak_h;
        pg.vol_um3 = g.vol;
        kept.push_back({lbl, pg});
    }
    std::sort(kept.begin(), kept.end(), [](const TempGrain& a, const TempGrain& b) {
        return a.grain.area_um2 > b.grain.area_um2;
    });

    std::vector<int> remap(static_cast<size_t>(num_seeds) + 1, 0);
    ps.grains.reserve(kept.size());
    double sum_area = 0.0, sum_h = 0.0, sum_vol = 0.0, sum_diam = 0.0;
    for (size_t k = 0; k < kept.size(); ++k) {
        const int new_id = static_cast<int>(k) + 1;
        remap[static_cast<size_t>(kept[k].old_lbl)] = new_id;
        ParticleGrain pg = kept[k].grain;
        pg.id = new_id;
        sum_area += pg.area_um2;
        sum_h += pg.peak_h_um;
        sum_vol += pg.vol_um3;
        sum_diam += pg.eq_diam_um;
        ps.grains.push_back(pg);
    }

    ps.count = static_cast<int>(ps.grains.size());
    if (ps.count > 0) {
        ps.mean_area_um2 = sum_area / static_cast<double>(ps.count);
        ps.mean_height_um = sum_h / static_cast<double>(ps.count);
        ps.total_volume_um3 = sum_vol;
        ps.mean_eq_diam_um = sum_diam / static_cast<double>(ps.count);

        double dmin = ps.grains[0].eq_diam_um, dmax = ps.grains[0].eq_diam_um;
        for (const auto& pg : ps.grains) {
            if (pg.eq_diam_um < dmin) dmin = pg.eq_diam_um;
            if (pg.eq_diam_um > dmax) dmax = pg.eq_diam_um;
        }
        if (dmax - dmin < 1e-9) {
            dmin = (std::max)(0.0, dmin - 0.5);
            dmax = dmin + 1.0;
        }
        constexpr int kHistBins = 8;
        const double bw = (dmax - dmin) / kHistBins;
        ps.diam_hist_centers.resize(kHistBins);
        ps.diam_hist_counts.assign(kHistBins, 0);
        for (int b = 0; b < kHistBins; ++b) {
            ps.diam_hist_centers[static_cast<size_t>(b)] = dmin + (b + 0.5) * bw;
        }
        for (const auto& pg : ps.grains) {
            const int b = (std::clamp)(static_cast<int>(std::floor((pg.eq_diam_um - dmin) / bw)), 0, kHistBins - 1);
            ++ps.diam_hist_counts[static_cast<size_t>(b)];
        }
    }

    for (int y = 0; y < ps.mask_ny; ++y) {
        for (int x = 0; x < ps.mask_nx; ++x) {
            const int old_lbl = labels[static_cast<size_t>(y * sy) * nx + (x * sx)];
            ps.label_map[static_cast<size_t>(y) * ps.mask_nx + x] =
                (old_lbl > 0 && old_lbl <= num_seeds) ? remap[static_cast<size_t>(old_lbl)] : 0;
        }
    }
    return ps;
}

inline bool ExportParticlesCsv(const std::wstring& path, const ParticleStudy& ps) {
    if (path.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"wb") != 0 || !fp) return false;
    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "id,centroid_x_um,centroid_y_um,area_um2,eq_diam_um,peak_height_um,volume_um3\r\n";
    for (const auto& g : ps.grains) {
        oss << g.id << ","
            << g.cx_um << ","
            << g.cy_um << ","
            << g.area_um2 << ","
            << g.eq_diam_um << ","
            << g.peak_h_um << ","
            << g.vol_um3 << "\r\n";
    }
    const std::string out = oss.str();
    const size_t nw = fwrite(out.data(), 1, out.size(), fp);
    fclose(fp);
    return nw == out.size();
}

inline SlopeStudy calc_slope_study(const std::vector<double>& z, int nx, int ny, double dx, double dy) {
    SlopeStudy ss;
    constexpr int kBins = 60;
    constexpr double kBinW = 90.0 / kBins; // 1.5 deg
    ss.angle_centers_deg.resize(kBins);
    ss.density_pct.assign(kBins, 0.0);
    ss.cdf_pct.assign(kBins, 0.0);
    for (int b = 0; b < kBins; ++b) {
        ss.angle_centers_deg[static_cast<size_t>(b)] = (b + 0.5) * kBinW;
    }
    if (nx < 2 || ny <= 0 || z.empty()) return ss;

    const double dx_s = (std::max)(dx, 1e-9);
    const double dy_s = (std::max)(dy, 1e-9);
    std::vector<double> counts(kBins, 0.0);
    double sum_ang = 0.0;
    double sum_g2 = 0.0;
    double max_ang = 0.0;
    size_t valid_cnt = 0;

    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const size_t idx = static_cast<size_t>(y) * nx + x;
            const double c = z[idx];
            if (!std::isfinite(c)) continue;

            double gx = 0.0;
            bool ok_x = false;
            int xl = (std::max)(0, x - 1), xr = (std::min)(nx - 1, x + 1);
            if (xr > xl) {
                double zl = z[static_cast<size_t>(y) * nx + xl];
                double zr = z[static_cast<size_t>(y) * nx + xr];
                if (std::isfinite(zl) && std::isfinite(zr)) {
                    gx = (zr - zl) / ((xr - xl) * dx_s);
                    ok_x = true;
                } else if (x + 1 < nx && std::isfinite(z[static_cast<size_t>(y) * nx + (x + 1)])) {
                    gx = (z[static_cast<size_t>(y) * nx + (x + 1)] - c) / dx_s;
                    ok_x = true;
                } else if (x - 1 >= 0 && std::isfinite(z[static_cast<size_t>(y) * nx + (x - 1)])) {
                    gx = (c - z[static_cast<size_t>(y) * nx + (x - 1)]) / dx_s;
                    ok_x = true;
                }
            }
            if (!ok_x) continue;

            double gy = 0.0;
            if (ny > 1) {
                int yu = (std::max)(0, y - 1), yd = (std::min)(ny - 1, y + 1);
                if (yd > yu) {
                    double zu = z[static_cast<size_t>(yu) * nx + x];
                    double zd = z[static_cast<size_t>(yd) * nx + x];
                    if (std::isfinite(zu) && std::isfinite(zd)) {
                        gy = (zd - zu) / ((yd - yu) * dy_s);
                    } else if (y + 1 < ny && std::isfinite(z[static_cast<size_t>(y + 1) * nx + x])) {
                        gy = (z[static_cast<size_t>(y + 1) * nx + x] - c) / dy_s;
                    } else if (y - 1 >= 0 && std::isfinite(z[static_cast<size_t>(y - 1) * nx + x])) {
                        gy = (c - z[static_cast<size_t>(y - 1) * nx + x]) / dy_s;
                    }
                }
            }

            const double g = std::hypot(gx, gy);
            const double theta_deg = (std::clamp)(std::atan(g) * (180.0 / kPi), 0.0, 89.999999);
            const int bin = (std::clamp)(static_cast<int>(std::floor(theta_deg / kBinW)), 0, kBins - 1);
            counts[static_cast<size_t>(bin)] += 1.0;
            sum_ang += theta_deg;
            sum_g2 += g * g;
            if (theta_deg > max_ang) max_ang = theta_deg;
            ++valid_cnt;
        }
    }

    if (valid_cnt > 0) {
        const double inv_n = 100.0 / static_cast<double>(valid_cnt);
        double cum = 0.0;
        for (int b = 0; b < kBins; ++b) {
            const double pct = counts[static_cast<size_t>(b)] * inv_n;
            ss.density_pct[static_cast<size_t>(b)] = pct;
            cum += pct;
            ss.cdf_pct[static_cast<size_t>(b)] = (b == kBins - 1) ? 100.0 : (std::min)(100.0, cum);
        }
        ss.mean_angle_deg = sum_ang / static_cast<double>(valid_cnt);
        ss.max_angle_deg = max_ang;
        ss.rms_slope_sdq = std::sqrt(sum_g2 / static_cast<double>(valid_cnt));
    }
    return ss;
}

inline IsotropyStudy calc_isotropy_study(
    const std::vector<double>& z, int nx, int ny, double dx, double dy, const double extra5[5]
) {
    IsotropyStudy iso;
    constexpr int kSectors = 72;
    constexpr int kHalf = 36;
    iso.sector_angles_deg.resize(kSectors);
    iso.norm_power.assign(kSectors, 0.0);
    for (int s = 0; s < kSectors; ++s) {
        iso.sector_angles_deg[static_cast<size_t>(s)] = s * 5.0;
    }
    if (nx < 4 || ny <= 0 || z.empty()) return iso;

    if (ny <= 1) {
        // 1D profile: energy lies exclusively along X (orthogonal angle = 90/270 deg)
        iso.norm_power[18] = 1.0;
        iso.norm_power[54] = 1.0;
        iso.std_deg = 90.0;
        iso.secondary_deg = 0.0;
        iso.str_val = 0.0;
        iso.sal_um = (extra5 && extra5[0] > 0.0) ? extra5[0] : 0.0;
        return iso;
    }

    // Downsample internally to max 256x256 so 2D FFT runtime stays <15ms
    const int wn = (std::min)(nx, 256);
    const int hn = (std::min)(ny, 256);
    const double dx_eff = (std::max)(dx, 1e-9) * (static_cast<double>(nx) / static_cast<double>(wn));
    const double dy_eff = (std::max)(dy, 1e-9) * (static_cast<double>(ny) / static_cast<double>(hn));

    std::vector<double> ds(static_cast<size_t>(wn) * hn, 0.0);
    double mean = 0.0;
    int vc = 0;
    for (int y = 0; y < hn; ++y) {
        const double fy = (hn > 1) ? (static_cast<double>(y) * (ny - 1) / (hn - 1)) : 0.0;
        for (int x = 0; x < wn; ++x) {
            const double fx = (wn > 1) ? (static_cast<double>(x) * (nx - 1) / (wn - 1)) : 0.0;
            const double v = (wn == nx && hn == ny)
                ? z[static_cast<size_t>(y) * nx + x]
                : sample_bilinear(z, nx, ny, fx, fy);
            ds[static_cast<size_t>(y) * wn + x] = v;
            if (std::isfinite(v)) { mean += v; ++vc; }
        }
    }
    if (vc < 4) return iso;
    mean /= static_cast<double>(vc);

    size_t px = 1, py = 1;
    while (px < static_cast<size_t>(wn)) px <<= 1;
    while (py < static_cast<size_t>(hn)) py <<= 1;

    std::vector<double> hann_x(static_cast<size_t>(wn)), hann_y(static_cast<size_t>(hn));
    for (int x = 0; x < wn; ++x) hann_x[static_cast<size_t>(x)] = 0.5 * (1.0 - std::cos(2.0 * kPi * x / (std::max)(1, wn - 1)));
    for (int y = 0; y < hn; ++y) hann_y[static_cast<size_t>(y)] = 0.5 * (1.0 - std::cos(2.0 * kPi * y / (std::max)(1, hn - 1)));

    std::vector<std::complex<double>> grid(px * py, std::complex<double>(0.0, 0.0));
    for (int y = 0; y < hn; ++y) {
        for (int x = 0; x < wn; ++x) {
            const double v = ds[static_cast<size_t>(y) * wn + x];
            const double wv = std::isfinite(v) ? ((v - mean) * hann_x[static_cast<size_t>(x)] * hann_y[static_cast<size_t>(y)]) : 0.0;
            grid[static_cast<size_t>(y) * px + x] = std::complex<double>(wv, 0.0);
        }
    }

    std::vector<std::complex<double>> row_buf(px);
    for (size_t y = 0; y < py; ++y) {
        std::copy(grid.begin() + static_cast<ptrdiff_t>(y * px),
                  grid.begin() + static_cast<ptrdiff_t>((y + 1) * px), row_buf.begin());
        fft_radix2(row_buf, false);
        std::copy(row_buf.begin(), row_buf.end(), grid.begin() + static_cast<ptrdiff_t>(y * px));
    }
    std::vector<std::complex<double>> col_buf(py);
    for (size_t x = 0; x < px; ++x) {
        for (size_t y = 0; y < py; ++y) col_buf[y] = grid[y * px + x];
        fft_radix2(col_buf, false);
        for (size_t y = 0; y < py; ++y) grid[y * px + x] = col_buf[y];
    }

    double sec_pow[kHalf]{};
    for (size_t ky = 0; ky < py; ++ky) {
        const double fy = (ky <= py / 2 ? static_cast<double>(ky) : static_cast<double>(ky) - static_cast<double>(py)) / (py * dy_eff);
        for (size_t kx = 0; kx < px; ++kx) {
            if (kx == 0 && ky == 0) continue;
            const double fx = (kx <= px / 2 ? static_cast<double>(kx) : static_cast<double>(kx) - static_cast<double>(px)) / (px * dx_eff);
            const double p = std::norm(grid[ky * px + kx]);
            if (p <= 0.0) continue;
            // Orthogonal texture direction matching cpp_calc_iso25178_extra5
            double ang = std::atan2(fx, -fy) * (180.0 / kPi);
            ang = std::fmod(ang, 180.0);
            if (ang < 0.0) ang += 180.0;
            const int s = (static_cast<int>(std::floor(ang / 5.0 + 0.5)) % kHalf + kHalf) % kHalf;
            sec_pow[s] += p;
        }
    }

    double max_p = 0.0, min_p = std::numeric_limits<double>::infinity();
    int best_s = 0;
    for (int s = 0; s < kHalf; ++s) {
        if (sec_pow[s] > max_p) { max_p = sec_pow[s]; best_s = s; }
        if (sec_pow[s] < min_p) min_p = sec_pow[s];
    }
    if (max_p > 1e-30) {
        for (int s = 0; s < kHalf; ++s) {
            const double np = (std::clamp)(sec_pow[s] / max_p, 0.0, 1.0);
            iso.norm_power[static_cast<size_t>(s)] = np;
            iso.norm_power[static_cast<size_t>(s + kHalf)] = np;
        }
    }

    double fft_std = best_s * 5.0;
    // Secondary peak at least 15 deg away from primary
    int prim_s = best_s;
    if (extra5 && std::isfinite(extra5[0]) && std::isfinite(extra5[1]) && std::isfinite(extra5[2]) &&
        (extra5[0] > 0.0 || extra5[1] > 0.0)) {
        double e_std = std::fmod(extra5[2], 180.0);
        if (e_std < 0.0) e_std += 180.0;
        prim_s = (static_cast<int>(std::floor(e_std / 5.0 + 0.5)) % kHalf + kHalf) % kHalf;
        iso.sal_um = extra5[0];
        iso.str_val = (std::clamp)(extra5[1], 0.0, 1.0);
        iso.std_deg = e_std;
    } else {
        iso.std_deg = fft_std;
        iso.str_val = (max_p > 1e-30 && std::isfinite(min_p) && min_p >= 0.0)
            ? (std::clamp)(std::sqrt(min_p / max_p), 0.0, 1.0)
            : 0.0;
        iso.sal_um = 0.2 * (std::min)(wn * dx_eff, hn * dy_eff);
    }

    int sec_s = (prim_s + 18) % kHalf;
    double best_sec_p = -1.0;
    for (int s = 0; s < kHalf; ++s) {
        int d = std::abs(s - prim_s);
        if (d > kHalf / 2) d = kHalf - d;
        if (d >= 3 && iso.norm_power[static_cast<size_t>(s)] > best_sec_p) {
            best_sec_p = iso.norm_power[static_cast<size_t>(s)];
            sec_s = s;
        }
    }
    iso.secondary_deg = sec_s * 5.0;
    if (!std::isfinite(iso.std_deg)) iso.std_deg = 0.0;
    if (!std::isfinite(iso.secondary_deg)) iso.secondary_deg = 90.0;
    if (!std::isfinite(iso.str_val)) iso.str_val = 0.0;
    if (!std::isfinite(iso.sal_um)) iso.sal_um = 0.0;
    return iso;
}

inline ScaleSensStudy calc_scale_sens_study(const std::vector<double>& z, int nx, int ny, double dx, double dy) {
    ScaleSensStudy sc;
    if (nx < 4 || ny <= 0 || z.empty()) return sc;

    const double dx_s = (std::max)(dx, 1e-9);
    const double dy_s = (std::max)(dy, 1e-9);
    const double span_x = (nx - 1) * dx_s;
    const double span_y = (ny > 1) ? ((ny - 1) * dy_s) : span_x;
    const double span = (ny > 1) ? (std::min)(span_x, span_y) : span_x;
    const double s_min = (ny > 1) ? (std::min)(dx_s, dy_s) : dx_s;
    const double s_max = (std::max)(s_min * 2.0, span * 0.25);

    constexpr int kNumScales = 11;
    sc.scale_um.reserve(kNumScales);
    sc.rel_area.reserve(kNumScales);
    sc.log10_scale.reserve(kNumScales);
    sc.log10_excess_area.reserve(kNumScales);

    const double ratio = std::pow(s_max / s_min, 1.0 / (kNumScales - 1));
    for (int k = 0; k < kNumScales; ++k) {
        const double s = s_min * std::pow(ratio, static_cast<double>(k));
        double ra = 1.0;
        if (ny <= 1) {
            const int m = (std::max)(2, static_cast<int>(std::floor(span_x / s)) + 1);
            const double step_px = s / dx_s;
            double len_sum = 0.0, proj_sum = 0.0;
            for (int i = 0; i < m - 1; ++i) {
                const double fx0 = (std::min)(static_cast<double>(nx - 1), i * step_px);
                const double fx1 = (std::min)(static_cast<double>(nx - 1), (i + 1) * step_px);
                const double z0 = sample_bilinear(z, nx, 1, fx0, 0.0);
                const double z1 = sample_bilinear(z, nx, 1, fx1, 0.0);
                const double ds_um = (fx1 - fx0) * dx_s;
                if (std::isfinite(z0) && std::isfinite(z1) && ds_um > 1e-12) {
                    len_sum += std::hypot(ds_um, z1 - z0);
                    proj_sum += ds_um;
                }
            }
            if (proj_sum > 1e-12) ra = (std::max)(1.0, len_sum / proj_sum);
        } else {
            const int mx_full = (std::max)(2, static_cast<int>(std::floor(span_x / s)) + 1);
            const int my_full = (std::max)(2, static_cast<int>(std::floor(span_y / s)) + 1);
            const int stride_x = (mx_full > 160) ? (mx_full / 128) : 1;
            const int stride_y = (my_full > 160) ? (my_full / 128) : 1;
            const double step_px = s / dx_s;
            const double step_py = s / dy_s;
            double area_sum = 0.0, proj_sum = 0.0;

            for (int j = 0; j < my_full - 1; j += stride_y) {
                const double fy0 = (std::min)(static_cast<double>(ny - 1), j * step_py);
                const double fy1 = (std::min)(static_cast<double>(ny - 1), fy0 + step_py);
                const double sy_um = (fy1 - fy0) * dy_s;
                if (sy_um <= 1e-12) continue;
                for (int i = 0; i < mx_full - 1; i += stride_x) {
                    const double fx0 = (std::min)(static_cast<double>(nx - 1), i * step_px);
                    const double fx1 = (std::min)(static_cast<double>(nx - 1), fx0 + step_px);
                    const double sx_um = (fx1 - fx0) * dx_s;
                    if (sx_um <= 1e-12) continue;

                    const double z00 = sample_bilinear(z, nx, ny, fx0, fy0);
                    const double z10 = sample_bilinear(z, nx, ny, fx1, fy0);
                    const double z01 = sample_bilinear(z, nx, ny, fx0, fy1);
                    const double z11 = sample_bilinear(z, nx, ny, fx1, fy1);
                    if (!std::isfinite(z00) || !std::isfinite(z10) || !std::isfinite(z01) || !std::isfinite(z11)) continue;

                    const double gx1 = (z10 - z00) / sx_um;
                    const double gy1 = (z01 - z00) / sy_um;
                    const double gx2 = (z11 - z01) / sx_um;
                    const double gy2 = (z11 - z10) / sy_um;
                    const double cell_proj = sx_um * sy_um;
                    const double tri1 = 0.5 * cell_proj * std::sqrt(1.0 + gx1 * gx1 + gy1 * gy1);
                    const double tri2 = 0.5 * cell_proj * std::sqrt(1.0 + gx2 * gx2 + gy2 * gy2);
                    area_sum += (tri1 + tri2);
                    proj_sum += cell_proj;
                }
            }
            if (proj_sum > 1e-12) ra = (std::max)(1.0, area_sum / proj_sum);
        }

        sc.scale_um.push_back(s);
        sc.rel_area.push_back(ra);
        sc.log10_scale.push_back(std::log10((std::max)(s, 1e-12)));
        sc.log10_excess_area.push_back(std::log10((std::max)(ra - 1.0, 1e-9)));
    }

    // Enforce monotonic non-increasing envelope on log10(rel_area) vs scale? Keep raw rel_area, run OLS on log10(rel_area)
    const size_t n = sc.scale_um.size();
    if (n >= 2) {
        double sx_sum = 0.0, sy_sum = 0.0;
        for (size_t i = 0; i < n; ++i) {
            sx_sum += sc.log10_scale[i];
            sy_sum += std::log10(sc.rel_area[i]);
        }
        const double xm = sx_sum / static_cast<double>(n);
        const double ym = sy_sum / static_cast<double>(n);
        double sxx = 0.0, sxy = 0.0, syy = 0.0;
        for (size_t i = 0; i < n; ++i) {
            const double dx_i = sc.log10_scale[i] - xm;
            const double dy_i = std::log10(sc.rel_area[i]) - ym;
            sxx += dx_i * dx_i;
            sxy += dx_i * dy_i;
            syy += dy_i * dy_i;
        }
        double raw_slope = (sxx > 1e-18) ? (sxy / sxx) : 0.0;
        if (!std::isfinite(raw_slope)) raw_slope = 0.0;
        sc.reg_slope = (std::min)(0.0, raw_slope);
        sc.reg_intercept = std::isfinite(ym - sc.reg_slope * xm) ? (ym - sc.reg_slope * xm) : 0.0;
        sc.fractal_dim_ds = (std::clamp)(2.0 - sc.reg_slope, 2.0, 3.0);
        sc.r_squared = (sxx > 1e-18 && syy > 1e-18 && std::isfinite(sxy))
            ? (std::clamp)((sxy * sxy) / (sxx * syy), 0.0, 1.0)
            : 1.0;
        sc.smfc = std::isfinite(sc.reg_slope) ? (std::max)(0.0, -sc.reg_slope * 1000.0) : 0.0;

        const double excess0 = sc.rel_area.front() - 1.0;
        if (excess0 > 1e-6) {
            const double thr = 1.0 + 0.1 * excess0;
            sc.src_crossover_um = sc.scale_um.back();
            for (size_t i = 0; i + 1 < n; ++i) {
                if (sc.rel_area[i] >= thr && sc.rel_area[i + 1] <= thr) {
                    const double denom = sc.rel_area[i] - sc.rel_area[i + 1];
                    const double f = (denom > 1e-12) ? ((sc.rel_area[i] - thr) / denom) : 0.0;
                    sc.src_crossover_um = sc.scale_um[i] + (std::clamp)(f, 0.0, 1.0) * (sc.scale_um[i + 1] - sc.scale_um[i]);
                    break;
                }
            }
        } else {
            sc.src_crossover_um = sc.scale_um.front();
        }
        if (!std::isfinite(sc.src_crossover_um)) sc.src_crossover_um = sc.scale_um.front();
    }
    return sc;
}

inline HeightHistStudy calc_height_hist_study(const std::vector<double>& z) {
    HeightHistStudy hh;
    constexpr int kBins = 64;
    hh.bin_centers_um.resize(kBins, 0.0);
    hh.prob_pct.assign(kBins, 0.0);
    hh.gauss_fit_pct.assign(kBins, 0.0);

    const size_t stride = (z.size() > 262144ULL) ? ((z.size() + 262143ULL) / 262144ULL) : 1ULL;
    std::vector<double> valid;
    valid.reserve((z.size() + stride - 1ULL) / stride);
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    double sum = 0.0;
    for (size_t i = 0; i < z.size(); i += stride) {
        const double v = z[i];
        if (std::isfinite(v)) {
            valid.push_back(v);
            sum += v;
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (valid.empty()) return hh;

    const double n = static_cast<double>(valid.size());
    const double mean = sum / n;
    double m2 = 0.0, m3 = 0.0, m4 = 0.0;
    for (double v : valid) {
        const double d = v - mean;
        const double d2 = d * d;
        m2 += d2;
        m3 += d2 * d;
        m4 += d2 * d2;
    }
    m2 /= n;
    m3 /= n;
    m4 /= n;
    const double sq = std::sqrt((std::max)(m2, 0.0));

    hh.mean_um = mean;
    hh.std_sq_um = sq;
    hh.min_um = zmin;
    hh.max_um = zmax;
    if (sq > 1e-15) {
        const double sq3 = sq * sq * sq;
        hh.ssk = m3 / sq3;
        hh.sku = m4 / (sq3 * sq);
    } else {
        hh.ssk = 0.0;
        hh.sku = 3.0;
    }

    double lo = zmin, hi = zmax;
    if (hi - lo < 1e-12) {
        lo -= 0.5;
        hi += 0.5;
    }
    const double span = hi - lo;
    const double bin_w = span / kBins;
    for (int b = 0; b < kBins; ++b) {
        hh.bin_centers_um[static_cast<size_t>(b)] = lo + (b + 0.5) * bin_w;
    }

    std::vector<double> counts(kBins, 0.0);
    for (double v : valid) {
        const int b = (std::clamp)(static_cast<int>(std::floor((v - lo) / bin_w)), 0, kBins - 1);
        counts[static_cast<size_t>(b)] += 1.0;
    }

    const double inv_n = 100.0 / n;
    const double sigma = (sq > 1e-12) ? sq : (bin_w * 0.5);
    const double g_pref = 100.0 * bin_w / (sigma * std::sqrt(2.0 * kPi));
    for (int b = 0; b < kBins; ++b) {
        hh.prob_pct[static_cast<size_t>(b)] = counts[static_cast<size_t>(b)] * inv_n;
        const double dz = (hh.bin_centers_um[static_cast<size_t>(b)] - mean) / sigma;
        hh.gauss_fit_pct[static_cast<size_t>(b)] = g_pref * std::exp(-0.5 * dz * dz);
    }
    return hh;
}

inline void calc_acf_2d_fft(const StudiableGrid& grid, Acf2DStudy& out) {
    out = Acf2DStudy{};
    if (grid.empty() || grid.nx < 4 || grid.ny < 4) return;

    const int wn = (grid.nx >= 96) ? 128 : 64;
    const int hn = (grid.ny >= 96) ? 128 : 64;
    const double dx_s = (std::max)(grid.dx_um, 1e-9);
    const double dy_s = (std::max)(grid.dy_um, 1e-9);
    const double span_x = static_cast<double>(grid.nx - 1) * dx_s;
    const double span_y = static_cast<double>(grid.ny - 1) * dy_s;
    const double dx_eff = (std::max)(span_x / static_cast<double>(wn - 1), 1e-9);
    const double dy_eff = (std::max)(span_y / static_cast<double>(hn - 1), 1e-9);

    std::vector<double> ds(static_cast<size_t>(wn) * hn, std::numeric_limits<double>::quiet_NaN());
    double mean = 0.0;
    int vc = 0;
    for (int y = 0; y < hn; ++y) {
        const double fy = static_cast<double>(y) * (grid.ny - 1) / static_cast<double>(hn - 1);
        for (int x = 0; x < wn; ++x) {
            const double fx = static_cast<double>(x) * (grid.nx - 1) / static_cast<double>(wn - 1);
            const double v = sample_bilinear(grid.z_um, grid.nx, grid.ny, fx, fy);
            ds[static_cast<size_t>(y) * wn + x] = v;
            if (std::isfinite(v)) {
                mean += v;
                ++vc;
            }
        }
    }
    if (vc < 4) return;
    mean /= static_cast<double>(vc);

    double var_acc = 0.0;
    for (double v : ds) {
        if (std::isfinite(v)) {
            const double d = v - mean;
            var_acc += d * d;
        }
    }

    const int cx = wn / 2;
    const int cy = hn / 2;
    out.valid = true;
    out.nx = wn;
    out.ny = hn;
    out.max_lag_x_um = static_cast<double>(cx) * dx_eff;
    out.max_lag_y_um = static_cast<double>(cy) * dy_eff;
    out.r_map.assign(static_cast<size_t>(wn) * hn, 0.0f);

    double fft_std_deg = 0.0;
    if (var_acc <= 1e-18) {
        out.r_map[static_cast<size_t>(cy) * wn + cx] = 1.0f;
    } else {
        const size_t px = static_cast<size_t>(wn) * 2u;
        const size_t py = static_cast<size_t>(hn) * 2u;
        std::vector<std::complex<double>> gfft(px * py, std::complex<double>(0.0, 0.0));
        for (int y = 0; y < hn; ++y) {
            for (int x = 0; x < wn; ++x) {
                const double v = ds[static_cast<size_t>(y) * wn + x];
                if (std::isfinite(v)) {
                    gfft[static_cast<size_t>(y) * px + x] = std::complex<double>(v - mean, 0.0);
                }
            }
        }

        std::vector<std::complex<double>> row_buf(px);
        for (size_t y = 0; y < py; ++y) {
            std::copy(gfft.begin() + static_cast<ptrdiff_t>(y * px),
                      gfft.begin() + static_cast<ptrdiff_t>((y + 1) * px), row_buf.begin());
            fft_radix2(row_buf, false);
            std::copy(row_buf.begin(), row_buf.end(), gfft.begin() + static_cast<ptrdiff_t>(y * px));
        }
        std::vector<std::complex<double>> col_buf(py);
        for (size_t x = 0; x < px; ++x) {
            for (size_t y = 0; y < py; ++y) col_buf[y] = gfft[y * px + x];
            fft_radix2(col_buf, false);
            for (size_t y = 0; y < py; ++y) {
                gfft[y * px + x] = std::complex<double>(std::norm(col_buf[y]), 0.0);
            }
        }

        double ang_bins[180]{};
        for (size_t ky = 0; ky < py; ++ky) {
            const double fy = (ky <= py / 2 ? static_cast<double>(ky) : static_cast<double>(ky) - static_cast<double>(py)) / (py * dy_eff);
            for (size_t kx = 0; kx < px; ++kx) {
                if (kx == 0 && ky == 0) continue;
                const double fx = (kx <= px / 2 ? static_cast<double>(kx) : static_cast<double>(kx) - static_cast<double>(px)) / (px * dx_eff);
                const double p = gfft[ky * px + kx].real();
                const double ang = std::atan2(fx, -fy) * (180.0 / kPi);
                const int b = (static_cast<int>(std::llround(ang)) % 180 + 180) % 180;
                ang_bins[b] += p;
            }
        }
        int best_b = 0;
        for (int b = 1; b < 180; ++b) {
            if (ang_bins[b] > ang_bins[best_b]) best_b = b;
        }
        fft_std_deg = static_cast<double>(best_b);

        for (size_t x = 0; x < px; ++x) {
            for (size_t y = 0; y < py; ++y) col_buf[y] = gfft[y * px + x];
            fft_radix2(col_buf, true);
            for (size_t y = 0; y < py; ++y) gfft[y * px + x] = col_buf[y];
        }
        for (size_t y = 0; y < py; ++y) {
            std::copy(gfft.begin() + static_cast<ptrdiff_t>(y * px),
                      gfft.begin() + static_cast<ptrdiff_t>((y + 1) * px), row_buf.begin());
            fft_radix2(row_buf, true);
            std::copy(row_buf.begin(), row_buf.end(), gfft.begin() + static_cast<ptrdiff_t>(y * px));
        }

        const double r00 = gfft[0].real();
        if (!std::isfinite(r00) || r00 <= 1e-18) {
            out.r_map[static_cast<size_t>(cy) * wn + cx] = 1.0f;
        } else {
            for (int iy = 0; iy < hn; ++iy) {
                const int sy_i = iy - cy;
                const size_t ky = static_cast<size_t>((sy_i + static_cast<int>(py)) % static_cast<int>(py));
                for (int ix = 0; ix < wn; ++ix) {
                    const int sx_i = ix - cx;
                    const size_t kx = static_cast<size_t>((sx_i + static_cast<int>(px)) % static_cast<int>(px));
                    double rv = gfft[ky * px + kx].real() / r00;
                    if (!std::isfinite(rv)) rv = 0.0;
                    out.r_map[static_cast<size_t>(iy) * wn + ix] = static_cast<float>((std::clamp)(rv, -1.0, 1.0));
                }
            }
            out.r_map[static_cast<size_t>(cy) * wn + cx] = 1.0f;
        }
    }

    auto sample_r_map = [&](double fx, double fy) -> double {
        const double ux = (std::clamp)(fx, 0.0, static_cast<double>(wn - 1));
        const double uy = (std::clamp)(fy, 0.0, static_cast<double>(hn - 1));
        const int x0 = (std::clamp)(static_cast<int>(std::floor(ux)), 0, wn - 1);
        const int y0 = (std::clamp)(static_cast<int>(std::floor(uy)), 0, hn - 1);
        const int x1 = (std::min)(wn - 1, x0 + 1);
        const int y1 = (std::min)(hn - 1, y0 + 1);
        const double tx = ux - x0;
        const double ty = uy - y0;
        const double r00 = out.r_map[static_cast<size_t>(y0) * wn + x0];
        const double r10 = out.r_map[static_cast<size_t>(y0) * wn + x1];
        const double r01 = out.r_map[static_cast<size_t>(y1) * wn + x0];
        const double r11 = out.r_map[static_cast<size_t>(y1) * wn + x1];
        return (1.0 - ty) * ((1.0 - tx) * r00 + tx * r10) + ty * ((1.0 - tx) * r01 + tx * r11);
    };

    const double dr = 0.5 * (std::min)(dx_eff, dy_eff);
    const double max_rx = static_cast<double>(cx - 1) * dx_eff;
    const double max_ry = static_cast<double>(cy - 1) * dy_eff;
    double r_min = std::numeric_limits<double>::infinity();
    double r_max = 0.0;
    double min_ang_deg = 0.0;
    double max_ang_deg = 0.0;
    out.contour_02_um.reserve(72);

    for (int k = 0; k < 72; ++k) {
        const double deg = static_cast<double>(k) * 5.0;
        const double rad = deg * (kPi / 180.0);
        const double ct = std::cos(rad);
        const double st = std::sin(rad);
        const double tx_lim = (std::abs(ct) > 1e-9) ? (max_rx / std::abs(ct)) : 1e30;
        const double ty_lim = (std::abs(st) > 1e-9) ? (max_ry / std::abs(st)) : 1e30;
        const double r_lim = (std::max)(dr, (std::min)(tx_lim, ty_lim));

        double prev_r = 0.0;
        double prev_v = 1.0;
        double r_cross = r_lim;
        for (double r = dr; r <= r_lim + 1e-12; r += dr) {
            const double rr = (std::min)(r, r_lim);
            const double v = sample_r_map(static_cast<double>(cx) + (rr * ct) / dx_eff,
                                          static_cast<double>(cy) + (rr * st) / dy_eff);
            if (v <= 0.2) {
                const double denom = prev_v - v;
                const double f = (denom > 1e-12) ? ((prev_v - 0.2) / denom) : 0.0;
                r_cross = prev_r + (std::clamp)(f, 0.0, 1.0) * (rr - prev_r);
                break;
            }
            prev_r = rr;
            prev_v = v;
        }
        out.contour_02_um.emplace_back(static_cast<float>(r_cross * ct), static_cast<float>(r_cross * st));
        if (r_cross < r_min) { r_min = r_cross; min_ang_deg = deg; }
        if (r_cross > r_max) { r_max = r_cross; max_ang_deg = deg; }
    }

    if (!std::isfinite(r_min)) r_min = 0.0;
    out.sal_um = r_min;
    out.max_decay_um = r_max;
    out.sal_angle_deg = min_ang_deg;
    out.str_val = (r_max > 1e-9) ? (std::clamp)(r_min / r_max, 0.0, 1.0) : 0.0;
    if (r_max > r_min + 1e-6) {
        double sd = std::fmod(max_ang_deg, 180.0);
        if (sd < 0.0) sd += 180.0;
        out.std_deg = sd;
    } else {
        out.std_deg = fft_std_deg;
    }
    if (!std::isfinite(out.sal_um)) out.sal_um = 0.0;
    if (!std::isfinite(out.max_decay_um)) out.max_decay_um = 0.0;
    if (!std::isfinite(out.str_val)) out.str_val = 0.0;
    if (!std::isfinite(out.std_deg)) out.std_deg = 0.0;
    if (!std::isfinite(out.sal_angle_deg)) out.sal_angle_deg = 0.0;
}

inline MaskPreviewStats ComputeMaskStatsPreview(
    const StudiableGrid& grid,
    const std::vector<uint8_t>& nmp_mask
) {
    MaskPreviewStats st;
    if (grid.empty()) return st;
    const size_t n = grid.z_um.size();
    st.total_pts = static_cast<int>(n);
    const double* pz = grid.z_um.data();
    const uint8_t* pm = nmp_mask.empty() ? nullptr : nmp_mask.data();
    const size_t mn = nmp_mask.size();

    size_t b_cnt = 0, a_cnt = 0;
    double b_sum = 0.0, a_sum = 0.0;
    double b_min = std::numeric_limits<double>::infinity();
    double b_max = -std::numeric_limits<double>::infinity();
    double a_min = std::numeric_limits<double>::infinity();
    double a_max = -std::numeric_limits<double>::infinity();
    int masked_cnt = 0;

    for (size_t i = 0; i < n; ++i) {
        const bool is_masked = (pm != nullptr && i < mn && pm[i] != 0);
        if (is_masked) ++masked_cnt;
        const double v = pz[i];
        if (!std::isfinite(v)) continue;
        ++b_cnt;
        b_sum += v;
        if (v < b_min) b_min = v;
        if (v > b_max) b_max = v;
        if (!is_masked) {
            ++a_cnt;
            a_sum += v;
            if (v < a_min) a_min = v;
            if (v > a_max) a_max = v;
        }
    }

    st.masked_pts = masked_cnt;
    st.before_valid_pct = 100.0 * static_cast<double>(b_cnt) / static_cast<double>(n);
    st.after_valid_pct = 100.0 * static_cast<double>(a_cnt) / static_cast<double>(n);
    if (b_cnt == 0 && a_cnt == 0) return st;

    const double b_mean = (b_cnt > 0) ? (b_sum / static_cast<double>(b_cnt)) : 0.0;
    const double a_mean = (a_cnt > 0) ? (a_sum / static_cast<double>(a_cnt)) : 0.0;
    double b_sa = 0.0, b_sq = 0.0, a_sa = 0.0, a_sq = 0.0;

    for (size_t i = 0; i < n; ++i) {
        const double v = pz[i];
        if (!std::isfinite(v)) continue;
        const double db = v - b_mean;
        b_sa += std::abs(db);
        b_sq += db * db;
        const bool is_masked = (pm != nullptr && i < mn && pm[i] != 0);
        if (!is_masked) {
            const double da = v - a_mean;
            a_sa += std::abs(da);
            a_sq += da * da;
        }
    }

    if (b_cnt > 0) {
        st.before_sa = b_sa / static_cast<double>(b_cnt);
        st.before_sq = std::sqrt(b_sq / static_cast<double>(b_cnt));
        st.before_sz = (std::max)(0.0, b_max - b_min);
    }
    if (a_cnt > 0) {
        st.after_sa = a_sa / static_cast<double>(a_cnt);
        st.after_sq = std::sqrt(a_sq / static_cast<double>(a_cnt));
        st.after_sz = (std::max)(0.0, a_max - a_min);
    }
    return st;
}

inline void calc_waterfall_study(
    const StudiableGrid& grid,
    const PipelineConfig& cfg,
    WaterfallStudy& out
) {
    out = WaterfallStudy{};
    if (grid.empty() || grid.nx < 10 || grid.ny < 5) return;

    static constexpr double kYFracs[5] = {0.15, 0.325, 0.50, 0.675, 0.85};
    const double dx_s = (std::max)(grid.dx_um, 1e-9);
    const double dy_s = (std::max)(grid.dy_um, 1e-9);
    const int n = grid.nx;
    const int i1 = (std::clamp)(static_cast<int>(std::llround(cfg.step_x1 * (n - 1))), 2, n - 4);
    const int i2 = (std::clamp)(static_cast<int>(std::llround(cfg.step_x2 * (n - 1))), i1 + 2, n - 2);

    out.profiles.reserve(5);
    for (int k = 0; k < 5; ++k) {
        WaterfallProfileItem item;
        item.y_frac = kYFracs[k];
        const int iy = (std::clamp)(static_cast<int>(std::llround(item.y_frac * (grid.ny - 1))), 0, grid.ny - 1);
        item.y_um = static_cast<double>(iy) * dy_s;
        item.x_um.resize(static_cast<size_t>(n));
        item.z_um.resize(static_cast<size_t>(n));

        const double* row = grid.z_um.data() + static_cast<size_t>(iy) * n;
        double sum = 0.0;
        int vc = 0;
        for (int x = 0; x < n; ++x) {
            item.x_um[static_cast<size_t>(x)] = static_cast<double>(x) * dx_s;
            const double v = row[x];
            item.z_um[static_cast<size_t>(x)] = v;
            if (std::isfinite(v)) {
                sum += v;
                ++vc;
            }
        }
        if (vc > 0) {
            const double mean = sum / static_cast<double>(vc);
            double sa_acc = 0.0;
            for (int x = 0; x < n; ++x) {
                if (std::isfinite(row[x])) sa_acc += std::abs(row[x] - mean);
            }
            item.ra_um = sa_acc / static_cast<double>(vc);
        }

        auto seg_mean = [&](int a, int b) {
            double s = 0.0;
            int c = 0;
            for (int x = a; x < b; ++x) {
                if (std::isfinite(row[x])) { s += row[x]; ++c; }
            }
            return (c > 0) ? (s / static_cast<double>(c)) : 0.0;
        };
        const double l_mean = seg_mean(0, i1);
        const double c_mean = seg_mean(i1, i2);
        const double r_mean = seg_mean(i2, n);
        item.step_h_um = std::abs(c_mean - 0.5 * (l_mean + r_mean));
        if (!std::isfinite(item.ra_um)) item.ra_um = 0.0;
        if (!std::isfinite(item.step_h_um)) item.step_h_um = 0.0;
        out.profiles.push_back(std::move(item));
    }

    double ra_sum = 0.0, sh_sum = 0.0;
    double sh_min = out.profiles[0].step_h_um;
    double sh_max = out.profiles[0].step_h_um;
    for (const auto& p : out.profiles) {
        ra_sum += p.ra_um;
        sh_sum += p.step_h_um;
        if (p.step_h_um < sh_min) sh_min = p.step_h_um;
        if (p.step_h_um > sh_max) sh_max = p.step_h_um;
    }
    out.ra_mean = ra_sum / 5.0;
    out.step_h_mean = sh_sum / 5.0;
    out.step_h_range = (std::max)(0.0, sh_max - sh_min);

    double ra_sq = 0.0, sh_sq = 0.0;
    for (const auto& p : out.profiles) {
        const double dr = p.ra_um - out.ra_mean;
        const double ds = p.step_h_um - out.step_h_mean;
        ra_sq += dr * dr;
        sh_sq += ds * ds;
    }
    out.ra_std = std::sqrt((std::max)(0.0, ra_sq / 4.0));
    out.step_h_std = std::sqrt((std::max)(0.0, sh_sq / 4.0));
    out.uniformity_pct = (std::clamp)(
        100.0 * (1.0 - out.step_h_std / (std::max)(std::abs(out.step_h_mean), 1e-6)),
        0.0, 100.0
    );
    out.valid = true;
}

inline void calc_lead_twist_study(const StudiableGrid& grid, LeadTwistStudy& out) {
    out = LeadTwistStudy{};
    if (grid.empty() || grid.nx < 8 || grid.ny < 8) return;

    const double dx_s = (std::max)(grid.dx_um, 1e-9);
    const double dy_s = (std::max)(grid.dy_um, 1e-9);
    const double span_x = static_cast<double>(grid.nx - 1) * dx_s;
    const double span_y = static_cast<double>(grid.ny - 1) * dy_s;

    const int wn = (std::min)(grid.nx, 128);
    const int hn = (std::min)(grid.ny, 128);
    const double dx_eff = (std::max)(span_x / static_cast<double>(wn - 1), 1e-9);
    const double dy_eff = (std::max)(span_y / static_cast<double>(hn - 1), 1e-9);

    std::vector<double> ds(static_cast<size_t>(wn) * hn, std::numeric_limits<double>::quiet_NaN());
    double Sxx = 0.0, Sxy = 0.0, Sx = 0.0, Syy = 0.0, Sy = 0.0, S1 = 0.0;
    double Sxz = 0.0, Syz = 0.0, Sz = 0.0;
    for (int y = 0; y < hn; ++y) {
        const double fy = static_cast<double>(y) * (grid.ny - 1) / static_cast<double>(hn - 1);
        const double py = static_cast<double>(y) * dy_eff;
        for (int x = 0; x < wn; ++x) {
            const double fx = static_cast<double>(x) * (grid.nx - 1) / static_cast<double>(wn - 1);
            const double v = sample_bilinear(grid.z_um, grid.nx, grid.ny, fx, fy);
            ds[static_cast<size_t>(y) * wn + x] = v;
            if (!std::isfinite(v)) continue;
            const double px_u = static_cast<double>(x) * dx_eff;
            Sxx += px_u * px_u; Sxy += px_u * py; Sx += px_u;
            Syy += py * py; Sy += py; S1 += 1.0;
            Sxz += px_u * v; Syz += py * v; Sz += v;
        }
    }

    out.harmonic_orders.resize(12);
    out.harmonic_energy_pct.assign(12, 0.0);
    for (int k = 0; k < 12; ++k) out.harmonic_orders[static_cast<size_t>(k)] = k + 1;

    if (S1 < 16.0) return;

    // Plane detrend
    double pa = 0.0, pb = 0.0, pc = Sz / S1;
    double M[3][4] = {
        {Sxx, Sxy, Sx, Sxz},
        {Sxy, Syy, Sy, Syz},
        {Sx,  Sy,  S1, Sz}
    };
    bool plane_ok = true;
    for (int col = 0; col < 3; ++col) {
        int piv = col;
        for (int r = col + 1; r < 3; ++r) if (std::abs(M[r][col]) > std::abs(M[piv][col])) piv = r;
        if (std::abs(M[piv][col]) < 1e-18) { plane_ok = false; break; }
        if (piv != col) for (int c = col; c < 4; ++c) std::swap(M[col][c], M[piv][c]);
        const double inv = 1.0 / M[col][col];
        for (int c = col; c < 4; ++c) M[col][c] *= inv;
        for (int r = 0; r < 3; ++r) {
            if (r == col) continue;
            const double f = M[r][col];
            for (int c = col; c < 4; ++c) M[r][c] -= f * M[col][c];
        }
    }
    if (plane_ok && std::isfinite(M[0][3]) && std::isfinite(M[1][3]) && std::isfinite(M[2][3])) {
        pa = M[0][3]; pb = M[1][3]; pc = M[2][3];
    }

    double var_acc = 0.0;
    for (int y = 0; y < hn; ++y) {
        const double py = static_cast<double>(y) * dy_eff;
        for (int x = 0; x < wn; ++x) {
            const size_t idx = static_cast<size_t>(y) * wn + x;
            if (!std::isfinite(ds[idx])) continue;
            const double res = ds[idx] - (pa * (static_cast<double>(x) * dx_eff) + pb * py + pc);
            ds[idx] = res;
            var_acc += res * res;
        }
    }
    out.valid = true;
    if (var_acc <= 1e-18) {
        return; // flat zero-variance surface
    }

    constexpr size_t px = 256u;
    constexpr size_t py = 256u;
    std::vector<double> hann_x(static_cast<size_t>(wn)), hann_y(static_cast<size_t>(hn));
    for (int x = 0; x < wn; ++x) hann_x[static_cast<size_t>(x)] = 0.5 * (1.0 - std::cos(2.0 * kPi * x / (std::max)(1, wn - 1)));
    for (int y = 0; y < hn; ++y) hann_y[static_cast<size_t>(y)] = 0.5 * (1.0 - std::cos(2.0 * kPi * y / (std::max)(1, hn - 1)));

    std::vector<std::complex<double>> gfft(px * py, std::complex<double>(0.0, 0.0));
    for (int y = 0; y < hn; ++y) {
        for (int x = 0; x < wn; ++x) {
            const double v = ds[static_cast<size_t>(y) * wn + x];
            if (std::isfinite(v)) {
                gfft[static_cast<size_t>(y) * px + x] =
                    std::complex<double>(v * hann_x[static_cast<size_t>(x)] * hann_y[static_cast<size_t>(y)], 0.0);
            }
        }
    }

    std::vector<std::complex<double>> row_buf(px);
    for (size_t y = 0; y < py; ++y) {
        std::copy(gfft.begin() + static_cast<ptrdiff_t>(y * px),
                  gfft.begin() + static_cast<ptrdiff_t>((y + 1) * px), row_buf.begin());
        fft_radix2(row_buf, false);
        std::copy(row_buf.begin(), row_buf.end(), gfft.begin() + static_cast<ptrdiff_t>(y * px));
    }
    std::vector<std::complex<double>> col_buf(py);
    for (size_t x = 0; x < px; ++x) {
        for (size_t y = 0; y < py; ++y) col_buf[y] = gfft[y * px + x];
        fft_radix2(col_buf, false);
        for (size_t y = 0; y < py; ++y) gfft[y * px + x] = col_buf[y];
    }

    std::vector<double> pwr(px * py, 0.0);
    for (size_t i = 0; i < px * py; ++i) pwr[i] = std::norm(gfft[i]);

    // Locate dominant peak in upper half-plane skipping DC Hann sidelobe
    size_t pkx = 1, pky = 0;
    double best_p = -1.0;
    double total_ac_pow = 0.0;
    for (size_t ky = 0; ky <= py / 2; ++ky) {
        const double sky = static_cast<double>(ky);
        for (size_t kx = 0; kx < px; ++kx) {
            if (ky == 0 && kx > px / 2) continue;
            if (ky == 0 && kx == 0) continue;
            const double skx = (kx <= px / 2) ? static_cast<double>(kx) : (static_cast<double>(kx) - static_cast<double>(px));
            const double p = pwr[ky * px + kx];
            if (std::hypot(skx, sky) < 2.2) continue;
            total_ac_pow += p;
            if (p > best_p) {
                best_p = p;
                pkx = kx;
                pky = ky;
            }
        }
    }
    if (best_p <= 1e-24 || total_ac_pow <= 1e-24) {
        return;
    }

    // 3x3 energy centroid sub-bin refinement around (pkx, pky)
    double wsum = 0.0, dkx_sum = 0.0, dky_sum = 0.0;
    for (int dyi = -1; dyi <= 1; ++dyi) {
        const size_t nky = static_cast<size_t>((static_cast<int>(pky) + dyi + static_cast<int>(py)) % static_cast<int>(py));
        for (int dxi = -1; dxi <= 1; ++dxi) {
            const size_t nkx = static_cast<size_t>((static_cast<int>(pkx) + dxi + static_cast<int>(px)) % static_cast<int>(px));
            const double p = pwr[nky * px + nkx];
            wsum += p;
            dkx_sum += static_cast<double>(dxi) * p;
            dky_sum += static_cast<double>(dyi) * p;
        }
    }
    const double base_skx = (pkx <= px / 2) ? static_cast<double>(pkx) : (static_cast<double>(pkx) - static_cast<double>(px));
    const double base_sky = (pky <= py / 2) ? static_cast<double>(pky) : (static_cast<double>(pky) - static_cast<double>(py));
    const double skx_sub = base_skx + ((wsum > 0.0) ? (dkx_sum / wsum) : 0.0);
    const double sky_sub = base_sky + ((wsum > 0.0) ? (dky_sum / wsum) : 0.0);

    double fx_peak = skx_sub / (static_cast<double>(px) * dx_eff);
    double fy_peak = sky_sub / (static_cast<double>(py) * dy_eff);
    if (fy_peak < 0.0 || (std::abs(fy_peak) < 1e-12 && fx_peak < 0.0)) {
        fx_peak = -fx_peak;
        fy_peak = -fy_peak;
    }
    const double f_mag = std::hypot(fx_peak, fy_peak);
    if (f_mag <= 1e-12) return;

    out.dr_um = 1.0 / f_mag;
    double ang = std::atan2(-fx_peak, fy_peak) * (180.0 / kPi);
    while (ang >= 90.0) ang -= 180.0;
    while (ang < -90.0) ang += 180.0;
    out.twist_angle_deg = ang;

    out.threads_per_rev = (std::abs(fy_peak) * span_y >= 0.1)
        ? (std::abs(fy_peak) * span_y)
        : (std::abs(fx_peak) * span_x);

    // Phase-locked folding (32 bins) on detrended grid to extract peak-to-valley depth dt_um
    constexpr int kPhaseBins = 32;
    double bin_sum[kPhaseBins]{};
    int bin_cnt[kPhaseBins]{};
    for (int y = 0; y < hn; ++y) {
        const double py_u = static_cast<double>(y) * dy_eff;
        for (int x = 0; x < wn; ++x) {
            const double v = ds[static_cast<size_t>(y) * wn + x];
            if (!std::isfinite(v)) continue;
            const double px_u = static_cast<double>(x) * dx_eff;
            double ph = std::fmod(px_u * fx_peak + py_u * fy_peak, 1.0);
            if (ph < 0.0) ph += 1.0;
            const int b = (std::clamp)(static_cast<int>(std::floor(ph * kPhaseBins)), 0, kPhaseBins - 1);
            bin_sum[b] += v;
            ++bin_cnt[b];
        }
    }
    double ph_min = std::numeric_limits<double>::infinity();
    double ph_max = -std::numeric_limits<double>::infinity();
    for (int b = 0; b < kPhaseBins; ++b) {
        if (bin_cnt[b] > 0) {
            const double m = bin_sum[b] / static_cast<double>(bin_cnt[b]);
            if (m < ph_min) ph_min = m;
            if (m > ph_max) ph_max = m;
        }
    }
    out.dt_um = (std::isfinite(ph_min) && std::isfinite(ph_max)) ? (std::max)(0.0, ph_max - ph_min) : 0.0;

    // Anisotropy ratio within +/- 15 deg sector around wavevector direction
    const double ux = fx_peak / f_mag;
    const double uy = fy_peak / f_mag;
    const double cos15 = std::cos(15.0 * kPi / 180.0);
    double cone_pow = 0.0;
    for (size_t ky = 0; ky <= py / 2; ++ky) {
        const double fy = static_cast<double>(ky) / (static_cast<double>(py) * dy_eff);
        for (size_t kx = 0; kx < px; ++kx) {
            if (ky == 0 && kx > px / 2) continue;
            if (ky == 0 && kx == 0) continue;
            const double skx = (kx <= px / 2) ? static_cast<double>(kx) : (static_cast<double>(kx) - static_cast<double>(px));
            if (std::hypot(skx, static_cast<double>(ky)) < 2.2) continue;
            const double fx = skx / (static_cast<double>(px) * dx_eff);
            const double fm = std::hypot(fx, fy);
            if (fm > 1e-12) {
                const double dp = std::abs((fx * ux + fy * uy) / fm);
                if (dp >= cos15) cone_pow += pwr[ky * px + kx];
            }
        }
    }
    out.anisotropy_ratio = (std::clamp)(cone_pow / total_ac_pow, 0.0, 1.0);
    out.lead32_active = (out.anisotropy_ratio >= 0.25 && out.dt_um > 1e-9);

    // 1..12 harmonic order energy breakdown (%)
    const double nyq_x = 0.5 / dx_eff;
    const double nyq_y = 0.5 / dy_eff;
    double h_sum = 0.0;
    for (int m = 1; m <= 12; ++m) {
        const double hfx = static_cast<double>(m) * fx_peak;
        const double hfy = static_cast<double>(m) * fy_peak;
        if (std::abs(hfx) > nyq_x || std::abs(hfy) > nyq_y) {
            out.harmonic_energy_pct[static_cast<size_t>(m - 1)] = 0.0;
            continue;
        }
        const int ikx = static_cast<int>(std::llround(hfx * static_cast<double>(px) * dx_eff));
        const int iky = static_cast<int>(std::llround(hfy * static_cast<double>(py) * dy_eff));
        double ep = 0.0;
        for (int dyi = -1; dyi <= 1; ++dyi) {
            const size_t nky = static_cast<size_t>((iky + dyi + static_cast<int>(py) * 4) % static_cast<int>(py));
            for (int dxi = -1; dxi <= 1; ++dxi) {
                const size_t nkx = static_cast<size_t>((ikx + dxi + static_cast<int>(px) * 4) % static_cast<int>(px));
                ep += pwr[nky * px + nkx];
            }
        }
        out.harmonic_energy_pct[static_cast<size_t>(m - 1)] = ep;
        h_sum += ep;
    }
    if (h_sum > 1e-24) {
        for (double& v : out.harmonic_energy_pct) v = (v / h_sum) * 100.0;
    }

    if (!std::isfinite(out.twist_angle_deg)) out.twist_angle_deg = 0.0;
    if (!std::isfinite(out.dr_um)) out.dr_um = 0.0;
    if (!std::isfinite(out.dt_um)) out.dt_um = 0.0;
    if (!std::isfinite(out.threads_per_rev)) out.threads_per_rev = 0.0;
    if (!std::isfinite(out.anisotropy_ratio)) out.anisotropy_ratio = 0.0;
}

// ============================================================================
// Pure-C++ Metrology Operators (MountainsLab 11 Pipeline)
// ============================================================================

inline void op_rotate_90(StudiableGrid& g) {
    if (g.nx <= 0 || g.ny <= 0 || g.z_um.empty()) return;
    int old_nx = g.nx, old_ny = g.ny;
    std::vector<double> out(static_cast<size_t>(old_nx) * old_ny);
    for (int y = 0; y < old_ny; ++y) {
        for (int x = 0; x < old_nx; ++x) {
            int nx2 = old_ny;
            int new_x = old_ny - 1 - y;
            int new_y = x;
            out[static_cast<size_t>(new_y) * nx2 + new_x] = g.z_um[static_cast<size_t>(y) * old_nx + x];
        }
    }
    g.z_um.swap(out);
    std::swap(g.nx, g.ny);
    std::swap(g.dx_um, g.dy_um);
    if (g.ny <= 1) { g.studiable_type = 1; g.type_label = L"Profile (2D)"; }
    else { g.studiable_type = 2; g.type_label = L"Surface (3D)"; }
}

inline void op_rotate_ccw90(StudiableGrid& g) {
    if (g.nx <= 0 || g.ny <= 0 || g.z_um.empty()) return;
    int old_nx = g.nx, old_ny = g.ny;
    std::vector<double> out(static_cast<size_t>(old_nx) * old_ny);
    for (int y = 0; y < old_ny; ++y) {
        for (int x = 0; x < old_nx; ++x) {
            int nx2 = old_ny;
            int new_x = y;
            int new_y = old_nx - 1 - x;
            out[static_cast<size_t>(new_y) * nx2 + new_x] = g.z_um[static_cast<size_t>(y) * old_nx + x];
        }
    }
    g.z_um.swap(out);
    std::swap(g.nx, g.ny);
    std::swap(g.dx_um, g.dy_um);
    if (g.ny <= 1) { g.studiable_type = 1; g.type_label = L"Profile (2D)"; }
    else { g.studiable_type = 2; g.type_label = L"Surface (3D)"; }
}

inline void op_flip_x(StudiableGrid& g) {
    if (g.nx <= 1 || g.ny <= 0) return;
    for (int y = 0; y < g.ny; ++y) {
        double* row = g.z_um.data() + static_cast<size_t>(y) * g.nx;
        std::reverse(row, row + g.nx);
    }
}

inline void op_flip_y(StudiableGrid& g) {
    if (g.nx <= 0 || g.ny <= 1) return;
    for (int y = 0; y < g.ny / 2; ++y) {
        double* r1 = g.z_um.data() + static_cast<size_t>(y) * g.nx;
        double* r2 = g.z_um.data() + static_cast<size_t>(g.ny - 1 - y) * g.nx;
        std::swap_ranges(r1, r1 + g.nx, r2);
    }
}

inline void op_z_scale_offset(std::vector<double>& z, double scale_z, double offset_um, bool zero_min) {
    double zmin = 0.0;
    if (zero_min) {
        zmin = std::numeric_limits<double>::infinity();
        for (double v : z) if (std::isfinite(v) && v < zmin) zmin = v;
        if (!std::isfinite(zmin)) zmin = 0.0;
    }
    for (double& v : z) {
        if (std::isfinite(v)) {
            double vv = zero_min ? (v - zmin) : v;
            v = vv * scale_z + offset_um;
        }
    }
}

inline void op_invert_z(std::vector<double>& z) {
    for (double& v : z) {
        if (std::isfinite(v)) v = -v;
    }
}

inline void op_level_plane_fallback(std::vector<double>& z, int nx, int ny, double dx, double dy) {
    if (nx < 2 || ny <= 0 || z.empty()) return;
    const double dx_s = (std::max)(dx, 1e-12);
    const double dy_s = (std::max)(dy, 1e-12);
    double Sxx = 0, Sxy = 0, Sx = 0, Syy = 0, Sy = 0, S1 = 0;
    double Sxz = 0, Syz = 0, Sz = 0;
    for (int y = 0; y < ny; ++y) {
        const double py = y * dy_s;
        for (int x = 0; x < nx; ++x) {
            const double v = z[static_cast<size_t>(y) * nx + x];
            if (!std::isfinite(v)) continue;
            const double px = x * dx_s;
            Sxx += px * px; Sxy += px * py; Sx += px;
            Syy += py * py; Sy += py; S1 += 1.0;
            Sxz += px * v; Syz += py * v; Sz += v;
        }
    }
    if (S1 < 2.0) return;
    if (ny <= 1 || S1 < 3.0) {
        const double denom = Sxx - (Sx * Sx) / S1;
        const double a = (std::abs(denom) > 1e-18) ? ((Sxz - Sx * Sz / S1) / denom) : 0.0;
        const double c = (Sz - a * Sx) / S1;
        if (!std::isfinite(a) || !std::isfinite(c)) return;
        for (int x = 0; x < nx; ++x) {
            if (std::isfinite(z[static_cast<size_t>(x)])) z[static_cast<size_t>(x)] -= (a * (x * dx_s) + c);
        }
        return;
    }
    double M[3][4] = {
        {Sxx, Sxy, Sx, Sxz},
        {Sxy, Syy, Sy, Syz},
        {Sx,  Sy,  S1, Sz}
    };
    bool ok = true;
    for (int col = 0; col < 3; ++col) {
        int piv = col;
        for (int r = col + 1; r < 3; ++r) if (std::abs(M[r][col]) > std::abs(M[piv][col])) piv = r;
        if (std::abs(M[piv][col]) < 1e-18) { ok = false; break; }
        if (piv != col) for (int c = col; c < 4; ++c) std::swap(M[col][c], M[piv][c]);
        const double inv = 1.0 / M[col][col];
        for (int c = col; c < 4; ++c) M[col][c] *= inv;
        for (int r = 0; r < 3; ++r) {
            if (r == col) continue;
            const double f = M[r][col];
            for (int c = col; c < 4; ++c) M[r][c] -= f * M[col][c];
        }
    }
    if (!ok || !std::isfinite(M[0][3]) || !std::isfinite(M[1][3]) || !std::isfinite(M[2][3])) {
        const double mean = Sz / S1;
        if (std::isfinite(mean)) {
            for (double& v : z) if (std::isfinite(v)) v -= mean;
        }
        return;
    }
    const double a = M[0][3], b = M[1][3], c = M[2][3];
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            const double py = y * dy_s;
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (std::isfinite(z[idx])) z[idx] -= (a * (x * dx_s) + b * py + c);
            }
        }
    });
}

inline void op_level_plane_ex(
    std::vector<double>& z,
    int nx,
    int ny,
    double dx,
    double dy,
    int method = 0,     // 0=LSPL, 1=MZPL, 2=3-Point
    int roi_mode = 0,   // 0=Full, 1=Exclude ROI, 2=Include ROI
    double x0_pct = 0.0,
    double y0_pct = 0.0,
    double x1_pct = 100.0,
    double y1_pct = 100.0,
    const double* pts3 = nullptr,
    bool sub_mean = true
) {
    if (nx < 2 || ny <= 0 || z.empty()) return;
    const double dx_s = (std::max)(dx, 1e-12);
    const double dy_s = (std::max)(dy, 1e-12);
    const double lx0 = (std::min)(x0_pct, x1_pct) / 100.0;
    const double lx1 = (std::max)(x0_pct, x1_pct) / 100.0;
    const double ly0 = (std::min)(y0_pct, y1_pct) / 100.0;
    const double ly1 = (std::max)(y0_pct, y1_pct) / 100.0;

    auto in_roi = [&](int x, int y) -> bool {
        if (roi_mode == 0) return true;
        const double fx = (nx > 1) ? (static_cast<double>(x) / static_cast<double>(nx - 1)) : 0.0;
        const double fy = (ny > 1) ? (static_cast<double>(y) / static_cast<double>(ny - 1)) : 0.0;
        const bool inside = (fx >= lx0 && fx <= lx1 && fy >= ly0 && fy <= ly1);
        return (roi_mode == 2) ? inside : !inside;
    };

    double Sxx = 0, Sxy = 0, Sx = 0, Syy = 0, Sy = 0, S1 = 0, Sxz = 0, Syz = 0, Sz = 0;
    for (int y = 0; y < ny; ++y) {
        const double py = y * dy_s;
        for (int x = 0; x < nx; ++x) {
            const double v = z[static_cast<size_t>(y) * nx + x];
            if (!std::isfinite(v) || !in_roi(x, y)) continue;
            const double px = x * dx_s;
            Sxx += px * px; Sxy += px * py; Sx += px;
            Syy += py * py; Sy += py; S1 += 1.0;
            Sxz += px * v; Syz += py * v; Sz += v;
        }
    }
    if (S1 < 3.0) {
        op_level_plane_fallback(z, nx, ny, dx, dy);
        return;
    }

    double a = 0.0, b = 0.0, c = Sz / S1;
    if (ny <= 1) {
        const double denom = Sxx - (Sx * Sx) / S1;
        a = (std::abs(denom) > 1e-18) ? ((Sxz - Sx * Sz / S1) / denom) : 0.0;
        c = (Sz - a * Sx) / S1;
    } else {
        double M[3][4] = {
            {Sxx, Sxy, Sx, Sxz},
            {Sxy, Syy, Sy, Syz},
            {Sx,  Sy,  S1, Sz}
        };
        bool ok = true;
        for (int col = 0; col < 3; ++col) {
            int piv = col;
            for (int r = col + 1; r < 3; ++r) if (std::abs(M[r][col]) > std::abs(M[piv][col])) piv = r;
            if (std::abs(M[piv][col]) < 1e-18) { ok = false; break; }
            if (piv != col) for (int k = col; k < 4; ++k) std::swap(M[col][k], M[piv][k]);
            const double inv = 1.0 / M[col][col];
            for (int k = col; k < 4; ++k) M[col][k] *= inv;
            for (int r = 0; r < 3; ++r) {
                if (r == col) continue;
                const double f = M[r][col];
                for (int k = col; k < 4; ++k) M[r][k] -= f * M[col][k];
            }
        }
        if (ok && std::isfinite(M[0][3]) && std::isfinite(M[1][3]) && std::isfinite(M[2][3])) {
            a = M[0][3];
            b = M[1][3];
            c = M[2][3];
        }
    }

    if (method == 2 && pts3 != nullptr && ny > 1) {
        auto sample_3x3_med = [&](double fx_raw, double fy_raw, double& ox, double& oy, double& oz) -> bool {
            const double fx = (fx_raw > 1.5) ? (fx_raw / 100.0) : fx_raw;
            const double fy = (fy_raw > 1.5) ? (fy_raw / 100.0) : fy_raw;
            const int cx = (std::clamp)(static_cast<int>(std::llround(fx * (nx - 1))), 0, nx - 1);
            const int cy = (std::clamp)(static_cast<int>(std::llround(fy * (ny - 1))), 0, ny - 1);
            double nb[9]{};
            int nc = 0;
            for (int dyi = -1; dyi <= 1; ++dyi) {
                const int yy = (std::clamp)(cy + dyi, 0, ny - 1);
                for (int dxi = -1; dxi <= 1; ++dxi) {
                    const int xx = (std::clamp)(cx + dxi, 0, nx - 1);
                    const double v = z[static_cast<size_t>(yy) * nx + xx];
                    if (std::isfinite(v)) nb[nc++] = v;
                }
            }
            if (nc == 0) return false;
            std::sort(nb, nb + nc);
            ox = cx * dx_s;
            oy = cy * dy_s;
            oz = nb[nc / 2];
            return true;
        };
        double p[3][3]{};
        if (sample_3x3_med(pts3[0], pts3[1], p[0][0], p[0][1], p[0][2]) &&
            sample_3x3_med(pts3[2], pts3[3], p[1][0], p[1][1], p[1][2]) &&
            sample_3x3_med(pts3[4], pts3[5], p[2][0], p[2][1], p[2][2])) {
            const double ux = p[1][0] - p[0][0], uy = p[1][1] - p[0][1], uz = p[1][2] - p[0][2];
            const double vx = p[2][0] - p[0][0], vy = p[2][1] - p[0][1], vz = p[2][2] - p[0][2];
            const double det = ux * vy - uy * vx;
            if (std::abs(det) > 1e-12) {
                a = (uz * vy - uy * vz) / det;
                b = (ux * vz - uz * vx) / det;
                c = p[0][2] - a * p[0][0] - b * p[0][1];
            }
        }
    } else if (method == 1) {
        // Minimum Zone Plane (MZPL): minimize full-mask peak-to-valley span max(r) - min(r)
        struct Pt3 { double x, y, z; };
        std::vector<Pt3> sub_pts;
        const int step_x = (std::max)(1, nx / 48);
        const int step_y = (ny > 1) ? (std::max)(1, ny / 48) : 1;
        sub_pts.reserve(4096);
        std::vector<std::pair<double, size_t>> res_idx;
        for (int y = 0; y < ny; ++y) {
            const double py = y * dy_s;
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                const double v = z[idx];
                if (!std::isfinite(v) || !in_roi(x, y)) continue;
                if ((x % step_x == 0) && (y % step_y == 0)) {
                    sub_pts.push_back({x * dx_s, py, v});
                }
                res_idx.push_back({v - (a * (x * dx_s) + b * py), idx});
            }
        }
        // Always include the top-64 & bottom-64 LSPL extremal points so hull vertices are in sub_pts
        const size_t ext_k = (std::min<size_t>)(64ULL, res_idx.size() / 2ULL);
        if (ext_k > 0) {
            std::partial_sort(res_idx.begin(), res_idx.begin() + static_cast<ptrdiff_t>(ext_k), res_idx.end(),
                              [](const auto& p, const auto& q) { return p.first < q.first; });
            for (size_t i = 0; i < ext_k; ++i) {
                const size_t idx = res_idx[i].second;
                sub_pts.push_back({static_cast<double>(idx % nx) * dx_s, static_cast<double>(idx / nx) * dy_s, z[idx]});
            }
            std::partial_sort(res_idx.begin(), res_idx.begin() + static_cast<ptrdiff_t>(ext_k), res_idx.end(),
                              [](const auto& p, const auto& q) { return p.first > q.first; });
            for (size_t i = 0; i < ext_k; ++i) {
                const size_t idx = res_idx[i].second;
                sub_pts.push_back({static_cast<double>(idx % nx) * dx_s, static_cast<double>(idx / nx) * dy_s, z[idx]});
            }
        }

        auto eval_span_sub = [&](double ca, double cb) -> double {
            double mn = 1e30, mx = -1e30;
            for (const auto& pt : sub_pts) {
                const double r = pt.z - (ca * pt.x + cb * pt.y);
                if (r < mn) mn = r;
                if (r > mx) mx = r;
            }
            return mx - mn;
        };
        auto eval_span_full = [&](double ca, double cb, double& out_mean) -> double {
            double mn = 1e30, mx = -1e30, ms = 0.0;
            size_t cnt = 0;
            for (int y = 0; y < ny; ++y) {
                const double py = y * dy_s;
                for (int x = 0; x < nx; ++x) {
                    const double v = z[static_cast<size_t>(y) * nx + x];
                    if (!std::isfinite(v) || !in_roi(x, y)) continue;
                    const double r = v - (ca * (x * dx_s) + cb * py);
                    if (r < mn) mn = r;
                    if (r > mx) mx = r;
                    ms += r;
                    ++cnt;
                }
            }
            out_mean = (cnt > 0) ? (ms / static_cast<double>(cnt)) : 0.0;
            return mx - mn;
        };

        double dummy_m = 0.0;
        const double lspl_span = eval_span_full(a, b, dummy_m);
        double best_a = a, best_b = b;
        double best_sub = eval_span_sub(best_a, best_b);
        const double lx = (std::max)(static_cast<double>(nx - 1) * dx_s, 1e-6);
        const double ly = (ny > 1) ? (std::max)(static_cast<double>(ny - 1) * dy_s, 1e-6) : lx;
        double sa_step = (std::max)(lspl_span / lx * 0.25, std::abs(a) * 0.1 + 1e-7);
        double sb_step = (ny > 1) ? (std::max)(lspl_span / ly * 0.25, std::abs(b) * 0.1 + 1e-7) : 0.0;

        static constexpr int kDirs[8][2] = {
            {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}
        };
        for (int scale = 0; scale < 18; ++scale) {
            bool improved = false;
            for (int it = 0; it < 4; ++it) {
                bool step_imp = false;
                for (int d = 0; d < (ny > 1 ? 8 : 2); ++d) {
                    const double ca = best_a + kDirs[d][0] * sa_step;
                    const double cb = best_b + kDirs[d][1] * sb_step;
                    const double sp = eval_span_sub(ca, cb);
                    if (sp < best_sub - 1e-12) {
                        best_sub = sp;
                        best_a = ca;
                        best_b = cb;
                        step_imp = true;
                        improved = true;
                    }
                }
                if (!step_imp) break;
            }
            if (!improved) {
                sa_step *= 0.5;
                sb_step *= 0.5;
            }
        }

        double best_mean = 0.0;
        const double mzpl_span = eval_span_full(best_a, best_b, best_mean);
        if (mzpl_span <= lspl_span) {
            a = best_a;
            b = best_b;
            c = best_mean;
        }
    }

    if (!sub_mean && method != 2) {
        c = 0.0;
    } else if (sub_mean && roi_mode != 0 && method != 2) {
        double ms = 0.0;
        size_t cnt = 0;
        for (int y = 0; y < ny; ++y) {
            const double py = y * dy_s;
            for (int x = 0; x < nx; ++x) {
                const double v = z[static_cast<size_t>(y) * nx + x];
                if (!std::isfinite(v) || !in_roi(x, y)) continue;
                ms += v - (a * (x * dx_s) + b * py);
                ++cnt;
            }
        }
        if (cnt > 0) c = ms / static_cast<double>(cnt);
    }

    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            const double py = y * dy_s;
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (std::isfinite(z[idx])) z[idx] -= (a * (x * dx_s) + b * py + c);
            }
        }
    });
}

inline void op_level_row(std::vector<double>& z, int nx, int ny) {
    if (nx < 2 || ny <= 0) return;
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
            int cnt = 0;
            size_t base = static_cast<size_t>(y) * nx;
            for (int x = 0; x < nx; ++x) {
                double v = z[base + x];
                if (std::isfinite(v)) {
                    double fx = static_cast<double>(x);
                    sx += fx; sy += v; sxx += fx * fx; sxy += fx * v;
                    ++cnt;
                }
            }
            if (cnt < 2) continue;
            double xm = sx / cnt, ym = sy / cnt;
            double denom = sxx - cnt * xm * xm;
            double b = (std::abs(denom) > 1e-18) ? ((sxy - cnt * xm * ym) / denom) : 0.0;
            double a = ym - b * xm;
            if (!std::isfinite(a) || !std::isfinite(b)) continue;
            for (int x = 0; x < nx; ++x) {
                if (std::isfinite(z[base + x])) z[base + x] -= (a + b * x);
            }
        }
    });
}

inline void op_form_poly3(std::vector<double>& z, int nx, int ny) {
    if (nx < 4 || ny <= 0 || z.empty()) return;
    const double inv_x = 2.0 / (std::max)(1, nx - 1);
    if (ny <= 1) {
        constexpr int M1 = 4;
        double A[M1][M1 + 1] = {};
        int valid_cnt = 0;
        for (int x = 0; x < nx; ++x) {
            const double v = z[static_cast<size_t>(x)];
            if (!std::isfinite(v)) continue;
            const double ux = x * inv_x - 1.0;
            const double ux2 = ux * ux;
            const double phi[M1] = {1.0, ux, ux2, ux2 * ux};
            for (int r = 0; r < M1; ++r) {
                for (int c = r; c < M1; ++c) A[r][c] += phi[r] * phi[c];
                A[r][M1] += phi[r] * v;
            }
            ++valid_cnt;
        }
        if (valid_cnt < M1 + 1) return;
        for (int r = 0; r < M1; ++r)
            for (int c = 0; c < r; ++c)
                A[r][c] = A[c][r];
        for (int col = 0; col < M1; ++col) {
            int piv = col;
            for (int r = col + 1; r < M1; ++r) if (std::abs(A[r][col]) > std::abs(A[piv][col])) piv = r;
            if (std::abs(A[piv][col]) < 1e-18) return;
            if (piv != col) for (int c = col; c <= M1; ++c) std::swap(A[col][c], A[piv][c]);
            const double inv = 1.0 / A[col][col];
            for (int c = col; c <= M1; ++c) A[col][c] *= inv;
            for (int r = 0; r < M1; ++r) {
                if (r == col) continue;
                const double f = A[r][col];
                if (f != 0.0) for (int c = col; c <= M1; ++c) A[r][c] -= f * A[col][c];
            }
        }
        for (int i = 0; i < M1; ++i) if (!std::isfinite(A[i][M1])) return;
        for (int x = 0; x < nx; ++x) {
            if (!std::isfinite(z[static_cast<size_t>(x)])) continue;
            const double ux = x * inv_x - 1.0;
            const double ux2 = ux * ux;
            const double fit = A[0][M1] + A[1][M1] * ux + A[2][M1] * ux2 + A[3][M1] * ux2 * ux;
            z[static_cast<size_t>(x)] -= fit;
        }
        return;
    }

    constexpr int M = 10;
    double A[M][M + 1] = {};
    int valid_cnt = 0;
    const double inv_y = 2.0 / (std::max)(1, ny - 1);

    for (int y = 0; y < ny; ++y) {
        double uy = y * inv_y - 1.0;
        double uy2 = uy * uy, uy3 = uy2 * uy;
        for (int x = 0; x < nx; ++x) {
            double v = z[static_cast<size_t>(y) * nx + x];
            if (!std::isfinite(v)) continue;
            double ux = x * inv_x - 1.0;
            double ux2 = ux * ux, ux3 = ux2 * ux;
            double phi[M] = {1.0, ux, uy, ux2, ux * uy, uy2, ux3, ux2 * uy, ux * uy2, uy3};
            for (int r = 0; r < M; ++r) {
                for (int c = r; c < M; ++c) A[r][c] += phi[r] * phi[c];
                A[r][M] += phi[r] * v;
            }
            ++valid_cnt;
        }
    }
    if (valid_cnt < M + 2) return;
    for (int r = 0; r < M; ++r)
        for (int c = 0; c < r; ++c)
            A[r][c] = A[c][r];
    for (int i = 0; i < M; ++i) A[i][i] += 1e-12;

    for (int col = 0; col < M; ++col) {
        int piv = col;
        for (int r = col + 1; r < M; ++r) {
            if (std::abs(A[r][col]) > std::abs(A[piv][col])) piv = r;
        }
        if (std::abs(A[piv][col]) < 1e-18) return;
        if (piv != col) {
            for (int c = col; c <= M; ++c) std::swap(A[col][c], A[piv][c]);
        }
        double inv = 1.0 / A[col][col];
        for (int c = col; c <= M; ++c) A[col][c] *= inv;
        for (int r = 0; r < M; ++r) {
            if (r == col) continue;
            double f = A[r][col];
            if (f == 0.0) continue;
            for (int c = col; c <= M; ++c) A[r][c] -= f * A[col][c];
        }
    }

    double coef[M];
    for (int i = 0; i < M; ++i) {
        if (!std::isfinite(A[i][M])) return;
        coef[i] = A[i][M];
    }
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            double uy = y * inv_y - 1.0;
            double uy2 = uy * uy, uy3 = uy2 * uy;
            for (int x = 0; x < nx; ++x) {
                size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) continue;
                double ux = x * inv_x - 1.0;
                double ux2 = ux * ux, ux3 = ux2 * ux;
                double fit = coef[0] + coef[1] * ux + coef[2] * uy + coef[3] * ux2
                           + coef[4] * ux * uy + coef[5] * uy2 + coef[6] * ux3
                           + coef[7] * ux2 * uy + coef[8] * ux * uy2 + coef[9] * uy3;
                z[idx] -= fit;
            }
        }
    });
}

inline void op_fill_nmp_fallback(std::vector<double>& z, int nx, int ny) {
    if (nx <= 0 || ny <= 0 || z.empty()) return;
    std::vector<double> cur = z;
    std::vector<double> nxt = z;
    bool any_nmp = false;
    for (double v : cur) if (!std::isfinite(v)) { any_nmp = true; break; }
    if (!any_nmp) return;
    for (int iter = 0; iter < 64; ++iter) {
        std::atomic<bool> changed{false};
        detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
            bool local_changed = false;
            for (int y = y0; y < y1; ++y) {
                for (int x = 0; x < nx; ++x) {
                    size_t idx = static_cast<size_t>(y) * nx + x;
                    if (std::isfinite(cur[idx])) continue;
                    double s = 0.0; int c = 0;
                    for (int dyi = -1; dyi <= 1; ++dyi) {
                        int yy = y + dyi;
                        if (yy < 0 || yy >= ny) continue;
                        for (int dxi = -1; dxi <= 1; ++dxi) {
                            int xx = x + dxi;
                            if (xx < 0 || xx >= nx) continue;
                            double nv = cur[static_cast<size_t>(yy) * nx + xx];
                            if (std::isfinite(nv)) { s += nv; ++c; }
                        }
                    }
                    if (c > 0) { nxt[idx] = s / c; local_changed = true; }
                }
            }
            if (local_changed) changed.store(true, std::memory_order_relaxed);
        });
        cur = nxt;
        if (!changed.load(std::memory_order_relaxed)) break;
    }
    z.swap(cur);
}

inline void op_resample_half(StudiableGrid& g) {
    if (g.nx < 4) return;
    if (g.ny <= 1) {
        int new_nx = g.nx / 2;
        std::vector<double> out(static_cast<size_t>(new_nx));
        for (int x = 0; x < new_nx; ++x) {
            double a = g.z_um[static_cast<size_t>(2 * x)];
            double b = g.z_um[static_cast<size_t>(2 * x + 1)];
            if (std::isfinite(a) && std::isfinite(b)) out[static_cast<size_t>(x)] = 0.5 * (a + b);
            else if (std::isfinite(a)) out[static_cast<size_t>(x)] = a;
            else out[static_cast<size_t>(x)] = b;
        }
        g.z_um.swap(out);
        g.nx = new_nx;
        g.dx_um *= 2.0;
        return;
    }
    if (g.ny < 4) return;
    int new_nx = g.nx / 2, new_ny = g.ny / 2;
    std::vector<double> out(static_cast<size_t>(new_nx) * new_ny);
    for (int y = 0; y < new_ny; ++y) {
        for (int x = 0; x < new_nx; ++x) {
            double sum = 0.0;
            int cnt = 0;
            for (int dyi = 0; dyi < 2; ++dyi) {
                for (int dxi = 0; dxi < 2; ++dxi) {
                    double v = g.z_um[static_cast<size_t>(2 * y + dyi) * g.nx + (2 * x + dxi)];
                    if (std::isfinite(v)) { sum += v; ++cnt; }
                }
            }
            out[static_cast<size_t>(y) * new_nx + x] =
                (cnt > 0) ? (sum / cnt) : std::numeric_limits<double>::quiet_NaN();
        }
    }
    g.z_um.swap(out);
    g.nx = new_nx;
    g.ny = new_ny;
    g.dx_um *= 2.0;
    g.dy_um *= 2.0;
}

inline void op_outliers_remove_ex(
    std::vector<double>& z,
    int nx,
    int ny,
    double sigma_k = 2.5,
    double max_slope_deg = 75.0,
    double dx_um = 1.0,
    double dy_um = 1.0,
    bool fill_nmp = true
) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    const size_t total = z.size();
    const double sk = (std::isfinite(sigma_k) && sigma_k > 0.1) ? sigma_k : 2.5;
    const double max_tan = std::tan((std::clamp)(max_slope_deg, 5.0, 89.5) * kPi / 180.0);
    const double dx_s = (dx_um > 1e-9 && std::isfinite(dx_um)) ? dx_um : 1.0;
    const double dy_s = (dy_um > 1e-9 && std::isfinite(dy_um)) ? dy_um : dx_s;

    const double res_scale = (std::clamp)(static_cast<double>((std::max)(nx, ny)) / 256.0, 1.0, 4.0);
    const int coarse_step = (std::max)(2, static_cast<int>(std::llround(2.0 * res_scale)));
    const int coarse_half = 3 * coarse_step;
    const int dil_r = (std::clamp)(static_cast<int>(std::llround(2.0 * res_scale)), 2, 8);
    const int passes = (ny > 1 && nx >= 16 && ny >= 16) ? 2 : 1;

    std::vector<uint8_t> flag(total, 0);
    std::vector<uint8_t> glob_flag(total, 0);
    std::vector<uint8_t> dilated(total, 0);
    std::vector<double> valid;
    std::vector<double> devs;

    for (int pass = 0; pass < passes; ++pass) {
        valid.clear();
        const size_t stride = (total > 262144ULL) ? ((total + 262143ULL) / 262144ULL) : 1ULL;
        valid.reserve((total + stride - 1ULL) / stride);
        for (size_t i = 0; i < total; i += stride) {
            if (std::isfinite(z[i])) valid.push_back(z[i]);
        }
        if (valid.size() < 9) return;
        std::sort(valid.begin(), valid.end());
        const double p25 = valid[(valid.size() * 25ULL) / 100ULL];
        const double gmed = valid[valid.size() / 2ULL];
        const double p75 = valid[(valid.size() * 75ULL) / 100ULL];
        const double iqr = (std::max)(p75 - p25, 1e-6);

        devs.resize(valid.size());
        for (size_t i = 0; i < valid.size(); ++i) devs[i] = std::abs(valid[i] - gmed);
        std::nth_element(devs.begin(), devs.begin() + static_cast<ptrdiff_t>(devs.size() / 2), devs.end());
        const double gmad = (std::max)(devs[devs.size() / 2] * 1.4826, 1e-6);
        const double glob_fence = (std::max)(4.5 * iqr, 6.5 * gmad);

        std::fill(flag.begin(), flag.end(), 0);
        std::fill(glob_flag.begin(), glob_flag.end(), 0);
        for (size_t i = 0; i < total; ++i) {
            if (std::isfinite(z[i]) && std::abs(z[i] - gmed) > glob_fence) {
                flag[i] = 1;
                glob_flag[i] = 1;
            }
        }

        const int ry_coarse = (ny <= 1) ? 0 : coarse_half;
        const int ry5 = (ny <= 1) ? 0 : 2;

        detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
            double nb49[64]{};
            double d49[64]{};
            double nb25[32]{};
            double d25[32]{};
            for (int y = y0; y < y1; ++y) {
                for (int x = 0; x < nx; ++x) {
                    const size_t idx = static_cast<size_t>(y) * nx + x;
                    const double v = z[idx];
                    if (!std::isfinite(v) || flag[idx]) continue;

                    // Scaled 7x7 coarse stride median & MAD (defeats multi-pixel spike clusters on high-res grids)
                    int c13 = 0;
                    for (int dyi = -ry_coarse; dyi <= ry_coarse; dyi += coarse_step) {
                        const int yy = (std::clamp)(y + dyi, 0, ny - 1);
                        for (int dxi = -coarse_half; dxi <= coarse_half; dxi += coarse_step) {
                            const int xx = (std::clamp)(x + dxi, 0, nx - 1);
                            const size_t nb_i = static_cast<size_t>(yy) * nx + xx;
                            if (!glob_flag[nb_i] && std::isfinite(z[nb_i]) && c13 < 64) nb49[c13++] = z[nb_i];
                        }
                        if (ry_coarse == 0) break;
                    }
                    if (c13 >= 5) {
                        std::sort(nb49, nb49 + c13);
                        const double lmed13 = nb49[c13 / 2];
                        for (int k = 0; k < c13; ++k) d49[k] = std::abs(nb49[k] - lmed13);
                        std::nth_element(d49, d49 + c13 / 2, d49 + c13);
                        const double lmad13 = (std::max)(d49[c13 / 2] * 1.4826, gmad * 0.25);
                        if (std::abs(v - lmed13) > sk * 1.4 * lmad13) {
                            flag[idx] = 1;
                            continue;
                        }
                    }

                    // Fine 5x5 local MAD & steepness check
                    int c5 = 0;
                    for (int dyi = -ry5; dyi <= ry5; ++dyi) {
                        const int yy = (std::clamp)(y + dyi, 0, ny - 1);
                        for (int dxi = -2; dxi <= 2; ++dxi) {
                            if (dxi == 0 && dyi == 0) continue;
                            const int xx = (std::clamp)(x + dxi, 0, nx - 1);
                            const size_t nb_i = static_cast<size_t>(yy) * nx + xx;
                            if (!glob_flag[nb_i] && std::isfinite(z[nb_i]) && c5 < 32) nb25[c5++] = z[nb_i];
                        }
                        if (ry5 == 0) break;
                    }
                    if (c5 >= 4) {
                        std::sort(nb25, nb25 + c5);
                        const double lmed5 = nb25[c5 / 2];
                        for (int k = 0; k < c5; ++k) d25[k] = std::abs(nb25[k] - lmed5);
                        std::nth_element(d25, d25 + c5 / 2, d25 + c5);
                        const double lmad5 = (std::max)(d25[c5 / 2] * 1.4826, gmad * 0.2);
                        const double diff = std::abs(v - lmed5);
                        if (diff > sk * lmad5) {
                            flag[idx] = 1;
                            continue;
                        }
                        double max_sl = 0.0;
                        if (x > 0 && std::isfinite(z[idx - 1])) max_sl = (std::max)(max_sl, std::abs(v - z[idx - 1]) / dx_s);
                        if (x + 1 < nx && std::isfinite(z[idx + 1])) max_sl = (std::max)(max_sl, std::abs(v - z[idx + 1]) / dx_s);
                        if (ny > 1 && y > 0 && std::isfinite(z[idx - nx])) max_sl = (std::max)(max_sl, std::abs(v - z[idx - nx]) / dy_s);
                        if (ny > 1 && y + 1 < ny && std::isfinite(z[idx + nx])) max_sl = (std::max)(max_sl, std::abs(v - z[idx + nx]) / dy_s);
                        if (max_sl > max_tan && diff > 1.8 * lmad5) {
                            flag[idx] = 1;
                        }
                    }
                }
            }
        });

        // Morphologically dilate outlier mask by scaled collar radius to erase multi-pixel spike collars
        dilated = flag;
        const int dry = (ny <= 1) ? 0 : dil_r;
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!flag[idx]) continue;
                for (int dyi = -dry; dyi <= dry; ++dyi) {
                    const int yy = y + dyi;
                    if (yy < 0 || yy >= ny) continue;
                    for (int dxi = -dil_r; dxi <= dil_r; ++dxi) {
                        const int xx = x + dxi;
                        if (xx < 0 || xx >= nx) continue;
                        dilated[static_cast<size_t>(yy) * nx + xx] = 1;
                    }
                }
            }
        }

        for (size_t i = 0; i < total; ++i) {
            if (dilated[i]) z[i] = std::numeric_limits<double>::quiet_NaN();
        }
        if (fill_nmp || (pass + 1 < passes)) {
            op_fill_nmp_fallback(z, nx, ny);
        }
    }
}

inline void op_outliers_remove(std::vector<double>& z, int nx, int ny) {
    op_outliers_remove_ex(z, nx, ny, 2.5, 75.0, 1.0, 1.0, true);
}

inline void op_spatial_gaussian_5x5(std::vector<double>& z, int nx, int ny) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    static constexpr double k1d[5] = {1.0, 4.0, 6.0, 4.0, 1.0};
    std::vector<double> tmp(z.size());
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) { tmp[idx] = z[idx]; continue; }
                double ws = 0.0, vs = 0.0;
                for (int k = -2; k <= 2; ++k) {
                    int xx = (std::clamp)(x + k, 0, nx - 1);
                    double v = z[static_cast<size_t>(y) * nx + xx];
                    if (std::isfinite(v)) {
                        double w = k1d[k + 2];
                        ws += w; vs += w * v;
                    }
                }
                tmp[idx] = (ws > 0.0) ? (vs / ws) : z[idx];
            }
        }
    });
    if (ny <= 1) { z.swap(tmp); return; }
    std::vector<double> out(z.size());
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(tmp[idx])) { out[idx] = tmp[idx]; continue; }
                double ws = 0.0, vs = 0.0;
                for (int k = -2; k <= 2; ++k) {
                    int yy = (std::clamp)(y + k, 0, ny - 1);
                    double v = tmp[static_cast<size_t>(yy) * nx + x];
                    if (std::isfinite(v)) {
                        double w = k1d[k + 2];
                        ws += w; vs += w * v;
                    }
                }
                out[idx] = (ws > 0.0) ? (vs / ws) : tmp[idx];
            }
        }
    });
    z.swap(out);
}

inline void op_fft_lowpass(std::vector<double>& z, int nx, int ny, double dx, double dy,
                           double cutoff_um, bool bandpass = false, double high_cut_um = 0.0) {
    if (nx < 4 || ny <= 0 || z.empty()) return;
    double mean = 0.0;
    int vc = 0;
    for (double v : z) if (std::isfinite(v)) { mean += v; ++vc; }
    if (vc == 0) return;
    mean /= static_cast<double>(vc);

    size_t px = 1, py = 1;
    while (px < static_cast<size_t>(nx)) px <<= 1;
    while (py < static_cast<size_t>(ny)) py <<= 1;
    if (ny <= 1) py = 1;

    std::vector<std::complex<double>> grid(px * py, std::complex<double>(0.0, 0.0));
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                double v = z[static_cast<size_t>(y) * nx + x];
                grid[static_cast<size_t>(y) * px + x] = std::complex<double>(std::isfinite(v) ? (v - mean) : 0.0, 0.0);
            }
        }
    });

    detail::fft_2d_inplace(grid, px, py, false);

    double fc = 1.0 / (std::max)(cutoff_um, 1e-6);
    double fc_lo = (bandpass && high_cut_um > cutoff_um) ? (1.0 / high_cut_um) : 0.0;
    double dx_s = (std::max)(dx, 1e-9), dy_s = (std::max)(dy, 1e-9);
    detail::parallel_for_rows(0, static_cast<int>(py), static_cast<int>(px), [&](int y0, int y1) {
        for (int yi = y0; yi < y1; ++yi) {
            const size_t ky = static_cast<size_t>(yi);
            double fy = (py > 1)
                ? ((ky <= py / 2 ? static_cast<double>(ky) : static_cast<double>(ky) - static_cast<double>(py)) / (py * dy_s))
                : 0.0;
            for (size_t kx = 0; kx < px; ++kx) {
                double fx = (kx <= px / 2 ? static_cast<double>(kx) : static_cast<double>(kx) - static_cast<double>(px)) / (px * dx_s);
                double f2 = fx * fx + fy * fy;
                double gain = std::exp(-kPi * f2 / (fc * fc));
                if (bandpass && fc_lo > 0.0) {
                    gain *= (1.0 - std::exp(-kPi * f2 / (fc_lo * fc_lo)));
                }
                grid[ky * px + kx] *= gain;
            }
        }
    });

    detail::fft_2d_inplace(grid, px, py, true);

    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                size_t idx = static_cast<size_t>(y) * nx + x;
                if (std::isfinite(z[idx])) {
                    z[idx] = grid[static_cast<size_t>(y) * px + x].real() + (bandpass ? 0.0 : mean);
                }
            }
        }
    });
}

namespace detail {

inline bool solve_linear_system(std::vector<double>& A, int M) {
    // A has dimensions M x (M + 1) row-major
    for (int col = 0; col < M; ++col) {
        int piv = col;
        double best = std::abs(A[static_cast<size_t>(col) * (M + 1) + col]);
        for (int r = col + 1; r < M; ++r) {
            const double v = std::abs(A[static_cast<size_t>(r) * (M + 1) + col]);
            if (v > best) { best = v; piv = r; }
        }
        if (best < 1e-18) return false;
        if (piv != col) {
            for (int c = col; c <= M; ++c) {
                std::swap(A[static_cast<size_t>(col) * (M + 1) + c], A[static_cast<size_t>(piv) * (M + 1) + c]);
            }
        }
        const double inv = 1.0 / A[static_cast<size_t>(col) * (M + 1) + col];
        for (int c = col; c <= M; ++c) A[static_cast<size_t>(col) * (M + 1) + c] *= inv;
        for (int r = 0; r < M; ++r) {
            if (r == col) continue;
            const double f = A[static_cast<size_t>(r) * (M + 1) + col];
            if (f == 0.0) continue;
            for (int c = col; c <= M; ++c) {
                A[static_cast<size_t>(r) * (M + 1) + c] -= f * A[static_cast<size_t>(col) * (M + 1) + c];
            }
        }
    }
    return true;
}

inline void solve_pentadiag_spline_line(const double* z_in, double* w_out, int n, double beta) {
    if (n <= 0) return;
    if (n <= 3 || beta <= 1e-12) {
        std::memcpy(w_out, z_in, static_cast<size_t>(n) * sizeof(double));
        return;
    }
    // Symmetric positive definite (I + beta * D2^T D2)
    std::vector<double> d(static_cast<size_t>(n), 1.0);
    std::vector<double> e1(static_cast<size_t>(n), 0.0);
    std::vector<double> e2(static_cast<size_t>(n), 0.0);
    for (int i = 1; i <= n - 2; ++i) {
        d[static_cast<size_t>(i - 1)] += beta;
        d[static_cast<size_t>(i)] += 4.0 * beta;
        d[static_cast<size_t>(i + 1)] += beta;
        e1[static_cast<size_t>(i - 1)] -= 2.0 * beta;
        e1[static_cast<size_t>(i)] -= 2.0 * beta;
        e2[static_cast<size_t>(i - 1)] += beta;
    }
    // Banded LDL^T factorization
    std::vector<double> l1(static_cast<size_t>(n), 0.0);
    std::vector<double> l2(static_cast<size_t>(n), 0.0);
    for (int i = 0; i < n; ++i) {
        double di = d[static_cast<size_t>(i)];
        if (i >= 1) di -= l1[static_cast<size_t>(i - 1)] * l1[static_cast<size_t>(i - 1)] * d[static_cast<size_t>(i - 1)];
        if (i >= 2) di -= l2[static_cast<size_t>(i - 2)] * l2[static_cast<size_t>(i - 2)] * d[static_cast<size_t>(i - 2)];
        di = (std::max)(di, 1e-12);
        d[static_cast<size_t>(i)] = di;
        if (i + 1 < n) {
            double a1 = e1[static_cast<size_t>(i)];
            if (i >= 1) a1 -= l1[static_cast<size_t>(i - 1)] * l2[static_cast<size_t>(i - 1)] * d[static_cast<size_t>(i - 1)];
            l1[static_cast<size_t>(i)] = a1 / di;
        }
        if (i + 2 < n) {
            l2[static_cast<size_t>(i)] = e2[static_cast<size_t>(i)] / di;
        }
    }
    std::vector<double> y(static_cast<size_t>(n), 0.0);
    for (int i = 0; i < n; ++i) {
        double v = z_in[i];
        if (i >= 1) v -= l1[static_cast<size_t>(i - 1)] * y[static_cast<size_t>(i - 1)];
        if (i >= 2) v -= l2[static_cast<size_t>(i - 2)] * y[static_cast<size_t>(i - 2)];
        y[static_cast<size_t>(i)] = v;
    }
    for (int i = n - 1; i >= 0; --i) {
        double v = y[static_cast<size_t>(i)] / d[static_cast<size_t>(i)];
        if (i + 1 < n) v -= l1[static_cast<size_t>(i)] * w_out[i + 1];
        if (i + 2 < n) v -= l2[static_cast<size_t>(i)] * w_out[i + 2];
        w_out[i] = v;
    }
}

} // namespace detail

inline void op_iso_cubic_spline(
    const std::vector<double>& z,
    std::vector<double>& out_w,
    std::vector<double>& out_r,
    int nx,
    int ny,
    double dx,
    double dy,
    double cutoff_um
) {
    if (nx < 4 || ny <= 0 || z.empty()) return;
    const double cut = (std::max)(cutoff_um, 1e-6);
    const double dx_s = (std::max)(dx, 1e-9);
    const double dy_s = (std::max)(dy, 1e-9);
    double mean = 0.0;
    size_t vc = 0;
    for (double v : z) if (std::isfinite(v)) { mean += v; ++vc; }
    if (vc == 0) return;
    mean /= static_cast<double>(vc);

    out_w.resize(z.size());
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            const size_t base = static_cast<size_t>(y) * nx;
            for (int x = 0; x < nx; ++x) {
                const size_t i = base + static_cast<size_t>(x);
                out_w[i] = std::isfinite(z[i]) ? (z[i] - mean) : 0.0;
            }
        }
    });

    const double sin_x = std::sin((std::clamp)(kPi * dx_s / cut, 1e-6, 1.4));
    const double alpha_x = 1.0 / (2.0 * sin_x);
    const double beta_x = alpha_x * alpha_x * alpha_x * alpha_x;
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        std::vector<double> line_in(static_cast<size_t>(nx)), line_out(static_cast<size_t>(nx));
        for (int y = y0; y < y1; ++y) {
            std::memcpy(line_in.data(), out_w.data() + static_cast<size_t>(y) * nx, static_cast<size_t>(nx) * sizeof(double));
            detail::solve_pentadiag_spline_line(line_in.data(), line_out.data(), nx, beta_x);
            std::memcpy(out_w.data() + static_cast<size_t>(y) * nx, line_out.data(), static_cast<size_t>(nx) * sizeof(double));
        }
    });

    if (ny >= 4) {
        const double sin_y = std::sin((std::clamp)(kPi * dy_s / cut, 1e-6, 1.4));
        const double alpha_y = 1.0 / (2.0 * sin_y);
        const double beta_y = alpha_y * alpha_y * alpha_y * alpha_y;
        detail::parallel_for_rows(0, nx, ny, [&](int x0, int x1) {
            std::vector<double> col_in(static_cast<size_t>(ny)), col_out(static_cast<size_t>(ny));
            for (int x = x0; x < x1; ++x) {
                for (int y = 0; y < ny; ++y) col_in[static_cast<size_t>(y)] = out_w[static_cast<size_t>(y) * nx + x];
                detail::solve_pentadiag_spline_line(col_in.data(), col_out.data(), ny, beta_y);
                for (int y = 0; y < ny; ++y) out_w[static_cast<size_t>(y) * nx + x] = col_out[static_cast<size_t>(y)];
            }
        });
    }

    out_r.resize(z.size());
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            const size_t base = static_cast<size_t>(y) * nx;
            for (int x = 0; x < nx; ++x) {
                const size_t i = base + static_cast<size_t>(x);
                if (std::isfinite(z[i])) {
                    out_w[i] += mean;
                    out_r[i] = z[i] - out_w[i];
                } else {
                    out_w[i] = z[i];
                    out_r[i] = z[i];
                }
            }
        }
    });
}

inline void op_iso_robust_gaussian(
    const std::vector<double>& z,
    std::vector<double>& out_w,
    std::vector<double>& out_r,
    int nx,
    int ny,
    double dx,
    double dy,
    double cutoff_um
) {
    if (nx < 4 || ny <= 0 || z.empty()) return;
    const double cut = (std::max)(cutoff_um, 1e-6);
    const double dx_s = (std::max)(dx, 1e-9);
    const double dy_s = (std::max)(dy, 1e-9);

    // Work on at most 192x192 resolution for fast <40 ms IRLS planar regression, then bilinearly upsample
    const int ds_x = (nx > 192) ? ((nx + 191) / 192) : 1;
    const int ds_y = (ny > 192) ? ((ny + 191) / 192) : 1;
    const int gx = (nx + ds_x - 1) / ds_x;
    const int gy = (ny > 192) ? ((ny + ds_y - 1) / ds_y) : ny;
    const double gdx = dx_s * ds_x;
    const double gdy = dy_s * ds_y;
    const size_t gtot = static_cast<size_t>(gx) * gy;

    double gmean = 0.0;
    double gzmin = 1e30, gzmax = -1e30;
    size_t gcnt = 0;
    std::vector<double> gz(gtot, 0.0);
    std::vector<uint8_t> gok(gtot, 0);
    for (int y = 0; y < gy; ++y) {
        const int sy = (std::min)(ny - 1, y * ds_y);
        for (int x = 0; x < gx; ++x) {
            const int sx = (std::min)(nx - 1, x * ds_x);
            const double v = z[static_cast<size_t>(sy) * nx + sx];
            if (std::isfinite(v)) {
                gz[static_cast<size_t>(y) * gx + x] = v;
                gok[static_cast<size_t>(y) * gx + x] = 1;
                gmean += v;
                if (v < gzmin) gzmin = v;
                if (v > gzmax) gzmax = v;
                ++gcnt;
            }
        }
    }
    if (gcnt < 4) {
        out_w = z;
        out_r.assign(z.size(), 0.0);
        return;
    }
    gmean /= static_cast<double>(gcnt);
    const double gspan = (std::max)(gzmax - gzmin, 1e-6);
    for (size_t i = 0; i < gtot; ++i) if (!gok[i]) gz[i] = gmean;

    constexpr double kAlpha = 0.46971863931914405; // sqrt(ln(2) / pi)
    const double lc_eff = kAlpha * cut;
    const int rx = (std::clamp)(static_cast<int>(std::ceil(1.25 * lc_eff / gdx)), 2, 24);
    const int ry = (gy > 1) ? (std::clamp)(static_cast<int>(std::ceil(1.25 * lc_eff / gdy)), 2, 24) : 0;
    const int step_x = (std::max)(1, rx / 5);
    const int step_y = (ry > 0) ? (std::max)(1, ry / 5) : 1;

    struct Tap { int dx, dy; double u, v, wg; };
    std::vector<Tap> taps;
    const double inv_lc2 = kPi / (lc_eff * lc_eff);
    for (int dyi = -ry; dyi <= ry; dyi += step_y) {
        for (int dxi = -rx; dxi <= rx; dxi += step_x) {
            const double u = dxi * gdx;
            const double v = dyi * gdy;
            const double d2 = u * u + v * v;
            const double wg = std::exp(-d2 * inv_lc2);
            if (wg > 0.02) taps.push_back({dxi, dyi, u, v, wg});
        }
    }
    if (taps.size() < 4) taps.push_back({0, 0, 0.0, 0.0, 1.0});

    // Initialize gw with 5x5 local median so step discontinuities have zero initial blur
    std::vector<double> gw(gtot, gmean);
    std::vector<double> gnext(gtot, gmean);
    std::vector<double> nb_vals;
    nb_vals.reserve(25);
    for (int y = 0; y < gy; ++y) {
        for (int x = 0; x < gx; ++x) {
            nb_vals.clear();
            for (int oy = -2; oy <= 2; ++oy) {
                const int yy = (std::clamp)(y + oy, 0, gy - 1);
                for (int ox = -2; ox <= 2; ++ox) {
                    const int xx = (std::clamp)(x + ox, 0, gx - 1);
                    nb_vals.push_back(gz[static_cast<size_t>(yy) * gx + xx]);
                }
                if (gy <= 1) break;
            }
            std::nth_element(nb_vals.begin(), nb_vals.begin() + static_cast<ptrdiff_t>(nb_vals.size() / 2), nb_vals.end());
            gw[static_cast<size_t>(y) * gx + x] = nb_vals[nb_vals.size() / 2];
        }
    }

    // 4 IRLS iterations: reject across-step neighbors via |gz[nb] - gw[center]| vs local MAD
    std::vector<double> loc_devs;
    loc_devs.reserve(25);
    for (int iter = 0; iter < 4; ++iter) {
        for (int y = 0; y < gy; ++y) {
            for (int x = 0; x < gx; ++x) {
                const size_t idx = static_cast<size_t>(y) * gx + x;
                const double w_ctr = gw[idx];
                loc_devs.clear();
                for (int oy = -2; oy <= 2; ++oy) {
                    const int yy = (std::clamp)(y + oy, 0, gy - 1);
                    for (int ox = -2; ox <= 2; ++ox) {
                        const int xx = (std::clamp)(x + ox, 0, gx - 1);
                        loc_devs.push_back(std::abs(gz[static_cast<size_t>(yy) * gx + xx] - w_ctr));
                    }
                    if (gy <= 1) break;
                }
                std::nth_element(loc_devs.begin(), loc_devs.begin() + static_cast<ptrdiff_t>(loc_devs.size() / 2), loc_devs.end());
                const double lmad = (std::max)(1.4826 * loc_devs[loc_devs.size() / 2], 1e-4 * gspan);
                const double loc_c = 4.4478 * lmad;

                double S0 = 0.0, Su = 0.0, Sv = 0.0, Suu = 0.0, Suv = 0.0, Svv = 0.0;
                double Sz = 0.0, Suz = 0.0, Svz = 0.0;
                int ok_taps = 0;
                for (const auto& tp : taps) {
                    const int xx = (std::clamp)(x + tp.dx, 0, gx - 1);
                    const int yy = (std::clamp)(y + tp.dy, 0, gy - 1);
                    const double vz = gz[static_cast<size_t>(yy) * gx + xx];
                    const double u_r = std::abs(vz - w_ctr) / loc_c;
                    if (u_r >= 1.0) continue;
                    const double t = 1.0 - u_r * u_r;
                    const double w = tp.wg * t * t;
                    S0 += w; Su += w * tp.u; Sv += w * tp.v;
                    Suu += w * tp.u * tp.u; Suv += w * tp.u * tp.v; Svv += w * tp.v * tp.v;
                    Sz += w * vz; Suz += w * tp.u * vz; Svz += w * tp.v * vz;
                    ++ok_taps;
                }
                if (S0 < 1e-12 || ok_taps < 1) {
                    gnext[idx] = w_ctr;
                    continue;
                }
                if (ok_taps < 4) {
                    gnext[idx] = Sz / S0;
                } else if (gy <= 1) {
                    const double den = S0 * Suu - Su * Su;
                    gnext[idx] = (std::abs(den) > 1e-18) ? ((Sz * Suu - Su * Suz) / den) : (Sz / S0);
                } else {
                    std::vector<double> M = {
                        S0,  Su,  Sv,  Sz,
                        Su,  Suu, Suv, Suz,
                        Sv,  Suv, Svv, Svz
                    };
                    if (detail::solve_linear_system(M, 3) && std::isfinite(M[3])) {
                        gnext[idx] = M[3];
                    } else {
                        gnext[idx] = Sz / S0;
                    }
                }
            }
        }
        gw.swap(gnext);
    }

    out_w.resize(z.size());
    out_r.resize(z.size());
    detail::parallel_for_rows(0, ny, nx, [&](int y0_r, int y1_r) {
        for (int y = y0_r; y < y1_r; ++y) {
            const double fy = (ds_y > 1) ? (static_cast<double>(y) / ds_y) : static_cast<double>(y);
            const int y0 = (std::clamp)(static_cast<int>(std::floor(fy)), 0, gy - 1);
            const int y1 = (std::min)(gy - 1, y0 + 1);
            const double ty = fy - y0;
            for (int x = 0; x < nx; ++x) {
                const double fx = (ds_x > 1) ? (static_cast<double>(x) / ds_x) : static_cast<double>(x);
                const int x0 = (std::clamp)(static_cast<int>(std::floor(fx)), 0, gx - 1);
                const int x1 = (std::min)(gx - 1, x0 + 1);
                const double tx = fx - x0;
                const double w00 = gw[static_cast<size_t>(y0) * gx + x0];
                const double w10 = gw[static_cast<size_t>(y0) * gx + x1];
                const double w01 = gw[static_cast<size_t>(y1) * gx + x0];
                const double w11 = gw[static_cast<size_t>(y1) * gx + x1];
                const double wv = (1.0 - ty) * ((1.0 - tx) * w00 + tx * w10) + ty * ((1.0 - tx) * w01 + tx * w11);
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (std::isfinite(z[idx])) {
                    out_w[idx] = wv;
                    out_r[idx] = z[idx] - wv;
                } else {
                    out_w[idx] = z[idx];
                    out_r[idx] = z[idx];
                }
            }
        }
    });
}

// ============================================================================
// Stage 23: Spatial Custom Kernel XML & 2D FFT Spectrum Filter / Preview
// ============================================================================

struct SpatialKernelSpec {
    bool valid = false;
    std::wstring name;
    int kx = 3;
    int ky = 3;
    double divider = 1.0;
    std::vector<double> weights;
};

inline bool LoadSpatialFilterXml(const std::wstring& xmlPath, SpatialKernelSpec& out) {
    out = SpatialKernelSpec{};
    if (xmlPath.empty()) return false;
    std::vector<uint8_t> bytes;
    if (!m11::extfmt::detail::read_all_bytes(xmlPath, bytes) || bytes.size() < 20) return false;

    std::string txt;
    if (bytes.size() >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) {
        std::wstring ws(reinterpret_cast<const wchar_t*>(bytes.data() + 2), (bytes.size() - 2) / 2);
        txt = wide_to_utf8(ws);
    } else {
        txt.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        if (txt.size() >= 3 && static_cast<unsigned char>(txt[0]) == 0xEF &&
            static_cast<unsigned char>(txt[1]) == 0xBB && static_cast<unsigned char>(txt[2]) == 0xBF) {
            txt.erase(0, 3);
        }
    }

    auto read_tag = [&](const char* open_tag, const char* close_tag, size_t from_pos = 0) -> std::string {
        const size_t p0 = txt.find(open_tag, from_pos);
        if (p0 == std::string::npos) return "";
        const size_t v0 = p0 + std::strlen(open_tag);
        const size_t p1 = txt.find(close_tag, v0);
        if (p1 == std::string::npos) return "";
        return txt.substr(v0, p1 - v0);
    };

    const std::string name_s = read_tag("<Name>", "</Name>");
    const std::string xs_s = read_tag("<XSize>", "</XSize>");
    const std::string ys_s = read_tag("<YSize>", "</YSize>");
    const std::string div_s = read_tag("<Divider>", "</Divider>");
    if (xs_s.empty() || ys_s.empty()) return false;

    const int kx = (std::clamp)(static_cast<int>(std::strtol(xs_s.c_str(), nullptr, 10)), 1, 31);
    const int ky = (std::clamp)(static_cast<int>(std::strtol(ys_s.c_str(), nullptr, 10)), 1, 31);
    double divider = div_s.empty() ? 1.0 : std::strtod(div_s.c_str(), nullptr);
    if (!std::isfinite(divider) || std::abs(divider) < 1e-12) divider = 1.0;

    const size_t count = static_cast<size_t>(kx) * static_cast<size_t>(ky);
    std::vector<double> w(count, 0.0);

    size_t buf_pos = txt.find("<Buffer>");
    if (buf_pos == std::string::npos) return false;
    size_t buf_end = txt.find("</Buffer>", buf_pos);
    if (buf_end == std::string::npos) buf_end = txt.size();

    size_t scan = buf_pos;
    size_t seq_idx = 0;
    while (scan < buf_end) {
        const size_t el = txt.find("<element", scan);
        if (el == std::string::npos || el >= buf_end) break;
        const size_t el_end = txt.find("</element>", el);
        if (el_end == std::string::npos || el_end > buf_end) break;
        size_t idx = seq_idx++;
        const size_t idx_attr = txt.find("index=\"", el);
        if (idx_attr != std::string::npos && idx_attr < el_end) {
            idx = static_cast<size_t>(std::strtoull(txt.c_str() + idx_attr + 7, nullptr, 10));
        }
        const std::string vs = read_tag("<value>", "</value>", el);
        if (!vs.empty() && idx < count) {
            const double val = std::strtod(vs.c_str(), nullptr);
            if (std::isfinite(val)) w[idx] = val;
        }
        scan = el_end + 10;
    }

    out.name = name_s.empty() ? filename_of(xmlPath) : utf8_to_wide(name_s);
    out.kx = kx;
    out.ky = ky;
    out.divider = divider;
    out.weights = std::move(w);
    out.valid = (seq_idx > 0);
    return out.valid;
}

inline void op_spatial_custom_kernel(
    std::vector<double>& z,
    int nx,
    int ny,
    const double* weights,
    int kx,
    int ky,
    double divider
) {
    if (nx < 2 || ny <= 0 || z.empty() || !weights || kx < 1 || ky < 1) return;
    if (kx > 31 || ky > 31) return;
    const double div = (std::abs(divider) > 1e-12 && std::isfinite(divider)) ? divider : 1.0;
    const int rx = kx / 2;
    const int ry = (ny <= 1) ? 0 : (ky / 2);

    double sum_all_w = 0.0;
    for (int i = 0; i < kx * ky; ++i) sum_all_w += weights[i];
    const bool is_lowpass = (std::abs(sum_all_w) > 1e-6);

    auto mirror_coord = [](int p, int lim) -> int {
        if (lim <= 1) return 0;
        while (p < 0 || p >= lim) {
            if (p < 0) p = -p;
            if (p >= lim) p = 2 * lim - 2 - p;
        }
        return p;
    };

    std::vector<double> out = z;
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) continue;
                double acc = 0.0;
                double wsum = 0.0;
                int valid_cnt = 0;
                for (int dyi = -ry; dyi <= ry; ++dyi) {
                    const int yy = mirror_coord(y + dyi, ny);
                    const int ky_i = (ny <= 1) ? (ky / 2) : (dyi + ry);
                    for (int dxi = -rx; dxi <= rx; ++dxi) {
                        const int xx = mirror_coord(x + dxi, nx);
                        const double vz = z[static_cast<size_t>(yy) * nx + xx];
                        if (!std::isfinite(vz)) continue;
                        const double kw = weights[static_cast<size_t>(ky_i) * kx + (dxi + rx)];
                        acc += kw * vz;
                        wsum += kw;
                        ++valid_cnt;
                    }
                }
                if (valid_cnt == 0) continue;
                if (is_lowpass && std::abs(wsum) > 1e-12) {
                    out[idx] = acc * (sum_all_w / (wsum * div));
                } else {
                    out[idx] = acc / div;
                }
            }
        }
    });
    z.swap(out);
}

namespace detail {

inline double fft_spectrum_gain(
    double fx,
    double fy,
    int mode, // 0=LowPass, 1=HighPass, 2=BandStop, 3=AngularNotch
    double lambda1_um,
    double lambda2_um,
    double angle_deg,
    double wedge_half_deg
) {
    const double f = std::hypot(fx, fy);
    if (f <= 1e-12) return (mode == 1) ? 0.0 : 1.0; // preserve DC except HighPass

    const double l1 = (std::max)(lambda1_um, 1e-6);
    if (mode == 0) {
        // LowPass: passes wavelengths >= l1
        return std::exp(-kPi * (f * f) * (l1 * l1));
    }
    if (mode == 1) {
        // HighPass: passes wavelengths <= l1
        return 1.0 - std::exp(-kPi * (f * f) * (l1 * l1));
    }
    if (mode == 2) {
        // BandStop: rejects wavelengths between [w_lo .. w_hi]
        const double l2 = (lambda2_um > 1e-6) ? lambda2_um : (l1 * 2.5);
        const double w_lo = (std::min)(l1, l2);
        const double w_hi = (std::max)(l1, l2);
        const double f_lo = 1.0 / w_hi;
        const double f_hi = 1.0 / w_lo;
        if (f >= f_lo && f <= f_hi) return 0.0;
        const double bw = (std::max)(f_hi - f_lo, 1e-9);
        const double roll = 0.2 * bw;
        if (f < f_lo && f >= f_lo - roll) {
            const double t = (f_lo - f) / roll;
            return 0.5 * (1.0 - std::cos(kPi * t));
        }
        if (f > f_hi && f <= f_hi + roll) {
            const double t = (f - f_hi) / roll;
            return 0.5 * (1.0 - std::cos(kPi * t));
        }
        return 1.0;
    }
    // mode == 3: AngularNotch blocking directional frequency wedge around angle_deg +/- wedge_half_deg
    double theta = std::atan2(fy, fx) * 180.0 / kPi;
    double d = std::fmod(theta - angle_deg, 180.0);
    if (d > 90.0) d -= 180.0;
    if (d < -90.0) d += 180.0;
    if (d > 90.0) d -= 180.0;
    const double ad = std::abs(d);
    const double wh = (std::clamp)(wedge_half_deg > 0.0 ? wedge_half_deg : 15.0, 2.0, 80.0);
    if (ad <= wh) return 0.0;
    if (ad < wh + 6.0) {
        const double t = (ad - wh) / 6.0;
        return 0.5 * (1.0 - std::cos(kPi * t));
    }
    return 1.0;
}

} // namespace detail

inline void op_fft_spectrum_filter(
    std::vector<double>& z,
    int nx,
    int ny,
    double dx,
    double dy,
    int mode,
    double lambda1_um,
    double lambda2_um,
    double angle_deg,
    double wedge_half_deg
) {
    if (nx < 4 || ny <= 0 || z.empty()) return;
    double mean = 0.0;
    int vc = 0;
    for (double v : z) if (std::isfinite(v)) { mean += v; ++vc; }
    if (vc == 0) return;
    mean /= static_cast<double>(vc);

    size_t px = 1, py = 1;
    while (px < static_cast<size_t>(nx)) px <<= 1;
    while (py < static_cast<size_t>(ny)) py <<= 1;
    if (ny <= 1) py = 1;

    std::vector<std::complex<double>> grid(px * py, std::complex<double>(0.0, 0.0));
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                const double v = z[static_cast<size_t>(y) * nx + x];
                grid[static_cast<size_t>(y) * px + x] = std::complex<double>(std::isfinite(v) ? (v - mean) : 0.0, 0.0);
            }
        }
    });

    detail::fft_2d_inplace(grid, px, py, false);

    const double dx_s = (std::max)(dx, 1e-9), dy_s = (std::max)(dy, 1e-9);
    detail::parallel_for_rows(0, static_cast<int>(py), static_cast<int>(px), [&](int y0, int y1) {
        for (int yi = y0; yi < y1; ++yi) {
            const size_t ky = static_cast<size_t>(yi);
            const double fy = (py > 1)
                ? ((ky <= py / 2 ? static_cast<double>(ky) : static_cast<double>(ky) - static_cast<double>(py)) / (py * dy_s))
                : 0.0;
            for (size_t kx = 0; kx < px; ++kx) {
                const double fx = (kx <= px / 2 ? static_cast<double>(kx) : static_cast<double>(kx) - static_cast<double>(px)) / (px * dx_s);
                const double gain = detail::fft_spectrum_gain(fx, fy, mode, lambda1_um, lambda2_um, angle_deg, wedge_half_deg);
                grid[ky * px + kx] *= gain;
            }
        }
    });

    detail::fft_2d_inplace(grid, px, py, true);

    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (std::isfinite(z[idx])) {
                    z[idx] = grid[static_cast<size_t>(y) * px + x].real() + ((mode == 1) ? 0.0 : mean);
                }
            }
        }
    });
}

inline void ComputeFftLogSpectrumPreview(
    const StudiableGrid& g,
    int outN,
    std::vector<double>& logMag01,
    const OpRecord* maskOp,
    std::vector<uint8_t>& mask01
) {
    logMag01.clear();
    mask01.clear();
    if (g.empty() || g.nx < 4 || g.ny < 1 || outN < 16) return;

    const int N = (std::clamp)(outN, 16, 512);
    size_t px = 1, py = 1;
    while (px < static_cast<size_t>(g.nx) && px < 512ULL) px <<= 1;
    while (py < static_cast<size_t>(g.ny) && py < 512ULL) py <<= 1;
    if (px < 16ULL) px = 16ULL;
    if (g.ny <= 1) py = 1ULL;
    else if (py < 16ULL) py = 16ULL;

    double mean = 0.0;
    size_t vc = 0;
    for (double v : g.z_um) if (std::isfinite(v)) { mean += v; ++vc; }
    if (vc > 0) mean /= static_cast<double>(vc);

    std::vector<std::complex<double>> grid(px * py, std::complex<double>(0.0, 0.0));
    for (size_t y = 0; y < py; ++y) {
        const int sy = (g.ny > 1) ? (std::min)(g.ny - 1, static_cast<int>((y * static_cast<size_t>(g.ny)) / py)) : 0;
        for (size_t x = 0; x < px; ++x) {
            const int sx = (std::min)(g.nx - 1, static_cast<int>((x * static_cast<size_t>(g.nx)) / px));
            const double v = g.z_um[static_cast<size_t>(sy) * g.nx + sx];
            grid[y * px + x] = std::complex<double>(std::isfinite(v) ? (v - mean) : 0.0, 0.0);
        }
    }

    detail::fft_2d_inplace(grid, px, py, false);

    const double dx_eff = (std::max)(g.dx_um, 1e-9) * (static_cast<double>(g.nx) / static_cast<double>(px));
    const double dy_eff = (g.ny > 1) ? ((std::max)(g.dy_um, 1e-9) * (static_cast<double>(g.ny) / static_cast<double>(py))) : dx_eff;

    logMag01.assign(static_cast<size_t>(N) * N, 0.0);
    mask01.assign(static_cast<size_t>(N) * N, 1u);
    double max_log = 0.0;
    for (int oy = 0; oy < N; ++oy) {
        const size_t sy = (py > 1) ? ((static_cast<size_t>(oy) * py / static_cast<size_t>(N) + py / 2) % py) : 0ULL;
        const double fy = (py > 1)
            ? ((sy <= py / 2 ? static_cast<double>(sy) : static_cast<double>(sy) - static_cast<double>(py)) / (py * dy_eff))
            : 0.0;
        for (int ox = 0; ox < N; ++ox) {
            const size_t sx = (static_cast<size_t>(ox) * px / static_cast<size_t>(N) + px / 2) % px;
            const double fx = (sx <= px / 2 ? static_cast<double>(sx) : static_cast<double>(sx) - static_cast<double>(px)) / (px * dx_eff);
            const double lm = std::log(1.0 + std::abs(grid[sy * px + sx]));
            logMag01[static_cast<size_t>(oy) * N + ox] = lm;
            if (lm > max_log) max_log = lm;
            if (maskOp) {
                const double gain = detail::fft_spectrum_gain(
                    fx, fy,
                    static_cast<int>(maskOp->p1),
                    maskOp->cutoff_um,
                    maskOp->p2,
                    maskOp->p3,
                    maskOp->aux_p1);
                mask01[static_cast<size_t>(oy) * N + ox] = (gain >= 0.5) ? 1u : 0u;
            }
        }
    }
    if (max_log > 1e-12) {
        const double inv = 1.0 / max_log;
        for (double& v : logMag01) v = (std::clamp)(v * inv, 0.0, 1.0);
    }
}

inline void op_math_sq(std::vector<double>& z) {
    for (double& v : z) {
        if (std::isfinite(v)) v = v * v;
    }
}

inline void op_math_diff(std::vector<double>& z, int nx, int ny, double dx, double dy) {
    if (nx < 2 || ny <= 0 || z.empty()) return;
    std::vector<double> out(z.size(), std::numeric_limits<double>::quiet_NaN());
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            size_t idx = static_cast<size_t>(y) * nx + x;
            double c = z[idx];
            if (!std::isfinite(c)) continue;
            int xl = (std::max)(0, x - 1), xr = (std::min)(nx - 1, x + 1);
            double zl = z[static_cast<size_t>(y) * nx + xl];
            double zr = z[static_cast<size_t>(y) * nx + xr];
            double gx = (std::isfinite(zl) && std::isfinite(zr) && xr > xl)
                ? ((zr - zl) / ((xr - xl) * (std::max)(dx, 1e-9))) : 0.0;
            double gy = 0.0;
            if (ny > 1) {
                int yu = (std::max)(0, y - 1), yd = (std::min)(ny - 1, y + 1);
                double zu = z[static_cast<size_t>(yu) * nx + x];
                double zd = z[static_cast<size_t>(yd) * nx + x];
                if (std::isfinite(zu) && std::isfinite(zd) && yd > yu) {
                    gy = (zd - zu) / ((yd - yu) * (std::max)(dy, 1e-9));
                }
            }
            out[idx] = std::hypot(gx, gy);
        }
    }
    z.swap(out);
}

inline void op_morph_filter(std::vector<double>& z, int nx, int ny, int radius_px = 1, bool close_then_open = true) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    const int r = (std::clamp)(radius_px, 1, 3);
    const int ry = (ny <= 1) ? 0 : r;
    auto morph_pass = [&](const std::vector<double>& src, bool dilate) {
        std::vector<double> dst = src;
        detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
            for (int y = y0; y < y1; ++y) {
                for (int x = 0; x < nx; ++x) {
                    size_t idx = static_cast<size_t>(y) * nx + x;
                    if (!std::isfinite(src[idx])) continue;
                    double best = src[idx];
                    for (int dyi = -ry; dyi <= ry; ++dyi) {
                        int yy = (std::clamp)(y + dyi, 0, ny - 1);
                        for (int dxi = -r; dxi <= r; ++dxi) {
                            int xx = (std::clamp)(x + dxi, 0, nx - 1);
                            double nv = src[static_cast<size_t>(yy) * nx + xx];
                            if (std::isfinite(nv)) best = dilate ? (std::max)(best, nv) : (std::min)(best, nv);
                        }
                    }
                    dst[idx] = best;
                }
            }
        });
        return dst;
    };
    if (close_then_open) {
        auto d = morph_pass(z, true);
        auto c = morph_pass(d, false);
        auto e = morph_pass(c, false);
        z = morph_pass(e, true);
    } else {
        auto e = morph_pass(z, false);
        z = morph_pass(e, true);
    }
}

inline void op_tip_deconv(
    std::vector<double>& z, int nx, int ny, double dx, double dy,
    double tip_radius_um = 2.0, double half_cone_angle_deg = 35.0, bool conical = false
) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    const double R = (tip_radius_um > 0.0) ? tip_radius_um : 2.0;
    const double alpha_deg = (std::clamp)((half_cone_angle_deg > 0.0) ? half_cone_angle_deg : 35.0, 5.0, 85.0);
    const double alpha_rad = alpha_deg * (kPi / 180.0);
    const double dx_s = (std::max)(dx, 1e-6);
    const double dy_s = (std::max)(dy, 1e-6);
    const double d_min = (std::min)(dx_s, dy_s);

    int kr = static_cast<int>(std::llround(R / d_min));
    if (conical) kr = (std::max)(kr, 2);
    kr = (std::clamp)(kr, 1, 8);
    const int ry = (ny <= 1) ? 0 : kr;
    const double r_trans = R * std::cos(alpha_rad);
    const double tan_alpha = (std::max)(std::tan(alpha_rad), 1e-4);

    std::vector<double> out = z;
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) continue;
                double best = z[idx];
                for (int dyi = -ry; dyi <= ry; ++dyi) {
                    const int yy = (std::clamp)(y + dyi, 0, ny - 1);
                    for (int dxi = -kr; dxi <= kr; ++dxi) {
                        if (dxi * dxi + dyi * dyi > kr * kr) continue;
                        const int xx = (std::clamp)(x + dxi, 0, nx - 1);
                        const double nv = z[static_cast<size_t>(yy) * nx + xx];
                        if (!std::isfinite(nv)) continue;
                        const double r = std::hypot(dxi * dx_s, dyi * dy_s);
                        double tip_h = 0.0;
                        if (conical) {
                            if (r <= r_trans) {
                                tip_h = R - std::sqrt((std::max)(0.0, R * R - r * r));
                            } else {
                                tip_h = R * (1.0 - std::sin(alpha_rad)) + (r - r_trans) / tan_alpha;
                            }
                        } else {
                            if (r <= R) {
                                tip_h = R - std::sqrt((std::max)(0.0, R * R - r * r));
                            } else {
                                // Parabolic extension when pixel step exceeds R (e.g., 0.02 um AFM tip on 2 um grid)
                                tip_h = (r * r) / (2.0 * R);
                            }
                        }
                        best = (std::min)(best, nv + tip_h);
                    }
                }
                out[idx] = best;
            }
        }
    });
    z.swap(out);
}

inline void op_level_mean(std::vector<double>& z) {
    double sum = 0.0;
    size_t cnt = 0;
    for (double v : z) {
        if (std::isfinite(v)) { sum += v; ++cnt; }
    }
    if (cnt == 0) return;
    const double mean = sum / static_cast<double>(cnt);
    for (double& v : z) {
        if (std::isfinite(v)) v -= mean;
    }
}

inline void op_form_poly2_fallback(std::vector<double>& z, int nx, int ny) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    const double inv_x = 2.0 / (std::max)(1, nx - 1);
    if (ny <= 1) {
        constexpr int M1 = 3;
        double A[M1][M1 + 1] = {};
        int valid_cnt = 0;
        for (int x = 0; x < nx; ++x) {
            const double v = z[static_cast<size_t>(x)];
            if (!std::isfinite(v)) continue;
            const double ux = x * inv_x - 1.0;
            const double phi[M1] = {1.0, ux, ux * ux};
            for (int r = 0; r < M1; ++r) {
                for (int c = r; c < M1; ++c) A[r][c] += phi[r] * phi[c];
                A[r][M1] += phi[r] * v;
            }
            ++valid_cnt;
        }
        if (valid_cnt < M1 + 1) return;
        for (int r = 0; r < M1; ++r)
            for (int c = 0; c < r; ++c)
                A[r][c] = A[c][r];
        for (int col = 0; col < M1; ++col) {
            int piv = col;
            for (int r = col + 1; r < M1; ++r)
                if (std::abs(A[r][col]) > std::abs(A[piv][col])) piv = r;
            if (std::abs(A[piv][col]) < 1e-18) return;
            if (piv != col) for (int c = col; c <= M1; ++c) std::swap(A[col][c], A[piv][c]);
            const double inv = 1.0 / A[col][col];
            for (int c = col; c <= M1; ++c) A[col][c] *= inv;
            for (int r = 0; r < M1; ++r) {
                if (r == col) continue;
                const double f = A[r][col];
                for (int c = col; c <= M1; ++c) A[r][c] -= f * A[col][c];
            }
        }
        for (int i = 0; i < M1; ++i) if (!std::isfinite(A[i][M1])) return;
        for (int x = 0; x < nx; ++x) {
            if (!std::isfinite(z[static_cast<size_t>(x)])) continue;
            const double ux = x * inv_x - 1.0;
            z[static_cast<size_t>(x)] -= (A[0][M1] + A[1][M1] * ux + A[2][M1] * ux * ux);
        }
        return;
    }

    constexpr int M = 6;
    double A[M][M + 1] = {};
    int valid_cnt = 0;
    const double inv_y = 2.0 / (std::max)(1, ny - 1);

    for (int y = 0; y < ny; ++y) {
        const double uy = y * inv_y - 1.0;
        const double uy2 = uy * uy;
        for (int x = 0; x < nx; ++x) {
            const double v = z[static_cast<size_t>(y) * nx + x];
            if (!std::isfinite(v)) continue;
            const double ux = x * inv_x - 1.0;
            const double phi[M] = {1.0, ux, uy, ux * ux, ux * uy, uy2};
            for (int r = 0; r < M; ++r) {
                for (int c = r; c < M; ++c) A[r][c] += phi[r] * phi[c];
                A[r][M] += phi[r] * v;
            }
            ++valid_cnt;
        }
    }
    if (valid_cnt < M + 1) return;
    for (int r = 0; r < M; ++r)
        for (int c = 0; c < r; ++c)
            A[r][c] = A[c][r];
    for (int i = 0; i < M; ++i) A[i][i] += 1e-12;

    for (int col = 0; col < M; ++col) {
        int piv = col;
        for (int r = col + 1; r < M; ++r)
            if (std::abs(A[r][col]) > std::abs(A[piv][col])) piv = r;
        if (std::abs(A[piv][col]) < 1e-18) return;
        if (piv != col) for (int c = col; c <= M; ++c) std::swap(A[col][c], A[piv][c]);
        const double inv = 1.0 / A[col][col];
        for (int c = col; c <= M; ++c) A[col][c] *= inv;
        for (int r = 0; r < M; ++r) {
            if (r == col) continue;
            const double f = A[r][col];
            for (int c = col; c <= M; ++c) A[r][c] -= f * A[col][c];
        }
    }

    double coef[M];
    for (int i = 0; i < M; ++i) {
        if (!std::isfinite(A[i][M])) return;
        coef[i] = A[i][M];
    }
    for (int y = 0; y < ny; ++y) {
        const double uy = y * inv_y - 1.0;
        const double uy2 = uy * uy;
        for (int x = 0; x < nx; ++x) {
            const size_t idx = static_cast<size_t>(y) * nx + x;
            if (!std::isfinite(z[idx])) continue;
            const double ux = x * inv_x - 1.0;
            const double fit = coef[0] + coef[1] * ux + coef[2] * uy
                             + coef[3] * ux * ux + coef[4] * ux * uy + coef[5] * uy2;
            z[idx] -= fit;
        }
    }
}

inline void op_form_analytical(
    std::vector<double>& z,
    int nx,
    int ny,
    double dx,
    double dy,
    int mode, // 4=Sphere, 5=Cylinder, 6=Cone, 7=Asphere
    AnalyticalFormFit* outFit = nullptr
) {
    if (nx < 4 || ny < 2 || z.empty()) return;
    const double dx_s = (std::max)(dx, 1e-9);
    const double dy_s = (std::max)(dy, 1e-9);
    double zmin0 = 1e30, zmax0 = -1e30;
    for (double v : z) {
        if (std::isfinite(v)) {
            if (v < zmin0) zmin0 = v;
            if (v > zmax0) zmax0 = v;
        }
    }
    if (!std::isfinite(zmin0)) return;
    const double sz_before = zmax0 - zmin0;

    const double cx0 = 0.5 * static_cast<double>(nx - 1) * dx_s;
    const double cy0 = 0.5 * static_cast<double>(ny - 1) * dy_s;

    // Collect strided fitting subset (~2500 pts max) for fast non-linear Gauss-Newton
    struct Pt3 { double u, v, z; };
    std::vector<Pt3> pts;
    const int sx = (std::max)(1, nx / 48);
    const int sy = (std::max)(1, ny / 48);
    pts.reserve(2600);
    for (int y = 0; y < ny; y += sy) {
        const double py = static_cast<double>(y) * dy_s - cy0;
        for (int x = 0; x < nx; x += sx) {
            const double vz = z[static_cast<size_t>(y) * nx + x];
            if (std::isfinite(vz)) pts.push_back({static_cast<double>(x) * dx_s - cx0, py, vz});
        }
    }
    if (pts.size() < 8) return;

    AnalyticalFormFit fit;
    fit.mode = mode;
    fit.sz_before = sz_before;

    // Fit quadric z = a0 + a1*u + a2*v + a3*u^2 + a4*u*v + a5*v^2
    std::vector<double> Q(6 * 7, 0.0);
    for (const auto& p : pts) {
        const double phi[6] = {1.0, p.u, p.v, p.u * p.u, p.u * p.v, p.v * p.v};
        for (int r = 0; r < 6; ++r) {
            for (int c = 0; c < 6; ++c) Q[static_cast<size_t>(r) * 7 + c] += phi[r] * phi[c];
            Q[static_cast<size_t>(r) * 7 + 6] += phi[r] * p.z;
        }
    }
    for (int i = 0; i < 6; ++i) Q[static_cast<size_t>(i) * 7 + i] += 1e-12;
    if (!detail::solve_linear_system(Q, 6)) return;
    const double qa[6] = {Q[6], Q[13], Q[20], Q[27], Q[34], Q[41]};

    if (mode == 4) {
        // Sphere: z = zc + sign * sqrt(R^2 - ((u - uc)^2 + (v - vc)^2))
        std::vector<double> S4(4 * 5, 0.0);
        for (const auto& p : pts) {
            const double r2 = p.u * p.u + p.v * p.v;
            const double phi[4] = {1.0, p.u, p.v, r2};
            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4; ++c) S4[static_cast<size_t>(r) * 5 + c] += phi[r] * phi[c];
                S4[static_cast<size_t>(r) * 5 + 4] += phi[r] * p.z;
            }
        }
        if (!detail::solve_linear_system(S4, 4)) return;
        const double c0 = S4[4], c1 = S4[9], c2 = S4[14], c3 = S4[19];
        if (std::abs(c3) < 1e-12) return;
        const double sign = (c3 < 0.0) ? 1.0 : -1.0;
        double R = 1.0 / (2.0 * std::abs(c3));
        double uc = -c1 / (2.0 * c3);
        double vc = -c2 / (2.0 * c3);
        double zc = c0 - c3 * (uc * uc + vc * vc) - sign * R;

        for (int it = 0; it < 8; ++it) {
            std::vector<double> JtJ(4 * 5, 0.0);
            size_t cnt_ok = 0;
            for (const auto& p : pts) {
                const double du = p.u - uc, dv = p.v - vc;
                const double d2 = du * du + dv * dv;
                const double rad = R * R - d2;
                if (rad <= 1e-6) continue;
                const double sq = std::sqrt(rad);
                const double err = p.z - (zc + sign * sq);
                const double J[4] = {
                    sign * du / sq,
                    sign * dv / sq,
                    sign * R / sq,
                    1.0
                };
                for (int r = 0; r < 4; ++r) {
                    for (int c = 0; c < 4; ++c) JtJ[static_cast<size_t>(r) * 5 + c] += J[r] * J[c];
                    JtJ[static_cast<size_t>(r) * 5 + 4] += J[r] * err;
                }
                ++cnt_ok;
            }
            if (cnt_ok < 8) break;
            for (int i = 0; i < 4; ++i) JtJ[static_cast<size_t>(i) * 5 + i] += 1e-9;
            if (!detail::solve_linear_system(JtJ, 4)) break;
            const double du_s = (std::clamp)(JtJ[4], -R * 0.25, R * 0.25);
            const double dv_s = (std::clamp)(JtJ[9], -R * 0.25, R * 0.25);
            const double dR_s = (std::clamp)(JtJ[14], -R * 0.25, R * 0.25);
            const double dz_s = JtJ[19];
            uc += du_s; vc += dv_s; R = (std::max)(1.0, R + dR_s); zc += dz_s;
            if (std::abs(dR_s) < 1e-6 * R && std::abs(du_s) + std::abs(dv_s) < 1e-6) break;
        }
        fit.radius_um = R;
        fit.valid = std::isfinite(R) && R > 0.0;
        for (int y = 0; y < ny; ++y) {
            const double dv = static_cast<double>(y) * dy_s - cy0 - vc;
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) continue;
                const double du = static_cast<double>(x) * dx_s - cx0 - uc;
                const double rad = R * R - (du * du + dv * dv);
                const double fz = (rad > 0.0) ? (zc + sign * std::sqrt(rad)) : (c0 + c1 * (du + uc) + c2 * (dv + vc) + c3 * ((du + uc) * (du + uc) + (dv + vc) * (dv + vc)));
                z[idx] -= fz;
            }
        }
    } else if (mode == 5) {
        // Cylinder: 2x2 Hessian eigen-axis -> circular cross-section Gauss-Newton
        const double Hxx = qa[3], Hxy = 0.5 * qa[4], Hyy = qa[5];
        const double theta_curv = 0.5 * std::atan2(2.0 * Hxy, Hxx - Hyy); // direction of principal curvature 1
        const double cos_t = std::cos(theta_curv), sin_t = std::sin(theta_curv);
        const double lam1 = Hxx * cos_t * cos_t + 2.0 * Hxy * cos_t * sin_t + Hyy * sin_t * sin_t;
        const double lam2 = Hxx + Hyy - lam1;
        // Cross-section direction has larger |lambda|
        double psi = (std::abs(lam1) >= std::abs(lam2)) ? theta_curv : (theta_curv + 0.5 * kPi);
        double k_perp = (std::abs(lam1) >= std::abs(lam2)) ? lam1 : lam2;
        if (std::abs(k_perp) < 1e-12) return;

        const double sign = (k_perp < 0.0) ? 1.0 : -1.0;
        double R = 1.0 / (2.0 * std::abs(k_perp));
        double nx_p = std::cos(psi), ny_p = std::sin(psi);
        const double lin_s = qa[1] * nx_p + qa[2] * ny_p;
        double sc = -lin_s / (2.0 * k_perp);
        double tilt_t = -qa[1] * ny_p + qa[2] * nx_p;
        double zc = qa[0] - k_perp * sc * sc - sign * R;

        for (int it = 0; it < 10; ++it) {
            std::vector<double> JtJ(5 * 6, 0.0);
            size_t cnt_ok = 0;
            const double cp = std::cos(psi), sp = std::sin(psi);
            for (const auto& p : pts) {
                const double s = p.u * cp + p.v * sp;
                const double t = -p.u * sp + p.v * cp;
                const double ds = s - sc;
                const double rad = R * R - ds * ds;
                if (rad <= 1e-6) continue;
                const double sq = std::sqrt(rad);
                const double err = p.z - (zc + sign * sq + tilt_t * t);
                const double dsdpsi = t;
                const double dtdpsi = -s;
                const double J[5] = {
                    sign * ds * dsdpsi / (-sq) + tilt_t * dtdpsi, // d/dpsi
                    sign * ds / sq,                               // d/dsc
                    sign * R / sq,                                // d/dR
                    1.0,                                          // d/dzc
                    t                                             // d/dtilt_t
                };
                for (int r = 0; r < 5; ++r) {
                    for (int c = 0; c < 5; ++c) JtJ[static_cast<size_t>(r) * 6 + c] += J[r] * J[c];
                    JtJ[static_cast<size_t>(r) * 6 + 5] += J[r] * err;
                }
                ++cnt_ok;
            }
            if (cnt_ok < 8) break;
            for (int i = 0; i < 5; ++i) JtJ[static_cast<size_t>(i) * 6 + i] += 1e-9;
            if (!detail::solve_linear_system(JtJ, 5)) break;
            const double dpsi = (std::clamp)(JtJ[5], -0.25, 0.25);
            const double dsc = (std::clamp)(JtJ[11], -R * 0.25, R * 0.25);
            const double dR = (std::clamp)(JtJ[17], -R * 0.25, R * 0.25);
            psi += dpsi; sc += dsc; R = (std::max)(1.0, R + dR);
            zc += JtJ[23]; tilt_t += JtJ[29];
            if (std::abs(dR) < 1e-6 * R && std::abs(dpsi) < 1e-6) break;
        }
        double axis_deg = std::fmod((psi + 0.5 * kPi) * 180.0 / kPi + 360.0, 180.0);
        fit.radius_um = R;
        fit.angle_deg = axis_deg;
        fit.valid = std::isfinite(R) && R > 0.0;

        const double cp = std::cos(psi), sp = std::sin(psi);
        for (int y = 0; y < ny; ++y) {
            const double v = static_cast<double>(y) * dy_s - cy0;
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) continue;
                const double u = static_cast<double>(x) * dx_s - cx0;
                const double s = u * cp + v * sp;
                const double t = -u * sp + v * cp;
                const double ds = s - sc;
                const double rad = R * R - ds * ds;
                const double fz = (rad > 0.0) ? (zc + sign * std::sqrt(rad) + tilt_t * t)
                                              : (qa[0] + qa[1] * u + qa[2] * v + qa[3] * u * u + qa[4] * u * v + qa[5] * v * v);
                z[idx] -= fz;
            }
        }
    } else if (mode == 6) {
        // Cone: z = z0 + k_slope * sqrt((u-uc)^2 + (v-vc)^2 + eps) + tx*u + ty*v
        const double det = 4.0 * qa[3] * qa[5] - qa[4] * qa[4];
        double uc = 0.0, vc = 0.0;
        if (std::abs(det) > 1e-18) {
            uc = (qa[4] * qa[2] - 2.0 * qa[5] * qa[1]) / det;
            vc = (qa[4] * qa[1] - 2.0 * qa[3] * qa[2]) / det;
            const double lim = (std::max)(cx0, cy0) * 1.5;
            uc = (std::clamp)(uc, -lim, lim);
            vc = (std::clamp)(vc, -lim, lim);
        }
        double z0 = qa[0], ks = (qa[3] + qa[5] >= 0.0 ? 0.1 : -0.1), tx = 0.0, ty = 0.0;
        const double eps_r2 = (std::max)(dx_s * dy_s * 0.01, 1e-6);
        for (int it = 0; it < 12; ++it) {
            std::vector<double> JtJ(6 * 7, 0.0);
            for (const auto& p : pts) {
                const double du = p.u - uc, dv = p.v - vc;
                const double r = std::sqrt(du * du + dv * dv + eps_r2);
                const double err = p.z - (z0 + ks * r + tx * p.u + ty * p.v);
                const double J[6] = {1.0, r, -ks * du / r, -ks * dv / r, p.u, p.v};
                for (int r_i = 0; r_i < 6; ++r_i) {
                    for (int c_i = 0; c_i < 6; ++c_i) JtJ[static_cast<size_t>(r_i) * 7 + c_i] += J[r_i] * J[c_i];
                    JtJ[static_cast<size_t>(r_i) * 7 + 6] += J[r_i] * err;
                }
            }
            for (int i = 0; i < 6; ++i) JtJ[static_cast<size_t>(i) * 7 + i] += 1e-8;
            if (!detail::solve_linear_system(JtJ, 6)) break;
            z0 += JtJ[6]; ks += JtJ[13];
            uc += (std::clamp)(JtJ[20], -cx0 * 0.5, cx0 * 0.5);
            vc += (std::clamp)(JtJ[27], -cy0 * 0.5, cy0 * 0.5);
            tx += JtJ[34]; ty += JtJ[41];
            if (std::abs(JtJ[13]) < 1e-7 && std::abs(JtJ[20]) + std::abs(JtJ[27]) < 1e-5) break;
        }
        fit.half_angle_deg = (std::abs(ks) > 1e-9) ? (std::atan(1.0 / std::abs(ks)) * 180.0 / kPi) : 90.0;
        fit.valid = std::isfinite(fit.half_angle_deg);
        for (int y = 0; y < ny; ++y) {
            const double v = static_cast<double>(y) * dy_s - cy0;
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) continue;
                const double u = static_cast<double>(x) * dx_s - cx0;
                const double r = std::sqrt((u - uc) * (u - uc) + (v - vc) * (v - vc) + eps_r2);
                z[idx] -= (z0 + ks * r + tx * u + ty * v);
            }
        }
    } else {
        // 4th-Order Asphere: z = z0 + tx*u + ty*v + a2*r^2 + a4*r^4 around (uc, vc)
        const double k_iso = 0.5 * (qa[3] + qa[5]);
        double uc = (std::abs(k_iso) > 1e-12) ? (-qa[1] / (2.0 * k_iso)) : 0.0;
        double vc = (std::abs(k_iso) > 1e-12) ? (-qa[2] / (2.0 * k_iso)) : 0.0;
        double z0 = qa[0], tx = 0.0, ty = 0.0, a2 = k_iso, a4 = 0.0;
        for (int it = 0; it < 4; ++it) {
            std::vector<double> M(5 * 6, 0.0);
            for (const auto& p : pts) {
                const double du = p.u - uc, dv = p.v - vc;
                const double r2 = du * du + dv * dv;
                const double phi[5] = {1.0, p.u, p.v, r2, r2 * r2};
                for (int r = 0; r < 5; ++r) {
                    for (int c = 0; c < 5; ++c) M[static_cast<size_t>(r) * 6 + c] += phi[r] * phi[c];
                    M[static_cast<size_t>(r) * 6 + 5] += phi[r] * p.z;
                }
            }
            for (int i = 0; i < 5; ++i) M[static_cast<size_t>(i) * 6 + i] += 1e-14;
            if (!detail::solve_linear_system(M, 5)) break;
            z0 = M[5]; tx = M[11]; ty = M[17]; a2 = M[23]; a4 = M[29];
            if (std::abs(a2) > 1e-12) {
                uc = (std::clamp)(uc - tx / (2.0 * a2) * 0.5, -cx0, cx0);
                vc = (std::clamp)(vc - ty / (2.0 * a2) * 0.5, -cy0, cy0);
            }
        }
        fit.radius_um = (std::abs(a2) > 1e-12) ? (1.0 / (2.0 * std::abs(a2))) : 0.0;
        fit.a4_coeff = a4;
        fit.conic_k = (fit.radius_um > 0.0) ? (-8.0 * a4 * fit.radius_um * fit.radius_um * fit.radius_um - 1.0) : 0.0;
        fit.valid = std::isfinite(fit.radius_um) && fit.radius_um > 0.0;
        for (int y = 0; y < ny; ++y) {
            const double v = static_cast<double>(y) * dy_s - cy0;
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) continue;
                const double u = static_cast<double>(x) * dx_s - cx0;
                const double r2 = (u - uc) * (u - uc) + (v - vc) * (v - vc);
                z[idx] -= (z0 + tx * u + ty * v + a2 * r2 + a4 * r2 * r2);
            }
        }
    }

    double zmin1 = 1e30, zmax1 = -1e30;
    for (double v : z) {
        if (std::isfinite(v)) {
            if (v < zmin1) zmin1 = v;
            if (v > zmax1) zmax1 = v;
        }
    }
    fit.sz_after = std::isfinite(zmin1) ? (zmax1 - zmin1) : sz_before;
    if (outFit) *outFit = fit;
}

inline void op_threshold_fallback(std::vector<double>& z, double lo_pct, double hi_pct, bool set_nmp) {
    if (z.empty()) return;
    double zmin = std::numeric_limits<double>::infinity();
    double zmax = -std::numeric_limits<double>::infinity();
    for (double v : z) {
        if (std::isfinite(v)) {
            if (v < zmin) zmin = v;
            if (v > zmax) zmax = v;
        }
    }
    if (!std::isfinite(zmin) || zmax <= zmin) return;
    double p_lo = (std::clamp)(lo_pct, 0.0, 100.0);
    double p_hi = (std::clamp)(hi_pct, 0.0, 100.0);
    if (p_hi < p_lo) std::swap(p_lo, p_hi);
    const double lo_z = zmin + (p_lo / 100.0) * (zmax - zmin);
    const double hi_z = zmin + (p_hi / 100.0) * (zmax - zmin);
    for (double& v : z) {
        if (!std::isfinite(v)) continue;
        if (v < lo_z || v > hi_z) {
            v = set_nmp ? std::numeric_limits<double>::quiet_NaN() : (std::clamp)(v, lo_z, hi_z);
        }
    }
}

inline void op_remove_outliers_sigma(std::vector<double>& z, int nx, int ny, double sigma_thresh) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    const double thr = (sigma_thresh > 0.0) ? sigma_thresh : 3.0;
    std::vector<double> valid;
    valid.reserve(z.size());
    for (double v : z) if (std::isfinite(v)) valid.push_back(v);
    if (valid.size() < 9) return;
    std::nth_element(valid.begin(), valid.begin() + static_cast<ptrdiff_t>(valid.size() / 2), valid.end());
    const double gmed = valid[valid.size() / 2];
    for (double& v : valid) v = std::abs(v - gmed);
    std::nth_element(valid.begin(), valid.begin() + static_cast<ptrdiff_t>(valid.size() / 2), valid.end());
    const double mad = (std::max)(valid[valid.size() / 2] * 1.4826, 1e-6);

    std::vector<double> out = z;
    double nb[9];
    for (int y = 0; y < ny; ++y) {
        for (int x = 0; x < nx; ++x) {
            const size_t idx = static_cast<size_t>(y) * nx + x;
            const double v = z[idx];
            if (!std::isfinite(v)) continue;
            int cnt = 0;
            for (int dyi = -1; dyi <= 1; ++dyi) {
                if (ny <= 1 && dyi != 0) continue;
                const int yy = (std::clamp)(y + dyi, 0, ny - 1);
                for (int dxi = -1; dxi <= 1; ++dxi) {
                    if (dxi == 0 && dyi == 0) continue;
                    const int xx = (std::clamp)(x + dxi, 0, nx - 1);
                    const double nv = z[static_cast<size_t>(yy) * nx + xx];
                    if (std::isfinite(nv)) nb[cnt++] = nv;
                }
            }
            if (cnt >= 2) {
                std::sort(nb, nb + cnt);
                const double lmed = nb[cnt / 2];
                double diffs[9];
                for (int k = 0; k < cnt; ++k) diffs[k] = std::abs(nb[k] - lmed);
                std::sort(diffs, diffs + cnt);
                const double lmad = (std::max)(diffs[cnt / 2] * 1.4826, mad * 0.25);
                if (std::abs(v - lmed) > thr * lmad) {
                    out[idx] = lmed;
                }
            }
        }
    }
    z.swap(out);
}

inline void op_spatial_gaussian_3x3_fallback(std::vector<double>& z, int nx, int ny) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    static constexpr double k1d[3] = {1.0, 2.0, 1.0};
    std::vector<double> tmp(z.size());
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) { tmp[idx] = z[idx]; continue; }
                double ws = 0.0, vs = 0.0;
                for (int k = -1; k <= 1; ++k) {
                    const int xx = (std::clamp)(x + k, 0, nx - 1);
                    const double v = z[static_cast<size_t>(y) * nx + xx];
                    if (std::isfinite(v)) { ws += k1d[k + 1]; vs += k1d[k + 1] * v; }
                }
                tmp[idx] = (ws > 0.0) ? (vs / ws) : z[idx];
            }
        }
    });
    if (ny <= 1) { z.swap(tmp); return; }
    std::vector<double> out(z.size());
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(tmp[idx])) { out[idx] = tmp[idx]; continue; }
                double ws = 0.0, vs = 0.0;
                for (int k = -1; k <= 1; ++k) {
                    const int yy = (std::clamp)(y + k, 0, ny - 1);
                    const double v = tmp[static_cast<size_t>(yy) * nx + x];
                    if (std::isfinite(v)) { ws += k1d[k + 1]; vs += k1d[k + 1] * v; }
                }
                out[idx] = (ws > 0.0) ? (vs / ws) : tmp[idx];
            }
        }
    });
    z.swap(out);
}

inline void op_spatial_median_fallback(std::vector<double>& z, int nx, int ny) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    std::vector<double> out = z;
    const int ry = (ny <= 1) ? 0 : 1;
    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
        double nb[9];
        for (int y = y0; y < y1; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                if (!std::isfinite(z[idx])) continue;
                int cnt = 0;
                for (int dyi = -ry; dyi <= ry; ++dyi) {
                    const int yy = (std::clamp)(y + dyi, 0, ny - 1);
                    for (int dxi = -1; dxi <= 1; ++dxi) {
                        const int xx = (std::clamp)(x + dxi, 0, nx - 1);
                        const double v = z[static_cast<size_t>(yy) * nx + xx];
                        if (std::isfinite(v)) nb[cnt++] = v;
                    }
                }
                if (cnt > 0) {
                    std::sort(nb, nb + cnt);
                    out[idx] = (cnt % 2 == 1) ? nb[cnt / 2] : 0.5 * (nb[cnt / 2 - 1] + nb[cnt / 2]);
                }
            }
        }
    });
    z.swap(out);
}

inline void op_spatial_mexican_hat_7x7_fallback(std::vector<double>& z, int nx, int ny) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    static constexpr double kMex7x7[7][7] = {
        { 0,  0, -1, -1, -1,  0,  0},
        { 0, -1, -3, -3, -3, -1,  0},
        {-1, -3,  0,  7,  0, -3, -1},
        {-1, -3,  7, 24,  7, -3, -1},
        {-1, -3,  0,  7,  0, -3, -1},
        { 0, -1, -3, -3, -3, -1,  0},
        { 0,  0, -1, -1, -1,  0,  0}
    };
    std::vector<double> out(z.size());
    if (ny <= 1) {
        static constexpr double kMex1D[7] = {-1, -3, 7, 24, 7, -3, -1};
        for (int x = 0; x < nx; ++x) {
            if (!std::isfinite(z[static_cast<size_t>(x)])) { out[static_cast<size_t>(x)] = z[static_cast<size_t>(x)]; continue; }
            double acc = 0.0;
            for (int k = -3; k <= 3; ++k) {
                const int xx = (std::clamp)(x + k, 0, nx - 1);
                const double v = z[static_cast<size_t>(xx)];
                acc += kMex1D[k + 3] * (std::isfinite(v) ? v : z[static_cast<size_t>(x)]);
            }
            out[static_cast<size_t>(x)] = acc / 28.0;
        }
    } else {
        detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
            for (int y = y0; y < y1; ++y) {
                for (int x = 0; x < nx; ++x) {
                    const size_t idx = static_cast<size_t>(y) * nx + x;
                    if (!std::isfinite(z[idx])) { out[idx] = z[idx]; continue; }
                    double acc = 0.0;
                    for (int dyi = -3; dyi <= 3; ++dyi) {
                        const int yy = (std::clamp)(y + dyi, 0, ny - 1);
                        for (int dxi = -3; dxi <= 3; ++dxi) {
                            const int xx = (std::clamp)(x + dxi, 0, nx - 1);
                            const double v = z[static_cast<size_t>(yy) * nx + xx];
                            acc += kMex7x7[dyi + 3][dxi + 3] * (std::isfinite(v) ? v : z[idx]);
                        }
                    }
                    out[idx] = acc / 28.0;
                }
            }
        });
    }
    z.swap(out);
}

inline void op_spatial_mexican_hat_13x13(std::vector<double>& z, int nx, int ny) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    static constexpr int kMex13[13][13] = {
        { 0,  0,  0,  0,  0, -1, -1, -1,  0,  0,  0,  0,  0},
        { 0,  0,  0, -1, -1, -2, -2, -2, -1, -1,  0,  0,  0},
        { 0,  0, -2, -2, -3, -3, -4, -3, -3, -2, -2,  0,  0},
        { 0, -1, -2, -3, -3, -3, -2, -3, -3, -3, -2, -1,  0},
        { 0, -1, -3, -3, -1,  4,  6,  4, -1, -3, -3, -1,  0},
        {-1, -2, -3, -3,  4, 14, 19, 14,  4, -3, -3, -2, -1},
        {-1, -2, -4, -2,  6, 19, 24, 19,  6, -2, -4, -2, -1},
        {-1, -2, -3, -3,  4, 14, 19, 14,  4, -3, -3, -2, -1},
        { 0, -1, -3, -3, -1,  4,  6,  4, -1, -3, -3, -1,  0},
        { 0, -1, -2, -3, -3, -3, -2, -3, -3, -3, -2, -1,  0},
        { 0,  0, -2, -2, -3, -3, -4, -3, -3, -2, -2,  0,  0},
        { 0,  0,  0, -1, -1, -2, -2, -2, -1, -1,  0,  0,  0},
        { 0,  0,  0,  0,  0, -1, -1, -1,  0,  0,  0,  0,  0}
    };
    std::vector<double> out(z.size());
    if (ny <= 1) {
        for (int x = 0; x < nx; ++x) {
            if (!std::isfinite(z[static_cast<size_t>(x)])) { out[static_cast<size_t>(x)] = z[static_cast<size_t>(x)]; continue; }
            double acc = 0.0;
            for (int k = -6; k <= 6; ++k) {
                const int xx = (std::clamp)(x + k, 0, nx - 1);
                const double v = z[static_cast<size_t>(xx)];
                acc += kMex13[6][k + 6] * (std::isfinite(v) ? v : z[static_cast<size_t>(x)]);
            }
            out[static_cast<size_t>(x)] = acc / 74.0;
        }
    } else {
        detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
            for (int y = y0; y < y1; ++y) {
                for (int x = 0; x < nx; ++x) {
                    const size_t idx = static_cast<size_t>(y) * nx + x;
                    if (!std::isfinite(z[idx])) { out[idx] = z[idx]; continue; }
                    double acc = 0.0;
                    for (int dyi = -6; dyi <= 6; ++dyi) {
                        const int yy = (std::clamp)(y + dyi, 0, ny - 1);
                        for (int dxi = -6; dxi <= 6; ++dxi) {
                            const int xx = (std::clamp)(x + dxi, 0, nx - 1);
                            const double v = z[static_cast<size_t>(yy) * nx + xx];
                            acc += kMex13[dyi + 6][dxi + 6] * (std::isfinite(v) ? v : z[idx]);
                        }
                    }
                    out[idx] = acc / 212.0;
                }
            }
        });
    }
    z.swap(out);
}

inline void op_resample(StudiableGrid& g, double scale_factor) {
    if (g.nx < 2 || g.ny <= 0 || g.z_um.empty()) return;
    const double sf = (std::clamp)((scale_factor > 0.05) ? scale_factor : 0.5, 0.125, 4.0);
    const int old_nx = g.nx;
    const int old_ny = g.ny;
    const int new_nx = (std::clamp)(static_cast<int>(std::llround(old_nx * sf)), 8, 1024);
    const int new_ny = (old_ny <= 1)
        ? 1
        : (std::clamp)(static_cast<int>(std::llround(old_ny * sf)), 8, 1024);

    std::vector<double> out(static_cast<size_t>(new_nx) * new_ny);
    if (old_ny <= 1) {
        for (int x = 0; x < new_nx; ++x) {
            const double fx = (new_nx > 1)
                ? (static_cast<double>(x) * (old_nx - 1) / static_cast<double>(new_nx - 1))
                : 0.0;
            out[static_cast<size_t>(x)] = sample_bilinear(g.z_um, old_nx, 1, fx, 0.0);
        }
        g.dx_um = g.dx_um * (static_cast<double>(old_nx) / static_cast<double>(new_nx));
    } else {
        for (int y = 0; y < new_ny; ++y) {
            const double fy = (new_ny > 1)
                ? (static_cast<double>(y) * (old_ny - 1) / static_cast<double>(new_ny - 1))
                : 0.0;
            for (int x = 0; x < new_nx; ++x) {
                const double fx = (new_nx > 1)
                    ? (static_cast<double>(x) * (old_nx - 1) / static_cast<double>(new_nx - 1))
                    : 0.0;
                out[static_cast<size_t>(y) * new_nx + x] = sample_bilinear(g.z_um, old_nx, old_ny, fx, fy);
            }
        }
        g.dx_um = g.dx_um * (static_cast<double>(old_nx) / static_cast<double>(new_nx));
        g.dy_um = g.dy_um * (static_cast<double>(old_ny) / static_cast<double>(new_ny));
    }
    g.z_um.swap(out);
    g.nx = new_nx;
    g.ny = new_ny;
}

inline void op_extract_roi(StudiableGrid& g, double x0_pct, double y0_pct, double w_pct, double h_pct) {
    if (g.nx < 2 || g.ny <= 0 || g.z_um.empty()) return;
    const double wp = (w_pct > 0.0) ? (std::clamp)(w_pct, 1.0, 100.0) : 50.0;
    const double hp = (h_pct > 0.0) ? (std::clamp)(h_pct, 1.0, 100.0) : 50.0;
    const bool use_defaults = (w_pct <= 0.0 && h_pct <= 0.0 && x0_pct == 0.0 && y0_pct == 0.0);
    const double x0p = use_defaults ? 25.0 : (std::clamp)(x0_pct, 0.0, 99.0);
    const double y0p = use_defaults ? 25.0 : (std::clamp)(y0_pct, 0.0, 99.0);

    const int ix0 = (std::clamp)(static_cast<int>(std::floor((x0p / 100.0) * g.nx)), 0, g.nx - 2);
    const int span_x = (std::max)(2, static_cast<int>(std::llround((wp / 100.0) * g.nx)));
    const int ix1 = (std::clamp)(ix0 + span_x - 1, ix0 + 1, g.nx - 1);
    const int new_nx = ix1 - ix0 + 1;

    int iy0 = 0, iy1 = 0, new_ny = 1;
    if (g.ny > 1) {
        iy0 = (std::clamp)(static_cast<int>(std::floor((y0p / 100.0) * g.ny)), 0, g.ny - 2);
        const int span_y = (std::max)(2, static_cast<int>(std::llround((hp / 100.0) * g.ny)));
        iy1 = (std::clamp)(iy0 + span_y - 1, iy0 + 1, g.ny - 1);
        new_ny = iy1 - iy0 + 1;
    }

    std::vector<double> out(static_cast<size_t>(new_nx) * new_ny);
    for (int y = 0; y < new_ny; ++y) {
        for (int x = 0; x < new_nx; ++x) {
            out[static_cast<size_t>(y) * new_nx + x] =
                g.z_um[static_cast<size_t>(iy0 + y) * g.nx + (ix0 + x)];
        }
    }
    g.z_um.swap(out);
    g.nx = new_nx;
    g.ny = new_ny;
}

inline void op_morph_disk(std::vector<double>& z, int nx, int ny, int radius_px, bool is_closing) {
    if (nx < 3 || ny <= 0 || z.empty()) return;
    const int r = (std::clamp)(radius_px, 1, 8);
    const int ry = (ny <= 1) ? 0 : r;
    auto disk_pass = [&](const std::vector<double>& src, bool dilate) {
        std::vector<double> dst = src;
        detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
            for (int y = y0; y < y1; ++y) {
                for (int x = 0; x < nx; ++x) {
                    const size_t idx = static_cast<size_t>(y) * nx + x;
                    if (!std::isfinite(src[idx])) continue;
                    double best = src[idx];
                    for (int dyi = -ry; dyi <= ry; ++dyi) {
                        const int yy = (std::clamp)(y + dyi, 0, ny - 1);
                        for (int dxi = -r; dxi <= r; ++dxi) {
                            if (dxi * dxi + dyi * dyi > r * r) continue;
                            const int xx = (std::clamp)(x + dxi, 0, nx - 1);
                            const double nv = src[static_cast<size_t>(yy) * nx + xx];
                            if (std::isfinite(nv)) {
                                best = dilate ? (std::max)(best, nv) : (std::min)(best, nv);
                            }
                        }
                    }
                    dst[idx] = best;
                }
            }
        });
        return dst;
    };
    if (is_closing) {
        auto d = disk_pass(z, true);
        z = disk_pass(d, false);
    } else {
        auto e = disk_pass(z, false);
        z = disk_pass(e, true);
    }
}

inline void op_math_transform(std::vector<double>& z, int nx, int ny, double dx, double dy, int mode) {
    if (z.empty()) return;
    if (mode == 0) {
        op_math_sq(z);
    } else if (mode == 1) {
        op_math_diff(z, nx, ny, dx, dy);
    } else if (mode == 2) {
        double zmin = std::numeric_limits<double>::infinity();
        for (double v : z) if (std::isfinite(v) && v < zmin) zmin = v;
        if (!std::isfinite(zmin)) return;
        for (double& v : z) {
            if (std::isfinite(v)) v = std::log(1.0 + std::abs(v - zmin));
        }
    } else if (mode == 3) {
        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (double v : z) {
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
            }
        }
        if (!std::isfinite(zmin)) return;
        const double span = zmax - zmin;
        for (double& v : z) {
            if (std::isfinite(v)) v = (span > 1e-15) ? ((v - zmin) / span) : 0.0;
        }
    }
}

inline void op_bandpass_iso(
    std::vector<double>& z, int nx, int ny, double dx, double dy,
    CppRefDll& cpp_dll, double short_cutoff_um, double long_cutoff_um
) {
    if (nx < 4 || ny <= 0 || z.empty()) return;
    const double s_cut = (short_cutoff_um > 0.0) ? short_cutoff_um : 8.0;
    const double l_cut = (long_cutoff_um > s_cut) ? long_cutoff_um : (s_cut * 4.0);
    std::vector<double> w_short(z.size()), w_long(z.size());
    if (cpp_dll.fn_iso) {
        std::vector<double> r_tmp(z.size());
        cpp_dll.fn_iso(z.data(), w_short.data(), r_tmp.data(), nx, ny, dx, dy, s_cut);
        cpp_dll.fn_iso(z.data(), w_long.data(), r_tmp.data(), nx, ny, dx, dy, l_cut);
    } else {
        w_short = z;
        op_fft_lowpass(w_short, nx, ny, dx, dy, s_cut, false, 0.0);
        w_long = z;
        op_fft_lowpass(w_long, nx, ny, dx, dy, l_cut, false, 0.0);
    }
    for (size_t i = 0; i < z.size(); ++i) {
        if (std::isfinite(z[i]) && std::isfinite(w_short[i]) && std::isfinite(w_long[i])) {
            z[i] = w_short[i] - w_long[i];
        }
    }
}

inline WatershedFeatureStudy calc_watershed_features_iso25178(
    const std::vector<double>& z_in,
    int nx,
    int ny,
    double dx,
    double dy
) {
    WatershedFeatureStudy ws;
    if (nx < 4 || ny < 4 || z_in.size() < static_cast<size_t>(nx) * ny) return ws;

    const size_t N = static_cast<size_t>(nx) * static_cast<size_t>(ny);
    const double dx_s = (std::max)(dx, 1e-9);
    const double dy_s = (std::max)(dy, 1e-9);
    const double px_area = dx_s * dy_s;

    double mean = 0.0, zmin = 1e30, zmax = -1e30;
    size_t vc = 0;
    for (size_t i = 0; i < N; ++i) {
        if (std::isfinite(z_in[i])) {
            mean += z_in[i];
            if (z_in[i] < zmin) zmin = z_in[i];
            if (z_in[i] > zmax) zmax = z_in[i];
            ++vc;
        }
    }
    if (vc < 16) return ws;
    mean /= static_cast<double>(vc);
    const double sz = zmax - zmin;
    if (sz <= 1e-12) return ws;
    const double wolf_thr = 0.05 * sz;

    std::vector<double> z(N);
    for (size_t i = 0; i < N; ++i) z[i] = std::isfinite(z_in[i]) ? z_in[i] : mean;

    auto run_basins = [&](bool find_hills,
                          int& out_count,
                          double& out_mean_area,
                          double& out_mean_vol,
                          double& out_s5,
                          double& out_mean_curv) {
        const double sign = find_hills ? 1.0 : -1.0;
        const double tie_eps = sz * 1e-11;
        auto val = [&](size_t i) -> double {
            return sign * z[i] + static_cast<double>(i) * tie_eps;
        };

        std::vector<int> parent(N, -1);
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t idx = static_cast<size_t>(y) * nx + x;
                double best_v = val(idx);
                int best_p = static_cast<int>(idx);
                for (int dyi = -1; dyi <= 1; ++dyi) {
                    const int yy = y + dyi;
                    if (yy < 0 || yy >= ny) continue;
                    for (int dxi = -1; dxi <= 1; ++dxi) {
                        if (dxi == 0 && dyi == 0) continue;
                        const int xx = x + dxi;
                        if (xx < 0 || xx >= nx) continue;
                        const size_t nbi = static_cast<size_t>(yy) * nx + xx;
                        const double nv = val(nbi);
                        if (nv > best_v) {
                            best_v = nv;
                            best_p = static_cast<int>(nbi);
                        }
                    }
                }
                parent[idx] = best_p;
            }
        }

        // Compress paths to local extrema
        std::vector<int> label(N, -1);
        std::vector<int> roots;
        for (size_t i = 0; i < N; ++i) {
            if (parent[i] == static_cast<int>(i)) {
                label[i] = static_cast<int>(roots.size());
                roots.push_back(static_cast<int>(i));
            }
        }
        if (roots.empty()) return;

        for (size_t i = 0; i < N; ++i) {
            int cur = static_cast<int>(i);
            while (parent[static_cast<size_t>(cur)] != cur) {
                cur = parent[static_cast<size_t>(cur)];
            }
            const int root_lbl = label[static_cast<size_t>(cur)];
            int u = static_cast<int>(i);
            while (parent[static_cast<size_t>(u)] != u) {
                const int nxt = parent[static_cast<size_t>(u)];
                parent[static_cast<size_t>(u)] = cur;
                label[static_cast<size_t>(u)] = root_lbl;
                u = nxt;
            }
        }

        const int R = static_cast<int>(roots.size());
        struct Edge { int u, v; double h; };
        std::vector<Edge> edges;
        edges.reserve(N / 2);
        for (int y = 0; y < ny; ++y) {
            for (int x = 0; x < nx; ++x) {
                const size_t i = static_cast<size_t>(y) * nx + x;
                const int lu = label[i];
                if (x + 1 < nx) {
                    const size_t j = i + 1;
                    const int lv = label[j];
                    if (lu != lv) edges.push_back({lu, lv, (std::min)(sign * z[i], sign * z[j])});
                }
                if (y + 1 < ny) {
                    const size_t j = i + nx;
                    const int lv = label[j];
                    if (lu != lv) edges.push_back({lu, lv, (std::min)(sign * z[i], sign * z[j])});
                }
            }
        }
        std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) {
            return a.h > b.h;
        });

        // Wolf pruning DSU: merge subordinate extrema across highest saddle if prominence < 5% Sz
        std::vector<int> uf(static_cast<size_t>(R));
        std::vector<double> r_height(static_cast<size_t>(R));
        for (int r = 0; r < R; ++r) {
            uf[static_cast<size_t>(r)] = r;
            r_height[static_cast<size_t>(r)] = sign * z[static_cast<size_t>(roots[static_cast<size_t>(r)])];
        }
        auto find_uf = [&](int a) {
            while (uf[static_cast<size_t>(a)] != a) {
                uf[static_cast<size_t>(a)] = uf[static_cast<size_t>(uf[static_cast<size_t>(a)])];
                a = uf[static_cast<size_t>(a)];
            }
            return a;
        };

        for (const auto& e : edges) {
            int ru = find_uf(e.u);
            int rv = find_uf(e.v);
            if (ru == rv) continue;
            if (r_height[static_cast<size_t>(ru)] < r_height[static_cast<size_t>(rv)]) std::swap(ru, rv);
            if (r_height[static_cast<size_t>(rv)] - e.h < wolf_thr) {
                uf[static_cast<size_t>(rv)] = ru;
            }
        }

        std::vector<int> comp_id(static_cast<size_t>(R), -1);
        std::vector<int> surv_roots;
        for (int r = 0; r < R; ++r) {
            if (find_uf(r) == r) {
                comp_id[static_cast<size_t>(r)] = static_cast<int>(surv_roots.size());
                surv_roots.push_back(roots[static_cast<size_t>(r)]);
            }
        }
        const int S = static_cast<int>(surv_roots.size());
        out_count = S;
        if (S == 0) return;

        std::vector<size_t> area_px(static_cast<size_t>(S), 0);
        std::vector<double> base_h(static_cast<size_t>(S), 1e30);
        std::vector<double> sum_h(static_cast<size_t>(S), 0.0);
        for (size_t i = 0; i < N; ++i) {
            const int cid = comp_id[static_cast<size_t>(find_uf(label[i]))];
            const double hv = sign * z[i];
            ++area_px[static_cast<size_t>(cid)];
            sum_h[static_cast<size_t>(cid)] += hv;
            if (hv < base_h[static_cast<size_t>(cid)]) base_h[static_cast<size_t>(cid)] = hv;
        }

        double tot_area = 0.0, tot_vol = 0.0;
        std::vector<double> surv_heights;
        surv_heights.reserve(static_cast<size_t>(S));
        double curv_sum = 0.0;
        int curv_cnt = 0;
        for (int s = 0; s < S; ++s) {
            tot_area += static_cast<double>(area_px[static_cast<size_t>(s)]) * px_area;
            const double vol = (sum_h[static_cast<size_t>(s)] - static_cast<double>(area_px[static_cast<size_t>(s)]) * base_h[static_cast<size_t>(s)]) * px_area;
            tot_vol += (std::max)(0.0, vol);
            const size_t ri = static_cast<size_t>(surv_roots[static_cast<size_t>(s)]);
            surv_heights.push_back(sign * (z[ri] - mean));
            const int rx = static_cast<int>(ri % nx);
            const int ry = static_cast<int>(ri / nx);
            if (rx >= 1 && rx + 1 < nx && ry >= 1 && ry + 1 < ny) {
                const double zxx = (z[ri - 1] - 2.0 * z[ri] + z[ri + 1]) / (dx_s * dx_s);
                const double zyy = (z[ri - nx] - 2.0 * z[ri] + z[ri + nx]) / (dy_s * dy_s);
                curv_sum += (std::max)(0.0, -0.5 * sign * (zxx + zyy));
                ++curv_cnt;
            }
        }
        out_mean_area = tot_area / static_cast<double>(S);
        out_mean_vol = tot_vol / static_cast<double>(S);
        out_mean_curv = (curv_cnt > 0) ? (curv_sum / static_cast<double>(curv_cnt)) : 0.0;
        std::sort(surv_heights.begin(), surv_heights.end(), std::greater<double>());
        const int k5 = (std::min)(5, S);
        double s5_sum = 0.0;
        for (int k = 0; k < k5; ++k) s5_sum += (std::max)(0.0, surv_heights[static_cast<size_t>(k)]);
        out_s5 = s5_sum / static_cast<double>(k5);
    };

    double cur_d_dummy = 0.0;
    run_basins(true, ws.hill_count, ws.sha, ws.shv, ws.s5p, ws.spc);
    run_basins(false, ws.dale_count, ws.sda, ws.sdv, ws.s5v, cur_d_dummy);
    const double total_area_um2 = static_cast<double>(nx) * dx_s * static_cast<double>(ny) * dy_s;
    ws.spd = (total_area_um2 > 1e-12) ? (static_cast<double>(ws.hill_count) / total_area_um2) : 0.0;
    ws.spd_per_mm2 = ws.spd * 1e6;
    ws.s10z = ws.s5p + ws.s5v;
    ws.valid = (ws.hill_count > 0 && ws.dale_count > 0);
    return ws;
}

inline m11::stage22::ThicknessStudy ComputeThicknessStudy(
    const StudiableGrid& g,
    const m11::stage22::ThicknessConfig& cfg = m11::stage22::ThicknessConfig{}
) {
    return m11::stage22::ComputeThicknessStudy(
        g.z_um.data(), g.nx, g.ny, g.dx_um, g.dy_um, g.studiable_type, g.filepath, cfg);
}

// ============================================================================
// Full 41-Parameter Computation & Pipeline Execution
// ============================================================================

inline bool calc_all_41_params(
    const StudiableGrid& g,
    CppRefDll& cpp_dll,
    double out36[36],
    double out5[5],
    double out41[41],
    double* out_ms = nullptr
) {
    std::fill(out36, out36 + 36, 0.0);
    std::fill(out5, out5 + 5, 0.0);
    std::fill(out41, out41 + 41, 0.0);
    if (g.empty()) return false;

    auto t0 = std::chrono::high_resolution_clock::now();
    bool ok = false;
    if (cpp_dll.fn_params) {
        cpp_dll.fn_params(g.z_um.data(), g.nx, g.ny, g.dx_um, g.dy_um, out36);
        if (cpp_dll.fn_extra5) {
            cpp_dll.fn_extra5(g.z_um.data(), g.nx, g.ny, g.dx_um, g.dy_um, out5);
        }
        ok = true;
    } else {
        // Basic fallback stats if DLL not loaded
        std::vector<double> valid;
        valid.reserve(g.z_um.size());
        double mean = 0.0;
        for (double v : g.z_um) if (std::isfinite(v)) { valid.push_back(v); mean += v; }
        if (!valid.empty()) {
            mean /= static_cast<double>(valid.size());
            double sa = 0.0, sq = 0.0, sp = -1e30, sv = -1e30;
            for (double v : valid) {
                double d = v - mean;
                sa += std::abs(d);
                sq += d * d;
                if (d > sp) sp = d;
                if (-d > sv) sv = -d;
            }
            out36[0] = sa / static_cast<double>(valid.size());
            out36[1] = std::sqrt(sq / static_cast<double>(valid.size()));
            out36[3] = (std::max)(0.0, sp);
            out36[4] = (std::max)(0.0, sv);
            out36[2] = out36[3] + out36[4];
        }
        // Center-row 1D profile fallback params [Ra(21), Rq(22), Rz(23), Rp(24), Rv(25), Rt(26), Rdq(29)]
        if (g.nx >= 2 && g.ny >= 1) {
            const int mid_y = g.ny / 2;
            std::vector<double> prof;
            prof.reserve(static_cast<size_t>(g.nx));
            double pm = 0.0;
            for (int x = 0; x < g.nx; ++x) {
                const double v = g.z_um[static_cast<size_t>(mid_y) * g.nx + x];
                if (std::isfinite(v)) {
                    prof.push_back(v);
                    pm += v;
                }
            }
            if (prof.size() >= 2) {
                pm /= static_cast<double>(prof.size());
                double ra = 0.0, rq = 0.0, rp = -1e30, rv = -1e30, rdq_s = 0.0;
                for (double v : prof) {
                    const double d = v - pm;
                    ra += std::abs(d);
                    rq += d * d;
                    if (d > rp) rp = d;
                    if (-d > rv) rv = -d;
                }
                const double step_um = (g.dx_um > 1e-12) ? g.dx_um : 1.0;
                for (size_t i = 1; i < prof.size(); ++i) {
                    const double sl = (prof[i] - prof[i - 1]) / step_um;
                    rdq_s += sl * sl;
                }
                const double inv_n = 1.0 / static_cast<double>(prof.size());
                out36[21] = ra * inv_n;
                out36[22] = std::sqrt(rq * inv_n);
                out36[24] = (std::max)(0.0, rp);
                out36[25] = (std::max)(0.0, rv);
                out36[26] = out36[24] + out36[25];
                out36[29] = std::sqrt(rdq_s / static_cast<double>(prof.size() - 1));
                // 5-segment ISO 4287 Rz
                const size_t segs = (prof.size() >= 10) ? 5ULL : 1ULL;
                double rz_sum = 0.0;
                for (size_t s = 0; s < segs; ++s) {
                    const size_t a = (s * prof.size()) / segs;
                    const size_t b = ((s + 1) * prof.size()) / segs;
                    double smax = -1e30, smin = 1e30;
                    for (size_t i = a; i < b; ++i) {
                        if (prof[i] > smax) smax = prof[i];
                        if (prof[i] < smin) smin = prof[i];
                    }
                    rz_sum += (smax - smin);
                }
                out36[23] = rz_sum / static_cast<double>(segs);
            }
        }
    }

    for (int i = 0; i < 36; ++i) {
        if (!std::isfinite(out36[i])) out36[i] = 0.0;
        out41[i] = out36[i];
    }
    for (int k = 0; k < 5; ++k) {
        if (!std::isfinite(out5[k])) out5[k] = 0.0;
        out41[36 + k] = out5[k];
    }

    auto t1 = std::chrono::high_resolution_clock::now();
    if (out_ms) *out_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return ok;
}

inline void execute_pipeline(
    const StudiableGrid& base_grid,
    std::vector<OpRecord>& ops,
    CppRefDll& cpp_dll,
    const PipelineConfig& cfg,
    StudiableGrid& out_cur_grid,
    MetrologyResults& out_res
) {
    if (base_grid.empty()) return;
    out_cur_grid = base_grid;
    if (!out_cur_grid.has_raw_z_bounds) {
        double zmin = std::numeric_limits<double>::infinity();
        double zmax = -std::numeric_limits<double>::infinity();
        for (double v : base_grid.z_um) {
            if (std::isfinite(v)) {
                if (v < zmin) zmin = v;
                if (v > zmax) zmax = v;
            }
        }
        if (std::isfinite(zmin)) {
            out_cur_grid.raw_z_min_um = zmin;
            out_cur_grid.raw_z_max_um = zmax;
            out_cur_grid.raw_z_span_um = (std::max)(0.0, zmax - zmin);
            out_cur_grid.has_raw_z_bounds = true;
        }
    }
    int nx = out_cur_grid.nx;
    int ny = out_cur_grid.ny;
    double dx = out_cur_grid.dx_um;
    double dy = out_cur_grid.dy_um;
    std::vector<double> tmp(out_cur_grid.z_um.size());
    std::vector<double> last_w, last_r;

    for (auto& op : ops) {
        if (!op.enabled) {
            op.cpp_ms = 0.0;
            continue;
        }
        auto t0 = std::chrono::high_resolution_clock::now();
        double cut = (op.cutoff_um > 0.0) ? op.cutoff_um : cfg.iso_cutoff_um;

        if (op.op_id == "level_plane") {
            if (op.p1 > 0.5 || op.p2 > 0.5 || op.flag1 || !op.aux_z_um.empty()) {
                const double x0p = (op.aux_z_um.size() >= 4) ? op.aux_z_um[0] : 0.0;
                const double y0p = (op.aux_z_um.size() >= 4) ? op.aux_z_um[1] : 0.0;
                const double x1p = (op.aux_z_um.size() >= 4) ? op.aux_z_um[2] : 100.0;
                const double y1p = (op.aux_z_um.size() >= 4) ? op.aux_z_um[3] : 100.0;
                const double* p3 = (op.aux_z_um.size() >= 10) ? (op.aux_z_um.data() + 4) : nullptr;
                op_level_plane_ex(out_cur_grid.z_um, nx, ny, dx, dy,
                                  static_cast<int>(op.p1), static_cast<int>(op.p2),
                                  x0p, y0p, x1p, y1p, p3, !op.flag1);
            } else if (cpp_dll.fn_level) {
                double coeffs[3] = {0};
                cpp_dll.fn_level(out_cur_grid.z_um.data(), tmp.data(), nx, ny, dx, dy, coeffs);
                out_cur_grid.z_um.swap(tmp);
            } else {
                op_level_plane_fallback(out_cur_grid.z_um, nx, ny, dx, dy);
            }
        } else if (op.op_id == "level_mzpl") {
            const double x0p = (op.aux_z_um.size() >= 4) ? op.aux_z_um[0] : 0.0;
            const double y0p = (op.aux_z_um.size() >= 4) ? op.aux_z_um[1] : 0.0;
            const double x1p = (op.aux_z_um.size() >= 4) ? op.aux_z_um[2] : 100.0;
            const double y1p = (op.aux_z_um.size() >= 4) ? op.aux_z_um[3] : 100.0;
            op_level_plane_ex(out_cur_grid.z_um, nx, ny, dx, dy, 1, static_cast<int>(op.p2),
                              x0p, y0p, x1p, y1p, nullptr, !op.flag1);
        } else if (op.op_id == "level_3pt") {
            static constexpr double kDefaultPts3[6] = {15.0, 15.0, 85.0, 15.0, 50.0, 85.0};
            const double* p3 = (op.aux_z_um.size() >= 6) ? op.aux_z_um.data() : kDefaultPts3;
            op_level_plane_ex(out_cur_grid.z_um, nx, ny, dx, dy, 2, 0, 0.0, 0.0, 100.0, 100.0, p3, true);
        } else if (op.op_id == "level_tlspl") {
            const double dx_s = (std::max)(dx, 1e-12);
            const double dy_s = (std::max)(dy, 1e-12);
            double mx = 0.0, my = 0.0, mz = 0.0;
            size_t cnt = 0;
            for (int y = 0; y < ny; ++y) {
                for (int x = 0; x < nx; ++x) {
                    const double v = out_cur_grid.z_um[static_cast<size_t>(y) * nx + x];
                    if (std::isfinite(v)) {
                        mx += x * dx_s;
                        my += y * dy_s;
                        mz += v;
                        ++cnt;
                    }
                }
            }
            if (cnt >= 3) {
                mx /= static_cast<double>(cnt);
                my /= static_cast<double>(cnt);
                mz /= static_cast<double>(cnt);
                double C[3][3]{};
                for (int y = 0; y < ny; ++y) {
                    const double py = y * dy_s - my;
                    for (int x = 0; x < nx; ++x) {
                        const double v = out_cur_grid.z_um[static_cast<size_t>(y) * nx + x];
                        if (!std::isfinite(v)) continue;
                        const double p[3] = {x * dx_s - mx, py, v - mz};
                        for (int r = 0; r < 3; ++r)
                            for (int c = r; c < 3; ++c)
                                C[r][c] += p[r] * p[c];
                    }
                }
                C[1][0] = C[0][1]; C[2][0] = C[0][2]; C[2][1] = C[1][2];
                double V[3][3] = {{1,0,0},{0,1,0},{0,0,1}};
                for (int sw = 0; sw < 18; ++sw) {
                    int p = 0, q = 1;
                    double mx_off = std::abs(C[0][1]);
                    if (std::abs(C[0][2]) > mx_off) { mx_off = std::abs(C[0][2]); p = 0; q = 2; }
                    if (std::abs(C[1][2]) > mx_off) { mx_off = std::abs(C[1][2]); p = 1; q = 2; }
                    if (mx_off < 1e-18) break;
                    const double tau = (C[q][q] - C[p][p]) / (2.0 * C[p][q]);
                    const double t = (tau >= 0.0) ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                                                  : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
                    const double c = 1.0 / std::sqrt(1.0 + t * t);
                    const double s = t * c;
                    const double app = C[p][p], aqq = C[q][q], apq = C[p][q];
                    C[p][p] = c * c * app - 2.0 * s * c * apq + s * s * aqq;
                    C[q][q] = s * s * app + 2.0 * s * c * apq + c * c * aqq;
                    C[p][q] = C[q][p] = 0.0;
                    for (int k = 0; k < 3; ++k) {
                        if (k == p || k == q) continue;
                        const double ckp = C[k][p], ckq = C[k][q];
                        C[k][p] = C[p][k] = c * ckp - s * ckq;
                        C[k][q] = C[q][k] = s * ckp + c * ckq;
                    }
                    for (int k = 0; k < 3; ++k) {
                        const double vkp = V[k][p], vkq = V[k][q];
                        V[k][p] = c * vkp - s * vkq;
                        V[k][q] = s * vkp + c * vkq;
                    }
                }
                int min_col = 0;
                if (C[1][1] < C[min_col][min_col]) min_col = 1;
                if (C[2][2] < C[min_col][min_col]) min_col = 2;
                double nx_v = V[0][min_col], ny_v = V[1][min_col], nz_v = V[2][min_col];
                if (nz_v < 0.0) { nx_v = -nx_v; ny_v = -ny_v; nz_v = -nz_v; }
                if (nz_v > 1e-6) {
                    const double a = -nx_v / nz_v;
                    const double b = -ny_v / nz_v;
                    detail::parallel_for_rows(0, ny, nx, [&](int y0, int y1) {
                        for (int y = y0; y < y1; ++y) {
                            const double py = y * dy_s - my;
                            for (int x = 0; x < nx; ++x) {
                                const size_t idx = static_cast<size_t>(y) * nx + x;
                                if (std::isfinite(out_cur_grid.z_um[idx])) {
                                    out_cur_grid.z_um[idx] -= (mz + a * (x * dx_s - mx) + b * py);
                                }
                            }
                        }
                    });
                } else {
                    op_level_plane_fallback(out_cur_grid.z_um, nx, ny, dx, dy);
                }
            }
        } else if (op.op_id == "level_row") {
            op_level_row(out_cur_grid.z_um, nx, ny);
        } else if (op.op_id == "level_mean") {
            op_level_mean(out_cur_grid.z_um);
        } else if (op.op_id == "form_poly2") {
            if (cpp_dll.fn_poly2) {
                cpp_dll.fn_poly2(out_cur_grid.z_um.data(), tmp.data(), nx, ny, dx, dy);
                out_cur_grid.z_um.swap(tmp);
            } else {
                op_form_poly2_fallback(out_cur_grid.z_um, nx, ny);
            }
        } else if (op.op_id == "form_poly3") {
            op_form_poly3(out_cur_grid.z_um, nx, ny);
        } else if (op.op_id == "form_sphere") {
            op_form_analytical(out_cur_grid.z_um, nx, ny, dx, dy, 4);
        } else if (op.op_id == "form_cylinder") {
            op_form_analytical(out_cur_grid.z_um, nx, ny, dx, dy, 5);
        } else if (op.op_id == "form_cone") {
            op_form_analytical(out_cur_grid.z_um, nx, ny, dx, dy, 6);
        } else if (op.op_id == "form_asphere") {
            op_form_analytical(out_cur_grid.z_um, nx, ny, dx, dy, 7);
        } else if (op.op_id == "fill_nmp") {
            if (cpp_dll.fn_fill_nmp) {
                cpp_dll.fn_fill_nmp(out_cur_grid.z_um.data(), tmp.data(), nx, ny);
                out_cur_grid.z_um.swap(tmp);
            } else {
                op_fill_nmp_fallback(out_cur_grid.z_um, nx, ny);
            }
        } else if (op.op_id == "threshold") {
            double lo = (op.p1 > 0.0 || op.p2 > 0.0) ? op.p1 : 1.0;
            double hi = (op.p2 > 0.0) ? op.p2 : 99.0;
            int set_nmp = (op.p1 > 0.0 || op.p2 > 0.0) ? (op.flag1 ? 1 : 0) : 1;
            if (cpp_dll.fn_thresh) {
                cpp_dll.fn_thresh(out_cur_grid.z_um.data(), tmp.data(), nx, ny, lo, hi, set_nmp ? 0 : 1);
                out_cur_grid.z_um.swap(tmp);
            } else {
                op_threshold_fallback(out_cur_grid.z_um, lo, hi, set_nmp != 0);
            }
        } else if (op.op_id == "outliers_remove") {
            const double sk = (op.p1 > 0.0) ? op.p1 : 2.5;
            const double sl = (op.p2 > 0.0) ? op.p2 : 75.0;
            const bool fnmp = (op.p3 >= 0.5) ? op.flag1 : true;
            op_outliers_remove_ex(out_cur_grid.z_um, nx, ny, sk, sl, dx, dy, fnmp);
        } else if (op.op_id == "remove_outliers") {
            const double sk = (op.p1 > 0.0) ? op.p1 : 3.0;
            const double sl = (op.p2 > 0.0) ? op.p2 : 75.0;
            const bool fnmp = (op.p3 >= 0.5) ? op.flag1 : true;
            op_outliers_remove_ex(out_cur_grid.z_um, nx, ny, sk, sl, dx, dy, fnmp);
        } else if (op.op_id == "spatial_gaussian" || op.op_id == "spatial_gaussian_3x3") {
            if (cpp_dll.fn_spatial) {
                cpp_dll.fn_spatial(out_cur_grid.z_um.data(), tmp.data(), nx, ny, 0, 1);
                out_cur_grid.z_um.swap(tmp);
            } else {
                op_spatial_gaussian_3x3_fallback(out_cur_grid.z_um, nx, ny);
            }
        } else if (op.op_id == "spatial_gaussian_5x5") {
            op_spatial_gaussian_5x5(out_cur_grid.z_um, nx, ny);
        } else if (op.op_id == "spatial_median") {
            if (cpp_dll.fn_spatial) {
                cpp_dll.fn_spatial(out_cur_grid.z_um.data(), tmp.data(), nx, ny, 1, 1);
                out_cur_grid.z_um.swap(tmp);
            } else {
                op_spatial_median_fallback(out_cur_grid.z_um, nx, ny);
            }
        } else if (op.op_id == "spatial_mexican_hat") {
            if (cpp_dll.fn_spatial) {
                cpp_dll.fn_spatial(out_cur_grid.z_um.data(), tmp.data(), nx, ny, 2, 1);
                out_cur_grid.z_um.swap(tmp);
            } else {
                op_spatial_mexican_hat_7x7_fallback(out_cur_grid.z_um, nx, ny);
            }
        } else if (op.op_id == "spatial_mexican_hat_13") {
            op_spatial_mexican_hat_13x13(out_cur_grid.z_um, nx, ny);
        } else if (op.op_id == "spatial_custom_kernel") {
            if (op.aux_nx >= 1 && op.aux_ny >= 1 &&
                op.aux_z_um.size() >= static_cast<size_t>(op.aux_nx) * static_cast<size_t>(op.aux_ny)) {
                op_spatial_custom_kernel(out_cur_grid.z_um, nx, ny,
                                         op.aux_z_um.data(), op.aux_nx, op.aux_ny,
                                         (std::abs(op.p1) > 1e-12) ? op.p1 : 1.0);
            }
        } else if (op.op_id == "fft_spectrum_filter") {
            op_fft_spectrum_filter(out_cur_grid.z_um, nx, ny, dx, dy,
                                   static_cast<int>(op.p1), cut, op.p2, op.p3, op.aux_p1);
        } else if (op.op_id == "iso_gaussian_r" || op.op_id == "iso_gaussian_w") {
            last_w.resize(out_cur_grid.z_um.size());
            last_r.resize(out_cur_grid.z_um.size());
            if (cpp_dll.fn_iso) {
                cpp_dll.fn_iso(out_cur_grid.z_um.data(), last_w.data(), last_r.data(), nx, ny, dx, dy, cut);
            } else {
                last_w = out_cur_grid.z_um;
                op_fft_lowpass(last_w, nx, ny, dx, dy, cut, false, 0.0);
                for (size_t i = 0; i < out_cur_grid.z_um.size(); ++i) {
                    last_r[i] = std::isfinite(out_cur_grid.z_um[i])
                        ? (out_cur_grid.z_um[i] - last_w[i])
                        : out_cur_grid.z_um[i];
                }
            }
            out_cur_grid.z_um = (op.op_id == "iso_gaussian_w") ? last_w : last_r;
        } else if (op.op_id == "iso_robust_gaussian_r" || op.op_id == "iso_robust_gaussian_w") {
            op_iso_robust_gaussian(out_cur_grid.z_um, last_w, last_r, nx, ny, dx, dy, cut);
            out_cur_grid.z_um = (op.op_id == "iso_robust_gaussian_w") ? last_w : last_r;
        } else if (op.op_id == "iso_spline_r" || op.op_id == "iso_spline_w") {
            op_iso_cubic_spline(out_cur_grid.z_um, last_w, last_r, nx, ny, dx, dy, cut);
            out_cur_grid.z_um = (op.op_id == "iso_spline_w") ? last_w : last_r;
        } else if (op.op_id == "fft_lowpass") {
            op_fft_lowpass(out_cur_grid.z_um, nx, ny, dx, dy, cut, false, 0.0);
        } else if (op.op_id == "bandpass") {
            double hi_cut = (op.p1 > cut) ? op.p1 : (cut * 4.0);
            op_fft_lowpass(out_cur_grid.z_um, nx, ny, dx, dy, cut, true, hi_cut);
        } else if (op.op_id == "bandpass_iso") {
            op_bandpass_iso(out_cur_grid.z_um, nx, ny, dx, dy, cpp_dll, op.p1, op.p2);
        } else if (op.op_id == "morph_filter") {
            op_morph_filter(out_cur_grid.z_um, nx, ny, (std::max)(1, static_cast<int>(op.p1)));
        } else if (op.op_id == "morph_open") {
            const int r = (op.p1 > 0.0) ? static_cast<int>(std::llround(op.p1)) : 2;
            op_morph_disk(out_cur_grid.z_um, nx, ny, r, false);
        } else if (op.op_id == "morph_close") {
            const int r = (op.p1 > 0.0) ? static_cast<int>(std::llround(op.p1)) : 2;
            op_morph_disk(out_cur_grid.z_um, nx, ny, r, true);
        } else if (op.op_id == "tip_deconv") {
            op_tip_deconv(
                out_cur_grid.z_um, nx, ny, dx, dy,
                op.p1 > 0.0 ? op.p1 : 2.0,
                op.p2 > 0.0 ? op.p2 : 35.0,
                op.flag1
            );
        } else if (op.op_id == "invert_z") {
            op_invert_z(out_cur_grid.z_um);
        } else if (op.op_id == "z_scale_offset") {
            double sc = (op.p1 != 0.0) ? op.p1 : 1.0;
            op_z_scale_offset(out_cur_grid.z_um, sc, op.p2, op.flag1);
        } else if (op.op_id == "rotate_90" || op.op_id == "rot90") {
            op_rotate_90(out_cur_grid);
            nx = out_cur_grid.nx; ny = out_cur_grid.ny;
            dx = out_cur_grid.dx_um; dy = out_cur_grid.dy_um;
            tmp.resize(out_cur_grid.z_um.size());
            last_w.clear(); last_r.clear();
        } else if (op.op_id == "rot270" || op.op_id == "rotate_ccw90") {
            op_rotate_ccw90(out_cur_grid);
            nx = out_cur_grid.nx; ny = out_cur_grid.ny;
            dx = out_cur_grid.dx_um; dy = out_cur_grid.dy_um;
            tmp.resize(out_cur_grid.z_um.size());
            last_w.clear(); last_r.clear();
        } else if (op.op_id == "flip_x") {
            op_flip_x(out_cur_grid);
        } else if (op.op_id == "flip_y") {
            op_flip_y(out_cur_grid);
        } else if (op.op_id == "resample_half") {
            op_resample_half(out_cur_grid);
            nx = out_cur_grid.nx; ny = out_cur_grid.ny;
            dx = out_cur_grid.dx_um; dy = out_cur_grid.dy_um;
            tmp.resize(out_cur_grid.z_um.size());
            last_w.clear(); last_r.clear();
        } else if (op.op_id == "resample") {
            op_resample(out_cur_grid, op.p1);
            nx = out_cur_grid.nx; ny = out_cur_grid.ny;
            dx = out_cur_grid.dx_um; dy = out_cur_grid.dy_um;
            tmp.resize(out_cur_grid.z_um.size());
            last_w.clear(); last_r.clear();
        } else if (op.op_id == "extract_roi") {
            op_extract_roi(out_cur_grid, op.p1, op.p2, op.p3, op.cutoff_um);
            nx = out_cur_grid.nx; ny = out_cur_grid.ny;
            dx = out_cur_grid.dx_um; dy = out_cur_grid.dy_um;
            tmp.resize(out_cur_grid.z_um.size());
            last_w.clear(); last_r.clear();
        } else if (op.op_id == "math_sq") {
            op_math_sq(out_cur_grid.z_um);
        } else if (op.op_id == "math_diff") {
            op_math_diff(out_cur_grid.z_um, nx, ny, dx, dy);
        } else if (op.op_id == "math_transform") {
            op_math_transform(out_cur_grid.z_um, nx, ny, dx, dy, static_cast<int>(std::llround(op.p1)));
        } else if (op.op_id == "stitch_surface") {
            if (op.aux_nx > 0 && op.aux_ny > 0 &&
                op.aux_z_um.size() == static_cast<size_t>(op.aux_nx) * static_cast<size_t>(op.aux_ny)) {
                out_cur_grid.nx = op.aux_nx;
                out_cur_grid.ny = op.aux_ny;
                out_cur_grid.dx_um = (std::max)(op.aux_dx_um, 1e-9);
                out_cur_grid.dy_um = (std::max)(op.aux_dy_um, 1e-9);
                out_cur_grid.z_um = op.aux_z_um;
                out_cur_grid.name = op.aux_name.empty() ? L"Stitched Panorama" : op.aux_name;
                out_cur_grid.studiable_type = (out_cur_grid.ny <= 1) ? 1 : 2;
                out_cur_grid.type_label = (out_cur_grid.ny <= 1) ? L"Profile (2D)" : L"Surface (3D)";
                double zmin = std::numeric_limits<double>::infinity();
                double zmax = -std::numeric_limits<double>::infinity();
                for (double v : out_cur_grid.z_um) {
                    if (std::isfinite(v)) {
                        if (v < zmin) zmin = v;
                        if (v > zmax) zmax = v;
                    }
                }
                if (std::isfinite(zmin)) {
                    out_cur_grid.raw_z_min_um = zmin;
                    out_cur_grid.raw_z_max_um = zmax;
                    out_cur_grid.raw_z_span_um = (std::max)(0.0, zmax - zmin);
                    out_cur_grid.has_raw_z_bounds = true;
                }
                nx = out_cur_grid.nx; ny = out_cur_grid.ny;
                dx = out_cur_grid.dx_um; dy = out_cur_grid.dy_um;
                tmp.resize(out_cur_grid.z_um.size());
                last_w.clear(); last_r.clear();
            }
        } else if (op.op_id == "surface_subtract") {
            if (op.aux_nx > 0 && op.aux_ny > 0 &&
                op.aux_z_um.size() == static_cast<size_t>(op.aux_nx) * static_cast<size_t>(op.aux_ny)) {
                const double bias = op.p1;
                const bool same_dim = (op.aux_nx == nx && op.aux_ny == ny);
                double zmin = std::numeric_limits<double>::infinity();
                double zmax = -std::numeric_limits<double>::infinity();
                for (int y = 0; y < ny; ++y) {
                    const double fy = (ny > 1 && op.aux_ny > 1)
                        ? (static_cast<double>(y) * (op.aux_ny - 1) / static_cast<double>(ny - 1))
                        : 0.0;
                    for (int x = 0; x < nx; ++x) {
                        const size_t idx = static_cast<size_t>(y) * nx + x;
                        const double za = out_cur_grid.z_um[idx];
                        double zb = std::numeric_limits<double>::quiet_NaN();
                        if (same_dim) {
                            zb = op.aux_z_um[idx];
                        } else {
                            const double fx = (nx > 1 && op.aux_nx > 1)
                                ? (static_cast<double>(x) * (op.aux_nx - 1) / static_cast<double>(nx - 1))
                                : 0.0;
                            zb = sample_bilinear(op.aux_z_um, op.aux_nx, op.aux_ny, fx, fy);
                        }
                        if (std::isfinite(za) && std::isfinite(zb)) {
                            const double dz = za - (zb + bias);
                            out_cur_grid.z_um[idx] = dz;
                            if (dz < zmin) zmin = dz;
                            if (dz > zmax) zmax = dz;
                        } else {
                            out_cur_grid.z_um[idx] = std::numeric_limits<double>::quiet_NaN();
                        }
                    }
                }
                out_cur_grid.name = L"\u0394Z (A - B)";
                if (std::isfinite(zmin)) {
                    out_cur_grid.raw_z_min_um = zmin;
                    out_cur_grid.raw_z_max_um = zmax;
                    out_cur_grid.raw_z_span_um = (std::max)(0.0, zmax - zmin);
                    out_cur_grid.has_raw_z_bounds = true;
                }
                last_w.clear(); last_r.clear();
            }
        } else if (op.op_id == "edit_mask") {
            if (op.aux_nx > 0 && op.aux_ny > 0 &&
                op.aux_z_um.size() == static_cast<size_t>(op.aux_nx) * static_cast<size_t>(op.aux_ny)) {
                const bool same_dim = (op.aux_nx == nx && op.aux_ny == ny);
                double zmin = std::numeric_limits<double>::infinity();
                double zmax = -std::numeric_limits<double>::infinity();
                for (int y = 0; y < ny; ++y) {
                    const int ay = same_dim ? y : ((ny > 1 && op.aux_ny > 1)
                        ? (std::clamp)(static_cast<int>(std::llround(
                              static_cast<double>(y) * (op.aux_ny - 1) / static_cast<double>(ny - 1))),
                              0, op.aux_ny - 1)
                        : 0);
                    for (int x = 0; x < nx; ++x) {
                        const size_t idx = static_cast<size_t>(y) * nx + x;
                        const int ax = same_dim ? x : ((nx > 1 && op.aux_nx > 1)
                            ? (std::clamp)(static_cast<int>(std::llround(
                                  static_cast<double>(x) * (op.aux_nx - 1) / static_cast<double>(nx - 1))),
                                  0, op.aux_nx - 1)
                            : 0);
                        const double mv = op.aux_z_um[static_cast<size_t>(ay) * op.aux_nx + ax];
                        if (!std::isfinite(mv) || mv <= 0.5) {
                            out_cur_grid.z_um[idx] = std::numeric_limits<double>::quiet_NaN();
                        } else if (std::isfinite(out_cur_grid.z_um[idx])) {
                            const double zv = out_cur_grid.z_um[idx];
                            if (zv < zmin) zmin = zv;
                            if (zv > zmax) zmax = zv;
                        }
                    }
                }
                if (std::isfinite(zmin)) {
                    out_cur_grid.raw_z_min_um = zmin;
                    out_cur_grid.raw_z_max_um = zmax;
                    out_cur_grid.raw_z_span_um = (std::max)(0.0, zmax - zmin);
                    out_cur_grid.has_raw_z_bounds = true;
                } else {
                    out_cur_grid.raw_z_min_um = 0.0;
                    out_cur_grid.raw_z_max_um = 0.0;
                    out_cur_grid.raw_z_span_um = 0.0;
                }
                last_w.clear(); last_r.clear();
            }
        }
        auto t1 = std::chrono::high_resolution_clock::now();
        op.cpp_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    }

    if (last_w.empty() && cpp_dll.fn_iso) {
        out_res.waviness_grid.resize(out_cur_grid.z_um.size());
        out_res.roughness_grid.resize(out_cur_grid.z_um.size());
        cpp_dll.fn_iso(out_cur_grid.z_um.data(), out_res.waviness_grid.data(), out_res.roughness_grid.data(),
                       nx, ny, dx, dy, cfg.iso_cutoff_um);
    } else if (!last_w.empty()) {
        out_res.waviness_grid = std::move(last_w);
        out_res.roughness_grid = std::move(last_r);
    } else {
        out_res.waviness_grid = out_cur_grid.z_um;
        op_fft_lowpass(out_res.waviness_grid, nx, ny, dx, dy, cfg.iso_cutoff_um, false, 0.0);
        out_res.roughness_grid.resize(out_cur_grid.z_um.size());
        for (size_t i = 0; i < out_cur_grid.z_um.size(); ++i) {
            out_res.roughness_grid[i] = (std::isfinite(out_cur_grid.z_um[i]) && std::isfinite(out_res.waviness_grid[i]))
                ? (out_cur_grid.z_um[i] - out_res.waviness_grid[i])
                : std::numeric_limits<double>::quiet_NaN();
        }
    }

    if (out_cur_grid.nx == 1 && out_cur_grid.ny > 1) {
        StudiableGrid p1d = out_cur_grid;
        std::swap(p1d.nx, p1d.ny);
        std::swap(p1d.dx_um, p1d.dy_um);
        out_res.has_params = calc_all_41_params(
            p1d, cpp_dll, out_res.params36, out_res.extra5, out_res.all41, &out_res.param_ms
        );
    } else {
        out_res.has_params = calc_all_41_params(
            out_cur_grid, cpp_dll, out_res.params36, out_res.extra5, out_res.all41, &out_res.param_ms
        );
    }

    out_res.prof_study = extract_profile_and_step(
        out_cur_grid.z_um, out_res.waviness_grid, out_res.roughness_grid,
        nx, ny, dx, dy, cfg.cut_x0, cfg.cut_y0, cfg.cut_x1, cfg.cut_y1, cfg.step_x1, cfg.step_x2,
        cfg.cartesian_y_up
    );
    out_res.motif_study = m11::motif::ComputeIso12085Motif(
        out_res.prof_study.x_um, out_res.prof_study.primary,
        cfg.motif_a_um, cfg.motif_b_um
    );
    out_res.abbott_study = calc_abbott_curve(out_cur_grid.z_um);
    if (std::abs(cfg.vol_smr1_pct - 10.0) > 1e-4 || std::abs(cfg.vol_smr2_pct - 80.0) > 1e-4) {
        double vmp = 0.0, vmc = 0.0, vvc = 0.0, vvv = 0.0;
        if (calc_volume_by_smr(out_res.abbott_study, cfg.vol_smr1_pct, cfg.vol_smr2_pct, vmp, vmc, vvc, vvv)) {
            out_res.params36[17] = out_res.all41[17] = vmp;
            out_res.params36[18] = out_res.all41[18] = vmc;
            out_res.params36[19] = out_res.all41[19] = vvc;
            out_res.params36[20] = out_res.all41[20] = vvv;
        }
    }
    out_res.psd_study = calc_psd_fft(out_cur_grid.z_um, nx, ny, dx);
    out_res.part_study = calc_particles(out_cur_grid.z_um, nx, ny, dx, dy, cfg.particle_thresh_pct, cfg.pore_mode, cfg.particle_min_area_um2);
    out_res.slope_study = calc_slope_study(out_cur_grid.z_um, nx, ny, dx, dy);
    out_res.isotropy_study = calc_isotropy_study(out_cur_grid.z_um, nx, ny, dx, dy, out_res.extra5);
    out_res.scale_study = calc_scale_sens_study(out_cur_grid.z_um, nx, ny, dx, dy);
    out_res.height_hist_study = calc_height_hist_study(out_cur_grid.z_um);
    calc_acf_2d_fft(out_cur_grid, out_res.acf_study);
    calc_waterfall_study(out_cur_grid, cfg, out_res.waterfall_study);
    calc_lead_twist_study(out_cur_grid, out_res.lead_twist_study);
    out_res.cd_trench_study = m11::cdtrench::ComputeCdTrenchStudy(
        out_cur_grid.z_um.data(), nx, ny, dx, dy, cfg.cd_params);
    out_res.shell_cad_study = m11::shellcad::ComputeShellCadCompare(
        out_cur_grid.z_um.data(), nx, ny, dx, dy, cfg.shell_cad_params);
    if (!out_cur_grid.is_profile() && nx >= 12 && ny >= 12) {
        out_res.fiber_study = m11::spip::AnalyzeFibers(
            out_cur_grid.z_um.data(), nx, ny, dx, dy, cfg.fiber_cfg);
    }
    if (!out_cur_grid.is_profile() && nx >= 4 && ny >= 4) {
        out_res.watershed_study = calc_watershed_features_iso25178(
            out_cur_grid.z_um, nx, ny, dx, dy);
    }
    if (nx >= 4) {
        out_res.thickness_study = ComputeThicknessStudy(out_cur_grid, cfg.thickness_cfg);
    }
    if (out_cur_grid.studiable_type == 26 || out_cur_grid.studiable_type == 37 || !cfg.force_vol_cfg.source_path.empty()) {
        auto fv_cfg = cfg.force_vol_cfg;
        if (fv_cfg.source_path.empty()) fv_cfg.source_path = out_cur_grid.filepath;
        out_res.force_vol_study = m11::stage22::LoadAndAnalyzeForceVolume(L"", fv_cfg);
    }
    if (out_cur_grid.studiable_type == 40 || !cfg.tomo_cfg.source_path.empty()) {
        auto tc_cfg = cfg.tomo_cfg;
        if (tc_cfg.source_path.empty()) tc_cfg.source_path = out_cur_grid.filepath;
        out_res.tomo_study = m11::stage22::LoadAndSliceTomographyCube(L"", tc_cfg);
    }
    {
        std::wstring fc_path = cfg.afm_force_cfg.source_path;
        if (fc_path.empty() &&
            (out_cur_grid.studiable_type == 14 || out_cur_grid.studiable_type == 15 ||
             out_cur_grid.studiable_type == 35 || out_cur_grid.studiable_type == 36 ||
             out_cur_grid.type_label == L"Force Curve (1D)")) {
            fc_path = out_cur_grid.filepath;
        }
        if (!fc_path.empty()) {
            m11::spip::ForceCurveData fc_data;
            if (m11::spip::LoadForceCurveFile(fc_path, cfg.afm_force_cfg, fc_data)) {
                out_res.afm_force_study = m11::spip::AnalyzeForceCurve(fc_data, cfg.afm_force_cfg);
            }
        }
    }
}

// ============================================================================
// Result Expression Evaluator & SmartFlow XML Builder
// ============================================================================

namespace detail {

inline bool iequals_ascii(const std::wstring& a, const std::wstring& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::towlower(a[i]) != std::towlower(b[i])) return false;
    }
    return true;
}

class ExprParser {
public:
    ExprParser(const std::wstring& s, const double* all41, const std::vector<CustomUserVar>& uvars)
        : s_(s), all41_(all41), uvars_(uvars) {}

    bool parse(double& outVal, std::wstring& outErr) {
        skip_ws();
        if (pos_ >= s_.size()) {
            outErr = L"表达式不能为空";
            return false;
        }
        double v = parse_expr();
        if (failed_) {
            outErr = err_;
            return false;
        }
        skip_ws();
        if (pos_ < s_.size()) {
            outErr = L"表达式末尾存在未识别字符: " + s_.substr(pos_, 12);
            return false;
        }
        if (!std::isfinite(v)) {
            outErr = L"计算结果无效 (NaN 或 Inf)";
            return false;
        }
        outVal = v;
        return true;
    }

private:
    const std::wstring& s_;
    const double* all41_;
    const std::vector<CustomUserVar>& uvars_;
    size_t pos_ = 0;
    bool failed_ = false;
    std::wstring err_;

    void fail(const std::wstring& msg) {
        if (!failed_) {
            failed_ = true;
            err_ = msg;
        }
    }

    void skip_ws() {
        while (pos_ < s_.size() && std::iswspace(s_[pos_])) ++pos_;
    }

    bool match(wchar_t ch) {
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == ch) {
            ++pos_;
            return true;
        }
        return false;
    }

    double parse_expr() {
        double v = parse_term();
        while (!failed_) {
            skip_ws();
            if (pos_ < s_.size() && (s_[pos_] == L'+' || s_[pos_] == L'-')) {
                wchar_t op = s_[pos_++];
                double r = parse_term();
                if (failed_) return 0.0;
                v = (op == L'+') ? (v + r) : (v - r);
            } else {
                break;
            }
        }
        return v;
    }

    double parse_term() {
        double v = parse_unary();
        while (!failed_) {
            skip_ws();
            if (pos_ < s_.size() && (s_[pos_] == L'*' || s_[pos_] == L'/')) {
                wchar_t op = s_[pos_++];
                double r = parse_unary();
                if (failed_) return 0.0;
                if (op == L'*') {
                    v *= r;
                } else {
                    if (std::abs(r) < 1e-15) {
                        fail(L"发生除以零错误");
                        return 0.0;
                    }
                    v /= r;
                }
            } else {
                break;
            }
        }
        return v;
    }

    double parse_unary() {
        skip_ws();
        if (pos_ < s_.size() && (s_[pos_] == L'+' || s_[pos_] == L'-')) {
            wchar_t op = s_[pos_++];
            double v = parse_unary();
            return (op == L'-') ? -v : v;
        }
        return parse_power();
    }

    double parse_power() {
        double base = parse_primary();
        if (failed_) return 0.0;
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == L'^') {
            ++pos_;
            double expv = parse_unary();
            if (failed_) return 0.0;
            double r = std::pow(base, expv);
            if (!std::isfinite(r)) {
                fail(L"幂运算结果超出有效范围");
                return 0.0;
            }
            return r;
        }
        return base;
    }

    bool lookup_symbol(const std::wstring& ident, double& val) const {
        if (all41_) {
            for (int i = 0; i < kParamCount; ++i) {
                const ParamMeta& pm = get_param_meta(i);
                if (iequals_ascii(ident, pm.symbol)) {
                    val = all41_[i];
                    return true;
                }
            }
        }
        for (const auto& uv : uvars_) {
            if (!uv.name.empty() && iequals_ascii(ident, uv.name)) {
                val = uv.value;
                return true;
            }
        }
        if (iequals_ascii(ident, L"pi")) { val = kPi; return true; }
        if (iequals_ascii(ident, L"e")) { val = 2.71828182845904523536; return true; }
        return false;
    }

    double parse_primary() {
        skip_ws();
        if (pos_ >= s_.size()) {
            fail(L"表达式不完整，缺少操作数");
            return 0.0;
        }
        if (s_[pos_] == L'(') {
            ++pos_;
            double v = parse_expr();
            if (failed_) return 0.0;
            if (!match(L')')) {
                fail(L"括号不匹配，缺少 ')'");
                return 0.0;
            }
            return v;
        }
        if (std::iswdigit(s_[pos_]) || s_[pos_] == L'.') {
            const wchar_t* start = s_.c_str() + pos_;
            wchar_t* endp = nullptr;
            double v = std::wcstod(start, &endp);
            if (endp == start) {
                fail(L"无效的数字格式");
                return 0.0;
            }
            pos_ += static_cast<size_t>(endp - start);
            if (!std::isfinite(v)) {
                fail(L"数值常量超出有效范围");
                return 0.0;
            }
            return v;
        }
        if (std::iswalpha(s_[pos_]) || s_[pos_] == L'_') {
            size_t start = pos_;
            while (pos_ < s_.size() && (std::iswalnum(s_[pos_]) || s_[pos_] == L'_')) ++pos_;
            std::wstring ident = s_.substr(start, pos_ - start);
            skip_ws();
            if (pos_ < s_.size() && s_[pos_] == L'(') {
                ++pos_;
                std::vector<double> args;
                skip_ws();
                if (pos_ < s_.size() && s_[pos_] == L')') {
                    fail(L"函数调用缺少参数: " + ident);
                    return 0.0;
                }
                while (!failed_) {
                    args.push_back(parse_expr());
                    if (failed_) return 0.0;
                    if (match(L',')) continue;
                    if (match(L')')) break;
                    fail(L"函数参数分隔符错误，应为 ',' 或 ')'");
                    return 0.0;
                }
                auto check_1 = [&]() -> bool {
                    if (args.size() != 1) { fail(L"函数 " + ident + L" 需要 1 个参数"); return false; }
                    return true;
                };
                auto check_2 = [&]() -> bool {
                    if (args.size() != 2) { fail(L"函数 " + ident + L" 需要 2 个参数"); return false; }
                    return true;
                };
                if (iequals_ascii(ident, L"sqrt")) {
                    if (!check_1()) return 0.0;
                    if (args[0] < 0.0) { fail(L"sqrt 参数不能为负数"); return 0.0; }
                    return std::sqrt(args[0]);
                }
                if (iequals_ascii(ident, L"abs")) {
                    if (!check_1()) return 0.0;
                    return std::abs(args[0]);
                }
                if (iequals_ascii(ident, L"log") || iequals_ascii(ident, L"ln")) {
                    if (!check_1()) return 0.0;
                    if (args[0] <= 0.0) { fail(L"log 参数必须大于 0"); return 0.0; }
                    return std::log(args[0]);
                }
                if (iequals_ascii(ident, L"log10")) {
                    if (!check_1()) return 0.0;
                    if (args[0] <= 0.0) { fail(L"log10 参数必须大于 0"); return 0.0; }
                    return std::log10(args[0]);
                }
                if (iequals_ascii(ident, L"exp")) {
                    if (!check_1()) return 0.0;
                    double r = std::exp(args[0]);
                    if (!std::isfinite(r)) { fail(L"exp 运算溢出"); return 0.0; }
                    return r;
                }
                if (iequals_ascii(ident, L"sin")) {
                    if (!check_1()) return 0.0;
                    return std::sin(args[0]);
                }
                if (iequals_ascii(ident, L"cos")) {
                    if (!check_1()) return 0.0;
                    return std::cos(args[0]);
                }
                if (iequals_ascii(ident, L"min")) {
                    if (!check_2()) return 0.0;
                    return (std::min)(args[0], args[1]);
                }
                if (iequals_ascii(ident, L"max")) {
                    if (!check_2()) return 0.0;
                    return (std::max)(args[0], args[1]);
                }
                fail(L"不支持的函数名称: " + ident);
                return 0.0;
            }
            double val = 0.0;
            if (!lookup_symbol(ident, val)) {
                fail(L"未知参数或变量符号: " + ident);
                return 0.0;
            }
            if (!std::isfinite(val)) {
                fail(L"变量值无效 (NaN/Inf): " + ident);
                return 0.0;
            }
            return val;
        }
        fail(L"存在非法字符: " + s_.substr(pos_, 1));
        return 0.0;
    }
};

inline std::string read_text_file_utf8(const std::wstring& path) {
    if (path.empty()) return "";
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, path.c_str(), L"rb") != 0 || !fp) return "";
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    std::string out(static_cast<size_t>((std::max)(0L, sz)), '\0');
    if (sz > 0) {
        size_t nr = fread(&out[0], 1, static_cast<size_t>(sz), fp);
        out.resize(nr);
    }
    fclose(fp);
    return out;
}

inline std::string to_lower_ascii(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return s;
}

} // namespace detail

inline bool eval_result_expression(
    const std::wstring& expr,
    const double all41[41],
    const std::vector<CustomUserVar>& userVars,
    double& outVal,
    std::wstring& outErr
) {
    outVal = 0.0;
    outErr.clear();
    detail::ExprParser parser(expr, all41, userVars);
    return parser.parse(outVal, outErr);
}

inline std::vector<OpRecord> build_smartflow_ops_from_xml(
    const std::wstring& preset_id,
    const std::wstring& xml_path,
    double default_cutoff_um
) {
    const double cut = (default_cutoff_um > 0.0) ? default_cutoff_um : 80.0;
    std::string pid = detail::to_lower_ascii(wide_to_utf8(preset_id));
    std::wstring resolved_xml = xml_path;
    if (!resolved_xml.empty() && !detail::file_exists_w(resolved_xml)) {
        const std::wstring exe_d = detail::resolve_exe_dir();
        if (!exe_d.empty()) {
            std::wstring cand1 = exe_d + L"\\" + resolved_xml;
            std::wstring cand2 = exe_d + L"\\..\\" + resolved_xml;
            if (detail::file_exists_w(cand1)) resolved_xml = cand1;
            else if (detail::file_exists_w(cand2)) resolved_xml = cand2;
        }
    }
    std::string xml = detail::to_lower_ascii(detail::read_text_file_utf8(resolved_xml));

    // Inspect SpatialFilter XML kernel dimensions if provided
    if (!xml.empty() && xml.find("<spatialfilter") != std::string::npos) {
        if (xml.find("<xsize>13</xsize>") != std::string::npos || xml.find("13x13") != std::string::npos) {
            return {OpRecord{"spatial_mexican_hat_13", L"墨西哥草帽滤波 13×13"}};
        }
        if (xml.find("<xsize>7</xsize>") != std::string::npos || xml.find("7x7") != std::string::npos) {
            return {OpRecord{"spatial_mexican_hat", L"墨西哥草帽滤波 7×7"}};
        }
    }

    if (pid == "mexican_hat_13x13") {
        return {OpRecord{"spatial_mexican_hat_13", L"墨西哥草帽滤波 13×13"}};
    }
    if (pid == "mexican_hat_7x7") {
        return {OpRecord{"spatial_mexican_hat", L"墨西哥草帽滤波 7×7"}};
    }
    if (pid == "repair_median") {
        OpRecord r_out{"remove_outliers", L"MAD 剔除异常点"};
        r_out.p1 = 3.0;
        return {
            OpRecord{"fill_nmp", L"填充无效点 (NMP)"},
            r_out,
            OpRecord{"spatial_median", L"3×3 中值滤波"}
        };
    }
    if (pid == "visualization_of_a_surface" || pid == "3d_view_and_channel_extraction") {
        return {
            OpRecord{"fill_nmp", L"填充无效点 (NMP)"},
            OpRecord{"level_plane", L"最小二乘平面调平"}
        };
    }
    if (pid == "daimler_lead_twist_analysis") {
        OpRecord iso{"iso_gaussian_r", L"ISO 16610 高斯滤波 (Twist)"};
        iso.cutoff_um = cut;
        return {
            OpRecord{"fill_nmp", L"填充无效点 (NMP)"},
            OpRecord{"level_plane", L"最小二乘平面调平"},
            iso
        };
    }
    if (pid == "basic_texture_analysis" || pid == "roughness_analysis" || pid == "profile_extraction_and_analysis") {
        OpRecord iso{"iso_gaussian_r", L"ISO 16610 高斯滤波"};
        iso.cutoff_um = cut;
        return {
            OpRecord{"fill_nmp", L"填充无效点 (NMP)"},
            OpRecord{"level_plane", L"最小二乘平面调平"},
            iso
        };
    }
    if (pid.find("force") != std::string::npos) {
        return {
            OpRecord{"spatial_gaussian_5x5", L"5×5 高斯平滑"},
            OpRecord{"level_plane", L"基线调平"}
        };
    }

    // Fallback: inspect <MountainsMiniMacro> tooltip text if XML was readable
    if (!xml.empty()) {
        if (xml.find("mexican") != std::string::npos) {
            return {OpRecord{"spatial_mexican_hat", L"墨西哥草帽滤波 7×7"}};
        }
        if (xml.find("median") != std::string::npos) {
            return {OpRecord{"fill_nmp", L"填充无效点 (NMP)"}, OpRecord{"spatial_median", L"3×3 中值滤波"}};
        }
        if (xml.find("roughness") != std::string::npos || xml.find("waviness") != std::string::npos || xml.find("abbott") != std::string::npos) {
            OpRecord iso{"iso_gaussian_r", L"ISO 16610 高斯滤波"};
            iso.cutoff_um = cut;
            return {
                OpRecord{"fill_nmp", L"填充无效点 (NMP)"},
                OpRecord{"level_plane", L"最小二乘平面调平"},
                iso
            };
        }
    }

    return {
        OpRecord{"fill_nmp", L"填充无效点 (NMP)"},
        OpRecord{"level_plane", L"最小二乘平面调平"}
    };
}

// ============================================================================
// Sample Discovery & Headless --self-test Compatibility Helper
// ============================================================================

struct SampleDescriptor {
    std::wstring label;
    std::wstring path;
    bool is_synth = false;
    int synth_kind = 0;
};

inline std::wstring portable_exe_dir() {
    return detail::resolve_exe_dir();
}

inline std::wstring portable_samples_dir() {
    const std::wstring exe_d = detail::resolve_exe_dir();
    if (!exe_d.empty()) {
        std::wstring p1 = exe_d + L"\\samples";
        DWORD a1 = GetFileAttributesW(p1.c_str());
        if (a1 != INVALID_FILE_ATTRIBUTES && (a1 & FILE_ATTRIBUTE_DIRECTORY)) return p1;
        std::wstring p2 = exe_d + L"\\..\\samples";
        DWORD a2 = GetFileAttributesW(p2.c_str());
        if (a2 != INVALID_FILE_ATTRIBUTES && (a2 & FILE_ATTRIBUTE_DIRECTORY)) return p2;
        return p1;
    }
    return L"samples";
}

inline std::wstring find_portable_sample(const std::wstring& filename) {
    if (filename.empty()) return L"";
    const std::wstring dir = portable_samples_dir();
    if (!dir.empty()) {
        std::wstring cand = dir + L"\\" + filename;
        if (detail::file_exists_w(cand)) return cand;
    }
    const std::wstring exe_d = detail::resolve_exe_dir();
    if (!exe_d.empty()) {
        std::wstring cand2 = exe_d + L"\\assets\\samples\\" + filename;
        if (detail::file_exists_w(cand2)) return cand2;
    }
    return L"";
}

inline void discover_samples(
    const std::wstring& samples_dir,
    std::vector<SampleDescriptor>& out,
    bool /*include_appdata*/ = false
) {
    out.clear();
    const std::wstring scan_root = samples_dir.empty() ? portable_samples_dir() : samples_dir;
    if (!scan_root.empty()) {
        std::wstring pattern = scan_root;
        if (pattern.back() != L'\\' && pattern.back() != L'/') pattern += L'\\';
        std::wstring base = pattern;
        pattern += L"*.*";
        WIN32_FIND_DATAW fd{};
        HANDLE hf = FindFirstFileW(pattern.c_str(), &fd);
        if (hf != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                std::wstring fn = fd.cFileName;
                std::wstring low = fn;
                for (wchar_t& c : low) c = static_cast<wchar_t>(std::towlower(c));
                auto ends = [&](const wchar_t* suf) {
                    size_t sl = std::wcslen(suf);
                    return low.size() >= sl && low.compare(low.size() - sl, sl, suf) == 0;
                };
                if (ends(L".sur") || ends(L".pro") || ends(L".mnt") ||
                    ends(L".spm") || ends(L".vk4") || ends(L".opd") || ends(L".opdx") ||
                    ends(L".csv") || ends(L".xyz") || ends(L".sdf") || ends(L".x3p")) {
                    out.push_back({fn, base + fn, false, 0});
                }
            } while (FindNextFileW(hf, &fd));
            FindClose(hf);
        }
    }
    out.push_back({L"[校准] Calibration_Step_5um", L"", true, 0});
    out.push_back({L"[校准] Calibration_Waviness_NMP", L"", true, 1});
    out.push_back({L"[校准] Calibration_MicroPillars", L"", true, 2});
}

struct SelfTestReport {
    int exit_code = 0;
    int samples_tested = 0;
    bool roundtrip_ok = false;
    std::string summary;
};

inline SelfTestReport run_compute_self_test(
    const std::wstring& samples_dir,
    CppRefDll& cpp_dll,
    const std::wstring& log_path = L""
) {
    SelfTestReport rep;
    std::ostringstream oss;
    oss << "=== MountainsLab 11 Portable Compute Engine Self-Test ===\n";
    oss << "CppRefDll ready: " << (cpp_dll.ready() ? "YES" : "NO")
        << " | BinaryReader: PureC++\n";

    if (!cpp_dll.ready()) {
        rep.exit_code = 1;
        rep.summary = oss.str();
        return rep;
    }

    std::vector<SampleDescriptor> samples;
    discover_samples(samples_dir, samples);
    oss << "Discovered " << samples.size() << " sample entries.\n";

    StudiableGrid last_grid;
    for (const auto& s : samples) {
        StudiableGrid g;
        bool ok = s.is_synth ? ((g = generate_synthetic(s.synth_kind)), true)
                             : load_file_native(s.path, cpp_dll, g);
        oss << "Load " << wide_to_utf8(s.label) << " -> ok=" << (ok ? 1 : 0)
            << " (" << g.nx << "x" << g.ny << ") bin=" << (g.binary_header_verified ? 1 : 0) << "\n";
        if (!ok) {
            rep.exit_code = 2;
            rep.summary = oss.str();
            return rep;
        }

        double span_x = (std::max)(g.nx * g.dx_um, 1.0);
        PipelineConfig cfg;
        cfg.iso_cutoff_um = (std::max)(g.dx_um * 16.0, span_x / 5.0);
        std::vector<OpRecord> ops = {
            {"fill_nmp", L"Fill NMP"},
            {"level_plane", L"LSQ Level"},
            {"iso_gaussian_r", L"ISO Filter"},
        };
        StudiableGrid cur;
        MetrologyResults res;
        execute_pipeline(g, ops, cpp_dll, cfg, cur, res);
        if (!res.has_params || !std::isfinite(res.all41[0])) {
            rep.exit_code = 3;
            rep.summary = oss.str();
            return rep;
        }
        oss << "  Sa=" << res.all41[0] << " Sq=" << res.all41[1] << " Sz=" << res.all41[2]
            << " | Ra=" << res.all41[21] << " | Sal=" << res.all41[36]
            << " Str=" << res.all41[37] << " Std=" << res.all41[38]
            << " Spd=" << res.all41[39] << " Spc=" << res.all41[40]
            << " | Step=" << res.prof_study.step_height_um
            << " | Sk=" << res.abbott_study.sk << "\n";
        last_grid = std::move(cur);
        ++rep.samples_tested;
    }

    // Export & pure-C++ round-trip verification using temporary file in %TEMP%
    wchar_t tmp_dir[MAX_PATH]{};
    GetTempPathW(MAX_PATH, tmp_dir);
    std::wstring tmp_sur = std::wstring(tmp_dir) + L"m11_portable_selftest.sur";
    bool saved = save_sur_native(tmp_sur, last_grid);
    StudiableGrid reloaded_grid;
    bool reloaded = saved && load_file_native(tmp_sur, cpp_dll, reloaded_grid);
    DeleteFileW(tmp_sur.c_str());
    rep.roundtrip_ok = reloaded && (reloaded_grid.nx == last_grid.nx) && (reloaded_grid.ny == last_grid.ny);
    oss << "SUR round-trip: saved=" << (saved ? 1 : 0) << " reloaded=" << (reloaded ? 1 : 0)
        << " (" << reloaded_grid.nx << "x" << reloaded_grid.ny << ")\n";
    if (!rep.roundtrip_ok) {
        rep.exit_code = 4;
    } else {
        oss << "ALL " << rep.samples_tested << " SELF-TESTS PASSED.\n";
    }

    rep.summary = oss.str();
    if (!log_path.empty()) {
        FILE* f_log = nullptr;
        if (_wfopen_s(&f_log, log_path.c_str(), L"w") == 0 && f_log) {
            fwrite(rep.summary.data(), 1, rep.summary.size(), f_log);
            fclose(f_log);
        }
    }
    return rep;
}

} // namespace mt
