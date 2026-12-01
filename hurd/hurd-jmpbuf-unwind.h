#ifndef _HURD_JMPBUF_UNWIND_H
#define _HURD_JMPBUF_UNWIND_H

#include <jmpbuf-unwind.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>

static inline bool
hurd_jmpbuf_unwinds (__jmp_buf env, const void *address, const stack_t *stack)
{
  uintptr_t sp = _jmpbuf_sp (env);
  if (stack->ss_flags & SS_ONSTACK)
    {
      uintptr_t base = (uintptr_t) stack->ss_sp;
      bool address_onstack = (uintptr_t) address - base < stack->ss_size;
      bool target_onstack = sp - base < stack->ss_size;
      if (address_onstack != target_onstack)
        return address_onstack;
    }
  return (uintptr_t) address < sp;
}

#endif
