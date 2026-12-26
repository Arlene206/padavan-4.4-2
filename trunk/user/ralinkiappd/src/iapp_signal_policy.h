#ifndef IAPP_SIGNAL_POLICY_H
#define IAPP_SIGNAL_POLICY_H
#include <signal.h>
/* Shared between a POSIX signal handler and the IAPP event-loop context. */
typedef volatile sig_atomic_t iapp_signal_flag_t;
#endif /* IAPP_SIGNAL_POLICY_H */
