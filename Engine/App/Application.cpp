#include "Application.h"
#include "Windows/Win32Window.h"
#include "../Misc/Timer.h"
#include "../RHI/RHIInterface.h"
#include "../Gameplay/ActorManager.h"
#include "../Renderer/RenderCommandScheduler.h"
#include "../Misc/MultiThreading/ThreadPool.h"

void Application::Run()
{
    AppWindow.reset(WindowInterface::Create<Win32Window>(Settings.Viewport, Settings.AppName));

    static auto FPSCallback = [this](UINT inFPS, double inFrameTime) 
        {  
            std::wstring windowText = AppWindow->GetName() + L" - FPS: " + std::to_wstring(inFPS) + L" - ms: " + std::to_wstring(inFrameTime);
            AppWindow->SetName(windowText);
        };

    typedef void (*CallbackWrapper)(UINT, double);
    CallbackWrapper Callback = [](UINT inFPS, double inFrameTime) { return FPSCallback(inFPS, inFrameTime); };

    FPSCounter FrameCounter(Callback);
    Timer GameTimer;
    GameTimer.Reset();

    ThreadPool::Get().ScheduleRenderThread(Renderer::Run, Settings.Viewport, AppWindow->GetHandle());
    Initialize();

    while (AppWindow->PollWindowEvents() != WindowEvents::Quit)
    {
        GameTimer.Tick();
        const double DeltaT = GameTimer.GetDeltaTime();
        FrameCounter.Update(DeltaT);

        Tick(DeltaT);
        ActorManager::Get().Tick(DeltaT);

        ActorManager::Get().UpdateRenderStates();

        RenderCommandScheduler::NotifyEndOfFrame();

        Renderer::FrameSyncCounter.acquire();
    }

    RenderCommandScheduler::NotifyEndOfFrame();

    ActorManager::Get().Shutdown();
    Shutdown();
    ThreadPool::Get().Shutdown();
}