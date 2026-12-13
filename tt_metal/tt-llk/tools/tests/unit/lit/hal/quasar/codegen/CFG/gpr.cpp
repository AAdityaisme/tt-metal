// SPDX-FileCopyrightText: © 2026 Tenstorrent AI ULC
//
// SPDX-License-Identifier: Apache-2.0

// RUN: %split-file %s %t
// RUN: %{quasar_tensix_compile} %{quasar_math_thread} -fno-ipa-icf -c %t/codegen.cpp -o %t/codegen.o
// RUN: %{quasar_objdump} -drz %t/codegen.o > %t/codegen.dump
// RUN: %{quasar_compare_codegen} %t/codegen.dump
// RUN: %{quasar_tensix_compile} %{quasar_math_thread} -DENABLE_LLK_ASSERT -c %t/asserts.cpp -o %t/assert.o
// RUN: %{quasar_objdump} -d %t/assert.o | FileCheck %s --check-prefix=ASSERT

//--- common.h
#pragma once

#include <cstdint>

#include "cfg_defines.h"
#include "hal/cfg.h"

namespace cfg = hal::cfg;

//--- codegen.cpp
#include "common.h"

extern "C" __attribute__((noinline, used)) void gpr_compile_time_transfers()
{
    cfg::read<cfg::Access::TensixCfgUnit, cfg::Scratch[cfg::Thread::Current]>(hal::gpr<4>());
    cfg::read<cfg::Access::TensixCfgUnit, cfg::BufferDescriptorTable[2], 1u /*WordOffset*/>(hal::gpr<6>());
    cfg::write<cfg::Access::TensixCfgUnit, cfg::Scratch[cfg::Thread::T2]>(hal::gpr<5>());
    cfg::write<cfg::Access::TensixCfgUnit, cfg::Packer0.Reg0.SrcAddrOffset>(hal::gpr<7>());
    cfg::write<cfg::Access::TensixCfgUnit, cfg::BufferDescriptorTable[2], cfg::GprTransferSize::Bits32, cfg::Completion::Deferred, 1u /*WordOffset*/>(
        hal::gpr<6>());
    cfg::write<cfg::Access::TensixCfgUnit, cfg::BufferDescriptorTable[4], cfg::GprTransferSize::Bits128, cfg::Completion::Wait>(hal::gpr<8>());
}

extern "C" __attribute__((noinline, used)) void reference_gpr_compile_time_transfers()
{
    TTI_RDCFG(4, SCRATCH_SEC1_val_ADDR32);
    TTI_RDCFG(6, BUFFER_DESCRIPTOR_TABLE_REG2_L1_LIMIT_ADDR_ADDR32);
    TTI_WRCFG(5, ckernel::p_cfg::WRCFG_32b, SCRATCH_SEC2_val_ADDR32);
    TTI_WRCFG(7, ckernel::p_cfg::WRCFG_32b, THCON_PACKER0_REG0_SRC_ADDR_OFFSET_ADDR32);
    TTI_WRCFG(6, ckernel::p_cfg::WRCFG_32b, BUFFER_DESCRIPTOR_TABLE_REG2_L1_LIMIT_ADDR_ADDR32);
    TTI_WRCFG(8, ckernel::p_cfg::WRCFG_128b, BUFFER_DESCRIPTOR_TABLE_REG4_L1_BASE_ADDR_ADDR32);
    TTI_NOP;
}

extern "C" __attribute__((noinline, used)) void gpr_runtime_and_heterogeneous(const std::uint32_t gpr_idx)
{
    cfg::write<cfg::Access::TensixCfgUnit>(
        cfg::set<cfg::AluAccCtrl::Fp32_enabled, 1u>(),
        cfg::from_gpr<cfg::Scratch[cfg::Thread::T0], cfg::GprTransferSize::Bits32, cfg::Completion::Wait>(hal::gpr(gpr_idx)),
        cfg::set<cfg::AluAccCtrl::SFPU_Fp32_enabled, 1u>());
}

extern "C" __attribute__((noinline, used)) void reference_gpr_runtime_and_heterogeneous(const std::uint32_t gpr_idx)
{
    TTI_RMWCIB1(ALU_ACC_CTRL_Fp32_enabled_ADDR32, 0x03, 0x03);
    TT_WRCFG(gpr_idx, ckernel::p_cfg::WRCFG_32b, SCRATCH_SEC0_val_ADDR32);
    TTI_NOP;
}

//--- asserts.cpp
#include "common.h"

extern "C" void reject_gpr_oob(const std::uint32_t gpr_idx)
{
    cfg::write<cfg::Access::TensixCfgUnit, cfg::Scratch[cfg::Thread::T0]>(hal::gpr(gpr_idx));
}

// ASSERT-LABEL: <reject_gpr_oob>:
// ASSERT: ebreak

extern "C" void reject_gpr_128b_unaligned(const std::uint32_t gpr_idx)
{
    cfg::write<cfg::Access::TensixCfgUnit, cfg::BufferDescriptorTable[0], cfg::GprTransferSize::Bits128>(hal::gpr(gpr_idx));
}

// ASSERT-LABEL: <reject_gpr_128b_unaligned>:
// ASSERT: ebreak
