#pragma once

#include "windows_base.h"
#include "unknwn.h"

// === Android stubs for Windows API types and functions ===

// Basic pointer-sized types
#ifndef UINT_PTR
#ifdef __aarch64__
typedef unsigned long long UINT_PTR;
typedef long long LONG_PTR;
typedef unsigned long long ULONG_PTR;
#else
typedef unsigned long UINT_PTR;
typedef long LONG_PTR;
typedef unsigned long ULONG_PTR;
#endif
#endif

#ifndef WPARAM
typedef UINT_PTR WPARAM;
#endif
#ifndef LPARAM
typedef LONG_PTR LPARAM;
#endif
#ifndef LRESULT
typedef LONG_PTR LRESULT;
#endif

typedef struct tagPOINTL {
  LONG x;
  LONG y;
} POINTL;

typedef HANDLE HINSTANCE;
typedef HANDLE HBITMAP;
typedef HANDLE HCURSOR;
typedef HANDLE HICON;
typedef HANDLE HMENU;

// DEVMODEW structure
typedef struct tagDEVMODEW {
  WCHAR  dmDeviceName[32];
  WORD   dmSpecVersion;
  WORD   dmDriverVersion;
  WORD   dmSize;
  WORD   dmDriverExtra;
  DWORD  dmFields;
  union {
    struct {
      short dmOrientation;
      short dmPaperSize;
      short dmPaperLength;
      short dmPaperWidth;
      short dmScale;
      short dmCopies;
      short dmDefaultSource;
      short dmPrintQuality;
    } ;
    POINTL dmPosition;
    DWORD dmDisplayOrientation;
    DWORD dmDisplayFixedOutput;
  } ;
  short  dmColor;
  short  dmDuplex;
  short  dmYResolution;
  short  dmTTOption;
  short  dmCollate;
  WCHAR  dmFormName[32];
  WORD   dmLogPixels;
  DWORD  dmBitsPerPel;
  DWORD  dmPelsWidth;
  DWORD  dmPelsHeight;
  union {
    DWORD dmDisplayFlags;
    DWORD dmNup;
  } ;
  DWORD dmDisplayFrequency;
  DWORD dmICMMethod;
  DWORD dmICMIntent;
  DWORD dmMediaType;
  DWORD dmDitherType;
  DWORD dmReserved1;
  DWORD dmReserved2;
  DWORD dmPanningWidth;
  DWORD dmPanningHeight;
} DEVMODEW, *PDEVMODEW, *LPDEVMODEW;

#define DM_INTERLACED 0x00000002

// Monitor functions - stubs for Android
inline HMONITOR MonitorFromPoint(POINT pt, DWORD dwFlags) { return nullptr; }
inline BOOL GetMonitorInfoW(HMONITOR hMonitor, void* lpMonitorInfo) { return FALSE; }
inline LONG ChangeDisplaySettingsExW(LPCWSTR lpszDeviceName, void* lpDevMode, HWND hwnd, DWORD dwFlags, void* lParam) { return 0; }
inline BOOL EnumDisplayDevicesW(LPCWSTR lpDevice, DWORD iDevNum, void* lpDisplayDevice, DWORD dwFlags) { return FALSE; }

// Cursor functions - stubs
inline HCURSOR LoadCursorW(HINSTANCE hInstance, LPCWSTR lpCursorName) { return nullptr; }
inline HCURSOR SetCursor(HCURSOR hCursor) { return hCursor; }
inline BOOL DestroyCursor(HCURSOR hCursor) { return TRUE; }

// Window functions - stubs
inline BOOL IsWindow(HWND hWnd) { return FALSE; }
inline BOOL IsWindowVisible(HWND hWnd) { return FALSE; }
inline BOOL IsWindowUnicode(HWND hWnd) { return FALSE; }
inline BOOL ShowWindow(HWND hWnd, int nCmdShow) { return FALSE; }
inline BOOL GetClientRect(HWND hWnd, RECT* lpRect) { return FALSE; }
inline LONG GetWindowLongW(HWND hWnd, int nIndex) { return 0; }
inline LONG_PTR GetWindowLongPtrW(HWND hWnd, int nIndex) { return 0; }
inline LONG_PTR GetWindowLongPtrA(HWND hWnd, int nIndex) { return 0; }
inline LONG SetWindowLongW(HWND hWnd, int nIndex, LONG dwNewLong) { return 0; }
inline LONG_PTR SetWindowLongPtrW(HWND hWnd, int nIndex, LONG_PTR dwNewLong) { return 0; }
inline LONG_PTR SetWindowLongPtrA(HWND hWnd, int nIndex, LONG_PTR dwNewLong) { return 0; }
inline LRESULT DefWindowProcW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return 0; }
inline LRESULT DefWindowProcA(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return 0; }

// GDI - stubs
inline HBITMAP CreateBitmap(int nWidth, int nHeight, UINT cPlanes, UINT cBitsPerPel, const void* lpBits) { return nullptr; }
inline BOOL DeleteObject(void* ho) { return TRUE; }

// Misc
inline DWORD GetCurrentThreadId() { return 0; }

// LUID - stubs
inline BOOL AllocateLocallyUniqueId(void* lpLuid) { return TRUE; }

// Monitor info types
typedef struct tagMONITORINFO {
  DWORD   cbSize;
  RECT    rcMonitor;
  RECT    rcWork;
  DWORD   dwFlags;
} MONITORINFO, *LPMONITORINFO;

typedef struct tagMONITORINFOEXW {
  DWORD       cbSize;
  MONITORINFO mi;
  WCHAR         szDevice[32];
} MONITORINFOEXW;

// Monitor flags
#define MONITOR_DEFAULTTOPRIMARY 1
#define CDS_FULLSCREEN 4
#define DISP_CHANGE_SUCCESSFUL 0
#define CP_UTF8 65001

// Dynamic library
#if defined(__ANDROID__)
#include <dlfcn.h>
inline HMODULE LoadLibraryA(LPCSTR lpFileName) {
  return (HMODULE)dlopen(lpFileName, RTLD_NOW | RTLD_LOCAL);
}
inline HMODULE GetModuleHandleW(LPCWSTR lpModuleName) {
  (void)lpModuleName;
  return nullptr;
}
inline void* GetProcAddress(HMODULE hModule, LPCSTR lpProcName) {
  if (hModule == nullptr) return nullptr;
  return dlsym(hModule, lpProcName);
}
#else
inline HMODULE LoadLibraryA(LPCSTR lpFileName) { return nullptr; }
inline HMODULE GetModuleHandleW(LPCWSTR lpModuleName) { return nullptr; }
inline void* GetProcAddress(HMODULE hModule, LPCSTR lpProcName) { return nullptr; }
#endif

typedef RECT* LPRECT;
typedef const RECT* LPCRECT;

// Monitor callback type
typedef BOOL (*MONITORENUMPROC)(HMONITOR, HDC, LPRECT, LPARAM);

// DM fields
#define DM_PELSWIDTH   0x00080000
#define DM_PELSHEIGHT  0x00100000
#define DM_BITSPERPEL  0x00040000
#define DM_DISPLAYFREQUENCY 0x00400000

// Monitor enumeration
inline BOOL EnumDisplayMonitors(HDC hdc, LPCRECT lprcClip, MONITORENUMPROC lpfnEnum, LPARAM dwData) { return TRUE; }

// Display device state flags
#define DISPLAY_DEVICE_ATTACHED_TO_DESKTOP 0x00000001
#define DISPLAY_DEVICE_PRIMARY_DEVICE      0x00000004
#define DISPLAY_DEVICE_MIRRORING_DRIVER    0x00000008

// Display device type
typedef struct tagDISPLAY_DEVICEA {
  DWORD cb;
  char  DeviceName[32];
  char  DeviceString[128];
  DWORD StateFlags;
  char  DeviceID[128];
  char  DeviceKey[128];
} DISPLAY_DEVICEA, *PDISPLAY_DEVICEA, *LPDISPLAY_DEVICEA;

// Android has no Windows display stack. Present a single synthetic display so
// D3D9Adapter display/monitor queries succeed instead of returning errors.
inline BOOL EnumDisplaySettingsW(LPCWSTR lpszDevice, DWORD iModeNum, DEVMODEW* lpDevMode) {
  if (!lpDevMode || (iModeNum != 0 && iModeNum != ENUM_CURRENT_SETTINGS))
    return FALSE;
  lpDevMode->dmSize             = sizeof(DEVMODEW);
  lpDevMode->dmFields           = DM_PELSWIDTH | DM_PELSHEIGHT | DM_DISPLAYFREQUENCY | DM_BITSPERPEL;
  lpDevMode->dmPelsWidth        = 1920;
  lpDevMode->dmPelsHeight       = 1080;
  lpDevMode->dmDisplayFrequency = 60;
  lpDevMode->dmBitsPerPel       = 32;
  return TRUE;
}

inline BOOL EnumDisplayDevicesA(LPCSTR lpDevice, DWORD iDevNum, PDISPLAY_DEVICEA lpDisplayDevice, DWORD dwFlags) {
  if (lpDevice || iDevNum != 0 || !lpDisplayDevice || lpDisplayDevice->cb < sizeof(DISPLAY_DEVICEA))
    return FALSE;
  const char* name = "\\\\.\\DISPLAY1";
  const char* desc = "Android Display";
  for (size_t i = 0; i < sizeof(lpDisplayDevice->DeviceName); i++)
    lpDisplayDevice->DeviceName[i] = name[i] ? name[i] : '\0';
  for (size_t i = 0; i < sizeof(lpDisplayDevice->DeviceString); i++)
    lpDisplayDevice->DeviceString[i] = desc[i] ? desc[i] : '\0';
  lpDisplayDevice->StateFlags = DISPLAY_DEVICE_ATTACHED_TO_DESKTOP | DISPLAY_DEVICE_PRIMARY_DEVICE;
  return TRUE;
}

// GDI device context - stubs
inline void* CreateCompatibleDC(void* hdc) { return nullptr; }
inline BOOL DeleteDC(void* hdc) { return TRUE; }

// Cursor position - stubs
inline BOOL GetCursorPos(void* lpPoint) { return FALSE; }
inline BOOL SetCursorPos(int X, int Y) { return TRUE; }

// Window procedure types and constants
#ifndef CALLBACK
#define CALLBACK
#endif

typedef LRESULT (CALLBACK *WNDPROC)(HWND, UINT, WPARAM, LPARAM);

#define GWLP_WNDPROC (-4)
#define GWL_STYLE (-16)
#define GWL_EXSTYLE (-20)
#define HWND_TOPMOST ((HWND)-1)
#define WM_NCCALCSIZE 0x0083
#define WM_DESTROY 0x0002
#define WM_ACTIVATEAPP 0x001C
#define WM_SIZE 0x0005
#define SWP_NOSIZE 0x0001
#define SWP_NOMOVE 0x0002
#define SWP_NOZORDER 0x0004
#define SWP_NOACTIVATE 0x0010
#define SWP_FRAMECHANGED 0x0020
#define SWP_SHOWWINDOW 0x0040
#define SW_MINIMIZE 6
#define SW_RESTORE 9

// Window styles
#define WS_OVERLAPPED 0x00000000
#define WS_VISIBLE 0x10000000
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | 0x00C00000)
#define WS_EX_TOPMOST 0x00000008
#define WS_EX_OVERLAPPEDWINDOW 0x00000000

inline BOOL SetWindowPos(HWND hWnd, HWND hWndInsertAfter, int X, int Y, int cx, int cy, UINT uFlags) { return TRUE; }
inline BOOL IsIconic(HWND hWnd) { return FALSE; }
inline BOOL PostMessageW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return TRUE; }
inline LRESULT CallWindowProcW(WNDPROC lpPrevWndFunc, HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return 0; }
inline LRESULT CallWindowProcA(WNDPROC lpPrevWndFunc, HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return 0; }
inline BOOL GetWindowRect(HWND hWnd, RECT* lpRect) { return FALSE; }

// INVALID_HANDLE_VALUE
#ifndef INVALID_HANDLE_VALUE
#ifdef __aarch64__
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#else
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#endif
#endif

// ICONINFO structure
typedef struct tagICONINFO {
  BOOL    fIcon;
  DWORD   xHotspot;
  DWORD   yHotspot;
  HBITMAP hbmMask;
  HBITMAP hbmColor;
} ICONINFO, *PICONINFO;

// CreateIconIndirect stub
inline HICON CreateIconIndirect(void* piconinfo) { return nullptr; }

// CloseHandle stub
inline BOOL CloseHandle(void* hObject) { return TRUE; }
