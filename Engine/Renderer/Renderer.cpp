#include "Renderer.h"
#include "../RHI/RHIInterface.h"
#include "../App/WindowInterface.h"
#include "../App/Viewport.h"
#include "ShaderCache.h"
#include "RenderCommandScheduler.h"

void Renderer::Init(RHIType inType, const Viewport& inViewport, const std::unique_ptr<WindowInterface>& inWindow)
{
    RHI = RHIInterface::Create(inType, inViewport, inWindow);

	ShaderCache::Get().CompileAllShaders(RHI.get());
}

void Renderer::Shutdown()
{
    RenderCommandScheduler::Submit(RHI.get(), Scene);
    RHI->FlushCommandQueue();
    Pipelines.Clear();
}

void Renderer::RenderFrame()
{
    RHI->StartFrame();
    RenderCommandScheduler::Submit(RHI.get(), Scene);
    Scene.InitViews();

    const std::vector<RenderView>& Views = Scene.GetActiveViews();
    const std::vector<StaticMeshRenderStates*>& Meshes = Scene.GetMeshes();

    for (const RenderView& View : Views)
    {

    }

    RHI->EndFrame();
}