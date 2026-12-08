#include "DX12RHI.h"
#include <DirectXColors.h>
#include <D3DCompiler.h>
#include <format>
#include "../../App/Viewport.h"
#include "../../App/WindowInterface.h"
#include "DX12Resource.h"
#include "DX12Helpers.h"
#include "../RHIResource.h"
#include "../../Renderer/RenderResource.h"
#include "DX12Shader.h"
#include "DX12PipelineState.h"

#pragma comment (lib, "d3dcompiler.lib")
#pragma comment (lib, "D3D12.lib")
#pragma comment (lib, "dxgi.lib")
#pragma comment (lib, "dxguid.lib")

DX12RHI::DX12RHI(const Viewport& inViewport, const std::unique_ptr<WindowInterface>& inWindow)
{
    UINT dxgiFactoryFlags = 0;
    //Enable debug layer if needed
#if defined(DEBUG) || defined(_DEBUG)
    {
        ComPtr<ID3D12Debug> DebugController;
        ThrowIfFailed(D3D12GetDebugInterface(IID_PPV_ARGS(&DebugController)));
        DebugController->EnableDebugLayer();

        dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
    }
#endif

    ThrowIfFailed(CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(DxgiFactory.ReleaseAndGetAddressOf())));

    //Create Device, nullptr adapter since we use the first/default one
    ThrowIfFailed(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_2, IID_PPV_ARGS(D3dDevice.ReleaseAndGetAddressOf())));

    //Create Fence used to sync CPU and GPU
    ThrowIfFailed(D3dDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(RenderFrameFence.ReleaseAndGetAddressOf())));

    ResourceDescriptorHeap.Initialize(D3dDevice.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 10000, true);

    //Store Hardware decriptor sizes for each types
    RtvDescriptorSize = D3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    DsvDescriptorSize = D3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
    CbvSrvDescriptorSize = D3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    DXGI_FORMAT backBufferFormat = DXGI_FORMAT_B8G8R8A8_UNORM;

    //Check for 4x MSAA
    if (MsaaEnabled)
    {
        D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS msQuality;
        msQuality.Format = backBufferFormat;
        msQuality.SampleCount = 4;
        msQuality.Flags = D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE;
        msQuality.NumQualityLevels = 0;
        ThrowIfFailed(D3dDevice->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &msQuality, sizeof(msQuality)));
        Msaa4xQuality = msQuality.NumQualityLevels;
    }

    //Create Command Queue
    D3D12_COMMAND_QUEUE_DESC queueDesc;
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    queueDesc.NodeMask = 0;
    queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    ThrowIfFailed(D3dDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(D3dCmdQueue.ReleaseAndGetAddressOf())));

    //Create command list allocator/storage
    ThrowIfFailed(D3dDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(D3dCmdAlloc.ReleaseAndGetAddressOf())));

    //Create command list
    ThrowIfFailed(D3dDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3dCmdAlloc.Get(), nullptr, IID_PPV_ARGS(D3dCmdList.ReleaseAndGetAddressOf())));
    D3dCmdList->Close();

    //Creater SwapChain and BackBuffer
    DxgiSwapChain.Reset();

    DXGI_SWAP_CHAIN_DESC swapChainDesc;
    swapChainDesc.BufferCount = 2;
    swapChainDesc.BufferDesc.Width = inViewport.Width;
    swapChainDesc.BufferDesc.Height = inViewport.Height;
    swapChainDesc.BufferDesc.RefreshRate.Numerator = 60;
    swapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
    swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
    swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
    swapChainDesc.BufferDesc.Format = backBufferFormat;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.Windowed = true;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.SampleDesc.Quality = 0;
    swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    swapChainDesc.OutputWindow = (HWND)inWindow->GetHandle();
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    ThrowIfFailed(DxgiFactory->CreateSwapChain(D3dCmdQueue.Get(), &swapChainDesc, &DxgiSwapChain));

    //Create descriptors
    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc;
    rtvHeapDesc.NodeMask = 0;
    rtvHeapDesc.NumDescriptors = 2;
    rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    ThrowIfFailed(D3dDevice->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(RtvHeapDescriptor.ReleaseAndGetAddressOf())));

    D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc;
    dsvHeapDesc.NodeMask = 0;
    dsvHeapDesc.NumDescriptors = 1;
    dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    ThrowIfFailed(D3dDevice->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(DsvHeapDescriptor.ReleaseAndGetAddressOf())));

    //Create render targets view for back buffer
    for (UINT idx = 0; idx < 2; ++idx)
    {
        ThrowIfFailed(DxgiSwapChain->GetBuffer(idx, IID_PPV_ARGS(BackBuffers[idx].GetAddressOf())));

        D3dDevice->CreateRenderTargetView(BackBuffers[idx].Get(), nullptr, GetBackBufferHandle(idx));
    }

    //Create Depth/Stencil texture
    D3D12_RESOURCE_DESC dsResourceDesc;
    dsResourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    dsResourceDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dsResourceDesc.MipLevels = 1;
    dsResourceDesc.Alignment = 0;
    dsResourceDesc.DepthOrArraySize = 1;
    dsResourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    dsResourceDesc.Width = inViewport.Width;
    dsResourceDesc.Height = inViewport.Height;
    dsResourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    dsResourceDesc.SampleDesc.Count = MsaaEnabled ? 4 : 1;
    dsResourceDesc.SampleDesc.Quality = MsaaEnabled ? Msaa4xQuality - 1 : 0;

    D3D12_CLEAR_VALUE dsClearvalue;
    dsClearvalue.Format = dsResourceDesc.Format;
    dsClearvalue.DepthStencil.Depth = 1.f;
    dsClearvalue.DepthStencil.Stencil = 0;

    D3D12_HEAP_PROPERTIES dsHeapProps;
    dsHeapProps.Type = D3D12_HEAP_TYPE_DEFAULT;
    dsHeapProps.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    dsHeapProps.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    dsHeapProps.CreationNodeMask = 0;
    dsHeapProps.VisibleNodeMask = 0;

    ThrowIfFailed(
        D3dDevice->CreateCommittedResource(
            &dsHeapProps
            , D3D12_HEAP_FLAG_NONE
            , &dsResourceDesc
            , D3D12_RESOURCE_STATE_DEPTH_WRITE
            , &dsClearvalue
            , IID_PPV_ARGS(DepthStencilResource.ReleaseAndGetAddressOf())));

    D3dDevice->CreateDepthStencilView(DepthStencilResource.Get(), nullptr, GetDepthStencilHandle());

    //Set Viewport
    D3dViewport.TopLeftX = 0.f;//static_cast<float>(inViewport.Left);
    D3dViewport.TopLeftY = 0.f;//static_cast<float>(inViewport.Top);
    D3dViewport.Width = static_cast<float>(inViewport.Width);
    D3dViewport.Height = static_cast<float>(inViewport.Height);
    D3dViewport.MinDepth = inViewport.MinDepth;
    D3dViewport.MaxDepth = inViewport.MaxDepth;

    //Set ScissorRect
    D3dScissorRect.left = 0;
    D3dScissorRect.top = 0;
    D3dScissorRect.right = static_cast<long>(inViewport.Width);
    D3dScissorRect.bottom = static_cast<long>(inViewport.Height);
}

DX12RHI::~DX12RHI()
{
    FlushCommandQueue();

    D3dCmdList = nullptr;
    D3dCmdAlloc = nullptr;
    D3dCmdQueue = nullptr;
    RenderFrameFence = nullptr;

    DsvHeapDescriptor = nullptr;
    RtvHeapDescriptor = nullptr;

    DepthStencilResource = nullptr;
    for (UINT Idx = 0; Idx < 2; ++Idx)
    {
        BackBuffers[Idx] = nullptr;
    }

    DxgiSwapChain = nullptr;
    D3dDevice = nullptr;
    DxgiFactory = nullptr;
}



void DX12RHI::CompileShader(ShaderInterface* inShader) const
{
	DX12Shader* Dx12Shader = new DX12Shader();

    UINT compileFlags = 0;
#if defined(DEBUG) || defined(_DEBUG)
    compileFlags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

    std::string target = std::format("{}_5_1", DX12Shader::TypeToShortTypeName(inShader->GetShaderType()));

    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
    HRESULT hr = D3DCompileFromFile(inShader->GetShaderFilePath().c_str(), nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, inShader->GetShaderEntry().c_str(), target.c_str(), compileFlags, 0, Dx12Shader->ReleaseAndGetAddress(), errorBlob.GetAddressOf());

    if (errorBlob)
    {
        OutputDebugStringA((char*)errorBlob->GetBufferPointer());
    }

    ThrowIfFailed(hr);

	inShader->SetShaderRHI(Dx12Shader);
}



RenderResource* DX12RHI::CreateConstantBuffer(uint32_t inStride, ResourceLifetime inLifetime)
{
    RHIResourceDesc ConstantBufferDesc = RHIResourceDesc::Buffer(1, inStride, ResourceFlag::RFLG_Upload, ResourceState::RS_GenericRead, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
    DX12Resource* NewRHIResource = InternalCreateCommittedResource(ConstantBufferDesc);
	DX12ConstantBufferResourceView* ResourceView = new DX12ConstantBufferResourceView();

    //ResourceDescriptorHeap.Allocate(ResourceView->CPUHandle, ResourceView->GPUHandle);
    //
    //D3D12_CONSTANT_BUFFER_VIEW_DESC cbvDesc;
    //cbvDesc.BufferLocation = NewRHIResource->GetGPUVirtualAddress();
    //cbvDesc.SizeInBytes = MathHelpers::RoundUpTo(inStride, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
    //D3dDevice->CreateConstantBufferView(&cbvDesc, ResourceView->CPUHandle);

    RenderResourceWithSRV* NewRenderResource = new RenderResourceWithSRV(ConstantBufferDesc, NewRHIResource, ResourceView);
    if (inLifetime == ResourceLifetime::RL_Frame)
    {
        FrameResources.push_back(NewRenderResource);
    }
    return NewRenderResource;
}

RenderResource* DX12RHI::CreateVertexBuffer(uint32_t inCount, uint32_t inStride)
{
    RHIResourceDesc BufferDesc = RHIResourceDesc::Buffer(inCount, inStride);
    return CreateCommittedResource(BufferDesc, ResourceLifetime::RL_External);
}

RenderResource* DX12RHI::CreateVertexBuffer(uint32_t inCount, uint32_t inStride, void* inInitialData)
{
    RHIResourceDesc BufferDesc = RHIResourceDesc::Buffer(inCount, inStride);
    return CreateCommittedResource(BufferDesc, inInitialData, ResourceLifetime::RL_External);
}

RenderResource* DX12RHI::CreateVertexBuffer(uint32_t inCount, uint32_t inStride, RenderResource* inUploadResource, void* inInitialData)
{
    RHIResourceDesc BufferDesc = RHIResourceDesc::Buffer(inCount, inStride);
    return CreateCommittedResource(BufferDesc, inUploadResource, inInitialData, ResourceLifetime::RL_External);
}

RenderResource* DX12RHI::CreateVertexBuffer(uint32_t inCount, uint32_t inStride, RenderResource** outUploadResource, void* inInitialData)
{
    RHIResourceDesc BufferDesc = RHIResourceDesc::Buffer(inCount, inStride);
    return CreateCommittedResource(BufferDesc, outUploadResource, inInitialData, ResourceLifetime::RL_External);
}

RenderResource* DX12RHI::CreateIndexBuffer(uint32_t inCount)
{
    RHIResourceDesc BufferDesc = RHIResourceDesc::Buffer(inCount, sizeof(uint32_t));
    return CreateCommittedResource(BufferDesc, ResourceLifetime::RL_External);
}

RenderResource* DX12RHI::CreateIndexBuffer(uint32_t inCount, void* inInitialData)
{
    RHIResourceDesc BufferDesc = RHIResourceDesc::Buffer(inCount, sizeof(uint32_t));
    return CreateCommittedResource(BufferDesc, inInitialData, ResourceLifetime::RL_External);
}

RenderResource* DX12RHI::CreateIndexBuffer(uint32_t inCount, RenderResource* inUploadResource, void* inInitialData)
{
    RHIResourceDesc BufferDesc = RHIResourceDesc::Buffer(inCount, sizeof(uint32_t));
    return CreateCommittedResource(BufferDesc, inUploadResource, inInitialData, ResourceLifetime::RL_External);
}

RenderResource* DX12RHI::CreateIndexBuffer(uint32_t inCount, RenderResource** outUploadResource, void* inInitialData)
{
    RHIResourceDesc BufferDesc = RHIResourceDesc::Buffer(inCount, sizeof(uint32_t));
    return CreateCommittedResource(BufferDesc, outUploadResource, inInitialData, ResourceLifetime::RL_External);
}

RenderResource* DX12RHI::CreateCommittedResource(const RHIResourceDesc& inResourceDesc, ResourceLifetime inLifetime)
{
    RenderResource* NewRenderResource = new RenderResource(inResourceDesc, InternalCreateCommittedResource(inResourceDesc));
    if (inLifetime == ResourceLifetime::RL_Frame)
    {
        FrameResources.push_back(NewRenderResource);
    }
    return NewRenderResource;
}

RenderResource* DX12RHI::CreateCommittedResource(const RHIResourceDesc& inResourceDesc, void* inInitialData, ResourceLifetime inLifetime)
{
    RHIResourceDesc UploadBufferDesc = RHIResourceDesc::Buffer(inResourceDesc.Width, ResourceFlag::RFLG_Upload, ResourceState::RS_GenericRead);
    RenderResource* UploadResource = CreateCommittedResource(UploadBufferDesc);
    return CreateCommittedResource(inResourceDesc, UploadResource, inInitialData, inLifetime);
}

RenderResource* DX12RHI::CreateCommittedResource(const RHIResourceDesc& inResourceDesc, RenderResource* inUploadResource, void* inInitialData, ResourceLifetime inLifetime)
{
    RenderResource* NewResource = CreateCommittedResource(inResourceDesc, inLifetime);
    InternalUploadToResource(NewResource, inUploadResource, inInitialData);
    return NewResource;
}

RenderResource* DX12RHI::CreateCommittedResource(const RHIResourceDesc& inResourceDesc, RenderResource** outUploadResource, void* inInitialData, ResourceLifetime inLifetime)
{
    RHIResourceDesc UploadBufferDesc = RHIResourceDesc::Buffer(inResourceDesc.Width, ResourceFlag::RFLG_Upload, ResourceState::RS_GenericRead);
    *outUploadResource = CreateCommittedResource(UploadBufferDesc, ResourceLifetime::RL_External);
    return CreateCommittedResource(inResourceDesc, *outUploadResource, inInitialData, inLifetime);
}

DX12Resource* DX12RHI::InternalCreateCommittedResource(const RHIResourceDesc& inResourceDesc) const
{
    D3D12_RESOURCE_DESC Desc = DX12Helpers::ConvertDesc(inResourceDesc);
    D3D12_HEAP_PROPERTIES bufferHeapType = DX12Helpers::ConvertHeapProperties(inResourceDesc.Flags);

    DX12Resource* NewRHIResource = new DX12Resource();

    ThrowIfFailed(
        D3dDevice->CreateCommittedResource(
            &bufferHeapType
            , D3D12_HEAP_FLAG_NONE
            , &Desc
            , DX12Helpers::ConvertResourceState(inResourceDesc.States)
            , nullptr
            , IID_PPV_ARGS(NewRHIResource->GetAddress())
        ));

    return NewRHIResource;
}

void DX12RHI::InternalUploadToResource(RenderResource* inDestResource, RenderResource* inUploadResource, void* inInitialData) const
{
    if (inDestResource && inDestResource->IsValid()
        && inUploadResource && inUploadResource->IsValid()
        && inInitialData)
    {
        D3D12_SUBRESOURCE_DATA subResourceData;
        subResourceData.pData = inInitialData;
        subResourceData.RowPitch = inDestResource->GetDesc().Width;
        subResourceData.SlicePitch = subResourceData.RowPitch;

        std::shared_ptr<DX12Resource> DestResource = inDestResource->GetResource<DX12Resource>();
        std::shared_ptr<DX12Resource> UploadResource = inUploadResource->GetResource<DX12Resource>();

        D3D12_RESOURCE_BARRIER ResourceBarrier = CD3DX12_RESOURCE_BARRIER::Transition(DestResource->Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST);
        D3dCmdList->ResourceBarrier(1, &ResourceBarrier);

        UpdateSubresources<1>(D3dCmdList.Get(), DestResource->Get(), UploadResource->Get(), 0, 0, 1, &subResourceData);

        ResourceBarrier = CD3DX12_RESOURCE_BARRIER::Transition(DestResource->Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_GENERIC_READ);
        D3dCmdList->ResourceBarrier(1, &ResourceBarrier);
    }
}

void DX12RHI::CopyToBuffer(RenderResource* InBuffer, void* inData, uint32_t inIndexOffset, uint32_t inCount, uint32_t inStride)
{
    std::shared_ptr<DX12Resource> DestResource = InBuffer->GetResource<DX12Resource>();

    const uint32_t addressOffset = inIndexOffset * inStride;
    BYTE* ResourceData;
    DestResource->Get()->Map(0, nullptr, (void**)&ResourceData);
    memcpy(&ResourceData[addressOffset], inData, inCount * inStride);
    DestResource->Get()->Unmap(0, nullptr);
}

RHIRootSignature* DX12RHI::CreateRootSignature(const RHIRootSignatureDesc& inDesc) const 
{
    DX12RootSignature* NewRootSignature = new DX12RootSignature(inDesc);

    std::vector<CD3DX12_ROOT_PARAMETER1> RootParams(inDesc.Parameters.size());
    std::vector<std::vector<CD3DX12_DESCRIPTOR_RANGE1>> DescriptorRangesPerParam(inDesc.Parameters.size());

    for (size_t ParamIdx = 0; ParamIdx < inDesc.Parameters.size(); ++ParamIdx)
    {
        const RootParameterDesc& Param = inDesc.Parameters[ParamIdx];
        const D3D12_SHADER_VISIBILITY Visibility = DX12Helpers::ConvertShaderVisibility(Param.Visibility);

        switch (Param.Type)
        {
            case RootParamType::RPT_CBV:
                RootParams[ParamIdx].InitAsConstantBufferView(Param.ShaderRegister, Param.RegisterSpace, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, Visibility);
                break;
            case RootParamType::RPT_SRV:
                RootParams[ParamIdx].InitAsShaderResourceView(Param.ShaderRegister, Param.RegisterSpace, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, Visibility);
                break;
            case RootParamType::RPT_UAV:
                RootParams[ParamIdx].InitAsUnorderedAccessView(Param.ShaderRegister, Param.RegisterSpace, D3D12_ROOT_DESCRIPTOR_FLAG_NONE, Visibility);
                break;
            case RootParamType::RPT_Constants:
                RootParams[ParamIdx].InitAsConstants(Param.Num32BitValues, Param.ShaderRegister, Param.RegisterSpace, Visibility);
                break;
            case RootParamType::RPT_DescriptorTable:
            {
                std::vector<CD3DX12_DESCRIPTOR_RANGE1>& Ranges = DescriptorRangesPerParam[ParamIdx];
                Ranges.reserve(Param.Ranges.size());
                for (const DescriptorRangeDesc& Range : Param.Ranges)
                {
                    Ranges.emplace_back(
                        DX12Helpers::ConvertDescriptorRangeType(Range.Type),
                        Range.NumDescriptors,
                        Range.BaseShaderRegister,
                        Range.RegisterSpace,
                        DX12Helpers::ConvertDescriptorRangeFlags(Range.Flags),
                        Range.OffsetInDescriptorsFromTableStart);
                }
                RootParams[ParamIdx].InitAsDescriptorTable(static_cast<UINT>(Ranges.size()), Ranges.data(), Visibility);
                break;
            }
            default:
                assert(false && "Unsupported RootParamType.");
                break;
        }
    }

    std::vector<CD3DX12_STATIC_SAMPLER_DESC> StaticSamplers;
    StaticSamplers.reserve(inDesc.StaticSamplers.size());
    for (const StaticSamplerDesc& Sampler : inDesc.StaticSamplers)
    {
        StaticSamplers.push_back(DX12Helpers::ConvertStaticSampler(Sampler));
    }

    D3D12_FEATURE_DATA_ROOT_SIGNATURE FeatureData{};
    FeatureData.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_1;
    if (FAILED(D3dDevice->CheckFeatureSupport(D3D12_FEATURE_ROOT_SIGNATURE, &FeatureData, sizeof(FeatureData))))
    {
        FeatureData.HighestVersion = D3D_ROOT_SIGNATURE_VERSION_1_0;
    }

    CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC RootSigDesc;
    RootSigDesc.Init_1_1(
        static_cast<UINT>(RootParams.size()),
        RootParams.empty() ? nullptr : RootParams.data(),
        static_cast<UINT>(StaticSamplers.size()),
        StaticSamplers.empty() ? nullptr : StaticSamplers.data(),
        DX12Helpers::ConvertRootSignatureFlags(inDesc.Flags));

    Microsoft::WRL::ComPtr<ID3DBlob> serializedSigBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorSigBlob;
    HRESULT hr = D3DX12SerializeVersionedRootSignature(&RootSigDesc, FeatureData.HighestVersion, serializedSigBlob.GetAddressOf(), errorSigBlob.GetAddressOf());

    if (errorSigBlob)
    {
        OutputDebugStringA((char*)errorSigBlob->GetBufferPointer());
    }

    ThrowIfFailed(hr);
    ThrowIfFailed(
        D3dDevice->CreateRootSignature(0
            , serializedSigBlob->GetBufferPointer()
            , serializedSigBlob->GetBufferSize()
            , IID_PPV_ARGS(NewRootSignature->ReleaseAndGetAddress()
            )
        ));

    return NewRootSignature;
}

RHIPipelineState* DX12RHI::CreateGraphicsPipelineState(const RHIGraphicsPipelineStateDesc& inDesc) const 
{ 
    DX12PipelineState* NewPSO = new DX12PipelineState(inDesc);

    D3D12_PIPELINE_STATE_FLAGS PSOFlags = D3D12_PIPELINE_STATE_FLAG_NONE;

    std::vector<D3D12_INPUT_ELEMENT_DESC> InputElements;
    InputElements.reserve(inDesc.InputLayout.size());
    for (const VertexAttributeDesc& Attr : inDesc.InputLayout)
    {
        D3D12_INPUT_ELEMENT_DESC Element{};
        Element.SemanticName = Attr.SemanticName.c_str();
        Element.SemanticIndex = Attr.SemanticIndex;
        Element.Format = DX12Helpers::ConvertFormat(Attr.Format);
        Element.InputSlot = Attr.InputSlot;
        Element.AlignedByteOffset = Attr.AlignedByteOffset;
        Element.InputSlotClass = DX12Helpers::ConvertInputClassification(Attr.Classification);
        Element.InstanceDataStepRate = Attr.InstanceDataStepRate;
        InputElements.push_back(Element);
    }

    D3D12_GRAPHICS_PIPELINE_STATE_DESC PSODesc;
    ZeroMemory(&PSODesc, sizeof(PSODesc));

    DX12RootSignature* RootSign = static_cast<DX12RootSignature*>(inDesc.RootSignature);
    assert(RootSign && "Invalid Root Signature.");
    PSODesc.pRootSignature = RootSign->Get();

    PSODesc.VS = DX12Helpers::GetShaderByteCodes(inDesc.VertexShader);
    PSODesc.PS = DX12Helpers::GetShaderByteCodes(inDesc.PixelShader);
    PSODesc.DS = DX12Helpers::GetShaderByteCodes(inDesc.DomainShader);
    PSODesc.HS = DX12Helpers::GetShaderByteCodes(inDesc.HullShader);
    PSODesc.GS = DX12Helpers::GetShaderByteCodes(inDesc.GeometryShader);
    //PSODesc.StreamOutput;

    PSODesc.BlendState = DX12Helpers::ConvertBlendDesc(inDesc.Blend, inDesc.NumRenderTargets);
    PSODesc.SampleMask = inDesc.SampleMask;
    PSODesc.RasterizerState = DX12Helpers::ConvertRasterizerState(inDesc.Rasterizer);
    PSODesc.DepthStencilState = DX12Helpers::ConvertDepthStencilState(inDesc.DepthStencil);
    PSODesc.InputLayout = { InputElements.data(), static_cast<UINT>(InputElements.size()) };
    //PSODesc.IBStripCutValue;
    PSODesc.PrimitiveTopologyType = DX12Helpers::ConvertPrimitiveTopologyType(inDesc.TopologyType);
    PSODesc.NumRenderTargets = inDesc.NumRenderTargets;

    for (uint8_t RTIdx = 0; RTIdx < PSODesc.NumRenderTargets; ++RTIdx)
        PSODesc.RTVFormats[RTIdx] = DX12Helpers::ConvertFormat(inDesc.RenderTargetFormats[RTIdx]);

    PSODesc.DSVFormat = DX12Helpers::ConvertFormat(inDesc.DepthStencilFormat);

    PSODesc.SampleDesc.Count = inDesc.SampleDesc.Count;
    PSODesc.SampleDesc.Quality = inDesc.SampleDesc.Quality;

    PSODesc.NodeMask = 0;
    //PSODesc.CachedPSO;
    PSODesc.Flags = PSOFlags;

    ThrowIfFailed(D3dDevice->CreateGraphicsPipelineState(&PSODesc, IID_PPV_ARGS(NewPSO->ReleaseAndGetAddress())));

    return NewPSO; 
}



void DX12RHI::SetGraphicsRootSignature(RHIRootSignature* inRootSignature) 
{
    DX12RootSignature* RootSign = static_cast<DX12RootSignature*>(inRootSignature);
    assert(RootSign && "Invalid Root Signature.");
    D3dCmdList->SetGraphicsRootSignature(RootSign->Get());
}

void DX12RHI::SetPipelineState(RHIPipelineState* inPipelineState) 
{
    DX12PipelineState* PSO = static_cast<DX12PipelineState*>(inPipelineState);
    assert(PSO && "Invalid PSO.");
    D3dCmdList->SetPipelineState(PSO->Get());
}

void DX12RHI::SetPrimitiveTopology(PrimitiveTopology inTopology) 
{
    D3dCmdList->IASetPrimitiveTopology(DX12Helpers::ConvertPrimitiveTopology(inTopology));
}

void DX12RHI::SetVertexBuffer(RenderResource* inVertexBuffer, uint32_t inSlot)
{
    assert(inVertexBuffer && inVertexBuffer->IsValid() && "Invalid VertexBuffer resource.");
    std::shared_ptr<DX12Resource> Buffer = inVertexBuffer->GetResource<DX12Resource>();

    D3D12_VERTEX_BUFFER_VIEW View;
    View.BufferLocation = Buffer->GetGPUVirtualAddress();
    View.StrideInBytes = inVertexBuffer->GetDesc().Stride;
    View.SizeInBytes = inVertexBuffer->GetDesc().Width;

    D3dCmdList->IASetVertexBuffers(inSlot, 1, &View);
}

void DX12RHI::SetIndexBuffer(RenderResource* inIndexBuffer)
{
    assert(inIndexBuffer && inIndexBuffer->IsValid() && "Invalid IndesxBuffer resource.");
    std::shared_ptr<DX12Resource> Buffer = inIndexBuffer->GetResource<DX12Resource>();

    D3D12_INDEX_BUFFER_VIEW View;
    View.BufferLocation = Buffer->GetGPUVirtualAddress();
    View.Format = DXGI_FORMAT_R32_UINT;
    View.SizeInBytes = inIndexBuffer->GetDesc().Width;

    D3dCmdList->IASetIndexBuffer(&View);
}

void DX12RHI::SetGraphicsRootConstantBufferView(RenderResource* inBuffer, uint32_t inRootIndex, uint64_t inByteOffset)
{
    assert(inBuffer && inBuffer->IsValid() && "Invalid ConstantBuffer resource.");
    std::shared_ptr<DX12Resource> Buffer = inBuffer->GetResource<DX12Resource>();
    D3dCmdList->SetGraphicsRootConstantBufferView(inRootIndex, Buffer->GetGPUVirtualAddress() + inByteOffset);
}

void DX12RHI::SetGraphicsRootShaderResourceView(RenderResource* inBuffer, uint32_t inRootIndex, uint64_t inByteOffset)
{
    assert(inBuffer && inBuffer->IsValid() && "Invalid ShaderResourceView buffer.");
    std::shared_ptr<DX12Resource> Buffer = inBuffer->GetResource<DX12Resource>();
    D3dCmdList->SetGraphicsRootShaderResourceView(inRootIndex, Buffer->GetGPUVirtualAddress() + inByteOffset);
}

void DX12RHI::SetGraphicsRootUnorderedAccessView(RenderResource* inBuffer, uint32_t inRootIndex, uint64_t inByteOffset)
{
    assert(inBuffer && inBuffer->IsValid() && "Invalid UnorderedAccessView buffer.");
    std::shared_ptr<DX12Resource> Buffer = inBuffer->GetResource<DX12Resource>();
    D3dCmdList->SetGraphicsRootUnorderedAccessView(inRootIndex, Buffer->GetGPUVirtualAddress() + inByteOffset);
}

void DX12RHI::SetGraphicsRoot32BitConstants(uint32_t inRootIndex, uint32_t inNum32BitValues, const void* inSrcData, uint32_t inDestOffsetIn32BitValues)
{
    assert(inSrcData && "Invalid 32-bit root constants data.");
    D3dCmdList->SetGraphicsRoot32BitConstants(inRootIndex, inNum32BitValues, inSrcData, inDestOffsetIn32BitValues);
}

void DX12RHI::DrawIndexedInstanced(uint32_t inIndexCount, uint32_t inInstanceCount, uint32_t inStartIndex, int32_t inBaseVertex, uint32_t inStartInstance) 
{
    D3dCmdList->DrawIndexedInstanced(inIndexCount, inInstanceCount, inStartIndex, inBaseVertex, inStartInstance);
}



void DX12RHI::ExecuteCommandList()
{
    ThrowIfFailed(D3dCmdList->Close());

    ID3D12CommandList* CmdLists[] = { D3dCmdList.Get() };
    D3dCmdQueue->ExecuteCommandLists(_countof(CmdLists), CmdLists);
}

void DX12RHI::FlushCommandQueue()
{
    ++RenderFrameFenceValue;

    ThrowIfFailed(D3dCmdQueue->Signal(RenderFrameFence.Get(), RenderFrameFenceValue));

    if (RenderFrameFence->GetCompletedValue() < RenderFrameFenceValue)
    {
        HANDLE eventHandle = CreateEventEx(nullptr, nullptr, 0, EVENT_ALL_ACCESS);
        ThrowIfFailed(RenderFrameFence->SetEventOnCompletion(RenderFrameFenceValue, eventHandle));

        WaitForSingleObject(eventHandle, INFINITE);
        CloseHandle(eventHandle);
    }

    for (RenderResource* Resource : FrameResources)
    {
        delete Resource;
    }
    FrameResources.clear();

    ResourceDescriptorHeap.CurrentIndex = 0;
}



void DX12RHI::StartFrame()
{
    ++NumRenderFrame;

    ThrowIfFailed(D3dCmdAlloc->Reset());
    ThrowIfFailed(D3dCmdList->Reset(D3dCmdAlloc.Get(), nullptr));

    D3dCmdList->RSSetViewports(1, &D3dViewport);
    D3dCmdList->RSSetScissorRects(1, &D3dScissorRect);

    D3D12_RESOURCE_BARRIER resourceBarrier(CD3DX12_RESOURCE_BARRIER::Transition(GetCurrentBackBuffer().Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET));
    D3dCmdList->ResourceBarrier(1, &resourceBarrier);

    D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilHandle = GetDepthStencilHandle();
    D3D12_CPU_DESCRIPTOR_HANDLE BackBufferHandle = GetBackBufferHandle(CurrentBackBufferIndex);

    D3dCmdList->ClearDepthStencilView(DepthStencilHandle, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.f, 0, 0, nullptr);
    D3dCmdList->ClearRenderTargetView(BackBufferHandle, DirectX::Colors::LightSteelBlue, 0, nullptr);
    D3dCmdList->OMSetRenderTargets(1, &BackBufferHandle, true, &DepthStencilHandle);

    ID3D12DescriptorHeap* DescHeaps[]{ ResourceDescriptorHeap.Heap.Get() };
    D3dCmdList->SetDescriptorHeaps(_countof(DescHeaps), DescHeaps);
}

void DX12RHI::EndFrame()
{
    D3D12_RESOURCE_BARRIER resourceBarrier(CD3DX12_RESOURCE_BARRIER::Transition(GetCurrentBackBuffer().Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT));
    D3dCmdList->ResourceBarrier(1, &resourceBarrier);

    ExecuteCommandList();

    ThrowIfFailed(DxgiSwapChain->Present(0, 0));
    CurrentBackBufferIndex = (CurrentBackBufferIndex + 1) % 2;

    FlushCommandQueue();
}