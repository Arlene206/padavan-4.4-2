/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>

#include "process_io_retry_policy.h"
#include "flash_mtd_proc_policy.h"
#include "flash_mtd_ioctl_retry_policy.h"
#include "flash_mtd_unlock_policy.h"
#include "flash_mtd_read_status_policy.h"
#include "flash_mtd_bad_block_policy.h"
#include <limits.h>

#include <mtd-abi.h>
#include "flash_mtd.h"
#include "flash_mtd_errno_policy.h"
#include "flash_mtd_device_name_policy.h"

#ifndef ROUNDUP
#define ROUNDUP(x, y)		((((x)+((y)-1))/(y))*(y))
#endif

#ifndef ROUNDDOWN
#define ROUNDDOWN(x, y)		((x) - (x%y))
#endif

struct mtd_info {
	char dev[FLASH_MTD_DEVICE_NAME_SIZE];
	unsigned int size;
	unsigned int erasesize;
	unsigned int writesize;
	int type;
};

int
mtd_dev_idx(const char *mtd_part)
{
	int fd;
	int idx;
	int saved_errno;

	if (!mtd_part || !*mtd_part) {
		errno = EINVAL;
		return -1;
	}
	fd = process_io_open_with_retry("/proc/mtd", O_RDONLY,
					process_io_system_open, NULL);
	if (fd < 0)
		return -1;

	idx = flash_mtd_proc_mtd_index_with_reader(
		fd, mtd_part, process_io_system_read, NULL);
	saved_errno = errno;
	(void)close(fd);
	if (idx < 0)
		errno = saved_errno;

	return idx;
}

static int
mtd_dev_open(const char *mtd_part, int flags, struct mtd_info *p_mi)
{
	struct mtd_info_user miu;
	char mtd_dev[FLASH_MTD_DEVICE_PATH_SIZE];
	int idx, fd;

	if (!p_mi)
		return -1;
	idx = mtd_dev_idx(mtd_part);
	if (idx < 0)
		return -1;

	snprintf(mtd_dev, sizeof(mtd_dev), "/dev/mtd%d", idx);
	fd = process_io_open_with_retry(mtd_dev, flags,
					   process_io_system_open, NULL);
	if (fd < 0)
		return fd;

	if (flash_mtd_readonly_ioctl(fd, MEMGETINFO, &miu) < 0) {
		int saved_errno = errno;
		(void)close(fd);
		errno = flash_mtd_errno_after_cleanup(saved_errno);
		return -1;
	}

	snprintf(p_mi->dev, sizeof(p_mi->dev), "mtd%d", idx);
	p_mi->size = miu.size;
	p_mi->erasesize = miu.erasesize;
	p_mi->writesize = miu.writesize;
	p_mi->type = miu.type;

	return fd;
}

static int
mtd_block_is_bad(int fd, int mtd_type, loff_t offset)
{
	if (mtd_type != MTD_NANDFLASH && mtd_type != MTD_MLCNANDFLASH)
		return 0;

	{
		int ret = flash_mtd_readonly_ioctl(fd, MEMGETBADBLOCK, &offset);
		if (ret > 0)
			return 1;
		if (ret < 0)
			return -1;
	}

	return 0;
}

struct mtd_bad_block_context {
	int fd;
	int type;
};

static int
mtd_bad_block_probe(size_t physical_offset, void *opaque)
{
	struct mtd_bad_block_context *context =
		(struct mtd_bad_block_context *)opaque;

	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return mtd_block_is_bad(context->fd, context->type,
				(loff_t)physical_offset);
}


static ssize_t
read_safe(int fd, unsigned char *buf, size_t buf_len)
{
	size_t r_len = 0;

	while (r_len < buf_len) {
		ssize_t ret = process_io_read(fd, buf + r_len, buf_len - r_len);
		if (ret < 0)
			return -1;
		
		if (ret == 0)
			break;
		
		r_len += ret;
	}

	return (ssize_t)r_len;
}

static ssize_t
write_safe(int fd, const unsigned char *buf, size_t buf_len)
{
	size_t w_len = 0;

	while (w_len < buf_len) {
		ssize_t ret = process_io_write(fd, buf + w_len, buf_len - w_len);
		if (ret < 0)
			return -1;
		if (ret == 0) {
			errno = EIO;
			return -1;
		}
		w_len += (size_t)ret;
	}

	return (ssize_t)w_len;
}

static int
mtd_verify_mapped_write(int fd, const struct mtd_info *mi, size_t offset,
			const unsigned char *expected, size_t count)
{
	struct mtd_bad_block_context context;
	unsigned char *verify;
	size_t remaining, logical_offset, expected_offset, bad_shift;
	int saved_errno, map_status;

	if (!mi || !expected || !mi->erasesize || count == 0 ||
	    offset > (size_t)mi->size ||
	    count > (size_t)mi->size - offset) {
		errno = EINVAL;
		return -1;
	}
	verify = (unsigned char *)malloc(mi->erasesize);
	if (!verify)
		return -1;

	context.fd = fd;
	context.type = mi->type;
	remaining = count;
	logical_offset = offset;
	expected_offset = 0;
	bad_shift = 0;

	if (mi->type == MTD_NANDFLASH || mi->type == MTD_MLCNANDFLASH) {
		map_status = flash_mtd_map_logical_prefix_shift(
			logical_offset - logical_offset % mi->erasesize,
			mi->erasesize, mi->size, mtd_bad_block_probe, &context,
			&bad_shift);
		if (map_status != FLASH_MTD_BAD_BLOCK_MAP_OK)
			goto failed;
	}

	while (remaining > 0) {
		size_t physical_offset, chunk;
		ssize_t read_length;

		map_status = flash_mtd_map_logical_read_chunk(
			logical_offset, remaining, mi->erasesize, mi->size,
			&bad_shift, mtd_bad_block_probe, &context,
			&physical_offset, &chunk);
		if (map_status != FLASH_MTD_BAD_BLOCK_MAP_OK)
			goto failed;
		if (process_io_lseek_set(fd, (off_t)physical_offset) < 0)
			goto failed;
		read_length = read_safe(fd, verify, chunk);
		if (read_length < 0)
			goto failed;
		if ((size_t)read_length != chunk ||
		    memcmp(verify, expected + expected_offset, chunk) != 0) {
			errno = EIO;
			goto failed;
		}
		logical_offset += chunk;
		expected_offset += chunk;
		remaining -= chunk;
	}
	free(verify);
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	free(verify);
	errno = saved_errno;
	return -1;
}


int
flash_mtd_read(const char *mtd_part, int offset, unsigned char *buf, size_t count)
{
	int fd, ret, close_status;
	int operation_errno, close_errno;
	ssize_t r_len;
	struct mtd_info mi;

	if (!mtd_part || !buf || offset < 0 || count < 1 || count > INT_MAX)
		return FLASH_MTD_READ_STATUS_INVALID;

	memset(&mi, 0, sizeof(mi));
	fd = mtd_dev_open(mtd_part, O_RDONLY|O_SYNC, &mi);
	if (fd < 0) {
		fprintf(stderr, "%s: failed to open MTD partition %s\n",
			__func__, mtd_part);
		return FLASH_MTD_READ_STATUS_OPEN;
	}

	ret = 0;
	if ((size_t)offset > mi.size || count > (size_t)mi.size - (size_t)offset) {
		fprintf(stderr, "%s: out of MTD partition (offset: 0x%x, count: 0x%x, %s size: 0x%x)\n",
			__func__, offset, count, mi.dev, mi.size);
		ret = FLASH_MTD_READ_STATUS_RANGE;
		goto out_err;
	}

	if (mi.type == MTD_NANDFLASH || mi.type == MTD_MLCNANDFLASH) {
		struct mtd_bad_block_context context;
		size_t remaining = count;
		size_t logical_offset = (size_t)offset;
		size_t buffer_offset = 0;
		size_t bad_shift = 0;

		if (!mi.erasesize) {
			ret = FLASH_MTD_READ_STATUS_INVALID;
			goto out_err;
		}
		context.fd = fd;
		context.type = mi.type;

		{
			int prefix_status = flash_mtd_map_logical_prefix_shift(
				logical_offset - logical_offset % mi.erasesize,
				mi.erasesize, mi.size, mtd_bad_block_probe, &context,
				&bad_shift);
			if (prefix_status != FLASH_MTD_BAD_BLOCK_MAP_OK) {
				if (prefix_status == FLASH_MTD_BAD_BLOCK_MAP_IO)
					ret = FLASH_MTD_READ_STATUS_IO;
				else if (prefix_status == FLASH_MTD_BAD_BLOCK_MAP_RANGE)
					ret = FLASH_MTD_READ_STATUS_RANGE;
				else
					ret = FLASH_MTD_READ_STATUS_INVALID;
				fprintf(stderr,
					"%s: failed to map NAND prefix before logical offset 0x%lx (errno: %d)\n",
					__func__, (unsigned long)logical_offset, errno);
				goto out_err;
			}
		}

		while (remaining > 0) {
			size_t physical_offset, chunk;
			int map_status;

			map_status = flash_mtd_map_logical_read_chunk(
				logical_offset, remaining, mi.erasesize, mi.size,
				&bad_shift, mtd_bad_block_probe, &context,
				&physical_offset, &chunk);
			if (map_status != FLASH_MTD_BAD_BLOCK_MAP_OK) {
				if (map_status == FLASH_MTD_BAD_BLOCK_MAP_IO)
					ret = FLASH_MTD_READ_STATUS_IO;
				else if (map_status == FLASH_MTD_BAD_BLOCK_MAP_RANGE)
					ret = FLASH_MTD_READ_STATUS_RANGE;
				else
					ret = FLASH_MTD_READ_STATUS_INVALID;
				fprintf(stderr,
					"%s: failed to map NAND read at logical offset 0x%lx (errno: %d)\n",
					__func__, (unsigned long)logical_offset, errno);
				goto out_err;
			}

			ret = flash_mtd_read_seek_status(
				(long)process_io_lseek_set(fd, (off_t)physical_offset));
			if (ret != FLASH_MTD_READ_STATUS_OK) {
				fprintf(stderr,
					"%s: failed to seek %s to mapped offset 0x%lx (errno: %d)\n",
					__func__, mi.dev, (unsigned long)physical_offset, errno);
				goto out_err;
			}

			r_len = read_safe(fd, buf + buffer_offset, chunk);
			ret = flash_mtd_read_length_status((long)r_len, chunk);
			if (ret != FLASH_MTD_READ_STATUS_OK) {
				if (r_len < 0) {
					fprintf(stderr,
						"%s: failed to read %lu mapped bytes from %s (errno: %d)\n",
						__func__, (unsigned long)chunk, mi.dev, errno);
				} else {
					fprintf(stderr,
						"%s: short mapped read from %s (expected %lu, got %lu bytes)\n",
						__func__, mi.dev, (unsigned long)chunk,
						(unsigned long)r_len);
				}
				goto out_err;
			}

			logical_offset += chunk;
			buffer_offset += chunk;
			remaining -= chunk;
		}
	} else {
		ret = flash_mtd_read_seek_status((long)process_io_lseek_set(fd, (off_t)offset));
		if (ret != FLASH_MTD_READ_STATUS_OK) {
			fprintf(stderr, "%s: failed to seek %s to offset 0x%x (errno: %d)\n",
				__func__, mi.dev, offset, errno);
			goto out_err;
		}

		r_len = read_safe(fd, buf, count);
		ret = flash_mtd_read_length_status((long)r_len, count);
		if (ret != FLASH_MTD_READ_STATUS_OK) {
			if (r_len < 0) {
				fprintf(stderr, "%s: failed to read %lu bytes from %s (errno: %d)\n",
					__func__, (unsigned long)count, mi.dev, errno);
			} else {
				fprintf(stderr,
					"%s: short read from %s (expected %lu, got %lu bytes)\n",
					__func__, mi.dev, (unsigned long)count,
					(unsigned long)r_len);
			}
			goto out_err;
		}
	}

out_err:
	operation_errno = errno;
	fflush(stderr);
	close_status = close(fd);
	ret = flash_mtd_close_result_status(
		ret, close_status, FLASH_MTD_READ_STATUS_CLOSE);
	if (close_status < 0) {
		close_errno = flash_mtd_errno_after_cleanup(errno);
		if (ret == FLASH_MTD_READ_STATUS_CLOSE) {
			operation_errno = close_errno;
			fprintf(stderr,
				"%s: failed to close MTD partition %s after read (errno: %d)\n",
				__func__, mtd_part, close_errno);
		} else {
			fprintf(stderr,
				"%s: close also failed for %s after read status %d (errno: %d)\n",
				__func__, mtd_part, ret, close_errno);
		}
	}
	if (ret != FLASH_MTD_READ_STATUS_OK)
		errno = flash_mtd_errno_after_cleanup(operation_errno);
	return ret;
}

int
flash_mtd_write(const char *mtd_part, int offset, unsigned char *buf, size_t count)
{
	int fd, ret, cnt, len, ofs, ofs_align;
	int prefix_status, close_status, operation_status;
	int operation_errno, close_errno;
	size_t bad_shift;
	unsigned char *ptr, *tmp = NULL, *tmp_ubi = NULL;
	struct mtd_info mi;
	struct mtd_bad_block_context bad_context;
	struct erase_info_user ei;

	if (!mtd_part || !buf || offset < 0 || count < 1 || count > INT_MAX ||
	    count > (size_t)INT_MAX - (size_t)offset)
		return -1;

	memset(&mi, 0, sizeof(mi));
	fd = mtd_dev_open(mtd_part, O_RDWR|O_SYNC, &mi);
	if (fd < 0) {
		fprintf(stderr, "%s: failed to open MTD partition %s\n",
			__func__, mtd_part);
		return -2;
	}

	ret = 0;

	if (!mi.erasesize || !mi.writesize ||
	    mi.erasesize > INT_MAX || mi.writesize > INT_MAX ||
	    count > INT_MAX || (size_t)offset > mi.size ||
	    count > (size_t)mi.size - (size_t)offset) {
		fprintf(stderr, "%s: out of MTD partition (offset: 0x%x, count: 0x%x, %s size: 0x%x)\n",
			__func__, offset, count, mi.dev, mi.size);
		ret = -3;
		goto out_err;
	}

	ptr = (unsigned char*) buf;

	/* align offset and length to write size of UBI volume backed MTD device. */
	if (mi.type == MTD_UBIVOLUME) {
		int old_offset = offset;
		size_t tmp_count, old_count = count;
		
		if ((size_t)offset + count > (size_t)-1 - (mi.writesize - 1)) {
			ret = -3;
			goto out_err;
		}
		tmp_count = ROUNDUP((size_t)offset + count, mi.writesize);
		offset = ROUNDDOWN(offset, (int)mi.writesize);
		count = tmp_count - offset;
		if (count > INT_MAX ||
		    count > (size_t)INT_MAX - (size_t)offset) {
			ret = -3;
			goto out_err;
		}
		
		if (offset != old_offset || count != old_count) {
			if ((size_t)offset > mi.size || count > (size_t)mi.size - (size_t)offset) {
				fprintf(stderr, "%s: out of UBI partition. (aligned offset: 0x%x, count: 0x%x, %s size: 0x%x)\n",
					__func__, offset, count, mi.dev, mi.size);
				ret = -3;
				goto out_err;
			}
			
			tmp_ubi = malloc(count);
			if (!tmp_ubi) {
				fprintf(stderr, "%s: failed to alloc memory for %u bytes\n",
					__func__, count);
				ret = -1;
				goto out_err;
			}
			if (flash_mtd_read(mtd_part, offset, tmp_ubi, count) != 0) {
				ret = -4;
				goto out_err;
			}
			memcpy(tmp_ubi + (old_offset - offset), buf, old_count);
			ptr = tmp_ubi;
		}
	}

	bad_context.fd = fd;
	bad_context.type = mi.type;
	bad_shift = 0;
	if (mi.type == MTD_NANDFLASH || mi.type == MTD_MLCNANDFLASH) {
		size_t logical_block_start =
			((size_t)offset / mi.erasesize) * mi.erasesize;

		prefix_status = flash_mtd_map_logical_prefix_shift(
			logical_block_start, mi.erasesize, mi.size,
			mtd_bad_block_probe, &bad_context, &bad_shift);
		if (prefix_status != FLASH_MTD_BAD_BLOCK_MAP_OK) {
			fprintf(stderr,
				"%s: failed to map NAND prefix before logical offset 0x%x (errno: %d)\n",
				__func__, offset, errno);
			ret = (prefix_status == FLASH_MTD_BAD_BLOCK_MAP_IO) ? -4 : -3;
			goto out_err;
		}
	}

	tmp = (unsigned char *)malloc(mi.erasesize);
	if (!tmp) {
		fprintf(stderr, "%s: failed to alloc memory for %u bytes\n",
			__func__, mi.erasesize);
		ret = -1;
		goto out_err;
	}

	cnt = (int)count;
	ofs = offset;

	while (cnt > 0) {
		size_t physical_block;
		int map_status;
		int unlock_result;
		int unlock_errno;

		ofs_align = (ofs / (int)mi.erasesize) * (int)mi.erasesize;	/* aligned to erase boundary */
		len = (int)mi.erasesize - (ofs - ofs_align);
		if (cnt < len)
			len = cnt;

		map_status = flash_mtd_map_good_erase_block(
			(size_t)ofs_align, mi.erasesize, mi.size, &bad_shift,
			mtd_bad_block_probe, &bad_context, &physical_block);
		if (map_status != FLASH_MTD_BAD_BLOCK_MAP_OK) {
			fprintf(stderr,
				"%s: failed to map erase block 0x%x on %s (errno: %d)\n",
				__func__, ofs_align, mi.dev, errno);
			ret = (map_status == FLASH_MTD_BAD_BLOCK_MAP_IO) ? -4 : -3;
			break;
		}
		ei.start = (unsigned int)physical_block;
		ei.length = mi.erasesize;
		/* backup */
		if (process_io_lseek_set(fd, (off_t)ei.start) < 0) {
			fprintf(stderr, "%s: failed to seek 0x%x on %s (errno: %d)\n",
				__func__, ei.start, mi.dev, errno);
			ret = -4;
			break;
		}
		if (read_safe(fd, tmp, mi.erasesize) != (ssize_t)mi.erasesize) {
			fprintf(stderr, "%s: failed to read %u bytes from %s (errno: %d)\n",
				__func__, mi.erasesize, mi.dev, errno);
			ret = -4;
			break;
		}
		
		/* Unlock is optional only when the device lacks an unlock method. */
		errno = 0;
		unlock_result = ioctl(fd, MEMUNLOCK, &ei);
		unlock_errno = errno;
		if (flash_mtd_optional_unlock_status(unlock_result,
						     unlock_errno) < 0) {
			fprintf(stderr,
				"%s: failed to unlock %s at start 0x%x, length 0x%x (errno: %d)\n",
				__func__, mi.dev, ei.start, ei.length, errno);
			ret = -5;
			break;
		}

		/* erase */
		if (ioctl(fd, MEMERASE, &ei) < 0) {
			fprintf(stderr, "%s: failed to erase %s at start 0x%x, length 0x%x (errno: %d)\n",
				__func__, mi.dev, ei.start, ei.length, errno);
			ret = -5;
			break;
		}
		
		/* write */
		if (process_io_lseek_set(fd, (off_t)ei.start) < 0) {
			fprintf(stderr, "%s: failed to seek 0x%x on %s (errno: %d)\n",
				__func__, ei.start, mi.dev, errno);
			ret = -6;
			break;
		}
		memcpy(tmp + (ofs - ofs_align), ptr, len);
		if (write_safe(fd, tmp, mi.erasesize) != (ssize_t)mi.erasesize) {
			fprintf(stderr, "%s: failed to write %u bytes to %s (errno: %d)\n",
				__func__, mi.erasesize, mi.dev, errno);
			ret = -6;
			break;
		}
		ptr += len;
		ofs += len;
		cnt -= len;
	}

	free(tmp);

	/* Verify through the same bad-block mapping used by the write loop. */
	if (cnt == 0 && mi.type != MTD_UBIVOLUME) {
		if (mtd_verify_mapped_write(fd, &mi, (size_t)offset,
					    buf, count) < 0) {
			fprintf(stderr,
				"%s: failed to verify after write to %s (errno: %d)\n",
				__func__, mi.dev, errno);
			ret = -7;
		}
	}

out_err:

	operation_status = ret;
	operation_errno = errno;
	if (tmp_ubi)
		free(tmp_ubi);

	close_status = close(fd);
	ret = flash_mtd_close_result_status(
		operation_status, close_status, FLASH_MTD_WRITE_STATUS_CLOSE);
	if (close_status < 0) {
		close_errno = flash_mtd_errno_after_cleanup(errno);
		if (operation_status == 0)
			operation_errno = close_errno;
		fprintf(stderr,
			"%s: close failed for %s after write status %d (errno: %d)\n",
			__func__, mtd_part, operation_status, close_errno);
	}
	if (ret != 0)
		errno = flash_mtd_errno_after_cleanup(operation_errno);

	return ret;
}

