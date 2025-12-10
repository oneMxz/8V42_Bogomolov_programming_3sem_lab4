#pragma once
#include <cstddef>
#include <vector>
#include <memory>
#include <new>

template <typename T>
class PoolAllocator {
private:
    struct PoolState {
        explicit PoolState(size_t elem_size, size_t chunk_size)
            : element_size(elem_size), fixed_chunk_size(chunk_size) {}

        void allocate_new_chunk() {
            size_t bytes = fixed_chunk_size * element_size;
            void* mem = ::operator new(bytes);
            chunks.push_back(mem);

            char* base = static_cast<char*>(mem);
            for (size_t i = 0; i < fixed_chunk_size; ++i)
                freelist.push_back(base + i * element_size);
        }

        void* allocate_block() {
            if (freelist.empty())
                allocate_new_chunk();
            void* p = freelist.back();
            freelist.pop_back();
            return p;
        }

        bool pointer_in_chunks(void* p) const noexcept {
            char* ptr = static_cast<char*>(p);
            for (void* chunk : chunks) {
                char* base = static_cast<char*>(chunk);
                char* end  = base + fixed_chunk_size * element_size;
                if (ptr >= base && ptr < end)
                    return true;
            }
            return false;
        }

        size_t element_size;
        size_t fixed_chunk_size;
        std::vector<void*> chunks;
        std::vector<void*> freelist;

        ~PoolState() {
            for (void* chunk : chunks)
                ::operator delete(chunk);
        }
    };

public:
    using value_type = T;

    PoolAllocator() noexcept
        : chunk_size(4), state(std::make_shared<PoolState>(sizeof(T), 4)) {}

    explicit PoolAllocator(std::size_t chunk_size)
        : chunk_size(chunk_size), state(std::make_shared<PoolState>(sizeof(T), chunk_size)) {}

    // Конструктор копирования для того же типа
    PoolAllocator(const PoolAllocator&) noexcept = default;
    PoolAllocator& operator=(const PoolAllocator&) noexcept = default;

    // Конструктор для rebind
    template<typename U>
    PoolAllocator(const PoolAllocator<U>& other)
        : chunk_size(other.get_chunk_size()), 
          state(std::make_shared<PoolState>(sizeof(T), other.get_chunk_size())) {}

    T* allocate(std::size_t n) {
        if (n != 1) {
            return static_cast<T*>(::operator new(n * sizeof(T)));
        }
        return static_cast<T*>(state->allocate_block());
    }

    void deallocate(T* p, std::size_t n) noexcept {
        if (n == 1 && state->pointer_in_chunks(p)) {
            state->freelist.push_back(p);
            return;
        }
        ::operator delete(p);
    }

    template<class U>
    struct rebind { using other = PoolAllocator<U>; };

    // Метод для получения chunk_size (для дружественных аллокаторов)
    std::size_t get_chunk_size() const noexcept { return chunk_size; }

private:
    std::size_t chunk_size;
    std::shared_ptr<PoolState> state;

    // Объявляем дружественность
    template<typename U> friend class PoolAllocator;
};

// Операторы сравнения
template<typename T>
bool operator==(const PoolAllocator<T>& a, const PoolAllocator<T>& b) {
    return a.get_chunk_size() == b.get_chunk_size(); // или сравнение state, если нужно
}

template<typename T>
bool operator!=(const PoolAllocator<T>& a, const PoolAllocator<T>& b) {
    return !(a == b);
}