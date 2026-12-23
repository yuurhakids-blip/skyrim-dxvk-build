#include <cstdint>
#include <windows.h>

#include <SDL2/SDL.h>

namespace dxvk::wsi {

  // Port override: the guest passes a fake 32-bit HWND that is not a real
  // SDL_Window. When the port registers its actual SDL window via
  // dxvk_set_window_override(), every HWND->window conversion resolves to it.
  extern SDL_Window* portWindowOverride;

  inline SDL_Window* fromHwnd(HWND hWindow) {
    return portWindowOverride ? portWindowOverride
                              : reinterpret_cast<SDL_Window*>(hWindow);
  }

  inline HWND toHwnd(SDL_Window* pWindow) {
    if (portWindowOverride)
      return reinterpret_cast<HWND>(portWindowOverride);
    return reinterpret_cast<HWND>(pWindow);
  }

  // Offset so null HMONITORs go to -1
  inline int32_t fromHmonitor(HMONITOR hMonitor) {
    return static_cast<int32_t>(reinterpret_cast<intptr_t>(hMonitor)) - 1;
  }

  // Offset so -1 display id goes to 0 == NULL
  inline HMONITOR toHmonitor(int32_t displayId) {
    return reinterpret_cast<HMONITOR>(static_cast<intptr_t>(displayId + 1));
  }

}