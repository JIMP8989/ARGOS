// =============================================================================
// ARGOS — BufferPool implementation (C++20)
// =============================================================================
// La freelist contiene índices en un vector cuya capacidad se reserva durante
// el constructor. La metadata de generación evita que un handle duplicado y
// retrasado libere un bloque que ya fue reasignado a otro consumidor.
//
// Las secciones críticas son O(1). El diseño es thread-safe, pero no lock-free.
// =============================================================================
#include "argos_buffer_pool.h"

#include <limits>
#include <new>
#include <stdexcept>

namespace argos::memory {
namespace {
constexpr std::size_t kAlignment = alignof(std::max_align_t);

[[nodiscard]] std::size_t aligned_stride(std::size_t size) {
    const std::size_t remainder = size % kAlignment;
    if (remainder == 0) return size;
    const std::size_t padding = kAlignment - remainder;
    if (size > std::numeric_limits<std::size_t>::max() - padding)
        throw std::length_error("BufferPool: block size alignment overflow");
    return size + padding;
}
} // namespace

BufferPool::BufferPool(std::size_t block_size, std::size_t block_count)
    : block_size_(block_size), stride_(aligned_stride(block_size)),
      block_count_(block_count) {
    if (block_size == 0)
        throw std::invalid_argument("BufferPool: block_size must be greater than zero");
    if (block_count == 0)
        throw std::invalid_argument("BufferPool: block_count must be greater than zero");
    if (block_count > std::numeric_limits<std::size_t>::max() / stride_)
        throw std::length_error("BufferPool: arena size overflow");

    arena_size_ = stride_ * block_count_;
    free_indices_.reserve(block_count_);
    allocated_.assign(block_count_, std::uint8_t{0});
    generations_.assign(block_count_, std::uint64_t{0});
    arena_.reset(new std::byte[arena_size_]);

    // El primer acquire() obtiene el índice cero: orden inicial determinista.
    for (std::size_t i = block_count_; i > 0; --i)
        free_indices_.push_back(i - 1);
}

BufferHandle BufferPool::acquire() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);

    while (!free_indices_.empty()) {
        const std::size_t index = free_indices_.back();
        free_indices_.pop_back();

        // No permitir wrap-around: al agotar 2^64 generaciones el slot se
        // retira permanentemente en lugar de volver a validar handles antiguos.
        if (generations_[index] == std::numeric_limits<std::uint64_t>::max())
            continue;
        if (allocated_[index] != 0) {
            invalid_releases_.fetch_add(1, std::memory_order_relaxed);
            continue; // Invariante rota: no entregar el slot potencialmente duplicado.
        }

        ++generations_[index];
        allocated_[index] = 1;
        ++in_use_;
        total_acquires_.fetch_add(1, std::memory_order_relaxed);
        return {arena_.get() + index * stride_, index, generations_[index]};
    }

    total_exhausted_.fetch_add(1, std::memory_order_relaxed);
    return {};
}

void BufferPool::release(BufferHandle handle) noexcept {
    if (!handle) return;

    std::lock_guard<std::mutex> lock(mutex_);
    if (handle.index >= block_count_) {
        invalid_releases_.fetch_add(1, std::memory_order_relaxed);
        return;
    }

    const std::byte* expected_address = arena_.get() + handle.index * stride_;
    if (handle.data != expected_address ||
        allocated_[handle.index] == 0 ||
        generations_[handle.index] != handle.generation) {
        invalid_releases_.fetch_add(1, std::memory_order_relaxed);
        return;
    }

    allocated_[handle.index] = 0;
    --in_use_;
    // La capacidad se reservó para block_count_; push_back no asigna memoria.
    free_indices_.push_back(handle.index);
}

std::size_t BufferPool::in_use() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return in_use_;
}

} // namespace argos::memory
