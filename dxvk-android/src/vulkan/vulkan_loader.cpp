#include "vulkan_loader.h"

#include <dlfcn.h>

// Port hook: libadrenotools returns a dlopen handle to the system Vulkan loader
// loaded inside an isolated linker namespace whose driver was replaced by a
// custom Turnip driver. The port hands us that handle before Direct3DCreate9
// so all Vulkan calls go through the isolated loader instead of the process's
// system libvulkan. When no custom driver is used this stays null and the
// normal statically-linked vkGetInstanceProcAddr is used.
namespace {
  PFN_vkGetInstanceProcAddr g_portGetInstanceProcAddr = nullptr;
}

extern "C" __attribute__((visibility("default")))
void dxvk_set_vulkan_handle(void* handle) {
  g_portGetInstanceProcAddr = handle
    ? reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(handle, "vkGetInstanceProcAddr"))
    : nullptr;
}

namespace dxvk::vk {

  static PFN_vkVoidFunction GetInstanceProcAddr(VkInstance instance, const char* name) {
    if (g_portGetInstanceProcAddr)
      return g_portGetInstanceProcAddr(instance, name);
    return vkGetInstanceProcAddr(instance, name);
  }

  PFN_vkVoidFunction LibraryLoader::sym(const char* name) const {
    return dxvk::vk::GetInstanceProcAddr(nullptr, name);
  }
  
  
  InstanceLoader::InstanceLoader(bool owned, VkInstance instance)
  : m_getInstanceProcAddr(reinterpret_cast<PFN_vkGetInstanceProcAddr>(
      dxvk::vk::GetInstanceProcAddr(nullptr, "vkGetInstanceProcAddr"))),
    m_instance(instance), m_owned(owned) { }
  
  
  PFN_vkVoidFunction InstanceLoader::sym(const char* name) const {
    return dxvk::vk::GetInstanceProcAddr(m_instance, name);
  }
  
  
  DeviceLoader::DeviceLoader(bool owned, VkInstance instance, VkDevice device)
  : m_getDeviceProcAddr(reinterpret_cast<PFN_vkGetDeviceProcAddr>(
      dxvk::vk::GetInstanceProcAddr(instance, "vkGetDeviceProcAddr"))),
    m_device(device), m_owned(owned) { }
  
  
  PFN_vkVoidFunction DeviceLoader::sym(const char* name) const {
    return m_getDeviceProcAddr(m_device, name);
  }
  
  
  LibraryFn::LibraryFn(PFN_vkGetInstanceProcAddr loaderProc) {
    if (loaderProc)
      vkGetInstanceProcAddr = loaderProc;
    else
      vkGetInstanceProcAddr = reinterpret_cast<PFN_vkGetInstanceProcAddr>(sym("vkGetInstanceProcAddr"));
  }
  LibraryFn::~LibraryFn() { }
  
  
  InstanceFn::InstanceFn(LibraryFn* loader, bool owned, VkInstance instance)
  : InstanceLoader(owned, instance) { }
  InstanceFn::~InstanceFn() {
    if (m_owned)
      this->vkDestroyInstance(m_instance, nullptr);
  }
  
  
  DeviceFn::DeviceFn(InstanceFn* vki, bool owned, VkDevice device)
  : DeviceLoader(owned, vki->instance(), device) { }
  DeviceFn::~DeviceFn() {
    if (m_owned)
      this->vkDestroyDevice(m_device, nullptr);
  }
  
}