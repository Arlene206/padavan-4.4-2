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

#endif
