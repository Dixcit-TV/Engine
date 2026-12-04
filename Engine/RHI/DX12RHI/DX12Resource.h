#pragma once
#include <d3d12.h>
#include <wrl/client.h>
#include "../RHIResource.h"

class DX12Resource : public RHIResource
{
public:
	DX12Resource() = default;

	ID3D12Resource* Get() { return Resource.Get(); }
	ID3D12Resource** GetAddress() { return Resource.GetAddressOf(); }
	D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const { return Resource->GetGPUVirtualAddress(); }
	ID3D12Resource** ReleaseAndGetAddress() { return Resource.ReleaseAndGetAddressOf(); }
private:
	Microsoft::WRL::ComPtr<ID3D12Resource> Resource;
};

class DX12VertexResourceView : public RHIResourceView
{
public:
	D3D12_VERTEX_BUFFER_VIEW View;
};

class DX12IndexResourceView : public RHIResourceView
{
public:
	D3D12_INDEX_BUFFER_VIEW View;
};