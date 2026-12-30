#ifndef USB_MODESWITCH_SUCCESS_POLICY_H
#define USB_MODESWITCH_SUCCESS_POLICY_H

enum usb_modeswitch_original_probe_result {
	USB_MODESWITCH_ORIGINAL_PROBE_ERROR = -1,
	USB_MODESWITCH_ORIGINAL_PROBE_PRESENT = 0,
	USB_MODESWITCH_ORIGINAL_PROBE_VANISHED = 1
};

/*
 * A negative libusb claim/release result is not proof of disconnection:
 * BUSY, ACCESS, NOT_FOUND and other failures can occur while the device is
 * still attached. Only LIBUSB_ERROR_NO_DEVICE may authorize the legacy
 * "original device vanished" success path.
 */
static inline enum usb_modeswitch_original_probe_result
usb_modeswitch_original_device_probe_result(int claim_status,
					    int release_status,
					    int success_status,
					    int no_device_status)
{
	if (claim_status == no_device_status)
		return USB_MODESWITCH_ORIGINAL_PROBE_VANISHED;
	if (claim_status != success_status)
		return USB_MODESWITCH_ORIGINAL_PROBE_ERROR;
	if (release_status == no_device_status)
		return USB_MODESWITCH_ORIGINAL_PROBE_VANISHED;
	if (release_status != success_status)
		return USB_MODESWITCH_ORIGINAL_PROBE_ERROR;
	return USB_MODESWITCH_ORIGINAL_PROBE_PRESENT;
}


/*
 * An already-active configuration is terminal only when no dependent USB
 * action was requested. Do not skip AltSetting, ResetUSB or success checking.
 */
static inline int
usb_modeswitch_configuration_already_active_is_terminal(
	int alt_setting_requested, int reset_requested, int success_check_requested)
{
	return !alt_setting_requested && !reset_requested &&
		!success_check_requested;
}

#endif
