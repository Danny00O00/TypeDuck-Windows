// Minimal afxres.h shim for non-MFC builds.
// Weasel/TypeDuck is WTL-based (not MFC); the .rc files include "afxres.h"
// only for standard resource symbols. This avoids requiring the MFC component
// just to compile the resource script.
#pragma once
#include <windows.h>
#ifndef IDC_STATIC
#define IDC_STATIC (-1)
#endif
