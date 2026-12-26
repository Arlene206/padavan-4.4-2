#ifndef USB_MODESWITCH_DRIVER_POLICY_H
#define USB_MODESWITCH_DRIVER_POLICY_H

/*
 * A disconnect makes the device handle unusable and invalidates the whole
 * driver scan. Other errors retain the caller's existing best-effort policy:
 * notably, NOT_FOUND from detach can mean another actor already detached it.
 */
static int
usb_modeswitch_driver_error_is_disconnect(int error, int no_device_error)
{
    return error == no_device_error;
}

#endif
