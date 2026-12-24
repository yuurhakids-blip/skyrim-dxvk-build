// Android stubs for Windows API and OpenXR/OpenVR symbols
// that are not available on Android.

// Include headers to get the class definitions for static member stubs
#include "dxvk_openvr.h"
#include "dxvk_openxr.h"
#include <windows.h>

// === Windows API stubs ===
extern "C" BOOL SetProcessDPIAware() {
    return TRUE;
}

// === OpenVR / OpenXR static instance stubs ===
// On desktop these are defined in dxvk_openvr.cpp / dxvk_openxr.cpp.
// On Android we provide empty stubs so the linker can resolve them.
namespace dxvk {
  // Static instances
  VrInstance VrInstance::s_instance;
  DxvkXrProvider DxvkXrProvider::s_instance;

  // Constructor/Destructor stubs
  VrInstance::VrInstance() {}
  VrInstance::~VrInstance() {}
  DxvkXrProvider::DxvkXrProvider() {}
  DxvkXrProvider::~DxvkXrProvider() {}
}
