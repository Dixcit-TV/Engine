#pragma once
#include <cstddef>
#include <memory>
#include <utility>
#include <atomic>
#include <type_traits>
#include <optional>

#ifdef __cpp_lib_hardware_interference_size
#include <new>
inline constexpr size_t gCacheLineSize = std::hardware_destructive_interference_size;
#else
inline constexpr size_t gCacheLineSize = 64;
#endif

template<typename T, int ChunkSize = 256, bool IsUnbound = true> requires(ChunkSize > 0)
class SPSCConcurrentQueue
{
    static_assert(std::is_trivially_copyable_v<T> || std::is_move_constructible_v<T>, "T must be trivially copyable or move-constructible");

public:
    SPSCConcurrentQueue()
		: HeadChunk(nullptr)
		, TailChunk(nullptr)
        , FreeChunks(nullptr)
    {
        Chunk* InitialChunk = new Chunk();
		HeadChunk.store(InitialChunk, std::memory_order_relaxed);
		TailChunk.store(InitialChunk, std::memory_order_relaxed);
    }

    SPSCConcurrentQueue(const SPSCConcurrentQueue&) = delete;
    SPSCConcurrentQueue& operator=(const SPSCConcurrentQueue&) = delete;

    ~SPSCConcurrentQueue() 
    {
        while (Pop().has_value()) {}

        DeleteFreeList(TailChunk.load(std::memory_order_relaxed));
        DeleteFreeList(FreeChunks.load(std::memory_order_relaxed));
    }

    template <typename... Args>
    void Push(Args&&... args)
    {
        Chunk* Current = HeadChunk.load(std::memory_order_relaxed);
        std::size_t HeadIndex = Current->Head.load(std::memory_order_relaxed);

        if (HeadIndex == ChunkSize)
        {
            Current = GetOrCreateFreeHeadChunk(Current);
            HeadIndex = 0;
        }

        Current->Slots[HeadIndex].Emplace(std::forward<Args>(args)...);
        Current->Head.store(HeadIndex + 1, std::memory_order_release);
    }

    std::optional<T> Pop()
    {
        Chunk* Current = TailChunk.load(std::memory_order_relaxed);
        std::size_t TailIndex = Current->Tail.load(std::memory_order_relaxed);
        std::size_t HeadIndex = Current->Head.load(std::memory_order_acquire);

        if (TailIndex == HeadIndex) 
        {
            Chunk* NextChunk = Current->Next.load(std::memory_order_acquire);
            if (!NextChunk)
                return std::nullopt;

            TailChunk.store(NextChunk, std::memory_order_relaxed);
            RecycleChunk(Current);

            Current = NextChunk;
            TailIndex = 0;
            HeadIndex = Current->Head.load(std::memory_order_acquire);
            if (TailIndex == HeadIndex) 
                return std::nullopt;
        }

        T* Object = Current->Get(TailIndex);
        if constexpr (std::is_trivially_copyable_v<T>) 
        {
            T Out{ *Object  };
            Current->Tail.store(TailIndex + 1, std::memory_order_release);
            return Out;
        }
        else 
        {
            std::optional<T> result(std::in_place, std::move(*Object));
			Current->Destroy(TailIndex);
            Current->Tail.store(TailIndex + 1, std::memory_order_release);
            return result;
        }
    }

private:
    struct Slot 
    {
    public:
        template <typename... Args>
        T* Emplace(Args&&... args) {
            return std::construct_at(Get(), std::forward<Args>(args)...);
        }

        T* Get() noexcept {
            if constexpr (std::is_trivially_copyable_v<T>)
                return reinterpret_cast<T*>(Storage);
            else
                return std::launder(reinterpret_cast<T*>(Storage));
        }

        void Destroy() noexcept 
        {
            if constexpr (!std::is_trivially_copyable_v<T>)
                std::destroy_at(Get());
        }

    private:
        alignas(T) std::byte Storage[sizeof(T)];
    };

    struct Chunk {
        std::atomic<Chunk*> Next{ nullptr };
        std::atomic<std::size_t> Head{ 0 };
        std::atomic<std::size_t> Tail{ 0 };
        Slot Slots[ChunkSize]{};

        T* Get(std::size_t idx) noexcept 
        {
            return Slots[idx].Get();
        }

        void Destroy(std::size_t idx) noexcept
        {
            Slots[idx].Destroy();
        }
    };

    Chunk* GetOrCreateFreeHeadChunk(Chunk* inCurrent)
    {
        Chunk* NewHead = FreeChunks.load(std::memory_order_acquire);
        while (NewHead) {
            Chunk* Next = NewHead->Next.load(std::memory_order_relaxed);
            if (FreeChunks.compare_exchange_weak(NewHead, Next, std::memory_order_acq_rel, std::memory_order_acquire)) {
                NewHead->Next.store(nullptr, std::memory_order_relaxed);
                NewHead->Head.store(0, std::memory_order_relaxed);
                NewHead->Tail.store(0, std::memory_order_relaxed);
                break;
            }
        }

        if (!NewHead)
            NewHead = new Chunk();

        inCurrent->Next.store(NewHead, std::memory_order_release);
        HeadChunk.store(NewHead, std::memory_order_release);
        return NewHead;
    }

    void RecycleChunk(Chunk* inChunk)
    {
        inChunk->Tail.store(0, std::memory_order_relaxed);
        inChunk->Head.store(0, std::memory_order_relaxed);
        Chunk* FreeChunk = FreeChunks.load(std::memory_order_relaxed);
        do 
        {
            inChunk->Next.store(FreeChunk, std::memory_order_relaxed);
        } while (!FreeChunks.compare_exchange_weak(FreeChunk, inChunk, std::memory_order_release, std::memory_order_relaxed));
	}

    void DeleteFreeList(Chunk* inStart)
    {
        Chunk* Current = inStart;
        while (Current != nullptr)
        {
            Chunk* Next = Current->Next.load(std::memory_order_relaxed);
            delete Current;
            Current = Next;
        }
	}

#pragma warning(disable:4324)
    alignas(gCacheLineSize) std::atomic<Chunk*> HeadChunk;
    alignas(gCacheLineSize) std::atomic<Chunk*> TailChunk;
    alignas(gCacheLineSize) std::atomic<Chunk*> FreeChunks;
#pragma warning(default:4324)
};