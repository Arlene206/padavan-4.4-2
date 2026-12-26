#ifndef NTPD_SIGNAL_WAIT_POLICY_H
#define NTPD_SIGNAL_WAIT_POLICY_H

/*
 * ntpd records SIGTERM/SIGINT/SIGALRM in bb_got_signal and checks that flag
 * before entering poll(). A signal delivered between the check and poll()
 * cannot interrupt the subsequent wait. Cap each wait so shutdown and alarm
 * handling are rechecked promptly even across that lost-wakeup window.
 */
static inline int
ntpd_signal_wait_timeout_ms(int timeout_seconds)
{
    if (timeout_seconds <= 0)
        return 0;
    if (timeout_seconds > 1)
        return 1000;
    return timeout_seconds * 1000;
}

#endif /* NTPD_SIGNAL_WAIT_POLICY_H */
