#include "argos_buffer_pool.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <thread>
#include <vector>
#include <algorithm>

namespace {
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); std::abort(); } } while (false)

void test_bounds_and_ownership() {
    bool rejected = false;
    try { argos::memory::BufferPool invalid(0, 1); }
    catch (const std::invalid_argument&) { rejected = true; }
    CHECK(rejected);

    argos::memory::BufferPool pool(37, 4);
    CHECK(pool.capacity() == 4);
    CHECK(pool.block_size() == 37);
    std::array<std::byte*, 4> blocks{};
    for (auto& block : blocks) {
        block = pool.acquire();
        CHECK(block != nullptr);
        CHECK(reinterpret_cast<std::uintptr_t>(block) % alignof(std::max_align_t) == 0);
    }
    CHECK(pool.acquire() == nullptr);
    CHECK(pool.in_use() == 4);
    pool.release(blocks[0] + 1);
    pool.release(reinterpret_cast<std::byte*>(std::uintptr_t{1}));
    CHECK(pool.in_use() == 4);
    pool.release(blocks[0]);
    CHECK(pool.in_use() == 3);
    pool.release(blocks[0]);
    CHECK(pool.in_use() == 3);
    CHECK(pool.invalid_releases() == 3);
    CHECK(pool.acquire() == blocks[0]);
    for (std::size_t i = 1; i < blocks.size(); ++i) pool.release(blocks[i]);
    pool.release(blocks[0]);
    CHECK(pool.in_use() == 0);
    CHECK(pool.total_exhausted() == 1);
}

void test_concurrent_reuse() {
    constexpr std::size_t thread_count = 8;
    constexpr std::size_t iterations = 50000;
    argos::memory::BufferPool pool(128, 64);
    std::array<std::uint64_t, thread_count> completed{};
    std::vector<std::thread> workers;
    workers.reserve(thread_count);

    for (std::size_t t = 0; t < thread_count; ++t) {
        workers.emplace_back([&, t] {
            for (std::size_t i = 0; i < iterations; ++i) {
                std::byte* block = nullptr;
                while ((block = pool.acquire()) == nullptr)
                    std::this_thread::yield();
                block[0] = static_cast<std::byte>(t);
                block[127] = static_cast<std::byte>(i & 0xFFu);
                pool.release(block);
                ++completed[t];
            }
        });
    }
    for (auto& worker : workers) worker.join();
    CHECK(std::all_of(completed.begin(), completed.end(),
                      [](std::uint64_t n) { return n == iterations; }));
    CHECK(pool.in_use() == 0);
    CHECK(pool.total_acquires() == thread_count * iterations);
}
} // namespace

int main() {
    test_bounds_and_ownership();
    test_concurrent_reuse();
    return 0;
}
