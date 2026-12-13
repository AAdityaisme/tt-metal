// SPDX-FileCopyrightText: © 2026 Tenstorrent AI ULC
//
// SPDX-License-Identifier: Apache-2.0

// RUN: %split-file %s %t
// RUN: %{quasar_tensix_compile} %{quasar_unpack_thread} -fno-ipa-icf -c %t/codegen.cpp -o %t/unpack.o
// RUN: %{quasar_objdump} -drz %t/unpack.o > %t/unpack.dump
// RUN: %{quasar_compare_codegen} %t/unpack.dump
// RUN: %{quasar_tensix_compile} %{quasar_math_thread} -fno-ipa-icf -c %t/codegen.cpp -o %t/math.o
// RUN: %{quasar_objdump} -drz %t/math.o > %t/math.dump
// RUN: %{quasar_compare_codegen} %t/math.dump
// RUN: %{quasar_tensix_compile} %{quasar_pack_thread} -fno-ipa-icf -c %t/codegen.cpp -o %t/pack.o
// RUN: %{quasar_objdump} -drz %t/pack.o > %t/pack.dump
// RUN: %{quasar_compare_codegen} %t/pack.dump
// RUN: %{quasar_tensix_compile} %{quasar_unpack_thread} -DENABLE_LLK_ASSERT -c %t/asserts.cpp -o %t/assert.o
// RUN: %{quasar_objdump} -d %t/assert.o | FileCheck %s --check-prefix=ASSERT

//--- common.h
#pragma once

#include <cstdint>

#include "hal/sync.h"

namespace hs = hal::sync;

//--- codegen.cpp
#include "common.h"

// Encoding must match raw instruction words without issuing instructions or MMIO.

extern "C" __attribute__((noinline, used)) std::uint32_t encode_mutex_acquire(hs::Mutex selector)
{
    return hs::MutexAcquire {selector}.operation();
}

extern "C" __attribute__((noinline, used)) std::uint32_t reference_encode_mutex_acquire(hs::Mutex selector)
{
    return TT_OP_ATGETM(hal::to_underlying(selector));
}

extern "C" __attribute__((noinline, used)) std::uint32_t encode_mutex_release(hs::Mutex selector)
{
    return hs::MutexRelease {selector}.operation();
}

extern "C" __attribute__((noinline, used)) std::uint32_t reference_encode_mutex_release(hs::Mutex selector)
{
    return TT_OP_ATRELM(hal::to_underlying(selector));
}

//--- asserts.cpp
#include "common.h"

// Each invalid runtime operand must emit its own ebreak. One probe per check
// keeps the expectation independent of how many checks an operand violates.

extern "C" void reject_invalid_mutex_acquire()
{
    (void)hs::MutexAcquire {static_cast<hs::Mutex>(6)}.operation();
}

// ASSERT-LABEL: <reject_invalid_mutex_acquire>:
// ASSERT: ebreak
// ASSERT: ret

extern "C" void reject_invalid_mutex_release()
{
    (void)hs::MutexRelease {static_cast<hs::Mutex>(6)}.operation();
}

// ASSERT-LABEL: <reject_invalid_mutex_release>:
// ASSERT: ebreak
// ASSERT: ret
