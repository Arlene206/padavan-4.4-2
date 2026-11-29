#ifndef LPD_FILE_TRANSFER_POLICY_H
#define LPD_FILE_TRANSFER_POLICY_H

/*
 * Write_fd_len_timeout() returns exactly zero on success and a negative
 * value on failure. A timeout invalidates the transfer even if the write
 * helper otherwise reported success.
 */
static inline int
lpd_file_transfer_write_failed(int result, int timed_out)
{
	return result != 0 || timed_out != 0;
}

#endif /* LPD_FILE_TRANSFER_POLICY_H */
