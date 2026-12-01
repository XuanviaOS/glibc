#ifndef _HURD_MIPS64EL_LDSODEFS_H
#define _HURD_MIPS64EL_LDSODEFS_H 1

#include_next <ldsodefs.h>

/* GNU ld uses SYSV ABI version 5 for DT_MIPS_XHASH.  The MIPS
   dynamic linker already handles that hash format.  */
#undef VALID_ELF_ABIVERSION
#define VALID_ELF_ABIVERSION(osabi, ver) \
  ((ver) == 0 || ((osabi) == ELFOSABI_SYSV && (ver) == 5) \
   || ((osabi) == ELFOSABI_GNU && (ver) < LIBC_ABI_MAX))

#endif
