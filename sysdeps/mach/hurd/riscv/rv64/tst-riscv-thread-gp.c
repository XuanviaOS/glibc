#include <stdint.h>
#include <support/check.h>
#include <support/xthread.h>

static uintptr_t
current_gp (void)
{
  uintptr_t result;
  asm ("mv %0, gp" : "=r" (result));
  return result;
}

static void *
thread_start (void *closure)
{
  return (void *) current_gp ();
}

static int
do_test (void)
{
  uintptr_t parent_gp = current_gp ();
  TEST_VERIFY_EXIT (parent_gp != 0);

  pthread_t thread = xpthread_create (NULL, thread_start, NULL);
  TEST_COMPARE ((uintptr_t) xpthread_join (thread), parent_gp);
  return 0;
}

#include <support/test-driver.c>
