#include <hurd.h>
#include <pt-internal.h>
#include <thread_state.h>

int
__pthread_setup (struct __pthread *thread,
                 void (*entry_point) (struct __pthread *, void *(*)(void *),
                                      void *),
                 void *(*start_routine) (void *), void *arg)
{
  struct machine_thread_state state = { 0 };

  if (thread->kernel_thread == __hurd_thread_self ())
    return 0;

  if (thread->guardsize)
    {
      kern_return_t err = __vm_protect (__mach_task_self (),
                                        (vm_address_t) thread->stackaddr,
                                        thread->guardsize, 0, VM_PROT_NONE);
      if (err)
        return err;
    }

  MACHINE_THREAD_STATE_SETUP_CALL (&state, thread->stackaddr,
                                   (thread->stacksize
                                    + round_page (thread->guardsize)),
                                   entry_point);
  state.MACHINE_ARG (0) = (uintptr_t) thread;
  state.MACHINE_ARG (1) = (uintptr_t) start_routine;
  state.MACHINE_ARG (2) = (uintptr_t) arg;
  state.TP = HURD_RAW_TP (thread->tcb);
  thread->mcontext.pc = entry_point;
  thread->mcontext.sp = (void *) state.SP;

  return __thread_set_state (thread->kernel_thread, MACHINE_THREAD_STATE_FLAVOR,
                             (thread_state_t) &state,
                             MACHINE_THREAD_STATE_COUNT);
}
