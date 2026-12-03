#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#if !defined(__AFXWIN_H__) && !defined(_WINDOWS_)
#include <afxwin.h>
#endif

#include "core/m11_compute_engine.hpp"
#include "core/m11_canvas_renderer.hpp"

struct IM11CanvasHost
{
    virtual ~IM11CanvasHost() = default;
    virtual void OnCanvasFrameSelected(int frameIdx) = 0;
    virtual void OnCanvasAnnotationSelected(int annotIdx) = 0;
    virtual void OnCanvasAnnotationEditRequested(int annotIdx) = 0;
    virtual void OnCanvasAnnotationDeleted(int annotIdx) = 0;
    virtual void OnCanvasGeometryChanged() = 0;
    virtual void OnCanvasCutlineChanged(double x0, double y0, double x1, double y1, bool recompute) = 0;
    virtual void OnCanvasCursorPointChanged(double normX, double normY) = 0;
    virtual void OnCanvasCursorMoved(bool valid, double xUm, double yUm, double zUm) = 0;
    virtual void OnCanvasZoomChanged(double newZoom) = 0;
    virtual void OnCanvasAutoFitZoomChanged(double /*newZoom*/) {}
    virtual void OnWorkspaceCloseTabRequested() {}
    virtual void OnCanvasFramePropsRequested(int frameIdx) = 0;
    virtual void OnCanvasFrameContextMenu(CPoint screenPt, int frameIdx) = 0;
    virtual void OnCanvasBeforeInteractiveChange() {}
    virtual void OnCanvasVolumeSmrChanged(double smr1Pct, double smr2Pct, bool commit) {}
    virtual void OnCanvasColorbarStopColorPick(int stopIdx) {}
    virtual void OnCanvasColorbarContextMenu(CPoint screenPt) {}
    virtual void OnCanvasForceVolumePixelChanged(int /*ix*/, int /*iy*/) {}
    virtual void OnCanvasTomographySliceChanged(int /*sx*/, int /*sy*/, int /*sz*/) {}
    virtual void OnCanvasChartHoverText(const std::wstring& /*readout*/) {}
    virtual void OnCanvasQuickMaximizeToggled(bool /*fullscreen*/) {}
};

class CDocCanvasView : public CWnd
{
public:
    CDocCanvasView();
    virtual ~CDocCanvasView();

    BOOL CreateView(CWnd* pParent, UINT nID = AFX_IDW_PANE_FIRST);

    void BindDocument(
        m11::CanvasViewState* pState,
        const mt::StudiableGrid* pGrid,
        const mt::MetrologyResults* pResults,
        IM11CanvasHost* pHost
    );

    void RefreshCanvas(bool immediate = false);
    m11::A4SheetMetrics GetSheetMetrics() const;
    void SetAutoFitZoom(bool enabled, int mode = 0);
    bool IsAutoFitZoom() const { return m_autoFitZoom; }
    int GetAutoFitMode() const { return m_autoFitMode; }
    bool ApplyAutoFitZoomNow();
    void ApplyAutoFitZoomForSize(int cx, int cy);
    void ApplyAnchoredZoom(double nextZoom, CPoint clientPt);
    void ApplySmartSnapMoveForTest(int frameIdx, float rawNx, float rawNy, const m11::A4SheetMetrics& m);
    void ClearSnapGuides();
    bool HandleQuickMaxClickForTest(CPoint pt, const m11::A4SheetMetrics& m);

protected:
    enum class DragMode
    {
        None = 0,
        MoveAnnot,
        ResizeAnnot,
        DragCalloutTip,
        MoveFrame,
        ResizeFrame,
        Cutline2D,
        CutlineP0,
        CutlineP1,
        CutlineMove,
        Crosshair2D,
        ProfileScrub,
        Orbit3D,
        OrbitShellCad,
        LightOrb,
        CaliperDual1,
        CaliperDual2,
        Caliper2DP0,
        Caliper2DP1,
        CaliperStepA1,
        CaliperStepA2,
        CaliperStepB1,
        CaliperStepB2,
        CaliperArc0,
        CaliperArc1,
        CaliperArc2,
        HyperCursor2D,
        HyperBandLo,
        HyperBandHi,
        ColocWipe,
        VolSmr1,
        VolSmr2,
        ColorbarHandle,
        VScroll,
        HScroll,
        Pan,
        Pan3D,
        FreeCutlineDrag,
        RoiMove,
        RoiResize
    };

    RECT GetEffectiveFrameRect(const m11::A4SheetMetrics& m, int frameIdx) const;
    bool HitTest2DRoi(const m11::A4SheetMetrics& m, CPoint clientPt, int& outFrameIdx, int& outMode, RECT* outPlotRc = nullptr) const;
    int HitTestFrameIndex(const m11::A4SheetMetrics& m, CPoint pt) const;
    int HitTestAnnotIndex(const m11::A4SheetMetrics& m, CPoint pt) const;
    int HitTestQuickMaxBtn(const m11::A4SheetMetrics& m, CPoint pt) const;
    void ToggleQuickMaxFrame(int frameIdx);
    void SelectFrameIndex(int frameIdx);
    void ApplyCutlineAtPoint(const RECT& frameRc, CPoint pt, UINT nFlags);
    bool ComputeA4CutlineHit(POINT a4pt, DragMode& outMode) const;
    bool ComputeA4Caliper2DHit(POINT a4pt, DragMode& outMode) const;
    bool ComputeA4ProfileCaliperHit(POINT a4pt, DragMode& outMode) const;
    bool HitTestLightOrbA4(POINT a4pt, UINT nFlags) const;
    bool ComputeA4HyperBandHit(POINT a4pt, DragMode& outMode, bool allowInteriorPick) const;
    bool ComputeA4VolSmrHit(POINT a4pt, DragMode& outMode) const;
    bool HitTestA4Colorbar(POINT a4pt, int& outHandle, RECT& outBarRc, bool* outInsideZone = nullptr) const;
    void UpdateHyperCursorFromA4Pt(POINT a4pt);
    void UpdateHyperBandFromA4Pt(POINT a4pt, DragMode mode);
    void UpdateColocWipeFromA4Pt(POINT a4pt);
    void UpdateCrosshairFrom2DA4Pt(POINT a4pt);
    void UpdateScrubFromProfileA4Pt(POINT a4pt);
    void NotifyInteractiveChangeOnce();
    void EndDrag();
    void CollectSnapTargets(int excludeFrameIdx, int excludeAnnotIdx,
                            std::vector<float>& outV, std::vector<float>& outH) const;
    void ApplySmartSnapMove(float& ioX, float& ioY, float w, float h,
                            int excludeFrameIdx, int excludeAnnotIdx, const m11::A4SheetMetrics& m);
    void ApplySmartSnapResize(float& ioL, float& ioT, float& ioR, float& ioB,
                              int handle, float minW, float minH,
                              int excludeFrameIdx, int excludeAnnotIdx, const m11::A4SheetMetrics& m);

protected:
    m11::CanvasViewState* m_pState = nullptr;
    const mt::StudiableGrid* m_pGrid = nullptr;
    const mt::MetrologyResults* m_pResults = nullptr;
    IM11CanvasHost* m_pHost = nullptr;

    DragMode m_dragMode = DragMode::None;
    int m_dragIdx = -1;
    int m_dragHandle = -1;
    CPoint m_dragStartPt{0, 0};
    POINT m_dragStartA4{0, 0};
    CPoint m_lastMousePt{0, 0};
    float m_origRect[4]{0.0f, 0.0f, 0.0f, 0.0f};
    struct FrameDragOrig { size_t idx; float nx; float ny; };
    std::vector<FrameDragOrig> m_origMultiFrames;
    float m_origCalloutTip[2]{-1.0f, -1.0f};
    double m_origCut[4]{0.0, 0.0, 1.0, 0.5};
    double m_origScrollX = 0.0;
    double m_origScrollY = 0.0;
    double m_origRoi[4]{0.25, 0.25, 0.75, 0.75};
    RECT m_dragRoiPlotRc{0, 0, 0, 0};
    RECT m_dragCbBarRc{0, 0, 0, 0};
    bool m_dragUndoPushed = false;
    bool m_trackingMouseLeave = false;
    bool m_inMouseMove = false;
    bool m_autoFitZoom = true;
    int m_autoFitMode = 0; // 0 = whole page, 1 = page width
    LONGLONG m_lastDragPaintQpc = 0;

    void ClearInteractiveDragAndRefresh();
    void RefreshHover2DLoupeAtCursor(CPoint clientPt);

public:
    virtual BOOL PreTranslateMessage(MSG* pMsg) override;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnPaint();
    afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
    afx_msg void OnMButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnMButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnMouseLeave();
    afx_msg void OnKillFocus(CWnd* pNewWnd);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnSysKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnSysKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnCancelMode();
    afx_msg void OnCaptureChanged(CWnd* pWnd);
    afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);

    DECLARE_MESSAGE_MAP()
};

class CDocWorkspaceWnd : public CWnd
{
public:
    static constexpr int kTabBarHeight = 26;

    CDocWorkspaceWnd();
    virtual ~CDocWorkspaceWnd();

    BOOL CreateWorkspace(CWnd* pParent, UINT nID = AFX_IDW_PANE_FIRST);
    void AttachCanvasView(CDocCanvasView* pView, IM11CanvasHost* pHost);
    void SetTabTitle(const std::wstring& title);
    const std::wstring& GetTabTitle() const { return m_tabTitle; }
    void SetDarkTheme(bool dark);
    void SetTabBarVisible(bool visible);
    bool IsTabBarVisible() const { return m_tabBarVisible; }
    int GetTabBarHeight() const { return m_tabBarVisible ? kTabBarHeight : 0; }
    void UpdateChildLayout();

protected:
    void EnsureTabFont();
    void ComputeTabRects(int clientW, CRect& outTabRc, CRect& outCloseRc) const;

    CDocCanvasView* m_pCanvasView = nullptr;
    IM11CanvasHost* m_pHost = nullptr;
    std::wstring m_tabTitle = L"表面形貌测量分析报告";
    bool m_darkTheme = true;
    bool m_tabBarVisible = true;
    bool m_hoverClose = false;
    bool m_trackingLeave = false;
    CFont m_tabFont;

    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnSetFocus(CWnd* pOldWnd);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnPaint();
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnMouseLeave();
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);

    DECLARE_MESSAGE_MAP()
};

using CPortableDocView = CDocCanvasView;
