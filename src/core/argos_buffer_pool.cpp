// =============================================================================
// ARGOS — BufferPool implementation (C++20)
// =============================================================================
// La freelist usa índices almacenados en un vector reservado al construir.
// No hay nodos enlazados dentro de los bloques: así acquire() nunca lee memoria
// que otro hilo pueda sobrescribir durante un release(), y no existe ABA.
//
// Coste por operación: O(1) amortizado y sin asignación dinámica después de
// construir el pool. La sincronización usa mutex; no se anuncia lock-free.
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
    // Reservar primero todos los metadatos. Si algo falla, el constructor no
    // publica un objeto parcialmente inicializado.
    free_indices_.reserve(block_count_);
    allocated_.assign(block_count_, std::uint8_t{0});
    arena_.reset(new std::byte[arena_size_]);

    // Insertar al revés: el primer acquire obtiene el slot 0, de forma estable.
    for (std::size_t i = block_count_; i > 0; --i)
        free_indices_.push_back(i - 1);
}

std::byte* BufferPool::acquire() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (free_indices_.empty()) {
        total_exhausted_.fetch_add(1, std::memory_order_relaxed);
        return nullptr;
    }

    const std::size_t index = free_indices_.back();
    free_indices_.pop_back();

    // La marca se cambia bajo el mismo mutex que protege la freelist.
    // Por construcción, un índice libre siempre debe estar marcado como libre.
    if (allocated_[index] != 0) {
        // Invariante interna rota: no entregar memoria potencialmente duplicada.
        // Esta rama no debería ser alcanzable sin corrupción externa del objeto.
        invalid_releases_.fetch_add(1, std::memory_order_relaxed);
        return nullptr;
    }
    allocated_[index] = 1;
    ++in_use_;
    total_acquires_.fetch_add(1, std::memory_order_relaxed);
    return arena_.get() + index * stride_;
}

void BufferPool::release(std::byte* ptr) noexcept {
    if (ptr == nullptr) return;

    std::size_t index = 0;
    if (!locate_exact_slot(ptr, index)) {
        invalid_releases_.fetch_add(1, std::memory_order_relaxed);
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (allocated_[index] == 0) {
        // Doble liberación: no insertar otra vez el índice.
        invalid_releases_.fetch_add(1, std::memory_order_relaxed);
        return;
    }

    allocated_[index] = 0;
    --in_use_;
    // free_indices_ reservó block_count_ posiciones en el constructor.
    // Por tanto push_back no necesita asignar memoria en el hot path.
    free_indices_.push_back(index);
}

std::size_t BufferPool::in_use() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return in_use_;
}

bool BufferPool::locate_exact_slot(const std::byte* ptr,
                                   std::size_t& index) const noexcept {
    if (arena_ == nullptr || ptr == nullptr) return false;

    // La resta de enteros evita comparar/substraer punteros no relacionados.
    const auto address = reinterpret_cast<std::uintptr_t>(ptr);
    const auto base = reinterpret_cast<std::uintptr_t>(arena_.get());
    if (address < base) return false;

    const std::uintptr_t offset = address - base;
    if (offset >= arena_size_) return false;
    if (offset % stride_ != 0) return false; // rechaza punteros interiores.
    index = static_cast<std::size_t>(offset / stride_);
    return index < block_count_;
}

} // namespace argos::memory
