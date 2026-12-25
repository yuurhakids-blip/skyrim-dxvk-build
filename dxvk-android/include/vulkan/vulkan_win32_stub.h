#pragma once

// Stub definitions for Win32-specific Vulkan extensions.
// These are not available on Android (Turnip), so we define dummy
// values to allow compilation. The extensions will simply not be
// supported on this platform and DXVK will skip them.

#ifndef VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME
#define VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME "VK_KHR_external_memory_win32"
#endif

#ifndef VK_KHR_EXTERNAL_SEMAPHORE_WIN32_EXTENSION_NAME
#define VK_KHR_EXTERNAL_SEMAPHORE_WIN32_EXTENSION_NAME "VK_KHR_external_semaphore_win32"
#endif

#ifndef VK_KHR_WIN32_KEYED_MUTEX_EXTENSION_NAME
#define VK_KHR_WIN32_KEYED_MUTEX_EXTENSION_NAME "VK_KHR_win32_keyed_mutex"
#endif

#ifndef VkImportMemoryWin32HandleInfoKHR
typedef struct VkImportMemoryWin32HandleInfoKHR {
    int dummy;
} VkImportMemoryWin32HandleInfoKHR;
#endif
