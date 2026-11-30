#pragma once
#include <cstdint>
#include <string>
#include "RHIResource.h"
#include <vector>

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
	, PT_TriangleFan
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
};

enum class RootParamType : uint8_t 
{ 
	RPT_RootCBV
	, RPT_RootSRV
	, RPT_RootUAV
	, RPT_RootConstants
	, RPT_DescriptorTable 
};

struct VertexAttributeDesc
{
	char* SemanticName;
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
	StencilOp StencilFailOp;
	StencilOp StencilDepthFailOp;
	StencilOp StencilPassOp;
	ComparisonFunc StencilFunc;
};

struct DepthStencilDesc
{
	bool DepthEnable = true;
	bool DepthWriteEnable = true;
	ComparisonFunc DepthFunc = ComparisonFunc::CF_Less;
	bool StencilEnable = false;
	uint8_t StencilReadMask;
	uint8_t StencilWriteMask;
	StencilOpDesc FrontFace;
	StencilOpDesc BackFace;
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

struct RootParameterDesc
{
	RootParamType Type = RootParamType::RPT_RootCBV;
	uint32_t ShaderRegister = 0;
	uint32_t RegisterSpace = 0;
	uint32_t Num32BitValues = 0; // used for RootConstants
	ShaderVisibility Visibility = ShaderVisibility::SV_All;
};

struct RHIRootSignatureDesc
{
	std::vector<RootParameterDesc> Parameters;
	bool AllowInputAssemblerInputLayout = true;
};

class RHIRootSignature
{
public:
	virtual ~RHIRootSignature() = default;
protected:
	RHIRootSignature() = default;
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
};

class RHIPipelineState
{
public:
	virtual ~RHIPipelineState() = default;
protected:
	RHIPipelineState() = default;
};