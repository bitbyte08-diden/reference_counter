#pragma once

#include <atomic>
#include <cstddef>
#include <utility>

#include <cstdio>
#include <cstdlib>

namespace lab::detail {

[[noreturn]] inline void unimplemented(const char* file, int line, const char* function) noexcept {
    std::fprintf(stderr, "[ TODO ] %s:%d  %s()\n", file, line, function);
    std::fflush(stderr);
    std::_Exit(EXIT_FAILURE);
}

}  // namespace lab::detail

#define RC_TODO() ::lab::detail::unimplemented(__FILE__, __LINE__, __func__)

namespace lab {

class ReferenceCounter {
public:
    ReferenceCounter() noexcept;

    ReferenceCounter(const ReferenceCounter&) = delete;
    ReferenceCounter& operator=(const ReferenceCounter&) = delete;

    void retain() noexcept;
    bool release() noexcept;

    [[nodiscard]] std::size_t count() const noexcept;

private:
    std::size_t count_;
};

class AtomicReferenceCounter {
public:
    AtomicReferenceCounter() noexcept;

    AtomicReferenceCounter(const AtomicReferenceCounter&) = delete;
    AtomicReferenceCounter& operator=(const AtomicReferenceCounter&) = delete;

    void retain() noexcept;
    bool release() noexcept;

    [[nodiscard]] std::size_t count() const noexcept;

private:
    std::atomic<std::size_t> count_;
};

template <typename T, typename Counter>
class BasicRc {
public:
    BasicRc() noexcept {
        // RC_TODO();
        // 빈 핸들을 만듭니다. ( nullptr )
        m_block = nullptr;
    }

    explicit BasicRc([[maybe_unused]] T* ptr) {
        // RC_TODO();
        // ptr이 유효한 메모리를 가리킨다면
        if (ptr) {
            // ptr을 소유하는 ControlBlock을 생성합니다.
            m_block = new ControlBlock {
                ptr,
                Counter()
            };
            // 이때 소유자 수는 1입니다.
            m_block->refs.retain();
        } else BasicRc(); // ptr이 nullptr이라면 빈 핸들을 만듭니다. ( 이때는 기본 생성자를 호출합니다. )
    }

    ~BasicRc() noexcept {
        RC_TODO();
    }

    void reset() noexcept {
        RC_TODO();
    }

    [[nodiscard]] std::size_t use_count() const noexcept {
        RC_TODO();
    }

    [[nodiscard]] T* get() const noexcept {
        RC_TODO();
    }

    explicit operator bool() const noexcept {
        RC_TODO();
    }

    T& operator*() const noexcept {
        RC_TODO();
    }

    T* operator->() const noexcept {
        RC_TODO();
    }

    BasicRc([[maybe_unused]] const BasicRc& other) noexcept {
        RC_TODO();
    }

    BasicRc& operator=([[maybe_unused]] const BasicRc& other) noexcept {
        RC_TODO();
    }

    BasicRc([[maybe_unused]] BasicRc&& other) noexcept {
        RC_TODO();
    }

    BasicRc& operator=([[maybe_unused]] BasicRc&& other) noexcept {
        RC_TODO();
    }

private:
    struct ControlBlock {
        T* ptr;
        Counter refs;
    };

    ControlBlock* m_block;
};

template <typename T>
using Rc = BasicRc<T, ReferenceCounter>;

template <typename T>
using Arc = BasicRc<T, AtomicReferenceCounter>;

}  // namespace lab
