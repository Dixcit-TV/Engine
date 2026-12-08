#pragma once
#include <memory>
#include "RHIResource.h"
#include "RHIPipelineState.h"

class RenderResource;
class RenderResourceWithSRV;
class ShaderInterface;
struct Viewport;
class WindowInterface;

enum class RHIType
{
	DX12
};

class RHIInterface
{
public:
	virtual ~RHIInterface() { bHasInstance = false; }

	virtual void FlushCommandQueue() = 0;
	virtual void ExecuteCommandList() = 0;
	virtual void StartFrame() = 0;
	virtual void EndFrame() = 0;

	virtual void CompileShader(ShaderInterface* inShader) const = 0;

	virtual RenderResource* CreateConstantBuffer(uint32_t inStride, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) = 0;

	virtual RenderResource* CreateVertexBuffer(uint32_t inCount, uint32_t inStride) = 0;
	virtual RenderResource* CreateVertexBuffer(uint32_t inCount, uint32_t inStride, void* inInitialData) = 0;
	virtual RenderResource* CreateVertexBuffer(uint32_t inCount, uint32_t inStride, RenderResource* inUploadResource, void* inInitialData) = 0;
	virtual RenderResource* CreateVertexBuffer(uint32_t inCount, uint32_t inStride, RenderResource** outUploadResource, void* inInitialData) = 0;

	virtual RenderResource* CreateIndexBuffer(uint32_t inCount) = 0;
	virtual RenderResource* CreateIndexBuffer(uint32_t inCount, void* inInitialData) = 0;
	virtual RenderResource* CreateIndexBuffer(uint32_t inCount, RenderResource* inUploadResource, void* inInitialData) = 0;
	virtual RenderResource* CreateIndexBuffer(uint32_t inCount, RenderResource** outUploadResource, void* inInitialData) = 0;

	virtual RenderResource* CreateCommittedResource(const RHIResourceDesc& inResourceDesc, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) = 0;
	virtual RenderResource* CreateCommittedResource(const RHIResourceDesc& inResourceDesc, void* inInitialData, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) = 0;
	virtual RenderResource* CreateCommittedResource(const RHIResourceDesc& inResourceDesc, RenderResource* inUploadResource, void* inInitialData, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) = 0;
	virtual RenderResource* CreateCommittedResource(const RHIResourceDesc& inResourceDesc, RenderResource** outUploadResource, void* inInitialData, ResourceLifetime inLifetime = ResourceLifetime::RL_Frame) = 0;

	virtual void CopyToBuffer(RenderResource* InBuffer, void* inData, uint32_t inIndexOffset, uint32_t inCount, uint32_t inStride) = 0;

	virtual RHIRootSignature* CreateRootSignature(const RHIRootSignatureDesc& inDesc) const = 0;
	virtual RHIPipelineState* CreateGraphicsPipelineState(const RHIGraphicsPipelineStateDesc& inDesc) const = 0;

	virtual void SetGraphicsRootSignature(RHIRootSignature* inRootSignature) = 0;
	virtual void SetPipelineState(RHIPipelineState* inPipelineState) = 0;
	virtual void SetPrimitiveTopology(PrimitiveTopology inTopology) = 0;
	virtual void SetVertexBuffer(RenderResource* inVertexBuffer, uint32_t inSlot = 0) = 0;
	virtual void SetIndexBuffer(RenderResource* inIndexBuffer) = 0;
	virtual void SetGraphicsRootConstantBufferView(RenderResource* inBuffer, uint32_t inRootIndex = 0, uint64_t inByteOffset = 0) = 0;
	virtual void SetGraphicsRootShaderResourceView(RenderResource* inBuffer, uint32_t inRootIndex = 0, uint64_t inByteOffset = 0) = 0;
	virtual void SetGraphicsRootUnorderedAccessView(RenderResource* inBuffer, uint32_t inRootIndex = 0, uint64_t inByteOffset = 0) = 0;
	virtual void SetGraphicsRoot32BitConstants(uint32_t inRootIndex, uint32_t inNum32BitValues, const void* inSrcData, uint32_t inDestOffsetIn32BitValues = 0) = 0;
	virtual void DrawIndexedInstanced(uint32_t inIndexCount, uint32_t inInstanceCount = 1, uint32_t inStartIndex = 0, int32_t inBaseVertex = 0, uint32_t inStartInstance = 0) = 0;

	static std::unique_ptr<RHIInterface> Create(RHIType inType, const Viewport& inViewport, const std::unique_ptr<WindowInterface>& inWindow);

protected:
	explicit RHIInterface() { bHasInstance = true; }

private:
	inline static bool bHasInstance = false;
};