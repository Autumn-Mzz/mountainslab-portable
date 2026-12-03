#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#if !defined(__AFXWIN_H__)
#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxcmn.h>
#include <afxdlgs.h>
#endif

#include <objidl.h>
#include <gdiplus.h>
#include <gl/gl.h>

#include "PortableDocView.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr UINT kPortableCmdDeleteFrame = 4014u;
}

BEGIN_MESSAGE_MAP(CDocCanvasView, CWnd)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
    ON_WM_SETCURSOR()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_LBUTTONDBLCLK()
    ON_WM_MBUTTONDOWN()
    ON_WM_MBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_WM_MOUSELEAVE()
    ON_WM_KILLFOCUS()
    ON_WM_MOUSEWHEEL()
    ON_WM_KEYDOWN()
    ON_WM_KEYUP()
    ON_WM_SYSKEYDOWN()
    ON_WM_SYSKEYUP()
    ON_WM_CANCELMODE()
    ON_WM_CAPTURECHANGED()
    ON_WM_RBUTTONUP()
    ON_WM_CONTEXTMENU()
END_MESSAGE_MAP()

CDocCanvasView::CDocCanvasView() = default;

CDocCanvasView::~CDocCanvasView() = default;

BOOL CDocCanvasView::CreateView(CWnd* pParent, UINT nID)
{
    LPCTSTR lpszClass = AfxRegisterWndClass(
        CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        nullptr,
        nullptr
    );
    return Create(
        lpszClass,
        _T("MountainsLabPortableDocCanvas"),
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        CRect(0, 0, 800, 600),
        pParent,
        nID
    );
}

void CDocCanvasView::BindDocument(
    m11::CanvasViewState* pState,
    const mt::StudiableGrid* pGrid,
    const mt::MetrologyResults* pResults,
    IM11CanvasHost* pHost
)
{
    m_pState = pState;
    m_pGrid = pGrid;
    m_pResults = pResults;
    m_pHost = pHost;
    RefreshCanvas();
}

void CDocCanvasView::RefreshCanvas(bool immediate)
{
    if (!GetSafeHwnd() || !::IsWindow(GetSafeHwnd()))
        return;

    if (immediate)
    {
        LARGE_INTEGER nowQpc{};
        ::QueryPerformanceCounter(&nowQpc);
        m_lastDragPaintQpc = nowQpc.QuadPart;
        RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
        return;
    }

    if (m_inMouseMove)
    {
        LARGE_INTEGER freq{}, nowQpc{};
        ::QueryPerformanceFrequency(&freq);
        ::QueryPerformanceCounter(&nowQpc);
        const double elapsedMs = (freq.QuadPart > 0)
            ? (static_cast<double>(nowQpc.QuadPart - m_lastDragPaintQpc) * 1000.0 / static_cast<double>(freq.QuadPart))
            : 100.0;
        if (elapsedMs >= 8.0)
        {
            m_lastDragPaintQpc = nowQpc.QuadPart;
            RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
        }
        else
        {
            Invalidate(FALSE);
        }
        return;
    }

    Invalidate(FALSE);
}

void CDocCanvasView::ClearInteractiveDragAndRefresh()
{
    if (m_pState)
        m_pState->runtime_interactive_drag = false;
    RefreshCanvas(true);
}

m11::A4SheetMetrics CDocCanvasView::GetSheetMetrics() const
{
    CRect rc;
    GetClientRect(&rc);
    const int W = (std::max)(1, rc.Width());
    const int H = (std::max)(1, rc.Height());
    if (!m_pState)
        return m11::A4SheetMetrics{};
    return m11::compute_a4_metrics(W, H, *m_pState, true);
}

int CDocCanvasView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    return 0;
}

BOOL CDocCanvasView::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

RECT CDocCanvasView::GetEffectiveFrameRect(const m11::A4SheetMetrics& m, int frameIdx) const
{
    if (!m_pState || frameIdx < 0 || frameIdx >= static_cast<int>(m_pState->frames.size()))
        return RECT{0, 0, 0, 0};

    if (m_pState->fullscreen_frame)
    {
        return RECT{m.inner_x, m.inner_y, m.inner_x + m.inner_w, m.inner_y + m.inner_h};
    }
    return m11::frame_pixel_rect(m, m_pState->frames[static_cast<size_t>(frameIdx)]);
}

int CDocCanvasView::HitTestAnnotIndex(const m11::A4SheetMetrics& m, CPoint pt) const
{
    if (!m_pState)
        return -1;
    for (int i = static_cast<int>(m_pState->annotations.size()) - 1; i >= 0; --i)
    {
        const RECT arc = m11::annot_pixel_rect(m, m_pState->annotations[static_cast<size_t>(i)]);
        if (::PtInRect(&arc, pt))
            return i;
    }
    return -1;
}

int CDocCanvasView::HitTestFrameIndex(const m11::A4SheetMetrics& m, CPoint pt) const
{
    if (!m_pState)
        return -1;
    if (m_pState->fullscreen_frame && !m_pState->frames.empty())
    {
        const int act = (std::clamp)(m_pState->active_frame_idx, 0, static_cast<int>(m_pState->frames.size()) - 1);
        if (m_pState->frames[static_cast<size_t>(act)].visible)
        {
            const RECT frc = GetEffectiveFrameRect(m, act);
            if (::PtInRect(&frc, pt))
                return act;
        }
        return -1;
    }
    for (int i = static_cast<int>(m_pState->frames.size()) - 1; i >= 0; --i)
    {
        if (!m_pState->frames[static_cast<size_t>(i)].visible)
            continue;
        const RECT frc = GetEffectiveFrameRect(m, i);
        if (::PtInRect(&frc, pt))
            return i;
    }
    return -1;
}

bool CDocCanvasView::HitTest2DRoi(const m11::A4SheetMetrics& m, CPoint clientPt, int& outFrameIdx, int& outMode, RECT* outPlotRc) const
{
    outFrameIdx = -1;
    outMode = -1;
    if (!m_pState || !m_pState->show_2d_roi_stats || m_pState->doc_locked ||
        !m_pGrid || m_pGrid->empty() || m_pGrid->ny <= 1)
    {
        return false;
    }

    const int hitF = HitTestFrameIndex(m, clientPt);
    if (hitF < 0 || hitF >= static_cast<int>(m_pState->frames.size()))
        return false;
    if (m_pState->frames[static_cast<size_t>(hitF)].kind != 0)
        return false;

    const RECT frc = GetEffectiveFrameRect(m, hitF);
    const double z = (std::clamp)(m_pState->page_zoom, 0.25, 4.0);
    const int logW = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(frc.right - frc.left) / z)));
    const int logH = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(frc.bottom - frc.top) / z)));
    const int localX = static_cast<int>(std::lround(static_cast<double>(clientPt.x - frc.left) / z));
    const int localY = static_cast<int>(std::lround(static_cast<double>(clientPt.y - frc.top) / z));

    RECT plotRc{}, roiRc{};
    m11::Get2DRoiPlotAndBoxRects(logW, logH, *m_pState, plotRc, roiRc);
    if (roiRc.right <= roiRc.left || roiRc.bottom <= roiRc.top)
        return false;

    const int hitR = (std::max)(8, static_cast<int>(std::lround(8.0 / z)));
    const POINT corners[4] = {
        { roiRc.left,  roiRc.top },
        { roiRc.right, roiRc.top },
        { roiRc.right, roiRc.bottom },
        { roiRc.left,  roiRc.bottom }
    };
    for (int c = 0; c < 4; ++c)
    {
        if (std::abs(localX - corners[c].x) <= hitR && std::abs(localY - corners[c].y) <= hitR)
        {
            outFrameIdx = hitF;
            outMode = c;
            if (outPlotRc) *outPlotRc = plotRc;
            return true;
        }
    }

    const POINT locPt{ localX, localY };
    if (::PtInRect(&roiRc, locPt))
    {
        outFrameIdx = hitF;
        outMode = 4;
        if (outPlotRc) *outPlotRc = plotRc;
        return true;
    }
    return false;
}

int CDocCanvasView::HitTestQuickMaxBtn(const m11::A4SheetMetrics& m, CPoint pt) const
{
    if (!m_pState)
        return -1;
    if (m_pState->fullscreen_frame && !m_pState->frames.empty())
    {
        const int act = (std::clamp)(m_pState->active_frame_idx, 0, static_cast<int>(m_pState->frames.size()) - 1);
        const auto& f = m_pState->frames[static_cast<size_t>(act)];
        if (f.visible)
        {
            const RECT qrc = m11::GetFrameQuickMaxBtnRect(f, *m_pState, m);
            if (qrc.right > qrc.left && ::PtInRect(&qrc, pt))
                return act;
        }
        return -1;
    }
    for (int i = static_cast<int>(m_pState->frames.size()) - 1; i >= 0; --i)
    {
        const auto& f = m_pState->frames[static_cast<size_t>(i)];
        if (!f.visible)
            continue;
        if (i == m_pState->active_frame_idx || f.selected)
        {
            const RECT qrc = m11::GetFrameQuickMaxBtnRect(f, *m_pState, m);
            if (qrc.right > qrc.left && ::PtInRect(&qrc, pt))
                return i;
        }
    }
    return -1;
}

void CDocCanvasView::ToggleQuickMaxFrame(int frameIdx)
{
    if (!m_pState || frameIdx < 0 || frameIdx >= static_cast<int>(m_pState->frames.size()))
        return;
    SelectFrameIndex(frameIdx);
    m_pState->fullscreen_frame = !m_pState->fullscreen_frame;
    m_pState->hovered_quick_max_frame_idx = -1;
    if (m_pHost)
        m_pHost->OnCanvasQuickMaximizeToggled(m_pState->fullscreen_frame);
    RefreshCanvas();
}

bool CDocCanvasView::HandleQuickMaxClickForTest(CPoint pt, const m11::A4SheetMetrics& m)
{
    const int qHit = HitTestQuickMaxBtn(m, pt);
    if (qHit < 0)
        return false;
    ToggleQuickMaxFrame(qHit);
    return true;
}

void CDocCanvasView::SelectFrameIndex(int frameIdx)
{
    if (!m_pState || frameIdx < 0 || frameIdx >= static_cast<int>(m_pState->frames.size()))
        return;

    m_pState->active_frame_idx = frameIdx;
    for (size_t i = 0; i < m_pState->frames.size(); ++i)
    {
        m_pState->frames[i].selected = (static_cast<int>(i) == frameIdx);
    }
    m_pState->sync_legacy_from_frames();
    if (m_pHost)
        m_pHost->OnCanvasFrameSelected(frameIdx);
}

void CDocCanvasView::ApplyCutlineAtPoint(const RECT& frameRc, CPoint pt, UINT nFlags)
{
    if (!m_pState || !m_pGrid || m_pGrid->empty())
        return;

    const double z = (std::clamp)(m_pState->page_zoom, 0.25, 4.0);
    const int logW = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(frameRc.right - frameRc.left) / z)));
    const int logH = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(frameRc.bottom - frameRc.top) / z)));
    const int localX = static_cast<int>(std::lround(static_cast<double>(pt.x - frameRc.left) / z));
    const int localY = static_cast<int>(std::lround(static_cast<double>(pt.y - frameRc.top) / z));

    double fx = 0.0, fy = 0.5, xUm = 0.0, yUm = 0.0, zUm = 0.0;
    if (m11::vp2d_hit_test(logW, logH, localX, localY, *m_pGrid, fx, fy, xUm, yUm, zUm))
    {
        if (m_pHost)
            m_pHost->OnCanvasCursorMoved(true, xUm, yUm, zUm);

        if (m_pGrid->ny > 1)
        {
            if (nFlags & MK_SHIFT)
            {
                m_pState->cut_x0 = 0.0;
                m_pState->cut_y0 = (std::clamp)(1.0 - fy, 0.0, 1.0);
                m_pState->cut_x1 = 1.0;
                m_pState->cut_y1 = fy;
            }
            else
            {
                m_pState->cut_x0 = 0.0;
                m_pState->cut_y0 = fy;
                m_pState->cut_x1 = 1.0;
                m_pState->cut_y1 = fy;
            }
            if (m_pHost)
            {
                m_pHost->OnCanvasCutlineChanged(
                    m_pState->cut_x0, m_pState->cut_y0, m_pState->cut_x1, m_pState->cut_y1, true
                );
            }
        }
    }
}

void CDocCanvasView::NotifyInteractiveChangeOnce()
{
    if (!m_dragUndoPushed)
    {
        if (m_pHost) m_pHost->OnCanvasBeforeInteractiveChange();
        m_dragUndoPushed = true;
    }
}

void CDocCanvasView::ClearSnapGuides()
{
    if (m_pState)
    {
        m_pState->snap_guides_v.clear();
        m_pState->snap_guides_h.clear();
    }
}

void CDocCanvasView::CollectSnapTargets(
    int excludeFrameIdx,
    int excludeAnnotIdx,
    std::vector<float>& outV,
    std::vector<float>& outH
) const
{
    outV.clear();
    outH.clear();
    outV.push_back(0.015f);
    outV.push_back(0.500f);
    outV.push_back(0.985f);
    outH.push_back(0.015f);
    outH.push_back(0.500f);
    outH.push_back(0.985f);
    if (!m_pState) return;

    for (int i = 0; i < static_cast<int>(m_pState->frames.size()); ++i)
    {
        if (i == excludeFrameIdx) continue;
        const auto& fr = m_pState->frames[static_cast<size_t>(i)];
        if (!fr.visible) continue;
        outV.push_back(fr.nx);
        outV.push_back(fr.nx + 0.5f * fr.nw);
        outV.push_back(fr.nx + fr.nw);
        outH.push_back(fr.ny);
        outH.push_back(fr.ny + 0.5f * fr.nh);
        outH.push_back(fr.ny + fr.nh);
    }
    for (int j = 0; j < static_cast<int>(m_pState->annotations.size()); ++j)
    {
        if (j == excludeAnnotIdx) continue;
        const auto& an = m_pState->annotations[static_cast<size_t>(j)];
        outV.push_back(an.norm_x);
        outV.push_back(an.norm_x + 0.5f * an.norm_w);
        outV.push_back(an.norm_x + an.norm_w);
        outH.push_back(an.norm_y);
        outH.push_back(an.norm_y + 0.5f * an.norm_h);
        outH.push_back(an.norm_y + an.norm_h);
    }
}

void CDocCanvasView::ApplySmartSnapMove(
    float& ioX, float& ioY, float w, float h,
    int excludeFrameIdx, int excludeAnnotIdx, const m11::A4SheetMetrics& m
)
{
    if (!m_pState) return;
    std::vector<float> targetsV, targetsH;
    CollectSnapTargets(excludeFrameIdx, excludeAnnotIdx, targetsV, targetsH);

    auto snapAxis = [](float& pos, float span, const std::vector<float>& targets,
                       int innerPx, std::vector<float>& outGuides) {
        outGuides.clear();
        const float tol = 5.0f / static_cast<float>((std::max)(1, innerPx));
        const float anchors[3] = { pos, pos + 0.5f * span, pos + span };
        float bestAbs = tol + 1.0f;
        float bestDelta = 0.0f;
        bool snapped = false;
        for (float a : anchors)
        {
            for (float t : targets)
            {
                const float d = std::abs(t - a);
                if (d <= tol && d < bestAbs)
                {
                    bestAbs = d;
                    bestDelta = t - a;
                    snapped = true;
                }
            }
        }
        if (snapped)
        {
            pos = (std::clamp)(pos + bestDelta, 0.0f, (std::max)(0.0f, 1.0f - span));
            const float post[3] = { pos, pos + 0.5f * span, pos + span };
            for (float a : post)
            {
                for (float t : targets)
                {
                    if (std::abs(t - a) <= 1e-4f)
                    {
                        bool dup = false;
                        for (float g : outGuides)
                        {
                            if (std::abs(g - t) <= 1e-4f) { dup = true; break; }
                        }
                        if (!dup) outGuides.push_back(t);
                    }
                }
            }
        }
    };

    snapAxis(ioX, w, targetsV, m.inner_w, m_pState->snap_guides_v);
    snapAxis(ioY, h, targetsH, m.inner_h, m_pState->snap_guides_h);
}

void CDocCanvasView::ApplySmartSnapResize(
    float& ioL, float& ioT, float& ioR, float& ioB,
    int handle, float minW, float minH,
    int excludeFrameIdx, int excludeAnnotIdx, const m11::A4SheetMetrics& m
)
{
    if (!m_pState) return;
    std::vector<float> targetsV, targetsH;
    CollectSnapTargets(excludeFrameIdx, excludeAnnotIdx, targetsV, targetsH);

    auto snapEdge = [](float& edgeVal, float loBound, float hiBound,
                       const std::vector<float>& targets, int innerPx,
                       std::vector<float>& outGuides) {
        const float tol = 5.0f / static_cast<float>((std::max)(1, innerPx));
        float bestAbs = tol + 1.0f;
        float bestT = edgeVal;
        bool snapped = false;
        for (float t : targets)
        {
            if (t < loBound || t > hiBound) continue;
            const float d = std::abs(t - edgeVal);
            if (d <= tol && d < bestAbs)
            {
                bestAbs = d;
                bestT = t;
                snapped = true;
            }
        }
        if (snapped)
        {
            edgeVal = bestT;
            outGuides.push_back(bestT);
        }
    };

    m_pState->snap_guides_v.clear();
    m_pState->snap_guides_h.clear();
    if (handle == 0 || handle == 6 || handle == 7)
        snapEdge(ioL, 0.0f, ioR - minW, targetsV, m.inner_w, m_pState->snap_guides_v);
    if (handle == 2 || handle == 3 || handle == 4)
        snapEdge(ioR, ioL + minW, 1.0f, targetsV, m.inner_w, m_pState->snap_guides_v);
    if (handle == 0 || handle == 1 || handle == 2)
        snapEdge(ioT, 0.0f, ioB - minH, targetsH, m.inner_h, m_pState->snap_guides_h);
    if (handle == 4 || handle == 5 || handle == 6)
        snapEdge(ioB, ioT + minH, 1.0f, targetsH, m.inner_h, m_pState->snap_guides_h);
}

void CDocCanvasView::ApplySmartSnapMoveForTest(int frameIdx, float rawNx, float rawNy, const m11::A4SheetMetrics& m)
{
    if (!m_pState || frameIdx < 0 || frameIdx >= static_cast<int>(m_pState->frames.size()))
        return;
    auto& f = m_pState->frames[static_cast<size_t>(frameIdx)];
    float nx = (std::clamp)(rawNx, 0.0f, (std::max)(0.0f, 1.0f - f.nw));
    float ny = (std::clamp)(rawNy, 0.0f, (std::max)(0.0f, 1.0f - f.nh));
    ApplySmartSnapMove(nx, ny, f.nw, f.nh, frameIdx, -1, m);
    f.nx = nx;
    f.ny = ny;
}

void CDocCanvasView::SetAutoFitZoom(bool enabled, int mode)
{
    m_autoFitZoom = enabled;
    if (enabled)
        m_autoFitMode = (mode == 1) ? 1 : 0;
}

bool CDocCanvasView::ApplyAutoFitZoomNow()
{
    if (!m_pState || !GetSafeHwnd() || !::IsWindow(GetSafeHwnd()))
        return false;
    CRect rc;
    GetClientRect(&rc);
    if (rc.Width() <= 80 || rc.Height() <= 80)
        return false;
    ApplyAutoFitZoomForSize(rc.Width(), rc.Height());
    return true;
}

void CDocCanvasView::ApplyAutoFitZoomForSize(int cx, int cy)
{
    if (!m_pState || cx <= 80 || cy <= 80)
        return;
    const double rawZoom = (m_autoFitMode == 1)
        ? m_pState->calc_fit_page_width_zoom(cx, cy)
        : m_pState->calc_fit_whole_page_zoom(cx, cy);
    const double fitZ = (std::clamp)(rawZoom, 0.25, 4.0);
    const bool changed = (std::abs(m_pState->page_zoom - fitZ) > 0.002) ||
                         (std::abs(m_pState->scroll_x) > 0.5) ||
                         (m_autoFitMode == 0 && std::abs(m_pState->scroll_y) > 0.5);
    m_pState->page_zoom = fitZ;
    m_pState->scroll_x = 0.0;
    if (m_autoFitMode == 0)
        m_pState->scroll_y = 0.0;
    if (m_pHost)
        m_pHost->OnCanvasAutoFitZoomChanged(m_pState->page_zoom);
    if (changed)
        RefreshCanvas();
}

void CDocCanvasView::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    if (nType == SIZE_MINIMIZED)
        return;
    if (m_autoFitZoom && m_pState && cx > 80 && cy > 80)
    {
        ApplyAutoFitZoomForSize(cx, cy);
    }
}

void CDocCanvasView::ApplyAnchoredZoom(double nextZoom, CPoint clientPt)
{
    if (!m_pState) return;
    const double oldZoom = (std::clamp)(m_pState->page_zoom, 0.25, 4.0);
    const double clampedZoom = (std::clamp)(nextZoom, 0.25, 4.0);
    const m11::A4SheetMetrics mOld = (GetSafeHwnd() && ::IsWindow(GetSafeHwnd()))
        ? GetSheetMetrics()
        : m11::compute_a4_metrics(1200, 800, *m_pState, true);

    const double docX = static_cast<double>(clientPt.x - mOld.sheet_x) / oldZoom;
    const double docY = static_cast<double>(clientPt.y - mOld.sheet_y) / oldZoom;

    m_pState->page_zoom = clampedZoom;
    const m11::A4SheetMetrics mNew = m11::compute_a4_metrics(mOld.view_w, mOld.view_h, *m_pState, true);
    constexpr double kSheetMargin = 20.0;
    if (mNew.max_scroll_x > 0)
    {
        const double targetSx = kSheetMargin + docX * clampedZoom - static_cast<double>(clientPt.x);
        m_pState->scroll_x = (std::clamp)(targetSx, 0.0, static_cast<double>(mNew.max_scroll_x));
    }
    else
    {
        m_pState->scroll_x = 0.0;
    }
    if (mNew.max_scroll_y > 0)
    {
        const double targetSy = kSheetMargin + docY * clampedZoom - static_cast<double>(clientPt.y);
        m_pState->scroll_y = (std::clamp)(targetSy, 0.0, static_cast<double>(mNew.max_scroll_y));
    }
    else
    {
        m_pState->scroll_y = 0.0;
    }
}

void CDocCanvasView::EndDrag()
{
    const DragMode endedMode = m_dragMode;
    m_dragMode = DragMode::None;
    m_dragIdx = -1;
    m_dragHandle = -1;
    m_dragUndoPushed = false;
    m_origMultiFrames.clear();
    if (m_pState)
        m_pState->runtime_interactive_drag = false;
    ClearSnapGuides();
    if (::GetCapture() == GetSafeHwnd())
        ::ReleaseCapture();

    if ((endedMode == DragMode::MoveFrame || endedMode == DragMode::ResizeFrame ||
         endedMode == DragMode::MoveAnnot || endedMode == DragMode::ResizeAnnot ||
         endedMode == DragMode::DragCalloutTip) && m_pHost)
    {
        m_pHost->OnCanvasGeometryChanged();
    }
}

bool CDocCanvasView::ComputeA4CutlineHit(POINT a4pt, DragMode& outMode) const
{
    if (!m_pState || !m_pState->cursor_active)
        return false;
    const RECT& r = m_pState->a4_2d_plot_rc;
    const int iW = r.right - r.left;
    const int iH = r.bottom - r.top;
    if (iW <= 8 || iH <= 8)
        return false;

    const double W = static_cast<double>(iW);
    const double H = static_cast<double>(iH);
    const bool bottomUp = (m_pState->layout_mode == 3);
    const double c0x = r.left + m_pState->cut_x0 * W;
    const double c0y = r.top + (bottomUp ? (1.0 - m_pState->cut_y0) : m_pState->cut_y0) * H;
    const double c1x = r.left + m_pState->cut_x1 * W;
    const double c1y = r.top + (bottomUp ? (1.0 - m_pState->cut_y1) : m_pState->cut_y1) * H;

    if (std::hypot(a4pt.x - c0x, a4pt.y - c0y) <= 10.0)
    {
        outMode = DragMode::CutlineP0;
        return true;
    }
    if (std::hypot(a4pt.x - c1x, a4pt.y - c1y) <= 10.0)
    {
        outMode = DragMode::CutlineP1;
        return true;
    }

    const double dx = c1x - c0x;
    const double dy = c1y - c0y;
    const double len2 = dx * dx + dy * dy;
    if (len2 > 1.0)
    {
        const double t = (std::clamp)(((a4pt.x - c0x) * dx + (a4pt.y - c0y) * dy) / len2, 0.0, 1.0);
        const double px = c0x + t * dx;
        const double py = c0y + t * dy;
        if (std::hypot(a4pt.x - px, a4pt.y - py) <= 8.0)
        {
            outMode = DragMode::CutlineMove;
            return true;
        }
    }
    return false;
}

bool CDocCanvasView::ComputeA4Caliper2DHit(POINT a4pt, DragMode& outMode) const
{
    if (!m_pState || m_pState->caliper_mode != 1)
        return false;
    const RECT& r = m_pState->a4_2d_plot_rc;
    const int iW = r.right - r.left;
    const int iH = r.bottom - r.top;
    if (iW <= 8 || iH <= 8)
        return false;

    const double W = static_cast<double>(iW);
    const double H = static_cast<double>(iH);
    const bool bottomUp = (m_pState->layout_mode == 3);
    const double p0x = r.left + m_pState->cal2d_x0 * W;
    const double p0y = r.top + (bottomUp ? (1.0 - m_pState->cal2d_y0) : m_pState->cal2d_y0) * H;
    const double p1x = r.left + m_pState->cal2d_x1 * W;
    const double p1y = r.top + (bottomUp ? (1.0 - m_pState->cal2d_y1) : m_pState->cal2d_y1) * H;

    const double d0 = std::hypot(a4pt.x - p0x, a4pt.y - p0y);
    const double d1 = std::hypot(a4pt.x - p1x, a4pt.y - p1y);
    if (d0 <= 11.0 && d0 <= d1)
    {
        outMode = DragMode::Caliper2DP0;
        return true;
    }
    if (d1 <= 11.0)
    {
        outMode = DragMode::Caliper2DP1;
        return true;
    }
    return false;
}

bool CDocCanvasView::ComputeA4ProfileCaliperHit(POINT a4pt, DragMode& outMode) const
{
    if (!m_pState || m_pState->caliper_mode <= 0)
        return false;
    const RECT& pr = m_pState->a4_prof_plot_rc;
    const int pW = pr.right - pr.left;
    const int pH = pr.bottom - pr.top;
    if (pW <= 8 || pH <= 8)
        return false;
    if (a4pt.x < pr.left - 9 || a4pt.x > pr.right + 9 || a4pt.y < pr.top - 10 || a4pt.y > pr.bottom + 8)
        return false;

    auto pick_closest = [&](const std::pair<double, DragMode>* cands, int count, double tol) -> bool {
        double bestDist = tol + 1.0;
        DragMode bestMode = DragMode::None;
        for (int i = 0; i < count; ++i)
        {
            const double px = pr.left + (std::clamp)(cands[i].first, 0.0, 1.0) * static_cast<double>(pW);
            const double d = std::abs(static_cast<double>(a4pt.x) - px);
            if (d <= tol && d < bestDist)
            {
                bestDist = d;
                bestMode = cands[i].second;
            }
        }
        if (bestMode != DragMode::None)
        {
            outMode = bestMode;
            return true;
        }
        return false;
    };

    if (m_pState->caliper_mode == 1)
    {
        const std::pair<double, DragMode> cands[2] = {
            {m_pState->cal_c1, DragMode::CaliperDual1},
            {m_pState->cal_c2, DragMode::CaliperDual2}
        };
        return pick_closest(cands, 2, 8.0);
    }
    if (m_pState->caliper_mode == 2)
    {
        const std::pair<double, DragMode> cands[4] = {
            {m_pState->step_a1, DragMode::CaliperStepA1},
            {m_pState->step_a2, DragMode::CaliperStepA2},
            {m_pState->step_b1, DragMode::CaliperStepB1},
            {m_pState->step_b2, DragMode::CaliperStepB2}
        };
        return pick_closest(cands, 4, 8.0);
    }
    if (m_pState->caliper_mode == 3)
    {
        const std::pair<double, DragMode> cands[3] = {
            {m_pState->arc_x[0], DragMode::CaliperArc0},
            {m_pState->arc_x[1], DragMode::CaliperArc1},
            {m_pState->arc_x[2], DragMode::CaliperArc2}
        };
        return pick_closest(cands, 3, 9.0);
    }
    return false;
}

bool CDocCanvasView::HitTestLightOrbA4(POINT a4pt, UINT nFlags) const
{
    if (!m_pState)
        return false;
    if (m_pState->a4_light_orb_rc.right > m_pState->a4_light_orb_rc.left)
    {
        RECT orbHit = m_pState->a4_light_orb_rc;
        ::InflateRect(&orbHit, 2, 2);
        if (::PtInRect(&orbHit, a4pt))
            return true;
    }
    if ((nFlags & MK_SHIFT) && m_pState->a4_3d_plot_rc.right > m_pState->a4_3d_plot_rc.left &&
        ::PtInRect(&m_pState->a4_3d_plot_rc, a4pt))
    {
        return true;
    }
    return false;
}

bool CDocCanvasView::ComputeA4HyperBandHit(POINT a4pt, DragMode& outMode, bool allowInteriorPick) const
{
    if (!m_pState || m_pState->hyper_cube.empty())
        return false;
    const RECT& r = m_pState->a4_hyper_right_rc;
    const int pW = r.right - r.left;
    const int pH = r.bottom - r.top;
    if (pW <= 8 || pH <= 8)
        return false;
    if (a4pt.x < r.left - 8 || a4pt.x > r.right + 8 || a4pt.y < r.top - 10 || a4pt.y > r.bottom + 4)
        return false;

    const int nl = (std::max)(2, m_pState->hyper_cube.nl);
    const int blo = (std::clamp)(m_pState->hyper_cube.band_lo, 0, nl - 1);
    const int bhi = (std::clamp)((std::max)(blo, m_pState->hyper_cube.band_hi), blo, nl - 1);
    const double xlo = r.left + (static_cast<double>(blo) / static_cast<double>(nl - 1)) * static_cast<double>(pW);
    const double xhi = r.left + (static_cast<double>(bhi) / static_cast<double>(nl - 1)) * static_cast<double>(pW);
    const double dlo = std::abs(static_cast<double>(a4pt.x) - xlo);
    const double dhi = std::abs(static_cast<double>(a4pt.x) - xhi);
    if (dlo <= 9.0 && dlo <= dhi)
    {
        outMode = DragMode::HyperBandLo;
        return true;
    }
    if (dhi <= 9.0)
    {
        outMode = DragMode::HyperBandHi;
        return true;
    }
    if (allowInteriorPick && ::PtInRect(&r, a4pt))
    {
        outMode = (dlo <= dhi) ? DragMode::HyperBandLo : DragMode::HyperBandHi;
        return true;
    }
    return false;
}

void CDocCanvasView::UpdateHyperCursorFromA4Pt(POINT a4pt)
{
    if (!m_pState || m_pState->hyper_cube.empty())
        return;
    const RECT& r = m_pState->a4_hyper_left_rc;
    const double W = static_cast<double>((std::max<int>)(1, r.right - r.left));
    const double H = static_cast<double>((std::max<int>)(1, r.bottom - r.top));
    m_pState->hyper_cube.cursor_x = (std::clamp)(static_cast<double>(a4pt.x - r.left) / W, 0.0, 1.0);
    m_pState->hyper_cube.cursor_y = (std::clamp)(static_cast<double>(a4pt.y - r.top) / H, 0.0, 1.0);
    RefreshCanvas();
}

void CDocCanvasView::UpdateHyperBandFromA4Pt(POINT a4pt, DragMode mode)
{
    if (!m_pState || m_pState->hyper_cube.empty())
        return;
    const RECT& r = m_pState->a4_hyper_right_rc;
    const double W = static_cast<double>((std::max<int>)(1, r.right - r.left));
    const int nl = (std::max)(2, m_pState->hyper_cube.nl);
    const double frac = (std::clamp)(static_cast<double>(a4pt.x - r.left) / W, 0.0, 1.0);
    const int idx = (std::clamp)(static_cast<int>(std::llround(frac * static_cast<double>(nl - 1))), 0, nl - 1);
    int& blo = m_pState->hyper_cube.band_lo;
    int& bhi = m_pState->hyper_cube.band_hi;
    blo = (std::clamp)(blo, 0, nl - 1);
    bhi = (std::clamp)(bhi, blo, nl - 1);
    if (mode == DragMode::HyperBandLo)
        blo = (std::min)(idx, bhi);
    else
        bhi = (std::max)(idx, blo);
    RefreshCanvas();
}

void CDocCanvasView::UpdateColocWipeFromA4Pt(POINT a4pt)
{
    if (!m_pState)
        return;
    const RECT& r = m_pState->a4_coloc_plot_rc;
    const double W = static_cast<double>((std::max<int>)(1, r.right - r.left));
    m_pState->coloc_layer.wipe_x = (std::clamp)(static_cast<double>(a4pt.x - r.left) / W, 0.02, 0.98);
    RefreshCanvas();
}

bool CDocCanvasView::ComputeA4VolSmrHit(POINT a4pt, DragMode& outMode) const
{
    if (!m_pState)
        return false;
    const RECT& r = m_pState->a4_vol_plot_rc;
    const int iW = r.right - r.left;
    const int iH = r.bottom - r.top;
    if (iW <= 8 || iH <= 8)
        return false;
    if (a4pt.y < r.top - 14 || a4pt.y > r.bottom + 4 ||
        a4pt.x < r.left - 8 || a4pt.x > r.right + 8)
    {
        return false;
    }
    const double W = static_cast<double>(iW);
    const double p_cut = (std::clamp)(m_pState->vol_smr1_pct, 1.0, 95.0);
    const double q_cut = (std::clamp)(m_pState->vol_smr2_pct, p_cut + 4.0, 99.0);
    const double x1 = r.left + (p_cut / 100.0) * W;
    const double x2 = r.left + (q_cut / 100.0) * W;
    const double d1 = std::abs(static_cast<double>(a4pt.x) - x1);
    const double d2 = std::abs(static_cast<double>(a4pt.x) - x2);
    if (d1 <= 8.0 && (d1 <= d2 || d2 > 8.0))
    {
        outMode = DragMode::VolSmr1;
        return true;
    }
    if (d2 <= 8.0)
    {
        outMode = DragMode::VolSmr2;
        return true;
    }
    return false;
}

bool CDocCanvasView::HitTestA4Colorbar(POINT a4pt, int& outHandle, RECT& outBarRc, bool* outInsideZone) const
{
    outHandle = m11::lut::kHandleNone;
    outBarRc = RECT{0, 0, 0, 0};
    if (outInsideZone) *outInsideZone = false;
    if (!m_pState)
        return false;

    const RECT candidates[2] = { m_pState->a4_2d_colorbar_rc, m_pState->a4_3d_colorbar_rc };
    for (const RECT& rc : candidates)
    {
        if (rc.right <= rc.left || rc.bottom <= rc.top)
            continue;
        bool inside = false;
        const m11::lut::ColorbarHandle h = m11::lut::HitTestColorbar(
            rc, a4pt, m_pState->colorbar, m_pState->palette_idx, &inside
        );
        if (inside)
        {
            outHandle = static_cast<int>(h);
            outBarRc = rc;
            if (outInsideZone) *outInsideZone = true;
            return (h != m11::lut::kHandleNone);
        }
    }
    return false;
}

void CDocCanvasView::UpdateCrosshairFrom2DA4Pt(POINT a4pt)
{
    if (!m_pState)
        return;
    const RECT& r = m_pState->a4_2d_plot_rc;
    const double W = static_cast<double>((std::max<int>)(1, r.right - r.left));
    const double H = static_cast<double>((std::max<int>)(1, r.bottom - r.top));
    const bool bottomUp = (m_pState->layout_mode == 3);
    const double nx = (std::clamp)(static_cast<double>(a4pt.x - r.left) / W, 0.0, 1.0);
    const double rawY = static_cast<double>(a4pt.y - r.top) / H;
    const double ny = (std::clamp)(bottomUp ? (1.0 - rawY) : rawY, 0.0, 1.0);
    m_pState->cursor_norm_x = nx;
    m_pState->cursor_norm_y = ny;
    if (m_pHost)
        m_pHost->OnCanvasCursorPointChanged(nx, ny);
}

void CDocCanvasView::UpdateScrubFromProfileA4Pt(POINT a4pt)
{
    if (!m_pState)
        return;
    const RECT& pr = m_pState->a4_prof_plot_rc;
    const double pW = static_cast<double>((std::max<int>)(1, pr.right - pr.left));
    const double xmax_full = (m_pResults && !m_pResults->prof_study.x_um.empty())
                           ? (std::max)(m_pResults->prof_study.x_um.back(), 1e-6)
                           : 500.0;
    double x_lo = 0.0, x_hi = xmax_full;
    if (m_pState->prof_zoom_enabled)
    {
        const double zlo = (std::clamp)(m_pState->prof_zoom_x0_um, 0.0, xmax_full);
        const double zhi = (std::clamp)(m_pState->prof_zoom_x1_um, 0.0, xmax_full);
        if (zhi > zlo + 1e-3)
        {
            x_lo = zlo;
            x_hi = zhi;
        }
    }
    const double frac = (std::clamp)(static_cast<double>(a4pt.x - pr.left) / pW, 0.0, 1.0);
    const double u_um = x_lo + frac * (x_hi - x_lo);
    const double t = (std::clamp)(u_um / xmax_full, 0.0, 1.0);
    const double nx = (std::clamp)(m_pState->cut_x0 + t * (m_pState->cut_x1 - m_pState->cut_x0), 0.0, 1.0);
    const double ny = (std::clamp)(m_pState->cut_y0 + t * (m_pState->cut_y1 - m_pState->cut_y0), 0.0, 1.0);
    m_pState->cursor_norm_x = nx;
    m_pState->cursor_norm_y = ny;
    if (m_pHost)
        m_pHost->OnCanvasCursorPointChanged(nx, ny);
}

void CDocCanvasView::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    const int W = rc.Width();
    const int H = rc.Height();
    if (W <= 0 || H <= 0)
        return;

    if (!m_pState || !m_pGrid || !m_pResults)
    {
        m11::detail::paint_double_buffered(dc.GetSafeHdc(), W, H, [](Gdiplus::Graphics& g) {
            Gdiplus::SolidBrush bg(Gdiplus::Color(255, 13, 32, 46));
            g.FillRectangle(&bg, 0, 0, 4096, 4096);
        });
        return;
    }

    m11::detail::paint_double_buffered(dc.GetSafeHdc(), W, H, [&](Gdiplus::Graphics& g) {
        m11::render_a4_document_composite(g, W, H, *m_pState, *m_pGrid, *m_pResults, true);
    });
}

BOOL CDocCanvasView::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
    if (nHitTest == HTCLIENT && m_pState)
    {
        if (m_dragMode == DragMode::Pan || ((::GetKeyState(VK_SPACE) & 0x8000) != 0 && m_dragMode == DragMode::None))
        {
            ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
            return TRUE;
        }
        CPoint pt;
        ::GetCursorPos(&pt);
        ScreenToClient(&pt);
        const m11::A4SheetMetrics m = GetSheetMetrics();
        if (!m_pState->doc_locked)
        {
            if (m_pState->selected_annot_idx >= 0 &&
                m_pState->selected_annot_idx < static_cast<int>(m_pState->annotations.size()))
            {
                const auto& selAnn = m_pState->annotations[static_cast<size_t>(m_pState->selected_annot_idx)];
                if (selAnn.kind == 3 && m11::HitTestCalloutTip(selAnn, *m_pState, m, pt, 8))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
                    return TRUE;
                }
                const RECT arc = m11::annot_pixel_rect(m, selAnn);
                const int h = m11::hit_test_8_handles(arc, pt, 8);
                if (h >= 0)
                {
                    ::SetCursor(::LoadCursor(nullptr, m11::cursor_for_handle(h)));
                    return TRUE;
                }
            }
            if (HitTestAnnotIndex(m, pt) >= 0)
            {
                ::SetCursor(::LoadCursor(nullptr, IDC_SIZEALL));
                return TRUE;
            }
        }
        if (HitTestQuickMaxBtn(m, pt) >= 0)
        {
            ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
            return TRUE;
        }

        if (!m_pState->doc_locked)
        {
            {
                const POINT cbA4 = m_pState->client_to_a4_pt(pt, m);
                int cbHandle = m11::lut::kHandleNone;
                RECT cbBarRc{};
                if (HitTestA4Colorbar(cbA4, cbHandle, cbBarRc) && cbHandle >= 0)
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_SIZENS));
                    return TRUE;
                }
            }

            if (!m_pState->fullscreen_frame)
            {
                for (int i = static_cast<int>(m_pState->frames.size()) - 1; i >= 0; --i)
                {
                    const auto& f = m_pState->frames[static_cast<size_t>(i)];
                    if (!f.visible) continue;
                    if (i == m_pState->active_frame_idx || f.selected || i == m_pState->hovered_frame_idx)
                    {
                        const RECT frc = m11::frame_pixel_rect(m, f);
                        const int h = m11::hit_test_8_handles(frc, pt, 8);
                        if (h >= 0)
                        {
                            ::SetCursor(::LoadCursor(nullptr, m11::cursor_for_handle(h)));
                            return TRUE;
                        }
                    }
                }
                const POINT a4pt = m_pState->client_to_a4_pt(pt, m);
                const UINT keyFlags = (::GetKeyState(VK_SHIFT) < 0) ? MK_SHIFT : 0u;
                if (HitTestLightOrbA4(a4pt, keyFlags))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
                    return TRUE;
                }
                if (m_pState->a4_prof_zoom_btn_rc.right > m_pState->a4_prof_zoom_btn_rc.left &&
                    ::PtInRect(&m_pState->a4_prof_zoom_btn_rc, a4pt))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
                    return TRUE;
                }
                DragMode profCalMode = DragMode::None;
                if (ComputeA4ProfileCaliperHit(a4pt, profCalMode))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_SIZEWE));
                    return TRUE;
                }
                DragMode cal2dMode = DragMode::None;
                if (ComputeA4Caliper2DHit(a4pt, cal2dMode))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_SIZEALL));
                    return TRUE;
                }
                DragMode cutHitMode = DragMode::None;
                if (ComputeA4CutlineHit(a4pt, cutHitMode))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_SIZEALL));
                    return TRUE;
                }
                DragMode hyperBandMode = DragMode::None;
                if (ComputeA4HyperBandHit(a4pt, hyperBandMode, false))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_SIZEWE));
                    return TRUE;
                }
                if (m_pState->coloc_layer.active && m_pState->coloc_layer.wipe_mode &&
                    m_pState->a4_coloc_plot_rc.right > m_pState->a4_coloc_plot_rc.left &&
                    ::PtInRect(&m_pState->a4_coloc_plot_rc, a4pt))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_SIZEWE));
                    return TRUE;
                }
                DragMode volSmrMode = DragMode::None;
                if (ComputeA4VolSmrHit(a4pt, volSmrMode))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_SIZEWE));
                    return TRUE;
                }
                int roiFrame = -1;
                int roiMode = -1;
                if (HitTest2DRoi(m, pt, roiFrame, roiMode))
                {
                    if (roiMode == 0 || roiMode == 2)
                        ::SetCursor(::LoadCursor(nullptr, IDC_SIZENWSE));
                    else if (roiMode == 1 || roiMode == 3)
                        ::SetCursor(::LoadCursor(nullptr, IDC_SIZENESW));
                    else
                        ::SetCursor(::LoadCursor(nullptr, IDC_SIZEALL));
                    return TRUE;
                }
                if (m_pState->free_cutline_armed && m_pGrid && m_pGrid->ny > 1 &&
                    m_pState->a4_2d_plot_rc.right > m_pState->a4_2d_plot_rc.left &&
                    ::PtInRect(&m_pState->a4_2d_plot_rc, a4pt))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_CROSS));
                    return TRUE;
                }
                if ((m_pState->a4_2d_plot_rc.right > m_pState->a4_2d_plot_rc.left &&
                     ::PtInRect(&m_pState->a4_2d_plot_rc, a4pt)) ||
                    (m_pState->a4_prof_plot_rc.right > m_pState->a4_prof_plot_rc.left &&
                     ::PtInRect(&m_pState->a4_prof_plot_rc, a4pt)) ||
                    (m_pState->a4_hyper_left_rc.right > m_pState->a4_hyper_left_rc.left &&
                     ::PtInRect(&m_pState->a4_hyper_left_rc, a4pt)) ||
                    (m_pState->a4_hyper_right_rc.right > m_pState->a4_hyper_right_rc.left &&
                     ::PtInRect(&m_pState->a4_hyper_right_rc, a4pt)))
                {
                    ::SetCursor(::LoadCursor(nullptr, IDC_CROSS));
                    return TRUE;
                }
                const int hitF = HitTestFrameIndex(m, pt);
                if (hitF >= 0)
                {
                    const RECT frc = m11::frame_pixel_rect(m, m_pState->frames[static_cast<size_t>(hitF)]);
                    if (m11::hit_test_frame_move_zone(frc, pt))
                    {
                        ::SetCursor(::LoadCursor(nullptr, IDC_SIZEALL));
                        return TRUE;
                    }
                }
            }
        }
    }
    return CWnd::OnSetCursor(pWnd, nHitTest, message);
}

void CDocCanvasView::OnLButtonDown(UINT nFlags, CPoint point)
{
    SetFocus();
    struct DragStateSync {
        const DragMode& mode;
        m11::CanvasViewState*& st;
        ~DragStateSync() { if (st) st->runtime_interactive_drag = (mode != DragMode::None); }
    } dragStateSync{ m_dragMode, m_pState };
    if (!m_pState || !m_pGrid)
    {
        CWnd::OnLButtonDown(nFlags, point);
        return;
    }

    const m11::A4SheetMetrics m = GetSheetMetrics();

    if (m.sb_size > 0 && ::PtInRect(&m.vscroll_track, point))
    {
        if (m.max_scroll_y > 0)
        {
            if (!::PtInRect(&m.vscroll_thumb, point))
            {
                const int trackH = (std::max<int>)(1, m.vscroll_track.bottom - m.vscroll_track.top);
                const double frac = (std::clamp)(
                    static_cast<double>(point.y - m.vscroll_track.top) / trackH, 0.0, 1.0
                );
                m_pState->scroll_y = frac * m.max_scroll_y;
                RefreshCanvas();
            }
            m_dragMode = DragMode::VScroll;
            m_dragStartPt = point;
            m_origScrollY = m_pState->scroll_y;
            SetCapture();
        }
        return;
    }
    if (m.sb_size > 0 && ::PtInRect(&m.hscroll_track, point))
    {
        if (m.max_scroll_x > 0)
        {
            if (!::PtInRect(&m.hscroll_thumb, point))
            {
                const int trackW = (std::max<int>)(1, m.hscroll_track.right - m.hscroll_track.left);
                const double frac = (std::clamp)(
                    static_cast<double>(point.x - m.hscroll_track.left) / trackW, 0.0, 1.0
                );
                m_pState->scroll_x = frac * m.max_scroll_x;
                RefreshCanvas();
            }
            m_dragMode = DragMode::HScroll;
            m_dragStartPt = point;
            m_origScrollX = m_pState->scroll_x;
            SetCapture();
        }
        return;
    }

    if ((::GetKeyState(VK_SPACE) & 0x8000) != 0)
    {
        m_dragMode = DragMode::Pan;
        m_dragStartPt = point;
        m_origScrollX = m_pState->scroll_x;
        m_origScrollY = m_pState->scroll_y;
        SetCapture();
        ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
        return;
    }

    if (!m_pState->doc_locked && m_pState->selected_annot_idx >= 0 &&
        m_pState->selected_annot_idx < static_cast<int>(m_pState->annotations.size()))
    {
        const int selA = m_pState->selected_annot_idx;
        const auto& ann = m_pState->annotations[static_cast<size_t>(selA)];
        if (ann.kind == 3 && m11::HitTestCalloutTip(ann, *m_pState, m, point, 8))
        {
            m_dragMode = DragMode::DragCalloutTip;
            m_dragIdx = selA;
            m_dragStartPt = point;
            m_origCalloutTip[0] = ann.target_nx;
            m_origCalloutTip[1] = ann.target_ny;
            m_dragUndoPushed = false;
            SetCapture();
            return;
        }
        const RECT arc = m11::annot_pixel_rect(m, ann);
        const int h = m11::hit_test_8_handles(arc, point, 8);
        if (h >= 0)
        {
            m_dragMode = DragMode::ResizeAnnot;
            m_dragIdx = selA;
            m_dragHandle = h;
            m_dragStartPt = point;
            m_origRect[0] = ann.norm_x;
            m_origRect[1] = ann.norm_y;
            m_origRect[2] = ann.norm_w;
            m_origRect[3] = ann.norm_h;
            SetCapture();
            return;
        }
    }

    if (!m_pState->doc_locked)
    {
        const int hitAnnot = HitTestAnnotIndex(m, point);
        if (hitAnnot >= 0)
        {
            m_pState->selected_annot_idx = hitAnnot;
            if (m_pHost) m_pHost->OnCanvasAnnotationSelected(hitAnnot);
            const auto& ann = m_pState->annotations[static_cast<size_t>(hitAnnot)];
            m_dragMode = DragMode::MoveAnnot;
            m_dragIdx = hitAnnot;
            m_dragStartPt = point;
            m_origRect[0] = ann.norm_x;
            m_origRect[1] = ann.norm_y;
            m_origRect[2] = ann.norm_w;
            m_origRect[3] = ann.norm_h;
            SetCapture();
            RefreshCanvas();
            return;
        }
    }

    {
        const int qHit = HitTestQuickMaxBtn(m, point);
        if (qHit >= 0)
        {
            ToggleQuickMaxFrame(qHit);
            return;
        }
    }

    if (m_pState->doc_locked)
    {
        CWnd::OnLButtonDown(nFlags, point);
        return;
    }

    if (m_pState->selected_annot_idx != -1)
    {
        m_pState->selected_annot_idx = -1;
        if (m_pHost) m_pHost->OnCanvasAnnotationSelected(-1);
    }

    if (!m_pState->doc_locked)
    {
        const POINT cbA4 = m_pState->client_to_a4_pt(point, m);
        int cbHandle = m11::lut::kHandleNone;
        RECT cbBarRc{};
        if (HitTestA4Colorbar(cbA4, cbHandle, cbBarRc) && cbHandle >= 0)
        {
            m_dragMode = DragMode::ColorbarHandle;
            m_dragHandle = cbHandle;
            m_dragCbBarRc = cbBarRc;
            m_dragUndoPushed = false;
            SetCapture();
            RefreshCanvas();
            return;
        }
    }

    if (!m_pState->doc_locked && !m_pState->fullscreen_frame)
    {
        for (int i = static_cast<int>(m_pState->frames.size()) - 1; i >= 0; --i)
        {
            const auto& f = m_pState->frames[static_cast<size_t>(i)];
            if (!f.visible) continue;
            if (i == m_pState->active_frame_idx || f.selected || i == m_pState->hovered_frame_idx)
            {
                const RECT frc = m11::frame_pixel_rect(m, f);
                const int h = m11::hit_test_8_handles(frc, point, 8);
                if (h >= 0)
                {
                    SelectFrameIndex(i);
                    m_dragMode = DragMode::ResizeFrame;
                    m_dragIdx = i;
                    m_dragHandle = h;
                    m_dragStartPt = point;
                    m_origRect[0] = f.nx;
                    m_origRect[1] = f.ny;
                    m_origRect[2] = f.nw;
                    m_origRect[3] = f.nh;
                    SetCapture();
                    RefreshCanvas();
                    return;
                }
            }
        }
    }

    const int hitFrame = HitTestFrameIndex(m, point);

    if (!m_pState->doc_locked)
    {
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);

        if (HitTestLightOrbA4(a4pt, nFlags))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = DragMode::LightOrb;
            m_dragIdx = hitFrame;
            m_lastMousePt = point;
            SetCapture();
            RefreshCanvas();
            return;
        }

        if (m_pState->a4_prof_zoom_btn_rc.right > m_pState->a4_prof_zoom_btn_rc.left &&
            ::PtInRect(&m_pState->a4_prof_zoom_btn_rc, a4pt))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            if (m_pHost) m_pHost->OnCanvasBeforeInteractiveChange();
            m_pState->prof_zoom_enabled = !m_pState->prof_zoom_enabled;
            RefreshCanvas();
            return;
        }

        DragMode profCalMode = DragMode::None;
        if (ComputeA4ProfileCaliperHit(a4pt, profCalMode))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = profCalMode;
            m_dragIdx = hitFrame;
            SetCapture();
            RefreshCanvas();
            return;
        }

        DragMode cal2dMode = DragMode::None;
        if (ComputeA4Caliper2DHit(a4pt, cal2dMode))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = cal2dMode;
            m_dragIdx = hitFrame;
            SetCapture();
            RefreshCanvas();
            return;
        }

        DragMode cutHitMode = DragMode::None;
        if (m_pState->cursor_active && !m_pGrid->empty() && m_pGrid->ny > 1 &&
            ComputeA4CutlineHit(a4pt, cutHitMode))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = cutHitMode;
            m_dragIdx = hitFrame;
            m_dragStartPt = point;
            m_dragStartA4 = a4pt;
            m_origCut[0] = m_pState->cut_x0;
            m_origCut[1] = m_pState->cut_y0;
            m_origCut[2] = m_pState->cut_x1;
            m_origCut[3] = m_pState->cut_y1;
            SetCapture();
            RefreshCanvas();
            return;
        }

        if (m_pState->a4_fv_map_rc.right > m_pState->a4_fv_map_rc.left &&
            ::PtInRect(&m_pState->a4_fv_map_rc, a4pt) &&
            m_pResults && m_pResults->force_vol_study.valid &&
            m_pResults->force_vol_study.nx > 0 && m_pResults->force_vol_study.ny > 0)
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            const RECT& rc = m_pState->a4_fv_map_rc;
            const double u = static_cast<double>(a4pt.x - rc.left) / static_cast<double>((std::max<LONG>)(1, rc.right - rc.left));
            const double v = static_cast<double>(a4pt.y - rc.top) / static_cast<double>((std::max<LONG>)(1, rc.bottom - rc.top));
            const int ix = (std::clamp)(static_cast<int>(u * m_pResults->force_vol_study.nx), 0, m_pResults->force_vol_study.nx - 1);
            const int iy = (std::clamp)(static_cast<int>(v * m_pResults->force_vol_study.ny), 0, m_pResults->force_vol_study.ny - 1);
            if (m_pHost) m_pHost->OnCanvasForceVolumePixelChanged(ix, iy);
            return;
        }

        if (m_pResults && m_pResults->tomo_study.valid &&
            m_pResults->tomo_study.nx > 0 && m_pResults->tomo_study.ny > 0 && m_pResults->tomo_study.nz > 0)
        {
            const auto& tc = m_pResults->tomo_study;
            int sx = tc.slice_x, sy = tc.slice_y, sz = tc.slice_z;
            bool hitTomo = false;
            if (m_pState->a4_tomo_xy_rc.right > m_pState->a4_tomo_xy_rc.left && ::PtInRect(&m_pState->a4_tomo_xy_rc, a4pt))
            {
                const RECT& rc = m_pState->a4_tomo_xy_rc;
                const double u = static_cast<double>(a4pt.x - rc.left) / static_cast<double>((std::max<LONG>)(1, rc.right - rc.left));
                const double v = static_cast<double>(a4pt.y - rc.top) / static_cast<double>((std::max<LONG>)(1, rc.bottom - rc.top));
                sx = (std::clamp)(static_cast<int>(u * tc.nx), 0, tc.nx - 1);
                sy = (std::clamp)(static_cast<int>(v * tc.ny), 0, tc.ny - 1);
                hitTomo = true;
            }
            else if (m_pState->a4_tomo_xz_rc.right > m_pState->a4_tomo_xz_rc.left && ::PtInRect(&m_pState->a4_tomo_xz_rc, a4pt))
            {
                const RECT& rc = m_pState->a4_tomo_xz_rc;
                const double u = static_cast<double>(a4pt.x - rc.left) / static_cast<double>((std::max<LONG>)(1, rc.right - rc.left));
                const double v = static_cast<double>(a4pt.y - rc.top) / static_cast<double>((std::max<LONG>)(1, rc.bottom - rc.top));
                sx = (std::clamp)(static_cast<int>(u * tc.nx), 0, tc.nx - 1);
                sz = (std::clamp)(static_cast<int>(v * tc.nz), 0, tc.nz - 1);
                hitTomo = true;
            }
            else if (m_pState->a4_tomo_yz_rc.right > m_pState->a4_tomo_yz_rc.left && ::PtInRect(&m_pState->a4_tomo_yz_rc, a4pt))
            {
                const RECT& rc = m_pState->a4_tomo_yz_rc;
                const double u = static_cast<double>(a4pt.x - rc.left) / static_cast<double>((std::max<LONG>)(1, rc.right - rc.left));
                const double v = static_cast<double>(a4pt.y - rc.top) / static_cast<double>((std::max<LONG>)(1, rc.bottom - rc.top));
                sy = (std::clamp)(static_cast<int>(u * tc.ny), 0, tc.ny - 1);
                sz = (std::clamp)(static_cast<int>(v * tc.nz), 0, tc.nz - 1);
                hitTomo = true;
            }
            if (hitTomo)
            {
                if (hitFrame >= 0) SelectFrameIndex(hitFrame);
                if (m_pHost) m_pHost->OnCanvasTomographySliceChanged(sx, sy, sz);
                return;
            }
        }

        if (m_pState->show_2d_roi_stats && !m_pGrid->empty() && m_pGrid->ny > 1)
        {
            int roiFrame = -1;
            int roiMode = -1;
            RECT roiPlotRc{};
            if (HitTest2DRoi(m, point, roiFrame, roiMode, &roiPlotRc))
            {
                SelectFrameIndex(roiFrame);
                double u0 = (std::clamp)(m_pState->roi_nx0, 0.0, 1.0);
                double v0 = (std::clamp)(m_pState->roi_ny0, 0.0, 1.0);
                double u1 = (std::clamp)(m_pState->roi_nx1, 0.0, 1.0);
                double v1 = (std::clamp)(m_pState->roi_ny1, 0.0, 1.0);
                if (u0 > u1) std::swap(u0, u1);
                if (v0 > v1) std::swap(v0, v1);
                m_origRoi[0] = u0;
                m_origRoi[1] = v0;
                m_origRoi[2] = u1;
                m_origRoi[3] = v1;
                m_dragMode = (roiMode < 4) ? DragMode::RoiResize : DragMode::RoiMove;
                m_dragHandle = roiMode;
                m_dragIdx = roiFrame;
                m_dragStartPt = point;
                m_dragRoiPlotRc = roiPlotRc;
                m_dragUndoPushed = false;
                NotifyInteractiveChangeOnce();
                SetCapture();
                RefreshCanvas();
                return;
            }
        }

        if (m_pState->a4_2d_plot_rc.right > m_pState->a4_2d_plot_rc.left &&
            ::PtInRect(&m_pState->a4_2d_plot_rc, a4pt) && !m_pGrid->empty())
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            if (m_pState->free_cutline_armed && m_pGrid->ny > 1)
            {
                const RECT& r = m_pState->a4_2d_plot_rc;
                const bool bottomUp = (m_pState->layout_mode == 3);
                const double nx = (std::clamp)(static_cast<double>(a4pt.x - r.left) / static_cast<double>((std::max<int>)(1, r.right - r.left)), 0.0, 1.0);
                const double rawY = static_cast<double>(a4pt.y - r.top) / static_cast<double>((std::max<int>)(1, r.bottom - r.top));
                const double ny = (std::clamp)(bottomUp ? (1.0 - rawY) : rawY, 0.0, 1.0);
                m_pState->free_cutline_dragging = true;
                m_pState->free_drag_x0 = nx;
                m_pState->free_drag_y0 = ny;
                m_pState->free_drag_x1 = nx;
                m_pState->free_drag_y1 = ny;
                m_dragMode = DragMode::FreeCutlineDrag;
                m_dragIdx = (hitFrame >= 0) ? hitFrame : 0;
                SetCapture();
                RefreshCanvas();
                return;
            }
            if (m_pState->layout_mode == 3)
            {
                m_dragMode = DragMode::Crosshair2D;
                m_dragIdx = hitFrame;
                UpdateCrosshairFrom2DA4Pt(a4pt);
                SetCapture();
                return;
            }
            else if (m_pGrid->ny > 1)
            {
                m_dragMode = DragMode::Cutline2D;
                m_dragIdx = (hitFrame >= 0) ? hitFrame : 0;
                m_dragUndoPushed = false;
                NotifyInteractiveChangeOnce();
                SetCapture();
                ApplyCutlineAtPoint(GetEffectiveFrameRect(m, m_dragIdx), point, nFlags);
                RefreshCanvas();
                return;
            }
        }

        if (m_pState->a4_prof_plot_rc.right > m_pState->a4_prof_plot_rc.left &&
            ::PtInRect(&m_pState->a4_prof_plot_rc, a4pt))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = DragMode::ProfileScrub;
            m_dragIdx = hitFrame;
            UpdateScrubFromProfileA4Pt(a4pt);
            SetCapture();
            return;
        }

        if (m_pState->a4_hyper_left_rc.right > m_pState->a4_hyper_left_rc.left &&
            ::PtInRect(&m_pState->a4_hyper_left_rc, a4pt))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = DragMode::HyperCursor2D;
            m_dragIdx = hitFrame;
            UpdateHyperCursorFromA4Pt(a4pt);
            SetCapture();
            return;
        }

        DragMode hyperBandMode = DragMode::None;
        if (ComputeA4HyperBandHit(a4pt, hyperBandMode, true))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = hyperBandMode;
            m_dragIdx = hitFrame;
            m_dragUndoPushed = false;
            NotifyInteractiveChangeOnce();
            UpdateHyperBandFromA4Pt(a4pt, hyperBandMode);
            SetCapture();
            return;
        }

        if (m_pState->coloc_layer.active && m_pState->coloc_layer.wipe_mode &&
            m_pState->a4_coloc_plot_rc.right > m_pState->a4_coloc_plot_rc.left &&
            ::PtInRect(&m_pState->a4_coloc_plot_rc, a4pt))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = DragMode::ColocWipe;
            m_dragIdx = hitFrame;
            m_dragUndoPushed = false;
            NotifyInteractiveChangeOnce();
            UpdateColocWipeFromA4Pt(a4pt);
            SetCapture();
            return;
        }

        DragMode volSmrMode = DragMode::None;
        if (ComputeA4VolSmrHit(a4pt, volSmrMode))
        {
            if (hitFrame >= 0) SelectFrameIndex(hitFrame);
            m_dragMode = volSmrMode;
            m_dragIdx = hitFrame;
            m_dragUndoPushed = false;
            SetCapture();
            RefreshCanvas();
            return;
        }
    }

    if (hitFrame >= 0)
    {
        const bool shiftHeld = ((nFlags & MK_SHIFT) != 0) || ((::GetKeyState(VK_SHIFT) & 0x8000) != 0);
        auto& hitF = m_pState->frames[static_cast<size_t>(hitFrame)];

        if (shiftHeld)
        {
            hitF.selected = !hitF.selected;
            if (hitF.selected)
            {
                m_pState->active_frame_idx = hitFrame;
            }
            else if (m_pState->active_frame_idx == hitFrame)
            {
                m_pState->active_frame_idx = -1;
                for (size_t i = 0; i < m_pState->frames.size(); ++i)
                {
                    if (m_pState->frames[i].visible && m_pState->frames[i].selected)
                    {
                        m_pState->active_frame_idx = static_cast<int>(i);
                        break;
                    }
                }
            }
            m_pState->sync_legacy_from_frames();
            if (m_pHost)
                m_pHost->OnCanvasGeometryChanged();
            RefreshCanvas();
            return;
        }

        int selVisCount = 0;
        for (const auto& fr : m_pState->frames)
        {
            if (fr.visible && fr.selected)
                ++selVisCount;
        }
        if (hitF.selected && selVisCount >= 2)
        {
            m_pState->active_frame_idx = hitFrame;
            m_pState->sync_legacy_from_frames();
        }
        else
        {
            SelectFrameIndex(hitFrame);
        }

        if (m_pState->doc_locked)
        {
            RefreshCanvas();
            return;
        }
        const auto& f = m_pState->frames[static_cast<size_t>(hitFrame)];
        const RECT frc = GetEffectiveFrameRect(m, hitFrame);

        if (!m_pState->fullscreen_frame &&
            m11::hit_test_frame_move_zone(frc, point))
        {
            m_dragMode = DragMode::MoveFrame;
            m_dragIdx = hitFrame;
            m_dragStartPt = point;
            m_origRect[0] = f.nx;
            m_origRect[1] = f.ny;
            m_origRect[2] = f.nw;
            m_origRect[3] = f.nh;
            m_origMultiFrames.clear();
            for (size_t i = 0; i < m_pState->frames.size(); ++i)
            {
                const auto& fr = m_pState->frames[i];
                if (fr.visible && fr.selected)
                    m_origMultiFrames.push_back({ i, fr.nx, fr.ny });
            }
            if (m_origMultiFrames.empty())
                m_origMultiFrames.push_back({ static_cast<size_t>(hitFrame), f.nx, f.ny });
            SetCapture();
            RefreshCanvas();
            return;
        }

        if (f.kind == 1)
        {
            if ((nFlags & MK_SHIFT) != 0)
            {
                m_dragMode = DragMode::Pan3D;
                m_dragIdx = hitFrame;
                m_dragUndoPushed = false;
                m_lastMousePt = point;
                SetCapture();
                RefreshCanvas();
                return;
            }
            m_dragMode = DragMode::Orbit3D;
            m_dragIdx = hitFrame;
            m_lastMousePt = point;
            SetCapture();
        }
        else if (f.kind == 23)
        {
            if (m_pState->shell_zoom <= 0.0)
            {
                m_pState->shell_yaw = std::isfinite(m_pState->rot_yaw) ? m_pState->rot_yaw : 0.62;
                m_pState->shell_pitch = std::isfinite(m_pState->rot_pitch) ? m_pState->rot_pitch : 0.56;
                m_pState->shell_zoom = (std::isfinite(m_pState->zoom_3d) && m_pState->zoom_3d > 0.0)
                    ? (std::clamp)(m_pState->zoom_3d, 0.4, 3.5) : 1.0;
            }
            m_dragMode = DragMode::OrbitShellCad;
            m_dragIdx = hitFrame;
            m_lastMousePt = point;
            SetCapture();
        }
        RefreshCanvas();
        return;
    }

    RefreshCanvas();
    CWnd::OnLButtonDown(nFlags, point);
}

void CDocCanvasView::OnMButtonDown(UINT nFlags, CPoint point)
{
    SetFocus();
    struct DragStateSync {
        const DragMode& mode;
        m11::CanvasViewState*& st;
        ~DragStateSync() { if (st) st->runtime_interactive_drag = (mode != DragMode::None); }
    } dragStateSync{ m_dragMode, m_pState };
    if (m_pState)
    {
        const bool spaceHeld = (::GetKeyState(VK_SPACE) & 0x8000) != 0;
        if (!spaceHeld && !m_pState->doc_locked && m_pState->a4_3d_plot_rc.right > m_pState->a4_3d_plot_rc.left)
        {
            const m11::A4SheetMetrics m = GetSheetMetrics();
            const POINT a4pt = m_pState->client_to_a4_pt(point, m);
            const int hitF = HitTestFrameIndex(m, point);
            const bool in3dPlot = ::PtInRect(&m_pState->a4_3d_plot_rc, a4pt);
            const bool on3dFrame = (hitF >= 0 && hitF < static_cast<int>(m_pState->frames.size()) &&
                                    m_pState->frames[static_cast<size_t>(hitF)].kind == 1);
            if (in3dPlot || on3dFrame)
            {
                if (hitF >= 0) SelectFrameIndex(hitF);
                m_dragMode = DragMode::Pan3D;
                m_dragIdx = hitF;
                m_dragUndoPushed = false;
                m_lastMousePt = point;
                SetCapture();
                RefreshCanvas();
                return;
            }
        }
        m_dragMode = DragMode::Pan;
        m_dragStartPt = point;
        m_origScrollX = m_pState->scroll_x;
        m_origScrollY = m_pState->scroll_y;
        SetCapture();
        ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
    }
    CWnd::OnMButtonDown(nFlags, point);
}

void CDocCanvasView::OnMButtonUp(UINT nFlags, CPoint point)
{
    if (m_dragMode == DragMode::Pan || m_dragMode == DragMode::Pan3D)
    {
        EndDrag();
        m_dragUndoPushed = false;
        ClearInteractiveDragAndRefresh();
    }
    CWnd::OnMButtonUp(nFlags, point);
}

void CDocCanvasView::OnMouseMove(UINT nFlags, CPoint point)
{
    if (!m_pState || !m_pGrid)
    {
        CWnd::OnMouseMove(nFlags, point);
        return;
    }

    // Coalesce queued WM_MOUSEMOVE events with identical button/modifier flags
    MSG qmsg{};
    while (::PeekMessage(&qmsg, m_hWnd, WM_MOUSEMOVE, WM_MOUSEMOVE, PM_NOREMOVE))
    {
        if (static_cast<UINT>(qmsg.wParam) != nFlags)
            break;
        if (!::PeekMessage(&qmsg, m_hWnd, WM_MOUSEMOVE, WM_MOUSEMOVE, PM_REMOVE))
            break;
        point.x = static_cast<int>(static_cast<short>(LOWORD(qmsg.lParam)));
        point.y = static_cast<int>(static_cast<short>(HIWORD(qmsg.lParam)));
    }

    struct ScopedMouseMoveFlag {
        bool& flag;
        explicit ScopedMouseMoveFlag(bool& f) : flag(f) { flag = true; }
        ~ScopedMouseMoveFlag() { flag = false; }
    } mouseMoveScope(m_inMouseMove);

    const m11::A4SheetMetrics m = GetSheetMetrics();

    switch (m_dragMode)
    {
    case DragMode::VScroll: {
        const int trackH = (std::max<int>)(1, m.vscroll_track.bottom - m.vscroll_track.top);
        const int thumbH = (std::max<int>)(1, m.vscroll_thumb.bottom - m.vscroll_thumb.top);
        const int span = (std::max<int>)(1, trackH - thumbH);
        const int dy = point.y - m_dragStartPt.y;
        m_pState->scroll_y = (std::clamp)(
            m_origScrollY + static_cast<double>(dy) * m.max_scroll_y / span,
            0.0, static_cast<double>(m.max_scroll_y)
        );
        RefreshCanvas();
        return;
    }
    case DragMode::HScroll: {
        const int trackW = (std::max<int>)(1, m.hscroll_track.right - m.hscroll_track.left);
        const int thumbW = (std::max<int>)(1, m.hscroll_thumb.right - m.hscroll_thumb.left);
        const int span = (std::max<int>)(1, trackW - thumbW);
        const int dx = point.x - m_dragStartPt.x;
        m_pState->scroll_x = (std::clamp)(
            m_origScrollX + static_cast<double>(dx) * m.max_scroll_x / span,
            0.0, static_cast<double>(m.max_scroll_x)
        );
        RefreshCanvas();
        return;
    }
    case DragMode::Pan: {
        const int dx = point.x - m_dragStartPt.x;
        const int dy = point.y - m_dragStartPt.y;
        m_pState->scroll_x = (std::clamp)(m_origScrollX - dx, 0.0, static_cast<double>(m.max_scroll_x));
        m_pState->scroll_y = (std::clamp)(m_origScrollY - dy, 0.0, static_cast<double>(m.max_scroll_y));
        RefreshCanvas();
        return;
    }
    case DragMode::MoveAnnot: {
        if (m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->annotations.size()))
        {
            auto& ann = m_pState->annotations[static_cast<size_t>(m_dragIdx)];
            const float dnx = static_cast<float>(point.x - m_dragStartPt.x) / static_cast<float>((std::max)(1, m.inner_w));
            const float dny = static_cast<float>(point.y - m_dragStartPt.y) / static_cast<float>((std::max)(1, m.inner_h));
            float nx = (std::clamp)(m11::snap_norm_coord(m_origRect[0] + dnx, m.inner_w, m_pState->page_zoom, m_pState->snap_grid),
                                    0.0f, (std::max)(0.0f, 1.0f - ann.norm_w));
            float ny = (std::clamp)(m11::snap_norm_coord(m_origRect[1] + dny, m.inner_h, m_pState->page_zoom, m_pState->snap_grid),
                                    0.0f, (std::max)(0.0f, 1.0f - ann.norm_h));
            ApplySmartSnapMove(nx, ny, ann.norm_w, ann.norm_h, -1, m_dragIdx, m);
            if (nx != ann.norm_x || ny != ann.norm_y)
            {
                NotifyInteractiveChangeOnce();
                ann.norm_x = nx;
                ann.norm_y = ny;
                RefreshCanvas();
            }
        }
        return;
    }
    case DragMode::ResizeAnnot: {
        if (m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->annotations.size()))
        {
            auto& ann = m_pState->annotations[static_cast<size_t>(m_dragIdx)];
            float l = m_origRect[0];
            float t = m_origRect[1];
            float r = m_origRect[0] + m_origRect[2];
            float b = m_origRect[1] + m_origRect[3];
            const float dnx = static_cast<float>(point.x - m_dragStartPt.x) / static_cast<float>((std::max)(1, m.inner_w));
            const float dny = static_cast<float>(point.y - m_dragStartPt.y) / static_cast<float>((std::max)(1, m.inner_h));
            constexpr float kMinW = 0.04f;
            constexpr float kMinH = 0.03f;

            if (m_dragHandle == 0 || m_dragHandle == 6 || m_dragHandle == 7)
                l = (std::clamp)(m11::snap_norm_coord(l + dnx, m.inner_w, m_pState->page_zoom, m_pState->snap_grid), 0.0f, r - kMinW);
            if (m_dragHandle == 2 || m_dragHandle == 3 || m_dragHandle == 4)
                r = (std::clamp)(m11::snap_norm_coord(r + dnx, m.inner_w, m_pState->page_zoom, m_pState->snap_grid), l + kMinW, 1.0f);
            if (m_dragHandle == 0 || m_dragHandle == 1 || m_dragHandle == 2)
                t = (std::clamp)(m11::snap_norm_coord(t + dny, m.inner_h, m_pState->page_zoom, m_pState->snap_grid), 0.0f, b - kMinH);
            if (m_dragHandle == 4 || m_dragHandle == 5 || m_dragHandle == 6)
                b = (std::clamp)(m11::snap_norm_coord(b + dny, m.inner_h, m_pState->page_zoom, m_pState->snap_grid), t + kMinH, 1.0f);

            ApplySmartSnapResize(l, t, r, b, m_dragHandle, kMinW, kMinH, -1, m_dragIdx, m);
            const float nw = r - l;
            const float nh = b - t;
            if (l != ann.norm_x || t != ann.norm_y || nw != ann.norm_w || nh != ann.norm_h)
            {
                NotifyInteractiveChangeOnce();
                ann.norm_x = l;
                ann.norm_y = t;
                ann.norm_w = nw;
                ann.norm_h = nh;
                RefreshCanvas();
            }
        }
        return;
    }
    case DragMode::DragCalloutTip: {
        if (m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->annotations.size()))
        {
            auto& ann = m_pState->annotations[static_cast<size_t>(m_dragIdx)];
            const float nx = (std::clamp)(
                static_cast<float>(point.x - m.inner_x) / static_cast<float>((std::max)(1, m.inner_w)),
                0.01f, 0.99f
            );
            const float ny = (std::clamp)(
                static_cast<float>(point.y - m.inner_y) / static_cast<float>((std::max)(1, m.inner_h)),
                0.01f, 0.99f
            );
            if (nx != ann.target_nx || ny != ann.target_ny)
            {
                NotifyInteractiveChangeOnce();
                ann.target_nx = nx;
                ann.target_ny = ny;
                RefreshCanvas();
            }
        }
        return;
    }
    case DragMode::MoveFrame: {
        if (m_origMultiFrames.size() >= 2)
        {
            float minX = 1.0f, minY = 1.0f, maxR = 0.0f, maxB = 0.0f;
            for (const auto& orig : m_origMultiFrames)
            {
                if (orig.idx < m_pState->frames.size())
                {
                    const auto& fr = m_pState->frames[orig.idx];
                    minX = (std::min)(minX, orig.nx);
                    minY = (std::min)(minY, orig.ny);
                    maxR = (std::max)(maxR, orig.nx + fr.nw);
                    maxB = (std::max)(maxB, orig.ny + fr.nh);
                }
            }
            float dnx = static_cast<float>(point.x - m_dragStartPt.x) / static_cast<float>((std::max)(1, m.inner_w));
            float dny = static_cast<float>(point.y - m_dragStartPt.y) / static_cast<float>((std::max)(1, m.inner_h));
            dnx = (std::clamp)(dnx, -minX, (std::max)(0.0f, 1.0f - maxR));
            dny = (std::clamp)(dny, -minY, (std::max)(0.0f, 1.0f - maxB));
            bool movedAny = false;
            for (const auto& orig : m_origMultiFrames)
            {
                if (orig.idx < m_pState->frames.size())
                {
                    const auto& fr = m_pState->frames[orig.idx];
                    if (orig.nx + dnx != fr.nx || orig.ny + dny != fr.ny)
                    {
                        movedAny = true;
                        break;
                    }
                }
            }
            if (movedAny)
            {
                NotifyInteractiveChangeOnce();
                for (const auto& orig : m_origMultiFrames)
                {
                    if (orig.idx < m_pState->frames.size())
                    {
                        auto& fr = m_pState->frames[orig.idx];
                        fr.nx = orig.nx + dnx;
                        fr.ny = orig.ny + dny;
                    }
                }
                RefreshCanvas();
            }
        }
        else if (m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->frames.size()))
        {
            auto& f = m_pState->frames[static_cast<size_t>(m_dragIdx)];
            const float dnx = static_cast<float>(point.x - m_dragStartPt.x) / static_cast<float>((std::max)(1, m.inner_w));
            const float dny = static_cast<float>(point.y - m_dragStartPt.y) / static_cast<float>((std::max)(1, m.inner_h));
            float nx = (std::clamp)(m11::snap_norm_coord(m_origRect[0] + dnx, m.inner_w, m_pState->page_zoom, m_pState->snap_grid),
                                    0.0f, (std::max)(0.0f, 1.0f - f.nw));
            float ny = (std::clamp)(m11::snap_norm_coord(m_origRect[1] + dny, m.inner_h, m_pState->page_zoom, m_pState->snap_grid),
                                    0.0f, (std::max)(0.0f, 1.0f - f.nh));
            ApplySmartSnapMove(nx, ny, f.nw, f.nh, m_dragIdx, -1, m);
            if (nx != f.nx || ny != f.ny)
            {
                NotifyInteractiveChangeOnce();
                f.nx = nx;
                f.ny = ny;
                RefreshCanvas();
            }
        }
        return;
    }
    case DragMode::ResizeFrame: {
        if (m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->frames.size()))
        {
            auto& f = m_pState->frames[static_cast<size_t>(m_dragIdx)];
            float l = m_origRect[0];
            float t = m_origRect[1];
            float r = m_origRect[0] + m_origRect[2];
            float b = m_origRect[1] + m_origRect[3];
            const float dnx = static_cast<float>(point.x - m_dragStartPt.x) / static_cast<float>((std::max)(1, m.inner_w));
            const float dny = static_cast<float>(point.y - m_dragStartPt.y) / static_cast<float>((std::max)(1, m.inner_h));
            constexpr float kMinW = 0.14f;
            constexpr float kMinH = 0.14f;

            if (m_dragHandle == 0 || m_dragHandle == 6 || m_dragHandle == 7)
                l = (std::clamp)(m11::snap_norm_coord(l + dnx, m.inner_w, m_pState->page_zoom, m_pState->snap_grid), 0.0f, r - kMinW);
            if (m_dragHandle == 2 || m_dragHandle == 3 || m_dragHandle == 4)
                r = (std::clamp)(m11::snap_norm_coord(r + dnx, m.inner_w, m_pState->page_zoom, m_pState->snap_grid), l + kMinW, 1.0f);
            if (m_dragHandle == 0 || m_dragHandle == 1 || m_dragHandle == 2)
                t = (std::clamp)(m11::snap_norm_coord(t + dny, m.inner_h, m_pState->page_zoom, m_pState->snap_grid), 0.0f, b - kMinH);
            if (m_dragHandle == 4 || m_dragHandle == 5 || m_dragHandle == 6)
                b = (std::clamp)(m11::snap_norm_coord(b + dny, m.inner_h, m_pState->page_zoom, m_pState->snap_grid), t + kMinH, 1.0f);

            ApplySmartSnapResize(l, t, r, b, m_dragHandle, kMinW, kMinH, m_dragIdx, -1, m);
            const float nw = r - l;
            const float nh = b - t;
            if (l != f.nx || t != f.ny || nw != f.nw || nh != f.nh)
            {
                NotifyInteractiveChangeOnce();
                f.nx = l;
                f.ny = t;
                f.nw = nw;
                f.nh = nh;
                RefreshCanvas();
            }
        }
        return;
    }
    case DragMode::Cutline2D: {
        if (m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->frames.size()))
        {
            NotifyInteractiveChangeOnce();
            const RECT frc = GetEffectiveFrameRect(m, m_dragIdx);
            ApplyCutlineAtPoint(frc, point, nFlags);
            RefreshCanvas();
        }
        return;
    }
    case DragMode::CutlineP0:
    case DragMode::CutlineP1: {
        const RECT& r = m_pState->a4_2d_plot_rc;
        const double W = static_cast<double>((std::max<int>)(1, r.right - r.left));
        const double H = static_cast<double>((std::max<int>)(1, r.bottom - r.top));
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        const bool bottomUp = (m_pState->layout_mode == 3);
        const double nx = (std::clamp)(static_cast<double>(a4pt.x - r.left) / W, 0.0, 1.0);
        const double rawY = static_cast<double>(a4pt.y - r.top) / H;
        const double ny = (std::clamp)(bottomUp ? (1.0 - rawY) : rawY, 0.0, 1.0);
        double x0 = m_pState->cut_x0, y0 = m_pState->cut_y0;
        double x1 = m_pState->cut_x1, y1 = m_pState->cut_y1;
        if (m_dragMode == DragMode::CutlineP0) { x0 = nx; y0 = ny; }
        else { x1 = nx; y1 = ny; }
        if (x0 != m_pState->cut_x0 || y0 != m_pState->cut_y0 || x1 != m_pState->cut_x1 || y1 != m_pState->cut_y1)
        {
            NotifyInteractiveChangeOnce();
        }
        if (m_pHost) m_pHost->OnCanvasCutlineChanged(x0, y0, x1, y1, false);
        else RefreshCanvas();
        return;
    }
    case DragMode::CutlineMove: {
        const RECT& r = m_pState->a4_2d_plot_rc;
        const double W = static_cast<double>((std::max<int>)(1, r.right - r.left));
        const double H = static_cast<double>((std::max<int>)(1, r.bottom - r.top));
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        const bool bottomUp = (m_pState->layout_mode == 3);
        double dnx = static_cast<double>(a4pt.x - m_dragStartA4.x) / W;
        double dnyScr = static_cast<double>(a4pt.y - m_dragStartA4.y) / H;
        double dny = bottomUp ? -dnyScr : dnyScr;
        const double minX = (std::min)(m_origCut[0], m_origCut[2]);
        const double maxX = (std::max)(m_origCut[0], m_origCut[2]);
        const double minY = (std::min)(m_origCut[1], m_origCut[3]);
        const double maxY = (std::max)(m_origCut[1], m_origCut[3]);
        dnx = (std::clamp)(dnx, -minX, 1.0 - maxX);
        dny = (std::clamp)(dny, -minY, 1.0 - maxY);
        const double nx0 = m_origCut[0] + dnx, ny0 = m_origCut[1] + dny;
        const double nx1 = m_origCut[2] + dnx, ny1 = m_origCut[3] + dny;
        if (nx0 != m_pState->cut_x0 || ny0 != m_pState->cut_y0 || nx1 != m_pState->cut_x1 || ny1 != m_pState->cut_y1)
        {
            NotifyInteractiveChangeOnce();
        }
        if (m_pHost)
        {
            m_pHost->OnCanvasCutlineChanged(nx0, ny0, nx1, ny1, false);
        }
        else RefreshCanvas();
        return;
    }
    case DragMode::Crosshair2D: {
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        UpdateCrosshairFrom2DA4Pt(a4pt);
        RefreshCanvas();
        return;
    }
    case DragMode::ProfileScrub: {
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        UpdateScrubFromProfileA4Pt(a4pt);
        return;
    }
    case DragMode::Orbit3D: {
        const int dx = point.x - m_lastMousePt.x;
        const int dy = point.y - m_lastMousePt.y;
        if (dx != 0 || dy != 0)
        {
            NotifyInteractiveChangeOnce();
            m_pState->rot_yaw += dx * 0.012;
            m_pState->rot_pitch = (std::clamp)(m_pState->rot_pitch + dy * 0.009, 0.12, 1.45);
            m_lastMousePt = point;
            RefreshCanvas();
        }
        return;
    }
    case DragMode::OrbitShellCad: {
        const int dx = point.x - m_lastMousePt.x;
        const int dy = point.y - m_lastMousePt.y;
        if (dx != 0 || dy != 0)
        {
            NotifyInteractiveChangeOnce();
            if (m_pState->shell_zoom <= 0.0)
                m_pState->shell_zoom = 1.0;
            m_pState->shell_yaw += dx * 0.012;
            m_pState->shell_pitch = (std::clamp)(m_pState->shell_pitch + dy * 0.009, 0.08, 1.48);
            m_lastMousePt = point;
            RefreshCanvas();
        }
        return;
    }
    case DragMode::Pan3D: {
        const int dx = point.x - m_lastMousePt.x;
        const int dy = point.y - m_lastMousePt.y;
        if (dx != 0 || dy != 0)
        {
            NotifyInteractiveChangeOnce();
            m_pState->pan_3d_x = (std::clamp)(m_pState->pan_3d_x + dx * 0.004, -2.5, 2.5);
            m_pState->pan_3d_y = (std::clamp)(m_pState->pan_3d_y + dy * 0.004, -2.5, 2.5);
            m_lastMousePt = point;
            RefreshCanvas();
        }
        return;
    }
    case DragMode::FreeCutlineDrag: {
        const RECT& r = m_pState->a4_2d_plot_rc;
        if (r.right > r.left && r.bottom > r.top)
        {
            const POINT a4pt = m_pState->client_to_a4_pt(point, m);
            const bool bottomUp = (m_pState->layout_mode == 3);
            m_pState->free_drag_x1 = (std::clamp)(static_cast<double>(a4pt.x - r.left) / static_cast<double>(r.right - r.left), 0.0, 1.0);
            const double rawY = static_cast<double>(a4pt.y - r.top) / static_cast<double>(r.bottom - r.top);
            m_pState->free_drag_y1 = (std::clamp)(bottomUp ? (1.0 - rawY) : rawY, 0.0, 1.0);
            RefreshCanvas();
        }
        return;
    }
    case DragMode::LightOrb: {
        const int dx = point.x - m_lastMousePt.x;
        const int dy = point.y - m_lastMousePt.y;
        if (dx != 0 || dy != 0)
        {
            NotifyInteractiveChangeOnce();
            double az = std::fmod(m_pState->light_azim_deg + dx * 0.9, 360.0);
            if (az < 0.0) az += 360.0;
            m_pState->light_azim_deg = az;
            m_pState->light_elev_deg = (std::clamp)(m_pState->light_elev_deg - dy * 0.6, 10.0, 85.0);
            m_lastMousePt = point;
            RefreshCanvas();
        }
        return;
    }
    case DragMode::Caliper2DP0:
    case DragMode::Caliper2DP1: {
        const RECT& r = m_pState->a4_2d_plot_rc;
        const double W = static_cast<double>((std::max<int>)(1, r.right - r.left));
        const double H = static_cast<double>((std::max<int>)(1, r.bottom - r.top));
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        const bool bottomUp = (m_pState->layout_mode == 3);
        const double nx = (std::clamp)(static_cast<double>(a4pt.x - r.left) / W, 0.01, 0.99);
        const double rawY = static_cast<double>(a4pt.y - r.top) / H;
        const double ny = (std::clamp)(bottomUp ? (1.0 - rawY) : rawY, 0.01, 0.99);
        const double prevX = (m_dragMode == DragMode::Caliper2DP0) ? m_pState->cal2d_x0 : m_pState->cal2d_x1;
        const double prevY = (m_dragMode == DragMode::Caliper2DP0) ? m_pState->cal2d_y0 : m_pState->cal2d_y1;
        if (nx != prevX || ny != prevY)
        {
            NotifyInteractiveChangeOnce();
            if (m_dragMode == DragMode::Caliper2DP0) { m_pState->cal2d_x0 = nx; m_pState->cal2d_y0 = ny; }
            else { m_pState->cal2d_x1 = nx; m_pState->cal2d_y1 = ny; }
            RefreshCanvas();
        }
        return;
    }
    case DragMode::CaliperDual1:
    case DragMode::CaliperDual2:
    case DragMode::CaliperStepA1:
    case DragMode::CaliperStepA2:
    case DragMode::CaliperStepB1:
    case DragMode::CaliperStepB2:
    case DragMode::CaliperArc0:
    case DragMode::CaliperArc1:
    case DragMode::CaliperArc2: {
        const RECT& pr = m_pState->a4_prof_plot_rc;
        const double pW = static_cast<double>((std::max<int>)(1, pr.right - pr.left));
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        const double frac = (std::clamp)(static_cast<double>(a4pt.x - pr.left) / pW, 0.01, 0.99);
        NotifyInteractiveChangeOnce();
        switch (m_dragMode)
        {
        case DragMode::CaliperDual1: m_pState->cal_c1 = frac; break;
        case DragMode::CaliperDual2: m_pState->cal_c2 = frac; break;
        case DragMode::CaliperStepA1: m_pState->step_a1 = frac; break;
        case DragMode::CaliperStepA2: m_pState->step_a2 = frac; break;
        case DragMode::CaliperStepB1: m_pState->step_b1 = frac; break;
        case DragMode::CaliperStepB2: m_pState->step_b2 = frac; break;
        case DragMode::CaliperArc0: m_pState->arc_x[0] = frac; break;
        case DragMode::CaliperArc1: m_pState->arc_x[1] = frac; break;
        case DragMode::CaliperArc2: m_pState->arc_x[2] = frac; break;
        default: break;
        }
        RefreshCanvas();
        return;
    }
    case DragMode::HyperCursor2D: {
        UpdateHyperCursorFromA4Pt(m_pState->client_to_a4_pt(point, m));
        return;
    }
    case DragMode::HyperBandLo:
    case DragMode::HyperBandHi: {
        NotifyInteractiveChangeOnce();
        UpdateHyperBandFromA4Pt(m_pState->client_to_a4_pt(point, m), m_dragMode);
        return;
    }
    case DragMode::ColocWipe: {
        NotifyInteractiveChangeOnce();
        UpdateColocWipeFromA4Pt(m_pState->client_to_a4_pt(point, m));
        return;
    }
    case DragMode::VolSmr1:
    case DragMode::VolSmr2: {
        const RECT& r = m_pState->a4_vol_plot_rc;
        const double W = static_cast<double>((std::max<int>)(1, r.right - r.left));
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        const double mr = (std::clamp)(static_cast<double>(a4pt.x - r.left) / W * 100.0, 1.0, 99.0);
        double s1 = (std::clamp)(m_pState->vol_smr1_pct, 1.0, 95.0);
        double s2 = (std::clamp)(m_pState->vol_smr2_pct, s1 + 4.0, 99.0);
        if (m_dragMode == DragMode::VolSmr1)
            s1 = (std::clamp)(mr, 1.0, s2 - 4.0);
        else
            s2 = (std::clamp)(mr, s1 + 4.0, 99.0);
        if (std::abs(s1 - m_pState->vol_smr1_pct) > 1e-4 || std::abs(s2 - m_pState->vol_smr2_pct) > 1e-4)
        {
            NotifyInteractiveChangeOnce();
            m_pState->vol_smr1_pct = s1;
            m_pState->vol_smr2_pct = s2;
            if (m_pHost) m_pHost->OnCanvasVolumeSmrChanged(s1, s2, false);
            else RefreshCanvas();
        }
        return;
    }
    case DragMode::ColorbarHandle: {
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        NotifyInteractiveChangeOnce();
        m11::lut::ApplyHandleDrag(
            m_pState->colorbar, m_pState->palette_idx, m_dragHandle, m_dragCbBarRc, a4pt.y
        );
        m_pState->save_current_page_state();
        RefreshCanvas();
        return;
    }
    case DragMode::RoiMove:
    case DragMode::RoiResize: {
        const double z = (std::clamp)(m_pState->page_zoom, 0.25, 4.0);
        const double plotW = static_cast<double>((std::max<LONG>)(1, m_dragRoiPlotRc.right - m_dragRoiPlotRc.left));
        const double plotH = static_cast<double>((std::max<LONG>)(1, m_dragRoiPlotRc.bottom - m_dragRoiPlotRc.top));
        const double du = static_cast<double>(point.x - m_dragStartPt.x) / (z * plotW);
        const double dv = static_cast<double>(point.y - m_dragStartPt.y) / (z * plotH);
        constexpr double kMinSpan = 0.05;
        double nx0 = m_origRoi[0];
        double ny0 = m_origRoi[1];
        double nx1 = m_origRoi[2];
        double ny1 = m_origRoi[3];
        if (m_dragMode == DragMode::RoiMove)
        {
            const double w = nx1 - nx0;
            const double h = ny1 - ny0;
            nx0 = (std::clamp)(m_origRoi[0] + du, 0.0, (std::max)(0.0, 1.0 - w));
            ny0 = (std::clamp)(m_origRoi[1] + dv, 0.0, (std::max)(0.0, 1.0 - h));
            nx1 = nx0 + w;
            ny1 = ny0 + h;
        }
        else
        {
            if (m_dragHandle == 0)
            {
                nx0 = (std::clamp)(m_origRoi[0] + du, 0.0, nx1 - kMinSpan);
                ny0 = (std::clamp)(m_origRoi[1] + dv, 0.0, ny1 - kMinSpan);
            }
            else if (m_dragHandle == 1)
            {
                nx1 = (std::clamp)(m_origRoi[2] + du, nx0 + kMinSpan, 1.0);
                ny0 = (std::clamp)(m_origRoi[1] + dv, 0.0, ny1 - kMinSpan);
            }
            else if (m_dragHandle == 2)
            {
                nx1 = (std::clamp)(m_origRoi[2] + du, nx0 + kMinSpan, 1.0);
                ny1 = (std::clamp)(m_origRoi[3] + dv, ny0 + kMinSpan, 1.0);
            }
            else if (m_dragHandle == 3)
            {
                nx0 = (std::clamp)(m_origRoi[0] + du, 0.0, nx1 - kMinSpan);
                ny1 = (std::clamp)(m_origRoi[3] + dv, ny0 + kMinSpan, 1.0);
            }
        }
        if (std::abs(m_pState->roi_nx0 - nx0) > 1e-5 || std::abs(m_pState->roi_ny0 - ny0) > 1e-5 ||
            std::abs(m_pState->roi_nx1 - nx1) > 1e-5 || std::abs(m_pState->roi_ny1 - ny1) > 1e-5)
        {
            m_pState->roi_nx0 = nx0;
            m_pState->roi_ny0 = ny0;
            m_pState->roi_nx1 = nx1;
            m_pState->roi_ny1 = ny1;
            m_pState->save_current_page_state();
            RefreshCanvas();
        }
        return;
    }
    case DragMode::None:
        break;
    }

    {
        const POINT cbA4 = m_pState->client_to_a4_pt(point, m);
        int cbHandle = m11::lut::kHandleNone;
        RECT cbBarRc{};
        bool cbZone = false;
        HitTestA4Colorbar(cbA4, cbHandle, cbBarRc, &cbZone);
        if (cbHandle != m_pState->hovered_cb_handle || cbZone != m_pState->hovered_cb_zone)
        {
            m_pState->hovered_cb_handle = cbHandle;
            m_pState->hovered_cb_zone = cbZone;
            RefreshCanvas();
        }
    }

    const bool overFgAnnot = (HitTestAnnotIndex(m, point) >= 0) ||
        (!m_pState->doc_locked &&
         m_pState->selected_annot_idx >= 0 &&
         m_pState->selected_annot_idx < static_cast<int>(m_pState->annotations.size()) &&
         m_pState->annotations[static_cast<size_t>(m_pState->selected_annot_idx)].kind == 3 &&
         m11::HitTestCalloutTip(m_pState->annotations[static_cast<size_t>(m_pState->selected_annot_idx)], *m_pState, m, point, 8));

    const int hitF = overFgAnnot ? -1 : HitTestFrameIndex(m, point);
    if (hitF != m_pState->hovered_frame_idx)
    {
        m_pState->hovered_frame_idx = hitF;
        RefreshCanvas();
    }

    const int qHover = overFgAnnot ? -1 : HitTestQuickMaxBtn(m, point);
    if (qHover != m_pState->hovered_quick_max_frame_idx)
    {
        m_pState->hovered_quick_max_frame_idx = qHover;
        RefreshCanvas();
    }

    if (!m_trackingMouseLeave && GetSafeHwnd())
    {
        TRACKMOUSEEVENT tme{};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = GetSafeHwnd();
        m_trackingMouseLeave = (::TrackMouseEvent(&tme) != FALSE);
    }

    const bool altHeld = ((::GetKeyState(VK_MENU) & 0x8000) != 0);
    bool updated2dHover = false;
    bool needRefresh = false;
    if (m_pState->layout_mode == 3 && !m_pGrid->empty() &&
        m_pState->a4_2d_plot_rc.right > m_pState->a4_2d_plot_rc.left)
    {
        const POINT a4pt = m_pState->client_to_a4_pt(point, m);
        const RECT& r = m_pState->a4_2d_plot_rc;
        if (::PtInRect(&r, a4pt))
        {
            const double nx = (std::clamp)(static_cast<double>(a4pt.x - r.left) / static_cast<double>(r.right - r.left), 0.0, 1.0);
            const double ny = (std::clamp)(1.0 - static_cast<double>(a4pt.y - r.top) / static_cast<double>(r.bottom - r.top), 0.0, 1.0);
            double xUm = 0.0, yUm = 0.0;
            const double zUm = mt::sample_surface_bilinear_zero_based_um(*m_pGrid, nx, ny, &xUm, &yUm);
            const bool wantTrackCursor = m_pState->show_xy_marginals_2d || m_pState->show_2d_loupe ||
                                   altHeld || (m_pState->cutaway_3d && m_pState->cursor_active);
            if (wantTrackCursor &&
                (std::abs(m_pState->cursor_norm_x - nx) > 1e-4 || std::abs(m_pState->cursor_norm_y - ny) > 1e-4))
            {
                m_pState->cursor_norm_x = nx;
                m_pState->cursor_norm_y = ny;
                needRefresh = true;
            }
            if (m_pState->runtime_alt_loupe != altHeld)
            {
                m_pState->runtime_alt_loupe = altHeld;
                needRefresh = true;
            }
            if (m_pHost) m_pHost->OnCanvasCursorMoved(true, xUm, yUm, zUm);
            updated2dHover = true;
        }
    }
    else if (hitF >= 0 && m_pState->frames[static_cast<size_t>(hitF)].kind == 0 && !m_pGrid->empty())
    {
        const auto& fr2d = m_pState->frames[static_cast<size_t>(hitF)];
        const RECT frc = GetEffectiveFrameRect(m, hitF);
        const double z = (std::clamp)(m_pState->page_zoom, 0.25, 4.0);
        const int logW = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(frc.right - frc.left) / z)));
        const int logH = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(frc.bottom - frc.top) / z)));
        const int localX = static_cast<int>(std::lround(static_cast<double>(point.x - frc.left) / z));
        const int localY = static_cast<int>(std::lround(static_cast<double>(point.y - frc.top) / z));
        double fx = 0.0, fy = 0.5, xUm = 0.0, yUm = 0.0, zUm = 0.0;
        if (m11::vp2d_hit_test(logW, logH, localX, localY, *m_pGrid, fx, fy, xUm, yUm, zUm))
        {
            const bool xyMargOn = fr2d.use_custom_style ? fr2d.custom_xy_marginals_2d : m_pState->show_xy_marginals_2d;
            const bool wantTrackCursor = xyMargOn || m_pState->show_2d_loupe ||
                                   altHeld || (m_pState->cutaway_3d && m_pState->cursor_active);
            if (wantTrackCursor &&
                (std::abs(m_pState->cursor_norm_x - fx) > 1e-4 || std::abs(m_pState->cursor_norm_y - fy) > 1e-4))
            {
                m_pState->cursor_norm_x = fx;
                m_pState->cursor_norm_y = fy;
                needRefresh = true;
            }
            if (m_pState->runtime_alt_loupe != altHeld)
            {
                m_pState->runtime_alt_loupe = altHeld;
                needRefresh = true;
            }
            if (m_pHost) m_pHost->OnCanvasCursorMoved(true, xUm, yUm, zUm);
            updated2dHover = true;
        }
    }

    if (!updated2dHover && m_pState->runtime_alt_loupe)
    {
        m_pState->runtime_alt_loupe = false;
        needRefresh = true;
    }
    if (needRefresh)
        RefreshCanvas();

    if (!updated2dHover && m_pResults && m_pHost)
    {
        std::wstring chartReadout;
        if (m11::FormatChartHoverReadout(*m_pState, *m_pGrid, *m_pResults, m, point, m11::i18n::IsEnglish(), chartReadout))
            m_pHost->OnCanvasChartHoverText(chartReadout);
        else
            m_pHost->OnCanvasChartHoverText(L"");
    }

    CWnd::OnMouseMove(nFlags, point);
}

void CDocCanvasView::OnLButtonUp(UINT nFlags, CPoint point)
{
    if (m_dragMode == DragMode::FreeCutlineDrag && m_pState)
    {
        const m11::A4SheetMetrics m = GetSheetMetrics();
        const RECT& r = m_pState->a4_2d_plot_rc;
        if (r.right > r.left && r.bottom > r.top)
        {
            const POINT a4pt = m_pState->client_to_a4_pt(point, m);
            const bool bottomUp = (m_pState->layout_mode == 3);
            m_pState->free_drag_x1 = (std::clamp)(static_cast<double>(a4pt.x - r.left) / static_cast<double>(r.right - r.left), 0.0, 1.0);
            const double rawY = static_cast<double>(a4pt.y - r.top) / static_cast<double>(r.bottom - r.top);
            m_pState->free_drag_y1 = (std::clamp)(bottomUp ? (1.0 - rawY) : rawY, 0.0, 1.0);
        }
        m_pState->free_cutline_dragging = false;
        EndDrag();
        m_dragUndoPushed = false;
        const double dx = m_pState->free_drag_x1 - m_pState->free_drag_x0;
        const double dy = m_pState->free_drag_y1 - m_pState->free_drag_y0;
        if ((dx * dx + dy * dy) > 1e-4)
        {
            if (m_pHost) m_pHost->OnCanvasBeforeInteractiveChange();
            const bool addExtra = ((nFlags & MK_SHIFT) != 0) || ((::GetKeyState(VK_SHIFT) & 0x8000) != 0);
            if (addExtra)
            {
                m_pState->extra_cutlines.push_back({
                    m_pState->free_drag_x0, m_pState->free_drag_y0,
                    m_pState->free_drag_x1, m_pState->free_drag_y1
                });
            }
            else
            {
                m_pState->cut_x0 = m_pState->free_drag_x0;
                m_pState->cut_y0 = m_pState->free_drag_y0;
                m_pState->cut_x1 = m_pState->free_drag_x1;
                m_pState->cut_y1 = m_pState->free_drag_y1;
                m_pState->free_cutline_armed = false;
            }
            if (m_pHost)
            {
                m_pHost->OnCanvasCutlineChanged(
                    m_pState->cut_x0, m_pState->cut_y0, m_pState->cut_x1, m_pState->cut_y1, true
                );
            }
        }
        RefreshCanvas(true);
        CWnd::OnLButtonUp(nFlags, point);
        return;
    }

    if (m_dragMode != DragMode::None && (m_dragMode != DragMode::Pan || (nFlags & MK_MBUTTON) == 0))
    {
        const bool wasCut = (m_dragMode == DragMode::Cutline2D ||
                             m_dragMode == DragMode::CutlineP0 ||
                             m_dragMode == DragMode::CutlineP1 ||
                             m_dragMode == DragMode::CutlineMove);
        const bool wasVolSmr = (m_dragMode == DragMode::VolSmr1 ||
                                m_dragMode == DragMode::VolSmr2);
        EndDrag();
        m_dragUndoPushed = false;
        if (wasCut && m_pState && m_pHost)
        {
            m_pHost->OnCanvasCutlineChanged(
                m_pState->cut_x0, m_pState->cut_y0, m_pState->cut_x1, m_pState->cut_y1, true
            );
        }
        else if (wasVolSmr && m_pState && m_pHost)
        {
            m_pHost->OnCanvasVolumeSmrChanged(m_pState->vol_smr1_pct, m_pState->vol_smr2_pct, true);
        }
        ClearInteractiveDragAndRefresh();
    }
    else if (m_pState && m_pState->runtime_interactive_drag && m_dragMode == DragMode::None)
    {
        ClearInteractiveDragAndRefresh();
    }
    CWnd::OnLButtonUp(nFlags, point);
}

void CDocCanvasView::OnLButtonDblClk(UINT nFlags, CPoint point)
{
    if (m_pState)
    {
        if (m_pState->doc_locked)
        {
            CWnd::OnLButtonDblClk(nFlags, point);
            return;
        }
        const m11::A4SheetMetrics m = GetSheetMetrics();
        const int hitAnnot = HitTestAnnotIndex(m, point);
        if (hitAnnot >= 0)
        {
            m_pState->selected_annot_idx = hitAnnot;
            if (m_pHost && !m_pState->doc_locked)
                m_pHost->OnCanvasAnnotationEditRequested(hitAnnot);
            RefreshCanvas();
            return;
        }

        if (!m_pState->doc_locked)
        {
            const POINT cbA4 = m_pState->client_to_a4_pt(point, m);
            int cbHandle = m11::lut::kHandleNone;
            RECT cbBarRc{};
            if (HitTestA4Colorbar(cbA4, cbHandle, cbBarRc) && cbHandle >= 0)
            {
                if (cbHandle <= m11::lut::kHandleStop6)
                {
                    if (m_pHost) m_pHost->OnCanvasColorbarStopColorPick(cbHandle);
                    RefreshCanvas();
                    return;
                }
                if (cbHandle == m11::lut::kHandleMidpoint)
                {
                    if (m_pHost) m_pHost->OnCanvasBeforeInteractiveChange();
                    m_pState->colorbar.ensure_synced_palette(m_pState->palette_idx);
                    m_pState->colorbar.midpoint = 0.50;
                    m_pState->colorbar.custom_active = true;
                    m_pState->save_current_page_state();
                    RefreshCanvas();
                    return;
                }
                if (cbHandle == m11::lut::kHandleClipHi || cbHandle == m11::lut::kHandleClipLo)
                {
                    if (m_pHost) m_pHost->OnCanvasBeforeInteractiveChange();
                    m_pState->colorbar.ensure_synced_palette(m_pState->palette_idx);
                    if (cbHandle == m11::lut::kHandleClipHi) m_pState->colorbar.clip_hi = 1.0;
                    else m_pState->colorbar.clip_lo = 0.0;
                    m_pState->colorbar.custom_active = true;
                    m_pState->save_current_page_state();
                    RefreshCanvas();
                    return;
                }
            }
        }

        if (!m_pState->doc_locked &&
            m_pState->a4_prof_plot_rc.right > m_pState->a4_prof_plot_rc.left)
        {
            const POINT a4pt = m_pState->client_to_a4_pt(point, m);
            if (::PtInRect(&m_pState->a4_prof_plot_rc, a4pt))
            {
                if (m_pState->prof_zoom_enabled)
                {
                    if (m_pHost) m_pHost->OnCanvasBeforeInteractiveChange();
                    m_pState->prof_zoom_enabled = false;
                }
                RefreshCanvas();
                return;
            }
        }

        const int hitFrame = HitTestFrameIndex(m, point);
        if (hitFrame >= 0)
        {
            SelectFrameIndex(hitFrame);
            if (m_pHost && !m_pState->doc_locked)
                m_pHost->OnCanvasFramePropsRequested(hitFrame);
            RefreshCanvas();
            return;
        }
    }
    CWnd::OnLButtonDblClk(nFlags, point);
}

BOOL CDocCanvasView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    if (!m_pState)
        return CWnd::OnMouseWheel(nFlags, zDelta, pt);

    CPoint clientPt = pt;
    ScreenToClient(&clientPt);
    const m11::A4SheetMetrics m = GetSheetMetrics();

    if (nFlags & MK_CONTROL)
    {
        m_autoFitZoom = false;
        const double factor = (zDelta > 0) ? 1.1 : 0.9;
        const double nextZoom = (std::clamp)(m_pState->page_zoom * factor, 0.25, 4.0);
        ApplyAnchoredZoom(nextZoom, clientPt);
        if (m_pHost) m_pHost->OnCanvasZoomChanged(nextZoom);
        RefreshCanvas();
        return TRUE;
    }

    if (nFlags & MK_SHIFT)
    {
        if (m.max_scroll_x > 0)
        {
            const double step = (zDelta > 0) ? -48.0 : 48.0;
            m_pState->scroll_x = (std::clamp)(m_pState->scroll_x + step, 0.0, static_cast<double>(m.max_scroll_x));
            RefreshCanvas();
            return TRUE;
        }
    }

    const int hitFrame = HitTestFrameIndex(m, clientPt);
    if (!m_pState->doc_locked && hitFrame >= 0)
    {
        const int fkind = m_pState->frames[static_cast<size_t>(hitFrame)].kind;
        if (fkind == 1)
        {
            const double factor = (zDelta > 0) ? 1.1 : 0.9;
            m_pState->zoom_3d = (std::clamp)(m_pState->zoom_3d * factor, 0.5, 2.5);
            RefreshCanvas();
            return TRUE;
        }
        if (fkind == 23)
        {
            if (m_pState->shell_zoom <= 0.0)
            {
                m_pState->shell_yaw = std::isfinite(m_pState->rot_yaw) ? m_pState->rot_yaw : 0.62;
                m_pState->shell_pitch = std::isfinite(m_pState->rot_pitch) ? m_pState->rot_pitch : 0.56;
                m_pState->shell_zoom = (std::isfinite(m_pState->zoom_3d) && m_pState->zoom_3d > 0.0)
                    ? (std::clamp)(m_pState->zoom_3d, 0.4, 3.5) : 1.0;
            }
            const double factor = (zDelta > 0) ? 1.1 : 0.9;
            m_pState->shell_zoom = (std::clamp)(m_pState->shell_zoom * factor, 0.4, 3.5);
            RefreshCanvas();
            return TRUE;
        }
    }

    if (m.max_scroll_y > 0)
    {
        const double step = (zDelta > 0) ? -48.0 : 48.0;
        m_pState->scroll_y = (std::clamp)(m_pState->scroll_y + step, 0.0, static_cast<double>(m.max_scroll_y));
        RefreshCanvas();
        return TRUE;
    }

    return CWnd::OnMouseWheel(nFlags, zDelta, pt);
}

void CDocCanvasView::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (m_pState)
    {
        if (nChar == VK_SPACE && m_dragMode == DragMode::None)
        {
            ::SetCursor(::LoadCursor(nullptr, IDC_HAND));
            return;
        }
        if (nChar == VK_DELETE && !m_pState->doc_locked)
        {
            if (m_pState->selected_annot_idx >= 0 &&
                m_pState->selected_annot_idx < static_cast<int>(m_pState->annotations.size()))
            {
                if (m_pHost)
                    m_pHost->OnCanvasAnnotationDeleted(m_pState->selected_annot_idx);
                return;
            }
            if (m_pState->active_frame_idx >= 0 &&
                m_pState->active_frame_idx < static_cast<int>(m_pState->frames.size()))
            {
                if (CWnd* pParent = GetParent())
                    pParent->SendMessage(WM_COMMAND, kPortableCmdDeleteFrame, 0);
                return;
            }
        }
        else if (nChar == VK_ESCAPE)
        {
            if (m_dragMode != DragMode::None)
            {
                if (m_dragMode == DragMode::MoveFrame && !m_origMultiFrames.empty())
                {
                    for (const auto& orig : m_origMultiFrames)
                    {
                        if (orig.idx < m_pState->frames.size())
                        {
                            m_pState->frames[orig.idx].nx = orig.nx;
                            m_pState->frames[orig.idx].ny = orig.ny;
                        }
                    }
                }
                else if ((m_dragMode == DragMode::MoveFrame || m_dragMode == DragMode::ResizeFrame) &&
                         m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->frames.size()))
                {
                    auto& fr = m_pState->frames[static_cast<size_t>(m_dragIdx)];
                    fr.nx = m_origRect[0];
                    fr.ny = m_origRect[1];
                    fr.nw = m_origRect[2];
                    fr.nh = m_origRect[3];
                }
                else if ((m_dragMode == DragMode::MoveAnnot || m_dragMode == DragMode::ResizeAnnot) &&
                         m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->annotations.size()))
                {
                    auto& an = m_pState->annotations[static_cast<size_t>(m_dragIdx)];
                    an.norm_x = m_origRect[0];
                    an.norm_y = m_origRect[1];
                    an.norm_w = m_origRect[2];
                    an.norm_h = m_origRect[3];
                }
                else if (m_dragMode == DragMode::DragCalloutTip &&
                         m_dragIdx >= 0 && m_dragIdx < static_cast<int>(m_pState->annotations.size()))
                {
                    auto& an = m_pState->annotations[static_cast<size_t>(m_dragIdx)];
                    an.target_nx = m_origCalloutTip[0];
                    an.target_ny = m_origCalloutTip[1];
                }
                else if (m_dragMode == DragMode::RoiMove || m_dragMode == DragMode::RoiResize)
                {
                    m_pState->roi_nx0 = m_origRoi[0];
                    m_pState->roi_ny0 = m_origRoi[1];
                    m_pState->roi_nx1 = m_origRoi[2];
                    m_pState->roi_ny1 = m_origRoi[3];
                    m_pState->save_current_page_state();
                }
                m_pState->free_cutline_dragging = false;
                EndDrag();
                RefreshCanvas();
                return;
            }
            if (!m_pState->doc_locked)
            {
                if (m_pState->free_cutline_armed || m_pState->free_cutline_dragging)
                {
                    m_pState->free_cutline_armed = false;
                    m_pState->free_cutline_dragging = false;
                    EndDrag();
                    RefreshCanvas();
                    return;
                }
                if (m_pState->fullscreen_frame)
                {
                    m_pState->fullscreen_frame = false;
                    RefreshCanvas();
                    return;
                }
                if (m_pState->selected_annot_idx != -1)
                {
                    m_pState->selected_annot_idx = -1;
                    if (m_pHost) m_pHost->OnCanvasAnnotationSelected(-1);
                    RefreshCanvas();
                    return;
                }
            }
        }
    }
    CWnd::OnKeyDown(nChar, nRepCnt, nFlags);
}

void CDocCanvasView::RefreshHover2DLoupeAtCursor(CPoint clientPt)
{
    if (!m_pState || !m_pGrid || m_pGrid->empty() || m_pGrid->ny <= 1)
    {
        if (m_pState && m_pState->runtime_alt_loupe)
        {
            m_pState->runtime_alt_loupe = false;
            RefreshCanvas();
        }
        return;
    }

    const bool altHeld = ((::GetKeyState(VK_MENU) & 0x8000) != 0);
    if (!altHeld)
    {
        if (m_pState->runtime_alt_loupe)
        {
            m_pState->runtime_alt_loupe = false;
            RefreshCanvas();
        }
        return;
    }

    const m11::A4SheetMetrics m = GetSheetMetrics();
    bool over2D = false;
    double nx = m_pState->cursor_norm_x;
    double ny = m_pState->cursor_norm_y;
    if (m_pState->layout_mode == 3 &&
        m_pState->a4_2d_plot_rc.right > m_pState->a4_2d_plot_rc.left)
    {
        const POINT a4pt = m_pState->client_to_a4_pt(clientPt, m);
        const RECT& r = m_pState->a4_2d_plot_rc;
        if (::PtInRect(&r, a4pt))
        {
            nx = (std::clamp)(static_cast<double>(a4pt.x - r.left) / static_cast<double>(r.right - r.left), 0.0, 1.0);
            ny = (std::clamp)(1.0 - static_cast<double>(a4pt.y - r.top) / static_cast<double>(r.bottom - r.top), 0.0, 1.0);
            over2D = true;
        }
    }
    else
    {
        const int hitF = HitTestFrameIndex(m, clientPt);
        if (hitF >= 0 && m_pState->frames[static_cast<size_t>(hitF)].kind == 0)
        {
            const RECT frc = GetEffectiveFrameRect(m, hitF);
            const double z = (std::clamp)(m_pState->page_zoom, 0.25, 4.0);
            const int logW = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(frc.right - frc.left) / z)));
            const int logH = (std::max)(24, static_cast<int>(std::lround(static_cast<double>(frc.bottom - frc.top) / z)));
            const int localX = static_cast<int>(std::lround(static_cast<double>(clientPt.x - frc.left) / z));
            const int localY = static_cast<int>(std::lround(static_cast<double>(clientPt.y - frc.top) / z));
            double xUm = 0.0, yUm = 0.0, zUm = 0.0;
            if (m11::vp2d_hit_test(logW, logH, localX, localY, *m_pGrid, nx, ny, xUm, yUm, zUm))
                over2D = true;
        }
    }

    const bool changed = (m_pState->runtime_alt_loupe != over2D) ||
                         (over2D && (std::abs(m_pState->cursor_norm_x - nx) > 1e-4 ||
                                     std::abs(m_pState->cursor_norm_y - ny) > 1e-4));
    m_pState->runtime_alt_loupe = over2D;
    if (over2D)
    {
        m_pState->cursor_norm_x = nx;
        m_pState->cursor_norm_y = ny;
    }
    if (changed)
        RefreshCanvas();
}

BOOL CDocCanvasView::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg && m_pState && pMsg->wParam == VK_MENU &&
        (pMsg->message == WM_KEYDOWN || pMsg->message == WM_SYSKEYDOWN ||
         pMsg->message == WM_KEYUP || pMsg->message == WM_SYSKEYUP))
    {
        if (pMsg->message == WM_KEYUP || pMsg->message == WM_SYSKEYUP)
        {
            if (m_pState->runtime_alt_loupe)
            {
                m_pState->runtime_alt_loupe = false;
                RefreshCanvas();
            }
        }
        else
        {
            CPoint pt;
            ::GetCursorPos(&pt);
            ScreenToClient(&pt);
            RefreshHover2DLoupeAtCursor(pt);
        }
    }
    return CWnd::PreTranslateMessage(pMsg);
}

void CDocCanvasView::OnMouseLeave()
{
    m_trackingMouseLeave = false;
    bool needRefresh = false;
    if (m_pState)
    {
        if (m_pState->runtime_alt_loupe)
        {
            m_pState->runtime_alt_loupe = false;
            needRefresh = true;
        }
        if (m_pState->hovered_cb_zone || m_pState->hovered_cb_handle != m11::lut::kHandleNone)
        {
            m_pState->hovered_cb_zone = false;
            m_pState->hovered_cb_handle = m11::lut::kHandleNone;
            needRefresh = true;
        }
    }
    if (needRefresh)
        RefreshCanvas();
    CWnd::OnMouseLeave();
}

void CDocCanvasView::OnKillFocus(CWnd* pNewWnd)
{
    bool needImmediateRefresh = false;
    if (m_dragMode != DragMode::None)
    {
        EndDrag();
        needImmediateRefresh = true;
    }
    if (m_pState)
    {
        if (m_pState->runtime_alt_loupe)
        {
            m_pState->runtime_alt_loupe = false;
            needImmediateRefresh = true;
        }
        if (m_pState->runtime_interactive_drag)
        {
            m_pState->runtime_interactive_drag = false;
            needImmediateRefresh = true;
        }
    }
    if (needImmediateRefresh)
        RefreshCanvas(true);
    CWnd::OnKillFocus(pNewWnd);
}

void CDocCanvasView::OnSysKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_MENU)
    {
        CPoint pt;
        ::GetCursorPos(&pt);
        ScreenToClient(&pt);
        RefreshHover2DLoupeAtCursor(pt);
    }
    CWnd::OnSysKeyDown(nChar, nRepCnt, nFlags);
}

void CDocCanvasView::OnSysKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_MENU && m_pState && m_pState->runtime_alt_loupe)
    {
        m_pState->runtime_alt_loupe = false;
        RefreshCanvas();
    }
    CWnd::OnSysKeyUp(nChar, nRepCnt, nFlags);
}

void CDocCanvasView::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    if (nChar == VK_MENU && m_pState && m_pState->runtime_alt_loupe)
    {
        m_pState->runtime_alt_loupe = false;
        RefreshCanvas();
    }
    if (nChar == VK_SPACE && m_dragMode == DragMode::None)
    {
        CPoint pt;
        ::GetCursorPos(&pt);
        SendMessage(WM_SETCURSOR, reinterpret_cast<WPARAM>(GetSafeHwnd()), MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
    }
    CWnd::OnKeyUp(nChar, nRepCnt, nFlags);
}

void CDocCanvasView::OnCancelMode()
{
    if (m_dragMode != DragMode::None || (m_pState && m_pState->runtime_interactive_drag))
    {
        EndDrag();
        ClearInteractiveDragAndRefresh();
    }
    CWnd::OnCancelMode();
}

void CDocCanvasView::OnCaptureChanged(CWnd* pWnd)
{
    if (pWnd != this && (m_dragMode != DragMode::None || (m_pState && m_pState->runtime_interactive_drag)))
    {
        m_dragMode = DragMode::None;
        m_dragIdx = -1;
        m_dragHandle = -1;
        m_dragUndoPushed = false;
        ClearSnapGuides();
        ClearInteractiveDragAndRefresh();
    }
    CWnd::OnCaptureChanged(pWnd);
}

void CDocCanvasView::OnRButtonUp(UINT nFlags, CPoint point)
{
    if (m_pState && m_pHost)
    {
        const m11::A4SheetMetrics m = GetSheetMetrics();
        const POINT cbA4 = m_pState->client_to_a4_pt(point, m);
        int cbHandle = m11::lut::kHandleNone;
        RECT cbBarRc{};
        bool insideZone = false;
        HitTestA4Colorbar(cbA4, cbHandle, cbBarRc, &insideZone);
        if (insideZone)
        {
            CPoint scr = point;
            ClientToScreen(&scr);
            m_pHost->OnCanvasColorbarContextMenu(scr);
            return;
        }
        int hit = HitTestFrameIndex(m, point);
        if (hit >= 0)
        {
            if (!m_pState->doc_locked)
            {
                SelectFrameIndex(hit);
                RefreshCanvas();
            }
        }
        else
        {
            hit = m_pState->active_frame_idx;
        }
        CPoint scr = point;
        ClientToScreen(&scr);
        m_pHost->OnCanvasFrameContextMenu(scr, hit);
        return;
    }
    CWnd::OnRButtonUp(nFlags, point);
}

void CDocCanvasView::OnContextMenu(CWnd* /*pWnd*/, CPoint point)
{
    if (!m_pState || !m_pHost)
        return;

    CPoint clientPt = point;
    if (clientPt.x == -1 && clientPt.y == -1)
    {
        CRect rc;
        GetClientRect(&rc);
        clientPt = rc.CenterPoint();
        point = clientPt;
        ClientToScreen(&point);
    }
    else
    {
        ScreenToClient(&clientPt);
    }

    const m11::A4SheetMetrics m = GetSheetMetrics();
    {
        const POINT cbA4 = m_pState->client_to_a4_pt(clientPt, m);
        int cbHandle = m11::lut::kHandleNone;
        RECT cbBarRc{};
        bool insideZone = false;
        HitTestA4Colorbar(cbA4, cbHandle, cbBarRc, &insideZone);
        if (insideZone)
        {
            m_pHost->OnCanvasColorbarContextMenu(point);
            return;
        }
    }
    int hit = HitTestFrameIndex(m, clientPt);
    if (hit >= 0)
    {
        SelectFrameIndex(hit);
        RefreshCanvas();
    }
    else
    {
        hit = m_pState->active_frame_idx;
    }
    m_pHost->OnCanvasFrameContextMenu(point, hit);
}

BEGIN_MESSAGE_MAP(CDocWorkspaceWnd, CWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_SIZE()
    ON_WM_SETFOCUS()
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
    ON_WM_MOUSEMOVE()
    ON_WM_MOUSELEAVE()
    ON_WM_LBUTTONUP()
END_MESSAGE_MAP()

CDocWorkspaceWnd::CDocWorkspaceWnd() = default;

CDocWorkspaceWnd::~CDocWorkspaceWnd()
{
    if (m_tabFont.GetSafeHandle())
        m_tabFont.DeleteObject();
}

BOOL CDocWorkspaceWnd::CreateWorkspace(CWnd* pParent, UINT nID)
{
    LPCTSTR lpszClass = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        nullptr,
        nullptr
    );
    return Create(
        lpszClass,
        _T("MountainsLabDocWorkspace"),
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        CRect(0, 0, 800, 600),
        pParent,
        nID
    );
}

void CDocWorkspaceWnd::AttachCanvasView(CDocCanvasView* pView, IM11CanvasHost* pHost)
{
    m_pCanvasView = pView;
    m_pHost = pHost;
    UpdateChildLayout();
}

void CDocWorkspaceWnd::SetTabTitle(const std::wstring& title)
{
    const std::wstring clean = title.empty() ? L"Document" : title;
    if (m_tabTitle == clean)
        return;
    m_tabTitle = clean;
    if (GetSafeHwnd() && m_tabBarVisible)
    {
        CRect rc;
        GetClientRect(&rc);
        rc.bottom = (std::min<LONG>)(rc.bottom, kTabBarHeight);
        InvalidateRect(&rc, FALSE);
    }
}

void CDocWorkspaceWnd::SetDarkTheme(bool dark)
{
    if (m_darkTheme == dark)
        return;
    m_darkTheme = dark;
    if (GetSafeHwnd() && m_tabBarVisible)
    {
        CRect rc;
        GetClientRect(&rc);
        rc.bottom = (std::min<LONG>)(rc.bottom, kTabBarHeight);
        InvalidateRect(&rc, FALSE);
    }
}

void CDocWorkspaceWnd::SetTabBarVisible(bool visible)
{
    if (m_tabBarVisible == visible)
        return;
    m_tabBarVisible = visible;
    m_hoverClose = false;
    UpdateChildLayout();
    if (GetSafeHwnd())
        Invalidate(FALSE);
}

void CDocWorkspaceWnd::UpdateChildLayout()
{
    if (!GetSafeHwnd() || !m_pCanvasView || !m_pCanvasView->GetSafeHwnd())
        return;
    CRect rc;
    GetClientRect(&rc);
    const int tabH = m_tabBarVisible ? kTabBarHeight : 0;
    const int childH = (std::max)(0, rc.Height() - tabH);
    m_pCanvasView->MoveWindow(0, tabH, rc.Width(), childH, TRUE);
}

void CDocWorkspaceWnd::EnsureTabFont()
{
    if (m_tabFont.GetSafeHandle())
        return;
    LOGFONTW lf{};
    lf.lfHeight = -13; // ~9.5pt @ 96 DPI
    lf.lfWeight = FW_SEMIBOLD;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    wcsncpy_s(lf.lfFaceName, L"Microsoft YaHei UI", _TRUNCATE);
    m_tabFont.CreateFontIndirectW(&lf);
}

void CDocWorkspaceWnd::ComputeTabRects(int clientW, CRect& outTabRc, CRect& outCloseRc) const
{
    const int maxTabW = (std::max)(140, (std::min)(360, clientW - 12));
    int tabW = 190;
    if (GetSafeHwnd())
    {
        CClientDC dc(const_cast<CDocWorkspaceWnd*>(this));
        CFont* pOld = m_tabFont.GetSafeHandle()
            ? dc.SelectObject(const_cast<CFont*>(&m_tabFont))
            : nullptr;
        CSize sz = dc.GetTextExtent(m_tabTitle.c_str(), static_cast<int>(m_tabTitle.size()));
        if (pOld)
            dc.SelectObject(pOld);
        tabW = (std::clamp)(static_cast<int>(sz.cx) + 46, 150, maxTabW);
    }
    outTabRc.SetRect(4, 2, 4 + tabW, kTabBarHeight);
    outCloseRc.SetRect(outTabRc.right - 22, outTabRc.top + 5, outTabRc.right - 6, outTabRc.top + 21);
}

int CDocWorkspaceWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;
    EnsureTabFont();
    return 0;
}

void CDocWorkspaceWnd::OnDestroy()
{
    if (m_tabFont.GetSafeHandle())
        m_tabFont.DeleteObject();
    CWnd::OnDestroy();
}

void CDocWorkspaceWnd::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    if (nType == SIZE_MINIMIZED)
        return;
    UpdateChildLayout();
}

void CDocWorkspaceWnd::OnSetFocus(CWnd* pOldWnd)
{
    CWnd::OnSetFocus(pOldWnd);
    if (m_pCanvasView && m_pCanvasView->GetSafeHwnd())
        m_pCanvasView->SetFocus();
}

BOOL CDocWorkspaceWnd::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

void CDocWorkspaceWnd::OnPaint()
{
    CPaintDC dc(this);
    if (!m_tabBarVisible)
        return;

    CRect rc;
    GetClientRect(&rc);
    if (rc.Width() <= 0 || rc.Height() <= 0)
        return;

    EnsureTabFont();

    const COLORREF clrStripBg   = m_darkTheme ? RGB(10, 29, 44)   : RGB(230, 237, 244);
    const COLORREF clrBottomSep = m_darkTheme ? RGB(26, 56, 78)   : RGB(194, 206, 220);
    const COLORREF clrTabBg     = m_darkTheme ? RGB(20, 52, 76)   : RGB(252, 254, 255);
    const COLORREF clrTabBorder = m_darkTheme ? RGB(34, 74, 102)  : RGB(190, 204, 218);
    const COLORREF clrAccent    = RGB(20, 150, 162);
    const COLORREF clrText      = m_darkTheme ? RGB(234, 242, 249) : RGB(22, 40, 56);
    const COLORREF clrCloseBg   = m_darkTheme ? RGB(42, 84, 114)  : RGB(214, 226, 238);
    const COLORREF clrCloseFg   = m_hoverClose
        ? (m_darkTheme ? RGB(248, 252, 255) : RGB(18, 34, 48))
        : (m_darkTheme ? RGB(164, 188, 208) : RGB(96, 118, 138));

    CRect stripRc(0, 0, rc.Width(), kTabBarHeight);
    dc.FillSolidRect(&stripRc, clrStripBg);
    dc.FillSolidRect(0, kTabBarHeight - 1, rc.Width(), 1, clrBottomSep);

    CRect tabRc, closeRc;
    ComputeTabRects(rc.Width(), tabRc, closeRc);

    // Active tab body
    dc.FillSolidRect(&tabRc, clrTabBg);
    // Subtle left/right borders
    dc.FillSolidRect(tabRc.left, tabRc.top, 1, tabRc.Height(), clrTabBorder);
    dc.FillSolidRect(tabRc.right - 1, tabRc.top, 1, tabRc.Height(), clrTabBorder);
    // 2px top teal accent stripe
    dc.FillSolidRect(tabRc.left, tabRc.top, tabRc.Width(), 2, clrAccent);

    // Tab title
    CFont* pOldFont = m_tabFont.GetSafeHandle() ? dc.SelectObject(&m_tabFont) : nullptr;
    const int oldBk = dc.SetBkMode(TRANSPARENT);
    const COLORREF oldText = dc.SetTextColor(clrText);

    CRect textRc(tabRc.left + 10, tabRc.top + 3, closeRc.left - 4, tabRc.bottom - 1);
    ::DrawTextW(
        dc.GetSafeHdc(),
        m_tabTitle.c_str(),
        static_cast<int>(m_tabTitle.size()),
        &textRc,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX
    );

    dc.SetTextColor(oldText);
    dc.SetBkMode(oldBk);
    if (pOldFont)
        dc.SelectObject(pOldFont);

    // Close 'x' button
    if (m_hoverClose)
        dc.FillSolidRect(&closeRc, clrCloseBg);

    CPen xPen(PS_SOLID, 1, clrCloseFg);
    CPen* pOldPen = dc.SelectObject(&xPen);
    const int cx = (closeRc.left + closeRc.right) / 2;
    const int cy = (closeRc.top + closeRc.bottom) / 2;
    dc.MoveTo(cx - 3, cy - 3);
    dc.LineTo(cx + 4, cy + 4);
    dc.MoveTo(cx + 3, cy - 3);
    dc.LineTo(cx - 4, cy + 4);
    if (pOldPen)
        dc.SelectObject(pOldPen);
}

void CDocWorkspaceWnd::OnMouseMove(UINT nFlags, CPoint point)
{
    CWnd::OnMouseMove(nFlags, point);
    if (!m_tabBarVisible)
        return;

    if (!m_trackingLeave)
    {
        TRACKMOUSEEVENT tme{};
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = m_hWnd;
        if (::TrackMouseEvent(&tme))
            m_trackingLeave = true;
    }

    CRect rc, tabRc, closeRc;
    GetClientRect(&rc);
    ComputeTabRects(rc.Width(), tabRc, closeRc);
    const bool overClose = closeRc.PtInRect(point) != FALSE;
    if (overClose != m_hoverClose)
    {
        m_hoverClose = overClose;
        InvalidateRect(&closeRc, FALSE);
    }
}

void CDocWorkspaceWnd::OnMouseLeave()
{
    m_trackingLeave = false;
    if (m_hoverClose)
    {
        m_hoverClose = false;
        CRect rc;
        GetClientRect(&rc);
        rc.bottom = (std::min<LONG>)(rc.bottom, kTabBarHeight);
        InvalidateRect(&rc, FALSE);
    }
    CWnd::OnMouseLeave();
}

void CDocWorkspaceWnd::OnLButtonUp(UINT nFlags, CPoint point)
{
    CWnd::OnLButtonUp(nFlags, point);
    if (!m_tabBarVisible)
        return;

    CRect rc, tabRc, closeRc;
    GetClientRect(&rc);
    ComputeTabRects(rc.Width(), tabRc, closeRc);
    if (closeRc.PtInRect(point))
    {
        if (m_pHost)
            m_pHost->OnWorkspaceCloseTabRequested();
    }
}
