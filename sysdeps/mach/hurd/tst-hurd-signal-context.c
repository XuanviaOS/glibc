#include <setjmp.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/ucontext.h>
#include <unistd.h>

#include <support/check.h>

#ifdef TEST_HURD_ALTSTACK
static const bool test_altstack = true;
#else
static const bool test_altstack = false;
#endif

static stack_t altstack;
static sigjmp_buf fault_return;
static void *fault_address;
static volatile sig_atomic_t outer_ok;
static volatile sig_atomic_t inner_ok;
static volatile sig_atomic_t pending_ok;
static volatile sig_atomic_t fault_ok;

static int
on_altstack (const void *local)
{
  stack_t current;
  return ((uintptr_t) local - (uintptr_t) altstack.ss_sp < altstack.ss_size
	  && sigaltstack (NULL, &current) == 0
	  && (current.ss_flags & SS_ONSTACK));
}

static void
inner_handler (int signo)
{
  inner_ok = signo == SIGUSR2 && on_altstack (&signo);
}

static void
pending_handler (int signo)
{
  pending_ok = signo == SIGALRM && on_altstack (&signo);
}

static void
outer_handler (int signo, siginfo_t *info, void *data)
{
  ucontext_t *context = data;
  outer_ok = (context != NULL && signo == SIGUSR1 && info->si_signo == signo
	      && info->si_code == SI_USER && info->si_errno == 0
	      && !(context->uc_stack.ss_flags & SS_ONSTACK)
	      && sigismember (&context->uc_sigmask, SIGALRM) == 1
	      && sigismember (&context->uc_sigmask, SIGUSR1) == 0
	      && (test_altstack
		  ? (on_altstack (&signo)
		     && context->uc_stack.ss_sp == altstack.ss_sp
		     && context->uc_stack.ss_size == altstack.ss_size
		     && kill (getpid (), SIGUSR2) == 0 && inner_ok
		     && kill (getpid (), SIGALRM) == 0 && !pending_ok
		     && sigdelset (&context->uc_sigmask, SIGALRM) == 0
		     && on_altstack (&signo))
		  : (context->uc_stack.ss_flags & SS_DISABLE) != 0)
	      && sigaddset (&context->uc_sigmask, SIGUSR2) == 0);
}

static void
fault_handler (int signo, siginfo_t *info, void *data)
{
  fault_ok = (signo == SIGSEGV && info->si_signo == SIGSEGV
	      && info->si_code == SEGV_ACCERR && info->si_addr == fault_address
	      && (!test_altstack || on_altstack (&signo)));
  siglongjmp (fault_return, 1);
}

static int
do_test (void)
{
  sigset_t mask;
  stack_t current;
  struct sigaction action = { 0 };

  TEST_COMPARE (sigemptyset (&mask), 0);
  TEST_COMPARE (sigaddset (&mask, SIGALRM), 0);
  TEST_COMPARE (sigprocmask (SIG_SETMASK, &mask, NULL), 0);

  TEST_COMPARE (sigemptyset (&action.sa_mask), 0);
  if (test_altstack)
    {
      altstack.ss_size = 4 * SIGSTKSZ;
      altstack.ss_sp = malloc (altstack.ss_size);
      TEST_VERIFY_EXIT (altstack.ss_sp != NULL);
      TEST_COMPARE (sigaltstack (&altstack, NULL), 0);
      action.sa_flags = SA_ONSTACK;
      action.sa_handler = inner_handler;
      TEST_COMPARE (sigaction (SIGUSR2, &action, NULL), 0);
      action.sa_handler = pending_handler;
      TEST_COMPARE (sigaction (SIGALRM, &action, NULL), 0);
    }

  action.sa_flags = SA_SIGINFO | (test_altstack ? SA_ONSTACK : 0);
  action.sa_sigaction = outer_handler;
  TEST_COMPARE (sigaction (SIGUSR1, &action, NULL), 0);
  TEST_COMPARE (kill (getpid (), SIGUSR1), 0);
  if (test_altstack)
    {
      TEST_COMPARE (inner_ok, 1);
      TEST_COMPARE (pending_ok, 1);
    }
  TEST_COMPARE (outer_ok, 1);
  TEST_COMPARE (sigaltstack (NULL, &current), 0);
  TEST_COMPARE (current.ss_flags & SS_ONSTACK, 0);
  TEST_COMPARE (sigprocmask (SIG_SETMASK, NULL, &mask), 0);
  TEST_COMPARE (sigismember (&mask, SIGUSR2), 1);

  action.sa_sigaction = fault_handler;
  TEST_COMPARE (sigaction (SIGSEGV, &action, NULL), 0);
  size_t page_size = getpagesize ();
  fault_address = mmap (NULL, page_size, PROT_NONE,
			MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  TEST_VERIFY_EXIT (fault_address != MAP_FAILED);
  if (sigsetjmp (fault_return, 1) == 0)
    {
      (void) *(volatile char *) fault_address;
      FAIL_EXIT1 ("reading a PROT_NONE page did not fault");
    }
  TEST_COMPARE (fault_ok, 1);
  TEST_COMPARE (munmap (fault_address, page_size), 0);
  TEST_COMPARE (sigaltstack (NULL, &current), 0);
  TEST_COMPARE (current.ss_flags & SS_ONSTACK, 0);
  if (test_altstack)
    {
      current.ss_flags = SS_DISABLE;
      TEST_COMPARE (sigaltstack (&current, NULL), 0);
      free (altstack.ss_sp);
    }
  return 0;
}

#include <support/test-driver.c>
