#pragma once
#include <functional>
#include <cassert>
#include "RenderScene.h"
#include "../Misc/Container/SPSCConcurrentQueue.h"
#include "../Misc/MultiThreading/ThreadPool.h"

class RHIInterface;

class RenderCommandScheduler
{
	typedef std::function<void(RHIInterface*, RenderScene&)> CommandType;

public:
	inline static void Enqueue(CommandType inCommand)
	{
		PushCommand(std::move(inCommand));
	}

	inline static void NotifyEndOfFrame()
	{
		assert(ThreadPool::IsRunningOn(ThreadType::Main));

		PushCommand([](RHIInterface*, RenderScene&) { bFrameProcessed.store(true, std::memory_order_release); });
	}

private:
	friend class Renderer;

	static void PushCommand(CommandType cmd)
	{
		assert(ThreadPool::IsRunningOn(ThreadType::Main));

		CommandQueue.Push(std::move(cmd));
		bHasWork.store(true, std::memory_order_release);
		bHasWork.notify_one();
	}

	inline static void Submit(RHIInterface* inRHI, RenderScene& inRenderScene, bool inbForceStopOnEmpty = false)
	{
		assert(ThreadPool::IsRunningOn(ThreadType::Render));

		bFrameProcessed.store(false, std::memory_order_release);

		while (!bFrameProcessed.load(std::memory_order_acquire))
		{
			if (std::optional<CommandType> Command = CommandQueue.Pop(); Command.has_value())
			{
				(*Command)(inRHI, inRenderScene);
			}
			else if (!inbForceStopOnEmpty)
			{
				bHasWork.wait(false, std::memory_order_acquire);
				bHasWork.store(false, std::memory_order_release);
			}
			else
			{
				break;
			}
		}

		bFrameProcessed = false;
	}

	inline static SPSCConcurrentQueue<CommandType> CommandQueue;
	inline static std::atomic<bool> bHasWork{ false };
	inline static std::atomic<bool> bFrameProcessed{ false };
};