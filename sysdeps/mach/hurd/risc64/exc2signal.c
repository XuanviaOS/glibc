#include <hurd.h>
#include <hurd/signal.h>
#include <mach/exception.h>

void
_hurd_exception2signal (struct hurd_signal_detail *detail, int *signo)
{
  detail->error = 0;
  switch (detail->exc)
    {
    case EXC_BAD_ACCESS:
      detail->error = detail->exc_code;
      if (detail->exc_code == KERN_INVALID_ADDRESS
          || detail->exc_code == KERN_MEMORY_FAILURE)
        {
          *signo = SIGSEGV;
          detail->code = SEGV_MAPERR;
        }
      else if (detail->exc_code == KERN_PROTECTION_FAILURE
               || detail->exc_code == KERN_WRITE_PROTECTION_FAILURE)
        {
          *signo = SIGSEGV;
          detail->code = SEGV_ACCERR;
        }
      else
        {
          *signo = SIGBUS;
          detail->code = BUS_ADRERR;
        }
      break;
    case EXC_BAD_INSTRUCTION:
      *signo = SIGILL;
      detail->code = ILL_ILLOPC;
      break;
    case EXC_ARITHMETIC:
      *signo = SIGFPE;
#ifdef __mips64
      if (detail->exc_code == EXC_MIPS64EL_OVERFLOW)
        {
          detail->code = FPE_INTOVF;
          break;
        }
#endif
      detail->code = FPE_FLTINV;
      break;
    case EXC_BREAKPOINT:
      *signo = SIGTRAP;
      detail->code = TRAP_BRKPT;
      break;
    case EXC_EMULATION:
    case EXC_SOFTWARE:
      *signo = SIGEMT;
      detail->code = 0;
      break;
    default:
      *signo = SIGIOT;
      detail->code = detail->exc;
      break;
    }
}
libc_hidden_def (_hurd_exception2signal)

void
_hurd_exception2signal_legacy (struct hurd_signal_detail *detail, int *signo)
{
  _hurd_exception2signal (detail, signo);
  detail->code = detail->exc == EXC_BAD_ACCESS ? detail->exc_subcode : 0;
}
