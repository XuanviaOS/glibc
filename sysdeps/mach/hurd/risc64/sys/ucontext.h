#ifndef _SYS_UCONTEXT_H
#define _SYS_UCONTEXT_H 1

#include <features.h>
#include <bits/sigcontext.h>
#include <bits/types/sigset_t.h>
#include <bits/types/stack_t.h>

typedef struct sigcontext mcontext_t;

typedef struct ucontext_t
  {
#ifdef __USE_MISC
    unsigned long int uc_flags;
#else
    unsigned long int __uc_flags;
#endif
    struct ucontext_t *uc_link;
    stack_t uc_stack;
    mcontext_t uc_mcontext;
    sigset_t uc_sigmask;
  } ucontext_t;

#endif
