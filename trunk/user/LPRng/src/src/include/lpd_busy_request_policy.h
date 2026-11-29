#ifndef LPD_BUSY_REQUEST_POLICY_H
#define LPD_BUSY_REQUEST_POLICY_H

/*
 * The accept loop handles a new LPT-emulator connection synchronously when
 * MFP_busy is already owned by another printer service. That path may only
 * answer an OPEN request as occupied; all other packets must be rejected
 * before they can reach printer I/O.
 */
static inline int
lpd_busy_reject_non_open_packet(int reject_busy, int packet_is_command,
                                int command_is_open)
{
    return reject_busy != 0 &&
           (packet_is_command == 0 || command_is_open == 0);
}

/* A worker may open the printer only when it was not dispatched as busy. */
static inline int
lpd_busy_printer_open_allowed(int reject_busy, int printer_busy)
{
    return reject_busy == 0 && printer_busy == 0;
}

/*
 * The LPR busy path is serviced by the parent, where lptstatus.pid points at
 * the active print worker. The legacy remove handler has no management ACL in
 * this build, so only a non-busy worker may dispatch it.
 */
static inline int
lpd_remove_request_allowed(int serving_busy_parent)
{
    return serving_busy_parent == 0;
}

#endif /* LPD_BUSY_REQUEST_POLICY_H */
