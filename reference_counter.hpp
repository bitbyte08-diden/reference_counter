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

    explicit BasicRc(T* ptr) {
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
        } else {
            // ptr이 nullptr이라면 빈 핸들을 만듭니다.
            m_block = nullptr;
        }
    }

    ~BasicRc() noexcept {
        // RC_TODO();
        reset();
    }

    void reset() noexcept {
        // RC_TODO();
        if (!m_block) return;
        if (m_block->refs.release()) {
            delete m_block->ptr;
            delete m_block;
        }
        m_block = nullptr;
    }

    [[nodiscard]] std::size_t use_count() const noexcept {
        // RC_TODO();
        // 핸들이 ControlBlock을 소유 중이라면
        if (m_block) return m_block->refs.count(); // ControlBlock의 소유자 수를 반환합니다.
        return 0; // 빈 핸들이라면 0을 반환합니다.
    }

    [[nodiscard]] T* get() const noexcept {
        // RC_TODO();
        // 핸들이 ControlBlock을 소유 중이라면
        if (m_block) return m_block->ptr; // ControlBlock이 가리키는 ptr의 주소를 반환합니다.
        return nullptr; // 빈 핸들이라면 nullptr을 반환합니다.
    }

    explicit operator bool() const noexcept {
        // RC_TODO();
        // 핸들이 비어있다면 false, 소유중이라면 true를 반환합니다.
        return m_block; // nullptr은 bool로 형변환시 false로 변환됩니다.
    }

    T& operator*() const noexcept {
        // RC_TODO();
        // 객체에 대한 참조를 반환합니다.
        return *m_block->ptr; // ptr의 경우 객체를 가리키는 포인터로, 참조를 반환하기 위해 역참조 연산자를 사용합니다.
    }

    T* operator->() const noexcept {
        // RC_TODO();
        // 객체를 가리키는 포인터를 반환합니다.
        return m_block->ptr; // ptr과 동일합니다.
    }

    BasicRc(const BasicRc& other) noexcept {
        // RC_TODO();
        // 원본 핸들이 ControlBlock을 소유 중이라면
        if (other.m_block) {
            // 새 BasicRc가 원본과 동일한 ControlBlock을 소유합니다.
            m_block = other.m_block;
            // 이때 소유자 수는 1 증가합니다.
            m_block->refs.retain();
        } else {
            // 아니라면 빈 핸들을 생성합니다.
            m_block = nullptr;
        }
    }

    BasicRc& operator=([[maybe_unused]] const BasicRc& other) noexcept {
        // RC_TODO();
        // 자기 자신을 대입하려 시도할 때, ControlBlock이 해제되는걸 방지합니다.
        if (this == &other) return *this;
        // 기존에 자신이 가지고 있던 ControlBlock의 소유권을 해제합니다.
        reset();
        // 원본 핸들이 ControlBlock을 소유 중이라면
        if (other.m_block) {
            // 새 BasicRc가 원본과 동일한 ControlBlock을 소유합니다.
            m_block = other.m_block;
            // 이때 소유자 수는 1 증가합니다.
            m_block->refs.retain();
        } else {
            // 아니라면 빈 핸들을 생성합니다.
            m_block = nullptr;
        }
        // 대입 연산자 오버로딩이므로 자신의 역참조를 반환합니다.
        return *this;
    }

    BasicRc([[maybe_unused]] BasicRc&& other) noexcept {
        // RC_TODO();
        // BasicRc를 우측값 참조로 받았기 때문에 그 소유권을 자신의 m_block으로 이동시킵니다.
        m_block = std::move(other.m_block);
        // other.m_block은 빈 핸들을 가리키게 하여 소유권을 완전히 이동시킵니다.
        other.m_block = nullptr;
    }

    BasicRc& operator=([[maybe_unused]] BasicRc&& other) noexcept {
        // RC_TODO();
        // 자기 자신을 대입하려 시도할 때, ControlBlock이 해제되는걸 방지합니다.
        if (this == &other) return *this;
        // 기존에 자신이 가지고 있던 ControlBlock의 소유권을 해제합니다.
        reset();
        // BasicRc를 우측값 참조로 받았기 때문에 그 소유권을 자신의 m_block으로 이동시킵니다.
        m_block = std::move(other.m_block);
        // other.m_block은 빈 핸들을 가리키게 하여 소유권을 완전히 이동시킵니다.
        other.m_block = nullptr;
        // 대입 연산자 오버로딩이므로 자신의 역참조를 반환합니다.
        return *this;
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
