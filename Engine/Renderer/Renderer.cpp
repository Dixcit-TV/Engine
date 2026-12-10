#include "Renderer.h"
#include "../RHI/RHIInterface.h"
#include "../App/WindowInterface.h"
#include "../App/Viewport.h"
#include "ShaderCache.h"
#include "RenderCommandScheduler.h"
#include "../Gameplay/RenderStates.h"
#include "../AssetManagement/Mesh.h"
#include "../Misc/MultiThreading/ThreadPool.h"

class BasicVertexShader final : public Shader<BasicVertexShader, L"../Engine/Resource/Shaders/BaseVertexShader.hlsl", "main", VertexShader>
{

};
IMPLEMENT_SHADER(BasicVertexShader)

class BasicPixelShader final : public Shader<BasicPixelShader, L"../Engine/Resource/Shaders/BasePixelShader.hlsl", "main", PixelShader>
{

};
IMPLEMENT_SHADER(BasicPixelShader)

void Renderer::Run(std::stop_token inStopToken, Viewport inViewPort, void* inWindowHandle)
{
    assert(ThreadPool::IsRunningOn(ThreadType::Render));

    Renderer* AppRenderer = Renderer::Create();
    AppRenderer->Init(RHIType::DX12, inViewPort, inWindowHandle);

    while (!inStopToken.stop_requested())
    {
        AppRenderer->RenderFrame();

        Renderer::FrameSyncCounter.release();
    }

    AppRenderer->Shutdown();
    delete AppRenderer;
}

void Renderer::Init(RHIType inType, const Viewport& inViewport, void* inWindowHandle)
{
    assert(ThreadPool::IsRunningOn(ThreadType::Render));

    RHI = RHIInterface::Create(inType, inViewport, inWindowHandle);

	ShaderCache::Get().CompileAllShaders(RHI.get());
}

void Renderer::Shutdown()
{
    assert(ThreadPool::IsRunningOn(ThreadType::Render));

    RenderCommandScheduler::Submit(RHI.get(), Scene, true);
    RHI->FlushCommandQueue();
    Pipelines.Clear();
}

void Renderer::RenderFrame()
{
    assert(ThreadPool::IsRunningOn(ThreadType::Render));

    RHI->StartFrame();
    RenderCommandScheduler::Submit(RHI.get(), Scene);
    Scene.InitViews();

    const std::vector<RenderView>& Views = Scene.GetActiveViews();
    const std::vector<StaticMeshRenderStates*>& Meshes = Scene.GetMeshes();

    for (const RenderView& View : Views)
    {
        for (const StaticMeshRenderStates* RenderState : Meshes)
        {
            RHIRootSignatureDesc RootDesc;
            RootDesc.AddCBV(0, 0, ShaderVisibility::SV_Vertex);

            RHIGraphicsPipelineStateDesc PsoDesc;
            PsoDesc.RootSignature = Pipelines.GetOrCreateRootSignature(RHI.get(), RootDesc);
            PsoDesc.VertexShader = BasicVertexShader::Get().GetShaderRHI();
            PsoDesc.PixelShader = BasicPixelShader::Get().GetShaderRHI();
            PsoDesc.InputLayout = {
                { "POSITION", 0, ResourceFormat::RF_R32G32B32_FLOAT,    0, 0 },
                { "NORMAL",   0, ResourceFormat::RF_R32G32B32_FLOAT,    0, 12 },
                { "COLOR",    0, ResourceFormat::RF_R32G32B32A32_FLOAT, 0, 24 },
            };

            RHIPipelineState* PSO = Pipelines.GetOrCreateGraphicsPipelineState(RHI.get(), PsoDesc);

            struct PerObjectData
            {
                Matrix44 WorlViewProj;
                Matrix44 World;
            } ObjectData;

            ObjectData.World = RenderState->GetWorldMatrix();
            ObjectData.WorlViewProj = ObjectData.World * View.ViewProjection;

            const UINT PerObjectDataSize = sizeof(PerObjectData);
            RenderResource* ObjectCB = RHI->CreateConstantBuffer(PerObjectDataSize, ResourceLifetime::RL_Frame);

            RHI->CopyToBuffer(ObjectCB, &ObjectData, 0, 1, PerObjectDataSize);

            RHI->SetPipelineState(PSO);
            RHI->SetGraphicsRootSignature(PSO->GetDesc().RootSignature);

            RHI->SetGraphicsRootConstantBufferView(ObjectCB);

            MeshRenderResource* MeshRenderData = RenderState->GetRenderData();
            RHI->SetIndexBuffer(MeshRenderData->IndexBuffer);
            RHI->SetVertexBuffer(MeshRenderData->VertexBuffer);
            RHI->SetPrimitiveTopology(PrimitiveTopology::PT_TriangleList);

            UINT IndexCount = MeshRenderData->IndexBuffer->GetDesc().Width / MeshRenderData->IndexBuffer->GetDesc().Stride;
            RHI->DrawIndexedInstanced(IndexCount, 1, 0, 0, 0);
        }
    }

    RHI->EndFrame();
}