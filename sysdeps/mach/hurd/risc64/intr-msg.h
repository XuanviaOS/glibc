#ifndef _HURD_RISC64_INTR_MSG_H
#define _HURD_RISC64_INTR_MSG_H 1

#include <thread_state.h>
#include "hurdfault.h"

#if defined __riscv
# define HURD_ARG0 "a0"
# define HURD_ARG1 "a1"
# define HURD_ARG2 "a2"
# define HURD_ARG3 "a3"
# define HURD_ARG4 "a4"
# define HURD_ARG5 "a5"
# define HURD_ARG6 "a6"
# define HURD_MSG "t0"
# define HURD_RESULT "a0"
# define HURD_TMP "t1"
# define HURD_CLEAR "li %[result], 0\n"
# define HURD_CANCEL_CHECK "lw t1, 0(%[cancel])\nbeqz t1, 1f\n"
# define HURD_CANCEL "sw zero, 0(%[port])\nli %[result], %[eintr]\nj 2f\n"
# define HURD_TRAP "bnez %[result], 2f\nmv a0, t0\nli a7, -25\necall\n"
# define HURD_TRAP_CLOBBERS , "a7"
#elif defined __loongarch64
# define HURD_ARG0 "$a0"
# define HURD_ARG1 "$a1"
# define HURD_ARG2 "$a2"
# define HURD_ARG3 "$a3"
# define HURD_ARG4 "$a4"
# define HURD_ARG5 "$a5"
# define HURD_ARG6 "$a6"
# define HURD_MSG "$t1"
# define HURD_RESULT "$a0"
# define HURD_TMP "$t2"
# define HURD_CLEAR "move %[result], $zero\n"
# define HURD_CANCEL_CHECK "ld.w $t2, %[cancel], 0\nbeqz $t2, 1f\n"
# define HURD_CANCEL "st.w $zero, %[port], 0\nli.d %[result], %[eintr]\nb 2f\n"
# define HURD_TRAP "bnez %[result], 2f\nmove $a0, $t1\nli.d $t0, -25\nsyscall 0\n"
# define HURD_TRAP_CLOBBERS , "$t0"
#else
# define HURD_ARG0 "$4"
# define HURD_ARG1 "$5"
# define HURD_ARG2 "$6"
# define HURD_ARG3 "$7"
# define HURD_ARG4 "$8"
# define HURD_ARG5 "$9"
# define HURD_ARG6 "$10"
# define HURD_MSG HURD_ARG0
# define HURD_RESULT "$2"
# define HURD_TMP "$12"
# define HURD_CLEAR ".set push\n.set noreorder\nmove %[result], $zero\n"
# define HURD_CANCEL_CHECK "lw $12, 0(%[cancel])\nbeqz $12, 1f\nnop\n"
# define HURD_CANCEL "sw $zero, 0(%[port])\nli %[result], %[eintr]\nb 2f\nnop\n"
# define HURD_TRAP "bnez %[result], 2f\nnop\nli $2, -25\nsyscall\n"
# define HURD_TRAP_CLOBBERS
#endif

#if defined __mips64
# define HURD_TRAP_END ".set pop\n"
#else
# define HURD_TRAP_END ""
#endif

#define HURD_MSG_LABEL(name) \
  ".globl " #name "\n.hidden " #name "\n" #name ":\n"

#define INTR_MSG_TRAP(msg, option, send_size, rcv_size, rcv_name, timeout,  \
                      notify, cancel_arg, port_arg)                      \
  ({                                                                     \
    register uintptr_t result asm (HURD_RESULT);                        \
    register uintptr_t message asm (HURD_MSG) = (uintptr_t) (msg);        \
    register uintptr_t flags asm (HURD_ARG1) = (option);                  \
    register uintptr_t send asm (HURD_ARG2) = (send_size);                 \
    register uintptr_t receive asm (HURD_ARG3) = (rcv_size);               \
    register uintptr_t name asm (HURD_ARG4) = (rcv_name);                  \
    register uintptr_t limit asm (HURD_ARG5) = (timeout);                  \
    register uintptr_t notice asm (HURD_ARG6) = (notify);                 \
    asm volatile (HURD_CLEAR                                             \
                  HURD_MSG_LABEL (_hurd_intr_rpc_msg_about_to)            \
                  HURD_CANCEL_CHECK HURD_CANCEL "1:\n"                    \
                  HURD_MSG_LABEL (_hurd_intr_rpc_msg_setup_done)          \
                  HURD_TRAP                                             \
                  HURD_MSG_LABEL (_hurd_intr_rpc_msg_in_trap)             \
                  "2:\n" HURD_TRAP_END                                   \
                  : [result] "=&r" (result), "+r" (flags), "+r" (limit)    \
                  : "r" (message), "r" (send), "r" (receive),              \
                    "r" (name), "r" (notice), "r" (cancel_arg),            \
                    "r" (port_arg), [eintr] "i" (EINTR),                  \
                    [cancel] "r" (cancel_arg), [port] "r" (port_arg)      \
                  : HURD_TMP, "memory" HURD_TRAP_CLOBBERS);               \
    (option) = flags;                                                    \
    (timeout) = limit;                                                    \
    (error_t) result;                                                     \
  })

extern const void _hurd_intr_rpc_msg_in_trap attribute_hidden;

#ifdef __mips64
# define HURD_MSG_ADDRESS(state) ((state)->MACHINE_ARG (0))
# define HURD_TRAP_NUMBER(state, insn) \
  (((insn)[-1] & 0xffff0000U) == 0x24020000U \
   ? (int16_t) (insn)[-1] : (int) (state)->MACHINE_TRAP_REG)
# define HURD_TRAP_WORD(insn) (*(insn))
# define HURD_INSN_PROBE(insn) \
  _hurdsig_catch_fault (__sigmask (SIGSEGV) | __sigmask (SIGBUS), \
                        (insn) - 1, (insn) + 1)
#elif defined __riscv
# define HURD_MSG_ADDRESS(state) \
  ((state)->PC == (uintptr_t) &_hurd_intr_rpc_msg_in_trap \
   ? (state)->MACHINE_MSG_BACKUP : (state)->MACHINE_ARG (0))
# define HURD_TRAP_NUMBER(state, insn) ((int) (state)->MACHINE_TRAP_REG)
# define HURD_TRAP_WORD(insn) \
  ((uint32_t) (insn)[0] | ((uint32_t) (insn)[1] << 16))
# define HURD_INSN_PROBE(insn) \
  _hurdsig_catch_fault (__sigmask (SIGSEGV) | __sigmask (SIGBUS), \
                        (insn), (insn) + 2)
#else
# define HURD_MSG_ADDRESS(state) \
  ((state)->PC == (uintptr_t) &_hurd_intr_rpc_msg_in_trap \
   ? (state)->MACHINE_MSG_BACKUP : (state)->MACHINE_ARG (0))
# define HURD_TRAP_NUMBER(state, insn) ((int) (state)->MACHINE_TRAP_REG)
# define HURD_TRAP_WORD(insn) (*(insn))
# define HURD_INSN_PROBE(insn) _hurdsig_catch_memory_fault (insn)
#endif

#ifdef __riscv
typedef uint16_t hurd_insn_unit_t;
#else
typedef uint32_t hurd_insn_unit_t;
#endif

#define SYSCALL_EXAMINE(state, callno)                                    \
  ({                                                                     \
    bool found = false;                                                   \
    const volatile hurd_insn_unit_t *insn = (const void *) ((state)->PC - 4); \
    if (!HURD_INSN_PROBE (insn))                                          \
      {                                                                  \
        found = HURD_TRAP_WORD (insn) == MACHINE_TRAP_OPCODE;               \
        if (found)                                                       \
          *(callno) = HURD_TRAP_NUMBER (state, insn);                        \
      }                                                                  \
    _hurdsig_end_catch_fault ();                                          \
    found;                                                               \
  })

#define MSG_EXAMINE(state, msghdr, rcvname, rcvsz, opt, tmout)              \
  ({                                                                     \
    const struct machine_thread_state *registers = (state);               \
    mach_msg_header_t *header = (void *) HURD_MSG_ADDRESS (registers);      \
    int fault = 0;                                                       \
    *(msghdr) = header;                                                   \
    *(opt) = registers->MACHINE_ARG (1);                                  \
    *(rcvsz) = registers->MACHINE_ARG (3);                                \
    *(rcvname) = registers->MACHINE_ARG (4);                              \
    *(tmout) = registers->MACHINE_ARG (5);                                \
    if (header != NULL)                                                   \
      {                                                                  \
        fault = _hurdsig_catch_memory_fault (header);                     \
        if (!fault)                                                      \
          (void) ((volatile mach_msg_header_t *) header)->msgh_id;         \
        _hurdsig_end_catch_fault ();                                      \
      }                                                                  \
    fault;                                                               \
  })

#endif
