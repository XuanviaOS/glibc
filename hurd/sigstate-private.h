#ifndef _HURD_SIGSTATE_PRIVATE_H
#define _HURD_SIGSTATE_PRIVATE_H 1

#include <hurd/signal.h>

extern struct hurd_signal_detail
_hurd_sigstate_clear_pending (struct hurd_sigstate *ss, int signo)
  attribute_hidden;

#endif
