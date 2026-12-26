#if defined(DXVK_WSI_SDL2)

#include "wsi_platform_sdl2.h"
#include "wsi_native_surface.h"
#include <wsi/native_sdl2.h>
#include <android/native_window.h>
#include <vulkan/vulkan_android.h>

#include "../../util/util_error.h"
#include "../../util/util_string.h"
#include "../../util/util_win32_compat.h"

#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <SDL2/SDL_syswm.h>

namespace dxvk::wsi {

  static inline void convertMode(const SDL_DisplayMode& mode, WsiMode* pMode) {
    pMode->width       = uint32_t(mode.w);
    pMode->height      = uint32_t(mode.h);
    pMode->refreshRate = WsiRational{ uint32_t(mode.refresh_rate) * 1000u, 1000u };
    pMode->bitsPerPixel = 32u;
    pMode->interlaced  = false;
  }

  Sdl2WsiDriver::Sdl2WsiDriver() {
    libsdl = LoadLibraryA( // FIXME: Get soname as string from meson
#if defined(_WIN32)
        "SDL2.dll"
#elif defined(__APPLE__)
        "libSDL2-2.0.0.dylib"
#elif defined(__ANDROID__)
        "libSDL2.so"
#else
        "libSDL2-2.0.so.0"
#endif
      );
    if (libsdl == nullptr)
      throw DxvkError("SDL2 WSI: Failed to load SDL2 DLL.");

    #define SDL_PROC(ret, name, params) \
      name = reinterpret_cast<pfn_##name>(GetProcAddress(libsdl, #name)); \
      if (name == nullptr) { \
        FreeLibrary(libsdl); \
        libsdl = nullptr; \
        throw DxvkError("SDL2 WSI: Failed to load " #name "."); \
      }
    #include "wsi_platform_sdl2_funcs.h"

    // Auto-detect the SDL window so that createSurface() works even when the
    // port never calls dxvk_set_window_override(). SDL window IDs typically
    // start at 1 for the first window.
    if (SDL_GetWindowFromID && !portWindowOverride)
      portWindowOverride = SDL_GetWindowFromID(1);
  }

  Sdl2WsiDriver::~Sdl2WsiDriver() {
    FreeLibrary(libsdl);
  }

  std::vector<const char *> Sdl2WsiDriver::getInstanceExtensions() {
    SDL_Vulkan_LoadLibrary(nullptr);

    uint32_t extensionCount = 0;
    if (!SDL_Vulkan_GetInstanceExtensions(nullptr, &extensionCount, nullptr))
      throw DxvkError(str::format("SDL2 WSI: Failed to get instance extension count. ", SDL_GetError()));

    auto extensionNames = std::vector<const char *>(extensionCount);
    if (!SDL_Vulkan_GetInstanceExtensions(nullptr, &extensionCount, extensionNames.data()))
      throw DxvkError(str::format("SDL2 WSI: Failed to get instance extensions. ", SDL_GetError()));

    return extensionNames;
  }

  // === Monitor ===

  HMONITOR Sdl2WsiDriver::getDefaultMonitor() {
    return toHmonitor(0);
  }

  HMONITOR Sdl2WsiDriver::enumMonitors(uint32_t index) {
    return isDisplayValid(static_cast<int32_t>(index))
           ? toHmonitor(static_cast<int32_t>(index))
           : nullptr;
  }

  HMONITOR Sdl2WsiDriver::enumMonitors(
          const LUID *adapterLUID[], uint32_t numLUIDs, uint32_t index) {
    return enumMonitors(index);
  }

  bool Sdl2WsiDriver::getDisplayName(
          HMONITOR         hMonitor,
          WCHAR            (&Name)[32]) {
    const int32_t displayId = fromHmonitor(hMonitor);
    if (!isDisplayValid(displayId))
      return false;
    const char* name = SDL_GetDisplayName(displayId);
    if (!name)
      return false;
    size_t len = strnlen(name, 31);
    for (size_t i = 0; i < len; i++)
      Name[i] = WCHAR(name[i]);
    Name[len] = L'\0';
    return true;
  }

  bool Sdl2WsiDriver::getDesktopCoordinates(
          HMONITOR         hMonitor,
          RECT*            pRect) {
    const int32_t displayId = fromHmonitor(hMonitor);
    if (!isDisplayValid(displayId))
      return false;
    SDL_Rect bounds;
    if (SDL_GetDisplayBounds(displayId, &bounds) != 0)
      return false;
    pRect->left   = bounds.x;
    pRect->top    = bounds.y;
    SDL_DisplayMode mode;
    if (SDL_GetCurrentDisplayMode(displayId, &mode) != 0)
      return false;
    pRect->right  = bounds.x + static_cast<LONG>(mode.w);
    pRect->bottom = bounds.y + static_cast<LONG>(mode.h);
    return true;
  }

  bool Sdl2WsiDriver::getDisplayMode(
          HMONITOR         hMonitor,
          uint32_t         modeNumber,
          WsiMode*         pMode) {
    const int32_t displayId = fromHmonitor(hMonitor);
    if (!isDisplayValid(displayId))
      return false;
    SDL_DisplayMode mode;
    if (SDL_GetDisplayMode(displayId, static_cast<int>(modeNumber), &mode) != 0)
      return false;
    convertMode(mode, pMode);
    return true;
  }

  bool Sdl2WsiDriver::getCurrentDisplayMode(
          HMONITOR         hMonitor,
          WsiMode*         pMode) {
    const int32_t displayId = fromHmonitor(hMonitor);
    if (!isDisplayValid(displayId))
      return false;
    SDL_DisplayMode mode;
    if (SDL_GetCurrentDisplayMode(displayId, &mode) != 0)
      return false;
    convertMode(mode, pMode);
    return true;
  }

  bool Sdl2WsiDriver::getDesktopDisplayMode(
          HMONITOR         hMonitor,
          WsiMode*         pMode) {
    return getCurrentDisplayMode(hMonitor, pMode);
  }

  WsiEdidData Sdl2WsiDriver::getMonitorEdid(HMONITOR hMonitor) {
    return WsiEdidData();
  }

  // === Window ===

  void Sdl2WsiDriver::getWindowSize(
          HWND      hWindow,
          uint32_t* pWidth,
          uint32_t* pHeight) {
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns)) {
      if (pWidth)  *pWidth  = ns.width;
      if (pHeight) *pHeight = ns.height;
      return;
    }
    SDL_Window* window = fromHwnd(hWindow);
    if (!window)
      return;
    int32_t w, h;
    SDL_GetWindowSize(window, &w, &h);
    if (pWidth)  *pWidth  = uint32_t(w);
    if (pHeight) *pHeight = uint32_t(h);
  }

  void Sdl2WsiDriver::resizeWindow(
          HWND             hWindow,
          DxvkWindowState* pState,
          uint32_t         width,
          uint32_t         height) {
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns)) return;
    SDL_Window* window = fromHwnd(hWindow);
    if (window)
      SDL_SetWindowSize(window, int32_t(width), int32_t(height));
  }

  bool Sdl2WsiDriver::setWindowMode(
          HMONITOR         hMonitor,
          HWND             hWindow,
    const WsiMode&         mode) {
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns)) return true;
    const int32_t displayId = fromHmonitor(hMonitor);
    SDL_Window* window      = fromHwnd(hWindow);
    if (!window || !isDisplayValid(displayId))
      return false;

    SDL_DisplayMode wantedMode = { };
    wantedMode.w            = mode.width;
    wantedMode.h            = mode.height;
    wantedMode.refresh_rate = mode.refreshRate.numerator != 0
      ? mode.refreshRate.numerator / mode.refreshRate.denominator
      : 0;

    SDL_DisplayMode modeSdl = { };
    if (SDL_GetClosestDisplayMode(displayId, &wantedMode, &modeSdl) == nullptr)
      return false;
    if (SDL_SetWindowDisplayMode(window, &modeSdl) != 0)
      return false;
    return true;
  }

  bool Sdl2WsiDriver::enterFullscreenMode(
          HMONITOR         hMonitor,
          HWND             hWindow,
          DxvkWindowState* pState,
          [[maybe_unused]]
          bool             modeSwitch) {
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns)) return true;
    const int32_t displayId = fromHmonitor(hMonitor);
    SDL_Window* window      = fromHwnd(hWindow);
    if (!window || !isDisplayValid(displayId))
      return false;

    const uint32_t flags = SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (SDL_SetWindowFullscreen(window, flags) != 0) {
      Logger::err(str::format("SDL2 WSI: enterFullscreenMode: SDL_SetWindowFullscreen: ", SDL_GetError()));
      return false;
    }
    return true;
  }

  bool Sdl2WsiDriver::leaveFullscreenMode(
          HWND             hWindow,
          DxvkWindowState* pState,
          [[maybe_unused]]
          bool             restoreCoordinates) {
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns)) return true;
    SDL_Window* window = fromHwnd(hWindow);
    if (!window)
      return true;
    if (SDL_SetWindowFullscreen(window, 0) != 0) {
      Logger::err(str::format("SDL2 WSI: leaveFullscreenMode: SDL_SetWindowFullscreen: ", SDL_GetError()));
      return false;
    }
    return true;
  }

  bool Sdl2WsiDriver::restoreDisplayMode() {
    return true;
  }

  HMONITOR Sdl2WsiDriver::getWindowMonitor(HWND hWindow) {
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns)) return toHmonitor(0);
    SDL_Window* window = fromHwnd(hWindow);
    if (!window)
      return nullptr;
    return toHmonitor(SDL_GetWindowDisplayIndex(window));
  }

  bool Sdl2WsiDriver::isWindow(HWND hWindow) {
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns)) return true;
    return fromHwnd(hWindow) != nullptr;
  }

  bool Sdl2WsiDriver::isMinimized(HWND hWindow) {
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns)) return false;
    SDL_Window* window = fromHwnd(hWindow);
    if (!window)
      return false;
    return (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
  }

  bool Sdl2WsiDriver::isOccluded(HWND hWindow) {
    return false;
  }

  void Sdl2WsiDriver::updateFullscreenWindow(
          HMONITOR hMonitor,
          HWND     hWindow,
          bool     forceTopmost) {
    // No-op on Android: fullscreen state is managed by the app/SDL.
  }

  // === Surface ===

  VkResult Sdl2WsiDriver::createSurface(
          HWND                hWindow,
          PFN_vkGetInstanceProcAddr pfnVkGetInstanceProcAddr,
          VkInstance          instance,
          VkSurfaceKHR*       pSurface) {
    // On Android with Turnip, SDL_Vulkan_CreateSurface loads the system
    // libvulkan into the main linker namespace, while the custom Turnip
    // driver lives in libadrenotools' isolated namespace. SDL would call
    // the wrong libvulkan → surface creation silently fails → blackscreen.
    // Instead, get the ANativeWindow* via SDL_GetWindowWMInfo (exported by
    // libSDL2.so) and call vkCreateAndroidSurfaceKHR through DXVK's own
    // instance proc addr (same approach as DXVK 1.10.3's
    // wsi_presenter_sdl2.cpp).
    //
    // SDL_SysWMinfo is not available in build headers (SDL_VIDEO_DRIVER_ANDROID
    // not defined), so we read the struct as raw bytes:
    //   offset 0: SDL_version (4 bytes)
    //   offset 4: SDL_SYSWM_TYPE subsystem (4 bytes, =9 for Android)
    //   offset 8: union start, android.window (void*) at offset 8

    auto create = reinterpret_cast<PFN_vkCreateAndroidSurfaceKHR>(
      pfnVkGetInstanceProcAddr(instance, "vkCreateAndroidSurfaceKHR"));
    if (!create)
      return VK_ERROR_EXTENSION_NOT_PRESENT;

    // Helper lambda: try SDL_GetWindowWMInfo on a given SDL_Window*
    auto tryWmInfo = [&](SDL_Window* window) -> VkResult {
      if (!window || !SDL_GetWindowWMInfo)
        return VK_ERROR_INITIALIZATION_FAILED;
      uint8_t wmInfo[64] = { };
      if (!SDL_GetWindowWMInfo(window, wmInfo))
        return VK_ERROR_INITIALIZATION_FAILED;
      int subsystem = *reinterpret_cast<int*>(wmInfo + 4);
      if (subsystem != 9)  // SDL_SYSWM_ANDROID
        return VK_ERROR_INITIALIZATION_FAILED;
      void* winPtr = *reinterpret_cast<void**>(wmInfo + 8);
      if (!winPtr)
        return VK_ERROR_INITIALIZATION_FAILED;
      VkAndroidSurfaceCreateInfoKHR createInfo =
        { VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR, nullptr, 0,
          static_cast<ANativeWindow*>(winPtr) };
      return create(instance, &createInfo, nullptr, pSurface);
    };

    // 1. Try nativeSurface() (set by dxvk_native_surface() from the port)
    NativeSurface ns;
    if (nativeSurface(hWindow, &ns) && ns.window) {
      VkAndroidSurfaceCreateInfoKHR createInfo =
        { VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR, nullptr, 0,
          static_cast<ANativeWindow*>(ns.window) };
      return create(instance, &createInfo, nullptr, pSurface);
    }

    // 2. Fallback: SDL_GetWindowWMInfo on hWindow (same as DXVK 1.10.3's
    //    fromHwnd(hWindow) → SDL_GetWindowWMInfo(window, ...)).
    VkResult r = tryWmInfo(reinterpret_cast<SDL_Window*>(hWindow));
    if (r == VK_SUCCESS)
      return r;

    // 3. Fallback: SDL_GetWindowWMInfo on portWindowOverride (set by
    //    dxvk_set_window_override() from the port scanner)
    r = tryWmInfo(portWindowOverride);
    if (r == VK_SUCCESS)
      return r;

    // 4. Last resort: SDL_Vulkan_CreateSurface
    if (SDL_Vulkan_CreateSurface && SDL_Vulkan_CreateSurface(portWindowOverride, instance, pSurface))
      return VK_SUCCESS;

    return VK_ERROR_INITIALIZATION_FAILED;
  }

  static bool createSdl2WsiDriver(WsiDriver **driver) {
    try {
      *driver = new Sdl2WsiDriver();
    } catch (const DxvkError& e) {
      return false;
    }
    return true;
  }

  WsiBootstrap Sdl2WSI = {
    "SDL2",
    createSdl2WsiDriver
  };

}

#endif