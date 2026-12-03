#pragma once

#include "Resource.h"
#include <afxwinappex.h>
#include <string>

class CPortableApp : public CWinAppEx
{
public:
    CPortableApp();
    virtual ~CPortableApp();

    const std::wstring& GetExeDir() const { return m_exeDir; }
    const std::wstring& GetInitialOpenPath() const { return m_initialOpenPath; }
    bool HasCliOpenPath() const { return !m_initialOpenPath.empty(); }
    bool IsSelfTestMode() const noexcept { return m_bSelfTestMode; }

public:
    virtual BOOL InitInstance() override;
    virtual int ExitInstance() override;

protected:
    void ResolveAppDirectories();
    void ParseCommandLineArgs();
    int RunPortableSelfTest();

protected:
    ULONG_PTR m_gdiplusToken = 0;
    std::wstring m_exeDir;
    std::wstring m_initialOpenPath;
    bool m_bSelfTestMode = false;
    bool m_bNoProductDlg = false;
    int m_nSelfTestExitCode = 0;

    DECLARE_MESSAGE_MAP()
};

extern CPortableApp theApp;
