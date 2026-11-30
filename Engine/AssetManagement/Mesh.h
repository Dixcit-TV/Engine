#pragma once
#include <vector>
#include <memory>
#include "../Math/Vector.h"
#include "../Renderer/RenderResource.h"

struct Vertex
{
	Vector3 Position;
	Vector3 Normal;
	Vector4 Color;
};

struct MeshRenderResource
{
	RenderResource* VertexBuffer = nullptr;
	RenderResource* IndexBuffer = nullptr;
	uint32_t VertexCount = 0;
	uint32_t IndexCount = 0;

	~MeshRenderResource()
	{
		if (VertexBuffer)
			delete VertexBuffer;

		if (IndexBuffer)
			delete IndexBuffer;
	}
};

class Mesh
{
public:
	explicit Mesh(const std::vector<Vertex>& inVertices, const std::vector<uint32_t>& inIndices) : Vertices(inVertices), Indices(inIndices), RenderData(nullptr) { BuildRenderResources(); }
	explicit Mesh(std::vector<Vertex>&& inVertices, std::vector<uint32_t>&& inIndices) : Vertices(std::move(inVertices)), Indices(std::move(inIndices)), RenderData(nullptr) { BuildRenderResources(); }

	~Mesh();

	MeshRenderResource* GetRenderData() const { return RenderData; }

private:
	std::vector<Vertex> Vertices;
	std::vector<uint32_t> Indices;

	MeshRenderResource* RenderData;

	void BuildRenderResources();
};

