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
        m_block = nullptr;
    }

    explicit BasicRc([[maybe_unused]] T* ptr) {
        RC_TODO();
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
