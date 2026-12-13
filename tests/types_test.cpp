// TypeTests_1.3 (SafetyNet_1): today's behaviour
// of the types consumers rely on, recorded before Modernize_4 rewrites them, so
// each change there is a visible, deliberate edit to an expectation here.
//
// Not tested, because they cannot be called: IrisCore.hpp declares
// Buffer_change_strength, which nothing defines, and Buffer_write_into_buffer
// with a signature src/IrisBuffer.cpp does not define (it defines a
// (Buffer&, size_t&) overload). Both are fixed in RuntimeLibraries_4.5.
#include <IrisFileTypes.hpp>
#include <IrisSlideTypes.hpp>
#include <IrisCore.hpp>
#include <IrisAsync.hpp>
#include <IrisBuffer.hpp>
#include <IrisMemory.hpp>
#include <IrisQueue.hpp>

#include <catch2/catch_test_macros.hpp>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX  // windows.h's min and max macros would break std::numeric_limits<T>::max()
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <source_location>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <thread>
#include <vector>

// ResultRedesigned_4.1 (ResultShapeQuestion_3, decided 2026-11-12): a scoped
// severity, the project the error belongs to, that project's own code, a
// message carrying the offending value, and where it was made; checked by name,
// with no conversion to bool.
namespace {
enum class ProbeError : std::uint32_t { BAD_ENCODING = 7 };
}

TEST_CASE("Result: a default Result fails safe", "[Result]") {
    const Iris::Result unassigned;
    CHECK(unassigned.failed());
    CHECK_FALSE(unassigned.succeeded());
    CHECK(unassigned.severity == Iris::Severity::FAILURE);
}

TEST_CASE("Result: success, warning and failure carry their domain and code", "[Result]") {
    const Iris::Result ok = Iris::Result::success();
    CHECK(ok.succeeded());
    CHECK_FALSE(ok.is_warning());

    const Iris::Result warned = Iris::Result::warning(Iris::Domain::IRIS_CORE, ProbeError::BAD_ENCODING, "slow path");
    CHECK(warned.succeeded());
    CHECK(warned.is_warning());
    CHECK(warned.domain == Iris::Domain::IRIS_CORE);
    CHECK(warned.code == 7);

    const Iris::Result failed =
        Iris::Result::failure(Iris::Domain::IRIS_SLIDE, ProbeError::BAD_ENCODING, "unknown encoding: 7");
    CHECK(failed.failed());
    CHECK_FALSE(failed.is_warning());
    CHECK(failed.message == "unknown encoding: 7");
    CHECK(failed.code_as<ProbeError>() == ProbeError::BAD_ENCODING);
}

TEST_CASE("Result: records the file and line where it was made", "[Result][Vocabulary_06]") {
    const std::uint_least32_t line = std::source_location::current().line();
    const Iris::Result failed = Iris::Result::failure(Iris::Domain::IRIS_CORE, ProbeError::BAD_ENCODING, "x");
    CHECK(failed.where.line == line + 1);
    CHECK(std::string_view(failed.where.file).ends_with("types_test.cpp"));
    const Iris::Result made = Iris::Result::success();
    CHECK(made.where.line == line + 4);
}

TEST_CASE("Result: where holds a file and a line only", "[Result][Vocabulary_06]") {
    // ResultLocationFileAndLine_4.16: the place of failure is the file and the
    // line alone; std::source_location also records the calling function's
    // full signature, which every binary that makes a Result then carries.
    STATIC_REQUIRE(std::is_same_v<decltype(Iris::Result::where), Iris::Location>);
    STATIC_REQUIRE(std::is_same_v<decltype(Iris::Location::file), const char*>);
    STATIC_REQUIRE(std::is_same_v<decltype(Iris::Location::line), std::uint32_t>);
    const Iris::Result unset;
    CHECK(std::string_view(unset.where.file).empty());
    CHECK(unset.where.line == 0);
}

TEST_CASE("Result: is checked by name, never converted to bool", "[Result]") {
    STATIC_REQUIRE_FALSE(std::is_convertible_v<Iris::Result, bool>);
    STATIC_REQUIRE_FALSE(std::is_constructible_v<bool, Iris::Result>);
    STATIC_REQUIRE(noexcept(std::declval<const Iris::Result&>().succeeded()));
    STATIC_REQUIRE(noexcept(std::declval<const Iris::Result&>().failed()));
    STATIC_REQUIRE(std::is_nothrow_default_constructible_v<Iris::Result>);
    STATIC_REQUIRE(std::is_nothrow_move_constructible_v<Iris::Result>);
}

TEST_CASE("Result: Iris-Headers' own failures name their domain and code", "[Result][Memory]") {
    Iris::Memory arena;
    Iris::MemoryCreateInfo info;
    info.capacity = 0;
    const Iris::Result refused = Iris::create_memory(info, arena);
    CHECK(refused.failed());
    CHECK(refused.domain == Iris::Domain::IRIS_HEADERS);
    CHECK(refused.code_as<Iris::HeadersError>() == Iris::HeadersError::MEMORY_INVALID_ARGUMENT);
    CHECK(refused.message.find("capacity is zero") != std::string::npos);
}

TEST_CASE("Result: the codec's failures carry its own domain and code", "[Result]") {
    static_assert(Iris::ResultCode<IrisSlide::SlideError>);
    const Iris::Result result = Iris::Result::failure(Iris::Domain::IRIS_SLIDE,
                                                      IrisSlide::SlideError::FILE_NOT_OPENED, "missing.iris");
    CHECK(result.failed());
    CHECK(result.domain == Iris::Domain::IRIS_SLIDE);
    CHECK(result.code_as<IrisSlide::SlideError>() == IrisSlide::SlideError::FILE_NOT_OPENED);
}

TEST_CASE("Buffer: a strong copy owns its bytes; a weak wrap shares them", "[Buffer]") {
    std::array<char, 4> source{'a', 'b', 'c', 'd'};
    const Iris::Buffer strong = Iris::Copy_strong_buffer_from_data(source.data(), source.size());
    const Iris::Buffer weak = Iris::Wrap_weak_buffer_fom_data(source.data(), source.size());
    source[0] = 'z';

    void* data = nullptr;
    size_t bytes = 0;
    REQUIRE(Iris::Buffer_get_data(strong, data, bytes).succeeded());
    CHECK(bytes == 4);
    CHECK(std::memcmp(data, "abcd", 4) == 0);

    REQUIRE(Iris::Buffer_get_data(weak, data, bytes).succeeded());
    CHECK(data == source.data());
    CHECK(static_cast<const char*>(data)[0] == 'z');
}

// Known defect, found 2026-11-12: append(data, size) grows the capacity, then
// fails because growing the capacity leaves the size unchanged, so an append
// that needs room writes nothing (16 bytes into a 4-byte buffer: size stays 0).
// Expected to fail ([!shouldfail]) until BufferAppendGrows_4.9 fixes it.
TEST_CASE("Buffer: appending past a strong buffer's capacity grows it", "[Buffer][!shouldfail]") {
    const Iris::Buffer buffer = Iris::Create_strong_buffer(4);
    std::array<char, 16> bytes{};
    bytes.fill('q');
    const Iris::Result appended = buffer->append(bytes.data(), bytes.size());
    CHECK(appended.succeeded());
    CHECK(buffer->size() == bytes.size());
}

TEST_CASE("Buffer: a strong buffer created with a size reports it empty", "[Buffer]") {
    const Iris::Buffer buffer = Iris::Create_strong_buffer(64);
    void* data = nullptr;
    size_t bytes = 1;
    REQUIRE(Iris::Buffer_get_data(buffer, data, bytes).succeeded());
    CHECK(bytes == 0);
}

// AsyncRebuilt_4.12: the Iris FIFO holds entries
// by value in fixed segments; a consumer claims an entry by compare-and-swap on
// the entry's own state and moves on when another consumer has it. The pool
// distributes work through that queue with no mutex.
namespace {
/// Counts live instances, so a test can show nothing was leaked or run twice.
struct Counted {
    static inline std::atomic<long> alive{0};
    long value = 0;
    explicit Counted(const long v) noexcept : value(v) { ++alive; }
    Counted(Counted&& other) noexcept : value(other.value) { ++alive; }
    Counted(const Counted&) = delete;
    Counted& operator=(const Counted&) = delete;
    Counted& operator=(Counted&&) = delete;
    ~Counted() { --alive; }
};
/// Entries per segment in the stress tests: small, so segments are exhausted
/// and recycled thousands of times in a short run.
constexpr std::size_t kSmallSegment = 8;
}  // namespace

TEST_CASE("FIFO queue: first in, first out; popping an empty queue returns nothing", "[Queue]") {
    Iris::FIFO::Queue<long, 4> queue;
    Iris::FIFO::Queue<long, 4>::Consumer consumer(queue);
    CHECK_FALSE(consumer.pop().has_value());
    for (long value = 1; value <= 10; ++value) queue.push(value);  // crosses two segment boundaries
    for (long expected = 1; expected <= 10; ++expected) {
        const std::optional<long> popped = consumer.pop();
        REQUIRE(popped.has_value());
        CHECK(*popped == expected);
    }
    CHECK_FALSE(consumer.pop().has_value());
    queue.push(11);  // the queue is reusable after it empties
    CHECK(consumer.pop() == std::optional<long>{11});
    Iris::FIFO::Queue<long, 4>::Consumer late(queue);  // a cursor made late starts at the oldest unclaimed entry
    queue.push(12);
    CHECK(late.pop() == std::optional<long>{12});
}

TEST_CASE("FIFO queue: holds move-only entries, moved in and out", "[Queue]") {
    Iris::FIFO::Queue<std::unique_ptr<int>> queue;
    queue.push(std::make_unique<int>(7));
    Iris::FIFO::Queue<std::unique_ptr<int>>::Consumer consumer(queue);
    std::optional<std::unique_ptr<int>> popped = consumer.pop();
    REQUIRE(popped.has_value());
    CHECK(**popped == 7);
}

TEST_CASE("FIFO queue: exhausted segments are recycled, so a steady flow allocates nothing", "[Queue]") {
    Iris::FIFO::Queue<long, kSmallSegment> queue;
    Iris::FIFO::Queue<long, kSmallSegment>::Producer producer(queue);
    Iris::FIFO::Queue<long, kSmallSegment>::Consumer consumer(queue);
    for (long value = 0; value < 100000; ++value) {
        producer.push(value);
        REQUIRE(consumer.pop() == std::optional<long>{value});
    }
    CHECK(queue.segments() <= 3);  // 12500 segments' worth of entries passed through
}

TEST_CASE("FIFO queue: entries still queued are destroyed with the queue", "[Queue]") {
    {
        Iris::FIFO::Queue<Counted, kSmallSegment> queue;
        for (long value = 0; value < 50; ++value) queue.push(Counted{value});
        Iris::FIFO::Queue<Counted, kSmallSegment>::Consumer consumer(queue);
        for (int taken = 0; taken < 20; ++taken) REQUIRE(consumer.pop().has_value());
        CHECK(Counted::alive.load() == 30);
    }
    CHECK(Counted::alive.load() == 0);
}

TEST_CASE("FIFO queue: several producers lose nothing and keep each producer's order", "[Queue]") {
    // QueueManyProducers_4.11: FIFO2 aborted under this load ("No valid tail").
    constexpr int kProducers = 8;
    constexpr long kEach = 100000;
    Iris::FIFO::Queue<long, kSmallSegment> queue;
    std::atomic<bool> go{false};
    std::vector<std::thread> producers;
    for (int p = 0; p < kProducers; ++p)
        producers.emplace_back([&queue, &go, p] {
            Iris::FIFO::Queue<long, kSmallSegment>::Producer cursor(queue);
            while (!go.load()) {}
            for (long i = 0; i < kEach; ++i) {
                if (p % 2 == 0) cursor.push(p * kEach + i);  // half through a cursor,
                else queue.push(p * kEach + i);              // half pinning per push
            }
        });
    go = true;
    Iris::FIFO::Queue<long, kSmallSegment>::Consumer consumer(queue);
    std::vector<long> last(kProducers, -1);
    long popped = 0, out_of_order = 0;
    while (popped < kProducers * kEach) {
        const std::optional<long> item = consumer.pop();
        if (!item.has_value()) continue;  // empty, or a producer has claimed an entry and not yet written it
        const auto producer = static_cast<std::size_t>(*item / kEach);
        if (*item % kEach <= last[producer]) ++out_of_order;
        last[producer] = *item % kEach;
        ++popped;
    }
    for (std::thread& producer : producers) producer.join();
    CHECK(out_of_order == 0);
    CHECK_FALSE(consumer.pop().has_value());
}

TEST_CASE("FIFO queue: several producers and several consumers take every entry exactly once", "[Queue]") {
    constexpr int kProducers = 6;
    constexpr int kConsumers = 6;
    constexpr long kEach = 50000;
    for (const std::size_t reserve : {std::size_t{0}, std::size_t{4096}}) {
        Iris::FIFO::Queue<Counted, kSmallSegment> queue(reserve);
        std::vector<std::atomic<std::uint8_t>> taken(static_cast<std::size_t>(kProducers * kEach));
        std::atomic<long> total{0};
        std::atomic<bool> go{false};
        std::vector<std::thread> threads;
        for (int p = 0; p < kProducers; ++p)
            threads.emplace_back([&queue, &go, p] {
                while (!go.load()) {}
                for (long i = 0; i < kEach; ++i) queue.push(Counted{p * kEach + i});
            });
        for (int c = 0; c < kConsumers; ++c)
            threads.emplace_back([&queue, &go, &taken, &total] {
                while (!go.load()) {}
                while (total.load() < kProducers * kEach) {
                    // A cursor per pop: pinned, used once and let go, as a thread with no cursor of its own would.
                    const std::optional<Counted> item = Iris::FIFO::Queue<Counted, kSmallSegment>::Consumer(queue).pop();
                    if (!item.has_value()) continue;
                    taken[static_cast<std::size_t>(item->value)].fetch_add(1);
                    total.fetch_add(1);
                }
            });
        go = true;
        for (std::thread& thread : threads) thread.join();
        long wrong = 0;
        for (const std::atomic<std::uint8_t>& count : taken) wrong += count.load() == 1 ? 0 : 1;
        CHECK(wrong == 0);
        CHECK_FALSE(Iris::FIFO::Queue<Counted, kSmallSegment>::Consumer(queue).pop().has_value());
    }
    CHECK(Counted::alive.load() == 0);
}

TEST_CASE("FIFO queue: consumers with borrowed cursors take every entry exactly once", "[Queue]") {
    // A cursor keeps its segment pinned between operations; an idle cursor
    // holds back one segment and no other thread.
    constexpr int kProducers = 6;
    constexpr int kConsumers = 6;
    constexpr long kEach = 50000;
    {
        Iris::FIFO::Queue<Counted, kSmallSegment> queue;
        Iris::FIFO::Queue<Counted, kSmallSegment>::Consumer idle(queue);  // pinned for the whole run, never popping
        CHECK_FALSE(idle.pop().has_value());
        std::vector<std::atomic<std::uint8_t>> taken(static_cast<std::size_t>(kProducers * kEach));
        std::atomic<long> total{0};
        std::vector<std::thread> threads;
        for (int p = 0; p < kProducers; ++p)
            threads.emplace_back([&queue, p] {
                Iris::FIFO::Queue<Counted, kSmallSegment>::Producer cursor(queue);
                for (long i = 0; i < kEach; ++i) cursor.push(Counted{p * kEach + i});
            });
        for (int c = 0; c < kConsumers; ++c)
            threads.emplace_back([&queue, &taken, &total] {
                Iris::FIFO::Queue<Counted, kSmallSegment>::Consumer cursor(queue);
                while (total.load() < kProducers * kEach) {
                    const std::optional<Counted> item = cursor.pop();
                    if (!item.has_value()) continue;
                    taken[static_cast<std::size_t>(item->value)].fetch_add(1);
                    total.fetch_add(1);
                }
            });
        for (std::thread& thread : threads) thread.join();
        long wrong = 0;
        for (const std::atomic<std::uint8_t>& count : taken) wrong += count.load() == 1 ? 0 : 1;
        CHECK(wrong == 0);
        CHECK_FALSE(idle.pop().has_value());
        queue.push(Counted{-1});
        CHECK(idle.pop().has_value());  // the idle cursor catches up with the queue
    }
    CHECK(Counted::alive.load() == 0);
}

TEST_CASE("Async task: a callable is stored inline or does not build one", "[Async]") {
    struct Large {
        std::array<std::byte, Iris::Async::kTaskStorage + 1> bytes;
        void operator()() const noexcept {}
    };
    STATIC_REQUIRE_FALSE(std::is_constructible_v<Iris::Async::Task, Large>);
    STATIC_REQUIRE(std::is_constructible_v<Iris::Async::Task, std::function<void()>>);
    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<Iris::Async::Task>);
    int ran = 0;
    Iris::Async::Task task{[&ran, owned = std::make_unique<int>(3)] { ran += *owned; }};  // move-only capture
    Iris::Async::Task moved = std::move(task);
    CHECK(task.is_empty());
    std::move(moved)();
    CHECK(ran == 3);
    CHECK(moved.is_empty());
}

TEST_CASE("Async pool: every issued task runs before wait_until_complete returns", "[Async]") {
    Iris::Async::Pool pool(4);
    std::atomic<int> ran{0};
    for (int round = 1; round <= 3; ++round) {  // the pool stays usable after each wait
        for (int task = 0; task < 100; ++task) REQUIRE(pool.issue_task([&ran] { ++ran; }));
        pool.wait_until_complete();
        CHECK(ran.load() == 100 * round);
        CHECK(pool.pending_tasks() == 0);
    }
}

// Found by CI on Windows (2026-11-12): a worker that had not reached its loop
// when the pool began draining never ran anything. Many short rounds make a
// start-up race show on any platform; the pool's destructor drains.
TEST_CASE("Async pool: a pool destroyed straight after issuing still runs every task", "[Async]") {
    for (int round = 0; round < 300; ++round) {
        std::atomic<int> ran{0};
        {
            const Iris::Async::ThreadPool pool = Iris::Async::create_thread_pool(4);
            for (int task = 0; task < 20; ++task) REQUIRE(pool->issue_task([&ran] { ++ran; }));
        }
        REQUIRE(ran.load() == 20);
    }
}

TEST_CASE("Async pool: tasks issued from several threads run exactly once each", "[Async]") {
    constexpr int kIssuers = 8;
    constexpr int kEach = 20000;
    std::vector<std::atomic<std::uint8_t>> runs(static_cast<std::size_t>(kIssuers * kEach));
    {
        Iris::Async::Pool pool(8);
        std::vector<std::thread> issuers;
        for (int t = 0; t < kIssuers; ++t)
            issuers.emplace_back([&pool, &runs, t] {
                for (int i = 0; i < kEach; ++i) {
                    std::atomic<std::uint8_t>* slot = &runs[static_cast<std::size_t>(t * kEach + i)];
                    if (!pool.issue_task([slot, held = Counted{i}] { slot->fetch_add(1); })) std::abort();
                }
            });
        for (std::thread& issuer : issuers) issuer.join();
        pool.wait_until_complete();
        long wrong = 0;
        for (const std::atomic<std::uint8_t>& count : runs) wrong += count.load() == 1 ? 0 : 1;
        CHECK(wrong == 0);
        CHECK(pool.pending_tasks() == 0);
        CHECK(Counted::alive.load() == 0);  // every task's captures were destroyed once it ran
    }
}

TEST_CASE("Async pool: pending_tasks counts what is queued or running, from any thread", "[Async]") {
    Iris::Async::Pool pool(2);
    std::atomic<bool> gate{false};
    std::atomic<int> started{0};
    for (int task = 0; task < 2; ++task)
        REQUIRE(pool.issue_task([&gate, &started] {
            ++started;
            while (!gate.load()) std::this_thread::yield();
        }));
    while (started.load() < 2) std::this_thread::yield();
    for (int task = 0; task < 5; ++task) REQUIRE(pool.issue_task([] {}));
    CHECK(pool.pending_tasks() == 7);  // two running, five queued behind them
    gate = true;
    pool.wait_until_complete();
    CHECK(pool.pending_tasks() == 0);
}

TEST_CASE("Async pool: a task may issue further tasks, and the wait covers them", "[Async]") {
    Iris::Async::Pool pool(4);
    std::atomic<int> ran{0};
    Iris::Async::Pool* issuer = &pool;
    for (int task = 0; task < 1000; ++task)
        REQUIRE(pool.issue_task([issuer, &ran] {
            ++ran;
            if (!issuer->issue_task([&ran] { ++ran; })) std::abort();
        }));
    pool.wait_until_complete();
    CHECK(ran.load() == 2000);
}

TEST_CASE("Async pool: a fence reports its task's outcome", "[Async]") {
    using Outcome = Iris::Async::Fence::Outcome;
    Iris::Async::Pool pool(2);
    std::atomic<bool> ran{false};
    const Iris::Async::Fence fence = pool.issue_task_with_fence([&ran] { ran = true; });
    CHECK(fence.wait() == Outcome::COMPLETE);
    CHECK(ran.load());
    CHECK(fence.outcome() == Outcome::COMPLETE);

    const Iris::Async::Fence failed = pool.issue_task_with_fence([] { throw std::runtime_error("probe"); });
    CHECK(failed.wait() == Outcome::FAILED);
    pool.wait_until_complete();  // the pool survives a task that throws
    CHECK(pool.pending_tasks() == 0);
}

TEST_CASE("Async pool: terminate frees the tasks it did not run and settles their fences", "[Async]") {
    using Outcome = Iris::Async::Fence::Outcome;
    constexpr int kWorkers = 2;
    constexpr int kQueued = 1000;
    Iris::Async::Pool pool(kWorkers);
    std::atomic<bool> gate{false};
    std::atomic<int> blocked{0};
    for (int worker = 0; worker < kWorkers; ++worker)
        REQUIRE(pool.issue_task([&gate, &blocked] {
            ++blocked;
            while (!gate.load()) std::this_thread::yield();
        }));
    while (blocked.load() < kWorkers) std::this_thread::yield();  // every worker is now busy

    std::atomic<int> ran{0};
    const std::shared_ptr<int> token = std::make_shared<int>(0);
    std::vector<Iris::Async::Fence> fences;
    for (int task = 0; task < kQueued; ++task) {
        REQUIRE(pool.issue_task([&ran, token] { ++ran; }));
        fences.push_back(pool.issue_task_with_fence([&ran, token] { ++ran; }));
    }
    CHECK(token.use_count() == 1 + 2 * kQueued);

    std::thread terminator([&pool] { pool.terminate(); });
    while (pool.issue_task([] {})) std::this_thread::yield();  // refused once the pool is terminated
    gate = true;
    terminator.join();

    CHECK(ran.load() == 0);
    CHECK(token.use_count() == 1);  // every unrun task's captures were destroyed
    CHECK(pool.pending_tasks() == 0);
    long undiscarded = 0;
    for (const Iris::Async::Fence& fence : fences) undiscarded += fence.wait() == Outcome::DISCARDED ? 0 : 1;
    CHECK(undiscarded == 0);
    CHECK(pool.issue_task_with_fence([] {}).wait() == Outcome::DISCARDED);
    pool.wait_until_complete();  // returns at once: nothing is pending
}

namespace {

/// The operating system's page size, the unit an arena commits and maps in:
/// 4 KiB on x86-64 Windows and Linux, 16 KiB on Apple silicon. Stops the test
/// case where the OS gives none (sysconf's -1), naming the value it gave.
std::size_t os_page_size() {
#ifdef _WIN32
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const long long size = info.dwPageSize;
#else
    const long long size = sysconf(_SC_PAGESIZE);
#endif
    REQUIRE(size > 0);
    return static_cast<std::size_t>(size);
}

}  // namespace

TEST_CASE("MemoryArena: the default capacity is the most a 32-bit size_t holds, so no build reads it as zero", "[Memory][Arena_06]") {
    // ArenaCapacityFitsSizeT_8.6: a default past the most a 32-bit size_t holds
    // is 0 in a wasm32 build, which create_memory refuses as "capacity is zero".
    const Iris::MemoryCreateInfo info;
    CHECK(static_cast<std::uint64_t>(info.capacity) == std::numeric_limits<std::uint32_t>::max());
}

TEST_CASE("MemoryArena: create_memory takes the default capacity, a size no multiple of the page, and reserves at least it", "[Memory][Arena_06]") {
    // ArenaCapacityFitsSizeT_8.6: the default, 0xFFFFFFFF, is one byte short of
    // a multiple of every power-of-two page size; an anonymous arena of it is
    // made, its range reserved and not charged (MAP_NORESERVE, SEC_RESERVE),
    // and its first page, the OS's page size, writable.
    Iris::Memory arena;
    const Iris::MemoryCreateInfo info;
    const Iris::Result made = Iris::create_memory(info, arena);
    INFO(made.message);
    REQUIRE(made.succeeded());
    REQUIRE(static_cast<bool>(arena));
    CHECK(arena.capacity() >= info.capacity);
    const std::size_t page = os_page_size();
    REQUIRE(info.capacity % page == page - 1);
    arena.commit(0, page);
    arena.base()[0] = 0x5A;
    arena.base()[page - 1] = 0xA5;
    CHECK(arena.base()[0] == 0x5A);
    CHECK(arena.base()[page - 1] == 0xA5);
}

TEST_CASE("MemoryArena: an anonymous arena reserves its capacity and commits writable pages", "[Memory]") {
    Iris::Memory arena;
    Iris::MemoryCreateInfo info;
    info.capacity = 1u << 20;
    REQUIRE(Iris::create_memory(info, arena).succeeded());
    REQUIRE(static_cast<bool>(arena));
    CHECK(arena.capacity() >= info.capacity);
    const std::size_t page = os_page_size();
    arena.commit(0, page);
    arena.base()[0] = 0x5A;
    arena.base()[page - 1] = 0xA5;
    CHECK(arena.base()[0] == 0x5A);
    CHECK(arena.base()[page - 1] == 0xA5);
}

TEST_CASE("MetadataType matches IFE's metadata_formats value for value, so free text never claims I2S", "[Metadata]") {
    // IFE spec/ife_constants.json, metadata_formats "1.0": I2S 1, DICOM 2,
    // FREE_TEXT 3. METADATA_I2S promises the pairs identify no individual; an
    // encoder's unfiltered vendor properties are FREE_TEXT and must not carry 1.
    STATIC_CHECK(IrisSlide::METADATA_UNDEFINED == 0);
    STATIC_CHECK(IrisSlide::METADATA_I2S == 1);
    STATIC_CHECK(IrisSlide::METADATA_DICOM == 2);
    CHECK(static_cast<int>(IrisSlide::METADATA_FREE_TEXT) == 3);
    CHECK(IrisSlide::METADATA_FREE_TEXT != IrisSlide::METADATA_I2S);
}

TEST_CASE("Encoding matches IFE's tile_encodings value for value: AV1 holds 3, and associated images keep AVIF", "[Encoding]") {
    // IFE spec/ife_constants.json, tile_encodings: IRIS 1, JPEG 2, AV1 3 (AV1
    // replaced AVIF at 3, decided 2026-11-25). A cache entry stores a tile in a
    // tile encoding, so each cache value equals its tile value. image_encodings
    // keeps AVIF at 3 for associated images.
    STATIC_CHECK(IrisSlide::TILE_ENCODING_UNDEFINED == 0);
    STATIC_CHECK(IrisSlide::TILE_ENCODING_IRIS == 1);
    STATIC_CHECK(IrisSlide::TILE_ENCODING_JPEG == 2);
    STATIC_CHECK(IrisSlide::TILE_ENCODING_AV1 == 3);
    STATIC_CHECK(static_cast<int>(IrisSlide::CACHE_ENCODING_AV1) == static_cast<int>(IrisSlide::TILE_ENCODING_AV1));
    STATIC_CHECK(IrisSlide::IMAGE_ENCODING_AVIF == 3);
}

TEST_CASE("EncoderDesc carries the caller's attributes and the encoder's named defaults, leaving the encoder its tuning", "[Format_07]") {
    // EncoderSurface_5.6 (decided 2026-11-27): Iris-Slide's encoder is made from an EncoderDesc by
    // create_encoder(const EncoderDesc&, Encoder&). Its attribute pairs are the caller's, with
    // their format and version, as a slide's Metadata reads them back (EncodeSlideInfoAttributes_5.5,
    // decided 2026-11-25), empty, unversioned (0) by default; every other default is a named
    // constant, whose decided value (2026-11-27) is checked here, so a change to it fails.
    STATIC_CHECK(std::is_same_v<decltype(IrisSlide::EncoderDesc::attributes), IrisSlide::Attributes>);
    STATIC_CHECK(std::is_same_v<decltype(IrisSlide::EncoderDesc::source), std::filesystem::path>);
    const IrisSlide::EncoderDesc desc;
    CHECK(desc.attributes.empty());
    CHECK(desc.attributes.type == IrisSlide::METADATA_UNDEFINED);
    CHECK(desc.attributes.version == 0);
    STATIC_CHECK(IrisSlide::QUALITY_DEFAULT == 90);
    STATIC_CHECK(IrisSlide::SUBSAMPLE_DEFAULT == IrisSlide::SUBSAMPLE_422);
    STATIC_CHECK(IrisSlide::MEMORY_BUDGET_DEFAULT == 0);   // 0 asks the encoder for half of physical memory
    STATIC_CHECK(IrisSlide::LAYER_STEP_DEFAULT == 2);
    // EncoderEffort_5.7 (decided 2026-11-27): how hard the encoder works, the fastest by default.
    STATIC_CHECK(IrisSlide::EFFORT_MIN == 0);
    STATIC_CHECK(IrisSlide::EFFORT_MAX == 6);
    STATIC_CHECK(IrisSlide::EFFORT_DEFAULT == IrisSlide::EFFORT_MIN);
    // EncoderTuningInSlide_5.14 (decided 2026-12-12): the tile encoding, its quality and its subsampling are the encoder's
    // tuning, so the header leaves each unset, a value that asks the encoder for its own, as MEMORY_BUDGET_DEFAULT does.
    STATIC_CHECK(IrisSlide::QUALITY_ENCODER_DEFAULT == 0);
    STATIC_CHECK(std::is_same_v<decltype(IrisSlide::EncoderDesc::subsampling), std::optional<IrisSlide::Subsampling>>);
    CHECK(desc.encoding == IrisSlide::TILE_ENCODING_UNDEFINED);
    CHECK(desc.quality == IrisSlide::QUALITY_ENCODER_DEFAULT);
    CHECK_FALSE(desc.subsampling.has_value());
    CHECK(desc.memory_budget == IrisSlide::MEMORY_BUDGET_DEFAULT);
    CHECK(desc.layer_step == IrisSlide::LAYER_STEP_DEFAULT);
    CHECK(desc.effort == IrisSlide::EFFORT_DEFAULT);
    CHECK(desc.concurrency >= 1);   // at least one worker, whatever the machine reports
    // TileWriteOrder_5.15 (decided 2026-12-13): the tiles in row order unless the caller asks for completion order, so a
    // slide is the same bytes every run and a row is one range of the file.
    STATIC_CHECK(std::is_same_v<decltype(IrisSlide::EncoderDesc::write_order), IrisSlide::TileWriteOrder>);
    STATIC_CHECK(IrisSlide::TileWriteOrder::ROW_ORDER != IrisSlide::TileWriteOrder::COMPLETION_ORDER);
    CHECK(desc.write_order == IrisSlide::TileWriteOrder::ROW_ORDER);
    const IrisSlide::EncoderProgress progress;
    CHECK(progress.state == IrisSlide::EncoderState::READY);
}

// Whether an encoding enumeration declares the GPU block encodings, which a
// requires-expression on the enumeration's type can ask without naming a
// missing enumerator outside it.
template <typename E>
concept declares_uastc = requires { E::TILE_ENCODING_UASTC; };
template <typename E>
concept declares_xuastc = requires { E::TILE_ENCODING_XUASTC; };
template <typename E>
concept declares_av1 = requires { E::TILE_ENCODING_AV1; };

TEST_CASE("Encoding matches IFE's tile_encodings value for value: 4 and 5 are undefined, and the cache keeps LZ and no compression at 4 and 5", "[Encoding][Format_08]") {
    // BlockEncodingsRemoved_5.11 (decided 2026-11-28): no file stores a GPU
    // block encoding, since neither UASTC nor XUASTC reaches JPEG's size at
    // the same quality on tissue, so IFE's tile_encodings leaves 4 and 5
    // undefined, as 0 is, and Iris::Encoding declares neither. Iris-Slide's
    // cache keeps its LZ and no-compression members at 4 and 5.
    STATIC_CHECK_FALSE(declares_uastc<Iris::Encoding>);
    STATIC_CHECK_FALSE(declares_xuastc<Iris::Encoding>);
    // The probes' positive control: the same requires-expression finds AV1,
    // which Iris::Encoding declares, so a probe that could never succeed would
    // fail here instead of passing the two checks above.
    STATIC_CHECK(declares_av1<Iris::Encoding>);
    STATIC_CHECK(static_cast<int>(IrisSlide::CACHE_ENCODING_LZ) == 4);
    STATIC_CHECK(static_cast<int>(IrisSlide::CACHE_ENCODING_NO_COMPRESSION) == 5);
}

TEST_CASE("File vocabulary: the IrisSlide names alias the Iris types of IrisFileTypes.hpp", "[Format_08]") {
    // FileTypesShared_3.5 (decided 2026-11-28): the types an Iris file holds move to
    // IrisFileTypes.hpp in namespace Iris, since Iris-File-Extension writes them and may not
    // depend on Iris-Slide. The IrisSlide names stay as aliases until the removal step, so
    // every consumer's main builds unchanged.
    STATIC_CHECK(std::is_same_v<IrisSlide::Encoding, Iris::Encoding>);
    STATIC_CHECK(std::is_same_v<IrisSlide::MetadataType, Iris::MetadataType>);
    STATIC_CHECK(std::is_same_v<IrisSlide::Attributes, Iris::Attributes>);
    STATIC_CHECK(std::is_same_v<IrisSlide::Metadata, Iris::Metadata>);
    STATIC_CHECK(std::is_same_v<IrisSlide::ImageEncoding, Iris::ImageEncoding>);
    STATIC_CHECK(std::is_same_v<IrisSlide::ImageOrientation, Iris::ImageOrientation>);
    STATIC_CHECK(std::is_same_v<IrisSlide::AssociatedImageInfo, Iris::AssociatedImageInfo>);
    STATIC_CHECK(std::is_same_v<IrisSlide::Offset, Iris::Offset>);
    STATIC_CHECK(std::is_same_v<IrisSlide::Size, Iris::Size>);
    // The enumerators keep resolving under IrisSlide, as consumers name them.
    STATIC_CHECK(std::is_same_v<decltype(IrisSlide::TILE_ENCODING_JPEG), Iris::Encoding>);
    STATIC_CHECK(std::is_same_v<decltype(IrisSlide::METADATA_I2S), Iris::MetadataType>);
    STATIC_CHECK(std::is_same_v<decltype(IrisSlide::IMAGE_ENCODING_AVIF), Iris::ImageEncoding>);
    STATIC_CHECK(std::is_same_v<decltype(IrisSlide::ORIENTATION_90), Iris::ImageOrientation>);
}

TEST_CASE("SlideError: a tile that cannot be read has a code, after the codes already there", "[Format_09]") {
    // Appended, so no code a caller already compares with changes its value (SlideTileError_5.8).
    static_assert(static_cast<std::uint32_t>(IrisSlide::SlideError::FILE_NOT_OPENED) == 0);
    static_assert(static_cast<std::uint32_t>(IrisSlide::SlideError::TILE_UNREADABLE) ==
                  static_cast<std::uint32_t>(IrisSlide::SlideError::REMOTE_VALIDATION_FAILED) + 1);
    const Iris::Result result = Iris::Result::failure(Iris::Domain::IRIS_SLIDE, IrisSlide::SlideError::TILE_UNREADABLE, "layer 0, tile 9");
    CHECK(result.code_as<IrisSlide::SlideError>() == IrisSlide::SlideError::TILE_UNREADABLE);
}

TEST_CASE("File vocabulary: enumerator values and on-disk widths are unchanged by the move", "[Format_08]") {
    // IFE spec/ife_constants.json: tile_encodings, metadata_formats and image_encodings are
    // one byte on disk, the orientation a half-precision float in two bytes, offsets and sizes
    // eight bytes. Each value equals the specification's, so the move renumbers nothing.
    STATIC_CHECK(std::is_same_v<std::underlying_type_t<Iris::Encoding>, std::uint8_t>);
    STATIC_CHECK(std::is_same_v<std::underlying_type_t<Iris::MetadataType>, std::uint8_t>);
    STATIC_CHECK(std::is_same_v<std::underlying_type_t<Iris::ImageEncoding>, std::uint8_t>);
    STATIC_CHECK(std::is_same_v<std::underlying_type_t<Iris::ImageOrientation>, std::uint16_t>);
    STATIC_CHECK(std::is_same_v<Iris::Offset, std::uint64_t>);
    STATIC_CHECK(std::is_same_v<Iris::Size, std::uint64_t>);
    STATIC_CHECK(Iris::TILE_ENCODING_UNDEFINED == 0);
    STATIC_CHECK(Iris::TILE_ENCODING_IRIS == 1);
    STATIC_CHECK(Iris::TILE_ENCODING_JPEG == 2);
    STATIC_CHECK(Iris::TILE_ENCODING_AV1 == 3);
    STATIC_CHECK(Iris::TILE_ENCODING_DEFAULT == Iris::TILE_ENCODING_JPEG);
    STATIC_CHECK(Iris::METADATA_UNDEFINED == 0);
    STATIC_CHECK(Iris::METADATA_I2S == 1);
    STATIC_CHECK(Iris::METADATA_DICOM == 2);
    STATIC_CHECK(Iris::METADATA_FREE_TEXT == 3);
    STATIC_CHECK(Iris::IMAGE_ENCODING_UNDEFINED == 0);
    STATIC_CHECK(Iris::IMAGE_ENCODING_PNG == 1);
    STATIC_CHECK(Iris::IMAGE_ENCODING_JPEG == 2);
    STATIC_CHECK(Iris::IMAGE_ENCODING_AVIF == 3);
    STATIC_CHECK(Iris::IMAGE_ENCODING_DEFAULT == Iris::IMAGE_ENCODING_JPEG);
    STATIC_CHECK(Iris::ORIENTATION_0 == 0x0000);
    STATIC_CHECK(Iris::ORIENTATION_90 == 0x55A0);
    STATIC_CHECK(Iris::ORIENTATION_180 == 0x59A0);
    STATIC_CHECK(Iris::ORIENTATION_270 == 0x5C38);
    const Iris::Metadata metadata;
    CHECK(metadata.attributes.type == Iris::METADATA_UNDEFINED);
    CHECK(metadata.attributes.version == 0);
    const Iris::AssociatedImageInfo info;
    CHECK(info.encoding == Iris::IMAGE_ENCODING_UNDEFINED);
    CHECK(info.orientation == Iris::ORIENTATION_0);
}

TEST_CASE("LayerExtent: a layer's focal planes default to one and are as wide as the file's Z_PLANES", "[Format_01]") {
    // ZPlanes_5.1: the opener writes each layer's Z_PLANES here, so a reader learns a Z-stack's
    // planes from the slide's extent before any tile is read. IFE spec/ife_fields.json gives
    // Z_PLANES as a u16 on the layer extent entry, so the member is the same width and a count
    // from the file fits it unchanged.
    CHECK(std::is_same_v<decltype(Iris::LayerExtent::zPlanes), std::uint16_t>);
    // A layer nobody filled is a single-plane layer: a zero would make a loop over the planes
    // draw nothing, and the file's zero (or a 1.0 file's absent field) also means one plane.
    const Iris::LayerExtent unfilled;
    CHECK(unfilled.zPlanes == 1);
    // Designated initializers in declaration order, as the consumers write them, set the planes
    // and leave every other member as given.
    const Iris::LayerExtent stacked{.xTiles = 3, .yTiles = 2, .zPlanes = 5, .scale = 0.5f, .downsample = 2.f};
    CHECK(stacked.xTiles == 3);
    CHECK(stacked.yTiles == 2);
    CHECK(stacked.zPlanes == 5);
    CHECK(stacked.scale == 0.5f);
    CHECK(stacked.downsample == 2.f);
}
