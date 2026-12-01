#include <errno.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <support/check.h>
#include <support/xunistd.h>

static int
do_test (void)
{
  pid_t child = xfork ();
  if (child == 0)
    for (;;)
      pause ();

  siginfo_t info = { .si_signo = SIGCHLD, .si_pid = child };
  TEST_COMPARE (waitid (P_PID, child, &info, WEXITED | WNOHANG), 0);
  TEST_COMPARE (info.si_signo, 0);
  TEST_COMPARE (info.si_pid, 0);

  TEST_VERIFY_EXIT (kill (child, SIGKILL) == 0);
  TEST_COMPARE (TEMP_FAILURE_RETRY (waitid (P_PID, child, &info, WEXITED)), 0);
  TEST_COMPARE (info.si_signo, SIGCHLD);
  TEST_COMPARE (info.si_pid, child);
  TEST_COMPARE (info.si_code, CLD_KILLED);
  TEST_COMPARE (info.si_status, SIGKILL);
  return 0;
}

#include <support/test-driver.c>
