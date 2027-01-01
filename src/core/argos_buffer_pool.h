// =============================================================================
// ARGOS — BufferPool (C++20)
// =============================================================================
// Propósito
// --------
// Pool de bloques de tamaño fijo y memoria acotada. La arena se reserva durante
// la construcción; acquire/release no reservan memoria dinámica.
//
// Concurrencia
// ------------
// La lista libre y el mapa de propiedad se protegen con un mutex. Se elige esta
// solución deliberadamente frente a una pila lock-free ingenua: evita ABA,
// reclamación prematura y carreras al leer el enlace almacenado dentro de un
// bloque. El coste es una sección crítica O(1), sin asignaciones en el hot path.
//
// Contrato de propiedad
// ---------------------
// Cada acquire exitoso entrega un bloque exclusivo. Debe existir exactamente
// un release para ese bloque. nullptr, punteros ajenos, punteros interiores y
// dobles liberaciones se rechazan sin modificar la estructura.
//
// Vida útil
// ---------
// El propietario debe detener y unir todos los hilos antes de destruir el pool.
// Ninguna operación concurrente con el destructor está permitida.
// =============================================================================
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace argos::memory {

class BufferPool final {
public:
    // block_size es el tamaño utilizable; internamente cada slot se redondea
    // a alignof(std::max_align_t). block_count debe ser mayor que cero.
    // Lanza std::invalid_argument/ std::length_error/ std::bad_alloc al iniciar.
    BufferPool(std::size_t block_size, std::size_t block_count);
    ~BufferPool() = default;

    BufferPool(const BufferPool&) = delete;
    BufferPool& operator=(const BufferPool&) = delete;
    BufferPool(BufferPool&&) = delete;
    BufferPool& operator=(BufferPool&&) = delete;

    // Devuelve un bloque alineado o nullptr si se agotó el límite duro.
    [[nodiscard]] std::byte* acquire() noexcept;

    // Devuelve un bloque adquirido. Entradas inválidas se ignoran y contabilizan.
    void release(std::byte* ptr) noexcept;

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
    [[nodiscard]] bool locate_exact_slot(const std::byte* ptr,
                                         std::size_t& index) const noexcept;

    // Miembros de almacenamiento. new[] ofrece alineación adecuada para tipos
    // fundamentales; stride_ conserva esa alineación para cada bloque posterior.
    std::unique_ptr<std::byte[]> arena_;
    std::size_t block_size_{0};
    std::size_t stride_{0};
    std::size_t block_count_{0};
    std::size_t arena_size_{0};

    // Solo se accede a free_indices_ y allocated_ bajo mutex_.
    mutable std::mutex mutex_;
    std::vector<std::size_t> free_indices_;
    std::vector<std::uint8_t> allocated_;
    std::size_t in_use_{0};

    std::atomic<std::uint64_t> total_acquires_{0};
    std::atomic<std::uint64_t> total_exhausted_{0};
    std::atomic<std::uint64_t> invalid_releases_{0};
};

} // namespace argos::memory
