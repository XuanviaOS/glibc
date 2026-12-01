#include <hurd.h>
#include <hurd/signal.h>
#include <hurd/userlink.h>
#include <mach/exception.h>
#include <sys/ucontext.h>
#include <thread_state.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "hurdfault.h"
#include <intr-msg.h>

struct signal_frame
{
  struct sigcontext context;
  struct hurd_userlink link;
  ucontext_t user_context;
  siginfo_t info;
  __sighandler_t handler;
  mach_msg_header_t *reply;
  mach_msg_option_t options;
  mach_msg_size_t size;
  mach_port_t name;
  bool siginfo;
};

_Static_assert (offsetof (struct signal_frame, link)
                == sizeof (struct sigcontext), "signal cleanup link offset");
_Static_assert (offsetof (struct sigcontext, sc_pc)
                - offsetof (struct sigcontext, sc_x)
                == offsetof (struct machine_thread_state, pc), "saved PC offset");
_Static_assert (offsetof (struct sigcontext, sc_f)
                - offsetof (struct sigcontext, sc_x)
                == sizeof (struct machine_thread_state), "saved GPR size");
_Static_assert (offsetof (struct sigcontext, sc_fcsr)
                - offsetof (struct sigcontext, sc_f)
                == offsetof (struct machine_float_state, fcsr), "saved FCSR offset");
_Static_assert (sizeof (struct sigcontext) - offsetof (struct sigcontext, sc_f)
                == sizeof (struct machine_float_state), "saved FPR size");

static void __attribute__ ((noreturn))
signal_trampoline (struct signal_frame *frame)
{
  struct sigcontext *context = &frame->context;
  if (frame->reply != NULL)
    context->sc_x[offsetof (struct machine_thread_state, SYSRETURN)
                  / sizeof (context->sc_x[0])]
      = __mach_msg_trap (frame->reply, frame->options, 0, frame->size,
                         frame->name, _hurd_interrupted_rpc_timeout,
                         MACH_PORT_NULL);

  if (frame->siginfo)
    {
      frame->user_context.uc_mcontext = *context;
      frame->user_context.uc_sigmask = context->sc_mask;
      ((void (*) (int, siginfo_t *, void *)) frame->handler)
        (frame->info.si_signo, &frame->info, &frame->user_context);
      memcpy (context->sc_x, frame->user_context.uc_mcontext.sc_x,
              sizeof (struct machine_thread_state));
      memcpy (context->sc_f, frame->user_context.uc_mcontext.sc_f,
              sizeof (struct machine_float_state));
      context->sc_mask = frame->user_context.uc_sigmask & ~_SIG_CANT_MASK;
    }
  else
    ((void (*) (int, long int, struct sigcontext *)) frame->handler)
      (frame->info.si_signo, frame->info.si_code, context);

  __sigreturn (context);
  __builtin_trap ();
}

struct sigcontext *
_hurd_setup_sighandler (struct hurd_sigstate *ss,
                        const struct sigaction *action, __sighandler_t handler,
                        int signo, struct hurd_signal_detail *detail,
                        int rpc_wait, struct machine_thread_all_state *state)
{
  if (ss->context != NULL)
    {
      if (!_hurdsig_catch_memory_fault (ss->context))
        {
          memcpy (&state->basic, ss->context->sc_x, sizeof (state->basic));
          memcpy (&state->fpu, ss->context->sc_f, sizeof (state->fpu));
          state->set |= (1 << MACHINE_THREAD_STATE_FLAVOR)
                        | (1 << MACHINE_FLOAT_STATE_FLAVOR);
        }
      _hurdsig_end_catch_fault ();
    }
  if (!machine_get_basic_state (ss->thread, state))
    return NULL;

  uintptr_t stack = state->basic.SP;
  bool on_altstack = (ss->sigaltstack.ss_flags & SS_ONSTACK) != 0;
  bool use_altstack = (action->sa_flags & SA_ONSTACK) != 0
                      && !(ss->sigaltstack.ss_flags & (SS_DISABLE | SS_ONSTACK));
  if (use_altstack)
    stack = (uintptr_t) ss->sigaltstack.ss_sp + ss->sigaltstack.ss_size;

  struct signal_frame *frame = (void *) ALIGN_DOWN (stack - sizeof (*frame), 16);
  if (_hurdsig_catch_fault (__sigmask (SIGSEGV) | __sigmask (SIGBUS),
                            frame, frame + 1))
    {
      _hurdsig_end_catch_fault ();
      return NULL;
    }

  frame->context.sc_onstack = on_altstack;
  memcpy (frame->context.sc_x, &state->basic, sizeof (state->basic));
  if (!machine_get_state (ss->thread, state, MACHINE_FLOAT_STATE_FLAVOR,
                          &state->fpu, frame->context.sc_f, sizeof (state->fpu)))
    {
      _hurdsig_end_catch_fault ();
      return NULL;
    }

  frame->handler = handler;
  frame->siginfo = (action->sa_flags & SA_SIGINFO) != 0;
  frame->info = (siginfo_t) { .si_signo = signo, .si_code = detail->code,
                             .si_errno = detail->error };
  if (frame->siginfo)
    {
      frame->info.si_pid = -1;
      frame->info.si_uid = -1;
      frame->info.si_addr = (void *) (uintptr_t) (detail->exc == EXC_BAD_ACCESS
                            ? detail->exc_subcode : state->basic.PC);
      frame->user_context.uc_flags = 0;
      frame->user_context.uc_link = NULL;
      frame->user_context.uc_stack = ss->sigaltstack;
    }
  else if (detail->exc != 0)
    {
      int legacy_signo;
      _hurd_exception2signal_legacy (detail, &legacy_signo);
      assert (legacy_signo == signo);
      frame->info.si_code = detail->code;
    }

  frame->reply = NULL;
  if (rpc_wait)
    {
      frame->reply = (void *) HURD_MSG_ADDRESS (&state->basic);
      frame->options = (state->basic.MACHINE_ARG (1) & ~MACH_SEND_MSG)
                       | MACH_RCV_TIMEOUT;
      frame->size = state->basic.MACHINE_ARG (3);
      frame->name = state->basic.MACHINE_ARG (4);
    }

  extern void _hurdsig_longjmp_from_handler (void *, jmp_buf, int);
  frame->link = (struct hurd_userlink)
    { .cleanup = _hurdsig_longjmp_from_handler,
      .cleanup_data = &frame->context,
      .thread = { .next = ss->active_resources,
                  .prevp = &ss->active_resources } };
  if (frame->link.thread.next != NULL)
    frame->link.thread.next->thread.prevp = &frame->link.thread.next;
  ss->active_resources = &frame->link;
  _hurdsig_end_catch_fault ();

  if (use_altstack)
    ss->sigaltstack.ss_flags |= SS_ONSTACK;
  state->basic.SP = (uintptr_t) frame;
  state->basic.PC = (uintptr_t) signal_trampoline;
  state->basic.MACHINE_ARG (0) = (uintptr_t) frame;
  MACHINE_SET_ENTRY (&state->basic, state->basic.PC);
  return &frame->context;
}
