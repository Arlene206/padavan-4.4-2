#ifndef USB_MODESWITCH_SIGNAL_POLICY_H
#define USB_MODESWITCH_SIGNAL_POLICY_H

#include <unistd.h>

/*
 * Never call libusb, stdio, free(), close_all(), or exit() from a signal
 * handler. _exit() is async-signal-safe; process termination closes the
 * usbfs file descriptor and lets the kernel release any claimed interfaces.
 * Return a conventional nonzero signal-derived status rather than reporting
 * an interrupted mode switch as successful.
 */
static void
usb_modeswitch_termination_handler(int signal_number)
{
    _exit(128 + signal_number);
}

#endif /* USB_MODESWITCH_SIGNAL_POLICY_H */
