#ifndef USB_MODESWITCH_RESET_POLICY_H
#define USB_MODESWITCH_RESET_POLICY_H

/*
 * These libusb reset errors cannot be repaired by retrying the same handle:
 * NOT_FOUND requires device re-enumeration, NO_DEVICE means disconnect, and
 * NOT_SUPPORTED means the active backend cannot reset this device.
 */
static int
usb_modeswitch_reset_error_is_terminal(int error, int not_found_error,
                                       int no_device_error,
                                       int not_supported_error)
{
    return error == not_found_error ||
           error == no_device_error ||
           error == not_supported_error;
}


/*
 * A reset that causes the device to disappear or re-enumerate is complete
 * enough for the caller. Unsupported resets and all other errors must not be
 * converted into success merely because retrying the same handle is useless.
 */
static int
usb_modeswitch_reset_result_is_successful(int error, int success_error,
                                          int not_found_error,
                                          int no_device_error)
{
    return error == success_error ||
           error == not_found_error ||
           error == no_device_error;
}

#endif
