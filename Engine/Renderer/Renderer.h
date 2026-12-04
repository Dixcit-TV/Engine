#pragma once
#include <memory>
#include <cassert>
#include "RenderScene.h"
#include "PipelineCache.h"
#include "../RHI/RHIInterface.h"

class WindowInterface;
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

	void Init(RHIType inType, const Viewport& inViewport, const std::unique_ptr<WindowInterface>& inWindow);
	void Shutdown();
	void RenderFrame();

	PipelineCache& GetPipelineCache() { return Pipelines; }

	static Renderer* Create() 
	{  
		assert(!HasInstance && "Renderer already created. Application cannot have more than one.");
		return new Renderer();
	}

protected:
	explicit Renderer() : Scene(), RHI(nullptr), Pipelines() { HasInstance = true; }

private:
	RenderScene Scene;
	std::unique_ptr<RHIInterface> RHI;
	PipelineCache Pipelines;

	inline static bool HasInstance = false;
};

