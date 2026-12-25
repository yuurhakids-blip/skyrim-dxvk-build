#pragma once

#include <windows.h>

#include <cstdint>

namespace dxvk::wsi {

  struct NativeSurface {
    void*     window = nullptr;
    uint32_t  width  = 0;
    uint32_t  height = 0;
  };

  bool nativeSurface(HWND hWindow, NativeSurface* pOut);

}
