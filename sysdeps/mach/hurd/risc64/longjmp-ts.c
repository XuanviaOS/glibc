#include <pointer_guard.h>
#include <setjmp.h>
#include <thread_state.h>

void
_hurd_longjmp_thread_state (void *state, jmp_buf env, int value)
{
  struct machine_thread_state *registers = state;
  const struct __jmp_buf_internal_tag *saved = env[0].__jmpbuf;
  uintptr_t pc = saved->__pc;
  uintptr_t sp = saved->__sp;
#if defined __riscv
  registers->x[1] = pc;
  registers->x[8] = saved->__regs[0];
  registers->x[9] = saved->__regs[1];
  for (unsigned int index = 2; index < 12; ++index)
    registers->x[16 + index] = saved->__regs[index];
#elif defined __loongarch64
  PTR_DEMANGLE (pc);
  PTR_DEMANGLE (sp);
  registers->x[1] = pc;
  registers->x[21] = saved->__x;
  registers->x[22] = saved->__fp;
  for (unsigned int index = 0; index < 9; ++index)
    registers->x[23 + index] = saved->__regs[index];
#else
  registers->x[31] = pc;
  registers->x[30] = saved->__fp;
  registers->x[28] = saved->__gp;
  for (unsigned int index = 0; index < 8; ++index)
    registers->x[16 + index] = saved->__regs[index];
#endif
  registers->PC = pc;
  registers->SP = sp;
  registers->SYSRETURN = value == 0 ? 1 : value;
}
