#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

#include "m11_compute_engine.hpp"

namespace m11::batch {

struct BatchSampleRow {
    std::wstring name;
    std::wstring path;
    bool ok = false;
    double param_val = 0.0;
    double sa = 0.0;
    double sq = 0.0;
    double sz = 0.0;
    bool pass = true;
};

struct BatchSpcSummary {
    bool active = false;
    int param_idx = 0;
    std::wstring param_name = L"Sa";
    std::wstring param_unit = L"µm";
    bool has_tol = false;
    double lcl = 0.0;
    double ucl = 0.0;
    double mean = 0.0;
    double stddev = 0.0;
    double min_val = 0.0;
    double max_val = 0.0;
    double range_val = 0.0;
    double pass_rate_pct = 100.0;
    double cp = 0.0;
    double cpk = 0.0;
    std::vector<BatchSampleRow> rows;
};

namespace detail {

inline double safe_finite(double v, double fallback = 0.0) {
    return std::isfinite(v) ? v : fallback;
}

inline std::string csv_escape_utf8(const std::string& s) {
    bool need_quotes = false;
    for (char c : s) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            need_quotes = true;
            break;
        }
    }
    if (!need_quotes) return s;
    std::string out;
    out.reserve(s.size() + 4);
    out.push_back('"');
    for (char c : s) {
        if (c == '"') out.push_back('"');
        out.push_back(c);
    }
    out.push_back('"');
    return out;
}

} // namespace detail

inline bool is_non_negative_metrology_param(int param_idx) noexcept {
    if (param_idx < 0 || param_idx >= mt::kParamCount) return false;
    // Signed parameters that can legitimately take negative values:
    //  5: Ssk (ISO 25178 skewness)
    // 15: Smc_mr50 (centered bearing height at mr=50%)
    // 27: Rsk (ISO 4287 profile skewness; note index 26 is Rt >= 0)
    if (param_idx == 5 || param_idx == 15 || param_idx == 27) return false;
    return true;
}

inline BatchSpcSummary RunBatchSpcEvaluation(
    const std::vector<std::wstring>& samplePaths,
    mt::CppRefDll& cppDll,
    const std::vector<mt::OpRecord>& ops,
    const mt::PipelineConfig& baseCfg = mt::PipelineConfig{},
    int paramIdx = 0,
    bool useCustomLimits = false,
    double customLcl = 0.0,
    double customUcl = 0.0
) {
    BatchSpcSummary sum;
    const int pid = (std::clamp)(paramIdx, 0, mt::kParamCount - 1);
    const auto& meta = mt::get_param_meta(pid);
    sum.param_idx = pid;
    sum.param_name = meta.symbol ? meta.symbol : L"Sa";
    sum.param_unit = meta.unit ? meta.unit : L"µm";
    sum.rows.reserve(samplePaths.size());

    std::vector<double> valid_vals;
    valid_vals.reserve(samplePaths.size());

    for (const auto& path : samplePaths) {
        BatchSampleRow row;
        row.path = path;
        row.name = mt::filename_of(path);
        if (row.name.empty()) row.name = path;

        mt::StudiableGrid grid;
        if (!path.empty() && mt::load_file_native(path, cppDll, grid) && !grid.empty()) {
            if (!grid.name.empty()) row.name = grid.name;

            mt::PipelineConfig cfg = baseCfg;
            if (!std::isfinite(cfg.iso_cutoff_um) || cfg.iso_cutoff_um <= 0.0) {
                const double span_x = (std::max)(static_cast<double>(grid.nx) * (std::max)(grid.dx_um, 1e-6), 1.0);
                cfg.iso_cutoff_um = (std::max)(grid.dx_um * 16.0, span_x / 5.0);
            }

            std::vector<mt::OpRecord> ops_copy = ops;
            mt::StudiableGrid cur;
            mt::MetrologyResults res;
            mt::execute_pipeline(grid, ops_copy, cppDll, cfg, cur, res);

            if (!cur.empty()) {
                row.ok = true;
                row.param_val = detail::safe_finite(res.all41[pid], 0.0);
                row.sa = detail::safe_finite(res.all41[0], 0.0);
                row.sq = detail::safe_finite(res.all41[1], 0.0);
                row.sz = detail::safe_finite(res.all41[2], 0.0);
                valid_vals.push_back(row.param_val);
            } else {
                row.ok = false;
                row.pass = false;
            }
        } else {
            row.ok = false;
            row.pass = false;
        }
        sum.rows.push_back(std::move(row));
    }

    if (valid_vals.empty()) {
        sum.active = false;
        sum.pass_rate_pct = 0.0;
        return sum;
    }

    sum.active = true;
    const size_t n = valid_vals.size();
    double acc = 0.0;
    double vmin = valid_vals[0];
    double vmax = valid_vals[0];
    for (double v : valid_vals) {
        acc += v;
        if (v < vmin) vmin = v;
        if (v > vmax) vmax = v;
    }
    sum.mean = acc / static_cast<double>(n);
    sum.min_val = vmin;
    sum.max_val = vmax;
    sum.range_val = vmax - vmin;

    if (n > 1) {
        double sq_acc = 0.0;
        for (double v : valid_vals) {
            const double d = v - sum.mean;
            sq_acc += d * d;
        }
        sum.stddev = std::sqrt((std::max)(0.0, sq_acc / static_cast<double>(n - 1)));
    } else {
        sum.stddev = 0.0;
    }

    const bool valid_custom = useCustomLimits &&
                              std::isfinite(customLcl) &&
                              std::isfinite(customUcl) &&
                              (customUcl > customLcl);
    if (valid_custom) {
        sum.has_tol = true;
        sum.lcl = customLcl;
        sum.ucl = customUcl;
    } else {
        sum.has_tol = false;
        if (sum.stddev < 1e-12) {
            sum.lcl = sum.mean - 1.0;
            sum.ucl = sum.mean + 1.0;
        } else {
            sum.lcl = sum.mean - 3.0 * sum.stddev;
            sum.ucl = sum.mean + 3.0 * sum.stddev;
        }
        if (is_non_negative_metrology_param(pid)) {
            sum.lcl = (std::max)(0.0, sum.lcl);
            sum.ucl = (std::max)(sum.lcl, sum.ucl);
        }
    }

    size_t pass_cnt = 0;
    for (auto& row : sum.rows) {
        if (!row.ok) {
            row.pass = false;
            continue;
        }
        row.pass = (row.param_val >= sum.lcl && row.param_val <= sum.ucl);
        if (row.pass) ++pass_cnt;
    }
    sum.pass_rate_pct = 100.0 * static_cast<double>(pass_cnt) / static_cast<double>(n);

    if (sum.stddev > 1e-12) {
        sum.cp = detail::safe_finite((sum.ucl - sum.lcl) / (6.0 * sum.stddev), 0.0);
        const double cpu = (sum.ucl - sum.mean) / (3.0 * sum.stddev);
        const double cpl = (sum.mean - sum.lcl) / (3.0 * sum.stddev);
        sum.cpk = detail::safe_finite((std::min)(cpu, cpl), 0.0);
    } else {
        const bool in_bounds = (sum.mean >= sum.lcl && sum.mean <= sum.ucl);
        sum.cp = (sum.ucl > sum.lcl) ? 10.0 : 0.0;
        sum.cpk = in_bounds ? sum.cp : 0.0;
    }

    sum.lcl = detail::safe_finite(sum.lcl, 0.0);
    sum.ucl = detail::safe_finite(sum.ucl, 0.0);
    sum.mean = detail::safe_finite(sum.mean, 0.0);
    sum.stddev = detail::safe_finite(sum.stddev, 0.0);
    sum.min_val = detail::safe_finite(sum.min_val, 0.0);
    sum.max_val = detail::safe_finite(sum.max_val, 0.0);
    sum.range_val = detail::safe_finite(sum.range_val, 0.0);
    sum.pass_rate_pct = detail::safe_finite(sum.pass_rate_pct, 0.0);
    sum.cp = detail::safe_finite(sum.cp, 0.0);
    sum.cpk = detail::safe_finite(sum.cpk, 0.0);

    return sum;
}

inline bool ExportBatchSpcCsv(const std::wstring& csvPath, const BatchSpcSummary& spc) {
    if (csvPath.empty()) return false;
    FILE* fp = nullptr;
    if (_wfopen_s(&fp, csvPath.c_str(), L"wb") != 0 || !fp) return false;

    const std::string p_name = mt::wide_to_utf8(spc.param_name);
    const std::string p_unit = mt::wide_to_utf8(spc.param_unit);

    std::ostringstream oss;
    oss << "\xEF\xBB\xBF";
    oss << "Index,Sample,Path,Status,Param,Unit,Value,Sa(um),Sq(um),Sz(um),LCL,UCL,Pass\r\n";

    for (size_t i = 0; i < spc.rows.size(); ++i) {
        const auto& r = spc.rows[i];
        oss << (i + 1) << ","
            << detail::csv_escape_utf8(mt::wide_to_utf8(r.name)) << ","
            << detail::csv_escape_utf8(mt::wide_to_utf8(r.path)) << ","
            << (r.ok ? "OK" : "FAIL") << ","
            << detail::csv_escape_utf8(p_name) << ","
            << detail::csv_escape_utf8(p_unit) << ","
            << detail::safe_finite(r.param_val) << ","
            << detail::safe_finite(r.sa) << ","
            << detail::safe_finite(r.sq) << ","
            << detail::safe_finite(r.sz) << ","
            << detail::safe_finite(spc.lcl) << ","
            << detail::safe_finite(spc.ucl) << ","
            << (r.pass ? "PASS" : "FAIL") << "\r\n";
    }

    oss << "\r\n";
    oss << "SummaryMetric,Value\r\n";
    oss << "Parameter," << detail::csv_escape_utf8(p_name + " (" + p_unit + ")") << "\r\n";
    oss << "LimitMode," << (spc.has_tol ? "CustomTolerance" : "Auto3Sigma") << "\r\n";
    oss << "Mean," << detail::safe_finite(spc.mean) << "\r\n";
    oss << "StdDev," << detail::safe_finite(spc.stddev) << "\r\n";
    oss << "Min," << detail::safe_finite(spc.min_val) << "\r\n";
    oss << "Max," << detail::safe_finite(spc.max_val) << "\r\n";
    oss << "Range," << detail::safe_finite(spc.range_val) << "\r\n";
    oss << "LCL," << detail::safe_finite(spc.lcl) << "\r\n";
    oss << "UCL," << detail::safe_finite(spc.ucl) << "\r\n";
    oss << "PassRate(%)," << detail::safe_finite(spc.pass_rate_pct) << "\r\n";
    oss << "Cp," << detail::safe_finite(spc.cp) << "\r\n";
    oss << "Cpk," << detail::safe_finite(spc.cpk) << "\r\n";

    const std::string out = oss.str();
    const size_t nw = fwrite(out.data(), 1, out.size(), fp);
    fclose(fp);
    return nw == out.size();
}

} // namespace m11::batch
