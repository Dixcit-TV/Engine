#pragma once
#include <d3d12.h>
#include <d3dx12.h>
#include <wrl/client.h>
#include "../RHIResource.h"
#include "../../Misc/EnumHelpers.h"

namespace DX12Helpers
{
	static inline DXGI_FORMAT ConvertFormat(ResourceFormat inFormat) { return static_cast<DXGI_FORMAT>(inFormat); }

	static inline D3D12_RESOURCE_DIMENSION ConvertResourceType(ResourceType inType)
	{
		if (inType == ResourceType::RT_Buffer) return D3D12_RESOURCE_DIMENSION_BUFFER;
		else if (inType == ResourceType::RT_Texture1D) return D3D12_RESOURCE_DIMENSION_TEXTURE1D;
		else if (inType == ResourceType::RT_Texture2D) return D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		else if (inType == ResourceType::RT_Texture3D) return D3D12_RESOURCE_DIMENSION_TEXTURE3D;

		return D3D12_RESOURCE_DIMENSION_UNKNOWN;
	}

	static inline D3D12_RESOURCE_FLAGS ConvertResourceFlags(ResourceFlag inFlags)
	{
		D3D12_RESOURCE_FLAGS OutFlags = D3D12_RESOURCE_FLAG_NONE;
		OutFlags |= static_cast<D3D12_RESOURCE_FLAGS>(((inFlags & ResourceFlag::RFLG_RenderTarget) != ResourceFlag::RFLG_None) * D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
		OutFlags |= static_cast<D3D12_RESOURCE_FLAGS>(((inFlags & ResourceFlag::RFLG_DepthStencil) != ResourceFlag::RFLG_None) * D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
		OutFlags |= static_cast<D3D12_RESOURCE_FLAGS>(((inFlags & ResourceFlag::RFLG_UAV) != ResourceFlag::RFLG_None) * D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
		OutFlags |= static_cast<D3D12_RESOURCE_FLAGS>(((inFlags & ResourceFlag::RFLG_NoSRV) != ResourceFlag::RFLG_None) * D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE);
		return OutFlags;
	}

	static inline D3D12_HEAP_PROPERTIES ConvertHeapProperties(ResourceFlag inFlags)
	{
		D3D12_HEAP_TYPE HeapType = D3D12_HEAP_TYPE_DEFAULT;

		if ((inFlags & ResourceFlag::RFLG_Upload) != ResourceFlag::RFLG_None) HeapType = D3D12_HEAP_TYPE_UPLOAD;
		else if ((inFlags & ResourceFlag::RFLG_Readback) != ResourceFlag::RFLG_None) HeapType = D3D12_HEAP_TYPE_READBACK;
		else if ((inFlags & ResourceFlag::RFLG_Custom) != ResourceFlag::RFLG_None) HeapType = D3D12_HEAP_TYPE_CUSTOM;
		else if ((inFlags & ResourceFlag::RFLG_GpuUpload) != ResourceFlag::RFLG_None) HeapType = D3D12_HEAP_TYPE_GPU_UPLOAD;

		return CD3DX12_HEAP_PROPERTIES(HeapType);
	}

	static inline D3D12_RESOURCE_STATES ConvertResourceState(ResourceState inStates)
	{
		switch (inStates)
		{
			case ResourceState::RS_Common: return D3D12_RESOURCE_STATE_COMMON;
			case ResourceState::RS_VertexAndConstantBuffer: return D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER;
			case ResourceState::RS_IndexBuffer: return D3D12_RESOURCE_STATE_INDEX_BUFFER;
			case ResourceState::RS_RenderTarget: return D3D12_RESOURCE_STATE_RENDER_TARGET;
			case ResourceState::RS_UAV: return D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
			case ResourceState::RS_DepthWrite: return D3D12_RESOURCE_STATE_DEPTH_WRITE;
			case ResourceState::RS_DepthRead: return D3D12_RESOURCE_STATE_DEPTH_READ;
			case ResourceState::RS_NonPixelShader: return D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
			case ResourceState::RS_PixelShader: return D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
			case ResourceState::RS_StreamOut: return D3D12_RESOURCE_STATE_STREAM_OUT;
			case ResourceState::RS_IndirectArg: return D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT;
			case ResourceState::RS_CopyDest: return D3D12_RESOURCE_STATE_COPY_DEST;
			case ResourceState::RS_CopySource: return D3D12_RESOURCE_STATE_COPY_SOURCE;
			case ResourceState::RS_ResolveDest: return D3D12_RESOURCE_STATE_RESOLVE_DEST;
			case ResourceState::RS_ResolveSource: return D3D12_RESOURCE_STATE_RESOLVE_SOURCE;
			case ResourceState::RS_RayTracingAccStructure: return D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE;
			case ResourceState::RS_ShadingRateSource: return D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE;
			case ResourceState::RS_GenericRead: return D3D12_RESOURCE_STATE_GENERIC_READ;
			case ResourceState::RS_AllShaders: return D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
			case ResourceState::RS_Present: return D3D12_RESOURCE_STATE_PRESENT;
			default: return D3D12_RESOURCE_STATE_COMMON;
		}
	}

	static inline D3D_PRIMITIVE_TOPOLOGY ConvertPrimitiveTopology(PrimitiveTopology inTopology)
	{
		typedef std::underlying_type<PrimitiveTopology>::type Enumtype;
		return static_cast<D3D_PRIMITIVE_TOPOLOGY>(static_cast<Enumtype>(inTopology));
	}

	static inline D3D12_PRIMITIVE_TOPOLOGY_TYPE ConvertPrimitiveTopologyType(PrimitiveTopologyType inTopologyType)
	{
		typedef std::underlying_type<PrimitiveTopologyType>::type Enumtype;
		return static_cast<D3D12_PRIMITIVE_TOPOLOGY_TYPE>(static_cast<Enumtype>(inTopologyType));
	}

	static inline D3D12_INPUT_CLASSIFICATION ConvertInputClassification(InputClassification inInputClassification)
	{
		typedef std::underlying_type<InputClassification>::type Enumtype;
		return static_cast<D3D12_INPUT_CLASSIFICATION>(static_cast<Enumtype>(inInputClassification));
	}

	static inline D3D12_COMPARISON_FUNC ConvertCompareFunction(ComparisonFunc inCompareFunc)
	{
		typedef std::underlying_type<ComparisonFunc>::type Enumtype;
		return static_cast<D3D12_COMPARISON_FUNC>(static_cast<Enumtype>(inCompareFunc));
	}

	static inline D3D12_STENCIL_OP ConvertStencilOp(StencilOp inStencilOp)
	{
		typedef std::underlying_type<StencilOp>::type Enumtype;
		return static_cast<D3D12_STENCIL_OP>(static_cast<Enumtype>(inStencilOp));
	}

	static inline D3D12_RESOURCE_DESC ConvertDesc(const RHIResourceDesc& inDesc)
	{
		D3D12_RESOURCE_DESC OutDesc;
		OutDesc.Dimension = ConvertResourceType(inDesc.Type);
		OutDesc.Alignment = inDesc.Alignment;
		OutDesc.Width = inDesc.Width;
		OutDesc.Height = inDesc.Height;
		OutDesc.DepthOrArraySize = inDesc.Slice;
		OutDesc.MipLevels = inDesc.MipLevels;
		OutDesc.Format = ConvertFormat(inDesc.Format);
		OutDesc.SampleDesc.Count = inDesc.SampleDesc.Count;
		OutDesc.SampleDesc.Quality = inDesc.SampleDesc.Quality;
		OutDesc.Layout = static_cast<D3D12_TEXTURE_LAYOUT>(inDesc.Layout);
		OutDesc.Flags = ConvertResourceFlags(inDesc.Flags);

		return OutDesc;
	}

	static inline D3D12_SHADER_BYTECODE GetShaderByteCodes(RHIShader* inShader) 
	{ 
		if (!inShader)
		{
			return D3D12_SHADER_BYTECODE{};
		}

		DX12Shader* Shader = static_cast<DX12Shader*>(inShader);
		assert(Shader && "Invalid DX12 Shader object.");
		return { Shader->GetBlob(), Shader->GetBlobSize() };
	}

	static inline D3D12_BLEND ConvertBlend(BlendFactor inBlend)
	{
		switch (inBlend)
		{
			case BlendFactor::BF_Zero: return D3D12_BLEND_ZERO;
			case BlendFactor::BF_One: return D3D12_BLEND_ONE;
			case BlendFactor::BF_SrcAlpha: return D3D12_BLEND_SRC_ALPHA;
			case BlendFactor::BF_InvSrcAlpha: return D3D12_BLEND_INV_SRC_ALPHA;
			case BlendFactor::BF_DestAlpha: return D3D12_BLEND_DEST_ALPHA;
			case BlendFactor::BF_InvDestAlpha: return D3D12_BLEND_INV_DEST_ALPHA;
			default: return D3D12_BLEND_ZERO;
		}
	}

	static inline D3D12_BLEND_OP ConvertBlendOp(BlendOp inBlendOp)
	{
		switch (inBlendOp)
		{
			case BlendOp::BOP_Add: return D3D12_BLEND_OP_ADD;
			case BlendOp::BOP_Subtract: return D3D12_BLEND_OP_SUBTRACT;
			case BlendOp::BOP_RevSubtract: return D3D12_BLEND_OP_REV_SUBTRACT;
			case BlendOp::BOP_Min: return D3D12_BLEND_OP_MIN;
			case BlendOp::BOP_Max: return D3D12_BLEND_OP_MAX;
			default: return D3D12_BLEND_OP_ADD;
		}
	}

	static inline D3D12_BLEND_DESC ConvertBlendDesc(const BlendDesc& inBlendDesc, uint8_t RenderTargetCount)
	{
		D3D12_BLEND_DESC Res;
		Res.AlphaToCoverageEnable = inBlendDesc.AlphaToCoverageEnable;
		Res.IndependentBlendEnable = inBlendDesc.IndependentBlendEnable;
		for (uint8_t Idx = 0; Idx < RenderTargetCount; ++Idx)
		{
			const RenderTargetBlendDesc& TargetDescBlend = inBlendDesc.RenderTargets[Idx];

			D3D12_RENDER_TARGET_BLEND_DESC Desc;
			Desc.BlendEnable = TargetDescBlend.BlendEnable;
			Desc.LogicOpEnable = false;
			Desc.SrcBlend = ConvertBlend(TargetDescBlend.SrcBlend);
			Desc.DestBlend = ConvertBlend(TargetDescBlend.DestBlend);
			Desc.BlendOp = ConvertBlendOp(TargetDescBlend.ColorOp);
			Desc.SrcBlendAlpha = ConvertBlend(TargetDescBlend.SrcBlendAlpha);
			Desc.DestBlendAlpha = ConvertBlend(TargetDescBlend.DestBlendAlpha);
			Desc.BlendOpAlpha = ConvertBlendOp(TargetDescBlend.AlphaOp);
			Desc.LogicOp = D3D12_LOGIC_OP_NOOP;
			Desc.RenderTargetWriteMask = TargetDescBlend.WriteMask;

			Res.RenderTarget[Idx] = Desc;
		}

		return Res;
	}

	static inline D3D12_RASTERIZER_DESC ConvertRasterizerState(const RasterizerDesc& inDesc)
	{
		D3D12_RASTERIZER_DESC Res = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
		Res.FillMode = static_cast<D3D12_FILL_MODE>(static_cast<std::underlying_type<FillMode>::type>(inDesc.Fill));
		Res.CullMode = static_cast<D3D12_CULL_MODE>(static_cast<std::underlying_type<CullMode>::type>(inDesc.Cull));
		Res.FrontCounterClockwise = inDesc.FrontCounterClockwise;
		Res.DepthBias = inDesc.DepthBias;
		//Res.DepthBiasClamp;
		//Res.SlopeScaledDepthBias;
		Res.DepthClipEnable = inDesc.DepthClipEnable;
		Res.MultisampleEnable = inDesc.MultisampleEnable;
		//Res.AntialiasedLineEnable;
		//Res.ForcedSampleCount;
		//Res.ConservativeRaster;

		return Res;
	}

	static inline D3D12_DEPTH_STENCIL_DESC ConvertDepthStencilState(const DepthStencilDesc& inDesc)
	{
		D3D12_DEPTH_STENCIL_DESC Res;
		Res.DepthEnable = inDesc.DepthEnable;
		Res.DepthWriteMask = inDesc.DepthWriteEnable ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
		Res.DepthFunc = ConvertCompareFunction(inDesc.DepthFunc);
		Res.StencilEnable = inDesc.StencilEnable;
		Res.StencilReadMask = inDesc.StencilReadMask;
		Res.StencilWriteMask = inDesc.StencilWriteMask;

		Res.FrontFace.StencilDepthFailOp = ConvertStencilOp(inDesc.FrontFace.StencilDepthFailOp);
		Res.FrontFace.StencilFailOp = ConvertStencilOp(inDesc.FrontFace.StencilFailOp);
		Res.FrontFace.StencilPassOp = ConvertStencilOp(inDesc.FrontFace.StencilPassOp);
		Res.FrontFace.StencilFunc = ConvertCompareFunction(inDesc.FrontFace.StencilFunc);

		Res.BackFace.StencilDepthFailOp = ConvertStencilOp(inDesc.BackFace.StencilDepthFailOp);
		Res.BackFace.StencilFailOp = ConvertStencilOp(inDesc.BackFace.StencilFailOp);
		Res.BackFace.StencilPassOp = ConvertStencilOp(inDesc.BackFace.StencilPassOp);
		Res.BackFace.StencilFunc = ConvertCompareFunction(inDesc.BackFace.StencilFunc);

		return Res;
	}
}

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