#pragma once

// Stub d3d12.h for Android D3D9-only build.
// DXVK 2.4.1 d3d9_include.h includes <d3d12.h> for D3D9On12, which is not
// relevant on Android. Forward-declare the COM interfaces so the include
// resolves; D3D9On12 code paths are not compiled on this platform.

#ifndef __ID3D12Device_FORWARD_DEFINED__
#define __ID3D12Device_FORWARD_DEFINED__
typedef interface ID3D12Device ID3D12Device;
#endif

#ifndef __ID3D12CommandQueue_FORWARD_DEFINED__
#define __ID3D12CommandQueue_FORWARD_DEFINED__
typedef interface ID3D12CommandQueue ID3D12CommandQueue;
#endif

#ifndef __ID3D12Fence_FORWARD_DEFINED__
#define __ID3D12Fence_FORWARD_DEFINED__
typedef interface ID3D12Fence ID3D12Fence;
#endif

#ifndef __ID3D12GraphicsCommandList_FORWARD_DEFINED__
#define __ID3D12GraphicsCommandList_FORWARD_DEFINED__
typedef interface ID3D12GraphicsCommandList ID3D12GraphicsCommandList;
#endif
