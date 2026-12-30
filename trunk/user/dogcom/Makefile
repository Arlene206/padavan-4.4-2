SRC_NAME = dogcom-1.6.2-pdv
SRC_URL = https://github.com/hanwckf/dogcom/archive/v1.6.2-pdv.tar.gz

THISDIR = $(shell pwd)

all: patch_test
	$(MAKE) -j$(HOST_NCPU) -C $(SRC_NAME) CC="$(CC)"
	
download_test:
	( if [ ! -f $(SRC_NAME).tar.gz ]; then \
		wget -t5 --timeout=20 --no-check-certificate -O $(SRC_NAME).tar.gz $(SRC_URL); \
	fi )

extract_test: download_test
	( if [ ! -d $(SRC_NAME) ]; then \
		tar zxf $(SRC_NAME).tar.gz; \
	fi )

patch_test: extract_test
	@ if grep -Fq 'char *file_path = NULL;' $(SRC_NAME)/main.c && \
		grep -Fq 'key = strtok(buf, delim);' $(SRC_NAME)/configparse.c && \
		grep -Fq 'if (value == NULL)' $(SRC_NAME)/configparse.c && \
		grep -Fq 'static int parse_hex_values(' $(SRC_NAME)/configparse.c && \
		grep -Fq 'static int copy_config_value(' $(SRC_NAME)/configparse.c && \
		grep -Fq 'static int parse_mac_value(' $(SRC_NAME)/configparse.c && \
		grep -Fq '#include <errno.h>' $(SRC_NAME)/configparse.c && \
		grep -Fq 'if (ferror(ptr_file))' $(SRC_NAME)/configparse.c && \
		grep -Fq 'saved_errno = errno > 0 ? errno : EIO' $(SRC_NAME)/configparse.c; then \
		echo "dogcom CLI and config parser safety patches already applied"; \
	else \
		patch -N -p1 -d $(SRC_NAME) < $(THISDIR)/dogcom-cli-argument-safety.patch; \
	fi

clean:
	( if [ -f $(SRC_NAME)/Makefile ] ; then \
		$(MAKE) -C $(SRC_NAME) clean ; \
	fi )

romfs:
	$(ROMFSINST) -p +x $(THISDIR)/$(SRC_NAME)/dogcom /usr/bin/dogcom
	$(ROMFSINST) -d $(THISDIR)/$(SRC_NAME)/sample-p.conf /etc_ro/dogcom/sample-p.conf
	$(ROMFSINST) -d $(THISDIR)/$(SRC_NAME)/sample-d.conf /etc_ro/dogcom/sample-d.conf

.PHONY: all download_test extract_test patch_test clean romfs
