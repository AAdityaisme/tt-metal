// SPDX-FileCopyrightText: © 2026 Tenstorrent AI ULC
//
// SPDX-License-Identifier: Apache-2.0

// clang-format off
// DEFINE: %{diagnose} = %{quasar_tensix_diagnose} %{quasar_unpack_thread}
// RUN: %split-file %s %t
// RUN: %{diagnose} %t/valid.cpp
// RUN: %{diagnose} -DENABLE_LLK_ASSERT %t/valid.cpp
// RUN: not %{diagnose} %t/mutex-acquire.cpp 2>&1 | FileCheck %s --check-prefix=INVALID
// RUN: not %{diagnose} %t/mutex-release.cpp 2>&1 | FileCheck %s --check-prefix=INVALID
// RUN: not %{diagnose} %t/mutex-acquire-empty.cpp 2>&1 | FileCheck %s --check-prefix=MISSING_SELECTOR
// RUN: not %{diagnose} %t/mutex-release-empty.cpp 2>&1 | FileCheck %s --check-prefix=MISSING_SELECTOR

// INVALID: error: {{.*}}__builtin_trap(){{.*}} is not a constant expression
// MISSING_SELECTOR: error: no matching function for call to 'hal::sync::Mutex{{Acquire|Release}}::Mutex{{Acquire|Release}}({{.*}})'
// clang-format on

//--- common.h
#include "hal/sync.h"

namespace hs = hal::sync;

//--- valid.cpp
#include "common.h"

// Full instruction words, including boundary values.
static_assert(hs::MutexAcquire {hs::Mutex::M0}.operation() == 0xa0000000u);
static_assert(hs::MutexAcquire {hs::Mutex::M5}.operation() == 0xa0000005u);
static_assert(hs::MutexRelease {hs::Mutex::M3}.operation() == 0xa1000003u);

// Direct argument-taking encoders remain usable; descriptors cover their runtime codegen.
static_assert(hs::mutex::acquire_operation(hs::Mutex::M5) == 0xa0000005u);
static_assert(hs::mutex::release_operation(hs::Mutex::M3) == 0xa1000003u);

// Template encoders remain usable directly.
static_assert(hs::mutex::acquire_operation<hs::Mutex::M5>() == 0xa0000005u);
static_assert(hs::mutex::release_operation<hs::Mutex::M3>() == 0xa1000003u);

//--- mutex-acquire.cpp
#include "common.h"

constexpr std::uint32_t bad = hs::MutexAcquire {static_cast<hs::Mutex>(6)}.operation();

//--- mutex-release.cpp
#include "common.h"

constexpr std::uint32_t bad = hs::MutexRelease {static_cast<hs::Mutex>(6)}.operation();

//--- mutex-acquire-empty.cpp
#include "common.h"

constexpr hs::MutexAcquire missing {};

//--- mutex-release-empty.cpp
#include "common.h"

constexpr hs::MutexRelease missing {};
