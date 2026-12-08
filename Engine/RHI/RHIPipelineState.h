#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "RHIResource.h"
#include "../Misc/EnumHelpers.h"
#include "../Misc/Hash.h"

enum class FillMode : uint8_t 
{ 
	FM_Solid
	, FM_Wireframe 
};

enum class CullMode : uint8_t 
{ 
	CM_None
	, CM_Front
	, CM_Back
};

enum class StencilOp : uint8_t
{
	SO_Keep
	, SO_Zero
	, SO_Replace
	, SO_Incr_Sat
	, SO_Decr_Sat
	, SO_Invert
	, SO_Incr
	, SO_Decr
};

enum class ComparisonFunc : uint8_t 
{ 
	CF_None
	, CF_Never
	, CF_Less
	, CF_Equal
	, CF_LessEqual
	, CF_Greater
	, CF_NotEqual
	, CF_GreaterEqual
	, CF_Always 
};

enum class PrimitiveTopologyType : uint8_t 
{ 
	PTT_Undefined
	, PTT_Point
	, PTT_Line
	, PTT_Triangle
	, PTT_Patch
};

enum class PrimitiveTopology : uint8_t 
{ 
	PT_Undefined
	, PT_PointList
	, PT_LineList
	, PT_LineStrip
	, PT_TriangleList
	, PT_TriangleStrip
	, PT_LineList_Adj
	, PT_LineStrip_Adj
	, PT_TriangleList_Adj
	, PT_TriangleStrip_Adj
};

enum class InputClassification : uint8_t 
{ 
	IC_PerVertex
	, IC_PerInstance
};

enum class BlendFactor : uint8_t 
{ 
	BF_Zero
	, BF_One
	, BF_SrcAlpha
	, BF_InvSrcAlpha
	, BF_DestAlpha
	, BF_InvDestAlpha 
};
enum class BlendOp : uint8_t 
{ 
	BOP_Add
	, BOP_Subtract
	, BOP_RevSubtract
	, BOP_Min
	, BOP_Max 
};

enum class ShaderVisibility : uint8_t 
{ 
	SV_All
	, SV_Vertex
	, SV_Hull
	, SV_Domain
	, SV_Geometry
	, SV_Pixel 
	, SV_Amplification
	, SV_Mesh
};

enum class RootParamType : uint8_t 
{ 
	RPT_CBV
	, RPT_SRV
	, RPT_UAV
	, RPT_Constants
	, RPT_DescriptorTable 
};

enum class DescriptorRangeType : uint8_t
{
	DRT_SRV
	, DRT_UAV
	, DRT_CBV
	, DRT_Sampler
};

enum class DescriptorRangeFlags : uint8_t
{
	DRF_None = 0,
	DRF_DescriptorsVolatile = 1 << 0,
	DRF_DataVolatile = 1 << 1,
	DRF_DataStaticWhileSetAtExecute = 1 << 2,
	DRF_DataStatic = 1 << 3
};

enum class SamplerFilter : uint8_t
{
	SF_MinMagMipPoint,
	SF_MinMagPointMipLinear,
	SF_MinPointMagLinearMipPoint,
	SF_MinPointMagMipLinear,
	SF_MinLinearMagMipPoint,
	SF_MinLinearMagPointMipLinear,
	SF_MinMagLinearMipPoint,
	SF_MinMagMipLinear,
	SF_Anisotropic,
	SF_ComparisonMinMagMipLinear
};

enum class SamplerAddressMode : uint8_t
{
	SAM_Wrap,
	SAM_Mirror,
	SAM_Clamp,
	SAM_Border,
	SAM_MirrorOnce
};

enum class SamplerBorderColor : uint8_t
{
	SBC_TransparentBlack,
	SBC_OpaqueBlack,
	SBC_OpaqueWhite
};

enum class RootSignatureFlags : uint16_t
{
	RSF_None = 0,
	RSF_AllowInputAssemblerInputLayout = 0x1,
	RSF_DenyVertexShader = 0x2,
	RSF_DenyHullShader = 0x4,
	RSF_DenyDomainShader = 0x8,
	RSF_DenyGeometryShader = 0x10,
	RSF_DenyPixelShader = 0x20,
	RSF_AllowStreamOutput = 0x40,
	RSF_Local = 0x80,
	RSF_DenyAmplificationShader = 0x100,
	RSF_DenyMeshShader = 0x200,
	RSF_ResourceHeapDirectlyIndexed = 0x400,
	RSF_SamplerHeapDirectlyIndexed = 0x800
};


struct VertexAttributeDesc
{
	std::string SemanticName;
	uint32_t SemanticIndex = 0;
	ResourceFormat Format = ResourceFormat::RF_Unknown;
	uint32_t InputSlot = 0;
	uint32_t AlignedByteOffset = ~0u; // maps to D3D12_APPEND_ALIGNED_ELEMENT
	InputClassification Classification = InputClassification::IC_PerVertex;
	uint32_t InstanceDataStepRate = 0;
};

struct RasterizerDesc
{
	FillMode Fill = FillMode::FM_Solid;
	CullMode Cull = CullMode::CM_Back;
	bool FrontCounterClockwise = false;
	int32_t DepthBias = 0;
	bool DepthClipEnable = true;
	bool MultisampleEnable = false;
};

struct StencilOpDesc
{
	StencilOp StencilFailOp = StencilOp::SO_Keep;
	StencilOp StencilDepthFailOp = StencilOp::SO_Keep;
	StencilOp StencilPassOp = StencilOp::SO_Keep;
	ComparisonFunc StencilFunc = ComparisonFunc::CF_Always;
};

struct DepthStencilDesc
{
	bool DepthEnable = true;
	bool DepthWriteEnable = true;
	ComparisonFunc DepthFunc = ComparisonFunc::CF_Less;
	bool StencilEnable = false;
	uint8_t StencilReadMask = 0xFF;
	uint8_t StencilWriteMask = 0xFF;
	StencilOpDesc FrontFace{};
	StencilOpDesc BackFace{};
};

struct RenderTargetBlendDesc
{
	bool BlendEnable = false;
	BlendFactor SrcBlend = BlendFactor::BF_One;
	BlendFactor DestBlend = BlendFactor::BF_Zero;
	BlendOp ColorOp = BlendOp::BOP_Add;
	BlendFactor SrcBlendAlpha = BlendFactor::BF_One;
	BlendFactor DestBlendAlpha = BlendFactor::BF_Zero;
	BlendOp AlphaOp = BlendOp::BOP_Add;
	uint8_t WriteMask = 0x0F; // D3D12_COLOR_WRITE_ENABLE_ALL
};

struct BlendDesc
{
	bool AlphaToCoverageEnable = false;
	bool IndependentBlendEnable = false;
	RenderTargetBlendDesc RenderTargets[8]{};
};

struct DescriptorRangeDesc
{
	DescriptorRangeType Type = DescriptorRangeType::DRT_SRV;
	uint32_t NumDescriptors = 1;
	uint32_t BaseShaderRegister = 0;
	uint32_t RegisterSpace = 0;
	uint32_t OffsetInDescriptorsFromTableStart = ~0u; // append automatically
	DescriptorRangeFlags Flags = DescriptorRangeFlags::DRF_None;
};

struct RootParameterDesc
{
	RootParamType Type = RootParamType::RPT_CBV;
	uint32_t ShaderRegister = 0;
	uint32_t RegisterSpace = 0;
	uint32_t Num32BitValues = 0;
	ShaderVisibility Visibility = ShaderVisibility::SV_All;
	std::vector<DescriptorRangeDesc> Ranges;

	static inline RootParameterDesc CBV(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		return RootParameterDesc{ RootParamType::RPT_CBV, inRegister, inSpace, 0, inVisibility, {} };
	}

	static inline RootParameterDesc SRV(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		return RootParameterDesc{ RootParamType::RPT_SRV, inRegister, inSpace, 0, inVisibility, {} };
	}

	static inline RootParameterDesc UAV(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		return RootParameterDesc{ RootParamType::RPT_UAV, inRegister, inSpace, 0, inVisibility, {} };
	}

	static inline RootParameterDesc Constants(uint32_t inNum32BitValues, uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		return RootParameterDesc{ RootParamType::RPT_Constants, inRegister, inSpace, inNum32BitValues, inVisibility, {} };
	}

	static inline RootParameterDesc DescriptorTable(std::vector<DescriptorRangeDesc> inRanges, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		return RootParameterDesc{ RootParamType::RPT_DescriptorTable, 0, 0, 0, inVisibility, std::move(inRanges) };
	}

	static inline RootParameterDesc DescriptorTable(
		DescriptorRangeType inType,
		uint32_t inBaseRegister,
		uint32_t inNumDescriptors = 1,
		uint32_t inSpace = 0,
		ShaderVisibility inVisibility = ShaderVisibility::SV_All,
		DescriptorRangeFlags inFlags = DescriptorRangeFlags::DRF_None)
	{
		return DescriptorTable({ DescriptorRangeDesc{ inType, inNumDescriptors, inBaseRegister, inSpace, ~0u, inFlags } }, inVisibility);
	}
};

struct StaticSamplerDesc
{
	uint32_t ShaderRegister = 0;
	uint32_t RegisterSpace = 0;
	ShaderVisibility Visibility = ShaderVisibility::SV_Pixel;
	SamplerFilter Filter = SamplerFilter::SF_MinMagMipLinear;
	SamplerAddressMode AddressU = SamplerAddressMode::SAM_Wrap;
	SamplerAddressMode AddressV = SamplerAddressMode::SAM_Wrap;
	SamplerAddressMode AddressW = SamplerAddressMode::SAM_Wrap;
	float MipLODBias = 0.0f;
	uint32_t MaxAnisotropy = 16;
	ComparisonFunc CompareFunc = ComparisonFunc::CF_LessEqual;
	SamplerBorderColor BorderColor = SamplerBorderColor::SBC_OpaqueWhite;
	float MinLOD = 0.0f;
	float MaxLOD = 3.402823466e+38F;

	static inline StaticSamplerDesc LinearWrap(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_Pixel)
	{
		return StaticSamplerDesc{ inRegister, inSpace, inVisibility, SamplerFilter::SF_MinMagMipLinear, SamplerAddressMode::SAM_Wrap, SamplerAddressMode::SAM_Wrap, SamplerAddressMode::SAM_Wrap };
	}

	static inline StaticSamplerDesc LinearClamp(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_Pixel)
	{
		return StaticSamplerDesc{ inRegister, inSpace, inVisibility, SamplerFilter::SF_MinMagMipLinear, SamplerAddressMode::SAM_Clamp, SamplerAddressMode::SAM_Clamp, SamplerAddressMode::SAM_Clamp };
	}

	static inline StaticSamplerDesc PointClamp(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_Pixel)
	{
		return StaticSamplerDesc{ inRegister, inSpace, inVisibility, SamplerFilter::SF_MinMagMipPoint, SamplerAddressMode::SAM_Clamp, SamplerAddressMode::SAM_Clamp, SamplerAddressMode::SAM_Clamp };
	}

	static inline StaticSamplerDesc PointWrap(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_Pixel)
	{
		return StaticSamplerDesc{ inRegister, inSpace, inVisibility, SamplerFilter::SF_MinMagMipPoint, SamplerAddressMode::SAM_Wrap, SamplerAddressMode::SAM_Wrap, SamplerAddressMode::SAM_Wrap };
	}

	static inline StaticSamplerDesc AnisotropicWrap(uint32_t inRegister, uint32_t inMaxAnisotropy = 16, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_Pixel)
	{
		StaticSamplerDesc Desc{ inRegister, inSpace, inVisibility, SamplerFilter::SF_Anisotropic, SamplerAddressMode::SAM_Wrap, SamplerAddressMode::SAM_Wrap, SamplerAddressMode::SAM_Wrap };
		Desc.MaxAnisotropy = inMaxAnisotropy;
		return Desc;
	}
};

struct RHIRootSignatureDesc
{
	std::vector<RootParameterDesc> Parameters;
	std::vector<StaticSamplerDesc> StaticSamplers;
	RootSignatureFlags Flags = RootSignatureFlags::RSF_AllowInputAssemblerInputLayout;

	void AddCBV(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		Parameters.push_back(RootParameterDesc::CBV(inRegister, inSpace, inVisibility));
	}

	void AddSRV(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		Parameters.push_back(RootParameterDesc::SRV(inRegister, inSpace, inVisibility));
	}

	void AddUAV(uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		Parameters.push_back(RootParameterDesc::UAV(inRegister, inSpace, inVisibility));
	}

	void AddConstants(uint32_t inNum32BitValues, uint32_t inRegister, uint32_t inSpace = 0, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		Parameters.push_back(RootParameterDesc::Constants(inNum32BitValues, inRegister, inSpace, inVisibility));
	}

	void AddDescriptorTable(std::vector<DescriptorRangeDesc> inRanges, ShaderVisibility inVisibility = ShaderVisibility::SV_All)
	{
		Parameters.push_back(RootParameterDesc::DescriptorTable(std::move(inRanges), inVisibility));
	}

	void AddDescriptorTable(
		DescriptorRangeType inType,
		uint32_t inBaseRegister,
		uint32_t inNumDescriptors = 1,
		uint32_t inSpace = 0,
		ShaderVisibility inVisibility = ShaderVisibility::SV_All,
		DescriptorRangeFlags inFlags = DescriptorRangeFlags::DRF_None)
	{
		Parameters.push_back(RootParameterDesc::DescriptorTable(inType, inBaseRegister, inNumDescriptors, inSpace, inVisibility, inFlags));
	}

	void AddStaticSampler(const StaticSamplerDesc& inSampler)
	{
		StaticSamplers.push_back(inSampler);
	}

	uint64_t GetHash() const
	{
		uint64_t Hash = 0;
		Hash::Combine(Hash, Flags);
		for (const RootParameterDesc& Param : Parameters)
		{
			Hash::Combine(Hash, Param.Type);
			Hash::Combine(Hash, Param.Visibility);
			Hash::Combine(Hash, Param.ShaderRegister);
			Hash::Combine(Hash, Param.RegisterSpace);
			Hash::Combine(Hash, Param.Num32BitValues);
			Hash::Combine(Hash, Param.Ranges.size());

			for (const DescriptorRangeDesc& Range : Param.Ranges)
			{
				Hash::Combine(Hash, Range.Type);
				Hash::Combine(Hash, Range.Flags);
				Hash::Combine(Hash, Range.NumDescriptors);
				Hash::Combine(Hash, Range.BaseShaderRegister);
				Hash::Combine(Hash, Range.RegisterSpace);
				Hash::Combine(Hash, Range.OffsetInDescriptorsFromTableStart);
			}
		}
		for (const StaticSamplerDesc& Sampler : StaticSamplers)
		{
			Hash::Combine(Hash, Sampler.ShaderRegister);
			Hash::Combine(Hash, Sampler.RegisterSpace);
			Hash::Combine(Hash, Sampler.MaxAnisotropy);
			Hash::Combine(Hash, Sampler.MipLODBias);
			Hash::Combine(Hash, Sampler.MinLOD);
			Hash::Combine(Hash, Sampler.MaxLOD);
			Hash::Combine(Hash, Sampler.Visibility);
			Hash::Combine(Hash, Sampler.Filter);
			Hash::Combine(Hash, Sampler.AddressU);
			Hash::Combine(Hash, Sampler.AddressV);
			Hash::Combine(Hash, Sampler.AddressW);
			Hash::Combine(Hash, Sampler.CompareFunc);
			Hash::Combine(Hash, Sampler.BorderColor);
		}

		return Hash;
	}
};

class RHIRootSignature
{
public:
	virtual ~RHIRootSignature() = default;
	const RHIRootSignatureDesc& GetDesc() const { return Desc; }

protected:
	explicit RHIRootSignature(const RHIRootSignatureDesc& inDesc) : Desc(inDesc) {}

private:
	RHIRootSignatureDesc Desc;
};

struct RHIGraphicsPipelineStateDesc
{
	RHIRootSignature* RootSignature = nullptr;

	RHIShader* VertexShader = nullptr;
	RHIShader* PixelShader = nullptr;
	RHIShader* GeometryShader = nullptr;
	RHIShader* HullShader = nullptr;
	RHIShader* DomainShader = nullptr;

	std::vector<VertexAttributeDesc> InputLayout;

	RasterizerDesc Rasterizer{};
	DepthStencilDesc DepthStencil{};
	BlendDesc Blend{};

	PrimitiveTopologyType TopologyType = PrimitiveTopologyType::PTT_Triangle;
	uint8_t NumRenderTargets = 1;
	ResourceFormat RenderTargetFormats[8] = { ResourceFormat::RF_B8G8R8A8_UNORM }; // matches DX12RHI backbuffer
	ResourceFormat DepthStencilFormat = ResourceFormat::RF_D24_UNORM_S8_UINT;     // matches DX12RHI DSV
	SampleInfo SampleDesc{ 1, 0 };
	uint32_t SampleMask = 0xFFFFFFFF;

	uint64_t GetHash() const
	{
		uint64_t Hash = 0;
		Hash::Combine(Hash, RootSignature);
		Hash::Combine(Hash, VertexShader);
		Hash::Combine(Hash, PixelShader);
		Hash::Combine(Hash, GeometryShader);
		Hash::Combine(Hash, HullShader);
		Hash::Combine(Hash, DomainShader);
		Hash::Combine(Hash, TopologyType);
		Hash::Combine(Hash, NumRenderTargets);
		Hash::Combine(Hash, DepthStencilFormat);
		Hash::Combine(Hash, Rasterizer.Fill);
		Hash::Combine(Hash, Rasterizer.Cull);
		Hash::Combine(Hash, Rasterizer.FrontCounterClockwise);
		Hash::Combine(Hash, Rasterizer.DepthClipEnable);
		Hash::Combine(Hash, Rasterizer.MultisampleEnable);
		Hash::Combine(Hash, Rasterizer.DepthBias);
		Hash::Combine(Hash, DepthStencil.DepthEnable);
		Hash::Combine(Hash, DepthStencil.DepthWriteEnable);
		Hash::Combine(Hash, DepthStencil.DepthFunc);
		Hash::Combine(Hash, DepthStencil.StencilEnable);
		Hash::Combine(Hash, DepthStencil.StencilReadMask);
		Hash::Combine(Hash, DepthStencil.StencilWriteMask);
		Hash::Combine(Hash, Blend.AlphaToCoverageEnable);
		Hash::Combine(Hash, Blend.IndependentBlendEnable);
		Hash::Combine(Hash, DepthStencil.FrontFace);
		Hash::Combine(Hash, DepthStencil.BackFace);
		Hash::Combine(Hash, SampleDesc);
		Hash::Combine(Hash, SampleMask);

		if (NumRenderTargets > 0)
		{
			Hash = Hash::xxh64(RenderTargetFormats, NumRenderTargets * sizeof(ResourceFormat), Hash);
			Hash = Hash::xxh64(Blend.RenderTargets, NumRenderTargets * sizeof(RenderTargetBlendDesc), Hash);
		}
		for (const VertexAttributeDesc& Attr : InputLayout)
		{
			if (!Attr.SemanticName.empty())
			{
				Hash = Hash::xxh64(Attr.SemanticName.c_str(), Attr.SemanticName.size(), Hash);
			}

			Hash::Combine(Hash, Attr.SemanticIndex);
			Hash::Combine(Hash, Attr.Format);
			Hash::Combine(Hash, Attr.Classification);
			Hash::Combine(Hash, Attr.InputSlot);
			Hash::Combine(Hash, Attr.AlignedByteOffset);
			Hash::Combine(Hash, Attr.InstanceDataStepRate);
		}
		return Hash;
	}
};

class RHIPipelineState
{
public:
	virtual ~RHIPipelineState() = default;
	const RHIGraphicsPipelineStateDesc& GetDesc() const { return Desc; }

protected:
	RHIPipelineState(const RHIGraphicsPipelineStateDesc& inDesc) : Desc(inDesc) {}

private:
	RHIGraphicsPipelineStateDesc Desc;
};