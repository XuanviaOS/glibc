#ifndef _HURD_SIGINFO_FROM_DETAIL_H
#define _HURD_SIGINFO_FROM_DETAIL_H 1

#include <hurd/signal.h>
#include <mach/exception.h>

static inline void
hurd_siginfo_from_detail (siginfo_t *info, int signo,
			  const struct hurd_signal_detail *detail,
			  uintptr_t pc)
{
  *info = (siginfo_t) { .si_signo = signo, .si_code = detail->code,
		       .si_errno = detail->error };
  if (signo == SIGCHLD && detail->exc == 0 && detail->exc_code > 0)
    {
      info->si_pid = detail->exc_code;
      info->si_status = detail->exc_subcode;
    }
  else if (detail->exc == EXC_BAD_ACCESS && (signo == SIGBUS || signo == SIGSEGV))
    info->si_addr = (void *) (uintptr_t) detail->exc_subcode;
  else if (detail->exc != 0)
    {
      if (signo == SIGILL || signo == SIGFPE || signo == SIGTRAP
	  || signo == SIGBUS || signo == SIGSEGV)
	info->si_addr = (void *) pc;
    }
  else if (detail->code == SI_USER)
    {
      info->si_pid = -1;
      info->si_uid = -1;
    }
}

#endif
