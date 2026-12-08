#pragma once
#include <d3d12.h>
#include <d3dx12.h>
#include <dxgi1_3.h>
#include <wrl/client.h>
#include <exception>
#include <vector>
#include "../RHIInterface.h"

struct Viewport;
class WindowInterface;
class DX12Resource;

using namespace Microsoft::WRL;

struct DescriptorHeap
{
	ComPtr<ID3D12DescriptorHeap> Heap;
	D3D12_CPU_DESCRIPTOR_HANDLE CpuStart{};
	D3D12_GPU_DESCRIPTOR_HANDLE GpuStart{};
	UINT IncrementSize = 0;
	UINT Capacity = 0;
	UINT CurrentIndex = 0;
	bool bShaderVisible = false;

	bool Initialize(ID3D12Device* inDevice,
		D3D12_DESCRIPTOR_HEAP_TYPE inType,
		UINT inNumDescriptors,
		bool inbVisible) 
	{
		if (!inDevice || inNumDescriptors == 0) {
			return false;
		}

		// RTV and DSV heaps cannot be shader-visible.
		if (inbVisible && (inType == D3D12_DESCRIPTOR_HEAP_TYPE_RTV ||
			inType == D3D12_DESCRIPTOR_HEAP_TYPE_DSV)) {
			return false;
		}

		D3D12_DESCRIPTOR_HEAP_DESC Desc{};
		Desc.Type = inType;
		Desc.NumDescriptors = inNumDescriptors;
		Desc.Flags = inbVisible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE
			: D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		Desc.NodeMask = 0;

		if (FAILED(inDevice->CreateDescriptorHeap(&Desc, IID_PPV_ARGS(&Heap)))) {
			return false;
		}

		Capacity = inNumDescriptors;
		bShaderVisible = inbVisible;
		IncrementSize = inDevice->GetDescriptorHandleIncrementSize(inType);
		CpuStart = Heap->GetCPUDescriptorHandleForHeapStart();

		if (bShaderVisible) {
			GpuStart = Heap->GetGPUDescriptorHandleForHeapStart();
		}
		return true;
	}

	void Allocate(D3D12_CPU_DESCRIPTOR_HANDLE& OutCPUHandle, D3D12_GPU_DESCRIPTOR_HANDLE& OutGPUHandle)
	{
		OutCPUHandle = CpuStart;
		OutCPUHandle.ptr += static_cast<SIZE_T>(CurrentIndex) * IncrementSize;
		OutGPUHandle = GpuStart;
		OutGPUHandle.ptr += static_cast<SIZE_T>(CurrentIndex) * IncrementSize;

		CurrentIndex++;
	}
};

class DX12RHI final : public RHIInterface
{
public:
	DX12RHI(const Viewport& inViewport, const std::unique_ptr<WindowInterface>& inWindow);
	~DX12RHI() override;

	void FlushCommandQueue() override;
	void ExecuteCommandList() override;
	void StartFrame() override;
	void EndFrame() override;

	void CompileShader(ShaderInterface* inShader) const override;

	RenderResource* CreateConstantBuffer(uint32_t inStride, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) override;

	RenderResource* CreateVertexBuffer(uint32_t inCount, uint32_t inStride) override;
	RenderResource* CreateVertexBuffer(uint32_t inCount, uint32_t inStride, void* inInitialData) override;
	RenderResource* CreateVertexBuffer(uint32_t inCount, uint32_t inStride, RenderResource* inUploadResource, void* inInitialData) override;
	RenderResource* CreateVertexBuffer(uint32_t inCount, uint32_t inStride, RenderResource** outUploadResource, void* inInitialData) override;

	RenderResource* CreateIndexBuffer(uint32_t inCount) override;
	RenderResource* CreateIndexBuffer(uint32_t inCount, void* inInitialData) override;
	RenderResource* CreateIndexBuffer(uint32_t inCount, RenderResource* inUploadResource, void* inInitialData) override;
	RenderResource* CreateIndexBuffer(uint32_t inCount, RenderResource** outUploadResource, void* inInitialData) override;

	RenderResource* CreateCommittedResource(const RHIResourceDesc& inResourceDesc, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) override;
	RenderResource* CreateCommittedResource(const RHIResourceDesc& inResourceDesc, void* inInitialData, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) override;
	RenderResource* CreateCommittedResource(const RHIResourceDesc& inResourceDesc, RenderResource* inUploadResource, void* inInitialData, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) override;
	RenderResource* CreateCommittedResource(const RHIResourceDesc& inResourceDesc, RenderResource** outUploadResource, void* inInitialData, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) override;

	void CopyToBuffer(RenderResource* InBuffer, void* inData, uint32_t inIndexOffset, uint32_t inCount, uint32_t inStride) override;

	virtual RHIRootSignature* CreateRootSignature(const RHIRootSignatureDesc& inDesc) const override;
	virtual RHIPipelineState* CreateGraphicsPipelineState(const RHIGraphicsPipelineStateDesc& inDesc) const override;

	virtual void SetGraphicsRootSignature(RHIRootSignature* inRootSignature) override;
	virtual void SetPipelineState(RHIPipelineState* inPipelineState) override;
	virtual void SetPrimitiveTopology(PrimitiveTopology inTopology) override;
	virtual void SetVertexBuffer(RenderResource* inVertexBuffer, uint32_t inSlot = 0) override;
	virtual void SetIndexBuffer(RenderResource* inIndexBuffer) override;
	virtual void SetGraphicsRootConstantBufferView(RenderResource* inBuffer, uint32_t inRootIndex = 0, uint64_t inByteOffset = 0) override;
	virtual void SetGraphicsRootShaderResourceView(RenderResource* inBuffer, uint32_t inRootIndex = 0, uint64_t inByteOffset = 0) override;
	virtual void SetGraphicsRootUnorderedAccessView(RenderResource* inBuffer, uint32_t inRootIndex = 0, uint64_t inByteOffset = 0) override;
	virtual void SetGraphicsRoot32BitConstants(uint32_t inRootIndex, uint32_t inNum32BitValues, const void* inSrcData, uint32_t inDestOffsetIn32BitValues = 0) override;
	virtual void DrawIndexedInstanced(uint32_t inIndexCount, uint32_t inInstanceCount = 1, uint32_t inStartIndex = 0, int32_t inBaseVertex = 0, uint32_t inStartInstance = 0) override;

private:
	void ThrowIfFailed(HRESULT hr) const
	{
		if (FAILED(hr))
		{
			// Set a breakpoint on this line to catch Win32 API errors.
			throw ComException(hr);
		}
	}

	inline ComPtr<ID3D12Resource> GetCurrentBackBuffer() { return BackBuffers[CurrentBackBufferIndex]; }
	inline D3D12_CPU_DESCRIPTOR_HANDLE GetBackBufferHandle(INT Index) { return CD3DX12_CPU_DESCRIPTOR_HANDLE(RtvHeapDescriptor->GetCPUDescriptorHandleForHeapStart(), Index, RtvDescriptorSize); }
	inline D3D12_CPU_DESCRIPTOR_HANDLE GetDepthStencilHandle() { return DsvHeapDescriptor->GetCPUDescriptorHandleForHeapStart(); }

	DX12Resource* InternalCreateCommittedResource(const RHIResourceDesc& inResourceDesc) const;
	void InternalUploadToResource(RenderResource* inDestResource, RenderResource* inUploadResource, void* inInitialData) const;

	class ComException : public std::exception
	{
	public:
		ComException(HRESULT hr) : result(hr) {}

		const char* what() const noexcept override
		{
			static char s_str[64] = {};
			sprintf_s(s_str, "Failure with HRESULT of %08X",
				static_cast<unsigned int>(result));
			return s_str;
		}

	private:
		HRESULT result;
	};

	D3D12_VIEWPORT D3dViewport;
	D3D12_RECT D3dScissorRect;

	std::vector<RenderResource*> FrameResources;

	ComPtr<ID3D12Device> D3dDevice;
	ComPtr<IDXGIFactory> DxgiFactory;
	ComPtr<IDXGISwapChain> DxgiSwapChain;

	ComPtr<ID3D12Resource> BackBuffers[2];
	ComPtr<ID3D12Resource> DepthStencilResource;

	ComPtr<ID3D12CommandQueue> D3dCmdQueue;
	ComPtr<ID3D12CommandAllocator> D3dCmdAlloc;
	ComPtr<ID3D12GraphicsCommandList> D3dCmdList;

	ComPtr<ID3D12DescriptorHeap> RtvHeapDescriptor;
	ComPtr<ID3D12DescriptorHeap> DsvHeapDescriptor;

	DescriptorHeap ResourceDescriptorHeap;

	ComPtr<ID3D12Fence> RenderFrameFence;
	UINT64 RenderFrameFenceValue = 0;

	UINT64 NumRenderFrame = 0;

	UINT RtvDescriptorSize = 0;
	UINT DsvDescriptorSize = 0;
	UINT CbvSrvDescriptorSize = 0;

	UINT CurrentBackBufferIndex = 0;

	UINT Msaa4xQuality = 0;
	bool MsaaEnabled = false;
};

