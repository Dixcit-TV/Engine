#pragma once
#include <memory>
#include <cassert>
#include <Thread>
#include <semaphore>
#include "RenderScene.h"
#include "PipelineCache.h"
#include "../RHI/RHIInterface.h"

enum class RHIType;
struct Viewport;

class Renderer
{
public:
	~Renderer() { HasInstance = false; }
	Renderer(const Renderer& inOther) = delete;
	Renderer(Renderer&& inOther) = delete;
	Renderer& operator=(const Renderer& inOther) = delete;
	Renderer& operator=(Renderer&& inOther) = delete;

	void Init(RHIType inType, const Viewport& inViewport, void* inWindowHandle);
	void Shutdown();
	void RenderFrame();

	PipelineCache& GetPipelineCache() { return Pipelines; }

	inline static Renderer* Create() 
	{  
		assert(!HasInstance && "Renderer already created. Application cannot have more than one.");
		return new Renderer();
	}

	static void Run(std::stop_token inStopToken, Viewport inViewPort, void* inWindowHandle);

	constexpr static uint32_t MaxFramesInFlight = 1;
	inline static std::counting_semaphore<MaxFramesInFlight> FrameSyncCounter{ MaxFramesInFlight };

protected:
	explicit Renderer() : Scene(), RHI(nullptr), Pipelines() { HasInstance = true; }

private:
	RenderScene Scene;
	std::unique_ptr<RHIInterface> RHI;
	PipelineCache Pipelines;

	inline static bool HasInstance = false;
};

