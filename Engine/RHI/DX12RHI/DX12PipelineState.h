#pragma once
#include "../RHIPipelineState.h"
#include <d3dx12.h>

class DX12RootSignature final : public RHIRootSignature
{
public:
	ID3D12RootSignature* Get() const { return RootSig.Get(); }
	ID3D12RootSignature** ReleaseAndGetAddress() { return RootSig.ReleaseAndGetAddressOf(); }
private:
	Microsoft::WRL::ComPtr<ID3D12RootSignature> RootSig;
};

class DX12PipelineState final : public RHIPipelineState
{
public:
	ID3D12PipelineState* Get() const { return PSO.Get(); }
	ID3D12PipelineState** ReleaseAndGetAddress() { return PSO.ReleaseAndGetAddressOf(); }
private:
	Microsoft::WRL::ComPtr<ID3D12PipelineState> PSO;
};