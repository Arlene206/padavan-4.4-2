#ifndef INIT_MDEV_DEVICE_REGEX_POLICY_H
#define INIT_MDEV_DEVICE_REGEX_POLICY_H

/*
 * BusyBox mdev uses POSIX extended regexes and requires the complete device
 * name to match. Numeric kernel indices and partition numbers are not
 * restricted to one digit; SCSI disk letters may also span multiple chars.
 */
#define INIT_MDEV_REGEX_MMC_DISK       "mmcblk[0-9]+"
#define INIT_MDEV_REGEX_MMC_PARTITION  "mmcblk[0-9]+p[0-9]+"
#define INIT_MDEV_REGEX_SD_DISK        "sd[a-z]+"
#define INIT_MDEV_REGEX_SD_PARTITION   "sd[a-z]+[0-9]+"
#define INIT_MDEV_REGEX_USB_PRINTER    "usb/lp[0-9]+"
#define INIT_MDEV_REGEX_SG             "sg[0-9]+"
#define INIT_MDEV_REGEX_SR             "sr[0-9]+"
#define INIT_MDEV_REGEX_WETH           "weth[0-9]+"
#define INIT_MDEV_REGEX_WWAN           "wwan[0-9]+"
#define INIT_MDEV_REGEX_CDC_WDM        "cdc-wdm[0-9]+"
#define INIT_MDEV_REGEX_TTY_USB        "ttyUSB[0-9]+"
#define INIT_MDEV_REGEX_TTY_ACM        "ttyACM[0-9]+"
#define INIT_MDEV_REGEX_VIDEO          "video[0-9]+"

#endif /* INIT_MDEV_DEVICE_REGEX_POLICY_H */
