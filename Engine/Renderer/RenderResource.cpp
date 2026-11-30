#include "RenderResource.h"
#include "ShaderCache.h"

void ShaderInterface::RegisterShader(ShaderInterface* inShader) { ShaderCache::Get().RegisterShader(inShader); }