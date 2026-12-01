#ifndef _HURD_RISC64_THREAD_STATE_H
#define _HURD_RISC64_THREAD_STATE_H 1

#include <mach/thread_status.h>
#include <libc-pointer-arith.h>

#if defined __riscv && __riscv_xlen == 64
# define machine_thread_state riscv64_thread_state
# define machine_float_state riscv64_float_state
# define MACHINE_THREAD_STATE_FLAVOR RISCV64_THREAD_STATE
# define MACHINE_THREAD_STATE_COUNT RISCV64_THREAD_STATE_COUNT
# define MACHINE_FLOAT_STATE_FLAVOR RISCV64_FLOAT_STATE
# define MACHINE_FLOAT_STATE_COUNT RISCV64_FLOAT_STATE_COUNT
# define SP x[2]
# define TP x[4]
# define SYSRETURN x[10]
# define MACHINE_ARG(index) x[10 + (index)]
# define MACHINE_TRAP_REG x[17]
# define MACHINE_MSG_BACKUP x[5]
# define MACHINE_TRAP_OPCODE 0x00000073U
# define MACHINE_SETUP_CALL_REGS(state, entry) \
  asm ("mv %0, gp" : "=r" ((state)->x[3]))
#elif defined __loongarch64
# define machine_thread_state loongarch64_thread_state
# define machine_float_state loongarch64_float_state
# define MACHINE_THREAD_STATE_FLAVOR LOONGARCH64_THREAD_STATE
# define MACHINE_THREAD_STATE_COUNT LOONGARCH64_THREAD_STATE_COUNT
# define MACHINE_FLOAT_STATE_FLAVOR LOONGARCH64_FLOAT_STATE
# define MACHINE_FLOAT_STATE_COUNT LOONGARCH64_FLOAT_STATE_COUNT
# define SP x[3]
# define TP x[2]
# define SYSRETURN x[4]
# define MACHINE_ARG(index) x[4 + (index)]
# define MACHINE_TRAP_REG x[12]
# define MACHINE_MSG_BACKUP x[13]
# define MACHINE_TRAP_OPCODE 0x002b0000U
#elif defined __mips64 && defined __MIPSEL__ && _MIPS_SIM == _ABI64
# define machine_thread_state mips64el_thread_state
# define machine_float_state mips64el_float_state
# define MACHINE_THREAD_STATE_FLAVOR MIPS64EL_THREAD_STATE
# define MACHINE_THREAD_STATE_COUNT MIPS64EL_THREAD_STATE_COUNT
# define MACHINE_FLOAT_STATE_FLAVOR MIPS64EL_FLOAT_STATE
# define MACHINE_FLOAT_STATE_COUNT MIPS64EL_FLOAT_STATE_COUNT
# define SP x[29]
# define TP userlocal
# define SYSRETURN x[2]
# define MACHINE_ARG(index) x[4 + (index)]
# define MACHINE_TRAP_REG x[2]
# define MACHINE_MSG_BACKUP x[12]
# define MACHINE_TRAP_OPCODE 0x0000000cU
# define MACHINE_SET_ENTRY(state, entry) ((state)->x[25] = (entry))
#else
# error Unsupported GNU/Hurd machine ABI
#endif

#ifndef MACHINE_SET_ENTRY
# define MACHINE_SET_ENTRY(state, entry) ((void) 0)
#endif
#ifndef MACHINE_SETUP_CALL_REGS
# define MACHINE_SETUP_CALL_REGS(state, entry) \
  MACHINE_SET_ENTRY (state, (uintptr_t) (entry))
#endif

#define PC pc
#define MACHINE_NEW_THREAD_STATE_FLAVOR MACHINE_THREAD_STATE_FLAVOR
#define MACHINE_THREAD_STATE_SETUP_CALL(state, stack, size, entry) \
  do \
    { \
      (state)->SP = ALIGN_DOWN ((uintptr_t) (stack) + (size), 16); \
      (state)->PC = (uintptr_t) (entry); \
      MACHINE_SETUP_CALL_REGS (state, entry); \
    } \
  while (0)

struct machine_thread_all_state
{
  struct machine_thread_state basic;
  struct machine_float_state fpu;
  int set;
};

#include <sysdeps/mach/thread_state.h>
#endif
