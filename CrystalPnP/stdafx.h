// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//
#if !defined(PNPTC_STDAFX_H_INCLUDED)
#define PNPTC_STDAFX_H_INCLUDED

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#ifndef WINVER
#if _MSC_VER >= 1300
#define WINVER 0x0500
#else
#define WINVER 0x0400
#endif
#endif

#define _CRT_SECURE_NO_DEPRECATE 1

// Windows Header Files:
#include <afxwin.h>		// The PlatformSDK (MFC/ATL) has to be installed in order to compile this PlugIn

// resource symbols
#include "resource.h"

// include exporter header
#include "IPnPTCExportPlugIn.h"

// include utils
#include "../PnPTCUtils/Utils.h"

#endif // !defined(PNPTC_STDAFX_H_INCLUDED)