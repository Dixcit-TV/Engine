#pragma once
#include <wtypes.h>
#include <typeinfo>
#include "../RHI/RHIResource.h"
#include "../Misc/Hash.h"
#include "../Misc/String.h"

class RenderResource
{
public:
	RenderResource(const RHIResourceDesc& inDesc, RHIResource* inResource) : Desc(inDesc), Resource(inResource) {}
	virtual ~RenderResource() = default;

	bool IsValid() const { return Resource.get(); }

	std::shared_ptr<RHIResource> GetResource() const { return Resource; }

	template<typename T>
	std::shared_ptr<T> GetResource() const { return std::static_pointer_cast<T>(Resource); }

	const RHIResourceDesc& GetDesc() const { return Desc; }
private:
	RHIResourceDesc Desc;
	std::shared_ptr<RHIResource> Resource;
};

class RenderResourceWithSRV : public RenderResource
{
public:
	RenderResourceWithSRV(const RHIResourceDesc& inDesc, RHIResource* inResource, RHIResourceView* inView)
		: RenderResource(inDesc, inResource)
		, View(inView)
	{};
	~RenderResourceWithSRV() override = default;

	std::shared_ptr<RHIResourceView> GetView() const { return View; }

	template<typename T>
	std::shared_ptr<T> GetView() const { return std::static_pointer_cast<T>(View); }

private:
	std::shared_ptr<RHIResourceView> View;
};


class ShaderInterface
{
public:
	virtual ~ShaderInterface() = default;
	ShaderInterface(const ShaderInterface& other) = delete;
	ShaderInterface(ShaderInterface&& other) = delete;
	ShaderInterface& operator=(const ShaderInterface& other) = delete;
	ShaderInterface& operator=(ShaderInterface&& other) = delete;

	struct Cmp
	{
		bool operator()(const ShaderInterface* inFirst, const ShaderInterface* inOther) const
		{
			return inFirst->GetHash() < inOther->GetHash();
		}
	};

	virtual RHIShader* GetShaderRHI() const = 0;
	virtual void SetShaderRHI(RHIShader* inShaderRHI) = 0;
	virtual const std::string& GetShaderName() const = 0;
	virtual const std::wstring& GetShaderFilePath() const = 0;
	virtual const std::string& GetShaderEntry() const = 0;
	virtual EShaderType GetShaderType() const = 0;
	virtual uint64_t GetHash() const = 0;

	static void RegisterShader(ShaderInterface* inShader);

protected:
	ShaderInterface() = default;
};

template<typename T, FixedWString inFilePath, FixedString inEntry, EShaderType inType>
class Shader : public ShaderInterface
{
public:
	virtual ~Shader() override = default;
	Shader(const Shader& other) = delete;
	Shader(Shader&& other) = delete;
	Shader& operator=(const Shader& other) = delete;
	Shader& operator=(Shader&& other) = delete;

	RHIShader* GetShaderRHI() const override { return ShaderRHI.get(); }
	void SetShaderRHI(RHIShader* inShaderRHI) override { ShaderRHI = std::shared_ptr<RHIShader>(inShaderRHI); }

	const std::string& GetShaderName() const override { return ShaderName; }
	const std::wstring& GetShaderFilePath() const override { return FilePath; }
	const std::string& GetShaderEntry() const override { return Entry; }
	EShaderType GetShaderType() const override { return Type; }
	uint64_t GetHash() const override 
	{ 
		uint64_t Hash = 0;
		Hash = Hash::xxh64(FilePath.c_str(), FilePath.length() * sizeof(WCHAR), Hash);
		Hash = Hash::xxh64(Entry.c_str(), Entry.length(), Hash);
		return Hash;
	}

	static T& Get()
	{
		static T Instance;
		return Instance;
	}

protected:
	explicit Shader() : ShaderInterface()
		, FilePath(inFilePath.Value)
		, ShaderName(typeid(T).name())
		, Entry(inEntry.Value)
		, Type(inType)
	{
		RegisterShader(this);
	}

private:
	std::wstring FilePath;
	std::string ShaderName;
	std::string Entry;
	const EShaderType Type;

	std::shared_ptr<RHIShader> ShaderRHI;
};

#define IMPLEMENT_SHADER(ShaderClass) \
	static ShaderClass& G##ShaderClass##Instance = ShaderClass::Get();