#ifndef _HURD_PROC_SETMSGPORT_H
#define _HURD_PROC_SETMSGPORT_H 1

#include <hurd.h>
#include <hurd/version.h>
#include <mach/mig_errors.h>

static inline error_t
hurd_set_msgport (process_t proc, mach_port_t port, mach_port_t *old)
{
#if HURD_INTERFACE_VERSION >= 20261202
  error_t err = __proc_setmsgport_with_sigchld (proc, port, old);
  if (err != MIG_BAD_ID)
    return err;
#endif
  return __proc_setmsgport (proc, port, old);
}

#endif
