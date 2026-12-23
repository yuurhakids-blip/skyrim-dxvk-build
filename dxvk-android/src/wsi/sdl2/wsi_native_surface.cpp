#include "wsi_native_surface.h"

#include <wsi/native_sdl2.h>

#include <mutex>

namespace dxvk::wsi {
  // Defined here (single TU); see native_sdl2.h. Set by the port through
  // dxvk_set_window_override() so the fake guest HWND resolves to the real
  // SDL window for presentation and sizing.
  SDL_Window* portWindowOverride = nullptr;
}

namespace {
  std::mutex g_lock;
  void*      g_hwnd;
  dxvk::wsi::NativeSurface g_surface;
}

namespace dxvk::wsi {
  bool nativeSurface(HWND hWindow, NativeSurface* pOut) {
    std::lock_guard<std::mutex> lock(g_lock);
    if (!g_hwnd || (void*)hWindow != g_hwnd)
      return false;
    if (pOut)
      *pOut = g_surface;
    return true;
  }
}

extern "C" __attribute__((visibility("default")))
void dxvk_native_surface(void* hwnd, void* window, uint32_t width, uint32_t height) {
  std::lock_guard<std::mutex> lock(g_lock);
  g_hwnd = window ? hwnd : nullptr;
  g_surface = { window, width, height };
}

// Port hook: register the real SDL window so DXVK WSI ignores the fake guest
// HWND passed by the game. Called by the port's scanner before Direct3DCreate9.
extern "C" __attribute__((visibility("default")))
void dxvk_set_window_override(void* window) {
  dxvk::wsi::portWindowOverride = static_cast<SDL_Window*>(window);
}
