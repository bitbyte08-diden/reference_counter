#include "reference_counter.hpp"

namespace lab {

ReferenceCounter::ReferenceCounter() noexcept {
    // RC_TODO();
    // 소유자 수를 0으로 초기화합니다.
    count_ = 0;
}

void ReferenceCounter::retain() noexcept {
    // RC_TODO();
    // 소유자 수를 1 증가시킵니다.
    count_++;
}

bool ReferenceCounter::release() noexcept {
    // RC_TODO();
    // 소유자 수가 1 이상이라면
    if (count_) return !--count_; // 소유자 수를 1 감소시킵니다. ( 1에서 0으로 줄어들면 참을 반환 )
    // 소유자 수가 0이라면 0을 유지합니다.
    return false;
}

std::size_t ReferenceCounter::count() const noexcept {
    // RC_TODO();
    // 소유자 수를 상수로 반환합니다.
    return count_;
}


AtomicReferenceCounter::AtomicReferenceCounter() noexcept {
    // RC_TODO();
    // 원자 카운터를 0으로 초기화합니다.
    count_ = 0;
}

void AtomicReferenceCounter::retain() noexcept {
    // RC_TODO();
    // 원자 카운터를 1 증가 시킵니다. ( 이때 원자성 보장을 위해 += 연산자를 사용합니다.  fetch_add() 도 가능합니다. )
    count_ += 1;
}

bool AtomicReferenceCounter::release() noexcept {
    // RC_TODO();
    // 초기 기준이 되는 count를 약한 order로 받아옵니다.
    auto count = count_.load(std::memory_order_relaxed);
    // count가 count-1을 만족할 때 까지 compare_exchange_weak을 반복합니다. 성공하면 true, 실패하면 false를 반환 후 count를 다시 받아옵니다.
    // 마지막에 실패한 이후 count가 0이라면 중단합니다.
    // compare_exchange_strong도 가능합니다. 하지만 다시 계산하는 비용이 검증 비용보다 저렴하기 때문에 compare_exchange_weak를 사용합니다.
    while (count && !count_.compare_exchange_weak(count, count-1, std::memory_order_acq_rel, std::memory_order_relaxed)) {}
    // 성공하면 count를 받아오지 않기 때문에 ( 무조건 성공한 연산의 이전 값 ) count가 1이라면 count_ 가 0임을 보장할 수 있습니다.
    // 따라서 다음과 같은 조건으로 반환합니다.
    return count == 1;
}

std::size_t AtomicReferenceCounter::count() const noexcept {
    // RC_TODO();
    // 원자 카운터의 현재 값을 반환합니다.
    return count_.load(std::memory_order_relaxed);
}

}  // namespace lab

// Do not modify the code below. It is used for testing your implementation.

#if defined(LAB_TEST_RC) && defined(LAB_TEST_ARC)
#error "Choose exactly one test suite."
#endif

#if defined(LAB_TEST_RC) || defined(LAB_TEST_ARC)

#include <cstdlib>
#include <iostream>
#include <new>
#include <string_view>
#include <type_traits>
#include <vector>

#if defined(LAB_TEST_ARC)
#include <array>
#include <condition_variable>
#include <mutex>
#include <thread>
#endif

#if defined(LAB_TEST_RC)

namespace {
std::ptrdiff_t outstanding = 0;
}

namespace test {

std::ptrdiff_t outstanding_allocations() noexcept {
    return outstanding;
}

}  // namespace test

void* operator new(std::size_t size) {
    if (void* ptr = std::malloc(size == 0 ? 1 : size)) {
        ++outstanding;
        return ptr;
    }

    throw std::bad_alloc{};
}

void operator delete(void* ptr) noexcept {
    if (ptr != nullptr) {
        --outstanding;
        std::free(ptr);
    }
}

void operator delete(void* ptr, std::size_t) noexcept {
    ::operator delete(ptr);
}

#endif

namespace test {

struct Case {
    std::string_view name;
    void (*run)();
};

inline std::vector<Case>& cases() {
    static std::vector<Case> all;
    return all;
}

struct Register {
    Register(std::string_view name, void (*run)()) {
        cases().push_back({name, run});
    }
};

[[noreturn]] inline void fail(const char* file, int line, const char* expression) {
    std::cerr << file << ':' << line << "  CHECK failed: " << expression << '\n';
    std::exit(EXIT_FAILURE);
}

template <typename A, typename B>
void equal(const A& actual, const B& expected, const char* file, int line, const char* expression) {
    if (!(actual == expected)) {
        std::cerr << std::boolalpha << "  expected: " << expected << "\n  actual:   " << actual << '\n';
        fail(file, line, expression);
    }
}

}  // namespace test

#define TEST_CASE(name)                                       \
    static void name();                                       \
    static const test::Register register_##name(#name, &name); \
    static void name()

#define CHECK(expr) \
    do { if (!(expr)) test::fail(__FILE__, __LINE__, #expr); } while (false)

#define CHECK_EQ(actual, expected) \
    test::equal((actual), (expected), __FILE__, __LINE__, #actual " == " #expected)

int main(int argc, char** argv) {
    if (argc > 2) {
        std::cerr << "Usage: <test executable> [test_name]\n";
        return EXIT_FAILURE;
    }

    int passed = 0;
    for (const auto& item : test::cases()) {
        if (argc == 2 && item.name != argv[1]) {
            continue;
        }

        std::cout << "[ RUN  ] " << item.name << std::endl;

#if defined(LAB_TEST_RC)
        const auto before = test::outstanding_allocations();
#endif

        item.run();

#if defined(LAB_TEST_RC)
        const auto delta = test::outstanding_allocations() - before;
        if (delta != 0) {
            std::cerr << "[ FAIL ] Unbalanced new/delete: " << delta
                      << " (expected 0). Check the object and the control block.\n";
            return EXIT_FAILURE;
        }
#endif

        ++passed;
        std::cout << "[ PASS ] " << item.name << '\n';
    }

    if (passed == 0) {
        std::cerr << "No matching test. Check the test name.\n";
        return EXIT_FAILURE;
    }

    std::cout << passed << " test(s) passed.\n";
    return EXIT_SUCCESS;
}

namespace {

#if defined(LAB_TEST_ARC)
using Counter = lab::AtomicReferenceCounter;

template <typename T>
using Handle = lab::Arc<T>;
#else
using Counter = lab::ReferenceCounter;

template <typename T>
using Handle = lab::Rc<T>;
#endif

static_assert(!std::is_same_v<lab::Rc<int>, lab::Arc<int>>);
static_assert(!std::is_constructible_v<lab::Arc<int>, lab::Rc<int>>);

struct Tracked {
    explicit Tracked(int& log, int initial = 0) : destroyed(log), value(initial) {}
    ~Tracked() { ++destroyed; }

    Tracked(const Tracked&) = delete;
    Tracked& operator=(const Tracked&) = delete;

    int& destroyed;
    int value;
};

template <typename T>
void check_empty(const Handle<T>& owner) {
    CHECK_EQ(owner.get(), nullptr);
    CHECK_EQ(owner.use_count(), 0u);
    CHECK(!owner);
}

static_assert(!std::is_copy_constructible_v<Counter>);
static_assert(!std::is_copy_assignable_v<Counter>);

static_assert(std::is_nothrow_move_constructible_v<Handle<int>>);
static_assert(std::is_nothrow_move_assignable_v<Handle<int>>);

static_assert(!std::is_convertible_v<int*, Handle<int>>);
static_assert(!std::is_convertible_v<Handle<int>, bool>);

// Step 1 | State changes of the counter itself
TEST_CASE(s1_initial_zero) {
    const Counter counter;
    CHECK_EQ(counter.count(), 0u);
}

TEST_CASE(s1_retain_counts) {
    Counter counter;

    for (std::size_t i = 1; i <= 1000; ++i) {
        counter.retain();
        CHECK_EQ(counter.count(), i);
    }
}

TEST_CASE(s1_last_release) {
    Counter counter;
    counter.retain();
    counter.retain();

    CHECK_EQ(counter.release(), false);
    CHECK_EQ(counter.count(), 1u);

    CHECK_EQ(counter.release(), true);
    CHECK_EQ(counter.count(), 0u);
}

TEST_CASE(s1_zero_and_reuse) {
    Counter counter;

    for (int i = 0; i < 3; ++i) {
        CHECK_EQ(counter.release(), false);
        CHECK_EQ(counter.count(), 0u);

        counter.retain();
        CHECK_EQ(counter.count(), 1u);

        CHECK_EQ(counter.release(), true);
        CHECK_EQ(counter.count(), 0u);
    }
}

TEST_CASE(s1_independent) {
    Counter first;
    Counter second;

    first.retain();
    first.retain();
    second.retain();

    CHECK_EQ(first.count(), 2u);
    CHECK_EQ(second.count(), 1u);

    CHECK_EQ(second.release(), true);
    CHECK_EQ(first.count(), 2u);
    CHECK_EQ(second.count(), 0u);
}

// Step 2 | Empty handle, sole ownership, observation and release
TEST_CASE(s2_empty) {
    const Handle<int> empty;
    check_empty(empty);
}

TEST_CASE(s2_null_pointer) {
    Handle<int> owner(nullptr);
    check_empty(owner);

    owner.reset();
    check_empty(owner);
}

TEST_CASE(s2_sole_owner) {
    int* raw = new int(42);
    const Handle<int> owner(raw);

    CHECK_EQ(owner.get(), raw);
    CHECK_EQ(owner.use_count(), 1u);
    CHECK(owner);
    CHECK_EQ(*owner, 42);

    *owner = 7;
    CHECK_EQ(*raw, 7);

    *owner = 0;
    CHECK(owner);
    CHECK_EQ(owner.use_count(), 1u);
}

TEST_CASE(s2_access) {
    int destroyed = 0;
    auto* raw = new Tracked(destroyed, 10);
    const Handle<Tracked> owner(raw);

    CHECK_EQ(owner.get(), raw);
    CHECK_EQ(owner.operator->(), raw);
    CHECK_EQ(&*owner, raw);

    owner->value += 5;
    CHECK_EQ((*owner).value, 15);
    CHECK_EQ(owner.use_count(), 1u);
    CHECK_EQ(destroyed, 0);
}

TEST_CASE(s2_reset) {
    int destroyed = 0;

    {
        Handle<Tracked> owner(new Tracked(destroyed));

        owner.reset();
        check_empty(owner);
        CHECK_EQ(destroyed, 1);

        owner.reset();
        CHECK_EQ(destroyed, 1);
    }

    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s2_scope_exit) {
    int destroyed = 0;

    {
        Handle<Tracked> owner(new Tracked(destroyed));
        CHECK_EQ(destroyed, 0);
        CHECK_EQ(owner.use_count(), 1u);
    }

    CHECK_EQ(destroyed, 1);
}

// Step 3 | Two copied handles observe the same object.
TEST_CASE(s3_shared_address) {
    int destroyed = 0;
    const Handle<Tracked> a(new Tracked(destroyed, 2));
    Handle<Tracked> b(a);

    CHECK_EQ(a.use_count(), 2u);
    CHECK_EQ(b.use_count(), 2u);
    CHECK_EQ(b.get(), a.get());
    CHECK(a);

    b->value *= 4;
    CHECK_EQ(a->value, 8);
    CHECK_EQ(destroyed, 0);
}

TEST_CASE(s3_copy_empty) {
    const Handle<int> empty;
    Handle<int> copy = empty;

    check_empty(copy);
    check_empty(empty);
}

TEST_CASE(s3_nested_lifetime) {
    int destroyed = 0;

    {
        Handle<Tracked> a(new Tracked(destroyed));

        {
            Handle<Tracked> b(a);
            Handle<Tracked> c(b);
            CHECK_EQ(a.use_count(), 3u);

            b.reset();
            check_empty(b);
            CHECK_EQ(c.use_count(), 2u);
            CHECK_EQ(destroyed, 0);
        }

        CHECK_EQ(a.use_count(), 1u);
        CHECK_EQ(destroyed, 0);
    }

    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s3_survives_original) {
    int destroyed = 0;
    Handle<Tracked> survivor;

    {
        Handle<Tracked> source(new Tracked(destroyed, 23));
        survivor = source;
        CHECK_EQ(source.use_count(), 2u);
        CHECK_EQ(source.get(), survivor.get());
    }

    CHECK_EQ(destroyed, 0);
    CHECK_EQ(survivor.use_count(), 1u);
    CHECK_EQ(survivor->value, 23);

    survivor.reset();
    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s3_copy_assign) {
    int old_destroyed = 0;
    int new_destroyed = 0;

    {
        Handle<Tracked> target(new Tracked(old_destroyed));
        const Handle<Tracked> source(new Tracked(new_destroyed));

        Handle<Tracked>& result = (target = source);
        CHECK_EQ(&result, &target);
        CHECK_EQ(old_destroyed, 1);
        CHECK_EQ(new_destroyed, 0);
        CHECK_EQ(target.get(), source.get());
        CHECK_EQ(source.use_count(), 2u);
        CHECK_EQ(target.use_count(), 2u);
    }

    CHECK_EQ(old_destroyed, 1);
    CHECK_EQ(new_destroyed, 1);
}

TEST_CASE(s3_copy_from_empty) {
    int destroyed = 0;
    Handle<Tracked> target(new Tracked(destroyed));
    const Handle<Tracked> empty;

    target = empty;
    CHECK_EQ(destroyed, 1);
    check_empty(target);
    check_empty(empty);

    target = empty;
    check_empty(target);
}

// Step 4 | After moving, the original is empty and the existing ownership is transferred to the target.
TEST_CASE(s4_move_construct) {
    int destroyed = 0;

    {
        Handle<Tracked> source(new Tracked(destroyed, 37));
        auto* raw = source.get();

        Handle<Tracked> target(std::move(source));
        check_empty(source);
        CHECK_EQ(target.get(), raw);
        CHECK_EQ(target.use_count(), 1u);
        CHECK_EQ(destroyed, 0);
        CHECK_EQ(target->value, 37);
    }

    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s4_move_empty) {
    Handle<int> source;
    Handle<int> target(std::move(source));
    check_empty(source);
    check_empty(target);

    target = std::move(source);
    check_empty(source);
    check_empty(target);
}

TEST_CASE(s4_move_assign) {
    int old_destroyed = 0;
    int new_destroyed = 0;

    {
        Handle<Tracked> target(new Tracked(old_destroyed));
        Handle<Tracked> source(new Tracked(new_destroyed));
        auto* raw = source.get();

        Handle<Tracked>& result = (target = std::move(source));
        CHECK_EQ(&result, &target);
        CHECK_EQ(old_destroyed, 1);
        CHECK_EQ(new_destroyed, 0);
        check_empty(source);
        CHECK_EQ(target.get(), raw);
        CHECK_EQ(target.use_count(), 1u);
    }

    CHECK_EQ(old_destroyed, 1);
    CHECK_EQ(new_destroyed, 1);
}

TEST_CASE(s4_move_from_empty) {
    int destroyed = 0;
    Handle<Tracked> target(new Tracked(destroyed));
    Handle<Tracked> empty;

    target = std::move(empty);
    CHECK_EQ(destroyed, 1);
    check_empty(target);
    check_empty(empty);
}

TEST_CASE(s4_move_one_of_many) {
    int destroyed = 0;
    Handle<Tracked> a(new Tracked(destroyed, 9));
    Handle<Tracked> b(a);

    Handle<Tracked> c(std::move(b));
    check_empty(b);
    CHECK_EQ(c.get(), a.get());
    CHECK_EQ(a.use_count(), 2u);
    CHECK_EQ(c.use_count(), 2u);

    Handle<Tracked> d;
    d = std::move(c);
    check_empty(c);
    CHECK_EQ(d.get(), a.get());
    CHECK_EQ(d.use_count(), 2u);

    a.reset();
    CHECK_EQ(destroyed, 0);
    CHECK_EQ(d.use_count(), 1u);
    CHECK_EQ(d->value, 9);

    d.reset();
    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s4_reuse_after_move) {
    Handle<int> source(new int(5));
    Handle<int> first(std::move(source));

    source.reset();
    source = Handle<int>(new int(8));

    CHECK_EQ(source.use_count(), 1u);
    CHECK_EQ(first.use_count(), 1u);
    CHECK_EQ(*source, 8);
    CHECK_EQ(*first, 5);
}

// Step 5 | Self-assignment, separate handles sharing the same object, and compound operations
TEST_CASE(s5_self_copy) {
    int destroyed = 0;

    {
        Handle<Tracked> a(new Tracked(destroyed));
        auto* raw = a.get();
        const auto& alias = a;

        a = alias;
        CHECK_EQ(destroyed, 0);
        CHECK_EQ(a.get(), raw);
        CHECK_EQ(a.use_count(), 1u);
    }

    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s5_self_move) {
    int destroyed = 0;

    {
        Handle<Tracked> a(new Tracked(destroyed));
        auto* raw = a.get();
        auto& alias = a;

        a = std::move(alias);
        CHECK_EQ(destroyed, 0);
        CHECK_EQ(a.get(), raw);
        CHECK_EQ(a.use_count(), 1u);
    }

    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s5_same_block_copy) {
    int destroyed = 0;

    {
        Handle<Tracked> a(new Tracked(destroyed));
        Handle<Tracked> b(a);

        a = b;
        CHECK_EQ(destroyed, 0);
        CHECK_EQ(a.get(), b.get());
        CHECK_EQ(a.use_count(), 2u);
        CHECK_EQ(b.use_count(), 2u);
    }

    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s5_same_block_move) {
    int destroyed = 0;

    {
        Handle<Tracked> a(new Tracked(destroyed));
        Handle<Tracked> b(a);
        auto* raw = a.get();

        a = std::move(b);
        check_empty(b);
        CHECK_EQ(destroyed, 0);
        CHECK_EQ(a.get(), raw);
        CHECK_EQ(a.use_count(), 1u);
    }

    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s5_chained_assignment) {
    Handle<int> a;
    Handle<int> b;
    Handle<int> c(new int(91));

    a = b = c;
    CHECK_EQ(a.get(), c.get());
    CHECK_EQ(b.get(), c.get());
    CHECK_EQ(c.use_count(), 3u);

    a.reset();
    b.reset();
    CHECK_EQ(c.use_count(), 1u);
    CHECK_EQ(*c, 91);
}

TEST_CASE(s5_vector) {
    int destroyed = 0;
    Handle<Tracked> original(new Tracked(destroyed, 100));
    std::vector<Handle<Tracked>> copies;

    for (std::size_t i = 0; i < 64; ++i) {
        copies.push_back(original);
        CHECK_EQ(original.use_count(), i + 2);
    }

    original.reset();
    CHECK_EQ(destroyed, 0);

    copies.erase(copies.begin(), copies.begin() + 60);
    CHECK_EQ(copies.front().use_count(), 4u);
    CHECK_EQ(copies.back()->value, 100);

    copies.clear();
    CHECK_EQ(destroyed, 1);
}

TEST_CASE(s5_two_resources) {
    int first_destroyed = 0;
    int second_destroyed = 0;

    Handle<Tracked> a(new Tracked(first_destroyed, 10));
    Handle<Tracked> b(a);
    Handle<Tracked> c(new Tracked(second_destroyed, 20));
    Handle<Tracked> d(c);

    a = c;
    CHECK_EQ(first_destroyed, 0);
    CHECK_EQ(b.use_count(), 1u);
    CHECK_EQ(d.use_count(), 3u);

    c = std::move(b);
    check_empty(b);
    CHECK_EQ(second_destroyed, 0);
    CHECK_EQ(a.use_count(), 2u);
    CHECK_EQ(c.use_count(), 1u);
    CHECK_EQ(c->value, 10);

    d.reset();
    CHECK_EQ(a.use_count(), 1u);
    CHECK_EQ(a->value, 20);

    c.reset();
    CHECK_EQ(first_destroyed, 1);
    CHECK_EQ(second_destroyed, 0);

    a.reset();
    CHECK_EQ(second_destroyed, 1);
}

#if defined(LAB_TEST_ARC)

// Step 6 | Manage ownership together across multiple threads.
constexpr std::size_t worker_count = 8;
constexpr std::size_t repetitions = 4000;

template <typename Work, typename Ready>
void run_workers(Work work, Ready on_ready) {
    std::mutex mutex;
    std::condition_variable cv;
    std::size_t waiting = 0;
    bool start = false;

    std::array<std::thread, worker_count> workers;
    for (std::size_t i = 0; i < worker_count; ++i) {
        workers[i] = std::thread([&, i] {
            {
                std::unique_lock<std::mutex> lock(mutex);
                ++waiting;
                cv.notify_all();
                cv.wait(lock, [&] { return start; });
            }

            work(i);
        });
    }

    {
        std::unique_lock<std::mutex> lock(mutex);
        cv.wait(lock, [&] { return waiting == worker_count; });
        on_ready();
        start = true;
    }
    cv.notify_all();

    for (auto& worker : workers) {
        worker.join();
    }
}

template <typename Work>
void run_workers(Work work) {
    run_workers(work, [] {});
}

TEST_CASE(s6_concurrent_retain) {
    lab::AtomicReferenceCounter counter;

    run_workers([&](std::size_t) {
        for (std::size_t n = 0; n < repetitions; ++n) {
            counter.retain();
        }
    });

    CHECK_EQ(counter.count(), worker_count * repetitions);
}

TEST_CASE(s6_concurrent_release) {
    lab::AtomicReferenceCounter counter;
    for (std::size_t n = 0; n < worker_count * repetitions; ++n) {
        counter.retain();
    }

    std::atomic<int> last{0};
    run_workers([&](std::size_t) {
        for (std::size_t n = 0; n < repetitions; ++n) {
            if (counter.release()) {
                ++last;
            }
        }
    });

    CHECK_EQ(counter.count(), 0u);
    CHECK_EQ(last.load(), 1);
}

TEST_CASE(s6_competing_last_release) {
    lab::AtomicReferenceCounter counter;
    counter.retain();
    std::atomic<int> last{0};

    run_workers([&](std::size_t) {
        if (counter.release()) {
            ++last;
        }
    });

    CHECK_EQ(last.load(), 1);
    CHECK_EQ(counter.count(), 0u);
    CHECK(!counter.release());

    counter.retain();
    CHECK_EQ(counter.count(), 1u);
    CHECK(counter.release());
}

TEST_CASE(s6_mixed_counter_operations) {
    lab::AtomicReferenceCounter counter;
    counter.retain();
    std::atomic<int> premature{0};

    run_workers([&](std::size_t) {
        for (std::size_t n = 0; n < repetitions; ++n) {
            counter.retain();
            if (counter.release()) {
                ++premature;
            }
        }
    });

    CHECK_EQ(premature.load(), 0);
    CHECK_EQ(counter.count(), 1u);
    CHECK(counter.release());
}

struct ThreadTracked {
    explicit ThreadTracked(std::atomic<int>& log) : destroyed(log) {}
    ~ThreadTracked() { ++destroyed; }

    ThreadTracked(const ThreadTracked&) = delete;
    ThreadTracked& operator=(const ThreadTracked&) = delete;

    std::atomic<int>& destroyed;
    const int value = 42;
};

TEST_CASE(s6_shared_lifetime) {
    std::atomic<int> destroyed{0};
    lab::Arc<ThreadTracked> original(new ThreadTracked(destroyed));
    std::array<lab::Arc<ThreadTracked>, worker_count> owners;
    owners.fill(original);

    std::size_t before = 0;
    std::size_t after = 0;
    int early = 0;
    std::array<bool, worker_count> valid{};

    run_workers([&](std::size_t i) {
        valid[i] = owners[i] && owners[i]->value == 42;
        owners[i].reset();
    }, [&] {
        before = original.use_count();
        original.reset();
        after = owners[0].use_count();
        early = destroyed.load();
    });

    CHECK_EQ(before, worker_count + 1);
    CHECK_EQ(after, worker_count);
    CHECK_EQ(early, 0);
    CHECK_EQ(destroyed.load(), 1);

    for (bool ok : valid) {
        CHECK(ok);
    }
}

TEST_CASE(s6_handle_contention) {
    std::atomic<int> destroyed{0};
    lab::Arc<ThreadTracked> original(new ThreadTracked(destroyed));
    std::array<lab::Arc<ThreadTracked>, worker_count> owners;
    owners.fill(original);
    std::array<bool, worker_count> valid{};

    run_workers([&](std::size_t i) {
        const auto& local = owners[i];

        for (std::size_t n = 0; n < repetitions; ++n) {
            auto copy = local;
            auto moved = std::move(copy);
            lab::Arc<ThreadTracked> target;
            target = local;
            target = std::move(moved);

            if (copy || moved || !target || target.get() != local.get()) {
                return;
            }
            target.reset();
        }

        valid[i] = true;
    });

    for (bool ok : valid) {
        CHECK(ok);
    }
    CHECK_EQ(original.use_count(), worker_count + 1);

    owners.fill(lab::Arc<ThreadTracked>{});
    CHECK_EQ(original.use_count(), 1u);
    CHECK_EQ(destroyed.load(), 0);

    original.reset();
    CHECK_EQ(destroyed.load(), 1);
}

#endif  // LAB_TEST_ARC

}  // namespace

#endif  // LAB_TEST_RC || LAB_TEST_ARC
