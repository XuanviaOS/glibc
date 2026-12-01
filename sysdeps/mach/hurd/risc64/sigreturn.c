#include <hurd.h>
#include <hurd/msg.h>
#include <hurd/signal.h>
#include <hurd/userlink.h>
#include <thread_state.h>
#include <assert.h>
#include <errno.h>
#include <string.h>

extern kern_return_t __thread_set_self_state (int, thread_state_t, natural_t);
libc_hidden_proto (__thread_set_self_state)

static void __attribute__ ((noreturn, noinline))
resume_signal_context (struct sigcontext *context, struct hurd_sigstate *ss)
{
  _hurd_sigstate_unlock (ss);

  mach_port_t reply_port = THREAD_GETMEM (THREAD_SELF, reply_port);
  THREAD_SETMEM (THREAD_SELF, reply_port, MACH_PORT_DEAD);
  if (MACH_PORT_VALID (reply_port))
    (void) __mach_port_mod_refs (__mach_task_self (), reply_port,
                                 MACH_PORT_RIGHT_RECEIVE, -1);
  THREAD_SETMEM (THREAD_SELF, reply_port, context->sc_reply_port);

  kern_return_t error = __thread_set_self_state (MACHINE_FLOAT_STATE_FLAVOR,
                                                  (thread_state_t) context->sc_f,
                                                  MACHINE_FLOAT_STATE_COUNT);
  assert_perror (error);
  error = __thread_set_self_state (MACHINE_THREAD_STATE_FLAVOR,
                                  (thread_state_t) context->sc_x,
                                  MACHINE_THREAD_STATE_COUNT);
  assert_perror (error);
  __builtin_trap ();
}

int
__sigreturn (struct sigcontext *context)
{
  if (context == NULL || (context->sc_mask & _SIG_CANT_MASK))
    return __hurd_fail (EINVAL);

  struct hurd_sigstate *ss = _hurd_self_sigstate ();
  _hurd_sigstate_lock (ss);
  _hurd_userlink_unlink ((struct hurd_userlink *) (context + 1));
  ss->blocked = context->sc_mask;
  ss->intr_port = context->sc_intr_port;

  if (_hurd_sigstate_pending (ss) & ~ss->blocked)
    {
      ss->context = context;
      _hurd_sigstate_unlock (ss);
      __msg_sig_post (_hurd_msgport, 0, 0, __mach_task_self ());
      _hurd_sigstate_lock (ss);
      ss->context = NULL;
    }

  if (context->sc_onstack)
    ss->sigaltstack.ss_flags |= SS_ONSTACK;
  else
    ss->sigaltstack.ss_flags &= ~SS_ONSTACK;

  uintptr_t stack = ALIGN_DOWN (context->sc_sp - sizeof (*context), 16);
  memmove ((void *) stack, context, sizeof (*context));

#if defined __riscv
  register uintptr_t arg_context asm ("a0") = stack;
  register struct hurd_sigstate *arg_ss asm ("a1") = ss;
  asm volatile ("mv sp, a0\n\tjr %2"
                :: "r" (arg_context), "r" (arg_ss),
                   "r" (resume_signal_context) : "memory");
#elif defined __loongarch64
  register uintptr_t arg_context asm ("$a0") = stack;
  register struct hurd_sigstate *arg_ss asm ("$a1") = ss;
  asm volatile ("move $sp, $a0\n\tjirl $zero, %2, 0"
                :: "r" (arg_context), "r" (arg_ss),
                   "r" (resume_signal_context) : "memory");
#else
  register uintptr_t arg_context asm ("$4") = stack;
  register struct hurd_sigstate *arg_ss asm ("$5") = ss;
  register __typeof__ (&resume_signal_context) entry asm ("$25")
    = resume_signal_context;
  asm volatile (".set push\n\t.set noreorder\n\tjr $25\n\tmove $sp, $4\n\t.set pop"
                :: "r" (arg_context), "r" (arg_ss), "r" (entry) : "memory");
#endif
  __builtin_unreachable ();
}
weak_alias (__sigreturn, sigreturn)
