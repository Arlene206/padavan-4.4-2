/*
 * NVRAM variable manipulation (Linux kernel half)
 *
 * Copyright 2005, Broadcom Corporation
 * All Rights Reserved.
 * 
 * THIS SOFTWARE IS OFFERED "AS IS", AND BROADCOM GRANTS NO WARRANTIES OF ANY
 * KIND, EXPRESS OR IMPLIED, BY STATUTE, COMMUNICATION OR OTHERWISE. BROADCOM
 * SPECIFICALLY DISCLAIMS ANY IMPLIED WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A SPECIFIC PURPOSE OR NONINFRINGEMENT CONCERNING THIS SOFTWARE.
 *
 * $Id: nvram_linux.c,v 1.1 2007/06/08 07:38:05 arthur Exp $
 */
#define ASUS_NVRAM

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/errno.h>
#include <linux/spinlock.h>
#include <linux/sched.h>
#include <linux/slab.h>

#include <linux/mm.h>
#include <linux/vmalloc.h>
#include <linux/version.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/mtd/mtd.h>

#include <nvram/bcmnvram.h>

#include "nvram_compaction_policy.h"
#include "nvram_set_policy.h"
#include "nvram_snapshot_policy.h"
#include "nvram_sensitive_buffer_policy.h"
#include "nvram.c"
#include "nvram_snapshot_policy.h"

#define NVRAM_DRIVER_VERSION	"0.08"
#define PROC_NVRAM_NAME		"nvram"
#define MTD_NVRAM_NAME		"Config"
#define NVRAM_VALUES_SPACE	(NVRAM_MTD_SIZE*2)

extern int mt_mtd_read_nm_wifi(char *name, loff_t from, size_t len, u_char *buf);
extern int mt_mtd_write_nm_wifi(char *name, loff_t to, size_t len, const u_char *buf);

#define ra_mtd_read_nm mt_mtd_read_nm_wifi
#define ra_mtd_write_nm mt_mtd_write_nm_wifi

/* Globals */
static DEFINE_SPINLOCK(nvram_lock);
static DEFINE_MUTEX(nvram_sem);
static int nvram_major = -1;
static struct proc_dir_entry *g_pdentry = NULL;
static char *nvram_values = NULL;
static unsigned long nvram_offset = 0;

/*
 * Release the scratch image only after its contents have been erased. The
 * exported kernel nvram_set() API retains its non-sleeping allocation path;
 * only the userspace ioctl caller may request vmalloc-backed scratch storage.
 */
static void
nvram_compaction_snapshot_release(char *snapshot, size_t allocated,
                                  int uses_vmalloc)
{
	nvram_sensitive_buffer_clear(snapshot, allocated);
	if (uses_vmalloc)
		vfree(snapshot);
	else
		kfree(snapshot);
}

/*
 * Compact only the value arena: retaining tuple nodes and their val_tmp bits
 * keeps volatile settings volatile. Allocate the scratch image outside the
 * spinlock; the ioctl path can use vmalloc while the exported API stays
 * non-sleeping with GFP_ATOMIC allocation.
 */
static int
nvram_compact_values(int allow_sleep)
{
	struct nvram_tuple *t;
	char *snapshot;
	unsigned long flags, base_address;
	size_t allocated, old_used, compacted_used, bucket;
	int snapshot_uses_vmalloc, ret;

	for (;;) {
		/* Sample the required scratch size without allocating under the lock. */
		spin_lock_irqsave(&nvram_lock, flags);
		if (!nvram_values || nvram_offset > NVRAM_VALUES_SPACE) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			return -EIO;
		}
		allocated = (size_t)nvram_offset;
		spin_unlock_irqrestore(&nvram_lock, flags);

		if (allocated == 0)
			return 0;
		snapshot_uses_vmalloc =
			nvram_compaction_snapshot_uses_vmalloc(allow_sleep);
		snapshot = snapshot_uses_vmalloc ?
			vmalloc(allocated) : kmalloc(allocated, GFP_ATOMIC);
		if (!snapshot)
			return -ENOMEM;

		spin_lock_irqsave(&nvram_lock, flags);
		if (!nvram_values || nvram_offset > NVRAM_VALUES_SPACE) {
			ret = -EIO;
			goto done;
		}
		old_used = (size_t)nvram_offset;
		/*
		 * Another writer may have grown the arena while scratch memory was allocated.
		 * Release the lock and retry with a sufficiently large snapshot;
		 * a smaller/current arena can be copied safely under this lock.
		 */
		if (!nvram_compaction_snapshot_has_capacity(allocated, old_used)) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			nvram_compaction_snapshot_release(
				snapshot, allocated, snapshot_uses_vmalloc);
			continue;
		}
		if (old_used == 0) {
			ret = 0;
			goto done;
		}

		memcpy(snapshot, nvram_values, old_used);
		base_address = (unsigned long)nvram_values;
		compacted_used = 0;

		/* Validate every old pointer and the total compacted size before
		 * changing any tuple pointer or byte in the live value arena. */
		for (bucket = 0; bucket < ARRAYSIZE(nvram_hash); bucket++) {
			for (t = nvram_hash[bucket]; t; t = t->next) {
				unsigned long value_address;
				size_t source_offset, value_length;

				if (!t->value) {
					ret = -EIO;
					goto done;
				}
				value_address = (unsigned long)t->value;
				if (value_address < base_address ||
				    (size_t)(value_address - base_address) >= old_used) {
					ret = -EIO;
					goto done;
				}
				source_offset = (size_t)(value_address - base_address);
				if (nvram_compaction_value_length(snapshot, old_used,
							  source_offset, &value_length) != 0) {
					ret = -EIO;
					goto done;
				}
				if (!nvram_compaction_fits(NVRAM_VALUES_SPACE,
							   compacted_used, value_length)) {
					ret = -ENOSPC;
					goto done;
				}
				compacted_used += value_length + 1;
			}
		}

		nvram_sensitive_buffer_clear(nvram_values, NVRAM_VALUES_SPACE);
		compacted_used = 0;

		for (bucket = 0; bucket < ARRAYSIZE(nvram_hash); bucket++) {
			for (t = nvram_hash[bucket]; t; t = t->next) {
				unsigned long value_address = (unsigned long)t->value;
				size_t source_offset, value_length;

				source_offset = (size_t)(value_address - base_address);
				/* The complete source span was validated above. */
				nvram_compaction_value_length(snapshot, old_used,
						      source_offset, &value_length);
				t->value = &nvram_values[compacted_used];
				t->val_len = value_length;
				memcpy(t->value, snapshot + source_offset, value_length + 1);
				compacted_used += value_length + 1;
			}
		}

		nvram_offset = compacted_used;
		ret = 0;

	done:
		spin_unlock_irqrestore(&nvram_lock, flags);
		nvram_compaction_snapshot_release(
			snapshot, allocated, snapshot_uses_vmalloc);
		return ret;
	}
}

// from src/shared/bcmutils.c
/*******************************************************************************
 * crc8
 *
 * Computes a crc8 over the input data using the polynomial:
 *
 *       x^8 + x^7 +x^6 + x^4 + x^2 + 1
 *
 * The caller provides the initial value (either CRC8_INIT_VALUE
 * or the previous returned value) to allow for processing of
 * discontiguous blocks of data.  When generating the CRC the
 * caller is responsible for complementing the final return value
 * and inserting it into the byte stream.  When checking, a final
 * return value of CRC8_GOOD_VALUE indicates a valid CRC.
 *
 * Reference: Dallas Semiconductor Application Note 27
 *   Williams, Ross N., "A Painless Guide to CRC Error Detection Algorithms",
 *     ver 3, Aug 1993, ross@guest.adelaide.edu.au, Rocksoft Pty Ltd.,
 *     ftp://ftp.rocksoft.com/clients/rocksoft/papers/crc_v3.txt
 *
 * ****************************************************************************
 */

static uint8_t crc8_table[256] = {
    0x00, 0xF7, 0xB9, 0x4E, 0x25, 0xD2, 0x9C, 0x6B,
    0x4A, 0xBD, 0xF3, 0x04, 0x6F, 0x98, 0xD6, 0x21,
    0x94, 0x63, 0x2D, 0xDA, 0xB1, 0x46, 0x08, 0xFF,
    0xDE, 0x29, 0x67, 0x90, 0xFB, 0x0C, 0x42, 0xB5,
    0x7F, 0x88, 0xC6, 0x31, 0x5A, 0xAD, 0xE3, 0x14,
    0x35, 0xC2, 0x8C, 0x7B, 0x10, 0xE7, 0xA9, 0x5E,
    0xEB, 0x1C, 0x52, 0xA5, 0xCE, 0x39, 0x77, 0x80,
    0xA1, 0x56, 0x18, 0xEF, 0x84, 0x73, 0x3D, 0xCA,
    0xFE, 0x09, 0x47, 0xB0, 0xDB, 0x2C, 0x62, 0x95,
    0xB4, 0x43, 0x0D, 0xFA, 0x91, 0x66, 0x28, 0xDF,
    0x6A, 0x9D, 0xD3, 0x24, 0x4F, 0xB8, 0xF6, 0x01,
    0x20, 0xD7, 0x99, 0x6E, 0x05, 0xF2, 0xBC, 0x4B,
    0x81, 0x76, 0x38, 0xCF, 0xA4, 0x53, 0x1D, 0xEA,
    0xCB, 0x3C, 0x72, 0x85, 0xEE, 0x19, 0x57, 0xA0,
    0x15, 0xE2, 0xAC, 0x5B, 0x30, 0xC7, 0x89, 0x7E,
    0x5F, 0xA8, 0xE6, 0x11, 0x7A, 0x8D, 0xC3, 0x34,
    0xAB, 0x5C, 0x12, 0xE5, 0x8E, 0x79, 0x37, 0xC0,
    0xE1, 0x16, 0x58, 0xAF, 0xC4, 0x33, 0x7D, 0x8A,
    0x3F, 0xC8, 0x86, 0x71, 0x1A, 0xED, 0xA3, 0x54,
    0x75, 0x82, 0xCC, 0x3B, 0x50, 0xA7, 0xE9, 0x1E,
    0xD4, 0x23, 0x6D, 0x9A, 0xF1, 0x06, 0x48, 0xBF,
    0x9E, 0x69, 0x27, 0xD0, 0xBB, 0x4C, 0x02, 0xF5,
    0x40, 0xB7, 0xF9, 0x0E, 0x65, 0x92, 0xDC, 0x2B,
    0x0A, 0xFD, 0xB3, 0x44, 0x2F, 0xD8, 0x96, 0x61,
    0x55, 0xA2, 0xEC, 0x1B, 0x70, 0x87, 0xC9, 0x3E,
    0x1F, 0xE8, 0xA6, 0x51, 0x3A, 0xCD, 0x83, 0x74,
    0xC1, 0x36, 0x78, 0x8F, 0xE4, 0x13, 0x5D, 0xAA,
    0x8B, 0x7C, 0x32, 0xC5, 0xAE, 0x59, 0x17, 0xE0,
    0x2A, 0xDD, 0x93, 0x64, 0x0F, 0xF8, 0xB6, 0x41,
    0x60, 0x97, 0xD9, 0x2E, 0x45, 0xB2, 0xFC, 0x0B,
    0xBE, 0x49, 0x07, 0xF0, 0x9B, 0x6C, 0x22, 0xD5,
    0xF4, 0x03, 0x4D, 0xBA, 0xD1, 0x26, 0x68, 0x9F
};

uint8_t
_hndcrc8(
	uint8_t *pdata,	/* pointer to array of data to process */
	uint  nbytes,	/* number of input data bytes to process */
	uint8_t crc	/* either CRC8_INIT_VALUE or previous return value */
)
{
	/* hard code the crc loop instead of using CRC_INNER_LOOP macro
	 * to avoid the undefined and unnecessary (uint8 >> 8) operation.
	 */
	while (nbytes-- > 0)
		crc = crc8_table[(crc ^ *pdata++) & 0xff];

	return crc;
}

struct nvram_tuple *
_nvram_realloc(struct nvram_tuple *t, const char *name, const char *value, int is_temp)
{
	struct nvram_tuple *rt = t;
	uint32_t val_len = strlen(value);
	char *old_value;
	uint32_t old_val_len;

	/* Copy name */
	if (!rt) {
		if (!(rt = kmalloc(sizeof(struct nvram_tuple) + strlen(name) + 1, GFP_ATOMIC)))
			return NULL;
		rt->name = (char *) &rt[1];
		strcpy(rt->name, name);
		rt->value = NULL;
		rt->val_len = 0;
		rt->next = NULL;
	}

	/* Preserve the old pool slot until a replacement has been allocated and
	 * copied successfully. Slots are unique per tuple and never shared. */
	old_value = rt->value;
	old_val_len = rt->val_len;

	/* Copy value before changing tuple metadata; a failed growth must leave
	 * the old value's persistence classification untouched. */
	if (!rt->value || strcmp(rt->value, value)) {
		if (!rt->value || val_len > rt->val_len) {
			if ((nvram_offset + val_len + 1) >= NVRAM_VALUES_SPACE) {
				if (rt != t)
					kfree(rt);
				return NULL;
			}
			rt->value = &nvram_values[nvram_offset];
			rt->val_len = val_len;
			nvram_offset += (val_len + 1);

			strcpy(rt->value, value);
			/* The old slot is now unreachable; scrub it only after the
			 * replacement has been fully copied. */
			if (old_value)
				nvram_sensitive_value_clear(old_value, old_val_len);
		} else {
			strcpy(rt->value, value);
			/* Keep the slot capacity, but do not retain a shortened secret. */
			nvram_sensitive_value_clear_tail(rt->value, rt->val_len,
							 val_len);
		}
	}

	/* Publish volatile/persistent state only after the value is committed. */
	rt->val_tmp = (is_temp) ? 1 : 0;

	return rt;
}

void
_nvram_free(struct nvram_tuple *t)
{
	if (t) {
		/* Values live in the shared arena, not in the tuple allocation. */
		nvram_sensitive_value_clear(t->value, t->val_len);
		kfree(t);
	}
}

void
_nvram_reset(void)
{
	nvram_offset = 0;
	if (nvram_values)
		nvram_sensitive_buffer_clear(nvram_values, NVRAM_VALUES_SPACE);
}

///////////////////////////////////////////////////////////////////////////

static int
nvram_set_temp(const char *name, const char *value, int is_temp,
               int allow_sleep)
{
	int ret;
	unsigned long flags;

	if (!nvram_name_valid(name) || !nvram_set_value_valid(value))
		return -EINVAL;

	// Check early write
	if (nvram_major < 0)
		return 0;

	spin_lock_irqsave(&nvram_lock, flags);
	ret = _nvram_set(name, value, is_temp);
	spin_unlock_irqrestore(&nvram_lock, flags);

	if (ret) {
		/* Compaction may allocate, so never run it with nvram_lock held. */
		if (nvram_compact_values(allow_sleep) == 0) {
			spin_lock_irqsave(&nvram_lock, flags);
			ret = _nvram_set(name, value, is_temp);
			spin_unlock_irqrestore(&nvram_lock, flags);
		}
	}

	return ret;
}

int
nvram_set(const char *name, const char *value)
{
	return nvram_set_temp(name, value, 0, 0);
}

int
nvram_unset(const char *name)
{
	unsigned long flags;
	int ret;

	if (!nvram_name_valid(name))
		return -EINVAL;

	// Check early write
	if (nvram_major < 0)
		return 0;

	spin_lock_irqsave(&nvram_lock, flags);
	ret = _nvram_unset(name);
	spin_unlock_irqrestore(&nvram_lock, flags);

	return ret;
}

char *
nvram_get(const char *name)
{
	unsigned long flags;
	char *value;
	
	if (!nvram_name_valid(name))
		return NULL;
	
	// Check early read
	if (nvram_major < 0)
		return NULL;

	spin_lock_irqsave(&nvram_lock, flags);
	value = _nvram_get(name);
	spin_unlock_irqrestore(&nvram_lock, flags);

	return value;
}

/*
 * Validate that an NVRAM value pointer belongs to the backing pool and
 * report the maximum readable span while nvram_lock is held.
 */
static int
nvram_value_span(const char *value, size_t *remaining)
{
	unsigned long base = (unsigned long)nvram_values;
	unsigned long address = (unsigned long)value;
	unsigned long offset;

	if (!value || !remaining || !nvram_values || address < base)
		return -EIO;

	offset = address - base;
	if (offset >= NVRAM_VALUES_SPACE)
		return -EIO;

	*remaining = NVRAM_VALUES_SPACE - (size_t)offset;
	return 0;
}

/*
 * nvram_get() returns a pointer into nvram_values after dropping its lock.
 * Capture both the length and bytes under nvram_lock; allocate outside the
 * lock and revalidate before copying so a concurrent writer cannot change
 * the bytes between strlen() and copy_to_user().
 */
static int
nvram_get_snapshot(const char *name, int capacity, char **snapshot,
		   int *snapshot_len)
{
	int attempt;
	unsigned long flags;

	if (!name || !snapshot || !snapshot_len || capacity < 1)
		return -EINVAL;

	*snapshot = NULL;
	*snapshot_len = 0;
	if (nvram_major < 0)
		return -ENOENT;

	for (attempt = 0; attempt < NVRAM_GET_SNAPSHOT_RETRIES; attempt++) {
		char *value, *copy;
		size_t remaining, required, probe, observed, copy_len;
		int ret, decision;

		spin_lock_irqsave(&nvram_lock, flags);
		value = _nvram_get(name);
		if (!value) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			return -ENOENT;
		}
		ret = nvram_value_span(value, &remaining);
		if (ret) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			return ret;
		}
		required = strnlen(value, remaining);
		if (required >= remaining) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			return -EOVERFLOW;
		}
		required++;
		if (required > (size_t)capacity) {
			*snapshot_len = (int)required;
			spin_unlock_irqrestore(&nvram_lock, flags);
			return -EOVERFLOW;
		}
		spin_unlock_irqrestore(&nvram_lock, flags);

		copy = kmalloc(required, GFP_KERNEL);
		if (!copy)
			return -ENOMEM;

		spin_lock_irqsave(&nvram_lock, flags);
		value = _nvram_get(name);
		if (!value) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			kfree(copy);
			return -ENOENT;
		}
		ret = nvram_value_span(value, &remaining);
		if (ret) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			kfree(copy);
			return ret;
		}

		probe = (remaining < required) ? remaining : required;
		observed = strnlen(value, probe);
		decision = nvram_snapshot_copy_decision(remaining, required,
							observed);
		if (decision == NVRAM_SNAPSHOT_COPY_INVALID) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			kfree(copy);
			return -EOVERFLOW;
		}
		if (decision == NVRAM_SNAPSHOT_COPY_RETRY) {
			spin_unlock_irqrestore(&nvram_lock, flags);
			kfree(copy);
			continue;
		}

		copy_len = observed + 1;
		memcpy(copy, value, copy_len);
		spin_unlock_irqrestore(&nvram_lock, flags);

		*snapshot = copy;
		*snapshot_len = (int)copy_len;
		return 0;
	}

	return -EAGAIN;
}

int
nvram_getall(char *buf, int count, int include_temp)
{
	unsigned long flags;
	int ret;

	if (!buf || count < 1)
		return -EINVAL;

	memset(buf, 0, count);

	// Check early write
	if (nvram_major < 0)
		return 0;

	spin_lock_irqsave(&nvram_lock, flags);
	ret = _nvram_getall(buf, count, include_temp);
	spin_unlock_irqrestore(&nvram_lock, flags);

	return ret;
}

int
nvram_commit(void)
{
	unsigned long flags;
	unsigned char *bufw, *bufr;
	int ret;

	// Check early commit
	if (nvram_major < 0)
		return 0;

	bufw = kzalloc(NVRAM_SPACE, GFP_KERNEL);
	if (!bufw) {
		printk("nvram_commit: out of memory\n");
		return -ENOMEM;
	}

	bufr = kzalloc(NVRAM_SPACE, GFP_KERNEL);

	/*
	 * Serialize snapshot creation as well as flash writes. Locking only after
	 * _nvram_generate() lets an older concurrent snapshot overwrite a newer one.
	 */
	mutex_lock(&nvram_sem);

	/* Regenerate NVRAM while owning the flash-commit serialization lock. */
	spin_lock_irqsave(&nvram_lock, flags);
	ret = _nvram_generate((struct nvram_header *)bufw);
	spin_unlock_irqrestore(&nvram_lock, flags);
	if (ret) {
		mutex_unlock(&nvram_sem);
		goto done;
	}

	/* Check partition unchanged */
	if (bufr) {
		ret = ra_mtd_read_nm(MTD_NVRAM_NAME, NVRAM_MTD_OFFSET, NVRAM_SPACE, bufr);
		if (ret == 0 && memcmp(bufw, bufr, NVRAM_SPACE) == 0)
			goto skip_write;
	}
	
	/* Write partition up to end of data area */
	ret = ra_mtd_write_nm(MTD_NVRAM_NAME, NVRAM_MTD_OFFSET, NVRAM_SPACE, bufw);
	if (ret) {
		printk("nvram_commit: write error\n");
	}

skip_write:
	mutex_unlock(&nvram_sem);

done:
	nvram_sensitive_buffer_clear(bufw, NVRAM_SPACE);
	if (bufr)
		nvram_sensitive_buffer_clear(bufr, NVRAM_SPACE);
	kfree(bufw);
	if (bufr)
		kfree(bufr);

	return ret;
}

int
nvram_clear(void)
{
	unsigned long flags;
	
	// Check early clear
	if (nvram_major < 0)
		return 0;
	
	/* Reset NVRAM */
	spin_lock_irqsave(&nvram_lock, flags);
	_nvram_uninit();
	spin_unlock_irqrestore(&nvram_lock, flags);
	
	return 0;
}

EXPORT_SYMBOL(nvram_get);
EXPORT_SYMBOL(nvram_set);
EXPORT_SYMBOL(nvram_unset);
EXPORT_SYMBOL(nvram_commit);

/* User mode interface below */
int
user_nvram_set(anvram_ioctl_t __user *nvr)
{
	int ret;
	anvram_ioctl_t request;
	char param[NVRAM_MAX_PARAM_LEN];
	char tmp[64], *value;

	if (!nvr)
		return -EINVAL;
	if (copy_from_user(&request, nvr, sizeof(request)))
		return -EFAULT;

	if (request.size != sizeof(request))
		return -EINVAL;

	if (request.len_param > (NVRAM_MAX_PARAM_LEN-1) || request.len_param < 0)
		return -EOVERFLOW;
	if (!nvram_ioctl_param_request_valid(request.len_param,
					    NVRAM_MAX_PARAM_LEN,
					    request.param != NULL, 0) ||
	    request.len_param == 0)
		return -EINVAL;

	if (copy_from_user(param, request.param, request.len_param))
		return -EFAULT;
	if (!nvram_ioctl_param_request_valid(request.len_param,
					     NVRAM_MAX_PARAM_LEN, 1,
					     memchr(param, '\0', request.len_param) != NULL))
		return -EINVAL;

	param[request.len_param] = '\0';

	if (request.len_value > (NVRAM_MAX_VALUE_LEN-1) || request.len_value < 0)
		return -EOVERFLOW;
	if (!nvram_ioctl_set_value_request_valid(request.len_value,
						NVRAM_MAX_VALUE_LEN,
						request.value != NULL, request.is_temp))
		return -EINVAL;

	value = tmp;
	if ((request.len_value+1) > sizeof(tmp)) {
		if (!(value = kmalloc(request.len_value+1, GFP_KERNEL)))
			return -ENOMEM;
	}

	if (request.len_value > 0 && request.value) {
		if (copy_from_user(value, request.value, request.len_value)) {
			ret = -EFAULT;
			goto done;
		}
		value[request.len_value] = '\0';
	} else {
		value[0] = '\0';
	}

	if (request.value)
		ret = nvram_set_temp(param, value, request.is_temp, 1);
	else
		ret = nvram_unset(param);

done:
	if (value != tmp) {
		nvram_sensitive_buffer_clear(value, (size_t)request.len_value + 1U);
		kfree(value);
	}
	nvram_sensitive_buffer_clear(tmp, sizeof(tmp));

	return ret;
}

static int
nvram_user_store_length(anvram_ioctl_t __user *nvr, int length)
{
	if (!nvr)
		return -EINVAL;

	return put_user(length, &nvr->len_value) ? -EFAULT : 0;
}

int
user_nvram_get(anvram_ioctl_t __user *nvr)
{
	int len, ret;
	anvram_ioctl_t request;
	char param[NVRAM_MAX_PARAM_LEN];
	char *value;

	if (!nvr)
		return -EINVAL;
	if (copy_from_user(&request, nvr, sizeof(request)))
		return -EFAULT;

	if (request.size != sizeof(request))
		return -EINVAL;

	if (request.len_value < 1)
		return -EINVAL;

	if (!nvram_ioctl_param_request_valid(request.len_param,
					    NVRAM_MAX_PARAM_LEN,
					    request.param != NULL, 0))
		return -EINVAL;

	if (request.len_param > 0) {
		if (copy_from_user(param, request.param, request.len_param))
			return -EFAULT;
		if (!nvram_ioctl_param_request_valid(request.len_param,
						     NVRAM_MAX_PARAM_LEN, 1,
						     memchr(param, '\0', request.len_param) != NULL))
			return -EINVAL;
		param[request.len_param] = '\0';
	} else {
		param[0] = '\0';
	}

	ret = 0;

	if (param[0] == '\0') {
		if (request.is_temp < 0 || request.is_temp > 2)
			return -EINVAL;
		if (request.len_value < NVRAM_SPACE) {
			if (nvram_user_store_length(nvr, NVRAM_SPACE) != 0)
				return -EFAULT;
			return -EOVERFLOW;
		}

		if (!(value = (char*)kzalloc(NVRAM_SPACE, GFP_KERNEL)))
			return -ENOMEM;

		ret = nvram_getall(value, NVRAM_SPACE, request.is_temp);
		if (ret == 0) {
			ret = nvram_user_store_length(nvr, NVRAM_SPACE);
			if (ret == 0 && copy_to_user(request.value, value, NVRAM_SPACE))
				ret = -EFAULT;
		}
		nvram_sensitive_buffer_clear(value, NVRAM_SPACE);
		kfree(value);
	} else {
		int capacity = request.len_value;

		ret = nvram_get_snapshot(param, capacity, &value, &len);
		if (ret == -ENOENT) {
			if (nvram_user_store_length(nvr, -1) != 0)
				ret = -EFAULT;
			else
				ret = 0;
		} else if (ret == -EOVERFLOW && len > 0) {
			if (nvram_user_store_length(nvr, len) != 0)
				ret = -EFAULT;
		} else if (ret == 0) {
			ret = nvram_user_store_length(nvr, len);
			if (ret == 0 && copy_to_user(request.value, value, len))
				ret = -EFAULT;
			nvram_sensitive_buffer_clear(value, (size_t)len);
			kfree(value);
		}
	}

	return ret;
}

static long
dev_nvram_ioctl(struct file *file, unsigned int req, unsigned long arg)
{
	switch(req)
	{
	case NVRAM_IOCTL_COMMIT:
		return nvram_commit();
	case NVRAM_IOCTL_CLEAR:
		return nvram_clear();
	case NVRAM_IOCTL_SET:
		return user_nvram_set((anvram_ioctl_t __user *)arg);
	case NVRAM_IOCTL_GET:
		return user_nvram_get((anvram_ioctl_t __user *)arg);
	}
	
	return -EINVAL;
}

static int
nvram_ver_seq_show(struct seq_file *m, void *v)
{
	struct mtd_info *nvram_mtd;

	seq_printf(m, "nvram driver : v%s\n", NVRAM_DRIVER_VERSION);
	seq_printf(m, "nvram space  : %d\n", NVRAM_SPACE);
	seq_printf(m, "major number : %d\n", nvram_major);

	nvram_mtd = get_mtd_device_nm(MTD_NVRAM_NAME);
	if (!IS_ERR(nvram_mtd)) {
		char type[24];
		
		if (nvram_mtd->type == MTD_NORFLASH)
			strcpy(type, "NOR Flash");
		else if (nvram_mtd->type == MTD_NANDFLASH)
			strcpy(type, "NAND Flash");
		else if (nvram_mtd->type == MTD_MLCNANDFLASH)
			strcpy(type, "NAND Flash (MLC)");
		else if (nvram_mtd->type == MTD_UBIVOLUME)
			strcpy(type, "UBI Volume");
		else
			snprintf(type, sizeof(type), "Unknown (%d)", nvram_mtd->type);
		
		seq_printf(m, "MTD\n");
		seq_printf(m, "  index      : %d\n", nvram_mtd->index);
		seq_printf(m, "  name       : %s\n", nvram_mtd->name);
		seq_printf(m, "  type       : %s\n", type);
		seq_printf(m, "  flags      : 0x%x\n", nvram_mtd->flags);
		seq_printf(m, "  size       : 0x%llx\n", nvram_mtd->size);
		seq_printf(m, "  erasesize  : 0x%x\n", nvram_mtd->erasesize);
		seq_printf(m, "  writesize  : 0x%x\n", nvram_mtd->writesize);
		
		put_mtd_device(nvram_mtd);
	}

	return 0;
}

static int
nvram_ver_seq_open(struct inode *inode, struct file *file)
{
	return single_open(file, nvram_ver_seq_show, NULL);
}

static const struct file_operations nvram_ver_seq_fops = {
	.open		= nvram_ver_seq_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static int
dev_nvram_open(struct inode *inode, struct file * file)
{
	try_module_get(THIS_MODULE);
	return 0;
}

static int
dev_nvram_release(struct inode *inode, struct file * file)
{
	module_put(THIS_MODULE);
	return 0;
}

static const struct file_operations dev_nvram_fops = {
	owner:		THIS_MODULE,
	open:		dev_nvram_open,
	release:	dev_nvram_release,
	unlocked_ioctl:	dev_nvram_ioctl,
};

static void
dev_nvram_exit(void)
{
	if (g_pdentry) {
		remove_proc_entry(PROC_NVRAM_NAME, NULL);
		g_pdentry = NULL;
	}

	if (nvram_major >= 0) {
		unregister_chrdev(nvram_major, MTD_NVRAM_NAME);
		nvram_major = -1;
	}

	_nvram_uninit();

	if (nvram_values) {
		nvram_sensitive_buffer_clear(nvram_values, NVRAM_VALUES_SPACE);
		kfree(nvram_values);
		nvram_values = NULL;
	}
}

static int __init
dev_nvram_init(void)
{
	int ret, check_res = 1;
	const char *istatus;
	struct nvram_header *header;

	/* Initialize hash table lock */
	spin_lock_init(&nvram_lock);

	nvram_values = kzalloc(NVRAM_VALUES_SPACE, GFP_KERNEL);
	if (!nvram_values)
		return -ENOMEM;

	/* Never expose an empty/partial device when the flash image could not be read. */
	header = kzalloc(NVRAM_SPACE, GFP_KERNEL);
	if (!header) {
		ret = -ENOMEM;
		goto err;
	}
	ret = ra_mtd_read_nm(MTD_NVRAM_NAME, NVRAM_MTD_OFFSET,
			     NVRAM_SPACE, (unsigned char *)header);
	if (ret != 0) {
		if (ret > 0)
			ret = -EIO;
		nvram_sensitive_buffer_clear(header, NVRAM_SPACE);
		kfree(header);
		goto err;
	}
	check_res = _nvram_init(header);
	nvram_sensitive_buffer_clear(header, NVRAM_SPACE);
	kfree(header);
	if (check_res == NVRAM_REHASH_INIT_NOMEM) {
		ret = -ENOMEM;
		goto err;
	}
	if (check_res == NVRAM_REHASH_INIT_INVALID) {
		ret = -EINVAL;
		goto err;
	}

	/* Register char device */
	ret = register_chrdev(NVRAM_MAJOR, MTD_NVRAM_NAME, &dev_nvram_fops);
	if (ret < 0) {
		printk(KERN_ERR "NVRAM: unable to register character device\n");
		goto err;
	}

	nvram_major = NVRAM_MAJOR;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,10,0)
	g_pdentry = proc_create(PROC_NVRAM_NAME, S_IRUGO, NULL, &nvram_ver_seq_fops);
#else
	g_pdentry = create_proc_entry(PROC_NVRAM_NAME, S_IRUGO, NULL);
	if (g_pdentry)
		g_pdentry->proc_fops = &nvram_ver_seq_fops;
#endif
	if (!g_pdentry) {
		ret = -ENOMEM;
		goto err;
	}

	istatus = "MTD is empty";
	if (check_res == 0)
		istatus = "OK";
	else if (check_res == -1)
		istatus = "Signature FAILED!";
	else if (check_res == -2)
		istatus = "Size underflow!";
	else if (check_res == -3)
		istatus = "Size overflow!";
	else if (check_res == -4)
		istatus = "CRC FAILED!";

	printk("ASUS NVRAM, v%s. Available space: %d. Integrity: %s\n",
		NVRAM_DRIVER_VERSION, NVRAM_SPACE, istatus);

	return 0;

err:
	dev_nvram_exit();
	return ret;
}

late_initcall(dev_nvram_init);
module_exit(dev_nvram_exit);

MODULE_LICENSE("GPL");
MODULE_VERSION(NVRAM_DRIVER_VERSION);
