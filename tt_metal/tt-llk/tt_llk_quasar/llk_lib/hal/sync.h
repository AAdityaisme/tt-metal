// SPDX-FileCopyrightText: © 2026 Tenstorrent AI ULC
//
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>

#include "ckernel_ops.h"
#include "utils/helpers.h"
#include "utils/operation.h"
#include "utils/validate.h"

namespace hal::sync
{

/**
 * @brief Select one of the six Quasar Tensix mutexes.
 *
 * The M0-M5 names are physical indices.
 */
enum class Mutex : std::uint8_t
{
    M0 = 0,
    M1 = 1,
    M2 = 2,
    M3 = 3,
    M4 = 4,
    M5 = 5
};

namespace detail
{
constexpr bool is_valid(const Mutex mutex)
{
    return hal::to_underlying(mutex) <= hal::to_underlying(Mutex::M5);
}
} // namespace detail

namespace mutex
{

/** @brief Encode ATGETM without issuing it. */
template <Mutex M>
inline constexpr hal::Operation acquire_operation()
{
    static_assert(detail::is_valid(M), "Quasar mutex index must be in [0, 5]");
    return hal::detail::make_operation(TT_OP_ATGETM(hal::to_underlying(M)));
}

/** @brief Encode a runtime-selected ATGETM without issuing it. */
inline constexpr __attribute__((always_inline)) hal::Operation acquire_operation(const Mutex mutex)
{
    hal::detail::require(detail::is_valid(mutex), "Quasar mutex index must be in [0, 5]");
    return hal::detail::make_operation(TT_OP_ATGETM(hal::to_underlying(mutex)));
}

/**
 * @brief Acquire a compile-time-selected mutex with one immediate ATGETM.
 *
 * @note Re-entrant per thread (non-counted: one ATRELM releases it). Any preceding STALLWAIT must
 *       include STALL_SYNC, or ATGETM can slip past the wait and stall while holding the mutex.
 */
template <Mutex M>
inline __attribute__((always_inline)) void acquire()
{
    hal::detail::run_immediate<acquire_operation<M>()>();
}

/**
 * @brief Acquire a runtime-selected mutex through the Tensix instruction buffer.
 *
 * @note Re-entrant per thread (non-counted: one ATRELM releases it). Any preceding STALLWAIT must
 *       include STALL_SYNC, or ATGETM can slip past the wait and stall while holding the mutex.
 */
inline __attribute__((always_inline)) void acquire(const Mutex mutex)
{
    hal::run(acquire_operation(mutex));
}

/** @brief Encode ATRELM without issuing it. */
template <Mutex M>
inline constexpr hal::Operation release_operation()
{
    static_assert(detail::is_valid(M), "Quasar mutex index must be in [0, 5]");
    return hal::detail::make_operation(TT_OP_ATRELM(hal::to_underlying(M)));
}

/** @brief Encode a runtime-selected ATRELM without issuing it. */
inline constexpr __attribute__((always_inline)) hal::Operation release_operation(const Mutex mutex)
{
    hal::detail::require(detail::is_valid(mutex), "Quasar mutex index must be in [0, 5]");
    return hal::detail::make_operation(TT_OP_ATRELM(hal::to_underlying(mutex)));
}

/**
 * @brief Release a compile-time-selected mutex with one immediate ATRELM.
 *
 * @note Has no effect if the issuing thread does not currently hold the mutex.
 */
template <Mutex M>
inline __attribute__((always_inline)) void release()
{
    hal::detail::run_immediate<release_operation<M>()>();
}

/**
 * @brief Release a runtime-selected mutex through the Tensix instruction buffer.
 *
 * @note Has no effect if the issuing thread does not currently hold the mutex.
 */
inline __attribute__((always_inline)) void release(const Mutex mutex)
{
    hal::run(release_operation(mutex));
}

} // namespace mutex

// Descriptors encode one Tensix instruction. operation() is usable in constant
// expressions; invalid constants fail compilation and runtime operands use LLK_ASSERT.

/** @brief Encode ATGETM without acquiring the mutex. */
struct MutexAcquire
{
    Mutex selector;

    constexpr explicit MutexAcquire(const Mutex selector) : selector(selector)
    {
    }

    constexpr hal::Operation operation() const
    {
        return mutex::acquire_operation(selector);
    }
};

/** @brief Encode ATRELM without releasing the mutex. */
struct MutexRelease
{
    Mutex selector;

    constexpr explicit MutexRelease(const Mutex selector) : selector(selector)
    {
    }

    constexpr hal::Operation operation() const
    {
        return mutex::release_operation(selector);
    }
};

} // namespace hal::sync
