THISDIR := $(shell pwd)

.PHONY: all download_test extra_test clean romfs
FRP_VER := 0.60.0
FRP_URL_BASE := https://github.com/fatedier/frp/releases/download

FRP_NAME := frp_$(FRP_VER)_linux_mipsle
FRP_URL := $(FRP_URL_BASE)/v$(FRP_VER)/$(FRP_NAME).tar.gz
# Version-indexed SHA-256 for frp_0.60.0_linux_mipsle.tar.gz.
FRP_SHA256 := ad7fc34df2e951a8de187ed7ae667dcb85bae68009f33a2a607da1b8a4caea1e

all: extra_test
	@echo "frp build done!"

download_test:
	FRP_NAME="$(FRP_NAME)" FRP_URL="$(FRP_URL)" FRP_SHA256="$(FRP_SHA256)" /bin/sh "$(THISDIR)/frp_download.sh"

extra_test: download_test
	FRP_NAME="$(FRP_NAME)" FRP_ARCHIVE="$(FRP_NAME).tar.gz" FRP_SHA256="$(FRP_SHA256)" /bin/sh "$(THISDIR)/frp_extract.sh"

clean:
	#rm -rf $(FRP_NAME).tar.gz $(FRP_NAME)

romfs:
ifeq ($(CONFIG_FIRMWARE_INCLUDE_FRPC),y)
	$(ROMFSINST) -p +x $(THISDIR)/$(FRP_NAME)/frpc /usr/bin/frpc
endif
ifeq ($(CONFIG_FIRMWARE_INCLUDE_FRPS),y)
	$(ROMFSINST) -p +x $(THISDIR)/$(FRP_NAME)/frps /usr/bin/frps
endif
	$(ROMFSINST) -p +x $(THISDIR)/frp.sh /usr/bin/frp.sh
	$(ROMFSINST) /etc_ro/frp_script.sh
