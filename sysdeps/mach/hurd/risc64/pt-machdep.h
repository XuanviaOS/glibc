#ifndef _PT_MACHDEP_H
#define _PT_MACHDEP_H 1

struct pthread_mcontext
{
  void *pc;
  void *sp;
};

#endif
