#include "MeshRendering.h"
#include "../RenderResource.h"

class BasicVertexShader final : public Shader<BasicVertexShader, L"Engine/Resource/Shaders/BaseVertexShader.hlsl", "main", VertexShader>
{
	
};
IMPLEMENT_SHADER(BasicVertexShader)

class BasicPixelShader final : public Shader<BasicPixelShader, L"Engine/Resource/Shaders/BasePixelShader.hlsl", "main", PixelShader>
{

};
IMPLEMENT_SHADER(BasicPixelShader)