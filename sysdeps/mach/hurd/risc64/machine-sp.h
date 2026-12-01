#ifndef _MACHINE_SP_H
#define _MACHINE_SP_H 1

#if defined __loongarch64 || defined __mips64
# define HURD_STACK_REGISTER "$sp"
#else
# define HURD_STACK_REGISTER "sp"
#endif

#define __thread_stack_pointer() \
  ({ register uintptr_t stack_pointer asm (HURD_STACK_REGISTER); stack_pointer; })

#endif
