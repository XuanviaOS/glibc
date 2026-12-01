#ifndef _BITS_SIGCONTEXT_H
#define _BITS_SIGCONTEXT_H 1

#if !defined _SIGNAL_H && !defined _SYS_UCONTEXT_H
# error "Never use <bits/sigcontext.h> directly; include <signal.h> instead."
#endif

#include <bits/types/__sigset_t.h>

struct sigcontext
{
  int sc_onstack;
  __sigset_t sc_mask;
  unsigned int sc_reply_port;
  unsigned int sc_intr_port;
  int sc_error;

  unsigned long int sc_x[32];
#if defined __mips64
  unsigned long int sc_lo;
  unsigned long int sc_hi;
#endif
  unsigned long int sc_pc;
#if defined __mips64
  unsigned long int sc_userlocal;
#endif

  unsigned long int sc_f[32];
#if defined __loongarch64
  unsigned long int sc_fcc;
#endif
#if defined __mips64
  unsigned int sc_fcsr;
  unsigned int sc_fp_reserved;
#else
  unsigned long int sc_fcsr;
#endif
};

#if defined __riscv
# define sc_riscv64_thread_state sc_x
# define sc_sp sc_x[2]
#elif defined __loongarch64
# define sc_loongarch64_thread_state sc_x
# define sc_sp sc_x[3]
#elif defined __mips64
# define sc_mips64el_thread_state sc_x
# define sc_sp sc_x[29]
#endif

#endif
