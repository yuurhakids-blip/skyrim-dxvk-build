# DXVK 1.10.3 Android Fix Plan

## Crash Summary
- **Symptom:** Game crashes with `MessageBoxA: [Skyrim] Failed to initialize renderer. Bad Adapter Number or Adapter not found.`
- **DXVK Version:** v1.10.3 (loaded OK per `app_process64_d3d9.log`)
- **Exit Code:** `ExitProcess(0)` — clean exit, not SIGSEGV/SIGABRT
- **Driver:** `AlexSanz_TurnipZ-0_5_0` (Vulkan)
- **Root Cause Hypothesis:** DXVK 1.10.3 cannot enumerate Vulkan physical device (Adreno 640) properly after `Direct3DCreate9` succeeds. Vulkan instance creation or adapter enumeration fails.

## Evidence from Logs
- `app_process64_d3d9.log`: `DXVK: v1.10.3` — DXVK library loads OK
- `gfx_driver.log`: Multiple drivers show `DXVK Direct3DCreate9 OK` — D3D9 device creation succeeds
- `log.txt`: `Bad Adapter Number or Adapter not found` — Vulkan adapter enumeration fails after D3D9 create
- Guest stack shows crash in render pipeline: TESV.exe → KronosSuite → HyperionSuite → KHAOS → Themis_OAR → TESV.exe

## Fix Tasks

### Fix 1: Investigate dxvk_instance.cpp — Vulkan Instance Creation
- **Issue:** DXVK 1.10.3 may create Vulkan instance without proper Android/Adreno extensions
- **Acceptance:** Vulkan instance enumerates Adreno 640 physical device successfully
- **Files:** `src/dxvk/dxvk_instance.cpp`, `src/dxvk/dxvk_adapter.cpp`

### Fix 2: Investigate dxvk_adapter.cpp — Physical Device Enumeration
- **Issue:** `Bad Adapter Number` suggests adapter index mapping is wrong
- **Acceptance:** `vkEnumeratePhysicalDevices` returns Adreno 640, adapter index maps correctly
- **Files:** `src/dxvk/dxvk_adapter.cpp`

### Fix 3: Investigate dxvk_device.cpp — Device Creation
- **Issue:** Vulkan device creation may fail silently, causing adapter number mismatch
- **Acceptance:** Vulkan device created successfully on Adreno 640
- **Files:** `src/dxvk/dxvk_device.cpp`

### Fix 4: Investigate WSI/SDL2 — Window Surface Creation
- **Issue:** SDL2 WSI may not create proper Android surface for Vulkan
- **Acceptance:** `VK_KHR_android_surface` surface created successfully
- **Files:** `src/wsi/sdl2/wsi_window_sdl2.cpp`, `src/wsi/sdl2/wsi_native_surface.cpp`

### Fix 5: Verify dxvk_set_vulkan_handle / dxvk_set_window_override
- **Issue:** Vulkan handle from libadrenotools may not be passed correctly to DXVK
- **Acceptance:** `dxvk_set_vulkan_handle()` and `dxvk_set_window_override()` called correctly in scanner.c
- **Files:** `src/dxvk/dxvk_instance.cpp` (how handle is used), scanner.c (how handle is passed)

## Build & Test Cycle
1. Patch source
2. Commit & push to branch `1.10.3`
3. Trigger GitHub Actions workflow `1.10.3.yml`
4. Download artifact `libdxvk_d3d9-android-aarch64-1.10.3`
5. Replace `build/output/libdxvk_d3d9.so` and `build/app604/lib/arm64-v8a/libdxvk_d3d9.so`
6. Rebuild APK via `scripts/build-apk.sh`
7. Install on device, test Vulkan

## Max Fix Cycles: 5