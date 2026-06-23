// Minimal afxres.h shim for non-MFC builds (see WeaselServer/afxres.h).
// WeaselTSF.rc includes "afxres.h" only for standard resource symbols;
// this avoids requiring the MFC component.
#pragma once
#include <windows.h>
#ifndef IDC_STATIC
#define IDC_STATIC (-1)
#endif
