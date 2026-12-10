#ifndef LPD_PRINTER_FD_POLICY_H
#define LPD_PRINTER_FD_POLICY_H

/* open(2) may return descriptor zero when the process has closed stdin. */
static inline int
lpd_printer_fd_is_valid(int fd)
{
	return fd >= 0;
}

#endif
