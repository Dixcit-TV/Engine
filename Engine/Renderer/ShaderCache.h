#pragma once
#include <unordered_set>
#include <cassert>
#include "../Misc/Singleton.h"
#include "../Misc/Hash.h"
#include "../RHI/RHIInterface.h"
#include "RenderResource.h"

class ShaderCache : public Singleton<ShaderCache>
{
public:
	virtual ~ShaderCache() override = default;
	ShaderCache(const ShaderCache& inOther) = delete;
	ShaderCache(ShaderCache&& inOther) = delete;
	ShaderCache& operator=(const ShaderCache& inOther) = delete;
	ShaderCache& operator=(ShaderCache&& inOther) = delete;

	void RegisterShader(ShaderInterface* inShader)
	{
		auto Ret = Shaders.insert(inShader);
		assert(Ret.second && "Shader already exists in the ShaderManager!");
	}

	void CompileAllShaders(RHIInterface* RHI) const
	{
		for (ShaderInterface* Shader : Shaders)
		{
			RHI->CompileShader(Shader);
		}
	}

protected:
	friend class Singleton<ShaderCache>;

	explicit ShaderCache() = default;

private:
	std::unordered_set<ShaderInterface*, Hash::HasherFromPtr<ShaderInterface>> Shaders;
};