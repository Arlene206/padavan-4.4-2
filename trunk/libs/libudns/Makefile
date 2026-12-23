include $(ROOTDIR)/rules.mk

PKG_NAME:=udns
PKG_VERSION:=0.6

# Debian mirrors preserve the upstream 0.6 source archive; keep the upstream
# SHA-256 pin so a mirror can never silently substitute different contents.
PKG_SOURCE:=udns_0.6.orig.tar.gz
PKG_SOURCE_URL:=https://mirrors.mit.edu/debian/pool/main/u/udns/ \
                https://deb.debian.org/debian/pool/main/u/udns/
PKG_HASH:=696a2d0d518da985d975a65e11d166f3f57cdbd1d42376a0b85307f49601c6e8

PKG_FIXUP:=autoreconf

include $(INCLUDE_DIR)/package.mk

$(eval $(call BuildPackage,udns))

romfs:
