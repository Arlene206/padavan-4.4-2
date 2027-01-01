#ifndef USB_MODESWITCH_TRANSFER_POLICY_H
#define USB_MODESWITCH_TRANSFER_POLICY_H

/*
 * A disconnected USB device invalidates the current libusb handle. Other
 * transfer errors may be protocol-specific and keep their caller's policy.
 */
static int
usb_modeswitch_transfer_error_is_disconnect(int error, int no_device_error)
{
    return error == no_device_error;
}

/*
 * usb_bulk_io() uses synchronous libusb_bulk_transfer(), whose endpoint halt
 * result is LIBUSB_ERROR_PIPE (not the async LIBUSB_TRANSFER_STALL status).
 */
static int
usb_modeswitch_bulk_read_error_is_stall(int error, int pipe_error)
{
    return error == pipe_error;
}


/*
 * Consume the single retry budget only for a synchronous bulk-read PIPE.
 * The caller retries the response read, never the preceding command sequence.
 */
static int
usb_modeswitch_bulk_read_retry_available(int error, int pipe_error,
                                         int *retries_left)
{
    if (retries_left == NULL || *retries_left <= 0 ||
        !usb_modeswitch_bulk_read_error_is_stall(error, pipe_error))
        return 0;

    --*retries_left;
    return 1;
}


/*
 * A successful libusb bulk write must consume the entire requested message.
 * Negative errors and non-negative short writes are both incomplete.
 */
static int
usb_modeswitch_bulk_write_is_complete(int transfer_result,
                                      int requested_length)
{
    return requested_length > 0 && transfer_result == requested_length;
}


/*
 * A UFI command-status wrapper is valid only when all 13 bytes were read.
 * Short timeout reads must not expose an old byte as the CSW status.
 */
static int
usb_modeswitch_bulk_read_is_complete(int transfer_result,
                                     int requested_length)
{
    return requested_length > 0 && transfer_result == requested_length;
}

#endif
