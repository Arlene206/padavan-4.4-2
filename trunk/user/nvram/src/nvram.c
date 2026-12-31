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
/*
 * Frontend command-line utility for Linux NVRAM layer
 *
 * Copyright 2004, ASUSTeK Inc.
 * All Rights Reserved.
 * 
 * THIS SOFTWARE IS OFFERED "AS IS", AND BROADCOM GRANTS NO WARRANTIES OF ANY
 * KIND, EXPRESS OR IMPLIED, BY STATUTE, COMMUNICATION OR OTHERWISE. BROADCOM
 * SPECIFICALLY DISCLAIMS ANY IMPLIED WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A SPECIFIC PURPOSE OR NONINFRINGEMENT CONCERNING THIS SOFTWARE.
 *
 * $Id: nvram.c,v 1.1 2007/06/08 10:22:42 arthur Exp $
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>

#include <bcmnvram.h>

#include <nvram_linux.h>

#include "nvram_profile_policy.h"
#include "nvram_profile_file.h"
#include "nvram_cli_policy.h"
#include "nvram_restore_transaction.h"

static void usage(void)
{
	printf("Usage: nvram [get name] [get_checked name] [get_snapshot_checked -- name ...] [set name=value] [settmp name=value] [unset name]\n"
	       "             [show] [showall] [clear] [save fn] [restore fn] [commit]\n");
	exit(1);
}

static unsigned char get_rand()
{
	unsigned char buf[1];
	FILE *fp;

	buf[0] = 0;
	fp = fopen("/dev/urandom", "rb");
	if (fp == NULL) {
		return 0;
	}
	if (fread(buf, 1, 1, fp) != 1)
		buf[0] = 0;
	fclose(fp);

	return buf[0];
}

static int is_sys_param(char *p)
{
	struct nvram_pair *np;
	extern struct nvram_pair router_defaults[];
	extern struct nvram_pair tables_defaults[];

	for (np = router_defaults; np->name; np++)
	{
		if (strcmp(p, np->name)==0)
			return 1;
	}

	for (np = tables_defaults; np->name; np++)
	{
		if (nvram_cli_table_key_matches(p, np->name))
			return 1;
	}

	return 0;
}

static int nvram_save(char *file)
{
    char *name, *buf;
    unsigned long count, filelen, i, padding_len;
    unsigned char random_value, padding[1024];
    unsigned char header[NVRAM_PROFILE_HEADER_SIZE];
    int result;

    buf = malloc(NVRAM_SPACE);
    if (!buf) {
        perror ("Out of memory!\n");
        return -1;
    }

    buf[0] = 0;
    if (nvram_getall(buf, NVRAM_SPACE, 0) < 0 ||
        !nvram_profile_payload_valid((unsigned char *)buf, NVRAM_SPACE,
                                     NVRAM_MAX_PARAM_LEN-1, NVRAM_MAX_VALUE_LEN-1)) {
        nvram_cli_secure_clear(buf, NVRAM_SPACE);
        free(buf);
        return -1;
    }

    count = 0;
    for (name = buf; *name; name += strlen(name) + 1)
        count += strlen(name) + 1;

    filelen = count + (1024 - count % 1024);
    if (filelen > 0xffffffUL) {
        nvram_cli_secure_clear(buf, NVRAM_SPACE);
        free(buf);
        return -1;
    }
    random_value = get_rand() % 30;

    for (i = 0; i < count; i++)
    {
        if (buf[i] == 0)
            buf[i] = 0xfd + get_rand() % 3;
        else
            buf[i] = 0xff - buf[i] + random_value;
    }

    /* Every padding sentinel decodes to NUL; avoid opening urandom per byte. */
    memset(padding, 0xfd, sizeof(padding));
    padding_len = filelen - count;

    /* HDR2 stores the length as three little-endian bytes on every host. */
    memcpy(header, NVRAM_PROFILE_HDR2, 4);
    header[4] = (unsigned char)(filelen & 0xffUL);
    header[5] = (unsigned char)((filelen >> 8) & 0xffUL);
    header[6] = (unsigned char)((filelen >> 16) & 0xffUL);
    header[7] = random_value;

    result = nvram_profile_write_atomic(file, header, sizeof(header),
                                        buf, count, padding, padding_len);
    nvram_cli_secure_clear(buf, NVRAM_SPACE);
    free(buf);
    return result;
}

static int nvram_restore_clear(void *context)
{
	return nvram_transaction_clear((struct nvram_transaction *)context);
}
static int nvram_restore_set(void *context, const char *name,
			     const char *value, int is_temporary)
{
	return nvram_transaction_set((struct nvram_transaction *)context,
				     name, value, is_temporary);
}
static int nvram_restore_should_apply(void *context, const char *name)
{
	(void)context;
	return is_sys_param((char *)name);
}
static int nvram_restore(char *file)
{
	FILE *fp;
	unsigned char header[NVRAM_PROFILE_HEADER_SIZE], *buf, rand;
	char *permanent_snapshot = NULL, *temporary_snapshot = NULL;
	struct nvram_transaction transaction;
	const struct nvram_restore_transaction_ops restore_ops = {
		nvram_restore_clear, nvram_restore_set,
		nvram_restore_should_apply, &transaction
	};
	unsigned long count, filelen;
	unsigned long profile_capacity = (unsigned long)NVRAM_SPACE + 1024UL;
	int is_current_format, trailing, rollback_failed = 0;
	int transaction_started = 0, result = -1, saved_errno = 0;

	if ((fp = fopen(file, "rb")) == NULL)
		return -1;

	buf = malloc((size_t)profile_capacity);
	if (!buf) {
		fclose(fp);
		perror("Out of memory!\n");
		return -1;
	}

	count = fread(header, 1, sizeof(header), fp);
	if (count != sizeof(header) ||
	    !nvram_profile_parse_header(header, NVRAM_SPACE, profile_capacity,
					&filelen, &rand, &is_current_format)) {
		fclose(fp);
		nvram_cli_secure_clear(buf, (size_t)profile_capacity);
		free(buf);
		return 1;
	}

	count = fread(buf, 1, (size_t)filelen, fp);
	if (count != filelen || ferror(fp)) {
		fclose(fp);
		nvram_cli_secure_clear(buf, (size_t)profile_capacity);
		free(buf);
		return 1;
	}
	trailing = fgetc(fp);
	if (trailing != EOF || ferror(fp)) {
		fclose(fp);
		nvram_cli_secure_clear(buf, (size_t)profile_capacity);
		free(buf);
		return 1;
	}
	if (fclose(fp) != 0) {
		nvram_cli_secure_clear(buf, (size_t)profile_capacity);
		free(buf);
		return 1;
	}

	if (is_current_format)
		nvram_profile_decode_payload(buf, filelen, rand);

	if (!nvram_profile_payload_valid(buf, filelen,
					 NVRAM_MAX_PARAM_LEN-1, NVRAM_MAX_VALUE_LEN-1)) {
		nvram_cli_secure_clear(buf, (size_t)profile_capacity);
		free(buf);
		return 1;
	}

	permanent_snapshot = (char *)malloc(NVRAM_SPACE);
	temporary_snapshot = (char *)malloc(NVRAM_SPACE);
	if (!permanent_snapshot || !temporary_snapshot) {
		errno = ENOMEM;
		goto done;
	}

	/* Individual kernel spinlocks protect one ioctl, not this whole sequence. */
	if (nvram_transaction_begin(&transaction) < 0)
		goto done;
	transaction_started = 1;

	if (nvram_transaction_getall(&transaction, permanent_snapshot,
				     NVRAM_SPACE, 0) < 0)
		goto done;
	if (!nvram_profile_payload_valid((unsigned char *)permanent_snapshot,
					 NVRAM_SPACE, NVRAM_MAX_PARAM_LEN-1,
					 NVRAM_MAX_VALUE_LEN-1)) {
		errno = EINVAL;
		goto done;
	}
	if (nvram_transaction_getall(&transaction, temporary_snapshot,
				     NVRAM_SPACE, 2) < 0)
		goto done;
	if (!nvram_profile_payload_valid((unsigned char *)temporary_snapshot,
					 NVRAM_SPACE, NVRAM_MAX_PARAM_LEN-1,
					 NVRAM_MAX_VALUE_LEN-1)) {
		errno = EINVAL;
		goto done;
	}

	if (nvram_restore_transaction_run((char *)buf, filelen,
					  permanent_snapshot, NVRAM_SPACE,
					  temporary_snapshot, NVRAM_SPACE,
					  NVRAM_MAX_PARAM_LEN-1, NVRAM_MAX_VALUE_LEN-1,
					  &restore_ops, &rollback_failed) < 0) {
		fprintf(stderr, rollback_failed ?
			"NVRAM restore failed; previous configuration rollback is incomplete\n" :
			"NVRAM restore failed; previous configuration was restored\n");
		goto done;
	}
	result = 0;

done:
	saved_errno = errno;
	if (transaction_started && nvram_transaction_end(&transaction) < 0 &&
	    result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (result < 0 && saved_errno)
		errno = saved_errno;
	nvram_cli_secure_clear(temporary_snapshot, NVRAM_SPACE);
	free(temporary_snapshot);
	nvram_cli_secure_clear(permanent_snapshot, NVRAM_SPACE);
	free(permanent_snapshot);
	nvram_cli_secure_clear(buf, (size_t)profile_capacity);
	free(buf);
	return result;
}


#define NVRAM_CLI_SNAPSHOT_MAX_FIELDS 8
#define NVRAM_CLI_SNAPSHOT_OUTPUT_CAPACITY \
    (NVRAM_CLI_SNAPSHOT_MAX_FIELDS * \
     (((NVRAM_MAX_VALUE_LEN - 1 + 2) / 3) * 4) + \
     (NVRAM_CLI_SNAPSHOT_MAX_FIELDS - 1) + 1)

static int
nvram_cli_snapshot_transaction_begin(void *context)
{
    return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
nvram_cli_snapshot_transaction_get(void *context, const char *name,
                                    const char **value_out)
{
    char *value;
    int status;

    value = NULL;
    status = nvram_transaction_get((struct nvram_transaction *)context,
                                   name, &value);
    *value_out = value;
    return status;
}

static int
nvram_cli_snapshot_transaction_end(void *context)
{
    return nvram_transaction_end((struct nvram_transaction *)context);
}

static int
nvram_cli_get_snapshot_checked(const char *const names[], size_t count)
{
    struct nvram_transaction transaction;
    struct nvram_cli_snapshot_ops ops;
    char values[NVRAM_CLI_SNAPSHOT_MAX_FIELDS][NVRAM_MAX_VALUE_LEN];
    char encoded[NVRAM_CLI_SNAPSHOT_OUTPUT_CAPACITY];
    char *destinations[NVRAM_CLI_SNAPSHOT_MAX_FIELDS];
    size_t destination_sizes[NVRAM_CLI_SNAPSHOT_MAX_FIELDS];
    const char *value_pointers[NVRAM_CLI_SNAPSHOT_MAX_FIELDS];
    size_t i;
    int result;
    int saved_errno;

    memset(values, 0, sizeof(values));
    memset(encoded, 0, sizeof(encoded));
    memset(&transaction, 0, sizeof(transaction));
    result = -1;

    if (!names || count == 0 || count > NVRAM_CLI_SNAPSHOT_MAX_FIELDS) {
        errno = (count > NVRAM_CLI_SNAPSHOT_MAX_FIELDS) ? E2BIG : EINVAL;
        goto done;
    }

    for (i = 0; i < count; ++i) {
        if (!names[i] || !names[i][0] ||
            strlen(names[i]) >= NVRAM_MAX_PARAM_LEN) {
            errno = EINVAL;
            goto done;
        }
        destinations[i] = values[i];
        destination_sizes[i] = sizeof(values[i]);
        value_pointers[i] = values[i];
    }

    ops.begin = nvram_cli_snapshot_transaction_begin;
    ops.get = nvram_cli_snapshot_transaction_get;
    ops.end = nvram_cli_snapshot_transaction_end;
    if (nvram_cli_snapshot_read(names, destinations, destination_sizes,
                                count, &ops, &transaction) < 0)
        goto done;

    for (i = 0; i < count; ++i)
        value_pointers[i] = values[i];
    if (nvram_cli_snapshot_encode(value_pointers, count,
                                  encoded, sizeof(encoded)) < 0)
        goto done;

    if (fputs(encoded, stdout) == EOF ||
        fputc('\n', stdout) == EOF || fflush(stdout) == EOF) {
        if (errno == 0)
            errno = EIO;
        goto done;
    }
    result = 0;

done:
    saved_errno = errno;
    nvram_cli_secure_clear(values, sizeof(values));
    nvram_cli_secure_clear(encoded, sizeof(encoded));
    if (result < 0)
        errno = saved_errno > 0 ? saved_errno : EIO;
    return result;
}

static int nvram_show(int show_all)
{
	char *name, *buf;
	int buf_len, size;

	buf_len = NVRAM_SPACE;
	if (show_all)
		buf_len *= 2;

	buf = malloc(buf_len);
	if (!buf) {
		perror ("Out of memory!\n");
		return -1;
	}

	buf[0] = 0;
	if (nvram_getall(buf, buf_len, show_all) < 0) {
		nvram_cli_secure_clear(buf, (size_t)buf_len);
		free(buf);
		return -1;
	}

	for (name = buf; *name; name += strlen(name) + 1)
		puts(name);

	if (!show_all) {
		size = sizeof(struct nvram_header) + (int) name - (int) buf;
		printf("\nsize: %d bytes (%d left)\n", size, NVRAM_SPACE - size);
	}

	nvram_cli_secure_clear(buf, (size_t)buf_len);
	free(buf);

	return 0;
}

/* NVRAM utility */
int
main(int argc, char **argv)
{
	char *name, *value;
	char assignment[NVRAM_MAX_PARAM_LEN + NVRAM_MAX_VALUE_LEN];
	int ret = 0;
	int read_status, read_errno, read_error;

	/* Skip program name */
	--argc;
	++argv;

	if (!*argv)
		usage();

	/* Process the remaining arguments. */
	for (; *argv; argv++) {
		if (!strcmp(*argv, "get")) {
			if (*++argv) {
				if ((value = nvram_get(*argv)))
					puts(value);
			}
		}
		else if (!strcmp(*argv, "get_checked")) {
			if (*++argv) {
				value = NULL;
				errno = 0;
				read_status = nvram_get_checked(*argv, &value);
				read_errno = errno;
				read_error = nvram_cli_get_error_status(read_status,
								read_errno);
				if (read_error == 0 && read_status == 1 && !value)
					read_error = EIO;
				if (read_error != 0) {
					errno = read_error;
					perror("nvram get_checked");
					ret = -1;
					break;
				}
				if (read_status == 1)
					puts(value);
			} else if (ret == 0) {
				ret = -1;
			}
		}
		else if (!strcmp(*argv, "get_snapshot_checked")) {
			const char *snapshot_names[NVRAM_CLI_SNAPSHOT_MAX_FIELDS];
			char **snapshot_arg;
			size_t snapshot_count;
			int snapshot_valid;
			snapshot_count = 0;
			snapshot_valid = 1;
			if (!argv[1] || strcmp(argv[1], "--") != 0) {
				errno = EINVAL;
				ret = -1;
				snapshot_valid = 0;
			} else {
				snapshot_arg = argv + 2;
				while (*snapshot_arg) {
					if (snapshot_count >= NVRAM_CLI_SNAPSHOT_MAX_FIELDS) {
						errno = E2BIG;
						ret = -1;
						snapshot_valid = 0;
						break;
					}
					snapshot_names[snapshot_count++] = *snapshot_arg++;
				}
				if (snapshot_valid &&
				    nvram_cli_get_snapshot_checked(snapshot_names, snapshot_count) < 0)
					ret = -1;
			}
			if (ret < 0)
				perror("nvram get_snapshot_checked");
			break;
		}
		else if (!strcmp(*argv, "settmp")) {
			if (*++argv) {
				
				if (nvram_cli_parse_assignment(assignment, sizeof(assignment), *argv,
						NVRAM_MAX_PARAM_LEN - 1,
						NVRAM_MAX_VALUE_LEN - 1,
						&name, &value) < 0) {
					fprintf(stderr, "Invalid NVRAM assignment; expected name=value.\n");
					if (ret == 0)
						ret = -1;
				} else if (nvram_set_temp(name, value) < 0 && ret == 0) {
					ret = -1;
				}
				nvram_cli_secure_clear(assignment, sizeof(assignment));
			} else if (ret == 0) {
				ret = -1;
			}
		}
		else if (!strcmp(*argv, "set")) {
			if (*++argv) {
				
				if (nvram_cli_parse_assignment(assignment, sizeof(assignment), *argv,
						NVRAM_MAX_PARAM_LEN - 1,
						NVRAM_MAX_VALUE_LEN - 1,
						&name, &value) < 0) {
					fprintf(stderr, "Invalid NVRAM assignment; expected name=value.\n");
					if (ret == 0)
						ret = -1;
				} else if (nvram_set(name, value) < 0 && ret == 0) {
					ret = -1;
				}
				nvram_cli_secure_clear(assignment, sizeof(assignment));
			} else if (ret == 0) {
				ret = -1;
			}
		}
		else if (!strcmp(*argv, "unset")) {
			if (*++argv) {
				if (nvram_unset(*argv) < 0 && ret == 0)
					ret = -1;
			} else if (ret == 0) {
				ret = -1;
			}
		}
		else if (!strcmp(*argv, "clear")) {
			if (nvram_clear() < 0 && ret == 0)
				ret = -1;
		}
		else if (!strcmp(*argv, "commit")) {
			if (nvram_commit() < 0 && ret == 0)
				ret = -1;
			break;
		}
		else if (!strcmp(*argv, "save")) {
			if (*++argv)
				ret |= nvram_save(*argv);
			break;
		}
		else if (!strcmp(*argv, "restore")) {
			if (*++argv)
				ret |= nvram_restore(*argv);
			break;
		}
		else if (!strcmp(*argv, "show")) {
			ret |= nvram_show(0);
			break;
		}
		else if (!strcmp(*argv, "showall")) {
			ret |= nvram_show(1);
			break;
		}
		if (!*argv)
			break;
	}

	return ret;
}
