#pragma once

template<typename Type>
class Singleton
{
public:
	inline static Type& Get() 
	{
		static Type Instance;
		return Instance;
	}

	virtual ~Singleton() = default;
	Singleton(const Singleton& inOther) = delete;
	Singleton(Singleton&& inOther) = delete;
	Singleton& operator=(const Singleton& inOther) = delete;
	Singleton& operator=(Singleton&& inOther) = delete;

protected:
	explicit Singleton() = default;
};