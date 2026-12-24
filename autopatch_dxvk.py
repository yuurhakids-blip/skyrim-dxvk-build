#!/usr/bin/env python3
"""
Auto-patch DXVK 1.10.3 for Android build.
Scans compiler errors and automatically adds missing type definitions,
Windows API stubs, and Android guards to header files.

Usage:
    python3 autopatch_dxvk.py <dxvk_root_dir> [build_dir]

Example:
    python3 autopatch_dxvk.py /data/data/com.termux/files/home/skyrim-dxvk-build/dxvk-android build_cmake
"""

import re
import subprocess
import sys
from pathlib import Path
from typing import Set, List, Tuple


class DXVKAndroidAutoPatcher:
    def __init__(self, dxvk_root: str, build_dir: str = "build_cmake"):
        self.root = Path(dxvk_root)
        self.build_dir = self.root / build_dir

        # Header files yang akan di-patch
        self.windows_h = self.root / "include/native/windows/windows.h"
        self.windows_base_h = self.root / "include/native/windows/windows_base.h"
        self.d3d9types_h = self.root / "include/native/directx/d3d9types.h"
        self.d3d9_h = self.root / "include/native/directx/d3d9.h"

        # Set untuk mencegah duplikasi
        self.existing_types: Set[str] = set()
        self.existing_defines: Set[str] = set()
        self._load_existing()

    def _load_existing(self):
        """Load existing type names and defines from headers."""
        for hdr in [self.windows_h, self.windows_base_h, self.d3d9types_h]:
            if not hdr.exists():
                continue
            content = hdr.read_text(encoding="utf-8", errors="replace")
            for match in re.finditer(r'enum\s+(\w+)', content):
                self.existing_types.add(match.group(1))
            for match in re.finditer(r'struct\s+(\w+)', content):
                self.existing_types.add(match.group(1))
            for match in re.finditer(r'typedef\s+.*?\s+(\w+)\s*;', content):
                self.existing_types.add(match.group(1))
            for match in re.finditer(r'#define\s+(\w+)', content):
                self.existing_defines.add(match.group(1))
            for match in re.finditer(r'class\s+(\w+)', content):
                self.existing_types.add(match.group(1))

        print(f"[*] Loaded {len(self.existing_types)} existing types, "
              f"{len(self.existing_defines)} existing defines")

    def _type_exists(self, name: str) -> bool:
        return name in self.existing_types

    def _mark_exists(self, name: str):
        self.existing_types.add(name)

    def _mark_define_exists(self, name: str):
        self.existing_defines.add(name)

    # ------------------------------------------------------------------
    # Type definition templates
    # ------------------------------------------------------------------
    def _get_type_definition(self, name: str) -> str:
        """Return C++ definition for a given type name, or None if unknown."""
        templates = {
            # D3D formats & enums
            "D3DFORMAT": """enum D3DFORMAT {
    D3DFORMAT_UNKNOWN               = 0,
    D3DFORMAT_R8G8B8                = 20,
    D3DFORMAT_A8R8G8B8              = 21,
    D3DFORMAT_X8R8G8B8              = 22,
    D3DFORMAT_R5G6B5                = 23,
    D3DFORMAT_X1R5G5B5              = 24,
    D3DFORMAT_A1R5G5B5              = 25,
    D3DFORMAT_A4R4G4B4              = 26,
    D3DFORMAT_R3G3B2                = 27,
    D3DFORMAT_A8                    = 28,
    D3DFORMAT_A8R3G3B2              = 29,
    D3DFORMAT_X4R4G4B4              = 30,
    D3DFORMAT_A2B10G10R10           = 31,
    D3DFORMAT_A8B8G8R8              = 32,
    D3DFORMAT_X8B8G8R8              = 33,
    D3DFORMAT_G16R16                = 34,
    D3DFORMAT_A2R10G10B10           = 35,
    D3DFORMAT_A16B16G16R16          = 36,
    D3DFORMAT_A8P8                  = 37,
    D3DFORMAT_P8                    = 38,
    D3DFORMAT_L8                    = 50,
    D3DFORMAT_L16                   = 81,
    D3DFORMAT_D16_LOCKABLE          = 70,
    D3DFORMAT_D32                   = 71,
    D3DFORMAT_D15S1                 = 73,
    D3DFORMAT_D24S8                 = 75,
    D3DFORMAT_D24X8                 = 77,
    D3DFORMAT_D24X4S4               = 79,
    D3DFORMAT_D24FS8                = 82,
    D3DFORMAT_D32F_LOCKABLE         = 84,
};""",

            "D3DCOLOR": "typedef uint32_t D3DCOLOR;",

            "D3DMATRIX": """struct D3DMATRIX {
    float m[4][4];
    float _11, _12, _13, _14;
    float _21, _22, _23, _24;
    float _31, _32, _33, _34;
    float _41, _42, _43, _44;
};\""",

            "D3DRESOURCETYPE": """enum D3DRESOURCETYPE {
    D3DRTYPE_SURFACE       = 1,
    D3DRTYPE_VOLUME        = 2,
    D3DRTYPE_TEXTURE       = 3,
    D3DRTYPE_VOLUMETEXTURE = 4,
    D3DRTYPE_CUBETEXTURE   = 5,
    D3DRTYPE_VERTEXBUFFER  = 6,
    D3DRTYPE_INDEXBUFFER   = 7,
};\""",

            "D3DMULTISAMPLE_TYPE": """enum D3DMULTISAMPLE_TYPE {
    D3DMULTISAMPLE_NONE      = 0,
    D3DMULTISAMPLE_2_SAMPLES = 2,
    D3DMULTISAMPLE_4_SAMPLES = 4,
    D3DMULTISAMPLE_8_SAMPLES = 8,
    D3DMULTISAMPLE_16_SAMPLES= 16,
};\""",

            "D3DSWAPEFFECT": """enum D3DSWAPEFFECT {
    D3DSWAPEFFECT_DISCARD = 1,
    D3DSWAPEFFECT_FLIP    = 2,
    D3DSWAPEFFECT_COPY    = 3,
};\""",

            "D3DPOOL": """enum D3DPOOL {
    D3DPOOL_DEFAULT    = 0,
    D3DPOOL_MANAGED    = 1,
    D3DPOOL_SYSTEMMEM  = 2,
    D3DPOOL_SCRATCH    = 3,
};\""",

            "D3DUSAGE": """enum D3DUSAGE {
    D3DUSAGE_RENDERTARGET = 1,
    D3DUSAGE_DEPTHSTENCIL = 2,
    D3DUSAGE_DYNAMIC      = 4,
    D3DUSAGE_WRITEONLY    = 8,
};\""",

            "D3DCAPS9": """struct D3DCAPS9 {
    UINT Caps;
    UINT Caps2;
    UINT Caps3;
    DWORD PresentationIntervals;
    DWORD CursorCaps;
};\""",

            "D3DDISPLAYMODE": """struct D3DDISPLAYMODE {
    UINT Width;
    UINT Height;
    D3DFORMAT Format;
    UINT RefreshRate;
};\""",

            "D3DDISPLAYMODEEX": """struct D3DDISPLAYMODEEX {
    UINT Size;
    UINT Width;
    UINT Height;
    UINT RefreshRate;
    D3DFORMAT DisplayFormat;
};\""",

            "D3DDISPLAYMODEFILTER": """struct D3DDISPLAYMODEFILTER {
    UINT Size;
    D3DFORMAT Format;
    UINT Width;
    UINT Height;
    UINT RefreshRate;
};\""",

            "D3DDISPLAYROTATION": """enum D3DDISPLAYROTATION {
    D3DDISPLAYROTATION_DEFAULT = 0,
    D3DDISPLAYROTATION_90      = 1,
    D3DDISPLAYROTATION_180     = 2,
    D3DDISPLAYROTATION_270     = 3,
};\""",

            "D3DPRESENT_PARAMETERS": """struct D3DPRESENT_PARAMETERS {
    UINT BackBufferWidth;
    UINT BackBufferHeight;
    D3DFORMAT BackBufferFormat;
    UINT BackBufferCount;
    D3DMULTISAMPLE_TYPE MultiSampleType;
    DWORD MultiSampleQuality;
    D3DSWAPEFFECT SwapEffect;
    HWND hDeviceWindow;
    BOOL Windowed;
    BOOL EnableAutoDepthStencil;
    D3DFORMAT AutoDepthStencilFormat;
    DWORD Flags;
    UINT FullScreen_RefreshRateInHz;
    UINT PresentationInterval;
};\""",

            "D3DTRANSFORMSTATETYPE": """enum D3DTRANSFORMSTATETYPE {
    D3DTS_VIEW       = 2,
    D3DTS_PROJECTION = 3,
    D3DTS_WORLD      = 256,
    D3DTS_TEXTURE0   = 16,
    D3DTS_TEXTURE1   = 17,
    D3DTS_TEXTURE2   = 18,
    D3DTS_TEXTURE3   = 19,
    D3DTS_TEXTURE4   = 20,
    D3DTS_TEXTURE5   = 21,
    D3DTS_TEXTURE6   = 22,
    D3DTS_TEXTURE7   = 23,
};\""",

            "D3DVERTEXELEMENT9": """struct D3DVERTEXELEMENT9 {
    WORD Stream;
    WORD Offset;
    BYTE Type;
    BYTE Method;
    BYTE Usage;
    BYTE UsageIndex;
};\""",

            "D3DBLEND": """enum D3DBLEND {
    D3DBLEND_ZERO            = 1,
    D3DBLEND_ONE             = 2,
    D3DBLEND_SRCCOLOR        = 3,
    D3DBLEND_INVSRCCOLOR     = 4,
    D3DBLEND_SRCALPHA        = 5,
    D3DBLEND_INVSRCALPHA     = 6,
    D3DBLEND_DESTALPHA       = 7,
    D3DBLEND_INVDESTALPHA    = 8,
    D3DBLEND_DESTCOLOR       = 9,
    D3DBLEND_INVDESTCOLOR    = 10,
    D3DBLEND_SRCALPHASAT     = 11,
    D3DBLEND_BOTHSRCALPHA    = 12,
    D3DBLEND_BOTHINVSRCALPHA = 13,
};\""",

            "D3DBLENDOP": """enum D3DBLENDOP {
    D3DBLENDOP_ADD          = 1,
    D3DBLENDOP_SUBTRACT     = 2,
    D3DBLENDOP_REVSUBTRACT  = 3,
    D3DBLENDOP_MIN          = 4,
    D3DBLENDOP_MAX          = 5,
};\""",

            "D3DBOX": """struct D3DBOX {
    UINT Left;
    UINT Top;
    UINT Right;
    UINT Bottom;
    UINT Front;
    UINT Back;
};\""",

            "D3DVIEWPORT9": """struct D3DVIEWPORT9 {
    UINT X;
    UINT Y;
    UINT Width;
    UINT Height;
    float MinZ;
    float MaxZ;
};\""",

            "D3DCMPFUNC": """enum D3DCMPFUNC {
    D3DCMP_NEVER         = 1,
    D3DCMP_LESS          = 2,
    D3DCMP_EQUAL         = 3,
    D3DCMP_LESSEQUAL     = 4,
    D3DCMP_GREATER       = 5,
    D3DCMP_NOTEQUAL      = 6,
    D3DCMP_GREATEREQUAL  = 7,
    D3DCMP_ALWAYS        = 8,
};\""",

            "D3DSTENCILOP": """enum D3DSTENCILOP {
    D3DSTENCILOP_KEEP    = 1,
    D3DSTENCILOP_ZERO    = 2,
    D3DSTENCILOP_REPLACE = 3,
    D3DSTENCILOP_INCRSAT = 4,
    D3DSTENCILOP_DECRSAT = 5,
    D3DSTENCILOP_INVERT  = 6,
    D3DSTENCILOP_INCR    = 7,
    D3DSTENCILOP_DECR    = 8,
};\""",

            "D3DCULL": """enum D3DCULL {
    D3DCULL_NONE = 1,
    D3DCULL_CW   = 2,
    D3DCULL_CCW  = 3,
};\""",

            "D3DFILLMODE": """enum D3DFILLMODE {
    D3DFILL_POINT     = 1,
    D3DFILL_WIREFRAME = 2,
    D3DFILL_SOLID     = 3,
};\""",

            "D3DDECLTYPE": """enum D3DDECLTYPE {
    D3DDECLTYPE_FLOAT1     = 0,
    D3DDECLTYPE_FLOAT2     = 1,
    D3DDECLTYPE_FLOAT3     = 2,
    D3DDECLTYPE_FLOAT4     = 3,
    D3DDECLTYPE_D3DCOLOR   = 4,
};\""",

            "D3DTEXTUREFILTERTYPE": """enum D3DTEXTUREFILTERTYPE {
    D3DTEXF_NONE              = 0,
    D3DTEXF_POINT             = 1,
    D3DTEXF_LINEAR            = 2,
    D3DTEXF_ANISOTROPIC       = 3,
    D3DTEXF_PYRAMIDALQUAD     = 4,
    D3DTEXF_GAUSSIANQUAD      = 5,
};\""",

            "D3DTEXTUREADDRESS": """enum D3DTEXTUREADDRESS {
    D3DTADDRESS_WRAP         = 1,
    D3DTADDRESS_MIRROR       = 2,
    D3DTADDRESS_CLAMP        = 3,
    D3DTADDRESS_BORDER       = 4,
    D3DTADDRESS_MIRRORONCE   = 5,
};\""",

            "D3DPRIMITIVETYPE": """enum D3DPRIMITIVETYPE {
    D3DPT_POINTLIST   = 1,
    D3DPT_LINELIST    = 2,
    D3DPT_LINESTRIP   = 3,
    D3DPT_TRIANGLELIST = 4,
    D3DPT_TRIANGLESTRIP = 5,
    D3DPT_TRIANGLEFAN   = 6,
};\""",

            "D3DRENDERSTATETYPE": """enum D3DRENDERSTATETYPE {
    D3DRS_COLORWRITEENABLE   = 2,
    D3DRS_COLORWRITEENABLE1  = 3,
    D3DRS_COLORWRITEENABLE2  = 4,
    D3DRS_COLORWRITEENABLE3  = 5,
};\""",

            "D3DTEXTURESTAGESTATETYPE": """enum D3DTEXTURESTAGESTATETYPE {
    D3DTSS_COLOROP    = 1,
    D3DTSS_COLORARG1  = 2,
    D3DTSS_COLORARG2  = 3,
    D3DTSS_ALPHAOP    = 4,
    D3DTSS_ALPHAARG1  = 5,
    D3DTSS_ALPHAARG2  = 6,
    D3DTSS_TEXTUREMAP = 8,
};\""",

            "D3DDEVTYPE": """enum D3DDEVTYPE {
    D3DDEVTYPE_HAL = 1,
    D3DDEVTYPE_REF = 2,
    D3DDEVTYPE_SW  = 3,
};\""",

            # COM interfaces
            "IDirect3DBaseTexture9": """struct IDirect3DBaseTexture9 : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) = 0;
  virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
  virtual ULONG STDMETHODCALLTYPE Release() = 0;
};\""",

            "IDirect3DDevice9": """struct IDirect3DDevice9 : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) = 0;
  virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
  virtual ULONG STDMETHODCALLTYPE Release() = 0;
};\""",

            "IDirect3DDevice9Ex": """struct IDirect3DDevice9Ex : IDirect3DDevice9 {
};\""",

            "IDirect3D9": """struct IDirect3D9 : IUnknown {
  virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) = 0;
  virtual ULONG STDMETHODCALLTYPE AddRef() = 0;
  virtual ULONG STDMETHODCALLTYPE Release() = 0;
};\""",

            "IDirect3D9Ex": """struct IDirect3D9Ex : IDirect3D9 {
};\""",

            "ID3DBlob": """struct ID3DBlob : IUnknown {
  virtual void* STDMETHODCALLTYPE GetBufferPointer() = 0;
  virtual SIZE_T STDMETHODCALLTYPE GetBufferSize() = 0;
};\""",

            # Misc defines
            "D3D_OK": "#define D3D_OK ((HRESULT)0L)",
            "D3DERR_INVALIDCALL": "#define D3DERR_INVALIDCALL ((HRESULT)0x8876086CL)",
            "MAKEFOURCC": "#define MAKEFOURCC(ch0, ch1, ch2, ch3) "
                          "((uint32_t)(uint8_t)(ch0) | "
                          "((uint32_t)(uint8_t)(ch1) << 8) | "
                          "((uint32_t)(uint8_t)(ch2) << 16) | "
                          "((uint32_t)(uint8_t)(ch3) << 24))",
            "D3D_MAX_SIMULTANEOUS_RENDERTARGETS": "#define D3D_MAX_SIMULTANEOUS_RENDERTARGETS 4",
            "D3DPOOL_MANAGED_EX": "#define D3DPOOL_MANAGED_EX D3DPOOL(6)",
            "D3DUSAGE_AUTOGENMIPMAP": "#define D3DUSAGE_AUTOGENMIPMAP 0x00000400L",
        }

        return templates.get(name)

    # ------------------------------------------------------------------
    # Windows API stubs
    # ------------------------------------------------------------------
    WINDOWS_STUBS = """
// === Auto-added Windows API stubs for Android build ===
inline DWORD GetCurrentThreadId() { return 0; }
inline DWORD WaitForSingleObject(HANDLE hHandle, DWORD dwMilliseconds) { return 0; }
inline BOOL CloseHandle(HANDLE hObject) { return FALSE; }
inline HMODULE GetModuleHandleW(LPCWSTR lpModuleName) { return nullptr; }
inline HMODULE GetModuleHandleA(LPCSTR lpModuleName) { return nullptr; }
inline FARPROC GetProcAddress(HMODULE hModule, LPCSTR lpProcName) { return nullptr; }
inline HMODULE LoadLibraryA(LPCSTR lpLibFileName) { return nullptr; }
inline BOOL FreeLibrary(HMODULE hModule) { return FALSE; }
inline HANDLE CreateEventA(LPSECURITY_ATTRIBUTES lpEventAttributes, BOOL bManualReset,
                           BOOL bInitialState, LPCSTR lpName) { return nullptr; }
inline HMONITOR MonitorFromPoint(POINT pt, DWORD dwFlags) { return nullptr; }
inline BOOL GetMonitorInfoW(HMONITOR hMonitor, LPMONITORINFO lpMonitorInfo) { return FALSE; }
inline LONG ChangeDisplaySettingsExW(LPCWSTR lpszDeviceName, LPDEVMODEW lpDevMode,
                                      HWND hwnd, DWORD dwFlags, LPVOID lParam) { return 0; }
inline BOOL EnumDisplayDevicesA(LPCSTR lpDevice, DWORD iDevNum,
                                 PDISPLAY_DEVICEA lpDisplayDevice, DWORD dwFlags) { return FALSE; }
inline BOOL GetCursorPos(LPPOINT lpPoint) { return FALSE; }
inline BOOL SetCursorPos(int X, int Y) { return FALSE; }
inline HCURSOR SetCursor(HCURSOR hCursor) { return hCursor; }
inline HBITMAP CreateBitmap(int nWidth, int nHeight, UINT cPlanes,
                             UINT cBitsPerPel, const void* lpBits) { return nullptr; }
inline BOOL DestroyCursor(HCURSOR hCursor) { return TRUE; }
inline HCURSOR CreateIconIndirect(PICONINFO piconinfo) { return nullptr; }
inline BOOL DeleteObject(HGDIOBJ ho) { return TRUE; }
inline BOOL IsWindowUnicode(HWND hWnd) { return FALSE; }
inline LRESULT DefWindowProcW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return 0; }
inline LRESULT DefWindowProcA(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return 0; }
inline LRESULT CallWindowProcW(WNDPROC lpPrevWndFunc, HWND hWnd, UINT Msg,
                                WPARAM wParam, LPARAM lParam) { return 0; }
inline LRESULT CallWindowProcA(WNDPROC lpPrevWndFunc, HWND hWnd, UINT Msg,
                                WPARAM wParam, LPARAM lParam) { return 0; }
inline BOOL SetWindowPos(HWND hWnd, HWND hWndInsertAfter, int X, int Y,
                          int cx, int cy, UINT uFlags) { return FALSE; }
inline BOOL GetWindowRect(HWND hWnd, LPRECT lpRect) { return FALSE; }
inline LONG GetWindowLongW(HWND hWnd, int nIndex) { return 0; }
inline LONG SetWindowLongW(HWND hWnd, int nIndex, LONG dwNewLong) { return 0; }
inline BOOL IsWindow(HWND hWnd) { return FALSE; }
inline BOOL IsWindowVisible(HWND hWnd) { return FALSE; }
inline BOOL ShowWindow(HWND hWnd, int nCmdShow) { return FALSE; }
inline BOOL IsIconic(HWND hWnd) { return FALSE; }
inline BOOL PostMessageW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam) { return FALSE; }
inline LSTATUS RegOpenKeyExA(HKEY hKey, LPCSTR lpSubKey, DWORD ulOptions,
                              REGSAM samDesired, PHKEY phkResult) { return 1; }
inline LSTATUS RegQueryValueExA(HKEY hKey, LPCSTR lpValueName, LPDWORD lpReserved,
                                 LPDWORD lpType, LPBYTE lpData, LPDWORD lpcbData) { return 1; }
inline LSTATUS RegCloseKey(HKEY hKey) { return 0; }
inline HMONITOR MonitorFromRect(LPCRECT lprc, DWORD dwFlags) { return nullptr; }
inline HMONITOR MonitorFromWindow(HWND hwnd, DWORD dwFlags) { return nullptr; }
inline DWORD GetTickCount() { return 0; }
inline UINT GetSystemMetrics(int nIndex) { return 0; }
inline BOOL GetClientRect(HWND hWnd, LPRECT lpRect) { return FALSE; }
inline BOOL GetWindowTextW(HWND hWnd, LPWSTR lpString, int nMaxCount) { return FALSE; }
inline BOOL SetWindowTextW(HWND hWnd, LPCWSTR lpString) { return FALSE; }
inline BOOL EnableWindow(HWND hWnd, BOOL bEnable) { return FALSE; }
inline HWND GetDesktopWindow() { return nullptr; }
inline HWND GetForegroundWindow() { return nullptr; }
inline HWND GetActiveWindow() { return nullptr; }
inline BOOL MoveWindow(HWND hWnd, int X, int Y, int nWidth, int nHeight,
                        BOOL bRepaint) { return FALSE; }
inline HWND CreateWindowExA(DWORD dwExStyle, LPCSTR lpClassName, LPCSTR lpWindowName,
                             DWORD dwStyle, int X, int Y, int nWidth, int nHeight,
                             HWND hWndParent, HMENU hMenu, HINSTANCE hInstance,
                             LPVOID lpParam) { return nullptr; }
inline BOOL DestroyWindow(HWND hWnd) { return FALSE; }
inline BOOL UpdateWindow(HWND hWnd) { return FALSE; }
inline BOOL InvalidateRect(HWND hWnd, const RECT* lpRect, BOOL bErase) { return FALSE; }
inline BOOL ValidateRect(HWND hWnd, const RECT* lpRect) { return FALSE; }
inline BOOL RedrawWindow(HWND hWnd, const RECT* lpRect, HRGN hRgn, UINT flags) { return FALSE; }
inline BOOL GetWindowPlacement(HWND hWnd, WINDOWPLACEMENT* lpwndpl) { return FALSE; }
inline BOOL SetWindowPlacement(HWND hWnd, const WINDOWPLACEMENT* lpwndpl) { return FALSE; }
inline BOOL GetWindowInfo(HWND hWnd, PWINDOWINFO pwi) { return FALSE; }
inline DWORD GetWindowThreadProcessId(HWND hWnd, LPDWORD lpdwProcessId) { return 0; }
inline BOOL AttachThreadInput(DWORD idAttach, DWORD idAttachTo, BOOL fAttach) { return FALSE; }
inline BOOL SetFocus(HWND hWnd) { return FALSE; }
inline HWND SetCapture(HWND hWnd) { return nullptr; }
inline BOOL ReleaseCapture() { return FALSE; }
inline BOOL SetForegroundWindow(HWND hWnd) { return FALSE; }
inline HWND SetActiveWindow(HWND hWnd) { return nullptr; }
inline BOOL FlashWindow(HWND hWnd, BOOL bInvert) { return FALSE; }
inline BOOL FlashWindowEx(PFLASHWINFO pfwi) { return FALSE; }
inline BOOL SystemParametersInfoW(UINT uiAction, UINT uiParam, PVOID pvParam,
                                   UINT fWinIni) { return FALSE; }
inline BOOL SystemParametersInfoA(UINT uiAction, UINT uiParam, PVOID pvParam,
                                   UINT fWinIni) { return FALSE; }
inline HCURSOR LoadCursorA(HINSTANCE hInstance, LPCSTR lpCursorName) { return nullptr; }
inline HCURSOR LoadCursorW(HINSTANCE hInstance, LPCWSTR lpCursorName) { return nullptr; }
inline HICON LoadIconA(HINSTANCE hInstance, LPCSTR lpIconName) { return nullptr; }
inline HICON LoadIconW(HINSTANCE hInstance, LPCWSTR lpIconName) { return nullptr; }
inline HMENU LoadMenuA(HINSTANCE hInstance, LPCSTR lpMenuName) { return nullptr; }
inline HMENU LoadMenuW(HINSTANCE hInstance, LPCWSTR lpMenuName) { return nullptr; }
inline BOOL DrawMenuBar(HWND hWnd) { return FALSE; }
inline BOOL GetMenuBarInfo(HWND hwnd, long idObject, long idItem, PMENUBARINFO pmbi) { return FALSE; }
inline BOOL SetMenuInfo(HMENU hmenu, LPCMENUINFO lpcmi) { return FALSE; }
inline BOOL GetMenuInfo(HMENU hmenu, LPCMENUINFO lpcmi) { return FALSE; }
"""

    # ------------------------------------------------------------------
    # Main patching logic
    # ------------------------------------------------------------------
    def parse_errors(self, build_output: str) -> Tuple[List[str], List[str], List[str]]:
        """Parse compiler output to find missing types, defines, and functions."""
        unknown_types = set()
        undefined_defines = set()
        undeclared_functions = set()

        for line in build_output.splitlines():
            # unknown type name 'XXX'
            for m in re.finditer(r"unknown type name ['\"](\w+)['\"]", line):
                unknown_types.add(m.group(1))
            # use of undeclared identifier 'XXX'
            for m in re.finditer(r"use of undeclared identifier ['\"](\w+)['\"]", line):
                undeclared_functions.add(m.group(1))
            # no member named 'XXX'
            for m in re.finditer(r"no member named ['\"](\w+)['\"]", line):
                undeclared_functions.add(m.group(1))
            # undeclared function
            for m in re.finditer(r"undeclared.*?['\"](\w+)['\"]", line):
                undeclared_functions.add(m.group(1))
            # no template named 'XXX'
            for m in re.finditer(r"no template named ['\"](\w+)['\"]", line):
                undeclared_functions.add(m.group(1))
            # redefinition warnings - skip those
            # missing struct/class member
            for m in re.finditer(r"no member (\w+) in ['\"](\w+)['\"]", line):
                undeclared_functions.add(m.group(1))

        return (sorted(unknown_types),
                sorted(undefined_defines),
                sorted(undeclared_functions))

    def add_type_to_d3d9types(self, type_name: str) -> bool:
        """Add a missing type definition to d3d9types.h."""
        if self._type_exists(type_name):
            return False

        definition = self._get_type_definition(type_name)
        if definition is None:
            # Generic placeholder
            print(f"[!] No template for '{type_name}', adding placeholder")
            definition = f"// TODO: Manually define {type_name}\n// enum/struct {type_name} {{\n//     // add values\n// }};"

        # Append to d3d9types.h before the #endif
        content = self.d3d9types_h.read_text(encoding="utf-8", errors="replace")

        # Insert before last #endif
        addition = f"\n// === Auto-added by autopatch_dxvk.py: {type_name} ===\n{definition}\n"

        # Find last #endif and insert before it
        endif_pos = content.rfind("#endif")
        if endif_pos != -1:
            content = content[:endif_pos] + addition + "\n" + content[endif_pos:]
        else:
            content = content.rstrip() + "\n" + addition + "\n"

        self.d3d9types_h.write_text(content, encoding="utf-8")
        self._mark_exists(type_name)
        print(f"[+] Added type '{type_name}' to d3d9types.h")
        return True

    def add_windows_stubs(self):
        """Add Windows API stubs to windows.h."""
        if not self.windows_h.exists():
            print(f"[!] {self.windows_h} not found, creating it")
            self.windows_h.write_text("#pragma once\n\n" + self.WINDOWS_STUBS, encoding="utf-8")
            return

        content = self.windows_h.read_text(encoding="utf-8", errors="replace")

        # Check if stubs already added
        if "// === Auto-added Windows API stubs for Android build ===" in content:
            print("[*] Windows stubs already present")
            return

        content = content.rstrip() + "\n" + self.WINDOWS_STUBS + "\n"
        self.windows_h.write_text(content, encoding="utf-8")
        print(f"[+] Added Windows API stubs to {self.windows_h}")

    def run_build(self) -> Tuple[int, str]:
        """Run ninja build and return (returncode, output)."""
        if not self.build_dir.exists():
            print(f"[!] Build directory {self.build_dir} not found")
            return -1, ""

        cmd = ["ninja", "-C", str(self.build_dir), "-j4"]
        print(f"[*] Running: {' '.join(cmd)}")
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=600)
        output = proc.stdout + proc.stderr
        return proc.returncode, output

    def run_patch_cycle(self, max_cycles: int = 10):
        """Run build-patch cycle until build succeeds or max_cycles reached."""
        for cycle in range(1, max_cycles + 1):
            print(f"\n{'='*60}")
            print(f"[CYCLE {cycle}/{max_cycles}] Building DXVK...")
            print(f"{'='*60}")

            retcode, output = self.run_build()

            if retcode == 0:
                print("\n[SUCCESS] Build completed without errors!")
                return True

            # Parse errors
            unknown_types, undefined_defines, undeclared_funcs = self.parse_errors(output)

            if not unknown_types and not undeclared_funcs:
                print("[!] Build failed but no parseable errors found.")
                print("Last 50 lines of output:")
                print(output[-3000:])
                return False

            print(f"\n[*] Found {len(unknown_types)} unknown types, "
                  f"{len(undeclared_funcs)} undeclared identifiers")

            if unknown_types:
                print("Unknown types:", unknown_types)

            # Add missing types
            added_any = False
            for t in unknown_types:
                if self.add_type_to_d3d9types(t):
                    added_any = True

            # Add Windows stubs if there are undeclared Windows API functions
            if undeclared_funcs:
                win_api = {'GetCurrentThreadId', 'WaitForSingleObject', 'CloseHandle',
                           'GetModuleHandleW', 'GetModuleHandleA', 'GetProcAddress',
                           'LoadLibraryA', 'FreeLibrary', 'CreateEventA', 'MonitorFromPoint',
                           'GetMonitorInfoW', 'ChangeDisplaySettingsExW', 'EnumDisplayDevicesA',
                           'GetCursorPos', 'SetCursorPos', 'SetCursor', 'CreateBitmap',
                           'DestroyCursor', 'CreateIconIndirect', 'DeleteObject',
                           'IsWindowUnicode', 'DefWindowProcW', 'DefWindowProcA',
                           'CallWindowProcW', 'CallWindowProcA', 'SetWindowPos',
                           'GetWindowRect', 'GetWindowLongW', 'SetWindowLongW', 'IsWindow',
                           'IsWindowVisible', 'ShowWindow', 'IsIconic', 'PostMessageW',
                           'RegOpenKeyExA', 'RegQueryValueExA', 'RegCloseKey',
                           'MonitorFromRect', 'MonitorFromWindow', 'GetTickCount',
                           'GetSystemMetrics', 'GetClientRect', 'GetWindowTextW',
                           'SetWindowTextW', 'EnableWindow', 'GetDesktopWindow',
                           'GetForegroundWindow', 'GetActiveWindow', 'MoveWindow',
                           'DestroyWindow', 'UpdateWindow', 'InvalidateRect',
                           'ValidateRect', 'RedrawWindow', 'GetWindowPlacement',
                           'SetWindowPlacement', 'GetWindowInfo', 'GetWindowThreadProcessId',
                           'AttachThreadInput', 'SetFocus', 'SetCapture', 'ReleaseCapture',
                           'SetForegroundWindow', 'SetActiveWindow', 'FlashWindow',
                           'FlashWindowEx', 'SystemParametersInfoW', 'SystemParametersInfoA',
                           'LoadCursorA', 'LoadCursorW', 'LoadIconA', 'LoadIconW',
                           'LoadMenuA', 'LoadMenuW', 'DrawMenuBar', 'GetMenuBarInfo',
                           'SetMenuInfo', 'GetMenuInfo'}
                win_found = [f for f in undeclared_funcs if f in win_api]
                if win_found:
                    print(f"[*] Windows API stubs needed: {win_found}")
                    self.add_windows_stubs()

            if not added_any and not win_found:
                print("[!] No new types added - may need manual intervention")
                # Show a sample of errors for debugging
                print("Sample errors:")
                for line in output.splitlines():
                    if "error:" in line:
                        print(f"  {line[:200]}")
                        break
                return False

        print(f"\n[!] Reached max cycles ({max_cycles}) without success")
        return False


def main():
    if len(sys.argv) < 2:
        print("Usage: python3 autopatch_dxvk.py <dxvk_root_dir> [build_dir]")
        print("Example: python3 autopatch_dxvk.py /data/data/com.termux/files/home/skyrim-dxvk-build/dxvk-android build_cmake")
        sys.exit(1)

    dxvk_root = sys.argv[1]
    build_dir = sys.argv[2] if len(sys.argv) > 2 else "build_cmake"

    patcher = DXVKAndroidAutoPatcher(dxvk_root, build_dir)
    success = patcher.run_patch_cycle()

    if success:
        print("\n[SUCCESS] DXVK Android build ready!")
        sys.exit(0)
    else:
        print("\n[FAILED] Build not yet successful - run again to continue patching")
        sys.exit(1)


if __name__ == "__main__":
    main()
