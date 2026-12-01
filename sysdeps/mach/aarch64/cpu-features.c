/* Initialize CPU feature data.  Mach AArch64 version.
   This file is part of the GNU C Library.
   Copyright (C) 2017-2024 Free Software Foundation, Inc.

   The GNU C Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 2.1 of the License, or (at your option) any later version.

   The GNU C Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the GNU C Library; if not, see
   <https://www.gnu.org/licenses/>.  */

#include <array_length.h>
#include <cpu-features.h>
#include <elf/dl-hwcaps.h>
#include <mach/aarch64/mach_aarch64.h>

#define DCZID_DZP_MASK (1 << 4)
#define DCZID_BS_MASK (0xf)

#ifndef SHARED
struct cpu_features _dl_aarch64_cpu_features attribute_hidden;
#endif

static inline void
init_cpu_features (struct cpu_features *cpu_features)
{
  error_t err;
  uint32_t hwcaps[HWCAPS_COUNT];
  mach_msg_type_number_t hwcaps_size = HWCAPS_COUNT;
  uint64_t midr, revidr;

  err = __aarch64_get_hwcaps (__mach_host_self (), hwcaps,
			      &hwcaps_size, &midr, &revidr);
  if (err == KERN_SUCCESS)
    {
      if (hwcaps_size >= 1)
        GLRO (dl_hwcap) = hwcaps[0];
      if (hwcaps_size >= 2)
        GLRO (dl_hwcap2) = hwcaps[1];
      cpu_features->midr_el1 = midr;
    }

  /* Check if ZVA is enabled.  */
  unsigned dczid;
  asm volatile ("mrs %0, dczid_el0" : "=r"(dczid));

  if ((dczid & DCZID_DZP_MASK) == 0)
    cpu_features->zva_size = 4 << (dczid & DCZID_BS_MASK);

  /* Check if BTI is supported.  */
  cpu_features->bti = GLRO (dl_hwcap2) & HWCAP2_BTI;

  /* Check if SVE is supported.  */
  cpu_features->sve = GLRO (dl_hwcap) & HWCAP_SVE;

  /* Check if MOPS is supported.  */
  cpu_features->mops = GLRO (dl_hwcap2) & HWCAP2_MOPS;
}
