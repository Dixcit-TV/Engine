#pragma once
#include <cassert>
#include <d3d12.h>
#include <d3dx12.h>
#include "../RHIResource.h"
#include "../RHIPipelineState.h"
#include "DX12Shader.h"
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
		switch (inTopology)
		{
			case PrimitiveTopology::PT_PointList: return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
			case PrimitiveTopology::PT_LineList: return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
			case PrimitiveTopology::PT_LineStrip: return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
			case PrimitiveTopology::PT_TriangleList: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
			case PrimitiveTopology::PT_TriangleStrip: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
			case PrimitiveTopology::PT_LineList_Adj: return D3D_PRIMITIVE_TOPOLOGY_LINELIST_ADJ;
			case PrimitiveTopology::PT_LineStrip_Adj: return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP_ADJ;
			case PrimitiveTopology::PT_TriangleList_Adj: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST_ADJ;
			case PrimitiveTopology::PT_TriangleStrip_Adj: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP_ADJ;
			default: return D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
		}
	}

	static inline D3D12_PRIMITIVE_TOPOLOGY_TYPE ConvertPrimitiveTopologyType(PrimitiveTopologyType inTopologyType)
	{
		switch (inTopologyType)
		{
			case PrimitiveTopologyType::PTT_Point: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
			case PrimitiveTopologyType::PTT_Line: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
			case PrimitiveTopologyType::PTT_Triangle: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
			case PrimitiveTopologyType::PTT_Patch: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH;
			default: return D3D12_PRIMITIVE_TOPOLOGY_TYPE_UNDEFINED;
		}
	}

	static inline D3D12_INPUT_CLASSIFICATION ConvertInputClassification(InputClassification inInputClassification)
	{
		return inInputClassification == InputClassification::IC_PerInstance
			? D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA
			: D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
	}

	static inline D3D12_COMPARISON_FUNC ConvertCompareFunction(ComparisonFunc inCompareFunc)
	{
		switch (inCompareFunc)
		{
			case ComparisonFunc::CF_Never: return D3D12_COMPARISON_FUNC_NEVER;
			case ComparisonFunc::CF_Less: return D3D12_COMPARISON_FUNC_LESS;
			case ComparisonFunc::CF_Equal: return D3D12_COMPARISON_FUNC_EQUAL;
			case ComparisonFunc::CF_LessEqual: return D3D12_COMPARISON_FUNC_LESS_EQUAL;
			case ComparisonFunc::CF_Greater: return D3D12_COMPARISON_FUNC_GREATER;
			case ComparisonFunc::CF_NotEqual: return D3D12_COMPARISON_FUNC_NOT_EQUAL;
			case ComparisonFunc::CF_GreaterEqual: return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
			case ComparisonFunc::CF_Always: return D3D12_COMPARISON_FUNC_ALWAYS;
			default: return D3D12_COMPARISON_FUNC_NONE;
		}
	}

	static inline D3D12_STENCIL_OP ConvertStencilOp(StencilOp inStencilOp)
	{
		switch (inStencilOp)
		{
			case StencilOp::SO_Keep: return D3D12_STENCIL_OP_KEEP;
			case StencilOp::SO_Zero: return D3D12_STENCIL_OP_ZERO;
			case StencilOp::SO_Replace: return D3D12_STENCIL_OP_REPLACE;
			case StencilOp::SO_Incr_Sat: return D3D12_STENCIL_OP_INCR_SAT;
			case StencilOp::SO_Decr_Sat: return D3D12_STENCIL_OP_DECR_SAT;
			case StencilOp::SO_Invert: return D3D12_STENCIL_OP_INVERT;
			case StencilOp::SO_Incr: return D3D12_STENCIL_OP_INCR;
			case StencilOp::SO_Decr: return D3D12_STENCIL_OP_DECR;
			default: return D3D12_STENCIL_OP_KEEP;
		}
	}

	static inline D3D12_SHADER_VISIBILITY ConvertShaderVisibility(ShaderVisibility inVisibility)
	{
		switch (inVisibility)
		{
			case ShaderVisibility::SV_Vertex: return D3D12_SHADER_VISIBILITY_VERTEX;
			case ShaderVisibility::SV_Hull: return D3D12_SHADER_VISIBILITY_HULL;
			case ShaderVisibility::SV_Domain: return D3D12_SHADER_VISIBILITY_DOMAIN;
			case ShaderVisibility::SV_Geometry: return D3D12_SHADER_VISIBILITY_GEOMETRY;
			case ShaderVisibility::SV_Pixel: return D3D12_SHADER_VISIBILITY_PIXEL;
			default: return D3D12_SHADER_VISIBILITY_ALL;
		}
	}

	static inline D3D12_DESCRIPTOR_RANGE_TYPE ConvertDescriptorRangeType(DescriptorRangeType inType)
	{
		switch (inType)
		{
			case DescriptorRangeType::DRT_SRV: return D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
			case DescriptorRangeType::DRT_UAV: return D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
			case DescriptorRangeType::DRT_CBV: return D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
			case DescriptorRangeType::DRT_Sampler: return D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
			default: return D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		}
	}

	static inline D3D12_DESCRIPTOR_RANGE_FLAGS ConvertDescriptorRangeFlags(DescriptorRangeFlags inFlags)
	{
		D3D12_DESCRIPTOR_RANGE_FLAGS OutFlags = D3D12_DESCRIPTOR_RANGE_FLAG_NONE;
		if ((inFlags & DescriptorRangeFlags::DRF_DescriptorsVolatile) != DescriptorRangeFlags::DRF_None) OutFlags |= D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE;
		if ((inFlags & DescriptorRangeFlags::DRF_DataVolatile) != DescriptorRangeFlags::DRF_None) OutFlags |= D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE;
		if ((inFlags & DescriptorRangeFlags::DRF_DataStaticWhileSetAtExecute) != DescriptorRangeFlags::DRF_None) OutFlags |= D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE;
		if ((inFlags & DescriptorRangeFlags::DRF_DataStatic) != DescriptorRangeFlags::DRF_None) OutFlags |= D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC;
		return OutFlags;
	}

	static inline D3D12_ROOT_SIGNATURE_FLAGS ConvertRootSignatureFlags(RootSignatureFlags inFlags)
	{
		return static_cast<D3D12_ROOT_SIGNATURE_FLAGS>(inFlags);
	}

	static inline D3D12_FILTER ConvertSamplerFilter(SamplerFilter inFilter)
	{
		switch (inFilter)
		{
			case SamplerFilter::SF_MinMagMipPoint: return D3D12_FILTER_MIN_MAG_MIP_POINT;
			case SamplerFilter::SF_MinMagPointMipLinear: return D3D12_FILTER_MIN_MAG_POINT_MIP_LINEAR;
			case SamplerFilter::SF_MinPointMagLinearMipPoint: return D3D12_FILTER_MIN_POINT_MAG_LINEAR_MIP_POINT;
			case SamplerFilter::SF_MinPointMagMipLinear: return D3D12_FILTER_MIN_POINT_MAG_MIP_LINEAR;
			case SamplerFilter::SF_MinLinearMagMipPoint: return D3D12_FILTER_MIN_LINEAR_MAG_MIP_POINT;
			case SamplerFilter::SF_MinLinearMagPointMipLinear: return D3D12_FILTER_MIN_LINEAR_MAG_POINT_MIP_LINEAR;
			case SamplerFilter::SF_MinMagLinearMipPoint: return D3D12_FILTER_MIN_MAG_LINEAR_MIP_POINT;
			case SamplerFilter::SF_MinMagMipLinear: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
			case SamplerFilter::SF_Anisotropic: return D3D12_FILTER_ANISOTROPIC;
			case SamplerFilter::SF_ComparisonMinMagMipLinear: return D3D12_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
			default: return D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		}
	}

	static inline D3D12_TEXTURE_ADDRESS_MODE ConvertSamplerAddressMode(SamplerAddressMode inMode)
	{
		switch (inMode)
		{
			case SamplerAddressMode::SAM_Wrap: return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			case SamplerAddressMode::SAM_Mirror: return D3D12_TEXTURE_ADDRESS_MODE_MIRROR;
			case SamplerAddressMode::SAM_Clamp: return D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			case SamplerAddressMode::SAM_Border: return D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			case SamplerAddressMode::SAM_MirrorOnce: return D3D12_TEXTURE_ADDRESS_MODE_MIRROR_ONCE;
			default: return D3D12_TEXTURE_ADDRESS_MODE_WRAP;
		}
	}

	static inline D3D12_STATIC_BORDER_COLOR ConvertSamplerBorderColor(SamplerBorderColor inColor)
	{
		switch (inColor)
		{
			case SamplerBorderColor::SBC_TransparentBlack: return D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
			case SamplerBorderColor::SBC_OpaqueBlack: return D3D12_STATIC_BORDER_COLOR_OPAQUE_BLACK;
			case SamplerBorderColor::SBC_OpaqueWhite: return D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE;
			default: return D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE;
		}
	}

	static inline CD3DX12_STATIC_SAMPLER_DESC ConvertStaticSampler(const StaticSamplerDesc& inSampler)
	{
		return CD3DX12_STATIC_SAMPLER_DESC(
			inSampler.ShaderRegister,
			ConvertSamplerFilter(inSampler.Filter),
			ConvertSamplerAddressMode(inSampler.AddressU),
			ConvertSamplerAddressMode(inSampler.AddressV),
			ConvertSamplerAddressMode(inSampler.AddressW),
			inSampler.MipLODBias,
			inSampler.MaxAnisotropy,
			ConvertCompareFunction(inSampler.CompareFunc),
			ConvertSamplerBorderColor(inSampler.BorderColor),
			inSampler.MinLOD,
			inSampler.MaxLOD,
			ConvertShaderVisibility(inSampler.Visibility),
			inSampler.RegisterSpace);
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
		D3D12_BLEND_DESC Res = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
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
		Res.FillMode = inDesc.Fill == FillMode::FM_Wireframe ? D3D12_FILL_MODE_WIREFRAME : D3D12_FILL_MODE_SOLID;
		switch (inDesc.Cull)
		{
			case CullMode::CM_None: Res.CullMode = D3D12_CULL_MODE_NONE; break;
			case CullMode::CM_Front: Res.CullMode = D3D12_CULL_MODE_FRONT; break;
			default: Res.CullMode = D3D12_CULL_MODE_BACK; break;
		}
		Res.FrontCounterClockwise = inDesc.FrontCounterClockwise;
		Res.DepthBias = inDesc.DepthBias;
		Res.DepthClipEnable = inDesc.DepthClipEnable;
		Res.MultisampleEnable = inDesc.MultisampleEnable;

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

