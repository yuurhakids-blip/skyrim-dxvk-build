# DXVK 1.10.3 Android Fix Plan

## Status Perangkat Setelah Fix 1 (log 24 Dec 11:22)
- DXVK v1.10.3 termuat (`app_process64_d3d9.log`).
- Vulkan instance BERHASIL dibuat; enabled instance extensions:
  `VK_KHR_android_surface`, `VK_KHR_get_surface_capabilities2`, `VK_KHR_surface`.
- Turnip ICD BERHASIL terdaftar lewat libadrenotools (driver `imp_turnip_v24_3_0_R9v2`).
- Adapter terdeteksi: `Turnip Adreno (TM) 640`, Driver 24.2.99, Vulkan 1.3.296.
- SDL2 WSI provider aktif.
- `Bad Adapter Number` sudah hilang; Fix 1 bekerja.
- Crash baru: `CRASH: signal 11 code 1 at address 0x8` di
  `DxvkNameSet::enableExtensions+0x6c` dipanggil dari
  `DxvkAdapter::createDevice+0x394` -> `D3D9InterfaceEx::CreateDeviceEx`.

## Root Cause Crash Saat Ini
`std::array<DxvkExt*, 32> devExtensionList` di `dxvk_adapter.cpp` berisi 32 slot,
tetapi di `__ANDROID__` dua entri (`khrExternalMemoryWin32`,
`khrExternalSemaphoreWin32`) di-`#ifndef` sehingga 2 slot terakhir `nullptr`.
`enableExtensions()` men-dereference `ext->mode()` pada nullptr -> SIGSEGV di 0x8.

## Fix 2 (diterapkan)
1. `dxvk_adapter.cpp`: ganti `std::array<DxvkExt*, 32>` menjadi `std::vector<DxvkExt*>` agar ukuran selalu cocok dengan isi.
2. `d3d9_interface.cpp`: hapus blok `else` yang menduplikasi semua adapter saat display enumeration berhasil.
3. `windows.h` + `util_monitor.cpp`: fallback display Android sintetis 1920x1080@60 supaya `GetAdapterIdentifier`, `GetAdapterDisplayModeEx`, dan display mode swapchain tidak gagal (`Failed to query display info/monitor info`).

## Langkah Verifikasi
- Commit & push branch `1.10.3`.
- Trigger Actions workflow `1.10.3.yml`.
- Download artefak `libdxvk_d3d9-android-aarch64-1.10.3`.
- Salin ke `build/output/` dan `build/app604/lib/arm64-v8a/`, rebuild APK.
- Uji di perangkat, cek `log.txt` untuk error setelah device creation / swapchain / present.

## Fix 3 (diterapkan setelah log 24 Dec 12:04)
- Device creation BERHASIL sampai `DxvkDevice` dibuat; semua ext/feature/queue OK.
- Crash: `std::bad_alloc` (SIGABRT) di `DxvkStateCache::readCacheFile+0x114` -> `operator new`.
- Penyebab: `std::string(getCacheFileName().begin(), getCacheFileName().end())` memakai iterator dari dua temporary `std::string` berbeda. Nama `app_process64.dxvk-cache` (24 char) melebihi SSO libc++ (22), jadi dialokasikan di heap; selisih pointer dua alokasi berbeda menjadi ukuran raksasa -> bad_alloc.
- Fix: simpan `std::string cacheFileName = getCacheFileName();` sekali di constructor (new file), `readCacheFile`, dan `writerFunc`.

## Fix 4 (diterapkan setelah log 24 Dec 12:12)
- Fix 3 berhasil: state cache file dibuat, `DxvkDevice` dan `D3D9DeviceEx` dibuat.
- Crash `bad_alloc` hilang. Kegagalan baru: `err: Failed to create swap chain`, CreateDevice mengembalikan D3DERR_NOTAVAILABLE (0x8876086a), Skyrim menampilkan "Failed to initialize renderer".
- Root cause: `dxvk::vk::Presenter::createSurface()` di `src/vulkan/vulkan_presenter.cpp` pada `#ifdef __ANDROID__` hanya `VkResult status = VK_SUCCESS;` (no-op) dan tidak pernah memanggil `wsi::createSurface()`. Akibatnya `m_surface` tetap `VK_NULL_HANDLE`, lalu `recreateSwapChain()` gagal di query surface capabilities/formats/present modes.
- Fix: panggil `wsi::createSurface(m_window, m_vki, &m_surface)` (SDL2 WSI -> vkCreateAndroidSurfaceKHR via ANativeWindow SDL) dan cek `vkGetPhysicalDeviceSurfaceSupportKHR`; tambahkan log VkResult di tiap tahap swapchain creation untuk diagnosis berikutnya.

## Fix 5 (diterapkan setelah log 24 Dec 12:26 + debuggerd backtrace)
- Gejala: CreateDevice tidak pernah kembali (log "CreateDevice 960x540" tanpa "CreateDevice ->"),
  main thread (SDLThread tid 6472) 0 frame, watchdog melaporkan idle.
- Backtrace debuggerd: SDLThread macet di
  `DxvkShader::DxvkShader` <- `HudRenderer::createTextShaders` <- `HudRenderer::HudRenderer`
  <- `Hud::createHud` <- `D3D9SwapChainEx::CreateHud` <- `D3D9SwapChainEx` ctor
  <- `D3D9DeviceEx::ResetSwapChain` <- `CreateDeviceEx` <- `B_IDirect3D9_CreateDevice`.
- Root cause: `dxvk-android/generated/hud_text_vert.h`, `hud_text_frag.h`,
  `hud_graph_vert.h`, `hud_graph_frag.h` adalah stub `{ 0 }` (SPIR-V tidak valid).
  Iterator SPIR-V di `DxvkShader` membaca word count 0 sehingga loop analisis tidak pernah maju.
- Fix: generate header SPIR-V asli dari `src/dxvk/hud/shaders/*.vert|frag` dengan
  `glslangValidator -V --quiet --vn <base>`, commit header hasil generate, dan tambahkan
  step generate + verifikasi magic `0x07230203` di workflow `1.10.3.yml`.
- Commit: `79cb48c`; Actions run `51518206518` sukses; artefak dipasang ke APK 57 MB
  di `build/output/skyrim_gfx-signed.apk` dan `/sdcard/Download/skyrim_gfx-signed.apk`.
