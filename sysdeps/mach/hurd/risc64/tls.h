#ifndef _HURD_RISC64_TLS_H
#define _HURD_RISC64_TLS_H 1

#include <dl-sysdep.h>

#ifndef __ASSEMBLER__
# include <stddef.h>
# include <dl-dtv.h>
# include <errno.h>
# include <mach.h>
# include <stdbool.h>
# include <stdint.h>
# include <thread_state.h>
# include <atomic.h>

# define TLS_DTV_AT_TP 1
# define TLS_TCB_AT_TP 0
# define TLS_TCB_SIZE 0
# define TLS_INIT_TCB_SIZE 0
# define TLS_PRE_TCB_SIZE sizeof (tcbprehead_t)
# define TCB_ALIGNMENT 16
# define NO_TLS_OFFSET (-1)

# ifdef __mips64
#  define TLS_TCB_OFFSET 0x7000
# else
#  define TLS_TCB_OFFSET 0
# endif

typedef struct
{
  struct rtld_catch *rtld_catch;
  struct hurd_sigstate *_hurd_sigstate;
  mach_port_t reply_port;
  int gscope_flag;
  dtv_t *dtv;
} tcbprehead_t;

typedef tcbprehead_t tcbhead_t;

# define HURD_RAW_TP(tcb) ((uintptr_t) (tcb) + TLS_TCB_OFFSET)
# define HURD_TCB_AT_TP(tp) ((tcbhead_t *) ((uintptr_t) (tp) - TLS_TCB_OFFSET))
# define THREAD_SELF (HURD_TCB_AT_TP (__builtin_thread_pointer ()) - 1)
# define THREAD_GETMEM(descr, member) ((descr)->member)
# define THREAD_SETMEM(descr, member, value) ((descr)->member = (value))
# define INSTALL_DTV(descr, dtvp) (((tcbhead_t *) (descr))[-1].dtv = (dtvp) + 1)
# define GET_DTV(descr) (((tcbhead_t *) (descr))[-1].dtv)
# define THREAD_DTV() (THREAD_SELF->dtv)
# define INSTALL_NEW_DTV(dtvp) (THREAD_DTV () = (dtvp))

extern thread_t __hurd_thread_self (void);
libc_hidden_proto (__hurd_thread_self)

static inline tcbhead_t *
THREAD_TCB (thread_t thread, struct machine_thread_all_state *state)
{
  if (!machine_get_basic_state (thread, state))
    __builtin_trap ();
  return HURD_TCB_AT_TP (state->basic.TP) - 1;
}

static inline kern_return_t
_hurd_tls_fork (thread_t child, thread_t orig, struct machine_thread_state *state)
{
  if (orig == __hurd_thread_self ())
    state->TP = (uintptr_t) __builtin_thread_pointer ();
  else
    {
      struct machine_thread_all_state orig_state = { 0 };
      if (!machine_get_basic_state (orig, &orig_state))
        return KERN_INVALID_ARGUMENT;
      state->TP = orig_state.basic.TP;
    }
  return KERN_SUCCESS;
}

static inline kern_return_t
_hurd_tls_new (thread_t child, tcbhead_t *tcb)
{
  struct machine_thread_all_state state = { 0 };
  if (!machine_get_basic_state (child, &state))
    return KERN_INVALID_ARGUMENT;
  state.basic.TP = HURD_RAW_TP (tcb);
  return __thread_set_state (child, MACHINE_THREAD_STATE_FLAVOR,
                             (thread_state_t) &state.basic,
                             MACHINE_THREAD_STATE_COUNT);
}

# if !defined SHARED || IS_IN (rtld)
#  define __LIBC_NO_TLS() (__builtin_thread_pointer () == NULL)

#  ifdef __mips64
extern kern_return_t __hurd_mips_set_tp (uintptr_t) attribute_hidden;
#  endif

static inline bool
_hurd_tls_init (tcbhead_t *tcb, bool full)
{
  extern mach_port_t __hurd_reply_port0;
  if (full)
    tcb[-1].reply_port = __hurd_reply_port0;

  uintptr_t tp_value = HURD_RAW_TP (tcb);
#  if defined __riscv
  asm volatile ("mv tp, %0" :: "r" (tp_value) : "memory");
#  elif defined __loongarch64
  asm volatile ("move $tp, %0" :: "r" (tp_value) : "memory");
#  else
  if (__hurd_mips_set_tp (tp_value) != KERN_SUCCESS)
    return false;
#  endif

  if (full)
    __hurd_reply_port0 = MACH_PORT_NULL;
  return true;
}

#  define TLS_INIT_TP(descr) _hurd_tls_init ((descr), true)
# else
#  define __LIBC_NO_TLS() 0
# endif

# define THREAD_GSCOPE_FLAG_UNUSED 0
# define THREAD_GSCOPE_FLAG_USED 1
# define THREAD_GSCOPE_FLAG_WAIT 2
# define THREAD_GSCOPE_SET_FLAG() \
  do { \
    THREAD_SELF->gscope_flag = THREAD_GSCOPE_FLAG_USED; \
    atomic_write_barrier (); \
  } while (0)
# define THREAD_GSCOPE_RESET_FLAG() \
  do { \
    if (atomic_exchange_release (&THREAD_SELF->gscope_flag, \
                                 THREAD_GSCOPE_FLAG_UNUSED) \
        == THREAD_GSCOPE_FLAG_WAIT) \
      lll_wake (THREAD_SELF->gscope_flag, LLL_PRIVATE); \
  } while (0)
#endif

#endif
