#pragma once

#include <algorithm>
#include <cstddef>
#include <deque>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "m11_compute_engine.hpp"
#include "m11_canvas_renderer.hpp"

namespace m11 {

struct PortableDocSnapshot {
    std::shared_ptr<const mt::StudiableGrid> base_grid_ptr;
    int active_sample_idx = -1;
    std::vector<mt::OpRecord> ops;
    std::vector<mt::CustomUserVar> user_vars;
    mt::PipelineConfig pipe_cfg;
    bool tol_enabled = false;
    int tol_param_idx = -1;
    double tol_min = 0.0;
    double tol_max = 0.0;
    m11::CanvasViewState view_state;
    std::wstring action_label;
};

class UndoRedoStack {
public:
    static constexpr std::size_t kMaxCapacity = 32;

    void PushSnapshot(PortableDocSnapshot&& snap) {
        if (undo_.size() >= kMaxCapacity) {
            undo_.pop_front();
        }
        undo_.push_back(std::move(snap));
        redo_.clear();
    }

    void PushSnapshot(const PortableDocSnapshot& snap) {
        PortableDocSnapshot copy = snap;
        PushSnapshot(std::move(copy));
    }

    bool CanUndo() const noexcept { return !undo_.empty(); }
    bool CanRedo() const noexcept { return !redo_.empty(); }

    bool Undo(PortableDocSnapshot&& current, PortableDocSnapshot& outState) {
        if (undo_.empty()) return false;
        if (redo_.size() >= kMaxCapacity) {
            redo_.pop_front();
        }
        redo_.push_back(std::move(current));
        outState = std::move(undo_.back());
        undo_.pop_back();
        return true;
    }

    bool Redo(PortableDocSnapshot&& current, PortableDocSnapshot& outState) {
        if (redo_.empty()) return false;
        if (undo_.size() >= kMaxCapacity) {
            undo_.pop_front();
        }
        undo_.push_back(std::move(current));
        outState = std::move(redo_.back());
        redo_.pop_back();
        return true;
    }

    std::size_t UndoSize() const noexcept { return undo_.size(); }
    std::size_t RedoSize() const noexcept { return redo_.size(); }

    std::vector<std::wstring> GetUndoDescriptions(std::size_t maxCount = 16) const {
        return collect_descriptions(undo_, maxCount);
    }

    std::vector<std::wstring> GetRedoDescriptions(std::size_t maxCount = 16) const {
        return collect_descriptions(redo_, maxCount);
    }

    void Clear() noexcept {
        undo_.clear();
        redo_.clear();
    }

private:
    static std::vector<std::wstring> collect_descriptions(
        const std::deque<PortableDocSnapshot>& stack,
        std::size_t maxCount
    ) {
        std::vector<std::wstring> out;
        if (maxCount == 0 || stack.empty()) return out;
        const std::size_t count = (std::min)(maxCount, stack.size());
        out.reserve(count);
        std::size_t step_num = 1;
        for (auto it = stack.rbegin(); it != stack.rend() && out.size() < count; ++it, ++step_num) {
            if (!it->action_label.empty()) {
                out.push_back(it->action_label);
            } else {
                out.push_back(L"Step #" + std::to_wstring(step_num));
            }
        }
        return out;
    }

    std::deque<PortableDocSnapshot> undo_;
    std::deque<PortableDocSnapshot> redo_;
};

} // namespace m11
