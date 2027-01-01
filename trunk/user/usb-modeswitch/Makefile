PROG        = usb_modeswitch
VERS        = 2.6.0
CC          ?= gcc
CFLAGS     += -I$(STAGEDIR)/include/libusb-1.0
LIBS        = -lusb-1.0
RM          = /bin/rm -f
OBJS        = usb_modeswitch.c
PREFIX      = $(DESTDIR)/usr
ETCDIR      = $(DESTDIR)/etc
UDEVDIR     = $(DESTDIR)/lib/udev
SBINDIR     = $(PREFIX)/sbin

all: $(PROG)

$(PROG): $(OBJS) usb_modeswitch.h usb_modeswitch_argument_policy.h usb_modeswitch_driver_policy.h usb_modeswitch_reset_policy.h usb_modeswitch_transfer_policy.h usb_modeswitch_success_policy.h usb_modeswitch_message_alloc_policy.h usb_modeswitch_signal_policy.h
	$(CC) -o $(PROG) $(OBJS) $(CFLAGS) $(LIBS) $(LDFLAGS)

clean:
	-rm -f $(PROG) *.o

romfs:
	$(ROMFSINST) /bin/$(PROG)
	cp -rf usb_modeswitch.d $(ROMFSDIR)/etc_ro

