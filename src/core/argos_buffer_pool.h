// =============================================================================
// ARGOS — BufferPool (C++20)
// =============================================================================
// Pool de bloques de tamaño fijo. La arena y todos los metadatos se reservan
// durante la construcción; adquirir/liberar no reserva memoria dinámica.
//
// Concurrencia y ABA
// ------------------
// La lista libre y la propiedad se protegen con mutex. No se usa una pila
// lock-free ingenua con enlaces dentro de bloques, por lo que no hay ABA ni
// lecturas concurrentes de enlaces que otro hilo pueda sobrescribir.
//
// Propiedad verificable
// ---------------------
// acquire() devuelve un BufferHandle con dirección, índice y generación.
// release(handle) valida los tres datos. Una copia obsoleta del handle no puede
// liberar un bloque que ya fue adquirido de nuevo con otra generación.
// =============================================================================
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace argos::memory {

// Token de propiedad. data apunta al bloque utilizable; index y generation son
// credenciales que release() valida. Copiarlo no duplica la propiedad efectiva:
// solo el primer release con esa generación puede devolver el bloque.
struct BufferHandle final {
    std::byte* data{nullptr};
    std::size_t index{0};
    std::uint64_t generation{0};

    [[nodiscard]] explicit operator bool() const noexcept { return data != nullptr; }
};

class BufferPool final {
public:
    // block_size es el tamaño utilizable; cada slot se redondea a max_align_t.
    // block_count debe ser mayor que cero. Errores de arranque lanzan excepción.
    BufferPool(std::size_t block_size, std::size_t block_count);
    ~BufferPool() = default;

    BufferPool(const BufferPool&) = delete;
    BufferPool& operator=(const BufferPool&) = delete;
    BufferPool(BufferPool&&) = delete;
    BufferPool& operator=(BufferPool&&) = delete;

    // Devuelve un handle exclusivo o un handle vacío si el pool está agotado.
    [[nodiscard]] BufferHandle acquire() noexcept;

    // Devuelve exactamente la generación adquirida. Handles inválidos, ajenos,
    // duplicados u obsoletos se rechazan y contabilizan.
    void release(BufferHandle handle) noexcept;

    [[nodiscard]] std::size_t capacity() const noexcept { return block_count_; }
    [[nodiscard]] std::size_t block_size() const noexcept { return block_size_; }
    [[nodiscard]] std::size_t in_use() const noexcept;

    [[nodiscard]] std::uint64_t total_acquires() const noexcept {
        return total_acquires_.load(std::memory_order_relaxed);
    }
    [[nodiscard]] std::uint64_t total_exhausted() const noexcept {
        return total_exhausted_.load(std::memory_order_relaxed);
    }
    [[nodiscard]] std::uint64_t invalid_releases() const noexcept {
        return invalid_releases_.load(std::memory_order_relaxed);
    }

private:
    std::unique_ptr<std::byte[]> arena_;
    std::size_t block_size_{0};
    std::size_t stride_{0};
    std::size_t block_count_{0};
    std::size_t arena_size_{0};

    // free_indices_, allocated_ y generations_ solo se leen/escriben bajo mutex_.
    mutable std::mutex mutex_;
    std::vector<std::size_t> free_indices_;
    std::vector<std::uint8_t> allocated_;
    std::vector<std::uint64_t> generations_;
    std::size_t in_use_{0};

    std::atomic<std::uint64_t> total_acquires_{0};
    std::atomic<std::uint64_t> total_exhausted_{0};
    std::atomic<std::uint64_t> invalid_releases_{0};
};

} // namespace argos::memory
