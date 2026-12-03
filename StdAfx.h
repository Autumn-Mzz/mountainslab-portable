#pragma once

#ifndef WINVER
#define WINVER 0x0A00
#endif

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#define _ATL_CSTRING_EXPLICIT_CONSTRUCTORS

#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>
#endif
#include <afxdlgs.h>
#include <afxcontrolbars.h>
#include <afxframewndex.h>
#include <afxdockablepane.h>
#include <afxribbonbar.h>
#include <afxribbonstatusbar.h>
#include <afxribbonstatusbarpane.h>
#include <afxribbonslider.h>

#include <objidl.h>
#include <gdiplus.h>
#include <gl/gl.h>
