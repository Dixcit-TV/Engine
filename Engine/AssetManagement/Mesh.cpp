#include "Mesh.h"
#include "../RHI/RHIInterface.h"
#include "../RHI/RHIResource.h"
#include "../Renderer/RenderCommandScheduler.h"
#include "../Renderer/RenderScene.h"

Mesh::~Mesh()
{
	if (RenderData)
	{
		RenderCommandScheduler::Enqueue([OldRenderData = std::move(RenderData)](RHIInterface*, RenderScene&)
			{
				delete OldRenderData;
			});

		RenderData = nullptr;
	}
}

void Mesh::BuildRenderResources()
{
	MeshRenderResource* NewRenderData = new MeshRenderResource();
	RenderData = NewRenderData;

	RenderCommandScheduler::Enqueue([NewRenderData, inVertices = Vertices, inIndices = Indices](RHIInterface* inRHI, RenderScene&)
		{
			NewRenderData->VertexCount = static_cast<uint32_t>(inVertices.size());
			NewRenderData->IndexCount = static_cast<uint32_t>(inIndices.size());
			NewRenderData->VertexBuffer = inRHI->CreateVertexBuffer(NewRenderData->VertexCount, sizeof(Vertex), (void*)inVertices.data());
			NewRenderData->IndexBuffer = inRHI->CreateIndexBuffer(NewRenderData->IndexCount, (void*)inIndices.data());
		});
}