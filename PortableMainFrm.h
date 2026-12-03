#pragma once

#include "Resource.h"
#include "PortableDocView.h"
#include "core/m11_compute_engine.hpp"
#include "core/m11_canvas_renderer.hpp"
#include "core/m11_gl_mre_renderer.hpp"
#include "core/m11_portable_native_helpers.hpp"
#include "core/m11_project_io.hpp"
#include "core/m11_stitching_engine.hpp"
#include "core/m11_hyperspectral.hpp"
#include "core/m11_coloc_subtract.hpp"
#include "core/m11_undo_stack.hpp"
#include "core/m11_template_io.hpp"
#include "core/m11_pdf_exporter.hpp"
#include "core/m11_product_config.hpp"
#include "core/m11_i18n_lang.hpp"
#include "core/m11_gif_trajectory.hpp"
#include "ui/m11_portable_theme.hpp"
#include "ui/m11_portable_ribbon.hpp"
#include "ui/m11_portable_docking.hpp"
#include "ui/m11_portable_dialogs.hpp"
#include "generated/m11_smartflow_catalog.hpp"
#include "ui/m11_ribbon_keymap.hpp"

#include <memory>
#include <string>
#include <utility>
#include <vector>

class CPortableMainFrame
    : public CFrameWndEx
    , public IM11CanvasHost
{
public:
    CPortableMainFrame();
    virtual ~CPortableMainFrame();

public:
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs) override;
    virtual BOOL OnCmdMsg(UINT nID, int nCode, void* pExtra, AFX_CMDHANDLERINFO* pHandlerInfo) override;
    virtual BOOL PreTranslateMessage(MSG* pMsg) override;

    static constexpr UINT CMD_FRAME_BRING_FRONT      = 4623u;
    static constexpr UINT CMD_FRAME_SEND_BACK        = 4624u;
    static constexpr UINT CMD_FRAME_AUTO_GRID        = 4625u;
    static constexpr UINT CMD_FRAME_COPY_CLIP_SINGLE = 4626u;

    bool IsDocumentDirty() const noexcept { return m_isDirty; }
    std::wstring FormatDocumentTitle() const;
    bool SaveProjectM11ToPath(const std::wstring& path);
    void PushUndoSnapshot(const std::wstring& label);

    // IM11CanvasHost overrides
    virtual void OnCanvasBeforeInteractiveChange() override;
    virtual void OnCanvasFrameSelected(int frameIdx) override;
    virtual void OnCanvasAnnotationSelected(int annotIdx) override;
    virtual void OnCanvasAnnotationEditRequested(int annotIdx) override;
    virtual void OnCanvasAnnotationDeleted(int annotIdx) override;
    virtual void OnCanvasGeometryChanged() override;
    virtual void OnCanvasCutlineChanged(double x0, double y0, double x1, double y1, bool recompute) override;
    virtual void OnCanvasVolumeSmrChanged(double smr1Pct, double smr2Pct, bool commit) override;
    virtual void OnCanvasCursorPointChanged(double normX, double normY) override;
    virtual void OnCanvasCursorMoved(bool valid, double xUm, double yUm, double zUm) override;
    virtual void OnCanvasZoomChanged(double newZoom) override;
    virtual void OnCanvasAutoFitZoomChanged(double newZoom) override;
    virtual void OnWorkspaceCloseTabRequested() override;
    virtual void OnCanvasFramePropsRequested(int frameIdx) override;
    virtual void OnCanvasFrameContextMenu(CPoint screenPt, int frameIdx) override;
    virtual void OnCanvasColorbarStopColorPick(int stopIdx) override;
    virtual void OnCanvasColorbarContextMenu(CPoint screenPt) override;
    bool BuildCanvasFrameContextMenu(CMenu& menu, int frameIdx) const;
    bool BuildColorbarContextMenu(CMenu& menu) const;
    static constexpr UINT GetColorbarTrackPopupFlags() noexcept
    {
        return TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY;
    }
    virtual void OnCanvasForceVolumePixelChanged(int ix, int iy) override;
    virtual void OnCanvasTomographySliceChanged(int sx, int sy, int sz) override;
    virtual void OnCanvasChartHoverText(const std::wstring& readout) override;
    virtual void OnCanvasQuickMaximizeToggled(bool fullscreen) override;

    static bool IsCommandExplicitlyHandled(UINT nID, size_t sampleCount);
    static bool IsSurfaceContextKind(int kind) noexcept;
    bool TestCommandEnabledForPreview(const mt::StudiableGrid& previewGrid, bool docLocked, UINT id);
    const m11::portable_ui::CM11PortableRibbonBar& GetPortableRibbonBar() const { return m_wndRibbonBar; }
    void SetProductPersonaForTest(int productIdx) { m_productConfig.selected_product_idx = productIdx; }
    void SetGridAndResultsForTest(const mt::StudiableGrid& g, const mt::MetrologyResults& r)
    {
        m_baseGrid = g;
        m_curGrid = g;
        m_results = r;
        ++m_viewState.grid_revision;
        RefreshCurGridZBounds();
    }
    void RefreshCurGridZBounds();
    std::wstring FormatCursorDimTextForTest() const { return FormatCursorDimText(); }
    std::wstring FormatReadyStatusTextForTest() const;
    void SetStatusTipForTest(const std::wstring& tip) { m_statusTip = tip; }
    void SetToleranceForTest(bool enabled, int paramIdx, double minVal, double maxVal)
    {
        m_tolParams.enabled = enabled;
        m_tolParams.param_idx = (std::clamp)(paramIdx, 0, mt::kParamCount - 1);
        m_tolParams.min_val = minVal;
        m_tolParams.max_val = maxVal;
        ++m_viewState.grid_revision;
        SyncAllPanes();
    }
    double GetHoverZForTest() const noexcept { return m_hoverZ; }
    bool HandleKeyShortcut(UINT nChar, bool ctrl, bool shift, bool alt);
    bool CloneReportPage(int pageIdx = -1);
    bool MoveReportPage(int pageIdx, int delta);
    m11::CanvasViewState& GetViewStateForTest() { return m_viewState; }
    CPortableDocView& GetCanvasViewForTest() { return m_wndView; }
    CDocWorkspaceWnd& GetWorkspaceWndForTest() { return m_wndWorkspace; }
    size_t GetUndoCountForTest() const { return m_undoStack.UndoSize(); }
    std::wstring GetStatusTipForTest() const { return m_statusTip; }
    m11::ui::CM11WorkflowPane& GetWorkflowPaneForTest() { return m_paneWorkflow; }
    m11::ui::CM11ResultsPane& GetResultsPaneForTest() { return m_paneResults; }
    void PushUndoSnapshotForTest(const std::wstring& label) { PushUndoSnapshot(label); }
    void DispatchUndoStepsForTest(int steps) { OnM11UndoSteps(static_cast<WPARAM>(steps), 0); }
    void DispatchRedoStepsForTest(int steps) { OnM11RedoSteps(static_cast<WPARAM>(steps), 0); }
    bool IsImmersiveModeForTest() const { return m_bImmersiveMode; }
    void SetCustomPalettePathForTest(const std::wstring& path)
    {
        m_customPaletteOverridePath = path;
        RefreshCustomPaletteCachedState();
    }
    void SetPaneVisibilitiesForTest(bool pv, bool fe, bool wf, bool rs)
    {
        if (m_hostPageViewer.GetSafeHwnd())   m_hostPageViewer.ShowPane(pv ? TRUE : FALSE, FALSE, FALSE);
        if (m_hostFileExplorer.GetSafeHwnd()) m_hostFileExplorer.ShowPane(fe ? TRUE : FALSE, FALSE, FALSE);
        if (m_hostWorkflow.GetSafeHwnd())     m_hostWorkflow.ShowPane(wf ? TRUE : FALSE, FALSE, FALSE);
        if (m_hostResults.GetSafeHwnd())      m_hostResults.ShowPane(rs ? TRUE : FALSE, FALSE, FALSE);
        AdjustDockingLayout();
        RecalcLayout();
    }
    void GetPaneVisibilitiesForTest(bool& pv, bool& fe, bool& wf, bool& rs) const
    {
        pv = (m_hostPageViewer.GetSafeHwnd() != nullptr) && (m_hostPageViewer.IsVisible() != FALSE);
        fe = (m_hostFileExplorer.GetSafeHwnd() != nullptr) && (m_hostFileExplorer.IsVisible() != FALSE);
        wf = (m_hostWorkflow.GetSafeHwnd() != nullptr) && (m_hostWorkflow.IsVisible() != FALSE);
        rs = (m_hostResults.GetSafeHwnd() != nullptr) && (m_hostResults.IsVisible() != FALSE);
    }
    std::vector<mt::OpRecord>& GetOpsForTest() { return m_ops; }
    const mt::StudiableGrid& GetCurGridForTest() const { return m_curGrid; }
    const mt::MetrologyResults& GetResultsForTest() const { return m_results; }
    void ExecutePipelineForTest() { ExecutePipeline(); }
    void DispatchM11CommandForTest(UINT nID) { OnM11Command(nID); }
    void InitCppDllForTest(const std::wstring& exeDir) { m_cppDll.init(exeDir); }
    void ShutdownCppDllForTest() { m_cppDll.shutdown(); }
    bool ExportCsvToPathForTest(const std::wstring& outPath, bool exportBatchSpc = false)
    {
        return ExportCsvToPath(outPath, exportBatchSpc);
    }
    void SetSuppressMruForTest(bool suppress) { m_suppressMruWrite = suppress; }
    void InsertAnnotationInteractiveForTest(
        int kind,
        const std::wstring& defaultText,
        float normW,
        float normH,
        COLORREF bgCol,
        bool showDialog
    )
    {
        InsertAnnotationInteractive(kind, defaultText, normW, normH, bgCol, showDialog);
    }
    bool LoadSampleFilePath(const std::wstring& path, const std::wstring& label);
    bool RunStep12UndoSelfTest(std::string& outLog);
    bool ExportDeliveryBundleToDir(
        const std::wstring& targetParentDir,
        const std::wstring& explicitBundleFolder = L"",
        m11::pdf::DeliveryBundleSummary* outSummary = nullptr
    );

protected:
    BOOL CreateStatusBar();
    void UpdateStatusBarWidgets();
    std::wstring FormatCursorDimText() const;
    void UpdateFrameTitle();
    void SyncAllPanes();

    void DiscoverInitialSamples();
    bool LoadSampleByIndex(int idx);
    bool LoadSampleDescriptor(const mt::SampleDescriptor& desc);
    bool LoadHyperspectralCubeFromPath(const std::wstring& path);
    bool ApplyTemplateFileFromPath(const std::wstring& path);
    const mt::StudiableGrid* GetPreviewGrid() const { return !m_curGrid.empty() ? &m_curGrid : &m_baseGrid; }
    bool LoadProjectM11FromPath(const std::wstring& path);
    void PromptSaveProjectM11();
    void PromptOpenProjectM11();
    void ExecutePipeline();
    void ApplyZoomDouble(double newZoom);
    void ApplyZoomPercent(int zoomPct);
    void ToggleTheme();
    void SetStudySubmode(int submode);

    void PushOp(const std::string& opId, const std::wstring& label, double cutoff = 0.0,
                bool waviness = false, double p1 = 0.0, double p2 = 0.0, double p3 = 0.0, bool flag1 = false);
    m11::PortableDocSnapshot CaptureCurrentSnapshot(const std::wstring& label);
    void RestoreSnapshot(const m11::PortableDocSnapshot& snap);
    void UndoOp();
    void RedoOp();
    void PerformUndoSteps(int steps);
    void PerformRedoSteps(int steps);
    void SyncWorkflowUndoHistory();
    void EditOpAtIndex(int opIdx);

    void PromptOpenSampleFile();
    void PromptSaveSurFile();
    void PromptExportPdf();
    void PromptExportHtmlReport();
    void PromptExportPublicationSubFigures();
    void PromptExportPngImg();
    void PromptExportRtfOrTxt();
    void PromptExportCsv();
    bool ExportCsvToPath(const std::wstring& outPath, bool exportBatchSpc);
    void PromptExportTxt();
    void PromptPrintNativeDialog();
    void OpenBackstageDialog();
    void OpenLevelingDialog();
    void OpenFormRemovalDialog();
    void OpenFilterSettingsDialog(int preselectKind = 0);
    void OpenSpatialFilterDialog(int presetIdx = 0);
    void OpenFftSpectrumFilterDialog();
    void OpenSmartFlowManagerDialog();
    void OpenGlobalPrefsDialog();
    void OpenExamplesBrowserDialog();
    void OpenTrajectoryGifDialog();
    void ToggleUiLanguage();
    void LoadPageSetupIni();
    void SavePageSetupIni() const;
    void ApplyGlobalPrefs(const m11::ui::GlobalOpPrefs& prefs);
    void OpenToleranceDialog(int preselectParamIdx = -1);
    void OpenViewPropsDialog();
    void OpenWelcomeDialog();
    void OpenHelpQuickGuideDialog(int initialTab = 0);
    void OpenZoomDialog();
    void OpenPageSetupDialog();
    void OpenPortableEngineStatusDialog();
    void OpenPortableAboutDialog();
    void OpenProductConfigDialog();
    void OpenCdTrenchDialog();
    void OpenShellCadDialog();
    void OpenSem3DReconDialog();
    void OpenSemColorizeDialog();
    void OpenAfmForceDialog();
    void OpenFiberAnalysisDialog();
    void OpenThicknessDialog();
    void OpenForceVolumeDialog();
    void OpenTomographyDialog();
    bool IsActiveFrameSurfaceContext() const;
    void AutoPopulateNominalCadForPath(const std::wstring& loadedPath);
    void OpenStudiablePropsDialog(bool readOnlyDeviceInfo);
    void OpenRenameStudiableDialog();
    void PromptReplaceStudiable();
    void PromptReplaceCubeOrStudiable();
    void DeleteCurrentStudiable();
    void PromptExportThisStudiable();
    void OpenResultCalculatorDialog();
    void OpenHyperspectralDialog();
    void OpenStitchingDialog();
    void OpenSurfaceSubtractDialog();
    void OpenColocalizationDialog();
    void OpenBatchProcessDialog();
    void OpenBatchProcessDialogWithFiles(const std::vector<std::wstring>& presetFiles);
    void OpenStitchingDialogWithFiles(const std::vector<std::wstring>& presetFiles);
    void OpenMaskEditorDialog(int editOpIdx = -1);
    void OpenTemplateGalleryDialog();
    void OpenReportHeaderSetupDialog();
    void OpenMotifAnalysisDialog();
    void PinCaliperOrCursorAnnotation();
    void CopyToSystemClipboard(bool forceFullPage);
    void ApplySmartFlowPreset(const wchar_t* presetId, const std::vector<std::pair<int, int>>& studyFrames);
    void SetStudyLayoutKinds(const std::vector<std::pair<int, int>>& studyFrames);
    void FocusOrInsertStudyFrame(int kind, int submode = 0, const std::wstring& customTitle = L"", bool pushUndo = true);

    void InsertAnnotationInteractive(int kind, const std::wstring& defaultText,
                                     float normW, float normH, COLORREF bgCol, bool showDialog);
    void PromptInsertImageAnnotation();
    bool InsertImageAnnotationFromPath(const std::wstring& path);
    void EditAnnotationAtIndex(int annotIdx);

    bool IsLeftPanelVisible() const;
    void SetLeftPanelVisible(bool visible);
    bool IsWorkflowPanelVisible() const;
    void SetWorkflowPanelVisible(bool visible);
    bool IsResultsPanelVisible() const;
    void SetResultsPanelVisible(bool visible);
    bool IsRightPanelVisible() const;
    void SetRightPanelVisible(bool visible);
    bool IsStatusBarVisible() const;
    void SetStatusBarVisible(bool visible);
    void ResetDefaultDockLayout();
    void AlignOrDistributeFrames(UINT cmdId);
    void ExtractRoiToWorkflow();
    void ToggleImmersiveCanvasMode();
    std::wstring ResolveCustomPaletteIniPath() const;
    void RefreshCustomPaletteCachedState();
    void UpdateCursorDimPane(bool immediate);
    void RecordUserMruIfAllowed(const std::wstring& path);

    bool IsPortableCommandSupported(UINT nID) const;
    bool IsCommandBlockedWhenLocked(UINT nID) const;

protected:
    m11::portable_ui::CM11PortableRibbonBar m_wndRibbonBar;
    m11::portable_ui::CM11PortableRibbonStatusBar m_wndStatusBar;

    m11::ui::CM11DockPaneHost m_hostPageViewer;
    m11::ui::CM11DockPaneHost m_hostFileExplorer;
    m11::ui::CM11DockPaneHost m_hostWorkflow;
    m11::ui::CM11DockPaneHost m_hostResults;
    m11::ui::M11PortableDockingPanes m_dockPanes;

    m11::ui::CM11PageViewerPane m_panePageViewer;
    m11::ui::CM11FileExplorerPane m_paneFileExplorer;
    m11::ui::CM11WorkflowPane m_paneWorkflow;
    m11::ui::CM11ResultsPane m_paneResults;

    CDocWorkspaceWnd m_wndWorkspace;
    CPortableDocView m_wndView;

    std::wstring m_exeDir;
    mt::CppRefDll m_cppDll;
    std::vector<mt::SampleDescriptor> m_samples;
    int m_activeSampleIdx = -1;

    mt::StudiableGrid m_baseGrid;
    std::shared_ptr<const mt::StudiableGrid> m_baseGridSnap;
    mt::StudiableGrid m_curGrid;
    std::vector<mt::OpRecord> m_ops;
    m11::UndoRedoStack m_undoStack;
    std::vector<mt::CustomUserVar> m_userVars;
    mt::PipelineConfig m_pipeCfg;
    mt::MetrologyResults m_results;
    m11::CanvasViewState m_viewState;
    m11::ui::ToleranceDlgParams m_tolParams;
    m11::product::ProductConfigState m_productConfig;
    m11::sem::Sem3DReconParams m_sem3dParams;
    m11::spip::ForceCurveData m_afmForceData;
    std::wstring m_afmLoadedSourcePath;

    bool m_clipHasAnnot = false;
    m11::DocAnnotation m_clipAnnot;
    bool m_clipHasFrame = false;
    m11::StudyFrameItem m_clipFrame;

    bool m_hoverValid = false;
    double m_hoverX = 0.0;
    double m_hoverY = 0.0;
    double m_hoverZ = 0.0;
    double m_curGridZMin = 0.0;
    double m_curGridZMax = 0.0;
    bool m_curGridZBoundsValid = false;
    std::wstring m_hoverChartText;
    std::wstring m_statusTip = L"就绪";
    bool m_isDirty = false;
    bool m_nudgeUndoMerged = false;
    bool m_suppressMruWrite = false;
    bool m_bImmersiveMode = false;
    bool m_preImmersivePageVis = true;
    bool m_preImmersiveExplorerVis = true;
    bool m_preImmersiveWorkflowVis = true;
    bool m_preImmersiveResultsVis = true;
    std::wstring m_customPaletteOverridePath;
    bool m_hasCustomPaletteCached = false;
    ULONGLONG m_lastStatusRedrawTick = 0;
    m11::ui::GlobalOpPrefs m_globalPrefs;

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnDestroy();
    afx_msg void OnClose();
    afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg LRESULT OnDpiChangedMsg(WPARAM wParam, LPARAM lParam);
    void OnDpiChanged(UINT nDpiX, UINT nDpiY, LPRECT pRect);
    afx_msg void OnSetFocus(CWnd* pOldWnd);
    afx_msg void OnDropFiles(HDROP hDropInfo);
    afx_msg void OnZoomSliderChanged();
    afx_msg void OnStatusOrientPortrait();
    afx_msg void OnStatusOrientLandscape();
    afx_msg void OnStatusZoomReset();
    afx_msg void OnStatusPageCycle();

    afx_msg void OnUpdateIndicatorReady(CCmdUI* pCmdUI);
    afx_msg void OnUpdateIndicatorCursorDim(CCmdUI* pCmdUI);
    afx_msg void OnUpdateIndicatorPageInfo(CCmdUI* pCmdUI);
    afx_msg void OnUpdateIndicatorOrientPortrait(CCmdUI* pCmdUI);
    afx_msg void OnUpdateIndicatorOrientLandscape(CCmdUI* pCmdUI);
    afx_msg void OnUpdateIndicatorZoom(CCmdUI* pCmdUI);
    afx_msg void OnUpdateIndicatorZoomSlider(CCmdUI* pCmdUI);

public:
    afx_msg void OnUpdateM11Command(CCmdUI* pCmdUI);

protected:
    afx_msg void OnM11Command(UINT nID);
    afx_msg LRESULT OnM11UndoSteps(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnM11RedoSteps(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()
};
