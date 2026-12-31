#ifndef LPD_PRINTER_LOCK_POLICY_H
#define LPD_PRINTER_LOCK_POLICY_H

/* A successful open may return descriptor zero when standard input is closed. */
static inline int
lpd_printer_lock_is_held(int lock_fd)
{
    return lock_fd >= 0;
}

#endif /* LPD_PRINTER_LOCK_POLICY_H */
