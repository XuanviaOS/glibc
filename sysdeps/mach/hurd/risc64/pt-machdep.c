#include <mach.h>
#include <pt-sysdep.h>
#include <thread_state.h>

int
__thread_set_pcsptp (thread_t thread, int set_pc, void *pc,
                    int set_sp, void *sp, int set_tp, void *tp)
{
  struct machine_thread_state state;
  mach_msg_type_number_t count = MACHINE_THREAD_STATE_COUNT;
  kern_return_t err = __thread_get_state (thread, MACHINE_THREAD_STATE_FLAVOR,
                                         (thread_state_t) &state, &count);
  if (err)
    return err;
  if (count != MACHINE_THREAD_STATE_COUNT)
    return KERN_INVALID_ARGUMENT;
  if (set_pc)
    {
      state.PC = (uintptr_t) pc;
      MACHINE_SET_ENTRY (&state, state.PC);
    }
  if (set_sp)
    state.SP = (uintptr_t) sp;
  if (set_tp)
    state.TP = (uintptr_t) tp;
  return __thread_set_state (thread, MACHINE_THREAD_STATE_FLAVOR,
                             (thread_state_t) &state, count);
}
libc_hidden_def (__thread_set_pcsptp)
