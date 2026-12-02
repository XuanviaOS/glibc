#include <signal.h>
#include <support/check.h>
#include <support/xsignal.h>
#include <support/xunistd.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t delivered_signo;
static volatile sig_atomic_t delivered_code;
static volatile sig_atomic_t delivered_pid;
static volatile sig_atomic_t delivered_status;

static void
child_handler (int signo, siginfo_t *info, void *context)
{
  delivered_code = info->si_code;
  delivered_pid = info->si_pid;
  delivered_status = info->si_status;
  delivered_signo = signo;
}

static void
check_child_status (const sigset_t *waiting, int expected_code,
                    int expected_status)
{
  delivered_signo = 0;
  pid_t child = xfork ();
  if (child == 0)
    {
      if (expected_code == CLD_EXITED)
        _exit (expected_status);
      raise (expected_status);
      _exit (1);
    }

  while (delivered_signo == 0)
    sigsuspend (waiting);

  int status;
  xwaitpid (child, &status, 0);
  TEST_COMPARE (delivered_signo, SIGCHLD);
  TEST_COMPARE (delivered_code, expected_code);
  TEST_COMPARE (delivered_pid, child);
  TEST_COMPARE (delivered_status, expected_status);
  if (expected_code == CLD_EXITED)
    {
      TEST_VERIFY (WIFEXITED (status));
      TEST_COMPARE (WEXITSTATUS (status), expected_status);
    }
  else
    {
      TEST_VERIFY (WIFSIGNALED (status));
      TEST_COMPARE (WTERMSIG (status), expected_status);
    }
}

static int
do_test (void)
{
  struct sigaction action = { .sa_sigaction = child_handler,
			      .sa_flags = SA_SIGINFO };
  sigemptyset (&action.sa_mask);
  xsigaction (SIGCHLD, &action, NULL);

  sigset_t block, original;
  sigemptyset (&block);
  sigaddset (&block, SIGCHLD);
  TEST_VERIFY_EXIT (sigprocmask (SIG_BLOCK, &block, &original) == 0);

  sigset_t waiting = original;
  sigdelset (&waiting, SIGCHLD);
  check_child_status (&waiting, CLD_EXITED, 42);
  check_child_status (&waiting, CLD_KILLED, SIGKILL);

  TEST_COMPARE (sigprocmask (SIG_SETMASK, &original, NULL), 0);
  return 0;
}

#include <support/test-driver.c>
