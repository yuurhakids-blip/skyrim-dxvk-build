#!/usr/bin/env bash
set -euo pipefail

DXVK_VERSION="${DXVK_VERSION:-1.10.3}"
ANDROID_NDK_VERSION="${ANDROID_NDK_VERSION:-r27c}"
ANDROID_API="${ANDROID_API:-29}"

echo "=== Building DXVK ${DXVK_VERSION} for Android aarch64 ==="
echo "NDK: ${ANDROID_NDK_VERSION}, API: ${ANDROID_API}"

# Install dependencies
sudo apt-get update -y
sudo apt-get install -y --no-install-recommends \
  meson ninja-build clang lld \
  glslang-tools file \
  python3 curl unzip git ca-certificates \
  mingw-w64-x86-64-dev

# Cache/download NDK
if [ ! -d "/tmp/android-ndk-${ANDROID_NDK_VERSION}" ]; then
  curl -fsSL --retry 3 --retry-delay 2 -o /tmp/android-ndk.zip \
    "https://dl.google.com/android/repository/android-ndk-${ANDROID_NDK_VERSION}-linux.zip"
  unzip -q /tmp/android-ndk.zip -d /tmp/
  rm -f /tmp/android-ndk.zip
fi
export ANDROID_NDK="/tmp/android-ndk-${ANDROID_NDK_VERSION}"
export PATH="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin:$PATH"
echo "ANDROID_NDK=$ANDROID_NDK" >> "$GITHUB_ENV"

# Download DXVK source
curl -fsSL --retry 3 --retry-delay 2 -o /tmp/dxvk.tar.gz \
  "https://github.com/doitsujin/dxvk/archive/refs/tags/v${DXVK_VERSION}.tar.gz"
rm -rf /tmp/dxvk-src
mkdir -p /tmp/dxvk-src
tar -xzf /tmp/dxvk.tar.gz -C /tmp/dxvk-src --strip-components=1

# Copy Android patch files from repo
for f in wsi_native_surface.cpp wsi_native_surface.h native_sdl2.h vulkan_loader.cpp; do
  if [ ! -f "$f" ]; then
    echo "ERROR: Missing required patch file in repo root: $f"
    exit 1
  fi
done
mkdir -p /tmp/dxvk-src/src/wsi/sdl2 \
         /tmp/dxvk-src/src/vulkan \
         /tmp/dxvk-src/include/native/wsi
cp wsi_native_surface.cpp /tmp/dxvk-src/src/wsi/sdl2/
cp wsi_native_surface.h /tmp/dxvk-src/src/wsi/sdl2/
cp native_sdl2.h /tmp/dxvk-src/include/native/wsi/
cp vulkan_loader.cpp /tmp/dxvk-src/src/vulkan/
echo "=== Patched files ==="
find /tmp/dxvk-src/src -maxdepth 3 \( -name "*wsi*" -o -name "*vulkan_loader*" \) || true

# Patch d3d9 meson to include WSI surface source
cd /tmp/dxvk-src
if ! grep -q "wsi_native_surface.cpp" src/d3d9/meson.build; then
  sed -i "/^d3d9_src = \\[/a\\  '..\\/wsi\\/sdl2\\/wsi_native_surface.cpp'," src/d3d9/meson.build
  echo "Patched src/d3d9/meson.build to include WSI surface source"
fi

# Patch Win32 WSI provider to use Android surface
python3 -c "
from pathlib import Path
p = Path('src/dxvk/platform/dxvk_win32_exts.cpp')
txt = p.read_text()
txt = txt.replace(
  'names.add(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);',
  '#ifdef __ANDROID__\n    names.add(VK_KHR_ANDROID_SURFACE_EXTENSION_NAME);\n#else\n    names.add(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);\n#endif'
)
p.write_text(txt)
print('Patched dxvk_win32_exts.cpp')
"

# Guard Windows-only Vulkan extensions for Android
python3 -c "
from pathlib import Path
ext_h = Path('src/dxvk/dxvk_extensions.h')
txt = ext_h.read_text()
txt = txt.replace(
  \"DxvkExt extFullScreenExclusive            = { VK_EXT_FULL_SCREEN_EXCLUSIVE_EXTENSION_NAME,              DxvkExtMode::Optional };\",
  '#ifndef __ANDROID__\n    DxvkExt extFullScreenExclusive            = { VK_EXT_FULL_SCREEN_EXCLUSIVE_EXTENSION_NAME,              DxvkExtMode::Optional };\n#endif'
)
txt = txt.replace(
  \"DxvkExt khrExternalMemoryWin32            = { VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME,              DxvkExtMode::Optional };\",
  '#ifndef __ANDROID__\n    DxvkExt khrExternalMemoryWin32            = { VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME,              DxvkExtMode::Optional };\n#endif'
)
txt = txt.replace(
  \"DxvkExt khrExternalSemaphoreWin32         = { VK_KHR_EXTERNAL_SEMAPHORE_WIN32_EXTENSION_NAME,           DxvkExtMode::Optional };\",
  '#ifndef __ANDROID__\n    DxvkExt khrExternalSemaphoreWin32         = { VK_KHR_EXTERNAL_SEMAPHORE_WIN32_EXTENSION_NAME,           DxvkExtMode::Optional };\n#endif'
)
ext_h.write_text(txt)
print('Guarded Windows-only Vulkan extensions for Android')
"

# Stub out Windows-only library dependencies in meson.build files
python3 -c "
from pathlib import Path
import re

targets = ['d3d9', 'dxgi', 'd3d11', 'dxguid', 'd3dcompiler_43', 'd3dcompiler_47', 'dxbc']
pattern = re.compile(
    r\"(?:[\w_]+\.)?find_library\(\s*['\"](" + '|'.join(targets) + r")['\"][^)]*\)\"
)

for path in Path('.').rglob('meson.build'):
    lines = path.read_text(encoding='utf-8').splitlines(keepends=True)
    changed = False
    out = []
    for line in lines:
        if pattern.search(line):
            lhs = line.split('=', 1)[0].strip() if '=' in line else ''
            out.append(f'# android-stub: {line}')
            if lhs:
                out.append(f'{lhs} = declare_dependency()\n')
            changed = True
        else:
            out.append(line)
    if changed:
        path.write_text(''.join(out), encoding='utf-8')
        print(f'Patched: {path}')
"

# Patch vulkan-1 references for Android NDK
find . -name "meson.build" -exec sed -i "s/'vulkan-1'/'vulkan'/g; s/\"vulkan-1\"/\"vulkan\"/g" {} +

# Create Android stubs for Windows-only libs
NDK_BIN="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
mkdir -p /tmp/ndk-stubs /tmp/ndk-bin
for lib in d3d9 dxgi d3d11 dxguid d3dcompiler_43 d3dcompiler_47 dxbc; do
  "$NDK_BIN/llvm-ar" rcs "/tmp/ndk-stubs/lib${lib}.a"
done
printf '#!/usr/bin/env bash\nexit 0\n' > /tmp/ndk-bin/windres
chmod +x /tmp/ndk-bin/windres

# Create meson cross-compile file
python3 -c "
from pathlib import Path
ndk = '$ANDROID_NDK'
api = '$ANDROID_API'
toolchain = f'{ndk}/toolchains/llvm/prebuilt/linux-x86_64/bin'
content = f'''[binaries]
c = '{toolchain}/aarch64-linux-android{api}-clang'
cpp = '{toolchain}/aarch64-linux-android{api}-clang++'
ar = '{toolchain}/llvm-ar'
strip = '{toolchain}/llvm-strip'
windres = '/tmp/ndk-bin/windres'

[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'

[built-in options]
c_args = ['-fPIC', '-fdeclspec', '-fms-extensions', '-I/tmp/dxvk-src/include/native', '-I/tmp/dxvk-src/include/native/wsi']
cpp_args = ['-fPIC', '-std=c++17', '-fdeclspec', '-fms-extensions', '-I/tmp/dxvk-src/include/native', '-I/tmp/dxvk-src/include/native/wsi']
c_link_args = ['-L/tmp/ndk-stubs', '-lvulkan', '-Wl,--allow-shlib-undefined']
cpp_link_args = ['-L/tmp/ndk-stubs', '-lvulkan', '-Wl,--allow-shlib-undefined']
'''
Path('/tmp/android_cross.txt').write_text(content)
print('Created meson cross-compile file')
"

# Configure meson
meson setup build \
  --cross-file /tmp/android_cross.txt \
  --buildtype=release \
  -Denable_d3d10=false \
  -Denable_d3d11=false \
  -Denable_dxgi=false \
  --wipe

# Build DXVK
ninja -C build -j"$(nproc)"

# Stage built library
DXVK_LIB=$(find /tmp/dxvk-src/build -maxdepth 4 \( -name "libdxvk_d3d9.so" -o -name "dxvk_d3d9.so" -o -name "d3d9.so" \) | head -1)
if [ -z "$DXVK_LIB" ]; then
  echo "ERROR: libdxvk_d3d9.so not found!"
  find /tmp/dxvk-src/build -name "*.so" || true
  exit 1
fi
mkdir -p "${GITHUB_WORKSPACE}/artifacts"
cp "$DXVK_LIB" "${GITHUB_WORKSPACE}/artifacts/libdxvk_d3d9.so"

# Verify exported symbols
NM="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm"
LIB="${GITHUB_WORKSPACE}/artifacts/libdxvk_d3d9.so"
echo "=== Exported symbols ==="
"$NM" -D --defined-only "$LIB" | grep -E "Direct3DCreate9|dxvk_set|dxvk_native" || true

echo "=== Build complete ==="
