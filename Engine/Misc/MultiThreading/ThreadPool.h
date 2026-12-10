#pragma once
#include <thread>
#include <functional>
#include "../Singleton.h"

enum class ThreadType 
{ 
	Main
	, Render
	, Worker 
};

class ThreadPool : public Singleton<ThreadPool>
{
public:
	virtual ~ThreadPool() override = default;
	ThreadPool(const ThreadPool& inOther) = delete;
	ThreadPool(ThreadPool&& inOther) = delete;
	ThreadPool& operator=(const ThreadPool& inOther) = delete;
	ThreadPool& operator=(ThreadPool&& inOther) = delete;

	template <typename Func, typename... Args>
	void ScheduleRenderThread(Func&& inFunc, Args&&... inArgs)
	{
		if (RenderThread.joinable())
			return;

		auto RenderTask = [TaskFunc = std::forward<Func>(inFunc), ...TaskArgs = std::forward<Args>(inArgs)](std::stop_token inStopToken) mutable
		{
			CurrentThreadType = ThreadType::Render;
			std::invoke(std::move(TaskFunc), std::move(inStopToken), std::move(TaskArgs)...);
		};

		RenderThread = std::jthread(std::move(RenderTask));
	}

	void Shutdown()
	{
		RenderThread.request_stop();
	}

	static inline ThreadType GetCurrentThreadType() { return CurrentThreadType; }
	static inline bool IsRunningOn(ThreadType inThreadType) { return CurrentThreadType == inThreadType; }

private:
	friend class Singleton<ThreadPool>;

	explicit ThreadPool() = default;

	static inline thread_local ThreadType CurrentThreadType = ThreadType::Main;

	std::jthread RenderThread;
};