/*
 * mtd - simple memory technology device manipulation tool
 *
 * Copyright (C) 2005      Waldemar Brodkorb <wbx@dass-it.de>,
 * Copyright (C) 2005-2009 Felix Fietkau <nbd@nbd.name>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License v2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 *
 *
 * The code is based on the linux-mtd examples.
 */

#define _GNU_SOURCE
#include <byteswap.h>
#include <endian.h>
#include <limits.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/reboot.h>
#include <linux/reboot.h>
#include <mtd/mtd-user.h>
//#include "fis.h"
#include "mtd.h"
#include "mtd_image_read.h"
#include "mtd_seek_policy.h"
#include "mtd_erase_blocks.h"
#include "mtd_rollover_policy.h"
#include "mtd_write_all.h"
#include "mtd_unlock_policy.h"
#include "mtd_dump_policy.h"
#include "mtd_verify_policy.h"
#include "mtd_fixup_policy.h"
#include "mtd_strdup_policy.h"
#include "mtd_geometry_policy.h"
#include "mtd_type_policy.h"
#include "mtd_write_cleanup_policy.h"
#include "mtd_close_result_policy.h"
#include "mtd_buffer_policy.h"
#include "mtd_write_offset_policy.h"
#include "mtd_parse_size_policy.h"
#include "mtd_io_retry_policy.h"

//#include <libubox/md5.h>

#define MAX_ARGS 8
#define JFFS2_DEFAULT_DIR	"" /* directory name without /, empty means root dir */

#define TRX_MAGIC		0x48445230	/* "HDR0" */
#define SEAMA_MAGIC		0x5ea3a417
#define WRGG03_MAGIC		0x20080321

#if !defined(__BYTE_ORDER)
#error "Unknown byte order"
#endif

#if __BYTE_ORDER == __BIG_ENDIAN
#define cpu_to_be32(x)	(x)
#define be32_to_cpu(x)	(x)
#define le32_to_cpu(x)	bswap_32(x)
#elif __BYTE_ORDER == __LITTLE_ENDIAN
#define cpu_to_be32(x)	bswap_32(x)
#define be32_to_cpu(x)	bswap_32(x)
#define le32_to_cpu(x)  (x)
#else
#error "Unsupported endianness"
#endif

enum mtd_image_format {
	MTD_IMAGE_FORMAT_UNKNOWN,
	MTD_IMAGE_FORMAT_TRX,
	MTD_IMAGE_FORMAT_SEAMA,
	MTD_IMAGE_FORMAT_WRGG03,
};

static char *buf = NULL;
static size_t buf_capacity = 0;
static char *imagefile = NULL;
static enum mtd_image_format imageformat = MTD_IMAGE_FORMAT_UNKNOWN;
static char *jffs2file = NULL, *jffs2dir = JFFS2_DEFAULT_DIR;
static int buflen = 0;
int quiet;
int no_erase;
int mtdsize = 0;
int erasesize = 0;
int writesize = 0;
int jffs2_skip_bytes=0;
int mtdtype = 0;

int mtd_open(const char *mtd, bool block)
{
	FILE *fp;
	char dev[PATH_MAX];
	int i;
	int ret;
	int read_status;
	int flags = O_RDWR | O_SYNC;
	char name[PATH_MAX];

	snprintf(name, sizeof(name), "\"%s\"", mtd);
	fp = mtd_io_fopen_with_retry(fopen, "/proc/mtd", "r");
	if (fp) {
		while ((read_status = mtd_io_fgets_with_retry(
			fgets, ferror, clearerr, dev, (int)sizeof(dev), fp)) > 0) {
			if (sscanf(dev, "mtd%d:", &i) && strstr(dev, name)) {
				snprintf(dev, sizeof(dev), "/dev/mtd%s/%d", (block ? "block" : ""), i);
				ret = mtd_io_open_with_retry(open, dev, flags);
				if (ret < 0) {
					snprintf(dev, sizeof(dev), "/dev/mtd%s%d", (block ? "block" : ""), i);
					ret = mtd_io_open_with_retry(open, dev, flags);
				}
				{
					int open_errno = errno ? errno : EIO;
					if (fclose(fp) < 0 && ret >= 0) {
						int close_errno = errno ? errno : EIO;
						close(ret);
						errno = close_errno;
						return -1;
					}
					if (ret < 0)
						errno = open_errno;
				}
				return ret;
			}
		}
		if (read_status < 0) {
			int read_errno = errno ? errno : EIO;
			fclose(fp);
			errno = read_errno;
			return -1;
		}
		if (fclose(fp) < 0) {
			if (errno == 0)
				errno = EIO;
			return -1;
		}
	}

	return mtd_io_open_with_retry(open, mtd, flags);
}

int mtd_check_open(const char *mtd)
{
	struct mtd_info_user mtdInfo;
	int fd;
	int checked_size, checked_erase_size, checked_write_size;
	int saved_errno;

	fd = mtd_open(mtd, false);
	if (fd < 0) {
		fprintf(stderr, "Could not open mtd device: %s\n", mtd);
		return -1;
	}

	if (mtd_io_ioctl_with_retry(ioctl, fd, MEMGETINFO, &mtdInfo) < 0) {
		saved_errno = errno ? errno : EIO;
		fprintf(stderr, "Could not get MTD device info from %s\n", mtd);
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (mtd_geometry_to_int(mtdInfo.size, mtdInfo.erasesize,
			mtdInfo.writesize, &checked_size, &checked_erase_size,
			&checked_write_size) < 0) {
		saved_errno = errno ? errno : EINVAL;
		fprintf(stderr, "Invalid or unsupported MTD geometry from %s\n", mtd);
		close(fd);
		errno = saved_errno;
		return -1;
	}
	mtdsize = checked_size;
	erasesize = checked_erase_size;
	mtdtype = mtdInfo.type;
	writesize = checked_write_size;

	return fd;
}

int mtd_block_is_bad(int fd, int offset)
{
	int r = 0;
	loff_t o = offset;

	if (mtd_type_is_nand(mtdtype, MTD_NANDFLASH,
			     MTD_MLCNANDFLASH)) {
		r = mtd_io_ioctl_with_retry(ioctl, fd, MEMGETBADBLOCK, &o);
		if (r < 0)
			return -1;
	}
	return r;
}

int mtd_erase_block(int fd, int offset)
{
	struct erase_info_user mtdEraseInfo;

	mtdEraseInfo.start = offset;
	mtdEraseInfo.length = erasesize;
	(void)mtd_io_ioctl_with_retry(ioctl, fd, MEMUNLOCK, &mtdEraseInfo);
	if (mtd_io_ioctl_no_retry(ioctl, fd, MEMERASE, &mtdEraseInfo) < 0)
		return -1;

	return 0;
}

int mtd_write_buffer(int fd, const char *buf, int offset, int length)
{
	if (offset < 0 || length < 0 || (!buf && length > 0)) {
		errno = EINVAL;
		return -1;
	}
	if (mtd_seek_absolute(lseek, fd, (size_t)offset) < 0)
		return -1;
	if (mtd_write_all(write, fd, buf, (size_t)length) < 0)
		return -1;
	return 0;
}

static int
image_check(int imagefd, const char *mtd)
{
	uint32_t magic;
	int ret = 1;
	int read_status;
	size_t header_length;

	header_length = (size_t)buflen;
	read_status = mtd_image_read_exact_prefix(read, imagefd, buf,
						 sizeof(magic), &header_length);
	buflen = (int)header_length;
	if (read_status < 0)
		return -1;

	if (read_status == 0) {
		fprintf(stdout, "Could not get image magic\n");
		return 0;
	}

	magic = ((uint32_t *)buf)[0];

	if (be32_to_cpu(magic) == TRX_MAGIC)
		imageformat = MTD_IMAGE_FORMAT_TRX;
	else if (be32_to_cpu(magic) == SEAMA_MAGIC)
		imageformat = MTD_IMAGE_FORMAT_SEAMA;
	else if (le32_to_cpu(magic) == WRGG03_MAGIC)
		imageformat = MTD_IMAGE_FORMAT_WRGG03;

	switch (imageformat) {
	case MTD_IMAGE_FORMAT_TRX:
		if (trx_check)
			ret = trx_check(imagefd, mtd, buf, &buflen);
		break;
	case MTD_IMAGE_FORMAT_SEAMA:
		break;
	case MTD_IMAGE_FORMAT_WRGG03:
		break;
	default:
#ifdef target_brcm
		if (!strcmp(mtd, "firmware"))
			ret = 0;
#endif
		break;
	}

	return ret;
}

static int mtd_check(const char *mtd, size_t partition_offset,
		     int erase_required)
{
	char *next = NULL;
	char *str = NULL;
	int fd;
	int saved_errno;
	int first_erasesize = 0;
	size_t partition_capacity;

	if (strchr(mtd, ':')) {
		if (mtd_strdup_checked(strdup, mtd, &str) < 0)
			return 0;
		mtd = str;
	}

	do {
		next = strchr(mtd, ':');
		if (next) {
			*next = 0;
			next++;
		}

		fd = mtd_check_open(mtd);
		if (fd < 0) {
			if (str)
				free(str);
			return 0;
		}

		if (first_erasesize == 0) {
			first_erasesize = erasesize;
		} else if (mtd_geometry_compatible(first_erasesize, erasesize) < 0) {
			int close_status;
			int close_errno;

			saved_errno = errno ? errno : EINVAL;
			close_status = close(fd);
			close_errno = close_status < 0 ? (errno ? errno : EIO) : 0;
			(void)mtd_close_result(-1, saved_errno, close_status,
					       close_errno, &saved_errno);
			fprintf(stderr,
				"Incompatible MTD erase geometry for device: %s\n",
				mtd);
			if (str)
				free(str);
			errno = saved_errno;
			return 0;
		}

		if (mtd_write_offset_window((size_t)mtdsize, partition_offset,
				     (size_t)erasesize, erase_required,
				     &partition_capacity) < 0) {
			int close_status;
			int close_errno;

			saved_errno = errno ? errno : EINVAL;
			fprintf(stderr, "Invalid write offset %zu for MTD device %s\n",
				partition_offset, mtd);
			close_status = close(fd);
			close_errno = close_status < 0 ? (errno ? errno : EIO) : 0;
			(void)mtd_close_result(-1, saved_errno, close_status,
					       close_errno, &saved_errno);
			if (str)
				free(str);
			errno = saved_errno;
			return 0;
		}

		if (mtd_buffer_reserve(realloc, &buf, &buf_capacity,
				       (size_t)erasesize) < 0) {
			saved_errno = errno ? errno : ENOMEM;
			close(fd);
			if (str)
				free(str);
			errno = saved_errno;
			return 0;
		}

		{
			int close_status = close(fd);
			int close_errno = close_status < 0 ? (errno ? errno : EIO) : 0;

			if (mtd_close_result(0, 0, close_status, close_errno,
					    &saved_errno) < 0) {
				fprintf(stderr, "Could not close MTD device: %s\n", mtd);
				if (str)
					free(str);
				errno = saved_errno;
				return 0;
			}
		}
		mtd = next;
	} while (next);

	if (str)
		free(str);

	return 1;
}

static int
mtd_unlock_ioctl(int fd, void *lock_info)
{
	return mtd_io_ioctl_with_retry(ioctl, fd, MEMUNLOCK, lock_info);
}

static int
mtd_unlock(const char *mtd)
{
	struct erase_info_user mtdLockInfo;
	char *next = NULL;
	char *str = NULL;
	int fd;
	int status = 0;
	int saved_errno = 0;

	if (strchr(mtd, ':')) {
		str = strdup(mtd);
		if (!str) {
			errno = ENOMEM;
			return -1;
		}
		mtd = str;
	}

	do {
		int unlock_errno;

		next = strchr(mtd, ':');
		if (next) {
			*next = 0;
			next++;
		}

		fd = mtd_check_open(mtd);
		if (fd < 0) {
			unlock_errno = errno ? errno : EIO;
			fprintf(stderr, "Could not open mtd device: %s\n", mtd);
			saved_errno = mtd_unlock_first_error(saved_errno, unlock_errno);
			status = -1;
			mtd = next;
			continue;
		}

		if (quiet < 2)
			fprintf(stderr, "Unlocking %s ...\n", mtd);

		mtdLockInfo.start = 0;
		mtdLockInfo.length = mtdsize;
		if (mtd_unlock_and_close(mtd_unlock_ioctl, close, fd,
					 &mtdLockInfo) < 0) {
			unlock_errno = errno ? errno : EIO;
			fprintf(stderr, "Failed to unlock MTD device %s: %s\n",
				mtd, strerror(unlock_errno));
			saved_errno = mtd_unlock_first_error(saved_errno, unlock_errno);
			status = -1;
		}
		mtd = next;
	} while (next);

	if (str)
		free(str);
	if (status < 0)
		errno = saved_errno;
	return status;
}

struct mtd_erase_context {
	int fd;
	const char *device;
};

static int
mtd_erase_is_bad_block(void *opaque, size_t offset)
{
	struct mtd_erase_context *context = opaque;

	return mtd_block_is_bad(context->fd, (int)offset);
}

static int
mtd_erase_one_block(void *opaque, size_t offset)
{
	struct mtd_erase_context *context = opaque;
	struct erase_info_user erase_info;
	int saved_errno;

	erase_info.start = (uint32_t)offset;
	erase_info.length = (uint32_t)erasesize;
	/* MEMUNLOCK is best-effort on devices which do not implement it. */
	(void)mtd_io_ioctl_with_retry(ioctl, context->fd, MEMUNLOCK, &erase_info);
	if (mtd_io_ioctl_no_retry(ioctl, context->fd, MEMERASE, &erase_info) < 0) {
		saved_errno = errno ? errno : EIO;
		fprintf(stderr, "Failed to erase block on %s at 0x%zx\n",
			context->device, offset);
		errno = saved_errno;
		return -1;
	}

	return 0;
}

static int
mtd_erase(const char *mtd)
{
	struct mtd_erase_context context;
	size_t first_failed_offset = 0;
	int fd;
	int result;
	int saved_errno;

	if (quiet < 2)
		fprintf(stderr, "Erasing %s ...\n", mtd);

	fd = mtd_check_open(mtd);
	if (fd < 0)
		return -1;

	context.fd = fd;
	context.device = mtd;
	result = mtd_erase_blocks((size_t)mtdsize, (size_t)erasesize,
		mtd_erase_is_bad_block, mtd_erase_one_block, &context,
		&first_failed_offset);
	if (result < 0 && errno == EINVAL)
		fprintf(stderr, "Invalid erase geometry for %s\n", mtd);

	{
		int operation_errno = result < 0 ? (errno ? errno : EIO) : 0;
		int close_status = close(fd);
		int close_errno = close_status < 0 ? (errno ? errno : EIO) : 0;

		if (close_status < 0)
			fprintf(stderr, "Failed to close MTD device after erase: %s\n", mtd);
		if (mtd_close_result(result, operation_errno, close_status,
				    close_errno, &saved_errno) < 0) {
			result = -1;
			errno = saved_errno;
		}
	}

	return result;
}

static void
indicate_writing(const char *mtd)
{
	if (quiet < 2)
		fprintf(stderr, "\nWriting from %s to %s ... ", imagefile, mtd);
	if (!quiet)
		fprintf(stderr, " [ ]");
}

static int
mtd_dump_bad_block(void *context, size_t offset)
{
	int fd = *(int *)context;
	if (offset > INT_MAX) {
		errno = EOVERFLOW;
		return -1;
	}
	return mtd_block_is_bad(fd, (int)offset);
}

static int
mtd_dump(const char *mtd, size_t part_offset, size_t dump_size)
{
	int fd, result = -1, saved_errno = 0;
	char *dump_buffer = NULL;

	fd = mtd_check_open(mtd);
	if (fd < 0)
		return -1;
	if (mtdsize < 0 || erasesize <= 0) {
		errno = EINVAL;
		goto done;
	}
	dump_buffer = malloc((size_t)erasesize);
	if (!dump_buffer) {
		if (errno == 0)
			errno = ENOMEM;
		goto done;
	}
	result = mtd_dump_copy_range(mtd_dump_bad_block, lseek, read, write,
				     &fd, fd, STDOUT_FILENO,
				     (size_t)mtdsize, (size_t)erasesize,
				     part_offset, dump_size, dump_size == 0,
				     dump_buffer, (size_t)erasesize);
done:
	if (result < 0)
		saved_errno = errno ? errno : EIO;
	free(dump_buffer);
	if (close(fd) < 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result < 0)
		errno = saved_errno ? saved_errno : EIO;
	return result;
}


static int
mtd_verify_bad_block(void *context, size_t offset)
{
	int fd = *(int *)context;
	if (offset > INT_MAX) { errno = EOVERFLOW; return -1; }
	return mtd_block_is_bad(fd, (int)offset);
}

static int
mtd_verify_image(const char *mtd, const char *filename, size_t part_offset)
{
	int image_fd = -1, close_image_fd = 0, mtd_fd = -1;
	int result = -1, saved_errno = 0;
	char *image_buffer = NULL, *mtd_buffer = NULL;

	if (strcmp(filename, "-") == 0) {
		image_fd = STDIN_FILENO;
	} else {
		image_fd = mtd_image_open_regular_file(open, fstat, close, filename);
		if (image_fd < 0) { perror("open verification image"); return -1; }
		close_image_fd = 1;
	}
	mtd_fd = mtd_check_open(mtd);
	if (mtd_fd < 0) goto done;
	if (mtdsize <= 0 || erasesize <= 0 || part_offset > (size_t)mtdsize) {
		errno = EINVAL; goto done;
	}
	image_buffer = malloc((size_t)erasesize);
	mtd_buffer = malloc((size_t)erasesize);
	if (!image_buffer || !mtd_buffer) {
		if (!errno) errno = ENOMEM;
		goto done;
	}
	result = mtd_verify_compare(mtd_verify_bad_block, lseek, read, &mtd_fd,
				    image_fd, mtd_fd, (size_t)mtdsize,
				    (size_t)erasesize, part_offset,
				    image_buffer, mtd_buffer, (size_t)erasesize);
done:
	if (result < 0) saved_errno = errno ? errno : EIO;
	free(image_buffer);
	free(mtd_buffer);
	if (mtd_fd >= 0 && close(mtd_fd) < 0 && result == 0) {
		result = -1; saved_errno = errno ? errno : EIO;
	}
	if (close_image_fd && close(image_fd) < 0 && result == 0) {
		result = -1; saved_errno = errno ? errno : EIO;
	}
	if (result < 0) {
		if (!saved_errno) saved_errno = EIO;
		fprintf(stderr,"Verification of %s against %s failed: %s\n",
			filename,mtd,strerror(saved_errno));
		errno = saved_errno; return -1;
	}
	if (quiet < 2)
		fprintf(stderr,"Verification of %s against %s succeeded\n",filename,mtd);
	return 0;
}

static int
mtd_write(int imagefd, const char *mtd, char *fis_layout, size_t part_offset)
{
	char *next = NULL;
	char *str = NULL;
	int fd, read_status;
	int fixup_status = 0, fixup_errno = 0;
	ssize_t w, e;
	size_t image_block_length;
	size_t partition_capacity, physical_offset;
	ssize_t skip = 0;
	int jffs2_replaced = 0;
	int skip_bad_blocks = 0;
	int bad_block_status;

#ifdef FIS_SUPPORT
	static struct fis_part new_parts[MAX_ARGS];
	static struct fis_part old_parts[MAX_ARGS];
	int n_new = 0, n_old = 0;

	if (fis_layout) {
		const char *tmp = mtd;
		char *word, *brkt;
		int ret;
		int saved_errno;

		memset(&old_parts, 0, sizeof(old_parts));
		memset(&new_parts, 0, sizeof(new_parts));

		do {
			next = strchr(tmp, ':');
			if (!next)
				next = (char *) tmp + strlen(tmp);

			memcpy(old_parts[n_old].name, tmp, next - tmp);

			n_old++;
			tmp = next + 1;
		} while(*next);

		for (word = strtok_r(fis_layout, ",", &brkt);
		     word;
			 word = strtok_r(NULL, ",", &brkt)) {

			tmp = strtok(word, ":");
			strncpy((char *) new_parts[n_new].name, tmp, sizeof(new_parts[n_new].name) - 1);

			tmp = strtok(NULL, ":");
			if (!tmp)
				goto next;

			new_parts[n_new].size = strtoul(tmp, NULL, 0);

			tmp = strtok(NULL, ":");
			if (!tmp)
				goto next;

			new_parts[n_new].loadaddr = strtoul(tmp, NULL, 16);
next:
			n_new++;
		}
		ret = fis_validate(old_parts, n_old, new_parts, n_new);
		if (ret < 0) {
			saved_errno = errno ? errno : EINVAL;
			fprintf(stderr, "Failed to validate the new FIS partition table\n");
			errno = saved_errno;
			return mtd_write_cleanup_failure(close, free, -1, str, saved_errno);
		}
		if (ret == 0)
			fis_layout = NULL;
	}
#endif

	if (strchr(mtd, ':')) {
		if (mtd_strdup_checked(strdup, mtd, &str) < 0) {
			perror("copy MTD device list");
			return -1;
		}
		mtd = str;
	}


resume:
	next = strchr(mtd, ':');
	if (next) {
		*next = 0;
		next++;
	}

	fd = mtd_check_open(mtd);
	if (fd < 0) {
		int saved_errno = errno ? errno : EIO;
		fprintf(stderr, "Could not open mtd device: %s\n", mtd);
		return mtd_write_cleanup_failure(close, free, -1, str, saved_errno);
	}
	if (mtd_write_offset_window((size_t)mtdsize, part_offset,
				     (size_t)erasesize,
				     !no_erase || jffs2file != NULL,
				     &partition_capacity) < 0) {
		int saved_errno = errno ? errno : EINVAL;
		fprintf(stderr, "Invalid write offset %zu for MTD device %s\n",
			part_offset, mtd);
		return mtd_write_cleanup_failure(close, free, fd, str, saved_errno);
	}
	if (part_offset > 0) {
		fprintf(stderr, "Seeking on mtd device '%s' to: %zu\n", mtd, part_offset);
		if (mtd_seek_absolute(lseek, fd, part_offset) < 0) {
			int saved_errno = errno ? errno : EIO;
			perror("seek to MTD partition offset");
			return mtd_write_cleanup_failure(close, free, fd, str, saved_errno);
		}
	}

	indicate_writing(mtd);

	w = e = 0;
	
	for (;;) {
		/* Preserve bytes already consumed by image_check() or a prior partition. */
		image_block_length = (size_t)buflen;
		read_status = mtd_image_read_block(read, imagefd, buf,
						   (size_t)erasesize,
						   &image_block_length);
		if (read_status < 0) {
			int saved_errno = errno ? errno : EIO;
			perror("read");
			return mtd_write_cleanup_failure(close, free, fd, str, saved_errno);
		}
		buflen = (int)image_block_length;
		if (read_status == 0)
			break;

		if (skip > 0) {
			skip -= buflen;
			buflen = 0;
			if (skip <= 0)
				indicate_writing(mtd);

			continue;
		}

		if (jffs2file && w >= jffs2_skip_bytes) {
			if (memcmp(buf, JFFS2_EOF, sizeof(JFFS2_EOF) - 1) == 0) {
				if (!quiet)
					fprintf(stderr, "\b\b\b   ");
				if (quiet < 2)
					fprintf(stderr, "\nAppending jffs2 data from %s to %s..\n.", jffs2file, mtd);
				/* got an EOF marker - this is the place to add some jffs2 data */
				if (mtd_write_physical_offset((size_t)mtdsize, part_offset,
						       (size_t)e, &physical_offset) < 0) {
					int saved_errno = errno ? errno : EINVAL;
					fprintf(stderr, "Invalid JFFS2 MTD append offset\n");
					return mtd_write_cleanup_failure(close, free, fd,
								  str, saved_errno);
				}
				skip = mtd_replace_jffs2(mtd, fd, (int)physical_offset, jffs2file);
				if (skip < 0) {
					int saved_errno = errno ? errno : EIO;
					perror("append JFFS2 data");
					return mtd_write_cleanup_failure(close, free, fd, str, saved_errno);
				}
				jffs2_replaced = 1;

				/* don't add it again */
				jffs2file = NULL;

				w += skip;
				e += skip;
				skip -= buflen;
				buflen = 0;
				continue;
			}
			/* no EOF marker, make sure we figure out the last inode number
			 * before appending some data */
			mtd_parse_jffs2data(buf, jffs2dir);
		}

		/* Need to erase the next block before writing data to it. */
		if (!no_erase) {
			while (w + buflen > e - skip_bad_blocks) {
				if (!quiet)
					fprintf(stderr, "\b\b\b[e]");

				/* Check partition end before querying an out-of-range bad block. */
				if ((size_t)e >= partition_capacity) {
					if (!mtd_rollover_is_partition_exhausted(
							partition_capacity, (size_t)e, next != NULL)) {
						int saved_errno = ENOSPC;

						fprintf(stderr, "No next MTD partition after %s\n", mtd);
						return mtd_write_cleanup_failure(close, free, fd,
									  str, saved_errno);
					}
					if (mtd_rollover_partition_progress_valid(
							partition_capacity, (size_t)erasesize,
							(size_t)skip_bad_blocks, (size_t)w) < 0) {
						int saved_errno = errno ? errno : EIO;
						fprintf(stderr,
							"Inconsistent MTD partition progress before rollover: %s\n",
							mtd);
						return mtd_write_cleanup_failure(close, free, fd,
									  str, saved_errno);
					}
					if (mtd_rollover_finish_partition(write, close, fd,
								  NULL, 0) < 0) {
						int saved_errno = errno ? errno : EIO;
						perror("close MTD partition before rollover");
						return mtd_write_cleanup_failure(close, free, -1,
									  str, saved_errno);
					}

					w = 0;
					e = 0;
					skip_bad_blocks = 0;
					mtd = next;
					fprintf(stderr, "\b\b\b   \n");
					goto resume;
				}

				if (mtd_write_physical_offset((size_t)mtdsize, part_offset,
						       (size_t)e, &physical_offset) < 0) {
					int saved_errno = errno ? errno : EINVAL;
					fprintf(stderr, "Invalid physical MTD erase offset\n");
					return mtd_write_cleanup_failure(close, free, fd,
								  str, saved_errno);
				}
				bad_block_status = mtd_block_is_bad(fd, (int)physical_offset);
				if (bad_block_status < 0) {
					int saved_errno = errno ? errno : EIO;
					perror("get MTD erase block status");
					return mtd_write_cleanup_failure(close, free, fd,
								  str, saved_errno);
				}
				if (bad_block_status > 0) {
					if (!quiet)
						fprintf(stderr, "\nSkipping bad block at 0x%08zx   ", e);
					skip_bad_blocks += erasesize;
					e += erasesize;
					if (mtd_seek_relative(lseek, fd, (off_t)erasesize) < 0) {
						int saved_errno = errno ? errno : EIO;
						perror("seek past bad MTD erase block");
						return mtd_write_cleanup_failure(close, free, fd,
									  str, saved_errno);
					}
					continue;
				}

				if (mtd_erase_block(fd, (int)physical_offset) < 0) {
					int saved_errno = errno ? errno : EIO;
					fprintf(stderr, "Failed to erase block\n");
					return mtd_write_cleanup_failure(close, free, fd,
								  str, saved_errno);
				}
				e += erasesize;
			}
		}
		if (mtd_write_offset_has_capacity(partition_capacity,
					 (size_t)w, (size_t)skip_bad_blocks,
					 (size_t)buflen) < 0) {
			int saved_errno = errno ? errno : ENOSPC;
			fprintf(stderr,
				"Image exceeds remaining MTD partition capacity: %s\n",
				mtd);
			return mtd_write_cleanup_failure(close, free, fd, str, saved_errno);
		}
		if (!quiet)
			fprintf(stderr, "\b\b\b[w]");

		if (mtd_write_all(write, fd, buf, (size_t)buflen) < 0) {
			int saved_errno = errno ? errno : EIO;
			perror("write MTD image");
			return mtd_write_cleanup_failure(close, free, fd, str, saved_errno);
		}
		w += buflen;

		buflen = 0;
	}

	if (jffs2_replaced) {
		int callback_status = 0;

		switch (imageformat) {
		case MTD_IMAGE_FORMAT_TRX:
			if (trx_fixup)
				callback_status = trx_fixup(fd, mtd);
			break;
		case MTD_IMAGE_FORMAT_SEAMA:
			if (mtd_fixseama)
				callback_status = mtd_fixseama(mtd, 0, 0);
			break;
		case MTD_IMAGE_FORMAT_WRGG03:
			if (mtd_fixwrgg)
				callback_status = mtd_fixwrgg(mtd, 0, 0);
			break;
		default:
			break;
		}
		if (mtd_fixup_status(callback_status) < 0) {
			fixup_status = -1;
			fixup_errno = errno;
			perror("repair image after JFFS2 append");
		}
	}

	if (!quiet)
		fprintf(stderr, "\b\b\b\b    ");

	if (quiet < 2)
		fprintf(stderr, "\n");

#ifdef FIS_SUPPORT
	if (fis_layout && fis_remap(old_parts, n_old, new_parts, n_new) < 0) {
		if (errno == 0)
			errno = EIO;
		if (fixup_status == 0)
			fixup_errno = errno;
		fixup_status = -1;
		perror("update FIS partition table");
	}
#endif

	if (close(fd) < 0 && fixup_status == 0) {
		int saved_errno = errno ? errno : EIO;
		perror("close MTD device");
		if (str)
			free(str);
		errno = saved_errno;
		return -1;
	}
	if (fixup_status < 0) {
		int saved_errno = fixup_errno ? fixup_errno : EIO;
		if (str)
			free(str);
		errno = saved_errno;
		return -1;
	}
	if (str)
		free(str);
	return 0;
}

static void usage(void)
{
	fprintf(stderr, "Usage: mtd [<options> ...] <command> [<arguments> ...] <device>[:<device>...]\n\n"
	"The device is in the format of mtdX (eg: mtd4) or its label.\n"
	"mtd recognizes these commands:\n"
	"        unlock                  unlock the device\n"
	"        refresh                 refresh mtd partition\n"
	"        erase                   erase all data on device\n"
	"        verify <imagefile>|-    verify <imagefile> (use - for stdin) to device\n"
	"        write <imagefile>|-     write <imagefile> (use - for stdin) to device\n"
	"        jffs2write <file>       append <file> to the jffs2 partition on the device\n");
	if (mtd_resetbc) {
	    fprintf(stderr,
	"        resetbc <device>        reset the uboot boot counter\n");
	}
	if (mtd_fixtrx) {
	    fprintf(stderr,
	"        fixtrx                  fix the checksum in a trx header on first boot\n");
	}
	if (mtd_fixseama) {
	    fprintf(stderr,
	"        fixseama                fix the checksum in a seama header on first boot\n");
	}
	if (mtd_fixwrgg) {
	    fprintf(stderr,
	"        fixwrgg                 fix the checksum in a wrgg header on first boot\n");
	}
	fprintf(stderr,
	"Following options are available:\n"
	"        -q                      quiet mode (once: no [w] on writing,\n"
	"                                           twice: no status messages)\n"
	"        -n                      write without first erasing the blocks\n"
	"        -r                      reboot after successful command\n"
	"        -f                      force write without trx checks\n"
	"        -e <device>             erase <device> before executing the command\n"
	"        -d <name>               directory for jffs2write, defaults to \"tmp\"\n"
	"        -j <name>               integrate <file> into jffs2 data when writing an image\n"
	"        -s <number>             skip the first n bytes when appending data to the jffs2 partiton, defaults to \"0\"\n"
	"        -p <number>             write beginning at partition offset\n"
	"        -l <length>             the length of data that we want to dump\n");
	if (mtd_fixtrx) {
	    fprintf(stderr,
	"        -o offset               offset of the image header in the partition(for fixtrx)\n");
	}
	if (mtd_fixtrx || mtd_fixseama || mtd_fixwrgg) {
		fprintf(stderr,
	"        -c datasize             amount of data to be used for checksum calculation (for fixtrx / fixseama / fixwrgg)\n");
	}
	fprintf(stderr,
#ifdef FIS_SUPPORT
	"        -F <part>[:<size>[:<entrypoint>]][,<part>...]\n"
	"                                alter the fis partition table to create new partitions replacing\n"
	"                                the partitions provided as argument to the write command\n"
	"                                (only valid together with the write command)\n"
#endif
	"\n"
	"Example: To write linux.trx to mtd4 labeled as linux and reboot afterwards\n"
	"         mtd -r write linux.trx linux\n\n");
	exit(1);
}

static void do_reboot(void)
{
	fprintf(stderr, "Rebooting ...\n");
	fflush(stderr);

	/* try regular reboot method first */
	system("/sbin/reboot");
	sleep(2);

	/* if we're still alive at this point, force the kernel to reboot */
	syscall(SYS_reboot,LINUX_REBOOT_MAGIC1,LINUX_REBOOT_MAGIC2,LINUX_REBOOT_CMD_RESTART,NULL);
}

int main (int argc, char **argv)
{
	int ch, i, boot, imagefd = 0, force, unlocked, command_status = 0;
	char *erase[MAX_ARGS], *device = NULL;
	char *fis_layout = NULL;
	size_t offset = 0, data_size = 0, part_offset = 0, dump_len = 0;
	enum {
		CMD_ERASE,
		CMD_WRITE,
		CMD_UNLOCK,
		CMD_JFFS2WRITE,
		CMD_FIXTRX,
		CMD_FIXSEAMA,
		CMD_FIXWRGG,
		CMD_VERIFY,
		CMD_DUMP,
		CMD_RESETBC,
	} cmd = -1;

	erase[0] = NULL;
	boot = 0;
	force = 0;
	buflen = 0;
	quiet = 0;
	no_erase = 0;

	while ((ch = getopt(argc, argv,
#ifdef FIS_SUPPORT
			"F:"
#endif
			"frnqe:d:s:j:p:o:c:l:")) != -1)
		switch (ch) {
			case 'f':
				force = 1;
				break;
			case 'r':
				boot = 1;
				break;
			case 'n':
				no_erase = 1;
				break;
			case 'j':
				jffs2file = optarg;
				break;
			case 's':
				if (mtd_parse_nonnegative_int(optarg, &jffs2_skip_bytes) < 0) {
					fprintf(stderr, "-s: illegal numeric string\n");
					usage();
				}
				break;
			case 'q':
				quiet++;
				break;
			case 'e':
				i = 0;
				while ((erase[i] != NULL) && ((i + 1) < MAX_ARGS))
					i++;

				erase[i++] = optarg;
				erase[i] = NULL;
				break;
			case 'd':
				jffs2dir = optarg;
				break;
			case 'p':
				if (mtd_parse_size(optarg, &part_offset) < 0) {
					fprintf(stderr, "-p: illegal numeric string\n");
					usage();
				}
				break;
			case 'l':
				if (mtd_parse_size(optarg, &dump_len) < 0) {
					fprintf(stderr, "-l: illegal numeric string\n");
					usage();
				}
				break;
			case 'o':
				if (mtd_parse_size(optarg, &offset) < 0) {
					fprintf(stderr, "-o: illegal numeric string\n");
					usage();
				}
				break;
			case 'c':
				if (mtd_parse_size(optarg, &data_size) < 0) {
					fprintf(stderr, "-c: illegal numeric string\n");
					usage();
				}
				break;
#ifdef FIS_SUPPORT
			case 'F':
				fis_layout = optarg;
				break;
#endif
			case '?':
			default:
				usage();
		}
	argc -= optind;
	argv += optind;

	if (argc < 2)
		usage();

	if ((strcmp(argv[0], "unlock") == 0) && (argc == 2)) {
		cmd = CMD_UNLOCK;
		device = argv[1];
	} else if ((strcmp(argv[0], "erase") == 0) && (argc == 2)) {
		cmd = CMD_ERASE;
		device = argv[1];
	} else if (((strcmp(argv[0], "resetbc") == 0) && (argc == 2)) && mtd_resetbc) {
		cmd = CMD_RESETBC;
		device = argv[1];
	} else if (((strcmp(argv[0], "fixtrx") == 0) && (argc == 2)) && mtd_fixtrx) {
		cmd = CMD_FIXTRX;
		device = argv[1];
	} else if (((strcmp(argv[0], "fixseama") == 0) && (argc == 2)) && mtd_fixseama) {
		cmd = CMD_FIXSEAMA;
		device = argv[1];
	} else if (((strcmp(argv[0], "fixwrgg") == 0) && (argc == 2)) && mtd_fixwrgg) {
		cmd = CMD_FIXWRGG;
		device = argv[1];
	} else if ((strcmp(argv[0], "verify") == 0) && (argc == 3)) {
		cmd = CMD_VERIFY;
		imagefile = argv[1];
		device = argv[2];
	} else if ((strcmp(argv[0], "dump") == 0) && (argc == 2)) {
		cmd = CMD_DUMP;
		device = argv[1];
	} else if ((strcmp(argv[0], "write") == 0) && (argc == 3)) {
		int image_status;

		cmd = CMD_WRITE;
		device = argv[2];

		if (strcmp(argv[1], "-") == 0) {
			imagefile = "<stdin>";
			imagefd = 0;
		} else {
			imagefile = argv[1];
			if ((imagefd = mtd_image_open_regular_file(open, fstat, close, argv[1])) < 0) {
				fprintf(stderr, "Couldn't open image file: %s!\n", imagefile);
				exit(1);
			}
		}

		if (!mtd_check(device, part_offset, !no_erase || jffs2file != NULL)) {
			fprintf(stderr, "Can't open device for writing!\n");
			exit(1);
		}
		/* check trx file before erasing or writing anything */
		image_status = image_check(imagefd, device);
		if (image_status < 0) {
			perror("read image header");
			exit(1);
		}
		if (image_status == 0 && !force) {
			fprintf(stderr, "Image check failed.\n");
			exit(1);
		}
	} else if ((strcmp(argv[0], "jffs2write") == 0) && (argc == 3)) {
		cmd = CMD_JFFS2WRITE;
		device = argv[2];

		imagefile = argv[1];
		if (!mtd_check(device, 0, 1)) {
			fprintf(stderr, "Can't open device for writing!\n");
			exit(1);
		}
	} else {
		usage();
	}

	sync();

	i = 0;
	unlocked = 0;
	while (erase[i] != NULL) {
		if (mtd_unlock(erase[i]) < 0 && cmd == CMD_UNLOCK)
			command_status = 1;
		if (mtd_erase(erase[i]) < 0)
			command_status = 1;
		if (strcmp(erase[i], device) == 0)
			unlocked = 1;
		i++;
	}

	if (command_status != 0)
		goto sync_and_exit;

	switch (cmd) {
		case CMD_UNLOCK:
			if (!unlocked && mtd_unlock(device) < 0)
				command_status = 1;
			break;
		case CMD_VERIFY:
			if (mtd_verify_image(device, imagefile, part_offset) < 0)
				command_status = 1;
			break;
		case CMD_DUMP:
			if (mtd_dump(device, offset, dump_len) < 0)
				command_status = 1;
			break;
		case CMD_ERASE:
			if (!unlocked)
				mtd_unlock(device);
			if (mtd_erase(device) < 0)
				command_status = 1;
			break;
		case CMD_WRITE:
			if (!unlocked)
				mtd_unlock(device);
			if (mtd_write(imagefd, device, fis_layout, part_offset) < 0)
				command_status = 1;
			break;
		case CMD_JFFS2WRITE:
			if (!unlocked)
				mtd_unlock(device);
			if (mtd_write_jffs2(device, imagefile, jffs2dir) < 0)
				command_status = 1;
			break;
		case CMD_FIXTRX:
			if (mtd_fixtrx &&
			    mtd_fixup_status(mtd_fixtrx(device, offset, data_size)) < 0) {
				perror("fix TRX image");
				command_status = 1;
			}
			break;
		case CMD_RESETBC:
			if (mtd_resetbc &&
			    mtd_fixup_status(mtd_resetbc(device)) < 0) {
				perror("reset boot counter");
				command_status = 1;
			}
			break;
		case CMD_FIXSEAMA:
			if (mtd_fixseama &&
			    mtd_fixup_status(mtd_fixseama(device, 0, data_size)) < 0) {
				perror("fix SEAMA image");
				command_status = 1;
			}
			break;
		case CMD_FIXWRGG:
			if (mtd_fixwrgg &&
			    mtd_fixup_status(mtd_fixwrgg(device, 0, data_size)) < 0) {
				perror("fix WRGG image");
				command_status = 1;
			}
			break;
	}

sync_and_exit:
	sync();

	if (boot && command_status == 0)
		do_reboot();

	return command_status;
}
