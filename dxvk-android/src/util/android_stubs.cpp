// Android stubs for Windows API and OpenXR/OpenVR symbols
// that are not available on Android.

#include "dxvk_openvr.h"
#include "dxvk_openxr.h"
#include <windows.h>

// === Windows API stubs ===
extern "C" BOOL SetProcessDPIAware() {
    return TRUE;
}

// === OpenVR stubs ===
namespace dxvk {

  // Static instances
  VrInstance VrInstance::s_instance;
  DxvkXrProvider DxvkXrProvider::s_instance;

  // Constructor/Destructor stubs
  VrInstance::VrInstance() {}
  VrInstance::~VrInstance() {}
  DxvkXrProvider::DxvkXrProvider() {}
  DxvkXrProvider::~DxvkXrProvider() {}

  // VrInstance methods
  std::string_view VrInstance::getName() { return ""; }
  DxvkNameSet VrInstance::getInstanceExtensions() { return {}; }
  DxvkNameSet VrInstance::getDeviceExtensions(uint32_t adapterId) { return {}; }
  void VrInstance::initInstanceExtensions() {}
  void VrInstance::initDeviceExtensions(const DxvkInstance* instance) {}
  DxvkNameSet VrInstance::queryInstanceExtensions() const { return {}; }
  DxvkNameSet VrInstance::queryDeviceExtensions(Rc<DxvkAdapter> adapter) const { return {}; }
  DxvkNameSet VrInstance::parseExtensionList(const std::string& str) const { return {}; }
  vr::IVRCompositor* VrInstance::getCompositor() { return nullptr; }
  void VrInstance::shutdown() {}
  HMODULE VrInstance::loadLibrary() { return nullptr; }
  void VrInstance::freeLibrary() {}
  void* VrInstance::getSym(const char* sym) { return nullptr; }
  bool VrInstance::waitVrKeyReady() const { return false; }

  // DxvkXrProvider methods
  std::string_view DxvkXrProvider::getName() { return ""; }
  DxvkNameSet DxvkXrProvider::getInstanceExtensions() { return {}; }
  DxvkNameSet DxvkXrProvider::getDeviceExtensions(uint32_t adapterId) { return {}; }
  void DxvkXrProvider::initInstanceExtensions() {}
  void DxvkXrProvider::initDeviceExtensions(const DxvkInstance* instance) {}
  DxvkNameSet DxvkXrProvider::queryInstanceExtensions() const { return {}; }
  DxvkNameSet DxvkXrProvider::queryDeviceExtensions() const { return {}; }
  DxvkNameSet DxvkXrProvider::parseExtensionList(const std::string& str) const { return {}; }
  bool DxvkXrProvider::loadFunctions() { return false; }
  void DxvkXrProvider::shutdown() {}
  HMODULE DxvkXrProvider::loadLibrary() { return nullptr; }
  void DxvkXrProvider::freeLibrary() {}
  void* DxvkXrProvider::getSym(const char* sym) { return nullptr; }

}
