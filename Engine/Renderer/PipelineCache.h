#pragma once
#include <memory>
#include <unordered_map>
#include "../RHI/RHIInterface.h"
#include "../RHI/RHIPipelineState.h"

class PipelineCache
{
public:
	PipelineCache() = default;
	~PipelineCache() { Clear(); }

	PipelineCache(const PipelineCache&) = delete;
	PipelineCache(PipelineCache&&) = delete;
	PipelineCache& operator=(const PipelineCache&) = delete;
	PipelineCache& operator=(PipelineCache&&) = delete;

	RHIRootSignature* GetOrCreateRootSignature(const RHIInterface* inRHI, const RHIRootSignatureDesc& inDesc)
	{
		const uint64_t Hash = inDesc.GetHash();
		auto It = RootSignatures.find(Hash);
		if (It != RootSignatures.end())
		{
			return It->second.get();
		}

		std::unique_ptr<RHIRootSignature> NewRootSig(inRHI->CreateRootSignature(inDesc));
		RHIRootSignature* RootSigPtr = NewRootSig.get();
		RootSignatures.emplace(Hash, std::move(NewRootSig));
		return RootSigPtr;
	}

	RHIPipelineState* GetOrCreateGraphicsPipelineState(const RHIInterface* inRHI, const RHIGraphicsPipelineStateDesc& inDesc)
	{
		const uint64_t Hash = inDesc.GetHash();
		auto It = GraphicsPSOs.find(Hash);
		if (It != GraphicsPSOs.end())
		{
			return It->second.get();
		}

		std::unique_ptr<RHIPipelineState> NewPSO(inRHI->CreateGraphicsPipelineState(inDesc));
		RHIPipelineState* PSOPtr = NewPSO.get();
		GraphicsPSOs.emplace(Hash, std::move(NewPSO));
		return PSOPtr;
	}

	void Clear()
	{
		GraphicsPSOs.clear();
		RootSignatures.clear();
	}

private:
	std::unordered_map<uint64_t, std::unique_ptr<RHIRootSignature>> RootSignatures;
	std::unordered_map<uint64_t, std::unique_ptr<RHIPipelineState>> GraphicsPSOs;
};

