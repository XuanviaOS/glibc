#ifndef _HURD_RISC64_SYSDEP_H
#define _HURD_RISC64_SYSDEP_H 1

#define STACK_GROWTH_DOWN 1

#include <sysdeps/mach/sysdep.h>

#if defined __mips64
# undef ENTRY
# include <sysdeps/unix/mips/sysdep.h>
#else
# include <sysdeps/unix/sysdep.h>
# ifdef __loongarch64
#  include <sysdeps/loongarch/sysdep.h>
# endif
#endif

#ifdef __ASSEMBLER__
# undef ENTRY
# ifdef __riscv
#  define L(label) .L ## label
# endif
# ifdef __mips64
#  define ENTRY(name) \
  .globl name; .align 2; .ent name, 0; name:; cfi_startproc;
# else
#  undef END
#  define ENTRY(name) \
  .globl name; .type name, @function; .p2align 2; name:; cfi_startproc;
#  define END(name) cfi_endproc; .size name, . - name
# endif
#else
# define RETURN_TO_TRAMPOLINE()
# if defined __riscv
#  define HURD_RETURN_ASM "mv sp, %0\n\tjr %1"
#  define HURD_RETURN_REGISTER "a0"
# elif defined __loongarch64
#  define HURD_RETURN_ASM "move $sp, %0\n\tjirl $zero, %1, 0"
#  define HURD_RETURN_REGISTER "$a0"
# else
#  define HURD_RETURN_ASM \
  ".set push\n\t.set noreorder\n\tmove $25, %1\n\tjr $25\n\tmove $sp, %0\n\t.set pop"
#  define HURD_RETURN_REGISTER "$2"
# endif
# define RETURN_TO(stack, pc, value) \
  do { \
    register uintptr_t result asm (HURD_RETURN_REGISTER) = (uintptr_t) (value); \
    asm volatile (HURD_RETURN_ASM :: "r" (stack), "r" (pc), "r" (result) \
                  : "memory" \
                    HURD_RETURN_CLOBBER); \
    __builtin_unreachable (); \
  } while (0)
# if defined __mips64
#  define HURD_RETURN_CLOBBER , "$25"
# else
#  define HURD_RETURN_CLOBBER
# endif
#endif

#endif
