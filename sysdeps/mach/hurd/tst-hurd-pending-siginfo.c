#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <string.h>
#include <support/check.h>
#include <unistd.h>

static void
check_pending_signal (const sigset_t *set, int expected,
		      const struct timespec *timeout)
{
  const struct timespec zero = { 0 };
  sigset_t pending;
  siginfo_t info;
  memset (&info, 0xa5, sizeof (info));

  TEST_COMPARE (sigpending (&pending), 0);
  TEST_VERIFY_EXIT (sigismember (&pending, SIGUSR1) == 1);
  TEST_COMPARE (timeout == NULL ? sigwaitinfo (set, &info)
		: sigtimedwait (set, &info, timeout), SIGUSR1);
  TEST_COMPARE (info.si_signo, SIGUSR1);
  TEST_COMPARE (info.si_code, expected);
  TEST_COMPARE (info.si_errno, 0);

  TEST_COMPARE (sigpending (&pending), 0);
  TEST_COMPARE (sigismember (&pending, SIGUSR1), 0);
  TEST_COMPARE (sigtimedwait (set, &info, &zero), -1);
  TEST_COMPARE (errno, EAGAIN);
}

static int
do_test (void)
{
  const struct timespec zero = { 0 };
  sigset_t set;
  sigemptyset (&set);
  sigaddset (&set, SIGUSR1);
  TEST_COMPARE (sigprocmask (SIG_BLOCK, &set, NULL), 0);

  TEST_COMPARE (kill (getpid (), SIGUSR1), 0);
  check_pending_signal (&set, SI_USER, NULL);

  TEST_COMPARE (pthread_kill (pthread_self (), SIGUSR1), 0);
  check_pending_signal (&set, SIGUSR1, &zero);

  return 0;
}

#include <support/test-driver.c>
