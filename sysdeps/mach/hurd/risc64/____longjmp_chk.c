#include <hurd/signal.h>
#include <jmpbuf-unwind.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <tls.h>

_Noreturn void ____longjmp_chk (__jmp_buf env, int val);

void
____longjmp_chk (__jmp_buf env, int val)
{
  uintptr_t current = (uintptr_t) __builtin_frame_address (0);
  uintptr_t target = _jmpbuf_sp (env);
  struct hurd_sigstate *ss = (__LIBC_NO_TLS () ? NULL
			      : THREAD_GETMEM (THREAD_SELF, _hurd_sigstate));
  bool leaving_altstack = false;

  if (ss != NULL && (ss->sigaltstack.ss_flags & SS_ONSTACK))
    {
      uintptr_t base = (uintptr_t) ss->sigaltstack.ss_sp;
      size_t size = ss->sigaltstack.ss_size;
      leaving_altstack = (current - base < size && target - base >= size);
    }

  if (current > target && !leaving_altstack)
    __fortify_fail ("longjmp causes uninitialized stack frame");
  if (leaving_altstack)
    ss->sigaltstack.ss_flags &= ~SS_ONSTACK;

  __longjmp (env, val);
}
